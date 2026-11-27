import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import select

from .. import CONF_SEELEY_4P_ID, Seeley4PComponent, seeley_4p_ns

DEPENDENCIES = ["seeley_4p"]

MODE_OPTIONS = ["Off", "Vent", "Cool", "Pre-Cool"]

Seeley4PModeSelect = seeley_4p_ns.class_(
    "Seeley4PModeSelect", select.Select, cg.Component
)

CONFIG_SCHEMA = (
    select.select_schema(Seeley4PModeSelect)
    .extend(
        {
            cv.GenerateID(CONF_SEELEY_4P_ID): cv.use_id(Seeley4PComponent),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
)


async def to_code(config):
    var = await select.new_select(config, options=MODE_OPTIONS)
    await cg.register_component(var, config)

    parent = await cg.get_variable(config[CONF_SEELEY_4P_ID])
    cg.add(var.set_parent(parent))
