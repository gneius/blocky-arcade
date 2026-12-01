#ifdef ARCADE_LUA_ARCADE
#include "runtime/WifiPortal.h"
#include "runtime/PortalPage.h"
#include <WiFi.h>
#include <esp_system.h>
#include <cstdio>

namespace arcade::runtime {
namespace {
void randomHex(char* out,size_t count) {
  static constexpr char hex[]="0123456789abcdef";
  for(size_t i=0;i<count;++i) out[i]=hex[esp_random()&15u];
  out[count]=0;
}
void randomPassword(char* out,size_t count) {
  // Eight mixed-case letters/digits retain roughly the entropy of 12 hex digits.
  static constexpr char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
  for(size_t i=0;i<count;++i) {
    uint32_t value;
    do { value=esp_random()&63u; } while(value>=sizeof(alphabet)-1);
    out[i]=alphabet[value];
  }
  out[count]=0;
}
bool parseLength(const String& text,size_t& out) {
  if(text.length()==0||text.length()>6) return false;
  size_t n=0;
  for(size_t i=0;i<text.length();++i) {
    const char c=text[i];
    if(c<'0'||c>'9') return false;
    n=n*10+unsigned(c-'0');
  }
  if(n<=package::HeaderBytes||n>package::MaxBytes) return false;
  out=n; return true;
}
String escaped(const char* value) {
  String out;
  while(*value) {
    if(*value=='"'||*value=='\\') out+='\\';
    out+=*value++;
  }
  return out;
}
}
bool WifiPortal::localHost() {
  const String host=server_.hostHeader();
  const String ip=WiFi.softAPIP().toString();
  return host==ip||host==ip+":80";
}
bool WifiPortal::authorized() {
  return running_&&!exit_&&uint32_t(millis()-started_)<SessionMs&&localHost()&&server_.header("X-Arcade-Token")==token_;
}
void WifiPortal::reply(int code,const char* message) {
  server_.sendHeader("Cache-Control","no-store");
  server_.send(code,"text/plain; charset=utf-8",message);
}
void WifiPortal::routes() {
  if(registered_) return;
  const char* headers[]={"X-Arcade-Token","X-Arcade-Length"};
  server_.collectHeaders(headers,2);
  server_.on("/",HTTP_GET,[this]{
    if(!localHost()) { server_.sendHeader("Location","http://192.168.4.1/",true); server_.send(302,"text/plain","Open arcade"); return; }
    server_.sendHeader("Cache-Control","no-store");
    server_.sendHeader("X-Frame-Options","DENY");
    server_.sendHeader("X-Content-Type-Options","nosniff");
    server_.send_P(200,"text/html; charset=utf-8",PortalPage);
  });
  server_.on("/session",HTTP_GET,[this]{session();});
  server_.on("/upload",HTTP_POST,[this]{complete();},[this]{receive();});
  server_.on("/remove",HTTP_POST,[this]{mutate(false);});
  server_.on("/rollback",HTTP_POST,[this]{mutate(true);});
  server_.on("/done",HTTP_POST,[this]{
    if(!authorized()) { reply(403,"Session authorization required"); return; }
    reply(200,"Session closed"); exit_=true;
  });
  server_.onNotFound([this]{
    if(server_.method()==HTTP_GET&&!localHost()) {
      server_.sendHeader("Location","http://192.168.4.1/",true); server_.send(302,"text/plain","Open arcade");
    } else reply(404,"Not found");
  });
  registered_=true;
}
bool WifiPortal::start() {
  if(running_) return true;
  WiFi.mode(WIFI_AP);
  char suffix[5]; randomHex(suffix,4);
  snprintf(ssid_,sizeof(ssid_),"Blocky-%s",suffix);
  randomPassword(password_,sizeof(password_)-1);
  const IPAddress address(192,168,4,1), mask(255,255,255,0);
  if(!WiFi.softAPConfig(address,address,mask)||!WiFi.softAP(ssid_,password_,1,false,1)) { WiFi.mode(WIFI_OFF); return false; }
  randomHex(token_,32);
  routes();
  dns_.start(53,"*",WiFi.softAPIP());
  server_.begin();
  resetUpload();
  started_=millis(); exit_=false; running_=true;
  return true;
}
void WifiPortal::stop() {
  if(!running_) return;
  installer_.abort(); resetUpload();
  server_.stop(); dns_.stop();
  WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF);
  running_=false; exit_=false; token_[0]=0; password_[0]=0;
}
bool WifiPortal::poll() {
  if(!running_||exit_||uint32_t(millis()-started_)>=SessionMs) return false;
  dns_.processNextRequest(); server_.handleClient();
  return !exit_;
}
void WifiPortal::session() {
  if(!running_||!localHost()) { reply(403,"Local session required"); return; }
  String json;
  json.reserve(2800);
  json="{\"token\":\""; json+=token_;
  json+="\",\"mounted\":"; json+=catalog_.mounted()?"true":"false";
  json+=",\"free\":"; json+=String(catalog_.freeBytes());
  json+=",\"limits\":{\"minBytes\":"; json+=String(unsigned(package::HeaderBytes+1));
  json+=",\"maxBytes\":"; json+=String(unsigned(package::MaxBytes));
  json+=",\"slots\":"; json+=String(unsigned(IInstalledCatalog::Slots));
  json+="},\"games\":[";
  bool first=true;
  for(uint8_t slot=0;slot<IInstalledCatalog::Slots;++slot) {
    const auto& e=catalog_.entry(slot);
    if(!e.valid) continue;
    if(!first) json+=',';
    first=false;
    json+="{\"id\":\""; json+=e.manifest.id; json+="\",\"title\":\""; json+=escaped(e.manifest.worlds[0].title);
    json+="\",\"version\":"; json+=String(e.manifest.version);
    json+=",\"worlds\":"; json+=String(unsigned(e.manifest.count)); json+='}';
  }
  json+="]}";
  server_.sendHeader("Cache-Control","no-store"); server_.send(200,"application/json",json);
}
void WifiPortal::resetUpload() {
  uploadStarted_=uploadEnded_=uploadOk_=false;
  uploadError_="No package received";
}
void WifiPortal::receive() {
  const auto& part=server_.upload();
  switch(part.status) {
    case UPLOAD_FILE_START: {
      if(uploadStarted_) { installer_.abort(); uploadOk_=false; uploadError_="Only one package per request"; return; }
      uploadStarted_=true;
      if(!authorized()) { uploadError_="Session authorization required"; return; }
      size_t size=0;
      if(part.name!="package"||!parseLength(server_.header("X-Arcade-Length"),size)) { uploadError_="Invalid package length"; return; }
      uploadOk_=installer_.beginUpload(size); uploadError_=uploadOk_?"":installer_.error(); break;
    }
    case UPLOAD_FILE_WRITE:
      if(uploadOk_&&part.currentSize&&!installer_.append(part.buf,part.currentSize)) {
        uploadOk_=false; uploadError_=installer_.error(); installer_.abort();
      }
      break;
    case UPLOAD_FILE_END: uploadEnded_=true; break;
    case UPLOAD_FILE_ABORTED: installer_.abort(); resetUpload(); break;
    default: break;
  }
}
void WifiPortal::complete() {
  if(!authorized()) { installer_.abort(); resetUpload(); reply(403,"Session authorization required"); return; }
  if(!uploadStarted_||!uploadEnded_||!uploadOk_) {
    const char* reason=uploadError_; installer_.abort(); resetUpload();
    reply(400,*reason?reason:"Incomplete upload"); return;
  }
  const bool ok=installer_.finish(validator_);
  const char* message=ok?"Installed. Your game is ready in the arcade menu.":installer_.error();
  resetUpload(); reply(ok?200:400,message);
}
void WifiPortal::mutate(bool revert) {
  if(!authorized()) { reply(403,"Session authorization required"); return; }
  const String id=server_.arg("id");
  if(!validWorldId(id.c_str(),id.length())||id.length()>package::MaxPackageId) { reply(400,"Invalid package ID"); return; }
  const bool ok=revert?installer_.rollback(id.c_str()):installer_.remove(id.c_str());
  reply(ok?200:400,ok?(revert?"Previous version restored":"Game deleted; high scores retained"):installer_.error());
}
}
#endif
