## TODO

- [x] LCD bring up
- [x] Benchmark draw function, sensor math, etc.
- [x] PSRAM vs static ram
- [x] Clean codebase (modular headers/sources)
- [x] Graphics (sky/earth horizon, bank arc, heading ticks)
- [x] Infinite ladder (clipped scrolling pitch ladder + recovery chevrons)
- [x] Sleep mode → replaced by hardware power switch on the battery line (see **Power**)
- [ ] Stall warning (visual alert when pitch exceeds critical angle; optional multicore for stall alarm / sensor processing and other core for display)
- [x] 3D model

**Future (not planned for submission)**
- [ ] Battery monitoring: 2× 200 kΩ divider from BAT+ to an ADC pin + low-priority monitor task for a low-battery indicator (the XIAO ESP32S3 cannot read battery voltage natively)
- [ ] Inactivity auto-sleep task (wake on button or MPU-6050 motion interrupt)

# Power

**Hardware:** Seeed Studio XIAO ESP32S3 + 500 mAh LiPo (with protection circuit), charged by the XIAO's onboard charger (~100 mA, ~0.2C, ~5–6 h full charge).

**Wiring:**
```
LiPo +  ──── [slide switch] ──── BAT+ pad (XIAO)
LiPo −  ─────────────────────── BAT− pad (XIAO)
XIAO 3V3 / GND ──► MPU-6050, ST7789 LCD
```

- Switch is in series with the battery, so OFF = true 0 µA power cut.
- The battery only charges while the switch is **ON** with USB connected (switch OFF disconnects the battery from the charger too). With USB connected the board runs from USB while charging.
- Check battery connector polarity with a multimeter before connecting: the XIAO has no reverse-polarity protection.
- A flickering red charge LED with USB in and switch OFF is normal (charger sees no battery).
- Estimated runtime: ~5–7 h at ~58–84 mA (datasheet estimate, to be measured). Datasheet figures and calculation: [docs/power_budget.md](../../docs/power_budget.md).

**Why a hardware switch instead of software deep sleep:**
- Deep sleep on a dev board still draws mA (LDO quiescent current, power LED, peripherals), draining the battery while "off".
- A physical cut works regardless of firmware state, so a hung task can't prevent power-off.
- Removes the switch ISR / sleep semaphore and the blocking problem in Command Task (it previously blocked on two semaphores in sequence, deadlocking button handling).

# Task planning

**Sensor Task** higher priority (Priority 3)
- Read raw MPU-6050 accel/gyro over 400 kHz I2C (`< 1 ms`) and align axes to aerospace frame
- Deadline 10 ms (100 Hz satisfies Nyquist theorem for 21 Hz LPF and reduces sensor fusion integration error)
- Sends `RawImuData` to `rawSensorQueue`

**Calculate Task** higher priority (Priority 3, event-driven)
- Blocks on `rawSensorQueue` (`0%` CPU while waiting) and runs immediately after Sensor Task
- If calibration state, collects 100 samples (1.0 s) and averages biases then zeros level pose (runs automatically on boot and on button command)
- 3D quaternion attitude filter to get coupled pitch, roll, and yaw (simulated yaw without magnetometer, using stationary deadband to stop desk drift)
- Writes `AttitudeData` to `sensorMailbox`

**Command Task** medium priority (Priority 2)
- ISR for button wakes this task via `buttonSemaphore` when hold is over 1 second (shorter presses ignored)
- Sends `CMD_CALIBRATE` via `commandQueue` to Calculate Task

**Display Task** lower than sensor (Priority 1)
- Reads latest attitude from `sensorMailbox`, draws PFD to internal SRAM (`1.48 ms`), and pushes via 4-strip SPI DMA (~`58 ms` at 16 MHz, `0%` CPU wait)
- Deadline ≤ 50 ms (20 Hz target); runs at ~**17 FPS** (~60 ms total cycle, estimated) at 16 MHz SPI, so the final build misses the 20 Hz target. The DMA transfer is longer than the 33 ms period, so the SPI clock sets the frame rate, not `vTaskDelayUntil`
- *Note:* The original plan was 26.67 MHz (27.6 FPS), moving to 40 MHz once the wiring was improved. Because of time constraints the wiring was not fixed, and SPI was settled at 16 MHz to reduce flicker from poor signal integrity on the hand-soldered connections
- Will evaluate stall threshold for visual stall warning

# Mutex & Semaphores

- **No I2C Mutex needed:** Early OLED prototype shared the I2C bus with the MPU-6050, requiring a mutex during `updateDisplayArea()`. Moving the ST7789 LCD to **SPI2** separated the IMU and display onto independent buses.
- **`buttonSemaphore`:** Binary semaphore given by `buttonISR` to wake Command Task on pin edge change.
- **`dmaDoneSemaphore`:** Binary semaphore given by SPI post-transfer ISR after the 4th DMA strip finishes so Display Task sleeps during transfer.

# Queues

- **`rawSensorQueue`:** Passes raw IMU readings from Sensor Task to Calculate Task.
- **`attitudeMailbox`:** Depth-1 overwrite queue sending calculated pitch, roll, yaw, and quaternion data from Calculate Task to Display Task without race conditions.
- **`commandQueue`:** Sends calibration commands from Command Task to Calculate Task.

# Attitudes

- **`RawImuData`:** Struct containing raw `ax, ay, az` and `gx, gy, gz`.
- **`AttitudeData`:** Struct containing `pitch`, `roll`, `yaw`, `q[4]` quaternion, `mathTimeUs`, and state field (`isCalibrating`: Normal / Calibrating).

# Modular Codebase

Hardware-specific drivers are separated from pure C++ math and rendering for future STM32 portability:
- **`Config.h`:** Pin assignments, SPI/I2C frequencies, and DMA chunk constants
- **`AttitudeTypes.h`:** Shared structs (`RawImuData`, `AttitudeData`, `SystemCommand`)
- **`AttitudeMath.h` / `.cpp`:** Portable 3D quaternion filter, deadband, and calibration logic
- **`DisplayDriver.h` / `.cpp`:** ESP32-S3 SPI2 4-strip GDMA engine, ISR sync, ST7789 VCOM/porch init, and PWM backlight
- **`PfdRenderer.h` / `.cpp`:** Horizon, clipped infinite pitch ladder, heading ticks, bank scale, and aircraft symbol
- **`main.cpp`:** FreeRTOS queues, tasks, and 1-second Serial benchmark telemetry

# **Measurements**

## End-to-End 4-Task FreeRTOS Benchmark (26.67 MHz SPI2)

*Note:* Measured before SPI was lowered to 16 MHz. At 16 MHz, expect SPI DMA ≈ 115.2 KB × 8 / 16 MHz ≈ 58 ms (~17 FPS); math and render times are unaffected.

- **Display Frame Rate:** `27.6 FPS`
- **3D Quaternion Math:** `18 us` (at 100 Hz)
- **SRAM Frame Render:** `1480 us` (`1.48 ms`)
- **SPI DMA Transfer:** `34.7 ms` (`0%` CPU wait)
- **Total CPU Active:** `4.26%`

---

## Early OLED Measurements (128×64 I2C)

sensor reading: < 1ms

### Page class measurements

cpu draw time: 3.7ms
8 pages drawn: ~0.9ms for one page
bus transfer time: 30ms (About 7 seconds of overhead calculated 23ms)
total loop: 34-35ms

### Full buffer class measurements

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

---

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
| **Hybrid IDF (`1× SRAM`)** *(selected)* | **115.2 KB SRAM** | **1.38 ms** | **4.1%** | **Best balance:** `41.0 FPS` max (`24.42 ms`), low power, STM32-ready |

### Key Takeaways
- **Bottleneck:** At the maximum in-spec SPI clock (**40 MHz**), the **23.04 ms** SPI wire transfer (~43.4 FPS ceiling) is the hard limit.
- **Why Hybrid DMA:** `LovyanGFX`'s `pushImageDMA()` blocks the CPU for `16.49–25.70 ms` copying slices into bounce buffers. Using `LGFX_Sprite` purely for off-screen rendering with native ESP-IDF `spi_device_queue_trans()` (4 × 60-row strips = 28.8 KB each to stay under the ESP32-S3's 32 KB DMA limit) drops queue overhead to **0.06 ms** and puts the CPU into `waiti` sleep during transfer.
- **Final Architecture (`1× Internal SRAM`):** Because SRAM draws in **1.48 ms** with zero cache-flush penalty, a single 115.2 KB internal SRAM buffer reaches **~41.0 FPS** (`24.42 ms` at 40 MHz) without needing a second buffer, cutting CPU active duty to **4.26%**, avoiding external PSRAM bus power, and keeping memory usage realistic for a future STM32 port.
- **Current Architecture:** Using **16 MHz** SPI clock (80 MHz APB ÷ 5) to account for noise on the poor hand-soldered connections (~`58 ms` DMA + `1.48 ms` draw -> ~**17 FPS**, estimated). 26.67 MHz (÷3, 27.6 FPS) still flickered on the XIAO wiring, especially after the MOSI/BL pin swap put the BL PWM next to MOSI. SPI clocks only come in 80 MHz ÷ integer steps (40, 26.67, 20, 16, 13.33 MHz…).
- **Original Plan vs. Final:** The plan was to redo the soldered connections or move to a PCB and run SPI at 40 MHz (~41 FPS), or at least 26.67 MHz (27.6 FPS). Because the project ran out of time, the wiring was not redone and the final build settled for **16 MHz** (~17 FPS) as a stable compromise. Better wiring is the first step to recover the higher frame rate.