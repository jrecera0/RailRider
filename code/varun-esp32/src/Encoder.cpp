#include "Encoder.h"

// Static member definitions
EncoderChannel Encoders::_fl;
EncoderChannel Encoders::_fr;
EncoderChannel Encoders::_dw;

// ── ISRs — called on every rising edge of channel A ────────────
// Read channel B to determine direction
void IRAM_ATTR Encoders::isrFL_A() {
    _fl.count += (digitalRead(ENC_FL_B) == HIGH) ? 1 : -1;
}

void IRAM_ATTR Encoders::isrFR_A() {
    _fr.count += (digitalRead(ENC_FR_B) == HIGH) ? 1 : -1;
}

void IRAM_ATTR Encoders::isrDW_A() {
    _dw.count += (digitalRead(ENC_DW_B) == HIGH) ? 1 : -1;
}

void Encoders::begin() {
    _fl.ppr = PPR_FLYWHEEL;
    _fr.ppr = PPR_FLYWHEEL;
    _dw.ppr = PPR_DRIVE;

    // Flywheel L
    pinMode(ENC_FL_A, INPUT_PULLUP);
    pinMode(ENC_FL_B, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENC_FL_A), isrFL_A, RISING);

    // Flywheel R
    pinMode(ENC_FR_A, INPUT_PULLUP);
    pinMode(ENC_FR_B, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENC_FR_A), isrFR_A, RISING);

    // Drive wheel
    pinMode(ENC_DW_A, INPUT_PULLUP);
    pinMode(ENC_DW_B, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENC_DW_A), isrDW_A, RISING);

    Serial.println("[ENC] Encoders initialised.");
    Serial.printf("[ENC]   Flywheel PPR : %d\n", PPR_FLYWHEEL);
    Serial.printf("[ENC]   Drive PPR    : %d (gear ratio %d:1)\n", PPR_DRIVE, GEAR_RATIO_DW);
    Serial.println("[ENC]   If RPM reads wrong, adjust GEAR_RATIO_DW in Encoder.h");
}

void Encoders::updateAll() {
    _fl.updateRPM();
    _fr.updateRPM();
    _dw.updateRPM();
}
