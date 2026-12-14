# Firmware

Each folder is a self-contained Arduino sketch that tests one part of the system. Steps are built and verified in order, then combined into the final firmware.

| Folder | What it does | Libraries |
|---|---|---|
| `step1_oled_test/` | Scans the I2C bus and shows text and an uptime counter on the OLED | Adafruit SSD1306, Adafruit GFX |
| `step2_rtc_test/` | Reads the DS3231 real-time clock and shows the time, date and RTC temperature on the OLED | Adafruit SSD1306, Adafruit GFX, RTClib |

## Board settings

- **Board:** DOIT ESP32 DEVKIT V1
- **Upload speed:** 921600 (drop to 115200 if uploads fail)
- **Serial Monitor:** 115200 baud

## Secrets

Wi-Fi and ThingSpeak credentials will live in a `secrets.h` file next to the sketch. It is listed in `.gitignore` and is never committed.
