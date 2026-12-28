#include "devices.h"
#ifdef NATIVE_TEST
#include "graphics.h"
#include "sound.h"
#include "title.h"
#include <QContextMenuEvent>
#include <QMenu>
#include <QMouseEvent>
#endif
#include "view.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMessageBox>
#include <QSettings>
#include <QSaveFile>
#include <QStandardPaths>
#include <QDir>
#include <QTimer>
#include "../../ports/android/touch.h"
#include "startup.h"
int tests();
struct Window : QWidget {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
  TouchPad controls;
  bool event(QEvent *ev)override{
    if(ev->type()==QEvent::TouchCancel){controls.direction=0;controls.jump=false;}
    if(screen==1 && pauseRow<0 && !fade && (ev->type()==QEvent::TouchBegin || ev->type()==QEvent::TouchUpdate || ev->type()==QEvent::TouchEnd)){
      int dir=0;bool jump=false,pause=false;
      TouchPad::Layout layout(size());
      for(const auto &point:static_cast<QTouchEvent*>(ev)->points()){
        if(point.state()==QEventPoint::Released)continue;
        int hit=layout.hit(point.position());
        if(hit==6 && point.state()==QEventPoint::Pressed)pause=true;
        if(hit==5)jump=true;
        if(hit>=1 && hit<=4)dir=hit;
      }
      if(pause){dir=0;jump=false;action(Qt::Key_Escape);}
      else{
        if(dir && dir!=controls.direction){
          constexpr int keys[]={0,Qt::Key_Left,Qt::Key_Down,Qt::Key_Right,Qt::Key_Up};
          action(keys[dir]);
        }
        if(jump && !controls.jump)action(game.running?Qt::Key_Space:Qt::Key_Up);
      }
      controls.direction=dir;controls.jump=jump;
      update();ev->accept();return true;
    }
    return QWidget::event(ev);
  }
#endif
  Devices io;
  QSettings cfg{"BlueSpheres", "Recompiled"};
  Game game;
  Bytes layouts;
#ifdef NATIVE_TEST
  Bytes base;
  Graphics graphics;
  StageAudio audio;
#include "menu.h"
#include "settings.h"
#include "transitions.h"
#endif
  PlayerArt art;
  Choice choice{};
  int screen = 0, row = 0;
  bool busy = false, wasd = false, swap = false;
  QTimer clockTimer;
  QElapsedTimer elapsed;
  qint64 debt = 0, lastTick = 0;
  QStringList menu = {"ORIGINAL BLUE SPHERES", "INSERT CARTRIDGE",
                      "GENERATE FROM PC FILE", "SETTINGS", "EXIT"};
  Window() {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    setAttribute(Qt::WA_AcceptTouchEvents);
#endif
    setWindowTitle("BLUE SPHERES RECOMPILED");
    wasd = cfg.value("wasd", false).toBool();
    swap = cfg.value("swap", false).toBool();
    resolution();
    if (cfg.value("full", false).toBool())
      setWindowState(Qt::WindowFullScreen);
    elapsed.start();
    connect(&clockTimer, &QTimer::timeout, this, [this] {
      auto now = elapsed.nsecsElapsed();
      auto dt = now - lastTick;
      lastTick = now;
      if (busy)
        return;
#if !defined(__ANDROID__) && !defined(__EMSCRIPTEN__)
      int b = io.poll();
#ifdef NATIVE_TEST
      if (!fade && screen == 0 && title.mode != Title::Results && io.pad) {
        auto down = [&](SDL_GameControllerButton button) {
          return SDL_GameControllerGetButton(io.pad, button);
        };
        if (title.mode == Title::Locked && down(SDL_CONTROLLER_BUTTON_A) &&
            down(SDL_CONTROLLER_BUTTON_B) &&
            (down(SDL_CONTROLLER_BUTTON_X) || down(SDL_CONTROLLER_BUTTON_Y))) {
          unlock();
          b = -1;
        } else if (title.mode == Title::Locked && b >= 0 && b <= 3)
          b = -1;
        if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
          titleKey(Qt::Key_F);
          b = -1;
        }
        if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {
          titleKey(Qt::Key_R);
          b = -1;
        }
      }
#endif
      if (b >= 0) {
        int key =
            b == SDL_CONTROLLER_BUTTON_DPAD_LEFT    ? Qt::Key_Left
            : b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT ? Qt::Key_Right
            : b == SDL_CONTROLLER_BUTTON_DPAD_UP    ? Qt::Key_Up
            : b == SDL_CONTROLLER_BUTTON_DPAD_DOWN  ? Qt::Key_Down
            : b == SDL_CONTROLLER_BUTTON_START      ? Qt::Key_Return
            : b == (swap ? 1 : 0)
                ? (screen == 1 && pauseRow < 0 && !game.result ? Qt::Key_Space
                                                               : Qt::Key_Return)
            : b == (swap ? 0 : 1) ? Qt::Key_Escape
                                  : 0;
        action(key);
      }
#endif
#ifdef NATIVE_TEST
      audio.pause(!isActiveWindow() || pauseRow >= 0);
      if (pauseRow >= 0)
        return;
      if (fade) {
        if (isActiveWindow()) {
          debt += std::min<qint64>(dt, 100000000) * 60;
          while (fade && debt >= 1000000000) {
            debt -= 1000000000;
            advanceFade();
          }
          update();
        }
        return;
      }
      if ((screen == 0 || screen == 2) && isActiveWindow()) {
        debt += std::min<qint64>(dt, 100000000) * 60;
        if (debt >= 1000000000) {
          title.tick += debt / 1000000000;
          if (title.mode == Title::Results && title.perfect &&
              title.tick >= 600)
            transition(false);
          debt %= 1000000000;
          update();
        }
        return;
      }
#endif
      if (screen == 1 && isActiveWindow()) {
        constexpr qint64 second = 1000000000;
        debt += std::min<qint64>(dt, second / 10) * 60;
        if (debt < second)
          return;
        while (debt >= second) {
          debt -= second;
#ifdef NATIVE_TEST
          int effect = game.step(false, false);
          audio.effect(effect);
          if (game.result != 0) {
            transition(false);
            break;
          }
#else
          io.tone(game.step(false, false), volume());
#endif
        }
        update();
      }
    });
    clockTimer.setTimerType(Qt::PreciseTimer);
    clockTimer.start(4);
  }
  int volume() { return cfg.value("effects", 60).toInt(); }
  void resolution() {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    return;
#endif
    int w = cfg.value("width", 960).toInt();
    resize(w, w * 9 / 16);
  }
  void reset() {
    game = Game{assemble(layouts, choice.level)};
#ifdef NATIVE_TEST
    art.character = character();
    game.initialize(base);
    audio.start(io.audio, base, volume());
#endif
    screen = 1;
    debt = 0;
    lastTick = elapsed.nsecsElapsed();
  }
  void launch() {
    QString path = cfg.value("base").toString();
    if (row == 1 || !QFileInfo(path).isFile())
      path = QFileDialog::getOpenFileName(
          this, "Sonic & Knuckles or combined Sonic 1 ROM");
    if (path.isEmpty())
      return;
    auto raw = rom(path);
    bool combined =
        raw.size() == 2621440 && raw.mid(0x200180, 13) == "GM 00001009-0";
    if (combined)
      raw.truncate(2097152);
    layouts = chunks(raw);
#ifdef NATIVE_TEST
    base = raw;
    graphics.load(base);
#endif
    art.load(raw);
    cfg.setValue("base", path);
    choice = {0, true};
    if (row == 1 && !combined) {
      auto other =
          QFileDialog::getOpenFileName(this, "Insert Genesis cartridge");
      if (other.isEmpty())
        return;
      auto cart = rom(other);
      choice = cartridge(cart);
      QMessageBox::information(
          this, "Cartridge",
          QString::fromLatin1(cart.mid(0x180, 14)) +
              (choice.campaign ? "   •   Campaign" : "   •   Single stage"));
    }
    if (row == 2) {
      auto other =
          QFileDialog::getOpenFileName(this, "Generate from file contents");
      if (other.isEmpty())
        return;
      choice = {pc(other), false};
    }
    reset();
  }
  void keyPressEvent(QKeyEvent *e) override {
    if (e->isAutoRepeat())
      return;
    int key = e->key();
    if(key==Qt::Key_Back)key=Qt::Key_Escape;
    if (wasd && screen != 0) {
      if (key == Qt::Key_A)
        key = Qt::Key_Left;
      if (key == Qt::Key_D)
        key = Qt::Key_Right;
      if (key == Qt::Key_W)
        key = Qt::Key_Up;
      if (key == Qt::Key_S)
        key = Qt::Key_Down;
    }
    action(key);
  }
  void action(int key) {
    if (busy)
      return;
#ifdef NATIVE_TEST
    if (fade)
      return;
    if (screen == 1 && !game.result &&
        (key == Qt::Key_Escape || pauseRow >= 0)) {
      pauseKey(key);
      return;
    }
    if (screen == 0 && title.mode == Title::Results && key != Qt::Key_F11 &&
        key != Qt::Key_F10) {
      if (key && (!title.perfect || title.tick >= 300))
        transition(false);
      return;
    }
    if (screen == 2 && key != Qt::Key_F10 && key != Qt::Key_F11) {
      settingsKey(key);
      return;
    }
    if (screen == 0 && key != Qt::Key_F10 && key != Qt::Key_F11) {
      titleKey(key);
      return;
    }
    if (key == Qt::Key_F10) {
      cfg.setValue("wide", !cfg.value("wide", true).toBool());
      update();
      return;
    }
#endif
    if (key == Qt::Key_Escape) {
#ifdef NATIVE_TEST
      showTitle(screen == 1 ? Title::Ready : title.mode);
      return;
#endif
      screen = 0;
      row = 0;
    } else if (key == Qt::Key_F11) {
      if (isFullScreen())
        showNormal();
      else
        showFullScreen();
      cfg.setValue("full", isFullScreen());
    } else if (screen == 1) {
      if (game.result) {
        if (key == Qt::Key_Return) {
          if (game.result > 0 && choice.campaign)
            choice.level =
                (choice.level + (game.rings >= game.board.target ? 10 : 1)) %
                128016000;
#ifdef NATIVE_TEST
          transition(true);
#else
          reset();
#endif
        }
      } else {
        if (key == Qt::Key_Up) {
#ifdef NATIVE_TEST
          game.up = true;
#endif
          game.running = true;
          game.back = false;
        }
        if (key == Qt::Key_Space && game.running && !game.air)
          game.jumpRequested = true;
        if (!game.spin && (key == Qt::Key_Left || key == Qt::Key_Right))
          game.turn = key == Qt::Key_Left ? -1 : 1;
      }
    } else if (key == Qt::Key_Down || key == Qt::Key_Up)
      row = (row + (key == Qt::Key_Down ? 1 : 4)) % 5;
    else if (key == Qt::Key_Return || key == Qt::Key_Enter) {
      if (screen == 2) {
        if (row == 0) {
          int w = cfg.value("width", 960).toInt();
          cfg.setValue("width", w == 960 ? 1280 : w == 1280 ? 1920 : 960);
          resolution();
        }
        if (row == 1)
          action(Qt::Key_F11);
        if (row == 2)
          cfg.setValue("effects", (volume() + 20) % 120);
        if (row == 3)
          cfg.setValue("wasd", wasd = !wasd);
        if (row == 4)
          cfg.setValue("swap", swap = !swap);
      } else if (row == 4)
        close();
      else if (row == 3) {
        screen = 2;
        row = 0;
      } else {
        busy = true;
        try {
          launch();
        } catch (std::exception &e) {
          cfg.remove("base");
          QMessageBox::warning(this, "Unable to start", e.what());
        }
        busy = false;
      }
    }
    update();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor("#090930"));
#ifdef NATIVE_TEST
    if (screen == 0 || screen == 2) {
      paintTitle(p);
      return;
    }
    if (screen == 1) {
      bool wide = cfg.value("wide", true).toBool();
      QSize size = playSize(wide);
      QRect target(QPoint(), size);
      target.moveCenter(rect().center());
      auto frame =
          graphics.render(game, art, choice.level, wide, pauseRow >= 0, borderFor(size));
      if (pauseRow >= 0) {
        QPainter overlay(&frame);
        overlay.drawImage((frame.width() - 320) / 2, 0,
                          title.draw(0, pauseRow));
      }
      applyFade(frame);
      p.drawImage(target, frame);
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
      if(!fade && pauseRow<0)
#ifdef __EMSCRIPTEN__
        if(EM_ASM_INT({return navigator.maxTouchPoints>0;}))
#endif
        controls.paint(p,this->size());
#endif
      return;
    }
#endif
    double scale = std::min(width() / 960., height() / 540.);
    p.translate((width() - 960 * scale) / 2, (height() - 540 * scale) / 2);
    p.scale(scale, scale);
    p.setClipRect(0, 0, 960, 540);
    p.setRenderHint(QPainter::Antialiasing);
#ifndef NATIVE_TEST
    if (screen == 1) {
      scene(p, game, choice.level, art);
      return;
    }
#endif
    QLinearGradient sky(0, 0, 0, 540);
    sky.setColorAt(0, QColor("#141244"));
    sky.setColorAt(1, QColor("#0755aa"));
    p.fillRect(0, 0, 960, 540, sky);
    for (int i = 0; i < 120; i++) {
      p.setPen(QColor("#92ceff"));
      p.drawPoint(i * 733 % 960, i * i % 540);
    }
    for (int i = 0; i < 6; i++) {
      orb(p, 50 + i * 23, 495 - i * 70, 54 - i * 7, i == 2 ? 1 : 2);
      orb(p, 910 - i * 23, 495 - i * 70, 54 - i * 7, i == 4 ? 1 : 2);
    }
    label(p, 30, 62, "BLUE SPHERES");
    label(p, 106, 25, screen == 2 ? "SETTINGS" : "R E C O M P I L E D",
          QColor("#ffdc34"));
    QStringList list = menu;
    if (screen == 2)
      list = QStringList{
          QString("WIDTH    %1").arg(cfg.value("width", 960).toInt()),
          isFullScreen() ? "FULLSCREEN" : "WINDOWED",
          QString("AUDIO    %1%").arg(volume()),
          wasd ? "KEYS    WASD" : "KEYS    ARROWS",
          swap ? "PAD    B / A" : "PAD    A / B"};
    for (int i = 0; i < 5; i++) {
      if (i == row)
        p.fillRect(232, 184 + 53 * i, 496, 46, QColor("#d92449"));
      label(p, 186 + i * 53, 24, list[i], i == row ? Qt::yellow : Qt::white);
    }
#ifdef NATIVE_TEST
    label(p, 452, 15,
          cfg.value("wide", true).toBool() ? "F10   WIDESCREEN 16:9"
                                           : "F10   ORIGINAL 4:3");
#endif
    label(p, 481, 15,
          "↑ ↓   SELECT       ENTER   CONFIRM       ESC   MENU       F11   "
          "DISPLAY");
  }
};
#ifdef __EMSCRIPTEN__
#include "browser.h"
#else
int main(int argc, char **argv) {
  if (argc > 1 && Bytes(argv[1]) == "--test")
    return tests();
  QApplication app(argc, argv);
  QPixmap star;
  check(star.loadFromData(assets_star_png,assets_star_png_len),"Star icon");
  app.setWindowIcon(QIcon(star));
  auto card=startupCard();
  bool smoke=argc>1 && Bytes(argv[1])=="--smoke";
  if(smoke)card.save("build/startup.png");
  auto available=app.primaryScreen()->availableSize();
  auto bounds=available*0.88;
  if(card.width()>bounds.width() || card.height()>bounds.height())
    card=card.scaled(bounds,Qt::KeepAspectRatio,Qt::SmoothTransformation);
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
  QPixmap backdrop(available);
  backdrop.fill(Qt::black);
  {QPainter p(&backdrop);p.drawPixmap((backdrop.width()-card.width())/2,(backdrop.height()-card.height())/2,card);}
  card=backdrop;
#endif
  QSplashScreen splash(card);
  if(!smoke){
    splash.show();
    app.processEvents();
  }
  Window w;
#ifdef NATIVE_TEST
  w.setWindowTitle("BLUE SPHERES RECOMPILED   •   R  Insert ROM    F  PC file    F2  "
                   "Settings    F10  Aspect");
  w.initTitle(!smoke);
  if(smoke){ w.loadBase(rom("test roms/Sonic & Knuckles.zip")); w.showTitle(Title::Empty); }
#endif
  if (smoke) {
    w.show();
    w.grab();
#ifdef NATIVE_TEST
    check(w.title.mode == Title::Empty, "Empty title");
    w.title.tick = 254;
    check(w.title.draw(0, -1, true).copy(54, 0, 320, 224) == w.title.draw(0),
          "Title center");
    w.title.draw(0).scaled(640, 480).save("build/insert.png");
    for (auto path :
         {"reference roms/Sonic & Knuckles + Sonic The Hedgehog.zip",
          "test roms/Sonic The Hedgehog (USA, Europe).zip"}) {
      bool rejected = false;
      try {
        w.insertRom(path);
      } catch (const std::exception &) {
        rejected = true;
      }
      check(rejected && w.title.mode == Title::Empty, "Standalone ROM only");
    }
    SDL_Delay(150);
    auto titleBlocks = w.audio.blocks.load();
    w.insertRom("test roms/Sonic & Knuckles.zip");
    check(titleBlocks > 3 && w.audio.blocks.load() >= titleBlocks,
          "Continuous title playback");
    w.title.tick = 254;
    check(w.title.draw(0, -1, true).copy(54, 0, 320, 224) == w.title.draw(0),
          "Title center");
    w.title.draw(0).scaled(640, 480).save("build/no-way.png");
    auto remembered = w.cfg.value("base").toString();
    check(QFileInfo(remembered).isAbsolute(), "Absolute ROM path");
    try { w.insertRom("test roms/Sonic The Hedgehog (USA, Europe).zip"); }
    catch (const std::exception &) {}
    check(w.cfg.value("base").toString()==remembered,"Retain last valid selection");
    w.showTitle(Title::Empty);
    w.initTitle();
    check(w.title.mode==Title::Locked && w.choice.campaign,"Restore last ROM");
    w.action(Qt::Key_A);
    w.action(Qt::Key_S);
    check(w.title.mode == Title::Locked, "Incomplete chord");
    w.action(Qt::Key_D);
    check(w.title.mode == Title::Ready, "Title chord");
    w.title.tick = 254;
    check(w.title.draw(0, -1, true).copy(54, 0, 320, 224) == w.title.draw(0),
          "Title center");
    w.title.draw(0).scaled(640, 480).save("build/get-blue.png");
    w.title.draw(0, -1, true).scaled(856, 480).save("build/title-wide.png");
    w.action(Qt::Key_Down);
    check(w.title.option == 2, "Choose a game row");
    w.title.draw(0).scaled(640, 480).save("build/choose.png");
    w.selectFile("test roms/EarthboundBackground.exe");
    check(w.choice.level == 67877574 && w.title.mode == Title::Ready,
          "PC selection");
    w.selectFile("test roms/reliberty-builder-v0.10.0-linux-x86_64.AppImage");
    check(w.choice.level == 108597564 && !w.choice.campaign,
          "AppImage selection");
    w.action(Qt::Key_Down);
    w.action(Qt::Key_Down);
    w.action(Qt::Key_Down);
    check(w.title.option == 4, "Code row");
    w.title.digits = "000000000000";
    w.action(Qt::Key_Return);
    check(w.title.showingNotice(), "Invalid code marquee");
    w.title.draw(0).scaled(640, 480).save("build/notice.png");
    w.title.tick += 299;
    check(w.title.showingNotice(), "Notice duration");
    ++w.title.tick;
    check(!w.title.showingNotice(), "Notice expiry");
    for (auto ch : QString("365989603263"))
      w.action(ch.unicode());
    w.action(Qt::Key_Return);
    check(w.choice.level == 0 && w.choice.campaign && w.title.option == 1,
          "Code entry");
    w.action(Qt::Key_Return);
    check(w.fade == 1, "Stage fade");
    for (int i = 0; i < 44; ++i) {
      QImage sample(1, 1, QImage::Format_RGB32);
      sample.fill(Qt::black);
      w.applyFade(sample);
      if (i == 6)
        check(sample.pixel(0, 0) == qRgb(255, 0, 0), "Fade channel order");
      if (i == 21 || i == 22)
        check(sample.pixel(0, 0) == qRgb(255, 255, 255), "White midpoint");
      w.advanceFade();
    }
    check(w.screen == 1 && !w.fade, "Stage start");
    w.action(Qt::Key_Escape);
    w.grab().scaledToWidth(856).save("build/pause.png");
    check(w.pauseRow == 0, "Pause");
    w.action(Qt::Key_Return);
    check(w.pauseRow == -1, "Resume");
    w.game.result = 1;
    w.transition(false);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
    check(w.title.mode == Title::Results, "Stage clear");
    w.title.tick = 88;
    w.title.draw(0).scaled(640, 480).save("build/results.png");
    w.action(Qt::Key_Return);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
    check(w.title.mode == Title::Locked && w.choice.level == 1,
          "Results return");
    w.reset();
    w.game.result = 1;
    w.game.m.re442 = 0;
    w.transition(false);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
    w.action(Qt::Key_Return);
    check(!w.fade && w.title.perfect, "Perfect delay");
    w.title.tick = 320;
    w.title.draw(1, -1, true).scaled(856, 480).save("build/perfect.png");
    w.action(Qt::Key_Return);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
    check(w.title.mode == Title::Locked && w.choice.level == 11,
          "Perfect progression");
    w.choice.level = 0;
    w.unlock();
#endif
    w.layouts = chunks(rom("test roms/Sonic & Knuckles.zip"));
    w.art.load(rom("test roms/Sonic & Knuckles.zip"));
    w.reset();
    w.action(Qt::Key_Up);
    w.grab().scaledToWidth(640).save("build/preview.png");
#ifdef NATIVE_TEST
    w.reset();
    for (int i = 0; i < 192; i++)
      w.game.step(false, false);
    bool crossed[2]{};
    for (int i = 0; i < 196; i++) {
      if (i == 90 || i == 152)
        w.game.turn = -1;
      if (i == 121)
        w.game.turn = 1;
      w.game.step(false, false);
      auto classic = w.graphics.render(w.game, w.art, 0);
      auto wide = w.graphics.render(w.game, w.art, 0, true);
      if (i >= 98 && i <= 113)
        wide.scaled(856, 448).save(QString("build/turn%1.png").arg(i));
      // Offscreen objects can overlap the first or last half-sprite.
      check(wide.copy(70, 0, 288, 224) == classic.copy(16, 0, 288, 224),
            "Widescreen interior");
      for (int edge = 0; edge < 2; ++edge) {
        int x = edge ? 319 : 0;
        for (int y = 0; y < 224 && !crossed[edge]; ++y) {
          auto pixel = wide.pixel(x + 54, y);
          if (pixel != classic.pixel(x, y) &&
              pixel == wide.pixel(x + 54 + (edge ? 1 : -1), y)) {
            crossed[edge] = true;
            wide.scaled(856, 448).save(QString("build/seam%1.png").arg(edge));
          }
        }
      }
    }
    check(crossed[0] && crossed[1], "Sprites cross both viewport edges");
    check(w.game.board.blue() == 73 && w.game.m.re442 == 81,
          "Three-turn stage trace");
    w.action(Qt::Key_F10);
    w.grab();
    w.action(Qt::Key_F10);
    w.audio.effect(101);
    auto before = w.audio.blocks.load();
    SDL_Delay(300);
    printf("Audio blocks during 300 ms UI stall: %u, underruns: %u\n",
           w.audio.blocks.load() - before, w.audio.underruns.load());
    check(w.audio.blocks.load() > before + 8 && !w.audio.underruns,
          "Independent playback");
    puts("196 frames matched, 73 blue and 81 rings remaining");
    w.graphics.render(w.game, w.art, 0, true)
        .scaled(854, 480)
        .save("build/wide.png");
    w.graphics.render(w.game, w.art, 0)
        .scaled(640, 480)
        .save("build/stage.png");
#endif
    w.action(Qt::Key_Left);
    check(w.game.running && w.game.turn == -1 && !w.grab().isNull() &&
              w.io.audio,
          "Smoke failed");

    w.action(Qt::Key_Escape);
#ifdef NATIVE_TEST
    w.action(Qt::Key_Down);
    w.action(Qt::Key_Return);
    for (int i = 0; i < 44; ++i)
      w.advanceFade();
    check(!w.screen && w.title.mode == Title::Ready, "Pause quit");
    SDL_Delay(120);
    auto musicBlocks = w.audio.blocks.load();
    w.action(Qt::Key_Down);
    w.action(Qt::Key_Down);
    w.action(Qt::Key_Return);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
    check(w.screen == 2, "Settings fade");
    w.grab().scaledToWidth(856).save("build/settings-menu.png");
    for (int i = 0; i < 4; i++) {
      w.art.character = i;
      w.graphics.render(w.game, w.art, 0, true)
          .scaled(856, 448)
          .save(QString("build/character%1.png").arg(i));
    }
    auto visible = [](const QImage &img) {
      for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x)
          if (qAlpha(img.pixel(x, y)))
            return true;
      return false;
    };
    for (int n = 1; n <= 11; n++)
      check(visible(w.art.fox[n]), "Tails body mapping");
    for (int n = 1; n <= 14; n++)
      check(visible(w.art.tails[n]), "Tails tail mapping");
    w.art.character = 1;
    Game trace{assemble(w.layouts, 0)};
    trace.initialize(w.base);
    unsigned seen = 0;
    for (int i = 0; i < 215; i++) {
      trace.step(false, false);
      seen |= 1u << (trace.tailClock >> 16);
    }
    check(seen == 0x3fff, "Tail animation cycle");
    w.graphics.render(trace, w.art, 0, true)
        .scaled(856, 448)
        .save("build/duo.png");
    for (int i = 0; i < 4; i++) {
      int old = w.character();
      w.action(Qt::Key_Right);
      check(w.character() == (old + 1) % 4, "Player selection");
    }
    w.action(Qt::Key_Escape);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
    check(w.screen == 0 && w.title.option == 3, "Settings return");
    SDL_Delay(100);
    check(musicBlocks > 3 && w.audio.blocks.load() > musicBlocks,
          "Settings music continuity");
    w.action(Qt::Key_F2);
    for (int i = 0; i < 44; i++)
      w.advanceFade();
#else
    w.row = 3;
    w.action(Qt::Key_Return);
#endif
    w.row = 3;
    w.action(Qt::Key_Return);
    w.cfg.sync();
    check(w.cfg.status() == QSettings::NoError, "Save failed");
    puts("Display, controls, dummy audio and settings OK");
    return 0;
  }
  QTimer::singleShot(1500,&w,[&]{
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
  w.showFullScreen();
  auto fit = [&w]{ w.setGeometry(QGuiApplication::primaryScreen()->availableGeometry()); };
  QObject::connect(QGuiApplication::primaryScreen(), &QScreen::availableGeometryChanged,&w,fit);
  QTimer::singleShot(100,&w,fit);
#else
  w.show();
#endif
  splash.finish(&w);
  });
  return app.exec();
}

#endif
