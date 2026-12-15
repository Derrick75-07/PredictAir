# Parts list

## Modules

| Qty | Part | Notes |
|---|---|---|
| 1 | DOIT ESP32 DevKit V1 | ESP32-WROOM-32, Wi-Fi |
| 1 | Panasonic SN-GCJA5 | Laser PM sensor, PM1.0 / PM2.5 / PM10, I2C, 5 V supply |
| 1 | Seeed Grove Temperature & Humidity Sensor v1.2 | DHT11 |
| 1 | HC-SR501 | PIR motion sensor |
| 1 | 0.96" SSD1306 OLED | 128×64, I2C |
| 1 | Hobby servo | Window flap demonstrator |
| 1 | IRLZ44N | Logic-level MOSFET for the buzzer |
| 1 | Buzzer | Alarm |
| 3 | LEDs (green, amber, red) | Status |

## Passive components

| Qty | Value | Use |
|---|---|---|
| 3 | 330 Ω | LED current limiting |
| 1 | 100 Ω | MOSFET gate |
| 1 | 10 kΩ | MOSFET gate pull-down |
| 1 | 470 µF, 16 V | Optional: 5 V rail decoupling (servo) |
| 1 | 100 nF | Optional: 5 V rail decoupling |

## Tools and services

- Arduino IDE with the esp32 board package (Espressif)
- Libraries: Adafruit SSD1306, Adafruit GFX, DHT sensor library, Adafruit Unified Sensor, ThingSpeak
- ThingSpeak (MathWorks) free account for cloud storage and charts
- Breadboards and jumper wires

The DS3231 real-time clock used in step 2 was removed from the final build: the ESP32 now sets its clock from the internet, and ThingSpeak timestamps every reading.
