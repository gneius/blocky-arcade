#include "runtime/RhythmButtons.h"
#include <cassert>
using arcade::runtime::RhythmButtons;
int main() {
  RhythmButtons b; uint8_t v=99;
  assert(!b.update(2,false,v)); assert(!b.update(2,true,v)); // selection held
  assert(!b.update(0,true,v));
  assert(b.update(1,true,v)&&v==1); assert(!b.update(1,true,v));
  assert(b.update(3,true,v)&&v==3); assert(!b.update(3,true,v));
  assert(b.update(2,true,v)&&v==2); assert(b.update(0,true,v)&&v==0);
  assert(b.update(3,true,v)&&v==3); assert(b.update(0,true,v)&&v==0);
  b.reset(); assert(!b.update(3,true,v)); assert(!b.update(0,true,v));
  assert(b.update(2,true,v)&&v==2); assert(!b.update(2,false,v));
  assert(!b.update(2,true,v)); assert(!b.update(0,true,v));
  assert(b.update(1,true,v)&&v==1); assert(b.update(0,true,v)&&v==0);
}
