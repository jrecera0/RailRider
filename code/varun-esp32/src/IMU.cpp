#include "IMU.h"

bool IMU::begin() {
    Wire.begin(IMU_SDA, IMU_SCL);
    _mpu.initialize();

    if (!_mpu.testConnection()) {
        Serial.println("[IMU] MPU-6050 not found!");
        Serial.println("[IMU]   Check: SDA → GPIO13, SCL → GPIO14");
        Serial.println("[IMU]   Check: VCC → 3.3V, GND → GND");
        Serial.println("[IMU]   Check: AD0 pin is LOW (address 0x68)");
        _connected = false;
        return false;
    }

    // Set gyro range ±500 °/s and accel range ±4g
    _mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_500);
    _mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_4);

    // Set DLPF to 42Hz — filters vibration noise from motors
    _mpu.setDLPFMode(MPU6050_DLPF_BW_42);

    _lastUs    = micros();
    _connected = true;
    Serial.println("[IMU] MPU-6050 connected via I2C.");
    Serial.printf("[IMU]   SDA → GPIO%d, SCL → GPIO%d\n", IMU_SDA, IMU_SCL);
    return true;
}

IMU::Data IMU::read() {
    Data out;
    out.valid = false;

    if (!_connected) return out;

    // Read raw values
    int16_t ax, ay, az, gx, gy, gz;
    _mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    // Convert to physical units
    // Accel: ±4g range → 8192 LSB/g
    float accX = ax / 8192.0f;
    float accY = ay / 8192.0f;
    float accZ = az / 8192.0f;

    // Gyro: ±500 dps range → 65.5 LSB/°/s
    float rawGx = gx / 65.5f;
    float rawGy = gy / 65.5f;
    float rawGz = gz / 65.5f;

    // Low-pass filter on gyro to reduce motor vibration noise
    _filtGx = GYRO_LP * _filtGx + (1.0f - GYRO_LP) * rawGx;
    _filtGy = GYRO_LP * _filtGy + (1.0f - GYRO_LP) * rawGy;
    _filtGz = GYRO_LP * _filtGz + (1.0f - GYRO_LP) * rawGz;

    // Time delta
    unsigned long nowUs = micros();
    float dt = (_lastUs == 0) ? 0.01f : (nowUs - _lastUs) / 1e6f;
    _lastUs  = nowUs;
    dt = constrain(dt, 0.001f, 0.1f);

    // ── Complementary filter ──────────────────────────────────
    // Accel gives absolute roll/pitch (noisy, drift-free)
    float accelRoll  =  atan2f(accY, accZ) * RAD_TO_DEG;
    float accelPitch = -atan2f(accX, sqrtf(accY*accY + accZ*accZ)) * RAD_TO_DEG;

    // Fuse gyro (fast) with accel (slow drift correction)
    _roll  = ALPHA * (_roll  + _filtGx * dt) + (1.0f - ALPHA) * accelRoll;
    _pitch = ALPHA * (_pitch + _filtGy * dt) + (1.0f - ALPHA) * accelPitch;
    _yaw  += _filtGz * dt;   // gyro only — no absolute reference

    out.roll  = _roll;
    out.pitch = _pitch;
    out.yaw   = _yaw;
    out.gx    = _filtGx;
    out.gy    = _filtGy;
    out.gz    = _filtGz;
    out.valid = true;
    return out;
}