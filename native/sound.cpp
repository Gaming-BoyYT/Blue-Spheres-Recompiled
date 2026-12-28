#include "sound.h"
#include <sega_psg.h>
#include <ymfm_opn.h>
extern "C" {
#include <sms_runtime.h>
void genesis_z80_program_step();
Z80State g_z80;
}
namespace {
Bytes image, ram;
uint32_t bank;
uint64_t samples;
bool failed;
ymfm::ymfm_interface host;
std::unique_ptr<ymfm::ym2612> fm;
int peak, writes, psgWrites;
bool titleTrack, resultsTrack;
std::unique_ptr<sega_psg, decltype(&sega_psg_destroy)>
    psg(sega_psg_create(SEGA_PSG_GENESIS, 53693175), sega_psg_destroy);
} // namespace
extern "C" uint8_t sms_read8(uint16_t addr) {
  if (addr < 0x4000)
    return ram.at(addr & 8191);
  if (addr >= 0x8000) {
    unsigned index = bank + (addr & 32767);
    return index < unsigned(image.size()) ? image.at(index) : 255;
  }
  if (addr <= 0x4003)
    return fm->read_status();
  return 255;
}
extern "C" void sms_write8(uint16_t addr, uint8_t val) {
  if (addr < 0x4000)
    ram[addr & 8191] = char(val);
  else if (addr <= 0x4003) {
    fm->write(addr & 3, val);
    writes++;
  } else if ((addr & 0xff1f) == 0x7f11) {
    sega_psg_write(psg.get(), val);
    ++psgWrites;
  } else if ((addr & 0xff00) == 0x6000)
    bank = ((bank >> 1) & 0x7f8000) | ((val & 1) << 23);
}
extern "C" void sms_io_out(uint8_t port, uint8_t v) {
  sms_write8((g_z80.b << 8) | port, v);
}
extern "C" uint8_t sms_io_in(uint8_t port) {
  return sms_read8((g_z80.b << 8) | port);
}
extern "C" void sms_dispatch_miss(uint16_t pc) {
  fprintf(stderr, "Untranslated sound driver PC %04x (%02x %02x %02x)\n", pc,
          sms_read8(pc), sms_read8(pc + 1), sms_read8(pc + 2));
  failed = true;
}
void soundStart(const Bytes &b) {
  check(bool(psg), "PSG initialization failed");
  sega_psg_reset(psg.get());
  psgWrites = 0;
  image = b;
  ram = Bytes(8192, 0);
  ram.replace(0, 4459, kos(b, 0xf6960, 4459));
  ram.replace(0x1300, 2115, kos(b, 0xf7760, 2115));
  ram.replace(0x1c00, 16, b.mid(0x1348, 16));
  bank = 0;
  samples = 0;
  failed = false;
  peak = writes = 0;
  g_z80 = {};
  g_z80.a = g_z80.f = 255;
  g_z80.sp = 65535;
  fm = std::make_unique<ymfm::ym2612>(host);
  fm->reset();
}
bool soundFrame(SDL_AudioDeviceID dev, int event, int volume) {
  if (failed || !fm)
    return false;
  Z80State &s = g_z80;
  if (samples == 888 * 3)
    ram[0x1c0a] = image.at(resultsTrack ? 0x4db83
                           : titleTrack ? 0x4cacd
                                        : 0x84ab);
  if (event == 0x66)
    ram[0x1c0a] = char(event);
  else if (event)
    ram[ram.at(0x1c0b) ? 0x1c0c : 0x1c0b] = char(event);
  bool irq = true;
  int16_t buffer[1776];
  for (int i = 0; i < 888; i++) {
    uint64_t end = ++samples * 1008 / 15;
    while (s.cyc < end) {
      if (s.halted)
        s.cyc += 4;
      else
        genesis_z80_program_step();
      if (failed)
        return false;
      if (s.ei_block)
        s.ei_block = 0;
      else if (irq && s.iff1) {
        irq = false;
        s.iff1 = s.iff2 = s.halted = false;
        s.sp -= 2;
        sms_write16(s.sp, s.pc);
        s.wz = s.pc = 0x38;
        s.cyc += 13;
        s.r = (s.r & 128) | ((s.r + 1) & 127);
      }
    }
    ymfm::ym2612::output_data sample;
    fm->generate(&sample);
    sega_psg_advance(psg.get(), 1008);
    int16_t tones[5]{};
    int count = sega_psg_render(psg.get(), tones, 5);
    int mix = 0;
    for (int n = 0; n < count; n++)
      mix += tones[n];
    mix /= std::max(1, count);
    for (int ch = 0; ch < 2; ch++) {
      int v = std::clamp((sample.data[ch] + mix) * volume / 100, -32768, 32767);
      peak = std::max(peak, abs(v));
      buffer[2 * i + ch] = v;
    }
  }
  if (dev)
    return SDL_QueueAudio(dev, buffer, sizeof buffer) == 0;
  return true;
}
int soundTest(const Bytes &b) {
  resultsTrack = true;
  soundStart(b);
  for (int i = 0; i < 600; i++)
    if (!soundFrame(0, 0, 100))
      return 1;
  if (peak < 500)
    return 1;
  resultsTrack = false;
  titleTrack = true;
  soundStart(b);
  for (int i = 0; i < 600; ++i)
    if (!soundFrame(0, i == 100 ? 0xaa : i == 180 ? 0x65 : 0, 100))
      return 1;
  titleTrack = false;
  printf("Title frames 600, FM writes %d, PSG writes %d, peak %d\n", writes,
         psgWrites, peak);
  if (peak < 500 || writes < 1000)
    return 1;
  soundStart(b);
  for (int i = 0; i < 600; i++)
    if (!soundFrame(0,
                    i == 120   ? 101
                    : i == 240 ? 51
                    : i == 360 ? 170
                               : 0,
                    100))
      return 1;
  printf("Driver frames 600, FM writes %d, PSG writes %d, peak %d\n", writes,
         psgWrites, peak);
  return peak < 500 || writes < 1000;
}

void StageAudio::stop() {
#ifdef __EMSCRIPTEN__
  worker.stop();
  worker.disconnect();
  device=0;
#else
  if (worker.joinable()) {
    stopping = true;
    worker.join();
  }
  if (device) {
    SDL_PauseAudioDevice(device, 1);
    SDL_ClearQueuedAudio(device);
    device = 0;
  }
#endif
  commands.clear();
}
void StageAudio::effect(int id) {
  if (!id || !device)
    return;
  std::lock_guard guard(lock);
  if (commands.size() < 32)
    commands.push_back(id);
}
void StageAudio::start(SDL_AudioDeviceID dev, const Bytes &base, int volume,
                       bool title, bool results) {
  stop();
  if (!dev)
    return;
  resultsTrack = results;
  titleTrack = title;
  soundStart(base);
  device = dev;
  paused = false;
  blocks = 0;
  underruns = 0;
  gain = volume;
  stopping = false;
#ifdef __EMSCRIPTEN__
  QObject::connect(&worker,&QTimer::timeout,[this] {
    if (paused || !device) return;
    for(int n=0;n<4 && EM_ASM_INT({return window.needsAudio();});++n) {
      int event=0;
      if(!commands.empty()){event=commands.front();commands.pop_front();}
      if(!soundFrame(device,event,gain.load())){worker.stop();break;}
      ++blocks;
    }
  });
  worker.start(8);
#else
  worker = std::thread([this]() {
    // Queue three stereo blocks before enabling playback. Let the device
    // clock pace the producer even when Qt is busy resizing or painting.
    constexpr unsigned block = 888 * 2 * sizeof(int16_t);
    bool playing = false;
    while (!stopping) {
      if (paused) {
        if (playing)
          SDL_PauseAudioDevice(device, 1);
        playing = false;
        SDL_Delay(4);
        continue;
      }
      unsigned queued = SDL_GetQueuedAudioSize(device);
      if (playing && !queued) {
        ++underruns;
        SDL_PauseAudioDevice(device, 1);
        playing = false;
      }
      if (queued >= 3 * block) {
        if (!playing) {
          SDL_PauseAudioDevice(device, 0);
          playing = true;
        }
        SDL_Delay(2);
        continue;
      }
      int event = 0;
      {
        std::lock_guard guard(lock);
        if (!commands.empty()) {
          event = commands.front();
          commands.pop_front();
        }
      }
      if (!soundFrame(device, event, gain.load()))
        break;
      ++blocks;
    }
  });
#endif
}
