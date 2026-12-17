#include <Arduino.h>
#include "STM32_CAN.h"

#define LED_PIN PC13

// Gunakan DEF untuk PA11 (RX) & PA12 (TX), atau ALT untuk PB8 (RX) & PB9 (TX)
STM32_CAN Can1(CAN1, DEF);

static CAN_message_t CAN_TX_msg;
static CAN_message_t CAN_RX_msg;

unsigned long lastSendTime = 0;
unsigned long ledOffTime = 0;
bool ledActive = false;
uint8_t counter = 0;

void triggerLedBlink100ms() {
  digitalWrite(LED_PIN, LOW); // Nyalakan LED (PC13 active-low)
  ledOffTime = millis() + 100;
  ledActive = true;
}

void updateLedState() {
  if (ledActive && (long)(millis() - ledOffTime) >= 0) {
    digitalWrite(LED_PIN, HIGH); // Matikan LED setelah 100 ms
    ledActive = false;
  }
}

void sendCanMessage() {
  CAN_TX_msg.id = 0x102;       // Ganti misal jadi 0x102 di Blue Pill kedua
  CAN_TX_msg.len = 2;
  CAN_TX_msg.buf[0] = counter;
  CAN_TX_msg.buf[1] = 0xAA;

  if (Can1.write(CAN_TX_msg)) {
    Serial.print("[TX] ID: 0x");
    Serial.print(CAN_TX_msg.id, HEX);
    Serial.print(" | Data: ");
    Serial.print(CAN_TX_msg.buf[0]);
    Serial.print(", 0x");
    Serial.println(CAN_TX_msg.buf[1], HEX);
    counter++;
  } else {
    Serial.println("[TX GAGAL] Cek koneksi bus / node lawan");
  }
}

void receiveCanMessage() {
  if (Can1.read(CAN_RX_msg)) {
    triggerLedBlink100ms(); // Kedipkan LED selama 100 ms saat ada data masuk

    Serial.print("[RX] ID: 0x");
    Serial.print(CAN_RX_msg.id, HEX);
    Serial.print(" | Len: ");
    Serial.print(CAN_RX_msg.len);
    Serial.print(" | Data: ");

    for (int i = 0; i < CAN_RX_msg.len; i++) {
      Serial.print(CAN_RX_msg.buf[i], HEX);
      Serial.print(" ");
    }
    Serial.println();
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // Pastikan LED mati di awal

  Serial.begin(115200);
  delay(1000);
  Serial.println("=== STM32 Blue Pill CAN Bus TX/RX + LED 100ms ===");

  Can1.enableLoopBack(false); // Nonaktifkan loopback untuk komunikasi antar node
  Can1.begin();
  Can1.setBaudRate(500000); // 500 kbps
  Serial.println("CAN Bus siap.");
}

void loop() {
  updateLedState();

  receiveCanMessage();

  if (millis() - lastSendTime >= 2000) {
    lastSendTime = millis();
    sendCanMessage();
  }

  static unsigned long last = 0;
  if (millis() - last > 1000) {
    last = millis();
    Serial.print("ESR=0x"); Serial.print(CAN1->ESR, HEX);
    Serial.print(" TEC="); Serial.print((CAN1->ESR >> 16) & 0xFF);
    Serial.print(" REC="); Serial.print((CAN1->ESR >> 24) & 0xFF);
    Serial.print(" LEC="); Serial.println(CAN1->ESR & 0x7); // 3 = ACK error
  }
}