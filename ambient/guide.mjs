// The guidance language (GUIDANCE.md): lines of a time and values, "20.7 tension=0.30,solo=0.85", with # lines as names for the cues.
// The page has this file inside it (pack.py), check.mjs loads it.
// The last three say where the sound is (a picture's light): without any of them everything has its usual place.
export const PLACED = ["side", "height", "spread"], GUIDED = ["tension", "brightness", "electronic", "grains", "motion", "solo", ...PLACED], GUIDE_GRID = 2048;
export function readGuide(text) {  // -> { cues: [{ at, name, values }], length, peak }; an Error tells the line that is wrong
  const cues = []; let name = "";
  text.split(/\r?\n/).forEach((raw, i) => {
    const line = raw.trim(), wrong = why => { throw new Error(`Line ${i + 1}: ${why}`); };
    if (!line) return;
    if (line[0] === "#") { name = line.replace(/^#+\s*/, ""); return; }
    const [, when, rest] = /^(\S+)\s*(.*)$/.exec(line), t = /^(?:(\d+):)?(\d+(?:\.\d+)?)$/.exec(when);
    if (!t) wrong(`"${when.slice(0, 20)}" is not a time, such as 20.7 or 1:05.5`);
    const at = 60 * +(t[1] || 0) + +t[2], values = {};
    if (cues.length && at <= cues[cues.length - 1].at) wrong(`${when} is not after the cue before it`);
    for (const part of rest.split(",").map(p => p.trim()).filter(Boolean)) {
      const m = /^([a-z]+)\s*=\s*(\S+)$/i.exec(part), key = m?.[1].toLowerCase(), x = m ? Number(m[2]) : NaN;
      if (!m) wrong(`"${part.slice(0, 30)}" is not a name=value`);
      if (!GUIDED.includes(key)) wrong(`there is no "${key.slice(0, 20)}"; the names are ${GUIDED.join(", ")}`);
      if (key in values) wrong(`${key} is there twice`);
      if (!(x >= 0 && x <= 1)) wrong(`${key} is from 0 to 1, not ${m[2].slice(0, 20)}`);
      values[key] = x;
    }
    if (!Object.keys(values).length) wrong("a time without values");
    cues.push({ at, name, values }); name = "";
  });
  if (cues.length < 2) throw new Error("Guidance needs two cues or more.");
  if (cues.length > 500) throw new Error("Guidance has room for 500 cues.");
  const length = cues[cues.length - 1].at;
  if (length < 30 || length > 10800) throw new Error("The last cue is the end: from 0:30 to 180:00.");
  if (!cues.some(c => "solo" in c.values)) throw new Error("Some cue must say solo.");
  const solo = guideLine(cues, "solo"), tension = guideLine(cues, "tension");
  let peak = null, best = Infinity;
  for (const c of cues) { const x = 1000 * solo(c.at) - tension(c.at); if (c.at >= .1 * length && c.at <= .95 * length && x < best - 1e-9) best = x, peak = c.at; }
  if (peak === null) throw new Error("The culmination needs a cue between a tenth of the length and 95 % of it.");
  return { cues, length, peak };
}
// One value over time: through every cue that names it, smooth, and never beyond the values on either side (a monotone cubic, Fritsch-Carlson).
export function guideLine(cues, key) {
  const p = cues.filter(c => key in c.values), n = p.length;
  if (!n) return !PLACED.includes(key) ? () => .3 : cues.some(c => PLACED.some(k => k in c.values)) ? () => key === "spread" ? .3 : .5 : () => -1;  // (-1: no places)
  const x = p.map(c => c.at), y = p.map(c => c.values[key]), d = x.slice(1).map((v, i) => (y[i + 1] - y[i]) / (v - x[i]));
  const m = y.map((_, i) => { if (!i || i === n - 1 || d[i - 1] * d[i] <= 0) return 0; const a = x[i] - x[i - 1], b = x[i + 1] - x[i]; return 3 * (a + b) / ((2 * b + a) / d[i - 1] + (b + 2 * a) / d[i]); });
  return t => { if (t <= x[0]) return y[0]; if (t >= x[n - 1]) return y[n - 1]; let i = 0; while (t > x[i + 1]) ++i; const h = x[i + 1] - x[i], u = (t - x[i]) / h, v = 1 - u;
    return y[i] * (1 + 2 * u) * v * v + m[i] * h * u * v * v + y[i + 1] * u * u * (3 - 2 * u) - m[i + 1] * h * u * u * v; };
}
// For the engine: the nine lines one after another, each at GUIDE_GRID + 1 places from the start to the end, and the cues' times.
export function guideTables({ cues, length, peak }) {
  const lines = new Float32Array(GUIDED.length * (GUIDE_GRID + 1)); GUIDED.forEach((k, j) => { const f = guideLine(cues, k); for (let i = 0; i <= GUIDE_GRID; ++i) lines[j * (GUIDE_GRID + 1) + i] = f(length * i / GUIDE_GRID); });
  return { length, peak, lines, at: Float32Array.from(cues, c => c.at) };
}
export function giveGuide(e, g) { new Float32Array(e.memory.buffer, e.am_guide_lines(), g.lines.length).set(g.lines); new Float32Array(e.memory.buffer, e.am_guide_cues(), g.at.length).set(g.at); e.am_guide(g.length, g.peak, g.at.length); }
