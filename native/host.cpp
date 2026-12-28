#include "game.h"
#include <QtEndian>
void Game::initialize(const Bytes &base) {
  check(base.size() == 0x200000, "Missing base ROM");
  for (int i = 0; i < 320; ++i)
    sine[i] = qFromBigEndian<qint16>(base.constData() + 0x1d64 + 2 * i);
  m.re442 = board.target;
  for (int i = 0; i < 8; i++)
    neighbors[i] = qFromBigEndian<qint16>(base.constData() + 0xa0ca + 2 * i);
  for (int i = 0; i < 6; i++)
    directions[i] = qFromBigEndian<qint16>(base.constData() + 0xa0da + 2 * i);
}

int Game::step(bool forward, bool jump) {
  if (result)
    return 0;
  event = 0;
  if (ticks == 192 && !running)
    up = true;
  m.rf604 = ((up || forward) ? 1 : 0) | (turn < 0 ? 4 : turn > 0 ? 8 : 0);
  turn = 0;
  up = false;
  if (++ticks % 2700 == 0)
    m.re444 = std::min(8192, m.re444 + 1024);
  // $9E4E leaves a nonlethal marker until the player clears the cell.
  if (lastBlue >= 0)
    board.cells[lastBlue] = 10;
  int prevX = m.re422, prevY = m.re424;
  movePlayer();
  int delta =
      m.re426 & 64 ? int16_t(m.re422 - prevX) : int16_t(m.re424 - prevY);
  skyScroll = (skyScroll + ((m.re426 & 128 ? delta : -delta) >> 2)) & 65535;
  if (lastBlue >= 0) {
    board.cells[lastBlue] = 1;
    int cell = ((m.re422 + 128) >> 8 & 31) + 32 * ((m.re424 + 128) >> 8 & 31);
    if (cell != lastBlue)
      lastBlue = -1;
  }
  if (pending >= 0) {
    if (contact == 2) {
      x = pending % 32;
      y = pending / 32;
      collect();
      if (board.cells[pending] == 1)
        lastBlue = pending;
    } else
      board.cells[pending] = 0;
    pending = -1;
  }
  if (m.re433)
    result = -1;
  if (result > 0)
    event = 0x66;
  running = m.re450;
  rings = m.re43a;
  speed = int16_t(m.re428);
  back = speed < 0;
  phase = (phase + speed / 32 + 3072) % 3072;
  if ((jump || jumpRequested) && !m.re432 && !(m.re426 & 63)) {
    m.re432 = 128;
    vertical = -0x100000;
    event = 0x62;
    m.re42a = 0;
    jumpRequested = false;
  }
  if (m.re432) {
    height += vertical;
    vertical += m.re444 * 16;
    if (height >= 0) {
      height = vertical = 0;
      m.re432 = 0;
    }
  }
  air = m.re432;
  // $9488 advances one of fourteen tail mappings on timer carry.
  tailClock=(tailClock+0x2aaa+std::max(0,speed))%(14u<<16);
  jumpHistory[ticks%5]=height;
  angle = 3 - m.re426 / 64.;
  cameraX = (m.re422 & 8191) / 256.;
  cameraY = (m.re424 & 8191) / 256.;
  x = int(cameraX + .5);
  y = int(cameraY + .5);
  spin = m.re426 & 63;
  return event;
}

// $9F44 walks red paths in ROM direction order. $9EBC expands the seeds
// through adjacent blues before converting the surrounding red rim.
void Game::collect() {
  auto &cells = board.cells;
  int start = x + 32 * y;
  cells[start] = 1;
  auto span = [&](int step) {
    int length = 0;
    for (int d : {-step, step})
      for (int i = 1; i <= 16; i++) {
        ++length;
        int candidate = start + i * d;
        if (candidate < 0 || candidate >= 1024 || !cells[candidate])
          break;
      }
    return length;
  };
  std::vector<int> seeds, path;
  auto enqueue = [&](int i) {
    if (i >= 0 && i < 1024 && cells[i] == 2) {
      seeds.push_back(i);
      cells[i] = 4;
    }
  };
  auto search = [&](auto &&self, int pos, int low, int high) -> void {
    path.push_back(pos);
    cells[pos] |= 128;
    for (int d = high; d >= low; --d) {
      int next = (pos + directions[d]) & 1023;
      if (next == start && path.size() >= 4) {
        int first = path[1] - start, last = start - pos;
        for (size_t n = 2; n < path.size(); ++n) {
          int bend = path[n] - path[n - 1];
          if (bend == first)
            continue;
          enqueue(start + bend + ((bend == last || first == last) ? 0 : first));
          break;
        }
      } else if (cells[next] == 1) {
        if (path.size() >= 3) {
          int dist = std::abs(next - path[path.size() - 3]);
          if (dist == 1 || dist == 32)
            continue;
        }
        int limit = (d - 1) & 3;
        self(self, next, limit, limit + 2);
      }
    }
    cells[pos] &= 127;
    path.pop_back();
  };
  if (std::any_of(neighbors.begin(), neighbors.end(),
                  [&](int d) { return cells[(start + d) & 1023] == 2; }) &&
      span(1) >= 4 && span(32) >= 4)
    search(search, start, 0, 3);
  for (size_t i = 0; i < seeds.size(); i++)
    for (int d : neighbors)
      enqueue((seeds[i] + d) & 1023);
  for (int i : seeds)
    for (int d : neighbors)
      if (cells[(i + d) & 1023] == 1)
        cells[(i + d) & 1023] = 4;
  if (!seeds.empty())
    cells[start] = 4;
  if (!board.blue())
    result = 1;
}
