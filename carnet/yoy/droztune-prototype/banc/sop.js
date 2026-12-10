const D = require('../droztune-dsp.js'); const voix3 = require('./voix3.js');
const sr = 48000, { x } = voix3(sr, { notes: [[76,.6,-30],[79,.5,35],[81,.7,-25],[84,.6,30],[77,.8,-20]], formants: [[850,120],[1600,150],[2900,200],[3900,250]] });
const prep = D.preparer([x], sr);
const rms = (s, a, b) => { let e = 0; for (let i = a; i < b; i++) e += s[i] * s[i]; return Math.sqrt(e / (b - a)); };
for (const p of [{ transpo: 12 }, { formant: -12, force: 0 }, { transpo: 7 }, { transpo: 4 }]) {
  const r = D.rendre(prep, Object.assign({ tonique: 0, gamme: 'chromatique', vitesse: 0, vibrato: 100, force: 100, tolerance: 0, transpo: 0, formant: 0 }, p));
  const y = r.canaux[0]; const out = [];
  for (let t = 0.2; t < 3.1; t += 0.3) { const a = Math.round(t * sr), b = a + 4800; out.push((20 * Math.log10(rms(y, a, b) / rms(x, a, b))).toFixed(1)); }
  console.log(JSON.stringify(p), out.join(' '));
}
const p = prep.mk.pos; const sp = []; for (let i = 1; i < 40; i++) sp.push(p[1000 + i] - p[1000 + i - 1]); console.log('ecarts marques', sp.join(','), 'voise', prep.mk.voise[1000]);
