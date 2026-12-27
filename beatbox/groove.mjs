// Measures what the compressors (compressors.h) do, style by style, with Punch and Glue at 0 and up. node groove.mjs [bars] [style ...]
//   LUFS: the loudness (BS.1770, gated); PLR: the peak over it, dB; beat: how far the level swings within a beat (10 ms blocks, the loud
//   tenth over the soft tenth), dB; front: a kick's or backbeat's first 12 ms over its next 100, dB; back: how much the drums' bus still takes
//   as the next one comes, dB; low: how even the band under 130 Hz is (the spread of its 100 ms blocks), dB.
import fs from "node:fs";
import { db, K, powers, mean, at, lufs } from "./loudness.mjs";
const here = new URL(".", import.meta.url), mod = await WebAssembly.compile(fs.readFileSync(process.env.ENGINE || new URL("build/engine.wasm", here)));
const page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, takeStyle };")();
const bars = +(process.argv[2] || 4), only = process.argv.slice(3);
function play(st, punch, glue) {
  const s = takeStyle(st); s.params[P.human] = 0; s.params[P.laid] = 0; s.params[P.punch] = punch; s.params[P.glue] = glue;
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, 6);
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); e.bb_changed();
  e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); e.bb_chain(1, 0); e.bb_play(1);
  const n = Math.ceil(bars * 240 / st.tempo * 375), L = new Float32Array(n * 128), R = new Float32Array(n * 128), taken = [], step = 15 / st.tempo;
  for (let b = 0; b < n; ++b) { e.bb_render(128); const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.set(o.subarray(0, 128), b * 128); R.set(o.subarray(128), b * 128); taken.push([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17].map(k => e.bb_taken(k))); }
  const kl = K(L), kr = K(R), loud = lufs(kl, kr); let peak = 0; for (let i = 0; i < L.length; ++i) peak = Math.max(peak, Math.abs(L[i]), Math.abs(R[i]));
  const ten = powers(kl, kr, 480).map(db), per = Math.round(60 / st.tempo * 100), swing = []; for (let i = per; i + per <= ten.length; i += per) { const w = ten.slice(i, i + per); swing.push(at(w, .9) - at(w, .1)); }
  const hits = []; for (let t = 0; t < 16; ++t) if ([0, 1, 2].some(r => (s.cells[r * 16 + t] & 7) > 1)) hits.push(t);
  const front = [], back = []; for (let b = 1; b < bars; ++b) for (const t of hits) { const i = Math.round(((b * 16 + t + (t & 1 ? .66 * s.params[P.swing] : 0)) * step + .04) * 48000); if (i + 5400 > L.length) continue; const e1 = (a, z) => { let v = 0; for (let j = a; j < z; ++j) v = Math.max(v, Math.abs(L[j] + R[j])); return 2 * db(v); }, rms = (a, z) => { let v = 0; for (let j = a; j < z; ++j) v += (L[j] + R[j]) ** 2; return db(v / (z - a)); }; front.push(e1(i, i + 576) - rms(i + 576, i + 5376)); back.push(taken[Math.floor(i / 128) - 1][0]); }
  let a = 0, c = 0; const low = Float32Array.from(L, (v, i) => { a += .0258 * (v + R[i] - a); c += .0258 * (a - c); return c; }), l100 = powers(low, low, 4800).slice(4).map(db), lm = mean(l100);
  return { loud, peak: 20 * Math.log10(peak), plr: 20 * Math.log10(peak) - loud, beat: mean(swing), front: mean(front), back: mean(back), low: Math.sqrt(mean(l100.map(v => (v - lm) ** 2))), taken: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17].map(k => k > 10 ? stroke(taken.map(t => t[k])) : at(taken.map(t => t[k]), .9)) };
}
function stroke(v) {  // the median of the tops, each the highest within 40 ms either way
  const tops = v.filter((x, i) => x > .3 && v.slice(Math.max(0, i - 15), i).every(y => y < x) && v.slice(i + 1, i + 16).every(y => y <= x));
  return tops.length ? at(tops, .5) : 0;
}
const sets = process.env.SETS ? JSON.parse(process.env.SETS) : [[0, 0], [.5, .5], [1, 0], [0, 1], [1, 1]], sums = sets.map(() => []), f = (x, w = 6) => x.toFixed(1).padStart(w);
console.log("style             punch glue    LUFS   PLR  beat front  back   low   dB taken nine tenths of the time: bus crush bassL bassH synth room; the mix <130 -500 -2k -6k over; then the middle of what a stroke gets: kick snare clap hat, giving way: bassL bassM synthM");
for (const st of STYLES.filter(s => !only.length || only.includes(s.name))) sets.forEach(([p, g], i) => { const r = play(st, p, g); sums[i].push(r); if (only.length || i === 0 || i === 4) console.log(st.name.padEnd(18) + f(p, 4) + f(g, 5) + "  " + f(r.loud) + f(r.plr) + f(r.beat) + f(r.front) + f(r.back) + f(r.low) + "   " + r.taken.map(x => f(x, 5)).join("")); });
sets.forEach(([p, g], i) => { const m = k => mean(sums[i].map(r => r[k])); console.log("MEAN".padEnd(18) + f(p, 4) + f(g, 5) + "  " + f(m("loud")) + f(m("plr")) + f(m("beat")) + f(m("front")) + f(m("back")) + f(m("low")) + "  " + sums[i][0].taken.map((_, k) => f(mean(sums[i].map(r => r.taken[k])), 5)).join("")); });
