#include "App.h"
#include "../config/BuildConfig.h"

App::App()
  : armTask_(bus_),
    armMgr_(bus_),
    debugTask_(bus_, armTask_, armMgr_),
    serialCmd_(bus_),
    udpTask_(bus_, armTask_, armMgr_),
    webTask_(bus_, armTask_, armMgr_) {
  addTask(armTask_);
  addTask(armMgr_);
  addTask(debugTask_);
  addTask(serialCmd_);
  addTask(udpTask_);
  addTask(webTask_);
}


void App::addTask(TaskBase& t) {
  if (taskCount_ < MAX_TASKS) tasks_[taskCount_++] = &t;
}

void App::begin() {
  for (size_t i = 0; i < taskCount_; ++i) tasks_[i]->begin();

  // Defaults
  bus_.publish(Event{EventType::SetDropIntervalMs, 2000, 0}); // 2s
  bus_.publish(Event{EventType::SetIrThreshold, -1, 2500});   // all arms
  bus_.publish(Event{EventType::SetServoDelays, 250, 250});   // tune
}

void App::update() {
  uint32_t now = millis();
  for (size_t i = 0; i < taskCount_; ++i) tasks_[i]->update(now);
}
