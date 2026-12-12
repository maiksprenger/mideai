# Switches (layer 3): flags of the unit's state, pointing at the mideai hub (D-006).
import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv

from .. import CONF_MIDEAI_ID, Mideai, mideai_ns

DEPENDENCIES = ["mideai"]

CONF_DISPLAY = "display"
CONF_PURIFIER = "purifier"

MideaiSwitch = mideai_ns.class_(
    "MideaiSwitch", switch.Switch, cg.Component, cg.Parented.template(Mideai)
)
SwitchKind = mideai_ns.enum("SwitchKind", is_class=True)
KINDS = {
    CONF_DISPLAY: SwitchKind.SWITCH_KIND_DISPLAY,
    CONF_PURIFIER: SwitchKind.SWITCH_KIND_PURIFIER,
}


def _switch_schema(icon):
    # The unit says what is on: nothing is restored at boot
    return switch.switch_schema(
        MideaiSwitch, icon=icon, default_restore_mode="DISABLED"
    ).extend(cv.COMPONENT_SCHEMA)


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_MIDEAI_ID): cv.use_id(Mideai),
        # The front display, toggled with its own command
        cv.Optional(CONF_DISPLAY): _switch_schema("mdi:theme-light-dark"),
        # The ionizer (anion), sent with set state
        cv.Optional(CONF_PURIFIER): _switch_schema("mdi:air-purifier"),
    }
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_MIDEAI_ID])
    for key, kind in KINDS.items():
        if (conf := config.get(key)) is None:
            continue
        var = await switch.new_switch(conf)
        await cg.register_component(var, conf)
        cg.add(var.set_parent(hub))
        cg.add(var.set_kind(kind))
