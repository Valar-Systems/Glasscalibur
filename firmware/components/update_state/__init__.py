"""Whether a firmware update is running. It starts before the update's first flash erase and ends on an
error, an abort, or 30 s without data (an upload that was given up part-way)."""
import esphome.codegen as cg
from esphome.components.ota import request_ota_state_listeners
import esphome.config_validation as cv
from esphome.const import CONF_ID

CODEOWNERS = []
DEPENDENCIES = ["ota"]
update_state_ns = cg.esphome_ns.namespace("update_state")
UpdateState = update_state_ns.class_("UpdateState", cg.Component)

CONFIG_SCHEMA = cv.Schema({cv.GenerateID(): cv.declare_id(UpdateState)}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    request_ota_state_listeners()
    # Every firmware update erases through esp_ota_begin and writes through esp_ota_write.
    cg.add_build_flag("-Wl,--wrap=esp_ota_begin")
    cg.add_build_flag("-Wl,--wrap=esp_ota_write")
