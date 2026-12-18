// Simulador de adaptador OBD-II (ELM327 Bluetooth LE) para el Civic 2012 1.8L
// Placa: ESP32 Dev Module. Solo necesita el ESP32; el potenciómetro es opcional.
//
// - Se anuncia por Bluetooth LE como "OBD-SIM" con el servicio FFF0,
//   igual que muchos adaptadores reales (FFF1 = notificar, FFF2 = escribir).
// - Responde comandos AT y PIDs de modo 01, y los códigos de falla (modo 03 y 04).
// - El botón BOOT de la placa cambia la falla simulada:
//   normal -> fuga de vacío -> termostato abierto -> alternador débil -> catalizador gastado
// - El LED de la placa queda encendido mientras hay un teléfono conectado
//   y parpadea el número del escenario al cambiarlo.
// - Abre el Monitor Serie a 115200 para ver cada comando y su respuesta.

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define USE_POT 0        // 1 = potenciómetro en GPIO 34 como acelerador
const int POT_PIN = 34;
const int BTN_PIN = 0;   // botón BOOT
const int LED_PIN = 2;   // LED azul de la placa

#define SVC_UUID    "0000fff0-0000-1000-8000-00805f9b34fb"
#define NOTIFY_UUID "0000fff1-0000-1000-8000-00805f9b34fb"
#define WRITE_UUID  "0000fff2-0000-1000-8000-00805f9b34fb"

const char* ESCENARIOS[] = {"Todo normal", "Fuga de vacio", "Termostato abierto", "Alternador debil", "Catalizador gastado"};
enum { NORMAL, VACIO, TERMO, ALT, CAT };

BLECharacteristic* notifyChr;
volatile bool conectado = false;
String rx = "";                 // lo que va llegando por Bluetooth
String pendiente = "";          // comando completo listo para responder
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

int escenario = NORMAL;
bool eco = true, espacios = true;
float t = 0;                    // segundos desde que "arrancó el motor"
float tBorrado = -999;          // cuándo se borraron los códigos

// Estado del motor simulado
float rpm, vel, refri, stft, ltft = 2.5, lambda, o2post, volt, maf, carga, iat = 32, acel;

// ---------- Bluetooth ----------
class ServerCB : public BLEServerCallbacks {
  void onConnect(BLEServer*) { conectado = true; digitalWrite(LED_PIN, HIGH); Serial.println("Telefono conectado"); }
  void onDisconnect(BLEServer*) { conectado = false; digitalWrite(LED_PIN, LOW); Serial.println("Telefono desconectado"); BLEDevice::startAdvertising(); }
};

class WriteCB : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) {
    String v = c->getValue().c_str();
    portENTER_CRITICAL(&mux);
    for (char ch : v) {
      if (ch == '\r' || ch == '\n') {
        if (rx.length()) { pendiente = rx; rx = ""; }
      } else rx += ch;
    }
    portEXIT_CRITICAL(&mux);
  }
};

void enviar(String s) {
  // Notificaciones de 20 bytes como máximo (MTU por defecto)
  for (unsigned i = 0; i < s.length(); i += 20) {
    String parte = s.substring(i, min((unsigned)s.length(), i + 20));
    notifyChr->setValue((uint8_t*)parte.c_str(), parte.length());
    notifyChr->notify();
    delay(5);
  }
}

// ---------- Simulación del motor R18 ----------
float ruido(float a) { return (random(-1000, 1001) / 1000.0) * a; }

void simular(float dt) {
  t += dt;
  float velPrev = vel;

#if USE_POT
  float pedal = analogRead(POT_PIN) / 4095.0;
  vel += (pedal * 140 - vel) * 0.04;          // el carro sigue al pedal con inercia
  if (vel < 2) vel = 0;
#else
  vel = 50 * sin(t / 12) + 28 + 8 * sin(t / 2.7);
  if (vel < 4) vel = 0;
#endif
  acel = max(0.0f, (vel - velPrev) / dt);
  bool ralenti = vel == 0;
  int marcha = vel < 20 ? 0 : vel < 38 ? 1 : vel < 55 ? 2 : vel < 75 ? 3 : 4;
  const float rel[] = {125, 72, 50, 37, 28};
  rpm = ralenti ? 720 + random(0, 30) : min(6200.0f, max(1150.0f, vel * rel[marcha]) + acel * 35);
  carga = min(1.0f, 0.15f + acel / 15 + vel / 400);
  maf = 1 + rpm / 1000 * (0.9 + carga * 5);
  if (escenario == VACIO) maf *= ralenti ? 0.74 : 0.94;   // aire que entra sin medir

  float objetivo = escenario == TERMO ? 72 - vel * 0.06 : 90 + 2 * sin(t / 7);
  refri = 25 + (objetivo - 25) * (1 - exp(-t / 14));

  float ltftObj = escenario == VACIO ? (ralenti ? 18 : 9) : 2.5;
  ltft += (ltftObj - ltft) * 0.08;
  stft = ruido(3) + 1.5 * sin(t * 1.3);

  lambda = 1 + 0.016 * sin(t * 2.4) + ruido(0.004);
  o2post = escenario == CAT ? 0.45 + 0.33 * sin(t * 2.4 + 0.5) + ruido(0.02) : 0.68 + ruido(0.015);
  volt = escenario == ALT ? 12.75 - carga * 0.4 + ruido(0.03) : (ralenti ? 13.95 : 14.25) + ruido(0.03);
}

// Códigos activos según el escenario (aparecen unos segundos después)
int codigos(uint16_t* out) {
  int n = 0;
  float desde = max(0.0f, tBorrado);
  if (escenario == VACIO && t - desde > 20) out[n++] = 0x0171;
  if (escenario == TERMO && t - desde > 60) out[n++] = 0x0128;
  if (escenario == CAT   && t - desde > 30) out[n++] = 0x0420;
  return n;
}

// ---------- Protocolo ELM327 ----------
String hex2(int v) { char b[3]; sprintf(b, "%02X", constrain(v, 0, 255)); return b; }
String bytesResp(const String& cab, std::initializer_list<int> datos) {
  String s = cab;
  for (int d : datos) { if (espacios) s += " "; s += hex2(d); }
  return s;
}

const int PIDS[] = {0x01, 0x04, 0x05, 0x06, 0x07, 0x0C, 0x0D, 0x0F, 0x10, 0x11, 0x15, 0x1C, 0x20, 0x34, 0x40, 0x42};
uint32_t mascara(int base) {
  uint32_t m = 0;
  for (int p : PIDS) if (p > base && p <= base + 32) m |= 1UL << (32 - (p - base));
  return m;
}

String modo01(int pid) {
  String c = espacios ? "41 " + hex2(pid) : "41" + hex2(pid);
  uint16_t dtc[4];
  int n = codigos(dtc);
  switch (pid) {
    case 0x00: case 0x20: case 0x40: {
      uint32_t m = mascara(pid);
      return bytesResp(c, {(int)(m >> 24), (int)(m >> 16) & 255, (int)(m >> 8) & 255, (int)m & 255});
    }
    case 0x01: return bytesResp(c, {(n ? 0x80 : 0) | n, 0x07, 0x65, 0x00});
    case 0x04: return bytesResp(c, {(int)(carga * 255)});
    case 0x05: return bytesResp(c, {(int)round(refri + 40)});
    case 0x06: return bytesResp(c, {(int)round(stft * 128 / 100 + 128)});
    case 0x07: return bytesResp(c, {(int)round(ltft * 128 / 100 + 128)});
    case 0x0C: { int v = rpm * 4; return bytesResp(c, {v >> 8, v & 255}); }
    case 0x0D: return bytesResp(c, {(int)round(vel)});
    case 0x0F: return bytesResp(c, {(int)round(iat + 40)});
    case 0x10: { int v = maf * 100; return bytesResp(c, {v >> 8, v & 255}); }
    case 0x11: return bytesResp(c, {(int)(min(1.0f, carga * 0.9f) * 255)});
    case 0x15: return bytesResp(c, {(int)round(o2post * 200), 0xFF});
    case 0x1C: return bytesResp(c, {0x01});
    case 0x34: { int v = lambda * 32768; return bytesResp(c, {v >> 8, v & 255, 0x80, 0x00}); }
    case 0x42: { int v = volt * 1000; return bytesResp(c, {v >> 8, v & 255}); }
  }
  return "NO DATA";
}

String responder(String cmd) {
  cmd.toUpperCase();
  cmd.replace(" ", "");
  if (cmd.startsWith("AT")) {
    String a = cmd.substring(2);
    if (a == "Z" || a == "WS") { eco = true; espacios = true; return "\r\rELM327 v1.5"; }
    if (a == "I") return "ELM327 v1.5";
    if (a == "@1") return "OBD-SIM Civic 1.8";
    if (a == "E0") { eco = false; return "OK"; }
    if (a == "E1") { eco = true; return "OK"; }
    if (a == "S0") { espacios = false; return "OK"; }
    if (a == "S1") { espacios = true; return "OK"; }
    if (a == "RV") return String(volt, 1) + "V";
    if (a == "DP") return "AUTO, ISO 15765-4 (CAN 11/500)";
    if (a == "DPN") return "A6";
    return "OK";   // ATL0, ATH0, ATSP0, ATAT1, ATST.. etc.
  }
  if (cmd == "03") {
    uint16_t dtc[4];
    int n = codigos(dtc);
    String s = espacios ? "43 " + hex2(n) : "43" + hex2(n);
    for (int i = 0; i < n; i++) { if (espacios) s += " "; s += hex2(dtc[i] >> 8); if (espacios) s += " "; s += hex2(dtc[i] & 255); }
    return s;
  }
  if (cmd == "04") { tBorrado = t; return "44"; }
  if (cmd.startsWith("01")) {
    String p = cmd.substring(2);
    if (p.length() == 3) p = p.substring(0, 2);     // "010C1": el 1 final es una optimización de algunas apps
    if (p.length() != 2) return "NO DATA";        // peticiones de varios PIDs: que la app pregunte uno por uno
    return modo01(strtol(p.c_str(), nullptr, 16));
  }
  if (cmd == "0902") return "NO DATA";            // VIN: no se simula
  return "?";
}

// ---------- Programa ----------
void parpadear(int veces) {
  for (int i = 0; i < veces; i++) { digitalWrite(LED_PIN, HIGH); delay(150); digitalWrite(LED_PIN, LOW); delay(150); }
  digitalWrite(LED_PIN, conectado);
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  randomSeed(esp_random());

  BLEDevice::init("OBD-SIM");
  BLEServer* srv = BLEDevice::createServer();
  srv->setCallbacks(new ServerCB());
  BLEService* svc = srv->createService(SVC_UUID);
  notifyChr = svc->createCharacteristic(NOTIFY_UUID, BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ);
  notifyChr->addDescriptor(new BLE2902());
  BLECharacteristic* wr = svc->createCharacteristic(WRITE_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  wr->setCallbacks(new WriteCB());
  svc->start();
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(SVC_UUID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();

  Serial.println("OBD-SIM listo. Escenario: " + String(ESCENARIOS[escenario]));
}

unsigned long tPaso = 0;
bool btnAntes = HIGH;

void loop() {
  // Avanza la simulación 4 veces por segundo
  if (millis() - tPaso >= 250) { tPaso = millis(); simular(0.25); }

  // Botón BOOT: siguiente escenario
  bool btn = digitalRead(BTN_PIN);
  if (btnAntes == HIGH && btn == LOW) {
    escenario = (escenario + 1) % 5;
    t = 0; ltft = 2.5; tBorrado = -999;            // "arranca el motor" de nuevo
    Serial.println("Escenario: " + String(ESCENARIOS[escenario]));
    parpadear(escenario + 1);
  }
  btnAntes = btn;

  // Comando recibido por Bluetooth
  String cmd = "";
  portENTER_CRITICAL(&mux);
  if (pendiente.length()) { cmd = pendiente; pendiente = ""; }
  portEXIT_CRITICAL(&mux);
  if (cmd.length()) {
    String r = responder(cmd);
    Serial.println("<- " + cmd + "   -> " + r);
    enviar((eco ? cmd + "\r" : String("")) + r + "\r\r>");
  }
}
