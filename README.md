# Panel OBD del Civic

Panel de diagnóstico para un Honda Civic 2012 1.8L (motor R18) y sensores de reversa con ESP32.

- **Motor:** RPM, velocidad, refrigerante, voltaje, ajustes de combustible, MAF, sensores de oxígeno, eficiencia del catalizador, consumo y códigos de falla.
- **Fuentes de datos:** simulación con escenarios de falla, registro CSV pegado, o en vivo con un adaptador ELM327 Bluetooth LE.
- **Reversa:** 4 sensores JSN-SR04T en un ESP32 que envía las distancias por BLE (Nordic UART). El firmware está en la página.

## Uso en vivo

Bluetooth web funciona en Chrome (Android, Windows, macOS) y en el navegador Bluefy en iPhone. Safari no lo soporta.

Abrir: https://clafigue8.github.io/civic-obd/

## Firmware (Arduino IDE, placa "ESP32 Dev Module")

- `firmware/reversa/` — sensores de reversa (4 × JSN-SR04T, buzzer, BLE).
- `firmware/obd_simulador/` — el ESP32 se hace pasar por un adaptador ELM327 BLE ("OBD-SIM") para probar el panel sin el carro. El botón BOOT cambia la falla simulada.
