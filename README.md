# PredictAir

**Predictive indoor air quality monitoring and smart ventilation on an ESP32.**

Most air quality monitors react after a limit has been crossed. PredictAir learns what normal air looks like in a room, forecasts PM2.5 five minutes ahead, and opens the window *before* the air turns bad.

> Internet of Things project · BEng (Hons) Software & Electronic Engineering · Atlantic Technological University · 2026/2027

---

## Features

- **Learns the room**: measures a baseline for 30 s, so it reacts to change instead of fixed weather numbers
- **Follows slow drift**: while the air is GOOD the baseline slowly tracks the room, so evening cooling or sensor warm-up never cause an alarm
- **Sensor health check**: reads the PM sensor's own fan and laser status and ignores its data while the fan is not running
- **5-minute forecast**: a straight-line trend through the last minute of PM2.5
- **Three levels**: GOOD, WARNING and ALERT, with hysteresis so nothing flickers
- **Real outputs**: servo window (shut / half / open), green-amber-red LEDs, buzzer
- **Occupancy-aware alarm**: only beeps when the PIR has seen someone in the room
- **Graphical OLED**: level, live PM2.5 graph, dashed forecast, ventilation bar, room and window icons
- **Guided demo**: a 70-second scripted story of every feature, started with one button press
- **ThingSpeak ready**: one setting turns on Wi-Fi upload, internet time and an 8-field cloud dashboard

## How it decides

Each reading's rise above the learned baseline is turned into a ventilation need from 0 to 100 %. The worst one wins.

| Reading | WARNING from | ALERT from |
|---|---|---|
| PM2.5, now or in 5 minutes | +5 µg/m³ | +15 µg/m³ |
| Humidity | +5 % | +15 % |
| Temperature | +1.3 °C | +4 °C |

| Level | Window | LED | Buzzer |
|---|---|---|---|
| GOOD | Shut | Green | Silent |
| WARNING | Half open (45°) | Amber | Silent |
| ALERT | Fully open (90°) | Red | 3 beeps, only if the room is occupied |

All limits are in [`config.h`](firmware/PredictAir/config.h).

## Hardware

| Part | Role |
|---|---|
| DOIT ESP32 DevKit V1 | Controller, Wi-Fi |
| Panasonic SN-GCJA5 | Laser PM1.0 / PM2.5 / PM10 sensor (I2C) |
| Grove DHT11 | Temperature and humidity |
| HC-SR501 | PIR occupancy |
| DS3231 | Real-time clock |
| SSD1306 0.96" OLED | 128×64 status screen |
| SG90-style servo | Model window |
| LEDs, buzzer, IRLZ44N | Status lights and alarm |

Full wiring: [`docs/wiring.md`](docs/wiring.md) · Parts: [`docs/parts-list.md`](docs/parts-list.md)

## Getting started

1. Install the **Arduino IDE** and the **esp32 by Espressif Systems** board package.
2. Install the libraries: **Adafruit SSD1306**, **Adafruit GFX**, **RTClib**, **DHT sensor library**, **Adafruit Unified Sensor**.
3. Open `firmware/PredictAir/PredictAir.ino` and select **DOIT ESP32 DEVKIT V1**.
4. Upload, then open the Serial Monitor at **115200 baud**.

If the upload stops at `Connecting...`, hold the **BOOT** button until it starts.

### Using it

| Action | Result |
|---|---|
| Power on | Self-test (LEDs, window, buzzer), then 30 s of learning |
| Short press BOOT | Start or stop the guided demo |
| Hold BOOT 3 s | Re-learn the room baseline |

### ThingSpeak (optional)

1. Copy `secrets_example.h` to `secrets.h` and fill in Wi-Fi (2.4 GHz) and your channel's Write API Key.
2. Set `USE_THINGSPEAK` to `1` in `config.h`.

Fields: 1 PM2.5 · 2 PM10 · 3 Temperature · 4 Humidity · 5 Occupied · 6 Ventilation % · 7 PM2.5 forecast · 8 Window angle.
`secrets.h` is ignored by Git.

## Repository structure

```
PredictAir/
├── firmware/
│   ├── PredictAir/        Final firmware (open PredictAir.ino)
│   │   ├── config.h       Pins, limits, timings, options
│   │   ├── sensors.ino    PM, DHT11, PIR, clock, forecast, baseline
│   │   ├── logic.ino      Ventilation need and level
│   │   ├── outputs.ino    LEDs, servo, buzzer, button, self-test
│   │   ├── screen.ino     OLED interface
│   │   ├── demo.ino       Guided demo
│   │   ├── log.ino        Serial Monitor output
│   │   └── cloud.ino      ThingSpeak upload
│   └── step1_ … step7_    Development steps, one module each
├── test/                  PC simulator and test scenarios
├── website/               Project showcase page
└── docs/                  Wiring and parts list
```

## Serial Monitor

At 115200 baud the firmware prints a start-up checklist, then one aligned row every 5 seconds and a clear line for every level change and alarm:

```
  Clock ........... 23:26:03
  Self-test ....... LEDs, window and buzzer done
  Learning ........ measuring normal air in this room for 30 s...
  PM sensor ....... OK (fan, laser and detector working)
  Normal air ...... PM2.5 4.1 ug/m3 | 24.0 C | 58 % humidity

  TIME      LEVEL    VENT  PM2.5  IN 5 MIN  PM10   TEMP  HUMID  ROOM    WINDOW  REASON
  --------  -------  ----  -----  --------  ----  -----  -----  ------  ------  ---------------
  23:27:01  GOOD      11%    4.2       4.2     6  23.8C    60%  empty   SHUT    Air is normal
  23:27:05  >> GOOD -> WARNING  (Humidity +6%)
  23:27:06  WARNING   41%    4.3       4.3     6  23.8C    64%  people  HALF    Humidity +6%
```

Set `LOG_CSV` to `1` in `config.h` to print CSV for a spreadsheet instead.

## Testing

Each sensor was tested on the breadboard one step at a time (`firmware/step1_` to `step5_`). The final firmware is also run on a PC simulator with mocked hardware in 20 scenarios, from a normal start-up and the full demo to unplugged sensors and `millis()` overflow. See [`test/`](test/README.md) for the scenarios and the bugs it found.

## Limitations

- No CO₂ sensor in this prototype; the forecast uses PM2.5. An NDIR CO₂ sensor (e.g. Sensirion SCD41) is the planned next step.
- The DHT11 is accurate to about ±2 °C and ±5 %RH.
- The servo and window are a small-scale demonstrator, not a building ventilation system.
- Student prototype, not a certified air quality device.

## Author

Derrick · Atlantic Technological University
