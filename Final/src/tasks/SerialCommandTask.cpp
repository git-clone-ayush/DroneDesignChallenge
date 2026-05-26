#include "SerialCommandTask.h"
#include <string.h>
#include <stdlib.h>

/*
====================== SERIAL COMMANDS ======================

Type these into Serial Monitor (115200 baud) and press Enter:

help
  - prints this list

interval <ms>
  - sets automatic drop interval (clamped to 1000..5000 ms)
  - examples:
      interval 1000
      interval 5000
      interval 2500

thr all <value>
  - sets IR threshold for ALL arms
  - example:
      thr all 2500

thr <armIndex 0-5> <value>
  - sets IR threshold for one arm
  - example:
      thr 3 2600

delays <isoToDropMs> <dropToResetMs>
  - sets servo delays inside the drop sequence
  - example:
      delays 250 400

drop <armIndex 0-5>
  - forces an immediate drop request on that arm
  - NOTE: ArmTask will ignore it if the arm is jammed or busy
  - example:
      drop 2

debug <0|1>
  - disables/enables DebugTask prints
  - example:
      debug 0
      debug 1

=============================================================
*/

SerialCommandTask::SerialCommandTask(EventBus& bus) : bus_(bus) {
  memset(buf_, 0, sizeof(buf_));
}

void SerialCommandTask::begin() {
#if LOG_SERIAL
  Serial.println("SerialCommandTask begin OK (type: help)");
#endif
}

void SerialCommandTask::update(uint32_t nowMs) {
  (void)nowMs;

  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    // Ignore leading newlines
    if (len_ == 0 && isNewline_(c)) continue;

    if (isNewline_(c)) {
      buf_[len_] = '\0';
      if (len_ > 0) handleLine_(buf_);
      len_ = 0;
      continue;
    }

    if (len_ < BUF_SZ - 1) {
      buf_[len_++] = c;
    } else {
      // overflow: reset buffer
      len_ = 0;
#if LOG_SERIAL
      Serial.println("ERR: command too long");
#endif
    }
  }
}

void SerialCommandTask::handleLine_(char* line) {
  // Tokenize
  // Example line: "thr all 2500"
  char* cmd = strtok(line, " ");
  if (!cmd) return;

  // help
  if (strcmp(cmd, "help") == 0) {
    printHelp_();
    return;
  }

  // interval <ms>
  if (strcmp(cmd, "interval") == 0) {
    char* a = strtok(nullptr, " ");
    if (!a) {
#if LOG_SERIAL
      Serial.println("Usage: interval <ms>");
#endif
      return;
    }
    long ms = strtol(a, nullptr, 10);
    if (ms < 0) ms = 0;
    bus_.publish(Event{EventType::SetDropIntervalMs, (int32_t)ms, 0});
#if LOG_SERIAL
    Serial.print("OK interval=");
    Serial.println(ms);
#endif
    return;
  }

  // thr all <value>  OR  thr <arm> <value>
  if (strcmp(cmd, "thr") == 0) {
    char* a = strtok(nullptr, " ");
    char* b = strtok(nullptr, " ");
    if (!a || !b) {
#if LOG_SERIAL
      Serial.println("Usage: thr all <value>  OR  thr <arm 0-5> <value>");
#endif
      return;
    }

    long thr = strtol(b, nullptr, 10);
    if (thr < 0) thr = 0;

    if (strcmp(a, "all") == 0) {
      bus_.publish(Event{EventType::SetIrThreshold, -1, (int32_t)thr});
#if LOG_SERIAL
      Serial.print("OK thr all=");
      Serial.println(thr);
#endif
    } else {
      long arm = strtol(a, nullptr, 10);
      bus_.publish(Event{EventType::SetIrThreshold, (int32_t)arm, (int32_t)thr});
#if LOG_SERIAL
      Serial.print("OK thr arm ");
      Serial.print(arm);
      Serial.print(" = ");
      Serial.println(thr);
#endif
    }
    return;
  }

  // delays <isoToDropMs> <dropToResetMs>
  if (strcmp(cmd, "delays") == 0) {
    char* a = strtok(nullptr, " ");
    char* b = strtok(nullptr, " ");
    if (!a || !b) {
#if LOG_SERIAL
      Serial.println("Usage: delays <isoToDropMs> <dropToResetMs>");
#endif
      return;
    }
    long d1 = strtol(a, nullptr, 10);
    long d2 = strtol(b, nullptr, 10);
    if (d1 < 0) d1 = 0;
    if (d2 < 0) d2 = 0;
    bus_.publish(Event{EventType::SetServoDelays, (int32_t)d1, (int32_t)d2});
#if LOG_SERIAL
    Serial.print("OK delays=");
    Serial.print(d1);
    Serial.print(", ");
    Serial.println(d2);
#endif
    return;
  }

  // drop <armIndex>
  if (strcmp(cmd, "drop") == 0) {
    char* a = strtok(nullptr, " ");
    if (!a) {
#if LOG_SERIAL
      Serial.println("Usage: drop <arm 0-5>");
#endif
      return;
    }
    long arm = strtol(a, nullptr, 10);
    bus_.publish(Event{EventType::DropRequest, (int32_t)arm, 0});
#if LOG_SERIAL
    Serial.print("OK drop request arm ");
    Serial.println(arm);
#endif
    return;
  }

  // debug <0|1>
  if (strcmp(cmd, "debug") == 0) {
    char* a = strtok(nullptr, " ");
    if (!a) {
#if LOG_SERIAL
      Serial.println("Usage: debug <0|1>");
#endif
      return;
    }
    long en = strtol(a, nullptr, 10);
    bus_.publish(Event{EventType::SetDebugEnabled, (int32_t)(en != 0), 0});
    return;
  }

#if LOG_SERIAL
  Serial.print("Unknown command: ");
  Serial.println(cmd);
  Serial.println("Type: help");
#endif
}

void SerialCommandTask::printHelp_() const {
#if LOG_SERIAL
  Serial.println();
  Serial.println("Commands:");
  Serial.println("  help");
  Serial.println("  interval <ms>              (1000..5000)");
  Serial.println("  thr all <value>");
  Serial.println("  thr <arm 0-5> <value>");
  Serial.println("  delays <isoMs> <resetMs>");
  Serial.println("  drop <arm 0-5>");
  Serial.println("  debug <0|1>");
  Serial.println();
#endif
}
