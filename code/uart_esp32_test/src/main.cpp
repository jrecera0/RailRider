#include <Arduino.h>

// UART pins (change if needed)
#define UART_RX 18   // ESP32 receives from Pi TX
#define UART_TX 17   // ESP32 sends to Pi RX
#define UART_BAUD 9600

HardwareSerial SerialPort(1);

void setup() {
  Serial.begin(9600); // USB serial monitor
  SerialPort.begin(UART_BAUD, SERIAL_8N1, UART_RX, UART_TX);
  // Serial1.begin(UART_BAUD, SERIAL_8N1, UART_RX, UART_TX); // UART to Raspberry Pi

  Serial.println("ESP32 UART test start");
}

void loop() {
  if (SerialPort.available()) {
    String msg = SerialPort.readStringUntil('\n');  // read one line
    msg.trim();

    if (msg.length() > 0) {
      Serial.print("From Pi: ");
      Serial.println(msg);
    }
  }
}
