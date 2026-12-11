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

- Follow me in the device layer, as decided in C-22 (`docs/CONFLICTS.md`): set state with the flag, then the
  temperature (`SetFollowMeTemperatureCommand`), resent every 60 s; set state without the flag to switch it
  off. Take the flag for set state from the unit's last state, so a mode change ends follow me as on the
  stock stick, and report it as off. Wait for the reply to set state and resend it if none comes: on
  Haupthaus, set state frames sent right after a state query were lost.

- Investigate energy readings: total energy, energy of this run and real-time power (group 4, and the 0xC1
  power formats), which format each unit uses (C-04, and the BCD or binary choice), and whether `0x0216` predicts
  it. The Shelly 1PMs metering the Haupthaus and Schlafhaus supplies give a reference: compare a run's power and
  energy against them, as `OwnCapturesSchlafhausTest.GroupFourEnergy` did for the total.

- Investigate energy monitoring on Schlafhaus thoroughly: it reports `0x0216 = 1`, so Midea's app hides
  energy, yet it answers group 4 with a total that matches its Shelly. Find out what else works (energy of
  this run, real-time power, the 0xC1 power formats), so `mideai` can offer energy on units whose
  capabilities deny it (C-04).

- Investigate iECO on units whose capabilities say they lack it (no `0x00E3`, as Schlafhaus): send the iECO
  commands anyway and see whether the unit takes them, so `mideai` might unlock it there.

- Guide strips in the device layer (C-08): when `Capabilities::guide_strips` or `State::guide_strips` is
  set, log a warning once: "This unit reports separately driven louvres (guide strips), which mideai does not
  support yet. If you have such a unit, please open an issue, we'd love traces from it."

- iECO in the device layer: offer only on and off, and fill the iECO number from the unit's last report, else
  from `Capabilities::ieco_number()` (`docs/CONFLICTS.md`, C-14).

- Investigate double-device behavior: remote off takes two clicks to turn off.

- Make it easy to send raw UART commands and receive traces.

- Investigate PortaSplit support.

## Announce

- https://github.com/dudanov/MideaUART/issues/62

## Research

- Check if the Wi-Fi light is still on when we first flash our component (C-21: we send the network status
  without the CRC-8, as the original module; our units have so far only had MideaUART's form, with it).

- Check our parser and commands against Midea's own plugins in msmart-ng's `reference/` folder: the 2024 Lua
  plugins (`reference/0xAC/T_0000_AC_<model>_<date>.lua`, one per model code, with model quirks) and the older
  app bundles in the zips (the 2018 `AC_MSG.js`). Go through every byte and bit we decode or send (C0, C1, A0,
  B5, B1, set state) and note where Midea's code names, reads or writes it differently; settle open names and
  conflicts with it (as C-23). Midea's code has no license: read and cite it, copy nothing.
- Review midea-uart and other projects' issues and PRs for useful traces or useful code improvements.
- Review https://github.com/tuxbox78/midea-ieco.
- Only if needed: ask WookyDO (dudanov/MideaUART#60) for whole frames: the follow me command, the state
  responses before and during follow me, and the capabilities responses.
