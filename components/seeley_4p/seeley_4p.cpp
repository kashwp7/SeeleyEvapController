#include "seeley_4p.h"

#include <cstdio>
#include <cstdlib>

#include "esphome/core/log.h"

namespace esphome {
namespace seeley_4p {

static const char *const TAG = "seeley_4p";

// 6-bit fan speed codes (Byte 2 >> 2) captured from Manual Vent / Manual Cool modes (speeds 1..10).
static constexpr uint8_t kSpeedCodes[Seeley4PComponent::MAX_SPEED + 1] = {
    0, 1, 7, 12, 19, 26, 31, 36, 42, 51, 63,
};

// Inter-byte timeout at 300 baud (~33.3 ms/byte; 350 ms resets partial frames safely).
static constexpr uint32_t RX_INTERBYTE_TIMEOUT_MS = 350;

uint8_t Seeley4PComponent::compute_crc7(uint8_t b1, uint8_t b2) {
  uint8_t crc = 0x00;
  const uint8_t data[2] = {b1, b2};
  for (uint8_t byte : data) {
    for (int bit = 7; bit >= 0; bit--) {
      uint8_t in_bit = (byte >> bit) & 0x01;
      uint8_t top = (crc >> 6) & 0x01;
      crc = static_cast<uint8_t>((crc << 1) & 0x7F);
      if ((in_bit ^ top) != 0) {
        crc ^= CRC7_POLY;
      }
    }
  }
  return crc;
}

bool Seeley4PComponent::encode_frame(OperatingMode mode, uint8_t speed, uint8_t out_frame[3]) {
  uint8_t byte2 = 0x00;
  switch (mode) {
    case OperatingMode::OFF:
      byte2 = 0x00;
      break;
    case OperatingMode::PRE_COOL:
      byte2 = 0x02;
      break;
    case OperatingMode::VENT:
    case OperatingMode::COOL: {
      if (speed < 1) {
        speed = 1;
      } else if (speed > MAX_SPEED) {
        speed = MAX_SPEED;
      }
      byte2 = static_cast<uint8_t>(kSpeedCodes[speed] << 2);
      if (mode == OperatingMode::COOL) {
        byte2 |= 0x02;
      }
      break;
    }
    default:
      return false;
  }

  out_frame[0] = FRAME_HEADER;
  out_frame[1] = byte2;
  out_frame[2] = compute_crc7(out_frame[0], out_frame[1]);
  return true;
}

bool Seeley4PComponent::decode_frame(const uint8_t frame[3], OperatingMode &mode, uint8_t &speed) {
  if (frame[0] != FRAME_HEADER) {
    return false;
  }
  if (frame[2] != compute_crc7(frame[0], frame[1])) {
    return false;
  }

  const uint8_t byte2 = frame[1];
  const bool cool_on = (byte2 & 0x02) != 0;
  const uint8_t speed_code = static_cast<uint8_t>((byte2 >> 2) & 0x3F);

  if (speed_code == 0) {
    if (cool_on) {
      mode = OperatingMode::PRE_COOL;
      speed = 1;
    } else {
      mode = OperatingMode::OFF;
      speed = 0;
    }
    return true;
  }

  mode = cool_on ? OperatingMode::COOL : OperatingMode::VENT;

  for (uint8_t i = 1; i <= MAX_SPEED; i++) {
    if (kSpeedCodes[i] == speed_code) {
      speed = i;
      return true;
    }
  }

  // Fallback for intermediate 6-bit speed codes not in the 1..10 manual table.
  int best_speed = 1;
  int best_diff = 255;
  for (uint8_t i = 1; i <= MAX_SPEED; i++) {
    int diff = std::abs(static_cast<int>(kSpeedCodes[i]) - static_cast<int>(speed_code));
    if (diff < best_diff) {
      best_diff = diff;
      best_speed = i;
    }
  }
  speed = static_cast<uint8_t>(best_speed);
  return true;
}

const char *Seeley4PComponent::mode_to_string(OperatingMode mode) {
  switch (mode) {
    case OperatingMode::OFF:
      return "Off";
    case OperatingMode::VENT:
      return "Vent";
    case OperatingMode::COOL:
      return "Cool";
    case OperatingMode::PRE_COOL:
      return "Pre-Cool";
    default:
      return "Unknown";
  }
}

bool Seeley4PComponent::string_to_mode(const std::string &str, OperatingMode &mode) {
  if (str == "Off") {
    mode = OperatingMode::OFF;
    return true;
  }
  if (str == "Vent") {
    mode = OperatingMode::VENT;
    return true;
  }
  if (str == "Cool") {
    mode = OperatingMode::COOL;
    return true;
  }
  if (str == "Pre-Cool") {
    mode = OperatingMode::PRE_COOL;
    return true;
  }
  return false;
}

void Seeley4PComponent::setup() {
  this->notify_state_();
}

void Seeley4PComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Seeley 4P Controller:");
  ESP_LOGCONFIG(TAG, "  TX Interval: %u ms", this->tx_interval_ms_);
  ESP_LOGCONFIG(TAG, "  RX Sync: %s", YESNO(this->rx_sync_));
  ESP_LOGCONFIG(TAG, "  Default Mode: %s", mode_to_string(this->default_mode_));
  ESP_LOGCONFIG(TAG, "  Default Speed: %u", this->speed_);
}

void Seeley4PComponent::loop() {
  const uint32_t now = millis();

  if (this->rx_len_ > 0 && (now - this->last_rx_byte_ms_) > RX_INTERBYTE_TIMEOUT_MS) {
    ESP_LOGV(TAG, "RX partial frame timeout, resetting %u buffered byte(s)", this->rx_len_);
    this->rx_len_ = 0;
  }

  while (this->available() > 0) {
    uint8_t byte = 0;
    if (!this->read_byte(&byte)) {
      break;
    }
    this->handle_rx_byte_(byte, now);
  }

  if (this->tx_interval_ms_ > 0 && (now - this->last_tx_ms_) >= this->tx_interval_ms_) {
    this->transmit_current_state_();
  }
}

void Seeley4PComponent::handle_rx_byte_(uint8_t byte, uint32_t now) {
  this->last_rx_byte_ms_ = now;

  if (this->rx_len_ == 0) {
    if (byte != FRAME_HEADER) {
      return;
    }
    this->rx_buf_[0] = byte;
    this->rx_len_ = 1;
    return;
  }

  this->rx_buf_[this->rx_len_++] = byte;
  if (this->rx_len_ < 3) {
    return;
  }

  if (this->rx_buf_[2] == compute_crc7(this->rx_buf_[0], this->rx_buf_[1])) {
    this->process_rx_frame_(this->rx_buf_);
    this->rx_len_ = 0;
    return;
  }

  ESP_LOGW(TAG, "RX CRC mismatch: %02X %02X %02X (expected CRC %02X)", this->rx_buf_[0],
           this->rx_buf_[1], this->rx_buf_[2], compute_crc7(this->rx_buf_[0], this->rx_buf_[1]));

  // Re-align on the next 0x8F byte within the buffered window if present.
  if (this->rx_buf_[1] == FRAME_HEADER) {
    this->rx_buf_[0] = this->rx_buf_[1];
    this->rx_buf_[1] = this->rx_buf_[2];
    this->rx_len_ = 2;
  } else if (this->rx_buf_[2] == FRAME_HEADER) {
    this->rx_buf_[0] = this->rx_buf_[2];
    this->rx_len_ = 1;
  } else {
    this->rx_len_ = 0;
  }
}

void Seeley4PComponent::process_rx_frame_(const uint8_t frame[3]) {
  OperatingMode decoded_mode = OperatingMode::OFF;
  uint8_t decoded_speed = 0;
  if (!decode_frame(frame, decoded_mode, decoded_speed)) {
    return;
  }

  char summary[32];
  if (decoded_mode == OperatingMode::VENT || decoded_mode == OperatingMode::COOL) {
    std::snprintf(summary, sizeof(summary), "%s S%u", mode_to_string(decoded_mode), decoded_speed);
  } else {
    std::snprintf(summary, sizeof(summary), "%s", mode_to_string(decoded_mode));
  }
  ESP_LOGD(TAG, "RX: %02X %02X %02X (%s)", frame[0], frame[1], frame[2], summary);
  this->publish_frame_text_("RX", frame, summary);

  if (!this->rx_sync_) {
    return;
  }

  uint8_t target_speed = this->speed_;
  if (decoded_mode == OperatingMode::VENT || decoded_mode == OperatingMode::COOL) {
    target_speed = decoded_speed;
  }

  if (decoded_mode != this->mode_ || target_speed != this->speed_) {
    this->set_state(decoded_mode, target_speed, false);
  }
}

void Seeley4PComponent::apply_fan_control(optional<bool> state, optional<int> speed) {
  OperatingMode next_mode = this->mode_;
  uint8_t next_speed = this->speed_;

  if (speed.has_value()) {
    int requested = *speed;
    if (requested < 1) {
      requested = 1;
    } else if (requested > MAX_SPEED) {
      requested = MAX_SPEED;
    }
    next_speed = static_cast<uint8_t>(requested);
  }

  if (state.has_value()) {
    if (*state) {
      if (next_mode == OperatingMode::OFF || next_mode == OperatingMode::PRE_COOL) {
        next_mode = this->last_non_off_mode_;
      }
    } else {
      next_mode = OperatingMode::OFF;
    }
  } else if (speed.has_value()) {
    if (next_mode == OperatingMode::OFF || next_mode == OperatingMode::PRE_COOL) {
      next_mode = this->last_non_off_mode_;
    }
  }

  this->set_state(next_mode, next_speed, true);
}

void Seeley4PComponent::apply_mode_control(OperatingMode mode) {
  this->set_state(mode, this->speed_, true);
}

void Seeley4PComponent::set_state(OperatingMode mode, uint8_t speed, bool transmit) {
  if (speed < 1) {
    speed = 1;
  } else if (speed > MAX_SPEED) {
    speed = MAX_SPEED;
  }

  this->mode_ = mode;
  this->speed_ = speed;
  if (mode == OperatingMode::VENT || mode == OperatingMode::COOL) {
    this->last_non_off_mode_ = mode;
  }

  this->notify_state_();

  if (transmit) {
    this->transmit_current_state_();
  }
}

void Seeley4PComponent::transmit_current_state_() {
  uint8_t frame[3]{0, 0, 0};
  if (!encode_frame(this->mode_, this->speed_, frame)) {
    return;
  }

  this->write_array(frame, sizeof(frame));
  this->last_tx_ms_ = millis();

  char summary[32];
  if (this->mode_ == OperatingMode::VENT || this->mode_ == OperatingMode::COOL) {
    std::snprintf(summary, sizeof(summary), "%s S%u", mode_to_string(this->mode_), this->speed_);
  } else {
    std::snprintf(summary, sizeof(summary), "%s", mode_to_string(this->mode_));
  }
  ESP_LOGD(TAG, "TX: %02X %02X %02X (%s)", frame[0], frame[1], frame[2], summary);
  this->publish_frame_text_("TX", frame, summary);
}

void Seeley4PComponent::send_raw_frame(uint8_t b1, uint8_t b2) {
  this->send_raw_bytes(b1, b2, compute_crc7(b1, b2));
}

void Seeley4PComponent::send_raw_bytes(uint8_t b1, uint8_t b2, uint8_t b3) {
  const uint8_t frame[3] = {b1, b2, b3};
  this->write_array(frame, sizeof(frame));
  this->last_tx_ms_ = millis();

  ESP_LOGD(TAG, "TX RAW: %02X %02X %02X", frame[0], frame[1], frame[2]);
  this->publish_frame_text_("TX", frame, "Raw");
}

void Seeley4PComponent::publish_frame_text_(const char *direction, const uint8_t frame[3],
                                            const char *summary) {
#ifdef USE_TEXT_SENSOR
  if (this->last_frame_sensor_ != nullptr) {
    char text[48];
    std::snprintf(text, sizeof(text), "%s %02X %02X %02X (%s)", direction, frame[0], frame[1],
                  frame[2], summary);
    this->last_frame_sensor_->publish_state(text);
  }
#else
  (void) direction;
  (void) frame;
  (void) summary;
#endif
}

void Seeley4PComponent::notify_state_() {
  this->state_callbacks_.call(this->mode_, this->speed_);
}

}  // namespace seeley_4p
}  // namespace esphome
