#include "midifile.h"
#include "playsong.h"

#include <alsa/asoundlib.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#include "analysis.h"
#include "band.h"
#include "bandlife.h"
#include "barsinst.h"
#include "bassinst.h"
#include "bassplan.h"
#include "brasssect.h"
#include "calibrate.h"
#include "choir.h"
#include "clap.h"
#include "controlline.h"
#include "cymbal.h"
#include "director.h"
#include "drummachine.h"
#include "fretless.h"
#include "handdrum.h"
#include "harmonica.h"
#include "harmonium.h"
#include "harpsichord.h"
#include "heard.h"
#include "hihatinst.h"
#include "hornplayer.h"
#include "instrument.h"
#include "jazzsinger.h"
#include "keysvideo.h"
#include "knob.h"
#include "leadecho.h"
#include "masterlimit.h"
#include "musicxml.h"
#include "organ.h"
#include "organplan.h"
#include "parallel.h"
#include "performer.h"
#include "pianoinst.h"
#include "popmode.h"
#include "rng.h"
#include "sing_soul.h"
#include "sing_tarab.h"
#include "singwords.h"
#include "songclock.h"
#include "steelplate.h"
#include "tonewheel.h"
#include "vmath.h"

namespace pajupilli {

using namespace playsong;

namespace {

// A singer's bends (their times, cents; held each until the next by the voice) along the line without steps, every 4 ms where
// it moves. Notes: the part's, with their on and off.
template <class Notes>
std::vector<std::pair<double, float>> bendPoints(const std::vector<std::pair<double, float>>& b, const Notes& notes) {
  static const bool kOn = knob("PJ_CONTROL_LINES", 1) > 0;
  if (!kOn || b.empty()) return b;
  ControlLine line;
  double was = 0;
  for (const auto& [t, c] : b) {
    bool through = false;
    for (const auto& n : notes) through |= n.on < t - 0.003 && n.off > t + 0.012;
    line.add(t, c, !through && std::fabs(c - was) > 40);
    was = c;
  }
  line.build(0.0, wheelManner(), [](double x, double y) { return y - x; });
  std::vector<std::pair<double, float>> out;
  for (double t = std::max(0.0, line.begins()); t < line.ends() + 0.004; t += 0.004) {
    const float c = float(line.at(t));
    if (out.empty() ? c != 0 : c != out.back().second) out.push_back({t, c});
  }
  return out;
}

}  // namespace

// The pedal's value under which a part's dampers come down: the pianos' half pedal's top (76, PianoPlayer::halfPedal), else 64.
template <class Parts>
static int pedalLands(const Parts& parts, int ch) {
  static const bool kHalf = knob("PJ_PIANO_HALFPEDAL", 1) != 0;
  for (const auto& [id, p] : parts)
    if (kHalf && id / 128 == ch && id / 128 != 9 && p.ens && p.ens->size() > 0 && dynamic_cast<PianoPlayer*>(&p.ens->player(0)))
      for (int v = 64; v < 128; ++v)
        if (PianoPlayer::halfPedal().lifted(v)) return v;
  return 64;
}

int playMidiFile(const std::string& path, const char* outWav, const RoomSpec* askedRoom, const std::string& device,
                 bool verbose, bool roomGiven) {
  std::fill(gRecorderSlot, gRecorderSlot + 128, nullptr);
  PlaySong play;  // (what the steps below share: src/playsong.h)
  play.room = askedRoom;
  play.path = path;
  play.verbose = verbose;
  play.roomGiven = roomGiven;
  auto& room = play.room;
  auto& song = play.song;
  auto& med = play.med;
  auto& wroteAlike = play.wroteAlike;
  auto& parts = play.parts;
  auto& jazzBand = play.jazzBand;
  auto& shouts = play.shouts;
  auto& hornsShout = play.hornsShout;
  auto& drumsGain = play.drumsGain;
  auto& dir = play.dir;
  auto& ownCueFrom = play.ownCueFrom;
  auto& dirLevel = play.dirLevel;
  auto& ownLevel = play.ownLevel;
  auto& drumsGridded = play.drumsGridded;
  auto& bandLoud = play.bandLoud;
  auto& prog = play.prog;
  auto& noteOwner = play.noteOwner;
  auto& bluegrass = play.bluegrass;
  auto& freePlan = play.freePlan;
  auto& tuneFrom = play.tuneFrom;
  const auto kitProg = [&](int program) { return play.kitProg(program); };
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  const auto partOf = [&](int ch, int key, int* playKey) { return playsong::partOf(play, ch, key, playKey); };
  static const bool kMoveLog = knob("PJ_MOVE_LOG", 0) > 0;
  std::string err;
  if (!readSong(path, &song, &err)) { std::fprintf(stderr, "-play: %s\n", err.c_str()); return 1; }
  if (song.ev.empty()) { std::fprintf(stderr, "-play: no events in %s\n", path.c_str()); return 1; }
  if (!song.drumWhy.empty()) std::fprintf(stderr, "  (drums: %s)\n", song.drumWhy.c_str());
  // A file that says neither GS nor XG, whose drum keys below 35 are only sticks, a metronome's click or
  // bell (31 .. 34) before the music begins: a count-in, GS's (as XG's they would be a low snare, the
  // sticks, a low bass drum and an open rim shot before the band). PJ_DRUM_GS: 1 GS, 0 XG, whatever the file.
  if (!song.gs && !song.xg) {
    double music = 1e30;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9) { music = e.t; break; }
    int low = 0, count = 0;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) == 9 && e.a < 35) {
        ++low;
        count += e.a >= 31 && e.a <= 34 && e.t < music - 0.05;
      }
    if (low >= 2 && count == low) {
      song.gs = true;
      std::fprintf(stderr, "  (drums: the keys below 35 a count-in, %d strokes before the music: read as GS's)\n", count);
    }
  }
  if (const char* g = std::getenv("PJ_DRUM_GS")) song.gs = std::atoi(g) > 0;
  regridSong(song);
  if (gPlayTranspose != 0) {  // (every note but the drums', before anything plans on them)
    int clipped = 0;
    for (Event& e : song.ev) {
      const int kind = e.status & 0xf0;
      if ((e.status & 15) == 9 || (kind != 0x80 && kind != 0x90 && kind != 0xa0)) continue;
      const int k = e.a + gPlayTranspose;
      clipped += k < 0 || k > 127;
      e.a = uint8_t(std::clamp(k, 0, 127));
    }
    std::fprintf(stderr, "  transposed %+d semitones%s\n", gPlayTranspose, clipped ? " (some notes clamped to 0..127)" : "");
  }
  // (the file's median velocity as written: the scaling of a hot file, below, and the room it makes for a doubled piano)
  static const double kMedian = std::getenv("PJ_PLAY_VELMEDIAN") ? std::atof(std::getenv("PJ_PLAY_VELMEDIAN")) : 96;
  {
    std::vector<int> v;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) v.push_back(e.b);
    if (!v.empty()) {
      std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
      med = v[v.size() / 2];
    }
  }
  unsigned keptPianos = 0;
  const unsigned foldedPianos = foldDoubledPiano(&song, med > kMedian && kMedian > 0 ? std::min(254.0, 127 * med / kMedian) : 127, &keptPianos);
  // Two channels (or more) on the grand piano: most likely two pianos, and no two grands are
  // alike: the first of those channels plays the bright piano (General MIDI 2, a grand too), the
  // others the grand. (The user's, 2026-11-24. PJ_PLAY_TWOGRANDS=0: all on the one grand's model.)
  if (knob("PJ_PLAY_TWOGRANDS", 1) != 0 && findInstrument("bright-piano")) {
    int prog[16] = {}, grandN[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind == 0x90 && e.b > 0 && ch != 9 && prog[ch] == 0 && !(foldedPianos >> ch & 1)) ++grandN[ch];
    }
    int first = -1, n = 0;
    for (int ch = 0; ch < 16; ++ch)
      if (grandN[ch]) { if (first < 0 && !(keptPianos >> ch & 1)) first = ch; ++n; }
    if (n >= 2 && first >= 0) {  // (a doubled part is the grand's: foldDoubledPiano)
      for (Event& e : song.ev)
        if (e.status == (0xc0 | first) && e.a == 0) e.a = 1;
      // (and from the start: a channel is on program 1 until told otherwise)
      Event pc{0.0, -1, uint8_t(0xc0 | first), uint8_t(1), uint8_t(0)};
      song.ev.insert(song.ev.begin(), pc);
      std::fprintf(stderr, "  (%d channels on the grand piano: channel %d plays the bright piano)\n", n, first + 1);
    }
  }
  // A bass line written on a guitar program goes to a bass (the owner's decision of 2026-11-16,
  // research/guitars.md 11.1 item 3; it was folded up an octave into the guitar's compass): a
  // channel with nine tenths of its notes (32 or more) on GM 25-32, one note at a time (under
  // 15 % of its onsets shared), half its notes or more under the guitar's low E (E2, under any
  // drop tuning's reach too: drop C# is the lowest), its median from B0 up (the lowest effects
  // keys stay). Its program changes become the fingered bass (GM 34; a part on the driven
  // guitars, GM 30-32, the picked bass, GM 35, a rock bass's). A file's own bass beside it does
  // not stop it: a guitar line doubling the bass under E2 is a second bass. Not with
  // -reinstrument (its rules say where every part goes). PJ_GUITAR_BASSLINE=0: folded as before.
  if (knob("PJ_GUITAR_BASSLINE", 1) != 0 && gReinstrument.empty()) {
    int prog[16] = {}, n[16] = {}, onGtr[16] = {}, under[16] = {}, shared[16] = {}, driven[16] = {};
    uint64_t lastTick[16];
    std::fill(lastTick, lastTick + 16, ~uint64_t(0));
    std::vector<int> keys[16];
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || ch == 9 || e.skip) continue;
      ++n[ch];
      keys[ch].push_back(e.a);
      shared[ch] += e.tick == lastTick[ch];
      lastTick[ch] = e.tick;
      if (prog[ch] >= 24 && prog[ch] <= 31) {
        ++onGtr[ch];
        under[ch] += e.a < 40;
        driven[ch] += prog[ch] >= 29;
      }
    }
    unsigned moved = 0;
    int to[16] = {};
    for (int ch = 0; ch < 16; ++ch) {
      if (n[ch] < 32 || onGtr[ch] < 0.9 * n[ch] || shared[ch] >= 0.15 * n[ch] || under[ch] < 0.5 * onGtr[ch]) continue;
      std::nth_element(keys[ch].begin(), keys[ch].begin() + keys[ch].size() / 2, keys[ch].end());
      if (keys[ch][keys[ch].size() / 2] < 23) continue;
      moved |= 1u << ch;
      to[ch] = driven[ch] >= 0.5 * onGtr[ch] ? 34 : 33;
    }
    if (moved) {
      int was[16] = {};
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) != 0xc0 || !(moved >> ch & 1) || e.a < 24 || e.a > 31) continue;
        if (!was[ch]) was[ch] = e.a + 1;
        e.a = uint8_t(to[ch]);
      }
      for (int ch = 0; ch < 16; ++ch)
        if (moved >> ch & 1) {
          const Instrument* g = forProgram(was[ch] - 1);
          const Instrument* b = forProgram(to[ch]);
          std::fprintf(stderr, "  (channel %d: a bass line on the %s's program, %d of its %d notes under E2: played by the %s)\n", ch + 1,
                       g ? g->name : "guitar", under[ch], onGtr[ch], b ? b->name : "bass");
        }
    }
  }
  // A file played hot throughout (every note near 127: a sequencer's default,
  // a keyboard with a hard curve) has no loudness to spare: its velocities
  // are scaled together until the median is 96 (PJ_PLAY_VELMEDIAN), keeping
  // their ratios (a constant few dB down on the GM curve, and softer strokes).
  // A file with real dynamics (a median of 40 .. 80) is played as it is.
  // (PJ_PLAY_VELMEDIAN_PERCH, 1: compute the median per channel (>= 4 notes) so a hot accompaniment
  // or drum channel does not pull down a dynamic solo channel; OrchestraReview Percussion #12. 0: global.)
  static const bool kPerCh = knob("PJ_PLAY_VELMEDIAN_PERCH", 1) > 0;
  // (a big band's shouts are told by the velocities written: horns that play little else are a hot channel, and scaled first they
  // never shouted. In a file hot throughout loud says nothing, and the scaled ones tell.)
  const auto tellShouts = [&] {
    for (Event& e : song.ev) e.shout = (e.status & 0xf0) == 0x90 && (e.status & 15) != 9 && e.b >= 100;
  };
  tellShouts();
  {
    std::map<int, int> vel[16];
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) ++vel[e.status & 15][e.b];
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<int> c;
      int all = 0, top = 0;
      for (const auto& [v, k] : vel[ch]) { c.push_back(k); all += k; }
      std::sort(c.rbegin(), c.rend());
      for (size_t i = 0; i < c.size() && i < 3; ++i) top += c[i];
      wroteAlike[ch] = all > 0 && top >= 0.8 * all;
    }
  }
  if (kPerCh && kMedian > 0) {
    std::vector<int> vc[16];
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) vc[e.status & 15].push_back(e.b);
    double sc[16];
    int nScaled = 0;
    for (int ch = 0; ch < 16; ++ch) {
      sc[ch] = 1.0;
      if (vc[ch].size() < 4) continue;
      std::nth_element(vc[ch].begin(), vc[ch].begin() + vc[ch].size() / 2, vc[ch].end());
      const int m = vc[ch][vc[ch].size() / 2];
      if (m > kMedian) { sc[ch] = kMedian / m; ++nScaled; }
    }
    // (The drums' median is the hi-hat's: what stands over it, the backbeat, the crashes, keeps its height, from the median's 96 to
    // 127 at 127. PJ_PLAY_VELMEDIAN_ACCENTS 0: scaled with the hi-hat, as before.)
    static const bool kAccents = knob("PJ_PLAY_VELMEDIAN_ACCENTS", 1) > 0;
    const auto bent = [&](int ch, int v) {
      const double m = kMedian / sc[ch];
      return ch == 9 && kAccents && v > m && kMedian < 127 ? kMedian + (127 - kMedian) * (v - m) / (127 - m) : v * sc[ch];
    };
    if (nScaled > 0) {
      for (Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && sc[e.status & 15] < 1.0)
          e.b = uint8_t(std::clamp(int(std::lround(bent(e.status & 15, e.b))), 1, 127));
      std::fprintf(stderr, "velocities: %d hot channel%s scaled to median %.0f\n", nScaled, nScaled == 1 ? "" : "s", kMedian);
    }
  } else if (med > kMedian && kMedian > 0) {
    const double k = kMedian / med;
    for (Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) e.b = uint8_t(std::clamp(int(std::lround(e.b * k)), 1, 127));
    std::fprintf(stderr, "velocities: median %d, scaled by %.2f (%.1f dB)\n", med, k, 33.3 * std::log10(k));
  }
  // First pass: which parts there are, and how many notes each holds at once.
  // The song's key, for what is tuned to it. The file's key signature says
  // it; a file without one (or with the empty C major that many carry
  // whatever their key): the key whose scale fits the notes best, each
  // pitch class by how long it sounds (Krumhansl's profiles).
  {
    double hist[12] = {};
    std::map<int, double> onAt;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (ch == 9) continue;
      if (kind == 0x90 && e.b > 0) onAt[ch * 128 + e.a] = e.t;
      else if (kind == 0x80 || kind == 0x90) {
        auto it = onAt.find(ch * 128 + e.a);
        if (it != onAt.end()) { hist[e.a % 12] += std::min(e.t - it->second, 2.0); onAt.erase(it); }
      }
    }
    static const double maj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
    static const double min[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
    double best = -1e9, second = -1e9, total = 0;
    int bt = 0;
    bool bm = false;
    for (double h : hist) total += h;
    for (int t = 0; t < 12 && total > 0; ++t)
      for (int m = 0; m < 2; ++m) {
        double sxy = 0, sx = 0, sy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; ++i) {
          const double x = hist[(t + i) % 12], y = m ? min[i] : maj[i];
          sxy += x * y; sx += x; sy += y; sxx += x * x; syy += y * y;
        }
        const double r = (12 * sxy - sx * sy) / std::sqrt(std::max((12 * sxx - sx * sx) * (12 * syy - sy * sy), 1e-30));
        if (r > best) { second = best; best = r; bt = t; bm = m; }
        else second = std::max(second, r);
      }
    if (total > 0) { song.notesTonic = bt; song.notesMinor = bm; song.notesFit = best; song.notesLead = best - second; }
    if (!song.keySigned || (song.tonic == 0 && !song.minor)) { song.tonic = bt; song.minor = bm; }
    SongClock::get().tonic = song.tonic;
    SongClock::get().minor = song.minor;
  }
  // Which snare the drummer plays. The usual file: sticks. A file whose band
  // has a piano and an upright bass (General MIDI programs 1 .. 4, and 33 or
  // the fretless 36, with notes on them) is a jazz group: the brushed snare. A file that selects a
  // Brush kit gets the brushes whatever its band. A big band that shouts (a brass section, a tenth or more of its notes
  // at velocity 100 or over) gets sticks: under eight brass the brushes were not heard, and the band had no drummer. So does one
  // written a part to a horn: four horns' channels or more (56 .. 71), where three or more strike together, by the same rule.
  ScopedJazzBandFile scopedJazz(false, false);
  if (med > kMedian && kMedian > 0) tellShouts();
  {
    int pr[16] = {}, brass = 0, loud = 0;
    bool piano = false, upright = false, drums = false, other = false;
    std::vector<Event*> horns;  // (the single horns' notes, by time)
    std::set<int> hornParts;
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && ch != 9) {
        piano |= pr[ch] <= 3;
        upright |= pr[ch] == 32 || pr[ch] == 35;  // (acoustic; fretless too: what a sequenced upright is often set to)
        other |= pr[ch] > 3 && pr[ch] != 32 && pr[ch] != 35;
        if (pr[ch] == 61) ++brass, loud += e.shout;
        else if (pr[ch] >= 56 && pr[ch] <= 71) horns.push_back(&e), hornParts.insert(ch);
        else e.shout = false;
      } else if (kind == 0x90 && e.b > 0) {
        drums = true;
      }
    }
    jazzBand = piano && upright;
    shouts = loud >= 4 && 10 * loud >= brass;
    std::vector<Event*> up;
    if (hornParts.size() >= 4) {
      int tutti = 0, high = 0;
      for (size_t a = 0, z; a < horns.size(); a = z) {
        std::set<int> who, up3;
        for (z = a; z < horns.size() && horns[z]->t - horns[a]->t < 0.03; ++z) {
          who.insert(horns[z]->status & 15);
          if (horns[z]->shout) up3.insert(horns[z]->status & 15);
        }
        if (who.size() < 3) continue;
        ++tutti;
        if (up3.size() < 3) continue;
        ++high;
        up.insert(up.end(), horns.begin() + long(a), horns.begin() + long(z));
      }
      if (high >= 4 && 10 * high >= tutti) {
        hornsShout = !shouts;
        shouts = true;
      } else {
        up.clear();
      }
    }
    for (Event* e : horns) e->shout = false;
    for (Event* e : up) e->shout = true;
    gJazzTrio = jazzBand && drums && !other;  // (the piano, the upright bass and the drums alone: PJ_TRIO_BASS_DB)
    // Is it pop (src/popmode.h; PopDrums.md 8a)? Then a piano and an upright or fretless bass somewhere
    // in the band do not make it a jazz group.
    {
      PopInput in;
      int prg[16] = {}, kits[128] = {};
      bool has[16] = {};
      uint64_t t0 = ~uint64_t(0), t1 = 0;
      long thirds = 0, straight = 0, weak = 0, time = 0;
      std::map<uint64_t, int> kickBeats;  // bar -> the beats with a bass drum
      // Beat by beat: a beat with a stroke on its half is in sixteenths, straight or shuffled (a drum machine's 54 .. 72 %), however
      // near its off strokes come to a triplet's (PJ_POP_SHUFFLE16=0: as triplets, as before 2026-12-30).
      struct BeatHats { bool half = false; int shuffled = 0, weak = 0, thirds = 0, straight = 0; };
      std::map<uint64_t, BeatHats> beatHats;
      const uint64_t div = uint64_t(std::max(song.div, 1));
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) prg[ch] = e.a & 127;
        if (kind != 0x90 || e.b == 0) continue;
        if (ch != 9) {
          ++in.notes[prg[ch] & 127];
          has[ch] = true;
          continue;
        }
        ++in.drums[e.a & 127];
        ++kits[prg[9] & 127];
        t0 = std::min(t0, e.tick);
        t1 = std::max(t1, e.tick);
        const double pos = double(e.tick % div) / div;  // within the quarter
        auto near = [&](double x) { return std::fabs(pos - x) < 0.035; };
        if (e.a == 42 || e.a == 44 || e.a == 46 || e.a == 51 || e.a == 53 || e.a == 59) {
          ++time;
          BeatHats& h = beatHats[e.tick / div];
          h.half |= near(0.5);
          h.shuffled += (pos > 0.215 && pos < 0.365) || (pos > 0.715 && pos < 0.865);
          h.weak += near(0.25) || near(0.75);
          if (near(1.0 / 3) || near(2.0 / 3)) ++h.thirds;
          else if (near(0.25) || near(0.5) || near(0.75)) ++h.straight;
        }
        if ((e.a == 35 || e.a == 36) && (pos < 0.06 || pos > 0.94)) {
          const uint64_t beat = (e.tick + div / 16) / div;
          kickBeats[beat / 4] |= 1 << int(beat % 4);
        }
      }
      static const bool kShuffle16 = knob("PJ_POP_SHUFFLE16", 1) > 0;
      for (const auto& [b, h] : beatHats) {
        const bool sixteenths = kShuffle16 && h.half && h.shuffled > 0;
        weak += sixteenths ? h.shuffled : h.weak;
        straight += h.straight + (sixteenths ? h.thirds : 0);
        thirds += sixteenths ? 0 : h.thirds;
      }
      for (int ch = 0; ch < 16; ++ch) in.parts += ch != 9 && has[ch];
      in.kit = int(std::max_element(kits, kits + 128) - kits);
      in.beats = t1 > t0 ? double(t1 - t0) / div : 0;
      in.swung = thirds + straight > 0 ? double(thirds) / (thirds + straight) : 0;
      in.sixteenths = time > 0 ? double(weak) / time : 0;
      long four = 0;
      for (const auto& [bar, beats] : kickBeats) four += beats == 15;
      in.fourFloor = kickBeats.empty() ? 0 : double(four) / kickBeats.size();
      const PopVerdict pop = popVerdict(in);
      popPiece() = pop.pop;
      if (pop.beat || pop.pop)
        std::fprintf(stderr, "  (the director: %s (score %d%s%s)%s)\n", pop.pop ? "pop" : "not pop", pop.score, pop.why.empty() ? "" : ": ",
                     pop.why.c_str(), pop.pop && jazzBand ? "; its piano and upright bass are not a jazz group" : "");
      if (pop.pop) jazzBand = false;
    }
    // (PJ_JAZZ_UPRIGHT=0: GM 36 stays the fretless in a jazz group; tools/gmcompare.py measures each program as itself
    // so: its key files have a piano's notes in them, and the fretless's row was the double bass's)
    jazzBandFile() = jazzBand;
    jazzTrioFile() = gJazzTrio && jazzBand;
    gJazzUpright = jazzBand && knob("PJ_JAZZ_UPRIGHT", 1) > 0;
  }
  planDrums(play);  // (src/playdrums.cc)
  planDirection(play);  // (src/playdirect.cc)
  planSwing(play);  // (src/playswing.cc)
  planJazz(play);  // (src/playjazz.cc)
  planTiming(play);  // (src/playtiming.cc)
  planColours(play);  // (src/playcolours.cc)
  // (The keys above were sent early by their players' leads: from here to the end of the play the
  // players are built and render with that so. ScopedNoteLeads at this scope, not in the block
  // above: the ensembles are only made further down, and a guard that ends there leaves every
  // player built as if live (the slap basses' pops then land a hook late, 2026-12-21).)
  ScopedNoteLeads noteLeadsGuard(true);
  if (!planParts(play)) return 1;  // (src/playparts.cc)
  planHands(play);  // (src/playhands.cc)
  buildEnsembles(play);  // (src/playensembles.cc)
  placeParts(play);  // (src/playplaces.cc)
  planMotors(play);  // (src/playmotors.cc)
  // Second pass: play.
  std::fill(prog, prog + 16, 0);
  noteOwner.clear();
  std::map<int, int> heldKey;  // channel * 128 + key -> the key the part plays
  // (a part that counts its keys, Ensemble::countsKeys: the file's notes on one key struck again
  // before their off, beyond the first; each off goes to the part, the key's owner kept for the
  // next. Without it the first off took the owner away and the last note's off was dropped: two
  // overlapping D5s in Bach's trumpet, the second's off lost, held the key down for good and the
  // G5 after it did not speak.)
  std::map<int, int> extraOns;
  double chVol[16], chExpr[16];
  bool chArm[16] = {};  // (CC 2 taken as an instrument's own level: the accordion's arm; the lines leave it be)
  std::fill(chVol, chVol + 16, 100 / 127.0);
  std::fill(chExpr, chExpr + 16, 1.0);
  BendRanges bendRange;  // (the file's wheel ranges; none: each instrument's own, as before)
  double wheelNow[16] = {};  // (each channel's wheel, -1 .. 1)
  // The channel's wheel to its parts' lips: in the instrument's unit (a brass section's is General MIDI's;
  // an instrument whose wheel is not a bend in cents keeps its own, and no fine tuning), the file's range
  // and fine tuning in it.
  auto sendWheel = [&](int ch) {
    const double b = wheelNow[ch];
    for (auto& [id, p] : parts)
      if (id / 128 == ch) {
        double x = b;
        if ((bendRange.cents[ch] >= 0 || bendRange.fine[ch] != 0) && (p.ens->size() > 0 || choirInstrument(*p.inst))) {  // (a choir's singers are its section's)
          const double unit = brassSectionInstrument(*p.inst) || choirInstrument(*p.inst) ? 200.0 : p.ens->player(0).bendCents();
          if (unit > 0) x = bendRange.wheel(ch, b, bendRange.cents[ch] >= 0 ? bendRange.cents[ch] : unit) / unit;
        }
        p.ens->all(&Performer::setLipRoll, x);
      }
  };
  // The file's faders, wheels and mod wheels as lines without steps (src/controlline.h; PJ_CONTROL_LINES 0: each point held
  // until the next, as before 2026-12-25). The levels in dB of the square law; the wheel in its own unit.
  static const bool kLinesOn = knob("PJ_CONTROL_LINES", 1) > 0;
  ControlLines lines;
  auto& [volLine, exprLine, wheelLine, modLine, pressLine, armLine, cutLine, resLine] = lines;
  bool exprSwell[16] = {};  // (the expression taken by an organ's swell or feet: not the fader's)
  bool exprBlown[16] = {}, armSeen[16] = {};  // (a brass section's breath moved by it too; a breath controller begun)
  if (kLinesOn) controlLines(song, &lines);
  double lineNow = 0, modNow[16] = {}, swellNow[16], pressNow[16] = {}, armNow[16], cutNow[16], resNow[16];
  std::fill(swellNow, swellNow + 16, -1.0);
  std::fill(armNow, armNow + 16, -1.0);
  std::fill(cutNow, cutNow + 16, 64.0);
  std::fill(resNow, resNow + 16, 64.0);
  const auto volAt = [&](int ch) { return kLinesOn && !volLine[ch].empty() ? volLine[ch].at(lineNow) : chVol[ch]; };
  const auto exprAt = [&](int ch) { return kLinesOn && !exprLine[ch].empty() && !exprSwell[ch] ? exprLine[ch].at(lineNow) : chExpr[ch]; };
  // (and the rooms' tails; PJ_PLAY_UNTIL > 0: only the first so many seconds, as for a timing)
  const double until = std::getenv("PJ_PLAY_UNTIL") ? std::atof(std::getenv("PJ_PLAY_UNTIL")) : 0.0;
  // (a file's mod wheel as the vibrato where the instrument has no other use for it, PJ_MODWHEEL, 0:
  // ignored as before; heard on Doug McKenzie's trios, which ride it on the double bass, and kept,
  // 2026-12-03; its sound controllers, CC 71-74, on the synthesizers, PJ_SOUNDCTL, 0: ignored as before)
  static const bool kModWheel = knob("PJ_MODWHEEL", 1) != 0, kSoundCtl = knob("PJ_SOUNDCTL", 1) != 0;
  // (a Tonewheel's part hears the controllers of every channel it plays; its Rotary only a channel written for one)
  const auto partHears = [&](int ch, int id, const Part& p) {
    return id / 128 == ch || (ch != 9 && std::strcmp(p.inst->family, "tonewheel") == 0 && isTonewheel(forProgram(prog[ch])));
  };
  // The mod wheel: the harmonica's hand tremolo; the Tonewheel's Rotary (fast from 64); the timpani's roll;
  // the electric piano's Leslies (fast from 64); shakuhachi tamane/koro-koro, sax growl/flutter, flute flutter
  // (PJ_WIND_CC1_FLUTTER=1, OrchestraReview Saxophones #4 / Shakuhachi; 0 restores prior dispatch).
  const auto sendMod = [&](int ch, double w) {
    for (auto& [id, p] : parts) {
      static const bool kWindCC1 = knob("PJ_WIND_CC1_FLUTTER", 1) > 0;
      const bool windFlutter = kWindCC1 && (std::strcmp(p.inst->name, "shakuhachi") == 0 ||
                                            std::strcmp(p.inst->family, "sax") == 0 ||
                                            std::strcmp(p.inst->name, "flute") == 0 ||
                                            std::strcmp(p.inst->name, "piccolo") == 0);
      if (partHears(ch, id, p) && (harmonicaInstrument(*p.inst) || std::strcmp(p.inst->name, "timpani") == 0 ||
                           std::strcmp(p.inst->name, "electric-piano-1") == 0 ||
                           std::strcmp(p.inst->name, "electric-piano-reed") == 0 ||
                           std::strcmp(p.inst->name, "electric-piano-2") == 0 ||
                           std::strcmp(p.inst->name, "fretless-bass") == 0 || std::strncmp(p.inst->name, "vibraphone", 10) == 0 ||
                           (std::strcmp(p.inst->family, "tonewheel") == 0 && fileTonewheel(prog[ch])) || windFlutter))
        p.ens->all(&Performer::setFlutter, w);
      else if (partHears(ch, id, p) && kModWheel && std::strcmp(p.inst->family, "tonewheel") != 0)
        p.ens->all(&Performer::setModWheel, w);  // (the rest: the vibrato, as General MIDI's)
    }
  };
  // An organ's swell pedal, a Tonewheel's expression pedal (not a plan's: its own swell wins, but the file's where it plays one).
  // The reed organ's feet: expression 127 treads as the keys ask, less eases them, at 0 to the softest pressure the reeds speak at
  // (300 Pa), as a player's feet on a harmonium with Expression; PJ_HARMONIUM_CC11 0: the mixer's fader, as before 2026-12-03.
  // The brass section: its players' breath.
  static const bool kHarmCC11 = knob("PJ_HARMONIUM_CC11", 1) > 0;
  const auto sendSwell = [&](int ch, double x) {
    for (auto& [id, p] : parts)
      if (partHears(ch, id, p) && (std::strcmp(p.inst->family, "organ") == 0 || std::strcmp(p.inst->family, "tonewheel") == 0)) {
        if (!p.plan && !(p.hplan && !p.hplan->exprChannels.count(ch))) p.ens->all(&Performer::setBreath, x - 0.5);
        if (p.plan && p.organExpr.count(ch))
          if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) op->setFileSwell(x);
      } else if (id / 128 == ch && brassSectionInstrument(*p.inst)) {
        p.ens->brassExpression(x);  // (a swell moves its players' breath too)
      } else if (kHarmCC11 && partHears(ch, id, p) && harmoniumInstrument(*p.inst)) {
        // (PJ_HARMONIUM_CC11 2: taken from the velocity's exponent, soft keys at the reeds' floor halfway down, as before)
        static const bool kLess = knob("PJ_HARMONIUM_CC11", 1) >= 2;
        if (kLess) p.ens->all(&Performer::setBreath, x - 1);
        else
          for (int q = 0; q < p.ens->size(); ++q)
            if (auto* hp = dynamic_cast<HarmoniumPlayer*>(&p.ens->player(q))) hp->setSwell(x);
      }
  };
  // Channel pressure: the breath (a Clavi: its keys pressed harder). Not a Tonewheel's: it has no aftertouch, and its player took
  // any breath as the file's own expression pedal, the velocity rider off for the rest of the piece (PJ_TONEWHEEL_PRESSURE=1: as
  // before). Where a volume line gives the breath, block by block, the pressure is added to it (pressed): sent over it, it lasted
  // one block, a jolt of 1.3 ms.
  const auto pressed = [&](int ch) { return kLinesOn && !pressLine[ch].empty() ? 0.5 * pressLine[ch].at(lineNow) : 0.0; };
  const auto sendPressure = [&](int ch, double x) {
    static const bool kTwPressure = knob("PJ_TONEWHEEL_PRESSURE", 0) > 0;
    for (auto& [id, p] : parts)
      if (id / 128 == ch && !(kLinesOn && p.breathLed) && (kTwPressure || !isTonewheel(p.inst))) p.ens->all(&Performer::setBreath, 0.5 * x);
  };
  // The breath controller (CC 2): the reed organ's feet, the accordion's arm, the harmonica's breath.
  // (PJ_HARM_CC2 0: more wind over the reed organ's keys', as before)
  const auto sendArm = [&](int ch, double x) {
    static const bool kFeet = knob("PJ_HARM_CC2", 1) > 0;
    for (auto& [id, p] : parts)
      if (!partHears(ch, id, p)) continue;
      else if (!kFeet && harmoniumInstrument(*p.inst)) p.ens->all(&Performer::setBreath, 0.5 * x);
      else
        for (int q = 0; q < p.ens->size(); ++q) chArm[ch] |= p.ens->player(q).breathController(x);
  };
  // A synthesizer's (a drum machine's, a choir's) sound controller, 0 .. 127, between its steps too.
  const auto sendSound = [&](int ch, int cc, double v) {
    for (auto& [id, p] : parts)
      if (id / 128 == ch && p.ens) p.ens->eachPlayer([&](Performer& pf) { pf.soundController(cc, v); });
  };
  const double end = until > 0 ? std::min(until, song.ev.back().t + 3.0) : song.ev.back().t + 3.0;
  // -start_time: the song from there. Everything before it still happens (programs, controllers, the
  // plans' registrations), at once in the first block, but only the notes still sounding then are
  // played; they begin at the start. (The whole piece is planned as usual, so nothing else moves.)
  const double startT = gPlayStart;
  if (startT >= song.ev.back().t) {
    std::fprintf(stderr, "-start_time: the song ends at %d:%04.1f\n", int(song.ev.back().t) / 60, std::fmod(song.ev.back().t, 60.0));
    return 1;
  }
  if (startT > 0) {
    // (of the sustain pedal's moves before the start only the last counts: no flurry of dampers)
    std::map<int, size_t> lastPedal;
    for (size_t i = 0; i < song.ev.size() && song.ev[i].t <= startT; ++i)
      if ((song.ev[i].status & 0xf0) == 0xb0 && song.ev[i].a == 64) {
        const auto it = lastPedal.find(song.ev[i].status & 15);
        if (it != lastPedal.end()) song.ev[it->second].skip = true;
        lastPedal[song.ev[i].status & 15] = i;
      }
    std::map<int, std::vector<size_t>> open;
    for (size_t i = 0; i < song.ev.size() && song.ev[i].t <= startT; ++i) {
      Event& ev = song.ev[i];
      const int kind = ev.status & 0xf0, c = ev.status & 15;
      if (kind != 0x80 && kind != 0x90) continue;
      if (c == 9) {  // (a drum's stroke is over at once)
        ev.skip = true;
        continue;
      }
      auto& o = open[c * 128 + ev.a];
      if (kind == 0x90 && ev.b > 0) {
        o.push_back(i);
      } else if (!o.empty()) {
        song.ev[o.front()].skip = true;
        ev.skip = true;
        o.erase(o.begin());
      }
    }
    std::fprintf(stderr, "  starting at %d:%04.1f\n", int(startT) / 60, std::fmod(startT, 60.0));
  }
  SongClock::get().start = startT;  // (what is printed tells the song's time)
  keysVideoBegin(song.title, song.composer, song.score);
  // The file's ticks as played (PJ_TICKMAP=FILE: "tick seconds" a line, a note-on's beat as rendered, its
  // ahead put back; the score video's playhead follows the director's rubato by it: tools/scorevideo.py).
  if (const char* tm = std::getenv("PJ_TICKMAP"); tm && *tm) {
    if (FILE* f = std::fopen(tm, "w")) {
      std::fprintf(f, "# division %d start %.6f\n", song.div, startT);
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 0x0f) != 9 && !e.skip && !e.dead)
          std::fprintf(f, "%llu %.6f\n", (unsigned long long)e.tick, e.t + e.ahead - startT);
      std::fclose(f);
    }
  }
  PluckingHands::recording = StrikingHands::recording = keysVideoEnabled();
  SlurringBass::recording = keysVideoEnabled();  // (-out_mp4's falling notes: src/keysvideo.h)
  const size_t frames = (size_t(std::max(end - startT, 0.1) * kRate) / kBlock + 1) * kBlock;
  // The song is rendered on its own thread into this buffer; the player (or
  // the file) takes what is ready: playing starts once 10 s are ahead, and
  // waits for 10 s again should the rendering fall behind.
  const bool streaming = outWav == nullptr;
  // (A file rings out: past the 3 s after the last event it is rendered on until half a second of the
  // mix is under -90 dBFS, or under -70 and no longer falling (by under 1 dB in the half second: a
  // circuit's floor, a closed amplifier's bleed of its oscillators), at most PJ_PLAY_RINGOUT s more
  // (20; 0: ends as before). Cut at 3 s, the
  // pads' releases ended at -34 to -57 dB under their notes, a hall's and the crash's tails likewise:
  // review/pads.md 4.)
  static const double kRingOut = knob("PJ_PLAY_RINGOUT", 20);
  const size_t framesMax = streaming || until > 0 ? frames : frames + size_t(std::max(0.0, kRingOut) * kRate) / kBlock * kBlock;
  std::atomic<size_t> total{framesMax};
  std::vector<float> all(2 * framesMax, 0.0f);
  std::atomic<size_t> ready{0};
  // Rendering on the shared pool (PJ_THREADS, default the cores up to 32): one job a part, the
  // heaviest first (the most voices); the synth circuits all in one job, in their order (one
  // board couples them, sample by sample). Each part's voices go on the same pool in turn
  // (Ensemble::block), so one big part no longer holds back the rest on one thread.
  // The band's sounding notes (src/band.h), kept by the loop below between blocks; every part
  // may listen (the fretless bass does; the brass and the reeds, Ensemble::windEar), each told its
  // own channel. A part that tunes by ear marks its notes so (the order of hearing, src/band.h).
  SoundingSet band;
  static const bool kBandLog = std::getenv("PJ_BAND_LOG") != nullptr;
  unsigned bandSeen = ~0u;
  for (auto& [id, p] : parts)
    if (id / 128 != 9) {
      for (int i = 0; i < p.ens->size(); ++i) p.ens->player(i).setBand(&band, id / 128);
      const int ear = Ensemble::windEar(*p.inst);
      if (ear >= 0) p.ens->setBand(&band, id / 128, ear);
    }
  auto byEar = [&](const Part& p) {
    return p.ens->listens() ? 2 : fretlessBassInstrument(*p.inst) || std::strcmp(p.inst->name, "koto") == 0 ? 1 : 0;
  };
  std::vector<std::vector<Part*>> jobs;
  {
    std::vector<Part*> circuits, others;
    for (auto& [id, p] : parts) {
      p.l.resize(kBlock);
      p.r.resize(kBlock);
      (p.inst->circuit() ? circuits : others).push_back(&p);
    }
    std::stable_sort(others.begin(), others.end(), [](Part* a, Part* b) { return a->ens->size() > b->ens->size(); });
    if (!circuits.empty()) jobs.push_back(circuits);
    for (Part* p : others) jobs.push_back({p});
  }
  TaskPool& pool = TaskPool::shared();
  if (verbose) std::fprintf(stderr, "  rendering on %d threads (%zu parts)\n", pool.threads(), jobs.size());
  // A piano's on/off pedal let up (the file's own, or the planned pianist's): how hard the foot
  // lets go, chosen for the music. In a rhythmic piece (half a drum hit a beat or more) a release
  // on the beat goes at full force (0.15 m/s at the dampers: their landing and the rail's knock as
  // loud as they come), off it gentler (0.10); in a calm one gentler still (0.10 on the beat,
  // 0.08 off). Into a quiet passage (no note begun within two beats, 1.5 s at least) or at the
  // end, it is let up carefully (0.035: ~13 dB softer, the landings smeared). Each its own
  // (x 0.85 .. 1.15). A pedal sending the values between keeps the speed its controller shows.
  std::map<std::pair<int, long long>, double> releaseSpeed;  // (channel, t in 0.1 ms) -> m/s
  // (The gentlest releases of the pedal: each channel's last one, whatever the music, and any after
  // which the pianist's own part holds nothing and begins nothing for PJ_PIANO_SILENCE seconds,
  // 1.5, whatever the others play: free to let the foot up calmly, no rhythmic thump. Channel, t
  // in 0.1 ms.)
  std::set<std::pair<int, long long>> gentleUp;
  {
    static const double kSilence = knob("PJ_PIANO_SILENCE", 1.5);
    std::map<int, std::vector<double>> onsOf, offsOf;
    std::map<int, int> open;
    for (const Event& e : song.ev) {
      const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
      if (kind == 0x90 && e.b > 0) {
        onsOf[e.status & 15].push_back(e.t);
        ++open[id];
      } else if ((kind == 0x80 || kind == 0x90) && open[id] > 0) {
        --open[id];
        offsOf[e.status & 15].push_back(e.t);
      }
    }
    for (auto& [c, v] : onsOf) std::sort(v.begin(), v.end());
    for (auto& [c, v] : offsOf) std::sort(v.begin(), v.end());
    std::map<int, bool> pedalIsDown;
    std::map<int, double> lastUp;
    const auto landsAt = [&](int c) { return pedalLands(parts, c); };
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0xb0 || e.a != 64) continue;
      const int c = e.status & 15;
      if (pedalIsDown[c] && e.b < landsAt(c)) {
        lastUp[c] = e.t;
        const std::vector<double>& ons = onsOf[c], &offs = offsOf[c];
        const auto next = std::upper_bound(ons.begin(), ons.end(), e.t);
        // (a note let go with the foot, within 20 ms, is not held on)
        const long held = long(next - ons.begin()) - long(std::upper_bound(offs.begin(), offs.end(), e.t + 0.02) - offs.begin());
        if (held <= 0 && (next == ons.end() || *next >= e.t + kSilence)) gentleUp.insert({c, std::llround(e.t * 1e4)});
      }
      pedalIsDown[c] = e.b >= landsAt(c);
    }
    for (const auto& [c, t] : lastUp) gentleUp.insert({c, std::llround(t * 1e4)});
  }
  {
    std::vector<double> onsets;
    double drumHits = 0;
    bool between[16] = {};
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0x90 && e.b > 0) {
        if (ech == 9) drumHits += 1;
        else onsets.push_back(e.t);
      }
      if (kind == 0xb0 && e.a == 64 && e.b > 15 && e.b < 112) between[ech] = true;
    }
    std::sort(onsets.begin(), onsets.end());
    const double beats = song.ev.empty() ? 0 : (song.tempo.empty() ? song.ev.back().t / 0.5 : [&] {
      const auto& k = song.tempo.back();
      return k.beat + (song.ev.back().t - k.t) / k.len;
    }());
    const bool rhythmic = beats > 0 && drumHits / beats >= 0.5;
    Rng rng(streamSeed(Stream::kFileDraw777));
    int nFull = 0, nGentle = 0, nCareful = 0;
    for (const Event& e : song.ev) {
      const int ech = e.status & 15;
      if ((e.status & 0xf0) != 0xb0 || e.a != 64 || e.b >= 64 || ech == 9 || between[ech]) continue;
      bool piano = false;
      for (auto& [id, p] : parts)
        if (id / 128 == ech && p.ens->size() > 0 && dynamic_cast<PianoPlayer*>(&p.ens->player(0))) piano = true;
      if (!piano) continue;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= e.t) ++k;
      const double qlen = song.tempo.empty() ? 0.5 : song.tempo[k].len;
      const double beat = song.tempo.empty() ? e.t / 0.5 : song.tempo[k].beat + (e.t - song.tempo[k].t) / qlen;
      const bool onBeat = std::fabs(beat - std::round(beat)) < 0.08;
      const auto next = std::upper_bound(onsets.begin(), onsets.end(), e.t + 0.02);
      const bool quiet = next == onsets.end() || *next - e.t > std::max(1.5, 2 * qlen);
      double v;
      if (quiet) v = 0.035, ++nCareful;
      else if (rhythmic && onBeat) v = 0.15, ++nFull;
      else v = (rhythmic || onBeat) ? 0.10 : 0.08, ++nGentle;
      v *= 0.85 + 0.3 * rng.unit();
      releaseSpeed[{ech, std::llround(e.t * 1e4)}] = v;
    }
    if (nFull + nGentle + nCareful)
      std::fprintf(stderr, "  the piano's pedal let up: %d at full force, %d gently, %d carefully (%s)\n", nFull, nGentle, nCareful,
                   rhythmic ? "a rhythmic piece" : "a calm piece");
  }
  const float masterGain = float(fastPow(10.0, gPlayVolumeDb / 20));
  float mixPeak = 0;  // (the mix's highest sample, and how many the output's limit had to bend)
  size_t kneeSamples = 0;
  // (played live: the automatic volume ramp-down at the limit; autoLevel the -volume value it has come to, dB)
  static const bool kAutoVol = knob("PJ_AUTO_VOLUME", 1) > 0;
  static const float kAutoRamp = float(1 - std::exp(-1 / (std::max(1.0, knob("PJ_AUTO_VOLUME_MS", 30)) * 1e-3 * kRate)));
  float autoG = 1, autoTarget = 1;
  int autoLevel = int(std::floor(gPlayVolumeDb)) + 1;
  int autoSaid = autoLevel;
  size_t autoSaidAt = 0;
  // The lead voice (General MIDI "Lead 6 (voice)"): a jazz singer on puhuja's voice, who reads the
  // whole part now, with the director's accents and phrase ends and when the other parts' notes
  // begin, and sings it in syllables (src/jazzsinger.h). PJ_SINGER=0: the choir's few singers.
  if (knob("PJ_SINGER", 1) > 0) africanChoirScan(song, parts, startT);  // (an African choir's manner, by the sung lines together: src/sing_african.h)
  if (knob("PJ_SINGER", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->name, "voice-lead") != 0) continue;
      std::vector<SungNote> notes;
      int partTrack = -1;  // (the track its notes are on: who sings it, as a score says)
      std::vector<double> others;
      std::vector<HeardNote> heard;         // the other parts' notes, for the singer's tuning
      std::map<int, size_t> heardOpen;      // channel x 128 + key -> its note
      std::map<int, size_t> open;  // key -> its note
      double singerKeySum = 0;  // the other lead singers' notes
      int singerKeyN = 0;
      int pg[16] = {};
      // (the part's pitch wheel, in cents: the file's range, else General MIDI's two semitones; PJ_SINGER_BEND)
      static const bool kBend = knob("PJ_SINGER_BEND", 1) > 0;
      std::vector<std::pair<double, float>> bends;
      BendRanges bendRanges;
      double singerWheel = 0;
      // (a lyric taken by a note: a later note with the same one, the director's ornament made of a written note,
      // sings on in it as a melisma instead of saying the syllable again; notes beginning with it share it, a harmony)
      int lyricTaken = -1;
      double lyricTakenT = 0;
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ech] = e.a;
        const bool fineMoved = bendRanges.see(e);
        if (kBend && (kind == 0xe0 || fineMoved) && ech * 128 + pg[ech] == id) {
          const double range = bendRanges.cents[ech] >= 0 ? bendRanges.cents[ech] : 200.0;
          if (kind == 0xe0) singerWheel = ((e.b << 7 | e.a) - 8192) / 8192.0;
          const float c = float(bendRanges.wheel(ech, singerWheel, range));
          if (!bends.empty() || c != 0) bends.push_back({std::max(0.0, e.t - startT), c});
        }
        if (kind != 0x80 && kind != 0x90) continue;
        const bool on = kind == 0x90 && e.b > 0;
        if (ech * 128 + pg[ech] != id) {
          if (on && ech != 9 && !e.skip) others.push_back(e.t - startT);
          if (ech != 9) {
            auto ho = heardOpen.find(ech * 128 + e.a);
            if (ho != heardOpen.end()) {
              heard[ho->second].off = e.t - startT;
              heardOpen.erase(ho);
            }
            auto hp = parts.find(ech * 128 + pg[ech]);
            const int fam = hp == parts.end() ? kBandNone : bandFamily(hp->second.inst->family, hp->second.inst->name);
            if (on && !e.skip && hp != parts.end() && std::strcmp(hp->second.inst->name, "voice-lead") == 0) { singerKeySum += e.a; ++singerKeyN; }
            if (on && !e.skip && fam != kBandNone && !hp->second.singer && std::strcmp(hp->second.inst->name, "voice-lead") != 0) {
              HeardNote h;
              h.on = e.t - startT;
              h.off = h.on + 0.25;
              h.ch = ech; h.pitch = e.a; h.vel = e.b; h.fam = fam;
              heardOpen[ech * 128 + e.a] = heard.size();
              heard.push_back(h);
            }
          }
          continue;
        }
        auto o = open.find(e.a);
        if (o != open.end()) {
          notes[o->second].off = e.t - startT;
          open.erase(o);
        }
        if (!on || e.skip) continue;
        SungNote s;
        s.on = e.t - startT;
        s.off = s.on + 0.25;
        s.key = e.a;
        s.vel = e.b;
        if (e.lyric >= 0 && !(e.lyric == lyricTaken && e.t - lyricTakenT > 1e-3)) {
          s.lyric = song.lyrics[size_t(e.lyric)].text;
          s.lent = song.lyrics[size_t(e.lyric)].lent;
          if (e.lyric != lyricTaken) lyricTaken = e.lyric, lyricTakenT = e.t;
        }
        {  // (where in the bar: the weighted syllables)
          const long bar = song.barTicks ? song.barTicks : 4L * song.div;
          const long tk = long(e.tick);
          s.beat = tk % bar == 0 ? 1.0f : (bar % (2 * song.div) == 0 && tk % (bar / 2) == 0) ? 0.75f : tk % song.div == 0 ? 0.5f : 0.2f;
          s.inBar = float(tk % bar) / song.div;
          for (const auto& tp : song.tempo)  // (the tempo there: where the singer breathes in, a beat before the bar)
            if (tp.t <= e.t || s.beatLen == 0) s.beatLen = float(tp.len);
        }
        if ((dir.acts || dir.self || dir.vib) && e.cue >= 0) {
          s.accent = dir.cues[e.cue].v[kCueAccent];
          s.phraseEnd = dir.cues[e.cue].v[kCuePhraseEnd] > 0.5f && dir.cues[e.cue].v[kCueOnly] < 0.5f;  // (the singer's ends: the reading's)
          // (the drama, the hairpins and the vibrato are the director's for the singer too)
          const float* cv = dir.cues[e.cue].v;
          s.cued = true;
          s.level = cv[kCueLevel]; s.levelEnd = cv[kCueLevelEnd];
          s.swell = cv[kCueSwell]; s.swellPeak = cv[kCueSwellPeak];
          s.vibDepth = cv[kCueVibDepth]; s.vibDelay = cv[kCueVibDelay]; s.vibRate = cv[kCueVibRate];
        }
        // (a hairpin through the note, from the score (src/musicxml.cc): the mark it reaches by the note's end, for the
        // singer's dynamics (JazzSinger, sung()); the director's level held through it, no swell of its own)
        if (auto hp = song.hairpinEnd.find({e.track, e.tick}); hp != song.hairpinEnd.end()) s.velEnd = hp->second, s.swell = 0, s.levelEnd = s.level;
        open[e.a] = notes.size();
        notes.push_back(s);
        partTrack = e.track;
      }
      if (notes.empty()) continue;
      p.singer.reset(new JazzSinger());
      // (its transposition: -reinstrument's TO:N, else PJ_SINGER_SHIFT, else the singer's own choice)
      {
        std::string voice;
        int shift = reinstrumentShift(id % 128, &voice);
        if (shift == kNoShift && std::getenv("PJ_SINGER_SHIFT")) shift = std::atoi(std::getenv("PJ_SINGER_SHIFT"));
        if (shift != kNoShift) p.singer->setShift(shift);
        if (voice.empty() && std::getenv("PJ_SINGER_VOICE")) voice = std::getenv("PJ_SINGER_VOICE");
        // (a score's word on who sings: its voice; a man's part in the treble clef an octave under the written notes,
        // the singer choosing among the men's voices when none is named; PJ_MXL_VOICE=0: the range alone)
        if (auto h = song.voiceHint.find(partTrack); h != song.voiceHint.end() && knob("PJ_MXL_VOICE", 1) > 0) {
          if (voice.empty() && !h->second.voice.empty()) voice = h->second.voice;
          if (shift == kNoShift && h->second.octaveDown) {
            p.singer->setShift(-12);
            if (voice.empty()) voice = "baritone";
          }
        }
        if (!voice.empty() && !p.singer->setVoice(voice)) std::fprintf(stderr, "  (no voice %s: the singer chooses)\n", voice.c_str());
      }
      // (the singer's place in the band: a part written for a bass instrument; a solo line above it, which is
      // another singer, or an instrument that plays a note at a time, an octave or more higher on average)
      {
        bool bassPart = false, soloAbove = false;
        for (const char* nm : kGm[id % 128]) bassPart = bassPart || (nm && std::strstr(nm, "bass"));
        double mine = 0;
        for (const SungNote& s : notes) mine += s.key;
        mine /= notes.size();
        if (singerKeyN > 0 && singerKeySum / singerKeyN >= mine + 7) soloAbove = true;
        struct Line { int n = 0, chord = 0; double sum = 0, lastOn = -1e9, lastOff = -1e9; };
        std::map<int, Line> line;
        for (const HeardNote& h : heard) {
          Line& l = line[h.ch];
          if (h.on < l.lastOn + 0.03 || h.on < l.lastOff - 0.08) ++l.chord;
          ++l.n; l.sum += h.pitch; l.lastOn = h.on; l.lastOff = std::max(l.lastOff, h.off);
        }
        for (const auto& [ch, l] : line)
          if (l.n >= 12 && l.chord < 0.2 * l.n && l.sum / l.n >= mine + 12) soloAbove = true;
        p.singer->setBassPlace(bassPart, soloAbove);
      }
      {
        int k = 0;
        for (auto& [id2, p2] : parts) {
          if (id2 == id) break;
          if (id2 / 128 != 9 && std::strcmp(p2.inst->name, "voice-lead") == 0) ++k;
        }
        p.singer->setSinger(k);
      }
      p.singer->setBend(bendPoints(bends, notes));
      // (a score's song with its words: sung in the score's style, the director's reading of it, a Romantic one when it
      // has none; operatic composers/titles select the opera school under PJ_SINGER_OPERA=1; PJ_SINGER_STYLE still chooses)
      JazzSinger::Style singStyle = JazzSinger::kAuto;
      const std::string aboutStr = path + " " + song.title + " " + song.names;
      if (song.score && !std::getenv("PJ_SINGER_STYLE") && std::any_of(notes.begin(), notes.end(), [](const SungNote& s) { return !s.lyric.empty(); })) {
        singStyle = dir.style == Direction::kBaroque ? JazzSinger::kBaroque : dir.style == Direction::kClassical ? JazzSinger::kClassical : JazzSinger::kRomantic;
        if (singStyle == JazzSinger::kRomantic && knob("PJ_SINGER_OPERA", 1) > 0) {
          std::string lo;
          lo.reserve(aboutStr.size());
          for (char c : aboutStr) lo += std::isalpha((unsigned char)c) ? char(std::tolower((unsigned char)c)) : ' ';
          lo = " " + lo + " ";
          for (const char* w : {"verdi", "puccini", "rossini", "bellini", "donizetti", "bizet", "wagner",
                                "mascagni", "leoncavallo", "gounod", "ponchielli", "giordano",
                                "tosca", "boheme", "traviata", "rigoletto", "carmen", "aida", "turandot", "butterfly"})
            if (lo.find(std::string(" ") + w + " ") != std::string::npos) { singStyle = JazzSinger::kOpera; break; }
        }
      }
      // (a Latin American manner by the piece's name: src/sing_latam.h; a yodel by it without the folders, where a
      // collection's "yodel" would make one of every song in it)
      p.singer->setAbout(aboutStr, path.substr(path.rfind('/') + 1) + " " + song.title + " " + song.names);
      // (how many lead singers the piece has, for a gospel choir's lead and response: src/sing_soul.h)
      soulSingers() = int(std::count_if(parts.begin(), parts.end(), [](const auto& q) { return q.first / 128 != 9 && std::strcmp(q.second.inst->name, "voice-lead") == 0; }));
      p.singer->setManner(africanChoirManner(id, &notes));  // (its share of an African choir's manner: src/sing_african.h)
      // (singers of several parts keep one clock, the first part's: JazzSinger::shareClock. PJ_SINGER_SHARED_CLOCK=0: each its own)
      static const bool kSharedClock = knob("PJ_SINGER_SHARED_CLOCK", 1) > 0;
      if (kSharedClock)
        for (auto& [id2, p2] : parts)
          if (id2 != id && p2.singer && p2.singer.get() != p.singer.get()) { p.singer->shareClock(p2.singer.get()); break; }
      p.singer->setScore(notes, others, heard, singStyle);
      JazzSinger* js = p.singer.get();
      // (one singer at the centre; two a tenth of the stage either side; more spread a little wider)
      int nLead = 0, kLead = 0;
      for (auto& [id2, p2] : parts)
        if (id2 / 128 != 9 && std::strcmp(p2.inst->name, "voice-lead") == 0) {
          if (id2 == id) kLead = nLead;
          ++nLead;
        }
      p.singerSide = nLead < 2 ? 0.0f : float(-0.1 * (nLead - 1) + 0.2 * kLead);
      js->setEnsemble(nLead);
      // The part's chords (research/solo_or_section.md, "Winds and choir"): the lead keeps its one voice, the top
      // of the notes begun together; each lower note of a chord goes to a harmony singer, one a line (the second
      // highest to the first, ...), up to PJ_SINGER_HARMONY (3; 0: the top only, as before) singers. Each sings
      // its line at the lead's transposition and the written interval under the lead's sung note, in the voice
      // that holds it best, the lead's syllables and play on the notes begun with the lead (JazzSinger::follow),
      // tuned by ear against the lead's notes and the band, and stands at the lead's microphone
      // PJ_SINGER_HARMONY_DB (-3) under it, each further line 1.5 dB less.
      std::vector<JazzSinger*> harm;
      std::vector<float> harmGain;
      {
        static const int kHarm = std::clamp(int(knob("PJ_SINGER_HARMONY", 3)), 0, 8);
        static const double kHarmDb = knob("PJ_SINGER_HARMONY_DB", -3);
        std::vector<SungNote> sorted;
        for (const SungNote& s : notes)
          if (s.off > s.on) sorted.push_back(s);
        std::stable_sort(sorted.begin(), sorted.end(), [](const SungNote& a, const SungNote& b) { return a.on < b.on; });
        // (the lead's sung notes, for the interval under each)
        const std::vector<SungNote>& leadSung = js->sung();
        std::vector<std::vector<SungNote>> lines(static_cast<size_t>(kHarm));
        size_t li = 0;
        for (size_t a = 0; a < sorted.size() && kHarm > 0;) {
          size_t b = a + 1;
          while (b < sorted.size() && sorted[b].on - sorted[a].on < 0.02) ++b;
          if (b - a >= 2) {
            std::vector<SungNote> g(sorted.begin() + long(a), sorted.begin() + long(b));
            std::stable_sort(g.begin(), g.end(), [](const SungNote& x, const SungNote& y) { return x.key > y.key; });
            while (li < leadSung.size() && leadSung[li].on < g[0].on - 0.02) ++li;
            // (the lead's note here as sung, moved by its octaves; written: the chord's top)
            const int leadKey = li < leadSung.size() && std::fabs(leadSung[li].on - g[0].on) < 0.02 ? leadSung[li].key - js->transposed() : g[0].key;
            int r = 0, last = g[0].key;
            for (size_t q = 1; q < g.size() && r < kHarm; ++q) {
              if (g[q].key == last) continue;  // (a unison doubled: one singer)
              last = g[q].key;
              SungNote h = g[q];
              h.key = leadKey - (g[0].key - g[q].key);
              lines[size_t(r++)].push_back(h);
            }
          }
          a = b;
        }
        std::vector<HeardNote> heardH = heard;
        for (const SungNote& s : leadSung) {
          HeardNote h;
          h.on = s.on; h.off = s.off; h.ch = id / 128; h.pitch = s.key - js->transposed(); h.vel = s.vel; h.fam = kBandChoir; h.voice = true;
          heardH.push_back(h);
        }
        for (int r = 0; r < kHarm; ++r) {
          if (lines[size_t(r)].empty()) continue;
          auto h = std::make_unique<JazzSinger>();
          h->setShift(js->transposed());
          h->setBassPlace(false, false);
          h->setSinger(128 + 8 * (kLead % 16) + r);
          h->follow(js);
          h->setBend(bendPoints(bends, notes));
          h->setScore(lines[size_t(r)], others, heardH, singStyle);
          if (!h->hasScore()) continue;
          harm.push_back(h.get());
          harmGain.push_back(float(std::pow(10.0, (kHarmDb - 1.5 * r) / 20)));
          say(stderr, "  (channel %d: harmony %d sung by a %s, %d notes)\n", id / 128 + 1, r + 1, h->voiceName(), int(lines[size_t(r)].size()));
          p.harmony.push_back(std::move(h));
        }
      }
      // (intimacy by our own means: the singer in the hall everyone shares, with a microphone close
      // to the voice blended in, PJ_SINGER_NEAR_DB: its direct and early sound that much over what
      // the hall's main microphones have of it, the reverberation as it was)
      bool choirSec = false;
      if (auto h = song.voiceHint.find(partTrack); h != song.voiceHint.end()) choirSec = h->second.choirSection;
      const int secN = choirSec ? std::max(1, int(knob("PJ_CHOIR_SECTION_N", 4))) : 1;
      if (secN > 1 && harm.empty()) {
        const std::vector<SungNote>& leadSung = js->sung();
        for (int r = 1; r < secN; ++r) {
          std::vector<SungNote> secNotes = notes;
          Rng rPitch(streamSeed(Stream::kChoirSectionScatter, id, r));
          Rng rOnset(streamSeed(Stream::kChoirSectionOnset, id, r));
          const double pitchOffC = rPitch.sym() * 6.0;  // +-6 c spread between singers
          const double onsetOffS = rOnset.unit() * 0.080;  // 0..80 ms onset scatter
          for (SungNote& sn : secNotes) {
            sn.cents += float(pitchOffC);
            sn.on += onsetOffS;
            if (sn.off > sn.on + 0.04) sn.off = std::max(sn.on + 0.04, sn.off + onsetOffS * 0.5);
          }
          auto h = std::make_unique<JazzSinger>();
          h->setShift(js->transposed());
          h->setBassPlace(false, false);
          h->setSinger(1000 + (id / 128) * 16 + r);
          h->follow(js);
          h->setBend(bendPoints(bends, notes));
          h->setScore(secNotes, others, heard, singStyle);
          if (!h->hasScore()) continue;
          harm.push_back(h.get());
          harmGain.push_back(1.0f);
          p.harmony.push_back(std::move(h));
        }
        (void)leadSung;
      }
      const float secScale = harm.empty() || secN <= 1 ? 1.0f : float(1.0 / std::sqrt(double(1 + harm.size())));
      if (harm.empty())
        p.ens->setLeadFeed([js](float* out, int n) { js->render(out, n); }, p.singerSide, float(std::pow(10.0, (knob("PJ_SINGER_NEAR_DB", 6) + knob("PJ_LATAM_NEAR", 1) * js->latam().m.nearDb) / 20)),
                           [js](double* down, double* side) { return js->pose(down, side); },
                           JazzSinger::chestOn() ? std::function<const float*()>([js] { return js->chestBlock(); }) : std::function<const float*()>());
      else {
        // (the chests of all who sing here, summed as their voices are: JazzSinger::chestBlock)
        auto chest = std::make_shared<std::vector<float>>();
        p.ens->setLeadFeed(
            [js, harm, harmGain, secScale, chest, buf = std::vector<float>()](float* out, int n) mutable {
              js->render(out, n);
              if (secScale != 1.0f) for (int i = 0; i < n; ++i) out[i] *= secScale;
              const bool withChest = JazzSinger::chestOn();
              if (withChest) {
                chest->assign(size_t(n), 0.0f);
                if (const float* c = js->chestBlock())
                  for (int i = 0; i < n; ++i) (*chest)[size_t(i)] += secScale * c[i];
              }
              buf.resize(size_t(n));
              for (size_t r = 0; r < harm.size(); ++r) {
                harm[r]->render(buf.data(), n);
                const float g = harmGain[r] * secScale;
                for (int i = 0; i < n; ++i) out[i] += g * buf[size_t(i)];
                if (const float* c = withChest ? harm[r]->chestBlock() : nullptr)
                  for (int i = 0; i < n; ++i) (*chest)[size_t(i)] += g * c[i];
              }
            },
            p.singerSide, float(std::pow(10.0, (knob("PJ_SINGER_NEAR_DB", 6) + knob("PJ_LATAM_NEAR", 1) * js->latam().m.nearDb) / 20)),
            [js](double* down, double* side) { return js->pose(down, side); },
            JazzSinger::chestOn() ? std::function<const float*()>([chest] { return chest->empty() ? nullptr : chest->data(); }) : std::function<const float*()>());
      }
      if (secN > 1)
        say(stderr, "  (channel %d: choir section (%d %ss)%s%s, moved %+d semitones%s; %d of its %d notes outside the voice's range %s; it begins: %s)\n",
            id / 128 + 1, int(1 + harm.size()), js->voiceName(), js->singsWords() ? " in its words, " : "", js->singsWords() ? js->language() : "",
            js->transposed(), js->shiftAsked() ? " as asked" : "", js->outside(), int(notes.size()), js->range().c_str(),
            js->weighted().substr(0, tarabTextCut(js->weighted(), std::min<size_t>(js->weighted().find('\n'), 90))).c_str());
      else
        say(stderr, "  (channel %d: the lead voice sung by a %s%s%s%s, moved %+d semitones%s; %d of its %d notes outside the voice's range %s; it begins: %s)\n",
          id / 128 + 1, js->voiceName(), js->singsBass() ? " as a plucked bass" : "", js->singsWords() ? " in its words, " : "", js->singsWords() ? js->language() : "",
          js->transposed(), js->shiftAsked() ? " as asked" : "", js->outside(), int(notes.size()), js->range().c_str(),
          js->weighted().substr(0, tarabTextCut(js->weighted(), std::min<size_t>(js->weighted().find('\n'), 90))).c_str());  // (cut between letters, not inside one: src/sing_tarab.h)
      if (js->latam().on())  // (src/sing_latam.h)
        say(stderr, "  (channel %d: the singer's manner: %s, by %s; %+.1f dB and %.2f of the dynamics' range, the microphone %+.0f dB nearer; %s)\n", id / 128 + 1,
            js->latam().m.name, js->latam().why.c_str(), js->latam().m.levelDb, js->latam().m.range, js->latam().m.nearDb, js->latam().said.c_str());
    }
  // A choir's singers turned into the room, each on their own (Ensemble::projectChoir): after the lead singer has taken a seat
  // among them (setLeadFeed), which has its own turn, ring and chest and is passed over. Before it, since every seat turns
  // (2026-12-24), the lead's seat had a choir singer's beam and the room kept that: no turn, no ring upwards, no chest.
  if (static const double kProject = knob("PJ_LEAD_PROJECT", 1.0); kProject > 0)
    for (auto& [id, p] : parts)
      if (const int n = id / 128 == 9 ? 0 : p.ens->projectChoir(uint32_t(id)); n > 0)
        std::fprintf(stderr, "  (%s %d: the choir's %d singers turned into the room by their phrases, each on their own)\n", p.inst->name, id / 128 + 1, n);
  if (kMoveLog)  // (PJ_MOVE_LOG=1: how each part's players stand in the room)
    for (auto& [id, p] : parts)
      p.ens->eachEnsemble([&, id = id](Ensemble& e) {
        for (int q = 0; q < e.size(); ++q) {
          Tube& m = e.model(q);
          std::fprintf(stderr, "  move %d %s: %d/%d %s fs %.0f parts %d beams %d axes %d goes %d room %d\n", id % 128, p.inst->name, q, e.size(), m.instrument().name, m.fs(), m.parts(),
                       m.beamBands(), m.dipoleAxes() != nullptr, m.wentTo() != nullptr, e.mainRoom() != nullptr);
        }
      });
  // Two lead singers' vibratos find each other on some of the notes they hold together (JazzSinger::meet,
  // VibratoWheel.md 7).
  {
    std::vector<JazzSinger*> leads;
    for (auto& [id, p] : parts)
    {
      if (p.singer) leads.push_back(p.singer.get());
      for (auto& h : p.harmony) leads.push_back(h.get());  // (a harmony singer's with the lead's: held together)
    }
    // (the singers hear each other: the balance, the roles, the tuning from the lowest voice up: JazzSinger::together)
    if (const int tunedNow = JazzSinger::together(leads)) say(stderr, "  (%zu singers hear each other: %d notes tuned to the voices under them)\n", leads.size(), tunedNow);
    int met = 0;
    for (size_t a = 0; a < leads.size(); ++a)
      for (size_t b = a + 1; b < leads.size(); ++b) met += JazzSinger::meet(*leads[a], *leads[b], streamSeed(Stream::kLeadsMeet, uint32_t(a), uint32_t(b)));
    if (met) say(stderr, "  (the lead singers' vibratos meet on %d of the notes they hold together)\n", met);
    // (a quartet's vibrato eased on the notes it holds together: JazzSinger::blend)
    if (const int eased = JazzSinger::blend(leads)) say(stderr, "  (%zu singers in harmony: the vibrato eased on %d notes they hold together, the top voice's least)\n", leads.size(), eased);
  }
  // The band's own noise on its stage (src/bandlife.h): bluegrass.
  struct LifeSeat { std::unique_ptr<BandPerson> who; std::unique_ptr<Calibration> cal; std::unique_ptr<Ensemble> ens; std::vector<float> l, r; };
  std::vector<LifeSeat> life;
  const double kLife = knob("PJ_BAND_LIFE", 1);
  if (bluegrass && kLife > 0 && !song.tempo.empty() && song.div > 0) {
    std::vector<LifeNote> ln;
    int pg[16] = {}, vol[16];
    std::fill(vol, vol + 16, 100);
    double lastBeat = 0;
    auto beatOf = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    auto timeOf = [&](double b) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    for (const Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
      if ((e.status & 0xf0) == 0xb0 && e.a == 7) vol[ch] = e.b;
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      const double b = e.tick > 0 ? double(e.tick) / song.div : beatOf(e.t);
      ln.push_back({e.t, b, ch, e.a, pg[ch], float(e.b * vol[ch])});
      lastBeat = std::max(lastBeat, b);
    }
    std::vector<double> bt;
    for (int b = 0; b <= int(lastBeat) + 8; ++b) bt.push_back(timeOf(b));
    std::vector<double> bars;  // where each bar begins, the file's changes of meter followed
    {
      std::vector<std::pair<uint64_t, long>> mt = song.meters;
      std::stable_sort(mt.begin(), mt.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
      size_t k = 0;
      double len = 4;
      for (double b = 0; b <= lastBeat + 1e-6; b += len) {
        while (k < mt.size() && double(mt[k].first) / song.div <= b + 1e-6) len = std::max(0.25, double(mt[k++].second) / song.div);
        bars.push_back(b);
      }
      bars.push_back(bars.back() + len);
    }
    const LifePlan lp = planBandLife(ln, bt, bars, tuneFrom >= 0 ? tuneFrom : 0, freePlan);
    if (!lp.summary.empty()) std::fprintf(stderr, "  (the band on its stage: %s)\n", lp.summary.c_str());
    if (!lp.ev.empty()) {
      static const double kPlace[4] = {-0.9, 0.9, -0.3, 0.4};  // (m across the stage)
      const Instrument* stand = findInstrument("woodblock");
      for (int w = 0; stand && w < 4; ++w) {
        LifeSeat q;
        q.who.reset(new BandPerson(w, lp.ev, kRate, startT));
        q.cal.reset(new Calibration());
        q.ens.reset(new Ensemble({{stand, q.cal.get(), kPlace[w]}}, false, room));
        BandPerson* bp = q.who.get();
        q.ens->setFeed(0, [bp](float* out, int n) { bp->render(out, n); });
        q.l.assign(kBlock, 0.0f);
        q.r.assign(kBlock, 0.0f);
        life.push_back(std::move(q));
      }
    }
  }
  // Pads and synth strings give their low end to a bass sounding under them, as an arranger or a mixer has them: where a bass part
  // (GM 33-40, the contrabass, the bass lead) has a note under the lowest key held, and in its rests shorter than a bar. In an
  // exposed place the whole of it is there again within about a second. PJ_PAD_UNDER=0: always the whole, as before.
  std::vector<std::pair<double, double>> bassUnder[16];
  if (static const double kUnder = knob("PJ_PAD_UNDER", 1); kUnder > 0) {
    struct Sound { double t, end; int key; };
    std::vector<Sound> pads[16], bass;
    int prog[16] = {};
    std::map<int, Sound> open;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.skip) continue;
      const int pg = prog[ch], id = ch * 128 + e.a;
      if (auto it = open.find(id); it != open.end()) {
        it->second.end = e.t;
        const bool low = (pg >= 32 && pg <= 39) || pg == 43 || pg == 87;
        (low ? bass : pads[ch]).push_back(it->second);
        open.erase(it);
      }
      const bool low = (pg >= 32 && pg <= 39) || pg == 43 || pg == 87;
      const bool held = pg == 50 || pg == 51 || pg == 88 || pg == 89 || pg == 90 || pg == 95;
      if (kind == 0x90 && e.b > 0 && (low || held)) open[id] = {e.t, e.t, e.a};
    }
    const double quarter = song.tempo.empty() ? 0.5 : song.tempo[song.tempo.size() / 2].len;
    const double bar = quarter * (song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0);
    std::sort(bass.begin(), bass.end(), [](const Sound& a, const Sound& b) { return a.t < b.t; });
    for (int ch = 0; ch < 16; ++ch) {
      if (pads[ch].empty()) continue;
      std::sort(pads[ch].begin(), pads[ch].end(), [](const Sound& a, const Sound& b) { return a.t < b.t; });
      double longest = 0;
      for (const Sound& p : pads[ch]) longest = std::max(longest, p.end - p.t);
      size_t from = 0;
      for (const Sound& b : bass) {
        while (from < pads[ch].size() && pads[ch][from].t < b.t - longest) ++from;
        int lowest = 128;
        for (size_t k = from; k < pads[ch].size() && pads[ch][k].t < b.end; ++k)
          if (pads[ch][k].end > b.t) lowest = std::min(lowest, pads[ch][k].key);
        if (lowest == 128 || b.key >= lowest) continue;
        auto& u = bassUnder[ch];
        if (!u.empty() && b.t - u.back().second < bar) u.back().second = std::max(u.back().second, b.end);
        else u.push_back({b.t, b.end});
      }
      if (!bassUnder[ch].empty()) std::fprintf(stderr, "  (channel %d: its low end left to the bass under it, %zu stretches)\n", ch + 1, bassUnder[ch].size());
    }
  }
  // (PJ_LINE_FILE: every line "channel(1..16) seconds level": the parts' levels given by hand, in
  // place of the director's; to measure how a part follows a line, and to draw one)
  bool lineGiven[16] = {};
  if (const char* lf = std::getenv("PJ_LINE_FILE")) {
    if (FILE* f = std::fopen(lf, "r")) {
      int ch;
      double t, lv;
      while (std::fscanf(f, "%d %lf %lf", &ch, &t, &lv) == 3)
        if (ch >= 1 && ch <= 16) {
          if (!lineGiven[ch - 1]) dirLevel[ch - 1].clear();
          lineGiven[ch - 1] = true;
          dirLevel[ch - 1].push_back({t, float(lv)});
        }
      std::fclose(f);
    }
  }
  if (const char* lf = std::getenv("PJ_LINE_SECS"))  // (every level in force, by the second)
    if (FILE* f = std::fopen(lf, "w")) {
      for (int ch = 0; ch < 16; ++ch)
        for (const auto& [t, lv] : dirLevel[ch]) std::fprintf(f, "%d %.3f %.4f\n", ch + 1, t, lv);
      std::fclose(f);
    }
  auto renderSong = [&]() {
    std::vector<float> l(kBlock), r(kBlock);
    size_t next = 0, tk = 0, ahead = 0;
    int heldAll = 0;
    double lastOn = -1e9;
    std::map<int, int> heldNote;  // channel * 128 + key -> times down (not the drums)
    size_t dirAt[16] = {};       // where each channel's level curve is
    size_t ownAt[16] = {};       // ... and its players' own long-note shapes
    int lineKey[16];             // (the volume lines: the last key struck on each channel)
    std::fill(lineKey, lineKey + 16, -1);
    const size_t winBlocks = size_t(0.5 * kRate) / kBlock;
    size_t winAt = 0;
    double winE = 0, lastWinE = -1;
    bool rungOut = false;
    double shoutLift = 0;  // (0 .. 1: how far the drummer has leaned in)
    std::vector<std::pair<double, double>> hornShouts;  // (s: where single horns shout together)
    if (drumsGain != 1) {
      int prog[16] = {};
      std::map<int, double> open;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
        if (kind == 0xc0) prog[ch] = e.a;
        if (kind == 0x90 && e.b > 0 && e.shout && prog[ch] != 61) open[id] = e.t;
        else if (kind == 0x80 || (kind == 0x90 && e.b == 0))
          if (auto o = open.find(id); o != open.end()) {
            if (!hornShouts.empty() && o->second < hornShouts.back().second + 0.1) hornShouts.back().second = std::max(hornShouts.back().second, e.t);
            else hornShouts.push_back({o->second, e.t});
            open.erase(o);
          }
      }
    }
    for (size_t n = 0; n < framesMax; n += kBlock) {
      if (n >= frames && rungOut) {
        total.store(n, std::memory_order_release);
        break;
      }
      const double now = (n + kBlock) / double(kRate) + startT;
      lineNow = now;
      {  // the beat, for those who keep time with it
        while (tk + 1 < song.tempo.size() && song.tempo[tk + 1].t <= now) ++tk;
        SongClock& c = SongClock::get();
        c.valid = !song.tempo.empty();
        c.now = now;
        c.playing = true;
        if (c.valid) {
          c.beatLen = song.tempo[tk].len;
          c.beat = song.tempo[tk].beat + (now - song.tempo[tk].t) / song.tempo[tk].len;
        }
        // The band's silences: what sounds now, what was last begun, what comes next.
        while (ahead < song.ev.size() && (song.ev[ahead].t < now || (song.ev[ahead].status & 0xf0) != 0x90 || song.ev[ahead].b == 0)) ++ahead;
        const double toNext = ahead < song.ev.size() ? song.ev[ahead].t - now : 1e9;
        c.pause = heldAll <= 0 && now - lastOn > 2 * c.beatLen && toNext > c.beatLen;
      }
      // The director's level for each part, block by block (as a file's own expression would
      // come: the breath, the bow's speed); the organs keep their plans' own.
      // (and the winds' and strings' players' own long-note shapes added: ownLevel)
      for (auto& [id, p] : parts) {
          const int ch = id / 128;
          p.breathLed = false;
          const bool lvOn = (dir.acts || dir.self || dir.lines || lineGiven[ch]) && !dirLevel[ch].empty(), ownOn = !ownLevel[ch].empty();
          if (chArm[ch]) {  // (CC 2 the arm itself: the file's line, as played; no director's on top)
            p.dirGain = 1;
            continue;
          }
          // (The ride's rise is taken at once, its fall through the body: a player gives a sforzando's or an accent's
          // air or bite with the attack itself, the tongue's release, the bow's catch, and lets it go through the body.
          // A rise through the same lag as a fall (PJ_LINE_BODY, 50 ms) reached the breath's peak 40-60 ms after the
          // note had begun, the flute's 20 ms; PJ_LINE_RISE (0.01 s) the rise's own. Sforzando.md, step 2.)
          static const double kRise = knob("PJ_LINE_RISE", 0.01);
          const auto rideK = [](bool up, double dt, double body) {
            return 1 - std::exp(-2 * dt / std::max(1e-3, up ? std::min(body, kRise) : body));
          };
          if (dir.rideLined[ch] && holdsTone(*p.inst) && !p.plan && !p.hplan && !brassSectionInstrument(*p.inst)) {
            // (the file's own ride, a fader until now: its slow part in the breath or the bow as well, the fader's
            // own gain unchanged: only the colour is new; about 100, the usual)
            static const double kBody = knob("PJ_LINE_BODY", 0.05);
            // (a bowed part plays the ride itself (BowPlayer::setLevelRide, PJ_BOW_RIDE): its keys at the ridden level, its bow
            // following it through a held note, its own change of level given back; the fader as it was. Not the breath's
            // small share below: that left a pianissimo bowed as a forte, turned down)
            static const bool kBowRide = knob("PJ_BOW_RIDE", 0.6) > 0;
            const std::string nm = p.inst->name;
            if (kBowRide && (bowedBass(*p.inst) || nm == "strings" || nm == "slow-strings" || nm == "tremolo-strings" || nm == "pizzicato-strings")) {
              const double dt = double(kBlock) / kRate, want = std::clamp(40 * std::log10(std::max(0.02, exprAt(ch) * 127 / 100.0)), -40.0, 6.0) / 20;
              if (p.lineA < -1e8) p.lineA = p.lineB = want;
              const double k = rideK(want > p.lineA, dt, kBody);
              p.lineA += k * (want - p.lineA);
              p.lineB += k * (p.lineA - p.lineB);
              // (the bow's support at piano, as a wind's: under the usual level the bow plays PJ_BOW_SUPPORT (0.85) of
              // the ride's fall, its own change of level given back by the model's gain (BowPlayer::setLevelRide):
              // "it could also be needed for strings to have more support" (the owner, 2026-12-14))
              static const double kBowSupport = knob("PJ_BOW_SUPPORT", 0.85);
              p.ens->all(&Performer::setLevelRide, 20 * (p.lineB < 0 ? kBowSupport * p.lineB : p.lineB));
              p.ens->all(&Performer::setBreath, pressed(ch)), p.breathLed = true;
              p.dirGain = 1;
              continue;
            }
            const double dt = double(kBlock) / kRate, want = 0.5 + std::clamp(40 * std::log10(std::max(0.02, exprAt(ch) * 127 / 100.0)) / 20, -0.4, 0.3);
            if (p.lineA < -1e8) p.lineA = p.lineB = want;
            const double k = rideK(want > p.lineA, dt, kBody);
            p.lineA += k * (want - p.lineA);
            p.lineB += k * (p.lineA - p.lineB);
            // (A player's support at piano: under the middle the breath follows the ride's fall by PJ_LINE_SUPPORT (0.6)
            // of it, the gain giving the rest, the level as the fader's. The whole fall in the breath played the file's
            // piano (CC 11 at 47: the breath's floor) starved, "low on air" (the owner, 2026-12-14, Beethoven's First,
            // II, its sforzandi falling there at once).)
            // (The flutes' less, PJ_LINE_SUPPORT_FLUTE (0.85): an edge tone's jet, a duct's, a rim's; with 0.6 the
            // flute alone went 1.2 dB louder at the same ride, its gain not giving back all its breath's level, and
            // heard: "it feels like flute is getting a lot more volume" (the owner, 2026-12-14); the piccolo's
            // sforzando is jet speed, not volume (Sforzando.md).)
            // (The reeds' more, single and double (clarinets, saxophones, oboes, bassoons), PJ_LINE_SUPPORT_REED (0.5):
            // the owner, 2026-12-14.)
            static const double kSupport = knob("PJ_LINE_SUPPORT", 0.6), kSupportFlute = knob("PJ_LINE_SUPPORT_FLUTE", 0.85),
                                kSupportReed = knob("PJ_LINE_SUPPORT_REED", 0.5);
            const Kind fk = p.inst->kind;
            const bool reed = fk == Kind::kDoubleReed || fk == Kind::kReed;
            const double sup = fk == Kind::kFlute || fk == Kind::kDuct || fk == Kind::kEndBlown ? kSupportFlute : reed ? kSupportReed : kSupport;
            const double lvB = p.lineB < 0.5 ? 0.5 + sup * (p.lineB - 0.5) : p.lineB;
            const LineMeans m = lineMeans(*p.inst, lvB, lineKey[ch]);
            if (synthHolds(*p.inst))  // (its filter by the whole ride: src/lead.cc, PJ_RIDE_CUT)
              p.ens->all(&Performer::setLevelRide, std::clamp(40 * std::log10(std::max(0.02, exprAt(ch) * 127 / 100.0)), -40.0, 6.0));
            static const double kDb = knob("PJ_LINE_UNITDB", 20);
            p.ens->all(&Performer::setBreath, m.breath + pressed(ch)), p.breathLed = true;
            const double g = m.gainDb - kDb * (lvB - 0.5);
            p.lineGain += (g - p.lineGain) * (p.lineGain < -1e8 ? 1 : 1 - std::exp(-dt / 0.012));
            p.dirGain = float(fastPow(10.0, p.lineGain / 20));
            continue;
          }
          if (ch == 9 || p.plan || p.hplan || (!lvOn && !ownOn)) continue;
          double lv = 0.5;
          if (lvOn) {
            static const double kLead = linesOn() ? knob("PJ_LINE_BODY", 0.05) : 0.0;
            const double at = now + (dir.lined[ch] || lineGiven[ch] ? kLead : 0.0);
            const auto& c = dirLevel[ch];
            size_t& k = dirAt[ch];
            while (k + 1 < c.size() && c[k + 1].first <= at) ++k;
            lv = c[k].second;
            if (k + 1 < c.size() && at > c[k].first)
              lv += (c[k + 1].second - lv) * (at - c[k].first) / std::max(1e-9, c[k + 1].first - c[k].first);
          }
          double own = 0;
          if (ownOn) {
            const auto& c = ownLevel[ch];
            size_t& k = ownAt[ch];
            while (k + 1 < c.size() && c[k + 1].first <= now) ++k;
            double d = now < c[0].first ? 0.0 : c[k].second;
            if (now >= c[0].first && k + 1 < c.size() && now > c[k].first)
              d += (c[k + 1].second - d) * (now - c[k].first) / std::max(1e-9, c[k + 1].first - c[k].first);
            own = d;
          }
          if (linesOn() && (dir.lined[ch] || lineGiven[ch]) && holdsTone(*p.inst)) {
            // The volume line through a body: the level cannot jump (a critically damped lag, PJ_LINE_BODY
            // s, led by as much: it arrives on time), then the instrument's own means.
            static const double kBody = knob("PJ_LINE_BODY", 0.05);
            // (a floating part's hairpins deeper: PJ_HAIRPIN_DEPTH x the line's swing at the full share)
            static const double kHairDepth = knob("PJ_HAIRPIN_DEPTH", 1.5);
            const double deep = 1 + (kHairDepth - 1) * p.hairpinShare;
            const double dt = double(kBlock) / kRate, want = 0.5 + deep * (lv - 0.5) + own;
            if (p.lineA < -1e8) p.lineA = p.lineB = want;
            const double k = 1 - std::exp(-2 * dt / std::max(1e-3, kBody));
            p.lineA += k * (want - p.lineA);
            p.lineB += k * (p.lineA - p.lineB);
            const LineMeans m = lineMeans(*p.inst, p.lineB, lineKey[ch]);
            p.ens->all(&Performer::setBreath, m.breath + pressed(ch)), p.breathLed = true;
            p.lineGain += (m.gainDb - p.lineGain) * (p.lineGain < -1e8 ? 1 : 1 - std::exp(-dt / 0.012));
            // (an accent is an attack: it dies on the line inside the note)
            p.lineAcc *= std::exp(-dt / 0.15);
            p.lineAccNow += (1 - std::exp(-dt / 0.008)) * (p.lineAcc - p.lineAccNow);
            p.dirGain = float(fastPow(10.0, (p.lineGain + p.lineAccNow) / 20));
            continue;
          }
          // (the player's own shape moves the breath a little, PJ_OWN_BREATH 0.4 of it: a reed's or a
          // brass player's level follows the breath strongly; the rest is heard as its loudness)
          static const double kOwnBreath = knob("PJ_OWN_BREATH", 0.4);
          // (not a clavi's: its breath is the fingers' pressing, which bends its strings)
          if (std::strncmp(p.inst->name, "clavi", 5) != 0)
            p.ens->all(&Performer::setBreath, windBreathShare(p.inst->name) * (lv - 0.5 + kOwnBreath * own) + pressed(ch)), p.breathLed = true;
          lv += own;
          // (A wind's breath moves its level only a little (the flute: ~4 dB over its whole
          // range, the tone changing more); the director's dynamics and its note-by-note speech
          // are heard as the player's loudness too: PJ_DIRECTOR_WINDDB (16) dB per unit of level.)
          static const double kWindDb = knob("PJ_DIRECTOR_WINDDB", 16);
          const Instrument& wi = *p.inst;
          if ((wi.kind == Kind::kFlute || wi.kind == Kind::kDuct || wi.kind == Kind::kEndBlown || wi.reed() || wi.lip()) &&
              std::strcmp(wi.family, "bagpipe") != 0)
            // (the horn turns its bell with the dynamics, src/hornplayer.cc: ~20 dB per unit of
            // level by itself, measured pp .. ff 16 dB; no gain on top, or its line doubles)
            p.dirGain = std::strcmp(wi.name, "horn") == 0 && knob("PJ_BELLTURN", 1) > 0 ? 1.0f : float(fastPow(10.0, kWindDb * (lv - 0.5) / 20));
        }
      // A Tonewheel's planned Rotary nudges: in the middle of a long note, where no event comes, so
      // by the clock (their ticks turned to seconds by the tempo map).
      for (auto& [id, p] : parts) {
        if (!p.hplan) continue;
          while (p.boostNext < p.hplan->rotaryBoost.size()) {
            const double b = double(p.hplan->rotaryBoost[p.boostNext].first) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            const double at = song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
            if (at > now) break;
            if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotaryBoost(p.hplan->rotaryBoost[p.boostNext].second);
            ++p.boostNext;
          }
          while (p.thinNext < p.hplan->thin.size()) {  // (a trill's thinned registration, by the clock)
            const double b = double(p.hplan->thin[p.thinNext].first) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            const double at = song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
            if (at > now) break;
            if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setThin(p.hplan->thin[p.thinNext].second);
            ++p.thinNext;
          }
          // (the tick's time by the tempo map)
          auto when = [&](long tick) {
            const double b = double(tick) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
          };
          auto* hpl = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0));
          // The re-registrations (inside a held final chord too, no event to carry them).
          while (p.regNext < p.hplan->upperChanges.size() && when(p.hplan->upperChanges[p.regNext].first) <= now) {
            if (hpl)
              hpl->setUpper(p.hplan->upperChanges[p.regNext].second, p.hplan->lowerExtra, p.hplan->clarity,
                            p.regNext < p.hplan->upperInstant.size() && p.hplan->upperInstant[p.regNext], p.hplan->lowerShape);
            ++p.regNext;
          }
          // The run switch.
          while (p.runNext < p.hplan->run.size() && when(p.hplan->run[p.runNext].first) <= now) {
            if (hpl) hpl->setRun(p.hplan->run[p.runNext].second);
            ++p.runNext;
          }
          // The expression pedal's planned shape: linear between its points (1 before the first).
          if (hpl && !p.hplan->swell.empty()) {
            const auto& sw = p.hplan->swell;
            while (p.swellNext < sw.size() && when(sw[p.swellNext].first) <= now) ++p.swellNext;
            double f = 1;
            if (p.swellNext >= sw.size()) f = sw.back().second;
            else if (p.swellNext > 0) {
              const double a = when(sw[p.swellNext - 1].first), b = when(sw[p.swellNext].first);
              const double x = b > a ? (now - a) / (b - a) : 1;
              f = sw[p.swellNext - 1].second + (sw[p.swellNext].second - sw[p.swellNext - 1].second) * std::clamp(x, 0.0, 1.0);
            }
            hpl->setExprShape(f);
          }
          // Notes let go early (the percussion re-armed for the next).
          for (size_t r = 0; r < p.hrel.size();) {
            if (when(p.hrel[r].first) > now) { ++r; continue; }
            auto k = p.tonewheelDiv.find(p.hrel[r].second);
            if (k != p.tonewheelDiv.end()) {
              if (hpl) hpl->noteOffManual(k->second, p.hrel[r].second & 127);
              p.tonewheelDiv.erase(k);
            }
            p.hrel.erase(p.hrel.begin() + r);
          }
          // The glissandos' keys.
          while (p.hxNext < p.hx.size() && when(std::get<0>(p.hx[p.hxNext])) <= now) {
            const auto& [tk, on, key, vel, div] = p.hx[p.hxNext];
            if (hpl) {
              CompassScope compassScope(&p.ens->compass());
              if (on) hpl->noteOnManual(div, key, vel), p.ens->keyed_ = true;  // (its leak and hum from here on: src/instrument.h silentBeforeKey)
              else hpl->noteOffManual(div, key);
            }
            ++p.hxNext;
          }
          // (... and its speed changes by the clock too: a flick ends inside a held chord, with no
          // event to carry it)
          while (p.rotaryNext < p.hplan->rotary.size()) {
            const double b = double(p.hplan->rotary[p.rotaryNext].first) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            const double at = song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
            if (at > now) break;
            if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(p.hplan->rotary[p.rotaryNext].second ? 2 : 1);
            ++p.rotaryNext;
          }
      }
      // The wheels and mod wheels where their lines are now (before the block's notes: a bend set for a note is there with it).
      if (kLinesOn)
        for (int ch = 0; ch < 16; ++ch) {
          if (!wheelLine[ch].empty())
            if (const double w = wheelLine[ch].at(now); w != wheelNow[ch]) wheelNow[ch] = w, sendWheel(ch);
          if (!modLine[ch].empty())
            if (const double w = modLine[ch].at(now); w != modNow[ch]) modNow[ch] = w, sendMod(ch, w);
          if ((exprSwell[ch] || exprBlown[ch]) && !exprLine[ch].empty())
            if (const double x = exprLine[ch].at(now); x != swellNow[ch]) swellNow[ch] = x, sendSwell(ch, x);
          if (!pressLine[ch].empty())
            if (const double x = pressLine[ch].at(now); x != pressNow[ch]) pressNow[ch] = x, sendPressure(ch, x);
          if (armSeen[ch])
            if (const double x = armLine[ch].at(now); x != armNow[ch]) armNow[ch] = x, sendArm(ch, x);
          if (kSoundCtl && !cutLine[ch].empty())
            if (const double x = cutLine[ch].at(now); x != cutNow[ch]) cutNow[ch] = x, sendSound(ch, 74, x);
          if (kSoundCtl && !resLine[ch].empty())
            if (const double x = resLine[ch].at(now); x != resNow[ch]) resNow[ch] = x, sendSound(ch, 71, x);
        }
      for (; next < song.ev.size() && song.ev[next].t < now; ++next) {
        const Event& e = song.ev[next];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        // A Tonewheel's planned Rotary: its speed changes from their tick on.
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.rotaryNext < p.hplan->rotary.size() && p.hplan->rotary[p.rotaryNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(p.hplan->rotary[p.rotaryNext].second ? 2 : 1);
              ++p.rotaryNext;
            }
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.percNext < p.hplan->percussion.size() && p.hplan->percussion[p.percNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setPercussion(p.hplan->percussion[p.percNext].second);
              ++p.percNext;
            }
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.lvibNext < p.hplan->lowerVib.size() && p.hplan->lowerVib[p.lvibNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setLowerVibrato(p.hplan->lowerVib[p.lvibNext].second);
              ++p.lvibNext;
            }
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.regNext < p.hplan->upperChanges.size() && p.hplan->upperChanges[p.regNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0)))
                hp->setUpper(p.hplan->upperChanges[p.regNext].second, p.hplan->lowerExtra, p.hplan->clarity,
                             p.regNext < p.hplan->upperInstant.size() && p.hplan->upperInstant[p.regNext], p.hplan->lowerShape);
              ++p.regNext;
            }
        // An organ's plan: its registrations and manuals from their bar on (before a note at the same tick).
        for (auto& [id, p] : parts)
          if (p.plan)
            while (p.planNext < p.plan->changes.size() && p.plan->changes[p.planNext].tick <= long(e.tick)) {
              const OrganPlanChange& c = p.plan->changes[p.planNext++];
              if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) {
                // (PJ_ORGAN_TREM: the tremulants drawn with every registration of the plan: sw, pos or both;
                // the plan itself draws none)
                static const std::string kTrem = std::getenv("PJ_ORGAN_TREM") ? std::getenv("PJ_ORGAN_TREM") : "";
                std::string reg = c.registration;
                if (kTrem == "sw" || kTrem == "both" || kTrem == "1") reg += ",tremsw";
                if (kTrem == "pos" || kTrem == "both") reg += ",trempos";
                op->setRegistration(reg);
                op->setSwellOpening(c.swell);
                keysVideoRegistration(e.t - startT, reg), keysVideoSwell(e.t - startT, c.swell);  // (-out_mp4's console)
              }
              for (auto& [t, d] : c.manuals) p.manualOf[t] = d;
            }
        for (auto& [id, p] : parts)
          while (p.tremNext < p.trem.size() && p.trem[p.tremNext].tick <= long(e.tick)) {
            if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) op->setTremRates(p.trem[p.tremNext].sw, p.trem[p.tremNext].pos);
            ++p.tremNext;
          }
        if (e.skip) continue;
        if (kind == 0x90 && e.b > 0) {
          lastOn = e.t;
          if (ch != 9) SongClock::get().lastOn[e.a & 127] = e.t;
          if (ch != 9) { ++heldNote[ch * 128 + e.a]; ++heldAll; }
        } else if ((kind == 0x80 || kind == 0x90) && ch != 9) {
          auto h = heldNote.find(ch * 128 + e.a);
          if (h != heldNote.end() && h->second > 0) { --h->second; --heldAll; }
        }
        if (kind == 0xc0) prog[ch] = e.a;
        else if (kind == 0x90 && e.b > 0) {
          int pk;
          const int id = partOf(ch, e.a, &pk);
          auto it = parts.find(id);
          if (id < 0 || it == parts.end()) continue;
          {
            auto o = noteOwner.find(ch * 128 + e.a);
            if (o != noteOwner.end() && o->second == id && it->second.ens && it->second.ens->countsKeys()) ++extraOns[ch * 128 + e.a];
            else extraOns.erase(ch * 128 + e.a);
          }
          noteOwner[ch * 128 + e.a] = id;
          // (the file's keys are sounding pitches, and so are the ensemble's: a transposing
          // instrument's `transpose` is between its written notes and these, not added here)
          heldKey[ch * 128 + e.a] = pk;
          lineKey[ch] = pk;
          if (ch != 9)
            band.on(ch, e.a, heldKey[ch * 128 + e.a], e.b, bandFamily(it->second.inst->family, it->second.inst->name), byEar(it->second),
                    std::strcmp(it->second.inst->name, "koto") == 0, pianoKeyCents(*it->second.inst, heldKey[ch * 128 + e.a]), it->second.inst->name);
          if (it->second.plan) {  // (an organ by its plan: the note on its track's division)
            Part& op = it->second;
            const int line = ch * 1000 + e.track;
            const int div = op.manualOf.count(line) ? op.manualOf[line] : 0;
            // (A manual's key beyond its C2..C7 is played octaves in, as every other instrument's.
            // PJ_ORGAN_FOLD 0: silent, as before.)
            static const bool kFold = knob("PJ_ORGAN_FOLD", 1) > 0;
            int key = pk;
            if (kFold && div != 3) {
              while (key < OrganModel::kLo) key += 12;
              while (key > OrganModel::kHi) key -= 12;
            }
            // The Pedal's octave (the owner, 2026-12-04: "raise if needed"): a pedal track written under the
            // Pedal's C2 (BWV 549's spans 24..48) is the 16' stops' sounding pitch, so the whole track is
            // raised an octave, once for the piece; a track that fits stays. A key still over G4 after it
            // plays an octave down (reported). PJ_ORGAN_PEDALUP 0: as before (the keys under C2 silent).
            static const bool kPedalUp = knob("PJ_ORGAN_PEDALUP", 1) > 0;
            int asked = pk;  // (the key as the piece means it: the pedal track's raise is no fold)
            if (kPedalUp && div == 3) {
              auto pu = op.pedalUp.find(line);
              if (pu == op.pedalUp.end()) {
                int lo = 128;
                for (const Event& f : song.ev) {
                  if (f.skip || (f.status & 0xf0) != 0x90 || f.b == 0 || (f.status & 15) != ch || f.track != e.track) continue;
                  int fp = f.a;
                  if (partOf(ch, f.a, &fp) == id) lo = std::min(lo, fp);
                }
                pu = op.pedalUp.emplace(line, lo < OrganModel::kLo ? 12 : 0).first;
                if (pu->second) std::fprintf(stderr, "  organ: the pedal track (channel %d) raised an octave: its lowest key %d under the Pedal's C2\n", ch + 1, lo);
              }
              key += pu->second;
              while (key > OrganModel::kPedalHi && key - 12 >= OrganModel::kLo) key -= 12;
              asked += pu->second;
            }
            if (auto* pl = dynamic_cast<OrganPlayer*>(&op.ens->player(0))) {
              auto old = op.organKey.find(ch * 128 + e.a);
              if (old != op.organKey.end()) pl->noteOffManual(old->second.first, old->second.second);
              // (jyrki-heuristic: what the score has sounding a moment after this key)
              if (const double ahead = organTuningLookAhead(); ahead > 0) {
                bool on[128] = {};
                for (const auto& [k, dk] : op.organKey) on[dk.second & 127] = true;
                on[key & 127] = true;
                for (size_t q = next + 1; q < song.ev.size() && song.ev[q].t <= e.t + ahead; ++q) {
                  const Event& f = song.ev[q];
                  const int fk = f.status & 0xf0, fc = f.status & 15;
                  if (f.skip || (fk != 0x80 && fk != 0x90)) continue;
                  int fp = f.a;
                  if (fc == 9 || partOf(fc, f.a, &fp) != id) continue;
                  on[fp & 127] = fk == 0x90 && f.b > 0;
                }
                int keys[64], nk = 0;
                for (int m = 0; m < 128 && nk < 64; ++m)
                  if (on[m]) keys[nk++] = m;
                pl->lookAhead(keys, nk);
              }
              CompassScope compassScope(&op.ens->compass());
              if (key != asked) compassNote(Compass::kFolded, asked, OrganModel::kLo, div == 3 ? OrganModel::kPedalHi : OrganModel::kHi, key);
              pl->noteOnManual(div, key, e.touch);
              op.organKey[ch * 128 + e.a] = {div, key};
              keysVideoOrganNote(e.t - startT, ch, e.a, key, e.b, e.track, div);
            }
            ++op.played;
            continue;
          }
          if (it->second.hplan) {  // (a Tonewheel by its plan: the note on its division)
            Part& hp = it->second;
            auto d = hp.hplan->division.find({ch * 128 + e.a, long(e.tick)});
            const int div = d != hp.hplan->division.end() ? d->second : TonewheelModel::kUpper;
            if (auto* pl = dynamic_cast<TonewheelPlayer*>(&hp.ens->player(0))) {
              auto old = hp.tonewheelDiv.find(ch * 128 + e.a);
              if (old != hp.tonewheelDiv.end()) pl->noteOffManual(old->second, e.a);
              auto tv = hp.hplan->velocity.find({ch * 128 + e.a, long(e.tick)});  // (a trill's rising touch)
              CompassScope compassScope(&hp.ens->compass());
              pl->noteOnManual(div, e.a, tv != hp.hplan->velocity.end() ? tv->second : e.b);
              keysVideoNoteOn(e.t - startT, ch, e.a, e.a, e.b, e.track, div == TonewheelModel::kPedal ? 1 : div == TonewheelModel::kLower ? 2 : 0, false);
              keysVideoHeldNote(e.t - startT, it->first, e.a, e.a + 256 * (div == TonewheelModel::kPedal ? 2 : div == TonewheelModel::kLower ? 1 : 0), e.b);  // (its console: src/leslietile.cc)
              hp.ens->keyed_ = true;  // (its leak and hum from here on: src/instrument.h silentBeforeKey)
              hp.tonewheelDiv[ch * 128 + e.a] = div;
              auto rl = hp.hplan->release.find({ch * 128 + e.a, long(e.tick)});  // (to be let go early)
              if (rl != hp.hplan->release.end()) hp.hrel.push_back({rl->second, ch * 128 + e.a});
            }
            ++hp.played;
            continue;
          }
          if (it->second.singer) { ++it->second.played; continue; }  // (sung from the part read ahead)
          if (e.cue >= 0 && e.cue < int(dir.cues.size()) && (dir.acts || dir.self || dir.vib || e.cue >= ownCueFrom))
          {
            Cue& dc = dir.cues[e.cue];
            if (fallsTogether(*it->second.inst))  // (its fall at a phrase's end, timed: Ensemble::brassRender, ReedPlayer::render)
              dc.v[kCueFall] = dc.v[kCuePhraseEnd] > 0.5f || dc.v[kCueFall] > 0
                                   ? float(fallTime(song.ev, size_t(&e - song.ev.data()), bendRange.cents[ch] >= 0 ? bendRange.cents[ch] : 200.0,
                                                    brassSectionInstrument(*it->second.inst) && noteLeadsApplied() ? noteLead(*it->second.inst) : 0.0))
                                   : 0.0f;
            dc.v[kCueDoit] = dc.v[kCueFall] < 0 ? float(doitHeight(dc, e.tick, -dc.v[kCueFall])) : 0.0f;
            dc.v[kCueFall] = std::fabs(dc.v[kCueFall]);
            if (brassSectionInstrument(*it->second.inst)) dc.v[kCueSlide] = ripsInto(e.tick) ? 0.15f : 0.0f;
            it->second.ens->direct(dc);
            // (the accent's own level, PJ_LINE_ACCENT dB for a whole one; a slurred note leans by half)
            static const double kAcc = knob("PJ_LINE_ACCENT", 3.0);
            const Cue& c = dir.cues[e.cue];
            it->second.lineAcc = kAcc * std::max(0.0f, c.v[kCueAccent]) * (c.v[kCueJoin] == 1 ? 0.5 : 1.0);
          }
          if (it->second.bplan)  // (the brass section: what the song says about this key)
            if (const BrassHint* bh = it->second.bplan->find(e.a, e.t)) it->second.ens->brassHint(*bh);
          if (!it->second.bowBent.empty() && it->second.ens->size() == 1 && it->second.bowBent.count({e.a, long(e.tick)}))  // (a bowed note the wheel bends)
            if (auto* bp = dynamic_cast<BowPlayer*>(&it->second.ens->player(0))) bp->bentNext();
          if (!it->second.bowHints.empty() && it->second.ens->size() > 0)  // (a bowed part's chord: src/director.h planBowedChords)
            if (auto bh = it->second.bowHints.find({e.a, long(e.tick)}); bh != it->second.bowHints.end())
              if (auto* bp = dynamic_cast<BowPlayer*>(&it->second.ens->player(0))) bp->planNext(bh->second.first, bh->second.second);
          if (!it->second.bowAsked.empty())  // (how to bow it: every player of the part, by the key)
            if (auto ba = it->second.bowAsked.find({e.a, long(e.tick)}); ba != it->second.bowAsked.end())
              it->second.ens->eachPlayer([&](Performer& pf) {
                if (auto* bp = dynamic_cast<BowPlayer*>(&pf)) {
                  const int v = ba->second.first, low = v & 15, high = v >> 4;  // (low 0: the strokes from 16 on, 15 + high, whole)
                  low || !high ? bp->strokeNext(e.a, low, float(high + 1) / 8, ba->second.second) : bp->strokeNext(e.a, 15 + high, 1, ba->second.second);
                }
              });
          if (!it->second.bowSul.empty())  // (one string for a phrase: every player of the part, by the key; src/fingering.h)
            if (auto bs = it->second.bowSul.find({e.a, long(e.tick)}); bs != it->second.bowSul.end())
              it->second.ens->eachPlayer([&](Performer& pf) {
                if (auto* bp = dynamic_cast<BowPlayer*>(&pf)) bp->sulNext(e.a, bs->second.first, bs->second.second);
              });
          if (!it->second.strikes.empty())  // (the grand's strike place for this note: src/pianostrike.h)
            if (auto st = it->second.strikes.find({e.a, long(e.tick)}); st != it->second.strikes.end())
              for (int q = 0; q < it->second.ens->size(); ++q)
                if (auto* pp = dynamic_cast<PianoPlayer*>(&it->second.ens->player(q))) {
                  const auto w = it->second.strikeWhy.find(st->first);
                  pp->strikeNext(st->second, w != it->second.strikeWhy.end() ? w->second : 0);
                }
          if (!it->second.slaps.empty() && it->second.ens->size() > 0 && it->second.slaps.count({e.a, long(e.tick)}))
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->slapNext();
          if (!it->second.bassStrokes.empty() && it->second.ens->size() > 0 && !e.thump)
            if (auto bs = it->second.bassStrokes.find({e.a, long(e.tick)}); bs != it->second.bassStrokes.end())
              if (auto* sb = dynamic_cast<SlurringBass*>(&it->second.ens->player(0))) sb->strokeNext(bs->second);
          if (e.thump && it->second.ens->size() > 0)
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->thumpNext();
          if (e.dead && it->second.ens->size() > 0)
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->deadNext();
          static const bool kHatWritten = knob("PJ_HIHAT_WRITTEN", 1) > 0;
          if (kHatWritten && ch == 9 && (e.a == 42 || e.a == 46) && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HiHatPlayer*>(&it->second.ens->player(0))) hp->writtenNext(e.b);
          if (e.hat >= 0 && ch == 9 && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HiHatPlayer*>(&it->second.ens->player(0))) hp->footNext(e.hat);
          if (e.gather > 0 && it->second.ens->size() > 0)
            if (auto* cp = dynamic_cast<ClapPlayer*>(&it->second.ens->player(0))) cp->gatherNext(e.tight, e.gather);
          if (e.cymRoll && it->second.ens->size() > 0)
            if (auto* cp = dynamic_cast<CymbalPlayer*>(&it->second.ens->player(0))) cp->rollNext();
          if (e.slap != 0 && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HandDrumPlayer*>(&it->second.ens->player(0))) hp->slapNext(e.slap);
          if (e.tight > 0 && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HandDrumPlayer*>(&it->second.ens->player(0))) hp->tightNext(e.tight);
          // (a drum: the stroke that sounds it at the SoundFonts' level: drumkit.h)
          int vel = e.b;
          if (const Part& hp = it->second; hp.hairpinVel > 0 && ch != 9)  // (a floating part: its keys at one velocity, by its share)
            vel = std::clamp(int(std::lround(hp.hairpinVel + (1 - hp.hairpinShare) * (e.b - hp.hairpinVel))), 1, 127);
          else if (e.sfzBite && ch != 9) {
            // (A bowed sforzando under the ride: the key's level is the ride's, the bow's lagging behind it at the note's
            // start (a sforzando's keys at 68 played at ~40, eased in); the stroke bites whatever the level (martele, the
            // bow's own bite: BowPlayer::strike), its level the ride's. Sforzando.md, step 3. PJ_SFZ_BITE 0: as before.)
            static const bool kSfzBite = knob("PJ_SFZ_BITE", 1) > 0;
            if (kSfzBite) it->second.ens->all(&Performer::sforzandoBite, 0.5);
          }
          else if (e.sfzLift > 0 && ch != 9) {
            // (A sforzando, the conductor's (src/sforzando.h), the player's to make: the key struck the lift over the
            // note's own velocity, as far as the instrument's velocity goes (its gain table, or General MIDI's 33.3 dB a
            // decade), the rest a gain on the attack alone; its body the note's own (or lighter, the busy texture's), no
            // bell or swell over it; let go after the conductor's times x the player's: a bow's bite shorter (x
            // PJ_SFZ_BOW, 0.8), brass's air longer (x PJ_SFZ_BRASS, 1.15), a low note slower by its wave's length
            // ((262 Hz / f)^0.25 within 0.8 .. 1.5). PJ_SFZ_LIFT x the lift (1).)
            static const double kLift = knob("PJ_SFZ_LIFT", 1), kBow = knob("PJ_SFZ_BOW", 0.8), kBrass = knob("PJ_SFZ_BRASS", 1.15);
            const Instrument& si = *it->second.inst;
            const int body = e.body > 0 ? std::min<int>(e.body, vel) : vel;
            const double lift = kLift * e.sfzLift;
            // (where the velocity is no gain, a piano's, the table is what is left of General MIDI's curve over its own: no curve to
            // climb. PJ_SFZ_TABLE 1: climbed, every sforzando at 127, as before)
            static const bool kAnyTable = knob("PJ_SFZ_TABLE", 0) > 0;
            const bool table = (kAnyTable || velocityAsGain(si)) && velocityGainDb(si, 127, pk) != velocityGainDb(si, 1, pk);
            int va = body;
            double got = 0;
            if (table) {
              const double g0 = velocityGainDb(si, body, pk);
              while (va < 127 && velocityGainDb(si, va, pk) - g0 < lift) ++va;
              got = velocityGainDb(si, va, pk) - g0;
            } else {
              va = std::clamp(int(std::lround(body * std::pow(10.0, lift / 33.3))), body, 127);
              got = 33.3 * std::log10(double(va) / body);
            }
            bool bow = bowedBass(si);
            for (const char* nm : {"strings", "slow-strings", "tremolo-strings"}) bow |= std::strcmp(si.name, nm) == 0;
            const double f = 440 * std::pow(2.0, (pk - 69) / 12.0), x = (bow ? kBow : si.lip() ? kBrass : 1.0) * std::clamp(std::pow(262 / f, 0.25), 0.8, 1.5);
            // (A part whose note rings away from its stroke (a piano, a harp, timpani, the plucked and struck): the
            // sforzando is the stroke alone, the key at the lift as far as its velocity goes; no gain over the attack
            // falling to a body, which shaped the ringing note's decay as a fader would, and no player can. Its drop is
            // the ringing's own. Sforzando.md, step 5. PJ_SFZ_STROKE 0: the gain and the body as for a held tone.)
            static const bool kStroke = knob("PJ_SFZ_STROKE", 1) > 0;
            const bool sustains = std::strcmp(si.family, "bagpipe") == 0 || std::strcmp(si.family, "organ") == 0 || std::strcmp(si.family, "tonewheel") == 0;
            const bool stroke = kStroke && !holdsTone(si) && !sustains;  // (an organ's, a bagpipe's tone does not ring away)
            static const bool kSfzLog = std::getenv("PJ_SFZ_LOG") != nullptr;
            if (kSfzLog) std::fprintf(stderr, "  sfz play ch %2d key %3d: body %d key %d -> %d, lift %.1f dB, by the key %.1f, table %d%s\n", ch, pk, body, vel, va, lift, got, int(table), stroke ? ", the stroke alone" : "");
            if (!stroke) {
              it->second.ens->sforzandoNext(std::pow(10.0, std::max(0.0, lift - got) / 20), e.sfzHold * x, e.sfzTau * x);
              it->second.ens->bodyNext(body);
            }
            vel = va;
          } else if (e.body > 0 && ch != 9) {  // (a held note's body: Direction::bodyVel; its course)
            if (e.course.on()) it->second.ens->bodyCourseNext(e.course);
            it->second.ens->bodyNext(e.body);
          }
          // (A brass instrument's note where the file rides the level with its expression: the player tongues it at the
          // dynamic the expression stands at, not at the key's flat velocity faded down after (its body's gain the key's, as
          // before: bodyNext). Faded, each p note carried
          // an f note's tongued attack, 7-10 dB over its own body: accents nowhere in the music (the owner 2026-12-13 on
          // Beethoven's First, II, 3:32-3:43, "unnatural accents on some of the notes"). The body's level stays the
          // fader's; a sforzando the file draws as a fall of the expression keeps its attack at the height it falls from.
          // PJ_EXPR_PLAYED: the velocity x expression^this (0.7; 0: the fader alone, as before).)
          static const double kExprPlayed = knob("PJ_EXPR_PLAYED", 0.7);
          if (ch != 9 && kExprPlayed > 0 && gExprRides[ch] && chExpr[ch] < 1 && it->second.hairpinVel <= 0 && e.sfzLift <= 0) {  // (a sforzando: its own, above)
            const Instrument& wi = *it->second.inst;
            // (the brass only: a flute's or a clarinet's attacks were found no lower, their spikes the file's own
            // sforzandi, and the flute's body 2 dB softer, its breath following the key)
            if (wi.lip()) {
              const int played = std::clamp(int(std::lround(vel * std::pow(std::max(chExpr[ch], 1e-3), kExprPlayed))), 1, 127);
              if (played < vel && e.body <= 0) it->second.ens->bodyNext(vel);  // (the body at the key's level, as before)
              vel = played;
            }
          }
          if (e.hand >= 0 && !std::strcmp(it->second.inst->family, "harpsichord") && it->second.ens->size() > 0)  // (its hand: harpsichordHands)
            if (auto* hp = dynamic_cast<HarpsichordPlayer*>(&it->second.ens->player(0))) hp->setHand(e.hand);
          if (ch != 9 && std::strcmp(it->second.inst->name, "orchestra-hit") == 0) {
            // (the keys that make the chord as this one lands: src/hitchord.cc)
            const double land = e.t + noteLead(*it->second.inst);
            std::vector<int> down, group{e.a};
            for (const auto& o : noteOwner)
              if (o.first >> 7 == ch && (o.first & 127) != e.a) down.push_back(o.first & 127);
            const bool held = !down.empty();
            double lastOff = -1, change = 1e9;
            for (size_t j = next + 1; j < song.ev.size() && change > 1e8; ++j) {
              const Event& f = song.ev[j];
              if (f.skip || (f.status & 15) != ch || ((f.status & 0xf0) != 0x90 && (f.status & 0xf0) != 0x80)) continue;
              if ((f.status & 0xf0) == 0x90 && f.b > 0) {
                if (f.t <= e.t + 0.03) group.push_back(f.a);
                else change = f.t - e.t;
              } else if (f.t <= land + 0.05) {
                if (const auto at = std::find(down.begin(), down.end(), int(f.a)); at != down.end()) down.erase(at), lastOff = std::max(lastOff, f.t);
              } else if (std::find(group.begin(), group.end(), int(f.a)) != group.end()) {
                change = f.t - land;
              }
            }
            const double gap = held && down.empty() ? std::max(0.0, land - lastOff) : 0.0;
            for (int g : group)
              if (std::find(down.begin(), down.end(), g) == down.end()) down.push_back(g);
            for (int& k : down) k += pk - e.a;
            it->second.ens->chordNext(std::move(down), gap, change);
          }
          it->second.ens->noteOn(pk, ch == 9 ? drumVelocity(e.a, kitOf(prog[ch]), e.b, kitProg(prog[ch]), song.gs) : vel);
          ++it->second.played;
          if (ch == 9 && keysVideoEnabled()) keysVideoDrum(e.t - startT, e.a, e.b, it->second.inst->name);  // (-out_mp4: the kit)
          if (ch != 9 && keysVideoEnabled()) {  // (-out_mp4: a keyboard's key, src/keysvideo.h)
            keysVideoHeldNote(e.t - startT, it->first, e.a, pk, e.b);
            const char* fam = it->second.inst->family;
            if (!std::strcmp(fam, "bass") && std::strcmp(it->second.inst->name, "contrabass") != 0 && it->second.ens->size() > 0) {  // (a bass on its fingerboard: its key, and what the hands did)
              keysVideoBassNote(e.t - startT, ch, e.a, pk, e.b, it->second.inst->name);
              if (auto* sb = dynamic_cast<SlurringBass*>(&it->second.ens->player(0)))
                for (const BassTouch& bt : sb->takeTouches()) keysVideoBassTouch(ch, bt);
            }
            const bool piano = !std::strcmp(fam, "piano");
            if (!std::strcmp(fam, "harpsichord")) keysVideoHarpsichord(ch);
            if (piano || !std::strcmp(fam, "organ") || !std::strcmp(fam, "harpsichord") || !std::strcmp(fam, "clavi") || !std::strcmp(fam, "tonewheel") || !std::strcmp(fam, "celesta"))
              keysVideoNoteOn(e.t - startT, ch, e.a, pk, e.b, e.track, -1, piano, song.score ? scoreStaff(ch, e.tick, e.a) : 0);
            if (!std::strcmp(fam, "harpsichord") && it->second.ens->size() > 0)  // (the manual it was played on)
              if (auto* hp = dynamic_cast<HarpsichordPlayer*>(&it->second.ens->player(0))) keysVideoManual(ch, e.a, hp->lastManual());
          }
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = noteOwner.find(ch * 128 + e.a);
          if (it == noteOwner.end()) continue;
          if (ch != 9) band.off(ch, e.a);
          if (ch != 9) keysVideoNoteOff(e.t - startT, ch, e.a), keysVideoHeldNoteOff(e.t - startT, ch, e.a);
          Part& np = parts[it->second];
          if (ch != 9 && keysVideoEnabled() && np.ens && np.ens->size() > 0)  // (a bass's hands, played since its key: the fingerboard's)
            if (auto* sb = dynamic_cast<SlurringBass*>(&np.ens->player(0)))
              for (const BassTouch& bt : sb->takeTouches()) keysVideoBassTouch(ch, bt);
          if (np.plan) {
            auto k = np.organKey.find(ch * 128 + e.a);
            if (k != np.organKey.end()) {
              if (auto* pl = dynamic_cast<OrganPlayer*>(&np.ens->player(0))) pl->noteOffManual(k->second.first, k->second.second);
              np.organKey.erase(k);
            }
            noteOwner.erase(it);
            continue;
          }
          if (np.hplan) {
            auto k = np.tonewheelDiv.find(ch * 128 + e.a);
            if (k != np.tonewheelDiv.end()) {
              if (auto* pl = dynamic_cast<TonewheelPlayer*>(&np.ens->player(0))) pl->noteOffManual(k->second, e.a);
              np.tonewheelDiv.erase(k);
            }
            noteOwner.erase(it);
            continue;
          }
          if (e.stop)  // (a tubular bell stopped by its player: src/barsinst.h stopNext)
            for (int q = 0; q < np.ens->size(); ++q)
              if (auto* bp = dynamic_cast<BarsPlayer*>(&np.ens->player(q))) bp->stopNext(heldKey[ch * 128 + e.a]);
          if (ch != 9 && !np.singer && std::strcmp(np.inst->name, "orchestra-hit") == 0)  // (the next hit at once: src/hitchord.cc)
            for (size_t j = next + 1; j < song.ev.size() && song.ev[j].t <= e.t + 0.001; ++j)
              if (const Event& f = song.ev[j]; !f.skip && f.status == (0x90 | ch) && f.b > 0) {
                np.ens->hitLinger();
                break;
              }
          if (!np.singer) np.ens->noteOff(heldKey[ch * 128 + e.a]);
          if (auto x = extraOns.find(ch * 128 + e.a); x != extraOns.end()) {  // (another of its notes still down)
            if (--x->second <= 0) extraOns.erase(x);
            continue;
          }
          noteOwner.erase(it);
        } else if (e.foot) {
          for (auto& [id, p] : parts)
            if (id / 128 == ch && p.ens && p.ens->size() > 0 && e.foot >= 7) {
              if (auto* hp = dynamic_cast<HornPlayer*>(&p.ens->player(0))) hp->inhale(0.01 * e.a, e.b / 25.0, e.foot == 8);
            } else if (id / 128 == ch && p.ens && p.ens->size() > 0)
              if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(0))) e.foot <= 4 ? pp->foot(e.foot, e.b / 127.0) : pp->breath(e.foot == 5, e.a * 0.02, e.b / 127.0);
        } else if (kind == 0xb0) {
          // (a Tonewheel's part hears the controllers of every channel it plays)
          auto hears = [&](int id, const Part& p) {
            return id / 128 == ch || (ch != 9 && std::strcmp(p.inst->family, "tonewheel") == 0 && isTonewheel(forProgram(prog[ch])));
          };
          // (a Tonewheel takes the sustain pedal and the mod wheel as its Rotary's switch only from a
          // channel the file wrote for a Tonewheel: a reinstrumented piano's pedalling is not the
          // Rotary's, and would throw it, its relay clicking, at every pedal change)
          auto rotaryFrom = [&](const Part& p) { return std::strcmp(p.inst->family, "tonewheel") != 0 || fileTonewheel(prog[ch]); };
          if (e.a == 4 && ch == 9)  // the foot controller: the hi-hat's pedal (0 up .. 127 down)
            for (auto& [id, p] : parts)
              if (id / 128 == 9 && p.ens && std::strcmp(p.inst->name, "hi-hat") == 0) p.ens->all(&Performer::footController, e.b / 127.0);
          if (e.a == 66)  // the sostenuto
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens)
                for (int q = 0; q < p.ens->size(); ++q)
                  if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) pp->sostenuto(e.b);
          if (e.a == 67)  // the soft pedal (pianos: una corda; brass/strings/clavinet: mute)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) {
                bool isPiano = false;
                for (int q = 0; q < p.ens->size(); ++q)
                  if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) { pp->softPedal(e.b); isPiano = true; }
                static const bool kMuteAll = knob("PJ_CC67_MUTE_ALL", 1) > 0;
                if (p.inst && (p.inst->lip() || (kMuteAll && !isPiano))) p.ens->all(&Performer::setMute, e.b / 127.0);
              }
          if (e.a == 64) band.pedal(ch, e.b >= 64);
          if (e.a == 64) keysVideoPedal(e.t - startT, ch, e.b);
          if (e.a == 64)  // the sustain pedal
            for (auto& [id, p] : parts)
              if (hears(id, p) && rotaryFrom(p)) {
                if (e.b < pedalLands(parts, ch)) {
                  const auto it = releaseSpeed.find({ch, std::llround(e.t * 1e4)});
                  if (it != releaseSpeed.end())
                    for (int q = 0; q < p.ens->size(); ++q)
                      if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) pp->planRelease(it->second);
                  if (gentleUp.count({ch, std::llround(e.t * 1e4)}))
                    for (int q = 0; q < p.ens->size(); ++q)
                      if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) pp->planGentleRelease();
                }
                p.ens->sustainPedal(e.b);
              }
          if (bendRange.see(e)) sendWheel(ch);  // (its fine tuning moved)
          if (e.a == 7) chVol[ch] = e.b / 127.0;
          if (e.a == 11) {  // expression: the mixer's fader; the church organ's swell pedal, the Tonewheel's expression pedal instead
            bool swell = false;
            const double x = kLinesOn ? exprLine[ch].at(lineNow) : e.b / 127.0;
            for (auto& [id, p] : parts)
              if (hears(id, p) && (std::strcmp(p.inst->family, "organ") == 0 || std::strcmp(p.inst->family, "tonewheel") == 0)) {
                // (a plan's swell wins; a Tonewheel's pedal follows its tune's channels only, the
                // accompaniment's loudness being in its registration)
                // (a planned organ: the file's own swell, where it plays one, over the plan's openings)
                if (p.plan && p.organExpr.count(ch) && dynamic_cast<OrganPlayer*>(&p.ens->player(0))) keysVideoSwell(e.t - startT, e.b / 127.0);
                swell = true;
              }
            for (auto& [id, p] : parts) {
              swell |= kHarmCC11 && hears(id, p) && harmoniumInstrument(*p.inst);
              exprBlown[ch] |= id / 128 == ch && brassSectionInstrument(*p.inst);
            }
            sendSwell(ch, x);
            if (!swell) chExpr[ch] = e.b / 127.0;
            exprSwell[ch] |= swell;
          }
          if (e.a == 1) sendMod(ch, kLinesOn ? modLine[ch].at(lineNow) : e.b / 127.0);
          if (e.a == 2) armSeen[ch] = true, sendArm(ch, kLinesOn ? armLine[ch].at(lineNow) : e.b / 127.0);
          if (e.a == 6 || (e.a >= 98 && e.a <= 101))  // a drum machine's key tuned by the file (NRPN 18h)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens && p.inst && drumMachine(*p.inst))
                p.ens->eachPlayer([&](Performer& pf) { pf.soundController(e.a, e.b); });
          if (e.a >= 71 && e.a <= 76 && kSoundCtl)  // the sound controllers: the synthesizers' and drum machines' (a choir's singers too)
            sendSound(ch, e.a, kLinesOn && e.a == 74 ? cutLine[ch].at(lineNow) : kLinesOn && e.a == 71 ? resLine[ch].at(lineNow) : e.b);
          if (e.a == 65 || e.a == 5 || e.a == 84 || e.a == 121)  // the portamento: switch, time, source key (Ensemble::setPortamento)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) p.ens->setPortamento(e.a, e.b);
          if (e.a == 80)  // the pizzicato switch (General Purpose 5, on from 64): a bowed string's keys plucked (Performer::setPizzicato)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) p.ens->all(&Performer::setPizzicato, e.b >= 64 ? 1.0 : 0.0);
          if (e.a == 81)  // col legno (General Purpose 6): under 43 off, under 86 tratto (the wood drawn), else battuto (struck)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) p.ens->all(&Performer::setColLegno, e.b < 43 ? 0.0 : e.b < 86 ? 1.0 : 2.0);
          if (e.a == 82)  // the Rotary's switch (as the digital rotary speaker's default): stop, slow, fast
            for (auto& [id, p] : parts)
              if (hears(id, p) && std::strcmp(p.inst->family, "tonewheel") == 0)
                if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(e.b < 43 ? 0 : e.b < 86 ? 1 : 2);
          if (e.a == 123 || e.a == 120) keysVideoAllOff(e.t - startT, ch);
          if (e.a == 123 || e.a == 120)  // all notes off
            for (auto& [k, id] : noteOwner)
              if (k / 128 == ch) {
                parts[id].ens->noteOff(heldKey[k]);
                if (auto x = extraOns.find(k); x != extraOns.end()) {  // (each of its counted notes let go)
                  for (int n = 0; n < x->second; ++n) parts[id].ens->noteOff(heldKey[k]);
                  extraOns.erase(x);
                }
                band.off(ch, k % 128);
              }
        } else if (kind == 0xd0) {
          sendPressure(ch, kLinesOn ? pressLine[ch].at(lineNow) : e.a / 127.0);
        } else if (kind == 0xe0) {  // pitch bend: the lips (a Clavi: the wah)
          if (!kLinesOn) wheelNow[ch] = ((e.b << 7 | e.a) - 8192) / 8192.0;  // (else where its line is, by now in the file's range)
          sendWheel(ch);
        }
      }
      // A harmonica hears how much the others play in its register (C3..D7): its hands' drama.
      for (auto& [id, p] : parts)
        if (harmonicaInstrument(*p.inst)) {
          double busy = 0;
          for (const auto& [k, c] : heldNote)
            if (c > 0 && k / 128 != id / 128 && k % 128 >= 48 && k % 128 <= 98) busy += 0.25 * c;
          p.ens->all(&Performer::setAccompaniment, busy);
        }
      // What the band sounds (src/band.h): the ringing notes fall; a part that tunes its keys by ear
      // (the fretless, the winds) writes back where it has them.
      band.step(double(kBlock) / kRate);
      if (kBandLog && band.version() != bandSeen) {  // (PJ_BAND_LOG: the set whenever it changes)
        bandSeen = band.version();
        std::string d = strf("band %.3f:", now);
        for (const BandNote& bn : band.notes()) d += strf(" %d:%d%s(%.2f)", bn.ch, bn.pitch, bn.down ? "" : "~", bn.level);
        say(stderr, "%s\n", d.c_str());
      }
      for (const BandNote& bn : band.notes()) {
        auto o = noteOwner.find(bn.ch * 128 + bn.key);
        if (o == noteOwner.end()) continue;
        auto pt = parts.find(o->second);
        if (pt == parts.end()) continue;
        if (pt->second.ens->listens()) {  // (a wind by ear)
          band.setCents(bn.ch, bn.key, pt->second.ens->keyCents(bn.pitch));
          band.setEarShare(bn.ch, bn.key, pt->second.ens->keyShare(bn.pitch));
        }
        else if (pt->second.ens->size() == 1 && bn.fam != kBandPiano) band.setCents(bn.ch, bn.key, pt->second.ens->player(0).tuning(bn.pitch));
      }
      std::fill(l.begin(), l.end(), 0.0f);
      std::fill(r.begin(), r.end(), 0.0f);
      // The parts side by side on the pool's threads (the circuits as one
      // job: they share a board); then mixed in their order, as on one thread.
      // (a part of the shared string orchestra: its fader is its players' own level there, set
      // before they play the block; its output, the orchestra's or silence, is mixed as it is)
      for (auto& [id, p] : parts) {
        if (!p.ens->sharedPart()) continue;
        const int ch = id / 128;
        p.ens->setShareGain(float(std::pow((p.hairpinVel > 0 && p.volS >= 0 ? p.volS : volAt(ch)) * 127 / 100.0, 2) * std::pow(exprAt(ch), 2)) * (ch != 9 ? p.gmGain * p.dirGain : 1.0f));
      }
      static const double kUnderMost = std::clamp(knob("PJ_PAD_UNDER", 1), 0.0, 1.0);
      for (auto& [id, p] : parts) {
        const auto& spans = bassUnder[id / 128];
        const int pg = id % 128;
        if (spans.empty() || !(pg == 50 || pg == 51 || pg == 88 || pg == 89 || pg == 90 || pg == 95)) continue;
        while (p.underNext < spans.size() && spans[p.underNext].second <= now) ++p.underNext;
        const double to = p.underNext < spans.size() && spans[p.underNext].first <= now ? kUnderMost : 0.0;
        p.under = p.under < 0 ? to : p.under + (1 - std::exp(-double(kBlock) / kRate / 0.35)) * (to - p.under);
        p.ens->all(&Performer::setBassUnder, p.under);
      }
      pool.run(int(jobs.size()), [&](int i) {
        for (Part* p : jobs[i]) {
          p->ens->render(p->l.data(), p->r.data(), kBlock);
          {
            // The guard: a part whose sound goes far past anything an instrument plays (10 agogos at
            // once, the loudest chord known, reach 17; PJ_PART_CEIL, +40 dB) has blown up: its air
            // is reset and it is silent until its room's sound of it is under full scale, then it
            // fades back in over 50 ms. The rest of the song plays on at its level.
            static const float kCeil = float(knob("PJ_PART_CEIL", 100)), kFade = 1.0f / (0.05f * float(kRate));
            float pk = 0;
            bool finite = true;
            for (int i = 0; i < kBlock; ++i) {
              finite &= std::isfinite(p->l[size_t(i)]) && std::isfinite(p->r[size_t(i)]);
              pk = std::max(pk, std::max(std::fabs(p->l[size_t(i)]), std::fabs(p->r[size_t(i)])));
            }
            if (finite) p->maxPeak = std::max(p->maxPeak, pk);
            if (!finite || pk > kCeil) {
              if (!p->blown) {
                ++p->blowups;
                p->blownSpans.push_back({n > size_t(kRate / 4) ? n - size_t(kRate / 4) : 0, n + kBlock});
                const int s = int(now);
                std::fprintf(stderr, "  (%s blew up at %d:%04.1f: its air reset, silent until its room is quiet)\n", p->inst->name,
                             s / 60, now - 60 * (s / 60));
              }
              p->blown = p->resetNow = true;
              p->blownSpans.back().second = n + kBlock;
            } else if (p->blown && pk < 1) {
              p->blown = false;
              p->fadeIn = 0;
            }
            if (p->blown) {
              std::fill(p->l.begin(), p->l.begin() + kBlock, 0.0f);
              std::fill(p->r.begin(), p->r.begin() + kBlock, 0.0f);
            } else if (p->fadeIn < 1) {
              for (int i = 0; i < kBlock; ++i) {
                p->fadeIn = std::min(1.0f, p->fadeIn + kFade);
                p->l[size_t(i)] *= p->fadeIn;
                p->r[size_t(i)] *= p->fadeIn;
              }
            }
          }
          // (the lead singer's own plate, behind the voice: src/jazzsinger.h)
          if (p->singer) p->singer->halo(p->l.data(), p->r.data(), kBlock, p->singerSide);
          for (auto& h : p->harmony) h->halo(p->l.data(), p->r.data(), kBlock, p->singerSide);
          std::array<float, kBlock> dl, dr;
          if (p->plate || p->live) {
            // (Both fed the close microphone's sound, not each other's.)
            std::copy(p->l.begin(), p->l.begin() + kBlock, dl.begin());
            std::copy(p->r.begin(), p->r.begin() + kBlock, dr.begin());
          }
          if (p->echo) {
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= now) ++k;
            p->echo->setTime(p->echoBeats * song.tempo[k].len);
            if (!p->settled.empty()) {
              // (the note in the first repeat: the last begun an echo's time ago; a later vibrato a quarter later, over an eighth)
              const double len = song.tempo[k].len, then = now - p->echoBeats * len;
              while (p->settledNext < p->settled.size() && p->settled[p->settledNext].t <= then) ++p->settledNext;
              const SettledNote* s = p->settledNext ? &p->settled[p->settledNext - 1] : nullptr;
              // (by the velocity: from PJ_LEAD_ECHO_VIBLO cents at the softest to PJ_LEAD_ECHO_VIB at the hardest)
              static const double knobVib = std::max(0.05, knob("PJ_LEAD_ECHO_VIBBEATS", 2));
              static const double hi = knob("PJ_LEAD_ECHO_VIB", 15), lo = knob("PJ_LEAD_ECHO_VIBLO", 5);
              const double loud = s ? (lo + (hi - lo) * std::clamp((s->vel - 1) / 126.0, 0.0, 1.0)) / std::max(hi, 1e-6) : 1.0;
              // (The wheel: on the eighths; a tired note's after some ten turns slows by PJ_LEAD_ECHO_TIRED, 0.1, over a few;
              // the key up, it runs down: PJ_LEAD_ECHO_RUNDOWN s, 0.6, to 1/e.)
              static const double tired = knob("PJ_LEAD_ECHO_TIRED", 0.1), down = knob("PJ_LEAD_ECHO_RUNDOWN", 0.6);
              double speed = 1;
              if (s) {
                auto turns = [&](double t) { return (t - s->t - (s->vib == 1 ? len : 0.0)) * knobVib / len; };
                const double held = turns(std::min(then, s->off));
                if (s->tires > 0 && held > s->tires) speed -= tired * (1 - std::exp(-(held - s->tires) / 3));
                if (then > s->off && down > 0) speed *= std::exp(-(then - s->off) / down);
              }
              p->echo->setBeat(song.tempo[k].beat + (now - song.tempo[k].t) / len, len, speed, speed >= 1);
              p->echo->setVibrato(loud * (!s || s->vib == 0 ? 1.0 : s->vib == 2 ? 0.0 : std::clamp((then - s->t - len) / (0.5 * len), 0.0, 1.0)));
            }
            p->echo->add(p->l.data(), p->r.data(), kBlock);
          }
          if (!p->nearer.empty()) {
            // (Nearer: the direct sound, not its plate; moved over about half a second.)
            while (p->nearNext < p->nearer.size() && p->nearer[p->nearNext].t <= now) ++p->nearNext;
            const double db = p->nearNext ? p->nearer[p->nearNext - 1].db : 0;
            const float to = float(std::pow(10.0, db / 20));
            if (p->nearGain < 0) p->nearGain = to;
            static const float a = 1 - std::exp(-1.0f / (0.2f * float(kRate)));
            // (Alone, its low end: a low shelf, mixed in as the level moves.)
            struct Shelf { double b0, b1, b2, a1, a2; bool on; };
            static const Shelf sh = [] {
              const double dB = knob("PJ_RIFF_LOW", 5), A = std::pow(10.0, dB / 40), w = 2 * M_PI * knob("PJ_RIFF_LOWHZ", 275) / kRate;
              const double c = std::cos(w), al = std::sin(w) / 2 * std::sqrt(2.0), q = 2 * std::sqrt(A) * al, a0 = (A + 1) + (A - 1) * c + q;
              return Shelf{A * ((A + 1) - (A - 1) * c + q) / a0, 2 * A * ((A - 1) - (A + 1) * c) / a0, A * ((A + 1) - (A - 1) * c - q) / a0,
                           -2 * ((A - 1) + (A + 1) * c) / a0, ((A + 1) + (A - 1) * c - q) / a0, dB != 0};
            }();
            const float toLow = sh.on && p->nearNext && p->nearer[p->nearNext - 1].alone ? 1.0f : 0.0f;
            if (p->lowMix < 0) p->lowMix = toLow;
            if (sh.on)
              for (int i = 0; i < kBlock; ++i) {
                p->lowMix += a * (toLow - p->lowMix);
                for (int c = 0; c < 2; ++c) {
                  float& s = (c ? p->r : p->l)[size_t(i)];
                  double* x = p->lowX[c];
                  double* y = p->lowY[c];
                  const double v = sh.b0 * s + sh.b1 * x[0] + sh.b2 * x[1] - sh.a1 * y[0] - sh.a2 * y[1];
                  x[1] = x[0];
                  x[0] = s;
                  y[1] = y[0];
                  y[0] = std::fabs(v) > 1e-15 ? v : 0;
                  s += p->lowMix * float(v - s);
                }
              }
            for (int i = 0; i < kBlock; ++i) {
              p->nearGain += a * (to - p->nearGain);
              p->l[size_t(i)] *= p->nearGain;
              p->r[size_t(i)] *= p->nearGain;
            }
          }
          if (p->plate || p->live) {
            for (SteelPlate* s : {p->plate.get(), p->live.get()})
              if (s) s->add(dl.data(), dr.data(), p->l.data(), p->r.data(), kBlock);
          }
        }
      });
      if (keysVideoEnabled() && (n / kBlock) % 4 == 0)  // (-out_mp4: the woodwinds' keys, breath and pose, each 5.3 ms)
        for (auto& [id, p] : parts)
          if (keysVideoHeld((n + kBlock) / double(kRate), id, *p.ens); id / 128 != 9) keysVideoWind((n + kBlock) / double(kRate), id, *p.ens), keysVideoString((n + kBlock) / double(kRate), id, *p.ens), keysVideoPlucked((n + kBlock) / double(kRate), id, *p.ens), keysVideoStruck((n + kBlock) / double(kRate), id, *p.ens);
      // The other parts' sound at the pianos (PianoModel, PJ_PIANO_AIR): each part's sound as its listener had it (its
      // fader as last set, Pa at the listener / PJ_OUT), brought back to 1 m by the listener's distance and out to the
      // piano by 1 / PJ_PIANO_AIR_R (1.5 m: a singer, a saxophone beside the piano), into the piano's room for its next
      // block. Rough on purpose: the sources' rooms are each part's own, their reverberation comes along.
      {
        static const bool kAirOn = knob("PJ_PIANO_AIR", 1.0) != 0;
        static const float kAirR = float(knob("PJ_PIANO_AIR_R", 1.5)), kOutS = float(knob("PJ_OUT", 0.3));
        if (kAirOn && parts.size() > 1) {
          bool any = false;
          for (auto& [id, p] : parts) {
            if (p.wantsAir < 0) p.wantsAir = p.ens->wantsOutside() ? 1 : 0;
            any |= p.wantsAir == 1;
          }
          if (any) {
            std::vector<float> all(kBlock, 0.0f), own;
            std::vector<std::vector<float>> each;
            for (auto& [id, p] : parts) {
              const Room* rm = p.ens->mainRoom();
              const float dl = rm ? float(rm->spec().listener) : 3.0f;
              const float g = (p.faderG < 0 ? 1.0f : p.faderG) * dl / (kOutS * kAirR);
              each.emplace_back(kBlock);
              for (int j = 0; j < kBlock; ++j) {
                each.back()[size_t(j)] = 0.5f * g * (p.l[j] + p.r[j]);
                all[size_t(j)] += each.back()[size_t(j)];
              }
            }
            size_t q = 0;
            for (auto& [id, p] : parts) {
              if (p.wantsAir == 1) {
                own.resize(kBlock);
                for (int j = 0; j < kBlock; ++j) own[size_t(j)] = all[size_t(j)] - each[q][size_t(j)];
                p.ens->addOutside(own.data(), kBlock);
              }
              ++q;
            }
          }
        }
      }
      // (where the brass shouts the drummer leans in, PJ_SHOUT_DRUMS_LIFT dB more, from a little before it: the owner
      // 2026-12-30, "the drum energy could raise 2 db when the brass 'shouts'")
      float shoutGain = 1;
      if (drumsGain != 1) {
        static const double kLift = knob("PJ_SHOUT_DRUMS_LIFT", 2.0);
        bool on = false;
        for (auto& [id, p] : parts)
          if (p.bplan)
            for (const auto& [a, b] : p.bplan->shouts) on |= now > a - 0.3 && now < b;
        for (const auto& [a, b] : hornShouts) on |= now > a - 0.3 && now < b;
        shoutLift += (1 - std::exp(-double(kBlock) / kRate / (on ? 0.12 : 0.6))) * ((on ? 1.0 : 0.0) - shoutLift);
        // (what the drummer already plays louder with the band counts: the lift is the whole of it)
        double gone = 0;
        if (shoutLift > 1e-4) {
          const Song::Tempo* x = song.tempo.empty() ? nullptr : &song.tempo.front();
          for (const Song::Tempo& y : song.tempo) if (y.t <= now) x = &y;
          gone = std::clamp((drumsGridded ? 1.0 : 0.5) * bandLoud.follow(x ? x->beat + (now - x->t) / x->len : now / 0.5), 0.0, kLift);
        }
        shoutGain = float(fastPow(10.0, (kLift - gone) * shoutLift / 20));
      }
      for (auto& [id, p] : parts) {
        if (p.resetNow) {  // (the guard's reset, here, out of the render threads: a shared part is another's too)
          p.ens->resetAir();
          p.resetNow = false;
        }
        // Volume and expression: as a mixing desk's fader, on the square law
        // (100 the usual: unity).
        const int ch = id / 128;
        // (a floating part's fader eased: the file's sudden steps of it a swell of PJ_HAIRPIN_FADER s)
        double vol = volAt(ch);
        if (p.hairpinVel > 0 && !(kLinesOn && volLine[ch].gated())) {  // (a rhythmic gate is not a step to ease)
          static const double kFader = knob("PJ_HAIRPIN_FADER", 0.3);
          p.volS = p.volS < 0 ? vol : p.volS + (1 - std::exp(-double(kBlock) / kRate / std::max(1e-3, kFader))) * (vol - p.volS);
          vol = p.volS;
        }
        float g = float(std::pow(vol * 127 / 100.0, 2) * std::pow(exprAt(ch), 2));
        // (and the program's level: where the SoundFonts put it against their piano, src/gmlevels_data.h;
        // the drums have theirs key by key, src/drumcal_data.h)
        if (ch != 9 || std::strcmp(p.inst->name, "timpani") == 0) g *= p.gmGain * p.dirGain;  // (the Orchestra kit's kettledrums at the timpani's level)
        else g *= drumsGain * shoutGain;
        if (p.ens->sharedPart()) g = 1;
        // (one Tonewheel playing several channels: one fader, the channels' own by how many of its
        // notes each plays)
        if (!p.tonewheelChans.empty()) {
          double sum = 0, w = 0;
          for (auto& [c, n] : p.tonewheelChans) {
            sum += n * std::pow(volAt(c) * 127 / 100.0, 2) * std::pow(exprAt(c), 2);
            w += n;
          }
          // (and its program's level, src/gmlevels_data.h, as every other part's: it was dropped here,
          // the rock organ's -9.4 dB never applied; PJ_TONEWHEEL_GMLEVEL=0: as before)
          static const bool kTwGm = knob("PJ_TONEWHEEL_GMLEVEL", 1) > 0;
          if (w > 0) g = float(sum / w) * (kTwGm && !p.ens->sharedPart() ? p.gmGain : 1.0f);
        }
        // (a fader moved, CC7 / CC11, the gain glides over the block from where it was: stepped at
        // once, a sounding note jumped in one sample, a click)
        const float g0 = p.faderG < 0 ? g : p.faderG, dg = (g - g0) / kBlock;
        for (int j = 0; j < kBlock; ++j) {
          const float gj = g0 + dg * float(j + 1);
          l[j] += gj * p.l[j];
          r[j] += gj * p.r[j];
        }
        p.faderG = g;
      }
      if (kLife >= 2) { std::fill(l.begin(), l.end(), 0.0f); std::fill(r.begin(), r.end(), 0.0f); }
      for (LifeSeat& q : life) {
        q.ens->render(q.l.data(), q.r.data(), kBlock);
        for (int j = 0; j < kBlock; ++j) { l[j] += q.l[size_t(j)]; r[j] += q.r[size_t(j)]; }
      }
      float* o = &all[2 * n];
      // (played live: when the mix reaches the limit, the volume ramps down to the whole -volume step that clears this
      // block's peak, and stays there (never back up); the new level is printed as -volume's value. PJ_AUTO_VOLUME=0:
      // only the soft knee, as before)
      if (streaming && kAutoVol) {
        float pk = 0;
        for (int j = 0; j < kBlock; ++j) pk = std::max({pk, std::fabs(masterGain * l[j]), std::fabs(masterGain * r[j])});
        if (pk * autoTarget > 0.9f) {
          const int level = int(std::floor(gPlayVolumeDb + 20 * std::log10(0.9 / pk)));
          if (level < autoLevel) {
            autoLevel = level;
            autoTarget = float(fastPow(10.0, (level - gPlayVolumeDb) / 20));
            autoSaidAt = n;  // (said once it settles: a loud entry rises over a few blocks, each a step down)
          }
        }
        if (autoSaid != autoLevel && n >= autoSaidAt + size_t(kRate / 2)) {
          autoSaid = autoLevel;
          std::fprintf(stderr, "  volume level %d\n", autoLevel);
        }
      }
      for (int j = 0; j < kBlock; ++j) {
        autoG += (autoTarget - autoG) * kAutoRamp;
        o[2 * j] = autoG * masterGain * l[j];
        o[2 * j + 1] = autoG * masterGain * r[j];
      }
      for (int j = 0; j < 2 * kBlock; ++j) {
        const float m = std::fabs(o[j]);
        if (m > mixPeak) mixPeak = m;
        if (streaming && m > 0.9f) {  // (no second look at the whole: a soft knee over 0.9 instead of scaling it down)
          ++kneeSamples;
          o[j] = std::copysign(0.9f + 0.1f * std::tanh((m - 0.9f) / 0.1f), o[j]);
        }
      }
      {  // (each half second's mean square)
        for (int j = 0; j < 2 * kBlock; ++j) winE += double(o[j]) * o[j];
        if (++winAt == winBlocks) {
          const double e = winE / (2.0 * kBlock * winBlocks);
          rungOut = e < 1e-9 || (e < 1e-7 && lastWinE > 0 && e > 0.79 * lastWinE);
          lastWinE = e;
          winAt = 0;
          winE = 0;
        }
      }
      ready.store(n + kBlock, std::memory_order_release);
    }
  };
  // Where the song is, as a bar of the score and its minutes and seconds: the song's clock (seconds, the
  // articulation's and the director's timing in it) mapped to the file's ticks by the events themselves, between
  // two of them linearly, then counted in bars through the time signatures (a first bar shorter than the next
  // meter's, written as its own meter, is the upbeat: bar 0, as a score numbers it).
  std::vector<std::pair<double, double>> clockTicks;  // (seconds, ticks: both rising)
  for (const Event& e : song.ev)
    if (clockTicks.empty() || (e.t > clockTicks.back().first && double(e.tick) >= clockTicks.back().second))
      clockTicks.push_back({e.t, double(e.tick)});
  std::vector<std::pair<uint64_t, long>> barMeters = song.meters;
  std::sort(barMeters.begin(), barMeters.end());
  if (barMeters.empty() || barMeters.front().first > 0)
    barMeters.insert(barMeters.begin(), {0, song.barTicks > 0 ? song.barTicks : 4L * song.div});
  const bool upbeat = barMeters.size() > 1 && barMeters[1].first == uint64_t(barMeters[0].second) &&
                      barMeters[1].second > barMeters[0].second;
  auto whereAt = [&](double secs) {
    double tick = 0;
    if (!clockTicks.empty()) {
      const auto it = std::upper_bound(clockTicks.begin(), clockTicks.end(), std::make_pair(secs, 1e300));
      if (it == clockTicks.begin()) tick = clockTicks.front().second;
      else if (it == clockTicks.end()) tick = clockTicks.back().second;
      else {
        const auto& a = *(it - 1);
        const auto& b = *it;
        tick = a.second + (b.second - a.second) * (secs - a.first) / std::max(1e-9, b.first - a.first);
      }
    }
    double bars = 0;
    for (size_t i = 0; i < barMeters.size(); ++i) {
      const double from = double(barMeters[i].first), to = i + 1 < barMeters.size() ? double(barMeters[i + 1].first) : 1e300;
      if (tick < from) break;
      bars += (std::min(tick, to) - from) / double(std::max(1L, barMeters[i].second));
    }
    const int bar = int(std::floor(bars + 1e-6)) + (upbeat ? 0 : 1), s = int(std::max(0.0, secs) + 0.5);
    char out[48];
    std::snprintf(out, sizeof out, "bar %d, %d:%02d", bar, s / 60, s % 60);
    return std::string(out);
  };
  // (an organ's registration changes, as they come: the stops put in (+) and taken off (-) at the bar and the
  // time of the first event of their tick; the registration in force where the playing starts, whole)
  struct StopChange { double t; std::string text; };
  std::vector<StopChange> stopChanges;
  for (auto& [id, p] : parts) {
    if (!p.plan) continue;
    auto join = [](const std::vector<std::string>& v) {
      std::string out;
      for (const std::string& t : v) out += (out.empty() ? "" : ", ") + t;
      return out;
    };
    std::vector<std::string> was;
    bool first = true;
    for (size_t i = 0; i < p.plan->changes.size(); ++i) {
      const OrganPlanChange& c = p.plan->changes[i];
      std::vector<std::string> now;
      for (size_t at = 0; at <= c.registration.size();) {
        const size_t e = std::min(c.registration.find(',', at), c.registration.size());
        if (e > at) now.push_back(c.registration.substr(at, e - at));
        at = e + 1;
      }
      const auto ev = std::find_if(song.ev.begin(), song.ev.end(), [&](const Event& x) { return long(x.tick) >= c.tick; });
      const double t = ev == song.ev.end() ? song.ev.back().t : ev->t;
      const bool nextBeforeStart = i + 1 < p.plan->changes.size() && [&] {
        const auto en = std::find_if(song.ev.begin(), song.ev.end(), [&](const Event& x) { return long(x.tick) >= p.plan->changes[i + 1].tick; });
        return (en == song.ev.end() ? song.ev.back().t : en->t) <= startT + 1e-6;
      }();
      if (nextBeforeStart) { was = now; continue; }  // (over before the start: the next one in force there)
      if (first) {
        stopChanges.push_back({std::max(t, startT), "organ: " + join(now)});
        first = false;
      } else {
        std::vector<std::string> added, removed;
        for (const std::string& x : now)
          if (std::find(was.begin(), was.end(), x) == was.end()) added.push_back(x);
        for (const std::string& x : was)
          if (std::find(now.begin(), now.end(), x) == now.end()) removed.push_back(x);
        if (!added.empty() || !removed.empty())
          stopChanges.push_back({t, "organ:" + (added.empty() ? std::string() : " + " + join(added)) +
                                        (removed.empty() ? std::string() : (added.empty() ? " - " : "; - ") + join(removed))});
      }
      was = now;
    }
  }
  std::stable_sort(stopChanges.begin(), stopChanges.end(), [](const StopChange& a, const StopChange& b) { return a.t < b.t; });
  size_t stopNext = 0;
  const auto t0 = std::chrono::steady_clock::now();
  if (streaming) heardLive(true);  // (to the device: the players' timed messages wait for their moment, src/heard.h)
  std::thread renderer(renderSong);
  int lastPct = -1;
  auto progress = [&](size_t at, const char* what) {
    const int pct = int(100.0 * at / frames);
    if (pct / 10 != lastPct / 10) {
      std::fprintf(stderr, "\r  %s %3d %% (%s)", what, pct, whereAt(double(at) / kRate + startT).c_str());
      lastPct = pct;
    }
  };
  if (!streaming) {
    while (ready.load(std::memory_order_acquire) < total.load(std::memory_order_acquire)) {
      for (const double at = double(ready.load()) / kRate + startT; stopNext < stopChanges.size() && at >= stopChanges[stopNext].t; ++stopNext) {
        std::fprintf(stderr, "\r  %s  %s%16s\n", whereAt(stopChanges[stopNext].t).c_str(), stopChanges[stopNext].text.c_str(), "");
        lastPct = -1;
      }
      progress(ready.load(), "rendering");
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    renderer.join();
    for (; stopNext < stopChanges.size() && stopChanges[stopNext].t <= double(total.load()) / kRate + startT; ++stopNext)
      std::fprintf(stderr, "\r  %s  %s%16s\n", whereAt(stopChanges[stopNext].t).c_str(), stopChanges[stopNext].text.c_str(), "");
    all.resize(2 * total.load());
    std::fprintf(stderr, "\r  rendered %.1f s%24s\n", total.load() / double(kRate), "");
  } else {
    snd_pcm_t* pcm = nullptr;
    if (snd_pcm_open(&pcm, device.c_str(), SND_PCM_STREAM_PLAYBACK, 0) < 0 ||
        snd_pcm_set_params(pcm, SND_PCM_FORMAT_FLOAT_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, kRate, 1, 200000) < 0) {
      std::fprintf(stderr, "-play: cannot open the audio device %s (write a file with -o)\n", device.c_str());
      renderer.join();
      heardLive(false);
      return 1;
    }
    // Playing starts once 10 s are ready (PJ_PLAY_LEAD, s; or the whole song,
    // if shorter), and should the rendering fall behind, it waits for 10 s
    // again: never longer.
    static const double kLead = std::getenv("PJ_PLAY_LEAD") ? std::atof(std::getenv("PJ_PLAY_LEAD")) : 10.0;
    const size_t lead = size_t(std::max(0.1, kLead) * kRate);
    int waits = 0;
    static const double kTick = std::getenv("PJ_PLAY_TICK") ? std::atof(std::getenv("PJ_PLAY_TICK")) : 5.0;
    double nextTick = kTick > 0 ? (std::floor(startT / kTick + 1e-9) + 1) * kTick : 0;  // (on the song's clock)
    // The singers' words, a line at a time (src/singwords.h), printed PJ_PLAY_WORDS s (3; 0: none) before they are heard.
    static const double kWordsAhead = std::clamp(knob("PJ_PLAY_WORDS", 3), 0.0, 60.0);
    std::vector<SungLine> words;
    if (kWordsAhead > 0) {
      std::vector<std::pair<std::string, std::vector<SungLine>>> singers;
      for (auto& [id, p] : parts)
        if (p.singer && p.singer->singsWords()) singers.push_back({p.singer->voiceName(), sungLines(p.singer->sung())});
      words = joinSungLines(singers);
    }
    size_t wordsNext = 0;
    auto sayWords = [&](double heard) {
      for (; wordsNext < words.size() && heard >= words[wordsNext].on + startT - kWordsAhead; ++wordsNext) {
        const SungLine& w = words[wordsNext];
        std::fprintf(stderr, "  Singing%s%s%s: %s\n", w.voices.empty() ? "" : " (", w.voices.c_str(), w.voices.empty() ? "" : ")", w.text.c_str());
      }
    };
    for (size_t i = 0; i < frames;) {
      size_t have = ready.load(std::memory_order_acquire);
      if (have <= i) {
        ++waits;
        const size_t need = std::min(frames, i + lead);
        if (i > 0) {
          const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
          const double speed = have / std::max(secs, 1e-3) / kRate;  // x real time
          std::fprintf(stderr, "\r  (rendering at %.2f x real time: waiting %.0f s)\n", speed,
                       (need - have) / std::max(speed, 0.05) / kRate);
        }
        while ((have = ready.load(std::memory_order_acquire)) < need)
          std::this_thread::sleep_for(std::chrono::milliseconds(20));
        if (i == 0) std::fprintf(stderr, "playing...\n"), sayWords(startT);
      }
      const snd_pcm_uframes_t want = std::min<size_t>(2048, have - i);
      snd_pcm_sframes_t w = snd_pcm_writei(pcm, all.data() + 2 * i, want);
      if (w < 0) w = snd_pcm_recover(pcm, int(w), 0);
      if (w < 0) break;
      i += size_t(w);
      // The time every 5 s, as it is heard (what the device still holds taken off), so a muddy or
      // otherwise bad moment can be named (PJ_PLAY_TICK, s; 0: none).
      snd_pcm_sframes_t queued = 0;
      if (snd_pcm_delay(pcm, &queued) < 0) queued = 0;
      const double heard = (double(i) - std::max<snd_pcm_sframes_t>(queued, 0)) / kRate + startT;
      while (kTick > 0 && heard >= nextTick) {
        std::fprintf(stderr, "  %s\n", whereAt(nextTick).c_str());
        nextTick += kTick;
      }
      for (; stopNext < stopChanges.size() && heard >= stopChanges[stopNext].t; ++stopNext)
        std::fprintf(stderr, "  %s  %s\n", whereAt(stopChanges[stopNext].t).c_str(), stopChanges[stopNext].text.c_str());
      sayWords(heard);
      heardUntil(heard);
    }
    snd_pcm_drain(pcm);
    heardLive(false);
    snd_pcm_close(pcm);
    renderer.join();
    if (waits > 1) std::fprintf(stderr, "  (the rendering fell behind: %d pauses)\n", waits - 1);
    if (kneeSamples)
      std::fprintf(stderr, "  (the mix peaked at %.1f dBFS: %zu samples limited; -volume %.0f would clear them)\n",
                   20 * std::log10(mixPeak), kneeSamples,
                   std::floor(gPlayVolumeDb + 20 * std::log10(autoTarget) + 20 * std::log10(0.9f / mixPeak)));
    if (autoTarget < 1) std::fprintf(stderr, "  (the volume ramped down to level %d: -volume %d starts there)\n", autoLevel, autoLevel);
  }
  int resets = 0;
  for (auto& [id, p] : parts) {
    resets += p.ens->resets();
    if (verbose) std::fprintf(stderr, "  %s: %d notes\n", p.inst->name, p.played);
    // (the file's notes it could not play as written, and what it did with them: src/compass.h)
    if (p.ens->compass().any()) std::fprintf(stderr, "  (%s %d: %s)\n", p.inst->name, id / 128 + 1, p.ens->compass().say(p.played).c_str());
    if (p.blowups) std::fprintf(stderr, "  (%s blew up %d time%s: silenced by the guard, PJ_PART_CEIL)\n", p.inst->name, p.blowups, p.blowups > 1 ? "s" : "");
    if (std::getenv("PJ_PART_PEAKS")) std::fprintf(stderr, "  %s: largest sample %.2f (before its fader)\n", p.inst->name, p.maxPeak);
  }
  if (resets) std::fprintf(stderr, "  (state resets: %d)\n", resets);
  if (!streaming) {
    // (the song's level, by its loud passages, and a limiter for the few peaks over them: src/masterlimit.h)
    std::vector<std::pair<size_t, size_t>> blownSpans;  // (not the song's level: the limiter takes them)
    for (auto& [id, p] : parts) blownSpans.insert(blownSpans.end(), p.blownSpans.begin(), p.blownSpans.end());
    const MasterLimitReport lim = masterLimit(all, kRate, blownSpans);
    if (lim.peak > 0.98 && !lim.limiter)
      std::fprintf(stderr, "  (peak %.2f: the whole song %.1f dB down)\n", lim.peak, lim.gainDb);
    else if (lim.peak > 0.98)
      std::fprintf(stderr, "  (peak %.2f: the whole song %.1f dB down, the limiter on for %.0f ms, %.1f dB at its deepest at %d:%04.1f)\n",
                   lim.peak, lim.gainDb, lim.limitedMs, lim.deepestDb, int(lim.deepestT / 60), std::fmod(lim.deepestT, 60.0));
    if (!writeWav(outWav, all, kRate, 2)) { std::fprintf(stderr, "cannot write %s\n", outWav); return 1; }
    std::fprintf(stderr, "wrote %s\n", outWav);
  }
  return 0;
}

}  // namespace pajupilli
