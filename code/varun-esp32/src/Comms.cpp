#include "Comms.h"

void Comms::begin() {
    _port.begin(COMMS_BAUD, SERIAL_8N1, COMMS_RX, COMMS_TX);
    Serial.println("[COMMS] UART2 ready @ 115200.");
    Serial.printf("[COMMS]   RX → GPIO %d (wire to Pi TX)\n", COMMS_RX);
    Serial.printf("[COMMS]   TX → GPIO %d (wire to Pi RX)\n", COMMS_TX);
}

// ── Poll for incoming Pi command ───────────────────────────────
PiCommand Comms::poll() {
    PiCommand cmd;
    if (!_port.available()) return cmd;

    String line = _port.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return cmd;

    return parseLine(line);
}

// ── Parse incoming line ────────────────────────────────────────
//   "P,roll,1.2,0.01,0.4"  → PID_UPDATE
//   "D,0.5,0.0"            → DRIVE_CMD
PiCommand Comms::parseLine(const String& line) {
    PiCommand cmd;
    char buf[64];
    line.toCharArray(buf, sizeof(buf));

    char *parts[8];
    int   n = 0;
    char *tok = strtok(buf, ",");
    while (tok && n < 8) { parts[n++] = tok; tok = strtok(nullptr, ","); }

    if (n < 1) return cmd;

    if (parts[0][0] == 'P' && n >= 5) {
        cmd.type = PiCommand::PID_UPDATE;
        strncpy(cmd.axis, parts[1], sizeof(cmd.axis) - 1);
        cmd.kp = atof(parts[2]);
        cmd.ki = atof(parts[3]);
        cmd.kd = atof(parts[4]);
        Serial.printf("[COMMS] PID %s → kP:%.3f kI:%.4f kD:%.3f\n",
                      cmd.axis, cmd.kp, cmd.ki, cmd.kd);
    }
    else if (parts[0][0] == 'D' && n >= 3) {
        cmd.type = PiCommand::DRIVE_CMD;
        cmd.vx   = constrain(atof(parts[1]), -1.0f, 1.0f);
        cmd.vz   = constrain(atof(parts[2]), -1.0f, 1.0f);
    }

    return cmd;
}

// ── Send telemetry to Pi ───────────────────────────────────────
void Comms::sendTelemetry(float roll, float pitch, float yaw,
                          float driveRPM, float flywheelL, float flywheelR) {
    unsigned long now = millis();
    if (now - _lastSendMs < (1000 / TELEMETRY_HZ)) return;
    _lastSendMs = now;

    _port.printf("S,%.2f,%.2f,%.2f,%.1f,%.1f,%.1f\n",
                 roll, pitch, yaw, driveRPM, flywheelL, flywheelR);
}
