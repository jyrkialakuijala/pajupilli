// Measures the feel knobs: when each part sounds and how hard, against the knobs at rest. KEEP=1 with a folder: only the after files are made anew. node feel.mjs [part: knobs, variations, or a pair's name; all without it] [folder for the listening pairs]
import fs from "node:fs";
import { K, lufs } from "./loudness.mjs";
const here = new URL(".", import.meta.url), load = f => fs.existsSync(new URL(f, here)) ? WebAssembly.compile(fs.readFileSync(new URL(f, here))) : null;
const now = await load("build/engine.wasm"), old = await load("build/before.wasm");  // (before.wasm: an earlier build, if there is one)
const page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, takeStyle };")();
function render(mod, s, secs, change, at = 1e9) {
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, 6);
  const put = () => { new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(mod === old ? s.params.slice(0, 22) : s.params); new Float32Array(e.memory.buffer, e.bb_mix(), 14).fill(1); e.bb_changed(); };
  if (e.bb_free) new Uint8Array(e.memory.buffer, e.bb_free(), 14).set(s.hold.map(h => h ? 0 : 1));
  put(); e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); e.bb_chain(s.chain ? 3 : 1, 0); e.bb_play(1);
  const n = Math.ceil(secs * 375), L = new Float32Array(n * 128), R = new Float32Array(n * 128);
  for (let b = 0; b < n; ++b) {
    if (b === Math.floor(at * 375)) { change(s); put(); }
    e.bb_render(128); const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.set(o.subarray(0, 128), b * 128); R.set(o.subarray(128), b * 128);
  }
  return [L, R];
}
const part = process.argv[2] || "all", doing = p => part === "all" || part === p;
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); };
const one = (row, steps, set) => { const s = takeStyle(STYLES[0]); s.params[P.laid] = 0; s.params[P.energy] = .5; s.cells.fill(0); s.chain = false; s.kit = 1; for (const k of ["drive", "space", "echo", "pump", "swing", "human"]) s.params[P[k]] = 0; for (const x of steps) s.cells[row * 16 + x] = 2; Object.assign(s.params, set); return s; };
const onset = x => { let m = 0; for (const v of x.subarray(0, 24000)) m = Math.max(m, Math.abs(v)); return x.findIndex(v => Math.abs(v) > .15 * m) / 48; };
if (doing("knobs")) {
if (old) for (const st of [STYLES[1], STYLES[4]]) { const s = takeStyle(st); s.params[P.human] = 0; s.params[P.laid] = 0; s.params[P.energy] = .5; const a = render(old, s, 4)[0], b = render(now, s, 4)[0]; let d = 0; a.forEach((x, i) => d = Math.max(d, Math.abs(x - b[i]))); check(d === 0, `${st.name}: knobs at rest, human 0: greatest difference from before ${d}`); }
const at = {};
for (const [n, row] of [["kick", 0], ["snare", 1], ["closed hat", 4], ["bass", 12], ["synth", 20]]) {
  const t = [-1, 0, 1].map(v => onset(render(now, one(row, [0], { [P.laid]: v, [P.tempo]: 90 }), .5)[0])); at[n] = [t[0] - t[1], t[2] - t[1]];
  check(t[0] < t[1] && t[1] < t[2], `${n}: pushing ${at[n][0].toFixed(1)} ms, laid back +${at[n][1].toFixed(1)} ms`);
}
check(Math.abs(at.kick[1] - at.bass[1]) <= 6, "kick and bass together, laid back"); check(at.snare[1] - at.kick[1] > 10, "the backbeat well behind the kick");
const peaks = set => { const x = render(now, one(4, [...Array(16).keys()], { [P.tempo]: 90, ...set }), 5.4)[0], out = []; for (let s = 0; s < 32; ++s) { let m = 0; const a = Math.round((s / 6 + .02) * 48000); for (let i = a; i < a + 7000; ++i) m = Math.max(m, Math.abs(x[i])); out.push(20 * Math.log10(m)); } return out; };
const mean = a => a.reduce((x, y) => x + y) / a.length, sd = a => { const m = mean(a); return Math.sqrt(mean(a.map(x => (x - m) ** 2))); };
const range = [0, .5, 1].map(v => { const p = peaks({ [P.energy]: v }); return [mean(p.filter((_, i) => !(i & 3))) - mean(p.filter((_, i) => i & 1)), mean(p)]; });
console.log("     hats, beats over odd sixteenths: " + ["calm", "drawn", "driving"].map((n, i) => `${n} ${range[i][0].toFixed(1)} dB`).join(", "));
check(range[2][0] > range[1][0] + 3 && Math.abs(range[0][0] - range[1][0]) < 1.5 && range[0][1] < range[1][1], "driving deepens the accents; calm is softer and does not turn them round");
const hands = [0, .5, 1].map(v => sd(peaks({ [P.human]: v })));
check(hands[1] > hands[0] + .15 && hands[1] < hands[2], "hats, stroke to stroke: human 0, 50, 100 %: " + hands.map(x => x.toFixed(2)).join(", ") + " dB");
for (const v of [-1, 1]) for (const e of [0, 1]) { const s = takeStyle(STYLES[1]); s.params[P.laid] = v; s.params[P.energy] = e; s.params[P.human] = 1; s.params[P.tempo] = 200; const [L] = render(now, s, 4); let m = 0, bad = 0; for (const x of L) { m = Math.max(m, Math.abs(x)); bad += !Number.isFinite(x); } check(!bad && m > .1 && m < .99, `both ends at 200 BPM: laid ${v}, energy ${e}: peak ${m.toFixed(2)}`); }
}
if (doing("variations")) { // the variations: tracks closed to them sound just as drawn, and a phrase's first bar has a little more energy
  const st = STYLES.find(x => x.name === "Disco"), bar = 240 / st.tempo, play = set => { const s = takeStyle(st); s.params[P.human] = 0; set(s); return render(now, s, 9.05 * bar)[0]; };
  const plain = play(() => {}), closed = play(s => { s.params[P.vary] = 1; s.hold.fill(true); }), only = play(s => { s.params[P.vary] = 1; s.hold.fill(true); s.hold[1] = false; s.cells.fill(0); s.cells.set([0, 4, 8, 12].map(() => 2), 0); for (const k of [0, 1]) for (const t of [4, 12]) s.cells[(k * 28 + 1) * 16 + t] = 2; for (const k of [0, 1]) s.cells.fill(0, k * 448, k * 448 + 16); });
  check(plain.every((x, i) => x === closed[i]), "every track closed to the variations: the sound is sample for sample the pattern's");
  const top = (x, b, t) => { let m = 0; const a = Math.round(((b + t / 16) * bar + .03) * 48000); for (let i = a; i < a + 5000; ++i) m = Math.max(m, Math.abs(x[i])); return 20 * Math.log10(m); };
  const lift = top(only, 8, 4) - top(only, 0, 4); check(lift > .5 && lift < 4, `the snare's backbeat in bar 8 (& 7 = 0) over the very first bar's: +${lift.toFixed(1)} dB`);
}
const dir = process.argv[3];
if (dir) for (const [name, style, change, secs = 14, bars = 0, base = () => {}, level = false] of [  // (base: both files' settings from the beginning; level: the after as loud as the before)
  ["laid-back", "Boom bap", s => { s.params[P.laid] = .8; }], ["energy", "Disco", s => { s.params[P.energy] = 1; }], ["human", "Chicago house", s => { s.params[P.human] = 1; }], ["phrase", "Disco", s => { s.params[P.vary] = .8; s.params[P.cycle] = 16; s.params[P.home] = 1; }, 20, 7],
  ["punch", "Chicago house", s => { s.params[P.punch] = .8; }, 14, 0, undefined, true], ["glue", "Garage", s => { s.params[P.glue] = .8; }, 14, 0, undefined, true], ["both", "Boom bap", s => { s.params[P.punch] = .7; s.params[P.glue] = .7; }, 14, 0, undefined, true],
  ["home", "Acid house", s => { s.params[P.home] = .5; }, 22, 16, s => { s.params[P.vary] = .7; s.params[P.cycle] = 16; s.params[P.home] = 1; }]]) if (doing(name)) {
  const st = STYLES.find(x => x.name === style), bar = 240 / st.tempo, from = bars ? bars * bar - 2 + .02 : bar - 2 + .02 + (bar < 2 ? bar : 0), turn = from + 2 - .02, a = [["before", () => {}], ["after", change]]; let was;
  for (const [w, c] of a) {
    if (process.env.KEEP && w === "before") {  // (a new try at the after: the before is the file there is)
      const f = fs.readFileSync(`${dir}/${name}-before.wav`), v = new Int16Array(f.buffer.slice(f.byteOffset + 44, f.byteOffset + f.length)), from = Math.round(2.23 * 48000), ch = c => Float32Array.from({ length: v.length / 2 - from }, (_, i) => v[2 * (from + i) + c] / 32767);
      was = lufs(K(ch(0)), K(ch(1))); if (level) console.log(`     ${name} before, as it is: ${was.toFixed(1)} LUFS`); continue;
    }
    const s = takeStyle(st); s.params[P.laid] = 0; s.params[P.energy] = .5; s.params[P.human] = name === "human" ? 0 : s.params[P.human]; base(s);
    const [L, R] = render(now, s, from + secs, c, turn - .003), i0 = Math.round(from * 48000), n = L.length - i0, i1 = Math.round((turn + .25) * 48000), loud = lufs(K(L.subarray(i1)), K(R.subarray(i1))), to = level && w === "after" ? 10 ** ((was - loud) / 20) : 1; was = loud;
    for (let i = Math.round((turn - .003) * 48000), g = 1; i < L.length; ++i) { g += .0026 * (to - g); L[i] *= g; R[i] *= g; }  // (as quick as the knob itself)
    if (level) console.log(`     ${name} ${w}: ${loud.toFixed(1)} LUFS` + (to !== 1 ? `, set to ${was = loud + 20 * Math.log10(to), was.toFixed(1)}` : ""));
    const b = Buffer.alloc(44 + 4 * n);
    b.write("RIFF", 0); b.writeUInt32LE(36 + 4 * n, 4); b.write("WAVEfmt ", 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(48000, 24); b.writeUInt32LE(192000, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write("data", 36); b.writeUInt32LE(4 * n, 40);
    for (let i = 0; i < n; ++i) { b.writeInt16LE(Math.round(32767 * L[i0 + i]), 44 + 4 * i); b.writeInt16LE(Math.round(32767 * R[i0 + i]), 46 + 4 * i); }
    fs.writeFileSync(`${dir}/${name}-${w}.wav`, b);
  }
  const x = fs.readFileSync(`${dir}/${name}-before.wav`), y = fs.readFileSync(`${dir}/${name}-after.wav`); let i = 44; while (i < x.length && x[i] === y[i]) ++i;
  const off = Math.max(0, Math.floor((i - 44) / 4) - 96000);  // (the first changed stroke may come after the bar line: both files begin so much later)
  for (const [w, f] of [["before", x], ["after", y]]) { const g = Buffer.concat([f.subarray(0, 44), f.subarray(44 + 4 * off)]); g.writeUInt32LE(g.length - 8, 4); g.writeUInt32LE(g.length - 44, 40); fs.writeFileSync(`${dir}/${name}-${w}.wav`, g); }
  const first = (i - 44) / 192000 - off / 48000; check(first > 1.9 && first < 2.3, `${name} pair: ${((x.length - 44) / 192000 - off / 48000).toFixed(1)} s, first difference at ${first.toFixed(2)} s`);
}
process.exit(failed ? 1 : 0);
