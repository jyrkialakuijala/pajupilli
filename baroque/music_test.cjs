// The page's music without a sound: every piece written as MIDI and read again is the same, the continuo player's chords fit what the others play.
// node music_test.cjs [-step]   (-step: how much each movement's parts clash)
const fs = require("fs"), path = require("path"), M = require("./music.js"), pieces = ["pieces", "purcell"].flatMap(f => JSON.parse(fs.readFileSync(path.join(__dirname, `scores/${f}.json`), "utf8")));
const NAMES = ["C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"], short = { major: "", minor: "m", "dominant seventh": "7", diminished: "o", "minor seventh": "m7", "half-diminished": "h7", "diminished seventh": "o7", "major seventh": "M7" };
let bad = 0; const check = (ok, text) => { bad += !ok; if (!ok) console.log("BAD " + text); };
for (const piece of pieces) piece.movements.forEach((m, k) => {
  const song = M.unpack(piece, k), what = song.title, { bass: reads, keyboard } = M.continuoOf(piece, k), full = M.withContinuo(song, reads, keyboard), again = M.readMidi(M.writeMidi(full).buffer, what);
  check(keyboard === "none" || full.parts.length === song.parts.filter(p => !p.reads).length + 1, what + ": the continuo's bass was not found");
  check(full.parts.length <= 15, what + ": more parts than channels");
  full.parts.forEach((p, i) => { const q = again.parts[i], key = n => n.on + ":" + n.key, one = new Set(p.notes.map(key)), two = new Set(q ? q.notes.map(key) : []); check(q && one.size === two.size && [...one].every(x => two.has(x)), `${what}: ${p.name} is not the same when read again (${one.size}, ${two.size})`);
    const i2 = M.instrument(p.instrument), out = p.notes.filter(n => n.key < i2.low || n.key > i2.high); check(!out.length, `${what}: ${p.name} has ${out.length} notes outside the ${i2.name}'s compass (${Math.min(...out.map(n => n.key))} .. ${Math.max(...out.map(n => n.key))})`); });
  full.parts.forEach((p, i) => { const said = q => q.notes.map(n => n.word || "").join("|"); if (M.instrument(p.instrument).voice) check(said(p) === said(again.parts[i]) && again.parts[i].instrument === p.instrument && p.notes.some(n => n.word), `${what}: ${p.name}'s words or voice are not the same when read again`); });
  // In step: nobody plays on alone after all the others have ended, and the parts' lowest notes fit each other (a semitone counts 1, a tone 0.5, a tritone 0.3; each half crotchet).
  const lines = song.parts.filter(p => !p.reads && p.notes.length), ends = lines.map(p => Math.max(...p.notes.map(n => n.on + n.length))).sort((a, b) => b - a), W = [0, 1, 0.5, 0, 0, 0, 0.3]; let off = 0, met = 0;
  check(ends.length < 2 || ends[0] - ends[1] <= 17 * 480, `${what}: one part goes on alone for ${((ends[0] - ends[1]) / 480).toFixed(0)} crotchets`);
  const grids = lines.map(p => { const g = new Map(); for (const n of p.notes) for (let x = Math.ceil(n.on / 240); x < (n.on + n.length) / 240; ++x) g.set(x, Math.min(n.key, g.get(x) ?? 999)); return g; });
  grids.forEach((g, i) => { for (const h of grids.slice(0, i)) for (const [x, v] of g) if (h.has(x)) { const e = Math.abs(v - h.get(x)) % 12; off += W[Math.min(e, 12 - e)]; ++met; } });
  if (process.argv.includes("-step")) console.log(`STEP ${(off / Math.max(1, met)).toFixed(3)} ${what}`); check(off / Math.max(1, met) < 0.15, `${what}: the parts clash ${(off / met).toFixed(3)}: are they in step?`);
  if (keyboard === "none") return;
  // How much of the time a chord's note sounds a semitone from a longer note of another part.
  const bass = song.parts.find(p => p.name === reads), r = M.realise(song, bass), mine = r.notes.filter(n => n.velocity < 70), others = song.parts.flatMap(p => p.notes).sort((a, b) => a.on - b.on); let time = 0, clash = 0, from = 0;
  for (const n of mine) { time += n.length; while (from < others.length && others[from].on < n.on - 4000) ++from; for (let i = from; i < others.length && others[i].on < n.on + n.length; ++i) { const o = others[i], both = Math.min(o.on + o.length, n.on + n.length) - Math.max(o.on, n.on), d = Math.abs(o.key - n.key) % 12; if (both > 240 && (d === 1 || d === 11)) clash += both; } }
  const jumps = r.chords.slice(1).map((c, i) => Math.abs(c.hand[2] - r.chords[i].hand[2])).sort((a, b) => a - b);
  console.log(`${what}: ${r.chords.length} chords, ${(100 * clash / time).toFixed(1)} % of their time against a semitone, top voice moves ${jumps[jumps.length >> 1]} (most ${jumps.at(-1)}): ` + r.chords.slice(0, 14).map(c => NAMES[c.root] + short[c.kind]).join(" "));
  check(clash / time < 0.08, what + ": the chords clash");
});
console.log(bad ? bad + " bad" : "all well"); process.exit(bad ? 1 : 0);
