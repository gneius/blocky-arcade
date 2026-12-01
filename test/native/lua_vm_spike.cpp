// Host feasibility probe: exercises the same VM owner used by the adapter.
#include "runtime/LuaVm.h"
#include <cassert>
#include <cstring>
#include <cstdio>

namespace {
using arcade::runtime::LuaVm;

void checkBytes(const char* name,const char* source,size_t length,int expected,
                lua_Integer expectedValue=0) {
  LuaVm vm(32*1024);
  assert(vm.open());
  int result=vm.loadText(source,length,name);
  if(result==LUA_OK) result=vm.call(0,1,1000);
  assert(result==expected);
  if(result==LUA_OK) {
    int valid=0;
    const auto value=lua_tointegerx(vm.state(),-1,&valid);
    assert(valid && value==expectedValue);
  }
  std::printf("%s: status=%d peak=%zu bytes denials=%zu\n",
              name,result,vm.memory().peak(),vm.memory().denials());
  vm.close();
  assert(vm.memory().used()==0);
}
void check(const char* name,const char* source,int expected,lua_Integer value=0) {
  checkBytes(name,source,std::strlen(source),expected,value);
}
}

int main() {
  check("arithmetic","return 6*7",LUA_OK,42);
  check("restricted environment","return io==nil and os==nil and debug==nil and pcall==nil and 1 or 0",LUA_OK,1);
  checkBytes("binary rejection","\x1bLua",4,LUA_ERRSYNTAX);
  check("syntax rejection","return +",LUA_ERRSYNTAX);
  check("instruction limit","while true do end",LUA_ERRRUN);
  check("memory limit","local s='x'; for i=1,30 do s=s..s end; return 1",LUA_ERRMEM);
  for(int i=0;i<10;++i) check("reload","return 1",LUA_OK,1);
  LuaVm vm(32*1024);
  assert(vm.loadText("return 1",8,"closed")==LUA_ERRRUN);
  assert(vm.open());
  assert(vm.call(0,1,1000)==LUA_ERRRUN);
  vm.close();
  assert(vm.open());
  assert(vm.memory().used()>0);
  vm.close();
  assert(vm.memory().used()==0);
}
