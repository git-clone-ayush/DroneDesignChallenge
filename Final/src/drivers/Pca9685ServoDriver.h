#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

class Pca9685ServoDriver {
public:
  bool begin(uint8_t i2cAddr = 0x40, uint16_t freqHz = 50) {
    pwm_ = Adafruit_PWMServoDriver(i2cAddr);
    if (!pwm_.begin()) return false;
    pwm_.setPWMFreq(freqHz);
    delay(5);
    return true;
  }

  // SG90 typical range: ~500us to ~2400us (can tune)
  void setPulseRangeUs(uint16_t minUs, uint16_t maxUs) {
    minUs_ = minUs;
    maxUs_ = maxUs;
  }

  void writeAngle(uint8_t channel, int angle) {
    angle = constrain(angle, 0, 180);
    uint16_t us = map(angle, 0, 180, (int)minUs_, (int)maxUs_);
    setPulseUs(channel, us);
  }

  void setPulseUs(uint8_t channel, uint16_t us) {
    // PCA9685 is 12-bit: 0..4095 over 20ms period at 50Hz
    // ticks = us * 4096 / period_us, period_us = 1e6 / freq
    // We'll compute using current freq; Adafruit lib doesn't expose it directly,
    // so we assume 50Hz (20,000us) since we set it fixed.
    constexpr uint32_t periodUs = 20000; // for 50Hz
    uint16_t ticks = (uint16_t)((uint32_t)us * 4096UL / periodUs);
    ticks = constrain(ticks, (uint16_t)0, (uint16_t)4095);
    pwm_.setPWM(channel, 0, ticks);
  }

private:
  Adafruit_PWMServoDriver pwm_;
  uint16_t minUs_ = 500;
  uint16_t maxUs_ = 2400;
};
