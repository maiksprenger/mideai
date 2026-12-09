# TODO

Open work that is not a failing test.

## Docs

- Tidy and complete the Thanks section in `README.md` by hand: check names and links, add the people who
  shared logs, and add new sources as tests are taken from them.

## Tests

- Resolve the conflicts between the test sources, listed in `midea_lan.md`, `node_mideahvac.md` and `community_traces.md` in
  `tests/components/mideai_protocol/` and marked `CONFLICT:` in the tests. Real captures decide (D-013).
- Find out whether midea-local has anything midea-lan lacks that `mideai` needs: B1 filter status, filter
  reset, and some short-frame cases.
- Port the real frames from midea_ac_lan (group 5 diagnostics, follow me in the state response).
- Port midea-lan's device-layer tests (`device_ac_test.py`, `person_capabilities_test.py`) once there is a
  device layer.
- Write tests for the unit's network status query (0x63) and the answer to it; midea-uart answers with a
  network status in frame type 0x63. The electronic id query and the network status (0x0D) come from
  node-mideahvac.

## Features

- Add and test follow me support: the command that sends the room temperature to the unit, how often it has to be
  resent, and what the unit's state response shows while it is active. Frames so far are in
  `community_traces_mideauart_pr60.cpp` and `community_traces_hvacshark_follow_me.cpp`; they disagree, so a capture
  from our own units is needed.

## Research

- Review midea-uart and other projects' issues and PRs for useful traces or useful code improvements.
- Only if needed: ask WookyDO (dudanov/MideaUART#60) for whole frames: the follow me command, the state
  responses before and during follow me, and the capabilities responses.
- Decide the default follow me form by testing on a live unit: `41 23` (msmart-ng), `41 21` (MideaUART,
  accepted by a Bosch unit) or `41 81` (blaueis-hvacshark). See `community_traces.md`.
