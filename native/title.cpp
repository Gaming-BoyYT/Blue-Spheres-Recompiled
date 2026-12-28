#include "title.h"
#include <QPainter>
#include <bit>

// $4D5A0, two big-endian words folded in the same order as the 68000.
static unsigned checksum(unsigned value) {
  uint16_t d = 0;
  for (uint16_t w : {uint16_t(value >> 16), uint16_t(value)}) {
    d ^= w;
    d = (d >> 1) ^ ((d & 1) ? 0x8810 : 0);
  }
  return d & 2047;
}
// $4D36A and $4D488. Decimal input represents a split 39-bit field.
QString stageCode(unsigned level, bool single) {
  unsigned checkSum = checksum((level + (single ? 0x7654321 : 0)) & 0x7ffffff);
  uint32_t body = ((level + 0x1234567) & 0x7ffffff) | ((checkSum >> 6) << 27);
  uint64_t high = ((checkSum & 63) | (single ? 64 : 0)) ^ 0x55;
  uint64_t code = (high << 32) | (std::rotr(body, 6) ^ 0xaaaaaaaaU);
  return QString::number(qulonglong(code)).rightJustified(12, '0');
}
std::optional<Choice> readCode(QString digits) {
  digits.remove(' ');
  bool ok = false;
  uint64_t code = digits.toULongLong(&ok);
  if (!ok || digits.size() != 12 || code >> 39)
    return {};
  uint32_t body = std::rotl(uint32_t(code) ^ 0xaaaaaaaaU, 6);
  Choice result{(body - 0x1234567) & 0x7ffffff, !(((code >> 32) ^ 0x55) & 64)};
  if (stageCode(result.level, !result.campaign) != digits)
    return {};
  return result;
}

void Title::loadTitle(const Bytes &b) {
  // BlueSpheresTitle ($4C97E) uses a separate VRAM layout.
  rom = b;
  vram = Bytes(65536, 0);
  nemesis(0xdde34, 0xb7e0);
  nemesis(0x189c7c, 0x32e0);
  vram.replace(0, 0x1fc0, kos(b, 0x187d1c, 0x1fc0));
  vram.replace(0x1fc0, 0x1320, kos(b, 0x188f1e, 0x1320));
  vram.replace(0xa9c0, 0xda0, kos(b, 0x1897de, 0xda0));
  floor = enigma(0x187cb0, 0x2000);
  sky = enigma(0x189c4e, 0x4197);
  check(floor.size() == 640 && sky.size() == 96, "Title maps");
}
QImage Title::draw(unsigned level, int pauseRow, bool wide,
                   const QStringList &rows, int selected, int extra) const {
  int margin = wide && pauseRow < 0 ? extra : 0;
  QImage out(320 + 2 * margin, 224, QImage::Format_RGB32);
  out.fill(Qt::black);
  if (rom.isEmpty()) {
    QPainter p(&out);
    p.setPen(Qt::white);
    QFont font("Monospace");
    font.setPixelSize(15);
    font.setBold(true);
    p.setFont(font);
    QString message = showingNotice() ? notice : QString("INSERT A ROM!");
    int stride = p.fontMetrics().horizontalAdvance(message) + 32;
    for (int x = -(tick * 2 % stride); x < out.width(); x += stride)
      p.drawText(x, 44, message);
    return out;
  }
  bool results = mode == Results;
  Bytes tiles = vram;
  int sonic = 0;
  if (results) {
    // AniSonic $13, ending in a four-frame loop. Sonic_Load_PLC $12CB4.
    int anim = 0x12aa6 + word(0x12aa6 + 38), t = tick / (byte(anim) + 1);
    sonic = byte(anim + 1 + (t < 11 ? t : 7 + (t - 7) % 4));
    int plc = 0x148182 + word(0x148182 + 2 * sonic), dest = 0xd000;
    for (int i = 0; i < word(plc); i++) {
      int d = word(plc + 2 + i * 2), len = ((d >> 12) + 1) * 32;
      tiles.replace(dest, len, rom.mid(0x100000 + (d & 4095) * 32, len));
      dest += len;
    }
  }
  QRgb colors[64];
  for (int i = 0; i < 64; i++) {
    int c = word((results || !rows.empty() ? 0x4de08 : 0x4cb36) + 2 * i);
    colors[i] = qRgb((c & 14) * 255 / 14, ((c >> 4) & 14) * 255 / 14,
                     ((c >> 8) & 14) * 255 / 14);
  }
  QImage *surface = &out;
  auto tile = [&](int t, int x, int y) {
    x += margin;
    for (int j = 0; j < 8; j++)
      for (int i = 0; i < 8; i++) {
        if (x + i < 0 || x + i >= out.width() || y + j < 0 || y + j >= 224)
          continue;
        int u = t & 2048 ? 7 - i : i, v = t & 4096 ? 7 - j : j;
        int index =
            (tiles.at((t & 2047) * 32 + v * 4 + u / 2) >> (u % 2 ? 0 : 4)) & 15;
        if (index)
          surface->setPixel(x + i, y + j, colors[((t >> 9) & 48) + index]);
      }
  };
  auto sprite = [&](int map, int frame, int attr, int x, int y) {
    int p = map + word(map + 2 * frame);
    int count = word(p);
    p += 2;
    for (int k = 0; k < count; k++, p += 6) {
      int width = 1 + (byte(p + 1) >> 2), height = 1 + (byte(p + 1) & 3);
      int t = attr + word(p + 2);
      for (int i = 0; i < width; i++)
        for (int j = 0; j < height; j++)
          tile(t + i * height + j,
               x + int16_t(word(p + 4)) + 8 * ((t & 2048) ? width - 1 - i : i),
               y + int8_t(byte(p)) + 8 * ((t & 4096) ? height - 1 - j : j));
    }
  };
  if (pauseRow >= 0) {
    out = QImage(320, 224, QImage::Format_ARGB32);
    out.fill(Qt::transparent);
    // Outlined, double-height PAUSED with the stage banner gloves.
    constexpr int letters[][7] = {
        {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 31, 17, 17, 17},
        {17, 17, 17, 17, 17, 17, 14}, {15, 16, 16, 14, 1, 1, 30},
        {31, 16, 16, 30, 16, 16, 31}, {30, 17, 17, 17, 17, 17, 30}};
    {
      QPainter p(&out);
      for (int edge : {1, 0})
        for (int i = 0; i < 6; i++)
          for (int y = 0; y < 7; y++)
            for (int x = 0; x < 5; x++)
              if (letters[i][y] & (16 >> x))
                p.fillRect(136 + i * 8 + x - edge, 75 + y * 2 - edge,
                           2 + edge * 2, 2 + edge * 2,
                           edge ? QColor(22, 19, 33) : QColor(222, 246, 247));
      p.fillRect(119, 94, 82, 36, QColor(0, 0, 0, 155));
    }
    auto glyph = [&](int n, int x, int y) {
      tile(0x854e + n * 2, x, y - 8);
      tile(0x854f + n * 2, x, y);
    };
    int x = 136;
    for (int n : {39, 3, 37, 31, 34, 3}) {
      glyph(n, x, 103);
      x += 8;
    }
    glyph(6, 144, 121);
    glyph(31, 152, 121);
    glyph(32, 168, 121);
    // Extend O into Q and use the vertical stroke of T for I.
    for (int d = 0; d < 4; d++)
      for (int j = 0; j < 2; j++)
        out.setPixel(147 + d + j, 122 + d, out.pixel(144 + j, 121));
    for (int y = 115; y < 125; y++)
      for (int j = 0; j < 3; j++)
        out.setPixel(162 + j, y, out.pixel(170 + j, 121));
    for (int sign : {-1, 1})
      sprite(0x4d926, 0, 0xe598, 160 + sign * (pauseRow ? 26 : 34),
             103 + 18 * pauseRow);
    return out;
  }
  bool ready = mode == Ready;
  int shift = ready && showingNotice() ? 0
              : ready                  ? std::max(0, 16 - tick)
                                       : 16;
  auto lettering = [&](QString text, int x, int y, int advance) {
    QImage strip(out.size(), QImage::Format_ARGB32);
    strip.fill(Qt::transparent);
    surface = &strip;
    int offset = 0;
    for (auto c : text) {
      if (c.isDigit()) {
        sprite(0x4d8ae, c.digitValue(), 0x854e, offset + 4, 10);
        int origin = margin + offset;
        for (int y = 0; y < 16; y++)
          for (int j = 15; j >= 0; j--)
            strip.setPixel(origin + j, y, strip.pixel(origin + j / 2, y));
      } else if (c != ' ') {
        int glyph = c == 'I' ? 0x5b5a6 : 0x5b566 + 8 * (c.unicode() - 'A');
        int width = c == 'I' ? 1 : 2;
        for (int j = 0; j < 2; j++)
          for (int i = 0; i < width; i++)
            tile(0x5bf + word(glyph + 2 * (j * width + i)),
                 offset + 4 * (2 - width) + 8 * i, 8 * j);
      }
      offset += 16;
    }
    surface = &out;
    QPainter p(&out);
    p.drawImage(QRect(x + margin, y, int(text.size()) * advance, 16), strip,
                QRect(margin, 0, offset, 16));
  };
  if (results || !rows.empty()) {
    for (int row = 0; row < 4; row++)
      for (int x = (row % 2 ? -80 : -16) - 256; x < 320 + margin; x += 128)
        for (int i = 0; i < 96; i++)
          tile(sky[i] + 0x2000, x + i % 12 * 8, row * 64 - 16 + i / 12 * 8);
  } else {
    for (int i = 0; i < 96; i++)
      tile(sky[i], 112 + i % 12 * 8, 8 + shift / 2 + i / 12 * 8);
    for (int i = 0; i < 640; i++)
      tile(floor[i], i % 40 * 8, 56 + shift + i / 40 * 8);
    for (int i = 0; i < 4; i++) {
      int p = 0x4da04 + word(0x4da04 + (3 - i) * 2), duration = 0;
      for (int j = p; byte(j) != 255; j += 2)
        duration += byte(j + 1) + 1;
      int t = tick % duration;
      while (t > byte(p + 1)) {
        t -= byte(p + 1) + 1;
        p += 2;
      }
      sprite(0x188e7c, byte(p), 0x20fe, word(0x4d976 + i * 4) - 128,
             word(0x4d978 + i * 4) - 144 + shift);
    }
    sprite(0x4da68, 0, 0x85b2, 184, 210);
    // 2026 GBP, matching the eight-pixel advance of the Sega credit.
    constexpr unsigned char credit[][6] = {{62, 99, 6, 24, 96, 127},
                                           {62, 99, 99, 99, 99, 62},
                                           {62, 99, 6, 24, 96, 127},
                                           {30, 48, 126, 99, 99, 62},
                                           {},
                                           {62, 99, 96, 111, 99, 62},
                                           {126, 99, 126, 99, 99, 126},
                                           {126, 99, 99, 126, 96, 96}};
    for (int n = 0; n < 8; ++n)
      for (int y = 0; y < 6; ++y)
        for (int x = 0; x < 7; ++x)
          if (credit[n][y] & (64 >> x))
            out.setPixel(margin + 236 + 8 * n + x, 207 + y,
                         qRgb(255, 255, 255));
  }
  if (!rows.empty()) {
    static const QStringList labels = {"PLAYER", "WIDTH", "DISPLAY",
                                       "AUDIO",  "KEYS",  "PAD"};
    lettering("SETTINGS", 96, 12, 16);
    for (int i = 0; i < 7; i++) {
      int y = 44 + 24 * i;
      bool active = selected == i;
      {
        QPainter p(&out);
        p.fillRect(margin + 24, y - 3, 272, 22,
                   active ? QColor(12, 38, 121, 230) : QColor(0, 0, 0, 162));
      }
      if (i < 6) {
        lettering(labels[i], 40, y, 12);
        int pitch = rows[i].size() > 12 ? 10 : 12;
        lettering(rows[i], 280 - rows[i].size() * pitch, y, pitch);
      } else
        lettering("BACK", 136, y, 12);
      if (active)
        for (int x : {24, 296})
          sprite(0x4d926, (tick / 5) % 8, 0xe598, x, y + 8);
    }
    return out;
  }
  // $5B36C credits font uses narrow I and ! glyphs.
  Bytes text =
      mode == Empty
          ? Bytes("INSERT A ROM!    INSERT A ROM!    INSERT A ROM!    ")
          : Bytes(rom.constData() + (ready ? 0x4cc62 : 0x4cc36));
  // The longer custom prompt needs more than the ROM's 512-pixel plane.
  int period = 512;
  if (showingNotice())
    text = (notice.toLatin1() + "    ").repeated(3);
  if (mode == Empty || showingNotice()) {
    period = 0;
    for (char ch : text)
      period += ch == ' ' || ch == 'I' || ch == '!' ? 8 : 16;
  }
  int scroll = (showingNotice() ? tick - noticeStart : tick) * 2 % period;
  if (results) {
    text = Bytes(rom.constData() + 0x4de88);
    scroll = 0;
    shift = 32;
  }
  int x = results ? 36 : 0;
  for (char ch : text) {
    if (ch == ' ') {
      x += 8;
      continue;
    }
    int width = ch == 'I' || ch == '!' ? 1 : 2;
    int glyph = ch == '!'   ? 0x5b64a
                : ch == '?' ? 0x5b64e
                            : 0x5b566 + 8 * (ch - 'A');
    for (int j = 0; j < 2; j++)
      for (int i = 0; i < width; i++) {
        int xx = (x + i * 8 + period - scroll) % period;
        while (!results && xx - period + 8 > -margin) xx -= period;
        for (; xx < 320 + margin; xx += period) {
          tile(0x5bf + word(glyph + 2 * (j * width + i)), xx, 16 + shift + 8 * j);
          if (results) break;
        }
      }
    x += 8 * width;
  }
  if (!ready && !results)
    return out;
  int levelY = results ? 16 : 48;
  sprite(0x4d7be, 0, 0x854e, 160, levelY);
  auto levelText = QString::number(level + 1);
  int start = 159 - 4 * (levelText.size() - 1);
  sprite(0x4d8ae, 10, 0x854e, start - 8, levelY + 16);
  for (int j = 0; j < levelText.size(); j++)
    sprite(0x4d8ae, levelText[j].digitValue(), 0x854e, start + j * 8,
           levelY + 16);
  sprite(0x4d8ae, 11, 0x854e, start + levelText.size() * 8, levelY + 16);
  if (results) {
    sprite(0x146620, sonic, 0x8680, 160, 128);
    // $4E05C and $4E074 use signed fixed point sine and cosine.
    auto sine = [&](int angle) {
      return int16_t(word(0x1d64 + 2 * (angle & 255)));
    };
    int radius = 0x4000 + 16 * sine(tick);
    for (int i = 6; i >= 0; i--) {
      int a = tick + 36 * i;
      sprite(0x4e316, i, 0x1dc, 160 + ((radius * sine(a + 64)) >> 16),
             128 + ((radius * sine(a)) >> 16));
    }
    if (perfect && tick >= 300 && (tick & 16) == 0) {
      int px = 104;
      for (char c : Bytes(rom.constData() + 0x4de9a)) {
        for (int j = 0; j < 4; j++)
          tile(0x5bf + word(0x5b566 + 8 * (c - 'A') + 2 * j), px + 8 * (j % 2),
               72 + 8 * (j / 2));
        px += 16;
      }
    }
    return out;
  }
  sprite(0x4d7be, 3, 0x854e, 160, 150);
  // CHOOSE A GAME in the same two-tile alphabet as START ($4D7BE).
  constexpr int label[] = {5, 31, 6, 6, 37, 3, -1, 35, -1, 38, 35, 34, 3};
  int labelX = 108;
  for (int glyph : label) {
    if (glyph >= 0) {
      // No H in this alphabet. Join the U uprights to the M lower stem.
      tile(0x854e + glyph * 2, labelX, 158);
      tile(0x854f + (glyph == 31 ? 34 : glyph) * 2, labelX, 166);
      if (glyph == 31)
        for (int y = 163; y < 165; ++y)
          for (int x = 2; x < 6; ++x)
            out.setPixel(margin + labelX + x, y,
                         out.pixel(margin + labelX, 160));
    }
    labelX += 8;
  }
  // Compact title-menu lettering. I and N use strokes of T and M.
  const auto underN = out.copy(margin + 168,176,8,10);
  int sx = 128;
  for (int glyph : {37, 3, 32, 32, 32, 34, 38, 37}) {
    if (sx == 160) {
      for (int y = 176; y < 186; y++)
        for (int x = 2; x <= 4; x++)
          out.setPixel(margin + sx + x, y, out.pixel(margin + sx - 8 + x, 182));
    } else {
      tile(0x854e + 2 * glyph, sx, 174);
      tile(0x854f + 2 * glyph, sx, 182);
      if (sx == 168)
        for (int y = 0; y < 10; y++)
          for (int x = 2; x <= 4; x++)
            out.setPixel(margin + sx + x, 176 + y,
                         abs(y - 2 * x) <= 1 ? 0xffffffff : underN.pixel(x,y));
    }
    sx += 8;
  }
  sprite(0x4d7be, 2, 0x854e, 84, 196);
  for (int j = 0; j < 12; j++)
    sprite(0x4d8ae, digits.at(j).digitValue(),
           option == 4 && j == cursor ? 0x8562 : 0x854e,
           word(0x4d2dc + 2 * j) - 140, 196);
  for (int i = 0; i < 2; i++) {
    if (option == 2) {
      sprite(0x4d926, (tick / 5) % 8, 0xe598, i ? 224 : 96, 166);
      continue;
    }
    if (option == 3) {
      sprite(0x4d926, (tick / 5) % 8, 0xe598, i ? 204 : 116, 182);
      continue;
    }
    int p = 0x4d7a6 + i * 12 + (option == 4 ? 2 : option) * 4;
    sprite(0x4d926, (tick / 5) % 8, 0xe598, word(p) - 128,
           word(p + 2) - 128 - (option == 1 ? 18 : 0));
  }
  return out;
}
