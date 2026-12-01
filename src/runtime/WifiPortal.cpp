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
  char suffix[5]; randomHex(suffix,4);
  snprintf(ssid_,sizeof(ssid_),"Blocky-%s",suffix);
  randomHex(password_,12); randomHex(token_,32);
  WiFi.mode(WIFI_AP);
  if(!WiFi.softAP(ssid_,password_,1,false,1)) { WiFi.mode(WIFI_OFF); return false; }
  routes();
  dns_.start(53,"*",WiFi.softAPIP());
  server_.begin();
  resetUpload();
  started_=millis(); exit_=false; running_=true;
  return true;
}
void WifiPortal::stop() {
  if(!running_) return;
  store_.abort(); resetUpload();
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
  json+="\",\"mounted\":"; json+=store_.mounted()?"true":"false";
  json+=",\"free\":"; json+=String(store_.freeBytes()); json+=",\"games\":[";
  bool first=true;
  for(uint8_t slot=0;slot<PackageStore::Slots;++slot) {
    const auto& e=store_.entry(slot);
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
      if(uploadStarted_) { store_.abort(); uploadOk_=false; uploadError_="Only one package per request"; return; }
      uploadStarted_=true;
      if(!authorized()) { uploadError_="Session authorization required"; return; }
      size_t size=0;
      if(part.name!="package"||!parseLength(server_.header("X-Arcade-Length"),size)) { uploadError_="Invalid package length"; return; }
      uploadOk_=store_.beginUpload(size); uploadError_=uploadOk_?"":store_.error(); break;
    }
    case UPLOAD_FILE_WRITE:
      if(uploadOk_&&part.currentSize&&!store_.append(part.buf,part.currentSize)) {
        uploadOk_=false; uploadError_=store_.error(); store_.abort();
      }
      break;
    case UPLOAD_FILE_END: uploadEnded_=true; break;
    case UPLOAD_FILE_ABORTED: store_.abort(); resetUpload(); break;
    default: break;
  }
}
void WifiPortal::complete() {
  if(!authorized()) { store_.abort(); resetUpload(); reply(403,"Session authorization required"); return; }
  if(!uploadStarted_||!uploadEnded_||!uploadOk_) {
    const char* reason=uploadError_; store_.abort(); resetUpload();
    reply(400,*reason?reason:"Incomplete upload"); return;
  }
  const bool ok=store_.finish(validator_);
  const char* message=ok?"Installed. Your game is ready in the arcade menu.":store_.error();
  resetUpload(); reply(ok?200:400,message);
}
void WifiPortal::mutate(bool revert) {
  if(!authorized()) { reply(403,"Session authorization required"); return; }
  const String id=server_.arg("id");
  if(!validWorldId(id.c_str(),id.length())||id.length()>package::MaxPackageId) { reply(400,"Invalid package ID"); return; }
  const bool ok=revert?store_.rollback(id.c_str()):store_.remove(id.c_str());
  reply(ok?200:400,ok?(revert?"Previous version restored":"Game removed; records retained"):store_.error());
}
}
#endif
