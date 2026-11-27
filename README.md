# Seeley 4P ESPHome UART Controller

ESPHome external component (`seeley_4p`) and node configuration for controlling a 3-byte UART Seeley 4P air conditioner over a `300` baud `8N1` bus.

## Protocol Summary

Verified against all 22 captured frames in `Manual Cool Mode.csv`, `Manual Vent Mode.csv`, and `Special States.csv`:

- **Serial settings**: `300` baud, `8` data bits, `No` parity, `1` stop bit (`8N1`)
- **Frame format**: `[Byte 1, Byte 2, Byte 3]`
  - **Byte 1**: `0x8F` (header / sync byte)
  - **Byte 2**: `(speed_code << 2) | (cool_bit ? 0x02 : 0x00)`
    - Bit 1 (`0x02`): Cool / water pump (`1` = On, `0` = Off)
    - Bits 7..2: 6-bit speed code:
      - `0x00` (`0`): Off (`8F 00 64`) or Pre-Cool when Cool bit is set (`8F 02 2B`)
      - Speeds `1..10`: `[1, 7, 12, 19, 26, 31, 36, 42, 51, 63]`
  - **Byte 3**: 7-bit MSB-first CRC-7 over `[Byte 1, Byte 2]` with polynomial `0x45` and initial value `0x00`

## Hardware & Wiring

The default configuration in `seeley_4p.yaml` matches `UART_Bridge/platformio.ini` and `UART_Bridge/src/main.cpp`:

- **Board**: `esp32-c6-devkitc-1` (`esp32c6`, `esp-idf`)
- **UART TX**: `GPIO20`
- **UART RX**: `GPIO19`

Update `tx_pin`, `rx_pin`, or the `esp32:` section in `seeley_4p.yaml` if using different pins or another ESP32 board.

## Setup & Usage

1. Copy `esphome/secrets.yaml.example` to `esphome/secrets.yaml` and fill in your Wi-Fi, OTA, and API encryption key.
2. Validate and flash with ESPHome:
   ```bash
   esphome run esphome/seeley_4p.yaml
   ```
3. In Home Assistant, the device exposes:
   - **Air Con Fan** (`fan`): On/Off and speeds `1`–`10`
   - **Air Con Mode** (`select`): `Off`, `Vent`, `Cool`, `Pre-Cool`
   - **Air Con Last Frame** (`text_sensor`, diagnostic): Latest TX/RX 3-byte hex frame and decoded state
   - **`send_raw_frame` action**: Send any `[byte1, byte2]` pair with an automatically computed CRC-7 byte for testing additional protocol states.

## Configuration Options (`seeley_4p:`)

- `uart_id` (required): Reference to the `300` baud `8N1` `uart:` bus.
- `tx_interval` (optional, default `0ms`): Periodic retransmit interval (set e.g. `1000ms` if your unit requires keepalive frames).
- `rx_sync` (optional, default `true`): Decode valid incoming 3-byte frames on `rx_pin` and keep Home Assistant entities synchronized without echoing back on TX.
- `default_mode` (optional, default `COOL`): Mode (`COOL` or `VENT`) used when turning the fan on from `Off`.
- `default_speed` (optional, default `5`): Initial fan speed (`1`–`10`).
