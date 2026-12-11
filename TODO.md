# TODO

Open work that is not a failing test.

## Docs

- Tidy and complete the Thanks section in `README.md` by hand: check names and links, add the people who
  shared logs, and add new sources as tests are taken from them.

- Write the migration from `midea` for users (D-006): the hub layout, which option moves where, the
  `midea_ac.*` actions renamed to `mideai.*`, and what `transmitter_id` and `display_control: IR` become (D-010).
  Most users run ready-made firmware and never see YAML, so keep it short and say so.

## Tests

- Add `script/coverage` and run it in CI (D-019): the C++ tests built with `--coverage` through ESPHome's
  runner, gcovr on our own sources, failing below 100% of lines and branches. Measure the protocol layer
  first and fill what it misses.

- Find out whether midea-local has anything midea-lan lacks that `mideai` needs: B1 filter status, filter
  reset, and some short-frame cases.
- Port the real frames from midea_ac_lan (group 5 diagnostics, follow me in the state response).
- Port midea-lan's device-layer tests (`device_ac_test.py`, `person_capabilities_test.py`) once there is a
  device layer.
- Write tests for the unit's network status query (0x63) and the answer to it; midea-uart answers with a
  network status in frame type 0x63. The electronic id query and the network status (0x0D) come from
  node-mideahvac.

## Features

- Capture a cold boot of Haupthaus with the current `midea` firmware and `uart: debug:` (D-018): does the unit
  send 0x63, 0x05 notifications (A0, B5) and 0x04 reports (A1 to A6) on its own, and does a change made with the
  remote show up without a state query?

- Follow me in the device layer, as decided in C-22 (`docs/CONFLICTS.md`): set state with the flag, then the
  temperature (`SetFollowMeTemperatureCommand`), resent every 60 s; set state without the flag to switch it
  off. Take the flag for set state from the unit's last state, so a mode change ends follow me as on the
  stock stick, and report it as off. Wait for the reply to set state and resend it if none comes: on
  Haupthaus, set state frames sent right after a state query were lost.

- Investigate energy readings thoroughly: total energy, energy of this run and real-time power (group 4, and
  the 0xC1 power formats), and which format each unit uses (the BCD or binary choice). Schlafhaus reports
  `0x0216 = 1`, so Midea's app hides energy, yet it answers group 4 with a total that matches its Shelly
  (C-04): find out what else works there, so `mideai` can offer energy on units whose capabilities deny it.
  The Shelly 1PMs metering the Haupthaus and Schlafhaus supplies give a reference: compare a run's power and
  energy against them, as `OwnCapturesSchlafhausTest.GroupFourEnergy` did for the total.

- Investigate iECO on units whose capabilities say they lack it (no `0x00E3`, as Schlafhaus): send the iECO
  commands anyway and see whether the unit takes them, so `mideai` might unlock it there.

- Guide strips in the device layer (C-08): when `Capabilities::guide_strips` or `State::guide_strips` is
  set, log a warning once: "This unit reports separately driven louvres (guide strips), which mideai does not
  support yet. If you have such a unit, please open an issue, we'd love traces from it."

- iECO in the device layer: offer only on and off, and fill the iECO number from the unit's last report, else
  from `Capabilities::ieco_number()` (`docs/CONFLICTS.md`, C-14).

- Investigate double-device behavior: remote off takes two clicks to turn off.

- Make it easy for every user of the component to capture and submit traces, so units we do not own can
  settle open questions (docs/devices.md, wanted for testing):
  - A debug option that logs every UART frame in both directions as hex, with personal data (the network
    status: IP address, signal) blanked, so a log can be pasted into an issue as it is.
  - An action that sends a raw query or frame, as the `raw_query` and `raw_frame` test actions in
    `docs/UART-TESTS.md`, behind an option so it is off by default.
  - Scripts in `script/` that drive a test over the ESPHome API and save the log: the display and beep test,
    the A0 queries, Fahrenheit, a passive logger. The address is an argument; nothing private is stored.
  - An issue template that asks for the unit's model, the capabilities response and the log, and a section
    in `docs/UART-TESTS.md` (or a user-facing page) that explains how to capture and what to look out for.

- Investigate PortaSplit support.

## Announce

- https://github.com/dudanov/MideaUART/issues/62

## Research

- Check if the Wi-Fi light is still on when we first flash our component (C-21: we send the network status
  without the CRC-8, as the original module; our units have so far only had MideaUART's form, with it).

- Check our parser and commands against Midea's own plugins systematically (D-017). The conflicts were
  checked one by one; the rest was not. Sources: the 2024 Lua plugins in msmart-ng's `reference/` folder
  (`reference/0xAC/T_0000_AC_<model>_<date>.lua`, one per model code, with model quirks), the older app bundles
  in the zips (the 2018 `AC_MSG.js`) and the app's JavaScript plugins. Go through every byte and bit we decode
  or send (C0, C1, A0, B5, B1, set state) and note where Midea's code names, reads or writes it differently.
  Midea's code has no license: read and cite it, copy nothing.
- Review midea-uart and other projects' issues and PRs for useful traces or useful code improvements.
- Review https://github.com/tuxbox78/midea-ieco.
- Only if needed: ask WookyDO (dudanov/MideaUART#60) for whole frames: the follow me command, the state
  responses before and during follow me, and the capabilities responses.
