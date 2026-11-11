# KNX IP Usermod

> **Deutsche Schritt-für-Schritt-Anleitung (QuinLED Dig-Next-2):** [docs/ANLEITUNG-DIG-NEXT-2-KNX.md](../../docs/ANLEITUNG-DIG-NEXT-2-KNX.md)

This usermod enables KNX/EIB integration for WLED, allowing control of LED strips and segments via KNX bus communication.

## Installation

Copy the example `platformio_override_KNX_IP.ini` to the root directory and rename it to `platformio_override.ini`.  This file should be placed in the same directory as `platformio.ini`.

## Features

- **Central Control**: Control main strip power, brightness, color, and effects via KNX
- **Per-Segment Control**: Individual KNX control for each WLED segment with configurable Group Address offsets
- **GA Conflict Detection**: Automatic validation to prevent duplicate Group Addresses
- **Bidirectional Communication**: Send and receive KNX telegrams
- **Multiple Data Types**: Support for boolean, 1-byte, 2-byte, and 3-byte KNX data types

## KNX IP Secure routing (optional)

- Settings: `secure_routing`, `backbone_key` (32 hex characters, the backbone key from ETS),
  `secure_latency_ms` (latency tolerance of the IP backbone in ETS, default 2000 ms).
- The backbone key is stored in NVS (namespace `knxsec`), not in `cfg.json`; the settings page shows
  `********` once a key is stored. An empty field deletes it.
- Outgoing routing indications are wrapped in SECURE_WRAPPER (0x0950, AES-128 CCM, session id 0);
  incoming wrappers are verified and decrypted; plain routing indications are dropped while secure routing is on.
- Timer synchronisation via TIMER_NOTIFY (0x0955) follows KNX IP Secure 03.08.09 §2.2.2.3 (port of the
  `SecureSequenceTimer` logic of xknx, https://github.com/XKNX/xknx, MIT). The KNX serial number is the MAC.
- Search requests/responses stay unencrypted. Tunneling and KNX Data Secure are not supported.
- Status on the info page: "KNX Secure" (off / waiting for timer sync / on) and the number of dropped frames.
- Host tests: `test_host/test_secure.cpp`, `test_host/test_secure_core.cpp` (see `test_host/README.md`).

## Testing

Comprehensive test suites are available in the `/test/` directory:
- **Unit Tests**: Core functionality validation
- **Integration Tests**: End-to-end testing with real KNX stack
- **GA Conflict Tests**: Address conflict detection validation

See `/test/README_TESTING.md` and `/test/GA_CONFLICT_TESTS.md` for detailed testing information.

## Debug Logging

See `README_KNX_DEBUG.md` for information on enabling detailed debug output for troubleshooting.
## Per-segment colour objects, segment status and read responses

Additions (branch `knx-segment-color`):

* **Per-segment IN objects** for colour: RGB (DPST-232-600), CCT (DPT 7.600, Kelvin),
  WW / CW (DPT 5.010) and W (DPT 5.010). Registered only if the segment has the
  matching light capability (RGB / CCT / white).
* **Per-segment status (OUT)**: Power (DPT 1.001), Brightness (DPT 5.001, segment opacity,
  0 % when off), Effect, RGB, CCT, WW, CW, W. Sent automatically when the value changes
  (polled every `max(300 ms, tx_rate_limit_ms)`); with `periodic_enabled` all segment
  status objects are re-sent periodically. (Previously the segment OUT objects were
  registered but never sent.)
* **GroupValue_Read is answered** on every central and per-segment status object
  (option `answer_read_requests`, default on) – needed so that Home Assistant,
  visualisations or wall panels get the current state after a restart.
* Segment GA scheme is unchanged: `GA(segment n) = central GA + n × (L/M/N offset)`.
  Segment 0 is always identical to the central objects.
* The GA conflict check now also covers the colour objects and the central
  CCT/WW/CW addresses; changing the segment offsets now triggers a re-registration.
* Changing the number of segments in the UI re-registers the segment objects after 1 s.

Config keys: `segment_color_objects` (bool, default true), `answer_read_requests` (bool, default true).

Note: `cct_kelvin_min` / `cct_kelvin_max` should be set to the real warm/cold white
colour temperature of the strip – Kelvin values are mapped linearly onto WLED's 0..255 CCT.

## Start/stop dimming (DPT 3.007) and switching individual sections

* **Relative dimming is a real ramp now**: "increase/decrease 100 %" starts a ramp, the STOP
  telegram (sent by KNX push buttons such as the MDT Glastaster II on release) stops it.
  Smaller step codes (50 % … 1.56 %) ramp by that amount and stop by themselves.
  Works for the central brightness (`GA in: bri_rel`), the colour temperature
  (`GA in: cct_rel`, new, as sent by the MDT Glastaster II "Farbtemperatur relativ ändern")
  and per segment (same GAs + segment offset).
* Dimming up from off switches on at `dim_min_pct`; dimming down stops at `dim_min_pct`
  (or switches off if `dim_down_switch_off`). Ramp times: `dim_time_ms`, `cct_dim_time_ms`.
  While ramping, the WLED transition is set to 0 and restored afterwards.
* **Sections (segments) on/off**: segment ON while the room is off switches the master on
  (other sections keep their state). Central ON switches all segments on
  (`master_on_all_segments`, default true). A colour temperature telegram (absolute DPT 7.600 or
  relative DPT 3.007) switches the segment to pure white first (`cct_switches_to_white`, default true). The central power status is "on" only if at least
  one segment is actually lit.
* **Colour ramps**: relative hue / saturation / value (HSV, as sent by the MDT Glastaster II) and the
  relative single channels R / G / B / W / WW / CW (also the RGB / RGBW composites) ramp the same way;
  ramp time for the full range: `color_dim_time_ms`.
* **HSV memory**: hue and saturation are remembered, so dimming V to 0 (black) or S to 0 (white) and
  back restores the colour, and the H/S status objects keep their value instead of jumping to 0°.
  H/S/V are encoded as one byte 0..255 (= 0..360° / 0..100 %, DPT 5.003 / 5.001).
* When WLED segments are deleted, their GAs are unregistered right away (no reboot needed).
* Central Kelvin / CCT now applies to **all** active segments (one room = one colour temperature);
  per-segment Kelvin objects exist separately.
* **`segment_ga_start_at_1` (default true)**: GA(segment n) = central + (n+1) × offset, so
  segment 0 has its own GAs as well and the central GAs control the whole room.
  Set to false for the original scheme (segment 0 == central).


## Central switching GAs and bus clock

* **`GA in: power_central_1` / `power_central_2`** (DPT 1.001): up to two extra group addresses for the
  power input, e.g. "all lights floor" and "all lights house" as sent by wall panels such as the Zennio CX40.
  They call the same handler as `GA in: power` (power only, no segment offsets, no read response).
  The power status (`GA out: power`) is published by the normal change detection.
  The KNX core keeps one callback per GA, which is why these are separate fields.
* **Bus clock** (`time_master`, `time_send_interval_min`, `GA out: time` DPT 10.001, `GA out: date` DPT 11.001):
  the controller sends WLED's local time (NTP + WLED time zone, "Time & Macros") once a few seconds after
  the time is valid and then every `time_send_interval_min` minutes (default 60). GroupValue_Read on both GAs
  is answered. Only NTP-quality time is sent (`toki` time source >= `TOKI_TS_UDP_NTP`). On the clock master
  the time/date/datetime inputs are ignored. Enable it on one controller only.
* Code: `usermod_knx_ip_central_clock.cpp`; host test: `test_host/test_central_clock.cpp`.

**All group addresses default to empty** (object disabled) – configure only the GAs you use.
