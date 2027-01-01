#!/usr/bin/env node
// Rapproche la basse et la batterie d'un preset des morceaux mesures dans son style, en ne bougeant que quelques reglages.
//   node outils/accorder.js <dossier avec banc.js> <references.json> <presets.json> basse|batterie [preset,preset] [reglage fixe,...] > essais.json
// references.json : les medianes par style (comparer.py) ; presets.json : {"style": "id du preset"}.
// Descente par la simplexe de Nelder et Mead depuis le son actuel : on s'en eloigne seulement si l'oreille mesuree y gagne.
const fs = require('fs'), { Banc, bandes, pasHauts, db } = require('./sonder.js');

// Ce qui a le droit de bouger. Valeurs normalisees (0..1) ; `pas` : le premier essai.
const LIBRES = {
  basse: { f1_coupure: .12, f1_env: .1, f1_resonance: .1, saturation: .15, grave: .15, duree: .06 },
  batterie: { p1_hauteur: .12, p1_couleur: -.2, p1_niveau: .03, p2_niveau: -.05, p3_niveau: -.05, p2_couleur: -.15, p5_niveau: .04, p5_couleur: .12, saturation: .1 }
};
// Jusqu'ou : un filtre sous 90 Hz etouffe la note, une caisse a -12 dB n'est plus une caisse. Pieces : +-6 dB (52 dB sur la course du niveau).
const BORNES = { f1_coupure: [.22, .8], f1_resonance: [0, .75], saturation: [0, .7], grave: [0, 1], duree: [.2, .85], p1_niveau: [.72, .85], p1_hauteur: [.33, .8], p2_niveau: [.654, .885], p3_niveau: [.654, .885], p5_niveau: [.654, .885], p1_couleur: [.15, .85], p2_couleur: [.2, .8], p5_couleur: [.2, .8] };
// Le poids de chaque bande. La separation mange l'aigu de la basse : au-dessus de 500 Hz on ne corrige que l'exces.
const POIDS = { basse: [1, 1, 1, .8, .5, .12, 0], batterie: [.7, 1, 1, .7, .8, .8, .6] };

function ecart(b, ref, quoi) {
  let s = 0, p = 0;
  b.forEach((x, i) => {
    let d = x - ref[i];
    if (quoi === "basse" && i >= 4) d = d > 0 ? Math.max(0, d - 4) : Math.min(0, d + 8);
    d = Math.sign(d) * Math.max(0, Math.abs(d) - 1); // un dB d'ecart est dans le flou des mesures
    s += POIDS[quoi][i] * d * d; p += POIDS[quoi][i];
  });
  return Math.sqrt(s / p);
}

function simplexe(f, x0, pas, bornes, tours) {
  const n = x0.length, C = v => v.map((x, i) => Math.min(bornes[i][1], Math.max(bornes[i][0], x)));
  let S = [x0, ...pas.map((p, i) => C(x0.map((x, j) => j === i ? (x + p > 1 || x + p < 0 ? x - p : x + p) : x)))].map(x => [f(x), x]);
  for (let t = 0; t < tours; t++) {
    S.sort((a, b) => a[0] - b[0]);
    const m = S[0][1].map((_, j) => S.slice(0, n).reduce((a, s) => a + s[1][j], 0) / n), w = S[n];
    const vers = k => { const x = C(m.map((v, j) => v + k * (v - w[1][j]))); return [f(x), x]; };
    const r = vers(1);
    if (r[0] < S[0][0]) { const e = vers(2); S[n] = e[0] < r[0] ? e : r; }
    else if (r[0] < S[n - 1][0]) S[n] = r;
    else { const c = vers(r[0] < w[0] ? .5 : -.5); if (c[0] < Math.min(r[0], w[0])) S[n] = c; else for (let i = 1; i <= n; i++) { const x = S[i][1].map((v, j) => (v + S[0][1][j]) / 2); S[i] = [f(x), x]; } }
  }
  return S.sort((a, b) => a[0] - b[0])[0];
}

(async () => {
  const [dossier, refs, presets, quoi, voulus, fixes = ''] = process.argv.slice(2);
  const R = JSON.parse(fs.readFileSync(refs, 'utf8')), P = JSON.parse(fs.readFileSync(presets, 'utf8')), sortie = {}, b = await Banc.ouvrir(dossier);
  for (const [style, id] of Object.entries(P)) {
    if (!R[style] || (voulus && !voulus.split(',').includes(id))) continue;
    b.poser(id);
    const ref = R[style][quoi + '_bandes'], v = b.voix.indexOf(quoi), noms = Object.keys(LIBRES[quoi]).filter(n => !fixes.split(',').includes(n)), x0 = noms.map(n => b.depart[v][n]);
    const secondes = Math.min(9, 2 * 240 / b.tempo), relatif = l => { const t = 10 * Math.log10(l.reduce((a, c) => a + c, 1e-14)); return l.map(c => db(c) - t); };
    // La batterie doit aussi frapper au meme endroit : le charley du contretemps devant, la caisse derriere, par exemple.
    const places = [R[style].caisse16, R[style].charley16], plier = l => [0, 1, 2, 3].map(i => (l[i] + l[i + 4] + l[i + 8] + l[i + 12]) / 4);
    const rythme = s => pasHauts(s, b.tempo).reduce((a, l, q) => { const r = plier(places[q]), y = plier(l), mr = Math.max(...r), my = Math.max(...y); return a + r.reduce((t, c, i) => t + Math.abs(10 * Math.log10((c / mr + .08) / (y[i] / my + .08))), 0) / 8; }, 0);
    let dernier; const essai = x => { dernier = b.jouer(quoi, Object.fromEntries(noms.map((n, i) => [n, x[i]])), secondes); return relatif(bandes(dernier)); };
    const note = x => ecart(essai(x), ref, quoi) + (quoi === 'batterie' ? .7 * rythme(dernier) : 0) + Math.sqrt(x.reduce((a, c, i) => a + ((c - x0[i]) / (noms[i].endsWith('niveau') ? .1 : .25)) ** 2, 0) / x.length);
    const avant = essai(x0), [, x] = simplexe(note, x0, noms.map(n => LIBRES[quoi][n]), noms.map((n, i) => { const [a, c] = BORNES[n] || [0, 1]; return [Math.min(a, x0[i]), Math.max(c, x0[i])]; }), 45), apres = essai(x);
    const texte = {};
    noms.forEach((n, i) => { b.c('banc_regler', 'string', v, n, x[i]); });
    for (const r of JSON.parse(b.c('banc_reglages', 'string', v))) if (noms.includes(r.id)) texte[r.id] = r.texte;
    noms.forEach((n, i) => b.c('banc_regler', 'string', v, n, x0[i]));
    const a = l => l.map(c => Math.round(c * 10) / 10);
    sortie[id] = { style, avant: a(avant), apres: a(apres), ref: ref, ecart: [ecart(avant, ref, quoi), ecart(apres, ref, quoi)].map(c => Math.round(c * 10) / 10), de: Object.fromEntries(noms.map((n, i) => [n, Math.round(x0[i] * 1000) / 1000])), reglages: Object.fromEntries(noms.map((n, i) => [n, Math.round(x[i] * 1000) / 1000])), texte };
    process.stderr.write(`${id} ${quoi} ${sortie[id].ecart.join(' -> ')} | ${a(avant)} | ${a(apres)} | ref ${ref} | ${JSON.stringify(texte)}\n`);
  }
  process.stdout.write(JSON.stringify(sortie, null, 1) + '\n');
})().catch(e => { console.error(e); process.exit(1); });
