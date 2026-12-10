// Banc des montees rapides (traits, melismes, arpeges). node banc4.js [dsp.js]
// Une montee doit monter : tout recul de la hauteur rendue pendant la montee est un accroc.
// On mesure la courbe prevue (moteur) ET la hauteur du son rendu (analyse), pour separer logique et synthese.
const D = require(process.argv[2] || '../droztune-dsp.js'); const voix3 = require('./voix3.js'); const fs = require('fs');
const run = (ns, d, ct, fin) => ns.map((m, i) => [m, i === ns.length - 1 ? (fin || 0.5) : d, ct[i % ct.length]]);
const AM = [57, 59, 60, 62, 64, 65, 67, 69];   // la mineur
const CAS = {
  trait120:   { notes: [[52, .5, 0]].concat(run(AM.slice(0, 6), .12, [20, -25, 30, -20, 15, -30])), gl: .035 },
  trait80:    { notes: [[52, .5, 0]].concat(run(AM.slice(0, 6), .08, [20, -25, 30, -20, 15, -30])), gl: .03 },
  trait55:    { notes: [[52, .5, 0]].concat(run(AM, .055, [25, -30, 20, -25, 30, -20, 15, -30])), gl: .02 },
  trait80juste: { notes: [[52, .5, 0]].concat(run(AM.slice(0, 6), .08, [0])), gl: .03 },
  arpege90:   { notes: [[45, .5, 0]].concat(run([57, 60, 64, 69, 72], .09, [25, -30, 20, -25, 0])), gl: .03 },
  montee:     { notes: [[57, .4, 0], [57, .02, 0], [69, .6, 0]], gl: .35 },         // glissade continue d'une octave en 350 ms
  scoop:      { notes: [[52, .4, 0]].concat(run([60, 62, 64], .1, [-60, -50, -45])), gl: .06 },  // notes attrapees par en dessous
  aigu80:     { notes: [[64, .5, 0]].concat(run([69, 71, 72, 74, 76, 77, 79], .08, [20, -25, 30, -20, 15, -30, 0])), gl: .025, formants: [[850, 120], [1600, 150], [2900, 200], [3900, 250]] },
};
const REG = { pop: { vitesse: 40, vibrato: 70 }, rapide: { vitesse: 15, vibrato: 70 }, naturel: { vitesse: 150, vibrato: 100 }, robot: { vitesse: 0, vibrato: 0 } };
const sr = 44100, lignes = [];
const recul = (seq) => { // seq : hauteurs (demi-tons) pendant la montee ; recul max et cumule (ct) depuis le plus haut atteint
  let haut = -1e9, rmax = 0, cumul = 0, prec = null, ou = 0, i = -1;
  for (const m of seq) { i++; if (m == null) { continue; } if (m > haut) haut = m; if (haut - m > rmax) { rmax = haut - m; ou = i; } if (prec != null && m < prec) cumul += prec - m; prec = m; }
  return [rmax * 100, cumul * 100, ou];
};
for (const [nc, c] of Object.entries(CAS)) {
  const { x, vraie } = voix3(sr, Object.assign({ vib: 0, souffle: 0.004 }, c));
  const prep = D.preparer([x], sr);
  const t0 = c.notes[0][1] - 0.02; let t1 = 0; c.notes.forEach((n, i) => { if (i < c.notes.length - 1) t1 += n[1]; }); t1 += 0.15;
  const h = prep.an.hop, k0 = Math.round(t0 * sr / h), k1 = Math.round(t1 * sr / h);
  const entree = []; for (let k = k0; k <= k1; k++) entree.push(prep.an.f0[k] ? D.midiDeHz(prep.an.f0[k]) : null);
  const [rin] = recul(entree);
  for (const [nr, r] of Object.entries(REG)) {
    const P = Object.assign({ tonique: 9, gamme: 'mineur', force: 100, tolerance: 0, transpo: 0, formant: 0 }, r);
    const o = D.rendre(prep, P), y = o.canaux[0], an = D.analyser(y, sr);
    const prevu = [], rendu = []; for (let k = k0; k <= k1; k++) { prevu.push(o.courbe.sortie[k] || null); rendu.push(an.f0[k] ? D.midiDeHz(an.f0[k]) : null); }
    const [rp, cp, op] = recul(prevu), [rr, cr, or] = recul(rendu);
    // depassement : la sortie passe au-dessus de la note finale
    const fin = c.notes[c.notes.length - 1][0]; let dep = 0; for (const m of rendu) if (m != null) dep = Math.max(dep, m - fin);
    // ecart entre prevu et rendu (la synthese suit-elle ?)
    const ec = []; for (let i = 0; i < prevu.length; i++) if (prevu[i] && rendu[i]) ec.push(Math.abs(prevu[i] - rendu[i]) * 100); ec.sort((a, b) => a - b);
    lignes.push({ cas: nc, reglage: nr, recul_entree: +rin.toFixed(0), recul_prevu: +rp.toFixed(0), ou_s: +((k0 + op) * h / sr).toFixed(3), cumul_prevu: +cp.toFixed(0), recul_rendu: +rr.toFixed(0), cumul_rendu: +cr.toFixed(0), depasse_ct: +(dep * 100).toFixed(0), prevu_vs_rendu_p95: ec.length ? +ec[Math.floor(ec.length * .95)].toFixed(0) : null });
    if (process.env.WAV) { fs.mkdirSync('rendus4', { recursive: true }); fs.writeFileSync('rendus4/' + nc + '-' + nr + '.wav', Buffer.from(D.wav([y], sr))); }
    if (process.env.DET && process.env.DET === nc + '-' + nr) for (let k = k0; k <= k1; k++) console.log(((k * h / sr)).toFixed(3), prep.an.f0[k] ? D.midiDeHz(prep.an.f0[k]).toFixed(2) : '  -  ', o.courbe.cible[k], (o.courbe.sortie[k] || 0).toFixed(2), an.f0[k] ? D.midiDeHz(an.f0[k]).toFixed(2) : '-');
  }
  if (process.env.WAV) fs.writeFileSync('rendus4/' + nc + '-sec.wav', Buffer.from(D.wav([x], sr)));
}
console.table(lignes);
