"""Tests for the sensor platform's YAML: a key per value, pointing at the hub with mideai_id."""

from collections.abc import Callable
from pathlib import Path

from esphome.components.mideai import sensor as mideai_sensor


def test_sensor_defaults(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """A bare platform creates every sensor with its default name; the technical ones start disabled."""
    main_cpp = generate_main(component_config_path("sensor_defaults.yaml"))

    assert "new(ac_sensors) mideai::MideaiSensor();" in main_cpp
    assert "ac_sensors->set_parent(ac);" in main_cpp
    assert main_cpp.count("ac_sensors->set_sensor(") == len(mideai_sensor.SENSORS)
    for name, _ in mideai_sensor.DEFAULTS.values():
        assert f'ESPHOME_PSTR("{name}")' in main_cpp
    disabled = sum(1 for _, enabled in mideai_sensor.DEFAULTS.values() if not enabled)
    assert main_cpp.count("disabled_by_default: true") == disabled
    assert "set_power_format" not in main_cpp
    # The parent is set before the sensors, which ask it for their groups
    assert main_cpp.index("ac_sensors->set_parent(ac);") < main_cpp.index(
        "ac_sensors->set_sensor("
    )


def test_sensor_defaults_cover_every_key() -> None:
    """Every sensor has a default name, and the everyday ones start enabled."""
    assert set(mideai_sensor.DEFAULTS) == set(mideai_sensor.SENSORS)
    for key in ("indoor_temperature", "outdoor_temperature", "energy", "power"):
        assert mideai_sensor.DEFAULTS[key][1], key
    for key in ("compressor_frequency", "outdoor_fan_speed", "indoor_coil_temperature"):
        assert not mideai_sensor.DEFAULTS[key][1], key


def test_sensor_some(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """A key renames its sensor, and enables it if it was technical; false leaves a sensor out."""
    main_cpp = generate_main(component_config_path("sensor_some.yaml"))

    assert main_cpp.count("ac_sensors->set_sensor(") == len(mideai_sensor.SENSORS) - 3
    for left_out in ("ENERGY,", "POWER,", "CURRENT_ENERGY,"):
        assert f"SensorType::SENSOR_TYPE_{left_out}" not in main_cpp
    assert 'ESPHOME_PSTR("Outside")' in main_cpp
    assert 'ESPHOME_PSTR("Outdoor fan")' in main_cpp
    assert 'ESPHOME_PSTR("Outdoor temperature")' not in main_cpp
    disabled = sum(1 for _, enabled in mideai_sensor.DEFAULTS.values() if not enabled)
    assert main_cpp.count("disabled_by_default: true") == disabled - 1


def test_sensor_all(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """Every key reaches the platform with its sensor type, and energy_format reaches the hub."""
    main_cpp = generate_main(component_config_path("sensor.yaml"))

    assert main_cpp.count("ac_sensors->set_sensor(") == len(mideai_sensor.SENSORS)
    for sensor_type, _ in mideai_sensor.SENSORS.values():
        assert f"ac_sensors->set_sensor({sensor_type}," in main_cpp
    assert (
        "ac->set_power_format(mideai_protocol::PowerFormat::POWER_FORMAT_BINARY);"
        in main_cpp
    )
    assert main_cpp.index("ac_sensors->set_parent(ac);") < main_cpp.index(
        "ac_sensors->set_sensor("
    )


def test_sensor_keys_match_the_cpp() -> None:
    """One key per SensorType in sensor_mapping.h."""
    header = (Path(mideai_sensor.__file__).parent / "sensor_mapping.h").read_text()
    types = [
        line.strip().split(" ")[0].rstrip(",")
        for line in header.splitlines()
        if line.strip().startswith("SENSOR_TYPE_") and "COUNT" not in line
    ]
    assert len(types) == len(mideai_sensor.SENSORS)
    assert sorted(
        str(t).split("::")[-1] for t, _ in mideai_sensor.SENSORS.values()
    ) == sorted(types)
