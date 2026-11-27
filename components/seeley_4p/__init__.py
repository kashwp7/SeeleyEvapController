import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID

CODEOWNERS = ["@seeley-4p"]
DEPENDENCIES = ["uart"]
MULTI_CONF = True

CONF_SEELEY_4P_ID = "seeley_4p_id"
CONF_TX_INTERVAL = "tx_interval"
CONF_RX_SYNC = "rx_sync"
CONF_DEFAULT_MODE = "default_mode"
CONF_DEFAULT_SPEED = "default_speed"

seeley_4p_ns = cg.esphome_ns.namespace("seeley_4p")
Seeley4PComponent = seeley_4p_ns.class_(
    "Seeley4PComponent", cg.Component, uart.UARTDevice
)
OperatingMode = seeley_4p_ns.enum("OperatingMode", is_class=True)

DEFAULT_MODES = {
    "VENT": OperatingMode.VENT,
    "COOL": OperatingMode.COOL,
}

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Seeley4PComponent),
            cv.Optional(CONF_TX_INTERVAL, default="0ms"): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_RX_SYNC, default=True): cv.boolean,
            cv.Optional(CONF_DEFAULT_MODE, default="COOL"): cv.enum(
                DEFAULT_MODES, upper=True
            ),
            cv.Optional(CONF_DEFAULT_SPEED, default=5): cv.int_range(min=1, max=10),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "seeley_4p",
    baud_rate=300,
    require_tx=True,
    data_bits=8,
    parity="NONE",
    stop_bits=1,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    cg.add(var.set_tx_interval(config[CONF_TX_INTERVAL]))
    cg.add(var.set_rx_sync(config[CONF_RX_SYNC]))
    cg.add(var.set_default_mode(config[CONF_DEFAULT_MODE]))
    cg.add(var.set_default_speed(config[CONF_DEFAULT_SPEED]))
