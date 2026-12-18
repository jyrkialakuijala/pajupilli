#include "voice.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>

#include <algorithm>
#include <cmath>
#include <numeric>

#include "flute.h"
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
// memory.
template <class T>
T& as(Tube& t) {
  if (T* p = dynamic_cast<T*>(&t)) return *p;
  std::fprintf(stderr, "voice: the model built for %s is not the one its player takes (Voice::makeModel and makePlayer out of step)\n", t.instrument().name);
  std::abort();
}
}  // namespace

Resampler::Resampler(int inRate, int outRate) {
  // (A rate of 0 or less, an instrument made without its fs: the filter below would be NaN throughout (0 / 0) or
  // read before its table (a negative step). Said, and played as it comes, without resampling.)
  if (inRate <= 0 || outRate <= 0) {
    std::fprintf(stderr, "resampler: a rate of %d Hz to %d Hz is no rate: not resampled\n", inRate, outRate);
    L_ = M_ = 1;
    return;
  }
  const int g = std::gcd(inRate, outRate);
  L_ = outRate / g;
  M_ = inRate / g;
  if (identity()) return;
  // Prototype at L x the input rate; cut-off at 0.45 of the lower rate.
  const int n = L_ * kTaps;
  const double fc = 0.45 * std::min(inRate, outRate) / (double(inRate) * L_);  // cycles / sample
  const double beta = 8.0, c = 0.5 * (n - 1);
  std::vector<double> p(n);
  double sum = 0;
  for (int i = 0; i < n; ++i) {
    const double t = i - c;
    const double sinc = t == 0 ? 2 * fc : std::sin(2 * M_PI * fc * t) / (M_PI * t);
    const double r = t / c;
    p[i] = sinc * besselI0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / besselI0(beta);
    sum += p[i];
  }
  h_.resize(n);
  for (int ph = 0; ph < L_; ++ph)
    for (int k = 0; k < kTaps; ++k) h_[ph * kTaps + (kTaps - 1 - k)] = float(p[k * L_ + ph] * L_ / sum);
  buf_.assign(kTaps, 0.0f);
}

int Resampler::needed(int n) const {
  if (n <= 0) return 0;
  if (identity()) return n;
  return int((j_ + n - 1) * M_ / L_ + 1 - nin_);
}

void Resampler::process(const float* in, float* out, int n) {
  if (n <= 0) return;  // (no outputs: no inputs taken, the history as it was)
  if (identity()) {
    std::copy(in, in + n, out);
    return;
  }
  const int need = needed(n);
  // History of kTaps: an upsampling call can start one input back.
  const int hist = kTaps;
  buf_.resize(hist + need);
  std::copy(in, in + need, buf_.begin() + hist);
  // buf_[hist + m] is input nin_ + m.
  for (int o = 0; o < n; ++o, ++j_) {
    const long long u = j_ * M_;
    const long long i = u / L_;
    const int ph = int(u - i * L_);
    const float* __restrict x = buf_.data() + hist + (i - nin_) - (kTaps - 1);
    const float* __restrict hp = h_.data() + ph * kTaps;
    float s = 0;
    for (int k = 0; k < kTaps; ++k) s += hp[k] * x[k];
    out[o] = s;
  }
  nin_ += need;
  std::copy(buf_.end() - hist, buf_.end(), buf_.begin());
  buf_.resize(hist);
}

const float* Voice::finite(const float* p, int n) {
  if (!p) return p;
  bool ok = true;
  for (int i = 0; i < n; ++i) ok &= std::isfinite(p[i]);
  if (__builtin_expect(ok, 1)) return p;
  zeros_.assign(n, 0.0f);
  return zeros_.data();
}

const float* Voice::side(int n) {
  if (!rs_.identity()) return nullptr;
  return finite(model_->takeSide(n), n);
}

const float* Voice::dipole(int n, int k) {
  if (!rs_.identity()) return nullptr;
  return finite(model_->takeDipole(n, k), n);
}

const float* Voice::dipoleAxes() const { return rs_.identity() ? model_->dipoleAxes() : nullptr; }
void Voice::face(double yaw) { model_->face(yaw); }
const float* Voice::dipoleBeam() const { return rs_.identity() ? model_->dipoleBeam() : nullptr; }
int Voice::dipoleParts() const { return rs_.identity() ? model_->dipoleParts() : 0; }  // (none where dipole() gives none)

int Voice::parts() const { return rs_.identity() || model_->beamAtOut() ? model_->parts() : 0; }
const float* Voice::partPlaces() const { return rs_.identity() || model_->beamAtOut() ? model_->partPlaces() : nullptr; }
const float* Voice::partLobes() const { return rs_.identity() || model_->beamAtOut() ? model_->partLobes() : nullptr; }

int Voice::partsMoved() const { return rs_.identity() || model_->beamAtOut() ? model_->partsMoved() : 0; }

const float* Voice::part(int n, int j) {
  if (!rs_.identity() && !model_->beamAtOut()) return nullptr;
  return finite(model_->takePart(n, j), n);
}

bool Voice::ownEarly() const { return rs_.identity() && model_->ownEarly(); }
bool Voice::ownLate() const { return ownEarly() && model_->ownLate(); }

void Voice::early(int n, float* l, float* r, float g) {
  if (ownEarly()) model_->takeEarly(n, l, r, g);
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
  if (inst.plucked()) return std::unique_ptr<Tube>(new BassModel(inst));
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

Voice::Voice(const Instrument& inst)
    : model_(makeModel(inst)), player_(makePlayer(*model_)), rs_(int(inst.fs), 48000) {
  // Great Highland bagpipe pitch (PJ_BAGPIPE_A, e.g. 475 Hz; 0, and any value up to 200 Hz, which is no pipe's A:
  // concert pitch 440 Hz, OrchestraReview World #3):
  // resamples chanter + drones together by bagA / 440 so all pipes stay locked in just intonation.
  // (Under 200 Hz or over 880 Hz, an octave above concert pitch, is no pipe's A either: the ratio sizes the resampler's buffers, so
  // such a value is refused with a message and concert pitch played.)
  double asked = inst.droneLo >= 0 ? knob("PJ_BAGPIPE_A", 0) : 0;
  if (asked != 0 && !(asked > 200 && asked <= 880)) {  // (0: not set; 75 for 475 is said too)
    static std::atomic<bool> said{false};  // (once, not for every voice)
    if (!said.exchange(true)) std::fprintf(stderr, "PJ_BAGPIPE_A=%g: not a pipe's A (over 200, up to 880 Hz): concert pitch 440 Hz used\n", asked);
    asked = 0;
  }
  const double bagA = bagA_ = asked;
  const bool bagPitch = bagA > 200 && std::fabs(bagA - 440.0) > 0.1;
  if (!bagPitch && ((!tunedToMaqam() && concertPitchCents() == 0) || inst.plucked() || inst.modal() || inst.circuit() || inst.droneLo >= 0)) return;
  if (bagPitch) {
    bend_ = true;
    ratio_ = bagA / 440.0;
  } else {
    for (int k = 0; k < 12; ++k) bend_ |= tubeCents(k) != 0;
    if (!bend_) return;
    ratio_ = std::exp2(concertPitchCents() / 1200.0);
  }
  // 16-tap Kaiser-windowed sinc, 64 phases (and their neighbours, linearly between).
  constexpr int kTaps = 16, kPh = 64;
  const double beta = 7;
  bh_.resize((kPh + 1) * kTaps);
  for (int p = 0; p <= kPh; ++p) {
    double sum = 0;
    for (int k = 0; k < kTaps; ++k) {
      const double t = k - (kTaps / 2 - 1) - double(p) / kPh, x = 0.95 * M_PI * t, r = t / (kTaps / 2);
      const double w = (std::fabs(x) < 1e-9 ? 1 : std::sin(x) / x) * besselI0(beta * std::sqrt(std::max(0.0, 1 - r * r)));
      bh_[p * kTaps + k] = float(w);
      sum += w;
    }
    for (int k = 0; k < kTaps; ++k) bh_[p * kTaps + k] = float(bh_[p * kTaps + k] / sum);
  }
  bin_.assign(kTaps, 0.0f);
}

void Voice::render(float* out, int n, const float* room) {
  if (!bend_) { core(out, n, room); return; }
  constexpr int kTaps = 16, kPh = 64, kBlock = 64;
  for (int i = 0; i < n;) {
    const int m = std::min(kBlock, n - i);
    // The length for the note now (through a glide: between the two), moved as the fingers move, 8 ms.
    const double bagA = bagA_;  // (the constructor's: not read from the environment every block)
    const int note = player_->sounding();
    double want = ratio_;
    if (bagA > 200 && std::fabs(bagA - 440.0) > 0.1) {
      want = bagA / 440.0;
    } else if (note >= 0) {
      const double at = player_->soundingAt(), f = std::floor(at + 1e-9), u = at - f;
      const double c = tubeCents(int(f)) + (u > 1e-9 ? u * (tubeCents(int(f) + 1) - tubeCents(int(f))) : 0.0) + player_->pitchTrim();
      want = std::exp2(c / 1200);
    }
    const double r0 = ratio_, r1 = ratio_ + (want - ratio_) * (1 - std::exp(-m / (0.008 * 48000)));
    const double dr = (r1 - r0) / m;
    ratio_ = r1;
    // (the last output's window ends kTaps further on)
    const double span = frac_ + m * r0 + 0.5 * dr * m * (m + 1);
    const int need = std::max(1, int(span) + 1 + kTaps - int(bin_.size()));
    bout_.resize(need);
    const float* rm = nullptr;
    if (room) {  // (the room's pressure in the model's time)
      broom_.resize(need);
      for (int k = 0; k < need; ++k) {
        const double t = std::min((k + 0.5) * m / need, m - 1.0);
        const int a = int(t);
        const float x0 = room[i + a], x1 = room[i + std::min(a + 1, m - 1)];
        broom_[k] = float(x0 + (t - a) * (x1 - x0));
      }
      rm = broom_.data();
    }
    core(bout_.data(), need, rm);
    bin_.insert(bin_.end(), bout_.begin(), bout_.begin() + need);
    double pos = frac_, r = r0;
    for (int k = 0; k < m; ++k) {
      const int a = int(pos);
      const double ph = (pos - a) * kPh;
      const int p = std::min(kPh - 1, int(ph));
      const float u = float(ph - p);
      const float *h0 = &bh_[p * kTaps], *h1 = h0 + kTaps, *x = &bin_[a];
      float s = 0;
      for (int q = 0; q < kTaps; ++q) s += x[q] * (h0[q] + u * (h1[q] - h0[q]));
      out[i + k] = s;
      r += dr;
      pos += r;
    }
    const int used = int(pos);
    bin_.erase(bin_.begin(), bin_.begin() + used);
    frac_ = pos - used;
    i += m;
  }
}

void Voice::core(float* out, int n, const float* room) {
  if (n <= 0) return;  // (an empty block: nothing to render, and the room's last sample, room[n - 1], is not there)
  const float g = float(instrument().gain * levelTrim(instrument()));
  if (rs_.identity()) {
    if (room) model_->setRoom(room, n);
    player_->render(out, n);
    player_->project(out, n);  // (a lead turned into the room by its phrases: its beam fed; Performer::projectOn)
  } else {
    const int need = rs_.needed(n);
    in_.resize(need);
    if (room) {
      // Linear interpolation to the model's rate (the room's sound is mostly
      // below 5 kHz: the bass flute's 24 kHz sees little aliasing).
      room_.resize(need);
      for (int i = 0; i < need; ++i) {
        const double t = (i + 1) * double(n) / need - 1;  // in input samples
        const int k = int(std::floor(t));
        const double f = t - k;
        const float a = k < 0 ? roomLast_ : room[std::min(k, n - 1)];
        const float b = room[std::min(k + 1, n - 1)];
        room_[i] = float(a + f * (b - a));
      }
      roomLast_ = room[n - 1];
      model_->setRoom(room_.data(), need);
    }
    player_->render(in_.data(), need);
    rs_.process(in_.data(), out, n);
    if (model_->beamAtOut()) player_->project(out, n);  // (its beam fed at the output's rate)
  }
  if (g != 1)
    for (int i = 0; i < n; ++i) out[i] *= g;
}

}  // namespace pajupilli
