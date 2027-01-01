// A step of playing a file (src/midifile.cc playMidiFile, src/playsong.h): the instruments built and calibrated, choirs
// by section, seats, the basses' left hands.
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

#include "accordion.h"
#include "band.h"
#include "bandroom.h"
#include "bassinst.h"
#include "bassplan.h"
#include "basstune.h"
#include "brasssect.h"
#include "calibrate.h"
#include "choir.h"
#include "director.h"
#include "ebass.h"
#include "fretless.h"
#include "guitarinst.h"
#include "harmonium.h"
#include "heard.h"
#include "instrument.h"
#include "jazzguitar.h"
#include "knob.h"
#include "performer.h"
#include "popmode.h"
#include "rng.h"
#include "steelplate.h"
#include "vmath.h"

namespace pajupilli {
namespace playsong {

void buildEnsembles(PlaySong& play) {
  auto& room = play.room;
  auto& song = play.song;
  auto& parts = play.parts;
  auto& dir = play.dir;
  auto& riffHeard = play.riffHeard;
  auto& bassPart = play.bassPart;
  auto& windPart = play.windPart;
  auto& synthPart = play.synthPart;
  auto& freePlan = play.freePlan;
  auto& recordRoom = play.recordRoom;
  auto& guitarTunings = play.guitarTunings;
  auto& bassTunings = play.bassTunings;
  auto& riffPlans = play.riffPlans;
  auto& bassOrns = play.bassOrns;
  auto& drumRoom = play.drumRoom;
  auto& drumsBack = play.drumsBack;
  auto& cals = play.cals;
  auto& saidBack = play.saidBack;
  auto& fileWet = play.fileWet;
  auto& fileChorus = play.fileChorus;
  const std::string& path = play.path;
  const bool verbose = play.verbose;
  static const double kTail = std::getenv("PJ_PLAY_TAIL") ? std::atof(std::getenv("PJ_PLAY_TAIL")) : 1.5;  // s
  static const double kPadTail = std::max(kTail, knob("PJ_PLAY_PADTAIL", 4.0));
  auto bassTuningOf = [&](int id) { auto it = bassTunings.find(id); return it == bassTunings.end() ? BassTuning() : it->second; };
  for (auto& [id, p] : parts) {
    if (!cals.count(p.inst)) {
      std::fprintf(stderr, "  calibrating the %s...\n", p.inst->name);
      cals[p.inst].reset(new Calibration(knob("PJ_NOCAL", 0) != 0 ? Calibration() : calibrate(*p.inst, 440, nullptr)));
    }
    static const int kMaxVoices = std::getenv("PJ_PLAY_VOICES") ? std::atoi(std::getenv("PJ_PLAY_VOICES")) : 32;
    const int poly = std::min(p.maxPoly, kMaxVoices);
    Ensemble::shareStrings(true);  // (a file's string parts: one string orchestra, src/stringsect.cc)
    // (The riff guitarist dry and close: the cabinet's microphone, no hall (PJ_RIFF_ROOM=0: the band's
    // room). Behind it a plate (PJ_RIFF_PLATE dB, _PLATE_T60 s,
    // _PLATE_PRE ms) and one tap (PJ_RIFF_SLAP dB, _SLAPMS); a short live room (PJ_RIFF_LIVE dB, off). -99: none.)
    const bool closeUp = riffPlans.count(id) && room && (recordRoom.studio ? !popPiece() : room->volume > 150) && knob("PJ_RIFF_ROOM", 1) > 0;
    bool windLine = false;
    if (auto wp = windPart.find(id); wp != windPart.end() && knob("PJ_WIND_ONE", 1) > 0) {
      const BassVoices wv = bassVoices(wp->second);
      windLine = wv.chords <= 0.02 && wv.held <= 0.02;
      if (poly > 1 && p.maxHeld > 1)
        std::fprintf(stderr, "  %s %2d: %s (chords %.1f %%, held together %.1f %%)\n", p.inst->name, id / 128 + 1,
                     windLine ? "one player's line, its overlaps slurred" : "several players", 100 * wv.chords, 100 * wv.held);
    }
    // A synthesizer's one line comes from one place: its voices (a new one a note, the tails ringing in the others) had a seat
    // each, and a melody walked across the stage. Its overlaps are a keyboard's legato and count for nothing; a part with chords
    // keeps its voices' places (PJ_SYNTH_SEAT=0: every part, as before 2026-12-30).
    bool synthLine = false;
    if (auto sp = synthPart.find(id); sp != synthPart.end() && knob("PJ_SYNTH_SEAT", 1) > 0) {
      const BassVoices sv = bassVoices(sp->second);
      synthLine = sv.chords <= 0.02;
      if (poly > 1)
        std::fprintf(stderr, "  %s %2d: %s (chords %.1f %%)\n", p.inst->name, id / 128 + 1, synthLine ? "one line, from one place" : "chords, its voices spread", 100 * sv.chords);
    }
    // The lead singer in a room up to twice the band's (src/bandroom.h; PJ_SINGER_ROOM).
    RoomSpec sungRoom;
    bool sung = false;
    if (recordRoom.studio && id / 128 != 9 && std::strcmp(p.inst->name, "voice-lead") == 0 && knob("PJ_SINGER_ROOM", 2.0) > 1) {
      int prog[16] = {};
      std::vector<double> on;
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) prog[e.status & 15] = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) == id / 128 && prog[e.status & 15] == id % 128) on.push_back(e.t);
      }
      std::sort(on.begin(), on.end());
      double secs = 0;
      int steps = 0;  // (within phrases; notes sung together are one)
      for (size_t i = 1; i < on.size(); ++i)
        if (on[i] - on[i - 1] > 0.04 && on[i] - on[i - 1] < 2) { secs += on[i] - on[i - 1]; ++steps; }
      double times = 1;
      sungRoom = singerRoom(recordRoom, secs > 0 ? steps / secs : 0, &times);
      sung = times > 1.01;
      if (sung)
        std::fprintf(stderr, "  (the lead singer, %.1f notes a second: in a room %.2f times the band's (%.0f m3, %.2f s))\n", secs > 0 ? steps / secs : 0.0, times, sungRoom.volume, sungRoom.rt60);
    }
    // The floating parts of a pop or rock record in a room up to 2.5 times the band's (the owner, 2026-12-05: "pads and
    // lead instruments for pop and rock ... about 2.5x larger space to reverberate (while bass/drums benefit from the
    // smaller hall)"; "they can have a bias to go to the reverby state, but if they are punchy, short, and
    // arpeggio-like, tied to the rhythm section, then perhaps they belong to the band room -- if they are floaty,
    // then to the longer reverb"; src/bandroom.h widerRoom; PJ_PADLEAD_ROOM, 2.5; 1: the band's). Who may float: the
    // strings and ensembles, choirs and synth voices, brass, reeds and pipes, the synth leads, pads and effects (not
    // the basses, the bass and lead (88), drums, keyboards, guitars, the struck and ethnic). Each part is read by
    // the director: short (the note heard at a typical moment, its length-weighted median: whole under 0.25 s,
    // none from 0.9 s), on the drums (its onsets within 30 ms of a drum stroke: none under 30 %, whole from 70 %),
    // busy (its onsets a second while it sounds: none under 2, whole from 5): the band's share short x (the larger
    // of on-the-drums and busy); the rest of the way to 2.5, by degrees (a room between: no switch).
    RoomSpec padRoom;
    bool padWide = false, padHairpin = false;
    double padShare = 0;
    if (static const double kPadLead = std::clamp(knob("PJ_PADLEAD_ROOM", 2.5), 1.0, 4.0);
        kPadLead > 1.01 && recordRoom.studio && room && id / 128 != 9 && !sung && !closeUp) {
      const int prog = id % 128;
      // (GM 88, the bass and lead, as a lead where it plays one: its median key C4 or higher)
      const bool highBassLead = prog == 87 && partMedianKey(song, id / 128, prog) >= 60;
      const bool may = (prog >= 40 && prog <= 54 && prog != 45 && prog != 46 && prog != 47) || (prog >= 56 && prog <= 86) ||
                       (prog >= 88 && prog <= 103) || highBassLead;
      if (may) {
        int prg[16] = {};
        std::vector<double> drums, on;
        std::vector<std::pair<double, double>> notes;  // (onset, length)
        std::map<int, double> open;
        for (const Event& e : song.ev) {
          const int k = e.status & 0xf0, c = e.status & 15;
          if (k == 0xc0) prg[c] = e.a;
          if (c == 9) { if (k == 0x90 && e.b > 0) drums.push_back(e.t); continue; }
          if (c != id / 128 || prg[c] != prog || (k != 0x90 && k != 0x80)) continue;
          if (k == 0x90 && e.b > 0) {
            open[e.a] = e.t;
            if (on.empty() || e.t - on.back() > 0.04) on.push_back(e.t);
          } else if (auto o = open.find(e.a); o != open.end()) {
            notes.push_back({o->second, e.t - o->second});
            open.erase(o);
          }
        }
        std::sort(drums.begin(), drums.end());
        std::sort(on.begin(), on.end());
        // (the note heard at a typical moment: the length-weighted median)
        std::vector<double> len;
        double total = 0;
        for (auto& [t, l] : notes) { len.push_back(l); total += l; }
        std::sort(len.begin(), len.end());
        double heard = 0, acc = 0;
        for (double l : len)
          if ((acc += l) >= total / 2) { heard = l; break; }
        // (the time it sounds: its notes' spans joined; its onsets on a drum stroke)
        std::sort(notes.begin(), notes.end());
        double sounding = 0, until = -1;
        for (auto& [t, l] : notes) {
          const double e = t + std::max(l, 0.1);
          if (t >= until) sounding += e - t;
          else if (e > until) sounding += e - until;
          until = std::max(until, e);
        }
        int hit = 0;
        for (double t : on) {
          auto it = std::lower_bound(drums.begin(), drums.end(), t - 0.03);
          hit += it != drums.end() && *it <= t + 0.03;
        }
        const double onDrums = on.empty() ? 0 : double(hit) / on.size();
        const double busy = sounding > 0 ? on.size() / sounding : 0;
        auto rampv = [](double x, double a, double b) { return std::clamp((x - a) / (b - a), 0.0, 1.0); };
        // (a choir or a voice (GM 53-55, the choir pad 92) always floats, whatever its rhythm, very reverberant: the
        // owner, 2026-12-06, "the choir sound (female voice sound) should be very reverberant")
        static const bool kChoirWet = knob("PJ_CHOIR_WET", 1) > 0;
        // (and a wind singing a line, as the voice does: a flute, an oboe, a trumpet, a saxophone... (GM 57-61, 65-80), one
        // note at a time (at most a tenth of its onsets chords): "it could also be a flute, oboe, trumpet, saxophone or
        // similar in rock/pop music and have similar exception to reverberation"; a section's chords read as the rest)
        const bool windLine = ((prog >= 56 && prog <= 60) || (prog >= 64 && prog <= 79)) && !on.empty() &&
                              notes.size() <= 1.1 * on.size();
        const bool voices = kChoirWet && ((prog >= 52 && prog <= 54) || prog == 91 || windLine);
        const double band = voices ? 0.0 : (1 - rampv(heard, 0.25, 0.9)) * std::max(rampv(onDrums, 0.3, 0.7), rampv(busy, 2, 5));
        const double times = std::pow(kPadLead, 1 - band);
        double wetDb = 0, ownT60 = 0, roomTimes = 1;
        if (times > 1.01) {
          // (the synth leads (GM 81-87) in a room PJ_LEAD_ROOM (2) times larger again, PJ_LEAD_WETDB (3) dB wetter: the
          // owner, 2026-12-05, "make the room twice as big for the saw lead and make it more wet again"; by the same share)
          const double share = std::log(times) / std::log(kPadLead);
          padShare = share;
          padHairpin = !(prog >= 80 && prog <= 87) && !windLine;  // (the choir, the strings, the pads: not a lead's or a wind's line)
          const bool synthLead = ((prog >= 80 && prog <= 86) || highBassLead) && !leadPlaysChords(song, id / 128, prog);
          static const double kLeadRoom = std::clamp(knob("PJ_LEAD_ROOM", 2.0), 1.0, 4.0), kLeadWet = knob("PJ_LEAD_WETDB", 3.0);
          roomTimes = times;
          padRoom = widerRoom(recordRoom, roomTimes);
          // (its reverberation louder with its size: the part further from the microphones, the direct sound against
          // the room PJ_PADLEAD_WETDB dB lower at the full 2.5, by the log of the size, the part's level kept (the
          // room's microphone gain holds the sum); the owner, 2026-12-05: "the level of the reverb could also be 3 db
          // higher for the larger space", "you can just move those instruments further away from the listener")
          static const double kWetDb = knob("PJ_PADLEAD_WETDB", 3.0);
          wetDb = kWetDb * share;
          padRoom.listener *= std::pow(10.0, wetDb / 20);
          // (and PJ_PADLEAD_FARTHER m further at the full 2.5, by the same share: the owner, 2026-12-05, "move the
          // microphones another 1.5 meters further away for this use", then "still, make them 3 meters further away")
          static const double kFarther = knob("PJ_PADLEAD_FARTHER", 3.0);
          padRoom.listener += kFarther * share;
          // (the floating parts but the synth leads: their microphones PJ_FLOAT_MICS (7) m away at the full share, the
          // owner, 2026-12-06: "go back to 2.5x room for choir and pads and bring microphones to 7 meters")
          static const double kMics = knob("PJ_FLOAT_MICS", 7.0);
          if (!synthLead && kMics > 0) padRoom.listener = widerRoom(recordRoom, times).listener + share * (kMics - widerRoom(recordRoom, times).listener);
          // (within the room: the microphones at most 1 m from its far wall, the stage's line 3 m or a fifth of its length
          // from the front: src/room.cc's shoebox, 2.604 : 2.134 : 1)
          const double len = 2.134 * 1.22 * std::cbrt(padRoom.volume / (2.134 * 1.22 * 2.134));
          padRoom.listener = std::min(padRoom.listener, len - 1.1 - std::min(3.0, 0.2 * len));
          // (a choir, a voice, a wind's line: PJ_CHOIR_MICS (9) m from the microphones at the full share, past what the
          // room's length allows on the stage's depth behind its line (RoomSpec::back); the owner, 2026-12-06: "let's try
          // without making it more wet, but moving microphones 9 meters away")
          static const double kChoirMics = knob("PJ_CHOIR_MICS", 9.0);
          if (voices && kChoirMics > 0) {
            const double base = widerRoom(recordRoom, times).listener, want = base + share * (kChoirMics - base);
            const double ys = std::min(3.0, 0.2 * len);
            padRoom.listener = std::min(want, len - 1.1 - ys);
            padRoom.back = std::clamp(want - padRoom.listener, 0.0, ys - 0.6);
          }
          // (its reverberation outlasting its own release, to be heard over it: x PJ_PADLEAD_OVER (2) its own 60 dB,
          // at most 2.2 s, by the same share; the room as large, its surfaces harder. The owner: "lead saw feels like
          // it doesn't get the reverb": its release ~1.1 s against the room's 0.76 s)
          static const double kOver = knob("PJ_PADLEAD_OVER", 2.0);
          if (kOver > 0) {
            ownT60 = ownReleaseT60(*p.inst);
            const double want = std::min(2.2, kOver * ownT60);
            if (want > padRoom.rt60) padRoom.rt60 += share * (want - padRoom.rt60);
          }
          if (synthLead && kLeadRoom > 1) {
            // (a synth lead: the room x PJ_LEAD_ROOM again, its decay by the rooms' law of volume (x 2^0.455), and the
            // part so far that its direct sound against the room is PJ_LEAD_WETDB lower than in the room before: the
            // direct over the reverberant ~ V / (T r^2), so a room twice as large at one distance is no wetter. The
            // distance from the microphones as far as the room allows, the rest the stage's depth behind its line
            // (RoomSpec::back, to 0.6 m from the front wall).)
            const double x = std::pow(kLeadRoom, share), v0 = padRoom.volume, t0 = padRoom.rt60;
            const double r0 = padRoom.listener;
            padRoom.volume *= x;
            padRoom.rt60 *= std::pow(x, 0.455);
            roomTimes *= x;
            const double r1 = r0 * std::sqrt(padRoom.volume * t0 / (v0 * padRoom.rt60) * std::pow(10.0, kLeadWet * share / 10));
            const double ln = 2.134 * 1.22 * std::cbrt(padRoom.volume / (2.134 * 1.22 * 2.134)), ys = std::min(3.0, 0.2 * ln);
            padRoom.listener = std::min(r1, ln - 1.1 - ys);
            padRoom.back = std::clamp(r1 - padRoom.listener, 0.0, ys - 0.6);
            wetDb += 10 * std::log10(v0 * padRoom.rt60 * std::pow(padRoom.listener + padRoom.back, 2) / (padRoom.volume * t0 * r0 * r0));
          }
          // (and wetter than its distance can make it: the room's reflections and reverberation PJ_LEAD_WETX (7) times
          // the power against its direct sound, the direct as it was; the owner, 2026-12-05, of the intro's lead: "its release
          // is still not reverberating enough, perhaps just 7x the wet sound in relation to the dry sound")
          // (the choir's and the voices': first asked of the intro's lead, meant for the choir: "ah, perhaps it is the
          // choir sound that I am thinking of"; PJ_LEAD_WETX for the synth leads too, 1: not)
          static const double kChoirWetX = std::max(1.0, knob("PJ_CHOIR_WETX", 1.0)), kLeadWetX = std::max(1.0, knob("PJ_LEAD_WETX", 1.0));
          padRoom.wetRatio = std::pow(voices ? kChoirWetX : kLeadWetX, share);
          // (its decay at least PJ_LEAD_RT (2.5 s), by the same share: a short release's room (the intro's bass and lead,
          // 0.42 s: 1.15 s) heard as distance, not as reverberation)
          static const double kChoirRt = knob("PJ_CHOIR_RT", 2.5), kLeadRt = knob("PJ_LEAD_RT", 2.5);
          const double rtLeast = voices ? kChoirRt : kLeadRt;
          if (rtLeast > padRoom.rt60) padRoom.rt60 += share * (rtLeast - padRoom.rt60);
          padWide = true;
          padRoom.floating = true;
        }
        std::fprintf(stderr, "  (%s %d: notes heard %.2f s, %.0f %% on the drums, %.1f a second: %s (%.2f times the band's room, %.0f m3, %.2f s (its own release %.2f s), %.1f m from the microphones: the direct sound against the room %+.1f dB from the band's))\n",
                     p.inst->name, id / 128 + 1, heard, 100 * onDrums, busy,
                     band > 0.8 ? "with the band" : band > 0.2 ? "between the band and the floating parts" : "floating",
                     roomTimes, padWide ? padRoom.volume : recordRoom.room.volume, padWide ? padRoom.rt60 : recordRoom.room.rt60,
                     ownT60,
                     padWide ? padRoom.listener + padRoom.back : recordRoom.room.listener,
                     padWide ? [&] {  // (the direct sound over the reverberant, ~ V / (T r^2), against the band's room's)
                       const RoomSpec& b = recordRoom.room;
                       const double r = padRoom.listener + padRoom.back;
                       return 10 * std::log10(padRoom.volume / (padRoom.rt60 * r * r) / (b.volume / (b.rt60 * b.listener * b.listener)) / padRoom.wetRatio);
                     }() : 0.0);
      }
    }
    // (a solo bowed part the director gives to a few players or a section: src/stringsect.cc initBowed)
    if (p.bowedRead && p.bowed.kind != BowedChoice::kOne) {
      const std::string n = p.inst->name;
      Ensemble::BowedSeats seats;
      const int prefer = n == "viola" ? 0 : n == "cello" || n == "contrabass" ? -1 : 1;
      if (p.bowed.kind == BowedChoice::kFew) {
        seats.players = std::max(2, p.bowed.players);
        seats.maxDiv = seats.players;
        seats.fixedMix = true;
        seats.gain = 1;
        seats.gap = 0.8;
      } else {
        // (a section: the string orchestra's violins and violas (src/stringsect.cc), a chamber
        // orchestra's four cellos, three double basses; dividing as the orchestra's sections do)
        seats.players = p.bowed.players > 1 ? p.bowed.players : n == "viola" ? 6 : n == "cello" ? 4 : n == "contrabass" ? 3 : 12;
        seats.maxDiv = n == "viola" || n == "cello" ? 3 : n == "contrabass" ? 2 : 4;
        seats.fixedMix = false;
        seats.gain = float(knob("PJ_SOLO_SECTION_GAIN", 1.41));
        // (an orchestra's section by its size, the gain's 1.41 being four players': x (players / 4)^PJ_ORCH_SECTION_POW
        // (0.25: twelve violins 2.4 dB over four, half of the 4.8 dB their powers add); the section evened to one
        // player's level otherwise)
        if (p.bowed.orchestra) seats.gain *= float(std::pow(seats.players / 4.0, knob("PJ_ORCH_SECTION_POW", 0.25)));
        seats.gap = 0.45;
      }
      seats.prefer = prefer;
      Ensemble::bowedNext(seats);
    }
    // The reed organ's registration by the piece (Vibrato.md: "the céleste drawn by plan in slow pieces"): a
    // slow part of held notes (at most 1.5 begun a second, half its notes 0.9 s or longer) draws the Voix
    // céleste over the Cor anglais, its rows beating slowly; the rest the default 8' + 8' (PJ_HARM_PLAN 0: always).
    if (harmoniumInstrument(*p.inst) && knob("PJ_HARM_PLAN", 1) > 0 && !std::getenv("PJ_HARM_REG")) {
      int prog[16] = {};
      std::vector<double> on, len;
      double start[128];
      std::fill(start, start + 128, -1.0);
      for (const Event& e : song.ev) {
        const int k = e.status & 0xf0, c = e.status & 15;
        if (k == 0xc0) prog[c] = e.a;
        if (c != id / 128 || prog[c] != id % 128 || (k != 0x90 && k != 0x80)) continue;
        if (k == 0x90 && e.b > 0) {
          if (on.empty() || e.t - on.back() > 0.04) on.push_back(e.t);
          start[e.a] = e.t;
        } else if (start[e.a] >= 0) {
          len.push_back(e.t - start[e.a]);
          start[e.a] = -1;
        }
      }
      const double span = on.size() > 1 ? on.back() - on.front() : 0;
      const double rate = span > 0 ? (on.size() - 1) / span : 0;
      double median = 0;
      if (!len.empty()) {
        std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
        median = len[len.size() / 2];
      }
      const bool celeste = !len.empty() && rate <= 1.5 && median >= 0.9;
      harmoniumNextRegistration(celeste ? "celeste" : "default");
      std::fprintf(stderr, "  (the reed organ %d: %.1f chords a second, half its notes %.1f s or longer: %s)\n", id / 128 + 1, rate, median,
                   celeste ? "the Voix celeste drawn" : "Cor anglais and Basson, 8' + 8'");
    }
    // The accordion's register by the piece (Vibrato.md: "the musette by style (dry for jazz and classical)"): jazz,
    // an orchestra, a Baroque piece without drums draw it dry (8' in the cassotto + 4', no beating); the rest the
    // musette (PJ_ACC_PLAN 0: always the musette; PJ_ACC_REG wins).
    if (std::strcmp(p.inst->name, "accordion") == 0 && knob("PJ_ACC_PLAN", 1) > 0 && !std::getenv("PJ_ACC_REG")) {
      bool hasDrums = false;
      for (auto& [pid, pp] : parts) hasDrums = hasDrums || pid / 128 == 9;
      const bool baroque = dir.acts && dir.style == Direction::kBaroque && !hasDrums;
      const bool dry = jazzPiece() || dir.conducted > 0 || baroque;
      accordionNextRegister(dry ? "dry" : "musette");
      std::fprintf(stderr, "  (the accordion %d: %s)\n", id / 128 + 1,
                   dry ? (jazzPiece() ? "jazz: dry, 8' + 4'" : dir.conducted > 0 ? "an orchestra: dry, 8' + 4'" : "Baroque: dry, 8' + 4'") : "the musette");
    }
    const RoomSpec* baseRoom = closeUp ? findRoom("dry") : drumsBack && id / 128 == 9 ? &drumRoom : sung ? &sungRoom : padWide ? &padRoom : room;
    RoomSpec seatedRoom = baseRoom ? *baseRoom : RoomSpec{};
    if (baseRoom && baseRoom->volume > 0 && knob("PJ_STAGE_SEATS", 1) > 0 && id / 128 != 9) {
      int melodic = 0, violins = 0, vlnBefore = 0;
      for (const auto& [pid, pp] : parts) {
        if (pid / 128 == 9) continue;
        ++melodic;
        if (std::strcmp(pp.inst->name, "violin") == 0) {
          ++violins;
          if (pid < id) ++vlnBefore;
        }
      }
      if (melodic >= 2) {
        // (PJ_STAGE_SEATS, 1: OrchestraConfiguration.md seating across the stage: European antiphonal
        // layout for Classical/Romantic orchestras with Violin I & II, American/quartet layout otherwise;
        // harp left behind violins, woodwinds centre, horns left, heavy brass right, timpani centre-left.
        // 0: all parts at centre x = 0 as before.)
        const bool euro = violins >= 2 && (pieceEra() == 2 || pieceEra() == 3) && melodic >= 5;
        const double half = baseRoom->volume >= 8000 ? 4.0 : 2.6;
        const std::string nm = p.inst->name;
        // (a jazz band's rhythm section as a combo stands, not an orchestra: the bass beside the bass drum, the piano across from it.
        // PJ_COMBO_SEATS 0: the bass out at the contrabasses' place, the piano in the middle)
        static const bool kCombo = knob("PJ_COMBO_SEATS", 1) > 0;
        const bool combo = kCombo && jazzBandFile() && !gOrchestraFile;
        double sx = 0.0;
        if (combo && nm == "double-bass") sx = knob("PJ_COMBO_BASS_X", 0.6);
        else if (combo && nm.find("-piano") != std::string::npos) sx = knob("PJ_COMBO_PIANO_X", -0.5);
        else if (nm == "violin") sx = vlnBefore == 0 ? -0.85 * half : (euro ? 0.85 : -0.35) * half;
        else if (nm == "viola") sx = (euro ? -0.20 : 0.25) * half;
        else if (nm == "cello") sx = (euro ? 0.50 : 0.80) * half;
        else if (nm == "contrabass" || nm == "double-bass") sx = (euro ? -0.95 : 0.95) * half;
        else if (nm == "harp") sx = -0.70 * half;
        else if (nm == "flute" || nm == "piccolo" || nm == "alto-flute" || nm == "baroque-flute") sx = -0.22 * half;
        else if (nm == "oboe" || nm == "english-horn") sx = 0.18 * half;
        else if (nm == "clarinet" || nm == "bass-clarinet") sx = -0.14 * half;
        else if (nm == "bassoon" || nm == "contrabassoon") sx = 0.24 * half;
        else if (nm == "horn") sx = -0.60 * half;
        else if (nm == "trumpet" || nm == "muted-trumpet") sx = 0.50 * half;
        else if (nm == "trombone") sx = 0.65 * half;
        else if (nm == "tuba") sx = 0.78 * half;
        else if (nm == "timpani") sx = -0.15 * half;
        else if (nm == "celesta" || nm == "glockenspiel" || nm == "xylophone" || nm == "marimba" || nm == "tubular-bells") sx = -0.50 * half;
        seatedRoom.stageX = sx;
      }
    }
    if (const auto w = fileWet.find(id / 128); w != fileWet.end() && baseRoom && baseRoom->volume > 0 && p.inst->circuit() && w->second != 0) {
      seatedRoom.wetRatio *= std::pow(10.0, w->second / 10);
      std::fprintf(stderr, "  (%s %d: the file's reverb send: its room %+.1f dB)\n", p.inst->name, id / 128 + 1, w->second);
    }
    p.ens.reset(new Ensemble(*p.inst, *cals[p.inst], poly, verbose, baseRoom ? &seatedRoom : nullptr, windLine || synthLine ? 1 : 0));
    if (const auto w = fileChorus.find(id / 128); w != fileChorus.end() && p.inst->circuit() && std::strcmp(p.inst->family, "bass") != 0 &&
        std::strcmp(p.inst->family, "drum") != 0 && std::strcmp(p.inst->family, "tom") != 0) {
      p.ens->eachPlayer([&](Performer& pf) { pf.soundController(93, w->second); });
      std::fprintf(stderr, "  (%s %d: the file's chorus send %.0f)\n", p.inst->name, id / 128 + 1, w->second);
    }
    // (a floating part sings in hairpins, not note by note: the owner, 2026-12-06, "in this mode the choir and strings
    // should sing with hairpins instead of 'midi notes' with sudden velocity changes making the amplitude 'jerky', more
    // more more phrasing and continuity and continued lines"; PJ_HAIRPIN 1, 0: the keys as written)
    if (static const bool kHairpin = knob("PJ_HAIRPIN", 1) > 0; kHairpin && padWide && padHairpin && padShare > 0 && id / 128 != 9) {
      p.hairpinVel = partMedianVel(song, id / 128, id % 128);
      p.hairpinShare = padShare;
      std::fprintf(stderr, "  (%s %d: sung in hairpins: its keys at %d (%.0f %%), its line %.2f times as deep, the file's fader eased)\n", p.inst->name,
                   id / 128 + 1, p.hairpinVel, 100 * padShare, 1 + (knob("PJ_HAIRPIN_DEPTH", 1.5) - 1) * padShare);
    }
    Ensemble::bowedNext(Ensemble::BowedSeats());
    harmoniumNextRegistration("");
    accordionNextRegister("");
    if (p.bowedRead && p.bowed.kind == BowedChoice::kOne && p.ens->size() > 0)
      if (auto* bp = dynamic_cast<BowPlayer*>(&p.ens->player(0))) {
        // (no notes together: every key as before; chords: the director's plan alone)
        bp->setDoubleStops(p.bowed.chords ? 1 : 0);
        p.ens->compass().chordMoved += p.bowMoved;
        p.ens->compass().chordDropped += p.bowDropped;
      }
    // (a wind player's line: its overlaps slurs, its tails in its own seat; a chord's notes still get players of their own)
    if (windLine) p.ens->setMono(true);
    if (auto gt = guitarTunings.find(id); gt != guitarTunings.end())  // (the director's tuning and capo: the strings rebuilt)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(q))) gp->setTuning(gt->second);
        else if (auto* jp = dynamic_cast<JazzGuitarPlayer*>(&p.ens->player(q))) jp->setTuning(gt->second);
      }
    if (auto bt = bassTunings.find(id); bt != bassTunings.end()) {  // (the director's bass tuning: the strings rebuilt, the low B reached)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (auto* bp = dynamic_cast<BassLinePlayer*>(&p.ens->player(q))) bp->setBassTuning(bt->second);
        else if (auto* fp = dynamic_cast<FretlessBassPlayer*>(&p.ens->player(q))) fp->setBassTuning(bt->second);
      }
      p.ens->setReach(bt->second.open[0], p.inst->hi + p.inst->transpose);
    }
    if (auto bp = bassPart.find(id); bp != bassPart.end()) {
      const BassVoices bv = bassVoices(bp->second);
      p.ens->setMono(bv.mono);
      std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, id / 128 + 1, bv.why.c_str());
    }
    if (drumsBack && id / 128 == 9 && !saidBack && p.ens->mainRoom()) {
      saidBack = true;
      const int direct = int(std::lround(100 * p.ens->mainRoom()->directShare()));
      std::fprintf(stderr, "  the drums: %.1f m behind the band: direct %d %%, reverberant %d %% (a drum of level trim 1; a trimmed-up one less reverberant); the grand's room mics hear them\n", drumRoom.back, direct, 100 - direct);
    }
    if (closeUp) {
      SteelPlate::Spec ps;
      ps.fs = kRate;
      ps.t60 = knob("PJ_RIFF_PLATE_T60", 0.8);
      ps.preDelay = 1e-3 * knob("PJ_RIFF_PLATE_PRE", 32);
      // (The owner: 12 % to an 800 ms reverb, 5 % to a tap delay; its time the song's sixteenth, brought within
      // 80 .. 160 ms: a repeat on the grid of the dead hits.)
      ps.sendDb = knob("PJ_RIFF_PLATE", -18.4);
      ps.slapDb = knob("PJ_RIFF_SLAP", -26);
      {
        std::vector<double> len;
        for (const Song::Tempo& x : song.tempo) len.push_back(x.len);
        double tap = 0.1;
        if (!len.empty()) {
          std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
          tap = len[len.size() / 2] / 4;
          while (tap > 0.16) tap /= 2;
          while (tap < 0.08) tap *= 2;
        }
        ps.slap = 1e-3 * knob("PJ_RIFF_SLAPMS", 1e3 * tap);
      }
      if (ps.sendDb > -90 || ps.slapDb > -90) p.plate.reset(new SteelPlate(ps));
      SteelPlate::Spec lr;
      lr.fs = kRate;
      lr.t60 = 0.35;
      lr.preDelay = 0.008;
      lr.lowHz = 200;
      lr.highHz = 4000;
      lr.sendDb = knob("PJ_RIFF_LIVE", -99);
      if (lr.sendDb > -90) p.live.reset(new SteelPlate(lr));
    }
    p.ens->setKeepTails(std::strcmp(p.inst->family, "pad") == 0 || std::strcmp(p.inst->family, "fx") == 0 ? kPadTail : kTail);
    p.ens->setVelocityGain(true);
    p.gmGain = float(fastPow(10.0, gmLevelDb(p.inst->name) / 20));
    // (a jazz trio's double bass, PJ_TRIO_BASS_DB: the owner 2026-12-11, "make the double bass in jazz trio (piano, drums,
    // upright bass) -- 3 db louder". A jazz file whose parts are pianos, the double bass and the drums, all three there)
    // (gJazzTrio, from the whole file: a part left out by -only still makes the band)
    if (std::strcmp(p.inst->name, "double-bass") == 0 && gJazzTrio && jazzBandFile()) {
      static const double kTrioBass = knob("PJ_TRIO_BASS_DB", 3);
      if (kTrioBass != 0) {
        p.gmGain *= float(fastPow(10.0, kTrioBass / 20));
        std::fprintf(stderr, "  (a jazz trio: its double bass %+.1f dB)\n", kTrioBass);
      }
    }
    // (the woodwinds in an orchestra: the owner 2026-12-13 on Beethoven's First, II, "in relation to others, I'm thinking
    // flute is 2 db too silent", then "clarinets and oboe also could get 2 db more each"; one player a line, as written:
    // PJ_ORCH_FLUTE_DB, PJ_ORCH_OBOE_DB, PJ_ORCH_CLARINET_DB)
    if (gOrchestraFile) {
      const std::string wn = p.inst->name;
      static const double kOrchFlute = knob("PJ_ORCH_FLUTE_DB", 2), kOrchOboe = knob("PJ_ORCH_OBOE_DB", 2),
                          kOrchClarinet = knob("PJ_ORCH_CLARINET_DB", 2);
      const double wdb = wn == "flute" ? kOrchFlute : wn == "oboe" ? kOrchOboe : wn == "clarinet" ? kOrchClarinet : 0;
      if (wdb != 0) {
        p.gmGain *= float(fastPow(10.0, wdb / 20));
        std::fprintf(stderr, "  (an orchestra: its %s %+.1f dB)\n", wn.c_str(), wdb);
      }
    }
    // (the upright in a jazz band, the trio's too: the owner 2026-12-12, "upright bass can be 0.5 db lower in volume";
    // 2026-12-13, "make jazz upright 0.5 db less loud": -1; PJ_JAZZ_BASS_DB)
    if (std::strcmp(p.inst->name, "double-bass") == 0 && jazzBandFile()) {
      static const double kJazzBass = knob("PJ_JAZZ_BASS_DB", -1.0);
      if (kJazzBass != 0) p.gmGain *= float(fastPow(10.0, kJazzBass / 20));
    }
    if (p.bowedRead && p.bowed.kind != BowedChoice::kOne)
      std::fprintf(stderr, "  channel %2d: %s (%d at once; %s)\n", id / 128 + 1, p.inst->name, p.maxHeld,
                   p.bowed.kind == BowedChoice::kFew ? strf("%d players", p.bowed.players).c_str() : "its section");
    else if (p.inst->oneVoice() && p.maxHeld > 1 && id / 128 != 9 && std::strcmp(p.inst->name, "voice-lead") == 0 &&
             knob("PJ_SINGER", 1) > 0 && knob("PJ_SINGER_HARMONY", 3) > 0)
      std::fprintf(stderr, "  channel %2d: %s (%d at once: one singer; the lower notes of what begins together, harmony singers)\n", id / 128 + 1, p.inst->name, p.maxHeld);
    else if (p.inst->oneVoice())
      std::fprintf(stderr, "  %s %2d: %s (%d at once, one voice)\n", id / 128 == 9 ? "drums  " : "channel", id / 128 + 1,
                   p.inst->name, p.maxHeld);
    else
      std::fprintf(stderr, "  %s %2d: %s (%d held at once; %d voices for their tails)\n", id / 128 == 9 ? "drums  " : "channel",
                   id / 128 + 1, p.inst->name, p.maxHeld, poly);
  }
  // A part-song's choir (PJ_CHOIR_SECTIONS, on): the choir channels that each sing one line (at
  // most two notes at once) are its voice parts. Each is named by its median pitch, the nearest of
  // the soprano's (A4), the alto's (D4), the tenor's (G3) and the bass's (C3): two lines on one
  // name a divided part (SSAATTBB: the second sopranos the mezzos, the first basses the
  // baritones). Each sings with its own section alone, standing in its own block, from the left
  // the highest line to the right the lowest: the harmony laid out across the stage.
  if (knob("PJ_CHOIR_SECTIONS", 1) > 0) {
    std::vector<std::pair<double, int>> lines;  // (median key, part id)
    std::map<int, std::vector<int>> keysOf;
    int pg[16] = {};
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ech] = e.a;
      if (kind == 0x90 && e.b > 0) keysOf[ech * 128 + pg[ech]].push_back(e.a);
    }
    for (auto& [id, p] : parts) {
      // (not the lead voice: a few singers of the choir, not a section of it)
      if (id / 128 == 9 || std::strcmp(p.inst->family, "choir") != 0 || p.maxHeld > 2 || choirVariant(*p.inst).singers > 0) continue;
      std::vector<int>& k = keysOf[id];
      if (k.empty()) continue;
      std::nth_element(k.begin(), k.begin() + k.size() / 2, k.end());
      lines.push_back({double(k[k.size() / 2]), id});
    }
    if (lines.size() >= 2) {
      std::stable_sort(lines.begin(), lines.end(), [](auto& a, auto& b) { return a.first > b.first; });
      static const int kCentre[4] = {69, 62, 55, 48};  // S A T B
      const int n = int(lines.size());
      std::vector<int> group(n);
      for (int i = 0; i < n; ++i) {
        int g = 0;
        for (int j = 1; j < 4; ++j)
          if (std::fabs(lines[i].first - kCentre[j]) < std::fabs(lines[i].first - kCentre[g])) g = j;
        group[i] = i ? std::max(g, group[i - 1]) : g;  // (never above the line over it)
      }
      // (four lines are SATB, eight SSAATTBB, however they are voiced)
      if (n == 4 || n == 8)
        for (int i = 0; i < n; ++i) group[i] = i * 4 / n;
      std::string named = "  (the choir in sections, from the left:";
      for (int i = 0; i < n; ++i) {
        const bool upper = i + 1 < n && group[i + 1] == group[i], lower = i > 0 && group[i - 1] == group[i];
        int part = group[i] == 0 ? (lower ? kChoirMezzo : kChoirSoprano)
                 : group[i] == 1 ? kChoirAlto
                 : group[i] == 2 ? kChoirTenor
                 : (upper ? kChoirBaritone : kChoirBass);
        parts[lines[i].second].ens->setChoirRole(part, i, n);
        named += strf(" channel %d %s%s", lines[i].second / 128 + 1, kChoirPart[part].name, i + 1 < n ? "," : ")\n");
      }
      std::fprintf(stderr, "%s", named.c_str());
    }
  }
  // The choir parts that do not sing in sections are one choir (PJ_CHOIR_SHARED, 1; src/choir.cc
  // joinChoir): the aahs, the oohs, the choir pad and the lead voice's few, the same singers.
  // Choir tradition by director style & piece title/names (OrchestraReview Voices #5 & #9):
  // 1 Baroque/Lutheran, 2 Gospel/spiritual, 3 Bulgarian/Balkan, 4 Georgian (non-JI scale).
  {
    int cStyle = dir.style == 1 ? 1 : 0;
    std::string lo;
    const std::string meta = path + " " + song.title + " " + song.names;
    lo.reserve(meta.size());
    for (char c : unaccented(meta)) lo += std::isalpha(uint8_t(c)) ? char(std::tolower(uint8_t(c))) : ' ';
    lo = " " + lo + " ";
    auto hasCh = [&](std::initializer_list<const char*> ws) {
      for (const char* w : ws) if (lo.find(std::string(" ") + w + " ") != std::string::npos) return true;
      return false;
    };
    if (hasCh({"georgian", "kartuli", "krimanchuli", "chakrulo", "shen khar", "tsintskaro"})) cStyle = 4;
    else if (hasCh({"bulgarian", "bulgaria", "bulgares", "bulgare", "balkan", "mystere", "kaval sviri", "polegnala"})) cStyle = 3;
    // (a spiritual, and the hymn "Amazing Grace", are a gospel choir's only with a rhythm section: the concert spiritual
    // and the plain hymn are other schools. PJ_CHOIR_SPIRITUAL 1: always, as before)
    else if (hasCh({"gospel", "oh happy day", "mahalia"}) ||
             (hasCh({"spiritual", "spirituals", "amazing grace"}) &&
              (knob("PJ_CHOIR_SPIRITUAL", 0) > 0 || std::any_of(parts.begin(), parts.end(), [](const auto& q) { return q.first / 128 == 9; })))) cStyle = 2;
    // (the polyphony of the Renaissance: the straighter tone of the Baroque choir)
    else if (hasCh({"palestrina", "tallis", "byrd", "victoria", "lassus", "josquin", "ockeghem", "gesualdo", "sheppard", "taverner", "dufay", "gregorian"})) cStyle = 1;
    {  // (0 too: not the last file's)
      for (auto& [id, p] : parts)
        if (id / 128 != 9 && std::strcmp(p.inst->family, "choir") == 0) p.ens->setChoirStyle(cStyle);
    }
  }
  if (knob("PJ_CHOIR_SHARED", 1) > 0) {
    Ensemble* host = nullptr;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->family, "choir") != 0 || !p.ens->wholeChoir()) continue;
      // (the lead voice sung by its own singer, PJ_SINGER 1: not the choir's few)
      if (std::strcmp(p.inst->name, "voice-lead") == 0 && knob("PJ_SINGER", 1) > 0) continue;
      if (!host) host = p.ens.get();
      else p.ens->joinChoir(*host);
    }
  }
  // The brass section: the part read once with the rest of the song (src/brasssect.h): which
  // section it stands for, and under each onset the song's chord, to voice a sparse part by.
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || !brassSectionInstrument(*p.inst)) continue;
    std::vector<BrassNoteIn> notes;
    std::map<int, std::pair<size_t, int>> on;  // channel * 128 + key -> (its event, the program then)
    int pg[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ech] = e.a;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {i, pg[ech]};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        const Event& o = song.ev[it->second.first];
        notes.push_back({o.t, e.t, long(o.tick), ech, o.a, o.b, it->second.second,
                         ech == id / 128 && it->second.second == id % 128, o.shout});
        on.erase(it);
      }
    }
    p.bplan.reset(new BrassPlan(planBrassSection(notes, song.div, dir.style)));
    p.ens->setBrassMode(p.bplan->mode);
    std::fprintf(stderr, "    (%s)\n", p.bplan->summary.c_str());
  }
  // The plucked double bass: where the bassist slaps (bassinst.h: planBassSlaps).
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || !p.ens || p.ens->size() == 0) continue;
    auto* bp = dynamic_cast<BassPlayer*>(&p.ens->player(0));
    if (!bp || dynamic_cast<BowPlayer*>(bp)) continue;
    std::vector<BassSlapNote> notes;
    int pg[16] = {};
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ech] = e.a;
      if (kind == 0x90 && e.b > 0 && !e.skip && ech == id / 128 && pg[ech] == id % 128 && !e.dead && !e.thump) notes.push_back({long(e.tick), e.a, e.b});
    }
    // The occasions: a crash cymbal (49, 57; the china, 52) within a 32nd of the note, and the
    // other pitched parts' notes from a beat before to a 32nd after it at forte or more (their
    // median velocity 84 as they arrive here, about a file's 96; two notes at least).
    {
      std::vector<long> crash;
      std::vector<std::pair<long, int>> band;  // (tick, velocity)
      for (const Event& e : song.ev) {
        const int ech = e.status & 15;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        if (ech == 9 && (e.a == 49 || e.a == 57 || e.a == 52)) crash.push_back(long(e.tick));
        else if (ech != 9 && ech != id / 128) band.push_back({long(e.tick), e.b});
      }
      const long near = song.div / 8;
      for (BassSlapNote& n : notes) {
        for (const Song::Tempo& x : song.tempo)
          if (x.beat <= double(n.tick) / song.div + 1e-6) n.bpm = 60 / x.len;
        bool c = false;
        for (long t : crash) c |= std::labs(t - n.tick) <= near;
        if (!c) continue;
        std::vector<int> v;
        for (auto& [t, vel] : band)
          if (t >= n.tick - song.div && t <= n.tick + near) v.push_back(vel);
        if (v.size() < 2) continue;
        std::sort(v.begin(), v.end());
        n.crashForte = v[v.size() / 2] >= 84;
      }
    }
    const std::vector<bool> sl = planBassSlaps(notes, song.div, song.barTicks, streamSeed(Stream::kBassSlapPlan, uint32_t(id)));
    std::string at;
    const long barT = song.barTicks ? song.barTicks : 4L * song.div;
    for (size_t i = 0; i < notes.size(); ++i)
      if (sl[i] && p.slaps.insert({notes[i].key, notes[i].tick}).second)
        at += (at.empty() ? " in bars " : ", ") + std::to_string(notes[i].tick / barT + 1);
    // (A slap's snap is heard at once: of the advance it keeps its finger's pull, as long as any
    // other's, and a quarter of the rest (the owner, 2026-11-29; PJ_BASS_SLAP_AHEAD).)
    static const double kSlapAhead = knob("PJ_BASS_SLAP_AHEAD", 0.25);
    bool later = false;
    for (Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) == id / 128 && e.ahead > 0 && p.slaps.count({e.a, long(e.tick)})) {
        const double less = (1 - kSlapAhead) * std::max(0.0, e.ahead - notePull(*p.inst));
        e.t += less;
        e.ahead -= float(less);
        later = true;
      }
    if (later) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (!notes.empty()) std::fprintf(stderr, "    (the bassist slaps %zu of %zu notes%s)\n", p.slaps.size(), notes.size(), at.c_str());
  }
  // The basses' left hands: slurs, slides, scoops (src/bassplan.h).
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || !p.ens || p.ens->size() == 0 || song.div <= 0 || song.tempo.empty()) continue;
    const BassHand hand = bassHand(p.inst->name);
    static const double kDig = knob("PJ_BASS_SLUR_DIG", 1.08);
    if (!hand.any() || !dynamic_cast<SlurringBass*>(&p.ens->player(0))) continue;
    // (The ornaments of a jazz or blues part on the grid (src/bassplan.h) are that part's left hand; in a jazz band's file GM 36 is an upright's
    // line, whose walk does not slide on a fretless.)
    if (bassOrns.count(id) || (hand.fretless && jazzBandFile())) continue;
    std::vector<BassSlurNote> notes;
    std::vector<std::pair<size_t, size_t>> where;  // (each note's events: on, off)
    std::map<int, size_t> on;
    int pg = -1;
    std::vector<RiffBand> band;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != id / 128) continue;
      if (kind == 0xc0) pg = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (e.skip || e.thump || (pg >= 0 ? pg : 0) != id % 128) continue;
        on[e.a] = notes.size();
        notes.push_back({e.t + e.ahead, e.t + e.ahead + 0.2, double(e.tick) / song.div, e.a, e.b, e.dead, e.addedDead, p.slaps.count({e.a, long(e.tick)}) > 0});
        where.push_back({i, size_t(-1)});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it == on.end()) continue;
        notes[it->second].off = e.t + song.ev[where[it->second].first].ahead;
        where[it->second].second = i;
        on.erase(it);
      }
    }
    if (notes.size() < 2) continue;
    for (const RiffHeard& h : riffHeard)
      if (h.ch != id / 128 && h.ch != 9) band.push_back(h.n);
    std::vector<double> quarters;
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    const double barBeats = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    const PlanBassTuning tuned(hand.upright ? BassTuning() : bassTuningOf(id));
    BassPlan bp = planBassSlurs(notes, band, quarters[quarters.size() / 2], barBeats, hand, freePlan);
    if (bp.summary.empty()) continue;
    std::fprintf(stderr, "    (the bassist's left hand: %s)\n", bp.summary.c_str());
    // Their events: a join is heard as the finger moves, not a pull and a bloom after it.
    for (size_t j = 0; j < notes.size(); ++j) {
      const BassStroke& s = bp.strokes[j];
      Event& e = song.ev[where[j].first];
      if (s.how == BassStroke::kSlur || s.how == BassStroke::kSlide) {
        double t = std::max(0.0, notes[j].t - s.lead);
        if (where[j].second != size_t(-1)) t = std::min(t, std::max(e.t, song.ev[where[j].second].t - 0.02));
        e.ahead = float(std::max(0.0, notes[j].t - t));
        e.t = t;
      } else if (s.how == BassStroke::kScoop) {
        const double room = j ? 0.4 * (notes[j].t - notes[j - 1].t) : s.lead;
        const double by = std::min({s.lead, room, e.t});
        e.t -= by;
        e.ahead += float(by);
      }
    }
    for (size_t j = 0; j < notes.size(); ++j) {
      BassStroke s = bp.strokes[j];
      Event& e = song.ev[where[j].first];
      if (s.key >= 0) {  // (a slurred skip: the dead note's key and touch; its finger's pull as any other's)
        e.a = uint8_t(s.key);
        e.dead = e.addedDead = false;
        e.b = uint8_t(std::clamp(int(0.8 * notes[j + 1].vel), 1, 127));
        if (where[j].second != size_t(-1)) song.ev[where[j].second].a = e.a;
      }
      // (The stroke that carries two notes or more is dug in a little.)
      if (s.joins && s.shift == 0 && s.how == BassStroke::kPluck && s.key < 0) e.b = uint8_t(std::clamp(int(std::lround(e.b * kDig)), 1, std::max(int(e.b), 122)));
      if (s.shift != 0 && j + 1 < notes.size()) s.shiftIn = std::max(0.02, song.ev[where[j + 1].first].t - e.t + s.shiftIn);
      if (s.planned()) p.bassStrokes[{e.a, long(e.tick)}] = s;
    }
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
}

}  // namespace playsong
}  // namespace pajupilli
