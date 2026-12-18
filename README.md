# Panel OBD del Civic

Panel de diagnóstico para un Honda Civic 2012 1.8L (motor R18) y sensores de reversa con ESP32.

**▶ Abrir el panel:** https://clafigue8.github.io/civic-obd/ · [Read in English](#english)

- **Motor:** RPM, velocidad, refrigerante, voltaje, ajustes de combustible, MAF, sensores de oxígeno, eficiencia del catalizador, consumo y códigos de falla.
- **Fuentes de datos:** simulación con escenarios de falla, registro CSV pegado, o en vivo con un adaptador ELM327 Bluetooth LE.
- **Reversa:** 4 sensores JSN-SR04T en un ESP32 que envía las distancias por BLE (Nordic UART). El firmware está en la página.

## Uso en vivo

Bluetooth web funciona en Chrome (Android, Windows, macOS) y en el navegador Bluefy en iPhone. Safari no lo soporta.

Abrir: https://clafigue8.github.io/civic-obd/

## Firmware (Arduino IDE, placa "ESP32 Dev Module")

- `firmware/reversa/` — sensores de reversa (4 × JSN-SR04T, buzzer, BLE).
- `firmware/obd_simulador/` — el ESP32 se hace pasar por un adaptador ELM327 BLE ("OBD-SIM") para probar el panel sin el carro. El botón BOOT cambia la falla simulada.

## Licencia

© 2026 Claudia I. Figueroa. Este proyecto es software libre bajo la licencia [GNU GPL v3](LICENSE): puedes usarlo, modificarlo y compartirlo, siempre que mantengas el crédito a la autora y publiques tu versión con la misma licencia.

---

<a id="english"></a>
## English

A web diagnostic dashboard for a 2012 Honda Civic 1.8L (R18 engine), plus ESP32 parking sensors. It runs entirely in the browser, with nothing to install.

**▶ Open the dashboard:** https://clafigue8.github.io/civic-obd/

- **Engine:** RPM, speed, coolant temperature, battery voltage, fuel trims, MAF, oxygen sensors, catalyst efficiency, fuel consumption and trouble codes (DTCs).
- **Data sources:** a simulator with fault scenarios, a pasted CSV log, or live data from an ELM327 Bluetooth LE adapter.
- **Parking sensors:** 4 JSN-SR04T ultrasonic sensors on an ESP32 that sends the distances over BLE (Nordic UART). The firmware is included.

### Live use

Web Bluetooth works in Chrome (Android, Windows, macOS) and in the Bluefy browser on iPhone. Safari does not support it.

### Firmware (Arduino IDE, board "ESP32 Dev Module")

- `firmware/reversa/`: parking sensors (4 × JSN-SR04T, buzzer, BLE).
- `firmware/obd_simulador/`: the ESP32 pretends to be an ELM327 BLE adapter ("OBD-SIM") so you can test the dashboard without the car. The BOOT button cycles through simulated faults.

### License

© 2026 Claudia I. Figueroa. This project is free software under the [GNU GPL v3](LICENSE): you may use, modify and share it, as long as you keep the author's credit and release your version under the same license.
