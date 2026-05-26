#pragma once
#include <Arduino.h>

class TaskBase {
public:
  virtual ~TaskBase() = default;
  virtual void begin() = 0;
  virtual void update(uint32_t nowMs) = 0;
};
