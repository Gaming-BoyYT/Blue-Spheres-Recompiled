#pragma once
#include "graphics.h"
#include <QStringList>
#include <optional>

QString stageCode(unsigned level, bool single = false);
std::optional<Choice> readCode(QString digits);

struct Title : Graphics {
  enum Mode { Empty, Locked, Ready, Results };
  bool perfect = false;
  Mode mode = Empty;
  int option = 1, cursor = 0, tick = 0;
  QString digits, notice;
  int noticeStart = 0;
  bool showingNotice() const {
    return !notice.isEmpty() && tick - noticeStart < 300;
  }
  void loadTitle(const Bytes &);
  QImage draw(unsigned level, int pauseRow = -1, bool wide = false,
              const QStringList &rows = {}, int selected = 0, int extra = 54) const;
};
