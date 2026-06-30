#include "wifi.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

#define WIFI_SSID        "Void"
#define WIFI_PASSWORD    "3141592654"
#define NTFY_URL         "http://ntfy.sh/topicName"

#define RECONNECT_TIMEOUT_MS  15000  // max time to wait for reconnect
#define RECONNECT_BLINK_MS    100    // fast blink while reconnecting

static bool wifi_reconnect() {
  if (WiFi.status() == WL_CONNECTED) return true;

  Serial.print("[wifi] Reconnecting");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start >= RECONNECT_TIMEOUT_MS) {
      digitalWrite(LED_BUILTIN, HIGH); // LED off
      Serial.println();
      Serial.println("[wifi] Reconnect timed out.");
      return false;
    }
    digitalWrite(LED_BUILTIN, LOW);
    delay(RECONNECT_BLINK_MS);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(RECONNECT_BLINK_MS);
    Serial.print(".");
  }

  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println();
  Serial.print("[wifi] Reconnected. IP: ");
  Serial.println(WiFi.localIP());
  return true;
}

void wifi_init() {
  pinMode(LED_BUILTIN, OUTPUT);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);  // ESP SDK level auto-reconnect
  WiFi.persistent(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_BUILTIN, LOW);
    delay(250);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(250);
    Serial.print(".");
  }

  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println();
  Serial.print("Connected. IP: ");
  Serial.println(WiFi.localIP());
}

void notify(const char* message) {
  if (!wifi_reconnect()) {
    Serial.println("[notify] No WiFi, notification skipped.");
    return;
  }

  WiFiClient client;
  HTTPClient http;

  http.begin(client, NTFY_URL);
  http.addHeader("Priority", "max");
  http.addHeader("Content-Type", "text/plain");

  int code = http.POST(message);
  Serial.print("[notify] HTTP response: ");
  Serial.println(code);

  http.end();
}

//