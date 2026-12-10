/*
  Edificio IoT · Residencial 25
  ESP32 DevKit (placa "ESP32 Dev Module", core esp32 de Espressif 3.x)

  - Crea su propia red Wi-Fi (no usa router) y sirve la app web en http://192.168.4.1
  - Control de acceso con RC522 + LCD 16x2 I2C + LEDs verde/rojo
  - Sensor magnético de puerta con alarma (buzzer) si se abre sin tarjeta válida
  - Cochera con servomotor
  - Luces de 3 departamentos (módulos MOSFET)
  - Todo funciona aunque no haya ningún celular conectado

  Librerías (Gestor de librerías del Arduino IDE):
    MFRC522 (GithubCommunity / miguelbalboa) · LiquidCrystal I2C (Frank de Brabander)
    ESP32Servo (Kevin Harrington)
*/
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include "config.h"
#include "web_app.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "ca_nube.h"
#if __has_include("secretos.h")
  #include "secretos.h"
  #define NUBE_ACTIVA 1
#else
  #define NUBE_ACTIVA 0      // sin secretos.h el edificio trabaja solo en modo local
#endif

#define VERSION "2.0"

WebServer server(80);
DNSServer dns;
Preferences prefs;
MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
LiquidCrystal_I2C* lcd = nullptr;
Servo servo;

const uint8_t PIN_LUCES[3] = {PIN_LUZ_101, PIN_LUZ_201, PIN_LUZ_301};
const char* NOMBRE_LUZ[3] = {"Dpto 101", "Dpto 201", "Dpto 301"};

// ------------------------------------------------------------
//  Estado
// ------------------------------------------------------------
bool luces[3] = {false, false, false};
bool puertaAbierta = false;
bool alarma = false;
bool armada = true;
uint32_t accesoHasta = 0;
uint32_t verdeHasta = 0, rojoHasta = 0;
bool rfidOk = false;
uint8_t lcdDireccion = 0;

bool modoRegistro = false;
String nombreRegistro;
uint32_t registroHasta = 0;

String ultimaUid, ultimaNombre;
bool ultimaOk = false;
uint32_t ultimaMs = 0;

// true mientras `hasta` siga en el futuro (seguro ante el desborde de millis)
bool vigente(uint32_t hasta) { return hasta != 0 && (int32_t)(hasta - millis()) > 0; }
uint32_t restanteSeg(uint32_t hasta) { return vigente(hasta) ? (hasta - millis()) / 1000 + 1 : 0; }

// ------------------------------------------------------------
//  Hora: la app manda la hora del celular; sin ella usamos el tiempo encendido
// ------------------------------------------------------------
uint32_t horaBase = 0, horaBaseMs = 0;
uint32_t ahoraSeg() { return horaBase ? horaBase + (millis() - horaBaseMs) / 1000 : millis() / 1000; }

// ------------------------------------------------------------
//  Registro de eventos (los últimos 40, en RAM)
// ------------------------------------------------------------
struct Evento { uint32_t id; uint32_t seg; bool conHora; char tipo; String texto; };
const int MAX_EV = 40;
Evento eventos[MAX_EV];
int evHead = 0, evCount = 0;
uint32_t evSig = 1;

// Eventos que faltan subir a la nube (si no hay internet se guardan aquí y se mandan después)
struct EvNube { char tipo; String texto; String uid; bool registro; String nombre; };
const int MAX_NUBE = 24;
EvNube porSubir[MAX_NUBE];
int nPorSubir = 0;
int nubeEnviados = 0;     // cuántos de la cola van en el envío que está en camino

// tipos: a acceso · d denegado · x alarma · p puerta · l luz · c cochera · t tarjeta · s sistema
void evento(char tipo, const String& texto, const String& uid = "", bool registro = false, const String& nombre = "") {
  if (NUBE_ACTIVA) {
    if (nPorSubir == MAX_NUBE) {            // cola llena: se pierde el más antiguo
      for (int k = 1; k < MAX_NUBE; k++) porSubir[k - 1] = porSubir[k];
      nPorSubir--;
      if (nubeEnviados > 0) nubeEnviados--;
    }
    porSubir[nPorSubir++] = {tipo, texto, uid, registro, nombre};
  }
  Evento& e = eventos[evHead];
  e.id = evSig++;
  e.seg = ahoraSeg();
  e.conHora = horaBase != 0;
  e.tipo = tipo;
  e.texto = texto;
  evHead = (evHead + 1) % MAX_EV;
  if (evCount < MAX_EV) evCount++;
  Serial.printf("[%c] %s\n", tipo, texto.c_str());
}

// ------------------------------------------------------------
//  Tarjetas registradas (se guardan en la memoria flash)
// ------------------------------------------------------------
struct Tarjeta { String uid; String nombre; };
const int MAX_TARJETAS = 12;
Tarjeta tarjetas[MAX_TARJETAS];
int nTarjetas = 0;

void cargarTarjetas() {
  prefs.begin("tarjetas", true);
  nTarjetas = min((int)prefs.getInt("n", 0), MAX_TARJETAS);
  for (int i = 0; i < nTarjetas; i++) {
    tarjetas[i].uid = prefs.getString(("u" + String(i)).c_str(), "");
    tarjetas[i].nombre = prefs.getString(("n" + String(i)).c_str(), "");
  }
  prefs.end();
}

void guardarTarjetas() {
  prefs.begin("tarjetas", false);
  prefs.clear();
  prefs.putInt("n", nTarjetas);
  for (int i = 0; i < nTarjetas; i++) {
    prefs.putString(("u" + String(i)).c_str(), tarjetas[i].uid);
    prefs.putString(("n" + String(i)).c_str(), tarjetas[i].nombre);
  }
  prefs.end();
}

int buscarTarjeta(const String& uid) {
  for (int i = 0; i < nTarjetas; i++) if (tarjetas[i].uid == uid) return i;
  return -1;
}

// ------------------------------------------------------------
//  LCD 16x2
// ------------------------------------------------------------
String lcdL1, lcdL2;
uint32_t lcdHasta = 0;

// El LCD no tiene tildes ni ñ: las cambiamos por letras simples
String sinTildes(String s) {
  const char* de[] = {"á","é","í","ó","ú","Á","É","Í","Ó","Ú","ñ","Ñ","ü","Ü","º"};
  const char* a[]  = {"a","e","i","o","u","A","E","I","O","U","n","N","u","U","o"};
  for (int i = 0; i < 15; i++) s.replace(de[i], a[i]);
  return s;
}

String a16(String s) {
  s = sinTildes(s);
  if (s.length() > 16) s = s.substring(0, 16);
  while (s.length() < 16) s += ' ';
  return s;
}

void pintarLCD() {
  if (!lcd) return;
  lcd->setCursor(0, 0); lcd->print(a16(lcdL1));
  lcd->setCursor(0, 1); lcd->print(a16(lcdL2));
}

// ms = 0 deja el mensaje fijo
void lcdMostrar(const String& l1, const String& l2, uint32_t ms = 0) {
  lcdL1 = l1; lcdL2 = l2;
  lcdHasta = ms ? millis() + ms : 0;
  pintarLCD();
}

void lcdReposo() {
  if (alarma) lcdMostrar("!! ALARMA !!", "Puerta forzada");
  else if (modoRegistro) lcdMostrar("MODO REGISTRO", "Acerque tarjeta");
  else lcdMostrar(NOMBRE_EDIFICIO, "Acerque tarjeta");
}

void iniciarLCD() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  for (uint8_t dir : {0x27, 0x3F}) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) { lcdDireccion = dir; break; }
  }
  if (!lcdDireccion) { Serial.println("LCD no encontrado en 0x27 ni 0x3F"); return; }
  lcd = new LiquidCrystal_I2C(lcdDireccion, 16, 2);
  lcd->init();
  lcd->backlight();
  Serial.printf("LCD listo en 0x%02X\n", lcdDireccion);
}

// Si el voltaje cae (por ejemplo, cuando arranca el servo) el LCD puede quedar con
// letras raras: lo reiniciamos y volvemos a escribir el mensaje actual.
void reiniciarLCD() {
  if (!lcd) return;
  lcd->init();
  lcd->backlight();
  pintarLCD();
}

// ------------------------------------------------------------
//  Buzzer (activo) sin bloquear el programa
// ------------------------------------------------------------
int bipRestantes = 0;
uint16_t bipOn = 0, bipOff = 0;
uint32_t bipProx = 0;
bool bipSonando = false;

void bip(int veces, uint16_t on, uint16_t off) {
  bipRestantes = veces; bipOn = on; bipOff = off; bipProx = millis(); bipSonando = false;
}

void actualizarBuzzer() {
  uint32_t ahora = millis();
  if (alarma) { digitalWrite(PIN_BUZZER, (ahora / 250) % 2 == 0); return; }
  if (!bipSonando && bipRestantes <= 0) { digitalWrite(PIN_BUZZER, LOW); return; }
  if ((int32_t)(ahora - bipProx) < 0) return;
  if (bipSonando) {
    bipSonando = false; bipRestantes--;
    digitalWrite(PIN_BUZZER, LOW);
    bipProx = ahora + bipOff;
  } else if (bipRestantes > 0) {
    bipSonando = true;
    digitalWrite(PIN_BUZZER, HIGH);
    bipProx = ahora + bipOn;
  }
}

// ------------------------------------------------------------
//  LEDs de estado
// ------------------------------------------------------------
void actualizarLeds() {
  uint32_t ahora = millis();
  digitalWrite(PIN_LED_VERDE, vigente(accesoHasta) || vigente(verdeHasta));
  bool rojo = false;
  if (alarma) rojo = (ahora / 300) % 2 == 0;
  else if (vigente(rojoHasta)) rojo = (ahora / 150) % 2 == 0;
  else if (modoRegistro) rojo = (ahora / 700) % 2 == 0;
  digitalWrite(PIN_LED_ROJO, rojo);
}

// ------------------------------------------------------------
//  Acceso y alarma
// ------------------------------------------------------------
void apagarAlarma(const String& motivo) {
  if (!alarma) return;
  alarma = false;
  digitalWrite(PIN_BUZZER, LOW);
  evento('s', motivo);
  lcdReposo();
}

void dispararAlarma() {
  alarma = true;
  evento('x', "Puerta abierta sin tarjeta válida: alarma activada");
  lcdReposo();
}

void concederAcceso(const String& l1, const String& l2) {
  accesoHasta = millis() + TIEMPO_ACCESO_MS;
  if (alarma) apagarAlarma("Alarma apagada por un acceso válido");
  lcdMostrar(l1, l2, TIEMPO_ACCESO_MS);
  bip(1, 120, 0);
}

// ------------------------------------------------------------
//  Sensor magnético de la puerta (con antirrebote)
// ------------------------------------------------------------
bool lecturaPuerta() { return digitalRead(PIN_PUERTA) != PUERTA_CERRADA_NIVEL; }

void revisarPuerta() {
  static bool ultimo = false;
  static uint32_t desde = 0;
  bool abierta = lecturaPuerta();
  if (abierta != ultimo) { ultimo = abierta; desde = millis(); return; }
  if (millis() - desde < 60 || abierta == puertaAbierta) return;

  puertaAbierta = abierta;
  if (!abierta) { evento('p', "Puerta cerrada"); return; }
  if (vigente(accesoHasta)) {
    evento('p', "Puerta abierta con acceso válido");
  } else {
    evento('p', "Puerta abierta");
    if (armada && !alarma) dispararAlarma();
  }
}

// ------------------------------------------------------------
//  Lector RFID
// ------------------------------------------------------------
String uidAnterior;
uint32_t uidAnteriorMs = 0;

void revisarRC522() {
  static uint32_t ultimaRevision = 0;
  if (millis() - ultimaRevision < 30000) return;
  ultimaRevision = millis();
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  bool ok = v != 0x00 && v != 0xFF;
  if (!ok) { rfid.PCD_Init(); v = rfid.PCD_ReadRegister(MFRC522::VersionReg); ok = v != 0x00 && v != 0xFF; }
  if (ok != rfidOk) evento('s', ok ? "Lector RFID conectado" : "Lector RFID sin respuesta: revisa sus cables");
  rfidOk = ok;
}

void registrarTarjeta(const String& uid) {
  modoRegistro = false;
  int i = buscarTarjeta(uid);
  if (i >= 0) {
    evento('t', "La tarjeta " + uid + " ya era de " + tarjetas[i].nombre, uid, true, tarjetas[i].nombre);
    lcdMostrar("YA REGISTRADA", tarjetas[i].nombre, 3000);
  } else if (nTarjetas >= MAX_TARJETAS) {
    evento('t', "No hay espacio para más tarjetas");
    lcdMostrar("MEMORIA LLENA", "Borra una", 3000);
  } else {
    tarjetas[nTarjetas].uid = uid;
    tarjetas[nTarjetas].nombre = nombreRegistro;
    nTarjetas++;
    guardarTarjetas();
    evento('t', "Tarjeta " + uid + " registrada para " + nombreRegistro, uid, true, nombreRegistro);
    lcdMostrar("TARJETA GUARDADA", nombreRegistro, 3000);
    verdeHasta = millis() + 1500;
  }
  bip(2, 80, 80);
}

void leerRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  String uid;
  for (byte i = 0; i < rfid.uid.size; i++) {
    char b[4];
    snprintf(b, sizeof(b), i ? " %02X" : "%02X", rfid.uid.uidByte[i]);
    uid += b;
  }
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  // la misma tarjeta pegada al lector no cuenta dos veces
  if (uid == uidAnterior && millis() - uidAnteriorMs < 2000) return;
  uidAnterior = uid; uidAnteriorMs = millis();

  if (modoRegistro) { registrarTarjeta(uid); return; }

  int i = buscarTarjeta(uid);
  ultimaUid = uid; ultimaMs = millis(); ultimaOk = i >= 0;
  ultimaNombre = i >= 0 ? tarjetas[i].nombre : "";
  if (i >= 0) {
    evento('a', "Acceso permitido: " + tarjetas[i].nombre, uid);
    concederAcceso("ACCESO PERMITIDO", "Hola, " + tarjetas[i].nombre);
  } else {
    evento('d', "Acceso denegado: tarjeta " + uid, uid);
    lcdMostrar("ACCESO DENEGADO", "Tarjeta invalida", 2500);
    rojoHasta = millis() + 2000;
    bip(3, 90, 90);
  }
}

// ------------------------------------------------------------
//  Cochera (servo con movimiento suave)
// ------------------------------------------------------------
int servoPos = SERVO_CERRADA, servoObj = SERVO_CERRADA;
uint32_t servoPaso = 0, servoQuieto = 0;
bool servoActivo = false;

void moverCochera(bool abrir) {
  int objetivo = abrir ? SERVO_ABIERTA : SERVO_CERRADA;
  if (objetivo == servoObj && servoPos == servoObj) return;
  servoObj = objetivo;
  if (!servo.attached()) servo.attach(PIN_SERVO, 500, 2400);
  servoActivo = true;
  servoQuieto = millis();
  evento('c', abrir ? "Cochera abriéndose" : "Cochera cerrándose");
}

void actualizarServo() {
  if (!servoActivo || millis() - servoPaso < SERVO_MS_POR_GRADO) return;
  servoPaso = millis();
  if (servoPos != servoObj) {
    servoPos += servoPos < servoObj ? 1 : -1;
    servo.write(servoPos);
    servoQuieto = millis();
  } else if (millis() - servoQuieto > 600) {
    servo.detach();          // suelto el servo para que no zumbe quieto
    servoActivo = false;
    reiniciarLCD();          // por si el arranque del servo desconfiguró el LCD
  }
}

const char* estadoCochera() {
  if (servoPos != servoObj) return "moviendo";
  return servoPos == SERVO_ABIERTA ? "abierta" : "cerrada";
}

// ------------------------------------------------------------
//  Luces
// ------------------------------------------------------------
void ponerLuz(int i, bool on) {
  if (i < 0 || i > 2 || luces[i] == on) return;
  luces[i] = on;
  digitalWrite(PIN_LUCES[i], on);
  evento('l', String("Luz ") + NOMBRE_LUZ[i] + (on ? " encendida" : " apagada"));
}

// ------------------------------------------------------------
//  API web
// ------------------------------------------------------------
String js(const String& s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o + "\"";
}

void enviarJSON(const String& s, int codigo = 200) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(codigo, "application/json", s);
}

void responderOk() { enviarJSON("{\"ok\":true}"); }
void responderError(const String& msg) { enviarJSON("{\"ok\":false,\"error\":" + js(msg) + "}", 400); }

void apiEstado() {
  String s;
  s.reserve(900);
  s += "{\"puerta\":"; s += puertaAbierta ? "\"abierta\"" : "\"cerrada\"";
  s += ",\"acceso\":"; s += restanteSeg(accesoHasta);
  s += ",\"alarma\":"; s += alarma ? "true" : "false";
  s += ",\"armada\":"; s += armada ? "true" : "false";
  s += ",\"cochera\":\""; s += estadoCochera(); s += "\"";
  s += ",\"angulo\":"; s += abs(servoPos - SERVO_CERRADA);   // cuánto está abierta, sin importar el sentido del servo
  s += ",\"luces\":["; for (int i = 0; i < 3; i++) { if (i) s += ','; s += luces[i] ? '1' : '0'; } s += "]";
  s += ",\"lcd\":["; s += js(a16(lcdL1)); s += ','; s += js(a16(lcdL2)); s += "]";
  s += ",\"registro\":"; s += modoRegistro ? restanteSeg(registroHasta) : 0;
  s += ",\"registroNombre\":"; s += js(modoRegistro ? nombreRegistro : "");
  s += ",\"ultima\":{\"uid\":"; s += js(ultimaUid);
  s += ",\"nombre\":"; s += js(ultimaNombre);
  s += ",\"ok\":"; s += ultimaOk ? "true" : "false";
  s += ",\"hace\":"; s += ultimaMs ? (millis() - ultimaMs) / 1000 : 0; s += "}";
  s += ",\"tarjetas\":"; s += nTarjetas;
  s += ",\"equipos\":"; s += WiFi.softAPgetStationNum();
  s += ",\"uptime\":"; s += millis() / 1000;
  s += ",\"hora\":"; s += horaBase ? ahoraSeg() : 0;
  s += ",\"ev\":"; s += evSig - 1;
  s += ",\"rfid\":"; s += rfidOk ? "true" : "false";
  s += ",\"lcdOk\":"; s += lcd ? "true" : "false";
  s += ",\"camara\":\"" CAM_IP "\"";
  s += ",\"version\":\"" VERSION "\"}";
  enviarJSON(s);
}

void apiEventos() {
  uint32_t desde = server.arg("desde").toInt();
  String s = "[";
  bool primero = true;
  int inicio = (evHead - evCount + MAX_EV) % MAX_EV;
  for (int k = 0; k < evCount; k++) {
    const Evento& e = eventos[(inicio + k) % MAX_EV];
    if (e.id <= desde) continue;
    if (!primero) s += ',';
    primero = false;
    s += "{\"id\":"; s += e.id;
    s += ",\"t\":"; s += e.seg;
    s += ",\"h\":"; s += e.conHora ? "true" : "false";
    s += ",\"tipo\":\""; s += e.tipo; s += "\"";
    s += ",\"texto\":"; s += js(e.texto); s += "}";
  }
  enviarJSON(s + "]");
}

void apiTarjetas() {
  String s = "[";
  for (int i = 0; i < nTarjetas; i++) {
    if (i) s += ',';
    s += "{\"uid\":" + js(tarjetas[i].uid) + ",\"nombre\":" + js(tarjetas[i].nombre) + "}";
  }
  enviarJSON(s + "]");
}

void empezarRegistro(const String& nombre) {
  nombreRegistro = nombre.substring(0, 20);
  modoRegistro = true;
  registroHasta = millis() + TIEMPO_REGISTRO_MS;
  evento('s', "Esperando la tarjeta de " + nombreRegistro);
  lcdMostrar("MODO REGISTRO", "Acerque tarjeta");
}

void apiRegistrar() {
  String nombre = server.arg("nombre");
  nombre.trim();
  if (nombre.length() == 0 || nombre.length() > 20) return responderError("Escribe un nombre de hasta 20 letras");
  empezarRegistro(nombre);
  responderOk();
}

void apiCancelarRegistro() {
  if (modoRegistro) { modoRegistro = false; evento('s', "Registro cancelado"); lcdReposo(); }
  responderOk();
}

void apiBorrarTarjeta() {
  int i = buscarTarjeta(server.arg("uid"));
  if (i < 0) return responderError("Esa tarjeta no está registrada");
  String nombre = tarjetas[i].nombre;
  for (int k = i; k < nTarjetas - 1; k++) tarjetas[k] = tarjetas[k + 1];
  nTarjetas--;
  guardarTarjetas();
  evento('t', "Tarjeta de " + nombre + " eliminada");
  responderOk();
}

void apiLuz() {
  String n = server.arg("n");
  bool on = server.arg("on") == "1";
  if (n == "todas") { for (int i = 0; i < 3; i++) ponerLuz(i, on); return responderOk(); }
  int i = n.toInt();
  if (n.length() != 1 || i < 0 || i > 2) return responderError("Luz no válida");
  ponerLuz(i, on);
  responderOk();
}

void apiCochera() {
  String a = server.arg("accion");
  if (a == "abrir") moverCochera(true);
  else if (a == "cerrar") moverCochera(false);
  else return responderError("Usa accion=abrir o accion=cerrar");
  responderOk();
}

void apiAbrirPuerta() {
  evento('a', "Acceso abierto desde la app");
  concederAcceso("ACCESO REMOTO", "Pase, por favor");
  responderOk();
}

void apiAlarma() {
  String a = server.arg("accion");
  if (a == "silenciar") apagarAlarma("Alarma silenciada desde la app");
  else if (a == "armar") { armada = true; evento('s', "Alarma activada"); }
  else if (a == "desarmar") { armada = false; apagarAlarma("Alarma silenciada desde la app"); evento('s', "Alarma desactivada"); }
  else return responderError("Usa silenciar, armar o desarmar");
  responderOk();
}

void apiHora() {
  uint32_t epoch = strtoul(server.arg("epoch").c_str(), nullptr, 10);
  if (epoch < 1700000000UL) return responderError("Hora no válida");
  bool primera = horaBase == 0;
  horaBase = epoch; horaBaseMs = millis();
  if (primera) evento('s', "Hora sincronizada con el celular");
  responderOk();
}

void paginaApp() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", WEB_APP);
}

// Cualquier otra dirección lleva a la app (así el celular abre el portal solo)
void noEncontrado() {
  if (server.uri().startsWith("/api/")) return enviarJSON("{\"ok\":false,\"error\":\"No existe\"}", 404);
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void iniciarWeb() {
  server.on("/", HTTP_GET, paginaApp);
  server.on("/api/estado", HTTP_GET, apiEstado);
  server.on("/api/eventos", HTTP_GET, apiEventos);
  server.on("/api/tarjetas", HTTP_GET, apiTarjetas);
  server.on("/api/tarjetas/registrar", HTTP_POST, apiRegistrar);
  server.on("/api/tarjetas/cancelar", HTTP_POST, apiCancelarRegistro);
  server.on("/api/tarjetas/borrar", HTTP_POST, apiBorrarTarjeta);
  server.on("/api/luz", HTTP_POST, apiLuz);
  server.on("/api/cochera", HTTP_POST, apiCochera);
  server.on("/api/puerta/abrir", HTTP_POST, apiAbrirPuerta);
  server.on("/api/alarma", HTTP_POST, apiAlarma);
  server.on("/api/hora", HTTP_POST, apiHora);
  server.onNotFound(noEncontrado);
  server.begin();
}

#if NUBE_ACTIVA
// El nombre del Wi-Fi se busca sin importar mayúsculas ("IPHONE DE RAYYAN" = "iPhone de Rayyan")
String ssidInternet = WIFI_INTERNET_SSID;
bool escaneando = false;
uint32_t escaneoDesde = 0;

void conectarInternet() {
  Serial.printf("[nube] conectando a \"%s\"\n", ssidInternet.c_str());
  WiFi.begin(ssidInternet.c_str(), WIFI_INTERNET_PASS);
}

void buscarInternet() {
  WiFi.disconnect(true);  // apaga solo la parte STA (el Wi-Fi del edificio sigue) para que la búsqueda no choque
  delay(100);
  escaneando = WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING;
  escaneoDesde = millis();
  if (!escaneando) conectarInternet();
}

// cuando termina la búsqueda: toma el nombre exacto (sin importar mayúsculas) y se conecta
void revisarEscaneo() {
  if (!escaneando) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING && millis() - escaneoDesde < 15000) return;
  escaneando = false;
  bool visto = false;
  String lista;
  for (int i = 0; i < n; i++) {
    if (i < 12) lista += "\"" + WiFi.SSID(i) + "\" ";
    if (!visto && WiFi.SSID(i).equalsIgnoreCase(WIFI_INTERNET_SSID)) { ssidInternet = WiFi.SSID(i); visto = true; }
  }
  WiFi.scanDelete();
  if (n > 0) Serial.printf("[nube] redes: %s\n", lista.c_str());
  Serial.printf("[nube] %d redes encontradas%s\n", n < 0 ? 0 : n, visto ? "" : " (no veo el hotspot: ¿está en 2,4 GHz y con la pantalla abierta?)");
  conectarInternet();
}
#endif

void iniciarWiFi() {
  // AP + STA: el edificio sigue creando su propio Wi-Fi (modo local, sin internet)
  // y además, si hay secretos.h, se conecta a un Wi-Fi con internet para la web.
  WiFi.mode(NUBE_ACTIVA ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID, AP_PASS, AP_CANAL, 0, AP_MAX_EQUIPOS);
  WiFi.setSleep(false);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.printf("Wi-Fi \"%s\" listo · abre http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
#if NUBE_ACTIVA
  WiFi.setAutoReconnect(true);
  Serial.printf("Buscando \"%s\" para la web https://%s ...\n", WIFI_INTERNET_SSID, NUBE_HOST);
  buscarInternet();       // en segundo plano: el edificio no espera a internet
#endif
}

// ------------------------------------------------------------
//  Nube (https://NUBE_HOST): cada segundo el edificio manda su estado y sus
//  eventos, y recibe las órdenes de la web y la lista de tarjetas.
//  La conexión HTTPS corre en una tarea aparte (núcleo 0) para que el
//  lector, la alarma y el portón nunca esperen a internet.
// ------------------------------------------------------------
#if NUBE_ACTIVA
SemaphoreHandle_t nubeMutex;
String nubeSalida, nubeRespuesta;
volatile bool nubePedido = false, nubeListo = false, nubeConectada = false;
uint32_t tvLocal = 0;
uint32_t nubeUltimoOk = 0;

void tareaNube(void*) {
  WiFiClientSecure cliente;
  cliente.setCACert(CA_NUBE);
  HTTPClient http;
  http.setReuse(true);
  int fallosTls = 0;
  bool sinVerificar = false;
  for (;;) {
    if (!nubePedido || WiFi.status() != WL_CONNECTED) { vTaskDelay(pdMS_TO_TICKS(50)); continue; }
    xSemaphoreTake(nubeMutex, portMAX_DELAY);
    String cuerpo = nubeSalida;
    xSemaphoreGive(nubeMutex);

    String r;
    int codigo = -1;
    if (http.begin(cliente, NUBE_HOST, 443, "/api/dispositivo/sync", true)) {
      http.setTimeout(6000);
      http.addHeader("Content-Type", "application/json");
      http.addHeader("X-Token", TOKEN_DISPOSITIVO);
      codigo = http.POST(cuerpo);
      if (codigo == 200) r = http.getString();
    }
    if (codigo != 200) {
      char err[96] = "";
      int e = cliente.lastError(err, sizeof(err));
      Serial.printf("[nube] error %d (tls %d: %s)\n", codigo, e, err);
      http.end();
      cliente.stop();
      // si el certificado no se puede verificar, sigue cifrado pero sin verificarlo
      if (codigo < 0 && e != 0 && !sinVerificar && ++fallosTls >= 3) {
        cliente.setInsecure();
        sinVerificar = true;
        Serial.println("[nube] no pude verificar el certificado: sigo con HTTPS sin verificarlo");
      }
      vTaskDelay(pdMS_TO_TICKS(1000));
    } else fallosTls = 0;

    xSemaphoreTake(nubeMutex, portMAX_DELAY);
    nubeRespuesta = r;
    nubeConectada = codigo == 200;
    nubePedido = false;
    nubeListo = true;
    xSemaphoreGive(nubeMutex);
  }
}

// Prepara lo que se manda: estado actual + hasta 10 eventos pendientes
void prepararEnvio() {
  JsonDocument d;
  JsonObject e = d["estado"].to<JsonObject>();
  e["puerta"] = puertaAbierta ? "abierta" : "cerrada";
  e["acceso"] = restanteSeg(accesoHasta);
  e["alarma"] = alarma;
  e["armada"] = armada;
  e["cochera"] = estadoCochera();
  e["angulo"] = abs(servoPos - SERVO_CERRADA);
  JsonArray l = e["luces"].to<JsonArray>();
  for (int i = 0; i < 3; i++) l.add(luces[i]);
  JsonArray lc = e["lcd"].to<JsonArray>();
  lc.add(a16(lcdL1)); lc.add(a16(lcdL2));
  e["rfid"] = rfidOk;
  e["registro"] = modoRegistro ? restanteSeg(registroHasta) : 0;
  e["uptime"] = millis() / 1000;
  e["version"] = VERSION;

  nubeEnviados = min(nPorSubir, 10);
  JsonArray evs = d["eventos"].to<JsonArray>();
  for (int k = 0; k < nubeEnviados; k++) {
    JsonObject o = evs.add<JsonObject>();
    o["tipo"] = String(porSubir[k].tipo);
    o["texto"] = porSubir[k].texto;
    if (porSubir[k].uid.length()) o["uid"] = porSubir[k].uid;
    if (porSubir[k].registro) { o["registro"] = true; o["nombre"] = porSubir[k].nombre; }
  }
  d["tv"] = tvLocal;

  String salida;
  serializeJson(d, salida);
  xSemaphoreTake(nubeMutex, portMAX_DELAY);
  nubeSalida = salida;
  nubePedido = true;
  xSemaphoreGive(nubeMutex);
}

void aplicarComando(JsonObject c) {
  String tipo = c["tipo"] | "";
  if (tipo == "luz") ponerLuz(c["n"] | -1, (c["on"] | 0) != 0);
  else if (tipo == "cochera") moverCochera(String(c["accion"] | "") == "abrir");
  else if (tipo == "puerta") { evento('a', "Acceso abierto desde la web"); concederAcceso("ACCESO REMOTO", "Pase, por favor"); }
  else if (tipo == "alarma") {
    String a = c["accion"] | "";
    if (a == "silenciar") apagarAlarma("Alarma silenciada desde la web");
    else if (a == "armar") { armada = true; evento('s', "Alarma activada desde la web"); }
    else if (a == "desarmar") { armada = false; apagarAlarma("Alarma silenciada desde la web"); evento('s', "Alarma desactivada desde la web"); }
  }
  else if (tipo == "registrar") empezarRegistro(String(c["nombre"] | "Residente"));
  else if (tipo == "cancelar_registro") { if (modoRegistro) { modoRegistro = false; evento('s', "Registro cancelado"); lcdReposo(); } }
}

void procesarRespuesta(const String& r) {
  // los eventos enviados ya llegaron: se quitan de la cola
  for (int k = nubeEnviados; k < nPorSubir; k++) porSubir[k - nubeEnviados] = porSubir[k];
  nPorSubir -= nubeEnviados;
  nubeEnviados = 0;

  JsonDocument d;
  if (deserializeJson(d, r)) return;
  uint32_t hora = d["hora"] | 0;
  if (hora > 1700000000UL) {
    bool primera = horaBase == 0;
    horaBase = hora; horaBaseMs = millis();
    if (primera) evento('s', "Hora sincronizada con internet");
  }
  for (JsonObject c : d["comandos"].as<JsonArray>()) aplicarComando(c);

  // la lista de tarjetas de la web manda (solo llega cuando cambió)
  if (d["tarjetas"].is<JsonArray>()) {
    nTarjetas = 0;
    for (JsonObject t : d["tarjetas"].as<JsonArray>()) {
      if (nTarjetas >= MAX_TARJETAS) break;
      tarjetas[nTarjetas].uid = String(t["uid"] | "");
      tarjetas[nTarjetas].nombre = String(t["nombre"] | "");
      nTarjetas++;
    }
    guardarTarjetas();
    tvLocal = d["tv"] | 0;
    prefs.begin("nube", false); prefs.putUInt("tv", tvLocal); prefs.end();
    Serial.printf("[nube] %d tarjetas actualizadas desde la web\n", nTarjetas);
  }
}

void iniciarNube() {
  prefs.begin("nube", true); tvLocal = prefs.getUInt("tv", 0); prefs.end();
  // primera vez con la web: sube las tarjetas que ya estaban guardadas en el ESP32
  if (tvLocal == 0)
    for (int i = 0; i < nTarjetas; i++)
      evento('t', "Tarjeta " + tarjetas[i].uid + " de " + tarjetas[i].nombre + " subida a la web", tarjetas[i].uid, true, tarjetas[i].nombre);
  nubeMutex = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(tareaNube, "nube", 10240, nullptr, 1, nullptr, 0);
}

void atenderNube() {
  static uint32_t ultimoEnvio = 0, ultimoIntentoWifi = 0;
  static bool avisado = false;
  bool conectado = WiFi.status() == WL_CONNECTED;
  if (conectado != avisado) {
    avisado = conectado;
    if (conectado) evento('s', "Conectado a internet (" + WiFi.localIP().toString() + ")");
    else Serial.println("[nube] sin internet: el edificio sigue funcionando en modo local");
  }
  // sin internet: reintenta cada minuto (no más seguido, para no molestar al Wi-Fi local)
  // (la búsqueda de redes es en segundo plano para no frenar el lector ni la alarma)
  revisarEscaneo();
  if (!conectado && !escaneando && millis() - ultimoIntentoWifi > 60000) {
    ultimoIntentoWifi = millis();
    buscarInternet();
  }

  bool listo = false; String r; bool ok = false;
  xSemaphoreTake(nubeMutex, portMAX_DELAY);
  if (nubeListo) { listo = true; nubeListo = false; r = nubeRespuesta; nubeRespuesta = ""; ok = nubeConectada; }
  bool ocupado = nubePedido;
  xSemaphoreGive(nubeMutex);
  if (listo) {
    if (ok) { nubeUltimoOk = millis(); procesarRespuesta(r); }
    else nubeEnviados = 0;          // no llegó: se vuelven a mandar en el próximo intento
  }

  uint32_t cada = nPorSubir ? 300 : 1000;   // si hay eventos nuevos, se mandan de inmediato
  if (conectado && !ocupado && !listo && millis() - ultimoEnvio > cada) {
    ultimoEnvio = millis();
    prepararEnvio();
  }
}
#endif

// ------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nEdificio IoT · Residencial 25 · v" VERSION);

  pinMode(PIN_PUERTA, INPUT_PULLUP);
  for (uint8_t p : {PIN_BUZZER, PIN_LED_VERDE, PIN_LED_ROJO, PIN_LUZ_101, PIN_LUZ_201, PIN_LUZ_301}) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }

  iniciarLCD();
  lcdMostrar(NOMBRE_EDIFICIO, "Iniciando...");

  SPI.begin();
  rfid.PCD_Init();
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  rfidOk = v != 0x00 && v != 0xFF;
  Serial.printf("RC522 version 0x%02X %s\n", v, rfidOk ? "OK" : "(no responde)");

  servo.setPeriodHertz(50);
  servo.attach(PIN_SERVO, 500, 2400);
  servo.write(SERVO_CERRADA);
  servoActivo = true;
  servoQuieto = millis();

  cargarTarjetas();
  puertaAbierta = lecturaPuerta();

  iniciarWiFi();
  iniciarWeb();
#if NUBE_ACTIVA
  iniciarNube();
#endif

  evento('s', String("Sistema iniciado · ") + nTarjetas + " tarjetas registradas");
  if (!rfidOk) evento('s', "Lector RFID sin respuesta: revisa sus cables");
  if (!lcd) evento('s', "LCD no encontrado: revisa SDA 21 y SCL 22");
  lcdReposo();
}

void loop() {
  dns.processNextRequest();
  server.handleClient();

  leerRFID();
  revisarRC522();
  revisarPuerta();
  actualizarServo();
  actualizarBuzzer();
  actualizarLeds();
#if NUBE_ACTIVA
  atenderNube();
#endif

  if (modoRegistro && !vigente(registroHasta)) {
    modoRegistro = false;
    evento('s', "Se acabó el tiempo para registrar la tarjeta");
    lcdReposo();
  }
  if (lcdHasta && !vigente(lcdHasta)) { lcdHasta = 0; lcdReposo(); }

  // cada 30 s el LCD se reinicia por si algo lo desconfiguró
  static uint32_t ultimoRepinte = 0;
  if (millis() - ultimoRepinte > 30000) { ultimoRepinte = millis(); reiniciarLCD(); }
}
