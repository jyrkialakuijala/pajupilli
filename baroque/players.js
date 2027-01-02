// What Baroque players add to the notes: ornaments, decorations of slow lines, a cadenza, slurs, and the weight of each note. No page and no sound in here.
//   Players.perform(song, { seed, ornaments, divisions, cadenza, slurs, weights }) gives a new song (music.js's format) with a list `added` of what was put in where.
// It goes between unpack() or readMidi() and withContinuo(), so that the continuo player hears the added notes; a part with continuo: true is left as it is.
// friends: they play as close friends: one breath and one flow of time, one character at a time, ornaments shared and answered (befriend(), below).
// Each amount: 0 none, 1 the usual, up to 2; cadenza also "auto" (a piece with one soloist over a bass). What is learned from what, and how well: learn/README.md.
//   Players.drawBand(group, rng) draws a scoring that was really written, as often as it was used.
// The engine's own ornaments (PJ_ORNAMENTS) are to be off when these are on: the two would decorate the same notes.
const Players = (() => {
const DATA = typeof PLAYERS_DATA !== "undefined" ? PLAYERS_DATA : require("./players_data.js");
const HEARD = song => (typeof suspensions !== "undefined" ? suspensions : require("./music.js").suspensions)(song);
const Q = 480;  // (ticks a quarter)

// xoshiro256** seeded through splitmix64, as src/rng.h.
function makeRng(seed) {
  const M = (1n << 64n) - 1n, rotl = (x, k) => ((x << k) | (x >> (64n - k))) & M; let z = BigInt(seed) & M;
  const s = [0, 0, 0, 0].map(() => { z = (z + 0x9e3779b97f4a7c15n) & M; let r = z; r = ((r ^ (r >> 30n)) * 0xbf58476d1ce4e5b9n) & M; r = ((r ^ (r >> 27n)) * 0x94d049bb133111ebn) & M; return r ^ (r >> 31n); });
  const next = () => { const r = (rotl((s[1] * 5n) & M, 7n) * 9n) & M, t = (s[1] << 17n) & M; s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t; s[3] = rotl(s[3], 45n); return r; };
  return { next, unit: () => Number(next() >> 11n) / 9007199254740992 };
}
// Streams that never meet: one seed for each purpose and part.
const STREAM = { ornaments: 1, divisions: 2, cadenza: 3, slurs: 4, band: 5, friends: 6 };
const streamRng = (seed, purpose, part = 0) => makeRng((BigInt(seed >>> 0) << 32n) | (BigInt(STREAM[purpose]) << 16n) | BigInt(part));

// --- The learned networks (one hidden layer), and what they see at a note: the same as learn/tables.py (learn/check_same.cjs compares the two).
function run(net, x) {
  const h = new Float64Array(net.hidden), out = new Float64Array(net.outputs), n = net.inputs;
  for (let j = 0; j < net.hidden; ++j) { let v = net.b1[j]; for (let i = 0; i < n; ++i) v += net.w1[j * n + i] * (x[i] - net.mean[i]) / net.sd[i]; h[j] = Math.tanh(v); }
  for (let k = 0; k < net.outputs; ++k) { let v = net.b2[k]; for (let j = 0; j < net.hidden; ++j) v += net.w2[k * net.hidden + j] * h[j]; out[k] = v; }
  return out;
}
const softmax = v => { const top = Math.max(...v), e = [...v].map(x => Math.exp(x - top)), t = e.reduce((a, b) => a + b); return e.map(x => x / t); };
const KRUMHANSL = [[6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88], [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]];
function findKey(notes) {  // [tonic, minor], notes: { length, key }, by the Krumhansl profiles
  const h = new Float64Array(12); for (const n of notes) h[n.key % 12] += Math.min(n.length / Q, 2);
  let best = [-2, 0, false]; const mh = h.reduce((a, b) => a + b, 0) / 12;
  for (let t = 0; t < 12; ++t) for (const m of [0, 1]) { const p = KRUMHANSL[m], mp = p.reduce((a, b) => a + b) / 12; let xy = 0, xx = 0, yy = 0; for (let c = 0; c < 12; ++c) { const a = h[c] - mh, b = p[(c - t + 12) % 12] - mp; xy += a * b; xx += a * a; yy += b * b; } const r = xx ? xy / Math.sqrt(xx * yy) : 0; if (r > best[0] + 1e-12) best = [r, t, m === 1]; }
  return [best[1], best[2]];
}
const metersOf = song => { const m = song.meters.length ? song.meters : [[0, 4, 4]]; return on => { let c = m[0]; for (const s of m) if (s[0] <= on + 0.01) c = s; return c; }; };  // (on in quarters)
function strength(on, [bar0, beats, unit]) {
  const one = 4 / unit, bar = beats * one, x = ((on - bar0) % bar + bar) % bar; if (Math.min(x, bar - x) < 0.02) return 3;
  const step = beats % 3 === 0 && beats > 3 ? 3 * one : one, b = x / step, near = v => Math.abs(v - Math.round(v));
  if (near(b) * step < 0.02) { const n = Math.round(bar / step); return n % 2 === 0 && Math.round(b) === n / 2 ? 2 : 1; }
  const half = step > one ? one : step / 2; return near(x / half) * half < 0.02 ? 0.5 : 0;
}
const DEGREE = [{ 0: 1, 2: 2, 4: 3, 5: 4, 7: 5, 9: 6, 11: 7 }, { 0: 1, 2: 2, 3: 3, 5: 4, 7: 5, 8: 6, 10: 7, 9: 6, 11: 7 }];
const clip = (v, a, b) => Math.max(a, Math.min(b, v)), quantile = (s, q) => { const x = q * (s.length - 1), i = Math.floor(x); return s[i] + (x - i) * ((s[i + 1] ?? s[i]) - s[i]); };
function features(line, meter, [tonic, minor]) {  // line: one voice's notes in order; meter: on (quarters) -> [bar's start, beats, unit]
  const n = line.length, on = line.map(x => x.on / Q), dur = line.map(x => x.length / Q), key = line.map(x => x.key), sorted = key.slice().sort((a, b) => a - b), mid = quantile(sorted, 0.5), span = Math.max(5, quantile(sorted, 0.95) - quantile(sorted, 0.05)), st = on.map(t => strength(t, meter(t))), out = [];
  for (let i = 0; i < n; ++i) {
    const gap0 = i === 0 || on[i] - (on[i - 1] + dur[i - 1]) > 0.2, gap1 = i === n - 1 || on[i + 1] - (on[i] + dur[i]) > 0.2, p = gap0 ? 0 : key[i] - key[i - 1], q = gap1 ? 0 : key[i + 1] - key[i], l = d => Math.log2(Math.max(d, 1 / 32)), ld = l(dur[i]);
    const r1 = gap1 ? 0 : clip(ld - l(dur[i + 1]), -4, 4), r0 = gap0 ? 0 : clip(ld - l(dur[i - 1]), -4, 4), d = DEGREE[minor ? 1 : 0][(key[i] - tonic + 120) % 12] || 0, nt = !gap1 && (key[i + 1] - tonic + 120) % 12 === 0, near = key.slice(Math.max(0, i - 2), i + 3), top = Math.max(...near), low = Math.min(...near), beats = meter(on[i])[1];
    const dotted = [0.375, 0.75, 1.5, 3].some(v => Math.abs(dur[i] - v) < 0.01), round = dur.slice(Math.max(0, i - 3), i + 4), speed = Math.log2(Math.max(1 / 8, round.reduce((a, b) => a + b) / round.length));
    out.push([1, ld, r1, r0, st[i] === 3, st[i] === 2, st[i] === 1, st[i] === 0.5, clip(p / 4, -3, 3), clip(q / 4, -3, 3), -2 <= p && p < 0, 0 < p && p <= 2, Math.abs(p) > 2, !gap0 && p === 0, -2 <= q && q < 0, 0 < q && q <= 2, Math.abs(q) > 2, !gap1 && q === 0, gap0, gap1,
      clip(2 * (key[i] - mid) / span, -1.5, 1.5), key[i] === top && low < key[i], key[i] === low && top > key[i], d === 7, d === 1, d === 2, d === 3, d === 4, d === 5, d === 6, d === 0, minor, nt, !gap1 && st[i + 1] >= 2, beats % 3 === 0, r1 > 0.4, r1 < -0.4, !gap0 && !gap1 && Math.abs(r1) < 0.1 && Math.abs(r0) < 0.1, r1 <= -1, dur[i] >= 1, dur[i] >= 2,
      dotted, speed, nt && (d === 2 || d === 7) && dur[i] >= 0.5 && st[i + 1] > st[i]].map(Number));
  }
  return out;
}

// --- The song as its players see it.
const secondsAt = song => tick => { const q = tick / Q; let v = song.tempo[0][1]; for (const t of song.tempo) if (t[0] <= q + 1e-6) v = t[1]; return 60 / v; };  // (a quarter's length)
const WINDS = ["flute", "recorder", "oboe", "caccia", "clarinet", "bassoon", "trumpet", "horn"], BASSES = ["cello", "violone", "bassoon"], KEYS = ["harpsichord", "organ"], VOICES = ["soprano", "mezzo", "alto", "tenor", "bass"];
function read(song) {
  const parts = song.parts.map((p, k) => {
    const notes = p.notes; let chords = 0; for (let i = 1; i < notes.length; ++i) chords += notes[i].on < notes[i - 1].on + notes[i - 1].length - 30 && notes[i].on - notes[i - 1].on < 30;
    return { k, name: p.name, instrument: p.instrument, sung: VOICES.includes(p.instrument), single: !KEYS.includes(p.instrument) && !p.continuo && chords < 0.05 * notes.length, mean: notes.reduce((a, n) => a + n.key, 0) / Math.max(1, notes.length), notes };
  });
  const lines = parts.filter(p => p.single && p.notes.length), low = Math.min(...parts.map(p => p.mean)), solos = lines.filter(p => /\bsolo\b/i.test(p.name));
  for (const p of parts) p.bass = parts.length > 1 && (/\bbasso\b|continuo/i.test(p.name) || BASSES.includes(p.instrument) && p.mean < low + 5 && p.mean < 57 && parts.some(q => q.mean > p.mean + 7));
  for (const p of parts) p.solo = p.single && !p.bass && (solos.length ? solos.includes(p) || WINDS.includes(p.instrument) : lines.length <= 4 || WINDS.includes(p.instrument));
  // (a singer sings the written notes: no added graces, divisions or cadenza, which would tear the words; nor has a player a cadenza where there is singing)
  for (const p of parts) if (p.sung) p.solo = p.bass = false;
  return parts;
}
// The notes in use round a place: a pitch class's weight over all parts, near notes more (within two bars, a leaky weight).
function scaleAround(all, meter) {
  return tick => { const [, beats, unit] = meter(tick / Q), bar = beats * 4 / unit * Q, w = new Float64Array(12); let a = 0, b = all.length; while (a < b) { const m = a + b >> 1; if (all[m].on < tick - 2 * bar) a = m + 1; else b = m; }
    for (let i = a; i < all.length && all[i].on < tick + 2 * bar; ++i) w[all[i].key % 12] += Math.min(all[i].length, Q) * Math.exp(-Math.abs(all[i].on - tick) / bar); return w; };
}
const neighbour = (key, up, w) => { const a = key + up, b = key + 2 * up, x = w[a % 12], y = w[b % 12]; return x > y ? a : y > x ? b : up > 0 ? b : a; };

// --- Ornaments. The place and kind by the learned network; how each is played, by the treatises (Quantz, C. P. E. Bach, Leopold Mozart).
const KINDS = ["none", "trill", "prall", "above", "below", "slide"];
// The shortest steps that stay on the engine's grid (its director leaves a file alone that is off it): a 32nd, a 16th triplet, a 16th.
const stepFor = seconds => [60, 80, 120, 160].reduce((a, s) => Math.abs(Math.log(s / Q * seconds.quarter * seconds.rate)) < Math.abs(Math.log(a / Q * seconds.quarter * seconds.rate)) ? s : a);
function decorate(note, kind, next, w, quarter, instrument, slow) {  // the notes played for it, or null where it does not fit
  const L = note.length, v = note.velocity || 80, up = neighbour(note.key, 1, w), down = neighbour(note.key, -1, w), rate = (BASSES.includes(instrument) ? 7 : 8.5) * (slow ? 0.85 : 1), step = stepFor({ quarter, rate }), sec = t => t / Q * quarter, out = [];
  let at = note.on; const put = (key, length, velocity = v) => { out.push({ on: at, length, key, velocity, join: true }); at += length; };  // (a grace is always slurred to its note)
  if (kind === "trill") {
    if (sec(L) < 0.3 || L < 4 * step) return null;
    // From the upper note, leaned on; it stops on the main note before the next, or turns through the lower one where a longer note leads up or on.
    const dotted = [360, 720, 1440].includes(L), turn = !dotted && next && next.key >= note.key && L >= 8 * step, lean = L >= 8 * step ? 2 * step : step, rest = turn ? 0 : dotted ? L / 3 : L >= 6 * step ? 2 * step : step; let n = Math.floor((L - lean - rest - (turn ? 2 * step : 0)) / step); n -= 1 - n % 2;
    put(up, lean, v + 6); for (let i = 0; i < n; ++i) put(i % 2 ? up : note.key, step, v - 4); if (turn) put(down, step, v - 4); put(note.key, note.on + L - at, v - 6);
  } else if (kind === "prall") {
    const fast = sec(60) >= 0.045 ? 60 : 120; if (sec(L) < 0.22 || L < 4 * fast) return null; const other = next && next.key > note.key ? down : up;  // (a mordent where the line goes up, else a short trill)
    if (other === down) put(note.key, fast, v + 5); else { put(up, fast, v + 5); put(note.key, fast, v - 2); } put(other, fast, v - 4); put(note.key, note.on + L - at, v);
  } else if (kind === "above" || kind === "below") {
    if (sec(L) < 0.3) return null; const three = [360, 720, 1440, 2160].includes(L); let lean = three ? L * 2 / 3 : L / 2; if (L < Q && !three) lean = Math.max(60, L / 4); lean = Math.min(lean, 2 * Q);
    put(kind === "above" ? up : down, lean, v + 7); put(note.key, L - lean, v - 9);
  } else if (kind === "slide") {
    const s = sec(60) >= 0.05 ? 60 : 120; if (sec(L) < 0.35 || L < 4 * s) return null; put(neighbour(down, -1, w), s, v - 6); put(down, s, v - 3); put(note.key, note.on + L - at, v);
  }
  out[out.length - 1].join = note.join; return out;
}
const tooHigh = (notes, range) => notes.some(n => n.key < range[0] || n.key > range[1]);
function rangeOf(notes) { const k = notes.map(n => n.key); return [Math.min(...k), Math.max(...k) + 2]; }  // (what the part asks of the instrument anyway, and a step more)

// How much of its ornament the composer has written out already, 0..1 (Scheibe, 1737, on Bach: every little grace stands there in notes): in slow music, the share of the notes
// round a place that go in runs of sixteenths or shorter (a lone one belongs to a dotted rhythm). Of all lines the fullest counts: who accompanies a full line leaves it the word.
function writtenOut(parts, meter, quarterAt) {
  const lines = parts.filter(p => p.single && p.notes.length).map(({ notes }) => { const quick = notes.map(n => n.length <= Q / 4); return notes.map((n, i) => ({ on: n.on, run: quick[i] && (quick[i - 1] || quick[i + 1]) ? 1 : 0 })); });
  return tick => { const [, beats, unit] = meter(tick / Q), bar = beats * 4 / unit * Q, slow = clip((quarterAt(tick) - 0.7) / 0.2, 0, 1); if (!slow) return 0;
    return slow * Math.max(0, ...lines.map(line => { let a = 0, b = line.length, sum = 0, all = 2; while (a < b) { const m = a + b >> 1; if (line[m].on < tick - 2 * bar) a = m + 1; else b = m; }  // (2: a few notes prove little)
      for (let i = a; i < line.length && line[i].on < tick + 2 * bar; ++i) { const w = Math.exp(-Math.abs(line[i].on - tick) / bar); sum += w * line[i].run; all += w; } return sum / all; })); };
}
function ornament(song, parts, o, added) {
  const meter = metersOf(song), quarterAt = secondsAt(song), all = parts.flatMap(p => p.notes).sort((a, b) => a.on - b.on), around = scaleAround(all, meter), full = writtenOut(parts, meter, quarterAt), busy = [];  // (busy: where an ornament sounds already)
  const starts = new Map(); for (const p of parts) for (const n of p.notes) { const s = n.on + ":" + n.key % 12; starts.set(s, (starts.get(s) || new Set()).add(p.k)); }
  const share = 1 / Math.sqrt(Math.max(1, parts.filter(p => p.solo).length)), single = parts.filter(p => p.solo).length <= 2;  // (soloists share the graces; a texture of equal voices is not broken up into divisions)
  // Friends: two who move together in thirds or sixths grace a note both or neither (Quantz, on the trio); a figure that one has graced, another who takes it up within
  // eight bars graces too. (Each part's decisions, higher parts first; an answer only to what has been heard already.)
  const spoken = new Map(), told = new Map(), friends = o.friends > 0, barAt = on => { const [, beats, unit] = meter(on / Q); return beats * 4 / unit * Q; };
  for (const p of parts.filter(p => p.solo).sort((a, b) => b.mean - a.mean)) {
    const rng = streamRng(o.seed, "ornaments", p.k), more = streamRng(o.seed, "divisions", p.k), line = p.notes, X = features(line, meter, findKey(line)), range = rangeOf(line), same = new Map(), said = new Map(), out = []; let last = -1e9;
    const kind = [0, 1, 0, 0]; if (!WINDS.includes(p.instrument)) kind[0] = 1, kind[1] = 0; const heard = i => line.slice(i, i + 8).map((n, k) => `${n.key}/${n.length}/${n.on - line[i].on}`).join(" ");
    line.forEach((note, i) => {
      const x = X[i], next = line[i + 1], prev = line[i - 1], quarter = quarterAt(note.on), sec = note.length / Q * quarter, speed = x[42], slow = quarter * Math.pow(2, speed) > 0.42, first = !said.has(heard(i)); said.set(heard(i), true);
      const overlapped = prev && prev.on + prev.length > note.on + 20 || next && next.on < note.on + note.length - 20, u = rng.unit(), v = rng.unit(), d = more.unit(), open = clip((0.45 - full(note.on)) / 0.2, 0, 1); let got = null, name = "none"; if (note.tied) { out.push(note); if (friends) spoken.set(note.on + ":" + note.length, [...(spoken.get(note.on + ":" + note.length) || []), { key: note.key, kind: "none" }]); return; }
      const span = note.on + ":" + note.length, twin = friends && (spoken.get(span) || []).find(a => [3, 4, 8, 9].includes(Math.abs(a.key - note.key) % 12)); let answer = null;
      if (twin) { if (twin.kind !== "none" && twin.kind !== "division" && !overlapped) { got = decorate(note, twin.kind, next, around(note.on), quarter, p.instrument, slow); if (got && tooHigh(got, range)) got = null; if (got) name = twin.kind, added.shared = (added.shared || 0) + 1; } }
      else if (!overlapped && sec >= 0.2) {
        const prob = softmax(run(DATA.signs, [...x, ...kind])), cadence = x[43] === 1, duty = cadence && x[14] === 1; let any = 1 - prob[0];
        // Said again: a repeat is where a player varies (x 1.8); the cadence's trill is a duty (Quantz); a tutti in unison is left plain;
        // where the composer has written the ornaments out (open = 0), only the cadence's trill is added.
        any = any / (1 - any) * o.ornaments * share * (first ? 1 : 1.8) * (slow ? 1.3 : 1) * (duty ? 1 : open); any = any / (1 + any); if (duty && o.ornaments > 0) any = Math.max(any, Math.min(0.95, 0.85 * o.ornaments));
        const motif = [i ? note.key - prev.key : 99, next ? next.key - note.key : 99, note.length, next ? next.length : 0, x[4] + 2 * x[5]].join(), unison = [...(starts.get(note.on + ":" + note.key % 12) || [])].some(k => k !== p.k && parts[k].single && !parts[k].bass);
        // The same figure takes the same ornament again, mostly: a motif keeps its shape.
        if (friends && note.length >= Q / 2) answer = (told.get(motif) || []).find(a => a.k !== p.k && a.on < note.on && note.on - a.on <= 8 * barAt(note.on));
        if (answer && u < 0.8 * open) name = answer.kind; else if (same.has(motif) && first && u < 0.8 * open) name = same.get(motif); else if (v < any) { let r = u * (1 - prob[0]); for (let c = 1; c < 6; ++c) { r -= prob[c]; if (r <= 0) { name = KINDS[c]; break; } } if (duty) name = "trill"; }
        const clash = busy.some(b => b[0] < note.on + note.length && b[1] > note.on && !(b[0] === note.on && b[1] === note.on + note.length));
        if (!same.has(motif) && note.length >= Q / 2) same.set(motif, name);
        if (name !== "none" && !clash && !(unison && !cadence) && note.on - last >= Q * 0.9) got = decorate(note, name, next, around(note.on), quarter, p.instrument, slow);
        if (got && tooHigh(got, range)) got = null;
        if (got && friends && note.length >= Q / 2) { if (answer && answer.kind === name) added.answered = (added.answered || 0) + 1; told.set(motif, [...(told.get(motif) || []), { k: p.k, on: note.on, kind: name }]); }
      }
      // Divisions: in slow music the way to a leap's goal is filled by steps in the note's last part (Corelli's Adagios as he is said to have graced them), more when said again.
      if (!got && !twin && o.divisions > 0 && single && slow && next && !overlapped && note.length >= Q && sec >= 0.7 && next.on - note.on - note.length < 20) {
        const leap = next.key - note.key, w = around(note.on), way = []; for (let k = note.key; way.length < 7;) { k = neighbour(k, Math.sign(leap) || 1, w); if (leap === 0 || (leap > 0 ? k >= next.key : k <= next.key)) break; way.push(k); }
        const s = quarter * 0.25 >= 0.13 ? 120 : 240; if (Math.abs(leap) >= 3 && way.length && way.length * s <= note.length / 2 && d < 0.3 * open * o.divisions * (first ? 1 : 1.8)) { const v0 = note.velocity || 80; let at = note.on + note.length - way.length * s; got = [{ ...note, length: at - note.on, velocity: v0, join: true }, ...way.map((key, j) => ({ on: at + j * s, length: s, key, velocity: v0 - 8, join: j < way.length - 1 }))]; name = "division"; }
      }
      if (friends) spoken.set(span, [...(spoken.get(span) || []), { key: note.key, kind: got ? name : "none" }]);
      if (got) { out.push(...got); last = note.on; busy.push([note.on, note.on + note.length]); added.push({ part: p.name, on: note.on, kind: name, key: note.key }); } else out.push(note);
    });
    p.notes = out;
  }
}

// --- The cadenza. Where: before the last cadence of the one soloist (second degree or leading note, falling or rising to the tonic, over a bass that goes from the fifth to the
// first, or from the second to the first under the leading note), or before a movement's last half close (the Phrygian one: the bass falls a half tone to the fifth), where a small
// one leads to the next movement. The players stop on the chord; the soloist plays alone for whole bars and comes to the written note, trilled, under which the others come back in.
function cadencePlace(song, solo, bass, meter) {
  let found = null; const end = Math.max(...solo.notes.map(n => n.on + n.length));
  solo.notes.forEach((n, i) => { const next = solo.notes[i + 1]; if (!next || n.length < Q / 2 || strength(next.on / Q, meter(next.on / Q)) < 1) return;
    // (the note may be followed by a short anticipation of the tonic)
    let goal = next; if (next.length <= n.length / 2 && solo.notes[i + 2] && solo.notes[i + 2].key === next.key) goal = solo.notes[i + 2];
    const under = t => bass.notes.reduce((a, b) => b.on <= t && b.on + b.length > t - 60 ? b : a, null), a = under(goal.on - 60), b = under(goal.on), tonic = goal.key % 12, d = (n.key - goal.key + 120) % 12;
    if (!a || !b || Math.abs(n.key - goal.key) > 2 || b.key % 12 !== tonic) return; const from = (a.key - b.key + 120) % 12;
    if (from === 7 && (d === 2 || d === 11) || from === 2 && d === 11) found = { on: n.on, tonic, key: n.key, end };
    else if (from === 1 && goal.on + goal.length >= end - 30 && goal.length >= 1.5 * Q) found = { on: n.on, tonic: (tonic + 5) % 12, key: n.key, end, half: true }; });
  return found;
}
const MODE = { major: [0, 2, 4, 5, 7, 9, 11], minor: [0, 2, 3, 5, 7, 8, 10] };
function playCadenza(song, parts, o, added) {
  if (parts.some(p => p.sung)) return song;
  const meter = metersOf(song), solos = parts.filter(p => p.solo), named = solos.filter(p => /\bsolo\b/i.test(p.name)), bass = parts.filter(p => p.bass)[0]; if (!bass || !solos.length) return song;
  const solo = named.length === 1 ? named[0] : solos.length === 1 ? solos[0] : null; if (!solo || o.cadenza === "auto" && parts.some(p => KEYS.includes(p.instrument) && !p.bass)) return song;
  const place = cadencePlace(song, solo, bass, meter); if (!place) return song;
  // By itself only in a slow movement, near its end: a quick one of a sonata has none (cadenza: 1 puts it there too, and in works with a written-out keyboard part).
  if (o.cadenza === "auto" && (secondsAt(song)(place.on) * Math.pow(2, features(solo.notes, meter, [0, false]).reduce((a, x) => a + x[42], 0) / solo.notes.length) < 0.35 || place.on < 0.75 * place.end)) return song;
  const rng = streamRng(o.seed, "cadenza", solo.k), quarter = secondsAt(song)(place.on), [bar0, beats, unit] = meter(place.on / Q), bar = beats * 4 / unit * Q, wind = WINDS.includes(solo.instrument), F = DATA.figures;
  // As long as one breath for a wind, half as long again for a string (Quantz XV: winds in one breath, strings as they like); whole bars, so that the metre stays.
  const wanted = (wind ? 8 : 13) * (place.half ? 0.7 : 1) * (o.cadenza === "auto" ? 1 : Number(o.cadenza) || 1), bars = Math.max(1, Math.round(wanted / (bar / Q * quarter))), total = bars * bar;
  const unitTicks = [60, 120, 240].reduce((a, s) => Math.abs(Math.log(s / Q * quarter / 0.135)) < Math.abs(Math.log(a / Q * quarter / 0.135)) ? s : a), cell = 4 * unitTicks, range = rangeOf(solo.notes); range[1] -= 2;
  const w = scaleAround(parts.flatMap(p => p.notes).sort((a, b) => a.on - b.on), meter)(place.on), minor = place.half || w[(place.tonic + 3) % 12] > w[(place.tonic + 4) % 12], scale = MODE[minor ? "minor" : "major"];
  // Steps of the scale of the goal's key, counted from the tonic near the middle of the soloist's compass.
  const above = (place.key - place.tonic + 120) % 12, home = place.key - (above === 11 ? -1 : above), pitch = (s, raise) => { const d = (s % 7 + 7) % 7; return home + 12 * Math.floor(s / 7) + scale[d] + (minor && raise && d >= 5 ? 1 : 0); };
  // The rhythm: a held note, the piece's opening motif, a breath, figures, and a slower last one into the trill.
  const hold = Math.max(cell, Math.round(1.2 / quarter * Q / cell) * cell), notes = [], v0 = 84; let at = place.on;
  const put = (key, length, velocity) => { notes.push({ on: at, length, key, velocity: Math.round(velocity) }); at += length; };
  const five = [4, -3, 11].map(s => pitch(s)).filter(k => k >= range[0] && k <= range[1]).sort((a, b) => Math.abs(a - place.key) - Math.abs(b - place.key))[0] ?? place.key; put(five, Math.min(hold, total - 2 * cell), v0);
  const degree = k => { let best = 0, d = 99; for (let s = -21; s <= 21; ++s) { const e = Math.abs(pitch(s) - k); if (e < d) d = e, best = s; } return best; };
  const head = []; for (const n of solo.notes) { if (head.length && (n.on > head[0].on + head.reduce((a, b) => a + b.length, 0) + 60 || head.length >= 7)) break; head.push(n); if (head.length >= 4 && n.length >= Q) break; }
  const [firstTonic] = findKey(solo.notes), size = head.reduce((a, n) => a + n.length, 0); let quoted = false;
  if (head.length >= 3 && size <= 4 * Q && at + size + 4 * cell <= place.on + total) {  // (moved to the goal's key by the shorter way, and by octaves into the compass)
    let move = ((place.tonic - firstTonic) % 12 + 12) % 12; if (move > 6) move -= 12; const top = Math.max(...head.map(n => n.key)), low = Math.min(...head.map(n => n.key)); while (top + move > range[1]) move -= 12; while (low + move < range[0]) move += 12;
    const said = head.map(n => pitch(degree(n.key + move))); if (top + move <= range[1] && said.every((k, i) => Math.abs(k - (i ? said[i - 1] : five)) <= 12)) { head.forEach((n, i) => put(pitch(degree(n.key + move)), n.length, v0 - 2 + 3 * (i === 0))); quoted = true; const odd = (place.on + total - at) % cell; if (odd) notes[notes.length - 1].length += odd, at += odd; }
  }
  // The figures: the learned ones, one after another as they follow each other in the works, over I, ii and V (or I and iv before a half close), up to a peak and down: the best of many (beam search, with chance).
  const slowEnd = 2 * cell, count = Math.max(2, Math.floor((place.on + total - at - slowEnd) / cell)), CHORD = [[0, 2, 4], [1, 3, 5], [4, 6, 1, 3], [3, 5, 0]], chordAt = c => { const x = c / count; return x < 0.3 ? 0 : place.half ? 3 : x < 0.5 ? 1 : 2; };  // (I; ii; V7; iv)
  const from = degree(notes[notes.length - 1].key), lowS = Math.ceil(degree(range[0])), highS = degree(range[1]), goal = degree(place.key), peak = Math.min(highS - 1, Math.max(goal + 7, from + 4)), aim = c => { const x = (c + 0.5) / count; return x < 0.6 ? from + (peak - from) * x / 0.6 : peak + (goal - peak) * (x - 0.6) / 0.4; };
  const gumbel = () => -Math.log(-Math.log(Math.max(1e-12, rng.unit()))), inChord = (s, c) => CHORD[c].includes((s % 7 + 7) % 7); let beam = [{ score: 0, figure: -1, start: from, end: from, path: [] }];
  for (let c = 0; c < count; ++c) { const grown = [];
    for (const b of beam) { const options = [];
      if (b.figure < 0) F.first.forEach((s, f) => s > 0.002 && [-2, -1, 1, 2].forEach(j => options.push([f, j, s / 4]))); else { const n = F.next[b.figure]; for (let i = 0; i < n.length; i += 3) options.push([n[i], n[i + 1], n[i + 2]]); F.share.forEach((s, f) => s > 0.012 && options.push([f, f % 2 ? 1 : -1, s * 0.05])); }
      for (const [f, jump, share] of options) { const start = b.end + jump, steps = F.figures[f].map(x => start + x); if (Math.min(...steps) < lowS || Math.max(...steps) > highS) continue; const h = chordAt(c), mean = steps.reduce((a, x) => a + x) / 4;
        const flat = new Set(steps).size, again = b.path.length > 1 && b.path.at(-1).f === f && b.path.at(-2).f === f ? 2.5 : 0; // (three alike in a row tire; a single note repeated says nothing alone)
        const score = b.score + 0.7 * Math.log(share) + (inChord(steps[0], h) ? 1.1 : -0.9) + (inChord(steps[2], h) ? 0.4 : 0) - 0.12 * Math.abs(mean - aim(c)) - again - (flat === 1 ? 4 : flat === 2 ? 0.8 : 0) - (Math.abs(jump) > 4 ? 0.8 : 0) + 0.35 * gumbel();
        grown.push({ score, figure: f, start, end: steps[3], path: [...b.path, { f, steps, h }] }); } }
    grown.sort((a, b) => b.score - a.score); const seen = {}; const kept = grown.filter(g => (seen[g.end] = (seen[g.end] || 0) + 1) <= 8).slice(0, 48); if (!kept.length) break; beam = kept; }
  const best = beam.map(b => ({ ...b, score: b.score - 0.8 * Math.abs(b.end - goal) })).sort((a, b) => b.score - a.score)[0], made = best.path; let previous = null;
  made.forEach((m, c) => m.steps.forEach((s, i) => { const nextStep = m.steps[i + 1] ?? (made[c + 1] ? made[c + 1].steps[0] : goal), up = nextStep > s || previous !== null && previous < s && nextStep === s; const raise = m.h === 2 && (((s % 7) + 7) % 7 === 6 || up); previous = s;
    put(pitch(s, raise), unitTicks, v0 - 6 + 10 * Math.sin(Math.PI * (c + i / 4) / made.length) + (i === 0 ? 4 : i === 2 ? 0 : -3)); }));
  // The last figure twice as slow, by step to the written note.
  const left = place.on + total - at, slowStep = Math.max(unitTicks * 2, left / 8), k = Math.max(1, Math.round(left / slowStep)); let dir = best.end > goal ? 1 : -1; if (goal + dir * k < lowS || goal + dir * k > highS) dir = -dir;
  // (from a step above or below the goal the way goes round it: no note twice)
  const lead = []; for (let i = k; i >= 1; --i) lead.push(goal + dir * i); if (lead[0] === best.end) lead[0] = clip(best.end + dir, lowS, highS) === best.end ? best.end - dir : best.end + dir; for (let i = 1; i < k; ++i) if (lead[i] === lead[i - 1]) lead[i] -= dir; if (lead[k - 1] === goal) lead[k - 1] = goal - dir;
  lead.forEach((key, i) => { put(pitch(key, !place.half), i === k - 1 ? place.on + total - at : Math.round(left / k), v0 - 6 - 6 * i / k); });
  // Time is put into every part: what sounds when the soloist stops is played as a short chord, then again in its place, under the trill.
  const T = place.on, shifted = parts.map(p => { const before = p.notes.filter(n => n.on < T).map(n => ({ ...n, length: Math.min(n.length, T - n.on) })), after = p.notes.filter(n => n.on >= T).map(n => ({ ...n, on: n.on + total })), chord = p === solo ? notes : p.notes.filter(n => n.on <= T && n.on + n.length > T).map(n => ({ ...n, on: T, length: Math.min(Q, hold) }));
    return [...before, ...chord, ...after]; });
  const note = shifted[solo.k].find(n => n.on === T + total), next = shifted[solo.k].find(n => n.on > T + total), trilled = note && decorate(note, "trill", next, w, quarter, solo.instrument, true); if (trilled) shifted[solo.k].splice(shifted[solo.k].indexOf(note), 1, ...trilled);
  const tq = T / Q, len = total / Q, base = 60 / quarter, quick = [[tq, 0.8], [tq + notes[0].length / Q, 0.95], [(notes[quoted ? head.length + 1 : 1].on) / Q, 1.0], [(at - left) / Q - (made.length * 0.5 * cell) / Q, 1.1], [(at - left) / Q, 0.8], [tq + len, 0.85]];
  const back = shifted[solo.k].find(n => n.on >= T + total + (note ? note.length : Q)); quick.push([(back ? back.on : T + total + Q) / Q, 1]);
  const tempo = [...song.tempo.filter(t => t[0] < tq), ...quick.map(([q, r]) => [q, Math.round(base * r * 100) / 100]), ...song.tempo.filter(t => t[0] > tq).map(([q, v]) => [q + len, v])].sort((a, b) => a[0] - b[0]).filter((t, i, all) => i + 1 === all.length || all[i + 1][0] > t[0] + 1e-6);
  added.push({ part: solo.name, on: T, kind: "cadenza", key: place.key, ticks: total, seconds: Math.round(notes.reduce((a, n) => a + n.length, 0) / Q * quarter * 10) / 10, notes: notes.length, quoted });
  for (const a of added) if (a.kind !== "cadenza" && a.on >= T) a.on += total;
  parts.forEach((p, i) => { p.notes = shifted[i]; });
  return { ...song, tempo, meters: song.meters.map(([q, b, u]) => q > tq ? [q + len, b, u] : [q, b, u]) };
}

// --- Slurs (decided on the written line, before the ornaments; in the end a slurred note reaches a little into the next) and the notes' weights, both learned.
function slur(song, parts, o) {
  const meter = metersOf(song); let count = 0;
  for (const p of parts.filter(p => p.single && !p.bass && !p.sung)) { const rng = streamRng(o.seed, "slurs", p.k), line = p.notes, X = features(line, meter, findKey(line)), kind = WINDS.includes(p.instrument) ? [0, 1, 0, 0] : [1, 0, 0, 0], same = new Map(); let before = 0, long = 0;
    // (a motif is bowed the same way again: the draw is by its shape within the beat)
    line.forEach((n, i) => { const next = line[i + 1], u0 = rng.unit(); if (!next || X[i][19] || next.key === n.key || next.on - n.on - n.length > 20) { before = 0; long = 0; return; }
      const shape = [i ? n.key - line[i - 1].key : 99, next.key - n.key, n.length, next.length, n.on % Q, before].join(), u = same.get(shape) ?? u0; same.set(shape, u); let v = run(DATA.slurs, [...X[i], ...kind, X[i][18] ? 0 : before])[0]; const pr = o.slurs * Math.exp(v) / (1 + o.slurs * Math.exp(v)), on = u < pr && long < 7;
      if (on) { n.join = true; ++count; ++long; } else long = 0; before = on ? 1 : 0; }); }
  return count;
}
function weigh(song, parts, o) {
  const meter = metersOf(song), end = Math.max(...parts.flatMap(p => p.notes.map(n => n.on + n.length))) / Q, tops = new Map(); for (const p of parts) for (const n of p.notes) tops.set(n.on, Math.max(tops.get(n.on) || 0, n.key));
  for (const p of parts.filter(p => p.single)) { const line = p.notes, X = features(line, meter, findKey(line)), much = o.weights * (p.solo ? 0.8 : 0.5); const raw = line.map((n, i) => { const on = n.on / Q, left = Math.min(Math.log2(1 + Math.max(0, end - on)), 6) / 6; return run(DATA.playing, [...X[i], left, 0, 0, n.key >= tops.get(n.on) ? 1 : 0])[3] * DATA.playing.sdOut[3]; }), mean = raw.reduce((a, b) => a + b, 0) / Math.max(1, raw.length);
    line.forEach((n, i) => { n.velocity = Math.round(clip((n.velocity || 80) + much * (raw[i] - mean), 40, 112)); }); }
}

// --- Friends. What a band does that knows and loves each other: it breathes together before it begins, begins together, flows on together and comes to rest together; it lets the
// one speak who has something to say; it says a thing again another way; and it changes character together. The time is one tempo map for all, so that nobody is left behind.
// Characters, each 0 to 1 at every bar, all smooth in time (leaky, both ways):
//   storm (Vivaldi's: strings hammering one note, quick, many at once): hard short strokes, the beat's first the hardest, no bending of the time but a push forward;
//   dance (three in a bar, or a gigue's dotted beats): the last beat light and lifted, the next bar's first come down on;
//   swing (quavers running over a walking bass at an easy pace; in some phrases only): the off-beat a little late for all, tied syncopations leaned on;
//   hearth (Handel and Bach at home, the more the calmer): long notes held out, the bass warmer, more time at the cadence.
const leakyBothWays = (v, bars) => { const keep = Math.exp(-1 / bars), a = v.slice(), b = v.slice(); for (let i = 1; i < v.length; ++i) a[i] = keep * a[i - 1] + (1 - keep) * v[i]; for (let i = v.length - 2; i >= 0; --i) b[i] = keep * b[i + 1] + (1 - keep) * v[i]; return a.map((x, i) => (x + b[i]) / 2); };
function company(song, parts, o) {  // what they agree on before they play: bars, their characters, the places where they begin
  const meter = metersOf(song), quarterAt = secondsAt(song), end = Math.max(0, ...parts.flatMap(p => p.notes.map(n => n.on + n.length))), bars = []; let at = 0;
  while (at < end) { const [bar0, beats, unit] = meter(at / Q), next = song.meters.find(m => m[0] * Q > at + 1), length = Math.round(Math.min(beats * 4 / unit * Q, next ? next[0] * Q - at : Infinity)); bars.push({ on: at, length, beats, unit, beat: Math.min(length, beats % 3 === 0 && beats > 3 ? 12 / unit * Q : 4 / unit * Q), notes: parts.map(() => []) }); at += length; }
  const barOf = on => { let a = 0, b = bars.length - 1; while (a < b) { const m = a + b + 1 >> 1; if (bars[m].on <= on) a = m; else b = m - 1; } return a; };
  parts.forEach((p, k) => { for (const n of p.notes) bars[barOf(n.on)].notes[k].push(n); });
  const by = song.by || "", vivaldi = /vivaldi/i.test(by), home = /bach|h[aä]nde?l/i.test(by);
  for (const b of bars) {
    const quarter = quarterAt(b.on), seconds = b.length / Q * quarter, playing = b.notes.filter(n => n.length); let hammered = 0, running = 0, steady = 0, count = 0;
    for (const n of playing) { let again = 0, quavers = 0; for (let i = 1; i < n.length; ++i) { const d = n[i].on - n[i - 1].on, s = d / Q * quarter; again += n[i].key === n[i - 1].key && s < 0.17 && s > 0.02; quavers += s > 0.17 && s < 0.42 && d === n[i].length; } hammered += n.length > 5 ? Math.min(1, 1.6 * again / (n.length - 1)) : 0; running += Math.min(1, quavers / 4); count += n.length; }
    const bass = b.notes.filter((_, k) => parts[k].bass)[0] || [], gaps = bass.slice(1).map((n, i) => n.on - bass[i].on); steady = gaps.length > 1 && gaps.every(g => g === gaps[0]) && gaps[0] / Q * quarter > 0.2 && gaps[0] / Q * quarter < 0.7;
    const share = playing.length ? hammered / playing.length : 0, dense = playing.length ? count / playing.length / seconds : 0;
    b.storm = clip(share * 1.5 + Math.max(0, dense - 6) / 5 * (vivaldi ? 1 : 0.25), 0, 1) * (vivaldi ? 1 : 0.5);
    b.dance = b.beats % 3 === 0 && b.beats > 3 && b.unit >= 8 ? clip((2.5 - b.beat / Q * quarter) / 1.6, 0, 1) : b.beats % 3 === 0 && b.length / b.beat >= 2 ? clip((3.4 - seconds) / 1.4, 0, 1) : clip((2.1 - seconds) / 1, 0, 0.5);
    b.easy = playing.length && steady && running >= 1 ? 1 : 0; b.hearth = home ? clip(0.55 + (6 - dense) / 8, 0.35, 1) : clip((5 - dense) / 6, 0, 0.6); b.count = count; b.parts = playing.length;
  }
  const temper = bars.reduce((a, b) => a + b.storm, 0) / Math.max(1, bars.length); if (temper > 0.4) for (const b of bars) b.storm = Math.max(b.storm, 0.8 * temper);  // (between two outbursts it is still in the air)
  // Where they begin: together after a silence, or at a bar's first beat after an arrival (most of those who play ended a line on a long note), four beats apart at the least.
  const starts = [], beatsLong = b => 4 * b.beat, first = parts.map(p => new Map(p.notes.map((n, i) => [n.on, i]))), times = [...new Set(parts.flatMap(p => p.notes.map(n => n.on)))].sort((a, b) => a - b);
  for (const t of times) { const b = bars[barOf(t)]; if ((t - b.on) % b.beat && t > 0) continue; let here = 0, playing = 0, fresh = 0;
    parts.forEach((p, k) => { if (!p.notes.length) return; const i = first[k].get(t), before = i === undefined ? null : p.notes[i - 1], sounding = i !== undefined || bars[barOf(t)].notes[k].length > 0; playing += sounding; if (i === undefined) return; ++here;
      const gap = before ? t - before.on - before.length : Infinity, usual = before ? before.length >= 2 * Math.max(60, p.notes[i].length) && before.length >= b.beat : true; fresh += gap >= b.beat / 2 - 20 ? 1 : usual ? 0.7 : 0; });
    if (!playing || here < 0.6 * playing || fresh < 0.5 * playing) continue; const weight = clip(fresh / playing, 0, 1), was = starts[starts.length - 1]; if (was && t - was.on < beatsLong(b)) { if (weight > was.weight + 0.2 && was.on > 0) starts[starts.length - 1] = { on: t, weight }; continue; } starts.push({ on: t, weight }); }
  if (!starts.length || starts[0].on > 0) starts.unshift({ on: Math.min(...parts.flatMap(p => p.notes.map(n => n.on))), weight: 1 });
  // Phrases: from one beginning to the next; a long one falls into halves at a bar line, down to about 8 s.
  const phrases = []; starts.forEach((s, i) => { const from = barOf(s.on), to = i + 1 < starts.length ? starts[i + 1].on : end, seconds = (to - s.on) / Q * quarterAt(s.on), many = Math.max(1, Math.round(seconds / 9)); let a = s.on;
    for (let k = 1; k <= many; ++k) { const goal = k === many ? to : bars[barOf(s.on + (to - s.on) * k / many)].on; if (goal > a) phrases.push({ on: a, end: goal, begins: a === s.on ? s.weight : 0, rests: k === many }), a = goal; } });
  const rng = streamRng(o.seed, "friends"); phrases.forEach(p => { const a = barOf(p.on), b = Math.max(a + 1, barOf(p.end - 1) + 1), easy = bars.slice(a, b).reduce((s, x) => s + x.easy, 0) / (b - a), u = rng.unit(); p.swing = easy > 0.5 && u < 0.45 && bars[a].storm < 0.3 ? 1 : 0; p.colour = rng.unit(); });
  // Something said again at once by everybody (one, two or four bars): echoed softly, or the second time with more joy. The band agrees on which.
  const sign = bars.map(b => b.notes.map(n => n.map(x => (x.on - b.on) + "," + x.key).join(" ")).join("|")); bars.forEach(b => { b.echo = 0; });
  for (const m of [4, 2, 1]) for (let i = m; i + m <= bars.length; ++i) if (!bars.slice(i, i + m).some(b => b.echo) && bars[i].count && sign.slice(i, i + m).join() === sign.slice(i - m, i).join() && !bars[i - m].echo) { const u = rng.unit(), v = bars[i].storm > 0.4 ? u < 0.75 ? -1 : 1 : u < 0.6 ? -1 : 1; for (let j = i; j < i + m; ++j) bars[j].echo = v; }
  for (const [name, over] of [["storm", 0.7], ["dance", 1.5], ["hearth", 2]]) { const v = leakyBothWays(bars.map(b => b[name]), over); bars.forEach((b, i) => { b[name] = v[i]; }); }
  bars.forEach(b => { b.dance *= 1 - b.storm; b.hearth *= 1 - b.storm; });
  return { bars, barOf, phrases, starts, end, quarterAt };
}
// Notes inegales (the owner's paste of 2026-12-31; Hotteterre 1719, Couperin 1717): pairs of written-equal notes played long and short, everybody alike, so in the time they share.
// Which notes: semiquavers in common time, quavers in 3/4 and alla breve, crotchets in 3/2; where a movement has hardly any of those, the next longer ones, less. How much: most in
// running steps, less in thirds, none in leaps and repeated notes, none where it goes too fast to be heard; it comes and goes over a bar or so. Returns [on, half, end, share of the first].
const UNEVEN = { french: 0.14, english: 0.08, sung: 0.14 };  // (sung: English with a singer; the owner, 2026-12-31: 60:40 "is more interesting for 'song'" than 55:45 or equal; without one 55:45 "is better" than equal, in the Rondeau from Abdelazer)
function inequality(song, o) {
  const most = UNEVEN[o.manner === "english" && song.parts.some(p => VOICES.includes(p.instrument)) ? "sung" : o.manner] || 0, lines = song.parts.filter(p => !p.continuo && !KEYS.includes(p.instrument)).map(p => p.notes.slice().sort((a, b) => a.on - b.on)); if (!most || !lines.length) return [];
  const meter = metersOf(song), quarterAt = secondsAt(song), usual = (beats, unit) => unit === 2 ? beats % 3 ? Q / 2 : Q : unit === 4 && beats % 3 === 0 ? Q / 2 : Q / 4;
  const all = lines.flat(), some = new Map(), levelAt = tick => { const [bar0, beats, unit] = meter(tick / Q), key = bar0 + ":" + beats + "/" + unit; if (!some.has(key)) { const u = usual(beats, unit), here = all.filter(n => { const m = meter(n.on / Q); return m[1] === beats && m[2] === unit; }), few = here.filter(n => Math.abs(n.length - u) < u / 8).length < 0.06 * here.length; const many = v => here.filter(n => Math.abs(n.length - v) < v / 8).length, short = unit === 2 && u === Q && many(Q / 2) > Math.max(many(Q), here.length / 4);  // (3/2 in running quavers, as the Rondeau from Abdelazer; 0.6: as the owner heard it, 2026-12-31)
    some.set(key, short ? [Q / 2, 0.6] : few && !(unit === 8) ? [2 * u, 0.6] : [u, 1]); } return some.get(key); };
  const slots = new Map(), bent = new Set();
  for (const line of lines) line.forEach((n, i) => { const [u, less] = levelAt(n.on), bar0 = meter(n.on / Q)[0] * Q, x = (n.on - bar0) % (2 * u), a = n.on - x, next = line[i + 1]; if (x % (u / 2)) bent.add(a);  // (a triplet, a small run: they stay as they are)
    if (x || !next || next.on !== n.on + u || n.length < 0.6 * u || n.length > 1.1 * u || next.length > 1.1 * u) return; const s = slots.get(a) || { on: a, u, less, sum: 0, count: 0 }, leap = Math.abs(next.key - n.key); s.sum += leap === 0 ? 0 : leap <= 2 ? 1 : leap <= 4 ? 0.5 : 0; ++s.count; slots.set(a, s); });
  const order = [...slots.values()].filter(s => !bent.has(s.on)).sort((a, b) => a.on - b.on), near = way => { let sum = 0, count = 0, at = null; const out = new Map(); for (const s of way) { const keep = at === null ? 0 : Math.exp(-Math.abs(s.on - at) / (3 * Q)); sum = keep * sum + s.sum; count = keep * count + s.count; at = s.on; out.set(s, [sum, count]); } return out; }, fore = near(order), back = near(order.slice().reverse());
  return order.map(s => { const [a, b] = fore.get(s), [c, d] = back.get(s), steps = (a + c - s.sum) / (b + d - s.count + 0.5), sec = s.u / Q * quarterAt(s.on), pace = clip((sec - 0.08) / 0.07, 0, 1) * (1 - 0.5 * clip((sec - 0.35) / 0.35, 0, 1)); return [s.on, s.on + s.u, s.on + 2 * s.u, 0.5 + most * s.less * pace * clip(1.3 * steps - 0.15, 0, 1)]; }).filter(s => s[3] > 0.505);
}
function befriend(song, parts, o, added) {
  const plan = company(song, parts, o), { bars, barOf, phrases, starts, end } = plan, much = o.friends, quarterAt = secondsAt(song), cadenza = added.find(a => a.kind === "cadenza"), alone = t => cadenza && t >= cadenza.on - 1 && t < cadenza.on + cadenza.ticks;
  const phraseAt = t => { let a = 0, b = phrases.length - 1; while (a < b) { const m = a + b + 1 >> 1; if (phrases[m].on <= t) a = m; else b = m - 1; } return phrases[a]; };
  // Who has the word: in each phrase the one who moves the most, who sings the highest of the soloists, or who has just come in after a rest; the others make room. By 4 at most either way.
  const heard = parts.map(p => ({ from: [], v: [] })), lead = new Map();
  for (const f of phrases) { const now = parts.map((p, k) => { const n = p.notes.filter(x => x.on >= f.on && x.on < f.end); if (!n.length || !p.single) return -Infinity; const keys = new Set(n.map(x => x.key)).size; return (p.sung ? 1.5 : p.solo ? 0.8 : p.bass ? -0.3 : 0) + Math.min(1.5, keys / 8) + 0.5 * Math.min(1, n.length * Q / (f.end - f.on) / 3) + (p.mean - 60) / 40; }), top = Math.max(...now); lead.set(f, now.map(x => x === -Infinity ? 0 : x > top - 0.25 ? 1 : 0)); }
  const crests = new Map(), crest = (b, k) => { if (!crests.has(b)) crests.set(b, b.notes.map(line => line.reduce((a, n) => n.length >= Q / 4 && (!a || n.key > a.key || n.key === a.key && n.length > a.length) ? n : a, null))); return crests.get(b)[k]; };
  const start = new Map(starts.map(s => [s.on, s.weight])), delta = parts.map(p => p.notes.map(() => 0));
  const support = [];  // (for the continuo player: tick, louder by, length of the chords)
  for (const b of bars) support.push([b.on, much * (5 * b.storm + 2 * b.hearth + (b.echo < 0 ? -9 : b.echo > 0 ? 4 : 0) - 1), 1 - much * 0.35 * b.storm + 0.05 * b.hearth * Math.min(1, much)]);
  parts.forEach((p, k) => { const line = p.notes; let entered = -1e9;
    line.forEach((n, i) => { if (alone(n.on) && p.solo) return; const b = bars[barOf(n.on)], f = phraseAt(n.on), before = line[i - 1], next = line[i + 1], quarter = quarterAt(n.on), sec = n.length / Q * quarter, x = n.on - b.on, onBeat = x % b.beat === 0, down = x === 0, t = clip((n.on - f.on) / (f.end - f.on), 0, 1); let d = 0;
      if (!before || n.on - before.on - before.length >= 2 * b.beat - 20) entered = n.on;
      // The phrase opens out and comes home; the one who has the word stands out, and one who comes in is let in and then joins the others.
      d += 5 * Math.sin(Math.PI * Math.pow(t, 0.8)) - 2.5; d += lead.get(f)[k] ? 3 : -3 * (p.single ? 1 : 0); d += 6 * Math.exp(-(n.on - entered) / (1.2 * b.length)) * (entered > f.on - 1 || entered > 0 ? 1 : 0);
      // A beginning: everybody's first note alike glad, as one.
      if (start.has(n.on)) d += (5 + 5 * b.storm) * start.get(n.on);
      if (b.echo < 0) d -= 11; else if (b.echo > 0) d += 5;
      // Storm: the beat's first stroke bitten, the others under it; the bass with all of its arm.
      const quick = next && (next.on - n.on) / Q * quarter < 0.17 || before && (n.on - before.on) / Q * quarter < 0.17; d += b.storm * (10 + (p.bass ? 4 : 0) + (down ? 9 : onBeat ? 6 : quick ? -5 : 0));
      // Dance: each in a way of one's own. The bass comes down on the first and is up from the last; the inner parts lift the light beats; who has the word follows the line,
      // and leans on the bar's highest note wherever it lies. Where a phrase comes to its end all come down together.
      const last = x >= b.length - b.beat - 1, home = f.rests && f.end - n.on <= b.length, word = p.single && !p.bass && lead.get(f)[k];
      d += b.dance * (p.bass || home ? (down ? 4 : last ? (x === b.length - b.beat ? -4 : -2) : 0) : word ? (n === crest(b, k) ? 6 : down ? 0 : -1) : down ? -3 : onBeat ? 3 : -1);
      // A syncopation: begins off the beat, lasts over it.
      const off = x % b.beat !== 0 && b.beat - x % b.beat < n.length - 20; if (off && !p.bass) d += 5 * (0.5 + 0.5 * f.swing);
      if (f.swing && p.bass) d += onBeat ? 0 : 3; d += b.hearth * (p.bass ? 3 : 0);
      delta[k][i] = d;
      // How long: air before a new beginning, for all the same; the storm's short strokes; the dance's lifted last beat; at home long notes are held to their end.
      if (n.join || !next) return; const free = next.on - n.on - n.length < 20, air = s => Math.round(s / quarter * Q); let cut = 0; if (!free) return;
      if (start.has(next.on)) cut = Math.max(cut, Math.min(air(p.sung ? 0.2 : 0.09), n.length * 0.35));
      if (p.sung) { if (next.word) n.length = Math.max(1, Math.round(n.length - Math.min(1.3, much) * cut)); return; }  // (a singer takes a breath there, never within a syllable, and otherwise sings on)
      if (b.storm > 0.3 && quick) cut = Math.max(cut, n.length * 0.3 * b.storm); if (b.dance > 0.2 && sec < 0.7 && (word && !home ? next === crest(bars[barOf(next.on)], k) : last)) cut = Math.max(cut, n.length * 0.28 * b.dance);  // (the word: a little air before the highest note, the accent of a recorder or a harpsichord)
      if (f.swing && p.bass) cut = Math.max(cut, n.length * 0.2);
      n.length = Math.max(1, Math.round(n.length - Math.min(1.3, much) * cut)); }); });
  // The band as a whole is not made louder: the mean of what is added is taken out of every part alike.
  let sum = 0, count = 0; delta.forEach(d => d.forEach(v => { sum += v; ++count; })); const mean = sum / Math.max(1, count);
  parts.forEach((p, k) => p.notes.forEach((n, i) => { if (!(alone(n.on) && p.solo)) n.velocity = clip(n.velocity + 1.5 * much * (delta[k][i] - mean), 34, 120); }));  // (the engine makes about 0.25 dB of a step)
  if (o.bows > 0) bows(parts, plan, lead, phraseAt, alone, o);
  // --- The time they share. Factors on a quarter's length: over the phrase (into its middle a little quicker, slower as it closes), the breath before a beginning,
  // the piece's end, and within a beat the swing. The dance and the storm bend the least; at home there is time.
  const marks = new Set([0]), swung = []; for (const b of bars) for (let t = b.on; t < b.on + b.length; t += b.beat) marks.add(t);
  for (const f of phrases) if (f.swing) for (const b of bars) for (let t = b.on; t < b.on + b.length; t += b.beat) if (!o.uneven.length && t >= f.on && t < f.end && b.beat === Q && !alone(t)) { const h = t + b.beat / 2; marks.add(h); swung.push([t, h, t + b.beat]); }
  for (const s of starts) if (s.on > 0) { const b = bars[barOf(s.on - 1)]; marks.add(s.on - b.beat / 2); }
  const uneven = o.uneven.filter(s => !alone(s[0])); for (const s of uneven) for (const t of s.slice(0, 3)) marks.add(t);
  for (const t of song.tempo) marks.add(Math.round(t[0] * Q)); const order = [...marks].filter(t => t >= 0 && t < Math.max(1, end)).sort((a, b) => a - b), swing = new Map(); for (const [a, h] of swung) swing.set(a, 1 + 0.10 * much), swing.set(h, 1 - 0.10 * much);
  for (const [a, h, , share] of uneven) { const r = 0.5 + (share - 0.5) * Math.min(1, much) * (1 - bars[barOf(a)].storm); swing.set(a, 2 * r); swing.set(h, 2 * (1 - r)); }
  const closing = bars.length > 3 ? bars[Math.max(0, bars.length - 2)] : null, tempo = order.map(t => { const v = 60 / quarterAt(t); if (alone(t) || cadenza && t >= cadenza.on && t < cadenza.on + cadenza.ticks + 4 * Q) return [t / Q, v];
    const b = bars[barOf(t)], f = phraseAt(t), x = clip((t - f.on) / (f.end - f.on), 0, 1), calm = (1 - 0.85 * b.storm) * (1 - 0.5 * b.dance), warm = 0.7 + 0.6 * b.hearth; let slow = -0.03 * Math.sin(Math.PI * x) + 0.02 * (1 - Math.min(1, 4 * x)) + (f.rests ? 0.05 : 0.025) * Math.max(0, (x - 0.75) / 0.25);
    slow *= calm * warm; slow -= 0.02 * b.storm; const s = starts.find(s => s.on > t && s.on - t <= b.beat / 2); if (s && s.on < end) slow += 0.14 * s.weight * (1 - 0.8 * b.storm) * (0.6 + 0.5 * b.hearth);  // (a breath)
    if (closing && t >= closing.on) { const y = clip((t - closing.on) / (end - closing.on), 0, 1); slow += (0.06 + 0.26 * (0.5 + 0.5 * b.hearth) * (1 - 0.5 * b.storm)) * y * y; }
    return [t / Q, v / (1 + much * slow) / (swing.get(t) || 1)]; });
  const kept = tempo.map(([q, v]) => [q, Math.round(v * 100) / 100]).filter((t, i, all) => !i || t[1] !== all[i - 1][1]);
  plan.shared = added.shared || 0; plan.answered = added.answered || 0; plan.uneven = uneven.length; return { song: { ...song, tempo: kept, support }, plan };
}

// How the strings bow it (the owner, 2027-01-01: "over 100 ways to bow the violin ... they don't vary the pressure and proximity to bridge for beginnings of the phrase or
// climaxes to go into fading short endings"). One line of energy for each phrase, the same for all: it is thrown in at the beginning, gathers into the climax (where most of them
// stand highest and the one who has the word leans), and is let go at once after it; the last notes fade, short. The energy is the whole arm: the bow's speed, its weight, its
// place near the bridge (n.energy), and with them how loud. On it each note has a stroke (n.bow, music.js BOWS: the technique by its usual name, then what it says), by what it does in the bar, so that those who play the same figure
// bow it alike. How big the gestures are goes by the pace (the same day: the double concerto's Largo "is great" at full size, its finale "already a bit too much"): whole from a beat of 1.1 s,
// o.brisk of it at 0.57 s and quicker ("D2 is ok"), where the arm has no time for more; but a storm takes all of the arm.
// And not every note is a gesture ("if every note is dynamic then that also eats from the expression pool, some notes being static, the dynamic notes feel more dynamic"): where the gestures
// are small anyway, they are kept for the beginning, the last steps into the climax, the end, and a note that leaps out on a beat; the others are held, level, all at the bar's one energy.
const STRINGS = ["violin", "viola", "cello", "violone"], OPEN = { violin: [55, 62, 69, 76], viola: [48, 55, 62, 69], cello: [36, 43, 50, 57], violone: [28, 33, 38, 43] };
function bows(parts, plan, lead, phraseAt, alone, o) {
  const { bars, barOf, phrases, starts } = plan, much = Math.min(1.3, o.bows * o.friends), start = new Map(starts.map(s => [s.on, s.weight])), strings = parts.map(p => STRINGS.includes(p.instrument));
  if (!strings.some(Boolean)) return;
  for (const f of phrases) {  // the climax: a beat from a third to nine tenths of the way, where the lines stand high, close together, on a strong place
    const inside = bars.slice(barOf(f.on), barOf(f.end - 1) + 1), beats = inside.flatMap(b => { const out = []; for (let t = b.on; t < b.on + b.length; t += b.beat) if (t >= f.on && t < f.end) out.push([t, b]); return out; }); let best = -Infinity; f.climax = f.on + 0.62 * (f.end - f.on);
    const lines = parts.map((p, k) => p.notes.filter(n => n.on >= f.on && n.on < f.end)), means = lines.map(l => l.reduce((a, n) => a + n.key, 0) / Math.max(1, l.length));
    for (const [t, b] of beats) { const x = (t - f.on) / (f.end - f.on); if (x < 0.33 || x > 0.9) continue; let high = 0, here = 0;
      lines.forEach((l, k) => { const now = l.filter(n => n.on >= t && n.on < t + b.beat); if (!now.length) return; const w = parts[k].bass ? 0.3 : lead.get(f)[k] ? 2 : 1; high += w * (Math.max(...now.map(n => n.key)) - means[k]) / 6; here += w; });
      const score = (here ? high / here : -1) + 0.3 * (t === b.on) - 2 * (x - 0.65) ** 2; if (score > best) best = score, f.climax = t; } }
  const energyAt = t => { const f = phraseAt(t), b = bars[barOf(t)], beat = b.beat, rise = (t - f.on) / Math.max(1, f.climax - f.on), fall = (t - f.climax) / Math.max(1, f.end - f.climax), again = f.begins || 0;
    let e = t <= f.climax ? -0.35 + 1.25 * Math.pow(Math.max(0, rise), 1.6) : 0.9 - 1.5 * Math.pow(fall, 0.7);  // (it gathers slowly and is let go at once)
    e = Math.max(e, (0.35 + 0.5 * again) * Math.exp(-(t - f.on) / (1.5 * beat)) + e * (1 - Math.exp(-(t - f.on) / (1.5 * beat))));  // (the beginning: thrown in)
    return clip(e + 0.35 * b.storm - 0.1 - (b.echo < 0 ? 0.6 : 0), -1, 1); };
  // Portato: in slow music, where two or more of them say their notes again together, evenly, under another's tune: as many as a bow bears (half a bar, or 3 s), pulsed, not turned.
  const pulse = new Map(), again = parts.map((p, k) => { const runs = []; if (!strings[k] || o.portato <= 0) return runs; let a = 0; const line = p.notes, close = (x, y) => x && y && x.key === y.key && Math.abs(x.on + x.length - y.on) < 30 && !x.join && !x.tied && phraseAt(x.on) === phraseAt(y.on);
    for (let i = 1; i <= line.length; ++i) if (!close(line[i - 1], line[i])) { if (i - a >= 3) runs.push(line.slice(a, i)); a = i; } return runs; }), times = new Map();
  for (const runs of again) for (const n of runs.flat()) times.set(n.on, (times.get(n.on) || 0) + 1);
  for (const runs of again) for (const r of runs) { let from = null, was = null; for (const n of r) { const b = bars[barOf(n.on)], q = plan.quarterAt(n.on) / Q, sec = n.length * q; if (times.get(n.on) < 2 || sec < 0.45 || sec > 1.3 || b.beat * q < 1.1 || b.storm > 0.2) { from = null; continue; }
    const half = Math.floor((n.on - b.on) / (b.length / 2)) + "/" + b.on; if (from === null || half !== was || (n.on + n.length - from) * q > 3) from = n.on, was = half, pulse.set(n, "portato, leading"); else pulse.set(n, "portato, pulsed"); } }
  // Bariolage: an open string said on every second quick note, five times or more, the notes between a third or more away or moving: four to a bow from the beat, the bow rocking over the
  // two strings, each ringing into the other (the engine's own way, where such notes are slurred).
  const rocks = new Map(); if (o.bariolage > 0) parts.forEach((p, k) => { if (!strings[k]) return; const l = p.notes, open = OPEN[p.instrument];
    const quick = i => l[i + 1].on > l[i].on && l[i + 1].on - l[i].on - l[i].length < 60 && (l[i + 1].on - l[i].on) * plan.quarterAt(l[i].on) / Q < 0.15;
    for (let i = 0; i + 8 < l.length; ++i) { if (!open.includes(l[i].key)) continue; let j = i; while (j + 2 < l.length && quick(j) && quick(j + 1) && l[j + 2].key === l[i].key && Math.abs(l[j + 1].key - l[i].key) >= 3) j += 2;
      if (j - i < 8) continue; for (let m = i; m <= j; ++m) { const b = bars[barOf(l[m].on)], four = n => Math.floor((n.on - b.on) / (4 * (l[i + 1].on - l[i].on))); rocks.set(l[m], m > i && l[m - 1].on >= b.on && four(l[m]) === four(l[m - 1]) ? "bariolage, rocking" : "bariolage, leading"); } i = j; } });
  // Hooked bowing: a dotted rhythm's long and short note (2.7 to 7.5 to 1) in one bow with a small stop between, so that the next long one has the other way and the weight of the arm;
  // separate strokes where the music wants them: a storm, and a phrase's first beat and its climax.
  const hooks = new Map(); if (o.hooked > 0) parts.forEach((p, k) => { if (!strings[k]) return; const l = p.notes;
    for (let i = 0; i + 2 < l.length; ++i) { const a = l[i], s = l[i + 1], c = l[i + 2], f = phraseAt(a.on), b = bars[barOf(a.on)], q = plan.quarterAt(a.on) / Q, long = s.on - a.on, short = c.on - s.on, near = t => a.on >= t - 1 && a.on < t + b.beat - 1;
      if (!(short > 0 && long > 2.7 * short && long < 7.5 * short) || long - a.length > 30 || short - s.length > short / 2 || a.join || s.join || a.tied || s.tied || i && (l[i - 1].join || l[i - 1].on + l[i - 1].length > a.on + 30)) continue;
      if (long * q < 0.2 || long * q > 1.8 || short * q > 0.4 || short * q < 0.06 || (a.on - b.on) % short > 10 && short - (a.on - b.on) % short > 10 || Math.abs(a.key - s.key) > 9 || b.storm > 0.3 || phraseAt(s.on) !== f || near(f.on) || near(f.climax) || b.echo < 0) continue;
      hooks.set(a, "hooked, leading"), hooks.set(s, "hooked, answering"), a.stop = Math.round(clip(0.18 * long * q, 0.05, 0.12) / q); ++i; } });
  // Slurred staccato: three to eight even, separate notes going by step one way into a beat's first note, the last beat of a bar or a half bar: in one bow, each pricked, the arrival in the other.
  if (o.pricked > 0) parts.forEach((p, k) => { if (!strings[k]) return; const l = p.notes, even = (x, y) => y && Math.abs(y.on - x.on - x.length) < 30 && !x.join && !x.tied && !hooks.has(x) && !rocks.has(x);
    for (let i = 0; i + 3 < l.length; ++i) { const step = l[i + 1].on - l[i].on, way = Math.sign(l[i + 1].key - l[i].key); if (!way || !(step > 0)) continue; let j = i;
      while (j + 1 < l.length && even(l[j], l[j + 1]) && Math.abs(l[j + 1].on - l[j].on - step) < 20 && Math.sign(l[j + 1].key - l[j].key) === way && Math.abs(l[j + 1].key - l[j].key) < 3) ++j;
      const end = l[j], b = bars[barOf(end.on)], q = plan.quarterAt(l[i].on) / Q, sec = step * q, first = Math.max(i, j - Math.min(8, Math.round(b.beat / step))), c = bars[barOf(l[first].on)];
      if (j - first < 3 || sec < 0.1 || sec > 0.34 || c.storm > 0.3 || c.echo < 0 || (end.on - b.on) % (b.length / 2) > 2 || first && l[first - 1].join) { i = Math.max(i, j - 1); continue; }
      for (let m = first; m < j; ++m) hooks.set(l[m], m > first ? "slurred staccato, pricked" : "hooked, leading"), l[m].stop = Math.round(clip(0.4 * sec, 0.04, 0.11) / q); i = j - 1; } });
  // Measured tremolo: a note said again and again, four times or more, quicker than 0.2 s (a storm's, a battle's): short strokes close on the string, never off it, the arm leaning on each beat's
  // first; and the whole run one gesture, driven on to its end where the phrase gathers, thrown in and let go where it falls.
  const shakes = new Map(); if (o.tremolo > 0) parts.forEach((p, k) => { if (!strings[k]) return; const l = p.notes, step = i => l[i + 1].on - l[i].on, quick = i => l[i + 1] && l[i + 1].key === l[i].key && step(i) > 0 && step(i) * plan.quarterAt(l[i].on) / Q < 0.2 && !l[i].join && !l[i].tied;
    for (let i = 0; i < l.length; ++i) { let j = i; while (quick(j)) ++j; if (j - i < 3) { i = j; continue; }
      const long = clip((j - i - 3) / 8, 0, 1), grows = energyAt(l[j].on) >= energyAt(l[i].on);
      for (let m = i; m <= j; ++m) { const x = (m - i) / (j - i), b = bars[barOf(l[m].on)], lean = (l[m].on - b.on) % b.beat === 0; shakes.set(l[m], { lean, wave: long * (grows ? 0.95 * x ** 1.5 - 0.4 : 0.4 - 0.8 * x ** 0.7), length: m < j ? Math.round(0.92 * step(m)) : l[m].length }); } i = j; } });
  parts.forEach((p, k) => { if (!strings[k]) return; const line = p.notes;
    line.forEach((n, i) => { if (alone(n.on) && p.solo) return; const b = bars[barOf(n.on)], f = phraseAt(n.on), before = line[i - 1], next = line[i + 1], sec = n.length / Q * plan.quarterAt(n.on), x = n.on - b.on, down = x === 0, onBeat = x % b.beat === 0, e = energyAt(n.on);
      const last = !next || next.on >= f.end, rest = !next || next.on - n.on - n.length > b.beat / 2, leap = Math.max(next ? Math.abs(next.key - n.key) : 0, before && !before.join ? Math.abs(n.key - before.key) : 0), slurred = n.join || before && before.join, top = Math.abs(n.on - f.climax) < 1 || n.on < f.climax && n.on + n.length > f.climax;
      n.energy = e + (down ? 0.2 : onBeat ? 0.08 : -0.15) * (1 - b.storm / 2) * (sec < 0.6 ? 1 : 0);  // (good and bad notes: a stroke of the strong arm and the one that answers it)
      n.bow = last && (f.rests || rest) ? "detache, fading" : b.echo < 0 ? "flautando, whispered" : top ? (sec > 0.5 ? "grand detache, growing" : "marcato, pressing") : start.has(n.on) ? (sec > 0.5 ? "detache lance, ringing" : "martele, thrown") : slurred ? (sec > 0.35 ? "grand detache, growing" : "own")
        : sec > 0.7 ? (n.on < f.climax && e > -0.2 ? "grand detache, growing" : "detache lance, ringing") : b.storm > 0.3 && sec < 0.3 ? (onBeat ? "marcato, pressing" : "own") : sec > 0.16 ? (down && e > 0 ? "martele, thrown" : leap > 4 || e < -0.25 ? "brushed, lifted" : onBeat ? "detache lance, ringing" : e > 0.45 ? "marcato, pressing" : "brushed, lifted") : onBeat ? (e > 0.3 ? "martele, thrown" : "detache lance, ringing") : e > 0.5 ? "marcato, pressing" : leap > 4 ? "brushed, lifted" : "own";
      const size = much * Math.max(clip(b.storm, 0, 1), o.brisk + (1 - o.brisk) * clip((b.beat / Q * plan.quarterAt(b.on) - 0.57) / 0.53, 0, 1)); n.depth = Math.min(1, size);
      const near = (a, before, after) => n.on >= a - before - 1 && n.on < a + after - 1, telling = n.bow === "detache, fading" || last || n.bow !== "own" && (near(f.on, 0, b.beat / 2) || near(f.climax, b.beat, b.beat / 2) || onBeat && leap > 7);
      if (o.still > 0 && size < 1 && !telling) { n.bow = "tenuto, still"; n.depth = 1; n.energy = 0.4 * energyAt(b.on); }
      const shake = b.echo < 0 ? null : shakes.get(n); if (shake) n.bow = shake.lean ? "measured tremolo, leaning" : "measured tremolo, driven", n.depth = 1, n.length = shake.length, n.energy = (0.5 * energyAt(b.on) + shake.wave + (shake.lean ? 0.15 : 0)) / Math.max(0.3, size);
      n.energy = clip(size * n.energy, -1, 1);
      n.velocity = clip(n.velocity + 12 * n.energy, 30, 122);
      if (hooks.has(n)) { n.depth = n.bow === "tenuto, still" ? 0.5 : n.depth; n.bow = hooks.get(n); if (n.bow === "slurred staccato, pricked") n.depth = 1, n.velocity = clip(n.velocity + 6, 30, 122); if (n.stop) n.length -= n.stop; delete n.stop; }
      if (rocks.has(n)) n.bow = rocks.get(n), n.depth = 1;
      if (pulse.get(n)) { n.bow = pulse.get(n); n.depth = 1; }
      if (n.bow === "detache, fading" && next && !n.tied && !n.join) n.length = Math.max(1, Math.round(n.length * (1 - n.depth * (sec > 1.2 ? 0.1 : 0.28))));  // (a short end, and the string rings)
      if (n.bow === "brushed, lifted" && next && !n.join) n.length = Math.max(1, Math.round(n.length * (1 - 0.2 * n.depth))); }); });
}
// A suspension is one gesture of two friends: the held note grows into the clash (a line on the part's volume, about 2 dB up and back again), the other strikes against it and
// means it, and it gives way softly, under the same bow or breath. The held note is not ornamented. `found` goes to the continuo player, who waits for the resolution.
function suspend(parts, kept, o) {
  const swells = parts.map(() => []), found = o.held;
  for (const s of found) { const p = parts[s.part], n = p.notes.find(n => n.on === s.on), r = p.notes.find(n => n.on === s.resolve); if (!n || !r || !p.single) continue;
    n.tied = n.join = true; n.velocity += 2 * o.friends; r.velocity -= 3 * o.friends; for (const b of s.by) { const m = parts[b.part].notes.find(m => m.on === s.clash && m.key === b.key); if (m && !m.leaned) m.leaned = true, m.velocity += 4 * o.friends; }
    const top = 12 * Math.min(1.5, o.friends), line = swells[s.part], from = Math.max(s.on, line.length ? line[line.length - 1][0] + 1 : 0), put = (at, v) => { const x = Math.round(100 + v); if (at > from - 1 && (!line.length || line[line.length - 1][1] !== x)) line.push([Math.round(at), x]); };
    for (let at = from; at < s.clash; at += 30) put(at, top * (1 - Math.cos(Math.PI * (at - from) / Math.max(1, s.clash - from))) / 2); for (let at = s.clash; at <= s.resolve; at += 30) put(at, top * (1 + Math.cos(Math.PI * (at - s.clash) / (s.resolve - s.clash))) / 2); put(s.resolve, 0); }
  return { swells, found };
}

function perform(song, options = {}) {
  const o = { seed: 1, ornaments: 1, divisions: 1, cadenza: "auto", slurs: 1, weights: 1, friends: 1, bows: 1, brisk: 0.75, still: 1, portato: 1, bariolage: 1, hooked: 1, pricked: 1, tremolo: 1, manner: "baroque", ...options }, added = [], parts = read({ ...song, parts: song.parts.map(p => ({ ...p, notes: p.notes.slice().sort((a, b) => a.on - b.on || a.key - b.key) })) }); let now = song;
  for (const p of parts) p.notes = p.notes.map(n => ({ velocity: 80, ...n }));
  o.uneven = o.friends > 0 ? inequality(song, o) : [];  // (from the written notes, before the ornaments)
  // (the cadenza first: its place is read from the written notes, and its notes take no more ornaments)
  if (o.cadenza) now = playCadenza(song, parts, o, added);
  if (o.friends > 0) o.held = HEARD({ ...now, parts: parts.map(p => ({ ...p, continuo: song.parts[p.k].continuo })) });
  const free = added.find(a => a.kind === "cadenza"), inside = n => free && n.on >= free.on && n.on < free.on + free.ticks + 4 * Q, kept = parts.map(p => p.notes.filter(n => p.solo && inside(n)));
  if (o.weights > 0) weigh(now, parts.map((p, k) => ({ ...p, notes: p.notes.filter(n => !kept[k].includes(n)) })), o);
  parts.forEach((p, k) => { p.notes = p.notes.filter(n => !kept[k].includes(n)); });
  const slurs = o.slurs > 0 ? slur(now, parts, o) : 0, held = o.friends > 0 ? suspend(parts, kept, o) : null;
  if (o.ornaments > 0 || o.divisions > 0) ornament(now, parts, o, added);
  parts.forEach((p, k) => { p.notes = p.notes.concat(kept[k]).sort((a, b) => a.on - b.on); }); let plan = null;
  if (o.friends > 0 && parts.some(p => p.notes.length)) ({ song: now, plan } = befriend(now, parts, o, added));
  parts.forEach((p, k) => { p.notes.forEach((n, i) => { const next = p.notes[i + 1]; if (n.join && !parts[k].sung && next && next.key !== n.key && next.on > n.on && Math.abs(next.on - n.on - n.length) <= 20) n.length = next.on - n.on + 20; });
    p.notes = p.notes.map(n => ({ on: Math.round(n.on), length: Math.max(1, Math.round(n.length)), key: n.key, velocity: Math.round(clip(n.velocity, 1, 127)), ...(n.word ? { word: n.word } : {}), ...(n.bow ? { bow: n.bow, depth: Math.round(n.depth * 100) / 100, energy: Math.round(n.energy * 100) / 100 } : {}) })).sort((a, b) => a.on - b.on || a.key - b.key || b.length - a.length).filter((n, i, all) => !i || all[i - 1].on !== n.on || all[i - 1].key !== n.key);  // (two hands on one key: one stroke)
    const last = new Map(); for (const n of p.notes) { const b = last.get(n.key); if (b && b.on + b.length > n.on) b.length = Math.max(1, n.on - b.on); last.set(n.key, n); } });
  added.sort((a, b) => a.on - b.on); return { ...now, parts: song.parts.map((p, k) => p.continuo ? p : { ...p, notes: parts[k].notes, ...(held && held.swells[k].length ? { swell: held.swells[k] } : {}) }), ...(held ? { suspensions: held.found } : {}), added, slurs, plan };
}

// --- A band for a piece: a scoring that a composer wrote, drawn by how often it was used (group: a name in PLAYERS_DATA.instruments.groups).
function drawBand(group, rng) {
  const s = DATA.instruments.groups[group].scorings, total = s.reduce((a, x) => a + x[1], 0); let u = rng.unit() * total; for (const [parts, n] of s) if ((u -= n) <= 0) return { ...parts }; return { ...s[0][0] };
}
return { perform, inequality, drawBand, makeRng, streamRng, features, findKey, metersOf, strength, run, softmax, read };
})();
if (typeof module !== "undefined") module.exports = Players;
