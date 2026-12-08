// Andalusian diction for the cante's Spanish (2026-12-08; SingerDesign.md 17, research/singing_flamenco_fado.md): a
// variety of the Spanish reader (src/lyrics_iberian.cc), applied to a word's sounds after the reader's own rules.
//   - an s (z, x) that closes a syllable is breathed (h) before a consonant or the next word's vowel and dropped
//     before a pause, the vowel before it opened (e ɛ, o ɔ): "los niños" lɔh niɲɔ (PJ_ANDALUZ_S 1; 2: dropped
//     everywhere; 0: kept);
//   - a word's last d dropped (verdad -dá), and the d between a stressed vowel and a last a or o (cantado -ao,
//     perdido -ío, nada na.a, todo to.o) (PJ_ANDALUZ_D);
//   - seseo: θ as s (PJ_ANDALUZ_CECEO=1: ceceo, s as θ);
//   - l before a consonant as r (alma arma); a word's last r and l dropped before a pause or a consonant, the
//     vowel opened (mujer muhɛ) (PJ_ANDALUZ_LR);
//   - ch softened to ʃ (PJ_ANDALUZ_CH); j and soft g breathed: h (PJ_ANDALUZ_J); ll as y; a last n velar (ŋ);
//   - what the text writes itself (pa', na', to', cantao) is read as written.
// On for the cante (the palo in the score's title or names, PJ_SINGER_IBERIA=cante); PJ_LYRICS_ANDALUZ=1 / 0
// forces it on / off. PJ_LYRICS_TRACE=1 or PJ_SINGER_LYR_LOG=1 prints each word changed.
#ifndef PAJUPILLI_LYRICS_ANDALUZ_H_
#define PAJUPILLI_LYRICS_ANDALUZ_H_

#include <string>
#include <vector>

namespace pajupilli {

struct AndaluzSound {
  std::string ipa;
  int at = 0;          // the letter of the word it came from
  bool vowel = false, stressed = false;
  int src = 0;         // which of the reader's sounds it is (its place in the list given)
};

bool andaluzOn();

// A word's sounds changed in place (sounds may go). w: the word's letters in lower case; next: the next word's
// first sounded letter (0: a pause follows).
void andaluzWord(const std::u32string& w, char32_t next, std::vector<AndaluzSound>* sounds);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_ANDALUZ_H_
