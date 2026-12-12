#include "mideai_button.h"

#include "esphome/core/log.h"

namespace esphome::mideai_buttons {

static const char *const TAG = "mideai_buttons";

void MideaiButton::press_action() {
  // The hub logs why an action was not sent
  if (this->type_ == ButtonType::BUTTON_TYPE_SELF_CLEAN) {
    this->parent_->start_self_clean();
  } else {
    ESP_LOGW(TAG, "Button of unknown type %u pressed", static_cast<unsigned>(this->type_));
  }
}

}  // namespace esphome::mideai_buttons
