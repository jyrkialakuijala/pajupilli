// Live: ALSA audio out, ALSA sequencer MIDI in (the 25-key MIDI controller).
//
// One thread: read the pending MIDI events, render one period, write it.
// The blocking write paces the loop. Latency from a key to sound: the MIDI
// event waits at most one period (1.3 ms), the tongue seals for 2-4 ms, then
// the audio buffer (2-3 periods, 2.7-4 ms) plus the sound server.
#include "live.h"

#include <alsa/asoundlib.h>
#include <sched.h>
#include <sys/mman.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <vector>

#include "bassinst.h"
#include "pianoinst.h"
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
#include "controlline.h"
#include "electricgrand.h"
#include "ensemble.h"
#include "lead.h"
#include "player.h"

namespace pajupilli {
namespace {

std::atomic<bool> gStop{false};
void onSignal(int) { gStop = true; }

snd_pcm_t* openPcm(const LiveOptions& o, bool* isFloat, snd_pcm_uframes_t* period) {
  snd_pcm_t* pcm = nullptr;
  // Ask PipeWire for a graph quantum of one period (else it may run at 1024
  // frames, 21 ms). The user's own PIPEWIRE_LATENCY wins.
  char lat[32];
  std::snprintf(lat, sizeof lat, "%d/48000", o.period);
  setenv("PIPEWIRE_LATENCY", lat, 0);
  int err = snd_pcm_open(&pcm, o.device.c_str(), SND_PCM_STREAM_PLAYBACK, 0);
  if (err < 0) {
    std::fprintf(stderr, "audio: cannot open %s: %s\n", o.device.c_str(), snd_strerror(err));
    return nullptr;
  }
  snd_pcm_hw_params_t* hw;
  snd_pcm_hw_params_alloca(&hw);
  snd_pcm_hw_params_any(pcm, hw);
  snd_pcm_hw_params_set_access(pcm, hw, SND_PCM_ACCESS_RW_INTERLEAVED);
  *isFloat = snd_pcm_hw_params_set_format(pcm, hw, SND_PCM_FORMAT_FLOAT_LE) == 0;
  if (!*isFloat) snd_pcm_hw_params_set_format(pcm, hw, SND_PCM_FORMAT_S16_LE);
  snd_pcm_hw_params_set_channels(pcm, hw, 2);
  unsigned rate = 48000;
  snd_pcm_hw_params_set_rate_near(pcm, hw, &rate, nullptr);
  snd_pcm_uframes_t per = o.period, buf = o.period * o.periods;
  snd_pcm_hw_params_set_period_size_near(pcm, hw, &per, nullptr);
  snd_pcm_hw_params_set_buffer_size_near(pcm, hw, &buf);
  if ((err = snd_pcm_hw_params(pcm, hw)) < 0) {
    std::fprintf(stderr, "audio: hw params: %s\n", snd_strerror(err));
    snd_pcm_close(pcm);
    return nullptr;
  }
  snd_pcm_hw_params_get_period_size(hw, &per, nullptr);
  snd_pcm_hw_params_get_buffer_size(hw, &buf);
  if (rate != 48000) std::fprintf(stderr, "audio: warning, rate is %u, not 48000\n", rate);
  snd_pcm_sw_params_t* sw;
  snd_pcm_sw_params_alloca(&sw);
  snd_pcm_sw_params_current(pcm, sw);
  snd_pcm_sw_params_set_start_threshold(pcm, sw, per);
  snd_pcm_sw_params_set_avail_min(pcm, sw, per);
  snd_pcm_sw_params(pcm, sw);
  *period = per;
  std::fprintf(stderr, "audio: %s, %s, period %lu, buffer %lu frames (%.1f ms)\n",
               o.device.c_str(), *isFloat ? "float" : "s16", (unsigned long)per,
               (unsigned long)buf, buf * 1000.0 / 48000);
  return pcm;
}

struct Midi {
  snd_seq_t* seq = nullptr;
  int port = -1;
  bool connected = false;
};

// Connect to every MIDI source whose client name contains `want` (all
// hardware sources if want is empty). Returns true if any was connected.
bool connectSources(Midi& m, const std::string& want, bool verbose) {
  snd_seq_client_info_t* ci;
  snd_seq_port_info_t* pi;
  snd_seq_client_info_alloca(&ci);
  snd_seq_port_info_alloca(&pi);
  snd_seq_client_info_set_client(ci, -1);
  const int self = snd_seq_client_id(m.seq);
  bool any = false;
  while (snd_seq_query_next_client(m.seq, ci) >= 0) {
    const int c = snd_seq_client_info_get_client(ci);
    const char* name = snd_seq_client_info_get_name(ci);
    if (c == self || c == SND_SEQ_CLIENT_SYSTEM) continue;
    if (!want.empty() && !strstr(name, want.c_str())) continue;
    if (want.empty() && (strstr(name, "Through") || strstr(name, "PipeWire"))) continue;
    snd_seq_port_info_set_client(pi, c);
    snd_seq_port_info_set_port(pi, -1);
    while (snd_seq_query_next_port(m.seq, pi) >= 0) {
      const unsigned caps = snd_seq_port_info_get_capability(pi);
      if ((caps & SND_SEQ_PORT_CAP_READ) && (caps & SND_SEQ_PORT_CAP_SUBS_READ)) {
        const int p = snd_seq_port_info_get_port(pi);
        if (snd_seq_connect_from(m.seq, m.port, c, p) >= 0 || errno == EBUSY) {
          any = true;
          if (verbose)
            std::fprintf(stderr, "midi: listening to %s / %s (%d:%d)\n", name,
                         snd_seq_port_info_get_name(pi), c, p);
        }
      }
    }
  }
  return any;
}

bool openMidi(Midi& m) {
  if (snd_seq_open(&m.seq, "default", SND_SEQ_OPEN_INPUT, SND_SEQ_NONBLOCK) < 0) {
    std::fprintf(stderr, "midi: cannot open the ALSA sequencer\n");
    return false;
  }
  snd_seq_set_client_name(m.seq, "pajupilli");
  m.port = snd_seq_create_simple_port(m.seq, "flute in",
                                      SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
                                      SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
  return m.port >= 0;
}

// The 25-key MIDI controller map (research/playing_techniques.md section 5, research/
// player_and_controller.md part B). Keys on any channel but 10; pads on 10.
class Controls {
 public:
  Controls(Ensemble& p, const Instrument& inst, const LiveOptions& o) : p_(p), o_(o), circuit_(inst.circuit()), plucked_(inst.plucked() && !grandPiano(inst) && !electricGrand(inst) && !clavi(inst) && !fmPiano(inst) && !tinepiano(inst) && !reedpiano(inst) && !sciFi(inst) && !fxRain(inst) && !fxSoundtrack(inst) && !fxAtmosphere(inst) && !fxBrightness(inst) && !fxGoblins(inst) && !fxEchoes(inst)), bowed_(inst.plucked() && bowedBass(inst)) {
    singing_ = std::strcmp(inst.name, "pad-choir") == 0;
    tonewheel_ = std::strcmp(inst.family, "tonewheel") == 0;
    // Sounding range; keys outside it fold in by octaves.
    lo_ = p.lo();
    hi_ = p.hi();
    transpose_ = o.transpose != LiveOptions::kAutoTranspose
                     ? o.transpose
                     : 12 + 12 * int(std::lround(inst.transpose / 12.0));
    kitShift_ = o.transpose != LiveOptions::kAutoTranspose ? o.transpose : -12;
  }
  int fold(int n) const {
    n += transpose_;
    while (n < lo_) n += 12;
    while (n > hi_) n -= 12;
    return n;
  }
  void handle(const snd_seq_event_t* ev) {
    switch (ev->type) {
      case SND_SEQ_EVENT_NOTEON:
        if (ev->data.note.velocity == 0) noteOff(ev->data.note.channel, ev->data.note.note);
        else noteOn(ev->data.note.channel, ev->data.note.note, ev->data.note.velocity);
        break;
      case SND_SEQ_EVENT_NOTEOFF:
        noteOff(ev->data.note.channel, ev->data.note.note);
        break;
      case SND_SEQ_EVENT_CONTROLLER:
        cc(ev->data.control.param, ev->data.control.value);
        break;
      case SND_SEQ_EVENT_PITCHBEND:  // joystick X: roll the flute in / out
        glide(&Performer::setLipRoll, ev->data.control.value / 8192.0);
        break;
      case SND_SEQ_EVENT_CHANPRESS:  // pad pressure (channel mode)
        padPressure(-1, ev->data.control.value);
        break;
      case SND_SEQ_EVENT_KEYPRESS:  // pad pressure (poly mode)
        padPressure(ev->data.note.note, ev->data.note.velocity);
        break;
      default:
        break;
    }
  }

 private:
  bool isPad(int ch) const { return ch == 9; }
  void noteOn(int ch, int note, int vel) {
    if (o_.kit && (isPad(ch) || o_.kitOnKeys)) {
      const int k = isPad(ch) ? note : note + kitShift_;
      const bool built = o_.kit->noteOn(k, vel);
      if (o_.verbose || !built) {
        const char* nm = drumName(k);
        if (o_.verbose || !warned_[k & 127])
          std::fprintf(stderr, "drum %d%s%s vel %d%s\n", k, *nm ? " " : "", nm, vel, built ? "" : *nm ? " (not built: silent)" : " (no drum on this key)");
        warned_[k & 127] = true;
      }
      return;
    }
    if (isPad(ch)) {
      const int pad = (note - 36) % 8;  // bank A 36-43, bank B 44-51
      if (pad == 0) { breathPad_ = true; glide(&Performer::setBreath, 0); }
      else if (pad == 1) glide(&Performer::setFlutter, 0.4 + 0.6 * vel / 127.0);
      if (o_.verbose) std::fprintf(stderr, "pad %d vel %d\n", pad + 1, vel);
      return;
    }
    if (note < 0 || note >= 128) return;
    const int n = fold(note);
    sounding_[note] = n;
    p_.noteOn(n, vel);
    // (Each key as it is played: its MIDI number and what sounds.)
    static const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    std::fprintf(stderr, "key %d -> %d %s%d vel %d\n", note, n, kNames[n % 12], n / 12 - 1, vel);
  }
  void noteOff(int ch, int note) {
    if (o_.kit && (isPad(ch) || o_.kitOnKeys)) { o_.kit->noteOff(isPad(ch) ? note : note + kitShift_); return; }
    if (isPad(ch)) {
      const int pad = (note - 36) % 8;
      if (pad == 0) { breathPad_ = false; glide(&Performer::setBreath, joyBreath_); }
      else if (pad == 1) glide(&Performer::setFlutter, 0);
      return;
    }
    if (note < 0 || note >= 128) return;
    if (sounding_[note] >= 0) p_.noteOff(sounding_[note]);
    sounding_[note] = -1;
  }
  void padPressure(int note, int value) {
    if (o_.kit) return;  // (the pads are drums)
    const int pad = note < 0 ? (breathPad_ ? 0 : 1) : (note - 36) % 8;
    if (pad == 0 && breathPad_) glide(&Performer::setBreath, -0.5 + value / 127.0);  // breath controller
    else if (pad == 1) glide(&Performer::setFlutter, 0.3 + 0.7 * value / 127.0);
  }
  void cc(int num, int v) {
    const double x = v / 127.0;
    // (an instrument's own use of a knob first: the Tonewheel's drawbars on K1-K4, its overdrive on K5,
    // its Rotary on K6; the choirs' vowel on K2, dark u .. bright i, and their openness on K3, closed
    // and breathy .. the jaw open and clear: src/choir.h, as pad-choir's K2 vowel and K3 breath)
    if (num >= 70 && num <= 77 && glideKnob(num - 70, x)) {
      if (o_.verbose) std::fprintf(stderr, "cc %d = %d\n", num, v);
      return;
    }
    switch (num) {
      case 1:  // joystick Y: breath push
        joyBreath_ = 0.5 * x;
        if (!breathPad_) glide(&Performer::setBreath, joyBreath_);
        break;
      case 64: p_.sustainPedal(v); break;  // sustain pedal: keep blowing
      case 66:  // the sostenuto (the pianos')
        p_.eachPlayer([&](Performer& pf) { if (auto* pp = dynamic_cast<PianoPlayer*>(&pf)) pp->sostenuto(v); });
        break;
      case 67:  // the soft pedal: the pianos' una corda, the others' mute
        p_.eachPlayer([&](Performer& pf) {
          if (auto* pp = dynamic_cast<PianoPlayer*>(&pf)) pp->softPedal(v);
          else pf.setMute(x);
        });
        break;
      case 80:  // General Purpose 5, a button or footswitch: a bowed string's keys plucked while on (from 64)
        p_.all(&Performer::setPizzicato, v >= 64 ? 1.0 : 0.0);
        if (bowed_ && (v >= 64) != pizz_) std::fprintf(stderr, "%s\n", v >= 64 ? "pizzicato" : "arco");
        pizz_ = v >= 64;
        break;
      case 70:
        // A synth: K1 spreads the filter per key (its level is K8's).
        if (circuit_) {
          glide(&Performer::setFormantSpread, x);
          const int st = int(std::lround(12 * x));
          if (st != lastSpread_) std::fprintf(stderr, "formant spread: each key within +-%d semitones\n", st);
          lastSpread_ = st;
        } else {
          glide(&Performer::setDynamics, x);
        }
        break;
      case 71:
        glide(&Performer::setBrightness, 0.3 + 2.2 * x);
        if (plucked_) {  // the double bass: K2 is where the right hand plucks
          const char* place = bowed_ ? BowPlayer::bowPlaceName(0.3 + 2.2 * x) : BassPlayer::pluckPlaceName(0.3 + 2.2 * x);
          if (place != lastPlace_) std::fprintf(stderr, "%s: %s\n", bowed_ ? "bowing" : "plucking", place);
          lastPlace_ = place;
        }
        if (singing_) {  // the choir: K2 is the vowel
          const double b = 0.3 + 2.2 * x, vw = b <= 1 ? 2 * (b - 0.3) / 0.7 : 2 + 2 * (b - 1) / 1.5;
          static const char* const kNames[5] = {"uuh", "ooh", "aah", "eeh", "iih"};
          const char* name = kNames[std::clamp(int(std::lround(vw)), 0, 4)];
          if (name != lastPlace_) std::fprintf(stderr, "vowel: %s\n", name);
          lastPlace_ = name;
        }
        break;
      case 72:
        glide(&Performer::setAir, x);
        if (singing_) {  // the choir: K3 is the singers' breath
          const int b = int(std::lround(10 * x));
          if (b != lastQ10_) std::fprintf(stderr, "breath %.1f\n", b / 10.0);
          lastQ10_ = b;
        } else if (circuit_) {  // a synth: K3 is the filter's resonance; say its Q
          const double res = LeadPlayer::resonance(x);
          const int q10 = int(std::lround(10 * Lead::ladderQ(res)));
          if (q10 != lastQ10_) std::fprintf(stderr, "resonance %.2f: Q %.1f%s\n", res, q10 / 10.0, res >= 1 ? " (self-oscillating)" : "");
          lastQ10_ = q10;
        }
        break;
      case 73: glide(&Performer::setVibrato, 0.15 * x); break;
      case 74: glide(&Performer::setVibratoRate, 4 + 3 * x); break;
      case 75: p_.all(&Performer::setHardness, 0.5 + 1.5 * x); break;
      case 76: p_.all(&Performer::setRelease, 0.015 + 0.2 * x); break;
      case 77: gain_ = 2 * x * x; break;
      default: break;
    }
    if (o_.verbose) std::fprintf(stderr, "cc %d = %d\n", num, v);
  }
  Ensemble& p_;
  const LiveOptions& o_;
  int sounding_[128] = {};
  int lo_, hi_, transpose_;
  int kitShift_ = -12;       // the keys as drum keys: the controller's lowest C (48) the bass drum (36)
  bool warned_[128] = {};
  bool breathPad_ = false;
  bool tonewheel_ = false;
  bool circuit_ = false;  // a synth lead: K2 cutoff, K3 resonance
  bool plucked_ = false;
  bool bowed_ = false;    // ... under the bow: K2 the bow's place
  bool pizz_ = false;     // (CC 80: its keys plucked)
  bool singing_ = false;  // the choir (singers, src/singer.h): K2 the vowel, K3 the breath  // the double bass: K2 the plucking place
  const char* lastPlace_ = nullptr;
  int lastQ10_ = -1, lastSpread_ = -1;
  double joyBreath_ = 0;

  // The continuous controls between their values, without steps (LiveLine, src/controlline.h; PJ_CONTROL_LINES=0: at once).
  using Set = void (Performer::*)(double);
  struct Glide { Set set; LiveLine line; };
  Glide glides_[9] = {{&Performer::setLipRoll, {}}, {&Performer::setBreath, {}}, {&Performer::setFlutter, {}}, {&Performer::setFormantSpread, {}},
                      {&Performer::setDynamics, {}}, {&Performer::setBrightness, {}}, {&Performer::setAir, {}}, {&Performer::setVibrato, {}},
                      {&Performer::setVibratoRate, {}}};
  void glide(Set set, double x) {
    static const bool kOn = knob("PJ_CONTROL_LINES", 1) > 0;
    if (kOn)
      for (Glide& g : glides_)
        if (g.set == set) {
          const bool first = !g.line.begun();  // (a knob's place before its first move is not known: taken at once)
          g.line.to(x, set == &Performer::setVibrato ? 0.01 : 0.1);
          if (!first) return;
          break;
        }
    p_.all(set, x);
  }
  // (an instrument's own knobs so too; a Tonewheel's Rotary switch, K6, has places, not a way between them)
  LiveLine knobs_[8];
  bool own_[8] = {};
  bool glideKnob(int k, double x) {
    static const bool kOn = knob("PJ_CONTROL_LINES", 1) > 0;
    if (!kOn || (k == 5 && tonewheel_) || !own_[k]) {
      if (!p_.instrumentKnob(k, x)) return false;
      knobs_[k].start(x), own_[k] = true;
      return true;
    }
    knobs_[k].to(x, 0.1);
    return true;
  }

 public:
  void tick(double dt) {  // before each block
    for (int k = 0; k < 8; ++k)
      if (own_[k] && knobs_[k].step(dt)) p_.instrumentKnob(k, knobs_[k].now());
    for (Glide& g : glides_)
      if (g.line.begun() && g.line.step(dt)) p_.all(g.set, g.line.now());
  }
  double gain_ = 1;
  Controls* init() {
    std::fill(sounding_, sounding_ + 128, -1);
    for (int i = 0; i < 3; ++i) glides_[i].line.start(0);  // (the wheel, the breath, the flutter: at rest)
    return this;
  }
  void allOff() {
    for (int n = 0; n < 128; ++n)
      if (sounding_[n] >= 0) { p_.noteOff(sounding_[n]); sounding_[n] = -1; }
    p_.setHold(false);
    p_.eachPlayer([](Performer& pf) { if (auto* pp = dynamic_cast<PianoPlayer*>(&pf)) pp->sostenuto(0); });
    if (o_.kit) o_.kit->allOff();
  }
};

}  // namespace

int runLive(const Instrument& inst, const LiveOptions& o, Ensemble& player) {
  std::signal(SIGINT, onSignal);
  std::signal(SIGTERM, onSignal);
  bool isFloat = true;
  snd_pcm_uframes_t period = 64;
  snd_pcm_t* pcm = openPcm(o, &isFloat, &period);
  if (!pcm) return 1;
  Midi midi;
  if (!openMidi(midi)) { snd_pcm_close(pcm); return 1; }
  // Hear about ports coming and going (hot-plug) from the system announce port.
  snd_seq_connect_from(midi.seq, midi.port, SND_SEQ_CLIENT_SYSTEM, SND_SEQ_PORT_SYSTEM_ANNOUNCE);
  midi.connected = connectSources(midi, o.midiName, true);
  if (!midi.connected)
    std::fprintf(stderr, "midi: no '%s' yet; plug it in any time\n", o.midiName.c_str());
  // Real-time priority if allowed; keep going without it.
  sched_param sp{};
  sp.sched_priority = 70;
  if (sched_setscheduler(0, SCHED_FIFO, &sp) != 0 && o.verbose)
    std::fprintf(stderr, "note: no real-time priority (run with rtprio to reduce xruns)\n");
  mlockall(MCL_CURRENT | MCL_FUTURE);

  {  // the vibrato at start: the program's usual, or the instrument's own (a lead patch's: pad-halo low)
    const double v = inst.circuit() ? leadDefaultVibrato(inst) : -1;
    player.all(&Performer::setVibrato, v >= 0 ? v : 0.05);
  }
  Controls ctl(player, inst, o);
  ctl.init();
  startPianoStrikeLog();  // (the grand's keys and their strike places, printed off the audio thread; PJ_PIANO_STRIKELOG=0: off)
  if (!o.kitOnKeys) std::fprintf(stderr, "ensemble: %s\n", player.describe().c_str());
  if (o.kit)
    std::fprintf(stderr, "drum kit on the %s (General MIDI keys%s):\n%s", o.kitOnKeys ? "keys and pads" : "pads",
                 o.kitOnKeys ? "; the keyboard's lowest C is the bass drum, 36" : "", o.kit->describe().c_str());

  std::vector<float> left(period), right(period), f32(period * 2);
  std::vector<int16_t> s16(period * 2);
  long frames = 0, xruns = 0;
  float gain = float(ctl.gain_);
  int demoStep = 0;
  // Prefill one period of silence so the first write starts the stream.
  std::fill(f32.begin(), f32.end(), 0.0f);
  std::fill(s16.begin(), s16.end(), 0);
  for (int i = 0; i < std::max(1, o.periods - 1); ++i) {
    if (isFloat) snd_pcm_writei(pcm, f32.data(), period);
    else snd_pcm_writei(pcm, s16.data(), period);
  }
  std::fprintf(stderr, "playing; Ctrl-C to stop\n");
  while (!gStop) {
    snd_seq_event_t* ev = nullptr;
    bool portStarted = false;
    while (snd_seq_event_input(midi.seq, &ev) >= 0 && ev) {
      if (ev->type == SND_SEQ_EVENT_PORT_START) portStarted = true;
      else if (ev->type == SND_SEQ_EVENT_PORT_EXIT) ctl.allOff();  // unplugged mid-note
      else ctl.handle(ev);
    }
    // A port appeared (the controller plugged in again): connect. Rare, so the few
    // syscalls here are fine in this thread.
    if (portStarted) midi.connected = connectSources(midi, o.midiName, true) || midi.connected;
    if (o.selfTest && o.kit && o.kitOnKeys) {  // a bar of drums without a keyboard
      const int keys[] = {36, 42, 38, 42, 36, 36, 38, 46, 41, 45, 48, 50, 37, 39, 56, 49};
      const long step = 48000 / 4;
      if (frames / step != demoStep - 1 && demoStep < 17) {
        if (demoStep > 0) o.kit->noteOff(keys[demoStep - 1]);
        if (demoStep < 16) o.kit->noteOn(keys[demoStep], 60 + 40 * (demoStep % 2 == 0));
        ++demoStep;
      }
      if (frames > 48000 * 6) gStop = true;
    } else if (o.selfTest) {  // a slurred arpeggio without a keyboard
      const int notes[] = {60, 64, 67, 72, 76, 79, 84, 79, 76, 72, 67, 64, 60};
      const long step = 48000 / 4;
      if (frames / step != demoStep - 1 && demoStep < 14) {
        if (demoStep < 13) player.noteOn(ctl.fold(notes[demoStep] - 12), 80);
        if (demoStep > 0) player.noteOff(ctl.fold(notes[demoStep - 1] - 12));
        ++demoStep;
      }
      if (frames > 48000 * 5) gStop = true;
    }
    ctl.tick(double(period) / 48000);
    player.render(left.data(), right.data(), int(period));
    if (o.kit) o.kit->renderAdd(left.data(), right.data(), int(period));
    for (size_t i = 0; i < period; ++i) {
      gain += 0.002f * (float(ctl.gain_) - gain);  // ~10 ms volume glide, no clicks
      for (int c = 0; c < 2; ++c) {
        float y = (c ? right[i] : left[i]) * gain;
        if (!std::isfinite(y)) y = 0;  // the output guard
        y = std::max(-1.0f, std::min(1.0f, y));
        f32[2 * i + c] = y;
        s16[2 * i + c] = int16_t(y * 32767);
      }
    }
    snd_pcm_sframes_t w = isFloat ? snd_pcm_writei(pcm, f32.data(), period)
                                  : snd_pcm_writei(pcm, s16.data(), period);
    if (w < 0) {
      ++xruns;
      if (o.verbose) std::fprintf(stderr, "xrun at %.3f s (%s)\n", frames / 48000.0, snd_strerror(int(w)));
      if (snd_pcm_recover(pcm, int(w), 1) < 0) {  // the device is gone: stop, don't spin
        std::fprintf(stderr, "audio: cannot recover (%s); stopping\n", snd_strerror(int(w)));
        break;
      }
      // Refill the buffer with silence so the restarted stream has headroom.
      std::fill(f32.begin(), f32.end(), 0.0f);
      std::fill(s16.begin(), s16.end(), 0);
      for (int i = 0; i < std::max(1, o.periods - 1); ++i) {
        if (isFloat) snd_pcm_writei(pcm, f32.data(), period);
        else snd_pcm_writei(pcm, s16.data(), period);
      }
    }
    frames += long(period);
  }
  snd_pcm_drain(pcm);
  snd_pcm_close(pcm);
  snd_seq_close(midi.seq);
  std::fprintf(stderr, "stopped after %.1f s, %ld xruns, %d state resets\n", frames / 48000.0,
               xruns, player.resets() + (o.kit ? o.kit->resets() : 0));
  return 0;
}

}  // namespace pajupilli
