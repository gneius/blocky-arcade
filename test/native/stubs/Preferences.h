#pragma once
#include <cstdint>
#include <cstddef>
class Preferences{
public:
 bool begin(const char*,bool){return true;}
 void end(){}
 uint32_t getUInt(const char*,uint32_t def=0){return def;}
 size_t putUInt(const char*,uint32_t){return 4;}
};
