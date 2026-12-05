#include "hal.h"
#include <Arduino.h>
#include <Wire.h>

// ---------------------------------------------------------------------------
// Fixed pin / address map (from led_dimmer_new_design.kicad_sch)
//   MCU: ESP32-C3-WROOM-02 (4 MB flash)
//   MOSFET gates (IRLR7843, 220R series + 10k pull-down):
//     CH1 (J1, Q1) GPIO7    CH2 (J2, Q3) GPIO6
//     CH3 (J3, Q2) GPIO5    CH4 (J4, Q4) GPIO4
//   I2C: SDA GPIO0, SCL GPIO1 (external pull-ups)
//   MCP23017 0x20 (A0..A2 = GND), inputs on push-in header J11, 10k pull-ups,
//   button to GND = active:
//     IN1..IN4 = GPA0..GPA3 (J11 positions 1..4)
//     IN5..IN8 = GPB0..GPB3 (J11 positions 5..8)
//   Status LED: GPIO10 (active high). BOOT button: GPIO9 (handled in main.cpp)
// ---------------------------------------------------------------------------

namespace hal {

static const uint8_t SDA_PIN = 0, SCL_PIN = 1;
static const uint8_t STATUS_PIN = 10;
static const uint8_t MCP = 0x20;
static const uint8_t PWM_PIN[N_OUT] = {7, 6, 5, 4};
// MCP23017 GPIO bit (A = 0..7, B = 8..15) for IN1..IN8
static const uint8_t MCP_BIT[N_IN] = {0, 1, 2, 3, 8, 9, 10, 11};

enum { C_MCP, C_COUNT };
static Chip chips[C_COUNT] = {
    {"MCP23017 butoane IN1-8", MCP, false},
};

static bool raw_[N_IN];
static bool deb_[N_IN];
static uint8_t cnt_[N_IN];
static const uint8_t DEBOUNCE = 3;  // samples (x 10 ms)

static float duty_[N_OUT];
static uint32_t pwmWritten_[N_OUT];
static uint16_t freq_ = 1000;
static uint8_t bits_ = 13;
static uint32_t lastRetry_ = 0;

// ---------------------------------------------------------------- I2C utils
static bool wr8(uint8_t addr, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

static bool rd(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, n) != n) return false;
  for (uint8_t i = 0; i < n; ++i) buf[i] = Wire.read();
  return true;
}

// ---------------------------------------------------------------- PWM (LEDC)
// Highest resolution the 80 MHz LEDC clock allows at this frequency, capped at 13 bit.
// The C3 timer is 14 bit wide, but at 14 bit "fully on" does not work: Arduino-ESP32 writes
// 2^bits for 100 % and 2^14 overflows the duty register -> the channel went OFF at 100 %.
static uint8_t bitsFor(uint16_t hz) {
  uint8_t b = 1;
  while (b < 13 && (80000000UL >> (b + 1)) >= hz) ++b;
  return b;
}

static void pwmSetup() {
  bits_ = bitsFor(freq_);
  for (int i = 0; i < N_OUT; ++i) {
    ledcDetach(PWM_PIN[i]);
    ledcAttach(PWM_PIN[i], freq_, bits_);
    pwmWritten_[i] = 0xFFFFFFFF;  // force rewrite at the new resolution
  }
}

// ---------------------------------------------------------------- init
static void initChip(int i) {
  Chip& c = chips[i];
  // MCP23017: all inputs, internal pull-ups too (harmless with the 10k on the board)
  c.online = wr8(c.addr, 0x00, 0xFF) && wr8(c.addr, 0x01, 0xFF) &&  // IODIRA/B
             wr8(c.addr, 0x0C, 0xFF) && wr8(c.addr, 0x0D, 0xFF);    // GPPUA/B
}

void begin(uint16_t pwmFreq) {
  pinMode(STATUS_PIN, OUTPUT);
  digitalWrite(STATUS_PIN, LOW);
  freq_ = pwmFreq;
  for (int i = 0; i < N_OUT; ++i) duty_[i] = 0;
  pwmSetup();
  flush();
  Wire.begin(SDA_PIN, SCL_PIN, 400000);
  Wire.setTimeOut(20);
  for (int i = 0; i < C_COUNT; ++i) initChip(i);
  // Prime the debouncer with the real state (no fake edge at power-up).
  poll(millis());
  for (int i = 0; i < N_IN; ++i) { deb_[i] = raw_[i]; cnt_[i] = 0; }
}

void setPwmFrequency(uint16_t hz) {
  if (hz == freq_) return;
  freq_ = hz;
  pwmSetup();
}

uint16_t pwmFrequency() { return freq_; }
uint8_t pwmBits() { return bits_; }

// ---------------------------------------------------------------- inputs
void poll(uint32_t now) {
  if (now - lastRetry_ > 5000) {  // retry an offline expander every 5 s
    lastRetry_ = now;
    for (int i = 0; i < C_COUNT; ++i)
      if (!chips[i].online) initChip(i);
  }

  Chip& c = chips[C_MCP];
  if (c.online) {
    uint8_t ab[2];
    if (rd(c.addr, 0x12, ab, 2)) {  // GPIOA, GPIOB
      uint16_t pins = ab[0] | (ab[1] << 8);
      for (int k = 0; k < N_IN; ++k) raw_[k] = !(pins & (1 << MCP_BIT[k]));
    } else {
      c.online = false;
    }
  }
  if (!c.online)
    for (int k = 0; k < N_IN; ++k) raw_[k] = false;  // offline -> inputs inactive

  for (int i = 0; i < N_IN; ++i) {
    if (raw_[i] == deb_[i]) cnt_[i] = 0;
    else if (++cnt_[i] >= DEBOUNCE) { deb_[i] = raw_[i]; cnt_[i] = 0; }
  }
}

const bool* inputs() { return deb_; }

// ---------------------------------------------------------------- outputs
void setOutput(uint8_t out, float duty) {
  if (out >= N_OUT) return;
  if (duty < 0) duty = 0;
  if (duty > 1) duty = 1;
  duty_[out] = duty;
}

void flush() {
  uint32_t max = (1UL << bits_) - 1;  // writing max = fully on (Arduino-ESP32 3.x)
  for (int i = 0; i < N_OUT; ++i) {
    uint32_t v = (uint32_t)(duty_[i] * max + 0.5f);
    if (v == pwmWritten_[i]) continue;
    ledcWrite(PWM_PIN[i], v);
    pwmWritten_[i] = v;
  }
}

void statusLed(bool on) { digitalWrite(STATUS_PIN, on ? HIGH : LOW); }
int chipCount() { return C_COUNT; }
const Chip& chip(int i) { return chips[i]; }

}  // namespace hal
