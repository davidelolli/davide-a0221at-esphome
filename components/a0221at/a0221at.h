#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace a0221at {

class A0221ATSensor : public sensor::Sensor, public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

 protected:
  enum State {
    STATE_IDLE,
    STATE_WAITING_FOR_RESPONSE
  };

  State state_{STATE_IDLE};
  uint32_t last_trigger_time_{0};
  uint8_t buffer_[4];
  uint8_t buffer_index_{0};
  
  void trigger_reading_();
  void process_byte_(uint8_t byte);
};

}  // namespace a0221at
}  // namespace esphome
