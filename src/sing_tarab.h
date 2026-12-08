// The tarab manner: how an Arabic singer sings a line over the maqam (the owner, 2026-12-08: the world's singing
// cultures, a tradition at a time; research/singing_arabic.md). Built on the piece's maqam tuning (src/maqam.h: one
// tuning chosen before the piece, which the singer's notes already follow) and the slides' rules (src/zahfa.h), on
// the controls the singer has: its pitch line, its vibrato, and the last notes' timing. No note is added: every
// ornament is a movement of the pitch inside a written note.
//   The ornaments ('urab): on a melisma's notes and on long notes, by lot from the singer's own stream: a mordent
//     with the upper or the lower neighbour, a turn (upper, the note, lower, the note), a note begun from its upper
//     neighbour, a doubled mordent on a long note. The neighbour is the next degree of the maqam (its scale by the
//     director's reading; without one: the pitch classes the part itself sings), at the maqam's own tuning: over
//     rast's third a step of 143 c, under it 151 c, never a tempered key. PJ_TARAB_ORNAMENTS x how often (0: none).
//     On a note sung on in its vowel the ornament waits for the singer's slow arrival (PJ_TARAB_ORN_AFTER_CS), and
//     no such note is begun from above.
//   The slides (zahfa) and the bent long note (ta'wir): planSlides' rules for a part whose pitch can slide (down
//     more than up, most of all into the tonic at a phrase's end; up late, down early), sung on the pitch line; the
//     note a slide settles on takes the hazzah, a wider, slower, sooner vibrato. PJ_ZAHFA x how often, as for the
//     instruments.
//   The qafla: a phrase that comes down onto the tonic and stops closes with the formula: the note before the last
//     turned with its upper neighbour, the slow slide down, on some a touch of the degree under the tonic where the
//     last note begins; the last two notes arrive a little late (PJ_TARAB_QAFLA_RIT x 5 % and 9 % of the notes
//     before them, 45 and 110 ms at most), and the tonic is held plain: no bend, the vibrato late and narrow or
//     none: a full stop. PJ_TARAB_QAFLA=0: no formula.
//   The leading tone: a note a semitone under the one it rises to is sung PJ_TARAB_LEADING_C (10) cents higher,
//     growing through the note.
//   The vibrato: narrow and quick (PJ_TARAB_VIB_C 14 cents, PJ_TARAB_VIB_HZ 6.4), arriving after the note's middle
//     on a note of 0.9 s or more, none on a shorter one. PJ_TARAB_VIB=0: the singer's own.
//   The layali: where the words are "ya leil ya 'ein" (in either writing), the ornaments come half as often again:
//     the singer's own time. Only the written notes are sung.
//   When: the piece is tuned to a maqam, or its words are Arabic (then without a maqam the neighbours are the part's
//     own notes, tempered: -maqam NAME:TONIC names the maqam). PJ_SINGER_TARAB=1: always; 0: never.
//     One log line says what was planned; PJ_TARAB_LOG=1: each gesture with its cents.
//   Not here: a mawwal's free rhythm (the written times are kept; the director's beat is not loosened for it), the
//     sayr (a maqam's path through its ajnas: the neighbours are the home scale's), notes added in a layali.
#ifndef PAJUPILLI_SING_TARAB_H_
#define PAJUPILLI_SING_TARAB_H_

#include <memory>
#include <string>
#include <vector>

namespace pajupilli {

struct SungNote;

struct TarabNote {
  struct Pt { float t, c; };  // seconds, cents
  std::vector<Pt> head;       // from the note's beginning
  std::vector<Pt> tail;       // against its end: t seconds before it
  float lift = 0;             // the leading tone's (cents at the note's end)
  float vibDepth = -1, vibDelay = 0, vibHz = 0;  // its own vibrato (depth in cents; < 0: the manner's rule)
  bool stop = false;          // a qafla's last note
  float carry = 0;            // the asked pitch moved by this (cents), and ...
  float base = 0;             // ... this much on the pitch line through the whole note
  bool quickIn = false, quickOut = false;  // the voice's own way into it, out of it made quick (a slide does it)
};

struct TarabPlan {
  std::vector<TarabNote> note;  // per note of the part
};

// The plan for a part (after its phrases and words are known), or none when the manner is not wanted. notes: the
// part as sung; a qafla's last notes are moved later in it. newSyl: the notes that begin a syllable (empty: no words).
std::shared_ptr<TarabPlan> tarabPlan(std::vector<SungNote>* notes, const std::vector<char>& newSyl, bool arabicWords, unsigned singer);

// Whether the director's own graces (PJ_ORNAMENTS: the Baroque and Classical player's trills, appoggiaturas, mordents
// and turns, their neighbours a tempered semitone or tone) are left out of a piece: its words are Arabic and the
// manner is on. PJ_TARAB_DIRECTOR_ORNAMENTS=1: they stay.
bool tarabOrnamentsOut(const std::vector<std::string>& lyricTexts);

// A note's asked pitch moved (cents): a phrase's last note that a slide comes down into keeps the pitch of the note
// before it as its asked one, the slide's arrival held on the pitch line through it: the voice's own way between
// the two notes does not move under the slide.
float tarabCarry(const TarabPlan& p, int index);
// Whether the voice's own way out of a note (out: true) or into it is made quick: a slide does the moving.
bool tarabQuick(const TarabPlan& p, int index, bool out);

// A text's first n bytes at most, ended between UTF-8 letters and not inside one (the log's "it begins": Arabic
// letters are two bytes each, and a cut inside one left a log that is not valid text).
size_t tarabTextCut(const std::string& text, size_t n);

// The pitch line's offset (cents) t seconds into note index's sung part, len long.
float tarabAim(const TarabPlan& p, int index, double t, double len);

// The manner's vibrato on a note len long.
void tarabVib(const TarabPlan& p, int index, double len, double* depth, double* delay, double* hz, bool* quicken, bool* straight);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_TARAB_H_
