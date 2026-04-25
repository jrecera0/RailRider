#include <Arduino.h>
#include "IMU.h"
#include "Encoder.h"
#include "PID.h"
#include "Comms.h"
#include "NidecMotor.h"

// ─── Nidec flywheel pins (3 pins each) ────────────────────────
#define MOTOR_FL_BRAKE  6
#define MOTOR_FL_PWM    4
#define MOTOR_FL_DIR    5

#define MOTOR_FR_BRAKE  9
#define MOTOR_FR_PWM    7
#define MOTOR_FR_DIR    8

// ─── JGB37-520 drive wheel via L298N ──────────────────────────
// ENA on GPIO 25 — held HIGH to enable the motor channel
// PWM goes directly on IN1 and IN2
#define MOTOR_DW_IN1   15
#define MOTOR_DW_IN2   16
#define MOTOR_DW_ENA   25

// ─── Nidec config ─────────────────────────────────────────────
#define NIDEC_MAX  400

// ─── Drive wheel PWM ──────────────────────────────────────────
// NidecMotor.h uses channels 1 and 2
// Drive wheel uses 3 and 4 to avoid conflict
#define PWM_CH_DW_FWD  3
#define PWM_CH_DW_REV  4
#define PWM_FREQ_DW    1000
#define PWM_RES        8

// ─── PID instances ────────────────────────────────────────────
// PIDController pidRoll(1.0f,  0.01f,  0.10f, -NIDEC_MAX, NIDEC_MAX);
PIDController pidRoll(25.0f, 0.0f, 0.0f, -NIDEC_MAX, NIDEC_MAX);
PIDController pidYaw(0.8f,  0.005f, 0.05f, -NIDEC_MAX, NIDEC_MAX);
// PIDController pidYaw(0.1f, 0.0f, 0.0f, -NIDEC_MAX, NIDEC_MAX); /// for testing 
PIDController pidDrive (1.2f,  0.02f,  0.15f, -255,        255);

// ─── Subsystem objects ────────────────────────────────────────
IMU      imu;
Encoders encoders;
Comms    comms;

// ─── Nidec motor objects ──────────────────────────────────────
NidecMotor flywheelL(MOTOR_FL_BRAKE, MOTOR_FL_PWM, MOTOR_FL_DIR, NIDEC_MAX);
NidecMotor flywheelR(MOTOR_FR_BRAKE, MOTOR_FR_PWM, MOTOR_FR_DIR, NIDEC_MAX);

// ─── Runtime state ────────────────────────────────────────────
float driveVx = 0.0f;
float driveVz = 0.0f;

// ─── Slew limiter ─────────────────────────────────────────────
int currentFL = 0;
int currentFR = 0;
#define SLEW_RATE 50

// ═══════════════════════════════════════════════════════════════
// MOTOR HELPERS
// ═══════════════════════════════════════════════════════════════

void setFlywheelL(int speed) {
    speed = constrain(speed, -NIDEC_MAX, NIDEC_MAX);
    if (speed == 0)        flywheelL.motorControl(0,      NidecMotor::STOP);
    else if (speed > 0)    flywheelL.motorControl(speed,  NidecMotor::FORWARD);
    else                   flywheelL.motorControl(-speed, NidecMotor::BACKWARD);
}

void setFlywheelR(int speed) {
    speed = constrain(speed, -NIDEC_MAX, NIDEC_MAX);
    if (speed == 0)        flywheelR.motorControl(0,      NidecMotor::STOP);
    else if (speed > 0)    flywheelR.motorControl(speed,  NidecMotor::FORWARD);
    else                   flywheelR.motorControl(-speed, NidecMotor::BACKWARD);
}

// PWM on IN1/IN2 directly — ENA permanently HIGH
void setDriveWheel(int speed) {
    speed = constrain(speed, -255, 255);
    if (speed >= 0) {
        ledcWrite(PWM_CH_DW_FWD, abs(speed));
        ledcWrite(PWM_CH_DW_REV, 0);
    } else {
        ledcWrite(PWM_CH_DW_FWD, 0);
        ledcWrite(PWM_CH_DW_REV, abs(speed));
    }
}

void stopAll() {
    flywheelL.motorControl(0, NidecMotor::STOP);
    flywheelR.motorControl(0, NidecMotor::STOP);
    ledcWrite(PWM_CH_DW_FWD, 0);
    ledcWrite(PWM_CH_DW_REV, 0);
    currentFL = 0;
    currentFR = 0;
    pidRoll.reset();
    pidYaw.reset();
    pidDrive.reset();
}

// ═══════════════════════════════════════════════════════════════
// SELF-TEST
// ═══════════════════════════════════════════════════════════════

void selfTest() {
    Serial.println("\n╔══════════════════════════════════════╗");
    Serial.println("║     RailRider v2 — Self-Test         ║");
    Serial.println("╚══════════════════════════════════════╝\n");

    // ── IMU ──────────────────────────────────────────────────
    Serial.println("[TEST] IMU...");
    if (imu.isConnected()) {
        Serial.println("[TEST]   PASS — MPU-6050 connected.");
        for (int i = 0; i < 5; i++) {
            auto d = imu.read();
            if (d.valid)
                Serial.printf("[TEST]   roll:%.2f pitch:%.2f yaw:%.2f\n",
                              d.roll, d.pitch, d.yaw);
            delay(100);
        }
    } else {
        Serial.println("[TEST]   FAIL — MPU-6050 not found. Check I2C wiring.");
    }

    // ── Encoders ─────────────────────────────────────────────
    Serial.println("[TEST] Encoders — spinning motors briefly...");
    long fl0 = encoders.getFlywheelL_Count();
    long fr0 = encoders.getFlywheelR_Count();
    long dw0 = encoders.getDriveWheel_Count();

    for (int i = 0; i <= 150; i += 5) {
        setFlywheelL(i); setFlywheelR(i); delay(20);
    }
    setDriveWheel(120);
    delay(600);
    stopAll();
    delay(200);

    encoders.updateAll();
    long dfl = encoders.getFlywheelL_Count() - fl0;
    long dfr = encoders.getFlywheelR_Count() - fr0;
    long ddw = encoders.getDriveWheel_Count() - dw0;

    Serial.printf("[TEST]   Flywheel L : %ld counts %s\n", dfl, dfl != 0 ? "✓" : "✗ (check wiring)");
    Serial.printf("[TEST]   Flywheel R : %ld counts %s\n", dfr, dfr != 0 ? "✓" : "✗ (check wiring)");
    Serial.printf("[TEST]   Drive wheel: %ld counts %s\n", ddw, ddw != 0 ? "✓" : "✗ (check wiring)");

    // ── UART ─────────────────────────────────────────────────
    Serial.println("[TEST] UART — waiting 3s for Pi packet...");
    unsigned long t0 = millis();
    bool gotPacket = false;
    while (millis() - t0 < 3000) {
        PiCommand cmd = comms.poll();
        if (cmd.type != PiCommand::NONE) {
            Serial.println("[TEST]   PASS — received command from Pi.");
            gotPacket = true; break;
        }
    }
    if (!gotPacket)
        Serial.println("[TEST]   WARN — no Pi packet (OK if Pi not running yet).");

    Serial.println("\n[TEST] Self-test complete. Entering main loop.\n");
}

// ═══════════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════════

void setup() {
    Serial.begin(115200);
    delay(3000);

    // Drive wheel — PWM on IN1 and IN2, ENA held HIGH on GPIO 25
    pinMode(MOTOR_DW_ENA, OUTPUT);
    digitalWrite(MOTOR_DW_ENA, HIGH);
    ledcSetup(PWM_CH_DW_FWD, PWM_FREQ_DW, PWM_RES);
    ledcSetup(PWM_CH_DW_REV, PWM_FREQ_DW, PWM_RES);
    ledcAttachPin(MOTOR_DW_IN1, PWM_CH_DW_FWD);
    ledcAttachPin(MOTOR_DW_IN2, PWM_CH_DW_REV);

    // Nidec motors
    flywheelL.begin();
    flywheelR.begin();

    Serial.println("Testing FL...");
    flywheelL.motorControl(400, NidecMotor::FORWARD);
    delay(1000);
    flywheelL.motorControl(0, NidecMotor::STOP);
    delay(500);
    Serial.println("Testing FR...");
    flywheelR.motorControl(400, NidecMotor::FORWARD);
    delay(1000);
    flywheelR.motorControl(0, NidecMotor::STOP);

    Serial.println("Done.");

    stopAll();

    imu.begin();
    encoders.begin();
    comms.begin();

    

    while(true) { delay(1000); } // for now - never reaches loop 

    // selfTest();
}

// ═══════════════════════════════════════════════════════════════
// MAIN LOOP
// ═══════════════════════════════════════════════════════════════

// void loop() {
//     // ── 1. Read sensors ───────────────────────────────────────
//     IMU::Data imuData = imu.read();
//     encoders.updateAll();

//     // ── 2. Handle Pi commands ─────────────────────────────────
//     PiCommand cmd = comms.poll();
//     if (cmd.type == PiCommand::PID_UPDATE) {
//         if      (strcmp(cmd.axis, "roll")  == 0) pidRoll.setGains(cmd.kp, cmd.ki, cmd.kd);
//         else if (strcmp(cmd.axis, "yaw")   == 0) pidYaw.setGains(cmd.kp, cmd.ki, cmd.kd);
//         else if (strcmp(cmd.axis, "drive") == 0) pidDrive.setGains(cmd.kp, cmd.ki, cmd.kd);
//     }
//     else if (cmd.type == PiCommand::DRIVE_CMD) {
//         driveVx = cmd.vx;
//         driveVz = cmd.vz;
//     }

//     // ── 3. PID control loops ──────────────────────────────────
//     if (imuData.valid) {

//         float rollOut  = pidRoll.compute(0.0f, imuData.roll);
//         // float yawOut   = pidYaw.compute(driveVz * 90.0f, imuData.yaw);
//         float yawOut = pidYaw.compute(0.0f, imuData.gz);   // rate based
//         float driveOut = pidDrive.compute(driveVx * 300.0f,
//                                           encoders.getDriveWheel_RPM());

//         // ── 4. Mix + slew limit ───────────────────────────────
//         int targetFL = (int)constrain(rollOut - yawOut, -NIDEC_MAX, NIDEC_MAX);
//         int targetFR = (int)constrain(rollOut + yawOut, -NIDEC_MAX, NIDEC_MAX);

//         currentFL += constrain(targetFL - currentFL, -SLEW_RATE, SLEW_RATE);
//         currentFR += constrain(targetFR - currentFR, -SLEW_RATE, SLEW_RATE);

//         setFlywheelL(currentFL);
//         setFlywheelR(currentFR);
//         setDriveWheel((int)driveOut);

//         // ── 5. Telemetry to Pi at 50Hz ────────────────────────
//         comms.sendTelemetry(
//             imuData.roll, imuData.pitch, imuData.yaw,
//             encoders.getDriveWheel_RPM(),
//             encoders.getFlywheelL_RPM(),
//             encoders.getFlywheelR_RPM()
//         );

//         // ── 6. Debug at 5Hz ───────────────────────────────────
//         static unsigned long lastPrint = 0;
//         if (millis() - lastPrint > 100) {   // 10Hz instead of 5Hz
//             lastPrint = millis();
//             Serial.printf(
//                 "roll:%+.1f | rollOut:%+.1f yawOut:%+.1f | FL:%d FR:%d\n",
//                 imuData.roll,
//                 pidRoll.getOutput(),
//                 pidYaw.getOutput(),
//                 currentFL,
//                 currentFR
//             );
//         }
//     }
// }

void loop() {
    IMU::Data imuData = imu.read();
    if (!imuData.valid) return;

    // Roll PID — change 0.0f to whatever roll reads when upright
    float rollOut = pidRoll.compute(0.0f, imuData.roll);
    float yawOut  = pidYaw.compute(0.0f, imuData.gz);

    int targetFL = (int)constrain(rollOut - yawOut, -NIDEC_MAX, NIDEC_MAX);
    int targetFR = (int)constrain(rollOut + yawOut, -NIDEC_MAX, NIDEC_MAX);

    currentFL += constrain(targetFL - currentFL, -SLEW_RATE, SLEW_RATE);
    currentFR += constrain(targetFR - currentFR, -SLEW_RATE, SLEW_RATE);

    setFlywheelL(currentFL);
    setFlywheelR(currentFR);

    // Debug at 10Hz
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 100) {
        lastPrint = millis();
        Serial.printf("roll:%+.1f | rollOut:%+.1f | FL:%d FR:%d\n",
                      imuData.roll, rollOut, currentFL, currentFR);
    }
}