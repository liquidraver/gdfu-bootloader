#ifndef GDFU_RADIO_PROFILE_H
#define GDFU_RADIO_PROFILE_H

#include <stdbool.h>
#include <stdint.h>

#include "gdfu_config.h"

// Runtime view of the radio profiles. The target compiles one profile in
// (GDFU_PROFILE); the proxy switches between them when the app asks.

typedef struct
{
  uint8_t lo; // SX1262 CalibrateImage freq1
  uint8_t hi; // SX1262 CalibrateImage freq2
} gdfu_cal_image_t;

// Per-profile modulation. Profiles 1 and 3 keep the upstream GDFU values; profile 2 is the
// Hungarian 869.250 MHz profile. Both ends of a profile 2 link must run this fork.
typedef struct
{
  uint32_t bitrate_bps;
  uint32_t deviation_hz;
  uint32_t rx_bandwidth_hz;
  uint8_t rx_bandwidth_reg; // SX1262 and LR1110 SetModulationParams rxBw (DSB)
  uint16_t preamble_bits;   // transmitted preamble; receivers accept any length
} gdfu_modulation_t;

bool gdfu_profile_valid(uint8_t profile);
gdfu_modulation_t gdfu_profile_modulation(uint8_t profile); // profile 1 values for an unknown profile
uint32_t gdfu_profile_frequency_hz(uint8_t profile); // 0 for an unknown profile
gdfu_cal_image_t gdfu_profile_cal_image(uint8_t profile);
uint32_t gdfu_profile_rf_reg(uint32_t frequency_hz); // SetRfFrequency argument
bool gdfu_tx_power_valid(uint8_t dbm);

#endif
