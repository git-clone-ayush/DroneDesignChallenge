#include "DebugTask.h"

#include "ArmTask.h"
#include "ArmManagerTask.h"

DebugTask::DebugTask(EventBus& bus, ArmTask& armTask, ArmManagerTask& mgr)
  : bus_(bus), armTask_(armTask), mgr_(mgr) {
  bus_.subscribe([this](const Event& e) { this->onEvent(e); });
}

void DebugTask::begin() {
#if LOG_SERIAL
  Serial.println("DebugTask begin OK");
  printHeader_();
#endif
}

void DebugTask::update(uint32_t nowMs) {
#if LOG_SERIAL
  if (!enabled_) return;
  if (nowMs - lastPrintMs_ < periodMs_) return;
  lastPrintMs_ = nowMs;

  printManager_(nowMs);
  printArms_(nowMs);
  Serial.println();
#endif
}

void DebugTask::onEvent(const Event& e) {
  if (e.type == EventType::SetDebugEnabled) {
    enabled_ = (e.value != 0);
#if LOG_SERIAL
    Serial.print("Debug ");
    Serial.println(enabled_ ? "ENABLED" : "DISABLED");
#endif
  }
}

void DebugTask::printHeader_() {
#if LOG_SERIAL
  Serial.println("Format:");
  Serial.println("ARM i | raw filt thr | jam relay | busy state");
  Serial.println("MGR   | interval inProg active last nextAt");
  Serial.println("--------------------------------------------------");
#endif
}

void DebugTask::printManager_(uint32_t nowMs) {
  (void)nowMs;
#if LOG_SERIAL
  Serial.print("MGR | interval=");
  Serial.print(mgr_.getDropIntervalMs());
  Serial.print(" inProg=");
  Serial.print(mgr_.isDropInProgress() ? 1 : 0);
  Serial.print(" active=");
  Serial.print(mgr_.getActiveArm());
  Serial.print(" last=");
  Serial.print(mgr_.getLastUsedArm());
  Serial.print(" nextAt=");
  Serial.println(mgr_.getNextDropAtMs());
#endif
}

void DebugTask::printArms_(uint32_t nowMs) {
  (void)nowMs;
#if LOG_SERIAL
  for (int i = 0; i < ARM_COUNT; ++i) {
    auto st = armTask_.getArmStatus(i);

    Serial.print("ARM ");
    Serial.print(i);
    Serial.print(" | ");
    Serial.print(st.irRaw);
    Serial.print(" ");
    Serial.print(st.irFiltered);
    Serial.print(" ");
    Serial.print(st.threshold);
    Serial.print(" | jam=");
    Serial.print(st.jammed ? 1 : 0);
    Serial.print(" relay=");
    Serial.print(st.relayOn ? 1 : 0);
    Serial.print(" | busy=");
    Serial.print(st.busy ? 1 : 0);
    Serial.print(" state=");
    Serial.println((int)st.state);
  }
#endif
}
