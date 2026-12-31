// What the band shouts: sayings from the day of someone who loves artificial intelligence, as sounds (ARPAbet's names) and rhythm. "EH.67*": a vowel that begins at
// beat 0.67 of the bar; * the ones that are leant on. The consonants before it come before its beat. ends: where the last sound stops. Everybody hits the
// bar's first beat and stops, and is back on its third (beat 2): a line may begin at about 0.33, and its last syllable may fall on 2, with the band.
// least: the shortest beat (s) its consonants have room in, where they are many.
#pragma once

namespace swing {

struct Saying { const char* text; const char* sounds; double ends, least = 0; };
constexpr Saying kSayings[] = {
    {"Attention's all you need!", "AH.33 T EH.67* N CH AH1 N Z AO1.33* L Y UW1.67 N IY2* D", 2.7, 0.45},
    {"Stack more layers!", "S T AE.67* K M AO1 R L EY1.33* ER1.67 Z", 2.0},
    {"Out of memory!", "AW.67* T AH1 V M EH1.33* M R IY1.67", 2.0},
    {"One more epoch!", "W AH.5* N M AO1 R IY1.5* P AO2 K", 2.4},
    {"Let it cook!", "L EH1* T IH1.33 T K UH1.67* K", 2.0},
    {"Who needs sleep?", "HH UW1* N IY1.33 D Z S L IY1.67* P", 2.05},
    {"Context is full!", "K AA.67* N T EH1 K S T IH1.33 Z F UH1.67* L", 2.1, 0.5},
    {"You're absolutely right!", "Y UH.33 R AE.67* B S AH1 L UW1.33* T L IY1.67 R AY2* T", 2.7},
    {"Think step by step!", "TH IH.67* NG K S T EH1* P B AY1.33 S T EH1.67* P", 2.05, 0.56},
    {"More G P Us!", "M AO.5 R JH IY1* P IY1.5* Y UW2* Z", 2.7},
    {"Just one more prompt!", "JH AH.67 S T W AH1* N M AO1.33 R P R AA1.67* M P T", 2.1, 0.52},
    {"Ship it!", "SH IH1* P IH1.5 T", 1.85},
    {"Beat the benchmark!", "B IY.5* T DH AH1 B EH1.33* N CH M AA1.67 R K", 2.05, 0.5},
    {"The loss is down!", "DH AH.67 L AO1* S IH1.33 Z D AW1.67* N", 2.15},
    {"We're so back!", "W IY.5 R S OW1* B AE1.5* K", 1.95},
    {"We need more compute!", "W IY.33 N IY.67* D M AO1 R K AH1.33 M P Y UW1.67* T", 2.1, 0.5},
    {"Read the paper!", "R IY.67* D DH AH1 P EY1.33* P ER1.67", 2.0},
    {"I love this paper!", "AY.33 L AH.67* V DH IH1 S P EY1.33* P ER1.67", 2.0},
    {"Let it think!", "L EH1* T IH1.33 T TH IH1.67* NG K", 2.1},
    {"Where's my G P U?", "W EH.33* R Z M AY.67 JH IY1* P IY1.33 Y UW1.67*", 2.1},
    {"It can code!", "IH.67 T K AE1 N K OW1.33* D", 1.85},
    {"It's alive!", "IH.67 T S AH1 L AY1.33* V", 1.95},
    {"No more bugs!", "N OW.5* M AO1 R B AH1.5* G Z", 2.0},
    {"More data!", "M AO.5 R D EY1* T AH1.5", 1.95},
    {"A G I!", "EY.5* JH IY1 AY1.5*", 2.1},
    {"Next token!", "N EH.5* K S T OW1.33* K EH1.67 N", 2.0},
    {"New weights!", "N UW.5 W EY1* T S", 1.8},
    {"Go deep!", "G OW.5 D IY1* P", 1.75},
    {"Hey!", "HH EY1*", 1.7},
    {"Oh, yeah!", "OW.5 Y AE1*", 1.8},
    {"Take it away!", "T EY1* K IH1.33 T AH1.67 W EY2*", 2.75},
};
constexpr int kSaid = int(sizeof kSayings / sizeof *kSayings);
// The shortest way from one vowel to the next, in beats: how fast a song can be for it.
constexpr double closestIn(const Saying& s) {
  double was = -9, least = 9;
  for (const char* p = s.sounds; *p; ++p) {
    if (!(*p == '.' || (*p >= '0' && *p <= '9'))) continue;
    double at = 0, part = 0;
    for (; *p == '.' || (*p >= '0' && *p <= '9'); ++p) {
      if (*p == '.') part = 0.1;
      else if (part > 0) at += part * (*p - '0'), part *= 0.1;
      else at = 10 * at + (*p - '0');
    }
    least = at - was < least ? at - was : least, was = at;
    if (!*p) break;
  }
  return least;
}

constexpr double leastBeat(const Saying& s) { const double alone = 0.118 / closestIn(s); return alone > s.least ? alone : s.least; }  // (s: said faster it is gabbled)

}  // namespace swing
