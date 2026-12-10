# Edificio IoT · Residencial 25

Maqueta de un edificio residencial de tres departamentos controlada por un **ESP32**: control de acceso con RFID, alarma de puerta, cochera con servomotor, luces por departamento y videovigilancia con **ESP32-CAM**. Todo se maneja desde una app web que sirve el propio ESP32, **sin router ni Internet**.

![App web del edificio](docs/img/app-escritorio.png)

## Qué hace

- **Acceso RFID:** al pasar una tarjeta registrada, el LCD muestra `ACCESO PERMITIDO`, se prende el LED verde y la puerta queda libre durante 7 s. Con una tarjeta desconocida muestra `ACCESO DENEGADO` y suenan 3 bips.
- **Alarma:** si el sensor magnético detecta la puerta abierta fuera de esos 7 s, suena el buzzer, parpadea el LED rojo, el LCD muestra `!! ALARMA !!` y la app muestra una alerta.
- **Cochera:** un servo SG90 abre y cierra el portón desde la app, con movimiento suave.
- **Luces:** tres circuitos independientes (departamentos 101, 201 y 301) que se prenden desde la app.
- **Cámara:** una ESP32-CAM transmite el video de la entrada a la app.
- **Tarjetas:** se registran y se borran desde la app, y quedan guardadas en la memoria flash.
- **Registro de eventos:** guarda los últimos 40 accesos, alarmas y cambios.
- **Sin Internet:** el ESP32 crea su propia red Wi‑Fi y decide todo en local.

## Arquitectura

![Diagrama de bloques](docs/img/diagrama-bloques.png)

| Equipo | Dirección | Función |
|---|---|---|
| ESP32 DevKit | `192.168.4.1` | Crea la red Wi‑Fi `Residencial-25`, controla los módulos y sirve la app |
| ESP32-CAM | `192.168.4.50` | Se une a esa red y transmite video MJPEG |
| Celular | `192.168.4.x` | Abre `http://192.168.4.1` en el navegador |

La app consulta `GET /api/estado` cada segundo y manda las órdenes por `POST`. El video va directo de la ESP32-CAM al navegador (`:81/stream`), sin pasar por el ESP32 principal.

## Hardware

| Componente | Cant. | Notas |
|---|---|---|
| ESP32 DevKit V1 (ESP32-WROOM-32D) | 1 | Con placa de borneras de tornillo |
| ESP32-CAM AI-Thinker | 1 | La unidad usada trae sensor OV3660 |
| Adaptador USB-serial FTDI FT232R | 1 | Solo para cargar el programa a la ESP32-CAM |
| Lector RFID RC522 + tarjetas MIFARE 1K | 1 | 13,56 MHz, **3,3 V** |
| LCD 16x2 con módulo I2C (PCF8574) | 1 | Dirección 0x27 (o 0x3F) |
| Sensor magnético MC-38 | 1 | Contacto cerrado con el imán cerca |
| Buzzer activo 5 V | 1 | |
| Servo SG90 | 1 | |
| LEDs + resistencias de 220 Ω | según pisos | Máximo 2 LEDs por pin sin módulo MOSFET |
| LED verde y LED rojo | 1 + 1 | Indicadores de la entrada |
| Protoboard | 1 | Rieles separados de 5 V y 3,3 V |
| Fuentes de 5 V | 2 | Una de al menos 2 A para el edificio y otra de al menos 1 A para la cámara |
| Condensador 1000 µF 16 V | 1 | Entre 5 V y GND, junto al servo |

## Conexiones

![Diagrama de conexiones](docs/img/diagrama-conexiones.png)

| Módulo | Pin del módulo | Pin del ESP32 |
|---|---|---|
| RC522 | SDA · SCK · MOSI · MISO | GPIO5 · GPIO18 · GPIO23 · GPIO19 |
| RC522 | RST · 3.3V · GND · IRQ | GPIO27 · **3V3** · GND · sin conectar |
| LCD I2C | SDA · SCL · VCC · GND | GPIO21 · GPIO22 · 5 V · GND |
| Sensor MC-38 | cable 1 · cable 2 | GPIO13 · GND |
| Buzzer | + · − | GPIO25 · GND |
| Servo SG90 | naranja · rojo · marrón | GPIO26 · 5 V · GND |
| LEDs 101 · 201 · 301 | ánodo con 220 Ω | GPIO32 · GPIO33 · GPIO14 |
| LED verde · rojo | ánodo con 220 Ω | GPIO16 (RX2) · GPIO17 (TX2) |
| ESP32-CAM | 5V · GND | Fuente de 5 V propia (no lleva cables al ESP32) |

**Protoboard:** VIN del ESP32 → riel rojo izquierdo (5 V); 3V3 → riel rojo derecho (3,3 V, solo para el RC522); los dos rieles azules unidos a GND. Los dos rieles rojos nunca se tocan.

> ⛔ **No conectes nada en GPIO12, RX0, TX0 ni EN.** Si GPIO12 tiene voltaje al encender, el ESP32 no arranca y se reinicia sin parar con `invalid header: 0xffffffff` y `boot:0x33`.

La guía paso a paso del armado está en [docs/GUIA-ARMADO.md](docs/GUIA-ARMADO.md).

## Estructura del repositorio

```
├── app/index.html                     App web (código fuente). Abierta en el navegador funciona en modo demostración
├── firmware/
│   ├── edificio_esp32/
│   │   ├── edificio_esp32.ino         Programa principal del edificio
│   │   ├── config.h                   Red Wi-Fi, pines, ángulos del servo y tiempos
│   │   └── web_app.h                  La app empaquetada en la flash (generada, no se edita)
│   ├── camara_esp32cam/
│   │   └── camara_esp32cam.ino        Programa de la cámara
│   └── diagnostico/
│       └── diagnostico.ino            Prueba cada componente por separado
├── servidor/                          Web en internet (https://edificio.rayyan.pe): Node.js + PostgreSQL
│   ├── src/index.js                   API, sesiones, roles y sincronización con el ESP32 y la cámara
│   ├── src/db.js                      Tablas de PostgreSQL (se crean solas al arrancar)
│   ├── public/index.html              Panel web (administrador y residentes)
│   └── Dockerfile                     Imagen para EasyPanel
├── tools/
│   ├── generar_web_app.py             Empaqueta app/index.html en web_app.h
│   └── monitor_serie.py               Monitor serie en vivo con colores
└── docs/                              Guía de armado e imágenes
```

## Cargar los programas

### Requisitos
- **Arduino IDE 2** con el paquete **esp32 de Espressif**. Probado con las versiones 2.0.17 y 3.3.11.
- Librerías del gestor: **MFRC522** (1.4.12), **LiquidCrystal I2C** (1.1.4) y **ESP32Servo** (3.2.1). La cámara no necesita librerías extra.

### ESP32 del edificio
1. Abre `firmware/edificio_esp32/edificio_esp32.ino`.
2. Placa **ESP32 Dev Module** y el puerto del cable USB.
3. Pulsa **Subir**. Si queda en `Connecting…`, mantén el botón **BOOT**.
4. Si falla con `Failed to communicate with the flash chip`, saca el ESP32 de la placa de borneras, súbelo solo y vuelve a colocarlo.

Desde la terminal, con el `arduino-cli` que trae el Arduino IDE:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/edificio_esp32
arduino-cli upload --fqbn esp32:esp32:esp32:UploadSpeed=115200 -p /dev/cu.usbserial-XXXX firmware/edificio_esp32
```

### ESP32-CAM
1. Conecta el FTDI con el puente en **5 V**: VCC→5V, GND→GND, **TX→U0R**, **RX→U0T**.
2. Une **IO0 con GND** y aprieta **RST**: la cámara entra en modo de carga.
3. Abre `firmware/camara_esp32cam/camara_esp32cam.ino`, placa **AI Thinker ESP32-CAM**, y súbelo.
4. Quita el cable IO0–GND y aprieta **RST**. En el monitor serie debe aparecer `Sensor detectado` y `Conectando a la red del edificio… listo`.

```bash
arduino-cli upload --fqbn esp32:esp32:esp32cam --upload-property upload.speed=115200 -p /dev/cu.usbserial-XXXX firmware/camara_esp32cam
```

## Web en internet (administrador y residentes)

Además del modo local, el edificio se sincroniza con **https://edificio.rayyan.pe**:

| Quién | Qué puede hacer |
|---|---|
| **Administrador** | Crea un usuario por departamento, registra sus tarjetas, ve **todos los eventos de entrada con la foto** de la cámara, abre la puerta, arma o silencia la alarma, controla todas las luces, la cochera y la cámara |
| **Residente** | Controla **solo la luz de su piso**, la cochera y ve la cámara de la entrada |

Cómo se conecta:

1. El ESP32 del edificio trabaja en **AP + STA**: sigue creando su Wi‑Fi `Residencial-25` (modo local, sin internet) y además se conecta a un Wi‑Fi con internet (router o hotspot del celular).
2. Cada segundo hace `POST /api/dispositivo/sync` (HTTPS, con token): manda su estado y sus eventos, y recibe las órdenes de la web y la lista de tarjetas. Esto corre en una tarea aparte (núcleo 0): si internet falla, el acceso, la alarma y el portón siguen igual, y los eventos se guardan para subirlos después.
3. La ESP32‑CAM, si encuentra el Wi‑Fi con internet, sube una imagen cada 0,7–2 s a `POST /api/camara/frame`. Cuando hay un acceso, un acceso denegado o una alarma, el servidor guarda esa imagen como **foto del evento**.
4. Sin internet todo sigue funcionando en la app local `http://192.168.4.1` (la cámara vuelve a la red del edificio).

Para activarlo, copia `secretos.ejemplo.h` como `secretos.h` en `firmware/edificio_esp32/` y en `firmware/camara_esp32cam/`, llena el Wi‑Fi con internet y los tokens, y sube los programas. `secretos.h` no se sube a GitHub. La primera vez el ESP32 sube a la web las tarjetas que ya tenía guardadas; desde ahí la lista de tarjetas la manda la web.

El ESP32 necesita la librería **ArduinoJson** (7.x) para esta parte.

**Servidor**: Node.js 22 + Express 5, PostgreSQL 16, contraseñas con bcrypt, sesión con JWT en cookie `httpOnly`, desplegado con Docker en EasyPanel. Variables de entorno en `servidor/.env.ejemplo`.

## Uso

1. Enciende el edificio y la cámara. El LCD muestra `RESIDENCIAL 25 / Acerque tarjeta`.
2. En el celular: **apaga los datos móviles**, conéctate al Wi‑Fi **Residencial-25** (clave `edificio2026`) y abre **http://192.168.4.1**.
3. En *Tarjetas registradas* toca **Registrar tarjeta nueva**, escribe el nombre y acerca la tarjeta antes de 15 s.
4. Toca un piso en el dibujo para prender su luz, o el portón para abrir la cochera.

![Flujo de acceso y alarma](docs/img/diagrama-flujo.png)

![Secuencia de un acceso](docs/img/diagrama-secuencia.png)

## API del ESP32

| Método | Ruta | Parámetros | Función |
|---|---|---|---|
| GET | `/` | — | App web |
| GET | `/api/estado` | — | Estado completo en JSON |
| GET | `/api/eventos` | `desde` = último id | Eventos nuevos |
| GET | `/api/tarjetas` | — | Tarjetas registradas |
| POST | `/api/tarjetas/registrar` | `nombre` (máx. 20) | Espera una tarjeta nueva durante 15 s |
| POST | `/api/tarjetas/cancelar` | — | Cancela el registro |
| POST | `/api/tarjetas/borrar` | `uid` | Borra una tarjeta |
| POST | `/api/luz` | `n` = 0, 1, 2 o `todas`; `on` = 0 o 1 | Luces |
| POST | `/api/cochera` | `accion` = `abrir` o `cerrar` | Portón |
| POST | `/api/puerta/abrir` | — | Acceso remoto por 7 s |
| POST | `/api/alarma` | `accion` = `silenciar`, `armar` o `desarmar` | Alarma |
| POST | `/api/hora` | `epoch` | Hora del celular para fechar eventos |

Cámara (`192.168.4.50`): `/` página de prueba, `/capture` foto JPG, `/flash?on=1` LED flash, `:81/stream` video.

## Configuración

Todo se ajusta en `firmware/edificio_esp32/config.h`:

| Parámetro | Valor | Para qué |
|---|---|---|
| `AP_SSID` / `AP_PASS` | `Residencial-25` / `edificio2026` | Red Wi‑Fi. Si los cambias, cámbialos también en `camara_esp32cam.ino` |
| `PUERTA_CERRADA_NIVEL` | `LOW` | Cámbialo a `HIGH` si la puerta sale al revés |
| `SERVO_CERRADA` / `SERVO_ABIERTA` | `90` / `0` | Ángulos del portón, según cómo esté montado el servo |
| `TIEMPO_ACCESO_MS` | `7000` | Tiempo libre tras una tarjeta válida |
| `TIEMPO_REGISTRO_MS` | `15000` | Espera para registrar una tarjeta |

## Cambiar la app

1. Edita `app/index.html`. Si la abres directo en el navegador, funciona en **modo demostración**: simula la maqueta, sin hardware.
2. Empaquétala y vuelve a subir el programa del edificio:

```bash
python3 tools/generar_web_app.py
```

## Diagnóstico

- `firmware/diagnostico/diagnostico.ino` informa cada 2 s si responden el LCD, el RC522 y el sensor de la puerta. Por el monitor serie acepta `b` (buzzer), `s` (servo) y `l` (LEDs).
- `tools/monitor_serie.py` muestra el monitor serie con colores: verde si responde, rojo si falla.

```bash
python3 tools/monitor_serie.py
```

## Problemas comunes

| Síntoma | Causa y solución |
|---|---|
| Reinicios con `invalid header: 0xffffffff` y `boot:0x33` | Hay algo en **GPIO12**. Déjalo libre. |
| `Failed to communicate with the flash chip` al subir | Los módulos interfieren. Sube el programa con el ESP32 fuera de la placa. |
| `RC522 version 0x00` | Revisa los cables, sobre todo **RST→27** y **MISO→19**. No uses GPIO21/22, que son del LCD. |
| El RC522 responde a ratos | Falso contacto. Aprieta borneras y conectores, o suelda los pines del lector. |
| El LCD solo muestra cuadros | No hay programa que lo inicialice, o SDA/SCL están mal. Revisa que el monitor serie diga `LCD listo en 0x27`. |
| El LCD muestra letras raras al mover el portón | Caída de voltaje por el servo. Usa el condensador y una fuente de 2 A. El programa reinicia el LCD solo. |
| El portón sale al revés | Intercambia `SERVO_CERRADA` y `SERVO_ABIERTA`. |
| `Camera probe failed` | Revisa la cinta plana. El programa reintenta con un reloj más lento. |
| La cámara crea su propia red | Tiene otro programa. Súbele `camara_esp32cam.ino`. |
| La app no abre | Datos móviles apagados y `http://` (no `https://`). |

## Limitaciones

- El video llega a un solo celular a la vez.
- No hay cerradura física: el acceso es una ventana de 7 s sin alarma.
- Los eventos se borran al apagar; las tarjetas se conservan.
- Sin internet, el control remoto funciona solo dentro del alcance de la red del ESP32, y la app local no pide contraseña (es el modo de emergencia).
- La web muestra la cámara como imágenes cada 0,7 s, no como video continuo.

## Fotos del montaje

| Interior de la maqueta | ESP32 en la placa de borneras | Prueba del RC522 |
|---|---|---|
| ![Maqueta](docs/img/maqueta-interior.jpg) | ![ESP32](docs/img/esp32-borneras.jpg) | ![RC522](docs/img/prueba-rc522.jpg) |

Proyecto académico IoT · ciclo 2026-20.
