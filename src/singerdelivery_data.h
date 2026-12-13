// The deliveries: written by tools/singerstyles.py from singer/deliveries.table. Not edited by hand.
// (SingerDesign.md 3.5; src/sing_registers.h: what each does to the passaggio.)
#pragma once

namespace pajupilli {

struct SingerDelivery {
  const char* name;
  bool yodel;           // the yodel's flips instead of the crossfade
  float shift, width;   // the zone moved (keys, + the chest higher), x its span
  float top, sq, air;   // x the thin share at the top, x the head mix's squeeze, x its opening
  float hold, deep;     // x a dip's held time before the chest, + keys the head mix carries down
  float press, cq;      // x the lung pressure (the gain x press^-1.5), + the thick fold's squeeze
  float adduct, larynx; // x the folds' rest opening, cm the larynx lower
  float twang, nose;    // the epilarynx narrowed to (cm^2; 0: as is), + the nasal port (cm^2)
  float grit;           // + the folds' alternation: a growl's partial at half the pitch
  float onset, bite;    // the words: a phrase's first (+ aspirate, - hard), a stressed word's ring
  float flash, tail;    // the peak note's grit, the last note's breath tail
  float lag, vib, vlate; // ms behind the beat on the style's lay-back, x the vibrato's depth, x its delay
  float scoop, cons;    // + semitones a weighted syllable begins under, x the consonants' lengths
};

inline constexpr SingerDelivery kSingerDeliveries[] = {
    {"neutral", false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},  // the school's own: nothing moved (a classical style's, as heard 2026-12-12)
    {"intimate", false, -1.0f, 1.2f, 1.0f, 0.7f, 1.15f, 1.3f, 1.0f, 0.6f, -0.1f, 1.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.4f, 0.0f, 0.8f, 1.2f, 0.0f, 0.9f},  // drafted 2026-12-12 (close-mic, low volume, conversational: the head mix taken a key early and light, low dips kept in it)
    {"breathy", false, -1.0f, 1.2f, 1.0f, 0.5f, 1.4f, 1.3f, 1.0f, 0.7f, -0.3f, 1.4f, 0.1f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.0f, 0.5f, 0.0f, 0.7f, 1.3f, 0.0f, 0.85f},  // drafted 2026-12-12 (unphonated air in the tone: the thin fold let apart)
    {"whispered", false, -2.0f, 1.3f, 1.0f, 0.3f, 1.6f, 1.5f, 2.0f, 0.4f, -0.4f, 2.0f, -0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.3f, 1.5f, 0.0f, 0.8f},  // drafted 2026-12-12 (barely voiced: the lightest, airiest mix, as low as it goes)
    {"hushed", false, -1.0f, 1.2f, 1.0f, 0.7f, 1.15f, 1.3f, 1.0f, 0.45f, -0.15f, 1.15f, 0.1f, 0.0f, 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.4f, 0.0f, 0.6f, 1.3f, 0.0f, 0.85f},  // drafted 2026-12-12 (subdued, restrained: as intimate)
    {"velvety", false, 0.0f, 1.3f, 0.9f, 0.8f, 1.05f, 1.2f, 0.0f, 0.8f, 0.0f, 1.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.2f, 10.0f, 0.9f, 1.2f, 0.0f, 0.8f},  // drafted 2026-12-12 (warm and dark: a wide, smooth handover keeping a little weight)
    {"sultry", false, 1.0f, 1.2f, 0.8f, 0.7f, 1.2f, 1.0f, -1.0f, 0.75f, -0.15f, 1.2f, 0.3f, 0.0f, 0.0f, 0.0f, 0.7f, 0.0f, 0.0f, 0.4f, 30.0f, 0.9f, 1.3f, 0.3f, 1.1f},  // drafted 2026-12-12 (low-register, languid, a breathy onset: the chest carried a key higher, airy at the top)
    {"lullaby_like", false, -1.0f, 1.3f, 1.0f, 0.7f, 1.1f, 1.4f, 1.0f, 0.6f, -0.1f, 1.05f, 0.3f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.3f, 0.0f, 0.6f, 1.3f, 0.0f, 0.8f},  // drafted 2026-12-12 (gentle, rounded, soft attacks)
    {"fragile", false, -2.0f, 1.0f, 1.0f, 0.5f, 1.3f, 1.3f, 1.0f, 0.4f, -0.2f, 1.25f, -0.2f, 0.0f, 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.6f, 0.0f, 0.7f, 1.2f, 0.0f, 0.9f},  // drafted 2026-12-12 (thin closure, deliberate instability: the thin fold early and loosely closed)
    {"tender", false, -1.0f, 1.25f, 1.0f, 0.8f, 1.1f, 1.3f, 1.0f, 0.65f, -0.05f, 1.05f, 0.1f, 0.0f, 0.0f, 0.0f, 0.4f, 0.0f, 0.0f, 0.4f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},  // drafted 2026-12-12 (soft ceiling, lingering legato)
    {"wistful", false, -1.0f, 1.2f, 1.0f, 0.7f, 1.2f, 1.2f, 1.0f, 0.65f, -0.1f, 1.15f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.7f, 15.0f, 0.8f, 1.3f, 0.1f, 0.95f},  // drafted 2026-12-12 (light, airy, trailing ends)
    {"laid_back", false, 0.0f, 1.2f, 1.0f, 0.8f, 1.1f, 1.2f, 0.0f, 0.8f, -0.1f, 1.1f, 0.1f, 0.0f, 0.0f, 0.0f, 0.3f, 0.2f, 0.0f, 0.2f, 40.0f, 0.9f, 1.2f, 0.2f, 0.9f},  // drafted 2026-12-12 (low tension, effortless air: a smooth light handover)
    {"crooning", false, 0.0f, 1.3f, 1.2f, 0.8f, 1.05f, 1.2f, 1.0f, 1.0f, 0.0f, 1.05f, 0.5f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.0f, 0.2f, 30.0f, 1.2f, 1.3f, 0.3f, 0.85f},  // drafted 2026-12-12 (smooth legato for the close microphone: a man's top lighter)
    {"languid", false, 0.0f, 1.3f, 1.0f, 0.8f, 1.1f, 1.3f, 0.0f, 0.8f, -0.1f, 1.1f, 0.3f, 0.0f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.3f, 50.0f, 1.0f, 1.4f, 0.2f, 0.85f},  // drafted 2026-12-12 (slow, unhurried, minimal effort)
    {"nonchalant", false, 1.0f, 1.0f, 0.9f, 0.8f, 1.1f, 1.0f, 0.0f, 0.85f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.1f, 30.0f, 0.6f, 1.2f, 0.0f, 0.9f},  // drafted 2026-12-12 (speech-like, casual: the speaking chest carried a little higher)
    {"groovy", false, 1.0f, 0.9f, 0.9f, 1.0f, 1.0f, 0.8f, 0.0f, 1.0f, 0.1f, 0.95f, 0.0f, 0.0f, 0.0f, 0.0f, -0.4f, 0.3f, 0.0f, 0.0f, 10.0f, 0.7f, 1.0f, 0.2f, 1.1f},  // drafted 2026-12-12 (tight pocket, percussive: a quicker handover, the chest sooner in a held low note)
    {"bouncy", false, 0.0f, 0.9f, 1.0f, 1.0f, 1.0f, 0.8f, 0.0f, 1.0f, 0.05f, 1.0f, -0.2f, 0.0f, 0.0f, 0.0f, -0.3f, 0.2f, 0.0f, 0.0f, -10.0f, 0.5f, 1.0f, 0.0f, 1.2f},  // drafted 2026-12-12 (light, detached, crisp)
    {"silky", false, 0.0f, 1.4f, 1.0f, 0.9f, 1.0f, 1.3f, 1.0f, 1.0f, 0.0f, 1.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f, 0.0f, 0.9f, 1.0f, 0.0f, 0.8f},  // drafted 2026-12-12 (seamless register transitions: the widest, smoothest handover)
    {"mellow", false, 0.0f, 1.2f, 1.0f, 0.9f, 1.0f, 1.1f, 0.0f, 0.85f, -0.05f, 1.05f, 0.3f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.0f, 0.2f, 20.0f, 0.9f, 1.2f, 0.1f, 0.9f},  // drafted 2026-12-12 (warm, mid-centred, no bite)
    {"conversational", false, 1.0f, 1.0f, 0.9f, 0.8f, 1.05f, 1.0f, 0.0f, 0.9f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f, 0.3f, 0.0f, 0.1f, 0.0f, 0.4f, 1.3f, 0.0f, 1.1f},  // drafted 2026-12-12 (spoken cadence over sustained belting: speech's chest)
    {"drawling", false, 1.0f, 1.1f, 0.9f, 0.9f, 1.0f, 1.1f, 0.0f, 0.85f, -0.05f, 1.05f, 0.3f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.0f, 0.2f, 60.0f, 0.8f, 1.4f, 0.3f, 1.0f},  // drafted 2026-12-12 (elongated diphthongs, relaxed sliding pitch)
    {"rowdy", false, 3.0f, 0.8f, 0.7f, 1.2f, 0.9f, 0.7f, -1.0f, 2.2f, 0.3f, 0.9f, -0.6f, 0.5f, 0.0f, 0.05f, -0.5f, 0.4f, 0.04f, 0.0f, -10.0f, 0.8f, 0.8f, 0.2f, 1.2f},  // drafted 2026-12-12 (boisterous, high volume: the chest pushed up)
    {"gritty", false, 2.0f, 0.8f, 0.8f, 1.2f, 1.0f, 0.8f, -1.0f, 1.8f, 0.3f, 0.85f, -0.4f, 0.4f, 0.0f, 0.08f, -0.4f, 0.4f, 0.06f, 0.0f, 0.0f, 0.9f, 1.0f, 0.3f, 1.1f},  // drafted 2026-12-12 (rasp from the false folds: the chest carried higher)
    {"raspy", false, 1.0f, 0.9f, 0.9f, 1.0f, 1.1f, 0.9f, 0.0f, 1.4f, 0.1f, 1.15f, -0.3f, 0.0f, 0.0f, 0.04f, -0.2f, 0.2f, 0.03f, 0.0f, 0.0f, 0.7f, 1.0f, 0.2f, 1.0f},  // drafted 2026-12-12 (rough, noisy texture)
    {"guttural", false, 2.0f, 0.8f, 0.6f, 1.2f, 1.0f, 0.8f, -2.0f, 1.8f, 0.3f, 0.85f, 0.2f, 0.0f, 0.0f, 0.12f, -0.4f, 0.2f, 0.05f, 0.0f, 0.0f, 0.6f, 1.0f, 0.2f, 1.2f},  // drafted 2026-12-12 (deep and throaty: chest weight kept)
    {"belting", false, 4.0f, 0.7f, 0.5f, 1.3f, 0.9f, 0.6f, -2.0f, 2.5f, 0.5f, 0.8f, -0.6f, 0.3f, 0.0f, 0.0f, -0.4f, 0.5f, 0.0f, 0.0f, 0.0f, 1.1f, 1.1f, 0.1f, 1.1f},  // drafted 2026-12-12 (chest-dominant projection carried into the upper range)
    {"barking", false, 3.0f, 0.6f, 0.6f, 1.3f, 0.9f, 0.5f, -2.0f, 2.0f, 0.4f, 0.85f, -0.6f, 0.0f, 0.0f, 0.03f, -1.0f, 0.4f, 0.0f, 0.0f, -20.0f, 0.3f, 1.0f, 0.0f, 1.4f},  // drafted 2026-12-12 (short shouted attacks)
    {"snarling", false, 2.0f, 0.8f, 0.7f, 1.3f, 0.9f, 0.7f, -1.0f, 1.8f, 0.45f, 0.8f, -0.8f, 0.25f, 0.0f, 0.0f, -0.6f, 0.6f, 0.03f, 0.0f, -10.0f, 0.5f, 1.0f, 0.2f, 1.3f},  // drafted 2026-12-12 (raised larynx, bright bite)
    {"anthemic", false, 3.0f, 0.8f, 0.6f, 1.2f, 0.9f, 0.7f, -1.0f, 2.4f, 0.35f, 0.85f, -0.3f, 0.5f, 0.0f, 0.0f, -0.3f, 0.5f, 0.0f, 0.0f, 0.0f, 1.2f, 1.0f, 0.0f, 1.1f},  // drafted 2026-12-12 (open vowels for maximum carry)
    {"ferocious", false, 4.0f, 0.7f, 0.5f, 1.4f, 0.9f, 0.6f, -2.0f, 2.5f, 0.5f, 0.8f, -0.6f, 0.3f, 0.0f, 0.1f, -0.8f, 0.6f, 0.05f, 0.0f, -20.0f, 0.8f, 0.8f, 0.2f, 1.3f},  // drafted 2026-12-12 (maximum pressure, urgent)
    {"raucous", false, 3.0f, 0.8f, 0.6f, 1.2f, 0.9f, 0.7f, -1.0f, 2.0f, 0.3f, 1.0f, -0.6f, 0.5f, 0.0f, 0.06f, -0.5f, 0.4f, 0.04f, 0.0f, -10.0f, 0.9f, 0.9f, 0.2f, 1.2f},  // drafted 2026-12-12 (loud, harsh, near shouting)
    {"operatic", false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.2f, 0.8f, 0.0f, 1.1f},  // drafted 2026-12-12 (the classical mix as the pedagogy has it: the school's own)
    {"declamatory", false, 1.0f, 0.9f, 0.9f, 1.1f, 1.0f, 0.9f, 0.0f, 1.3f, 0.15f, 0.95f, 0.0f, 0.0f, 0.0f, 0.0f, -0.6f, 0.4f, 0.0f, 0.0f, -10.0f, 0.5f, 1.2f, 0.0f, 1.4f},  // drafted 2026-12-12 (speech-driven emphasis)
    {"theatrical", false, 1.0f, 0.9f, 0.9f, 1.1f, 1.0f, 0.9f, 0.0f, 1.2f, 0.1f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.3f, 0.4f, 0.0f, 0.2f, 0.0f, 1.1f, 1.0f, 0.1f, 1.2f},  // drafted 2026-12-12 (overt projection, wide swings)
    {"melodramatic", false, 1.0f, 1.0f, 0.9f, 1.1f, 1.0f, 0.9f, 0.0f, 1.3f, 0.1f, 1.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.3f, 0.2f, 0.0f, 0.5f, 20.0f, 1.3f, 1.1f, 0.2f, 1.1f},  // drafted 2026-12-12 (sob onsets, scoops, prominent vibrato)
    {"plaintive", false, -1.0f, 1.0f, 1.0f, 0.9f, 1.1f, 1.1f, 0.0f, 1.0f, 0.1f, 1.0f, -0.3f, 0.6f, 0.0f, 0.0f, 0.2f, 0.3f, 0.0f, 0.3f, 15.0f, 1.0f, 1.2f, 0.2f, 1.0f},  // drafted 2026-12-12 (bright and narrow, pleading)
    {"anguished", false, 2.0f, 0.8f, 0.8f, 1.3f, 1.0f, 0.8f, -1.0f, 1.8f, 0.45f, 0.8f, -0.6f, 0.0f, 0.0f, 0.03f, -0.4f, 0.3f, 0.03f, 0.3f, 10.0f, 1.2f, 1.0f, 0.2f, 1.1f},  // drafted 2026-12-12 (tense, strained upper notes: the chest pushed too high, pressed)
    {"euphoric", false, 1.0f, 1.0f, 1.0f, 1.1f, 1.0f, 1.0f, 0.0f, 1.4f, 0.15f, 0.95f, -0.2f, 0.6f, 0.0f, 0.0f, -0.2f, 0.4f, 0.0f, 0.0f, -10.0f, 1.1f, 0.9f, 0.1f, 1.1f},  // drafted 2026-12-12 (bright, buoyant)
    {"haunting", false, -2.0f, 1.2f, 1.0f, 0.8f, 1.1f, 1.3f, 1.0f, 0.8f, -0.05f, 1.1f, 0.5f, 0.0f, 0.0f, 0.0f, 0.4f, 0.0f, 0.0f, 0.4f, 20.0f, 0.6f, 1.5f, 0.0f, 0.9f},  // drafted 2026-12-12 (hollow, straight-toned: the head mix early)
    {"urgent", false, 1.0f, 0.9f, 0.9f, 1.1f, 1.0f, 0.8f, 0.0f, 1.4f, 0.2f, 0.9f, -0.3f, 0.0f, 0.0f, 0.0f, -0.6f, 0.4f, 0.0f, 0.0f, -25.0f, 0.8f, 0.9f, 0.0f, 1.2f},  // drafted 2026-12-12 (forward-leaning, insistent)
    {"hymnal", false, -1.0f, 1.2f, 1.0f, 1.0f, 1.0f, 1.3f, 1.0f, 1.0f, 0.0f, 1.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 1.1f, 0.0f, 1.0f},  // drafted 2026-12-12 (pure vowels, blended: the head mix kept for the blend)
    {"soulful", false, 2.0f, 0.9f, 0.8f, 1.1f, 1.0f, 0.8f, -1.0f, 1.4f, 0.25f, 0.9f, 0.1f, 0.5f, 0.0f, 0.0f, -0.2f, 0.4f, 0.03f, 0.2f, 20.0f, 1.1f, 1.0f, 0.4f, 1.05f},  // drafted 2026-12-12 (rich chest resonance, gospel bends: the chest carried high)
    {"bluesy", false, 2.0f, 0.9f, 0.8f, 1.0f, 1.05f, 0.9f, -1.0f, 1.3f, 0.1f, 1.05f, 0.2f, 0.0f, 0.0f, 0.0f, 0.3f, 0.3f, 0.03f, 0.4f, 30.0f, 1.0f, 1.1f, 0.5f, 1.0f},  // drafted 2026-12-12 (cry-breaks, swells)
    {"twangy", false, 1.0f, 0.9f, 0.9f, 1.1f, 0.95f, 1.0f, 0.0f, 1.3f, 0.35f, 0.85f, -0.6f, 0.25f, 0.02f, 0.0f, -0.2f, 0.6f, 0.0f, 0.0f, 0.0f, 0.8f, 1.0f, 0.3f, 1.1f},  // drafted 2026-12-12 (the narrowed epilarynx: bright, the chest a little higher)
    {"nasal", false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, -0.2f, 0.0f, 0.08f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 1.0f, 0.0f, 1.1f},  // drafted 2026-12-12 (the soft palate's matter, not the folds')
    {"falsetto_driven", false, -4.0f, 1.2f, 2.5f, 0.6f, 1.3f, 1.4f, 2.0f, 0.8f, -0.2f, 1.2f, -0.2f, 0.0f, 0.0f, 0.0f, 0.4f, 0.0f, 0.0f, 0.4f, 0.0f, 0.7f, 1.2f, 0.1f, 0.9f},  // drafted 2026-12-12 (flute-like head register with minimal chest mass: a man's thin share to the full)
    {"yodeling", true, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.1f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 1.0f, 0.0f, 1.1f},  // drafted 2026-12-12 (deliberate flips: the yodel's own school)
    {"melismatic", false, 0.0f, 1.1f, 1.0f, 1.0f, 1.0f, 1.1f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.9f},  // drafted 2026-12-12 (agile runs: the head mix kept through quick low notes)
    {"staccato", false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.8f, 0.0f, 1.0f, 0.1f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 0.0f, 0.0f, 0.0f, -10.0f, 0.2f, 1.0f, 0.0f, 1.3f},  // drafted 2026-12-12 (short separated notes)
    {"chanting", false, 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 1.0f, 0.0f, 0.85f, 0.0f, 1.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 0.0f, 1.1f},  // drafted 2026-12-12 (narrow-range recitation, speech's chest)
    {"deadpan", false, 1.0f, 1.0f, 0.9f, 0.9f, 1.0f, 1.0f, 0.0f, 0.85f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 1.5f, 0.0f, 1.0f},  // drafted 2026-12-12 (flat affect, speech-like)
};

}  // namespace pajupilli
