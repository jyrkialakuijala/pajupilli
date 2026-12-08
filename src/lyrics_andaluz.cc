// Andalusian diction for the cante: src/lyrics_andaluz.h.
#include "lyrics_andaluz.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "lyrics_iberian.h"
#include "sing_iberia.h"

namespace pajupilli {
namespace {

bool isVowelLetter(char32_t c) {
  return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 0xe1 || c == 0xe9 || c == 0xed || c == 0xf3 || c == 0xfa || c == 0xfc;
}

std::string utf8(const std::u32string& s) {
  std::string o;
  for (char32_t c : s) {
    if (c < 0x80) o += char(c);
    else if (c < 0x800) o += char(0xc0 | (c >> 6)), o += char(0x80 | (c & 0x3f));
    else o += char(0xe0 | (c >> 12)), o += char(0x80 | ((c >> 6) & 0x3f)), o += char(0x80 | (c & 0x3f));
  }
  return o;
}

std::string said(const std::vector<AndaluzSound>& s) {
  std::string o;
  for (const AndaluzSound& a : s) o += (a.stressed ? "\xcb\x88" : "") + a.ipa;
  return o;
}

}  // namespace

bool andaluzOn() {
  static const int kForce = int(knob("PJ_LYRICS_ANDALUZ", -1));
  if (kForce >= 0) return kForce > 0;
  if (const char* e = std::getenv("PJ_SINGER_IBERIA")) {
    if (!std::strcmp(e, "cante") || !std::strcmp(e, "flamenco")) return true;
    if (!std::strcmp(e, "0") || !std::strcmp(e, "none") || !std::strcmp(e, "off") || !std::strcmp(e, "fado")) return false;
  }
  return iberiaCanteAbout(lyricScoreAbout(), nullptr);
}

void andaluzWord(const std::u32string& w, char32_t next, std::vector<AndaluzSound>* sounds) {
  static const int kS = int(knob("PJ_ANDALUZ_S", 1)), kD = int(knob("PJ_ANDALUZ_D", 1)), kCeceo = int(knob("PJ_ANDALUZ_CECEO", 0));
  static const int kLr = int(knob("PJ_ANDALUZ_LR", 1)), kCh = int(knob("PJ_ANDALUZ_CH", 1)), kJ = int(knob("PJ_ANDALUZ_J", 1));
  static const bool kTrace = knob("PJ_LYRICS_TRACE", 0) > 0 || std::getenv("PJ_SINGER_LYR_LOG") != nullptr;
  std::vector<AndaluzSound>& s = *sounds;
  const std::string before = kTrace ? said(s) : std::string();
  const bool nextVowel = next && isVowelLetter(next);
  auto openBefore = [&](size_t k) {  // (the vowel before sound k opened)
    if (k == 0 || !s[k - 1].vowel) return;
    if (s[k - 1].ipa == "e") s[k - 1].ipa = "\xc9\x9b";
    else if (s[k - 1].ipa == "o") s[k - 1].ipa = "\xc9\x94";
  };
  std::vector<char> gone(s.size(), 0);
  for (size_t k = 0; k < s.size(); ++k) {
    if (s[k].vowel) continue;
    const char32_t letter = s[k].at >= 0 && size_t(s[k].at) < w.size() ? w[size_t(s[k].at)] : 0;
    const bool last = k + 1 == s.size();
    const bool beforeCons = !last && !s[k + 1].vowel;
    const bool afterVowel = k > 0 && s[k - 1].vowel;
    std::string& ipa = s[k].ipa;
    // (the closing s: the reader's s or z from the letters s, z, x; a θ from a closing z too)
    const bool sibilant = ipa == "s" || ipa == "z" || ipa == "\xce\xb8";
    if (sibilant && afterVowel && (last || beforeCons) && kS > 0) {
      openBefore(k);
      if (kS >= 2 || (last && !next)) gone[k] = 1;
      else ipa = "h";
      continue;
    }
    if (ipa == "\xce\xb8") { ipa = kCeceo ? "\xce\xb8" : "s"; continue; }  // seseo
    if (ipa == "s" && kCeceo) { ipa = "\xce\xb8"; continue; }
    if (ipa == "x" && kJ > 0) { ipa = "h"; continue; }
    if (ipa == "\xca\xa7" && kCh > 0) { ipa = "\xca\x83"; continue; }
    if (ipa == "\xca\x8e") { ipa = "\xca\x9d"; continue; }
    if (letter == 'd' && kD > 0 && afterVowel) {
      if (last) { gone[k] = 1; continue; }
      // (between a stressed vowel and the word's last a or o, an s after it or not)
      const bool lastVowel = s[k + 1].vowel && (s[k + 1].ipa == "a" || s[k + 1].ipa == "o") && (k + 2 == s.size() || (k + 3 == s.size() && !s[k + 2].vowel && w.back() == 's'));
      if (lastVowel && s[k - 1].stressed) { gone[k] = 1; continue; }
    }
    if (kLr > 0 && afterVowel) {
      if (ipa == "l" && beforeCons) { ipa = "\xc9\xbe"; continue; }
      if ((ipa == "l" || ipa == "\xc9\xbe") && last && !nextVowel && s.size() > 2) { openBefore(k); gone[k] = 1; continue; }
    }
    if (ipa == "n" && last && !next && afterVowel) { ipa = "\xc5\x8b"; continue; }
  }
  std::vector<AndaluzSound> out;
  for (size_t k = 0; k < s.size(); ++k)
    if (!gone[k]) out.push_back(s[k]);
  s = std::move(out);
  if (kTrace) {
    const std::string after = said(s);
    if (after != before) std::fprintf(stderr, "andaluz: %s: %s -> %s\n", utf8(w).c_str(), before.c_str(), after.c_str());
  }
}

}  // namespace pajupilli
