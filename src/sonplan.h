// The Cuban son's microtiming lanes (Microtiming.md 4.1; the owner, 2026-12-01: a drum part on the grid "feels 'German',
// there is nothing laid back in the beat"): the claves at the centre, the bass early on its anticipations, the bongos,
// maracas and guiro behind, beat 4 (the ponche) together with the bass. Only parts that stand on the grid are moved; a
// part with its player's own timing is kept, but the bass's mean, which is moved as a whole. Two of the hands at least
// have to stand there, each with 16 strokes or more, 85 % of them within 9 ms of a sixteenth.
#pragma once

#include <string>
#include <vector>

namespace pajupilli {

struct SonNote {
  double beat;       // quarters, as written
  double t;          // s
  double len;        // a quarter's length there (s)
  int key, velocity;
  bool drum, bass;   // (neither: the rest of the band, only listened to)
  int comp = -1;     // (its channel, a guitar's or a piano's: planSamba)
};

struct SonMove { double dt = 0, weight = 1; };  // s, and the velocity's factor

// barBeats: the bar's quarters (4: else nothing). depth: 1 as designed. Empty if nothing stands on the grid.
std::vector<SonMove> planSon(const std::vector<SonNote>& notes, double barBeats, double depth, std::string* said);

// The samba's sixteenths (EthnicBeats.md 3): how far each of a beat's four stands off the grid, in beats: the second late and the
// third early, squeezed together, the fourth ahead into the beat. The singer's (sing_latam.cc) and the band's, one place.
double sambaPlace(int sixteenth);
// The band's: the shakers, the hi-hat and the other hands whole, a guitar's or a piano's chords and the bass's pickups 0.6 of it, the
// surdo and the bass drum on the beat; only parts on the grid, as above. The second and third sixteenths of the shakers and the
// hi-hat lighter. depth: 1; a bossa's 0.5. A part written in eighths has no sixteenths to move.
std::vector<SonMove> planSamba(const std::vector<SonNote>& notes, double depth, std::string* said);

// The congas' and bongos' strokes by their place in a bar of four, where a file wrote them all alike: the slap on 2, the open pair into
// the next bar, the bongo's 1 and 3. A part with velocities of its own has 0.4 of it.
struct CongaStroke { double beat; double bpm; int key, velocity; };
struct CongaAccent { int velocity; int slap; };  // (slap: 1 the slap, -1 none whatever its velocity, 0 the player's choice)
std::vector<CongaAccent> planHandAccents(const std::vector<CongaStroke>& strokes, double barBeats, double depth, std::string* said);

}  // namespace pajupilli
