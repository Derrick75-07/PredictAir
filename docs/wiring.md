# Wiring

Board: **DOIT ESP32 DevKit V1** (ESP32-WROOM-32). Unplug USB before changing any wiring.

## Power rails

| Rail | Source | Feeds |
|---|---|---|
| 3.3 V | `3V3` | OLED, DS3231, DHT11 |
| 5 V | `VIN` (USB 5 V) | SN-GCJA5, PIR, servo, buzzer |
| GND | `GND` | Everything |

Place a **470 µF** electrolytic (stripe to GND) and a **100 nF** ceramic across the 5 V rail next to the servo. Never join the 3.3 V and 5 V rails.

## Connections

| Part | Pin | ESP32 |
|---|---|---|
| OLED | VCC / GND / SDA / SCL | 3V3 / GND / 21 / 22 |
| DS3231 | VCC / GND / SDA / SCL | 3V3 / GND / 21 / 22 |
| SN-GCJA5 | 1 TX | not connected |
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
| DS3231 EEPROM / clock | 0x57 / 0x68 |

## Pins to avoid

GPIO 0, 2, 5, 12 and 15 affect booting (GPIO 0 is only used as the BOOT button input). GPIO 34–39 are input-only.

## HC-SR501 settings

Jumper on **H** (repeat trigger), time knob fully anticlockwise, sensitivity mid-way.
