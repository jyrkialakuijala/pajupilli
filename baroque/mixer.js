// The audio thread: the parts' pieces of sound (PIECE frames each) in time with each other, each through its own fader, and a limiter over all.
// It stands still, softly, while a part it needs has not come, and tells the page where it is.
const PIECE = 24000, AHEAD = 240, SOON = 4800;
registerProcessor("baroque-mixer", class extends AudioWorkletProcessor {
  constructor() {
    super(); this.parts = new Map(); this.at = 0; this.end = Infinity; this.want = false; this.run = 0; this.level = 0.7; this.now = 0.7; this.told = 0;
    this.late = new Float32Array(2 * AHEAD); this.w = 0; this.hold = 1; this.gain = 1; this.wait = 0;
    this.port.onmessage = ({ data: m }) => {
      if (m.reset) { this.parts = new Map(m.reset.map(([channel, gain]) => [channel, { gain, now: gain, pieces: new Map(), loud: 0 }])); this.at = m.at; this.end = Infinity; this.run = 0; }
      if ("at" in m && !m.reset) { this.at = m.at; for (const p of this.parts.values()) p.pieces.clear(); this.run = 0; }
      if (m.piece) this.parts.get(m.channel)?.pieces.set(m.number, m.piece);
      if (m.gains) for (const [channel, gain] of m.gains) { const p = this.parts.get(channel); if (p) p.gain = gain; }
      if ("play" in m) this.want = m.play; if ("end" in m) this.end = m.end; if ("level" in m) this.level = m.level;
    };
  }
  has(at) { if (at >= this.end) return true; const k = Math.floor(at / PIECE); for (const p of this.parts.values()) if (!p.pieces.has(k)) return false; return this.parts.size > 0; }
  process(_, [[left, right]]) {
    const n = left.length, ready = this.has(this.at) && this.has(this.at + n), go = this.want && ready && this.has(this.at + SOON) && this.at < this.end ? 1 : 0;
    if (ready && (go || this.run > 1e-4)) {
      const run = new Float32Array(n), from = this.at; for (let i = 0; i < n; ++i) run[i] = this.run += (go - this.run) * 0.002;  // (10 ms)
      for (const p of this.parts.values()) {
        let sum = 0;
        for (let i = 0; i < n; ++i) { const t = from + i, k = Math.floor(t / PIECE), q = p.pieces.get(k); p.now += (p.gain - p.now) * 0.0007; if (!q) continue; const j = 2 * (t - k * PIECE), a = q.most / 32767 * p.now, l = q.small[j] * a, r = q.small[j + 1] * a; left[i] += l * run[i]; right[i] += r * run[i]; sum += l * l + r * r; }
        p.loud += (Math.sqrt(sum / (2 * n)) - p.loud) * 0.06; for (const k of p.pieces.keys()) if (k < Math.floor(from / PIECE)) p.pieces.delete(k);
      }
      this.at += n;
    } else { this.run = 0; for (const p of this.parts.values()) p.loud *= 0.95; }
    // The limiter looks 5 ms ahead: its gain is down before the peak is heard, and comes back in a quarter of a second.
    for (let i = 0; i < n; ++i) {
      this.now += (this.level - this.now) * 0.0007; const l = left[i] * this.now, r = right[i] * this.now, need = Math.min(1, 0.95 / Math.max(1e-6, Math.abs(l), Math.abs(r)));
      if (need <= this.hold) this.hold = need, this.wait = AHEAD; else if (this.wait > 0) --this.wait; else this.hold += (1 - this.hold) * 0.00008;
      this.gain += (this.hold - this.gain) * (this.hold < this.gain ? 0.03 : 0.002); const w = 2 * this.w;
      left[i] = Math.max(-1, Math.min(1, this.late[w] * this.gain)); right[i] = Math.max(-1, Math.min(1, this.late[w + 1] * this.gain)); this.late[w] = l; this.late[w + 1] = r; this.w = (this.w + 1) % AHEAD;
    }
    if ((this.told += n) >= 1600) { this.told = 0; this.port.postMessage({ at: this.at, moving: this.run > 0.01, stuck: this.want && !go && this.at < this.end, over: this.at >= this.end, loud: [...this.parts].map(([c, p]) => [c, p.loud]) }); }
    return true;
  }
});
