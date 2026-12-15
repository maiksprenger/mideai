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


def test_energy_format(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """energy_format and energy_scale reach the hub, and create the energy sensors."""
    main_cpp = generate_main(component_config_path("energy_format.yaml"))

    assert (
        "ac->set_power_format(mideai_protocol::PowerFormat::POWER_FORMAT_BINARY);"
        in main_cpp
    )
    assert "ac->set_energy_scale(0.1f);" in main_cpp
    for key in mideai_sensors.ENERGY_SENSORS:
        sensor_type, _ = mideai_sensors.SENSORS[key]
        assert f"->set_sensor({sensor_type}," in main_cpp
    assert main_cpp.count("->set_sensor(") == len(mideai_sensors.SENSORS)


@pytest.mark.parametrize(
    ("energy_format", "energy_scale"),
    [
        ("bcd", 0.01),
        ("BCD", "0.1"),
        ("mixed", 0.01),
        ("bcd_energy_binary_power", 0.01),
        ("binary", 0.1),
        ("binary", 0.001),
    ],
)
def test_energy_formats(energy_format, energy_scale) -> None:
    """Any format takes any scale: the user knows their unit."""
    config = mideai.CONFIG_SCHEMA(
        {
            CONF_UART_ID: ID("bus"),
            "energy_format": energy_format,
            "energy_scale": energy_scale,
        }
    )
    assert (
        config["energy_format"] == mideai_sensors.ENERGY_FORMATS[energy_format.lower()]
    )
    assert config["energy_scale"] == float(energy_scale)


@pytest.mark.parametrize(
    ("energy", "message"),
    [
        ({"energy_format": "bcd"}, "set together"),
        ({"energy_scale": 0.01}, "set together"),
        ({"energy_format": "binary", "energy_scale": 0}, "higher than 0"),
        ({"energy_format": "hex", "energy_scale": 0.01}, "Unknown value"),
    ],
)
def test_energy_format_and_scale_together(energy, message) -> None:
    """Format and scale come together, with a scale above 0."""
    with pytest.raises(cv.Invalid, match=message):
        mideai.CONFIG_SCHEMA({CONF_UART_ID: ID("bus"), **energy})


def test_sensors_are_not_configured() -> None:
    """Users configure no sensors: they rename or disable them in Home Assistant."""
    with pytest.raises(cv.Invalid, match="creates its sensors itself"):
        mideai.CONFIG_SCHEMA(
            {CONF_UART_ID: ID("bus"), "sensors": {"power": {"name": "Power"}}}
        )


def test_defaults_cover_every_sensor() -> None:
    """Every sensor has a default name, and the everyday ones start enabled."""
    assert set(mideai_sensors.DEFAULTS) == set(mideai_sensors.SENSORS)
    for key in ("indoor_temperature", "outdoor_temperature", "energy", "power"):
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
