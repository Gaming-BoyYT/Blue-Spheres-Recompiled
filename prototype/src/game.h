#pragma once
#include "core.h"
#ifdef NATIVE_TEST
#include "state.h"
#endif
struct Game {
  Stage board;
  int x = 16, y = 3, dir = 2, travel = 0, speed = 0, ticks = 0, turn = 0,
      spin = 0, air = 0, rings = 0, result = 0;
  bool running = false, back = false;
  int height = 0, vertical = 0, phase = 0;
  bool jumpRequested = false;
  static constexpr int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
#ifdef NATIVE_TEST
  StageRam m{};
  unsigned tailClock=0;
  std::array<int,5> jumpHistory{};
  int skyScroll=0;
  std::array<int,8> neighbors{}; std::array<int,6> directions{};
  std::array<int16_t,320> sine{};
  int lastBlue=-1, pending=-1, contact=0,event=0;
  bool up=false;
  double cameraX=16,cameraY=3,angle=2;
  void initialize(const Bytes&);
  void movePlayer();
  void collide();
#endif
  void collect();
  int step(bool forward, bool jump);
};
