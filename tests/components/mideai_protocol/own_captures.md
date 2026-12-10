# Own captures

The files `own_captures_*.cpp` in this folder hold frames captured from our own units
(`docs/devices.md`), the third source of test frames in `docs/APPROACH.md`. How they are captured is in
`docs/UART-TESTS.md`. Each file is one unit; each test says what the unit was doing.

Frames are kept as received. Personal data does not occur in them; the dongle's addresses stay out, except the Haupthaus dongle's
private LAN address in the network status frame, kept as captured.

## Captures

### `own_captures_haupthaus.cpp`

- Unit: "Haupthaus" in `docs/devices.md`, through an SMLIGHT SLWF-01 Pro on the UART.
- 2026-12-10, for C-09: group 3 and group 5 queries, first with the unit off, then every 3 s for 12 minutes
  after switching to heat at 30 C (room 21 C, no defrost). The full log is not kept; the tests hold the
  frames where something changed.
- Shows: group 5 in the 21-byte layout, its byte 8 at its final value at once while group 3 byte 10 ramps up
  to just below it, byte 13 counting in 64 s steps.
- 2026-12-10, unit off: the capabilities replies to `b5 01 11`, `b5 01 00` (the same reply) and
  `b5 01 01 00`. No iECO, no energy monitoring, no humidity.
- 2026-12-10, from the C-09 log: the network status ESPHome's midea component sends every 2 minutes,
  with a CRC-8. The unit shows the Wi-Fi symbol with it; we send it without, as the original module (C-21).

### `own_captures_schlafhaus.cpp`

- Unit: "Schlafhaus", the Comfee in `docs/devices.md`.
- 2026-12-10, unit in heat with the compressor most likely idle: the capabilities reply (one page, the same
  for all three queries), group 5 in the 20-byte all-zero layout, group 3 answered with `43`, and group 4 with an energy
  counter, compared against the Shelly metering the unit's supply.
