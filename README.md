# PredictAir

**Predictive indoor air quality monitoring and smart ventilation on an ESP32.**

Most air quality monitors react after a limit has been crossed. PredictAir learns what normal air looks like in a room, predicts PM2.5 five minutes ahead, and opens the window *before* the air turns bad. Every reading goes to a ThingSpeak cloud dashboard.

> Internet of Things project · BEng (Hons) Software & Electronic Engineering · Atlantic Technological University · 2026/2027

---

## Features

- **Learns the room**: measures the normal air for 30 s, so it reacts to change, not to fixed numbers
- **Follows slow changes**: while the air is GOOD the normal values slowly follow the room, so evening cooling never causes an alarm
- **5-minute prediction**: the PM2.5 change over the last minute, continued for 5 more minutes
- **Three levels**: GOOD (green), WARNING (amber) and ALERT (red). The level moves one step at a time, GOOD → WARNING → ALERT and back down through WARNING, and each step must last 3 s, so the window opens and closes in stages and never flaps
- **Real outputs**: servo window (shut / half / open), green-amber-red lights, buzzer
- **Occupancy-aware alarm**: only beeps when the PIR has seen someone in the room
- **Friendly OLED**: a face (happy, unsure, upset) plus PM2.5, temperature and humidity
- **ThingSpeak dashboard**: 8 fields uploaded every 20 s, clock set from the internet
- **Live website on the ESP32**: join the Wi-Fi "PredictAir" and open http://192.168.4.1 to see the readings update every 2 s
- **Sensor health check**: ignores the PM sensor while its fan is not running
- **Guided demo**: a 70-second story of every feature, started with one button press

## How it decides

Each reading's rise above the room's normal air becomes a "fresh air need" from 0 to 100 %. The biggest one wins.

| Reading | WARNING from | ALERT from |
|---|---|---|
| PM2.5 now, or in 5 minutes | +5 µg/m³ | +15 µg/m³ |
| Humidity | +5 % | +15 % |
| Temperature | +1.3 °C | +4 °C |

| Level | Face | Window | Light | Buzzer |
|---|---|---|---|---|
| GOOD | Happy | Shut | Green | Silent |
| WARNING | Unsure | Half open (45°) | Amber | Silent |
| ALERT | Upset | Open (90°) | Red | 3 beeps, only if someone is in the room |

**Prediction:** `in 5 min = now + (now − 1 minute ago) × 5`. If dust keeps rising at the same speed, this is where it will be.

All limits are in [`config.h`](firmware/PredictAir/config.h).

## The screen

```
GOOD                  ▮▮▮ 👤     level, Wi-Fi, someone in the room
 .---.   PM2.5          10
( ^_^ )  Temp        21.0°C
 '---'   Humid          52%
         Window shut / Soon: GOOD   (takes turns)
```

## Hardware

| Part | Role |
|---|---|
| DOIT ESP32 DevKit V1 | Controller, Wi-Fi |
| Panasonic SN-GCJA5 | Laser PM2.5 / PM10 sensor (I2C) |
| Grove DHT11 | Temperature and humidity |
| HC-SR501 | PIR occupancy |
| SSD1306 0.96" OLED | 128×64 screen |
| SG90-style servo | Model window |
| LEDs, buzzer, IRLZ44N | Status lights and alarm |

Wiring: [`docs/wiring.md`](docs/wiring.md) · Parts: [`docs/parts-list.md`](docs/parts-list.md)

## Getting started

1. Install the **Arduino IDE** and the **esp32 by Espressif Systems** board package.
2. Install the libraries: **Adafruit SSD1306**, **Adafruit GFX**, **DHT sensor library**, **Adafruit Unified Sensor**, **ThingSpeak** (by MathWorks).
3. In `firmware/PredictAir`, copy `secrets_example.h` to `secrets.h` and fill in your 2.4 GHz Wi-Fi and ThingSpeak Write API Key. `secrets.h` is never committed.
4. Open `PredictAir.ino`, select **DOIT ESP32 DEVKIT V1** and upload. Serial Monitor: **115200 baud**.

No Wi-Fi? Set `USE_THINGSPEAK` to `0` in `config.h` and everything else still works (without ThingSpeak and the website).

| Action | Result |
|---|---|
| Power on | Self-test (lights, window, buzzer), then 30 s of learning |
| Short press BOOT | Start or stop the demo |
| Hold BOOT 3 s | Learn the room again |

## ThingSpeak fields

1 PM2.5 · 2 PM10 · 3 Temperature · 4 Humidity · 5 People in room · 6 Fresh air need % · 7 PM2.5 in 5 min · 8 Window angle

## Live website

The ESP32 runs its own small website and makes its own Wi-Fi for it, so it works anywhere, with or without the hotspot:

1. On a phone or laptop, join the Wi-Fi **PredictAir** (password `predictair`, set in `config.h`).
2. Open **http://192.168.4.1** (type `http://`, not `https://`).

The address is also printed on the Serial Monitor and shown on the OLED every few seconds. Devices on the hotspot can use the hotspot address printed on the Serial Monitor.

The page shows the level (green, amber or red), the reason, the fresh air need, PM2.5 now and in 5 minutes, temperature, humidity, people and the window. It asks the ESP32 for new readings (`/data`, JSON) every 2 seconds.

## Serial Monitor

```
  I2C devices  .... 0x33 0x3C
  OLED         .... OK
  Self-test    .... lights, window and buzzer done
  Wi-Fi        .... connecting to ESP32 (needs 2.4 GHz)
  Normal air   .... PM2.5 4.1 | 21.0 C | 52 % humidity

  TIME      LEVEL    VENT  PM2.5   SOON   TEMP  HUMID  ROOM    WINDOW  REASON
  19:42:05  GOOD      11%    4.2    4.2   21.0    55%  empty   shut    Air is fresh
  19:42:08  >> GOOD -> WARNING  (Humid air)
```

## Repository

```
PredictAir/
├── firmware/
│   ├── PredictAir/        Final firmware (open PredictAir.ino)
│   │   ├── config.h       Options, pins, limits, timings
│   │   ├── sensors.ino    PM2.5, DHT11, PIR, prediction, learning
│   │   ├── logic.ino      Fresh air need, level, alarm
│   │   ├── outputs.ino    Lights, window, buzzer, button, self-test
│   │   ├── screen.ino     OLED face screen
│   │   ├── demo.ino       Guided demo
│   │   ├── cloud.ino      Wi-Fi and ThingSpeak
│   │   ├── web.ino        Live website (web server)
│   │   ├── webpage.h      The website page (HTML)
│   │   └── log.ino        Serial Monitor
│   └── step1_ … step7_    Development steps, one module each
├── test/                  PC simulator and test scenarios
├── website/               Project showcase page
└── docs/                  Wiring and parts list
```

## Testing

Each module was tested on the breadboard one step at a time. The final firmware also runs on a PC simulator with mocked hardware in 22 scenarios, from start-up and the demo to unplugged sensors, a failing PM fan and lost Wi-Fi. See [`test/`](test/README.md).

## Limitations

- No CO₂ sensor; the prediction uses PM2.5. An NDIR CO₂ sensor (e.g. Sensirion SCD41) is the next step.
- The DHT11 is accurate to about ±2 °C and ±5 %RH.
- The servo and window are a small-scale model, not a building ventilation system.
- Student prototype, not a certified air quality device.

## Author

Derrick · Atlantic Technological University
