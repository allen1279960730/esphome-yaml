#pragma once
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/components/select/select.h"
#include "../m5stack_roller.h"

namespace esphome {
namespace m5stack_roller {

class RollerModeSelect : public select::Select, public Component, public Parented<RollerBase> {
 public:
  void control(size_t index) override {
    if (this->parent_->cmd_set_mode(static_cast<uint8_t>(index + 1))) this->publish_state(index);
  }
};

}  // namespace m5stack_roller
}  // namespace esphome
