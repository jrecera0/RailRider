/*
 * ECE 445 — RailRider Control Loop
 * ESP32-S3 WROOM-1 + L298N + MPU-6050
 *
 * UART packet from Pi (CSV, newline-terminated):
 *   "frame_w,frame_h,bbox_x,bbox_y,bbox_w,bbox_h\n"
 *   bbox_x/y = top-left corner of bounding box
 *   Send "-1,-1,-1,-1,-1,-1\n" when no tag detected
 *
 * Control logic:
 *   1. Speed    — bbox area ratio → how fast to drive forward
 *   2. Steering — bbox center offset from frame center → turn left/right
 *   3. Gyro     — yaw rate from MPU-6050 → correct straight-line drift
 */

#include <Arduino.h>
#include <Wire.h>
#include <MPU6050.h>
#include <HardwareSerial.h>

// ─── UART from Raspberry Pi ────────────────────────────────────
HardwareSerial SerialPort(2);  // UART2
#define RX_PIN  18
#define TX_PIN  17
#define PI_BAUD 115200

// ─── Motor A (Left) ────────────────────────────────────────────
#define IN1 4
#define IN2 5
#define ENA 6

// ─── Motor B (Right) ───────────────────────────────────────────
#define IN3 7
#define IN4 8
#define ENB 9

// ─── MPU-6050 I2C Pins ─────────────────────────────────────────
#define SDA_PIN 13
#define SCL_PIN 14

// ─── PWM Config ────────────────────────────────────────────────
#define PWM_CH_A  0
#define PWM_CH_B  1
#define PWM_FREQ  1000
#define PWM_RES   8      // 0–255

// ─── Speed Tuning ──────────────────────────────────────────────
#define RATIO_STOP      0.24f
#define RATIO_SLOW      0.16f
#define RATIO_VERY_FAR  0.07f
#define SPEED_VERY_FAST 220
#define SPEED_FAST      185
#define SPEED_SLOW      80
#define SPEED_MIN       80

// ─── Steering Tuning ───────────────────────────────────────────
#define STEER_DEADZONE  0.10f
#define STEER_MAX_TRIM  50

// ─── Gyro Drift Correction ─────────────────────────────────────
#define GYRO_KP  0.5f

// ─── Safety Timeout ────────────────────────────────────────────
#define TIMEOUT_MS 300
#define DETECTION_HOLD_NEAR_MS  120
#define DETECTION_HOLD_FAR_MS   1200

// ─── Self-test motor pulse duration ────────────────────────────
#define MOTOR_TEST_MS 600   // how long each motor spins during self-test

// ───────────────────────────────────────────────────────────────

MPU6050 mpu;
unsigned long lastPacketTime = 0;
unsigned long lastDetectionTime = 0;
float lastAreaRatio = 1.0f;

// ═══════════════════════════════════════════════════════════════
// MOTOR HELPERS
// ═══════════════════════════════════════════════════════════════

void driveMotorA(int speed) {
  speed = constrain(speed, -255, 255);
  digitalWrite(IN1, speed >= 0 ? LOW  : HIGH);
  digitalWrite(IN2, speed >= 0 ? HIGH : LOW);
  ledcWrite(PWM_CH_A, abs(speed));
}

void driveMotorB(int speed) {
  speed = constrain(speed, -255, 255);
  digitalWrite(IN3, speed >= 0 ? LOW  : HIGH);
  digitalWrite(IN4, speed >= 0 ? HIGH : LOW);
  ledcWrite(PWM_CH_B, abs(speed));
}

void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  ledcWrite(PWM_CH_A, 0);
  ledcWrite(PWM_CH_B, 0);
}

// ═══════════════════════════════════════════════════════════════
// GYRO HELPER
// ═══════════════════════════════════════════════════════════════

float readYawRate() {
  int16_t gx, gy, gz;
  mpu.getRotation(&gx, &gy, &gz);
  return gz / 131.0f;
}

// ═══════════════════════════════════════════════════════════════
// SELF-TESTS — called once from setup()
// ═══════════════════════════════════════════════════════════════

void testMotors() {
  Serial.println("\n[MOTOR TEST] Starting...");
  Serial.println("  Watch your wheels — each should spin briefly.");

  Serial.println("  Motor A — FORWARD");
  driveMotorA(180);
  delay(MOTOR_TEST_MS);
  stopMotors();
  delay(300);

  Serial.println("  Motor A — BACKWARD");
  driveMotorA(-180);
  delay(MOTOR_TEST_MS);
  stopMotors();
  delay(300);

  Serial.println("  Motor B — FORWARD");
  driveMotorB(180);
  delay(MOTOR_TEST_MS);
  stopMotors();
  delay(300);

  Serial.println("  Motor B — BACKWARD");
  driveMotorB(-180);
  delay(MOTOR_TEST_MS);
  stopMotors();
  delay(300);

  Serial.println("  Both motors — FORWARD");
  driveMotorA(180);
  driveMotorB(180);
  delay(MOTOR_TEST_MS);
  stopMotors();

  Serial.println("[MOTOR TEST] Done. Check Serial for any missing steps.");
  Serial.println("  If a motor didn't spin: check IN/ENA wiring and jumpers.");
  Serial.println("  If a motor spun wrong way: swap its OUT wires on L298N.\n");
}

// ───────────────────────────────────────────────────────────────

void testMPU6050() {
  Serial.println("[MPU-6050 TEST] Starting...");

  if (!mpu.testConnection()) {
    Serial.println("  FAIL — MPU-6050 not found!");
    Serial.println("  Check: SDA → GPIO13, SCL → GPIO14, VCC → 3.3V, GND → GND");
    Serial.println("  Check: I2C address is 0x68 (AD0 pin low)\n");
    return;
  }

  Serial.println("  PASS — MPU-6050 connected.");

  // Print 10 gyro readings so you can verify it responds to movement
  Serial.println("  Reading yaw rate for 2 seconds — try rotating the board:");
  for (int i = 0; i < 20; i++) {
    int16_t gx, gy, gz;
    mpu.getRotation(&gx, &gy, &gz);
    float yaw = gz / 131.0f;
    Serial.printf("    gz raw: %6d  →  yaw rate: %+.2f °/s\n", gz, yaw);
    delay(100);
  }
  Serial.println("[MPU-6050 TEST] Done. Yaw values should change when you rotate the board.\n");
}

// ───────────────────────────────────────────────────────────────

void testUART() {
  Serial.println("[UART TEST] Waiting 5 seconds for a packet from Pi...");
  Serial.println("  Expected format: frame_w,frame_h,bbox_x,bbox_y,bbox_w,bbox_h");
  Serial.println("  No-detection format: -1,-1,-1,-1,-1,-1");

  unsigned long start = millis();
  bool received = false;

  while (millis() - start < 5000) {
    if (SerialPort.available()) {
      String line = SerialPort.readStringUntil('\n');
      line.trim();
      Serial.printf("  PASS — received: \"%s\"\n", line.c_str());
      received = true;
      break;
    }
  }

  if (!received) {
    Serial.println("  WARN — no packet received in 5s.");
    Serial.println("  This is OK if the Pi isn't running yet.");
    Serial.println("  Check: Pi TX → GPIO18, shared GND, baud rate = 9600");
  }
  Serial.println("[UART TEST] Done.\n");
}

// ═══════════════════════════════════════════════════════════════
// PACKET PARSER
// ═══════════════════════════════════════════════════════════════

struct Detection {
  int frame_w, frame_h;
  int bbox_x,  bbox_y;
  int bbox_w,  bbox_h;
};

bool parseLine(String line, Detection &d) {
  char buf[128];
  line.toCharArray(buf, sizeof(buf));

  int vals[6];
  int idx = 0;
  char *token = strtok(buf, ",");
  while (token != NULL && idx < 6) {
    vals[idx++] = atoi(token);
    token = strtok(NULL, ",");
  }

  if (idx < 6)      return false;
  if (vals[0] <= 0) return false;

  d.frame_w = vals[0]; d.frame_h = vals[1];
  d.bbox_x  = vals[2]; d.bbox_y  = vals[3];
  d.bbox_w  = vals[4]; d.bbox_h  = vals[5];
  return true;
}

// ═══════════════════════════════════════════════════════════════
// CONTROL LOOP
// ═══════════════════════════════════════════════════════════════

void runControlLoop(Detection &d, float yawRate) {

  // 1. Speed from bbox area ratio
  float areaRatio = (float)(d.bbox_w * d.bbox_h)
                  / (float)(d.frame_w * d.frame_h);
  lastAreaRatio = areaRatio;

  int baseSpeed;
  if (areaRatio >= RATIO_STOP) {
    Serial.printf("[CTRL] STOP — ratio %.3f >= %.3f\n", areaRatio, RATIO_STOP);
    stopMotors();
    return;
  } else if (areaRatio >= RATIO_SLOW) {
    baseSpeed = SPEED_SLOW;
  } else if (areaRatio <= RATIO_VERY_FAR) {
    baseSpeed = SPEED_VERY_FAST;
  } else {
    baseSpeed = SPEED_FAST;
  }

  // 2. Steering from bbox center horizontal offset
  float tagCenterX = (d.bbox_x + d.bbox_w / 2.0f) / d.frame_w;
  float offset     = tagCenterX - 0.5f;

  int steerTrim = 0;
  if (abs(offset) > STEER_DEADZONE) {
    steerTrim = (int)(offset * STEER_MAX_TRIM * 2.0f);
    steerTrim = constrain(steerTrim, -STEER_MAX_TRIM, STEER_MAX_TRIM);
  }

  // 3. Gyro drift correction
  int gyroCorrectionA = (int)(-yawRate * GYRO_KP);
  int gyroCorrectionB = (int)( yawRate * GYRO_KP);

  // 4. Combine
  int speedA = constrain(baseSpeed - steerTrim + gyroCorrectionA, SPEED_MIN, 255);
  int speedB = constrain(baseSpeed + steerTrim + gyroCorrectionB, SPEED_MIN, 255);

  //Serial.printf("[CTRL] ratio:%.3f offset:%+.2f yaw:%+.1f | A:%3d B:%3d\n",
  //              areaRatio, offset, yawRate, speedA, speedB);

  driveMotorA(speedA);
  driveMotorB(speedB);
}

// ═══════════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  delay(1000);  // give Serial Monitor time to connect
  Serial.println("╔══════════════════════════════════════╗");
  Serial.println("║     RailRider — System Self-Test     ║");
  Serial.println("╚══════════════════════════════════════╝\n");

  // Motor pins
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  // PWM
  ledcSetup(PWM_CH_A, PWM_FREQ, PWM_RES);
  ledcSetup(PWM_CH_B, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENA, PWM_CH_A);
  ledcAttachPin(ENB, PWM_CH_B);
  stopMotors();

  // MPU-6050
  Wire.begin(SDA_PIN, SCL_PIN);
  mpu.initialize();

  // UART
  SerialPort.begin(PI_BAUD, SERIAL_8N1, RX_PIN, TX_PIN);
  SerialPort.setTimeout(20);

  // ── Run self-tests ──────────────────────────────────────────
  testMotors();
  testMPU6050();
  testUART();

  Serial.println("═══════════════════════════════════════");
  Serial.println("  Self-test complete. Entering main loop.");
  Serial.println("═══════════════════════════════════════\n");

  lastPacketTime = millis();
  lastDetectionTime = millis();
}

// ═══════════════════════════════════════════════════════════════
// MAIN LOOP
// ═══════════════════════════════════════════════════════════════

void loop() {
  if (SerialPort.available()) {
    String line = SerialPort.readStringUntil('\n');
    line.trim();

    Detection d;
    if (parseLine(line, d)) {
      lastPacketTime = millis();
      lastDetectionTime = millis();
      float yawRate = readYawRate();
      runControlLoop(d, yawRate);
    } else {
      Serial.println("[LOOP] No detection");
    }
  }

  unsigned long holdMs =
    (lastAreaRatio <= RATIO_VERY_FAR) ? DETECTION_HOLD_FAR_MS : DETECTION_HOLD_NEAR_MS;

  if (millis() - lastDetectionTime > holdMs) {
    stopMotors();
  }

  // Safety: stop if Pi goes silent
  if (millis() - lastPacketTime > TIMEOUT_MS) {
    stopMotors();
  }
}