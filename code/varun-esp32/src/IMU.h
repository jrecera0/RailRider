#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <MPU6050.h>   // electroniccats/MPU6050

// ─── I2C pins (ESP32-S3) ──────────────────────────────────────
// MPU-6050 default I2C address: 0x68 (AD0 low) or 0x69 (AD0 high)
#define IMU_SDA  13
#define IMU_SCL  14

class IMU {
public:
    struct Data {
        float roll;    // degrees
        float pitch;   // degrees
        float yaw;     // degrees (gyro-integrated, drifts over time)
        float gx;      // raw gyro x °/s
        float gy;      // raw gyro y °/s
        float gz;      // raw gyro z °/s
        bool  valid;
    };

    bool begin();
    Data read();
    bool isConnected() { return _connected; }

private:
    MPU6050 _mpu;
    bool    _connected = false;

    // Complementary filter state
    float _roll  = 0.0f;
    float _pitch = 0.0f;
    float _yaw   = 0.0f;
    unsigned long _lastUs = 0;

    // Low-pass filter for gyro
    float _filtGx = 0.0f;
    float _filtGy = 0.0f;
    float _filtGz = 0.0f;

    static constexpr float ALPHA     = 0.98f;   // complementary filter weight
    static constexpr float GYRO_LP   = 0.85f;   // gyro low-pass filter weight
};