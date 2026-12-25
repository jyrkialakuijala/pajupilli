// -out_mp4's falling notes (the owner, 2026-12-10: "Add falling note visualization for piano and organ music for
// out_mp4 flag, keep it working together with karaoke option for Lieder"): the keyboard parts (the pianos, the
// harpsichord, the clavinet, the organs) drawn as bars falling onto a keyboard, each at the moment -play gave it to
// its player (the pianist's own timing, the hands' spread, the pedalling as played), the keys going down under them.
//
// The look is the owner's brief's: editorial restraint (typography, space, a few quiet colours; no neon, no
// particles, no full-screen bloom), musical legibility (the two hands, or an organ's divisions, told apart by
// colour and by luminance, so the pairs also hold for colour-blind eyes), tactile realism (matte paper grain,
// keys with travel, a felt strip at the hit line, light falling off towards the corners).
//
//   - the notes: rounded bars with a soft bevel and a thin darker edge, their tone deeper the harder the key
//     (velocity), falling at a constant speed (PJ_NOTES_FALL s from the top to the keys, default 3.2);
//   - the piano's sustain: a released key still ringing under the pedal leaves a thin fading trace until the
//     dampers fall (or the string has rung out, by its register); the pedal's depth as a line under the keys;
//   - the strike: the key goes down in 25 ms, tinted by its hand, a small warm light where the bar met it
//     (PJ_NOTES_GLOW=0: none);
//   - the hands: a part on two tracks by its tracks; on one, by a hand-split that follows the music (each hand's
//     span, crossing, where each hand was); an organ by its plan's divisions (Hauptwerk, Swell, Positiv, Pedal);
//   - the range: the keys the piece uses, to whole octaves' edges (C or F, E or B), at least three octaves;
//   - the title card: the score's title and composer in EB Garamond, fading away after PJ_NOTES_TITLE s (7; 0
//     none);
//   - the themes (PJ_NOTES_THEME): slate (Nordic slate and brass, the default), ivory (ivory and charcoal),
//     parchment (warm parchment and ink), sage (botanical sage and linen), night (midnight and pearl), walnut
//     (walnut and cream);
//   - the words (main.cc's karaoke) stay where they were, on a quiet panel under the keyboard, which rises to
//     make room for them;
//   - the woodwinds (src/windtile.h; PJ_NOTES_WINDS=0: none): each a tile, its keys, air column, throat and lungs
//     as played; alone they fill the picture, beside a keyboard, a bass or drums a panel at the right (1920 x 1080);
//   - 1080 x 1080 at PJ_NOTES_FPS (60) frames a second, every frame's time exact (frame n at n / fps s), drawn on
//     all cores and piped raw to ffmpeg; BT.709.
// PJ_NOTES=0: the still picture as before.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pajupilli {

// Recording (src/midifile.cc's -play loop); nothing is kept until keysVideoEnable(true).
void keysVideoEnable(bool on);
bool keysVideoEnabled();
// A new rendering: what was kept is dropped; the piece's title and composer for the title card.
void keysVideoBegin(const std::string& title, const std::string& composer, bool score);
// t: s in the written sound. raw: the file's key (to find its note-off), key: the key drawn. role: -1 a piano's (the
// hands found later), 0 the main manual (the Hauptwerk, a Tonewheel's upper), 1 the Pedal, 2 the Swell (a
// Tonewheel's lower), 3 the Positiv. rings: the strings ring on under the sustain pedal (a piano). staff: a score's
// staff (1 the right hand, 2 the left; 0 not known).
void keysVideoNoteOn(double t, int ch, int raw, int key, int vel, int track, int role, bool rings, int staff = 0);
// A channel played on a harpsichord: when most of the keys drawn are its, the keyboard is a harpsichord's, the naturals
// dark and the sharps light (the owner, 2026-12-18).
void keysVideoHarpsichord(int ch);
// The last key's manual on a two-manual harpsichord (0 lower, 1 upper): after its keysVideoNoteOn.
void keysVideoManual(int ch, int raw, int manual);
// A church organ's key (src/organ.h): div its division (0 Hauptwerk, 1 Swell, 2 Positiv, 3 Pedal), key as played
// (folded into the manual, the Pedal's octave raised). Its notes make the video a console.
void keysVideoOrganNote(double t, int ch, int raw, int key, int vel, int track, int div);
// The organ's registration as its plan draws it (OrganModel::setRegistration's list, presets and all), and its
// swell box's opening (0 closed .. 1 open).
void keysVideoRegistration(double t, const std::string& stops);
void keysVideoSwell(double t, double opening);
void keysVideoNoteOff(double t, int ch, int raw);
void keysVideoAllOff(double t, int ch);
void keysVideoPedal(double t, int ch, int value);  // CC 64
bool keysVideoHasNotes();
// A singer's phrase as sung (src/jazzsinger.cc): its sound (pcm, n samples at fs, beginning at t0 s) and its notes'
// sung times and written pitches (MIDI, cents in). The pitch it sang is heard from the sound every 6 ms within
// 3.5 semitones of each note's (so no octave is mistaken): the video draws it as a line falling onto the piano
// with the keys' notes, at its place in the piano's scale, the vibrato a wave, a scoop or a glide as sung, its
// width by the voice's level.
// (f1, f2: its vowel's first two formants (Hz) as it begins and as it ends: how open the mouth, how wide; 0: not known)
struct KeysSungSpan { double at, len, midi; float f1[2] = {0, 0}, f2[2] = {0, 0}; };
// A band's bass and drums (a jazz trio's, a band's): the bass on a fingerboard strip under the keyboard, its
// stopping fingers and its plucking hand; the drums as the kit seen from above, each piece struck as it is.
// keysVideoBassNote: a bass key at t (the played key); keysVideoBassTouch: what the hands did for it (src/bassplan.h
// BassTouch: its string, its stop, the open strings, the finger, how), matched to the oldest key of its channel
// waiting for one. keysVideoDrum: a drum key (GM) at t, its velocity, the part's instrument (its name: a brushed
// snare's "brush-snare").
struct BassTouch;
void keysVideoBassNote(double t, int ch, int raw, int key, int vel, const char* inst);
void keysVideoBassTouch(int ch, const BassTouch& touch);
void keysVideoDrum(double t, int key, int vel, const char* inst);
// A woodwind part (id: the part's own number) as its player and its model are at t: the keys, the breath, the pose
// (src/windtile.h). Called between the blocks of the rendering; not a woodwind with holes: nothing.
class Ensemble;
void keysVideoWind(double t, int id, Ensemble& part);
void keysVideoString(double t, int id, Ensemble& part);  // (a bowed string part: src/stringtile.h)
void keysVideoPlucked(double t, int id, Ensemble& part);  // (a guitar, an electric bass, a banjo: src/plucktile.h)
void keysVideoStruck(double t, int id, Ensemble& part);  // (the mallets, the bells, the timpani, the harp: src/strucktile.h)
// What is held, hung, squeezed or sung (src/heldtile.h): a part's pose and its player's own, drums too; its keys (id: the part's; raw:
// the file's key, key: the key played). A drum's strokes are keysVideoDrum's, by its instrument's name.
void keysVideoHeld(double t, int id, Ensemble& part);
void keysVideoHeldNote(double t, int id, int raw, int key, int vel);
void keysVideoHeldNoteOff(double t, int ch, int raw);
void keysVideoSungPhrase(uint32_t singer, const float* pcm, size_t n, double t0, double fs, const std::vector<KeysSungSpan>& notes);

// Its phrase: the breath in from `from` to `to`, the lungs after it and at the phrase's end (of the vital capacity), the end; and how it
// stands as the room hears it (radians, down and to a side).
void keysVideoSungBreath(uint32_t singer, const char* voice, double from, double to, double end, double fill0, double fill1);
void keysVideoSungPose(uint32_t singer, double t, double down, double side);

// The video: frames piped to ffmpeg with the sound; words: a karaoke .ass to burn in (a plain path; "": none),
// wordsTop: its highest row's top (of 1080). True if written.
bool keysVideoRender(const std::string& wav, const std::string& mp4, const std::string& words, int wordsTop);

}  // namespace pajupilli
