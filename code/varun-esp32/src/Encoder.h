#pragma once
#include <Arduino.h>

// ─── Encoder pin assignments ───────────────────────────────────
//
// Flywheel L (Nidec 24H — 100 PPR built-in)
#define ENC_FL_A  35
#define ENC_FL_B  36

// Flywheel R (Nidec 24H — 100 PPR built-in)
#define ENC_FR_A  37
#define ENC_FR_B  38

// Drive wheel (JGB37-520 Hall encoder — check PPR on your unit,
// common values: 11 PPR on motor shaft × gear ratio)
#define ENC_DW_A  39
#define ENC_DW_B  40

// ─── Pulses per revolution ─────────────────────────────────────
// Nidec 24H: 100-line encoder = 400 counts/rev in quadrature
#define PPR_FLYWHEEL   400
// JGB37-520: 11 PPR on motor × gear ratio (check your unit's label)
// Common gear ratios: 30:1, 50:1, 100:1. Adjust below.
#define GEAR_RATIO_DW  30
#define PPR_DRIVE      (11 * GEAR_RATIO_DW * 4)   // quadrature × gear

// ─── RPM update interval ───────────────────────────────────────
#define RPM_INTERVAL_MS 50   // recalculate RPM every 50ms

// ── Single encoder channel ─────────────────────────────────────
struct EncoderChannel {
    volatile long count = 0;
    long   lastCount    = 0;
    float  rpm          = 0.0f;
    unsigned long lastMs = 0;
    int    ppr;

    void updateRPM() {
        unsigned long now = millis();
        unsigned long dt  = now - lastMs;
        if (dt < RPM_INTERVAL_MS) return;

        long delta  = count - lastCount;
        rpm         = (delta / (float)ppr) * (60000.0f / dt);
        lastCount   = count;
        lastMs      = now;
    }
};

class Encoders {
public:
    void begin();

    void updateAll();

    float getFlywheelL_RPM()  { return _fl.rpm; }
    float getFlywheelR_RPM()  { return _fr.rpm; }
    float getDriveWheel_RPM() { return _dw.rpm; }

    long getFlywheelL_Count()  { return _fl.count; }
    long getFlywheelR_Count()  { return _fr.count; }
    long getDriveWheel_Count() { return _dw.count; }

    // ISR-accessible (must be public for ISR lambdas)
    static EncoderChannel _fl;
    static EncoderChannel _fr;
    static EncoderChannel _dw;

private:
    static void IRAM_ATTR isrFL_A();
    static void IRAM_ATTR isrFR_A();
    static void IRAM_ATTR isrDW_A();
};
