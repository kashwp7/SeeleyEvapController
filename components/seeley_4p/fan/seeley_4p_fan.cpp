#include "seeley_4p_fan.h"

#include "esphome/core/log.h"

namespace esphome {
namespace seeley_4p {

static const char *const TAG = "seeley_4p.fan";

void Seeley4PFan::setup() {
  if (this->parent_ == nullptr) {
    return;
  }
  this->parent_->add_on_state_callback(
      [this](OperatingMode mode, uint8_t speed) { this->sync_from_parent_(mode, speed); });
  this->sync_from_parent_(this->parent_->get_mode(), this->parent_->get_speed());
}

void Seeley4PFan::dump_config() {
  LOG_FAN("", "Seeley 4P Fan", this);
}

fan::FanTraits Seeley4PFan::get_traits() {
  auto traits = fan::FanTraits();
  traits.set_speed(true);
  traits.set_supported_speed_count(Seeley4PComponent::MAX_SPEED);
  traits.set_oscillation(false);
  traits.set_direction(false);
  return traits;
}

void Seeley4PFan::control(const fan::FanCall &call) {
  if (this->parent_ == nullptr) {
    return;
  }
  this->parent_->apply_fan_control(call.get_state(), call.get_speed());
}

void Seeley4PFan::sync_from_parent_(OperatingMode mode, uint8_t speed) {
  const bool target_state = (mode != OperatingMode::OFF);
  const int target_speed =
      (mode == OperatingMode::PRE_COOL) ? 1 : static_cast<int>(speed);

  if (this->state == target_state && this->speed == target_speed) {
    return;
  }

  this->state = target_state;
  this->speed = target_speed;
  this->publish_state();
}

}  // namespace seeley_4p
}  // namespace esphome
