// voix de test : impulsions glottiques + formants "a", hauteur un peu fausse avec vibrato
function voix(fs, notes) { // notes: [midi, duree s, desaccord cents]
  let N = 0; notes.forEach(n => N += Math.round(n[1] * fs));
  const x = new Float32Array(N), vraie = new Float32Array(N);
  let ph = 0, i = 0, seed = 1;
  const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
  for (const [m, d, ct] of notes) {
    const L = Math.round(d * fs);
    for (let j = 0; j < L; j++, i++) {
      const t = j / fs;
      const vib = 0.35 * Math.sin(2 * Math.PI * 5.5 * t) * Math.min(1, t / 0.3);
      const mm = m + ct / 100 + vib + (j < 0.06 * fs ? -0.6 * (1 - j / (0.06 * fs)) : 0);
      vraie[i] = mm;
      const f = 440 * Math.pow(2, (mm - 69) / 12);
      ph += f / fs; if (ph >= 1) ph -= 1;
      const g = ph < 0.6 ? 0.5 - 0.5 * Math.cos(Math.PI * ph / 0.6) : Math.cos(Math.PI * (ph - 0.6) / 0.8);
      const env = Math.min(1, j / (0.02 * fs), (L - j) / (0.03 * fs));
      x[i] = (g > 0 ? g : 0) * env + 0.003 * rnd();
    }
  }
  // derivee + formants (resonateurs en serie)
  let y = new Float32Array(N); for (let k = 1; k < N; k++) y[k] = x[k] - x[k - 1];
  for (const [fc, bw] of [[730, 90], [1090, 110], [2440, 170]]) {
    const r = Math.exp(-Math.PI * bw / fs), a1 = -2 * r * Math.cos(2 * Math.PI * fc / fs), a2 = r * r, z = new Float32Array(N);
    for (let k = 0; k < N; k++) z[k] = (1 - r) * y[k] - a1 * (z[k - 1] || 0) - a2 * (z[k - 2] || 0);
    y = z;
  }
  let p = 0; for (const v of y) p = Math.max(p, Math.abs(v)); for (let k = 0; k < N; k++) y[k] *= 0.5 / p;
  return { x: y, vraie };
}
module.exports = voix;
