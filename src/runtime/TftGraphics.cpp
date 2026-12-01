#include "runtime/TftGraphics.h"
#include <cstring>
namespace arcade::runtime {
Result TftGraphics::circle(int16_t x,int16_t y,int16_t radius,Color c,bool filled) {
  if(radius<0) return Result::InvalidArgument;
  if(filled) sprite_.fillCircle(x,y,radius,c);
  else sprite_.drawCircle(x,y,radius,c);
  return Result::Ok;
}
Result TftGraphics::text(int16_t x,int16_t y,uint8_t font,uint8_t alignment,Color fg,Color bg,const char* utf8,size_t length) {
  if(!utf8||length>64||alignment>2||(font!=1&&font!=2&&font!=4)) return Result::InvalidArgument;
  char buffer[65]; std::memcpy(buffer,utf8,length); buffer[length]=0;
  sprite_.setTextColor(fg,bg);
  if(alignment==1) sprite_.drawCentreString(buffer,x,y,font);
  else if(alignment==2) sprite_.drawRightString(buffer,x,y,font);
  else sprite_.drawString(buffer,x,y,font);
  return Result::Ok;
}
} // namespace arcade::runtime
