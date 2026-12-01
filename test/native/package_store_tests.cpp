// Exercise production package store and vendored Lua against a host filesystem.
// The stub models errors and reboot, not LittleFS power-loss guarantees.
#include "runtime/PackageStore.h"
#include "runtime/LuaGameRuntime.h"
#include <LittleFS.h>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
using namespace arcade::runtime;
namespace {
std::vector<uint8_t> bytes(const char* filename){
  std::ifstream file(filename,std::ios::binary);assert(file);
  return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}
bool install(PackageStore& store,LuaGameRuntime& lua,const std::vector<uint8_t>& package){
  if(!store.beginUpload(package.size()))return false;
  for(size_t off=0;off<package.size();){
    const size_t n=std::min<size_t>(137,package.size()-off);
    if(!store.append(package.data()+off,n)){store.abort();return false;}
    off+=n;
  }
  return store.finish(lua);
}
void play(PackageStore& store,LuaGameRuntime& lua,uint32_t expectedVersion){
  const auto slot=store.find("tap_target");assert(slot<PackageStore::Slots);
  const auto& e=store.entry(slot);assert(e.manifest.version==expectedVersion);
  auto file=store.openSource(slot);assert(file);
  FileSource source(file,e.manifest.sourceBytes);assert(lua.load(source)==Result::Ok);file.close();
  StartContext ctx{};std::strcpy(ctx.world.id,"tap_target");ctx.best=12;
  assert(lua.initialize(ctx)==Result::Ok);
  for(int i=0;i<13;++i){assert(lua.input(Event::Action,0)==Result::Ok);assert(lua.tick()==Result::Ok);}
  Snapshot state{};assert(lua.snapshot(state)==Result::Ok);
  assert(state.state==State::Playing&&state.score==13&&state.best==13);
  Record record{};assert(lua.takeRecord(record)==Result::Ok&&record.dirty&&record.best==13);
  lua.unload();assert(lua.memory().used()==0);
}
}
int main(int argc,char** argv){
  assert(argc==5);
  const auto v1=bytes(argv[2]),v2=bytes(argv[3]),invalid=bytes(argv[4]);
  LittleFS.setRoot(argv[1]);PackageStore store;LuaGameRuntime lua(96*1024);
  assert(!store.begin()&&!store.mounted());assert(store.initializeStorage());
  assert(!store.beginUpload(package::MaxBytes+1));
  assert(store.beginUpload(v1.size()));assert(store.append(v1.data(),5));
  assert(!store.finish(lua));assert(store.find("tap_target")==PackageStore::Slots);
  assert(store.beginUpload(v1.size()));assert(store.append(v1.data(),20));store.abort();
  auto corrupt=v1;corrupt.back()^=1;assert(!install(store,lua,corrupt));
  assert(!install(store,lua,invalid));
  assert(install(store,lua,v1));play(store,lua,1);
  assert(!install(store,lua,v1));play(store,lua,1);
  LittleFS.failNextRename=true;assert(!install(store,lua,v2));play(store,lua,1);
  assert(install(store,lua,v2));play(store,lua,2);
  PackageStore reboot;assert(reboot.begin());play(reboot,lua,2);
  assert(reboot.rollback("tap_target"));play(reboot,lua,1);
  assert(!reboot.rollback("tap_target"));
  assert(install(reboot,lua,v2));play(reboot,lua,2);
  // An unsuccessful marker write, even if cleanup also fails, must not
  // delete either generation on reboot.
  fs::failNextWrite=true;LittleFS.failNextRemove=true;
  assert(!reboot.remove("tap_target"));play(reboot,lua,2);
  PackageStore failedDeletion;assert(failedDeletion.begin());play(failedDeletion,lua,2);
  assert(failedDeletion.rollback("tap_target"));play(failedDeletion,lua,1);
  assert(install(failedDeletion,lua,v2));play(failedDeletion,lua,2);
  LittleFS.failNextRemove=true;assert(!failedDeletion.remove("tap_target"));
  PackageStore recovery;assert(recovery.begin());
  assert(recovery.find("tap_target")==PackageStore::Slots);
  assert(install(recovery,lua,v1));play(recovery,lua,1);
  assert(recovery.remove("tap_target"));
  PackageStore final;assert(final.begin());
  assert(final.find("tap_target")==PackageStore::Slots);
  std::cout<<"PASS streamed package install, SHA-256, syntax, duplicate version, failed commit, reboot, rollback, delete recovery, and playable new Lua game\n";
}
