#pragma once

#include <cstdint>

struct RawImuData {
  float ax, ay, az; // m/s^2
  float gx, gy, gz; // rad/s
};

struct AttitudeData {
  float    pitch;         // rads
  float    roll;          // rads
  float    yaw;           // rads (relative heading)
  float    q[4];          // Calibrated 3D orientation quaternion [w, x, y, z]
  uint32_t mathTimeUs;    // Filter execution time in microseconds
  bool     isCalibrating;
};

enum SystemCommand {
  CMD_NONE,
  CMD_CALIBRATE
};