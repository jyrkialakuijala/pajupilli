// The page's music: a song (parts of notes in ticks of 1/480 quarter) read from a MIDI file or from scores/pieces.json, its continuo player's
// chords made up from the bass and the parts over it, and all of it written as the MIDI file the engine plays. No page and no sound in here.
// A song: { title, by, tempo: [[quarter, quarters a minute]], meters: [[quarter, beats, unit]], parts: [{ name, instrument, notes: [{ on, length, key, velocity? }] }] }
const TICKS = 480;
// key: what the page calls it; plays: pajupilli's instrument; program and takes: the General MIDI program it is written with (from 0) and the
// instrument that program has by itself, replaced by `plays`; low, high: its compass; work: processor seconds a second of sound, about, to share
// the players out among the workers.
const INSTRUMENTS = [
  { key: "flute", name: "Baroque flute", plays: "baroque-flute", program: 73, takes: "flute", low: 62, high: 93, work: 0.2, colour: "#f6f0de" },
  { key: "recorder", name: "Recorder", plays: "recorder", program: 74, takes: "recorder", low: 41, high: 98, work: 0.35, colour: "#f3e08c" },
  { key: "oboe", name: "Baroque oboe", plays: "baroque-oboe", program: 68, takes: "oboe", low: 60, high: 86, work: 0.25, colour: "#ea9a72" },
  { key: "caccia", name: "Oboe da caccia", plays: "english-horn", program: 69, takes: "english-horn", low: 52, high: 81, work: 0.35, colour: "#cf7443" },
  { key: "clarinet", name: "Classical clarinet", plays: "classical-clarinet", program: 71, takes: "clarinet", low: 50, high: 91, work: 0.35, colour: "#cda6d6" },
  { key: "bassoon", name: "Bassoon", plays: "bassoon", program: 70, takes: "bassoon", low: 34, high: 72, work: 0.4, colour: "#b98a5c" },
  { key: "trumpet", name: "Trumpet", plays: "trumpet", program: 56, takes: "trumpet", low: 52, high: 86, work: 0.5, colour: "#f2ac2e" },
  { key: "horn", name: "Horn", plays: "horn", program: 60, takes: "horn", low: 41, high: 79, work: 0.5, colour: "#d9a02a" },
  { key: "violin", name: "Violin", plays: "violin", program: 40, takes: "violin", low: 55, high: 100, work: 0.6, colour: "#a3cdea" },
  { key: "viola", name: "Viola", plays: "viola", program: 41, takes: "viola", low: 48, high: 91, work: 0.6, colour: "#74a6dc" },
  { key: "cello", name: "Cello", plays: "cello", program: 42, takes: "cello", low: 36, high: 81, work: 0.6, colour: "#5a86d6" },
  { key: "violone", name: "Violone", plays: "contrabass", program: 43, takes: "contrabass", low: 28, high: 67, work: 0.6, colour: "#8a80d2" },
  { key: "harpsichord", name: "Harpsichord", plays: "harpsichord-8", program: 6, takes: "harpsichord", low: 29, high: 89, work: 1, colour: "#e4573f" },
  { key: "coupled", name: "Harpsichord, coupled", plays: "harpsichord", program: 6, takes: "harpsichord", low: 29, high: 89, work: 2.2, colour: "#e4573f" },
  { key: "organ", name: "Box organ", plays: "gedackt-8", program: 19, takes: "organ-plan", low: 36, high: 89, work: 0.2, colour: "#84c49a" },
  // The singers: one instrument, whose words are the notes' own (word: a syllable, "-" after it when the word goes on; none: the last one is held).
  { key: "soprano", name: "Soprano", plays: "voice-lead", program: 85, takes: "voice-lead", low: 57, high: 84, work: 1.1, colour: "#f2b8c6", voice: "soprano" },
  { key: "mezzo", name: "Mezzo-soprano", plays: "voice-lead", program: 85, takes: "voice-lead", low: 53, high: 81, work: 1.1, colour: "#e58fa8", voice: "mezzo" },
  { key: "alto", name: "High tenor (countertenor)", plays: "voice-lead", program: 85, takes: "voice-lead", low: 50, high: 77, work: 1.1, colour: "#d9a7e0", voice: "countertenor" },
  { key: "tenor", name: "Tenor", plays: "voice-lead", program: 85, takes: "voice-lead", low: 41, high: 71, work: 1.1, colour: "#c9c46a", voice: "tenor" },
  { key: "bass", name: "Bass voice", plays: "voice-lead", program: 85, takes: "voice-lead", low: 36, high: 66, work: 1.1, colour: "#c98a6a", voice: "bass" },
];
const KNOBS = { PJ_SINGER_STYLE: "baroque", PJ_SINGER_SHIFT: "0" };  // (the engine's, for them: their manner, and every note at its written pitch)
const instrument = key => INSTRUMENTS.find(i => i.key === key);

// --- The continuo player.
// The bass line is played as it stands. Over it, at each beat, the chord that fits best what the other parts sound there, in three voices of the
// right hand that move as little as they can. Nobody has written figures into these files: it is a guess at them, as a player without figures makes.
const CHORDS = [["major", [0, 4, 7], 0.1], ["minor", [0, 3, 7], 0.1], ["dominant seventh", [0, 4, 7, 10], 0], ["diminished", [0, 3, 6], -0.05], ["minor seventh", [0, 3, 7, 10], -0.12],
  ["half-diminished", [0, 3, 6, 10], -0.1], ["diminished seventh", [0, 3, 6, 9], -0.1], ["major seventh", [0, 4, 7, 11], -0.2]];
function beatsOf(song, end) {  // (every beat's start and length, and whether it begins a bar, in ticks)
  const out = [], meters = song.meters.length && song.meters[0][0] === 0 ? song.meters : [[0, 4, 4], ...song.meters];
  meters.forEach(([from, count, unit], k) => {
    const until = k + 1 < meters.length ? meters[k + 1][0] * TICKS : end, one = TICKS * 4 / unit, compound = count % 3 === 0 && count > 3 && unit >= 8, step = count === 3 && unit === 8 ? 3 * one : compound ? 3 * one : unit === 2 ? one / 2 : one, bar = one * count;
    for (let at = from * TICKS; at < until; at += step) out.push({ at, length: Math.min(step, until - at), strong: (at - from * TICKS) % bar === 0 });
  });
  return out;
}
// Suspensions: a note held over a beat, against which another part strikes a second, a seventh or a ninth, and which then falls by a step. Each: the part, the held note
// and the next (their places in the part), the ticks of the clash and of the resolution, the resolution's key, who strikes.
function suspensions(song) {
  const parts = song.parts, end = parts.flatMap(p => p.notes).reduce((a, n) => Math.max(a, n.on + n.length), 0), beats = beatsOf(song, end).map(b => b.at), out = [], struck = new Map();
  parts.forEach((p, part) => p.notes.forEach((n, note) => { if (!p.continuo) struck.set(n.on, [...(struck.get(n.on) || []), { part, note, key: n.key }]); }));
  parts.forEach((p, part) => { if (p.continuo || instrument(p.instrument).plays.startsWith("harpsichord")) return; let b = 0; p.notes.forEach((n, i) => {
    while (b < beats.length && beats[b] <= n.on + 59) ++b; const next = p.notes[i + 1]; if (!next || Math.abs(next.on - n.on - n.length) > 30 || n.key - next.key < 1 || n.key - next.key > 2) return;
    for (let k = b; k < beats.length && beats[k] < next.on - 59; ++k) { const by = (struck.get(beats[k]) || []).filter(m => m.part !== part && [1, 2, 10, 11].includes((n.key - m.key + 120) % 12)); if (by.length) { out.push({ part, note: i, on: n.on, clash: beats[k], resolve: next.on, to: next.key, by }); break; } } }); });
  return out;
}
function realise(song, bass) {
  const ends = song.parts.flatMap(p => p.notes.map(n => n.on + n.length)), beats = beatsOf(song, ends.reduce((a, b) => Math.max(a, b), 0)), parts = song.parts.filter(p => p !== bass);
  const heard = beats.map(() => new Float64Array(12)), low = beats.map(() => ({ key: -1, on: Infinity, again: false }));
  const spread = (notes, weigh, isBass) => { let from = 0;
    for (const n of notes) { while (from + 1 < beats.length && beats[from].at + beats[from].length <= n.on) ++from;
      for (let b = from; b < beats.length && beats[b].at < n.on + n.length; ++b) {
        const w = Math.min(n.on + n.length, beats[b].at + beats[b].length) - Math.max(n.on, beats[b].at); if (w <= 0) continue;
        // (a note there when the beat begins is the chord's sooner than one that passes after it)
        const there = n.on <= beats[b].at + 1; heard[b][n.key % 12] += weigh * (w / beats[b].length) * (there ? 1.6 : 0.7);
        if (isBass && w > 0.2 * beats[b].length && n.on - beats[b].at < 0.34 * beats[b].length && Math.max(n.on, beats[b].at) < low[b].on) low[b] = { key: n.key, on: Math.max(n.on, beats[b].at), again: n.on >= beats[b].at };
      } } };
  for (const p of parts) spread(p.notes, 1, false);
  spread(bass.notes, 1.2, true);
  // The key round a beat: what sounds there, fading over 8 beats to both sides (leaky sums).
  const keep = 1 - 1 / 8, near = beats.map(() => new Float64Array(12)), run = new Float64Array(12);
  for (const order of [beats.map((_, b) => b), beats.map((_, b) => beats.length - 1 - b)]) { run.fill(0); for (const b of order) for (let c = 0; c < 12; ++c) near[b][c] += run[c] = run[c] * keep + heard[b][c]; }
  const out = [], limit = 74; let was = null, voices = null, last = -1;
  beats.forEach((beat, b) => {
    const bassKey = low[b].key; if (bassKey < 0) { was = null; return; }
    const total = heard[b].reduce((x, y) => x + y, 0) || 1, around = Math.max(...near[b]) || 1; let best = null;
    for (let root = 0; root < 12; ++root) for (const [kind, steps, liking] of CHORDS) {
      const tones = steps.map(s => (root + s) % 12); if (!tones.includes(bassKey % 12)) continue;
      let score = liking; for (let c = 0; c < 12; ++c) score += (tones.includes(c) ? 1 : -0.8) * heard[b][c] / total;
      for (const c of tones) score += (0.22 * Math.min(1, 1.6 * near[b][c] / around) - (heard[b][c] > 0 ? 0 : 0.18)) * 3 / tones.length;
      if (tones[0] === bassKey % 12) score += 0.08; if (steps.length > 3 && !heard[b][tones[3]]) score -= 0.5;
      if (was && was.root === root && was.kind === kind) score += 0.1;
      if (!best || score > best.score) best = { score, root, kind, tones, steps };
    }
    const same = was && was.root === best.root && was.kind === best.kind;
    if (same && !beat.strong && last >= 0) { was = best; return; }  // (held on)
    // The right hand: every tone of the chord but the bass's own where it is the third (a doubled leading note) or a seventh chord has enough.
    const place = best.tones.indexOf(bassKey % 12), wanted = best.tones.filter((_, k) => !(k === place && (k === 1 || k === 3 || best.tones.length > 3)));
    const from = Math.max(53, Math.min(bassKey + 3, 62)); let hand = null, least = Infinity;
    for (let a = from; a <= limit; ++a) if (wanted.includes(a % 12)) for (let c = a + 2; c <= Math.min(limit, a + 9); ++c) if (wanted.includes(c % 12)) for (let d = c + 1; d <= Math.min(limit, a + 12); ++d) if (wanted.includes(d % 12)) {
      const h = [a, c, d]; if (new Set(h.map(x => x % 12)).size < Math.min(3, wanted.length)) continue;
      let cost = 0.25 * Math.abs(c - 64);
      if (voices) h.forEach((x, k) => { cost += Math.abs(x - voices.hand[k]); const now = (x - bassKey) % 12, then = (voices.hand[k] - voices.bass) % 12; if (now === then && (now === 0 || now === 7) && x !== voices.hand[k]) cost += 7; });  // (no fifths or octaves in parallel with the bass)
      if (cost < least) least = cost, hand = h;
    }
    was = best; if (!hand) return;
    voices = { hand, bass: bassKey }; last = b; out.push({ at: beat.at, beat: b, hand, root: best.root, kind: best.kind });
  });
  // Each chord lasts to the next one, or to where the bass stops.
  const notes = [];
  out.forEach((c, k) => { let b = c.beat; const next = k + 1 < out.length ? out[k + 1].beat : beats.length; while (b + 1 < next && low[b + 1].key >= 0) ++b;
    const length = Math.round((beats[b].at + beats[b].length - c.at) * 0.94); for (const key of c.hand) notes.push({ on: c.at, length, key, velocity: beats[c.beat].strong ? 62 : 54 }); });
  // The player hears a suspension and does not give its resolution away: that tone waits until the resolution, or is left out where little of the chord is left then.
  const waits = song.suspensions || suspensions(song);
  for (const n of notes) for (const s of waits) if (n.key % 12 === s.to % 12 && n.on < s.resolve - 20 && n.on + n.length > s.clash + 20) {
    if (n.on < s.clash - 20) n.length = s.clash - n.on; else { const left = n.on + n.length - s.resolve; n.on = s.resolve; n.length = left >= TICKS / 2 ? left : 0; n.velocity -= 10; } }
  // Nor does the player hold a tone against another's long note a semitone away (Purcell's suspensions and false relations): it is let go there, or not played where little of it is left.
  const long = parts.flatMap(p => p.notes).filter(n => n.length >= TICKS).sort((a, b) => a.on - b.on); let first = 0; const most = long.reduce((a, n) => Math.max(a, n.length), 0);
  for (const n of notes) { while (first < long.length && long[first].on < n.on - most) ++first;
    for (let i = first; i < long.length && long[i].on < n.on + n.length; ++i) { const o = long[i], d = Math.abs(o.key - n.key) % 12; if (d !== 1 && d !== 11 || Math.min(o.on + o.length, n.on + n.length) - Math.max(o.on, n.on) < TICKS / 2) continue; const left = o.on - n.on; n.length = left >= TICKS / 2 ? left : 0; if (!n.length) break; } }
  return { chords: out, notes: notes.filter(n => n.length > 0).concat(bass.notes.map(n => ({ ...n, velocity: n.velocity || 74 }))).sort((a, b) => a.on - b.on || a.key - b.key) };
}
// The continuo player goes with the band (players.js, befriend(): [tick, louder by, how long] for each bar).
function supported(notes, support) {
  if (!support) return notes; let k = 0;
  return notes.map(n => { while (k + 1 < support.length && support[k + 1][0] <= n.on) ++k; return { ...n, length: Math.max(1, Math.round(n.length * Math.min(1.05, support[k][2]))), velocity: Math.max(30, Math.min(118, Math.round(n.velocity + support[k][1]))) }; });
}
// The song with its continuo player in it: keyboard is "harpsichord", "organ" or "none".
function withContinuo(song, bassName, keyboard, chords = true) {
  const bass = song.parts.find(p => p.name === bassName); if (keyboard === "none" || !bass) return { ...song, parts: song.parts.filter(p => !p.reads) };
  return { ...song, parts: [...song.parts.filter(p => !p.reads), { name: "Continuo", instrument: keyboard, continuo: true, notes: chords ? supported(realise(song, bass).notes, song.support) : bass.notes }] };
}

// --- MIDI files.
const channelOf = k => k < 9 ? k : k + 1;  // (the tenth is the drums')
const MOST = 15;
// How each note is bowed, where the players have agreed on it (n.bow: one of BOWS, n.depth: how much of it, 1/8 .. 1, n.energy: -1 .. 1), as the controllers 85 and 83 the bow player reads (from the 16th stroke on always whole).
const BOWS = ["own", "grand detache, growing", "detache lance, ringing", "martele, thrown", "brushed, lifted", "flautando, whispered", "detache, fading", "marcato, pressing", "tenuto, still", "portato, leading", "portato, pulsed", "bariolage, leading", "bariolage, rocking", "hooked, leading", "hooked, answering", "slurred staccato, pricked", "measured tremolo, leaning", "measured tremolo, driven"];  // (a technique and its expression: the owner, 2027-01-01)
function bowing(notes) {
  const out = [], was = { 85: 0, 83: 64 }; if (!notes.some(n => n.bow || n.energy)) return out;
  for (const n of notes) for (const [number, v] of [[85, BOWS.indexOf(n.bow) > 15 ? 16 * (BOWS.indexOf(n.bow) - 15) : BOWS.indexOf(n.bow) > 0 ? BOWS.indexOf(n.bow) + 16 * Math.max(0, Math.min(7, Math.round(8 * (n.depth ?? 1)) - 1)) : 0], [83, 64 + Math.round(63 * Math.max(-1, Math.min(1, n.energy || 0)))]]) if (was[number] !== v) out.push([n.on, number, was[number] = v]);
  return out;
}
function writeMidi(song, speed = 1) {
  const bytes = [], text = t => [...new TextEncoder().encode(t)].slice(0, 120), length = v => { const o = [v & 127]; while (v >>= 7) o.unshift(v & 127 | 128); return o; };
  const track = events => { const o = []; let at = 0; events.sort((a, b) => a[0] - b[0] || a[1] - b[1]); for (const [t, , ...e] of events) o.push(...length(t - at), ...e), at = t; o.push(0, 255, 47, 0); bytes.push(77, 84, 114, 107, o.length >>> 24, o.length >> 16 & 255, o.length >> 8 & 255, o.length & 255); for (const b of o) bytes.push(b); };
  const parts = song.parts.slice(0, MOST); bytes.push(77, 84, 104, 100, 0, 0, 0, 6, 0, 1, 0, parts.length + 1, TICKS >> 8, TICKS & 255);
  const title = text(song.title || "Song"), by = text(song.by || "");
  track([[0, 0, 255, 3, title.length, ...title], [0, 0, 255, 1, by.length, ...by],
    ...song.tempo.map(([q, v]) => { const u = Math.min(0xffffff, Math.round(6e7 / (v * speed))); return [Math.round(q * TICKS), 1, 255, 81, 3, u >> 16, u >> 8 & 255, u & 255]; }),
    ...song.meters.map(([q, n, unit]) => [Math.round(q * TICKS), 0, 255, 88, 4, n, Math.round(Math.log2(unit)), 24, 8])]);
  parts.forEach((p, k) => { const c = channelOf(k), name = text(p.name), { voice } = instrument(p.instrument), who = voice ? text("pajupilli voice: " + voice) : [], wordless = !p.notes.some(n => n.word); let end = -1e9;
    const lyrics = !voice ? [] : p.notes.flatMap(n => { const w = wordless ? n.on - end > TICKS / 4 ? "ah" : "" : n.word; end = n.on + n.length; if (!w) return []; const b = text(w); return [[n.on, 4.5, 255, 5, b.length, ...b]]; });
    track([[0, 0, 255, 3, name.length, ...name], ...(voice ? [[0, 0, 255, 1, who.length, ...who]] : []), ...lyrics, [0, 1, 0xc0 | c, instrument(p.instrument).program], [0, 2, 0xb0 | c, 7, 100], ...(p.swell || []).map(([at, v]) => [at, 3, 0xb0 | c, 7, v]),
      ...bowing(p.notes).map(([at, number, v]) => [at, 3, 0xb0 | c, number, v]),  // (how the strings bow it)
      ...p.notes.flatMap(n => [[n.on, 5, 0x90 | c, n.key, n.velocity || 80], [n.on + n.length, 4, 0x80 | c, n.key, 0]])]); });
  return new Uint8Array(bytes);
}
// What replaces what, for a worker that plays the parts of these instruments: theirs first, where two take the same place.
function rules(keys = []) { const out = new Map(); for (const i of [...keys.map(instrument), ...INSTRUMENTS]) if (!out.has(i.takes)) out.set(i.takes, i.plays); return [...out].filter(([a, b]) => a !== b).map(([a, b]) => a + "=" + b).join(","); }

function guess(program, notes, name, sung, voice) {  // (the instrument of a part of somebody's file; sung: it has words)
  const keys = notes.map(n => n.key).sort((a, b) => a - b), middle = keys[keys.length >> 1], said = name.toLowerCase();
  const known = INSTRUMENTS.find(i => i.voice && i.voice === voice); if (known) return known.key;
  if (sung) return (["soprano", "mezzo", "alto", "tenor", "bass"].find(v => said.includes(v)) || (middle >= 67 ? "soprano" : middle >= 61 ? "alto" : middle >= 55 ? "tenor" : "bass"));
  const byName = [["recorder|blockfl|flauto dolce|flûte à bec", "recorder"], ["caccia|d'amore|english|corno inglese", "caccia"], ["ob[oó]e|hautbois", "oboe"], ["flute|flauto|flöte|traver", "flute"], ["fagott|bassoon|basson", "bassoon"], ["clarin?et|chalumeau", "clarinet"],
    ["tromba|trumpet|clarino|trompet", "trumpet"], ["corno|horn", "horn"], ["cembal|harpsi|clavecin", "harpsichord"], ["organ|orgel", "organ"], ["violone|contrab|double ?bass", "violone"], ["cello|gamba", "cello"], ["viola", "viola"], ["violin", "violin"]].find(([w]) => new RegExp(w).test(said));
  if (byName) return byName[1];
  const byProgram = { 68: "oboe", 69: "caccia", 70: "bassoon", 71: "clarinet", 72: "recorder", 73: "flute", 74: "recorder", 40: "violin", 41: "viola", 42: "cello", 43: "violone", 56: "trumpet", 60: "horn" }[program];
  if (byProgram) return byProgram;
  if (program < 8) return "harpsichord"; if (program > 15 && program < 24) return "organ";
  const wind = program >= 52 && program < 80; return middle >= 67 ? wind ? "oboe" : "violin" : middle >= 58 ? wind ? "caccia" : "viola" : middle >= 43 ? wind ? "bassoon" : "cello" : "violone";
}
function readMidi(buffer, title) {
  const d = new Uint8Array(buffer), word = i => d[i] * 16777216 + (d[i + 1] << 16) + (d[i + 2] << 8) + d[i + 3], is = (i, t) => [...t].every((c, k) => d[i + k] === c.charCodeAt(0));
  let i = 0; if (is(0, "RIFF")) i = 20; if (!is(i, "MThd")) throw new Error("this is not a MIDI file");
  const tracks = d[i + 10] << 8 | d[i + 11], division = d[i + 12] << 8 | d[i + 13]; if (division & 0x8000 || !division) throw new Error("its time is in film frames, not in beats");
  const tick = t => Math.round(t * TICKS / division), found = new Map(), tempo = [], meters = [], program = new Int16Array(16).fill(-1); i += 8 + word(i + 4); let drums = 0;
  for (let tr = 0; tr < tracks && i + 8 <= d.length; ++tr) {
    if (!is(i, "MTrk")) { i += 8 + word(i + 4); --tr; continue; }
    let j = i + 8, status = 0, t = 0, name = "", voice = ""; const words = new Map(); const end = Math.min(d.length, j + word(i + 4)), down = new Map(); i = end;
    const number = () => { let v = 0, b; do { b = d[j++]; v = v << 7 | b & 127; } while (b > 127 && j < end); return v; };
    while (j < end) { t += number(); if (d[j] > 127) status = d[j++];
      if (status === 255) { const kind = d[j++], n = number(), at = j; j += n; if (kind === 3 && !name) name = new TextDecoder("latin1").decode(d.subarray(at, j)).trim(); if (kind === 1) voice ||= (new TextDecoder().decode(d.subarray(at, j)).match(/^pajupilli voice: *([a-z]+)/) || [])[1] || ""; if (kind === 5) { const w = new TextDecoder().decode(d.subarray(at, j)).trim(); if (/\p{L}/u.test(w)) words.set(tick(t), w); } if (kind === 81 && n === 3) tempo.push([t / division, 6e7 / (d[at] << 16 | d[at + 1] << 8 | d[at + 2])]); if (kind === 88) meters.push([t / division, d[at], 1 << d[at + 1]]); continue; }
      if (status >= 240) { j += number(); continue; }
      const c = status & 15, kind = status & 240, a = d[j++], b = kind === 192 || kind === 208 ? 0 : d[j++]; if (kind === 192) program[c] = a; if (kind !== 128 && kind !== 144) continue;
      if (c === 9) { drums += kind === 144 && b > 0; continue; }
      const id = tr * 16 + c, k = c * 128 + a, on = down.get(k); if (on) { on.length = Math.max(1, tick(t) - on.on); down.delete(k); }
      if (kind === 144 && b) { if (!found.has(id)) found.set(id, { name, program: Math.max(0, program[c]), notes: [] }); const n = { on: tick(t), length: 1, key: a, velocity: b }; found.get(id).notes.push(n); down.set(k, n); }
    }
    for (const [id, p] of found) if (id >> 4 === tr && (words.size || voice)) { p.voice = voice; p.sung = words.size > 0; const given = new Set(); for (const n of p.notes) if (words.has(n.on) && !given.has(n.on)) given.add(n.on), n.word = words.get(n.on); }
  }
  const all = [...found.values()], some = all.length > MOST ? all.slice().sort((a, b) => b.notes.length - a.notes.length).slice(0, MOST) : all, seen = {}; if (!all.length) throw new Error("there are no notes in it");
  const parts = all.filter(p => some.includes(p)).map(p => { const kind = guess(p.program, p.notes, p.name, p.sung, p.voice), plain = p.name && p.name.length < 32 && p.name !== title ? p.name : instrument(kind).name; seen[plain] = (seen[plain] || 0) + 1; return { name: seen[plain] > 1 ? plain + " " + seen[plain] : plain, instrument: kind, notes: p.notes.sort((a, b) => a.on - b.on) }; });
  tempo.sort((a, b) => a[0] - b[0]); meters.sort((a, b) => a[0] - b[0]); if (!tempo.length || tempo[0][0] > 0) tempo.unshift([0, 120]); if (!meters.length || meters[0][0] > 0) meters.unshift([0, 4, 4]);
  return { title, by: "", tempo, meters, parts, left: all.length - parts.length, drums };
}
// A movement of scores/pieces.json or purcell.json as a song, and the part whose bass the continuo player reads and the keyboard (a movement may have its own).
const continuoOf = (piece, k) => { const m = piece.movements[k]; return { bass: "bass" in m ? m.bass : piece.bass, keyboard: m.keyboard || piece.keyboard }; };
function unpack(piece, k) {
  const m = piece.movements[k]; return { title: piece.title + (piece.movements.length > 1 ? ", " + m.name : ""), by: piece.by, tempo: m.tempo, meters: m.meters,
    parts: m.parts.map(p => { const notes = [], words = p.words ? p.words.split("|") : []; let at = 0; for (let i = 0; i < p.notes.length; i += 3) at += p.notes[i], notes.push({ on: at, length: p.notes[i + 1], key: p.notes[i + 2], ...(words[i / 3] ? { word: words[i / 3] } : {}) }); return { name: p.name, instrument: p.instrument, notes, ...(p.reads ? { reads: true } : {}) }; }) };  // (reads: a bass for the continuo player's eyes only; it comes last)
}
// Seconds at a tick by the written tempo.
function clock(tempo, speed = 1) { return tick => { const q = tick / TICKS; let s = 0; for (let k = 0; k < tempo.length && tempo[k][0] < q; ++k) s += (Math.min(q, k + 1 < tempo.length ? tempo[k + 1][0] : q) - tempo[k][0]) * 60 / tempo[k][1] / speed; return s; }; }
if (typeof module !== "undefined") module.exports = { KNOBS, BOWS, continuoOf, suspensions, TICKS, INSTRUMENTS, instrument, realise, withContinuo, writeMidi, readMidi, unpack, clock, rules, channelOf, beatsOf };
