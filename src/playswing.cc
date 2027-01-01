// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the bars counted for the rhythm section,
// straight jazz swung, the grooves, runs and tremolos.
#include "playsong.h"

#include <algorithm>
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

#include "director.h"
#include "drumkit.h"
#include "ebass.h"
#include "knob.h"
#include "rideplan.h"
#include "rng.h"
#include "songclock.h"

namespace pajupilli {
namespace playsong {

void planSwing(PlaySong& play) {
  auto& song = play.song;
  auto& jazzBand = play.jazzBand;
  auto& dir = play.dir;
  auto& dirLevel = play.dirLevel;
  auto& barJumps = play.barJumps;
  auto& drumsGridded = play.drumsGridded;
  auto& jazzTime = play.jazzTime;
  auto& straightTime = play.straightTime;
  auto& grooves = play.grooves;
  auto& groovesSaid = play.groovesSaid;
  auto& bandLoud = play.bandLoud;
  auto& swingDepth = play.swingDepth;
  auto& jazzLag = play.jazzLag;
  auto& bassChannel = play.bassChannel;
  auto& latinPiece = play.latinPiece;
  const auto& fileTempo = play.fileTempo;
  const std::string& path = play.path;
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  // A straight-written jazz file swung (the owner, 2026-11-28: "all straight written jazz should
  // swung, particularly drums and bass togther"; src/rideplan.h, Hihat.md). A jazz reading whose
  // off-beat eighths are written straight (at least 16, and three times as many at the half
  // beat as at two thirds), on a grid, and not a Latin piece (bongos, congas, timbales, claves,
  // guiro, cabasa or maracas; a cross-stick bossa pattern; or bossa, samba, latin, mambo, rumba,
  // salsa, beguine, bolero in its name). Every beat's second half moved to the swing's point: the
  // drums and the bass at the drummer's ratio for the tempo (drummerSwing), the other parts at a
  // soloist's (partSwing). PJ_SWING=0: as written.
  // Then the drummer's ride and hi-hat (planRide): accents, the band's level, variation.
  // The bars of a file that changes its time signature, for these players, who count from beat 0 in bars of one length: that of most of
  // the piece; after a bar of another length the count goes on at the next whole bar, so that 1 is 1 again and a lone odd bar is one bar
  // of its phrase (a pick-up bar too). Until the end of their plans song.tempo has these beats. PJ_BAR_MAP 0: bars of the first signature.
  play.fileTempo = song.tempo;
  play.fileBar = song.barTicks;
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
  if (song.meters.size() > 1 && !song.tempo.empty() && song.div > 0 && knob("PJ_BAR_MAP", 1) > 0) {
    std::vector<std::pair<uint64_t, long>> mt = song.meters;
    std::stable_sort(mt.begin(), mt.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    uint64_t end = 0;
    for (const Event& e : song.ev) end = std::max(end, uint64_t(e.tick));
    if (mt.front().first > 0) mt.insert(mt.begin(), {0, 4L * song.div});
    std::map<long, uint64_t> lasts;
    for (size_t i = 0; i < mt.size(); ++i)
      if (const uint64_t z = i + 1 < mt.size() ? std::min(end, mt[i + 1].first) : end; z > mt[i].first) lasts[mt[i].second] += z - mt[i].first;
    long most = song.barTicks;
    for (const auto& [len, ticks] : lasts)
      if (!lasts.count(most) || ticks > lasts[most]) most = len;
    const double bar = double(most) / song.div;
    double by = 0;
    for (size_t i = 0; i < mt.size() && double(end) / song.div < kMaxPlanBeats; ++i) {
      const uint64_t z = i + 1 < mt.size() ? std::min(end, mt[i + 1].first) : end;
      for (uint64_t t = mt[i].first; t < z; t += uint64_t(std::max(1L, mt[i].second))) {
        const double b = double(t) / song.div, want = bar * std::ceil((b + by) / bar - 1e-6);
        if (want > b + by + 1e-6) by = want - b, barJumps.push_back({want, by});
      }
    }
    if (!barJumps.empty()) {
      song.barTicks = most;
      std::vector<Song::Tempo> tm;
      size_t j = 0;
      for (size_t i = 0; i < fileTempo.size(); ++i) {
        const Song::Tempo& x = fileTempo[i];
        const double next = i + 1 < fileTempo.size() ? fileTempo[i + 1].beat : 1e18;
        tm.push_back(x);
        tm.back().beat = barBeat(x.beat);
        for (; j < barJumps.size() && barJumps[j].first - barJumps[j].second < next - 1e-9; ++j) {
          const double b = barJumps[j].first - barJumps[j].second;
          if (b <= x.beat + 1e-9) continue;
          tm.push_back(x);
          tm.back().t = x.t + (b - x.beat) * x.len - 1e-6;
          tm.back().beat = barJumps[j].first;
        }
      }
      song.tempo = std::move(tm);
      std::fprintf(stderr, "  (time signatures change: the rhythm section's bars of %g beats, the count set right at %d places)\n", bar, int(barJumps.size()));
    }
  }
  grooves.form.bar = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
  {
    auto beatAt = [&](double t) {
      if (song.tempo.empty()) return t / 0.5;
      const Song::Tempo* x = &song.tempo.front();
      for (const Song::Tempo& y : song.tempo)
        if (y.t <= t) x = &y;
      return x->beat + (t - x->t) / x->len;
    };
    auto lenAt = [&](double t) {
      if (song.tempo.empty()) return 0.5;
      const Song::Tempo* x = &song.tempo.front();
      for (const Song::Tempo& y : song.tempo)
        if (y.t <= t) x = &y;
      return x->len;
    };
    int half = 0, third = 0, grid = 0, ons = 0, latin = 0, cross = 0, drumOn = 0, drumGrid = 0;
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      const double b = beatAt(e.t), f = b - std::floor(b);
      const double g = double(e.tick % uint64_t(song.div)) * 12 / song.div;  // (the file's own ticks: on a 12th of a beat exactly)
      const bool onGrid = std::fabs(g - std::round(g)) * song.div / 12 < 0.5;
      ++ons;
      grid += onGrid;
      half += std::fabs(f - 0.5) < 0.03;
      third += std::fabs(f - 2.0 / 3) < 0.04;
      if ((e.status & 15) == 9) {
        ++drumOn;
        drumGrid += onGrid;
        latin += (e.a >= 60 && e.a <= 66) || e.a == 75 || e.a == 73 || e.a == 74 || e.a == 69 || e.a == 70;
        cross += e.a == 37;
      }
    }
    drumsGridded = drumOn > 0 && drumGrid >= 0.9 * drumOn;
    std::string name = path + " " + song.title;
    for (char& c : name) c = char(std::tolower((unsigned char)c));
    bool latinName = false;
    for (const char* w : {"bossa", "samba", "latin", "mambo", "rumba", "salsa", "beguine", "bolero"})
      latinName |= name.find(w) != std::string::npos;
    // Jazz time, not only a jazz band's instruments (a piano and a GM upright bass are in many pop
    // files: 81 of the collection's were swung by that reading, Creep and Hero among them). A
    // walking bass (a third or more of its steps a quarter to another pitch, 45 % or less quicker),
    // no rock backbeat (the snare on both 2 and 4 in under 40 % of the drummed bars), the ride
    // keeping the time (3 strokes a bar or more). research/gm_compare/work/swing/jazzgate.py.
    // The bass: the lowest line (a tuba's as well: the Flintstones), as the director takes it.
    bool walking = false, backbeat = false;
    int bassCh = -1;
    {
      std::map<int, std::vector<std::pair<long, int>>> bassLine;
      std::map<int, std::pair<double, int>> low;  // (a channel's keys' sum, notes)
      std::map<long, int> snare;
      std::set<long> drumBars;
      int rideOn = 0;
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
        const double q = barBeat(double(e.tick) / song.div);
        if (ch == 9) {
          const long bar = long(std::floor(q / bpb));
          drumBars.insert(bar);
          rideOn += e.a == 51 || e.a == 59 || e.a == 53;
          const double in = q - bar * bpb;
          if (e.a >= 37 && e.a <= 40) snare[bar] |= (std::fabs(in - 1) < 0.1 ? 1 : 0) | (std::fabs(in - 3) < 0.1 ? 2 : 0) | (std::fabs(in - 2) < 0.1 ? 4 : 0);
        } else {
          low[ch].first += e.a;
          ++low[ch].second;
          auto& l = bassLine[ch];
          if (l.empty() || long(e.tick) != l.back().first) l.push_back({long(e.tick), e.a});
        }
      }
      int struck = 0;  // (bars with the snare on 2 and 4, or on 3 alone)
      for (const auto& [bar, m] : snare) struck += (m & 3) == 3 || m == 4;
      backbeat = drumBars.size() >= 8 && bpb == 4 && struck >= 0.4 * drumBars.size();
      const std::vector<std::pair<long, int>>* line = nullptr;
      double lowest = 52;
      for (auto& [ch, l] : bassLine)
        if (const double m = low[ch].first / low[ch].second; low[ch].second >= 16 && m < lowest) { lowest = m; line = &l; bassCh = ch; }
      if (line && line->size() > 16 && !drumBars.empty()) {
        int move = 0, quick = 0, back = 0;
        for (size_t i = 1; i < line->size(); ++i) {
          const long d = (*line)[i].first - (*line)[i - 1].first;
          move += std::labs(d - song.div) <= song.div / 8 && (*line)[i].second != (*line)[i - 1].second;
          quick += d < song.div * 7 / 8;
        }
        for (auto& [bar, m] : snare) back += (m & 3) == 3;
        const double steps = double(line->size() - 1);
        walking = move >= 0.33 * steps && quick <= 0.45 * steps && back < 0.4 * drumBars.size() && rideOn >= 3.0 * drumBars.size();
      }
    }
    const bool jazz = (jazzPiece() || jazzBand) && walking;
    jazzTime = (jazzPiece() || jazzBand) && (walking || (half + third >= 16 && third >= 0.6 * (half + third)));
    // (A drum machine's own shuffle is not a jazz drummer's: a machine kit (808, 909, electronic) with its drums on the grid and
    // no walking bass keeps the time the file gives it, no ghosts, no ride, no lean. PJ_MACHINE_TIME=0: read as jazz, as before.)
    if (jazzTime && !walking && !jazzBand && drumsGridded && knob("PJ_MACHINE_TIME", 1) > 0 && knob("PJ_DIRECTOR_JAZZ", -1) < 1) {
      int kit = 0;
      for (const Event& e : song.ev) {
        if ((e.status & 15) != 9) continue;
        if ((e.status & 0xf0) == 0xc0) kit = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0) break;
      }
      if (machineKit(kit)) {
        jazzTime = jazzPiece() = dir.jazz = false;
        std::fprintf(stderr, "  (a drum machine's shuffle: its steps as set, not a jazz drummer's)\n");
      }
    }
    const bool straight = half >= 16 && half >= 3 * third && grid >= 0.7 * ons;
    const bool isLatin = latin >= 16 || cross >= 32 || latinName;
    latinPiece = isLatin;
    // (straight eighths, a Latin groove in them, or the director's count: under 30 % of the off-beats swung; not a swung one)
    SongClock::get().straight = straight || (isLatin && half >= 2 * third) || (dir.swingShare >= 0 && dir.swingShare < 0.3);
    if (SongClock::get().straight && (jazzBand || brushKitWanted()) && knob("PJ_SNARE_STRAIGHT", 1) > 0)
      std::fprintf(stderr, "  (the brushes: %s (eighths %ld straight, %ld swung), the left hand in lines, not circles)\n", isLatin ? "a Latin groove" : "straight eighths", long(half), long(third));
    bassChannel = bassCh;
    // (a part put on a grid, whichever, shuffled or a tick off, stands on a few places of the beat; one played in on many)
    const auto machineMade = [&](int ch) {
      std::map<uint64_t, int> place;
      int all = 0, most = 0;
      for (const Event& e : song.ev)
        if (e.status == (0x90 | ch) && e.b > 0) ++place[e.tick % uint64_t(song.div)], ++all;
      std::vector<int> n;
      for (const auto& [p, k] : place) n.push_back(k);
      std::sort(n.rbegin(), n.rend());
      for (size_t i = 0; i < n.size() && i < 12; ++i) most += n[i];
      return all > 0 && most >= 0.9 * all;
    };
    {
      int pr9 = 0;
      for (const Event& e : song.ev)
        if (e.status == 0xc9) pr9 = e.a;
      straightTime = backbeat && machineMade(9) && !jazzTime && !latinName && !tunedToMaqam() && !brushKitWanted() && kitFor(pr9) == Kit::kStandard && machineKit(pr9) == 0 &&
                     pr9 != 48 && knob("PJ_STRAIGHT", 1) > 0;
    }
    if (jazzTime || straightTime) {  // (the band's level, the tune's form)
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      // The band as it will be heard: each note's velocity, its part's faders (CC 7, CC 11) and, where the director took a
      // crescendo out of the keys into the part's line, the line (20 dB a unit).
      const auto holds = [](int p) { return (p >= 16 && p <= 23) || (p >= 40 && p <= 44) || (p >= 48 && p <= 54) || (p >= 56 && p <= 95) || p == 110; };
      const auto isBassPart = [&](int ch, int p) { return ch == bassCh || (bassCh < 0 && p >= 32 && p <= 39); };
      std::vector<std::pair<double, double>> fader[16];  // (s, dB)
      int cc[16][2];
      for (auto& c : cc) c[0] = 100, c[1] = 127;
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0xb0 && (e.a == 7 || e.a == 11)) {
          int* c = cc[e.status & 15];
          c[e.a == 11] = e.b;
          fader[e.status & 15].push_back({e.t, 40 * std::log10(std::max(1, c[0]) / 100.0 * std::max(1, c[1]) / 127.0)});
        }
      const auto partDb = [&](int ch, int p, double t) {
        double db = 0;
        const auto& f = fader[ch];
        if (auto it = std::upper_bound(f.begin(), f.end(), std::make_pair(t + 1e-6, 1e9)); it != f.begin()) db = std::prev(it)->second;
        const auto& l = dirLevel[ch];
        if (l.empty() || dir.rideLined[ch] || !(dir.lined[ch] || (dir.acts && holds(p)))) return db;
        auto it = std::upper_bound(l.begin(), l.end(), t, [](double x, const std::pair<double, float>& y) { return x < y.first; });
        double lv = it == l.begin() ? l.front().second : std::prev(it)->second;
        if (it != l.begin() && it != l.end()) lv += (it->second - lv) * (t - std::prev(it)->first) / std::max(1e-9, it->first - std::prev(it)->first);
        return db + 20 * (lv - 0.5);
      };
      std::vector<BandSound> sounds;
      struct Held { double t; int vel, prog; };
      std::map<int, Held> held;
      int prog[16] = {};
      const auto close = [&](int id, const Held& h, double off) {
        const double b0 = beatAt(h.t), b1 = std::max(b0 + 0.5, beatAt(off)), own = 33.3 * std::log10(h.vel / 127.0);
        for (double b = b0; b < b1 - 1e-9;) {  // (a beat at a time: a held note swells, a struck one dies away, 10 dB a second)
          const double z = std::min(b1, std::floor(b + 1e-9) + 1), t = h.t + (0.5 * (b + z) - b0) * lenAt(h.t);
          const double db = own + partDb(id / 128, h.prog, t) - (holds(h.prog) ? 0 : 10 * (t - h.t));
          if (db < -80) break;
          sounds.push_back({b, z, db});
          b = z;
        }
      };
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
        if (kind == 0xc0) prog[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (auto h = held.find(id); h != held.end()) { close(id, h->second, e.t); held.erase(h); }
        if (kind == 0x90 && e.b > 0 && !e.skip && !isBassPart(ch, prog[ch])) held[id] = {e.t, e.b, prog[ch]};
      }
      for (const auto& [id, h] : held) close(id, h, h.t);
      // The tune's form (findForm): from the bass, the director's phrases (1 in all), the crashes (1), the players' entries (0.5).
      std::vector<std::pair<double, int>> bassLow;
      std::vector<std::pair<double, double>> cues, crashes, entries;
      for (const auto& [a, b] : dir.phrases) cues.push_back({barBeat(double(a) / song.div), 1.0 / dir.phrases.size()});
      std::set<int> in;
      std::fill(prog, prog + 16, 0);
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) prog[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
        if (ch == 9 && (e.a == 49 || e.a == 57 || e.a == 55 || e.a == 52)) crashes.push_back({beatAt(e.t), 0});
        if (ch != 9 && in.insert(ch).second) entries.push_back({beatAt(e.t), 0});
        if (ch != 9 && isBassPart(ch, prog[ch])) bassLow.push_back({beatAt(e.t), e.a});
      }
      for (const auto& [b, w] : crashes) cues.push_back({b, 1.0 / std::max<size_t>(3, crashes.size())});
      for (const auto& [b, w] : entries) cues.push_back({b, 0.5 / entries.size()});
      grooves.form = findForm(bassLow, cues, bpb);
      bandLoud = bandLevel(sounds, grooves.form);
      if (const char* f = std::getenv("PJ_BAND_DUMP"))  // ("beat, dB against the usual over the last bar, dB the players go")
        if (std::FILE* o = std::fopen(f, "w")) {
          for (size_t q = 0; q < bandLoud.go.size(); ++q) std::fprintf(o, "%zu %.2f %.2f\n", q, bandLoud.level(double(q) - bpb, double(q)), bandLoud.go[q]);
          std::fclose(o);
        }
    }
    std::map<std::pair<uint64_t, int>, double> fillDb;  // (tick, key: dB)
    if (jazzTime || straightTime) {  // (a fill typed at one velocity: planFills. Found as it is typed, shaped after planStraight)
      std::vector<DrumPlanNote> dn;
      std::vector<size_t> at;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if (e.status != 0x99 || e.b == 0 || e.skip) continue;
        dn.push_back({e.t, e.a, e.b, true, Kit::kStandard});
        at.push_back(i);
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<double> v = planFills(dn, tm, grooves.form, bandLoud, &said);
      for (size_t k = 0; k < at.size(); ++k)
        if (v[k] != 0) fillDb[{song.ev[at[k]].tick, song.ev[at[k]].a}] = v[k];
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
    if (straightTime) {  // (the drummer and the bassist outside jazz: planStraight)
      std::vector<StraightNote> sn;
      std::vector<std::pair<size_t, size_t>> at;  // (its note-on, its note-off)
      std::map<int, size_t> open;
      int pg[16] = {};
      bool machine[16];
      for (int ch = 0; ch < 16; ++ch) machine[ch] = machineMade(ch);
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
        if (kind == 0xc0) pg[ch] = e.a;
        const bool bass = ch != 9 && (ch == bassCh ? pg[ch] > 5 : pg[ch] >= 32 && pg[ch] <= 39) && machine[ch];
        if ((!bass && ch != 9) || (kind != 0x90 && kind != 0x80)) continue;
        if (auto o = open.find(id); o != open.end()) {
          sn[o->second].off = e.t;
          at[o->second].second = kind == 0x80 || e.b == 0 ? i : size_t(-1);
          open.erase(o);
        }
        if (kind == 0x80 || e.b == 0 || e.skip) continue;
        open[id] = sn.size();
        sn.push_back({e.t, e.t + 0.1, e.a, e.b, bass});
        at.push_back({i, size_t(-1)});
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<StraightMove> mv = planStraight(sn, tm, grooves.form, bandLoud, &said);
      std::map<int, size_t> last;  // (a key struck again is let go before it)
      for (size_t k = 0; k < sn.size(); ++k) {
        Event& on = song.ev[at[k].first];
        const int id = (on.status & 15) * 128 + on.a;
        on.t = std::max(0.0, sn[k].t + mv[k].dt);
        on.b = uint8_t(std::clamp(mv[k].velocity, 1, 127));
        if (auto l = last.find(id); l != last.end())
          if (const size_t off = at[l->second].second; off != size_t(-1) && sn[l->second].off <= sn[k].t) song.ev[off].t = std::min(song.ev[off].t, std::max(0.0, on.t - 0.001));
        if (at[k].second != size_t(-1)) song.ev[at[k].second].t = std::max(on.t + 0.005, mv[k].off + mv[k].dt);
        last[id] = k;
      }
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      // The clap that doubles the snare gathers into it: the last hands land with the stick, the first up to PJ_CLAP_GATHER s before
      // it (0.010; 0: the first on its note, the others after the snare), the more together the louder the band plays.
      static const double kGather = std::clamp(knob("PJ_CLAP_GATHER", 0.010), 0.0, 0.018);
      std::vector<double> snare;
      for (const Event& e : song.ev)
        if (e.status == 0x99 && e.b > 0 && !e.skip && (e.a == 38 || e.a == 40)) snare.push_back(e.t);
      int gathered = 0;
      for (Event& e : song.ev) {
        if (kGather <= 0 || e.status != 0x99 || e.b == 0 || e.skip || e.a != 39) continue;
        const auto s = std::lower_bound(snare.begin(), snare.end(), e.t - 0.035);
        if (s == snare.end() || *s > e.t + 0.035 || *s < kGather) continue;
        const double q = beatAt(e.t);
        e.tight = float(std::clamp(0.7 + 0.06 * bandLoud.level(q - 4, q), 0.4, 1.0));
        e.gather = float(kGather);
        e.t = *s - kGather;
        ++gathered;
      }
      if (gathered > 0) {
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "  (%d claps gather into the snare)\n", gathered);
      }
      grooves.form = SongForm{};  // (the phrases and the level by the beat are the jazz players': nobody else reads them)
      grooves.form.bar = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      bandLoud = BandLevel{};
    }
    for (Event& e : song.ev)
      if (e.status == 0x99 && e.b > 0 && !e.skip)
        if (const auto f = fillDb.find({e.tick, e.a}); f != fillDb.end()) e.b = uint8_t(drumVelocity(e.a, e.b, f->second));
    if (jazzTime && !latinPiece) {  // (the foot the file left out: planFeet; here, before the ride goes to the snare in the quiet phrases)
      int pr9 = 0;
      std::vector<DrumPlanNote> dn;
      for (const Event& e : song.ev) {
        if (e.status == 0xc9) pr9 = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && !e.skip) dn.push_back({e.t, e.a, e.b, (e.status & 15) == 9, brushKitWanted() ? Kit::kBrush : kitFor(pr9)});
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      const std::vector<AddedFoot> ft = planFeet(dn, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0);
      for (const AddedFoot& f : ft) {
        Event e{f.t, 0, uint8_t(0x99), uint8_t(44), uint8_t(f.velocity)};
        e.tick = uint64_t(std::max(0.0, fileBeat(f.beat) * song.div));
        song.ev.push_back(e);
        e.t = f.t + 0.06; e.status = 0x89; e.b = 0;
        song.ev.push_back(e);
      }
      if (!ft.empty()) {
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "  (the hi-hat's foot, none in the file: %d strokes on 2 and 4 under the ride)\n", int(ft.size()));
      }
    }
    if (jazzTime) {  // (the grooves by phrase: the band's level, the bass's notes a bar, the sixteenth runs)
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      const SongForm form = grooves.form;
      struct Acc { double vel = 0; int n = 0, bass = 0; std::set<long> runBeats; double pc[12] = {}; };
      std::vector<Acc> acc;
      std::map<std::pair<int, long>, int> six;
      int pp[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || ch == 9) continue;
        const double b = beatAt(e.t), f = b - std::floor(b);
        const size_t ph = size_t(form.at(b));
        if (acc.size() <= ph) acc.resize(ph + 1);
        if (ch == bassCh || (bassCh < 0 && pp[ch] >= 32 && pp[ch] <= 39)) ++acc[ph].bass;
        acc[ph].vel += e.b;
        ++acc[ph].n;
        if (std::fabs(f - 0.25) < 0.03 || std::fabs(f - 0.75) < 0.03) ++six[{ch, long(std::floor(b))}];
      }
      {
        std::map<int, double> since;  // (channel, key: from which beat it sounds)
        for (const Event& e : song.ev) {
          const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
          if ((e.status & 15) == 9 || (kind != 0x90 && kind != 0x80)) continue;
          const double b = beatAt(e.t);
          if (auto o = since.find(id); o != since.end()) {
            if (const size_t ph = size_t(form.at(o->second)); ph < acc.size()) acc[ph].pc[e.a % 12] += std::min(b - o->second, 4.0);
            since.erase(o);
          }
          if (kind == 0x90 && e.b > 0) since[id] = b;
        }
      }
      for (auto& [k, c] : six) {
        auto at = [&](long q) { auto it = six.find({k.first, q}); return it == six.end() ? 0 : it->second; };
        if (at(k.second - 1) + c + at(k.second + 1) >= 3) {
          const size_t ph = size_t(form.at(double(k.second)));
          if (ph < acc.size()) acc[ph].runBeats.insert(k.second);
        }
      }
      std::vector<GroovePhrase> gp(acc.size());
      double tunePc[12] = {};
      for (const Acc& a : acc)
        for (int c = 0; c < 12; ++c) tunePc[c] += a.pc[c] / double(acc.size());
      for (size_t i = 0; i < acc.size(); ++i) {
        const double span = form.top(i + 1) - form.top(i);
        {  // (a phrase's mode is heard in its surroundings: half of each neighbour's notes and a phrase's worth of the whole tune's with its own)
          double pc[12];
          for (int c = 0; c < 12; ++c) pc[c] = acc[i].pc[c] + tunePc[c] + 0.5 * ((i > 0 ? acc[i - 1].pc[c] : 0.0) + (i + 1 < acc.size() ? acc[i + 1].pc[c] : 0.0));
          gp[i].bright = brightness(pc);
        }
        for (const Song::Tempo& x : song.tempo)
          if (x.beat <= form.top(i) + 4 * bpb) gp[i].bpm = 60 / x.len;
        if (acc[i].n > 0) gp[i].level = bandLoud.level(form.top(i), form.top(i + 1));
        gp[i].bassPerBar = acc[i].bass / (span / bpb);
        gp[i].runShare = acc[i].runBeats.size() / span;
      }
      grooves = planGrooves(gp, form, &groovesSaid);
      // The ride's pattern on the snare (the owner 2026-12-12, after a pasted guide: "Right Hand (The Ride Cymbal Pattern): Your right
      // hand plays the classic swing ride rhythm (1, 2-and, 3, 4-and) on the right side of the head ... tapping lightly on the beats
      // and sweeping the 'and' of 2 and 4", over the left hand's sweep, "build the right hand playing the ride pattern on the snare").
      // With the brushed snare (the Brush kit, the Jazz kit), from 90 a minute up (slower: the ballad's own right hand), in the 8 bars whose
      // band plays at most as loud as the piece's middle phrase (the heads, the quiet solos; the louder ones keep the ride): the
      // ride's strokes (51, 59) go to the snare, a tap (38) on the beats, x PJ_SNARE_RIDEON_VEL (0.55) of their velocity, a lighter one
      // (x 0.8 of that) on the skip, drawn on as each brush tap is. The left hand's sweep goes on under them (no ride to trade with).
      // PJ_SNARE_RIDEON 0: the ride as written.
      if (knob("PJ_SNARE_RIDEON", 1) > 0 && !gp.empty()) {
        std::vector<double> lv;
        for (const GroovePhrase& g : gp)
          if (g.level > -99) lv.push_back(g.level);
        std::sort(lv.begin(), lv.end());
        const double mid = lv.empty() ? 0 : lv[lv.size() / 2];
        const double kVel = knob("PJ_SNARE_RIDEON_VEL", 0.55);
        std::vector<char> on(gp.size(), 0);
        for (size_t i = 0; i < gp.size(); ++i) {
          double len = 0.5;
          for (const Song::Tempo& x : song.tempo)
            if (x.beat <= form.top(i) + 4 * bpb) len = x.len;
          on[i] = gp[i].level > -99 && gp[i].level <= mid && 60 / len >= 90;
        }
        int prog9 = 0, moved = 0;
        std::map<int, int> open;  // (a ride key's held note: its count moved)
        std::string said;
        for (size_t i = 0; i < gp.size(); ++i) said += on[i] ? 's' : '-';
        for (Event& e : song.ev) {
          if ((e.status & 15) != 9) continue;
          const int kind = e.status & 0xf0;
          if (kind == 0xc0) { prog9 = e.a; continue; }
          if (e.a != 51 && e.a != 59) continue;
          if (kind == 0x90 && e.b > 0) {
            const double b = beatAt(e.t), f = b - std::floor(b);
            const size_t ph = size_t(form.at(b + 0.1));
            if (ph >= on.size() || !on[ph] || (kitOf(prog9) != Kit::kBrush && kitOf(prog9) != Kit::kJazz)) continue;
            const bool skip = f > 0.4 && f < 0.9;
            e.b = uint8_t(std::clamp<int>(int(std::lround(e.b * kVel * (skip ? 0.8 : 1.0))), 1, 127));
            ++open[e.a];
            e.a = 38;
            ++moved;
          } else if ((kind == 0x80 || kind == 0x90) && open[e.a] > 0) {
            --open[e.a];
            e.a = 38;
          }
        }
        if (moved > 0) std::fprintf(stderr, "  (the ride's pattern on the snare, the right brush: %d strokes, by the phrase (s the snare, - the ride): %s)\n", moved, said.c_str());
      }
      // (the brushes' swirl: how long a turn is, by the phrase)
      {
        std::vector<std::set<long>> on(gp.size());
        std::vector<int> bassN(gp.size(), 0), bassHalf(gp.size(), 0);
        std::fill(pp, pp + 16, 0);
        for (const Event& e : song.ev) {
          const int ch = e.status & 15;
          if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0 || ch == 9) continue;
          const double b = beatAt(e.t);
          const size_t ph = size_t(form.at(b + 0.1));
          if (ph >= gp.size()) continue;
          on[ph].insert(std::lround(b * 12));
          if (ch == bassCh || (bassCh < 0 && pp[ch] >= 32 && pp[ch] <= 39)) {
            ++bassN[ph];
            const double h = std::fmod(b + 0.15, 2.0);
            bassHalf[ph] += h < 0.3;
          }
        }
        std::vector<std::pair<double, double>>& out = SongClock::get().swirlTurns;
        double before = 0;
        std::string said;
        for (size_t i = 0; i < gp.size(); ++i) {
          SwirlPhrase p;
          const double b0 = form.top(i);
          double len = 0.5;
          for (const Song::Tempo& x : song.tempo)
            if (x.beat <= b0 + 4 * bpb) len = x.len;
          p.bpm = 60 / len;
          p.onsets = on[i].size() / (form.top(i + 1) - b0);
          p.beatsPerBar = bpb;
          p.twoFeel = bpb == 4 && gp[i].bassPerBar >= 1.4 && gp[i].bassPerBar <= 2.5 && bassHalf[i] >= 0.7 * bassN[i];
          const double turn = swirlTurn(p, before);
          if (turn != before) out.push_back({b0, turn});
          before = turn;
          said += turn == 0.5 ? 'e' : turn == 1 ? 'q' : turn == 2 ? 'h' : 'b';
        }
        if (!said.empty()) std::fprintf(stderr, "  (the brushes' swirl, a turn by the phrase (e a swung eighth, q a quarter note, h a half note, b a bar): %s)\n", said.c_str());
      }
    }
    // A skip written in triplets (a note at 2/3 of the beat, none at 1/3 or 1/2) is the same swung eighth as one
    // written at the half: it goes to the tempo's ratio too, and so does a file written wholly so, on the grid; a full
    // triplet stays as written. PJ_SWING_WRITTEN 0: every triplet beat at its written 2 : 1.
    static const bool kWritten = knob("PJ_SWING_WRITTEN", 1) > 0;
    const bool tripled = kWritten && drumsGridded && third >= 16 && third >= 3 * half && grid >= 0.7 * ons;
    if (jazz && (straight || tripled) && !isLatin && knob("PJ_SWING", 1.0) > 0) {
      // Where the band plays straight inside the swing (the owner, 2026-11-28: a classic device for
      // 2, 4 or 8 bars; Hihat.md 3.3), per beat, with a beat's ramp into it (back to the swing on
      // the beat itself):
      //   - a part's runs, found from their spacing (the owner: "could the system self decide about
      //     quintolas and similar?"): three or more of its notes in a row evenly spaced (each gap
      //     within 15 % of their mean) and quicker than a triplet's quaver (a mean gap 0.3 beats or
      //     less: sixteenths, quintolas, sextuplets, septuplets): their beats even, as played, and
      //     each beat's first note of the run a little accented (x 1.08, the rest x 0.97: the
      //     classical grouping, against the band's own 2 and 4);
      //   - an ensemble break (two bars or more without drums and bass, the others playing): all
      //     straight, the unison lines locked together;
      //   - the drummer's float: the two bars before a chorus's top, the drums and bass straight, in
      //     about one chorus of three (PJ_SWING_FLOAT), never in the first 64 bars or the last 8, nor
      //     where no chorus comes round.
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::map<long, int> rhythmBar, otherBar;
      std::map<int, std::vector<std::pair<double, size_t>>> lines;  // (a part's onsets: beat, event)
      double lastBeat = 0;
      std::set<std::pair<int, long>> tripletBeat, halfBeat, fullTriplet, offBeat;
      std::set<long> marked;  // (beats whose skip the drummer marks: a crash, a strong bass drum or snare)
      {
        int pp[16] = {};
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int ch = e.status & 15;
          if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
          const double b = beatAt(e.t);
          lastBeat = std::max(lastBeat, b);
          const long bar = long(std::floor(b / bpb));
          const double f = b - std::floor(b);
          if (std::fabs(f - 1 / 3.0) < 0.02 || std::fabs(f - 2 / 3.0) < 0.02) tripletBeat.insert({ch, long(std::floor(b))});
          if (std::fabs(f - 1 / 3.0) < 0.02) fullTriplet.insert({ch, long(std::floor(b))});
          if (std::fabs(f - 0.5) < 0.02) halfBeat.insert({ch, long(std::floor(b))});
          if (std::fabs(f - 0.5) < 0.02 || std::fabs(f - 2 / 3.0) < 0.02) {
            if (ch != 9) offBeat.insert({ch, long(std::floor(b))});
            else if (e.a == 49 || e.a == 57 || (e.b >= 96 && (e.a == 35 || e.a == 36 || e.a == 38 || e.a == 40))) marked.insert(long(std::floor(b)));
          }
          const bool rh = ch == 9 || ch == bassCh || (pp[ch] >= 32 && pp[ch] <= 39);
          ++(rh ? rhythmBar : otherBar)[bar];
          if (!rh) {
            auto& l = lines[ch];
            if (l.empty() || b - l.back().first > 0.04) l.push_back({b, i});  // (a chord's notes: one onset)
          }
        }
      }
      // A hit off the beat, two other parts or more with the drummer's mark: struck as one, at the drummer's ratio
      // (each at its own, the horns were 52 ms before the drums at 100 a minute). PJ_SWING_HITS 0: each at its own.
      static const bool kHits = knob("PJ_SWING_HITS", 1) > 0;
      std::map<long, int> struckBy;
      for (const auto& [ch, q] : offBeat) struckBy[q] += kHits && marked.count(q);
      std::set<long> allStraight, rhythmStraight;  // (beats)
      std::set<std::pair<int, long>> partStraight;
      std::set<size_t> runHeads, runRest;
      for (auto& [ch, l] : lines) {
        for (size_t a = 0; a + 2 < l.size();) {
          // the longest even run from a: each gap within 15 % of the running mean
          size_t z = a + 1;
          double sum = l[a + 1].first - l[a].first;
          while (z + 1 < l.size()) {
            const double g = l[z + 1].first - l[z].first, m = sum / (z - a);
            if (std::fabs(g - m) > 0.15 * m) break;
            sum += g;
            ++z;
          }
          const double mean = sum / (z - a);
          bool even = z - a >= 2 && mean <= 0.3 && mean >= 0.05;
          for (size_t k = a + 1; even && k <= z; ++k)
            even = std::fabs((l[k].first - l[k - 1].first) - mean) <= 0.15 * mean;
          if (!even) { ++a; continue; }
          long lastHead = -1;
          for (size_t k = a; k <= z; ++k) {
            const long q = long(std::floor(l[k].first + 0.5 * mean));  // (a note just before the beat: of the beat)
            partStraight.insert({ch, long(std::floor(l[k].first))});
            if (q != lastHead) { runHeads.insert(l[k].second); lastHead = q; }
            else runRest.insert(l[k].second);
          }
          a = z;
        }
      }
      for (size_t i : runHeads) song.ev[i].b = uint8_t(std::clamp(int(std::lround(song.ev[i].b * 1.08)), 1, 127));
      for (size_t i : runRest) song.ev[i].b = uint8_t(std::clamp(int(std::lround(song.ev[i].b * 0.97)), 1, 127));
      const long lastBar = long(std::floor(lastBeat / bpb));
      int breaks = 0, floats = 0;
      std::vector<long> breaths;  // (the downbeats the band comes back in on: bars)
      for (long bar = 0; bar <= lastBar;) {
        long e = bar;
        while (e <= lastBar && !rhythmBar.count(e) && otherBar.count(e)) ++e;
        if (e - bar >= 2) {
          for (long q = long(std::ceil(bar * bpb)); q < long(std::ceil(e * bpb)); ++q) allStraight.insert(q);
          ++breaks;
          if (e <= lastBar) breaths.push_back(e);
        }
        bar = std::max(e, bar + 1);
      }
      {
        static const double kFloat = knob("PJ_SWING_FLOAT", 0.33);
        Rng rf(0xf10a7);
        const SongForm& f = grooves.form;
        const int round = f.chorus == 12 ? 36 : 32;  // (whole choruses)
        static const bool kForm = knob("PJ_FORM", 1) > 0;
        for (long top = kForm ? f.first + (63 + round) / round * round : 64; (f.chorus || !kForm) && top <= lastBar - 8; top += round)
          if (rf.unit() < kFloat && rhythmBar.count(top - 2) && rhythmBar.count(top - 1)) {
            for (long q = long(std::ceil((top - 2) * bpb)); q < long(std::ceil(top * bpb)); ++q) rhythmStraight.insert(q);
            ++floats;
            breaths.push_back(top);
          }
      }
      // The dynamics in the swing (the owner, 2026-11-28): louder wider, softer straighter. The
      // band's level over the bar before (bandLoud) against the piece's median; a sudden drop
      // flattens at once. The horns' lay-back with it (none when soft).
      // The director's course of the swing through the piece (swingCourse: dx/dt = (T - x) / tau,
      // src/rideplan.h). The target T by the beat: the phrase's groove x the dynamics, 0 in a break
      // and in the last two beats into the final note (the band lands together, unswung); the
      // rhythm section's also 0 in its float. The dynamics (the owner's model): the band's level
      // against the piece's own mezzo forte (its median), d = dB over it / 8 in -1 .. 1, the
      // swing x (1 + 0.25 d) (PJ_SWING_DYN: the 0.25).
      // The tempo it swings to is anticipated (the owner's model): the tempo 0.35 s ahead
      // (PJ_SWING_ANTICIPATE), so an accelerando straightens and a ritardando widens before they
      // arrive; the equation's tau is the lag of the hands.
      static const double kDyn = knob("PJ_SWING_DYN", 0.25), kAhead = knob("PJ_SWING_ANTICIPATE", 0.35);
      const long beats = long(std::ceil(lastBeat)) + 2;
      for (long q = std::max(0L, long(std::floor(lastBeat)) - 2); q < long(std::floor(lastBeat)); ++q) allStraight.insert(q);
      auto timeAtBeat = [&](double q) {
        if (song.tempo.empty()) return q * 0.5;
        const Song::Tempo* x = &song.tempo.front();
        for (const Song::Tempo& y : song.tempo)
          if (y.beat <= q) x = &y;
        return x->t + (q - x->beat) * x->len;
      };
      std::vector<double> dynAt(beats, 1.0), bpmAt(beats), tAll(beats), tRh(beats);
      double bpmLo = 1e9, bpmHi = 0;
      for (long q = 0; q < beats; ++q) {
        bpmAt[q] = 60 / lenAt(timeAtBeat(double(q)) + kAhead);
        bpmLo = std::min(bpmLo, bpmAt[q]); bpmHi = std::max(bpmHi, bpmAt[q]);
        const size_t gq = size_t(grooves.form.at(double(q)));
        const double gs = gq < grooves.size() ? grooves[gq].swing : 1.0;
        const double lv = bandLoud.level(q - bpb, double(q));
        dynAt[q] = lv > -99 ? 1 + kDyn * std::clamp(lv / 8, -1.0, 1.0) : 1.0;
        const Feel feel = grooves.feelAt(double(q));
        tAll[q] = allStraight.count(q) ? 0.0 : gs * dynAt[q] * (1 - 0.15 * feel.sorrow + 0.06 * feel.joy);
        tRh[q] = rhythmStraight.count(q) ? 0.0 : tAll[q];
      }
      for (long q = 0; q + 1 < beats; ++q) {  // (into a straight passage over the beat before: half way)
        if (allStraight.count(q + 1) && !allStraight.count(q)) tAll[q] *= 0.5;
        if (rhythmStraight.count(q + 1) && !rhythmStraight.count(q)) tRh[q] = std::min(tRh[q], 0.5 * tAll[q]);
      }
      std::vector<double> beatSec(beats);
      for (long q = 0; q < beats; ++q) beatSec[q] = timeAtBeat(q + 1.0) - timeAtBeat(double(q));
      const std::vector<double> xAll = swingCourse(tAll, beatSec), xRh = swingCourse(tRh, beatSec);
      swingDepth = xRh;
      double xlo = 9, xhi = 0;
      int pg[16] = {};
      double rd = 0, rp = 0, n = 0, np = 0;
      // (A jazz guitar's comping, two notes or more struck together, goes with the ride's skip: Pocket.md 1.9.)
      std::set<std::pair<int, uint64_t>> compTick;
      std::map<int, bool> compOpen;
      {
        std::map<std::pair<int, uint64_t>, int> struck;
        int pp[16] = {};
        for (const Event& e : song.ev) {
          const int ch = e.status & 15;
          if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
          if ((e.status & 0xf0) == 0x90 && e.b > 0 && ch != 9 && pp[ch] == 26) ++struck[{ch, e.tick}];
        }
        static const double kTime = knob("PJ_JAZZ_TIME", 1);
        if (kTime > 0)
          for (auto& [k, c] : struck)
            if (c >= 2) compTick.insert(k);
      }
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        const double len = lenAt(e.t), b = beatAt(e.t), f = b - std::floor(b);
        const long q = std::clamp(long(std::floor(b)), 0L, beats - 1);  // (all by the beat: a note and its end within it alike)
        const double r = drummerSwing(bpmAt[q]);
        const bool rhythm = ch == 9 || ch == bassCh || (pg[ch] >= 32 && pg[ch] <= 39);
        const bool note = (e.status & 0xe0) == 0x80;  // (a note-on or a note-off: their key)
        const bool strikes = (e.status & 0xf0) == 0x90 && e.b > 0;
        bool comps = false;
        if (note && pg[ch] == 26 && !rhythm) {
          bool& o = compOpen[ch * 128 + e.a];
          if (strikes) o = compTick.count({ch, e.tick}) > 0;
          comps = o;
        }
        const auto by = struckBy.find(q);
        const bool hit = by != struckBy.end() && by->second >= 2 && offBeat.count({ch, q});
        const double rr = rhythm || comps || hit ? r : instrumentSwing(bpmAt[q], pg[ch], note ? e.a : 60);
        // (a part's own sixteenth runs: even, with a beat's ramp into them)
        auto run = [&](long k) { return !rhythm && partStraight.count({ch, k}) ? 1.0 : 0.0; };
        // (a beat the part writes in triplets, with nothing at the half, is already swung: left whole,
        // so a note never ends before it begins)
        const bool thirds = tripletBeat.count({ch, q}) && !halfBeat.count({ch, q});
        const bool skip = kWritten && !fullTriplet.count({ch, q}) && (thirds || (tripled && !halfBeat.count({ch, q})));
        const double at = skip ? 2.0 / 3 : 0.5;
        const double mix = thirds && !skip ? 1.0 : std::max(run(q), 0.5 * run(q + 1));
        const double x = (rhythm || hit ? xRh : xAll)[q], dyn = dynAt[q];
        xlo = std::min(xlo, x); xhi = std::max(xhi, x);
        if (strikes && pg[ch] == 26 && !rhythm && mix == 0)
          jazzLag[{ch, e.tick}] = (swingWarp(f, 1 + (r - 1) * xRh[q], at) - swingWarp(f, 1 + (rr - 1) * x, at)) * len;
        if (!thirds || skip) e.t += (swingWarp(f, 1 + (rr - 1) * x * (1 - mix), at) - f) * len;
        // The horns lay back behind the rhythm section (their swing is in the phrasing, not the gap);
        // soft, they sit on the beat; loud, up to twice as far back.
        static const double kLayback = knob("PJ_SWING_LAYBACK_MS", 8) * 1e-3;
        if (e.status < 0xf0 && !rhythm && !hit && pg[ch] >= 56 && pg[ch] <= 79) e.t += kLayback * std::clamp((dyn - 0.75) / 0.25, 0.0, 2.0);
        if (note && (e.status & 0xf0) == 0x90 && e.b > 0) {  // (as played: the tempo's ratio through the course)
          const double played = 1 + (rr - 1) * x * (1 - mix);
          if (rhythm) { rd += played; ++n; }
          else { rp += played; ++np; }
        }
      }
      // The breath (Luftpause; the owner, 2026-11-28): the downbeat the band comes back in on after
      // a break or the drummer's float lands late, the whole band together: from it the time is
      // moved by d = min(140 ms, 0.18 beat) x PJ_SWING_BREATH, the shift dying away over the next
      // beats (tau 0.75 beat: the band catches up to the pulse). The notes before keep their times
      // (an end on the downbeat too: the breath is a silence).
      static const double kBreath = knob("PJ_SWING_BREATH", 1.0);
      double breathMs = 0;
      if (kBreath > 0)
        for (long bar : breaths) {
          const double tA = timeAtBeat(bar * bpb), beat = lenAt(tA);
          const double d = std::min(0.14, 0.18 * beat) * kBreath, tau = 0.75 * beat;
          breathMs = std::max(breathMs, d * 1e3);
          std::set<std::pair<int, int>> late;  // (the notes begun on the late downbeat: their ends go with them)
          for (Event& e : song.ev) {
            const bool off = (e.status & 0xf0) == 0x80 || ((e.status & 0xf0) == 0x90 && e.b == 0);
            const std::pair<int, int> key{e.status & 15, e.a};
            if (e.t < tA - 0.02 || (off && e.t < tA + 0.02 && !late.count(key))) continue;
            if ((e.status & 0xf0) == 0x90 && e.b > 0) late.insert(key);
            e.t += d * std::exp(-std::max(0.0, e.t - tA) / tau);
          }
        }
      // (a check: the notes the moves turned around, an end before its start)
      int turned = 0;
      {
        std::map<std::pair<int, int>, std::vector<double>> open;
        for (const Event& e : song.ev) {
          const std::pair<int, int> key{e.status & 15, e.a};
          const bool on = (e.status & 0xf0) == 0x90 && e.b > 0, off = (e.status & 0xf0) == 0x80 || ((e.status & 0xf0) == 0x90 && e.b == 0);
          auto& v = open[key];
          if (on) v.push_back(e.t);
          else if (off && !v.empty()) { turned += e.t < v.front() - 1e-9; v.erase(v.begin()); }
        }
      }
      if (turned) std::fprintf(stderr, "  (the swing: %d notes end before they begin!)\n", turned);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::fprintf(stderr, "  (swung: the file's eighths written %s (%d at the half beat, %d at two thirds); as played, on average: the drums and bass at %.2f : 1, the others' notes at %.2f (the keyboards by hand, the horns straightest and laid back))\n",
                   tripled ? "in triplets" : "straight", half, third, rd / std::max(1.0, n), rp / std::max(1.0, np));
      std::fprintf(stderr, "  (played straight inside the swing: %zu beats of a part's even runs (sixteenths, quintolas, septuplets ..; their heads accented), %d ensemble breaks, the drummer's float before %d chorus tops; a breath of %.0f ms before the band comes back in, %zu times)\n",
                   partStraight.size(), breaks, floats, breathMs, breaths.size());
      std::fprintf(stderr, "  (the director's swing course (dx/dt = (T - x) / tau, 60 ms flattening, 300 ms deepening: the groove, the dynamics, the straight passages, the last beats unswung): its depth %.2f .. %.2f; the tempo anticipated %.2f s, %.0f .. %.0f bpm)\n",
                   xlo, xhi, kAhead, bpmLo, bpmHi);
    } else if (jazz && straight && isLatin) {
      std::fprintf(stderr, "  (not swung: straight eighths in a Latin piece)\n");
    }
  }
  // A pianist's decorative scale run (the owner, 2026-11-29: "exponentially slowed down about 45 %, compressed early
  // and then slowed down, especially if going up the scale"): notes in one direction by steps
  // (three semitones at most), even (within a quarter) and quick (a 32nd of a whole note, 0.15 of a beat, or
  // quicker), at most three beats of them. Its gaps grow exponentially, the last 1 / (1 - 0.45) = 1.82 of the first going
  // up (PJ_RUN_SLOW 0.45), half of the slowing going down (PJ_RUN_DOWN 0.5); its start, and the note it
  // arrives on, keep their times. That is the least; the more the place means, the stronger, the exponent up to 1.75 times
  // (PJ_RUN_MORE 0.75; the last gap 2.9 times the first, 3.0 in a true extreme: "as far as we want to go, or 5 % more in a true
  // extreme", the owner; the first never under 18 ms): by the level
  // there over the piece's (0.4), the rise into it (0.2), its goal the highest for four bars round (0.35), held a beat or
  // followed by air (0.2), on a bar's first beat (0.1), a slow piece (0.15 under 80 a minute). Decorative: a channel with a third or more of its notes in such runs is a texture, left as it is, and
  // a Baroque piece's are its figures.
  // (The owner on an earlier rule, which had bent a slow arpeggio in the middle of a human's line: "stuttered", the
  // unbent "much better".) So: six notes or more; 85 ms a note or quicker; steps, at most a quarter of them three semitones; an
  // arrival: the line's next note after its last comes no sooner than the last gap, and 1.5 of the run's usual at least;
  // and a part on the grid (PJ_RUN_PLAYED 1: one played in too: its player has shaped it).
  if (static const double kSlow = std::clamp(knob("PJ_RUN_SLOW", 0.45), 0.0, 0.9); kSlow > 0 && !(dir.acts && dir.style == Direction::kBaroque)) {
    static const double kDownX = knob("PJ_RUN_DOWN", 0.5);
    static const double kMore = std::max(0.0, knob("PJ_RUN_MORE", 0.75));
    struct On { double t; int key; size_t i; };
    std::map<int, std::vector<On>> line;
    std::map<int, int> total, gridded;
    static const bool kPlayed = knob("PJ_RUN_PLAYED", 0) > 0;
    int pg[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip || pg[ch] > 5) continue;
      line[ch].push_back({e.t, e.a, i});
      ++total[ch];
      const long dv = std::max(24, int(song.div)), tk = long(e.tick) % dv;
      gridded[ch] += (tk * 16) % dv == 0 || (tk * 24) % dv == 0;  // (to 64ths: they are its notes)
    }
    auto lenAtT = [&](double t) {
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= t || &x == &song.tempo.front()) len = x.len;
      return len;
    };
    int runs = 0, up = 0, moved = 0;
    double xLo = 9, xHi = 0;
    std::map<char, int> arcs;
    std::vector<std::pair<double, int>> loud;  // (the pitched notes: time, velocity)
    std::vector<int> vels;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && !e.skip && (e.status & 15) != 9) { loud.push_back({e.t, e.b}); vels.push_back(e.b); }
    std::sort(loud.begin(), loud.end());
    std::nth_element(vels.begin(), vels.begin() + vels.size() / 2, vels.end());
    const double velMed = vels.empty() ? 64 : vels[vels.size() / 2];
    auto levelIn = [&](double a, double z) {  // (-1: too few notes)
      double s = 0;
      int c = 0;
      for (auto it = std::lower_bound(loud.begin(), loud.end(), std::make_pair(a, 0)); it != loud.end() && it->first < z; ++it) { s += it->second; ++c; }
      return c >= 3 ? s / c : -1.0;
    };
    const double runBpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto beatAtT = [&](double t) {
      double b = t / 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= t || &x == &song.tempo.front()) b = x.beat + (t - x.t) / x.len;
      return b;
    };
    for (auto& [ch, l] : line) {
      if (!kPlayed && gridded[ch] < 0.9 * total[ch]) continue;
      struct Run { std::vector<size_t> at; bool up; };
      std::vector<Run> found;
      std::vector<char> used(l.size(), 0);
      int inRuns = 0;
      for (size_t a = 0; a < l.size(); ++a) {
        if (used[a]) continue;
        for (int dirn : {1, -1}) {
          std::vector<size_t> r{a};
          double mean = 0;
          for (size_t k = a + 1; k < l.size(); ++k) {  // (the other hand's notes passed over)
            const On &p = l[r.back()], &x = l[k];
            const double g = x.t - p.t, len = lenAtT(p.t);
            if (g > std::min(0.15 * len, 0.085) || (mean > 0 && g > 1.25 * mean)) break;
            const int d = (x.key - p.key) * dirn;
            if (used[k] || d < 1 || d > 3 || g < 0.008 || (mean > 0 && g < 0.75 * mean)) continue;
            mean = (mean * (r.size() - 1) + g) / r.size();
            r.push_back(k);
          }
          int thirds = 0;
          for (size_t k = 1; k < r.size(); ++k) thirds += std::abs(l[r[k]].key - l[r[k - 1]].key) == 3;
          if (r.size() >= 6 && 4 * thirds <= int(r.size()) && l[r.back()].t - l[a].t <= 3 * lenAtT(l[a].t)) {
            for (size_t k : r) used[k] = 1;
            inRuns += int(r.size());
            found.push_back({r, dirn > 0});
            break;
          }
        }
      }
      if (inRuns * 3 >= total[ch]) continue;
      // (the hands together, or a glissando read as two: runs overlapping by half bend as one)
      std::sort(found.begin(), found.end(), [&](const Run& a, const Run& b) { return l[a.at[0]].t < l[b.at[0]].t; });
      for (size_t a = 0; a < found.size(); ++a)
        for (size_t b = a + 1; b < found.size();) {
          const double a0 = l[found[a].at.front()].t, a1 = l[found[a].at.back()].t, b0 = l[found[b].at.front()].t, b1 = l[found[b].at.back()].t;
          const double both = std::min(a1, b1) - std::max(a0, b0);
          if (found[a].up == found[b].up && both > 0.5 * std::min(a1 - a0, b1 - b0)) {
            found[a].at.insert(found[a].at.end(), found[b].at.begin(), found[b].at.end());
            std::sort(found[a].at.begin(), found[a].at.end(), [&](size_t x, size_t y) { return l[x].t < l[y].t; });
            found.erase(found.begin() + b);
          } else {
            ++b;
          }
        }
      // (the owner: "when there are many ... they should be less exponentially accelerated, and if they are repeated, there
      // should be a progression ..., first the least acceleration, and the last one the most") Many: the exponent x 1 / (1 + 0.08 a run
      // over three in the part), 0.5 at the least. Repeated: runs of one direction and about one length (three in
      // ten) within four bars of each other: from 0.35 of its own for the first up to all of it for the last.
      // PJ_RUN_MANY, PJ_RUN_FIRST.
      static const double kMany = knob("PJ_RUN_MANY", 0.08), kFirst = knob("PJ_RUN_FIRST", 0.35);
      std::sort(found.begin(), found.end(), [&](const Run& a, const Run& b) { return l[a.at[0]].t < l[b.at[0]].t; });
      std::vector<double> share(found.size(), 1.0);
      const double many = std::max(0.5, 1 / (1 + kMany * std::max(0.0, double(found.size()) - 3)));
      for (size_t a = 0; a < found.size();) {
        size_t z = a;
        auto alike = [&](const Run& x, const Run& y) {
          const double p = double(x.at.size()), q = double(y.at.size());
          return x.up == y.up && std::fabs(p - q) <= 0.3 * std::max(p, q) && l[y.at[0]].t - l[x.at.back()].t < 4 * runBpb * lenAtT(l[x.at[0]].t);
        };
        while (z + 1 < found.size() && alike(found[z], found[z + 1])) ++z;
        for (size_t k = a; k <= z; ++k) share[k] = many * (z > a ? kFirst + (1 - kFirst) * double(k - a) / double(z - a) : 1.0);
        a = z + 1;
      }
      for (size_t ri = 0; ri < found.size(); ++ri) {
        const Run& r = found[ri];
        size_t n = 0;  // (gaps: notes struck together one)
        for (size_t k = 1; k < r.at.size(); ++k) n += l[r.at[k]].t - l[r.at[k - 1]].t > 0.008;
        n = std::max<size_t>(n, 2);
        const double t0 = l[r.at.front()].t, t1 = l[r.at.back()].t, slow = kSlow * (r.up ? 1.0 : kDownX);
        // (how much the place means: 0 .. 1)
        const double len = lenAtT(t1);
        double e = 0;
        if (const double lv = levelIn(t0 - 2 * len, t1 + 2 * len); lv >= 0) e += 0.4 * std::clamp((lv - velMed) / 14, -0.5, 1.0);
        if (const double b0 = levelIn(t0 - 8 * len, t0 - 4 * len), b1 = levelIn(t0 - 2 * len, t1 + len); b0 >= 0 && b1 >= 0) e += 0.2 * std::clamp((b1 - b0) / 10, -0.5, 1.0);
        const int goal = std::max(l[r.at.back()].key, l[r.at.front()].key);
        bool top = true;
        double nextOn = 1e9;
        for (const On& x : l) {
          if (std::fabs(x.t - t1) < 2 * runBpb * len && x.key > goal) top = false;
          if (x.t > t1 + 0.02 && x.key >= 55) nextOn = std::min(nextOn, x.t);
        }
        if (top) e += 0.35;
        if (nextOn - t1 < 1.5 * (t1 - t0) / n) continue;  // (the line runs on: no goal here)
        if (nextOn - t1 > 0.9 * len) e += 0.2;
        if (const double b = beatAtT(t1) / runBpb; std::fabs(b - std::round(b)) * runBpb < 0.12) e += 0.1;
        if (60 / len < 80) e += 0.15;
        double x = 1 + kMore * std::clamp(0.2 + e, 0.0, 1.0);  // (an ordinary place: 1.15; the most 1.75)
        if (kMore > 0) x += 0.09 * std::clamp((e - 0.85) / 0.25, 0.0, 1.0);  // (a true extreme: 5 % more)
        x *= share[ri];
        double ratio = std::pow(1 / (1 - slow), x);
        auto qOf = [&](double ra) { return std::pow(ra, 1.0 / std::max<size_t>(1, n - 1)); };
        auto g0Of = [&](double qq) { return (t1 - t0) * (qq <= 1 + 1e-9 ? 1.0 / n : (qq - 1) / (std::pow(qq, double(n)) - 1)); };
        while (ratio > 1.2 && g0Of(qOf(ratio)) < 0.018) ratio *= 0.97;
        // (the last gap no longer than the goal is held: else the line would lurch on)
        while (ratio > 1.001 && g0Of(qOf(ratio)) * ratio > nextOn - t1) ratio = std::max(1.0, 0.97 * ratio);
        const double q = qOf(ratio);
        x = std::log(ratio) / std::max(1e-9, -std::log(1 - slow));
        xLo = std::min(xLo, x);
        xHi = std::max(xHi, x);
        // (the time bent as a whole: t0 + T (R^u - 1) / (R - 1), u the share of the run gone: the gaps
        // of an even one grow by q each)
        const double R = std::pow(q, double(n));
        // Its arc: the slowing by default; another where the director's reading asks for it (readIntent, src/rideplan.h).
        ArcContext ctx;
        ctx.quiet = levelIn(t0, t1 + 0.01) >= 0 && levelIn(t0, t1 + 0.01) <= velMed - 4;
        ctx.ballad = dir.ballad;
        ctx.romantic = dir.acts && dir.style == Direction::kRomantic;
        ctx.beats = (t1 - t0) / len;
        ctx.bpm = 60 / len;
        ctx.held = nextOn - t1 > 0.8 * len;
        ctx.up = r.up;
        if (const double b0 = levelIn(t0 - 8 * len, t0), b1 = levelIn(t1, t1 + 8 * len); b0 >= 0 && b1 >= 0) ctx.rise = std::clamp((b1 - b0) / 10, -1.0, 1.0);
        int runV = 0, landV = 0;
        for (size_t k : r.at) runV = std::max(runV, int(song.ev[l[k].i].b));
        for (const On& y : l)
          if (y.t > t1 - 0.015 && y.t < t1 + 0.015) landV = std::max(landV, int(song.ev[y.i].b));
        if (const double b = beatAtT(t1); std::fabs(b - std::round(b)) < 0.1) ctx.lands = landV >= runV + 8;
        const char kind8 = grooves.kindAt(beatAtT(t0));
        ctx.drive = kind8 == 's' ? 1.0 : kind8 == 'g' ? 0.0 : 0.5;
        static Rng arcRng(0xa4c5);
        const char arc = knob("PJ_RUN_ARCS", 1) > 0 ? arcFor(readIntent(ctx, arcRng)) : 'e';
        ++arcs[arc];
        std::vector<double> acc{0.0};
        if (arc != 'e')
          for (double g : arcGaps(arc, n, std::max(0.4, share[ri]), arcRng)) acc.push_back(acc.back() + g);
        auto warp = [&](double w) {
          const double u = std::clamp((w - t0) / std::max(1e-9, t1 - t0), 0.0, 1.0);
          if (arc != 'e') {
            const size_t k = std::min(n - 1, size_t(u * double(n)));
            return t0 + (t1 - t0) * (acc[k] + (u * double(n) - double(k)) * (acc[k + 1] - acc[k]));
          }
          return R <= 1 + 1e-9 ? w : t0 + (t1 - t0) * (std::pow(R, u) - 1) / (R - 1);
        };
        for (size_t k = 0; k < r.at.size(); ++k) {
          Event& on = song.ev[l[r.at[k]].i];
          for (size_t j = l[r.at[k]].i + 1; j < song.ev.size(); ++j) {  // (its release with it, within the run)
            Event& off = song.ev[j];
            const int kind = off.status & 0xf0;
            if ((off.status & 15) != ch || off.a != on.a || !(kind == 0x80 || (kind == 0x90 && off.b == 0))) continue;
            if (off.t < t1) off.t = warp(off.t);
            break;
          }
          on.t = warp(on.t);
          ++moved;
        }
        ++runs;
        up += r.up;
      }
    }
    if (runs) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::fprintf(stderr, "  (the pianist's decorative runs: %d (%d up), %d notes: quick at first, slowing by %.0f %% up, %.0f %% down at the least; by their place %.1f .. %.1f times that exponent; their arcs: %d slowing, %d quickening, %d arched, %d hesitating, %d broadening, %d feathered, %d even)\n",
                   runs, up, moved, 100 * kSlow, 100 * kSlow * kDownX, xLo, xHi, arcs['e'], arcs['q'], arcs['a'], arcs['v'], arcs['b'], arcs['w'] + arcs['r'], arcs['=']);
    }
  }
  // A pianist's tremolos, shaped (planTremolos): a part on the grid, in jazz one played in too (PJ_TREMOLO_PLAYED), not a Baroque piece's.
  if (!(dir.acts && dir.style == Direction::kBaroque) && knob("PJ_TREMOLO", 1) > 0) {
    std::map<int, std::vector<BassPlayed>> line;
    std::map<int, std::vector<std::pair<size_t, size_t>>> where;  // (the note-on, the note-off)
    std::map<int, size_t> open;
    std::map<int, int> total, gridded;
    int pg[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
      if (kind == 0x80 || e.b == 0) {
        if (auto o = open.find(ch * 128 + e.a); o != open.end()) { line[ch][o->second].off = e.t; where[ch][o->second].second = i; open.erase(o); }
        continue;
      }
      if (pg[ch] > 5) continue;
      open[ch * 128 + e.a] = line[ch].size();
      line[ch].push_back({e.t, e.t + 0.1, e.a, e.b});
      where[ch].push_back({i, size_t(-1)});
      const long dv = std::max(24, int(song.div)), tk = long(e.tick) % dv;
      ++total[ch];
      gridded[ch] += (tk * 16) % dv == 0 || (tk * 24) % dv == 0;  // (to 64ths: they are its notes)
    }
    const bool kPlayed = knob("PJ_TREMOLO_PLAYED", jazzPiece() || jazzTime ? 1 : 0) > 0;  // (in jazz by default: the owner)
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    bool moved = false;
    for (auto& [ch, l] : line) {
      if (!kPlayed && gridded[ch] < 0.9 * total[ch]) continue;
      std::string said;
      for (const Tremolo& x : planTremolos(l, tm, {dir.ballad, dir.acts && dir.style == Direction::kRomantic, &grooves, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0}, &said))
        for (size_t j = 0; j < x.note.size(); ++j) {
          const auto [on, off] = where[ch][x.note[j]];
          song.ev[on].t = x.t[j];
          song.ev[on].b = uint8_t(x.velocity[j]);
          if (off != size_t(-1)) song.ev[off].t = std::max(x.off[j], x.t[j] + 0.005);
          moved = true;
        }
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
}

}  // namespace playsong
}  // namespace pajupilli
