// Do the parts talk, or do they step together? (S94 in Ideas.md)   node marching.cjs [-windows] [SHARE/OF]
// For every eight bars: `beat`, the share of a part's variance in velocity that its place in the bar explains (adjusted for the number of places; the mean over parts),
// and `alike`, the mean correlation between the parts' levels beat by beat (the notes struck on it). `march` is the root of their product, 0..1. Each movement is also spoiled on purpose (S90), and the
// meter must say so: `stepping`, every part with the same accents by the number of the beat, as strong as the movement's own variety.
const fs = require("fs"), path = require("path"), M = require("./music.js"), P = require("./players.js"), Q = 480, KEYS = ["harpsichord", "organ"];
const mean = v => v.reduce((a, b) => a + b, 0) / Math.max(1, v.length), median = v => v.slice().sort((a, b) => a - b)[v.length >> 1], clip = v => Math.max(0, Math.min(1, v));
function explained(notes, place) {  // adjusted R squared of velocity by place; null where there is too little to tell
  const groups = new Map(); for (const n of notes) { const k = place(n.on); groups.set(k, [...(groups.get(k) || []), n.velocity]); }
  const n = notes.length, k = groups.size, m = mean(notes.map(x => x.velocity)), all = notes.reduce((a, x) => a + (x.velocity - m) ** 2, 0); if (n < k + 6 || k < 2) return null; if (all < n * 0.25) return 0;
  let left = 0; for (const g of groups.values()) { const c = mean(g); left += g.reduce((a, v) => a + (v - c) ** 2, 0); } return clip(1 - left / (n - k) / (all / (n - 1)));
}
function correlation(a, b) {
  const both = [...a.keys()].filter(k => b.has(k)); if (both.length < 8) return null; const x = both.map(k => a.get(k)), y = both.map(k => b.get(k)), mx = mean(x), my = mean(y); let xy = 0, xx = 0, yy = 0;
  x.forEach((v, i) => { xy += (v - mx) * (y[i] - my); xx += (v - mx) ** 2; yy += (y[i] - my) ** 2; }); return xx < 1 || yy < 1 ? 0 : xy / Math.sqrt(xx * yy);
}
function marching(song) {
  const parts = song.parts.filter(p => !p.continuo && !KEYS.includes(p.instrument) && p.notes.length), meter = P.metersOf(song), end = Math.max(...parts.flatMap(p => p.notes.map(n => n.on))), out = [];
  for (let on = 0; on < end;) {
    const [bar0, beats, unit] = meter(on / Q), beat = 4 / unit * Q, bar = beats * beat, to = on + 8 * bar, own = parts.map(p => p.notes.filter(n => n.on >= on && n.on < to));
    const place = t => Math.round(((t - bar0 * Q) % bar) / 60), r = own.map(n => explained(n, place)).filter(v => v !== null);
    const curves = own.map(notes => { const sums = new Map(); for (const n of notes) { const b = Math.round(n.on / beat); if (Math.abs(n.on - b * beat) < 25) sums.set(b, Math.max(sums.get(b) ?? 0, n.velocity)); } return sums; }), c = [];
    for (let i = 0; i < curves.length; ++i) for (let j = 0; j < i; ++j) { const v = correlation(curves[i], curves[j]); if (v !== null) c.push(v); }
    if (r.length > 1 && c.length) { const x = mean(r), y = clip(mean(c)); out.push({ on, bar: Math.round((on / Q - bar0) * Q / bar) + 1, beat: x, alike: y, march: Math.sqrt(x * y) }); } on = to;
  }
  return out;
}
function stepping(song) {  // the same notes and the same spread of velocities, but dealt out by the beat number alone, alike in every part
  const meter = P.metersOf(song); return { ...song, parts: song.parts.map(p => { const m = mean(p.notes.map(n => n.velocity)), sd = Math.sqrt(mean(p.notes.map(n => (n.velocity - m) ** 2)));
    return { ...p, notes: p.notes.map(n => ({ ...n, velocity: Math.round(m + sd * ([-1.2, -0.6, 0.3, 0.9, 1.5][[0, 0.5, 1, 2, 3].indexOf(P.strength(n.on / Q, meter(n.on / Q)))] ?? 0)) })) }; }) };
}
module.exports = { marching, stepping };
if (require.main === module) {
  const pieces = JSON.parse(fs.readFileSync(path.join(__dirname, "scores/pieces.json"), "utf8")), [i, of] = (process.argv.find(a => /^\d+\/\d+$/.test(a)) || "0/1").split("/").map(Number), all = process.argv.includes("-windows"); let bad = 0, count = 0;
  pieces.forEach((piece, k) => { if (k % of !== i) return; piece.movements.forEach((m, j) => {
    const song = M.unpack(piece, j), now = P.perform(song, { seed: 1, cadenza: 0 }), w = marching(now); if (!w.length) return; ++count;
    const alone = marching(P.perform(song, { seed: 1, cadenza: 0, friends: 0 })), spoiled = marching(stepping(now)), f = (v, n = "march") => median(v.map(x => x[n])).toFixed(2), ok = +f(spoiled) > +f(w) + 0.1; if (!ok) ++bad;
    console.log(`${ok ? "   " : "BAD"} ${song.title.slice(-44).padEnd(44)} march ${f(w)} (beat ${f(w, "beat")}, alike ${f(w, "alike")}); without friends ${f(alone)}; stepping on purpose ${f(spoiled)} (beat ${f(spoiled, "beat")}, alike ${f(spoiled, "alike")})`);
    const mid = median(w.map(x => x.march)); for (const x of w) if (x.march > Math.max(0.5, mid + 0.2) || all) console.log(`      bar ${x.bar}: ${x.march.toFixed(2)} (beat ${x.beat.toFixed(2)}, alike ${x.alike.toFixed(2)})`);
  }); });
  console.log(`${count} movements, ${bad ? bad + " where the meter does not hear the stepping" : "the stepping is heard in all"}`); process.exit(bad ? 1 : 0);
}
