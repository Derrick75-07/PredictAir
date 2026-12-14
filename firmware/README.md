# Firmware

## `PredictAir/` (final)

Open `PredictAir/PredictAir.ino` in the Arduino IDE. All tabs in the folder are compiled together.

| File | Contents |
|---|---|
| `PredictAir.ino` | Global state, `setup()` and the 1-second main loop |
| `config.h` | Pins, alert limits, timings, `USE_THINGSPEAK` switch |
| `sensors.ino` | SN-GCJA5, DHT11, PIR, DS3231, PM2.5 history, forecast, baseline learning |
| `logic.ino` | Ventilation need, level with hysteresis, alarm |
| `outputs.ino` | LEDs, servo window, buzzer, BOOT button, self-test |
| `screen.ino` | OLED interface |
| `demo.ino` | Guided demo scenes |
| `log.ino` | Serial Monitor output: start-up checklist, table, events (or CSV) |
| `cloud.ino` | ThingSpeak upload and internet time (compiled only when enabled) |
| `secrets_example.h` | Template for `secrets.h` (Wi-Fi and API key) |

Libraries: Adafruit SSD1306, Adafruit GFX, RTClib, DHT sensor library, Adafruit Unified Sensor.
Board: **DOIT ESP32 DEVKIT V1** · Serial Monitor: **115200 baud**.

## Development steps

Each step added and tested one module before everything was combined.

| Folder | Module |
|---|---|
| `step1_oled_test/` | OLED and I2C bus scan |
| `step2_rtc_test/` | DS3231 real-time clock |
| `step3_pm_sensor/` | Panasonic SN-GCJA5 PM sensor |
| `step4_dht11/` | DHT11 temperature and humidity |
| `step5_pir/` | HC-SR501 PIR occupancy |
| `step6_thingspeak/` | ThingSpeak upload with Wi-Fi diagnostics (merged into `cloud.ino`) |
| `step7_outputs/` | Status LEDs, servo window and buzzer |

The final firmware is also tested on a PC simulator: see [`test/`](../test/README.md).
