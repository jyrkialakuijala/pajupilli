// Checks the morph (morph.h) in the engine: one beat turning into the next under the soloist. node morph.mjs [turns | sound | bass | FOLDER FROM TO BARS SOLO]
// bass: the electric bass from hand to hand. turns: what changes, bar by bar, and where it lands; sound: no gap, no jump in level, no click; FOLDER: writes a pair, the change at once and the morph.
import fs from "node:fs";
import { K, lufs } from "./loudness.mjs";
const here = new URL(".", import.meta.url), mod = await WebAssembly.compile(fs.readFileSync(new URL("build/engine.wasm", here))), page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, takeStyle };")();
const [what = "all", ...args] = process.argv.slice(2), part = p => what === "all" || what === p;
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); };
const CARRY = ["tempo", "swing", "human", "drive", "space", "echo", "pump", "decay", "tone", "tune", "bassCut", "bassRes", "bassGate", "synthCut", "synthRes", "synthGate", "root", "scale", "chords", "laid", "energy"].map(k => P[k]);
function turn(from, to, bars, { solo = 0, seed = 6, after = 8, set = {}, stopAt = -1, hard = false } = {}) {
  const a = takeStyle(STYLES.find(s => s.name === from)), b = takeStyle(STYLES.find(s => s.name === to)), imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  a.params[P.solo] = solo; for (const [k, v] of Object.entries(set)) a.params[P[k]] = v;
  const next = a.params.slice(); for (const k of CARRY) next[k] = b.params[k];
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, seed); e.bb_ready();
  const put = (at, x, T) => new T(e.memory.buffer, at, x.length).set(x);
  put(e.bb_cells(), a.cells, Uint8Array); put(e.bb_params(), a.params, Float32Array); e.bb_changed(); e.bb_kit(a.kit); e.bb_bass(a.bass); e.bb_synth(a.synth); e.bb_solo(solo); e.bb_chain(3, 0);
  put(e.bb_next_cells(), b.cells, Uint8Array); put(e.bb_next_params(), next, Float32Array); if (!hard) e.bb_next(b.kit, b.bass, b.synth, 3, bars, 1);
  e.bb_play(1);
  const L = [], R = [], log = []; let was = -1, slow = 0;
  while (e.bb_bar_number() < bars + after || !log.length) {
    const t0 = performance.now(); e.bb_render(128); slow = Math.max(slow, performance.now() - t0);
    const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.push(o.slice(0, 128)); R.push(o.slice(128));
    if (e.bb_bar_number() !== was && e.bb_played_version()) { was = e.bb_bar_number(); log.push({ bar: was, at: L.length * 128, tempo: e.bb_now(0), root: e.bb_now(P.root), scale: e.bb_now(P.scale), kinds: e.bb_solo_way() & 15, sounds: e.bb_sounds(), slot: e.bb_played_slot(), cells: new Uint8Array(e.memory.buffer, e.bb_played(), 448).slice(), landed: e.bb_landed(), m: e.bb_morph() }); }
    if (hard && was === bars - 1 && (e.bb_lamp() & 255) === 15) { hard = false; put(e.bb_cells(), b.cells, Uint8Array); put(e.bb_params(), next, Float32Array); e.bb_changed(); e.bb_kit(b.kit); e.bb_bass(b.bass); e.bb_synth(b.synth); }  // (the change at once, to compare with)
    if (was === stopAt) { e.bb_play(0); e.bb_render(128); return { back: e.bb_sounds(), tempo: e.bb_now(0), m: e.bb_morph(), a, b }; }
  }
  const join = x => { const y = new Float32Array(x.length * 128); x.forEach((v, i) => y.set(v, i * 128)); return y; };
  return { L: join(L), R: join(R), log, a, b, slow };
}
export { turn };
const id = s => s.bass << 4 | s.synth << 8 | s.kit << 12 | s.kit << 14 | s.kit << 16;
if (part("turns")) {
  for (const [from, to, bars] of [["Chicago house", "Garage", 16], ["Synth-pop", "Miami bass", 32], ["Boom bap", "Reggaeton", 32]]) {
    const { log, a, b } = turn(from, to, bars, { solo: 1 }), mine = (l, s) => { let n = 0, all = 0; for (let i = 0; i < 448; ++i) { const x = a.cells[l.slot * 448 + i], y = b.cells[l.slot * 448 + i], c = l.cells[i] & 16 ? 0 : l.cells[i] & 7; if (x !== y) ++all, n += c === y; } return n / all; };
    const share = log.slice(0, bars).map(l => mine(l)), t = log.map(l => l.tempo);
    console.log(`     ${from} to ${to}: the next one's share ${share.map(x => Math.round(100 * x)).join(" ")} %; tempo ${t.filter((_, i) => i % 4 === 0).map(x => x.toFixed(0)).join(" ")}`);
    check(share.slice(0, 2).every(x => x < .02) && share[bars - 1] > .5 && share.every((x, i) => i < 2 || x >= share[i - 2] - .2), `it stays, and then comes in part by part`);
    check(Math.max(...share.map((x, i) => i > 1 ? x - share[i - 2] : 0)) < .4, `never more than ${Math.round(100 * Math.max(...share.map((x, i) => i > 1 ? x - share[i - 2] : 0)))} % of it between two bars of a pattern`);
    const on = log[bars], last = log[bars - 1];
    check(on.landed === 1 && last.landed === 0 && on.slot === 0 && on.root === b.params[P.root] && last.root === a.params[P.root] && on.scale === b.params[P.scale] && Math.abs(on.tempo - b.params[0]) < .01, `lands in bar ${bars + 1}: key, scale, tempo and pattern A are the next one's, the key not before`);
    check(log[0].sounds === id(a) && on.sounds === id(b) && b.cells.slice(0, 448).every((x, i) => x === on.cells[i] || i === 11 * 16), "all sounds are the next one's then, and every note");
    check(t.slice(1).every((x, i) => Math.abs(Math.log2(x / t[i])) < 1.6 * 1.5 / bars * Math.abs(Math.log2(b.params[0] / a.params[0])) + 1e-4), "the tempo glides evenly");
    check(log.slice(bars - 4, bars).every(l => l.kinds === 5) && log[bars].kinds !== 5, "the soloist plays a riser in the last four bars, and begins something else where it lands"); }
  const s = turn("Chicago house", "Garage", 16, { stopAt: 13 }); check(s.back === id(s.a) && s.tempo === s.a.params[0] && s.m === -1, "stopped on the way, it is the first beat again"); }
if (part("sound")) {
  for (const [from, to] of [["Disco", "Samba"], ["Detroit techno", "New jack swing"]]) {
    const { L, R, log, slow } = turn(from, to, 16, { after: 6, set: { punch: .5, glue: .5 } }), at = l => l.at, bars = log.slice(0, -1).map((l, i) => lufs(K(L.subarray(at(l), at(log[i + 1]))), K(R.subarray(at(l), at(log[i + 1])))));
    const jump = Math.max(...bars.slice(1).map((x, i) => Math.abs(x - bars[i])));
    console.log(`     ${from} to ${to}: ${bars.map(x => x.toFixed(1)).join(" ")} LUFS`);
    check(L.every(Number.isFinite) && jump < 6 && Math.max(...bars) - Math.min(...bars) < 9, `no bar more than ${jump.toFixed(1)} dB from the one before, all within ${(Math.max(...bars) - Math.min(...bars)).toFixed(1)}`);
    let hole = 0, run = 0; for (let i = 0; i < L.length; i += 128) { let p = 0; for (let k = 0; k < 128; ++k) p = Math.max(p, Math.abs(L[i + k])); run = p < .003 ? run + 1 : 0; hole = Math.max(hole, run); }
    check(hole / 375 < .5, `never silent for more than ${(hole / 375).toFixed(2)} s`); console.log(`     the slowest block took ${slow.toFixed(1)} ms`); } }
if (part("bass")) {  // the one electric bass: fingers, pick and thumb by turns, a bar each
  const s = takeStyle(STYLES.find(x => x.name === "Disco")), imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports, put = (at, x, T) => new T(e.memory.buffer, at, x.length).set(x); e._initialize?.(); e.bb_init(5, 6); s.params[P.space] = s.params[P.echo] = 0;
  put(e.bb_cells(), s.cells, Uint8Array); put(e.bb_params(), s.params, Float32Array); put(e.bb_mix(), Array.from({ length: 14 }, (_, i) => +(i === 12)), Float32Array); e.bb_changed(); e.bb_bass(3); e.bb_chain(1, 0); e.bb_play(1);
  const x = [], at = [], took = []; let was = 0; while (e.bb_bar_number() < 24) { const b = e.bb_bar_number(); if (b !== was) { was = b; const t = performance.now(); e.bb_bass(3 + b % 3); took.push(performance.now() - t); at.push(x.length * 128); } e.bb_render(128); x.push(new Float32Array(e.memory.buffer, e.bb_out(), 128).slice()); }
  const y = new Float32Array(x.length * 128); x.forEach((v, i) => y.set(v, i * 128)); const by = [0, 1, 2].map(h => { let p = 0, n = 0; at.forEach((a, i) => { if ((i + 1) % 3 === h && at[i + 1]) for (let k = a; k < at[i + 1]; ++k) p += y[k] ** 2, ++n; }); return 10 * Math.log10(p / n); });
  let near = 0, all = 0; for (let i = 2; i < y.length; ++i) { const c = Math.abs(y[i] - 2 * y[i - 1] + y[i - 2]); if (at.some(a => i >= a && i < a + 1200)) near = Math.max(near, c); else all = Math.max(all, c); }
  check(Math.max(...by) - Math.min(...by) < 4, `one bass, by turns with the fingers, a pick and the thumb: ${by.map(v => v.toFixed(1)).join(", ")} dB`);
  check(near < all, `no click as the hands change (the sharpest corner ${(near / all).toFixed(2)} of the sharpest in the playing)`); check(took.sort((a, b) => a - b)[took.length >> 1] < 1, `it takes ${took[took.length >> 1].toFixed(2)} ms`);   // a synth under it: more and evener lows, nothing at 0, and it stops with the bass
  const low = level => { const e = new WebAssembly.Instance(mod, imp).exports, put = (at, x, T) => new T(e.memory.buffer, at, x.length).set(x); e._initialize?.(); e.bb_init(5, 6); const p = s.params.slice(); p[P.under] = level; put(e.bb_cells(), s.cells, Uint8Array); put(e.bb_params(), p, Float32Array); put(e.bb_mix(), Array.from({ length: 14 }, (_, i) => +(i === 12)), Float32Array); e.bb_changed(); e.bb_bass(5); e.bb_chain(1, 0); e.bb_play(1);
    let z = 0, w = 0, sum = 0, tail = 0; for (let k = 0; k < 375 * 6; ++k) { if (k === 375 * 5) e.bb_play(0); e.bb_render(128); for (const v of new Float32Array(e.memory.buffer, e.bb_out(), 128)) { z += .0115 * (v - z), w += .0115 * (z - w); if (k < 375 * 5) sum += w * w; if (k > 375 * 5.8) tail = Math.max(tail, Math.abs(v)); } } return [10 * Math.log10(sum), tail]; };
  const [l0] = low(0), [l1, tail] = low(1); check(l1 - l0 > 3 && l1 - l0 < 12, `a synth under the slapped bass: its lows ${(l1 - l0).toFixed(1)} dB up`); check(tail < 0.01, `it stops with the bass (${tail.toFixed(4)})`);
}
if (!["all", "turns", "sound", "bass"].includes(what)) {
  const [from, to, bars, solo = 0] = args, more = { solo: +solo, after: 5, set: { punch: .5, glue: .5, vary: .3 } }, name = `morph-${from}-to-${to}`.toLowerCase().replace(/ /g, "-");
  const write = (when, { L, R, log }) => {  // from 2 s before the first bar in which something has changed, 40 s at most
    const i0 = Math.max(0, log[3].at - 96000), n = Math.min(L.length - i0, 40 * 48000), h = Buffer.alloc(44 + 4 * n);
    h.write("RIFF", 0); h.writeUInt32LE(36 + 4 * n, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22); h.writeUInt32LE(48000, 24); h.writeUInt32LE(192000, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(4 * n, 40);
    for (let i = 0; i < n; ++i) { const f = Math.min(1, (n - i) / 24000); h.writeInt16LE(Math.round(32767 * f * L[i0 + i]), 44 + 4 * i); h.writeInt16LE(Math.round(32767 * f * R[i0 + i]), 46 + 4 * i); }
    fs.mkdirSync(what, { recursive: true }); fs.writeFileSync(`${what}/${name}-${when}.wav`, h); console.log(`${name}-${when}: ${(n / 48000).toFixed(1)} s, lands at ${((log[+bars].at - i0) / 48000).toFixed(1)} s, ${lufs(K(L.subarray(i0, i0 + n)), K(R.subarray(i0, i0 + n))).toFixed(1)} LUFS`); };
  write("before", turn(from, to, +bars, { ...more, hard: true })); write("after", turn(from, to, +bars, more)); }
else { console.log(failed ? `${failed} failed` : "all passed"); process.exit(failed ? 1 : 0); }
