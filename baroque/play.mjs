// Plays a file through the page's engine without a page, in this process: node play.mjs IN.mid OUT.wav [name=value ...]
// only=ch1,ch2 instruments=flute=baroque-flute,... room=smallhall style=baroque start=S until=S pitch=415; levels=ch7=0.36,... (a gain; the page plays a harpsichord's continuo at 0.36); NAME=value in capitals: a knob (PJ_...).
// Prints the processor time it took to be ready, and that a second of sound takes.
import fs from "node:fs"; import { createRequire } from "node:module";
const [src, out, ...rest] = process.argv.slice(2), o = { only: "", instruments: "", room: "smallhall", style: "baroque", start: 0, until: 10, pitch: 415, levels: "" }, knobs = {};
for (const a of rest) { const k = a.slice(0, a.indexOf("=")), v = a.slice(a.indexOf("=") + 1); if (/^[A-Z]/.test(k)) knobs[k] = v; else o[k] = v; }
const dir = new URL("build/", import.meta.url), make = createRequire(import.meta.url)(dir.pathname + "engine.js"), now = () => process.cpuUsage().user / 1e3 + process.cpuUsage().system / 1e3, t0 = now();
let ready = 0, notes = 0; const sound = [], said = [], power = {};
const gain = Object.fromEntries(o.levels.split(",").filter(Boolean).map(x => x.slice(2).split("=").map(Number)).map(([c, g]) => [c - 1, g]));
const m = await make({ wasmBinary: fs.readFileSync(new URL("engine.wasm", dir)), noInitialRun: true, print: t => said.push(t), printErr: t => said.push(t),
  preRun: [m => { Object.assign(m.ENV, { PJ_THREADS: "1", PJ_ORGAN_THREADS: "1", PJ_ORGAN_RENDER_THREADS: "1", PJ_PLAY_UNTIL: String(+o.start + +o.until), HOME: "/home", ...knobs }); }],
  onNote: (t, c, k, v) => { notes += v > 0; }, onReady: s => { ready = now(); }, onSound: (c, k, a) => { if (gain[c] !== undefined) a = a.map(v => v * gain[c]); power[c] = (power[c] || 0) + a.reduce((s, v) => s + v * v, 0); if (sound[k]) a.forEach((v, i) => { sound[k][i] += v; }); else sound[k] = a.slice(); } });
const t1 = now(); m.FS.mkdirTree("/cal"); if (fs.existsSync(new URL("cal/", import.meta.url))) for (const f of fs.readdirSync(new URL("cal/", import.meta.url))) m.FS.writeFile("/cal/" + f, fs.readFileSync(new URL("cal/" + f, import.meta.url)));
m.FS.writeFile("/song", fs.readFileSync(src)); let r;
try { r = m.ccall("br_play", "number", ["string", "string", "string", "string", "string", "number", "number"], ["/song", o.only, o.instruments, o.room, o.style, +o.start, +o.pitch]); } catch (e) { r = e?.stack || JSON.stringify(e); }
const t2 = now(), n = sound.reduce((s, a) => s + a.length, 0) / 2, pcm = Buffer.alloc(44 + n * 8); let peak = 0, at = 44;
pcm.write("RIFF", 0); pcm.writeUInt32LE(36 + n * 8, 4); pcm.write("WAVEfmt ", 8); pcm.writeUInt32LE(16, 16); pcm.writeUInt16LE(3, 20); pcm.writeUInt16LE(2, 22); pcm.writeUInt32LE(48000, 24); pcm.writeUInt32LE(384000, 28); pcm.writeUInt16LE(8, 32); pcm.writeUInt16LE(32, 34); pcm.write("data", 36); pcm.writeUInt32LE(n * 8, 40);
for (const a of sound) for (const v of a) { peak = Math.max(peak, Math.abs(v)); if (!Number.isFinite(v)) peak = Infinity; pcm.writeFloatLE(v, at); at += 4; }
fs.writeFileSync(out, pcm); if (o.say) console.log(said.join("\n"));
console.log(`returned ${r}; woke ${((t1 - t0) / 1e3).toFixed(1)} s, ready ${((ready - t1) / 1e3).toFixed(1)} s, ${notes} notes, ${(n / 48000).toFixed(1)} s of sound, ${((t2 - ready) / 1e3 / (n / 48000)).toFixed(2)} s a second, peak ${peak.toFixed(3)}`);
console.log("levels: " + Object.entries(power).map(([c, p]) => `ch${+c + 1} ${(10 * Math.log10(p / (2 * n))).toFixed(1)} dB`).join(", "));
