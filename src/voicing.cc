#include "voicing.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "decay_data.h"
#include "knob.h"
#include "tails.h"

namespace pajupilli {

namespace {

const DecayTable* tableOf(const char* name) {
  if (!name) return nullptr;
  for (const DecayTable& t : kDecayTables)
    if (std::strcmp(t.name, name) == 0) return &t;
  return nullptr;
}

// (the table's level rises with velocity by 6 dB or more from 40 to 127, each step up: else its
// velocity is more its tone than its level, an FM piano's, and General MIDI's curve is taken)
bool usable(const DecayTable* t) {
  if (!t) return false;
  for (int i = 1; i < 4; ++i)
    if (t->vel[i] <= t->vel[i - 1]) return false;
  return t->vel[3] - t->vel[0] >= 6;
}

const double kAt[4] = {40, 64, 100, 127};
// (General MIDI's curve as tools/velcurve.py takes it: 33.3 dB a decade of velocity)
const double kGmSlope = 33.3;

}  // namespace

int voicingKind(const char* name) {
  if (!name) return 0;
  for (const char* n : {"grand-piano", "bright-piano", "electric-grand", "honky-tonk", "upright-piano", "electric-piano-1",
                        "electric-piano-2", "celesta", "vibraphone", "marimba", "dulcimer", "harp",
                        // (one player's hands or mallets, velocity its loudness: the clavinet, the mallets, the thumbs, the
                        // steel pan's sticks, the koto's picks, a synthesist's keys)
                        "clavi", "clavi-late", "clavi-early", "glockenspiel", "xylophone", "tubular-bells", "kalimba",
                        "steel-drums", "koto", "synth-strings-1", "synth-strings-2", "synth-voice", "synth-brass-1",
                        "synth-brass-2", "choir-pad"})
    if (std::strcmp(n, name) == 0) return 1;
  for (const char* pre : {"pad-", "lead-", "fx-"})
    if (std::strncmp(name, pre, std::strlen(pre)) == 0) return 1;
  // (a section, or a part split among players: a chord's notes are several people's, balanced by listening)
  for (const char* n : {"strings", "slow-strings", "tremolo-strings", "pizzicato-strings", "choir", "voice-oohs", "brass-section",
                        "trumpet", "muted-trumpet", "trombone", "tuba", "horn", "soprano-sax", "alto-sax", "tenor-sax",
                        "baritone-sax", "oboe", "english-horn", "bassoon", "clarinet", "piccolo", "flute", "flute-c", "alto",
                        "bass", "baroque-flute", "recorder", "soprano-recorder", "alto-recorder", "tenor-recorder",
                        "bass-recorder", "panflute", "whistle", "ocarina", "shakuhachi", "shawm", "duduk"})
    if (std::strcmp(n, name) == 0) return 2;
  return 0;
}

bool voicedInstrument(const char* name) { return voicingKind(name) != 0; }

double velocityDb(const char* name, double vel) {
  vel = std::max(1.0, vel);
  const DecayTable* t = tableOf(name);
  if (!usable(t)) return kGmSlope * std::log10(vel / 100);  // (the curve src/velgain_data.h puts every instrument on)
  const double x = std::log(vel);
  int i = 0;
  while (i < 2 && vel > kAt[i + 1]) ++i;  // (the segment; past the ends, the end segments go on)
  const double x0 = std::log(kAt[i]), x1 = std::log(kAt[i + 1]);
  return t->vel[i] + (t->vel[i + 1] - t->vel[i]) * (x - x0) / (x1 - x0);
}

double velocityForDb(const char* name, double db) {
  const DecayTable* t = tableOf(name);
  if (!usable(t)) return 100 * std::pow(10.0, db / kGmSlope);
  int i = 0;
  while (i < 2 && db > t->vel[i + 1]) ++i;
  const double x0 = std::log(kAt[i]), x1 = std::log(kAt[i + 1]);
  return std::exp(x0 + (x1 - x0) * (db - t->vel[i]) / (t->vel[i + 1] - t->vel[i]));
}

bool soundsOver(const char* name, int key, double on, double off, double t, const std::vector<std::pair<double, double>>& pedal) {
  if (off > t + 0.050) return true;
  for (const auto& [d, u] : pedal)
    if (off >= d - 0.010 && off < u) return t < u && tailDb(name, key, t - on) > -15;
  return false;
}

std::vector<double> planVoicing(const std::vector<VoiceNote>& nt, const VoicedPart part[16], VoicingStats* st) {
  static const double kScale = knob("PJ_VOICING", 1.0), kSection = knob("PJ_VOICING_SECTION", 0.67);
  const int n = int(nt.size());
  std::vector<double> out(n, 0.0);
  if (kScale == 0) return out;
  struct Chord { std::vector<int> idx; };
  for (int ch = 0; ch < 16; ++ch) {
    const int kind = voicingKind(part[ch].name);
    if (!kind) continue;
    std::vector<int> mine;
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == ch) mine.push_back(i);
    std::vector<Chord> chords, all;
    for (size_t k = 0; k < mine.size();) {
      Chord c;
      const double t0 = nt[mine[k]].t;
      while (k < mine.size() && nt[mine[k]].t - t0 <= 0.030) c.idx.push_back(mine[k++]);
      if (c.idx.size() >= 2) chords.push_back(c);
      all.push_back(c);
    }
    if (chords.empty()) continue;
    // (a part of chords and single notes: its single notes are voiced too, the tune's like a chord's top, one
    // under a held higher note like an inner voice; else the melody would be louder only where it has a chord
    // under it. A line with a chord now and then: its chords alone.)
    const bool singles = chords.size() >= 0.1 * all.size();
    // (the file's own voicing: its tops louder than the rest, on average)
    double adv = 0;
    for (const Chord& c : chords) {
      int top = c.idx[0];
      double rest = 0;
      for (int i : c.idx) if (nt[i].key > nt[top].key) top = i;
      for (int i : c.idx) if (i != top) rest += nt[i].vel;
      adv += nt[top].vel - rest / double(c.idx.size() - 1);
    }
    adv /= double(chords.size());
    if (st) ++st->parts;
    if (std::fabs(adv) >= 2) { if (st) ++st->played; continue; }
    const double w = part[ch].melody ? 1.0 : 0.0, k = kScale * (kind == 2 ? kSection : 1.0);
    double dTop = k * (3.0 * w + 1.0 * (1 - w)), dInner = k * (-2.5 * w - 1.5 * (1 - w)), dBass = k * (-0.5 * w);
    // (a section's line split now and then (divisi, a second player joining): the line keeps its level, the
    // added notes under it; a keyboard's hand leans into the top instead)
    if (kind == 2 && !singles) dInner -= dTop, dBass -= dTop, dTop = 0;
    for (const Chord& c : all) {
      if (c.idx.size() < 2 && !singles) continue;
      std::vector<int> by = c.idx;
      std::sort(by.begin(), by.end(), [&](int a, int b) { return nt[a].key < nt[b].key; });
      const double t0 = nt[c.idx[0]].t;
      // (a note of the part held over the chord, higher than its top: the tune is that one)
      bool under = false;
      for (int i : mine) {
        if (nt[i].t >= t0 - 0.030) break;
        under |= nt[i].key > nt[by.back()].key && soundsOver(part[ch].name, nt[i].key, nt[i].t, nt[i].off, t0, part[ch].pedal);
      }
      const int lo = nt[by.front()].key;
      for (size_t r = 0; r < by.size(); ++r) {
        const int i = by[r];
        const bool top = r + 1 == by.size() && !under;
        const bool bass = by.size() >= 3 && (r == 0 || (by.size() >= 4 && nt[i].key == lo + 12 && r + 1 < by.size()));
        const double db = top ? dTop : bass ? dBass : dInner;
        if (db == 0) continue;
        out[i] = db;
      }
      if (st) st->chords += by.size() >= 2;
    }
  }
  return out;
}

int voicedVelocity(const char* name, int vel, double db) {
  if (db == 0 || vel <= 0) return vel;
  return std::clamp(int(std::lround(velocityForDb(name, velocityDb(name, vel) + db))), 1, 127);
}

}  // namespace pajupilli
