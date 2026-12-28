// Included in Window. Keep the current title mode and audio stream alive.
void toggleSettings() {
  if (base.isEmpty()) {
    titleMessage("Insert a ROM!");
    return;
  }
  transition(false);
  settingsFade = true;
  held = 0;
  row = 0;
}
int character() const {
  return std::clamp(cfg.value("character", 0).toInt(), 0, 3);
}
void settingsKey(int key) {
  int delta = key == Qt::Key_Left ? -1 : 1;
  if (key == Qt::Key_Escape || key == Qt::Key_F2) {
    toggleSettings();
    return;
  }
  if (key == Qt::Key_Up || key == Qt::Key_Down) {
    row = (row + (key == Qt::Key_Up ? 6 : 1)) % 7;
    audio.effect(0xaa);
  } else if (key == Qt::Key_Return || key == Qt::Key_Enter ||
             key == Qt::Key_Left || key == Qt::Key_Right) {
    audio.effect(0x65);
    switch (row) {
    case 0:
      cfg.setValue("character", (character() + delta + 4) % 4);
      break;
    case 1: {
      constexpr int sizes[] = {960, 1280, 1920};
      int width = cfg.value("width", 960).toInt();
      int index = width == 960 ? 0 : width == 1280 ? 1 : 2;
      cfg.setValue("width", sizes[(index + delta + 3) % 3]);
      resolution();
      break;
    }
    case 2:
      action(Qt::Key_F11);
      break;
    case 3:
      cfg.setValue("effects", (volume() + 120 + 20 * delta) % 120);
      audio.gain = volume();
      break;
    case 4:
      cfg.setValue("wasd", wasd = !wasd);
      break;
    case 5:
      cfg.setValue("swap", swap = !swap);
      break;
    case 6:
      toggleSettings();
      break;
    }
  }
  update();
}
QStringList settingsRows() const {
  static const QStringList names = {"SONIC", "SONIC AND TAILS", "TAILS",
                                    "KNUCKLES"};
  return {names[character()],
          QString::number(cfg.value("width", 960).toInt()),
          isFullScreen() ? "FULLSCREEN" : "WINDOWED",
          QString::number(cfg.value("effects", 60).toInt()),
          wasd ? "WASD" : "ARROWS",
          swap ? "B A" : "A B",
          "BACK"};
}
