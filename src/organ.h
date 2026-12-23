// The church organ (research/church_organ.md), every stop built, each key its
// own pipe (src/organpipe.h: the jet and the column's modes), voiced for its
// pitch and calibrated when built, at its place in its division
// (src/organbox.h), every division on a divided chest: the C side on the
// left, the C# side on the right.
//
//   -inst gedackt-8       Schwellwerk Gedackt 8': stopped wood, in two swell
//                         boxes high on the gallery, ~5 m apart (the C side's
//                         box left, the C#'s right), the bass octave offset
//                         along each box's back wall; the swell pedal (the
//                         dynamics knob, the breath) opens both boxes' shutters.
//   -inst rohrgedackt-8   Positiv Rohrgedackt 8': metal with chimneys, in the
//                         Rückpositiv's open case at the gallery rail (its two
//                         halves C left, C# right), nearer the church.
//   -inst principal-8     Hauptwerk Principal 8': open metal, its bass C2..F3
//                         in the façade in front of the main case, the rest on
//                         the Hauptwerk's chest inside it (the C side left, the
//                         C# right); each pipe sounds from its mouth and its top.
//   -inst organ           the stops in PJ_ORGAN_STOPS (principal8, gedackt8,
//                         rohrgedackt8; default the Principal and the Gedackt).
//   -inst gedackt-rohrgedackt  both drawn, the manuals coupled: each key sounds
//                         both, from the boxes and from the rail; the swell box
//                         a little warmer, so the two flutes beat gently.
// The wind: the blower, its sag and the reservoirs (src/organwind.h, §4a). The keys
// have no velocity (a pallet opens the same however the key is struck).
#pragma once

#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>

#include "parallel.h"
#include <string>
#include <vector>

#include "decimator.h"
#include "organbox.h"
#include "organnave.h"
#include "organpipe.h"
#include "organreed.h"
#include "organroom.h"
#include "organwind.h"
#include "performer.h"
#include "tube.h"

namespace pajupilli {

bool organRank(const Instrument& inst);
void organSize(int& stops, int& ranks, int& pipes);  // the whole organ: its stops, ranks and pipes
// Which organ: 0 the large one (Hauptwerk, Schwellwerk, Positiv, Pedal), 1 after Janakkala's
// (Porthan 1993, 40/III: Rückpositiv, Hauptwerk, Brustwerk, Pedal; -organ janakkala). See Organ.md.
void setOrganDisposition(int d);
// The tuning (-tuning NAME, on either organ; see Organ.md). The two adaptive ones keep equal
// temperament with held notes drawn towards just intervals: kJyrkiSpectral (the default) by where
// the sounding pipes' partials meet, kJyrkiHeuristic by a table of the intervals (3rds, 6ths, 7ths ...).
enum OrganTemperament { kJyrkiSpectral, kJyrkiHeuristic, kTet12, kMeantone, kKirnberger3, kNeidhardt, kLehman, kWerckmeister3 };
void setOrganTemperament(OrganTemperament t);
double temperamentCentsOf(OrganTemperament t, int midi);  // (a fixed temperament against equal, for the piano too)
double organTuningLookAhead();  // (seconds -play should look ahead for the tuning: jyrki-heuristic's; else 0)
bool organTuningByName(const std::string& name, OrganTemperament& t);
const char* organTuningName();
int organDisposition();
const char* organDispositionName();
// The stops of the organ played (its disposition's), each once, in the table's order (-out_mp4's console:
// src/keysvideo.h): its token, division (0 Hauptwerk, 1 Swell (Janakkala's Brustwerk), 2 Positiv, 3 Pedal),
// its pitch as a ratio to 8' (0: a mixture), a reed or not.
struct OrganStopInfo { std::string token; int div; double ratio; bool reed; };
std::vector<OrganStopInfo> organStopList();
// A registration's tokens with its presets expanded (setRegistration's reading).
std::vector<std::string> organRegistrationTokens(const std::string& list);

// A pipe of either kind (a flue, a reed), one interface.
struct AnyPipe {
  FluePipe f;
  ReedPipe r;
  bool reed = false;
  void tune(double x) { reed ? r.tune(x) : f.tune(x); }
  double ratio() const { return reed ? r.ratio() : f.ratio(); }
  void open(double secs = 0) { reed ? r.open(secs) : f.open(secs); }
  void close(double secs = 0) { reed ? r.close(secs) : f.close(secs); }
  bool awake() const { return reed ? r.awake() : f.awake(); }
  bool openPipe() const { return !reed && f.openPipe(); }
  bool chimneyTop() const { return !reed && f.tube(); }  // (its top a chimney's, at topRise())
  double topRise() const { return f.topRise(); }
  float sample(float wind, float room) { return reed ? r.sample(wind, room) : f.sample(wind, room); }
  float top() const { return reed ? 0.0f : f.top(); }
  float puff() const { return reed ? 0.0f : f.puffOut(); }
  float foot() const { return reed ? r.foot() : f.foot(); }
  double hz() const { return reed ? r.hz() : f.hz(); }
  void reset() { reed ? r.reset() : f.reset(); }
};

class OrganModel : public Tube {
 public:
  explicit OrganModel(const Instrument& inst);
  ~OrganModel() override;
  static constexpr int kLo = 36, kHi = 96, kPedalHi = kLo + 31;  // (the Pedal: C2..G4)
  void open(int midi);
  void close(int midi);
  void setSwell(double s);  // 0 closed .. 1 open
  // The crescendo roller (-inst organ-crescendo, or "crescendo" among the
  // stops): 0 silence, then ppp .. fff, the stops drawn in turn.
  bool crescendo() const { return crescendo_; }
  bool zones() const { return zones_; }
  // Playing by manuals (a piece's registration plan; tools: an organ part's
  // tracks on the Hauptwerk 0, the Schwellwerk 1, the Positiv 2, the Pedal 3):
  // a key held on a division sounds that division's drawn stops (and those
  // coupled to it). Built with "all" among the stops: every stop, none drawn.
  // touch: 0 normal .. 1 the softest finger (a long high note: its pallet
  // opened up to 2.5x slower, closed up to 2x, its attack gentler).
  void openOn(int division, int midi, double touch = 0);
  // (-play, jyrki-heuristic) The keys that will be sounding a moment after the next key goes down:
  // that key is tuned to them, not to what happens to be held as it lands.
  void setLookAhead(const int* keys, int n) {
    jiAheadN_ = std::min(n, 64);
    std::copy(keys, keys + jiAheadN_, jiAhead_);
    jiAheadAt_ = now_;
  }
  void closeOn(int division, int midi);
  // The registration now: stops' tokens and presets, couplers (sw-hw, pos-hw,
  // sw-pos, hw-ped, sw-ped, pos-ped), tremulants (tremsw, trempos); every
  // other stop retired.
  void setRegistration(const std::string& stops);
  // The tremulants' rates for the piece (Hz; 0: their own, PJ_TREM_RATE): the organist's speed knob,
  // set to a subdivision of the beat (src/midifile.cc, PJ_TREM_SYNC). The motor's phase stays free.
  void setTremRates(double sw, double pos) { tremRateSw_ = sw; tremRatePos_ = pos; setTremulants(); }
  // Mod-wheel tremulant engagement (PJ_ORGAN_MODTREM): pulls Swell/Positiv tremulant without altering stop state.
  void setModTrem(bool on) {
    if (on == modTrem_) return;
    modTrem_ = on;
    setTremulants();
  }
  // The pedal's stops on the lowest key held on any manual below the split
  // (when a part has no pedal of its own).
  void setAutoPedal(bool on) {
    autoPedal_ = on;
    refreshKeys();
  }
  void setRoller(double x);
  static const char* dynamicName(double x);
  const OrganWind& wind() const { return wind_; }
  bool asleep() const;
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override;
  bool ownEarly() const override { return paths_; }
  void takeEarly(int n, float* l, float* r, float g) override;
  bool ownLate() const override { return naveOn_; }
  void playedIn(const char* room) override;
  void resetAir() override;

 private:
  struct Pipe {
    AnyPipe p;
    int enc = 0, src = 0, srcTop = -1;  // its enclosure, its mouth there (and an open pipe's top)
    int near[4] = {-1, -1, -1, -1};  // the neighbours on its chest (a whole tone, two, away)
    float nearG[4] = {};
    float y = 0;     // its last sample
    float gain = 1;  // its rank's level (the voicer's regulation)
    double hz = 0, target = 0;
    int key = 0, stop = 0, os = 1;  // (os: its oversampling)
    // (os > 1: its mouth's, top's and puff's sound brought down to the output's rate by a proper low-pass,
    // src/decimator.h, flat to 20 kHz, 80 dB down from 24; PJ_ORGAN_DECIM=1: from 28 kHz; 0: a plain
    // average of os samples, as before 2026-12-04)
    Decimator dec, decTop, decPuff;
    bool decOn = false, decClear = true;
    int div = 0;      // its division (its chest's wind)
    float flow = 0;   // its flow at the working pressure (L/s)
    float footC = 0, footPrev = 0;  // (its foot's air per unit of pressure, L: PJ_WIND_FEET; the foot's last)
    bool pedal = false;
    bool keyed = false;  // its key down and its stop drawn
    double baseRatio = 1;  // (its calibrated tuning, before the pajupilli intonation's offset)
    // Its spectrum, from the model: each harmonic's level in its own output,
    // settled, alone (read once, when calibrated, and cached; [k - 1] the
    // k-th's, up to 40 x or 16 kHz), normalised to the strongest: for tuning
    // by the spectra.
    std::vector<float> spectrum;
    float jiCents = 0;     // (the offset it is tuned to now)
    // (PJ_ORGAN_PITCHLOG: its frequency as it plays: a band-pass at its pitch,
    // its zero crossings timed once it has spoken)
    struct PitchLog {
      double x1 = 0, x2 = 0, y1 = 0, y2 = 0, z1 = 0, z2 = 0, b0 = 0, a1 = 0, a2 = 0;  // (two band-passes in cascade)
      double prev = 0, lastCross = -1, sum = 0, sum2 = 0, lo = 1e9, hi = -1e9;
      int64_t n = 0, since = 0, sounding = 0;
    } log;
    Vec3 at;
    float hear = 1;  // how strongly its jet hears the field at its mouth
    // (a Trompette en chamade's pipe: horizontal on the Positiv's front, its bell out over the rail,
    // aimed into the nave; only fieldShare of its sound into the case's field: PJ_ORGAN_CHAMADE)
    bool chamade = false;
    float fieldShare = 1;
    // (its own paths to the listener, src/organroom.h: its mouth's source and
    // its top's, -1 none; its last block's sound, gain applied; sounding in it)
    int rsrc = -1, rtop = -1;
    float blk[16] = {}, blkTop[16] = {};
    bool live = false;
    bool watched = false;  // (in its enclosure's encWatch_: awake, or not yet found asleep and cleared)
    // (its attack's puff, out of its own mouth the way that mouth faces: PJ_ORGAN_PUFFPATH)
    int rpuff = -1;
    float blkPuff[16] = {};
    bool puffLive = false;
    // (the Posaune's speech, the first ~200 ms of each note: a little softer and coloured by where
    // that pipe stands, PJ_POSAUNE_ATTACK_DB, PJ_POSAUNE_COLOR_DB; the settled tone untouched)
    struct Speech {
      bool on = false, was = false;
      int hold = 0, holdN = 0;
      float e = 0, decay = 0, gain = 1;
      float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;  // (a broad peak or dip: floor, boxes, walls)
      float tiltA = 0, tiltG = 1, tiltLp = 0;                        // (its highs: how open its way out is)
      float darkA = 0, darkG = 1, darkLp = 0;                        // (the speech's highs down: PJ_POSAUNE_DARK_DB above PJ_POSAUNE_DARK_HZ)
      float process(float x, bool keyed) {
        const float v = b0 * x + z1;
        z1 = b1 * x - a1 * v + z2;
        z2 = b2 * x - a2 * v;
        tiltLp += tiltA * (v - tiltLp);
        const float c = tiltLp + tiltG * (v - tiltLp);
        darkLp += darkA * (c - darkLp);
        if (keyed && !was) e = 1, hold = holdN;
        was = keyed;
        if (e < 1e-3f) return x;
        const float y = x + e * (gain * (darkLp + darkG * (c - darkLp)) - x);
        if (hold > 0) --hold;
        else e *= decay;
        return y;
      }
    } speech;
    // (a pedal reed on its open chest inside the case: its sound's mids and
    // highs shelved down by the casework on their way out; caseG 1: none)
    float caseA = 1, caseG = 1, caseLp = 0, caseLp2 = 0, caseHz = 0;
  };
  void controlStep() override {}
  float sample() override;
  void addRank(int stop);
  void calibrate();
  void calSummary(const std::vector<float>& err);
  void linkNeighbours();
  void pedalUpdate();
  void refreshKeys();
  bool pitchLog_ = false;
  std::string pitchLogPath_;
  FILE* windTrace_ = nullptr;
  bool windTraceErr_ = false;
  // The pajupilli intonation (PJ_ORGAN_JI, on by default): the held keys'
  // offsets solved towards just intervals (the flutes' rules, src/ensemble.cc's),
  // each key's pipes gliding to its offset (+-30 c; a pedal key's +-15, the
  // highest key's +-10).
  bool ji_ = true;
  int64_t now_ = 0;               // samples
  double jiTarget_[128] = {}, jiNow_[128] = {};
  double jiRate_[128] = {}, jiGoal_[128] = {};  // (each key's glide: c a ms, towards the goal it was set for)
  int jiAhead_[64] = {}, jiAheadN_ = 0;
  int64_t jiAheadAt_ = -1000000;
  double jiPlan_[128] = {};
  int64_t jiPlanAt_[128];  // (set to long ago in the constructor)
  int64_t jiSince_[128] = {};     // when each key went down (samples; -1 up)
  int64_t jiSolved_ = 0;
  unsigned long long jiSig_ = 0;  // (unsigned: the hash wraps)
  void justSolve();
  void justGlide();
  // The church warming while it plays (PJ_ORGAN_WARMUP_C, 1 C, and
  // PJ_ORGAN_WARMUP_RH, +5 % humidity, over PJ_ORGAN_WARMUP_SECS, 10 min):
  // the air's speed of sound up, the flues' pitch with it (~3 c a degree), the
  // reeds a little flat (their tongues set it, softening as they warm: -0.1 of
  // the flues' rise): cents now, flues and reeds.
  double climate_[2] = {0, 0};
  void climateStep();
  void retune(int i) {
    Pipe& pp = pipes_[i];
    pp.p.tune(pp.baseRatio * std::exp2((jiNow_[pp.key] + climateOf(pp)) / 1200));
  }
  // Air events in the church during the playing (PJ_ORGAN_AIR, on): now and
  // then a draft or a warm plume reaches one part of it (the main case and the
  // Positiv, the swell boxes, the left side, the right side, or only the
  // nave's air), comes on over tens of seconds, stays a few minutes, then
  // dissipates: the pipes there (their flues ~3 c a degree, their reeds -0.1 of
  // it) drift against the rest, and some of the nave's paths lengthen or
  // shorten a sample or so (its reverberation's colour moved), till it goes.
  struct AirEvent {
    int region;
    double dT, t0, rise, hold, fall;
    int line[8];
    double share[8];
  };
  std::vector<AirEvent> air_;
  Rng airRng_{0xA1E7u};
  double airNext_ = -1;
  double encAir_[16] = {};         // (each enclosure's air: degrees off)
  double encAirApplied_[16] = {};  // (last applied encAir_ for 0.02 c hysteresis, T6032b5e2)
  double kWarmupReed_ = -0.1;      // (PJ_ORGAN_WARMUP_REED, shared by climateStep and climateOf)
  double lineAir_[64] = {};        // (each nave line's static offset, samples)
  void airStep(double t);
  double climateOf(const Pipe& pp) const {
    return climate_[pp.p.reed ? 1 : 0] + 2.95 * encAir_[pp.enc] * (pp.p.reed ? kWarmupReed_ : 1.0);
  }
  void writePitchLog() const;
  double moveSecs_ = 0;  // (> 0 while a registration changes: the sliders' time)
  // Each key's pallet on each division (one for all its stops): its opening
  // or closing time, drawn afresh at each press and release (the base +-
  // PJ_ORGAN_PALLETVAR; the bass's and the pedal's bigger pallets slower).
  float palletOpen_[4][128] = {}, palletClose_[4][128] = {};
  // Each key's channel on each chest (src/organwind.h groove(), PJ_WIND_GROOVE): its pallet open (a
  // pipe of the division keyed on it), the channel's litres at middle C (0: none), the pedal's x,
  // its pallet's L/s, a pipe's foot's litres per L/s of its flow (PJ_WIND_FEET; 0: none).
  bool grooveOpen_[4][128] = {};
  double grooveL_ = 0, groovePed_ = 4, palletG_ = 108, feetS_ = 0;
  float touch_[128] = {};    // (each key's touch at its press: its release as soft)
  // The melody's finger, played live (decided at each key-down from what has
  // been played): after a long melody note (1 s or more, at C4 or above, in
  // the last 7 s), a note rising above the previous one in the register is
  // played softer: the more the leap, the more it stands above the recent
  // high notes (their mean and spread), the quieter the playing, the softer.
  double liveTouch(int midi);
  void noteReleased(int midi);
  std::vector<std::pair<int64_t, int>> recent_;  // (presses in the last 7 s: when, which key)
  int64_t longAt_ = -1;   // (the last long melody note's release, or -1)
  int prevHigh_ = -1;     // (the register's previous onset's top note)
  int groupTop_ = -1;     // (this onset's top so far: a chord's keys within 20 ms one onset)
  int64_t groupAt_ = -1;
  int64_t pressAt_[128] = {};   // (when each key went down: a long-held high note released softly)
  Rng palletRng_{0x9A11E7};
  void drawPallet(int div, int key, bool opening);
  void headStart(Pipe& pp);
  double kSympScale = 1.0;  // (the field's scale against a mode's state: set when built)
  std::vector<float> organHist_ = std::vector<float>(2048, 0.0f);
  int organPos_ = 0;
  std::vector<char> drawn_;  // by kStops' index
  bool crescendo_ = false;
  double roller_ = -1;
  std::vector<int> byPedal_[128];
  bool held_[128] = {}, pedalOn_[128] = {};
  bool heldOn_[4][128] = {};
  bool coupler_[4][4] = {};  // [from][to]: the from-division's stops sound on the to-division's keys
  // The octave couplers on a manual's own chest ("sw-sub", "sw-super", "hw-sub" ... : a key of it, or
  // one coupled to it, opens its chest's key an octave below or above too; past C2 or C7 there is no
  // pipe and nothing sounds, as on a chest of 61 notes); keys sounding by them alone, for the tuning.
  bool octDown_[4] = {}, octUp_[4] = {};
  bool octHeld_[128] = {};
  bool keyOnChest(int div, int k) const;
  // (-inst organ: the Pedal on the bass line's key, PJ_ORGAN_BASSLINE; the key it plays now, -1 none)
  int bassKey_ = -1;
  int64_t bassAt_ = 0;
  int bassKey(int lowest);
  bool byManual_ = false, autoPedal_ = false, zones_ = false;    // ("all": playing by manuals, the registration set by setRegistration)
  bool manualRanks_ = false;
  bool tremSw_ = false, tremPos_ = false, tremAll_ = false, tremDoux_ = false, modTrem_ = false;  // (tremall: the whole organ's; tremdoux: gentle)
  double tremRateSw_ = 0, tremRatePos_ = 0;  // (the piece's rates, Hz; 0 their own)
  int split_ = 55;
  std::vector<Pipe> pipes_;
  std::vector<int> byKey_[128];
  std::vector<Enclosure> enc_;
  // To the two microphones in the nave (each enclosure's): its low band to
  // both alike, its highs a little to its side, the far one a little later.
  struct Mic {
    float lo1 = 0, lo2 = 0;   // the crossover's low-pass
    float gL = 1, gR = 1;     // the highs' level to each
    int delayL = 0, delayR = 0;
    float ringL[64] = {}, ringR[64] = {};
  };
  std::vector<Mic> mic_;
  // Each pipe its own paths through the church (PJ_ORGAN_PATHS, on): the
  // listener's early sound; the mic stage above is then the room's feed (the
  // sound at 1 m) and the dry output.
  bool paths_ = false;
  OrganRoom nave_;
  std::vector<int> regionSrc_;               // each enclosure's field as a source at its opening
  std::vector<std::array<float, 16>> encField_;
  float roomOut_[2][16] = {};
  float eLo1_[2] = {}, eLo2_[2] = {};  // (the early sound's crossover: its lows the same in both channels)
  std::vector<float> earlyL_, earlyR_;
  void buildPaths();
  void scatterPaths(int mic);
  // Its own nave's late field (src/organnave.h; PJ_NAVE, on with the paths):
  // fed by the organ's sound at 1 m, one block behind; heard at the
  // microphones (lateL_, lateR_) and back at the case (church_, a block later
  // still). It runs only in a room (-play, -inst organ through the ensemble).
  bool naveOn_ = false;
  OrganNave late_;
  float naveIn_[16] = {}, naveL_[16] = {}, naveR_[16] = {}, naveP_[16] = {};
  // (the puffs by enclosure: this block's, and the last, which enters the nave with naveIn_)
  std::vector<std::array<float, 16>> zoneNow_, zoneIn_;
  std::vector<const float*> zonePtr_;
  bool puffPaths_ = false;
  float naveGain_ = 1, naveFb_ = 1, lateTrim_ = 1;
  std::vector<float> lateL_, lateR_;
  void setupNave();
  void runNave();
  void repointZones();
  // The rendering, by blocks: each enclosure (its pipes, their field) on its
  // own (they meet only in the wind, which moves slowly: its pressures read
  // at a block's start, its flows averaged over it), on a few threads.
  static constexpr int kBlock = 16;
  void renderBlock();
  void renderEnclosure(int e);
  std::vector<std::vector<int>> encPipes_, encActive_;
  // The pipes a block looks at: those awake and those whose key just went down (watch()), in the pipes' order; a pipe
  // found asleep is cleared once and leaves the list (a walk over every pipe of the organ each block, 2.5 kB apart,
  // was most of a block's time). encWatchAll_: the list is every pipe of the enclosure (the first block).
  std::vector<std::vector<int>> encWatch_;
  std::vector<char> encWatchAll_, encWatchNew_;
  std::vector<int> liveNow_;  // (the pipes that sounded in this block, in the pipes' order: scatterPaths)
  void watch(int i) {
    Pipe& pp = pipes_[i];
    if (pp.watched || encWatch_.empty()) return;
    pp.watched = true;
    encWatch_[pp.enc].push_back(i);
    encWatchNew_[pp.enc] = 1;
  }
  std::vector<std::array<float, kBlock>> encOut_;
  std::vector<std::array<double, 4>> encDemand_;
  float church_[kBlock] = {}, windNow_[4] = {1, 1, 1, 1};
  // (the wind's pressures sample by sample over the last block, read by the pipes one block on:
  // PJ_WIND_SMOOTH; 0: the block's first only, held, as before 2026-12-04)
  float windBlk_[4][kBlock] = {};  // (set to 1 in the constructor)
  bool windSmooth_ = true;
  float windFix_ = 0;  // (PJ_WIND_FIX > 0: every chest held there, to measure the pipes' own response)
  void setTremulants();
  int blockPos_ = kBlock;
  std::unique_ptr<TaskPool> pool_;
  bool sharedPool_ = false;  // (its boxes on TaskPool::shared())
  OrganWind wind_;
  bool windOn_ = true;
  float xoverA_ = 0;
  int micPos_ = 0;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
  // (the enclosures' fields' diffuse rest, src/organbox.h: each one's (Enclosure::rest), their sum into the nave)
  std::vector<std::array<std::array<float, kBlock>, 3>> encRest_;
  float naveDiff_[16] = {};
};

class OrganPlayer : public Performer {
 public:
  explicit OrganPlayer(OrganModel& m);
  // A part played by manuals (a MIDI file's organ part: src/organplan.h):
  // a key on a division; a registration; the swell's opening.
  void noteOnManual(int division, int midi, double touch = 0) {
    if (division >= 0 && division < 4 && midi >= 0 && midi <= 127) {
      note_ = midi;
      blowing_ = true;
    }
    m_.openOn(division, midi, touch);
  }
  void lookAhead(const int* keys, int n) { m_.setLookAhead(keys, n); }
  void noteOffManual(int division, int midi) { m_.closeOn(division, midi); }
  void setRegistration(const std::string& stops) { m_.setRegistration(stops); }
  void setTremRates(double sw, double pos) { m_.setTremRates(sw, pos); }
  void setSwellOpening(double s) { swellFixed_ = s; }
  // (a file's own swell pedal, its expression: 0 closed .. 1 open; over the plan's openings once given)
  void setFileSwell(double s) { fileSwell_ = s; }
  void setAutoPedal(bool on) { m_.setAutoPedal(on); }
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void seed(unsigned) override {}

 private:
  void zoneLevel();
  OrganModel& m_;
  const char* lastDyn_ = nullptr;
  double swellFixed_ = -1;  // (>= 0: set by a plan, not the dynamics)
  double fileSwell_ = -1;   // (>= 0: the file's expression, CC 11, moving the swell)
  // The keyboard in zones (-inst organ-88): each key's division and the key
  // it plays there, kept for its release; the level last registered.
  bool zones_ = false;
  int split1_ = 48, split2_ = 65, pedalUp_ = 12;
  int keyDiv_[128], keyTo_[128];
  // (a line crossing a split stays on its division near it: the recent notes, when, which key, where)
  struct Recent { double at; int key, div; };
  Recent recent_[16] = {};
  int recentN_ = 0;
  double clock_ = 0;
  int zoneOf(int midi);
  int level_ = -2;
  int rightHand_ = -1;
  const char* lastLevel_ = nullptr;
};

}  // namespace pajupilli
