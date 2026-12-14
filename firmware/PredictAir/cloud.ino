// ThingSpeak upload. Switched on with USE_THINGSPEAK in config.h.
//
// Channel fields: 1 PM2.5 · 2 PM10 · 3 Temperature · 4 Humidity
//                 5 Occupied · 6 Ventilation % · 7 PM2.5 forecast · 8 Window angle

#if USE_THINGSPEAK

#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include "secrets.h"

unsigned long cloudLastSendMs = 0, wifiRetryMs = 0;
bool clockSynced = false;

void cloudBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime("GMT0IST,M3.5.0/1,M10.5.0", "pool.ntp.org");   // Irish time
  Serial.printf("Wi-Fi: connecting to %s\n", WIFI_SSID);
}

bool cloudEnabled() { return true; }
bool cloudOnline()  { return WiFi.status() == WL_CONNECTED; }

void syncClock() {
  struct tm now;
  if (clockSynced || !rtcReady || !getLocalTime(&now, 10)) return;
  rtc.adjust(DateTime(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday, now.tm_hour, now.tm_min, now.tm_sec));
  clockSynced = true;
  Serial.println("Clock set from the internet");
}

void addField(String &url, int field, float value) {
  if (!isnan(value)) url += "&field" + String(field) + "=" + String(value, 1);
}

void cloudUpdate() {
  static bool announced = false;
  if (!cloudOnline()) {
    if (millis() - wifiRetryMs > 30000) {
      wifiRetryMs = millis();
      announced = false;
      Serial.printf("Wi-Fi: cannot connect to \"%s\". Check secrets.h and use a 2.4 GHz network.\n", WIFI_SSID);
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    return;
  }
  if (!announced) {
    announced = true;
    Serial.printf("Wi-Fi: connected, IP %s\n", WiFi.localIP().toString().c_str());
  }
  syncClock();

  if (demoActive || learning || millis() - cloudLastSendMs < CLOUD_INTERVAL_MS) return;
  cloudLastSendMs = millis();

  String url = String("http://api.thingspeak.com/update?api_key=") + TS_WRITE_KEY;
  addField(url, 1, live.pm25);
  addField(url, 2, live.pm10);
  addField(url, 3, live.temperature);
  addField(url, 4, live.humidity);
  url += "&field5=" + String(live.occupied ? 1 : 0);
  url += "&field6=" + String(ventNeed);
  addField(url, 7, live.pmForecast);
  url += "&field8=" + String(windowAngle);

  HTTPClient http;
  http.setTimeout(4000);
  http.begin(url);
  int status = http.GET();
  String body = status > 0 ? http.getString() : "";
  http.end();

  cloudLastOk = status == 200 && body.toInt() > 0;   // ThingSpeak replies with the entry number
  if (cloudLastOk) cloudUploads++;
  Serial.printf("ThingSpeak: %s (HTTP %d)\n", cloudLastOk ? "saved" : "failed", status);
}

#else

void cloudBegin()  {}
void cloudUpdate() {}
bool cloudEnabled() { return false; }
bool cloudOnline()  { return false; }

#endif
