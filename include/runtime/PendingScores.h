#pragma once
#include <stdint.h>
#include <stddef.h>
#include <cstring>

namespace arcade::runtime {
// Failed writes stay in RAM under stable NVS namespace/key identities.
// Fixed capacity avoids unbounded allocation if storage remains unavailable.
class PendingScores {
public:
  static constexpr size_t Capacity=72; // eight built-in + 16 * four user worlds
  bool remember(const char* name,const char* key,uint32_t score) {
    if(!name||!key||!score||!name[0]||!key[0]||
       std::strlen(name)>15||std::strlen(key)>15) return false;
    Entry* free=nullptr;
    for(auto& e:entries_) {
      if(matches(e,name,key)) { if(score>e.score) e.score=score; return true; }
      if(!e.score&&!free) free=&e;
    }
    if(!free) return false;
    std::strcpy(free->name,name); std::strcpy(free->key,key); free->score=score;
    return true;
  }
  uint32_t best(const char* name,const char* key) const {
    for(const auto& e:entries_) if(matches(e,name,key)) return e.score;
    return 0;
  }
  template<class Write> bool flush(const char* name,const char* key,Write write) {
    for(auto& e:entries_) if(matches(e,name,key)) return persist(e,write);
    return true;
  }
  // One attempt per call, round-robin so a broken key cannot starve others.
  template<class Write> bool flushOne(Write write) {
    for(size_t i=0;i<Capacity;++i) {
      auto& e=entries_[next_];
      next_=(next_+1)%Capacity;
      if(e.score) return persist(e,write);
    }
    return true;
  }
  template<class Write> bool flushAll(Write write) {
    bool ok=true;
    for(auto& e:entries_) if(e.score&&!persist(e,write)) ok=false;
    return ok;
  }
private:
  struct Entry { char name[16]{},key[16]{}; uint32_t score=0; };
  static bool matches(const Entry& e,const char* name,const char* key) {
    return e.score&&std::strcmp(e.name,name)==0&&std::strcmp(e.key,key)==0;
  }
  template<class Write> static bool persist(Entry& e,Write write) {
    if(!write(e.name,e.key,e.score)) return false;
    e=Entry{}; return true;
  }
  Entry entries_[Capacity]{};
  size_t next_=0;
};
}
