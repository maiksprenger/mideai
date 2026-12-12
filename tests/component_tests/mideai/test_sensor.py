"""Tests for the sensor platform's YAML: a key per value, pointing at the hub with mideai_id."""

from collections.abc import Callable
from pathlib import Path

from esphome.components.mideai import sensor as mideai_sensor


def test_sensor_one(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """One sensor: the platform finds the only hub and sets that sensor only."""
    main_cpp = generate_main(component_config_path("sensor_outdoor.yaml"))

    assert "new(ac_sensors) mideai::MideaiSensor();" in main_cpp
    assert "ac_sensors->set_parent(ac);" in main_cpp
    assert (
        "ac_sensors->set_sensor(mideai::SensorType::SENSOR_TYPE_OUTDOOR_TEMPERATURE,"
        in main_cpp
    )
    assert main_cpp.count("ac_sensors->set_sensor(") == 1
    assert "set_power_format" not in main_cpp
    # The parent is set before the sensors, which ask it for their groups
    assert main_cpp.index("ac_sensors->set_parent(ac);") < main_cpp.index(
        "ac_sensors->set_sensor("
    )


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
