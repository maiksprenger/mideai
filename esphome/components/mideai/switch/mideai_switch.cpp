#include "mideai_switch.h"

#include "esphome/components/mideai_protocol/command.h"
#include "esphome/core/log.h"

namespace esphome::mideai {

static const char *const TAG = "mideai.switch";

using mideai_protocol::ResponseType;
using mideai_protocol::SetStateCommand;
using mideai_protocol::State;

bool switch_value(SwitchKind kind, const State &state) {
  return kind == SwitchKind::SWITCH_KIND_DISPLAY ? state.display_on : state.purifier;
}

void MideaiSwitch::setup() {
  this->parent_->add_on_response_callback([this](ResponseType type) { this->on_response_(type); });
}

void MideaiSwitch::dump_config() {
  LOG_SWITCH("", "Midea switch", this);
  ESP_LOGCONFIG(TAG, "  Kind: %s", this->kind_ == SwitchKind::SWITCH_KIND_DISPLAY ? "display" : "purifier");
}

void MideaiSwitch::on_response_(ResponseType type) {
  if (type != ResponseType::RESPONSE_TYPE_STATE)
    return;
  const bool value = switch_value(this->kind_, this->parent_->link().state());
  if (this->published_ && value == this->state)
    return;
  this->published_ = true;
  this->publish_state(value);
}

void MideaiSwitch::write_state(bool state) {
  mideai_link::Link &link = this->parent_->link();
  // Both are built from the unit's state: one it has not reported yet would switch it off, or toggle blindly
  if (!link.state_known()) {
    ESP_LOGW(TAG, "The unit has not reported its state yet, change not sent");
    return;
  }
  // From the state the unit will have once a change on its way has landed (set state carries the purifier, not
  // the display)
  const State expected = link.expected_state();
  if (switch_value(this->kind_, expected) == state)
    return;
  bool queued;
  if (this->kind_ == SwitchKind::SWITCH_KIND_DISPLAY) {
    queued = link.request(mideai_protocol::ToggleDisplayCommand{}.to_frame(link.next_message_id()));
  } else {
    SetStateCommand command = SetStateCommand::from_state(expected);
    command.purifier = state;
    queued = this->parent_->set_state(command);
  }
  if (!queued)
    ESP_LOGW(TAG, "Request queue full, change not sent");
}

}  // namespace esphome::mideai
