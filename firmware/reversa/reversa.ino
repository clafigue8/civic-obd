// Sensores de reversa: 4 x JSN-SR04T + buzzer, distancias por BLE (Nordic UART)
// Placa: ESP32 Dev Module

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

// Pines: sensores de izquierda a derecha (vistos desde atrás del carro)
const int TRIG[4] = {13, 14, 27, 33};
const int ECHO[4] = {34, 35, 36, 39};   // solo entrada; usar divisor 1k/2k
const int BUZZ = 25;

#define SVC "6e400001-b5a3-f393-e0a9-e50e24dcca9e"  // Nordic UART
#define TX  "6e400003-b5a3-f393-e0a9-e50e24dcca9e"

BLECharacteristic* tx;
int dist[4];
unsigned long tBeep = 0;
bool beepOn = false;

class CB : public BLEServerCallbacks {
  void onDisconnect(BLEServer* s) { BLEDevice::startAdvertising(); }
};

int medir(int i) {
  digitalWrite(TRIG[i], LOW);  delayMicroseconds(4);
  digitalWrite(TRIG[i], HIGH); delayMicroseconds(20);
  digitalWrite(TRIG[i], LOW);
  long us = pulseIn(ECHO[i], HIGH, 30000);   // máx. ~5 m
  if (us == 0) return 400;                   // sin eco: nada cerca
  return constrain((int)(us * 0.0343 / 2), 20, 400);
}

void setup() {
  for (int i = 0; i < 4; i++) { pinMode(TRIG[i], OUTPUT); pinMode(ECHO[i], INPUT); }
  pinMode(BUZZ, OUTPUT);
  BLEDevice::init("Civic-Reversa");
  BLEServer* s = BLEDevice::createServer();
  s->setCallbacks(new CB());
  BLEService* sv = s->createService(SVC);
  tx = sv->createCharacteristic(TX, BLECharacteristic::PROPERTY_NOTIFY);
  tx->addDescriptor(new BLE2902());
  sv->start();
  BLEDevice::getAdvertising()->addServiceUUID(SVC);
  BLEDevice::startAdvertising();
}

void loop() {
  int minD = 400;
  for (int i = 0; i < 4; i++) {
    dist[i] = medir(i);
    minD = min(minD, dist[i]);
    delay(15);                               // evita ecos cruzados
  }

  char msg[32];
  snprintf(msg, sizeof msg, "%d,%d,%d,%d", dist[0], dist[1], dist[2], dist[3]);
  tx->setValue((uint8_t*)msg, strlen(msg));
  tx->notify();

  // Pitido: más rápido mientras más cerca, continuo bajo 40 cm
  if (minD < 40) {
    digitalWrite(BUZZ, HIGH);
  } else if (minD < 150) {
    int periodo = map(minD, 40, 150, 120, 700);
    if (millis() - tBeep > (unsigned long)periodo) {
      tBeep = millis();
      beepOn = !beepOn;
      digitalWrite(BUZZ, beepOn);
    }
  } else {
    digitalWrite(BUZZ, LOW);
  }
}
