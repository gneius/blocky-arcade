#pragma once
#include "FS.h"
class LittleFSStub {
  std::filesystem::path root_;
  bool mounted_=false;
  std::filesystem::path path(const char* p)const{return root_/std::filesystem::path(p).relative_path();}
public:
  bool failNextRename=false,failNextRemove=false;
  void setRoot(const std::filesystem::path& p){root_=p;mounted_=false;failNextRename=failNextRemove=fs::failNextWrite=false;}
  bool begin(bool formatOnFail=false,const char* ="/littlefs",uint8_t=4,const char* ="storage"){
    if(!std::filesystem::is_directory(root_)&&formatOnFail)std::filesystem::create_directories(root_);
    return mounted_=std::filesystem::is_directory(root_);
  }
  bool exists(const char* p)const{return mounted_&&std::filesystem::exists(path(p));}
  bool mkdir(const char* p){return mounted_&&std::filesystem::create_directory(path(p));}
  fs::File open(const char* p,const char* mode="r"){return mounted_?fs::File(path(p),mode):fs::File{};}
  bool remove(const char* p){
    if(failNextRemove){failNextRemove=false;return false;}
    return mounted_&&std::filesystem::remove(path(p));
  }
  bool rename(const char* a,const char* b){
    if(failNextRename){failNextRename=false;return false;}
    std::error_code ec;std::filesystem::rename(path(a),path(b),ec);return !ec;
  }
  size_t totalBytes()const{return mounted_?1024*1024:0;}
  size_t usedBytes()const{
    size_t size=0;
    if(mounted_)for(const auto& e:std::filesystem::recursive_directory_iterator(root_))
      if(e.is_regular_file())size+=e.file_size();
    return size;
  }
};
inline LittleFSStub LittleFS;
