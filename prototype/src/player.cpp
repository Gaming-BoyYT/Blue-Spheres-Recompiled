#include "player.h"
#ifdef NATIVE_TEST
#include "../../build/tails.inc"
#endif
void PlayerArt::load(const Bytes &b) {
  // World offsets from loc_8FB0 and SStage_PLCLoad_91A2. Only after chunks()
  // verifies the ROM.
  sequence = b.mid(0x91e8, 42);
  auto loadFrames = [&](const Bytes &source, int art, int mapBase, int plcBase,
                        auto &frames, int palette, bool knux = false) {
    auto word = [&](int i) {
      return (unsigned char)source.at(i) * 256 +
             (unsigned char)source.at(i + 1);
    };
    auto byte = [&](int i) { return (unsigned char)source.at(i); };
    for (int f = 1; f < int(frames.size()); ++f) {
      auto &image = frames[f];
      image = QImage(64, 64, QImage::Format_ARGB32);
      image.fill(Qt::transparent);
      int plc = plcBase + word(plcBase + 2 * f),
          map = mapBase + word(mapBase + 2 * f);
      Bytes tiles;
      for (int j = 0; j < word(plc); j++) {
        int spec = word(plc + 2 + j * 2);
        tiles += source.mid(art + (spec & 4095) * 32, ((spec >> 12) + 1) * 32);
      }
      for (int j = 0; j < word(map); j++) {
        int p = map + 2 + 6 * j, size = byte(p + 1), attr = word(p + 2);
        int h = 8 * ((size & 3) + 1), w = 8 * ((size >> 2) + 1);
        for (int y = 0; y < h; y++)
          for (int x = 0; x < w; x++) {
            int tile = (attr & 2047) + (x / 8) * (h / 8) + y / 8;
            int color = (tiles.at(tile * 32 + y % 8 * 4 + x % 8 / 2) >>
                         (x % 2 ? 0 : 4)) &
                        15;
            if (!color)
              continue;
            int addr = (knux && color >= 8 ? 0x89de : palette) + 2 * color;
            int rgb =
                (unsigned char)b.at(addr) * 256 + (unsigned char)b.at(addr + 1);
            int px =
                32 + int16_t(word(p + 4)) + ((attr & 2048) ? w - 1 - x : x);
            int py = 48 + int8_t(byte(p)) + ((attr & 4096) ? h - 1 - y : y);
            check(image.valid(px, py), "Sprite bounds");
            image.setPixel(px, py,
                           qRgb((rgb & 14) * 255 / 14,
                                ((rgb >> 4) & 14) * 255 / 14,
                                ((rgb >> 8) & 14) * 255 / 14));
          }
      }
    }
  };
  loadFrames(b, 0xaaa7c, 0xabdfc, 0xabe14, frame, 0x896e);
  loadFrames(b, 0xabf22, 0xad302, 0xad31a, knuckles, 0x896e, true);
#ifdef NATIVE_TEST
  constexpr int bank = 0x8f95a;
  auto data = Bytes::fromRawData(reinterpret_cast<const char *>(tailsBank),
                                 sizeof tailsBank);
  loadFrames(data, 0, 0x908ba - bank, 0x908d2 - bank, fox, 0x898e);
  loadFrames(data, 0x909e8 - bank, 0x910e8 - bank, 0x91106 - bank, tails,
             0x898e);
#endif
}
