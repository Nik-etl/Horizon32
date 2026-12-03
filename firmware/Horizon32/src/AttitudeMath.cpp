#include "AttitudeMath.h"
#include <cmath>
#include <cstring>

AttitudeEstimator::AttitudeEstimator()
    : q_{1.0f, 0.0f, 0.0f, 0.0f},
      qCalOffset_{1.0f, 0.0f, 0.0f, 0.0f},
      gyroXBias_(0.0f),
      gyroYBias_(0.0f),
      gyroZBias_(0.0f),
      calSamplesLeft_(0),
      sumAx_(0.0f),
      sumAy_(0.0f),
      sumAz_(0.0f),
      sumGx_(0.0f),
      sumGy_(0.0f),
      sumGz_(0.0f) {}

void AttitudeEstimator::startCalibration() {
  calSamplesLeft_ = CAL_TARGET_SAMPLES_;
  sumAx_ = sumAy_ = sumAz_ = 0.0f;
  sumGx_ = sumGy_ = sumGz_ = 0.0f;
}

bool AttitudeEstimator::update(const RawImuData& raw, float dt, AttitudeData& outAttitude) {
  // Accumulate 100 samples (1.0 s at 100 Hz) when calibrating
  if (calSamplesLeft_ > 0) {
    sumAx_ += raw.ax;
    sumAy_ += raw.ay;
    sumAz_ += raw.az;
    sumGx_ += raw.gx;
    sumGy_ += raw.gy;
    sumGz_ += raw.gz;
    calSamplesLeft_--;

    if (calSamplesLeft_ == 0) {
      gyroXBias_ = sumGx_ / CAL_TARGET_SAMPLES_;
      gyroYBias_ = sumGy_ / CAL_TARGET_SAMPLES_;
      gyroZBias_ = sumGz_ / CAL_TARGET_SAMPLES_;

      float restRoll  = atan2f(sumAy_, sumAz_);
      float restPitch = atan2f(-sumAx_, sqrtf(sumAy_ * sumAy_ + sumAz_ * sumAz_));
      eulerToQuat(restRoll, restPitch, 0.0f, q_);

      qCalOffset_[0] =  q_[0];
      qCalOffset_[1] = -q_[1];
      qCalOffset_[2] = -q_[2];
      qCalOffset_[3] = -q_[3];

      outAttitude.isCalibrating = false;
    }
    return false;
  }

// Bias-corrected angular rates (rad/s)
  float gx = raw.gx - gyroXBias_;
  float gy = raw.gy - gyroYBias_;
  float gz = raw.gz - gyroZBias_;

  // Clamp stationary yaw noise without shifting gyroZBias_
  constexpr float GYRO_DEADBAND = 0.015f; // ~0.86 deg/s
  if (fabsf(gx) < GYRO_DEADBAND &&
      fabsf(gy) < GYRO_DEADBAND &&
      fabsf(gz) < GYRO_DEADBAND) {
    gz = 0.0f;
  }

  // Gravity feedback (pitch & roll only — never inject accel offset into yaw)
  float ax = raw.ax, ay = raw.ay, az = raw.az;
  float normA = sqrtf(ax * ax + ay * ay + az * az);
  if (normA > 0.1f) {
    float invNorm = 1.0f / normA;
    ax *= invNorm;
    ay *= invNorm;
    az *= invNorm;

    float vx = 2.0f * (q_[1] * q_[3] - q_[0] * q_[2]);
    float vy = 2.0f * (q_[0] * q_[1] + q_[2] * q_[3]);
    float vz = q_[0] * q_[0] - q_[1] * q_[1] - q_[2] * q_[2] + q_[3] * q_[3];

    gx += KP_GAIN_ * (ay * vz - az * vy);
    gy += KP_GAIN_ * (az * vx - ax * vz);
  }

  // Integrate 3D quaternion rate
  float q0 = q_[0], q1 = q_[1], q2 = q_[2], q3 = q_[3];
  q_[0] += 0.5f * (-q1 * gx - q2 * gy - q3 * gz) * dt;
  q_[1] += 0.5f * ( q0 * gx + q2 * gz - q3 * gy) * dt;
  q_[2] += 0.5f * ( q0 * gy - q1 * gz + q3 * gx) * dt;
  q_[3] += 0.5f * ( q0 * gz + q1 * gy - q2 * gx) * dt;

  float invQ = 1.0f / sqrtf(q_[0] * q_[0] + q_[1] * q_[1] + q_[2] * q_[2] + q_[3] * q_[3]);
  q_[0] *= invQ;
  q_[1] *= invQ;
  q_[2] *= invQ;
  q_[3] *= invQ;

  // Apply calibration offset so resting pose = (0, 0, 0)
  float qRel[4];
  quatMultiply(qCalOffset_, q_, qRel);
  std::memcpy(outAttitude.q, qRel, sizeof(qRel));

  outAttitude.roll = atan2f(2.0f * (qRel[0] * qRel[1] + qRel[2] * qRel[3]),
                            1.0f - 2.0f * (qRel[1] * qRel[1] + qRel[2] * qRel[2]));

  float sinP = 2.0f * (qRel[0] * qRel[2] - qRel[3] * qRel[1]);
  if (sinP >  1.0f) sinP =  1.0f;
  if (sinP < -1.0f) sinP = -1.0f;
  outAttitude.pitch = asinf(sinP);

  outAttitude.yaw = atan2f(2.0f * (qRel[0] * qRel[3] + qRel[1] * qRel[2]),
                           1.0f - 2.0f * (qRel[2] * qRel[2] + qRel[3] * qRel[3]));

  outAttitude.isCalibrating = false;
  return true;
}

void AttitudeEstimator::quatMultiply(const float a[4], const float b[4], float out[4]) {
  out[0] = a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3];
  out[1] = a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2];
  out[2] = a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1];
  out[3] = a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0];
}

void AttitudeEstimator::eulerToQuat(float roll, float pitch, float yaw, float q[4]) {
  float cr = cosf(roll * 0.5f),  sr = sinf(roll * 0.5f);
  float cp = cosf(pitch * 0.5f), sp = sinf(pitch * 0.5f);
  float cy = cosf(yaw * 0.5f),   sy = sinf(yaw * 0.5f);

  q[0] = cr * cp * cy + sr * sp * sy;
  q[1] = sr * cp * cy - cr * sp * sy;
  q[2] = cr * sp * cy + sr * cp * sy;
  q[3] = cr * cp * sy - sr * sp * cy;
}