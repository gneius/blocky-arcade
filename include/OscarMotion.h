#pragma once
#include <stdint.h>
// Pure motion model for an animated Oscar word panel.
// Independent triangle waves keep its entire bounding box on screen.
namespace oscar {
constexpr int BoxWidth=100;
constexpr int BoxHeight=38;
struct Position { int x; int y; };
inline int reflect(uint32_t elapsedMs,int limit,int pixelsPerSecond,int offset){
 if(limit<=0)return 0;
 const uint64_t distance=uint64_t(elapsedMs)*uint32_t(pixelsPerSecond)/1000u+uint32_t(offset);
 const uint32_t period=uint32_t(limit)*2u;
 const uint32_t point=uint32_t(distance%period);
 return int(point<=uint32_t(limit)?point:period-point);
}
inline Position position(uint32_t elapsedMs,bool portrait){
 const int w=portrait?135:240;
 const int h=portrait?240:135;
 return { reflect(elapsedMs,w-BoxWidth,37,portrait?11:24),
          reflect(elapsedMs,h-BoxHeight,23,portrait?39:29) };
}
} // namespace oscar
