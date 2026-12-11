#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>

LGFX_Sprite sprite;

void drawFakeHorizon(float rollRad, float pitchPx) {
  const uint16_t SKY_COLOR    = sprite.color565(70, 150, 230);
  const uint16_t GROUND_COLOR = sprite.color565(140, 85, 40);

  // 1. Fill sky
  sprite.fillSprite(SKY_COLOR);

  // 2. Tilted ground quad (2 triangles)
  float c = cosf(rollRad);
  float s = sinf(rollRad);
  float cx = 120.0f - s * pitchPx;
  float cy = 120.0f + c * pitchPx;

  const float W = 250.0f; // Half-width along horizon
  const float D = 300.0f; // Depth below horizon

  int x0 = (int)(cx - c * W);
  int y0 = (int)(cy - s * W);
  int x1 = (int)(cx + c * W);
  int y1 = (int)(cy + s * W);
  int x2 = (int)(x1 - s * D);
  int y2 = (int)(y1 + c * D);
  int x3 = (int)(x0 - s * D);
  int y3 = (int)(y0 + c * D);

  sprite.fillTriangle(x0, y0, x1, y1, x2, y2, GROUND_COLOR);
  sprite.fillTriangle(x0, y0, x2, y2, x3, y3, GROUND_COLOR);
  sprite.drawLine(x0, y0, x1, y1, TFT_WHITE);

  // 3. Pitch ladder (6 rotated lines)
  for (int i = -3; i <= 3; i++) {
    if (i == 0) continue;
    float off = i * 25.0f;
    float halfLen = (i % 2 == 0) ? 30.0f : 15.0f;
    float lx = cx - s * off;
    float ly = cy + c * off;
    sprite.drawLine((int)(lx - c * halfLen), (int)(ly - s * halfLen),
                    (int)(lx + c * halfLen), (int)(ly + s * halfLen), TFT_WHITE);
  }

  // 4. Fixed center reticle + text
  sprite.drawFastHLine(90, 120, 22, TFT_YELLOW);
  sprite.drawFastHLine(128, 120, 22, TFT_YELLOW);
  sprite.fillCircle(120, 120, 3, TFT_YELLOW);

  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(2);
  sprite.setCursor(8, 8);
  sprite.printf("R:%5.1f", rollRad * 57.2958f);
}

void benchmarkRam(bool usePsram) {
  const int FRAMES = 200;

  sprite.deleteSprite();
  sprite.setColorDepth(16);
  sprite.setPsram(usePsram);

  if (!sprite.createSprite(240, 240)) {
    Serial.printf("FAILED to allocate 240x240 sprite in %s\n", usePsram ? "PSRAM" : "SRAM");
    return;
  }

  // Test 1: Raw Fill
  int64_t t0 = esp_timer_get_time();
  for (int i = 0; i < FRAMES; i++) {
    sprite.fillSprite((i & 1) ? TFT_BLUE : TFT_BLACK);
  }
  int64_t fill_us = esp_timer_get_time() - t0;

  // Test 2: Simulated Horizon Frame
  int64_t t1 = esp_timer_get_time();
  for (int i = 0; i < FRAMES; i++) {
    float roll  = sinf(i * 0.1f) * 0.6f;   // +/- ~34 deg
    float pitch = cosf(i * 0.07f) * 40.0f; // +/- 40 px
    drawFakeHorizon(roll, pitch);
  }
  int64_t horizon_us = esp_timer_get_time() - t1;

  float fill_ms    = (fill_us / 1000.0f) / FRAMES;
  float horizon_ms = (horizon_us / 1000.0f) / FRAMES;

  Serial.printf("Mem: %-5s | Raw Fill: %5.2f ms (%5.0f FPS) | Horizon: %5.2f ms (%5.0f FPS)\n",
                usePsram ? "PSRAM" : "SRAM",
                fill_ms, 1000.0f / fill_ms,
                horizon_ms, 1000.0f / horizon_ms);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- RAM-Only 240x240 Sprite Draw Benchmark ---");
  benchmarkRam(false); // Internal SRAM
  benchmarkRam(true);  // Octal PSRAM
}

void loop() {
  delay(1000);
}