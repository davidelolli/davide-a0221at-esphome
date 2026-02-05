#include "a0221at.h"
#include "esphome/core/log.h"

namespace esphome {
namespace a0221at {

static const char *const TAG = "a0221at.sensor";
static const uint32_t TRIGGER_INTERVAL = 500;  // 500ms

void A0221ATSensor::setup() {
  ESP_LOGCONFIG(TAG, "Setting up A0221AT Sensor...");
  // CONFIGURAZIONE UART OBBLIGATORIA
  this->check_uart_settings(9600);
}

void A0221ATSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "A0221AT Sensor:");
  LOG_SENSOR("  ", "Distance", this);
}

void A0221ATSensor::loop() {
  uint32_t now = millis();
  
  // Timeout: se non riceviamo risposta entro 100ms, resetta stato
  if (state_ == STATE_WAITING_FOR_RESPONSE && now - last_trigger_time_ > 100) {
    state_ = STATE_IDLE;
  }
  
  // Trigger periodico
  if (state_ == STATE_IDLE && now - last_trigger_time_ >= TRIGGER_INTERVAL) {
    trigger_reading_();
  }
  
  // Leggi buffer UART
  while (available()) {
    uint8_t byte;
    if (read_byte(&byte)) {
      process_byte_(byte);
    }
  }
}

void A0221ATSensor::trigger_reading_() {
  // Invia 0x55
  write_byte(0x55);
  flush();
  
  state_ = STATE_WAITING_FOR_RESPONSE;
  last_trigger_time_ = millis();
  buffer_index_ = 0;
}

void A0221ATSensor::process_byte_(uint8_t byte) {
  // Sincronizzazione su header 0xFF
  if (buffer_index_ == 0 && byte != 0xFF) {
    return;
  }
  
  if (buffer_index_ < 4) {
    buffer_[buffer_index_++] = byte;
  }
  
  if (buffer_index_ == 4) {
    uint8_t header = buffer_[0];
    uint8_t high = buffer_[1];
    uint8_t low = buffer_[2];
    uint8_t checksum = buffer_[3];
    
    // Verifica Checksum
    uint8_t calc_checksum = (header + high + low) & 0xFF;
    
    if (calc_checksum == checksum) {
      uint16_t distance_mm = (high << 8) | low;
      ESP_LOGD(TAG, "Distance: %d mm", distance_mm);
      this->publish_state(distance_mm);
      state_ = STATE_IDLE; // Lettura completata con successo
    } else {
      ESP_LOGW(TAG, "Checksum Error: %02X != %02X", calc_checksum, checksum);
    }
    
    buffer_index_ = 0;
  }
}

}  // namespace a0221at
}  // namespace esphome
