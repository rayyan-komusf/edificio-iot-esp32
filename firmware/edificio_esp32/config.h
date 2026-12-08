#pragma once
// ============================================================
//  Configuración del edificio. Cambia aquí, no en el .ino.
// ============================================================

// ---- Red Wi-Fi que crea el propio ESP32 (no hace falta router) ----
#define AP_SSID   "Residencial-25"
#define AP_PASS   "edificio2026"     // mínimo 8 caracteres
#define AP_CANAL  6
#define AP_MAX_EQUIPOS 6             // celulares + la ESP32-CAM

// IP fija que usa la ESP32-CAM dentro de esa red (debe coincidir con su sketch)
#define CAM_IP    "192.168.4.50"

// ---- Pines (ESP32 DevKit V1 de 30 pines) ----
#define PIN_RFID_SS    5     // SDA del RC522
#define PIN_RFID_RST   27    // SCK 18, MOSI 23, MISO 19 van por SPI por defecto
#define PIN_I2C_SDA    21    // LCD
#define PIN_I2C_SCL    22
#define PIN_PUERTA     13    // sensor magnético MC-38 (el otro cable a GND)
#define PIN_BUZZER     25    // al TRIG del módulo MOSFET del buzzer
#define PIN_SERVO      26    // señal (naranja) del SG90
#define PIN_LUZ_101    32    // TRIG del módulo MOSFET del 101
#define PIN_LUZ_201    33
#define PIN_LUZ_301    14
#define PIN_LED_VERDE  16
#define PIN_LED_ROJO   17

// ---- Ajustes de comportamiento ----
// Con el imán pegado al sensor, el pin lee LOW (contacto cerrado a GND).
// Si en el monitor serie la puerta sale al revés, cambia LOW por HIGH.
#define PUERTA_CERRADA_NIVEL  LOW

#define TIEMPO_ACCESO_MS      7000   // cuánto dura el acceso tras una tarjeta válida
#define TIEMPO_REGISTRO_MS    15000  // espera para registrar una tarjeta nueva
#define SERVO_CERRADA         90     // grados con la cochera cerrada (invertido para el montaje de la maqueta)
#define SERVO_ABIERTA         0      // grados con la cochera abierta
#define SERVO_MS_POR_GRADO    12     // velocidad del movimiento

#define NOMBRE_EDIFICIO       "RESIDENCIAL 25"   // primera línea del LCD en reposo
