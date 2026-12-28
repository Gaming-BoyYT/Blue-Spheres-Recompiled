#pragma once
#include "core.h"
#include <QImage>
struct Game;
struct PlayerArt;
struct Graphics {
  Bytes rom, vram, projection;
  std::vector<int> floor, sky;
  int byte(int p) const { return (unsigned char)rom.at(p); }
  int word(int p) const { return byte(p) * 256 + byte(p + 1); }
  int ptr(int p) const { return (word(p) & 255) * 65536 + word(p + 2); }
  void nemesis(int p, int dest);
  std::vector<int> enigma(int p, int base);
  void load(const Bytes &);
  QImage render(const Game &, const PlayerArt &, unsigned,
                bool wide = false, bool paused = false, int extra = 54) const;
};
