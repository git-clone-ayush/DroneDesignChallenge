#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "../config/BuildConfig.h"
#include "../services/EventBus.h"
#include "TaskBase.h"

class ArmTask;
class ArmManagerTask;

class UdpTask : public TaskBase {
public:
  UdpTask(EventBus& bus, ArmTask& armTask, ArmManagerTask& mgr);

  void begin() override;
  void update(uint32_t nowMs) override;

private:
  EventBus& bus_;
  ArmTask& armTask_;
  ArmManagerTask& mgr_;

  WiFiUDP udpCmd_;
  WiFiUDP udpTlm_;

  // Learned ground station endpoint
  bool haveGs_ = false;
  IPAddress gsIp_;
  uint16_t gsPort_ = UDP_TLM_PORT;

  // Buffers
  static constexpr size_t RX_SZ = 160;
  char rx_[RX_SZ];

  uint32_t lastTelemMs_ = 0;

private:
  void startAp_();
  void handleIncoming_();
  void handleCommandLine_(const char* line, const IPAddress& fromIp, uint16_t fromPort);

  void sendAck_(const IPAddress& toIp, uint16_t toPort, int id, const char* msg);
  void sendTelem_(uint32_t nowMs);
};
