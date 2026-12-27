// Checks the compressors: nothing changed with Punch and Glue at 0 (against an older engine, if one is given), no breakdown at the
// extremes, no jump as the knobs move, and what they cost. node chain.mjs [older engine.wasm]
import fs from "node:fs";
const here = new URL(".", import.meta.url), page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, takeStyle };")();
const load = f => WebAssembly.compile(fs.readFileSync(f)), now = await load(new URL("build/engine.wasm", here)), old = process.argv[2] && await load(process.argv[2]);
let failed = 0; const check = (ok, what) => { console.log((ok ? "ok   " : "FAIL ") + what); failed += !ok; };
function play(mod, st, set, secs, count = 27, turn) {
  const s = takeStyle(st); for (const k in set) s.params[P[k]] = set[k];
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, 6);
  const params = () => new Float32Array(e.memory.buffer, e.bb_params(), count).set(s.params.slice(0, count));
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); params(); e.bb_changed(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); e.bb_chain(1, 0); e.bb_play(1);
  const n = Math.ceil(secs * 375), x = new Float32Array(n * 256), t0 = performance.now();
  for (let b = 0; b < n; ++b) { if (turn) { turn(s.params, b / 375); params(); } e.bb_render(128); x.set(new Float32Array(e.memory.buffer, e.bb_out(), 256), b * 256); }
  return { x, cost: (performance.now() - t0) / (secs * 1000) };
}
const top = x => x.reduce((m, v) => Math.max(m, Math.abs(v)), 0);
if (old) { let differ = 0; for (const st of STYLES) { const a = play(old, st, { vary: 0 }, 4, 24).x, b = play(now, st, { vary: 0 }, 4).x; if (a.some((v, i) => !(Math.abs(v - b[i]) < 1e-6))) differ++; } check(!differ, `Punch and Glue at 0: ${STYLES.length - differ} of ${STYLES.length} styles as before, to the rounding (1e-6: -ffast-math)`); }
let worst = 0, sick = 0; for (const st of STYLES) for (const set of [{ punch: 1, glue: 1, drive: 1, pump: 1, space: 1, echo: 1, tempo: 60 }, { punch: 1, glue: 1, tempo: 200, vary: 1 }]) { const { x } = play(now, st, set, 4); worst = Math.max(worst, top(x)); sick += x.some(v => !Number.isFinite(v)); }
check(!sick && worst <= 1, `extremes: finite, the highest sample ${worst.toFixed(3)}`);
{ // the knobs jump between 0 and 1 twice a second: the steepest sample-to-sample step next to the jump, against the steepest anywhere with them still
  const st = STYLES[1], jump = (p, t) => { p[P.punch] = p[P.glue] = Math.floor(2 * t) & 1; }, steep = (x, near) => { let m = 0; for (let i = 0; i + 257 < x.length; ++i) { if ((i & 255) >= 127 && (i & 255) < 128) continue; const t = Math.floor(i / 256) / 375; if (near && (t < .5 || (t % .5) > .012)) continue; if ((i & 127) < 127) m = Math.max(m, Math.abs(x[i + 1] - x[i])); } return m; };
  const a = steep(play(now, st, {}, 6, 27, jump).x, true), b = steep(play(now, st, { punch: 1, glue: 1 }, 6).x, false); check(a <= 1.2 * b, `knobs jumping: steepest step at a jump ${a.toFixed(3)}, in the beat itself ${b.toFixed(3)}`); }
{ const off = [], on = []; for (let k = 0; k < 3; ++k) { off.push(play(now, STYLES[8], {}, 8).cost); on.push(play(now, STYLES[8], { punch: 1, glue: 1 }, 8).cost); } const a = Math.min(...off), b = Math.min(...on); check(b < .5, `time taken: ${(100 * a).toFixed(1)} % of real time without, ${(100 * b).toFixed(1)} % with them`); }
process.exit(failed ? 1 : 0);
