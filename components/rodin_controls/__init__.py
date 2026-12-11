# SPDX-License-Identifier: MIT
import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components import cc1101, text_sensor
from esphome.const import CONF_ID, ENTITY_CATEGORY_DIAGNOSTIC

DEPENDENCIES = ["cc1101", "rodin_rf"]
AUTO_LOAD = ["text_sensor"]
Controls = cg.esphome_ns.namespace("rodin_controls").class_("Controls", cg.Component)
CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(Controls),
    cv.Optional("require_shared_boost_gate", default=False): cv.boolean,
    cv.Required("cc1101_id"): cv.use_id(cc1101.CC1101Component),
    cv.Required("chan"): cv.int_range(min=0, max=63),
    cv.Optional("boost_result"): text_sensor.text_sensor_schema(entity_category=ENTITY_CATEGORY_DIAGNOSTIC),
    cv.Required("result"): text_sensor.text_sensor_schema(entity_category=ENTITY_CATEGORY_DIAGNOSTIC),
}).extend(cv.COMPONENT_SCHEMA)


def FINAL_VALIDATE_SCHEMA(config):
    radio = fv.get_declaring_config(config["cc1101_id"])
    if (radio.get("frequency") != 868335200 or radio.get("symbol_rate") != 9596
            or radio.get("modulation_type") != "2-FSK" or radio.get("fsk_deviation") != 76172
            or not radio.get("packet_mode") or radio.get("packet_length") != 16
            or radio.get("sync_mode") != "16/16" or radio.get("manchester")
            or radio.get("filter_bandwidth") != 406250
            or radio.get("whitening") or radio.get("crc_enable")
            or radio.get("sync1") != 0x2D or radio.get("sync0") != config["chan"]
            or radio.get("channel") != 0):
        raise cv.Invalid("rodin_controls requires the Rodin fixed 16-byte radio profile, 16/16 sync and matching explicit CHAn")
    return config


async def to_code(config):
    hub = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(hub, config)
    cg.add_define("USE_RODIN_CONTROLS")
    if config["require_shared_boost_gate"]:
        cg.add_define("USE_RODIN_REQUIRE_SHARED_BOOST_GATE")
    radio = await cg.get_variable(config["cc1101_id"])
    cg.add(hub.set_radio(radio))
    if "boost_result" in config:
        cg.add_define("USE_RODIN_BOOST_SHARED_GATE")
        cg.add(hub.set_boost_result(await text_sensor.new_text_sensor(config["boost_result"])))
        cg.add(radio.register_listener(hub))
    cg.add(hub.set_result(await text_sensor.new_text_sensor(config["result"])))
