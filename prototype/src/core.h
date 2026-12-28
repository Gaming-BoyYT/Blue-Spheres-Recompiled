#pragma once
#include <QCryptographicHash>
#include <QFile>
#include <array>
using Bytes = QByteArray;
inline void check(bool ok, const char *reason) {
  if (!ok)
    throw std::runtime_error(reason);
}
Bytes rom(QString path);
Bytes chunks(Bytes base);
unsigned pc(QString path);
struct Choice {
  unsigned level;
  bool campaign;
};
Choice cartridge(Bytes b);
struct Stage {
  std::array<int, 1024> cells{};
  int target = 0, difficulty = 0;
  int &at(int x, int y) { return cells[(x & 31) + 32 * (y & 31)]; }
  int blue() const { return std::count(cells.begin(), cells.end(), 2); }
};
Stage assemble(const Bytes &, unsigned);
Bytes kos(const Bytes&,int,int);
