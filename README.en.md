# Samsung Galaxy S10+ (beyond2lte, BCM4375b1) — internal Wi-Fi monitor mode

[Русская версия](README.md)

Internal Wi-Fi monitor mode on a Samsung Galaxy S10+ **without an external USB adapter**,
plus WPA2 handshake capture and offline cracking — on LineageOS 23.2 + Magisk + Kali NetHunter.

## Status

| Capability | Status | How |
|---|---|---|
| Monitor mode on the internal radio (radiotap, beacons, data) | ✅ | Samsung `bcmdhd_mon.bin_b1` + `dhd` driver |
| WPA2 handshake capture | ✅ | `radiotap0` → pcap → 4 EAPOL frames |
| Offline dictionary attack (`aircrack-ng`) | ✅ | verified on a private test bench |
| Frame injection (deauth) | ⚠️ | nexmon firmware only, ioctl `408` |
| Monitor + injection at the same time | ❌ | different firmware images, see below |

## Requirements

- Samsung **Galaxy S10+** SM-G975F (beyond2lte, Exynos 9820), Wi-Fi chip **BCM4375b1**
  (the repository name `s10-wifi-monitor` is shorthand; the target device is **S10+**, not S10/S10e)
- LineageOS 23.2 (Android 16), Magisk 30.7, NetHunter kernel 4.14.356-v0lk3n
- Samsung monitor firmware **18.41.117 (B1 Monitor)** at `/vendor/firmware/bcmdhd_mon.bin_b1`
- **Original (unpatched) kernel** — a "NOP the FRAME_802_11 check" patch breaks RX, see docs/FINDINGS.md

## Install

1. Magisk module `magisk/dhdmon` — loads the Samsung monitor firmware at boot
   (`firmware_path=bcmdhd_mon.bin`; the driver appends `_b1` itself).
2. Magisk module `magisk/wlcmon` — installs `wlcmon2` into `/system/bin`.
3. For the nexmon path: install a nexmon module (e.g. `nexmon-s10.zip`) and `magisk/nxfix`,
   which adds `libnexmon.so` to `/system/lib64` (64-bit `airodump-ng`/`aireplay-ng` cannot
   preload it from `/system/lib`).
4. Reboot.

## Usage

### Monitor + handshake (Samsung firmware)

```sh
# on the phone, from a root context with CAP_NET_ADMIN (Magisk service.sh or su)
wlcmon2 sdump 120 /data/local/tmp/mon.pcap 11
```

While capturing, make a client reconnect, e.g. from another phone:

```sh
adb shell svc wifi disable; sleep 5; adb shell svc wifi enable
```

Crack:

```sh
aircrack-ng -w rockyou.txt -b <BSSID> mon.pcap
```

### Injection (nexmon firmware)

```sh
wlcmon2 inject c00000000025d3d01165889e968ac70e889e968ac70e00000700
```

ioctl `408` buffer layout: `[u16 len][pad][type=0] + 802.11 frame`
(`type=0` means the firmware prepends a dummy radiotap header).

### Monitor through nexmon + shim

```sh
wlcmon2 monup 0x100B
LD_PRELOAD=/system/lib64/libnexmon.so airodump-ng wlan0
```

## Known limitations

- Monitor mode and injection **are not available at the same time** on the internal radio:
  full RX only works with the Samsung monitor firmware, TX injection only with nexmon firmware.
- The nexmon monitor build here forwards only ACK/RTS frames (no beacons, no data, no EAPOL),
  which is why handshake capture uses the Samsung firmware.
- Patching the driver to ignore `FRAME_802_11` is **harmful**: Ethernet frames enter the monitor
  path and are parsed as radiotap, producing garbage.
- An external USB adapter (AR9271/RTL8821AU/8812AU) removes all these constraints,
  but the goal of this project was to avoid one.

See [docs/FINDINGS.md](docs/FINDINGS.md) and [docs/ROADMAP.md](docs/ROADMAP.md).

## Legal

Own networks only, with the owner's consent. Unauthorized Wi-Fi auditing is illegal.

## License

GPL-3.0 for the helper code; nexmon is GPL-3.0, (c) SEEMOO Lab, TU Darmstadt.
