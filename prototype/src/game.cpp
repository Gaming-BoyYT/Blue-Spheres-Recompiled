#include "game.h"
#ifndef NATIVE_TEST
#include <set>
// Provisional enclosure test for contiguous blocks with a closed red rim.
void Game::collect() {
  board.at(x, y) = 1;
  for (int offset : {-33, -32, -31, -1, 1, 31, 32, 33}) {
    int start = ((x + offset) & 31) + 32 * ((y + ((offset + 16) >> 5)) & 31);
    if (board.cells[start] != 2)
      continue;
    std::set<int> seen{start}, rim;
    std::vector<int> work{start};
    bool closed = true;
    while (!work.empty() && closed) {
      int p = work.back();
      work.pop_back();
      for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++) {
          int k = ((p + i) & 31) + 32 * (((p >> 5) + j) & 31);
          if (board.cells[k] == 1)
            rim.insert(k);
          else if (board.cells[k] != 2)
            closed = false;
          else if (seen.insert(k).second)
            work.push_back(k);
        }
    }
    if (closed && rim.count(x + y * 32)) {
      for (int p : seen)
        board.cells[p] = 4;
      for (int p : rim)
        board.cells[p] = 4;
    }
  }
  if (!board.blue())
    result = 1;
}
int Game::step(bool forward, bool jump) {
  if (result)
    return 0;
  if (forward) {
    running = true;
    back = false;
  }
  if (!spin && !travel && turn && !air)
    spin = 16;
  if (spin) {
    if (!--spin) {
      dir = (dir + turn + 4) % 4;
      turn = 0;
    }
    return 0;
  }
  if (!running)
    return 0;
  int rate = std::min(8192, 4096 + 1024 * (++ticks / 2700));
  if ((jump || jumpRequested) && !air) {
    air = 1;
    vertical = -0x100000;
    turn = 0;
  }
  jumpRequested = false;
  if (air) {
    height += vertical;
    vertical += rate * 16;
    if (height >= 0) {
      air = 0;
      height = vertical = 0;
    }
  }
  speed = std::min(rate, speed + 512);
  phase = (phase + (back ? -1 : 1) * speed / 32 + 3072) % 3072;
  travel += speed * (air == 2 ? 2 : 1);
  if (travel < 65536)
    return 0;
  travel -= 65536;
  if (turn && !air)
    travel = 0;
  x = (x + (back ? -1 : 1) * dx[dir]) & 31;
  y = (y + (back ? -1 : 1) * dy[dir]) & 31;
  if (air)
    return 0;
  int &tile = board.at(x, y), event = tile;
  switch (tile) {
  case 1:
    result = -1;
    break;
  case 2:
    collect();
    break;
  case 3:
    back = !back;
    break;
  case 4:
    tile = 0;
    ++rings;
    break;
  case 5:
    air = 2;
    vertical = -0x180000;
    break;
  }
  return event;
}

#endif
