#include "runtime/LuaGameRuntime.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
using namespace arcade::runtime;
namespace {
struct Source final : ISource {
 const std::string& data; size_t offset=0;
 explicit Source(const std::string& s):data(s){}
 Result read(uint8_t* dst,size_t cap,size_t& n) override {
  n=std::min(cap,data.size()-offset); std::memcpy(dst,data.data()+offset,n); offset+=n; return Result::Ok;
 }
};
struct Graphics final : IGraphics {
 unsigned calls=0;
 Result clear(Color) override { ++calls;return Result::Ok; }
 Result fillRect(Rect r,Color) override { assert(r.x>=0&&r.y>=0&&r.x+r.w<=135&&r.y+r.h<=240&&r.w>=0&&r.h>=0);++calls;return Result::Ok; }
 Result drawRect(Rect r,Color c) override { return fillRect(r,c); }
 Result line(int16_t,int16_t,int16_t,int16_t,Color) override { assert(false);return Result::Ok; }
 Result circle(int16_t,int16_t,int16_t,Color,bool) override { assert(false);return Result::Ok; }
 Result pixel(int16_t,int16_t,Color) override { assert(false);return Result::Ok; }
 Result text(int16_t x,int16_t y,uint8_t font,uint8_t align,Color,Color,const char*,size_t n) override {
  assert(font==1&&align<=2&&x>=0&&x<135&&y>=0&&y+8<=240);
  int w=int(n)*6; int l=align==0?x:align==1?x-w/2:x-w;
  assert(l>=0&&l+w<=135);++calls;return Result::Ok;
 }
};
struct Run {
 LuaGameRuntime vm{80*1024}; Graphics gfx; int t=0;
 Run(const std::string& src,ControlProfile profile=ControlProfile::Rhythm,uint32_t best=0) {
  Source s(src); assert(vm.load(s)==Result::Ok);
  StartContext c{}; std::strcpy(c.world.id,"classic");c.world.controls=profile;c.world.orientation=Orientation::Portrait;c.best=best;
  assert(vm.initialize(c)==Result::Ok); assert(snap().state==State::Ready);
  render(); assert(vm.input(Event::Action,0)==Result::Ok); assert(snap().state==State::Playing);
 }
 Snapshot snap(){Snapshot s{}; assert(vm.snapshot(s)==Result::Ok);return s;}
 void edge(uint8_t m){assert(vm.input(Event::Buttons,m)==Result::Ok);}
 void advance(int target){assert(target>=t);while(t<target){assert(vm.tick()==Result::Ok);++t;if(t%120==0)render();}}
 void render(){auto s=snap();gfx.calls=0;assert(vm.render(gfx)==Result::Ok&&gfx.calls>0&&gfx.calls<4096);auto a=snap();assert(s.state==a.state&&s.score==a.score&&s.best==a.best);}
 void tap(int when,uint8_t m){advance(when);edge(m);advance(when+2);edge(0);}
};
}
int main(int argc,char** argv) {
 assert(argc==2);std::ifstream f(argv[1]);assert(f);const std::string src((std::istreambuf_iterator<char>(f)),{});
 {Run r(src,ControlProfile::ActionOnly);assert(r.vm.input(Event::Buttons,1)==Result::InvalidArgument);}
 {Run r(src,ControlProfile::Rhythm,500);r.tap(150,1);assert(r.snap().score==100&&r.snap().best==500);Record rec{};assert(r.vm.takeRecord(rec)==Result::Ok&&!rec.dirty);
  r.tap(201,2);assert(r.snap().score==160);
  r.advance(240);r.edge(2);r.advance(242);r.edge(0);assert(r.snap().score==160);
  r.tap(285,2);assert(r.snap().score==260);
  r.advance(330);r.edge(1);r.advance(375);r.edge(0);assert(r.snap().score==410);
  r.advance(420);r.edge(2);r.advance(430);r.edge(0);assert(r.snap().score==410);
  r.advance(510);r.edge(1);r.advance(512);r.edge(3);r.advance(514);r.edge(0);assert(r.snap().score==510);
  assert(r.vm.takeRecord(rec)==Result::Ok&&rec.dirty&&rec.best==510);assert(r.vm.takeRecord(rec)==Result::Ok&&!rec.dirty);
  r.advance(555);r.edge(2);r.advance(557);r.edge(3);r.advance(645);r.edge(0);assert(r.snap().score==660);
  r.render();
 }
 {Run r(src);r.advance(150);r.edge(1);r.advance(195);assert(r.snap().score==100);r.advance(212);r.edge(0);assert(r.snap().score==100);}
 {Run r(src);r.advance(2000);assert(r.snap().state==State::GameOver);assert(r.vm.input(Event::Buttons,1)==Result::Ok);assert(r.snap().state==State::Playing&&r.snap().score==0);r.edge(0);}
 {Run r(src);
  const int masks[]={1,2,1,2,1,2,3,3,2,1,3,1,2,3,1,2};
  const int lens[]={0,0,0,0,1,1,0,2,0,0,0,1,0,1,0,0};
  int at=150;unsigned expected=0;unsigned combo=0;
  for(int i=0;at<120000;++i){
   const int stage=std::min(6,1+i/16),beat=std::max(25,45-(stage-1)*4),j=i%16;
   int m=masks[j];if((i/16)%2&&m!=3)m=3-m;
   const int dur=lens[j]*beat;r.advance(at);
   if(m==3){r.edge(1);r.advance(at+2);r.edge(3);}else r.edge(uint8_t(m));
   r.advance(at+(dur?dur:5));r.edge(0);
   combo=std::min(999u,combo+1);expected=std::min(9999999u,expected+(100u+(dur?50u:0u))*(1u+std::min(4u,combo/10)));
   assert(r.snap().state==State::Playing&&r.snap().score==expected);at+=dur+beat;
  }
  r.render();std::printf("PASS Beat Rush: %d ticks, score %u, VM peak %zu bytes\n",r.t,expected,size_t(r.vm.memory().peak()));r.vm.unload();assert(r.vm.memory().used()==0);
 }
}
