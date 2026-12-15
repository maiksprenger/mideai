"""Tests for the sensors the hub creates (mideai_sensors): all of them, with no YAML of their own."""

from collections.abc import Callable
from pathlib import Path

import pytest

from esphome import config_validation as cv
from esphome.components import mideai, mideai_binary_sensors, mideai_sensors
from esphome.const import CONF_UART_ID
from esphome.core import ID


def test_hub_creates_every_sensor(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """The hub alone creates every sensor but the energy ones with its default name; the technical ones start
    disabled."""
    main_cpp = generate_main(component_config_path("defaults.yaml"))

    assert "mideai_sensors::MideaiSensors();" in main_cpp
    sensors = main_cpp.count("->set_sensor(")
    assert sensors == len(mideai_sensors.SENSORS) - len(mideai_sensors.ENERGY_SENSORS)
    for key, (sensor_type, _) in mideai_sensors.SENSORS.items():
        created = f"->set_sensor({sensor_type}," in main_cpp
        assert created == (key not in mideai_sensors.ENERGY_SENSORS), key
    for key, (name, _) in mideai_sensors.DEFAULTS.items():
        if key not in mideai_sensors.ENERGY_SENSORS:
            assert f'ESPHOME_PSTR("{name}")' in main_cpp
    disabled = sum(
        1
        for key, (_, enabled) in mideai_sensors.DEFAULTS.items()
        if not enabled and key not in mideai_sensors.ENERGY_SENSORS
    )
    binary_disabled = sum(
        1 for _, enabled in mideai_binary_sensors.DEFAULTS.values() if not enabled
    )
    # The YAML comment in main.cpp lists the binary sensors too
    assert main_cpp.count("disabled_by_default: true") == disabled + binary_disabled
    assert "set_power_format" not in main_cpp
    # The parent is set before the sensors, which ask it for their groups
    assert main_cpp.index("->set_parent(ac);") < main_cpp.index("->set_sensor(")


def test_energy_meters(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """Each meter listed reaches the hub and creates its sensor; one not listed creates none."""
    main_cpp = generate_main(component_config_path("energy_meters.yaml"))

    assert (
        "ac->set_total_energy_meter(mideai_protocol::PowerFormat::POWER_FORMAT_BINARY, 0.1f);"
        in main_cpp
    )
    assert (
        "ac->set_power_meter(mideai_protocol::PowerFormat::POWER_FORMAT_BCD, 0.1f);"
        in main_cpp
    )
    assert "set_current_energy_meter" not in main_cpp
    for key, created in (
        ("total_energy", True),
        ("power", True),
        ("energy_this_run", False),
    ):
        sensor_type, _ = mideai_sensors.SENSORS[key]
        assert (f"->set_sensor({sensor_type}," in main_cpp) == created, key
    assert main_cpp.count("->set_sensor(") == len(mideai_sensors.SENSORS) - 1


@pytest.mark.parametrize(
    ("meter_format", "scale"),
    [("bcd", 0.01), ("BCD", "0.1"), ("mixed", 0.01), ("binary", 0.001)],
)
def test_meter_formats(meter_format, scale) -> None:
    """Any format takes any scale above 0: the user knows their unit."""
    config = mideai.CONFIG_SCHEMA(
        {
            CONF_UART_ID: ID("bus"),
            "energy_meters": {
                "energy_this_run": {"format": meter_format, "scale": scale}
            },
        }
    )
    meter = config["energy_meters"]["energy_this_run"]
    assert meter["format"] == mideai_sensors.METER_FORMATS[meter_format.lower()]
    assert meter["scale"] == float(scale)


@pytest.mark.parametrize(
    ("meter", "message"),
    [
        ({"format": "bcd"}, "scale"),
        ({"scale": 0.01}, "format"),
        ({}, "required key not provided"),
        ({"format": "binary", "scale": 0}, "higher than 0"),
        ({"format": "hex", "scale": 0.01}, "Unknown value"),
    ],
)
def test_meter_needs_format_and_scale(meter, message) -> None:
    """A meter needs both its format and a scale above 0."""
    with pytest.raises(cv.Invalid, match=message):
        mideai.CONFIG_SCHEMA(
            {CONF_UART_ID: ID("bus"), "energy_meters": {"power": meter}}
        )


def test_unknown_meter_refused() -> None:
    """Only the three fields of group 4 are meters."""
    with pytest.raises(cv.Invalid, match="extra keys not allowed"):
        mideai.CONFIG_SCHEMA(
            {
                CONF_UART_ID: ID("bus"),
                "energy_meters": {"outdoor_unit_power": {"format": "bcd", "scale": 1}},
            }
        )


def test_sensors_are_not_configured() -> None:
    """Users configure no sensors: they rename or disable them in Home Assistant."""
    with pytest.raises(cv.Invalid, match="creates its sensors itself"):
        mideai.CONFIG_SCHEMA(
            {CONF_UART_ID: ID("bus"), "sensors": {"power": {"name": "Power"}}}
        )


def test_defaults_cover_every_sensor() -> None:
    """Every sensor has a default name, and the everyday ones start enabled."""
    assert set(mideai_sensors.DEFAULTS) == set(mideai_sensors.SENSORS)
    for key in ("indoor_temperature", "outdoor_temperature", "total_energy", "power"):
        assert mideai_sensors.DEFAULTS[key][1], key
    for key in (
        "compressor_frequency",
        "outdoor_fan_actual_speed",
        "indoor_coil_temperature",
    ):
        assert not mideai_sensors.DEFAULTS[key][1], key


def test_sensor_keys_match_the_cpp() -> None:
    """One sensor per SensorType in sensor_mapping.h."""
    header = (Path(mideai_sensors.__file__).parent / "sensor_mapping.h").read_text()
    types = [
        line.strip().split(" ")[0].rstrip(",")
        for line in header.splitlines()
        if line.strip().startswith("SENSOR_TYPE_") and "COUNT" not in line
    ]
    assert sorted(
        str(t).split("::")[-1] for t, _ in mideai_sensors.SENSORS.values()
    ) == sorted(types)
