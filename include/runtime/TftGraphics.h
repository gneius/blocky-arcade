#pragma once
#include "GameRuntime.h"
#include "BatteryGauge.h"
#include <TFT_eSPI.h>
namespace arcade::runtime {
// Hardware-only primitive adapter. No game logic or game IDs.
class TftGraphics final : public IGraphics {
public:
  explicit TftGraphics(TFT_eSprite& sprite):sprite_(sprite){}
  void setBattery(const ::battery::Status& s) { battery_=s; }
  void battery(bool& available,uint8_t& percent) const override { available=battery_.available; percent=battery_.percent; }
  Result clear(Color c) override { sprite_.fillSprite(c); return Result::Ok; }
  Result fillRect(Rect r,Color c) override { sprite_.fillRect(r.x,r.y,r.w,r.h,c); return Result::Ok; }
  Result drawRect(Rect r,Color c) override { if(r.w>0&&r.h>0) sprite_.drawRect(r.x,r.y,r.w,r.h,c); return Result::Ok; }
  Result line(int16_t x1,int16_t y1,int16_t x2,int16_t y2,Color c) override { sprite_.drawLine(x1,y1,x2,y2,c); return Result::Ok; }
  Result pixel(int16_t x,int16_t y,Color c) override { sprite_.drawPixel(x,y,c); return Result::Ok; }
  Result circle(int16_t x,int16_t y,int16_t radius,Color c,bool filled) override;
  Result text(int16_t x,int16_t y,uint8_t font,uint8_t alignment,Color fg,Color bg,const char* utf8,size_t length) override;
private:
  TFT_eSprite& sprite_;
  ::battery::Status battery_{};
};
} // namespace arcade::runtime
