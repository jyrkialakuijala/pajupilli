#if defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__
#error "voice.cc relies on IEEE-754 std::isfinite / NaN checks; do not compile with -ffinite-math-only / -ffast-math"
#endif

#include "voice.h"

#include <cstdio>
#include <typeinfo>
#include <cstdlib>
#include <cstring>

#include <algorithm>
#include <climits>
#include <cmath>
#include <numeric>

#include "vmath.h"

#if defined(__GNUC__) || defined(__clang__)
#define PJ_LIKELY(x) __builtin_expect(!!(x), 1)
#define PJ_RESTRICT __restrict
#else
#define PJ_LIKELY(x) (x)
#define PJ_RESTRICT
#endif

#include "flute.h"
#include "knob.h"
#include "maqam.h"
#include "horn.h"
#include "hornplayer.h"
#include "bassinst.h"
#include "modalinst.h"
#include "barsinst.h"
#include "guitarinst.h"
#include "jazzguitar.h"
#include "ebass.h"
#include "fretless.h"
#include "organ.h"
#include "accordion.h"
#include "harmonica.h"
#include "harmonium.h"
#include "tonewheel.h"
#include "harpsichord.h"
#include "hihatinst.h"
#include "kick.h"
#include "percextras.h"
#include "drummachine.h"
#include "clap.h"
#include "woodperc.h"
#include "surdo.h"
#include "belltree.h"
#include "shaker.h"
#include "scrapers.h"
#include "cymbal.h"
#include "timpani.h"
#include "harpinst.h"
#include "tom.h"
#include "metalperc.h"
#include "handdrum.h"
#include "pianoinst.h"
#include "snareinst.h"
#include "sticksnare.h"
#include "clavi.h"
#include "fmsynth.h"
#include "tinepiano.h"
#include "reedpiano.h"
#include "scifi.h"
#include "rain.h"
#include "soundtrack.h"
#include "atmosphere.h"
#include "brightness.h"
#include "goblins.h"
#include "echoes.h"
#include "electricgrand.h"
#include "choir.h"
#include "brasssect.h"
#include "lead.h"
#include "player.h"
#include "reed.h"
#include "reedplayer.h"

namespace pajupilli {
namespace {

double besselI0(double x) {
  double s = 1, t = 1;
  for (int k = 1; k < 30; ++k) {
    t *= (x / (2 * k)) * (x / (2 * k));
    s += t;
  }
  return s;
}

// makePlayer's model as the class its player takes. makeModel and makePlayer are two chains of the same
// predicates kept in step by hand: one that falls out of step (a new family tested in one and not the other) is
// said here at the voice's making and stops the program, where a static_cast went on to play another class's
// memory. What it cannot tell is a wrong player for the right model (the basses' and the guitars' models each have several):
// the first row that fits is taken, so in makePlayer an instrument with a player of its own comes before its family's.
// (plucked(): Kind::kString, every model that is not blown and not a circuit, the organs, choirs and drums with them.)
template <class T>
T& as(Tube& t) {
  if (T* p = dynamic_cast<T*>(&t)) return *p;
  std::fprintf(stderr, "voice: the model built for %s (family %s) is a %s, its player takes a %s (Voice::makeModel and makePlayer out of step)\n", t.instrument().name, t.instrument().family, typeid(t).name(), typeid(T).name());
  std::abort();
}
}  // namespace

Resampler::Resampler(int inRate, int outRate, const char* who) {
  // (A rate of 0 or less, an instrument made without its fs: the filter below would be NaN throughout (0 / 0) or
  // read before its table (a negative step). Said, and marked failed_ (not identity()), without resampling.)
  if (inRate <= 0 || outRate <= 0) {
    std::fprintf(stderr, "%s: a rate of %d Hz to %d Hz is no rate: not resampled\n", who ? who : "resampler", inRate, outRate);
    L_ = M_ = 1;
    failed_ = true;
    return;
  }
  const int g = std::gcd(inRate, outRate);
  L_ = outRate / g;
  M_ = inRate / g;
  if (L_ == M_) return;
  constexpr int kMaxL = 256, kMaxM = 256;
  if (L_ > kMaxL || M_ > kMaxM) {
    std::fprintf(stderr, "%s: a rate ratio of %d Hz to %d Hz needs L=%d, M=%d (over %d): not resampled\n",
                 who ? who : "resampler", inRate, outRate, L_, M_, kMaxL);
    L_ = M_ = 1;
    failed_ = true;
    return;
  }
  // Prototype at L x the input rate; cut-off at 0.45 of the lower rate.
  // Scale per-phase tap count with decimation ratio max(L_, M_) / L_ so downsampling keeps the same
  // relative transition width and anti-aliasing sharpness as upsampling.
  taps_ = (kTaps * std::max(L_, M_) + L_ - 1) / L_;
  const int n = L_ * taps_;
  const double fc = 0.45 * std::min(inRate, outRate) / (double(inRate) * L_);  // cycles / sample
  const double beta = 8.0, c = 0.5 * (n - 1);
  std::vector<double> p(n);
  double sum = 0;
  for (int i = 0; i < n; ++i) {
    const double t = i - c;
    const double sinc = t == 0 ? 2 * fc : std::sin(2 * math::kPi * fc * t) / (math::kPi * t);
    const double r = t / c;
    p[i] = sinc * besselI0(beta * std::sqrt(std::max(0.0, 1 - r * r)));
    sum += p[i];
  }
  h_.resize(n);
  for (int ph = 0; ph < L_; ++ph)
    for (int k = 0; k < taps_; ++k) h_[ph * taps_ + (taps_ - 1 - k)] = float(p[k * L_ + ph] * L_ / sum);
  buf_.assign(taps_, 0.0f);
}

int Resampler::needed(int n) const {
  if (n <= 0) return 0;
  if (L_ == M_) return n;
  const long long idx = j_ + static_cast<long long>(n) - 1;
  const long long q = idx / L_, r = idx % L_;
  if (q > (LLONG_MAX - M_) / M_) return INT_MAX;
  const long long need = q * M_ + (r * M_) / L_ + 1 - nin_;
  if (need <= 0) return 0;
  return need > INT_MAX ? INT_MAX : int(need);
}

void Resampler::process(const float* in, float* out, int n) {
  if (n <= 0) return;  // (no outputs: no inputs taken, the history as it was)
  if (L_ == M_) {
    std::copy(in, in + n, out);
    return;
  }
  const int need = needed(n);
  // History of taps_: an upsampling call can start one input back.
  const int hist = taps_;
  if (need < 0 || need > INT_MAX - hist) {  // (more than can be read at once: silence, not what was in `out`)
    std::fill(out, out + n, 0.0f);
    return;
  }
  if (need > 0) {
    buf_.resize(hist + need);
    std::copy(in, in + need, buf_.begin() + hist);
  }
  // buf_[hist + m] is input nin_ + m.
  for (int o = 0; o < n; ++o, ++j_) {
    const long long u = j_ * M_;
    const long long i = u / L_;
    const int ph = int(u - i * L_);
    const float* PJ_RESTRICT x = buf_.data() + hist + (i - nin_) - (taps_ - 1);
    const float* PJ_RESTRICT hp = h_.data() + ph * taps_;
    float s = 0;
    for (int k = 0; k < taps_; ++k) s += hp[k] * x[k];
    out[o] = s;
  }
  if (need > 0) {
    nin_ += need;
    std::copy(buf_.end() - hist, buf_.end(), buf_.begin());
    buf_.resize(hist);
  }
}

// (each voice for itself, each kind of its outputs and each channel of it: the first block, then the hundredth, the ten
// thousandth .., and at the voice's end how many and from when to when)
void Voice::sayNotFinite(const char* what, int channel, bool fromInput) {
  ++notFinite_;
  const std::string kind = channel < 0 ? std::string(what) : std::string(what) + " " + std::to_string(channel);
  Faults& f = notFiniteOf_[kind];
  if (f.n++ == 0) f.first = blockAt_;
  f.last = blockAt_;
  bool say = f.n == 1;
  for (long long k = 100; k <= f.n; k *= 100) say |= k == f.n;
  if (say) {
    const int k = player_->sounding();
    char keyBuf[48];
    if (k < 0) std::snprintf(keyBuf, sizeof keyBuf, "no key struck yet");
    else std::snprintf(keyBuf, sizeof keyBuf, "the last key struck %d", k);
    std::fprintf(stderr, "%s (player %u, %s): %s (%s, the render's block from %.3f s into its sound): silent there%s\n",
                 model_->instrument().name, seed_, keyBuf,
                 fromInput ? "non-finite input given to it" : "a block of its sound not finite",
                 kind.c_str(), double(blockAt_) / 48000,
                 f.n > 1 ? (" (" + std::to_string(f.n) + " blocks of it by now)").c_str() : "");
  }
}

Voice::~Voice() {
  for (const auto& [kind, f] : notFiniteOf_)
    if (f.n > 1)
      std::fprintf(stderr, "%s (player %u): %lld blocks not finite (%s) silenced in all, from %.3f to %.3f s of its %.3f s\n", model_->instrument().name, seed_, f.n, kind.c_str(), double(f.first) / 48000, double(f.last) / 48000, double(rendered_) / 48000);
}

double Voice::outputGain() const { return instrument().gain * levelTrim(instrument()); }

// The room's pressure as given to it: silence for a block with a NaN / Inf / overflow in it, which would go on in the
// model's air and be told as the instrument's own. Uses roomZeros_ (not zeros_) so bent sub-block finite() calls
// cannot reallocate or shrink the buffer room points into.
const float* Voice::roomFinite(const float* room, int n) {
  if (!room) return room;
  bool ok = true;
  for (int i = 0; i < n; ++i) ok &= std::fabs(room[i]) < kMaxSample;
  if (PJ_LIKELY(ok)) return room;
  sayNotFinite("the room's pressure given to it", -1, true);
  roomZeros_.assign(n, 0.0f);
  return roomZeros_.data();
}

const float* Voice::finite(const float* p, int n, const char* what, int channel) {
  if (!p || n <= 0) return n <= 0 ? nullptr : p;
  bool ok = true;
  for (int i = 0; i < n; ++i) ok &= std::fabs(p[i]) < kMaxSample;
  if (PJ_LIKELY(ok)) return p;
  sayNotFinite(what, channel);
  zeros_.assign(n, 0.0f);
  return zeros_.data();
}

// The last render's resampled channel: null where there is none, or other than the samples rendered were asked for.
const float* Voice::bent(int c, int n) const {
  return n > 0 && c >= 0 && c < int(sideBent_.size()) && sideHeard_[c] && int(sideBent_[c].size()) >= n
             ? sideBent_[c].data() + (sideBent_[c].size() - n)
             : nullptr;
}

const float* Voice::side(int n) {
  if (n <= 0 || !rs_.identity()) return nullptr;
  if (bend_ && !sideBent_.empty()) return finite(bent(0, n), n, "its other side, bent");
  sideDue_ = false;
  return finite(model_->takeSide(n), n, "its other side");
}

// (its dipoles and its early sound are in the model's time: none while it is bent)
const float* Voice::dipole(int n, int k) {
  if (n <= 0 || k < 0 || !rs_.identity() || bend_) return nullptr;
  return finite(model_->takeDipole(n, k), n, "dipole", k);
}

const float* Voice::dipoleAxes() const { return rs_.identity() && !bend_ ? model_->dipoleAxes() : nullptr; }
void Voice::face(double yaw) { model_->face(yaw); }
const float* Voice::dipoleBeam() const { return rs_.identity() && !bend_ ? model_->dipoleBeam() : nullptr; }
int Voice::dipoleParts() const { return rs_.identity() && !bend_ ? model_->dipoleParts() : 0; }  // (none where dipole() gives none)

int Voice::parts() const { return hasParts() ? model_->parts() : 0; }
const float* Voice::partPlaces() const { return hasParts() ? model_->partPlaces() : nullptr; }
const float* Voice::partLobes() const { return hasParts() ? model_->partLobes() : nullptr; }

int Voice::partsMoved() const { return hasParts() ? model_->partsMoved() : 0; }

const float* Voice::part(int n, int j) {
  if (n <= 0 || j < 0 || !hasParts()) return nullptr;
  if (bend_ && !sideBent_.empty()) return finite(bent(j + 1, n), n, "bent part", j);
  return finite(givenPart(n, j), n, "part", j);
}

const float* Voice::givenPart(int n, int j) {
  if (!partsUp()) return model_->takePart(n, j);
  if (j >= int(partUp_.size()) || partUp_[j].empty()) return nullptr;
  std::vector<float>& p = partUp_[j];
  const size_t m = std::min(p.size(), size_t(n));
  partOut_.assign(size_t(n), 0.0f);
  std::copy(p.begin(), p.begin() + long(m), partOut_.begin());
  p.erase(p.begin(), p.begin() + long(m));
  return partOut_.data();
}

bool Voice::ownEarly() const { return rs_.identity() && !bend_ && model_->ownEarly(); }
bool Voice::ownLate() const { return ownEarly() && model_->ownLate(); }

void Voice::early(int n, float* l, float* r, float g) {
  if (n <= 0 || !ownEarly()) return;
  if (!std::isfinite(g)) {
    sayNotFinite("its early sound");
    return;
  }
  // Isolate this voice's early contribution into per-voice scratch buffers and apply the same kMaxSample
  // magnitude guard used by core()/finite()/roomFinite(), preventing runaway finite values from escaping
  // or being misattributed to subsequent voices sharing the bus.
  earlyL_.assign(n, 0.0f);
  earlyR_.assign(n, 0.0f);
  model_->takeEarly(n, earlyL_.data(), earlyR_.data(), g);
  bool ok = true;
  for (int i = 0; i < n; ++i) ok &= std::fabs(earlyL_[i]) < kMaxSample && std::fabs(earlyR_[i]) < kMaxSample;
  if (PJ_LIKELY(ok)) {
    for (int i = 0; i < n; ++i) {
      l[i] += earlyL_[i];
      r[i] += earlyR_[i];
    }
    return;
  }
  sayNotFinite("its early sound");
}

std::unique_ptr<Tube> Voice::makeModel(const Instrument& inst) {
  if (inst.reed()) return std::unique_ptr<Tube>(new Reed(inst));
  if (inst.lip()) return std::unique_ptr<Tube>(new Horn(inst));
  if (inst.circuit()) return std::unique_ptr<Tube>(new Lead(inst));
  if (inst.plucked() && (grandPiano(inst) || harpsichord(inst))) return std::unique_ptr<Tube>(new PianoModel(inst));
  if (inst.plucked() && choirSinger(inst)) return std::unique_ptr<Tube>(new SingerModel(inst));
  if (inst.plucked() && choirInstrument(inst)) return std::unique_ptr<Tube>(new ChoirModel(inst));
  if (inst.plucked() && brassSectionInstrument(inst)) return std::unique_ptr<Tube>(new BrassSectionModel(inst));
  if (inst.plucked() && electricGrand(inst)) return std::unique_ptr<Tube>(new ElectricGrandModel(inst));
  if (inst.plucked() && clavi(inst)) return std::unique_ptr<Tube>(new ClaviModel(inst));
  if (inst.plucked() && fmPiano(inst)) return std::unique_ptr<Tube>(new FmSynthModel(inst));
  if (inst.plucked() && tinepiano(inst)) return std::unique_ptr<Tube>(new TinePianoModel(inst));
  if (inst.plucked() && reedpiano(inst)) return std::unique_ptr<Tube>(new ReedPianoModel(inst));
  if (inst.plucked() && sciFi(inst)) return std::unique_ptr<Tube>(new SciFiModel(inst));
  if (inst.plucked() && fxRain(inst)) return std::unique_ptr<Tube>(new RainModel(inst));
  if (inst.plucked() && fxSoundtrack(inst)) return std::unique_ptr<Tube>(new AeolianModel(inst));
  if (inst.plucked() && fxAtmosphere(inst)) return std::unique_ptr<Tube>(new AtmosphereModel(inst));
  if (inst.plucked() && fxBrightness(inst)) return std::unique_ptr<Tube>(new SingingArcModel(inst));
  if (inst.plucked() && fxGoblins(inst)) return std::unique_ptr<Tube>(new PyrophoneModel(inst));
  if (inst.plucked() && fxEchoes(inst)) return std::unique_ptr<Tube>(new EchoesModel(inst));
  if (inst.plucked() && brushSnare(inst)) return std::unique_ptr<Tube>(new SnareModel(inst));
  if (inst.plucked() && stickSnare(inst)) return std::unique_ptr<Tube>(new StickSnareModel(inst));
  if (inst.plucked() && hiHat(inst)) return std::unique_ptr<Tube>(new HiHatModel(inst));
  if (inst.plucked() && guitarInstrument(inst)) return std::unique_ptr<Tube>(new GuitarModel(inst));
  if (inst.plucked() && fretlessBassInstrument(inst)) return std::unique_ptr<Tube>(new FretlessBassModel(inst));
  if (inst.plucked() && electricBassInstrument(inst)) return std::unique_ptr<Tube>(new ElectricBassModel(inst));
  if (inst.plucked() && organRank(inst)) return std::unique_ptr<Tube>(new OrganModel(inst));
  if (inst.plucked() && accordionInstrument(inst)) return std::unique_ptr<Tube>(new AccordionModel(inst));
  if (inst.plucked() && harmonicaInstrument(inst)) return std::unique_ptr<Tube>(new HarmonicaModel(inst));
  if (inst.plucked() && harmoniumInstrument(inst)) return std::unique_ptr<Tube>(new HarmoniumModel(inst));
  if (inst.plucked() && tonewheelInstrument(inst)) return std::unique_ptr<Tube>(new TonewheelModel(inst));
  if (inst.plucked() && barInstrument(inst)) return std::unique_ptr<Tube>(new BarsModel(inst));
  if (inst.plucked() && jazzKick(inst)) return std::unique_ptr<Tube>(new KickModel(inst));
  if (inst.plucked() && shakerInstrument(inst)) return std::unique_ptr<Tube>(new ShakerModel(inst));
  if (inst.plucked() && cymbal(inst)) return std::unique_ptr<Tube>(new CymbalModel(inst));
  if (inst.plucked() && jazzTom(inst)) return std::unique_ptr<Tube>(new TomModel(inst));
  if (inst.plucked() && melodicTom(inst)) return std::unique_ptr<Tube>(new MelodicTomModel(inst));
  if (inst.plucked() && timpaniInstrument(inst)) return std::unique_ptr<Tube>(new TimpaniModel(inst));
  if (inst.plucked() && harpInstrument(inst)) return std::unique_ptr<Tube>(new HarpModel(inst));
  if (inst.plucked() && metalPerc(inst)) return std::unique_ptr<Tube>(new MetalPercModel(inst));
  if (inst.plucked() && scraper(inst)) return std::unique_ptr<Tube>(new ScraperModel(inst));
  if (inst.plucked() && handDrum(inst)) return std::unique_ptr<Tube>(new HandDrumModel(inst));
  if (inst.plucked() && percExtras(inst)) return std::unique_ptr<Tube>(new PercExtrasModel(inst));
  if (inst.plucked() && drumMachine(inst)) return std::unique_ptr<Tube>(new DrumMachineModel(inst));
  if (inst.plucked() && handClap(inst)) return std::unique_ptr<Tube>(new ClapModel(inst));
  if (inst.plucked() && woodPerc(inst)) return std::unique_ptr<Tube>(new WoodPercModel(inst));
  if (inst.plucked() && surdo(inst)) return std::unique_ptr<Tube>(new SurdoModel(inst));
  if (inst.plucked() && bellTree(inst)) return std::unique_ptr<Tube>(new BellTreeModel(inst));
  if (inst.plucked()) {  // (the strings of BassModel; any other's predicate above has missed it)
    bool strings = false;
    for (const char* f : {"bass", "cello", "viola", "violin", "fiddle"}) strings |= std::strcmp(inst.family, f) == 0;
    if (!strings) {
      std::fprintf(stderr, "voice: no model for %s (family %s)\n", inst.name, inst.family);
      std::abort();
    }
    return std::unique_ptr<Tube>(new BassModel(inst));
  }
  if (inst.modal()) return std::unique_ptr<Tube>(new ModalModel(inst));
  return std::unique_ptr<Tube>(new Flute(inst));
}

std::unique_ptr<Performer> Voice::makePlayer(Tube& t) {
  if (t.instrument().reed()) return std::unique_ptr<Performer>(new ReedPlayer(as<Reed>(t)));
  if (t.instrument().lip()) return std::unique_ptr<Performer>(new HornPlayer(as<Horn>(t)));
  if (t.instrument().circuit()) return std::unique_ptr<Performer>(new LeadPlayer(as<Lead>(t)));
  if (t.instrument().plucked() && harpsichord(t.instrument()))
    return std::unique_ptr<Performer>(new HarpsichordPlayer(as<PianoModel>(t)));
  if (t.instrument().plucked() && grandPiano(t.instrument()))
    return std::unique_ptr<Performer>(new PianoPlayer(as<PianoModel>(t)));
  if (t.instrument().plucked() && choirSinger(t.instrument()))
    return std::unique_ptr<Performer>(new SingerPlayer(as<SingerModel>(t)));
  if (t.instrument().plucked() && choirInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new ChoirPlayer(as<ChoirModel>(t)));
  if (t.instrument().plucked() && brassSectionInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new BrassSectionPlayer(as<BrassSectionModel>(t)));
  if (t.instrument().plucked() && electricGrand(t.instrument()))
    return std::unique_ptr<Performer>(new ElectricGrandPlayer(as<ElectricGrandModel>(t)));
  if (t.instrument().plucked() && clavi(t.instrument()))
    return std::unique_ptr<Performer>(new ClaviPlayer(as<ClaviModel>(t)));
  if (t.instrument().plucked() && fmPiano(t.instrument()))
    return std::unique_ptr<Performer>(new FmSynthPlayer(as<FmSynthModel>(t)));
  if (t.instrument().plucked() && tinepiano(t.instrument()))
    return std::unique_ptr<Performer>(new TinePianoPlayer(as<TinePianoModel>(t)));
  if (t.instrument().plucked() && reedpiano(t.instrument()))
    return std::unique_ptr<Performer>(new ReedPianoPlayer(as<ReedPianoModel>(t)));
  if (t.instrument().plucked() && sciFi(t.instrument()))
    return std::unique_ptr<Performer>(new SciFiPlayer(as<SciFiModel>(t)));
  if (t.instrument().plucked() && fxRain(t.instrument()))
    return std::unique_ptr<Performer>(new RainPlayer(as<RainModel>(t)));
  if (t.instrument().plucked() && fxSoundtrack(t.instrument()))
    return std::unique_ptr<Performer>(new AeolianPlayer(as<AeolianModel>(t)));
  if (t.instrument().plucked() && fxAtmosphere(t.instrument()))
    return std::unique_ptr<Performer>(new AtmospherePlayer(as<AtmosphereModel>(t)));
  if (t.instrument().plucked() && fxBrightness(t.instrument()))
    return std::unique_ptr<Performer>(new SingingArcPlayer(as<SingingArcModel>(t)));
  if (t.instrument().plucked() && fxGoblins(t.instrument()))
    return std::unique_ptr<Performer>(new PyrophonePlayer(as<PyrophoneModel>(t)));
  if (t.instrument().plucked() && fxEchoes(t.instrument()))
    return std::unique_ptr<Performer>(new EchoesPlayer(as<EchoesModel>(t)));
  if (t.instrument().plucked() && barInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new BarsPlayer(as<BarsModel>(t)));
  if (t.instrument().plucked() && guitarHarmonics(t.instrument()))
    return std::unique_ptr<Performer>(new HarmonicsPlayer(as<GuitarModel>(t)));
  if (t.instrument().plucked() && jazzGuitarInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new JazzGuitarPlayer(as<GuitarModel>(t)));
  if (t.instrument().plucked() && guitarInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new GuitarPlayer(as<GuitarModel>(t)));
  if (t.instrument().plucked() && fretlessBassInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new FretlessBassPlayer(as<FretlessBassModel>(t)));
  if (t.instrument().plucked() && pickBassInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new PickBassPlayer(as<ElectricBassModel>(t)));
  if (t.instrument().plucked() && slapBassInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new SlapBassPlayer(as<ElectricBassModel>(t), slapBassInstrument(t.instrument())));
  if (t.instrument().plucked() && electricBassInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new ElectricBassPlayer(as<ElectricBassModel>(t)));
  if (t.instrument().plucked() && organRank(t.instrument()))
    return std::unique_ptr<Performer>(new OrganPlayer(as<OrganModel>(t)));
  if (t.instrument().plucked() && accordionInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new AccordionPlayer(as<AccordionModel>(t)));
  if (t.instrument().plucked() && harmonicaInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new HarmonicaPlayer(as<HarmonicaModel>(t)));
  if (t.instrument().plucked() && harmoniumInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new HarmoniumPlayer(as<HarmoniumModel>(t)));
  if (t.instrument().plucked() && tonewheelInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new TonewheelPlayer(as<TonewheelModel>(t)));
  if (t.instrument().plucked() && hiHat(t.instrument()))
    return std::unique_ptr<Performer>(new HiHatPlayer(as<HiHatModel>(t)));
  if (t.instrument().plucked() && jazzKick(t.instrument()))
    return std::unique_ptr<Performer>(new KickPlayer(as<KickModel>(t)));
  if (t.instrument().plucked() && shakerInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new ShakerPlayer(as<ShakerModel>(t)));
  if (t.instrument().plucked() && cymbal(t.instrument()))
    return std::unique_ptr<Performer>(new CymbalPlayer(as<CymbalModel>(t)));
  if (t.instrument().plucked() && jazzTom(t.instrument()))
    return std::unique_ptr<Performer>(new TomPlayer(as<TomModel>(t)));
  if (t.instrument().plucked() && melodicTom(t.instrument()))
    return std::unique_ptr<Performer>(new MelodicTomPlayer(as<MelodicTomModel>(t)));
  if (t.instrument().plucked() && timpaniInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new TimpaniPlayer(as<TimpaniModel>(t)));
  if (t.instrument().plucked() && harpInstrument(t.instrument()))
    return std::unique_ptr<Performer>(new HarpPlayer(as<HarpModel>(t)));
  if (t.instrument().plucked() && metalPerc(t.instrument()))
    return std::unique_ptr<Performer>(new MetalPercPlayer(as<MetalPercModel>(t)));
  if (t.instrument().plucked() && brushSnare(t.instrument()))
    return std::unique_ptr<Performer>(new SnarePlayer(as<SnareModel>(t)));
  if (t.instrument().plucked() && stickSnare(t.instrument()))
    return std::unique_ptr<Performer>(new StickSnarePlayer(as<StickSnareModel>(t)));
  if (t.instrument().plucked() && scraper(t.instrument()))
    return std::unique_ptr<Performer>(new ScraperPlayer(as<ScraperModel>(t)));
  if (t.instrument().plucked() && handDrum(t.instrument()))
    return std::unique_ptr<Performer>(new HandDrumPlayer(as<HandDrumModel>(t)));
  if (t.instrument().plucked() && percExtras(t.instrument()))
    return std::unique_ptr<Performer>(new PercExtrasPlayer(as<PercExtrasModel>(t)));
  if (t.instrument().plucked() && drumMachine(t.instrument()))
    return std::unique_ptr<Performer>(new DrumMachinePlayer(as<DrumMachineModel>(t)));
  if (t.instrument().plucked() && handClap(t.instrument()))
    return std::unique_ptr<Performer>(new ClapPlayer(as<ClapModel>(t)));
  if (t.instrument().plucked() && woodPerc(t.instrument()))
    return std::unique_ptr<Performer>(new WoodPercPlayer(as<WoodPercModel>(t)));
  if (t.instrument().plucked() && surdo(t.instrument()))
    return std::unique_ptr<Performer>(new SurdoPlayer(as<SurdoModel>(t)));
  if (t.instrument().plucked() && bellTree(t.instrument()))
    return std::unique_ptr<Performer>(new BellTreePlayer(as<BellTreeModel>(t)));
  if (t.instrument().plucked()) {
    BassModel& b = as<BassModel>(t);
    return std::unique_ptr<Performer>(bowedBass(t.instrument()) ? new BowPlayer(b) : new BassPlayer(b));
  }
  if (t.instrument().modal()) return std::unique_ptr<Performer>(new ModalPlayer(as<ModalModel>(t)));
  return std::unique_ptr<Performer>(new Player(as<Flute>(t)));
}

static int safeSampleRate(double fs) {
  return std::isfinite(fs) && fs >= 1.0 && fs <= double(INT_MAX) ? int(std::llround(fs)) : 0;
}

Voice::Voice(const Instrument& inst)
    : model_(makeModel(inst)), player_(makePlayer(*model_)), rs_(safeSampleRate(inst.fs), 48000, inst.name),
      bendParts_(knob("PJ_BEND_PARTS", 1) > 0) {
  // Great Highland bagpipe pitch (PJ_BAGPIPE_A, e.g. 475 Hz; 0, and any value up to 200 Hz, which is no pipe's A:
  // concert pitch 440 Hz, OrchestraReview World #3):
  // resamples chanter + drones together by bagA / 440 so all pipes stay locked in just intonation.
  // (Under 200 Hz or over 880 Hz, an octave above concert pitch, is no pipe's A either: the ratio sizes the resampler's buffers, so
  // such a value is refused with a message and concert pitch played.)
  const double bagA = inst.droneLo >= 0 ? bagpipeResampleHz() : 0;  // (src/reed.cc: 0, or a pipe's A, over 200 up to 880 Hz)
  const bool bagPitch = bagA > 0 && std::fabs(bagA - 440.0) > 0.1;
  if (!bagPitch && ((!tunedToMaqam() && concertPitchCents() == 0) || inst.plucked() || inst.modal() || inst.circuit() || inst.droneLo >= 0)) return;
  // (The others not retuned here, and where they are: src/voice.h, at the class.)
  if (bagPitch) {
    bend_ = bendFixed_ = true;
    ratio_ = bagA / 440.0;
  } else {
    for (int k = 0; k < 12; ++k) bend_ |= tubeCents(k) != 0;
    if (!bend_) return;
    const double cc = concertPitchCents();
    const double raw = std::exp2(cc / 1200.0);
    if (!std::isfinite(raw) || raw < 0.5 || raw > 2.0) {
      std::fprintf(stderr, "%s: the concert pitch's shift, %+.1f c, is not within an octave: %s used\n", inst.name, cc,
                   !std::isfinite(raw) ? "none" : raw < 1 ? "an octave down" : "an octave up");
      ratio_ = std::isfinite(raw) ? std::clamp(raw, 0.5, 2.0) : 1.0;
    } else {
      ratio_ = raw;
    }
  }
  // 16-tap Kaiser-windowed sinc, 64 phases (and their neighbours, linearly between). Apart from Resampler, whose ratio is
  // a fixed L / M: this one's moves with the note. The ratios lie within a semitone of 1 where they follow a
  // note, so the cut-off stays just under the half rate; the bagpipe's fixed one, up to 2, brings it down by as much, or
  // what lies over the output's half rate folded back. Its delay comes on top: 9 samples, 0.19 ms (the history starts
  // with kTaps zeros and the window's centre is its eighth).
  constexpr int kTaps = kBendTaps, kPh = kBendPhases;
  double maxRatio = ratio_;
  if (!bendFixed_) {
    double maxCents = concertPitchCents();
    for (int k = 0; k < 12; ++k) maxCents = std::max(maxCents, tubeCents(k));
    const double r = std::exp2(maxCents / 1200.0);
    if (std::isfinite(r)) maxRatio = std::max(maxRatio, std::clamp(r, 0.5, 2.0));
  }
  const double cut = 0.95 * std::min(1.0, 1.0 / std::max(1.0, maxRatio));
  const double beta = 7;
  bh_.resize((kPh + 1) * kTaps);
  for (int p = 0; p <= kPh; ++p) {
    double sum = 0;
    for (int k = 0; k < kTaps; ++k) {
      const double t = k - (kTaps / 2 - 1) - double(p) / kPh, x = cut * math::kPi * t, r = t / (kTaps / 2);
      const double w = (std::fabs(x) < 1e-9 ? 1 : std::sin(x) / x) * besselI0(beta * std::sqrt(std::max(0.0, 1 - r * r)));
      bh_[p * kTaps + k] = float(w);
      sum += w;
    }
    for (int k = 0; k < kTaps; ++k) bh_[p * kTaps + k] = float(bh_[p * kTaps + k] / sum);
  }
  bin_.assign(kTaps, 0.0f);
}

void Voice::render(float* out, int n, const float* room, bool onward) {
  if (n <= 0) return;
  blockAt_ = rendered_;
  // (what no one took of the last block's side let go: kept, it grew by a float a sample for as long as the voice was heard
  // without its side, or at another rate. In bent mode when channel 0 is drained inside the loop, sideDue_ is false.)
  // (Not between the pieces of one block, onward: the circuits on a board are rendered 4 samples at a time, and from 2026-12-23
  // to 2026-12-26 each piece threw away the one before's side: a pad's width was there 4 samples in 32, a whine at 1500 Hz.)
  if (sideDue_ && !onward) model_->takeSide(0);
  sideDue_ = true;
  if (room) room = roomFinite(room, n);
  if (!bend_) {
    core(out, n, room);
    if (!rs_.identity()) { model_->takeSide(0); sideDue_ = false; }
    rendered_ += n;
    return;
  }
  constexpr int kTaps = kBendTaps, kPh = kBendPhases, kBlock = 64;
  // (The side and the parts too. Until 2026-12-20 they were handed on as the model made them, need samples cut or
  // padded to each block of m: at A = 415 an oboe aimed into the room was broken up at every block.
  // PJ_BEND_PARTS=0: as then.)
  const int nc = bendParts_ && hasParts() ? 1 + model_->parts() : 0;  // (beamAtOut: its parts fed at 48 kHz by core())
  const bool drainSideInLoop = nc > 0 && rs_.identity();
  if (int(sideIn_.size()) != nc) {
    sideIn_.assign(nc, {});  // (lazily initialized to bin_.size() zeros when first heard)
    sideBent_.assign(nc, {});
    sideHeard_.assign(nc, 0);
  }
  for (int c = 0; c < nc; ++c)
    if (sideHeard_[c]) sideBent_[c].resize(n);
  for (int i = 0; i < n;) {
    blockAt_ = rendered_ + i;
    const int m = std::min(kBlock, n - i);
    // The length for the note now (through a glide: between the two), moved as the fingers move, 8 ms.
    const int note = player_->sounding();
    double want = ratio_;
    if (!bendFixed_ && note >= 0) {
      const double at = player_->soundingAt(), f = std::floor(at + 1e-9), u = at - f;
      const double c = tubeCents(int(f)) + (u > 1e-9 ? u * (tubeCents(int(f) + 1) - tubeCents(int(f))) : 0.0) + player_->pitchTrim();
      want = std::exp2(c / 1200);
      // (an octave either way, and a number: the kept samples are counted by it)
      const double asked = want;
      want = std::isfinite(want) ? std::clamp(want, 0.5, 2.0) : ratio_;
      if (want != asked) {
        // (said the first time and every ten thousandth; the sound goes on, so it is not one of the blocks silenced)
        if (++retuneOdd_ == 1 || retuneOdd_ % 10000 == 0)
          std::fprintf(stderr, "%s (player %u): a retuning by x%g asked for: x%g used (%lld times by now)\n", model_->instrument().name, seed_, asked, want, retuneOdd_);
      }
    }
    const double r0 = ratio_, r1 = ratio_ + (want - ratio_) * (1 - std::exp(-m / (0.008 * 48000)));
    const double dr = (r1 - r0) / m;
    ratio_ = r1;
    // (the last output's window ends kTaps further on)
    const double span = frac_ + m * r0 + 0.5 * dr * m * (m + 1);
    // (none where what is kept is enough: rendered sample by sample at a ratio under 1, one was taken each time and less
    // used, and the kept ones, and the delay, grew for as long as the voice sounded)
    const int need = std::max(0, int(span) + 1 + kTaps - int(bin_.size()));
    bout_.resize(need);
    const float* rm = nullptr;
    if (room) {  // (the room's pressure in the model's time)
      broom_.resize(need);
      for (int k = 0; k < need; ++k) {
        const double t = (k + 1) * double(m) / need - 1;  // (from the last block's last sample on, as core()'s)
        const int a = int(std::floor(t));
        const double x0 = a < 0 ? broomLast_ : room[i + std::min(a, m - 1)], x1 = room[i + std::min(a + 1, m - 1)];
        broom_[k] = float(x0 + (t - a) * (x1 - x0));
      }
      broomLast_ = room[i + m - 1];
      rm = broom_.data();
    }
    player_->resampled(r1);
    if (need > 0) core(bout_.data(), need, rm);
    for (int c = 0; c < nc && need > 0; ++c) {
      if (c == 0 && !rs_.identity()) continue;  // (Voice::side() is always null at non-identity rates)
      const float* p = finite(c ? givenPart(need, c - 1) : model_->takeSide(need), need, c ? "bent part" : "its other side, bent", c ? c - 1 : -1);
      if (p && !sideHeard_[c]) {
        sideHeard_[c] = 1;
        sideIn_[c].assign(bin_.size(), 0.0f);  // (in step with bin_ before bin_.insert below)
        sideBent_[c].assign(n, 0.0f);         // (its first: silent until here)
      }
      if (!sideHeard_[c]) continue;
      if (p) sideIn_[c].insert(sideIn_[c].end(), p, p + need);
      else sideIn_[c].insert(sideIn_[c].end(), need, 0.0f);
    }
    bin_.insert(bin_.end(), bout_.begin(), bout_.begin() + need);
    double pos = frac_, r = r0;
    for (int k = 0; k < m; ++k) {
      const int a = int(pos);
      const double ph = (pos - a) * kPh;
      const int p = std::min(kPh - 1, int(ph));
      const float u = float(ph - p);
      const float *h0 = &bh_[p * kTaps], *h1 = h0 + kTaps, *x = &bin_[a];
      float s = 0, w[kTaps];
      for (int q = 0; q < kTaps; ++q) w[q] = h0[q] + u * (h1[q] - h0[q]);
      for (int q = 0; q < kTaps; ++q) s += x[q] * w[q];
      out[i + k] = s;
      for (int c = 0; c < nc; ++c) {
        if (!sideHeard_[c]) continue;
        const float* y = &sideIn_[c][a];
        float sc = 0;
        for (int q = 0; q < kTaps; ++q) sc += y[q] * w[q];
        sideBent_[c][i + k] = sc;
      }
      r += dr;
      pos += r;
    }
    const int used = int(pos);
    bin_.erase(bin_.begin(), bin_.begin() + used);
    for (int c = 0; c < nc; ++c)
      if (sideHeard_[c]) sideIn_[c].erase(sideIn_[c].begin(), sideIn_[c].begin() + used);
    frac_ = pos - used;
    i += m;
  }
  if (drainSideInLoop) sideDue_ = false;
  else if (!rs_.identity()) { model_->takeSide(0); sideDue_ = false; }
  blockAt_ = rendered_;
  rendered_ += n;
}

void Voice::core(float* out, int n, const float* room) {
  if (n <= 0) return;  // (an empty block: nothing to render, and the room's last sample, room[n - 1], is not there)
  const float g = float(outputGain());
  // (the sound itself, as the parts for the room: one NaN would go on through the whole mix, the resampler's memory and
  // the beam's bands; so it is stopped as the player gives it)
  auto clean = [this](float* x, int m, const char* stage) {
    bool ok = true;
    for (int i = 0; i < m; ++i) ok &= std::fabs(x[i]) < kMaxSample;  // (and what is near enough to overflow in the filters and the gain after it)
    if (PJ_LIKELY(ok)) return;
    sayNotFinite(stage);
    std::fill(x, x + m, 0.0f);
  };
  if (rs_.identity()) {
    if (room) model_->setRoom(room, n);
    player_->render(out, n);
    clean(out, n, "its main sound");
    player_->project(out, n);  // (a lead turned into the room by its phrases: its beam fed; Performer::projectOn)
  } else {
    const int need = rs_.needed(n);
    in_.resize(need);
    if (room) {
      // Linear interpolation to the model's rate, no low-pass before it: at 24 kHz every second sample, what the room has
      // over 12 kHz folded down. Not measured; it only presses on the model from outside, and is never heard itself.
      room_.resize(need);
      for (int i = 0; i < need; ++i) {
        const double t = (i + 1) * double(n) / need - 1;  // in input samples
        const int k = int(std::floor(t));
        const double f = t - k;
        const double a = k < 0 ? roomLast_ : room[std::min(k, n - 1)];
        const double b = room[std::min(k + 1, n - 1)];
        room_[i] = float(a + f * (b - a));
      }
      roomLast_ = room[n - 1];
      model_->setRoom(room_.data(), need);
    }
    player_->render(in_.data(), need);
    clean(in_.data(), need, "its main sound");
    rs_.process(in_.data(), out, n);
    clean(out, n, "its main sound, resampled");
    if (partsUp()) {  // (each opening's sound, from the same inputs by the same filter: in step with the main sound)
      const int np = model_->parts();
      while (int(partRs_.size()) < np) partRs_.emplace_back(safeSampleRate(model_->fs()), 48000);
      partUp_.resize(size_t(np));
      for (int j = 0; j < np; ++j) {
        std::vector<float>& p = partUp_[size_t(j)];
        if (p.size() >= 1 << 15) p.clear();  // (nobody takes them: played without a room)
        const float* x = finite(model_->takePart(need, j), need, "part", j);
        if (int(partIn_.size()) < need) partIn_.assign(size_t(need), 0.0f);
        const size_t at = p.size();
        p.resize(at + size_t(n));
        partRs_[size_t(j)].process(x ? x : partIn_.data(), p.data() + at, n);
      }
    }
    if (model_->beamAtOut()) player_->project(out, n);  // (its beam fed at the output's rate)
  }
  if (g != 1) {
    for (int i = 0; i < n; ++i) out[i] *= g;
    clean(out, n, "its main sound after its gain");
  }
}

}  // namespace pajupilli
