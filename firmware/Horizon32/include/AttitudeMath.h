#pragma once

#include "AttitudeTypes.h"

class AttitudeEstimator {
public:
  AttitudeEstimator();

  void startCalibration();
  bool isCalibrating() const { return calSamplesLeft_ > 0; }

  // Processes one raw IMU packet. Returns true when a new AttitudeData solution is ready.
  bool update(const RawImuData& raw, float dt, AttitudeData& outAttitude);

private:
  static void quatMultiply(const float a[4], const float b[4], float out[4]);
  static void eulerToQuat(float roll, float pitch, float yaw, float q[4]);

  float q_[4];
  float qCalOffset_[4];

  float gyroXBias_;
  float gyroYBias_;
  float gyroZBias_;

  static constexpr float KP_GAIN_            = 1.5f;
  static constexpr int   CAL_TARGET_SAMPLES_ = 100;

  int   calSamplesLeft_;
  float sumAx_, sumAy_, sumAz_;
  float sumGx_, sumGy_, sumGz_;
};