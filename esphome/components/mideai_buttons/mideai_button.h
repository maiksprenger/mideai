#pragma once

// The buttons (layer 3): actions on the unit that have no state of their own, created by the hub. What each does
// is in the hub; a button only calls it.

#include <cstdint>

#include "esphome/components/button/button.h"
#include "esphome/components/mideai/mideai.h"
#include "esphome/core/helpers.h"

namespace esphome::mideai_buttons {

enum class ButtonType : uint8_t {
  // Starts the unit's self clean, on units whose capabilities list it; the self clean binary sensor shows whether
  // it runs
  BUTTON_TYPE_SELF_CLEAN = 0,
  BUTTON_TYPE_COUNT,
};

class MideaiButton : public button::Button, public Parented<mideai::Mideai> {
 public:
  void set_type(ButtonType type) { this->type_ = type; }

 protected:
  void press_action() override;

  ButtonType type_{ButtonType::BUTTON_TYPE_COUNT};
};

}  // namespace esphome::mideai_buttons
