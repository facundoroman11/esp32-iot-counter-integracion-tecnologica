#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config.h"

// Constructor para pantalla OLED 1.3" SH1106 I2C (128x64)
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// Temporizador no bloqueante con millis()
unsigned long ultimoTiempoConsulta = 0;
const unsigned long INTERVALO_CONSULTA = 30000; 

// Función auxiliar para mostrar mensajes simples de 1 o 2 líneas
void mostrarMensaje(const char* linea1, const char* linea2 = "") {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 15, linea1);
  if (linea2[0] != '\0') {
    u8g2.drawStr(0, 32, linea2);
  }
  u8g2.sendBuffer();
}

// Función para conectar a Wi-Fi
void conectarWiFi() {
  mostrarMensaje("Conectando a WiFi...", WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println(F("\nConectado a Wi-Fi"));
  mostrarMensaje("WiFi Conectado!");
  delay(1000);
}

// Función para obtener los suscriptores desde la API de YouTube
void obtenerSuscriptores() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  mostrarMensaje("Consultando YouTube...");

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15000);

  String url = "https://www.googleapis.com/youtube/v3/channels?part=statistics&id=" + String(YOUTUBE_CHANNEL_ID) + "&key=" + String(YOUTUBE_API_KEY);
  
  HTTPClient http;
  http.setTimeout(15000);

  if (http.begin(client, url)) {
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      
      DynamicJsonDocument doc(2048);
      DeserializationError error = deserializeJson(doc, payload);

      if (!error) {
        const char* subs = doc["items"][0]["statistics"]["subscriberCount"];
        
        if (subs) {
          u8g2.initDisplay();
          u8g2.setPowerSave(0);
          u8g2.clearBuffer();
          
          u8g2.setFont(u8g2_font_ncenB08_tr);
          u8g2.drawStr(0, 12, "YOUTUBE COUNTER");
          
          u8g2.setFont(u8g2_font_ncenB18_tr);
          u8g2.drawStr(0, 42, subs);
          
          int anchoNumero = u8g2.getStrWidth(subs);
          u8g2.setFont(u8g2_font_ncenB08_tr);
          u8g2.drawStr(anchoNumero + 6, 42, "subs");
          
          u8g2.sendBuffer();

          Serial.print(F("Suscriptores: "));
          Serial.println(subs);
        } else {
          Serial.println(F("Canal no encontrado o estadisticas ocultas"));
          mostrarMensaje("Canal no encontrado", "Revisa ID / API Key");
        }
      } else {
        Serial.println(F("Error en parseo JSON"));
        mostrarMensaje("Error parseo JSON");
      }
    } else {
      Serial.print(F("Error HTTP: "));
      Serial.println(httpCode);
      mostrarMensaje("Error HTTP:", String(httpCode).c_str());
    }
    http.end();
  } else {
    Serial.println(F("Error al iniciar conexion HTTPS"));
    mostrarMensaje("Error conexion HTTPS");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("Inicializando..."));

  Wire.begin(8, 13); 
  u8g2.begin();

  mostrarMensaje("Pantalla OK!");
  delay(1000);

  conectarWiFi();
  obtenerSuscriptores();
  
  // Inicia la cuenta de los primeros 
  ultimoTiempoConsulta = millis();
}

void loop() {
  unsigned long tiempoActual = millis();

  // Verifica si pasaron 30 segundos (30000 ms) sin bloquear el procesador
  if (tiempoActual - ultimoTiempoConsulta >= INTERVALO_CONSULTA) {
    ultimoTiempoConsulta = tiempoActual;
    Serial.println(F("Han pasado 30s: Actualizando contador..."));
    obtenerSuscriptores();
  }
}