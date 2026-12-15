# mideai

> **Current state:** > **early adopters welcome.** Not feature complete, but in daily use on three units since December 2026, only source of heat. Modes, targets, presets, follow me and the sensors are
> covered by tests built from hundreds of real frames, with 100% line and branch coverage.
>
> What to expect:
> - **Pin a commit** (`@<commit>`) rather than `@main`. Names of entities and options may still change before
>   the first release, which can rename entity IDs in Home Assistant.
> - **Check the readings before you rely on them.** The energy and power sensors differ by unit, and on some
>   units they show values that are not energy; compare them with a meter. The error code is non-zero in
>   normal running on some units (protections, such as 25 after defrost): alert on the `error` binary sensor,
>   which leaves those out, not on the code.
> - **Some units list features they don't have**, such as horizontal swing or louver positions: disable those
>   entities in Home Assistant.
> - **Needs the dev version of ESPHome** until the first 2027 release (see [Using it](#using-it)).
> - Coming from `midea`? The migration notes are not written yet; the example below is a complete config.
>
> Your unit isn't in [docs/devices.md](docs/devices.md), or something is off? Please open an issue, ideally with a
> capture ([docs/CAPTURING.md](docs/CAPTURING.md)). Every unit we see makes it better for the next one.

AI-built, feature-complete, native ESPhome component to drive Midea-built aircons, built and tested against hundreds of traces.

An alternative to ESPHome's `midea` component that does not depend on external libraries. It keeps every feature of
`midea`, but its YAML is laid out differently (see [TODO.md](TODO.md) for the migration notes still to write). The aim is to propose it to ESPHome. How it is built is in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
and why in [docs/DECISIONS.md](docs/DECISIONS.md). How it is developed (tests first, protocol first, frames from other
projects and real units) is in [docs/APPROACH.md](docs/APPROACH.md). Units known to work are in
[docs/devices.md](docs/devices.md).

## Features

- 100% test coverage, CI, tested against hundreds of traces from other projects and our own
- native and modern ESPhome component
- Feed any room temperature to the aircon - they run more efficiently, the room actually gets to the desired temperature, and the compressor runs more steadily. It's called "Follow me" support, and this component can do it via the dongle, no infrared necessary!
- Support for the full temperature range, down to 16 °C where the unit reports it (17 °C otherwise)
- all sensor data available, including power and energy readings and diagnostics (see below)
- Self clean: start it from Home Assistant with a button, and see when it runs
- Great auto-configuration, no YAML needed: modes, presets, swing modes and the silent and turbo fan speeds come
  from what the unit reports, and the entities it lacks are hidden
- iECO support
- Anything missing? Create an issue!

### Sensors

| Sensor | What |
| ------ | ---- |
| `indoor_temperature` | Room temperature at the indoor unit, in tenths |
| `outdoor_temperature` | Outdoor temperature, in tenths |
| `humidity_setpoint` | Target humidity |
| `error_code` | The unit's error code, Midea's fault number: a fault, or a protection of normal running such as 25 (see below) |
| `power_on_timer`, `power_off_timer` | Minutes left on the on and off timers, as set with the remote |
| `compressor_frequency`, `compressor_target_frequency` | Compressor frequency, actual and target |
| `compressor_current`, `compressor_voltage` | Compressor current and voltage |
| `indoor_ambient_temperature`, `indoor_coil_temperature` | T1 and T2 |
| `outdoor_coil_temperature`, `outdoor_ambient_temperature` | T3 and T4 |
| `discharge_temperature` | Compressor discharge temperature (TP) |
| `indoor_fan_actual_speed`, `indoor_fan_target_speed` | Indoor fan speed, actual and target, in RPM |
| `outdoor_fan_actual_speed` | Outdoor fan speed, actual, in RPM |
| `outdoor_fan_target_speed` | Outdoor fan speed, target, in RPM |
| `total_energy`, `energy_this_run`, `power` | Total energy, energy of this run, power; each only with its meter in `energy_meters` (see Energy below) |
| `indoor_humidity` | Room humidity, on units with a sensor |
| `compressor_runtime`, `compressor_hours` | Compressor run time this run, and in total |
| `outdoor_unit_power` | Power of the outdoor unit |
| `horizontal_louver_angle`, `vertical_louver_angle` | Louver angles |

### Energy

Group 4 of the protocol has three readings: the total energy, the energy of this run and the power. Each gets
its sensor ("Total energy", "Energy this run", "Power") only when you tell `mideai` how your unit encodes it,
under `energy_meters`. A reading you leave out gets no sensor:

```yaml
mideai:
  energy_meters:
    total_energy:       # in kWh
      format: bcd       # bcd, binary or mixed
      scale: 0.01       # kWh per step
    energy_this_run:    # in kWh
      format: bcd
      scale: 0.01
    power:              # in W
      format: binary
      scale: 0.1        # W per step
```

Each meter needs both `format` and `scale`. Known units:

| Unit | `total_energy` | `energy_this_run` | `power` |
| ---- | -------------- | ----------------- | ------- |
| Comfee MSAF5-09, Dimstal on the same platform, Qlima SC4225, Vivax ACP-09CH25AERI | `bcd`, `0.01` | none | none |
| Bosch Climate 7000i | `binary`, `0.01` | `binary`, `0.01` | `binary`, `0.1` |
| Midea model code 00000Q15 ([esphome#21607](https://github.com/esphome/esphome/issues/21607)) | `binary`, `0.1` | not known | `binary`, `0.1` |

This cannot be configured for you, because units do not report it reliably. Capability 0x0216, which is meant
to say whether a unit has energy monitoring, cannot be trusted: units that say they have none count energy
anyway, and a unit without a counter answers the energy query all the same, with other data. Units differ in
format and in scale, and a byte such as `0x45` reads as both BCD and binary, so a wrong guess can look right
for a while. Many units fill in only some readings: the ones marked "none" above stay at 0 even while the
compressor runs, so leave them out. A unit's own total is the best check: compare the `total_energy` sensor with an
energy meter on its supply, or with the total the Midea app shows.

Some units have no energy counter at all. They answer with other data that looks like one (the Dimstal
SMND-12-QC does this), so leave `energy_meters` out there. Some of those units report `outdoor_unit_power`
instead, which needs no configuration. If you find your unit's format, please add it to
[docs/devices.md](docs/devices.md).

### Binary sensors

On or off: the flags the unit reports that the climate entity does not show already. Created the same way.

| Binary sensor | What |
| ------------- | ---- |
| `error` | The unit reports a fault: its fault flag, or an error code that is not a protection (see below) |
| `filter_alert`, `fresh_filter_alert` | The filter, or the fresh air filter, needs cleaning |
| `display` | The unit's display is lit; hidden while the `display` switch is shown |
| `follow_me` | The unit uses the temperature it is sent (follow me) |
| `fahrenheit` | The unit's display shows Fahrenheit |
| `aux_heat`, `aux_heat_only` | Electric auxiliary heat is on, or heats alone |
| `ioniser` | The ioniser is on; hidden while the `ioniser` switch is shown |
| `power_saving`, `natural_wind`, `comfort_mode` | These functions are on, on units that have them |
| `dry_clean` | The unit's dry flag (byte 9, bit 2), meaning not checked yet |
| `compressor_running` | The compressor runs (its frequency is not 0) |
| `water_pump` | The condensate pump runs |
| `defrost` | The outdoor unit is defrosting |
| `self_clean` | Self clean runs (asked for every 30 s) |
| `wind_on_me`, `wind_off_me` | The airflow follows, or avoids, the person the unit sees; hidden on units that say they lack it |

### Error codes

`error_code` is the unit's fault number, as Midea's own app names it. Most codes are faults, such as a failed
sensor (6, 7, 8, 10, 11) or lost communication (1, 3). Some are protections: the unit holds back on its own and
goes on running. These come in normal running on some units:

| Code | Midea's name | Seen |
| ---- | ------------ | ---- |
| 25 | Anti-cold air in heating | For about 1.5 minutes after each defrost, while the compressor starts again |
| 29 | Evaporator high or low temperature protection | Rarely, in heat |
| 31 | Discharge high or low temperature protection | In heat, as the compressor slows down sharply |

The other protections are 13 (IPM module), 14 (voltage), 15 (compressor top temperature), 16 (outdoor temperature
too low), 17 (compressor position), 21 (outdoor coil temperature), 23 (discharge temperature high), 26 (current),
30 (condenser temperature) and 33 (refrigerant leakage). The `error` binary sensor is on for a fault, and for a
code not in this list, but not for a protection. The whole table and the sources are in
[docs/CONFLICTS.md](docs/CONFLICTS.md) (C-34).

### Buttons

| Button | What |
| ------ | ---- |
| `self_clean` | Starts self clean |
| `filter_reset` | Clears the unit's filter reminder |

A button is shown only on units whose capabilities offer it: self clean (capability 0x0039) and a filter reminder
(0x0217).

### Switches

| Switch | What |
| ------ | ---- |
| `display` | The front display, switched with the display toggle; only while the unit is on, as it ignores it when off |
| `ioniser` | The ioniser (anion generator, msmart-ng's purifier) |

A switch shows what the unit reports, and moves once the unit has taken the change. It is shown only on units whose
capabilities offer it: display control (0x0224) and an ioniser (0x021E). While it is shown, the binary sensor of
the same name is hidden, as the switch shows the same.

Some units have a switch they do not list: the display toggle works on units that do not report display control.
If yours does, list it, and it is shown whatever the unit reports:

```yaml
mideai:
  supported_switches: [display]
```

### Selects

| Select | What |
| ------ | ---- |
| `vertical_louver` | Moves the louver up and down to one of five positions, from Up to Down, which stops its swing |
| `horizontal_louver` | The same left and right, from Left to Right |

A select is shown only on units whose capabilities list the louver position: vertical (0x0009) and horizontal
(0x000A). It shows the position as soon as it is sent, as not every unit reports it; a unit that does moves it
to what it reports, also after a change with the remote. While the louver swings, and after the swing is
switched off again, the unit reports no position, and the select keeps the last one. Some units list a louver
they cannot move (docs/devices.md): disable its select in Home Assistant. A unit that moves its louvers without
listing them gets them with:

```yaml
mideai:
  supported_selects: [vertical_louver, horizontal_louver]
```

## Entities the unit does not offer

To know what a unit offers, `mideai` waits at boot until it has sent its capabilities, a few seconds and at most
10, before Wi-Fi starts. Then it hides the buttons, switches and selects the unit does not list, and the sensors it says it lacks:

| Hidden | When the unit's capabilities say |
| ------ | -------------------------------- |
| `humidity_setpoint` | no humidity setting (0x021F is 0) |
| `self_clean` binary sensor | no self clean (0x0039 is not 1) |
| `ioniser` | no ioniser (0x021E is not 1) |
| `aux_heat`, `aux_heat_only` | no electric heater (0x0219 is not 1) and no aux mode (0x0214) |

A sensor the unit does not mention stays: better a sensor too many than one too few. The climate entity gets the
modes, presets, swing modes and silent and turbo fan the unit reports in the same way (`autoconf`), and the target
range it reports (0x0225). A unit that reports no range gets 17 to 30 °C, as ESPHome's `midea`: units are known
that go no lower. When the capabilities are not known by then (the unit does not answer in time, or
`start_on_boot: false`), every entity is shown, and the climate entity offers every mode, preset, swing mode and fan
speed `mideai` can send, from 17 to 30 °C. This is decided once per boot.

`start_on_boot: false` is for developers only: the dongle only listens after boot and sends nothing until
`mideai.start` (see [docs/CAPTURING.md](docs/CAPTURING.md)). It skips the wait, so it shows everything, whether
the unit has it or not.

## Using it

`mideai` is not in ESPHome yet, so you pull it into your own ESPHome config straight from this repository with
[`external_components`](https://esphome.io/components/external_components.html). Nothing to install: ESPHome clones
it when you compile. It replaces `midea`, so do not use both for the same unit.

> **Needs the dev version of ESPHome.** `mideai` uses features that only come with the first ESPHome release of 2027,
> which is not out yet. With a released ESPHome (2026.x), compiling or flashing fails. Use the dev version until then: in
> the ESPHome Device Builder add-on, switch to its dev channel; with Docker, use `esphome/esphome:dev`; with pip, run
> `pip install git+https://github.com/esphome/esphome.git@dev`. This note goes away once ESPHome 2027 is released.

A complete example for the [SMLIGHT SLWF-01](https://smlight.tech/product/slwf-01) dongle (an ESP8266). Change the
names to yours:

```yaml
esphome:
  name: aircon

esp8266:
  board: esp12e

wifi:
  ssid: !secret wifi_ssid
  password: !secret wifi_password

api:

logger:
  baud_rate: 0  # the hardware UART talks to the AC

external_components:
  - source: github://maiksprenger/mideai@main  # every component in it: mideai loads the ones it needs

uart:
  id: ac_uart
  tx_pin: GPIO12
  rx_pin: GPIO14
  baud_rate: 9600  # every Midea unit; checked at validation

mideai:
  uart_id: ac_uart
  # energy_meters:  # only if you know your unit's: see Energy above
  #   total_energy:
  #     format: bcd
  #     scale: 0.01

# The room temperature for the unit to follow (optional), from any sensor
sensor:
  - platform: homeassistant
    id: room_temperature
    entity_id: sensor.living_room_temperature

climate:
  - platform: mideai
    name: Air conditioner
    external_sensor: room_temperature  # follow me, leave out if you do not want it
    beeper: false
```

Every sensor, binary sensor, button, switch and select in the tables above is created by the `mideai:` block with no further YAML
(the energy sensors only with their meter in `energy_meters`), and the technical ones start disabled in Home Assistant. The climate entity offers the modes, presets and swing modes the unit
reports at boot (`autoconf`, on by default), silent and turbo fan when it reports them, and fan only and sleep,
which every unit has: nothing to list. `supported_modes`, `supported_presets`, `supported_swing_modes`,
`custom_fan_modes` and `custom_presets` are there only for a unit that does not report everything it has: what they
list is added to what it reports.

The pins are those of the SLWF-01 Pro v2.1. With another ESP8266 or an ESP32 board, use the pins your unit is wired to.

To follow a branch or a release instead of `main`, change `@main` to `@<branch>` or `@<tag>`. While this is alpha,
pinning a commit (`@<commit>`) keeps a later change from surprising you. If something is off, or your
unit is not in [docs/devices.md](docs/devices.md) yet, [docs/CAPTURING.md](docs/CAPTURING.md) shows how to capture its
frames from boot and send them in an issue.

## Development

Needs `git` and [`uv`](https://docs.astral.sh/uv/).

```bash
script/setup-dev   # clone ESPHome into .esphome-dev/ and link this repository's files into it
script/test        # build and run the C++ unit tests with ESPHome's runner
script/coverage    # the same tests, measured: fails below 100% of lines and branches
script/format      # format C++ and Python as script/lint checks it: use this, not clang-format by hand
script/lint        # ruff and clang-format, using ESPHome's configs, and the layer rules (script/check_layers.py)
script/clang-tidy  # clang-tidy with ESPHome's checks, after script/test
```

Needs to be compiled against dev version of ESPHome, requires features that will only be released in the first 2027 release.
Runs on ESP32 (Arduino and ESP-IDF) and ESP8266.

## Standing on the shoulders of giants

This component stands on years of reverse engineering by other people. Thank you to:

- **[msmart-ng](https://github.com/mill1000/midea-msmart)** by Tucker Kern ([@mill1000](https://github.com/mill1000)),
  the main reference for the protocol and the source of most of our test frames. It continues
  [mac-zhou/midea-msmart](https://github.com/mac-zhou/midea-msmart) by Mac Zhou
  ([@mac-zhou](https://github.com/mac-zhou)), with earlier work by Colin Kuebler ([@kueblc](https://github.com/kueblc))
  and [NeoAcheron](https://github.com/NeoAcheron).
- **[midea-lan](https://github.com/wuwentao/midea-lan)** by Wentao Wu ([@wuwentao](https://github.com/wuwentao)),
  the second source of our test frames, with many captured from real units. It continues
  [midea-local](https://github.com/chemelli74/midea-local) and George Zhao's
  ([@georgezhao2010](https://github.com/georgezhao2010)) original midea_ac_lan.
- **[node-mideahvac](https://github.com/reneklootwijk/node-mideahvac)** and
  **[midea-uart](https://github.com/reneklootwijk/midea-uart)** by René Klootwijk
  ([@reneklootwijk](https://github.com/reneklootwijk)), for the UART handshake, the network status byte by byte,
  and test frames.
- **[MideaUART](https://github.com/dudanov/MideaUART)** and ESPHome's **`midea`** component by Sergey Dudanov
  ([@dudanov](https://github.com/dudanov)), which brought Midea air conditioners to ESPHome and define the behaviour
  `mideai` keeps.
- The projects these build on: [NeoAcheron/midea-ac-py](https://github.com/NeoAcheron/midea-ac-py),
  [andersonshatch/midea-ac-py](https://github.com/andersonshatch/midea-ac-py),
  [yitsushi/midea-air-condition](https://github.com/yitsushi/midea-air-condition).
- ESPHome's **`midea_portasplit`** component by [@Fexiven](https://github.com/Fexiven), for the PortaSplit protocol.
- **[blaueis-hvacshark](https://github.com/fabcoded/blaueis-hvacshark)** and
  **[blaueis-hvacshark-traces](https://github.com/fabcoded/blaueis-hvacshark-traces)** by Fabian Schwamborn
  ([@fabcoded](https://github.com/fabcoded)), for logic analyzer captures and their analysis. Its captures of an
  original Midea Wi-Fi module talking to its unit settled how `mideai` fills the frame header and the network
  status, where every library disagreed. His analysis of follow me in
  [dudanov/MideaUART#60](https://github.com/dudanov/MideaUART/pull/60), from the stock Wi-Fi stick and the wall
  controller, shapes how `mideai` switches follow me on and off.
- [@voidpointertonull](https://github.com/voidpointertonull), for pointing out in
  [dudanov/MideaUART#60](https://github.com/dudanov/MideaUART/pull/60) that the official way to start follow me is to
  set the temperature source with the 0x40 command first.
- [@WookyDO](https://github.com/WookyDO), for testing follow me on a Bosch Climate 7000i and sharing the frames
  ([dudanov/MideaUART#60](https://github.com/dudanov/MideaUART/pull/60)).
- Greg Cormier ([@gcormier](https://github.com/gcormier)), for the first pull requests from outside, and the
  first person brave enough to flash this.
- Everyone who posted frames and logs from their units in the issues of
  [midea-msmart](https://github.com/mill1000/midea-msmart/issues) and
  [midea-ac-py](https://github.com/mill1000/midea-ac-py/issues). Each test names the issue its frame came from.
- **[ESPHome](https://esphome.io)** and its maintainers, for the framework and the test and lint tooling we reuse.
- [smlight](https://smlight.tech/) for their amazing SLWF-01 dongle that got me hooked on all this.

[midea_ac_lan](https://github.com/wuwentao/midea_ac_lan), Wentao Wu's Home Assistant integration on midea-lan,
is the source of real group 5 frames from two units, thanked here with midea-lan.
[midea-local](https://github.com/chemelli74/midea-local), thanked above with midea-lan, was read for the frame
header (C-17), and its filter reset test is ported; the rest of its tests are in midea-lan.

Open work is listed in [TODO.md](TODO.md).

## License

Same as ESPHome: MIT for Python and other files, GPLv3 for C++. See [LICENSE](LICENSE).
