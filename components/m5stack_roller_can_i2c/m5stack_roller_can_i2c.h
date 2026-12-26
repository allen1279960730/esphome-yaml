#pragma once

#include "esphome/components/m5stack_roller/m5stack_roller.h"

namespace esphome::m5stack_roller_can_i2c {

class RollerMotorCANI2C final : public m5stack_roller::RollerI2CBase {
 public:
  void dump_config() override;
  // V1 light-load speed gains (P x 1e5, I x 1e7, D x 1e5). Leave position PID intact.
  bool cmd_restore_default_speed_pid() override { return this->cmd_speed_pid(1500000, 100000, 40000000); }
};

}  // namespace esphome::m5stack_roller_can_i2c
