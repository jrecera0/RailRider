#pragma once
#include <Arduino.h>
#include <ICM_20948.h>

// ─── SPI pin assignments (ESP32-S3) ───────────────────────────
// Flip the ICM-20948 board over to confirm SPI-side labels
#define IMU_CS   10
#define IMU_SCK  12
#define IMU_MOSI 11
#define IMU_MISO 13
#define IMU_SPI_FREQ 5000000   // 5 MHz — safe for ICM-20948

class IMU {
public:
    struct Data {
        float roll;   // degrees — rotation around forward axis
        float pitch;  // degrees — rotation around side axis
        float yaw;    // degrees — rotation around vertical axis
        float gx;     // raw gyro x (°/s)
        float gy;     // raw gyro y (°/s)
        float gz;     // raw gyro z (°/s)
        bool  valid;
    };

    bool  begin();
    Data  read();
    bool  isConnected() { return _connected; }

private:
    ICM_20948_SPI _icm;
    bool          _connected = false;

    // Complementary filter state
    float _roll  = 0.0f;
    float _pitch = 0.0f;
    float _yaw   = 0.0f;
    unsigned long _lastUs = 0;

    static constexpr float ALPHA = 0.98f;   // complementary filter weight
};
