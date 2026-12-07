# The bowed bodies' low modes against the catalogues

The owner, 2026-12-06, pasted a catalogue of the low modes for the violin, the viola, the cello and the 3/4 (jazz)
double bass (Gough, Bissinger; the families: substructure and whole-body bending, corpus shell modes, cavity air
modes, higher modes). Here the modes our bodies have (`BodyModes` from the grid, `src/bassbody.cc`; listed with
`PJ_BODY_LOBES_LOG=1 PJ_BODY_LOBES_PARITY=1 ./pajupilli -inst X -imp 60`), each with its class (odd across: the share of
its motion across, against breathing and along; odd through: top and back together), against them.

## What matches

| | A0 | B1- | B1+ | odd across (A2 / C2) |
|---|---|---|---|---|
| violin: catalogue | 270-290 | 430-480 | 510-580 | A2 1000-1200 (C2 600-750) |
| violin: ours | **279.5** (the f-holes' mode) | 363 / 372 (15 % low) | **538.7** | **1078 (0.94), 1130 (0.69), 1168 (0.79)**; none at 600-750 |
| viola: catalogue | 215-245 | 355-410 | 420-490 | A2 800-980 |
| viola: ours | **224.6** | **356.5** | **427.2** | **979.6 (0.98)**; 785 (0.46, odd through 0.61) |
| cello: catalogue | 95-105 | 155-175 | 180-205 | C2 210-260, A2 350-430 |
| cello: ours | **96.0** | **173.4** | **193.3** | **239.4 (0.44)**, 276 (0.53); 476.9 (0.97, A2 a little high) |
| double bass (3/4): catalogue | 58-66 | 90-115 | 110-135 | A2 220-270 |
| double bass: ours | **66.0** | **111.8** | 139.6 (a little high) | **244.1 (0.58)** |

The signature modes (the breathing ones, which carry the sound) and the transverse air mode sit where the catalogues
put them, and are classed as they say: A0, B1-, B1+ even both ways (odd across 0.01-0.07); A2 odd across.

## What is missing

Every family whose motion needs the box as a whole to move (the ribs, the neck, what hangs on it), as the grid
holds the plates' edges at the ribs:

- **Whole-body bending and substructure** (non-radiating, but felt, and they load the bridge: the wolf, the left
  hand's feel): B-1, B0 (often tuned to A0), the neck's yaw and torsion; the tailpiece's modes (ours: one tailpiece
  mode on its cord, `src/bass.cc`, and PJ_TAIL_ROCK); the cello's and bass's rocking on the endpin (the stage chain
  has the endpin's path into the floor) and the cello's weak low modes (PJ_CELLO_LOWMODES).
- **Twist and CBR** (antisymmetric, weak or nil radiators, CBR air out of one f-hole and in at the other): none of
  ours is odd across below the violin's 1078 Hz (the cello's first at 239 Hz).
- **C1, C2 as shell modes** (the bouts' longitudinal and transverse dipoles): no strongly odd mode in the C2 band on
  the violin; C1's longitudinal dipole is not a separate mode.
- **In-phase plate bending** (top and back moving together, odd through the thickness, 600-900 Hz on the violin):
  none of ours is (odd through at most 0.24 on the violin, 0.61 once on the viola, 0.42 on the cello).
- **A1** (the longitudinal air mode, near B1-): the air's 16 cells along the body should give it; not identified
  among the radiating modes (it radiates weakly alone).
- **The double bass's own build**: flat back with 3-4 braces, laminated (plywood) bodies' damping, gamba shoulders.
  Ours is one carved, round-backed design for the bowed contrabass and the jazz bass alike.

## What they would bring

- To the lobes and the room: the dipole radiators (CBR, C2, C1, in-phase bending, A2) are exactly the modes whose
  sound goes +/- into mirrored directions; at present only A2 and a few higher modes are.
- To the playing: B0 and the tailpiece near A0 or B1 (the luthier's tuning), the wolf's neighbourhood, the
  pizzicato's bloom on the jazz bass (B0 matched to A0); sideways plucking drives the rocking modes (CBR, C2).

## The orchestral (4/4) double bass, from the literature

The owner's review (Askenfelt 1982, KTH; Brown 2003/2004, IWK Vienna, a flatback and a roundback of one size: 104 cm
string, 0.204 m^3, 3.5 mm top; Guettler, Buen & Askenfelt 2008/2012 on the stage floor; DEGA, Graz):

| label | violin's | literature | ours (the one bass design) |
|---|---|---|---|
| endpin / floor | (cello, bass) | 20-100 Hz, +5 dB at 40-60 Hz on a compliant floor | the stage chain (cello; the bass?) |
| N (neck) | B0 | 55-70 Hz, near A0 in most basses | none |
| A0 | A0 | 65-67 Hz (<= 60 wanted); radiates more weakly than on violin or cello | 66.0 Hz |
| braces 1-4 | (flatback only) | 85-405 Hz, narrow, high Q | none (ours is round-backed) |
| T1 / A1 | B1- / A1 | 110-115 Hz, the main low radiator, alike flat or round | 111.8 Hz |
| C3 - C4 | B1+ / C1 / C2 | 125-160 Hz (C3 155 Hz) | 139.6, 174 Hz |
| plate modes | ring, island | 150-400 Hz, an even comb of admittance peaks in good basses | 174-304 Hz, uneven |
| bridge, highs | bridge hill | > 400 Hz; the highs (to ~7 kHz) beam forward within ~+-15 deg of the front | the lobes drawn at random, no forward beam |

- **Ours is a 3/4**: the grid's body is 1.11 m long, 0.68 m wide (16 x 69 mm, 8 x 85 mm); a 4/4's ~1.15-1.20 m.
- **Its air may be half the literature's**: the 16 cells (rho c^2 / kAirK) hold ~109 litres (ribs 0.20 m,
  tools/bassbody.py; the outline about 0.55 m^2) against the catalogue's 180-210 (3/4) and 204 (Brown), which the
  arching alone does not make up; the figures to be checked against Brown's paper before the body is changed. A0 lands right all the same (66 Hz), from the plates' compliance and the holes; the air's longitudinal
  modes (A1 ~115 Hz in Brown's) with it are too high or missing. To check: the ribs' depth in tools/bassbody.py.
- **The back plate** radiates a large share of the bass's lows (DEGA, Brown), more than on a violin.
- **Forward beaming** of the highs (GEBA, +-15 deg; Meyer's violin and cello the same way in kind: the top's normal
  takes the highs): the lobes are random over all directions, the mean front against back alike. A beam along the
  top's normal above the bridge hill, as the reed and brass bells have (Tube::beamOn), with the power kept.

## Next

In order:
1. The missing families as modes of their own (below).
2. Two basses: the bowed contrabass as a 4/4 orchestral, carved roundback (A0 ~60-65, N near A0, C3 ~155 Hz, the
   even comb 150-400 Hz), and the jazz double bass as a 3/4 flatback with four braces (narrow brace modes 85-405 Hz),
   laminated by choice (more damping, shorter pizzicato); both with the air's true volume.
3. The highs' forward beam along the top's normal, for the whole family.


(1) Add the missing families as modes of their own, from the catalogues' frequencies (scaled per design), each with
its drive at the two feet (by its symmetry: the antisymmetric ones by the feet's difference, which the soundpost
already makes unequal), its loss, and its radiation as its class gives it (none for the flapping modes, a dipole
along its axis for CBR, C1, C2, in-phase bending), joined to the modal bank as BodyModes takes the f-holes' plugs.
