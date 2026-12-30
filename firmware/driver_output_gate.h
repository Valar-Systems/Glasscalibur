#pragma once
// The driver's enable pin (ENN, active low: low switches the driver output on), with a
// gate. While the driver is held (driver_hold, packages/driver.yaml), a write that asks
// for the output on leaves it off. Every switch-on in the driver component and in this
// firmware goes through this pin, so the output comes on only after the settings are
// confirmed.
//
// GC_DRIVER_ENN_GPIO comes from the build flags (glasscalibur.yaml, pin_enn).
#include "esphome/components/esp32/gpio.h"

namespace glasscalibur {

// ENN's level for a wanted level: a held driver always gets high.
constexpr bool enn_level(bool wanted, bool held) { return wanted || held; }

class GatedEnnPin : public esphome::esp32::ESP32InternalGPIOPin {
 public:
  explicit GatedEnnPin(bool (*held)()) : held_(held) {
    this->set_pin(static_cast<gpio_num_t>(GC_DRIVER_ENN_GPIO));
    this->set_drive_strength(GPIO_DRIVE_CAP_2);
    this->set_flags(esphome::gpio::Flags::FLAG_OUTPUT);
  }
  void digital_write(bool value) override {
    esphome::esp32::ESP32InternalGPIOPin::digital_write(enn_level(value, this->held_()));
  }

 protected:
  bool (*held_)();
};

}  // namespace glasscalibur
