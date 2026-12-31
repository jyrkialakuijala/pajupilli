// The engine to a file, without a page: render OUT.wav SECONDS [name=value ...] [at=T name=value ...]
// Names: tempo swing late loose vibrato swell record room voicing (0 unison, 1 close, 2 drop-2, 3 Miller) phrasing bounce front (0 reeds,
// 1 whistler, 2 singers, 3 in turn) move connect, energy humour (0 .. 1; they set the tempo and the other manners anew, so name these after them),
// scene (0 the band only, 1 train, 2 station, 3 telephone, 4 morning, 5 office, 6 old car, 7 rain, 8 laundry, 9 crossing,
// 10 birds, 11 fire, 12 farm, 13 wolves, 14 footsteps, 15 skating, 16 dance floor, 17 announcement, 18 big engine, 19 chaos, 20 own tempos, 21 clock, 22 church bells,
// 23 harbour, 24 cafe, 25 summer night, 26 old record), dance (0 swing, 1 tango, 2 samba, 3 rumba, 4 paso doble, 5 cha-cha-cha), intro (1 with the scene's music, 0 the tune alone), bar (the first bar, from 32 on: of the second chorus, and so on; without its opening), seed,
// solo (a seat's number alone: 0 clarinet, 1 2 altos, 3 4 tenors, 5 baritone, 6 bass, 7 guitar, 8 hi-hat, 9 kick, 10 whistler, 11 mezzo, 12 tenor, 13 lead, 14 baritone,
// 15 bass, 16 17 18 trumpets, 19 20 21 trombones, 22 the drummer's traps), mute (one seat). After at=T: from T seconds on.
// brass (0 none .. 1, as amplitude; 0.6 as it starts), drummer (0 the same bar round and round .. 1 listening: brass.h; 0.6), punch (0 the drums and the brass as they are .. 1 a studio's), snaps (0 none .. 1: the singers' fingers on two and four), shouts (0 none .. 1: the band's, at the ends of the first A and the last). ending (0 as suits the song, 1 .. 20: endings.h), end=1: it ends after the next A part.
// start=T: the band begins T seconds in; the record turns before it.
// keys=FILE: "time seat key" there whenever a key changes. It says the peak, the level, and the share of real time it took.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "sayings.h"

extern "C" { void sw_init(uint32_t, uint32_t, int); void sw_set(int, float); void sw_level(int, float); void sw_play(int); void sw_from(int); void sw_end(int); float* sw_out(); void sw_render(int); void sw_finish(int); int* sw_keys(); int32_t* sw_ask(int); float* sw_cry(int, int, int); void sw_cried(int); int cry_say(int, int, float, uint32_t, uint32_t); float* cry_out(); int cry_criers(); }

int main(int argc, char** argv) {
  if (argc < 3) return std::fprintf(stderr, "render OUT.wav SECONDS [name=value ...] [at=T name=value ...]\n"), 1;
  static const char* const kNames[] = {"tempo", "swing", "late", "loose", "vibrato", "swell", "record", "room", "voicing", "phrasing", "bounce", "front", "move", "connect", "energy", "humour", "scene", "intro", "dance", "ending", "brass", "drummer", "punch", "snaps", "shouts"};
  struct Set { double at; std::string name; double v; };
  std::vector<Set> sets;
  double at = 0, seed = 1, start = 0;
  FILE* keys = nullptr;
  int32_t had_[2] = {0, 0};
  int had[22];
  for (int& k : had) k = -1;
  for (int a = 3; a < argc; ++a) {
    const std::string s = argv[a];
    const size_t e = s.find('=');
    if (e == std::string::npos) return std::fprintf(stderr, "%s: name=value\n", argv[a]), 1;
    if (s.substr(0, e) == "keys") { keys = std::fopen(s.c_str() + e + 1, "w"); continue; }
    const double v = std::atof(s.c_str() + e + 1);
    if (s.substr(0, e) == "at") at = v;
    else if (s.substr(0, e) == "seed") seed = v;
    else if (s.substr(0, e) == "start") start = v;
    else sets.push_back({at, s.substr(0, e), v});
  }
  const auto t0 = std::chrono::steady_clock::now();
  sw_init(0, uint32_t(seed), 7);
  const auto apply = [&](const Set& s) {
    if (s.name == "bar") return sw_from(int(s.v)), true;
    if (s.name == "end") return sw_end(int(s.v)), true;
    if (s.name == "mute") return sw_level(int(s.v), 0), true;
    if (s.name == "solo") { for (int k = 0; k < 23; ++k) sw_level(k, k == int(s.v)); return true; }
    for (int k = 0; k < 25; ++k) if (s.name == kNames[k]) return sw_set(k, float(s.v)), true;
    return false;
  };
  size_t next = 0;
  const long long total = (long long)(std::atof(argv[2]) * 48000);
  std::vector<float> x;
  double peak = 0, sum = 0;
  bool finite = true, begun = false;
  const auto t1 = std::chrono::steady_clock::now();
  for (long long n = 0; n < total; n += 256) {
    for (; next < sets.size() && sets[next].at * 48000 <= n; ++next)
      if (!apply(sets[next])) return std::fprintf(stderr, "%s: no such name\n", sets[next].name.c_str()), 1;
    if (!begun && double(n) >= start * 48000) sw_play(1), begun = true;
    sw_render(256), sw_finish(256);
    for (int slot = 0; slot < 2; ++slot) {  // (the page's worker does this beside the band)
      int32_t a[5];
      std::copy(sw_ask(slot), sw_ask(slot) + 5, a);
      if (!a[0] || had_[slot] == a[0]) continue;
      had_[slot] = a[0], std::printf("%.1f s: gets ready: %s\n", double(n) / 48000, swing::kSayings[a[1]].text);
      for (int who = 0; who < cry_criers(); ++who) {
        const int length = cry_say(who, a[1], float(a[2] * 1e-6), uint32_t(a[3]), uint32_t(a[4]));
        if (float* to = sw_cry(a[0], who, length)) std::copy(cry_out(), cry_out() + length, to);
      }
      sw_cried(a[0]);
    }
    for (int k = 0; keys && k < 22; ++k) if (sw_keys()[k] != had[k]) std::fprintf(keys, "%.4f %d %d\n", double(n) / 48000, k, had[k] = sw_keys()[k]);
    for (int k = 0; k < 256; ++k)
      for (int c = 0; c < 2; ++c) {
        const float v = sw_out()[c * 4096 + k];
        finite &= std::isfinite(v), peak = std::fmax(peak, std::fabs(v)), sum += double(v) * v, x.push_back(v);
      }
  }
  if (keys) std::fclose(keys);
  const auto t2 = std::chrono::steady_clock::now();
  const auto s = [](auto d) { return std::chrono::duration<double>(d).count(); };
  std::printf("%s: peak %.3f, %.1f dB rms, built in %.2f s, played at %.3f of real time%s\n", argv[1], peak, 10 * std::log10(sum / double(x.size()) + 1e-20),
              s(t1 - t0), s(t2 - t1) * 48000 / double(total), finite ? "" : ", NOT FINITE");
  FILE* f = std::fopen(argv[1], "wb");
  if (!f) return std::perror(argv[1]), 1;
  const uint32_t bytes = uint32_t(x.size() * 4), rate = 48000, per = rate * 8, size = 16, riff = 36 + bytes;
  const uint16_t kind = 3, ch = 2, align = 8, bits = 32;
  std::fwrite("RIFF", 1, 4, f), std::fwrite(&riff, 4, 1, f), std::fwrite("WAVEfmt ", 1, 8, f), std::fwrite(&size, 4, 1, f);
  std::fwrite(&kind, 2, 1, f), std::fwrite(&ch, 2, 1, f), std::fwrite(&rate, 4, 1, f), std::fwrite(&per, 4, 1, f), std::fwrite(&align, 2, 1, f), std::fwrite(&bits, 2, 1, f);
  std::fwrite("data", 1, 4, f), std::fwrite(&bytes, 4, 1, f), std::fwrite(x.data(), 1, bytes, f);
  return std::fclose(f) == 0 && finite ? 0 : 1;
}
