// The sensors: each is published when a response that carries a new value for it comes in, and a sensor that
// needs a group of data makes the hub ask for it. The mapping itself is tested in sensor_mapping_test.cpp.

#include "common.h"

#include <cmath>
#include <string>

#include "esphome/components/mideai_sensors/mideai_sensors.h"

namespace esphome::mideai_sensors::testing {

using ::testing::NiceMock;
using mideai::testing::captured_log;
using mideai::testing::from_hex;
using mideai::testing::MockUARTComponent;
using mideai::testing::STATE_HEAT_22;
using mideai::testing::STATE_OFF;

// authors_comfee_unit's group 4, BCD: 2587.14 kWh in total, no power (own_captures.md)
static constexpr const char *GROUP_4_COMFEE = "aa1fac00000000000303c1210144002587140000000000000000000000003117";
// The Bosch Climate 7000i's group 4, binary: 7.97 kWh, 0.01 kWh this run, 468.5 W ([#11])
static constexpr const char *GROUP_4_BOSCH = "aa20ac00000000000803c12101440000031d000000000000000100124d0050fd35";
// authors_first_dimstal_unit's group 3, the outdoor fan running at 792 RPM (own_captures.md, 2026-12-11)
static constexpr const char *GROUP_3_RUNNING = "aa20ac00000000000203c12101030000000000086300"
                                               "72b1b30041000000decf1a";

class MideaiSensorsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    this->hub_.set_uart_parent(&this->uart_);
    this->hub_.set_start_on_boot(false);
    this->sensors_.set_parent(&this->hub_);
  }

  // As the generated code: the sensors are set before any setup
  void setup_() {
    LoopBlockingGuard clock{nullptr, nullptr, this->now_};
    this->hub_.setup();
    this->sensors_.setup();
  }

  void unit_sends_(const char *hex) {
    std::vector<uint8_t> bytes = from_hex(hex);
    this->uart_.rx.insert(this->uart_.rx.end(), bytes.begin(), bytes.end());
    this->now_ += 10;
    LoopBlockingGuard clock{nullptr, nullptr, this->now_};
    this->hub_.loop();
  }

  // Starts the link and runs the loop for `ms`, with no answers from the unit.
  void run_for_(uint32_t ms) {
    {
      LoopBlockingGuard clock{nullptr, nullptr, this->now_};
      this->hub_.start();
    }
    for (uint32_t end = this->now_ + ms; this->now_ < end;) {
      this->now_ += 10;
      LoopBlockingGuard clock{nullptr, nullptr, this->now_};
      this->hub_.loop();
    }
  }

  // Whether a group query for `group` went out
  bool group_asked_for_(uint8_t group) const {
    const std::vector<uint8_t> &w = this->uart_.written;
    for (size_t i = 0; i + 13 < w.size(); i++) {
      if (w[i] == 0xAA && w[i + 9] == 0x03 && w[i + 10] == 0x41 && w[i + 11] == 0x21 && w[i + 12] == 0x01 &&
          w[i + 13] == (0x40 | group))
        return true;
    }
    return false;
  }

  uint32_t now_{5000};
  NiceMock<MockUARTComponent> uart_;
  mideai::Mideai hub_;
  MideaiSensors sensors_;
  sensor::Sensor indoor_;
  sensor::Sensor outdoor_;
  sensor::Sensor energy_;
  sensor::Sensor current_energy_;
  sensor::Sensor power_;
  sensor::Sensor outdoor_fan_;
};

// The state's sensors are published when the state brings a new value.
TEST_F(MideaiSensorsTest, StateSensors) {
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_INDOOR_TEMPERATURE, &this->indoor_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_OUTDOOR_TEMPERATURE, &this->outdoor_);
  this->setup_();
  this->unit_sends_(STATE_HEAT_22);
  ASSERT_TRUE(this->indoor_.has_state());
  EXPECT_FLOAT_EQ(this->indoor_.state, 22.0f);
  ASSERT_TRUE(this->outdoor_.has_state());
  EXPECT_FLOAT_EQ(this->outdoor_.state, this->hub_.link().state().outdoor_temperature);
  EXPECT_FALSE(std::isnan(this->outdoor_.state));
}

// A sensor is published again only when its value changed: the state comes every second.
TEST_F(MideaiSensorsTest, OnlyChangesArePublished) {
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_INDOOR_TEMPERATURE, &this->indoor_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_HUMIDITY_SETPOINT, &this->outdoor_);
  int indoor_published = 0;
  int humidity_published = 0;
  this->indoor_.add_on_state_callback([&](float) { indoor_published++; });
  this->outdoor_.add_on_state_callback([&](float) { humidity_published++; });
  this->setup_();
  this->unit_sends_(STATE_HEAT_22);
  this->unit_sends_(STATE_HEAT_22);
  EXPECT_EQ(indoor_published, 1);
  // Unknown stays unknown: NAN is not published twice either
  EXPECT_TRUE(std::isnan(this->outdoor_.state));
  EXPECT_EQ(humidity_published, 1);
  this->unit_sends_(STATE_OFF);
  EXPECT_EQ(indoor_published, 2);
  EXPECT_FLOAT_EQ(this->indoor_.state, 24.0f);
  this->unit_sends_(STATE_HEAT_22);
  EXPECT_EQ(indoor_published, 3);
}

// A value that becomes unknown, or known again, is published.
TEST_F(MideaiSensorsTest, UnknownAndBackArePublished) {
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_INDOOR_TEMPERATURE, &this->indoor_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_HUMIDITY_SETPOINT, &this->outdoor_);
  this->setup_();
  this->indoor_.publish_state(NAN);
  this->outdoor_.publish_state(40.0f);
  this->unit_sends_(STATE_HEAT_22);
  EXPECT_FLOAT_EQ(this->indoor_.state, 22.0f);
  EXPECT_TRUE(std::isnan(this->outdoor_.state));
}

// A sensor set before the hub is known asks for no group, and does not crash.
TEST_F(MideaiSensorsTest, NoParentNoGroup) {
  MideaiSensors sensors;
  sensors.set_sensor(SensorType::SENSOR_TYPE_COMPRESSOR_FREQUENCY, &this->energy_);
  this->setup_();
  EXPECT_EQ(this->hub_.link().config().poll_groups, 0u);
}

TEST_F(MideaiSensorsTest, DumpConfig) {
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_INDOOR_TEMPERATURE, &this->indoor_);
  const std::string log = captured_log([&] { this->sensors_.dump_config(); });
  EXPECT_NE(log.find("Midea sensors:"), std::string::npos) << log;
}

// A group sensor waits for its group: the state does not publish the default 0.
TEST_F(MideaiSensorsTest, GroupSensorsWaitForTheirGroup) {
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_ENERGY, &this->energy_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_OUTDOOR_FAN_ACTUAL_SPEED, &this->outdoor_fan_);
  this->setup_();
  this->unit_sends_(STATE_HEAT_22);
  EXPECT_FALSE(this->energy_.has_state());
  EXPECT_FALSE(this->outdoor_fan_.has_state());
  this->unit_sends_(GROUP_4_COMFEE);
  ASSERT_TRUE(this->energy_.has_state());
  EXPECT_NEAR(this->energy_.state, 2587.14f, 0.01f);
  EXPECT_FALSE(this->outdoor_fan_.has_state());
  this->unit_sends_(GROUP_3_RUNNING);
  ASSERT_TRUE(this->outdoor_fan_.has_state());
  EXPECT_FLOAT_EQ(this->outdoor_fan_.state, 792);
}

// Sensors not configured are left alone, and no group is asked for without a sensor that needs it.
TEST_F(MideaiSensorsTest, NothingWithoutSensors) {
  this->hub_.set_update_interval(60000);
  this->setup_();
  this->unit_sends_(STATE_HEAT_22);
  this->run_for_(20000);
  for (uint8_t group : {1, 2, 3, 4, 5, 7, 11})
    EXPECT_FALSE(this->group_asked_for_(group)) << int(group);
}

// A sensor that needs a group makes the hub ask for it; the state's sensors add nothing. Nothing answers here,
// so each state poll takes its retries; a long update_interval leaves room for the group polls.
TEST_F(MideaiSensorsTest, SensorsAskForTheirGroups) {
  this->hub_.set_update_interval(60000);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_INDOOR_TEMPERATURE, &this->indoor_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_ENERGY, &this->energy_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_OUTDOOR_FAN_ACTUAL_SPEED, &this->outdoor_fan_);
  this->setup_();
  this->unit_sends_(STATE_HEAT_22);
  this->run_for_(20000);
  EXPECT_TRUE(this->group_asked_for_(3));
  EXPECT_TRUE(this->group_asked_for_(4));
  for (uint8_t group : {1, 2, 5, 7, 11})
    EXPECT_FALSE(this->group_asked_for_(group)) << int(group);
}

// energy_meters: each field is read in its own format and scale. The Bosch Climate 7000i's group 4, binary in
// 0.01 kWh and 0.1 W (community_traces_bosch_g10_3.cpp).
TEST_F(MideaiSensorsTest, EnergyMeters) {
  this->hub_.set_total_energy_meter(mideai_protocol::PowerFormat::POWER_FORMAT_BINARY, 0.01f);
  this->hub_.set_current_energy_meter(mideai_protocol::PowerFormat::POWER_FORMAT_BINARY, 0.01f);
  this->hub_.set_power_meter(mideai_protocol::PowerFormat::POWER_FORMAT_BINARY, 0.1f);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_ENERGY, &this->energy_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_CURRENT_ENERGY, &this->current_energy_);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_POWER, &this->power_);
  this->setup_();
  this->unit_sends_(GROUP_4_BOSCH);
  ASSERT_TRUE(this->energy_.has_state());
  EXPECT_NEAR(this->energy_.state, 7.97f, 0.001f);
  ASSERT_TRUE(this->current_energy_.has_state());
  EXPECT_NEAR(this->current_energy_.state, 0.01f, 0.001f);
  ASSERT_TRUE(this->power_.has_state());
  EXPECT_NEAR(this->power_.state, 468.5f, 0.01f);
}

// Any scale: the Comfee's BCD total read in 0.1 kWh steps.
TEST_F(MideaiSensorsTest, EnergyMeterScale) {
  this->hub_.set_total_energy_meter(mideai_protocol::PowerFormat::POWER_FORMAT_BCD, 0.1f);
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_ENERGY, &this->energy_);
  this->setup_();
  this->unit_sends_(GROUP_4_COMFEE);
  ASSERT_TRUE(this->energy_.has_state());
  EXPECT_NEAR(this->energy_.state, 25871.4f, 0.1f);
}

// A sensor type out of range is ignored.
TEST_F(MideaiSensorsTest, UnknownTypeIgnored) {
  this->sensors_.set_sensor(SensorType::SENSOR_TYPE_COUNT, &this->indoor_);
  this->setup_();
  this->unit_sends_(STATE_HEAT_22);
  EXPECT_FALSE(this->indoor_.has_state());
}

}  // namespace esphome::mideai_sensors::testing
