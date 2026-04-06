#include <Arduino.h>
#include "IMU.h"
#include "Encoder.h"
#include "PID.h"
#include "Comms.h"
// #include <Nidec_24H_motor_control.h>
#include "NidecMotor.h"

// ─── Nidec flywheel pins (3 pins each) ────────────────────────
#define MOTOR_FL_BRAKE  6
#define MOTOR_FL_PWM    4
#define MOTOR_FL_DIR    5

#define MOTOR_FR_BRAKE  9
#define MOTOR_FR_PWM    7
#define MOTOR_FR_DIR    8

// ─── JGB37-520 drive wheel via L298N ──────────────────────────
#define MOTOR_DW_IN1   15
#define MOTOR_DW_IN2   16
#define MOTOR_DW_ENA   21

// ─── Nidec config ─────────────────────────────────────────────
// Library uses 16-bit PWM at 20kHz fixed frequency
// Max value of 400 gives full speed — do NOT exceed this
#define NIDEC_MAX  400

// ─── Drive wheel PWM ──────────────────────────────────────────
#define PWM_CH_DW   0
#define PWM_FREQ_DW 1000
#define PWM_RES     8

// ─── PID instances ────────────────────────────────────────────
//                          kP     kI      kD     outMin      outMax
PIDController pidRoll  (1.0f, 0.01f,  0.10f, -NIDEC_MAX,  NIDEC_MAX);
PIDController pidYaw   (0.8f, 0.005f, 0.05f, -NIDEC_MAX,  NIDEC_MAX);
PIDController pidDrive (1.2f, 0.02f,  0.15f, -255,         255);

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

// ─── Slew limiter state ───────────────────────────────────────
// Ramp speed slowly to avoid Nidec instability on step changes
int currentFL = 0;
int currentFR = 0;
#define SLEW_RATE 10   // max change per loop — keep low for Nidec

// ═══════════════════════════════════════════════════════════════
// MOTOR HELPERS
// ═══════════════════════════════════════════════════════════════

void setFlywheelL(int speed) {
    speed = constrain(speed, -NIDEC_MAX, NIDEC_MAX);
    if (speed == 0)
        flywheelL.motorControl(0, NidecMotor::STOP);
    else if (speed > 0)
        flywheelL.motorControl(speed, NidecMotor::FORWARD);
    else
        flywheelL.motorControl(-speed, NidecMotor::BACKWARD);
}

void setFlywheelR(int speed) {
    speed = constrain(speed, -NIDEC_MAX, NIDEC_MAX);
    if (speed == 0)
        flywheelR.motorControl(0, NidecMotor::STOP);
    else if (speed > 0)
        flywheelR.motorControl(speed, NidecMotor::FORWARD);
    else
        flywheelR.motorControl(-speed, NidecMotor::BACKWARD);
}

void setDriveWheel(int speed) {
    speed = constrain(speed, -255, 255);
    digitalWrite(MOTOR_DW_IN1, speed >= 0 ? LOW  : HIGH);
    digitalWrite(MOTOR_DW_IN2, speed >= 0 ? HIGH : LOW);
    ledcWrite(PWM_CH_DW, abs(speed));
    Serial.printf("[DW] IN1:%d IN2:%d PWM:%d\n",
        digitalRead(MOTOR_DW_IN1),
        digitalRead(MOTOR_DW_IN2),
        abs(speed));
}

void stopAll() {
    flywheelL.motorControl(0, NidecMotor::STOP);
    flywheelR.motorControl(0, NidecMotor::STOP);
    digitalWrite(MOTOR_DW_IN1, LOW);
    digitalWrite(MOTOR_DW_IN2, LOW);
    ledcWrite(PWM_CH_DW, 0);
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

    // Ramp up slowly — Nidec is unstable on step changes
    for (int i = 0; i <= 150; i += 5) {
        setFlywheelL(i);
        setFlywheelR(i);
        delay(20);
    }
    setDriveWheel(120);
    delay(3000);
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
            gotPacket = true;
            break;
        }
    }
    if (!gotPacket)
        Serial.println("[TEST]   WARN — no Pi packet (OK if Pi not running yet).");

    Serial.println("\n[TEST] Self-test complete. Entering main loop.\n");
}

void selfMotorTest() {
    Serial.println("\n=== MOTOR DIRECTION TEST ===\n");

    // ── Flywheels FORWARD ────────────────────────────────────
    Serial.println("[TEST] Flywheels FORWARD...");
    for (int i = 0; i <= 150; i += 5) {
        setFlywheelL(i);
        setFlywheelR(i);
        delay(20);
    }
    delay(2000);
    stopAll();
    delay(500);

    // ── Flywheels BACKWARD ───────────────────────────────────
    Serial.println("[TEST] Flywheels BACKWARD...");
    for (int i = 0; i >= -150; i -= 5) {
        setFlywheelL(i);
        setFlywheelR(i);
        delay(20);
    }
    delay(2000);
    stopAll();
    delay(500);

    // ── Drive wheel FORWARD ──────────────────────────────────
    Serial.println("[TEST] Drive wheel FORWARD...");
    setDriveWheel(150);
    delay(2000);
    setDriveWheel(0);
    delay(500);

    // ── Drive wheel BACKWARD ─────────────────────────────────
    Serial.println("[TEST] Drive wheel BACKWARD...");
    setDriveWheel(-150);
    delay(2000);
    setDriveWheel(0);
    delay(500);

    Serial.println("\n=== TEST COMPLETE ===\n");
}
// ═══════════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════════

void setup() {
    Serial.begin(115200);
    while (!Serial) delay(10);  // wait for USB CDC to connect
    delay(500); 

    // Drive wheel H-bridge pins
    pinMode(MOTOR_DW_IN1, OUTPUT);
    pinMode(MOTOR_DW_IN2, OUTPUT);

    // Drive wheel PWM
    ledcSetup(PWM_CH_DW, PWM_FREQ_DW, PWM_RES);
    ledcAttachPin(MOTOR_DW_ENA, PWM_CH_DW);

    // Nidec motors init (library handles their own PWM setup)
    flywheelL.begin();
    flywheelR.begin();

    stopAll();

    // Subsystems
    imu.begin();
    encoders.begin();
    comms.begin();

    // selfTest();
    selfMotorTest();
}

// ═══════════════════════════════════════════════════════════════
// MAIN LOOP
// ═══════════════════════════════════════════════════════════════

void loop() {
    selfMotorTest();
    // ── 1. Read sensors ───────────────────────────────────────
    IMU::Data imuData = imu.read();
    encoders.updateAll();

    // ── 2. Handle Pi commands ─────────────────────────────────
    PiCommand cmd = comms.poll();
    if (cmd.type == PiCommand::PID_UPDATE) {
        if      (strcmp(cmd.axis, "roll")  == 0) pidRoll.setGains(cmd.kp, cmd.ki, cmd.kd);
        else if (strcmp(cmd.axis, "yaw")   == 0) pidYaw.setGains(cmd.kp, cmd.ki, cmd.kd);
        else if (strcmp(cmd.axis, "drive") == 0) pidDrive.setGains(cmd.kp, cmd.ki, cmd.kd);
    }
    else if (cmd.type == PiCommand::DRIVE_CMD) {
        driveVx = cmd.vx;
        driveVz = cmd.vz;
    }

    // ── 3. PID control loops ──────────────────────────────────
    if (imuData.valid) {

        // Roll PID — setpoint 0 = upright
        float rollOut = pidRoll.compute(0.0f, imuData.roll);

        // Yaw PID — setpoint from WASD turn input
        float yawOut = pidYaw.compute(driveVz * 90.0f, imuData.yaw);

        // Drive PID — setpoint from WASD forward input
        float driveOut = pidDrive.compute(
            driveVx * 300.0f,
            encoders.getDriveWheel_RPM()
        );

        // ── 4. Mix and slew-limit flywheel outputs ────────────
        int targetFL = (int)constrain(rollOut - yawOut, -NIDEC_MAX, NIDEC_MAX);
        int targetFR = (int)constrain(rollOut + yawOut, -NIDEC_MAX, NIDEC_MAX);

        // Slew limit — ramp slowly to avoid Nidec step-change instability
        currentFL += constrain(targetFL - currentFL, -SLEW_RATE, SLEW_RATE);
        currentFR += constrain(targetFR - currentFR, -SLEW_RATE, SLEW_RATE);

        setFlywheelL(currentFL);
        setFlywheelR(currentFR);
        setDriveWheel((int)driveOut);

        // ── 5. Send telemetry to Pi at 50Hz ───────────────────
        comms.sendTelemetry(
            imuData.roll, imuData.pitch, imuData.yaw,
            encoders.getDriveWheel_RPM(),
            encoders.getFlywheelL_RPM(),
            encoders.getFlywheelR_RPM()
        );

        // ── 6. Debug at 5Hz ───────────────────────────────────
        static unsigned long lastPrint = 0;
        if (millis() - lastPrint > 200) {
            lastPrint = millis();
            Serial.printf(
                "[LOOP] roll:%+.1f pitch:%+.1f yaw:%+.1f | "
                "dRPM:%.0f flL:%.0f flR:%.0f | "
                "target:(%d,%d) actual:(%d,%d) dw:%d\n",
                imuData.roll, imuData.pitch, imuData.yaw,
                encoders.getDriveWheel_RPM(),
                encoders.getFlywheelL_RPM(),
                encoders.getFlywheelR_RPM(),
                targetFL, targetFR,
                currentFL, currentFR,
                (int)driveOut
            );
        }
    }
}