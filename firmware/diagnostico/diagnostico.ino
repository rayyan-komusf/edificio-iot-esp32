/*
  Diagnóstico del edificio IoT: sirve para conectar los componentes uno por uno.
  Cada 2 segundos escribe en el Monitor serie (115200) qué detecta en cada pin.
  Usa los mismos pines que firmware/edificio_esp32/config.h.

  Comandos por el Monitor serie:
    b = bip del buzzer   s = mover el servo 0° → 90° → 0°   l = prender los LEDs uno por uno
*/
#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include "config.h"   // copia de edificio_esp32/config.h

MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
LiquidCrystal_I2C* lcd = nullptr;
uint8_t lcdDir = 0;
Servo servo;

const uint8_t LEDS[] = {PIN_LED_VERDE, PIN_LED_ROJO, PIN_LUZ_101, PIN_LUZ_201, PIN_LUZ_301};
const char* NOMBRES_LEDS[] = {"LED verde (16)", "LED rojo (17)", "Luces 101 (32)", "Luces 201 (33)", "Luces 301 (14)"};

String escanearI2C() {
  String encontrados;
  for (uint8_t d = 1; d < 127; d++) {
    Wire.beginTransmission(d);
    if (Wire.endTransmission() == 0) {
      char b[8]; snprintf(b, sizeof(b), "0x%02X ", d);
      encontrados += b;
      if (!lcdDir && (d == 0x27 || d == 0x3F)) lcdDir = d;
    }
  }
  return encontrados;
}

void revisarLCD() {
  String i2c = escanearI2C();
  if (i2c.length() == 0) { Serial.println("[LCD]    NO DETECTADO  · revisa SDA->21, SCL->22, VCC->5V (VIN), GND"); lcdDir = 0; return; }
  if (!lcdDir) { Serial.printf("[LCD]    algo responde en %s pero no es un LCD (se espera 0x27 o 0x3F)\n", i2c.c_str()); return; }
  if (!lcd) {
    lcd = new LiquidCrystal_I2C(lcdDir, 16, 2);
    lcd->init(); lcd->backlight();
    lcd->setCursor(0, 0); lcd->print("DIAGNOSTICO OK  ");
    lcd->setCursor(0, 1); lcd->print("Residencial 25  ");
  }
  Serial.printf("[LCD]    OK en 0x%02X · si no ves letras, gira el potenciometro azul\n", lcdDir);
}

void revisarRC522() {
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (v == 0x00 || v == 0xFF) { rfid.PCD_Init(); v = rfid.PCD_ReadRegister(MFRC522::VersionReg); }
  if (v == 0x00 || v == 0xFF)
    Serial.printf("[RC522]  NO RESPONDE (0x%02X) · revisa SDA->5, SCK->18, MOSI->23, MISO->19, RST->27, 3.3V->3V3, GND\n", v);
  else
    Serial.printf("[RC522]  OK version 0x%02X · acerca una tarjeta\n", v);
}

void revisarTarjeta() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  Serial.print("[TARJETA] leida UID:");
  for (byte i = 0; i < rfid.uid.size; i++) Serial.printf(" %02X", rfid.uid.uidByte[i]);
  Serial.println();
  rfid.PICC_HaltA();
  if (lcd) { lcd->setCursor(0, 1); lcd->print("Tarjeta leida!  "); }
}

void revisarPuerta() {
  bool abierta = digitalRead(PIN_PUERTA) != PUERTA_CERRADA_NIVEL;
  Serial.printf("[PUERTA] GPIO13 = %s -> %s\n", digitalRead(PIN_PUERTA) ? "HIGH" : "LOW",
                abierta ? "ABIERTA (sin iman o sin conectar)" : "CERRADA (iman junto al sensor)");
}

void bip() {
  Serial.println("[BUZZER] sonando 3 veces en GPIO25");
  for (int i = 0; i < 3; i++) { digitalWrite(PIN_BUZZER, HIGH); delay(150); digitalWrite(PIN_BUZZER, LOW); delay(150); }
}

void moverServo() {
  Serial.println("[SERVO]  GPIO26: 0 -> 90 -> 0 grados");
  servo.attach(PIN_SERVO, 500, 2400);
  for (int a = 0; a <= 90; a += 2) { servo.write(a); delay(15); }
  delay(500);
  for (int a = 90; a >= 0; a -= 2) { servo.write(a); delay(15); }
  delay(400);
  servo.detach();
}

void probarLeds() {
  for (int i = 0; i < 5; i++) {
    Serial.printf("[LED]    prendiendo %s\n", NOMBRES_LEDS[i]);
    digitalWrite(LEDS[i], HIGH); delay(700); digitalWrite(LEDS[i], LOW);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_PUERTA, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  for (uint8_t p : LEDS) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  SPI.begin();
  rfid.PCD_Init();
  servo.setPeriodHertz(50);
  Serial.println("\n===== DIAGNOSTICO EDIFICIO IoT · listo =====");
}

void loop() {
  static uint32_t ultimo = 0;
  revisarTarjeta();
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'b') bip();
    if (c == 's') moverServo();
    if (c == 'l') probarLeds();
  }
  if (millis() - ultimo > 2000) {
    ultimo = millis();
    Serial.println("---------------------------------------------");
    revisarLCD();
    revisarRC522();
    revisarPuerta();
  }
}
