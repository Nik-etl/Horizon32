#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <driver/spi_master.h>
#include <driver/gpio.h>
#include <esp_heap_caps.h>
#include <math.h>

// PIM476 Pinout on ESP32-S3
#define PIN_CS   10
#define PIN_MOSI 11
#define PIN_SCK  12
#define PIN_DC   13
#define PIN_BL   14

spi_device_handle_t spi;
LGFX_Sprite sprites[2];
uint16_t* frameBuffers[2] = { nullptr, nullptr };

// Runs automatically right before each SPI transfer starts to set DC (0=Cmd, 1=Data)
void IRAM_ATTR lcd_pre_cb(spi_transaction_t *t) {
  int dc = (int)(intptr_t)t->user;
  gpio_set_level((gpio_num_t)PIN_DC, dc);
}

// Send a 1-byte command to the ST7789 (used only when bus is idle)
void sendCmd(uint8_t cmd) {
  spi_transaction_t t = {};
  t.length    = 8;
  t.tx_buffer = &cmd;
  t.user      = (void*)0; // DC = 0 (Command)
  spi_device_polling_transmit(spi, &t);
}

// Send small parameter bytes for setup commands
void sendData(const uint8_t *data, int len) {
  if (len == 0) return;
  spi_transaction_t t = {};
  t.length    = len * 8;
  t.tx_buffer = data;
  t.user      = (void*)1; // DC = 1 (Data)
  spi_device_polling_transmit(spi, &t);
}

void initSpiAndLcd() {
  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH); // Backlight ON

  gpio_set_direction((gpio_num_t)PIN_DC, GPIO_MODE_OUTPUT);

  // 1. Configure SPI2 bus (ESP32-S3 max hardware transaction is 32 KB)
  spi_bus_config_t buscfg = {};
  buscfg.mosi_io_num     = PIN_MOSI;
  buscfg.miso_io_num     = -1;
  buscfg.sclk_io_num     = PIN_SCK;
  buscfg.quadwp_io_num   = -1;
  buscfg.quadhd_io_num   = -1;
  buscfg.max_transfer_sz = 32768;

  // 2. Attach ST7789 at 40 MHz with a 4-slot DMA queue (4 strips per frame)
  spi_device_interface_config_t devcfg = {};
  devcfg.clock_speed_hz = 40 * 1000 * 1000;
  devcfg.mode           = 0;
  devcfg.spics_io_num   = PIN_CS;
  devcfg.queue_size     = 4;
  devcfg.pre_cb         = lcd_pre_cb;

  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi));

  // 3. Minimal ST7789 startup sequence
  sendCmd(0x01); delay(150); // Software Reset
  sendCmd(0x11); delay(120); // Sleep Out

  sendCmd(0x3A);             // Color Mode: 16-bit RGB565
  uint8_t colmod = 0x55;
  sendData(&colmod, 1);

  sendCmd(0x36);             // Memory Access Control (normal orientation)
  uint8_t madctl = 0x00;
  sendData(&madctl, 1);

  sendCmd(0x21);             // Inversion ON (required for IPS ST7789)

  // Set drawing window to full 240x240 (0 to 239)
  uint8_t win[] = { 0x00, 0x00, 0x00, 239 };
  sendCmd(0x2A); sendData(win, 4); // Column address (X)
  sendCmd(0x2B); sendData(win, 4); // Row address (Y)

  sendCmd(0x29); delay(20);  // Display ON
}

void drawFakeHorizon(LGFX_Sprite &spr, float rollRad, float pitchPx) {
  const uint16_t SKY_COLOR    = spr.color565(70, 150, 230);
  const uint16_t GROUND_COLOR = spr.color565(140, 85, 40);

  spr.fillSprite(SKY_COLOR);

  float c  = cosf(rollRad);
  float s  = sinf(rollRad);
  float cx = 120.0f - s * pitchPx;
  float cy = 120.0f + c * pitchPx;

  const float W = 250.0f;
  const float D = 300.0f;

  int x0 = (int)(cx - c * W), y0 = (int)(cy - s * W);
  int x1 = (int)(cx + c * W), y1 = (int)(cy + s * W);
  int x2 = (int)(x1 - s * D), y2 = (int)(y1 + c * D);
  int x3 = (int)(x0 - s * D), y3 = (int)(y0 + c * D);

  spr.fillTriangle(x0, y0, x1, y1, x2, y2, GROUND_COLOR);
  spr.fillTriangle(x0, y0, x2, y2, x3, y3, GROUND_COLOR);
  spr.drawLine(x0, y0, x1, y1, TFT_WHITE);

  for (int i = -3; i <= 3; i++) {
    if (i == 0) continue;
    float off = i * 25.0f;
    float halfLen = (i % 2 == 0) ? 30.0f : 15.0f;
    float lx = cx - s * off;
    float ly = cy + c * off;
    spr.drawLine((int)(lx - c * halfLen), (int)(ly - s * halfLen),
                 (int)(lx + c * halfLen), (int)(ly + s * halfLen), TFT_WHITE);
  }

  spr.drawFastHLine(90, 120, 22, TFT_YELLOW);
  spr.drawFastHLine(128, 120, 22, TFT_YELLOW);
  spr.fillCircle(120, 120, 3, TFT_YELLOW);

  spr.setTextColor(TFT_WHITE);
  spr.setTextSize(2);
  spr.setCursor(8, 8);
  spr.printf("R:%5.1f", rollRad * 57.2958f);
}

void benchmarkDoubleBuffered(bool usePsram) {
  const int FRAMES         = 100;
  const int CHUNKS         = 4;
  const int ROWS_PER_CHUNK = 240 / CHUNKS;                 // 60 rows
  const size_t BUF_BYTES   = 240 * 240 * 2;                // 115,200 bytes
  const size_t CHUNK_BYTES = 240 * ROWS_PER_CHUNK * 2;     // 28,800 bytes (< 32 KB limit)

  uint32_t caps = usePsram ? (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                           : (MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);

  // Allocate two 64-byte aligned buffers and attach them to the sprites
  for (int i = 0; i < 2; i++) {
    if (frameBuffers[i]) {
      heap_caps_free(frameBuffers[i]);
      frameBuffers[i] = nullptr;
    }
    frameBuffers[i] = (uint16_t*)heap_caps_aligned_alloc(64, BUF_BYTES, caps);
    if (!frameBuffers[i]) {
      Serial.printf("FAILED to allocate buffer %d in %s\n", i, usePsram ? "PSRAM" : "SRAM");
      return;
    }
    sprites[i].setColorDepth(16);
    sprites[i].setSwapBytes(true); // Store bytes in SPI big-endian order
    sprites[i].setBuffer(frameBuffers[i], 240, 240, 16);
  }

  // Prepare 4 transaction descriptors (one per 60-row strip)
  spi_transaction_t trans[CHUNKS];
  memset(trans, 0, sizeof(trans));
  for (int c = 0; c < CHUNKS; c++) {
    trans[c].length = CHUNK_BYTES * 8; // Length in bits (230,400 bits)
    trans[c].user   = (void*)1;        // DC = 1 (Pixel data)
  }

  int active = 0;
  int64_t draw_us  = 0;
  int64_t wait_us  = 0;
  int64_t queue_us = 0;

  // Kick off Frame 0 before entering the loop
  drawFakeHorizon(sprites[0], 0.0f, 0.0f);
  sendCmd(0x2C);
  for (int c = 0; c < CHUNKS; c++) {
    trans[c].tx_buffer = frameBuffers[0] + (c * 240 * ROWS_PER_CHUNK);
    ESP_ERROR_CHECK(spi_device_queue_trans(spi, &trans[c], portMAX_DELAY));
  }
  active = 1;

  int64_t loop_start = esp_timer_get_time();

  for (int i = 1; i <= FRAMES; i++) {
    float roll  = sinf(i * 0.08f) * 0.6f;
    float pitch = cosf(i * 0.05f) * 40.0f;

    // 1. CPU draws into the free sprite WHILE previous 4 DMA chunks run in background
    int64_t t0 = esp_timer_get_time();
    drawFakeHorizon(sprites[active], roll, pitch);
    int64_t t1 = esp_timer_get_time();

    // 2. Wait for all 4 chunks of the previous frame to finish
    for (int c = 0; c < CHUNKS; c++) {
      spi_transaction_t *rtrans;
      ESP_ERROR_CHECK(spi_device_get_trans_result(spi, &rtrans, portMAX_DELAY));
    }
    int64_t t2 = esp_timer_get_time();

    // 3. Reset ST7789 pixel cursor to (0,0), then queue all 4 strips asynchronously
    sendCmd(0x2C);
    for (int c = 0; c < CHUNKS; c++) {
      trans[c].tx_buffer = frameBuffers[active] + (c * 240 * ROWS_PER_CHUNK);
      ESP_ERROR_CHECK(spi_device_queue_trans(spi, &trans[c], portMAX_DELAY));
    }
    int64_t t3 = esp_timer_get_time();

    draw_us  += (t1 - t0);
    wait_us  += (t2 - t1);
    queue_us += (t3 - t2);

    active = 1 - active;
  }

  // Drain the final 4 in-flight chunks
  for (int c = 0; c < CHUNKS; c++) {
    spi_transaction_t *rtrans;
    ESP_ERROR_CHECK(spi_device_get_trans_result(spi, &rtrans, portMAX_DELAY));
  }
  int64_t total_us = esp_timer_get_time() - loop_start;

  float avg_draw  = (draw_us  / 1000.0f) / FRAMES;
  float avg_wait  = (wait_us  / 1000.0f) / FRAMES;
  float avg_queue = (queue_us / 1000.0f) / FRAMES;
  float avg_frame = (total_us / 1000.0f) / FRAMES;

  Serial.printf("2x %-5s | Draw: %4.2f ms | WaitDMA: %5.2f ms | Queue: %4.2f ms | Total: %5.2f ms (%4.1f FPS)\n",
                usePsram ? "PSRAM" : "SRAM",
                avg_draw, avg_wait, avg_queue, avg_frame, 1000.0f / avg_frame);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  initSpiAndLcd();

  Serial.println("\n--- Hybrid Double-Buffered Async DMA Benchmark (40 MHz SPI) ---");
  benchmarkDoubleBuffered(false); // 2x Internal SRAM
  benchmarkDoubleBuffered(true);  // 2x Octal PSRAM
}

void loop() {
  delay(1000);
}