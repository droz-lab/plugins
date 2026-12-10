// DrozVox : EQ dynamique (module 2, juste apres le Tune). Fonctionne en AudioWorklet (ecoute, export) et sous node (bancs).
// Ergonomie reprise de Pro-Q (points a creer / glisser, bandes dynamiques), habillage Droz.
// - Jusqu'a 12 bandes en serie. Types : cloche, plateau bas, plateau haut, coupe-bas, coupe-haut, coupe-bande.
//   Coupes : 12, 24 ou 48 dB/oct (Butterworth en cascade, le Q regle la resonance du dernier etage).
// - Filtres : SVF TPT (Simper, "Linear Trap Optimised SVF") : stables quand on les bouge, reponse = transformee
//   bilineaire exacte du prototype analogique (meme formule pour l'ecran : reponse() ci-dessous).
// - Bande dynamique (cloche et plateaux) : un detecteur passe-bande a la frequence et au Q de la bande, sur l'entree
//   (comme Pro-Q), crete stereo, attaque 5 ms, retour 80 ms. Au-dessus du Seuil, le gain part du gain statique et va
//   vers gain + Plage, a 2:1 avec un genou de 6 dB, sans depasser la Plage. Plage negative = la bande se creuse
//   quand ca deborde (EQ dynamique classique), positive = elle monte.
// - Reglages lisses (fréquence en log, gain, Q), coefficients recalcules tous les 16 echantillons. Changement de type,
//   de pente, allumage, ajout ou retrait d'une bande : fondu de 5 ms (la bande se retire, change, revient).
// Latence nulle. Aucune allocation dans bloc(). Valeurs non finies remplacees par 0.
(function () {
'use strict';
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const dbToGain = (db) => Math.exp(db * 0.11512925);
const gainToDb = (g) => 8.6858896 * Math.log(Math.max(g, 1e-7));
const alphaFor = (s, fs) => 1 - Math.exp(-1 / (Math.max(s, 1e-7) * fs));
const MAXB = 12, SOUS = 16;
const TYPES_EQ = ['cloche', 'plateauBas', 'plateauHaut', 'coupeBas', 'coupeHaut', 'coupeBande'];
const DYNAMIQUE = { cloche: true, plateauBas: true, plateauHaut: true };
// Q des etages Butterworth : 12 dB = 1 etage, 24 = 2, 48 = 4
const QBW = { 12: [Math.SQRT1_2], 24: [0.5412, 1.3066], 48: [0.5098, 0.6013, 0.9000, 2.5629] };
const BANDE0 = { on: true, type: 'cloche', f: 1000, g: 0, q: 1, pente: 24, dyn: false, plage: -6, seuil: -30 };
const EQ0 = { on: true, sortie: 0, bandes: [] };

// coefficients d'un etage SVF (Simper) : sortie = m0*x + m1*v1 + m2*v2
function coefs(type, fs, f, gDb, q, qEtage, dernier, o) {
  const fc = clamp(f, 10, 0.49 * fs), t = Math.tan(Math.PI * fc / fs);
  let g = t, k = 1 / Math.max(0.025, q), m0 = 1, m1 = 0, m2 = 0;
  if (type === 'cloche') { const A = Math.pow(10, gDb / 40); k = 1 / (Math.max(0.025, q) * A); m1 = k * (A * A - 1); }
  else if (type === 'plateauBas') { const A = Math.pow(10, gDb / 40); g = t / Math.sqrt(A); k = 1 / Math.max(0.025, q); m1 = k * (A - 1); m2 = A * A - 1; }
  else if (type === 'plateauHaut') { const A = Math.pow(10, gDb / 40); g = t * Math.sqrt(A); k = 1 / Math.max(0.025, q); m0 = A * A; m1 = k * (1 - A) * A; m2 = 1 - A * A; }
  else if (type === 'coupeBande') { m1 = -k; }
  else {   // coupes : Butterworth ; le dernier etage porte la resonance (Q 0,71 = plat)
    const qq = dernier ? qEtage * Math.max(0.1, q) / Math.SQRT1_2 : qEtage; k = 1 / qq;
    if (type === 'coupeBas') { m0 = 1; m1 = -k; m2 = -1; } else { m0 = 0; m1 = 0; m2 = 1; }
  }
  o.g = g; o.k = k; o.a1 = 1 / (1 + g * (g + k)); o.a2 = g * o.a1; o.a3 = g * o.a2; o.m0 = m0; o.m1 = m1; o.m2 = m2;
  return o;
}
// reponse en amplitude d'une bande a la frequence fr (pour l'ecran ; exacte : meme calcul que l'audio)
function reponse(b, fr, fs, gDb) {
  const type = b.type, pente = b.type === 'coupeBas' || b.type === 'coupeHaut' ? (QBW[b.pente] ? b.pente : 24) : 12;
  const qs = type === 'coupeBas' || type === 'coupeHaut' ? QBW[pente] : [1];
  let mag = 1; const o = {};
  for (let s = 0; s < qs.length; s++) {
    coefs(type, fs, b.f, gDb == null ? b.g : gDb, b.q, qs[s], s === qs.length - 1, o);
    const W = Math.tan(Math.PI * Math.min(fr, 0.4999 * fs) / fs) / o.g;   // s = jW (frequence prewarpee)
    // D = 1 - W² + j k W ; v1 = jW / D ; v2 = 1 / D
    const dr = 1 - W * W, di = o.k * W, d2 = dr * dr + di * di;
    const v1r = (W * di) / d2, v1i = (W * dr) / d2, v2r = dr / d2, v2i = -di / d2;
    const hr = o.m0 + o.m1 * v1r + o.m2 * v2r, hi = o.m1 * v1i + o.m2 * v2i;
    mag *= Math.sqrt(hr * hr + hi * hi);
  }
  return mag;
}

class Etage {   // un SVF stereo
  constructor() { this.ic1 = [0, 0]; this.ic2 = [0, 0]; this.c = { g: 0, k: 1, a1: 1, a2: 0, a3: 0, m0: 1, m1: 0, m2: 0 }; }
  run(x, ch) {
    const c = this.c, i1 = this.ic1[ch], i2 = this.ic2[ch];
    const v3 = x - i2, v1 = c.a1 * i1 + c.a2 * v3, v2 = i2 + c.a2 * i1 + c.a3 * v3;
    this.ic1[ch] = 2 * v1 - i1; this.ic2[ch] = 2 * v2 - i2;
    return c.m0 * x + c.m1 * v1 + c.m2 * v2;
  }
  vider() { this.ic1[0] = this.ic1[1] = this.ic2[0] = this.ic2[1] = 0; }
  sain() { for (let ch = 0; ch < 2; ch++) { if (!Number.isFinite(this.ic1[ch]) || Math.abs(this.ic1[ch]) < 1e-25) this.ic1[ch] = 0; if (!Number.isFinite(this.ic2[ch]) || Math.abs(this.ic2[ch]) < 1e-25) this.ic2[ch] = 0; } }
}
class Bande {
  constructor() {
    this.r = Object.assign({}, BANDE0); this.actif = false;
    this.et = [new Etage(), new Etage(), new Etage(), new Etage()]; this.nEt = 1;
    this.det = new Etage();   // detecteur passe-bande
    this.type = 'cloche'; this.pente = 24; this.mix = 0; this.cible = 0;   // fondu de la bande (0 = transparente)
    this.vise = 0; this.f = 1000; this.g = 0; this.q = 1; this.env = 0; this.dyn = 0; this.gEff = 0; this.niv = -120;
  }
}
class EqDyn {
  constructor(fs) {
    this.fs = fs; this.on = 1; this.r = JSON.parse(JSON.stringify(EQ0));
    this.b = Array.from({ length: MAXB }, () => new Bande());
    this.sortie = 1; this.aS = alphaFor(0.02, fs); this.aSub = 1 - Math.exp(-SOUS / (0.02 * fs));
    this.pasFondu = 1 / (0.005 * fs); this.aDyn = 1 - Math.exp(-SOUS / (0.002 * fs));   // fondu de 5 ms ; gain dynamique lisse sur 2 ms
    this.att = alphaFor(0.005, fs); this.rel = alphaFor(0.08, fs);
    this.k = 0; this.tmp = {};
    this.appliquer(true);
  }
  regler(r) {
    if (!r) return;
    if (typeof r.on === 'boolean') this.r.on = r.on;
    if (typeof r.sortie === 'number') this.r.sortie = r.sortie;
    if (Array.isArray(r.bandes)) {
      this.r.bandes = r.bandes.slice(0, MAXB).map((x) => { if (!x) return null; const o = Object.assign({}, BANDE0); if (x) for (const k in BANDE0) if (typeof x[k] === typeof BANDE0[k]) o[k] = x[k]; if (!TYPES_EQ.includes(o.type)) o.type = 'cloche'; return o; });
    }
    this.cibles();
  }
  cibles() {   // ce que chaque bande doit devenir ; une bande qui change de structure passe par 0 (fondu)
    for (let i = 0; i < MAXB; i++) {
      const B = this.b[i], x = this.r.bandes[i];
      B.actif = !!(x && x.on); if (x) B.r = x;   // emplacements fixes : une case vide (null) = pas de bande
      B.cible = B.actif ? 1 : 0;
    }
  }
  appliquer(immediat) {
    this.cibles(); this.on = this.r.on ? 1 : 0; this.sortie = dbToGain(clamp(this.r.sortie, -24, 24));
    if (immediat) for (const B of this.b) { if (!B.actif) { B.mix = B.vise = 0; continue; } this.structure(B); B.f = B.r.f; B.g = B.r.g; B.q = B.r.q; B.mix = B.vise = 1; B.dyn = 0; this.coefsBande(B, B.g); }
  }
  structure(B) {
    B.type = B.r.type; B.pente = QBW[B.r.pente] ? B.r.pente : 24;
    B.nEt = B.type === 'coupeBas' || B.type === 'coupeHaut' ? QBW[B.pente].length : 1;
    for (const e of B.et) e.vider(); B.det.vider(); B.env = 0;
  }
  coefsBande(B, gDb) {
    const qs = B.type === 'coupeBas' || B.type === 'coupeHaut' ? QBW[B.pente] : null;
    for (let s = 0; s < B.nEt; s++) coefs(B.type, this.fs, B.f, gDb, B.q, qs ? qs[s] : 1, s === B.nEt - 1, B.et[s].c);
    coefs('coupeBande', this.fs, B.f, 0, B.q, 1, true, B.det.c); B.det.c.m0 = 0; B.det.c.m1 = B.det.c.k; B.det.c.m2 = 0;   // passe-bande, 0 dB au centre
  }
  controle() {   // tous les 16 echantillons : glissement des reglages, dynamique, coefficients, cibles des fondus
    const fs = this.fs, kS = this.aSub, kD = this.aDyn;
    for (let i = 0; i < MAXB; i++) {
      const B = this.b[i], r = B.r;
      if (B.mix > 0) B.niv = gainToDb(B.env);
      let change = B.actif && (r.type !== B.type || ((r.type === 'coupeBas' || r.type === 'coupeHaut') && (QBW[r.pente] ? r.pente : 24) !== B.pente));
      if (change && B.mix <= 0) { this.structure(B); B.f = r.f; B.g = r.g; B.q = r.q; B.dyn = 0; change = false; }   // la bande s'est retiree : elle revient avec sa nouvelle forme
      B.vise = change ? 0 : B.cible;
      if (B.mix <= 0 && B.vise <= 0) { B.gEff = 0; continue; }
      if (B.mix <= 0) { this.structure(B); B.f = r.f; B.g = r.g; B.q = r.q; B.dyn = 0; }
      B.f *= Math.pow(clamp(r.f, 10, 0.49 * fs) / B.f, kS); B.g += kS * (clamp(r.g, -30, 30) - B.g); B.q *= Math.pow(clamp(r.q, 0.1, 40) / B.q, kS);
      let d = 0;
      if (DYNAMIQUE[B.type] && r.dyn) {
        const over = B.niv - r.seuil, kn = 6;   // genou de 6 dB, 2:1, borne a la Plage
        d = over <= -kn / 2 ? 0 : over < kn / 2 ? (over + kn / 2) * (over + kn / 2) / (4 * kn) : over * 0.5;
        d = Math.min(Math.abs(r.plage), d) * Math.sign(r.plage);
      }
      B.dyn += kD * (d - B.dyn);
      const gd = B.g + B.dyn;
      B.gEff = DYNAMIQUE[B.type] ? gd : 0;
      this.coefsBande(B, clamp(gd, -36, 36));
    }
  }
  bloc(ins, outs, n) {
    const L = ins[0], R = ins[1] || ins[0], aS = this.aS, pF = this.pasFondu;
    const tOn = this.r.on ? 1 : 0, tOut = dbToGain(clamp(this.r.sortie, -24, 24));
    for (let i = 0; i < n; i++) {
      if (--this.k <= 0) { this.k = SOUS; this.controle(); }
      this.on += aS * (tOn - this.on); this.sortie += aS * (tOut - this.sortie);
      const x0 = L[i], x1 = R[i]; let y0 = x0, y1 = x1;
      for (let k = 0; k < MAXB; k++) {
        const B = this.b[k];
        if (B.mix !== B.vise) B.mix = B.mix < B.vise ? Math.min(B.vise, B.mix + pF) : Math.max(B.vise, B.mix - pF);   // fondu, echantillon par echantillon
        if (B.mix <= 0) continue;
        if (DYNAMIQUE[B.type]) {   // detecteur sur l'entree de l'EQ (comme Pro-Q) ; tourne aussi en statique (Seuil auto)
          const a = Math.max(Math.abs(B.det.run(x0, 0)), Math.abs(B.det.run(x1, 1)));
          B.env += (a > B.env ? this.att : this.rel) * (a - B.env);
        }
        let z0 = y0, z1 = y1;
        for (let s = 0; s < B.nEt; s++) { z0 = B.et[s].run(z0, 0); z1 = B.et[s].run(z1, 1); }
        y0 += B.mix * (z0 - y0); y1 += B.mix * (z1 - y1);
      }
      let o0 = x0 + this.on * (y0 * this.sortie - x0), o1 = x1 + this.on * (y1 * this.sortie - x1);
      if (!Number.isFinite(o0)) o0 = 0; if (!Number.isFinite(o1)) o1 = 0;
      outs[0][i] = o0; if (outs[1]) outs[1][i] = o1;
    }
    for (const B of this.b) { for (const e of B.et) e.sain(); B.det.sain(); if (!Number.isFinite(B.env)) B.env = 0; if (!Number.isFinite(B.dyn)) B.dyn = 0; }
  }
  mesures() { return { gain: this.b.map((B) => B.gEff), niveau: this.b.map((B) => B.niv), dyn: this.b.map((B) => B.dyn) }; }
}

const api = { EqDyn, EQ0, BANDE0, TYPES_EQ, DYNAMIQUE, QBW, reponse, MAXB };
if (typeof registerProcessor === 'function') {
  class Proc extends AudioWorkletProcessor {
    constructor(options) {
      super(); this.m = new EqDyn(sampleRate); this.compte = 0; this.vide = new Float32Array(128);
      if (options && options.processorOptions) { this.m.regler(options.processorOptions); this.m.appliquer(true); }
      this.port.onmessage = (e) => this.m.regler(e.data);
    }
    process(inputs, outputs) {
      const x = inputs[0], out = outputs[0], n = out[0].length;
      if (this.vide.length < n) this.vide = new Float32Array(n);
      const a = x && x.length ? x[0] : this.vide, b = x && x.length > 1 ? x[1] : a;
      this.m.bloc([a, b], [out[0], out[1] || out[0]], n);
      if ((this.compte += n) >= 1536) { this.compte = 0; this.port.postMessage(this.m.mesures()); }
      return true;
    }
  }
  registerProcessor('drozvox-eq', Proc);
} else if (typeof module !== 'undefined' && module.exports) module.exports = api;
else if (typeof window !== 'undefined') window.DrozVoxEq = api;
})();
