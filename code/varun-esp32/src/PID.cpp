#include "PID.h"

PIDController::PIDController(float kp, float ki, float kd,
                             float outMin, float outMax,
                             float integralLimit)
    : _kp(kp), _ki(ki), _kd(kd),
      _outMin(outMin), _outMax(outMax),
      _integralLimit(integralLimit) {}

float PIDController::compute(float setpoint, float measured) {
    unsigned long nowUs = micros();
    float dt = (_lastUs == 0) ? 0.01f : (nowUs - _lastUs) / 1e6f;
    _lastUs  = nowUs;

    // Clamp dt to avoid wild outputs after a pause
    dt = constrain(dt, 0.001f, 0.1f);

    float error = setpoint - measured;

    // ── Proportional ────────────────────────────────────────────
    float P = _kp * error;

    // ── Integral with anti-windup clamping ──────────────────────
    _integral += error * dt;
    _integral  = constrain(_integral, -_integralLimit, _integralLimit);
    float I    = _ki * _integral;

    // ── Derivative (on measurement, not error — avoids kick) ────
    float D = -_kd * (error - _lastError) / dt;

    _lastError = error;

    // ── Output ──────────────────────────────────────────────────
    float output  = constrain(P + I + D, _outMin, _outMax);
    _lastOutput   = output;
    return output;
}

void PIDController::setGains(float kp, float ki, float kd) {
    _kp = kp;
    _ki = ki;
    _kd = kd;
    reset();   // reset integrator on gain change to avoid windup jump
    Serial.printf("[PID] Gains updated — kP:%.3f kI:%.4f kD:%.3f\n", kp, ki, kd);
}

void PIDController::reset() {
    _integral  = 0.0f;
    _lastError = 0.0f;
    _lastUs    = 0;
}
