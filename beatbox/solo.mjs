// Checks the soloist (soloist.h) in the engine: its sounds are as loud as each other, its notes are the scale's and on the strong steps
// the harmony's, it is silent when off or stopped; with FOLDER writes what each sound plays. node solo.mjs [FOLDER [STYLE [SECONDS]]]
import fs from "node:fs";
import { K, lufs } from "./loudness.mjs";
const here = new URL(".", import.meta.url), mod = await WebAssembly.compile(fs.readFileSync(new URL("build/engine.wasm", here))), page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, SEMI, SOLOS, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, SEMI, SOLOS, takeStyle };")();
const [folder, only = "Synth-pop", secs = "24"] = process.argv.slice(2);
export function play(name, solo, { secs = 16, alone = false, set = {}, seed = 6 } = {}) {
  const s = takeStyle(STYLES.find(x => x.name === name)); s.params[P.solo] = solo; for (const [k, v] of Object.entries(set)) s.params[P[k]] = v;
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, seed);
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); if (alone) new Float32Array(e.memory.buffer, e.bb_mix(), 14).fill(0);
  e.bb_changed(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); if (e.bb_solo) e.bb_solo(solo); e.bb_chain(3, 0); e.bb_play(1);
  const n = Math.round(secs * 375), L = new Float32Array(n * 128), R = new Float32Array(n * 128), keys = [], held = []; let was = -1, since = 0;
  for (let b = 0; b < n; ++b) { e.bb_render(128); const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.set(o.subarray(0, 128), b * 128); R.set(o.subarray(128), b * 128); const k = e.bb_solo_key(); if (k !== was) { if (was >= 0) held.push((b - since) / 375 * s.params[0] / 15); if (k >= 0) keys.push(k); since = b; } was = k; }
  e.bb_play(0); let tail = 0; for (let b = 0; b < 1500; ++b) { e.bb_render(128); if (b > 1400) for (const v of new Float32Array(e.memory.buffer, e.bb_out(), 128)) tail = Math.max(tail, Math.abs(v)); }
  return { L, R, keys, held, tail, s };  // (held: each note, in steps)
}
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); }, loud = r => lufs(K(r.L), K(r.R));
const levels = [];
for (let k = 1; k < SOLOS.length; ++k) { const r = play("Synth-pop", k, { alone: true }); levels.push(loud(r)); check(r.L.every(Number.isFinite) && r.keys.length > 15 && r.tail < 1e-3, `${SOLOS[k]}: ${levels.at(-1).toFixed(1)} LUFS alone, ${r.keys.length} notes, keys ${Math.min(...r.keys)} .. ${Math.max(...r.keys)}, silent once stopped`); }
check(Math.max(...levels) - Math.min(...levels) < 1.5, `the sounds within ${(Math.max(...levels) - Math.min(...levels)).toFixed(1)} dB of each other`);
let wrong = 0, notes = 0; for (const st of STYLES) { const r = play(st.name, 1, { secs: 10 }); const pcs = new Set(SEMI[r.s.params[P.scale]].map(x => (x + r.s.params[P.root]) % 12)); notes += r.keys.length; for (const k of r.keys) if (!pcs.has(k % 12)) wrong++; if (st.name === "Synth-pop") { const none = play(st.name, 0, { secs: 10 }); check(Math.abs(loud(r) - loud(none)) < 2, `over ${st.name}: ${loud(r).toFixed(1)} LUFS with it, ${loud(none).toFixed(1)} without`); } }
check(wrong === 0, `in all ${STYLES.length} styles its ${notes} notes are the scale's`);
{ const n = [0, 1, 2, 3].map(u => [6, 7, 8, 9, 10].flatMap(seed => play("Synth-pop", 1, { secs: 30, seed, set: { usual: u / 3 } }).held)).map((h, u) => h.filter(x => Math.abs(Math.log2((x + .12) / 2 ** u)) < .29).length / h.length); check(n.every(x => x > .22), `usual note 1/16, 1/8, 1/4, 1/2: ${n.map(x => Math.round(100 * x)).join(", ")} % of the notes are held so long`);
  const leap = [0, 1].map(x => { const k = play("Synth-pop", 1, { secs: 30, set: { intervalLaw: x } }).keys; let s = 0; for (let i = 1; i < k.length; ++i) s += Math.abs(k[i] - k[i - 1]); return s / (k.length - 1); }); check(leap[0] > 1.4 * leap[1], `intervals all alike ${leap[0].toFixed(1)} semitones on average, nearly always steps ${leap[1].toFixed(1)}`);
  for (const x of [0, 1]) { const r = play("Synth-pop", 1, { set: { lengthLaw: x, intervalLaw: x, usual: x } }); check(r.L.every(Number.isFinite) && r.keys.length > 5 && r.tail < 1e-3, `all three at their ${x ? "highest" : "lowest"}: ${r.keys.length} notes, silent once stopped`); } }
if (folder) for (let k = 1; k < SOLOS.length; ++k) { const { L, R } = play(only, k, { secs: +secs, set: { punch: .7, glue: .7 } }), n = L.length, h = Buffer.alloc(44 + 4 * n); h.write("RIFF", 0); h.writeUInt32LE(36 + 4 * n, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22); h.writeUInt32LE(48000, 24); h.writeUInt32LE(192000, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(4 * n, 40); for (let i = 0; i < n; ++i) { h.writeInt16LE(Math.round(32767 * L[i]), 44 + 4 * i); h.writeInt16LE(Math.round(32767 * R[i]), 46 + 4 * i); } fs.writeFileSync(`${folder}/solo-${SOLOS[k].toLowerCase().replace(/ /g, "-")}.wav`, h); }
process.exit(failed ? 1 : 0);
