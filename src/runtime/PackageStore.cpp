#ifdef ARCADE_LUA_ARCADE
#include "runtime/PackageStore.h"
#include <LittleFS.h>
#include <algorithm>
#include <cstdio>
#include <mbedtls/sha256.h>
#include <mbedtls/version.h>
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>
#include <esp_partition.h>
#endif

namespace arcade::runtime {
namespace {
bool validStoragePartition() {
#ifdef ARDUINO_ARCH_ESP32
  const auto* p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"storage");
  return p&&uint64_t(p->address)+p->size<=uint64_t(ESP.getFlashChipSize());
#else
  return true; // host filesystem stub has no partition table
#endif
}
bool committedDeletion(const char* filename) {
  auto file=LittleFS.open(filename,"r");
  uint8_t value=0;
  return file&&!file.isDirectory()&&file.size()==1&&file.read(&value,1)==1&&value==1;
}
class Digest {
public:
  Digest() { mbedtls_sha256_init(&context_); }
  ~Digest() { mbedtls_sha256_free(&context_); }
  bool start() {
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
    return mbedtls_sha256_starts(&context_,0)==0;
#else
    return mbedtls_sha256_starts_ret(&context_,0)==0;
#endif
  }
  bool add(const uint8_t* data,size_t length) {
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
    return mbedtls_sha256_update(&context_,data,length)==0;
#else
    return mbedtls_sha256_update_ret(&context_,data,length)==0;
#endif
  }
  bool finish(uint8_t* bytes) {
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
    return mbedtls_sha256_finish(&context_,bytes)==0;
#else
    return mbedtls_sha256_finish_ret(&context_,bytes)==0;
#endif
  }
private:
  mbedtls_sha256_context context_;
};
}
Result FileSource::read(uint8_t* destination,size_t capacity,size_t& count) {
  count=0;
  const size_t wanted=std::min(remaining_,capacity);
  if(!wanted) return Result::Ok;
  if(!file_||!destination) return Result::IoError;
  count=file_.read(destination,wanted);
  if(count!=wanted) { count=0; return Result::IoError; }
  remaining_-=count;
  return Result::Ok;
}
void PackageStore::path(char* out,uint8_t slot,uint8_t generation) {
  snprintf(out,32,"/arcade/p%02u%c.arcade",unsigned(slot),generation?'b':'a');
}
void PackageStore::tombstone(char* out,uint8_t slot) {
  snprintf(out,32,"/arcade/p%02u.del",unsigned(slot));
}
bool PackageStore::readPackage(const char* filename,package::Manifest& manifest,bool allowReserved) {
  auto file=LittleFS.open(filename,"r");
  if(!file||file.isDirectory()) return false;
  uint8_t header[package::HeaderBytes];
  if(file.read(header,sizeof(header))!=sizeof(header)||
     !package::decode(header,sizeof(header),file.size(),manifest,allowReserved)) return false;
  Digest hash;
  if(!hash.start()||!hash.add(header,package::DigestOffset)||
     !hash.add(header+package::WorldsOffset,sizeof(header)-package::WorldsOffset)) return false;
  uint8_t buffer[512];
  size_t remaining=manifest.sourceBytes;
  while(remaining) {
    const size_t count=std::min(remaining,sizeof(buffer));
    if(file.read(buffer,count)!=count||!hash.add(buffer,count)) return false;
    remaining-=count;
  }
  uint8_t actual[32];
  return hash.finish(actual)&&std::memcmp(actual,header+package::DigestOffset,sizeof(actual))==0;
}
bool PackageStore::clearSlot(uint8_t slot) {
  char filename[32];
  for(uint8_t g=0;g<2;++g) {
    path(filename,slot,g);
    if(LittleFS.exists(filename)&&!LittleFS.remove(filename)) return false;
  }
  tombstone(filename,slot);
  return !LittleFS.exists(filename)||LittleFS.remove(filename);
}
bool PackageStore::begin() {
  if(mounted_) return true;
  if(!validStoragePartition()) return fail("Storage partition exceeds detected flash");
  // Never silently format the user's flash partition.
  if(!LittleFS.begin(false,"/littlefs",4,"storage")) return fail("Storage not initialized");
  if(!LittleFS.exists("/arcade")&&!LittleFS.mkdir("/arcade")) return fail("Cannot create game directory");
  mounted_=true;
  if(LittleFS.exists(Stage)) LittleFS.remove(Stage);
  for(uint8_t slot=0;slot<Slots;++slot) {
    char filename[32];
    tombstone(filename,slot);
    if(committedDeletion(filename)) { if(!clearSlot(slot)) cleanupPending_=true; continue; }
    // An empty or incomplete marker is not a committed deletion.
    if(LittleFS.exists(filename)) LittleFS.remove(filename);
    for(uint8_t g=0;g<2;++g) {
      path(filename,slot,g);
      package::Manifest candidate{};
      if(!readPackage(filename,candidate,true)) continue;
      // A firmware promotion owns this ID now. Never expose or launch its
      // older uploaded copy, even if reclaiming its flash space fails.
      if(package::reserved(candidate.id)) {
        if(!LittleFS.remove(filename)) cleanupPending_=true;
        continue;
      }
      auto& e=entries_[slot];
      if(!e.valid||candidate.version>e.manifest.version) e={candidate,g,true};
    }
  }
  // Reconcile older catalogs containing the same package in separate slots.
  // Highest verified version wins; ties prefer the lower numbered slot.
  // If physical cleanup fails, keep the catalog unique but make mutations
  // read-only until reboot so deleting a winner cannot resurrect a loser.
  for(uint8_t i=0;i<Slots;++i) {
    if(!entries_[i].valid) continue;
    for(uint8_t j=i+1;j<Slots;++j) {
      if(!entries_[j].valid||std::strcmp(entries_[i].manifest.id,entries_[j].manifest.id)!=0) continue;
      const uint8_t loser=entries_[j].manifest.version>entries_[i].manifest.version?i:j;
      entries_[loser]=Entry{};
      if(!clearSlot(loser)) cleanupPending_=true;
      if(loser==i) break;
    }
  }
  if(cleanupPending_) error_="Game cleanup pending; restart before changing the library";
  return true;
}
bool PackageStore::initializeStorage() {
  if(mounted_) return true;
  if(!validStoragePartition()) return fail("Storage partition exceeds detected flash");
  if(!LittleFS.begin(true,"/littlefs",4,"storage")) return fail("Storage format failed");
  return begin();
}
size_t PackageStore::freeBytes() const {
  if(!mounted_) return 0;
  const size_t total=LittleFS.totalBytes(),used=LittleFS.usedBytes();
  return total>used?total-used:0;
}
uint8_t PackageStore::find(const char* id) const {
  for(uint8_t i=0;i<Slots;++i)
    if(entries_[i].valid&&std::strcmp(entries_[i].manifest.id,id)==0) return i;
  return Slots;
}
fs::File PackageStore::openSource(uint8_t slot) const {
  if(!mounted_||slot>=Slots||!entries_[slot].valid) return {};
  char filename[32]; path(filename,slot,entries_[slot].generation);
  auto file=LittleFS.open(filename,"r");
  if(!file||!file.seek(package::HeaderBytes)) return {};
  return file;
}
bool PackageStore::beginUpload(size_t bytes) {
  if(!mounted_) return fail("Storage not initialized");
  if(cleanupPending_) return fail("Game cleanup pending; restart before changing the library");
  if(upload_) return fail("Another upload is in progress");
  if(bytes<=package::HeaderBytes||bytes>package::MaxBytes) return fail("Invalid package size");
  if(bytes>freeBytes()) return fail("Not enough flash storage");
  if(LittleFS.exists(Stage)&&!LittleFS.remove(Stage)) return fail("Cannot clear staging file");
  upload_=LittleFS.open(Stage,"w");
  if(!upload_) return fail("Cannot create staging file");
  expected_=bytes; received_=0; error_="";
  return true;
}
bool PackageStore::append(const uint8_t* bytes,size_t count) {
  if(!upload_||!bytes||!validChunk(received_,count,expected_)) return fail("Invalid upload chunk");
  if(upload_.write(bytes,count)!=count) return fail("Flash write failed");
  received_+=count; return true;
}
void PackageStore::abort() noexcept {
  if(upload_) upload_.close();
  expected_=received_=0;
  if(mounted_&&LittleFS.exists(Stage)) LittleFS.remove(Stage);
}
bool PackageStore::finish(IGameRuntime& validator) {
  if(!upload_||received_!=expected_) { abort(); return fail("Incomplete upload"); }
  upload_.flush(); upload_.close();
  package::Manifest manifest{};
  if(!readPackage(Stage,manifest,true)) { abort(); return fail("Invalid manifest or SHA-256"); }
  if(package::reserved(manifest.id)) { abort(); return fail("Already built into firmware; cannot upload or replace"); }
  uint8_t slot=find(manifest.id);
  if(slot<Slots&&manifest.version<=entries_[slot].manifest.version) {
    abort(); return fail("Version must be newer than installed game");
  }
  if(slot==Slots) {
    for(uint8_t i=0;i<Slots;++i) {
      char marker[32]; tombstone(marker,i);
      if(!entries_[i].valid&&!LittleFS.exists(marker)) { slot=i; break; }
    }
  }
  if(slot==Slots) { abort(); return fail("Game catalog is full"); }
  // Run only the quota-limited module loader and callback registration.
  // No game init, rendering, filesystem or network access while installing.
  auto file=LittleFS.open(Stage,"r");
  if(!file||!file.seek(package::HeaderBytes)) { file.close(); abort(); return fail("Cannot read staged source"); }
  FileSource source(file,manifest.sourceBytes);
  const Result validation=validator.load(source);
  validator.unload();
  file.close();
  if(validation!=Result::Ok) { abort(); return fail("Lua source/API rejected or memory limit exceeded"); }
  const uint8_t generation=entries_[slot].valid?uint8_t(1-entries_[slot].generation):0;
  char filename[32]; path(filename,slot,generation);
  // Only the inactive generation is replaced. The last verified version
  // remains bootable if any write, rename or power interruption occurs.
  if(LittleFS.exists(filename)&&!LittleFS.remove(filename)) { abort(); return fail("Cannot replace inactive slot"); }
  if(!LittleFS.rename(Stage,filename)) { abort(); return fail("Cannot commit package"); }
  package::Manifest verified{};
  if(!readPackage(filename,verified)) {
    LittleFS.remove(filename); abort(); return fail("Committed package failed verification");
  }
  entries_[slot]={verified,generation,true};
  expected_=received_=0; error_=""; return true;
}
bool PackageStore::remove(const char* id) {
  if(!id||package::reserved(id)) return fail("Built-in games cannot be changed");
  if(!mounted_||upload_) return fail("Storage busy");
  if(cleanupPending_) return fail("Game cleanup pending; restart before changing the library");
  const uint8_t slot=find(id);
  if(slot==Slots) return fail("Game not found");
  char marker[32]; tombstone(marker,slot);
  auto file=LittleFS.open(marker,"w");
  if(!file) return fail("Cannot mark game for deletion");
  const bool written=file.write(uint8_t(1))==1;
  file.flush(); file.close();
  if(!written||!committedDeletion(marker)) {
    LittleFS.remove(marker);
    return fail("Cannot write deletion marker");
  }
  // Boot honors a durable marker before reading either generation.
  entries_[slot]=Entry{};
  if(!clearSlot(slot)) return fail("Deletion pending; retry after reboot");
  error_=""; return true;
}
bool PackageStore::rollback(const char* id) {
  if(!id||package::reserved(id)) return fail("Built-in games cannot be changed");
  if(!mounted_||upload_) return fail("Storage busy");
  if(cleanupPending_) return fail("Game cleanup pending; restart before changing the library");
  const uint8_t slot=find(id);
  if(slot==Slots) return fail("Game not found");
  auto& e=entries_[slot];
  const uint8_t previous=1-e.generation;
  char filename[32]; path(filename,slot,previous);
  package::Manifest candidate{};
  if(!readPackage(filename,candidate)||std::strcmp(candidate.id,id)!=0||
     candidate.version>=e.manifest.version) return fail("No verified previous version");
  path(filename,slot,e.generation);
  if(!LittleFS.remove(filename)) return fail("Cannot remove current generation");
  e={candidate,previous,true}; error_=""; return true;
}
}
#endif
