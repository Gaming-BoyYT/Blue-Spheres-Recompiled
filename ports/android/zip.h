#pragma once
#include <zlib.h>
// One local member, stored or DEFLATE. ROM hash validation follows decoding.
static Bytes androidZip(const Bytes &data) {
  auto u16 = [&](int i) {
    check(i >= 0 && i + 2 <= data.size(), "ZIP bounds");
    return qFromLittleEndian<quint16>(data.constData() + i);
  };
  check(data.startsWith("PK\003\004") && !(u16(6) & 1), "Invalid ZIP");
  auto u32 = [&](int i) {
    check(i >= 0 && i + 4 <= data.size(), "ZIP bounds");
    return qFromLittleEndian<quint32>(data.constData() + i);
  };
  int end = data.lastIndexOf("PK\005\006");
  check(end >= 30 && end + 22 <= data.size() && u16(end + 10) == 1,
        "Expected one ROM");
  auto central = u32(end + 16);
  check(central + 46ull <= unsigned(end) && u32(central) == 0x02014b50 &&
            u32(central + 42) == 0 && u32(central + 24) == 0x200000,
        "Invalid ROM size");
  int offset = 30 + u16(26) + u16(28);
  check(offset < data.size(), "ZIP data");
  if (u16(8) == 0) {
    check(u32(central + 20) == 0x200000 && offset + 0x200000 <= central,
          "Stored ZIP size");
    return data.mid(offset, 0x200000);
  }
  check(u16(8) == 8, "ZIP compression");
  Bytes output(0x200001, 0);
  z_stream stream{};
  stream.next_in = (Bytef *)data.constData() + offset;
  stream.avail_in = data.size() - offset;
  stream.next_out = (Bytef *)output.data();
  stream.avail_out = output.size();
  check(inflateInit2(&stream, -15) == Z_OK, "ZIP initialization");
  int result = inflate(&stream, Z_FINISH);
  inflateEnd(&stream);
  check(result == Z_STREAM_END && stream.total_out == 0x200000, "ZIP size");
  output.resize(stream.total_out);
  return output;
}
