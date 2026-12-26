#pragma once
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/components/switch/switch.h"
#include "../m5stack_roller.h"

namespace esphome {
namespace m5stack_roller {

class RollerMotorOutputSwitch : public switch_::Switch, public Component, public Parented<RollerBase> {
 public:
  void setup() override { this->write_state(false); }
  void write_state(bool state) override {
    if (this->parent_->cmd_motor_output(state)) this->publish_state(state);
  }
};

class RollerStallProtectionSwitch : public switch_::Switch, public Component, public Parented<RollerBase> {
 public:
  void write_state(bool state) override {
    if (this->parent_->cmd_stall_protection(state)) this->publish_state(state);
  }
};

class RollerOverRangeProtectionSwitch : public switch_::Switch, public Component, public Parented<RollerBase> {
 public:
  void write_state(bool state) override {
    if (this->parent_->cmd_over_range_protection(state)) this->publish_state(state);
  }
};

class RollerButtonSwitchingModeSwitch : public switch_::Switch, public Component, public Parented<RollerBase> {
 public:
  void write_state(bool state) override {
    if (this->parent_->cmd_button_switching_mode(state)) this->publish_state(state);
  }
};

}  // namespace m5stack_roller
}  // namespace esphome
