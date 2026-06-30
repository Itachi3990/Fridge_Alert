#include <Arduino.h>
#include "wifi.h"

#define BUTTON_PIN D5

enum WireState { OPEN, CLOSED };

unsigned long d1OpenSince = 0;
unsigned long d2OpenSince = 0;
unsigned long d1LastWarn  = 0;
unsigned long d2LastWarn  = 0;
unsigned long snoozedAt   = 0;

#define SNOOZE_DURATION 120000UL  // 2 minutes

bool isSnoozed() {
  return snoozedAt != 0 && millis() - snoozedAt < SNOOZE_DURATION;
}

WireState readWire(uint8_t pin) {
  Serial.print("[readWire] Pin ");
  Serial.print(pin);
  Serial.print(" state: ");
  Serial.println(digitalRead(pin) == LOW ? "CLOSED" : "OPEN");
  return digitalRead(pin) == LOW ? CLOSED : OPEN;
}

void warn() {
  notify("ফ্রিজের দরজা খোলা!!");
}

void checkWire(WireState state, unsigned long &openSince, unsigned long &lastWarn) {
  if (state == OPEN) {
    if (openSince == 0) {
      openSince = millis();
    } else if (millis() - openSince >= 45000) {
      if (!isSnoozed() && (lastWarn == 0 || millis() - lastWarn >= 50000)) {
        warn();
        lastWarn = millis();
      }
    }
  } else {
    openSince = 0;
    lastWarn  = 0;
  }
}

void checkButton() {
  static bool lastState = HIGH;
  bool currentState = digitalRead(BUTTON_PIN);

  // detect HIGH -> LOW transition (button pressed)
  if (lastState == HIGH && currentState == LOW) {
    snoozedAt = millis();
    Serial.println("[snooze] Snoozed for 2 minutes.");
  }

  lastState = currentState;
}

void setup() {
  Serial.begin(9600);
  pinMode(D1, INPUT_PULLUP);
  pinMode(D2, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  wifi_init();
}

void loop() {

  WireState d1 = readWire(D1);
  WireState d2 = readWire(D2);

  checkWire(d1, d1OpenSince, d1LastWarn);
  checkWire(d2, d2OpenSince, d2LastWarn);

  // Poll button every 50ms instead of blocking for 2s
  for (int i = 0; i < 40; i++) {
    checkButton();
    delay(50);
  }
}