// The contrabass's level by key at the engine's dynamics (dB, from 1 s to 3 s; two players), for kBassKeyDb in engine.cc (all 0 there
// to measure, and 21.2 dB added): node keys.mjs
import { engine } from "./check.mjs";
const out = [];
for (let k = 28; k <= 62; ++k) { let s = 0; for (const seed of [1, 2]) { const hz = 440 * 2 ** ((k - 69) / 12), m = engine(seed, k, { bloom: 1 }); m.e.am_play(1); m.e.am_only(2, hz); m.render(1); const [L] = m.render(2); s += L.reduce((a, v) => a + v * v, 0) / L.length / 2; } out.push((10 * Math.log10(s)).toFixed(1)); }
console.log(out.join(", "));
