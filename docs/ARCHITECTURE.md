# Architecture

`mideai` is built in layers. Each layer uses only the layer below it, and each is tested on its own. The
reasons are in [DECISIONS.md](DECISIONS.md): D-005 and D-015 (protocol layer), D-014 (frame reading) and D-006
(behaviour of `midea`).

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

**What it does:**

- Reads bytes from the UART and finds frames in them with ESPHome's frame reader (D-014). Only whole
  frames are passed to the protocol layer.
- Sends commands, one at a time: waits for the answer, retries, and gives up after a timeout. Owns the
  message id counter.
- Runs the handshake that the Wi-Fi dongle does, so the unit treats it as one: at start it answers the
  unit's electronic id query (0x07) and sends the network status (0x0D), sends the network status again
  every 2 minutes, answers the unit's network status query (0x63), and acknowledges notifications (0x05) by
  sending them back, as midea-uart does. Which of these each unit needs is to be found out on real units.
- Runs the start-up sequence (ask for capabilities, and for the additional capabilities if the unit says
  there are more) and then polls the state and any group data that is turned on.
- Keeps the current `State` and `Capabilities` and tells the entity layer when they change.

**Rules:** follows ESPHome's rules for components (D-003): no heap after `setup()`, no blocking, timing from
the main loop and the scheduler.

**Tests:** to be decided. ESPHome's C++ unit tests can include core headers, so the request sequence can
likely be tested against a fake UART that answers with recorded frames.

## 3. Entity layer

**What it is:** what the user sees in Home Assistant. Maps `State` and `Capabilities` to the ESPHome
climate entity (modes, fan modes, swing modes, presets, custom presets and fan modes), to sensors (outdoor
temperature, power, humidity) and to actions (`mideai.follow_me`, `mideai.display_toggle`, ...). Turns user
requests into commands for the device layer.

**Rules:** behaves exactly like `midea` for every option and action it has (D-006). New features are
additions only.

**Tests:** YAML build tests per platform, and the parity test that checks every `midea` option and action is
accepted (D-006).

## 4. Configuration layer

**What it is:** the Python side: the YAML schema, validation, and the code generation that creates and wires
up the C++ objects. Accepts every option `midea` accepts (D-006).

**Tests:** YAML `validate.*.yaml` tests and the parity test.

## Folders

```
esphome/components/
  mideai_protocol/      1. Protocol
  mideai/               2. Device: files directly in this folder
    climate/            3. and 4. Climate entity: C++ and its Python schema (once written)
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
