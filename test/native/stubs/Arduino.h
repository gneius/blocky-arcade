#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
inline uint32_t demoMillis=1000;
inline int pinValues[40]={};
inline unsigned batteryAdcMilliVolts=1900;
inline unsigned batteryAdcReads=0;
constexpr int ADC_11db=3;
inline void analogReadResolution(int){}
inline void analogSetPinAttenuation(int,int){}
inline uint32_t analogReadMilliVolts(int){++batteryAdcReads;return batteryAdcMilliVolts;}

inline uint32_t millis(){return demoMillis;}
inline uint32_t micros(){return demoMillis*1000;}
inline void delay(unsigned){}
inline void pinMode(int,int){}
inline void digitalWrite(int pin,int value){pinValues[pin]=value;}
inline int digitalRead(int pin){return pinValues[pin];}
struct FakeSerial{
 void begin(unsigned){}
 void println(const char*){}
 void print(const char*){}
 void flush(){}
 template<typename... A>void printf(const char*,A...){}
};
struct FakeESP{uint32_t getFreeHeap()const{return 200000;}};
inline FakeSerial Serial;
inline FakeESP ESP;
