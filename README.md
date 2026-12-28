# ESP32-S3 FreeRTOS Project: Horizon32

## 1. Project Overview
An artificial horizon flight display that shows pitch, roll and heading on a 1.3" 240x240 SPI LCD, using an MPU-6050 IMU, in a 3D-printed aircraft enclosure. Heading (yaw) is gyro-only: there is no magnetometer, so it drifts over time (a stationary deadband reduces desk drift).

![Exploded view](docs/exploded_view.png)

## 2. Hardware and Usage
### Components Used
* Seeed Studio XIAO ESP32-S3
* Pimoroni 1.3" SPI Colour LCD (ST7789, 240x240)
* Adafruit MPU-6050 IMU (STEMMA QT)
* Standard pushbutton
* 500 mAh LiPo battery
* Slide switch (power cut on the battery line)

### How to Use the System
1. Turn on the slide switch (or plug in USB-C).
2. Keep the device level and still for ~1 s while it calibrates automatically on boot.
3. Observe the display.
4. Hold the button for 1 second and let go to recalibrate if the horizon does not match your standards.
5. Charge via USB-C with the switch ON (the switch also disconnects the battery from the charger).

### Wiring
![Wiring diagram](docs/wiring_diagram.png)

| XIAO pin | GPIO | Connects to |
|---|---|---|
| D0 | GPIO1 | Pushbutton (to GND, internal pull-up, active low) |
| D1 | GPIO2 | LCD DC |
| D3 | GPIO4 | MPU-6050 SCL (I2C, 400 kHz) |
| D4 | GPIO5 | MPU-6050 SDA |
| D7 | GPIO44 | LCD CS |
| D8 | GPIO7 | LCD SCK (SPI2, 16 MHz) |
| D9 | GPIO8 | LCD MOSI |
| D10 | GPIO9 | LCD BL (PWM backlight, 60 %) |
| 3V3 / GND | | LCD and MPU-6050 power |
| BAT+ / BAT- | | LiPo + (through the slide switch) / LiPo - |

### Power
Estimated draw is ~58–84 mA, giving ~5–7 h per charge (datasheet estimate, not yet measured). See [docs/power_budget.md](docs/power_budget.md).

---

## 3. FreeRTOS Architecture

### Task Diagram
![Task Diagram](docs/final_task_diagram.drawio.png)

Editable source: [docs/task_diagram.drawio](docs/task_diagram.drawio)

### Tasks and Priorities
The system utilizes the following FreeRTOS tasks (all pinned to core 1):

1. **SensorTask**
   * **Responsibility:** Reads raw MPU-6050 accelerometer/gyro data over 400 kHz I2C and sends `RawImuData` to `rawSensorQueue`.
   * **Priority:** 3
   * **Priority Justification:** Needs strict timing to read sensors without missing readings.
   * **Deadline:** 10 ms (100 Hz, `vTaskDelayUntil`), task needs to collect adequate amount of samples to allow for accurate sensor fusion

2. **CalculateTask**
   * **Responsibility:** Blocks on `rawSensorQueue` and runs immediately after SensorTask. Runs the quaternion attitude filter and handles calibration (averages 100 samples, ~1 s; on boot and on button command). Writes `AttitudeData` to `sensorMailbox`.
   * **Priority:** 3 (event-driven)
   * **Priority Justification:** Every raw sample must be processed before the next one arrives so the sensor fusion integration stays accurate.
   * **Deadline:** Must finish within the 10 ms sensor period (filter math takes ~18 µs).

3. **CommandTask**
   * **Responsibility:** Interacts with user input. Woken by `buttonSemaphore`, debounces (20 ms), and sends `CMD_CALIBRATE` to `commandQueue` when the button is held for at least 1 second.
   * **Priority:** 2
   * **Priority Justification:** Sensor task should not be preempted because it could alter physics calculations. Display task should not preempt the button because that could delay the response to user input.
   * **Deadline:** Task should be responsive to user input, but no strict deadline

4. **DisplayTask**
   * **Responsibility:** Reads the latest attitude from `sensorMailbox`, draws the PFD to an internal SRAM frame buffer (~1.48 ms) and pushes it to the LCD in 4 SPI DMA strips.
   * **Priority:** 1
   * **Priority Justification:** UI updates rely on data from other tasks, this should be preempted by more important tasks. The DMA transfer runs without the CPU, so higher priority tasks can run during it.
   * **Deadline:** greater than 20Hz, Should update at a smooth frame rate (33 ms period). *Note:* Due to time constraints, the final build runs the display SPI at 16 MHz because of poor signal integrity on the hand-soldered wiring, giving ~17 FPS. This falls short of the 20 Hz target; better connections or a PCB (26.67–40 MHz SPI) would meet it.

### Communication & Synchronization
* **Queues:**
  * `rawSensorQueue`: Used to send `RawImuData` from SensorTask to CalculateTask.
  * `sensorMailbox`: Depth-1 overwrite queue used to send the latest `AttitudeData` from CalculateTask to DisplayTask.
  * `commandQueue`: Used to send system command enum (`CMD_CALIBRATE`) from CommandTask to CalculateTask.
* **Semaphores:**
  * `buttonSemaphore`: Binary semaphore given by `buttonISR` on a button edge to wake CommandTask.
  * `dmaDoneSemaphore`: Binary semaphore given by the SPI post-transfer ISR after the 4th DMA strip, so DisplayTask sleeps during the transfer.
* **Mutexes:** None needed. The early OLED prototype shared the I2C bus with the IMU and used an `i2cMutex`; moving the LCD to SPI gave the IMU and display separate buses.

---

## 4. Source Code and Compilation
### Repository Structure
* `/docs` - Task diagram (PNG + editable draw.io), exploded view, wiring diagram and power budget.
* `/hardware` - 3D enclosure: OpenSCAD model (`models/stage4_cessna172_v4.scad`), printable STLs (`models/v14`) and component models (`3d_components`).
* `/firmware/Horizon32` - The PlatformIO firmware project for the ESP32-S3.
  * `/src/main.cpp` - FreeRTOS queues, semaphores and tasks, plus serial benchmark telemetry.
  * `/src/AttitudeMath.cpp` - Portable quaternion attitude filter, deadband and calibration logic.
  * `/src/DisplayDriver.cpp` - ESP32-S3 SPI2 4-strip DMA driver, ISR sync, ST7789 init and PWM backlight.
  * `/src/PFDrenderer.cpp` - Horizon, pitch ladder, heading ticks, bank scale and aircraft symbol.
  * `/include` - Headers: `Config.h` (pins, bus frequencies, DMA constants), `AttitudeTypes.h` (shared structs), and the module headers.
  * `/platformio.ini` - Defines the XIAO ESP32-S3 target and firmware dependencies.
  * `/scripts` - Standalone Arduino sketches used for hardware, display, and RTOS experiments.
  * `/lib`, `/test` - PlatformIO placeholder directories.
  * `/README.md` - Implementation notes, power notes and measured display timing.

### How to Build and Flash
1. Open `firmware/Horizon32` in PlatformIO.
2. Ensure the environment is `seeed_xiao_esp32s3` (platform `espressif32@7.0.1`, Arduino framework).
3. Required libraries (installed automatically from `lib_deps`): Adafruit MPU6050, LovyanGFX.
4. Compile and upload to the board over USB-C.
