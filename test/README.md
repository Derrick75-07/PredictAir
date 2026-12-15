# Firmware simulator

The final firmware is compiled for a PC with simulated hardware: sensors, I2C bus, OLED, LEDs, servo, buzzer, button and the ESP32 PWM timers. Each scenario runs the real `firmware/PredictAir` code second by second and records the level, ventilation need, window, LEDs, beeps and every OLED frame.

```
cd test
./run.sh            # all scenarios
./run.sh demo       # one scenario
python3 render.py demo 52,68,75,100   # OLED frames at those seconds -> out/demo.sheet.png
```

Needs `g++` and Python 3 (Pillow for `render.py`).

## Scenarios

| Scenario | What happens | Checked |
|---|---|---|
| `boot` | Normal start-up in clean air | Self-test, 30 s learning, GOOD, window shut |
| `no_oled` | OLED missing | Start-up checklist says what to check |
| `demo` | Short BOOT press after learning | All 7 scenes, levels, window, beeps, ends in GOOD |
| `demo_learning` | Demo started during learning | Learning starts again after the demo |
| `demo_stop` | Demo stopped half way | Back to live readings |
| `rising_pm` | PM2.5 climbs slowly, then falls | Prediction warns early, alarm stops repeating once air improves |
| `kettle` | Humidity jumps with people in the room | ALERT, repeating alarm, all-clear beep |
| `empty_alert` | Bad air in an empty room, then someone walks in | Silent while empty, alarm when they arrive |
| `pm_unplug` | PM sensor unplugged for 40 s | Shows `--`, recovers |
| `pm_garbage` | PM sensor returns invalid data | Values rejected |
| `pm_fault`, `pm_fan_recovers`, `pm_fan_flaky` | PM sensor fan stops and restarts | PM ignored while the fan is faulty, no false alarm when it restarts |
| `pm_fan_flicker` | Fan status flips between OK and fault every 10 s (seen on the real board) | One bad check is ignored, PM keeps reading |
| `slow_drift` | Temperature and humidity creep up over 25 minutes | Stays GOOD: the baseline follows slow changes |
| `no_pm`, `no_dht` | A sensor is missing | Keeps running with the rest |
| `no_wifi`, `upload_fail` | No Wi-Fi, or ThingSpeak rejects the upload | Keeps working offline, says why on the Serial Monitor |
| `long_press` | BOOT held 3 s during ALERT | Re-learns with the window shut |
| `bounce` | Noisy button contacts | One clean press |
| `wrap` | `millis()` overflows (after 49.7 days) | Timers keep working |

The simulator includes ThingSpeak, Wi-Fi and web server stand-ins, so uploads are counted and the website's `/data` reply is printed at the end of each run.

## Bugs found and fixed

| Bug | Fix |
|---|---|
| Servo and buzzer shared one PWM timer, so the buzzer ran at 50 Hz | Separate PWM channels on separate timers |
| Starting the demo during learning skipped the room baseline | Learning restarts after the demo |
| Re-learning kept the window open with the green LED on | Window shuts when learning starts |
| Unplugged PM sensor kept showing its last value; I2C reset every 5 s | Shows `--` and "PM sensor: no data"; reset every 30 s |
| Forecast jumped 9 µg/m³ when a trend crossed the noise limit | Noise limit subtracted, forecast changes smoothly |
| Alarm repeated while the air was already improving | Repeats only while still at the ALERT limit |
| Screen said "Air is normal" during WARNING | Text matches the level |
| CSV line every 6 s instead of 5 s | Counted in seconds |
| Overlapping beeps, start-up waits and beep timer broken by `millis()` overflow | Overflow-safe timing |
| One second of stale forecast after the demo | Live values refreshed in the same second |
| Temperature ALERT at +2.4 °C, tighter than the DHT11's ±2 °C (seen on real hardware) | ALERT at +4 °C, baseline follows slow drift |
| PM read 0 with the sensor fan stopped, then climbed when it restarted: false ALERT (seen on real hardware) | Fan status checked every 10 s, PM ignored until the fan has run for 20 s |

The simulator checks logic, timing and screen layout. It cannot check wiring, power or real sensor accuracy.
