# Firmware

## `PredictAir/` (final)

Open `PredictAir/PredictAir.ino` in the Arduino IDE. All tabs in the folder are compiled together.

| File | Contents |
|---|---|
| `PredictAir.ino` | Shared values, `setup()` and the once-a-second loop |
| `config.h` | Options (`USE_THINGSPEAK`, `BUZZER_PASSIVE`), pins, limits, timings |
| `sensors.ino` | SN-GCJA5 PM sensor, DHT11, PIR, 5-minute prediction, learning the room |
| `logic.ino` | Fresh air need, level, alarm |
| `outputs.ino` | Lights, servo window, buzzer, BOOT button, self-test |
| `screen.ino` | OLED face screen |
| `demo.ino` | Guided demo scenes |
| `cloud.ino` | Wi-Fi, internet time and ThingSpeak upload |
| `web.ino` | Live website: serves the page and the readings (`/data`) |
| `webpage.h` | The website page (HTML and a little JavaScript) |
| `log.ino` | Serial Monitor: start-up checklist, table, events |
| `secrets_example.h` | Template for `secrets.h` (Wi-Fi and API key) |

Libraries: Adafruit SSD1306, Adafruit GFX, DHT sensor library, Adafruit Unified Sensor, ThingSpeak.
Board: **DOIT ESP32 DEVKIT V1** · Serial Monitor: **115200 baud**.

## Development steps

Each step added and tested one module before everything was combined.

| Folder | Module |
|---|---|
| `step1_oled_test/` | OLED and I2C bus scan |
| `step2_rtc_test/` | DS3231 real-time clock (not used in the final build) |
| `step3_pm_sensor/` | Panasonic SN-GCJA5 PM sensor |
| `step4_dht11/` | DHT11 temperature and humidity |
| `step5_pir/` | HC-SR501 PIR occupancy |
| `step6_thingspeak/` | ThingSpeak upload with Wi-Fi diagnostics (merged into `cloud.ino`) |
| `step7_outputs/` | Status LEDs, servo window and buzzer |

The final firmware is also tested on a PC simulator: see [`test/`](../test/README.md).
