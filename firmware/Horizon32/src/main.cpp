#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>

#include "Config.h"
#include "AttitudeTypes.h"
#include "AttitudeMath.h"
#include "DisplayDriver.h"
#include "PfdRenderer.h"

/*
  --- TODO ---
  interrupt from switch: 

  - investigate interrupt overlap and priority
    - semaphore timeout needs to be evaluated to stop deadlock while waiting for interrupts: 
        global state variable with single shared interrupt semaphore, separate task for handling sleep, 3rd option sem or conditional based blocking
    - edge case if button pressed and held currently switch interrupt will not accomplish anything because code will be looping through button section 
*/

// --- Hardware & Modules ---
Adafruit_MPU6050  mpu;
DisplayDriver     display;
AttitudeEstimator estimator;

// --- FreeRTOS Handles ---
QueueHandle_t     rawSensorQueue;
QueueHandle_t     sensorMailbox;
QueueHandle_t     commandQueue;
SemaphoreHandle_t buttonSemaphore;
SemaphoreHandle_t sleepSemaphore;

// --- Task Prototypes ---
void sensorTask(void* pvParameters);
void calculateTask(void* pvParameters);
void commandTask(void* pvParameters);
void displayTask(void* pvParameters);

// Interrupt for all button presses, the command task handles press logic. 
void ARDUINO_ISR_ATTR buttonISR() { 
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(buttonSemaphore, &woken);
  portYIELD_FROM_ISR(woken);
}

void ARDUINO_ISR_ATTR sleepISR() { 
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(sleepSemaphore, &woken);
  portYIELD_FROM_ISR(woken);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  // 1. Initialize RTOS primitives before hardware interrupts
  rawSensorQueue  = xQueueCreate(4, sizeof(RawImuData));
  sensorMailbox   = xQueueCreate(1, sizeof(AttitudeData));
  commandQueue    = xQueueCreate(5, sizeof(SystemCommand));
  buttonSemaphore = xSemaphoreCreateBinary();
  sleepSemaphore = xSemaphoreCreateBinary();

  // 2. Init I2C & MPU-6050
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(I2C_FREQUENCY);

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found!");
    while (true) delay(1000);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // 3. Init ST7789 SPI2 DMA & SRAM Framebuffer
  if (!display.init()) {
    Serial.println("FATAL: Display initialization failed!");
    while (true) delay(1000);
  }

  // 4. Interrupts
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, CHANGE);
  
  pinMode(SWITCH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SWITCH_PIN), sleepISR, HIGH);

  // 5. Launch FreeRTOS Tasks
  if (rawSensorQueue && sensorMailbox && commandQueue && buttonSemaphore && sleepSemaphore) {
    xTaskCreatePinnedToCore(sensorTask,    "Sensor",    3072, NULL, 3, NULL, 1);
    xTaskCreatePinnedToCore(calculateTask, "Calculate", 4096, NULL, 3, NULL, 1);
    xTaskCreatePinnedToCore(commandTask,   "Command",   2048, NULL, 2, NULL, 1);
    xTaskCreatePinnedToCore(displayTask,   "Display",   4096, NULL, 1, NULL, 1);
  }

  Serial.printf("Free Internal SRAM: %u KB\n", ESP.getFreeHeap() / 1024);
  Serial.printf("Largest Contiguous SRAM Block: %u KB\n",
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024);
}

void loop() {
  vTaskDelete(NULL);
}

//-----------------------------
//  SENSOR TASK (100 Hz Producer)
//-----------------------------
void sensorTask(void* pvParameters) {
  sensors_event_t a, g, temp;
  RawImuData raw;
  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    mpu.getEvent(&a, &g, &temp);

    // Align board mounting axes with aerospace NED frame
    raw.ax = -a.acceleration.x;
    raw.ay =  a.acceleration.y;
    raw.az =  a.acceleration.z;
    raw.gx =  g.gyro.x;
    raw.gy = -g.gyro.y;
    raw.gz =  -g.gyro.z;

    xQueueSend(rawSensorQueue, &raw, 0);
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10));
  }
}

//-----------------------------
//  CALCULATE TASK (raw data --> Attitude data)
//-----------------------------
void calculateTask(void* pvParameters) {
  AttitudeData currentAttitude = {};
  currentAttitude.q[0] = 1.0f;

  // on startup automatically calibrate
  estimator.startCalibration();
  currentAttitude.isCalibrating = true;
  xQueueOverwrite(sensorMailbox, &currentAttitude);

  constexpr float DT = 0.01f;
  RawImuData raw;
  SystemCommand cmd;

  for (;;) {
    if (xQueueReceive(rawSensorQueue, &raw, portMAX_DELAY) == pdTRUE) {
      if (xQueueReceive(commandQueue, &cmd, 0) == pdTRUE && cmd == CMD_CALIBRATE) {
        estimator.startCalibration();
        currentAttitude.isCalibrating = true;
        xQueueOverwrite(sensorMailbox, &currentAttitude);
      }

      int64_t tStart = esp_timer_get_time();
      bool ready = estimator.update(raw, DT, currentAttitude);
      currentAttitude.mathTimeUs = (uint32_t)(esp_timer_get_time() - tStart);

      if (ready) {
        xQueueOverwrite(sensorMailbox, &currentAttitude);
      }
    }
  }
}

//-----------------------------
//  COMMAND TASK (System Supervisor)
//-----------------------------
void commandTask(void* pvParameters) {
  uint32_t pressStartTime = 0;
  bool isTrackingPress    = false;

  for (;;) {

    // 3rd option..?
    // if (xSemaphoreTake(sleepSemaphore, portMAX_DELAY) == pdTRUE || xSemaphoreTake(buttonSemaphore, portMAX_DELAY) == pdTRUE){
    //   ; 
    // }

    if (xSemaphoreTake(sleepSemaphore, portMAX_DELAY) == pdTRUE) {
        Serial.flush();
        esp_sleep_enable_ext0_wakeup(SWITCH_PIN, LOW);
        vTaskDelay(pdMS_TO_TICKS(20));
        esp_deep_sleep_start();
        while (true) delay(1000);
    }
    
    if (xSemaphoreTake(buttonSemaphore, portMAX_DELAY) == pdTRUE) {
      vTaskDelay(pdMS_TO_TICKS(20)); // Debounce
      bool isPressed = (digitalRead(BUTTON_PIN) == LOW);

      if (isPressed && !isTrackingPress) {
        pressStartTime  = millis();
        isTrackingPress = true;
      } else if (!isPressed && isTrackingPress) {
        isTrackingPress = false;
        if ((millis() - pressStartTime) >= 1000) {
          SystemCommand cmd = CMD_CALIBRATE;
          xQueueSend(commandQueue, &cmd, 0);
        }
      }

      xQueueReset(buttonSemaphore);
    }
  }
}

//-----------------------------
//  DISPLAY TASK (30 FPS PFD + Benchmarks)
//-----------------------------
void displayTask(void* pvParameters) {
  AttitudeData displayData = {};
  displayData.q[0] = 1.0f;

  xQueueReceive(sensorMailbox, &displayData, portMAX_DELAY);

  uint32_t frameCount = 0;
  uint64_t sumDrawUs  = 0;
  uint64_t sumDmaUs   = 0;
  uint64_t sumMathUs  = 0;
  int64_t  lastStatUs = esp_timer_get_time();

  TickType_t xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    xQueueReceive(sensorMailbox, &displayData, 0);

    int64_t tDrawStart = esp_timer_get_time();
    drawPfdFrame(display.getSprite(), displayData);
    uint32_t drawUs = (uint32_t)(esp_timer_get_time() - tDrawStart);

    int64_t tDmaStart = esp_timer_get_time();
    display.flushDMA();
    uint32_t dmaUs = (uint32_t)(esp_timer_get_time() - tDmaStart);

    frameCount++;
    sumDrawUs += drawUs;
    sumDmaUs  += dmaUs;
    sumMathUs += displayData.mathTimeUs;

    int64_t nowUs = esp_timer_get_time();
    if (nowUs - lastStatUs >= 1000000) {
      float elapsedSec = (nowUs - lastStatUs) / 1000000.0f;
      float fps        = frameCount / elapsedSec;
      uint32_t avgMath = (uint32_t)(sumMathUs / frameCount);
      uint32_t avgDraw = (uint32_t)(sumDrawUs / frameCount);
      float avgDmaMs   = (sumDmaUs / (float)frameCount) / 1000.0f;
      float cpuDutyPct = ((avgMath * 100.0f) + (avgDraw * fps)) / 10000.0f;

      Serial.printf("FPS: %.1f | Math: %lu us | Draw: %lu us | DMA: %.1f ms | CPU Active: %.2f%%\n",
                    fps, avgMath, avgDraw, avgDmaMs, cpuDutyPct);

      frameCount = 0;
      sumDrawUs  = 0;
      sumDmaUs   = 0;
      sumMathUs  = 0;
      lastStatUs = nowUs;
    }

    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(33));
  }
}