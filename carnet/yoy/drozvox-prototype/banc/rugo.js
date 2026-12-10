// HNR le long d'une note, entree vs sortie, et rapport de transposition
const D = require('../droztune-dsp.js'); const voix = require('./voix2.js');
const sr = 44100;
const notes = [[57,.6,25],[60,.5,-30],[64,.6,20],[62,.45,-35],[60,.5,30],[59,.45,-20],[57,.7,15],[52,.5,-25],[55,.5,30],[57,.8,-15],[45,.7,20],[48,.6,-30],[69,.7,25]];
const { x } = voix(sr, notes, 0.09);
const prep = D.preparer([x], sr);
const n = +process.argv[2]; let t0 = 0; for (let i = 0; i < n; i++) t0 += notes[i][1];
const P = { tonique: 9, gamme: 'mineur', vitesse: +(process.env.V||40), vibrato: +(process.env.VIB||70), force: 100, tolerance: 0, transpo: +(process.env.TR||0), formant: 0 };
const r = D.rendre(prep, P), y = r.canaux[0], h = prep.an.hop;
function hnr(s, i0, L, f0) { const T = sr / f0; let best = 0; for (let t = Math.floor(T * 0.85); t <= Math.ceil(T * 1.15); t++) { let a = 0, b = 0, c = 0; for (let i = i0; i < i0 + L; i++) { a += s[i] * s[i + t]; b += s[i] * s[i]; c += s[i + t] * s[i + t]; } best = Math.max(best, a / Math.sqrt(b * c + 1e-20)); } return 10 * Math.log10(best / (1 - best + 1e-9)); }
for (let t = t0 + 0.1; t < t0 + notes[n][1] - 0.04; t += 0.02) { const i = Math.round(t * sr), k = Math.round(i / h); const f = prep.an.f0[k], fo = f * Math.pow(2, r.courbe.corr[k] / 12);
  console.log(t.toFixed(2), 'corr', r.courbe.corr[k].toFixed(2), 'HNR in', hnr(x, i, 1500, f).toFixed(1), 'out', hnr(y, i, 1500, fo).toFixed(1)); }
