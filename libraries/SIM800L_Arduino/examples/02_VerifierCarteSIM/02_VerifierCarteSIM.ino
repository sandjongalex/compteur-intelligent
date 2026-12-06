/*
  SIM800L_Arduino v0.1.0 - lecture de AT+CPIN?
  RX modem via D8 ; TX modem via D9 (adaptation de niveau obligatoire).
  Ne transmet jamais de PIN ni PUK, affiche seulement l'etat.
*/
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <SIM800L_Arduino.h>

SoftwareSerial gsm(8, 9);
SIM800LArduino modem(gsm);
unsigned long nextMs = 0;
bool waiting = false;

void setup() {
  Serial.begin(115200);
  gsm.begin(9600);
  Serial.println(F("Test etat carte SIM / AT+CPIN?"));
  nextMs = millis() + 3000UL;
}

void loop() {
  SIM800LArduino::Result r = modem.poll();
  if (waiting && r != SIM800LArduino::BUSY) {
    Serial.print(F("Etat commande : "));
    Serial.println(SIM800LArduino::resultName(r));
    if (r == SIM800LArduino::SUCCESS) {
      Serial.print(F("Etat SIM : "));
      Serial.println(SIM800LArduino::simStateName(modem.simState()));
    } else Serial.println(modem.response());
    waiting = false;
    nextMs = millis() + 10000UL;
  }
  if (!waiting && (int32_t)(millis() - nextMs) >= 0) {
    waiting = modem.send("AT+CPIN?", 5000UL);
    if (!waiting) nextMs = millis() + 1000UL;
  }
}
