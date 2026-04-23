#include <Arduino.h>
#include "SparkFunLSM6DSO.h"
#include "SPI.h"

//
// PIN MACROS
//
#define FLYMOTOR_FRONT_BRAKE 6
#define FLYMOTOR_FRONT_PWM 4
#define FLYMOTOR_FRONT_DIR 5
#define FLYMOTOR_BACK_BRAKE 9
#define FLYMOTOR_BACK_PWM 7
#define FLYMOTOR_BACK_DIR 8
#define FLYMOTOR_CW 1
#define FLYMOTOR_STOPPED 0
#define FLYMOTOR_CCW -1
#define FLYMOTOR_FREQ 25000
#define FLYMOTOR_RES 10

#define IMU_CS 10
#define IMU_MOSI 11
#define IMU_SCK 12
#define IMU_MISO 13
#define IMU_IN1 47
#define IMU_IN2 48
#define IMU_CLK 10000000U

#if !defined(CONFIG_IDF_TARGET_ESP32)
#define FSPI HSPI
#endif

#define DRIVEMOTOR_IN1 15
#define DRIVEMOTOR_IN2 16
#define DRIVEMOTOR_ENA 21
#define DRIVEMOTOR_PWM_CH1 2
#define DRIVEMOTOR_PWM_CH2 3

// The only consistent behavior I could derive from this is having
// the motors spin to full speed for nearly 4 seconds, before "timing out"
// and stalling rotation. The only way to reset this stall is to brake and
// then send back out a frequency for the motors to try rotating again, but
// in theory... most actions shouldn't take more than 3.75 seconds. Except
// turning. But we'll worry about that later.
class FlywheelMotor {
    private:
        uint8_t _pwmPin;
        uint8_t _dirPin;
        uint8_t _brakePin;
        uint8_t _channel;
        int8_t _state; // 0: stopped, 1: CW, -1: CCW
    public:
        FlywheelMotor(uint8_t pwmPin, uint8_t dirPin, uint8_t brakePin, uint8_t channel) {
            _pwmPin = pwmPin;
            _dirPin = dirPin;
            _brakePin = brakePin;
            _channel = channel;
            pinMode(dirPin, OUTPUT);
            pinMode(brakePin, OUTPUT);
            digitalWrite(_brakePin, HIGH); // brake off
            digitalWrite(_dirPin, LOW); // HIGH CCW, LOW CW when staring directly at shaft

            // could opt for mcpwm but the motors themselves are fundamentally flawed.
            ledcSetup(_channel, FLYMOTOR_FREQ, FLYMOTOR_RES);
            ledcAttachPin(_pwmPin, _channel);
            ledcWrite(_channel, 0);
            _state = FLYMOTOR_STOPPED;
        }

        void rotateCW() {
            if (_state != FLYMOTOR_CW) {
                stop();
                digitalWrite(_dirPin, LOW);
                setFreq(FLYMOTOR_FREQ);
                _state = FLYMOTOR_CW;
            }
        }

        void rotateCCW() {
            if (_state != FLYMOTOR_CCW) {
                stop();
                digitalWrite(_dirPin, HIGH);
                setFreq(FLYMOTOR_FREQ);
                _state = FLYMOTOR_CCW;
            }
        }

        void stop() {
            digitalWrite(_brakePin, LOW);
            delay(1);
            digitalWrite(_brakePin, HIGH);
            _state = FLYMOTOR_STOPPED;
        }

        void setFreq(uint16_t freq) {
            ledcChangeFrequency(_channel, freq, 10);
            ledcWrite(_channel, 512);
        }
};

bool _isInverted = false;

void setSpeed(float percentage) {
    // clamp input to [-1.0, 1.0]
    if (abs(percentage) > 1.0) {
        percentage = percentage > 1.0 ? 1.0 : -1.0;
    }

    // Set the duty cycle for the pwm output
    uint8_t dutyCycle = (uint8_t)constrain(abs(percentage) * 255.0f, 0.0f, 255.0f);
    
    if (percentage >= 0.0)  {
        ledcWrite(_isInverted ? DRIVEMOTOR_PWM_CH1 : DRIVEMOTOR_PWM_CH2, dutyCycle);
        ledcWrite(_isInverted ? DRIVEMOTOR_PWM_CH2 : DRIVEMOTOR_PWM_CH1, 0);
    } else {
        ledcWrite(_isInverted ? DRIVEMOTOR_PWM_CH2 : DRIVEMOTOR_PWM_CH1, dutyCycle);
        ledcWrite(_isInverted ? DRIVEMOTOR_PWM_CH1 : DRIVEMOTOR_PWM_CH2, 0);
    }
};

FlywheelMotor front = FlywheelMotor(FLYMOTOR_FRONT_PWM, FLYMOTOR_FRONT_DIR, FLYMOTOR_FRONT_BRAKE, 0);
FlywheelMotor back = FlywheelMotor(FLYMOTOR_BACK_PWM, FLYMOTOR_BACK_DIR, FLYMOTOR_BACK_BRAKE, 1);
LSM6DSO lsmIMU;
SPIClass *imuSPI = NULL;

float pitch = 0.0f;
float roll = 0.0f;
uint32_t lastUs;

// Test code for flywheels
void setup() {
    Serial.begin(115200);
    imuSPI = new SPIClass(FSPI);
    imuSPI->begin(IMU_SCK, IMU_MISO, IMU_MOSI, IMU_CS);
    if (lsmIMU.beginSPI(IMU_CS, IMU_CLK, *imuSPI))
        Serial.println("IMU over SPI Initialized!");
    else
        Serial.println("nope");
    if (lsmIMU.initialize(BASIC_SETTINGS))
        Serial.println("Loaded basic settings for IMU.");

    // drive motor pin init
    // ledcSetup(DRIVEMOTOR_PWM_CH, 1000, 8);
    // ledcAttachPin(DRIVEMOTOR_ENA, DRIVEMOTOR_PWM_CH);
    pinMode(DRIVEMOTOR_ENA, OUTPUT);
    pinMode(DRIVEMOTOR_IN1, OUTPUT);
    pinMode(DRIVEMOTOR_IN2, OUTPUT);
    digitalWrite(DRIVEMOTOR_ENA, HIGH);
    ledcSetup(DRIVEMOTOR_PWM_CH1, 1000, 8);
    ledcSetup(DRIVEMOTOR_PWM_CH2, 1000, 8);
    ledcAttachPin(DRIVEMOTOR_IN1, DRIVEMOTOR_PWM_CH1);
    ledcAttachPin(DRIVEMOTOR_IN2, DRIVEMOTOR_PWM_CH2);
}

uint32_t polledTime = 0;
int8_t pulseState = 1; // 0 is stopped, 1 is go
uint32_t ON_TIME = 1000000;
uint32_t OFF_TIME = 100;

void loop() {
    uint32_t nowUs = micros();
    float dt = (nowUs - lastUs) * 1e-6f;
    lastUs = nowUs;
    if (dt <= 0 || dt > 0.1f) return; // guard
    
    // Gyro installation direction is a bit weird so this
    // reorients the robot...
    // Assume that the camera is facing he +x direction, axis
    // are based from that.
    float ax = -lsmIMU.readFloatAccelY();
    float ay = lsmIMU.readFloatAccelZ();
    float az = lsmIMU.readFloatAccelX();
    float gx = -lsmIMU.readFloatGyroY() * DEG_TO_RAD;
    float gy = lsmIMU.readFloatGyroZ() * DEG_TO_RAD;

    float rollAcc = atan2f(ay, az);
    float pitchAcc = atan2f(-ax, sqrtf(ay * ay + az * az));

    float aMag = sqrtf(ax*ax + ay*ay + az*az);
    bool accelTrust = fabsf(aMag - 1.0f) < 0.2f; // tune
    float alpha = accelTrust ? 0.98f : 0.995f;

    roll  = alpha * (roll  + gx * dt) + (1 - alpha) * rollAcc;
    pitch = alpha * (pitch + gy * dt) + (1 - alpha) * pitchAcc;
    // polledTime = micros();
    if (pulseState == 1) {
        if (roll > 0.13) { // leaning far left
            front.rotateCCW();
            back.rotateCW();
        } else if (roll < 0.12) { // leaning far right
            front.rotateCW();
            back.rotateCCW();
        } else {
            front.stop();
            back.stop();
        }
        if (nowUs - polledTime > ON_TIME) {
            pulseState = 0;
            polledTime = nowUs;
            front.stop();
            back.stop();
        }
    } else {
        if (nowUs - polledTime > OFF_TIME) {
            pulseState = 1;
            polledTime = nowUs;
        }
    }
    

    if (pitch > 0.02) {
        setSpeed(-1.0 * pitch * 2.5);
    } else if (pitch < -0.02) {
        setSpeed(0.5 * pitch * -1 * 2.5);
    } else {
        setSpeed(0);
    }
    // Serial.print("roll: ");
    // Serial.println(roll);
    // Serial.print("pitch: ");
    // Serial.println(pitch);

    // Debug IMU Prints
    // Serial.print("\nAccelerometer:\n");
    // Serial.print(" X = ");
    // Serial.println(lsmIMU.readFloatAccelX(), 3);
    // Serial.print(" Y = ");
    // Serial.println(lsmIMU.readFloatAccelY(), 3);
    // Serial.print(" Z = ");
    // Serial.println(lsmIMU.readFloatAccelZ(), 3);

    // Serial.print("\nGyroscope:\n");
    // Serial.print(" X = ");
    // Serial.println(lsmIMU.readFloatGyroX(), 3);
    // Serial.print(" Y = ");
    // Serial.println(lsmIMU.readFloatGyroY(), 3);
    // Serial.print(" Z = ");
    // Serial.println(lsmIMU.readFloatGyroZ(), 3);

    // Serial.print("\nThermometer:\n");
    // Serial.print(" Degrees F = ");
    // Serial.println(lsmIMU.readTempF(), 3);
    
    // delay(1000);
}
