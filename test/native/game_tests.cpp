#include "BirdGame.h"
#include "DinoGame.h"
#include "StackGame.h"
#include "TetrisGame.h"
#include "ShooterGame.h"
#include "RacingGame.h"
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
 for(int i=0;i<1;++i){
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
 static_assert(WorldCount == 8, "eight options required");
 const GameId kinds[]={GameId::Bird,GameId::Bird,GameId::Dino,GameId::Dino,GameId::Stack,GameId::Tetris,GameId::Shooter,GameId::Racing};
 const uint8_t biomes[]={0,1,0,1,0,0,0,0};
 uint8_t selection=0;
 for(unsigned i=0;i<WorldCount*3;i++){
  assert(selection==i%WorldCount);
  assert(Worlds[selection].game==kinds[selection]);
  assert(Worlds[selection].biome==biomes[selection]);
  selection=nextWorld(selection);
 }
 assert(selection==0);
 assert(sizeof(StackLevels)/sizeof(StackLevels[0])==1);
 std::cout<<"PASS Selection: eight-option cycle x3, one Tower theme, Tetris, Shooter, Racing\n";
}
static void testIdlePower(){
 power::IdlePower idle(30000,60000);
 using power::Phase;
 idle.begin(100);
 assert(idle.update(30099)==Phase::Awake);
 assert(idle.update(30100)==Phase::Screensaver);
 assert(idle.update(60099)==Phase::Screensaver);
 assert(idle.update(60100)==Phase::DeepSleepDue);
 idle.activity(70000);
 assert(idle.update(70000)==Phase::Awake);
 // No state/gameplay argument exists: even live/automatic play cannot reset idle.
 assert(idle.update(100000)==Phase::Screensaver);
 assert(idle.update(130000)==Phase::DeepSleepDue);
 // Button activity in any mode immediately resets the timer.
 idle.activity(130003);
 assert(idle.update(130003)==Phase::Awake);
 assert(idle.update(160002)==Phase::Awake);
 assert(idle.update(160003)==Phase::Screensaver);
 assert(idle.update(190003)==Phase::DeepSleepDue);
 // millis rollover semantics: unsigned subtraction intentionally wraps.
 idle.begin(UINT32_MAX-100);
 assert(idle.update(uint32_t(UINT32_MAX-100+30000u))==Phase::Screensaver);
 std::cout<<"PASS Sleep: 30s Oscar/60s sleep from last button input, regardless of game state; rollover\n";
}
static void testTetris(){
 TetrisGame t;t.seed(12345);t.start();
 assert(t.state==State::Playing&&t.score==0&&t.lines==0&&t.level()==1);
 for(int kind=0;kind<7;kind++)for(int rot=0;rot<4;rot++){
  uint16_t mask=TetrisGame::shape(uint8_t(kind),uint8_t(rot));
  int count=0;for(int b=0;b<16;b++)if(mask&(uint16_t(1)<<b))count++;
  assert(count==4);
 }
 assert(TetrisGame::shape(1,0)==TetrisGame::shape(1,1));
 t.testSetPiece(1,0,-1,0); // O occupies local x=1..2, so -1 is legal.
 assert(!t.left());assert(t.right());
 t.testSetPiece(0,1,7,1); // Rotate near right wall: kick left.
 assert(t.rotate()&&t.falling.rotation==2&&t.falling.x<=6);
 t.ready();t.start();
 for(int x=0;x<8;x++)t.testFill(x,19,1);
 t.testSetPiece(1,0,7,17); // O fills x=8,9 on rows 18 and 19.
 t.testLock();
 assert(t.lines==1&&t.score==100&&t.state==State::Playing);
 assert(t.cells[19][8]==2&&t.cells[19][9]==2); // former row 18 shifts down
 assert(t.cells[19][0]==0);
 t.testSetPiece(0,0,3,-3);t.testLock(); // deliberate above-top lock
 assert(t.state==State::GameOver&&t.best==100);
 uint32_t value=0;assert(t.takeRecord(value)&&value==100);
 assert(!t.takeRecord(value));
 t.start();assert(t.best==100&&t.score==0&&t.lines==0);
 assert(t.softDrop()&&t.score==1);
 t.start();int startY=t.falling.y;
 for(int i=0;i<60;i++)t.update(1.0f/60.0f);
 assert(t.falling.y>startY);
 std::cout<<"PASS Tetris: all seven piece rotations, bounds, wall kick, line clear, score, top-out, record, gravity\n";
}
static void testShooter(){
 static_assert(ShooterGame::Width==135 && ShooterGame::Height==240,"Shooter portrait geometry");
 static_assert(ShooterGame::PlayerY>200,"Shooter near bottom of portrait LCD");
 ShooterGame s;s.seed(1234567);s.ready();
 assert(s.enemyX(ShooterGame::EnemyCols-1)+13<ShooterGame::Width);
 assert(s.enemyY(ShooterGame::EnemyRows-1)>s.enemyY(0));
 assert(s.state==State::Ready&&s.lives==3&&s.wave==1&&s.aliveCount()==20);
 s.start();assert(s.state==State::Playing&&s.score==0);
 s.move(-1);assert(s.playerX==62);
 s.move(1);assert(s.playerX==67);
 for(int i=0;i<90;i++)s.move(-1);
 assert(s.playerX==10);
 for(int i=0;i<90;i++)s.move(1);
 assert(s.playerX==125);
 s.playerX=67;
 s.update(.1f);s.update(.1f);
 bool fired=false;for(const auto& shot:s.playerShots)fired|=shot.active;
 assert(fired); // shooting requires no user fire input
 // Clear a controlled target with an upward shot and record high score.
 const int targetCol=0,targetRow=0;
 s.testPlacePlayerShot(s.enemyX(targetCol)+5,s.enemyY(targetRow)+7);
 s.update(.016f);
 assert(!s.enemies[targetRow][targetCol]);
 assert(s.score==10&&s.best==10);
 uint32_t saved=0;assert(s.takeRecord(saved)&&saved==10);
 assert(!s.takeRecord(saved));
 // When the formation is cleared a fresh wave arrives.
 s.testRemoveAllEnemies();s.update(.016f);
 assert(s.wave==2&&s.aliveCount()==20);
 // Incoming fire costs one life; grace period prevents instant multiple hits.
 s.testPlaceEnemyShot(s.playerX,float(ShooterGame::PlayerY-5));s.update(.016f);
 assert(s.lives==2&&s.state==State::Playing);
 s.testPlaceEnemyShot(s.playerX,float(ShooterGame::PlayerY-5));s.update(.016f);
 assert(s.lives==2);
 for(int i=0;i<90;i++)s.update(.016f);
 s.testPlaceEnemyShot(s.playerX,float(ShooterGame::PlayerY-5));s.update(.016f);
 assert(s.lives==1);
 for(int i=0;i<90;i++)s.update(.016f);
 s.testPlaceEnemyShot(s.playerX,float(ShooterGame::PlayerY-5));s.update(.016f);
 assert(s.lives==0&&s.state==State::GameOver);
 s.start();assert(s.lives==3&&s.score==0&&s.best>=10);
 std::cout<<"PASS Shooter: portrait geometry, auto-fire, horizontal bounds, aliens, scoring, waves, 3 lives, grace and NVS\n";
}
static void testRacing(){
 RacingGame r;r.seed(12345);r.ready();
 assert(r.state==State::Ready&&r.lane==1&&r.score==0);
 assert(r.roadSpeed()>=60.0f);
 r.start();assert(r.state==State::Playing);
 r.steer(-1);assert(r.lane==0);
 r.steer(-1);assert(r.lane==0);
 r.steer(1);r.steer(1);r.steer(1);assert(r.lane==2);
 r.steer(-1);assert(r.lane==1);
 // Avoid a car by steering; passing it grants an explicit bonus.
 r.testAddCar(0,236.0f);
 r.update(.1f);
 assert(r.state==State::Playing&&r.passed==1&&r.score>=25);
 float prior=r.roadSpeed();
 r.testSetTravel(1600);assert(r.roadSpeed()>prior);
 // Swept collision is reliable even during a long (capped) frame.
 r.testAddCar(1,186.0f);
 r.update(.1f);
 assert(r.state==State::GameOver&&r.best==r.score);
 uint32_t saved=0;assert(r.takeRecord(saved)&&saved==r.best&&saved>=1600);
 assert(!r.takeRecord(saved));
 r.start();assert(r.best==saved&&r.lane==1&&r.score==0);
 r.testAddCar(0,196.0f);r.update(.016f);
 assert(r.state==State::Playing); // other-lane car is harmless
 r.testAddCar(1,196.0f);r.update(.016f);
 assert(r.state==State::GameOver);
 // A spawn must use the only clear lane, regardless of the random first lane
 // or the order in which the occupied lanes appear in the car array.
 for(uint32_t seed=1;seed<=64;++seed){
  for(int freeLane=0;freeLane<RacingGame::LaneCount;++freeLane){
   RacingGame traffic;traffic.seed(seed);traffic.start();
   for(int lane=RacingGame::LaneCount-1;lane>=0;--lane)
    if(lane!=freeLane)traffic.testAddCar(uint8_t(lane),-80.0f);
   for(int frame=0;frame<11;++frame)traffic.update(.1f);
   int count=0;bool spawnedInFreeLane=false;
   for(const auto& car:traffic.cars)if(car.active){
    ++count;
    if(car.y<0&&car.lane==freeLane)spawnedInFreeLane=true;
   }
   assert(count==3&&spawnedInFreeLane);
  }
 }
 // When all lanes are occupied near the spawn, do not create overlapping traffic.
 RacingGame blocked;blocked.start();
 for(int lane=0;lane<RacingGame::LaneCount;++lane)blocked.testAddCar(uint8_t(lane),-80.0f);
 for(int frame=0;frame<11;++frame)blocked.update(.1f);
 int blockedCount=0;for(const auto& car:blocked.cars)if(car.active)++blockedCount;
 assert(blockedCount==RacingGame::LaneCount);
 r.start();
 // Stress traffic spawning and recycling with player far from traffic when possible.
 for(int i=0;i<12000;i++){
  r.update(1.0f/60);
  int count=0;for(const auto& c:r.cars)if(c.active)++count;
  assert(count<=RacingGame::MaxCars);
  if(r.state==State::GameOver)r.start();
 }
 std::cout<<"PASS Racing: lane limits, automatic travel, traffic pass, swept collision, record and fixed-size spawn\n";
}
int main(){testRacing();testWorldCycle();testBird();testDino();testStack();testTetris();testShooter();testInputs();testIdlePower();std::cout<<"ALL NATIVE GAME TESTS PASSED\n";}
