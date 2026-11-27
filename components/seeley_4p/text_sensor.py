import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import ENTITY_CATEGORY_DIAGNOSTIC

from . import CONF_SEELEY_4P_ID, Seeley4PComponent

DEPENDENCIES = ["seeley_4p"]

CONFIG_SCHEMA = text_sensor.text_sensor_schema(
    entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    icon="mdi:serial-port",
).extend(
    {
        cv.GenerateID(CONF_SEELEY_4P_ID): cv.use_id(Seeley4PComponent),
    }
)


async def to_code(config):
    var = await text_sensor.new_text_sensor(config)
    parent = await cg.get_variable(config[CONF_SEELEY_4P_ID])
    cg.add(parent.set_last_frame_sensor(var))
