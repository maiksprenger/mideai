# UART tests on a real unit

How to send frames to a real unit and capture what it answers, to settle a conflict
([CONFLICTS.md](CONFLICTS.md)) or fill a gap in the test frames ([APPROACH.md](APPROACH.md), "Our own
captures"). Both units in [devices.md](devices.md), `authors_first_dimstal_unit` and `authors_comfee_unit`, are set up for it.

## Setup

The unit is driven by an SMLIGHT SLWF-01 Pro (ESP8266) on its UART, running ESPHome's `midea` component with
two test additions. The firmware config lives in the maintainer's Home Assistant config repository, not here:

- **`uart: debug:`** logs every UART frame in both directions as hex, one line per frame (a frame ends after
  20 ms of silence). `>>>` is sent by the dongle, `<<<` is received from the unit.
- **API action `raw_query`** (a string `data`) sends any `0x41` query. `data` is the payload in hex, spaces
  allowed, **without** the message id and CRC-8: the firmware appends both, builds the frame header and queues
  it behind the component's own requests, so it never collides with them. Any reply is accepted and logged.
- **API action `raw_frame`** (a string `frame`) writes a whole frame exactly as given, header to checksum, for
  tests of the header bytes. It bypasses the request queue, so it can collide with the component's own
  polling: some replies are lost or garbled. Send each frame a few times, with a message id of its own so
  the reply can be told apart, and keep only replies whose checksum is right.

The component keeps polling on its own: get state every second, and the group 4 power query now and then.
Those frames are in the log too.

Units, offsets and the dongle's address are in the Home Assistant config repository. Do not put MAC
addresses, IP addresses or Wi-Fi details into this repository.

## Sending a frame

From Home Assistant, call the device's action, `esphome.<node name>_raw_query`:

```yaml
action: esphome.<node name>_raw_query
data:
  data: "41 21 01 45 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 04"
```

From Claude, the same goes through the Home Assistant MCP (`ha_call_service`, domain `esphome`).

Group data queries use the layout of MideaUART's power query, which every unit that reports power already
answers: `41 21 01 4N`, 17 zero bytes, `04`. Only the group byte `4N` changes.

| Query | `data` |
|---|---|
| Group 3 | `41 21 01 43` + 17 × `00` + `04` |
| Group 4 (power, as MideaUART sends it) | `41 21 01 44` + 17 × `00` + `04` |
| Group 5 | `41 21 01 45` + 17 × `00` + `04` |

## Reading the log

The dongle runs ESPHome's `web_server`, whose event stream carries the log. Capture it to a file for as long
as the test runs:

```bash
curl -s -N -m 600 http://<dongle address>/events > capture.log
```

Keep only the frames:

```bash
grep '^data: ' capture.log | sed 's/\x1b\[[0-9;]*m//g' | grep 'uart_debug'
```

`esphome logs <config>.yaml` or the ESPHome Device Builder show the same lines. The log has no wall-clock time;
write down when each step started, or use the `id:` lines of the event stream, which count milliseconds since
boot.

## Flashing a change

The firmware is built by the ESPHome Device Builder app in Home Assistant, from the config repository:

1. Commit and push the change to the config repository.
2. Pull it into Home Assistant: action `git_ha_ppens.pull` (it also auto-pulls).
3. Through the app's MCP API (`ha_manage_app`, path `/api/mcp`): `get_config` to see that the change arrived,
   `validate_config`, `compile`, and only then `install` (OTA). Poll each job with `get_job`.

A flash has no undo. Compile first, so a build error never reaches the dongle. Ask the owner before flashing
and before switching the unit on.

## Writing up a test

- Note the unit, the date, what was sent and what the unit was doing (off, heat, cool, defrost).
- Turn the useful frames into tests named after the test, with the frame as hex and a comment that says it
  comes from our own unit (`devices.md`). Add the result under the conflict in `CONFLICTS.md`.
- Leave the unit as it was found.
