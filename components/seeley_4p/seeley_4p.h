#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"
#include "esphome/core/optional.h"

#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif

namespace esphome {
namespace seeley_4p {

enum class OperatingMode : uint8_t {
  OFF = 0,
  VENT = 1,
  COOL = 2,
  PRE_COOL = 3,
};

/**
 * ESPHome UART bus controller for a 3-byte Seeley 4P air conditioner protocol.
 *
 * Frame layout (300 baud, 8N1):
 *   Byte 1: 0x8F header/sync byte
 *   Byte 2: (speed_code << 2) | (cool_bit ? 0x02 : 0x00)
 *   Byte 3: 7-bit MSB-first CRC-7 (poly 0x45, init 0x00) over [Byte 1, Byte 2]
 */
class Seeley4PComponent : public Component, public uart::UARTDevice {
 public:
  static constexpr uint8_t FRAME_HEADER = 0x8F;
  static constexpr uint8_t CRC7_POLY = 0x45;
  static constexpr uint8_t MAX_SPEED = 10;

  void set_tx_interval(uint32_t interval_ms) { this->tx_interval_ms_ = interval_ms; }
  void set_rx_sync(bool rx_sync) { this->rx_sync_ = rx_sync; }
  void set_default_mode(OperatingMode mode) {
    if (mode == OperatingMode::VENT || mode == OperatingMode::COOL) {
      this->default_mode_ = mode;
      this->last_non_off_mode_ = mode;
    }
  }
  void set_default_speed(uint8_t speed) {
    if (speed >= 1 && speed <= MAX_SPEED) {
      this->speed_ = speed;
    }
  }

#ifdef USE_TEXT_SENSOR
  void set_last_frame_sensor(text_sensor::TextSensor *sensor) {
    this->last_frame_sensor_ = sensor;
  }
#endif

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void add_on_state_callback(std::function<void(OperatingMode, uint8_t)> &&cb) {
    this->state_callbacks_.add(std::move(cb));
  }

  OperatingMode get_mode() const { return this->mode_; }
  uint8_t get_speed() const { return this->speed_; }

  void apply_fan_control(optional<bool> state, optional<int> speed);
  void apply_mode_control(OperatingMode mode);
  void set_state(OperatingMode mode, uint8_t speed, bool transmit);

  /// Compute CRC-7 and transmit a 3-byte frame [b1, b2, crc7(b1, b2)].
  void send_raw_frame(uint8_t b1, uint8_t b2);

  /// Transmit an exact 3-byte frame without recalculating CRC-7.
  void send_raw_bytes(uint8_t b1, uint8_t b2, uint8_t b3);

  static uint8_t compute_crc7(uint8_t b1, uint8_t b2);
  static bool encode_frame(OperatingMode mode, uint8_t speed, uint8_t out_frame[3]);
  static bool decode_frame(const uint8_t frame[3], OperatingMode &mode, uint8_t &speed);
  static const char *mode_to_string(OperatingMode mode);
  static bool string_to_mode(const std::string &str, OperatingMode &mode);

 protected:
  void transmit_current_state_();
  void handle_rx_byte_(uint8_t byte, uint32_t now);
  void process_rx_frame_(const uint8_t frame[3]);
  void publish_frame_text_(const char *direction, const uint8_t frame[3], const char *summary);
  void notify_state_();

  uint32_t tx_interval_ms_{0};
  uint32_t last_tx_ms_{0};
  bool rx_sync_{true};

  OperatingMode mode_{OperatingMode::OFF};
  OperatingMode default_mode_{OperatingMode::COOL};
  OperatingMode last_non_off_mode_{OperatingMode::COOL};
  uint8_t speed_{5};

  uint8_t rx_buf_[3]{0, 0, 0};
  uint8_t rx_len_{0};
  uint32_t last_rx_byte_ms_{0};

  CallbackManager<void(OperatingMode, uint8_t)> state_callbacks_;

#ifdef USE_TEXT_SENSOR
  text_sensor::TextSensor *last_frame_sensor_{nullptr};
#endif
};

}  // namespace seeley_4p
}  // namespace esphome
