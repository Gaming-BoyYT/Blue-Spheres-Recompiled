int fade = 0, pauseRow = -1;
bool entering = false, settingsFade = false;
void transition(bool stage) {
  entering = stage;
  fade = 1;
  pauseRow = -1;
  debt = 0;
  lastTick = elapsed.nsecsElapsed();
}
void advanceFade() {
  if (++fade == 23) {
    if (settingsFade) {
      screen = screen == 2 ? 0 : 2;
      settingsFade = false;
    } else if (entering)
      reset();
    else if (screen == 1 && game.result > 0) {
      showTitle(Title::Results);
      title.perfect = game.m.re442 == 0;
      title.vram.replace(0x3b80, 4096, kos(base, 0x15bac0, 4096));
    } else if (title.mode == Title::Results) {
      if (choice.campaign)
        choice.level = (choice.level + (title.perfect ? 10 : 1)) % 128016000;
      showTitle(Title::Locked);
    } else
      showTitle(Title::Ready);
    fade = -22;
  }
}
// Pal_AddColor2 and Pal_DecColor2 on expanded Genesis RGB.
void applyFade(QImage &frame) {
  if (!fade)
    return;
  int low = std::max(0, 7 - (22 + fade + 2) / 3) * 255 / 7;
  for (int y = 0; y < frame.height(); ++y) {
    auto row = reinterpret_cast<QRgb *>(frame.scanLine(y));
    for (int x = 0; x < frame.width(); ++x) {
      int steps = fade;
      auto channel = [&](int c) {
        if (fade < 0)
          return std::max(c, low);
        int value = (c * 7 + 127) / 255, add = std::min(steps, 7 - value);
        steps -= add;
        return (value + add) * 255 / 7;
      };
      int r = channel(qRed(row[x]));
      int g = channel(qGreen(row[x]));
      int b = channel(qBlue(row[x]));
      row[x] = qRgb(r, g, b);
    }
  }
}
void pauseKey(int key) {
  if (key == Qt::Key_Escape)
    pauseRow = pauseRow < 0 ? 0 : -1;
  else if (key == Qt::Key_Up || key == Qt::Key_Down)
    pauseRow ^= 1;
  else if (key == Qt::Key_Return || key == Qt::Key_Enter) {
    if (pauseRow == 1)
      transition(false);
    pauseRow = -1;
  }
  audio.pause(pauseRow >= 0);
  debt = 0;
  lastTick = elapsed.nsecsElapsed();
  update();
}
