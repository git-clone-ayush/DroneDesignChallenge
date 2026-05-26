#pragma once
#include <Arduino.h>

#include "../drivers/Pca9685ServoDriver.h"
#include "../config/BuildConfig.h"
#include "../config/Pins.h"
#include "../services/EventBus.h"
#include "TaskBase.h"

class ArmTask : public TaskBase {
public:
  struct ArmStatus {
    int32_t irRaw = 0;
    int32_t irFiltered = 0;
    int32_t threshold = 0;
    bool jammed = false;
    bool relayOn = false;
    bool busy = false;
    uint8_t state = 0; // SeqState as integer
    int isoClosed = 0;
    int isoOpen = 90;
    int dropClosed = 0;
    int dropOpen = 90;
  };

  explicit ArmTask(EventBus& bus);

  void begin() override;
  void update(uint32_t nowMs) override;

  ArmStatus getArmStatus(int arm) const;

  // Optional: query state
  bool isJammed(int arm) const { return (arm >= 0 && arm < ARM_COUNT) ? arms_[arm].jammed : false; }
  bool isBusy(int arm) const { return (arm >= 0 && arm < ARM_COUNT) ? arms_[arm].busy : false; }

  // --- Web UI servo test helpers ---
  void testServoChannel(uint8_t channel, int angle); // ch 0..15
  void testArmIso(int arm, bool open);
  void testArmDrop(int arm, bool open);
  bool setArmAngles(int arm, int isoClosed, int isoOpen, int dropClosed, int dropOpen);

private:
  enum class SeqState : uint8_t {
    IDLE,
    ISO_MOVE,
    WAIT_ISO_TO_DROP,
    DROP_MOVE,
    WAIT_DROP_TO_RESET,
    RESET_MOVE
  };

  struct Arm {
    // PCA9685 channels
    uint8_t chIso = 0;
    uint8_t chDrop = 1;

    // IO pins
    gpio_num_t pinIr = GPIO_NUM_NC;
    gpio_num_t pinRelay = GPIO_NUM_NC;

    // Sensor processing
    int32_t irFiltered = 0;
    int32_t threshold = 2500;
    uint8_t jamCount = 0;
    uint8_t clearCount = 0;
    bool jammed = false;

    // Relay anti-chatter
    bool relayOn = false;
    uint32_t relayOnSinceMs = 0;
    uint32_t clearCandidateSinceMs = 0;

    // Drop sequence state machine
    bool busy = false;
    SeqState state = SeqState::IDLE;
    uint32_t stateSinceMs = 0;

    // Servo angles (tune for your mechanism)
    int isoClosed = 0;
    int isoOpen   = 90;
    int dropClosed = 0;
    int dropOpen   = 90;
  };

  EventBus& bus_;
  Arm arms_[ARM_COUNT];

  // Raw ADC last readings (for debug/status)
  int32_t lastIrRaw_[ARM_COUNT] = {0};

  // PCA9685 driver
  Pca9685ServoDriver pca_;
  bool pcaReady_ = false;

  // Timing knobs
  uint32_t sensorPeriodMs_ = 30;
  uint32_t lastSensorMs_ = 0;

  uint32_t isolateToDropDelayMs_ = 250;
  uint32_t dropToResetDelayMs_   = 250;

  // Jam debounce
  uint8_t jamDebounceN_   = 5;
  uint8_t clearDebounceN_ = 5;

  // Relay behavior
  uint32_t minRelayOnMs_  = 800;
  uint32_t clearHoldMs_   = 300;

private:
  void onEvent(const Event& e);

  int32_t readIrRaw(gpio_num_t pin);
  void updateSensors(uint32_t nowMs);
  void applyJamState(uint32_t nowMs, int armIndex, bool newJammed);

  void setRelay(uint32_t nowMs, int armIndex, bool on);
  void updateRelayAntiChatter(uint32_t nowMs, int armIndex);

  void startDrop(uint32_t nowMs, int armIndex);
  void runSequence(uint32_t nowMs, int armIndex);

  void writeServoSafe(uint8_t channel, int angle);
};
