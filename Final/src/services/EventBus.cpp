#include "EventBus.h"

void EventBus::subscribe(Handler h) {
  if (count_ < MAX_SUBS) subs_[count_++] = h;
}

void EventBus::publish(const Event& e) {
  for (size_t i = 0; i < count_; ++i) {
    if (subs_[i]) subs_[i](e);
  }
}
