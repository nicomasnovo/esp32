#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"

// ============================================
// Configuración TFT ST7735 80x160
// ============================================
#define TFT_CS    5   // D5
#define TFT_DC    2   // D2
#define TFT_RST   4   // D4
#define TFT_SCLK  18  // D18
#define TFT_MOSI  23  // D23

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// LED integrado (GPIO 2 - pero lo usa la TFT como DC)
// Así que no usamos el LED integrado
// const int LED_PIN = 2;

void displayMessage(const char* line1, const char* line2 = "", const char* line3 = "") {
  tft.fillScreen(ST7735_BLACK);
  tft.setCursor(0, 0);
  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE);
  tft.println(line1);

  if (strlen(line2) > 0) {
    tft.setCursor(0, 20);
    tft.println(line2);
  }

  if (strlen(line3) > 0) {
    tft.setCursor(0, 40);
    tft.println(line3);
  }
}

void displayIP(const char* label, const char* ip) {
  tft.fillScreen(ST7735_BLACK);

  tft.setCursor(0, 5);
  tft.setTextSize(1);
  tft.setTextColor(ST7735_GREEN);
  tft.println("OTA Ready v2");

  tft.setCursor(0, 25);
  tft.setTextSize(1);
  tft.setTextColor(ST7735_CYAN);
  tft.println("IP:");

  tft.setCursor(0, 45);
  tft.setTextSize(2);
  tft.setTextColor(ST7735_WHITE);
  tft.println(ip);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32 OTA Demo v2 ===");

  // Inicializar SPI y TFT
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  // Probar distintos tabs si hay línea en el borde:
  // INITR_GREENTAB, INITR_REDTAB, INITR_BLACKTAB, INITR_144GREENTAB
  tft.initR(INITR_BLACKTAB);  // Suele funcionar mejor para 80x160
  tft.setRotation(1);  // Horizontal
  tft.fillScreen(ST7735_BLACK);

  displayMessage("Iniciando...", "ESP32 OTA v2");
  delay(1000);

  // Conectar WiFi
  displayMessage("Conectando:", WIFI_SSID);
  Serial.printf("Conectando a %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 20) {
    delay(500);
    Serial.print(".");
    wifiAttempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    String mac = WiFi.macAddress();

    Serial.println("\n✓ WiFi conectado!");
    Serial.printf("  IP: %s\n", ip.c_str());

    // Mostrar IP en TFT
    displayIP("WiFi OK! IP:", ip.c_str());

    // Configurar OTA
    ArduinoOTA.setPassword(OTA_PASSWORD);

    ArduinoOTA.onStart([]() {
      Serial.println("\n→ Iniciando OTA...");
      displayMessage("OTA Update", "Recibiendo...");
    });

    ArduinoOTA.onEnd([]() {
      Serial.println("\n✓ OTA completada!");
      displayMessage("OTA OK!", "Reiniciando...");
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("  %u%%\r", (progress / (total / 100)));
    });

    ArduinoOTA.onError([](ota_error_t error) {
      Serial.printf("\n✗ Error OTA[%u]\n", error);
      displayMessage("OTA Error!", String(error).c_str());
    });

    ArduinoOTA.begin();
    Serial.println("OTA listo");
    Serial.printf("  Puerto: %d\n", OTA_PORT);
  } else {
    Serial.println("\n✗ WiFi FAIL");
    displayMessage("WiFi FAIL", "Sin conexion");
  }

  Serial.println("--- Listo ---");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    ArduinoOTA.handle();
  }
}
