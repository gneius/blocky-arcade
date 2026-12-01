#pragma once
#include "PackageFormat.h"

namespace arcade::runtime {
// Read-only catalog. Game launchers can inspect metadata without opening a VM.
struct PackageEntry {
  package::Manifest manifest{};
  uint8_t generation=0;
  bool valid=false;
};
class IInstalledCatalog {
public:
  static constexpr uint8_t Slots=16;
  virtual ~IInstalledCatalog()=default;
  virtual bool mounted() const=0;
  virtual size_t freeBytes() const=0;
  virtual const PackageEntry& entry(uint8_t slot) const=0;
};
// Transport-independent, sequential upload. A transport must authenticate its
// session before calling this API. A failed upload is aborted, not published.
class IPackageInstaller {
public:
  virtual ~IPackageInstaller()=default;
  virtual bool beginUpload(size_t bytes)=0;
  virtual bool append(const uint8_t* bytes,size_t count)=0;
  virtual bool finish(IGameRuntime& validator)=0;
  virtual void abort() noexcept=0;
  virtual bool remove(const char* id)=0;
  virtual bool rollback(const char* id)=0;
  virtual const char* error() const=0;
};
constexpr bool validChunk(size_t offset,size_t length,size_t total) {
  return length!=0&&offset<=total&&length<=total-offset;
}
}
