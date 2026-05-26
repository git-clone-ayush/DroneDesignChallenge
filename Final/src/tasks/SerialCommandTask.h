#pragma once
#include <Arduino.h>

#include "../services/EventBus.h"
#include "../config/BuildConfig.h"
#include "TaskBase.h"

class SerialCommandTask : public TaskBase {
public:
  explicit SerialCommandTask(EventBus& bus);

  void begin() override;
  void update(uint32_t nowMs) override;

private:
  EventBus& bus_;

  static constexpr size_t BUF_SZ = 96;
  char buf_[BUF_SZ];
  size_t len_ = 0;

private:
  void handleLine_(char* line);
  void printHelp_() const;

  // helpers
  static bool isNewline_(char c) { return c == '\n' || c == '\r'; }
};
