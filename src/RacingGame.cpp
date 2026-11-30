#include "RacingGame.h"
#include <algorithm>
#include <cmath>

namespace game {
uint32_t RacingGame::random_(){
 uint32_t x=rng_;x^=x<<13;x^=x>>17;x^=x<<5;
 return rng_=x?x:0xDA175EEDu;
}
void RacingGame::seed(uint32_t value){rng_=value?value:0xDA175EEDu;}
void RacingGame::ready(){
 state=State::Ready;lane=1;score=passed=0;elapsed=travel=flash=0;
 spawnCountdown_=1.0f;recordDirty_=false;
 for(auto& car:cars)car=TrafficCar{};
}
void RacingGame::start(){ready();state=State::Playing;}
void RacingGame::steer(int direction){
 if(state!=State::Playing)return;
 if(direction<0&&lane>0)--lane;
 else if(direction>0&&lane+1<LaneCount)++lane;
}
float RacingGame::roadSpeed() const{
 return 60.0f+std::min(85.0f,float(score)*0.070f);
}
void RacingGame::spawn_(){
 for(auto& car:cars)if(!car.active){
  bool occupied[LaneCount]={};
  for(const auto& other:cars)
   if(other.active&&other.y<47&&other.y>-30)occupied[other.lane]=true;
  const uint8_t firstLane=uint8_t(random_()%LaneCount);
  for(uint8_t offset=0;offset<LaneCount;++offset){
   const uint8_t newLane=uint8_t((firstLane+offset)%LaneCount);
   if(!occupied[newLane]){
    car={-CarHeight-1.0f,newLane,uint8_t(random_()%5),true};
    return;
   }
  }
  return;
 }
}
void RacingGame::crash_(){
 if(state!=State::Playing)return;
 state=State::GameOver;flash=.4f;
 if(score>best){best=score;recordDirty_=true;}
}
void RacingGame::update(float dt){
 if(dt<=0)return;
 dt=std::min(dt,.10f);
 elapsed+=dt;flash=std::max(0.0f,flash-dt);
 if(state!=State::Playing)return;
 const float speed=roadSpeed();
 travel+=speed*.55f*dt;
 score=uint32_t(travel)+passed*25;
 spawnCountdown_-=dt;
 if(spawnCountdown_<=0){
  spawn_();
  spawnCountdown_+=std::max(.67f,1.37f-float(score)*.00036f);
 }
 for(auto& car:cars){
  if(!car.active)continue;
  const float prevY=car.y;
  car.y+=speed*dt;
  // Swept vertical overlap avoids tunnelling if frame rate drops.
  if(car.lane==lane && prevY< PlayerTop+CarHeight && car.y+CarHeight>=PlayerTop){
   crash_();return;
  }
  if(car.y>240){car.active=false;++passed;score=uint32_t(travel)+passed*25;}
 }
}
bool RacingGame::takeRecord(uint32_t& value){
 if(!recordDirty_)return false;
 recordDirty_=false;value=best;return true;
}
#ifdef ARCADE_NATIVE_TEST
void RacingGame::testAddCar(uint8_t inLane,float y){
 for(auto& car:cars)if(!car.active){car={y,uint8_t(inLane%LaneCount),0,true};return;}
}
#endif
}
