# The sensors (layer 3): every value the unit reports (sensor_mapping.h), created by the mideai hub with no YAML
# of their own, but for the energy sensors, which need energy_format and energy_scale. The technical ones start
# disabled in Home Assistant. Every group of data is polled every 30 s;
# the link stops asking for a group the unit does not answer. Loaded by mideai.
import esphome.codegen as cg
from esphome.components import sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_DISABLED_BY_DEFAULT,
    CONF_ENERGY,
    CONF_NAME,
    CONF_OUTDOOR_TEMPERATURE,
    CONF_POWER,
    DEVICE_CLASS_CURRENT,
    DEVICE_CLASS_DURATION,
    DEVICE_CLASS_ENERGY,
    DEVICE_CLASS_FREQUENCY,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_POWER,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    ICON_FAN,
    ICON_TIMER,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_AMPERE,
    UNIT_CELSIUS,
    UNIT_DEGREES,
    UNIT_HERTZ,
    UNIT_HOUR,
    UNIT_KILOWATT_HOURS,
    UNIT_MINUTE,
    UNIT_PERCENT,
    UNIT_REVOLUTIONS_PER_MINUTE,
    UNIT_SECOND,
    UNIT_VOLT,
    UNIT_WATT,
)

CODEOWNERS = ["@maiksprenger"]
DOMAIN = "mideai_sensors"
DEPENDENCIES = ["mideai"]
AUTO_LOAD = ["sensor"]

CONF_ENERGY_FORMAT = "energy_format"
CONF_ENERGY_SCALE = "energy_scale"
CONF_MIDEAI_SENSORS = "mideai_sensors"

mideai_sensors_ns = cg.esphome_ns.namespace("mideai_sensors")
MideaiSensors = mideai_sensors_ns.class_("MideaiSensors", cg.Component)
SensorType = mideai_sensors_ns.enum("SensorType", is_class=True)

PowerFormat = cg.esphome_ns.namespace("mideai_protocol").enum(
    "PowerFormat", is_class=True
)
# How the unit encodes group 4 (response.h): the number format, and the kWh one step of the energy counters is
# worth. Units do not report either, and their capabilities are no guide (0x0216, C-04), so both are set in the
# YAML; only then are the energy sensors created. Keyed by (format, scale); a combination no unit is known to
# use is refused. Power is in 0.1 W in every one.
ENERGY_FORMATS = {
    ("bcd", 0.01): PowerFormat.POWER_FORMAT_BCD,
    ("mixed", 0.01): PowerFormat.POWER_FORMAT_MIXED,
    ("bcd_energy_binary_power", 0.01): PowerFormat.POWER_FORMAT_BCD_ENERGY_BINARY_POWER,
    ("binary", 0.1): PowerFormat.POWER_FORMAT_BINARY,
    ("binary", 0.01): PowerFormat.POWER_FORMAT_BINARY_CENTI,
}
ENERGY_SCALES = sorted({scale for _, scale in ENERGY_FORMATS})

# The sensors of group 4, created only with energy_format and energy_scale
ENERGY_SENSORS = (CONF_ENERGY, "current_energy", CONF_POWER)


def _temperature(**kwargs):
    return sensor.sensor_schema(
        unit_of_measurement=UNIT_CELSIUS,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_TEMPERATURE,
        state_class=STATE_CLASS_MEASUREMENT,
        **kwargs,
    )


def _diagnostic_temperature():
    return _temperature(entity_category=ENTITY_CATEGORY_DIAGNOSTIC)


def _fan_speed():
    return sensor.sensor_schema(
        unit_of_measurement=UNIT_REVOLUTIONS_PER_MINUTE,
        icon=ICON_FAN,
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    )


def _timer():
    return sensor.sensor_schema(
        unit_of_measurement=UNIT_MINUTE,
        icon=ICON_TIMER,
        accuracy_decimals=0,
        device_class=DEVICE_CLASS_DURATION,
    )


def _diagnostic(unit, device_class=None, accuracy=0, icon=None):
    kwargs = {"icon": icon} if icon else {}
    if device_class:
        kwargs["device_class"] = device_class
    return sensor.sensor_schema(
        unit_of_measurement=unit,
        accuracy_decimals=accuracy,
        state_class=STATE_CLASS_MEASUREMENT,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        **kwargs,
    )


# key: (SensorType, schema). The group each needs is in sensor_mapping.cpp; the C++ asks the hub for it. The
# default name and whether a sensor starts enabled in Home Assistant are in DEFAULTS below.
SENSORS = {
    # The state, polled anyway
    "indoor_temperature": (SensorType.SENSOR_TYPE_INDOOR_TEMPERATURE, _temperature()),
    CONF_OUTDOOR_TEMPERATURE: (
        SensorType.SENSOR_TYPE_OUTDOOR_TEMPERATURE,
        _temperature(),
    ),
    "humidity_setpoint": (
        SensorType.SENSOR_TYPE_HUMIDITY_SETPOINT,
        sensor.sensor_schema(
            unit_of_measurement=UNIT_PERCENT,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_HUMIDITY,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    "error_code": (
        SensorType.SENSOR_TYPE_ERROR_CODE,
        sensor.sensor_schema(
            icon="mdi:alert-circle-outline",
            accuracy_decimals=0,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    ),
    "power_on_timer": (SensorType.SENSOR_TYPE_POWER_ON_TIMER, _timer()),
    "power_off_timer": (SensorType.SENSOR_TYPE_POWER_OFF_TIMER, _timer()),
    # Group 1. The units of current and voltage are as midea-lan reads the bytes, not checked on a unit yet.
    "compressor_frequency": (
        SensorType.SENSOR_TYPE_COMPRESSOR_FREQUENCY,
        _diagnostic(UNIT_HERTZ, DEVICE_CLASS_FREQUENCY),
    ),
    "compressor_target_frequency": (
        SensorType.SENSOR_TYPE_COMPRESSOR_TARGET_FREQUENCY,
        _diagnostic(UNIT_HERTZ, DEVICE_CLASS_FREQUENCY),
    ),
    "compressor_current": (
        SensorType.SENSOR_TYPE_COMPRESSOR_CURRENT,
        _diagnostic(UNIT_AMPERE, DEVICE_CLASS_CURRENT),
    ),
    "compressor_voltage": (
        SensorType.SENSOR_TYPE_COMPRESSOR_VOLTAGE,
        _diagnostic(UNIT_VOLT, DEVICE_CLASS_VOLTAGE),
    ),
    "indoor_ambient_temperature": (
        SensorType.SENSOR_TYPE_INDOOR_AMBIENT_TEMPERATURE,
        _diagnostic_temperature(),
    ),
    "indoor_coil_temperature": (
        SensorType.SENSOR_TYPE_INDOOR_COIL_TEMPERATURE,
        _diagnostic_temperature(),
    ),
    "outdoor_coil_temperature": (
        SensorType.SENSOR_TYPE_OUTDOOR_COIL_TEMPERATURE,
        _diagnostic_temperature(),
    ),
    "outdoor_ambient_temperature": (
        SensorType.SENSOR_TYPE_OUTDOOR_AMBIENT_TEMPERATURE,
        _diagnostic_temperature(),
    ),
    "discharge_temperature": (
        SensorType.SENSOR_TYPE_DISCHARGE_TEMPERATURE,
        _diagnostic(UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE),
    ),
    # Group 2 and 3
    "indoor_fan_actual_speed": (
        SensorType.SENSOR_TYPE_INDOOR_FAN_ACTUAL_SPEED,
        _fan_speed(),
    ),
    "indoor_fan_target_speed": (
        SensorType.SENSOR_TYPE_INDOOR_FAN_TARGET_SPEED,
        _fan_speed(),
    ),
    "outdoor_fan_actual_speed": (
        SensorType.SENSOR_TYPE_OUTDOOR_FAN_ACTUAL_SPEED,
        _fan_speed(),
    ),
    # Group 4
    CONF_ENERGY: (
        SensorType.SENSOR_TYPE_ENERGY,
        sensor.sensor_schema(
            unit_of_measurement=UNIT_KILOWATT_HOURS,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_ENERGY,
            state_class=STATE_CLASS_TOTAL_INCREASING,
        ),
    ),
    "current_energy": (
        SensorType.SENSOR_TYPE_CURRENT_ENERGY,
        sensor.sensor_schema(
            unit_of_measurement=UNIT_KILOWATT_HOURS,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_ENERGY,
            state_class=STATE_CLASS_TOTAL,
        ),
    ),
    CONF_POWER: (
        SensorType.SENSOR_TYPE_POWER,
        sensor.sensor_schema(
            unit_of_measurement=UNIT_WATT,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_POWER,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    # Group 5
    "indoor_humidity": (
        SensorType.SENSOR_TYPE_INDOOR_HUMIDITY,
        sensor.sensor_schema(
            unit_of_measurement=UNIT_PERCENT,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_HUMIDITY,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    "outdoor_fan_target_speed": (
        SensorType.SENSOR_TYPE_OUTDOOR_FAN_TARGET_SPEED,
        _fan_speed(),
    ),
    "compressor_runtime": (
        SensorType.SENSOR_TYPE_COMPRESSOR_RUNTIME,
        _diagnostic(UNIT_SECOND, DEVICE_CLASS_DURATION, icon=ICON_TIMER),
    ),
    "compressor_hours": (
        SensorType.SENSOR_TYPE_COMPRESSOR_HOURS,
        sensor.sensor_schema(
            unit_of_measurement=UNIT_HOUR,
            icon=ICON_TIMER,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_DURATION,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    ),
    # Group 7 and 11
    "outdoor_unit_power": (
        SensorType.SENSOR_TYPE_OUTDOOR_UNIT_POWER,
        _diagnostic(UNIT_WATT, DEVICE_CLASS_POWER),
    ),
    "horizontal_louver_angle": (
        SensorType.SENSOR_TYPE_HORIZONTAL_LOUVER_ANGLE,
        _diagnostic(UNIT_DEGREES, icon="mdi:angle-acute"),
    ),
    "vertical_louver_angle": (
        SensorType.SENSOR_TYPE_VERTICAL_LOUVER_ANGLE,
        _diagnostic(UNIT_DEGREES, icon="mdi:angle-acute"),
    ),
}

# key: (default name, enabled in Home Assistant by default). The technical ones start disabled; Home Assistant
# shows them once enabled. They are polled either way, so an enabled one has a value within 30 s.
DEFAULTS = {
    "indoor_temperature": ("Indoor temperature", True),
    CONF_OUTDOOR_TEMPERATURE: ("Outdoor temperature", True),
    "humidity_setpoint": ("Humidity setpoint", False),
    "error_code": ("Error code", True),
    "power_on_timer": ("Power on timer", True),
    "power_off_timer": ("Power off timer", True),
    "compressor_frequency": ("Compressor frequency", False),
    "compressor_target_frequency": ("Compressor target frequency", False),
    "compressor_current": ("Compressor current", False),
    "compressor_voltage": ("Compressor voltage", False),
    "indoor_ambient_temperature": ("Indoor ambient temperature", False),
    "indoor_coil_temperature": ("Indoor coil temperature", False),
    "outdoor_coil_temperature": ("Outdoor coil temperature", False),
    "outdoor_ambient_temperature": ("Outdoor ambient temperature", False),
    "discharge_temperature": ("Discharge temperature", False),
    "indoor_fan_actual_speed": ("Indoor fan actual speed", False),
    "indoor_fan_target_speed": ("Indoor fan target speed", False),
    "outdoor_fan_actual_speed": ("Outdoor fan actual speed", False),
    CONF_ENERGY: ("Energy", True),
    "current_energy": ("Energy this run", True),
    CONF_POWER: ("Power", True),
    "indoor_humidity": ("Indoor humidity", False),
    "outdoor_fan_target_speed": ("Outdoor fan target speed", False),
    "compressor_runtime": ("Compressor runtime", False),
    "compressor_hours": ("Compressor hours", False),
    "outdoor_unit_power": ("Outdoor unit power", False),
    "horizontal_louver_angle": ("Horizontal louver angle", False),
    "vertical_louver_angle": ("Vertical louver angle", False),
}


def _default(key):
    name, enabled = DEFAULTS[key]
    return {CONF_NAME: name, CONF_DISABLED_BY_DEFAULT: not enabled}


# The sensors, all with their defaults. The hub validates this with an empty dict: users configure none.
def _no_user_config(value):
    if value:
        raise cv.Invalid(
            "mideai creates its sensors itself; rename or disable them in Home Assistant"
        )
    return value


SENSORS_SCHEMA = cv.All(
    _no_user_config,
    cv.Schema(
        {
            cv.Optional(key, default=_default(key)): schema
            for key, (_, schema) in SENSORS.items()
        }
    ),
)


def _energy_scale(value):
    value = cv.positive_float(value)
    if value not in ENERGY_SCALES:
        raise cv.Invalid(
            f"energy_scale is the kWh per step: one of {', '.join(map(str, ENERGY_SCALES))}"
        )
    return value


ENERGY_TOGETHER = "energy_format and energy_scale are set together, or not at all"

# For the hub's schema
HUB_SCHEMA = {
    cv.GenerateID(CONF_MIDEAI_SENSORS): cv.declare_id(MideaiSensors),
    # How the unit encodes energy and power (group 4), both or neither; without them there are no energy sensors
    cv.Inclusive(CONF_ENERGY_FORMAT, "energy", msg=ENERGY_TOGETHER): cv.one_of(
        *sorted({energy_format for energy_format, _ in ENERGY_FORMATS}), lower=True
    ),
    cv.Inclusive(CONF_ENERGY_SCALE, "energy", msg=ENERGY_TOGETHER): _energy_scale,
    cv.Optional("sensors", default={}): SENSORS_SCHEMA,
}


def validate_hub(config):
    """Refuses an energy format and scale that no unit is known to use: the hub's whole-config check."""
    if CONF_ENERGY_FORMAT in config:
        key = (config[CONF_ENERGY_FORMAT], config[CONF_ENERGY_SCALE])
        if key not in ENERGY_FORMATS:
            raise cv.Invalid(
                f"No unit is known to report {key[0]} energy in steps of {key[1]} kWh. If yours does, "
                "please open an issue with its group 4 frames",
                path=[CONF_ENERGY_SCALE],
            )
    return config


async def to_code_for_hub(hub, config):
    """Creates every sensor for the hub `hub` from the hub's validated `config`."""
    var = cg.new_Pvariable(config[CONF_MIDEAI_SENSORS])
    await cg.register_component(var, {})
    cg.add(var.set_parent(hub))
    energy = CONF_ENERGY_FORMAT in config
    if energy:
        energy_format = (config[CONF_ENERGY_FORMAT], config[CONF_ENERGY_SCALE])
        cg.add(hub.set_power_format(ENERGY_FORMATS[energy_format]))
    for key, (sensor_type, _) in SENSORS.items():
        if key in ENERGY_SENSORS and not energy:
            continue
        sens = await sensor.new_sensor(config["sensors"][key])
        cg.add(var.set_sensor(sensor_type, sens))
