#pragma once

#include <LovyanGFX.hpp>
#include <driver/spi_master.h>
#include "Config.h"

class DisplayDriver {
public:
  bool init();
  void setBacklightPercent(uint8_t percent);
  void flushDMA();

  LGFX_Sprite& getSprite() { return sprite_; }

private:
  void sendCmd(uint8_t cmd);
  void sendData(const uint8_t* data, int len);

  spi_device_handle_t spi_         = nullptr;
  uint16_t*           frameBuffer_ = nullptr;
  LGFX_Sprite         sprite_;
  spi_transaction_t   trans_[DMA_CHUNKS] = {};
};