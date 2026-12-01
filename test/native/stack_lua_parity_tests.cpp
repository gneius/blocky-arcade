#include "runtime/LuaGameRuntime.h"
#include "StackGame.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
using namespace arcade::runtime;
namespace {
struct Source final : ISource {
 const std::string& data; size_t offset=0;
 explicit Source(const std::string& s):data(s){}
 Result read(uint8_t* dst,size_t capacity,size_t& count) override {
  count=std::min(capacity,data.size()-offset);
  std::memcpy(dst,data.data()+offset,count); offset+=count; return Result::Ok;
 }
};
void compare(LuaGameRuntime& lua,const game::StackGame& native) {
 Snapshot s{}; assert(lua.snapshot(s)==Result::Ok);
 assert(static_cast<unsigned>(s.state)==static_cast<unsigned>(native.state));
 assert(s.score==native.score&&s.best==native.best[0]);
}
}
int main(int argc,char** argv) {
 assert(argc==2);
 std::ifstream f(argv[1]); assert(f);
 const std::string source{std::istreambuf_iterator<char>(f),{}};
 LuaGameRuntime lua(64*1024); Source stream(source);
 assert(lua.load(stream)==Result::Ok);
 StartContext context{}; std::strcpy(context.world.id,"tower_foundry"); context.best=3;
 assert(lua.initialize(context)==Result::Ok);
 game::StackGame native; native.best[0]=3; native.ready();
 for(int frame=0;frame<100;++frame) { native.update(FixedStepSeconds); assert(lua.tick()==Result::Ok); compare(lua,native); }
 native.start(); assert(lua.input(Event::Action,0)==Result::Ok); compare(lua,native);
 for(int frame=0;frame<18000;++frame) {
  native.update(FixedStepSeconds); assert(lua.tick()==Result::Ok); compare(lua,native);
  if(native.state==game::State::Playing && (frame%173==0 || std::abs(native.moving.x-native.blocks[native.count-1].x)<1.0f)) {
   native.drop(); assert(lua.input(Event::Action,0)==Result::Ok);
  } else if(native.state==game::State::GameOver) {
   native.start(); assert(lua.input(Event::Action,0)==Result::Ok);
  }
  compare(lua,native);
  uint8_t id=0; uint32_t best=0; const bool dirty=native.takeRecord(id,best);
  Record record{}; assert(lua.takeRecord(record)==Result::Ok&&record.dirty==dirty);
  if(dirty) assert(record.best==best);
 }
 lua.unload(); assert(lua.memory().used()==0);
 std::puts("PASS Tower Stack deterministic native/Lua state, score and record trace");
}
