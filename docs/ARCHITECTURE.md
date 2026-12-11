# Architecture

`mideai` is built in layers. Each layer uses only the layer below it, and each is tested on its own. The
reasons are in [DECISIONS.md](DECISIONS.md): D-005 and D-015 (protocol layer), D-014 (frame reading), D-018 (how the
device talks to the unit) and D-006 (`midea` and the YAML).

```
  YAML configuration
          |
  4. Configuration     Python: schema, validation, code generation
          |
  3. Entities          climate entity, sensors, switches, actions
          |
  2. Device            UART, frame reading, request sequence, timing
          |
  1. Protocol          bytes <-> frames <-> State / Capabilities
```

## 1. Protocol layer

**What it is:** the Midea serial protocol as plain C++: frame layout, checksums, the commands the
component sends, and decoding of every response. It knows nothing about ESPHome, UARTs or time.

**In and out:**

- A command struct (`GetStateCommand`, `SetStateCommand`, ...) turns into a `Frame` of bytes to send.
- A whole, received frame goes into `parse_frame()`, which checks it and writes what it carries into one
  `State` struct (what the unit is doing) or one `Capabilities` struct (what the unit can do).

**Rules:**

- No ESPHome headers, not even `esphome/core/helpers.h`. It builds and runs on a laptop.
- No heap: fixed-size arrays and plain structs, no virtual functions.
- No logging, no timing, no state between calls. A function gets bytes and returns a result.
- It only sees whole frames. Finding frames in the stream of bytes from the UART is the device layer's job.

**Files:** `frame.h`, `command.h`, `response.h`, `state.h`, `capabilities.h`, `timer.h` and their `.cpp` files in
`esphome/components/mideai_protocol/`, namespace `esphome::mideai_protocol`. It is a component of its own only
because ESPHome compiles nothing else (D-015); it has no YAML.

**Tests:** C++ unit tests (gtest) in `tests/components/mideai_protocol/`, from real frames whose decoded values
are known. Each source of frames has its own files (D-013).

## 2. Device layer

**What it is:** the part that talks to the unit over the UART. It is written fresh against how `midea`
behaves, not ported from another library.

**What it does** (D-018):

- Reads bytes from the UART and finds frames in them with ESPHome's `LengthFrameReader` (D-014), with a length
  rule of its own: a frame is its length byte plus one. Only whole frames are passed to the protocol layer.
- Sends commands, one at a time: waits for the answer (`timeout`, 300 ms from the end of the sent frame,
  longer while a reply is coming in), retries (`num_attempts`), and leaves `frame_gap` (300 ms) between the
  frames it sends. A user command goes ahead of polling. Owns the message id counter.
- Does what Midea's Wi-Fi module does at start, so the unit treats it as one: sends the electronic id query
  (0x07) once without waiting for an answer, the RAC serial query (0x65), the appliance info query (0xA0)
  and the network status (0x0D). Sends the network status again every 2 minutes, answers the unit's network
  status query (0x63) at once, and echoes the unit's notifications (0x05) back at once. The dongle asks for
  the electronic id; the unit does not.
- Asks for the capabilities (and the second page if there is one), then polls the state every
  `update_interval` and any group data an entity has asked for.
- Parses the reports the unit sends unasked (0x04: A1, A2, A3, A5, A6) into the state.
- Keeps the current `State` and `Capabilities` and tells the entities what changed, by the type of response
  that came in.
- Can log every frame as hex (`log_frames`) and offers `raw_query` and `raw_frame` actions (`raw_actions`),
  so the first firmware is a test tool on its own (docs/UART-TESTS.md).

**Rules:** follows ESPHome's rules for components (D-003): no heap after `setup()`, no blocking, timing from
the main loop and the scheduler.

**Tests:** C++ unit tests against ESPHome's mock UART (`tests/components/uart/common.h`) with the loop clock
set by the test, as ESPHome's ld2450 tests do. Recorded frames are replayed with their timing: frames split
or joined by the UART, lost replies and retries, the 2-minute network status, a command while a poll is in
flight. Line and branch coverage is 100% (D-019).

## 3. Entity layer

**What it is:** what the user sees in Home Assistant. Maps `State` and `Capabilities` to the ESPHome
climate entity (modes, fan modes, swing modes, presets, custom presets and fan modes), to sensors (outdoor
temperature, power, humidity) and to actions (`mideai.follow_me`, `mideai.display_toggle`, ...). Turns user
requests into commands for the device layer.

**Rules:** behaves like `midea` for every mode, preset and action `midea` has (D-006). New features are
additions.

**Tests:** YAML build tests per platform.

## 4. Configuration layer

**What it is:** the Python side: the YAML schema, validation, and the code generation that creates and wires
up the C++ objects. A `mideai:` hub holds the UART and the device options; the climate entity and the sensors
are platforms that point at it with `mideai_id` (D-006, D-018).

**Tests:** YAML `validate.*.yaml` tests.

## Folders

```
esphome/components/
  mideai_protocol/      1. Protocol
  mideai/               2. Device: files directly in this folder
    climate/            3. and 4. Climate entity: C++ and its Python schema (once written)
    sensor/             3. and 4. Sensors, likewise
tests/components/
  mideai_protocol/      protocol unit tests
  mideai/               device unit tests and YAML build tests
```

The configuration layer has no folder of its own: ESPHome expects each `__init__.py` next to the C++ it
configures.

The folders are checked, not just a convention:

- `script/test` builds each component's tests on their own, so the protocol tests do not compile if a protocol
  file includes anything from `mideai`.
- `script/check-layers` (run by `script/lint`) fails if a protocol file includes an ESPHome header, or if a
  device file includes something from an entity folder such as `climate/`.

## Where things go

| Question | Layer |
|---|---|
| What does byte 13 of a state response mean? | Protocol |
| Is this frame complete? Is its checksum right? | Device finds the frame; protocol checks it |
| How long to wait for an answer, and how often to retry? | Device |
| Which climate modes does this unit offer? | Entity, from `Capabilities` |
| Is `supported_presets` a valid option? | Configuration |
