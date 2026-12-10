// la voix soufflee est-elle moins juste en harmonie, ou est-ce la mesure ? comparer a une transposition pure de la meme voix
const D = require('../droztune-dsp.js'); const voix3 = require('./voix3.js');
const sr = 44100, { x } = voix3(sr, { notes: [[57,.6,25],[60,.5,-30],[62,.6,35],[64,.5,-25],[57,.8,20]], jit: 0.01, souffle: 0.06 });
const prep = D.preparer([x], sr);
const an0 = D.analyser(x, sr, { fmin: 40 }); // bruit de mesure sur l'entree elle-meme : ecart trame a trame
let d = []; for (let k = 1; k < an0.f0.length; k++) if (an0.f0[k] && an0.f0[k - 1]) d.push(Math.abs(D.midiDeHz(an0.f0[k]) - D.midiDeHz(an0.f0[k - 1])) * 100);
d.sort((a, b) => a - b); console.log('entree soufflee : variation trame a trame med', d[d.length >> 1].toFixed(1), 'p95', d[Math.floor(d.length * .95)].toFixed(1), 'ct');
