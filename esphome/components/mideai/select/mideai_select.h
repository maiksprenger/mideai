#pragma once

// Selects (layer 3): the fixed vane positions, written as the swing angle properties (0x0009 vertical, 0x000A
// horizontal) with set properties (0xB0), as msmart-ng and midea-lan send them. A position stops the swing on
// its axis.

#include <array>
#include <cstddef>
#include <cstdint>

#include "esphome/components/mideai/mideai.h"
#include "esphome/components/mideai_protocol/command.h"
#include "esphome/components/select/select.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

namespace esphome::mideai {

enum class VaneAxis : uint8_t {
  VANE_AXIS_VERTICAL,
  VANE_AXIS_HORIZONTAL,
};

// The angles of the options 1 to 5, as msmart-ng's SwingAngle (POS_1 to POS_5). 0 means swinging or not known.
static constexpr std::array<uint8_t, 5> VANE_ANGLES{1, 25, 50, 75, 100};
static constexpr size_t NO_VANE_POSITION = VANE_ANGLES.size();

// The option nearest to an angle the unit reports, NO_VANE_POSITION for 0.
size_t vane_position(uint8_t angle);
// The set properties command that moves the vane of `axis` to the option `position`.
mideai_protocol::SetPropertiesCommand vane_command(VaneAxis axis, size_t position, bool beeper);

class MideaiVaneSelect : public select::Select, public Component, public Parented<Mideai> {
 public:
  void setup() override;
  void dump_config() override;

  void set_axis(VaneAxis axis) { this->axis_ = axis; }
  void set_beeper(bool beeper) { this->beeper_ = beeper; }

 protected:
  void control(size_t index) override;
  void on_response_(mideai_protocol::ResponseType type);

  VaneAxis axis_{VaneAxis::VANE_AXIS_VERTICAL};
  bool beeper_{false};
};

}  // namespace esphome::mideai
