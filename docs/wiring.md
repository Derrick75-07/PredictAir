# Wiring

Board: **DOIT ESP32 DevKit V1** (ESP32-WROOM-32). Unplug USB before changing any wiring.

## Power rails

| Rail | Source | Feeds |
|---|---|---|
| 3.3 V | `3V3` | OLED, DHT11 |
| 5 V | `VIN` (USB 5 V) | SN-GCJA5, PIR, servo, buzzer |
| GND | `GND` | Everything |

Optional: a **470 µF** electrolytic (stripe to GND) and a **100 nF** ceramic across the 5 V rail next to the servo keep the 5 V steady when the window moves. Never join the 3.3 V and 5 V rails.

## Connections

| Part | Pin | ESP32 |
|---|---|---|
| OLED | VCC / GND / SDA / SCL | 3V3 / GND / 21 / 22 |
| SN-GCJA5 (pin 1 next to the "P" of Panasonic) | 1 TX | not connected |
| | 2 SDA / 3 SCL | 21 / 22 |
| | 4 GND / 5 VDD | GND / 5 V |
| DHT11 (Grove) | black / red / yellow | GND / 3V3 / 4 |
| HC-SR501 | VCC / OUT / GND | 5 V / 27 / GND |
| Servo | brown / red / orange | GND / 5 V / 13 |
| Green LED | anode via 330 Ω | 16 (RX2) |
| Amber LED | anode via 330 Ω | 17 (TX2) |
| Red LED | anode via 330 Ω | 18 |
| IRLZ44N | gate via 100 Ω, 10 kΩ gate → GND | 25 |
| | source / drain | GND / buzzer (−) |
| Buzzer | (+) | 5 V |

LED cathodes (short leg) go to GND. IRLZ44N pins, writing facing you: Gate · Drain · Source.

## I2C addresses

| Device | Address |
|---|---|
| SN-GCJA5 | 0x33 |
| SSD1306 OLED | 0x3C |

## Pins to avoid

GPIO 0, 2, 5, 12 and 15 affect booting (GPIO 0 is only used as the BOOT button input). GPIO 34–39 are input-only.

## HC-SR501 settings

Jumper on **H** (repeat trigger), time knob fully anticlockwise, sensitivity mid-way.

## PIR settings (HC-SR501)

For the most accurate "someone in the room":

| Setting | Set to | Why |
|---|---|---|
| Jumper | **H** (repeat trigger) | Stays on while someone keeps moving |
| Time pot (Tx) | Fully **anticlockwise** (about 3 s) | The room then shows empty a few seconds after the last movement |
| Sensitivity pot (Sx) | **Middle** | Covers a room without picking up the hallway |

Point it at where people sit or walk, not at a window, heater or the servo. It needs about 1 minute after power-up to settle; the firmware ignores it during that time. Motion only counts when its output stays on for over 0.5 s, so short glitches are ignored; the room shows empty 5 s after the last movement. Like every PIR, it sees movement, not people sitting perfectly still.
