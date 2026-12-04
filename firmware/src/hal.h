// Hardware access layer for the 4-channel LED dimmer (fixed, not configurable).
#pragma once
#include <stdint.h>
#include "hw_map.h"

namespace hal {

struct Chip {
  const char* name;
  uint8_t addr;
  bool online;
};

void begin(uint16_t pwmFreq);
void setPwmFrequency(uint16_t hz);
uint16_t pwmFrequency();
uint8_t pwmBits();                  // PWM resolution in use (depends on the frequency)
// Read the input expander, debounce. Call every ~10 ms.
void poll(uint32_t now);
const bool* inputs();               // N_IN debounced states, true = active (pressed)
// Set output duty 0..1. Buffered, written by flush().
void setOutput(uint8_t out, float duty);
void flush();
void statusLed(bool on);
int chipCount();
const Chip& chip(int i);

}  // namespace hal
