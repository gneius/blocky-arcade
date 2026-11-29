#include "StackGame.h"
#include <algorithm>
#include <cmath>
namespace game {
const StackLevel StackLevels[2]={
 {"CLOCKWORK FOUNDRY","FOUNDRY",58,140},
 {"SOLAR TEMPLE","SOLAR",64,148},
};
void StackGame::ready(){
 state=State::Ready;elapsed=0;deadTime=0;flash=0;scroll=0;score=0;
 count=1;blocks[0]={79,82};moving={8,82};direction=1;
}
void StackGame::start(){ready();state=State::Playing;}
float StackGame::speed()const{return std::min(level().maxSpeed,level().speed+float(score/3)*5.0f);}
void StackGame::move_(float dt){
 moving.x+=float(direction)*speed()*dt;
 if(moving.x<7){moving.x=7;direction=1;}
 if(moving.x+moving.width>233){moving.x=233-moving.width;direction=-1;}
}
void StackGame::die_(){
 if(state!=State::Playing)return;
  state=State::Dying;deadTime=0;
 if(score>best[biome]){best[biome]=score;recordDirty_=true;recordSlot_=biome;}
}
bool StackGame::takeRecord(uint8_t& id,uint32_t& val){
 if(!recordDirty_)return false;
  recordDirty_=false;id=recordSlot_;val=best[id];return true;
}
void StackGame::drop(){
 if(state!=State::Playing)return;
 const StackBlock& base=blocks[count-1];
 float x=std::max(base.x,moving.x);
 float right=std::min(base.x+base.width,moving.x+moving.width);
 float width=right-x;
 if(std::fabs(base.x-moving.x)<=2.5f){x=base.x;width=base.width;}
 if(width<7||count>=MaxStackBlocks){die_();return;}
 blocks[count++]={x,width};++score;flash=.4f;
 bool fromRight=score%2==1;
 moving={fromRight?233-width:7,width};
 direction=fromRight?-1:1;
}
void StackGame::update(float dt){
 if(dt<=0)return;
  dt=std::min(dt,.05f);elapsed+=dt;
 flash=std::max(0.0f,flash-dt);
 if(state==State::Ready){move_(dt*.55f);return;}
 if(state==State::Dying){deadTime+=dt;if(deadTime>=.32f)state=State::GameOver;return;}
 if(state==State::Playing){scroll+=speed()*dt;move_(dt);}
}
}
