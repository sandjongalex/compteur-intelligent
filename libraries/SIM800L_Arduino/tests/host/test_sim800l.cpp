#include <SIM800L_Arduino.h>
#include <assert.h>
#include <stdio.h>
#include <string>
#include <deque>

static uint32_t testMillis = 0;
uint32_t millis() { return testMillis; }

class FakePort : public Stream {
public:
  std::deque<char> incoming;
  std::string sent;
  int available() { return (int)incoming.size(); }
  int read() {
    if (incoming.empty()) return -1;
    int c=(unsigned char)incoming.front();
    incoming.pop_front();
    return c;
  }
  size_t write(uint8_t c) { sent += (char)c; return 1; }
  void inject(const char *s) { while (*s) incoming.push_back(*s++); }
  void inject(const std::string &s) {
    for (size_t i=0;i<s.size();++i) incoming.push_back(s[i]);
  }
  void clearSent() { sent.clear(); }
};

static void pollUntilTerminal(SIM800LArduino &modem) {
  for (int i=0;i<20 && modem.busy();++i) modem.poll();
  assert(!modem.busy());
}

int main() {
  FakePort port;
  SIM800LArduino modem(port);
  assert(modem.result()==SIM800LArduino::IDLE);
  assert(!modem.send("BAD"));
  assert(!modem.send("AT+X\rAT+Y"));
  assert(modem.send("AT",3000));
  assert(port.sent=="AT\r");
  assert(!modem.send("AT+CPIN?")); // file de commandes interdite
  port.inject("\r\nAT\r\n\r\nOK\r\n");
  pollUntilTerminal(modem);
  assert(modem.result()==SIM800LArduino::SUCCESS);
  assert(std::string(modem.response()).empty());

  port.clearSent();
  assert(modem.send("AT+CPIN?"));
  port.inject("\r\n+CPIN: READY\r\n\r\nOK\r\n");
  pollUntilTerminal(modem);
  assert(modem.simState()==SIM800LArduino::SIM_READY);
  assert(port.sent=="AT+CPIN?\r");

  assert(modem.send("AT+CPIN?"));
  port.inject("+CPIN: SIM PIN\r\nOK\r\n");
  pollUntilTerminal(modem);
  assert(modem.simState()==SIM800LArduino::SIM_PIN_REQUIRED);

  assert(modem.send("AT+CREG?"));
  port.inject("+CREG: 0,5\r\nOK\r\n");
  pollUntilTerminal(modem);
  assert(modem.registration()==5);

  assert(modem.send("AT+CSQ"));
  port.inject("+CSQ: 19,0\r\nOK\r\n");
  pollUntilTerminal(modem);
  assert(modem.signalRSSI()==19);
  assert(modem.signalBER()==0);
  assert(modem.signalDbm()==-75);

  assert(modem.send("AT+CSQ"));
  port.inject("+CSQ: 99,99\r\nOK\r\n");
  pollUntilTerminal(modem);
  assert(modem.signalRSSI()==-1);
  assert(modem.signalBER()==-1);
  assert(modem.signalDbm()==0);

  assert(modem.send("AT+CPIN?"));
  port.inject("+CME ERROR: SIM not inserted\r\n");
  pollUntilTerminal(modem);
  assert(modem.result()==SIM800LArduino::MODEM_ERROR);
  assert(modem.simState()==SIM800LArduino::SIM_MISSING);

  testMillis=1000;
  assert(modem.send("AT+CREG?",150));
  testMillis=1200;
  assert(modem.poll()==SIM800LArduino::TIMEOUT);
  assert(modem.registration()==-1);

  assert(modem.send("AT"));
  port.inject(std::string(90,'X')+"\r\n");
  pollUntilTerminal(modem);
  assert(modem.result()==SIM800LArduino::BUFFER_OVERFLOW);

  printf("SIM800L_Arduino: tests AT, SIM, CREG, CSQ, erreur, timeout, overflow OK\n");
  return 0;
}
