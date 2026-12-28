#pragma once
// AAudio queue adapter for the port's stereo output worker.
#include <aaudio/AAudio.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <unistd.h>
struct MobileAudio {
  static constexpr unsigned mask = 16383;
  uint32_t pcm[mask + 1]{};
  std::atomic<unsigned> head{}, tail{};
  std::atomic<bool> paused{true};
  AAudioStream *stream = nullptr;
  static aaudio_data_callback_result_t fill(AAudioStream *, void *user,
                                            void *out, int32_t count) {
    auto &q = *static_cast<MobileAudio *>(user);
    auto *dst = static_cast<uint32_t *>(out);
    unsigned read = q.tail.load(), initial = read, end = q.head.load();
    if (q.paused) {
      memset(out, 0, count * 4);
      return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }
    for (int i = 0; i < count; i++)
      dst[i] = read == end ? 0 : q.pcm[read++ & mask];
    q.tail.compare_exchange_strong(initial, read);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
  }
  bool start() {
    AAudioStreamBuilder *b = nullptr;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK)
      return false;
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setSampleRate(b, 53267);
    AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setDataCallback(b, fill, this);
    auto status = AAudioStreamBuilder_openStream(b, &stream);
    AAudioStreamBuilder_delete(b);
    return status == AAUDIO_OK &&
           AAudioStream_requestStart(stream) == AAUDIO_OK;
  }
  ~MobileAudio() {
    if (stream)
      AAudioStream_close(stream);
  }
};
using SDL_AudioDeviceID = MobileAudio *;
inline void SDL_Delay(unsigned ms) { usleep(ms * 1000); }
inline unsigned SDL_GetQueuedAudioSize(MobileAudio *q) {
  return 4 * (q->head.load() - q->tail.load());
}
inline void SDL_PauseAudioDevice(MobileAudio *q, int pause) {
  q->paused = pause;
}
inline void SDL_ClearQueuedAudio(MobileAudio *q) { q->tail = q->head.load(); }
inline int SDL_QueueAudio(MobileAudio *q, const void *buffer, unsigned bytes) {
  unsigned pos = q->head.load();
  if (pos - q->tail.load() + bytes / 4 > q->mask)
    return -1;
  for (unsigned i = 0; i < bytes / 4; ++i)
    memcpy(q->pcm + ((pos + i) & q->mask),
           static_cast<const char *>(buffer) + 4 * i, 4);
  q->head = pos + bytes / 4;
  return 0;
}
