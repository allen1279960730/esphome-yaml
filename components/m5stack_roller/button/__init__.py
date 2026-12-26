import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from esphome.const import CONF_ID, ENTITY_CATEGORY_CONFIG
from .. import m5stack_roller_ns, ROLLER_BASE_SCHEMA, CONF_ROLLER_BASE_ID

DEPENDENCIES = []
CODEOWNERS = ["@ItsRebaseTime"]

CONF_RESTORE_DEFAULT_SPEED_PID = "restore_default_speed_pid"
CONF_SAVE_TO_FLASH = "save_to_flash"
CONF_RELEASE_STALL_PROTECTION = "release_stall_protection"

RollerRestoreSpeedPidButton = m5stack_roller_ns.class_(
    "RollerRestoreSpeedPidButton", button.Button, cg.Component
)
RollerSaveToFlashButton = m5stack_roller_ns.class_("RollerSaveToFlashButton", button.Button, cg.Component)
RollerReleaseStallButton = m5stack_roller_ns.class_("RollerReleaseStallButton", button.Button, cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(cg.Component),
        cv.Optional(CONF_RESTORE_DEFAULT_SPEED_PID): button.button_schema(
            RollerRestoreSpeedPidButton, icon="mdi:restore", entity_category=ENTITY_CATEGORY_CONFIG
        ).extend(cv.COMPONENT_SCHEMA),
        cv.Optional(CONF_SAVE_TO_FLASH): button.button_schema(
            RollerSaveToFlashButton, icon="mdi:content-save", entity_category=ENTITY_CATEGORY_CONFIG
        ).extend(cv.COMPONENT_SCHEMA),
        cv.Optional(CONF_RELEASE_STALL_PROTECTION): button.button_schema(
            RollerReleaseStallButton, icon="mdi:lock-open"
        ).extend(cv.COMPONENT_SCHEMA),
    }
).extend(ROLLER_BASE_SCHEMA)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_ROLLER_BASE_ID])

    for key in (CONF_RESTORE_DEFAULT_SPEED_PID, CONF_SAVE_TO_FLASH, CONF_RELEASE_STALL_PROTECTION):
        if key in config:
            btn = cg.new_Pvariable(config[key][CONF_ID])
            await cg.register_component(btn, config[key])
            await button.register_button(btn, config[key])
            cg.add(btn.set_parent(parent))
