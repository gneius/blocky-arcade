#include "runtime/GameRuntime.h"
#include "runtime/InstallContracts.h"
#include "runtime/BoundedAllocator.h"
#include "runtime/PendingScores.h"
#include "runtime/WifiQr.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <limits>

using namespace arcade::runtime;
int main() {
  static_assert(ApiVersion==1);
  static_assert(static_cast<unsigned>(State::GameOver)==3);
  static_assert(static_cast<unsigned>(Event::SoftDrop)==5);
  static_assert(validHeldMask(0) && validHeldMask(3) && !validHeldMask(4));
  static_assert(validWorldId("bird_meadow") && !validWorldId("../bad") && !validWorldId(""));
  static_assert(validChunk(0,1,1) && validChunk(9,1,10));
  static_assert(!validChunk(10,1,10) && !validChunk(11,1,10));
  static_assert(!validChunk(0,0,10) && !validChunk(1,std::numeric_limits<size_t>::max(),10));
  const char rawId[]={'a','b'};
  assert(validWorldId(rawId,sizeof(rawId)));
  assert(!validWorldId(rawId));
  assert(!validWorldId(nullptr,1));
  assert(!validWorldId("a\0b",3));
  assert(!validWorldId(rawId,0));
  char maxId[MaxWorldId+1];
  memset(maxId,'a',MaxWorldId); maxId[MaxWorldId]=0;
  assert(validWorldId(maxId));
  memset(maxId,'a',sizeof(maxId)); assert(!validWorldId(maxId));
  Session s; assert(validSession(s)); s.size=MaxSessionBytes+1; assert(!validSession(s));

  char wifiPayload[128];
  assert(wifiQrPayload(wifiPayload,sizeof(wifiPayload),"Blocky-A1B2","123456789ABC"));
  assert(std::strcmp(wifiPayload,"WIFI:T:WPA;S:Blocky-A1B2;P:123456789ABC;;")==0);
  assert(wifiQrPayload(wifiPayload,sizeof(wifiPayload),"a;b:c","p\\q,\""));
  assert(std::strcmp(wifiPayload,"WIFI:T:WPA;S:a\\;b\\:c;P:p\\\\q\\,\\\";;")==0);
  char tooSmall[8];
  assert(!wifiQrPayload(tooSmall,sizeof(tooSmall),"x","password") && tooSmall[0]=='\0');
  assert(!wifiQrPayload(nullptr,0,"x","password"));
  static_assert(wifiQrPixels(WifiQrMaxModules)<=135);

  PendingScores pending;
  assert(pending.remember("blockyarcade","b0",12));
  assert(pending.remember("blockyarcade","b0",10));
  assert(pending.remember("u_tap_target","tap_target",23));
  const auto fail=[](const char*,const char*,uint32_t){return false;};
  assert(!pending.flushOne(fail));
  assert(pending.best("blockyarcade","b0")==12);
  assert(pending.remember("blockyarcade","b0",15));
  // Round-robin retry must not starve a second world after a write failure.
  assert(pending.flushOne([](const char* n,const char* k,uint32_t score){
    return std::strcmp(n,"u_tap_target")==0&&std::strcmp(k,"tap_target")==0&&score==23;
  }));
  assert(pending.best("u_tap_target","tap_target")==0);
  assert(!pending.flush("blockyarcade","b0",fail));
  assert(pending.best("blockyarcade","b0")==15);
  assert(pending.flush("blockyarcade","b0",[](const char*,const char*,uint32_t n){return n==15;}));
  assert(pending.best("blockyarcade","b0")==0);
  assert(pending.remember("blockyarcade","b1",7));
  assert(pending.remember("u_demo","world1",9));
  assert(!pending.flushAll([](const char*,const char*,uint32_t score){return score==7;}));
  assert(pending.best("blockyarcade","b1")==0);
  assert(pending.best("u_demo","world1")==9);
  assert(pending.flushAll([](const char*,const char*,uint32_t){return true;}));
  assert(pending.best("u_demo","world1")==0);

  const auto header=BoundedAllocator::headerBytes();
  BoundedAllocator a(128+2*header);
  auto* p=static_cast<unsigned char*>(BoundedAllocator::callback(&a,nullptr,99,64));
  assert(p && a.used()==64+header);
  assert(reinterpret_cast<uintptr_t>(p)%alignof(max_align_t)==0);
  memset(p,0xA5,64);
  auto* q=a.resize(nullptr,64); assert(q && a.used()==a.limit());
  assert(!a.resize(nullptr,1) && a.denials()==1);
  assert(!a.resize(p,65) && a.used()==a.limit() && a.denials()==2);
  for(int i=0;i<64;++i) assert(p[i]==0xA5);
  assert(a.resize(q,0)==nullptr);
  p=static_cast<unsigned char*>(a.resize(p,96)); assert(p);
  for(int i=0;i<64;++i) assert(p[i]==0xA5);
  p=static_cast<unsigned char*>(a.resize(p,16)); assert(p);
  for(int i=0;i<16;++i) assert(p[i]==0xA5);
  assert(a.used()>=16+header && a.used()<=96+header);
  assert(!a.resize(p,std::numeric_limits<size_t>::max()));
  assert(a.resize(p,0)==nullptr && a.used()==0);
  assert(a.peak()==a.limit());
  assert(!a.resize(nullptr,0));
  for(int i=0;i<100;++i) {
    auto* tmp=a.resize(nullptr,32); assert(tmp); a.resize(tmp,0);
  }
  assert(a.used()==0);
  // Lua's osize is not always a payload length; accounting must ignore it.
  auto* block=BoundedAllocator::callback(&a,nullptr,12345,8);
  assert(block && a.used()==8+header);
  assert(BoundedAllocator::callback(&a,block,1,0)==nullptr && a.used()==0);
  BoundedAllocator zero(0); assert(!zero.resize(nullptr,1) && zero.used()==0);
  std::cout << "PASS: runtime contract, chunk validation, allocator quotas and lifecycle\n";
}
