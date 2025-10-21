#include "esp_camera.h"
#include "WiFi.h"
#include "WebServer.h"

// Pines ESP32-CAM AI-Thinker
#define PWDN_GPIO_NUM    32
#define RESET_GPIO_NUM   -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM    26
#define SIOC_GPIO_NUM    27
#define Y9_GPIO_NUM      35
#define Y8_GPIO_NUM      34
#define Y7_GPIO_NUM      39
#define Y6_GPIO_NUM      36
#define Y5_GPIO_NUM      21
#define Y4_GPIO_NUM      19
#define Y3_GPIO_NUM      18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM   25
#define HREF_GPIO_NUM    23
#define PCLK_GPIO_NUM    22

#define FLASH_LED_PIN    4   // 🔦 Pin del flash LED

const char* ssid = "ROUTERTWO";
const char* password = "CasaAmarilla2013@";

WebServer server(80);
bool capturaEnCurso = false; // Evita capturas simultáneas

void handleCapture() {
  if (capturaEnCurso) {
    server.send(503, "text/plain", "Captura en curso, intenta de nuevo");
    return;
  }

  capturaEnCurso = true;

  // 🔦 Enciende el flash antes de capturar
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(200); // espera breve para iluminar bien

  camera_fb_t * fb = esp_camera_fb_get();

  // 🔦 Apaga el flash justo después de la captura
  digitalWrite(FLASH_LED_PIN, LOW);

  if (!fb) {
    server.send(500, "text/plain", "Error al capturar foto");
    capturaEnCurso = false;
    return;
  }

  WiFiClient client = server.client();

  // Cabeceras HTTP
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: image/jpeg");
  client.print("Content-Length: ");
  client.println(fb->len);
  client.println("Connection: close");
  client.println();

  // Enviar imagen binaria
  client.write(fb->buf, fb->len);
  client.flush(); // aseguramos que todo se envíe

  // Liberar buffer
  esp_camera_fb_return(fb);

  capturaEnCurso = false;

  Serial.println("📸 Foto enviada correctamente");
}

void setup() {
  Serial.begin(115200);
  Serial.println("Inicializando cámara...");

  // Configurar pin del flash
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW); // apagado al inicio

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // ⚡ AJUSTES PARA VELOCIDAD Y ESTABILIDAD
  config.frame_size = FRAMESIZE_QVGA; // tamaño pequeño → más rápido
  config.jpeg_quality = 12;           // calidad estable
  config.fb_count = 2;                // doble buffer

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("❌ Error al inicializar la cámara");
    return;
  }

  WiFi.begin(ssid, password);
  Serial.print("Conectando a Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("✅ Conectado! IP: ");
  Serial.println(WiFi.localIP());

  server.on("/capture", HTTP_GET, handleCapture);
  server.begin();
  Serial.println("🌐 Servidor HTTP iniciado en /capture");
}

void loop() {
  server.handleClient();
}


