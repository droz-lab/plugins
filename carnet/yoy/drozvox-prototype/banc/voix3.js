// Voix de test parametrable : o = { notes:[[midi,duree,cents]], gl (s), vib (demi-tons), vibF (Hz), jit (gigue, 0.01 = 1 %),
//   souffle (bruit d'aspiration), formants:[[f,bw]], silences (s entre notes, staccato), seed }
function voix3(fs, o) {
  const notes = o.notes, gl = o.gl ?? 0.08, vibA = o.vib ?? 0.3, vibF = o.vibF ?? 5.5, jit = o.jit ?? 0, souffle = o.souffle ?? 0.004, sil = o.silences ?? 0;
  let seed = o.seed || 11; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
  let N = 0; notes.forEach(n => N += Math.round((n[1] + sil) * fs));
  const x = new Float32Array(N), vraie = new Float32Array(N), on = new Uint8Array(N);
  let ph = 0, i = 0, prev = notes[0][0] + notes[0][2] / 100, per = 0;
  for (const [m, d, ct] of notes) {
    const L = Math.round(d * fs), but = m + ct / 100;
    if (sil) prev = but - 0.4;  // attaque d'en dessous
    for (let j = 0; j < L; j++, i++) {
      const t = j / fs, u = Math.min(1, t / gl), s = u * u * (3 - 2 * u);
      const vib = vibA * Math.sin(2 * Math.PI * vibF * t) * Math.min(1, Math.max(0, (t - gl) / 0.25));
      const mm = prev + (but - prev) * s + vib + per;
      vraie[i] = mm; on[i] = 1;
      ph += 440 * Math.pow(2, (mm - 69) / 12) / fs;
      if (ph >= 1) { ph -= 1; per = jit * 12 * rnd(); }   // gigue : chaque cycle un peu different
      const g = ph < 0.6 ? 0.5 - 0.5 * Math.cos(Math.PI * ph / 0.6) : Math.cos(Math.PI * (ph - 0.6) / 0.8);
      const env = sil ? Math.min(1, j / (0.015 * fs), (L - j) / (0.03 * fs)) : 1;
      x[i] = ((g > 0 ? g : 0) * (1 + jit * 8 * rnd()) + souffle * rnd() * (1 + 3 * (g > 0 ? g : 0))) * env;
    }
    prev = but;
    for (let j = 0; j < Math.round(sil * fs); j++, i++) x[i] = 0.0005 * rnd();
  }
  const env = (k) => Math.min(1, k / (0.03 * fs), (N - k) / (0.05 * fs));
  let y = new Float32Array(N); for (let k = 1; k < N; k++) y[k] = (x[k] - x[k - 1]) * env(k);
  for (const [fc, bw] of (o.formants || [[600, 80], [1040, 100], [2250, 150], [3300, 250]])) {
    if (fc > fs * 0.45) continue;
    const r = Math.exp(-Math.PI * bw / fs), a1 = -2 * r * Math.cos(2 * Math.PI * fc / fs), a2 = r * r, z = new Float32Array(N);
    for (let k = 0; k < N; k++) z[k] = (1 - r) * y[k] - a1 * (z[k - 1] || 0) - a2 * (z[k - 2] || 0);
    y = z;
  }
  let p = 0; for (const v of y) p = Math.max(p, Math.abs(v)); for (let k = 0; k < N; k++) y[k] *= 0.5 / p;
  return { x: y, vraie, on };
}
module.exports = voix3;
