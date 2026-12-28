// Native Window title flow. The host provides pickers and settings.
Title title;
int held = 0;

void titleMessage(QString text) {
  title.notice = text.toUpper();
  title.noticeStart = title.tick;
  update();
}
void loadBase(const Bytes &raw) {
  auto decoded = chunks(raw);
  title.loadTitle(raw);
  graphics.load(raw);
  art.load(raw);
  layouts = decoded;
  base = raw;
}
void showTitle(Title::Mode mode) {
  bool keepMusic =
      screen == 0 && title.mode != Title::Results && audio.active();
  screen = 0;
  row = 0;
  held = 0;
  title.mode = mode;
  title.tick = 0;
  title.cursor = 0;
  title.option = 1;
  title.digits = stageCode(choice.level, !choice.campaign);
  title.notice.clear();
  if (base.isEmpty())
    audio.stop();
  else if (!keepMusic)
    audio.start(io.audio, base, volume(), true, mode == Title::Results);
  lastTick = elapsed.nsecsElapsed();
  debt = 0;
  update();
}
void insertRom(QString path) {
  loadBase(rom(path)); // Verify before replacing the remembered selection.
  bool saved = true;
#ifdef __EMSCRIPTEN__
  auto encoded=base.toBase64();
  saved=EM_ASM_INT({try{localStorage.setItem("bsr.last",UTF8ToString($0));return 1;}catch(e){return 0;}},encoded.constData());
#elif defined(__ANDROID__)
  // A document provider may grant access only for this activity.
  auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
  auto local = dir + "/standalone.md";
  if (path != local) {
    QSaveFile copy(local);
    if (!dir.isEmpty() && QDir().mkpath(dir) && copy.open(QIODevice::WriteOnly)
        && copy.write(base) == base.size() && copy.commit())
      path = local;
    else
      saved = false;
  }
#else
  path = QFileInfo(path).absoluteFilePath();
#endif
  cfg.setValue("base", path);
  cfg.sync();
  choice = {0, true};
  showTitle(Title::Locked);
  if (!saved || cfg.status() != QSettings::NoError)
    titleMessage("Cannot save ROM selection!");
}
void initTitle(bool restore = true) {
  const auto previous = cfg.value("base").toString();
  if (restore && !previous.isEmpty()) {
    try {
      insertRom(previous);
      return;
    } catch (const std::exception &) {
      // A moved or invalid file should leave the picker available.
    }
  }
  insertArtwork(title);
  showTitle(Title::Empty);
}
void selectFile(QString path) {
  check(!base.isEmpty(), "Insert Sonic & Knuckles first.");
  choice = {pc(path), false};
  showTitle(title.mode == Title::Ready ? Title::Ready : Title::Locked);
}
void choose(bool file) {
#ifdef __EMSCRIPTEN__
  held=0;
  EM_ASM({window.pickGame($0);},int(file && !base.isEmpty()));
  return;
#endif
  busy = true;
  held = 0;
  try {
    if (title.mode == Title::Empty && file) {
      auto path = QFileDialog::getOpenFileName(
          this, "Select Sonic & Knuckles base ROM");
      if (path.isEmpty()) {
        busy = false;
        return;
      }
      insertRom(path);
    }
    auto path = QFileDialog::getOpenFileName(
        this, file ? "Generate from PC file"
                   : "Insert standalone Sonic & Knuckles (World)");
    if (!path.isEmpty()) {
      if (file)
        selectFile(path);
      else
        insertRom(path);
    }
  } catch (const std::exception &e) {
    titleMessage(file ? "Cannot load file!" : "Invalid ROM!");
  }
  busy = false;
  lastTick = elapsed.nsecsElapsed();
}
void unlock() {
  audio.effect(0x65);
  title.mode = Title::Ready;
  title.tick = 0;
  title.option = 1;
  held = 0;
  title.notice.clear();
  update();
}
int chordBit(int k) {
  return k == Qt::Key_A ? 1 : k == Qt::Key_S ? 2 : k == Qt::Key_D ? 4 : 0;
}
void keyReleaseEvent(QKeyEvent *e) override {
  if (!e->isAutoRepeat())
    held &= ~chordBit(e->key());
}
void focusOutEvent(QFocusEvent *e) override {
  held = 0;
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
  controls.direction=0;controls.jump=false;
#endif
  QWidget::focusOutEvent(e);
}
QSize playSize(bool wide) const {
  if (wide && width()*3 >= height()*4) return size();
  return QSize(4,3).scaled(size(),Qt::KeepAspectRatio);
}
int borderFor(QSize area) const {
  return std::clamp(qRound(120.0*area.width()/std::max(1,area.height()))-160,0,192);
}
void mousePressEvent(QMouseEvent *e) override {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
  if(fade||busy)return;
  auto point=e->position();
  if(screen==1 && pauseRow<0){
    TouchPad::Layout layout(size());
    int hit=layout.hit(point);
    constexpr int keys[]={0,Qt::Key_Left,Qt::Key_Down,Qt::Key_Right,Qt::Key_Up,Qt::Key_Space,Qt::Key_Escape};
    if(hit)action(hit==5 && !game.running ? Qt::Key_Up : keys[hit]);
    return;
  }
  if(screen==0){
    if(title.mode==Title::Empty){choose(false);return;}
    if(title.mode==Title::Locked){unlock();return;}
    if(title.mode==Title::Results){action(Qt::Key_Return);return;}
    if(point.y()<height()*0.15){action(Qt::Key_Escape);return;}
    if(point.y()>height()*0.85){
#ifdef __EMSCRIPTEN__
      EM_ASM({window.askCode();});
      return;
#endif
      bool ok=false;
      auto input=QInputDialog::getText(this,"Stage code","12 digits",QLineEdit::Normal,title.digits,&ok,{},Qt::ImhDigitsOnly);
      if(ok){auto parsed=readCode(input);if(parsed){choice=*parsed;title.digits=stageCode(choice.level,!choice.campaign);}else titleMessage("Invalid code");}
      return;
    }
  }
#endif
  if (screen == 1 && pauseRow >= 0 && e->button() == Qt::LeftButton) {
    bool wide = cfg.value("wide", true).toBool();
    auto size = playSize(wide);
    auto pos = e->position() - rect().center();
    double x = pos.x() * (320 + 2*borderFor(size)) / size.width(),
           y = pos.y() * 224 / size.height();
    if (std::abs(x) <= 40 && std::abs(y) < 18) {
      pauseRow = y > 0;
      pauseKey(Qt::Key_Return);
    }
    return;
  }
  if (screen == 1 || busy || fade ||
      (screen == 0 && title.mode != Title::Ready) ||
      e->button() != Qt::LeftButton)
    return;
  bool wide = cfg.value("wide", true).toBool();
  auto size = playSize(wide);
  QRect target(QPoint(), size);
  target.moveCenter(rect().center());
  auto pos = e->position() - target.topLeft();
  double mx = pos.x() * (320 + 2*borderFor(size)) / size.width() - borderFor(size);
  double my = pos.y() * 224 / size.height();
  if (screen == 2) {
    if (mx >= 16 && mx < 304 && my >= 40 && my < 208) {
      row = int(my - 40) / 24;
      settingsKey(mx < 160 ? Qt::Key_Left : Qt::Key_Right);
    }
    return;
  }
  if (QRectF(126, 142, 68, 16).contains(mx, my)) {
    title.option = 1;
    titleKey(Qt::Key_Return);
    return;
  }
  if (QRectF(104, 158, 112, 16)
          .contains(mx,my))
    choose(true);
  else if (QRectF(116, 174, 88, 16)
               .contains(mx,my))
    toggleSettings();
}
void contextMenuEvent(QContextMenuEvent *e) override {
  if (screen != 0 || busy || title.mode == Title::Results || fade)
    return;
  QMenu options(this);
  auto add = [&](QString label, int key) {
    options.addAction(label, this, [this, key] { action(key); });
  };
  add("Insert ROM…   R", Qt::Key_R);
  add("Generate from PC file…   F", Qt::Key_F);
  add("Settings   F2", Qt::Key_F2);
  add("Toggle widescreen   F10", Qt::Key_F10);
  options.addAction("Exit", this, &QWidget::close);
  options.exec(e->globalPos());
}
void titleKey(int key) {
  if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_F)
    audio.effect(0x65);
  else if (title.mode == Title::Ready && key >= Qt::Key_Left &&
           key <= Qt::Key_Down)
    audio.effect(0xaa);
  if (key == Qt::Key_R) {
    choose(false);
    return;
  }
  if (key == Qt::Key_F) {
    choose(true);
    return;
  }
  if (key == Qt::Key_F2) {
    toggleSettings();
    update();
    return;
  }
  bool start = key == Qt::Key_Return || key == Qt::Key_Enter;
  if (title.mode == Title::Empty) {
    if (start)
      choose(false);
    else if (key == Qt::Key_Escape)
      close();
    return;
  }
  if (title.mode == Title::Locked) {
    held |= chordBit(key);
    if (held == 7)
      unlock();
    else if (key == Qt::Key_Escape)
      showTitle(Title::Empty);
    else if (start)
      titleMessage("Hold A S D together!");
    return;
  }
  if (title.option == 4) {
    auto &c = title.cursor;
    if (key == Qt::Key_Escape) {
      title.digits = stageCode(choice.level, !choice.campaign);
      title.option = 1;
    } else if (start) {
      auto parsed = readCode(title.digits);
      if (!parsed) {
        titleMessage("Invalid code");
        return;
      }
      choice = *parsed;
      title.option = 1;
    } else if (key == Qt::Key_Left || key == Qt::Key_Right)
      c = (c + (key == Qt::Key_Left ? 11 : 1)) % 12;
    else if (key == Qt::Key_Up || key == Qt::Key_Down)
      title.digits[c] = QChar(
          '0' +
          (title.digits.at(c).digitValue() + (key == Qt::Key_Up ? 9 : 1)) % 10);
    else if (key == Qt::Key_Backspace)
      c = (c + 11) % 12;
    else if (key >= Qt::Key_0 && key <= Qt::Key_9) {
      title.digits[c] = QChar(key);
      c = (c + 1) % 12;
    }
  } else if (key == Qt::Key_Escape)
    showTitle(Title::Locked);
  else if (key == Qt::Key_Down) {
    if (++title.option == 4)
      title.cursor = 0;
  } else if (key == Qt::Key_Up)
    title.option = std::max(0, title.option - 1);
  else if (start) {
    if (title.option == 1)
      transition(true);
    else if (title.option == 2)
      choose(true);
    else if (title.option == 3)
      toggleSettings();
    else
      title.option = 1;
  } else if (key >= Qt::Key_0 && key <= Qt::Key_9) {
    title.option = 4;
    title.cursor = 0;
    titleKey(key);
  }
  update();
}
void paintTitle(QPainter &p) {
  p.fillRect(rect(), Qt::black);
  bool wide = cfg.value("wide", true).toBool();
  auto size = playSize(wide);
  QRect target(QPoint(), size);
  target.moveCenter(rect().center());
  auto frame = title.draw(choice.level, -1, wide,
                          screen == 2 ? settingsRows() : QStringList{}, row, borderFor(size));
  applyFade(frame);
  p.drawImage(target, frame);
}
