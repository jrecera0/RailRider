#pragma once
#include <Arduino.h>

class PIDController {
public:
    PIDController(float kp, float ki, float kd,
                  float outMin, float outMax,
                  float integralLimit = 50.0f);

    // Call once per control loop iteration
    float compute(float setpoint, float measured);

    // Update gains at runtime (from Pi via UART)
    void setGains(float kp, float ki, float kd);
    void setSetpoint(float sp) { _setpoint = sp; }

    // Reset integrator — call when stopping or changing modes
    void reset();

    // Getters for telemetry
    float getKp()        const { return _kp; }
    float getKi()        const { return _ki; }
    float getKd()        const { return _kd; }
    float getSetpoint()  const { return _setpoint; }
    float getError()     const { return _lastError; }
    float getOutput()    const { return _lastOutput; }

private:
    float _kp, _ki, _kd;
    float _outMin, _outMax;
    float _integralLimit;

    float _setpoint    = 0.0f;
    float _integral    = 0.0f;
    float _lastError   = 0.0f;
    float _lastOutput  = 0.0f;
    unsigned long _lastUs = 0;
};
