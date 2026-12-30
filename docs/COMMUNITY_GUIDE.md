# GDFU radio updates (Hungarian profile): step by step

[Magyar változat](COMMUNITY_GUIDE_HU.md)

This guide puts the GDFU bootloader on a MeshCore/ZephCore repeater and on a companion, so you can later update the
repeater's firmware **over the radio** instead of climbing up to it.

> **Status.** Installing the bootloaders over USB has been done on real hardware: a RAK3401 + RAK13302 1 W repeater
> and a Wio Tracker L1 companion, both coming from OTAFIX, both kept their settings. Entering and leaving the proxy
> also works. **One firmware update over the radio has been done** (350 KB in about 2 minutes, from line of sight):
> treat part 4 as young and keep USB access to the repeater for now.

## How it fits together

```
Phone app ──BLE──> Proxy (your companion in proxy mode) ──869.250 MHz radio──> Repeater (in DFU mode)
```

- **Repeater bootloader** (`<board>_repeater-<version>_868_…`): replaces the repeater's bootloader. The repeater runs
  MeshCore/ZephCore as before; when asked, it waits for firmware over the radio instead of Bluetooth.
- **Companion Bootloader** (`<board>_companion-<version>_…`): replaces the bootloader of a companion you already own
  (Wio Tracker L1, Heltec T114, RAK3401). Your companion firmware stays; on request the board becomes a radio proxy.
- **App**: "GFSK DFU Firmware Updater" (Google Play / App Store). It picks the target and sends the firmware file.

The Hungarian profile (the app's "868" profile) is **869.250 MHz, GFSK 125 kbps, 250 kHz channel**. It only talks to
bootloaders built from this fork: the repeater and the proxy must both come from it. Checking that this frequency,
power and duty cycle are legal where you transmit is your responsibility. One update keeps the proxy transmitting for
roughly half a minute.

## What you need

- The repeater, with USB reachable for the install (directly, or through a computer such as a Raspberry Pi next to it).
- A companion board for the proxy: Wio Tracker L1 (not the **Pro 1W**), Heltec T114 or RAK3401.
- A computer with Python 3 and `adafruit-nrfutil`: `pip install adafruit-nrfutil`.
- The files:
  - repeater bootloader: `<board>_repeater-<version>_868_nosd.zip` (for a RAK3401: `wiscore_rak3401_repeater-…`);
  - Companion Bootloader: `<board>_companion-<version>_nosd.zip`;
  - **the firmware `.zip` currently running on each board** (MeshCore/ZephCore). You need it during the install.

## Settings and identity

Nothing in this guide erases the node's identity, contacts or settings: they are stored in a part of the flash none of
these steps touch. The firmware itself is erased once, during the first install (part 1), and you put it straight back.

## 1. Why the first install needs two commands

Most boards ship with an Adafruit-based bootloader (stock Adafruit, or OTAFIX). When such a bootloader receives a new
bootloader, it writes it over the start of the firmware, whatever tool sends it. So the firmware is gone after the
first command.

The GDFU bootloader handles this: when it finds no firmware and the USB port has power, it offers USB update mode for
**60 seconds**. You send the firmware to the same port in that window and the board is back as it was, now on the GDFU
bootloader. Later bootloader updates over USB keep the firmware.

To see what you have now: `get bootloader.ver` on the CLI, or the `INFO_UF2.TXT` file on the board's USB drive.
If it already starts with `gdfu-`, the second command is not needed, but does no harm.

## 2. Install the repeater bootloader (USB)

1. Close everything that holds the repeater's serial port (MeshCore apps, MQTT bridges, terminals).
2. Find the port: `/dev/ttyACM0` on Linux / Raspberry Pi, `COMx` on Windows (Device Manager → Ports).
3. Run the two commands **one right after the other**:

   ```bash
   adafruit-nrfutil dfu serial --package <board>_repeater-<version>_868_nosd.zip -p /dev/ttyACM0 -b 115200 --singlebank --touch 1200
   sleep 4
   adafruit-nrfutil dfu serial --package <your-repeater-firmware>.zip -p /dev/ttyACM0 -b 115200 --singlebank
   ```

   The first one restarts the board into its bootloader (`--touch 1200`) and installs the new bootloader in about
   5 seconds. The board comes back on the same port a few seconds later, without a USB drive: that is the 60-second
   window. The second one, **without** `--touch`, puts the firmware back (about 30 seconds).
4. Check on the CLI: `ver` answers with your firmware, `get bootloader.ver` with `gdfu-<version>`, and `get radio` /
   `get tx` are unchanged.

Reference run (RAK3401 + RAK13302 from OTAFIX, through a Raspberry Pi): bootloader 5 s, port back after 3 s, firmware
29 s, node back on the mesh 85 s after it was taken off.

**Missed the window?** After 60 seconds a repeater without firmware switches to radio update mode and the USB port
disappears. Either send the firmware over the radio (part 4), or double-press the reset button: that brings USB update
mode back, with no time limit, and you run the second command again.

## 3. Install the Companion Bootloader (USB)

Same two commands, with the companion's files. On Windows, for example:

```powershell
adafruit-nrfutil dfu serial --package wio_tracker_l1_companion-<version>_nosd.zip -p COM5 -b 115200 --singlebank --touch 1200
adafruit-nrfutil dfu serial --package <your-companion-firmware>.zip -p COM5 -b 115200 --singlebank
```

The port number can change between the bootloader and the firmware: if the second command does not find the port,
look it up again and repeat it within the 60 seconds. Reference run (Wio Tracker L1 from OTAFIX): bootloader 3 s, port
back after 4 s, firmware 33 s, all 351 contacts kept.

What changes on the companion: the **UF2 drive is gone** (it no longer fits next to the proxy). Flash firmware from its
`.zip` with `adafruit-nrfutil` from now on; `--touch 1200` and the double reset still work.

## 4. Update a repeater over the radio (experimental)

1. **Put the repeater into update mode**: `start ota` on its CLI (USB, or remote admin over the mesh). The firmware
   still says "BLE DFU", but the GDFU bootloader listens on the radio. The repeater stops repeating now. If no update
   starts within 10 minutes, it returns to its firmware by itself.
2. **Start the proxy** on the companion, one of:
   - `start gdfu.proxy` on the CLI (ZephCore builds that have this command);
   - ZephCore menu: System → Device → **GDFU proxy**;
   - hold the user button while resetting the board.

   The screen shows the proxy page. USB is off while the proxy runs.
3. **Open the app** and connect to `GDFU 0x…`. The proxy starts on profile **868** (869.250 MHz); check that the app shows it, and select it if not.
4. The repeater's beacon appears within about 5 seconds (with its board name). Select it.
5. Send the repeater's **firmware** `.zip` (application package). Expect about a minute for a 350 KB image.
6. After the update the repeater boots its new firmware. Check `ver`.

**Leaving the proxy:** hold the user button for a moment while no update is running, or wait: it returns to the
companion firmware after 10 minutes with no app connected, or 1 minute after a completed update. A reset also works.

## 5. Updating the bootloader itself later

- **Over USB (recommended):** the repeater's `_nosd.zip` with the single first command of part 2. The firmware stays,
  so no second command.
- **Over the radio:** only the `_s140_….zip` package is accepted (the `_nosd.zip` is refused before anything is
  erased). It **erases the firmware**: send the firmware over the radio straight after, in a second session. Only
  use it when USB is not possible, and never with a package for another board or band: a repeater on the wrong band
  can no longer be heard, and only USB or SWD on site recovers it.

## Troubleshooting

| What you see | What to do |
|---|---|
| No `gdfu-` in `get bootloader.ver` after part 2 | The first command did not run: check the port and that nothing else held it |
| Second command: port not found | Look up the port again (it can change), retry within 60 s; else double reset |
| Repeater silent, USB gone, after an install | It is waiting for firmware over the radio: part 4, or double reset on site |
| `start ota` given, nothing to update | Wait 10 minutes: the repeater returns to its firmware |
| Repeater gone after `start ota`: no beacon, no USB, not back after 10 min | Builds before the fix of 2026-12-18 could hang when the radio failed to start: reset or power-cycle it; it boots its firmware |
| Update stopped midway | The repeater keeps waiting: start the update again from the app |
| Companion stuck in the proxy | Hold the button briefly, or wait 10 minutes, or reset |
| Companion without firmware after part 3 | Double reset, then flash the firmware `.zip` |
| Bootloader itself broken | SWD programmer on site |

## Notes for specific boards

- **All boards** transmit at 22 dBm by default; on a RAK3401 + RAK13302 (1 W) that is the module's full output. The
  app can lower it. Check that this power is legal where you transmit.
- **RAK3401 + RAK13302 (1 W):** the bootloader switches on the module's PA supply itself.
- **Wio Tracker L1 Pro 1W:** not supported by this image.
