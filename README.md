# PredictAir

**Predictive indoor air quality monitoring and smart ventilation, built on an ESP32.**

Most air quality monitors wait for a threshold to be crossed and then react. PredictAir looks at recent trends and forecasts the next five minutes, so it can recommend (and demonstrate) ventilation *before* the air gets bad.

> Internet of Things project · BEng (Hons) Software & Electronic Engineering · Atlantic Technological University · 2026/2027

---

## How it works

```
Sensors ──► ESP32 ──► Wi-Fi ──► ThingSpeak (cloud + charts)
   │          │
   │          └──► 5-minute forecast ──► ventilation % ──► servo "window", LEDs, buzzer
   └── PM2.5 / PM10, temperature, humidity, occupancy
```

1. The ESP32 reads every sensor every 30 seconds.
2. It filters the readings and calculates a **ventilation %** from the worst reading.
3. It projects the recent trend **5 minutes ahead** and acts on the forecast, not just the current value.
4. The results are shown on the OLED and sent to **ThingSpeak** over Wi-Fi.

## Hardware

| Part | Role |
|---|---|
| DOIT ESP32 DevKit V1 (ESP32-WROOM-32) | Controller, Wi-Fi |
| Panasonic SN-GCJA5 laser PM sensor | PM1.0 / PM2.5 / PM10 (I2C) |
| Sharp GP2Y1010AU0F optical dust sensor | Second dust sensor for comparison (analog) |
| Grove DHT11 | Temperature and humidity |
| HC-SR501 PIR | Occupancy |
| DS3231 RTC | Timestamps during Wi-Fi outages |
| 0.96" SSD1306 OLED (I2C) | Local display |
| Servo | Ventilation "window" demonstrator |
| IRLZ44N MOSFET, LEDs, buzzer | Alarm and status outputs |

Full pin map: [`docs/wiring.md`](docs/wiring.md) · Parts list: [`docs/parts-list.md`](docs/parts-list.md)

## Repository structure

```
PredictAir/
├── firmware/            Arduino sketches, one folder per build step
│   ├── step1_oled_test/
│   ├── step2_rtc_test/
│   ├── step3_pm_sensor/
│   ├── step4_dht11/
│   └── step5_pir/
├── docs/                Wiring, parts list, photos
├── .gitignore
└── README.md
```

## Build progress

The prototype is built and tested one module at a time. Each step has its own sketch in `firmware/`.

| Step | Module | Status |
|---|---|---|
| 1 | OLED display + I2C bus scan | ✅ Working |
| 2 | DS3231 real-time clock | ✅ Working |
| 3 | Panasonic SN-GCJA5 PM sensor | ✅ Working |
| 4 | DHT11 temperature / humidity | ✅ Working |
| 5 | PIR occupancy | ✅ Working |
| 6 | ThingSpeak upload over Wi-Fi | ⏳ In progress |
| 7 | Servo window, LEDs, buzzer | ⬜ |
| 8 | Ventilation % and 5-minute forecast | ⬜ |

## Getting started

1. Install the **Arduino IDE** and the **esp32 by Espressif Systems** board package.
2. Select **Tools → Board → esp32 → DOIT ESP32 DEVKIT V1**.
3. Install the libraries listed at the top of each sketch (Library Manager).
4. Open a sketch from `firmware/`, upload it, and open the Serial Monitor at **115200 baud**.

If the upload stops at `Connecting...`, hold the **BOOT** button until the percentage starts.

## Safety

- Low-voltage prototype only: no mains electricity.
- 3.3 V parts go on the 3V3 pin, 5 V parts on VIN. No 5 V signal goes into an ESP32 GPIO.
- PredictAir is a student prototype, not a medical or certified air quality device.

## Author

Derrick, Atlantic Technological University
