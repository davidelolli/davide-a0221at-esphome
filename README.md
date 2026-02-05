# A0221AT Ultrasonic Sensor Component for ESPHome

ESPHome external component per il sensore ad ultrasuoni impermeabile A0221AT / DYP-A02 (modalità UART triggered).

## Installazione

Nel tuo file ESPHome YAML:

\`\`\`yaml
external_components:
  - source: github://TUOUSERNAME/davide-a0221at-esphome
    components: [a0221at]

uart:
  id: uart_bus
  tx_pin: GPIO17
  rx_pin: GPIO16
  baud_rate: 9600

sensor:
  - platform: a0221at
    uart_id: uart_bus
    name: "Distanza Pellet"
\`\`\`

## Collegamenti

| Sensore | ESP32 |
|---------|-------|
| ROSSO (VCC) | 5V |
| NERO (GND) | GND |
| GIALLO (RX) | GPIO17 (TX) |
| BIANCO (TX) | GPIO16 (RX) |

## Compatibilità

- A0221AT
- DYP-A02 (varianti UART triggered)
- Testato con ESPHome 2026.1.4
