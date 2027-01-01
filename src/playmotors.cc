// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the vibraphone's motor, the church organ's
// plan, players with a gathering window.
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

#include "heard.h"
#include "knob.h"
#include "modalinst.h"
#include "organ.h"
#include "organplan.h"
#include "vmath.h"

namespace pajupilli {
namespace playsong {

void planMotors(PlaySong& play) {
  auto& room = play.room;
  auto& song = play.song;
  auto& parts = play.parts;
  auto& skipped = play.skipped;
  auto& unbuilt = play.unbuilt;
  // A vibraphone's motor, set as a vibist sets it (between sections, not ridden), bar by bar by
  // how exposed the part is: among many instruments the openings on the eighth notes (by the
  // song's clock: the vibraphone stands out); alone (a solo piece, or a solo passage in a slow
  // song) or very gentle, a slow shimmer of 0.7 - 1.3 Hz (the gentler, the slower). A change
  // lasts four bars at least. A file riding the mod wheel on the channel keeps the motor.
  for (auto& [id, p] : parts) {
    if (std::strncmp(p.inst->name, "vibraphone", 10) != 0) continue;
    auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(0));
    if (!mp) continue;
    const int ch = id / 128;
    auto tempoAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return k;
    };
    auto beatAt = [&](double t) {
      if (song.tempo.empty()) return t / 0.5;
      const size_t k = tempoAt(t);
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    auto timeAt = [&](double beat) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= beat) ++k;
      return song.tempo.empty() ? beat * 0.5 : song.tempo[k].t + (beat - song.tempo[k].beat) * song.tempo[k].len;
    };
    struct On { double t; int ch, vel; };
    std::vector<On> mine, others;
    bool wheel = false;
    for (const Event& e : song.ev) {
      const int ech = e.status & 15;
      if (ech == ch && (e.status & 0xf0) == 0xb0 && e.a == 1 && e.b > 0) wheel = true;
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || ech == 9) continue;
      (ech == ch ? mine : others).push_back({e.t, ech, e.b});
    }
    if (wheel || mine.empty()) continue;
    // The part's mood (the tempo, how busy, how loud).
    std::vector<double> q;
    double vel = 0, playing = 0;
    for (size_t i = 0; i < mine.size(); ++i) {
      q.push_back(song.tempo.empty() ? 0.5 : song.tempo[tempoAt(mine[i].t)].len);
      vel += mine[i].vel;
      if (i) playing += std::min(2.0, mine[i].t - mine[i - 1].t);
    }
    std::nth_element(q.begin(), q.begin() + long(q.size() / 2), q.end());
    const double quarter = q[q.size() / 2], bpm = 60 / quarter;
    vel /= double(mine.size());
    const double busy = mine.size() > 1 ? double(mine.size() - 1) / std::max(0.5, playing) : 0;
    const double mood = std::clamp(0.45 * (bpm - 60) / 100 + 0.35 * std::min(1.0, busy / 6) + 0.2 * (vel - 40) / 70, 0.0, 1.0);
    const bool slow = bpm < 100;
    // How many others play around each of its onsets (within two beats), bar by bar (4 quarters).
    std::vector<double> crowdSum, crowdN;
    double crowdAll = 0;
    size_t lo = 0;
    for (const On& n : mine) {
      const double w = 2 * (song.tempo.empty() ? 0.5 : song.tempo[tempoAt(n.t)].len);
      while (lo < others.size() && others[lo].t < n.t - w) ++lo;
      bool seen[16] = {};
      int c = 0;
      for (size_t j = lo; j < others.size() && others[j].t <= n.t + w; ++j)
        if (!seen[others[j].ch]) seen[others[j].ch] = true, ++c;
      const int bar = int(beatAt(n.t) / 4);
      if (bar >= int(crowdSum.size())) crowdSum.resize(bar + 1, 0), crowdN.resize(bar + 1, 0);
      crowdSum[bar] += c;
      crowdN[bar] += 1;
      crowdAll += c;
    }
    crowdAll /= double(mine.size());
    // The harmony and the rhythm, bar by bar: how many pitch classes sound together at each onset
    // (all parts but the drums: a triad 3, sevenths 4, the extended chords 5 and more), and the
    // drums' hits a beat.
    const size_t nBars = crowdSum.size();
    std::vector<double> pcSum(nBars, 0), pcN(nBars, 0), drumHits(nBars, 0);
    {
      int held[16][128] = {};
      int pcOn[12] = {};
      // (counted once a moment's notes are all down: a struck chord at its full size)
      double pendT = -1;
      int pendBar = -1;
      auto settle = [&]() {
        if (pendBar < 0) return;
        int n = 0;
        for (int k = 0; k < 12; ++k) n += pcOn[k] > 0;
        pcSum[pendBar] += n;
        pcN[pendBar] += 1;
        pendBar = -1;
      };
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        const bool noteOn = kind == 0x90 && e.b > 0, noteOff = kind == 0x80 || (kind == 0x90 && e.b == 0);
        if (!noteOn && !noteOff) continue;
        if (e.t > pendT + 0.03) settle();  // (within 30 ms: one chord, rolled or not)
        const int bar = int(beatAt(e.t) / 4);
        if (ech == 9) {
          if (noteOn && bar < int(nBars)) drumHits[bar] += 1;
          continue;
        }
        if (noteOff) {
          if (held[ech][e.a] > 0) --held[ech][e.a], --pcOn[e.a % 12];
          continue;
        }
        ++held[ech][e.a];
        ++pcOn[e.a % 12];
        if (bar < int(nBars) && pendBar < 0) pendT = e.t, pendBar = bar;
      }
      settle();
    }
    // Each bar's choice (a bar without the vibraphone keeps the last), then runs under four bars
    // merged into the one before. A shimmer: a solo piece, a solo passage in a slow song, a very
    // gentle part, or rich harmony with little rhythm under it; else the eighth notes.
    const bool soloPiece = crowdAll < 0.5;
    std::vector<int> shimmer(nBars, -1);
    int nRich = 0, nDriven = 0;
    for (size_t b = 0; b < nBars; ++b) {
      if (crowdN[b] == 0) continue;
      const double crowd = crowdSum[b] / crowdN[b];
      const bool rich = pcN[b] > 0 && pcSum[b] / pcN[b] >= 4.5, driven = drumHits[b] / 4 >= 1.0;
      nRich += rich;
      nDriven += driven;
      shimmer[b] = mood < 0.2 || soloPiece || (slow && crowd < 0.75) || (rich && !driven);
    }
    int last = -1;
    for (int& v : shimmer) last = v = v >= 0 ? v : last;
    for (int& v : shimmer) if (v < 0) v = shimmer.empty() ? 0 : shimmer.back();
    for (size_t b = 0; b < shimmer.size();) {
      size_t e = b;
      while (e < shimmer.size() && shimmer[e] == shimmer[b]) ++e;
      if (e - b < 4 && b > 0) std::fill(shimmer.begin() + long(b), shimmer.begin() + long(e), shimmer[b - 1]);
      b = e;
    }
    // The rates: the shimmer by the mood; the eighth notes by the tempo there (quarters past 5 Hz;
    // triplets or sixteenths under 0.7 Hz).
    const double shimmerHz = 0.7 + 0.6 * std::min(1.0, mood / 0.5);
    auto lockHz = [](double qlen, const char** name) {
      static const struct { double perQuarter; const char* name; } kValues[] = {
          {2, "the eighth notes"}, {1, "the quarter notes"}, {3, "the eighth triplets"}, {4, "the sixteenth notes"}};
      for (const auto& v : kValues)
        if (v.perQuarter / qlen >= 0.7 && v.perQuarter / qlen <= 5) {
          *name = v.name;
          return v.perQuarter / qlen;
        }
      *name = "near the eighth notes";
      return std::clamp(2 / qlen, 0.7, 5.0);
    };
    std::vector<ModalPlayer::MotorStep> plan;
    std::string said;
    int nShimmer = 0, nLock = 0;
    for (size_t b = 0; b < shimmer.size(); ++b) {
      const double t = b == 0 ? 0.0 : timeAt(4.0 * b);
      const char* name = "a slow shimmer";
      const double hz = shimmer[b] ? shimmerHz : lockHz(song.tempo.empty() ? 0.5 : song.tempo[tempoAt(t)].len, &name);
      (shimmer[b] ? nShimmer : nLock)++;
      if (!plan.empty() && std::fabs(plan.back().hz - hz) < 1e-6) continue;
      plan.push_back({t, hz, !shimmer[b]});
      if (said.size() < 300) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "%s%s %.2f Hz from bar %zu", said.empty() ? "" : "; ", shimmer[b] ? "shimmer" : name, hz, b + 1);
        said += buf;
      }
    }
    mp->setMotorPlan(plan);
    int withVib = 0;
    for (double n : crowdN) withVib += n > 0;
    std::fprintf(stderr, "    %s: the motor %s (%.0f bpm, %s, %.1f others around it%s; of its %d bars %d rich in harmony, %d driven by drums)\n",
                 p.inst->name, said.c_str(), bpm, mood < 0.4 ? "gentle" : mood < 0.7 ? "moderate" : "lively", crowdAll,
                 soloPiece ? ": a solo" : "", withVib, nRich, nDriven);
    (void)nShimmer, (void)nLock;
  }
  // An organ played by a plan: its notes by track, planned (src/organplan.h).
  for (auto& [id, p] : parts) {
    if (std::strcmp(p.inst->name, "organ-plan") != 0) continue;
    // (its lines: each channel's tracks on the organ, channel * 1000 + track)
    std::vector<OrganNote> notes;
    std::map<int, std::pair<int, uint64_t>> on;  // channel * 128 + key -> (line, tick)
    int progs[16] = {};
    // (each channel's expression, CC 11: the values it takes, how often it changes)
    int exprLo[16], exprHi[16], exprMoves[16] = {}, exprLast[16];
    bool organCh[16] = {};
    std::fill(std::begin(exprLo), std::end(exprLo), 128);
    std::fill(std::begin(exprHi), std::end(exprHi), -1);
    std::fill(std::begin(exprLast), std::end(exprLast), -1);
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) progs[ech] = e.a;
      if (ech == 9) continue;
      if (kind == 0xb0 && e.a == 11) {
        exprLo[ech] = std::min(exprLo[ech], int(e.b));
        exprHi[ech] = std::max(exprHi[ech], int(e.b));
        exprMoves[ech] += exprLast[ech] >= 0 && e.b != exprLast[ech];
        exprLast[ech] = e.b;
      }
      const Instrument* in = forProgram(progs[ech]);
      if (!in || std::strcmp(in->name, "organ-plan") != 0) continue;
      organCh[ech] = true;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {ech * 1000 + e.track, e.tick};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        notes.push_back({it->second.first, long(it->second.second), long(e.tick), e.a});
        on.erase(it);
      }
    }
    // A file that plays its organ's swell (research/church_organ.md §6.2: "CC11 ... open and close the swell
    // box"): its expression moving (changed twice or more, over 16 steps or more) on an organ channel; the
    // swell box then follows it, and the plan's openings give way. (A value set once is a mixer's level;
    // PJ_ORGAN_FILESWELL 0: the plan's swell always, a file's expression swallowed, as before 2026-12-04.)
    static const bool kFileSwell = knob("PJ_ORGAN_FILESWELL", 1) != 0;
    for (int c = 0; c < 16; ++c)
      if (kFileSwell && organCh[c] && exprMoves[c] >= 2 && exprHi[c] - exprLo[c] >= 16) p.organExpr.insert(c);
    std::vector<long> starts;
    std::vector<std::pair<long, double>> bpm;
    for (size_t i = 0; i < song.tempo.size(); ++i) {
      const long tk = long(std::lround(song.tempo[i].beat * song.div));
      if (i > 0) starts.push_back(tk);
      bpm.push_back({tk, 60 / song.tempo[i].len});
    }
    OrganCompany company = organCompany(song);
    company.stage = room ? room->name : "dry";
    // (its bar: the meter that holds the most of the piece, not the first one's alone: BWV 582's file opens with a
    // 1/4 upbeat bar, and the plan's 8-bar phrases were 8 quarters; an opening bar shorter than the next meter's,
    // written as its own, is the upbeat, its ticks passed on)
    long planBar = song.barTicks ? song.barTicks : 4L * song.div, upbeat = 0;
    {
      std::vector<std::pair<uint64_t, long>> mt = song.meters;
      std::sort(mt.begin(), mt.end());
      uint64_t endTick = 0;
      for (const Event& e : song.ev) endTick = std::max(endTick, e.tick);
      std::map<long, uint64_t> held;  // (a bar's ticks -> the ticks it holds)
      for (size_t i = 0; i < mt.size(); ++i) {
        const uint64_t to = i + 1 < mt.size() ? mt[i + 1].first : endTick;
        if (to > mt[i].first) held[mt[i].second] += to - mt[i].first;
      }
      uint64_t most = 0;
      for (auto& [len, n] : held)
        if (n > most) most = n, planBar = len;
      if (mt.size() > 1 && mt[0].first == 0 && mt[1].first == uint64_t(mt[0].second) && mt[1].second > mt[0].second) upbeat = mt[0].second;
    }
    p.plan.reset(new OrganPlan(planOrgan(notes, song.div, planBar, starts, bpm, &company, upbeat)));
    // The tremulants' speed by the beat (PJ_TREM_SYNC; 0: their own rate always). An organist with a
    // tremulant's speed knob sets it once for the piece: to the subdivision of the beat (eighths, triplet
    // eighths, sixteenths, sextuplets) nearest the motor's own rate, if one lies within PJ_TREM_SYNCTOL
    // (10 %) of it, else the motor's own. The rate only: the motor's phase stays free (its vent fills and
    // empties by the wind, a sagging chord slowing it), so it drifts against the beat as a real one does.
    // Set again only at a real change of tempo: the tempo smoothed over 8 s, a new rate taken when it
    // holds for PJ_TREM_SYNCHOLD (8 s) and differs by over 2 % (a ritardando or rubato leaves it).
    // PJ_TREM_SYNCLOAD (1.017): the motor's rate asked for over the rate wanted (under a hymn's
    // chords it ran 1.6-1.8 % slower than asked: 5.90 Hz for 6.00, 5.25 for 5.33, 4.92 for 5.00). A
    // change needs its 8 s before the piece ends: the closing ritardando keeps the rate it has.
    static const bool kTremSync = knob("PJ_TREM_SYNC", 1) > 0;
    bool tremDrawn = std::getenv("PJ_ORGAN_TREM") != nullptr;  // (only where a tremulant is drawn: by the plan or PJ_ORGAN_TREM)
    for (const OrganPlanChange& c : p.plan->changes) tremDrawn |= c.registration.find("trem") != std::string::npos;
    if (kTremSync && tremDrawn && !notes.empty() && !song.tempo.empty()) {
      static const double kNat = knob("PJ_TREM_RATE", 5.5), kTol = knob("PJ_TREM_SYNCTOL", 0.10),
                          kLoad = knob("PJ_TREM_SYNCLOAD", 1.017), kHold = knob("PJ_TREM_SYNCHOLD", 8.0);
      const auto& tm = song.tempo;
      auto kAtSec = [&](double t) {
        size_t k = std::upper_bound(tm.begin(), tm.end(), t, [](double x, const auto& q) { return x < q.t; }) - tm.begin();
        return k > 0 ? k - 1 : 0;
      };
      auto secAtBeat = [&](double b) {
        size_t k = std::upper_bound(tm.begin(), tm.end(), b, [](double x, const auto& q) { return x < q.beat; }) - tm.begin();
        k = k > 0 ? k - 1 : 0;
        return tm[k].t + (b - tm[k].beat) * tm[k].len;
      };
      auto tickAtSec = [&](double t) {
        const auto& q = tm[kAtSec(t)];
        return long(std::lround((q.beat + (t - q.t) / q.len) * song.div));
      };
      double T = 0;
      for (const auto& n : notes) T = std::max(T, secAtBeat(double(n.off) / song.div));
      // (the tempo at t: the time-weighted median over t +- 4 s, in 0.1 s samples)
      auto bpmNear = [&](double t) {
        double v[81];
        int m = 0;
        for (double u = std::max(0.0, t - 4); u <= std::min(T, t + 4) + 1e-9 && m < 81; u += 0.1) v[m++] = 60 / tm[kAtSec(u)].len;
        std::nth_element(v, v + m / 2, v + m);
        return v[m / 2];
      };
      static const int kSubs[] = {2, 3, 4, 6};
      // (the rate wanted at a tempo by a motor of its own rate nat, and its subdivision; 0: its own)
      auto choose = [&](double b, double nat, int* sub) {
        double best = 0, err = 1e9;
        for (int n : kSubs) {
          const double hz = b / 60 * n, e = std::fabs(std::log(hz / nat));
          if (e < err) err = e, best = hz, *sub = n;
        }
        if (err > std::log(1 + kTol)) { *sub = 0; return 0.0; }
        return best;
      };
      auto same = [](double a, double b) { return a == b || (a > 0 && b > 0 && std::fabs(a / b - 1) <= 0.02); };
      const double natSw = kNat, natPos = kNat * 1.05;
      auto at = [&](double t, int* subSw, double* b) {
        *b = bpmNear(t);
        int sp;
        const double sw = choose(*b, natSw, subSw), pos = choose(*b, natPos, &sp);
        return std::pair<double, double>(sw, pos);
      };
      auto say = [&](double t, std::pair<double, double> r, int sub, double b) {
        static const char* kName[7] = {"", "", "eighths", "triplet eighths", "sixteenths", "", "sextuplets"};
        char from[32] = "";
        if (t > 0) std::snprintf(from, sizeof from, " from %.1f s", t);
        if (r.first > 0)
          std::fprintf(stderr, "    the tremulants%s by the beat: %.2f Hz, %s at %.0f bpm (the Positiv's %.2f Hz)\n",
                       from, r.first, kName[sub], b, r.second > 0 ? r.second : natPos);
        else
          std::fprintf(stderr, "    the tremulants%s at their own rate (%.0f bpm: no subdivision within %.0f %% of %.2f Hz)\n",
                       from, b, kTol * 100, natSw);
      };
      int sub = 0;
      double b;
      auto cur = at(0, &sub, &b);
      p.trem.push_back({0, cur.first * kLoad, cur.second * kLoad});
      say(0, cur, sub, b);
      int said = 0;
      for (double t = 0.25; t + kHold <= T; t += 0.25) {
        auto c = at(t, &sub, &b);
        if (same(c.first, cur.first) && same(c.second, cur.second)) continue;
        bool holds = true;
        for (double u = t; u <= t + kHold && holds; u += 0.25) {
          int s2;
          double b2;
          auto d = at(u, &s2, &b2);
          holds = same(d.first, c.first) && same(d.second, c.second);
        }
        if (!holds) continue;
        cur = c;
        p.trem.push_back({tickAtSec(t), c.first * kLoad, c.second * kLoad});
        if (++said <= 6) say(t, c, sub, b);
      }
    }
    {
      int stops, ranks, pipes;
      organSize(stops, ranks, pipes);
      std::fprintf(stderr, "  the organ (%s, a' = %.1f Hz; tuning: %s): %d stops, %d ranks, %d pipes\n",
                   organDispositionName(), concertPitch(), organTuningName(), stops, ranks, pipes);
    }
    std::string sum = p.plan->summary;
    for (size_t at = 0; (at = sum.find('\n', at)) != std::string::npos && at + 1 < sum.size(); at += 5) sum.insert(at + 1, "    ");
    std::fprintf(stderr, "    %s", sum.c_str());
    for (int c : p.organExpr) std::fprintf(stderr, "    the swell box follows the file's expression (CC 11, channel %d)\n", c + 1);
    bool pedal = false;
    for (const OrganPlanChange& c : p.plan->changes)
      for (auto& [t, d] : c.manuals) pedal |= d == 3;
    if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) op->setAutoPedal(!pedal);
    // The articulation: the organ has no touch dynamics, so the notes'
    // lengths are its expression. In the Baroque styles (toucher ordinaire)
    // every note a little detached (a manual's ~12 %, 25 .. 90 ms; the pedal's
    // a quarter, 60 .. 180 ms: its low notes clearing in the church), more
    // before a strong beat (the silence before it: an agogic accent); in the
    // romantic ones (legato absolu) held. A note struck again at once (the
    // same key: its pipe would only sound on) halved in the Baroque, a short
    // break in the romantic, so that the repeat is heard.
    // Trills played alive: a line alternating two keys a step apart (8 notes
    // or more, each under 180 ms) in a perfectly even rhythm (its onsets within
    // 3 ms of even: a quantized file) has its time warped within its span:
    // relaxed at its start (the repercussions ~25 % slower), quickening to its
    // end (~25 % faster), its start and its end kept (PJ_ORGAN_TRILL, 0.25).
    {
      static const double kTrill = std::getenv("PJ_ORGAN_TRILL") ? std::atof(std::getenv("PJ_ORGAN_TRILL")) : 0.25;
      int progs3[16] = {};
      std::map<int, std::vector<std::pair<size_t, size_t>>> lineNotes;  // line -> (note-on, note-off) indices
      std::map<int, size_t> open3;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs3[ech] = e.a;
        const Instrument* in = ech == 9 ? nullptr : forProgram(progs3[ech]);
        if (!in || std::strcmp(in->name, "organ-plan") != 0) continue;
        const int k = (ech * 1000 + e.track) * 128 + e.a;
        if (kind == 0x90 && e.b > 0) {
          open3[k] = i;
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = open3.find(k);
          if (it == open3.end()) continue;
          lineNotes[ech * 1000 + e.track].push_back({it->second, i});
          open3.erase(it);
        }
      }
      int trills = 0, trillsFound = 0;
      for (auto& [line, ns] : lineNotes) {
        std::sort(ns.begin(), ns.end(), [&](auto& x, auto& y) { return song.ev[x.first].t < song.ev[y.first].t; });
        size_t a = 0;
        while (a + 8 <= ns.size()) {
          auto key = [&](size_t q) { return int(song.ev[ns[q].first].a); };
          auto at = [&](size_t q) { return song.ev[ns[q].first].t; };
          const int k0 = key(a), k1 = a + 1 < ns.size() ? key(a + 1) : -1;
          const double ioi = a + 1 < ns.size() ? at(a + 1) - at(a) : 1;
          // (a trill: the two keys alternating, each step under 180 ms and
          // within 30 % of the first; even within 3 ms throughout: quantized)
          size_t b = a + 1;
          bool even = true;
          if (std::abs(k1 - k0) >= 1 && std::abs(k1 - k0) <= 2 && ioi > 0.02 && ioi < 0.18)
            while (b < ns.size() && key(b) == ((b - a) % 2 ? k1 : k0) && std::fabs(at(b) - at(b - 1) - ioi) < 0.3 * ioi) {
              even = even && std::fabs(at(b) - at(b - 1) - ioi) < 0.003;
              ++b;
            }
          if (b - a >= 8) {
            for (size_t q = a; q < b; ++q) song.ev[ns[q].first].trill = true;
            ++trillsFound;
          }
          if (kTrill > 0 && b - a >= 8 && even) {
            const double t0 = at(a), t1 = song.ev[ns[b - 1].second].t, D = t1 - t0;
            auto warp = [&](double t) {
              const double u = std::clamp((t - t0) / D, 0.0, 1.0);
              return t0 + D * ((1 + kTrill) * u - kTrill * u * u);  // (its rate from 1 - kTrill .. 1 + kTrill)
            };
            for (size_t q = a; q < b; ++q) {
              song.ev[ns[q].first].t = warp(song.ev[ns[q].first].t);
              song.ev[ns[q].second].t = warp(song.ev[ns[q].second].t);
            }
            ++trills;
            a = b;
          } else if (b - a >= 8) {
            a = b;
          } else {
            ++a;
          }
        }
      }
      if (trills) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      if (trillsFound)
        std::fprintf(stderr, "    (%d trills, legato; %d of them quantized, played alive: relaxed at their start, quickening)\n",
                     trillsFound, trills);
    }
    std::set<int> pedalLines;
    for (const OrganPlanChange& c : p.plan->changes)
      for (auto& [t, d] : c.manuals)
        if (d == 3) pedalLines.insert(t);
    {
      const long bar = song.barTicks ? song.barTicks : 4L * song.div;
      std::map<int, size_t> onAt;  // channel * 128 + key -> the note-on's index
      std::map<int, std::vector<double>> starts;  // channel * 128 + key -> its note-ons' times
      std::map<int, std::vector<double>> lineStarts;  // line -> its note-ons' times (a phrase's end: a rest after it)
      std::map<int, std::vector<long>> lineTicks;     // ... and their ticks
      std::set<int> hwLines;  // (the lines on the Hauptwerk: the melody's)
      for (const OrganPlanChange& c : p.plan->changes)
        for (auto& [t, d] : c.manuals)
          if (d == 0) hwLines.insert(t);
      int progs2[16] = {};
      auto onOrgan = [&](int ech) {
        if (ech == 9) return false;
        const Instrument* in = forProgram(progs2[ech]);
        return in && std::strcmp(in->name, "organ-plan") == 0;
      };
      // (a deep note sounding alone, G2 or under, as written, right after the other parts: the end of an
      // intro, of a verse, of the piece, the Toccata's low D under its opening run; the organist holds it a
      // little longer and lets the church ring before going on (the owner, 2026-12-17: "it is customary to
      // elongate it a bit and make a short pause before continuing"). Its lone stretch: from the other
      // parts' last release (another track or channel sounding up to 1.5 s before it: the Toccata's run ends 0.75 s
      // before its low D) to the next entry or
      // its own end, 0.8 s or more (not a pedal solo's own notes, the Passacaglia's theme). That stretch
      // longer by PJ_ORGAN_LONE_HOLD (0.15) of it, 0.15 .. 0.6 s, and the next entry PJ_ORGAN_LONE_PAUSE
      // (0.3) s later still: ended there, the note's release held and a silence; going on under the next
      // entry, the note sounding on alone. 0, 0: as before.)
      {
        static const double kHold = knob("PJ_ORGAN_LONE_HOLD", 0.15), kPause = knob("PJ_ORGAN_LONE_PAUSE", 0.3);
        struct N { double on, off; int key, ch, track, rawCh; size_t offIdx; };
        std::vector<N> ns;
        std::map<int, size_t> open;
        int pg[16] = {};
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int ech = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) pg[ech] = e.a;
          if (ech == 9) continue;
          if (kind == 0x90 && e.b > 0) {
            open[ech * 128 + e.a] = ns.size();
            const Instrument* in = forProgram(pg[ech]);
            ns.push_back({e.t, -1, e.a, (in && std::strcmp(in->name, "organ-plan") == 0) ? ech : -1, e.track, ech, 0});
          } else if (kind == 0x80 || kind == 0x90) {
            auto it = open.find(ech * 128 + e.a);
            if (it == open.end()) continue;
            ns[it->second].off = e.t, ns[it->second].offIdx = i;
            open.erase(it);
          }
        }
        struct Lone { double from, to; size_t k; };
        std::vector<Lone> lone;
        if (kHold > 0 || kPause > 0)
          for (size_t k = 0; k < ns.size(); ++k) {
            const N& n = ns[k];
            if (n.ch < 0 || n.off < 0 || n.key > 43 || n.off - n.on < 0.8) continue;
            double from = n.on, to = n.off;
            bool other = false;
            for (size_t q = 0; q < ns.size(); ++q) {
              const N& o = ns[q];
              if (q == k || o.off < 0 || o.on >= n.off - 0.05 || o.off <= n.on - 1.5) continue;
              if (o.on <= n.on + 0.05) {  // (sounding as it began, or just before: its release)
                from = std::max(from, std::min(o.off, n.off));
                other |= o.track != n.track || o.rawCh != n.rawCh;
              } else {
                to = std::min(to, o.on);  // (the next entry)
              }
            }
            if (std::getenv("PJ_ORGAN_LONE_TRACE"))
              std::fprintf(stderr, "    (deep note %d at %.2f-%.2f s: alone %.2f-%.2f, after another part %d)\n", n.key, n.on, n.off, from, to, int(other));
            if (other && to - from >= 0.8) lone.push_back({from, to, k});
          }
        for (size_t r = lone.size(); r-- > 0;) {  // (the last first: each one's later time moves the ones after it)
          const Lone& L = lone[r];
          const N& n = ns[L.k];
          const double hold = std::clamp(kHold * (L.to - L.from), 0.15, 0.6) * (kHold > 0), after = hold + kPause;
          const bool ends = L.to >= n.off - 1e-6;
          for (size_t i = 0; i < song.ev.size(); ++i)
            if (ends && i == n.offIdx) song.ev[i].t += hold;
            else if (song.ev[i].t >= L.to - 1e-6) song.ev[i].t += after;
        }
        if (!lone.empty()) {
          std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
          std::fprintf(stderr, "    (%zu deep notes sounding alone after the other parts, held on and a pause after them, the church ringing)\n", lone.size());
        }
      }
      std::vector<double> allStarts;  // (every organ note-on's time: the harmony moving over a pedal point)
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs2[ech] = e.a;
        if (kind == 0x90 && e.b > 0 && onOrgan(ech)) {
          allStarts.push_back(e.t);
          starts[ech * 128 + e.a].push_back(e.t);
          lineStarts[ech * 1000 + e.track].push_back(e.t);
          lineTicks[ech * 1000 + e.track].push_back(e.tick);
        }
      }
      std::fill(progs2, progs2 + 16, 0);
      std::sort(allStarts.begin(), allStarts.end());
      std::vector<std::pair<uint64_t, long>> meterList = song.meters;  // (a bar's ticks where the note is: the
      std::sort(meterList.begin(), meterList.end());                   // Passacaglia's file opens with a 1/4 bar)
      auto barAt = [&](uint64_t tick) {
        long b = bar;
        for (const auto& [t, len] : meterList)
          if (t <= tick) b = len;
          else break;
        return b;
      };
      int shortened = 0, repeats = 0, softened = 0, phraseEnds = 0, led = 0, breaths = 0, pedalPoints = 0, pedalHeld = 0;
      std::map<int, double> lastOff;  // (channel * 128 + key: its last note's release, articulated)
      int held = 0;                   // (organ notes held now, as written)
      double lastAnyOff = -1;         // (the last release, as written)
      std::set<size_t> fromSilence;   // (note-ons into a silent church: half the bass's lead)
      const bool baroque = p.plan->pedalDetached;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        Event& e = song.ev[i];
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs2[ech] = e.a;
        if (!onOrgan(ech)) continue;
        if (kind == 0x90 && e.b > 0) {
          onAt[ech * 128 + e.a] = i;
          // (from silence: nothing held, nothing released within 1.5 s)
          if (held == 0 && (lastAnyOff < 0 || e.t - lastAnyOff > 1.5)) fromSilence.insert(i);
          ++held;
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = onAt.find(ech * 128 + e.a);
          if (it == onAt.end()) continue;
          held = std::max(0, held - 1);
          lastAnyOff = std::max(lastAnyOff, e.t);
          const double on = song.ev[it->second].t, dur = e.t - on;
          const bool pedalNote = pedalLines.count(ech * 1000 + e.track) > 0;
          if (song.ev[it->second].trill) {  // (a trill's notes legato: unshortened)
            lastOff[ech * 128 + e.a] = e.t;
            onAt.erase(it);
            continue;
          }
          // (a long high note played with a softer finger: from G4 to C6, held
          // from 0.5 s to 2 s; its pallet slower, its attack gentler)
          // (the bass played ahead: its big pipes speak slowly, ~75 ms at middle
          // C, ~ (262 / f)^0.6 longer below, to ~200 ms at 16' C; an organist
          // anticipates part of it, the pedal half the difference, a manual's
          // bass less, at most 60 ms: PJ_PLAY_BASS_LEAD scales it)
          double speech = 0, ledBy = 0;  // (its pipes' speech, s; how far it was played ahead)
          {
            static const double kLead = std::getenv("PJ_PLAY_BASS_LEAD") ? std::atof(std::getenv("PJ_PLAY_BASS_LEAD")) : 1.0;
            const double f = 440 * std::exp2((e.a - 69) / 12.0) * (pedalNote ? 0.5 : 1.0);  // (its sounding pitch: the pedal's 16')
            speech = 0.075 * fastPow(262 / f, 0.6);
            // (into silence half of it: no pulse to keep ahead of, nothing to sound with)
            const double lead = std::min(0.06, kLead * (pedalNote ? 0.5 : 0.3) * std::max(0.0, speech - 0.075)) *
                                (fromSilence.count(it->second) ? 0.5 : 1.0);
            // (never ahead of the same key's last release: its late note-off
            // would end this note)
            const auto lo = lastOff.find(ech * 128 + e.a);
            const double room = lo == lastOff.end() ? lead : std::max(0.0, on - lo->second - 0.005);
            if (std::min(lead, room) > 0.002) {
              song.ev[it->second].t = std::max(0.0, on - std::min(lead, room));
              ledBy = on - song.ev[it->second].t;
              ++led;
            }
          }
          // (a phrase's end: a rest of 250 ms or more after it in its line. Not the line's last
          // note, the piece's end, nor one before a new part (a section of the plan begins between
          // it and its line's next note): those are held to their length)
          bool phraseEnd = false, lineEnd = false, restAfter = false;
          {
            const int ln = ech * 1000 + e.track;
            const auto& ls = lineStarts[ln];
            const auto nl = std::upper_bound(ls.begin(), ls.end(), on + 1e-6);
            lineEnd = nl == ls.end();
            restAfter = !lineEnd && *nl - e.t >= 0.25;
            if (restAfter) {
              const long onTick = song.ev[it->second].tick, nextTick = lineTicks[ln][nl - ls.begin()];
              const auto& ps = p.plan->partStarts;
              const auto pb = std::upper_bound(ps.begin(), ps.end(), onTick);
              phraseEnd = pb == ps.end() || *pb > nextTick;
            }
          }
          if (!pedalNote) {
            float touch = float(std::clamp((e.a - 67) / 17.0, 0.0, 1.0) * std::clamp((dur - 0.5) / 1.5, 0.0, 1.0));
            // (a phrase's last note, a rest of 250 ms or more after it in its
            // line, or the line's last: softer too, the melody's on the
            // Hauptwerk the most)
            if (lineEnd || restAfter) {
              touch = std::max(touch, hwLines.count(ech * 1000 + e.track) ? 0.6f : 0.35f);
              ++phraseEnds;
            }
            song.ev[it->second].touch = touch;
            softened += touch > 0.2;
          }
          // (the next strong beat: a bar's start, or its middle in an even metre)
          // (counted in the meter in force there, from the bar where it began: a file opening with a 1/4
          // bar, the Passacaglia's, made every beat strong)
          bool strong;
          {
            uint64_t t0 = 0;
            long b = bar;
            for (const auto& [t, len] : meterList)
              if (t <= e.tick) t0 = t, b = len;
              else break;
            const uint64_t at = e.tick - t0;
            strong = at % b == 0 || (b % (2 * song.div) == 0 && at % (b / 2) == 0);
          }
          double gap = !baroque ? (pedalNote ? 0.03 : 0.0)
                       : (pedalNote ? std::clamp(0.25 * dur, 0.06, 0.18) : std::clamp(0.12 * dur, 0.025, 0.09)) * (strong ? 1.6 : 1.0);
          // (the same key again at once: its pipe would only sound on)
          const auto& st = starts[ech * 128 + e.a];
          const auto nx = std::upper_bound(st.begin(), st.end(), on + 1e-6);
          if (nx != st.end() && *nx - e.t < 0.03) {
            gap = std::max(gap, baroque ? 0.5 * dur : std::min(0.5 * dur, 0.06));
            ++repeats;
          }
          // (a phrase's end lifted early, the organist's breath before the next phrase: 80 .. 250 ms
          // (the romantic's legato a little less), so the church hears the line close, and a
          // phrase's last note never loses over 17 % of its length; PJ_ORGAN_BREATH scales it)
          if (phraseEnd) {
            static const double kBreath = std::getenv("PJ_ORGAN_BREATH") ? std::atof(std::getenv("PJ_ORGAN_BREATH")) : 1.0;
            const double b = kBreath * std::clamp(0.2 * dur, 0.08, 0.25) * (baroque ? 1.0 : 0.7);
            if (b > gap) {
              gap = b;
              ++breaths;
            }
          }
          gap = std::min(gap, (phraseEnd || lineEnd || restAfter ? 0.17 : 0.6) * dur);
          // (a pedal point, an Orgelpunkt: a deep note (G2 or under, or the pedal's) held two bars or more, or
          // 3 s, while the harmony moves over it, other notes struck at 3 or more moments in it (not a
          // Passacaglia theme's bar-long notes, nor a bass walking down in whole bars: those keep their detached
          // articulation); held to its written end,
          // not detached nor lifted for a breath (the owner, 2026-12-17: "if the low pedal sound is
          // 'orgelpunkt' then it shouldn't be stopped before its time"). Only a repeat of its key at once
          // keeps the release its pipe needs to speak again. PJ_ORGAN_PEDAL_POINT 0: as before.)
          {
            static const bool kPoint = knob("PJ_ORGAN_PEDAL_POINT", 1) > 0;
            if (kPoint && gap > 0 && (pedalNote || e.a <= 43) &&
                (e.tick - song.ev[it->second].tick >= 2 * barAt(song.ev[it->second].tick) || dur >= 3.0)) {
              int moments = 0;
              double last = -1;
              for (auto q = std::upper_bound(allStarts.begin(), allStarts.end(), on + 0.05);
                   q != allStarts.end() && *q < e.t - 0.05; ++q)
                if (*q - last > 0.05) ++moments, last = *q;
              if (moments >= 3) {
                if (std::getenv("PJ_ORGAN_POINT_TRACE"))
                  std::fprintf(stderr, "    (pedal point %d at %.2f-%.2f s, %d moments over it: %.2f s not cut)\n", e.a, on, e.t, moments, gap);
                gap = (nx != st.end() && *nx - e.t < 0.03) ? std::min(gap, 0.03) : 0.0;
                ++pedalPoints;
              }
            }
          }
          // (a pedal note sounds at least its big pipes' speech and 0.1 s more, or, written shorter,
          // all but 25 ms: a 16' Principal's fundamental takes ~0.2 s to reach -6 dB, so a fast line
          // detached by a quarter would speak or not by a few ms, its notes struck cold nearly
          // without their fundamental, those struck again while their pipe still rang with it: the
          // organist detaches the pedal less in quick passages. Not for a repeated note.)
          if (pedalNote && baroque && !(nx != st.end() && *nx - e.t < 0.03)) {
            const double need = std::min(dur + ledBy - 0.025, speech + 0.1);
            gap = std::max(0.0, std::min(gap, dur + ledBy - need));
          }
          // (a pedal note is held to its written end unless its next note is the same key again at once: then
          // only the release its pipe needs to speak again. Not detached, nor lifted for a phrase's breath (the
          // owner, 2026-12-17: "the bass notes from pedal should not be shortened when the next note is not the
          // same note again"). PJ_ORGAN_PEDAL_LEGATO 0: as before, the Baroque pedal detached by a quarter.)
          {
            static const bool kPedalLegato = knob("PJ_ORGAN_PEDAL_LEGATO", 1) > 0;
            if (kPedalLegato && pedalNote && !(nx != st.end() && *nx - e.t < 0.03)) {
              pedalHeld += gap > 0;
              gap = 0;
            }
          }
          if (gap > 0) {
            e.t -= gap;
            ++shortened;
          }
          lastOff[ech * 128 + e.a] = e.t;
          onAt.erase(it);
        }
      }
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      if (pedalHeld) std::fprintf(stderr, "    (%d pedal notes held to their written end: not the same key next)\n", pedalHeld);
      if (pedalPoints) std::fprintf(stderr, "    (%d pedal points, the harmony moving over a held deep note: held to their written end)\n", pedalPoints);
      std::fprintf(stderr, "    (%s: %d notes shortened, %d of them repeated notes, %d phrase ends lifted early; %d notes with a softer finger, %d of them phrase ends; %d bass notes played ahead)\n",
                   baroque ? "toucher ordinaire, the Baroque's articulate legato on the manuals"
                           : "legato absolu, the romantic's: held", shortened, repeats, breaths, softened, phraseEnds, led);
    }
  }
  if (skipped) std::fprintf(stderr, "  (%d drum notes on keys with nothing built: silent)\n", skipped);
  if (unbuilt) std::fprintf(stderr, "  (%d notes on programs with nothing near built: silent)\n", unbuilt);
  // Compensate players with a fixed gesture-gathering window (e.g. jazz-guitar's 8 ms gather_,
  // OrchestraReview Guitars p.2150; PJ_JAZZ_LEAD=1; 0: leave 8 ms late as before).
  if (knob("PJ_JAZZ_LEAD", 1) > 0) {
    bool shifted = false;
    int pr[16] = {};
    for (Event& e : song.ev) {
      const int kind = e.status & 0xf0, ch = e.status & 15;
      if (kind == 0xc0) { pr[ch] = e.a; continue; }
      if (ch == 9 || (kind != 0x80 && kind != 0x90)) continue;
      const auto it = parts.find(ch * 128 + pr[ch]);
      if (it == parts.end() || !it->second.ens || it->second.ens->size() == 0) continue;
      const double lat = it->second.ens->player(0).latency();
      if (lat > 0) {
        const double nt = std::max(0.0, e.t - lat);
        e.ahead += e.t - nt;
        e.t = nt;
        shifted = true;
      }
    }
    if (shifted) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
  }
}

}  // namespace playsong
}  // namespace pajupilli
