# Velocity Continuity

Measurements of how smoothly each instrument's loudness and timbre change with MIDI velocity,
checked with `tools/continuity.py` using Zimtohrli (`~/zimtohrli/build/lib.linux-x86_64-cpython-314/pyohrli`)
at 48 kHz.

## Protocol

For a key `k` and a velocity triple `(v0, v1, v2)` (typically `67, 77, 87` with step 10, plus
probes near dynamic edges such as `30, 40, 50`):

1. Render `on k v` at 48 kHz (dry `-seq`, or `-play -room dry` with `--mode play`).
2. **Level continuity (`L` in dBFS over the analysis window):**
   - **Monotonicity:** `L(v0) <= L(v1) <= L(v2)` (`NON-MONO` if a harder key is > 0.2 dB quieter).
   - **Smoothness / curvature:** `curv = |L(v1) - 0.5 * (L(v0) + L(v2))|` (`CURV>3dB` if > 3.0 dB).
   - **Dead / flat range:** flagged `FLAT` if `L(v2) - L(v0) < 0.3 dB` and raw Zimtohrli `d02 < 0.002`.
3. **Zimtohrli perceptual continuity:**
   - **Raw distance (`d01`, `d12`, `d02`):** combined loudness + timbre distance.
   - **RMS-normalized distance (`dn01`, `dn12`, `dn02`):** pure timbre distance (`TIMBRE-JUMP` if `max(dn01, dn12) > 0.010`, adjustable via `--thresh`).

```bash
python3 tools/continuity.py -inst NAME --keys 48..72:4 --vel-triples 67,77,87 --no-keys
```

## Findings

### Smooth instruments (baseline)

- **`flute` (`60..72:3`, `67/77/87`, `0.15..0.55 s`):**
  - `curv = 0.01 dB` across all tested keys; `dn01, dn12 = 0.0003–0.0012`; zero flags.
- **`trumpet` (`55..71:4`, `67/77/87`, `0.15..0.55 s`):**
  - `curv = 0.05–0.35 dB`; `dn01, dn12 = 0.0003–0.0021`; zero flags.
- **`grand-piano` (`38..43`, `67/77/87`, `0.02..0.50 s`):**
  - `curv = 0.01–0.13 dB`; `dn01, dn12 = 0.0006–0.0030`; zero flags.
- **`clarinet` (`64..70`, `67/77/87`, `0.15..0.55 s`):**
  - `curv = 0.04–0.30 dB`; `dn01, dn12 = 0.0003–0.0064` (`68` G#4 highest at `0.0064`); zero flags.
- **`steel-drums` (`52..85:3`, `67/77/87`, `0.01..0.40 s`):**
  - `curv = 0.02–0.37 dB`; `dn01, dn12 = 0.0001–0.0029`; zero flags.
- **`nylon-guitar` (`40..76:4`, `67/77/87`, `0.01..0.45 s`):**
  - `curv = 0.05–0.33 dB` on `40..64` and `76`, rising to `1.41 dB` at `68` and `0.86 dB` at `72`; `dn01, dn12 <= 0.0026`; zero flags.
- **`trombone` (`41..73:4`, `45/55/65` and `85/95/105`, `0.15..0.55 s`):**
  - `curv = 0.01–0.70 dB`; `dn01, dn12 <= 0.0039`; zero flags across all 9 keys and both triples.
- **`horn` (`42..74:4`, `45/55/65` and `75/85/95`, `0.15..0.55 s`):**
  - `curv = 0.01–0.35 dB`; `dn01, dn12 <= 0.0058`; zero flags.
- **`cello` (`36..68:4`, `45/55/65` and `85/95/105`, `0.15..0.55 s`):**
  - `curv = 0.01–1.05 dB`; `dn01, dn12 <= 0.0068`; zero flags.
- **`accordion` (`48..76:4`, `45/55/65` and `85/95/105`, `0.15..0.55 s`):**
  - `curv = 0.02–0.09 dB`; `dn01, dn12 <= 0.0024`; zero flags.
- **Drums & cymbals (`stick-snare` 38, `jazz-kick` 36, `tom-12` 38, `ride-cymbal` 38, `crash-cymbal` 38, `hi-hat` 42/44/46, triples `25/35/45` through `105/115/125`):**
  - Zero flags across all drums and cymbals (`curv 0.01–2.17 dB`, `dn01, dn12 <= 0.0075`).
- **`oboe` (`--mode play --prog 68`, `58..82:3`, `45/55/65` and `75/85/95`):**
  - Smooth in `-play` (`curv 0.04–0.51 dB`, `dn01, dn12 <= 0.0021`, zero flags); in raw `-seq`, `58, 61, 64` are `FLAT` (0.50..0.50) and `67, 70` dip slightly at `75/85/95` (`NON-MONO`, `-27.4 → -28.0 dB`) because `oboe` does not use `kDynOpen_` (the reed bite) without re-practising its slurs.
- **`pizzicato-strings` (`36..84:6`, `45/55/65` and `85/95/105`, `0.01..0.35 s`):**
  - `curv = 0.07–0.50 dB`; `dn01, dn12 <= 0.0008`; zero flags across all 9 registers.
- **`strings` (`36..84:6`, `45/55/65` and `85/95/105`, `0.15..0.55 s`):**
  - Each `-seq` render draws fresh random vibrato/bowing phases across 24 seats, giving `dn01, dn12 ~ 0.007–0.014` (`TIMBRE-JUMP`) and occasional `±1 dB` `NON-MONO` / `CURV>3dB` (`42` at `45/55/65`: `3.40 dB`).
- **`koto` (`48..76:4`, `45/55/65` and `85/95/105`, `0.01..0.40 s`):**
  - `curv = 0.09–0.41 dB`; `dn01, dn12 <= 0.0077`; zero flags.
- **`kalimba` (`48..84:4`, `45/55/65` and `85/95/105`, `0.01..0.40 s`):**
  - `curv = 0.08–0.26 dB`; `dn01, dn12 <= 0.0009`; zero flags.

### Discontinuities & non-monotonic behaviour found

- **`slap-bass-1` (`28, 33, 38`, `0.01..0.40 s`):**
  - **`30/40/50` (`CURV>3dB`, `TIMBRE-JUMP`):** Thumb speed crosses the fret-contact threshold (~1.0 m/s) between `v=35` and `v=50`:
    - `E1` (`28`): `-42.4 / -26.1 / -20.2 dB` (`curv = 5.20 dB`, `dn01 = 0.0260`, `dn12 = 0.0166`)
    - `A1` (`33`): `-43.1 / -24.1 / -23.5 dB` (`curv = 9.16 dB`, `dn01 = 0.0272`, `dn12 = 0.0035`)
    - `D2` (`38`): `-43.6 / -23.9 / -23.5 dB` (`curv = 9.69 dB`, `dn01 = 0.0226`, `dn12 = 0.0053`)
  - **`67/77/87` (`NON-MONO`):** The FET compressor + fret damping causes level to dip slightly as velocity rises:
    - `A1` (`33`): `-21.0 / -21.5 / -22.5 dB`
    - `D2` (`38`): `-23.8 / -24.3 / -24.2 dB`
- **Flat / capped velocity ranges observed in register scans (`-seq`, `v25 / v64 / v115`):**
  - `clarinet` `Bb5` (`82`): calibrated to `0.50..0.50` dynamics (`-26.4 / -26.4 / -26.4 dB`).
  - `bassoon` `D4` (`62`): calibrated to `0.50..0.50` dynamics (`-23.5 / -23.5 / -23.5 dB`).
  - `oboe` `Bb3` (`58`): calibrated to `0.50..0.50` dynamics (`-24.3 / -24.3 / -24.3 dB`); `Bb4` (`70`) dips `-28.0 → -29.9 dB` from `v64 → v115`.
  - `muted-trumpet` `G3` (`55`): capped at `0.50` softest dynamics (`-29.0 / -29.0 / -26.7 dB`).
  - `tubular-bells` `C4` (`60`): compresses `v64 → v115` to `+0.5 dB` (`-19.5 → -19.0 dB`).
  - `harmonica` low reeds (`C3..F#3`, `48..54` at `v16..v25`): slow build-up (~1.4 s to full level on `C3` `v25`), starting `-32..-57 c` flat at `0.15..0.55 s` before settling to `+4 c` by `0.6 s`.
