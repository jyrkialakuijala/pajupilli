// A noise source worth its name: xoshiro256** (David Blackman & Sebastiano Vigna, 2018;
// public domain / CC0-1.0; period 2^256 - 1, every output bit passing BigCrush and PractRand),
// its state seeded through SplitMix64 (Guy L. Steele Jr., Doug Lea & Christine H. Flood, 2014;
// reference C implementation by Sebastiano Vigna, 2015; public domain / CC0-1.0) so nearby seeds
// (pipe 36, pipe 37 ...) give unrelated streams. pair() takes two separate 24-bit fields of one 64-bit
// output (bits 40-63 and 8-31: a float's mantissa each): two noises per sample from one step, neither a successor of
// the other (an LCG stepped twice gives pairs on its lattice).
#pragma once

#include <cstdint>

namespace pajupilli {

// Seeds. Two streams on one seed draw the same numbers: no two purposes, players, voices or
// seats may share one (tools/seedaudit.py, with make seedaudit, finds any that meet while the
// program runs). Every seed is one of two kinds:
//
// - streamSeed(purpose, ...): the purpose an entry of its own in Stream (src/streams.h; one for
//   each line or family of lines that seeds, never two purposes on one entry), then the instance:
//   a voice, a seat, a key, a stroke. Distinct for every purpose and instance, as long as each field is
//   within its range and one entry's streams that live together are seeded in one form (the forms below share
//   their 48 bits: (0, 5) and 5 are one seed), and
//   apart from the other kind (bit 63 set). All new seeds are of this kind; the generator's
//   splitmix64 makes the streams unrelated, so nothing is mixed by hand.
// - one kept from before, so that approved sounds, picked seeds and the calibrations stay as they
//   were: a literal used once in the program (Rng rng(0x51de)); a family (tag << 32) | s whose
//   tag no other family of the same voice uses (the drums' and players' seed(s): a render's voices are
//   numbered apart, Ensemble::takeVoices, so two kinds of player on one tag never meet); the winds' first 8
//   players' (s << 32) | tag and stop * 256 + s, s under 8 (familySeed below; beyond, the registry); the
//   piano's own composites (src/piano.cc, its seed's). None of these may be copied for a new one. Such
//   a family moves to the registry when it has met another (the audit), or when its sound is being changed anyway: a re-roll
//   of the draws, with a knob for the old seed where a calibration or a picked sound hangs on it, and its instrument's
//   checks run again.
//
// streamSeed's fields: a under 2^48; or a under 2^32 and b under 2^16; or three under 2^16 (the
// seed audit checks the ranges, and that an entry keeps to one form is for who adds to it to see; the plain build cuts what is over, without a word: a time in 10 ms units in a third
// field, as the bow's kBowNoteNoise has, comes round after 655 s).
class Rng;
}  // namespace pajupilli

#undef PJ_SEED_RANGE
#undef PJ_RNG_SITE
#undef PJ_RNG_FWD
#undef PJ_RNG_NOTE
#include "streams.h"
namespace pajupilli {

#ifdef PJ_SEED_AUDIT
void seedAuditRange(Stream p, uint64_t a, uint64_t b, uint64_t c);
#define PJ_SEED_RANGE(cond, p, a, b, c) ((cond) ? void() : seedAuditRange(p, a, b, c))
#else
#define PJ_SEED_RANGE(cond, p, a, b, c) ((void)0)
#endif

inline uint64_t streamSeed(Stream p, uint64_t a = 0) {
  PJ_SEED_RANGE(a >> 48 == 0, p, a, 0, 0);
  return (uint64_t(1) << 63) | (uint64_t(uint16_t(p) & 0x7fff) << 48) | (a & 0xffffffffffffull);
}
inline uint64_t streamSeed(Stream p, uint64_t a, uint64_t b) {
  PJ_SEED_RANGE(a >> 32 == 0 && b >> 16 == 0, p, a, b, 0);
  return streamSeed(p, ((a & 0xffffffffull) << 16) | (b & 0xffff));
}
inline uint64_t streamSeed(Stream p, uint64_t a, uint64_t b, uint64_t c) {
  PJ_SEED_RANGE(a >> 16 == 0 && b >> 16 == 0 && c >> 16 == 0, p, a, b, c);
  return streamSeed(p, ((a & 0xffff) << 32) | ((b & 0xffff) << 16) | (c & 0xffff));
}

// A kept family's seed for player or seat s: as before for the first 8 (the players the calibration
// and the practice use: their tables stay as they are, and these few values meet nothing else),
// beyond them the registry's.
inline uint64_t familySeed(uint64_t kept, Stream p, uint64_t s) {
  PJ_SEED_RANGE((kept >> 63) == 0, p, kept, s, 0);
  return s < 8 ? kept : streamSeed(p, s);
}

#ifdef PJ_SEED_AUDIT
// The seed audit (make seedaudit): every stream drawn from is known by its seed and the line that
// seeded it while it lives (src/seedaudit.cc); two live streams on one seed are a collision.
class Rng;
void seedAuditDraw(const Rng* r, uint64_t seed, const char* file, int line);
void seedAuditDrop(const Rng* r);
// Streams first drawn within a scope are compared only with each other: a calibration's trial, a
// simulation of its own that is never heard with the rest (scopes nest; the program is scope 0).
struct SeedAuditScope {
  SeedAuditScope();
  ~SeedAuditScope();
  SeedAuditScope(const SeedAuditScope&) = delete;
  SeedAuditScope& operator=(const SeedAuditScope&) = delete;
  uint64_t outer;
};
#if defined(__has_builtin)
#if __has_builtin(__builtin_FILE) && __has_builtin(__builtin_LINE)
#define PJ_RNG_SITE , const char* file = __builtin_FILE(), int line = __builtin_LINE()
#else
#error "the seed audit needs __builtin_FILE and __builtin_LINE: __FILE__ here would name rng.h for every stream"
#endif
#elif defined(__GNUC__)
#define PJ_RNG_SITE , const char* file = __builtin_FILE(), int line = __builtin_LINE()
#else
#error "the seed audit needs __builtin_FILE and __builtin_LINE: __FILE__ here would name rng.h for every stream"
#endif
#define PJ_RNG_FWD , file, line
#define PJ_RNG_NOTE (drawn_ ? seedAuditDrop(this) : void()), file_ = file, line_ = line, seed_ = seed, drawn_ = false, alike_ = false
#else
struct SeedAuditScope {};
#define PJ_RNG_SITE
#define PJ_RNG_FWD
#define PJ_RNG_NOTE (void)0
#endif

class Rng {
 public:
  explicit Rng(uint64_t seed = 1 PJ_RNG_SITE) { reseed(seed PJ_RNG_FWD); }
#ifdef PJ_SEED_AUDIT
  // (a copy goes on with the same stream: known as its own when it draws, at the line seeded)
  Rng(const Rng& o)
      : s_{o.s_[0], o.s_[1], o.s_[2], o.s_[3]}, file_(o.file_), line_(o.line_), seed_(o.seed_), alike_(o.alike_) {}
  Rng(Rng&& o) noexcept
      : s_{o.s_[0], o.s_[1], o.s_[2], o.s_[3]}, file_(o.file_), line_(o.line_), seed_(o.seed_), alike_(o.alike_) {
    if (o.drawn_) seedAuditDrop(&o), o.drawn_ = false;
  }
  Rng& operator=(const Rng& o) {
    if (this == &o) return *this;
    if (drawn_) seedAuditDrop(this);
    for (int i = 0; i < 4; ++i) s_[i] = o.s_[i];
    file_ = o.file_, line_ = o.line_, seed_ = o.seed_, drawn_ = false, alike_ = o.alike_;
    return *this;
  }
  Rng& operator=(Rng&& o) noexcept {
    if (this == &o) return *this;
    if (drawn_) seedAuditDrop(this);
    if (o.drawn_) seedAuditDrop(&o), o.drawn_ = false;
    for (int i = 0; i < 4; ++i) s_[i] = o.s_[i];
    file_ = o.file_, line_ = o.line_, seed_ = o.seed_, drawn_ = false, alike_ = o.alike_;
    return *this;
  }
  ~Rng() { if (drawn_) seedAuditDrop(this); }
#endif
  void reseed(uint64_t seed PJ_RNG_SITE) {
    PJ_RNG_NOTE;
    uint64_t z = seed;
    for (uint64_t& w : s_) {
      z += 0x9E3779B97F4A7C15ull;
      uint64_t x = z;
      x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
      x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
      w = x ^ (x >> 31);
    }
  }
  uint64_t next() {
#ifdef PJ_SEED_AUDIT
    if (!drawn_ && !alike_) drawn_ = true, seedAuditDraw(this, seed_, file_, line_);
#endif
    const uint64_t r = rotl(s_[1] * 5, 7) * 9, t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl(s_[3], 45);
    return r;
  }
  // A stream meant to repeat itself: a thing's build drawn again for its second voice (one cymbal
  // struck twice is one cymbal). The seed audit leaves it out; nothing else changes.
  Rng& alike() {
#ifdef PJ_SEED_AUDIT
    if (drawn_) seedAuditDrop(this), drawn_ = false;
    alike_ = true;
#endif
    return *this;
  }
  // Uniform in [-1, 1) (24 bits: a float's mantissa), one or two at a time.
  float uniform() { return float(next() >> 40) * (2.0f / 16777216.0f) - 1; }
  // Doubles (53 bits): in [0, 1), and in [-1, 1).
  double unit() { return double(next() >> 11) * (1.0 / 9007199254740992.0); }
  double sym() { return 2 * unit() - 1; }
  // (a uniform random bit generator for <random>'s distributions. Their draws are each library's own: not for anything heard
  // or calibrated, which keep to the draws above, the same everywhere; a Gaussian by Box and Muller from unit())
  using result_type = uint64_t;
  static constexpr result_type min() { return 0; }
  static constexpr result_type max() { return ~result_type(0); }
  result_type operator()() { return next(); }
  void pair(float& a, float& b) {
    const uint64_t r = next();
    a = float(r >> 40) * (2.0f / 16777216.0f) - 1;
    b = float((r >> 8) & 0xFFFFFF) * (2.0f / 16777216.0f) - 1;
  }

 private:
  static uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
  uint64_t s_[4];
#ifdef PJ_SEED_AUDIT
  const char* file_ = "";
  int line_ = 0;
  uint64_t seed_ = 0;
  bool drawn_ = false, alike_ = false;
#endif
};

}  // namespace pajupilli

#undef PJ_SEED_RANGE
#undef PJ_RNG_SITE
#undef PJ_RNG_FWD
#undef PJ_RNG_NOTE
