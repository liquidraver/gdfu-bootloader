#include <assert.h>
#include <stdio.h>

#include "gdfu_radio_profile.h"

int main(void)
{
  // Profile table matches the compiled-in values the target has always used.
  assert(gdfu_profile_frequency_hz(1u) == 433175000u);
  assert(gdfu_profile_frequency_hz(2u) == 869250000u); // this fork: Hungarian 250 kHz channel
  assert(gdfu_profile_frequency_hz(3u) == 915000000u);
  assert(gdfu_profile_frequency_hz(0u) == 0u);
  assert(gdfu_profile_frequency_hz(4u) == 0u);
  assert(gdfu_profile_valid(1u) && gdfu_profile_valid(3u));
  assert(!gdfu_profile_valid(0u) && !gdfu_profile_valid(4u));

  // CalibrateImage bands per SX1262 datasheet table 9-2.
  gdfu_cal_image_t cal = gdfu_profile_cal_image(1u);
  assert(cal.lo == 0x6B && cal.hi == 0x6F);
  cal = gdfu_profile_cal_image(2u);
  assert(cal.lo == 0xD7 && cal.hi == 0xDB);
  cal = gdfu_profile_cal_image(3u);
  assert(cal.lo == 0xE1 && cal.hi == 0xE9);

  // RF frequency register: freq * 2^25 / 32 MHz, no 32-bit overflow.
  assert(gdfu_profile_rf_reg(433175000u) == 454216908u);
  assert(gdfu_profile_rf_reg(915000000u) == 959447040u);

  assert(gdfu_profile_rf_reg(869250000u) == 911474688u);

  // Profiles 1 and 3 keep the upstream modulation; profile 2 is 125 kbps in 234.3 kHz.
  gdfu_modulation_t m = gdfu_profile_modulation(1u);
  assert(m.bitrate_bps == 80000u && m.deviation_hz == 28000u && m.rx_bandwidth_hz == 187200u);
  assert(m.rx_bandwidth_reg == 0x12 && m.preamble_bits == 32u);
  m = gdfu_profile_modulation(3u);
  assert(m.bitrate_bps == 80000u && m.rx_bandwidth_reg == 0x12);
  m = gdfu_profile_modulation(2u);
  assert(m.bitrate_bps == 125000u && m.deviation_hz == 31250u && m.rx_bandwidth_hz == 234300u);
  assert(m.rx_bandwidth_reg == 0x0A && m.preamble_bits == 48u);
  // Occupied bandwidth (Carson, 2*fdev + bitrate) fits inside the 250 kHz channel and the rxBw.
  assert(2u * m.deviation_hz + m.bitrate_bps <= 200000u && 2u * m.deviation_hz + m.bitrate_bps < m.rx_bandwidth_hz);

  assert(gdfu_tx_power_valid(10u) && gdfu_tx_power_valid(22u));
  assert(!gdfu_tx_power_valid(9u) && !gdfu_tx_power_valid(23u));
  puts("gdfu_radio_profile ok");
  return 0;
}
