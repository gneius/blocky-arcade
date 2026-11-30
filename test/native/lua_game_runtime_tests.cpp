#include "runtime/LuaGameRuntime.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace arcade::runtime;
namespace {
struct Source final : ISource {
 const char* data; size_t left; bool fail=false;
 explicit Source(const char* s):data(s),left(std::strlen(s)){}
 Result read(uint8_t* dst,size_t capacity,size_t& count) override {
  if(fail) return Result::IoError;
  count=std::min({capacity,left,size_t(7)});
  std::memcpy(dst,data,count); data+=count; left-=count; return Result::Ok;
 }
};
struct Graphics final : IGraphics {
 unsigned draws=0;
 Result clear(Color) override { ++draws;return Result::Ok; }
 Result fillRect(Rect,Color) override { ++draws;return Result::Ok; }
 Result drawRect(Rect,Color) override { ++draws;return Result::Ok; }
 Result line(int16_t,int16_t,int16_t,int16_t,Color) override { ++draws;return Result::Ok; }
 Result circle(int16_t,int16_t,int16_t,Color,bool) override { ++draws;return Result::Ok; }
 Result pixel(int16_t,int16_t,Color) override { ++draws;return Result::Ok; }
 Result text(int16_t,int16_t,uint8_t,uint8_t,Color,Color,const char*,size_t) override { ++draws;return Result::Ok; }
};
constexpr const char* Game=R"lua(
assert(io==nil and os==nil and package==nil and debug==nil and pcall==nil)
assert(load==nil and coroutine==nil and getmetatable==nil and string.dump==nil)
assert(('hello').dump==nil and math.random==nil)
local score,best,state,record=0,0,0,nil
return {
 api_version=1,
 init=function(id,variant,seed,previous,session)
  assert(id=='test' and seed==4294967295 and session=='xyz')
  score=0; best=previous; state=0
 end,
 input=function(event,held)
  assert(held==0)
  if event==1 then state=1; score=score+1; best=score; record=score end
 end,
 tick=function(dt) assert(dt==arcade.f32(1/60)) end,
 render=function() arcade.clear(0); arcade.pixel(2,3,65535) end,
 snapshot=function() return state,score,best end,
 take_record=function() local v=record; record=nil; return v end,
 export_session=function() return 'xyz' end
}
)lua";
StartContext context() {
 StartContext c{}; std::strcpy(c.world.id,"test"); c.seed=UINT32_MAX;
 c.previous.size=3; std::memcpy(c.previous.bytes,"xyz",3); return c;
}
}
int main() {
 LuaGameRuntime vm(64*1024);
 Snapshot snap{}; Record record{}; Session session{}; Graphics graphics;
 assert(vm.tick()==Result::InvalidState);
 for(int i=0;i<20;++i) {
  Source source(Game); assert(vm.load(source)==Result::Ok);
  assert(vm.initialize(context())==Result::Ok);
  assert(vm.tick()==Result::Ok);
  assert(vm.snapshot(snap)==Result::Ok&&snap.state==State::Ready);
  assert(vm.input(Event::Action,0)==Result::Ok);
  assert(vm.snapshot(snap)==Result::Ok&&snap.state==State::Playing&&snap.score==1&&snap.best==1);
  assert(vm.takeRecord(record)==Result::Ok&&record.dirty&&record.best==1);
  assert(vm.takeRecord(record)==Result::Ok&&!record.dirty);
  assert(vm.exportSession(session)==Result::Ok&&session.size==3);
  assert(vm.render(graphics)==Result::Ok);
  vm.unload(); assert(vm.memory().used()==0);
 }
 assert(graphics.draws==40);
 Source bad("while true do end"); assert(vm.load(bad)==Result::LimitExceeded);
 Source missing("return {api_version=1}"); assert(vm.load(missing)==Result::ScriptError);
 Source io(Game); io.fail=true; assert(vm.load(io)==Result::IoError);
 Source draw("arcade.clear(0)"); assert(vm.load(draw)==Result::ScriptError);
 assert(vm.memory().used()==0);
 std::puts("PASS Lua runtime lifecycle, restricted globals, streaming, draw and resource limits");
}
