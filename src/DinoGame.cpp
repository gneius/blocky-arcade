#include "DinoGame.h"
#include <algorithm>
#include <cmath>
namespace game {
const LevelInfo DinoLevels[2] = {
  {"FOSSIL BADLANDS", "BADLAND", 49.0f, 17, 15, 120},
  {"MOONBASE SIEGE", "MOONBASE", 66.0f, 20, 20, 106},
};
uint32_t DinoGame::random_() {
  rng_^=rng_<<13; rng_^=rng_>>17; rng_^=rng_<<5; return rng_;
}
void DinoGame::ready() {
  state=State::Ready; feet=cfg::Ground; vy=0; scroll=0; elapsed=0;
  score=0;flash=0;deadTime=0;
  for(auto& r:rocks) r=Rock{};
  threat=Threat{}; dangerCountdown=biome==0?8.0f:7.0f;
  jumpsUsed_=0; grounded_=true; onRock_=false;
}
void DinoGame::start() {
  ready(); state=State::Playing;
  jumpsUsed_=1; grounded_=false; vy=dinoCfg::JumpVelocity;
  spawnRock_(218.0f);
}
void DinoGame::jump() {
  if(state!=State::Playing)return;
  if(grounded_||jumpsUsed_==0) {
    jumpsUsed_=1;grounded_=false;onRock_=false;vy=dinoCfg::JumpVelocity;
  } else if(jumpsUsed_==1) {
    // One additional midair press at ANY time until landing. No hold boost.
    jumpsUsed_=2;vy=dinoCfg::SecondJumpVelocity;
  }
}
void DinoGame::spawnRock_(float x) {
  for(auto& r:rocks) if(!r.active) {
    const int height=std::max(13,std::min(23,level().gapOrHeight+int(random_()%5)-2));
    const int width=std::max(15,std::min(23,level().width+int(random_()%5)-2));
    r=Rock{x,height,width,true,false}; return;
  }
}
void DinoGame::die_() {
  if(state!=State::Playing)return;
  state=State::Dying;deadTime=0;
  if(score>best[biome]){best[biome]=score;recordDirty_=true;recordSlot_=biome;}
}
bool DinoGame::takeRecord(uint8_t& id,uint32_t& value) {
  if(!recordDirty_)return false;
  recordDirty_=false;
  id=recordSlot_;value=best[id];return true;
}
void DinoGame::shotPosition(const Threat& t,float u,float& x,float& y) {
  u=std::max(0.0f,std::min(1.0f,u));
  x=t.startX+(t.endX-t.startX)*u;
  y=t.startY+(t.endY-t.startY)*u-13.0f*std::sin(3.14159265f*u);
}
void DinoGame::createThreat_() {
  bool alien=biome==1&&(random_()%100)<65;
  threat=Threat{};
  threat.type=alien?ThreatType::Alien:ThreatType::Meteor;
  threat.stage=ThreatStage::Warning;
  threat.startX=alien?218.0f:224.0f;
  threat.startY=alien?32.0f:21.0f;
  threat.endX=8.0f+float(random_()%112);
  threat.endY=cfg::Ground-7.0f;
  threat.duration=alien?2.55f:2.85f;
  threat.warningDuration=1.25f;
  threat.x=threat.startX; threat.y=threat.startY;
}
void DinoGame::updateThreat_(float dt) {
  if(threat.stage!=ThreatStage::Warning&&threat.stage!=ThreatStage::Flying)return;
  threat.clock+=dt;
  if(threat.stage==ThreatStage::Warning) {
    if(threat.clock>=threat.warningDuration){threat.stage=ThreatStage::Flying;threat.clock=0;}
    return;
  }
  threat.progress=std::min(1.0f,threat.clock/threat.duration);
  shotPosition(threat,threat.progress,threat.x,threat.y);
  float halfW=threat.type==ThreatType::Alien?7.0f:5.0f;
  float halfH=threat.type==ThreatType::Alien?3.0f:5.0f;
  if(threat.x+halfW>dinoCfg::HitLeft && threat.x-halfW<dinoCfg::HitRight &&
     threat.y+halfH>feet-dinoCfg::HitHeight && threat.y-halfH<feet-1) {
    die_();return;
  }
  if(threat.progress>=1.0f){
    threat.stage=ThreatStage::Done;
    if(!threat.scored){score+=2;flash=.4f;threat.scored=true;}
  }
}
void DinoGame::update(float dt) {
  if(dt<=0)return;
  dt=std::min(dt,.05f);
  elapsed+=dt;flash=std::max(0.0f,flash-dt);
  if(state==State::Ready)return;
  if(state==State::Dying){deadTime+=dt;if(deadTime>=.32f)state=State::GameOver;return;}
  if(state!=State::Playing)return;
  scroll+=level().speed*dt;
  const float previousFeet=feet;
  const bool wasGrounded=grounded_;
  grounded_=false;onRock_=false;
  vy=std::min(dinoCfg::TerminalVelocity,vy+dinoCfg::Gravity*dt);
  feet+=vy*dt;
  float ceiling=cfg::Hud+2.0f+dinoCfg::SpriteHeight;
  if(feet<ceiling){feet=ceiling;vy=std::max(0.0f,vy);}
  float farthest=-10000.0f;bool any=false;
  float landedTop=10000.0f;
  for(auto& r:rocks){
    if(!r.active)continue;
    r.x-=level().speed*dt;
    if(r.x+r.width<-2){r.active=false;continue;}
    any=true;farthest=std::max(farthest,r.x);
    const float rockTop=float(cfg::Ground-r.height);
    const bool overlap=dinoCfg::HitRight>r.x+1 && dinoCfg::HitLeft<r.x+r.width-1;
    if(overlap){
      const bool fromAbove=previousFeet<=rockTop+1.5f;
      const bool crossingDown=vy>=0&&feet>=rockTop-.5f;
      if(fromAbove&&crossingDown)landedTop=std::min(landedTop,rockTop);
      else if(feet>rockTop+1.5f&&feet-dinoCfg::HitHeight<cfg::Ground-1){die_();return;}
    }
    if(!r.scored&&r.x+r.width<dinoCfg::HitLeft){r.scored=true;++score;flash=.35f;}
  }
  if(landedTop<10000.0f){feet=landedTop;vy=0;grounded_=true;onRock_=true;jumpsUsed_=0;}
  else if(feet>=cfg::Ground){feet=cfg::Ground;vy=0;grounded_=true;jumpsUsed_=0;}
  if(wasGrounded&&!grounded_&&previousFeet<cfg::Ground-1&&jumpsUsed_==0)
    jumpsUsed_=1; // walking off a rock leaves only the air recovery jump
  if(!any)spawnRock_(cfg::W+5);
  else if(farthest<cfg::W-level().spacing)spawnRock_(farthest+level().spacing);
  dangerCountdown-=dt;
  if(dangerCountdown<=0&&(threat.stage==ThreatStage::Idle||threat.stage==ThreatStage::Done)){
    bool nearby=false;
    for(const auto& r:rocks)if(r.active&&r.x<133&&r.x+r.width>10)nearby=true;
    if(nearby)dangerCountdown=.38f;
    else{createThreat_();dangerCountdown=(biome==0?8.5f:7.0f)+float(random_()%350)*.01f;}
  }
  updateThreat_(dt);
}
#ifdef ARCADE_NATIVE_TEST
void DinoGame::injectRock(float x,int h,int slot,int w){
  if(slot<0||slot>=MaxRocks)return;
  rocks[slot]=Rock{x,h,w,true,false};
}
void DinoGame::testThreat(float endX,bool alien){
  createThreat_();threat.endX=endX;threat.type=alien?ThreatType::Alien:ThreatType::Meteor;
  threat.startX=alien?218:224;threat.startY=alien?32:21;
  threat.x=threat.startX;threat.y=threat.startY;
}
#endif
}
