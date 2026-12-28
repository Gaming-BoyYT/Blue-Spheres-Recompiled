#include "core.h"
Bytes chunks(Bytes b) {
  check(QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex() ==
            "6e12e6b33c26ebfcd0be433251d21cf6284eafe9f71b027bda3767ae59affec1",
        "Expected Sonic & Knuckles (World)");
  // World ROM SSCompressedLayoutPtrs[1], Kosinski LSB-first descriptors.
  return kos(b, 0x1fd5ca, 33024);
}
Bytes kos(const Bytes &b, int p, int limit) {
  auto byte = [&]() -> int {
    check(p < b.size(), "Unexpected end");
    return (unsigned char)b[p++];
  };
  int flags = 0, left = 0;
  auto reload = [&] {
    flags = byte();
    flags += byte() * 256;
    left = 16;
  };
  reload();
  auto bit = [&] {
    int v = flags & 1;
    flags >>= 1;
    if (!--left)
      reload();
    return v;
  };
  Bytes out;
  while (true) {
    if (bit()) {
      out += char(byte());
      continue;
    }
    int delta, count;
    if (bit()) {
      int lo = byte(), hi = byte();
      delta = lo + ((hi & 248) << 5) - 8192;
      count = (hi & 7) + 2;
      if (count == 2) {
        int extra = byte();
        if (!extra)
          break;
        if (extra == 1)
          continue;
        count = extra + 1;
      }
    } else {
      count = 2 + 2 * bit();
      count += bit();
      delta = byte() - 256;
    }
    check(out.size() + delta >= 0 && out.size() + count <= limit,
          "Invalid backreference");
    while (count--) {
      char c = out[out.size() + delta];
      out += c;
    }
  }
  check(out.size() == limit, "Unexpected layout length");
  return out;
}
Stage assemble(const Bytes &data, unsigned level) {
  check(data.size() == 33024, "Missing layouts");
  Stage s;
  for (unsigned q = 0; q < 4; ++q) {
    int id = ((2 * q + 1) * level + q) % (128 - q);
    s.target += (unsigned char)data[id];
    s.difficulty += (unsigned char)data[128 + id];
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 16; x++) {
        int tile = data[256 + 256 * id + 16 * y + x];
        check(tile >= 0 && tile <= 5, "Unknown tile");
        s.at(q & 1 ? 31 - x : x, q & 2 ? 31 - y : y) = tile;
      }
  }
  check(s.blue() > 0, "No objective");
  return s;
}
