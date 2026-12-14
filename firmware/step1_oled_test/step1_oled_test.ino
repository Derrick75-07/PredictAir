// PredictAir - Step 1: I2C scan + OLED test
// Works on ESP32-C3, ESP32-S3 and classic ESP32 boards (pins picked automatically)
// Library needed: "Adafruit SSD1306" (Library Manager installs Adafruit GFX with it)

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- I2C pins: chosen automatically for your board ----
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define SDA_PIN 6
  #define SCL_PIN 7
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define SDA_PIN 8
  #define SCL_PIN 9
#else                       // classic ESP32 (ESP32-WROOM-32 DevKit)
  #define SDA_PIN 21
  #define SCL_PIN 22
#endif

#define OLED_ADDR 0x3C      // change to 0x3D if the scan finds 0x3D

Adafruit_SSD1306 display(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("PredictAir Step 1");
  Serial.printf("Using SDA = GPIO%d, SCL = GPIO%d\n", SDA_PIN, SCL_PIN);

  Wire.begin(SDA_PIN, SCL_PIN);

  // 1) Scan the I2C bus and list every device found
  Serial.println("I2C scan:");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  found device at 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) Serial.println("  nothing found - check SDA/SCL wiring");

  // 2) Start the OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found at that address (try 0x3D)");
    while (true) delay(1000);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.println("PredictAir");
  display.setTextSize(1);
  display.println("Step 1 OK");
  display.display();
  Serial.println("OLED OK");
}

void loop() {
  static uint32_t seconds = 0;
  display.fillRect(0, 40, 128, 10, SSD1306_BLACK);  // clear the old number
  display.setCursor(0, 40);
  display.printf("Uptime: %lus", (unsigned long)seconds++);
  display.display();
  delay(1000);
}
