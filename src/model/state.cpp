#include "state.h"

State g_state;

SensorId State::climateSource() const {
  if (!isnan(tempScd)) return SensorId::SCD41;
  if (!isnan(tempBme)) return SensorId::BME688;
  return SensorId::SHT30;
}

float State::temperature() const {
  switch (climateSource()) {
    case SensorId::SCD41: return tempScd;
    case SensorId::BME688: return tempBme;
    default: return tempSht;
  }
}

float State::humidity() const {
  switch (climateSource()) {
    case SensorId::SCD41: return humScd;
    case SensorId::BME688: return humBme;
    default: return humSht;
  }
}

const char* sensorName(SensorId id) {
  switch (id) {
    case SensorId::PMSA003: return "PMSA003";
    case SensorId::SCD41: return "SCD41";
    case SensorId::BME688: return "BME688";
    case SensorId::SHT30: return "SHT30";
    default: return "?";
  }
}

const char* healthName(Health h) {
  switch (h) {
    case Health::Missing: return "not found";
    case Health::Ok: return "OK";
    case Health::Error: return "no data";
    case Health::Warming: return "warming up";
    case Health::Calibrating: return "calibrating";
    case Health::Sleeping: return "sleeping";
    default: return "?";
  }
}
