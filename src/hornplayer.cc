#include "hornplayer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "detune.h"
#include "director.h"
#include "knob.h"
#include "lipcontact.h"
#include "popmode.h"
#include "slurs.h"
#include "vmath.h"

namespace pajupilli {

HornPlayer::HornPlayer(Horn& h) : WindPlayer(h), horn_(h) {
  kDynP_ = knob("PJ_HORNDYNP", 1.2);     // breath: x3.3 from pp to ff (or the design's dynP)
  if (inst_.design && inst_.design->lip && inst_.design->lip->dynP > 0 && !std::getenv("PJ_HORNDYNP")) kDynP_ = inst_.design->lip->dynP;
  kDynLip_ = knob("PJ_HORNDYNLIP", 0);
  kDynH_ = knob("PJ_LIPDYNH", 1);       // the lips pressed together when loud, x the design's    // louder: the lips' tension (the calibration sets it)
  const FFForm* ff = brassFF(inst_);  // (lipcontact.h: the ff form)
  kVelDyn_ = lipContactKnob(inst_.name, "PJ_VELDYN", ff ? ff->velDyn : 0.35, false);
  lipCurve_ = ff != nullptr;
  // (the muted trumpet's lips follow the calibration's curve too, PJ_LIPCURVE_MUTED (1, 2026-12-04): on the line from
  // mezzo-forte to its loudest lips its F#3..F#4 sat +10..+23 c sharp from velocity 90 to 110 (-note: +10, +15, +15,
  // +14 c at F#3, A3, C4, F#4), on the curve within +-2 c at 64..110 but F#3 at 110 (+12); 0: the line, as before)
  if (!std::strcmp(inst_.name, "muted-trumpet") && !inst_.plainLips && knob("PJ_LIPCURVE_MUTED", 1) > 0) lipCurve_ = true;
  // (a section's seat, its plain lips without the ff form, PJ_LIPCURVE_SECTION: the calibration's curve too. On the line its
  // trumpets, blown from the chest (PJ_BRASS_VELDYN 1.6), sat 9 c under their aim at velocity 100 (F4: -6, -12, -8 c, the
  // seats' own +3, -3, +1), the section's tuning sd 5.6 c; 0: the line, as before)
  if (inst_.plainLips && knob("PJ_LIPCURVE_SECTION", 1) > 0) lipCurve_ = true;
  kRollLip_ = knob("PJ_ROLLLIP", 0.06);   // lip bend: the lips' resonance x e^(+-0.06)
  kP_ = knob("PJ_P", 1);
  air_ = knob("PJ_AIR", 0.35);
  wander_ = knob("PJ_WANDER", 1);
  ear_ = knob("PJ_LIPEAR", 1) > 0;
  kFl_ = knob("PJ_LIPFL", 1);  // the lips' resonance, x the design's ratio to the note
  vibRate_ = 5.0;
  kEarTau_ = knob("PJ_LIPEARTAU", 0.4);  // the ear's time constant (s)
  kSlurLip_ = knob("PJ_HORNSLURLIP", 0.3);  // the lips' overshoot on a slur across partials, x the gap to the next one
  kSlurAir_ = knob("PJ_HORNSLURAIR", 0.5);   // and the air's push (lifts the new partial off the old one)
  kSlurDip_ = knob("PJ_HORNSLURDIP", 0.18);  // then the lips come up from below the note (x the gap) ...
  kSlurAirDown_ = knob("PJ_HORNSLURAIRDOWN", 0.3);  // ... on a downward slur
  kSlurDipUp_ = knob("PJ_HORNSLURDIPUP", 0);  // ... on an upward slur
  kSlurDipT_ = knob("PJ_HORNSLURDIPT", 0.08);  // ... over this (s)
  kSlurTongue_ = knob("PJ_HORNSLURTONGUE", 0.002);  // a slur across partials: the tongue's touch (s)
  // The attack: a push of breath that settles (the lips' oscillation grows far
  // faster above the steady pressure: C4 ~120 ms to speak without it, ~55 with).
  kAtkP_ = knob("PJ_HORNATKP", 1.5);    // the push, x the note's pressure
  kAtkT_ = knob("PJ_HORNATKT", 0.08);   // its decay (s)
  // ... only to the low partials (higher up it is a hole in the legato, and
  // the slots there hold the note without it).
  kSlurTongueMax_ = knob("PJ_HORNSLURTONGUEMAX", 99);
  // ... and how far it lets the air through (0: it stops it; partly open, the
  // old note is not cut off).
  kSlurTongueFloor_ = knob("PJ_HORNSLURTONGUEFLOOR", 0);
  // Soft playing (a horn teacher's way: "keep air speed high, reduce aperture size"; "bring the
  // lips together gently"): below mezzo-forte the breath falls by less (this share of its fall
  // kept back) and the lips come together instead (the rest opening x e^(-this (0.5 - dyn))).
  // The horn (research/slurs.md 10): lips 2, the breath as before: 27 of its 37 notes then play
  // softly (12 without), pianissimo 5 dB under mezzo-forte (1.3 without). Keeping the breath up
  // too starts the soft notes sooner (109 ms for 135) but leaves half the range.
  // The trumpet, the trombone and the tuba the same way since 2026-12-03 (weaknesses.md 2.2): their
  // calibrated softest dynamics: the trombone (lips 2) 16 -> 38 of 42 notes hold at 0.15 or under, the
  // tuba (2) 6 -> 28 of 38; velocity 16 to 127 by the model alone (dry, no gain) 2.5 -> 7.7 dB
  // (trombone C3), 1.4 -> 6.9 (tuba G2). The trumpet 1: with 2 it held 16 of 31 notes down to 0.15
  // (4), but its soft notes came out brighter than its mezzo-forte (a soft phrase's centroid 1.22 of
  // the loud one's, 0.90 before: the lips nearly together close for most of each cycle); with 1, 10
  // of 31 down to 0.25 (5) and the soft phrase 0.87 of the loud. The loud side is as it was. The
  // muted trumpet: not tried (0).
  kSoftAir_ = knob("PJ_HORNSOFTAIR", 0);
  {
    const char* n = inst_.name;
    const bool soft = !std::strcmp(inst_.family, "horn") || !std::strcmp(inst_.family, "trombone") || !std::strcmp(inst_.family, "tuba");
    const bool openTp = !std::strcmp(n, "trumpet") || !std::strcmp(n, "rotary-trumpet") || !std::strcmp(n, "rotary-trumpet-c");
    kSoftLips_ = knob("PJ_HORNSOFTLIPS", soft ? 2 : openTp ? 1 : 0);
  }
  // The bell turned with the dynamics (the owner: "turning the horn down when playing pianissimo
  // and flaring it towards the listener when playing forte"; research/horns.md 5.3: above
  // ka ~ 1 the bell beams, a horn's from ~400 Hz). The sound above PJ_BELLTURN_HZ by
  // PJ_BELLTURN_SOFT dB at pp .. 0 at mezzo-forte .. PJ_BELLTURN_LOUD dB at ff, the instrument
  // moving over ~0.15 s. By the dynamics asked for, not the note's calibrated range: a note
  // the lips cannot play louder still has its bell. PJ_BELLTURN=0: the bell stays.
  // (Viennese horn: in the Musikverein the bell stays aimed toward the back wall rather than swinging
  // forward at ff; OrchestraReview Brass p.1093. Override with PJ_BELLTURN=1 if desired.)
  kBellTurn_ = knob("PJ_BELLTURN", std::strcmp(inst_.family, "horn") == 0 && std::strcmp(inst_.name, "wiener-horn") != 0 ? 1 : 0) > 0;
  kBellAim_ = (std::strcmp(inst_.name, "trumpet") == 0 || std::strcmp(inst_.name, "rotary-trumpet") == 0 ||
               std::strcmp(inst_.name, "rotary-trumpet-c") == 0) && knob("PJ_TP_AIM", 1) > 0;
  kTpBeam_ = knob("PJ_TP_BEAM", 6);
  aimK_ = float(1 - std::exp(-2 * M_PI * 1500 / fs_));
  kBellSoft_ = knob("PJ_BELLTURN_SOFT", -12);
  // (Viennese horn: sound reflects gently off the back wall rather than aiming sharply forward at ff)
  kBellLoud_ = knob("PJ_BELLTURN_LOUD", std::strcmp(inst_.name, "wiener-horn") == 0 ? 6 : 12);
  bellK_ = 1 - std::exp(-2 * M_PI * knob("PJ_BELLTURN_HZ", 400) / fs_);
  // The horn's bell turned as the bell it is (PJ_HORN_BEAM, 1 since 2026-12-05, the owner: "horn_beam1.wav is ok"; 0: instead of the shelf above): the dynamics move its
  // pose, its angle off the listener 60 degrees at pianissimo, 30 at mezzo-forte (the reference: heard
  // as before), 5 at fortissimo, and what that does to the sound is the bell's beam: above ka ~ 1
  // (its 155 mm radius narrowed by the hand to an aperture of ~115 mm: 480 Hz) the sound narrows to a
  // lobe ((1 + cos) / 2)^4, above ~2.9 times that (1380 Hz) ^12, as the trumpet's (src/midifile.cc
  // kBeams, its 900 / 2500 Hz from a 64 mm bell). In a room each path hears the beam by its own
  // angle (Tube::beamOn); dry, the two bands toward the listener. From pp to ff the highs then move
  // ~15 dB and the band from 480 Hz ~6 (the shelf: 24 dB over everything above 400 Hz).
  kHornBeam_ = kBellTurn_ && knob("PJ_HORN_BEAM", 1) > 0;
  for (int b = 0; b < 2; ++b) hornK_[b] = float(1 - std::exp(-2 * M_PI * hornFc_[b] / fs_));
  kLegatoGap_ = knob("PJ_HORNLEGATO", 0.04);
  // (not the horn: its share is 0.7 already, and lowered there its soft notes stopped speaking and
  // its slurs settled slower, 224 -> 346 ms at the 90th percentile; brass/sci.md)
  tabName_ = lipTableName(inst_);  // (the practised tables: the contact's rows while it is on)
  {  // (as a share of PJ_LIPCONTACTZ)
    const double z = lipContactKnob(inst_, "PJ_LIPCONTACTZ", 0.5), zs = lipContactKnob(inst_, "PJ_LIPCONTACTZ_SOFT", 0);
    kContactZSoft_ = zs > 0 && z > 0 && lipContactOn(inst_) ? zs / z : 0;
  }
  // (not the horn's plain lips; under its ff form only where the calibration finds a note needs it, Calibration::lip2)
  kLip2Dyn_ = std::strcmp(inst_.family, "horn") != 0 || brassFF(inst_) ? lipContactKnob(inst_, "PJ_LIP2_DYN", brassFF(inst_) ? brassFF(inst_)->lip2Dyn : 0) : 0;
  // The low register's breath (LipParams::lowP; weaknesses.md 10.1, approved 2026-12-04): under lowHz x (lowHz / f)^lowP,
  // the trombone's f^1.45 becoming f^0.45 there (C2 ~1.0 / 1.9 / 3.6 kPa at pp / mf / ff), for its heavier lips
  // (src/horn.cc: the two belong together; the lips alone, without this breath, do not speak at C2).
  if (inst_.design && inst_.design->lip) {
    kLowHz_ = knob("PJ_LOWLIP_HZ", inst_.design->lip->lowHz);
    kLowP_ = knob("PJ_LOWLIP_P", inst_.design->lip->lowP);
  }
  kSlideTongue_ = knob("PJ_SLIDETONGUE", 0.02);  // a trombone's legato tongue: the air dipped this long (s)  // a key let go: the air stays this long for a slur (s)
}

void HornPlayer::seed(unsigned s) {
  rng_.reseed(streamSeed(Stream::kBrassPlayer, s));
  airIn_.seed(s);
  vib_.seed(s);
  sway_.setKind(HeldAim::kSeated, streamSeed(Stream::kTromboneAim, s));
  if (s == 0) return;
  ownWays();
}

// A section's player (research/brass_section.md 11.3), fixed for its seat: its mean pitch spread
// over +-4 c (sd 2.4 c) (the GM section sample's players 2-4 c apart; PJ_BRASS_CENTS), the attack's
// push +-15 % and its decay +-20 %.
void HornPlayer::vary(unsigned seat) {
  static const double kCents = knob("PJ_BRASS_CENTS", 4);
  Rng r(streamSeed(Stream::kBrassPlayerSeat, seat));
  auto u = [&]() { return r.sym(); };  // (a stream per seat: the seats' draws independent)
  section_ = true;
  // Ensure every section seat without an FFForm still keeps PJ_LIPCURVE_SECTION enabled.
  if (!lipCurve_ && knob("PJ_LIPCURVE_SECTION", 1) > 0) lipCurve_ = true;
  // (stratified, not drawn: five players drawn at random can all land within a cent or two)
  static const double kSpread[10] = {0.7, -0.8, 0.2, -0.35, 0.95, -0.55, 0.45, -0.95, 0.05, -0.15};
  seatCents_ = kCents * detuneAll() * kSpread[(seat + 9) % 10];  // (x every unison's PJ_DETUNE: src/detune.h)
  kAtkP_ *= 1 + 0.15 * u();
  kAtkT_ *= 1 + 0.2 * u();
  // (a section's stab is played from the chest: velocity spans more of the breath, so the loud
  // keys reach the brassy ff the sampled sections have; tools/test.py checks the 4 kHz band)
  static const double kVelDyn = knob("PJ_BRASS_VELDYN", 1.6);
  kVelDyn_ *= kVelDyn;
}

void HornPlayer::setHold(bool h) {
  hold_ = h;
  if (!h && stackTop_ == 0 && (blowing_ || pendingOff_ > 0)) stopBlowing();
}

// The breath start's fix (PJ_BRASS_BREATHFIX, below in noteOn; the horn's own PJ_HORN_BREATHFIX where set).
// Under PJ_HORN_VAR_BREATHFIX=1 (default), double-horn and wiener-horn share horn's approved soft-start fix (0: "horn" only).
static int breathFixFor(const Instrument& inst) {
  static const int all = int(knob("PJ_BRASS_BREATHFIX", brassSteady() ? 2 : 0));
  static const int horn = int(knob("PJ_HORN_BREATHFIX", 1));
  static const bool var = knob("PJ_HORN_VAR_BREATHFIX", 1) > 0;
  const bool isHorn = var ? std::strcmp(inst.family, "horn") == 0 : std::strcmp(inst.name, "horn") == 0;
  return isHorn && horn >= 0 ? horn : all;
}

void HornPlayer::noteOn(int midi, int velocity) {
  if (!info(midi)) return;
  pressKey(midi);
  // A key let go a moment ago, the air still on: a keyboard's legato (the
  // fingers seldom overlap the keys), slurred from the old note.
  const bool caught = pendingOff_ > 0;
  pendingOff_ = 0;
  const bool legato = note_ >= 0 && blowing_ && (stackTop_ > 1 || hold_ || caught);
  Articulation art = articulate(midi, velocity, legato);
  // (the director's joins, src/joins.h: 1 slurred, 2 the tongue brushing the air that goes on, 3 tongued)
  if (cued_ && legato && art != kArtGlide) {
    const int join = int(std::lround(cue_.v[kCueJoin]));
    if (join == 2 && art == kArtSlur) art = kArtTongueLegato;
    else if (join == 3 && (art == kArtSlur || art == kArtTongueLegato)) art = kArtTu;
  }
  note_ = midi;
  // A key softer (or harder) than the note can be played: the dynamics stop at the note's
  // calibrated range, and the attack with them (reedplayer.cc). A soft key's slow breath on a
  // low note that only speaks from mezzo-forte let a higher partial start first, and it stayed
  // (the tuba's F#1..B1 from a key of 30: a twelfth and more up).
  if (art != kArtGlide && kVelDyn_ > 0) {
    bellVel_ = kVelDyn_ * (velocity - 64) / 63.0;  // (the key as asked: the bell is not bound by the lips' range)
    const double want = dyn_ + breathCtl_ + kVelDyn_ * (velocity - 64) / 63.0;
    const double got = std::clamp(want, dynLo[midi], std::max(dynLo[midi], dynHi[midi]));
    const int v = int(std::lround(velocity - 63 * (want - got) / kVelDyn_));
    velocity = want > got ? std::clamp(v, std::min(velocity, 64), velocity)
                          : std::clamp(v, velocity, std::max(velocity, 64));
  }
  keyVel_ = velocity;
  // (... and a breath attack is a soft key's: a key brought up to the note's softest dynamics
  // is tongued, as the calibration played it there.)
  // (PJ_BRASS_BREATHFIX, 0 by default: as before; 2 with PJ_BRASS_STEADY. 1: a soft key from rest
  // is a light "da" instead of a breath attack, the start the calibration plays; a breath start was
  // never calibrated and lands some notes on a flat branch of their slot (the horn's G3 -43 c, the
  // trombone's G#3 -47 c) or none (the horn's F#2, A2). 2: the breath attack kept, with a quicker
  // rise and the full push.)
  // (PJ_HORN_BREATHFIX: the horn's alone, which kept the breath start until 2026-12-04; -1: the above; 1 by default since 2026-12-04, heard and approved. 2 (2026-12-04):
  // over F2..F5 at keys 20 and 32 its A2 at 30-34 speaks (-73 -> -47 dB), G3 lands +3 c (-36..-39), A4 -6 (-17), and
  // none worse; the soft start rises twice as quickly (to 6 dB of its level: median 0.32 -> 0.16 s). 1, the light "da"
  // the others play: the same held notes, and the short soft ones speak too (key 28, 0.5 s: as before A2 -72, C3 -70,
  // F3 -50 dB in -play, with 2 C3 -48, with 1 -38..-41); in -play's A2 at 32, held, 2 still -63 dB, 1 -32.)
  const int kBreathFix = breathFixFor(inst_);
  // (Lips that come together when soft (kSoftLips_, not the horn's own): its soft key is the light "da"
  // by default, as fix 1: breathed in from rest, the trombone's G3 at a key of 16 spoke 44 c flat and
  // the tuba's C2 not at all, both in tune from the tongue.)
  const bool da = kBreathFix == 1 || (kBreathFix == 0 && kSoftLips_ > 0 && std::strcmp(inst_.family, "horn") != 0);
  const bool breath = art == kArtBreath && velocity < breathBelow() && !da;
  const Attack a = art == kArtSlur || art == kArtGlide ? kSlur
                   : art == kArtTongueLegato || art == kArtDu ? kDa
                   : breath ? kBreath
                   : art == kArtAccent ? kAccent : kTa;
  // (A glide's soft key is its sign, not a diminuendo.)
  if (art != kArtGlide) velDynTarget_ = kVelDyn_ * (velocity - 64) / 63.0;
  armBody(art != kArtGlide ? std::exchange(nextBody_, 0) : (nextBody_ = 0));
  if (a != kSlur) velDyn_ = velDynTarget_;
  const double over = std::max(0.0, (velocity - 50) / 77.0);
  velAccent_ = a == kAccent ? 1.2 * over : a == kTa ? 0.5 * over : 0;
  applyNote(a);
}

void HornPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  liftKey(midi);
  if (midi != note_) return;
  if (stackTop_ > 0) {
    note_ = stack_[stackTop_ - 1];
    keyVel_ = 64;
    applyNote(kSlur);
  } else if (!hold_) {
    // A held note: the air stays on a moment for a legato next key; a short
    // one stops at once (staccato).
    if (kLegatoGap_ > 0 && sinceOn_ > 0.15) pendingOff_ = kLegatoGap_;
    else stopBlowing();
  }
}

void HornPlayer::inhale(double secs, double litres, bool nose) {
  // At 5 l/s PJ_TP_AIR_DB (-46) to the tone of a mezzo-forte note (0.24 rms here), the noise of the
  // stream by its flow ^ 1.5; a nose has more resistance and is heard less (a slow stream).
  static const double kDb = knob("PJ_TP_AIR_DB", -46);
  const double flow = litres / std::max(0.1, secs);
  airIn_.start(secs, 0.24 * std::pow(10.0, kDb / 20) * std::pow(std::clamp(flow / 5, 0.0, 1.5), 1.5) * (nose ? 0.5 : 1.0), nose, fs_);
}

void HornPlayer::stopBlowing() {
  if (glissAltNote_ >= 0 && glissAltNote_ < 128) {
    fingering[glissAltNote_] = glissAltPrev_;
    glissAltNote_ = -1;
  }
  ripActive_ = false;
  ripTail_ = 0;
  tubaLowW_ = 0;
  pendingOff_ = 0;
  blowing_ = false;
  sinceOff_ = 0;
  released();
}

void HornPlayer::applyNote(Attack a) {
  // PJ_HOLES: any valve combination (experiments), in Horn::setHoles' form, a tube at most 500 mm longer; another is refused.
  static const std::string kHoles = [] {
    const char* const e = std::getenv("PJ_HOLES");
    std::string s = e ? e : "";
    if (s.empty()) return s;
    size_t i = (s[0] >= '1' && s[0] <= '7') || (s[0] >= 'A' && s[0] <= 'G') ? 1 : 0;
    const size_t first = i;
    while (i < s.size() && (s[i] == 'o' || s[i] == 'x')) ++i;
    bool ok = i > 0 && i - first <= 4;
    if (ok && i < s.size()) {
      const char* end = nullptr;
      double mm = 0;
      ok = (s[i] == '+' || s[i] == '-') && parseDoubleC(s.c_str() + i, &end, &mm) && !*end && std::fabs(mm) <= 500;
    }
    if (ok) return s;
    std::fprintf(stderr, "PJ_HOLES=%s is no brass fingering (a slide's 1..7 or A..G, up to four of o and x, then +MM or -MM to 500): not used\n", s.c_str());
    return std::string();
  }();
  const char* const ov = kHoles.c_str();
  const bool glide = gliding();
  horn_.setGlide(takeHoleGlide());
  const bool rested = !blowing_;
  // (a tongued note out of another: the key before, and how long ago it stopped sounding)
  const int toneFrom = prevNote_;
  const double toneGap = rested ? sinceOff_ : 0.0;
  // What the player has practised for this slur (src/slurs.h): none (an instrument that has
  // not practised): the old way below. A slur found unplayable is tongued lightly.
  SlurGesture g;
  const bool slurring = a == kSlur && !glide && prevNote_ >= 0 && prevNote_ != note_;
  const bool trill = trillSense_.at(prevNote_, note_, sinceOn_);
  const bool practised = slurring && slurGesture(tabName_.c_str(), prevNote_, note_, std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0), &g, sinceOn_, trill);
  if (practised && g.fails) a = kDa;
  // Restore any temporary alternate slide position set by a previous trombone glissando.
  if (glissAltNote_ >= 0 && glissAltNote_ < 128) {
    fingering[glissAltNote_] = glissAltPrev_;
    glissAltNote_ = -1;
  }
  // Trombone glissando slide-position planner (PJ_TROMB_GLISS=1, OrchestraReview Brass #8):
  // when gliding on a slide instrument, prefer an alternate position (kTromboneAlt) that shares
  // the source note's partial so the slide sweeps smoothly along one partial (e.g. Bb3 1st -> E3 7th
  // on partial 4, D4 1st -> Ab3 7th on partial 5, F4 1st -> B3 7th on partial 6) without breaking
  // across partials. 0: default fingering as before.
  static const bool kTrombGliss = knob("PJ_TROMB_GLISS", 1) > 0;
  if (kTrombGliss && glide && (!ov || !*ov) && inst_.design && inst_.design->lip && inst_.design->lip->slide &&
      prevNote_ >= 0 && note_ >= 0 && note_ < 128 && prevNote_ != note_ && prevPartial_ > 0) {
    const NoteInfo* prevI = played(prevNote_);
    const char prevValve = prevI && prevI->holes && prevI->holes[0] && prevI->holes[1] ? prevI->holes[1] : 'o';
    const NoteInfo* cur = played(note_);
    if (cur && cur->harmonic != prevPartial_) {
      for (int alt = 0; alt <= 1; ++alt) {
        const NoteInfo* cand = noteInfo(inst_, note_, alt);
        if (cand && cand->holes && cand->holes[0] && cand->holes[1] == prevValve && cand->harmonic == prevPartial_) {
          glissAltNote_ = note_;
          glissAltPrev_ = fingering[note_];
          fingering[note_] = alt;
          break;
        }
      }
    }
  }
  // Horn upward rip (PJ_HORN_RIP=1, OrchestraReview Brass #10): on a wide upward glide (>= 5 semis)
  // on a brass with valves (the horn alone until 2026-12-28), pace the lip sweep across 150-260 ms so it audibly walks partials 9-15 on
  // the destination valve series, and damp the arrival pressure spike instead of jumping +10 dB.
  // 0: prior glide timing and pressure step.
  static const bool kHornRip = knob("PJ_HORN_RIP", 1) > 0;
  ripActive_ = false;
  ripTail_ = 0;
  if (kHornRip && glide && !horn_.hasSlide() && prevNote_ >= 0 && note_ - prevNote_ >= 5) {
    ripActive_ = true;
    glideDur_ = std::clamp(glideDur_, 0.15, 0.26);
    horn_.setGlide(0.0);  // (set destination valve combination cleanly so upper partials 9-15 align in one series)
  }
  // Tuba low-entry intonation (PJ_TUBA_LOWENTRY=1, OrchestraReview Brass #7): below E2 (MIDI <= 40,
  // full from C2/36 down to Bb1/34), moderate the initial +150% breath-pressure blast and relax the
  // initial lip tension slightly so Bb1 locks onto its bore slot within +-20 c by 100 ms instead of
  // starting +50..+83 c sharp; decays cleanly before 0.4 s so steady held notes are untouched. 0: prior.
  static const bool kTubaLow = knob("PJ_TUBA_LOWENTRY", 1) > 0;
  tubaLowW_ = (kTubaLow && a != kSlur && std::strcmp(inst_.family, "tuba") == 0 && note_ <= 42)
                  ? std::clamp((42.0 - note_) / 6.0, 0.0, 1.0)
                  : 0.0;
  const char* holes = ov && *ov ? ov : played(note_)->holes;
  // (a trombone: the gesture's number is the slide's own speed: its time x 1 / fingers, where the
  // horn takes the square root of what it is given; slower can be steadier, the note arriving
  // with the tube)
  const double fingerSpeed = std::exp2((keyVel_ - 64) / 63.0) *
                             (practised ? (inst_.design->lip->slide ? g.fingers * g.fingers : g.fingers) : 1);
  leadLeft_ = 0;
  if (practised && !g.fails && g.lead > 0) {  // the lips first: the valves follow
    leadLeft_ = g.lead;
    leadHoles_ = holes;
    leadSpeed_ = fingerSpeed;
  } else {
    horn_.setHoles(holes, fingerSpeed);
  }
  if (rested) horn_.slideAhead(sinceOff_);  // the arm moved in the rest
  // (not a section's player: its stabs' onsets are set by the seats' speaking times, and the lead
  // came after the middle seat in one stab of six with the bore faded; brass/arch/int.md)
  // (PJ_BRASS_QUIET_LEGATO=1, a trial: a tongued note out of a sounding one too, while its tongue seals)
  static const bool kQuietLegato = knob("PJ_BRASS_QUIET_LEGATO", 0) > 0;
  quietRestart_ = (rested ? sinceOff_ < 1.0 : kQuietLegato && prevNote_ >= 0) && a != kSlur && !section_;
  blowing_ = true;
  if (!gliding()) earCorr_ = 0;
  earClock_ = 0;
  heardAge_ = 1e9;  // (nothing heard of this note yet)
  heard_ = 0;
  reseatArm_ = false;
  reseatOff_ = 0;
  heldMean_ = heldOff_ = heldWait_ = heldLift_ = 0;  // (every note's own)
  lastCross_ = -1;
  if (a == kSlur && !glide && prevNote_ >= 0 && prevNote_ != note_) {
    // Across partials, the lips lead into the new note: an overshoot, a share
    // of the gap to the next partial beyond it (high up the partials lie a
    // semitone apart: a fixed overshoot lands on the neighbour). On the same
    // partial (valves only) the lips just follow the note.
    const int pn = played(note_)->harmonic, pp = prevPartial_ >= 0 ? prevPartial_ : pn;
    const double dir = note_ > prevNote_ ? 1 : -1;
    slurLipT_ = slurAirT_ = 0.03;
    slurDipT_ = kSlurDipT_;
    if (practised) {
      const double gap = pn != pp ? (dir > 0 ? std::log((pn + 1.0) / pn) : std::log(pn / std::max(1.0, pn - 1.0)))
                                  : std::fabs(note_ - prevNote_) * (M_LN2 / 12);
      slurLip_ = g.lip * gap * dir;
      slurDip_ = g.dip * gap;
      slurLipT_ = std::max(1e-3f, g.lipT);
      slurDipT_ = std::max(1e-3f, g.dipT);
      slurAirT_ = std::max(1e-3f, g.airT);
    } else if (pn != pp) {
      const double gap = dir > 0 ? std::log((pn + 1.0) / pn) : std::log(pn / std::max(1.0, pn - 1.0));
      slurLip_ = kSlurLip_ * gap * dir;
      // Down, the lips come into the note from below (from above it can stay
      // on the sharp side of a jump in the slot); up, from below they can stay
      // on the old partial, bent flat: there they settle from the overshoot.
      slurDip_ = (dir < 0 ? kSlurDip_ : kSlurDipUp_) * gap;
    } else {
      slurLip_ = slurDip_ = 0;
    }
    // Up, the air lifts the note off the old partial; down, a full push can
    // drive a low note into a flat regime of its slot: the player eases off
    // (but without any push the legato has holes).
    slurAir_ = practised ? g.air : dir > 0 ? kSlurAir_ : kSlurAirDown_;
    const SlurGesture none;
    const SlurGesture& s = practised ? g : none;
    setAperture_ = s.aperture;
    setFirm_ = s.firm;
    setFocus_ = s.focus;
    setVowel_ = s.vowel;
    setVowelAt_ = s.vowelAt;
    setT_ = std::max(1e-3f, s.setT);
    sinceSlur_ = 0;
    // (PJ_BRASS_RESEAT_DYN (0.6): the reseat armed only below these dynamics: the flat regime is the soft slots'; the
    // trumpet's loud Bb3 sits 19 c flat tongued too (its loud branch), and lifted at 0.75 it fell back each time, 26 of
    // its slurs 200-270 ms slower to settle for nothing)
    static const double kReseatDyn = knob("PJ_BRASS_RESEAT_DYN", 0.6);
    reseatArm_ = !section_ && dyn_ + breathCtl_ + velDynTarget_ < kReseatDyn;
    reseatClock_ = 0;
    reseatHeard_ = 0;
    reseatVar_ = 1e4;
  }
  prevNote_ = note_;
  // A slur to a low partial: a light touch of the tongue ("legato tongue";
  // without it the new note can settle on the sharp side of a jump in its
  // slot, a stable state 30..50 cents sharp, kept from the old oscillation).
  if (practised && a == kSlur) {
    if (g.tongue > 0) {
      tongueClosed_ = g.tongue;
      tongueRelease_ = 0.003;
      tongueFloor_ = std::clamp(double(g.floor), 0.0, 1.0);
      tongueClock_ = 0;
    }
  } else if (a == kSlur && !glide && kSlurTongue_ > 0 && prevPartial_ >= 0 && played(note_)->harmonic != prevPartial_ &&
      played(note_)->harmonic <= kSlurTongueMax_) {
    tongueClosed_ = kSlurTongue_;
    tongueRelease_ = 0.003;
    tongueFloor_ = kSlurTongueFloor_;
    tongueClock_ = 0;
  }
  // A trombone's slur on one partial: the slide moves, and the soft "da" of
  // the legato tongue dips the air while it travels (without it, a smear; a
  // glide keeps the smear: the glissando).
  if (a == kSlur && !glide && inst_.design->lip->slide && prevPartial_ == played(note_)->harmonic &&
      prevSlideNote_ >= 0 && prevSlideAt_ && *played(note_)->holes != prevSlideAt_) {  // (where the slide was: a glissando's other position is put back above)
    tongueClosed_ = kSlideTongue_;
    tongueRelease_ = 0.012;
    tongueFloor_ = 0.3;
    tongueClock_ = 0;
  }
  prevSlideNote_ = note_;
  prevSlideAt_ = *played(note_)->holes;
  prevPartial_ = played(note_)->harmonic;
  if (a != kSlur) tongueFloor_ = 0;
  switch (a) {
    case kSlur:
      // (a practised start's slow or quick breath is the start's alone: left on, the trumpet's
      // soft E3, begun on a breath 4.8 times slower, slurred to B3 on that slow breath and
      // landed 47 c flat)
      lungAttack_ /= riseX_;
      riseX_ = 1;
      preheard_ = false;
      return;
    case kBreath: {  // the lips start on the breath alone
      static const double kRiseKnob = knob("PJ_BRASS_BREATH_RISE", -1);
      const double kRise = kRiseKnob >= 0 ? kRiseKnob : breathFixFor(inst_) == 2 ? 0.015 : 0.040;
      tongueClosed_ = 0;
      tongueRelease_ = 0.001;
      lungAttack_ = kRise;
      break;
    }
    case kDa:  // a light touch of the tongue
      tongueClosed_ = 0.003;
      tongueRelease_ = 0.004;
      lungAttack_ = 0.008;
      if (cued_ && std::lround(cue_.v[kCueJoin]) == 2) {  // (brushed in a planned line: "da", heard)
        static const double kBrush = knob("PJ_BRASS_BRUSH", 0.012);
        tongueClosed_ = kBrush;
        tongueRelease_ = 0.008;
        tongueFloor_ = 0.1;
      }
      break;
    case kTa:
    case kAccent: {  // the tongue holds the air while the mouth fills, then lets go
      const double v = keyVel_ / 127.0;
      tongueClosed_ = 0.010;
      tongueRelease_ = 0.002 + 0.006 * (1 - v);
      lungAttack_ = 0.008 * std::exp2((64 - keyVel_) / 40.0);
      break;
    }
  }
  // The start as practised for this note (src/slurs.h): the tongue, the breath, the lips' set.
  riseX_ = 1;
  preheard_ = true;
  AttackGesture ag, tone;
  // (PJ_BRASS_STARTFLOOR=1: the start's dynamics kept in the note's calibrated range, as the held note's are (render);
  // the key is lifted to it at most to 64 (noteOn), so a breath turned well down (a volume line's quiet end, -0.5)
  // started the note under its softest dynamics: the horn's F2 after A2 never spoke (-77 dB). On by default since 2026-12-04, heard and approved; 0: as before.)
  static const bool kStartFloor = knob("PJ_BRASS_STARTFLOOR", 1) > 0;
  const double startDyn = kStartFloor ? std::clamp(dyn_ + breathCtl_ + velDynTarget_, dynLo[note_], std::max(dynLo[note_], dynHi[note_]))
                                      : std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0);
  bool started = attackGesture(tabName_.c_str(), note_, startDyn, &ag);
  // (... and out of the note before, as practised for the interval: tools/slurs.py tongued)
  if (toneGesture(tabName_.c_str(), toneFrom, note_, startDyn, toneGap, &tone)) {
    addTone(&ag, tone);
    started = true;
  }
  if (started) {
    tongueRelease_ *= ag.release;
    lungAttack_ *= ag.rise;
    riseX_ = ag.rise;
    slurAir_ = ag.push;
    slurAirT_ = std::max(1e-3f, ag.pushT);
    slurLip_ = ag.lip;
    slurLipT_ = std::max(1e-3f, ag.lipT);
    slurDip_ = 0;
    setAperture_ = ag.aperture;
    setFirm_ = ag.firm;
    setFocus_ = 0;
    setVowel_ = ag.vowel;
    setVowelAt_ = ag.vowelAt;
    setT_ = std::max(1e-3f, ag.setT);
    sinceSlur_ = 0;
  }
  // (the syllable's consonant, Performer::setSyllable: a "d" slower, a "t" quicker)
  tongueRelease_ *= std::exp(-0.6 * sylHard_);
  lungAttack_ *= std::exp(-0.4 * sylHard_);
  tongueRelease_ *= 1 + 0.15 * wander_ * urand();
  lungAttack_ *= 1 + 0.15 * wander_ * urand();
  // The push: less on a breath attack, more on an accent.
  static const double kBreathPushKnob = knob("PJ_BRASS_BREATH_PUSH", -1);
  const double kBreathPush = kBreathPushKnob >= 0 ? kBreathPushKnob : breathFixFor(inst_) == 2 ? 1.0 : 0.5;
  atkPush_ = kAtkP_ * (a == kBreath ? kBreathPush : a == kDa ? 0.8 : 1.0);
  tongueClock_ = 0;
  sinceOn_ = 0;
}

void HornPlayer::windNow(WindFrame* f) const {
  WindPlayer::windNow(f);
  const Embouchure& e = horn_.embouchure();
  f->lung = float(e.lung), f->tongue = float(e.tongue);
  for (int i = 0; i < std::min(4, horn_.valves()); ++i) f->valve[i] = float(horn_.valve(i));
  f->slide = float(1e-3 * horn_.slideHeld()), f->mute = float(horn_.muted());
  if (kBellAim_) f->moves = true, f->down = float(aimAng_[1]), f->side = 0;
  else if (swaying()) f->moves = true, f->down = float(kSwayRest + swayAt_[1] / kSwayArm), f->side = float(swayAt_[0] / kSwayArm);
  else if (kHornBeam_ && horn_.beamBands() > 0) f->moves = true, f->down = 0, f->side = float(M_PI / 6 - hornAng_);
}

void HornPlayer::render(float* out, int n) {
  static const double kSectionEar = knob("PJ_BRASS_EAR", 0.008);
  constexpr int kBlock = 16;
  const LipParams& lp = *inst_.design->lip;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / fs_;
    if (pendingOff_ > 0 && (pendingOff_ -= bdt) <= 0) stopBlowing();
    if (leadLeft_ > 0 && (leadLeft_ -= bdt) <= 0) horn_.setHoles(leadHoles_, leadSpeed_);
    tick(bdt);
    if (gliding()) glideEar();
    if (ear_ && note_ >= 0) earClock_ += bdt;
    {  // wander: breath support (~1 Hz), lips (~2 Hz)
      wanderOn(bdt);
    }
    followVelocity(bdt);
    Embouchure e = horn_.embouchure();
    double lungTarget = 0;
    // Vibrato (from the breath), fading in after 300 ms; a horn player seldom uses it.
    // (performer.h: Vibrato, a rotating complex number, breathing.)
    // (PJ_BRASS_STRAIGHT: in orchestral/classical/Romantic playing — not jazz, pop or ballad —
    // brass play straight unless the file's mod wheel asks for vibrato (wheelVibratoDepth), as the
    // clarinet does (src/reedplayer.cc). 1 (default): all orchestral brass straight; 2: horn and
    // tuba straight, trumpet and trombone keep the director's vibrato; 0: legacy vibrato.)
    const double sv = turnVibrato(bdt);  // (with the director's delay, where there is one: src/windplayer.h)
    static const int kStraight = int(std::lround(knob("PJ_BRASS_STRAIGHT", 1)));
    const bool lightStyle = jazzPiece() || popPiece() || balladPiece();
    const bool hornOrTuba = std::strcmp(inst_.family, "horn") == 0 || std::strcmp(inst_.family, "tuba") == 0;
    const bool straight = !lightStyle && (kStraight == 1 || (kStraight == 2 && hornOrTuba));
    const double vib = straight ? wheelVibratoDepth() : vibratoDepth();
    // (PJ_BRASS_HELD_WANDER, 1: a straight solo brass note held past its attack gets natural breath
    // and lip micro-wander (~1.5-3 c pitch sd, ~0.2-0.4 dB level sd instead of 0.3-0.9 c / 0.1 dB;
    // OrchestraReview Brass #12), ramped in after 0.3 s so attacks, slurs and partial slots stay steady. 0: old.)
    static const double kHeldWander = knob("PJ_BRASS_HELD_WANDER", 1.0);
    const double heldW = kHeldWander > 0 && straight && !section_ && vib < 1e-4
                             ? kHeldWander * std::clamp((sinceOn_ - 0.3) / 0.5, 0.0, 1.0)
                             : 0.0;
    static const bool kHornFf = knob("PJ_HORN_FF_BRASS", 1) > 0;
    const bool isHornFam = std::strcmp(inst_.family, "horn") == 0;
    double hornOver = 0.0;
    if (note_ >= 0) {
      static const bool kDynFree = knob("PJ_DYNFREE", 0) > 0;  // (diagnosis: the dynamics past the note's calibrated range)
      const double wantDyn = std::clamp(dyn_ + breathCtl_ + velDyn_, 0.0, 1.0);
      const double dyn = kDynFree ? wantDyn
                                  : std::clamp(wantDyn, dynLo[note_], std::max(dynLo[note_], dynHi[note_]));
      if (kHornFf && !kDynFree && isHornFam && wantDyn > dyn) hornOver = wantDyn - dyn;
      double f = glideFrequency();  // (a glide: the lips slide through the partials)
      // (a rip: they step from partial to partial of the new note's valves; held between two, the tone died away, -35 dB)
      if (ripActive_ && gliding() && played(note_) && played(note_)->harmonic > 0) {
        const double top = blownHz(note_), one = top / played(note_)->harmonic;
        // (early, and over the top one a little until the landing: stepping half-way, some stuck on the partial under it)
        f = std::max(std::floor(f / one + 0.95) * one, std::min(f, top));
        if (f >= top) f = top + 0.3 * one;
      }
      // ~ f^1.45 (the calibration's choice: x0.65 at F2, x1.4 at A4 of ~ f).
      const double low = kLowHz_ > 0 && kLowP_ != 0 && f < kLowHz_ ? fastPow(kLowHz_ / f, kLowP_) : 1.0;  // (the low register's)
      const double p0 = std::clamp(lp.k * f * fastPow(f / 261.6, 0.45) * low, lp.pressLo, lp.pressHi);
      // The push brings the breath up to a speaking pressure: a loud note's
      // own is most of the way there (pushed as hard, it overblows).
      // Horn lower-octave B1..E2 (partial 2, MIDI <= 40) entry guard (PJ_HORN_LOW_OCT: opt-in,
      // default 0 because full atkPush_ is needed for B1..D2 to speak reliably during calibration).
      static const bool kHornLowOct = knob("PJ_HORN_LOW_OCT", 0) > 0;
      const double hornLowW = (kHornLowOct && isHornFam && note_ <= 40) ? std::clamp((41.0 - note_) / 5.0, 0.0, 1.0) : 0.0;
      const double lowW = std::max(tubaLowW_, hornLowW);
      const double atkP = atkPush_ * (1.0 - 0.45 * lowW);
      const double atkT = kAtkT_ * (1.0 - 0.30 * lowW);
      const double push = std::clamp((1 + atkP) * std::exp(-kDynP_ * (dyn - 0.5)) - 1, 0.0, atkP);
      const double accent = 1 + (0.25 * velAccent_ + push) * std::exp(-sinceOn_ / atkT);
      const double slur = std::exp(-sinceSlur_ / slurLipT_), slurA = std::exp(-sinceSlur_ / slurAirT_);
      if (blowing_) {
        lungTarget = p0 * std::exp(kDynP_ * (dyn - 0.5) * (dyn < 0.5 ? 1 - kSoftAir_ : 1)) * pressTrim[note_] * kP_ * pressScale_ * accent *
                     std::max(0.1, 1 + slurAir_ * slurA);
        // Double F/Bb horn thumb-valve high-register focus (PJ_DOUBLE_HORN_BB=1, OrchestraReview Brass #11):
        // above sounding F4 (written C5), switching to the shorter Bb side gives steadier projection on partials 6..8.
        static const bool kDoubleBb = knob("PJ_DOUBLE_HORN_BB", 1) > 0;
        if (kDoubleBb && std::strcmp(inst_.name, "double-horn") == 0 && note_ >= 65) {
          const double bbW = std::clamp((note_ - 64) / 6.0, 0.0, 1.0);
          lungTarget *= 1.0 + 0.06 * bbW;
        }
        if (shake_ > 0) lungTarget *= 1 + 1.7 * shake_;  // (a shake is blown harder: brighter)
        if (ripActive_) {
          if (gliding()) {
            const double gm = glideMix();
            // Gentle rip support swell (+10% mid-rip, easing back to 0.92x at arrival so the top partial lands cleanly without a +10 dB spike).
            lungTarget *= 1.0 + 0.10 * std::sin(M_PI * gm) - 0.08 * gm * gm;
            ripEndP_ = lungTarget;
          } else {
            ripActive_ = false;
            ripTail_ = 0.06;
          }
        } else if (ripTail_ > 0 && ripEndP_ > 0) {
          const double alpha = std::clamp(ripTail_ / 0.06, 0.0, 1.0);
          lungTarget = ripEndP_ * alpha + lungTarget * (1.0 - alpha);
          ripTail_ = std::max(0.0, ripTail_ - bdt);
        }
      }
      // The lips: calibrated per note and dynamics; the bend; the ear.
      static const double kPrehear = knob("PJ_BRASS_PREHEAR", 1);
      static const bool kPrehearSlur = knob("PJ_BRASS_PREHEAR_SLUR", 0) > 0;
      // (A slide instrument: the wheel moves the arm, General MIDI's +-2 semitones, and the lips follow the
      // pitch it makes; PJ_SLIDE_BEND 0: the lips' roll alone, as the valved brass.)
      static const bool kSlideBend = knob("PJ_SLIDE_BEND", 1) > 0;
      const bool armBend = kSlideBend && horn_.hasSlide() && !section_;  // (a section's seat: its own glide, src/brasssect.cc)
      // (and the vibrato by the arm, research/trombone.md 7.3: +-18 c at the director's usual depth (classical and
      // ballad playing +-10..25), out of any position but 1st, where the arm can only go out and the player
      // keeps the breath's; there and with PJ_SLIDE_VIB 0, the breath's pulse as the other brass)
      static const double kSlideVib = knob("PJ_SLIDE_VIB", 18);
      const bool armVib = armBend && kSlideVib > 0 && horn_.slide() > 20;
      if (armBend) horn_.setSlideBend(200 * roll_ + (armVib ? kSlideVib * vib / 0.05 * sv : 0.0));
      slideVibNow_ = armVib;
      // (The valved brass's vibrato by the jaw, the most common on brass (research/trumpet.md 7: the lips' resonance
      // f_l (1 + A sin), as in NESS): the lips at the director's usual depth x e^(+-PJ_JAW_VIB) (0.036: about +-18 c,
      // by the wheel's 0.06 for ~30), the breath's pulse half with it. Not a section's seat (its own), not the slide's.)
      static const double kJaw = knob("PJ_JAW_VIB", 0.036);
      // (PJ_SLIDE_JAW1: in 1st position the trombone's vibrato by the jaw instead, this share of the valved brass's
      // depth (0: the breath's pulse alone, as before, which moved Bb2, F3, Bb3 and D4 only +-1..2 c while the other
      // positions swing +-15; research/trombone.md 7.3: lip/jaw vibrato +-5..15 c). 0.6 by default since 2026-12-04, heard and approved.)
      static const double kJaw1 = knob("PJ_SLIDE_JAW1", 0.6);
      const bool jaw1 = armBend && !armVib && kJaw1 > 0 && kSlideVib > 0;
      jawVibNow_ = (!armBend || jaw1) && !section_ && kJaw > 0;
      // (PJ_JAW_DOWN: the jaw's swing below the note, x this (1: as above), the lips' mean kept (the swing's own mean,
      // (1 - down) / pi of its depth, taken off; PJ_JAW_DOWN_MEAN=0: not). At the usual depth the swing down took the
      // trumpet's soft D4 and F#4 into their slots' flat regime, where they went on vibrating -10..-70 c (centre -37);
      // with 0.4 every key G3..E5 stays, centred within 6 c, and a phrase's long notes within 2 c (+-10..15 c). 0.6
      // without the mean: centres 3..7 c sharp, and a slurred C4 fell to -43. Deeper vibratos (0.07) still flip D4
      // and F#4. 0.4 by default since 2026-12-04, heard and approved. The horn and the tuba never flipped there; it only narrowed their swing,
      // the horn's +-15 c to +-10: theirs PJ_JAW_DOWN_OTHERS, 1. The muted trumpet flips worse, G3 centred -59 c, C4 -20
      // (without vibrato -0, +6): with 0.4 -2 and -13, D4 -13 -> -3; it takes the trumpet's.)
      static const double kJawDownTp = knob("PJ_JAW_DOWN", 0.4), kJawDownOthers = knob("PJ_JAW_DOWN_OTHERS", 1);
      static const double kJawDownMuted = knob("PJ_JAW_DOWN_MUTED", kJawDownTp);
      const double kJawDown = std::strcmp(inst_.name, "muted-trumpet") == 0 ? kJawDownMuted
                              : std::strcmp(inst_.family, "trumpet") == 0   ? kJawDownTp
                                                                            : kJawDownOthers;
      static const bool kJawMean = knob("PJ_JAW_DOWN_MEAN", 1) > 0;
      // (PJ_JAW_TUBA: the tuba's jaw depth, x this. At 1 its broad low slots follow the lips further, +-30 c at the
      // usual depth (A2 -40..+57), and its G1 went silent within a second (-37 -> -67 dB).)
      // (PJ_JAW_HORN_LOW=1: the horn's jaw depth fading below F#3, x0.25 at F#2 and under. The horn's low slots follow
      // the lips further too, D3 +-35 c at the usual depth (F3 +-15), and F2, F#2 went silent within a second (-41 ->
      // -70 dB; G2 and G#2 at the full wheel); with the jaw off they held. On by default since 2026-12-04, heard and approved; the tuba's 0.5 and its low fade too.)
      static const double kJawTuba = knob("PJ_JAW_TUBA", 0.5);
      static const bool kJawHornLow = knob("PJ_JAW_HORN_LOW", 1) > 0;
      const bool hornNow = std::strcmp(inst_.family, "horn") == 0;
      // (PJ_JAW_TUBA_LOW=1: the tuba's depth falling further below C2, to x0.6 of it at G1 and under: at the full wheel
      // its G1 died at 0.5 and held at 0.35, where the middle swung only +-6..10 c.)
      static const bool kJawTubaLow = knob("PJ_JAW_TUBA_LOW", 1) > 0;
      const double jawInst = std::strcmp(inst_.family, "tuba") == 0
                                 ? kJawTuba * (kJawTubaLow ? std::clamp(0.6 + 0.4 * (note_ - 31) / 5.0, 0.6, 1.0) : 1.0)
                             : hornNow && kJawHornLow        ? std::clamp(0.25 + 0.75 * (note_ - 42) / 12.0, 0.25, 1.0)
                                                             : 1.0;
      const double jawA = jawVibNow_ ? kJaw * jawInst * (jaw1 ? kJaw1 : 1.0) * vib / 0.05 : 0.0;
      const double jaw = jawA * sv * (sv < 0 ? kJawDown : 1.0) - (kJawMean ? jawA * (1 - kJawDown) / M_PI : 0.0);
      // (The wheel down, a trumpeter's lips loosen further than they tighten up: a lip bend reaches about a
      // semitone down on the low partials and little up. The trumpets' 2nd to 5th partials down x e^(-0.12)
      // (E3 -86, C4 -73, F4 -59, D5 -80 c, back in tune after); above, and on the horn and the tuba, x e^(-0.06)
      // as before: there 0.12 fell to the partial below (F5..Bb5) or broke the note (the horn's C3, the tuba's
      // A#1; they break at 0.06 too, weaknesses.md). Up e^(+0.06). PJ_ROLLDOWN=0.06: as before. Not a
      // section's seat: its roll counts ~30 c a unit, src/brasssect.cc.)
      static const double kRollDown = knob("PJ_ROLLDOWN", 0.12);
      const bool trumpet = std::strstr(inst_.name, "trumpet") != nullptr;
      // (The horn's and the tuba's slots are narrower for the model: at e^(-0.06) eleven of their low notes
      // went silent under a full bend and stayed so when the wheel came back (or stayed on another partial),
      // always bending down, never up. Theirs e^(+0.03) up, e^(-0.015) down (PJ_ROLLNARROW): a sweep of every
      // key, down, up and back, leaves one, the horn's F#2, whose ear already holds it 18 c down.)
      static const double kRollNarrow = knob("PJ_ROLLNARROW", 0.03);
      const double rollK = section_ ? kRollLip_
                           : trumpet ? (roll_ < 0 && played(note_)->harmonic <= 5 ? std::max(kRollLip_, kRollDown) : kRollLip_)
                                     : std::min(kRollLip_, kRollNarrow) * (roll_ < 0 ? 0.5 : 1.0);
      // (A note the calibration holds at one dynamics only sits at its slot's edge: half the reach. The horn's
      // F2, blown x1.45 and held at mezzo-forte alone, died at 0.03 and holds at 0.02.)
      const double rollReach = !section_ && dynHi[note_] <= dynLo[note_] + 1e-9 ? 0.5 * rollK : rollK;
      double fl = f * lp.fl * kFl_ * coverAt(note_, dyn) * glideCover(note_, dyn) *
                  std::exp(-kDynLip_ * (dyn - 0.5) + (armBend ? std::log(2.0) * 200 * roll_ / 1200 : rollReach * roll_) + jaw);
      if (ear_) fl *= std::exp(earCorr_);
      // (a section's player: the lips set for its own pitch and the chord's tuning at once, the
      // ear then trimming: ~600 c for the lips' factor's log, as the ear's own slope)
      if (section_) fl *= std::exp((earCents_ + seatCents_ + bendCents_) / 600);
      // (a soloist asked a tuning by ear, the same: the note is heard before it is played, and
      // the lips are set for it from the start. The ear alone starts 0.2 s into the note and
      // reaches under 5 c: asked 12 c low, a trumpet's A4 sat 18 c off through a half-second
      // note. The starts are practised with this, 12 c either side: tools/slurs.py AOCC.)
      // (Only a tongued note for now: the slurs have not been practised with it, and a soft slur
      // into the trumpet's G3 asked 12 c low, the lips pre-set, sagged to 68 c flat.
      // PJ_BRASS_PREHEAR_SLUR=1: slurred notes too, for that practice.)
      else if (ear_ && kPrehear && (preheard_ || kPrehearSlur)) fl *= std::exp(kPrehear * earCents_ / 600);
      fl *= std::exp(reseatNow_ + heldLift_);
      fl *= 1 + (0.004 + 0.0022 * heldW) * wander_ * w2b_;
      // ... then they come into the note from a little below: above, the
      // oscillation can stay on the sharp side of a jump in the slot.
      fl *= std::exp(slurLip_ * slur - slurDip_ * (std::exp(-sinceSlur_ / slurDipT_) - slur) * (sinceSlur_ < 1e8));
      if (shake_ > 0) fl *= std::exp(shake_ * 0.5 * (1 + sv));
      if (tubaLowW_ > 0) fl *= std::exp(-0.025 * tubaLowW_ * std::exp(-sinceOn_ / 0.14));
      e.reed = fl;
      e.lipPress = std::exp(-lp.dynH * kDynH_ * std::max(0.0, dyn - 0.5) - kSoftLips_ * std::max(0.0, 0.5 - dyn));
      // The set through a practised slur: the opening, the lips' firmness, the vowel.
      const double set = sinceSlur_ < 8 * setT_ ? std::exp(-(sinceSlur_ / setT_) * (sinceSlur_ / setT_)) : 0;
      e.lipPress *= std::exp(setAperture_ * set);
      e.lipQ = std::exp(setFirm_ * set);
      {
        static const bool kDoubleBb = knob("PJ_DOUBLE_HORN_BB", 1) > 0;
        if (kDoubleBb && std::strcmp(inst_.name, "double-horn") == 0 && note_ >= 65) {
          const double bbW = std::clamp((note_ - 64) / 6.0, 0.0, 1.0);
          e.lipQ *= 1.0 + 0.12 * bbW;
        }
      }
      // PJ_LIP2_DYN=g: louder, the inward lip mode's share x e^(-g (dyn - 0.5)) (above mezzo-forte
      // only): loud lips open outward (brass/sci.md: at the trumpet's share the loud slot folds into a
      // flat and a sharp branch with the note between them). The lips' pressing (PJ_LIPDYNH) stays its own.
      if (kLip2Dyn_ > 0) e.inward = std::exp(-kLip2Dyn_ * lip2Trim[note_] * std::max(0.0, dyn - 0.5));  // (per note: Calibration::lip2)
      // PJ_LIPCONTACTZ_SOFT=z: the lips' contact damped z of critical up to mezzo-forte, PJ_LIPCONTACTZ
      // from dyn 0.6 (lips pressed harder together, ff, lose more at each closing): the damping that
      // keeps the loud slot whole slowed the trombone's mezzo-forte starts (held settle 146 -> 164 ms).
      if (kContactZSoft_ > 0) e.contactZ = kContactZSoft_ + (1 - kContactZSoft_) * std::clamp((dyn - 0.5) / 0.1, 0.0, 1.0);
      // (the loud contact, PJ_LIPCONTACT_LOUD: the low and middle notes', whose lips swing wide; gone from
      // PJ_LIPCONTACT_LOUDHZ (800) down to 300 Hz under it: a high note's small, tense swing barely closes, and
      // with it the trumpet's C6 fell onto a flat branch, -36 c, where it is in tune without)
      {
        static const double kTop = knob("PJ_LIPCONTACT_LOUDHZ", 800);
        static const double kPow = knob("PJ_LIPCONTACT_LOUDPOW", 2);  // (how it comes in above mezzo-forte: as a square; linearly, a trace of it lifted the C4 2.4 dB at once)
        e.contactLoud = fastPow(std::clamp((dyn - 0.5) / 0.5, 0.0, 1.0), kPow) * std::clamp((kTop - noteFrequency(note_)) / 300, 0.0, 1.0) *
                        contactTrim[note_];  // (the calibration's, per note: Calibration::contact)
      }
      e.tract = setVowel_ * set;
      e.tractHz = noteFrequency(note_) * std::exp2(setVowelAt_);
      if (vowelAmt_ > e.tract) {  // (the syllable's vowel, held through the note)
        e.tract = vowelAmt_;
        e.tractHz = vowelHz_;
      }
      setNow_ = set;
    }
    // Lungs: a fast push, a slower release.
    fillLungs(bdt, lungTarget);
    // (PJ_BRASS_QUIET, ms, 0: off; 4 with PJ_BRASS_STEADY. A tongued note soon after a rest starts
    // against the bore's standing wave from the note before (110 ms on: -17 dB on the horn's F2), and
    // its lips can lock into a weak oscillation 20 dB down (the horn), or an octave down (the tuba).
    // While the tongue seals, that wave is faded with this time constant: the new note starts from a
    // quiet bore.)
    // (With an ff form, 4 ms too (2026-12-04): the trombone's Bb2 at v110 50 ms after an Ab2 settled in 158-170 ms, its
    // level spread 3.5 dB over three players; faded, 103 ms each and 0.1 dB, as a Bb2 alone.)
    // (The solo trombone's by default, 2026-12-04, PJ_BRASS_QUIET_TROMBONE (4 ms; 0: none, as before): its arm moves in the
    // rest, and the old note's wave, sounding on in the moving tube, took the new note to another partial first: over its 852
    // tongued intervals (tools/slurs.py -quick verify-tongued's) 58 -> 38 crack ("du", 60 ms after: 100 -> 39 of 852), the
    // cost mean 336 -> 343 ms (some low soft notes slower into tune); 2 ms 40, 8 ms 49. The legato tongue's too
    // (PJ_BRASS_QUIET_LEGATO) 33, but 2 failed (A4 -> B4 at 0.5 ended -132 c). The tuba's with it 58 -> 70 of 531 failing, the
    // trumpet's cracks 29 -> 26 at a higher cost: not theirs. PJ_BRASS_QUIET set: that for every brass.)
    if (quietS_ < 0) {
      const double q = knob("PJ_BRASS_QUIET", -1);
      // Solo horn quick tongued notes (PJ_BRASS_QUIET_HORN, 4 ms; OrchestraReview Brass #2): fade lingering
      // standing waves in the 3.7 m horn bore during the tongue seal so 50 ms chromatic runs (C#4-D4-Eb4)
      // don't lock onto a flat/wrong partial; 0 restores prior.
      const bool isHorn = std::strcmp(inst_.family, "horn") == 0;
      quietS_ = (q >= 0 ? q : brassSteady() || brassFF(inst_) ? 4 : horn_.hasSlide() ? knob("PJ_BRASS_QUIET_TROMBONE", 4) : isHorn ? knob("PJ_BRASS_QUIET_HORN", 4) : 0) * 1e-3;
    }
    const double kQuiet = quietS_;
    // (faded sample by sample (PJ_BRASS_QUIET_SMOOTH 1): once a block of 16 the bore's wave fell 8 % in a step, a buzz
    // under the tongue: the trombone's onsets' first 30 ms 14.2 dB over the held note above 4 kHz, 5.2 unfaded)
    static const bool kQuietSmooth = knob("PJ_BRASS_QUIET_SMOOTH", 1) > 0;
    const bool fading = kQuiet > 0 && quietRestart_ && tongueClock_ < tongueClosed_;
    if (fading && !kQuietSmooth) horn_.fadeBore(float(std::exp(-bdt / kQuiet)));
    tongueClock_ += bdt;
    sinceOn_ += bdt;
    sinceOff_ += bdt;
    sinceSlur_ += bdt;
    e.tongue = tongueClock_ < tongueClosed_ ? 0 : std::min(1.0, (tongueClock_ - tongueClosed_) / tongueRelease_);
    e.tongue = tongueFloor_ + (1 - tongueFloor_) * e.tongue;
    // (let go once the lungs are down: after 0.06 s, or 0.1, the breath left started the lips again)
    if (tongueEnd_ && (!stopping_ || stopClock_ > 0.13)) stopping_ = tongueEnd_ = false;
    e.tongue *= tongueStop();
    flutterTongue(bdt, 1, e.tongue);  // flutter tongue (or a growl)
    static const double kJawBreath = knob("PJ_JAW_BREATH", 0.5);  // (the breath's pulse under the jaw's vibrato, its share)
    vibNow_ = vib * sv, vibWide_ = vib;  // (told to the picture: windNow)
    e.lung = lung_ * (1 + (slideVibNow_ ? 0.25 : jawVibNow_ ? kJawBreath : 1.0) * vib * sv) * (1 + (0.03 + 0.018 * heldW) * wander_ * w1b_);  // (the arm's vibrato: a little of the breath's with it)
    e.glottis = 1.5e-4;
    e.noise = 0.01 * noiseCtl_ * std::exp(-setFocus_ * setNow_);
    e.air = air_ * std::exp(-setFocus_ * setNow_);
    horn_.setEmbouchure(e);
    if (fading && kQuietSmooth) {
      const float g = float(std::exp(-bdt / m / kQuiet));
      for (int j = 0; j < m; ++j) {
        horn_.fadeBore(g);
        horn_.process(out + i + j, 1);
      }
    } else {
      horn_.process(out + i, m);
    }
    // The ear: once the note has spoken, a slow trim (a fast one hunts: the
    // horn's pitch answers the lips only after the long bore has settled),
    // errors over 5 cents only, and by 0.8 % of the lips' tension at most: the
    // calibration keeps 2 % from where the note would flip or crack (and
    // sustained, a note flips sooner than from silence).
    if (ear_ && note_ >= 0 && earClock_ > 0.2) {
      static const double kSectionDead = knob("PJ_BRASS_EARDEAD", 1);
      listen(out + i, m, earCorr_, earCents_ + seatCents_, earClock_, 600, kEarTau_, section_ ? kSectionDead : 5);
      // (a section's player listens closer, a dead band of 1 c: with 5 c the trombones sat 8 c
      // above their aim; its reach as a soloist's: at 2 % a horn's ear ran away 35 c flat on E4)
      const double reach = section_ ? kSectionEar : 0.008;
      earCorr_ = std::clamp(earCorr_, -reach, reach);
    }
    // A slurred note that settled in its slot's other regime, 20 c or more off where the player hears it
    // should be (the trumpet's soft G3 -> C4 -44 c, G#4 -> F#4 -35, 2026-12-04: beyond the ear's 0.8 %), is lifted
    // (or lowered) once: the lips pushed by PJ_BRASS_RESEAT (the log of their tension, 0: off) over 40 ms, the
    // note then left to the ear. Heard from 0.08 s into the note, 30 ms of it off and settled, before 0.6 s. The trumpet's
    // (0.15 over 40 ms: of its 646 slurs practised 47 landed 15 c or more off the note tongued, 9 with it, 0 with the
    // PJ_SLUR_LAND table; 0.1 lifted G#4 but not C4, 0.35 overshot; a 12 c threshold flipped notes that were right).
    // The horn's slurs broke with it (19 -> 35 of 597), the trombone's 2 -> 1: theirs PJ_BRASS_RESEAT_OTHERS (0).
    // (Heard settled: timed alone from 0.12 s, under -play it caught a join's wanderings and lowered a right D4 to
    // -38 c; with the spread's gate none, and of the 646 slurs 11 off alone, 2 with PJ_SLUR_LAND.)
    // (On by default since 2026-12-04, lifting only (PJ_BRASS_RESEAT_UP) and below dynamics 0.6 (PJ_BRASS_RESEAT_DYN): over
    // the trumpet's 2460 slurs of the grid with PJ_SLUR_LAND, 20 -> 3 land 15 c or more off the note tongued, 1 over 30 c
    // (G#5 -> G5, its G5 wavering +-25 c, never settled enough to be heard), none failing; PJ_BRASS_RESEAT=0: as before.)
    static const double kReseatTp = knob("PJ_BRASS_RESEAT", 0.15), kReseatOthers = knob("PJ_BRASS_RESEAT_OTHERS", 0);
    // (The muted trumpet's own, PJ_BRASS_RESEAT_MUTED, 0.1 since 2026-12-25; 0: as before. Without it its soft slurs into
    // the flat regime waited for the held note's steps below, 0.7 s after the landing: a second movement inside the note,
    // heard. Of 248 slurs, G3..C6 at keys 30 and 60, 44 were over 20 c off 0.25-0.6 s into the note, now 0; its F#5 stays 17 c flat.)
    static const double kReseatMuted = knob("PJ_BRASS_RESEAT_MUTED", 0.1);
    const double kReseat = std::strcmp(inst_.name, "muted-trumpet") == 0 ? kReseatMuted
                           : std::strcmp(inst_.family, "trumpet") == 0  ? kReseatTp
                                                                        : kReseatOthers;
    static const double kReseatC = knob("PJ_BRASS_RESEAT_C", 20);
    static const double kReseatDur = knob("PJ_BRASS_RESEAT_MS", 40) * 1e-3;
    if (!(kReseat > 0)) reseatArm_ = false;  // (no reseat to come: the held note's, below, need not wait for it)
    if (kReseat > 0 && reseatArm_ && note_ >= 0) {
      reseatClock_ += bdt;
      if (!(ear_ && earClock_ > 0.2)) {
        double corr = 0;  // (the ear's own hearing, not its trim)
        listen(out + i, m, corr, (ear_ ? earCents_ : 0.0) + seatCents_, reseatClock_, 600, 1.0, 0);
      }
      // (a period's reading wanders +-20 c and more with the bore's transients: 20 ms of them, and none
      // that is beyond a semitone)
      if (heard_ != reseatLast_ && std::fabs(heard_) < 100) {  // (a new reading, the ear's or this one's)
        reseatLast_ = heard_;
        const double per = 1 / std::max(20.0, blownHz(note_)), k = 1 - std::exp(-per / 0.02);  // (a reading a period)
        reseatVar_ += k * ((heard_ - reseatHeard_) * (heard_ - reseatHeard_) - reseatVar_);
        reseatHeard_ += k * (heard_ - reseatHeard_);
      }
      // (settled: the readings' spread over ~20 ms under 6 c; a join's own wanderings are not a regime)
      if (reseatClock_ > 0.08) {
        // (PJ_BRASS_RESEAT_UP (1): only a note heard flat is lifted, the slot's flat regime; lowered too, a note whose
        // tongued pitch sits sharp (the trumpet's soft A3 +14 c, landing +20) was pushed into that regime, -37 c)
        static const bool kReseatUp = knob("PJ_BRASS_RESEAT_UP", 1) > 0;
        const bool off = kReseatUp ? reseatHeard_ < -kReseatC : std::fabs(reseatHeard_) > kReseatC;
        reseatOff_ = off && reseatVar_ < 36 ? reseatOff_ + bdt : 0;
        if (reseatOff_ > 0.03) {
          reseatT_ = 0;
          reseatDir_ = reseatHeard_ < 0 ? 1 : -1;
          reseatArm_ = false;
        }
      }
      if (reseatClock_ > 0.6) reseatArm_ = false;
    }
    // A held note that falls into its slot's flat regime later, the vibrato's swing having taken it there: the
    // trumpets' soft notes at keys 30-50 under the usual vibrato (-seq "modwheel 0.5"), D4..B4 -17..-52 c for the rest
    // of the note (in tune without it, +1..+7), the ear's 0.8 % too short to bring them back. The player hears the
    // note flat over the vibrato's cycles (the mean of the ear's readings over ~0.3 s) and sets the lips higher for the
    // rest of it: 10 c or more under for 0.25 s, the lips x e^(+PJ_BRASS_HELDRESEAT_STEP) (0.02), at most 0.06, 0.6 s
    // between steps. A one-time push as a slur's landing (the reseat) lifted it for 0.15 s only: the swing took it back.
    // Over G3..E5 at keys 30/42/50 the worst centres 52 -> 15 c. The trumpet and the muted trumpet as soloists;
    // PJ_BRASS_HELDRESEAT=0: not.
    static const bool kHeldReseat = knob("PJ_BRASS_HELDRESEAT", 1) > 0;
    static const double kHeldC = knob("PJ_BRASS_HELDRESEAT_C", 10);
    static const double kHeldStep = knob("PJ_BRASS_HELDRESEAT_STEP", 0.02), kHeldMax = knob("PJ_BRASS_HELDRESEAT_MAX", 0.06);
    if (kHeldReseat && kHeldStep > 0 && std::strstr(inst_.name, "trumpet") && !section_ && ear_ && note_ >= 0 &&
        earClock_ > 0.3 && !reseatArm_ && reseatT_ < 0) {
      if (heard_ != heldLast_ && std::fabs(heard_) < 100) {
        heldLast_ = heard_;
        const double per = 1 / std::max(20.0, blownHz(note_));
        heldMean_ += (1 - std::exp(-per / 0.3)) * (heard_ - heldMean_);
      }
      heldWait_ -= bdt;
      heldOff_ = heldMean_ < -kHeldC && earClock_ > 0.6 ? heldOff_ + bdt : 0;
      if (heldOff_ > 0.25 && heldWait_ <= 0) {
        heldLift_ = std::min(kHeldMax, heldLift_ + kHeldStep);
        heldOff_ = 0;
        heldWait_ = 0.6;
      }
    }
    if (reseatT_ >= 0) {
      reseatT_ += bdt;
      if (reseatT_ > kReseatDur) reseatT_ = -1;
    }
    reseatNow_ = reseatT_ >= 0 ? reseatDir_ * kReseat * std::pow(std::sin(M_PI * reseatT_ / kReseatDur), 2) : 0;
    double at[3] = {0, 0, 0}, turned = 0;  // (standOn: gone this far, turned with it)
    bool went = false;
    if (stand_ > 0 && horn_.beamBands() > 0) {
      const bool on = note_ >= 0;
      if (on && swayRest_ >= 0.3) sway_.newPhrase();
      swayRest_ = on ? 0 : swayRest_ + bdt;
      sway_.stepSeated(bdt, on, std::clamp(dyn_ + breathCtl_ + bellVel_, 0.0, 1.0), 0, cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0,
                       cued_ && cue_.v[kCuePhraseEnd] > 0.5f, sinceOn_, sinceOff_, &swayAt_[0], &swayAt_[1]);
      const double k = stand_ / 0.10;  // (HeldAim's reach)
      at[0] = k * swayAt_[0], at[1] = 0.5 * k * swayAt_[1], at[2] = -0.5 * k * swayAt_[1], turned = at[0] / kSwayArm;
      went = k * (std::fabs(swayAt_[0] - swaySet_[0]) + std::fabs(swayAt_[1] - swaySet_[1])) > 0.0005;
      if (went) swaySet_[0] = swayAt_[0], swaySet_[1] = swayAt_[1];
      if (went && standPosed_) horn_.setBellPose(standRest_[0], standRest_[1] + turned, at);
    }
    if (kBellAim_) {  // (after the ear, as the horn's: the player hears the trumpet, not the hall)
      // Raised towards the hall as the playing grows loud, on an accent, in the high register;
      // lowered into a phrase's end, and between phrases, resting (src/heldaim.h's lift).
      constexpr double deg = M_PI / 180;
      double to = 30 * deg;
      if (note_ >= 0) {
        const double want = std::clamp(dyn_ + breathCtl_ + bellVel_, 0.0, 1.0);
        const double accent = cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0;
        const double high = std::clamp((note_ - 72) / 12.0, 0.0, 1.0);
        to = 15 * deg - 36 * deg * (want - 0.5) - 4 * deg * accent - 3 * deg * high;
        if (cued_ && cue_.v[kCuePhraseEnd] > 0.5f) to += 10 * deg * std::min(1.0, sinceOn_ / 0.8);
      } else if (sinceOff_ < 1.5) {
        to = aimAng_[0];
      }
      aimDrift_ += bdt * 2 * M_PI * 0.09;
      to = std::clamp(to + 1.5 * deg * std::sin(aimDrift_), 0.0, 40 * deg);
      const double a = 1 - std::exp(-bdt / 0.3);
      aimAng_[0] += a * (to - aimAng_[0]);
      aimAng_[1] += a * (aimAng_[0] - aimAng_[1]);
      // (a trumpet's bell beams its upper partials: about -3 dB 20 degrees off its axis, -6 at 30)
      // In a room the bell beams its highs into it (Tube::beamOn: every path, the floor's and the
      // ceiling's too, by its own angle; the sound handed over below); played dry, a shelf.
      if (horn_.beamBands() > 0) {
        if (went || std::abs(aimAng_[1] - aimPosed_) > 0.15 * deg) {
          aimPosed_ = aimAng_[1];
          horn_.setBellPose(aimAng_[1], turned, stand_ > 0 ? at : nullptr);
        }
      } else {
        const double off = aimAng_[1] / (30 * deg), off0 = 0.5;
        aimDb_ = -kTpBeam_ * (off * off - off0 * off0);
        const float g = float(fastPow(10.0, aimDb_ / 20) - 1), k = aimK_;
        for (int j = 0; j < m; ++j) {
          aimLp_ += k * (out[i + j] - aimLp_);
          out[i + j] += g * (out[i + j] - aimLp_);
        }
      }
    }
    if (swaying()) {  // (after the ear, as the trumpet's)
      const bool on = note_ >= 0;
      if (on && swayRest_ >= 0.3) sway_.newPhrase();
      swayRest_ = on ? 0 : swayRest_ + bdt;
      const double loud = std::clamp(dyn_ + breathCtl_ + bellVel_, 0.0, 1.0), high = std::clamp((note_ - 65) / 12.0, 0.0, 1.0);
      const double accent = cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0;
      sway_.stepSeated(bdt, on, loud, high, accent, cued_ && cue_.v[kCuePhraseEnd] > 0.5f, sinceOn_, sinceOff_, &swayAt_[0], &swayAt_[1]);
      if (std::fabs(swayAt_[0] - swaySet_[0]) + std::fabs(swayAt_[1] - swaySet_[1]) > 0.0005) {
        swaySet_[0] = swayAt_[0], swaySet_[1] = swayAt_[1];
        const double at[3] = {swayAt_[0], 0, -swayAt_[1]};
        horn_.setBellPose(kSwayRest + swayAt_[1] / kSwayArm, swayAt_[0] / kSwayArm, at);
      }
    }
    if (kHornBeam_) {  // (after the ear: the player hears the horn, not the hall)
      constexpr double deg = M_PI / 180, ref = 30 * deg;
      const double want = std::clamp(dyn_ + breathCtl_ + bellVel_, 0.0, 1.0);
      const double to = want < 0.5 ? ref + 60 * deg * (0.5 - want) : ref - 50 * deg * (want - 0.5);
      hornAng_ += (1 - std::exp(-bdt / 0.15)) * (to - hornAng_);
      if (horn_.beamBands() > 0) {
        if (went || std::abs(hornAng_ - hornPosed_) > 0.15 * deg) {
          hornPosed_ = hornAng_;
          horn_.setBellPose(hornAng_, turned, stand_ > 0 ? at : nullptr);
        }
      } else {
        // (dry: each band's lobe toward the listener over its lobe at the reference pose)
        const double c = std::cos(hornAng_), c0 = std::cos(ref);
        const float g1 = float(std::pow((1 + c) / (1 + c0), hornN_[0]) - 1);
        const float g2 = float(std::pow((1 + c) / (1 + c0), hornN_[1]) - 1);
        for (int j = 0; j < m; ++j) {
          const float x = out[i + j];
          hornLp_[0] += hornK_[0] * (x - hornLp_[0]);
          hornLp_[1] += hornK_[1] * (x - hornLp_[1]);
          out[i + j] = x + g1 * (hornLp_[1] - hornLp_[0]) + g2 * (x - hornLp_[1]);
        }
      }
    } else if (kBellTurn_) {  // (after the ear: the player hears the horn, not the hall)
      const double want = std::clamp(dyn_ + breathCtl_ + bellVel_, 0.0, 1.0);
      const double db = want < 0.5 ? kBellSoft_ * (0.5 - want) * 2 : kBellLoud_ * (want - 0.5) * 2;
      bellDb_ += (1 - std::exp(-bdt / 0.15)) * (db - bellDb_);
      const float g = float(fastPow(10.0, bellDb_ / 20) - 1), k = float(bellK_);
      for (int j = 0; j < m; ++j) {
        bellLp_ += k * (out[i + j] - bellLp_);
        out[i + j] += g * (out[i + j] - bellLp_);
      }
    }
    // Trombone low-register (C2..E2) and top F5 voicing (PJ_TROMBONE_ENDS=1, OrchestraReview Brass #9):
    // C2..E2 fell 25 dBA under F3..C4 past the key-row's +10 dB floor at E2, and F5 (12th partial)
    // dropped >3 dB under E5; smooth gain trim brings C2..E2 up (+10..+2 dB) and F5 up (+3 dB),
    // leaving F2..E5 (MIDI 41..76) at 0 dB and calibration/pitch untouched; 0 restores prior.
    if (horn_.hasSlide()) {
      static const bool kTbEnds = knob("PJ_TROMBONE_ENDS", 1) > 0;
      double targetGain = 1.0;
      if (kTbEnds && note_ >= 0) {
        if (note_ < 41) targetGain = fastPow(10.0, (2.0 * (41 - note_)) / 20.0);  // E2 +2 .. C2 +10 dB
        else if (note_ >= 77) targetGain = fastPow(10.0, 3.0 / 20.0);             // F5 +3 dB
      }
      tbEndGain_ += (1 - std::exp(-bdt / 0.01)) * (targetGain - tbEndGain_);
      if (std::fabs(tbEndGain_ - 1.0) > 1e-4) {
        const float tg = float(tbEndGain_);
        for (int j = 0; j < m; ++j) out[i + j] *= tg;
      }
    }
    // Horn ff headroom and cuivre bloom past the folded calibrated dynHi (PJ_HORN_FF_BRASS=1,
    // OrchestraReview Brass #3): keeps the lip safely inside its calibrated non-folded pitch slot
    // while extending level monotonically up to v127 (+18 dB per unit dyn above dynHi) and opening
    // the shock-wave brassiness side-chain; at pp..mf (wantDyn <= dynHi) gain is 1.0 bit-for-bit.
    if (isHornFam) {
      horn_.setCuivre(hornOver);
      const double targetFf = kHornFf && hornOver > 0 ? fastPow(10.0, (18.0 * hornOver) / 20.0) : 1.0;
      hornFfGain_ += (1 - std::exp(-bdt / 0.02)) * (targetFf - hornFfGain_);
      if (std::fabs(hornFfGain_ - 1.0) > 1e-4) {
        const float hg = float(hornFfGain_);
        for (int j = 0; j < m; ++j) out[i + j] *= hg;
      }
    }
    if (airIn_.on()) for (int j = 0; j < m; ++j) out[i + j] += airIn_.sample();
    // (the finished sound, the bell's bands for the room; a resampled model's at the output's rate instead: Performer::project)
    if (horn_.beamBands() > 0 && !horn_.beamAtOut()) horn_.feedBeam(out + i, m);
  }
}

}  // namespace pajupilli
