#include "ShooterGame.h"
#include <algorithm>
#include <cmath>
namespace game {
uint32_t ShooterGame::random_(){
 uint32_t x=rng_;x^=x<<13;x^=x>>17;x^=x<<5;
 return rng_=x?x:0x857C45D3u;
}
void ShooterGame::seed(uint32_t value){rng_=value?value:0x857C45D3u;}
void ShooterGame::startWave_(){
 formationX=18;formationY=39;formationDirection=1;
 for(auto& row:enemies)for(bool& alive:row)alive=true;
 for(auto& shot:enemyShots)shot.active=false;
 enemyFireTimer_=0.9f;
}
void ShooterGame::ready(){
 state=State::Ready;playerX=67;elapsed=flash=invulnerable=0;
 score=0;wave=1;lives=3;fireTimer_=0;
 for(auto& shot:playerShots)shot.active=false;
 startWave_();recordDirty_=false;
}
void ShooterGame::start(){ready();state=State::Playing;fireTimer_=.13f;}
void ShooterGame::move(int direction){
 if(state!=State::Playing||direction==0)return;
 playerX=std::max(10.0f,std::min(float(Width-10),playerX+(direction<0?-5.0f:5.0f)));
}
int ShooterGame::aliveCount() const{
 int count=0;for(const auto& row:enemies)for(bool alive:row)if(alive)++count;
 return count;
}
void ShooterGame::fire_(){
 for(auto& shot:playerShots)if(!shot.active){shot={playerX,float(PlayerShotY),true};return;}
}
void ShooterGame::enemyFire_(){
 // Choose a still-living alien and fire vertically downward, never homing.
 const int alive=aliveCount();if(!alive)return;
 int target=int(random_()%uint32_t(alive));
 for(int row=EnemyRows-1;row>=0;--row)for(int col=0;col<EnemyCols;++col){
  if(!enemies[row][col])continue;
  if(target--!=0)continue;
  for(auto& shot:enemyShots)if(!shot.active){
   shot={enemyX(col)+6.0f,enemyY(row)+11.0f,true};return;
  }
  return;
 }
}
void ShooterGame::finish_(){
 state=State::GameOver;
 if(score>best){best=score;recordDirty_=true;}
}
void ShooterGame::hit_(){
 if(invulnerable>0||state!=State::Playing)return;
 flash=.3f;invulnerable=1.25f;
 if(lives>0)--lives;
 if(lives==0)finish_();
}
void ShooterGame::update(float dt){
 if(dt<=0)return;
 dt=std::min(dt,.1f);
 elapsed+=dt;flash=std::max(0.0f,flash-dt);
 if(state!=State::Playing)return;
 invulnerable=std::max(0.0f,invulnerable-dt);
 // The ship auto-fires; its only controllable axis is horizontal.
 fireTimer_-=dt;
 if(fireTimer_<=0){fire_();fireTimer_+=std::max(.16f,.29f-float(wave-1)*.008f);}
 // Alien ranks move left/right, descending a little after each wall bounce.
 const float velocity=19.0f+std::min(30.0f,float(wave-1)*3.8f);
 formationX+=formationDirection*velocity*dt;
 float left=1000,right=-1000;
 for(int row=0;row<EnemyRows;row++)for(int col=0;col<EnemyCols;col++)if(enemies[row][col]){
  left=std::min(left,enemyX(col));right=std::max(right,enemyX(col)+13.0f);
 }
 if(right>=Width-7&&formationDirection>0){formationX-=(right-(Width-7));formationDirection=-1;formationY+=8;}
 if(left<=7&&formationDirection<0){formationX+=(7-left);formationDirection=1;formationY+=8;}
 for(int row=0;row<EnemyRows;row++)for(int col=0;col<EnemyCols;col++)
  if(enemies[row][col]&&enemyY(row)+12>=PlayerY-22){finish_();return;}
 // Player bullets climb into the alien formation.
 for(auto& shot:playerShots){
  if(!shot.active)continue;
  shot.y-=188.0f*dt;
  if(shot.y<29){shot.active=false;continue;}
  bool hit=false;
  for(int row=0;row<EnemyRows&&!hit;row++)for(int col=0;col<EnemyCols;col++){
   if(!enemies[row][col])continue;
   if(shot.x>=enemyX(col)-1&&shot.x<=enemyX(col)+14&&
      shot.y>=enemyY(row)-3&&shot.y<=enemyY(row)+12){
    enemies[row][col]=false;shot.active=false;
    score+=uint32_t(row+1)*10*wave;
    if(score>best){best=score;recordDirty_=true;}
    flash=.08f;hit=true;break;
   }
  }
 }
 if(aliveCount()==0){
  ++wave;
  if(wave==0)wave=1; // avoid 8-bit rollover after long marathon
  startWave_();
  for(auto& shot:playerShots)shot.active=false;
  return;
 }
 enemyFireTimer_-=dt;
 if(enemyFireTimer_<=0){
  enemyFire_();enemyFireTimer_+=std::max(.40f,1.18f-float(wave-1)*.045f);
 }
 for(auto& shot:enemyShots){
  if(!shot.active)continue;
  shot.y+=(66.0f+std::min(36.0f,float(wave)*2.5f))*dt;
  if(shot.y>Height-10){shot.active=false;continue;}
  if(invulnerable<=0&&std::fabs(shot.x-playerX)<8&&shot.y>=PlayerY-12&&shot.y<=PlayerY+8){
   shot.active=false;hit_();
  }
 }
}
bool ShooterGame::takeRecord(uint32_t& bestValue){
 if(!recordDirty_)return false;
 recordDirty_=false;bestValue=best;return true;
}
} // namespace game
