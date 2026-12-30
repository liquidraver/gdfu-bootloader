# Hungarian profile and the BlueLake test

How to build this fork's Hungarian profile, put it on BlueLake (RAK3401 + RAK13302 1 W, ZephCore repeater), and update
ZephCore over the radio. Calculated, not yet measured: the first run on BlueLake is the hardware test.

## What is different in this fork

| | Upstream profile 2 | This fork's profile 2 |
|---|---|---|
| Frequency | 864.100 MHz | **869.250 MHz** (250 kHz channel, 869.125–869.375) |
| Modulation | GFSK 80 kbps, ±28 kHz | GFSK **125 kbps, ±31.25 kHz** (~190 kHz occupied) |
| RX bandwidth | 187.2 kHz | 234.3 kHz |
| Radio between packets | TCXO off, ~5 ms start per TX/RX | TCXO on, 0.5 ms guard before each TX |

Profiles 1 (433) and 3 (915) are unchanged and still talk to upstream devices. Profile 2 talks **only** to this fork:
the target (BlueLake) and the proxy (a Companion Bootloader) must both be built from it. Packages keep the `_868`
band marker, and the GDFU app still calls the profile "868"; the companion reports the real frequency.

RAK3401 changes (all profiles): WB_IO2 (P1.02) powers the RAK13302's 5 V PA boost and the `0x08B5` register patch is
set. Every board, BlueLake included, transmits at SX1262 22 dBm by default (the RAK13302's full output, as MeshCore
drives it); a build can cap it with `GDFU_BOARD_MAX_TX_POWER_DBM=<10..22>` on the make line.

Regulatory limits for 869.125–869.375 MHz are yours to check (power, duty cycle, social-alarm channels around
869.2 MHz). One update keeps the proxy transmitting for roughly 25 s.

## Expected time

BlueLake's 350 KB ZephCore image: ~1,825 frames of 192 bytes, ~22 ms each → **~40 s transfer, ~1 minute total**
with erase and reboot. Every lost frame adds 2 s (ACK timeout).

## 1. Build

Needs `arm-none-eabi-gcc` (CI uses 12.3.Rel1), Python 3 with `intelhex`, and `adafruit-nrfutil`.

```bash
git submodule update --init --recursive
# Target: BlueLake
make BOARD=wiscore_rak3401 GFSK_DFU_REPEATER=1 GDFU_PROFILE=2 all
# Proxy: a second nRF52840 + SX1262 board (heltec_t114, wio_tracker_l1, or another wiscore_rak3401)
make BOARD=heltec_t114 GFSK_DFU_COMPANION=1 all
```

### On Windows (no WSL)

Build from a native drive, not through WSL: WSL reaches `C:`/`D:` over a network-style file share and every `make`
runs `git status` over the ~26,000 vendored files, so it crawls. Native set-up:

- MSYS2 (`C:\msys64`) for `make`, `sh` and a host `gcc` (`pacman -S make mingw-w64-x86_64-gcc`).
- Arm GNU Toolchain **12.3.Rel1** for Windows (`arm-gnu-toolchain-12.3.rel1-mingw-w64-i686-arm-none-eabi.zip` from
  developer.arm.com), unzipped anywhere, e.g. `C:\Users\<you>\tools\`.
- `python3 -m pip install --ignore-installed intelhex adafruit-nrfutil`: MSYS `make` does not see Python's per-user
  package folder, so install into the interpreter itself.

Then, from Git Bash in the repository:

```bash
export PATH="/c/Users/<you>/tools/arm-gnu-toolchain-12.3.rel1-mingw-w64-i686-arm-none-eabi/bin:/c/msys64/usr/bin:$PATH"
make BOARD=wiscore_rak3401 GFSK_DFU_REPEATER=1 GDFU_PROFILE=2 -j8 all
```

A target build takes about 30 s. Python tests on Windows need `PYTHONUTF8=1`.

Outputs, in `_build/build-<board>-…/`:

- `wiscore_rak3401_repeater-<version>_868_nosd.zip`: bootloader only, for USB serial (step 3).
- `wiscore_rak3401_repeater-<version>_868_s140_6.1.1.zip`: SoftDevice + bootloader, for radio updates later.
- `heltec_t114_companion-<version>_nosd.zip` (or your proxy board's): the proxy.

## 2. Before touching BlueLake

On the Pi (`ssh -i ~/.ssh/<pi-key> <user>@<pi-address>`):

```bash
sudo systemctl stop diagpush mctomqtt
~/nodecli.py /dev/ttyACM0 "ver" "get bootloader.ver"
```

BlueLake reported `0.9.2-OTAFIX2.2-BP1.3` on 2026-12-18. **OTAFIX (and any Adafruit-based bootloader) writes the new
bootloader over the start of ZephCore**, whatever tool sends it, so ZephCore is lost on this first install. Identity
and settings (`0xD0000`–`0xF4000`) survive. The new bootloader then sees no firmware, and because the Pi powers the
USB port it offers USB serial DFU for 60 seconds: the Pi sends ZephCore straight back. Proven on the Wio, which had the
same OTAFIX build (log below). Have the ZephCore zip already on the Pi.

## 3. Install the bootloader on BlueLake (USB, from the Pi)

```bash
scp -i ~/.ssh/<pi-key> wiscore_rak3401_repeater-<version>_868_nosd.zip <user>@<pi-address>:~/
# on the Pi, services still stopped. Both commands back to back:
~/.local/bin/adafruit-nrfutil dfu serial --package ~/wiscore_rak3401_repeater-<version>_868_nosd.zip \
  -p /dev/ttyACM0 -b 115200 --singlebank --touch 1200
sleep 4    # the MBR copies the bootloader, the new one enumerates CDC-only (no drive)
~/.local/bin/adafruit-nrfutil dfu serial --package ~/<bluelake-zephcore>.zip -p /dev/ttyACM0 -b 115200 --singlebank
sleep 8
~/nodecli.py /dev/ttyACM0 "ver" "get bootloader.ver" "get radio" "get tx"
sudo systemctl start mctomqtt diagpush
```

No `--touch` on the second command: the board is already in the bootloader. `get bootloader.ver` should answer
`gdfu-<version>`, and radio/tx should be unchanged. If the second command missed the 60 s window, BlueLake is
beaconing for radio DFU on 869.250 MHz: send ZephCore from the Wio proxy (step 5). From now on bootloader updates over
USB keep ZephCore.

Run on 2026-12-18 (same two commands, scripted so the second follows as soon as `/dev/ttyACM0` is back):

| Time (UTC) | Event |
|---|---|
| 07:48:06 | Services stopped (BlueLake off the mesh from here) |
| 07:48:14 | Bootloader `_868_nosd.zip` sent with `--touch 1200` (OTAFIX `0.9.2-OTAFIX2.2-BP1.3`) |
| 07:48:19 | "Device programmed" |
| 07:48:22 | `/dev/ttyACM0` back (`239a:002a`): the USB rescue window |
| 07:48:23 | ZephCore `…1.19.2b.zip` sent, no touch |
| 07:48:52 | "Device programmed" (29 s) |
| 07:49:02 | `ver` 1.19.2-zephcore+lbtlog, `get bootloader.ver` `gdfu-2026.12.4-rc1-dirty`, radio 869.618,62.5,7,5, tx 17, cad.ceiling 15, rxduty 0, clock right |
| 07:49:20 | Services started; receiving, repeating and publishing to CoreScope by 07:49:33 |

Off the mesh for about 85 s, of which the two transfers took 35 s.

### 2026-12-18 incident: radio never started

The first Companion Bootloader on the Wio showed `ERR 13 S4`: a radio command buffer added in this fork (`s_standby_rc`)
was `const`, so it sat in flash, and SPIM EasyDMA refuses flash buffers. Every radio set-up stopped at its first
command, on the Wio and on BlueLake. A `start ota` sent to BlueLake at 08:03 UTC then hung its bootloader (no radio,
no USB, no timeout) until a reset at 08:24. Fixed: the buffer is in RAM (test `test_spi_command_buffers_live_in_ram`),
the proxy screen shows the failing step (`ERR 13 S<n>`, `B` = BUSY high), and a repeater whose radio fails to start
retries three times and then resets. BlueLake got the fixed bootloader at 08:27 UTC from the Pi (`_nosd.zip` with
`--touch 1200`, single command, ZephCore and settings kept, off the mesh about 30 s).

## 4. Set up the proxy (Wio Tracker L1 keeping ZephCore)

The Companion Bootloader replaces only the Wio's bootloader. USB serial DFU (double-reset, `--touch 1200`) stays; the
UF2 drag-and-drop drive goes, so flash ZephCore from its `.zip` from now on. A stock Wio also has OTAFIX, so the same
two-command install applies. Done on 2026-12-18 (COM numbers are this PC's):

```powershell
# 1200-baud touch (or double-reset): the OTAFIX bootloader shows the TRACKER L1 drive and a CDC port (here COM3)
adafruit-nrfutil dfu serial --package wio_tracker_l1_companion-<version>_nosd.zip -p COM3 -b 115200 --singlebank
# 3-4 s later the new bootloader is on COM3 again, CDC only, no drive: send ZephCore within 60 s
adafruit-nrfutil dfu serial --package zephyr.zip -p COM3 -b 115200 --singlebank
```

| Time (UTC) | Event |
|---|---|
| 07:02:19 | Bootloader zip sent to OTAFIX on COM3 |
| 07:02:22 | "Device programmed" (3 s) |
| 07:02:26 | COM3 back, no UF2 drive: the USB rescue window |
| 07:02:32 | ZephCore zip sent |
| 07:03:05 | "Device programmed" (33 s, 488 KB zip) |
| 07:03:13 | ZephCore on COM45: `gdfu-2026.12.4-rc1-dirty`, 351 contacts, radio and TX unchanged |
| 07:03:44 | `start gdfu.proxy`: "OK - rebooting to GDFU proxy", USB gone |
| 07:13:50 | Back on ZephCore by itself (10 min idle, no app connected) |

Do not use this image on the Wio Tracker L1 **Pro 1W**.

Entering the proxy, any of:

- `start gdfu.proxy` on ZephCore's CLI (USB). Replies `OK - rebooting to GDFU proxy`; on a board without the
  Companion Bootloader it refuses and nothing reboots. Needs a ZephCore build with this command.
- System > Device > **GDFU proxy** on the Wio's menu (press twice to confirm).
- Hold the user button while resetting.

The screen shows the proxy page with the frequency (869.250 for profile 868). USB is off while the proxy runs. It goes
back to ZephCore by itself: hold the user button for a moment while no update runs, or leave it 10 minutes with no app
connected (1 minute after a completed update). A reset also works.

## 5. Update ZephCore over the radio

**First radio test firmware:** `D:\zephcore\build-bl-gdfutest\bluelake-GDFU-RADIO-TEST.zip` (also on the Pi as
`~/bluelake-rak3401_1watt-repeater-pktlog-rad-lbtlog-GDFU-RADIO-TEST.zip`, sha256 `7124f1b5…`). BlueLake's options
(repeater + packet_logging + radiacode + lbt_logging, S140 6.1.1), built 2026-12-18 from ZephCore dev `a7a92abb` with
the version marked: after a successful radio update `ver` answers
`1.19.2-zephcore-GDFU-RADIO-TEST+lbtlog (Build: 2026 Dec 18)`. The running image says `1.19.2-zephcore+lbtlog
(Build: 2026 Dec 17)`, so a reboot into the old firmware cannot pass for success. To go back: flash
`~/bluelake-rak3401_1watt-repeater-pktlog-rad-lbtlog-1.19.2b.zip` from the Pi as usual.


1. Put BlueLake into DFU mode: `start ota` (USB CLI on the Pi, or remote admin over the mesh). ZephCore answers
   "rebooting to BLE DFU", but with this bootloader it enters **radio** DFU. BlueLake stops repeating now; if no update
   starts within 10 minutes it boots back into ZephCore by itself.
2. Start the proxy (`start gdfu.proxy` on the Wio), open the GDFU app ("GFSK DFU Firmware Updater" on Google
   Play / App Store), connect to `GDFU 0x…`.
3. Pick profile **868** (the companion reports 869.250 MHz) and leave TX power at the default or set what your proxy
   antenna allows. BlueLake transmits at most 13 regardless.
4. BlueLake's beacon appears within 5 s (board `wiscore_rak3401`, ID 4). Select it.
5. Send an **application** package (the ZephCore `…rak3401_1watt-repeater….zip`). Not the bootloader `_s140` package
   on the first try: that one erases ZephCore.
6. Note the time and the error/retry count the app shows, then check `ver` on the Pi.

### First radio update, 2026-12-18

From the garden (line of sight to the roof), Wio Companion Bootloader proxy, iOS app, `bluelake-GDFU-RADIO-TEST.zip`
(351 KB): **2 min 01 s, 19 lost frames, success**. BlueLake rebooted at 08:58:57 UTC with
`1.19.2-zephcore-GDFU-RADIO-TEST+lbtlog (Build: 2026 Dec 18)`, settings unchanged. Getting there took three proxy fixes:
the SPI buffer in RAM, the proxy entering RX straight after its own TX (and the TCXO kept on after TX), and a 6 ms
proxy TX guard because BlueLake's bootloader of the time stopped its TCXO after every ACK (~5.3 ms before it heard
the next DATA). The lost frames (2 s each) came from that thin margin. At 09:10 UTC both boards got a build meant to
transmit at 22 dBm, but `make` had not recompiled after the header change, so it still had the 10 dBm default and
the 13 dBm RAK cap (it did keep the target's TCXO on after TX). Clean builds with the real 22 dBm default went on
both boards at 10:03 UTC. Always `make ... clean` before a build that will be flashed.

## Recovery

| Situation | Way out |
|---|---|
| DFU entered, no update started | Wait 10 minutes: it boots ZephCore |
| Update failed midway | Firmware is invalid, BlueLake keeps beaconing: start the update again from the app |
| Wrong band or broken radio, no firmware | Double-reset on the roof → USB DFU, reflash from the Pi |
| Bootloader itself broken | SWD (roof visit) |

## Things to watch on the first run

- **Lost frames**: the retry counter in the app. Many retries at good RSSI points at the turnaround timing (TCXO on,
  0.5 ms guard) and should be reported back; at poor RSSI it is the link.
- **Total time** against the ~1 minute estimate. Much slower with few retries usually means the phone's BLE link is
  the limit, not the radio.
- **BlueLake's mesh traffic** before and after: nothing in this bootloader runs once ZephCore is up.
