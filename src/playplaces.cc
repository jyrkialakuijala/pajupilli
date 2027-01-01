// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the Tonewheel's plan; where the parts stand
// and how they move in the room; what each player is told.
#include "playsong.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "banjoplan.h"
#include "barsinst.h"
#include "bassinst.h"
#include "bellmoves.h"
#include "director.h"
#include "drumkit.h"
#include "drummoves.h"
#include "ebass.h"
#include "guitarinst.h"
#include "harmonica.h"
#include "harpinst.h"
#include "heard.h"
#include "hornplayer.h"
#include "instrument.h"
#include "jazzguitar.h"
#include "knob.h"
#include "knobride.h"
#include "lead.h"
#include "leadecho.h"
#include "modalinst.h"
#include "movers.h"
#include "performer.h"
#include "pianoinst.h"
#include "rng.h"
#include "songclock.h"
#include "tonewheel.h"
#include "tonewheelplan.h"

namespace pajupilli {
namespace playsong {

void placeParts(PlaySong& play) {
  auto& song = play.song;
  auto& parts = play.parts;
  auto& dir = play.dir;
  auto& riffHits = play.riffHits;
  auto& riffHeard = play.riffHeard;
  auto& bluegrass = play.bluegrass;
  auto& guitarTunings = play.guitarTunings;
  auto& riffPlans = play.riffPlans;
  auto& guitarPlaces = play.guitarPlaces;
  auto& jazzPlans = play.jazzPlans;
  auto& banjoSlurs = play.banjoSlurs;
  auto& bassOrns = play.bassOrns;
  auto& bluesRead = play.bluesRead;
  auto& handPlans = play.handPlans;
  const std::string& path = play.path;
  const auto kitProg = [&](int program) { return play.kitProg(program); };
  const auto kitOf = [&](int program) { return play.kitOf(program); };
  auto tuningOf = [&](int id) { auto it = guitarTunings.find(id); return it == guitarTunings.end() ? GuitarTuning() : it->second; };
  const bool plainPicking = bluegrass && knob("PJ_GUITAR_BLUEGRASS", 1) > 0;
  // A Tonewheel: its notes by track, its pedals and manuals and drawbars planned (src/tonewheelplan.h).
  for (auto& [id, p] : parts) {
    if (std::strcmp(p.inst->family, "tonewheel") != 0 || id / 128 == 9) continue;
    std::vector<TonewheelNote> notes;
    std::map<int, std::pair<uint64_t, int>> on;  // channel * 128 + key -> (tick, velocity)
    int progs[16] = {}, cc11[16];
    std::fill(cc11, cc11 + 16, 127);
    std::map<int, int> onExpr;  // channel * 128 + key -> its channel's expression then
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) progs[ech] = e.a;
      if (kind == 0xb0 && e.a == 11) cc11[ech] = e.b;
      if (ech == 9 || !isTonewheel(forProgram(progs[ech]))) continue;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {e.tick, e.b};
        onExpr[ech * 128 + e.a] = cc11[ech];
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        // (an instrument routing to one division: tonewheel-upper-manual, -lower-manual, -pedal)
        const std::string nm = forProgram(progs[ech])->name;
        const int forced = nm == "tonewheel-upper-manual" ? TonewheelModel::kUpper : nm == "tonewheel-lower-manual" ? TonewheelModel::kLower
                         : nm == "tonewheel-pedal" ? TonewheelModel::kPedal : -1;
        notes.push_back({ech * 1000 + e.track, long(it->second.first), long(e.tick), e.a, it->second.second, ech, onExpr[ech * 128 + e.a], forced});
        on.erase(it);
      }
    }
    // Does the file set the Rotary itself (the mod wheel, CC82)? Its sustain pedal holds the notes, as General MIDI's
    // does: until 2026-12-20 it was the Rotary's switch, any of it stopped the plan's, and what the file held by the
    // pedal stopped with the keys. (PJ_TONEWHEEL_PEDALHOLD=0: so)
    static const bool kPedalHolds = knob("PJ_TONEWHEEL_PEDALHOLD", 1) > 0;
    bool fileRotary = false, fileExpr = false;
    {
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ech] = e.a;
        if (kind == 0xb0 && ech != 9 && isTonewheel(forProgram(pg[ech])) && (e.a == 82 || ((e.a == 1 || (e.a == 64 && !kPedalHolds)) && fileTonewheel(pg[ech]))))
          fileRotary = true;
        if (kind == 0xb0 && ech != 9 && isTonewheel(forProgram(pg[ech])) && e.a == 11) fileExpr = true;
      }
    }
    for (const TonewheelNote& n : notes) ++p.tonewheelChans[n.ch];
    const double bpm = song.tempo.empty() ? 120 : 60 / song.tempo[0].len;
    auto secondsAt = [&song](long tick) {
      const double b = double(tick) / song.div;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    std::vector<std::pair<long, long>> meters;  // (none in the file: the bar it was found to have, or 4/4)
    for (const auto& [t, len] : song.meters) meters.push_back({long(t), len});
    if (meters.empty() && song.barTicks > 0) meters.push_back({0, long(song.barTicks)});
    p.hplan.reset(new TonewheelPlan(planTonewheel(notes, song.div, bpm, p.inst->name, fileRotary, fileExpr, secondsAt, meters)));
    for (const TonewheelPlan::Extra& x : p.hplan->extra) {
      p.hx.push_back({x.on, 1, x.pitch, x.vel, x.div});
      p.hx.push_back({x.off, 0, x.pitch, 0, x.div});
    }
    std::sort(p.hx.begin(), p.hx.end());  // (at one tick, a release before a press)
    std::string sum = p.hplan->summary;
    for (size_t at = 0; (at = sum.find('\n', at)) != std::string::npos && at + 1 < sum.size(); at += 5) sum.insert(at + 1, "    ");
    std::fprintf(stderr, "    %s", sum.c_str());
    if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) {
      hp->setRegistration(p.hplan->reg);
      hp->setPedalHolds(kPedalHolds);
      hp->setRotaryExternal();  // (the file's controls or the plan: the player does not ride it)
    }
  }
  // A piano among an orchestra is not miked: it is heard through the hall, as the players around
  // it are. An orchestra here: bowed strings with at least two kinds of wind or brass, and next to
  // no drum kit (a band with a string pad keeps its close-miked piano). PJ_PIANO_HALL: 0 never,
  // 1 always.
  {
    const double hall = knob("PJ_PIANO_HALL", -1);
    int prog[16] = {};
    size_t notes = 0, kit = 0, bowed = 0;
    std::set<int> blown;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind != 0x90 || e.b == 0) continue;
      ++notes;
      if (ch == 9) { ++kit; continue; }
      const int g = prog[ch];
      if ((g >= 40 && g <= 45) || (g >= 48 && g <= 49)) ++bowed;
      if ((g >= 56 && g <= 61) || (g >= 64 && g <= 75)) blown.insert(g);
    }
    const bool orchestra = bowed > 0 && blown.size() >= 2 && kit * 10 < notes;
    if (hall > 0 || (hall < 0 && orchestra))
      for (auto& [id, p] : parts)
        for (int q = 0; q < p.ens->size(); ++q)
          if (auto* pm = dynamic_cast<PianoModel*>(&p.ens->model(q))) pm->concertHall(true);
    // (the plan says how each piano is heard: what feeds the room, and what the audience's
    // microphones then take of it, as energy)
    const bool wanted = hall > 0 || (hall < 0 && orchestra);
    for (auto& [id, p] : parts) {
      if (p.ens->size() < 1) continue;
      const auto* pm = dynamic_cast<PianoModel*>(&p.ens->model(0));
      if (!pm) continue;
      const int board = int(std::lround(100 * pm->boardShare()));
      const char* why = !pm->inConcertHall() && board ? "-piano_close"
                        : board ? (hall > 0 ? "PJ_PIANO_HALL=1" : "with an orchestra")
                        : wanted ? "this piano has no board regions to send"
                        : hall == 0 ? "PJ_PIANO_HALL=0" : "no orchestra";
      if (std::strcmp(p.inst->name, "grand-piano") == 0) std::fprintf(stderr, "  piano   %2d: tuning: %s\n", id / 128 + 1, pianoTuningName());
      std::fprintf(stderr, "  piano   %2d: %s: close mics %d %%, board into the room %d %%, hammers' direct sound %d %% (%s)", id / 128 + 1, p.inst->name, 100 - board, board, int(std::lround(100 * pm->actionShare())), why);
      if (const Room* rm = p.ens->mainRoom()) {
        const int direct = int(std::lround(100 * rm->directShare()));
        std::fprintf(stderr, "; audience mics in the %s: direct %d %%, reverberant %d %%", rm->spec().name, direct, 100 - direct);
      } else {
        std::fprintf(stderr, "; no room");
      }
      std::fprintf(stderr, "\n");
    }
  }
  // The drums spread over their rims (Tube::spreadOn): each a place in the room, not a point,
  // every stroke thrown a little differently. (Not those with their own: the cymbals' plate
  // groups, the snare's directional parts.) PJ_DRUM_SPREAD=0: points.
  if (knob("PJ_DRUM_SPREAD", 1) != 0)
    for (auto& [id, p] : parts) {
      if (id / 128 != 9) continue;
      const std::string nm = p.inst->name;
      auto has = [&](const char* w) { return nm.find(w) != std::string::npos; };
      const double radius = has("kick") ? 0.25 : has("bongo") ? 0.09 : has("darbuka") ? 0.11
                          : (has("tom") || has("conga") || has("timbale") || has("surdo") || has("taiko") || has("tabla")) ? 0.15
                          : 0.06;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& t = p.ens->model(q);
        if (t.parts() > 0 || t.dipoleAxes()) continue;
        // (the owner, 2026-11-29: "the woosh and other drums should send majority of their sound upwards (and downwards) into
        // the space ... the high frequencies are practically directed": the lying heads' and the hi-hat's highs up and
        // down, the bass drum's, whose head stands, ahead and back; the hand-held things as before)
        const double upDb = knob("PJ_DRUM_UPDOWN", -10);
        const bool flat = has("tom") || has("conga") || has("bongo") || has("timbale") || has("surdo") || has("taiko") || has("tabla") || has("snare") || has("hat") || has("cymbal");
        // (the castanets' two shells send their highs from their faces, ahead and back as they are held, and less from their edges:
        // they turn, CastanetTurn. PJ_CAST_EDGE: the edges against the faces, dB; 0: alike all round)
        static const double castEdge = std::clamp(knob("PJ_CAST_EDGE", -10), -40.0, 0.0);
        if (nm == "castanets" && castEdge < 0) {
          t.spreadOn(0.035, streamSeed(Stream::kDrumSpread, uint32_t(id), uint32_t(q)), 2, std::pow(10.0, castEdge / 20));
          continue;
        }
        t.spreadOn(radius, streamSeed(Stream::kDrumSpread, uint32_t(id), uint32_t(q)), upDb >= 0 ? 0 : has("kick") || has("darbuka") ? 2 : flat ? 1 : 0,
                   std::pow(10.0, upDb / 20));
      }
      static const bool kDrumMoves = knob("PJ_DRUM_MOVE", 1) > 0;
      const bool pair = kDrumMoves && std::strcmp(p.inst->name, "clash-cymbals") == 0 && p.ens->mainRoom();
      if (pair)
        for (int q = 0; q < p.ens->size(); ++q) p.ens->model(q).setFar();
      // (those in the hands and the lap through delays that glide too: over whole delays the highs of a drum's parts step against
      // each other. Before placeParts, which tells the room. PJ_DRUM_GLIDE=0: whole delays)
      static const bool kGlide = knob("PJ_DRUM_GLIDE", 1) > 0;
      if (const DrumMove* m = kGlide && kDrumMoves && p.ens->mainRoom() ? drumMove(p.inst->name) : nullptr; m && m->reach > 0)
        for (int q = 0; q < p.ens->size(); ++q) p.ens->model(q).setFar();
      p.ens->placeParts();
      if (pair && p.ens->size() > 0 && p.ens->model(0).parts() == 18) {  // (an orchestra's cymbals, clashed and opened to the audience)
        std::vector<double> strokes;
        int pr = 0;
        for (const Event& e : song.ev) {
          if ((e.status & 15) != 9 || e.status >= 0xf0) continue;
          if ((e.status & 0xf0) == 0xc0) pr = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
          const Drum d = drumFor(e.a, kitOf(pr), song.gs, kitProg(pr));
          if (d.inst && std::strcmp(d.inst, p.inst->name) == 0) strokes.push_back(e.t);
        }
        if (knob("PJ_MOVE_LOG", 0) > 0) std::fprintf(stderr, "  (clash-cymbals: %zu clashes, each opened to the audience)\n", strokes.size());
        p.ens->moveTogether(std::make_unique<ClashPair>(std::move(strokes)), 0);
      }
      // (the hung ones swinging after each stroke, those in the hands moving with the beat: src/drummoves.h. PJ_DRUM_MOVE=0: in place)
      const DrumMove* dm = kDrumMoves && p.ens->mainRoom() ? drumMove(p.inst->name) : nullptr;
      if (dm && std::strcmp(p.inst->name, "castanets") == 0 && p.ens->size() > 0 && p.ens->model(0).parts() > 0) {
        std::vector<CastanetTurn::Stroke> strokes;
        int pr = 0;
        for (const Event& e : song.ev) {
          if ((e.status & 15) != 9 || e.status >= 0xf0) continue;
          if ((e.status & 0xf0) == 0xc0) pr = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
          const Drum d = drumFor(e.a, kitOf(pr), song.gs, kitProg(pr));
          if (d.inst && std::strcmp(d.inst, "castanets") == 0) strokes.push_back({e.t, e.b / 127.0});
        }
        p.ens->moveTogether(std::make_unique<CastanetTurn>(*dm, std::move(strokes), streamSeed(Stream::kDrumMove, uint32_t(id)),
                                                           streamSeed(Stream::kCastanetTurn, uint32_t(id))), 0);
      } else if (dm && p.ens->size() > 0 && p.ens->model(0).parts() > 0) {
        p.ens->moveTogether(std::make_unique<DrumBody>(*dm, streamSeed(Stream::kDrumMove, uint32_t(id))), 0);
        if (knob("PJ_MOVE_LOG", 0) > 0) std::fprintf(stderr, "  (%s: %s)\n", p.inst->name, dm->reach > 0 ? "moving in the hands" : "swinging on its stand");
      }
    }
  // The shakuhachi held in the hands (Tube::aimOn): each opening its own place in the room, as
  // the player aims the instrument (src/player.cc, src/reedplayer.cc). PJ_SHAKU_AIM=0: a point, as before.
  if (knob("PJ_SHAKU_AIM", 1) != 0)
    for (auto& [id, p] : parts) {
      // (and, the owner 2026-11-28, the winds whose players move them as they play: the clarinet,
      // the oboe, the cor anglais and the recorder circling a little, the flutes swayed; heldaim.h;
      // PJ_HELD_AIM=0: the shakuhachi alone)
      static const bool kHeldAim = knob("PJ_HELD_AIM", 1) > 0;
      static const char* const kHeld[] = {"clarinet", "oboe", "english-horn", "flute", "flute-c", "piccolo", "baroque-flute",
                                                  "alto", "bass"};  // (the alto and bass flutes, 2026-12-03)
      const bool recorder = std::strcmp(p.inst->family, "recorder") == 0;
      bool held = std::strcmp(p.inst->name, "shakuhachi") == 0 || (kHeldAim && recorder);
      // (the Wiener and the Baroque oboe, the Oehler and the classical clarinet as their parent: calibName. Until 2026-12-20
      // they stood in the room as points. PJ_HELD_KIN=0: as then)
      static const bool kHeldKin = knob("PJ_HELD_KIN", 1) > 0;
      const bool reedKin = kHeldKin && (std::strcmp(p.inst->family, "oboe") == 0 || std::strcmp(p.inst->family, "clarinet") == 0);
      const char* const heldAs = reedKin ? calibName(p.inst->name) : p.inst->name;
      for (const char* nm : kHeld) held = held || (kHeldAim && std::strcmp(heldAs, nm) == 0);
      // (the bassoons on their seat strap, the owner 2026-12-23: the bell +-10 cm, HeldAim::kSeated; not the contrabassoon, on
      // its peg and folded otherwise. PJ_BASSOON_MOVE=0: a point, as before)
      static const bool kBassoonMove = knob("PJ_BASSOON_MOVE", 1) > 0;
      const bool seated = kHeldAim && kBassoonMove && std::strcmp(p.inst->family, "bassoon") == 0 && std::strcmp(p.inst->name, "contrabassoon") != 0;
      held = held || seated;
      // (the bells that beam their highs, the owner 2026-11-28: "clarinet and oboe as well as
      // trumpet are very directional", the whole space to react as they move; Tube::beamOn.
      // PJ_BELL_BEAM scales the beams' orders, 0: none)
      static const double kBeam = knob("PJ_BELL_BEAM", 1);
      struct Beam { const char* name; int bands; double fc1, n1, fc2, n2, low, refDeg; };
      static const Beam kBeams[] = {
          {"clarinet", 2, 1200, 3, 3000, 7, 0, 40}, {"oboe", 2, 1400, 3, 3200, 7, 0, 40},
          {"english-horn", 2, 1000, 3, 2600, 6, 0, 40}, {"trumpet", 2, 900, 4, 2500, 12, 0.3, 15},
          // (the trombone's, 2026-12-24: the trumpet's by the bells' radii, 107 mm to 62)
          {"trombone", 2, 520, 4, 1440, 12, 0.3, 12}, {"german-trombone", 2, 520, 4, 1440, 12, 0.3, 12},
          {"horn", 2, 480, 4, 1380, 12, 0.3, 30},  // (the horn's: its bell turned by the dynamics, src/hornplayer.cc kHornBeam_)
          // (the tuba's, the owner 2026-12-06: "the tuba should project its sound high up into the room, less forward
          // sounding than ... trumpet". Its bell, 470 mm, points up: ka = 1 at 237 Hz, below ~250 Hz all ways, above it
          // "very strongly concentrated on the axis of the bell", the main lobe ~90 degrees at 1 kHz (Pätynen & Lokki
          // 2010, Meyer; research/tuba.md 6): orders 2 from 250 Hz and 4.5 from 900 Hz (-3 dB 45 degrees off). Its
          // reference the bell at the listener (0 degrees: the sound before, the tuba's own), posed up (kTubaUp below), so
          // the hall hears its highs off the ceiling, the listener straight 8 / 18 dB under in the two bands. PJ_TUBA_BEAM=0:
          // none, as before.)
          {"tuba", 2, 250, 2, 900, 4.5, 0.3, 0}};
      const Beam* beam = nullptr;
      for (const Beam& b : kBeams)
        if (kBeam > 0 && std::strcmp(heldAs, b.name) == 0) beam = &b;
      static const bool kHornBeam = knob("PJ_HORN_BEAM", 1) > 0 && knob("PJ_BELLTURN", 1) > 0;
      static const bool kTubaBeam = knob("PJ_TUBA_BEAM", 1) > 0;
      // (the owner, 2026-12-24: "trombone could move a little, +-10 cm": src/hornplayer.h sway_. 0: a point, as before)
      static const bool kTromboneMove = kHeldAim && knob("PJ_TROMBONE_MOVE", 1) > 0;
      // (the tuba's bell up, 75 degrees over the horizontal, leaning a little to the player's right: the listener's left)
      static const double kTubaUp = knob("PJ_TUBA_UP", 75) * M_PI / 180, kTubaSide = knob("PJ_TUBA_SIDE", -15) * M_PI / 180;
      const bool aimIt = held, beamIt = beam && p.ens->mainRoom() &&
                                        (aimIt || std::strcmp(p.inst->name, "trumpet") == 0 || (kHornBeam && std::strcmp(p.inst->name, "horn") == 0) ||
                                         (kTromboneMove && std::strcmp(p.inst->family, "trombone") == 0) ||
                                         (kTubaBeam && std::strcmp(p.inst->name, "tuba") == 0));
      if (!aimIt && !beamIt) continue;
      const int back = std::strcmp(p.inst->name, "shakuhachi") == 0 || recorder ? 0 : -1;  // (hole 1, the thumb's: behind)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (aimIt) p.ens->model(q).aimOn(back);
        if (seated) p.ens->model(q).foldOn();
        if (beamIt && (aimIt || p.ens->model(q).instrument().lip()))  // (unaimed: a horn's player hands its sound over)
        {
          // (a resampled model, the tuba's 20 kHz: its beam fed at the output's rate, Voice::core, Performer::project)
          const double feed = std::abs(p.ens->model(q).fs() - 48000) > 1 ? 48000.0 : 0.0;
          p.ens->model(q).beamOn(beam->bands, beam->fc1, kBeam * beam->n1, beam->fc2, kBeam * beam->n2, beam->low, beam->refDeg * M_PI / 180,
                                 feed);
          if (std::strcmp(p.inst->name, "tuba") == 0) p.ens->model(q).setBellPose(-kTubaUp, kTubaSide);  // (no player turns it)
        }
      }
      p.ens->placeParts();
    }
  // The acoustic guitars and the banjo moving in their players' laps (src/lapsway.h; the owner, 2026-12-24: "can all the
  // acoustic guitars (nylon + steel) and banjo move in space"): the lows nearly all round, the highs beamed from the top
  // (a guitar's broadly, a banjo's head's more), at rest as loud as before. PJ_GUITAR_MOVE=0: a point, as before.
  if (knob("PJ_GUITAR_MOVE", 1) > 0)
    for (auto& [id, p] : parts) {
      const std::string nm = p.inst->name;
      const bool banjo = nm == "banjo", nylon = nm == "nylon-guitar" || nm == "flamenco-guitar", steel = nm == "steel-guitar" || nm == "slide-guitar";
      if (id / 128 == 9 || !(banjo || nylon || steel) || !p.ens->mainRoom()) continue;
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& m = p.ens->model(q);
        if (m.parts() > 0 || m.dipoleAxes()) continue;
        const double feed = std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0;
        if (banjo) m.beamOn(2, 900, 1.5, 3000, 4, 0.2, Performer::kLapRest, feed);
        else m.beamOn(2, 700, 1, 2500, 2.5, 0.15, Performer::kLapRest, feed);
        if (m.beamBands() <= 0) continue;
        m.keepSide();
        p.ens->player(q).swayOn(banjo ? LapSway::kBanjo : nylon ? LapSway::kNylon : LapSway::kSteel, streamSeed(Stream::kLapSway, uint32_t(id), uint32_t(q)));
        ++n;
      }
      if (n) p.ens->placeParts();
    }
  // The harp tipping on its player's shoulder with the phrases (src/harplean.h; the owner, 2026-12-24). PJ_HARP_MOVE=0: a point,
  // as before.
  if (knob("PJ_HARP_MOVE", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->name, "harp") != 0 || !p.ens->mainRoom()) continue;
      std::vector<HarpLean::Note> notes;
      int pg = 0;
      size_t open[128];
      std::fill(open, open + 128, size_t(-1));
      for (const Event& e : song.ev) {
        const int kind = e.status & 0xf0;
        if (e.status >= 0xf0 || (e.status & 15) != id / 128) continue;
        if (kind == 0xc0) pg = e.a;
        if (kind == 0x90 && e.b > 0) {
          if (pg != id % 128 || e.skip) continue;
          const Cue* c = e.cue >= 0 && size_t(e.cue) < dir.cues.size() ? &dir.cues[size_t(e.cue)] : nullptr;
          open[e.a & 127] = notes.size();
          notes.push_back({e.t, e.t + 0.1, c && c->v[kCuePhraseStart] > 0.5f, c && c->v[kCuePhraseEnd] > 0.5f});
        } else if ((kind == 0x80 || kind == 0x90) && open[e.a & 127] != size_t(-1)) {
          notes[open[e.a & 127]].off = std::max(e.t, notes[open[e.a & 127]].on);
          open[e.a & 127] = size_t(-1);
        }
      }
      const auto phrases = HarpLean::phrases(std::move(notes));
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q)
        if (auto* hp = dynamic_cast<HarpPlayer*>(&p.ens->player(q)); hp && p.ens->model(q).parts() == 0 && !p.ens->model(q).dipoleAxes())
          hp->leanOn(phrases, streamSeed(Stream::kHarpLean, uint32_t(id), uint32_t(q))), ++n;
      if (n) {
        p.ens->placeParts();
        std::fprintf(stderr, "  (harp %d: tipping with its player over %zu phrases)\n", id / 128 + 1, phrases.size());
      }
    }
  // The church bells and the handbells, each moving by itself (src/bellmoves.h; the owner, 2026-12-24). A song without them:
  // nothing changed. PJ_BELL_MOVE=0: as before.
  static const bool kBellMove = knob("PJ_BELL_MOVE", 1) > 0;
  static const int kChimes = int(knob("PJ_BELLS_ORCH_OCT", 1));
  const bool chimes = kChimes >= 2 || (kChimes > 0 && gOrchestralPiece);  // (C3 .. B3 on the tubes: BarsPlayer::keyOf)
  for (auto& [id, p] : parts)
    if (id / 128 != 9 && std::strcmp(p.inst->name, "tubular-bells") == 0)
      for (int q = 0; q < p.ens->size(); ++q)
        if (auto* bp = dynamic_cast<BarsPlayer*>(&p.ens->player(q))) bp->setChimes(chimes);
  if (kBellMove)
    for (auto& [id, p] : parts) {
      const bool tubes = std::strcmp(p.inst->name, "tubular-bells") == 0, tinkle = std::strcmp(p.inst->name, "tinkle-bell") == 0;
      if (id / 128 == 9 || !(tubes || tinkle) || !p.ens->mainRoom()) continue;
      const int lo = tubes ? 36 : 48, hi = 108, church = !tubes ? 72 : chimes ? 48 : 60;  // (the compass, keys outside folded in; the church bells below this)
      std::vector<BellRinging::Stroke> strokes;
      std::set<int> low, high;
      int pg = 0;
      for (const Event& e : song.ev) {
        if (e.status >= 0xf0 || (e.status & 15) != id / 128) continue;
        if ((e.status & 0xf0) == 0xc0) pg = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip || pg != id % 128) continue;
        int k = e.a;
        while (k < lo) k += 12;
        while (k > hi) k -= 12;
        if (k >= church && tubes) continue;
        (k < church ? low : high).insert(k);
        strokes.push_back({e.t, k, k < church, e.b / 127.0});
      }
      const BellSeats seats = BellSeats::deal({low.begin(), low.end()}, {high.begin(), high.end()});
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& m = p.ens->model(q);
        if (seats.n == 0 || m.parts() > 0 || m.dipoleAxes() || std::abs(m.fs() - 48000) > 1) continue;
        if (auto* bm = dynamic_cast<BarsModel*>(&m)) bm->placeBells(seats);
        else if (auto* mm = dynamic_cast<ModalModel*>(&m)) mm->placeBells(seats);
        if (m.parts() > 0) m.setFar(), ++n;
      }
      if (n == 0) continue;
      p.ens->moveTogether(std::make_unique<BellRinging>(seats, strokes, streamSeed(Stream::kBellMove, uint32_t(id))), 0);
      p.ens->placeParts();
      std::fprintf(stderr, "  (%s %d: %zu church bells swinging, %zu handbells rung)\n", p.inst->name, id / 128 + 1, low.size(), high.size());
    }
  // The other instruments that move with their players, the bird, the helicopter and the gun (src/movers.h; the owner,
  // 2026-12-24). PJ_BODY_MOVE=0: as before.
  if (bodiesMove())
    for (auto& [id, p] : parts) {
      if (id / 128 == 9) continue;
      const std::string nm = p.inst->name;
      const PlayerMove* w = kBellMove && nm == "tinkle-bell" ? nullptr : playerMove(p.inst->name);
      const bool bird = nm == "bird-tweet", heli = nm == "helicopter", gun = nm == "gunshot", pan = nm == "steel-drums";
      int n = 0;
      if (p.ens->mainRoom() && (w || bird || heli || gun || pan)) {
        // (one instrument whatever its voices: moved as one, not each on its own; a synth's strings or brass a section of players)
        const bool one = p.ens->size() > 1 && (w || pan) && nm.compare(0, 6, "synth-") != 0;
        if (one && pan) p.ens->moveTogether(std::make_unique<DrumBody>(*drumMove("steel-drums"), streamSeed(Stream::kBodyMove, uint32_t(id), 0)), 0);
        else if (one) p.ens->moveTogether(std::make_unique<LapSway>(w->way, streamSeed(Stream::kBodyMove, uint32_t(id), 0)), 0);
        for (int q = 0; q < p.ens->size(); ++q) {
          Tube& m = p.ens->model(q);
          if (m.parts() > 0 || m.dipoleAxes()) continue;
          const double feed = one || std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0;
          const uint64_t seed = streamSeed(Stream::kBodyMove, uint32_t(id), uint32_t(q));
          if (w) m.beamOn(2, w->fc1, w->n1, w->fc2, w->n2, w->low, 0, feed);
          else if (pan) m.beamOn(2, 800, 1, 2500, 2, 0.1, 0, feed);
          else if (bird) m.beamOn(2, 2500, 1, 5000, 2, 0, 0, feed);
          else if (heli) m.beamOn(1, 300, 0.5, 0, 0, 0, 0, feed);  // (nearly round: it is far)
          else m.beamOn(2, 600, 1, 2500, 2.5, 0.2, 0, feed);
          if (m.beamBands() <= 0) continue;
          m.keepSide();
          if (one) { ++n; continue; }
          std::unique_ptr<Mover> how;
          if (w) how = std::make_unique<LapSway>(w->way, seed);
          else if (pan) how = std::make_unique<DrumBody>(*drumMove("steel-drums"), seed);
          else if (bird) how = std::make_unique<BirdHops>(seed);
          else if (gun) how = std::make_unique<GunStance>(seed);
          else if (auto* mm = dynamic_cast<ModalModel*>(&m); mm && mm->sfx) how = std::make_unique<HelicopterFlight>([fx = mm->sfx.get()](double* x, double* z) { return fx->flightAt(x, z); });
          if (!how) continue;
          if (!w && !pan) m.setFar();
          p.ens->player(q).moveWith(std::move(how), 0);
          ++n;
        }
        if (n) p.ens->placeParts();
      }
      // (the brass, a section's own players too: the bell already beamed above is only given its sway; the rest beamed so)
      int horns = 0;
      p.ens->eachEnsemble([&](Ensemble& e) {
        if (!e.mainRoom()) return;
        bool more = false;
        for (int q = 0; q < e.size(); ++q) {
          auto* hp = dynamic_cast<HornPlayer*>(&e.player(q));
          if (!hp) continue;
          Tube& m = e.model(q);
          const std::string who = m.instrument().name, kin = m.instrument().family;
          const bool tuba = who == "tuba", trumpet = kin == "trumpet" || who.find("trumpet") != std::string::npos, trombone = kin == "trombone", horn = kin == "horn";
          if (!(tuba || trumpet || trombone || horn)) continue;
          const bool muted = who == "muted-trumpet";
          const double feed = std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0, deg = M_PI / 180;
          if (m.beamBands() <= 0 && m.parts() == 0) {
            if (trombone) m.beamOn(2, 520, 4, 1440, 12, 0.3, 12 * deg, feed);
            else if (horn) m.beamOn(2, 480, 4, 1380, 12, 0.3, 30 * deg, feed);
            else if (tuba) m.beamOn(2, 250, 2, 900, 4.5, 0.3, 0, feed), m.setBellPose(-75 * deg, -15 * deg);
            else m.beamOn(2, 900, muted ? 2 : 4, 2500, muted ? 6 : 12, 0.3, 15 * deg, feed);  // (a mute's gap a smaller, wider source)
            more = m.beamBands() > 0 || more;
          }
          if (m.beamBands() <= 0) continue;
          hp->standOn(horn ? 0.04 : tuba ? 0.03 : 0.07, tuba || muted, tuba ? -75 * deg : 15 * deg, tuba ? -15 * deg : 0);
          ++horns;
        }
        if (more) e.placeParts();
      });
      if (n + horns > 0) std::fprintf(stderr, "  (%s %d: moving in the room; %d voices)\n", p.inst->name, id / 128 + 1, n + horns);
    }
  // The synth leads (GM 81-87, and the bass and lead, 88, where it plays a lead: its median key C4 or higher) turned into the room as singers turn, phrase by phrase (the
  // owner, 2026-12-05: "make the saw-lead and similar like singers who change their orientation slightly and project
  // differently into the space they are in with 'phrasing'"; Performer::projectOn; PJ_LEAD_PROJECT, 1; 0: a point,
  // as before): the highs beamed as a voice's (over 1.5 kHz order 1.5, over 4 kHz order 4, the lows nearly round),
  // calibrated facing the microphones. In a room, the model at the room's rate.
  if (static const double kProject = knob("PJ_LEAD_PROJECT", 1.0); kProject > 0)
    for (auto& [id, p] : parts) {
      const int prog = id % 128;
      const bool leadLike = ((prog >= 80 && prog <= 86) || (prog == 87 && partMedianKey(song, id / 128, prog) >= 60)) && !leadPlaysChords(song, id / 128, prog);
      // (and, the owner 2026-12-06, "if there is a female choir solist (of the choir), she should project their sound
      // with phrasing in different areas of the reverberant space ... the same for saxophone, flute, panflute, bottle,
      // lead saw tooth etc.": a choir's or a voice's single line (GM 53-55), the saxophones (65-68), the pan flute,
      // the blown bottle, the whistle and the ocarina (76, 77, 79, 80); the flutes, recorders, oboe, clarinet and
      // trumpet move and beam by their own players already)
      const bool voiceLine = prog >= 52 && prog <= 54 && (bodiesMove() || partIsLine(song, id / 128, prog));
      const bool sax = prog >= 64 && prog <= 67, pipe = prog == 75 || prog == 76 || prog == 78 || prog == 79;
      if (p.ens->choirSings()) continue;  // (its singers are turned below, once the lead singer has a seat)
      if (id / 128 == 9 || !(leadLike || voiceLine || sax || pipe) || !p.ens->mainRoom()) continue;
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& m = p.ens->model(q);
        if (m.aimed() || m.beamBands() > 0) continue;
        const double feed = std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0;  // (a resampled model: its beam at the output's rate)
        // (the beams: a voice's and a speaker's highs over 1.5 kHz order 1.5, over 4 kHz order 4; a saxophone's bell,
        // its highs through the bell and the open keys, over 1.2 kHz order 2, over 3.5 kHz order 5; an open pipe's
        // edge, broader, over 2 kHz order 1, over 5 kHz order 2)
        if (sax) m.beamOn(2, 1200, 2, 3500, 5, 0.2, 0, feed);
        else if (pipe) m.beamOn(2, 2000, 1, 5000, 2, 0.3, 0, feed);
        else m.beamOn(2, 1500, 1.5, 4000, 4, 0.15, 0, feed);
        if (m.beamBands() <= 0) continue;
        p.ens->player(q).projectOn(streamSeed(Stream::kLeadProject, uint32_t(id), uint32_t(q)),
                                 !bodiesMove() ? 0 : sax ? 0.07 : pipe ? 0.05 : voiceLine ? 0.04 : 0);
        ++n;
      }
      if (n) {
        p.ens->placeParts();
        std::fprintf(stderr, "  (%s %d: turned into the room by its phrases, as a singer; %d voices)\n", p.inst->name, id / 128 + 1, n);
      }
    }
  // The koto's ji, set for the piece as a player sets them (src/kotoplan.h): its part's notes read
  // first (its channel's, while the channel's program is the koto's).
  for (auto& [id, p] : parts) {
    if (std::strcmp(p.inst->name, "koto") != 0 || p.ens->size() < 1) continue;
    auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(0));
    if (!mp) continue;
    const int ch = id / 128, prog = id % 128;
    int pr = 0;
    std::vector<KotoNote> notes;
    std::map<int, size_t> on;
    for (const Event& e : song.ev) {
      if ((e.status & 15) != ch) continue;
      const int kind = e.status & 0xf0;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog) continue;
        on[e.a] = notes.size();
        notes.push_back({e.t, e.t + 0.3, e.a, e.b});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    const KotoPlan plan = planKoto(notes);
    if (plan.steps.empty()) continue;
    mp->setKotoPlan(plan);
    std::fprintf(stderr, "  koto    %2d: %s\n", ch + 1, plan.summary.c_str());
  }
  for (auto& [id, orns] : bassOrns) {
    Part& p = parts.at(id);
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* bp = dynamic_cast<BowPlayer*>(&p.ens->player(v))) (void)bp;
      else if (auto* bs = dynamic_cast<BassPlayer*>(&p.ens->player(v))) bs->setOrnaments(orns);
      else if (auto* bl = dynamic_cast<BassLinePlayer*>(&p.ens->player(v))) bl->setOrnaments(orns);
  }
  for (auto& [id, slurs] : banjoSlurs) {
    Part& p = parts.at(id);
    std::stable_sort(slurs.begin(), slurs.end(), [](const BanjoSlur& a, const BanjoSlur& b) { return a.t < b.t; });
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(v))) mp->setBanjoPlan(slurs);
  }
  for (auto& [id, plan] : jazzPlans) {
    Part& p = parts.at(id);
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* jp = dynamic_cast<JazzGuitarPlayer*>(&p.ens->player(v))) jp->setPlan(plan);
      else if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) gp->setPlan(plan);
  }
  {
    // The bottleneck slide and the blue third (GuitarPlayer::setSlide, setBlues). A blues: the bass's reading, or the
    // file's name. The slide: named (slide, bottleneck, Delta, dobro, a resonator), or a blues the director tuned a
    // steel or electric guitar open for (open G, D, E: half of Delta blues is played so). PJ_GUITAR_SLIDE -1 auto, 1, 0.
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    auto has = [&](const char* w) { return words.find(std::string(" ") + w) != std::string::npos; };
    const bool named = has("slide") || has("bottleneck") || has("delta") || has("dobro") || has("resonator");
    const bool blues = bluesRead || has("blues") || has("boogie") || named;
    const double kSlide = knob("PJ_GUITAR_SLIDE", -1);
    int slid = 0, blued = 0;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !p.ens || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || std::strcmp(p.inst->name, "jazz-guitar") == 0) continue;
      const GuitarTuning t = tuningOf(id);
      const bool open = std::strncmp(t.name, "open", 4) == 0;
      const bool nylon = std::strstr(p.inst->name, "nylon") != nullptr;
      const bool slide = kSlide > 0 || (kSlide < 0 && !nylon && (named || (blues && open)));
      for (int v = 0; v < p.ens->size(); ++v)
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) {
          gp->setBlues(blues);
          gp->setSlide(slide);
          blued += blues;
          slid += slide;
        }
      if (slide) std::fprintf(stderr, "  guitar  %2d: %s played with a bottleneck slide (%s)\n", id / 128 + 1, p.inst->name, named ? "named" : t.name);
    }
    if (blued && !slid) std::fprintf(stderr, "  (blues: the guitars' major chords not pushed round the sharp third)\n");
    // In a blues file, GM 23 (harmonica) plays the 10-hole Richter diatonic blues harp in second position
    // (cross harp, OrchestraReview Keyboards #11; PJ_HARP_BLUES_AUTO=0: chromatic as before).
    if (blues && knob("PJ_HARP_BLUES_AUTO", 1) > 0) {
      const SongClock& sc = SongClock::get();
      int harpShift = 0;
      if (sc.tonic >= 0) {
        const int k = (sc.tonic + 5) % 12;
        harpShift = k > 5 ? k - 12 : k;
      }
      for (auto& [id, p] : parts) {
        if (id / 128 == 9 || !p.ens || !harmonicaInstrument(*p.inst) || bluesHarmonicaInstrument(*p.inst)) continue;
        for (int v = 0; v < p.ens->size(); ++v)
          if (auto* hp = dynamic_cast<HarmonicaPlayer*>(&p.ens->player(v))) hp->setBlues(true, harpShift);
        static const char* kKeyNm[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
        std::fprintf(stderr, "  harp    %2d: 10-hole diatonic blues harmonica in %s (2nd position, bullet mic)\n",
                     id / 128 + 1, kKeyNm[(harpShift + 12) % 12]);
      }
    }
  }
  if (plainPicking) {
    bool any = false;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !p.ens) continue;
      for (int v = 0; v < p.ens->size(); ++v)
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) { gp->plainPicking(); any = true; }
    }
    if (any) std::fprintf(stderr, "  (bluegrass: the guitars picked plainly)\n");
  }
  for (auto& [id, plan] : handPlans) {
    Part& p = parts.at(id);
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) gp->setHand(plan);
  }
  // The notes a guitar part's wheel bends (moved past a tenth of its throw while the note sounds, or already
  // there at its key): the guitarist, reading ahead, frets them, as an open string cannot be pushed
  // (GuitarPlayer::setBent; PJ_GUITAR_BENTFRET 0: as before, an open string's note left straight).
  if (knob("PJ_GUITAR_BENTFRET", 1) > 0) {
    std::map<int, std::vector<std::pair<double, int>>> bent;  // (by part id: onset, key)
    std::set<int> guitarParts;
    for (auto& [id, p] : parts)
      if (id / 128 != 9 && p.ens && p.ens->size() > 0 && dynamic_cast<GuitarPlayer*>(&p.ens->player(0))) guitarParts.insert(id);
    if (!guitarParts.empty()) {
      int pg[16] = {};
      double wheel[16] = {};
      struct Sounding { double t; int key, id; bool bent; };
      std::vector<Sounding> sounding[16];
      auto close = [&](int ch, size_t i) {
        if (sounding[ch][i].bent) bent[sounding[ch][i].id].push_back({sounding[ch][i].t, sounding[ch][i].key});
        sounding[ch].erase(sounding[ch].begin() + i);
      };
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (ch == 9) continue;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind == 0xe0) {
          wheel[ch] = ((e.b << 7 | e.a) - 8192) / 8192.0;
          if (std::fabs(wheel[ch]) > 0.1)
            for (Sounding& n : sounding[ch]) n.bent = true;
        }
        if ((kind == 0x90 || kind == 0x80) && !e.skip) {
          for (size_t i = 0; i < sounding[ch].size(); ++i)
            if (sounding[ch][i].key == e.a) { close(ch, i); break; }
          if (kind == 0x90 && e.b > 0 && guitarParts.count(ch * 128 + pg[ch]))
            sounding[ch].push_back({e.t, e.a, ch * 128 + pg[ch], std::fabs(wheel[ch]) > 0.1});
        }
      }
      for (int ch = 0; ch < 16; ++ch)
        while (!sounding[ch].empty()) close(ch, 0);
    }
    for (auto& [id, b] : bent) {
      std::sort(b.begin(), b.end());
      Part& p = parts.at(id);
      for (int v = 0; v < p.ens->size(); ++v)
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) gp->setBent(b);
      std::fprintf(stderr, "  (channel %d: %zu notes bent by the wheel: none left on an open string)\n", id / 128 + 1, b.size());
    }
  }
  // The hand on a lead-bass synth's knobs (src/knobride.h).
  for (auto& [id, p] : parts) {
    static const char* const kRidden[] = {"lead-fusion", "lead-fusion-hot", "lead-bass+lead", "lead-bass+lead-nolfo", "synth-bass-1", "synth-bass-2", "synth-bass-1-clean", "synth-bass-2-clean"};
    // (the held synthesizers' filters too, a section's breathing over the bars: the cutoff and the detune, the
    // resonance a third, no drive (a pad's emphasis and grit are not its tension). PJ_KNOBRIDE_PADS (1; 0: none))
    static const char* const kHeldRidden[] = {"synth-strings-1", "synth-strings-2", "synth-brass-1", "synth-brass-2", "lead-saw",
                                              "pad-polysynth", "pad-warm", "pad-new-age"};
    static const bool kPads = knob("PJ_KNOBRIDE_PADS", 1) > 0;
    bool rides = false, held = false;
    for (const char* nm : kRidden) rides = rides || std::strcmp(p.inst->name, nm) == 0;
    for (const char* nm : kHeldRidden) held = held || (kPads && std::strcmp(p.inst->name, nm) == 0);
    rides = rides || held;
    const int ch = id / 128;
    if (!rides || ch == 9 || song.tempo.empty()) continue;
    bool own = false;  // (the file turns them itself)
    for (const Event& e : song.ev) own = own || (e.status == (0xb0 | ch) && (e.a == 71 || e.a == 74));
    if (own) continue;
    auto beatAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    auto timeAt = [&](double b) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    const double barBeats = song.barTicks > 0 && song.div > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    std::vector<RideNote> part;
    double end = 0;
    for (const RiffHeard& h : riffHeard) {
      end = std::max(end, h.n.t);
      if (h.ch == ch) part.push_back({h.n.t, beatAt(h.n.t), h.n.key});
    }
    const int bars = int(beatAt(end) / barBeats) + 1;
    std::vector<double> full(size_t(bars), 0.0), barTime;
    for (int b = 0; b <= bars; ++b) barTime.push_back(timeAt(b * barBeats));
    auto bump = [&](double t, double w) {
      const int b = int((beatAt(t) + 0.06) / barBeats);
      if (b >= 0 && b < bars) full[size_t(b)] += w;
    };
    for (const RiffHeard& h : riffHeard) bump(h.n.t, 1.0);
    for (const RiffHit& h : riffHits) bump(h.t, h.snare ? 1.0 : 0.5);
    KnobRide ride = planKnobRide(part, full, barTime, barBeats);
    if (ride.points.empty()) continue;
    if (held)
      for (KnobRide::Point& q : ride.points) q.k.res /= 3, q.k.drive = 1;
    bool probed = false;
    for (int q = 0; q < p.ens->size(); ++q)
      if (auto* lp = dynamic_cast<LeadPlayer*>(&p.ens->player(q))) {
        lp->setRide(ride);
        if (!probed) { ride = lp->ride(); ride.probe.clear(); probed = true; }  // (the others take its levels)
      }
    std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, ride.summary.c_str());
  }
  const bool leadEcho = knob("PJ_LEAD_ECHO", 1) >= 2 ||
                        (knob("PJ_LEAD_ECHO", 1) > 0 && !jazzPiece() && !(dir.acts && dir.style == Direction::kBaroque));
  // A synth lead's vibrato on the chord's root or fifth: sometimes none, sometimes a quarter later
  // (planSettled, src/riffplan.h). PJ_SETTLED (1): for its echo's vibrato; PJ_LEAD_SETTLED (0): for its own too.
  if (!song.tempo.empty())
    for (auto& [id, p] : parts) {
      const bool echo = leadEcho && knob("PJ_LEAD_ECHO_VIB", 15) > 0, own = knob("PJ_LEAD_SETTLED", 0) > 0;
      const int ch = id / 128;
      if (ch == 9 || std::strncmp(p.inst->name, "lead-", 5) != 0 || (!echo && !own)) continue;
      std::vector<RiffBand> line, band;
      for (const RiffHeard& h : riffHeard) (h.ch == ch ? line : band).push_back(h.n);
      std::vector<double> len;
      for (const Song::Tempo& x : song.tempo) len.push_back(x.len);
      std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
      const double quarter = len[len.size() / 2];
      std::string say;
      p.settled = planSettled(line, band, quarter, song.tonic, &say);
      if (knob("PJ_SETTLED", 1) <= 0)
        for (SettledNote& n : p.settled) n.vib = 0;
      std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, say.c_str());
      if (own)
        for (int q = 0; q < p.ens->size(); ++q)
          if (auto* lp = dynamic_cast<LeadPlayer*>(&p.ens->player(q))) lp->setSettled(p.settled, quarter);
    }
  // A lead synth's echo in the song's time, ducked under the playing (src/leadecho.h): a synth lead with a
  // line of its own (from G3 up, few chords). PJ_LEAD_ECHO=0: none; 1: not in jazz nor a Baroque piece; 2: there too. _DB: the first repeat's level, _FB, _DUCK (dB),
  // _BEATS (quarters; 0: by the tempo).
  if (leadEcho && !song.tempo.empty())
    for (auto& [id, p] : parts) {
      const int ch = id / 128, prog = id % 128;
      if (ch == 9 || std::strncmp(p.inst->name, "lead-", 5) != 0) continue;
      std::vector<int> keys;
      double last = -1, chords = 0;
      int pr = 0;
      for (const Event& e : song.ev) {
        if ((e.status & 15) != ch) continue;
        if ((e.status & 0xf0) == 0xc0) pr = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || pr != prog) continue;
        chords += e.t - last < 0.025;
        last = e.t;
        keys.push_back(e.a);
      }
      if (keys.empty()) continue;
      std::nth_element(keys.begin(), keys.begin() + keys.size() / 2, keys.end());
      const int mid = keys[keys.size() / 2];
      if (mid < 55 || chords > 0.25 * keys.size()) {
        std::fprintf(stderr, "  %s %2d: no echo (%s)\n", p.inst->name, ch + 1, mid < 55 ? "a bass line" : "chords");
        continue;
      }
      std::vector<double> len;
      for (const Song::Tempo& x : song.tempo) len.push_back(x.len);
      std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
      const double quarter = len[len.size() / 2], asked = knob("PJ_LEAD_ECHO_BEATS", 0);
      LeadEcho::Spec es;
      es.fs = kRate;
      es.sendDb = knob("PJ_LEAD_ECHO_DB", es.sendDb);
      es.feedback = std::clamp(knob("PJ_LEAD_ECHO_FB", es.feedback), 0.0, 0.9);
      es.duckDb = knob("PJ_LEAD_ECHO_DUCK", es.duckDb);
      es.vibCents = std::max(0.0, knob("PJ_LEAD_ECHO_VIB", 15));
      es.vibPerQuarter = std::max(0.05, knob("PJ_LEAD_ECHO_VIBBEATS", 2));
      es.wander = std::max(0.0, knob("PJ_LEAD_ECHO_WANDER", es.wander));
      es.seed = unsigned(ch + 1);
      p.echoBeats = asked > 0 ? asked : echoBeats(quarter);
      es.sides = knob("PJ_LEAD_ECHO_SIDES", 1) > 0;
      p.echo.reset(new LeadEcho(es));
      std::fprintf(stderr, "  %s %2d: an echo of %.3g quarters (%.0f ms), ducked %.0f dB under the playing, vibrato %.0f c at %.3g a quarter (%.1f Hz)\n", p.inst->name, ch + 1, p.echoBeats, 1e3 * p.echoBeats * quarter, es.duckDb, es.vibCents, es.vibPerQuarter, es.vibPerQuarter / quarter);
    }
  // A guitar standing in for another instrument (-reinstrument): keys under its low E as octave and twelfth, over its top fret as
  // harmonics (PJ_BEYOND 0: folded by octaves, as before).
  if (!gReinstrument.empty() && knob("PJ_BEYOND", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !guitarInstrument(*p.inst) || !reinstrumented(id % 128, p.inst) || guitarHarmonics(*p.inst)) continue;
      p.ens->setReach(kGuitarReachLo, kGuitarReachHi);
      for (int v = 0; v < p.ens->size(); ++v) {
        if (auto* jp = dynamic_cast<JazzGuitarPlayer*>(&p.ens->player(v))) { jp->setBeyond(true); jp->setPlaces(guitarPlaces[id]); }
        else if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) { gp->setBeyond(true); gp->setPlaces(guitarPlaces[id]); }
      }
      std::fprintf(stderr, "  %s %2d: keys under E2 as octave and twelfth, over the top fret as harmonics\n", p.inst->name, id / 128 + 1);
    }
  // Bars, tines and the like standing in for another instrument: the first octave under their compass by two strokes together.
  if (!gReinstrument.empty() && knob("PJ_BEYOND", 1) > 0) {
    // (The lowest key, 0: the bars' own; the twelfth's velocity for 60 % of the octave's amplitude, -4.4 dB, by each one's curve:
    // what 0.71 of a velocity takes, dB; the steel drums' and the dulcimer's fitted to their 3rd partial against the 2nd.)
    static const struct { const char* name; int lowest; double at71; } kTrick[] = {
        {"vibraphone", 53, 4.0}, {"vibraphone-25r", 53, 4.0}, {"marimba", 0, 3.8}, {"xylophone", 0, 3.5}, {"celesta", 0, 5.2}, {"glockenspiel", 0, 6.0},
        {"music-box", 0, 1.9}, {"kalimba", 48, 5.6}, {"steel-drums", 52, 22.0}, {"dulcimer", 43, 2.05}};
    for (auto& [id, p] : parts)
      for (const auto& k : kTrick) {
        if (id / 128 == 9 || std::strcmp(k.name, p.inst->name) != 0 || !reinstrumented(id % 128, p.inst)) continue;
        int lowest = k.lowest;
        if (auto* bp = p.ens->size() ? dynamic_cast<BarsPlayer*>(&p.ens->player(0)) : nullptr) lowest = bp->lowest();
        if (lowest < 13) continue;
        p.ens->setTrick(lowest, std::pow(0.71, 4.4 / k.at71));
        std::fprintf(stderr, "  %s %2d: keys %d .. %d (under its compass) as octave and twelfth\n", p.inst->name, id / 128 + 1, lowest - 12, lowest - 1);
      }
  }
  // The riff guitarists take their plans (read above).
  for (auto& [id, plan] : riffPlans)
    if (auto* gp = dynamic_cast<GuitarPlayer*>(&parts.at(id).ens->player(0))) {
      gp->setRiff(plan);
      parts.at(id).nearer = plan.nearer;
    }
  // The reverse cymbal's swells timed (Phrasing.md 3.1 item 10; PJ_REVCYM_PLAN, 1): a swell is written to lead into
  // something, and as built it peaked 2.2 s after its key (faster for higher keys, as the fonts' sample) wherever
  // that fell. Each note's target: its own end where that falls on a beat from 0.8 to 5 s after it (as written: -3 s,
  // always taken); else a bar line or the half bar in that span, the one nearest that 2.2 s, drawn to where the band
  // strikes together (an accent: two other parts' onsets within 30 ms, or a crash; -0.5 s); the swell then
  // begins further back in the crash (or waits, beyond its 3 s) so that it peaks and is cut there, the key let go
  // earlier not cutting it. PJ_REVCYM_LOG prints each.
  if (knob("PJ_REVCYM_PLAN", 1) > 0)
    for (auto& [id, p] : parts) {
      if (std::strcmp(p.inst->name, "reverse-cymbal") != 0) continue;
      const int ch = id / 128;
      std::vector<ModalPlayer*> players;
      for (int q = 0; q < p.ens->size(); ++q)
        if (auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(q))) players.push_back(mp);
      if (players.empty()) continue;
      auto timeAt = [&](double beat) {
        size_t k = 0;
        while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= beat) ++k;
        return song.tempo.empty() ? beat * 0.5 : song.tempo[k].t + (beat - song.tempo[k].beat) * song.tempo[k].len;
      };
      struct RN { double on, off; long tick, offTick; int key; };
      std::vector<RN> notes;
      std::vector<double> others;  // (the other parts' onsets, s; a crash counted twice)
      std::map<int, size_t> open;
      for (const Event& e : song.ev) {
        if (e.skip) continue;
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0x90 && e.b > 0) {
          if (ech != ch) {
            others.push_back(e.t);
            if (ech == 9 && (e.a == 49 || e.a == 57)) others.push_back(e.t);
            continue;
          }
          open[e.a] = notes.size();
          notes.push_back({e.t, -1, long(e.tick), -1, e.a});
        } else if (ech == ch && (kind == 0x80 || kind == 0x90)) {
          auto it = open.find(e.a);
          if (it == open.end()) continue;
          notes[it->second].off = e.t;
          notes[it->second].offTick = long(e.tick);
          open.erase(it);
        }
      }
      std::sort(others.begin(), others.end());
      auto accent = [&](double t) {
        auto a = std::lower_bound(others.begin(), others.end(), t - 0.03), b = std::upper_bound(others.begin(), others.end(), t + 0.03);
        return b - a >= 2;
      };
      const long bar = song.barTicks > 0 ? song.barTicks : 4L * song.div;
      std::vector<ModalPlayer::RevSwell> plan;
      int toEnd = 0, toAccent = 0;
      static const bool kLog = std::getenv("PJ_REVCYM_LOG") != nullptr;
      for (const RN& x : notes) {
        const double nominal = x.on + 2.2 / std::exp2((x.key - 60) / 24.0);
        double best = 1e9, target = -1;
        bool bestEnd = false, bestAcc = false;
        auto consider = [&](long tick, bool isEnd) {
          const double t = timeAt(double(tick) / song.div);
          if (t < x.on + 0.8 || t > x.on + 5.0) return;
          const bool acc = accent(t);
          const bool atEnd = isEnd || (x.offTick >= 0 && std::labs(x.offTick - tick) <= song.div / 8);
          const double cost = std::fabs(t - nominal) - (atEnd ? 3.0 : 0) - (acc ? 0.5 : 0);
          if (cost < best) best = cost, target = t, bestEnd = atEnd, bestAcc = acc;
        };
        for (long b = (x.tick / (bar / 2) + 1) * (bar / 2); timeAt(double(b) / song.div) <= x.on + 5.0; b += bar / 2) consider(b, false);
        if (x.offTick >= 0 && x.offTick % song.div <= song.div / 16) consider(x.offTick - x.offTick % song.div, true);
        if (target < 0) continue;
        plan.push_back({x.on, target - x.on});
        toEnd += bestEnd;
        toAccent += bestAcc;
        if (kLog)
          std::fprintf(stderr, "  revcym %.3f key %d: the swell %.2f s (was %.2f) to %.3f%s%s\n", x.on, x.key, target - x.on, nominal - x.on, target,
                       bestEnd ? ", the note's end" : "", bestAcc ? ", the band's accent" : "");
      }
      for (ModalPlayer* mp : players) mp->setRevPlan(plan);
      if (!plan.empty())
        std::fprintf(stderr, "    reverse-cymbal %2d: %zu swells timed to their targets (%d at the note's end, %d onto the band's accent)\n", ch + 1,
                     plan.size(), toEnd, toAccent);
    }
}

}  // namespace playsong
}  // namespace pajupilli
