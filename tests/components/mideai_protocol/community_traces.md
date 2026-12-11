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

### Original Midea Wi-Fi module (no test file of its own)

- Source: fabcoded/blaueis-hvacshark-traces, `Midea-XtremeSaveBlue-logicanalyzer/`, sessions 1, 4 and 6 to 13,
  at commit `67a66c21686ec1319ae7fdbc31097099cbcf8a35`, CC0, https://github.com/fabcoded/blaueis-hvacshark-traces
- Unit: Midea XtremeSave Blue, logic analyzer on the UART between the original Midea Wi-Fi module (paired with
  the Midea app) and the display board.
- Shows: the header bytes the module sends per frame type (byte 3, byte 6, protocol version), its network
  status without a CRC-8, its electronic id and RAC serial queries, its state, group data, capabilities, properties and set
  state frames, and the unit's replies.
- Used in: `FrameTest.Byte3AsTheOriginalModule`, `FrameTest.ProtocolVersionAsTheOriginalModule`,
  `FrameTest.CapabilitiesQueryAsTheOriginalModule`, `FrameTest.QueriesAsTheOriginalModule`,
  `FrameTest.ElectronicIdAsTheOriginalModule`, `FrameTest.RacSerialAsTheOriginalModule`,
  `FrameTest.RacSerialAnswerIsAccepted` (frame_test.cpp), and as evidence for C-10 to C-13, C-15 to C-21
  and C-24 in `docs/CONFLICTS.md`. The module's IP address is not taken.

## Conflicts

Where a trace disagrees with a source, the test says so in a comment starting with `CONFLICT:`. The
conflicts are listed in `docs/CONFLICTS.md`: the traces are part of C-10 to C-13, C-15 to C-26.
