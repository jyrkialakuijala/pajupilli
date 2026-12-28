// Checks the soloist (soloist.h) in the engine: its sounds are as loud as each other, its notes are the scale's and on the strong steps
// the harmony's, it is silent when off or stopped; with FOLDER writes what each sound plays. node solo.mjs [FOLDER [STYLE [SECONDS]]], or only a part of it,
// to run them at once: node solo.mjs sounds | scale | law | organ | place | flute | show | dirt
import fs from "node:fs";
import { Worker, isMainThread, parentPort, workerData } from "node:worker_threads";
import { K, lufs } from "./loudness.mjs";
const here = new URL(".", import.meta.url), mod = await WebAssembly.compile(fs.readFileSync(new URL("build/engine.wasm", here))), page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, SEMI, SOLOS, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, SEMI, SOLOS, takeStyle };")();
const PARTS = ["sounds", "scale", "law", "organ", "place", "flute", "show", "dirt"], [first, only = "Synth-pop", secs = "24"] = process.argv.slice(2), folder = PARTS.includes(first) ? null : first, part = p => !PARTS.includes(first) || p === first;
export function play(name, solo, { secs = 16, alone = false, set = {}, seed = 6, dirt = -1, turns = 0 } = {}) {
  const s = takeStyle(STYLES.find(x => x.name === name)); s.params[P.solo] = solo; for (const [k, v] of Object.entries(set)) s.params[P[k]] = v;
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, seed);
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); if (alone) new Float32Array(e.memory.buffer, e.bb_mix(), 14).fill(0);
  e.bb_changed(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); if (e.bb_solo) e.bb_solo(solo); if (dirt >= 0) e.bb_solo_dirt_hold(dirt); e.bb_chain(3, 0); e.bb_play(1);
  const n = Math.round(secs * 375), L = new Float32Array(n * 128), R = new Float32Array(n * 128), keys = [], held = []; let was = -1, since = 0, under = 0, fingers = 0, finger = -1;
  for (let b = 0; b < n; ++b) { if (turns && b % turns === 0) e.bb_solo_dirt_hold(2 - b / turns % 3); e.bb_render(128); const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.set(o.subarray(0, 128), b * 128); R.set(o.subarray(128), b * 128); const k = e.bb_solo_key(); { const f = e.bb_solo_held?.(1) >= 0 ? e.bb_solo_held(1) : e.bb_solo_held?.(0); if (f !== finger && f >= 0) ++fingers; finger = f; } if (e.bb_meters) under = Math.max(under, new Float32Array(e.memory.buffer, e.bb_meters(), 38)[37]); if (k !== was) { if (was >= 0) held.push((b - since) / 375 * s.params[0] / 15); if (k >= 0) keys.push(k); since = b; } was = k; }
  e.bb_play(0); let tail = 0; for (let b = 0; b < 1500; ++b) { e.bb_render(128); if (b > 1400) for (const v of new Float32Array(e.memory.buffer, e.bb_out(), 128)) tail = Math.max(tail, Math.abs(v)); }
  return { L, R, keys, held, tail, s, under, fingers };  // (held: each note, in steps)
}
function level(...of) { const { L, R, keys, tail } = play(...of); return { loud: lufs(K(L), K(R)), keys, tail }; }  // (its loudness, worked out beside the others)
function show(seed, secs) {  // the guitar alone: by kind of phrase its power, its keys, its bends; in the climbs the two strings' distances
  const s = takeStyle(STYLES.find(x => x.name === "Synth-pop")), imp = {}; s.params[P.solo] = 7; s.params[P.wild] = 1; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, seed); new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); new Float32Array(e.memory.buffer, e.bb_mix(), 14).fill(0);
  e.bb_changed(); e.bb_solo(7); e.bb_chain(1, 0); e.bb_play(1);
  const by = {}, apart = []; let peak = 0, was = -1, left = 0;
  for (let b = 0; b < secs * 375; ++b) { e.bb_render(128); const kind = e.bb_solo_way() & 15, k = by[kind] ??= { p: 0, n: 0, keys: 0, high: 0, bend: 0 }, key = e.bb_solo_key(), under = e.bb_solo_held(1), o = new Float32Array(e.memory.buffer, e.bb_out(), 256);
    for (const v of o) k.p += v * v, peak = Math.max(peak, Math.abs(v)); k.n += 256; if (key !== was && key >= 0) { ++k.keys; if (kind === 12 && under >= 0) apart.push(key - under); } if (key >= 0) k.high = Math.max(k.high, key), k.bend = Math.max(k.bend, e.bb_solo_bend()); was = key; }
  e.bb_play(0); for (let b = 0; b < 1500; ++b) { e.bb_render(128); if (b > 1400) for (const v of new Float32Array(e.memory.buffer, e.bb_out(), 128)) left = Math.max(left, Math.abs(v)); }
  return { by, apart, peak, left };
}
function hands(seed, secs) {  // the organ alone, at its wildest: by kind of phrase its power and its keys
  const s = takeStyle(STYLES.find(x => x.name === "Synth-pop")), imp = {}; s.params[P.solo] = 8; s.params[P.wild] = 1; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const by = {}; let peak = 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, seed); new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); new Float32Array(e.memory.buffer, e.bb_mix(), 14).fill(0);
  e.bb_changed(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); e.bb_solo(8); e.bb_chain(1, 0); e.bb_play(1); const t0 = performance.now();
  for (let b = 0; b < secs * 375; ++b) { e.bb_render(128); const w = e.bb_solo_way() & 15, k = by[w < 4 ? "tune" : w] ??= { p: 0, n: 0, up: 0, low: 0, most: 0 }, up = e.bb_solo_keys(0), low = e.bb_solo_keys(1); k.up += up; k.low += low; k.most = Math.max(k.most, up + low); ++k.n; for (const v of new Float32Array(e.memory.buffer, e.bb_out(), 256)) k.p += v * v / 256, peak = Math.max(peak, Math.abs(v)); }
  const spent = performance.now() - t0; e.bb_play(0); e.bb_render(128); return { by, peak, spent, left: e.bb_solo_keys(0) + e.bb_solo_keys(1) };
}
if (!isMainThread) { parentPort.postMessage(workerData.what === "level" ? level(...workerData.args) : workerData.what === "show" ? show(...workerData.args) : workerData.what === "hands" ? hands(...workerData.args) : play(...workerData.args)); process.exit(0); }
async function all(what, jobs, wide = 4) {  // takes at once, so many side by side
  const out = []; let next = 0;
  await Promise.all(Array.from({ length: wide }, async () => { while (next < jobs.length) { const i = next++; out[i] = await new Promise((ok, no) => { const w = new Worker(new URL(import.meta.url), { workerData: { what, args: jobs[i] }, argv: process.argv.slice(2) }); w.once("message", ok); w.once("error", no); }); } }));
  return out;
}
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); }, loud = r => lufs(K(r.L), K(r.R));
const levels = [];
const takes = part("sounds") ? await all("level", SOLOS.slice(1).flatMap((_, k) => [6, 7, 8, 9, 10, 11].map(seed => ["Synth-pop", k + 1, { alone: true, seed, set: { wild: 0 } }])), 6) : [];
if (part("sounds")) for (let k = 1; k < SOLOS.length; ++k) { const [r, ...more] = takes.slice(6 * k - 6, 6 * k); levels.push(10 * Math.log10([r, ...more].reduce((s, x) => s + 10 ** (x.loud / 10), 0) / 6)); check(Number.isFinite(r.loud) && r.keys.length > 15 && r.tail < 1e-3, `${SOLOS[k]}: ${levels.at(-1).toFixed(1)} LUFS alone, ${r.keys.length} notes, keys ${Math.min(...r.keys)} .. ${Math.max(...r.keys)}, silent once stopped`); }
if (part("sounds")) check(Math.max(...levels) - Math.min(...levels) < 1.5, `the sounds within ${(Math.max(...levels) - Math.min(...levels)).toFixed(1)} dB of each other`);
let wrong = 0, notes = 0; if (part("scale")) for (const st of STYLES) { const r = play(st.name, 1, { secs: 10 }); const pcs = new Set(SEMI[r.s.params[P.scale]].map(x => (x + r.s.params[P.root]) % 12)); notes += r.keys.length; for (const k of r.keys) if (!pcs.has(k % 12)) wrong++; if (st.name === "Synth-pop") { const none = play(st.name, 0, { secs: 10 }); check(Math.abs(loud(r) - loud(none)) < 2, `over ${st.name}: ${loud(r).toFixed(1)} LUFS with it, ${loud(none).toFixed(1)} without`); } }
if (part("scale")) check(wrong === 0 && notes > 100, `in all ${STYLES.length} styles its ${notes} notes are the scale's`);
if (part("law")) { const takes = await all("play", [0, 1, 2, 3].flatMap(u => [6, 7, 8, 9, 10, 11].map(seed => ["Synth-pop", 1, { secs: 32, seed, set: { usual: u / 3 } }]))), n = [0, 1, 2, 3].map(u => { const h = takes.slice(6 * u, 6 * u + 6).flatMap(r => r.held); return [h.filter(x => x < 1.6).length / h.length, h.filter(x => x > 2.6).length / h.length, h.filter(x => x > 5).length / h.length].map(x => Math.round(100 * x)); }); check(n[0][0] > n[1][0] + 8 && n[1][0] > n[2][0] && n[3][2] > n[2][2] + 8 && n[2][1] > n[1][1] + 8, `usual note 1/16, 1/8, 1/4, 1/2: ${n.map(x => x[0]).join(", ")} % short notes, ${n.map(x => x[1]).join(", ")} % longer than an eighth, ${n.map(x => x[2]).join(", ")} % than a quarter`);  // (the lengths as composed: soloist_test.cc)
  const jumps = await all("play", [0, 1].map(x => ["Synth-pop", 1, { secs: 30, set: { intervalLaw: x } }])), leap = [0, 1].map(x => { const k = jumps[x].keys; let s = 0; for (let i = 1; i < k.length; ++i) s += Math.abs(k[i] - k[i - 1]); return s / (k.length - 1); }); check(leap[0] > 1.4 * leap[1], `intervals all alike ${leap[0].toFixed(1)} semitones on average, nearly always steps ${leap[1].toFixed(1)}`);
  for (const x of [0, 1]) { const r = play("Synth-pop", 1, { set: { lengthLaw: x, intervalLaw: x, usual: x } }); check(r.L.every(Number.isFinite) && r.keys.length > 5 && r.tail < 1e-3, `all three at their ${x ? "highest" : "lowest"}: ${r.keys.length} notes, silent once stopped`); } }
if (part("place")) {  // where it stands: after the mix's compressor, under the kick only where the scene pumps, in its own reverb
  const under = scene => play("Synth-pop", 1, { secs: 12, set: { scene, punch: .7, glue: 1 } }).under, u = [1, 2, 3, 4, 5, 6].map(under);
  check(u[0] === 0 && u[3] === 0 && u[4] === 0 && Math.abs(u[1] - 2) < .4 && Math.abs(u[2] - 3) < .5 && Math.abs(u[5] - 5) < .7, `the kick takes from it, by scene: ${u.map(x => x.toFixed(1)).join(", ")} dB`);
  const wet = k => { const [a, b] = [0, .35].map(soloRoom => play("Synth-pop", k, { alone: true, set: { soloRoom, echo: 0, space: 0, drive: 0, wild: 0, accords: 0 } })); let d = 0, s = 0; for (let i = 0; i < a.L.length; ++i) d += (a.L[i] - b.L[i]) ** 2, s += a.L[i] ** 2; return 10 * Math.log10(d / s); }, w = [1, 7, 8].map(wet);
  check(w[0] > -17 && w[0] < -8 && w[2] < w[0] - 8, `its reverb under it: lead ${w[0].toFixed(1)} dB, guitar ${w[1].toFixed(1)}, organ ${w[2].toFixed(1)}`); }
if (part("flute")) {  // the flutes: in tune, their trills heard as keys that go to and fro, the same tune with and without ornaments, the mouth no louder than the flute
  const jobs = [9, 10].flatMap(k => [[0, 0], [1, 0], [1, 1]].map(([ornate, mouthy]) => ["Synth-pop", k, { secs: 34, alone: true, set: { ornate, mouthy, wild: 0, soloRoom: 0, echo: 0, space: 0 } }])), got = await all("play", jobs, 6);
  for (const i of [0, 3]) { const [plain, rich, mouth] = got.slice(i, i + 3), name = SOLOS[9 + i / 3], a = loud(plain), b = loud(rich), c = loud(mouth);
    check(plain.keys.join() === rich.keys.join() && rich.fingers > 2 * plain.fingers, `${name}: the same ${plain.keys.length} notes, ${plain.fingers} moves of the fingers when plain, ${rich.fingers} with ornaments`);
    check(Math.abs(a - b) < 2 && Math.abs(c - b) < 2.5 && [plain, rich, mouth].every(r => r.L.every(Number.isFinite) && r.tail < 1e-3), `${name}: ${a.toFixed(1)} LUFS plain, ${b.toFixed(1)} ornamented, ${c.toFixed(1)} with the mouth, silent once stopped`); } }
if (part("show")) {  // the guitar's show: power chords, fugue, long bends, fireworks, climbs: all heard, about as loud as its melodies
  const takes = await all("show", [2, 5, 7, 9, 14, 17].map(seed => [seed, 50]), 6), by = {}, name = { 0: "a melody", 8: "power chords", 9: "the fugue", 10: "long bends", 11: "fireworks", 12: "climbs" };
  for (const x of takes) for (const [w, k] of Object.entries(x.by)) { const to = by[w] ??= { p: 0, n: 0, keys: 0, high: 0, bend: 0 }; for (const f of ["p", "n", "keys"]) to[f] += k[f]; for (const f of ["high", "bend"]) to[f] = Math.max(to[f], k[f]); }
  const db = k => 10 * Math.log10(k.p / k.n);
  for (const w of [8, 9, 10, 11, 12]) check(by[w] && Math.abs(db(by[w]) - db(by[0])) < 3.5, `${name[w]}: ${by[w] ? `${db(by[w]).toFixed(1)} dB (${name[0]} ${db(by[0]).toFixed(1)}), ${(by[w].keys / by[w].n * 96000).toFixed(1)} notes a second, up to key ${by[w].high}, bent by up to ${by[w].bend.toFixed(0)} cents` : "none"}`);
  const apart = takes.flatMap(x => x.apart), far = Math.max(...takes.map(x => { let m = 0; for (let i = 1; i < x.apart.length; ++i) if (Math.abs(x.apart[i] - x.apart[i - 1]) <= 4) m = Math.max(m, Math.abs(x.apart[i] - x.apart[i - 1])); return m; }));
  check(apart.length > 20 && apart.every(x => x > 1 && x < 11) && far <= 2, `the climbs on two strings, ${Math.min(...apart)} to ${Math.max(...apart)} semitones apart, changing by ${far} at most`);
  check(takes.every(x => x.left < 1e-3 && Number.isFinite(x.peak)) , `silent once stopped, peak ${Math.max(...takes.map(x => x.peak)).toFixed(2)}`); }
if (part("dirt")) {  // the guitarist's three distortions: as loud as each other, each dirtier than the one before, no click where he changes
  const seeds = [6, 7, 8, 9, 10, 11], dry = { wild: .35, soloRoom: 0, echo: 0, space: 0 }, got = await all("play", [...[0, 1, 2].flatMap(dirt => seeds.map(seed => ["Synth-pop", 7, { secs: 16, alone: true, seed, dirt, set: dry }])), ...[6, 7, 8].map(seed => ["Synth-pop", 7, { secs: 24, alone: true, seed, turns: 200, set: dry }])], 6);
  const at = [0, 1, 2].map(d => got.slice(6 * d, 6 * d + 6)), db = at.map(r => 10 * Math.log10(r.reduce((s, x) => s + 10 ** (loud(x) / 10), 0) / 6));
  const bright = at.map(r => { let all = 0, high = 0; for (const { L } of r) { let z = 0; for (const v of L) z += .37 * (v - z), high += (v - z) ** 2, all += v * v; } return 10 * Math.log10(high / all); });
  check(Math.max(...db) - Math.min(...db) < 1.5 && at.every(r => r.every(x => x.tail < 1e-3)), `less, neutral and more distortion: ${db.map(x => x.toFixed(1)).join(", ")} LUFS, silent once stopped`);
  check(bright[2] > bright[1] + 1 && bright[2] > bright[0] + 1, `above 3.5 kHz ${bright.map(x => x.toFixed(1)).join(", ")} dB of it`);
  const swell = at.map(r => { const v = r.flatMap(({ L }) => { const o = []; for (let i = 0; i + 2400 <= L.length; i += 2400) { let p = 0; for (let k = i; k < i + 2400; ++k) p += L[k] * L[k] / 2400; if (p > 1e-6) o.push(10 * Math.log10(p)); } return o; }).sort((a, b) => a - b); return v[Math.floor(.9 * v.length)] - v[Math.floor(.1 * v.length)]; });
  check(swell[0] > swell[1] + 1 && swell[1] > swell[2] - .5, `the less of it, the less squashed: from soft to loud ${swell.map(x => x.toFixed(1)).join(", ")} dB`);
  check(at[0].every((x, i) => x.keys.join() === at[2][i].keys.join()), "the same notes with each");
  const edge = got.slice(18).map(({ L }) => { let at = 0, all = 0; for (let i = 25600; i < L.length; ++i) { const j = Math.abs(L[i] - 2 * L[i - 1] + L[i - 2]), k = i % 25600; if (k < 1500) at = Math.max(at, j); else all = Math.max(all, j); } return at / all; });
  check(Math.max(...edge) < 1.1, `no click where he changes: the sharpest corner there ${edge.map(x => x.toFixed(2)).join(", ")} of the sharpest elsewhere`); }
if (part("organ")) { // the organ's hands and arms: how many keys are down, how loud each kind of phrase is, no key left down
  const takes = await all("hands", [6, 7, 8, 9, 10, 11, 12, 13].map(seed => [seed, 40])), by = {}, sum = f => takes.reduce((s, x) => s + f(x), 0), spent = sum(x => x.spent), left = sum(x => x.left), peak = Math.max(...takes.map(x => x.peak));
  for (const x of takes) for (const [w, k] of Object.entries(x.by)) { const to = by[w] ??= { p: 0, n: 0, up: 0, low: 0, most: 0 }; for (const f of ["p", "n", "up", "low"]) to[f] += k[f]; to.most = Math.max(to.most, k.most); }
  const cost = spent / 3200, db = k => 10 * Math.log10(k.p / k.n), say = k => `${db(k).toFixed(1)} dB, ${(k.up / k.n).toFixed(1)} keys above and ${(k.low / k.n).toFixed(1)} below, ${k.most} at most`;
  check(by.tune.low / by.tune.n > 1.2 && by.tune.most >= 7, `the organ in a tune: ${say(by.tune)}`); check(by[6]?.most > 14 && Math.abs(db(by[6]) - db(by.tune)) < 4, `clusters and glissandos: ${by[6] && say(by[6])}`); check(by[7]?.most > 8 && by[7].up / by[7].n > .7 && by[7].up / by[7].n < 1.6 && Math.abs(db(by[7]) - db(by.tune)) < 4, `one high note over them: ${by[7] && say(by[7])}`);
  check(left === 0 && peak < .99, `no key left down once stopped, peak ${peak.toFixed(2)}, ${cost.toFixed(1)} % of real time`); }
if (folder) for (let k = 1; k < SOLOS.length; ++k) { const { L, R } = play(only, k, { secs: +secs, set: { punch: .7, glue: .7 } }), n = L.length, h = Buffer.alloc(44 + 4 * n); h.write("RIFF", 0); h.writeUInt32LE(36 + 4 * n, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22); h.writeUInt32LE(48000, 24); h.writeUInt32LE(192000, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(4 * n, 40); for (let i = 0; i < n; ++i) { h.writeInt16LE(Math.round(32767 * L[i]), 44 + 4 * i); h.writeInt16LE(Math.round(32767 * R[i]), 46 + 4 * i); } fs.writeFileSync(`${folder}/solo-${SOLOS[k].toLowerCase().replace(/ /g, "-")}.wav`, h); }
process.exit(failed ? 1 : 0);
