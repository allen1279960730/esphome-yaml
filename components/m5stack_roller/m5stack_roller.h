#pragma once

#include <cmath>
#include "esphome/core/hal.h"
#include <cstring>
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/core/component.h"

#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef USE_NUMBER
#include "esphome/components/number/number.h"
#endif
#ifdef USE_SELECT
#include "esphome/components/select/select.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif
#ifdef USE_LIGHT
#include "esphome/components/light/light_output.h"
#include "esphome/components/light/light_state.h"
#endif

namespace esphome {
namespace m5stack_roller {

// Motor error bit flags
static constexpr uint8_t ROLLER_ERROR_OVERVOLTAGE = 1;
static constexpr uint8_t ROLLER_ERROR_STALLED = 2;
static constexpr uint8_t ROLLER_ERROR_OVERRANGE = 4;

// Scaling factors
static constexpr int32_t ROLLER_SCALE_100 = 100;
static constexpr uint32_t ROLLER_SPEED_KP_SCALE = 100000;
static constexpr uint32_t ROLLER_SPEED_KI_SCALE = 10000000;
static constexpr uint32_t ROLLER_SPEED_KD_SCALE = 100000;

static inline int32_t to_int32_le(const uint8_t *b) {
  return (int32_t)(b[0] | (b[1] << 8) | (b[2] << 16) | (b[3] << 24));
}
static inline uint32_t to_uint32_le(const uint8_t *b) {
  return (uint32_t)(b[0] | (b[1] << 8) | (b[2] << 16) | (b[3] << 24));
}
static inline void from_int32_le(int32_t v, uint8_t *b) {
  b[0] = v & 0xFF; b[1] = (v >> 8) & 0xFF; b[2] = (v >> 16) & 0xFF; b[3] = (v >> 24) & 0xFF;
}
static inline void from_uint32_le(uint32_t v, uint8_t *b) {
  b[0] = v & 0xFF; b[1] = (v >> 8) & 0xFF; b[2] = (v >> 16) & 0xFF; b[3] = (v >> 24) & 0xFF;
}

class RollerBase {
 public:
  // ---- Abstract transport commands ----
  virtual bool cmd_motor_output(bool enable) = 0;
  virtual bool cmd_set_mode(uint8_t mode) = 0;
  virtual bool cmd_speed(int32_t speed_x100, int32_t max_current_x100) = 0;
  virtual bool cmd_position(int32_t pos_x100, int32_t max_current_x100) = 0;
  virtual bool cmd_current(int32_t current_x100) = 0;
  virtual bool cmd_speed_pid(uint32_t kp, uint32_t ki, uint32_t kd) = 0;
  virtual bool cmd_position_pid(uint32_t kp, uint32_t ki, uint32_t kd) = 0;
  virtual bool cmd_restore_default_speed_pid() = 0;
  virtual bool cmd_save_to_flash() = 0;
  virtual bool cmd_release_stall_protection() = 0;
  virtual bool cmd_stall_protection(bool enable) = 0;
  virtual bool cmd_over_range_protection(bool enable) = 0;
  virtual bool cmd_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t mode, uint8_t brightness) = 0;
  virtual bool cmd_encoder(int32_t value) = 0;
  virtual bool cmd_button_switching_mode(bool enable) = 0;

#ifdef USE_NUMBER
  void set_pid_number(uint8_t loop, uint8_t term, number::Number *entity) {
    this->pid_numbers_[loop][term] = entity;
  }
  virtual bool set_pid_gain(uint8_t loop, uint8_t term, float value) = 0;
#endif

  // ---- Configuration ----
#ifdef USE_SWITCH
  void set_output_switch(switch_::Switch *output) { this->output_switch_ = output; }
#endif
  void set_motor_id(uint8_t id) { motor_id_ = id; }
  uint8_t get_motor_id() const { return motor_id_; }

  // ---- Cached setpoints (updated by number/switch entities before sending) ----
  void set_speed_setpoint(float rpm) { speed_x100_ = static_cast<int32_t>(rpm * 100.0f); }
  void set_speed_max_current(float ma) { speed_max_current_x100_ = static_cast<int32_t>(ma * 100.0f); }
  void set_position_setpoint(float deg) { position_x100_ = static_cast<int32_t>(deg * 100.0f); }
  void set_position_max_current(float ma) { position_max_current_x100_ = static_cast<int32_t>(ma * 100.0f); }
  void set_current_setpoint(float ma) { current_x100_ = static_cast<int32_t>(ma * 100.0f); }

  void set_rgb_brightness(uint8_t v) { rgb_brightness_ = v; }
  void set_rgb_color(uint8_t r, uint8_t g, uint8_t b, uint8_t mode) {
    rgb_r_ = r; rgb_g_ = g; rgb_b_ = b; rgb_mode_ = mode;
  }

  // Convenience send helpers that use cached values
  bool send_speed() { return this->cmd_speed(speed_x100_, speed_max_current_x100_); }
  bool send_position() { return this->cmd_position(position_x100_, position_max_current_x100_); }
  bool send_current() { return this->cmd_current(current_x100_); }
  bool send_rgb() { return this->cmd_rgb(rgb_r_, rgb_g_, rgb_b_, rgb_mode_, rgb_brightness_); }

  // ---- Sensor entity setters ----
#ifdef USE_SENSOR
  void set_speed_sensor(sensor::Sensor *s) { speed_sensor_ = s; }
  void set_position_sensor(sensor::Sensor *s) { position_sensor_ = s; }
  void set_current_sensor(sensor::Sensor *s) { current_sensor_ = s; }
  void set_vin_sensor(sensor::Sensor *s) { vin_sensor_ = s; }
  void set_temperature_sensor(sensor::Sensor *s) { temperature_sensor_ = s; }
  void set_encoder_sensor(sensor::Sensor *s) { encoder_sensor_ = s; }
#endif

#ifdef USE_TEXT_SENSOR
  void set_pid_result_text_sensor(text_sensor::TextSensor *s) { this->pid_result_text_sensor_ = s; }
  void set_status_text_sensor(text_sensor::TextSensor *s) { status_text_sensor_ = s; }
  void set_mode_text_sensor(text_sensor::TextSensor *s) { mode_text_sensor_ = s; }
  void set_error_text_sensor(text_sensor::TextSensor *s) { error_text_sensor_ = s; }
#endif

 protected:
#ifdef USE_SWITCH
  switch_::Switch *output_switch_{nullptr};
#endif
  uint8_t motor_id_{1};

#ifdef USE_NUMBER
  // Speed/position rows with P, I, D columns. Never seed gains with assumed defaults.
  number::Number *pid_numbers_[2][3]{};
#endif

  // Cached setpoints
  int32_t speed_x100_{0};
  int32_t speed_max_current_x100_{50000};
  int32_t position_x100_{0};
  int32_t position_max_current_x100_{50000};
  int32_t current_x100_{0};
  uint8_t rgb_r_{0}, rgb_g_{0}, rgb_b_{0};
  uint8_t rgb_mode_{0};
  uint8_t rgb_brightness_{50};

#ifdef USE_SENSOR
  sensor::Sensor *speed_sensor_{nullptr};
  sensor::Sensor *position_sensor_{nullptr};
  sensor::Sensor *current_sensor_{nullptr};
  sensor::Sensor *vin_sensor_{nullptr};
  sensor::Sensor *temperature_sensor_{nullptr};
  sensor::Sensor *encoder_sensor_{nullptr};
#endif

#ifdef USE_TEXT_SENSOR
  text_sensor::TextSensor *pid_result_text_sensor_{nullptr};
  text_sensor::TextSensor *status_text_sensor_{nullptr};
  text_sensor::TextSensor *mode_text_sensor_{nullptr};
  text_sensor::TextSensor *error_text_sensor_{nullptr};
#endif

  // ---- Publish helpers (called by transport subclasses on readback) ----
  void publish_status_mode_error(uint8_t status, uint8_t mode, uint8_t error) {
#ifdef USE_TEXT_SENSOR
    if (status_text_sensor_) {
      const char *s = status == 0 ? "Standby" : status == 1 ? "Running" : "Error";
      status_text_sensor_->publish_state(s);
    }
    if (mode_text_sensor_) {
      const char *m = mode == 1 ? "Speed" : mode == 2 ? "Position" : mode == 3 ? "Current" : mode == 4 ? "Encoder" : "Unknown";
      mode_text_sensor_->publish_state(m);
    }
    if (error_text_sensor_) {
      if (error == 0) {
        error_text_sensor_->publish_state("None");
      } else {
        std::string err;
        if (error & ROLLER_ERROR_OVERVOLTAGE) err += "Overvoltage";
        if (error & ROLLER_ERROR_STALLED) { if (!err.empty()) err += ", "; err += "Stalled"; }
        if (error & ROLLER_ERROR_OVERRANGE) { if (!err.empty()) err += ", "; err += "Over Range"; }
        error_text_sensor_->publish_state(err);
      }
    }
#endif
  }
};

// Shared I2C register map base for m5stack_roller_485_i2c and m5stack_roller_can_i2c
// Included by both transport implementations to avoid code duplication
class RollerI2CBase : public RollerBase, public PollingComponent, public i2c::I2CDevice {
 public:
  // Register addresses
  static constexpr uint8_t REG_MOTOR_CONFIG = 0x00;
  static constexpr uint8_t REG_BUS_CONFIG = 0x10;  // offset 0=ID, 1=BPS, 2=brightness
  static constexpr uint8_t REG_SPEED_SETTING = 0x40;
  static constexpr uint8_t REG_SPEED_MAX_CURRENT = 0x50;
  static constexpr uint8_t REG_SPEED_READBACK = 0x60;
  static constexpr uint8_t REG_SPEED_PID = 0x70;
  static constexpr uint8_t REG_POSITION_SETTING = 0x80;
  static constexpr uint8_t REG_POSITION_MAX_CURRENT = 0x20;
  static constexpr uint8_t REG_POSITION_READBACK = 0x90;
  static constexpr uint8_t REG_POSITION_PID = 0xA0;
  static constexpr uint8_t REG_CURRENT_SETTING = 0xB0;
  static constexpr uint8_t REG_CURRENT_READBACK = 0xC0;
  static constexpr uint8_t REG_SYSTEM = 0x30;  // RGB(B,G,R,mode) | VIN(4B) | Temp(4B) | Encoder(4B)
  static constexpr uint8_t REG_FLASH_FW_ADDR = 0xF0;

  // Motor config register byte offsets
  static constexpr uint8_t CFG_OFF_OUTPUT = 0;
  static constexpr uint8_t CFG_OFF_MODE = 1;
  static constexpr uint8_t CFG_OFF_OVER_RANGE = 0x0A;
  static constexpr uint8_t CFG_OFF_BUTTON_SWITCH = 0x0E;
  static constexpr uint8_t CFG_OFF_STALL_PROTECT = 0x0F;
  static constexpr uint8_t CFG_OFF_REMOVE_PROTECT = 0x0B;
  static constexpr uint8_t CFG_OFF_MOTOR_STATUS = 0x0C;
  static constexpr uint8_t CFG_OFF_MOTOR_ERROR = 0x0D;

  void setup() override {
    // Never set gains or save settings at boot.
    this->pid_result_(true, "No write since boot");
  }

  void update() override {
    bool ok = true;
    bool attempted = false;
#ifdef USE_SENSOR
    auto sample = [this, &ok, &attempted](sensor::Sensor *entity, uint8_t reg, float scale) {
      if (entity == nullptr) return;
      attempted = true;
      uint8_t data[4];
      if (!this->read_bytes(reg, data, sizeof(data))) {
        ok = false;
        entity->publish_state(NAN);
        return;
      }
      entity->publish_state(to_int32_le(data) / scale);
    };
    sample(this->speed_sensor_, REG_SPEED_READBACK, 100.0f);
    sample(this->position_sensor_, REG_POSITION_READBACK, 100.0f);
    sample(this->current_sensor_, REG_CURRENT_READBACK, 100.0f);
    sample(this->vin_sensor_, 0x34, 100.0f);
    sample(this->temperature_sensor_, 0x38, 1.0f);
    sample(this->encoder_sensor_, 0x3C, 1.0f);
#endif
#ifdef USE_TEXT_SENSOR
    if (this->status_text_sensor_ || this->mode_text_sensor_ || this->error_text_sensor_) {
      attempted = true;
      uint8_t status, mode, error;
      if (this->read_byte(CFG_OFF_MOTOR_STATUS, &status) && this->read_byte(CFG_OFF_MODE, &mode) &&
          this->read_byte(CFG_OFF_MOTOR_ERROR, &error)) {
        this->publish_status_mode_error(status, mode, error);
      } else {
        ok = false;
        if (this->status_text_sensor_) this->status_text_sensor_->publish_state("Offline");
        if (this->mode_text_sensor_) this->mode_text_sensor_->publish_state("Unknown");
        if (this->error_text_sensor_) this->error_text_sensor_->publish_state("Communication failed");
      }
    }
#endif
#ifdef USE_SWITCH
    if (this->output_switch_) {
      attempted = true;
      uint8_t enabled;
      if (this->read_byte(CFG_OFF_OUTPUT, &enabled) && enabled < 2) {
        this->output_switch_->publish_state(enabled != 0);
      } else {
        ok = false;
      }
    }
#endif
#ifdef USE_NUMBER
    for (uint8_t loop = 0; loop < 2; ++loop) {
      auto &row = this->pid_numbers_[loop];
      if (row[0] || row[1] || row[2]) {
        attempted = true;
        uint8_t data[12];
        if (!this->read_pid_(loop, data)) ok = false;
      }
    }
#endif
    if (attempted) this->status_comm_result(ok);
  }

  bool cmd_motor_output(bool enable) override { return this->write_flag_(CFG_OFF_OUTPUT, enable); }
  bool cmd_set_mode(uint8_t mode) override {
    return mode >= 1 && mode <= 4 && this->write_flag_(CFG_OFF_MODE, mode);
  }
  bool cmd_speed(int32_t rpm, int32_t limit) override {
    return this->write_value_(REG_SPEED_MAX_CURRENT, limit) && this->write_value_(REG_SPEED_SETTING, rpm);
  }
  bool cmd_position(int32_t pos, int32_t limit) override {
    return this->write_value_(REG_POSITION_MAX_CURRENT, limit) && this->write_value_(REG_POSITION_SETTING, pos);
  }
  bool cmd_current(int32_t current) override { return this->write_value_(REG_CURRENT_SETTING, current); }
#ifdef USE_NUMBER
  bool set_pid_gain(uint8_t loop, uint8_t term, float value) override {
    if (loop > 1 || term > 2 || !std::isfinite(value) || value < 0)
      return this->pid_result_(false, "Blocked: invalid PID gain");
    const double raw = std::round(static_cast<double>(value) * pid_scale_(term));
    if (raw > UINT32_MAX) return this->pid_result_(false, "Blocked: PID gain overflow");
    uint8_t data[4];
    from_uint32_le(static_cast<uint32_t>(raw), data);
    return this->write_pid_(loop, term * 4, data, sizeof(data));
  }
#endif
  bool cmd_speed_pid(uint32_t kp, uint32_t ki, uint32_t kd) override {
    return this->write_pid_group_(0, kp, ki, kd);
  }
  bool cmd_position_pid(uint32_t kp, uint32_t ki, uint32_t kd) override {
    return this->write_pid_group_(1, kp, ki, kd);
  }
  bool cmd_save_to_flash() override {
    if (this->unverified_pid_ != 0)
      return this->pid_result_(false, "Blocked: verify failed PID change first");
    if (this->save_attempted_ && millis() - this->last_save_ms_ < 10000U)
      return this->pid_result_(false, "Blocked: wait 10 s between saves");
    if (!this->can_configure_()) return false;
    uint8_t speed[12], position[12];
    if (!this->status_comm_result(this->read_pid_(0, speed) && this->read_pid_(1, position)))
      return this->pid_result_(false, "Blocked: PID read failed");
    constexpr uint8_t zero[12]{};
    if (std::memcmp(speed, zero, sizeof(speed)) == 0)
      return this->pid_result_(false, "Blocked: restore speed PID first");
    // V1 commits all settings, not just PID. I2C ACK is not proof of persistence.
    this->last_save_ms_ = millis();
    this->save_attempted_ = true;
    if (!this->write_flag_(REG_FLASH_FW_ADDR, 1))
      return this->pid_result_(false, "Flash request failed: I2C error");
    return this->pid_result_(true, "Flash request sent; verify after power cycle");
  }
  bool cmd_release_stall_protection() override { return this->write_flag_(CFG_OFF_REMOVE_PROTECT, 1); }
  bool cmd_stall_protection(bool enable) override { return this->write_flag_(CFG_OFF_STALL_PROTECT, enable); }
  bool cmd_over_range_protection(bool enable) override { return this->write_flag_(CFG_OFF_OVER_RANGE, enable); }
  bool cmd_button_switching_mode(bool enable) override { return this->write_flag_(CFG_OFF_BUTTON_SWITCH, enable); }
  bool cmd_encoder(int32_t value) override { return this->write_value_(0x3C, value); }
  bool cmd_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t mode, uint8_t brightness) override {
    const uint8_t data[] = {b, g, r, mode};
    return this->status_comm_result(this->write_bytes(REG_SYSTEM, data, sizeof(data)) &&
                                    this->write_byte(REG_BUS_CONFIG + 2, brightness));
  }

 protected:
  bool write_flag_(uint8_t reg, uint8_t value) {
    uint8_t actual;
    const bool ok = this->write_byte(reg, value) &&
                    (reg > 1 || (this->read_byte(reg, &actual) && actual == value));
    if (!ok && reg == CFG_OFF_OUTPUT && value) this->write_byte(CFG_OFF_OUTPUT, 0);
    return this->status_comm_result(ok);
  }
  bool write_value_(uint8_t reg, int32_t value) {
    uint8_t data[4];
    from_int32_le(value, data);
    return this->status_comm_result(this->write_bytes(reg, data, sizeof(data)));
  }
  static uint32_t pid_scale_(uint8_t term) {
    return term == 1 ? ROLLER_SPEED_KI_SCALE : (term == 0 ? ROLLER_SPEED_KP_SCALE : ROLLER_SPEED_KD_SCALE);
  }
  static uint8_t pid_register_(uint8_t loop) { return loop == 0 ? REG_SPEED_PID : REG_POSITION_PID; }

  bool read_pid_(uint8_t loop, uint8_t (&data)[12]) {
    const bool ok = this->read_bytes(pid_register_(loop), data, sizeof(data));
#ifdef USE_NUMBER
    for (uint8_t term = 0; term < 3; ++term) {
      auto *entity = this->pid_numbers_[loop][term];
      if (!entity) continue;
      const float actual = ok ? static_cast<float>(to_uint32_le(data + term * 4)) / pid_scale_(term) : NAN;
      if (!entity->has_state() || (ok ? actual != entity->state : !std::isnan(entity->state)))
        entity->publish_state(actual);
    }
#endif
    return ok;
  }

  uint32_t last_save_ms_{0};
  bool save_attempted_{false};
  uint8_t unverified_pid_{0};  // One bit per loop, scoped to this motor.

  bool pid_result_(bool success, const char *message) {
    if (!success) ESP_LOGW("m5stack_roller", "%s", message);
#ifdef USE_TEXT_SENSOR
    if (this->pid_result_text_sensor_) this->pid_result_text_sensor_->publish_state(message);
#endif
    return success;
  }

  bool can_configure_() {
    uint8_t enabled, status, error;
    if (!this->status_comm_result(this->read_byte(CFG_OFF_OUTPUT, &enabled) &&
                                  this->read_byte(CFG_OFF_MOTOR_STATUS, &status) &&
                                  this->read_byte(CFG_OFF_MOTOR_ERROR, &error)))
      return this->pid_result_(false, "Blocked: motor state read failed");
    if (enabled || status || error)
      return this->pid_result_(false, "Blocked: stop motor and check faults");
    return true;
  }

  bool write_pid_(uint8_t loop, uint8_t offset, const uint8_t *data, uint8_t size) {
    if (!this->can_configure_()) return false;
    uint8_t expected[12], actual[12];
    if (!this->status_comm_result(this->read_pid_(loop, expected)))
      return this->pid_result_(false, "Blocked: PID read failed");
    if (std::memcmp(expected + offset, data, size) == 0 && !(this->unverified_pid_ & (1U << loop)))
      return this->pid_result_(true, "PID already active; no write");
    // A single gain uses a four-byte write, but always verify all three active gains.
    std::memcpy(expected + offset, data, size);
    this->unverified_pid_ |= 1U << loop;
    const bool sent = this->write_bytes(pid_register_(loop) + offset, data, size);
    const bool received = this->read_pid_(loop, actual);
    if (!this->status_comm_result(sent && received))
      return this->pid_result_(false, "I2C failure; verify PID before running");
    if (std::memcmp(expected, actual, sizeof(actual)) != 0)
      return this->pid_result_(false, loop == 0 ? "Mismatch: check SPEED PID / User-Def"
                                               : "Mismatch: check POS PID / User-Def");
    this->unverified_pid_ &= ~(1U << loop);
    return this->pid_result_(true, "Verified in RAM; not saved to flash");
  }

  bool write_pid_group_(uint8_t loop, uint32_t kp, uint32_t ki, uint32_t kd) {
    uint8_t data[12];
    from_uint32_le(kp, data);
    from_uint32_le(ki, data + 4);
    from_uint32_le(kd, data + 8);
    return this->write_pid_(loop, 0, data, sizeof(data));
  }
};

}  // namespace m5stack_roller
}  // namespace esphome
