#pragma once

#include <cstddef>
#include <cstdint>

// --- Display Pins (ST7789 240x240 on SPI2) ---
constexpr uint8_t LCD_CS_PIN   = 10;
constexpr uint8_t LCD_MOSI_PIN = 11;
constexpr uint8_t LCD_SCK_PIN  = 12;
constexpr uint8_t LCD_DC_PIN   = 13;
constexpr uint8_t LCD_BL_PIN   = 14;

constexpr uint32_t LCD_SPI_FREQ_HZ = 26670000; // 26.67 MHz (clean signal on jumper wires)
constexpr uint16_t LCD_WIDTH       = 240;
constexpr uint16_t LCD_HEIGHT      = 240;
constexpr size_t   FRAME_BYTES     = LCD_WIDTH * LCD_HEIGHT * sizeof(uint16_t); // 115,200 B

constexpr int      DMA_CHUNKS      = 4;
constexpr int      ROWS_PER_CHUNK  = LCD_HEIGHT / DMA_CHUNKS;                     // 60 rows
constexpr size_t   DMA_CHUNK_BYTES = LCD_WIDTH * ROWS_PER_CHUNK * sizeof(uint16_t); // 28,800 B

static_assert(LCD_HEIGHT % DMA_CHUNKS == 0, "LCD_HEIGHT must divide evenly by DMA_CHUNKS");
static_assert(DMA_CHUNK_BYTES <= 32768,     "DMA chunk exceeds ESP32-S3 32 KB hardware limit");

// --- IMU & Input Pins ---
constexpr uint8_t       SDA_PIN       = 8;
constexpr uint8_t       SCL_PIN       = 9;
constexpr uint8_t       BUTTON_PIN    = 42;
constexpr gpio_num_t    SWITCH_PIN    = GPIO_NUM_0;
constexpr unsigned long I2C_FREQUENCY = 400000; // 400 kHz Fast Mode