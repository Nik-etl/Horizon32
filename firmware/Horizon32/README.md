## TODO

* use multicore for stall alarm or sensor processing and other for display. 

# Task planning

**Sensor Task** higher priority
- Read MPU, Calculation, write to global variable
- deadline 20ms (50Hz satisfies nyquist theorem LPF = 21Hz, but 100Hz could be more optimal for calculations)
- If calibration state, collect N samples and average biases then "calibration"
- Attitude filter to git pitch, roll, and yaw (Simulated no magnometer)
- Could be closer to 100 Hz to make up for errors that could be caused from the sensor fusion
- detects failed sensor readings
**Button Task** medium
- ISR for button calls this task when hold is over 1 second shorter presses ignored
- sends command queue to sensor task
**Display Task** lower than sensor
- Read variables, calculate graphic, update OLED
- deadline <100ms(10Hz) (20Hz optimal for crisp responsive graphics)
- updateDisplayArea to split full display update into chunks and then pass mutex to let sensor run \~10ms
- evaluates stall threshold if stall warning light up LED

# Mutex

Mutex corresponds with the I2C bus. The display task will grab the mutex write a part with updateDisplayArea() (10ms).

# Queue

Sensor task can send calculated pitch yaw roll data to the display task via queue to prevent a race condition

# Attitudes

struct ontaining pitch roll yaw and a state field (Normal calibrating)



# **Measurements**

sensor reading: < 1ms

## Page class measurements

cpu draw time: 3.7ms
8 pages drawn: \~0.9ms for one page
bus transfer time: 30ms (About 7 seconds of overhead calculated 23ms)
total loop: 34-35ms

## Full buffer class measurements

drawing to buffer: 1.4ms
Total loop: 33ms-34ms

**Using UpdateDisplayArea**
Sends only portion of the buffer
1 tile (8x8 pixels): 0.6ms
1 row (128x8 pixels): 4ms
full transmission (128x64 pixels): 30ms
For only updating measurement displays: 22ms
updating acc values: 9.6ms
updating gyro values: 9.5ms

## LCD measurements 


**Test Setup:** ESP32-S3 (`opi_opi`, ~8 MB Octal PSRAM), 240×240 ST7789 (PIM476, 16-bit RGB565 = 115.2 KB/frame), `LovyanGFX` on `SPI2` with DMA.

### Full-Frame Draw + SPI Push (50-frame avg)

| SPI Clock | Buffer Memory | Frame Time | Throughput |
| :--- | :--- | ---: | ---: |
| 20 MHz | Internal SRAM | 46.42 ms | 21.5 FPS |
| 40 MHz | Internal SRAM | 23.38 ms | 42.8 FPS |
| 80 MHz *(overclock)* | Internal SRAM | 11.86 ms | 84.3 FPS |
| 40 MHz | Octal PSRAM | 28.82 ms | 34.7 FPS |
| 80 MHz *(overclock)* | Octal PSRAM | 17.22 ms | 58.1 FPS |

### RAM-Only Sprite Rendering (200-frame avg, no SPI)

| Buffer Memory | Raw Fill | Simulated Horizon |
| :--- | ---: | ---: |
| Internal SRAM | 0.23 ms (4,359 FPS) | 1.26 ms (794 FPS) |
| Octal PSRAM | 3.31 ms (302 FPS) | 5.93 ms (169 FPS) |

### Key Takeaways
* **Bottleneck:** At the maximum in-spec SPI clock (**40 MHz**), the ~23 ms SPI wire transfer is the limiting factor—not CPU rendering.
* **Memory Strategy:** Drawing the horizon into Octal PSRAM takes ~5.93 ms, well within a 25+ Hz target. Using two 240×240 sprites in PSRAM (230.4 KB total) with `pushSpriteDMA()` overlaps rendering with the 23 ms SPI transfer while preserving internal SRAM for FreeRTOS tasks.

