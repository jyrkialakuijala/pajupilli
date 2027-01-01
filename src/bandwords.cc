#include "bandwords.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "knob.h"
#include "puhuja/puhuja.h"
#include "rng.h"

namespace pajupilli {
namespace {

using puhuja::Ph;
using puhuja::Synth;

// One sound: for a vowel its length (ms) and its pitch at its beginning and its end (semitones over the speaker's shouting
// pitch); a consonant's 0: its own.
struct Sound { Ph ph; float ms = 0, st = 0, end = 0; bool word = false, beat = false; };
struct Word { const char* text; std::vector<Sound> s; };

const std::vector<Word>& words() {
  static const std::vector<Word> w = {
      {"yeah", {{Ph::I, 70, 0, 2, true}, {Ph::EH, 190, 3, 2, false, true}, {Ph::AE, 220, 1, -6}}},
      {"pick it", {{Ph::P, 0, 0, 0, true}, {Ph::IH, 90, 4, 3, false, true}, {Ph::K, 120}, {Ph::IH, 120, 0, -5}, {Ph::T}}},
      {"go on", {{Ph::G, 0, 0, 0, true}, {Ph::O, 130, 0, 1}, {Ph::UH, 80, 1, 1}, {Ph::AA, 240, 4, -4, true, true}, {Ph::N, 100}}},
      {"one more", {{Ph::W, 0, 0, 0, true}, {Ph::AH, 130, 1, 1}, {Ph::N}, {Ph::M, 0, 0, 0, true}, {Ph::AO, 250, 4, -2, false, true}, {Ph::RR, 110}}},
      {"one more time",
       {{Ph::W, 0, 0, 0, true}, {Ph::AH, 120, 2, 2}, {Ph::N}, {Ph::M, 0, 0, 0, true}, {Ph::AO, 120, 2, 2}, {Ph::RR, 60},
        {Ph::T, 0, 0, 0, true}, {Ph::A, 230, 4, 1, false, true}, {Ph::IH, 110, 1, -4}, {Ph::M, 110}}},
      {"take it again",
       {{Ph::T, 0, 0, 0, true}, {Ph::E, 90, 3, 3}, {Ph::IH, 60, 3, 2}, {Ph::K}, {Ph::IH, 80, 1, 1}, {Ph::T}, {Ph::AH, 70, 0, 0, true}, {Ph::G},
        {Ph::EH, 240, 4, -4, false, true}, {Ph::N, 90}}},
      {"last time",
       {{Ph::L, 0, 0, 0, true}, {Ph::AE, 190, 3, 2}, {Ph::S}, {Ph::T, 0, 0, 0, true}, {Ph::A, 230, 3, 0, false, true}, {Ph::IH, 120, 0, -5}, {Ph::M, 110}}},
      {"take it home",
       {{Ph::T, 0, 0, 0, true}, {Ph::E, 90, 2, 2}, {Ph::IH, 60, 2, 2}, {Ph::K}, {Ph::IH, 80, 1, 1}, {Ph::T}, {Ph::H, 0, 0, 0, true},
        {Ph::O, 230, 4, 1, false, true}, {Ph::UH, 110, 1, -4}, {Ph::M, 120}}},
      {"bring it on home",
       {{Ph::B, 0, 0, 0, true}, {Ph::RR}, {Ph::IH, 110, 2, 2}, {Ph::NG}, {Ph::IH, 80, 1, 1}, {Ph::T}, {Ph::AO, 120, 2, 2, true}, {Ph::N}, {Ph::H, 0, 0, 0, true},
        {Ph::O, 230, 4, 1, false, true}, {Ph::UH, 110, 1, -4}, {Ph::M, 120}}},
      {"banjo", {{Ph::B, 0, 0, 0, true}, {Ph::EH, 170, 4, 3, false, true}, {Ph::N}, {Ph::JH}, {Ph::O, 190, 0, -1}, {Ph::UH, 90, -2, -6}}},
      {"fiddle", {{Ph::F, 0, 0, 0, true}, {Ph::IH, 70, 4, 4, false, true}, {Ph::EH, 60, 4, 3}, {Ph::D}, {Ph::UH, 150, 0, -2}, {Ph::L, 60}}},
      {"guitar", {{Ph::G, 0, 0, 0, true}, {Ph::IH, 80, 1, 1}, {Ph::T}, {Ph::AA, 250, 4, -2, false, true}, {Ph::RR, 120}}},
      {"mandolin",
       {{Ph::M, 0, 0, 0, true}, {Ph::AE, 150, 4, 3, false, true}, {Ph::N}, {Ph::D}, {Ph::AH, 70, 1, 1}, {Ph::L}, {Ph::IH, 150, 1, -5}, {Ph::N, 90}}},
      {"bass", {{Ph::B, 0, 0, 0, true}, {Ph::E, 180, 4, 2, false, true}, {Ph::IH, 120, 2, -4}, {Ph::S}}},
  };
  return w;
}

// The four: their shouting pitch, their folds (mass x, where the register turns, Hz), their tract (cm), and where between a
// man's voice and a woman's (as src/jazzsinger.cc's voices).
struct Speaker { float f0, mass, knee, knee2, tract, woman, rate; };
const Speaker kSpeaker[4] = {
    {212, 0.75f, 247, 330, 0.0f, 0.0f, 1.0f},
    {168, 1.05f, 220, 300, 0.6f, -0.1f, 1.08f},
    {240, 0.62f, 262, 350, -0.3f, 0.1f, 0.94f},
    {345, 0.30f, 470, 630, 0.0f, 1.0f, 0.96f},
};

bool isVowel(Ph p) { return p <= Ph::ER; }

}  // namespace

const char* callWordText(CallWord w) { return words()[std::size_t(w)].text; }

SpokenCall speakCall(CallWord w, int who, double strength, std::uint64_t seed) {
  const Speaker& q = kSpeaker[who & 3];
  const Word& word = words()[std::size_t(w)];
  Rng rng(seed);
  strength = std::clamp(strength, 0.0, 1.0);
  SpokenCall out;
  static const double kPress = knob("PJ_CALL_PRESS", 1.5), kAdd = knob("PJ_CALL_ADDUCT", 0.85), kOpen = knob("PJ_CALL_OPEN", 0.05), kPitch = knob("PJ_CALL_PITCH", 0);
  Synth s(48000);
  s.seedNoise(seed);
  s.seedNose(streamSeed(Stream::kCallNose, uint32_t(who & 3)));  // (the speaker's own nose, the same at each of their calls)
  if (q.woman != 0) s.setVoiceBlend(q.woman);
  s.setCarrier(puhuja::Carrier::String);
  s.setFormantMotion(puhuja::FormantMotion::Planned);
  s.setTract(puhuja::Tract::Line);
  s.setSpellingRules(false);
  s.setFricationGain(4.5f);
  s.setDarkL(true);
  s.setAspiration(true);
  s.setEnglish(true);
  s.setAspirationGain(50, 20);
  s.setVoicedHNoise(0.4f, 0.17f);
  s.setHTakesVowel(true);
  s.setPitchControl(0.3f, 3);
  s.setPitchFlowMin(5);  // (the default flow, said so that its cycles are timed on a shallow flow too: larynx.cc, 2026-12-22)
  s.setLarynx(q.tract - 0.4f, 0.5f);  // (a shout's larynx is up)
  s.setFoldMass(q.mass, q.knee, 2, q.knee2, 1.5f);
  s.setPlainClosure(true);
  const double up = 0.8 * rng.sym() + 1.5 * (strength - 0.8) + kPitch, slow = q.rate * (1 + 0.06 * rng.sym());
  s.setBaseF0(float(q.f0 * std::exp2(up / 12)));
  const float range = float(1 + 0.15 * rng.sym());
  std::size_t beat = 0, k = 0;
  for (const Sound& d : word.s) {
    s.setWord(int(k) + 1);
    Synth::Shape sh;
    if (d.ms > 0) sh.ms = float(d.ms * slow);
    sh.flap = d.ph == Ph::D && w == CallWord::kFiddle;
    if (isVowel(d.ph)) {
      if (d.beat) beat = k;
      s.setPitch(range * d.st);
      s.setPitchEnd(range * d.end);
    }
    s.shapeNext(sh);
    s.push(d.ph, d.word);
    ++k;
  }
  s.finish();
  s.setExpression({{0.0, float(kPress * (0.85 + 0.15 * strength)), 0, 5, 0, float(kOpen), float(kAdd)}});
  std::vector<float> buf(4800);
  for (;;) {
    const std::size_t n = s.pull(buf.data(), buf.size());
    out.x.insert(out.x.end(), buf.begin(), buf.begin() + long(n));
    if (n < buf.size() || out.x.size() > 48000 * 4) break;
  }
  double first = 1e9;
  for (const Synth::Label& l : s.labels()) {
    if (l.word >= 1) first = std::min(first, l.start);
    if (l.word == int(beat) + 1) { out.beatAt = l.start; }
  }
  // Cut the silence before it (a sharp breath stays: 60 ms), and normalise the loudest 50 ms.
  const std::size_t cut = std::size_t(std::max(0.0, first - 0.06) * 48000);
  if (first < 1e8 && cut < out.x.size()) {
    out.x.erase(out.x.begin(), out.x.begin() + long(cut));
    out.beatAt -= double(cut) / 48000;
  }
  double best = 1e-12;
  for (std::size_t i = 0; i + 2400 <= out.x.size(); i += 480) {
    double e = 0;
    for (std::size_t j = i; j < i + 2400; ++j) e += double(out.x[j]) * out.x[j];
    best = std::max(best, e / 2400);
  }
  const float g = float(0.1 * (0.6 + 0.4 * strength) / std::sqrt(best));
  for (float& v : out.x) v *= g;
  return out;
}

}  // namespace pajupilli
