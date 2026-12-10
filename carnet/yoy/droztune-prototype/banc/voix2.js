// voix legato : glissades de 'gl' secondes entre les notes, vibrato, souffle leger
function voix(fs, notes, gl) {
  let N = 0; notes.forEach(n => N += Math.round(n[1] * fs));
  const x = new Float32Array(N), vraie = new Float32Array(N), cible = new Float32Array(N);
  let ph = 0, i = 0, seed = 7, prev = notes[0][0] + notes[0][2] / 100;
  const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
  for (const [m, d, ct] of notes) {
    const L = Math.round(d * fs), but = m + ct / 100;
    for (let j = 0; j < L; j++, i++) {
      const t = j / fs, u = Math.min(1, t / gl), s = u * u * (3 - 2 * u);
      const vib = 0.3 * Math.sin(2 * Math.PI * 5.5 * t) * Math.min(1, Math.max(0, (t - gl) / 0.3));
      const mm = prev + (but - prev) * s + vib;
      vraie[i] = mm; cible[i] = m;
      ph += 440 * Math.pow(2, (mm - 69) / 12) / fs; if (ph >= 1) ph -= 1;
      const g = ph < 0.6 ? 0.5 - 0.5 * Math.cos(Math.PI * ph / 0.6) : Math.cos(Math.PI * (ph - 0.6) / 0.8);
      x[i] = (g > 0 ? g : 0) + 0.004 * rnd();
    }
    prev = but;
  }
  const env = (k) => Math.min(1, k / (0.03 * fs), (N - k) / (0.05 * fs));
  let y = new Float32Array(N); for (let k = 1; k < N; k++) y[k] = (x[k] - x[k - 1]) * env(k);
  for (const [fc, bw] of [[600, 80], [1040, 100], [2250, 150], [3300, 250]]) {
    const r = Math.exp(-Math.PI * bw / fs), a1 = -2 * r * Math.cos(2 * Math.PI * fc / fs), a2 = r * r, z = new Float32Array(N);
    for (let k = 0; k < N; k++) z[k] = (1 - r) * y[k] - a1 * (z[k - 1] || 0) - a2 * (z[k - 2] || 0);
    y = z;
  }
  let p = 0; for (const v of y) p = Math.max(p, Math.abs(v)); for (let k = 0; k < N; k++) y[k] *= 0.5 / p;
  return { x: y, vraie, cible };
}
module.exports = voix;
