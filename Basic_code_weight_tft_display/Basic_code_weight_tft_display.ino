#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "HX711.h"
#include "soc/rtc.h"

// ================= PIN DEFINITIONS =================
// Using the exact pins from your working test code
#define TFT_CS     5
#define TFT_RST   15
#define TFT_DC    19
#define TFT_MOSI  23
#define TFT_CLK   18

// HX711 Load Cell
const int LOADCELL_DOUT_PIN = 27;
const int LOADCELL_SCK_PIN  = 14;

// ================= CALIBRATION & TUNING =================
const float CALIBRATION_FACTOR = -74.813; // Your calibrated value
const float DEADZONE = 1.0;               // Snaps tiny fluctuations (-1g to +1g) to 0.0
const float ALPHA = 0.25;                 // Smoothing (0.1 = smoother, 0.5 = faster)
const float MAX_BAR_WEIGHT = 5000.0;      // Max weight in grams for the bottom bar

// ================= OBJECTS =================
// Using the exact 5-pin constructor from your working test code
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_CLK, TFT_RST);
HX711 scale;

// ================= UI COLOR PALETTE (RGB565) =================
#define COL_BG      0x0841  // Deep slate navy
#define COL_HEADER  0x18E3  // Darker charcoal header
#define COL_CARD    0x10A2  // Subtle dark card background
#define COL_TEXT    0xFFFF  // Crisp white
#define COL_MUTED   0x8410  // Muted grey
#define COL_ACCENT  0x07FF  // Cyan accent
#define COL_BAR_BG  0x2945  // Progress bar track
#define COL_OK      0x07E0  // Green dot

// ================= STATE VARIABLES =================
float smoothedWeight = 0.0;
float lastDisplayedWeight = -9999.0;
bool firstReading = true;

void drawStaticUI() {
  tft.fillScreen(COL_BG);

  // Top Header Bar
  tft.fillRect(0, 0, 160, 24, COL_HEADER);
  tft.drawFastHLine(0, 24, 160, COL_ACCENT);
  tft.setTextColor(COL_TEXT);
  tft.setTextSize(1);
  tft.setCursor(8, 8);
  tft.print("DIGITAL SCALE");

  // Status dot in header
  tft.fillCircle(148, 12, 4, COL_OK);

  // Main Weight Card
  tft.fillRoundRect(6, 32, 148, 66, 6, COL_CARD);
  tft.drawRoundRect(6, 32, 148, 66, 6, 0x3186);

  // Unit Label inside card
  tft.setTextColor(COL_MUTED);
  tft.setTextSize(1);
  tft.setCursor(138, 82);
  tft.print("g");

  // Bottom Progress Bar Frame
  tft.setTextColor(COL_MUTED);
  tft.setTextSize(1);
  tft.setCursor(8, 104);
  tft.print("LOAD");

  tft.setCursor(116, 104);
  tft.print((int)(MAX_BAR_WEIGHT / 1000));
  tft.print("kg");

  tft.fillRoundRect(8, 114, 144, 8, 3, COL_BAR_BG);
}

// Keep track of the previous bar width so we don't redraw the whole bar
int lastBarWidth = 0;

void updateWeightUI(float weight) {
  char buf[10];
  // Always format to exactly 6 characters right-aligned (e.g., "   0.0", " 125.4")
  // This ensures old digits are overwritten with spaces instead of leaving ghosts
  dtostrf(weight, 6, 1, buf);

  // Set BOTH foreground text color AND background color.
  // This overwrites the old pixels in-place with zero flashing!
  uint16_t textColor = (weight == 0.0) ? COL_MUTED : COL_TEXT;
  tft.setTextColor(textColor, COL_CARD);
  tft.setTextSize(3);

  // Fixed X position (since buf is always 6 chars, 6 * 18px = 108px wide)
  tft.setCursor(19, 52);
  tft.print(buf);

  // ---- Flicker-free Progress Bar ----
  float ratio = weight / MAX_BAR_WEIGHT;
  if (ratio < 0.0) ratio = 0.0;
  if (ratio > 1.0) ratio = 1.0;

  int newBarWidth = (int)(ratio * 144);
  if (newBarWidth != lastBarWidth) {
    uint16_t barColor = (ratio > 0.85) ? ST77XX_RED : COL_ACCENT;

    if (newBarWidth > lastBarWidth) {
      // Only draw the newly added green/cyan/red segment
      tft.fillRect(8 + lastBarWidth, 114, newBarWidth - lastBarWidth, 8, barColor);
    } else {
      // Only erase the segment that decreased
      tft.fillRect(8 + newBarWidth, 114, lastBarWidth - newBarWidth, 8, COL_BAR_BG);
    }
    lastBarWidth = newBarWidth;
  }
}


void setup() {
  Serial.begin(115200);

  // Keep ESP32 CPU at 80MHz for reliable HX711 timing
  rtc_cpu_freq_config_t config;
  rtc_clk_cpu_freq_get_config(&config);
  rtc_clk_cpu_freq_to_config(RTC_CPU_FREQ_80M, &config);
  rtc_clk_cpu_freq_set_config_fast(&config);

  // Initialize Display
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(COL_BG);

  // Splash Screen while taring
  tft.setTextColor(COL_ACCENT);
  tft.setTextSize(2);
  tft.setCursor(32, 48);
  tft.print("TARING...");
  tft.setTextColor(COL_MUTED);
  tft.setTextSize(1);
  tft.setCursor(26, 72);
  tft.print("Keep scale empty");

  // Initialize HX711
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale(CALIBRATION_FACTOR);
  scale.tare(10);

  // Draw UI frame once
  drawStaticUI();
  updateWeightUI(0.0);
}

void loop() {
  if (scale.is_ready()) {
    float rawWeight = scale.get_units(1);

    if (firstReading) {
      smoothedWeight = rawWeight;
      firstReading = false;
    } else {
      smoothedWeight = (ALPHA * rawWeight) + ((1.0 - ALPHA) * smoothedWeight);
    }

    float displayWeight = smoothedWeight;
    if (displayWeight > -DEADZONE && displayWeight < DEADZONE) {
      displayWeight = 0.0;
    }

    displayWeight = round(displayWeight * 10.0) / 10.0;

    // Only redraw if weight changed by at least 0.1g
    if (abs(displayWeight - lastDisplayedWeight) >= 0.1) {
      lastDisplayedWeight = displayWeight;
      updateWeightUI(displayWeight);

      Serial.print("Weight: ");
      Serial.print(displayWeight, 1);
      Serial.println(" g");
    }
  }
}
