#include "command.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

size_t encode_property(const PropertySetting & /*setting*/, uint8_t * /*out*/, size_t /*capacity*/) { return 0; }

std::optional<uint8_t> decode_property(PropertyId id, const uint8_t *data, size_t length) {
  // How many bytes each property needs
  size_t needed = 1;
  switch (id) {
    case PropertyId::PROPERTY_ID_IECO:
    case PropertyId::PROPERTY_ID_CASCADE:
      needed = 2;
      break;
    case PropertyId::PROPERTY_ID_FRESH_AIR:
      needed = 3;
      break;
    default:
      break;
  }
  if (length < needed)
    return {};

  switch (id) {
    case PropertyId::PROPERTY_ID_BREEZELESS:
    case PropertyId::PROPERTY_ID_FLASH:
    case PropertyId::PROPERTY_ID_SELF_CLEAN:
    case PropertyId::PROPERTY_ID_SOUND:
      return data[0] != 0;
    case PropertyId::PROPERTY_ID_BREEZE_AWAY:
      return data[0] == 2;
    case PropertyId::PROPERTY_ID_CASCADE:
      // wind around, wind around up and down
      return data[0] ? data[1] : 0;
    case PropertyId::PROPERTY_ID_FRESH_AIR:
      // power, fan speed, fixed 0xFF
      return data[0] ? data[1] : 0;
    case PropertyId::PROPERTY_ID_IECO:
      // number, switch
      return data[1] != 0;
    case PropertyId::PROPERTY_ID_OUT_SILENT:
      return data[0] == 3;
    case PropertyId::PROPERTY_ID_BREEZE_CONTROL:
    case PropertyId::PROPERTY_ID_BREEZE_AWAY_DIRECTION:
    case PropertyId::PROPERTY_ID_RATE_SELECT:
    case PropertyId::PROPERTY_ID_SWING_UD_ANGLE:
    case PropertyId::PROPERTY_ID_SWING_LR_ANGLE:
      return data[0];
    default:
      // Includes the indoor humidity and the buzzer, which are not decoded here
      return {};
  }
}

PropertyReader::PropertyReader(const uint8_t *payload, size_t length) : payload_(payload), length_(length) {
  if (length_ >= 2)
    remaining_ = payload_[1];
}

bool PropertyReader::next(PropertyEntry &entry) {
  // Capabilities and their notifications (0xB5) have no result byte, everything else has one
  const size_t header = payload_[0] == static_cast<uint8_t>(ResponseId::RESPONSE_ID_CAPABILITIES) ? 3 : 4;
  if (length_ < 2)
    return false;
  while (remaining_ > 0) {
    if (length_ - offset_ < header)
      return false;
    const uint8_t size = payload_[offset_ + header - 1];
    if (size > length_ - offset_ - header)
      return false;
    const uint8_t *entry_start = payload_ + offset_;
    offset_ += header + size;
    remaining_--;
    if (size == 0)
      continue;
    entry.id = entry_start[0] | (entry_start[1] << 8);
    entry.result = header == 4 ? entry_start[2] : 0;
    entry.data = entry_start + header;
    entry.length = size;
    return true;
  }
  return false;
}

size_t write_property_entry(uint16_t /*id*/, const uint8_t * /*value*/, size_t /*length*/, bool /*with_result*/,
                            uint8_t * /*out*/, size_t /*capacity*/) {
  return 0;
}

Frame build_command_frame(FrameType /*frame_type*/, const uint8_t * /*body*/, size_t /*length*/,
                          uint8_t /*message_id*/) {
  return {};
}

Frame GetCapabilitiesCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

Frame GetStateCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

Frame SetFollowMeTemperatureCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

uint8_t SetFollowMeTemperatureCommand::encode_temperature(float /*temperature*/) { return 0; }

Frame GetGroupDataCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

Frame SetStateCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

Frame GetStateReportCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

Frame GetElectronicIdCommand::to_frame() const { return {}; }

Frame NetworkStatusCommand::to_frame() const { return {}; }

Frame GetApplianceInfoCommand::to_frame() const { return {}; }

Frame SubProtocolQueryCommand::to_frame() const { return {}; }

Frame SubProtocolSetCommand::to_frame() const { return {}; }

Frame SubProtocolFreshAirSetCommand::to_frame() const { return {}; }

Frame ToggleDisplayCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

bool GetPropertiesCommand::add(PropertyId /*id*/) { return false; }

Frame GetPropertiesCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

bool SetPropertiesCommand::add(const PropertySetting & /*setting*/) { return false; }

Frame SetPropertiesCommand::to_frame(uint8_t /*message_id*/) const { return {}; }

}  // namespace esphome::mideai_protocol
