#pragma once
#include <Arduino.h>

#include "../config/BuildConfig.h"
#include "../services/EventBus.h"
#include "TaskBase.h"

class ArmTask;
class ArmManagerTask;

class WebTask : public TaskBase {
public:
  WebTask(EventBus& bus, ArmTask& armTask, ArmManagerTask& mgr);

  void begin() override;
  void update(uint32_t nowMs) override;

private:
  EventBus& bus_;
  ArmTask& armTask_;
  ArmManagerTask& mgr_;

private:
  void setupRoutes_();
  String buildStatusJson_() const;
};
