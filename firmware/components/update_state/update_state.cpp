#include "update_state.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#include <atomic>
#include "esp_ota_ops.h"

static constexpr uint32_t NO_DATA_MS = 30000;

static std::atomic<bool> g_running{false};
static std::atomic<bool> g_erasing{false};  // inside esp_ota_begin
static std::atomic<uint32_t> g_data_ms{0};  // the last data (or the start)

extern "C" bool gc_update_running(void) { return g_running; }
extern "C" __attribute__((weak)) void gc_update_on_start(void) {}

// Data arrived, or an update started. The first one starts the update state.
static void update_data() {
  g_data_ms = esphome::millis();
  if (!g_running.exchange(true))
    gc_update_on_start();
}

// The device's own web page uploads from the web server's task: the erase starts before any
// ESPHome update hook has run, and an upload the browser gives up part-way ends without one.
extern "C" esp_err_t __real_esp_ota_begin(const esp_partition_t *partition, size_t image_size,
                                          esp_ota_handle_t *out_handle);
extern "C" esp_err_t __wrap_esp_ota_begin(const esp_partition_t *partition, size_t image_size,
                                          esp_ota_handle_t *out_handle) {
  g_erasing = true;
  update_data();
  const esp_err_t err = __real_esp_ota_begin(partition, image_size, out_handle);
  g_data_ms = esphome::millis();
  g_erasing = false;
  return err;
}

extern "C" esp_err_t __real_esp_ota_write(esp_ota_handle_t handle, const void *data, size_t size);
extern "C" esp_err_t __wrap_esp_ota_write(esp_ota_handle_t handle, const void *data, size_t size) {
  update_data();
  return __real_esp_ota_write(handle, data, size);
}

namespace esphome {
namespace update_state {

static const char *const TAG = "update_state";

void UpdateState::setup() { ota::get_global_ota_callback()->add_global_state_listener(this); }

void UpdateState::on_ota_global_state(ota::OTAState state, float progress, uint8_t error,
                                      ota::OTAComponent *component) {
  if (state == ota::OTA_STARTED) {
    update_data();
  } else if ((state == ota::OTA_ERROR || state == ota::OTA_ABORT) && !g_erasing) {
    g_running = false;  // while erasing, this is the end of an earlier upload
  }
}

void UpdateState::loop() {
  if (!g_running || g_erasing)
    return;
  const uint32_t data_ms = g_data_ms;  // read before the clock, so the difference can't wrap
  if (millis() - data_ms < NO_DATA_MS)
    return;
  g_running = false;
  ESP_LOGW(TAG, "No update data for %u s - the update is treated as given up", (unsigned) (NO_DATA_MS / 1000));
}

}  // namespace update_state
}  // namespace esphome
