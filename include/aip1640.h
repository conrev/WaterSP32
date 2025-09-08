#ifndef AIP_H
#define AIP_H

#include <Arduino.h>

// === Bit-banging AIP1640 ===

// Bit-bang timing
const int T_US = 3;

// SDA pin
const int DATA_PIN = 21;
// SCK pin
const int CLK_PIN = 22;

void AIP_sendCommand(uint8_t);
void AIP_writeAll(const uint8_t);
void AIP_writeByte(uint8_t);
void AIP_start();
void AIP_stop();
void delayT() { delayMicroseconds(T_US); }

void AIP_sendCommand(uint8_t cmd) {
  AIP_start();
  AIP_writeByte(cmd);
  AIP_stop();
}

void AIP_writeAll(const uint8_t *buf16) {
  AIP_start();
  AIP_writeByte(0xC0);
  for (int i = 0; i < 16; i++) AIP_writeByte(buf16[i]);
  AIP_stop();
}

void AIP_writeByte(uint8_t b) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_PIN, LOW);
    delayT();
    if (b & 0x01)
      digitalWrite(DATA_PIN, HIGH);
    else
      digitalWrite(DATA_PIN, LOW);
    delayT();
    b >>= 1;
    digitalWrite(CLK_PIN, HIGH);
    delayT();
  }
  digitalWrite(DATA_PIN, LOW);
  digitalWrite(CLK_PIN, LOW);
  delayT();
}

void AIP_start() {
  digitalWrite(CLK_PIN, HIGH);
  digitalWrite(DATA_PIN, HIGH);
  delayT();
  digitalWrite(DATA_PIN, LOW);
  delayT();
}

void AIP_stop() {
  digitalWrite(CLK_PIN, LOW);
  delayT();
  digitalWrite(DATA_PIN, LOW);
  delayT();
  digitalWrite(CLK_PIN, HIGH);
  delayT();
  digitalWrite(DATA_PIN, HIGH);
  delayT();
}

#endif