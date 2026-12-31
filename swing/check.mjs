// The page's engine without a page: every voicing and the ends of every setting played, the sound finite and within bounds, silence after Stop,
// and how much processor time it takes, of real time. node check.mjs [halves] [fronts] [settings] [scenes] [dances] [endings] (all of them; each can run beside the others)
import fs from "node:fs";
const bytes = fs.readFileSync(new URL("build/engine.wasm", import.meta.url));
const any = new Proxy({}, { get: () => () => 0 });
const wake = async part => { const x = (await WebAssembly.instantiate(bytes, { env: any, wasi_snapshot_preview1: any })).instance.exports; x._initialize?.(); x.sw_init(0, 1, part); return x; };
const e = await wake(7);
let bad = 0; const N = 2048, asked = process.argv.slice(2), wants = w => !asked.length || asked.includes(w);
const play = secs => { let peak = 0, sum = 0, n = 0; const all = [], t = process.cpuUsage().user;
  for (; n < secs * 48000; n += N) { e.sw_render(N); e.sw_finish(N); const l = new Float32Array(e.memory.buffer, e.sw_out(), N); all.push(l.slice()); for (const v of l) { if (!Number.isFinite(v)) peak = Infinity; peak = Math.max(peak, Math.abs(v)); sum += v * v; } }
  return { peak, db: 10 * Math.log10(sum / n + 1e-20), share: (process.cpuUsage().user - t) / 1e6 / (n / 48000), all }; };
const say = (what, r, ok) => { bad += !ok; console.log(`${ok ? "ok  " : "BAD "} ${what}: peak ${r.peak.toFixed(3)}, ${r.db.toFixed(1)} dB, ${(100 * r.share).toFixed(0)} % of real time`); };
// The page's three parts (the reeds and voices, the rhythm section, the brass), added, are the whole band; and what each takes, in the last A, where everyone plays.
if (wants("halves")) {
  const all = []; for (const part of [7, 1, 2, 4]) all.push(await wake(part));
  const took = [0, 0, 0, 0], secs = 6, from = 2; let off = 0, most = 0, n = 0, apart = 0, lines = 0;
  const out = x => new Float32Array(x.memory.buffer, x.sw_out(), 8192);
  for (const x of all) x.sw_set(17, 0), x.sw_set(11, 0), x.sw_play(1), x.sw_from(24);
  for (; n < secs * 48000; n += N) {
    if (n === 30 * N) for (const x of all) x.sw_set(0, 120), x.sw_set(8, 1), x.sw_set(23, 0.6), x.sw_set(24, 1), x.sw_from(30);  // (and into a shout, which is all three's)
    all.forEach((x, k) => { const t = process.cpuUsage().user; x.sw_render(N); if (n >= from * 48000) took[k] += process.cpuUsage().user - t; });
    // (the lines the band asks for, here only tones: all the parts must ask for the same ones, and play their own voices of them)
    for (const slot of [0, 1]) { const asks = all.map(x => Array.from(new Int32Array(x.memory.buffer, x.sw_ask(slot), 5))); if (asks.some(a => a.join() !== asks[0].join())) apart++; const a = asks[0]; if (!a[0]) continue; lines++;
      for (const x of all) { for (let who = 0; who < 8; ++who) { const p = x.sw_cry(a[0], who, 48000); if (p) new Float32Array(x.memory.buffer, p, 48000).forEach((_, k, v) => v[k] = Math.sin(k * (0.02 + 0.003 * who))); } x.sw_cried(a[0]); } }
    const into = new Float32Array(all[1].memory.buffer, all[1].sw_in(), 8192);
    for (const x of all.slice(2)) out(x).forEach((v, k) => { if (k % 4096 < N) into[k] += v; });
    all[0].sw_finish(N); all[1].sw_finish(N);
    const p = out(all[0]), q = out(all[1]); for (let k = 0; k < N; ++k) off = Math.max(off, Math.abs(p[k] - q[k])), most = Math.max(most, Math.abs(p[k]));
  }
  const ok = off < 1e-3 * most && !apart && lines > 0; bad += !ok;
  console.log(`${ok ? "ok  " : "BAD "} three parts against the whole, ${lines} lines asked for alike: apart by ${off.toExponential(1)} of ${most.toFixed(3)}; of real time: ` + ["whole", "reeds", "rhythm", "brass"].map((w, k) => `${w} ${(took[k] / 1e4 / (n / 48000 - from)).toFixed(0)} %`).join(", "));
}
e.sw_play(1);
const [from, step] = (asked.find(a => /^\d+\/\d+$/.test(a)) || "0/1").split("/").map(Number);  // (scenes 1/3: every third from the second, to share the work)
if (wants("fronts")) {
const first = play(8); say("as it opens", first, first.peak < 1 && first.db > -40);
for (const v of [0, 1, 2]) { e.sw_set(8, v); play(2.8); const r = play(2); say("voicing " + v, r, r.peak < 1 && r.db > -40); }
for (const v of [1, 2]) { e.sw_set(11, v); play(1.5); const r = play(3); say(["", "the whistler", "the singers"][v], r, r.peak < 1 && r.db > -40); e.sw_from(24); play(3); const q = play(3); say("  and the last eight", q, q.peak < 1 && q.db > -40); e.sw_from(0); }
}
e.sw_set(11, 0);
if (wants("settings")) {
const usual = Array.from({ length: 25 }, (_, p) => e.sw_get(p));
for (let p = 0; p < 25; ++p) if (p !== 8 && p !== 11 && (p < 16 || p > 19)) for (const v of [-1e9, 1e9]) { e.sw_set(p, v); play(1); const r = play(2); say(`setting ${p} at ${e.sw_get(p).toFixed(3)}`, r, r.peak < 1.2 && r.db > -45); usual.forEach((v, q) => e.sw_set(q, v)); }
}
// Every scene's opening and its return after a chorus, slow and serious, and fast and joking.
if (wants("scenes")) for (let k = from; k < 27; k += step) for (const [energy, humour] of [[0.1, 0.1], [0.95, 1]]) {
  e.sw_set(14, energy); e.sw_set(15, humour); e.sw_set(16, k); e.sw_from(-1); play(0.5);
  const r = play(5); say(`scene ${k} at ${e.sw_get(0)} a minute, opening`, r, r.peak < 1 && r.db > -48 && e.sw_bar() >= 32);
  e.sw_from(31); play(1.2 * 240 / e.sw_get(0)); const q = play(4); say("  and its return", q, q.peak < 1 && q.db > -48 && e.sw_bar() >= 32);
}
// Every ending: from the last A part's sixth bar; the band is told to end, does, and rests in silence until it is told to play.
if (wants("endings")) for (let k = 1 + from; k <= 20; k += step) {
  e.sw_set(14, k % 3 / 2.5); e.sw_set(15, 0.5); e.sw_set(18, 0); e.sw_set(11, k % 3); e.sw_set(19, k); e.sw_set(6, 0); e.sw_play(1); e.sw_from(30); e.sw_end(1); play(0.3 + 240 / e.sw_get(0));
  let n = 0, most = 0; const seen = new Set(); while (e.sw_bar() !== 128 && ++n < 80) { const r = play(0.5); most = Math.max(most, r.peak); seen.add(e.sw_bar()); }
  play(1.5); const r = play(1); say(`ending ${k} at ${e.sw_get(0)} a minute, ${n / 2} s, then silence`, r, e.sw_bar() === 128 && most < 1 && most > 0.01 && [...seen].some(b => b >= 96) && r.db < -50);
  e.sw_play(0); e.sw_play(1); play(0.5); const q = play(3); say("  and the next song begins", q, e.sw_bar() >= 32 && e.sw_bar() < 64 && q.db > -48);
}
e.sw_set(11, 0); e.sw_set(19, 0);
// Every dance: its steps, its rhythm section and the tune.
if (wants("dances")) for (let d = 1; d < 6; ++d) for (const humour of [0.1, 1]) {
  e.sw_set(14, 0.5); e.sw_set(15, humour); e.sw_set(18, d); e.sw_set(16, 16); e.sw_from(-1); play(0.5); const r = play(5); say(`dance ${d} at ${e.sw_get(0)} a minute, opening`, r, r.peak < 1 && r.db > -48);
  e.sw_from(6); play(1); const q = play(5); say("  and the tune", q, q.peak < 1 && q.db > -40);
}
e.sw_set(6, 0); e.sw_play(0); play(4); const s = play(1); say("after Stop", s, s.db < -65);
process.exit(bad ? 1 : 0);
