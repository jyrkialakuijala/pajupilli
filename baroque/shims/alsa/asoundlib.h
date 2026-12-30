// What src/midifile.cc names of ALSA. There is no sound device in WebAssembly: the page takes the sound from the renderer (stream.py), and
// the code that would write to a device is never reached.
#pragma once
#include <cstddef>
struct snd_pcm_t;
using snd_pcm_uframes_t = unsigned long;
using snd_pcm_sframes_t = long;
enum { SND_PCM_STREAM_PLAYBACK, SND_PCM_FORMAT_FLOAT_LE, SND_PCM_ACCESS_RW_INTERLEAVED };
inline int snd_pcm_open(snd_pcm_t**, const char*, int, int) { return -1; }
inline int snd_pcm_set_params(snd_pcm_t*, int, int, unsigned, unsigned, int, unsigned) { return -1; }
inline snd_pcm_sframes_t snd_pcm_writei(snd_pcm_t*, const void*, snd_pcm_uframes_t) { return -1; }
inline int snd_pcm_recover(snd_pcm_t*, int, int) { return -1; }
inline int snd_pcm_delay(snd_pcm_t*, snd_pcm_sframes_t*) { return -1; }
inline int snd_pcm_drain(snd_pcm_t*) { return -1; }
inline int snd_pcm_close(snd_pcm_t*) { return -1; }
