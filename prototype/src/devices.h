#pragma once
#include <SDL.h>
#include <cmath>
#ifdef __EMSCRIPTEN__
struct Devices{int audio=1;};
#elif defined(__ANDROID__)
struct Devices{
 MobileAudio device;
 SDL_AudioDeviceID audio=device.start()?&device:nullptr;
};
#else
struct Devices {
  SDL_GameController *pad = nullptr;
  SDL_AudioDeviceID audio = 0;
  Devices() {
    SDL_Init(SDL_INIT_GAMECONTROLLER);
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
      SDL_AudioSpec s{};
#ifdef NATIVE_TEST
      s.freq = 53267;
      s.channels = 2;
#else
      s.freq = 44100;
      s.channels = 1;
#endif
      s.format = AUDIO_S16SYS;
      s.samples = 512;
      audio = SDL_OpenAudioDevice(nullptr, 0, &s, nullptr, 0);
      if (audio)
        SDL_PauseAudioDevice(audio, 0);
    }
  }
  ~Devices() {
    if (audio)
      SDL_CloseAudioDevice(audio);
    if (pad)
      SDL_GameControllerClose(pad);
    SDL_Quit();
  }
  void tone(int event, int volume) {
    if (!audio || !event || !volume)
      return;
    short samples[4410];
    for (int i = 0; i < 4410; i++)
      samples[i] = volume * 70 * (1 - i / 4410.) *
                   sin(i * .00014248 * (event * 205 + 80));
    SDL_ClearQueuedAudio(audio);
    SDL_QueueAudio(audio, samples, sizeof samples);
  }
  int poll() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_CONTROLLERDEVICEADDED && !pad)
        pad = SDL_GameControllerOpen(e.cdevice.which);
      if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad &&
          !SDL_GameControllerGetAttached(pad)) {
        SDL_GameControllerClose(pad);
        pad = nullptr;
      }
      if (e.type == SDL_CONTROLLERBUTTONDOWN)
        return e.cbutton.button;
    }
    return -1;
  }
};

#endif
