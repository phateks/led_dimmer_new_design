// PC unit tests for the hardware-independent parts (logic + config validation).
// Build: g++ -std=c++17 -I src -I <ArduinoJson>/src test/host/test_main.cpp src/logic.cpp src/hw_map.cpp src/config_json.cpp -o ldtest
#include <cstdio>
#include <cstring>
#include <cmath>
#include "logic.h"
#include "config.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

static float outs[N_OUT];
static int changes = 0;
static void onOut(uint8_t o, float d, void*) { outs[o] = d; }
static void onCh(int, void*) { ++changes; }

struct Sim {
  Engine e;
  bool in[N_IN] = {};
  uint32_t t = 1000;
  Sim(const std::vector<DevCfg>& d) {
    e.setCallbacks(onOut, onCh, nullptr);
    memset(outs, 0, sizeof outs);
    e.configure(d);
    e.onInputs(in, t);
  }
  void step(uint32_t ms) {
    for (uint32_t k = 0; k < ms; k += 10) { t += 10; e.onInputs(in, t); e.tick(t); }
  }
  void press(uint8_t x, uint32_t ms) { in[x] = true; step(ms); in[x] = false; step(20); }
};

static uint8_t I(const char* s) { return parseInput(s); }
static uint8_t O(const char* s) { return parseOutput(s); }
static bool near(float a, float b) { return fabsf(a - b) < 0.002f; }

int main() {
  // ---- hw map
  CHECK(I("IN1") == 0 && I("in8") == 7 && I("IN9") == IN_NONE && I("IN0") == IN_NONE && I("X1") == IN_NONE);
  CHECK(O("CH1") == 0 && O("ch4") == 3 && O("CH5") == OUT_NONE && O("PW1") == OUT_NONE);
  char b[8];
  CHECK(!strcmp(inputName(7, b, 8), "IN8") && !strcmp(outputName(2, b, 8), "CH3"));

  // ---- factory defaults: 4 dimmers, IN1/IN2 -> CH1 ... IN7/IN8 -> CH4
  {
    auto d = defaultDevices();
    CHECK(d.size() == 4);
    CHECK(d[0].out == 0 && d[0].inA[0] == I("IN1") && d[0].inB[0] == I("IN2"));
    CHECK(d[3].out == 3 && d[3].inA[0] == I("IN7") && d[3].inB[0] == I("IN8"));
    CHECK(d[2].type == DT_DIMMER && near(d[2].gamma, 2.0f));
  }

  // ---- two-button dimmer: short press toggles, long press ramps, down never switches off
  {
    DevCfg d; d.fadeMs = 0; d.id = "ch1"; d.type = DT_DIMMER; d.out = O("CH1"); d.inA = {I("IN1")}; d.inB = {I("IN2")};
    Sim s({d});
    s.press(I("IN1"), 100);
    CHECK(near(outs[0], 1.0f));           // on at 100 %
    s.press(I("IN2"), 1500);              // hold down ~1.1 s of ramp -> ~11 steps of 5 %
    CHECK(outs[0] > 0.3f && outs[0] < 0.6f);
    s.press(I("IN2"), 5000);              // long hold: stops at the minimum step, stays on
    CHECK(s.e.state(0).on && near(s.e.state(0).level, 0.05f));
    s.press(I("IN1"), 100);               // short press up = toggle off
    CHECK(outs[0] == 0 && !s.e.state(0).on);
    s.press(I("IN1"), 100);               // back on at the remembered level
    CHECK(near(s.e.state(0).level, 0.05f) && outs[0] > 0);
  }
  // ---- long press "up" while off: starts from the minimum step and ramps up
  {
    DevCfg d; d.fadeMs = 0; d.id = "ch2"; d.type = DT_DIMMER; d.out = O("CH2"); d.inA = {I("IN3")}; d.inB = {I("IN4")};
    Sim s({d});
    s.press(I("IN3"), 1000);
    CHECK(s.e.state(0).on && s.e.state(0).level > 0.2f && s.e.state(0).level < 0.5f);
    s.press(I("IN4"), 1000);   // "down" while on dims
    CHECK(s.e.state(0).level < 0.2f);
  }
  // ---- single-button dimmer alternates direction
  {
    DevCfg d; d.fadeMs = 0; d.id = "ch3"; d.type = DT_DIMMER; d.out = O("CH3"); d.inA = {I("IN5")};
    Sim s({d});
    s.e.command(0, 1, 0.5f);
    s.press(I("IN5"), 900);
    float l1 = s.e.state(0).level;
    s.press(I("IN5"), 900);
    float l2 = s.e.state(0).level;
    CHECK((l1 > 0.5f) != (l2 > l1));      // second hold goes the other way
  }
  // ---- gamma + min/max mapping
  {
    DevCfg d; d.fadeMs = 0; d.id = "ch4"; d.type = DT_DIMMER; d.out = O("CH4"); d.minPct = 10; d.maxPct = 90; d.gamma = 2.0f;
    Sim s({d});
    s.e.command(0, 1, 0.5f);
    CHECK(near(outs[3], 0.10f + 0.80f * 0.25f));
    s.e.command(0, 0, -1);
    CHECK(outs[3] == 0);
  }
  // ---- soft start / stop (fade): output follows the state at 100 % per fadeMs, state changes at once
  {
    DevCfg d; d.id = "f"; d.type = DT_DIMMER; d.out = O("CH1"); d.inA = {I("IN1")}; d.inB = {I("IN2")};
    d.gamma = 1.0f; d.fadeMs = 1000;
    Sim s({d});
    s.press(I("IN1"), 100);               // on (at release): state on at 100 % right away, output just started
    CHECK(s.e.state(0).on && outs[0] > 0.0f && outs[0] < 0.1f);
    s.step(1000);
    CHECK(near(outs[0], 1.0f));           // reaches 100 % (and stays on: the 14-bit LEDC bug is in hal, not here)
    s.e.command(0, -1, 0.5f);             // 100 -> 50 % takes ~500 ms
    s.step(250);
    CHECK(outs[0] > 0.7f && outs[0] < 0.8f);
    s.step(300);
    CHECK(near(outs[0], 0.5f));
    s.e.command(0, 0, -1);                // soft stop
    CHECK(!s.e.state(0).on && outs[0] > 0.45f);
    s.step(600);
    CHECK(outs[0] == 0);
  }
  // ---- fade 0 = instant, switches never fade
  {
    DevCfg d; d.id = "g"; d.type = DT_DIMMER; d.out = O("CH2"); d.fadeMs = 0;
    DevCfg w; w.id = "w"; w.type = DT_SWITCH; w.out = O("CH3"); w.fadeMs = 1000;
    Sim s({d, w});
    s.e.command(0, 1, 0.6f);
    s.e.command(1, 1, -1);
    CHECK(outs[1] > 0 && outs[2] == 1.0f);
  }

  // ---- switch on a channel (push button, 2 places)
  {
    DevCfg d; d.fadeMs = 0; d.id = "sw"; d.type = DT_SWITCH; d.out = O("CH2"); d.inA = {I("IN5"), I("IN6")}; d.mode = SW_PUSH;
    Sim s({d});
    s.press(I("IN5"), 100);
    CHECK(outs[1] == 1);
    s.press(I("IN6"), 100);
    CHECK(outs[1] == 0);
  }

  // ---- config validation
  {
    Config def, c;
    std::string err;
    JsonDocument j;
    deserializeJson(j, R"({"devices":[{"id":"a","type":"dimmer","out":"CH1","in":["IN1"],"in2":["IN2"]},
                                      {"id":"b","type":"dimmer","out":"CH1","in":["IN3"]}]})");
    CHECK(!configFromJson(j.as<JsonVariantConst>(), def, c, err) && err.find("CH1") != std::string::npos);
    deserializeJson(j, R"({"devices":[{"id":"a","type":"dimmer","out":"CH5"}]})");
    CHECK(!configFromJson(j.as<JsonVariantConst>(), def, c, err));
    deserializeJson(j, R"({"devices":[{"id":"a","type":"dimmer","out":"CH2","in":["IN1"],"in2":["IN1"]}]})");
    CHECK(!configFromJson(j.as<JsonVariantConst>(), def, c, err));
    deserializeJson(j, R"({"devices":[{"id":"a","out":"CH2","in":["IN9"]}]})");
    CHECK(!configFromJson(j.as<JsonVariantConst>(), def, c, err));
    deserializeJson(j, R"({"devices":[{"id":"a","out":"CH1","fade":99999},{"id":"b","out":"CH2"}]})");
    CHECK(configFromJson(j.as<JsonVariantConst>(), def, c, err) && c.devs[0].fadeMs == 10000 && c.devs[1].fadeMs == 1000);
    deserializeJson(j, R"({"sys":{"pwmFreq":50000},"net":{"ssid":"x","pass":"p"}})");
    CHECK(configFromJson(j.as<JsonVariantConst>(), def, c, err) && c.sys.pwmFreq == 20000 && c.net.ssid == "x");

    // round trip, passwords redacted but kept from the old config
    def.devs = defaultDevices();
    def.mqtt.pass = "secret";
    JsonDocument out;
    configToJson(def, out.to<JsonObject>(), true);
    CHECK(out["mqtt"]["pass"] == "" && out["mqtt"]["passSet"] == true);
    out["mqtt"].remove("pass");  // the UI drops redacted secrets before a restore
    Config back;
    CHECK(configFromJson(out.as<JsonVariantConst>(), def, back, err));
    CHECK(back.mqtt.pass == "secret" && back.devs.size() == 4 && back.devs[1].inB[0] == I("IN4"));
  }

  printf(fails ? "%d FAILED\n" : "all tests passed\n", fails);
  return fails ? 1 : 0;
}
