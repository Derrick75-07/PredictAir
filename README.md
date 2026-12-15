# PredictAir

**Predictive indoor air quality monitoring and smart ventilation on an ESP32.**

Most air quality monitors react after a limit has been crossed. PredictAir learns what normal air looks like in a room, predicts PM2.5 five minutes ahead, and opens the window *before* the air turns bad. Every reading goes to a ThingSpeak cloud dashboard.

> Internet of Things project · BEng (Hons) Software & Electronic Engineering · Atlantic Technological University · 2026/2027

---

## Features

- **Learns the room**: measures the normal air for 30 s, so it reacts to change, not to fixed numbers
- **Follows slow changes**: while the air is GOOD the normal values slowly follow the room, so evening cooling never causes an alarm
- **5-minute prediction**: the PM2.5 change over the last minute, continued for 5 more minutes
- **Three levels**: GOOD (green), WARNING (amber) and ALERT (red). The level moves one step at a time, GOOD → WARNING → ALERT and back down through WARNING. Getting worse must last 3 s and getting better 10 s, so the window opens and closes in stages and never flaps
- **Real outputs**: servo window (shut / half / open), green-amber-red lights, buzzer
- **Occupancy-aware alarm**: only beeps when the PIR has seen someone in the room, and repeats at most once a minute
- **Friendly OLED**: a face (happy, unsure, upset) plus PM2.5, temperature and humidity
- **ThingSpeak dashboard**: 8 fields uploaded every 20 s, clock set from the internet
- **Live website on the ESP32**: join the Wi-Fi "PredictAir" and open http://192.168.4.1 to see the readings update every 2 s
- **Sensor health check**: ignores the PM sensor while its fan is not running, and PIR glitches shorter than 0.5 s
- **Guided demo**: a 76-second story of every feature, started with one button press; afterwards it goes back to the real room

## How it decides

Each reading's rise above the room's normal air becomes a "fresh air need" from 0 to 100 %. The biggest one wins: 50 % is WARNING, 100 % is ALERT.

| Reading | WARNING from | ALERT from |
|---|---|---|
| PM2.5 now, or in 5 minutes | +7.5 µg/m³ | +15 µg/m³ |
| Humidity | +10 % | +20 % |
| Temperature | +2 °C | +4 °C |

| Level | Face | Window | Light | Buzzer |
|---|---|---|---|---|
| GOOD | Happy | Shut | Green | Silent |
| WARNING | Unsure | Half open (45°) | Amber | Silent |
| ALERT | Upset | Open (90°) | Red | 3 beeps, only if someone is in the room |

**Prediction:** `in 5 min = now + (now − 1 minute ago) × 5`. If dust keeps rising at the same speed, this is where it will be. It is ignored for changes under 2 µg/m³ or when the dust is already falling, and a forecast on its own can only reach WARNING, so it never sounds the alarm by itself.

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
| SSD1306 0.96" OLED | 128×64 single-colour screen |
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

Live public charts: [thingspeak.mathworks.com/channels/3620069](https://thingspeak.mathworks.com/channels/3620069)

1 PM2.5 · 2 PM10 · 3 Temperature · 4 Humidity · 5 People in room · 6 Fresh air need % · 7 PM2.5 in 5 min · 8 Window angle

## Live website

The ESP32 runs its own small website and makes its own Wi-Fi for it, so it works anywhere, with or without the hotspot:

1. On a phone or laptop, join the Wi-Fi **PredictAir** (password `predictair`, set in `config.h`).
2. Open **http://192.168.4.1** (type `http://`, not `https://`).

The address is also printed on the Serial Monitor. Devices on the hotspot can use the hotspot address printed there.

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
├── website/               Project showcase page
└── docs/                  Wiring and parts list
```

## Testing and calibration

Each module was built and tested on the breadboard one step at a time (`firmware/step1_…` to `step7_…`). The final firmware was then run with the real sensors and calibrated from the data:

| Found on the real board | Fix |
|---|---|
| DHT11 warms up next to the ESP32 | Normal air slowly follows the room while it is GOOD; temperature ALERT at +4 °C |
| Normal humidity swings by about 5 % | WARNING at +10 %, ALERT at +20 % |
| PM fan sometimes stops or stutters | Fan health check; PM ignored until the fan has run properly for 20 s |
| Short PIR glitches, and "people" shown too long | Motion counts only if the PIR stays on for over 0.5 s; the room shows empty 5 s after the last movement |
| A falling dust cloud looked like "rising" | Forecast only while the dust is really going up |
| Window flapped on a limit | Up after 3 s, down after 10 s, one level at a time |

Real tests: dust next to the PM sensor (36 µg/m³, GOOD → WARNING → ALERT and back), breath and warm air on the DHT11, walking in and out of the PIR's view, and the full demo.

## Limitations

- No CO₂ sensor; the prediction uses PM2.5. An NDIR CO₂ sensor (e.g. Sensirion SCD41) is the next step.
- The DHT11 is accurate to about ±2 °C and ±5 %RH.
- The servo and window are a small-scale model, not a building ventilation system.
- Student prototype, not a certified air quality device.

## Author

Derrick · Atlantic Technological University

The idea, parts, wiring, step-by-step module tests, ThingSpeak channel and real-world testing are my own work. For the more advanced parts (the prediction and decision logic, firmware structure, the live website and debugging hardware faults from the data) I used Claude, an AI assistant, as a helper.
