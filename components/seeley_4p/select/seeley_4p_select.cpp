#include "seeley_4p_select.h"

#include "esphome/core/log.h"

namespace esphome {
namespace seeley_4p {

static const char *const TAG = "seeley_4p.select";

void Seeley4PModeSelect::setup() {
  if (this->parent_ == nullptr) {
    return;
  }
  this->parent_->add_on_state_callback(
      [this](OperatingMode mode, uint8_t /*speed*/) { this->sync_from_parent_(mode); });
  this->sync_from_parent_(this->parent_->get_mode());
}

void Seeley4PModeSelect::dump_config() {
  LOG_SELECT("", "Seeley 4P Mode", this);
}

void Seeley4PModeSelect::control(const std::string &value) {
  if (this->parent_ == nullptr) {
    return;
  }

  OperatingMode mode = OperatingMode::OFF;
  if (!Seeley4PComponent::string_to_mode(value, mode)) {
    ESP_LOGW(TAG, "Unknown mode option requested: %s", value.c_str());
    return;
  }

  this->parent_->apply_mode_control(mode);
}

void Seeley4PModeSelect::sync_from_parent_(OperatingMode mode) {
  const char *option = Seeley4PComponent::mode_to_string(mode);
  if (!this->has_state() || this->current_option() != option) {
    this->publish_state(option);
  }
}

}  // namespace seeley_4p
}  // namespace esphome
