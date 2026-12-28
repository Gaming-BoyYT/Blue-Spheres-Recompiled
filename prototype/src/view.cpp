#include "view.h"
#include <cmath>
void label(QPainter &p, int y, int size, QString t, QColor c) {
  QFont f("DejaVu Sans");
  f.setWeight(QFont::Black);
  f.setPixelSize(size);
  f.setItalic(true);
  p.setFont(f);
  QRect r(0, y, 960, size + 14);
  p.setPen(QColor("#110d40"));
  p.drawText(r.translated(3, 4), Qt::AlignCenter, t);
  p.setPen(c);
  p.drawText(r, Qt::AlignCenter, t);
}
void orb(QPainter &p, double x, double y, double r, int tile) {
  QColor c = QColor(std::array<const char *, 6>{
      "#23eddd", "#fa1d43", "#176aff", "#dad7ff", "#ffcf16", "#ffda04"}[tile]);
  p.setPen(Qt::NoPen);
  p.setBrush(QColor(10, 0, 40, 100));
  p.drawEllipse(QPointF(x, y), r, .32 * r);
  if (tile == 4) {
    p.setPen(QPen(c, r * .26));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(x, y - r), .58 * r, .85 * r);
    return;
  }
  QRadialGradient g(x, y - r, r, x - r * .38, y - r * 1.4);
  g.setColorAt(0, Qt::white);
  g.setColorAt(.18, c.lighter(145));
  g.setColorAt(.53, c);
  g.setColorAt(.91, c.darker(290));
  g.setColorAt(1, c);
  p.setBrush(g);
  p.drawEllipse(QPointF(x, y - r), r, r);
}
#ifndef NATIVE_TEST
void scene(QPainter &p, Game &g, unsigned level, const PlayerArt &art) {
  double a = (g.dir + (g.spin ? g.turn * (16 - g.spin) / 16. : 0)) * M_PI_2,
         u = cos(a), v = sin(a);
  double t = g.travel / 65536. * (g.back ? -1 : 1), x = g.x + t * u,
         y = g.y + t * v;
  QImage floor(480, 270, QImage::Format_RGB32);
  for (int j = 0; j < 270; j++) {
    QRgb *row = (QRgb *)floor.scanLine(j);
    for (int i = 0; i < 480; i++) {
      double lateral = (i - 240) / 180., h = j - 57 - lateral * lateral * 22;
      if (h < 25) {
        row[i] = qRgb(21 + j / 2, 13 + j / 3, 70 + j);
        continue;
      }
      double z = 520 / h - 3, w = lateral * (z + 3);
      int parity = (int(std::floor(x + u * z - v * w + .5)) ^
                    int(std::floor(y + v * z + u * w + .5))) &
                   1;
      row[i] = parity ? qRgb(32, 124, 189) : qRgb(99, 218, 231);
    }
  }
  p.drawImage(QRect(0, 0, 960, 540), floor);
  p.setPen(Qt::white);
  for (int i = 1; i < 75; i++)
    p.drawPoint((i * 337 + int(a * 151) + 960) % 960, i * i % 143);
  struct Ball {
    double z, w;
    int tile;
  };
  std::vector<Ball> balls;
  for (int j = -15; j <= 16; j++)
    for (int i = -15; i <= 16; i++) {
      double dx = g.x + i - x, dy = g.y + j - y, z = u * dx + v * dy,
             w = u * dy - v * dx;
      int tile = g.board.at(g.x + i, g.y + j);
      if (tile && z > -.5 && z < 14 && fabs(w) < 1.6 * (z + 3))
        balls.push_back({z, w, tile});
    }
  std::sort(balls.begin(), balls.end(),
            [](auto a, auto b) { return a.z > b.z; });
  for (auto [z, w, tile] : balls) {
    double l = w / (z + 3);
    orb(p, 480 + 360 * l, 114 + 1040 / (z + 3) + 44 * l * l, 105 / (z + 3),
        tile);
  }
  int frame =
      art.sequence.at((g.air ? 14 : 0) + (g.running ? g.phase / 256 : 12));
  p.drawImage(QRect(384, 322 + g.height / 110000, 192, 192),
              art.frame.at(frame));
  label(p, 9, 23,
        QString("BLUE   %1          LEVEL   %2          RINGS   %3 / %4")
            .arg(g.board.blue())
            .arg(level + 1)
            .arg(g.rings)
            .arg(g.board.target),
        QColor("#ffe45b"));
  if (!g.running)
    label(p, 195, 32, "PRESS UP TO START");
  if (g.result) {
    label(p, 180, 48,
          g.result < 0                ? "TRY AGAIN"
          : g.rings >= g.board.target ? "PERFECT!"
                                      : "STAGE CLEAR",
          Qt::yellow);
    label(p, 253, 22, "ENTER TO CONTINUE");
  }
}

#endif
