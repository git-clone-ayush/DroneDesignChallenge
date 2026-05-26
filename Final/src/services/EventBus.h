#pragma once
#include <Arduino.h>
#include <functional>

enum class EventType : uint8_t {
  // value = armIndex, value2 = 1 (jammed) or 0 (clear)
  ArmJamChanged,

  // value = armIndex
  DropRequest,

  // value = armIndex
  DropCompleted,

  // value = intervalMs
  SetDropIntervalMs,

  // value = armIndex (-1 for all), value2 = threshold
  SetIrThreshold,

  // value = isolateToDropMs, value2 = dropToResetMs
  SetServoDelays,

    // NEW: value = 1 (enable) or 0 (disable)
 SetDebugEnabled
};

struct Event {
  EventType type;
  int32_t value;
  int32_t value2;
};

class EventBus {
public:
  using Handler = std::function<void(const Event&)>;

  void subscribe(Handler h);
  void publish(const Event& e);

private:
  static constexpr size_t MAX_SUBS = 12;
  Handler subs_[MAX_SUBS];
  size_t count_ = 0;
};
