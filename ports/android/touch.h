#pragma once
#include <QDataStream>
#include <QPainter>
#include <QTouchEvent>
#include "title.h"
#include "../../build/mobile.inc"

inline void insertArtwork(Title &title){
  auto data=qUncompress(build_insert_dat,build_insert_dat_len);
  QDataStream s(data);
  s.setVersion(QDataStream::Qt_6_0);
  s>>title.rom>>title.vram;
  title.floor.resize(640);title.sky.resize(96);
  for(auto &i:title.floor)s>>i;
  for(auto &i:title.sky)s>>i;
  check(s.status()==QDataStream::Ok && s.atEnd(),"Title artwork");
}

struct TouchPad {
  QImage sheet=QImage::fromData(build_buttons_png,build_buttons_png_len).convertToFormat(QImage::Format_ARGB32);
  int direction=0;
  bool jump=false;
  TouchPad(){
    for(int y=0;y<sheet.height();y++)
      for(int x=0;x<sheet.width();x++)
        if(sheet.pixel(x,y)==0xff0094ff || sheet.pixel(x,y)==0xff004a7f)sheet.setPixel(x,y,0);
  }
  struct Layout{
    QRectF pad,button,pause;
    Layout(QSize size){
      double unit=std::min(size.height()/240.,size.width()/224.);
      pad={14*unit,size.height()-92*unit,80*unit,80*unit};
      button={size.width()-94*unit,pad.top(),pad.width(),pad.height()};
      pause={size.width()-42*unit,10*unit,20*unit,20*unit};
    }
    int hit(QPointF pos)const{
      double r=pad.width()/2;
      auto d=pos-pad.center();
      if(QLineF(pos,pause.center()).length()<r*.76)return 6;
      if(QLineF(pos,button.center()).length()<r)return 5;
      if(QLineF(pos,pad.center()).length()>r*1.1 || QLineF(pos,pad.center()).length()<r*.18)return 0;
      if(std::abs(d.x())>std::abs(d.y()))return d.x()<0?1:3;
      return d.y()>0?2:4;
    }
  };
  void paint(QPainter &p,QSize size)const{
    Layout l(size);
    p.save();p.setOpacity(direction?.83:.58);
    p.drawImage(l.pad,sheet,QRectF(8+73*direction,8,64,64));
    p.setOpacity(jump?.83:.53);
    p.drawImage(l.button,sheet,QRectF(jump?65:8,78,48,48));
    p.setOpacity(.9);p.drawImage(l.pause,sheet,QRectF(8,132,16,16));p.restore();
  }
};
