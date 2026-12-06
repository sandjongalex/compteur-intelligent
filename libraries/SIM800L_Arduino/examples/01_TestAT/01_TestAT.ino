/*
  SIM800L_Arduino v0.1.0 - TEST AT autonome.
  Diagnostic temporaire Arduino Uno :
    SIM800L TXD -> D8 (SoftwareSerial RX)
    SIM800L RXD <- D9 (SoftwareSerial TX avec adaptation de niveau)
    GND commun, alim modem externe ~4 V / pointes jusqu'a 2 A
  Moniteur serie USB : 115200 bauds
  SIM800L : 9600 bauds (ajuster si necessaire)
  Pour le compteur definitif (SIM800L D0/D1) : voir 04_UARTMateriel.
*/
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <SIM800L_Arduino.h>

SoftwareSerial gsm(8, 9);
SIM800LArduino modem(gsm);
const char *cmds[] = {"AT", "ATE0", "AT+CPIN?", "AT+CREG?", "AT+CSQ"};
uint8_t step = 0;
bool waiting = false;
unsigned long nextMs = 0;

void setup() {
  Serial.begin(115200);
  gsm.begin(9600);
  Serial.println(F("SIM800L TEST AT / SIM / RESEAU / SIGNAL"));
  nextMs = millis() + 3000UL;
}

void loop() {
  SIM800LArduino::Result r = modem.poll();

  if (waiting && r != SIM800LArduino::BUSY) {
    Serial.print(F("Resultat : "));
    Serial.println(SIM800LArduino::resultName(r));
    Serial.print(F("Reponse : "));
    Serial.println(modem.response());
    if (r == SIM800LArduino::SUCCESS) {
      if (step == 2) {
        Serial.print(F("SIM : "));
        Serial.println(SIM800LArduino::simStateName(modem.simState()));
      } else if (step == 3) {
        Serial.print(F("CREG : "));
        Serial.println(modem.registration());
      } else if (step == 4) {
        Serial.print(F("RSSI : "));
        Serial.print(modem.signalRSSI());
        Serial.print(F(" (dBm ~ "));
        Serial.print(modem.signalDbm());
        Serial.println(')');
      }
    }
    waiting = false;
    step++;
    if (step >= 5) {
      step = 2;
      nextMs = millis() + 15000UL;
    } else nextMs = millis() + 500UL;
  }

  if (!waiting && (int32_t)(millis() - nextMs) >= 0) {
    Serial.print(F(">> "));
    Serial.println(cmds[step]);
    waiting = modem.send(cmds[step], 5000UL);
    if (!waiting) nextMs = millis() + 1000UL;
  }
}
