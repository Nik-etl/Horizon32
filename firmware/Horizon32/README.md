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


**Test Setup:** ESP32-S3 (`opi_opi`, ~8 MB Octal PSRAM), 240×240 ST7789 (PIM476, 16-bit RGB565 = 115.2 KB/frame) on `SPI2`.

### 1. Sequential Draw + Push (`LovyanGFX`, 50-frame avg)

| SPI Clock | Buffer Memory | Frame Time | Throughput |
| :--- | :--- | ---: | ---: |
| 20 MHz | Internal SRAM | 46.42 ms | 21.5 FPS |
| 40 MHz | Internal SRAM | 23.38 ms | 42.8 FPS |
| 80 MHz *(overclock)* | Internal SRAM | 11.86 ms | 84.3 FPS |
| 40 MHz | Octal PSRAM | 28.82 ms | 34.7 FPS |
| 80 MHz *(overclock)* | Octal PSRAM | 17.22 ms | 58.1 FPS |

### 2. RAM-Only Sprite Rendering (`LGFX_Sprite`, 200-frame avg, no SPI)

| Buffer Memory | Raw Fill | Simulated Horizon |
| :--- | ---: | ---: |
| Internal SRAM | 0.23 ms (4,359 FPS) | 1.26 ms (794 FPS) |
| Octal PSRAM | 3.31 ms (302 FPS) | 5.93 ms (169 FPS) |

### 3. Pure DMA Transmit (`LovyanGFX` `pushImageDMA`, 50-frame avg, no drawing)

| SPI Clock | Buffer Memory | CPU Kickoff | Total DMA | Throughput |
| :--- | :--- | ---: | ---: | ---: |
| 20 MHz | Internal SRAM | 32.98 ms | 46.09 ms | 21.7 FPS |
| 40 MHz | Internal SRAM | 16.49 ms | 23.05 ms | 43.4 FPS |
| 80 MHz *(overclock)* | Internal SRAM | 8.25 ms | 11.53 ms | 86.7 FPS |
| 20 MHz | Octal PSRAM | 48.78 ms | 48.80 ms | 20.5 FPS |
| 40 MHz | Octal PSRAM | 25.70 ms | 25.71 ms | 38.9 FPS |
| 80 MHz *(overclock)* | Octal PSRAM | 14.06 ms | 14.07 ms | 71.1 FPS |

### 4. Hybrid Double-Buffered Async DMA (40 MHz SPI, 100-frame avg)
*Off-screen `LGFX_Sprite` rendering + native ESP-IDF `spi_device_queue_trans()` (4 × 60-row strips to stay under the ESP32-S3's 32 KB hardware SPI DMA limit).*

| Configuration | CPU Draw | Wait DMA (Idle) | Queue / Flush | Total Frame Time | Throughput |
| :--- | ---: | ---: | ---: | ---: | ---: |
| **2× Internal SRAM** | 1.32 ms | 21.78 ms | 0.06 ms | **23.39 ms** | **42.7 FPS** |
| **2× Octal PSRAM** | 6.34 ms | 15.21 ms | 2.35 ms | **24.12 ms** | **41.5 FPS** |

### 5. Architecture & Power Tradeoffs (at 40 MHz SPI, 30 FPS / 33.3 ms Cap)

| Driver & Buffer | RAM Footprint | CPU Active / Frame | CPU Duty Cycle | Primary Tradeoff |
| :--- | :--- | ---: | ---: | :--- |
| `LovyanGFX` (`1× SRAM`) | 115.2 KB SRAM | ~17.8–24.3 ms | 53–73% | Easiest API, but CPU copies bounce buffers & polls `waitDMA()` |
| Hybrid IDF (`2× PSRAM`) | 230.4 KB PSRAM | 8.69 ms (draw + queue) | 26.1% | Saves SRAM, but pays cache-flush + Octal DDR bus power |
| Hybrid IDF (`2× SRAM`) | 230.4 KB SRAM | 1.38 ms (draw + queue)| 4.1% | Max speed (`42.7 FPS`), but uses 2× scarce internal SRAM |
| **Hybrid IDF (`1× SRAM`)** *(derived)* | **115.2 KB SRAM** | **1.38 ms** | **4.1%** | **Best balance:** `41.0 FPS` max (`24.42 ms`), low power, STM32-ready |

### Key Takeaways
- **Bottleneck:** At the maximum in-spec SPI clock (**40 MHz**), the **23.04 ms** SPI wire transfer (~43.4 FPS ceiling) is the hard limit—not CPU rendering.
- **Why Hybrid DMA:** `LovyanGFX`'s `pushImageDMA()` blocks the CPU for `16.49–25.70 ms` copying slices into bounce buffers. Using `LGFX_Sprite` purely for off-screen rendering with native ESP-IDF `spi_device_queue_trans()` (4 × 60-row strips = 28.8 KB each to stay under the ESP32-S3's 32 KB DMA limit) drops queue overhead to **0.06 ms** and puts the CPU into `waiti` sleep during transfer.
- **Final Architecture (`1× Internal SRAM`):** Because SRAM draws in **1.32 ms** with zero cache-flush penalty, a single 115.2 KB internal SRAM buffer reaches **~41.0 FPS** (`24.42 ms`) without needing a second buffer, cutting CPU active duty to **4.1%** at a 30 FPS cap, avoiding external PSRAM bus power, and keeping memory usage realistic for a future STM32 port.

- **Current Architecture:** using 26.67MHz SPI clock frequency to account for noise generated by weak jumper wires at 40MHz. SPI to screen ~ 34.6ms + 1.3ms draw --> 27.8FPS (Smooth). Soldered wires should be able to handle 40MHz. 