# Tests from node-mideahvac

The files `node_mideahvac_*.cpp` in this folder are derived from node-mideahvac (see docs/DECISIONS.md,
D-013). node-mideahvac talks to units over Wi-Fi and over a serial bridge to the unit's UART.

- Project: node-mideahvac, https://github.com/reneklootwijk/node-mideahvac
- Taken from: `test/01_cmds.spec.js`, `test/02_bridge_cmds.spec.js`, `test/03_parser.spec.js` and
  `test/04_integration_serialbridge.spec.js` at commit `c6c8f800bd78a19e7834b469d7d2443d5a9d4a9a`
- License: MIT. The copyright notice is in `THIRD_PARTY_NOTICES.md` at the root of this repository.

What was taken: the command frames node-mideahvac builds, its response fixtures, and the values they
decode to. The test code is written fresh in C++. Each test names the node-mideahvac test it comes from.

## Fixtures

- The command frames come from node-mideahvac's own encoder, not from captures. They are a third opinion
  where msmart-ng and midea-lan disagree.
- The parser fixtures (`03_parser.spec.js`) have their header zeroed and no valid CRC-8. They are tested as
  payloads.
- The serial bridge fixtures are whole frames with protocol version 3. The capabilities frame validates.

## Changes from the original

- node-mideahvac's set state is stateful and takes names and units (`fanSpeed: 'low'`, `64 °F`). Here each
  case sets the matching `SetStateCommand` fields: `low` is 40, and 64 °F is 18 °C with `fahrenheit` set.
- node-mideahvac's baseline for set state has no target, so its temperature bits are 0. Byte 18, the low
  temperature byte msmart-ng and midea-lan send for 16 °C, is only compared in cases that set a target.
- Not all of node-mideahvac's C0 fields have a counterpart in `State`; those that do are checked. It
  reports pmv as the raw nibble; here it is on midea-lan's scale.
- The network status fixture in `04_integration_serialbridge.spec.js` is not used by node-mideahvac's
  tests. Here it checks the frame and the 20 bytes it shares with the network status command.

Not taken:

- Validation of `setStatus` arguments (`fanSpeed must be one of ...`) and connection errors: they belong to
  a device layer or to JavaScript.
- The serial bridge status response fixture (`getStatusResponse`): its length byte says one byte more than
  it has, and node-mideahvac's tests do not use it.
- The "get capabilities when not supported" timeout test: device layer.
- The "humidity 40 %" set state case: it sends the humidity in mode 0, which the Lua does not (C-24), and
  it comes from node-mideahvac's encoder, not a capture.

## Conflicts

Where node-mideahvac disagrees with another source, the test says so in a comment starting with
`CONFLICT:`. The conflicts are listed in `docs/CONFLICTS.md`: node-mideahvac is part of C-10 to C-13, C-15
to C-21 and C-24.
