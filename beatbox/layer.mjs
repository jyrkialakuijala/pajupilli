// A listening pair of two builds of the engine: both files play the older one to 2 s, then the after goes on with the newer.
// SCENE=n: the after is in that scene (page.html's SCENES). SET=bands:2,breathing:.6: the after has these (page.html's P).
// BASE=solo:1: both have these. OLDN=n: the older build knows only the first n settings. SEED=n: another take. AT=s: the newer one from there on.
// DIRT=0 or 1: a guitar with less or neutral distortion in the after, all of it before.
// node layer.mjs OLD.wasm NEW.wasm NAME STYLE PUNCH GLUE FOLDER [seconds]
import fs from "node:fs";
import { K, lufs } from "./loudness.mjs";
const [oldF, newF, name, style, punch, glue, dir, secs = "14"] = process.argv.slice(2), here = new URL(".", import.meta.url);
const page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, takeStyle } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, takeStyle };")();
const st = STYLES.find(x => x.name === style), bar = 240 / st.tempo, from = process.env.AT ? +process.env.AT - 2 : bar - 2 + (bar < 2 ? bar : 0), turn = from + 2;
const settings = t => Object.fromEntries((t || "").split(",").filter(Boolean).map(x => [x.split(":")[0], +x.split(":")[1]])), base = settings(process.env.BASE), set = { ...base, ...settings(process.env.SET) };
async function render(f, scene) {
  const mod = await WebAssembly.compile(fs.readFileSync(f)), s = takeStyle(st); s.params[P.laid] = 0; s.params[P.energy] = .5; s.params[P.punch] = +punch; s.params[P.glue] = +glue; { if (scene !== undefined || process.env.BASE) s.params[P.scene] = +(process.env.SCENE || 0); for (const [k, v] of Object.entries(scene !== undefined ? set : base)) s.params[P[k]] = v; if (scene === undefined && process.env.OLDN) s.params.length = +process.env.OLDN; }
  const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
  const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(5, +(process.env.SEED || 6));
  new Uint8Array(e.memory.buffer, e.bb_cells(), s.cells.length).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); e.bb_changed();
  e.bb_kit(s.kit); e.bb_bass(s.bass); e.bb_synth(s.synth); if (scene !== undefined ? set.solo : base.solo) e.bb_solo(scene !== undefined ? set.solo : base.solo); if (process.env.DIRT && e.bb_solo_dirt_hold) e.bb_solo_dirt_hold(scene !== undefined ? +process.env.DIRT : 2); e.bb_chain(1, 0); e.bb_play(1);
  const late = f === newF && scene !== undefined ? [0, 1023, 2047, 4095][set.bands || 0] : 0;  // (many bands come later: brought back in step)
  const n = Math.ceil((from + +secs) * 375) + Math.ceil(late / 128), L = new Float32Array(n * 128), R = new Float32Array(n * 128);
  for (let b = 0; b < n; ++b) { e.bb_render(128); const o = new Float32Array(e.memory.buffer, e.bb_out(), 256); L.set(o.subarray(0, 128), b * 128); R.set(o.subarray(128), b * 128); }
  return [L, R].map(x => x.subarray(late, late + Math.ceil((from + +secs) * 375) * 128));
}
const a = await render(oldF), b = await render(newF, +(process.env.SCENE || 0)), i0 = Math.round(from * 48000), i1 = Math.round(turn * 48000), loud = x => lufs(K(x[0].subarray(i1)), K(x[1].subarray(i1)));
const la = loud(a), lb = loud(b), g = 10 ** ((la - lb) / 20); console.log(`${name}: before ${la.toFixed(1)} LUFS, after ${lb.toFixed(1)}, set to the before's`);
const after = a.map((x, c) => x.map((v, i) => { const m = Math.min(1, Math.max(0, (i - i1) / 240)); return v + m * (g * b[c][i] - v); }));  // (5 ms across)
let top = 0; for (const x of [...a, ...after]) for (const v of x) top = Math.max(top, Math.abs(v)); const down = Math.min(1, .98 / top);
for (const [w, x] of [["before", a], ["after", after]]) {
  const n = x[0].length - i0, h = Buffer.alloc(44 + 4 * n);
  h.write("RIFF", 0); h.writeUInt32LE(36 + 4 * n, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(2, 22); h.writeUInt32LE(48000, 24); h.writeUInt32LE(192000, 28); h.writeUInt16LE(4, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(4 * n, 40);
  for (let i = 0; i < n; ++i) for (const c of [0, 1]) h.writeInt16LE(Math.round(32767 * down * x[c][i0 + i]), 44 + 4 * i + 2 * c);
  fs.writeFileSync(`${dir}/${name}-${w}.wav`, h);
}
