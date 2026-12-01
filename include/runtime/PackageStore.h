#pragma once
#ifdef ARCADE_LUA_ARCADE
#include "GameRuntime.h"
#include "InstallContracts.h"
#include <FS.h>

namespace arcade::runtime {
// Reads only the script payload, never metadata or adjacent flash data.
class FileSource final : public ISource {
public:
  FileSource(fs::File& file,size_t remaining):file_(file),remaining_(remaining){}
  Result read(uint8_t* destination,size_t capacity,size_t& count) override;
private:
  fs::File& file_;
  size_t remaining_;
};

// Flash transaction and catalog ownership. The HTTP server only supplies
// sequential chunks; it cannot choose paths or execute games.
class PackageStore final : public IInstalledCatalog, public IPackageInstaller {
public:
  using Entry=PackageEntry;
  bool begin();
  // Call only after explicit physical confirmation that storage may be erased.
  bool initializeStorage();
  bool mounted() const override { return mounted_; }
  size_t freeBytes() const override;
  const Entry& entry(uint8_t slot) const override { return entries_[slot]; }
  uint8_t find(const char* id) const;
  fs::File openSource(uint8_t slot) const;
  bool beginUpload(size_t bytes) override;
  bool append(const uint8_t* bytes,size_t count) override;
  bool finish(IGameRuntime& validator) override;
  void abort() noexcept override;
  bool remove(const char* id) override;
  bool rollback(const char* id) override;
  const char* error() const override { return error_; }
private:
  static constexpr const char* Stage="/arcade/stage.tmp";
  static void path(char* out,uint8_t slot,uint8_t generation);
  static void tombstone(char* out,uint8_t slot);
  static bool readPackage(const char* filename,package::Manifest& manifest,bool allowReserved=false);
  bool clearSlot(uint8_t slot);
  bool fail(const char* message) { error_=message; return false; }
  Entry entries_[Slots]{};
  fs::File upload_;
  size_t expected_=0,received_=0;
  bool mounted_=false,cleanupPending_=false;
  const char* error_="";
};
}
#endif
