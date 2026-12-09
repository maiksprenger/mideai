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

## Conflicts

Each test that disagrees with another source says so in a comment starting with `CONFLICT:`. To be
resolved, see `TODO.md`. node-mideahvac's view on the conflicts between msmart-ng and midea-lan (listed in
`midea_lan.md`):

| Conflict | node-mideahvac agrees with |
|---|---|
| Get state data (`41 81 00 ff 03 ff 00 02 .. 03`) | msmart-ng |
| Group query: 6 bytes and a CRC-8, no message id | midea-lan |
| Set state byte 1: control source bit 0x02 | msmart-ng |
| Set state bytes 4 to 6: 0 without timers | midea-lan |

New with node-mideahvac:

1. Its queries have no message id: the CRC-8 follows the data. Its set state has one.
2. Its get state is sent with protocol version 0, its other commands with 3.
3. Its capabilities query is `b5 01 11`; msmart-ng and midea-lan send `b5 01 00`.
4. Its set state always sets byte 22 to 0x80; msmart-ng and midea-lan send 0.
5. Its electronic id query is `aa 0b ff 00 00 00 00 00 03 07 00 ec`; midea-uart (reneklootwijk, MIT, no
   tests, not a test source) sends `aa 0b ff f4 00 00 01 00 00 07 00 00`.
6. A network status fixture has a CRC-8; its network status command and midea-uart's send none.
