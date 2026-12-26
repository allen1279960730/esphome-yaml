#include "m5stack_roller_can_i2c.h"
#include "esphome/core/log.h"

namespace esphome::m5stack_roller_can_i2c {

ESPHOME_LOG_TAG(TAG, "m5stack_roller_can_i2c");

void RollerMotorCANI2C::dump_config() {
  ESP_LOGCONFIG(TAG, "RollerCAN I2C:");
  LOG_I2C_DEVICE(this);
  LOG_UPDATE_INTERVAL(this);
}

}  // namespace esphome::m5stack_roller_can_i2c
