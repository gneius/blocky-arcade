#pragma once
#include <stdint.h>
#include "GameTypes.h"

namespace game {
// One-axis shooter in portrait (135x240), with automatic weapons.
// Upper = move left; lower = move right. Weapons fire automatically.
// Fixed-size storage, deterministic update steps, no heap allocation.
class ShooterGame {
public:
 static constexpr int Width=135;
 static constexpr int Height=240;
 static constexpr int PlayerY=214;
 static constexpr int PlayerShotY=196;
 static constexpr int EnemyRows=4;
 static constexpr int EnemyCols=5;
 static constexpr int EnemyPitchX=21;
 static constexpr int EnemyPitchY=22;
 static constexpr int MaxPlayerShots=12;
 static constexpr int MaxEnemyShots=9;
 struct Shot { float x=0,y=0; bool active=false; };
 State state=State::Ready;
 float playerX=67;
 float formationX=18,formationY=39;
 float elapsed=0,flash=0,invulnerable=0;
 float formationDirection=1;
 uint8_t wave=1,lives=3;
 uint32_t score=0,best=0;
 bool enemies[EnemyRows][EnemyCols]{};
 Shot playerShots[MaxPlayerShots]{};
 Shot enemyShots[MaxEnemyShots]{};
 void seed(uint32_t value);
 void ready();
 void start();
 void move(int direction);
 void update(float dt);
 int aliveCount() const;
 bool takeRecord(uint32_t& bestValue);
 float enemyX(int col) const {return formationX+col*float(EnemyPitchX);}
 float enemyY(int row) const {return formationY+row*float(EnemyPitchY);}
#ifdef ARCADE_NATIVE_TEST
 void testRemoveAllEnemies(){for(auto& row:enemies)for(bool& alive:row)alive=false;}
 void testPlaceEnemyShot(float x,float y){enemyShots[0]={x,y,true};}
 void testPlacePlayerShot(float x,float y){playerShots[0]={x,y,true};}
#endif
private:
 uint32_t rng_=0x857C45D3u;
 float fireTimer_=0,enemyFireTimer_=0;
 bool recordDirty_=false;
 uint32_t random_();
 void startWave_();
 void fire_();
 void enemyFire_();
 void hit_();
 void finish_();
};
} // namespace game
