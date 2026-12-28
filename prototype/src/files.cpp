#include "core.h"
#include <QFileInfo>
#include <QtEndian>
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
#include "zip.h"
#else
#include <archive.h>
#include <archive_entry.h>
#endif
unsigned pc(QString path) {
  QFile f(path);
  check(QFileInfo(path).isFile() && f.open(QIODevice::ReadOnly),
        "Select a readable regular file");
  QCryptographicHash h(QCryptographicHash::Sha256);
  check(h.addData(&f) && !f.error(), "Read error");
  return qFromBigEndian<quint64>(h.result().data()) % 128016000;
}
Bytes rom(QString path) {
  QFile f(path);
  check(QFileInfo(path).isFile() && f.open(QIODevice::ReadOnly),
        "Cannot read ROM");
  constexpr int limit = 8 << 20;
  check(f.size() <= limit, "ROM or archive exceeds 8 MiB");
  Bytes b = f.read(limit + 1);
  check(!f.error() && b.size() <= limit, "ROM read failed");
  if (b.startsWith("PK")) {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    b=androidZip(b);
#else
    std::unique_ptr<archive, decltype(&archive_read_free)> a(archive_read_new(),
                                                             archive_read_free);
    archive_read_support_format_zip(a.get());
    archive_entry *e;
    check(!archive_read_open_memory(a.get(), b.data(), b.size()) &&
              !archive_read_next_header(a.get(), &e),
          "Invalid ZIP");
    auto n = archive_entry_size(e);
    check(n >= 512 && n <= limit && archive_entry_filetype(e) == AE_IFREG,
          "Invalid ZIP member");
    Bytes out(n, 0);
    check(archive_read_data(a.get(), out.data(), n) == n &&
              archive_read_next_header(a.get(), &e) == ARCHIVE_EOF,
          "Expected one ROM in ZIP");
    b = out;
#endif
  }
  check(b.size() >= 512 && b.mid(256, 4) == "SEGA", "Missing SEGA header");
  return b;
}
