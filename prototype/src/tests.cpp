#include "devices.h"
#include "game.h"
#include "player.h"
#include <QTemporaryDir>
int tests() {
  auto base = rom("test roms/Sonic & Knuckles.zip");
  auto one = rom("test roms/Sonic The Hedgehog (USA, Europe).zip");
  auto ref = rom("reference roms/Sonic & Knuckles + Sonic The Hedgehog.zip");
  check(ref == base + one && cartridge(ref.mid(0x200000)).campaign,
        "Reference");
  auto data = chunks(base);
  PlayerArt art;
  art.load(base);
  check(!art.frame[1].isNull(), "Player mapping");
  auto excluded = [](Bytes b) {
    try {
      cartridge(b);
    } catch (const std::runtime_error &) {
      return true;
    }
    return false;
  };
  check(excluded(rom("test roms/Sonic The Hedgehog 2 (World) (Rev A).zip")),
        "S2");
  one.replace(384, 14, "GM MK-1079 -00");
  check(excluded(one), "S3");
  Bytes h(512, 0);
  h.replace(256, 16, "SEGA GENESIS    ");
  h.replace(276, 2, "EG");
  h.replace(282, 6, "88.JAN");
  h.replace(384, 14, "GM 00000001-00");
  check(cartridge(h).level == (1u << 21) && !cartridge(h).campaign,
        "Header fields");
  auto path = "test roms/EarthboundBackground.exe";
  QTemporaryDir tmp;
  check(tmp.isValid() && QFile::copy(path, tmp.filePath("renamed")) &&
            pc(path) == pc(tmp.filePath("renamed")),
        "Rename");
  unsigned a = pc(path),
           b = pc("test roms/reliberty-builder-v0.10.0-linux-x86_64.AppImage");
  check(a == 67877574 && b == 108597564 && assemble(data, a).blue() == 43 &&
            assemble(data, b).blue() == 49,
        "PC fixtures");
  for (int i = 0; i < 128; i++)
    assemble(data, i);
  Game g{assemble(data, 0)};
  printf("Reference OK. Level 1 blue %d rings %d. PC levels %u %u\n",
         g.board.blue(), g.board.target, a + 1, b + 1);
  for (int i = 0; i < 164; i++)
    g.step(true, false);
  check(g.x == 6 && g.rings == 1, "Opening route");
  Game t{};
  t.x = 0;
  t.board.at(-1, 3) = 2;
  for (int i = 0; i < 20; i++)
    t.step(true, false);
  check(t.result == 1 && t.x == 31, "Wrap and clear");
  Game r{};
  r.board.at(15, 3) = 1;
  for (int i = 0; i < 20; i++)
    r.step(true, false);
  check(r.result == -1, "Red");
  Game k{};
  for (int i = 15; i <= 17; i++)
    for (int j = 3; j <= 5; j++)
      k.board.at(i, j) = 1;
  k.board.at(16, 4) = 2;
  k.collect();
  check(k.board.at(16, 4) == 4, "Ring enclosure");
  Game turn{};
  turn.turn = -1;
  for (int i = 0; i < 16; i++)
    turn.step(false, false);
  check(turn.dir == 1 && turn.x == 16, "Turn");
  Game jump{};
  jump.board.at(15, 3) = 1;
  for (int i = 0; i < 33; i++)
    jump.step(true, i == 0);
  check(!jump.result && !jump.air && jump.x == 15, "Jump");
  Game bumper{};
  bumper.board.at(15, 3) = 3;
  for (int i = 0; i < 36; i++)
    bumper.step(i == 0, false);
  check(bumper.back && bumper.x == 16, "Bumper");
  puts("Native core passed");
  return 0;
}
