#include "SIM800L_Arduino.h"
#include <stdlib.h>
#include <string.h>

SIM800LArduino::SIM800LArduino(Stream &serial)
  : _serial(serial), _result(IDLE), _responseLen(0), _lineLen(0),
    _startedMs(0), _timeoutMs(3000UL) {
  _response[0] = '\0';
  _line[0] = '\0';
}

bool SIM800LArduino::send(const char *cmd, uint32_t timeoutMs) {
  if (!cmd || _result == BUSY) return false;
  size_t n = strlen(cmd);
  if (n < 2 || n > 60 || cmd[0] != 'A' || cmd[1] != 'T') return false;
  for (size_t i = 0; i < n; ++i)
    if (cmd[i] == '\n' || cmd[i] == '\r') return false;

  // La v0.1.0 n'exploite pas les notifications URC asynchrones.
  while (_serial.available() > 0) _serial.read();
  _responseLen = 0;
  _lineLen = 0;
  _response[0] = '\0';
  _line[0] = '\0';
  _startedMs = millis();
  _timeoutMs = timeoutMs < 100UL ? 100UL : timeoutMs;
  _result = BUSY;
  _serial.print(cmd);
  _serial.write((uint8_t)'\r');
  return true;
}

void SIM800LArduino::append(const char *s) {
  if (_result != BUSY) return;
  const size_t len = strlen(s);
  size_t extra = len + (_responseLen ? 1U : 0U);
  if ((size_t)_responseLen + extra >= sizeof(_response)) {
    _result = BUFFER_OVERFLOW;
    return;
  }
  if (_responseLen) _response[_responseLen++] = '\n';
  memcpy(_response + _responseLen, s, len);
  _responseLen = (uint8_t)(_responseLen + len);
  _response[_responseLen] = '\0';
}

void SIM800LArduino::endLine() {
  _line[_lineLen] = '\0';
  char *p = _line;
  while (*p == ' ' || *p == '\t') ++p;
  size_t n = strlen(p);
  while (n && (p[n - 1] == ' ' || p[n - 1] == '\t')) p[--n] = '\0';

  if (n && _result == BUSY) {
    if (!strcmp(p, "OK")) {
      _result = SUCCESS;
    } else if (!strcmp(p, "ERROR") ||
               !strncmp(p, "+CME ERROR:", 11) ||
               !strncmp(p, "+CMS ERROR:", 11) ||
               !strcmp(p, "NO CARRIER")) {
      append(p);
      if (_result == BUSY) _result = MODEM_ERROR;
    } else if (strncmp(p, "AT", 2) != 0) {
      append(p); // Ne garde pas les echos AT (economie RAM).
    }
  }
  _lineLen = 0;
  _line[0] = '\0';
}

void SIM800LArduino::receive(char c) {
  if (c == '\r' || c == '\n') {
    if (_lineLen) endLine();
  } else if ((size_t)_lineLen + 1U >= sizeof(_line)) {
    _lineLen = 0;
    _line[0] = '\0';
    _result = BUFFER_OVERFLOW;
  } else {
    _line[_lineLen++] = c;
  }
}

SIM800LArduino::Result SIM800LArduino::poll() {
  if (_result != BUSY) {
    // Retirer les notifications URC non prises en charge.
    uint8_t n = 0;
    while (_serial.available() > 0 && n++ < 64) _serial.read();
    return _result;
  }
  uint8_t n = 0;
  while (_serial.available() > 0 && n++ < 64 && _result == BUSY) {
    int c = _serial.read();
    if (c >= 0) receive((char)c);
  }
  if (_result == BUSY && (uint32_t)(millis() - _startedMs) >= _timeoutMs)
    _result = TIMEOUT;
  return _result;
}

const char *SIM800LArduino::field(const char *s, const char *prefix) {
  const char *p = strstr(s, prefix);
  if (!p) return NULL;
  p += strlen(prefix);
  while (*p == ' ' || *p == '\t') ++p;
  return p;
}

SIM800LArduino::SIMState SIM800LArduino::simState() const {
  if (_result != SUCCESS) {
    return strstr(_response, "SIM not inserted") ? SIM_MISSING : SIM_UNKNOWN;
  }
  const char *p = field(_response, "+CPIN:");
  if (!p) return SIM_UNKNOWN;
  if (!strncmp(p, "READY", 5)) return SIM_READY;
  if (!strncmp(p, "SIM PIN", 7)) return SIM_PIN_REQUIRED;
  if (!strncmp(p, "SIM PUK", 7)) return SIM_PUK_REQUIRED;
  return SIM_UNKNOWN;
}

int8_t SIM800LArduino::registration() const {
  if (_result != SUCCESS) return -1;
  const char *p = field(_response, "+CREG:");
  if (!p || *p < '0' || *p > '9') return -1;
  char *end;
  long v = strtol(p, &end, 10);
  if (*end == ',') {
    p = end + 1;
    while (*p == ' ') ++p;
    if (*p < '0' || *p > '9') return -1;
    v = strtol(p, &end, 10);
  }
  return v >= 0 && v <= 5 ? (int8_t)v : -1;
}

static bool parseCSQ(const char *response, long &r, long &b) {
  const char *p = strstr(response, "+CSQ:");
  if (!p) return false;
  p += 5;
  while (*p == ' ') ++p;
  if (*p < '0' || *p > '9') return false;
  char *end;
  r = strtol(p, &end, 10);
  if (*end != ',') return false;
  p = end + 1;
  while (*p == ' ') ++p;
  if (*p < '0' || *p > '9') return false;
  b = strtol(p, &end, 10);
  return true;
}

int8_t SIM800LArduino::signalRSSI() const {
  if (_result != SUCCESS) return -1;
  long r, b;
  return parseCSQ(_response, r, b) && r >= 0 && r <= 31 ? (int8_t)r : -1;
}
int8_t SIM800LArduino::signalBER() const {
  if (_result != SUCCESS) return -1;
  long r, b;
  return parseCSQ(_response, r, b) && b >= 0 && b <= 7 ? (int8_t)b : -1;
}
int16_t SIM800LArduino::signalDbm() const {
  int8_t r = signalRSSI();
  return r < 0 ? 0 : (int16_t)(-113 + 2 * r);
}
const char *SIM800LArduino::resultName(Result r) {
  switch (r) {
    case IDLE: return "IDLE";
    case BUSY: return "BUSY";
    case SUCCESS: return "SUCCESS";
    case MODEM_ERROR: return "MODEM_ERROR";
    case TIMEOUT: return "TIMEOUT";
    case BUFFER_OVERFLOW: return "BUFFER_OVERFLOW";
  }
  return "UNKNOWN";
}
const char *SIM800LArduino::simStateName(SIMState s) {
  switch (s) {
    case SIM_READY: return "READY";
    case SIM_PIN_REQUIRED: return "PIN_REQUIRED";
    case SIM_PUK_REQUIRED: return "PUK_REQUIRED";
    case SIM_MISSING: return "MISSING";
    case SIM_UNKNOWN: return "UNKNOWN";
  }
  return "UNKNOWN";
}
