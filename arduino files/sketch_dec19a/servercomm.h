//ESP32 COMMUNICATION WITH MY WEBSERVER 

/*#define yellow_led 25
#define red_led 23
#define green_led 21*/
#pragma once
#include <string>
#include <HTTPClient.h>
#include <WebSocketsServer.h>
#include <driver/i2s.h>
#include <math.h>
inline void ledError() {
  digitalWrite(21, LOW);
  for (int i = 0; i < 4; i++) {
    digitalWrite(23, HIGH);
    delay(250);
    digitalWrite(23, LOW);
    delay(250);
  }
  digitalWrite(21, HIGH);
}

inline void sendLoudnessFrame(
    WebSocketsServer& ws,
    float cleanVrms,
    float peakMv,
    float maxVrms = 0.25f,
    float maxPeakMv = 500.0f) {
  if (ws.connectedClients() == 0) {
    return;
  }

  uint8_t frame[2];
  frame[0] = (uint8_t)fminf(255.0f, fmaxf(0.0f, (cleanVrms / maxVrms) * 255.0f));
  frame[1] = (uint8_t)fminf(255.0f, fmaxf(0.0f, (peakMv / maxPeakMv) * 255.0f));

  ws.broadcastBIN(frame, sizeof(frame));
}

void sendData(float temp, float humidity, float db, float co2, HTTPClient &http){
  String payload = "{\"temp\":\"" + String(temp, 2) + "\",\"humidity\":\"" + String(humidity, 2) + "\",\"decibals\":\"" + String(db, 2) + "\",\"gas\":\"" + String(co2, 2) + "\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  int code = http.POST(payload);
  if (code >= 200 && code < 300) {
    Serial.printf("HTTP %d: %s\n", code, http.getString().c_str());
    Serial.println(WiFi.localIP().toString());
  } else {
    if (code > 0) {
      Serial.printf("Server returned %d\n", code);
    } else {
      Serial.printf("POST failed: %s\n", http.errorToString(code).c_str());
    }
    ledError();
  }
}