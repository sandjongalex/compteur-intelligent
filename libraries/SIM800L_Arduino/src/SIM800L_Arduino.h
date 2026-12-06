#ifndef SIM800L_ARDUINO_H
#define SIM800L_ARDUINO_H
#include <Arduino.h>
#include <Stream.h>

// SIM800L GSM : commandes AT, carte SIM, reseau et RSSI.
// API cooperative : l'application doit appeler poll() dans loop().
// Le baud rate est configure par l'application, pas par cette classe.
class SIM800LArduino {
public:
  enum Result : uint8_t { IDLE, BUSY, SUCCESS, MODEM_ERROR, TIMEOUT, BUFFER_OVERFLOW };
  enum SIMState : uint8_t { SIM_UNKNOWN, SIM_READY, SIM_PIN_REQUIRED,
                             SIM_PUK_REQUIRED, SIM_MISSING };
  explicit SIM800LArduino(Stream &serial);

  // Commande AT sans retour ligne, <= 60 caracteres.
  // Retourne false si commande invalide ou precedente toujours active.
  bool send(const char *command, uint32_t timeoutMs = 3000UL);
  Result poll(); // jamais de delay() ni attente de reponse
  Result result() const { return _result; }
  bool busy() const { return _result == BUSY; }
  const char *response() const { return _response; }

  // Decode la derniere reponse SUCCESS de CPIN?, CREG?, CSQ.
  SIMState simState() const;
  int8_t registration() const; // -1 inconnu, 1 domicile, 5 itinerance
  int8_t signalRSSI() const;   // -1 inconnu (CSQ=99), sinon 0..31
  int8_t signalBER() const;    // -1 inconnu, sinon 0..7
  int16_t signalDbm() const;   // 0=inconnu; approximation
  static const char *resultName(Result result);
  static const char *simStateName(SIMState state);

private:
  Stream &_serial;
  Result _result;
  char _response[160];
  char _line[80];
  uint8_t _responseLen;
  uint8_t _lineLen;
  uint32_t _startedMs;
  uint32_t _timeoutMs;

  void receive(char c);
  void endLine();
  void append(const char *text);
  static const char *field(const char *response, const char *prefix);
};
#endif
