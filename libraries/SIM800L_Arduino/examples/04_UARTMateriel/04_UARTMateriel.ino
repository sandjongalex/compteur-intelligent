/*
  SIM800L_Arduino v0.1.0 - integration UART materiel D0/D1.
  SIM800L TXD -> Arduino D0/RX (adaptation niveaux a verifier)
  SIM800L RXD <- Arduino D1/TX (adaptation niveaux obligatoire)
  Serial n'est PAS une console de debug : reserve au modem !
  Pour lire les logs : second convertisseur USB-TTL externe
    Arduino D9 (SoftwareSerial TX 9600) -> USB-TTL RX
    GND Arduino -> USB-TTL GND ; D8 inutilise (RX logiciel).
  Pendant le televersement USB de l'Uno, isoler/deconnecter le modem
  sur D0/D1 : risque de conflit avec convertisseur USB.
  D13 allumee lorsque CREG=1 ou 5.
*/
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <SIM800L_Arduino.h>

SoftwareSerial debug(8, 9); // TX=D9 vers adaptateur USB-TTL
SIM800LArduino modem(Serial); // UART materiel du SIM800L
uint8_t phase = 0;
bool waiting = false;
unsigned long nextMs = 0;

void setup() {
  pinMode(13, OUTPUT);
  digitalWrite(13, LOW);
  debug.begin(9600);
  Serial.begin(9600); // SERIAL EST UTILISE PAR LE MODEM, PAS PAR USB !
  debug.println(F("SIM800L sur UART0 D0/D1"));
  nextMs = millis() + 3000UL;
}

void loop() {
  SIM800LArduino::Result r = modem.poll();
  if (waiting && r != SIM800LArduino::BUSY) {
    debug.print(F("Etat : "));
    debug.println(SIM800LArduino::resultName(r));
    if (r == SIM800LArduino::SUCCESS) {
      if (phase == 0) {
        debug.print(F("SIM : "));
        debug.println(SIM800LArduino::simStateName(modem.simState()));
      } else if (phase == 1) {
        int8_t reg = modem.registration();
        digitalWrite(13, reg == 1 || reg == 5 ? HIGH : LOW);
        debug.print(F("CREG : "));
        debug.println(reg);
      } else {
        debug.print(F("RSSI : "));
        debug.println(modem.signalRSSI());
      }
    }
    waiting = false;
    phase = (uint8_t)((phase + 1) % 3);
    nextMs = millis() + (phase == 0 ? 12000UL : 500UL);
  }
  if (!waiting && (int32_t)(millis() - nextMs) >= 0) {
    const char *cmd = phase == 0 ? "AT+CPIN?" :
                      (phase == 1 ? "AT+CREG?" : "AT+CSQ");
    waiting = modem.send(cmd, 5000UL);
    if (!waiting) nextMs = millis() + 1000UL;
  }
}
