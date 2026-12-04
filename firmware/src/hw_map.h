// Fixed hardware map of the 4-channel LED dimmer (KiCad project led_dimmer_new_design).
// This file describes what physically exists. The user configuration can only
// reference these channels; it can never add or change them.
#pragma once
#include <stdint.h>
#include <stddef.h>

// Inputs  IN1..IN8 : push buttons on J11 (MCP23017), active low
// Outputs CH1..CH4 : low-side MOSFET PWM channels (J1..J4)
constexpr uint8_t N_IN = 8;
constexpr uint8_t N_OUT = 4;
constexpr uint8_t OUT_NONE = 0xFF;
constexpr uint8_t IN_NONE = 0xFF;

// Parse "IN3", "CH2" (case-insensitive). Returns linear index or IN_NONE / OUT_NONE.
uint8_t parseInput(const char* s);
uint8_t parseOutput(const char* s);
// Write the channel name into buf ("IN3"). Returns buf.
const char* inputName(uint8_t lin, char* buf, size_t n);
const char* outputName(uint8_t lin, char* buf, size_t n);

// Every channel is a PWM MOSFET: all of them can dim.
inline bool outputDimmable(uint8_t lin) { return lin < N_OUT; }
