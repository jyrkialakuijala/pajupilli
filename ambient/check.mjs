// Checks the ambient synthesizer's engine in node: node check.mjs [tune|sound|wish|travel ...] (all, without a name).
// -wav=PATH -secs=N -set=name:value,... renders a file instead; -guide=FILE lets the guidance (GUIDANCE.md) in it lead, to its end.
import { readFileSync, writeFileSync } from "node:fs";
import { readGuide, guideTables, guideLine, giveGuide } from "./guide.mjs";
const module = new WebAssembly.Module(readFileSync(new URL("build/engine.wasm", import.meta.url)));
export const NAMES = "steps spectral bright hollow vowel shimmer width breath register density pace flute bass space grains grainSize scatter vibrato progress chordTime bridge electric calm tense wave restless adventure volume bloom arcTime follow virtual overtone".split(" ");
export const TONES_FILE = new URL("tones.bin", import.meta.url);
const FS = 48000, HEAD = 12, PER = 6, VOICES = 16, PLACES = 22, TONES = 48;
let failed = 0;
const ok = (good, text) => { console.log((good ? "ok    " : "FAIL  ") + text); if (!good) ++failed; };
export function engine(a = 1, b = 2, set = {}, hold = []) {
  const imports = {};
  for (const i of WebAssembly.Module.imports(module)) (imports[i.module] ||= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(module, imports).exports; e._initialize?.(); 
  const params = () => new Float32Array(e.memory.buffer, e.am_params(), NAMES.length);
  set = { bloom: .7, ...set };
  for (const k in set) params()[NAMES.indexOf(k)] = set[k];
  const tones = readFileSync(TONES_FILE), at = e.am_space(tones.length); new Uint8Array(e.memory.buffer, at, tones.length).set(tones); e.am_tones();
  e.am_init(a, b);
  for (const k of hold) new Uint8Array(e.memory.buffer, e.am_held(), PLACES)[NAMES.indexOf(k)] = 1;
  return { e, params, view: () => new Float32Array(e.memory.buffer, e.am_view(), HEAD + PER * VOICES + 10 + TONES),
    render(secs, each) { const n = Math.round(secs * FS / 128), L = new Float32Array(n * 128), R = new Float32Array(n * 128);
      for (let i = 0; i < n; ++i) { e.am_render(128); const o = new Float32Array(e.memory.buffer, e.am_out(), 256); L.set(o.subarray(0, 128), i * 128); R.set(o.subarray(128), i * 128); if (each && i % 375 === 0) each(i / 375); }
      return [L, R]; } };
}
export const db = x => 20 * Math.log10(x + 1e-12), rms = x => Math.sqrt(x.reduce((s, v) => s + v * v, 0) / x.length);
// The strongest pitch near hz: the phase's advance of a windowed sine transform between two places.
export function pitch(x, hz) {
  const n = 24000, hop = 480, part = (at, f) => { let c = 0, s = 0; for (let i = 0; i < n; ++i) { const w = .5 - .5 * Math.cos(2 * Math.PI * i / n), p = 2 * Math.PI * f * i / FS; c += w * x[at + i] * Math.cos(p); s -= w * x[at + i] * Math.sin(p); } return [c, s]; };
  let best = 0, f = hz; const at = x.length - n - hop - 1;
  for (let c = -60; c <= 60; c += 4) { const g = hz * 2 ** (c / 1200), [a, b] = part(at, g), m = a * a + b * b; if (m > best) best = m, f = g; }
  const [a, b] = part(at, f), [c, d] = part(at + hop, f); let turn = Math.atan2(d, c) - Math.atan2(b, a) - 2 * Math.PI * f * hop / FS; turn -= 2 * Math.PI * Math.round(turn / 2 / Math.PI);
  return f + turn * FS / hop / 2 / Math.PI;
}
// The pitch's swing at 4 .. 7 Hz, cents either way: the phase of a short sine transform every 5 ms, the strongest rate in 1 s windows.
function swing(x, hz, low = hz) {
  const n = low < 200 ? 6000 : 1920, t = []; let was = null;
  for (let at = 0; at + n < x.length; at += 240) { let c = 0, s = 0; for (let i = 0; i < n; ++i) { const w = .5 - .5 * Math.cos(2 * Math.PI * i / n), p = 2 * Math.PI * hz * (at + i) / FS; c += w * x[at + i] * Math.cos(p); s -= w * x[at + i] * Math.sin(p); }
    const a = Math.atan2(s, c); if (was !== null) { let d = a - was; d -= 2 * Math.PI * Math.round(d / 2 / Math.PI); t.push(1200 * Math.log2(1 + d * FS / 240 / 2 / Math.PI / hz)); } was = a; }
  let best = 0; for (let f = 4; f <= 7; f += .25) { let sum = 0, k = 0; for (let a = 0; a + 200 <= t.length; a += 40, ++k) { const m = t.slice(a, a + 200).reduce((s, v) => s + v, 0) / 200; let c = 0, s = 0; for (let i = 0; i < 200; ++i) { const h = 1 - Math.cos(2 * Math.PI * i / 200); c += h * (t[a + i] - m) * Math.cos(2 * Math.PI * f * i / 200); s += h * (t[a + i] - m) * Math.sin(2 * Math.PI * f * i / 200); } sum += Math.hypot(c, s) / 100; } best = Math.max(best, sum / k); }
  return best;
}
const CRESTS = (x, deep) => { let n = 0, lo = x[0], hi = x[0], up = true; for (const v of x) { if (up) { if (v > hi) hi = v; else if (v < hi - deep) { ++n; up = false; lo = v; } } else if (v < lo) lo = v; else if (v > lo + deep) { up = true; hi = v; } } return n; };
const CELLO = (b => { for (let i = 0; i < b.readUInt32LE(4); ++i) if ((b.readUInt32LE(8 + 20 * i) & 255) === 30) return true; return false; })(readFileSync(TONES_FILE));
const climbing = (cues, seed, secs) => { const m = engine(seed, 9), notes = [], high = [], glow = []; giveGuide(m.e, guideTables(readGuide(cues))); m.e.am_play(1);
      const [L] = [Float32Array.from((function* () { for (let b = 0; b < 375 * secs; ++b) { const [x] = m.render(128 / FS), t = b * 128 / FS, hz = m.e.am_climb(0); yield* x; if (hz) { notes.push({ t, hz, sharp: m.e.am_climb(3) }); } if (b % 75 === 0) { const v = m.view(), p = []; for (let i = 0; i < 14; ++i) if (v[12 + 6 * i + 5]) p.push(Math.log2(v[12 + 6 * i + 2])); for (let i = 0; i < 4; ++i) { const h = m.e.am_section(i); if (h) p.push(Math.log2(h)); } high.push([t, p.reduce((a, x) => a + x, 0) / (p.length || 1)]); glow.push([t, m.e.am_climb(2)]); } } })())]; return { L, notes, high, glow }; };
const mean = (x, a, b) => { const y = x.filter(([t]) => t >= a && t < b).map(p => p[1]); return y.reduce((s, v) => s + v, 0) / y.length; };
const tests = {
  load() {  // (what each part costs: processor time, % of real time)
    for (const [name, set] of [["pads", { flute: 0, bass: 0, grains: 0 }], ["and flute", { flute: 1, bass: 0, grains: 0 }], ["and contrabass", { flute: 0, bass: 1, grains: 0 }], ["and grains", { flute: 0, bass: 0, grains: 1 }], ["electronic", { flute: 1, bass: 1, grains: .5, electric: 1, density: 1 }], ["full pads", { flute: 0, bass: 0, grains: 0, density: 1, pace: 1 }]]) {
      const m = engine(7, 7, set); m.e.am_play(1); m.render(6); const t = process.cpuUsage(); m.render(12); console.log(`      ${name}: ${(process.cpuUsage(t).user / 1.2e5).toFixed(1)} %`);
    }
  },
  tune() {
    for (const [kind, name, list, limit] of [[1, "flute", [300, 392.7, 523, 741, 1010], 15], [2, "contrabass", [44, 61.3, 78, 97], 15], [3, "cello", [98, 147, 220, 330], 15]].filter(x => x[0] < 3 || CELLO))
      for (const hz of list) {
        const m = engine(3, hz, { flute: 0, bass: 0, volume: .8 }); m.e.am_play(1); m.e.am_only(kind, hz);
        m.render(1.8); let L; const h = kind === 2 && hz < 70 ? 2 : 1, c = [0, 1, 2, 3, 4].map(() => { [L] = m.render(.55); return 1200 * Math.log2(pitch(L, h * hz) / h / hz); }).sort((a, b) => a - b)[2];  // (the median of five: a bow's turn has no pitch)
        ok(Math.abs(c) < limit, `${name} at ${hz} Hz: ${c.toFixed(1)} cents, ${db(rms(L)).toFixed(1)} dB`);
      }
  },
  sound() {
    for (const [name, set] of [["the first sound", {}], ["everything", { bloom: 1, grains: 1, density: 1, pace: 1, flute: 1, bass: 1, bright: 1, space: 1, breath: 1, shimmer: 1 }]]) {
      const m = engine(7, 7, set, ["density", "pace"]); m.e.am_play(1); const t = process.cpuUsage(), [L, R] = m.render(40), used = process.cpuUsage(t), cpu = used.user / 4e5, tail = L.subarray(10 * FS), tr = R.subarray(10 * FS);
      let peak = 0, jump = 0; for (let i = 1; i < tail.length; ++i) { peak = Math.max(peak, Math.abs(tail[i])); jump = Math.max(jump, Math.abs(tail[i] - tail[i - 1])); }
      const level = db(rms(tail)), secs = []; for (let s = 10; s < 40; ++s) secs.push(db(rms(L.subarray(s * FS, (s + 1) * FS))));
      ok(L.every(Number.isFinite) && R.every(Number.isFinite), `${name}: finite`);
      ok(level > -30 && level < -12 && peak < .95, `${name}: ${level.toFixed(1)} dB (right ${db(rms(tr)).toFixed(1)}), peak ${peak.toFixed(2)}, seconds ${Math.min(...secs).toFixed(1)} .. ${Math.max(...secs).toFixed(1)} dB`);
      ok(cpu < 50, `${name}: ${cpu.toFixed(1)} % of real time`);
    }
  },
  wish() {
    const mean = [];
    for (const w of [0, .5, 1]) { let s = 0, n = 0; for (const seed of [1, 2, 3]) { const m = engine(seed, 5, { calm: w, tense: w, progress: 0, grains: 0, restless: 0, pace: 1, flute: 0, bass: 0 }); m.e.am_play(1); m.render(50, t => { if (t > 15) s += m.view()[2], ++n; }); } mean.push(s / n); }
    ok(mean[0] < mean[1] - .1 && mean[1] < mean[2] - .1, `the chord's tension for wishes 0, 0.5, 1: ${mean.map(x => x.toFixed(2)).join(", ")}`);
  },
  progress() {  // the chords: does the tension rise on the 5 and fall on the 1, and do the voices follow the chord?
    const wish = [0, 0, 0, 0], got = [0, 0, 0, 0], n = [0, 0, 0, 0]; let inside = 0, all = 0, was = -1, last = null;
    for (const seed of [1, 2, 3]) { const m = engine(seed, 3, { progress: 1, chordTime: .3, restless: 0, calm: 0, tense: 1, adventure: .2, pace: .6, density: .6, bloom: .8 }); m.e.am_play(1);
      m.render(60, t => { const v = m.view(), c = v[10]; if (t > 14 && c !== was && last && was >= 0) { wish[was] += last[3]; got[was] += last[2]; ++n[was];
          const tones = Array.from(last.slice(109, 109 + last[108]), Math.abs); for (let i = 0; i < 14; ++i) { const x = last.slice(12 + 6 * i, 18 + 6 * i); if (x[5]) { ++all; if (tones.some(h => Math.abs(1200 * Math.log2(h / x[2])) < 5)) ++inside; } } }
        was = c; last = v.slice(); }); was = -1; last = null; }
    const g = got.map((x, i) => x / n[i]); ok(g[1] > g[2] + .2 && g[1] > g[0], `2-5-1-1, the tension at each chord's end: ${g.map(x => x.toFixed(2)).join(", ")}`);
    ok(inside / all > .8, `pads on the chord's notes at its end: ${(100 * inside / all).toFixed(0)} %`);
  },
  bloom() {  // the contrabass alone, grown to all and back
    const m = engine(4, 3, { bloom: 0, pace: .7, grains: .6, restless: 0 }), count = () => { const v = m.view(); let p = 0; for (let i = 0; i < 14; ++i) p += v[12 + 6 * i + 5]; return [p, v[12 + 84 + 5], v[12 + 90 + 5], m.params()[NAMES.indexOf("bloom")]]; };
    m.e.am_play(1); const [L] = m.render(12); const a = count(); m.e.am_stage(1, 14); m.render(28); const b = count(); m.e.am_stage(3, 10); const [M] = m.render(36); const c = count();
    ok(a[0] === 0 && a[1] === 0 && db(rms(L.subarray(4 * FS))) > -32, `alone: ${a[0]} pads, ${db(rms(L.subarray(4 * FS))).toFixed(1)} dB`); ok(b[0] >= 4 && b[3] === 1, `grown: ${b[0]} pads`); ok(c[0] === 0 && c[1] === 0 && c[3] === 0, `back: ${c[0]} pads, ${db(rms(M.subarray(30 * FS))).toFixed(1)} dB`);
  },
  grains() {  // the grains' pitch: over a still chord, the energy near its notes' harmonics against that between them
    const m = engine(2, 8, { progress: 1, chordTime: 1, restless: 0, grains: 1, grainSize: .8, bloom: 1, space: .2, density: 0, steps: 8.19, spectral: 0, flute: 1, bass: 1 }); m.e.am_play(1); let near = 0, n = 0;
    m.render(40, t => { const v = m.view(); if (t > 12 && v[9] > 0) { ++n; near += Array.from(v.slice(109, 109 + v[108]), Math.abs).some(h => Math.abs(1200 * Math.log2(h / v[9])) < 2) ? 1 : 0; } }); ok(n > 10 && near / n > .95, `grains aimed at the chord's notes: ${near} of ${n}`);
  },
  vibrato() {
    for (const [kind, name, hz] of [[1, "flute", 523], [2, "contrabass", 73.4], [2, "contrabass", 147]]) { const depth = []; for (const v of [0, .5, 1]) { const m = engine(1, 5, { vibrato: v }); m.e.am_play(1); m.e.am_only(kind, hz); m.render(1.8); const [L] = m.render(2); depth.push(swing(L, kind === 2 ? 5 * hz : hz, hz)); }
      ok(depth[1] > depth[0] + 1.5 && depth[2] > depth[1] + 1.5 && depth[2] < 45, `${name} at ${hz} Hz, vibrato 0, 0.5, 1: +-${depth.map(x => x.toFixed(0)).join(", ")} cents`); }
  },
  bridge() {  // the bow by the bridge: more overtones, the same note (8 .. 20 times the pitch against 1 .. 7)
    for (const hz of [45, 58, 82]) { const got = []; for (const b of [0, 1]) { const m = engine(1, 5, { bridge: b, vibrato: 0 }); m.e.am_play(1); m.e.am_only(2, hz); m.render(1.5); const [L] = m.render(1.5), five = [L, ...Array.from({ length: 4 }, () => m.render(1.5)[0])].map(x => 1200 * Math.log2(pitch(x, 3 * hz) / 3 / hz)).sort((a, b) => a - b); let lo = 0, hi = 0; for (let k = 1; k <= 20; ++k) { let best = 0; for (const d of [-1.5, -.75, 0, .75, 1.5]) { let c = 0, s = 0; const w = 2 * Math.PI * (k * hz + d) / FS; for (let i = 0; i < 48000; ++i) { const h = 1 - Math.cos(2 * Math.PI * i / 48000); c += h * L[i] * Math.cos(w * i); s += h * L[i] * Math.sin(w * i); } best = Math.max(best, c * c + s * s); } if (k < 8) lo += best; else hi += best; } got.push([10 * Math.log10(hi / lo), db(rms(L)), five[2]]); }
      ok(got[1][0] > got[0][0] + 8 && Math.abs(got[1][2] - got[0][2]) < 15, `contrabass ${hz} Hz, usual place and bridge: overtones ${got.map(g => g[0].toFixed(1)).join(", ")} dB, level ${got.map(g => g[1].toFixed(1)).join(", ")} dB, ${got.map(g => g[2].toFixed(0)).join(", ")} cents`); }
    const over = [0, .5, .75, 1].map(bright => { const m = engine(1, 5, { bridge: 0, vibrato: 0, bright }); m.e.am_play(1); m.e.am_only(2, 58); m.render(1.5); const [L] = m.render(1.5); let d = 0, e = 0; for (let i = 1; i < L.length; ++i) d += (L[i] - L[i - 1]) ** 2, e += L[i] ** 2; return Math.sqrt(d / e) * FS / 2 / Math.PI; });
    ok(over.every((x, i) => !i || x > over[i - 1] * (i > 1 ? 1.1 : .98)), `contrabass, clean to brighter: ${over.map(x => x.toFixed(0)).join(", ")} Hz`);
  },
  plane() {  // the two axes: who plays the solos, and pads against grains
    const run = set => { const m = engine(6, 3, { bloom: 1, restless: 0, pace: .7, bass: 1, flute: 1, ...set }); m.e.am_play(1); let f = 0, b = 0, n = 0; const [L] = m.render(24, t => { const w = m.view()[11]; f += w & 1; b += w >> 1; ++n; }), x = L.subarray(8 * FS); let hi = 0, sum = 0; for (let i = 1; i < x.length; ++i) hi += (x[i] - x[i - 1]) ** 2, sum += x[i] ** 2; return { f: f / n, b: b / n, level: db(rms(x)), bright: Math.sqrt(hi / sum) * FS / 2 / Math.PI, peak: x.reduce((a, v) => Math.max(a, Math.abs(v)), 0) }; };
    const text = r => `synth plays ${(100 * r.f).toFixed(0)} % of the lead, ${(100 * r.b).toFixed(0)} % of the bass, ${r.level.toFixed(1)} dB, peak ${r.peak.toFixed(2)}, ${r.bright.toFixed(0)} Hz`;
    const [a, b, g] = [{ electric: 0, grains: 0 }, { electric: 1, grains: 0 }, { electric: .5, grains: 1 }].map(run), fine = r => r.level > -27 && r.level < -14 && r.peak < .95;
    ok(a.f === 0 && a.b === 0 && fine(a), `orchestral, pads: ${text(a)}`); ok(b.f > .7 && b.b > .7 && fine(b), `electronic, pads: ${text(b)}`); ok(fine(g), `granular: ${text(g)}`);
  },
  orchestra() {  // the pads of its players: in tune, as loud as the electronic ones, brighter when asked; the mallets alone; who plays
    const base = { flute: 0, bass: 0, restless: 0, bloom: .7, density: .6, electric: 0, grains: 0, space: 0, progress: 1, chordTime: .3 }, names = "strings horn bassoon clarinet oboe sax flute reedorgan choir trumpet tuba trombone vibraphone marimba xylophone glockenspiel celesta harp kalimba bells castanets woodblock aah eeh uuh ooh iih yyh pizzicato musicbox cello piccolo altoflute bassflute timpani cymbals section".split(" ");
    const run = (set, plays, seed = 4) => { const m = engine(seed, 5, { ...base, ...set }); if (plays) { const p = new Uint8Array(m.e.memory.buffer, m.e.am_players(), 38); p.fill(0); for (const n of plays) p[names.indexOf(n)] = 1; }
      m.e.am_play(1); const seen = new Set(); let g = 0, k = 0; const [L] = m.render(30, () => { const v = m.view(); for (let i = 0; i < 38; ++i) if (v[157 + Math.floor(i / 20)] >> (i % 20) & 1) seen.add(names[i]); ++k; }), x = L.subarray(10 * FS); let hi = 0, e = 0; for (let i = 1; i < x.length; ++i) hi += (x[i] - x[i - 1]) ** 2, e += x[i] ** 2; return { seen: [...seen], level: db(rms(x)), hz: Math.sqrt(hi / e) * FS / 2 / Math.PI, m }; };
    const a = run({ bright: .1 }), b = run({ bright: 1 }), s = run({ electric: 1 }), g = run({ grains: 1, electric: 0 }), sung = run({}, ["aah", "eeh", "uuh", "ooh", "iih", "yyh"]);
    ok(a.seen.length >= 5 && !a.seen.includes("trombone") && !a.seen.includes("aah"), `clean: ${a.seen.join(" ")}, ${a.level.toFixed(1)} dB, ${a.hz.toFixed(0)} Hz`);
    ok(b.hz > 1.4 * a.hz, `bright: ${b.level.toFixed(1)} dB, ${b.hz.toFixed(0)} Hz`); ok(Math.abs(a.level - s.level) < 3.5, `electronic: ${s.level.toFixed(1)} dB`);
    ok(g.seen.some(n => /phone|marimba|celesta|harp|pizz|music/.test(n)) && g.level > -27, `granular: ${g.seen.join(" ")}, ${g.level.toFixed(1)} dB`); ok(sung.seen.length >= 3 && sung.level > -27, `singers alone: ${sung.seen.join(" ")}, ${sung.level.toFixed(1)} dB`);
  },
  swells() {  // crescendo and decrescendo: wide, without steps, now together and now each on its own
    const m = engine(6, 5, { electric: 0, bloom: .7 }); m.e.am_play(1); let last = null, step = 0, lo = 9, hi = -9, joint = 0, apart = 0; const n = 24000;
    for (let b = 0; b < n; ++b) { m.e.am_render(128); const v = Array.from({ length: 39 }, (_, i) => m.e.am_swell(i)), mean = v.reduce((a, b) => a + b) / 39, sd = Math.sqrt(v.reduce((a, b) => a + (b - mean) ** 2, 0) / 39);
      if (last) for (let i = 0; i < 39; ++i) step = Math.max(step, Math.abs(v[i] - last[i])); last = v; lo = Math.min(lo, ...v); hi = Math.max(hi, ...v); joint += sd < .1; apart += sd > .35; }
    ok(5.5 * (hi - lo) > 8 && 5.5 * step < .05 && joint > .1 * n && apart > .1 * n, `swells: ${(5.5 * (hi - lo)).toFixed(1)} dB, at most ${(5.5 * step).toFixed(4)} dB a block; together ${(100 * joint / n).toFixed(0)} % of the time, each on its own ${(100 * apart / n).toFixed(0)} %`);
  },
  follow() {  // the steps that follow the players: they change, for less roughness, and no sounding note jumps
    const names = "strings horn bassoon clarinet oboe sax flute reedorgan choir trumpet tuba trombone".split(" ");
    for (const [who, set] of [["all", {}], ["clarinet", {}], ["strings reedorgan", {}], ["electronic", { electric: 1, spectral: 1 }]]) {
      const m = engine(3, 9, { electric: 0, bloom: .8, restless: 0, progress: 1, chordTime: .2, follow: 1, steps: 8.19, ...set });
      if (who !== "all" && who !== "electronic") { const p = new Uint8Array(m.e.memory.buffer, m.e.am_players(), 38); p.fill(0); for (const w of who.split(" ")) p[names.indexOf(w)] = 1; }
      m.e.am_play(1); const seen = []; let gain = 0, k = 0, worst = 0, was = null; for (let b = 0; b < 375 * 45; ++b) { m.e.am_render(128); const v = m.view().slice(12, 108), s = m.view()[4].toFixed(2); if (seen[seen.length - 1] !== s) seen.push(s); if (b > 4000) gain += m.e.am_gain(), ++k;
        if (was) for (let i = 0; i < 14; ++i) if (v[6 * i + 3] > .1 && was[6 * i + 3] > .1 && was[6 * i + 2] > 0) worst = Math.max(worst, Math.abs(1200 * Math.log2(v[6 * i + 2] / was[6 * i + 2]))); was = v; }
      ok(seen.length >= 2 && gain / k > 0 && worst < 1, `follow, ${who}: ${seen.join(" ")} steps, ${(100 * gain / k).toFixed(0)} % less rough than 8.19, a sounding note moves at most ${worst.toFixed(2)} cents a block`); }
  },
  virtual() {  // the classic virtual pitch: the chord's notes on the root's harmonics; the overtone one: the pads' overtones there, their grounds not
    const m = engine(4, 5, { virtual: 1, progress: 1, chordTime: 1, restless: 0, bloom: .8, steps: 8.19, flute: 0 }), near = []; m.e.am_play(1); m.render(24, t => { const v = m.view(), root = -v.slice(109, 109 + v[108]).find(x => x < 0); if (t > 10) for (let i = 0; i < 14; ++i) if (v[12 + 6 * i + 5] && v[12 + 6 * i + 3] > .5) { let h = v[12 + 6 * i + 2] / root * 16; while (h < 16) h *= 2; while (h >= 32) h /= 2; near.push(Math.abs(1200 * Math.log2(h / Math.round(h)))); } });
    near.sort((a, b) => a - b); ok(near.length > 20 && near[Math.floor(.75 * near.length)] < 3, `virtual pitch: ${near.length} looks at notes, three quarters within ${near[Math.floor(.75 * near.length)].toFixed(1)} cents of a harmonic of the root`);
    const near2 = overtone => { const off = [], ground = []; for (const seed of [1, 2]) { const m = engine(seed, 5, { overtone, electric: 1, spectral: 0, progress: 1, chordTime: 1, restless: 0, bloom: .8, density: .5, steps: 8.19, flute: 0, bass: 0, adventure: 0 }); m.e.am_play(1); m.render(26, t => { if (t < 10) return; const root = m.e.am_ground();
      for (let p = 0; p < 14; ++p) for (let k = 0; k < 8; ++k) { const h = m.e.am_partial(p, k) / root; if (h > 3 && h < 24) (k ? off : ground).push(Math.abs(1200 * Math.log2(h / Math.round(h)))); } }); } const mid = x => x.sort((a, b) => a - b)[x.length >> 1]; return [mid(off), mid(ground), off.length]; };
    const a = near2(0), b = near2(1); ok(a[2] > 100 && b[0] < 2 && a[0] > 3 * b[0] + 3 && Math.abs(a[1] - b[1]) < 12, `overtone virtual pitch: the pads' overtones ${a[0].toFixed(1)} cents from the root's harmonics without, ${b[0].toFixed(1)} with (${b[2]} looks); their grounds ${a[1].toFixed(1)}, ${b[1].toFixed(1)}`);
  },
  compose() {  // a composition: its length, its culmination, its end, its spikes at every size, its five slower lines
    for (const [length, peak, seed] of [[150, 100, 1], [100, 30, 2]]) { const m = engine(seed, 5, { bloom: .3 }); m.e.am_play(1); m.render(1); m.e.am_compose(length, peak); const line = [], places = [], scales = new Set(); let end = 0, jump = 0, was = null;
      const [L] = m.render(length + 6, t => { const v = m.view(), p = m.params(); line.push(p[NAMES.indexOf("bloom")]); if (v[159] === 2 && !end) end = t; if (!end) { places.push([...p.slice(1, 22)]); scales.add(v[4].toFixed(2)); if (was) for (let k = 1; k < 24; ++k) if (k !== 18) jump = Math.max(jump, Math.abs(p[k] - was[k])); was = [...p]; } });
      const top = line.indexOf(Math.max(...line)), span = Array.from({ length: 23 }, (_, k) => Math.max(...places.map(p => p[k])) - Math.min(...places.map(p => p[k]))).filter((_, k) => k !== 17).sort((a, b) => a - b), high = L.reduce((a, x) => Math.max(a, Math.abs(x)), 0);
      ok(Math.abs(top - peak) <= 5 && Math.abs(end - length) <= 2 && line[1] < .3 && scales.size >= 3 && span[11] > .25 && jump < .25 && high < .95, `composition of ${length} s: culmination at ${top} (asked ${peak}), over at ${end}, scales ${[...scales].join(" ")}, the middle knob ranges over ${span[11].toFixed(2)}, at most ${jump.toFixed(2)} a second, peak ${high.toFixed(2)}`); }
  },
  drums() {  // the roll into the culmination, the clash on it, rolls and rhythms among the grains; none if they are switched off
    const bit = (v, i) => v[157 + Math.floor(i / 20)] >> (i % 20) & 1, high = x => { let e = 0; for (let i = 1; i < x.length; ++i) e += (x[i] - x[i - 1]) ** 2; return db(Math.sqrt(e / x.length)); };
    for (const on of [1, 0]) { const m = engine(2, 5, { bloom: .3 }); if (!on) { const p = new Uint8Array(m.e.memory.buffer, m.e.am_players(), 38); p[34] = p[35] = p[36] = 0; } m.e.am_play(1); m.e.am_compose(60, 25); const cym = [], timp = [], out = [];
      for (let b = 0; b < 375 * 34; ++b) { const [L] = m.render(128 / FS); out.push(...L); const v = m.view(), t = b * 128 / FS; if (bit(v, 35)) cym.push(t); if (bit(v, 34)) timp.push(t); }
      const x = Float32Array.from(out), at = (a, b) => x.subarray(a * FS, b * FS), roll = timp.filter(t => t > 19.5 && t < 25).length, step = high(at(25, 25.5)) - high(at(24, 24.9)), top = x.reduce((a, v) => Math.max(a, Math.abs(v)), 0);
      ok(on ? cym.length === 1 && Math.abs(cym[0] - 25) < .02 && roll > 40 && step > 5 && db(rms(at(25, 26))) > db(rms(at(8, 14))) + 3 && top < .95 : !cym.length && !timp.length, `${on ? "drums" : "switched off"}: cymbals at ${cym.map(t => t.toFixed(2)).join(" ") || "none"} (culmination 25), ${roll} strokes of the roll into it, the highs ${step.toFixed(1)} dB up, level ${db(rms(at(8, 14))).toFixed(1)} -> ${db(rms(at(22, 24.9))).toFixed(1)} -> ${db(rms(at(25, 26))).toFixed(1)} -> ${db(rms(at(28, 30))).toFixed(1)} dB, peak ${top.toFixed(2)}`); }
    const m = engine(5, 5, { grains: 1, electric: 0, bloom: .8, restless: 0, progress: 1 }); m.e.am_play(1); const t = [], cpu = process.cpuUsage(); let peak = 0; for (let b = 0; b < 375 * 60; ++b) { const [L] = m.render(128 / FS); for (const v of L) peak = Math.max(peak, Math.abs(v)); if (bit(m.view(), 34)) t.push(b * 128 / FS); }
    const gaps = t.slice(1).map((v, i) => v - t[i]), fast = gaps.filter(g => g < .13).length, slow = gaps.filter(g => g >= .13 && g < 1.5).length; ok(fast > 30 && slow > 5 && peak < .95, `a minute of grains: ${t.length} timpani strokes, ${fast} in rolls, ${slow} in rhythms, peak ${peak.toFixed(2)}, ${(process.cpuUsage(cpu).user / 6e5).toFixed(0)} % of real time`);
  },
  climax() {  // the roll and the concert bass drum into a culmination that is orchestral and high in energy; hardly or not when it is electronic or low
    const bit = (v, i) => v[157 + Math.floor(i / 20)] >> (i % 20) & 1, low = x => { let y = 0, z = 0, e = 0; for (const v of x) y += .0105 * (v - y), z += .0105 * (y - z), e += z * z; return db(Math.sqrt(e / x.length)); }, seen = [];
    for (const [name, electric, solo] of [["orchestral and high", .1, 0], ["electronic", .95, 0], ["orchestral and low", .1, .65]]) for (const drum of [1, 0]) {
      const m = engine(3, 5, {}), p = new Uint8Array(m.e.memory.buffer, m.e.am_players(), 38); p[36] = drum; giveGuide(m.e, guideTables(readGuide(`0 solo=1,electronic=${electric},grains=.3,brightness=.5\n20 solo=${solo},tension=.9\n45 solo=.9`))); m.e.am_play(1); m.render(11); const out = [], timp = [], big = [];
      for (let b = 0; b < 375 * 14; ++b) { const [L] = m.render(128 / FS); out.push(...L); const v = m.view(), t = 11 + b * 128 / FS; if (bit(v, 34)) timp.push(t); if (bit(v, 36)) big.push(t); }
      const x = Float32Array.from(out), at = (a, b) => x.subarray((a - 11) * FS, (b - 11) * FS); seen.push({ name, drum, big, roll: timp.filter(t => t < 20.02).length, from: timp[0], low: low(at(20, 20.6)), before: db(rms(at(12, 13.5))), into: db(rms(at(18.5, 19.9))), hit: db(rms(at(20, 20.6))), peak: x.reduce((a, v) => Math.max(a, Math.abs(v)), 0) }); }
    for (let i = 0; i < 6; i += 2) { const [a, b] = seen.slice(i, i + 2); ok(a.peak < .95 && !b.big.length && (i ? !a.big.length || a.low - b.low < 4 : a.big.length === 1 && Math.abs(a.big[0] - 20) < .02 && a.roll > 60 && a.low - b.low > 5), `${a.name}: the bass drum at ${a.big.map(t => t.toFixed(2)).join(" ") || "none"} (culmination 20), under 80 Hz ${b.low.toFixed(1)} -> ${a.low.toFixed(1)} dB with it; the roll from ${a.from?.toFixed(1)}, ${a.roll} strokes; ${a.before.toFixed(1)} -> ${a.into.toFixed(1)} -> ${a.hit.toFixed(1)} dB, peak ${a.peak.toFixed(2)}`); }
  },
  rise() {  // a rising tension: an arpeggio that climbs in waves, from the root alone to sharper and sharper intervals, and higher pads and strings; none while the tension stays
    const run = climbing;
    const quick = [0, 0], up = [], flat = [], sharp = [[], [], [], []], first = []; let n = 0, climbs = 0, still = 0, peak = 0;
    for (const seed of [1, 2, 3]) { const text = (a, b) => `0 tension=${a},brightness=.4,electronic=.1,grains=.2,motion=.4,solo=.45\n10 tension=${a},solo=.45\n22 tension=${b},solo=.45\n30 solo=.45\n60 solo=.4,tension=${b}\n100 solo=.6`;
      const r = run(text(.1, 1), seed, 23), s = run(text(.3, .3), seed, 23), x = r.notes; still += s.notes.length; n += x.length; first.push(...x.slice(0, 3).map(q => q.sharp)); x.forEach((q, i) => { if (i && q.hz > x[i - 1].hz) ++climbs; if (q.t > 6 && q.t < 22) sharp[Math.floor((q.t - 6) / 4)].push(q.sharp); }); const a = x.filter(q => q.t < x[0].t + 3), z = x.filter(q => q.t > x[x.length - 1].t - 3); quick[0] += (a.length - 1) / (a[a.length - 1].t - a[0].t) / 3; quick[1] += (z.length - 1) / (z[z.length - 1].t - z[0].t) / 3; up.push(12 * (mean(r.high, 17, 23) - mean(r.high, 3, 8))); flat.push(12 * (mean(s.high, 17, 23) - mean(s.high, 3, 8))); for (const v of r.L) peak = Math.max(peak, Math.abs(v)); }
    const av = x => x.reduce((a, v) => a + v, 0) / x.length, way = sharp.map(av); ok(n > 90 && climbs / n > .6 && Math.max(...first) === 0 && way.every((v, i) => !i || v > way[i - 1]) && way[3] > .5 && quick[0] < 5 && quick[1] > 1.7 * quick[0] && still === 0 && av(up) > av(flat) + 2 && peak < .95, `a rising tension: ${n} notes in three rises, ${(100 * climbs / n).toFixed(0)} % upwards, ${quick.map(v => v.toFixed(1)).join(" -> ")} a second, beginning on the root; the intervals' sharpness every 4 s ${way.map(v => v.toFixed(2)).join(" -> ")}; no notes (${still}) while the tension stays; the harmony ${up.map(v => v.toFixed(1)).join(" ")} semitones up, else ${flat.map(v => v.toFixed(1)).join(" ")}; peak ${peak.toFixed(2)}`);
  },
  shade() {  // the climb's arpeggio by itself (with it minus without it): dark players first, brighter ones join, and its level against the rest stays about even
    const over = x => { const k = 1 - Math.exp(-2 * Math.PI * 2000 / FS); let a = 0, b = 0, hi = 0, all = 0; for (const v of x) { a += k * (v - a); b += k * (a - b); hi += (v - 2 * a + b) ** 2; all += v * v; } return 10 * Math.log10(hi / all); };
    for (const [electronic, seed] of [[.02, 1], [.02, 2], [.95, 1]]) {
      const [L, rest] = [0, 64].map(q => { const m = engine(seed, 9); giveGuide(m.e, guideTables(readGuide(`0 tension=.1,brightness=.4,electronic=${electronic},grains=0,motion=.4,solo=.5\n6 tension=.1,solo=.5\n16 tension=.8,solo=.4\n24 tension=1,solo=0\n34 solo=.5\n60 solo=.9`))); m.e.am_quietly(q); m.e.am_play(1); return m.render(24)[0]; });
      const alone = L.map((v, i) => v - rest[i]), at = (x, t) => x.subarray(t * FS, (t + 4) * FS), high = [8, 12, 16, 20].map(t => over(at(alone, t))), level = [8, 12, 16, 20].map(t => db(rms(at(alone, t))) - db(rms(at(rest, t))));
      ok(high[3] > high[0] + 8 && high[2] > high[0] + 4 && Math.min(...level) > -13 && Math.max(...level) < 1, `the climb at electronic ${electronic}: its share over 2 kHz every 4 s ${high.map(v => v.toFixed(1)).join(" -> ")} dB; its level against the rest ${level.map(v => v.toFixed(1)).join(" ")} dB`);
    }
  },
  glow() {  // the culmination: brighter, with a glitter; and back again
    const run = climbing;
    const share = x => { let y = 0, e = 0, all = 0; for (const v of x) y += .408 * (v - y), e += (v - y) ** 2, all += v * v; return 10 * Math.log10(e / all); };
    for (const electric of [.1, .95]) { const r = run(`0 tension=.2,brightness=.4,electronic=${electric},grains=.2,motion=.3,solo=.8\n20 solo=0,tension=.9\n26 solo=.3\n45 solo=.9,tension=.1`, 3, 40), at = (a, b) => share(r.L.subarray(a * FS, b * FS)), top = r.notes.filter(q => q.t >= 20 && q.t < 30); let high = 0; for (const v of r.L) high = Math.max(high, Math.abs(v));
      ok(top.length > 40 && Math.min(...top.slice(8).map(q => q.hz)) > 700 && mean(r.glow, 20, 24) > .85 && mean(r.glow, 36, 40) < .1 && at(20.5, 25) > at(8, 14) + 3 && high < .95, `the culmination, electronic ${electric}: ${top.length} notes of glitter, over 4 kHz ${at(8, 14).toFixed(1)} dB of all before, ${at(20.5, 25).toFixed(1)} on it, ${at(34, 39).toFixed(1)} after; glow ${mean(r.glow, 20, 24).toFixed(2)}, later ${mean(r.glow, 36, 40).toFixed(2)}; peak ${high.toFixed(2)}`); }
  },
  piccolo() {  // rare with the pads; short quick phrases, on the chord, among the grains
    const bit = v => v[158] >> 11 & 1; let seen = 0, n = 0; for (const seed of [1, 2]) { const m = engine(seed, 5, { bloom: .7, flute: 1, electric: 0, grains: 0, restless: 0 }); m.e.am_play(1); m.render(60, () => { ++n; seen += bit(m.view()); }); } ok(seen <= .05 * n, `with the pads: the piccolo ${(100 * seen / n).toFixed(1)} % of the time`);
    const m = engine(3, 5, { bloom: .8, flute: 0, electric: 0, grains: 1, restless: 0, progress: 1 }); m.e.am_play(1); const notes = []; let was = 0, peak = 0; for (let b = 0; b < 375 * 60; ++b) { const [L] = m.render(128 / FS); for (const v of L) peak = Math.max(peak, Math.abs(v)); const hz = m.e.am_piccolo(), t = b * 128 / FS; if (hz && hz !== was) { const v = m.view(), off = Math.min(...Array.from(v.slice(109, 109 + v[108]), x => Math.abs(1200 * Math.log2(Math.abs(x) / hz)))); notes.push({ t, hz, off, d: 0 }); } if (hz) notes[notes.length - 1].d += 128 / FS; was = hz; }
    const phrases = []; for (const x of notes) { const p = phrases[phrases.length - 1]; if (p && x.t - p[p.length - 1].t < 1) p.push(x); else phrases.push([x]); } const long = phrases.map(p => p[p.length - 1].t + p[p.length - 1].d - p[0].t).sort((a, b) => a - b), d = notes.map(x => x.d).sort((a, b) => a - b), on = notes.filter(x => x.hz < 2350);
    ok(phrases.length >= 5 && phrases.length <= 25 && long[long.length - 1] < 3.5 && d[d.length >> 1] < .15 && on.filter(x => x.off > 5).length < .1 * on.length && peak < .95, `among the grains: ${phrases.length} phrases a minute of ${phrases.map(p => p.length).join(" ")} notes, ${long[0].toFixed(1)} .. ${long[long.length - 1].toFixed(1)} s long, a note ${(1000 * d[d.length >> 1]).toFixed(0)} ms, ${Math.min(...notes.map(x => x.hz)).toFixed(0)} .. ${Math.max(...notes.map(x => x.hz)).toFixed(0)} Hz, ${on.filter(x => x.off > 5).length} of ${on.length} off the chord, peak ${peak.toFixed(2)}`);
  },
  landing() {  // the key and the end: a dissonance, its release, a dissonance, the home 10 s before the end, on pure harmonics of the tonic
    const release = [];  // (the roughness of one piece is much by chance: judged on the mean of four)
    for (const seed of [1, 2, 3, 4]) { const m = engine(seed, 5, { bloom: .3, steps: 8.19, electric: .2 }); m.e.am_play(1); m.render(1); const tonic = m.e.am_tonic(); m.e.am_compose(120, 45); const plan = new Float32Array(m.e.memory.buffer, m.e.am_plan(), 829).slice(826), out = new Float32Array(375 * 112 * 128), notes = [], bass = [], runs = [];
      const names = ["Neapolitan", "deceptive", "flat sixth", "diminished"]; for (let b = 0; b < 375 * 112; ++b) { const [L] = m.render(128 / FS); out.set(L, b * 128); const h = m.e.am_piccolo(); if (b > 375 * 45 && b < 375 * 48 && h && h !== runs[runs.length - 1]) runs.push(h); if (b % 75 === 0) { const v = m.view(), hz = []; for (let i = 0; i < 14; ++i) if (v[12 + 6 * i + 5] && v[12 + 6 * i + 3] > .1) hz.push(v[12 + 6 * i + 2]); if (v[165] && v[163] > .1) hz.push(v[162]); for (let i = 0; i < 4; ++i) { const h = m.e.am_section(i); if (h) hz.push(h); } notes.push(hz); bass.push(v[12 + 6 * 15 + 5] ? v[12 + 6 * 15 + 2] : 0); } }
      const x = out, beat = (f, g) => { let sum = 0; for (let a = 1; a <= 8; ++a) for (let b = 1; b <= 8; ++b) { const lo = Math.min(a * f, b * g), d = .24 / (.0207 * lo + 18.96) * Math.abs(a * f - b * g); if (d < 1.6) sum += Math.min(1 / a, 1 / b) * (Math.exp(-3.5 * d) - Math.exp(-5.75 * d)); } return sum; };
      const rough = (from, to) => { let s = 0, n = 0; for (let i = Math.round(5 * from); i < 5 * to; ++i) { const h = [...notes[i], ...(bass[i] ? [bass[i]] : [])]; for (let a = 0; a < h.length; ++a) for (let b = 0; b < a; ++b) s += beat(h[a], h[b]), ++n; } return n ? s / n : 0; }, off = []; let home = 0, looks = 0;
      for (let i = 5 * 104; i < 5 * 108; ++i) { for (const f of notes[i]) { let h = f / tonic * 16; while (h < 16) h *= 2; while (h >= 31.8) h /= 2; off.push(1200 * Math.abs(Math.log2(h / Math.round(h)))); } if (bass[i]) { ++looks; const o = Math.log2(bass[i] / tonic); if (Math.abs(o - Math.round(o)) < .01) ++home; } }
      off.sort((a, b) => a - b); const r = [[76, 81.5], [85, 92.5], [95, 99.5], [102.5, 106]].map(([a, b]) => rough(a, b)), hush = db(rms(x.subarray(99.6 * FS, 99.95 * FS))), was = db(rms(x.subarray(96 * FS, 98.8 * FS))), after = db(rms(x.subarray(100.5 * FS, 102.5 * FS))); let step = 0; for (let i = 60 * FS; i < 110 * FS; ++i) step = Math.max(step, Math.abs(x[i] - x[i - 1]));
      release.push(r); ok(Math.abs(plan[0] - 100) < .01 && plan[1] !== plan[2] && home > .9 * looks && looks > 10 && runs.length > 8 && Math.max(...runs) > 2000 && off[Math.floor(.9 * off.length)] < 4 && hush > Math.min(was, after) - 3, `${names[plan[1]]} at the culmination, landing at ${plan[0].toFixed(0)} by the ${names[plan[2]]}: roughness ${r.map(v => v.toFixed(3)).join(" -> ")}; the contrabass on the tonic in ${home} of ${looks} looks, the last chord within ${(off[Math.floor(.9 * off.length)] ?? 99).toFixed(1)} cents of the tonic's harmonics; ${was.toFixed(1)} -> just before it ${hush.toFixed(1)} -> landing ${after.toFixed(1)} dB; the piccolo ${runs.map(h => h.toFixed(0)).join(" ")} Hz; largest sample step ${step.toFixed(2)}, peak ${x.reduce((a, v) => Math.max(a, Math.abs(v)), 0).toFixed(2)}`); }
    const r = [0, 1, 2, 3].map(i => release.reduce((s, x) => s + x[i], 0) / release.length); ok(r[3] < .7 * r[2] && r[3] < 1.3 * r[1], `the release, a mean of ${release.length} pieces: roughness ${r.map(v => v.toFixed(3)).join(" -> ")}`);
  },
  section() {  // the string melody: how much of it, how loud against the rest, on the chord, what it costs
    const run = on => { const m = engine(4, 5, { bloom: .7, electric: 0, grains: .2, restless: 0, progress: 1 }); m.e.am_quietly(on ? 2 : 4); m.e.am_play(1); const cpu = process.cpuUsage(), y = [], at = []; let n = 0, off = 0; for (let b = 0; b < 375 * 45; ++b) { const [L] = m.render(128 / FS); for (const v of L) y.push(v); const h = m.e.am_section(0); at.push(h); if (h && b % 40 === 0) { const v = m.view(); ++n; if (Math.min(...Array.from(v.slice(109, 109 + v[108]), x => Math.abs(1200 * Math.log2(Math.abs(x) / h)))) > 12) ++off; } } return { y, at, n, off, cpu: process.cpuUsage(cpu).user / 4.5e5 }; };
    const a = run(1), b = run(0); let d = 0, x = 0, k = 0; for (let i = 0; i < a.at.length; ++i) if (a.at[i]) { ++k; for (let s = 128 * i; s < 128 * i + 128; ++s) d += (a.y[s] - b.y[s]) ** 2, x += b.y[s] ** 2; } const hz = a.at.filter(Boolean), level = 10 * Math.log10(d / x);
    ok(k > .3 * a.at.length && k < .95 * a.at.length && level > -12 && level < 1 && a.off <= .15 * a.n, `the string melody: ${(100 * k / a.at.length).toFixed(0)} % of the time, ${level.toFixed(1)} dB against the rest, ${Math.min(...hz).toFixed(0)} .. ${Math.max(...hz).toFixed(0)} Hz, ${a.off} of ${a.n} looks off the chord, ${a.cpu.toFixed(1)} % of real time in all (without its sound ${b.cpu.toFixed(1)})`);
  },
  voices() {  // the four string parts in three scales: whole chords, no part over another, none side by side in an interval that melts there
    for (const steps of [8.19, 13.51, 21.6]) { const m = engine(6, 5, { bloom: .7, steps, electric: 0, grains: 0, density: .1, flute: 0, restless: 0, progress: 1, chordTime: 0, pace: 1 }); m.e.am_play(1); const seen = []; let was = "";
      for (let b = 0; b < 375 * 100; ++b) { m.e.am_render(128); if (b % 38) continue; const hz = [0, 1, 2, 3].map(i => m.e.am_section(i)); if (hz.every(Boolean)) { const st = [0, 1, 2, 3].map(i => m.e.am_part(i)), key = st.join(" "); if (key !== was) seen.push({ hz, st }), was = key; } }
      const valleys = Array.from({ length: Math.ceil(2 * steps) }, (_, d) => [d, m.e.am_melts(d)]).filter(([d, x]) => d && x > .5).map(([d]) => `${d} (${(1200 * d / steps).toFixed(0)} c)`); let same = 0, alike = 0, pairs = 0, cross = 0, hold = 0, held = 0, moves = 0; for (let k = 1; k < seen.length; ++k) { const a = seen[k - 1], b = seen[k]; for (let i = 0; i < 4; ++i) { ++held; if (a.st[i] === b.st[i]) ++hold; for (let j = i + 1; j < 4; ++j) { ++pairs; const p = b.st[i] - a.st[i], q = b.st[j] - a.st[j]; if (p * q > 0) { ++alike; if (p === q && m.e.am_melts(b.st[i] - b.st[j]) > .5) ++same; } } } for (let i = 0; i < 3; ++i) if (b.hz[i] <= b.hz[i + 1] * .99) ++cross; }
      ok(seen.length > 15 && same <= .02 * pairs && cross <= .03 * seen.length, `${steps} steps: ${seen.length} chords, the intervals that melt ${valleys.join(", ")}; ${same} of ${pairs} pairs side by side in one, ${cross} crossings, ${(100 * hold / held).toFixed(0)} % of the notes held over`); }
  },
  fade() {  // the last chord: 15 s and more to hear, no voice leaving, no step on the way down; also with the culmination near the end
    for (const [length, peak, electric] of [[120, 70, .2], [60, 55, .9]]) { const m = engine(1, 5, { bloom: .3, electric }); m.e.am_play(1); m.render(1); m.e.am_compose(length, peak); const d = new Float32Array(m.e.memory.buffer, m.e.am_plan(), 829), whole = d[0], land = d[826]; m.render(land + 2); const l = [], many = []; for (let i = 0; i < 2 * (whole - land) + 6; ++i) { l.push(db(rms(m.render(.5)[0]))); const v = m.view(); let n = 0; for (let k = 0; k < 16; ++k) n += v[12 + 6 * k + 5] ? 1 : 0; many.push(n); }
      const held = many.slice(0, 2 * (whole - land - 2) - 2), drop = Math.max(...l.slice(1).map((x, i) => l[i] > -65 ? l[i] - x : 0)), heard = 2 + .5 * l.findIndex(x => x < l[0] - 30);
      ok(whole - land > 19 && held.every(n => n >= held[0] - 1) && drop < 5 && heard > 15, `last chord of ${length} s with the culmination at ${peak}: the piece is ${whole.toFixed(0)} s, landing at ${land.toFixed(0)}, 30 dB down after ${heard} s, voices ${held[0]} .. ${held[held.length - 1]}, at most ${drop.toFixed(1)} dB in half a second; ${l.filter((_, i) => i % 4 === 0).map(x => x.toFixed(0)).join(" ")}`); }
  },
  solo() {  // each soloist alone: only it, in its range, on the chord, about as loud; and the contrabass back as the ground of the ensemble
    const names = ["contrabass", "cello", "bass flute", "sweeping synth", "basso profundo"], bits = [-1, 30, 33, -1, 22];
    names.forEach((name, who) => { const m = engine(3, 5, { bloom: 0, restless: 0, electric: 0 }), p = new Uint8Array(m.e.memory.buffer, m.e.am_players(), 38); if (who === 4) p[22] = 1; m.e.am_soloist(who); m.e.am_play(1); const hz = []; let pads = 0, bit = 0, off = 0, n = 0; const [L] = m.render(24, () => { const v = m.view(); for (let i = 0; i < 14; ++i) pads += v[12 + 6 * i + 5]; if (v[12 + 6 * 15 + 5]) { ++n; const f = v[12 + 6 * 15 + 2]; hz.push(f); if (Math.min(...Array.from(v.slice(109, 109 + v[108]), x => Math.abs(1200 * Math.log2(Math.abs(x) / f)))) > 5) ++off; if (bits[who] >= 0) bit += v[157 + Math.floor(bits[who] / 20)] >> (bits[who] % 20) & 1; } });
      const level = db(rms(L.subarray(4 * FS))); ok(n > 14 && !pads && level > -30 && level < -14 && off <= .3 * n && (bits[who] < 0 || bit > .8 * n), `${name} alone: ${Math.min(...hz).toFixed(0)} .. ${Math.max(...hz).toFixed(0)} Hz, ${new Set(hz.map(h => h.toFixed(1))).size} notes, sounding ${n} of 24 s, ${off} off the chord, ${level.toFixed(1)} dB, peak ${L.reduce((a, x) => Math.max(a, Math.abs(x)), 0).toFixed(2)}`);
      m.e.am_stage(1, 5); m.render(14); const v = m.view(); let low = 0; m.render(12, () => { const w = m.view(); if (w[12 + 6 * 15 + 5] && w[12 + 6 * 15 + 2] <= 105) ++low; }); if (who === 2) ok(low > 3, `and the ensemble stands on the contrabass again (${low} of 12 looks)`); });
  },
  guide() {  // the guidance language: what is wrong is told with its line; the values are there on the cues; the culmination, the landing, the end to the second
    const wrong = [["0 solo=1\n5 solo=2", /Line 2.*0 to 1/], ["0 solo=1\n40 warmth=.5", /Line 2.*no "warmth"/], ["9 solo=1\n5 solo=0", /Line 2.*not after/], ["x solo=1", /Line 1.*not a time/], ["0 solo=1\n10 solo=0", /0:30/], ["0 tension=.1\n50 tension=.2", /solo/], ["# only a name", /two cues/], ["0 solo=1,solo=0", /twice/], ["0 solo", /name=value/], ["0", /without/]].filter(([t, re]) => { try { readGuide(t); return true; } catch (e) { return !re.test(e.message); } });
    ok(!wrong.length, `wrong guidance is refused, with its line${wrong.map(x => ": " + x[0])}`);
    const g = readGuide(readFileSync(new URL("guidance-example.txt", import.meta.url), "utf8")), m = engine(3, 5, {}); giveGuide(m.e, guideTables(g)); const plan = new Float32Array(m.e.memory.buffer, m.e.am_plan(), 829), whole = plan[0], land = plan[826], joints = Array.from({ length: plan[801] }, (_, i) => plan[802 + 2 * i] * whole); m.e.am_play(1);
    const line = k => guideLine(g.cues, k), want = { bright: line("brightness"), electric: line("electronic"), grains: line("grains"), bloom: t => 1 - line("solo")(t) };
    const at = {}, between = {};  // (on the cues the values are there; between them small waves)
    const [L] = m.render(g.length, t => { if (t < 3 || t > g.length - 1) return; const p = m.params(), cue = g.cues.some(c => Math.abs(c.at - t) < .5); for (const k in want) { const d = p[NAMES.indexOf(k)] - want[k](t); if (cue) at[k] = Math.max(at[k] || 0, Math.abs(d)); else (between[k] ||= []).push(d); } });
    const small = Object.entries(between).map(([k, x]) => [k, rms(x), Math.max(...x.map(Math.abs))]);
    const lev = (a, b) => db(rms(L.subarray(Math.round(a * FS), Math.round(b * FS)))), end = lev(g.length - .3, g.length), start = lev(0, .4), top = [...Array(Math.floor(g.length / 5)).keys()].map(i => lev(5 * i, 5 * i + 5)), high = 5 * top.indexOf(Math.max(...top)), on = joints.filter(j => g.cues.some(c => Math.abs(c.at - j) < .1)).length; const [after] = m.render(1);
    ok(Math.abs(whole - g.length) < .01 && g.peak === 106 && Math.max(...Object.values(at)) < .07 && small.every(([, a, b]) => a > .015 && a < .12 && b < .3) && end < -50 && db(rms(after)) < -50 && high >= 80 && high <= 125, `${g.cues.length} cues, ${whole.toFixed(0)} s, culmination ${g.peak}, landing ${land.toFixed(0)}; from the guidance on a cue at most ${Object.entries(at).map(([k, x]) => k + " " + x.toFixed(3)).join(", ")}, waves between, rms and most ${small.map(([k, a, b]) => `${k} ${a.toFixed(3)} ${b.toFixed(2)}`).join(", ")}; the scale changes at ${joints.map(j => j.toFixed(0)).join(" ")} (${on} of ${joints.length} on cues); level ${start.toFixed(0)} at the start, loudest at ${high} s, ${end.toFixed(0)} at the end; every 10 s ${top.filter((_, i) => i % 2 === 0).map(x => x.toFixed(0)).join(" ")}`);
  },
  place() {  // the picture's light: the sounds that follow it are on its side (the difference of the channels over 600 Hz, a mean of third octaves), high up quieter and further away; nothing without places
    const run = (where, seed) => { const m = engine(seed, 9); giveGuide(m.e, guideTables(readGuide(`0 grains=1,brightness=.5,electronic=0,solo=.3${where}\n15 solo=.3\n30 solo=.3`))); m.e.am_play(1); m.e.am_quietly(32); const [L, R] = m.render(8); return [L.subarray(3 * FS), R.subarray(3 * FS)]; };
    const over = x => { let a = 0, b = 0, s = 0; const k = 1 - Math.exp(-2 * Math.PI * 1200 / FS); for (const v of x) a += k * (v - a), b += k * (v - a - b), s += (v - a - b) ** 2; return s; };  // (the highs' power)
    const lean = ([L, R]) => 10 * Math.log10(over(R) / over(L)), level = ([L, R]) => db(Math.hypot(rms(L), rms(R)));
    const left = lean(run(",side=0,spread=0", 2)), right = lean(run(",side=1,spread=0", 2)), low = level(run(",height=0,spread=0", 2)), high = level(run(",height=1,spread=0", 2)), none = level(run("", 2));
    ok(left < -3 && right > 3, `light on the left and on the right: right less left ${left.toFixed(1)}, ${right.toFixed(1)} dB`); ok(low > high + .5, `low and high: ${low.toFixed(1)}, ${high.toFixed(1)} dB`); ok(none < -100, `without places nothing is on the screen`);
  },
  plans() {
    const crests = CRESTS, m = engine(3, 9); m.e.am_play(1);
    for (const [length, peak] of [[180, 110], [540, 334], [3600, 2200]]) { const small = [], large = [], close = [], step = []; let wrong = 0;
      for (let i = 0; i < 12; ++i) { m.e.am_compose(length, peak); const d = new Float32Array(m.e.memory.buffer, m.e.am_plan(), 829), x = [...d.slice(1, 321)], l = [0, 1, 2, 3, 4].map(j => [...d.slice(321 + 96 * j, 417 + 96 * j)]);
        if (Math.abs(x.indexOf(Math.max(...x)) / 319 * length - peak) > .02 * length || x[0] > .01 || x[319] > .01) ++wrong; small.push(crests(x, .06)); large.push(crests(x, .25)); step.push(Math.max(...l.flatMap(a => a.map((v, k) => k && ![peak, d[826]].some(t => k / 95 * length > t - 12 - length / 95 && (k - 1) / 95 * length < t + 12) ? Math.abs(v - a[k - 1]) : 0))));
        const corr = (a, b) => { const mean = v => v.reduce((s, y) => s + y) / 96, p = mean(a), q = mean(b); let ab = 0, aa = 0, bb = 0; for (let k = 0; k < 96; ++k) ab += (a[k] - p) * (b[k] - q), aa += (a[k] - p) ** 2, bb += (b[k] - q) ** 2; return Math.abs(ab / Math.sqrt(aa * bb)); }; for (let a = 0; a < 5; ++a) for (let b = 0; b < a; ++b) close.push(corr(l[a], l[b])); }
      const med = a => a.sort((p, q) => p - q)[a.length >> 1]; ok(!wrong && med(small) >= 1.5 * med(large) && med(large) >= 2 && med(close) < .42 && Math.max(...step) < .25, `12 plans of ${length} s: ${med(small)} crests of 0.06, ${med(large)} of 0.25, the culmination elsewhere in ${wrong}; the five lines' likeness ${med(close).toFixed(2)}, their largest step in a 95th, the two turns aside, ${Math.max(...step).toFixed(2)}`); }
  },
  company() {  // the cello with the contrabass, the other flutes, the harp in front: who is heard, how loud, on the chord
    const names = "cello piccolo altoflute bassflute harp".split(" "), at = [30, 31, 32, 33, 17];
    const run = (set, secs, seed) => { const m = engine(seed, 5, { restless: 0, progress: 1, ...set }), seen = Array(5).fill(0); let n = 0, cello = 0, off = 0; m.e.am_play(1);
      const [L] = m.render(secs, () => { const v = m.view(); ++n; at.forEach((i, k) => { seen[k] += v[157 + Math.floor(i / 20)] >> (i % 20) & 1; }); if (v[165] && v[163] > .8) { ++cello; const tones = Array.from(v.slice(109, 109 + v[108]), Math.abs); if (Math.min(...tones.map(h => Math.abs(1200 * Math.log2(h / v[162])))) > 5) ++off; } }); return { seen: seen.map(x => Math.round(100 * x / n)), level: db(rms(L.subarray(8 * FS))), peak: L.reduce((a, x) => Math.max(a, Math.abs(x)), 0), cello, off }; };
    const d = run({ bloom: .12, flute: 0, grains: 0 }, 60, 3); ok(d.seen[0] > 25 && d.seen[0] < 90 && d.off <= .25 * d.cello && d.level > -30, `contrabass and cello: the cello ${d.seen[0]} % of the time, ${d.off} of ${d.cello} looks off the chord, ${d.level.toFixed(1)} dB, peak ${d.peak.toFixed(2)}`);
    const alone = run({ bloom: 0 }, 20, 3); ok(alone.seen[0] === 0, "the contrabass alone is alone");
    const f = [1, 2].map(s => run({ bloom: .7, flute: 1, electric: 0, grains: 1, density: .3, pace: 1 }, 60, s)); const sum = f[0].seen.map((x, i) => x + f[1].seen[i]);
    ok(sum[1] + sum[2] + sum[3] > 8 && sum[4] > 15 && Math.max(...f.map(r => r.peak)) < .95, `flutes and harp, seconds of 100 in two pieces: ${names.map((n, i) => n + " " + f.map(r => r.seen[i]).join("/")).join(", ")}; peak ${Math.max(...f.map(r => r.peak)).toFixed(2)}`);
  },
  stop() {  // Stop: silent soon, all instruments gone, and what plays next is a new beginning, also at once, with a composition or a guidance given before it
    const on = m => { const v = m.view(); let n = 0; for (let i = 0; i < 16; ++i) n += v[12 + 6 * i + 5]; return n + (v[157] ? 1 : 0); };
    const m = engine(3, 5, { bloom: .8, grains: .6, electric: .3 }); m.e.am_soloist(1); m.e.am_play(1); m.render(20); const before = on(m), tonic = m.e.am_tonic(); m.e.am_play(0); const [L] = m.render(3), lev = (a, b) => db(rms(L.subarray(a * FS, b * FS)));
    ok(before > 4 && lev(1, 1.2) < -40 && lev(2.5, 3) < -100 && !on(m) && m.e.am_tonic() !== tonic && m.view()[0] < 2, `stopped with ${before} sounding: ${lev(0, .1).toFixed(0)} dB, after 1 s ${lev(1, 1.2).toFixed(0)}, after 2.5 s ${lev(2.5, 3).toFixed(0)}, ${on(m)} left`);
    m.e.am_play(1); const [A] = m.render(8); ok(db(rms(A.subarray(5 * FS))) > -32, `then again: ${db(rms(A.subarray(5 * FS))).toFixed(1)} dB`);
    const step = x => { let s = 0; for (let i = 1; i < x.length; ++i) s = Math.max(s, Math.abs(x[i] - x[i - 1])); return s; }, usual = step(A); m.e.am_play(0); const [T] = m.render(.1); m.e.am_play(1); const [B] = m.render(.1), all = new Float32Array(T.length + B.length); all.set(T); all.set(B, T.length);
    ok(step(all) < 1.5 * usual + .01 && m.view()[0] < .5, `Play 0.1 s after Stop: a new beginning, largest sample step ${step(all).toFixed(3)} (${usual.toFixed(3)} while playing)`);
    m.render(5); m.e.am_play(0); m.render(.1); giveGuide(m.e, guideTables(readGuide("0 solo=1\n30 solo=0\n60 solo=.8"))); m.e.am_play(1); m.render(3); ok(Math.abs(m.view()[159] - .05) < .01, "a guidance right after Stop plays");
    m.e.am_play(0); m.render(.1); m.e.am_play(1); m.e.am_compose(60, 25); m.render(3); ok(m.view()[159] > .02 && m.view()[159] < .1, "a composition, too");
    const t = performance.now(); m.e.am_play(0); m.e.am_play(1); console.log(`      a new engine takes ${(performance.now() - t).toFixed(0)} ms`);
  },
  electronic() {  // the pad synthesizers in the scale, the Gabor functions
    const base = { flute: 0, bass: 0, restless: 0, bloom: .8, density: .4, electric: 1, grains: 0, space: 0, progress: 1, chordTime: 1, spectral: 0, vibrato: 0, steps: 8.19 };
    const run = (set, seed = 4) => { const m = engine(seed, 5, { ...base, ...set }); m.e.am_play(1); const [L] = m.render(26), x = L.subarray(12 * FS), v = m.view(), n = 1 << 18, re = new Float64Array(n), im = new Float64Array(n);
      for (let i = 0; i < n; ++i) re[i] = x[i] * (.5 - .5 * Math.cos(2 * Math.PI * i / n));
      for (let i = 1, j = 0; i < n; ++i) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) [re[i], re[j]] = [re[j], re[i]]; }
      for (let l = 2; l <= n; l *= 2) for (let k = 0; k < l / 2; ++k) { const c = Math.cos(2 * Math.PI * k / l), s = -Math.sin(2 * Math.PI * k / l); for (let i = k; i < n; i += l) { const j = i + l / 2, a = re[j] * c - im[j] * s, b = re[j] * s + im[j] * c; re[j] = re[i] - a; im[j] = im[i] - b; re[i] += a; im[i] += b; } }
      // the share of the power 130 .. 1100 Hz that is within 30 cents of a chord note
      const tones = Array.from(v.slice(109, 109 + v[108]), Math.abs); let on = 0, all = 0, wide = 0; for (let k = Math.round(130 * n / FS); k < 1100 * n / FS; ++k) { const f = k * FS / n, e = re[k] ** 2 + im[k] ** 2; all += e; const c = Math.min(...tones.map(h => Math.abs(1200 * Math.log2(f / h)))); if (c < 30) on += e; if (c < 30) ++wide; }
      return { on: on / all, level: db(rms(x)), peak: x.reduce((a, y) => Math.max(a, Math.abs(y)), 0) }; };
    const say = (n, r, least) => ok(r.on > least && r.level > -30 && r.peak < .95, `${n}: ${(100 * r.on).toFixed(0)} % on the chord's notes, ${r.level.toFixed(1)} dB, peak ${r.peak.toFixed(2)}`);
    say("pad synthesizers", run({}), .6); say("grains, long", run({ grains: 1, grainSize: 1 }), .6); say("grains, dust", run({ grains: 1, grainSize: .1 }), .1);
  },
  roots() {  // Big Hops: the keys a third of an octave apart, the circle closed; and the virtual pitch: the root is one that the sounding notes make
    for (const steps of [8.19, 12, 13.51]) { const m = engine(2, 3, { steps, progress: 8, chordTime: 0, restless: 0, bloom: .8, adventure: 0, bass: 0, flute: 0 }), at = []; m.e.am_play(1); let was = -1;
      m.render(90, () => { const v = m.view(); if (v[10] !== was) { was = v[10]; const r = v.slice(109, 109 + v[108]).find(x => x < 0); at.push([was, ((Math.log2(-r / v[7]) * steps) % steps + steps) % steps]); } });
      const key = i => at.find(x => x[0] === i)?.[1], [b, g, e, b2] = [0, 2, 4, 11].map(key), near = (x, y) => Math.abs(((x - y) % steps + 1.5 * steps) % steps - steps / 2) < 1.05;  // (with no true octave, half a step from the root's rounding and half from its octave's)
     
      ok(at.length >= 25 && near(g, b - steps / 3) && near(e, b + steps / 3) && near(b2, b), `Big Hops in ${steps}: ${at.length} chords, B G E\u266d B at steps ${[b, g, e, b2].map(x => x?.toFixed(1)).join(", ")}`); }
    const m = engine(5, 3, { steps: 8.19, progress: 9, chordTime: .15, restless: 0, bloom: .8 }), roots = []; m.e.am_play(1); let was = -1;
    m.render(100, () => { const v = m.view(); if (v[10] !== was) { was = v[10]; roots.push(-v.slice(109, 109 + v[108]).find(x => x < 0)); } });
    const cyc = o => Math.abs(o - Math.round(o)), d = roots.map((r, i) => i < 3 ? null : Math.min(...[1, 2, 3].map(b => cyc(Math.log2(r / roots[i - b]))))).slice(3), back = d.filter(x => x < .005).length, near = d.filter(x => x >= .005 && x < .1).length;
    ok(d.length > 8 && near <= .15 * d.length && back < .7 * d.length, `virtual pitch: roots ${roots.map(r => r.toFixed(0)).join(" ")} Hz; of ${d.length}, ${back} one of the last three again, ${near} beside one (under 120 cents)`);
  },
  travel() {
    const m = engine(11, 5, { restless: 1, flute: 0, bass: 0, density: .1 }, ["bright", "density"]), seen = []; m.e.am_play(1); const b0 = m.params()[2]; let places = 1, was = null;
    m.render(300, () => { const v = m.view(); if (v[6] >= 1 && v[5] > places || !seen.length) places = v[5], seen.push([...m.params().slice(0, 22)]); });
    const z = p => p.map((v, k) => k === 18 ? v / 7 : k ? v : Math.log(v / 5) / Math.log(24 / 5)), gap = (a, b) => Math.hypot(...z(a).map((v, k) => v - z(b)[k])); let near = 9;
    for (let i = 0; i < seen.length; ++i) for (let j = 0; j < i; ++j) near = Math.min(near, gap(seen[i], seen[j]));
    ok(seen.length >= 5 && near > .3, `${seen.length} places in 300 s, the nearest two ${near.toFixed(2)} apart; steps ${seen.map(p => p[0].toFixed(2)).join(" ")}`);
    ok(seen.every((p, i) => seen.every((q, j) => i === j || Math.abs(p[0] - q[0]) > .19)), "no tuning twice");
    ok(m.params()[2] === b0, "a held knob stays");
  },
};
if (process.argv[1]?.endsWith("check.mjs")) {
const opt = Object.fromEntries(process.argv.slice(2).filter(a => a[0] === "-").map(a => a.slice(1).split("="))), names = process.argv.slice(2).filter(a => a[0] !== "-");
if (opt.wav) {
  const set = Object.fromEntries((opt.set || "").split(",").filter(Boolean).map(p => { const [k, v] = p.split(":"); return [k, +v]; }));
  const m = engine(+(opt.seed || 1), 9, set, (opt.hold || "").split(",").filter(Boolean)); const g = opt.guide && readGuide(readFileSync(opt.guide, "utf8")); m.e.am_soloist(+(opt.soloist || 0)); if (g) giveGuide(m.e, guideTables(g)); m.e.am_play(1); m.e.am_quietly(+(opt.quietly || 0));
  const log = [], [L, R] = m.render(+(opt.secs || (g ? g.length : 60)), t => { if (t % 10 === 0) { const v = m.view(); log.push(`${t} s: steps ${v[4].toFixed(2)}, tension ${v[2].toFixed(2)} (wish ${v[3].toFixed(2)}), bored ${v[1].toFixed(2)}, place ${v[5]}, voices ${Array.from({ length: 16 }, (_, i) => v.slice(12 + 6 * i, 18 + 6 * i)).filter(x => x[5]).map(x => "pfb"[x[1]] + x[2].toFixed(0)).join(" ")}`); } });
  const skip = Math.round(+(opt.skip || 0) * FS), n = L.length - skip, b = Buffer.alloc(44 + 4 * n); b.write("RIFF", 0); b.writeUInt32LE(36 + 4 * n, 4); b.write("WAVEfmt ", 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(FS, 24); b.writeUInt32LE(4 * FS, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write("data", 36); b.writeUInt32LE(4 * n, 40);
  for (let i = 0; i < n; ++i) { b.writeInt16LE(Math.round(32767 * L[i + skip]), 44 + 4 * i); b.writeInt16LE(Math.round(32767 * R[i + skip]), 46 + 4 * i); }
  writeFileSync(opt.wav, b); console.log(log.join("\n"));
} else { for (const n of names.length ? names : Object.keys(tests)) tests[n](); console.log(`${failed} failed`); process.exitCode = failed ? 1 : 0; }
}
