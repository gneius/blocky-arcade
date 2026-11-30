#pragma once
#include <stddef.h>
#include <stdint.h>
class Preferences {
public:
  bool begin(const char*, bool) { return true; }
  void end() {}
  uint8_t getUChar(const char*, uint8_t fallback) { return fallback; }
  size_t getBytesLength(const char*) { return 0; }
  size_t getBytes(const char*, void*, size_t) { return 0; }
  size_t putUChar(const char*, uint8_t) { return 1; }
  size_t putBytes(const char*, const void*, size_t size) { return size; }
};
