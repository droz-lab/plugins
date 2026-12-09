// Rendus WAV du prototype, avec le meme moteur que la page : node rendu.js [dossier] [fichier.wav]
// Sans fichier : boucle de test synthetique. Produit : sec, chaque zone au plein, une balade sur le pad.
'use strict';
const fs = require('fs');
const path = require('path');
const D = require('./derive-dsp.js');

const dossier = process.argv[2] || path.join(__dirname, 'rendus');
const source = process.argv[3];
const SR = 48000, BPM = 120;
fs.mkdirSync(dossier, { recursive: true });

function lireWav(f) {
  const b = fs.readFileSync(f);
  let o = 12, fmt = null, data = null;
  while (o + 8 <= b.length) {
    const id = b.toString('ascii', o, o + 4), sz = b.readUInt32LE(o + 4);
    if (id === 'fmt ') fmt = { tag: b.readUInt16LE(o + 8), ch: b.readUInt16LE(o + 10), sr: b.readUInt32LE(o + 12), bits: b.readUInt16LE(o + 22) };
    if (id === 'data') data = b.subarray(o + 8, o + 8 + sz);
    o += 8 + sz + (sz & 1);
  }
  const n = data.length / (fmt.bits / 8) / fmt.ch, L = new Float32Array(n), R = new Float32Array(n);
  for (let i = 0; i < n; i++) for (let c = 0; c < 2; c++) {
    const cc = Math.min(c, fmt.ch - 1), off = (i * fmt.ch + cc) * fmt.bits / 8;
    const v = fmt.bits === 16 ? data.readInt16LE(off) / 32768 : fmt.bits === 24 ? data.readIntLE(off, 3) / 8388608 : fmt.tag === 3 ? data.readFloatLE(off) : data.readInt32LE(off) / 2147483648;
    (c ? R : L)[i] = v;
  }
  return { L, R, sr: fmt.sr };
}

function ecrireWav(f, L, R, sr) {
  const n = L.length, b = Buffer.alloc(44 + n * 4);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 4, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16);
  b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(sr, 24); b.writeUInt32LE(sr * 4, 28);
  b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 4, 40);
  for (let i = 0; i < n; i++) {
    b.writeInt16LE(Math.round(Math.max(-1, Math.min(1, L[i])) * 32767), 44 + i * 4);
    b.writeInt16LE(Math.round(Math.max(-1, Math.min(1, R[i])) * 32767), 46 + i * 4);
  }
  fs.writeFileSync(f, b);
}

/** Rend la source en boucle pendant `secondes`, le point suivant chemin(t 0..1) -> [x, y]. */
function rendre(src, secondes, chemin, reglages) {
  const e = new D.DeriveEngine(src.sr);
  e.setTempo(BPM);
  Object.entries(reglages || {}).forEach(([k, v]) => e.set(k, v));
  const n = Math.round(secondes * src.sr), L = new Float32Array(n), R = new Float32Array(n);
  const B = 128, il = new Float32Array(B), ir = new Float32Array(B), ol = new Float32Array(B), or = new Float32Array(B);
  let nan = 0, crete = 0;
  const [x0, y0] = chemin(0); e.set('x', x0); e.set('y', y0); e.reset();
  for (let s = 0; s < n; s += B) {
    const m = Math.min(B, n - s);
    const [x, y] = chemin(s / n); e.set('x', x); e.set('y', y);
    for (let i = 0; i < m; i++) { const j = (s + i) % src.L.length; il[i] = src.L[j]; ir[i] = src.R[j]; }
    e.process(il, ir, ol, or, m);
    for (let i = 0; i < m; i++) {
      if (!Number.isFinite(ol[i]) || !Number.isFinite(or[i])) nan++;
      crete = Math.max(crete, Math.abs(ol[i]), Math.abs(or[i]));
      L[s + i] = ol[i]; R[s + i] = or[i];
    }
  }
  return { L, R, nan, crete, latence: e.latency };
}

const src = source ? lireWav(source) : (() => { const b = D.boucleTest(SR, BPM, 2); return { L: b.L, R: b.R, sr: SR }; })();
const duree = 8; // 4 mesures a 120
const rms = (a) => Math.sqrt(a.reduce((s, v) => s + v * v, 0) / a.length);
const rapport = [];

const sec = rendre(src, duree, () => [0.5, 0.5]);
// le centre doit rendre le son d'origine, retarde de la latence
let ecart = 0;
for (let i = sec.latence; i < sec.L.length; i++) ecart = Math.max(ecart, Math.abs(sec.L[i] - src.L[(i - sec.latence) % src.L.length]));
rapport.push(`centre (propre) : ecart max au son d'origine ${ecart.toExponential(2)}, latence ${sec.latence} ech.`);
ecrireWav(path.join(dossier, '00-sec.wav'), sec.L, sec.R, src.sr);

D.ZONES.forEach((z, i) => {
  // dans la zone : on part du centre vers le bord (profondeur), puis on balaie la zone d'un bord a l'autre
  const r = rendre(src, duree, (t) => {
    const a0 = z.angle * Math.PI / 180;
    if (t < 0.5) { const rr = 0.08 + 0.42 * t * 2; return [0.5 + rr * Math.cos(a0), 0.5 + rr * Math.sin(a0)]; }
    const a = a0 + (Math.PI / 6) * (1 - 4 * (t - 0.5)); return [0.5 + 0.45 * Math.cos(a), 0.5 + 0.45 * Math.sin(a)];
  });
  rapport.push(`${z.nom.padEnd(15)} niveau ${(20 * Math.log10(rms(r.L) / rms(sec.L))).toFixed(1).padStart(5)} dB, crete ${r.crete.toFixed(2)}, non finis ${r.nan}`);
  ecrireWav(path.join(dossier, `${String(i + 1).padStart(2, '0')}-${z.id}.wav`), r.L, r.R, src.sr);
});

// balade : deux tours du pad en spirale, du centre vers le bord et retour
const balade = rendre(src, 32, (t) => {
  const a = Math.PI / 2 - t * 4 * Math.PI, rr = 0.45 * Math.sin(Math.PI * Math.min(1, t * 1.15));
  return [0.5 + rr * Math.cos(a), 0.5 + rr * Math.sin(a)];
});
rapport.push(`balade (32 s)   crete ${balade.crete.toFixed(2)}, non finis ${balade.nan}`);
ecrireWav(path.join(dossier, '09-balade.wav'), balade.L, balade.R, src.sr);

console.log(rapport.join('\n'));
