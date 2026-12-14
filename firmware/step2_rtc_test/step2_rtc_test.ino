// PredictAir - Step 2: DS3231 RTC + OLED
// Board: DOIT ESP32 DEVKIT V1  (I2C: SDA = GPIO21, SCL = GPIO22)
// Libraries: "Adafruit SSD1306" (already installed) + "RTClib" by Adafruit

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>

#define SDA_PIN 21
#define SCL_PIN 22
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(128, 64, &Wire, -1);
RTC_DS3231 rtc;

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("PredictAir Step 2 - RTC");

  Wire.begin(SDA_PIN, SCL_PIN);

  // I2C scan: expect 0x3C (OLED), 0x57 (RTC memory chip), 0x68 (RTC clock)
  Serial.println("I2C scan:");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) Serial.printf("  found device at 0x%02X\n", addr);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found");
    while (true) delay(1000);
  }
  display.setTextColor(SSD1306_WHITE);

  if (!rtc.begin()) {
    Serial.println("RTC not found at 0x68 - check wiring");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("RTC not found!");
    display.display();
    while (true) delay(1000);
  }

  // No battery = the clock forgets the time when unplugged.
  // So set it from the time this sketch was compiled.
  // (Later, the Wi-Fi step will set it from the internet instead.)
  if (rtc.lostPower()) {
    Serial.println("RTC lost power - setting time from compile time");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  Serial.println("RTC OK");
}

void loop() {
  DateTime now = rtc.now();
  float boardTemp = rtc.getTemperature();   // DS3231 has a built-in thermometer

  char dateStr[11], timeStr[9];
  snprintf(dateStr, sizeof(dateStr), "%02d/%02d/%04d", now.day(), now.month(), now.year());
  snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());

  Serial.printf("%s  %s  RTC temp: %.2f C\n", dateStr, timeStr, boardTemp);

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("PredictAir - Step 2");
  display.setTextSize(2);
  display.setCursor(0, 18);
  display.println(timeStr);
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.println(dateStr);
  display.setCursor(0, 52);
  display.printf("RTC temp: %.1f C", boardTemp);
  display.display();

  delay(1000);
}
