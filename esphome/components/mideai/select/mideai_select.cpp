#include "mideai_select.h"

#include <cstdlib>

#include "esphome/core/log.h"

namespace esphome::mideai {

static const char *const TAG = "mideai.select";

using mideai_protocol::PropertyId;
using mideai_protocol::ResponseType;
using mideai_protocol::SetPropertiesCommand;

size_t vane_position(uint8_t angle) {
  if (angle == 0)
    return NO_VANE_POSITION;
  size_t nearest = 0;
  for (size_t i = 1; i < VANE_ANGLES.size(); i++) {
    if (std::abs(angle - VANE_ANGLES[i]) < std::abs(angle - VANE_ANGLES[nearest]))
      nearest = i;
  }
  return nearest;
}

SetPropertiesCommand vane_command(VaneAxis axis, size_t position, bool beeper) {
  SetPropertiesCommand command;
  const PropertyId id = axis == VaneAxis::VANE_AXIS_VERTICAL ? PropertyId::PROPERTY_ID_SWING_UD_ANGLE
                                                             : PropertyId::PROPERTY_ID_SWING_LR_ANGLE;
  command.add({id, VANE_ANGLES[position]});
  // The prompt tone follows the beeper; units beep on set properties without it
  command.add({PropertyId::PROPERTY_ID_BUZZER, beeper});
  return command;
}

void MideaiVaneSelect::setup() {
  this->parent_->add_on_response_callback([this](ResponseType type) { this->on_response_(type); });
}

void MideaiVaneSelect::dump_config() {
  LOG_SELECT("", "Midea vane position", this);
  ESP_LOGCONFIG(TAG,
                "  Axis: %s\n"
                "  Beeper: %s",
                this->axis_ == VaneAxis::VANE_AXIS_VERTICAL ? "vertical" : "horizontal", YESNO(this->beeper_));
}

// Units that report the angle (in the answer to set properties, or in a properties response) move the select;
// the others keep the position last set from here.
void MideaiVaneSelect::on_response_(ResponseType type) {
  if (type != ResponseType::RESPONSE_TYPE_PROPERTIES)
    return;
  const mideai_protocol::State &state = this->parent_->link().state();
  const size_t position = vane_position(this->axis_ == VaneAxis::VANE_AXIS_VERTICAL ? state.swing_vertical_angle
                                                                                    : state.swing_horizontal_angle);
  if (position == NO_VANE_POSITION || this->active_index() == position)
    return;
  this->publish_state(position);
}

void MideaiVaneSelect::control(size_t index) {
  mideai_link::Link &link = this->parent_->link();
  if (!link.request(vane_command(this->axis_, index, this->beeper_).to_frame(link.next_message_id()))) {
    ESP_LOGW(TAG, "Request queue full, change not sent");
    return;
  }
  this->publish_state(index);
}

}  // namespace esphome::mideai
