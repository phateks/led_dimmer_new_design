// User configuration (stored as /config.json on LittleFS).
#pragma once
#include <string>
#include <vector>
#include <ArduinoJson.h>
#include "logic.h"

struct NetCfg {
  std::string ssid, pass;
  bool dhcp = true;
  std::string ip, gw, mask, dns;
  bool configured() const { return !ssid.empty(); }
};

struct MqttCfg {
  bool enabled = false;
  std::string host;
  uint16_t port = 1883;
  std::string user, pass;
  std::string base = "leddimmer";        // topic prefix
  std::string disc = "homeassistant";    // HA discovery prefix
};

struct SysCfg {
  std::string name = "LED Dimmer";
  std::string host = "leddimmer";        // mDNS host name -> leddimmer.local
  std::string admin;                     // web UI password (user "admin"), empty = none
  uint16_t pwmFreq = 1000;               // MOSFET PWM frequency (Hz)
};

struct Config {
  NetCfg net;
  MqttCfg mqtt;
  SysCfg sys;
  std::vector<DevCfg> devs;
};

// Factory default: CH1..CH4 as dimmers, IN(2k-1) = up, IN(2k) = down.
std::vector<DevCfg> defaultDevices();

// Parse + validate. Secrets missing from the JSON are taken from `old`.
// Returns false and fills err (Romanian, user-facing) on validation failure.
bool configFromJson(JsonVariantConst j, const Config& old, Config& out, std::string& err);
// redact = true replaces passwords with "" and adds "...Set": true flags.
void configToJson(const Config& c, JsonObject j, bool redact);
