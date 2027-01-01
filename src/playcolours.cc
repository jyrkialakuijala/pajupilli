// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the players a file leaves out or plays
// plainly (charrasca, triangle, son), pedals, pads tied, notes sent early.
#include "playsong.h"

#include <algorithm>
#include <array>
#include <cctype>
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

#include "band.h"
#include "cowbellplan.h"
#include "director.h"
#include "drumkit.h"
#include "ebass.h"
#include "handdrum.h"
#include "harpsichord.h"
#include "heard.h"
#include "implplan.h"
#include "instrument.h"
#include "knob.h"
#include "pianoinst.h"
#include "rideplan.h"
#include "scrapers.h"
#include "songclock.h"
#include "sonplan.h"
#include "tambplan.h"

namespace pajupilli {
namespace playsong {

void planColours(PlaySong& play) {
  auto& song = play.song;
  auto& wroteAlike = play.wroteAlike;
  auto& dir = play.dir;
  auto& jazzTime = play.jazzTime;
  auto& bandOff = play.bandOff;
  auto& jazzClock = play.jazzClock;
  auto& bassChannel = play.bassChannel;
  auto& latinPiece = play.latinPiece;
  const std::string& path = play.path;
  const auto kitProg = [&](int program) { return play.kitProg(program); };
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  charrascaTune() = 0;
  if (const double kCh = knob("PJ_CHARRASCA", 1); kCh > 0) {
    std::vector<size_t> tri;
    std::map<long, int> bars;
    std::set<long> guiroBars;
    int kinds[6] = {};
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto barOf = [&](const Event& e) { return long(std::floor(double(e.tick) / song.div / bpb)); };
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      if (e.status != 0x99 || e.b == 0 || e.skip) continue;
      const int k = e.a;
      const int kind = k >= 60 && k <= 64 ? 0 : k == 65 || k == 66 ? 1 : k == 75 ? 2 : k == 73 || k == 74 ? 3
                       : k == 56 || (k >= kKeyCowbellStroke0 && k < kKeyCowbellStroke0 + 16) || (k >= kKeyCowbellMounted0 && k < kKeyCowbellMounted0 + 16) ? 4
                       : k == 69 || k == 70 ? 5 : -1;
      if (kind >= 0) ++kinds[kind];
      if (kind == 3) guiroBars.insert(barOf(e));
      if (k == 80 || k == 81) { tri.push_back(i); ++bars[barOf(e)]; }
    }
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    const char* named = nullptr;
    for (const char* w : {"cumbia", "porro", "vallenato", "manisero", "peanut vendor", "mariachi", "ranchera", "sonidera", "tejano", "norteno", "merengue", "mexican", "mexico"})
      if (words.find(std::string(" ") + w) != std::string::npos) named = w;
    const int six = int(std::count_if(kinds, kinds + 6, [](int n) { return n >= 16; }));
    const int dense = int(std::count_if(bars.begin(), bars.end(), [](const auto& b) { return b.second >= 2; }));
    if (tri.size() >= 32 && dense >= 0.7 * bars.size() && (named || six == 6)) {
      // The hand's cycle (the owner's recordings): up, longer; down; down winding down; and again. Where the cycle is
      // at each stroke: the cheapest path, an open triangle stroke most likely the up, a muted one the winding
      // down (a file may type the downs open or muted: Omm, OOm); a wait of two strokes' time is the long stroke.
      std::vector<double> gaps;  // (in the score's quarters: a ritardando's waits are not longer strokes)
      for (size_t q = 0; q + 1 < tri.size(); ++q) gaps.push_back((double(song.ev[tri[q + 1]].tick) - double(song.ev[tri[q]].tick)) / song.div);
      std::vector<double> sorted = gaps;
      std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
      const double unit = std::max(0.05, sorted[sorted.size() / 2]);
      gaps.push_back(4 * unit);
      const size_t n = tri.size();
      auto wait = [&](size_t q) { return q + 1 < n ? song.ev[tri[q + 1]].t - song.ev[tri[q]].t : 1.0; };  // (s)
      std::vector<std::array<double, 3>> cost(n);
      std::vector<std::array<int, 3>> from(n);
      for (size_t q = 0; q < n; ++q) {
        const bool open = song.ev[tri[q]].a == 81;
        const double here[3] = {open ? 0.0 : 2.0, open ? 0.5 : 0.4, open ? 1.0 : 0.0};
        const int step = q == 0 ? 1 : std::clamp(int(std::lround(gaps[q - 1] / unit)), 1, 12);
        for (int r = 0; r < 3; ++r) {
          cost[q][r] = q == 0 ? here[r] + (r ? 0.5 : 0) : 1e9;
          from[q][r] = r;
          if (q > 0)
            for (int p = 0; p < 3; ++p) {
              const bool next = (p + 1) % 3 == r, skipped = step > 1 && (p + step) % 3 == r, fresh = step >= 4 && r == 0;
              const double c = cost[q - 1][p] + here[r] + (next || skipped || fresh ? 0.0 : 1.2);
              if (c < cost[q][r]) { cost[q][r] = c; from[q][r] = p; }
            }
        }
      }
      std::vector<int> role(n);
      role[n - 1] = int(std::min_element(cost[n - 1].begin(), cost[n - 1].end()) - cost[n - 1].begin());
      for (size_t q = n - 1; q > 0; --q) role[q - 1] = from[q][role[q]];
      // (a muted triangle stroke is a soft note, a scrape of the cycle is not: half way to the strokes round it)
      std::vector<Event> add;
      int shorts = 0, longs = 0;
      for (size_t q = 0; q < n; ++q) {
        const Event& e = song.ev[tri[q]];
        if (guiroBars.count(barOf(e))) continue;
        int top = 0;
        for (size_t w = q >= 3 ? q - 3 : 0; w <= std::min(n - 1, q + 3); ++w) top = std::max(top, int(song.ev[tri[w]].b));
        const bool lng = gaps[q] > 1.5 * unit && gaps[q] < 3.5 * unit && wait(q) > 0.26 && wait(q) < 0.8;
        static const int kKey[3] = {1, 0, 2};
        Event x = e;
        x.a = uint8_t(kKeyCharrasca + (lng ? 3 : kKey[role[q]]));
        x.b = uint8_t(std::clamp((int(e.b) + top) / 2, 1, 127));
        x.cue = -1;
        add.push_back(x);
        shorts += role[q] == 2;
        longs += lng;
        x.status = 0x89;
        x.b = 0;
        x.t = e.t + std::min(0.2, 0.9 * wait(q));
        x.tick = e.tick + 1;
        add.push_back(x);
      }
      if (kCh < 2)
        for (size_t i : tri)
          if (!guiroBars.count(barOf(song.ev[i]))) song.ev[i].skip = true;
      if (!add.empty()) {
        charrascaPlays() = true;
        // Its ring tuned to the key the notes are in (a tube of another size): the G of the recordings on one of the degrees
        // the owner heard and liked (2026-12-01; research/scrapers_friction.md 6), the nearest with his order weighed.
        // Not if the key is not clear. PJ_CHARRASCA_TUNE 1, 0: as recorded; PJ_CHARRASCA_DEGREE: semitones over the
        // tonic (any distance, fractions too); PJ_CHARRASCA_SEMIS: by hand.
        static const double kTune = knob("PJ_CHARRASCA_TUNE", 1), kDegree = knob("PJ_CHARRASCA_DEGREE", -1);
        if (kTune > 0 && song.notesTonic >= 0 && song.notesFit >= 0.75 && song.notesLead >= 0.08) {
          const double ring = 69 + 12 * std::log2(kCharrascaRing / 440);
          double to = 99;
          double deg = 0;
          // (the least change of size, with what each degree is worse than the best, in semitones: the owner's order; the
          // tritone as 17/12 in major; in minor 7/5 ("great!"), 9/5, the sixth, 11/5)
          struct Degree { double st, worse; };
          const double t1712 = 12 * std::log2(17.0 / 12), t75 = 12 * std::log2(7.0 / 5), t95 = 12 * std::log2(9.0 / 5);
          std::vector<Degree> degrees = {{9, 0}, {11, 0.5}, {10, 0.5}, {5, 1}, {t1712, 1.5}, {2, 2}};
          if (song.notesMinor) degrees = {{t75, 0}, {t95, 0.75}, {9, 1.5}, {12 * std::log2(11.0 / 10), 1.5}};
          if (kDegree >= 0) degrees = {{kDegree, 0}};
          double least = 1e9;
          for (const Degree& d : degrees) {
            const double st = std::remainder(song.notesTonic + d.st - ring, 12.0), c = std::fabs(st) + d.worse;
            if (c < least) { least = c; to = st; deg = d.st; }
          }
          static const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
          static const char* kDegrees[12] = {"root", "minor second", "second", "minor third", "third", "fourth", "tritone", "fifth", "minor sixth", "sixth", "minor seventh", "seventh"};
          if (kDegree >= 0 || std::fabs(to) <= (song.notesMinor ? 5.1 : 3.5)) {
            charrascaTune() = to;
            std::fprintf(stderr, "  (the charrasca %+.2f semitones: its ring on %s, the %s (%+.0f cents) of %s%s)\n", to, kNames[(song.notesTonic + int(std::lround(deg))) % 12],
                         kDegrees[int(std::lround(deg)) % 12], 100 * (deg - std::lround(deg)), kNames[song.notesTonic], song.notesMinor ? " minor" : "");
          }
        }
        charrascaTune() = knob("PJ_CHARRASCA_SEMIS", charrascaTune());
        song.ev.insert(song.ev.end(), add.begin(), add.end());
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
        std::fprintf(stderr, "  (a charrasca %s the triangle: %zu scrapes, %d winding down, %d long; %s%s)\n", kCh < 2 ? "for" : "along with", add.size() / 2, shorts, longs, named ? "named " : "six kinds of Latin percussion", named ? named : "");
      }
    }
  }
  // A Brazilian piece's triangle that keeps a pattern (EthnicBeats.md): a ganza (the shaker) or a caxixi may be meant, General
  // MIDI having neither. Not the northeast's (baiao, forro, xote, xaxado): there it is a triangle. An open stroke is the
  // push or the gourd, a muted one the pull or the woven side; the hand's way back between two strokes an eighth's
  // pattern apart is heard softly. The ganza, or where metal rings through the piece already (cymbals, hi-hat, bells, vibes: two
  // strokes or more in half of the triangle's bars) the duller caxixi (the owner, 2026-12-01: the ganza liked with the piano alone,
  // the caxixi perhaps in a richer texture with metal in it; the ganza gentler, so for ballads). PJ_BRAZIL_TRIANGLE 3: so; 0: as written; 1 the ganza, 2 the caxixi.
  caxixiPlays() = false;
  if (int kBr = int(knob("PJ_BRAZIL_TRIANGLE", 3)); kBr > 0 && !charrascaPlays()) {
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    auto has = [&](std::initializer_list<const char*> ws) {
      for (const char* w : ws)
        if (words.find(std::string(" ") + w) != std::string::npos) return true;
      return false;
    };
    const bool brazil = has({"bossa", "samba", "jobim", "ipanema", "gilberto", "brazil", "brasil", "choro"});
    const bool northeast = has({"baiao", "forro", "xote", "xaxado"});
    std::vector<size_t> tri;
    std::map<long, int> bars;
    std::map<long, int> ownBars;  // (a bar's maraca, cabasa and shaker strokes of the file's own)
    std::map<long, int> metalBars;  // (a bar's strokes of ringing metal, the triangle's own not counted)
    int prog[16] = {};
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto barOf = [&](const Event& e) { return long(std::floor(double(e.tick) / song.div / bpb)); };
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) prog[ch] = e.a;
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      if (ch != 9) {
        const int p = prog[ch];  // (celesta, glockenspiel, music box, vibraphone; tubular bells; tinkle bell, agogo, steel drums)
        if ((p >= 8 && p <= 11) || p == 14 || (p >= 112 && p <= 114)) ++metalBars[barOf(e)];
        continue;
      }
      // (hi-hats, cymbals, tambourine, cowbell, agogos, jingle and bell)
      for (int k : {42, 44, 46, 49, 51, 52, 53, 54, 55, 56, 57, 59, 67, 68, 83, 84})
        if (e.a == k) ++metalBars[barOf(e)];
      if (e.a >= kKeyCowbellMounted0 && e.a < kKeyCowbellStroke0 + 16) ++metalBars[barOf(e)];
      if (e.a == 69 || e.a == 70 || e.a == 82) ++ownBars[barOf(e)];
      if (e.a == 80 || e.a == 81) { tri.push_back(i); ++bars[barOf(e)]; }
    }
    const int dense = int(std::count_if(bars.begin(), bars.end(), [](const auto& b) { return b.second >= 2; }));
    if (brazil && !northeast && tri.size() >= 32 && dense >= 0.7 * bars.size()) {
      int metal = 0;
      for (const auto& b : bars)
        if (auto m = metalBars.find(b.first); m != metalBars.end() && m->second >= 2) ++metal;
      if (kBr >= 3) kBr = !dir.ballad && 2 * metal >= int(bars.size()) ? 2 : 1;
      std::vector<Event> add;
      int strokes = 0, backs = 0;
      auto put = [&](const Event& from, double t, uint64_t tick, bool open, int velocity, double len) {
        Event x = from;
        x.t = t;
        x.tick = decltype(x.tick)(tick);
        x.a = uint8_t(kBr == 1 ? 82 : kKeyCaxixi + (open ? 0 : 1));
        x.b = uint8_t(std::clamp(velocity, 1, 127));
        x.cue = -1;
        add.push_back(x);
        x.status = 0x89;
        x.b = 0;
        x.t = t + len;
        x.tick = decltype(x.tick)(tick + 1);
        add.push_back(x);
      };
      for (size_t q = 0; q < tri.size(); ++q) {
        Event& e = song.ev[tri[q]];
        if (ownBars[barOf(e)] >= 3) continue;
        put(e, e.t, e.tick, e.a == 81, e.b, 0.08);
        ++strokes;
        if (q + 1 < tri.size()) {  // (a beat's wait: the hand back, on the eighth between)
          const Event& nx = song.ev[tri[q + 1]];
          const double gap = (double(nx.tick) - double(e.tick)) / song.div;
          if (gap > 0.8 && gap < 1.25) {
            put(e, 0.5 * (e.t + nx.t), (uint64_t(e.tick) + uint64_t(nx.tick)) / 2, false, int(std::lround(0.3 * (int(e.b) + int(nx.b)))), 0.06);
            ++backs;
          }
        }
        e.skip = true;
      }
      if (!add.empty()) {
        caxixiPlays() = kBr >= 2;
        song.ev.insert(song.ev.end(), add.begin(), add.end());
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
        std::fprintf(stderr, "  (a %s for the triangle: %d strokes, %d of the hand's way back; ringing metal in %d of its %zu bars%s)\n", kBr == 1 ? "ganza" : "caxixi", strokes, backs, metal, bars.size(), dir.ballad ? ", a ballad" : "");
      }
    }
  }
  // The Cuban son's lanes (sonplan.h, Microtiming.md 4.1): a Cuban piece by a word in its name, or all six kinds of Latin
  // percussion, whose drums stand on the grid. PJ_SON: the depth, 1; 0: as written.
  if (static const double kSon = knob("PJ_SON", 1); kSon > 0) {
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    bool cuban = false;
    for (const char* w : {"manisero", "peanut vendor", "guaracha", "guajira", "son cubano", "montuno", "mambo", "salsa", "cha cha", "chachacha", "rumba"})
      cuban |= words.find(std::string(" ") + w) != std::string::npos;
    int kinds[6] = {}, pg[16] = {};
    std::vector<SonNote> notes;
    std::vector<size_t> at;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0, k = e.a;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || e.skip) continue;
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t || &x == &song.tempo.front()) len = x.len;
      notes.push_back({double(e.tick) / song.div, e.t, len, k, e.b, ch == 9, ch != 9 && pg[ch] >= 32 && pg[ch] <= 39 && !e.dead && !e.thump,
                       ch != 9 && (pg[ch] <= 7 || (pg[ch] >= 24 && pg[ch] <= 28)) ? ch : -1});
      at.push_back(i);
      if (ch == 9) {
        const int q = k >= 60 && k <= 64 ? 0 : k == 65 || k == 66 ? 1 : k == 75 ? 2 : k == 73 || k == 74 ? 3 : k == 56 || (k >= 88 && k < 120) ? 4 : k == 69 || k == 70 ? 5 : -1;
        if (q >= 0) ++kinds[q];
      }
    }
    cubanPiece() = cuban || std::count_if(kinds, kinds + 6, [](int c) { return c >= 16; }) == 6;  // (the timbalero's cascara: handdrum.h)
    // (or a samba or a bossa by a word in its name, not the northeast's: its sixteenths. PJ_SAMBA: the depth, 1; 0: as written)
    static const double kSamba = std::clamp(knob("PJ_SAMBA", 1), 0.0, 2.0);
    auto word = [&](std::initializer_list<const char*> ws) {
      return std::any_of(ws.begin(), ws.end(), [&](const char* w) { return words.find(std::string(" ") + w) != std::string::npos; });
    };
    const bool samba = word({"samba", "batucada", "pagode", "choro"}), bossa = word({"bossa", "jobim", "ipanema", "gilberto", "brazil", "brasil"});
    const double sambaDepth = cubanPiece() || word({"baiao", "forro", "xote", "xaxado", "disco"}) ? 0 : samba ? kSamba : bossa ? 0.5 * kSamba : 0;
    if (cubanPiece() || sambaDepth > 0) {
      std::string said;
      const std::vector<SonMove> mv = cubanPiece() ? planSon(notes, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, kSon, &said) : planSamba(notes, sambaDepth, &said);
      if (!mv.empty()) {
        std::map<int, double> own;   // (a release goes with its note)
        std::map<int, size_t> gone;  // (... and comes before its key's next stroke)
        size_t j = 0;
        for (size_t i = 0; i < song.ev.size(); ++i) {
          Event& e = song.ev[i];
          const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
          if (j < at.size() && at[j] == i) {
            own[id] = mv[j].dt;
            e.t = std::max(0.0, e.t + mv[j].dt);
            if (auto g = gone.find(id); g != gone.end() && song.ev[g->second].t >= e.t) song.ev[g->second].t = std::max(0.0, e.t - 0.001);
            if (mv[j].weight != 1) {
              // (a cabasa's and a maraca's velocity also chooses the stroke, src/shaker.cc (the plan is of the knobs'
              // defaults): the weight stays within the stroke written)
              int least = 1, most = 127;
              if (e.a == 69 || e.a == 70)
                for (int edge : {e.a == 69 ? 45 : 50, e.a == 69 ? 80 : 99, e.a == 69 ? 105 : 110}) {
                  if (e.b > edge) least = edge + 1;
                  else { most = edge; break; }
                }
              e.b = uint8_t(std::clamp(int(std::lround(e.b * mv[j].weight)), least, most));
            }
            ++j;
          } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
            if (auto o = own.find(id); o != own.end()) { e.t = std::max(0.0, e.t + o->second); own.erase(o); gone[id] = i; }
          }
        }
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      }
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
  }
  // The tambourine player (tambplan.h, research/tambourine.md): each key 54 a hint that the
  // tambourine does something there; the player chooses what from the meter, the band and the
  // director's reading (after it: its tempo map and times), and may add a lead-in shake.
  {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> tamb;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && !e.skip) {
        if (ch == 9 && e.a == 54) tamb.push_back(i);
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      }
    }
    tambourinePlan().clear();
    if (!tamb.empty()) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      TambDirection td;
      td.jazz = dir.jazz;
      td.amped = dir.amped;
      td.riqq = dir.iqa.on;
      bool kit = false;  // (no kit: the tambourine of an orchestra, a concert player's)
      for (const DrumPlanNote& nn : notes)
        kit |= nn.drum && (nn.key == 35 || nn.key == 36 || nn.key == 38 || nn.key == 40 || nn.key == 42 || nn.key == 44 || nn.key == 46);
      td.classical = !kit && !dir.jazz && !dir.amped;
      std::string said;
      std::vector<TambPlanned> pl = planTambourine(notes, tm, td, &said);
      for (size_t j = 0; j < tamb.size(); ++j) {
        Event& e = song.ev[tamb[j]];
        if (pl[j].skip) e.skip = true;
        else e.b = uint8_t(std::clamp(pl[j].velocity, 1, 127));
      }
      bool add = false;
      for (size_t j = tamb.size(); j < pl.size(); ++j) {
        uint64_t tick = 0;
        for (const Event& e : song.ev)
          if (e.t <= pl[j].t) tick = e.tick;
        song.ev.push_back({pl[j].t, 0, uint8_t(0x99), uint8_t(54), uint8_t(std::clamp(pl[j].velocity, 1, 127))});
        song.ev.back().tick = tick;
        song.ev.push_back({pl[j].t + 0.05, 0, uint8_t(0x89), uint8_t(54), uint8_t(0)});
        song.ev.back().tick = tick;
        add = true;
      }
      if (add) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::sort(pl.begin(), pl.end(), [](const TambPlanned& a, const TambPlanned& b) { return a.t < b.t; });
      tambourinePlan() = pl;
      std::fprintf(stderr, "%s\n", said.c_str());
    }
  }
  // A trumpeter's breaths (src/breathplan.h): each ends at its note, where the note now is, and does
  // not begin before the tone before it has stopped.
  {
    std::vector<Event> in;
    double lastOff[16];
    std::fill(lastOff, lastOff + 16, -1e9);
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0x80 || (kind == 0x90 && e.b == 0)) lastOff[ch] = e.t;
      if (kind != 0x90 || e.b == 0 || e.air == 0 || e.skip) continue;
      const double want = 0.01 * (e.air & 127), secs = std::min(want, e.t - (lastOff[ch] + 0.06));  // (the tone's end and the lips' corners opening)
      if (secs < 0.06) continue;
      Event x{e.t - secs, 0, uint8_t(0xa0 | ch), uint8_t(std::clamp(int(std::lround(100 * secs)), 1, 127)), e.airLitres};
      x.foot = e.air & 128 ? 8 : 7;
      if (x.t >= 0) in.push_back(x);
    }
    if (!in.empty()) {
      song.ev.insert(song.ev.end(), in.begin(), in.end());
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  }
  // The rhythm section answers the director's mutes too: in a hushed phrase the drums (x 0.85, the ride's strokes between the beats
  // x 0.75) and the plucked bass (x 0.9) play softer, over a beat in and a beat out, and the bass drum and the toms are half damped.
  // Only parts written all at one velocity; half as much in jazz, whose drummer already plays with the band's level. PJ_HUSH: how much (1).
  if (static const double kHush = std::clamp(knob("PJ_HUSH", 1), 0.0, 2.0); kHush > 0 && dir.acts && !dir.mutes.empty()) {
    std::vector<std::pair<double, double>> spans;  // (beats)
    for (size_t i = 0; i < dir.mutes.size(); ++i)
      if (dir.mutes[i].second) spans.push_back({double(dir.mutes[i].first) / song.div, i + 1 < dir.mutes.size() ? double(dir.mutes[i + 1].first) / song.div : 1e9});
    auto hushAt = [&](double q) {
      double h = 0;
      for (const auto& [a, z] : spans) h = std::max(h, std::min(std::clamp(q - a + 0.25, 0.0, 1.0), std::clamp(z - q, 0.0, 1.0)));
      return h;
    };
    const double share = kHush * (jazzTime ? 0.5 : 1.0);
    int pg[16] = {}, hushed = 0;
    bool own67 = false;
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      own67 |= e.status == 0xb9 && e.a == 67;
      if (kind != 0x90 || e.b == 0 || e.skip || !wroteAlike[ch] || !(ch == 9 || (pg[ch] >= 32 && pg[ch] <= 37))) continue;
      const double q = double(e.tick) / song.div, h = hushAt(q);
      if (h <= 0) continue;
      const bool skip = ch == 9 && (e.a == 51 || e.a == 59) && std::fabs(q - std::round(q)) > 0.15;
      e.b = uint8_t(std::clamp(int(std::lround(e.b * (1 - share * h * (ch != 9 ? 0.10 : skip ? 0.25 : 0.15)))), 1, 127));
      ++hushed;
    }
    if (hushed > 0 && !own67) {
      for (const auto& [a, z] : spans)
        for (int on = 1; on >= 0; --on) {
          const double q = on ? a : z;
          if (q > 1e8) continue;
          const uint64_t tk = uint64_t(std::max(0.0, q * song.div));
          const auto at = std::find_if(song.ev.begin(), song.ev.end(), [&](const Event& e) { return e.tick >= tk && (e.status & 0xf0) == 0x90 && e.b > 0; });
          if (at == song.ev.end()) continue;
          Event x{std::max(0.0, at->t - 0.02), 0, uint8_t(0xb9), uint8_t(67), uint8_t(on ? std::min(127.0, 64 * kHush) : 0)};
          x.tick = tk;
          song.ev.push_back(x);
          std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& u, const Event& v) { return u.t < v.t; });
        }
    }
    if (hushed > 0) std::fprintf(stderr, "  (the drums and the bass hushed with the mutes: %d strokes in %d stretches)\n", hushed, int(spans.size()));
  }
  // The pianist's soft pedal (planSoftPedal; on since the owner heard it "ok") and breath (planBreath; off till heard).
  if (static const double kUna = knob("PJ_UNACORDA", 1), kBr = knob("PJ_PIANO_BREATH", 0); kUna > 0 || kBr > 0) {
    std::map<int, std::vector<BassPlayed>> by;
    std::vector<BassPlayed> lead;
    int pg[16] = {};
    bool own[16] = {};  // (a piano's own soft pedal in the file: another part's mute is not this one's)
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      own[ch] |= kind == 0xb0 && e.a == 67 && e.b > 0;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip) continue;
      const Instrument* in = forProgram(pg[ch]);
      if (in && grandPiano(*in)) by[ch].push_back({e.t, e.t + 0.2, e.a, e.b});
      else if ((pg[ch] >= 24 && pg[ch] <= 31) || pg[ch] == 40 || (pg[ch] >= 52 && pg[ch] <= 54) || (pg[ch] >= 56 && pg[ch] <= 79) || pg[ch] == 85 ||
               (pg[ch] >= 21 && pg[ch] <= 23) || (pg[ch] >= 41 && pg[ch] <= 43))  // (accordion, harmonica, bandoneon; viola, cello, contrabass)
        lead.push_back({e.t, e.t + 0.2, e.a, e.b});
    }
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    for (auto& [ch, p] : by) {
      std::string said;
      if (kUna > 0 && !own[ch]) {  // (a file's own soft pedal is kept)
        // The director's mutes, the pianist's to answer (in beats); its echoes in a Baroque piece, as a harpsichord's other manual
        // (PJ_UNACORDA_ECHO, 0: none).
        static const double kEcho = knob("PJ_UNACORDA_ECHO", 0);
        std::vector<Veil> veils;
        if (dir.acts) {
          for (size_t i = 0; i < dir.mutes.size(); ++i)
            if (dir.mutes[i].second)
              veils.push_back({double(dir.mutes[i].first) / song.div, i + 1 < dir.mutes.size() ? double(dir.mutes[i + 1].first) / song.div : 1e9, 1.0});
          if (kEcho > 0)
            for (auto& [x, y] : dir.echoes) veils.push_back({double(x) / song.div, double(y) / song.div, 0.5});
        }
        for (const SoftPedal& x : planSoftPedal(p, lead, veils, kUna > 1.5 || jazzPiece() || jazzTime, tm, bpb, &said))
          song.ev.push_back({x.t, 0, uint8_t(0xb0 | ch), 67, uint8_t(std::lround(127 * x.depth))});
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      }
      said.clear();
      if (kBr > 0 && ch == by.begin()->first) {
        for (const Breath& x : planBreath(p, &said)) {
          Event e{std::max(0.0, x.t), 0, uint8_t(0xa0 | ch), uint8_t(std::clamp(int(x.secs * 50), 5, 127)), uint8_t(std::clamp(int(127 * x.strength), 1, 127))};
          e.foot = x.in ? 5 : 6;
          song.ev.push_back(e);
        }
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
        // The breath in the body: drawn in it holds the body taut, let out slack: dw/dt = -w / 3 s from 1 at each
        // breath's end. The touch +-0.8 dB (PJ_BREATH_TOUCH) and the time 3 ms before to 3 after (PJ_BREATH_TIME) with it; the first note
        // after a breath just waits for it. A part on the grid only: who played it in breathed already.
        static const double kTouch = knob("PJ_BREATH_TOUCH", 0.8), kTime = knob("PJ_BREATH_TIME", 3);
        int grid = 0, all = 0;
        for (const Event& e : song.ev) {
          if ((e.status & 0xff) != (0x90 | ch) || e.b == 0) continue;
          const long d = std::max(24, int(song.div)), k = long(e.tick) % d;
          ++all;
          grid += (k * 8) % d == 0 || (k * 12) % d == 0;
        }
        std::vector<double> drawn;
        for (const Breath& x : planBreath(p, nullptr))
          if (x.in) drawn.push_back(x.t + x.secs + 0.06);
        if (grid >= 0.9 * all && !drawn.empty()) {
          std::map<int, double> moved;
          for (Event& e : song.ev) {
            if ((e.status & 15) != ch || ((e.status & 0xf0) != 0x90 && (e.status & 0xf0) != 0x80)) continue;
            if ((e.status & 0xf0) == 0x80 || e.b == 0) { if (auto o = moved.find(e.a); o != moved.end()) e.t += o->second; continue; }
            const auto it = std::upper_bound(drawn.begin(), drawn.end(), e.t + 0.005);
            if (it == drawn.begin()) continue;
            const double since = std::max(0.0, e.t - *(it - 1)), w = std::exp(-since / 3);
            e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, kTouch * (2 * w - 1) / 33.3))), 1, 127));
            const double dt = 1e-3 * kTime * (since < 0.03 ? 1.0 : 1 - 2 * w);
            e.t += dt;
            moved[e.a] = dt;
          }
        }
      }
    }
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The pianist's foot (planFoot): a jazz piano's, alone, with a bass (in the drummer's place) or in a trio.
  // PJ_FOOT 1 (the default): where the piece is jazz and its off-beats swing; 2: any such band; 0: none.
  if (static const double kFoot = knob("PJ_FOOT", 1); kFoot > 0) {
    std::vector<BassPlayed> piano;
    std::vector<std::pair<double, bool>> softPedal, damper;
    std::vector<BassPlayed> bass;
    std::vector<double> hats;
    auto brushSnare = [&](int program) {
      const Drum d = drumFor(38, kitOf(program), song.gs, kitProg(program));
      return d.inst && std::strcmp(d.inst, "brush-snare") == 0;
    };
    std::vector<std::pair<double, double>> swoosh;  // (the brushes circling: from the first brush stroke on the snare, with the brush kit on)
    bool circling = false;
    int drums = 0;
    int pg[16] = {}, first = -1, others = 0, off = 0, swung = 0;
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (circling && ch == 9 && kind == 0xc0 && !brushSnare(e.a)) circling = false;
      if (circling) swoosh.back().second = e.t;
      if (kind == 0xb0 && e.a == 67) softPedal.push_back({e.t, e.b >= 64});
      if (kind == 0xb0 && e.a == 64) damper.push_back({e.t, e.b >= 64});
      if (kind != 0x90 || e.b == 0 || e.skip) continue;
      if (ch == 9) {
        ++drums;
        if (!circling && brushSnare(pg[9]) && e.a >= 38 && e.a <= 40) { circling = true; swoosh.push_back({e.t, e.t}); }
        if (e.a == 42 || e.a == 44 || e.a == 46) hats.push_back(e.t);
        continue;
      }
      const Instrument* in = forProgram(pg[ch]);
      if (pg[ch] >= 32 && pg[ch] <= 39) { bass.push_back({e.t, e.t + 0.2, e.a, e.b}); continue; }
      if (!in || !grandPiano(*in)) { ++others; continue; }
      if (first < 0) first = ch;
      piano.push_back({e.t, e.t + 0.2, e.a, e.b});
      double b = e.t / 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t || &x == &song.tempo.front()) b = x.beat + (e.t - x.t) / x.len;
      const double f = b - std::floor(b);
      off += f > 0.4 && f < 0.85;
      swung += f > 0.56 && f < 0.8;
    }
    const bool jazzSolo = (jazzPiece() || jazzTime) && off >= 16 && swung >= 0.5 * off;
    const bool duo = bass.size() >= 32 && drums < 16, trio = bass.size() >= 32 && drums >= 16;
    const bool alone = bass.empty() && drums < 16;
    if (first >= 0 && others == 0 && (alone || duo || trio) && (kFoot > 1.5 || (jazzSolo && !latinPiece))) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      for (const FootStroke& f : planFoot(piano, bass, hats, swoosh, duo ? FootBand::kDuo : trio ? FootBand::kTrio : FootBand::kSolo, softPedal, damper, tm, bpb, &said)) {
        Event e{std::max(0.0, f.t), 0, uint8_t(0xa0 | first), 0, uint8_t(std::clamp(int(std::lround(127 * f.strength)), 1, 127))};
        e.foot = uint8_t(f.kind);
        song.ev.push_back(e);
      }
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    } else if (kFoot > 1.5) {
      std::fprintf(stderr, "  (the pianist's foot: none (%s))\n", others ? "others play" : first < 0 ? "no piano" : "not a band for it");
    }
  }
  // An instrument may want its note early: what its player does before the
  // sound falls on the beat (a maraca's seeds sliding before the slap) takes
  // time. Its notes' events are moved that much earlier (noteLead), and the
  // player lands the note that much after it is told. A double bassist plays
  // a little ahead of the beat, the sound early too, and a pianist's low notes and the bass drum (noteAhead).
  // (-pianist: the pedalling planned first, from the chords as written: a low note's advance would
  // take it out of its chord)
  // (a score: a piano part with no pedal marks pedalled by the pianist's plan, as a pianist pedals what the composer
  // left to them (the owner, 2026-12-06, of Faure's Vocalise-etude played dry: "a real pianist wouldn't play like the
  // notes are played ... like a machine"); a part with its own marks as written. PJ_MXL_PEDAL=0: as written.)
  static const bool kScorePedal = knob("PJ_MXL_PEDAL", 1) > 0;
  if (song.score) pianoHands(song);
  harpsichordHands(song);
  {  // (the harpsichord's registration plan by the piece's style: its composer, its title)
    const int st = harpsichordStyleOf(song.composer, song.title);
    setHarpsichordStyle(st);
    bool any = false;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0xc0 && (e.status & 15) != 9)
        if (const Instrument* in = forProgram(e.a); in && harpsichord(*in)) any = true;
    if (any && knob("PJ_HPSI_PLAN", 1) != 0)
      std::fprintf(stderr, "  (the harpsichord's registration planned in the %s manner)\n", st == 1 ? "French" : st == 2 ? "Italian" : "German");
  }
  if (gPianist || (song.score && kScorePedal)) planPianists(song, dir.acts && dir.style == Direction::kBaroque, !gPianist);
  planVibes(song);
  // A held synth's common tones tied: a key let go and struck again within 40 ms while another key of the chord changes is a
  // finger kept down (pads, synth strings; not the new-age and metallic pads, whose strokes are meant). Not a chord repeated
  // whole, a note under 0.5 s, or a new key 20 or more harder. PJ_PAD_TIE=0: as written, each swelling in from silence.
  if (static const bool kTie = knob("PJ_PAD_TIE", 1) > 0; kTie) {
    struct Held { size_t on, off; double t, end; int key, vel; };
    std::vector<Held> held[16];
    int open[16][128], prog[16] = {};
    for (auto& c : open) std::fill(c, c + 128, -1);
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.a > 127 || e.skip) continue;  // (a note a planner took out ties nothing)
      int& o = open[ch][e.a];
      if (kind == 0x90 && e.b > 0) {
        const Instrument* in = forProgram(prog[ch]);
        const bool ties = in && in->circuit() && synthHolds(*in) && (std::strcmp(in->family, "pad") == 0 || std::strcmp(in->family, "strings") == 0) &&
                          std::strcmp(in->name, "pad-new-age") != 0;
        o = ties ? int(held[ch].size()) : -1;
        if (ties) held[ch].push_back({i, 0, e.t, -1, e.a, e.b});
      } else if (o >= 0) {
        held[ch][size_t(o)].off = i, held[ch][size_t(o)].end = e.t;
        o = -1;
      }
    }
    std::vector<char> gone(song.ev.size(), 0);
    int tied = 0;
    for (auto& h : held) {
      std::vector<int> root(h.size());
      for (size_t k = 0; k < h.size(); ++k) root[k] = int(k);
      for (size_t k = 0; k < h.size(); ++k) {
        const Held& y = h[k];
        if (y.end < 0) continue;
        int from = -1;
        bool changes = false;
        for (size_t j = k; j-- > 0 && h[j].t > y.t - 60 && k - j < 64;)
          if (h[j].key == y.key) {
            if (h[j].end >= 0 && y.t - h[j].end >= -1e-6 && y.t - h[j].end <= 0.04 && h[j].end - h[j].t >= 0.5 && y.vel - h[j].vel < 20) from = int(j);
            break;
          }
        if (from < 0) continue;
        // (another key struck with it that was not down before it)
        const auto near = [&](size_t j) { return std::fabs(h[j].t - y.t) <= 0.03; };
        size_t lo = k, hi = k;
        while (lo > 0 && near(lo - 1)) --lo;
        while (hi + 1 < h.size() && near(hi + 1)) ++hi;
        for (size_t j = lo; j <= hi && !changes; ++j) {
          if (h[j].key == y.key) continue;
          bool before = false;
          for (size_t q = lo; q-- > 0 && lo - q < 64;) before |= h[q].key == h[j].key && h[q].end >= y.t - 0.05;
          changes = !before;
        }
        if (!changes) continue;
        gone[h[size_t(from)].off] = gone[y.on] = 1;
        root[k] = root[size_t(from)];
        if (const int c = song.ev[h[size_t(root[k])].on].cue; c >= 0 && c < int(dir.cues.size())) dir.cues[size_t(c)].v[kCueNoteLen] += float(y.end - y.t);
        ++tied;
      }
    }
    if (tied) {
      size_t w = 0;
      for (size_t i = 0; i < song.ev.size(); ++i)
        if (!gone[i]) { if (w != i) song.ev[w] = song.ev[i]; ++w; }
      song.ev.resize(w);
      std::fprintf(stderr, "  (the held synths' chords: %d common tones kept down, not struck again)\n", tied);
    }
  }
  // An electronic piece left as set: its synths' held notes plain, no vibrato of a player's on each (a different one every note);
  // only the melody's phrase ends of 2 beats and more have it, coming in one beat after the note. The file's own wheel (CC 1) and
  // bends play as written. PJ_MACHINE_VIB=1: a player's on every note, as before.
  if (dir.machine && !dir.acts && knob("PJ_MACHINE_VIB", 0) <= 0) {
    int prog[16] = {}, plain = 0, kept = 0;
    size_t at = 0;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip || e.cue < 0 || e.cue >= int(dir.cues.size())) continue;
      if (const Instrument* in = forProgram(prog[ch]); !in || !in->circuit()) continue;
      while (at + 1 < song.tempo.size() && song.tempo[at + 1].t <= e.t) ++at;
      const double beat = song.tempo.empty() ? 0.5 : song.tempo[at].len;
      auto& v = dir.cues[size_t(e.cue)].v;
      if (v[kCueMelody] > 0 && v[kCuePhraseEnd] > 0 && v[kCueNoteLen] >= 2 * beat - 0.05 && v[kCueVibDepth] > 0) { v[kCueVibDelay] = float(beat); ++kept; continue; }
      if (v[kCueVibDepth] > 0) ++plain;
      v[kCueVibDepth] = v[kCueVibWould] = v[kCueVibNear] = 0;
    }
    if (plain + kept > 0) std::fprintf(stderr, "  (an electronic piece: the synths' vibrato left out of %d notes, kept at %d phrase ends)\n", plain, kept);
  }
  // (PJ_PLAY_DUMP=FILE: every note as planned, "on off channel key velocity", and the pedal, for a look at the performance)
  if (const char* dump = std::getenv("PJ_PLAY_DUMP")) {
    if (FILE* f = std::fopen(dump, "w")) {
      std::vector<std::pair<const Event*, double>> out;
      std::map<int, std::vector<size_t>> openAt;
      for (const Event& e : song.ev) {
        const int k = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
        if (k == 0x90 && e.b > 0 && !e.skip) { openAt[id].push_back(out.size()); out.push_back({&e, -1}); }
        else if ((k == 0x80 || k == 0x90) && !openAt[id].empty()) { out[openAt[id].front()].second = e.t; openAt[id].erase(openAt[id].begin()); }
        else if (k == 0xb0 && e.a == 64) std::fprintf(f, "%.4f pedal %d %d\n", e.t, (e.status & 15) + 1, e.b);
      }
      for (auto& [e, off] : out) std::fprintf(f, "%.4f %.4f %d %d %d\n", e->t, off, (e->status & 15) + 1, e->a, e->b);
      std::fclose(f);
    }
  }
  {
    int pr[16] = {};
    bool moved = false;
    // (a note-off is not played ahead; only, as written before the next note-on (a piano's: of its key;
    // a bass's: of any key, one line), it still falls before it: the owner, 2026-11-29. A bass's key
    // held on a little over the next keeps its overlap: a slide, a legato, is heard by it.)
    struct Off { size_t i; double was; };
    std::map<int, std::vector<Off>> offs;  // a piano's channel * 128 + key, a bass's channel * 128
    struct On { double was = -1, ahead = 0; int key = -1; } lastOn[16];
    // (a solo brass player starts a note after a rest by its speaking time ahead (brassSpeakAhead), at most
    // the rest less 30 ms; a slur or a note tongued straight out of the last as written: by the channel's
    // keys as written, held and let go)
    int brassHeld[16] = {};
    double brassFree[16];
    for (double& f : brassFree) f = -1e9;
    // (a slow pad's or slow strings' entry after a rest: early by its build time (padSpeakAhead), at most the rest
    // less 30 ms; the chord's other keys, within 30 ms of its first, as much; a chord changed with no rest as written:
    // the old sound's tail is the new one's start)
    int padHeld[16] = {};
    double padFree[16], padStart[16], padAhead[16] = {};
    for (double& f : padFree) f = -1e9;
    for (double& f : padStart) f = -1e9;
    int padEntries = 0;
    // (a violinist's, a violist's, a cellist's note early by its speaking time (bowSpeakAhead): whole after a rest (at most
    // the rest less 30 ms), PJ_BOW_AHEAD_LINE of it on a new stroke straight out of the last note (the string still
    // sounding speaks sooner), none on a slur (the bow goes on: the finger changes the note at once); a chord's keys within
    // 30 ms of its first as much. The earlier note let go before it, as a bass's. So a quartet's cello, slower to speak
    // soft, sounds with the violins.)
    static const double kBowLine = knob("PJ_BOW_AHEAD_LINE", 0.5);
    static const bool kOrchAnsatz = knob("PJ_ORCH_ANSATZ", 1) > 0;
    int bowHeld[16] = {}, bowEntries = 0;
    double bowFree[16], bowStart[16], bowAhead[16] = {};
    int windHeld[16] = {}, windEntries = 0;
    double windFree[16], windStart[16], windAhead[16] = {};
    for (double& f : bowFree) f = -1e9;
    for (double& f : bowStart) f = -1e9;
    for (double& f : windFree) f = -1e9;
    for (double& f : windStart) f = -1e9;
    for (size_t ei = 0; ei < song.ev.size(); ++ei) {
      Event& e = song.ev[ei];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      const Instrument* in = nullptr;
      if (ch == 9) {
        const Drum dr = drumFor(e.a, kitOf(pr[ch]), song.gs, kitProg(pr[ch]));
        in = dr.inst ? findInstrument(dr.inst) : nullptr;
      } else {
        in = forProgram(pr[ch]);
      }
      if (!in) continue;
      const bool on = kind == 0x90 && e.b > 0;
      const bool bass = ch != 9 && std::strcmp(in->family, "bass") == 0;
      const bool piano = ch != 9 && std::strcmp(in->family, "piano") == 0;
      double ahead = !on || e.thump ? 0 : e.dead ? std::min(notePull(*in), noteAhead(*in, e.a, e.b)) : noteAhead(*in, e.a, e.b);
      const double wait = noteLead(*in);
      const double was = e.t;  // (as written)
      if (ch != 9 && brassSpeakAhead(*in, 60, 80) > 0) {
        if (on) {
          if (brassHeld[ch] == 0) ahead = std::max(ahead, std::min(brassSpeakAhead(*in, e.a, e.b), std::max(0.0, was - brassFree[ch] - 0.03)));
          ++brassHeld[ch];
        } else if (brassHeld[ch] > 0 && --brassHeld[ch] == 0) {
          brassFree[ch] = was;
        }
      }
      if (ch != 9 && padSpeakAhead(*in, 80) > 0) {
        if (on) {
          if (padHeld[ch] == 0 && was - padFree[ch] > 0.03) {
            padStart[ch] = was;
            // (the chord is heard by its loudest key: a voiced chord's softer inner keys build slower, src/voicing.h)
            int loud = e.b;
            for (size_t j = ei + 1; j < song.ev.size() && song.ev[j].t - was <= 0.03; ++j)
              if ((song.ev[j].status & 0xf0) == 0x90 && (song.ev[j].status & 15) == ch && song.ev[j].b > loud) loud = song.ev[j].b;
            padAhead[ch] = std::min(padSpeakAhead(*in, loud), was - padFree[ch] - 0.03);
            // (a short stab speaks at once (src/lead.cc, PJ_PAD_STAB): not early; by the chord's first key let go)
            static const double kStab = knob("PJ_PAD_STAB", 1);
            if (kStab > 0 && in->circuit() && (std::strcmp(in->family, "pad") == 0 || std::strcmp(in->family, "strings") == 0)) {
              double len = 1;
              for (size_t j = ei + 1; j < song.ev.size() && song.ev[j].t - was < 0.8; ++j) {
                const Event& o = song.ev[j];
                if ((o.status & 15) == ch && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)) && o.t - was > 0.02) { len = o.t - was; break; }
              }
              const double u = std::clamp((len - 0.2) / 0.6, 0.0, 1.0);
              padAhead[ch] *= 1 - kStab * (1 - u * u * (3 - 2 * u));
            }
            padEntries += padAhead[ch] > 0;
          } else if (was - padStart[ch] > 0.03) {
            padAhead[ch] = 0;
          }
          if (was - padStart[ch] <= 0.03) ahead = std::max(ahead, padAhead[ch]);
          ++padHeld[ch];
        } else if (padHeld[ch] > 0 && --padHeld[ch] == 0) {
          padFree[ch] = was;
        }
      }
      const bool bowed = ch != 9 && !bass && bowSpeakAhead(*in, 60, 80) > 0;
      if (bowed) {
        if (on) {
          if (was - bowStart[ch] > 0.03) {
            const bool slur = e.cue >= 0 && e.cue < int(dir.cues.size()) && std::lround(dir.cues[size_t(e.cue)].v[kCueJoin]) == 1;
            const double sp = bowSpeakAhead(*in, e.a, e.b);
            bowAhead[ch] = bowHeld[ch] > 0 ? 0.0
                           : was - bowFree[ch] > 0.03 ? std::min(sp, was - bowFree[ch] - 0.03)
                           : slur ? 0.0 : kBowLine * sp;
            bowStart[ch] = was;
            bowEntries += bowAhead[ch] > 0;
          }
          ahead = std::max(ahead, bowAhead[ch]);
          ++bowHeld[ch];
        } else if (bowHeld[ch] > 0 && --bowHeld[ch] == 0) {
          bowFree[ch] = was;
        }
      }
      // (PJ_ORCH_ANSATZ=1, OrchestraReview Together #9: align orchestral woodwind and string-section
      // perceived -10 dB onsets to the same beat target as solo strings and brass during conducted
      // renders, preserving the director's human per-beat spread; 0 restores prior.)
      bool windLead = false;
      if (kOrchAnsatz && dir.acts && ch != 9 && !bowed && !bass) {
        const double uv = std::clamp((e.b - 40) / 80.0, 0.0, 1.0);
        double wsp = 0;
        if (std::strcmp(in->family, "flute") == 0) wsp = (0.042 - 0.020 * uv);
        else if (std::strcmp(in->family, "oboe") == 0) wsp = (0.040 - 0.020 * uv);
        else if (std::strcmp(in->family, "clarinet") == 0) wsp = (0.038 - 0.020 * uv);
        else if (std::strcmp(in->family, "bassoon") == 0) wsp = (0.054 - 0.024 * uv);
        else if (std::strcmp(in->name, "strings") == 0 || std::strcmp(in->name, "tremolo-strings") == 0) wsp = (0.048 - 0.022 * uv);
        else if (std::strcmp(in->name, "brass-section") == 0) wsp = (0.065 - 0.025 * uv);
        if (wsp > 0) {
          windLead = true;
          if (on) {
            if (was - windStart[ch] > 0.03) {
              const bool slur = e.cue >= 0 && e.cue < int(dir.cues.size()) && std::lround(dir.cues[size_t(e.cue)].v[kCueJoin]) == 1;
              windAhead[ch] = windHeld[ch] > 0 ? 0.0
                              : was - windFree[ch] > 0.03 ? std::min(wsp, was - windFree[ch] - 0.03)
                              : slur ? 0.0 : 0.4 * wsp;
              windStart[ch] = was;
              windEntries += windAhead[ch] > 0;
            }
            ahead = std::max(ahead, windAhead[ch]);
            ++windHeld[ch];
          } else if (windHeld[ch] > 0 && --windHeld[ch] == 0) {
            windFree[ch] = was;
          }
        }
      }
      double lead = wait + ahead;
      const int id = ch * 128 + (piano ? e.a : 0);
      if (on) {
        if (ahead > 0 && (piano || bass || bowed || windLead))
          for (const Off& o : offs[id])
            if (o.was <= was) song.ev[o.i].t = std::min(song.ev[o.i].t, std::max(0.0, was - lead - 0.001));
        if (piano) offs[id].clear();
        else if (offs[id].size() > 16) offs[id].erase(offs[id].begin(), offs[id].end() - 16);
        if (bass) lastOn[ch] = {was, ahead, e.a};
      } else if (piano || bass || bowed || windLead) {
        if (bass && lastOn[ch].key >= 0 && lastOn[ch].key != e.a && was - lastOn[ch].was < 0.1) lead += lastOn[ch].ahead;
        offs[id].push_back({size_t(&e - song.ev.data()), was});
      }
      if (lead <= 0) continue;
      e.t = std::max(0.0, was - lead);
      e.ahead = float(ahead);
      moved = true;
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (padEntries) std::fprintf(stderr, "  the slow pads' entries after a rest: %d early by their build time\n", padEntries);
    if (bowEntries) std::fprintf(stderr, "  the bowed strings: %d notes early by their speaking time\n", bowEntries);
    if (windEntries) std::fprintf(stderr, "  the orchestral winds/sections: %d notes early by their speaking time\n", windEntries);
    // What drives the swirl's wheel (snareinst.h): the strokes of those who keep the time, as they are played and heard.
    {
      SongClock& sc = SongClock::get();
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip || e.dead || e.thump) continue;
        int who = -1;
        double w = 0, t = e.t;
        if (ch == 9) {
          if (e.a == 51 || e.a == 59 || e.a == 53) who = 0, w = 1;
          else if (e.a == 44) who = 1, w = 0.9;
          else if (e.a == 35 || e.a == 36) who = 3, w = 0.25, t += e.ahead;
        } else if (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39)) who = 2, w = 0.5, t += e.ahead;
        if (who < 0) continue;
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= t) m = y;
        const double b = m.beat + (t - m.t) / m.len, at = b - (bandOff.at(b) + bandOff.place[who]) / m.len, k = std::round(at);
        if (std::fabs(at - k) < 0.16) sc.pulses.push_back({t - bandOff.place[who], k, float(w)});
      }
      std::stable_sort(sc.pulses.begin(), sc.pulses.end(), [](const SongClock::Pulse& a, const SongClock::Pulse& b) { return a.t < b.t; });
      // Where the right hand keeps the time: three strokes of it on the ride or its bell, or seven on the hi-hat (two a bar are the foot's), in the
      // two bars around the beat.
      sc.jazz = jazzPiece() || jazzTime || jazzBandFile();
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if ((e.status & 0xff) != 0x99 || e.b == 0 || e.skip || e.a < 37 || e.a > 40) continue;
        if (e.a == 40) {  // (a swirl held two beats or more is the sweep, not a stroke)
          size_t j = i + 1;
          while (j < song.ev.size() && !(((song.ev[j].status & 0xff) == 0x89 || (song.ev[j].status & 0xff) == 0x99) && song.ev[j].a == 40)) ++j;
          if (j < song.ev.size() && long(song.ev[j].tick) - long(e.tick) >= 2L * song.div) continue;
        }
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= e.t) m = y;
        const double b = m.beat + (e.t - m.t) / m.len;
        sc.snareStrokes.push_back(b - bandOff.at(b) / m.len);
      }
      std::sort(sc.snareStrokes.begin(), sc.snareStrokes.end());
      std::vector<double> ride, hat, figure;
      double end = 0;
      for (const Event& e : song.ev) {
        if ((e.status & 0xff) != 0x99 || e.b == 0 || e.skip) continue;
        const bool r = e.a == 51 || e.a == 59 || e.a == 53, h = e.a == 42 || e.a == 46;
        if (!r && !h) continue;
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= e.t) m = y;
        (r ? ride : hat).push_back(m.beat + (e.t - m.t) / m.len);
        if (r) figure.push_back(ride.back() - (bandOff.at(ride.back()) + bandOff.place[0]) / m.len);
        end = std::max(end, (r ? ride : hat).back());
      }
      std::sort(ride.begin(), ride.end());
      std::sort(hat.begin(), hat.end());
      sc.handKept.assign(size_t(end) + 8, 0);
      sc.rideKept.assign(size_t(end) + 8, 0);
      sc.rideBrushed.assign(size_t(end) + 8, brushKitWanted());
      for (const Event& e : song.ev) {  // (from each change of kit on; in order)
        if ((e.status & 0xff) != 0xc9 || brushKitWanted()) continue;
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= e.t) m = y;
        // (a change a hair before a beat is that beat's)
        const long k = long(std::floor(m.beat + (e.t - m.t) / m.len + 0.1));
        std::fill(sc.rideBrushed.begin() + std::clamp<long>(k, 0, long(sc.rideBrushed.size())), sc.rideBrushed.end(), char(kitFor(e.a) == Kit::kBrush));
      }
      sc.bandLate.assign(size_t(end) + 8, 0.0f);
      const double bars = sc.beatsPerBar;
      for (size_t k = 0; k < sc.handKept.size(); ++k) {
        auto count = [&](const std::vector<double>& v) {
          return std::lower_bound(v.begin(), v.end(), k + 0.5 + bars) - std::lower_bound(v.begin(), v.end(), k + 0.5 - bars);
        };
        sc.rideKept[k] = count(ride) >= 3;
        sc.handKept[k] = count(ride) >= 3 || count(hat) >= 7;
        sc.bandLate[k] = float(bandOff.at(double(k)));
      }
      // What the drummer holds through the piece, brushes or sticks (src/implplan.h): printed, no sound moved by it.
      if (const int say = int(knob("PJ_DRUM_HANDS", 1)); say > 0 && !tm.empty() && (jazzBandFile() || brushKitWanted() || std::any_of(song.ev.begin(), song.ev.end(), [](const Event& e) { return (e.status & 0xff) == 0xc9 && kitFor(e.a) == Kit::kBrush; }))) {  // (where the snare is the brushed one)
        std::vector<ImplBar> ib;
        auto barOf = [&](double t) {
          DrumTempo m = tm.front();
          for (const DrumTempo& y : tm)
            if (y.t <= t) m = y;
          return std::max(0.0, (m.beat + (t - m.t) / m.len + 0.1) / std::max(1.0, sc.beatsPerBar));
        };
        ImplSetup is;
        int prog[16] = {}, kitNow = -1;
        std::vector<double> sum;
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind != 0xc0 && (kind != 0x90 || e.b == 0)) continue;
          const size_t k = size_t(barOf(e.t));
          if (k > 4000) continue;
          if (ib.size() <= k) ib.resize(k + 1), sum.resize(k + 1, 0.0);
          if (kind == 0xc0) {
            prog[ch] = e.a;
            if (ch == 9) {
              const int brushes = kitFor(e.a) == Kit::kBrush;
              if (kitNow >= 0 && brushes != kitNow) ib[k].kit = brushes;
              else if (kitNow < 0) is.brushKit = brushes;
              kitNow = brushes;
            }
            continue;
          }
          if (e.skip) continue;
          if (ch == 9) {
            ib[k].ride += e.a == 51 || e.a == 53 || e.a == 59;
            ib[k].snare += e.a >= 38 && e.a <= 40;
            ib[k].crash += e.a == 49 || e.a == 57 || e.a == 52 || e.a == 55;
            continue;
          }
          const bool isBass = ch == bassChannel || (prog[ch] >= 32 && prog[ch] <= 39);
          ib[k].bass += isBass;
          ib[k].onsets += !isBass;
          if (!isBass) sum[k] += e.b;
        }
        for (size_t k = 0; k < ib.size(); ++k) {
          if (ib[k].onsets > 0) ib[k].level = sum[k] / ib[k].onsets;
          for (int b = 0; b < 4; ++b) {
            const size_t q = size_t((double(k) + b / 4.0) * sc.beatsPerBar);
            if (q < jazzClock.drive.size()) ib[k].drive += jazzClock.drive[q] / 4;
          }
        }
        is.haveDrive = !jazzClock.drive.empty();
        {  // (the piece's tempo: over all its beats)
          const DrumTempo& z = tm.back();
          const double lastT = song.ev.back().t, all = z.beat + (lastT - z.t) / z.len - tm.front().beat;
          is.ballad = all > 1 && 60 * all / std::max(1.0, lastT - tm.front().t) < 85;
        }
        std::string said;
        const ImplPlan ip = planImplements(ib, is, &said);
        if (ip.any) std::fprintf(stderr, "  (%s)\n", said.c_str());
        if (ip.any && say > 1)
          for (size_t k = 0; k < ib.size(); ++k)
            std::fprintf(stderr, "  hands bar %zu ride %.0f snare %.0f level %.0f kit %d: E %+.0f x %+.2f n %.2f s %+.2f\n", k + 1, ib[k].ride, ib[k].snare, ib[k].level, ib[k].kit, ip.evidence[k],
                         ip.drama[k], ip.novelty[k], ip.state[k]);
      }
      if (knob("PJ_SNARE_FIGURE", 1) > 0) {
        double beatsIn = 0;
        for (const RideFigure& f : planRidePatterns(figure, sc.beatsPerBar)) {
          sc.figures.push_back({f.b0, f.b1, f.len, f.phase, f.skip});
          beatsIn += f.b1 - f.b0;
        }
        if (!sc.figures.empty())
          std::fprintf(stderr, "  (the ride's figure r---r-r-, the swirl with it: %d places, %.0f beats; its skip at %.2f of it)\n", int(sc.figures.size()), beatsIn, sc.figures.front().skip);
      }
    }
  }
}

}  // namespace playsong
}  // namespace pajupilli
