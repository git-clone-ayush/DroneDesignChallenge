#pragma once
#include <Arduino.h>

#include "../config/BuildConfig.h"
#include "../services/EventBus.h"
#include "TaskBase.h"

class ArmManagerTask : public TaskBase {
public:
  explicit ArmManagerTask(EventBus& bus);

  void begin() override;
  void update(uint32_t nowMs) override;

  void setDropIntervalMs(uint32_t ms);

public:
  uint32_t getDropIntervalMs() const { return dropIntervalMs_; }
  bool isDropInProgress() const { return dropInProgress_; }
  int getActiveArm() const { return activeArm_; }
  int getLastUsedArm() const { return lastUsedArm_; }
  uint32_t getNextDropAtMs() const { return nextDropAtMs_; }


private:
  EventBus& bus_;

  bool jammed_[ARM_COUNT] = {false};
  bool dropInProgress_ = false;
  int activeArm_ = -1;
  int lastUsedArm_ = -1;

  uint32_t dropIntervalMs_ = 2000;
  uint32_t nextDropAtMs_ = 0;

private:
  void onEvent(const Event& e);
  int chooseNextArm() const;
};
