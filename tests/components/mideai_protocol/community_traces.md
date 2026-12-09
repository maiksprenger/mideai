# Community traces

The files `community_traces_*.cpp` in this folder hold traces people shared from their own units: in
issues and pull requests, or in their own analyses (see docs/DECISIONS.md, D-013). Each file is one trace
or one set of traces, and is listed here with where it came from.

Rules (D-013): each trace names its source, personal data is removed before it is added, and a trace is
removed if its author asks. Traces are raw device bytes; where a trace comes from a project with a
license, that license's notice is in `THIRD_PARTY_NOTICES.md`.

What is taken: the bytes, the unit, and what the author saw the unit do. Where a trace shows only part of
a frame, the tests use only that part and say so.

## Traces

### `community_traces_mideauart_pr60.cpp`

- Source: comment by WookyDO on dudanov/MideaUART#60,
  https://github.com/dudanov/MideaUART/pull/60#issuecomment-7524323329 (2026-12-08)
- Unit: Bosch Climate 7000i CL7000iU W 35 E, Midea display board EU-KFR35G/BP3N8Y-OPBU(R), on its UART,
  with an ESPHome dongle in place of the Bosch gateway, running MideaUART at maiksprenger/MideaUART@7e58943.
- Shows: the start of the follow me frame that unit accepted, and the state response bytes that change
  while follow me is active (byte 8 and byte 9 to 0x80, byte 11 to the follow me temperature).
- Not taken: the capabilities the unit reported, given as names without bytes; the timing (resent every
  60 s, held more than 10 minutes), which is for the device layer.

### `community_traces_hvacshark_follow_me.cpp`

- Source: fabcoded/blaueis-hvacshark, `protocols/midea/analysis/analysis_follow_me_serial.md` at commit
  `1f0eb4f3d168bdbd632a9d4c4337d267cff48582`, MIT, https://github.com/fabcoded/blaueis-hvacshark
- Unit: Midea XtremeSave Blue, logic analyzer captures (sessions 1 to 15) of the R/T bus between a KJR-120M
  wall controller's bus adapter (MFB-X) and the display board.
- Shows: set state with and without the follow me flag, state responses with follow me active and off,
  the indoor temperature byte with follow me on and off, and the follow me temperature sent in the plain
  status query (`41 81 00 ff 01 T`).
- The R/T bus frames its messages differently from the UART: an address byte after the start byte
  (`aa bc 22 ac ...`), and replies start with 0x55. Only the payloads are used.
- Not taken: the R/T and XYE framing, the polling cycle and timing, and the findings marked as hypotheses
  (for example that the state reply directly after a mode change reports follow me off). They are for the
  device layer and worth reading when it is written.

## Conflicts

Each test that disagrees with another source says so in a comment starting with `CONFLICT:`. To be
resolved, see `TODO.md`.

1. Follow me temperature, three forms. msmart-ng sends `41 23 00 ff 01 T` (with the control source bit);
   MideaUART at maiksprenger/MideaUART@7e58943 sends `41 21 00 ff 01 T` and the Bosch unit accepted it; the
   hvacshark bus adapter sends `41 81 00 ff 01 T` on the R/T bus, and blaueis-libmidea sends it on the
   UART, accepted too.
2. Header byte 3: MideaUART sends the length XOR the device type, msmart-ng and the others 0. Both work.
3. Set state from the hvacshark bus adapter: no control source bit in byte 1, and 0 in bytes 4 to 6.
4. State response byte 9 bit 7 was set while follow me was active on the Bosch unit, and was 0 throughout
   on the XtremeSave Blue. No source decodes it.
