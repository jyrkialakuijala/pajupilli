// The Southern and East African choir's manner (the owner, 2026-12-08: isicathamiya, mbube, makwaya, call and
// response), for a choir score read as one singer a line (src/musicxml.cc). Recognised for the piece from its sung
// lines together (africanChoirPlan), each singer then told its share (SingManner, JazzSinger::setManner):
//   - makwaya (the mission-school hymn's choir: "Nkosi Sikelel' iAfrika"): a mixed choir in parts with isiZulu,
//     isiXhosa, Sesotho or Kiswahili words. A full, straight tone (the vibrato a third of the school's), a firm
//     rhythm (every line on the written times: no singer's own leaning), a firm bass (+1.5 dB), the entries after
//     a shared rest swung into together (a short scoop from 0.8 semitones under over 100 ms, the same for all).
//   - isicathamiya (the men's choir of the hostels, "on tiptoe": one lead, an alto, a tenor, many basses): men's
//     lines only and soft to middling dynamics. Soft (the level 0.35 down, some 2.6 dB with the softer colour), very
//     little vibrato (an eighth), the bass line the strongest (+7.8 dB: six basses to the one voice of each upper
//     part), the group sliding up into a chord together after a rest (0.7 of its entries, from 2.5 semitones under
//     over 220 ms), a falling glissando together off 0.6 of its phrase ends (4.5 semitones over the note's last 0.4,
//     half a second at most), soft swells on the long chords.
//   - mbube (its loud forerunner): men's lines and loud dynamics (the middle velocity 90 or over). Loud, the bass
//     as strong, less sliding (0.4 of the entries, 1.5 semitones over 150 ms; 0.35 of the ends, 3 semitones), a
//     little more vibrato (a quarter).
//   - call and response, in any of the three: a line that sings alone for a fifth of its notes or more, the others
//     answering, is the leader: a little ahead of the beat at its entries (25 ms), freer (its own slides up into
//     some notes, 1.5 to 2.5 semitones over 130 to 200 ms; more of its vibrato: the group's share + 0.4), a little forward (+2 dB); the answering lines tight: the written times,
//     straight, their slides and falls decided once for the group.
// What a group does together (a slide into a chord, a fall off a phrase's end) is decided once, at a time of the
// score, and every line takes it there with its own voice (SingerDesign.md 10.2).
// PJ_CHOIR_MANNER=0: none; isicathamiya, mbube, makwaya: that one, whatever the words; not set: by the rules.
// PJ_CHOIR_MANNER_LOG=1: the shared events' times. PJ_CHOIR_MANNER_ONLY=N: channel N's singer alone heard (measuring).
// PJ_CHOIR_MANNER_VIB, PJ_CHOIR_MANNER_BASS_DB, PJ_CHOIR_MANNER_LEVEL, PJ_CHOIR_MANNER_LOUD, PJ_CHOIR_MANNER_LEAD_DB, PJ_CHOIR_MANNER_AHEAD_MS,
// PJ_CHOIR_MANNER_SLIDE (x the slides' share and depth), PJ_CHOIR_MANNER_FALL (x the falls'): the manner's amounts.
// PJ_CHOIR_MANNER_SWELL: isicathamiya's swell alone (mbube and makwaya have none, whatever it says).
#ifndef PAJUPILLI_SING_AFRICAN_H_
#define PAJUPILLI_SING_AFRICAN_H_

#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace pajupilli {

struct SungNote;

// One singer's share of a choir's manner (none by default: the singer as it is).
struct SingManner {
  enum Kind { kNone, kIsicathamiya, kMbube, kMakwaya };
  int kind = kNone;
  bool leader = false;
  bool on() const { return kind != kNone; }
  int lang = -1;       // the choir's language (a LyricLang; -1: each singer's own guess): one choir, one language
  float vib = 1;       // x the vibrato's extent
  float gainDb = 0;    // the line's level in the balance
  // By the written time a note begins at (s):
  struct At { double t; float st, ms; };
  std::vector<At> ahead;  // begun ms early (a leader's entries)
  std::vector<At> slide;  // slid up into from st semitones under, over ms
  std::vector<At> fall;   // its end falls st semitones over its last ms
  // The note beginning at t (60 ms either way): how early it begins, s.
  double aheadAt(double t) const;
  // The pitch of the note begun at t (60 ms either way), `into` s into its `len` s, against the note's own, cents:
  // the slide up into it (from st under, eased in over ms) and the fall off its end (to st under over its last ms).
  float cents(double t, double into, double len) const;
};

// A choir's sung lines as a file has them.
struct ChoirNote { double on = 0, off = 0; int key = 60, vel = 80; std::string lyric; };
struct ChoirLine { int id = 0; bool octaveDown = false; std::vector<ChoirNote> notes; };

// The piece's manner from its sung lines (one piece a process: the last one planned), said in the log.
void africanChoirPlan(std::vector<ChoirLine> lines);
// A line's share of it (id as planned), and its notes' levels moved to the manner's (soft, loud, the swells).
SingManner africanChoirManner(int id, std::vector<SungNote>* notes);

// The sung lines of a song as src/midifile.cc has it (its Song and parts: the lead singers' channels), planned.
template <class Song, class Parts>
void africanChoirScan(const Song& song, const Parts& parts, double startT) {
  std::map<int, ChoirLine> lines;
  std::map<long, size_t> open;
  std::map<int, long> taken;
  int pg[16] = {};
  for (const auto& e : song.ev) {
    const int ech = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) pg[ech] = e.a;
    if ((kind != 0x80 && kind != 0x90) || ech == 9) continue;
    const int id = ech * 128 + pg[ech];
    const auto p = parts.find(id);
    if (p == parts.end() || std::strcmp(p->second.inst->name, "voice-lead") != 0) continue;
    ChoirLine& l = lines[id];
    l.id = id;
    const auto o = open.find(long(id) * 128 + e.a);
    if (o != open.end()) {
      l.notes[o->second].off = e.t - startT;
      open.erase(o);
    }
    if (kind != 0x90 || e.b == 0) continue;  // (a note left out of the rendering, -only, is still the score's)
    ChoirNote n;
    n.on = e.t - startT, n.off = n.on + 0.25, n.key = e.a, n.vel = e.b;
    // (a lyric once: a later note with the same one is an ornament made of its note, a melisma)
    if (e.lyric >= 0 && taken[id] != e.lyric + 1) n.lyric = song.lyrics[size_t(e.lyric)].text, taken[id] = e.lyric + 1;
    if (const auto h = song.voiceHint.find(e.track); h != song.voiceHint.end() && h->second.octaveDown) l.octaveDown = true;
    open[long(id) * 128 + e.a] = l.notes.size();
    l.notes.push_back(n);
  }
  std::vector<ChoirLine> all;
  for (auto& [id, l] : lines) all.push_back(std::move(l));
  africanChoirPlan(std::move(all));
}

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_AFRICAN_H_
