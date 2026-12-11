# Decisions

Each decision has a number, so that later changes can point back to it. Status is `accepted` unless stated.

## D-001: Goal is upstreaming into ESPHome

Everything is built so it can be submitted to `esphome/esphome` as a new component. ESPHome decides whether it
is accepted. Until then the repository is usable on its own through `external_components`.

**Consequences:** we follow ESPHome's own rules (D-003), keep the same file paths as upstream (D-002), and
avoid anything that upstream would reject, such as extra external libraries.

## D-002: Repository layout mirrors the ESPHome tree

Files live at the paths they will have in `esphome/esphome`:

- `esphome/components/mideai/` for the component (Python and C++)
- `esphome/components/mideai_protocol/` for the protocol layer (D-015)
- `tests/components/mideai/` and `tests/components/mideai_protocol/` for C++ unit tests and YAML build tests

Upstreaming is then a copy. `script/setup-dev` clones ESPHome's `dev` branch into `.esphome-dev/` (ignored by
git), sets up a Python 3.12 environment with `uv`, and symlinks our folders into it. This means we test,
lint and compile with ESPHome's own scripts (`script/cpp_unit_test.py`, `prek`, `clang-tidy`,
`script/test_build_components`) and never keep a second copy of their configuration.

## D-003: Follow ESPHome coding standards, with ESPHome's text as the authority

The rules are those in ESPHome's `AGENTS.md` and https://developers.esphome.io. If they disagree with this
repository, they win. Points that shape our code:

- Python formatted and linted with `ruff`; C++ with `clang-format` and `clang-tidy`, using ESPHome's configs.
- C++ naming: `lower_snake_case` functions and variables, `UpperCamelCase` types, `UPPER_SNAKE_CASE`
  top-level constants, trailing underscore on private and protected fields. Every `enum class` value is
  prefixed with the enum name (for example `Mode::MODE_COOL`), never a bare `OK` or `SUCCESS`.
- Fields are `protected` by default, `private` only where an invariant needs protecting.
- No heap allocation after `setup()`: prefer `std::array`, `FixedVector`, `StaticVector`, `StringRef`.
- C++ standard is gnu++20, as in ESPHome.
- Comments are short and say why, not what. Text is plain English.
- Unit test code is in the namespace `esphome::<component>::testing`, for example
  `esphome::mideai_protocol::testing`.
- New component rules: `CODEOWNERS` entry, YAML build tests for each supported platform, documentation PR to
  `esphome/esphome-docs`.

## D-004: Test-driven development, with two test layers

1. **C++ unit tests (gtest)** in `tests/components/<component>/*.cpp`, run with `script/test`. The protocol layer
   (D-005) is developed entirely this way: write a failing test from a known byte sequence, then the code.
2. **YAML build tests** in `tests/components/mideai/` (`test.<platform>.yaml`, `validate.*.yaml`) once the
   ESPHome glue exists, using the shared UART packages from `tests/test_build_components/common/`.

Test inputs are real frames: from the `MideaUART` and `msmart-ng` sources and, later, from captures of real
units. Tests that differ only in input are table-driven.

## D-005: A protocol layer with no ESPHome dependencies

The Midea serial protocol (frame format, checksums, commands, status parsing) is a self-contained C++ layer
that does not include any ESPHome header. It takes whole frames in and returns state out, and turns commands
into frames. Finding frames in the UART byte stream is not part of it (D-014). It is a component of its own,
`mideai_protocol` (D-015). The ESPHome parts (climate
entity, UART, scheduling, sensors) are a thin layer on top. The layers are described in
[ARCHITECTURE.md](ARCHITECTURE.md).

**Why:** it is testable on a laptop with no hardware, and it keeps ESPHome code small enough to review.

Protocol knowledge comes from `MideaUART` and `msmart-ng`. Their code is not copied. We use them as
documentation of the protocol and re-implement it. License of any text taken from them is checked first.

`msmart-ng` is the main reference, and its catalogue of commands and capabilities is followed. `MideaUART` is
what ESPHome's `midea` uses today, so it may be consulted freely, above all to see what `midea` does when in
doubt. Its code is not a design to follow.

## D-006: Component name is `mideai`, built to replace `midea`

The goal is that switching from `midea` to `mideai` in a user's YAML is the whole migration. Therefore:

- Every option the `midea` climate platform accepts is accepted with the same meaning and defaults:
  `period`, `timeout`, `num_attempts`, `transmitter_id`, `beeper`, `autoconf`, `display_control`,
  `supported_modes`, `supported_swing_modes`, `supported_presets`, `custom_presets`, `custom_fan_modes`,
  `outdoor_temperature`, `power_usage`, `humidity_setpoint`, plus the usual climate and UART options.
- The same UART requirements apply (9600 baud, RX and TX).
- Behaviour matches: same entity states, presets, custom modes (`SILENT`, `TURBO`, `FREEZE_PROTECTION`),
  and the same automation actions (`follow_me`, `display_toggle`, `swing_step`, `beeper_on`, `beeper_off`,
  `power_on`, `power_off`, `power_toggle`).
- No feature of `midea` is dropped. New features are allowed only as additions that do not change existing
  behaviour.

**Parity is a tested claim:** a test file will list every option and action of `midea` and check that `mideai`
accepts it. It is checked against the `midea` component in the pinned ESPHome checkout.

**Actions are renamed:** `midea` names its actions `midea_ac.*`. ESPHome has one global action registry, so
`mideai` uses `mideai.*` (`mideai.follow_me`, `mideai.display_toggle`, and so on). This is the one accepted
migration step besides the platform name, and the migration notes must say so.

## D-010: No infrared support

`mideai` does not send infrared. In `midea`, IR is only needed for follow-me, and `mideai` sends follow-me over
UART instead. Consequences: no `remote_transmitter` dependency and no `midea_ir` use.

**To settle:** `midea` accepts `transmitter_id` and `display_control: IR`. For the migration promise (D-006),
`mideai` should still accept `transmitter_id` and `display_control` values so existing YAML validates, and say
clearly what they do. Decided when the Python schema is written.

## D-011: Work is always pushed

Every change is committed and pushed to `origin/main` when done. No work is left only on a local machine.

## D-007: Stretch goal: Midea PortaSplit

ESPHome has a separate `midea_portasplit` component with a different protocol. We support it later, behind the
same protocol-layer design (D-005) so the shared parts are reused. It must not affect the main scope.

## D-008: No external library; the protocol is part of the component

`midea` pulls in the unmaintained `MideaUART` via `cg.add_library`. `mideai` has no such dependency. All
protocol code lives in `esphome/components/mideai_protocol/`. This is the main reason for the project.

## D-012: CI runs on GitHub Actions

`.github/workflows/ci.yml` runs on every push to `main` and every pull request: `script/setup-dev`, then
`script/lint` (ruff, clang-format) and `script/test` (C++ unit tests). CI uses the same scripts as local
development, so a failure can be reproduced by running the same command. Compile tests and `clang-tidy` are
added when the ESPHome glue code exists.

## D-013: Test sources, one file prefix per source, with attribution

Protocol tests come from several sources. They live in `tests/components/mideai_protocol/`. Each source has
its own file prefix (`<source>_*.cpp`), its own attribution file (`<source>.md`) and its own namespace under
`esphome::mideai_protocol::testing`, so it is always clear where a test came from and a source can be updated
or removed on its own:

| Source | Prefix | License |
|---|---|---|
| `msmart-ng` (`mill1000/midea-msmart`) | `msmart_ng` | MIT |
| `midea-lan` (`wuwentao/midea-lan`), which continues `midea-local` | `midea_lan` | MIT |
| `node-mideahvac` (`reneklootwijk/node-mideahvac`) | `node_mideahvac` | MIT |
| `midea-local` (`chemelli74/midea-local`), planned | `midea_local` | MIT |
| `midea_ac_lan` (`wuwentao/midea_ac_lan`), planned | `midea_ac_lan` | MIT |
| Traces shared by the community: in issues and pull requests, or in their own analyses | `community_traces` | per trace, see below |
| Logs captured by the maintainer | `own_captures` | same as this repository |

Rules:

- **Attribution:** every source has a `<source>.md` naming the project, its URL, the commit the tests were
  taken from, and its license. Every file derived from a source says so in a header comment. Copyright notices
  required by a source's license are kept in the repository's `THIRD_PARTY_NOTICES.md`.
- **What is taken:** frame byte sequences and the values they should decode to or be built from, as table-driven
  C++ tests. Test code is rewritten in C++ and not translated line by line.
- **Community traces:** traces are taken wherever they are found: issues, pull requests, forums, other
  projects' analyses. Each is listed in `community_traces.md` with where it came from: the link, or the
  project and commit. A trace is removed if its author asks. Personal data in traces (for
  example Wi-Fi details, MAC addresses or serial numbers) is removed first. Traces are raw device bytes, so
  no separate agreement is required; a trace from a project with a license keeps that license's notice.
  One file per trace or set of traces, so each can be removed on its own.
- **Disagreements:** where sources disagree on a frame, both tests are usually kept, each says so in a
  `CONFLICT:` comment, and the disagreement is listed in [CONFLICTS.md](CONFLICTS.md) with an id. Real captures
  or a decision written there settle it (D-017). Only if we think a test is wrong does it get removed; the
  source's `.md` lists it as not taken.
- **Licenses:** nothing is copied from code without a compatible license. Projects with no license, or with a
  license not compatible with this repository, are read for behaviour only and never copied. This applies to
  Midea's own Lua and app plugins (D-017), `pirsasha/esp32-midea-ac`, `SaschaKP/esphome-midea-direct` and `uncle-yura/esphome-midea-ac`.
- **MideaUART:** declares MIT in its `library.json` but has no license file. It may be consulted freely (D-005).
  It has no tests of its own (its `test/` files are empty), so it is not a test source.
- **Why prefixes, not folders:** ESPHome's runner reads every sub-folder of a component's test folder as a
  platform domain (`get_platform_components` in `script/build_helpers.py`) and fails the build for any other
  name.

## D-014: Frames are found in the byte stream by ESPHome's frame reader, in the device layer

Bytes from the UART arrive in pieces: half a frame, two frames at once, noise before a frame. Something has to
find the start byte, read the length, collect the rest and recover from bad input. This is done in the device
layer with ESPHome's frame reader (`esphome/core/frame_reader.h`), not in the protocol layer. The protocol
layer only ever sees whole frames.

**Why:** ESPHome's rules ask components to use the shared bus helpers instead of their own loops, so upstream
reviewers are likely to ask for it. The protocol layer keeps its rule of no ESPHome headers (D-005), and we do
not keep a second frame reader.

**Consequences:** finding frames is tested with the device layer, not with the protocol tests. The Midea length
byte counts every byte after the start byte, which none of the reader's ready-made length rules matches
exactly. Whether a small custom length rule is enough is settled when the device layer is written.

## D-015: The protocol layer is its own component, `mideai_protocol`

The protocol layer (D-005) lives in `esphome/components/mideai_protocol/`. It has no YAML of its own; `mideai`
loads it with `AUTO_LOAD`. Its tests are in `tests/components/mideai_protocol/`.

**Why:** the protocol code has nothing to do with ESPHome, and we would rather keep it outside the `esphome/`
tree. That is not possible without giving up something we decided: ESPHome only builds C++ from `esphome/core/`
and from component folders, and a plain sub-folder of a component is not compiled. A folder outside `esphome/`
would have to become an external library (against D-008) or be copied in by a script (against D-002, and
`external_components` users would not get it). A separate component is the closest we can get, and it lands
upstream as it is.

**How the separation is enforced:**

- `script/test` builds each component's tests on their own. The protocol tests build without `mideai`, so a
  protocol file that includes anything from `mideai` does not compile.
- `script/check-layers`, run by `script/lint`, fails if a protocol file includes an ESPHome header, and if the
  device layer in `mideai/` includes one of its entity platforms.

**Consequences:** the protocol's C++ namespace is `esphome::mideai_protocol`, as ESPHome names namespaces after
components. Both components need a `CODEOWNERS` entry upstream. If the protocol code is ever wanted outside
ESPHome, it can be lifted out as it is, since it already includes nothing from ESPHome.

## D-016: Frame building and validation

- `validate_frame` checks, in order: too short (fewer than 11 bytes, or fewer than the length byte says),
  start byte (`FRAME_ERROR_START`), too long (more than the length byte says, its own error), checksum,
  device type. The frame reader already finds frames by the start byte (D-014); the check is defence in depth
  and keeps the contract simple: `FRAME_ERROR_NONE` means a well-formed frame for this device type.
- `build_frame` returns an empty frame (size 0) when the payload does not fit. Every command payload is
  bounded, so this should not happen; the device layer treats size 0 as "not sent".
- The header bytes sources disagree on are filled as the original Midea Wi-Fi module fills them, from its
  traces: byte 3 (C-17, `header_byte3`), the protocol version by command (C-16, `header_protocol_version`)
  and byte 6 of the electronic id query (C-20). Units ignore them, as far as we can tell; copying the module
  is the choice least likely to be wrong on a unit we have not seen.

**Consequence:** the protocol layer keeps no state. An earlier global setting for these bytes,
`frame_settings()`, was removed once the module's traces and our units' tests had settled them.

## D-017: How a conflict is decided: Midea's own behaviour first

The libraries `mideai` takes its tests from each reverse engineered the protocol on their own, and they often
disagree (C-01 to C-27). Where they do, the evidence is weighed in this order:

1. **Our own captures** from a real unit (`own_captures`): what the unit answers, does or shows.
2. **Midea's original Wi-Fi module**, logged talking to its unit
   ([blaueis-hvacshark-traces](https://github.com/fabcoded/blaueis-hvacshark-traces)): what Midea itself sends.
3. **Midea's own plugins**: the 2024 Lua plugins in msmart-ng's `reference/` folder and the JavaScript of
   Midea's app. They show how Midea names, reads and writes each byte.
4. **The libraries**: msmart-ng, midea-lan, node-mideahvac, MideaUART and the others.

A higher source wins over a lower one. Where the module and the plugins disagree, both are written down and
the unit's behaviour decides if it can (C-24). A decision no unit of ours can check says "untested", and the
unit that would settle it is listed in [devices.md](devices.md#wanted-for-testing).

**Consequences:** `mideai` sometimes disagrees with every library; each such place names its conflict.
Midea's plugins have no license: they are read and cited for behaviour, never copied (as D-013 says for
other code without a license).
