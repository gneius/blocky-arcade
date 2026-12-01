#pragma once
#include <cstddef>

namespace arcade::runtime {
// Wi-Fi QR fields escape the delimiters used by the standard payload format.
inline bool wifiQrPayload(char* out, size_t capacity, const char* ssid, const char* password) {
  if (!out || !capacity || !ssid || !password) return false;
  size_t used=0;
  auto append=[&](char c) {
    if (used+1>=capacity) return false;
    out[used++]=c;
    return true;
  };
  auto text=[&](const char* s, bool escape) {
    for (;*s;++s) {
      if (escape && (*s=='\\' || *s==';' || *s==',' || *s==':' || *s=='"'))
        if (!append('\\')) return false;
      if (!append(*s)) return false;
    }
    return true;
  };
  if (!text("WIFI:T:WPA;S:",false) || !text(ssid,true) ||
      !text(";P:",false) || !text(password,true) || !text(";;",false)) {
    out[0]='\0';
    return false;
  }
  out[used]='\0';
  return true;
}
constexpr int WifiQrScale=3;
constexpr int WifiQrQuietModules=4;
constexpr int WifiQrMaxModules=33;
constexpr int wifiQrPixels(int modules) { return (modules+2*WifiQrQuietModules)*WifiQrScale; }
}
