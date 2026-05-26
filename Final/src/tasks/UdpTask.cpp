#include "UdpTask.h"
#include "ArmTask.h"
#include "ArmManagerTask.h"

#include <string.h>
#include <stdlib.h>

UdpTask::UdpTask(EventBus& bus, ArmTask& armTask, ArmManagerTask& mgr)
  : bus_(bus), armTask_(armTask), mgr_(mgr) {
  memset(rx_, 0, sizeof(rx_));
}

void UdpTask::begin() {
#if FEATURE_UDP
  startAp_();
  udpCmd_.begin(UDP_CMD_PORT);
#if LOG_SERIAL
  Serial.print("UDP CMD listening on port ");
  Serial.println(UDP_CMD_PORT);
#endif
#endif
}

void UdpTask::update(uint32_t nowMs) {
#if FEATURE_UDP
  handleIncoming_();

  if (haveGs_ && (nowMs - lastTelemMs_ >= UDP_TELEM_PERIOD_MS)) {
    lastTelemMs_ = nowMs;
    sendTelem_(nowMs);
  }
#endif
}

void UdpTask::startAp_() {
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
#if LOG_SERIAL
  Serial.print("AP start ");
  Serial.println(ok ? "OK" : "FAIL");
  Serial.print("SSID: ");
  Serial.println(WIFI_AP_SSID);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
#endif
}

void UdpTask::handleIncoming_() {
  int packetSize = udpCmd_.parsePacket();
  if (packetSize <= 0) return;

  IPAddress fromIp = udpCmd_.remoteIP();
  uint16_t fromPort = udpCmd_.remotePort();

  int n = udpCmd_.read(rx_, RX_SZ - 1);
  if (n <= 0) return;
  rx_[n] = '\0';

  // Learn ground station endpoint (we will send telemetry to UDP_TLM_PORT on this IP)
  haveGs_ = true;
  gsIp_ = fromIp;
  gsPort_ = UDP_TLM_PORT;

#if LOG_SERIAL
  Serial.print("UDP RX from ");
  Serial.print(fromIp);
  Serial.print(":");
  Serial.print(fromPort);
  Serial.print(" | ");
  Serial.println(rx_);
#endif

  // Handle possibly multiple lines
  // Accept either one line or newline-separated commands
  char* saveptr = nullptr;
  char* line = strtok_r(rx_, "\n", &saveptr);
  while (line) {
    // Trim CR
    size_t L = strlen(line);
    if (L && line[L - 1] == '\r') line[L - 1] = '\0';

    handleCommandLine_(line, fromIp, fromPort);
    line = strtok_r(nullptr, "\n", &saveptr);
  }
}

/*
Command format (text):
  CMD <id> interval 3000
  CMD <id> thr all 2600
  CMD <id> thr 2 2550
  CMD <id> delays 250 400
  CMD <id> drop 3
  CMD <id> debug 1

ESP32 replies:
  ACK <id> OK
  ACK <id> ERR <reason>
*/
void UdpTask::handleCommandLine_(const char* line, const IPAddress& fromIp, uint16_t fromPort) {
  // Copy to mutable buffer
  char buf[160];
  strncpy(buf, line, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';

  char* tok = strtok(buf, " ");
  if (!tok) return;

  if (strcmp(tok, "CMD") != 0) {
    sendAck_(fromIp, fromPort, -1, "ERR expected CMD");
    return;
  }

  char* idStr = strtok(nullptr, " ");
  if (!idStr) {
    sendAck_(fromIp, fromPort, -1, "ERR missing id");
    return;
  }
  int id = (int)strtol(idStr, nullptr, 10);

  char* cmd = strtok(nullptr, " ");
  if (!cmd) {
    sendAck_(fromIp, fromPort, id, "ERR missing command");
    return;
  }

  // interval <ms>
  if (strcmp(cmd, "interval") == 0) {
    char* a = strtok(nullptr, " ");
    if (!a) { sendAck_(fromIp, fromPort, id, "ERR usage interval <ms>"); return; }
    int ms = (int)strtol(a, nullptr, 10);
    bus_.publish(Event{EventType::SetDropIntervalMs, ms, 0});
    sendAck_(fromIp, fromPort, id, "OK");
    return;
  }

  // thr all <val>  OR thr <arm> <val>
  if (strcmp(cmd, "thr") == 0) {
    char* a = strtok(nullptr, " ");
    char* b = strtok(nullptr, " ");
    if (!a || !b) { sendAck_(fromIp, fromPort, id, "ERR usage thr all <v> OR thr <arm> <v>"); return; }
    int thr = (int)strtol(b, nullptr, 10);
    if (strcmp(a, "all") == 0) {
      bus_.publish(Event{EventType::SetIrThreshold, -1, thr});
      sendAck_(fromIp, fromPort, id, "OK");
    } else {
      int arm = (int)strtol(a, nullptr, 10);
      bus_.publish(Event{EventType::SetIrThreshold, arm, thr});
      sendAck_(fromIp, fromPort, id, "OK");
    }
    return;
  }

  // delays <d1> <d2>
  if (strcmp(cmd, "delays") == 0) {
    char* a = strtok(nullptr, " ");
    char* b = strtok(nullptr, " ");
    if (!a || !b) { sendAck_(fromIp, fromPort, id, "ERR usage delays <isoMs> <resetMs>"); return; }
    int d1 = (int)strtol(a, nullptr, 10);
    int d2 = (int)strtol(b, nullptr, 10);
    bus_.publish(Event{EventType::SetServoDelays, d1, d2});
    sendAck_(fromIp, fromPort, id, "OK");
    return;
  }

  // drop <arm>
  if (strcmp(cmd, "drop") == 0) {
    char* a = strtok(nullptr, " ");
    if (!a) { sendAck_(fromIp, fromPort, id, "ERR usage drop <arm>"); return; }
    int arm = (int)strtol(a, nullptr, 10);
    bus_.publish(Event{EventType::DropRequest, arm, 0});
    sendAck_(fromIp, fromPort, id, "OK");
    return;
  }

  // debug <0|1>
  if (strcmp(cmd, "debug") == 0) {
    char* a = strtok(nullptr, " ");
    if (!a) { sendAck_(fromIp, fromPort, id, "ERR usage debug <0|1>"); return; }
    int en = (int)strtol(a, nullptr, 10);
    bus_.publish(Event{EventType::SetDebugEnabled, en ? 1 : 0, 0});
    sendAck_(fromIp, fromPort, id, "OK");
    return;
  }

  sendAck_(fromIp, fromPort, id, "ERR unknown command");
}

void UdpTask::sendAck_(const IPAddress& toIp, uint16_t toPort, int id, const char* msg) {
  udpCmd_.beginPacket(toIp, toPort);
  if (id >= 0) {
    udpCmd_.printf("ACK %d %s\n", id, msg);
  } else {
    udpCmd_.printf("ACK %s\n", msg);
  }
  udpCmd_.endPacket();
}

void UdpTask::sendTelem_(uint32_t nowMs) {
  // Minimal but useful telemetry format (text)
  // First line: manager info
  // Next lines: one per arm
  // Example:
  // TLM t=123456 interval=2000 inProg=0 active=-1 last=2
  // ARM i raw=... filt=... thr=... jam=0 relay=0 busy=0 state=0

  udpTlm_.beginPacket(gsIp_, gsPort_);
  udpTlm_.printf("TLM t=%lu interval=%lu inProg=%d active=%d last=%d nextAt=%lu\n",
                 (unsigned long)nowMs,
                 (unsigned long)mgr_.getDropIntervalMs(),
                 mgr_.isDropInProgress() ? 1 : 0,
                 mgr_.getActiveArm(),
                 mgr_.getLastUsedArm(),
                 (unsigned long)mgr_.getNextDropAtMs());

  for (int i = 0; i < ARM_COUNT; ++i) {
    auto st = armTask_.getArmStatus(i);
    udpTlm_.printf("ARM %d raw=%ld filt=%ld thr=%ld jam=%d relay=%d busy=%d state=%d\n",
                   i,
                   (long)st.irRaw,
                   (long)st.irFiltered,
                   (long)st.threshold,
                   st.jammed ? 1 : 0,
                   st.relayOn ? 1 : 0,
                   st.busy ? 1 : 0,
                   (int)st.state);
  }

  udpTlm_.endPacket();
}
