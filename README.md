# Panel OBD-II para cualquier carro

Panel de diagnóstico para cualquier carro de gasolina o diésel con conector OBD-II, y sensores de reversa con ESP32. Trae perfiles listos para el Honda Civic 2012 1.8L, Toyota Corolla, Yaris, Hilux, Honda CR-V, Nissan Sentra, Frontier, Hyundai Accent, Kia Rio y Mitsubishi L200, y deja escribir cualquier otro.

- **Tu carro:** marca, modelo, año, motor, combustible, tipo de sensor de oxígeno, temperatura normal, corte de RPM y consumo de referencia. Se guarda en el navegador y ajusta el tacómetro, los rangos sanos, la simulación y los consejos.
- **Al conectar:** lee el VIN (marca y año) y qué sensores reporta el carro, y oculta lo que no aplica. Sin sensor MAF, estima el aire con la presión del múltiple; si el carro reporta el consumo de combustible, lo usa directo. En diésel oculta mezcla, sensores de oxígeno y catalizador.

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

## Derechos

Copyright (c) 2026 Claudia Isabel Figueroa. Todos los derechos reservados. Ver [LICENSE](LICENSE). Las tipografías Saira Semi Condensed e Inter conservan su licencia SIL Open Font License 1.1.

---

<a id="english"></a>
## English

A web OBD-II diagnostic dashboard for any gasoline or diesel car, plus ESP32 parking sensors. It started for a 2012 Honda Civic 1.8L (R18 engine), which remains a ready-made profile. You enter your car (make, model, year, engine, fuel, oxygen sensor type, normal temperature, rev limit, reference fuel economy), and when connected it reads the VIN and the supported PIDs. It runs entirely in the browser, with nothing to install.

**▶ Open the dashboard:** https://clafigue8.github.io/civic-obd/

- **Engine:** RPM, speed, coolant temperature, battery voltage, fuel trims, MAF, oxygen sensors, catalyst efficiency, fuel consumption and trouble codes (DTCs).
- **Data sources:** a simulator with fault scenarios, a pasted CSV log, or live data from an ELM327 Bluetooth LE adapter.
- **Parking sensors:** 4 JSN-SR04T ultrasonic sensors on an ESP32 that sends the distances over BLE (Nordic UART). The firmware is included.

### Live use

Web Bluetooth works in Chrome (Android, Windows, macOS) and in the Bluefy browser on iPhone. Safari does not support it.

### Firmware (Arduino IDE, board "ESP32 Dev Module")

- `firmware/reversa/`: parking sensors (4 × JSN-SR04T, buzzer, BLE).
- `firmware/obd_simulador/`: the ESP32 pretends to be an ELM327 BLE adapter ("OBD-SIM") so you can test the dashboard without the car. The BOOT button cycles through simulated faults.

### Rights

Copyright (c) 2026 Claudia Isabel Figueroa. All rights reserved. See [LICENSE](LICENSE).
