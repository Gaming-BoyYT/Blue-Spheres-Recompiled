#include "touch.h"
int main() {
  Title actual, expected;
  insertArtwork(actual);
  expected.loadTitle(rom("test roms/Sonic & Knuckles.zip"));
  for (int t = 0; t < 320; t++) {
    actual.tick = expected.tick = t;
    check(actual.draw(0, -1, true) == expected.draw(0, -1, true),
          "Title mismatch");
  }
  actual.tick = 0;
  actual.draw(0, -1, true).scaled(856, 480).save("build/android-insert.png");
  TouchPad pad;
  for (auto size : {QSize(2400,1080), QSize(1920,1080), QSize(720,360), QSize(640,480)}) {
    TouchPad::Layout layout(size);
    check(layout.button.size()==layout.pad.size() && layout.pad.width()>size.height()*64/240., "Equal larger targets");
    check(QRectF(QPointF(),size).contains(layout.pause) && layout.hit(layout.pause.center())==6, "Pause visible");
    check(layout.hit(layout.pad.center())==0 && layout.hit(layout.button.center())==5, "Neutral and jump");
    int extra=qRound(120.*size.width()/size.height())-160;
    auto frame=actual.draw(0,-1,true,{},0,extra);
    check(frame.width()==320+2*extra,"Expanded title");
  }
  QImage frame("build/duo.png");
  check(!frame.isNull(), "No gameplay capture");
  TouchPad::Layout l(frame.size());
  auto center = l.pad.center();
  check(l.hit(center + QPointF(-32, 0)) == 1 &&
            l.hit(center + QPointF(32, 0)) == 3 &&
            l.hit(center + QPointF(0, -32)) == 4 &&
            l.hit(l.button.center()) == 5 && l.hit(l.pause.center()) == 6,
        "controls");
  pad.direction = 3;
  QPainter p(&frame);
  pad.paint(p, frame.size());
  p.end();
  frame.save("build/android-pad.png");
  puts("320 title frames and control hit tests passed");
}
