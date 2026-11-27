#pragma once

#include "esphome/components/fan/fan.h"
#include "esphome/core/component.h"

#include "../seeley_4p.h"

namespace esphome {
namespace seeley_4p {

/**
 * ESPHome Fan entity (10 speeds) backed by a Seeley4PComponent UART bus.
 */
class Seeley4PFan : public fan::Fan, public Component {
 public:
  void set_parent(Seeley4PComponent *parent) { this->parent_ = parent; }

  void setup() override;
  void dump_config() override;
  fan::FanTraits get_traits() override;

 protected:
  void control(const fan::FanCall &call) override;
  void sync_from_parent_(OperatingMode mode, uint8_t speed);

  Seeley4PComponent *parent_{nullptr};
};

}  // namespace seeley_4p
}  // namespace esphome
