#pragma once
#include <Arduino.h>

class NidecMotor {
public:
    enum Direction { STOP, FORWARD, BACKWARD };

    NidecMotor(uint8_t brakePin, uint8_t pwmPin, uint8_t dirPin, uint16_t maxVal = 400)
        : _brakePin(brakePin), _pwmPin(pwmPin), _dirPin(dirPin), _maxVal(maxVal) {}

    void begin() {
        pinMode(_brakePin, OUTPUT);
        pinMode(_dirPin,   OUTPUT);
        digitalWrite(_brakePin, HIGH); // brake OFF (Nidec brake is active-LOW)
        digitalWrite(_dirPin,   LOW);

        // Older ESP32 Arduino core (< 3.x) uses ledcSetup + ledcAttachPin
        // If you're on core 3.x+, swap these two lines for: ledcAttach(_pwmPin, 20000, 10);
        ledcSetup(_pwmChannel, 20000, 10);
        ledcAttachPin(_pwmPin, _pwmChannel);
        ledcWrite(_pwmChannel, 0);
    }

    // speed: 0 – maxVal
    void motorControl(uint16_t speed, Direction dir) {
        speed = constrain(speed, 0, _maxVal);
        switch (dir) {
            case STOP:
                digitalWrite(_brakePin, LOW);  // brake ON
                ledcWrite(_pwmChannel, 0);
                break;
            case FORWARD:
                digitalWrite(_brakePin, HIGH); // brake OFF
                digitalWrite(_dirPin,   LOW);
                ledcWrite(_pwmChannel, speed);
                break;
            case BACKWARD:
                digitalWrite(_brakePin, HIGH); // brake OFF
                digitalWrite(_dirPin,   HIGH);
                ledcWrite(_pwmChannel, speed);
                break;
        }
    }

private:
    uint8_t  _brakePin, _pwmPin, _dirPin;
    uint16_t _maxVal;

    // Each motor needs its own LEDC channel (0–7 available on ESP32-S3)
    // Assign channels statically via a counter so two motors don't clash
    uint8_t _pwmChannel = _nextChannel();

    static uint8_t _nextChannel() {
        static uint8_t ch = 1; // channel 0 is taken by drive wheel in main.cpp
        return ch++;
    }
};