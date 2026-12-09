// Mesure des clics : un sinus pur traverse le plugin, on cherche les sauts d'un echantillon a l'autre
// bien plus grands que ceux du sinus. node clics.js
'use strict';
const D = require('./derive-dsp.js');
const sr = 48000, f = 220, A = 0.5, n = sr * 8, pasMax = 2 * Math.PI * f / sr * A; // plus grand pas d'un sinus propre
const chemins = {
  fixe: (a) => () => [0.5 + 0.42 * Math.cos(a), 0.5 + 0.42 * Math.sin(a)],
  balaye: (a, larg) => (t) => { const b = a + larg * 0.8 * Math.sin(2 * Math.PI * t * 3); const r = 0.12 + 0.36 * (0.5 + 0.5 * Math.sin(2 * Math.PI * t * 2)); return [0.5 + r * Math.cos(b), 0.5 + r * Math.sin(b)]; },
};
const larg = 2 * Math.PI / D.ZONES.length;
const filtre = process.argv[2];
// la compensation de volume monte le sinus jusqu'a +12 dB : on la coupe pour mesurer les effets eux-memes
const compense = process.argv.includes('--compense');
for (const z of D.ZONES) {
  if (filtre && !z.id.startsWith(filtre)) continue;
  const a = z.angle * Math.PI / 180, res = [];
  for (const [nom, ch] of Object.entries(chemins)) {
    const chemin = ch(a, larg / 2), e = new D.DeriveEngine(sr);
    e.setTempo(120); e.compense = compense; let [x, y] = chemin(0); e.set('x', x); e.set('y', y); e.reset();
    const B = 128, il = new Float32Array(B), ol = new Float32Array(B), or = new Float32Array(B);
    let prev = 0, clics = 0, pire = 0;
    for (let s = 0; s < n; s += B) {
      [x, y] = chemin(s / n); e.set('x', x); e.set('y', y);
      for (let i = 0; i < B; i++) il[i] = A * Math.sin(2 * Math.PI * f * (s + i) / sr);
      e.process(il, il, ol, or, B);
      for (let i = 0; i < B; i++) { const d = Math.abs(ol[i] - prev); prev = ol[i]; if (s + i > 100) { if (d > pasMax * 4) clics++; pire = Math.max(pire, d / pasMax); } }
    }
    res.push(`${nom} : ${clics} clics, pire saut ${pire.toFixed(1)}x`);
  }
  console.log(z.nom.padEnd(15), res.join(' | '));
}
