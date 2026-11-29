#include "BirdGame.h"
#include <algorithm>
#include <cmath>
namespace game {
const LevelInfo BirdLevels[2] = {
  {"OVERWORLD MEADOW", "MEADOW", 42.0f, 20, 82, 112},
  {"NETHER CAVERNS", "NETHER", 55.0f, 22, 78, 102},
};
// Each pair retains the opening it spawned with. Shrink to a safe floor,
// then raise speed at controlled intervals; reset on every new run.
const BirdDifficulty BirdDifficultyLevels[2] = {
  {54, 2, 2, 4, 3.0f, 90.0f},
  {50, 2, 2, 4, 3.0f, 103.0f},
};
uint32_t BirdGame::random_(){rng_^=rng_<<13;rng_^=rng_>>17;rng_^=rng_<<5;return rng_;}
uint32_t BirdGame::scoreAtMinimumOpening() const {
  const auto &curve=BirdDifficultyLevels[biome];
  return uint32_t((level().gapOrHeight-curve.minimumOpening + curve.narrowingPixels-1) /
                  curve.narrowingPixels) * curve.passesPerNarrowing;
}
int BirdGame::openingForScore(uint32_t passed) const {
  const auto &curve=BirdDifficultyLevels[biome];
  uint32_t steps=passed/curve.passesPerNarrowing;
  uint32_t maxSteps=(level().gapOrHeight-curve.minimumOpening + curve.narrowingPixels-1)/
                     curve.narrowingPixels;
  steps=std::min(steps,maxSteps);
  return std::max(curve.minimumOpening,
                  level().gapOrHeight-int(steps)*int(curve.narrowingPixels));
}
float BirdGame::speedForScore(uint32_t passed) const {
  const auto &curve=BirdDifficultyLevels[biome];
  uint32_t atMin=scoreAtMinimumOpening();
  if(passed<=atMin) return level().speed;
  uint32_t fasterSteps=(passed-atMin)/curve.passesPerSpeedUp;
  // Saturate the integer before converting, so extremely high scores still
  // have stable arithmetic. Cap speed to an achievable upper limit.
  fasterSteps=std::min(fasterSteps,uint32_t(1000));
  return std::min(curve.maximumSpeed,level().speed+float(fasterSteps)*curve.speedIncrease);
}
int BirdGame::gap_(int opening){
  int half=opening/2;
  int lo=cfg::Hud+half+7, hi=cfg::Ground-(opening-half)-7;
  int candidate=prevGap_+int(random_()%43)-21;
  prevGap_=std::max(lo,std::min(hi,candidate));
  return prevGap_;
}
void BirdGame::ready(){
  state=State::Ready;birdY=69;velocity=0;score=0;flash=0;deadTime=0;prevGap_=69;scroll=0;elapsed=0;
  for(auto &o:pipes)o=BirdPipe{};
}
void BirdGame::nextBiome(){biome=(biome+1)%2;ready();}
void BirdGame::spawn_(float x){
  int opening=currentOpening();
  for(auto &o:pipes)if(!o.active){o={x,gap_(opening),true,false,opening};return;}
}
void BirdGame::start(){ready();state=State::Playing;velocity=-145;spawn_(210);}
void BirdGame::flap(){if(state==State::Playing)velocity=-145;}
void BirdGame::die_(){
  if(state!=State::Playing)return;
  state=State::Dying;deadTime=0;
  if(score>best[biome]){best[biome]=score;recordDirty_=true;recordSlot_=biome;}
}
bool BirdGame::takeRecord(uint8_t &slot,uint32_t &value){
  if(!recordDirty_)return false;
  recordDirty_=false;slot=recordSlot_;value=best[slot];return true;
}
void BirdGame::update(float dt){
  if(dt<=0)return;
  dt=std::min(dt,.050f);elapsed+=dt;
  if(state==State::Playing)scroll+=currentSpeed()*dt;
  flash=std::max(0.0f,flash-dt);
  if(state==State::Ready){birdY=69+2.4f*std::sin(elapsed*3.2f);return;}
  if(state==State::Dying){deadTime+=dt;birdY=std::min(float(cfg::Ground-7),birdY+25*dt);
    if(deadTime>=.32f)state=State::GameOver;
    return;
  }
  if(state!=State::Playing)return;
  velocity=std::min(180.0f,velocity+390*dt);birdY+=velocity*dt;
  float l=55-13*.5f+1,r=55+13*.5f-1,t=birdY-11*.5f+1,b=birdY+11*.5f-1;
  if(t<=cfg::Hud||b>=cfg::Ground){die_();return;}
  const float speed=currentSpeed();
  float furthest=-10000; bool any=false;
  for(auto &o:pipes){
    if(!o.active)continue;
    o.x-=speed*dt;
    if(o.x+level().width < -2){o.active=false;continue;}
    any=true;furthest=std::max(furthest,o.x);
    int opening=o.opening>0?o.opening:level().gapOrHeight;
    int top=o.gapY-opening/2,bottom=top+opening;
    if(r>o.x&&l<o.x+level().width&&(t<top||b>bottom)){die_();return;}
    if(!o.scored&&o.x+level().width<l){o.scored=true;score++;flash=.38f;}
  }
  if(!any)spawn_(cfg::W+4);
  else if(furthest<cfg::W-level().spacing)spawn_(furthest+level().spacing);
}
#ifdef ARCADE_NATIVE_TEST
void BirdGame::injectPipe(float x,int y,int slot,int opening){
  if(slot>=0&&slot<MaxBirdPipes)
    pipes[slot]={x,y,true,false,opening>0?opening:currentOpening()};
}
void BirdGame::setBird(float y,float v){birdY=y;velocity=v;}
#endif
}
