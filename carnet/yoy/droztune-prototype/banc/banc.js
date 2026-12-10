// Banc d'artefacts DrozTune. node banc.js [dsp.js]
const D = require(process.argv[2] || __dirname + '/../droztune-dsp.js');
const voix = require('./voix2.js'); const fs = require('fs');
const sr = 44100;
const notes = [[57,.6,25],[60,.5,-30],[64,.6,20],[62,.45,-35],[60,.5,30],[59,.45,-20],[57,.7,15],[52,.5,-25],[55,.5,30],[57,.8,-15],[45,.7,20],[48,.6,-30],[69,.7,25]];
const { x } = voix(sr, notes, 0.09);
// consonnes : bruit court entre certaines notes (sifflantes)
let seed = 3; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
{ let t = 0; for (let n = 0; n < notes.length; n++) { if (n % 3 === 2) { const i0 = Math.round(t * sr); for (let i = i0 - 1500; i < i0 + 1500; i++) if (i > 0) { x[i] *= 0.15; x[i] += 0.12 * rnd() * Math.sin(Math.PI * (i - i0 + 1500) / 3000); } } t += notes[n][1]; } }
const prep = D.preparer([x], sr);
const hp2 = (s) => { const o = new Float32Array(s.length); for (let i = 2; i < s.length; i++) o[i] = s[i] - 2 * s[i - 1] + s[i - 2]; return o; };
const hx = hp2(x);
function hnr(s, i0, L, f0) { // autocorrelation normalisee a la periode
  const T = sr / f0; let best = 0;
  for (let t = Math.floor(T * 0.9); t <= Math.ceil(T * 1.1); t++) { let a = 0, b = 0, c = 0; for (let i = i0; i < i0 + L; i++) { a += s[i] * s[i + t]; b += s[i] * s[i]; c += s[i + t] * s[i + t]; } best = Math.max(best, a / Math.sqrt(b * c + 1e-20)); }
  return 10 * Math.log10(best / (1 - best + 1e-9));
}
function mesure(nom, p) {
  const P = Object.assign({ tonique: 9, gamme: 'mineur', vitesse: 40, vibrato: 70, force: 100, tolerance: 0, transpo: 0, formant: 0 }, p);
  const r = D.rendre(prep, P), y = r.canaux[0];
  const an = D.analyser(y, sr), h = an.hop;
  let crochets = 0, t0 = 0;
  for (let n = 1; n < notes.length; n++) { t0 += notes[n - 1][1]; const k0 = Math.round((t0 - 0.01) * sr / h), k1 = Math.round((t0 + 0.18) * sr / h); const sgn = Math.sign(notes[n][0] - notes[n - 1][0]); let rec = 0, best = null; for (let k = k0; k <= k1; k++) { if (!an.f0[k]) continue; const m = D.midiDeHz(an.f0[k]); if (best === null) best = m; if (sgn * (m - best) > 0) best = m; else rec = Math.max(rec, sgn * (best - m)); } if (rec > 0.15) { crochets++; if (process.env.DET) console.log('   crochet note', n, notes[n-1][0], '->', notes[n][0], 'recul', rec.toFixed(2)); } }
  const hy = hp2(y); let clic = -99, tclic = 0; const C = Math.round(0.025 * sr);
  for (let i = 0; i < x.length - C; i += C) { let a = 0, b = 0; for (let j = i; j < i + C; j++) { a += hx[j] * hx[j]; b += hy[j] * hy[j]; } if (a < 1e-8) continue; const v = 10 * Math.log10(b / a); if (v > clic) { clic = v; tclic = i / sr; } }
  const pics = (h2) => { let n = 0; const W = 512; for (let i = W; i < h2.length - W; i += W) { const seg = Array.from(h2.subarray(i, i + W), Math.abs).sort((a, b) => a - b); const ref = seg[W >> 1] * 12 + 1e-6; for (let j = i; j < i + W; j++) if (Math.abs(h2[j]) > ref && Math.abs(h2[j]) > 4 * seg[W - 8]) n++; } return n; };
  const picsX = pics(hx), picsY = pics(hy);
  let pire = 0; const B = Math.round(0.03 * sr);
  for (let i = B; i < x.length - B; i += B) { let ex = 0, ey = 0; for (let j = i; j < i + B; j++) { ex += x[j] * x[j]; ey += y[j] * y[j]; } if (ex < 1e-4 * B) continue; pire = Math.max(pire, Math.abs(10 * Math.log10((ey + 1e-12) / ex))); }
  // rugosite : HNR sortie - entree au milieu des notes tenues
  let dh = [], t1 = 0, just = [];
  for (const [m, d] of notes) { const i0 = Math.round((t1 + d * 0.45) * sr), L = Math.round(0.05 * sr); const k = Math.round(i0 / h); if (prep.an.f0[k] && an.f0[k]) { { const v = hnr(y, i0, L, an.f0[k]) - hnr(x, i0, L, prep.an.f0[k]); dh.push(v); if (process.env.DET && v < -2) console.log('   rugueux note', m, 'HNR', v.toFixed(1)); } } for (let i = Math.round((t1 + 0.2) * sr); i < Math.round((t1 + d - 0.05) * sr); i += h) { const kk = Math.round(i / h); if (an.f0[kk] && r.courbe.sortie[kk]) just.push(Math.abs(D.midiDeHz(an.f0[kk]) - r.courbe.sortie[kk]) * 100); } t1 += d; }
  dh.sort((a, b) => a - b); just.sort((a, b) => a - b);
  // gigue et shimmer (cycle a cycle) au coeur des notes tenues, sortie - entree
  const js = (s, an2) => { const mk = D.marquer(s, sr, an2); let J = 0, S = 0, n = 0; let t2 = 0;
    for (const [m, d] of notes) { const lo = Math.round((t2 + 0.2) * sr), hi = Math.round((t2 + d - 0.05) * sr); t2 += d;
      const ps = []; for (let i = 0; i < mk.pos.length; i++) if (mk.voise[i] && mk.pos[i] > lo && mk.pos[i] < hi) ps.push(mk.pos[i]);
      for (let i = 2; i < ps.length; i++) { const p1 = ps[i - 1] - ps[i - 2], p2 = ps[i] - ps[i - 1]; J += Math.abs(p2 - p1) / ((p1 + p2) / 2);
        let a1 = 0, a2 = 0; for (let j = ps[i - 2]; j < ps[i - 1]; j++) a1 = Math.max(a1, Math.abs(s[j])); for (let j = ps[i - 1]; j < ps[i]; j++) a2 = Math.max(a2, Math.abs(s[j])); S += Math.abs(a2 - a1) / ((a1 + a2) / 2 + 1e-9); n++; } }
    return [J / n * 100, S / n * 100]; };
  const [jx, sx] = js(x, prep.an), [jy, sy] = js(y, an);
  console.log(nom.padEnd(20), 'crochets', crochets + '/' + (notes.length - 1), '| aigu +' + clic.toFixed(1) + 'dB @' + tclic.toFixed(2) + 's | discontinuites ' + (picsY - picsX), '| volume pire ' + pire.toFixed(1) + 'dB', '| gigue ' + jy.toFixed(2) + '% (entree ' + jx.toFixed(2) + ') shimmer ' + sy.toFixed(1) + '% (entree ' + sx.toFixed(1) + ')', '| justesse ' + just[just.length >> 1].toFixed(1) + 'ct');
  return y;
}
const cas = [['reference force0', { force: 0 }], ['pop 40/70', {}], ['naturel 150/100', { vitesse: 150, vibrato: 100 }], ['robot 0/0', { vitesse: 0, vibrato: 0 }], ['transpo +4', { vitesse: 0, vibrato: 100, transpo: 4 }], ['formant +3', { force: 0, formant: 3 }], ['formant -3', { force: 0, formant: -3 }]];
for (const [n, p] of cas) { const y = mesure(n, p); if (process.env.WAV) fs.writeFileSync('banc-' + n.split(' ')[0] + '.wav', Buffer.from(D.wav([y], sr))); }
if (process.env.WAV) fs.writeFileSync('banc-sec.wav', Buffer.from(D.wav([x], sr)));
