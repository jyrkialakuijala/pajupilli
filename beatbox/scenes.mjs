// Checks the scenes (scenes.h): automatic is the one its pattern asks for, none is there with Punch and Glue at 0, and changing them as
// the beat plays makes no click; and prints what each does. node scenes.mjs [older engine.wasm: automatic against it] 
import fs from "node:fs";
import { K, lufs } from "./loudness.mjs";
const here = new URL(".", import.meta.url), load = f => WebAssembly.compile(fs.readFileSync(f)), now = await load(new URL("build/engine.wasm", here)), old = process.argv[2] ? await load(process.argv[2]) : null;
const page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, SCENES, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, SCENES, takeStyle };")();
function play(mod, name, scene, amount, secs = 6, jump = null) {
  const s = takeStyle(STYLES.find(x => x.name === name)); s.params[P.punch] = s.params[P.glue] = amount; s.params[P.scene] = scene; s.params[P.human] = 0;
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, 6);
  const put = () => { new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(mod === old ? s.params.slice(0, 28) : s.params); e.bb_changed(); };
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); put(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); e.bb_chain(1, 0); e.bb_play(1);
  const n = Math.round(secs * 375), L = new Float32Array(n * 128), R = new Float32Array(n * 128), gives = [0, 0, 0, 0];
  for (let b = 0; b < n; ++b) { if (jump && b % 47 === 46) { s.params[P.scene] = jump(b); put(); } e.bb_render(128); const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.set(o.subarray(0, 128), b * 128); R.set(o.subarray(128), b * 128); if (b > 375) for (let k = 0; k < 4; ++k) gives[k] = Math.max(gives[k], e.bb_taken(15 + k)); }
  return { L, R, gives };
}
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); };
const far = (a, b) => { let d = 0; for (let i = 0; i < a.length; ++i) d = Math.max(d, Math.abs(a[i] - b[i])); return d; }, step = x => { let d = 0; for (let i = 1; i < x.length; ++i) d = Math.max(d, Math.abs(x[i] - x[i - 1])); return d; };
for (const [st, sc] of [["Boom bap", 1], ["Chicago house", 2], ["Drum and bass", 4]]) check(far(play(now, st, 0, .7).L, play(now, st, sc, .7).L) === 0, `${st}: automatic is ${SCENES[sc]}`);
if (old) for (const st of STYLES) { const d = far(play(old, st.name, 0, .7, 4).L, play(now, st.name, 0, .7, 4).L); check(d < 1e-3, `${st.name}: automatic as the older build, to ${d.toExponential(1)}`); }
const plain = play(now, "Boom bap", 0, 0); check(SCENES.every((_, k) => far(plain.L, play(now, "Boom bap", k, 0).L) === 0), "Punch and Glue at 0: every scene sample for sample the same");
{ const still = Math.max(...SCENES.map((_, k) => step(play(now, "Chicago house", k, 1).L))), jumps = step(play(now, "Chicago house", 0, 1, 6, b => b * 7 % 7 === 0 ? Math.floor(b / 47) % 7 : 0).L); check(jumps < 1.15 * still, `scenes changing every eighth of a second: steepest step ${jumps.toFixed(3)}, in the scenes themselves ${still.toFixed(3)}`); }
for (const st of ["Boom bap", "Chicago house"]) for (let k = 1; k < SCENES.length; ++k) {
  const { L, R, gives } = play(now, st, k, .7), sr = 48000, beat = 60 / STYLES.find(x => x.name === st).tempo, e = []; for (let i = 0; i + 480 < L.length; i += 480) { let p = 1e-9; for (let j = i; j < i + 480; ++j) p += L[j] * L[j] + R[j] * R[j]; e.push(10 * Math.log10(p)); }
  const per = Math.round(beat * 100), sw = []; for (let i = per; i + per <= e.length; i += per) { const w = e.slice(i, i + per).sort((a, b) => a - b); sw.push(w[Math.floor(.9 * per)] - w[Math.floor(.1 * per)]); }
  let top = 0; for (const v of L) top = Math.max(top, Math.abs(v)); check(top < .99 && L.every(Number.isFinite), `${st.padEnd(14)} ${SCENES[k].padEnd(14)} ${lufs(K(L), K(R)).toFixed(1)} LUFS, swing within a beat ${(sw.reduce((a, b) => a + b) / sw.length).toFixed(1)} dB, bass lows ${gives[0].toFixed(1)}, bass middle ${gives[1].toFixed(1)}, synth ${gives[2].toFixed(1)}, all but the main drums ${gives[3].toFixed(1)} dB down`);
}
process.exit(failed ? 1 : 0);
