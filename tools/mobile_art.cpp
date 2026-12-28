#include "title.h"
#include <QDataStream>
#include <QPainter>
int main() {
  auto source = rom("test roms/Sonic & Knuckles.zip");
  chunks(source);
  Title t;
  t.loadTitle(source);
  // Only the graphics and tables used by the pre-insertion title.
  Bytes sparse(0x189000, 0);
  auto keep = [&](int pos, int length) {
    sparse.replace(pos, length, source.mid(pos, length));
  };
  keep(0x4cb36, 128);
  keep(0x4d976, 16);
  keep(0x4da04, 0x2c);
  keep(0x4da68, 22);
  keep(0x188e7c, 0xa2);
  keep(0x5b566, 0xec);
  Bytes data;
  QDataStream s(&data, QIODevice::WriteOnly);
  s.setVersion(QDataStream::Qt_6_0);
  s << sparse << t.vram;
  for (int i : t.floor)
    s << i;
  for (int i : t.sky)
    s << i;
  QFile f("build/insert.dat");
  check(f.open(QIODevice::WriteOnly), "output");
  f.write(qCompress(data, 9));
  f.close();
  QImage star("assets/star.png");
  check(star.scaled(192,192,Qt::KeepAspectRatio,Qt::SmoothTransformation).save("build/icon.png"),"icon");
  check(star.scaled(256,256,Qt::KeepAspectRatio,Qt::SmoothTransformation).save("build/star.ico"),"Windows icon");
  QImage sheet("build/buttons.png");
  check(sheet.size() == QSize(400, 161), "controls");
}
