#include <Arduino.h>
#include "DisplayConfig.h"

LGFX lcd;
LGFX_Sprite sprite(&lcd);

void runBenchmark(uint32_t freq_hz, bool usePsram) {
  const int FRAMES = 50;

  lcd.setSpiFreq(freq_hz);

  sprite.deleteSprite();
  sprite.setColorDepth(16);
  sprite.setPsram(usePsram);

  if (!sprite.createSprite(240, 240)) {
    Serial.printf("FAILED to allocate 240x240 sprite (%s)\n", usePsram ? "PSRAM" : "SRAM");
    return;
  }

  int64_t t0 = esp_timer_get_time();
  for (int i = 0; i < FRAMES; i++) {
    // Alternate sky/ground colors so you can visually spot glitches at 80 MHz
    sprite.fillSprite((i & 1) ? TFT_SKYBLUE : TFT_ORANGE);
    sprite.fillRect(40, 110, 160, 20, TFT_WHITE);
    sprite.pushSprite(0, 0);
  }
  lcd.waitDMA();
  int64_t total_us = esp_timer_get_time() - t0;

  float ms_per_frame = (total_us / 1000.0f) / FRAMES;
  float fps = 1000.0f / ms_per_frame;

  Serial.printf("Clock: %2lu MHz | Mem: %-5s | %.2f ms/frame | %.1f FPS\n",
                freq_hz / 1000000UL,
                usePsram ? "PSRAM" : "SRAM",
                ms_per_frame,
                fps);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  lcd.init();
  lcd.setBrightness(200);

  // 1. Visual sanity check (verify wiring & colors)
  lcd.fillScreen(TFT_RED);   delay(500);
  lcd.fillScreen(TFT_GREEN); delay(500);
  lcd.fillScreen(TFT_BLUE);  delay(500);
  lcd.fillScreen(TFT_BLACK); delay(300);

  Serial.println("\n--- PIM476 LovyanGFX Benchmark ---");
  runBenchmark(20000000, false); // 20 MHz, Internal SRAM
  runBenchmark(40000000, false); // 40 MHz, Internal SRAM
  runBenchmark(80000000, false); // 80 MHz, Internal SRAM (watch for corruption on breadboard wires)
  runBenchmark(40000000, true);  // 40 MHz, Octal PSRAM
  runBenchmark(80000000, true);  // 80 MHz, Octal PSRAM

  // Leave screen at a clean state at 40 MHz
  lcd.setSpiFreq(40000000);
  lcd.fillScreen(TFT_DARKGREEN);
  lcd.setTextColor(TFT_WHITE);
  lcd.setTextSize(2);
  lcd.setCursor(40, 110);
  lcd.println("PIM476 OK!");
}

void loop() {
  delay(1000);
}