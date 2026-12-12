# Every instrument of pajupilli ranked by how well its start is found

Asked by the owner, 2026-12-09: "could you go through all the instruments in pajupilli and rank
them for transient detection ability". All 128 General MIDI programs and the kit's 61 keys
(27 to 87), 189 in all.

## How it was measured (`trials/rank/`)

- Each program plays two notes of 0.15 s (velocity 90, keys in its usual range, `gen.py`), each kit
  key one stroke, in the hall. The "mud" is a held tutti chord in the hall (C major over C2: the
  string section, two horns, flute, oboe, clarinet, bassoon, double bass, cello, viola, two
  violins), its steady 5.5 s.
- The note is added to the chord at eight places and at levels from 24 dB over the chord down to
  60 dB under it in steps of 4 dB. The level is the note's loudest 50 ms against the chord's
  average.
- The detector (`rank2.py`): the power in third-octave bands (a 10.7 ms window from 500 Hz up, an
  85 ms window below), each band's rise in dB over 5 ms (40 ms below 500 Hz) divided by that band's
  usual motion in the chord alone; rises over three such units are squared and summed over the
  bands. A start is found where this passes 1.2 times the most the chord alone ever reaches.
- **Found down to**: the lowest level at which at least 7 of the 8 places are found, both notes
  averaged. **Detected after the start**: the first crossing against the start in the note's own
  render (5 % of its peak), a click's 2 ms taken off. **Spread**: over the places.

## What it does and does not say

- It is the ability to be found *as a start under a held harmony*, by a plain band detector, not
  by the event models of `Mathematician.md`. Narrow channels and phase would find more.
- Many of the pitched notes are chord tones of the held chord (48, 55, 60, 67, 72), as music's
  notes mostly are: a pure tone entering where the harmony already has one is masked. That is
  why the celesta, the marimba, the tubular bells and the pizzicato come out low here though their
  starts are sharp in themselves (`Mathematician.md`, section K: under a millisecond). The
  ranking is honest about the mud and unkind to those four.
- Equal loudest-50-ms levels: a click holds far less energy than a held note at the same figure.
- A negative delay (oboe, trumpet, the saxes): the reed's or the lips' first noise is found
  before the tone reaches 5 % of its peak.
- One loudness, one room, one chord, two keys. The order's broad shape, not its single steps.

## The ranking

| rank | instrument | | found down to | detected after the start | spread |
|---|---|---|---|---|---|
| 1 | drum key 51: Ride Cymbal 1 | kit | -28 dB | 2.0 ms | 0.0 ms |
| 2 | drum key 53: Ride Bell | kit | -28 dB | 2.0 ms | 0.0 ms |
| 3 | drum key 80: Mute Triangle | kit | -28 dB | 3.0 ms | 0.5 ms |
| 4 | drum key 54: Tambourine | kit | -28 dB | 5.0 ms | 0.0 ms |
| 5 | drum key 59: Ride Cymbal 2 | kit | -20 dB | 1.0 ms | 0.5 ms |
| 6 | Tinkle Bell | program 112 | -20 dB | 1.2 ms | 0.5 ms |
| 7 | drum key 39: Hand Clap | kit | -20 dB | 2.0 ms | 0.5 ms |
| 8 | drum key 81: Open Triangle | kit | -20 dB | 2.0 ms | 0.0 ms |
| 9 | drum key 42: Closed Hi-Hat | kit | -20 dB | 3.0 ms | 0.5 ms |
| 10 | drum key 82: Shaker | kit | -20 dB | 3.0 ms | 0.5 ms |
| 11 | Melodic Tom | program 117 | -18 dB | 1.0 ms | 0.5 ms |
| 12 | drum key 28: Slap | kit | -16 dB | 1.0 ms | 0.4 ms |
| 13 | drum key 49: Crash Cymbal 1 | kit | -16 dB | 2.0 ms | 0.0 ms |
| 14 | drum key 52: Chinese Cymbal | kit | -16 dB | 2.0 ms | 0.0 ms |
| 15 | drum key 77: Low Wood Block | kit | -16 dB | 2.0 ms | 0.4 ms |
| 16 | drum key 55: Splash Cymbal | kit | -16 dB | 2.5 ms | 0.5 ms |
| 17 | drum key 46: Open Hi-Hat | kit | -16 dB | 3.0 ms | 0.5 ms |
| 18 | drum key 57: Crash Cymbal 2 | kit | -16 dB | 3.0 ms | 0.5 ms |
| 19 | drum key 83: Jingle Bell | kit | -16 dB | 3.0 ms | 0.0 ms |
| 20 | drum key 44: Pedal Hi-Hat | kit | -16 dB | 8.0 ms | 0.5 ms |
| 21 | Gunshot | program 127 | -14 dB | 2.0 ms | 0.0 ms |
| 22 | Harpsichord | program 6 | -14 dB | 6.2 ms | 0.2 ms |
| 23 | drum key 76: Hi Wood Block | kit | -12 dB | 1.0 ms | 0.4 ms |
| 24 | drum key 34: Metronome Bell | kit | -12 dB | 2.0 ms | 0.5 ms |
| 25 | Steel Guitar | program 25 | -10 dB | 1.8 ms | 0.2 ms |
| 26 | Glockenspiel | program 9 | -10 dB | 2.5 ms | 0.0 ms |
| 27 | drum key 56: Cowbell | kit | -8 dB | 1.0 ms | 0.5 ms |
| 28 | Agogo | program 113 | -8 dB | 1.5 ms | 0.5 ms |
| 29 | Xylophone | program 13 | -8 dB | 2.0 ms | 0.5 ms |
| 30 | drum key 30: Scratch Pull | kit | -8 dB | 2.0 ms | 0.0 ms |
| 31 | drum key 69: Cabasa | kit | -8 dB | 2.0 ms | 0.9 ms |
| 32 | drum key 70: Maracas | kit | -8 dB | 2.0 ms | 0.4 ms |
| 33 | drum key 84: Belltree | kit | -8 dB | 2.0 ms | 0.0 ms |
| 34 | drum key 85: Castanets | kit | -8 dB | 2.0 ms | 0.0 ms |
| 35 | drum key 27: High Q | kit | -8 dB | 3.0 ms | 0.5 ms |
| 36 | drum key 41: Low Floor Tom | kit | -8 dB | 3.5 ms | 0.5 ms |
| 37 | Slap Bass 2 | program 37 | -8 dB | 5.2 ms | 0.2 ms |
| 38 | Shanai | program 111 | -8 dB | 10.5 ms | 0.2 ms |
| 39 | drum key 86: Mute Surdo | kit | -8 dB | 24.5 ms | 2.4 ms |
| 40 | Breath Noise | program 121 | -6 dB | 3.0 ms | 0.2 ms |
| 41 | Synth Bass 1 | program 38 | -6 dB | 34.0 ms | 2.3 ms |
| 42 | drum key 47: Low-Mid Tom | kit | -4 dB | 1.0 ms | 0.5 ms |
| 43 | drum key 48: Hi-Mid Tom | kit | -4 dB | 1.5 ms | 0.5 ms |
| 44 | Ocarina | program 79 | -4 dB | 2.0 ms | 0.2 ms |
| 45 | drum key 32: Square Click | kit | -4 dB | 2.0 ms | 0.5 ms |
| 46 | drum key 75: Claves | kit | -4 dB | 2.0 ms | 0.5 ms |
| 47 | Vibraphone | program 11 | -4 dB | 2.5 ms | 0.5 ms |
| 48 | drum key 37: Side Stick | kit | -4 dB | 3.0 ms | 0.5 ms |
| 49 | drum key 43: High Floor Tom | kit | -4 dB | 3.0 ms | 1.0 ms |
| 50 | Slap Bass 1 | program 36 | -4 dB | 10.5 ms | 5.2 ms |
| 51 | drum key 60: Hi Bongo | kit | -4 dB | 18.0 ms | 1.4 ms |
| 52 | drum key 87: Open Surdo | kit | -4 dB | 22.0 ms | 2.8 ms |
| 53 | Fretless Bass | program 35 | -4 dB | 28.5 ms | 2.1 ms |
| 54 | Piccolo | program 72 | -2 dB | -0.2 ms | 0.5 ms |
| 55 | Recorder | program 74 | -2 dB | 1.5 ms | 0.2 ms |
| 56 | FX 8 (sci-fi) | program 103 | -2 dB | 2.0 ms | 0.2 ms |
| 57 | Muted Guitar | program 28 | -2 dB | 2.5 ms | 0.4 ms |
| 58 | Telephone Ring | program 124 | -2 dB | 2.8 ms | 0.2 ms |
| 59 | Bird Tweet | program 123 | -2 dB | 3.0 ms | 0.2 ms |
| 60 | Timpani | program 47 | -2 dB | 22.0 ms | 2.3 ms |
| 61 | Synth Bass 2 | program 39 | -2 dB | 33.8 ms | 3.5 ms |
| 62 | Music Box | program 10 | +0 dB | 1.0 ms | 0.2 ms |
| 63 | drum key 50: High Tom | kit | +0 dB | 2.0 ms | 0.5 ms |
| 64 | drum key 58: Vibraslap | kit | +0 dB | 3.0 ms | 0.0 ms |
| 65 | Clarinet | program 71 | +0 dB | 4.0 ms | 0.2 ms |
| 66 | Taiko Drum | program 116 | +0 dB | 5.0 ms | 3.3 ms |
| 67 | drum key 61: Low Bongo | kit | +0 dB | 18.0 ms | 1.0 ms |
| 68 | drum key 64: Low Conga | kit | +0 dB | 20.0 ms | 0.9 ms |
| 69 | drum key 33: Metronome Click | kit | +0 dB | 21.0 ms | 0.9 ms |
| 70 | drum key 35: Acoustic Bass Drum | kit | +0 dB | 21.0 ms | 0.5 ms |
| 71 | drum key 36: Bass Drum 1 | kit | +0 dB | 21.0 ms | 0.9 ms |
| 72 | drum key 31: Sticks | kit | +0 dB | 22.0 ms | 1.3 ms |
| 73 | drum key 38: Acoustic Snare | kit | +0 dB | 22.0 ms | 1.3 ms |
| 74 | drum key 40: Electric Snare | kit | +0 dB | 23.0 ms | 1.3 ms |
| 75 | Drawbar Organ | program 16 | +0 dB | 23.8 ms | 1.9 ms |
| 76 | Pick Bass | program 34 | +0 dB | 30.8 ms | 3.9 ms |
| 77 | Synth Drum | program 118 | +2 dB | 3.2 ms | 0.2 ms |
| 78 | Guitar Harmonics | program 31 | +2 dB | 3.5 ms | 0.0 ms |
| 79 | Lead 4 (chiff) | program 83 | +2 dB | 3.5 ms | 0.2 ms |
| 80 | FX 1 (rain) | program 96 | +2 dB | 10.5 ms | 6.7 ms |
| 81 | Seashore | program 122 | +2 dB | 13.8 ms | 4.9 ms |
| 82 | Pad 2 (warm) | program 89 | +2 dB | 18.0 ms | 3.0 ms |
| 83 | FX 4 (atmosphere) | program 99 | +2 dB | 20.0 ms | 1.9 ms |
| 84 | Finger Bass | program 33 | +2 dB | 23.5 ms | 3.3 ms |
| 85 | Rock Organ | program 18 | +2 dB | 24.8 ms | 2.1 ms |
| 86 | Nylon Guitar | program 24 | +2 dB | 24.8 ms | 4.4 ms |
| 87 | Orchestral Harp | program 46 | +2 dB | 29.0 ms | 2.3 ms |
| 88 | Acoustic Bass | program 32 | +2 dB | 40.5 ms | 3.1 ms |
| 89 | Pan Flute | program 75 | +4 dB | -1.5 ms | 0.5 ms |
| 90 | English Horn | program 69 | +4 dB | 1.0 ms | 0.2 ms |
| 91 | drum key 45: Low Tom | kit | +4 dB | 1.0 ms | 0.0 ms |
| 92 | drum key 66: Low Timbale | kit | +4 dB | 1.0 ms | 0.5 ms |
| 93 | Woodblock | program 115 | +4 dB | 2.0 ms | 0.2 ms |
| 94 | Clean Guitar | program 27 | +4 dB | 2.5 ms | 0.2 ms |
| 95 | Kalimba | program 108 | +4 dB | 2.5 ms | 0.2 ms |
| 96 | drum key 62: Mute Hi Conga | kit | +4 dB | 3.0 ms | 0.0 ms |
| 97 | Honky-tonk Piano | program 3 | +4 dB | 5.5 ms | 0.5 ms |
| 98 | Applause | program 126 | +4 dB | 5.8 ms | 2.2 ms |
| 99 | Harmonica | program 22 | +4 dB | 6.0 ms | 0.2 ms |
| 100 | Percussive Organ | program 17 | +4 dB | 13.8 ms | 1.0 ms |
| 101 | Acoustic Grand Piano | program 0 | +4 dB | 19.2 ms | 1.8 ms |
| 102 | Pad 6 (metallic) | program 93 | +4 dB | 19.8 ms | 1.3 ms |
| 103 | Bright Acoustic Piano | program 1 | +4 dB | 20.5 ms | 5.8 ms |
| 104 | drum key 29: Scratch Push | kit | +4 dB | 21.0 ms | 0.9 ms |
| 105 | drum key 71: Short Whistle | kit | +4 dB | 22.5 ms | 19.5 ms |
| 106 | Electric Piano 1 | program 4 | +4 dB | 24.5 ms | 3.6 ms |
| 107 | Jazz Guitar | program 26 | +4 dB | 24.5 ms | 2.1 ms |
| 108 | FX 3 (crystal) | program 98 | +4 dB | 24.8 ms | 1.8 ms |
| 109 | Tenor Sax | program 66 | +6 dB | -4.5 ms | 0.2 ms |
| 110 | Guitar Fret Noise | program 120 | +6 dB | -2.0 ms | 0.2 ms |
| 111 | Dulcimer | program 15 | +6 dB | 1.5 ms | 0.5 ms |
| 112 | Soprano Sax | program 64 | +6 dB | 4.0 ms | 2.2 ms |
| 113 | Shamisen | program 106 | +6 dB | 4.0 ms | 0.2 ms |
| 114 | Electric Grand Piano | program 2 | +6 dB | 11.8 ms | 0.9 ms |
| 115 | Helicopter | program 125 | +6 dB | 14.0 ms | 1.3 ms |
| 116 | Electric Piano 2 | program 5 | +6 dB | 14.2 ms | 0.9 ms |
| 117 | FX 5 (brightness) | program 100 | +6 dB | 15.8 ms | 1.2 ms |
| 118 | Accordion | program 21 | +6 dB | 26.0 ms | 0.5 ms |
| 119 | Pad 3 (polysynth) | program 90 | +6 dB | 27.2 ms | 1.6 ms |
| 120 | Synth Brass 1 | program 62 | +6 dB | 29.2 ms | 2.2 ms |
| 121 | Contrabass | program 43 | +6 dB | 35.0 ms | 4.0 ms |
| 122 | Synth Voice | program 54 | +6 dB | 35.8 ms | 2.3 ms |
| 123 | Oboe | program 68 | +8 dB | -7.5 ms | 0.5 ms |
| 124 | Whistle | program 78 | +8 dB | -3.0 ms | 0.5 ms |
| 125 | Shakuhachi | program 77 | +8 dB | -1.2 ms | 17.4 ms |
| 126 | Voice Oohs | program 53 | +8 dB | 1.0 ms | 0.2 ms |
| 127 | Distortion Guitar | program 30 | +8 dB | 2.0 ms | 0.5 ms |
| 128 | drum key 67: High Agogo | kit | +8 dB | 2.0 ms | 0.0 ms |
| 129 | drum key 68: Low Agogo | kit | +8 dB | 2.0 ms | 0.4 ms |
| 130 | Celesta | program 8 | +8 dB | 2.8 ms | 0.5 ms |
| 131 | drum key 65: High Timbale | kit | +8 dB | 3.0 ms | 0.5 ms |
| 132 | Steel Drums | program 114 | +8 dB | 3.5 ms | 0.2 ms |
| 133 | Banjo | program 105 | +8 dB | 4.0 ms | 0.2 ms |
| 134 | Clavi | program 7 | +8 dB | 4.5 ms | 3.1 ms |
| 135 | Marimba | program 12 | +8 dB | 11.2 ms | 3.7 ms |
| 136 | Baritone Sax | program 67 | +8 dB | 17.8 ms | 9.2 ms |
| 137 | drum key 63: Open Hi Conga | kit | +8 dB | 18.5 ms | 2.3 ms |
| 138 | drum key 74: Long Guiro | kit | +8 dB | 23.0 ms | 7.6 ms |
| 139 | Cello | program 42 | +8 dB | 36.5 ms | 5.6 ms |
| 140 | Tuba | program 58 | +8 dB | 40.0 ms | 4.7 ms |
| 141 | Alto Sax | program 65 | +10 dB | -7.8 ms | 0.5 ms |
| 142 | Blown Bottle | program 76 | +10 dB | -6.0 ms | 0.7 ms |
| 143 | Tubular Bells | program 14 | +10 dB | 0.8 ms | 0.5 ms |
| 144 | Muted Trumpet | program 59 | +10 dB | 3.0 ms | 0.5 ms |
| 145 | Overdriven Guitar | program 29 | +10 dB | 3.5 ms | 0.5 ms |
| 146 | Koto | program 107 | +10 dB | 4.2 ms | 0.2 ms |
| 147 | Lead 8 (bass + lead) | program 87 | +10 dB | 5.0 ms | 0.5 ms |
| 148 | Lead 2 (sawtooth) | program 81 | +10 dB | 6.5 ms | 0.7 ms |
| 149 | Lead 7 (fifths) | program 86 | +10 dB | 10.0 ms | 4.7 ms |
| 150 | Pad 4 (choir) | program 91 | +10 dB | 13.8 ms | 1.9 ms |
| 151 | Trombone | program 57 | +10 dB | 18.5 ms | 3.7 ms |
| 152 | Pizzicato Strings | program 45 | +12 dB | -1.0 ms | 0.2 ms |
| 153 | Pad 1 (new age) | program 88 | +12 dB | 2.5 ms | 0.5 ms |
| 154 | Bassoon | program 70 | +12 dB | 3.5 ms | 0.5 ms |
| 155 | Sitar | program 104 | +12 dB | 4.0 ms | 0.2 ms |
| 156 | drum key 73: Short Guiro | kit | +12 dB | 5.5 ms | 7.5 ms |
| 157 | Lead 1 (square) | program 80 | +12 dB | 6.2 ms | 3.6 ms |
| 158 | FX 6 (goblins) | program 101 | +12 dB | 12.5 ms | 1.1 ms |
| 159 | Synth Strings 1 | program 50 | +12 dB | 14.8 ms | 1.6 ms |
| 160 | Lead 6 (voice) | program 85 | +12 dB | 16.0 ms | 0.2 ms |
| 161 | Pad 8 (sweep) | program 95 | +12 dB | 17.0 ms | 2.5 ms |
| 162 | drum key 78: Mute Cuica | kit | +12 dB | 19.5 ms | 1.8 ms |
| 163 | Brass Section | program 61 | +12 dB | 22.0 ms | 7.8 ms |
| 164 | French Horn | program 60 | +12 dB | 23.0 ms | 11.7 ms |
| 165 | String Ensemble 2 | program 49 | +12 dB | 25.8 ms | 5.4 ms |
| 166 | Pad 5 (bowed) | program 92 | +12 dB | 26.2 ms | 4.1 ms |
| 167 | Synth Brass 2 | program 63 | +12 dB | 28.5 ms | 2.1 ms |
| 168 | FX 7 (echoes) | program 102 | +12 dB | 28.8 ms | 2.7 ms |
| 169 | Church Organ | program 19 | +12 dB | 38.0 ms | 15.1 ms |
| 170 | Violin | program 40 | +14 dB | 3.0 ms | 0.5 ms |
| 171 | Flute | program 73 | +14 dB | 17.2 ms | 0.7 ms |
| 172 | Pad 7 (halo) | program 94 | +14 dB | 19.2 ms | 2.7 ms |
| 173 | Tango Accordion | program 23 | +14 dB | 24.2 ms | 7.1 ms |
| 174 | Synth Strings 2 | program 51 | +14 dB | 29.0 ms | 3.1 ms |
| 175 | Orchestra Hit | program 55 | +14 dB | 29.2 ms | 17.4 ms |
| 176 | Reed Organ | program 20 | +14 dB | 30.5 ms | 2.6 ms |
| 177 | drum key 72: Long Whistle | kit | +16 dB | 1.0 ms | 0.4 ms |
| 178 | Lead 5 (charang) | program 84 | +16 dB | 6.5 ms | 3.7 ms |
| 179 | String Ensemble 1 | program 48 | +16 dB | 13.5 ms | 18.5 ms |
| 180 | Tremolo Strings | program 44 | +16 dB | 22.5 ms | 8.2 ms |
| 181 | Lead 3 (calliope) | program 82 | +16 dB | 25.0 ms | 2.5 ms |
| 182 | drum key 79: Open Cuica | kit | +16 dB | 25.5 ms | 1.8 ms |
| 183 | Choir Aahs | program 52 | +16 dB | 38.8 ms | 4.9 ms |
| 184 | Bagpipe | program 109 | +16 dB | 43.5 ms | 6.0 ms |
| 185 | Fiddle | program 110 | +18 dB | 2.5 ms | 0.5 ms |
| 186 | Viola | program 41 | +18 dB | 4.0 ms | 0.7 ms |
| 187 | Trumpet | program 56 | +20 dB | -11.0 ms | 4.2 ms |
| 188 | FX 2 (soundtrack) | program 97 | +22 dB | 0.0 ms | 0.0 ms |
| 189 | Reverse Cymbal | program 119 | not at +24 dB | 20.0 ms |  |
