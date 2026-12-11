import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components import cc1101, sensor, text_sensor
from esphome.const import CONF_ID, ENTITY_CATEGORY_DIAGNOSTIC

DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor", "text_sensor"]

RodinRF = cg.esphome_ns.namespace("rodin_rf").class_(
    "RodinRF", cg.Component, cc1101.CC1101Listener
)
COUNT = sensor.sensor_schema(accuracy_decimals=0, entity_category=ENTITY_CATEGORY_DIAGNOSTIC)
Field = cg.global_ns.namespace("rodin").enum("Field", is_class=True)
# No state_class: these are last received values, not verified process measurements.
FIELDS = {
    key: COUNT for key in (
        "device", "code", "param1", "param2", "lqi", "fan_code", "bypass_code", "run_byte",
        "clock_day", "clock_hour", "clock_minute", "schedule", "low_setting", "high_setting",
        "force_code", "holiday_code", "bypass_setting", "bypass_fan",
    )
}
for key, unit, decimals in (
    ("t31_p1", "°C", 1), ("t31_p2", "°C", 1), ("t32_p1", "°C", 1),
    ("force_hours", "h", 0), ("filter_threshold", "rpm", 0), ("freq_offset", "Hz", 0),
):
    FIELDS[key] = sensor.sensor_schema(unit_of_measurement=unit, accuracy_decimals=decimals,
                                      entity_category=ENTITY_CATEGORY_DIAGNOSTIC)
CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(RodinRF),
    cv.Required("cc1101_id"): cv.use_id(cc1101.CC1101Component),
    **{cv.Optional(k): schema for k, schema in FIELDS.items()},
    cv.Optional("raw_frame"): text_sensor.text_sensor_schema(entity_category=ENTITY_CATEGORY_DIAGNOSTIC),
    cv.Optional("speed"): text_sensor.text_sensor_schema(),
    cv.Optional("valid_frames"): COUNT,
    cv.Optional("rejected_frames"): COUNT,
    cv.Optional("rssi"): sensor.sensor_schema(
        unit_of_measurement="dBm", accuracy_decimals=1, device_class="signal_strength",
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
}).extend(cv.COMPONENT_SCHEMA)


def FINAL_VALIDATE_SCHEMA(config):
    radio = fv.get_declaring_config(config["cc1101_id"])
    if not radio.get("packet_mode") or radio.get("packet_length") != 16:
        raise cv.Invalid("rodin_rf requires CC1101 packet_mode: true and packet_length: 16")
    return config


async def to_code(config):
    hub = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(hub, config)
    radio = await cg.get_variable(config["cc1101_id"])
    cg.add(radio.register_listener(hub))
    for key in ("valid_frames", "rejected_frames", "rssi"):
        if key in config:
            entity = await sensor.new_sensor(config[key])
            cg.add(getattr(hub, f"set_{key}")(entity))
    for key in FIELDS:
        if key in config:
            entity = await sensor.new_sensor(config[key])
            cg.add(hub.set_field(getattr(Field, key.upper()), entity))
    for key in ("speed", "raw_frame"):
        if key in config:
            entity = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(hub, f"set_{key}")(entity))
