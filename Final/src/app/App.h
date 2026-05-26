#pragma once
#include <Arduino.h>

#include "../services/EventBus.h"
#include "../tasks/TaskBase.h"
#include "../tasks/ArmTask.h"
#include "../tasks/ArmManagerTask.h"
#include "../tasks/DebugTask.h"
#include "../tasks/SerialCommandTask.h"
#include "../tasks/UdpTask.h"
#include "../tasks/WebTask.h"

class App {
public:
  App();
  void begin();
  void update();

  EventBus& bus() { return bus_; }

private:
  EventBus bus_;

  ArmTask armTask_;
  ArmManagerTask armMgr_;
  DebugTask debugTask_;
  SerialCommandTask serialCmd_;
  UdpTask udpTask_;
  WebTask webTask_;

  static constexpr size_t MAX_TASKS = 10;
  TaskBase* tasks_[MAX_TASKS];
  size_t taskCount_ = 0;

  void addTask(TaskBase& t);
};
