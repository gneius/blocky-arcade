#pragma once
#include <stdint.h>
#include "GameTypes.h"

namespace game {
// Portrait-only falling-block game. A cell is 0 (empty) or 1..7 (tetromino colour).
// Game rules are separate from display and GPIO so they can be tested natively.
class TetrisGame {
public:
 static constexpr int Columns=10;
 static constexpr int Rows=20;
 static constexpr int Kinds=7;
 struct Falling {uint8_t kind=0,rotation=0;int8_t x=3,y=-1;};
 State state=State::Ready;
 uint8_t cells[Rows][Columns]{};
 Falling falling{};
 uint8_t nextKind=0;
 uint32_t score=0,best=0,lines=0;
 float elapsed=0,flash=0;
 void seed(uint32_t value);
 void ready();
 void start();
 void update(float dt);
 bool left();
 bool right();
 bool rotate();
 bool softDrop();
 int ghostY() const;
 uint8_t level() const;
 float fallSeconds() const;
 bool takeRecord(uint32_t& value);
 static uint16_t shape(uint8_t kind,uint8_t rotation);
 static bool part(uint8_t kind,uint8_t rotation,int x,int y);
#ifdef ARCADE_NATIVE_TEST
 void testFill(int x,int y,uint8_t value){if(x>=0&&x<Columns&&y>=0&&y<Rows)cells[y][x]=value;}
 void testSetPiece(uint8_t kind,uint8_t rotation,int x,int y){falling={kind,uint8_t(rotation&3),int8_t(x),int8_t(y)};}
 void testLock(){lock_();}
#endif
private:
 uint32_t rng_=0xA4B3C2D1u;
 uint8_t bag_[Kinds]={0,1,2,3,4,5,6};
 uint8_t bagPosition_=Kinds;
 float fallAccum_=0;
 bool recordDirty_=false;
 uint32_t random_();
 uint8_t draw_();
 bool fits_(int x,int y,uint8_t rot) const;
 void spawn_();
 void lock_();
 void finish_();
 bool stepDown_(bool scoreSoftDrop);
};
}
