#pragma once
#include "core.h"
#include <QImage>
struct PlayerArt {
  std::array<QImage, 12> frame;
  std::array<QImage, 12> fox, knuckles;
  std::array<QImage,15> tails;
  int character = 0;
  Bytes sequence;
  void load(const Bytes &verified);
};
