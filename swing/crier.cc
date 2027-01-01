#include "crier.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../src/puhuja/puhuja.h"
#include "../src/rng.h"
#include "../src/streams.h"
#include "sayings.h"

namespace swing {
namespace {

using puhuja::Ph;
struct Piece { Ph a, b; bool vowel, glides; };  // (a diphthong is two of puhuja's vowels)
struct Name { const char* name; Piece is; double ms; };  // (a consonant's length in a shout, about: what the vowel before it gives away)
constexpr Name kNames[] = {
    {"AA", {Ph::AA, Ph::AA, true, false}, 0}, {"AE", {Ph::AE, Ph::AE, true, false}, 0}, {"AH", {Ph::AH, Ph::AH, true, false}, 0}, {"AO", {Ph::AO, Ph::AO, true, false}, 0},
    {"EH", {Ph::EH, Ph::EH, true, false}, 0}, {"ER", {Ph::ER, Ph::ER, true, false}, 0}, {"IH", {Ph::IH, Ph::IH, true, false}, 0}, {"IY", {Ph::I, Ph::I, true, false}, 0},
    {"UH", {Ph::UH, Ph::UH, true, false}, 0}, {"UW", {Ph::U, Ph::U, true, false}, 0},
    {"EY", {Ph::E, Ph::IH, true, true}, 0}, {"AY", {Ph::A, Ph::IH, true, true}, 0}, {"AW", {Ph::A, Ph::UH, true, true}, 0}, {"OW", {Ph::O, Ph::UH, true, true}, 0},
    {"P", {Ph::P, Ph::P, false, false}, 85}, {"T", {Ph::T, Ph::T, false, false}, 80}, {"K", {Ph::K, Ph::K, false, false}, 85}, {"B", {Ph::B, Ph::B, false, false}, 65},
    {"D", {Ph::D, Ph::D, false, false}, 55}, {"G", {Ph::G, Ph::G, false, false}, 65}, {"CH", {Ph::CH, Ph::CH, false, false}, 110}, {"JH", {Ph::JH, Ph::JH, false, false}, 90},
    {"M", {Ph::M, Ph::M, false, false}, 65}, {"N", {Ph::N, Ph::N, false, false}, 60}, {"NG", {Ph::NG, Ph::NG, false, false}, 70}, {"L", {Ph::L, Ph::L, false, false}, 60},
    {"R", {Ph::RR, Ph::RR, false, false}, 60}, {"W", {Ph::W, Ph::W, false, false}, 65}, {"Y", {Ph::J, Ph::J, false, false}, 60}, {"S", {Ph::S, Ph::S, false, false}, 90},
    {"SH", {Ph::SH, Ph::SH, false, false}, 90}, {"F", {Ph::F, Ph::F, false, false}, 85}, {"Z", {Ph::Z, Ph::Z, false, false}, 65}, {"V", {Ph::VV, Ph::VV, false, false}, 50},
    {"TH", {Ph::TH, Ph::TH, false, false}, 80}, {"DH", {Ph::DH, Ph::DH, false, false}, 45}, {"HH", {Ph::H, Ph::H, false, false}, 65}};

}  // namespace
struct Tone { Piece is; double ms, beat; bool leant; };
namespace {
constexpr double kSpoken = 0.85;  // (its rms)
std::vector<Tone> tonesOf(const char* said) {
  std::vector<Tone> out;
  for (const char* p = said; *p;) {
    std::string name, beat;
    while (*p >= 'A' && *p <= 'Z') name += *p++;
    while ((*p >= '0' && *p <= '9') || *p == '.') beat += *p++;
    const bool leant = *p == '*';
    while (*p == '*' || *p == ' ') ++p;
    for (const Name& n : kNames) if (name == n.name) out.push_back({n.is, n.ms, beat.empty() ? -1 : std::atof(beat.c_str()), leant});
  }
  return out;
}

}  // namespace

Crier::Crier(uint64_t nose, const Throat& who) : who_(who), nose_(nose) {}
Crier::~Crier() = default;

void Crier::begin(int saying, double beat, uint64_t alike) {
  const Saying& said = kSayings[std::clamp(saying, 0, kSaid - 1)];
  pajupilli::Rng rng(alike);
  beat_ = beat, made_.clear(), x_.clear(), asked_.clear(), vowels_.clear();
  const std::vector<Tone> tones = tonesOf(said.sounds);
  // Each vowel has what the consonants after it leave, till the next vowel's beat or the line's end. How long they take depends on their neighbours, and is known
  // once the line is planned, before any of it is computed: so it is planned three times, and each time the vowels take what the last one was off by.
  std::vector<double> gives(tones.size(), 0.0), at;
  for (size_t i = 0; i < tones.size(); ++i) {
    if (!tones[i].is.vowel) continue;
    double rest = 0, next = said.ends;
    for (size_t k = i + 1; k < tones.size(); ++k) { if (tones[k].is.vowel) { next = tones[k].beat; break; } rest += tones[k].ms; }
    gives[i] = 1000 * beat * (next - tones[i].beat) - rest;
  }
  const uint64_t own = rng.next();
  for (int pass = 0; pass < 3; ++pass) {
    plan(tones, gives, own);
    if (pass == 2) break;
    std::vector<std::pair<size_t, double>> began;
    for (const auto& l : synth_->labels()) if (l.word >= 1 && size_t(l.word) <= asked_.size() && asked_[size_t(l.word - 1)] >= 0) began.push_back({whose_[size_t(l.word - 1)], l.start});
    for (size_t k = 0; k + 1 < began.size(); ++k) gives[began[k].first] += 1000 * (beat * (tones[began[k + 1].first].beat - tones[began[k].first].beat) - (began[k + 1].second - began[k].second));
  }
}

void Crier::plan(const std::vector<Tone>& tones, const std::vector<double>& gives, uint64_t own) {
  pajupilli::Rng rng(own);
  asked_.clear(), whose_.clear();
  synth_ = std::make_unique<puhuja::Synth>(48000.0f);
  puhuja::Synth& s = *synth_;
  s.seedNoise(rng.next()), s.seedNose(nose_);  // (one's own nose, the same every time)
  // (as ../src/bandwords.cc has its shouters)
  if (who_.woman != 0) s.setVoiceBlend(who_.woman);
  s.setCarrier(puhuja::Carrier::String), s.setFormantMotion(puhuja::FormantMotion::Planned), s.setTract(puhuja::Tract::Line);
  s.setSpellingRules(false), s.setFricationGain(4.5f), s.setDarkL(true), s.setAspiration(true), s.setEnglish(true), s.setAspirationGain(50, 20);
  s.setVoicedHNoise(0.4f, 0.17f), s.setHTakesVowel(true), s.setPitchControl(0.3f, 3), s.setPitchFlowMin(5);
  s.setLarynx(who_.tract - 0.4f, 0.5f), s.setFoldMass(who_.mass, who_.knee, 2, who_.knee2, 1.5f), s.setPlainClosure(true);
  s.setBaseF0(float(who_.hz * std::exp2((0.8 * rng.sym() - 2) / 12)));
  const double range = 1 + 0.15 * rng.sym();
  size_t last = 0;
  for (size_t i = 0; i < tones.size(); ++i) if (tones[i].is.vowel) last = i;
  int word = 0;
  const auto say = [&](Ph ph, double beatAt, size_t i, const puhuja::Synth::Shape& shape, double from, double to) {
    s.setWord(++word), asked_.push_back(beatAt), whose_.push_back(i);
    if (tones[i].is.vowel) s.setPitch(float(range * from)), s.setPitchEnd(float(range * to));
    s.shapeNext(shape), s.push(ph, word == 1);
  };
  for (size_t i = 0; i < tones.size(); ++i) {
    const Tone& t = tones[i];
    puhuja::Synth::Shape shape;
    if (!t.is.vowel) {
      shape.flap = t.is.a == Ph::T && i > 0 && i + 1 < tones.size() && tones[i - 1].is.vowel && tones[i + 1].is.vowel && !tones[i + 1].leant;  // ("it a..", "out of")
      say(shape.flap ? Ph::D : t.is.a, -1, i, shape, 0, 0);
      continue;
    }
    const double ms = std::max(45.0, gives[i]), from = i == last ? 4 : t.leant ? 3 : 1, to = i == last ? -4 : t.leant ? 2 : 1;  // (semitones: up on what is leant on, and down at the end)
    const double turn = 0.4 * from + 0.6 * to;
    shape.ms = float(t.is.glides ? 0.62 * ms : ms);
    say(t.is.a, t.beat, i, shape, from, t.is.glides ? turn : to);
    if (t.is.glides) shape.ms = float(0.38 * ms), say(t.is.b, -1, i, shape, turn, to);
  }
  s.finish();
  s.setExpression({{0.0, 1.2f, 0, 5, 0, 0.05f, 0.85f}});
}

bool Crier::prepare(int n) {
  if (!synth_) return false;
  const size_t had = made_.size();
  made_.resize(had + size_t(n));
  const size_t got = synth_->pull(made_.data() + had, size_t(n));
  made_.resize(had + got);
  if (got == size_t(n) && made_.size() < 48000 * 6) return true;
  finish();
  return false;
}

// Laid on the beat: all of it moved so that its vowels are, on the whole, where they were asked; and made as loud as
// the other lines on the whole: by its loudest syllable a long line came out 4 dB softer than a short one.
void Crier::finish() {
  double apart = 0;
  for (const auto& l : synth_->labels()) if (l.word >= 1 && size_t(l.word) <= asked_.size() && asked_[size_t(l.word - 1)] >= 0) vowels_.push_back({asked_[size_t(l.word - 1)], l.start}), apart += l.start - asked_[size_t(l.word - 1)] * beat_;
  apart /= double(std::max<size_t>(1, vowels_.size()));
  for (Heard& v : vowels_) v.at = (v.at - apart) / beat_;
  const long from = std::lround((apart - kLead) * 48000);
  std::vector<double> power;  // (by 0.05 s)
  double best = 1e-12, sum = 0;
  int loud = 0;
  for (size_t i = 0; i + 2400 <= made_.size(); i += 480) {
    double e = 0;
    for (size_t j = i; j < i + 2400; ++j) e += double(made_[j]) * made_[j];
    power.push_back(e / 2400), best = std::max(best, e / 2400);
  }
  for (double p : power) if (p > 0.01 * best) sum += p, ++loud;  // (what is over 20 dB under its loudest: not the rests)
  const float g = float(kSpoken / std::sqrt(std::max(1e-12, sum / std::max(1, loud))));
  x_.assign(size_t(std::max(0l, long(made_.size()) - from)), 0.0f);
  for (size_t k = 0; k < x_.size(); ++k) if (long(k) + from >= 0) x_[k] = g * made_[size_t(long(k) + from)];
  while (!x_.empty() && std::fabs(x_.back()) < 1e-4f) x_.pop_back();
  synth_.reset(), made_.clear(), made_.shrink_to_fit();
}

std::vector<float> cry(int who, int saying, double beat, uint64_t seed) {
  Crier c(pajupilli::streamSeed(pajupilli::Stream::kCallNose, uint32_t(16 + who)), kThroats[who]);
  pajupilli::Rng all(seed);
  for (int k = 0; k < who; ++k) all.next();
  c.begin(saying, beat, all.next());
  while (c.prepare(4800)) {}
  return c.sound();
}

}  // namespace swing
