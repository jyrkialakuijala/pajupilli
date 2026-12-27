// Checks the variations bar by bar, without sound: every style, 40 cycles, each length. node vary.mjs
import fs from "node:fs";
const here = new URL(".", import.meta.url), mod = await WebAssembly.compile(fs.readFileSync(new URL("build/engine.wasm", here)));
const page = fs.readFileSync(new URL("page.html", here), "utf8"), cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
const { P, STYLES, takeStyle, SEMI } = new Function(cut("const ROWS =", "const $ =") + cut("const fresh =", "const pack =") + cut("function cellsOf", "// A new beat") + "return { P, STYLES, takeStyle, SEMI };")();
const imp = {}; for (const i of WebAssembly.Module.imports(mod)) (imp[i.module] ??= {})[i.name] = () => 0;
const e = new WebAssembly.Instance(mod, imp).exports; e._initialize?.(); e.bb_init(11, 12);
let failed = 0; const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); };
const use = (s, mix = Array(14).fill(1)) => { new Uint8Array(e.memory.buffer, e.bb_cells(), 1792).set(s.cells); new Float32Array(e.memory.buffer, e.bb_params(), s.params.length).set(s.params); new Float32Array(e.memory.buffer, e.bb_mix(), 14).set(mix); };
const bar = (slot, n) => { e.bb_try_bar(slot, n); return new Uint8Array(e.memory.buffer, e.bb_played(), 448).slice(); };
const strayed = b => b.reduce((n, c) => n + !!(c & 24), 0), seen = Array(28).fill(0), bad = { bass: 0, one: 0, back: 0, clash: 0, full: 0, lost: 0, first: 0, clear: 0, same: 0 };
const place = [...Array(8)].map(() => ({ bars: 0, added: 0, rests: 0, breaks: 0, strokes: 0 })), backs = { 4: 0, 8: 0, 16: 0 }, home = {}, kindsOfBreak = Array(5).fill(0);
const styles = STYLES.map(takeStyle); for (const s of styles) s.params[P.home] = 1; let rested = 0, bars = 0;
for (const s of styles) for (const cycle of [4, 8, 16, 32]) {
  s.params[P.vary] = 1; s.params[P.cycle] = cycle; use(s); const kept = [];
  for (let n = 0; n < 40 * 8; ++n) {
    const slot = n & 1, b = bar(slot, n), k = strayed(b), mine = s.cells.subarray(slot * 448, slot * 448 + 448), broke = e.bb_bar_break(), back = e.bb_bar_back(), q = place[n & 7]; kept.push({ b, broke }); bars++;
    if (n === 0) bad.first += k > 0;
    q.bars++; if (broke < 0) { q.plain = (q.plain || 0) + 1; for (const c of b) { q.added += !!(c & 8); q.rests += !!(c & 16); q.strokes += !!(c && !(c & 16)); } } else { q.breaks++; kindsOfBreak[broke]++; }
    if (broke < 0) { const h = home[cycle] ??= [...Array(cycle)].map(() => [0, 0]); h[n % cycle][0] += k; h[n % cycle][1]++; }
    if (back) { backs[back]++; const was = kept[n - back]; if (broke < 0 && was.broke < 0 && (n & 7) && ((n - back) & 7) && b.some((c, i) => c !== was.b[i])) bad.same++; }
    if (n && !(n & 7) && !(b[0] && !(b[0] & 16))) bad.clear++;
    for (let i = 0; i < 448; ++i) { if ((b[i] & 8 && mine[i]) || (!(b[i] & 8) && (b[i] & 7) !== mine[i])) bad.lost++; if (b[i] & 8) seen[i >> 4]++; if (b[i] & 16) rested++; }
    if (mine[0] && b[0] & 16) bad.one++;
    if (broke < 0) for (const r of [1, 2]) for (const t of [4, 8, 12]) if (b[r * 16 + t] & 16) bad.back++;
    let bass = -1; for (let t = 0; t < 32; ++t) { const st = t & 15, on = [...Array(8).keys()].filter(d => b[(12 + d) * 16 + st] && !(b[(12 + d) * 16 + st] & 16)); if (on.length > 1) bad.bass++; if (on.length) bass = on[0];
      if (t > 15) { const syn = [...Array(8).keys()].filter(d => b[(20 + d) * 16 + st] && !(b[(20 + d) * 16 + st] & 16)); if (syn.length > 3) bad.full++; for (const d of syn) if (broke < 0 && b[(20 + d) * 16 + st] & 8 && bass >= 0 && !s.params[P.chords]) { const iv = ((SEMI[s.params[P.scale]][d] - SEMI[s.params[P.scale]][bass]) % 12 + 12) % 12; if ([1, 11, 6].includes(iv)) bad.clash++; } } }
  }
}
const per = (q, x) => q[x] / q.plain, busy = place.map(q => per(q, "strokes")), breaks = place.map(q => q.breaks / q.bars), allBacks = backs[4] + backs[8] + backs[16];
console.log("     bar & 7:               0     1     2     3     4     5     6     7");
for (const [n, x] of [["strokes (no break)", busy], ["added", place.map(q => per(q, "added"))], ["breaks, %", breaks.map(x => 100 * x)]]) console.log("     " + n.padEnd(19) + x.map(v => v.toFixed(1).padStart(6)).join(""));
check(!bad.first, "the very first bar is the pattern itself"); check(!bad.clear, "bar & 7 = 0 always has its kick on one");
check(busy.every((x, i) => !i || x > busy[0]) && busy[6] === Math.max(...busy) && busy[4] < busy[3], "bar 0 is the simplest, bar 6 the fullest, bar 4 a breath");
check(breaks[7] > .8 && breaks[7] / breaks.reduce((a, b) => a + b) > .75 && !breaks[0], `breaks: ${(100 * breaks[7] / breaks.reduce((a, b) => a + b)).toFixed(0)} % of them in bar 7, none in bar 0; by kind ${kindsOfBreak.join(" ")}`);
check(allBacks / bars > .08 && allBacks / bars < .4 && backs[4] && backs[8] && backs[16], `bars gone back to a simpler one: ${(100 * allBacks / bars).toFixed(0)} % (4 bars ago ${backs[4]}, 8: ${backs[8]}, 16: ${backs[16]})`);
check(!bad.same, "a bar gone back to plays just what that one played");
check(!bad.lost, "the pattern's own strokes are kept as they are, or marked as resting");
check(!bad.one && !bad.back, "the kick on one never rests, the backbeats only in a break"); check(!bad.bass, "one bass note at a time"); check(!bad.full, "never more synth notes at once than its voices");
check(bad.clash === 0, `added synth notes a semitone or tritone from the bass: ${bad.clash}`);
check(seen.filter((x, r) => r < 12 && x > 0).length >= 11, "drum rows added to: " + seen.slice(0, 12).join(" ")); check(seen.slice(12, 20).some(Boolean) && seen.slice(20).some(Boolean) && rested > 0, "bass, synth added to; strokes rested: " + rested);
for (const c of [4, 8, 16, 32]) console.log(`     home in ${c} bars, steps away: ` + home[c].map(x => x[1] ? (x[0] / x[1]).toFixed(0) : "break").join(" "));
{ const s = styles[0], mix = Array(14).fill(0); mix[0] = 1; use(s, mix); let m = 0; for (let n = 0; n < 160; ++n) bar(0, n).forEach((c, i) => { if (c & 8 && i >> 4) m++; }); check(!m, "nothing is added to a muted row"); }
{ const s = styles[0]; s.params[P.vary] = 0; use(s); let m = 0; for (let n = 0; n < 64; ++n) m += strayed(bar(n & 1, n)); check(!m, "amount 0: always the pattern"); }
{ const free = [0, 4, 9, 12], s = styles[4]; s.params[P.vary] = 1; s.params[P.cycle] = 8; use(s); new Uint8Array(e.memory.buffer, e.bb_free(), 14).set([...Array(14).keys()].map(t => free.includes(t) ? 1 : 0));
  let held = 0, open = 0; for (let n = 0; n < 800; ++n) bar(n & 1, n).forEach((c, i) => { if (c & 24) { const r = i >> 4, t = r < 12 ? r : r < 20 ? 12 : 13; free.includes(t) ? open++ : held++; } });
  check(!held && open > 0, `tracks closed to the variations: ${held} changes, the open ones ${open}`);
  let b; for (let n = 0; !(b?.some((c, i) => c & 8 && i >> 4 === 9)) && n < 800; ++n) b = bar(0, n); new Uint8Array(e.memory.buffer, e.bb_free(), 14).fill(0); e.bb_changed(); check(strayed(new Uint8Array(e.memory.buffer, e.bb_played(), 448)) === 0, "closed while it plays: as drawn at once"); new Uint8Array(e.memory.buffer, e.bb_free(), 14).fill(1); }
{ const s = styles[0]; s.cells.fill(0); s.params[P.vary] = 1; s.params[P.cycle] = 8; use(s); const got = new Set(); for (let n = 0; n < 400; ++n) bar(0, n).forEach((c, i) => { if (c & 8) got.add(i >> 4); }); check([0, 4].every(r => got.has(r)) && (got.has(1) || got.has(2)) && [...got].some(r => r >= 12 && r < 20) && [...got].some(r => r >= 20), "blanks filled: kick, backbeat, hats, bass and synth in an empty pattern"); }
{ // part of the way home: how far each cycle's first bar is from the pattern, and whether it wanders off for good
  const away = home => { let early = 0, late = 0, m = 0, peak = 0, k = 0, line = [0, 0]; for (const s of styles) { s.params[P.vary] = .8; s.params[P.cycle] = 16; s.params[P.home] = home; use(s); for (let n = 0; n < 16 * 60; ++n) { const b = bar(0, n), d = strayed(b); if (n && n % 16 === 0) { m++; if (n < 16 * 10) early += d / 9; else late += d / 50; } if (n % 16 === 6) peak += d, k++; b.forEach((c, i) => { if (c & 16 && i >> 4 >= 12) line[i >> 4 >= 20 ? 1 : 0]++; }); } } return { early: early / styles.length, late: late / styles.length, peak: peak / k, line }; };
  const h = [1, .75, .5, .25, 0].map(away); console.log("     16 bars, steps away at the cycle's first bar, home 100, 75, 50, 25, 0 %: " + h.map(x => x.late.toFixed(1)).join(", ") + "; in the fullest bar: " + h.map(x => x.peak.toFixed(1)).join(", "));
  check(h.every((x, i) => !i || x.late > h[i - 1].late), "the less home, the farther from the pattern a cycle begins"); check(h.slice(0, 4).every(x => x.late < 1.35 * x.early + 2), "it wanders, and not farther and farther: " + h.map(x => `${x.early.toFixed(1)} -> ${x.late.toFixed(1)}`).join(", "));
  check(h[2].line.every(Boolean), `the bass's and the synth's own notes moved or rested: ${h[2].line.join(", ")}`); }
process.exit(failed ? 1 : 0);
