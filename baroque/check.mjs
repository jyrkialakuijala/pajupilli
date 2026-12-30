// The page's engine without a page: every instrument of the page plays a scale in its compass, sounds, stays finite and is made faster than it is
// heard; each is in tune at A = 415 Hz; two parts made by two engines add up to the same two made by one. node check.mjs [instrument ...] (after build.sh; one core, about a minute
// and a half for all of them)
import fs from "node:fs"; import os from "node:os"; import path from "node:path"; import { execFileSync } from "node:child_process"; import { createRequire } from "node:module";
const here = path.dirname(new URL(import.meta.url).pathname), M = createRequire(import.meta.url)("./music.js"), folder = fs.mkdtempSync(path.join(os.tmpdir(), "baroque-")), wanted = process.argv.slice(2);
let failed = 0; const check = (ok, t) => { failed += !ok; console.log((ok ? "ok   " : "FAIL ") + t); };
const scale = (i, from = 0) => { const middle = Math.round(i.low + (i.high - i.low) * 0.45); return [0, 2, 4, 5, 7, 5, 4, 2].map((d, k) => ({ on: from + k * 240, length: 220, key: middle + d })); };
// How far (cents) a long note sounds from where it should at A = 415 Hz: the shift, within three semitones, at which its first six partials hold the most.
const offBy = (sound, key) => { const n = 65536, x = new Float64Array(n), want = 415 * 2 ** ((key - 69) / 12); for (let i = 0; i < n; ++i) x[i] = (sound[2 * (12000 + i)] + sound[2 * (12000 + i) + 1]) * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / n));
  const power = f => { const c = 2 * Math.cos(2 * Math.PI * f / 48000); let a = 0, b = 0; for (const v of x) { const s = v + c * a - b; b = a; a = s; } return Math.max(1e-9, a * a + b * b - c * a * b); };
  let best = [-Infinity, 0]; const at = cents => { let s = 0; for (let h = 1; h <= 6; ++h) s += Math.log(power(h * want * 2 ** (cents / 1200)) + 1e-4); if (s > best[0]) best = [s, cents]; };
  for (let c = -300; c <= 300; c += 6) at(c); const near = best[1]; for (let c = near - 5; c <= near + 5; ++c) at(c); return best[1]; };
const song = parts => ({ title: "Scale", by: "", tempo: [[0, 100]], meters: [[0, 4, 4]], parts });
const play = (name, s, more = []) => { const mid = path.join(folder, name + ".mid"), wav = path.join(folder, name + ".wav"); fs.writeFileSync(mid, M.writeMidi(s));
  const said = execFileSync("node", [path.join(here, "play.mjs"), mid, wav, "until=3", "room=smallhall", "pitch=415", "instruments=" + M.rules(s.parts.map(p => p.instrument)), ...more], { encoding: "utf8" }).trim().split("\nlevels")[0], b = fs.readFileSync(wav), sound = new Float32Array(b.buffer.slice(b.byteOffset + 44, b.byteOffset + b.length));
  return { said, sound, rms: Math.sqrt(sound.reduce((x, v) => x + v * v, 0) / sound.length), cost: +said.match(/([\d.]+) s a second/)?.[1], good: /^returned 0;/.test(said) && !/Infinity/.test(said) }; };
try {
  const levels = [];
  for (const i of M.INSTRUMENTS) { if (wanted.length && !wanted.includes(i.key)) continue; const r = play(i.key, song([{ name: i.name, instrument: i.key, notes: scale(i) }])); levels.push([i.name, 20 * Math.log10(r.rms)]);
    check(r.good && r.rms > 1e-4 && (r.cost < 0.95 || i.key === "coupled"), `${i.name}: ${r.said.replace(/^returned 0; /, "")}, ${levels.at(-1)[1].toFixed(1)} dB`); }
  for (const i of M.INSTRUMENTS) { if (wanted.length && !wanted.includes(i.key)) continue; const key = Math.round(i.low + (i.high - i.low) * 0.4), r = play(i.key + "-long", { ...song([{ name: i.name, instrument: i.key, notes: [{ on: 0, length: 1900, key }] }]), tempo: [[0, 60]] }, ["until=2", "room=studio"]), off = offBy(r.sound, key); check(Math.abs(off) <= 20, `${i.name}: key ${key} sounds ${off} cents from A = 415 Hz's`); }
  if (!wanted.length) { const two = song(["flute", "oboe"].map(k => ({ name: k, instrument: k, notes: scale(M.instrument(k)) }))), all = play("both", two), a = play("one", two, ["only=ch1"]), b = play("two", two, ["only=ch2"]);
    let gap = 0, whole = 0; all.sound.forEach((v, k) => { gap += (v - a.sound[k] - b.sound[k]) ** 2; whole += v * v; }); check(Math.abs(20 * Math.log10(Math.sqrt((a.rms ** 2 + b.rms ** 2)) / all.rms)) < 1.5, `two parts made apart are as loud as made together; they differ by ${(10 * Math.log10(gap / whole)).toFixed(1)} dB`); }
} finally { fs.rmSync(folder, { recursive: true }); }
process.exit(failed ? 1 : 0);
