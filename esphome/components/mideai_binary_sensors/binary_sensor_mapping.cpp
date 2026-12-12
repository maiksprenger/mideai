#include "binary_sensor_mapping.h"

namespace esphome::mideai_binary_sensors {

using mideai_protocol::ResponseType;
using mideai_protocol::State;

static constexpr uint32_t response_bit(ResponseType type) { return 1u << static_cast<uint8_t>(type); }

// The state response, and the unrequested state report (0xA0), which the parser reports as the state
static constexpr uint32_t FROM_STATE = response_bit(ResponseType::RESPONSE_TYPE_STATE);
// The compressor frequency also comes in the outdoor unit report (0xA5)
static constexpr uint32_t FROM_GROUP_1_OR_REPORT =
    response_bit(ResponseType::RESPONSE_TYPE_GROUP_1) | response_bit(ResponseType::RESPONSE_TYPE_OUTDOOR_UNIT_REPORT);
static constexpr uint32_t FROM_GROUP_2 = response_bit(ResponseType::RESPONSE_TYPE_GROUP_2);
static constexpr uint32_t FROM_GROUP_5 = response_bit(ResponseType::RESPONSE_TYPE_GROUP_5);

struct BinarySensorInfo {
  uint8_t group;
  uint32_t sources;
};

// By BinarySensorType
static constexpr BinarySensorInfo BINARY_SENSORS[] = {
    {0, FROM_STATE},              // error
    {0, FROM_STATE},              // filter alert
    {0, FROM_STATE},              // fresh air filter alert
    {0, FROM_STATE},              // display
    {0, FROM_STATE},              // follow me
    {0, FROM_STATE},              // fahrenheit
    {0, FROM_STATE},              // aux heat
    {0, FROM_STATE},              // aux heat only
    {0, FROM_STATE},              // purifier
    {0, FROM_STATE},              // power saving
    {0, FROM_STATE},              // natural wind
    {0, FROM_STATE},              // dry clean
    {0, FROM_STATE},              // comfort mode
    {1, FROM_GROUP_1_OR_REPORT},  // compressor running
    {2, FROM_GROUP_2},            // water pump
    {5, FROM_GROUP_5},            // defrost
};
static_assert(sizeof(BINARY_SENSORS) / sizeof(BINARY_SENSORS[0]) ==
                  static_cast<size_t>(BinarySensorType::BINARY_SENSOR_TYPE_COUNT),
              "one entry per binary sensor type");

bool binary_sensor_value(BinarySensorType type, const State &state) {
  switch (type) {
    case BinarySensorType::BINARY_SENSOR_TYPE_ERROR:
      return state.error_code != 0;
    case BinarySensorType::BINARY_SENSOR_TYPE_FILTER_ALERT:
      return state.filter_alert;
    case BinarySensorType::BINARY_SENSOR_TYPE_FRESH_FILTER_ALERT:
      return state.fresh_filter_timeout;
    case BinarySensorType::BINARY_SENSOR_TYPE_DISPLAY:
      return state.display_on;
    case BinarySensorType::BINARY_SENSOR_TYPE_FOLLOW_ME:
      return state.follow_me;
    case BinarySensorType::BINARY_SENSOR_TYPE_FAHRENHEIT:
      return state.fahrenheit;
    case BinarySensorType::BINARY_SENSOR_TYPE_AUX_HEAT:
      return state.aux_heat;
    case BinarySensorType::BINARY_SENSOR_TYPE_AUX_HEAT_ONLY:
      return state.independent_aux_heat;
    case BinarySensorType::BINARY_SENSOR_TYPE_PURIFIER:
      return state.purifier;
    case BinarySensorType::BINARY_SENSOR_TYPE_POWER_SAVING:
      return state.power_saving;
    case BinarySensorType::BINARY_SENSOR_TYPE_NATURAL_WIND:
      return state.natural_wind;
    case BinarySensorType::BINARY_SENSOR_TYPE_DRY_CLEAN:
      return state.dry;
    case BinarySensorType::BINARY_SENSOR_TYPE_COMFORT_MODE:
      return state.comfort_mode;
    case BinarySensorType::BINARY_SENSOR_TYPE_COMPRESSOR_RUNNING:
      return state.compressor_frequency != 0;
    case BinarySensorType::BINARY_SENSOR_TYPE_WATER_PUMP:
      return state.water_pump_running;
    case BinarySensorType::BINARY_SENSOR_TYPE_DEFROST:
      return state.defrost;
    default:
      return false;
  }
}

uint8_t binary_sensor_group(BinarySensorType type) {
  const auto index = static_cast<size_t>(type);
  return index < static_cast<size_t>(BinarySensorType::BINARY_SENSOR_TYPE_COUNT) ? BINARY_SENSORS[index].group : 0;
}

bool binary_sensor_updated_by(BinarySensorType type, ResponseType response) {
  const auto index = static_cast<size_t>(type);
  if (index >= static_cast<size_t>(BinarySensorType::BINARY_SENSOR_TYPE_COUNT))
    return false;
  return (BINARY_SENSORS[index].sources & response_bit(response)) != 0;
}

}  // namespace esphome::mideai_binary_sensors
