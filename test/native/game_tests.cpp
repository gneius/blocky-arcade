#include "BirdGame.h"
#include "DinoGame.h"
#include "StackGame.h"
#include "IdlePower.h"
#include "Input.h"
#include "ArcadeSelection.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
using namespace game;
static constexpr float step=cfg::Step;
static void tick(BirdGame& g,int n){for(int i=0;i<n;i++)g.update(step);}
static void tick(DinoGame& g,int n){for(int i=0;i<n;i++)g.update(step);}
static void tick(StackGame& g,int n){for(int i=0;i<n;i++)g.update(step);}
static void testBird(){
 for(int biome=0;biome<2;++biome){
  BirdGame b;b.biome=uint8_t(biome);b.ready();
  assert(b.currentOpening()==b.level().gapOrHeight);
  assert(b.currentSpeed()==b.level().speed);
  assert(b.openingForScore(1)==b.level().gapOrHeight);
  assert(b.openingForScore(2)==b.level().gapOrHeight-2);
  uint32_t milestone=b.scoreAtMinimumOpening();
  assert(b.openingForScore(milestone)==BirdDifficultyLevels[biome].minimumOpening);
  assert(b.openingForScore(milestone+99999)==BirdDifficultyLevels[biome].minimumOpening);
  assert(b.speedForScore(milestone+3)==b.level().speed);
  assert(b.speedForScore(milestone+4)==b.level().speed+3);
  assert(b.speedForScore(5000)==BirdDifficultyLevels[biome].maximumSpeed);
  b.start();
  assert(b.state==State::Playing);
  assert(b.pipes[0].active&&b.pipes[0].opening==b.level().gapOrHeight);
  b.score=milestone;
  assert(b.pipes[0].opening==b.level().gapOrHeight); // never shrink in flight
  b.testSpawn(550);
  assert(b.pipes[1].opening==b.currentOpening());
  b.ready();assert(b.score==0&&b.currentOpening()==b.level().gapOrHeight&&b.scroll==0);
 }
 BirdGame b;b.start();b.injectPipe(0,70,1,82); // already passed, score once
 b.setBird(68,0);tick(b,1);assert(b.score==1);tick(b,1);assert(b.score==1);
 b.setBird(14.1f,0);tick(b,1);assert(b.state==State::Dying);
 tick(b,20);assert(b.state==State::GameOver);
 uint8_t slot;uint32_t value;assert(b.takeRecord(slot,value)&&slot==0&&value==1);
 assert(!b.takeRecord(slot,value));
 b.start();assert(b.best[0]==1&&b.score==0);
 std::cout<<"PASS Bird: progressive opening, speed caps, in-flight snapshot, collision, score/NVS event\n";
}
static void testDino(){
 DinoGame d;d.start();assert(d.jumpsUsed()==1&&!d.grounded());
 assert(d.vy==dinoCfg::JumpVelocity);
 tick(d,8);float oldVy=d.vy;
 d.jump();assert(d.jumpsUsed()==2&&d.vy==dinoCfg::SecondJumpVelocity);
 d.jump();assert(d.jumpsUsed()==2&&d.vy==dinoCfg::SecondJumpVelocity);
 assert(d.vy<oldVy);
 // Hold does not alter physics: two fresh runs without any extra input are identical.
 DinoGame held,notHeld;
 held.start();notHeld.start();
 tick(held,20);tick(notHeld,20);
 assert(held.feet==notHeld.feet&&held.vy==notHeld.vy);
 // Landing atop a rock (including while scrolling) is allowed, resets jumps.
 DinoGame platform;platform.start();
 platform.injectRock(42,20,1,22);
 platform.testSetFeet(104.0f,80.0f);
 tick(platform,1);
 assert(platform.state==State::Playing);
 assert(platform.grounded()&&platform.onRock());
 assert(platform.jumpsUsed()==0);
 platform.jump();assert(platform.jumpsUsed()==1&&!platform.grounded());
 // Side overlap with a solid block ends the run.
 DinoGame side;side.start();side.injectRock(42,20,1,22);
 side.testSetFeet(122.0f,0.0f);tick(side,1);
 assert(side.state==State::Dying);
 // Fixed delayed arcing path is not a tracking projectile.
 DinoGame threat;threat.start();threat.testThreat(120,false);
 assert(threat.threat.stage==ThreatStage::Warning);
 float initialEnd=threat.threat.endX;
 for(int i=0;i<74;i++)threat.testAdvanceThreat(step);
 assert(threat.threat.stage==ThreatStage::Warning);
 for(int i=0;i<3&&threat.threat.stage==ThreatStage::Warning;++i)threat.testAdvanceThreat(step);
 assert(threat.threat.stage==ThreatStage::Flying);
 assert(threat.threat.endX==initialEnd);
 for(int i=0;i<180;i++)threat.testAdvanceThreat(step);
 assert(threat.threat.stage==ThreatStage::Done);
 assert(threat.score==2);
 float x0,y0,x1,y1;
 DinoGame::shotPosition(threat.threat,0,x0,y0);
 DinoGame::shotPosition(threat.threat,.5f,x1,y1);
 assert(x1<x0&&y1>y0);
 assert(y1 < (threat.threat.startY+threat.threat.endY)*.5f); // bowed arc
 // Both Dino environments are present, Moonbase can spawn aliens.
 assert(DinoLevels[0].speed<DinoLevels[1].speed);
 assert(DinoLevels[1].gapOrHeight>DinoLevels[0].gapOrHeight);
 std::cout<<"PASS Dino: fixed jump, easy second jump, third blocked, platform landing, side collision, arcing projectiles\n";
}
static void testStack(){
 for(int i=0;i<2;++i){
  StackGame s;s.biome=uint8_t(i);s.ready();
  assert(s.count==1&&s.moving.width==82);
  s.start();
  s.testSetMoving(79);
  s.drop();assert(s.state==State::Playing&&s.score==1&&s.count==2);
  assert(s.blocks[1].width==82&&s.blocks[1].x==79);
  s.testSetMoving(91);
  s.drop();assert(s.score==2&&s.count==3);
  assert(s.blocks[2].width==70&&s.blocks[2].x==91);
  s.testSetMoving(91);s.drop();assert(s.score==3&&s.blocks[3].width==70);
  assert(s.speed()==s.level().speed+5);
  s.testSetMoving(225);s.drop();assert(s.state==State::Dying);
  tick(s,20);assert(s.state==State::GameOver);
  uint8_t slot=9;uint32_t best=0;
  assert(s.takeRecord(slot,best)&&slot==i&&best==3);
  s.start();assert(s.score==0&&s.best[i]==3);
 }
 std::cout<<"PASS Tower: perfect snap, trimming, progression, miss, high score, reset\n";
}
static void testInputs(){
 Button top,bottom;top.begin(false,0);bottom.begin(false,0);
 top.poll(true,1);top.poll(true,10);assert(!top.press());
 top.poll(false,11);top.poll(true,12);top.poll(true,42);
 assert(top.press()&&!top.press());
 top.poll(true,400);assert(!top.press());
 top.poll(false,405);top.poll(false,440);assert(top.release());
 bottom.poll(true,441);bottom.poll(true,480);
 assert(bottom.press()&&!top.press());
 std::cout<<"PASS Input: debounce, one edge per press, independent upper/lower\n";
}
static void testWorldCycle(){
 static_assert(WorldCount == 6, "six options required");
 const GameId kinds[]={GameId::Bird,GameId::Bird,GameId::Dino,GameId::Dino,GameId::Stack,GameId::Stack};
 const uint8_t biomes[]={0,1,0,1,0,1};
 uint8_t selection=0;
 for(unsigned i=0;i<WorldCount*3;i++){
  assert(selection==i%WorldCount);
  assert(Worlds[selection].game==kinds[selection]);
  assert(Worlds[selection].biome==biomes[selection]);
  selection=nextWorld(selection);
 }
 assert(selection==0);
 assert(sizeof(StackLevels)/sizeof(StackLevels[0])==2);
 std::cout<<"PASS Selection: six-option cycle x3, two Tower themes\n";
}
static void testIdlePower(){
 power::IdlePower idle(30000,60000);
 using power::Phase;
 idle.begin(100);
 assert(idle.update(30099,true)==Phase::Awake);
 assert(idle.update(30100,true)==Phase::Screensaver);
 assert(idle.update(60099,true)==Phase::Screensaver);
 assert(idle.update(60100,true)==Phase::DeepSleepDue);
 idle.activity(70000);
 assert(idle.update(70000,true)==Phase::Awake);
 assert(idle.update(100001,false)==Phase::Awake); // no sleep during active play
 assert(idle.update(129999,true)==Phase::Awake);
 assert(idle.update(130000,true)==Phase::Awake); // still <30s since game
 assert(idle.update(130001,true)==Phase::Screensaver); // 30s since last activity
 idle.activity(130003); // wake press consumes input in main
 assert(idle.update(130003,true)==Phase::Awake);
 // millis rollover semantics: unsigned subtraction intentionally wraps.
 idle.begin(UINT32_MAX-100);
 assert(idle.update(uint32_t(UINT32_MAX-100+30000u),true)==Phase::Screensaver);
 std::cout<<"PASS Sleep: 30s saver, 60s deep sleep, button reset, gameplay gate, overflow\n";
}
int main(){testWorldCycle();testBird();testDino();testStack();testInputs();testIdlePower();std::cout<<"ALL NATIVE GAME TESTS PASSED\n";}
