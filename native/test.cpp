#include "game.h"
#include "sound.h"
#include "title.h"
int tests() {
  check(stageCode(0) == "365989603263" && !readCode("365989603264"),
        "Original code");
  for (unsigned n : {0u, 1u, 9999u, 67877574u, 134217727u})
    for (bool single : {false, true}) {
      auto parsed = readCode(stageCode(n, single));
      check(parsed && parsed->level == n && parsed->campaign != single,
            "Code roundtrip");
    }
  auto base = rom("test roms/Sonic & Knuckles.zip");
  auto ref = rom("reference roms/Sonic & Knuckles + Sonic The Hedgehog.zip");
  check(ref.left(0x200000) == base && cartridge(ref.mid(0x200000)).campaign,
        "Reference");
  Game g{assemble(chunks(base), 0)};
  g.initialize(base);
  check(g.board.blue() == 76 && g.board.target == 81, "First stage");
  g.step(true, false);
  check(g.m.re422 == 4094 && g.m.re424 == 768, "Acceleration");
  for (int i = 1; i < 164; ++i)
    g.step(false, false);
  check(g.rings == 1 &&
            g.m.re422 == 4096 - (2 + 4 + 6 + 8 + 10 + 12 + 14) - 157 * 16,
        "Opening route");
  Game loop{};
  loop.initialize(base);
  for (int i = 15; i <= 17; i++)
    for (int j = 3; j <= 5; j++)
      loop.board.at(i, j) = 1;
  loop.board.at(16, 4) = 2;
  loop.collect();
  check(std::count(loop.board.cells.begin(), loop.board.cells.end(), 4) == 9,
        "Ring path");
  Game pair{};
  pair.initialize(base);
  pair.board.at(15, 3) = pair.board.at(14, 3) = 2;
  for (int i = 0; i < 40; i++)
    pair.step(i == 0, false);
  check(pair.result == 1, "Consecutive blue spheres");
  Game t{};
  t.initialize(base);
  t.turn = -1;
  for (int i = 0; i < 17; i++)
    t.step(false, false);
  check(t.m.re426 == 128, "Quarter turn");
  for (int tile = 1; tile <= 5; tile++) {
    Game b{};
    b.initialize(base);
    b.board.at(15, 3) = tile;
    // The bumper reverses displacement first, then commits signed speed on the
    // next grid line.
    for (int i = 0; i < 26; i++)
      b.step(i == 0, false);
    check(tile == 1   ? b.result < 0
          : tile == 2 ? b.result > 0
          : tile == 3 ? b.back
          : tile == 4 ? b.rings == 1
                      : b.air == 129,
          "Collision");
  }
  puts("PASS reference, level 1, acceleration, movement, turn and five "
       "collision types");
  return soundTest(base);
}
