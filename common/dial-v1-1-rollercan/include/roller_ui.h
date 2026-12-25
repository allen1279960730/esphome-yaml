#pragma once

#include "esphome.h"
#include <cmath>
#include <cstdio>
#include <string>

namespace roller_ui {

struct ModeSpec {
  float min_value;
  float max_value;
  float step;
  const char *unit;
  bool has_target;
};

inline ModeSpec mode_spec(const std::string &mode) {
  if (mode == "Position")
    return {-180.0f, 180.0f, 1.0f, "\xC2\xB0", true};
  if (mode == "Current")
    return {-1200.0f, 1200.0f, 10.0f, "mA", true};
  if (mode == "Encoder")
    return {0.0f, 0.0f, 0.0f, "", false};
  return {0.0f, 2100.0f, 10.0f, "rpm", true};
}

inline float value_or_zero(float value) { return std::isfinite(value) ? value : 0.0f; }

inline float clamp_to(const ModeSpec &spec, float value) {
  if (value < spec.min_value)
    return spec.min_value;
  if (value > spec.max_value)
    return spec.max_value;
  return value;
}

inline float step_target(const ModeSpec &spec, float current, int delta) {
  return clamp_to(spec, value_or_zero(current) + spec.step * delta);
}

inline const char *mode_name(const std::string &mode) {
  if (mode == "Position")
    return "POSITION";
  if (mode == "Current")
    return "CURRENT";
  if (mode == "Encoder")
    return "ENCODER";
  return "SPEED";
}

inline std::string upper(std::string value) {
  for (char &c : value) {
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
  }
  return value;
}

inline void set_visible(lv_obj_t *obj, bool visible) { lv_obj_set_hidden(obj, !visible); }

inline void refresh(lv_obj_t *arc, lv_obj_t *target_label, lv_obj_t *actual_label, lv_obj_t *status_label,
                    lv_obj_t *mode_label, lv_obj_t *enable_label, const std::string &mode, float speed_target,
                    float position_target, float current_target, float speed_actual, float position_actual,
                    float current_actual, const std::string &motor_status, const std::string &motor_error,
                    bool enabled) {
  if (arc == nullptr || target_label == nullptr || actual_label == nullptr || status_label == nullptr ||
      mode_label == nullptr || enable_label == nullptr)
    return;
  const ModeSpec spec = mode_spec(mode);
  const float target = mode == "Position"   ? value_or_zero(position_target)
                       : mode == "Current"  ? value_or_zero(current_target)
                                            : value_or_zero(speed_target);
  const float actual = mode == "Position"   ? value_or_zero(position_actual)
                       : mode == "Current"  ? value_or_zero(current_actual)
                                            : mode == "Encoder" ? value_or_zero(position_actual)
                                                                : value_or_zero(speed_actual);

  set_visible(arc, spec.has_target);
  set_visible(target_label, spec.has_target);
  if (spec.has_target) {
    lv_arc_set_range(arc, static_cast<int32_t>(spec.min_value), static_cast<int32_t>(spec.max_value));
    lv_arc_set_value(arc, static_cast<int32_t>(clamp_to(spec, target)));
  }

  char buffer[48];
  if (spec.has_target) {
    const char *format = mode == "Position" ? "%.1f%s" : "%.0f %s";
    snprintf(buffer, sizeof(buffer), format, clamp_to(spec, target), spec.unit);
    lv_label_set_text(target_label, buffer);
  }

  const char *actual_unit = mode == "Encoder" ? "\xC2\xB0" : spec.unit;
  snprintf(buffer, sizeof(buffer), "ACT %.1f%s", actual, actual_unit);
  lv_label_set_text(actual_label, buffer);

  lv_label_set_text(mode_label, mode_name(mode));
  lv_label_set_text(enable_label, enabled ? "DISABLE" : "ENABLE");

  std::string status;
  bool is_error = false;
  if (!motor_error.empty() && motor_error != "None") {
    status = "ERROR: " + motor_error;
    is_error = true;
  } else if (motor_status == "Error") {
    status = "ERROR";
    is_error = true;
  } else if (!motor_status.empty()) {
    status = upper(motor_status);
  } else {
    status = "STANDBY";
  }
  lv_label_set_text(status_label, status.c_str());
  lv_obj_set_style_text_color(status_label, lv_color_hex(is_error ? 0xFF6B6B : 0x9FB3C8), 0);
}

inline void update_clock(lv_obj_t *time_label, lv_obj_t *date_label, esphome::time::RealTimeClock *ha_clock,
                         esphome::time::RealTimeClock *rtc) {
  if (time_label == nullptr || date_label == nullptr || ha_clock == nullptr)
    return;
  auto now = ha_clock->now();
  if (!now.is_valid() && rtc != nullptr)
    now = rtc->now();
  if (!now.is_valid())
    return;
  char buffer[32];
  if (now.strftime(buffer, sizeof(buffer), "%H:%M") > 0)
    lv_label_set_text(time_label, buffer);
  if (now.strftime(buffer, sizeof(buffer), "%Y-%m-%d") > 0)
    lv_label_set_text(date_label, buffer);
}

}  // namespace roller_ui
