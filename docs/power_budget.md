# Power Budget

Estimate of Horizon32's average current draw on battery (500 mAh LiPo, slide switch ON, USB unplugged).
All values below are **datasheet estimates**; measured values are still to do (see [Measurement](#measurement-todo)).

## Reference data

### ESP32-S3 (XIAO ESP32S3, ESP32-S3R8)

Espressif ESP32-S3 Series Datasheet v2.2, Table 5-9, *Current Consumption in Modem-sleep Mode* (CPU running, Wi-Fi clock-gated).
Typ¹ = all peripheral clocks disabled, Typ² = all peripheral clocks enabled.

| CPU freq | WAITI (both cores idle) | Single core 32-bit, other idle | Dual core 32-bit | Single core 128-bit, other idle | Dual core 128-bit |
|---|---|---|---|---|---|
| 40 MHz  | 13.2 / 18.8 mA | 16.2 / 21.8 | 18.7 / 24.4 | 19.9 / 25.4 | 23.0 / 28.8 |
| 80 MHz  | 22.0 / 36.1 | 28.4 / 42.6 | 33.1 / 47.3 | 35.1 / 49.6 | 41.8 / 56.3 |
| 160 MHz | 27.6 / 42.3 | 39.9 / 54.6 | 49.6 / 64.1 | 54.4 / 69.2 | 66.7 / 81.1 |
| 240 MHz | 32.9 / 47.6 | 51.2 / 65.9 | 66.2 / 81.3 | 72.4 / 87.9 | 91.7 / 107.9 |

Notes:
- Light-sleep: 240 µA (Table 5-10). Not used: Arduino does not enable automatic light sleep / tickless idle by default.
- The FreeRTOS idle task executes `WAITI` (core clock-gated until the next interrupt), so an idle CPU draws the WAITI row, not light-sleep current.
- Table values are for chips **without** PSRAM. The XIAO's ESP32-S3R8 has 8 MB PSRAM; the datasheet notes consumption "might be higher".
- Seeed's wiki lists the XIAO ESP32S3 at "BAT: 3.8V@22mA" and Modem-sleep 27 mA (conditions/CPU frequency not stated). This does not match Espressif's 240 MHz figures.
- Horizon32 runs at 240 MHz and uses SPI2 + GDMA, I²C and LEDC, so the real value lies between Typ¹ and Typ².

### Wi-Fi / Bluetooth

Not started: the firmware never includes `WiFi.h` or calls any WiFi/BT API, and arduino-esp32 leaves the radio disabled unless it is used. No action needed.

### LCD: Pimoroni 1.3" SPI Colour LCD 240x240 (PIM476, ST7789V)

- Pimoroni publishes no current figures ("3.3V or 5V compatible", "Reverse polarity protection").
- Comparable 1.3" 240x240 ST7789VW IPS panel (DM-TFT13-377): backlight = 2 white LEDs, **30–40 mA @ 2.8–3.0 V**.
- Backlight is PWM-driven at **60 % duty** (`DisplayDriver::setBacklightPercent(60)`, 5 kHz). PWM only scales the backlight part, not the ST7789 logic current.
- Unknown: the breakout's backlight driver circuit (actual LED current), and whether the board has a power LED.

### IMU: MPU-6050 (STEMMA QT breakout)

- 3.8–3.9 mA with accelerometer + gyro running (never put to sleep in firmware).
- Unknown: breakout power LED / regulator current.

### Power path

- The XIAO uses a linear LDO for 3.3 V, so battery current ≈ total 3V3 load current (+ LDO quiescent current).

## Calculation (datasheet estimate)

I_total = I_ESP32 + I_LCD_logic + (duty × I_backlight) + I_MPU + I_board_extras

### ESP32-S3 term

The CPU is busy only 4.26 % of the time (measured benchmark); the rest it sits in `WAITI` in the idle task. Weighted average at 240 MHz, using the "single core 32-bit" row for the busy part (all tasks are pinned to core 1, core 0 idles):

- Low (Typ¹, peripheral clocks off): 0.957 × 32.9 + 0.043 × 51.2 ≈ **33.7 mA**
- High (Typ², all peripheral clocks on): 0.957 × 47.6 + 0.043 × 65.9 ≈ **48.4 mA**

PSRAM and flash access (datasheet footnote: ~10 mA for flash at 80 Mbit/s) can push the real value toward or above the high end.

### Budget

| Term | Low | High | Source / assumption |
|---|---|---|---|
| I_ESP32 | 33.7 mA | 48.4 mA | Datasheet Table 5-9, weighted by 4.26 % CPU load (above) |
| I_LCD_logic | 2 mA | 5 mA | **Assumption** (not sourced): ST7789 controller logic is small next to the backlight |
| duty × I_backlight | 18 mA | 24 mA | 0.60 × 30–40 mA (comparable panel datasheet) |
| I_MPU | 3.8 mA | 3.9 mA | MPU-6050 datasheet, accel + gyro on |
| I_board_extras (LDO, LEDs) | 0 mA | 3 mA | **Assumption**: possible breakout power LEDs + LDO quiescent current. Charge LED is off on battery |
| **I_total** | **≈ 58 mA** | **≈ 84 mA** | Nominal (midpoints) ≈ 71 mA |

The ESP32 (~50–60 %) and the backlight (~30 %) dominate. The MPU-6050 is only ~5 %.

### Battery life

Usable capacity ≈ 500 mAh × 0.8 = 400 mAh. The 0.8 accounts for the protection circuit cutting off before the cell is fully empty, capacity loss with age/temperature, and the voltage sag at the end of discharge (LDO drop-out).

| Case | Current | Runtime ≈ 400 mAh / I |
|---|---|---|
| Best case | 58 mA | ≈ 6.9 h |
| Nominal | 71 mA | ≈ 5.6 h |
| Worst case | 84 mA | ≈ 4.8 h |

**Estimate: about 5–7 hours per charge.**

Biggest levers (not implemented, for reference): lower backlight duty (e.g. 60 % → 30 % saves ~9–12 mA), lower CPU frequency (WAITI at 160 MHz is ~5 mA less than at 240 MHz), or automatic light sleep between frames.

## Measurement (TODO)

Not done yet: needs a multimeter. Until then the numbers above are estimates only. Plan:
- Put the meter (current mode) across the open slide switch, so it is in series with LiPo+.
- Measure normal operation, then backlight at 0 % and 100 % to isolate the backlight current.
- Compare against the estimate above.

## Sources

- [ESP32-S3 Series Datasheet v2.2 (Espressif)](https://documentation.espressif.com/esp32-s3_datasheet_en.html): Tables 5-9, 5-10
- [Seeed Studio XIAO ESP32S3 wiki](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)
- [arduino-esp32 issue #1306: Wi-Fi stays disabled unless used](https://github.com/espressif/arduino-esp32/issues/1306)
- [ESP32 forum: Wi-Fi & BT not required](https://esp32.com/viewtopic.php?p=22027)
- [Pimoroni 1.3" SPI Colour LCD (240x240) Breakout](https://shop.pimoroni.com/products/1-3-spi-colour-lcd-240x240-breakout)
- [DM-TFT13-377 panel datasheet (1.3" ST7789VW IPS)](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-TFT13-377panel_Datasheet.pdf)
