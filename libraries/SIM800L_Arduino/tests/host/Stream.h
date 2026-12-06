#ifndef SIM800L_TEST_STREAM_H
#define SIM800L_TEST_STREAM_H
#include <Arduino.h>
class Stream {
public:
  virtual ~Stream() {}
  virtual int available() = 0;
  virtual int read() = 0;
  virtual size_t write(uint8_t value) = 0;
  size_t print(const char *s) {
    size_t n=0;
    while (*s) n+=write((uint8_t)*s++);
    return n;
  }
};
#endif
