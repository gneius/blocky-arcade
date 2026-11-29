#pragma once
#include <TFT_eSPI.h>
#include "BirdGame.h"
#include "DinoGame.h"
#include "StackGame.h"
#include "BatteryGauge.h"
namespace game {
class Renderer {
 public:
  explicit Renderer(TFT_eSprite& s):g(s){}
  void bird(const BirdGame& b);
  void dino(const DinoGame& d);
  void stack(const StackGame& s);
  void selectionMenu(uint8_t cursor);
  void setBattery(const battery::Status& status) { battery_ = status; }
 private:
  TFT_eSprite& g;
  battery::Status battery_{};
  void batteryIcon(uint16_t background);
  void birdBackground(const BirdGame& b);
  void dinoBackground(const DinoGame& d);
  void birdPipe(const BirdGame& b,const BirdPipe& p);
  void birdSprite(int x,int y,bool wingUp,bool crash);
  void dinoSprite(int x,int foot,bool running,bool crash);
  void rock(const DinoGame& d,const Rock& r);
  void threat(const DinoGame& d);
  void birdGround(const BirdGame& b);
  void dinoGround(const DinoGame& d);
  void hud(uint8_t selection,const char* shortTitle,uint32_t score,uint32_t best,bool bonus);
  void panel(const char* gameName,const char* lvl,const char* hint,
             uint32_t score,uint32_t best,State state,uint8_t selection);
  void deathBanner(const char* text);
  void cloud(int x,int y,uint16_t bright,uint16_t shadow);
  void trees(int x,int y,uint16_t leaves);
  void stackBackground(const StackGame& s);
  void stackBlock(int x,int y,int w,int h,bool placed,int level,uint8_t biome);
 public:
  void screensaver(uint32_t elapsedMs);
};
}
