// Derive : moteur du son du prototype.
// Le meme fichier tourne dans le navigateur (AudioWorklet) et dans node (rendus WAV : rendu.js).
// Il est ecrit comme le futur code C++ : une classe par effet, prepare/reset/process, aucune
// allocation dans process(), aleatoire seme. Le passage au plugin JUCE est une traduction.
// Sources reprises : IDGems Stretch (StretchEngine.h), IDGems Gate et Stutter, CCB Crush (CrushProcessor.cpp).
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

// ---------------------------------------------------------------------------------------------
// La carte : 12 zones autour d'un centre propre. Certains effets sont la deux fois, regles autrement et places
// ailleurs : ils n'ont pas les memes voisins, donc pas les memes melanges.
// type = la classe d'effet ; teinte = indice dans les 8 couleurs de pistes de droz::ui (meme famille, meme teinte).
const ZONES = [
  { id: 'stretch', type: 'stretch', nom: 'Stretch', teinte: 0 },
  { id: 'gate', type: 'gate', nom: 'Gate', teinte: 6 },
  { id: 'filtre', type: 'filtre', nom: 'Filtre', teinte: 1 },
  { id: 'delai', type: 'delai', nom: 'Delai', teinte: 2 },
  { id: 'stutter', type: 'stutter', nom: 'Stutter', teinte: 7 },
  { id: 'crush', type: 'crush', nom: 'Crush', teinte: 4 },
  { id: 'gate3', type: 'gatelibre', nom: 'Gate 3', teinte: 6 },
  { id: 'stretch2', type: 'stretch', nom: 'Stretch 2', teinte: 0 },
  { id: 'disto', type: 'disto', nom: 'Disto', teinte: 3 },
  { id: 'gate2', type: 'gate', nom: 'Gate 2', teinte: 6 },
  { id: 'filtredisto', type: 'filtredisto', nom: 'Filtre + Disto', teinte: 5 },
  { id: 'stutter2', type: 'stutter', nom: 'Stutter 2', teinte: 7 },
];
ZONES.forEach((z, i) => { z.angle = 90 - i * 360 / ZONES.length; });
// Ordre de la chaine : repetitions d'abord, puis couleur du son, puis decoupe rythmique a la fin.
const ORDRE = ['stutter', 'stutter2', 'stretch', 'stretch2', 'disto', 'filtredisto', 'filtre', 'delai', 'crush', 'gate', 'gate2', 'gate3'];
const Z = {}; ZONES.forEach((z, i) => { Z[z.id] = i; });

// Le centre est propre. La distance au centre fait entrer l'effet (dosage), puis le pousse vers l'extreme
// (profondeur). L'angle a l'interieur d'une zone balaie son second reglage. Tout le son est dans le pad.
const CENTRE_PROPRE = 0.06, ENTREE = 0.20, PROF_DEBUT = 0.10, PROF_FIN = 0.50, LARGEUR = 2 * PI / ZONES.length, MELANGE = 0.6;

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
/** Les dosages seuls (affichage). */
function poids(x, y, out) { carte(x, y, out, null); return out; }

const lin = (a, b, t) => a + (b - a) * t;
const expo = (a, b, t) => a * Math.pow(b / a, t);
const u01 = (u) => (u + 1) * 0.5;
const cran = (liste, t) => liste[Math.min(liste.length - 1, Math.floor(clamp(t, 0, 1) * liste.length))];

const DIV_NOMS = { 4: '1/1', 2: '1/2', 1: '1/4', 0.5: '1/8', 0.25: '1/16', 0.125: '1/32', 0.0625: '1/64' };
const divNom = (d) => DIV_NOMS[d] || (Math.abs(d - 1 / 3) < 1e-9 ? '1/8T' : Math.abs(d - 1 / 6) < 1e-9 ? '1/16T' : d.toFixed(3));
const MOTIFS = ['Hasard', '7 sur 16', 'Regulier', '5 sur 8', '3 sur 8'];
const MOTIF_CODE = [4, 3, 0, 2, 1];
const FORMES = ['Douce', 'Asymetrique', 'Repli'];

/** Ce que fait chaque zone selon u (balayage dans la zone) et b (profondeur). Les doubles sont regles
    a l'envers ou autrement : on retrouve l'effet, mais pas au meme endroit ni avec le meme caractere. */
const REGLAGES = {
  // Stretch : en profondeur le gel accelere, en tournant le grain monte
  stretch: (u, b) => ({ rate: cran([1, 0.5, 0.25, 0.125], b), grain: expo(6, 300, u01(u)) }),
  // Stretch 2 : en profondeur le grain monte (de repetitions graves a un bourdon, sans aller au metal aigu),
  // en tournant le rythme change (triolets compris)
  stretch2: (u, b) => ({ rate: cran([0.5, 1 / 3, 0.25, 1 / 6, 0.125], u01(u)), grain: expo(8, 140, b) }),
  // Gate : en profondeur le hachage accelere, en tournant le motif change
  gate: (u, b) => ({ division: cran([0.5, 0.25, 1 / 6, 0.125], b), motif: MOTIF_CODE[Math.round((u + 1) * 2)], duree: 0.5 }),
  // Gate 2 : regulier ; en tournant la vitesse, en profondeur les coups deviennent courts et secs
  gate2: (u, b) => ({ division: cran([1, 0.5, 1 / 3, 0.25, 1 / 6], u01(u)), motif: 0, duree: lin(0.6, 0.1, b) }),
  // Gate 3 : libre (en Hz, pas au tempo). En tournant la vitesse, de 90 Hz (bourdonnement, presque une note) a 0,3 Hz ; elle y glisse
  // lentement (~0,4 s) : bouger le point fait des ralentissements et des accelerations organiques. En profondeur la
  // vitesse se met a deriver toute seule (+/- 1 octave) et les coups raccourcissent.
  gate3: (u, b) => ({ hz: expo(90, 0.3, u01(clamp(u * 1.5, -1, 1))), derive: b, duree: lin(0.6, 0.3, b) }),
  // Stutter : en profondeur la tranche raccourcit (le roulement accelere), en tournant chaque repetition monte ou descend
  stutter: (u, b) => ({ tranche: cran([0.5, 0.25, 0.125, 0.0625], b), hauteur: 1.5 * u, jeu: 1, chute: 0 }),
  // Stutter 2 : en tournant la tranche, en profondeur les repetitions se hachent et s'eteignent
  stutter2: (u, b) => ({ tranche: cran([1, 0.5, 1 / 3, 0.25, 1 / 6], u01(u)), hauteur: -1.5 * b, jeu: lin(1, 0.35, b), chute: lin(0, 0.45, b) }),
  // Filtre : en tournant passe-bas -> passe-bande -> passe-haut, en profondeur il se ferme et resonne
  filtre: (u, b) => ({ forme: u, ferme: b, reso: 0.15 + 0.5 * b * b }),
  // Disto : en profondeur le drive, en tournant le caractere : douce -> asymetrique -> repli (wavefolder)
  disto: (u, b) => ({ drive: lin(2, 26, b), caractere: u01(u) }),
  // Filtre + Disto : en tournant la coupure, en profondeur le drive et la resonance
  filtredisto: (u, b) => ({ coupure: expo(150, 6000, u01(u)), drive: lin(3, 22, b), reso: 0.6 * b * b }),
  // Delai : court, libre (pas cale au tempo). En tournant le temps, sur tout le coeur de la zone (pas seulement
  // ses bords, ou l'effet est faible) : 0,4 ms (resonance aigue) -> 60 ms (echo court) ; le temps glisse, donc la
  // note glisse. En profondeur le feedback : d'un flanger fige a une resonance ou des echos qui chantent.
  delai: (u, b) => ({ temps: expo(0.4, 60, u01(clamp(u * 1.8, -1, 1))), feedback: lin(0.3, 0.95, Math.sqrt(b)) }),
  // Crush : en profondeur les bits tombent, en tournant la frequence d'echantillonnage
  crush: (u, b) => ({ bits: lin(10, 1.5, b), rate: expo(12000, 500, u01(u)) }),
};
const hz = (v) => (v >= 1000 ? (v / 1000).toFixed(1) + ' kHz' : Math.round(v) + ' Hz');
const sg = (v, unite) => (v > 0 ? '+' : '') + v.toFixed(1) + unite;
const pc = (v) => Math.round(v * 100) + ' %';
const nomForme = (u) => (u < -0.33 ? 'passe-bas' : u > 0.33 ? 'passe-haut' : 'passe-bande');
const DECRIRE = {
  stretch: (s) => `${divNom(s.rate)}, grain ${hz(s.grain)}`,
  gate: (s) => `${divNom(s.division)}, ${MOTIFS[MOTIF_CODE.indexOf(s.motif)]}${s.motif === 0 ? ', ' + pc(s.duree) : ''}`,
  stutter: (s) => `${divNom(s.tranche)}, ${sg(s.hauteur, ' dt')}${s.jeu < 1 ? ', joue ' + pc(s.jeu) : ''}`,
  filtre: (s) => `${nomForme(s.forme)}, ferme ${pc(s.ferme)}`,
  disto: (s) => `${FORMES[Math.min(2, Math.floor(s.caractere * 3))]}, ${sg(s.drive, ' dB')}`,
  filtredisto: (s) => `${hz(s.coupure)}, ${sg(s.drive, ' dB')}`,
  crush: (s) => `${s.bits.toFixed(1)} bits, ${hz(s.rate)}`,
  gatelibre: (s) => `${s.hz < 10 ? s.hz.toFixed(1) : Math.round(s.hz)} Hz, derive ${pc(s.derive)}`,
  delai: (s) => `${s.temps < 10 ? s.temps.toFixed(1) : Math.round(s.temps)} ms${s.temps < 25 ? ' (' + hz(1000 / s.temps) + ')' : ''}, feedback ${pc(s.feedback)}`,
};
const decrire = (i, s) => DECRIRE[ZONES[i].type](s);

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
    this.sr = sr; this.memoire = true; // enregistre meme hors de sa zone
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

/** Stutter : d'apres IDGems Stutter (capture une tranche et la repete), relance calee au tempo. Sans clic :
    - les reglages (tranche, hauteur, jeu, chute) sont figes a la capture : rien ne change au milieu d'une repetition ;
    - chaque repetition entre en fondu PENDANT que la precedente continue (lecture au-dela de sa fin) : pas de trou ;
    - la premiere repetition se fond avec le son direct qui continue, la relance se fond de la boucle vers le direct ;
    - les silences voulus (jeu < 1) s'ouvrent et se ferment en fondu. */
class Stutter {
  constructor(sr) {
    this.sr = sr; this.memoire = true; this.buf = new Ring(Math.ceil(sr * 6));
    const v = () => ({ trig: 0, since: 0, slice: 0, h: 0, jeu: 1, chute: 0, actif: false });
    this.cur = v(); this.old = v(); this.reset();
  }
  reset() { this.buf.clear(); this.t = 0; this.lastIdx = null; this.cur.actif = false; this.old.actif = false; this.xo = 0; }
  /** Une repetition (rep >= 1) lue a la position local (peut depasser la tranche : sa suite). rep 0 = le direct. */
  voix(st, c, rep, local, fade) {
    if (rep === 0) return this.buf.read(c, st.trig + local);
    const lu = local * Math.pow(2, st.h * rep / 12), amp = Math.pow(1 - st.chute, rep - 1);
    let g = 1;
    if (st.jeu < 1) { const joue = st.slice * st.jeu; g = clamp((joue + fade - local) / fade, 0, 1); }
    return g === 0 ? 0 : amp * g * this.buf.read(c, st.trig + lu);
  }
  lire(st, c, fade) {
    if (!st.actif || st.since < st.slice) return this.buf.at(c, st.trig + st.since); // le direct
    const rep = Math.floor(st.since / st.slice), local = st.since - rep * st.slice;
    let v = this.voix(st, c, rep, local, fade);
    if (local < fade) { // fondu croise avec la repetition precedente, qui continue
      const w = Math.sin(0.5 * PI * local / fade);
      v = v * w * w + this.voix(st, c, rep - 1, st.slice + local, fade) * (1 - w * w);
    }
    return v;
  }
  process(L, R, n, beatPos, spb, k, divBeats, relanceBeats, hauteur, jeu, chute) {
    const fade = Math.max(16, Math.round(0.005 * this.sr));
    const relance = Math.max(relanceBeats, divBeats * 2);
    for (let i = 0; i < n; i++) {
      const inL = L[i], inR = R[i];
      this.buf.write(this.t, inL, inR);
      const idx = Math.floor((beatPos + i / spb) / relance);
      if (idx !== this.lastIdx) {
        this.lastIdx = idx;
        if (this.cur.actif) { const o = this.old; Object.assign(o, this.cur); this.xo = fade; }
        Object.assign(this.cur, { trig: this.t, since: 0, slice: clamp(divBeats * spb, 4 * fade, this.buf.size * 0.2), h: hauteur, jeu, chute, actif: true });
      }
      const f = Math.min(fade, this.cur.slice * 0.25);
      let l = this.lire(this.cur, 0, f), r = this.lire(this.cur, 1, f);
      if (this.xo > 0) { // relance : l'ancienne boucle s'efface sous le nouveau direct
        const w = Math.sin(0.5 * PI * (1 - this.xo / fade)), fo = Math.min(fade, this.old.slice * 0.25);
        l = l * w * w + this.lire(this.old, 0, fo) * (1 - w * w);
        r = r * w * w + this.lire(this.old, 1, fo) * (1 - w * w);
        this.old.since++; this.xo--;
      }
      if (this.cur.since < (1 << 30)) this.cur.since++;
      const w = k[i];
      L[i] = inL + (l - inL) * w; R[i] = inR + (r - inR) * w;
      ++this.t;
    }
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
      const g = Math.tan(PI * fc / sr), kk = 1 / (0.7071 + 3 * w * reso);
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

/** Filtre seul : un SVF dont on fond les sorties passe-bas / passe-bande / passe-haut (forme -1..1).
    ferme = 0 : ouvert (rien ne change), ferme = 1 : passe-bas a 150 Hz, passe-haut a 5 kHz, bande serree. */
class Filtre {
  constructor(sr) { this.sr = sr; this.f = [new Svf(), new Svf()]; this.reset(); }
  reset() { this.f[0].reset(); this.f[1].reset(); }
  process(L, R, n, k, forme, ferme, reso) {
    const sr = this.sr, fmax = Math.min(20000, sr * 0.45);
    const wl = Math.max(0, -forme), wh = Math.max(0, forme), wb = 1 - Math.abs(forme);
    for (let i = 0; i < n; i++) {
      const w = k[i], f = w * ferme;
      // coupure : chaque forme a son chemin, melange en log selon la forme
      const fl = expo(fmax, 150, f), fh = expo(20, 5000, f), fb = expo(1200, 700, f);
      const fc = Math.exp(wl * Math.log(fl) + wh * Math.log(fh) + wb * Math.log(fb));
      const g = Math.tan(PI * Math.min(fc, fmax) / sr), kk = 1 / (0.7071 + 5 * w * reso * reso);
      const wet = smooth01(w * 3);
      for (let c = 0; c < 2; c++) {
        const x = c === 0 ? L[i] : R[i], sv = this.f[c];
        sv.tick(x, g, kk);
        const y = wl * sv.lp + wh * sv.hp + wb * sv.bp * (1 + reso);
        const v = x + (y - x) * wet;
        if (c === 0) L[i] = v; else R[i] = v;
      }
    }
  }
}

/** Disto seule : drive puis caractere fondu entre trois formes : douce (tanh), asymetrique (pair, chaud),
    repli (wavefolder, metallique). Niveau compense, coupe-haut doux pour calmer le repli. */
class Saturation {
  constructor(sr) { this.sr = sr; this.f = [new Svf(), new Svf()]; this.reset(); }
  reset() { this.f[0].reset(); this.f[1].reset(); }
  process(L, R, n, k, driveDb, caractere) {
    const sr = this.sr, g = Math.tan(PI * Math.min(16000, sr * 0.42) / sr);
    const c3 = caractere * 2, wDouce = Math.max(0, 1 - c3), wAsym = Math.max(0, 1 - Math.abs(c3 - 1)), wRepli = Math.max(0, c3 - 1);
    for (let i = 0; i < n; i++) {
      const w = k[i], gain = dbToGain(w * driveDb), comp = 1 / Math.pow(gain, 0.6);
      const wet = Math.min(1, w * 4);
      for (let c = 0; c < 2; c++) {
        const x = c === 0 ? L[i] : R[i], d = x * gain;
        const y = wDouce * Math.tanh(d) + wAsym * (Math.tanh(d + 0.4) - Math.tanh(0.4)) + wRepli * Math.sin(d * 1.3) * 0.8;
        const z = this.f[c].tick(y * comp * (1 + wRepli), g, 1.2);
        const v = x + (z - x) * wet;
        if (c === 0) L[i] = v; else R[i] = v;
      }
    }
  }
}

/** Delai court a feedback : sous ~25 ms c'est un filtre en peigne (note = 1/temps), au-dessus des echos.
    Temps lisse sur ~60 ms : quand on le change, le son glisse comme une bande (la note monte ou descend), sature dans la boucle (jamais
    d'emballement), coupe-haut doux dans la boucle, droite un peu decalee pour l'ouverture stereo. */
class Delai {
  constructor(sr) { this.sr = sr; this.memoire = true; this.buf = new Ring(Math.ceil(sr * 0.1) + 8); this.f = [new Svf(), new Svf()]; this.reset(); }
  reset() { this.buf.clear(); this.t = 0; this.d = 0; this.fb = 0; this.f[0].reset(); this.f[1].reset(); }
  process(L, R, n, k, tempsMs, feedback) {
    const sr = this.sr, cible = clamp(tempsMs * 0.001 * sr, 4, this.buf.size - 8), a = 1 - Math.exp(-1 / (0.060 * sr));
    if (this.d === 0) this.d = cible;
    const gh = Math.tan(PI * Math.min(9000, sr * 0.42) / sr);
    for (let i = 0; i < n; i++) {
      const w = k[i];
      // le temps glisse en log (balayage sans marches), le feedback suit le dosage
      this.d = Math.exp(Math.log(this.d) + a * (Math.log(cible) - Math.log(this.d)));
      this.fb += a * (feedback * w - this.fb);
      const comp = 0.5 + 0.5 * Math.sqrt(1 - this.fb * 0.95);
      const inL = L[i], inR = R[i];
      const dl = this.buf.read(0, this.t - this.d), dr = this.buf.read(1, this.t - this.d * 1.006);
      const fl = this.f[0].tick(dl, gh, 1.2), fr = this.f[1].tick(dr, gh, 1.2);
      // la boucle recoit l'entree + le retour ; la SORTIE n'est que le signal retarde (100 % wet) :
      // plus de son direct dedans, donc plus de phasing avec le sec
      const sl = Math.tanh(fl), sr2 = Math.tanh(fr);
      this.buf.write(this.t, inL + this.fb * sl, inR + this.fb * sr2);
      const wet = smooth01(w * 6); // 100 % des qu'on entre dans la zone (dosage 17 %)
      L[i] = inL + (sl * comp - inL) * wet; R[i] = inR + (sr2 * comp - inR) * wet;
      ++this.t;
    }
  }
}

/** Gate libre : un hachage en Hz, sans tempo. La vitesse glisse vers sa cible en ~0,4 s (on entend le hachage
    ralentir ou accelerer quand on bouge) et peut deriver seule (bruit lisse seme, +/- 1 octave). Phase continue :
    changer la vitesse ne fait jamais sauter le motif. Fronts adoucis (3 ms, plus courts aux vitesses hautes pour rester net) : pas de clic. */
class GateLibre {
  constructor(sr) { this.sr = sr; this.reset(); }
  reset() { this.ph = 0; this.v = 0; this.g = 1; this.t = 0; }
  static bruit(x) { // bruit de valeur lisse, deterministe, -1..1
    const i = Math.floor(x), f = x - i, u = f * f * (3 - 2 * f);
    const a = hash01(Math.imul(i, 747796405) + 12345), b = hash01(Math.imul(i + 1, 747796405) + 12345);
    return (a + (b - a) * u) * 2 - 1;
  }
  process(L, R, n, k, hz, derive, duree) {
    const sr = this.sr, a = 1 - Math.exp(-1 / (0.4 * sr)), ag = Math.exp(-1 / (Math.min(0.003, 0.15 / this.v) * sr));
    if (this.v === 0) this.v = hz;
    for (let i = 0; i < n; i++) {
      this.v = Math.exp(Math.log(this.v) + a * (Math.log(hz) - Math.log(this.v)));
      const d = Math.pow(2, derive * GateLibre.bruit(this.t / sr * 0.6));
      this.ph += this.v * d / sr; if (this.ph >= 1) this.ph -= Math.floor(this.ph);
      const target = this.ph < duree ? 1 : 0;
      this.g = target + (this.g - target) * ag;
      // 100 % d'effet des qu'on entre dans la zone (dosage 17 %) : les trous sont des vrais silences
      const gain = 1 - smooth01(k[i] * 6) * (1 - this.g);
      L[i] *= gain; R[i] *= gain;
      ++this.t;
    }
  }
  /** Ouverture actuelle (pour le visuel). */
  ouverture() { return this.g; }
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
  process(L, R, n, beatPos, spb, k, divBeats, motif, duree) {
    const tau = (0.5 + 0.15 * 40) * 0.001 * this.sr, a = Math.exp(-1 / tau);
    for (let i = 0; i < n; i++) {
      const pos = (beatPos + i / spb) / divBeats, step = Math.floor(pos), frac = pos - step;
      const target = (Gate.stepOn(motif, step) && frac < duree) ? 1 : 0;
      this.g = target + (this.g - target) * a;
      const gain = 1 - k[i] * (1 - this.g);
      L[i] *= gain; R[i] *= gain;
    }
  }
}

// ---------------------------------------------------------------------------------------------
/** Le plugin entier : la chaine, la carte, le lissage, le niveau de securite. Aucune latence. */
const CLASSES = { stretch: Stretch, stutter: Stutter, gate: Gate, filtre: Filtre, disto: Saturation, filtredisto: Disto, crush: Crush, delai: Delai, gatelibre: GateLibre };
class DeriveEngine {
  constructor(sr) {
    this.sr = sr;
    this.p = {}; PARAMS.forEach((d) => { this.p[d.id] = d.def; });
    this.fx = ZONES.map((z) => new CLASSES[z.type](sr));
    this.ordre = ORDRE.map((id) => Z[id]);
    this.latency = 0;
    this.SUB = 32;
    this.k = ZONES.map(() => new Float32Array(this.SUB));
    this.kPrev = new Float32Array(ZONES.length); this.kTarget = new Float32Array(ZONES.length);
    this.u = new Float32Array(ZONES.length); this.s = ZONES.map((z) => REGLAGES[z.id](0, 0));
    this.bl = new Float32Array(this.SUB); this.br = new Float32Array(this.SUB);
    this.dl = new Float32Array(this.SUB); this.dr = new Float32Array(this.SUB);
    this.bpm = 120;
    this.compense = true; // compensation de volume (coupee seulement par clics.js)
    this.reset();
  }
  reset() {
    this.fx.forEach((e) => e.reset());
    this.t = 0; this.ppq = 0;
    this.xs = this.p.x; this.ys = this.p.y; this.kPrev.fill(0); this.mixS = this.p.mix; this.outS = dbToGain(this.p.sortie);
    this.msSec = 0; this.msFx = 0; this.compDb = 0;
  }
  set(id, v) { if (id in this.p) this.p[id] = v; }
  setTempo(bpm) { this.bpm = clamp(bpm, 20, 999); }
  /** Dosages actuels (pour l'affichage). */
  dosages() { return this.kPrev; }
  /** Reglages actuels de chaque zone (pour l'affichage). */
  reglages() { return this.s; }
  /** Ouverture de la Gate 3 (libre, le visuel ne peut pas la deviner). */
  gate3() { return this.fx[Z.gate3].ouverture(); }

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
    for (let z = 0; z < ZONES.length; z++) {
      this.s[z] = REGLAGES[ZONES[z].id](this.u[z], b);
      const k0 = this.kPrev[z], k1 = this.kTarget[z], arr = this.k[z];
      for (let i = 0; i < m; i++) arr[i] = k0 + (k1 - k0) * (i + 1) / m;
      this.kPrev[z] = k1;
    }
    for (let i = 0; i < m; i++) {
      L[i] = this.dl[i] = inL[off + i]; R[i] = this.dr[i] = inR ? inR[off + i] : inL[off + i];
    }
    const beat = this.ppq;
    for (const z of this.ordre) {
      const e = this.fx[z], s = this.s[z], k = this.k[z];
      if (this.kPrev[z] === 0 && k[0] === 0 && !e.memoire) { continue; }
      switch (ZONES[z].type) {
        case 'stutter': e.process(L, R, m, beat, spb, k, s.tranche, 1, s.hauteur, s.jeu, s.chute); break;
        case 'stretch': e.process(L, R, m, beat, spb, k, s.rate, s.grain); break;
        case 'gate': e.process(L, R, m, beat, spb, k, s.division, s.motif, s.duree); break;
        case 'filtre': e.process(L, R, m, k, s.forme, s.ferme, s.reso); break;
        case 'disto': e.process(L, R, m, k, s.drive, s.caractere); break;
        case 'filtredisto': e.process(L, R, m, k, s.coupure, s.drive, s.reso); break;
        case 'crush': e.process(L, R, m, k, s.bits, s.rate); break;
        case 'delai': e.process(L, R, m, k, s.temps, s.feedback); break;
        case 'gatelibre': e.process(L, R, m, k, s.hz, s.derive, s.duree); break;
      }
    }
    // volume : la zone ressort au niveau du son d'origine (moyennes lentes, ~0,4 s)
    let eSec = 0, eFx = 0, kTot = 0, kGate = 0;
    for (let i = 0; i < m; i++) {
      eSec += this.dl[i] * this.dl[i] + this.dr[i] * this.dr[i];
      eFx += L[i] * L[i] + R[i] * R[i];
    }
    for (let z = 0; z < ZONES.length; z++) {
      kTot += this.kPrev[z];
      if (ZONES[z].type === 'gate' || ZONES[z].type === 'gatelibre') kGate += this.kPrev[z];
    }
    const av = 1 - Math.exp(-m / (0.4 * sr));
    this.msSec += (eSec / m - this.msSec) * av; this.msFx += (eFx / m - this.msFx) * av;
    let cible = 0;
    if (kTot > 1e-4 && this.msSec > 2e-7 && this.msFx > 1e-9) {
      // les gates ne sont compensees qu'a moitie : le trou doit s'entendre
      const part = 1 - 0.5 * kGate / kTot;
      cible = clamp(10 * Math.log10(this.msSec / this.msFx), -12, 12) * part * Math.min(1, kTot);
    } else if (this.msSec <= 2e-7) cible = this.compDb; // silence : on garde le gain
    if (!this.compense) cible = 0;
    const ac = 1 - Math.exp(-m / ((cible < this.compDb ? 0.05 : 0.25) * sr)); // baisse vite, monte doucement
    const c0 = dbToGain(this.compDb); this.compDb += (cible - this.compDb) * ac; const c1 = dbToGain(this.compDb);
    for (let i = 0; i < m; i++) { const c = c0 + (c1 - c0) * (i + 1) / m; L[i] *= c; R[i] *= c; }
    // mix, sortie, securite
    const am = 1 - Math.exp(-m / (0.020 * sr));
    const mix0 = this.mixS, out0 = this.outS;
    this.mixS += (p.mix - this.mixS) * am; this.outS += (dbToGain(p.sortie) - this.outS) * am;
    for (let i = 0; i < m; i++) {
      const f = (i + 1) / m, mix = mix0 + (this.mixS - mix0) * f, g = out0 + (this.outS - out0) * f;
      const dl = this.dl[i], dr = this.dr[i];
      outL[off + i] = DeriveEngine.securite((dl + (L[i] - dl) * mix) * g);
      outR[off + i] = DeriveEngine.securite((dr + (R[i] - dr) * mix) * g);
    }
    this.t += m; this.ppq += m / spb;
  }
  /** Limiteur de securite : rien de non fini, plafond doux a 0 dBFS (n'agit qu'au-dessus de -0,7 dBFS). */
  static securite(x) {
    if (!Number.isFinite(x)) return 0;
    const ax = Math.abs(x);
    if (ax <= 0.92) return x;
    return Math.sign(x) * (0.92 + 0.08 * Math.tanh((ax - 0.92) / 0.08));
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

const api = { DeriveEngine, Gate, ZONES, PARAMS, REGLAGES, DECRIRE, decrire, carte, poids, boucleTest };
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
      if (this.meter >= sampleRate / 30) { this.meter = 0; this.port.postMessage({ k: Array.from(this.e.dosages()), d: ZONES.map((z, i) => decrire(i, this.e.reglages()[i])), ppq: this.e.ppq, g3: this.e.gate3() }); }
      return true;
    }
  }
  registerProcessor('derive', DeriveProcessor);
}
})(typeof globalThis !== 'undefined' ? globalThis : this);
