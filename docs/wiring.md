# Wiring

Board: **DOIT ESP32 DevKit V1** (ESP32-WROOM-32)

## Power rails

| Rail | Source pin | Feeds |
|---|---|---|
| 3.3 V | **3V3** | OLED, DS3231 RTC, DHT11 |
| 5 V | **VIN** (USB 5 V) | Panasonic SN-GCJA5, PIR, servo, Sharp dust sensor |
| GND | **GND** | Everything (common ground) |

**Rules**

- Never connect the 3.3 V and 5 V rails together.
- No 5 V signal goes directly into an ESP32 GPIO.
- Unplug the USB before changing any wiring.

## Pin map

| Part | Part pin | ESP32 pin |
|---|---|---|
| I2C bus (OLED, RTC, SN-GCJA5) | SDA | GPIO 21 |
| I2C bus (OLED, RTC, SN-GCJA5) | SCL | GPIO 22 |
| DHT11 | SIG | GPIO 4 |
| PIR (HC-SR501) | OUT | GPIO 27 |
| Servo | Signal | GPIO 13 |
| Buzzer (via IRLZ44N gate) | Gate | GPIO 25 |
| Green LED | Anode (via 330 Ω) | GPIO 16 |
| Amber LED | Anode (via 330 Ω) | GPIO 17 |
| Red LED | Anode (via 330 Ω) | GPIO 18 |
| Sharp GP2Y1010 | Vo (via 10k/10k divider) | GPIO 34 |
| Sharp GP2Y1010 | LED control | GPIO 32 |

**Pins to avoid:** GPIO 0, 2, 5, 12 and 15 (boot strapping) and GPIO 34–39 for outputs (input only).

## I2C addresses

| Device | Address |
|---|---|
| SSD1306 OLED | 0x3C |
| DS3231 RTC (EEPROM) | 0x57 |
| DS3231 RTC (clock) | 0x68 |
| Panasonic SN-GCJA5 | 0x33 |

## Step 1: OLED

| OLED pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |
