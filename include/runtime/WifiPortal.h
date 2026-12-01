#pragma once
#ifdef ARCADE_LUA_ARCADE
#include "InstallContracts.h"
#include <WebServer.h>
#include <DNSServer.h>

namespace arcade::runtime {
class WifiPortal {
public:
  WifiPortal(IInstalledCatalog& catalog,IPackageInstaller& installer,IGameRuntime& validator)
    :catalog_(catalog),installer_(installer),validator_(validator),server_(80){}
  bool start();
  void stop();
  bool poll(); // false when session expired or browser requested exit
  const char* ssid() const { return ssid_; }
  const char* password() const { return password_; }
private:
  static constexpr uint32_t SessionMs=10*60*1000;
  bool localHost();
  bool authorized();
  void routes();
  void session();
  void receive();
  void complete();
  void mutate(bool rollback);
  void reply(int code,const char* message);
  void resetUpload();
  IInstalledCatalog& catalog_;
  IPackageInstaller& installer_;
  IGameRuntime& validator_;
  WebServer server_;
  DNSServer dns_;
  uint32_t started_=0;
  char ssid_[24]{},password_[13]{},token_[33]{};
  bool running_=false,exit_=false,registered_=false,uploadStarted_=false,uploadEnded_=false,uploadOk_=false;
  const char* uploadError_="No package received";
};
}
#endif
