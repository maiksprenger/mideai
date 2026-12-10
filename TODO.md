# TODO

Open work that is not a failing test.

## Docs

- Tidy and complete the Thanks section in `README.md` by hand: check names and links, add the people who
  shared logs, and add new sources as tests are taken from them.

## Tests

- Resolve the conflicts between the test sources, listed in `docs/CONFLICTS.md`.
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

- Investigate energy readings: total energy, energy of this run and real-time power (group 4, and the 0xC1
  power formats), which format each unit uses (C-04, and the BCD or binary choice), and whether `0x0216` predicts
  it. The Shelly 1PMs metering the Haupthaus and Schlafhaus supplies give a reference: compare a run's power and
  energy against them, as `OwnCapturesSchlafhausTest.GroupFourEnergy` did for the total.

- iECO in the device layer: offer only on and off, and fill the iECO number from the unit's last report, else
  from `Capabilities::ieco_number()` (`docs/CONFLICTS.md`, C-14).

## Research

- Check if the Wi-Fi light is still on when we first flash our component (C-21: we send the network status
  without the CRC-8, as the original module; our units have so far only had MideaUART's form, with it).

- Review midea-uart and other projects' issues and PRs for useful traces or useful code improvements.
- Only if needed: ask WookyDO (dudanov/MideaUART#60) for whole frames: the follow me command, the state
  responses before and during follow me, and the capabilities responses.
- Decide the default follow me form by testing on a live unit (`docs/CONFLICTS.md`, C-22).
