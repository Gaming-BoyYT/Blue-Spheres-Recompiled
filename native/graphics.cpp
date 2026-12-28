#include "graphics.h"
#include "game.h"
#include "player.h"
#include <QPainter>
#include <QtEndian>
#include <array>
#include <cmath>
#include <numbers>
// MSB-first streams for the special stage art and name tables.
struct Bits {
  const Bytes &data;
  int pos;
  int get(int n) {
    int v = 0;
    while (n--) {
      int i = pos++;
      v = v * 2 + ((data.at(i / 8) >> (7 - i % 8)) & 1);
    }
    return v;
  }
};
void Graphics::nemesis(int p, int dest) {
  int header = word(p);
  p += 2;
  int end = dest + (header & 32767) * 32;
  check(end <= 65536, "VRAM overflow");
  int table[512] = {}, color = 0;
  while (byte(p) != 255) {
    int code = byte(p++);
    if (code & 128) {
      color = code & 15;
      continue;
    }
    table[(1 << (code & 15)) + byte(p++)] = ((1 + (code >> 4)) << 4) | color;
  }
  Bits in{rom, 8 * (p + 1)};
  int run = 0;
  for (int i = dest; i < end; i++) {
    int pair = 0;
    for (int j = 0; j < 2; j++) {
      if (!run) {
        int path = 1;
        while (!table[path] && path != 127) {
          check(path < 256, "Nemesis code");
          path = path * 2 + in.get(1);
        }
        int token = path == 127 ? in.get(7) + 16 : table[path];
        run = token >> 4;
        color = token & 15;
      }
      pair = pair * 16 + color;
      --run;
    }
    if (header & 32768 && i >= dest + 4)
      pair ^= vram.at(i - 4);
    vram[i] = char(pair);
  }
}
std::vector<int> Graphics::enigma(int p, int base) {
  int n = byte(p), mask = byte(p + 1), inc = word(p + 2) + base,
      common = word(p + 4) + base;
  Bits in{rom, (p + 6) * 8};
  std::vector<int> out;
  auto literal = [&] {
    int flags = 0;
    for (int i = 4; i >= 0; i--)
      if (mask & (1 << i))
        flags |= in.get(1) << (11 + i);
    return base + flags + in.get(n);
  };
  for (;;) {
    int mode = in.get(1) ? 4 + in.get(2) : in.get(1);
    int count = in.get(4) + 1;
    if (mode == 7 && count == 16)
      return out;
    check(out.size() < 65536, "Enigma length");
    int v = mode >= 4 && mode != 7 ? literal() : 0;
    while (count--) {
      out.push_back(mode == 0   ? inc++
                    : mode == 1 ? common
                    : mode == 7 ? literal()
                                : v);
      v += (mode == 5) - (mode == 6);
    }
  }
}
void Graphics::load(const Bytes &b) {
  rom = b;
  vram = Bytes(65536, 0);
  // $82A6-$8396. Destination byte addresses from the VDP write commands.
  for (int pc :
       {0x82a6, 0x82e8, 0x82fc, 0x8310, 0x8324, 0x8338, 0x834c, 0x836e, 0x8382})
    nemesis(ptr(pc + 12), (word(pc + 2) & 16383) | ((word(pc + 4) & 3) << 14));
  floor = enigma(0xaef54, 0);
  sky = enigma(0xaedb0, 0x459b);
  projection = kos(rom, 0xb2e36, 21692);
  check(floor.size() >= 9 * 1120 && sky.size() == 2048, "Plane dimensions");
}
namespace {
// The ROM encodes two forward half-steps and seven 11.25-degree turns.
// Fit the inverse projection to the tile boundaries in these maps. The
// horizon is the zero of the discriminant, and scale is pixels per cell.
// Cache ink indices so palette animation is shared with the original plane.
using SidePlanes = std::array<std::array<unsigned char, 224 * 384>, 9>;
const SidePlanes &sidePlanes() {
  static const SidePlanes planes = [] {
    SidePlanes result{};
    for (int m = 0; m < 9; m++) {
      double theta = std::max(0, m - 1) * std::numbers::pi / 16;
      double cs = std::cos(theta), sn = std::sin(theta);
      for (int j = 0; j < 224; j++)
        for (int i = 0; i < 384; i++) {
          double x = (160.5 + i % 192) * (i < 192 ? -1 : 1), y = j + .5;
          double d = (y - 29.41046) * (796.85555 - y) - x * x;
          if (d <= 0)
            continue;
          double scale = 29.15231 + .2073809 * y + .1314905 * std::sqrt(d);
          double u = x / scale,
                 v = (.73781446 * y - 261.650365) / scale + 1.39438775;
          int ink;
          if (m < 2) {
            int phase =
                int(std::floor(4 * v - .5 * m)) + 4 * int(std::floor(u));
            ink = 8 + (phase & 7);
          } else {
            int cell = int(std::floor(u * cs - v * sn)) +
                       int(std::floor(v * cs + u * sn));
            ink = (cell & 1) ? 11 : 15;
          }
          result[m][j * 384 + i] = ink;
        }
    }
    return result;
  }();
  return planes;
}
} // namespace
QImage Graphics::render(const Game &g, const PlayerArt &art, unsigned level,
                        bool wide, bool paused, int extra) const {
  // $98F0 Draw_SSSprites, $87DA Rotate_SSPal and $881A Update_SSMap
  const int border = wide ? std::clamp(extra,0,192) : 0;
  int a = g.m.re426, X = g.m.re422, Y = g.m.re424;
  bool horizontal = a & 64;
  int along = horizontal ? X : Y, side = horizontal ? Y : X;
  int phase = along + (side & 256) + (horizontal ? 256 : 0);
  if (!(a & 128)) {
    phase = 31 - phase;
    if (phase & 224)
      along += 256;
  }
  int frame = (phase & 480) >> 5;
  int angle = (a & 56) >> 3, anim = angle ? 15 + angle : frame;
  int id = (level * 5 + 2) % 126;
  int pal = ptr(0x88ba + 16 * (id & 7)) + (id & 8 ? 0x130 : 0);
  QRgb colors[64];
  for (int i = 0; i < 64; i++) {
    int addr = 0x896e + 2 * i;
    if (i >= 56)
      addr = pal + 16 - (frame & 14) + 2 * (i - 56);
    if (i >= 40 && i <= 42)
      addr = pal + 32 + 2 * (i - 40);
    int v = word(addr);
    colors[i] = qRgb((v & 14) * 255 / 14, ((v >> 4) & 14) * 255 / 14,
                     ((v >> 8) & 14) * 255 / 14);
  }
  QImage out(320 + 2 * border, 224, QImage::Format_RGB32);
  out.fill(colors[40]);

  auto tile = [&](int attr, int x, int y) {
    x += border;
    for (int j = 0; j < 8; j++) {
      if (y + j < 0 || y + j >= 224)
        continue;
      auto row = (QRgb *)out.scanLine(y + j);
      for (int i = 0; i < 8; i++) {
        if (x + i < 0 || x + i >= out.width())
          continue;
        int u = (attr & 2048) ? 7 - i : i, v = (attr & 4096) ? 7 - j : j;
        int c =
            (vram.at((attr & 2047) * 32 + 4 * v + u / 2) >> (u % 2 ? 0 : 4)) &
            15;
        if ((attr & 2047) >= 0x7a0 && (attr & 2047) < 0x7b0 && c == 15)
          row[x + i] = 0xff000000 | ((row[x + i] >> 1) & 0x7f7f7f);
        else if (c)
          row[x + i] = colors[((attr >> 9) & 48) + c];
      }
    }
  };
  for (int y = 0; y < 29; y++)
    for (int x = -(border+7)/8; x < 40+(border+7)/8; x++)
      tile(sky[((y + (g.skyScroll >> 11)) & 31) * 64 + ((x - a / 2) & 63)],
           8 * x, 8 * y - ((g.skyScroll >> 8) & 7));
  int map = (word(0x88b8 + anim * 8) - 0x5500) / 2;
  for (int y = 3; y < 28; y++)
    for (int x = 0; x < 40; x++)
      if (y != 3 || (x >= 15 && x < 25))
        tile(floor.at(map + 40 * y + x), 8 * x, 8 * y);
  if (wide) {
    const auto &inks = sidePlanes()[map / 1120];
    for (int y = 0; y < 224; y++) {
      auto *row = reinterpret_cast<QRgb *>(out.scanLine(y));
      for (int dx = 0; dx < border; ++dx) {
        auto left = inks[y * 384 + dx], right = inks[y * 384 + 192 + dx];
        if (left)
          row[border-1-dx] = colors[48 + left];
        if (right)
          row[320+border+dx] = colors[48 + right];
      }
    }
  }
  auto sprite = [&](int attr, int size, int x, int y) {
    int w = 1 + (size >> 2), h = 1 + (size & 3);
    for (int i = 0; i < w; i++)
      for (int j = 0; j < h; j++)
        tile(attr + i * h + j, x + 8 * ((attr & 2048) ? w - 1 - i : i),
             y + 8 * ((attr & 4096) ? h - 1 - j : j));
  };
  auto pieces = [&](int p, int attr, int x, int y) {
    int n = word(p);
    p += 2;
    for (int i = 0; i < n; i++, p += 6)
      sprite(attr + word(p + 2), byte(p + 1), x + int16_t(word(p + 4)),
             y + int8_t(byte(p)));
  };
  auto pw = [&](int i) {
    return int(qFromBigEndian<quint16>(projection.constData() + i));
  };
  int proj = pw(4 * anim + 2), dir = 0x98b0 + 16 * (a >> 6);
  double theta = angle * std::numbers::pi / 16;
  double cs = std::cos(theta), sn = std::sin(theta);
  // Sprite table order is front to back. Draw in reverse for software pixels.
  for (int i = 239; i >= 0; i--) {
    int q = proj + 6 * i, k = ((pw(q) & 124) >> 2) - 6;
    int sx = pw(q + 2) - 128, sy = pw(q + 4) - 128;
    if (pw(q) == 0) {
      // The game clears the scale word for culled sprites but retains
      // their projected coordinates. Only infer the missing size bucket.
      if (!wide || (sx >= 0 && sx < 320) || sx < -border - 16 ||
          sx >= 336 + border || sy < 0 || sy >= 240)
        continue;
      double u = i % 15 - 8, v = i / 15 - 6 - (angle ? 0 : (anim & 7) * .125);
      double depth = v * cs - u * sn;
      double size = 27.17 + 8.27 * depth + .2174 * (u * u + v * v);
      k = int(std::round(size)) / 4 - 6;
    }
    if (k < 0 || k >= 16)
      continue;
    int d4 = (word(dir) + (side >> 8) + (i % 15) * word(dir + 4)) & 31;
    int d5 =
        (word(dir + 2) + ((along >> 8) & 255) + (i / 15) * word(dir + 8)) & 31;
    int type = g.board.cells[horizontal ? 32 * d4 + d5 : 32 * d5 + d4];
    if (!type)
      continue;
    if (type == 4)
      k += 16 * ((g.ticks / 8) % 3);
    int entry = 0xa10a + 8 * type, base = ptr(entry);
    pieces(base + word(base + 2 * k), word(entry + 4), sx, sy);
  }
  sprite(word(0x9500), 15, 144, 150);
  if (art.character == 1)
    sprite(word(0x9508), 15, 144, 167);
  QPainter painter(&out);
  auto drawRunner = [&](bool fox, bool follower) {
    int height = follower ? g.jumpHistory[(g.ticks + 1) % 5] : g.height;
    int pose = art.sequence.at((height ? (follower ? 28 : 14) : 0) +
                               (g.running ? g.phase / 256 : 12));
    int y = 118 + (follower ? 17 : 0) + height / 262144;
    const auto &frames = fox                  ? art.fox
                         : art.character == 3 ? art.knuckles
                                              : art.frame;
    painter.drawImage(128 + border, y, frames.at(pose));
    if (fox)
      painter.drawImage(128 + border, y, art.tails.at(1 + (g.tailClock >> 16)));
  };
  drawRunner(art.character == 2, false);
  if (art.character == 1)
    drawRunner(true, true);
  painter.end();
  // Draw_SSNum and Map_SSIcons
  for (int r = 0; r < 2; r++) {
    int x = 16 + 224 * r, value = r ? g.m.re442 : g.board.blue();
    for (int j = 0; j < 3; j++)
      for (int i = 0; i < 8; i++) {
        int attr = word(0x8d2c + 16 * j + 2 * i);
        if (i && i < 7) {
          int digit = (value / (i < 3 ? 100 : i < 5 ? 10 : 1)) % 10;
          attr = word(0x8cb4 + 40 * j + 4 * digit + 2 * ((i - 1) % 2));
        }
        tile(attr, x + 8 * i, 8 + 8 * j);
      }
  }
  pieces(0x8e32, 0xc589, 160, 20);
  // $8E40 two halves of the timed start message.
  if (paused) {
    sprite(0xa6f8, 5, 116, 74);
    sprite(0xaef8, 5, 188, 74);
  } else if (g.ticks < 193) {
    int shift = 16 * std::max(0, g.ticks - 180);
    for (int i = 0; i < 2; i++)
      pieces(0x8f5e + word(0x8f5e + i * 2), 0xa55f, 160 + (i ? shift : -shift),
             104);
  }
  return out;
}
