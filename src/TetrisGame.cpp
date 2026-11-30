#include "TetrisGame.h"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace game {
namespace {
// Canonical row-major 4x4 masks: I O T S Z J L. Rotate clockwise about 4x4 grid.
constexpr uint16_t SpawnMasks[TetrisGame::Kinds]={
 0x00F0,0x0660,0x0720,0x0360,0x0630,0x0710,0x0740
};
}
uint16_t TetrisGame::shape(uint8_t kind,uint8_t rotation){
 if(kind>=Kinds)return 0;
 uint16_t mask=SpawnMasks[kind];
 if(kind==1)return mask; // O is unchanged by rotation
 for(unsigned r=0;r<(rotation&3);++r){
  uint16_t changed=0;
  for(int y=0;y<4;y++)for(int x=0;x<4;x++)
   if(mask&(uint16_t(1)<<(y*4+x)))changed |= uint16_t(1)<<(x*4+(3-y));
  mask=changed;
 }
 return mask;
}
bool TetrisGame::part(uint8_t kind,uint8_t rotation,int x,int y){
 return x>=0&&x<4&&y>=0&&y<4 && (shape(kind,rotation)&(uint16_t(1)<<(y*4+x)))!=0;
}
uint32_t TetrisGame::random_(){
 uint32_t x=rng_;x^=x<<13;x^=x>>17;x^=x<<5;
 return rng_=x?x:0xA4B3C2D1u;
}
void TetrisGame::seed(uint32_t value){rng_=value?value:0xA4B3C2D1u;bagPosition_=Kinds;}
uint8_t TetrisGame::draw_(){
 if(bagPosition_==Kinds){
  for(uint8_t i=0;i<Kinds;i++)bag_[i]=i;
  for(int i=Kinds-1;i>0;--i){int j=int(random_()%uint32_t(i+1));std::swap(bag_[i],bag_[j]);}
  bagPosition_=0;
 }
 return bag_[bagPosition_++];
}
void TetrisGame::ready(){
 std::memset(cells,0,sizeof(cells));
 state=State::Ready;score=lines=0;elapsed=flash=fallAccum_=0;
 falling={draw_(),0,3,-1};nextKind=draw_();
 recordDirty_=false;
}
void TetrisGame::start(){ready();state=State::Playing;if(!fits_(falling.x,falling.y,0))finish_();}
uint8_t TetrisGame::level()const{return uint8_t(std::min<uint32_t>(20,1+lines/10));}
float TetrisGame::fallSeconds()const{return std::max(.105f,.78f*std::pow(.81f,float(level()-1)));}
bool TetrisGame::fits_(int px,int py,uint8_t rotation)const{
 const uint16_t mask=shape(falling.kind,rotation);
 for(int y=0;y<4;y++)for(int x=0;x<4;x++)if(mask&(uint16_t(1)<<(y*4+x))){
  int gx=px+x,gy=py+y;
  if(gx<0||gx>=Columns||gy>=Rows)return false;
  if(gy>=0 && cells[gy][gx])return false;
 }
 return true;
}
void TetrisGame::spawn_(){
 falling={nextKind,0,3,-1};nextKind=draw_();fallAccum_=0;
 if(!fits_(falling.x,falling.y,0))finish_();
}
void TetrisGame::finish_(){
 state=State::GameOver;
 if(score>best){best=score;recordDirty_=true;}
}
bool TetrisGame::left(){
 if(state!=State::Playing||!fits_(falling.x-1,falling.y,falling.rotation))return false;
 --falling.x;return true;
}
bool TetrisGame::right(){
 if(state!=State::Playing||!fits_(falling.x+1,falling.y,falling.rotation))return false;
 ++falling.x;return true;
}
bool TetrisGame::rotate(){
 if(state!=State::Playing)return false;
 uint8_t next=uint8_t((falling.rotation+1)&3);
 // Simple deterministic wall kicks handle piece rotation at left/right edges.
 for(int dx : {0,-1,1,-2,2})for(int dy : {0,-1,-2})
  if(fits_(falling.x+dx,falling.y+dy,next)){
   falling.x=int8_t(falling.x+dx);falling.y=int8_t(falling.y+dy);
   falling.rotation=next;return true;
  }
 return false;
}
void TetrisGame::lock_(){
 if(state!=State::Playing)return;
 uint16_t mask=shape(falling.kind,falling.rotation);
 bool above=false;
 for(int y=0;y<4;y++)for(int x=0;x<4;x++)if(mask&(uint16_t(1)<<(y*4+x))){
  int gx=falling.x+x,gy=falling.y+y;
  if(gy<0)above=true;
  else if(gx>=0&&gx<Columns&&gy<Rows)cells[gy][gx]=uint8_t(falling.kind+1);
 }
 if(above){finish_();return;}
 int removed=0;
 for(int y=Rows-1;y>=0;--y){
  bool full=true;
  for(int x=0;x<Columns;x++)if(!cells[y][x]){full=false;break;}
  if(!full)continue;
  ++removed;
  for(int aboveY=y;aboveY>0;--aboveY)
   std::memcpy(cells[aboveY],cells[aboveY-1],Columns);
  std::memset(cells[0],0,Columns);
  ++y; // examine the shifted-down row too
 }
 if(removed){
  static constexpr uint16_t Points[5]={0,100,300,500,800};
  score+=uint32_t(Points[removed])*level();
  lines+=uint32_t(removed);flash=.18f;
 }
 spawn_();
}
bool TetrisGame::stepDown_(bool scoreSoftDrop){
 if(state!=State::Playing)return false;
 if(fits_(falling.x,falling.y+1,falling.rotation)){
  ++falling.y;
  if(scoreSoftDrop)++score;
  return true;
 }
 lock_();return false;
}
bool TetrisGame::softDrop(){return stepDown_(true);}
int TetrisGame::ghostY()const{
 int y=falling.y;
 while(fits_(falling.x,y+1,falling.rotation))++y;
 return y;
}
void TetrisGame::update(float dt){
 if(dt<=0)return;
 dt=std::min(dt,.1f);elapsed+=dt;flash=std::max(0.0f,flash-dt);
 if(state!=State::Playing)return;
 fallAccum_+=dt;
 if(fallAccum_>=fallSeconds()){
  fallAccum_=0;stepDown_(false);
 }
}
bool TetrisGame::takeRecord(uint32_t& value){
 if(!recordDirty_)return false;
 recordDirty_=false;value=best;return true;
}
}
