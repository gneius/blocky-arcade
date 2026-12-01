#pragma once
#include <filesystem>
#include <fstream>
#include <memory>
#include <cstdint>
namespace fs {
inline bool failNextWrite=false;
class File {
  struct Handle {
    std::filesystem::path path;
    std::fstream stream;
    bool directory=false;
  };
  std::shared_ptr<Handle> handle_;
public:
  File()=default;
  File(const std::filesystem::path& p,const char* mode):handle_(std::make_shared<Handle>()) {
    handle_->path=p;handle_->directory=std::filesystem::is_directory(p);
    if(!handle_->directory)handle_->stream.open(p,std::ios::binary|
      (mode[0]=='w'?std::ios::out|std::ios::trunc:std::ios::in));
  }
  explicit operator bool()const{return handle_&&(handle_->directory||handle_->stream.is_open());}
  bool isDirectory()const{return handle_&&handle_->directory;}
  size_t read(uint8_t* dst,size_t n){
    if(!*this||isDirectory())return 0;
    handle_->stream.read(reinterpret_cast<char*>(dst),static_cast<std::streamsize>(n));
    return static_cast<size_t>(handle_->stream.gcount());
  }
  size_t write(const uint8_t* data,size_t n){
    if(failNextWrite){failNextWrite=false;return 0;}
    if(!*this||isDirectory())return 0;
    handle_->stream.write(reinterpret_cast<const char*>(data),static_cast<std::streamsize>(n));
    return handle_->stream?n:0;
  }
  size_t write(uint8_t value){return write(&value,1);}
  bool seek(size_t pos){
    if(!*this||isDirectory())return false;
    handle_->stream.clear();handle_->stream.seekg(static_cast<std::streamoff>(pos));return bool(handle_->stream);
  }
  size_t size()const{
    if(!*this||isDirectory())return 0;
    std::error_code ec;auto size=std::filesystem::file_size(handle_->path,ec);
    return ec?0:static_cast<size_t>(size);
  }
  void flush(){if(*this&&!isDirectory())handle_->stream.flush();}
  void close(){if(handle_&&handle_->stream.is_open())handle_->stream.close();handle_.reset();}
};
}
