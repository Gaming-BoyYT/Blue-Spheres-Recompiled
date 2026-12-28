#pragma once
#include <QSplashScreen>
#include <QScreen>
#include <QPainter>
#include "../../build/branding.inc"

inline QPixmap startupCard() {
  QPixmap card(560,282);
  card.fill(Qt::white);
  QPainter p(&card);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  QLinearGradient steel(0,0,560,0);
  steel.setColorAt(0,QColor("#838486"));
  steel.setColorAt(.35,QColor("#f5f6f6"));
  steel.setColorAt(.77,QColor("#77787a"));
  steel.setColorAt(1,QColor("#dedede"));
  p.fillRect(0,32,560,156,steel);
  QLinearGradient red(0,36,560,160);
  red.setColorAt(0,QColor("#800c18"));
  red.setColorAt(.4,QColor("#d31922"));
  red.setColorAt(.78,QColor("#73101a"));
  red.setColorAt(1,QColor("#be101e"));
  p.fillRect(0,38,560,144,red);
  QImage logo=QImage::fromData(assets_wordmark_png,assets_wordmark_png_len);
  p.drawImage(QRectF(22,19,516,516.*logo.height()/logo.width()),logo);
  p.setPen(QColor("#606064"));
  QFont font=p.font();font.setPixelSize(11);p.setFont(font);
  p.drawText(19,239,"© 1994 SEGA");
  p.drawText(19,256,"2026 GBP");
  p.drawText(QRect(196,232,344,26),Qt::AlignRight|Qt::AlignVCenter,"Starting Blue Spheres…");
  p.setPen(QColor("#99999b"));p.drawRect(0,0,559,281);
  return card;
}
