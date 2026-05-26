#include "ArmManagerTask.h"

ArmManagerTask::ArmManagerTask(EventBus& bus) : bus_(bus) {
  bus_.subscribe([this](const Event& e) { this->onEvent(e); });
}

void ArmManagerTask::begin() {
  nextDropAtMs_ = millis() + dropIntervalMs_;

#if LOG_SERIAL
  Serial.println("ArmManagerTask begin OK");
  Serial.print("Default dropIntervalMs=");
  Serial.println(dropIntervalMs_);
#endif
}

void ArmManagerTask::update(uint32_t nowMs) {
  // Only schedule a new drop if none is in progress
  if (dropInProgress_) return;

  if (nowMs < nextDropAtMs_) return;

  int chosen = chooseNextArm();
  if (chosen < 0) {
    // No available arm this tick -> try again after interval
    nextDropAtMs_ = nowMs + dropIntervalMs_;
#if LOG_SERIAL
    Serial.println("No unjammed arm available at tick");
#endif
    return;
  }

  // Issue drop request
  activeArm_ = chosen;
  dropInProgress_ = true;
  lastUsedArm_ = chosen;

#if LOG_SERIAL
  Serial.print("Scheduling drop on arm ");
  Serial.println(chosen);
#endif

  bus_.publish(Event{EventType::DropRequest, chosen, 0});
}

void ArmManagerTask::setDropIntervalMs(uint32_t ms) {
  if (ms < DROP_INTERVAL_MIN_MS) ms = DROP_INTERVAL_MIN_MS;
  if (ms > DROP_INTERVAL_MAX_MS) ms = DROP_INTERVAL_MAX_MS;
  dropIntervalMs_ = ms;

#if LOG_SERIAL
  Serial.print("Drop interval set to ");
  Serial.println(dropIntervalMs_);
#endif
}

void ArmManagerTask::onEvent(const Event& e) {
  switch (e.type) {
    case EventType::ArmJamChanged: {
      int arm = (int)e.value;
      int jam = (int)e.value2;
      if (arm >= 0 && arm < ARM_COUNT) {
        jammed_[arm] = (jam != 0);
      }
    } break;

    case EventType::DropCompleted: {
      int arm = (int)e.value;
      if (dropInProgress_ && arm == activeArm_) {
        dropInProgress_ = false;
        activeArm_ = -1;
        nextDropAtMs_ = millis() + dropIntervalMs_;
#if LOG_SERIAL
        Serial.println("Drop completed -> scheduling next tick");
#endif
      }
    } break;

    case EventType::SetDropIntervalMs: {
      setDropIntervalMs((uint32_t)e.value);
    } break;

    default:
      break;
  }
}

int ArmManagerTask::chooseNextArm() const {
  // Round-robin: start from lastUsedArm_ + 1
  int start = lastUsedArm_;
  for (int offset = 1; offset <= ARM_COUNT; ++offset) {
    int idx = (start + offset) % ARM_COUNT;
    if (!jammed_[idx]) return idx;
  }
  return -1;
}
