#include "OscarMotion.h"
#include <cassert>
#include <cstdint>
#include <iostream>
int main(){
 static_assert(oscar::BoxWidth==100 && oscar::BoxHeight==38,"Oscar panel dimensions");
 for(bool portrait : {false,true}){
  const int width=portrait?135:240,height=portrait?240:135;
  const int xmax=width-oscar::BoxWidth,ymax=height-oscar::BoxHeight;
  bool sawLeft=false,sawRight=false,sawUp=false,sawDown=false;
  oscar::Position previous=oscar::position(0,portrait);
  assert(previous.x>=0&&previous.x<=xmax&&previous.y>=0&&previous.y<=ymax);
  for(uint32_t ms=125;ms<=30000;ms+=125){
   const auto p=oscar::position(ms,portrait);
   assert(p.x>=0&&p.x<=xmax&&p.y>=0&&p.y<=ymax);
   sawLeft|=p.x<previous.x;
   sawRight|=p.x>previous.x;
   sawUp|=p.y<previous.y;
   sawDown|=p.y>previous.y;
   previous=p;
  }
  assert(sawLeft&&sawRight&&sawUp&&sawDown);
  const auto wrapped=oscar::position(UINT32_MAX-1234u,portrait);
  assert(wrapped.x>=0&&wrapped.x<=xmax);
  assert(wrapped.y>=0&&wrapped.y<=ymax);
 }
 std::cout<<"PASS Oscar: bouncing both axes and in-bounds portrait/landscape with timer wrap\n";
}
