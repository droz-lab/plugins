const fs = require('fs'); const voix = require('./voix2.js'); const O = '/tmp/claude-0/s/856662458838/scratchpad/e2/';
const sr = 44100; const notes = [[57,.6,25],[60,.5,-30],[64,.6,20],[62,.45,-35],[60,.5,30],[59,.45,-20],[57,.7,15],[52,.5,-25],[55,.5,30],[57,.8,-15],[45,.7,20],[48,.6,-30],[69,.7,25]];
const { x } = voix(sr, notes, 0.09);
let seed = 3; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
{ let t = 0; for (let n = 0; n < notes.length; n++) { if (n % 3 === 2) { const i0 = Math.round(t * sr); for (let i = i0 - 1500; i < i0 + 1500; i++) if (i > 0) { x[i] *= 0.15; x[i] += 0.12 * rnd() * Math.sin(Math.PI * (i - i0 + 1500) / 3000); } } t += notes[n][1]; } }
const base = { tonique: 9, gamme: 'mineur', vitesse: 40, vibrato: 70, force: 100, tolerance: 0, transpo: 0, formant: 0 };
const N = require('../droztune-dsp.js'), A = require('./dsp-v01.js');
fs.writeFileSync(O + '1-sec.wav', Buffer.from(N.wav([x], sr)));
const pa = A.preparer([x], sr), pn = N.preparer([x], sr);
fs.writeFileSync(O + '2-pop-avant-v01.wav', Buffer.from(N.wav(A.rendre(pa, base).canaux, sr)));
fs.writeFileSync(O + '3-pop-apres-v02.wav', Buffer.from(N.wav(N.rendre(pn, base).canaux, sr)));
fs.writeFileSync(O + '4-robot-v02.wav', Buffer.from(N.wav(N.rendre(pn, Object.assign({}, base, { vitesse: 0, vibrato: 0 })).canaux, sr)));
fs.writeFileSync(O + '5-formant-moins4.wav', Buffer.from(N.wav(N.rendre(pn, Object.assign({}, base, { formant: -4 })).canaux, sr)));
fs.writeFileSync(O + '6-formant-plus4.wav', Buffer.from(N.wav(N.rendre(pn, Object.assign({}, base, { formant: 4 })).canaux, sr)));
