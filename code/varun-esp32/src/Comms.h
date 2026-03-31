#pragma once
#include <Arduino.h>
#include <HardwareSerial.h>

// ─── UART2 to Raspberry Pi ─────────────────────────────────────
#define COMMS_RX  18
#define COMMS_TX  17
#define COMMS_BAUD 115200

// ─── Telemetry send rate ───────────────────────────────────────
#define TELEMETRY_HZ 50   // send sensor packet to Pi at 50Hz

// ── Parsed command from Pi ─────────────────────────────────────
struct PiCommand {
    enum Type { NONE, PID_UPDATE, DRIVE_CMD };
    Type  type = NONE;

    // PID_UPDATE fields
    char  axis[8] = "";   // "roll", "yaw", "drive"
    float kp = 0, ki = 0, kd = 0;

    // DRIVE_CMD fields
    float vx = 0;   // forward/back  -1.0 to 1.0
    float vz = 0;   // turn          -1.0 to 1.0
};

class Comms {
public:
    void begin();

    // Call each loop — returns parsed command if one arrived
    PiCommand poll();

    // Send sensor telemetry to Pi
    // "S,roll,pitch,yaw,driveRPM,flywheelL,flywheelR\n"
    void sendTelemetry(float roll, float pitch, float yaw,
                       float driveRPM, float flywheelL, float flywheelR);

private:
    HardwareSerial _port{2};   // UART2
    unsigned long  _lastSendMs = 0;

    PiCommand parseLine(const String& line);
};
