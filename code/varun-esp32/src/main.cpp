#include <Arduino.h>
#include "IMU.h"
#include "Encoder.h"
#include "PID.h"
#include "Comms.h"

// ─── Motor output pins ─────────────────────────────────────────
// Nidec 24H flywheel motors — single PWM pin each
// These accept 1–5 kHz PWM, duty cycle controls speed
#define MOTOR_FL_PWM  4    // Flywheel L
#define MOTOR_FR_PWM  5    // Flywheel R

// JGB37-520 drive wheel — via L298N H-bridge
#define MOTOR_DW_IN1  6
#define MOTOR_DW_IN2  7
#define MOTOR_DW_ENA  8    // PWM enable

// ─── PWM channels ─────────────────────────────────────────────
#define PWM_CH_FL  0
#define PWM_CH_FR  1
#define PWM_CH_DW  2
#define PWM_FREQ_NIDEC  3000   // Hz — Nidec 24H recommended range 1–5kHz
#define PWM_FREQ_DC     1000   // Hz — JGB37-520
#define PWM_RES         8      // 8-bit → 0–255

// ─── PID instances ─────────────────────────────────────────────
//                          kP    kI      kD    outMin  outMax
PIDController pidRoll  (1.0f, 0.01f, 0.10f, -255,   255);
PIDController pidYaw   (0.8f, 0.005f,0.05f, -255,   255);
PIDController pidDrive (1.2f, 0.02f, 0.15f, -255,   255);

// ─── Subsystem objects ─────────────────────────────────────────
IMU      imu;
Encoders encoders;
Comms    comms;

// ─── Runtime state ─────────────────────────────────────────────
float driveVx = 0.0f;   // from Pi WASD: forward/back
float driveVz = 0.0f;   // from Pi WASD: turn

// ═══════════════════════════════════════════════════════════════
// MOTOR OUTPUT HELPERS
// ═══════════════════════════════════════════════════════════════

// Nidec 24H: duty 0 = full speed, 255 = stop (active-low PWM)
// If your unit runs opposite, swap the mapping below
void setFlywheelL(int speed) {
    speed = constrain(abs(speed), 0, 255);
    ledcWrite(PWM_CH_FL, 255 - speed);   // invert for active-low
}

void setFlywheelR(int speed) {
    speed = constrain(abs(speed), 0, 255);
    ledcWrite(PWM_CH_FR, 255 - speed);
}

void setDriveWheel(int speed) {
    speed = constrain(speed, -255, 255);
    digitalWrite(MOTOR_DW_IN1, speed >= 0 ? LOW  : HIGH);
    digitalWrite(MOTOR_DW_IN2, speed >= 0 ? HIGH : LOW);
    ledcWrite(PWM_CH_DW, abs(speed));
}

void stopAll() {
    ledcWrite(PWM_CH_FL, 255);   // Nidec stop = full duty (active-low)
    ledcWrite(PWM_CH_FR, 255);
    digitalWrite(MOTOR_DW_IN1, LOW);
    digitalWrite(MOTOR_DW_IN2, LOW);
    ledcWrite(PWM_CH_DW, 0);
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

    // ── IMU ──
    Serial.println("[TEST] IMU...");
    if (imu.isConnected()) {
        Serial.println("[TEST]   PASS — ICM-20948 connected.");
        // Print 5 readings
        for (int i = 0; i < 5; i++) {
            auto d = imu.read();
            if (d.valid)
                Serial.printf("[TEST]   roll:%.2f pitch:%.2f yaw:%.2f\n",
                              d.roll, d.pitch, d.yaw);
            delay(100);
        }
    } else {
        Serial.println("[TEST]   FAIL — IMU not found. Check SPI wiring.");
    }

    // ── Encoders ──
    Serial.println("[TEST] Encoders — spin motors briefly and check counts...");
    long fl0 = encoders.getFlywheelL_Count();
    long fr0 = encoders.getFlywheelR_Count();
    long dw0 = encoders.getDriveWheel_Count();

    // Brief motor pulse
    setFlywheelL(120);
    setFlywheelR(120);
    setDriveWheel(120);
    delay(600);
    stopAll();
    delay(200);

    encoders.updateAll();
    long dfl = encoders.getFlywheelL_Count() - fl0;
    long dfr = encoders.getFlywheelR_Count() - fr0;
    long ddw = encoders.getDriveWheel_Count() - dw0;

    Serial.printf("[TEST]   Flywheel L: %ld counts %s\n", dfl, dfl != 0 ? "✓" : "✗ (check wiring)");
    Serial.printf("[TEST]   Flywheel R: %ld counts %s\n", dfr, dfr != 0 ? "✓" : "✗ (check wiring)");
    Serial.printf("[TEST]   Drive wheel: %ld counts %s\n", ddw, ddw != 0 ? "✓" : "✗ (check wiring)");

    // ── UART ──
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

// ═══════════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════════

void setup() {
    Serial.begin(115200);
    delay(3000);
    delay(1000);

    // Motor pins
    pinMode(MOTOR_DW_IN1, OUTPUT);
    pinMode(MOTOR_DW_IN2, OUTPUT);

    // PWM channels
    ledcSetup(PWM_CH_FL, PWM_FREQ_NIDEC, PWM_RES);
    ledcSetup(PWM_CH_FR, PWM_FREQ_NIDEC, PWM_RES);
    ledcSetup(PWM_CH_DW, PWM_FREQ_DC,    PWM_RES);
    ledcAttachPin(MOTOR_FL_PWM, PWM_CH_FL);
    ledcAttachPin(MOTOR_FR_PWM, PWM_CH_FR);
    ledcAttachPin(MOTOR_DW_ENA, PWM_CH_DW);

    stopAll();

    // Subsystems
    imu.begin();
    encoders.begin();
    comms.begin();

    selfTest();
}

// ═══════════════════════════════════════════════════════════════
// MAIN LOOP
// ═══════════════════════════════════════════════════════════════

void loop() {
    // ── 1. Read sensors ────────────────────────────────────────
    IMU::Data imuData = imu.read();
    encoders.updateAll();

    // ── 2. Handle Pi commands ──────────────────────────────────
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

    // ── 3. PID control loops ───────────────────────────────────
    if (imuData.valid) {

        // Roll PID → symmetric flywheel speed (resist tipping)
        // Setpoint 0 = upright
        float rollOut = pidRoll.compute(0.0f, imuData.roll);

        // Yaw PID → differential flywheel speed (turn correction)
        // When driving, setpoint comes from driveVz
        float yawSetpoint = driveVz * 90.0f;   // scale to degrees
        float yawOut      = pidYaw.compute(yawSetpoint, imuData.yaw);

        // Drive PID → drive wheel speed
        // vx from WASD maps to RPM setpoint
        float driveSetpoint = driveVx * 300.0f;   // scale to RPM
        float driveOut      = pidDrive.compute(driveSetpoint,
                                               encoders.getDriveWheel_RPM());

        // ── 4. Mix outputs to motors ───────────────────────────
        // Flywheels: roll correction ± yaw differential
        int flSpeed = (int)constrain(rollOut - yawOut, -255, 255);
        int frSpeed = (int)constrain(rollOut + yawOut, -255, 255);

        setFlywheelL(flSpeed);
        setFlywheelR(frSpeed);
        setDriveWheel((int)driveOut);

        // ── 5. Send telemetry to Pi at 50Hz ───────────────────
        comms.sendTelemetry(
            imuData.roll, imuData.pitch, imuData.yaw,
            encoders.getDriveWheel_RPM(),
            encoders.getFlywheelL_RPM(),
            encoders.getFlywheelR_RPM()
        );

        // ── 6. Debug print at 5Hz ─────────────────────────────
        static unsigned long lastPrint = 0;
        if (millis() - lastPrint > 200) {
            lastPrint = millis();
            Serial.printf(
                "[LOOP] roll:%+.1f pitch:%+.1f yaw:%+.1f | "
                "driveRPM:%.0f flL:%.0f flR:%.0f | "
                "out: fl:%d fr:%d dw:%d\n",
                imuData.roll, imuData.pitch, imuData.yaw,
                encoders.getDriveWheel_RPM(),
                encoders.getFlywheelL_RPM(),
                encoders.getFlywheelR_RPM(),
                flSpeed, frSpeed, (int)driveOut
            );
        }
    }
}
