// DrozVox : modules 4 a 6 du vocal strip (lead seule). Fonctionne en AudioWorklet (ecoute, export) et sous node (bancs).
// - Comp : compression multi-etages facon Nectar 5, 3 etages en serie, type au choix par etage :
//   Opto / VCA / FET = dynamiques portees de CCB Comp (plugins/CCB/ccb-rack/shared/dsp/CompModels.cpp), sans la
//   coloration ni la saturation (propre, pas de repliement) ; Clipper = ecretage doux avec antiderivee (ADAA 1er ordre).
//   Gain d'entree (attaque les etages), gain auto par etage (estimation de CCB Comp, eteint par defaut), Mix parallele,
//   Sortie. Latence nulle.
// - Multibande : facon Pro-MB, 1 a 5 bandes LR4, par bande compression vers le bas et vers le haut, gain ; moteur
//   d'enveloppes de CCB Rack (MultibandProcessor.cpp). Latence nulle.
// - Doubleur : deux copies de la lead, desaccordees (+/- cents, decaleur a deux tetes croisees), decalees (ms), placees
//   a gauche et a droite, avec une derive lente semee (Variation). Les harmonies n'y passent jamais. Latence nulle.
// Aucune allocation dans bloc(). Reglages lisses. Valeurs non finies remplacees par 0.
(function () {
'use strict';
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const dbToGain = (db) => Math.exp(db * 0.11512925);
const gainToDb = (g) => 8.6858896 * Math.log(Math.max(g, 1e-6));
const alphaFor = (s, fs) => 1 - Math.exp(-1 / (Math.max(s, 1e-7) * fs));
const lerp = (a, b, t) => a + (b - a) * t;
function kneeCurve(over, slope, knee) {
  if (knee > 1e-3) { const h = 0.5 * knee; if (over <= -h) return 0; if (over < h) { const t = over + h; return slope * t * t / (2 * knee); } }
  else if (over <= 0) return 0;
  return slope * over;
}
const optoRatio = (r) => 1 + 3 * (1 - 1 / Math.max(1, r)) / (1 - 1 / 20);
const autoMakeupDb = (thr, ratio) => Math.min(24, 0.8 * Math.max(0, -12 - thr) * (1 - 1 / Math.max(1, ratio)));
const timeScale = (p) => Math.pow(3, (p - 0.5) * 2);

class HP {   // passe-haut RBJ 2e ordre, 2 canaux (filtre de detection)
  constructor(fs, f) { const w = 2 * Math.PI * f / fs, a = Math.sin(w) / (2 * 0.707), c = Math.cos(w), a0 = 1 + a;
    this.b0 = (1 + c) / 2 / a0; this.b1 = -(1 + c) / a0; this.b2 = this.b0; this.a1 = -2 * c / a0; this.a2 = (1 - a) / a0; this.s1 = [0, 0]; this.s2 = [0, 0]; }
  run(x, c) { const y = this.b0 * x + this.s1[c]; this.s1[c] = this.b1 * x - this.a1 * y + this.s2[c]; this.s2[c] = this.b2 * x - this.a2 * y; return y; }
}

// ------------------------------------------------------------------------------------------------------------
// COMP
const TYPES = ['eteint', 'opto', 'vca', 'fet', 'clip'];
const COMP0 = {
  on: true, entree: 0, mix: 100, sortie: 0, auto: false,
  etages: [{ type: 'opto', seuil: -18, ratio: 2.5, vitesse: 0.5 }, { type: 'fet', seuil: -10, ratio: 4, vitesse: 0.35 }, { type: 'clip', seuil: -3, ratio: 0.5, vitesse: 0.5 }],
};
class Etage {
  constructor(fs) {
    this.fs = fs; this.hp = new HP(fs, 100); this.type = 'eteint';
    this.fb = [0, 0]; this.light = [0, 0]; this.envF = [0, 0]; this.envS = [0, 0]; this.mem = [0, 0]; this.env = [0, 0]; this.peak = [0, 0]; this.ms = [0, 0]; this.slow = [0, 0];
    this.g = 0; this.xp = [0, 0]; this.Fp = [0, 0];
    this.aLight = alphaFor(0.02, fs); this.aMemUp = alphaFor(2.5, fs); this.aMemDown = alphaFor(8, fs); this.aRms = alphaFor(0.008, fs);
    this.aSlowAtt = alphaFor(0.4, fs); this.aSlowRel = alphaFor(1.5, fs); this.aAutoFast = alphaFor(0.1, fs);
    this.fetPeakRel = 1 - alphaFor(0.002, fs);
    this.vit = -1; this.on = 0; this.makeup = 0;
  }
  changer(type) {   // nouveau moteur : il demarre avec la reduction deja etablie (pas de saut)
    if (type === this.type) return;
    const g = this.g; this.type = type;
    for (let c = 0; c < 2; c++) { this.envF[c] = this.envS[c] = this.env[c] = this.slow[c] = g; this.mem[c] = clamp(g / 10, 0, 1) * 0.5; this.Fp[c] = this.F(this.xp[c]); }
  }
  temps(p) {
    if (p === this.vit) return; this.vit = p; const fs = this.fs;
    this.optoScale = timeScale(p); this.optoRelF = alphaFor(0.06 * this.optoScale, fs);
    const vA = 0.1 * Math.pow(1000, p * 0.75), vR = 10 * Math.pow(200, p);   // VCA : 0,1 - 18 ms ; 10 ms - 2 s
    this.vcaAtt = alphaFor(vA / 1000, fs); this.vcaRel = alphaFor(vR / 1000, fs); this.vcaPeakRel = 1 - alphaFor(clamp(0.1 * vR / 1000, 0.0005, 0.01), fs);
    this.fetAtt = alphaFor(0.02 * Math.pow(50, Math.pow(p, 1.6)) / 1000, fs); this.fetRel = alphaFor(50 * Math.pow(22, Math.pow(p, 1.6)) / 1000, fs);
  }
  // clipper : lineaire jusqu'a a = durete * T, puis courbe tanh qui tend vers T ; F = antiderivee (ADAA)
  regClip(T, dur) { this.T = T; this.a = clamp(dur, 0, 0.95) * T; this.b = T - this.a; }
  f(x) { const u = Math.abs(x); if (u <= this.a) return x; return Math.sign(x) * (this.a + this.b * Math.tanh((u - this.a) / this.b)); }
  F(x) { const u = Math.abs(x); if (u <= this.a) return 0.5 * x * x; const v = (u - this.a) / this.b; return 0.5 * this.a * this.a + this.a * (u - this.a) + this.b * this.b * (v + Math.log1p(Math.exp(-2 * v)) - Math.LN2); }
  // un echantillon stereo : x0, x1 -> this.y0, this.y1 ; reglages deja lisses
  pas(x0, x1, seuil, ratio) {
    const t = this.type;
    if (t === 'clip') {
      let y0, y1; const F0 = this.F(x0), F1 = this.F(x1);
      const d0 = x0 - this.xp[0], d1 = x1 - this.xp[1];
      y0 = Math.abs(d0) > 1e-6 ? (F0 - this.Fp[0]) / d0 : this.f(0.5 * (x0 + this.xp[0]));
      y1 = Math.abs(d1) > 1e-6 ? (F1 - this.Fp[1]) / d1 : this.f(0.5 * (x1 + this.xp[1]));
      this.xp[0] = x0; this.xp[1] = x1; this.Fp[0] = F0; this.Fp[1] = F1;
      const m = Math.max(Math.abs(x0), Math.abs(x1)); this.g = m > this.a ? Math.max(0, gainToDb(m) - gainToDb(this.f(m))) : 0;   // reduction (affichage) : courbe statique
      this.y0 = y0; this.y1 = y1; return;
    }
    this.xp[0] = x0; this.xp[1] = x1;
    let g = 0;
    if (t === 'opto') {
      const R = optoRatio(ratio), k = R - 1, aMax = 0.9 / (1 + k);
      let lv = 0; for (let c = 0; c < 2; c++) { const a = Math.abs(this.hp.run(this.fb[c], c)); this.light[c] = a > this.light[c] ? a : this.light[c] + this.aLight * (a - this.light[c]); lv = Math.max(lv, this.light[c]); }
      const target = kneeCurve(gainToDb(lv) - seuil, k, 12), now = 0.5 * this.envF[0] + 0.5 * this.envS[0];
      let aA = 0; if (target > this.envF[0] || target > this.envS[0]) aA = Math.min(alphaFor(0.01 * this.optoScale / (1 + 0.06 * Math.max(0, target - now)), this.fs), aMax);
      const aS = alphaFor((0.5 + 4.5 * this.mem[0]) * this.optoScale, this.fs);
      this.envF[0] += (target > this.envF[0] ? aA : this.optoRelF) * (target - this.envF[0]);
      this.envS[0] += (target > this.envS[0] ? aA : aS) * (target - this.envS[0]);
      g = 0.5 * this.envF[0] + 0.5 * this.envS[0];
      const mt = clamp(target / 10, 0, 1); this.mem[0] += (mt > this.mem[0] ? this.aMemUp : this.aMemDown) * (mt - this.mem[0]);
      this.makeup = Math.min(24, 1.3 * autoMakeupDb(seuil, R));
    } else if (t === 'vca') {
      const R = Math.max(1, ratio), slope = 1 - 1 / R; let lv = 0;
      for (let c = 0; c < 2; c++) { const s = this.hp.run(c ? x1 : x0, c), a = Math.abs(s); this.peak[c] = Math.max(a, this.peak[c] * this.vcaPeakRel); this.ms[c] += this.aRms * (s * s - this.ms[c]);
        const rms = Math.sqrt(2 * Math.max(0, this.ms[c])); lv = Math.max(lv, this.peak[c] + 0.6 * (rms - this.peak[c])); }
      const target = kneeCurve(gainToDb(lv) - seuil, slope, 6), rel = this.vcaRel + 0.5 * (this.aAutoFast - this.vcaRel);
      this.env[0] += (target > this.env[0] ? this.vcaAtt : rel) * (target - this.env[0]);
      this.slow[0] += (target > this.slow[0] ? this.aSlowAtt : this.aSlowRel) * (target - this.slow[0]);
      g = this.env[0] + 0.5 * (Math.max(this.env[0], this.slow[0]) - this.env[0]);
      this.makeup = autoMakeupDb(seuil, R);
    } else if (t === 'fet') {
      const R = clamp(ratio, 1, 20), k = R - 1, knee = 2 + 4 * (20 - Math.max(4, R)) / 16, aA = Math.min(this.fetAtt, 0.9 / (1 + k)); let lv = 0;
      for (let c = 0; c < 2; c++) { const a = Math.abs(this.hp.run(this.fb[c], c)); this.peak[c] = Math.max(a, this.peak[c] * this.fetPeakRel); lv = Math.max(lv, this.peak[c]); }
      const target = kneeCurve(gainToDb(lv) - seuil, k, knee);
      this.env[0] += (target > this.env[0] ? aA : this.fetRel) * (target - this.env[0]); g = this.env[0];
      this.makeup = Math.min(24, 1.3 * autoMakeupDb(seuil, 1 + k));
    }
    const gg = dbToGain(-g); let y0 = x0 * gg, y1 = x1 * gg;
    if (!Number.isFinite(y0)) y0 = 0; if (!Number.isFinite(y1)) y1 = 0;
    this.fb[0] = y0; this.fb[1] = y1; this.g = g; this.y0 = y0; this.y1 = y1;
  }
}
class Comp {
  constructor(fs) {
    this.fs = fs; this.r = JSON.parse(JSON.stringify(COMP0));
    this.et = [0, 1, 2].map(() => new Etage(fs));
    this.aL = alphaFor(0.02, fs);   // lissage des reglages, 20 ms
    this.sm = this.et.map(() => ({ seuil: 0, ratio: 1, mk: 0, on: 0 })); this.mix = 1; this.sortie = 1; this.entree = 1; this.on = 1;
    this.chunk = 256; this.cK = 0; this.cIn = 0; this.cOut = 0; this.cG = [0, 0, 0];
    this.hist = new Float32Array(5 * 32); this.nh = 0;   // jusqu'a 32 morceaux entre deux mesures
    this.appliquer(true);
  }
  regler(r) {
    for (const k of ['on', 'entree', 'mix', 'sortie', 'auto']) if (k in r && typeof r[k] === typeof COMP0[k]) this.r[k] = r[k];
    if (Array.isArray(r.etages)) r.etages.slice(0, 3).forEach((e, i) => { for (const k in COMP0.etages[i]) if (e && k in e && typeof e[k] === typeof COMP0.etages[i][k]) this.r.etages[i][k] = e[k]; });
    this.appliquer(false);
  }
  appliquer(immediat) {
    this.r.etages.forEach((e, i) => { const E = this.et[i]; const t = TYPES.includes(e.type) ? e.type : 'eteint'; if (t !== 'eteint') E.changer(t); E.temps(clamp(e.vitesse, 0, 1)); E.cibleOn = t === 'eteint' ? 0 : 1; });
    if (immediat) { this.entree = dbToGain(clamp(this.r.entree, -24, 24)); this.on = this.r.on ? 1 : 0; this.mix = this.r.mix / 100; this.sortie = dbToGain(this.r.sortie); this.et.forEach((E, i) => { const e = this.r.etages[i], s = this.sm[i]; s.seuil = e.seuil; s.ratio = e.ratio; s.on = E.cibleOn; E.regClip(dbToGain(e.seuil), e.ratio); }); }
  }
  bloc(ins, outs, n) {
    const r = this.r, a = this.aL, aOn = alphaFor(0.005, this.fs);
    const vIn = dbToGain(clamp(r.entree, -24, 24)), vOn = r.on ? 1 : 0, vMix = clamp(r.mix, 0, 100) / 100, vOut = dbToGain(clamp(r.sortie, -24, 24));
    const L = ins[0], R = ins[1] || ins[0];
    for (let i = 0; i < n; i++) {
      this.on += aOn * (vOn - this.on); this.entree += a * (vIn - this.entree); this.mix += a * (vMix - this.mix); this.sortie += a * (vOut - this.sortie);
      const x0 = L[i], x1 = R[i], e0 = x0 * this.entree, e1 = x1 * this.entree; let y0 = e0, y1 = e1;   // gain d'entree : attaque plus ou moins les etages
      for (let k = 0; k < 3; k++) {
        const E = this.et[k], e = r.etages[k], s = this.sm[k];
        s.on += aOn * (E.cibleOn - s.on); s.seuil += a * (clamp(e.seuil, -60, 0) - s.seuil); s.ratio += a * (e.ratio - s.ratio);
        if (s.on < 1e-4 && E.cibleOn === 0) { E.g = 0; continue; }
        if (E.type === 'clip' && (i & 15) === 0) E.regClip(dbToGain(s.seuil), clamp(s.ratio, 0, 1));
        E.pas(y0, y1, s.seuil, s.ratio);
        s.mk += a * ((r.auto && E.type !== 'clip' ? E.makeup : 0) - s.mk);
        const m = dbToGain(s.mk);
        y0 += s.on * (E.y0 * m - y0); y1 += s.on * (E.y1 * m - y1);
      }
      const w0 = e0 + this.mix * (y0 - e0), w1 = e1 + this.mix * (y1 - e1);
      let o0 = x0 + this.on * (w0 * this.sortie - x0), o1 = x1 + this.on * (w1 * this.sortie - x1);
      if (!Number.isFinite(o0)) o0 = 0; if (!Number.isFinite(o1)) o1 = 0;
      outs[0][i] = o0; if (outs[1]) outs[1][i] = o1;
      // mesures pour la forme d'onde : crete d'entree, de sortie et reduction de chaque etage par morceau de 256
      this.cIn = Math.max(this.cIn, Math.abs(x0), Math.abs(x1)); this.cOut = Math.max(this.cOut, Math.abs(o0), Math.abs(o1));
      for (let k = 0; k < 3; k++) this.cG[k] = Math.max(this.cG[k], this.et[k].g * this.sm[k].on);
      if (++this.cK >= this.chunk) {
        if (this.nh < 32) { const h = this.hist, o = this.nh * 5; h[o] = this.cIn; h[o + 1] = this.cOut; h[o + 2] = this.cG[0]; h[o + 3] = this.cG[1]; h[o + 4] = this.cG[2]; this.nh++; }
        this.cK = 0; this.cIn = this.cOut = 0; this.cG[0] = this.cG[1] = this.cG[2] = 0;
      }
    }
  }
  mesures() { const m = { morceaux: Array.from(this.hist.subarray(0, this.nh * 5)), chunk: this.chunk, gr: this.et.map((E, k) => E.g * this.sm[k].on), makeup: this.sm.map((s) => s.mk) }; this.nh = 0; return m; }
}

// ------------------------------------------------------------------------------------------------------------
// MULTIBANDE (CCB Rack)
// facon Pro-MB : 1 a 5 bandes (coupures LR4 a glisser), et par bande une compression vers le bas (Seuil, Ratio) ET vers
// le haut (Seuil haut, Ratio haut, Max), Vitesse, Gain (la "hauteur" de la bande). Moteur : celui de CCB Rack
// (enveloppe lente + enveloppe rapide, la plus basse des deux courbes gagne, remontee coupee sous -80 dB).
const BANDE_MB = { gain: 0, seuil: -24, ratio: 3, seuilHaut: -45, ratioHaut: 1.5, maxHaut: 6, vitesse: 40, on: true, solo: false };
const MB0 = { on: true, entree: 0, sortie: 0, quantite: 100, coupures: [120, 2500], bandes: [0, 1, 2].map(() => Object.assign({}, BANDE_MB)) };
const MBMAX = 5;
class Tpt {
  constructor() { this.ic1 = [0, 0]; this.ic2 = [0, 0]; this.m0 = 1; this.m1 = 0; this.m2 = 0; }
  freq(fs, f, q) { const fc = clamp(f, 5, 0.49 * fs); this.g = Math.tan(Math.PI * fc / fs); this.k = 1 / Math.max(0.05, q); this.a1 = 1 / (1 + this.g * (this.g + this.k)); this.a2 = this.g * this.a1; this.a3 = this.g * this.a2; }
  lp(fs, f, q) { this.freq(fs, f, q); this.m0 = 0; this.m1 = 0; this.m2 = 1; }
  hp(fs, f, q) { this.freq(fs, f, q); this.m0 = 1; this.m1 = -this.k; this.m2 = -1; }
  ap(fs, f, q) { this.freq(fs, f, q); this.m0 = 1; this.m1 = -2 * this.k; this.m2 = 0; }
  run(x, c) { const v3 = x - this.ic2[c], v1 = this.a1 * this.ic1[c] + this.a2 * v3, v2 = this.ic2[c] + this.a2 * this.ic1[c] + this.a3 * v3; this.ic1[c] = 2 * v1 - this.ic1[c]; this.ic2[c] = 2 * v2 - this.ic2[c]; return this.m0 * x + this.m1 * v1 + this.m2 * v2; }
  vider() { this.ic1[0] = this.ic1[1] = this.ic2[0] = this.ic2[1] = 0; }
}
function mbStaticGainDb(L, s) {   // identique a MultibandProcessor::staticGainDb (CCB Rack), garde pour reference
  s = clamp(s, 0, 1);
  const thr = lerp(-18, -30, s), ratio = lerp(3, 30, s * s), knee = lerp(8, 2, s), slope = 1 - 1 / ratio;
  const downAt = (level) => { const over = level - thr; if (2 * over >= knee) return -slope * over; if (2 * over > -knee) { const t = over + 0.5 * knee; return -slope * t * t / (2 * knee); } return 0; };
  const thrUp = lerp(-50, -40, s), upRatio = lerp(1.15, 3.5, s), maxUp = lerp(3, 24, s);
  let up = Math.min(maxUp, Math.max(0, (thrUp - L) * (1 - 1 / upRatio))); up *= clamp((L + 90) / 20, 0, 1);
  return downAt(L) + up + 0.39 * -downAt(-14);
}
// courbe statique d'une bande : gain (dB) selon le niveau L (dB) ; vers le bas au-dessus de Seuil, vers le haut sous Seuil haut
function bandeGainDb(L, b) {
  const down = -kneeCurve(L - clamp(b.seuil, -80, 0), 1 - 1 / Math.max(1, b.ratio), 6);
  let up = Math.min(clamp(b.maxHaut, 0, 24), kneeCurve(clamp(b.seuilHaut, -80, 0) - L, 1 - 1 / Math.max(1, b.ratioHaut), 6));
  up *= clamp((L + 90) / 15, 0, 1);   // rien ne remonte le silence (bruit de fond)
  return down + up;
}
// coupures LR4 en arbre : bande 0 = LP(c0), bande k = LP(ck) de HP(c(k-1)) ; chaque bande passe ensuite par les
// passe-tout LR4 (= passe-tout du 2e ordre, Q 0,71) des coupures suivantes : la somme des bandes est un passe-tout (plate).
class Multibande {
  constructor(fs) {
    this.fs = fs; this.r = JSON.parse(JSON.stringify(MB0));
    const mk = () => [new Tpt(), new Tpt()];
    this.lp = Array.from({ length: MBMAX - 1 }, mk); this.hp = Array.from({ length: MBMAX - 1 }, mk);
    this.ap = Array.from({ length: MBMAX }, () => Array.from({ length: MBMAX - 1 }, () => new Tpt()));   // ap[bande][coupure]
    this.n = 3; this.cible = 3; this.fondu = 1; this.pasF = 1 / (0.005 * fs);   // changement du nombre de bandes : fondu de 5 ms vers le sec
    this.fc = new Float64Array(MBMAX - 1); this.env = new Float64Array(MBMAX).fill(-100); this.fastEnv = new Float64Array(MBMAX).fill(-100);
    this.gainDb = new Float64Array(MBMAX); this.meter = new Float64Array(MBMAX); this.lvl = new Float64Array(MBMAX).fill(-100);
    this.bs = new Float64Array(MBMAX * 2); this.gb = new Float64Array(MBMAX).fill(1); this.act = new Float64Array(MBMAX).fill(1);
    this.s = { quantite: 1, entree: 1, sortie: 1, on: 1 };
    this.att = new Float64Array(MBMAX); this.rel = new Float64Array(MBMAX);
    this.aS = alphaFor(0.02, fs); this.kc = 0;
    this.appliquer(true);
  }
  coupures() {   // coupures demandees : triees, bornees, au moins 1/3 d'octave d'ecart
    const r = this.r, n = clamp(r.bandes.length, 1, MBMAX), out = [];
    for (let k = 0; k < n - 1; k++) { let f = clamp(+r.coupures[k] || 1000, 30, 0.4 * this.fs); if (k) f = Math.max(f, out[k - 1] * 1.26); out.push(Math.min(f, 0.4 * this.fs)); }
    return out;
  }
  filtres() {
    const fs = this.fs, q = Math.SQRT1_2;
    for (let k = 0; k < this.n - 1; k++) { const f = this.fc[k]; for (let s = 0; s < 2; s++) { this.lp[k][s].lp(fs, f, q); this.hp[k][s].hp(fs, f, q); } for (let b = 0; b < MBMAX; b++) this.ap[b][k].ap(fs, f, q); }
  }
  topologie() {   // nouveau nombre de bandes : etats remis a zero (on est au sec, sous le fondu)
    this.n = this.cible; this.rb = this.r.bandes; const c = this.coupures();
    for (let k = 0; k < this.n - 1; k++) this.fc[k] = c[k];
    for (const a of [this.lp, this.hp]) for (const p of a) for (const t of p) t.vider();
    for (const a of this.ap) for (const t of a) t.vider();
    this.env.fill(-100); this.fastEnv.fill(-100); this.gainDb.fill(0); this.filtres();
  }
  temps() {   // Vitesse de chaque bande : attaque 0,3 - 25 ms, retour 25 - 600 ms (CCB Rack)
    for (let b = 0; b < this.n; b++) { const B = this.rb[b]; if (!B) continue; const t = clamp(B.vitesse, 0, 100) / 100;
      this.att[b] = 1 - Math.exp(-1000 / (lerp(0.3, 25, t * t) * this.fs)); this.rel[b] = 1 - Math.exp(-1000 / (lerp(25, 600, t) * this.fs)); }
  }
  regler(r) {
    if (!r) return;
    for (const k of ['on', 'entree', 'sortie', 'quantite']) if (k in r && typeof r[k] === typeof MB0[k]) this.r[k] = r[k];
    if (Array.isArray(r.bandes) && r.bandes.length >= 1) this.r.bandes = r.bandes.slice(0, MBMAX).map((x) => { const o = Object.assign({}, BANDE_MB); if (x) for (const k in BANDE_MB) if (typeof x[k] === typeof BANDE_MB[k]) o[k] = x[k]; return o; });
    if (Array.isArray(r.coupures)) this.r.coupures = r.coupures.slice(0, MBMAX - 1).map((f) => (typeof f === 'number' && Number.isFinite(f) ? f : 1000));
    // ancien format (0.6) : bas / haut / gains[3]
    if (typeof r.bas === 'number' && typeof r.haut === 'number' && !Array.isArray(r.coupures)) this.r.coupures = [r.bas, r.haut];
    if (Array.isArray(r.gains) && !Array.isArray(r.bandes)) r.gains.slice(0, 3).forEach((g, b) => { if (this.r.bandes[b] && typeof g === 'number') this.r.bandes[b].gain = g; });
    this.cible = clamp(this.r.bandes.length, 1, MBMAX);
    if (this.cible === this.n) this.rb = this.r.bandes;   // meme nombre de bandes : reglages pris tout de suite ; sinon apres le fondu
  }
  appliquer() {   // reglages connus des le depart (export, essais) : pas de glissement au demarrage
    const r = this.r, S = this.s;
    this.cible = clamp(r.bandes.length, 1, MBMAX); this.topologie(); this.fondu = 1; this.temps();
    S.quantite = clamp(r.quantite, 0, 100) / 100; S.entree = dbToGain(clamp(r.entree, -24, 24)); S.sortie = dbToGain(clamp(r.sortie, -24, 24)); S.on = r.on ? 1 : 0;
    const solo = r.bandes.some((b) => b.solo);
    for (let b = 0; b < this.n; b++) { const B = r.bandes[b]; this.gb[b] = dbToGain(clamp(B.gain, -24, 24)); this.act[b] = solo ? (B.solo ? 1 : 0) : 1; }
  }
  bloc(ins, outs, n) {
    const r = this.r, fs = this.fs, S = this.s, aS = this.aS, aOn = alphaFor(0.005, fs);
    const L = ins[0], R = ins[1] || ins[0];
    const tQ = clamp(r.quantite, 0, 100) / 100, tIn = dbToGain(clamp(r.entree, -24, 24)), tOut = dbToGain(clamp(r.sortie, -24, 24)), tOn = r.on ? 1 : 0;
    const fastFall = 60 / (0.02 * fs);
    for (let i = 0; i < n; i++) {
      if (--this.kc <= 0) {   // tous les 32 echantillons : coupures qui glissent en log (TPT : stable quand elles bougent)
        this.kc = 32;
        if (this.cible === this.n) { const c = this.coupures(), kb = 1 - Math.exp(-32 / (0.03 * fs)); for (let k = 0; k < this.n - 1; k++) this.fc[k] *= Math.pow(c[k] / this.fc[k], kb); this.filtres(); }
        this.temps();
      }
      // fondu vers le sec quand le nombre de bandes change, puis retour
      if (this.cible !== this.n) { this.fondu -= this.pasF; if (this.fondu <= 0) { this.fondu = 0; this.topologie(); } }
      else if (this.fondu < 1) this.fondu = Math.min(1, this.fondu + this.pasF);
      S.entree += aS * (tIn - S.entree); S.sortie += aS * (tOut - S.sortie); S.quantite += aS * (tQ - S.quantite); S.on += aOn * (tOn - S.on);
      const x0 = L[i], x1 = R[i], N = this.n, bs = this.bs, rb = this.rb, solo = rb.some((b) => b.solo);
      for (let c = 0; c < 2; c++) {
        let rest = (c ? x1 : x0) * S.entree;
        for (let k = 0; k < N - 1; k++) { const lpk = this.lp[k], hpk = this.hp[k]; bs[k * 2 + c] = lpk[1].run(lpk[0].run(rest, c), c); rest = hpk[1].run(hpk[0].run(rest, c), c); }
        bs[(N - 1) * 2 + c] = rest;
        for (let b = 0; b < N - 2; b++) { let v = bs[b * 2 + c]; for (let k = b + 1; k < N - 1; k++) v = this.ap[b][k].run(v, c); bs[b * 2 + c] = v; }
      }
      let y0 = 0, y1 = 0;
      for (let b = 0; b < N; b++) {
        const B = rb[b], v0 = bs[b * 2], v1 = bs[b * 2 + 1];
        const lvl = gainToDb(Math.max(Math.abs(v0), Math.abs(v1)));
        this.env[b] += (lvl > this.env[b] ? this.att[b] : this.rel[b]) * (lvl - this.env[b]);
        this.fastEnv[b] = lvl > this.fastEnv[b] ? lvl : this.fastEnv[b] - fastFall;
        const target = B.on ? Math.min(bandeGainDb(this.env[b], B), bandeGainDb(this.fastEnv[b], B)) : 0;
        this.gainDb[b] += 0.02 * (target - this.gainDb[b]);
        this.gb[b] += aS * ((B.on ? dbToGain(clamp(B.gain, -24, 24)) : 1) - this.gb[b]);
        this.act[b] += aS * ((solo ? (B.solo ? 1 : 0) : 1) - this.act[b]);
        const g = dbToGain(this.gainDb[b] * S.quantite) * this.gb[b] * this.act[b];
        y0 += v0 * g; y1 += v1 * g;
        this.meter[b] = this.gainDb[b] * S.quantite; this.lvl[b] = this.env[b];
      }
      const w = S.on * this.fondu;
      let o0 = y0 * S.sortie * w + x0 * (1 - w), o1 = y1 * S.sortie * w + x1 * (1 - w);
      if (!Number.isFinite(o0)) o0 = 0; if (!Number.isFinite(o1)) o1 = 0;
      outs[0][i] = o0; if (outs[1]) outs[1][i] = o1;
    }
    for (const arr of [this.lp, this.hp, this.ap]) for (const p of arr) for (const t of p) for (let c = 0; c < 2; c++) {
      if (!Number.isFinite(t.ic1[c]) || Math.abs(t.ic1[c]) < 1e-20) t.ic1[c] = 0; if (!Number.isFinite(t.ic2[c]) || Math.abs(t.ic2[c]) < 1e-20) t.ic2[c] = 0; }
    for (let b = 0; b < MBMAX; b++) { if (!Number.isFinite(this.env[b])) this.env[b] = -100; if (!Number.isFinite(this.fastEnv[b])) this.fastEnv[b] = -100; if (!Number.isFinite(this.gainDb[b])) this.gainDb[b] = 0; }
  }
  mesures() { return { gain: Array.from(this.meter.subarray(0, this.n)), niveau: Array.from(this.lvl.subarray(0, this.n)), coupures: Array.from(this.fc.subarray(0, this.n - 1)) }; }
}

// ------------------------------------------------------------------------------------------------------------
// DOUBLEUR
const DB0 = { on: true, volume: -9, largeur: 80, ecart: 18, desaccord: 9, variation: 40 };
class Tete {   // decaleur de hauteur a deux tetes croisees (fenetre 50 ms) + retard de base ; derive lente semee
  constructor(fs, signe, graine) { this.fs = fs; this.signe = signe; this.ph = 0; this.seed = graine; this.drA = 0; this.drB = 0; this.cA = 0; this.cB = 0; this.k = 0; }
  rnd() { this.seed = (this.seed * 16807) % 2147483647; return this.seed / 2147483647 * 2 - 1; }
}
class Doubleur {
  constructor(fs) {
    this.fs = fs; this.r = Object.assign({}, DB0);
    this.N = 1 << Math.ceil(Math.log2(0.2 * fs)); this.buf = new Float32Array(this.N); this.w = 0;   // 200 ms de memoire (mono : la lead)
    this.W = Math.round(0.05 * fs);   // fenetre du decaleur
    this.t = [new Tete(fs, 1, 12345), new Tete(fs, -1, 67891)];
    this.hp = new HP(fs, 140); this.s = { vol: dbToGain(DB0.volume), larg: DB0.largeur / 100, ecart: DB0.ecart, des: DB0.desaccord, varia: DB0.variation / 100, on: 1 };
    this.aS = alphaFor(0.03, fs); this.aDer = alphaFor(0.6, fs); this.pas = Math.round(0.25 * fs);
    this.mesL = 0; this.mesR = 0; this.mesV = [0, 0];
    this.lisa = new Float32Array(256); this.nl = 0; this.dec = 0;
  }
  regler(r) { for (const k in DB0) if (k in r && typeof r[k] === typeof DB0[k]) this.r[k] = r[k]; }
  appliquer() { const r = this.r, S = this.s; S.vol = dbToGain(clamp(r.volume, -36, 0)); S.larg = clamp(r.largeur, 0, 100) / 100; S.ecart = clamp(r.ecart, 5, 60); S.des = clamp(r.desaccord, 0, 40); S.varia = clamp(r.variation, 0, 100) / 100; S.on = r.on ? 1 : 0; }
  lire(d) {   // lecture interpolee (Hermite) d echantillons en arriere
    const N = this.N, p = this.w - d, i = Math.floor(p), f = p - i, b = this.buf, m = N - 1;
    const y0 = b[(i - 1) & m], y1 = b[i & m], y2 = b[(i + 1) & m], y3 = b[(i + 2) & m];
    const c1 = 0.5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2 * y2 - 0.5 * y3, c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
  }
  bloc(ins, outs, n) {
    const r = this.r, S = this.s, a = this.aS, fs = this.fs, W = this.W, aOn = alphaFor(0.01, fs);
    const L = ins[0], R = ins[1] || ins[0];
    const tv = dbToGain(clamp(r.volume, -36, 0)), tl = clamp(r.largeur, 0, 100) / 100, te = clamp(r.ecart, 5, 60), td = clamp(r.desaccord, 0, 40), tva = clamp(r.variation, 0, 100) / 100, ton = r.on ? 1 : 0;
    for (let i = 0; i < n; i++) {
      S.vol += a * (tv - S.vol); S.larg += a * (tl - S.larg); S.ecart += a * (te - S.ecart); S.des += a * (td - S.des); S.varia += a * (tva - S.varia); S.on += aOn * (ton - S.on);
      const x0 = L[i], x1 = R[i], mono = 0.5 * (x0 + x1);
      this.buf[this.w & (this.N - 1)] = this.hp.run(mono, 0); this.w++;
      let dl = 0, dr = 0;
      for (let v = 0; v < 2; v++) {
        const T = this.t[v];
        if (--T.k <= 0) { T.k = this.pas; T.cA = T.rnd(); T.cB = T.rnd(); }   // nouvelle cible de derive tous les 250 ms
        T.drA += this.aDer * (T.cA - T.drA); T.drB += this.aDer * (T.cB - T.drB);
        // desaccord : la tete glisse de (1 - rapport) echantillon par echantillon ; deux tetes croisees en sin²
        const cents = T.signe * S.des * (1 + 0.35 * S.varia * T.drB), rap = Math.pow(2, cents / 1200);
        T.ph += (1 - rap) / W; T.ph -= Math.floor(T.ph);
        const base = (S.ecart * (v ? 1.27 : 1) + 4 * S.varia * T.drA) * 0.001 * fs;   // les deux copies ne tombent pas ensemble
        const p1 = T.ph, p2 = (T.ph + 0.5) % 1, w1 = Math.sin(Math.PI * p1) ** 2, w2 = 1 - w1;
        const y = w1 * this.lire(base + p1 * W) + w2 * this.lire(base + p2 * W);
        const g = 1 + 0.12 * S.varia * T.drB;   // +-1 dB de niveau, lent
        if (v === 0) dl = y * g; else dr = y * g;
      }
      // placement : largeur 0 = deux copies au centre, 100 = a fond a gauche / a droite (loi a puissance constante)
      const p = S.larg, gC = Math.cos(0.25 * Math.PI * (1 - p)), gX = Math.sin(0.25 * Math.PI * (1 - p));
      const v = S.vol * S.on * 0.7071;
      let o0 = x0 + v * (gC * dl + gX * dr), o1 = x1 + v * (gC * dr + gX * dl);
      if (!Number.isFinite(o0)) o0 = 0; if (!Number.isFinite(o1)) o1 = 0;
      outs[0][i] = o0; if (outs[1]) outs[1][i] = o1;
      this.mesV[0] = Math.max(this.mesV[0], Math.abs(dl * v)); this.mesV[1] = Math.max(this.mesV[1], Math.abs(dr * v));
      if (++this.dec >= 4) { this.dec = 0; if (this.nl < 256) { this.lisa[this.nl++] = o0; this.lisa[this.nl++] = o1; } }
    }
    for (const T of this.t) if (!Number.isFinite(T.ph)) T.ph = 0;
  }
  mesures() { const m = { lisa: Array.from(this.lisa.subarray(0, this.nl)), voix: this.mesV.slice(), derive: this.t.map((T) => [T.drA, T.drB]) }; this.nl = 0; this.mesV[0] = this.mesV[1] = 0; return m; }
}

const api = { Comp, Multibande, Doubleur, COMP0, MB0, DB0, TYPES, mbStaticGainDb, bandeGainDb, BANDE_MB, MBMAX };
if (typeof registerProcessor === 'function') {
  const fabrique = (Classe) => class extends AudioWorkletProcessor {
    constructor(options) {
      super(); this.m = new Classe(sampleRate); this.compte = 0; this.vide = new Float32Array(128);
      if (options && options.processorOptions) { this.m.regler(options.processorOptions); if (this.m.appliquer) this.m.appliquer(true); }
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
  };
  registerProcessor('drozvox-comp', fabrique(Comp));
  registerProcessor('drozvox-multibande', fabrique(Multibande));
  registerProcessor('drozvox-doubleur', fabrique(Doubleur));
} else if (typeof module !== 'undefined' && module.exports) module.exports = api;
else if (typeof window !== 'undefined') window.DrozVoxDyn = api;
})();
