// Checks a beat's own stack (scenes.h: StackAt), what the page's flow chart edits: a scene written out sounds as the scene, every
// stage can be left out, every arrow pushes what it points at, the ends of all numbers are safe, and edits as it plays make no click.
// node stack.mjs [older engine.wasm: every scene against it]
import fs from "node:fs";
const here = new URL(".", import.meta.url), load = f => WebAssembly.compile(fs.readFileSync(f)), now = await load(new URL("build/engine.wasm", here)), old = process.argv[2] ? await load(process.argv[2]) : null;
const page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, SCENES, LIMITS, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, SCENES, LIMITS, takeStyle };")();
function play(mod, name, { scene = 0, change = null, amount = .7, secs = 3, jump = null } = {}) {
  const s = takeStyle(STYLES.find(x => x.name === name)); s.params[P.punch] = s.params[P.glue] = amount; s.params[P.scene] = scene; s.params[P.human] = 0;
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, 6);
  const stack = change && Array.from(new Float32Array(e.memory.buffer, e.bb_scene(scene), LIMITS.length));
  const put = () => { new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(mod === old ? s.params.slice(0, 28) : s.params); if (stack) new Float32Array(e.memory.buffer, e.bb_stack(), stack.length).set(stack), e.bb_own(1); e.bb_changed(); };
  change?.(stack);
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); put(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); e.bb_chain(1, 0); e.bb_play(1);
  const n = Math.round(secs * 375), L = new Float32Array(n * 128), most = new Float32Array(37);
  for (let b = 0; b < n; ++b) { if (jump && b % 47 === 46) jump(stack, b / 47 | 0), put(); e.bb_render(128); L.set(new Float32Array(e.memory.buffer, e.bb_out(), 128), b * 128); if (mod === now) new Float32Array(e.memory.buffer, e.bb_meters(), 37).forEach((x, i) => { most[i] = x >= 0 ? Math.max(most[i], x) : NaN; }); }
  return { L, most };
}
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); };
const far = (a, b) => { let d = 0; for (let i = 0; i < a.length; ++i) d = Math.max(d, Math.abs(a[i] - b[i])); return d; }, step = x => { let d = 0; for (let i = 1; i < x.length; ++i) d = Math.max(d, Math.abs(x[i] - x[i - 1])); return d; }, top = x => x.reduce((m, v) => Math.max(m, Math.abs(v)), 0);
const S1 = "Disco", scenes = SCENES.map((_, k) => k && play(now, S1, { scene: k }));
for (let k = 1; k < SCENES.length; ++k) {
  check(far(play(now, "Chicago house", { scene: k }).L, play(now, "Chicago house", { scene: k, change: () => {} }).L) === 0, `${SCENES[k]}: written out as a stack, sample for sample the scene`);  // (a beat that begins with its kick: a scene is taken up at the first stroke, a stack at once)
  if (old) { const d = far(scenes[k].L, play(old, S1, { scene: k }).L); check(d < 1e-3, `${SCENES[k]}: as the older build, to ${d.toExponential(1)}`); }
}
check(far(play(now, S1, { amount: 0 }).L, play(now, S1, { scene: 2, amount: 0, change: s => s.fill(1) }).L) === 0, "Punch and Glue at 0: no stack is heard");
const STAGES = ["kick", "snare, clap", "hats", "drum bus", "bass", "synth", "mix"], house = scenes[2];
STAGES.forEach((n, i) => { const r = play(now, S1, { scene: 2, change: s => { s[31 + i] = 0; } }), m = i < 4 ? [i] : i === 4 ? [6] : i === 5 ? [7] : [9, 10, 11, 12, 13]; check(m.every(j => r.most[j] < 1e-6 && house.most[j] > .02) && far(r.L, house.L) > 1e-3, `${n} left out: takes nothing (else ${Math.max(...m.map(j => house.most[j])).toFixed(1)} dB)`); });
for (const [from, base, m] of [["kick", 18, 29], ["snare", 22, 33]]) ["hats", "bass", "synth", "echo and room"].forEach((to, t) => { const r = play(now, S1, { scene: 2, change: s => { s[base + t] = 6; } }); check(Math.abs(r.most[m + t] - 6 * .7) < .35 && [0, 1, 2, 3].every(u => u === t || r.most[m + u] < 1e-6) && far(r.L, house.L) > 1e-4, `${from} pushes the ${to} alone down: ${r.most[m + t].toFixed(1)} dB of 6 at 70 %`); });
for (const [n, i, m] of [["drums on bass", 0, 14], ["drums on synth", 5, 19], ["bass on synth", 10, 24]]) { const r = play(now, S1, { scene: 2, change: s => { s.fill(0, i, i + 5); } }); check([0, 1, 2, 3, 4].every(k => r.most[m + k] < 1e-6) && house.most.slice(m, m + 5).some(x => x > .1), `${n}: the arrow gone, nothing given`); }
for (const [n, f] of [["lowest", 0], ["highest", 1]]) { const r = play(now, S1, { amount: 1, scene: 2, change: s => LIMITS.forEach((l, i) => { s[i] = l[f]; }) }); check(r.L.every(Number.isFinite) && top(r.L) < .995 && r.most.every(Number.isFinite), `all numbers at their ${n}: finite, top ${top(r.L).toFixed(3)}`); }
{ const still = Math.max(step(house.L), step(play(now, S1, { scene: 2, change: s => { s[34] = s[37] = s[43] = 0; } }).L)), r = play(now, S1, { scene: 2, secs: 6, change: () => {}, jump: (s, k) => { for (const i of [34, 37, 43]) s[i] = k & 1 ? 0 : 1; s[18 + k % 4] = k & 2 ? 12 : 0; } }); check(step(r.L) < 1.15 * still, `edits as it plays, eight a second: steepest step ${step(r.L).toFixed(3)}, else ${still.toFixed(3)}`); }
// Many bands (manybands.h) and the knobs over a stack.
const withParams = (set, opt = {}) => { const was = STYLES.find(x => x.name === S1), keep = { ...was.set }; Object.assign(was.set, set); const r = play(now, S1, { scene: 2, ...opt }); was.set = keep; return r; };
const energy = (x, a, b) => { let s = 0; for (let i = a; i < b; ++i) s += x[i] * x[i]; return 10 * Math.log10(s / (b - a) + 1e-12); };
[[1, 1024], [2, 2048], [3, 4096]].forEach(([k, delay]) => {
  const n = [5, 32, 128, 256][k], r = withParams({ bands: k }), from = 24000, d = energy(r.L, from + delay, 139000 + delay) - energy(house.L, from, 139000);
  check(r.L.every(Number.isFinite) && top(r.L) < .995 && Math.abs(d) < 1, `${n} bands: finite, as loud as five to ${d.toFixed(2)} dB, the bass gives ${Math.max(...r.most.slice(14, 19)).toFixed(1)} dB, the synth ${Math.max(...r.most.slice(19, 24)).toFixed(1)} (five: ${Math.max(...house.most.slice(14, 19)).toFixed(1)}, ${Math.max(...house.most.slice(19, 24)).toFixed(1)})`);
  const none = s => { s.fill(0, 0, 15); }, a = withParams({ bands: k }, { change: none }), b = play(now, S1, { scene: 2, change: none }); let e = 0; for (let i = 9600; i < b.L.length - delay; ++i) e = Math.max(e, Math.abs(a.L[i + delay - 1] - b.L[i])); check(e < .06, `${n} bands with nothing to give: the same, only ${(delay / 48).toFixed(0)} ms later (to ${e.toExponential(1)}: the room's and the mix's releases follow the strokes)`);
});
for (const [name, meters] of [["breathing", [29, 30, 31, 32]], ["carve", [14, 19]], ["crush", [5]], ["density", [10, 11]], ["bloom", null]]) { const r = withParams({ [name]: 1 }), sum = x => meters.reduce((s, i) => s + x.most[i], 0); check(r.L.every(Number.isFinite) && top(r.L) < .995 && far(r.L, house.L) > 1e-3 && (!meters || sum(r) > sum(house) + .3), `${name} at full: ${meters ? sum(house).toFixed(1) + " -> " + sum(r).toFixed(1) + " dB" : "heard"}, top ${top(r.L).toFixed(2)}`); }
{ const t0 = performance.now(); withParams({ bands: 0 }, { secs: 8 }); const t1 = performance.now(); withParams({ bands: 2 }, { secs: 8 }); const t2 = performance.now(); withParams({ bands: 3 }, { secs: 8 }); const t3 = performance.now(); check((t2 - t1) / 8000 < .8, `time, of real time: five bands ${((t1 - t0) / 80).toFixed(1)} %, 128 ${((t2 - t1) / 80).toFixed(1)} %, 256 ${((t3 - t2) / 80).toFixed(1)} %`); }
process.exit(failed ? 1 : 0);
