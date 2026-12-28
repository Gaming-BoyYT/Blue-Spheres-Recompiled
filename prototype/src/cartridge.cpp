#include "core.h"
Choice cartridge(Bytes b) {
  check(b.size() >= 512 && b.mid(256, 4) == "SEGA", "Invalid header");
  auto s = b.mid(0x180, 14);
  check(!s.startsWith("GM 00001051-") && !s.startsWith("GM MK-1079 "),
        "Sonic 2 and Sonic 3 are excluded");
  if (s.startsWith("GM 00001009-0") || s.startsWith("GM 00004049-0"))
    return {0, true};
  // sub_4CD18 reads the first eleven serial bytes, ignoring non-digits.
  unsigned id = 0;
  for (char c : s.left(11))
    if (c >= '0' && c <= '9')
      id = (id * 10 + c - '0') & 32767;
  Bytes months = ".JAN.FEB.MAR.APR.MAY.JUN.JUL.AUG.SEP.OCT.NOV.DEC.       ....";
  unsigned m = 0;
  while (m < 15 && months.mid(m * 4, 4) != b.mid(0x11c, 4))
    ++m;
  unsigned n = id & 63;
  auto append = [&](unsigned v, int bits) {
    n = (n << bits) | (v & ((1u << bits) - 1));
  };
  append(m, 4);
  append(id >> 6, 4);
  append(b[0x150], 1);
  append((b[0x11a] - 48) * 10 + b[0x11b] - 48 - 88, 3);
  append(id >> 10, 5);
  append((unsigned char)b[0x1a5] >> 3, 2);
  append(b.mid(0x114, 2) != "EG", 1);
  append(b.mid(256, 16) != "SEGA GENESIS    ", 1);
  return {n, false};
}
