#pragma once
#include "esphome/core/component.h"
#include "esphome/components/ota/ota_backend.h"

// True while a firmware update is running. Callable from any task.
extern "C" bool gc_update_running(void);
// Called when an update starts, before its first erase, in the task that runs it. Does nothing
// unless another component defines it.
extern "C" void gc_update_on_start(void);

namespace esphome {
namespace update_state {

class UpdateState : public Component, public ota::OTAGlobalStateListener {
 public:
  void setup() override;
  void loop() override;
  void on_ota_global_state(ota::OTAState state, float progress, uint8_t error, ota::OTAComponent *component) override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }
};

}  // namespace update_state
}  // namespace esphome
