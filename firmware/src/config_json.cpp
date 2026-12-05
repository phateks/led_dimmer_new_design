#include "config.h"
#include <set>
#include <stdio.h>
#include <stdlib.h>

static std::string str(JsonVariantConst v, const std::string& def = "") {
  const char* s = v.as<const char*>();
  return s ? std::string(s) : def;
}

static bool validId(const std::string& id) {
  if (id.empty() || id.size() > 32) return false;
  for (char c : id)
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
  return true;
}

template <typename T>
static T clampv(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

static bool parseInputs(JsonVariantConst arr, std::vector<uint8_t>& out, const std::string& dev,
                        std::string& err) {
  out.clear();
  if (arr.isNull()) return true;
  if (!arr.is<JsonArrayConst>()) { err = dev + ": lista de intrări e invalidă"; return false; }
  for (JsonVariantConst v : arr.as<JsonArrayConst>()) {
    std::string s = str(v);
    uint8_t x = parseInput(s.c_str());
    if (x == IN_NONE) { err = dev + ": intrare necunoscută '" + s + "'"; return false; }
    for (uint8_t e : out)
      if (e == x) { err = dev + ": intrarea " + s + " apare de două ori"; return false; }
    if (out.size() >= N_IN) { err = dev + ": prea multe intrări"; return false; }
    out.push_back(x);
  }
  return true;
}

std::vector<DevCfg> defaultDevices() {
  std::vector<DevCfg> v;
  for (uint8_t k = 0; k < N_OUT; ++k) {
    DevCfg d;
    d.id = "canal_" + std::to_string(k + 1);
    d.name = "Canal " + std::to_string(k + 1);
    d.type = DT_DIMMER;
    d.out = k;
    d.inA = {(uint8_t)(2 * k)};
    d.inB = {(uint8_t)(2 * k + 1)};
    d.gamma = 2.0f;  // LEDs on PWM: perceptually even steps
    v.push_back(d);
  }
  return v;
}

bool configFromJson(JsonVariantConst j, const Config& old, Config& c, std::string& err) {
  c = old;

  // ---- network (WiFi only on this board)
  JsonVariantConst n = j["net"];
  if (!n.isNull()) {
    if (!n["ssid"].isNull()) c.net.ssid = str(n["ssid"]);
    if (n["pass"].is<const char*>()) c.net.pass = str(n["pass"]);
    if (!n["dhcp"].isNull()) c.net.dhcp = n["dhcp"].as<bool>();
    if (!n["ip"].isNull()) c.net.ip = str(n["ip"]);
    if (!n["gw"].isNull()) c.net.gw = str(n["gw"]);
    if (!n["mask"].isNull()) c.net.mask = str(n["mask"]);
    if (!n["dns"].isNull()) c.net.dns = str(n["dns"]);
    // empty SSID is allowed: the board simply stays in setup (AP) mode
    if (!c.net.dhcp && (c.net.ip.empty() || c.net.gw.empty() || c.net.mask.empty())) {
      err = "Pentru IP fix completează IP, gateway și mască";
      return false;
    }
  }

  // ---- mqtt
  JsonVariantConst m = j["mqtt"];
  if (!m.isNull()) {
    if (!m["enabled"].isNull()) c.mqtt.enabled = m["enabled"].as<bool>();
    if (!m["host"].isNull()) c.mqtt.host = str(m["host"]);
    if (!m["port"].isNull()) c.mqtt.port = clampv<int>(m["port"].as<int>(), 1, 65535);
    if (!m["user"].isNull()) c.mqtt.user = str(m["user"]);
    if (m["pass"].is<const char*>()) c.mqtt.pass = str(m["pass"]);
    if (!m["base"].isNull()) c.mqtt.base = str(m["base"]);
    if (!m["disc"].isNull()) c.mqtt.disc = str(m["disc"]);
    if (c.mqtt.enabled && c.mqtt.host.empty()) { err = "Lipsește adresa broker-ului MQTT"; return false; }
    if (c.mqtt.base.empty()) c.mqtt.base = "leddimmer";
    if (c.mqtt.disc.empty()) c.mqtt.disc = "homeassistant";
  }

  // ---- system
  JsonVariantConst s = j["sys"];
  if (!s.isNull()) {
    if (!s["name"].isNull()) c.sys.name = str(s["name"]);
    if (!s["host"].isNull()) c.sys.host = str(s["host"]);
    if (s["admin"].is<const char*>()) c.sys.admin = str(s["admin"]);
    if (!s["pwmFreq"].isNull()) c.sys.pwmFreq = clampv<int>(s["pwmFreq"].as<int>(), 100, 20000);
    if (c.sys.host.empty()) c.sys.host = "leddimmer";
  }

  // ---- devices (one per channel at most)
  JsonVariantConst ds = j["devices"];
  if (!ds.isNull()) {
    c.devs.clear();
    std::set<std::string> ids;
    bool used[N_OUT] = {};
    for (JsonVariantConst d : ds.as<JsonArrayConst>()) {
      DevCfg dc;
      dc.id = str(d["id"]);
      dc.name = str(d["name"], dc.id);
      if (!validId(dc.id)) { err = "ID invalid '" + dc.id + "' (doar a-z, 0-9, _)"; return false; }
      if (!ids.insert(dc.id).second) { err = "ID duplicat: " + dc.id; return false; }
      std::string type = str(d["type"], "dimmer");
      if (type == "switch") dc.type = DT_SWITCH;
      else if (type == "dimmer") dc.type = DT_DIMMER;
      else { err = dc.id + ": tip necunoscut '" + type + "'"; return false; }

      std::string o = str(d["out"]);
      dc.out = parseOutput(o.c_str());
      if (dc.out == OUT_NONE) { err = dc.id + ": canal necunoscut '" + o + "'"; return false; }
      if (used[dc.out]) { err = "Canalul " + o + " e folosit de două dispozitive"; return false; }
      used[dc.out] = true;

      if (!parseInputs(d["in"], dc.inA, dc.id, err)) return false;
      if (!parseInputs(d["in2"], dc.inB, dc.id, err)) return false;
      if (dc.type == DT_SWITCH && !dc.inB.empty()) { err = dc.id + ": comutatorul nu are butoane 'jos'"; return false; }
      for (uint8_t a : dc.inA)
        for (uint8_t b : dc.inB)
          if (a == b) { err = dc.id + ": aceeași intrare e și sus și jos"; return false; }

      std::string mode = str(d["mode"], "push");
      if (mode == "push") dc.mode = SW_PUSH;
      else if (mode == "latch") dc.mode = SW_LATCH;
      else if (mode == "follow") dc.mode = SW_FOLLOW;
      else { err = dc.id + ": mod necunoscut '" + mode + "'"; return false; }
      dc.haLight = str(d["ha"], "light") != "switch";
      dc.stepPct = clampv<int>(d["step"] | 5, 1, 50);
      dc.tickMs = clampv<int>(d["tick"] | 100, 20, 2000);
      dc.longMs = clampv<int>(d["long"] | 400, 150, 3000);
      dc.minPct = clampv<int>(d["min"] | 0, 0, 99);
      dc.maxPct = clampv<int>(d["max"] | 100, 1, 100);
      if (dc.maxPct <= dc.minPct) { err = dc.id + ": max trebuie să fie mai mare decât min"; return false; }
      dc.gamma = clampv<float>(d["gamma"] | 2.0f, 0.3f, 4.0f);
      dc.fadeMs = clampv<int>(d["fade"] | 1000, 0, 10000);
      dc.restore = d["restore"] | true;
      c.devs.push_back(dc);
    }
  }
  return true;
}

static void putSecret(JsonObject o, const char* key, const std::string& v, bool redact) {
  if (redact) {
    o[key] = "";
    o[std::string(key) + "Set"] = !v.empty();
  } else {
    o[key] = v;
  }
}

void configToJson(const Config& c, JsonObject j, bool redact) {
  JsonObject n = j["net"].to<JsonObject>();
  n["ssid"] = c.net.ssid;
  putSecret(n, "pass", c.net.pass, redact);
  n["dhcp"] = c.net.dhcp;
  n["ip"] = c.net.ip;
  n["gw"] = c.net.gw;
  n["mask"] = c.net.mask;
  n["dns"] = c.net.dns;

  JsonObject m = j["mqtt"].to<JsonObject>();
  m["enabled"] = c.mqtt.enabled;
  m["host"] = c.mqtt.host;
  m["port"] = c.mqtt.port;
  m["user"] = c.mqtt.user;
  putSecret(m, "pass", c.mqtt.pass, redact);
  m["base"] = c.mqtt.base;
  m["disc"] = c.mqtt.disc;

  JsonObject s = j["sys"].to<JsonObject>();
  s["name"] = c.sys.name;
  s["host"] = c.sys.host;
  putSecret(s, "admin", c.sys.admin, redact);
  s["pwmFreq"] = c.sys.pwmFreq;

  char buf[8];
  JsonArray ds = j["devices"].to<JsonArray>();
  for (const DevCfg& d : c.devs) {
    JsonObject o = ds.add<JsonObject>();
    o["id"] = d.id;
    o["name"] = d.name;
    o["type"] = d.type == DT_DIMMER ? "dimmer" : "switch";
    o["out"] = outputName(d.out, buf, sizeof buf);
    JsonArray a = o["in"].to<JsonArray>();
    for (uint8_t x : d.inA) a.add(inputName(x, buf, sizeof buf));
    if (d.type == DT_DIMMER) {
      JsonArray b = o["in2"].to<JsonArray>();
      for (uint8_t x : d.inB) b.add(inputName(x, buf, sizeof buf));
      o["step"] = d.stepPct;
      o["tick"] = d.tickMs;
      o["long"] = d.longMs;
      o["min"] = d.minPct;
      o["max"] = d.maxPct;
      o["gamma"] = d.gamma;
      o["fade"] = d.fadeMs;
    } else {
      o["mode"] = d.mode == SW_LATCH ? "latch" : d.mode == SW_FOLLOW ? "follow" : "push";
      o["ha"] = d.haLight ? "light" : "switch";
    }
    o["restore"] = d.restore;
  }
}
