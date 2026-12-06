/*
  SIM800L_Arduino v0.1.0 - AT+CREG? et AT+CSQ.
  Diagnostic avec modem D8/D9 et moniteur USB a 115200 bauds.
  CREG 1 = enregistre sur reseau national, 5 = itinerance.
  CSQ 99 = signal inconnu (RSSI retourne -1).
*/
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <SIM800L_Arduino.h>

SoftwareSerial gsm(8, 9);
SIM800LArduino modem(gsm);
unsigned long nextMs = 0;
bool waiting = false;
uint8_t phase = 0;

void setup() {
  Serial.begin(115200);
  gsm.begin(9600);
  Serial.println(F("Diagnostic reseau GSM / RSSI"));
  nextMs = millis() + 3000UL;
}

void loop() {
  SIM800LArduino::Result r = modem.poll();
  if (waiting && r != SIM800LArduino::BUSY) {
    if (r != SIM800LArduino::SUCCESS) {
      Serial.print(F("Erreur modem : "));
      Serial.println(SIM800LArduino::resultName(r));
      Serial.println(modem.response());
    } else if (phase == 0) {
      int8_t reg = modem.registration();
      Serial.print(F("Enregistrement CREG = "));
      Serial.print(reg);
      Serial.println((reg == 1 || reg == 5) ? F(" (OK)") :
                     F(" (non enregistre ou inconnu)"));
    } else {
      Serial.print(F("CSQ RSSI = "));
      Serial.print(modem.signalRSSI());
      Serial.print(F(" | dBm environ = "));
      Serial.print(modem.signalDbm());
      Serial.print(F(" | BER = "));
      Serial.println(modem.signalBER());
    }
    waiting = false;
    phase = (uint8_t)(1 - phase);
    nextMs = millis() + (phase == 1 ? 500UL : 10000UL);
  }
  if (!waiting && (int32_t)(millis() - nextMs) >= 0) {
    waiting = modem.send(phase ? "AT+CSQ" : "AT+CREG?", 5000UL);
    if (!waiting) nextMs = millis() + 1000UL;
  }
}
