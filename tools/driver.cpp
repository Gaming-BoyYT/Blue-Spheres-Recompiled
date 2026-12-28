#include "core.h"
int main(int argc, char **argv) {
  check(argc == 2, "ROM path");
  auto b = rom(argv[1]);
  chunks(b);
  Bytes ram(8192, 0);
  for (auto [src, dst] : {std::pair{0xf6960, 0}, std::pair{0xf7760, 0x1300}}) {
    auto section = kos(b, src, dst ? 2115 : 4459);
    fprintf(stderr, "section %x %lld\n", src, (long long)section.size());
    ram.replace(dst, section.size(), section);
  }
  ram.replace(0x1c00, 16, b.mid(0x1348, 16));
  fwrite(ram.constData(), 1, 8192, stdout);
}
