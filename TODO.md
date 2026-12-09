# TODO

Open work that is not a failing test.

## Docs

- Tidy and complete the Thanks section in `README.md` by hand: check names and links, add the people who
  shared logs, and add new sources as tests are taken from them.

## Tests

- Resolve the conflicts between msmart-ng and midea-lan, listed in
  `tests/components/mideai_protocol/midea_lan.md` and marked `CONFLICT:` in the tests. Real captures decide
  (D-013).
- Find out whether midea-local has anything midea-lan lacks that `mideai` needs: B1 filter status, filter
  reset, and some short-frame cases.
- Port the real frames from midea_ac_lan (group 5 diagnostics, follow me in the state response).
- Port midea-lan's device-layer tests (`device_ac_test.py`, `person_capabilities_test.py`) once there is a
  device layer.
- Write tests for the keepalive and network frames (0x63, 0x0D) from MideaUART or `midea_portasplit`.
