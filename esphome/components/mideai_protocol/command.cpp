#include "command.h"

namespace esphome::mideai_protocol {

// Not implemented yet: written test first (see docs/DECISIONS.md, D-004).

size_t encode_property(const PropertySetting & /*setting*/, uint8_t * /*out*/, size_t /*capacity*/) { return 0; }

std::optional<uint8_t> decode_property(PropertyId /*id*/, const uint8_t * /*data*/, size_t /*length*/) { return {}; }

PropertyReader::PropertyReader(const uint8_t *payload, size_t length) : payload_(payload), length_(length) {}

bool PropertyReader::next(PropertyEntry & /*entry*/) { return false; }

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
