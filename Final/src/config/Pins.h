#pragma once
#include <Arduino.h>
#include "../config/BuildConfig.h"

namespace Pins {

  // PCA9685 channels for servos (0..15)
  static constexpr uint8_t ARM_SERVO_ISO_CH[ARM_COUNT] = {
    0, 2, 4, 6, 8, 10
  };

  static constexpr uint8_t ARM_SERVO_DROP_CH[ARM_COUNT] = {
    1, 3, 5, 7, 9, 11
  };

  // IR sensors (ADC1 recommended)
  static constexpr gpio_num_t ARM_IR[ARM_COUNT] = {
    GPIO_NUM_32, GPIO_NUM_33, GPIO_NUM_34, GPIO_NUM_35, GPIO_NUM_26, GPIO_NUM_27
  };

  // Relays
  static constexpr gpio_num_t ARM_RELAY[ARM_COUNT] = {
  GPIO_NUM_16, GPIO_NUM_5, GPIO_NUM_18, GPIO_NUM_19, GPIO_NUM_23, GPIO_NUM_25
};

}

