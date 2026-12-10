#include "DisplayDriver.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {
SemaphoreHandle_t s_dmaDoneSemaphore = nullptr;

void IRAM_ATTR lcd_pre_cb(spi_transaction_t* t) {
  int dc = ((intptr_t)t->user) & 0x01; // Bit 0 = DC pin
  gpio_set_level((gpio_num_t)LCD_DC_PIN, dc);
}

void IRAM_ATTR lcd_post_cb(spi_transaction_t* t) {
  if ((intptr_t)t->user & 0x02) { // Bit 1 = Last strip of frame
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_dmaDoneSemaphore, &woken);
    portYIELD_FROM_ISR(woken);
  }
}
} // namespace

bool DisplayDriver::init() {
  s_dmaDoneSemaphore = xSemaphoreCreateBinary();
  if (!s_dmaDoneSemaphore) return false;

  // 1. PWM Backlight (5 kHz, 60% duty)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LCD_BL_PIN, 5000, 8);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(LCD_BL_PIN, 0);
#endif
  setBacklightPercent(60);

  // 2. SPI2 Bus + GDMA
  gpio_set_direction((gpio_num_t)LCD_DC_PIN, GPIO_MODE_OUTPUT);

  spi_bus_config_t buscfg = {};
  buscfg.mosi_io_num     = LCD_MOSI_PIN;
  buscfg.miso_io_num     = -1;
  buscfg.sclk_io_num     = LCD_SCK_PIN;
  buscfg.quadwp_io_num   = -1;
  buscfg.quadhd_io_num   = -1;
  buscfg.max_transfer_sz = 32768;

  spi_device_interface_config_t devcfg = {};
  devcfg.clock_speed_hz = LCD_SPI_FREQ_HZ;
  devcfg.mode           = 0;
  devcfg.spics_io_num   = LCD_CS_PIN;
  devcfg.queue_size     = DMA_CHUNKS;
  devcfg.pre_cb         = lcd_pre_cb;
  devcfg.post_cb        = lcd_post_cb;

  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi_));

  // 3. ST7789 Init Sequence (includes VCOM/porch registers to prevent IPS shimmer)
  sendCmd(0x01); delay(150); // Software Reset
  sendCmd(0x11); delay(120); // Sleep Out

  sendCmd(0x3A); uint8_t colmod = 0x55; sendData(&colmod, 1); // 16-bit RGB565
  sendCmd(0x36); uint8_t madctl = 0x00; sendData(&madctl, 1); // Normal orientation

  uint8_t porch[] = { 0x0C, 0x0C, 0x00, 0x33, 0x33 };
  sendCmd(0xB2); sendData(porch, 5);
  sendCmd(0xB7); uint8_t gctrl = 0x35; sendData(&gctrl, 1);
  sendCmd(0xBB); uint8_t vcoms = 0x19; sendData(&vcoms, 1);
  sendCmd(0xC0); uint8_t lcm   = 0x2C; sendData(&lcm, 1);
  sendCmd(0xC2); uint8_t vdv   = 0x01; sendData(&vdv, 1);
  sendCmd(0xC3); uint8_t vrhs  = 0x12; sendData(&vrhs, 1);
  sendCmd(0xC4); uint8_t vdvs  = 0x20; sendData(&vdvs, 1);
  sendCmd(0xC6); uint8_t fr    = 0x0F; sendData(&fr, 1);
  uint8_t pwr[] = { 0xA4, 0xA1 };
  sendCmd(0xD0); sendData(pwr, 2);

  sendCmd(0x21); // Inversion ON (IPS panel)

  uint8_t win[] = { 0x00, 0x00, 0x00, (uint8_t)(LCD_WIDTH - 1) };
  sendCmd(0x2A); sendData(win, 4);
  sendCmd(0x2B); sendData(win, 4);
  sendCmd(0x29); delay(20); // Display ON

  // 4. Allocate 115.2 KB Internal SRAM Framebuffer (64-byte aligned)
  frameBuffer_ = (uint16_t*)heap_caps_aligned_alloc(
      64, FRAME_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  if (!frameBuffer_) return false;

  sprite_.setColorDepth(16);
  sprite_.setSwapBytes(true); // Big-endian byte order for SPI
  sprite_.setBuffer(frameBuffer_, LCD_WIDTH, LCD_HEIGHT, 16);

  // 5. Pre-build DMA strip descriptors
  for (int c = 0; c < DMA_CHUNKS; c++) {
    trans_[c].length    = DMA_CHUNK_BYTES * 8;
    trans_[c].tx_buffer = frameBuffer_ + (c * LCD_WIDTH * ROWS_PER_CHUNK);
    trans_[c].user      = (c == DMA_CHUNKS - 1) ? (void*)0x03 : (void*)0x01;
  }

  return true;
}

void DisplayDriver::setBacklightPercent(uint8_t percent) {
  if (percent > 100) percent = 100;
  uint32_t duty = (255 * percent) / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LCD_BL_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

void DisplayDriver::flushDMA() {
  sendCmd(0x2C);
  for (int c = 0; c < DMA_CHUNKS; c++) {
    ESP_ERROR_CHECK(spi_device_queue_trans(spi_, &trans_[c], portMAX_DELAY));
  }

  xSemaphoreTake(s_dmaDoneSemaphore, portMAX_DELAY);

  for (int c = 0; c < DMA_CHUNKS; c++) {
    spi_transaction_t* rtrans;
    ESP_ERROR_CHECK(spi_device_get_trans_result(spi_, &rtrans, 0));
  }
}

void DisplayDriver::sendCmd(uint8_t cmd) {
  spi_transaction_t t = {};
  t.length    = 8;
  t.tx_buffer = &cmd;
  t.user      = (void*)0;
  spi_device_polling_transmit(spi_, &t);
}

void DisplayDriver::sendData(const uint8_t* data, int len) {
  if (len == 0) return;
  spi_transaction_t t = {};
  t.length    = len * 8;
  t.tx_buffer = data;
  t.user      = (void*)1;
  spi_device_polling_transmit(spi_, &t);
}