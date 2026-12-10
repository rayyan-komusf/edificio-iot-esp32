/*
  Edificio IoT · Cámara de la entrada
  ESP32-CAM AI-Thinker (placa "AI Thinker ESP32-CAM", core esp32 de Espressif 3.x)

  Se conecta a la red Wi-Fi que crea el ESP32 del edificio, con IP fija 192.168.4.50.
    http://192.168.4.50/          página simple de prueba
    http://192.168.4.50:81/stream video en vivo (lo usa la app)
    http://192.168.4.50/capture   una foto JPG
    http://192.168.4.50/flash?on=1  prende (on=0 apaga) el LED flash
  Con secretos.h (modo web): al arrancar intenta primero el Wi-Fi con internet y,
  si lo encuentra, sube una imagen a https://NUBE_HOST cada 0,7-2 s (la web la muestra
  y guarda la foto de cada entrada). Si no hay internet, usa la red del edificio como antes.
  No necesita librerías extra.
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "esp_camera.h"
#include "esp_http_server.h"
#include "ca_nube.h"
#if __has_include("secretos.h")
  #include "secretos.h"
  #define NUBE_ACTIVA 1
#else
  #define NUBE_ACTIVA 0
#endif

bool modoNube = false;     // true = conectada al Wi-Fi con internet

// ---- Debe coincidir con config.h del ESP32 del edificio ----
const char* WIFI_SSID = "Residencial-25";
const char* WIFI_PASS = "edificio2026";
IPAddress IP_CAMARA(192, 168, 4, 50);
IPAddress PUERTA_ENLACE(192, 168, 4, 1);
IPAddress MASCARA(255, 255, 255, 0);

// ---- Pines de la ESP32-CAM AI-Thinker ----
#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27
#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22
#define FLASH_GPIO_NUM   4

httpd_handle_t servidorWeb = NULL;
httpd_handle_t servidorVideo = NULL;

#define LIMITE "frontera-camara-residencial25"
static const char* TIPO_VIDEO = "multipart/x-mixed-replace;boundary=" LIMITE;
static const char* SEPARADOR = "\r\n--" LIMITE "\r\n";
static const char* CABECERA_PARTE = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static esp_err_t paginaInicio(httpd_req_t* req) {
  static const char html[] =
    "<!doctype html><meta name=viewport content='width=device-width'>"
    "<title>Camara</title><body style='margin:0;background:#111;color:#eee;font-family:sans-serif;text-align:center'>"
    "<p>Camara de la entrada · Residencial 25</p>"
    "<img src='http://192.168.4.50:81/stream' style='width:100%;max-width:800px'></body>";
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t foto(httpd_req_t* req) {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) { httpd_resp_send_500(req); return ESP_FAIL; }
  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=entrada.jpg");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  esp_err_t r = httpd_resp_send(req, (const char*)fb->buf, fb->len);
  esp_camera_fb_return(fb);
  return r;
}

static esp_err_t flash(httpd_req_t* req) {
  char consulta[16] = {0}, valor[4] = {0};
  bool on = false;
  if (httpd_req_get_url_query_str(req, consulta, sizeof(consulta)) == ESP_OK &&
      httpd_query_key_value(consulta, "on", valor, sizeof(valor)) == ESP_OK) on = valor[0] == '1';
  digitalWrite(FLASH_GPIO_NUM, on);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_sendstr(req, on ? "{\"flash\":true}" : "{\"flash\":false}");
}

static esp_err_t video(httpd_req_t* req) {
  char cabecera[64];
  esp_err_t r = httpd_resp_set_type(req, TIPO_VIDEO);
  if (r != ESP_OK) return r;
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  while (true) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) { r = ESP_FAIL; break; }
    size_t n = snprintf(cabecera, sizeof(cabecera), CABECERA_PARTE, (unsigned)fb->len);
    r = httpd_resp_send_chunk(req, SEPARADOR, strlen(SEPARADOR));
    if (r == ESP_OK) r = httpd_resp_send_chunk(req, cabecera, n);
    if (r == ESP_OK) r = httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    if (r != ESP_OK) break;   // el celular cerró la app o se desconectó
  }
  return r;
}

bool iniciarCamara(int xclk) {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM; c.pin_d1 = Y3_GPIO_NUM; c.pin_d2 = Y4_GPIO_NUM; c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM; c.pin_d5 = Y7_GPIO_NUM; c.pin_d6 = Y8_GPIO_NUM; c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM; c.pin_pclk = PCLK_GPIO_NUM;
  c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href = HREF_GPIO_NUM;
  c.pin_sccb_sda = SIOD_GPIO_NUM; c.pin_sccb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM; c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = xclk;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (psramFound()) {
    c.frame_size = FRAMESIZE_VGA;     // 640x480
    c.jpeg_quality = 12;
    c.fb_count = 2;
    c.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    c.frame_size = FRAMESIZE_QVGA;    // 320x240
    c.jpeg_quality = 14;
    c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_DRAM;
    c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) { Serial.printf("Error al iniciar la cámara: 0x%x\n", err); return false; }
  sensor_t* s = esp_camera_sensor_get();
  Serial.printf("Sensor detectado: 0x%04X (%s)\n", s->id.PID,
                s->id.PID == OV2640_PID ? "OV2640" : s->id.PID == OV3660_PID ? "OV3660" : s->id.PID == OV5640_PID ? "OV5640" : "otro");
  s->set_vflip(s, 1);      // si la imagen sale de cabeza, cambia 1 por 0
  s->set_hmirror(s, 0);
  if (s->id.PID == OV3660_PID) {   // la OV3660 sale oscura y muy saturada por defecto
    s->set_brightness(s, 1);
    s->set_saturation(s, -2);
  }
  return true;
}

// La cinta plana a veces no responde al primer intento: probamos de nuevo con un reloj más lento
bool iniciarCamaraConReintentos() {
  const int relojes[] = {20000000, 10000000, 10000000, 8000000};
  for (int i = 0; i < 4; i++) {
    if (iniciarCamara(relojes[i])) return true;
    esp_camera_deinit();
    Serial.printf("Intento %d falló, reintento con xclk=%d\n", i + 1, relojes[i + 1 < 4 ? i + 1 : 3]);
    delay(300);
  }
  return false;
}

void iniciarServidores() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  httpd_uri_t uInicio = {"/", HTTP_GET, paginaInicio, NULL};
  httpd_uri_t uFoto = {"/capture", HTTP_GET, foto, NULL};
  httpd_uri_t uFlash = {"/flash", HTTP_GET, flash, NULL};
  if (httpd_start(&servidorWeb, &config) == ESP_OK) {
    httpd_register_uri_handler(servidorWeb, &uInicio);
    httpd_register_uri_handler(servidorWeb, &uFoto);
    httpd_register_uri_handler(servidorWeb, &uFlash);
  }
  config.server_port = 81;
  config.ctrl_port += 1;
  httpd_uri_t uVideo = {"/stream", HTTP_GET, video, NULL};
  if (httpd_start(&servidorVideo, &config) == ESP_OK) {
    httpd_register_uri_handler(servidorVideo, &uVideo);
  }
}

// Intenta el Wi-Fi con internet (15 s). Si no aparece, se queda en la red local del edificio.
bool conectarInternet() {
#if NUBE_ACTIVA
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  // el nombre se busca sin importar mayúsculas ("IPHONE DE RAYYAN" = "iPhone de Rayyan")
  String ssid = WIFI_INTERNET_SSID;
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) if (WiFi.SSID(i).equalsIgnoreCase(WIFI_INTERNET_SSID)) { ssid = WiFi.SSID(i); break; }
  WiFi.scanDelete();
  WiFi.begin(ssid.c_str(), WIFI_INTERNET_PASS);
  Serial.printf("Buscando \"%s\" (internet)", ssid.c_str());
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print('.'); }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf(" listo · IP %s · subiendo a https://%s\n", WiFi.localIP().toString().c_str(), NUBE_HOST);
    return true;
  }
  Serial.println(" no está: uso la red del edificio");
  WiFi.disconnect(true);
  delay(200);
#endif
  return false;
}

#if NUBE_ACTIVA
// Sube la imagen actual. El servidor responde cuánto esperar: 0,7 s si alguien está
// mirando o si hay una entrada esperando foto; 2 s si nadie mira.
uint32_t subirImagen() {
  static WiFiClientSecure cliente;
  static HTTPClient http;
  static bool listo = false, sinVerificar = false;
  static int fallosTls = 0;
  if (!listo) { cliente.setCACert(CA_NUBE); http.setReuse(true); listo = true; }

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return 1000;
  uint32_t espera = 2000;
  if (http.begin(cliente, NUBE_HOST, 443, "/api/camara/frame", true)) {
    http.setTimeout(8000);
    http.addHeader("Content-Type", "image/jpeg");
    http.addHeader("X-Token", TOKEN_CAMARA);
    int codigo = http.POST(fb->buf, fb->len);
    if (codigo == 200) {
      String r = http.getString();
      int i = r.indexOf("\"espera\":");
      if (i >= 0) espera = constrain(r.substring(i + 9).toInt(), 300, 5000);
      fallosTls = 0;
    } else {
      char err[96] = "";
      int e = cliente.lastError(err, sizeof(err));
      Serial.printf("[nube] error %d (tls %d: %s)\n", codigo, e, err);
      http.end();
      cliente.stop();
      if (codigo < 0 && e != 0 && !sinVerificar && ++fallosTls >= 3) {
        cliente.setInsecure();
        sinVerificar = true;
        Serial.println("[nube] no pude verificar el certificado: sigo con HTTPS sin verificarlo");
      }
      espera = 3000;
    }
  }
  esp_camera_fb_return(fb);
  return espera;
}
#endif

void conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.config(IP_CAMARA, PUERTA_ENLACE, MASCARA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Conectando a la red del edificio");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print('.'); }
  Serial.println(WiFi.status() == WL_CONNECTED ? " listo" : " sin respuesta, sigo intentando");
}

void setup() {
  Serial.begin(115200);
  pinMode(FLASH_GPIO_NUM, OUTPUT);
  digitalWrite(FLASH_GPIO_NUM, LOW);

  if (!iniciarCamaraConReintentos()) {
    // parpadeo corto del flash = la cámara no arrancó (revisa el cable plano)
    for (int i = 0; i < 6; i++) { digitalWrite(FLASH_GPIO_NUM, i % 2); delay(80); }
    delay(3000);
    ESP.restart();
  }
  modoNube = conectarInternet();
  if (!modoNube) conectarWiFi();
  iniciarServidores();
  Serial.printf("Video en http://%s:81/stream\n", WiFi.localIP().toString().c_str());
}

void loop() {
#if NUBE_ACTIVA
  if (modoNube) {
    static uint32_t proxima = 0, sinRed = 0;
    if (WiFi.status() != WL_CONNECTED) {
      if (!sinRed) sinRed = millis();
      if (millis() - sinRed > 60000) ESP.restart();   // un minuto sin internet: reinicia y vuelve a elegir red
      delay(200);
      return;
    }
    sinRed = 0;
    if ((int32_t)(millis() - proxima) >= 0) proxima = millis() + subirImagen();
    delay(20);
    return;
  }
#endif
  static uint32_t ultimaRevision = 0;
  if (millis() - ultimaRevision > 5000) {
    ultimaRevision = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Sin red del edificio, reconectando...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
  }
  delay(50);
}
