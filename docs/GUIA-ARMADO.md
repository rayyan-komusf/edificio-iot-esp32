# Armado completo · Residencial 25

Todo **con el USB y las fuentes desconectados** mientras cableas. Prueba al final de cada fase antes de seguir.

## Fase A · Programas
- **ESP32 del edificio:** cargar `firmware/edificio_esp32` (ver el README).
- **ESP32-CAM:** cargar `firmware/camara_esp32cam`. Ver Fase H.

## Tu placa verde (USB-C hacia abajo)
| Izquierda (arriba → abajo) | Derecha (arriba → abajo) |
|---|---|
| 3V3 · GND · D15 · D2 · D4 · **RX2** · **TX2** · **D5** · **D18** · **D19** · **D21** · RX0 · TX0 · **D22** · **D23** | **VIN** · **GND** · **D13** · ⛔D12 · **D14** · **D27** · **D26** · **D25** · **D33** · **D32** · D35 · D34 · VN · VP · EN |

⛔ **Nunca nada en D12, RX0 ni TX0.** Con algo en D12 el ESP32 no arranca.

## Fase B · Rieles de la protoboard
| Desde | Hasta |
|---|---|
| bornera **VIN** | riel rojo **izquierdo** → **5V** |
| bornera **GND** (derecha) | riel azul izquierdo |
| bornera **3V3** | riel rojo **derecho** → **3,3V** |
| riel azul izquierdo | riel azul derecho |

⚠️ Los dos rieles rojos nunca se tocan.

## Fase C · LCD
| LCD | Hasta |
|---|---|
| GND | riel azul |
| VCC | riel rojo izquierdo (5V) |
| SDA | **D21** |
| SCL | **D22** |

✅ Al encender: `RESIDENCIAL 25 / Acerque tarjeta`. Sin letras → gira el tornillito azul de atrás.

## Fase D · RC522
| RC522 | Hasta |
|---|---|
| SDA | **D5** |
| SCK | **D18** |
| MOSI | **D23** |
| MISO | **D19** |
| IRQ | nada |
| GND | riel azul |
| RST | **D27** |
| 3.3V | riel rojo **derecho (3,3V)** |

✅ LED rojo del RC522 prendido. En la app, abajo: `RFID ok`. Al acercar una tarjeta sin registrar, el LCD dice `ACCESO DENEGADO`.

## Fase E · Sensor de puerta y bocina
| Cable | Hasta |
|---|---|
| sensor, un blanco | **D13** |
| sensor, otro blanco | riel azul |
| bocina rojo (+) | **D25** |
| bocina negro (−) | riel azul |

✅ Abrir la puerta sin tarjeta → suena y el LCD dice `!! ALARMA !!`.

## Fase F · Servo del portón
| Servo | Hasta |
|---|---|
| marrón | riel azul |
| rojo | riel rojo izquierdo (5V) |
| naranja | **D26** |

Condensador 1000 µF (si tienes): pata larga al riel rojo izquierdo, pata de la franja al azul.
✅ En la app, "Abrir cochera" mueve el portón.

## Fase G · LEDs
Cada piso lleva una resistencia de 220 Ω en la protoboard (máximo 2 LEDs por piso sin módulo MOSFET):

| Piso | Bornera → columna | Resistencia | Rojo de los LEDs |
|---|---|---|---|
| 101 | **D32** → col. 10 | col. 10 → col. 14 | col. 14 |
| 201 | **D33** → col. 20 | col. 20 → col. 24 | col. 24 |
| 301 | **D14** → col. 30 | col. 30 → col. 34 | col. 34 |

Negro común de los LEDs → riel azul.
Opcional: LED verde desde **RX2** y LED rojo desde **TX2**, cada uno con su 220 Ω; pata corta al riel azul.
✅ Tocar un piso en la fachada de la app lo prende.

## Fase H · Cámara (fuente aparte)
1. FTDI → ESP32-CAM: **5V→5V · GND→GND · TX→U0R · RX→U0T**.
2. Cable **IO0 → GND** y botón **RST**: modo carga.
3. Subir `firmware/camara_esp32cam`.
4. Quitar el cable IO0–GND y apretar **RST**.
5. En la maqueta: la cámara va sobre la marquesina con **su propia fuente de 5V y al menos 1A** (cargador de celular por su base USB o por el FTDI). No necesita cables al ESP32 principal.

✅ Con el ESP32 del edificio encendido, la cámara se conecta sola a Residencial-25 (IP 192.168.4.50).

## Fase I · Encender y usar
1. Fuente o cargador de 5V y 2A al **ESP32 del edificio**, y la otra fuente a la **cámara**.
2. Celular: datos móviles apagados → Wi‑Fi **Residencial-25** (clave **edificio2026**) → `http://192.168.4.1`.
3. *Tarjetas registradas* → "Registrar tarjeta nueva" → nombre → acercar la tarjeta.
4. Prueba final: tarjeta registrada, tarjeta desconocida, puerta sin tarjeta, cochera, luces y cámara.
