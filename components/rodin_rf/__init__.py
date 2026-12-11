import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components import cc1101, sensor
from esphome.const import CONF_ID, ENTITY_CATEGORY_DIAGNOSTIC

DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor"]

RodinRF = cg.esphome_ns.namespace("rodin_rf").class_(
    "RodinRF", cg.Component, cc1101.CC1101Listener
)
COUNT = sensor.sensor_schema(accuracy_decimals=0, entity_category=ENTITY_CATEGORY_DIAGNOSTIC)
CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(RodinRF),
    cv.Required("cc1101_id"): cv.use_id(cc1101.CC1101Component),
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
