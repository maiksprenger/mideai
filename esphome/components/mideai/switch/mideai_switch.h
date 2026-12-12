#pragma once

// Switches (layer 3): one flag of the unit's state each. A switch shows what the unit reports and asks for a
// change through the hub; it is not optimistic, the unit's answer moves it.

#include <cstdint>

#include "esphome/components/mideai/mideai.h"
#include "esphome/components/mideai_protocol/state.h"
#include "esphome/components/switch/switch.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

namespace esphome::mideai {

enum class SwitchKind : uint8_t {
  // The front display (state byte 14), switched with the display toggle (C-26)
  SWITCH_KIND_DISPLAY,
  // The ionizer, anion (state and set state byte 9, 0x20)
  SWITCH_KIND_PURIFIER,
};

// What the unit reports for this switch.
bool switch_value(SwitchKind kind, const mideai_protocol::State &state);

class MideaiSwitch : public switch_::Switch, public Component, public Parented<Mideai> {
 public:
  void setup() override;
  void dump_config() override;

  void set_kind(SwitchKind kind) { this->kind_ = kind; }

 protected:
  void write_state(bool state) override;
  void on_response_(mideai_protocol::ResponseType type);

  SwitchKind kind_{SwitchKind::SWITCH_KIND_DISPLAY};
  // The state comes every second: published only when it changed
  bool published_{false};
};

}  // namespace esphome::mideai
