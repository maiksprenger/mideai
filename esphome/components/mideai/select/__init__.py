# Selects (layer 3): the fixed vane positions, pointing at the mideai hub (D-006).
import esphome.codegen as cg
from esphome.components import select
import esphome.config_validation as cv
from esphome.const import CONF_BEEPER

from .. import CONF_MIDEAI_ID, Mideai, mideai_ns

DEPENDENCIES = ["mideai"]

CONF_VERTICAL_VANE_POSITION = "vertical_vane_position"
CONF_HORIZONTAL_VANE_POSITION = "horizontal_vane_position"

MideaiVaneSelect = mideai_ns.class_(
    "MideaiVaneSelect", select.Select, cg.Component, cg.Parented.template(Mideai)
)
VaneAxis = mideai_ns.enum("VaneAxis", is_class=True)
AXES = {
    CONF_VERTICAL_VANE_POSITION: VaneAxis.VANE_AXIS_VERTICAL,
    CONF_HORIZONTAL_VANE_POSITION: VaneAxis.VANE_AXIS_HORIZONTAL,
}
# Positions 1 to 5, in the order of VANE_ANGLES in mideai_select.h
OPTIONS = ["1", "2", "3", "4", "5"]


def _select_schema(icon):
    return (
        select.select_schema(MideaiVaneSelect, icon=icon)
        .extend(
            {
                # The unit beeps when the position is taken
                cv.Optional(CONF_BEEPER, default=False): cv.boolean,
            }
        )
        .extend(cv.COMPONENT_SCHEMA)
    )


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_MIDEAI_ID): cv.use_id(Mideai),
        cv.Optional(CONF_VERTICAL_VANE_POSITION): _select_schema("mdi:arrow-up-down"),
        cv.Optional(CONF_HORIZONTAL_VANE_POSITION): _select_schema(
            "mdi:arrow-left-right"
        ),
    }
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_MIDEAI_ID])
    for key, axis in AXES.items():
        if (conf := config.get(key)) is None:
            continue
        var = await select.new_select(conf, options=OPTIONS, fixed_options=True)
        await cg.register_component(var, conf)
        cg.add(var.set_parent(hub))
        cg.add(var.set_axis(axis))
        cg.add(var.set_beeper(conf[CONF_BEEPER]))
