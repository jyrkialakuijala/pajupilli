// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the jazz rhythm section's time and levels; a
// busy texture's lighter bodies.
#include "playsong.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "bodycourse.h"
#include "busylight.h"
#include "director.h"
#include "drumkit.h"
#include "ebass.h"
#include "knob.h"
#include "rideplan.h"
#include "rng.h"
#include "songclock.h"
#include "voicing.h"

namespace pajupilli {
namespace playsong {

void planJazz(PlaySong& play) {
  auto& song = play.song;
  auto& shouts = play.shouts;
  auto& breathAt = play.breathAt;
  auto& dir = play.dir;
  auto& barJumps = play.barJumps;
  auto& drumsGridded = play.drumsGridded;
  auto& jazzTime = play.jazzTime;
  auto& bandOff = play.bandOff;
  auto& grooves = play.grooves;
  auto& groovesSaid = play.groovesSaid;
  auto& bandLoud = play.bandLoud;
  auto& swingDepth = play.swingDepth;
  auto& jazzClock = play.jazzClock;
  auto& bassChannel = play.bassChannel;
  auto& latinPiece = play.latinPiece;
  auto& bassPocketed = play.bassPocketed;
  auto& bassMannered = play.bassMannered;
  const auto& fileTempo = play.fileTempo;
  const long fileBar = play.fileBar;
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  const auto fileBeat = [&](double b) {
    double by = 0;
    for (const auto& [from, x] : barJumps) by = from <= b + 1e-9 ? x : by;
    return b - by;
  };
  const auto barBeat = [&](double b) {
    double by = 0;
    for (const auto& [from, x] : barJumps) by = from - x <= b + 1e-9 ? x : by;
    return b + by;
  };
  if (jazzTime) {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> mine;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || e.skip) continue;
      notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      if (ch == 9 && (e.a == 51 || e.a == 59 || e.a == 53 || e.a == 42 || e.a == 44 || e.a == 46)) mine.push_back(i);
    }
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    std::string said;
    auto keepsTime = [&](const Event& e, const int* pg) -> BandStroke {  // (who keeps the time: the ride, the foot, the bass, the bass drum)
      const int ch = e.status & 15;
      if (ch == 9) {
        if (e.a == 51 || e.a == 59 || e.a == 53) return {e.t, 0, 1.0};
        if (e.a == 44) return {e.t, 1, 0.9};
        if (e.a == 35 || e.a == 36) return {e.t + e.ahead, 3, 0.25};
        return {0, -1, 0};
      }
      if (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39)) return {e.t + e.ahead, 2, 0.5};
      return {0, -1, 0};
    };
    BandBeat band;
    {
      std::vector<BandStroke> st;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        if (const BandStroke b = keepsTime(e, pg); b.who >= 0) st.push_back(b);
      }
      band = bandBeat(st, tm);
      bandOff = band;
    }
    const std::vector<RideStroke> rs = planRide(notes, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, drumsGridded, grooves, &said, bandLoud, &band);
    bool moved = false;
    for (size_t j = 0; j < mine.size() && j < rs.size(); ++j) {
      Event& e = song.ev[mine[j]];
      e.b = uint8_t(std::clamp(rs[j].velocity, 1, 127));
      if (rs[j].drop) e.skip = true;
      if (rs[j].dt != 0) { e.t = std::max(0.0, e.t + rs[j].dt); moved = true; }
    }
    {
      // The drummer's other limbs and the bassist go with the band too: the snare and the toms as the ride (half of it where played
      // in), the bass drum, the crashes and the bass (never over 2.5 dB; a bass with dynamics of its own a third) half as far.
      const double hand = drumsGridded ? 1.0 : 0.5;
      static const double kBass = knob("PJ_BASS_FOLLOW", 0.5);
      std::map<int, std::set<int>> vels;
      int pg[16] = {};
      const auto isBass = [&](int ch) { return ch != 9 && (ch == bassChannel || (bassChannel < 0 && pg[ch] >= 32 && pg[ch] <= 39)); };
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && isBass(e.status & 15)) vels[e.status & 15].insert(e.b);
      }
      std::fill(pg, pg + 16, 0);
      double lo = 0, hi = 0;
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        const double go = bandLoud.follow(drumBeatAt(tm, e.t));
        if (ch == 9) {
          const bool comping = (e.a >= 37 && e.a <= 40) || e.a == 41 || e.a == 43 || e.a == 45 || e.a == 47 || e.a == 48 || e.a == 50;
          const bool under = e.a == 35 || e.a == 36 || e.a == 49 || e.a == 57 || e.a == 52 || e.a == 55;
          if (comping || under) e.b = uint8_t(drumVelocity(e.a, e.b, go * hand * (under ? 0.5 : 1.0) + (e.a == 35 || e.a == 36 ? grooves.feelAt(drumBeatAt(tm, e.t)).menace : 0.0)));
        } else if (isBass(ch)) {
          const double db = std::clamp(kBass * (vels[ch].size() <= 3 ? 1.0 : 0.67) * go, -2.5, 2.5);
          e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, db / 33.3))), 1, 127));
          lo = std::min(lo, db); hi = std::max(hi, db);
        }
      }
      if (hi > lo) std::fprintf(stderr, "  (the bassist goes with the band's level too: %+.1f .. %+.1f dB)\n", lo, hi);
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (!groovesSaid.empty()) std::fprintf(stderr, "  (%s)\n", groovesSaid.c_str());
    if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    std::vector<long> holes;  // (the beats the bassist leaves out: the drummer's feathered bass drum there 6 dB softer, a ghost after every other one)
    std::set<std::tuple<int, long, int>> addedDead;  // (channel, tick, key: the dead notes added)
    // Who lies on the grid: nine of ten of a channel's notes on a beat's 8ths or 12ths.
    int gridN[16] = {}, allN[16] = {};
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
      const long d = std::max(24, int(song.div)), k = long(e.tick) % d;
      ++allN[e.status & 15];
      gridN[e.status & 15] += (k * 8) % d == 0 || (k * 12) % d == 0;
    }
    // The bassist's choices: dead notes, notes left out (a plucked double bass's; planBassChoices).
    {
      std::vector<BassPlayed> bn;
      std::vector<size_t> at, offAt;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x80 || e.b == 0) {
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { bn[o->second].off = e.t; offAt[o->second] = i; open.erase(o); }
          continue;
        }
        const Instrument* in = e.skip ? nullptr : forProgram(pg[ch]);
        if (!in || std::strcmp(in->name, "double-bass") != 0 || (bassChannel >= 0 && ch != bassChannel)) continue;
        open[ch * 128 + e.a] = bn.size();
        bn.push_back({e.t, e.t + 0.3, e.a, e.b});
        at.push_back(i);
        offAt.push_back(size_t(-1));
      }
      if (!bn.empty()) {
        const int bch = song.ev[at[0]].status & 15;
        std::string said;
        std::vector<double> rides;
        double bandNotes = 0;
        for (const Event& e : song.ev)
          bandNotes += (e.status & 0xf0) == 0x90 && e.b > 0 && !e.skip && (e.status & 15) != 9 && (e.status & 15) != bch;
        const double playedBeats = (bn.back().t - bn.front().t) / (tm.empty() ? 0.5 : tm.front().len);
        const double activity = bandNotes / std::max(8.0, playedBeats);
        for (const Event& e : song.ev)
          if ((e.status & 0xff) == 0x99 && e.b > 0 && !e.skip && (e.a == 51 || e.a == 59)) rides.push_back(e.t);
        static const bool kHear = knob("PJ_BASS_HOLES", 1) > 0;  // (0: neither player hears the other there)
        std::vector<int> kicks, snares;
        for (const Event& e : song.ev)
          if (e.status == 0x99 && e.b > 0 && !e.skip) {
            if (e.a == 35 || e.a == 36) kicks.push_back(e.b);
            if (e.a == 38 || e.a == 40) snares.push_back(e.b);
          }
        const auto middle = [](std::vector<int>& v) {
          if (v.empty()) return 127;
          std::nth_element(v.begin(), v.begin() + long(v.size() / 2), v.end());
          return v[v.size() / 2];
        };
        const int kick = middle(kicks), snare = middle(snares);
        std::vector<double> strong;
        for (const Event& e : song.ev)
          if (kHear && e.status == 0x99 && e.b > 0 && !e.skip &&
              (((e.a == 35 || e.a == 36) && e.b >= kick + 12) || ((e.a == 38 || e.a == 40) && e.b >= snare + 18) || e.a == 41 || e.a == 43 || e.a == 45 || e.a == 47 || e.a == 48 || e.a == 50))
            strong.push_back(e.t);
        const std::vector<BassChoice> choices = planBassChoices(bn, rides, activity, gridN[bch] >= 0.9 * allN[bch], tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0,
                                                                grooves, swingDepth, strong, &said);
        for (const BassChoice& x : choices)
          if (kHear && x.kind == BassChoice::kOmit) {
            holes.push_back(std::lround(drumBeatAt(tm, bn[x.note].t)));
            for (Event& e : song.ev)
              if (e.status == 0x99 && (e.a == 35 || e.a == 36) && e.b > 0 && !e.skip && std::fabs(e.t - bn[x.note].t) < 0.04) e.b = uint8_t(drumVelocity(e.a, e.b, -6));
          }
        std::sort(holes.begin(), holes.end());
        std::vector<Event> add;
        for (const BassChoice& x : choices) {
          Event& to = song.ev[at[x.note]];
          if (x.kind == BassChoice::kOmit) { to.skip = true; if (offAt[x.note] != size_t(-1)) song.ev[offAt[x.note]].skip = true; continue; }
          if (x.kind == BassChoice::kDead) { to.dead = true; continue; }
          // (the note before is let go for it: the fingers lift and lie on the string)
          if (x.note > 0 && offAt[x.note - 1] != size_t(-1)) {
            double& off = song.ev[offAt[x.note - 1]].t;
            off = std::min(off, x.t - 0.025);
          }
          Event on = to;
          on.t = x.t;
          on.b = uint8_t(x.velocity);
          if (x.note > 0) on.a = uint8_t(bn[x.note - 1].key);  // (on the string just played)
          on.dead = on.addedDead = x.kind == BassChoice::kAdd;
          on.thump = x.kind == BassChoice::kThump;
          on.cue = -1;
          on.tick = to.tick > uint64_t(song.div) / 3 ? to.tick - uint64_t(song.div) / 3 : 0;
          addedDead.insert({on.status & 15, long(on.tick), on.a});
          add.push_back(on);
          on.status = uint8_t(0x80 | (to.status & 15));
          on.b = 0;
          on.dead = on.thump = on.addedDead = false;
          on.t = std::min(x.t + 0.07, to.t - 0.025);
          add.push_back(on);
        }
        song.ev.insert(song.ev.end(), add.begin(), add.end());
        if (!choices.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      }
    }
    // The horns' and the voices' weight: the off-beats accented, the downbeats ghosted (planLineWeight).
    if (!latinPiece) {
      std::map<int, std::vector<BassPlayed>> lines;  // (by channel)
      std::map<int, std::vector<size_t>> at;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x80 || e.b == 0) {
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { lines[ch][o->second].off = e.t; open.erase(o); }
          continue;
        }
        if (!((pg[ch] >= 56 && pg[ch] <= 79) || (pg[ch] >= 52 && pg[ch] <= 54) || pg[ch] == 85) || ch == bassChannel) continue;
        open[ch * 128 + e.a] = lines[ch].size();
        lines[ch].push_back({e.t, e.t + 0.3, e.a, e.b});
        at[ch].push_back(i);
      }
      int accented = 0, ghosted = 0;
      for (auto& [ch, l] : lines) {
        const std::vector<int> v = planLineWeight(l, tm, swingDepth, &accented, &ghosted);
        for (size_t j = 0; j < v.size(); ++j) song.ev[at[ch][j]].b = uint8_t(v[j]);
      }
      if (accented + ghosted) std::fprintf(stderr, "  (the horns' and voices' eighths: %d off-beats accented, %d downbeats ghosted)\n", accented, ghosted);
    }
    // The comping chords on the third partial cut short (the owner, 2026-11-29; Pocket.md 1.3): a piano's
    // or a guitar's, three notes or more from C3 up struck together there and held into the next beat, over
    // 90 a minute, the pedal up: to a quarter of a beat (0.22 .. 0.30), nine in ten in a shout, three in four
    // in the pocket, four in ten in a grounded phrase. A part on the grid only (PJ_COMP_CUT 1; 2: one played in
    // too; 0: none).
    static const double kCut = knob("PJ_COMP_CUT", 1);
    if (kCut > 0) {
      struct Held { size_t on, off; };
      std::vector<Held> held;
      std::map<int, size_t> open;
      std::vector<std::pair<double, bool>> pedal[16];
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind == 0xb0 && e.a == 64) pedal[ch].push_back({e.t, e.b >= 40});
        if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x90 && e.b > 0) {
          const bool comps = pg[ch] <= 5 || (pg[ch] >= 24 && pg[ch] <= 28);
          if (comps && e.a >= 48 && (kCut > 1.5 || gridN[ch] >= 0.9 * allN[ch])) open[ch * 128 + e.a] = i;
        } else if (auto o = open.find(ch * 128 + e.a); o != open.end()) {
          held.push_back({o->second, i});
          open.erase(o);
        }
      }
      std::sort(held.begin(), held.end(), [](const Held& a, const Held& b) { return a.on < b.on; });
      Rng rng(0xc0c7);
      int cut = 0, chords = 0;
      bool felt = false;
      for (size_t a = 0; a < held.size();) {
        const Event& f = song.ev[held[a].on];
        std::vector<size_t> chord;
        size_t z = a;
        for (; z < held.size() && song.ev[held[z].on].t - f.t < 0.035; ++z)
          if ((song.ev[held[z].on].status & 15) == (f.status & 15)) chord.push_back(z);
        const int ch = f.status & 15;
        double len = 0.5, b = f.t / 0.5;
        for (const DrumTempo& x : tm)
          if (x.t <= f.t || &x == &tm.front()) { len = x.len; b = x.beat + (f.t - x.t) / x.len; }
        const double fr = b - std::floor(b);
        bool down = false;
        for (auto& [t, d] : pedal[ch])
          if (t <= f.t + 0.3 * len) down = d;
        const Feel feel = grooves.feelAt(b);
        if (chord.size() >= 3) {
          // (what the band feels: the chords softer and held on towards the next in sorrow, firmer in menace)
          const double db = feel.menace - 1.5 * feel.sorrow - 0.7 * feel.tender, next = z < held.size() ? song.ev[held[z].on].t - 0.02 : f.t;
          for (size_t q : chord) {
            Event &on = song.ev[held[q].on], &off = song.ev[held[q].off];
            on.b = uint8_t(std::clamp(int(std::lround(on.b * std::pow(10.0, db / 33.3))), 1, 127));
            const double t = std::min(off.t + 0.5 * len * feel.sorrow, next);
            if (feel.sorrow > 0 && t > off.t && t < breathAt) off.t = t, felt = true;
          }
        }
        if (chord.size() >= 3 && fr > 0.55 && fr < 0.8 && 60 / len >= 90 && !down) {
          const char kind = grooves.kindAt(b);
          bool into = true;
          for (size_t q : chord) into &= song.ev[held[q].off].t - song.ev[held[q].on].t > (1.1 - fr) * len;
          if (into) {
            ++chords;
            if (rng.unit() < (kind == 's' ? 0.9 : kind == 'g' ? 0.4 : 0.75) * (1 - 0.7 * feel.sorrow) + 0.25 * feel.menace) {
              const double d = (0.26 + 0.04 * rng.sym()) * len;
              for (size_t q : chord) song.ev[held[q].off].t = song.ev[held[q].on].t + d;
              ++cut;
            }
          }
        }
        a = std::max(a + 1, z);
      }
      if (cut || felt) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (cut) {
        std::fprintf(stderr, "  (the comping chords on the third partial: %d of %d cut short)\n", cut, chords);
      }
    }
    // The set-ups before the brass's figures, where the file has none.
    if (shouts && !latinPiece) {
      std::vector<HornNote> horns;
      std::vector<DrumPlanNote> drums;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a, p = pg[ch];
        if (kind == 0xc0) pg[ch] = e.a;
        if ((kind != 0x90 && kind != 0x80) || e.skip) continue;
        const bool on = kind == 0x90 && e.b > 0;
        if (ch == 9) { if (on) drums.push_back({e.t, e.a, e.b}); continue; }
        if (auto o = open.find(id); o != open.end()) { horns[o->second].off = e.t; open.erase(o); }
        const bool lead = (p >= 24 && p <= 31) || p == 11 || p == 40 || (p >= 52 && p <= 79) || p == 85;
        if (on && lead && ch != bassChannel) { open[id] = horns.size(); horns.push_back({e.t, e.t + 0.1, e.b, e.shout}); }
      }
      std::string setups;
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      const std::vector<SetupStroke> st = planSetups(horns, drums, tm, bpb, swingDepth, &setups);
      const size_t n = song.ev.size();
      for (const SetupStroke& x : st) {
        if (x.velocity == 0) {
          for (size_t i = 0; i < n; ++i)
            if (Event& e = song.ev[i]; e.status == 0x99 && e.b > 0 && std::fabs(e.t - x.t) < 0.04 && (e.a == 35 || e.a == 36 || e.a == 38 || e.a == 40))
              e.b = uint8_t(drumVelocity(e.a, e.b, 2.5));
          continue;
        }
        Event e{x.t, 0, uint8_t(0x99), uint8_t(x.key), uint8_t(x.velocity)};
        e.tick = uint64_t(std::max(0.0, fileBeat(x.beat) * song.div));
        song.ev.push_back(e);
        e.t = x.t + 0.06; e.status = 0x89; e.b = 0;
        song.ev.push_back(e);
      }
      if (!st.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!setups.empty()) std::fprintf(stderr, "  (%s)\n", setups.c_str());
    }
    // The snare's ghosts on the middle partial, where the file has none.
    if (!latinPiece) {
      std::vector<PocketNote> pn;
      std::vector<std::pair<double, double>> sung;
      std::map<int, double> open;
      int pg[16] = {};
      uint8_t kit = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) { pg[ch] = e.a; if (ch == 9) kit = e.a; }
        const bool voice = ch != 9 && ((pg[ch] >= 52 && pg[ch] <= 54) || pg[ch] == 85);
        const bool on = kind == 0x90 && e.b > 0;
        if (voice && on) open[ch * 128 + e.a] = e.t;
        if (voice && (kind == 0x80 || (kind == 0x90 && e.b == 0)))
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { sung.push_back({o->second, e.t}); open.erase(o); }
        if (on && !e.skip) pn.push_back({e.t, e.a, e.b, ch == 9 ? PocketNote::kDrum : PocketNote::kOther, ch == 9 && kit == 40, false});
      }
      if (static const bool kHushed = knob("PJ_GHOST_HUSH", 1) > 0; kHushed)  // (nor under a bass solo)
        for (const SongClock::TapCue& c : SongClock::get().tapCues)
          if (c.kind == SongClock::kTapHush) sung.push_back({drumTimeAt(tm, c.b0), drumTimeAt(tm, c.b1)});
      std::string ghosts;
      const std::vector<SnareGhost> gh = planSnareGhosts(pn, sung, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, grooves, swingDepth, holes, &ghosts);
      for (const SnareGhost& g : gh) {
        Event e{g.t, 0, uint8_t(0x99), uint8_t(38), uint8_t(g.velocity)};
        e.tick = uint64_t(std::max(0.0, fileBeat(g.beat + 1 / 3.0) * song.div));
        song.ev.push_back(e);
        e.t = g.t + 0.06; e.status = 0x89; e.b = 0;
        song.ev.push_back(e);
      }
      if (!gh.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!ghosts.empty()) std::fprintf(stderr, "  (%s)\n", ghosts.c_str());
    }
    std::vector<double> pianoLean;  // (the pianist's course, by the beat)
    // The pocket: who of the drummer and the bassist is ahead (planPocket, src/rideplan.h). The
    // releases of the bass go with it, so that its line keeps its joins.
    {
      std::vector<PocketNote> pn;
      std::vector<size_t> at;
      int pg[16] = {};
      // (the lowest line may be a piano's: its left hand then, by planPocket)
      auto isBass = [&](int ch) { return ch != 9 && pg[ch] > 5 && (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39)); };
      auto isPiano = [&](int ch) { return ch != 9 && pg[ch] <= 5 && !isBass(ch) && gridN[ch] >= 0.9 * allN[ch]; };
      auto isLead = [&](int ch) { const int p = pg[ch]; return ch != 9 && ((p >= 24 && p <= 31) || p == 40 || (p >= 52 && p <= 54) || (p >= 56 && p <= 79) || p == 85); };
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind != 0x90 || e.b == 0 || e.skip) continue;
        pn.push_back({e.t, e.a, e.b, ch == 9 ? PocketNote::kDrum : isBass(ch) ? PocketNote::kBass : isPiano(ch) ? PocketNote::kPiano :
                      isLead(ch) ? PocketNote::kLead : PocketNote::kOther, ch == 9 && pg[9] == 40, ch != 9 && pg[ch] <= 5, (e.dead || e.thump) && addedDead.count({ch, long(e.tick), e.a}) > 0});
        at.push_back(i);
      }
      std::string pocket;
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      // The bassist's manner for the piece (Pocket.md 1.8): its lean goes into the equations, its lengths below.
      const BassManner manner = chooseBassManner(pn, tm, bpb, grooves, latinPiece);
      const PocketPlan plan = planPocket(pn, tm, bpb, grooves, swingDepth, latinPiece, bandLoud, &pocket, &manner);
      if (!plan.bass.empty()) {
        bassPocketed = true;
        bassMannered = manner.kind != BassManner::kNone;
        jazzClock.ride = plan.ride;
        jazzClock.bass = plan.heard;
        jazzClock.drive = plan.drive;
        jazzClock.free = plan.free;
        std::fill(pg, pg + 16, 0);
        std::vector<double> dt(song.ev.size(), 0.0);
        for (size_t j = 0; j < at.size(); ++j) dt[at[j]] = plan.dt[j];
        std::map<int, double> own;  // (a piano's channel * 128 + key -> its note's move)
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) pg[ch] = e.a;
          const bool off = kind == 0x80 || (kind == 0x90 && e.b == 0), pedal = kind == 0xb0 && e.a == 64;
          const bool bass = isBass(ch) && off, piano = !plan.piano.empty() && isPiano(ch);
          if (piano && kind == 0x90 && e.b > 0) own[ch * 128 + e.a] = dt[i];
          if (piano && off) { if (auto o = own.find(ch * 128 + e.a); o != own.end()) dt[i] = o->second; }
          if (!bass && !(piano && pedal)) continue;
          const std::vector<double>& v = bass ? plan.bass : plan.piano;
          double b = e.t / 0.5;
          for (const DrumTempo& x : tm)
            if (x.t <= e.t || &x == &tm.front()) b = x.beat + (e.t - x.t) / x.len;
          const double q = std::clamp(b, 0.0, double(v.size() - 1));
          const size_t k = std::min(v.size() - 2, size_t(q));
          dt[i] = v[k] + (q - k) * (v[k + 1] - v[k]);
        }
        // (a piano's key struck again is let go before it, whatever the two notes' moves)
        std::map<int, size_t> last;
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
          if (!own.count(id)) continue;
          if (kind == 0x80 || (kind == 0x90 && e.b == 0)) last[id] = i;
          else if (kind == 0x90)
            if (auto l = last.find(id); l != last.end()) dt[l->second] = std::min(dt[l->second], e.t + dt[i] - 0.001 - song.ev[l->second].t);
        }
        // (the lengths and 4's weight: a walking part on the grid; a note let go never after its next)
        int shaped = 0;
        if (manner.kind != BassManner::kNone) {
          std::fill(pg, pg + 16, 0);
          std::map<int, size_t> open;
          struct Line { size_t on, off; };
          std::map<int, std::vector<Line>> lines;
          for (size_t i = 0; i < song.ev.size(); ++i) {
            const Event& e = song.ev[i];
            const int ch = e.status & 15, kind = e.status & 0xf0;
            if (kind == 0xc0) pg[ch] = e.a;
            if (!isBass(ch) || e.skip || e.dead || e.thump || gridN[ch] < 0.9 * allN[ch]) continue;
            if (kind == 0x90 && e.b > 0) { open[ch * 128 + e.a] = lines[ch].size(); lines[ch].push_back({i, size_t(-1)}); }
            else if (kind == 0x80 || kind == 0x90)
              if (auto o = open.find(ch * 128 + e.a); o != open.end()) { lines[ch][o->second].off = i; open.erase(o); }
          }
          for (auto& [ch, l] : lines)
            for (size_t k = 0; k + 1 < l.size(); ++k) {
              Event &on = song.ev[l[k].on], &nx = song.ev[l[k + 1].on];
              if (l[k].off == size_t(-1)) continue;
              bool deadBetween = false;  // (its gap is a dead note's: left as let go for it)
              for (size_t j = l[k].on; j < l[k + 1].on; ++j) deadBetween |= (song.ev[j].dead || song.ev[j].thump) && (song.ev[j].status & 15) == (on.status & 15);
              if (deadBetween) continue;
              double b = on.t / 0.5, len = 0.5;
              for (const DrumTempo& x : tm)
                if (x.t <= on.t || &x == &tm.front()) { b = x.beat + (on.t - x.t) / x.len; len = x.len; }
              if (on.t < breathAt && nx.t > breathAt) continue;  // (let go for the breath before the final note)
              const double gap = (nx.t - on.t) / len;
              if (gap < 0.8 || gap > 1.2 || std::fabs(b - std::round(b)) > 0.15) continue;
              const int in = int(std::lround(b - bpb * std::floor((b + 0.2) / bpb)));
              const Feel feel = grooves.feelAt(b);
              const double share = std::min(0.99, (in % 2 == 1 ? manner.back : manner.front) * (1 + 0.05 * feel.sorrow - 0.1 * feel.menace));
              Event& off = song.ev[l[k].off];
              const double held = (off.t - on.t) / std::max(1e-6, nx.t - on.t);
              if (share > 0 && held > 0.5) { off.t = std::min(on.t + share * (nx.t - on.t), nx.t - 0.002); ++shaped; }
              if (in == int(bpb) - 1 && manner.launch > 0) on.b = uint8_t(std::clamp(int(std::lround(on.b * (1 + 0.05 * manner.launch))), 1, 127));
            }
        }
        std::fprintf(stderr, "  (the bassist's manner: %s; %d quarters' lengths shaped)\n", manner.why.c_str(), shaped);
        for (size_t i = 0; i < song.ev.size(); ++i)
          if (dt[i] != 0) song.ev[i].t = std::max(0.0, song.ev[i].t + dt[i]);
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "  (%s)\n", pocket.c_str());
        pianoLean = plan.piano;
      }
    }
    // The brushes' lag through the song (planSwirlLag), from the drummer's own place.
    {
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::vector<SwirlLagBeat> q;
      std::vector<int> n;
      int pg[16] = {};
      auto beatOf = [&](double t) {
        DrumTempo x = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= t) x = y;
        return x.beat + (t - x.t) / x.len;
      };
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind != 0x90 || e.b == 0 || e.skip || ch == 9) continue;
        const size_t k = size_t(std::max(0.0, std::floor(beatOf(e.t) + 0.15)));
        if (q.size() <= k) { q.resize(k + 1); n.resize(k + 1, 0); }
        const bool bass = ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39);
        q[k].bass += bass && !e.dead && !e.thump;
        q[k].others |= !bass;
        q[k].level = (std::max(0.0, q[k].level) * n[k] + e.b) / (n[k] + 1);
        ++n[k];
      }
      SongClock& sc = SongClock::get();
      for (size_t k = 0; k < q.size(); ++k)
        if (k < sc.melody.size()) q[k].melody = sc.melody[k];
      std::string said;
      const std::vector<double> y = planSwirlLag(q, bpb, grooves, &said);
      for (size_t k = 0; k < y.size(); ++k) {
        double len = 0.5;
        for (const DrumTempo& x : tm)
          if (x.beat <= k) len = x.len;
        sc.swirlDeep.push_back(float(y[k]));
        sc.swirlLate.push_back(float(std::min(0.002 + 0.016 * y[k], 0.04 * len)));
      }
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
    // The pianist's parallel movements and the way out of them (planParallels), against the pocket's course: a part on the
    // grid or played in (the owner: "I like the PARALLEL_PLAYED heuristics"; PJ_PARALLEL_PLAYED 0: only on the grid).
    {
      static const bool kPlayed = knob("PJ_PARALLEL_PLAYED", 1) > 0;
      std::map<int, std::vector<BassPlayed>> line;
      std::map<int, std::vector<std::pair<size_t, size_t>>> where;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x80 || e.b == 0) {
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { line[ch][o->second].off = e.t; where[ch][o->second].second = i; open.erase(o); }
          continue;
        }
        if (pg[ch] > 5 || e.skip || (!kPlayed && gridN[ch] < 0.9 * allN[ch])) continue;
        open[ch * 128 + e.a] = line[ch].size();
        line[ch].push_back({e.t, e.t + 0.1, e.a, e.b});
        where[ch].push_back({i, size_t(-1)});
      }
      std::vector<Event> add;
      bool moved = false;
      std::vector<BassPlayed> bassLine;
      std::fill(pg, pg + 16, 0);
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind == 0x90 && e.b > 0 && !e.skip && !e.dead && !e.thump && ch != 9 && (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39))) bassLine.push_back({e.t, e.t + 0.1, e.a, e.b});
      }
      for (auto& [ch, l] : line) {
        std::string said;
        const bool grid = gridN[ch] >= 0.9 * allN[ch];  // (one played in has its own lean: not the pocket's)
        const ParallelPlan p = planParallels(l, bassLine, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, dir.ballad, grooves, jazzClock.ride, jazzClock.bass,
                                             grid ? pianoLean : std::vector<double>{}, &said);
        for (const auto& g : p.graces) {
          Event e = song.ev[where[ch][g.of].first];
          e.t = std::max(0.0, g.t);
          e.a = uint8_t(g.key);
          e.b = uint8_t(g.velocity);
          e.cue = -1;
          add.push_back(e);
          e.t = g.off;
          e.status = uint8_t(0x80 | ch);
          e.b = 0;
          add.push_back(e);
        }
        for (auto& [a, z] : p.bloom) {
          int held = 0;
          bool own = false;
          for (const Event& e : song.ev) {
            if ((e.status & 0xf0) != 0xb0 || (e.status & 15) != ch || e.a != 64) continue;
            if (e.t <= a) held = e.b;
            own |= e.t > a && e.t < z + 0.1;
          }
          if (held >= 64 || own) continue;
          Event e{a, 0, uint8_t(0xb0 | ch), 64, 127};
          add.push_back(e);
          e.t = z;
          e.b = 0;
          add.push_back(e);
        }
        // (the pedal, held over a landing and not lifted there in the file: up as it sounds, down again after)
        for (double t : p.clear) {
          int held = 0;
          bool own = false;
          for (const Event& e : song.ev) {
            if ((e.status & 0xf0) != 0xb0 || (e.status & 15) != ch || e.a != 64) continue;
            if (e.t <= t) held = e.b;
            own |= e.t > t - 0.25 && e.t < t + 0.25 && e.b < 64;
          }
          if (held < 64 || own) continue;
          Event e{t, 0, uint8_t(0xb0 | ch), 64, 0};
          add.push_back(e);
          e.t = t + 0.11;
          e.b = uint8_t(held);
          add.push_back(e);
        }
        for (const auto& m : p.moves) {
          const auto [on, off] = where[ch][m.note];
          song.ev[on].t = std::max(0.0, l[m.note].t + m.dt);
          song.ev[on].b = uint8_t(m.velocity);
          if (off != size_t(-1)) song.ev[off].t = std::max(m.off >= 0 ? m.off : l[m.note].off + m.dt, song.ev[on].t + 0.005);
          moved = true;
        }
        // (a key struck again is let go before it)
        std::map<int, size_t> last;
        for (size_t k = 0; k < l.size(); ++k) {
          if (auto q = last.find(l[k].key); q != last.end()) {
            const auto [on, off] = where[ch][q->second];
            if (off != size_t(-1) && l[q->second].off <= l[k].t) song.ev[off].t = std::max(std::min(song.ev[off].t, song.ev[where[ch][k].first].t - 0.001), song.ev[on].t + 0.0005);
          }
          last[l[k].key] = k;
        }
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      }
      song.ev.insert(song.ev.end(), add.begin(), add.end());
      if (moved || !add.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  }
  if (!barJumps.empty()) {  // (from here on the file's beats again)
    song.tempo = fileTempo;
    song.barTicks = fileBar;
    for (std::vector<double>* v : {&bandOff.off, &bandLoud.go, &jazzClock.ride, &jazzClock.bass, &jazzClock.drive, &jazzClock.free}) {
      std::vector<double> w;
      for (size_t q = 0; size_t(barBeat(double(q))) < v->size(); ++q) w.push_back((*v)[size_t(barBeat(double(q)))]);
      *v = std::move(w);
    }
  }
  // A busy texture lightens its held notes' bodies (src/busylight.h, the owner's 2026-12-06; PJ_BUSY_LIGHTEN): the
  // body velocity under the key's, through the instrument's own curve; a note slurred into, its key too.
  {
    std::vector<LightNote> ln;
    std::vector<size_t> at;              // (each note's note-on event)
    std::vector<const Instrument*> ins;
    std::vector<int> prog;               // (its program)
    std::map<int, size_t> open;          // (ch * 128 + key -> its note)
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      if (kind == 0x90 && e.b > 0) {
        if (e.skip) continue;
        const Instrument* in = ch == 9 ? nullptr : forProgram(pr[ch]);
        LightNote n{e.t, e.t + 0.05, ch, e.a};
        n.drum = ch == 9;
        n.holds = in && holdsTone(*in) && !synthHolds(*in) && std::strcmp(in->name, "voice-lead") != 0;
        if (e.cue >= 0 && e.cue < int(dir.cues.size())) {
          n.melody = dir.cues[size_t(e.cue)].v[kCueMelody] > 0.5f;
          n.climax = dir.cues[size_t(e.cue)].v[kCueClimax] > 0.5f;
        }
        if (ch != 9) open[ch * 128 + e.a] = ln.size();
        ln.push_back(n);
        at.push_back(i);
        ins.push_back(in);
        prog.push_back(pr[ch]);
      } else if (ch != 9) {
        auto it = open.find(ch * 128 + e.a);
        if (it != open.end()) { ln[it->second].off = std::max(ln[it->second].on + 0.01, e.t); open.erase(it); }
      }
    }
    LightStats ls;
    const std::vector<double> db = planBusyLight(ln, &ls);
    // (slurred into: the part's note before it ends within 30 ms of its start, or overlaps it, joined to it by a slur
    // or a semi-slur (kCueJoin 1, 2) or, a bow's, in the same planned stroke (kCueBow), and no other note of the part
    // begins with it: a line's, not a chord's. A tongued or rebowed note keeps its attack.)
    std::vector<int> prevOn(16, -1), prevOf(ln.size(), -1);
    std::vector<char> slur(ln.size(), 0), bell(ln.size(), 0);
    const int kBell = bellShape();
    // (the meter's and the roles' hierarchy: each note's place in the bar and the part's role then, src/busylight.h
    // MeterShape, Phrasing.md 2.5d)
    std::vector<double> wgt(ln.size(), 0.55);
    std::vector<char> upb(ln.size(), 0);
    std::vector<MeterPlace> place(ln.size());
    const std::vector<double> role = planRoles(ln);
    {
      std::vector<std::pair<uint64_t, long>> mt = song.meters;
      std::sort(mt.begin(), mt.end());
      for (size_t k = 0; k < ln.size(); ++k) {
        bool u = false;
        if (meterOn()) wgt[k] = meterWeight(song.ev[at[k]].tick, song.div, mt, song.barTicks, &u, &place[k]);
        upb[k] = u;
      }
    }
    auto secOfTick = [&](uint64_t tick) {
      const double b = double(tick) / std::max(1, song.div);
      size_t q = 0;
      while (q + 1 < song.tempo.size() && song.tempo[q + 1].beat <= b) ++q;
      return song.tempo.empty() ? b * 0.5 : song.tempo[q].t + (b - song.tempo[q].beat) * song.tempo[q].len;
    };
    // (an off-beat phrase beginning's case, src/busylight.h MeterStart: after 0.2 s of the part's silence, off the
    // bar's 1 and its half-bar anchor)
    int startCount[5] = {};
    std::vector<char> startOf(ln.size(), char(kOnBeat));
    auto startCase = [&](size_t k) -> int {
      if (!meterOn()) return kOnBeat;
      const MeterPlace& mp = place[k];
      if (mp.bar <= 0 || mp.pos == 0 || (mp.bar >= 4L * song.div && mp.pos == mp.bar / 2)) return kOnBeat;
      const int pv = prevOf[k];
      const double rest = pv >= 0 ? ln[k].on - ln[size_t(pv)].off : 1e9;
      if (rest < 0.2) return kOnBeat;
      // (the next strong beat: the next bar's 1, or a long bar's half-bar anchor before it)
      uint64_t strong = mp.barStart + uint64_t(mp.bar);
      if (mp.bar >= 4L * song.div && mp.pos < mp.bar / 2) strong = mp.barStart + uint64_t(mp.bar / 2);
      const double ts = secOfTick(strong), tb = secOfTick(strong) - secOfTick(strong - uint64_t(std::max(1L, mp.beat)));
      if (ln[k].off > ts + 0.06) return kSyncope;
      const Event& e = song.ev[at[k]];
      const bool cued = e.cue >= 0 && e.cue < int(dir.cues.size());
      if ((pv >= 0 && rest < 0.8 && std::abs(ln[k].key - ln[size_t(pv)].key) >= 7) || (cued && dir.cues[size_t(e.cue)].v[kCueAccent] > 0.5f)) return kRhetoric;
      if (ts - ln[k].on <= tb + 0.02) return kPickup;
      return kAnswer;
    };
    auto rising = [&](size_t k) {  // (a rising line: the two steps before it up, by a tone or two at most)
      const int a = prevOf[k], b = a >= 0 ? prevOf[size_t(a)] : -1;
      if (a < 0 || b < 0) return false;
      const int d1 = ln[k].key - ln[size_t(a)].key, d2 = ln[size_t(a)].key - ln[size_t(b)].key;
      return d1 >= 1 && d1 <= 4 && d2 >= 1 && d2 <= 4;
    };
    auto shapeOf = [&](size_t k) {
      startOf[k] = char(startCase(k));
      return meterShape(wgt[k], role[k], rising(k), upb[k], startOf[k]);
    };
    double sumW[3] = {}, nW[3] = {};  // (the stats: the keys' accents by the role: carrying, between, accompanying)
    int keys = 0;
    for (size_t k = 0; k < ln.size(); ++k) {
      const LightNote& n = ln[k];
      const int pv = n.drum ? -1 : prevOn[n.ch];
      if (!n.drum) prevOn[n.ch] = int(k);
      if (n.drum || !ins[k]) continue;
      Event& e = song.ev[at[k]];
      bool slurred = false;
      if (pv >= 0 && ln[size_t(pv)].on < n.on - 0.03 && ln[size_t(pv)].off > n.on - 0.03) {
        const Event& p = song.ev[at[size_t(pv)]];
        const bool cued = e.cue >= 0 && e.cue < int(dir.cues.size()), pcued = p.cue >= 0 && p.cue < int(dir.cues.size());
        const long join = cued ? std::lround(dir.cues[size_t(e.cue)].v[kCueJoin]) : 0;
        const float bow = cued ? dir.cues[size_t(e.cue)].v[kCueBow] : 0.0f, pbow = pcued ? dir.cues[size_t(p.cue)].v[kCueBow] : 0.0f;
        const bool bound = join == 1 || join == 2 || (join == 0 && bow != 0 && bow == pbow);
        slurred = bound && (k + 1 >= ln.size() || ln[k + 1].ch != n.ch || ln[k + 1].on > n.on + 0.02);
      }
      prevOf[k] = pv, slur[k] = slurred;
      // (the double reeds', the clarinets' and the choir's: their bell shapes, below)
      bell[k] = kBell > 0 && n.holds && bellProgram(prog[k]);
      if (db[k] >= 0 || bell[k]) continue;
      const MeterShape ms = shapeOf(k);
      ++startCount[int(startOf[k])];
      const double ldb = db[k] * ms.body;
      const int base = e.body > 0 ? e.body : e.b;
      const int body = voicedVelocity(ins[k]->name, base, ldb);
      if (body < 1 || body >= base) continue;
      e.body = uint8_t(body);
      if (slurred) {
        e.b = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.b, ldb)));
        ++keys;
      } else if (ms.keyDb != 0) {  // (its attack by its place and role: the bow's, the breath's)
        e.b = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.b, ms.keyDb)));
        e.body = uint8_t(std::min<int>(e.body, e.b));
        const int rc = role[k] > 0.75 ? 0 : role[k] > 0.25 ? 1 : 2;
        sumW[rc] += std::abs(ms.keyDb), ++nW[rc];
      }
      if (std::getenv("PJ_BUSY_LIGHTEN_LOG")) std::fprintf(stderr, "  light %.3f %.3f ch %d key %d %+.2f dB%s w %.2f r %.2f start %d\n", n.on, n.off, n.ch + 1, n.key, db[k], slurred ? " slurred" : "", wgt[k], role[k], int(startOf[k]));
    }
    if (ls.lightened)
      std::fprintf(stderr, "  the busy texture lightens: %d of %d held notes' bodies, %.1f dB on average (at most %.1f), %d slurred into whole; busy %.0f %% of the time\n",
                   ls.lightened, ls.notes, ls.sumDb / ls.lightened, ls.most, keys, 100 * ls.busyShare);
    if (meterOn() && nW[0] + nW[1] + nW[2] > 0)
      std::fprintf(stderr, "  ... by the meter and the roles (Phrasing.md 2.5d): the attacks moved by their place, on average %.2f dB carrying the line (%.0f), %.2f between (%.0f), %.2f accompanying (%.0f)\n",
                   nW[0] ? sumW[0] / nW[0] : 0.0, nW[0], nW[1] ? sumW[1] / nW[1] : 0.0, nW[1], nW[2] ? sumW[2] / nW[2] : 0.0, nW[2]);
    // The bell shapes (src/busylight.h bellDb, PJ_BELL_SHAPE): a double reed's, a clarinet's or a choir's slur group --
    // its attacked note and the notes slurred on from it -- one course of the body over the group's time, drawn by
    // the group's lightening (its notes' by their lengths). Each note carries its own stretch of it (Event::course);
    // a slurred note's key goes on where the course is (no attack of its own, no bump), the first note's key speaks.
    if (kBell > 0) {
      std::vector<int> groupOf(ln.size(), -1);
      std::vector<std::vector<size_t>> groups;
      for (size_t k = 0; k < ln.size(); ++k) {
        if (!bell[k]) continue;
        const int pv = prevOf[k];
        if (slur[k] && pv >= 0 && groupOf[size_t(pv)] >= 0 && groups[size_t(groupOf[size_t(pv)])].back() == size_t(pv)) {
          groupOf[k] = groupOf[size_t(pv)];
        } else {
          groupOf[k] = int(groups.size());
          groups.emplace_back();
        }
        groups[size_t(groupOf[k])].push_back(k);
      }
      int shaped = 0, notes = 0, kinds[2] = {}, reedKinds[2] = {};
      std::vector<float> impulses;
      double sumDb = 0, sumEnd = 0, sumLen = 0;
      for (const auto& g : groups) {
        const double on0 = ln[g.front()].on, len = std::max(0.02, ln[g.back()].off - on0);
        double w = 0, sum = 0;
        for (size_t k : g) w += ln[k].off - ln[k].on, sum += (ln[k].off - ln[k].on) * db[k];
        double gdb = w > 0 ? sum / w : 0;
        if (gdb > -0.05) continue;
        // (which shape: the director's, by the group, src/busylight.h bellChoose)
        BellGroup bg;
        bg.len = len, bg.meanNote = w / double(g.size());
        if (!song.tempo.empty()) {
          size_t q = 0;
          while (q + 1 < song.tempo.size() && song.tempo[q + 1].t <= on0) ++q;
          bg.beat = song.tempo[q].len;  // (s a quarter)
        }
        for (size_t k : g) bg.climax |= ln[k].climax;
        {
          const Event& le = song.ev[at[g.back()]];
          bg.cadence = le.cue >= 0 && le.cue < int(dir.cues.size()) && dir.cues[size_t(le.cue)].v[kCuePhraseEnd] > 0.5f;
        }
        bg.repeated = g.size() == 1 && prevOf[g[0]] >= 0 && ln[size_t(prevOf[g[0]])].key == ln[g[0]].key && ln[g[0]].on - ln[size_t(prevOf[g[0]])].on < 1.0;
        bg.choir = prog[g[0]] >= 52 && prog[g[0]] <= 54;
        bg.sigh = g.size() == 2 && ln[g[1]].key < ln[g[0]].key;
        int kind = bellChoose(bg);
        if (kind <= 0) continue;
        const MeterShape ms = shapeOf(g[0]);
        if (ms.swell && bellShape() == 3) kind = 2;  // (an off-beat tied over a strong beat: its bloom there)
        ++startCount[int(startOf[g[0]])];
        gdb *= ms.body;
        ++shaped, ++kinds[kind == 2];
        if (!bg.choir) ++reedKinds[kind == 2];
        sumDb += gdb, sumEnd += bellDb(gdb, len, 1, kind, ms.depth, ms.curve), sumLen += len;
        for (size_t j = 0; j < g.size(); ++j) {
          const size_t k = g[j];
          Event& e = song.ev[at[k]];
          const char* name = ins[k]->name;
          const int base = e.body > 0 ? e.body : e.b;
          const double u0 = (ln[k].on - on0) / len, u1 = (ln[k].off - on0) / len, vdb = velocityDb(name, base);
          BodyCourse c;
          c.len = float(std::max(0.02, ln[k].off - ln[k].on));
          for (int q = 0; q < BodyCourse::kPoints; ++q)
            c.d[q] = float(std::clamp(velocityForDb(name, vdb + bellDb(gdb, len, u0 + (u1 - u0) * q / (BodyCourse::kPoints - 1), kind, ms.depth, ms.curve)), 1.0, 127.0) - base);
          c.depth = float(-gdb), c.speaks = j == 0, c.onset = float(bellOnset(gdb, kind));
          if (j == 0 && kind == 1 && bg.choir) {  // (the start's impulse, planned by what kind of start it is)
            const int pv = prevOf[k];
            const double rest = pv >= 0 ? ln[k].on - ln[size_t(pv)].off : 1e9;
            double s = 0;
            s += rest >= 0.4 ? 1 : 0;                                          // (a phrase's first note)
            s += rest >= 2.0 ? 1 : 0;                                          // (a new entry)
            if (song.barTicks > 0 && song.div > 0 && long(e.tick % uint64_t(song.barTicks)) < song.div / 16) s += 0.5;  // (a downbeat)
            if (pv >= 0 && ln[k].key - ln[size_t(pv)].key >= 5) s += 0.5;     // (a leap up)
            const bool cued = e.cue >= 0 && e.cue < int(dir.cues.size());
            if (e.b >= base + 8 || (cued && dir.cues[size_t(e.cue)].v[kCueAccent] > 0.3f)) s += 0.5;  // (an accent)
            double str = 1 + 0.4 * s;
            if (pv >= 0 && ln[size_t(pv)].key == ln[k].key && rest < 0.4) str *= 0.5;  // (a repeated figure's)
            c.impulse = float(bellImpulse(kind, true, str * ms.impulse));
            impulses.push_back(c.impulse);
          }
          e.body = uint8_t(base);
          e.course = c;
          // (the swell's first key half way down to where its course begins: softer, but not so soft that the reed's or the
          // voice's start changes its kind: the whole way, the oboe's first 30 ms 9.6 dB under the note unlightened)
          if (j > 0 || kind == 2)
            e.b = uint8_t(std::clamp(int(std::lround(velocityForDb(name, velocityDb(name, e.b) + (j > 0 ? 1.0 : 0.5) * bellDb(gdb, len, u0, kind, ms.depth, ms.curve)))), 1, 127));
          if (j == 0 && ms.keyDb != 0) {  // (the group's attack by its place and role)
            e.b = uint8_t(std::clamp(int(std::lround(velocityForDb(name, velocityDb(name, e.b) + ms.keyDb))), 1, 127));
            const int rc = role[k] > 0.75 ? 0 : role[k] > 0.25 ? 1 : 2;
            sumW[rc] += std::abs(ms.keyDb), ++nW[rc];
          }
          ++notes;
          if (std::getenv("PJ_BUSY_LIGHTEN_LOG"))
            std::fprintf(stderr, "  bell%s %.3f %.3f ch %d key %d: start %d w %.2f r %.2f group %.2f s %+.2f dB, %+.2f .. %+.2f dB, velocity %d%+.1f .. %+.1f\n", kind == 2 ? "(swell)" : "", ln[k].on, ln[k].off, ln[k].ch + 1,
                         ln[k].key, int(startOf[g[0]]), wgt[g[0]], role[g[0]], len, gdb, bellDb(gdb, len, u0, kind, ms.depth, ms.curve), bellDb(gdb, len, u1, kind, ms.depth, ms.curve), base, c.d[0], c.d[BodyCourse::kPoints - 1]);
        }
      }
      if (shaped)
        std::fprintf(stderr, "  ... the reeds' and the choir's shaped: %d groups (%d bells, %d swells; the reeds' %d and %d) of %d notes (%.2f s long on average), %.1f dB on average, %.1f at their ends\n",
                     shaped, kinds[0], kinds[1], reedKinds[0], reedKinds[1], notes, sumLen / shaped, sumDb / shaped, sumEnd / shaped);
      if (!impulses.empty()) {
        std::sort(impulses.begin(), impulses.end());
        auto pc = [&](double q) { return 100 * impulses[size_t(q * double(impulses.size() - 1))]; };
        std::fprintf(stderr, "  ... the choir's bells' starts with an impulse: %zu, of the pressure %.1f %% (10th) %.1f (median) %.1f (90th) %.1f (most)\n",
                     impulses.size(), pc(0.1), pc(0.5), pc(0.9), pc(1));
      }
    }
    // The string section's place in a tutti (the owner on the chorus: "the strings are usually much less prominent, like
    // 4 db less at least in the first minute"; Phrasing.md 2.5e): the section (General MIDI 48-51) accompanying the parts
    // that carry (planRoles) in a busy texture plays PJ_STRINGS_BACK (4) dB under, through its velocity (the bows'
    // speed and weight, the section's drive) on its keys and its bodies alike: all of it below a role of 0.3, none
    // from 0.8 (a motif's entry, the strings carrying), by the busy line (none under 0.1, all from 0.5).
    {
      // (asked as heard against the band: the section's own level moves ~0.7 dB a dB of its velocity's curve, and the
      // band with it; PJ_STRINGS_BACK_VEL the velocity's dB a dB asked, measured on the chorus's first minute)
      static const double kBack = knob("PJ_STRINGS_BACK", 4), kVel = knob("PJ_STRINGS_BACK_VEL", 1.8);
      int backed = 0;
      double sumBack = 0;
      // (only under a carrier that is not a string: the trumpets, the choir, the winds; in a string-led texture the
      // strings are the band and their balance their own. Each 0.5 s: the part carrying most, a bowed string's or not)
      auto bowed = [](int p) { return p >= 40 && p <= 51; };
      const double kBin = 0.5;
      double tEnd = 0;
      for (const LightNote& n : ln) tEnd = std::max(tEnd, n.on);
      std::vector<double> topRole(size_t(tEnd / kBin) + 2, -1.0);
      std::vector<char> topString(topRole.size(), 0);
      for (size_t k = 0; k < ln.size(); ++k) {
        if (!ln[k].holds || ln[k].drum) continue;
        const size_t b = size_t(ln[k].on / kBin);
        if (role[k] > topRole[b] + 1e-9 || (std::abs(role[k] - topRole[b]) <= 1e-9 && !bowed(prog[k]))) topRole[b] = role[k], topString[b] = bowed(prog[k]);
      }
      auto stringLed = [&](double t) {  // (the bin and its neighbours: a string carrying most there)
        const long b = long(t / kBin);
        double best = -1;
        bool str = false;
        for (long v = b - 1; v <= b + 1; ++v)
          if (v >= 0 && v < long(topRole.size()) && topRole[size_t(v)] > best) best = topRole[size_t(v)], str = topString[size_t(v)];
        return str;
      };
      for (size_t k = 0; kBack > 0 && meterOn() && k < ln.size(); ++k) {
        if (!ins[k] || !ln[k].holds || ln[k].drum || prog[k] < 48 || prog[k] > 51 || stringLed(ln[k].on)) continue;
        const double t = ln[k].on + 0.5 * std::min(ln[k].off - ln[k].on, 2.0);
        const size_t i = std::min(ls.line.empty() ? 0 : ls.line.size() - 1, size_t(std::max(0.0, t / ls.step)));
        const double busy = ls.line.empty() ? 0.0 : std::clamp((ls.line[i] - 0.1) / 0.4, 0.0, 1.0);
        const double back = kBack * busy * std::clamp((0.8 - role[k]) / 0.5, 0.0, 1.0);
        if (back < 0.05) continue;
        Event& e = song.ev[at[k]];
        if (e.body > 0) e.body = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.body, -kVel * back)));
        e.b = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.b, -kVel * back)));
        ++backed, sumBack += back;
      }
      if (backed) std::fprintf(stderr, "  ... the string section accompanying in the tutti: %d notes %.1f dB under on average\n", backed, sumBack / backed);
    }
    if (startCount[1] + startCount[2] + startCount[3] + startCount[4])
      std::fprintf(stderr, "  ... off-beat phrase beginnings (lightened notes and bell groups): %d pickups, %d answers after a rest on the beat, %d syncopes over a strong beat, %d rhetorical\n",
                   startCount[kPickup], startCount[kAnswer], startCount[kSyncope], startCount[kRhetoric]);
  }
}

}  // namespace playsong
}  // namespace pajupilli
