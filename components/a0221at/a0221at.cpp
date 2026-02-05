#include "a0221at.h"
#include "esphome/core/log.h"

namespace esphome {
namespace a0221at {

static const char *const TAG = "a0221at.sensor";
static const uint32_t TRIGGER_INTERVAL = 500;  // 500ms tra letture

void A0221ATSensor::setup() {
  ESP_LOGCONFIG(TAG, "Setting up A0221AT Sensor...");
}

void A0221ATSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "A0221AT Sensor:");
  LOG_SENSOR("  ", "Distance", this);
  this->check_uart_settings(9600);
}

void A0221ATSensor::loop() {
  uint32_t now = millis();
  
  // Invia trigger ogni TRIGGER_INTERVAL ms
  if (state_ == STATE_IDLE && now - last_trigger_time_ >= TRIGGER_INTERVAL) {
    trigger_reading_();
  }
  
  // Leggi bytes disponibili dalla UART
  while (available()) {
    uint8_t byte;
    if (read_byte(&byte)) {
      process_byte_(byte);
    }
  }
}

void A0221ATSensor::trigger_reading_() {
  ESP_LOGV(TAG, "Triggering sensor reading...");
  
  // Invia comando trigger 0x55
  write_byte(0x55);
  flush();
  
  state_ = STATE_WAITING_FOR_RESPONSE;
  last_trigger_time_ = millis();
  buffer_index_ = 0;
}

void A0221ATSensor::process_byte_(uint8_t byte) {
  // Sincronizzazione su header 0xFF
  if (buffer_index_ == 0 && byte != 0xFF) {
    ESP_LOGVV(TAG, "Skipping non-header byte: 0x%02X", byte);
    return;
  }
  
  buffer_[buffer_index_++] = byte;
  
  // Frame completo: 4 bytes (Header, High, Low, Checksum)
  if (buffer_index_ == 4) {
    uint8_t header = buffer_[0];
    uint8_t high = buffer_[1];
    uint8_t low = buffer_[2];
    uint8_t checksum = buffer_[3];
    
    // Verifica checksum: (Header + High + Low) & 0xFF == Checksum
    uint8_t calculated_checksum = (header + high + low) & 0xFF;
    
    if (calculated_checksum == checksum) {
      // Calcola distanza in millimetri
      uint16_t distance_mm = (high << 8) | low;
      
      // Range valido: 30-4500 mm (3-450 cm)
      if (distance_mm >= 30 && distance_mm <= 4500) {
        ESP_LOGD(TAG, "Distance: %d mm", distance_mm);
        this->publish_state(distance_mm);
        state_ = STATE_IDLE;
      } else {
        ESP_LOGW(TAG, "Distance out of range: %d mm", distance_mm);
      }
    } else {
      ESP_LOGW(TAG, "Checksum mismatch: calc=0x%02X, recv=0x%02X (Frame: %02X %02X %02X %02X)", 
               calculated_checksum, checksum, header, high, low, checksum);
    }
    
    // Reset buffer
    buffer_index_ = 0;
  }
}

}  // namespace a0221at
}  // namespace esphome
