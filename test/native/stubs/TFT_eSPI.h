#pragma once
#include "Arduino.h"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#define TFT_BLACK 0x0000
#define TFT_RED 0xF800
#define TFT_WHITE 0xFFFF
class TFT_eSPI{
public:
 void init(){}
 void setRotation(uint8_t r){rotation_=r;}
 void invertDisplay(bool){}
 void fillScreen(uint16_t){}
 void writecommand(uint8_t){}
 int width()const{return (rotation_&1)?240:135;}
 int height()const{return (rotation_&1)?135:240;}
 void setTextColor(uint16_t,uint16_t){}
 void drawCentreString(const char*,int,int,int){}
private:
 uint8_t rotation_=3;
};
class TFT_eSprite{
public:
 struct Label{std::string text;int x,y,font,align;uint16_t color,bg;};
 explicit TFT_eSprite(TFT_eSPI*){}
 void setColorDepth(int){}
 void* createSprite(int w,int h){w_=w;h_=h;pixels_.assign(w*h,0);return pixels_.data();}
 void pushSprite(int,int){}
 void deleteSprite(){pixels_.clear();pixels_.shrink_to_fit();w_=h_=0;labels_.clear();}
 void fillSprite(uint16_t c){std::fill(pixels_.begin(),pixels_.end(),c);labels_.clear();}
 void fillRect(int x,int y,int w,int h,uint16_t c){
   if(w<=0||h<=0)return;
   for(int yy=std::max(0,y); yy<std::min(h_,y+h);++yy)
     for(int xx=std::max(0,x);xx<std::min(w_,x+w);++xx)pixels_[yy*w_+xx]=c;
 }
 void drawPixel(int x,int y,uint16_t c){if(x>=0&&y>=0&&x<w_&&y<h_)pixels_[y*w_+x]=c;}
 void drawLine(int x0,int y0,int x1,int y1,uint16_t c){
   const int dx=std::abs(x1-x0),sx=x0<x1?1:-1;
   const int dy=-std::abs(y1-y0),sy=y0<y1?1:-1;
   int error=dx+dy;
   for(;;){
     drawPixel(x0,y0,c);
     if(x0==x1&&y0==y1)break;
     const int twice=2*error;
     if(twice>=dy){error+=dy;x0+=sx;}
     if(twice<=dx){error+=dx;y0+=sy;}
   }
 }
 void drawFastHLine(int x,int y,int w,uint16_t c){fillRect(x,y,w,1,c);}
 void drawFastVLine(int x,int y,int h,uint16_t c){fillRect(x,y,1,h,c);}
 void drawRect(int x,int y,int w,int h,uint16_t c){drawFastHLine(x,y,w,c);drawFastHLine(x,y+h-1,w,c);drawFastVLine(x,y,h,c);drawFastVLine(x+w-1,y,h,c);}
 void setTextColor(uint16_t c,uint16_t bg){fg_=c;bg_=bg;}
 void drawString(const char*s,int x,int y,int font){labels_.push_back({s,x,y,font,0,fg_,bg_});}
 void drawCentreString(const char*s,int x,int y,int font){labels_.push_back({s,x,y,font,1,fg_,bg_});}
 void drawRightString(const char*s,int x,int y,int font){labels_.push_back({s,x,y,font,2,fg_,bg_});}
 const std::vector<uint16_t>& pixels()const{return pixels_;}
 const std::vector<Label>& labels()const{return labels_;}
 void fillCircle(int x,int y,int radius,uint16_t color){
   for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)
     if(dx*dx+dy*dy<=radius*radius)drawPixel(x+dx,y+dy,color);
 }
 void drawCircle(int x,int y,int radius,uint16_t color){
   int dx=radius,dy=0,error=1-radius;
   while(dx>=dy){
     drawPixel(x+dx,y+dy,color);drawPixel(x+dy,y+dx,color);
     drawPixel(x-dy,y+dx,color);drawPixel(x-dx,y+dy,color);
     drawPixel(x-dx,y-dy,color);drawPixel(x-dy,y-dx,color);
     drawPixel(x+dy,y-dx,color);drawPixel(x+dx,y-dy,color);
     ++dy;if(error<0)error+=2*dy+1;else{--dx;error+=2*(dy-dx)+1;}
   }
 }
 void save(const std::string& prefix)const{
   std::ofstream p(prefix+".ppm",std::ios::binary);
   p<<"P6\n"<<w_<<" "<<h_<<"\n255\n";
   for(uint16_t c:pixels_){
     char v[3]={char(((c>>11)&31)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)};
     p.write(v,3);
   }
   std::ofstream t(prefix+".txt");
   for(const auto&l:labels_)t<<l.align<<"|"<<l.x<<"|"<<l.y<<"|"<<l.font<<"|"<<l.color<<"|"<<l.text<<"\n";
 }
private:
 int w_=0,h_=0;
 uint16_t fg_=TFT_WHITE,bg_=TFT_BLACK;
 std::vector<uint16_t>pixels_;
 std::vector<Label>labels_;
};
