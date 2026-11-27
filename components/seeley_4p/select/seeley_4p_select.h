#pragma once

#include <string>

#include "esphome/components/select/select.h"
#include "esphome/core/component.h"

#include "../seeley_4p.h"

namespace esphome {
namespace seeley_4p {

/**
 * ESPHome Select entity for Seeley 4P operating mode (Off, Vent, Cool, Pre-Cool).
 */
class Seeley4PModeSelect : public select::Select, public Component {
 public:
  void set_parent(Seeley4PComponent *parent) { this->parent_ = parent; }

  void setup() override;
  void dump_config() override;

 protected:
  void control(const std::string &value) override;
  void sync_from_parent_(OperatingMode mode);

  Seeley4PComponent *parent_{nullptr};
};

}  // namespace seeley_4p
}  // namespace esphome
