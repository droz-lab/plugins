const D = require('../droztune-dsp.js'); const voix = require('./voix2.js');
const sr = 44100;
const notes = [[57,.6,25],[60,.5,-30],[64,.6,20],[62,.45,-35],[60,.5,30],[59,.45,-20],[57,.7,15],[52,.5,-25],[55,.5,30],[57,.8,-15],[45,.7,20],[48,.6,-30],[69,.7,25]];
const { x } = voix(sr, notes, 0.09);
let seed = 3; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
{ let t = 0; for (let n = 0; n < notes.length; n++) { if (n % 3 === 2) { const i0 = Math.round(t * sr); for (let i = i0 - 1500; i < i0 + 1500; i++) if (i > 0) { x[i] *= 0.15; x[i] += 0.12 * rnd() * Math.sin(Math.PI * (i - i0 + 1500) / 3000); } } t += notes[n][1]; } }
const prep = D.preparer([x], sr);
const T = +process.argv[2] || 6.3;
const P = { tonique: 9, gamme: 'mineur', vitesse: 0, vibrato: 0, force: 100, tolerance: 0, transpo: 0, formant: 0 };
const r = D.rendre(prep, P), y = r.canaux[0];
const h = prep.an.hop;
for (let t = T - 0.06; t < T + 0.06; t += 0.004) { const k = Math.round(t * sr / h); const i = Math.round(t * sr);
  let ex = 0, ey = 0; for (let j = i; j < i + 176; j++) { ex += x[j] ** 2; ey += y[j] ** 2; }
  console.log(t.toFixed(3), 'f0', prep.an.f0[k].toFixed(0).padStart(4), 'ap', prep.an.ap[k].toFixed(2), 'corr', r.courbe.corr[k].toFixed(2), 'in', (10*Math.log10(ex+1e-12)).toFixed(1), 'out', (10*Math.log10(ey+1e-12)).toFixed(1)); }
const mk = prep.mk; const lo = Math.round((T - .06) * sr), hi = Math.round((T + .06) * sr);
console.log([...mk.pos].map((p, i) => [p, mk.voise[i]]).filter(([p]) => p > lo && p < hi).map(([p, v]) => ((p - lo)) + (v ? 'v' : 'u')).join(' '));
