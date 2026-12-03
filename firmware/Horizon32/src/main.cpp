#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>
#include <LovyanGFX.hpp>
#include <driver/spi_master.h>
#include <driver/gpio.h>
#include <esp_heap_caps.h>

/*
TODO 

NOT IN ORDER 
- LCD bring up
- Benchmark draw function, sensor math, etc. 
- PSRAM vs static ram
- clean codebase
- graphics
- infinite ladder
- sleep mode
- stall warning
*/

// --- HARDWARE & CONFIGS ---
Adafruit_MPU6050 mpu;

// Display (ST7789 240x240 on SPI2)
spi_device_handle_t spi;
LGFX_Sprite sprite; // Off-screen SRAM canvas only
uint16_t* frameBuffer = nullptr;

constexpr uint8_t LCD_CS_PIN   = 10;
constexpr uint8_t LCD_MOSI_PIN = 11;
constexpr uint8_t LCD_SCK_PIN  = 12;
constexpr uint8_t LCD_DC_PIN   = 13;
constexpr uint8_t LCD_BL_PIN   = 14;

constexpr uint16_t LCD_WIDTH       = 240;
constexpr uint16_t LCD_HEIGHT      = 240;
constexpr size_t   FRAME_BYTES     = LCD_WIDTH * LCD_HEIGHT * sizeof(uint16_t); // 115,200 B

constexpr int      DMA_CHUNKS      = 4;
constexpr int      ROWS_PER_CHUNK  = LCD_HEIGHT / DMA_CHUNKS;                   // 60 rows
constexpr size_t   DMA_CHUNK_BYTES = LCD_WIDTH * ROWS_PER_CHUNK * sizeof(uint16_t); // 28,800 B

static_assert(LCD_HEIGHT % DMA_CHUNKS == 0, "LCD_HEIGHT must divide evenly by DMA_CHUNKS");
static_assert(DMA_CHUNK_BYTES <= 32768,     "DMA chunk exceeds ESP32-S3 32 KB hardware limit");

// IMU and Button

constexpr uint8_t SDA_PIN = 8; //blue
constexpr uint8_t SCL_PIN = 9; //yellow
constexpr uint8_t BUTTON_PIN = 42;
constexpr unsigned long I2C_FREQUENCY = 400000; //400KHz (Fast mode)

// --- FreeRTOS Handles ---
QueueHandle_t sensorMailbox;
QueueHandle_t rawSensorQueue;
QueueHandle_t commandQueue;
SemaphoreHandle_t buttonSemaphore; 
SemaphoreHandle_t dmaDoneSemaphore;

// --- Data Structures ---
struct AttitudeData {
  float pitch;         // rads
  float roll;          // rads
  float yaw;           // rads (relative heading; slowly drifts without magnetometer)
  float q[4];          // Calibrated 3D orientation quaternion [w, x, y, z]
  uint32_t mathTimeUs; // Benchmark: filter execution time in microseconds
  bool isCalibrating;
};

struct RawImuData {
  float ax, ay, az; // m/s^2
  float gx, gy, gz; // rad/s
};

enum SystemCommand { CMD_NONE, CMD_CALIBRATE };

bool firstFrame = true; // send full buffer flag

// --- Task Prototypes ---
void sensorTask(void *pvParameters);
void calculateTask(void *pvParameters);
void displayTask(void *pvParameters);
void buttonTask(void *pvParameters);



//-----------------------------
//  LCD & SPI DMA HELPERS
//-----------------------------
void IRAM_ATTR lcd_pre_cb(spi_transaction_t *t) {
  int dc = ((intptr_t)t->user) & 0x01; // Bit 0 = DC pin (0 or 1)
  gpio_set_level((gpio_num_t)LCD_DC_PIN, dc);
}

void IRAM_ATTR lcd_post_cb(spi_transaction_t *t) {
  // Check if bit 1 is set (meaning "last strip of frame")
  if ((intptr_t)t->user & 0x02) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(dmaDoneSemaphore, &woken);
    portYIELD_FROM_ISR(woken);
  }
}

void sendCmd(uint8_t cmd) {
  spi_transaction_t t = {};
  t.length    = 8;
  t.tx_buffer = &cmd;
  t.user      = (void*)0; // DC = 0 (Command)
  spi_device_polling_transmit(spi, &t);
}

void sendData(const uint8_t *data, int len) {
  if (len == 0) return;
  spi_transaction_t t = {};
  t.length    = len * 8;
  t.tx_buffer = data;
  t.user      = (void*)1; // DC = 1 (Data)
  spi_device_polling_transmit(spi, &t);
}

void setBacklightPercent(uint8_t percent) {
  if (percent > 100) percent = 100;
  uint32_t duty = (255 * percent) / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LCD_BL_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

void initLCD() {
  // 1. PWM Backlight (5 kHz, 60% duty saves ~15-20 mA)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LCD_BL_PIN, 5000, 8);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(LCD_BL_PIN, 0);
#endif
  setBacklightPercent(60);

  // 2. SPI2 Bus + GDMA (32 KB max per strip on ESP32-S3)
  gpio_set_direction((gpio_num_t)LCD_DC_PIN, GPIO_MODE_OUTPUT);

  spi_bus_config_t buscfg = {};
  buscfg.mosi_io_num     = LCD_MOSI_PIN;
  buscfg.miso_io_num     = -1;
  buscfg.sclk_io_num     = LCD_SCK_PIN;
  buscfg.quadwp_io_num   = -1;
  buscfg.quadhd_io_num   = -1;
  buscfg.max_transfer_sz = 32768;

  spi_device_interface_config_t devcfg = {};
  devcfg.clock_speed_hz = 26.67 * 1000 * 1000;
  devcfg.mode           = 0;
  devcfg.spics_io_num   = LCD_CS_PIN;
  devcfg.queue_size     = 4; // 4 x 60-row strips per frame
  devcfg.pre_cb         = lcd_pre_cb;
  devcfg.post_cb        = lcd_post_cb; //hook to isr

  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi));

// 3. ST7789 Init Sequence (includes VCOM/porch registers to prevent IPS shimmer)
  sendCmd(0x01); delay(150); // Software Reset
  sendCmd(0x11); delay(120); // Sleep Out

  sendCmd(0x3A); uint8_t colmod = 0x55; sendData(&colmod, 1); // 16-bit RGB565
  sendCmd(0x36); uint8_t madctl = 0x00; sendData(&madctl, 1); // Normal orientation

  uint8_t porch[] = { 0x0C, 0x0C, 0x00, 0x33, 0x33 };
  sendCmd(0xB2); sendData(porch, 5);                          // Porch control
  sendCmd(0xB7); uint8_t gctrl = 0x35; sendData(&gctrl, 1);   // Gate control
  sendCmd(0xBB); uint8_t vcoms = 0x19; sendData(&vcoms, 1);   // VCOM voltage (fixes flicker)
  sendCmd(0xC0); uint8_t lcm   = 0x2C; sendData(&lcm, 1);     // LCM control
  sendCmd(0xC2); uint8_t vdv   = 0x01; sendData(&vdv, 1);     // VDV/VRH enable
  sendCmd(0xC3); uint8_t vrhs  = 0x12; sendData(&vrhs, 1);    // VRH set
  sendCmd(0xC4); uint8_t vdvs  = 0x20; sendData(&vdvs, 1);    // VDV set
  sendCmd(0xC6); uint8_t fr    = 0x0F; sendData(&fr, 1);      // 60 Hz normal refresh
  uint8_t pwr[] = { 0xA4, 0xA1 };
  sendCmd(0xD0); sendData(pwr, 2);                            // Power control 1

  sendCmd(0x21); // Inversion ON (IPS panel)

  uint8_t win[] = { 0x00, 0x00, 0x00, 239 };
  sendCmd(0x2A); sendData(win, 4);
  sendCmd(0x2B); sendData(win, 4);
  sendCmd(0x29); delay(20);  // Display ON

  // 4. Allocate 1x 115.2 KB Internal SRAM Framebuffer (64-byte aligned)
  frameBuffer = (uint16_t*)heap_caps_aligned_alloc(
      64, 240 * 240 * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  if (!frameBuffer) {
    Serial.println("FATAL: Failed to allocate SRAM framebuffer!");
    while (true) delay(1000);
  }

  sprite.setColorDepth(16);
  sprite.setSwapBytes(true); // Store pixels in SPI big-endian byte order
  sprite.setBuffer(frameBuffer, 240, 240, 16);
}

//-----------------------------
//  3D PROJECTION & CLIPPING HELPERS
//-----------------------------
struct Vec3 {
  float x, y, z; // Camera space: x = forward depth, y = right, z = down
};

constexpr float CAM_FOCAL_LEN  = 160.0f; // ~74 deg horizontal FOV
constexpr float CAM_NEAR_PLANE = 1.0f;   // Clip anything closer than 1.0 unit
constexpr float GROUND_ALT     = 10.0f;  // Camera height above ground plane
constexpr float GROUND_EXTENT  = 100.0f; // Half-width of ground patch (keeps coords < int16 max)

// Rotates a World vector (North, East, Down) into Body/Camera space using conjugate of q
Vec3 worldToCamera(const float q[4], float wx, float wy, float wz) {
  float w =  q[0];
  float x = -q[1];
  float y = -q[2];
  float z = -q[3];

  float tx = 2.0f * (y * wz - z * wy);
  float ty = 2.0f * (z * wx - x * wz);
  float tz = 2.0f * (x * wy - y * wx);

  return {
    wx + w * tx + (y * tz - z * ty),
    wy + w * ty + (z * tx - x * tz),
    wz + w * tz + (x * ty - y * tx)
  };
}

// Clips a 4-corner 3D quad against x >= CAM_NEAR_PLANE (returns 0 to 5 vertices)
int clipQuadNear(const Vec3 in[4], Vec3 out[6]) {
  int outCount = 0;
  for (int i = 0; i < 4; i++) {
    const Vec3& curr = in[i];
    const Vec3& prev = in[(i + 3) % 4];
    bool currIn = (curr.x >= CAM_NEAR_PLANE);
    bool prevIn = (prev.x >= CAM_NEAR_PLANE);

    if (currIn != prevIn) {
      float t = (CAM_NEAR_PLANE - prev.x) / (curr.x - prev.x);
      out[outCount++] = {
        CAM_NEAR_PLANE,
        prev.y + t * (curr.y - prev.y),
        prev.z + t * (curr.z - prev.z)
      };
    }
    if (currIn) {
      out[outCount++] = curr;
    }
  }
  return outCount;
}

// Clips and draws a single 3D line segment onto the sprite
void drawLine3D(const float q[4], float x0, float y0, float z0,
                float x1, float y1, float z1, uint16_t color) {
  Vec3 a = worldToCamera(q, x0, y0, z0);
  Vec3 b = worldToCamera(q, x1, y1, z1);

  bool aIn = (a.x >= CAM_NEAR_PLANE);
  bool bIn = (b.x >= CAM_NEAR_PLANE);
  if (!aIn && !bIn) return; // Completely behind camera

  if (!aIn) {
    float t = (CAM_NEAR_PLANE - a.x) / (b.x - a.x);
    a = { CAM_NEAR_PLANE, a.y + t * (b.y - a.y), a.z + t * (b.z - a.z) };
  } else if (!bIn) {
    float t = (CAM_NEAR_PLANE - b.x) / (a.x - b.x);
    b = { CAM_NEAR_PLANE, b.y + t * (a.y - b.y), b.z + t * (a.z - b.z) };
  }

  int sx0 = (int)(120.0f + CAM_FOCAL_LEN * (a.y / a.x));
  int sy0 = (int)(120.0f + CAM_FOCAL_LEN * (a.z / a.x));
  int sx1 = (int)(120.0f + CAM_FOCAL_LEN * (b.y / b.x));
  int sy1 = (int)(120.0f + CAM_FOCAL_LEN * (b.z / b.x));
  sprite.drawLine(sx0, sy0, sx1, sy1, color);
}

//-----------------------------
//  DRAWING LOGIC (3D Perspective Mode)
//-----------------------------
void draw_to_ram(const AttitudeData& attitude) {
  if (attitude.isCalibrating) {
    sprite.fillSprite(TFT_BLACK);
    sprite.setTextColor(TFT_YELLOW);
    sprite.setTextSize(2);
    sprite.setCursor(36, 110);
    sprite.print("CALIBRATING...");
    return;
  }

  const uint16_t SKY_COLOR    = sprite.color565(55, 135, 220);
  const uint16_t GROUND_COLOR = sprite.color565(125, 75, 35);
  const uint16_t GRID_COLOR   = sprite.color565(165, 110, 60);

  sprite.fillSprite(SKY_COLOR);

  // 1. Transform & clip the 3D ground plane quad (Z = +GROUND_ALT)
  Vec3 groundWorld[4] = {
    worldToCamera(attitude.q, -GROUND_EXTENT, -GROUND_EXTENT, GROUND_ALT),
    worldToCamera(attitude.q,  GROUND_EXTENT, -GROUND_EXTENT, GROUND_ALT),
    worldToCamera(attitude.q,  GROUND_EXTENT,  GROUND_EXTENT, GROUND_ALT),
    worldToCamera(attitude.q, -GROUND_EXTENT,  GROUND_EXTENT, GROUND_ALT)
  };

  Vec3 clipped[6];
  int numVerts = clipQuadNear(groundWorld, clipped);

  if (numVerts >= 3) {
    int px[6], py[6];
    for (int i = 0; i < numVerts; i++) {
      px[i] = (int)(120.0f + CAM_FOCAL_LEN * (clipped[i].y / clipped[i].x));
      py[i] = (int)(120.0f + CAM_FOCAL_LEN * (clipped[i].z / clipped[i].x));
    }
    // Fill ground polygon as a triangle fan
    for (int i = 1; i < numVerts - 1; i++) {
      sprite.fillTriangle(px[0], py[0], px[i], py[i], px[i + 1], py[i + 1], GROUND_COLOR);
    }
  }

  // 2. Draw 3D perspective ground grid lines every 25 units
  for (float d = -GROUND_EXTENT; d <= GROUND_EXTENT; d += 25.0f) {
    drawLine3D(attitude.q, d, -GROUND_EXTENT, GROUND_ALT, d, GROUND_EXTENT, GROUND_ALT, GRID_COLOR);
    drawLine3D(attitude.q, -GROUND_EXTENT, d, GROUND_ALT, GROUND_EXTENT, d, GROUND_ALT, GRID_COLOR);
  }

  // 3. Draw crisp 3D horizon boundary (at Z = 0, far distance = 100 units)
  drawLine3D(attitude.q,  100.0f, -100.0f, 0.0f,  100.0f,  100.0f, 0.0f, TFT_WHITE);
  drawLine3D(attitude.q,  100.0f,  100.0f, 0.0f, -100.0f,  100.0f, 0.0f, TFT_WHITE);
  drawLine3D(attitude.q, -100.0f,  100.0f, 0.0f, -100.0f, -100.0f, 0.0f, TFT_WHITE);
  drawLine3D(attitude.q, -100.0f, -100.0f, 0.0f,  100.0f, -100.0f, 0.0f, TFT_WHITE);

  // 4. Fixed aircraft reference reticle
  sprite.drawFastHLine(90, 120, 22, TFT_YELLOW);
  sprite.drawFastHLine(128, 120, 22, TFT_YELLOW);
  sprite.fillCircle(120, 120, 3, TFT_YELLOW);

  // 5. Numeric R / P / Y degree readout
  char buf[32];
  snprintf(buf, sizeof(buf), "R:%4.0f P:%4.0f Y:%4.0f",
           attitude.roll * 57.2958f,
           attitude.pitch * 57.2958f,
           attitude.yaw * 57.2958f);
  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(2);
  sprite.setCursor(6, 8);
  sprite.print(buf);
}

//-----------------------------
//   ISR
//-----------------------------

void ARDUINO_ISR_ATTR buttonISR() {
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  
  // Give the semaphore to wake up the Button Task
  xSemaphoreGiveFromISR(buttonSemaphore, &xHigherPriorityTaskWoken);
  
  // If waking the Button Task requires a context switch, do it immediately
  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

//-----------------------------
//  SYSTEM SETUP
//-----------------------------

void setup() {
  Serial.begin(115200);
  delay(300);

  // 1. Initialize RTOS Primitives before any hardware interrupts
  rawSensorQueue   = xQueueCreate(4, sizeof(RawImuData));
  sensorMailbox    = xQueueCreate(1, sizeof(AttitudeData));
  commandQueue     = xQueueCreate(5, sizeof(SystemCommand));
  buttonSemaphore  = xSemaphoreCreateBinary();
  dmaDoneSemaphore = xSemaphoreCreateBinary();

  // 2. Init I2C (400 kHz Fast Mode) & MPU-6050
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_FREQUENCY);

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found — run the I2C scanner first.");
    while (true) delay(1000);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // 3. Init ST7789 SPI2 DMA & SRAM Framebuffer
  initLCD();

  // 4. Button Interrupt
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, CHANGE);

  // 5. Launch Tasks (verify all primitives succeeded)
  if (rawSensorQueue && sensorMailbox && commandQueue && buttonSemaphore && dmaDoneSemaphore) {
    xTaskCreatePinnedToCore(sensorTask,    "Sensor",    3072, NULL, 3, NULL, 1);
    xTaskCreatePinnedToCore(calculateTask, "Calculate", 4096, NULL, 3, NULL, 1);
    xTaskCreatePinnedToCore(buttonTask,    "Button",    2048, NULL, 2, NULL, 1);
    xTaskCreatePinnedToCore(displayTask,   "Display",   4096, NULL, 1, NULL, 1);
  }

  Serial.printf("Free Internal SRAM: %u KB\n", ESP.getFreeHeap() / 1024);
  Serial.printf("Largest Contiguous SRAM Block: %u KB\n",
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024);
}

  void loop() {
  vTaskDelete(NULL); // deletes the default Arduino loop task to save RAM
}

//-----------------------------
//    SENSOR TASK
//-----------------------------

void sensorTask(void *pvParameters) {
  sensors_event_t a, g, temp;
  RawImuData raw;
  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    mpu.getEvent(&a, &g, &temp);

    raw.ax = a.acceleration.x;
    raw.ay = a.acceleration.y;
    raw.az = a.acceleration.z;
    raw.gx = g.gyro.x;
    raw.gy = g.gyro.y;
    raw.gz = g.gyro.z;

    xQueueSend(rawSensorQueue, &raw, 0);
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10)); // Strict 100 Hz
  }
}

//-----------------------------
//  Calculate task helper functions
//-----------------------------

// Multiplies two quaternions: out = a * b
void quatMultiply(const float a[4], const float b[4], float out[4]) {
  out[0] = a[0]*b[0] - a[1]*b[1] - a[2]*b[2] - a[3]*b[3];
  out[1] = a[0]*b[1] + a[1]*b[0] + a[2]*b[3] - a[3]*b[2];
  out[2] = a[0]*b[2] - a[1]*b[3] + a[2]*b[0] + a[3]*b[1];
  out[3] = a[0]*b[3] + a[1]*b[2] - a[2]*b[1] + a[3]*b[0];
}

// Builds a quaternion from roll, pitch, yaw (radians)
void eulerToQuat(float roll, float pitch, float yaw, float q[4]) {
  float cr = cosf(roll * 0.5f),  sr = sinf(roll * 0.5f);
  float cp = cosf(pitch * 0.5f), sp = sinf(pitch * 0.5f);
  float cy = cosf(yaw * 0.5f),   sy = sinf(yaw * 0.5f);

  q[0] = cr * cp * cy + sr * sp * sy;
  q[1] = sr * cp * cy - cr * sp * sy;
  q[2] = cr * sp * cy + sr * cp * sy;
  q[3] = cr * cp * sy - sr * sp * cy;
}


//-----------------------------
//    CALCULATE TASK (Consumer/Producer: Event-Driven 3D Fusion)
//-----------------------------
void calculateTask(void *pvParameters) {
  AttitudeData currentAttitude = {};
  currentAttitude.q[0] = 1.0f;

  float q[4]          = { 1.0f, 0.0f, 0.0f, 0.0f };
  float qCalOffset[4] = { 1.0f, 0.0f, 0.0f, 0.0f };

  float gyro_x_bias = 0.0f, gyro_y_bias = 0.0f, gyro_z_bias = 0.0f;
  constexpr float dt = 0.01f;
  constexpr float Kp = 1.5f;

  // Calibration state machine (counts down 100 incoming packets = 1.0 s)
  constexpr int CAL_TARGET_SAMPLES = 100;
  int calSamplesLeft = 0;
  float sum_ax = 0.0f, sum_ay = 0.0f, sum_az = 0.0f;
  float sum_gx = 0.0f, sum_gy = 0.0f, sum_gz = 0.0f;

  RawImuData raw;
  SystemCommand cmd;

  for (;;) {
    // 1. Sleep until sensorTask pushes a new raw sample (0% CPU while waiting)
    if (xQueueReceive(rawSensorQueue, &raw, portMAX_DELAY) == pdTRUE) {

      // 2. Check if buttonTask requested calibration
      if (xQueueReceive(commandQueue, &cmd, 0) == pdTRUE && cmd == CMD_CALIBRATE) {
        calSamplesLeft = CAL_TARGET_SAMPLES;
        sum_ax = sum_ay = sum_az = 0.0f;
        sum_gx = sum_gy = sum_gz = 0.0f;

        currentAttitude.isCalibrating = true;
        xQueueOverwrite(sensorMailbox, &currentAttitude);
      }

      // 3. If calibrating, accumulate incoming 100 Hz packets without blocking I2C
      if (calSamplesLeft > 0) {
        sum_ax += raw.ax; sum_ay += raw.ay; sum_az += raw.az;
        sum_gx += raw.gx; sum_gy += raw.gy; sum_gz += raw.gz;
        calSamplesLeft--;

        if (calSamplesLeft == 0) {
          gyro_x_bias = sum_gx / CAL_TARGET_SAMPLES;
          gyro_y_bias = sum_gy / CAL_TARGET_SAMPLES;
          gyro_z_bias = sum_gz / CAL_TARGET_SAMPLES;

          float restRoll  = atan2f(sum_ay, sum_az);
          float restPitch = atan2f(-sum_ax, sqrtf(sum_ay * sum_ay + sum_az * sum_az));
          eulerToQuat(restRoll, restPitch, 0.0f, q);

          qCalOffset[0] =  q[0];
          qCalOffset[1] = -q[1];
          qCalOffset[2] = -q[2];
          qCalOffset[3] = -q[3];

          currentAttitude.isCalibrating = false;
        }
        continue; // Wait for next raw packet
      }

      // 4. Run 3D Quaternion Attitude Filter & time it
      int64_t tStart = esp_timer_get_time();

      float gx = raw.gx - gyro_x_bias;
      float gy = raw.gy - gyro_y_bias;
      float gz = raw.gz - gyro_z_bias;

      float ax = raw.ax, ay = raw.ay, az = raw.az;
      float normA = sqrtf(ax * ax + ay * ay + az * az);
      if (normA > 0.1f) {
        float invNorm = 1.0f / normA;
        ax *= invNorm; ay *= invNorm; az *= invNorm;

        float vx = 2.0f * (q[1]*q[3] - q[0]*q[2]);
        float vy = 2.0f * (q[0]*q[1] + q[2]*q[3]);
        float vz = q[0]*q[0] - q[1]*q[1] - q[2]*q[2] + q[3]*q[3];

        gx += Kp * (ay * vz - az * vy);
        gy += Kp * (az * vx - ax * vz);
        gz += Kp * (ax * vy - ay * vx);
      }

      float q0 = q[0], q1 = q[1], q2 = q[2], q3 = q[3];
      q[0] += 0.5f * (-q1 * gx - q2 * gy - q3 * gz) * dt;
      q[1] += 0.5f * ( q0 * gx + q2 * gz - q3 * gy) * dt;
      q[2] += 0.5f * ( q0 * gy - q1 * gz + q3 * gx) * dt;
      q[3] += 0.5f * ( q0 * gz + q1 * gy - q2 * gx) * dt;

      float invQ = 1.0f / sqrtf(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
      q[0] *= invQ; q[1] *= invQ; q[2] *= invQ; q[3] *= invQ;

      float qRel[4];
      quatMultiply(qCalOffset, q, qRel);
      memcpy(currentAttitude.q, qRel, sizeof(qRel));

      currentAttitude.roll  = atan2f(2.0f * (qRel[0]*qRel[1] + qRel[2]*qRel[3]),
                                     1.0f - 2.0f * (qRel[1]*qRel[1] + qRel[2]*qRel[2]));
      float sinP = 2.0f * (qRel[0]*qRel[2] - qRel[3]*qRel[1]);
      if (sinP >  1.0f) sinP =  1.0f;
      if (sinP < -1.0f) sinP = -1.0f;
      currentAttitude.pitch = asinf(sinP);
      currentAttitude.yaw   = atan2f(2.0f * (qRel[0]*qRel[3] + qRel[1]*qRel[2]),
                                     1.0f - 2.0f * (qRel[2]*qRel[2] + qRel[3]*qRel[3]));

      currentAttitude.mathTimeUs = (uint32_t)(esp_timer_get_time() - tStart);

      // 5. Publish latest attitude to displayTask
      xQueueOverwrite(sensorMailbox, &currentAttitude);
    }
  }
}

//-----------------------------
//    DISPLAY TASK
//-----------------------------

void displayTask(void *pvParameters) {
  AttitudeData displayData = { 0.0f, 0.0f, false };

  const int CHUNKS         = 4;
  const int ROWS_PER_CHUNK = 60;
  const size_t CHUNK_BYTES = 240 * ROWS_PER_CHUNK * 2; // 28,800 bytes (< 32 KB limit)

  // Pre-build the 4 SPI DMA strip descriptors once
  spi_transaction_t trans[DMA_CHUNKS] = {};
  for (int c = 0; c < CHUNKS; c++) {
    trans[c].length    = CHUNK_BYTES * 8;
    trans[c].tx_buffer = frameBuffer + (c * 240 * ROWS_PER_CHUNK);
    // Strips 0..2 = Data (0x01); Strip 3 = Data + Last-Strip ISR flag (0x03)
    trans[c].user      = (c == CHUNKS - 1) ? (void*)0x03 : (void*)0x01;
  }

  // Wait for the first valid reading from sensorTask
  xQueueReceive(sensorMailbox, &displayData, portMAX_DELAY);

  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    // 1. Grab latest attitude if available (0 wait so 30 FPS cadence stays exact)
    xQueueReceive(sensorMailbox, &displayData, 0);

    // 2. Render frame into internal SRAM (~1.32 ms)
    draw_to_ram(displayData);

    // 3. Reset LCD cursor to (0,0) and queue all 4 DMA strips (~0.06 ms)
    sendCmd(0x2C);
    for (int c = 0; c < CHUNKS; c++) {
      ESP_ERROR_CHECK(spi_device_queue_trans(spi, &trans[c], portMAX_DELAY));
    }

    // 4. Sleep until Strip 4's ISR gives dmaDoneSemaphore (~23.04 ms, 0% CPU)
    xSemaphoreTake(dmaDoneSemaphore, portMAX_DELAY);

    // 5. Recycle the 4 finished transaction slots from ESP-IDF's internal queue
    for (int c = 0; c < CHUNKS; c++) {
      spi_transaction_t *rtrans;
      ESP_ERROR_CHECK(spi_device_get_trans_result(spi, &rtrans, 0));
    }

    // 6. Sleep remaining ~8.9 ms to lock refresh rate at 30 FPS (33 ms period)
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(33));
  }
}

//-----------------------------
//    BUTTON TASK
//-----------------------------

void buttonTask(void *pvParameters) {
  uint32_t pressStartTime = 0;
  bool isTrackingPress = false;

  for (;;) {
    // 1. Sleep until ISR sends semaphore
    if (xSemaphoreTake(buttonSemaphore, portMAX_DELAY) == pdTRUE) {

      // 2. Wait 20ms to let the physical button spring stop bouncing (Debounce)
      vTaskDelay(pdMS_TO_TICKS(20));

      // 3. Read the stable state of the pin
      bool isPressed = (digitalRead(BUTTON_PIN) == LOW);

      // 4. Handle the logic
      if (isPressed && !isTrackingPress) {
        pressStartTime = millis();
        isTrackingPress = true;
      } 
      else if (!isPressed && isTrackingPress) {
        // Button was just released
        isTrackingPress = false;

        // Evaluate button press time
        if ((millis() - pressStartTime) >= 1000) {
          SystemCommand cmd = CMD_CALIBRATE;
          xQueueSend(commandQueue, &cmd, 0); 
        }
      }

      // Clear out any extra semaphores that piled up during the 20ms bounce
      xQueueReset(buttonSemaphore); 
    }
  }
}