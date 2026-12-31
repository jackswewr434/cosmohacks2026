#include <WiFi.h>
#include "DHTesp.h"
#include "servercomm.h"
#include "gassensor.h"
#include <HTTPClient.h>
#include <WebSocketsServer.h>
//bme sda 18 sdl 19
WebSocketsServer ws(81);
const float SAMPLE_RATE_HZ = 4000.0f;
const unsigned long SAMPLE_INTERVAL_US = 250; // 1,000,000 / 4000
////hmmmm...,.
DHTesp dht;
#define MIC_PIN 34   // with smallest gain possible
const unsigned long PRINT_MS = 250;  
unsigned long lastPrint = 0;
const unsigned long POST_MS = 2500;
unsigned long lastPost = 0;
float lastTempF = NAN;
float lastHumid = NAN;
const float VREF_94DB = 0.158f;
const float NOISE_VRMS = 0.020f;
const float CAL_OFFSET_DB = -20.0f;
const unsigned long WINDOW_MS = 50;   
float smoothDb = 40.0f;




/*todo asap
fix bme
add bme ecO2 reading to web server
thats it 

*/
void setup() {
  Serial.begin(9600);
  analogReadResolution(12);
  analogSetPinAttenuation(34, ADC_11db);
  pinMode(25, OUTPUT); // yellow
  pinMode(23, OUTPUT); // red
  pinMode(21, OUTPUT); // green         
  bmeInit();                                                     
  WiFi.mode(WIFI_STA);
  WiFi.begin("B-Hyve", "Sprinklers");
  unsigned long atmptTime = millis();
  const unsigned long tmout = 20000;

  while (WiFi.status() != WL_CONNECTED && millis() - atmptTime < tmout){
    digitalWrite(25, HIGH);
    delay(500);
    //Serial.print("*");
  }
  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(25, LOW);
    //Serial.println("\nConnected!");
   // Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    //Serial.println("\nFailed to connect.");
    digitalWrite(21, HIGH);
  }
  dht.setup(4, DHTesp::DHT11);

  ws.onEvent([](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
      Serial.printf("WS client #%u connected\n", num);
    } else if (type == WStype_DISCONNECTED) {
      Serial.printf("WS client #%u disconnected\n", num);
    }
  });
  ws.begin();

  Serial.println("===== START =====");
  digitalWrite(21, HIGH);
}

void loop() {
  ws.loop();

  static unsigned long lastBme = 0;
  if (millis() - lastBme >= 5000) {
    lastBme = millis();
    bmeReading();
}
  unsigned long start = millis();
  unsigned long nextSampleUs = micros();
  static float dcMv = 1650.0f;
  double sumMv = 0.0;
  double sumSqMv = 0.0;
  float minMv = 10000.0f;
  float maxMv = -10000.0f;
  unsigned long count = 0;

  while (millis() - start < WINDOW_MS) {
    if ((long)(micros() - nextSampleUs) < 0) continue;
    nextSampleUs += SAMPLE_INTERVAL_US;

    float rawMv = (float)analogReadMilliVolts(MIC_PIN);
    dcMv = 0.999f * dcMv + 0.001f * rawMv;
    float mv = rawMv - dcMv;

    sumMv += mv;
    sumSqMv += (double)mv * mv;
    if (mv < minMv) minMv = mv;
    if (mv > maxMv) maxMv = mv;
    count++;
  }

  if (count == 0 ) return;

  double meanMv = sumMv / count;
  double varianceMv2 = (sumSqMv / count) - (meanMv * meanMv);
  if (varianceMv2 < 0.0) varianceMv2 = 0.0;

  float totalVrms = sqrt(varianceMv2) / 1000.0f;

  float signalSq = (totalVrms * totalVrms) - (NOISE_VRMS * NOISE_VRMS);
  if (signalSq < 1e-7f) signalSq = 1e-7f;  // Floor around ~34 dB before offset
  float cleanVrms = sqrtf(signalSq);

  float rawDb = 94.0f + 20.0f * log10f(cleanVrms / VREF_94DB) + CAL_OFFSET_DB;
  smoothDb = 0.7f * smoothDb + 0.3f * rawDb;

  float peakMv = (maxMv - minMv) * 0.5f;
  sendLoudnessFrame(ws, cleanVrms, peakMv);
  ws.loop();

  if (millis() - lastPrint >= PRINT_MS) {
    lastPrint = millis();
    Serial.print("rawV: ");
    Serial.print(totalVrms, 4);
    Serial.print(" | cleanV: ");
    Serial.print(cleanVrms, 4);
    Serial.print(" | dB: ");
    Serial.println(smoothDb, 1);
  }

  if (millis() - lastPost >= POST_MS) {
    lastPost = millis();
    TempAndHumidity d = dht.getTempAndHumidity();
    if (dht.getStatus() == 0) {
      lastTempF = dht.toFahrenheit(d.temperature);
      lastHumid = d.humidity;
      Serial.printf("Temp: %.1f F  Humidity: %.1f %%\n", lastTempF, lastHumid);
    }
    else{
      Serial.print(dht.getStatusString());
    }

    HTTPClient http;
    http.begin("https://endr1337.xyz/api/data");
    http.addHeader("Content-Type", "application/json");
    sendData(lastTempF, lastHumid, smoothDb, http);
    http.end();
  }
}
//bme pins miso12 mosi13 sck:clk, cs:15, 3v3 obv