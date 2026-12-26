#pragma once
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/components/number/number.h"
#include "../m5stack_roller.h"

namespace esphome {
namespace m5stack_roller {

class RollerSpeedNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    parent_->set_speed_setpoint(value);
    if (this->parent_->send_speed()) this->publish_state(value);
  }
};

class RollerSpeedMaxCurrentNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    parent_->set_speed_max_current(value);
    if (this->parent_->send_speed()) this->publish_state(value);
  }
};

class RollerPositionNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    parent_->set_position_setpoint(value);
    if (this->parent_->send_position()) this->publish_state(value);
  }
};

class RollerPositionMaxCurrentNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    parent_->set_position_max_current(value);
    if (this->parent_->send_position()) this->publish_state(value);
  }
};

class RollerCurrentNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    parent_->set_current_setpoint(value);
    if (this->parent_->send_current()) this->publish_state(value);
  }
};

class RollerPidNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  RollerPidNumber(uint8_t loop, uint8_t term) : loop_(loop), term_(term) {}
  void control(float value) override { this->parent_->set_pid_gain(this->loop_, this->term_, value); }

 protected:
  const uint8_t loop_;
  const uint8_t term_;
};

class RollerRgbBrightnessNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    parent_->set_rgb_brightness(static_cast<uint8_t>(value));
    if (this->parent_->send_rgb()) this->publish_state(value);
  }
};

class RollerEncoderNumber : public number::Number, public Component, public Parented<RollerBase> {
 public:
  void control(float value) override {
    if (this->parent_->cmd_encoder(static_cast<int32_t>(value))) this->publish_state(value);
  }
};

}  // namespace m5stack_roller
}  // namespace esphome
