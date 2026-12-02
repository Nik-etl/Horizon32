#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>
#include <DisplayConfig.h>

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

LGFX lcd;
LGFX_Sprite sprite(&lcd);

constexpr uint8_t SDA_PIN = 8; //blue
constexpr uint8_t SCL_PIN = 9; //yellow
constexpr uint8_t BUTTON_PIN = 42;
constexpr unsigned long I2C_FREQUENCY = 400000; //I2C configured to 400KHz (Fast mode)

// --- FreeRTOS Handles ---
QueueHandle_t sensorMailbox;
QueueHandle_t commandQueue;
SemaphoreHandle_t buttonSemaphore; 

// --- Data Structures ---
struct AttitudeData {
  float pitch; //  rads (for now)
  float roll;  //  rads (for now)
  bool isCalibrating; //could use enum SystemState 
};

enum SystemCommand { CMD_NONE, CMD_CALIBRATE };

bool firstFrame = true; // send full buffer flag

// --- Task Prototypes ---
void sensorTask(void *pvParameters);
void displayTask(void *pvParameters);
void buttonTask(void *pvParameters);

// filter stuff
// const int NUM_SAMPLES = 10; 
// const int NUM_AXES = 3;

// constexpr uint8_t MPU_address = 0x68;
// constexpr uint8_t OLED_address = 0x3c;

//-----------------------------
//  DRAWING LOGIC (Graphics Mode)
//-----------------------------
// TODO: implement edge handling
void draw_to_ram(const AttitudeData& attitude) {
  ;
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
  
  // 1. Init I2C Hardware
  Wire.begin(SDA_PIN, SCL_PIN); 

    Serial.printf("PSRAM size: %u bytes\n", ESP.getPsramSize());

  if (!mpu.begin()) {
    Serial.println("MPU-6050 not found — run the I2C scanner first.");
    while (true) delay(1000);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G); 
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);      
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);   

  // 2. Initialize RTOS Primitives
  sensorMailbox = xQueueCreate(1, sizeof(AttitudeData)); // Length 1 for latest data only
  commandQueue = xQueueCreate(5, sizeof(SystemCommand)); // Queue for button presses
  buttonSemaphore = xSemaphoreCreateBinary();
  
  // Interrupt initialization
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, CHANGE);

  // 3. Launch Tasks
  if (sensorMailbox != NULL && commandQueue != NULL) { //TODO: PDPASS CONDITIONAL
    // xTaskCreate(Function, Name, Stack Size, Params, Priority, Handle)
    // priority: 3 highest, 1 lowest
    xTaskCreatePinnedToCore(sensorTask,  "Sensor",  4096, NULL, 3, NULL, 1); 
    xTaskCreatePinnedToCore(buttonTask,  "Button",  2048, NULL, 2, NULL, 1); 
    xTaskCreatePinnedToCore(displayTask, "Display", 4096, NULL, 1, NULL, 1); 
  }
  Serial.printf("Free Internal SRAM: %u KB\n", ESP.getFreeHeap() / 1024);
  Serial.printf("Largest Contiguous SRAM Block: %u KB\n",
              heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024);
  Serial.printf("Free PSRAM: %u KB\n", ESP.getFreePsram() / 1024);
}

  void loop() {
  vTaskDelete(NULL); // deletes the default Arduino loop task to save RAM
}

//-----------------------------
//    SENSOR TASK
//-----------------------------

void sensorTask(void *pvParameters) {
  AttitudeData currentAttitude; 
  currentAttitude.isCalibrating = false;

  // --- Filter & Calibration Variables ---
  float gyro_pitch = 0.0; 
  float gyro_roll = 0.0;  
  float pitch_bias = 0.0; 
  float roll_bias = 0.0;  
  const float dt = 0.01;    
  const float alpha = 0.98;

  sensors_event_t a, g, temp; 
  SystemCommand cmd;

  TickType_t xLastWakeTime = xTaskGetTickCount(); 

  for (;;) {
    if (xQueueReceive(commandQueue, &cmd, 0) == pdTRUE) {
      if (cmd == CMD_CALIBRATE){
        // Step A: Tell the display we are starting calibration
        currentAttitude.isCalibrating = true;
        xQueueOverwrite(sensorMailbox, &currentAttitude);

        float sum_pitch = 0.0;
        float sum_roll = 0.0;
        const int num_samples = 100;

        // Step B: Take 100 readings (at 100hz = 1 second)
        for (int i = 0; i < num_samples;i++){
          mpu.getEvent(&a, &g, &temp);
          
          float sample_roll = atan2(a.acceleration.y, a.acceleration.z);
          float sample_pitch = atan2(-a.acceleration.x, 
            sqrt(a.acceleration.y * a.acceleration.y + 
              a.acceleration.z * a.acceleration.z));
              
              sum_roll += sample_roll;
              sum_pitch += sample_pitch;

        vTaskDelay(pdMS_TO_TICKS(10)); // Wait 10ms before next sample
        }
        
        // Average biases calculation
        pitch_bias = sum_pitch / num_samples;
        roll_bias = sum_roll / num_samples;

        // Reset running filter angles
        gyro_pitch = 0.0;
        gyro_roll = 0.0;

        // Step C: Calibration done, resume normal operation
        currentAttitude.isCalibrating = false;
      }
    }

    // 1. Read the raw data
    mpu.getEvent(&a, &g, &temp);

    // 2. THE ATTITUDE FILTER (Physics Math)

    float accel_roll = atan2(a.acceleration.y, a.acceleration.z) - roll_bias;
    float accel_pitch = atan2(-a.acceleration.x, 
                        sqrt(a.acceleration.y * a.acceleration.y + 
                             a.acceleration.z * a.acceleration.z)) - pitch_bias;

    // Gyroscope (integration, time slice/dt = 0.01s)
    gyro_roll = gyro_roll + (g.gyro.x * dt);
    gyro_pitch = gyro_pitch + (g.gyro.y * dt);

    // Gyro makes up 98% of new angle 
    gyro_roll = (alpha * gyro_roll) + ((1.0 - alpha) * accel_roll);
    gyro_pitch = (alpha * gyro_pitch) + ((1.0 - alpha) * accel_pitch);

    currentAttitude.roll = gyro_roll;
    currentAttitude.pitch = gyro_pitch;

    // 3. Send the computed angles to the display
    xQueueOverwrite(sensorMailbox, &currentAttitude);
    // waits exactly 10ms to ensure it meets 100Hz deadline
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10)); // 100Hz 
  }
}

//-----------------------------
//    DISPLAY TASK
//-----------------------------

void displayTask(void *pvParameters) {
  AttitudeData displayData;
  Serial.println("Display Task started.");

  xQueueReceive(sensorMailbox, &displayData, portMAX_DELAY);
  
  // Draw it to the ESP32 RAM
  draw_to_ram(displayData);

  // ==========================================
  // 2. MAIN LOOP 
  // ==========================================
  for (;;) {
    // Wait up to 100ms for fresh data
    if (xQueueReceive(sensorMailbox, &displayData, pdMS_TO_TICKS(100)) == pdTRUE) {

      
      Serial.printf("Pitch: %.1f | Roll: %.1f\n", displayData.pitch, displayData.roll);
      

    } else {
      Serial.println("Display Task: Mailbox is empty! Sensor Task is not sending data.");
    }
    
    // Sleep to maintain ~20Hz refresh rate (50ms total per frame)
    vTaskDelay(pdMS_TO_TICKS(30)); 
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