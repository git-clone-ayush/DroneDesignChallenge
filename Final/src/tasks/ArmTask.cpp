#include "ArmTask.h"

#include <Arduino.h>
#include <Wire.h>

#include "../config/Pins.h"
#include "../config/BuildConfig.h"

// ===================== PCA9685 settings =====================
static constexpr uint8_t  PCA_ADDR   = 0x40;
static constexpr uint16_t PCA_FREQ_HZ = 50;

// SG90 typical usable pulse range (tune later if needed)
static constexpr uint16_t SG90_MIN_US = 500;
static constexpr uint16_t SG90_MAX_US = 2400;

// ===================== Relay polarity =====================
// If your relay module is ACTIVE LOW, swap these.
static constexpr uint8_t RELAY_ON_LEVEL  = HIGH;
static constexpr uint8_t RELAY_OFF_LEVEL = LOW;

static inline int clampi(int v, int lo, int hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

ArmTask::ArmTask(EventBus& bus) : bus_(bus) {
  bus_.subscribe([this](const Event& e) { this->onEvent(e); });
}

void ArmTask::begin() {
  // -------- PCA9685 init --------
  Wire.begin(21, 22); // ESP32 DevKitV1: SDA=21, SCL=22
  bool ok = pca_.begin(PCA_ADDR, PCA_FREQ_HZ);
  pcaReady_ = ok;
  pca_.setPulseRangeUs(SG90_MIN_US, SG90_MAX_US);

#if LOG_SERIAL
  Serial.print("PCA9685 begin: ");
  Serial.println(ok ? "OK" : "FAIL");
#endif

  // -------- ADC init (IR sensors) --------
#if IR_READ_MODE_ANALOG
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
#endif

  // -------- Init each arm --------
  for (int i = 0; i < ARM_COUNT; ++i) {
    Arm& a = arms_[i];

    // PCA channels instead of GPIO pins
    a.chIso  = Pins::ARM_SERVO_ISO_CH[i];
    a.chDrop = Pins::ARM_SERVO_DROP_CH[i];

    a.pinIr    = Pins::ARM_IR[i];
    a.pinRelay = Pins::ARM_RELAY[i];

#if IR_READ_MODE_ANALOG
    analogSetPinAttenuation((int)a.pinIr, ADC_11db);
#endif

    // Relay setup
    pinMode((int)a.pinRelay, OUTPUT);
    digitalWrite((int)a.pinRelay, RELAY_OFF_LEVEL);
    a.relayOn = false;
    a.relayOnSinceMs = 0;
    a.clearCandidateSinceMs = 0;

    // Seed filtered value with first read
    int32_t raw = readIrRaw(a.pinIr);
    lastIrRaw_[i] = raw;
    a.irFiltered = raw;

    // Defaults (keep yours)
    a.threshold = 2500;
    a.jammed = false;
    a.jamCount = 0;
    a.clearCount = 0;

    // Sequence defaults
    a.busy = false;
    a.state = SeqState::IDLE;
    a.stateSinceMs = 0;

    // Your servo angles (keep/tune)
    // (These should already exist in Arm struct in your header)
    // a.isoClosed, a.isoOpen, a.dropClosed, a.dropOpen should be set somewhere (constructor/defaults).
    // If not set in header defaults, set them here:
    // a.isoClosed = 0; a.isoOpen = 90; a.dropClosed = 0; a.dropOpen = 90;

    // Move to safe closed positions
    writeServoSafe(a.chIso,  a.isoClosed);
    writeServoSafe(a.chDrop, a.dropClosed);
  }

#if LOG_SERIAL
  Serial.println("ArmTask begin OK (PCA9685)");
#endif
}

void ArmTask::update(uint32_t nowMs) {
  updateSensors(nowMs);

  // Run servo sequences for any busy arms
  for (int i = 0; i < ARM_COUNT; ++i) {
    if (arms_[i].busy) runSequence(nowMs, i);
    updateRelayAntiChatter(nowMs, i);
  }
}

void ArmTask::onEvent(const Event& e) {
  switch (e.type) {
    case EventType::DropRequest: {
      int arm = (int)e.value;
      if (arm >= 0 && arm < ARM_COUNT) {
        if (!arms_[arm].jammed && !arms_[arm].busy) {
          startDrop(millis(), arm);
        }
      }
    } break;

    case EventType::SetIrThreshold: {
      int arm = (int)e.value;
      int thr = (int)e.value2;
      if (thr < 0) thr = 0;
      if (thr > 4095) thr = 4095;

      if (arm == -1) {
        for (int i = 0; i < ARM_COUNT; ++i) arms_[i].threshold = thr;
      } else if (arm >= 0 && arm < ARM_COUNT) {
        arms_[arm].threshold = thr;
      }
    } break;

    case EventType::SetServoDelays: {
      int iso2drop = (int)e.value;
      int drop2reset = (int)e.value2;
      if (iso2drop < 0) iso2drop = 0;
      if (drop2reset < 0) drop2reset = 0;
      isolateToDropDelayMs_ = (uint32_t)iso2drop;
      dropToResetDelayMs_   = (uint32_t)drop2reset;
    } break;

    default:
      break;
  }
}

int32_t ArmTask::readIrRaw(gpio_num_t pin) {
#if IR_READ_MODE_ANALOG
  return (int32_t)analogRead((int)pin);
#else
  int v = digitalRead((int)pin);
  return v ? 4095 : 0;
#endif
}

void ArmTask::updateSensors(uint32_t nowMs) {
  if (nowMs - lastSensorMs_ < sensorPeriodMs_) return;
  lastSensorMs_ = nowMs;

  for (int i = 0; i < ARM_COUNT; ++i) {
    Arm& a = arms_[i];

    int32_t raw = readIrRaw(a.pinIr);
    lastIrRaw_[i] = raw;

    // EMA filter (7/8 old + 1/8 new)
    a.irFiltered = (a.irFiltered * 7 + raw) / 8;

    bool jamCond = (a.irFiltered > a.threshold);

    // Debounce transitions
    if (jamCond) {
      a.jamCount = (a.jamCount < 255) ? (a.jamCount + 1) : 255;
      a.clearCount = 0;

      if (!a.jammed && a.jamCount >= jamDebounceN_) {
        applyJamState(nowMs, i, true);
      }
    } else {
      a.clearCount = (a.clearCount < 255) ? (a.clearCount + 1) : 255;
      a.jamCount = 0;

      if (a.jammed && a.clearCount >= clearDebounceN_) {
        applyJamState(nowMs, i, false);
      }
    }
  }
}

void ArmTask::applyJamState(uint32_t nowMs, int armIndex, bool newJammed) {
  Arm& a = arms_[armIndex];
  a.jammed = newJammed;

  // Relay intent: ON when jammed, OFF when clear (anti-chatter in updateRelayAntiChatter)
  if (newJammed) {
    setRelay(nowMs, armIndex, true);
  } else {
    a.clearCandidateSinceMs = nowMs;
  }

#if LOG_SERIAL
  Serial.print("Arm ");
  Serial.print(armIndex);
  Serial.print(newJammed ? " JAMMED" : " CLEAR");
  Serial.print(" IRf=");
  Serial.print(a.irFiltered);
  Serial.print(" thr=");
  Serial.println(a.threshold);
#endif

  bus_.publish(Event{EventType::ArmJamChanged, armIndex, newJammed ? 1 : 0});
}

void ArmTask::setRelay(uint32_t nowMs, int armIndex, bool on) {
  Arm& a = arms_[armIndex];
  if (on) {
    if (!a.relayOn) {
      digitalWrite((int)a.pinRelay, RELAY_ON_LEVEL);
      a.relayOn = true;
      a.relayOnSinceMs = nowMs;
    }
  } else {
    if (a.relayOn) {
      digitalWrite((int)a.pinRelay, RELAY_OFF_LEVEL);
      a.relayOn = false;
    }
  }
}

void ArmTask::updateRelayAntiChatter(uint32_t nowMs, int armIndex) {
  Arm& a = arms_[armIndex];

  if (a.jammed) {
    setRelay(nowMs, armIndex, true);
    return;
  }

  if (a.relayOn) {
    bool minOnSatisfied = (nowMs - a.relayOnSinceMs) >= minRelayOnMs_;
    bool clearHeld      = (nowMs - a.clearCandidateSinceMs) >= clearHoldMs_;
    if (minOnSatisfied && clearHeld) {
      setRelay(nowMs, armIndex, false);
    }
  }
}

void ArmTask::startDrop(uint32_t nowMs, int armIndex) {
  Arm& a = arms_[armIndex];
  a.busy = true;
  a.state = SeqState::ISO_MOVE;
  a.stateSinceMs = nowMs;

  // Begin with isolate action
  writeServoSafe(a.chIso, a.isoOpen);

#if LOG_SERIAL
  Serial.print("Drop start arm ");
  Serial.println(armIndex);
#endif
}

void ArmTask::runSequence(uint32_t nowMs, int armIndex) {
  Arm& a = arms_[armIndex];

  switch (a.state) {
    case SeqState::ISO_MOVE: {
      a.state = SeqState::WAIT_ISO_TO_DROP;
      a.stateSinceMs = nowMs;
    } break;

    case SeqState::WAIT_ISO_TO_DROP: {
      if (nowMs - a.stateSinceMs >= isolateToDropDelayMs_) {
        a.state = SeqState::DROP_MOVE;
        a.stateSinceMs = nowMs;
        writeServoSafe(a.chDrop, a.dropOpen);
      }
    } break;

    case SeqState::DROP_MOVE: {
      a.state = SeqState::WAIT_DROP_TO_RESET;
      a.stateSinceMs = nowMs;
    } break;

    case SeqState::WAIT_DROP_TO_RESET: {
      if (nowMs - a.stateSinceMs >= dropToResetDelayMs_) {
        a.state = SeqState::RESET_MOVE;
        a.stateSinceMs = nowMs;

        // Reset to closed positions
        writeServoSafe(a.chDrop, a.dropClosed);
        writeServoSafe(a.chIso,  a.isoClosed);
      }
    } break;

    case SeqState::RESET_MOVE: {
      a.state = SeqState::IDLE;
      a.busy = false;

#if LOG_SERIAL
      Serial.print("Drop done arm ");
      Serial.println(armIndex);
#endif

      bus_.publish(Event{EventType::DropCompleted, armIndex, 0});
    } break;

    case SeqState::IDLE:
    default:
      a.busy = false;
      break;
  }
}

// ===================== PCA9685 servo write =====================
void ArmTask::writeServoSafe(uint8_t channel, int angle) {
  if (!pcaReady_) return;
  pca_.writeAngle(channel, clampi(angle, 0, 180));
}

ArmTask::ArmStatus ArmTask::getArmStatus(int arm) const {
  ArmStatus s{};
  if (arm < 0 || arm >= ARM_COUNT) return s;

  const Arm& a = arms_[arm];
  s.irRaw      = lastIrRaw_[arm];
  s.irFiltered = a.irFiltered;
  s.threshold  = a.threshold;
  s.jammed     = a.jammed;
  s.relayOn    = a.relayOn;
  s.busy       = a.busy;
  s.state      = (uint8_t)a.state;
  s.isoClosed  = a.isoClosed;
  s.isoOpen    = a.isoOpen;
  s.dropClosed = a.dropClosed;
  s.dropOpen   = a.dropOpen;
  return s;
}

void ArmTask::testServoChannel(uint8_t channel, int angle) {
  if (channel > 15) return;
  writeServoSafe(channel, angle);
}

void ArmTask::testArmIso(int arm, bool open) {
  if (arm < 0 || arm >= ARM_COUNT) return;
  const Arm& a = arms_[arm];
  writeServoSafe(a.chIso, open ? a.isoOpen : a.isoClosed);
}

void ArmTask::testArmDrop(int arm, bool open) {
  if (arm < 0 || arm >= ARM_COUNT) return;
  const Arm& a = arms_[arm];
  writeServoSafe(a.chDrop, open ? a.dropOpen : a.dropClosed);
}

bool ArmTask::setArmAngles(int arm, int isoClosed, int isoOpen, int dropClosed, int dropOpen) {
  if (arm < 0 || arm >= ARM_COUNT) return false;

  Arm& a = arms_[arm];
  a.isoClosed = clampi(isoClosed, 0, 180);
  a.isoOpen = clampi(isoOpen, 0, 180);
  a.dropClosed = clampi(dropClosed, 0, 180);
  a.dropOpen = clampi(dropOpen, 0, 180);

#if LOG_SERIAL
  Serial.print("Arm ");
  Serial.print(arm);
  Serial.print(" angles set: iso(");
  Serial.print(a.isoClosed);
  Serial.print(",");
  Serial.print(a.isoOpen);
  Serial.print(") drop(");
  Serial.print(a.dropClosed);
  Serial.print(",");
  Serial.print(a.dropOpen);
  Serial.println(")");
#endif

  return true;
}

