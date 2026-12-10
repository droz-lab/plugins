const D = require(process.argv[3] || '../droztune-dsp.js'); const voix = require('./voix2.js');
const sr = 44100;
const notes = [[57,.6,25],[60,.5,-30],[64,.6,20],[62,.45,-35],[60,.5,30],[59,.45,-20],[57,.7,15],[52,.5,-25],[55,.5,30],[57,.8,-15],[45,.7,20],[48,.6,-30],[69,.7,25]];
const { x, vraie } = voix(sr, notes, 0.09);
const prep = D.preparer([x], sr);
const T = +process.argv[2] || 0.6;
const cr = D.corriger(prep.an, { tonique: 9, gamme: 'mineur', vitesse: +(process.env.V||40), vibrato: +(process.env.VIB||70), force: 100, tolerance: 0, transpo: 0 });
const h = prep.an.hop;
for (let t = T - 0.03; t < T + 0.2; t += 0.008) { const k = Math.round(t * sr / h);
  console.log(t.toFixed(3), 'vraie', vraie[Math.round(t*sr)].toFixed(2), 'det', D.midiDeHz(prep.an.f0[k]).toFixed(2), 'note', cr.cible[k], 'corr', cr.corr[k].toFixed(2), 'sortie', cr.sortie[k].toFixed(2)); }
