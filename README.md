# mideai

AI-built, feature-complete, native ESPhome component to drive Midea-built aircons, built and tested against hundreds of traces.

An alternative to ESPHome's `midea` component that does not depend on external libraries. It keeps every feature of
`midea`, but its YAML is laid out differently (see [TODO.md](TODO.md) for the migration notes still to write). The aim is to propose it to ESPHome. How it is built is in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
and why in [docs/DECISIONS.md](docs/DECISIONS.md). How it is developed (tests first, protocol first, frames from other
projects and real units) is in [docs/APPROACH.md](docs/APPROACH.md). Units known to work are in
[docs/devices.md](docs/devices.md).

## Features

- 100% test coverage, CI, tested against hundreds of traces from other projects and our own
- native and modern ESPhome component
- iECO support
- all data available that we're aware of, e.g.
  . actual and target outside fan speed,
  . energy readings where available
  . temperature readings in tenths of degrees
  . auto-off/-on timers set via remote (let me know if you want to also be able to set them)
- Feed any room temperature to the aircon - they run more efficiently, the room actually gets to the desired temperature, and the compressor runs more steadily. It's called "Follow me" support, and this component can do it via the dongle, no infrared necessary!

### Sensors

`mideai` creates all of them, with default names, with nothing to configure. The technical ones start disabled in
Home Assistant; enable, rename or hide any of them on the device page. Not every unit reports every value; a
value the unit does not report stays unknown. The ones from a group of data make `mideai` ask the unit for that
group every 30 s; a group the unit does not answer is no longer asked for after three tries, until the next
start. Only the encoding of energy and power is set in the YAML, if the readings look wrong:

```yaml
mideai:
  energy_format: binary  # bcd (the default), binary, mixed, binary_centi or bcd_energy_binary_power
```

| Sensor | What | From | Enabled |
| ------ | ---- | ---- | ------- |
| `indoor_temperature` | Room temperature at the indoor unit, in tenths | state | yes |
| `outdoor_temperature` | Outdoor temperature, in tenths | state | yes |
| `humidity_setpoint` | Target humidity | state | |
| `error_code` | The unit's error code | state | yes |
| `power_on_timer`, `power_off_timer` | Minutes left on the on and off timers, as set with the remote | state | yes |
| `compressor_frequency`, `compressor_target_frequency` | Compressor frequency, actual and target | group 1 | |
| `compressor_current`, `compressor_voltage` | Compressor current and voltage | group 1 | |
| `indoor_ambient_temperature`, `indoor_coil_temperature` | T1 and T2 | group 1 | |
| `outdoor_coil_temperature`, `outdoor_ambient_temperature` | T3 and T4 | group 1 | |
| `discharge_temperature` | Compressor discharge temperature (TP) | group 1 | |
| `indoor_fan_actual_speed`, `indoor_fan_target_speed` | Indoor fan speed, actual and target, in RPM | group 2 | |
| `outdoor_fan_actual_speed` | Outdoor fan speed, actual, in RPM | group 3 | |
| `outdoor_fan_target_speed` | Outdoor fan speed, target, in RPM | group 5 | |
| `energy`, `current_energy`, `power` | Total energy, energy of this run, power (`energy_format` picks the encoding) | group 4 | yes |
| `indoor_humidity` | Room humidity, on units with a sensor | group 5 | |
| `compressor_runtime`, `compressor_hours` | Compressor run time this run, and in total | group 5 | |
| `outdoor_unit_power` | Power of the outdoor unit | group 7 | |
| `horizontal_louver_angle`, `vertical_louver_angle` | Louver angles | group 11 | |

## Development

Current state: alpha, testing possible, contact author first. Is running on the authors aircon fine. First draft of protocol layer is complete, with 400+ tests. The device layer's core and shell pass their tests; coverage of the device layer is not at 100% yet, so CI is red (D-019, D-020). No promises of a stable API yet. 

Needs `git` and [`uv`](https://docs.astral.sh/uv/).

```bash
script/setup-dev   # clone ESPHome into .esphome-dev/ and link this repository's files into it
script/test        # build and run the C++ unit tests with ESPHome's runner
script/coverage    # the same tests, measured: fails below 100% of lines and branches
script/lint        # ruff and clang-format, using ESPHome's configs
```

Runs on ESP32 (Arduino and ESP-IDF) and ESP8266, as `midea` does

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
- Everyone who posted frames and logs from their units in the issues of
  [midea-msmart](https://github.com/mill1000/midea-msmart/issues) and
  [midea-ac-py](https://github.com/mill1000/midea-ac-py/issues). Each test names the issue its frame came from.
- **[ESPHome](https://esphome.io)** and its maintainers, for the framework and the test and lint tooling we reuse.
- [smlight](https://smlight.tech/) for their amazing SLWF-01 dongle that got me hooked on all this.

Planned test source, to be thanked once used: [midea_ac_lan](https://github.com/wuwentao/midea_ac_lan).
[midea-local](https://github.com/chemelli74/midea-local), thanked above with midea-lan, was read for the frame
header (C-17); its own tests are not ported yet.

Open work is listed in [TODO.md](TODO.md).

## License

Same as ESPHome: MIT for Python and other files, GPLv3 for C++. See [LICENSE](LICENSE).
