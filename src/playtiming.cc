// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the director's reading put on the notes:
// time, lengths, levels; maqam, raga and the like.
#include "playsong.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "bars.h"
#include "bassinst.h"
#include "choir.h"
#include "cowbellplan.h"
#include "director.h"
#include "drumkit.h"
#include "hatplan.h"
#include "hihatinst.h"
#include "instrument.h"
#include "knob.h"
#include "longnote.h"
#include "modalinst.h"
#include "player.h"
#include "popmode.h"
#include "rng.h"
#include "sing_hindustani.h"
#include "sonplan.h"
#include "volumeline.h"
#include "zahfa.h"

namespace pajupilli {
namespace playsong {

void planTiming(PlaySong& play) {
  auto& song = play.song;
  auto& wroteAlike = play.wroteAlike;
  auto& dir = play.dir;
  auto& ownCueFrom = play.ownCueFrom;
  auto& dirLevel = play.dirLevel;
  auto& ownLevel = play.ownLevel;
  auto& jazzTime = play.jazzTime;
  const std::string& path = play.path;
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  // What each cued note's player hears around it (director.h, kCueOwn*), for its own shaping
  // where the cue gives none: the note's length, the band's activity while it sounds (the other
  // parts' note-ons per second, a drum stroke counting half), and whether it leads up into the
  // part's next note (higher, harder, the band busier after it).
  // (A pan flute's notes, the bottles', get a cue of that alone where the director gives none, even
  // with -director off: the shaping is the musician's own; no vibrato or level in it.)
  {
    ownCueFrom = int(dir.cues.size());
    struct N { double on, off; int ch, key, vel, cue; const Instrument* inst; };
    std::vector<N> ns;
    std::vector<std::pair<double, int>> ons;  // (time, channel)
    std::vector<double> metal;  // (when the kit's and the hand percussion's metal is struck or shaken)
    std::map<int, size_t> open;
    int pr[16] = {};
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      const bool on = kind == 0x90 && e.b > 0;
      if (on && e.skip) continue;
      if (on && ch != 9 && e.cue < 0) {
        const Instrument* in = forProgram(pr[ch]);
        // (and the marimba's and the xylophone's: the note's length, for its roll, src/barsinst.cc)
        if (in && ((in->design && in->design->pipes) || std::strcmp(in->name, "marimba") == 0 || std::strcmp(in->name, "xylophone") == 0)) {
          Cue v{};
          v.v[kCueLevel] = v.v[kCueLevelEnd] = v.v[kCueSwellPeak] = 0.5f;
          v.v[kCueLength] = v.v[kCueVibRate] = 1;
          v.v[kCueOnly] = 1;
          e.cue = int(dir.cues.size());
          dir.cues.push_back(v);
        }
      }
      if (on) {
        ons.push_back({e.t, ch});
        if (ch == 9) {
          // (metal and other shimmer above a melody: hi-hats, cymbals, the tambourine, cowbell, cabasa, maracas, triangles, shaker, bells)
          for (int m : {42, 44, 46, 49, 51, 52, 53, 54, 55, 56, 57, 59, 69, 70, 80, 81, 82, 83, 84})
            if (e.a == m) metal.push_back(e.t);
          if (e.a >= kKeyCowbellMounted0 && e.a < kKeyCowbellStroke0 + 16) metal.push_back(e.t);  // (the cowbell's planned strokes)
          continue;
        }
        open[ch * 128 + e.a] = ns.size();
        ns.push_back({e.t, e.t + 1, ch, e.a, e.b, e.cue, forProgram(pr[ch])});
      } else if (ch != 9) {
        auto it = open.find(ch * 128 + e.a);
        if (it != open.end()) { ns[it->second].off = std::max(ns[it->second].on, e.t); open.erase(it); }
      }
    }
    std::sort(ons.begin(), ons.end());
    std::sort(metal.begin(), metal.end());
    auto busy = [&](double t0, double t1, int ch) {
      double c = 0;
      for (auto it = std::lower_bound(ons.begin(), ons.end(), std::make_pair(t0, -1)); it != ons.end() && it->first < t1; ++it)
        if (it->second != ch) c += it->second == 9 ? 0.5 : 1;
      return c / std::max(0.25, t1 - t0);
    };
    std::vector<int> nextOf(ns.size(), -1), last(16, -1);
    int held = 0, shaped = 0;
    // (a part that plays chords: no note of it shaped; one that plays a line, its notes overlapping
    // under 15 % of the time by more than 50 ms)
    int chN[16] = {}, chOver[16] = {};
    {
      double end[16];
      std::fill(end, end + 16, -1e9);
      for (const N& x : ns) {
        ++chN[x.ch];
        chOver[x.ch] += x.on < end[x.ch] - 0.05;
        end[x.ch] = std::max(end[x.ch], x.off);
      }
    }
    int run[16] = {};
    double runEnd[16];
    std::fill(runEnd, runEnd + 16, -1e9);
    static const double kOwnExp = knob("PJ_OWN_EXPAND", 0.08), kOwnCresc = knob("PJ_OWN_CRESC", 0.12), kOwnDecr = knob("PJ_OWN_DECR", 0.06);
    Rng ownRng(streamSeed(Stream::kFileOwnWays));
    std::vector<int> prevOf(ns.size(), -1);
    for (int k = int(ns.size()) - 1; k >= 0; --k) {
      nextOf[k] = last[ns[k].ch];
      if (last[ns[k].ch] >= 0) prevOf[size_t(last[ns[k].ch])] = k;
      last[ns[k].ch] = k;
    }
    // (which bar a time falls in, by the song's tempo map and its first time signature)
    const double vibBpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto barOf = [&](double t) {
      if (song.tempo.empty()) return long(std::floor(t / (0.5 * vibBpb) + 0.02));
      size_t q = 0;
      while (q + 1 < song.tempo.size() && song.tempo[q + 1].t <= t) ++q;
      return long(std::floor((song.tempo[q].beat + (t - song.tempo[q].t) / song.tempo[q].len) / vibBpb + 0.02));
    };
    auto barPos = [&](double t) {  // (quarters into its bar)
      double beat = t / 0.5;
      if (!song.tempo.empty()) {
        size_t q = 0;
        while (q + 1 < song.tempo.size() && song.tempo[q + 1].t <= t) ++q;
        beat = song.tempo[q].beat + (t - song.tempo[q].t) / song.tempo[q].len;
      }
      return beat - vibBpb * std::floor(beat / vibBpb);
    };
    int vibSlur[3] = {};
    // (a long note's vibrato placed, below)
    Rng vibRng(streamSeed(Stream::kFileVibPlace));  // (was a bare 4243)
    // (the bowed ensemble, for its vibratos' blend below: its parts, and its top voice, by where its notes lie)
    bool bowCh[16] = {};
    int bowParts = 0, bowTop = -1, vibBlended = 0;
    {
      double sum[16] = {}, w[16] = {};
      for (const N& y : ns)
        if (y.cue >= 0 && y.inst && bowedBass(*y.inst)) bowCh[y.ch] = true, sum[y.ch] += y.key * (y.off - y.on), w[y.ch] += y.off - y.on;
      double topKey = -1;
      for (int ch = 0; ch < 16; ++ch)
        if (bowCh[ch]) {
          ++bowParts;
          if (w[ch] > 0 && sum[ch] / w[ch] > topKey) topKey = sum[ch] / w[ch], bowTop = ch;
        }
    }
    // (a cello's or a bowed double bass's exposure and feeling, below: by the part, leaky means and a 1/f drift of three
    // leaky integrators, 1, 4 and 16 s)
    struct Exposure {
      double on = -1e9, e = 0, vel = 0, key = 0, drift[3] = {};
      Rng rng;
    };
    std::vector<Exposure> exposure;
    for (int ch = 0; ch < 16; ++ch) exposure.push_back({-1e9, 0, 0, 0, {}, Rng(streamSeed(Stream::kExposedVibrato, ch))});
    int vibExposed = 0;
    int prevOfCh[16], vibHalf = 0, vibEarly = 0, vibPlain = 0, vibBegun = 0, vibAcc = 0, vibAccPlain = 0, vibSurfaced = 0, vibSaved = 0;
    std::fill(prevOfCh, prevOfCh + 16, -1);
    double vibDry[16] = {}, vibDryEnd[16];  // (how long each part has sounded without vibrato, s; to where that is counted)
    std::fill(vibDryEnd, vibDryEnd + 16, -1e9);
    for (size_t k = 0; k < ns.size(); ++k) {
      const N& x = ns[k];
      const int pvk = prevOfCh[x.ch];  // (the part's note before this one)
      prevOfCh[x.ch] = int(k);
      // (a wind's or a string's note the director left uncued is still shaped by its player: a
      // cue of the context alone, for that, not given to the player)
      const Instrument* xi = x.inst;
      const bool singing = xi && (((xi->kind == Kind::kFlute || xi->kind == Kind::kDuct || xi->kind == Kind::kEndBlown || xi->reed() || xi->lip()) &&
                                   std::strcmp(xi->family, "bagpipe") != 0) || bowedBass(*xi));
      Cue scratch{};
      scratch.v[kCueLevel] = scratch.v[kCueLevelEnd] = scratch.v[kCueSwellPeak] = 0.5f;
      scratch.v[kCueLength] = scratch.v[kCueVibRate] = scratch.v[kCueOnly] = 1;
      const bool cued = x.cue >= 0 && x.cue < int(dir.cues.size());
      if (!cued && !singing) continue;
      Cue& c = cued ? dir.cues[x.cue] : scratch;
      const double len = x.off - x.on, b = busy(x.on + 0.02, x.off, x.ch);
      const double vibDelay0 = c.v[kCueVibDelay];  // (the director's own)
      double ramp = 0;
      // (the part's next note: the first begun after this one, within 0.6 s of its end)
      int nx = nextOf[k];
      while (nx >= 0 && ns[nx].on <= x.on + 0.02) nx = nextOf[nx];
      if (nx >= 0 && ns[nx].on - x.off < 0.6) {
        const N& y = ns[nx];
        const bool up = y.key - x.key >= 2, harder = y.vel - x.vel >= 6;
        const double after = busy(y.on, y.on + std::max(1.0, std::min(len, 3.0)), x.ch);
        if (up || harder) ramp = 0.4 * up + 0.3 * harder + 0.3 * (after > 1.3 * b + 0.5);
      }
      // Considerate, so that a long note never turns comical: only a line's notes (none of a part
      // that plays chords); no growing for a pad's note (two parts or more beginning long notes with
      // it: a chord held), nor expanding under a busy melody above it (it accompanies), and a crescendo
      // only into a clear rise; in a run of long notes close together each next one shaped less.
      const bool line = chN[x.ch] > 0 && chOver[x.ch] < 0.15 * chN[x.ch];
      int pad = 0;
      bool padCh[16] = {};
      double above = 0, higher = 0;  // higher: the other parts' voices sounding above it, on average over its length
      for (size_t j = 0; j < ns.size(); ++j) {
        const N& y = ns[j];
        if (y.ch == x.ch) continue;
        if (y.key > x.key) higher += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
        if (!padCh[y.ch] && std::fabs(y.on - x.on) < 0.15 && y.off - y.on >= 0.6 * len) { padCh[y.ch] = true; ++pad; }
        if (y.on > x.on + 0.02 && y.on < x.off && y.key > x.key + 2) above += 1;
      }
      above /= std::max(0.25, len);
      higher /= std::max(0.05, len);
      if (above >= 1.5) ramp *= 0.5;
      if (ramp < 0.6) ramp = 0;
      run[x.ch] = len >= 1.2 && x.on - runEnd[x.ch] < 1.0 ? run[x.ch] + 1 : 0;
      if (len >= 1.2) runEnd[x.ch] = x.off;
      const double grow = pad >= 2 ? 0.0 : run[x.ch] == 0 ? 1.0 : run[x.ch] == 1 ? 0.7 : 0.5;
      const bool rolls = xi && (std::strcmp(xi->name, "marimba") == 0 || std::strcmp(xi->name, "xylophone") == 0);  // (a chord's notes roll too)
      c.v[kCueOwnLen] = float(line || rolls ? len : 0.0);
      c.v[kCueNoteLen] = float(len);
      c.v[kCueOwnBusy] = float(above >= 1.5 ? 0.0 : b);
      c.v[kCueOwnRamp] = float(ramp);
      c.v[kCueOwnSize] = float(grow * (run[x.ch] >= 2 ? 0.7 : 1.0));
      // A long last note of a solo line (a phrase's, or the part's last) while the band plays on
      // (the others begin notes under it, or sound through its end) does not fade away: no taper,
      // its level kept to the end, and a wind's or a string's vibrato comes in over its later part.
      const Instrument* in = x.inst;
      const bool sings = in && (((in->kind == Kind::kFlute || in->kind == Kind::kDuct || in->kind == Kind::kEndBlown || in->reed() || in->lip()) &&
                                 std::strcmp(in->family, "bagpipe") != 0) || bowedBass(*in));
      static const bool kHoldLast = knob("PJ_HOLD_LAST", 1) > 0;
      bool hold = kHoldLast && sings && len >= 1.2 && (c.v[kCuePhraseEnd] > 0.5f || nx < 0 || ns[nx].on - x.off > 1.0);
      if (hold) {
        bool solo = true, under = b >= 1;
        for (size_t j = 0; j < ns.size() && (solo || !under); ++j) {
          if (j == k || ns[j].on >= x.off || ns[j].off <= x.on + 0.05) continue;
          if (ns[j].ch == x.ch) solo = false;
          else if (ns[j].on < x.off - 0.1 && ns[j].off > x.off - 0.05) under = true;
        }
        hold = solo && under;
      }
      if (hold) {
        if (fallsTogether(*x.inst)) c.v[kCueFall] = 1;  // (an end all the same, for its fall: fallTime)
        c.v[kCuePhraseEnd] = 0;
        c.v[kCueLevelEnd] = std::max(c.v[kCueLevelEnd], c.v[kCueLevel]);
        // (an old-time fiddle's last note too keeps its little vibrato: x0.3 above)
        const bool oldTime = dir.oldTime && x.inst && (std::strcmp(x.inst->name, "fiddle") == 0 || std::strcmp(x.inst->name, "violin") == 0);
        if (c.v[kCueVibDepth] < 0.8f) {
          c.v[kCueVibDepth] = oldTime ? 0.3f : 1.0f;
          c.v[kCueVibDelay] = float(std::max(double(c.v[kCueVibDelay]), std::min(0.45 * len, 1.5)));
          if (c.v[kCueVibRate] <= 0) c.v[kCueVibRate] = 1;
        } else {
          c.v[kCueVibDelay] = float(std::min(double(c.v[kCueVibDelay]), 0.5 * len));
        }
        // (the director's level curve kept from sinking under the note's start while it sounds)
        auto& lc = dirLevel[x.ch];
        if (!lc.empty() && !dir.lined[x.ch]) {
          size_t q = 0;
          while (q + 1 < lc.size() && lc[q + 1].first <= x.on) ++q;
          float at = lc[q].second;
          if (q + 1 < lc.size() && x.on > lc[q].first)
            at += float((lc[q + 1].second - at) * (x.on - lc[q].first) / std::max(1e-9, lc[q + 1].first - lc[q].first));
          for (auto& pt : lc)
            if (pt.first > x.on && pt.first <= x.off + 0.05) pt.second = std::max(pt.second, at);
        }
        ++held;
      }
      // Where a long note's vibrato begins, by its place in the phrase and by what sounds above it; and
      // less vibrato in what accompanies (the owner, 2026-12-01; VibratoWheel.md 5.3). PJ_VIB_PLACE=0: as
      // the director gave it.
      //   - It accompanies: narrower (PJ_VIB_ACC, to x0.65), and up to one note in three plain
      //     (PJ_VIB_ACC_NONE). By degrees, 0 .. 1: never the melody's part or the lead singer; else as
      //     far as other parts sound above it (a voice above it throughout: 1; a part that plays a
      //     line, six tenths of that: it may be a solo under figures), and 0.4 more for a note of a
      //     chord held by several parts.
      //   - A line's note of 1.5 s or more that leads (under half accompanying), at a phrase's end, its climax or a turn of the
      //     line (both neighbours lower, or both higher): exposed, the vibrato begins about half way
      //     (at most 3 s in). With a lot above it already (a voice above it throughout, or three
      //     cymbal, hi-hat or shaker strokes a second, count as one): earlier, at the director's
      //     delay, or one in three plain. Between: between.
      //   - Such a note beginning a phrase: late (two thirds in), with vibrato from its start, or plain.
      //   - The want (the owner, 2026-12-01: "after the vibrato has been suppressed too long, it wants to
      //     surface more easily"): the longer a part has sounded without vibrato, the lower everything
      //     that holds it back: by up to PJ_VIB_URGE (30 %), half of that after PJ_VIB_URGE_HALF (8 s).
      //     The delays, the chances of a plain note, and the director's shortest note that gets one.
      //     A note whose vibrato comes in sets the count back.
      //   - Saved for the higher note (the owner, 2026-12-01: "save the vibrato amplitude or cut amplitude to
      //     half if there is a higher (equally long or longer) note in the same or next bar"): a line's note of
      //     PJ_VIB_SAVE_FROM (1 s) or more with such a note of its part in its bar or the next: x PJ_VIB_SAVE (0.5).
      {
        static const bool kPlace = knob("PJ_VIB_PLACE", 1) > 0;
        static const double kAcc = knob("PJ_VIB_ACC", 0.65), kAccNone = knob("PJ_VIB_ACC_NONE", 0.33);
        static const bool kSay = knob("PJ_VIB_PLACE_LOG", 0) > 0;  // (every long note placed, to stderr)
        auto told = [&](const char* what) {
          if (kSay) std::fprintf(stderr, "  vibrato: %7.2f s  %-14s ch %2d  %4.1f s long: %s (from %.2f s)\n", x.on, x.inst ? x.inst->name : "?", x.ch + 1, len, what,
                                 double(c.v[kCueVibDelay]));
        };
        static const double kUrge = std::clamp(knob("PJ_VIB_URGE", 0.3), 0.0, 0.9), kUrgeHalf = std::max(0.1, knob("PJ_VIB_URGE_HALF", 8));
        const double ease = kPlace ? 1 - kUrge * (1 - std::exp2(-vibDry[x.ch] / kUrgeHalf)) : 1.0;  // (what holds it back, x this: 1 .. 0.7)
        if (kPlace && cued && c.v[kCueVibDepth] <= 0 && c.v[kCueVibNear] > 0 && c.v[kCueVibNear] >= ease) {
          c.v[kCueVibDepth] = c.v[kCueVibWould];  // (short, but long enough by now)
          ++vibSurfaced;
        }
        if (kPlace && cued && c.v[kCueVibDepth] > 0) {
          const double u = vibRng.unit() / ease, u2 = vibRng.sym(), ua = vibRng.unit() / ease;  // (a plain note's chance x ease)
          c.v[kCueVibDelay] = float(c.v[kCueVibDelay] * ease);
          const bool soloist = c.v[kCueMelody] > 0.5f || (x.inst && std::strcmp(x.inst->name, "voice-lead") == 0);
          const double acc = soloist ? 0.0 : std::min(1.0, std::min(1.0, higher) * (line ? 0.6 : 1.0) + (pad >= 2 ? 0.4 : 0.0));
          if (acc > 0.05) {
            ++vibAcc;
            if (ua < kAccNone * acc) { c.v[kCueVibDepth] = 0; ++vibAccPlain; }
            else c.v[kCueVibDepth] = float(c.v[kCueVibDepth] * (1 - (1 - kAcc) * acc));
          }
          if (c.v[kCueVibDepth] > 0 && acc < 0.5 && line && len >= 1.5) {
            const double strokes = double(std::lower_bound(metal.begin(), metal.end(), x.off) - std::lower_bound(metal.begin(), metal.end(), x.on - 0.5)) / (len + 0.5);
            const double cover = higher + strokes / 3;
            bool turn = false;
            if (pvk >= 0 && nx >= 0 && x.on - ns[pvk].off < 0.6 && ns[nx].on - x.off < 0.6) {
              const int a = ns[pvk].key - x.key, d = ns[nx].key - x.key;
              turn = (a < 0 && d < 0) || (a > 0 && d > 0);
            }
            if (c.v[kCuePhraseEnd] > 0.5f || c.v[kCueClimax] > 0.5f || turn) {
              if (cover >= 1 && u < 1.0 / 3) { c.v[kCueVibDepth] = 0; ++vibPlain; told("plain under what sounds above"); }
              else {
                const double half = ease * std::min((0.5 + 0.08 * u2) * len, 3.0), early = std::min(ease * (vibDelay0 > 0 ? vibDelay0 : 0.2), half);
                const double w = std::clamp((cover - 0.25) / 0.75, 0.0, 1.0);
                c.v[kCueVibDelay] = float(half + (early - half) * w);
                ++(w < 0.5 ? vibHalf : vibEarly);
                told(w < 0.5 ? (c.v[kCuePhraseEnd] > 0.5f ? "a phrase's end, about half way" : c.v[kCueClimax] > 0.5f ? "a climax, about half way" : "a turn, about half way")
                             : "earlier under what sounds above");
              }
            } else if (c.v[kCuePhraseStart] > 0.5f) {
              if (u < 0.25) c.v[kCueVibDepth] = 0;
              else if (u < 0.6) c.v[kCueVibDelay] = 0.02f;
              else c.v[kCueVibDelay] = float(ease * std::min((0.65 + 0.1 * u2) * len, 3.5));
              ++vibBegun;
              told(c.v[kCueVibDepth] <= 0 ? "begins a phrase, plain" : c.v[kCueVibDelay] < 0.05f ? "begins a phrase, with vibrato from its start" : "begins a phrase, late");
            }
          }
        }
      }
      // A bowed ensemble's vibratos blend (the singers' quartet rule, the owner's of 2026-12-08: "excellent"; PJ_STRINGS_BLEND_VIB
      // 0.8, PJ_STRINGS_BLEND_VIB_TOP 0.95; 0: as placed): a note of 0.4 s or more that every other bowed part sounds with for 70 %
      // of it or more is shaken x0.8, the top voice's x0.95; and every bowed note learns how much the others hold with it
      // (kCueTogether): their rates then listen to each other (src/bassinst.cc).
      if (cued && bowParts >= 2 && xi && bowedBass(*xi)) {
        static const double kBlend = knob("PJ_STRINGS_BLEND_VIB", 0.8), kBlendTop = knob("PJ_STRINGS_BLEND_VIB_TOP", 0.95);
        // (the parts that play: one resting, or sounding under a fifth of the note, neither blends nor keeps the others
        // from it. PJ_STRINGS_BLEND_REST 1: every part counted, as before)
        static const bool kRest = knob("PJ_STRINGS_BLEND_REST", 0) > 0;
        double least = 1;
        int withIt = 0;
        for (int ch = 0; ch < 16; ++ch) {
          if (!bowCh[ch] || ch == x.ch) continue;
          double with = 0;
          for (const N& y : ns) {
            if (y.on >= x.off) break;
            if (y.ch == ch) with += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
          }
          if (!kRest && with < 0.2 * len) continue;
          ++withIt;
          least = std::min(least, with / std::max(1e-3, len));
        }
        if (withIt == 0) least = 0;
        c.v[kCueTogether] = float(std::clamp(least, 0.0, 1.0));
        if (kBlend > 0 && len >= 0.4 && least >= 0.7 && c.v[kCueVibDepth] > 0) {
          c.v[kCueVibDepth] = float(c.v[kCueVibDepth] * (x.ch == bowTop ? kBlendTop : kBlend));
          ++vibBlended;
        }
      }
      // How much a cello or a bowed double bass is heard alone, and how intense its line is: the player's hand answers
      // (BowPlayer::vibNatural, PJ_VIB_EXPOSED). Exposure: 1 / (1 + c^2), c the other parts sounding with the note, each by
      // the share of its length; the melody's part at least 0.6; Baroque a third; followed over 2 s. Feeling: the climax, the
      // level, a note higher or louder than the part's recent ones up; a phrase's end and beginning down; and a slow drift.
      if (cued && xi && (std::strcmp(xi->name, "cello") == 0 || std::strcmp(xi->name, "contrabass") == 0)) {
        double with[16] = {}, others = 0;
        for (const N& y : ns) {
          if (y.on >= x.off) break;
          if (y.ch != x.ch) with[y.ch & 15] += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
        }
        for (double w : with) others += std::min(1.0, w / std::max(1e-3, len));
        double e = 1 / (1 + others * others);
        if (c.v[kCueMelody] > 0.5f) e = std::max(e, 0.6);
        if (c.v[kCueEra] == 1) e /= 3;
        Exposure& p = exposure[x.ch & 15];
        const bool first = p.on < -1e8;
        const double dt = first ? 0.0 : std::max(0.0, x.on - p.on);
        if (first) p.e = e, p.vel = x.vel, p.key = x.key;
        p.e += (e - p.e) * (1 - std::exp(-dt / 2.0));
        const double louder = std::tanh((x.vel - p.vel) / 16.0), upper = std::tanh((x.key - p.key) / 7.0), k = 1 - std::exp(-(dt + 0.1) / 6.0);
        p.vel += (x.vel - p.vel) * k, p.key += (x.key - p.key) * k;
        double drift = 0;
        const double tau[3] = {1, 4, 16};
        for (int q = 0; q < 3; ++q) {
          const double a = first ? 0.0 : std::exp(-dt / tau[q]);
          p.drift[q] = a * p.drift[q] + std::sqrt(1 - a * a) * p.rng.sym();  // (each of variance 1/3, their sum of 1)
          drift += p.drift[q];
        }
        p.on = x.on;
        const double f = 0.6 * (c.v[kCueClimax] > 0.5f) - 0.5 * (c.v[kCuePhraseEnd] > 0.5f) - 0.2 * (c.v[kCuePhraseStart] > 0.5f) +
                         (c.v[kCueLevel] - 0.5) + 0.4 * louder + 0.4 * upper + 0.35 * drift;
        c.v[kCueExposed] = float(p.e);
        c.v[kCueFeeling] = float(1.2 * std::tanh(f / 1.2));
        static const bool kSayExposed = knob("PJ_VIB_EXPOSED_LOG", 0) > 0;
        if (kSayExposed) std::fprintf(stderr, "  exposed: %7.2f s  %-10s ch %2d key %3d  %4.1f s long: %.2f, feeling %+.2f\n", x.on, xi->name, x.ch + 1, x.key, len, p.e, c.v[kCueFeeling]);
        if (p.e > 0.5) ++vibExposed;
      }
      // A slur's longer, high note on a flute (the owner, 2026-12-01: its vibrato begins an eighth of the way
      // into the note if it begins on the bar's first beat, else three or five eighths in, the later the lower
      // it lies under the recent top). In a slur: slurred or semi-slurred
      // into, or begun with the tongue and slurred on. Longer: 0.5 s, and 1.5 x the shorter neighbour it is bound to; high: within
      // an octave under the part's highest note of the last PJ_VIB_SLUR_BACK bars (4), and at or above the
      // middle of that time's range. Three eighths to within PJ_VIB_SLUR_NEAR semitones (3) of that top, else five.
      // PJ_VIB_SLUR=0: not.
      {
        static const bool kSlurVib = knob("PJ_VIB_SLUR", 1) > 0;
        static const double kBack = knob("PJ_VIB_SLUR_BACK", 4), kNear = knob("PJ_VIB_SLUR_NEAR", 3);
        auto bound = [&](int q) {  // (slurred or semi-slurred from the note before it)
          if (q < 0 || ns[q].cue < 0 || ns[q].cue >= int(dir.cues.size())) return false;
          const int j = int(std::lround(dir.cues[ns[q].cue].v[kCueJoin]));
          return j == 1 || j == 2;
        };
        // (in a slur: led into, or leading on; longer than the note it is slurred to, on either side)
        const bool in = pvk >= 0 && bound(int(k)), on2 = nx >= 0 && bound(nx);
        const double other = std::max(in ? x.on - ns[pvk].on : 0.0, on2 ? ns[nx].off - ns[nx].on : 0.0);
        const bool flute = xi && (xi->kind == Kind::kFlute || xi->kind == Kind::kDuct || xi->kind == Kind::kEndBlown);
        if (kSlurVib && cued && flute && line && (in || on2) && len >= 0.5 && len >= 1.5 * (in && on2 ? std::min(x.on - ns[pvk].on, ns[nx].off - ns[nx].on) : other) &&
            (c.v[kCueVibDepth] > 0 || c.v[kCueVibNear] > 0)) {
          const long bar = barOf(x.on);
          int top = x.key, low = x.key;
          for (int q = prevOf[k]; q >= 0 && barOf(ns[q].on) > bar - long(kBack); q = prevOf[q]) {
            top = std::max(top, ns[q].key);
            low = std::min(low, ns[q].key);
          }
          if (top - x.key < 12 && 2 * x.key >= top + low) {
            const double pos = barPos(x.on);  // (quarters into its bar)
            const bool first = pos < 0.15 || pos > vibBpb - 0.06;
            const double part = first ? 0.125 : top - x.key <= kNear ? 0.375 : 0.625;
            if (c.v[kCueVibDepth] <= 0) c.v[kCueVibDepth] = c.v[kCueVibWould];
            c.v[kCueVibDelay] = float(part * len);
            ++vibSlur[first ? 0 : part < 0.5 ? 1 : 2];
            static const bool kSay3 = knob("PJ_VIB_PLACE_LOG", 0) > 0;
            if (kSay3) std::fprintf(stderr, "  vibrato: %7.2f s  %-14s ch %2d  %4.1f s long: a slur's long high note (key %d, the recent top %d, beat %.2f): from %.3f of it\n",
                                    x.on, xi->name, x.ch + 1, len, x.key, top, pos + 1, part);
          }
        }
      }
      {
        static const bool kPlace2 = knob("PJ_VIB_PLACE", 1) > 0;
        static const double kSave = std::clamp(knob("PJ_VIB_SAVE", 0.5), 0.0, 1.0), kSaveFrom = knob("PJ_VIB_SAVE_FROM", 1.0);
        if (kPlace2 && cued && c.v[kCueVibDepth] > 0 && line && len >= kSaveFrom && kSave < 1) {
          const long bar = barOf(x.on);
          auto tops = [&](int q) { return ns[q].key > x.key && ns[q].off - ns[q].on >= 0.95 * len; };
          bool higher2 = false;
          for (int q = prevOf[k]; q >= 0 && !higher2 && barOf(ns[q].on) == bar; q = prevOf[q]) higher2 = tops(q);
          for (int q = nextOf[k]; q >= 0 && !higher2 && barOf(ns[q].on) <= bar + 1; q = nextOf[q]) higher2 = tops(q);
          if (higher2) {
            c.v[kCueVibDepth] = float(c.v[kCueVibDepth] * kSave);
            ++vibSaved;
            static const bool kSay2 = knob("PJ_VIB_PLACE_LOG", 0) > 0;
            if (kSay2) std::fprintf(stderr, "  vibrato: %7.2f s  %-14s ch %2d  %4.1f s long: saved for a higher note near it\n", x.on, x.inst ? x.inst->name : "?", x.ch + 1, len);
          }
        }
      }
      // (the part's time without vibrato: this note's, unless its vibrato comes in: 0.2 s past its beginning)
      if (cued) {
        if (c.v[kCueVibDepth] > 0 && len > c.v[kCueVibDelay] + 0.2) vibDry[x.ch] = 0;
        else vibDry[x.ch] += std::max(0.0, x.off - std::max(x.on, vibDryEnd[x.ch]));
        vibDryEnd[x.ch] = std::max(vibDryEnd[x.ch], x.off);
      }
      // The other winds' and the strings' long notes (not the pan flute's, the bottles': their player
      // shapes its own), through the part's level, as the director's swells come (src/longnote.h).
      {
        const Instrument* wi = x.inst;
        const bool wind = wi && (wi->kind == Kind::kFlute || wi->kind == Kind::kDuct || wi->kind == Kind::kEndBlown || wi->reed() || wi->lip()) &&
                          std::strcmp(wi->family, "bagpipe") != 0 && !(wi->design && wi->design->pipes);
        if (wind || (wi && bowedBass(*wi))) {
          const LongShape sh = longShape(c, kOwnExp, kOwnCresc, kOwnDecr, 0.9, c.v[kCuePhraseEnd] > 0.5f && c.v[kCuePhraseEnd] < 1.5f, ownRng.uniform());
          if (!dir.lined[x.ch] && sh.on && (sh.exp > 0.005 || sh.cresc > 0.005 || sh.decr > 0.005)) {
            auto& oc = ownLevel[x.ch];
            const double vd = c.v[kCueVibDepth] > 0 ? c.v[kCueVibDelay] : 1e9;  // (the vibrato's coming in: eases the sinking)
            double sink = 0;
            oc.push_back({x.on, 0.0f});
            for (double t = 0.05; t < len; t += 0.05) oc.push_back({x.on + t, float(longShapeAt(sh, t, 0.05, longSmooth(vd, vd + 0.4, t), sink))});
            oc.push_back({x.off + 0.06, 0.0f});
            ++shaped;
          }
        }
      }
    }
    if (held) std::fprintf(stderr, "  (long last notes of a solo line, the band playing on: %d held to their end, with vibrato)\n", held);
    if (shaped) std::fprintf(stderr, "  (long notes of the winds' and strings' lines shaped by their players: %d)\n", shaped);
    if (vibHalf + vibEarly + vibPlain + vibBegun + vibAcc + vibSurfaced + vibSaved)
      std::fprintf(stderr, "  (vibrato placed: long notes at a phrase's end, climax or turn: %d from half way, %d earlier under what sounds above, %d plain; "
                   "%d beginning a phrase; accompanying notes narrower: %d, of them plain %d; short notes given it after a long time without: %d; "
                   "saved for a higher note near them: %d)\n",
                   vibHalf, vibEarly, vibPlain, vibBegun, vibAcc, vibAccPlain, vibSurfaced, vibSaved);
    if (vibExposed > 0) std::fprintf(stderr, "  (%d cello or double bass notes heard more alone than not: a soloist's vibrato wider and more varied)\n", vibExposed);
    if (bowParts >= 2) std::fprintf(stderr, "  (the bowed ensemble's vibratos blended: %d long notes held together eased)\n", vibBlended);
    if (vibSlur[0] + vibSlur[1] + vibSlur[2])
      std::fprintf(stderr, "  (a slur's long high note: the vibrato from 1/8 of it on a first beat: %d, from 3/8: %d, from 5/8: %d)\n", vibSlur[0], vibSlur[1], vibSlur[2]);
    for (auto& oc : ownLevel) std::stable_sort(oc.begin(), oc.end());
    if (dir.lines) {  // (no sinking while a vibrato waits or comes in: Lines.md 5.2)
      std::vector<VibHold> vh[16];
      std::map<int, size_t> down;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (ch == 9 || (kind != 0x90 && kind != 0x80) || !dir.lined[ch]) continue;
        auto it = down.find(ch * 128 + e.a);
        if (it != down.end()) { vh[ch][it->second].off = e.t; down.erase(it); }
        if (kind == 0x90 && e.b > 0 && e.cue >= 0 && e.cue < int(dir.cues.size())) {
          const float* v = dir.cues[e.cue].v;
          down[ch * 128 + e.a] = vh[ch].size();
          vh[ch].push_back({e.t, e.t, v[kCueVibDepth] > 0.05f ? double(v[kCueVibDelay]) : -1.0, 5.0 * std::max(0.5f, v[kCueVibRate])});
        }
      }
      if (std::getenv("PJ_LINE_LOG")) for (int ch = 0; ch < 16; ++ch) if (dir.lined[ch]) { int vb = 0; for (const VibHold& v : vh[ch]) vb += v.delay >= 0; std::fprintf(stderr, "  (line ch %d: %zu points, %zu notes, %d with vibrato)\n", ch + 1, dirLevel[ch].size(), vh[ch].size(), vb); }
      int held = 0;
      for (int ch = 0; ch < 16; ++ch)
        if (dir.lined[ch] && dirLevel[ch].size() > 2) held += holdUnderVibrato(dirLevel[ch], vh[ch], 0.02);
      std::fprintf(stderr, "  (volume lines: %d notes' level kept from sinking while their vibrato came in)\n", held);
      if (std::getenv("PJ_LINE_PLANONLY")) {
        std::exit(0);
      }
    }
  }
  // The zahfa (src/zahfa.h): in a maqam, the slides of the parts that play a line on what can slide. A
  // bowed string's, a voice's, a synth's are the wheel's turns (a channel with its own is left
  // alone); a wind's a cue to its player, and the note before held into it. The note a slide
  // settles on: the hazzah.
  if (tunedToMaqam() && dir.maqam.tonic >= 0 && !dir.maqam.maqam.empty()) {
    struct Ln { SlideNote n; size_t on, off; double range = -1; };  // (range: the file's wheel's at the note, cents)
    std::vector<Ln> line[16];
    std::map<int, std::pair<size_t, int>> open;  // channel * 128 + key -> its on (event), its place in the line
    bool wheel[16] = {};
    int pr[16] = {}, over[16] = {};
    BendRanges br;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      br.see(e);
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind == 0xe0) wheel[ch] = true;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      auto it = open.find(ch * 128 + e.a);
      if (it != open.end()) {
        Ln& l = line[ch][it->second.second];
        l.off = i;
        l.n.off = e.t;
        open.erase(it);
      }
      if (kind == 0x90 && e.b > 0 && !e.skip) {
        Ln l{{e.t, e.t + 0.1, e.a, {}}, i, i, br.cents[ch]};
        if (const Instrument* in = forProgram(pr[ch]))
          l.n.means = slideMeans(in->name, (in->kind == Kind::kFlute || in->kind == Kind::kDuct || in->kind == Kind::kEndBlown || in->reed() || in->lip()) &&
                                               in->design && !in->design->pipes && std::strcmp(in->family, "bagpipe") != 0, in->circuit());
        open[ch * 128 + e.a] = {i, int(line[ch].size())};
        line[ch].push_back(l);
      }
    }
    int zahfas = 0, tawirs = 0, cadences = 0;
    std::vector<Event> turns;
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<SlideNote> ln;
      double end = -1e9, keys = 0;
      for (const Ln& l : line[ch]) {
        ln.push_back(l.n);
        over[ch] += l.n.on < end - 0.05;
        end = std::max(end, l.n.off);
        keys += l.n.key;
      }
      if (ln.size() < 8 || over[ch] > 0.15 * double(ln.size()) || keys / double(ln.size()) < 45) continue;
      for (const Slide& s : planSlides(ln, dir.maqam.tonic, unsigned(ch))) {
        const Ln& a = line[ch][s.note];
        Event& on = song.ev[a.on];
        if (s.kind == Slide::kTawir) {
          if (wheel[ch]) continue;
          ++tawirs;
        } else {
          const Ln& b = line[ch][s.note + 1];
          Event& to = song.ev[b.on];
          const bool own = to.cue >= 0 && to.cue < int(dir.cues.size());
          if (a.n.means.wind) {
            if (!own || a.off == a.on) continue;
            dir.cues[to.cue].v[kCueSlide] = float(s.t1 - s.t0);
            song.ev[a.off].t = std::max(song.ev[a.off].t, to.t + 0.03);
          } else if (wheel[ch]) {
            continue;
          }
          if (own) {
            float* v = dir.cues[to.cue].v;
            v[kCueVibDepth] = std::max(1.0f, v[kCueVibDepth]) * 1.3f;
            v[kCueVibDelay] = 0.12f;
            v[kCueVibRate] *= 0.85f;
          }
          ++zahfas;
          cadences += s.cadence;
          if (a.n.means.wind) continue;
        }
        // (the wheel's full turn: the file's range where it set one, the instrument's own otherwise)
        const double own = s.cents > 0 ? a.n.means.up : a.n.means.down;
        const double full = own > 0 && a.range > 0 ? a.range : own;
        auto turn = [&](double t, double share) {
          const int w = std::clamp(8192 + int(std::lround(8192 * share * s.cents / full)), 0, 16383);
          Event e = on;
          e.t = t;
          e.status = uint8_t(0xe0 | ch);
          e.a = uint8_t(w & 127);
          e.b = uint8_t(w >> 7);
          e.cue = -1;
          e.skip = false;
          turns.push_back(e);
        };
        for (double t = s.t0; t < s.t1; t += 0.008) turn(t, s.at(t));
        turn(s.t1, s.at(s.t1));
        if (s.kind == Slide::kZahfa) turn(std::max(s.t1 + 0.0005, line[ch][s.note + 1].n.on - 0.0005), 0);  // (let go as the next note takes the pitch)
      }
    }
    song.ev.insert(song.ev.end(), turns.begin(), turns.end());
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
    std::fprintf(stderr, "  (the maqam's slides: %d zahfa, %d of them down into the tonic at a phrase's end; %d ta'wir)\n", zahfas, cadences, tawirs);
  }
  // A raga's sitar (PJ_SITAR_RAGA, 1; 0: every note a plain stroke): its left hand (sitarStrokes, src/sing_hindustani.h).
  // The notes one stroke carries are one note-on at the fret, the wheel the string's pull. A channel with its own
  // wheel, or one that is no line, is left alone.
  if (static const bool kHand = knob("PJ_SITAR_RAGA", 1) > 0; kHand && hindustaniPiece().on) {
    std::vector<SungNote> line[16];
    std::vector<std::pair<size_t, size_t>> at[16];  // (its on, its off; events)
    std::map<int, size_t> open;                     // channel * 128 + key -> its place in the line
    bool wheel[16] = {};
    int pr[16] = {};
    BendRanges br;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      br.see(e);
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind == 0xe0) wheel[ch] |= (e.b << 7 | e.a) != 8192;
      if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
      if (auto it = open.find(ch * 128 + e.a); it != open.end()) {
        line[ch][it->second].off = e.t;
        at[ch][it->second].second = i;
        open.erase(it);
      }
      if (kind != 0x90 || e.b == 0) continue;
      const Instrument* in = forProgram(pr[ch]);
      if (!in || std::strcmp(in->name, "sitar") != 0) continue;
      SungNote n;
      n.on = n.off = e.t, n.key = e.a, n.vel = e.b;
      open[ch * 128 + e.a] = line[ch].size();
      line[ch].push_back(n);
      at[ch].push_back({i, i});
    }
    std::vector<Event> turns;
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<SungNote>& ln = line[ch];
      if (ln.empty() || wheel[ch]) continue;
      size_t over = 0;
      for (size_t k = 0; k + 1 < ln.size(); ++k) over += ln[k].off > ln[k + 1].on + 0.05;
      if (double(over) > 0.15 * double(ln.size())) continue;
      // (one line: a note is let go as the next begins; a short gap is the next stroke's, the string sounds through it)
      for (size_t k = 0; k + 1 < ln.size(); ++k)
        if (ln[k].off > ln[k + 1].on - 0.15) ln[k].off = ln[k + 1].on;
      const double full = br.cents[ch] > 0 ? br.cents[ch] : 500.0;
      const std::vector<SitarStroke> strokes = sitarStrokes(ln, 37 + sitarTuning().shift, std::min(full, 500.0), uint32_t(ch));
      int pulled = 0;
      for (const SitarStroke& s : strokes) {
        const auto [on, off] = at[ch][size_t(s.first)];
        const auto [lastOn, lastOff] = at[ch][size_t(s.last)];
        if (off == on || lastOff == lastOn) continue;  // (never let go)
        const bool more = size_t(s.last) + 1 < ln.size();
        const double end = more ? std::min(std::max(song.ev[lastOff].t, song.ev[on].t + 0.01), ln[size_t(s.last) + 1].on - 0.001) : song.ev[lastOff].t;
        for (int k = s.first + 1; k <= s.last; ++k) song.ev[at[ch][size_t(k)].first].skip = song.ev[at[ch][size_t(k)].second].skip = true;
        song.ev[on].a = song.ev[off].a = uint8_t(s.fret);
        song.ev[off].t = std::max(end, song.ev[on].t + 0.001);
        auto turn = [&](double t, double cents) {
          const int w = std::clamp(8192 + int(std::lround(8192 * cents / full)), 0, 16383);
          Event e = song.ev[on];
          e.t = t, e.status = uint8_t(0xe0 | ch), e.a = uint8_t(w & 127), e.b = uint8_t(w >> 7);
          e.cue = e.lyric = -1;
          turns.push_back(e);
        };
        pulled += !s.pull.empty();
        turn(song.ev[on].t, s.pull.empty() ? 0.0 : s.pull.front().second);
        for (size_t k = 1; k < s.pull.size(); ++k) turn(s.pull[k].first, s.pull[k].second);
      }
      if (!strokes.empty())
        std::fprintf(stderr, "  (the sitar's left hand, channel %d: %zu notes on %zu strokes, %d of them pulled)\n", ch + 1, ln.size(), strokes.size(), pulled);
    }
    if (!turns.empty()) {  // (a stroke's own pull before its note-on)
      turns.insert(turns.end(), song.ev.begin(), song.ev.end());
      song.ev = std::move(turns);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
    }
  }
  // The vibrato in Arabic and Middle Eastern music (the owner's notes, 2026-11-29): an ornament for chosen notes, not a
  // colour on every one. A line's note has it at a phrase's end, on a peak (the highest note of the
  // two seconds about it), the longest within three seconds, or where a slide settled (the hazzah, above): slower and wider on
  // strings and voices, coming in after a third of the note; on a neutral degree half as wide (a
  // wide one blurs which degree it is). Every other note plain, but the very long (1.2 s), a trace at their end.
  if (static const double kVib = knob("PJ_MAQAM_VIB", 1); dir.iqa.on && kVib > 0) {
    struct Vn { size_t on; double t0, t1; int key, ch; };
    std::vector<Vn> vn;
    std::map<int, size_t> open;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      if (auto it = open.find(ch * 128 + e.a); it != open.end()) { vn[it->second].t1 = e.t; open.erase(it); }
      if (kind == 0x90 && e.b > 0 && !e.skip) {
        const Instrument* in = forProgram(pr[ch]);
        const bool sings = in && (in->kind == Kind::kFlute || in->kind == Kind::kDuct || in->kind == Kind::kEndBlown || in->reed() || in->lip() ||
                                  bowedBass(*in) || choirInstrument(*in));
        if (!sings || e.cue < 0 || e.cue >= int(dir.cues.size())) continue;
        open[ch * 128 + e.a] = vn.size();
        vn.push_back({i, e.t, e.t + 0.1, e.a, ch});
      }
    }
    int chosen = 0, plain = 0;
    std::vector<std::vector<size_t>> by(16);
    for (size_t k = 0; k < vn.size(); ++k) by[vn[k].ch].push_back(k);
    for (const std::vector<size_t>& l : by)
      for (size_t q = 0; q < l.size(); ++q) {
        const Vn& x = vn[l[q]];
        const double len = x.t1 - x.t0;
        bool peak = true, longest = true;
        for (size_t j = q; j-- > 0 && vn[l[j]].t0 > x.t0 - 3;) {
          if (vn[l[j]].t0 > x.t0 - 2) peak &= vn[l[j]].key < x.key;
          longest &= vn[l[j]].t1 - vn[l[j]].t0 < len;
        }
        for (size_t j = q + 1; j < l.size() && vn[l[j]].t0 < x.t0 + 3; ++j) {
          if (vn[l[j]].t0 < x.t0 + 2) peak &= vn[l[j]].key <= x.key;
          longest &= vn[l[j]].t1 - vn[l[j]].t0 <= len;
        }
        float* v = dir.cues[song.ev[x.on].cue].v;
        if (v[kCueVibDepth] > 1 && v[kCueVibDelay] == 0.12f) { ++chosen; continue; }  // (the hazzah)
        const bool end = v[kCuePhraseEnd] > 0.5f;
        const double neutral = std::fabs(keyCents(x.key)) >= 35 ? 0.5 : 1.0;
        if (len >= 0.4 && (end || peak || longest)) {
          v[kCueVibDepth] = float(std::max(1.0f, v[kCueVibDepth]) * (1 + 0.25 * kVib) * neutral);
          v[kCueVibDelay] = float(std::max(0.15, 0.33 * len));
          v[kCueVibRate] = float((v[kCueVibRate] > 0 ? v[kCueVibRate] : 1) * (1 - 0.12 * kVib));
          ++chosen;
        } else if (len >= 1.2) {
          v[kCueVibDepth] = float(0.35 * neutral);
          v[kCueVibDelay] = float(0.6 * len);
          ++chosen;
        } else {
          v[kCueVibDepth] = 0;
          ++plain;
        }
      }
    if (chosen + plain) std::fprintf(stderr, "  (the vibrato an ornament: on %d notes, %d plain)\n", chosen, plain);
  }
  // The iqa's strokes brought out (src/iqa.h) on what has no stroke of its own for them: the clap, the
  // kick, the surdo, the toms, the snare, the hi-hat, the shakers, the bells, the triangle,
  // the castanets: the first dum 3 dB up, a dum 2, a tek 1.5 (a low drum's dums, a high voice's
  // teks; a time-keeper leans on both by half), what falls between 3 dB down. A part
  // whose own velocities vary keeps its accents, with 40 % of this. (The hand drums and the riqq choose strokes.)
  if (dir.iqa.n > 0 && knob("PJ_IQA_LEAN", 1) > 0) {
    std::map<int, std::map<int, int>> vel;
    bool congas = false;
    for (const Event& e : song.ev)
      if (e.status == 0x99 && e.b > 0) { ++vel[e.a][e.b]; congas |= e.a >= 62 && e.a <= 64; }
    const double kLean = knob("PJ_IQA_LEAN", 1);
    int leaned = 0;
    // (the hand drums' ghosts into a tek or a dum a few ms early, a forward-leaning dum too and lighter: Iqa::lean)
    for (Event& e : song.ev) {
      if (e.status != 0x99 || e.b == 0 || e.skip || e.a < 60 || e.a > 64) continue;
      const double q = double(e.tick) / song.div, ln = dir.iqa.lean(q);
      if (ln == 0) continue;
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t) len = x.len;
      e.t = std::max(0.0, e.t - kLean * ln * len);
      if (dir.iqa.stroke(q) == 'd') e.b = uint8_t(std::max(1.0, e.b * (1 - 0.14 * std::min(1.0, kLean))));
    }
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
    for (Event& e : song.ev) {
      if (e.status != 0x99 || e.b == 0 || e.skip || e.a == 54 || (e.a >= 60 && e.a <= 64) || e.a == 69) continue;
      if (e.a == 49 || e.a == 52 || e.a == 55 || e.a == 57) continue;  // (a crash is where it is)
      std::vector<int> c;
      int all = 0, top = 0;
      for (const auto& [v, k] : vel[e.a]) { c.push_back(k); all += k; }
      std::sort(c.rbegin(), c.rend());
      for (size_t i = 0; i < c.size() && i < 3; ++i) top += c[i];
      const double own = top >= 0.8 * all ? 1.0 : 0.4;
      bool first = false;
      const Iqa::Role role = dir.iqa.at(double(e.tick) / song.div, &first);
      const int side = iqaSide(e.a, congas);
      double db = role == Iqa::kDum ? (first ? 3 : 2) : role == Iqa::kTek ? 1.5 : -3;
      if (role == Iqa::kDum && side <= 0) db *= 0.5;
      if (role == Iqa::kTek && side >= 0) db *= 0.5;
      e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, kLean * own * db / 33.3))), 1, 127));
      ++leaned;
    }
    // (an additive bar's bassist agrees with the drummer where the groups begin: 1.5 dB up on the first, 1 on the others, 1.5 down between)
    int pgB[16] = {};
    for (Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pgB[ch] = e.a;
      if (!dir.iqa.metre || (e.status & 0xf0) != 0x90 || e.b == 0 || e.skip || ch == 9 || pgB[ch] < 32 || pgB[ch] > 39) continue;
      bool first = false;
      const Iqa::Role role = dir.iqa.at(double(e.tick) / song.div, &first);
      const double db = (role == Iqa::kBetween ? -1.5 : first ? 1.5 : 1.0) * (wroteAlike[ch] ? 1.0 : 0.4);
      e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, kLean * db / 33.3))), 1, 127));
      ++leaned;
    }
    std::fprintf(stderr, dir.iqa.metre ? "  (%s's groups brought out on %d strokes)\n" : "  (%s's dums and teks brought out on %d strokes)\n", dir.iqa.name, leaned);
  }
  // A conga's or a bongo's part written all at one velocity: the bar's accents and the tumbao's slap (planHandAccents; PJ_HAND_ACCENTS).
  if (static const double kHands = std::clamp(knob("PJ_HAND_ACCENTS", 1), 0.0, 1.5); kHands > 0 && dir.iqa.n <= 0 && !dir.iqa.on) {
    std::vector<CongaStroke> st;
    std::vector<size_t> at;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      if (e.status != 0x99 || e.b == 0 || e.skip || e.a < 60 || e.a > 64) continue;
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t || &x == &song.tempo.front()) len = x.len;
      st.push_back({double(e.tick) / song.div, 60 / std::max(len, 1e-3), e.a, e.b});
      at.push_back(i);
    }
    std::string said;
    const std::vector<CongaAccent> ac = planHandAccents(st, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, kHands, &said);
    for (size_t j = 0; j < ac.size(); ++j) song.ev[at[j]].b = uint8_t(ac[j].velocity), song.ev[at[j]].slap = int8_t(ac[j].slap);
    if (!ac.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
  }
  // The two dums that close a cycle or a phrase (the owner's notes, 2026-11-29; research/maqam.md): the first the anchor, open, 3 ms
  // behind; the second the pickup into the next first beat, 22 % softer (PJ_IQA_PICKUP, 0.78), 2 % of a quarter early
  // (5 .. 15 ms; PJ_IQA_PUSH), held tighter. Before a stop (nothing for a bar after) both full and in
  // time, the second choked. Two low strokes a quarter apart or less, no third beside them, the next low
  // stroke the cycle's first (a bar's, if no cycle was made out). A part with velocities of its own has 40 % of it, one
  // off the grid its own times.
  if (static const double kPick = knob("PJ_IQA_PICKUP", 0.78), kPush = knob("PJ_IQA_PUSH", 1); dir.iqa.on && kPick < 1) {
    bool congas = false;
    std::map<int, std::map<int, int>> vel;
    int grid = 0, all = 0;
    for (const Event& e : song.ev)
      if (e.status == 0x99 && e.b > 0) {
        congas |= e.a >= 62 && e.a <= 64;
        ++vel[e.a][e.b];
        const long d = std::max(24, int(song.div)), k = long(e.tick) % d;
        ++all;
        grid += (k * 8) % d == 0 || (k * 12) % d == 0;
      }
    std::vector<size_t> low;  // (the low strokes: a moment's first)
    std::vector<double> any;  // (everybody's onsets)
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      any.push_back(e.t);
      if (e.status == 0x99 && iqaSide(e.a, congas) == 1) low.push_back(i);
    }
    std::vector<std::pair<double, std::vector<size_t>>> at;  // (beat, its strokes)
    for (size_t i : low) {
      const double b = double(song.ev[i].tick) / song.div;
      if (at.empty() || b - at.back().first > 0.06) at.push_back({b, {}});
      at.back().second.push_back(i);
    }
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto firstOf = [&](double b) {
      if (dir.iqa.n > 0) { bool f = false; return dir.iqa.at(b, &f) == Iqa::kDum && f; }
      const double x = b / bpb;
      return std::fabs(x - std::round(x)) * bpb < 0.06;
    };
    int pairs = 0, stops = 0;
    for (size_t k = 0; k + 1 < at.size(); ++k) {
      const double a0 = at[k].first, b0 = at[k + 1].first, gap = b0 - a0;
      if (gap < 0.2 || gap > 1.05) continue;
      if (k > 0 && a0 - at[k - 1].first < 1.2 * gap) continue;  // (a row of them)
      const bool end = k + 2 >= at.size();
      const double next = end ? b0 + 99 : at[k + 2].first;
      const double tB = song.ev[at[k + 1].second[0]].t;
      const auto nx = std::upper_bound(any.begin(), any.end(), tB + 0.03);
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= tB || &x == &song.tempo.front()) len = x.len;
      const bool stop = nx == any.end() || *nx - tB > bpb * len;
      if (!stop && (next - b0 < 0.9 * gap || next - b0 > 2.1 || !firstOf(next) || firstOf(a0) || firstOf(b0))) continue;
      const bool onGrid = grid >= 0.9 * all;
      int vA = 0;
      for (size_t i : at[k].second) vA = std::max(vA, int(song.ev[i].b));
      if (!stop)
        for (size_t i : at[k].second)
          if (onGrid) song.ev[i].t += 0.003 * kPush;
      for (size_t i : at[k + 1].second) {
        Event& e = song.ev[i];
        std::vector<int> c;
        int n = 0, top = 0;
        for (const auto& [v, m] : vel[e.a]) { c.push_back(m); n += m; }
        std::sort(c.rbegin(), c.rend());
        for (size_t q = 0; q < c.size() && q < 3; ++q) top += c[q];
        const double own = top >= 0.8 * n ? 1.0 : 0.4;
        if (stop) e.b = uint8_t(std::max(int(e.b), int(std::lround(e.b + own * (vA - e.b)))));
        else e.b = uint8_t(std::clamp(int(std::lround(e.b * (1 - own * (1 - kPick)))), 1, 127));
        if (!stop && onGrid) e.t = std::max(0.0, e.t - kPush * std::clamp(0.02 * len, 0.005, 0.015));
        e.tight = stop ? 1.0f : 0.35f;
      }
      ++(stop ? stops : pairs);
    }
    if (pairs || stops) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      std::fprintf(stderr, "  (the closing dums: %d pairs, the second softer, early and tighter; %d stops, both full, the second choked)\n", pairs, stops);
    }
  }
  // A cymbal's swell written out as fast strokes on a crash: six or more under 0.13 s apart, rising or soft, are a roll with two yarn
  // mallets, its level a line (each stroke the mean of five). Hard and even they stay the sticks'. PJ_CYM_ROLLS 0: always the sticks'.
  if (static const bool kRolls = knob("PJ_CYM_ROLLS", 1) > 0; kRolls && kitOf(0) != Kit::kBrush) {
    int swells = 0;
    for (int key : {49, 55, 57}) {
      std::vector<size_t> run;
      const auto close = [&] {
        const size_t n = run.size();
        if (n >= 6) {
          std::vector<int> v;
          double mean = 0;
          for (size_t i : run) v.push_back(song.ev[i].b), mean += double(song.ev[i].b) / n;
          const double from = (v[0] + v[1]) / 2.0, to = (v[n - 2] + v[n - 1]) / 2.0;
          if (to >= from + 10 || mean < 80) {
            for (size_t j = 0; j < n; ++j) {
              const size_t w = std::min({size_t(2), j, n - 1 - j});
              double sum = 0;
              for (size_t k = j - w; k <= j + w; ++k) sum += v[k];
              song.ev[run[j]].b = uint8_t(std::clamp(int(std::lround(sum / double(2 * w + 1))), 1, 127));
              song.ev[run[j]].cymRoll = true;
            }
            ++swells;
          }
        }
        run.clear();
      };
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if (e.status != 0x99 || e.b == 0 || e.skip || e.a != key) continue;
        if (!run.empty() && e.t - song.ev[run.back()].t > 0.13) close();
        // (the crash the swell leads to is the stick's: far over the stroke before it)
        if (run.size() >= 6 && e.b >= song.ev[run.back()].b + 12) { close(); continue; }
        run.push_back(i);
      }
      close();
    }
    if (swells > 0) std::fprintf(stderr, "  (%d swell%s on the cymbals with two mallets)\n", swells, swells == 1 ? "" : "s");
  }
  // The hi-hat's foot (src/hatplan.h, Hihat.md 7): the file's open strokes opened as far as the foot has time
  // for, less under a quiet band; the closed ones looser in a rock or pop piece's loud bars. A file that
  // moves the foot itself (CC 4 on the drum channel) as it says. PJ_HH_HALF=0: as written.
  {
    bool fileFoot = false;
    for (const Event& e : song.ev) fileFoot |= e.status == 0xb9 && e.a == 4;
    if (!fileFoot) {
      std::vector<DrumPlanNote> notes;
      std::vector<size_t> at;
      int pr[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pr[ch] = e.a;
        if (kind != 0x90 || e.b == 0 || e.skip) continue;
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
        if (ch == 9 && (e.a == 42 || e.a == 46)) at.push_back(i);
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      HatSetup hs;
      hs.jazz = jazzTime || dir.jazz;
      hs.rock = ampedPiece();
      hs.pop = popPiece();
      hs.brushes = kitOf(pr[9]) == Kit::kBrush;
      hs.bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::string said;
      const std::vector<double> foot = planHats(notes, tm, hs, &said);
      setHatAccentShoulder(hs.rock);  // (rock, funk, blues: the hat's accents on the stick's shoulder: src/hihatinst.h)
      for (size_t j = 0; j < at.size() && j < foot.size(); ++j) song.ev[at[j]].hat = float(foot[j]);
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
  }
  // The charrasca (the owner, 2026-11-30: a file types a scraper on the triangle, GM having no metal one; "the triangle
  // could be removed when charrasca is playing"): a Latin piece, by a word in its name or by all six kinds of Latin
  // percussion in its drum part, whose triangle keeps a pattern (32 strokes or more, two or more in 70 % of the
  // bars it plays in). Every triangle stroke becomes a scrape of a metal scraper in the hand's cycle of three
  // (up, down, down winding down); in a bar with the file's own guiro the triangle stays. PJ_CHARRASCA 1, 2: both in parallel, 0: not.
  // The charleo (src/bars.cc): a Guatemalan or Mexican piece's marimba buzzes, its membranes on (the marimba
  // de chonta, a concert marimba, a Latin-jazz vibes-and-marimba line: clean). By a word in its name or its parts'.
  {
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    const char* named = nullptr;
    for (const char* w : {"guatemal", "chapin", "chiapa", "quetzal", "zapateado", "tehuan", "sandunga", "huapango", "mexic",
                          "jarabe", "llorona", "tecomate", "la negra"})
      if (words.find(std::string(" ") + w) != std::string::npos) named = w;
    charleoPlays() = named != nullptr;
    if (named && knob("PJ_CHARLEO", -1) != 0)
      std::fprintf(stderr, "  (the marimba's charleo: \"%s\" in its name)\n", named);
    // The siku (OrchestraReview, the siku player: "where is my partner?"): an Andean piece's pan flute is two
    // rows, ira and arca, the scale's steps alternating between them, so that two players hocket one melody, each
    // breathing between its own notes. By a word in its name or its parts' (PJ_SIKU 1: always, 0: never). Each pan
    // flute channel's notes on every other step of the scale (the relative major's, counted up from its tonic
    // without a break: 7 steps an octave, so the rows alternate over the octaves too; a note off the row goes
    // with the pipe it is tilted on, the step above) move to a free channel, the arca's, with the channel's
    // controllers, program and bends copied; the director's cues ride with the notes (one melody, two mouths).
    {
      const char* andean = nullptr;
      for (const char* w : {"siku", "sikuri", "zampo", "huayno", "wayno", "altiplano", "andes", "andean", "andin", "bolivia", "peru",
                            "puno", "titicaca", "carnavalito", "kantu", "condor pasa", "aymara", "quechua", "tinku", "saya "})
        if (words.find(std::string(" ") + w) != std::string::npos) andean = w;
      const double kSiku = knob("PJ_SIKU", -1);
      sikuPlays() = kSiku > 0 || (kSiku < 0 && andean);
      if (sikuPlays()) {
        int prog[16];
        bool used[16] = {};
        std::fill(prog, prog + 16, -1);
        for (const Event& e : song.ev) {
          const int st = e.status & 0xf0, ch = e.status & 15;
          if (st >= 0x80 && st <= 0xe0) used[ch] = true;
          if (st == 0xc0 && prog[ch] < 0) prog[ch] = e.a;
        }
        static const int kStep[12] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};  // (pitch class over the row's tonic -> its step, an off-row note the step above)
        const int row = song.tonic < 0 ? 0 : song.minor ? (song.tonic + 3) % 12 : song.tonic;
        for (int ch = 0; ch < 16; ++ch) {
          if (prog[ch] != 75 || ch == 9) continue;
          int to = -1;
          for (int c = 0; c < 16 && to < 0; ++c) if (!used[c] && c != 9) to = c;
          if (to < 0) { std::fprintf(stderr, "  (the siku: no free channel for channel %d's arca, one row plays it all)\n", ch + 1); continue; }
          used[to] = true;
          std::vector<Event> out;
          out.reserve(song.ev.size() + 64);
          int sounding[128];
          std::fill(sounding, sounding + 128, -1);
          int n[2] = {};
          for (const Event& e : song.ev) {
            const int st = e.status & 0xf0;
            if ((e.status & 15) != ch) { out.push_back(e); continue; }
            if (st == 0x90 && e.b > 0) {
              const int k = e.a - row, step = (k >= 0 ? k / 12 : -((11 - k) / 12)) * 7 + kStep[((k % 12) + 12) % 12];
              const int arca = step % 2 == 0 ? 1 : 0;
              sounding[e.a] = arca;
              ++n[arca];
              Event c = e;
              if (arca) c.status = uint8_t(0x90 | to);
              out.push_back(c);
            } else if (st == 0x80 || (st == 0x90 && e.b == 0)) {
              Event c = e;
              if (sounding[e.a] == 1) c.status = uint8_t((e.status & 0xf0) | to);
              sounding[e.a] = -1;
              out.push_back(c);
            } else if (st == 0xa0) {
              out.push_back(e);
            } else {  // (the channel's controllers, program, pressure and bends: both rows)
              out.push_back(e);
              Event c = e;
              c.status = uint8_t(st | to);
              out.push_back(c);
            }
          }
          song.ev.swap(out);
          std::fprintf(stderr, "  (the siku: \"%s\" in its name; channel %d's pan flute is two rows in hocket, ira %d notes, arca %d on channel %d)\n",
                       andean ? andean : "PJ_SIKU", ch + 1, n[0], n[1], to + 1);
        }
      }
    }
  }
  charrascaPlays() = false;
}

}  // namespace playsong
}  // namespace pajupilli
