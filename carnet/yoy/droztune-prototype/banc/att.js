const D = require('../droztune-dsp.js'); const voix3 = require('./voix3.js');
const sr = 48000, { x } = voix3(sr, { notes: [[60,.18,30],[62,.18,-30],[64,.18,25],[65,.18,-35],[67,.25,20],[64,.18,-25],[60,.3,30]], silences: 0.12 });
const prep = D.preparer([x], sr);
const P = Object.assign({ tonique: 0, gamme: 'chromatique', vitesse: 40, vibrato: 70, force: 100, tolerance: 0, transpo: 0, formant: 0 }, JSON.parse(process.argv[2] || '{}'));
const r = D.rendre(prep, P), y = r.canaux[0];
const hp2 = (s) => { const o = new Float32Array(s.length); for (let i = 2; i < s.length; i++) o[i] = s[i] - 2 * s[i - 1] + s[i - 2]; return o; };
const hx = hp2(x), hy = hp2(y); const C = 600; const res = [];
for (let i = 0; i < x.length - C; i += C) { let a = 0, b = 0, ex = 0, ey = 0; for (let j = i; j < i + C; j++) { a += hx[j] ** 2; b += hy[j] ** 2; ex += x[j] ** 2; ey += y[j] ** 2; } if (a < 1e-8) continue; res.push([10 * Math.log10(b / a), i / sr, 10 * Math.log10(ey / ex), 10*Math.log10(ex/C)]); }
res.sort((p, q) => q[0] - p[0]); console.log(res.slice(0, 6).map(([d, t, v, l]) => 't=' + t.toFixed(3) + ' aigu ' + d.toFixed(1) + ' vol ' + v.toFixed(1) + ' niveau ' + l.toFixed(0)).join('\n'));
let pk = 0, ip = 0; for (let i = 0; i < y.length; i++) if (Math.abs(y[i]) > pk) { pk = Math.abs(y[i]); ip = i; } console.log('crete', pk.toFixed(2), '@', (ip / sr).toFixed(3));
