# Firmware

Each folder is a self-contained Arduino sketch that tests one part of the system. Steps are built and verified in order, then combined into the final firmware.

| Folder | What it does | Libraries |
|---|---|---|
| `step1_oled_test/` | Scans the I2C bus and shows text and an uptime counter on the OLED | Adafruit SSD1306, Adafruit GFX |
| `step2_rtc_test/` | Reads the DS3231 real-time clock and shows the time, date and RTC temperature on the OLED | Adafruit SSD1306, Adafruit GFX, RTClib |
| `step3_pm_sensor/` | Reads PM1.0 / PM2.5 / PM10 from the Panasonic SN-GCJA5, validates each reading, and shows it with the time on the OLED. Reports the last reset reason and recovers the I2C bus after errors | Adafruit SSD1306, Adafruit GFX, RTClib |
| `step4_dht11/` | Adds DHT11 temperature and humidity (validated, read every 2 s) to the PM, clock and OLED display | Adafruit SSD1306, Adafruit GFX, RTClib, DHT sensor library, Adafruit Unified Sensor |
| `step5_pir/` | Adds HC-SR501 PIR occupancy: motion events, a 60 s occupied hold, warm-up countdown and stuck-sensor warning. The board's blue LED mirrors the PIR output | Same as Step 4 (no new library) |

## Board settings

- **Board:** DOIT ESP32 DEVKIT V1
- **Upload speed:** 921600 (drop to 115200 if uploads fail)
- **Serial Monitor:** 115200 baud

## Secrets

Wi-Fi and ThingSpeak credentials will live in a `secrets.h` file next to the sketch. It is listed in `.gitignore` and is never committed.
