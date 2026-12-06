# SIM800L_Arduino v0.1.0 — AlexTech Academy

Bibliotheque Arduino pour le module GSM/GPRS SIM800L, compatible avec ATmega328P.

## Fonctionnalites v0.1.0

- `send("AT", 3000)` : envoi de commande AT sans CR/LF dans la chaine.
- `poll()` : verification asynchrone des reponses, sans attente active.
- `response()`, `resultName()` : reponse utile et erreur (SUCCESS, MODEM_ERROR, TIMEOUT, BUFFER_OVERFLOW).
- `simState()` : lecture de `AT+CPIN?` (READY, PIN_REQUIRED, PUK_REQUIRED, MISSING/UNKNOWN).
- `registration()` : lecture de `AT+CREG?` (1=reseau domestique, 5=itinerance).
- `signalRSSI()`, `signalBER()`, `signalDbm()` : qualite du signal via `AT+CSQ`.
- Un seul ordre AT a la fois ; buffers statiques (160 octets de reponse et 80 de ligne).
- Le debit UART doit etre initialise par l'application : `Serial.begin(9600)` ou `SoftwareSerial.begin(9600)`.

**Non inclus** : SMS, HTTP, GPRS, SSL et traitement complet des notifications URC, prevus pour des versions futures.

## Alimentation et securite

SIM800L nu : alimentation VBAT de 3,4 a 4,4 V (environ 4,0 V recommande), capable d'assurer les pointes de courant proches de 2 A. **Ne pas relier VBAT directement au 5 V Arduino.** Sur une carte breakout avec regulateur, consulter sa notice. Masse commune et adaptation des niveaux UART dans les deux sens selon le module. L'usage GSM exige une SIM active, une antenne et un reseau 2G compatible.

## Brochage du compteur intelligent

- **Production (ATmega328P)** : UART materiel D0/RX et D1/TX reserve au SIM800L ; aucun log `Serial.print` sur le port du modem.
- **Diagnostic Uno provisoire** : `SoftwareSerial` D8/RX et D9/TX pour le SIM800L, `Serial` pour le moniteur serie USB. Ne pas alimenter le modem depuis le 5 V de l'Uno.
- **PZEM** : migration prevue vers D6/D7 pour le module M10 ; le firmware M09 existant reste en l'etat.
- **Attention** : debrancher ou isoler les lignes D0/D1 du modem pendant le televersement USB sur l'Uno.

## Installation

Telecharger le dossier `SIM800L_Arduino` comme bibliotheque ZIP avec `library.properties`, `src`, `examples`. Installer via Arduino IDE : Croquis > Inclure une bibliotheque > Ajouter la bibliotheque .ZIP.

## Utilisation

```cpp
#include <SoftwareSerial.h>
#include <SIM800L_Arduino.h>
SoftwareSerial gsm(8, 9);
SIM800LArduino modem(gsm);
bool demande = false;
void setup() {
  Serial.begin(115200);
  gsm.begin(9600);
}
void loop() {
  SIM800LArduino::Result r = modem.poll();
  if (demande && r != SIM800LArduino::BUSY) {
    Serial.println(SIM800LArduino::resultName(r));
    Serial.println(modem.response());
    demande = false;
  }
  if (!demande) {
    demande = modem.send("AT+CPIN?", 4000);
  }
}
```

Cet exemple minimal envoie des requetes en boucle ; les exemples suivants realiseront un diagnostic periodique avec intervalles.

**Limites** : `poll()` retourne le dernier resultat tant qu'aucune nouvelle commande n'est envoyee. Les URC arrivant hors commande sont jetees ; une URC entrelacee peut figurer dans `response()`. La couche modem ne gere pas encore SMS, GPRS, HTTP ou connexions TLS.

## Sources

- SIMCom SIM800 Series AT Command Manual (AT, AT+CPIN?, AT+CREG?, AT+CSQ).
- SIMCom SIM800L Hardware Design (alimentation, courant de pointe, UART).

**Tests requis** : compilation sur Arduino Uno/ATmega328P, validation des niveaux et alimentation, puis tests avec modem et carte SIM reels.
