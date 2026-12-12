# Key-to-Key Continuity

Measurements of how smoothly each instrument transitions from key `k` to key `k + 1` in both
loudness and timbre, checked with `tools/continuity.py` using Zimtohrli
(`~/zimtohrli/build/lib.linux-x86_64-cpython-314/pyohrli`) at 48 kHz.

## Protocol

For adjacent keys `k` and `k + 1` at a fixed velocity `v` (default `80`):

1. Render `k` (`s_k`) and `k + 1` (`s_{k+1}`) at 48 kHz (`-seq` or `--mode play`).
2. **Pitch-transposition alignment:** Resample `s_{k+1}` by `2**(1/12)` (8-tap Lanczos sinc
   interpolator) so `s_{k+1}` plays `2**(1/12)` times slower, shifting its `f0` and harmonics
   down by 1 semitone to match `s_k`. Crop both to the same analysis window `[t0, t1]`.
3. **Metrics:**
   - `dL = L(k + 1) - L(k)` in dB (`LEVEL-STEP` if `|dL| > 5.0 dB`).
   - `z_raw`: Zimtohrli distance between `s_k` and slowed `s_{k+1}` (combined level + timbre).
   - `z_norm`: Zimtohrli distance after RMS normalization (`TIMBRE-BREAK` if `> 0.010`, adjustable via `--thresh`).

```bash
python3 tools/continuity.py -inst NAME --keys 38..68 --no-vel --key-vel 80
```

## Findings

### Smooth instruments (baseline)

- **`steel-drums` (`52..85:3`, `v=80`, `0.01..0.40 s`):**
  - `z_norm = 0.0001–0.0037` across the whole compass; `|dL| <= 1.7 dB`; zero flags.
- **`trumpet` (`55..71:4`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0007–0.0034`; `dL = +0.8..+2.4 dB`; zero flags.
- **`flute` (`60..72:3`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0017–0.0035`; `dL = +0.6..+1.9 dB`; zero flags.
- **`trombone` (`41..73:4`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0004–0.0056`; `dL = -1.0..+2.1 dB`; zero flags.
- **`horn` (`42..74:4`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0008–0.0071`; `dL = +0.2..+4.0 dB`; zero flags.
- **`accordion` (`48..76:4`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0016–0.0061`; `dL = +0.0..+0.4 dB`; zero flags.
- **`oboe` (`58..82:3`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0012–0.0046`; one `LEVEL-STEP` at `79→80` (`-5.3 dB`).
- **`cello` (`36..68:4`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0027–0.0074`; `LEVEL-STEP` at `48→49` (`+5.8 dB`), `64→65` (`+6.8 dB`), `68→69` (`-9.0 dB`).
- **`kalimba` (`48..84:4`, `v=80`, `0.01..0.40 s`):**
  - `z_norm = 0.0001–0.0021`; `dL` within `±2.7 dB`; zero flags.
- **`koto` (`48..76:4`, `v=80`, `0.01..0.40 s`):**
  - `z_norm = 0.0031–0.0093`; `LEVEL-STEP` at pressed→open Hirajōshi transitions (`52→53 +6.8 dB`, `60→61 +8.3 dB`, `72→73 +10.3 dB`, authentic left-hand press damping).
- **`pizzicato-strings` (`36..84:6`, `v=80`, `0.01..0.35 s`):**
  - `z_norm = 0.0076–0.0220` (`LEVEL-STEP` at `60→61 -6.8 dB`, `66→67 +5.0 dB`, open/stopped crossings across 24 seats).
- **`strings` (`36..84:6`, `v=80`, `0.15..0.55 s`):**
  - `z_norm = 0.0075–0.0142` (`LEVEL-STEP` at `78→79 -5.1 dB`, `84→85 +5.9 dB`).

### Grand Piano (`grand-piano`) — `E2 → F2` Bass Break (`40 → 41`)

- **Compass baseline (`24..96:6`, `v=80`, `0.02..0.50 s`):**
  - Most semitone steps lie at `z_norm = 0.0007–0.0067`.
  - Across the bass break (`38..44`):
    - `v=45`: `39→40: 0.0011`, **`40→41: 0.0062`**, `41→42: 0.0012`
    - `v=80`: `39→40: 0.0020`, **`40→41: 0.0107` (`TIMBRE-BREAK`)**, `41→42: 0.0051`
    - `v=115`: `39→40: 0.0113`, **`40→41: 0.0179`**, `41→42: 0.0119`
- **Why `40 → 41` breaks (partial comparison of `E2` vs slowed `F2` at `v=80`):**
  - `p1` (`82.4 Hz`): `F2` is `-18.4 dB` weaker than `E2` (front mics, bass bridge vs long bridge).
  - `p2..p5`: alternate `±4..7 dB` (`+4.1, -6.2, +4.8, -6.9 dB`) from the two bridges' modes.
  - `p13..p16` (`1.07–1.32 kHz`): `F2` is `-17..-31.5 dB` darker than `E2` (`F2` still receives `w = 0.8` of `KWOUND=0.6` and `PIVOTWOUND=12`).
- **Adjustments tested (`src/piano.cc`):**
  - Added per-key hammer knobs `PJ_PIANO_E2_{K,COL,NAP,NAPK,DB}` and `PJ_PIANO_F2_{K,COL,NAP,NAPK,DB}` (defaults `1.0` / `0.0`).
  - Hammer-only sweeps (`0.4×..2.5×`) reduce `40→41` by ~5–10% at best (`F2_K=0.7`: `0.0062→0.0055` at `v45`, `0.0179→0.0173` at `v115`; `E2_K=1.5`: `0.0107→0.0102` at `v80`; `E2_NAP=2.5`: `0.0179→0.0169` at `v115`).
  - Raising `F2` stiffness (`F2_K=3..5`, `KV21=3..5`) *increased* `z_norm(40→41)` (`0.0112–0.0148` at `v80`) because Zimtohrli weights `p1..p5` heavily.
  - Moving strike points (`PJ_PIANO_STRIKE20` / `PJ_PIANO_STRIKE21` away from `0.125`) worsened `40→41` (`0.0092–0.0112` at `v45`, `0.0191–0.0227` at `v115`) and hurt `39→40` and `41→42`.
  - `PJ_PIANO_BREAKBLEND=3 PJ_PIANO_BREAKEVEN=1.5` gave `v80`: `0.0107 → 0.0101`.
  - **Conclusion:** Closing `40→41` further requires re-voicing the bass-bridge vs long-bridge radiation in `tools/pianoboard.py` (1-string vs 3-string unison + `p1..p5` board admittance).

### Clarinet (`clarinet`) — Break (`64..70`)

- **Before (`G#4` / `68` missing register vent `xoxx...`):** `68→69` had an `11.3–18.7 dB` level step (`G#4` `-17 c`, capped at `0.65` dynamics).
- **After (`68` switched to real Boehm `ooxxoxooxoxoxooxooo` in `src/designs.cc:56`):**
  - `64→65`: `dL = -6.5 dB` (`z_norm = 0.0078`, `LEVEL-STEP`; `F4` has `lips x2.00`, `1–4 kHz` `-13..-24 dB` vs `E4`'s `+2.7..-4.3 dB`).
  - `65→66`: `dL = +5.7 dB` (`z_norm = 0.0059`, `LEVEL-STEP`).
  - `67→68`: `dL = +4.0 dB` (`z_norm = 0.0111`).
  - `68→69`: `dL = +6.7 dB` (`z_norm = 0.0119`, `LEVEL-STEP`; `A4` has `lips x0.64`, `1–4 kHz` `+21.3..+13.3 dB` vs `G4`'s `-11.3..-26.6 dB`).
  - `70→71`: `dL = +1.7 dB` (`z_norm = 0.0034`).

### Nylon Guitar (`nylon-guitar`) — Body Resonances & String Crossings (`40..68`)

- **In `-seq` (raw):** body resonances (`A0 ~98 Hz`, `T1 ~208 Hz`) cause `-30.7 dB` (`C#3`) to `-12.2 dB` (`G#3`) swings (`LEVEL-STEP` at `44→45` `-6.1 dB`, `56→57` `-5.4 dB`).
- **In `--mode play` (`gmkeys_data.h` trend row active):** all `LEVEL-STEP` flags disappear (`dL` within `±3.0 dB`). `TIMBRE-BREAK` flags remain at open/fretted string transitions:
  - `59→60` (`B3→C4`): `z_norm = 0.0165`
  - `63→64` (`D#4→E4` open): `z_norm = 0.0116`
  - `64→65` (`E4` open `→ F4` fretted): `z_norm = 0.0117`
  - `67→68` (`G4→G#4`): `z_norm = 0.0120`
