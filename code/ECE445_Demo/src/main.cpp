#include <Arduino.h>
/*
 * ESP32-S3 + L298N — Standalone Motor Test
 * 
 * No Pi, no UART. Just verifies motors spin correctly.
 * Watch Serial Monitor at 115200 baud to follow along.
 * 
 * Test sequence:
 *   1. Motor A forward
 *   2. Motor A backward
 *   3. Motor B forward
 *   4. Motor B backward
 *   5. Both forward — slow
 *   6. Both forward — fast
 *   7. Stop
 *   (repeats)
 */

// ─── Motor A (Left) ────────────────────────────────────────────
#define IN1 4
#define IN2 5
#define ENA 6

// ─── Motor B (Right) ───────────────────────────────────────────
#define IN3 7
#define IN4 8
#define ENB 9

// ─── PWM Config ────────────────────────────────────────────────
#define PWM_CH_A  0
#define PWM_CH_B  1
#define PWM_FREQ  1000
#define PWM_RES   8      // 0–255

// ───────────────────────────────────────────────────────────────

void motorA(int speed, bool forward) {
  digitalWrite(IN1, forward ? LOW  : HIGH);
  digitalWrite(IN2, forward ? HIGH : LOW);
  ledcWrite(PWM_CH_A, abs(speed));
}

void motorB(int speed, bool forward) {
  digitalWrite(IN3, forward ? LOW  : HIGH);
  digitalWrite(IN4, forward ? HIGH : LOW);
  ledcWrite(PWM_CH_B, abs(speed));
}

void stopAll() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  ledcWrite(PWM_CH_A, 0);
  ledcWrite(PWM_CH_B, 0);
}

// ───────────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Motor Test Starting ===");

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  ledcSetup(PWM_CH_A, PWM_FREQ, PWM_RES);
  ledcSetup(PWM_CH_B, PWM_FREQ, PWM_RES);
  ledcAttachPin(ENA, PWM_CH_A);
  ledcAttachPin(ENB, PWM_CH_B);

  stopAll();
}

void loop() {

  // ── Test 1: Motor A forward ──────────────────────────────────
  Serial.println("Test 1: Motor A — FORWARD");
  motorA(200, true);
  delay(2000);
  stopAll();
  delay(500);

  // ── Test 2: Motor A backward ─────────────────────────────────
  Serial.println("Test 2: Motor A — BACKWARD");
  motorA(200, false);
  delay(2000);
  stopAll();
  delay(500);

  // ── Test 3: Motor B forward ──────────────────────────────────
  Serial.println("Test 3: Motor B — FORWARD");
  motorB(200, true);
  delay(2000);
  stopAll();
  delay(500);

  // ── Test 4: Motor B backward ─────────────────────────────────
  Serial.println("Test 4: Motor B — BACKWARD");
  motorB(200, false);
  delay(2000);
  stopAll();
  delay(500);

  // ── Test 5: Both motors — slow ───────────────────────────────
  Serial.println("Test 5: Both motors — SLOW (speed 100)");
  motorA(100, true);
  motorB(100, true);
  delay(2000);
  stopAll();
  delay(500);

  // ── Test 6: Both motors — fast ───────────────────────────────
  Serial.println("Test 6: Both motors — FAST (speed 220)");
  motorA(220, true);
  motorB(220, true);
  delay(2000);
  stopAll();
  delay(500);

  // ── Test 7: Ramp up speed on both ───────────────────────────
  Serial.println("Test 7: Ramp up speed 100 → 255");
  for (int s = 100; s <= 255; s += 5) {
    motorA(s, true);
    motorB(s, true);
    Serial.printf("  Speed: %d\n", s);
    delay(100);
  }
  stopAll();
  delay(1000);

  Serial.println("--- Cycle complete, restarting ---\n");
}
