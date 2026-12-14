// secrets_example.h
// 1. In Arduino IDE, add a new tab to the step6 sketch called  secrets.h
// 2. Paste this in and fill in your own values.
// 3. Never commit secrets.h - it is listed in .gitignore.

#pragma once

#define WIFI_SSID      "your-wifi-name"
#define WIFI_PASSWORD  "your-wifi-password"
#define TS_WRITE_KEY   "YOUR16CHARWRITEKEY"   // ThingSpeak > your channel > API Keys > Write API Key
