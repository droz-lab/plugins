// Droz Derive : moteur du son du prototype.
// Le meme fichier tourne dans le navigateur (AudioWorklet) et dans node (rendus WAV : rendu.js).
// Il est ecrit comme le futur code C++ : une classe par effet, prepare/reset/process, aucune
// allocation dans process(), aleatoire seme. Le passage au plugin JUCE est une traduction.
// Sources reprises : IDGems Stretch (StretchEngine.h), IDGems Gate/Stutter/PitchShift/Formant/RingMod,
// CCB Crush (CrushProcessor.cpp), lissage spectral facon PixelSort (Smear).
(function (G) {
'use strict';

const PI = Math.PI, TAU = 2 * Math.PI;
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const smooth01 = (t) => { t = clamp(t, 0, 1); return t * t * (3 - 2 * t); };
const dbToGain = (db) => Math.pow(10, db / 20);
const nextPow2 = (n) => { let p = 1; while (p < n) p <<= 1; return p; };

// ---------------------------------------------------------------------------------------------
// Briques communes
class Rng {
  constructor(seed) { this.seed(seed); }
  seed(v) { this.s = (v >>> 0) || 0x9E3779B9; }
  next() { let s = this.s; s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; this.s = s; return s; }
  uni() { return (this.next() >>> 8) / 16777216; }
  bi() { return this.uni() * 2 - 1; }
}

function hash01(x) {
  x >>>= 0;
  x ^= x >>> 16; x = Math.imul(x, 0x7feb352d) >>> 0;
  x ^= x >>> 15; x = Math.imul(x, 0x846ca68b) >>> 0;
  x ^= x >>> 16;
  return (x >>> 8) / 16777216;
}

/** Tampon circulaire stereo, indexe par le temps absolu (echantillons). */
class Ring {
  constructor(minSize) { this.size = nextPow2(minSize); this.mask = this.size - 1; this.d = [new Float32Array(this.size), new Float32Array(this.size)]; }
  clear() { this.d[0].fill(0); this.d[1].fill(0); }
  write(t, l, r) { const i = t & this.mask; this.d[0][i] = l; this.d[1][i] = r; }
  at(c, t) { return this.d[c][t & this.mask]; }
  /** Lecture interpolee (Hermite) a une position absolue fractionnaire. */
  read(c, pos) {
    const i = Math.floor(pos), f = pos - i, d = this.d[c], m = this.mask;
    const xm1 = d[(i - 1) & m], x0 = d[i & m], x1 = d[(i + 1) & m], x2 = d[(i + 2) & m];
    const c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
  }
}

/** Filtre a variables d'etat (TPT, Cytomic) : stable meme module vite. Sorties dans lp/bp/hp. */
class Svf {
  constructor() { this.reset(); }
  reset() { this.ic1 = 0; this.ic2 = 0; this.lp = 0; this.bp = 0; this.hp = 0; }
  tick(x, g, k) {
    const a1 = 1 / (1 + g * (g + k)), v3 = x - this.ic2;
    const v1 = a1 * this.ic1 + g * a1 * v3, v2 = this.ic2 + g * v1;
    this.ic1 = 2 * v1 - this.ic1; this.ic2 = 2 * v2 - this.ic2;
    this.lp = v2; this.bp = v1; this.hp = x - k * v1 - v2;
    return v2;
  }
}

/** FFT radix 2 en place (re, im). */
class FFT {
  constructor(n) {
    this.n = n; this.cos = new Float64Array(n / 2); this.sin = new Float64Array(n / 2); this.rev = new Uint32Array(n);
    for (let i = 0; i < n / 2; i++) { this.cos[i] = Math.cos(TAU * i / n); this.sin[i] = -Math.sin(TAU * i / n); }
    const bits = Math.log2(n);
    for (let i = 0; i < n; i++) { let r = 0; for (let b = 0; b < bits; b++) r |= ((i >> b) & 1) << (bits - 1 - b); this.rev[i] = r; }
  }
  transform(re, im) {
    const n = this.n, rev = this.rev;
    for (let i = 0; i < n; i++) { const j = rev[i]; if (j > i) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (let size = 2; size <= n; size <<= 1) {
      const half = size >> 1, step = n / size;
      for (let i = 0; i < n; i += size) {
        for (let j = 0, k = 0; j < half; j++, k += step) {
          const a = i + j, b = a + half;
          const tr = re[b] * this.cos[k] - im[b] * this.sin[k], ti = re[b] * this.sin[k] + im[b] * this.cos[k];
          re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
        }
      }
    }
  }
}

// ---------------------------------------------------------------------------------------------
// La carte : 8 zones autour d'un centre propre. Angle = quel effet, distance au centre = combien.
const ZONES = [
  { id: 'stretch', nom: 'Stretch', angle: 90 },
  { id: 'smear', nom: 'Smear', angle: 45 },
  { id: 'formant', nom: 'Formant', angle: 0 },
  { id: 'pitch', nom: 'Pitch / Ring', angle: -45 },
  { id: 'crush', nom: 'Crush', angle: -90 },
  { id: 'disto', nom: 'Filtre + Disto', angle: -135 },
  { id: 'gate', nom: 'Gate', angle: 180 },
  { id: 'stutter', nom: 'Stutter', angle: 135 },
];
const Z = {}; ZONES.forEach((z, i) => { Z[z.id] = i; });
// Le centre est propre. La distance au centre fait entrer l'effet (dosage), puis le pousse vers l'extreme
// (profondeur). L'angle a l'interieur d'une zone balaie son second reglage. Tout le son est dans le pad.
const CENTRE_PROPRE = 0.06, ENTREE = 0.20, PROF_DEBUT = 0.10, PROF_FIN = 0.50, LARGEUR = PI / 4, MELANGE = 0.6;

/** Pour le point (x, y) (0..1, y vers le haut) : dosage k, balayage u (-1..1, sens horaire)
    de chaque zone, et profondeur b (0..1) commune. */
function carte(x, y, k, u) {
  const dx = x - 0.5, dy = y - 0.5, r = Math.sqrt(dx * dx + dy * dy);
  const dose = smooth01((r - CENTRE_PROPRE) / (ENTREE - CENTRE_PROPRE));
  const th = Math.atan2(dy, dx);
  for (let i = 0; i < ZONES.length; i++) {
    let d = th - ZONES[i].angle * PI / 180;
    d = Math.atan2(Math.sin(d), Math.cos(d));
    const a = Math.max(0, 1 - Math.abs(d) / LARGEUR);
    k[i] = a > 0 ? Math.pow(a, MELANGE) * dose : 0;
    if (u) u[i] = clamp(-d / LARGEUR, -1, 1);
  }
  return clamp((r - PROF_DEBUT) / (PROF_FIN - PROF_DEBUT), 0, 1);
}
/** Ancien nom, garde pour l'affichage : les dosages seuls. */
function poids(x, y, out) { carte(x, y, out, null); return out; }

const lin = (a, b, t) => a + (b - a) * t;
const expo = (a, b, t) => a * Math.pow(b / a, t);
const u01 = (u) => (u + 1) * 0.5;
const cran = (liste, t) => liste[Math.min(liste.length - 1, Math.floor(clamp(t, 0, 1) * liste.length))];

const DIV_NOMS = { 4: '1/1', 2: '1/2', 1: '1/4', 0.5: '1/8', 0.25: '1/16', 0.125: '1/32', 0.0625: '1/64' };
const MOTIFS = ['Hasard', '7 sur 16', 'Regulier', '5 sur 8', '3 sur 8'];
const MOTIF_CODE = [4, 3, 0, 2, 1];

/** Ce que fait chaque zone selon u (balayage dans la zone) et b (profondeur). Valeurs en clair,
    plus un texte court pour l'affichage. Ce seront les reglages internes du plugin. */
const REGLAGES = {
  stretch: (u, b) => ({ grain: expo(6, 300, u01(u)), rate: cran([1, 0.5, 0.25, 0.125], b) }),
  smear: (u, b) => ({ longueur: lin(0.6, 0.995, Math.sqrt(b)), diffusion: u01(u) }),
  formant: (u, b) => ({ decalage: 12 * u, mouvement: lin(0, 8, b * b) }),
  pitch: (u, b) => ({ demitons: 24 * u, ring: expo(30, 1500, b), anneau: b }),
  crush: (u, b) => ({ bits: lin(10, 1.5, b), rate: expo(12000, 500, u01(u)) }),
  disto: (u, b) => ({ coupure: expo(150, 6000, u01(u)), drive: lin(6, 36, b), reso: b }),
  gate: (u, b) => ({ division: cran([0.5, 0.25, 1 / 6, 0.125], b), motif: MOTIF_CODE[Math.round((u + 1) * 2)] }),
  stutter: (u, b) => ({ tranche: cran([0.5, 0.25, 0.125, 0.0625], b), hauteur: 1.5 * u }),
};
const hz = (v) => (v >= 1000 ? (v / 1000).toFixed(1) + ' kHz' : Math.round(v) + ' Hz');
const sg = (v, unite) => (v > 0 ? '+' : '') + v.toFixed(1) + unite;
const DECRIRE = {
  stretch: (s) => `${DIV_NOMS[s.rate]}, grain ${hz(s.grain)}`,
  smear: (s) => `${Math.round(s.longueur * 100)} %, diffusion ${Math.round(s.diffusion * 100)} %`,
  formant: (s) => `${sg(s.decalage, ' dt')}, ${s.mouvement.toFixed(1)} Hz`,
  pitch: (s) => `${sg(s.demitons, ' dt')}, ring ${hz(s.ring)}`,
  crush: (s) => `${s.bits.toFixed(1)} bits, ${hz(s.rate)}`,
  disto: (s) => `${hz(s.coupure)}, ${sg(s.drive, ' dB')}`,
  gate: (s) => `${s.division === 1 / 6 ? '1/16T' : DIV_NOMS[s.division]}, ${MOTIFS[MOTIF_CODE.indexOf(s.motif)]}`,
  stutter: (s) => `${DIV_NOMS[s.tranche]}, ${sg(s.hauteur, ' dt')} par repet.`,
};

// Identifiants : ce seront ceux du plugin, stables a vie apres une sortie.
const PARAMS = [
  { id: 'x', nom: 'X', min: 0, max: 1, def: 0.5, unite: '', aide: 'Position horizontale sur le pad' },
  { id: 'y', nom: 'Y', min: 0, max: 1, def: 0.5, unite: '', aide: 'Position verticale sur le pad' },
  { id: 'maintien', nom: 'Maintien', choix: ['Eteint', 'Allume'], def: 1, aide: 'Allume : le point reste ou on le lache. Eteint : il revient au centre (son propre)' },
  { id: 'retour', nom: 'Retour', min: 20, max: 2000, def: 250, unite: 'ms', log: true, aide: 'Temps du retour au centre quand Maintien est eteint' },
  { id: 'mix', nom: 'Mix', min: 0, max: 1, def: 1, unite: '%', aide: 'Son d origine contre son traite' },
  { id: 'sortie', nom: 'Sortie', min: -24, max: 12, def: 0, unite: 'dB', aide: 'Niveau de sortie' },
];

// ---------------------------------------------------------------------------------------------
// Effets. Chacun recoit le bloc (L, R), n, la position en noires au debut du bloc, les echantillons
// par noire, et son dosage k echantillon par echantillon (0 = neutre, 1 = plein).

/** Stretch : port direct de IDGems Stretch (StretchEngine.h), sans ses filtres. */
class Stretch {
  constructor(sr) {
    this.sr = sr;
    this.buf = new Ring(Math.ceil(sr * 2.5) + 1024);
    this.maxXf = Math.max(8, sr * 0.003);
    this.maxG = sr / 1;
    const cap = Math.ceil(this.maxG + this.maxXf + 64);
    const mk = () => ({ d: [new Float32Array(cap), new Float32Array(cap)], base: 0, filled: 0, needed: 0, end: 0, p: 0, xf: 1 });
    this.cur = mk(); this.old = mk();
    this.reset();
  }
  reset() {
    this.buf.clear(); this.t = 0; this.lastStep = null; this.looping = false; this.oldActive = false;
    this.gSm = -1; this.fadePos = 0; this.xf = 64; this.loopStart = 0;
  }
  at(lp, c, abs) { const i = clamp(abs - lp.base, 0, Math.max(0, lp.filled - 1)); return lp.d[c][i]; }
  readLoop(lp, c, pos) {
    const i = Math.floor(pos), f = pos - i;
    const xm1 = this.at(lp, c, i - 1), x0 = this.at(lp, c, i), x1 = this.at(lp, c, i + 1), x2 = this.at(lp, c, i + 2);
    const c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
  }
  startLoop(lp, end, fade) {
    lp.end = end; lp.p = 0; lp.xf = fade;
    lp.base = Math.floor(end - this.maxG) - 4;
    lp.needed = Math.min(lp.d[0].length, Math.ceil(this.maxG + this.maxXf) + 12);
    lp.filled = 0;
    while (lp.filled < lp.needed && lp.base + lp.filled <= this.t) {
      const abs = lp.base + lp.filled;
      lp.d[0][lp.filled] = this.buf.at(0, abs); lp.d[1][lp.filled] = this.buf.at(1, abs);
      ++lp.filled;
    }
  }
  feed(lp) {
    if (!this.looping || lp.filled >= lp.needed || lp.base + lp.filled !== this.t) return;
    lp.d[0][lp.filled] = this.buf.at(0, this.t); lp.d[1][lp.filled] = this.buf.at(1, this.t);
    ++lp.filled;
  }
  loopSample(lp, Gl, o) {
    const inLoop = lp.p * Gl, pos = lp.end - Gl + inLoop;
    let l = this.readLoop(lp, 0, pos), r = this.readLoop(lp, 1, pos);
    const fade = Math.min(lp.xf, Gl * 0.25);
    if (inLoop < fade) {
      const w = 0.5 - 0.5 * Math.cos(PI * (inLoop / fade));
      const al = this.readLoop(lp, 0, pos + Gl), ar = this.readLoop(lp, 1, pos + Gl);
      l = al + (l - al) * w; r = ar + (r - ar) * w;
    }
    o[0] = l; o[1] = r;
  }
  advance(lp, Gl) { lp.p += 1 / Gl; if (lp.p >= 1) lp.p -= Math.floor(lp.p); }

  process(L, R, n, beatPos, spb, k, rateBeats, grainHz) {
    const sr = this.sr, rate = Math.max(1 / 64, rateBeats);
    const gTarget = clamp(sr / Math.max(1, grainHz), 16, this.maxG);
    if (this.gSm <= 0) this.gSm = gTarget;
    const gCoef = 1 - Math.exp(-1 / (0.010 * sr)), logT = Math.log(gTarget);
    const o = this._o || (this._o = new Float64Array(2));
    for (let i = 0; i < n; i++) {
      const inL = L[i], inR = R[i];
      this.buf.write(this.t, inL, inR);
      const gV = Math.exp(Math.log(this.gSm) + gCoef * (logT - Math.log(this.gSm)));
      this.gSm += clamp(gV - this.gSm, -2, 2);
      const Gl = this.gSm;
      const step = Math.floor((beatPos + i / spb) / rate);
      if (step !== this.lastStep) {
        this.lastStep = step;
        const capture = Math.min(Gl, rate * spb * 0.5);
        this.xf = Math.max(1, Math.min(this.maxXf, capture * 0.5, Gl * 0.25));
        if (this.looping) { const tmp = this.cur; this.cur = this.old; this.old = tmp; this.oldActive = true; }
        this.looping = false; this.fadePos = 0;
        this.loopStart = this.t + Math.round(capture);
      }
      if (!this.looping && this.t >= this.loopStart && this.lastStep !== null) {
        this.looping = true; this.oldActive = false; this.startLoop(this.cur, this.t, this.xf);
      }
      this.feed(this.cur);
      let l, r;
      if (this.looping) {
        this.loopSample(this.cur, Gl, o); l = o[0]; r = o[1]; this.advance(this.cur, Gl);
      } else {
        l = inL; r = inR;
        if (this.oldActive) {
          this.fadePos += 1;
          const a = Math.min(1, this.fadePos / this.xf);
          const gIn = Math.sin(0.5 * PI * a), gOld = Math.cos(0.5 * PI * a);
          this.loopSample(this.old, Gl, o); this.advance(this.old, Gl);
          l = inL * gIn + o[0] * gOld; r = inR * gIn + o[1] * gOld;
          if (a >= 1) this.oldActive = false;
        }
      }
      const w = k[i];
      L[i] = inL + (l - inL) * w; R[i] = inR + (r - inR) * w;
      ++this.t;
    }
  }
}

/** Stutter : port de IDGems Stutter (capture une tranche et la repete), relance calee au tempo. */
class Stutter {
  constructor(sr) { this.sr = sr; this.buf = new Ring(Math.ceil(sr * 6)); this.reset(); }
  reset() { this.buf.clear(); this.t = 0; this.since = 0; this.trigPos = 0; this.lastIdx = null; this.need = true; }
  process(L, R, n, beatPos, spb, k, divBeats, relanceBeats, hauteur) {
    const slice = clamp(divBeats * spb, 32, this.buf.size * 0.4);
    const fade = Math.min(96 * (this.sr / 48000), slice * 0.25);
    for (let i = 0; i < n; i++) {
      const idx = Math.floor((beatPos + i / spb) / relanceBeats);
      if (idx !== this.lastIdx) { this.lastIdx = idx; this.need = true; }
      const inL = L[i], inR = R[i];
      this.buf.write(this.t, inL, inR);
      if (this.need) { this.need = false; this.since = 0; this.trigPos = this.t; }
      let l = inL, r = inR;
      if (this.since >= slice) {
        const rep = Math.floor(this.since / slice), local = this.since % slice;
        const ratio = Math.pow(2, hauteur * rep / 12), lu = (local * ratio) % slice;
        const env = Math.max(0, Math.min(1, local / fade, (slice - local) / fade));
        l = env * this.buf.read(0, this.trigPos + lu);
        r = env * this.buf.read(1, this.trigPos + lu);
      }
      if (this.since < (1 << 30)) ++this.since;
      const w = k[i];
      L[i] = inL + (l - inL) * w; R[i] = inR + (r - inR) * w;
      ++this.t;
    }
  }
}

/** Pitch / Ring : transposition granulaire a 2 tetes (IDGems PitchShift, mode sans latence)
    puis modulation en anneau (IDGems RingMod) qui arrive dans la seconde moitie de la zone. */
class PitchRing {
  constructor(sr) { this.sr = sr; this.buf = new Ring(Math.ceil(sr)); this.reset(); }
  reset() { this.buf.clear(); this.t = 0; this.gph = 0; this.rph = 0; }
  process(L, R, n, k, semis, ringHz, anneau) {
    const win = 0.045 * this.sr, rinc = ringHz / this.sr;
    for (let i = 0; i < n; i++) {
      const w = k[i];
      const inL = L[i], inR = R[i];
      this.buf.write(this.t, inL, inR);
      const ratio = Math.pow(2, w * semis / 12), inc = (1 - ratio) / win;
      let ph2 = this.gph + 0.5; ph2 -= Math.floor(ph2);
      const wa = Math.sin(PI * this.gph), wb = Math.sin(PI * ph2);
      const da = 2 + this.gph * win, db = 2 + ph2 * win;
      let l = this.buf.read(0, this.t - da) * wa * wa + this.buf.read(0, this.t - db) * wb * wb;
      let r = this.buf.read(1, this.t - da) * wa * wa + this.buf.read(1, this.t - db) * wb * wb;
      this.gph += inc; this.gph -= Math.floor(this.gph);
      // anneau : sinus, dose par la profondeur (pres du centre la hauteur, au bord le metal)
      const m = Math.sin(TAU * this.rph), kr = w * anneau;
      this.rph += rinc; if (this.rph >= 1) this.rph -= 1;
      l += (l * m - l) * kr; r += (r * m - r) * kr;
      // pres du neutre on garde le son direct (les deux tetes font un leger peigne)
      const wet = smooth01(w / 0.3);
      L[i] = inL + (l - inL) * wet; R[i] = inR + (r - inR) * wet;
      ++this.t;
    }
  }
}

/** Spectral : un seul passage FFT pour Smear (le son bave dans le temps) et Formant (les voyelles
    bougent, pas la note). Neutre exact quand les deux dosages sont nuls. Latence : N echantillons. */
class Spectral {
  constructor(sr) {
    this.sr = sr; this.N = 1024; this.hop = 256; this.bins = this.N / 2 + 1;
    const N = this.N;
    this.fft = new FFT(N);
    this.win = new Float32Array(N);
    for (let j = 0; j < N; j++) this.win[j] = Math.sqrt(0.5 - 0.5 * Math.cos(TAU * j / N));
    this.scale = this.hop / (N * 0.5) / N; // somme des fenetres (hann) = N/(2 hop), et 1/N de l'IFFT
    this.inp = [new Float32Array(N), new Float32Array(N)];
    this.ola = [new Float32Array(N), new Float32Array(N)];
    this.re = new Float64Array(N); this.im = new Float64Array(N);
    this.mag = new Float64Array(this.bins); this.phs = new Float64Array(this.bins);
    this.logm = new Float64Array(this.bins); this.env = new Float64Array(this.bins);
    this.prev = [new Float64Array(this.bins), new Float64Array(this.bins)];
    this.rng = new Rng(0x5EA2);
    this.reset();
  }
  get latency() { return this.N; }
  reset() {
    for (let c = 0; c < 2; c++) { this.inp[c].fill(0); this.ola[c].fill(0); this.prev[c].fill(0); }
    this.wp = 0; this.rp = 0; this.count = 0; this.lfo = 0; this.rng.seed(0x5EA2);
  }
  process(L, R, n, kSmear, kForm, longueur, diffusion, decalage, mouvement) {
    const N = this.N;
    for (let i = 0; i < n; i++) {
      this.inp[0][this.wp] = L[i]; this.inp[1][this.wp] = R[i];
      this.wp = (this.wp + 1) % N;
      L[i] = this.ola[0][this.rp]; R[i] = this.ola[1][this.rp];
      this.ola[0][this.rp] = 0; this.ola[1][this.rp] = 0;
      this.rp = (this.rp + 1) % N;
      if (++this.count === this.hop) {
        this.count = 0;
        this.lfo += TAU * mouvement * this.hop / this.sr; if (this.lfo > TAU) this.lfo -= TAU;
        const ks = kSmear[i], kf = kForm[i];
        const semis = kf * (decalage + (mouvement > 0 ? 5 * Math.sin(this.lfo) : 0));
        const s = ks * longueur, diff = ks * diffusion;
        for (let c = 0; c < 2; c++) this.frame(c, s, diff, Math.pow(2, semis / 12));
      }
    }
  }
  frame(c, s, diff, ratio) {
    const N = this.N, bins = this.bins, re = this.re, im = this.im, inp = this.inp[c], w = this.win;
    for (let j = 0; j < N; j++) { re[j] = inp[(this.wp + j) % N] * w[j]; im[j] = 0; }
    this.fft.transform(re, im);
    const neutre = s === 0 && ratio === 1;
    if (!neutre) {
      const mag = this.mag, phs = this.phs, prev = this.prev[c];
      for (let b = 0; b < bins; b++) { mag[b] = Math.hypot(re[b], im[b]); phs[b] = Math.atan2(im[b], re[b]); }
      if (ratio !== 1) {
        // Formant (IDGems Formant.h) : enveloppe = moyenne glissante du log-magnitude, etiree
        const logm = this.logm, env = this.env, ww = 8;
        for (let b = 0; b < bins; b++) logm[b] = Math.log(mag[b] + 1e-9);
        let acc = 0, cnt = 0;
        for (let b = 0; b < Math.min(ww, bins); b++) { acc += logm[b]; ++cnt; }
        for (let b = 0; b < bins; b++) {
          const add = b + ww, rem = b - ww - 1;
          if (add < bins) { acc += logm[add]; ++cnt; }
          if (rem >= 0) { acc -= logm[rem]; --cnt; }
          env[b] = acc / Math.max(1, cnt);
        }
        for (let b = 1; b < bins; b++) {
          const src = b / ratio, i0 = clamp(Math.floor(src), 0, bins - 2), f = clamp(src - i0, 0, 1);
          const e = env[i0] + (env[i0 + 1] - env[i0]) * f;
          mag[b] *= Math.exp(clamp(e - env[b], -12, 6));
        }
      }
      for (let b = 0; b < bins; b++) {
        const m = mag[b] * (1 - s) + prev[b] * s;
        prev[b] = m;
        const p = phs[b] + (diff > 0 ? diff * PI * this.rng.bi() : 0);
        re[b] = m * Math.cos(p); im[b] = m * Math.sin(p);
      }
      for (let b = 1; b < bins - 1; b++) { re[N - b] = re[b]; im[N - b] = -im[b]; }
      im[0] = 0; im[bins - 1] = 0;
    } else {
      // garder la memoire du Smear a jour pour une entree en douceur
      const prev = this.prev[c];
      for (let b = 0; b < bins; b++) prev[b] = Math.hypot(re[b], im[b]);
    }
    // IFFT par echange re/im
    this.fft.transform(im, re);
    const ola = this.ola[c], sc = this.scale;
    for (let j = 0; j < N; j++) ola[(this.rp + j) % N] += re[j] * w[j] * sc;
  }
}

/** Filtre + Disto : saturation asymetrique puis passe-bas resonant qui se ferme avec k. */
class Disto {
  constructor(sr) { this.sr = sr; this.f = [new Svf(), new Svf()]; this.reset(); }
  reset() { this.f[0].reset(); this.f[1].reset(); }
  process(L, R, n, k, coupure, driveDb, reso) {
    const sr = this.sr, fmax = Math.min(20000, sr * 0.45);
    for (let i = 0; i < n; i++) {
      const w = k[i];
      const fc = Math.exp(Math.log(fmax) + (Math.log(Math.min(coupure, fmax)) - Math.log(fmax)) * w);
      const g = Math.tan(PI * fc / sr), kk = 1 / (0.7071 + 4.5 * w * reso);
      const gain = dbToGain(w * driveDb), bias = 0.25 * w, comp = 1 / Math.sqrt(gain);
      const off = Math.tanh(bias);
      for (let c = 0; c < 2; c++) {
        const x = c === 0 ? L[i] : R[i];
        const y = (Math.tanh(x * gain + bias) - off) * comp;
        const z = this.f[c].tick(y, g, kk);
        const wet = Math.min(1, w * 4);
        const v = x + (z - x) * wet;
        if (c === 0) L[i] = v; else R[i] = v;
      }
    }
  }
}

/** Crush : le coeur de CCB Crush (CrushProcessor.cpp) : anti-repliement dose, echantillonneur-bloqueur
    a horloge fractionnaire, quantification "mid-rise", reconstruction. k va de 16 bits / frequence de
    l'hote vers les reglages de la zone. */
class Crush {
  constructor(sr) { this.sr = sr; this.ch = [0, 1].map(() => ({ aa: [new Svf(), new Svf()], rec: [new Svf(), new Svf()], phase: 1, held: 0 })); this.reset(); }
  reset() { for (const c of this.ch) { c.aa.forEach((f) => f.reset()); c.rec.forEach((f) => f.reset()); c.phase = 1; c.held = 0; } }
  static quantize(x, bits) {
    if (Math.abs(x) < 1e-7) return 0;
    const H = 0.5 * Math.pow(2, clamp(bits, 1, 24)), kmax = Math.max(0, Math.floor(H - 0.5));
    const q = clamp(Math.floor(x * H), -kmax - 1, kmax);
    return (q + 0.5) / H;
  }
  process(L, R, n, k, bitsZone, rateZone) {
    const fs = this.sr, alias = 0.5, aliasCube = alias * alias * alias, nyq = 0.46 * fs;
    const k1 = 1 / 0.5412, k2 = 1 / 1.3066;
    for (let i = 0; i < n; i++) {
      const w = k[i];
      const bits = 16 + (bitsZone - 16) * w;
      const rate = Math.exp(Math.log(fs) + (Math.log(Math.min(rateZone, fs)) - Math.log(fs)) * w);
      const rateFade = clamp((fs - rate) / (0.1 * fs), 0, 1);
      const fc = Math.min(nyq, 0.45 * rate * Math.pow(2, 3 * alias));
      const gc = Math.tan(PI * fc / fs), wAA = (1 - aliasCube) * rateFade, inc = Math.min(1, rate / fs);
      const wet = Math.min(1, w * 4);
      for (let c = 0; c < 2; c++) {
        const s = this.ch[c], x = c === 0 ? L[i] : R[i];
        const aa = s.aa[1].tick(s.aa[0].tick(x, gc, k1), gc, k2);
        const xa = x + wAA * (aa - x);
        s.phase += inc;
        if (s.phase >= 1) { s.phase -= 1; s.held = Crush.quantize(xa, bits); }
        const rec = s.rec[1].tick(s.rec[0].tick(s.held, gc, k1), gc, k2);
        const y = s.held + wAA * (rec - s.held);
        const v = x + (y - x) * wet;
        if (c === 0) L[i] = v; else R[i] = v;
      }
    }
  }
}

/** Gate : port de IDGems Gate (trance gate, motifs euclidiens), profondeur = k. */
class Gate {
  constructor(sr) { this.sr = sr; this.reset(); }
  reset() { this.g = 1; }
  static stepOn(pattern, step) {
    const eu = (i, kk, nn) => ((((i % nn) + nn) % nn) * kk) % nn < kk;
    switch (pattern) {
      case 0: return true;
      case 1: return eu(step, 3, 8);
      case 2: return eu(step, 5, 8);
      case 3: return eu(step, 7, 16);
      default: return hash01(((((step % 16) + 16) % 16) * 2654435761 + 77) >>> 0) > 0.4;
    }
  }
  process(L, R, n, beatPos, spb, k, divBeats, motif) {
    const tau = (0.5 + 0.15 * 40) * 0.001 * this.sr, a = Math.exp(-1 / tau);
    for (let i = 0; i < n; i++) {
      const pos = (beatPos + i / spb) / divBeats, step = Math.floor(pos), frac = pos - step;
      const target = (Gate.stepOn(motif, step) && frac < 0.5) ? 1 : 0;
      this.g = target + (this.g - target) * a;
      const gain = 1 - k[i] * (1 - this.g);
      L[i] *= gain; R[i] *= gain;
    }
  }
}

// ---------------------------------------------------------------------------------------------
/** Le plugin entier : la chaine, la carte, le lissage, le niveau de securite. */
class DeriveEngine {
  constructor(sr) {
    this.sr = sr;
    this.p = {}; PARAMS.forEach((d) => { this.p[d.id] = d.def; });
    this.stutter = new Stutter(sr); this.stretch = new Stretch(sr); this.pitch = new PitchRing(sr);
    this.spectral = new Spectral(sr); this.disto = new Disto(sr); this.crush = new Crush(sr); this.gate = new Gate(sr);
    this.latency = this.spectral.latency;
    this.dry = new Ring(this.latency + 4096);
    this.SUB = 32;
    this.k = ZONES.map(() => new Float32Array(this.SUB));
    this.kPrev = new Float32Array(ZONES.length); this.kTarget = new Float32Array(ZONES.length);
    this.u = new Float32Array(ZONES.length); this.s = ZONES.map((z) => REGLAGES[z.id](0, 0));
    this.bl = new Float32Array(this.SUB); this.br = new Float32Array(this.SUB);
    this.bpm = 120;
    this.reset();
  }
  reset() {
    [this.stutter, this.stretch, this.pitch, this.spectral, this.disto, this.crush, this.gate].forEach((e) => e.reset());
    this.dry.clear(); this.t = 0; this.ppq = 0;
    this.xs = this.p.x; this.ys = this.p.y; this.kPrev.fill(0); this.mixS = this.p.mix; this.outS = dbToGain(this.p.sortie);
  }
  set(id, v) { if (id in this.p) this.p[id] = v; }
  setTempo(bpm) { this.bpm = clamp(bpm, 20, 999); }
  /** Dosages actuels (pour l'affichage). */
  dosages() { return this.kPrev; }
  /** Reglages actuels de chaque zone (pour l'affichage). */
  reglages() { return this.s; }

  process(inL, inR, outL, outR, n) {
    for (let s = 0; s < n; s += this.SUB) this.chunk(inL, inR, outL, outR, s, Math.min(this.SUB, n - s));
  }
  chunk(inL, inR, outL, outR, off, m) {
    const p = this.p, sr = this.sr, L = this.bl, R = this.br;
    const spb = sr * 60 / this.bpm;
    // lissage du point (~30 ms) puis rampe lineaire des dosages sur le sous-bloc
    const a = 1 - Math.exp(-m / (0.030 * sr));
    this.xs += (p.x - this.xs) * a; this.ys += (p.y - this.ys) * a;
    const b = carte(this.xs, this.ys, this.kTarget, this.u);
    for (let z = 0; z < ZONES.length; z++) this.s[z] = REGLAGES[ZONES[z].id](this.u[z], b);
    for (let z = 0; z < ZONES.length; z++) {
      const k0 = this.kPrev[z], k1 = this.kTarget[z], arr = this.k[z];
      for (let i = 0; i < m; i++) arr[i] = k0 + (k1 - k0) * (i + 1) / m;
      this.kPrev[z] = k1;
    }
    for (let i = 0; i < m; i++) {
      L[i] = inL[off + i]; R[i] = inR ? inR[off + i] : inL[off + i];
      this.dry.write(this.t + i, L[i], R[i]);
    }
    const K = this.k, beat = this.ppq;
    const S = this.s, st = S[Z.stutter], sx = S[Z.stretch], pi = S[Z.pitch], sm = S[Z.smear], fo = S[Z.formant];
    this.stutter.process(L, R, m, beat, spb, K[Z.stutter], st.tranche, 1, st.hauteur);
    this.stretch.process(L, R, m, beat, spb, K[Z.stretch], sx.rate, sx.grain);
    this.pitch.process(L, R, m, K[Z.pitch], pi.demitons, pi.ring, pi.anneau);
    this.spectral.process(L, R, m, K[Z.smear], K[Z.formant], sm.longueur, sm.diffusion, fo.decalage, fo.mouvement);
    // apres le spectral, tout est en retard de N : le tempo des effets suivants aussi
    const beatLate = beat - this.latency / spb;
    const di = S[Z.disto], cr = S[Z.crush], ga = S[Z.gate];
    this.disto.process(L, R, m, K[Z.disto], di.coupure, di.drive, di.reso);
    this.crush.process(L, R, m, K[Z.crush], cr.bits, cr.rate);
    this.gate.process(L, R, m, beatLate, spb, K[Z.gate], ga.division, ga.motif);
    // mix (son d'origine retarde de la latence), sortie, securite
    const am = 1 - Math.exp(-m / (0.020 * sr));
    const mix0 = this.mixS, out0 = this.outS;
    this.mixS += (p.mix - this.mixS) * am; this.outS += (dbToGain(p.sortie) - this.outS) * am;
    for (let i = 0; i < m; i++) {
      const f = (i + 1) / m, mix = mix0 + (this.mixS - mix0) * f, g = out0 + (this.outS - out0) * f;
      const dt = this.t + i - this.latency;
      const dl = this.dry.at(0, dt), dr = this.dry.at(1, dt);
      outL[off + i] = DeriveEngine.securite((dl + (L[i] - dl) * mix) * g);
      outR[off + i] = DeriveEngine.securite((dr + (R[i] - dr) * mix) * g);
    }
    this.t += m; this.ppq += m / spb;
  }
  /** Limiteur de securite : rien de non fini, plafond doux a 0 dBFS. */
  static securite(x) {
    if (!Number.isFinite(x)) return 0;
    const ax = Math.abs(x);
    if (ax <= 0.8) return x;
    return Math.sign(x) * (0.8 + 0.2 * Math.tanh((ax - 0.8) / 0.2));
  }
}

// ---------------------------------------------------------------------------------------------
/** Boucle de test synthetique (batterie, basse, accord), deterministe, 2 mesures. */
function boucleTest(sr, bpm, mesures) {
  mesures = mesures || 2;
  const spb = sr * 60 / bpm, len = Math.round(spb * 4 * mesures);
  const L = new Float32Array(len), R = new Float32Array(len), rng = new Rng(0xD207);
  const add = (start, buf, gl, gr) => { for (let i = 0; i < buf.length && start + i < len; i++) { L[start + i] += buf[i] * gl; R[start + i] += buf[i] * gr; } };
  const kick = new Float32Array(Math.round(sr * 0.35));
  for (let i = 0, ph = 0; i < kick.length; i++) { const t = i / sr; ph += TAU * (45 + 120 * Math.exp(-t * 30)) / sr; kick[i] = Math.sin(ph) * Math.exp(-t * 9) * 0.9; }
  const snare = new Float32Array(Math.round(sr * 0.25));
  for (let i = 0; i < snare.length; i++) { const t = i / sr; snare[i] = (rng.bi() * 0.6 * Math.exp(-t * 18) + Math.sin(TAU * 190 * t) * 0.4 * Math.exp(-t * 25)) * 0.7; }
  const hat = new Float32Array(Math.round(sr * 0.06)); let hp = 0, prev = 0;
  for (let i = 0; i < hat.length; i++) { const x = rng.bi(); hp = 0.6 * (hp + x - prev); prev = x; hat[i] = hp * Math.exp(-i / sr * 60) * 0.35; }
  for (let b = 0; b < 4 * mesures; b++) {
    const s = Math.round(b * spb);
    if (b % 4 === 0 || b % 4 === 2 || (b % 8 === 7)) add(s + (b % 8 === 7 ? Math.round(spb / 2) : 0), kick, 1, 1);
    if (b % 4 === 1 || b % 4 === 3) add(s, snare, 0.9, 1);
    for (let h = 0; h < 2; h++) add(s + Math.round(h * spb / 2), hat, h ? 0.6 : 1, h ? 1 : 0.7);
  }
  // basse (dent de scie filtree) et accord tenu, en la mineur
  const notes = [45, 45, 48, 43, 45, 45, 52, 50];
  const f = new Svf(); let ph = 0;
  for (let b = 0; b < 4 * mesures; b++) {
    const freq = 440 * Math.pow(2, (notes[b % notes.length] - 69) / 12), s0 = Math.round(b * spb), dur = Math.round(spb * 0.8);
    for (let i = 0; i < dur && s0 + i < len; i++) {
      ph += freq / sr; ph -= Math.floor(ph);
      const env = Math.min(1, i / 60) * Math.exp(-i / sr * 3);
      const v = f.tick(2 * ph - 1, Math.tan(PI * (300 + 1500 * Math.exp(-i / sr * 12)) / sr), 1 / 2) * env * 0.35;
      L[s0 + i] += v; R[s0 + i] += v;
    }
  }
  const accord = [57, 60, 64, 67];
  for (let i = 0; i < len; i++) {
    const t = i / sr; let v = 0;
    for (let j = 0; j < accord.length; j++) v += Math.sin(TAU * 440 * Math.pow(2, (accord[j] - 69) / 12) * t * (1 + 0.002 * j));
    const pos = (i % Math.round(spb * 4)) / sr;
    const env = 0.06 * (0.6 + 0.4 * Math.sin(TAU * 0.25 * t)) * Math.min(1, pos * 20);
    L[i] += v * env * 0.9; R[i] += v * env * 1.1;
  }
  let crete = 1e-9;
  for (let i = 0; i < len; i++) crete = Math.max(crete, Math.abs(L[i]), Math.abs(R[i]));
  for (let i = 0; i < len; i++) { L[i] *= 0.7 / crete; R[i] *= 0.7 / crete; }
  return { L, R };
}

const api = { DeriveEngine, Gate, ZONES, PARAMS, REGLAGES, DECRIRE, carte, poids, boucleTest };
G.Derive = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;

// AudioWorklet : uniquement quand ce fichier est charge par audioWorklet.addModule
if (typeof registerProcessor === 'function' && typeof AudioWorkletProcessor !== 'undefined') {
  class DeriveProcessor extends AudioWorkletProcessor {
    constructor() {
      super();
      this.e = new DeriveEngine(sampleRate);
      this.meter = 0;
      this.port.onmessage = (ev) => {
        const d = ev.data;
        if (d.type === 'set') this.e.set(d.id, d.value);
        else if (d.type === 'tempo') this.e.setTempo(d.bpm);
        else if (d.type === 'reset') this.e.reset();
      };
      this.silence = new Float32Array(128);
    }
    process(inputs, outputs) {
      const inp = inputs[0], out = outputs[0];
      const n = out[0].length;
      const l = inp && inp[0] ? inp[0] : this.silence, r = inp && inp[1] ? inp[1] : l;
      this.e.process(l, r, out[0], out[1] || out[0], n);
      this.meter += n;
      if (this.meter >= sampleRate / 30) { this.meter = 0; this.port.postMessage({ k: Array.from(this.e.dosages()), d: ZONES.map((z, i) => DECRIRE[z.id](this.e.reglages()[i])), ppq: this.e.ppq }); }
      return true;
    }
  }
  registerProcessor('derive', DeriveProcessor);
}
})(typeof globalThis !== 'undefined' ? globalThis : this);
