#pragma once
#include "core.h"
#include <SDL.h>
void soundStart(const Bytes &);
bool soundFrame(SDL_AudioDeviceID, int event, int volume);
int soundTest(const Bytes &);

#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
#ifdef __EMSCRIPTEN__
#include <QTimer>
#endif

// Single owner of the generated driver's state during playback.
class StageAudio {
  SDL_AudioDeviceID device = 0;
  std::mutex lock;
  std::deque<int> commands;
  std::atomic<bool> paused{false};
  std::atomic<bool> stopping{false};
#ifdef __EMSCRIPTEN__
  QTimer worker;
#else
  std::thread worker;
#endif

public:
  std::atomic<int> gain{60};
  std::atomic<unsigned> underruns{0}, blocks{0};
  ~StageAudio() { stop(); }
  void start(SDL_AudioDeviceID, const Bytes &, int, bool title = false,
             bool results = false);
  bool active() const { return device != 0; }
  void stop();
  void effect(int);
  void pause(bool value) { paused = value; }
};
