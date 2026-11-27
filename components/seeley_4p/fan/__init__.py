import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import fan
from esphome.const import CONF_ID

from .. import CONF_SEELEY_4P_ID, Seeley4PComponent, seeley_4p_ns

DEPENDENCIES = ["seeley_4p"]

Seeley4PFan = seeley_4p_ns.class_("Seeley4PFan", fan.Fan, cg.Component)

CONFIG_SCHEMA = (
    fan.fan_schema(Seeley4PFan)
    .extend(
        {
            cv.GenerateID(CONF_SEELEY_4P_ID): cv.use_id(Seeley4PComponent),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
)


async def to_code(config):
    var = await fan.new_fan(config)
    await cg.register_component(var, config)

    parent = await cg.get_variable(config[CONF_SEELEY_4P_ID])
    cg.add(var.set_parent(parent))
