#pragma once

#include <cmath>
#include <cstdint>

namespace esphome::mideai_protocol {

// Everything the unit reports about itself, filled from state, properties and group data responses.
// A response only writes the fields it carries. An unknown float is NAN.
struct State {
  // State response (0xC0)
  float target_temperature{NAN};
  float indoor_temperature{NAN};
  float outdoor_temperature{NAN};

  // Group 1: outdoor unit and refrigerant circuit
  float indoor_ambient_temperature{NAN};   // T1
  float indoor_coil_temperature{NAN};      // T2
  float outdoor_coil_temperature{NAN};     // T3
  float outdoor_ambient_temperature{NAN};  // T4

  // Group 4: energy, in kWh and W. The unit uses BCD or binary; which one is not known in advance.
  float total_energy{NAN};
  float current_energy{NAN};
  float real_time_power{NAN};
  float total_energy_binary{NAN};
  float current_energy_binary{NAN};
  float real_time_power_binary{NAN};

  // Group 2: indoor fan, Group 5: outdoor fan, in RPM. Group 7: outdoor unit power in W.
  uint16_t target_indoor_fan_speed{0};
  uint16_t indoor_fan_speed{0};
  uint16_t outdoor_fan_speed{0};
  uint16_t outdoor_unit_power{0};

  // State response
  uint8_t operational_mode{0};
  uint8_t fan_speed{0};  // 0 to 100, or 102 for auto
  uint8_t swing_mode{0};
  uint8_t target_humidity{0};
  uint8_t error_code{0};

  // Group 1
  uint8_t compressor_frequency{0};
  uint8_t target_compressor_frequency{0};
  uint8_t compressor_current{0};
  uint8_t compressor_voltage{0};
  uint8_t discharge_pipe_temperature{0};  // TP

  // Group 5: 0 when the unit has no humidity sensor
  uint8_t indoor_humidity{0};

  // Group 11: louver angles in degrees
  uint8_t horizontal_louvers_angle{0};
  uint8_t vertical_louvers_angle{0};

  // Properties
  uint8_t swing_horizontal_angle{0};
  uint8_t swing_vertical_angle{0};
  uint8_t breeze_control{0};
  uint8_t breeze_away_direction{0};
  uint8_t cascade{0};
  uint8_t fresh_air{0};  // fan speed 0 to 100, 0 is off
  uint8_t rate_select{0};

  // State response
  bool power_on{false};
  bool turbo{false};
  bool eco{false};
  bool sleep{false};
  bool fahrenheit{false};
  bool filter_alert{false};
  bool display_on{false};
  bool freeze_protection{false};
  bool follow_me{false};
  bool purifier{false};
  bool aux_heat{false};
  bool independent_aux_heat{false};

  // Group 2 and 5
  bool water_pump_running{false};
  bool defrost{false};

  // Properties
  bool breeze_away{false};
  bool breezeless{false};
  bool flash{false};
  bool self_clean{false};
  bool ieco{false};
  bool out_silent{false};
  bool sound{false};
};

}  // namespace esphome::mideai_protocol
