// Live website: the ESP32 serves a small page that shows the readings, updated every 2 s.
// Join the ESP32's own Wi-Fi "PredictAir" (password in config.h) and open http://192.168.4.1

#if USE_THINGSPEAK
#include <WebServer.h>
#include "webpage.h"               // the page itself (HTML)

WebServer server(80);
bool webStarted = false;

// Adds "name":value to the JSON text, or "name":null when there is no reading
void addNumber(String &json, const char *name, float value) {
  json += ",\"";
  json += name;
  json += "\":";
  if (isnan(value)) json += "null";
  else json += String(value, 1);
}

void sendPage() {
  server.send_P(200, "text/html", PAGE);
}

void sendData() {
  String json = "{\"level\":\"";
  json += LEVEL_NAME[level];
  json += "\",\"reason\":\"";
  json += reason;
  json += "\",\"need\":";
  json += ventNeed;
  addNumber(json, "pm25", input.pm25);
  addNumber(json, "soon", input.pmSoon);
  addNumber(json, "temp", input.temperature);
  addNumber(json, "humid", input.humidity);
  json += ",\"people\":";
  json += input.occupied ? "true" : "false";
  json += ",\"window\":\"";
  json += WINDOW_NAME[level];
  json += "\",\"learning\":";
  json += learning ? "true" : "false";
  json += ",\"demo\":";
  json += demoActive ? "true" : "false";
  json += "}";
  server.send(200, "application/json", json);
}

// Called at start-up, right after the ESP32's own Wi-Fi is made
void webBegin() {
  server.on("/", sendPage);
  server.on("/data", sendData);
  server.begin();
  webStarted = true;
  logStep("Website", "join Wi-Fi " WEB_WIFI_NAME " (password " WEB_WIFI_PASSWORD "), open http://192.168.4.1");
}

void webUpdate() {
  if (webStarted) server.handleClient();
}

String webAddress() {
  return WiFi.softAPIP().toString();
}

#else
void webBegin() {}
void webUpdate() {}
String webAddress() { return ""; }
#endif
