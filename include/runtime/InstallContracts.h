#pragma once
#include "GameRuntime.h"

namespace arcade::runtime {
inline constexpr size_t MaxPackageId=47;
inline constexpr size_t DigestBytes=32;
struct PackageId { char value[MaxPackageId+1]{}; };
struct PackageInfo {
  PackageId id;
  uint32_t version=0;
  uint16_t apiVersion=ApiVersion;
  uint32_t totalBytes=0;
  uint16_t worldCount=0;
  uint8_t sha256[DigestBytes]{};
};
inline constexpr size_t MaxWorldTitle=48;
struct CatalogWorld {
  World world;
  char title[MaxWorldTitle+1]{};
};
enum class InstallPhase : uint8_t { Idle, Receiving, Verifying, Validating, Committing, Complete, Failed };
struct InstallStatus {
  InstallPhase phase=InstallPhase::Idle;
  uint32_t acceptedBytes=0;
  uint32_t expectedBytes=0;
  Result error=Result::Ok;
};

// All transport writes go through this interface. Session authentication and
// authorization must succeed before begin; transport does not own flash.
class IPackageInstaller {
public:
  virtual ~IPackageInstaller()=default;
  virtual Result begin(const PackageInfo& info)=0;
  // Accept contiguous chunks; exact duplicates may be acknowledged only after
  // comparison with staged bytes. Gaps and mismatches must not advance offset.
  virtual Result append(uint32_t offset,const uint8_t* data,size_t length)=0;
  virtual Result finish()=0;
  virtual InstallStatus status() const=0;
  virtual void abort() noexcept=0;
};

class IGameStore {
public:
  virtual ~IGameStore()=default;
  virtual Result count(size_t& out)=0;
  virtual Result info(size_t index,PackageInfo& out)=0;
  // Read launcher metadata without loading or executing game source.
  virtual Result worldInfo(const PackageId& id,size_t index,CatalogWorld& out)=0;
  // A returned source is owned by the store until closeSource is called.
  virtual Result openSource(const PackageId& id,ISource*& out)=0;
  virtual void closeSource(ISource& source) noexcept=0;
  // Implementations must reject active and protected recovery packages.
  virtual Result remove(const PackageId& id)=0;
};

class ITransferTransport {
public:
  virtual ~ITransferTransport()=default;
  // Transport-specific authentication is mandatory before invoking installer.
  virtual Result start(IPackageInstaller& installer)=0;
  virtual Result poll()=0;
  virtual void stop() noexcept=0;
};

constexpr bool validChunk(uint32_t offset,size_t length,uint32_t total) {
  return length!=0 && offset<=total && length<=static_cast<size_t>(total-offset);
}
} // namespace arcade::runtime
