// ThingSpeak: uploads the readings every 20 s and sets the clock from the internet

#if USE_THINGSPEAK
#include <WiFi.h>
#include <ThingSpeak.h>
#include "secrets.h"               // WIFI_SSID, WIFI_PASSWORD, TS_WRITE_KEY (never on GitHub)

WiFiClient client;
bool wasOnline = false;
unsigned long lastWifiTry = 0, lastUpload = 0;
int uploads = 0;

void cloudBegin() {
  WiFi.mode(WIFI_AP_STA);                         // joins the hotspot AND makes its own Wi-Fi
  WiFi.setTxPower(WIFI_POWER_11dBm);              // lower radio power: less noise for the PIR and PM fan
  WiFi.softAP(WEB_WIFI_NAME, WEB_WIFI_PASSWORD);  // own Wi-Fi, for the live website
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);           // hotspot, for ThingSpeak
  ThingSpeak.begin(client);
  logStep("Wi-Fi", "connecting to " WIFI_SSID " (needs 2.4 GHz)");
  webBegin();                                     // the website works even without the hotspot
}

bool cloudOnline() {
  return WiFi.status() == WL_CONNECTED;
}

void setField(int field, float value) {
  if (!isnan(value)) ThingSpeak.setField(field, value);   // missing readings are left empty
}

void cloudUpdate() {
  if (!cloudOnline()) {
    if (wasOnline) logEvent("Wi-Fi lost, trying again");
    wasOnline = false;
    if (seconds - lastWifiTry >= 30) {          // try again every 30 s
      if (lastWifiTry == 0) logEvent("Wi-Fi not connected yet: is the hotspot on and set to 2.4 GHz?");
      lastWifiTry = seconds;
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    return;
  }
  if (!wasOnline) {
    wasOnline = true;
    logEvent("Wi-Fi connected");
    configTzTime("GMT0IST,M3.5.0/1,M10.5.0", "pool.ntp.org");   // Irish time from the internet
    logStep("Website", ("also at http://" + WiFi.localIP().toString() + " on the hotspot").c_str());
  }

  if (learning || demoActive || seconds - lastUpload < UPLOAD_S) return;
  lastUpload = seconds;
  setField(1, live.pm25);
  setField(2, live.pm10);
  setField(3, live.temperature);
  setField(4, live.humidity);
  ThingSpeak.setField(5, live.occupied ? 1 : 0);
  ThingSpeak.setField(6, ventNeed);
  setField(7, live.pmSoon);
  ThingSpeak.setField(8, WINDOW_ANGLE[level]);

  int code = ThingSpeak.writeFields(TS_CHANNEL, TS_WRITE_KEY);
  if (code == 200) {
    uploads++;
    if (uploads == 1) logEvent("ThingSpeak: first upload OK, then every 20 s");
  } else {
    char text[48];
    snprintf(text, sizeof(text), "ThingSpeak: upload failed (code %d)", code);
    logEvent(text);
  }
}

#else
void cloudBegin() {}
bool cloudOnline() { return false; }
void cloudUpdate() {}
#endif
