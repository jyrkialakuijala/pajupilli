// Loudness by BS.1770 (48 kHz, stereo, gated): K-weighting, blocks of 0.4 s every 0.1 s.
export const db = x => 10 * Math.log10(x + 1e-12);
export function biquad(x, b, a) { const y = new Float32Array(x.length); let x1 = 0, x2 = 0, y1 = 0, y2 = 0; for (let i = 0; i < x.length; ++i) { const v = b[0] * x[i] + b[1] * x1 + b[2] * x2 - a[0] * y1 - a[1] * y2; x2 = x1; x1 = x[i]; y2 = y1; y1 = v; y[i] = v; } return y; }
export const K = x => biquad(biquad(x, [1.53512485958697, -2.69169618940638, 1.19839281085285], [-1.69065929318241, .73248077421585]), [1, -2, 1], [-1.99004745483398, .99007225036621]);
export const powers = (l, r, n) => { const out = []; for (let i = 0; i + n <= l.length; i += n) { let e = 0; for (let j = i; j < i + n; ++j) e += l[j] * l[j] + r[j] * r[j]; out.push(e / n); } return out; };
export const mean = a => a.reduce((x, y) => x + y, 0) / Math.max(1, a.length), at = (a, q) => [...a].sort((x, y) => x - y)[Math.floor(q * (a.length - 1))];
// (l, r: already K-weighted)
export function lufs(l, r) { const p = powers(l, r, 4800), b = p.slice(3).map((_, i) => mean(p.slice(i, i + 4))), g = b.filter(e => db(e) > -69.3), t = db(mean(g)) - 10; return -.691 + db(mean(g.filter(e => db(e) > t))); }
