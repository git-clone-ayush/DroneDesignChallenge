#pragma once

#define FEATURE_UDP              1
#define FEATURE_WEB_UI           1


// Wi-Fi AP credentials
static constexpr const char* WIFI_AP_SSID = "SEEDBOX_AP";
static constexpr const char* WIFI_AP_PASS = "seedbox123";

// UDP ports
static constexpr uint16_t UDP_CMD_PORT  = 4210; // ESP32 listens here
static constexpr uint16_t UDP_TLM_PORT  = 4211; // Laptop listens here

// Telemetry rate
static constexpr uint32_t UDP_TELEM_PERIOD_MS = 200; // 5 Hz

// Features
#define FEATURE_ARM_TASK         1
#define FEATURE_ARM_MANAGER      1

// Logging
#define LOG_SERIAL               1

// IR sensor read mode:
// 1 = analogRead(pin) (ADC)
// 0 = digitalRead(pin) (already-thresholded module output)
#define IR_READ_MODE_ANALOG      1

// Arm counts
static constexpr int ARM_COUNT = 6;

// Valid range for interval
static constexpr uint32_t DROP_INTERVAL_MIN_MS = 1000;
static constexpr uint32_t DROP_INTERVAL_MAX_MS = 5000;
