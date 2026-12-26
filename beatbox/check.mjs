// Checks the engine without a browser: every kit, bass and synth sounds, stays finite and within level, and how much of
// real time it takes. node check.mjs
import fs from "node:fs";
const mod = await WebAssembly.compile(fs.readFileSync(new URL("build/engine.wasm", import.meta.url)));
const imports = {};
for (const i of WebAssembly.Module.imports(mod)) (imports[i.module] ??= {})[i.name] = i.name === "proc_exit" ? () => { throw Error("exit"); } : () => 0;
let failed = 0;
const db = x => (20 * Math.log10(x + 1e-9)).toFixed(1);
function run(name, set, secs = 4) {
  const e = new WebAssembly.Instance(mod, imports).exports;
  e._initialize?.();
  e.bb_init(1, 2);
  const cells = () => new Uint8Array(e.memory.buffer, e.bb_cells(), 4 * 28 * 16), par = () => new Float32Array(e.memory.buffer, e.bb_params(), 24);
  set(e, (r, s, v) => { cells()[r * 16 + s] = v; }, par());
  e.bb_changed(); e.bb_play(1);
  let peak = 0, sum = 0, n = 0, bad = 0, worst = 0; const t0 = performance.now();
  for (let b = 0; b < secs * 375; ++b) {
    const t = performance.now(); e.bb_render(128); worst = Math.max(worst, b > 40 ? performance.now() - t : 0);
    const o = new Float32Array(e.memory.buffer, e.bb_out(), 256);
    for (const x of o) { if (!Number.isFinite(x)) bad++; peak = Math.max(peak, Math.abs(x)); sum += x * x; n++; }
  }
  const cpu = (performance.now() - t0) / (secs * 10), rms = Math.sqrt(sum / n), ok = !bad && peak > 0.02 && peak <= 0.99;
  if (!ok) failed++;
  console.log(`${ok ? "ok  " : "FAIL"} ${name.padEnd(20)} peak ${db(peak)} dB, rms ${db(rms)} dB, ${cpu.toFixed(1)} % of real time, worst block ${worst.toFixed(2)} of 2.67 ms`);
}
["PJ808", "PJ909", "electronic"].forEach((n, k) => { for (const [r, d] of ["kick", "snare", "clap", "rim", "closed hat", "open hat", "low tom", "high tom", "conga", "cowbell", "maracas", "cymbal"].entries()) run(`${n} ${d}`, (e, c) => { e.bb_kit(k); for (let s = 0; s < 16; s += 4) c(r, s, 3); }, 2); });
["acid", "synth 1", "synth 2", "fingered", "picked", "slapped"].forEach((n, k) => run(`bass ${n}`, (e, c) => { e.bb_bass(k); for (let s = 0; s < 16; s += 2) c(12 + (s >> 2), s, 3); }));
["saw", "square", "polysynth", "brass", "strings", "warm", "crystal", "calliope", "fusion"].forEach((n, k) => run(`synth ${n}`, (e, c) => { e.bb_synth(k); for (let s = 0; s < 16; s += 4) c(20 + (s >> 2), s, 3); }));
run("everything", (e, c, p) => { e.bb_kit(1); p[18] = 1; for (let s = 0; s < 16; ++s) { for (let r = 0; r < 12; ++r) c(r, s, (s + r) & 3); c(12 + (s & 7), s, 3); if (!(s & 3)) c(20, s, 3), c(23, s, 3); } });
process.exit(failed ? 1 : 0);
