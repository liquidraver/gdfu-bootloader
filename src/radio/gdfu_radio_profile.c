#include "gdfu_radio_profile.h"

static const uint32_t s_frequency_hz[] = {
  [GDFU_PROFILE_ID_433] = 433175000u,
  [GDFU_PROFILE_ID_868] = 869250000u, // Hungary, 250 kHz channel 869.125-869.375 MHz
  [GDFU_PROFILE_ID_915] = 915000000u,
};

bool gdfu_profile_valid(uint8_t profile)
{
  return profile >= GDFU_PROFILE_MIN && profile <= GDFU_PROFILE_ID_915;
}

gdfu_modulation_t gdfu_profile_modulation(uint8_t profile)
{
  if (profile == GDFU_PROFILE_ID_868)
  {
    // 125 kbps, +-31.25 kHz (h = 0.5): ~190 kHz occupied. rxBw 234.3 kHz (0x0A) leaves room for
    // both ends' crystal error. The 48-bit preamble lasts about as long as 32 bits do at 80 kbps.
    return (gdfu_modulation_t){ GDFU_HU_BITRATE_BPS, GDFU_HU_DEVIATION_HZ, GDFU_RX_BANDWIDTH_868_HZ, 0x0A,
                                GDFU_HU_PREAMBLE_BITS };
  }
  return (gdfu_modulation_t){ GDFU_BITRATE_BPS, GDFU_DEVIATION_HZ, GDFU_RX_BANDWIDTH_433_HZ, 0x12,
                              GDFU_PREAMBLE_BITS };
}

uint32_t gdfu_profile_frequency_hz(uint8_t profile)
{
  return gdfu_profile_valid(profile) ? s_frequency_hz[profile] : 0u;
}

// SX1262 datasheet table 9-2. If a profile frequency changes, the calibration
// range must include the new frequency, here and in gdfu-proxy.
gdfu_cal_image_t gdfu_profile_cal_image(uint8_t profile)
{
  uint32_t const hz = gdfu_profile_frequency_hz(profile);
  if (hz > 900000000u) return (gdfu_cal_image_t){ 0xE1, 0xE9 }; // 902–928 MHz
  if (hz > 800000000u) return (gdfu_cal_image_t){ 0xD7, 0xDB }; // 863–870 MHz
  return (gdfu_cal_image_t){ 0x6B, 0x6F };                      // 430–440 MHz
}

uint32_t gdfu_profile_rf_reg(uint32_t frequency_hz)
{
  return (uint32_t)(((uint64_t)frequency_hz << 25) / 32000000ULL);
}

bool gdfu_tx_power_valid(uint8_t dbm)
{
  return dbm >= GDFU_MIN_TX_POWER_DBM && dbm <= GDFU_MAX_TX_POWER_DBM;
}
