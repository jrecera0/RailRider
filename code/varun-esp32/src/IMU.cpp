#include "IMU.h"
#include <SPI.h>

bool IMU::begin() {
    SPI.begin(IMU_SCK, IMU_MISO, IMU_MOSI, IMU_CS);
    _icm.begin(IMU_CS, SPI, IMU_SPI_FREQ);

    if (_icm.status != ICM_20948_Stat_Ok) {
        Serial.printf("[IMU] Init failed — status %d. Check SPI wiring.\n", _icm.status);
        Serial.println("[IMU]   CS   → GPIO " + String(IMU_CS));
        Serial.println("[IMU]   SCK  → GPIO " + String(IMU_SCK));
        Serial.println("[IMU]   MOSI → GPIO " + String(IMU_MOSI));
        Serial.println("[IMU]   MISO → GPIO " + String(IMU_MISO));
        _connected = false;
        return false;
    }

    // Set gyro full scale ±500 dps and accel ±4g
    _icm.setFullScaleRangeGyro(dps500);
    _icm.setFullScaleRangeAccel(gpm4);

    // Set sample rate divisor (0 = max rate ~1.1kHz, higher = slower)
    _icm.setDLPFcfgGyro(ICM_20948_GYRO_CONFIG_1, ICM_20948_DLPF_CFG_BYPASS);

    _lastUs    = micros();
    _connected = true;
    Serial.println("[IMU] ICM-20948 connected via SPI.");
    return true;
}

IMU::Data IMU::read() {
    Data out;
    out.valid = false;

    if (!_connected) return out;

    if (_icm.dataReady()) {
        _icm.getAGMT();
    } else {
        return out;
    }

    // Raw gyro in °/s
    float gx = _icm.gyrX();
    float gy = _icm.gyrY();
    float gz = _icm.gyrZ();

    // Raw accel in g
    float ax = _icm.accX();
    float ay = _icm.accY();
    float az = _icm.accZ();

    // Time delta
    unsigned long nowUs = micros();
    float dt = (nowUs - _lastUs) / 1e6f;
    _lastUs  = nowUs;

    if (dt <= 0.0f || dt > 0.5f) {
        // Skip bad dt (first call or stall)
        out.gx = gx; out.gy = gy; out.gz = gz;
        out.valid = true;
        return out;
    }

    // ── Complementary filter ───────────────────────────────────
    // Accelerometer angle estimates (noisy but drift-free)
    float accelRoll  =  atan2f(ay, az) * RAD_TO_DEG;
    float accelPitch = -atan2f(ax, sqrtf(ay*ay + az*az)) * RAD_TO_DEG;

    // Fuse: gyro integration (fast) + accel correction (slow)
    _roll  = ALPHA * (_roll  + gx * dt) + (1.0f - ALPHA) * accelRoll;
    _pitch = ALPHA * (_pitch + gy * dt) + (1.0f - ALPHA) * accelPitch;
    _yaw  += gz * dt;   // yaw has no absolute reference — gyro-only

    out.roll  = _roll;
    out.pitch = _pitch;
    out.yaw   = _yaw;
    out.gx    = gx;
    out.gy    = gy;
    out.gz    = gz;
    out.valid = true;
    return out;
}
