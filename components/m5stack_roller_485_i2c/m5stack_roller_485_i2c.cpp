#include "m5stack_roller_485_i2c.h"
#include "esphome/core/log.h"

namespace esphome::m5stack_roller_485_i2c {

ESPHOME_LOG_TAG(TAG, "m5stack_roller_485_i2c");

void RollerMotor485I2C::dump_config() {
  ESP_LOGCONFIG(TAG, "Roller485 I2C:");
  LOG_I2C_DEVICE(this);
  LOG_UPDATE_INTERVAL(this);
}

}  // namespace esphome::m5stack_roller_485_i2c
