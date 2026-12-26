import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number
from esphome.const import CONF_ID, CONF_MODE, ENTITY_CATEGORY_CONFIG
from .. import m5stack_roller_ns, ROLLER_BASE_SCHEMA, CONF_ROLLER_BASE_ID

DEPENDENCIES = []
CODEOWNERS = ["@ItsRebaseTime"]

CONF_SPEED = "speed"
CONF_SPEED_MAX_CURRENT = "speed_max_current"
CONF_POSITION = "position"
CONF_POSITION_MAX_CURRENT = "position_max_current"
CONF_CURRENT = "current"
CONF_SPEED_KP = "speed_kp"
CONF_SPEED_KI = "speed_ki"
CONF_SPEED_KD = "speed_kd"
CONF_POSITION_KP = "position_kp"
CONF_POSITION_KI = "position_ki"
CONF_POSITION_KD = "position_kd"
CONF_RGB_BRIGHTNESS = "rgb_brightness"
CONF_ENCODER = "encoder"

UNIT_RPM = "rpm"
UNIT_DEGREE = "°"
UNIT_MILLIAMPERE = "mA"

RollerSpeedNumber = m5stack_roller_ns.class_("RollerSpeedNumber", number.Number, cg.Component)
RollerSpeedMaxCurrentNumber = m5stack_roller_ns.class_("RollerSpeedMaxCurrentNumber", number.Number, cg.Component)
RollerPositionNumber = m5stack_roller_ns.class_("RollerPositionNumber", number.Number, cg.Component)
RollerPositionMaxCurrentNumber = m5stack_roller_ns.class_("RollerPositionMaxCurrentNumber", number.Number, cg.Component)
RollerCurrentNumber = m5stack_roller_ns.class_("RollerCurrentNumber", number.Number, cg.Component)
RollerPidNumber = m5stack_roller_ns.class_("RollerPidNumber", number.Number, cg.Component)
RollerRgbBrightnessNumber = m5stack_roller_ns.class_("RollerRgbBrightnessNumber", number.Number, cg.Component)
RollerEncoderNumber = m5stack_roller_ns.class_("RollerEncoderNumber", number.Number, cg.Component)

_PID_KEYS = (CONF_SPEED_KP, CONF_SPEED_KI, CONF_SPEED_KD, CONF_POSITION_KP, CONF_POSITION_KI, CONF_POSITION_KD)

# (conf_key, class, min_value, max_value, step)
_NUMBER_ENTRIES = [
    (CONF_SPEED,              RollerSpeedNumber,              -21000,       21000,       1),
    (CONF_SPEED_MAX_CURRENT,  RollerSpeedMaxCurrentNumber,     0,            1200,        10),
    (CONF_POSITION,           RollerPositionNumber,           -21000000,    21000000,    1),
    (CONF_POSITION_MAX_CURRENT, RollerPositionMaxCurrentNumber, 0,           1200,        10),
    (CONF_CURRENT,            RollerCurrentNumber,            -1200,         1200,        10),
    (CONF_SPEED_KP,           RollerPidNumber,               0,            100,         0.00001),
    (CONF_SPEED_KI,           RollerPidNumber,               0,            1,           0.0000001),
    (CONF_SPEED_KD,           RollerPidNumber,               0,            1000,         0.00001),
    (CONF_POSITION_KP,        RollerPidNumber,               0,            100,         0.00001),
    (CONF_POSITION_KI,        RollerPidNumber,               0,            1,           0.0000001),
    (CONF_POSITION_KD,        RollerPidNumber,               0,            10000,         0.00001),
    (CONF_RGB_BRIGHTNESS,     RollerRgbBrightnessNumber,       0,            100,         1),
    (CONF_ENCODER,            RollerEncoderNumber,            -2147483648,   2147483647,  1),
]

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(cg.Component),
        **{
            cv.Optional(key): number.number_schema(
                cls, entity_category=ENTITY_CATEGORY_CONFIG if key in _PID_KEYS else cv.UNDEFINED
            ).extend(cv.COMPONENT_SCHEMA)
            for key, cls, *_ in _NUMBER_ENTRIES
        },
    }
).extend(ROLLER_BASE_SCHEMA)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_ROLLER_BASE_ID])

    for key, cls, mn, mx, st in _NUMBER_ENTRIES:
        if key not in config:
            continue
        args = divmod(_PID_KEYS.index(key), 3) if key in _PID_KEYS else ()
        n = cg.new_Pvariable(config[key][CONF_ID], *args)
        if args:
            cg.add(parent.set_pid_number(*args, n))
            if config[key][CONF_MODE] == "AUTO":
                cg.add(n.traits.set_mode(number.NUMBER_MODES["BOX"]))
        await cg.register_component(n, config[key])
        await number.register_number(n, config[key], min_value=mn, max_value=mx, step=st)
        cg.add(n.set_parent(parent))
