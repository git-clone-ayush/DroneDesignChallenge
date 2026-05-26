#pragma once
#include <Arduino.h>

#include "../config/BuildConfig.h"
#include "../services/EventBus.h"
#include "TaskBase.h"

class ArmTask;
class ArmManagerTask;

class DebugTask : public TaskBase {
public:
  DebugTask(EventBus& bus, ArmTask& armTask, ArmManagerTask& mgr);

  void begin() override;
  void update(uint32_t nowMs) override;

  void setPeriodMs(uint32_t ms) { periodMs_ = ms; }

private:
  EventBus& bus_;
  ArmTask& armTask_;
  ArmManagerTask& mgr_;

  uint32_t periodMs_ = 500;   // print twice a second
  uint32_t lastPrintMs_ = 0;

  bool enabled_ = true;

private:
  void onEvent(const Event& e);
  void printHeader_();
  void printArms_(uint32_t nowMs);
  void printManager_(uint32_t nowMs);
};
