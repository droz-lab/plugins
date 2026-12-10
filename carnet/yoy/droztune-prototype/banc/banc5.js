// Banc de la reverbe des harmonies (portage CCB Reverb). node banc5.js
const R = require('../droztune-reverb.js');
const sr = 48000, B = 128;
function rendre(reg, dureeS, entree, postPan, pans) {
  const b = new R.BancReverbe(sr); b.regler({ reglages: reg, postPan: !!postPan, pans: pans || [0, 0, 0] });
  const N = Math.round(dureeS * sr), L = new Float32Array(N), Rr = new Float32Array(N), oL = new Float32Array(B), oR = new Float32Array(B);
  for (let i0 = 0; i0 < N; i0 += B) {
    const n = Math.min(B, N - i0), ent = [0, 1, 2].map((v) => entree(v, i0, n));
    b.bloc(ent, oL, oR, n); L.set(oL.subarray(0, n), i0); Rr.set(oR.subarray(0, n), i0);
  }
  return [L, Rr];
}
let seed = 7; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 * 2 - 1; };
const bruit = (dur) => { const n = Math.round(dur * sr), a = new Float32Array(n); for (let i = 0; i < n; i++) a[i] = 0.3 * rnd(); return a; };
const src = (sig, voix = [0]) => (v, i0, n) => { if (!voix.includes(v)) return null; const x = new Float32Array(n); for (let i = 0; i < n; i++) x[i] = sig[i0 + i] || 0; return [x, x]; };
const rt60 = ([L, Rr], t0) => { // decroissance de Schroeder entre -5 et -25 dB, extrapolee a 60
  const n = L.length, e = new Float64Array(n); let acc = 0; for (let i = n - 1; i >= 0; i--) { acc += L[i] * L[i] + Rr[i] * Rr[i]; e[i] = acc; }
  const i0 = Math.round(t0 * sr), ref = e[i0]; let a = -1, b = -1;
  for (let i = i0; i < n; i++) { const d = 10 * Math.log10(e[i] / ref + 1e-30); if (a < 0 && d < -5) a = i; if (d < -25) { b = i; break; } }
  return b < 0 ? null : 3 * (b - a) / sr;
};
const nan = (x) => { let k = 0; for (const c of x) for (const v of c) if (!Number.isFinite(v)) k++; return k; };
const crete = (x) => { let p = 0; for (const c of x) for (const v of c) p = Math.max(p, Math.abs(v)); return p; };
const lignes = [];
// 1. Decay respecte (bruit de 0,5 s puis silence)
const b05 = bruit(0.5);
for (const d of [0.5, 1.4, 2.5, 5, 10]) for (const ch of [0, 1]) {
  const y = rendre(Object.assign({}, R.REGLAGES, { decay: d, character: ch }), 0.5 + d * 1.6 + 0.5, src(b05));
  lignes.push({ test: 'decay ' + d + ' s ' + (ch ? 'vintage' : 'modern'), mesure: (rt60(y, 0.5) || 0).toFixed(2) + ' s', nan: nan(y), crete: crete(y).toFixed(2) });
}
// 2. Extremes : tout au max / tout au min, avec un son tenu fort (bruit 1.0)
const fort = bruit(3).map((v) => v * 3.3);
for (const [nom, reg] of [['tout max', { decay: 20, size: 1, diffusion: 1, dampingHz: 20000, bassMult: 2, erLevelDb: 0, modDepth: 1, modRate: 5, width: 1.5, outputDb: 12 }],
                          ['tout min', { decay: 0.2, size: 0, diffusion: 0, dampingHz: 1000, bassMult: 0.5, erLevelDb: -60, modDepth: 0, modRate: 0.05, width: 0, outputDb: -24 }]]) {
  const y = rendre(Object.assign({}, R.REGLAGES, reg), 4, src(fort, [0, 1, 2]));
  lignes.push({ test: nom, mesure: '-', nan: nan(y), crete: crete(y).toFixed(2) });
}
// 3. Freeze : la queue tient (niveau a 3 s vs 1 s)
{
  const b = new R.BancReverbe(sr); b.regler({ reglages: Object.assign({}, R.REGLAGES, { decay: 1 }) });
  const sig = bruit(0.6), oL = new Float32Array(B), oR = new Float32Array(B); const niv = [];
  for (let i0 = 0, k = 0; i0 < 4 * sr; i0 += B, k++) {
    if (i0 >= 0.5 * sr && i0 < 0.5 * sr + B) b.regler({ reglages: { freeze: true } });
    const x = new Float32Array(B); for (let i = 0; i < B; i++) x[i] = sig[i0 + i] || 0;
    b.bloc([[x, x], null, null], oL, oR, B); let e = 0; for (let i = 0; i < B; i++) e += oL[i] ** 2; niv.push(e);
  }
  const at = (t) => { const k = Math.round(t * sr / B); let e = 0; for (let j = k - 50; j < k + 50; j++) e += niv[j]; return 10 * Math.log10(e); };
  lignes.push({ test: 'freeze : niveau 3,5 s - 1 s', mesure: (at(3.5) - at(1)).toFixed(1) + ' dB', nan: 0, crete: '-' });
}
// 4. Changement de caractere et de taille en cours de son : pas de clic (saut d'echantillon / voisinage)
{
  const b = new R.BancReverbe(sr); b.regler({ reglages: Object.assign({}, R.REGLAGES) });
  const sig = bruit(3), oL = new Float32Array(B), oR = new Float32Array(B), out = [];
  for (let i0 = 0; i0 < 3 * sr; i0 += B) {
    if (Math.abs(i0 - 1 * sr) < B / 2) b.regler({ reglages: { character: 1 } });
    if (Math.abs(i0 - 2 * sr) < B / 2) b.regler({ reglages: { size: 0.1, predelayMs: 200, decay: 6 } });
    const x = new Float32Array(B); for (let i = 0; i < B; i++) x[i] = 0.3 * Math.sin(2 * Math.PI * 220 * (i0 + i) / sr);
    b.bloc([[x, x], null, null], oL, oR, B); out.push(...oL);
  }
  let pire = 0; for (let i = 2; i < out.length - 2; i++) { const d2 = Math.abs(out[i] - 2 * out[i - 1] + out[i - 2]); let loc = 0; for (let j = Math.max(2, i - 200); j < Math.min(out.length, i + 200); j += 4) loc += Math.abs(out[j] - 2 * out[j - 1] + out[j - 2]); loc /= 100; pire = Math.max(pire, d2 / (loc + 1e-6)); }
  lignes.push({ test: 'caractere + taille en jeu', mesure: 'pire saut/voisinage ' + pire.toFixed(1), nan: nan([out]), crete: '-' });
}
// 5. Post-pan : voix tout a gauche -> reverbe a gauche ; pre-pan -> centree
for (const post of [false, true]) {
  const y = rendre(Object.assign({}, R.REGLAGES), 2, src(bruit(0.5), [0]), post, [-1, 0, 0]);
  let eL = 0, eR = 0; for (let i = 0; i < y[0].length; i++) { eL += y[0][i] ** 2; eR += y[1][i] ** 2; }
  lignes.push({ test: (post ? 'POST' : 'PRE') + ' pan, voix a gauche', mesure: 'droite - gauche ' + (10 * Math.log10((eR + 1e-20) / eL)).toFixed(1) + ' dB', nan: nan(y), crete: crete(y).toFixed(2) });
}
// 6. Determinisme : deux rendus identiques
{ const a = rendre(Object.assign({}, R.REGLAGES, { character: 1 }), 1, src(b05)), b = rendre(Object.assign({}, R.REGLAGES, { character: 1 }), 1, src(b05)); let d = 0; for (let i = 0; i < a[0].length; i++) d = Math.max(d, Math.abs(a[0][i] - b[0][i])); lignes.push({ test: 'deux rendus identiques', mesure: 'ecart max ' + d, nan: 0, crete: '-' }); }
// 7. Cout : temps de calcul pour 1 s, 3 reverbes
{ const t = Date.now(); rendre(Object.assign({}, R.REGLAGES), 2, src(bruit(2), [0, 1, 2]), true); lignes.push({ test: 'cout 3 reverbes (post pan)', mesure: ((Date.now() - t) / 2).toFixed(0) + ' ms par seconde de son', nan: 0, crete: '-' }); }
console.table(lignes);
