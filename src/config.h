// Build-time configuration: pins, addresses and defaults.
#pragma once

#include <stdint.h>

#ifndef FW_VERSION
#define FW_VERSION "0.1.0-dev"
#endif

#ifndef DEVICE_HOSTNAME
#define DEVICE_HOSTNAME "air-monitor"
#endif

// Optional defaults from secrets.ini (see secrets.ini.example).
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif
#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""
#endif
#ifndef TIMEZONE
#define TIMEZONE "UTC0"
#endif
#ifndef NTP_SERVER
#define NTP_SERVER "pool.ntp.org"
#endif

namespace cfg {

// PMSA003 (PM2.5 base of the kit)
constexpr int PMS_RX = 16;   // ESP32 RX <- sensor TX
constexpr int PMS_TX = 17;   // ESP32 TX -> sensor RX
constexpr int PMS_SET = 13;  // high = running, low = sleep

// Port A (shared by all I2C sensors)
constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;
constexpr uint32_t I2C_FREQ = 100000;

constexpr uint8_t SHT30_ADDR = 0x44;
constexpr uint8_t SCD41_ADDR = 0x62;
constexpr uint8_t BME688_ADDR = 0x77;

constexpr uint16_t HTTP_PORT = 80;
constexpr const char* PORTAL_AP_NAME = DEVICE_HOSTNAME "-setup";

// A value older than this is treated as missing.
constexpr uint32_t STALE_MS = 60000;

}  // namespace cfg
