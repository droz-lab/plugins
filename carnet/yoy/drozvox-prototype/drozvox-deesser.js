// DrozVox : de-esser spectral (module 3 du vocal strip).
// Idee : une EQ dynamique bornee (Bas / Haut). Dans la bande, chaque frequence qui depasse le niveau du corps de la
// voix (150 Hz - 2,5 kHz, tenu 400 ms) + Seuil est baissee, jusqu'a Reduction. Le niveau de reference suit la voix :
// pas de seuil absolu a regler, le module trouve seul les S, quel que soit le niveau de la prise.
// Traitement : STFT a fenetres racine de Hann, 75 % de recouvrement, ~21 ms (1024 points a 44,1 / 48 kHz) ;
// reconstruction exacte quand rien n'est baisse. Latence fixe N (1024 a 48 kHz, 21 ms), meme module eteint.
// Stereo liee : meme baisse sur les deux canaux. Mode Large : une seule baisse pour toute la bande.
// Delta : on entend ce qui est retire (entree retardee - sortie).
// Fonctionne en AudioWorklet (ecoute et export WAV) et sous node (bancs). Aucune allocation dans bloc().
(function () {
'use strict';

const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const NPTS = 96;                 // points de l'affichage (log de 1 a 20 kHz)
const CORPS_BAS = 150, CORPS_HAUT = 2500, TENUE = 0.4, ATTAQUE = 0.004, RELACHE = 0.06, GENOU = 6, PENTE = 0.8;
const REGLAGES = { on: true, bas: 4500, haut: 12000, seuil: -12, reduction: 8, large: false, delta: false };

function tailleFFT(fs) { let n = 256; while (n < 0.0213 * fs) n <<= 1; return n; }   // 1024 a 44,1 / 48 kHz

class FFT {   // complexe radix 2, en place, tables precalculees
  constructor(n) {
    this.n = n; this.cos = new Float64Array(n / 2); this.sin = new Float64Array(n / 2); this.rev = new Uint32Array(n);
    for (let i = 0; i < n / 2; i++) { this.cos[i] = Math.cos(2 * Math.PI * i / n); this.sin[i] = Math.sin(2 * Math.PI * i / n); }
    const bits = Math.log2(n); for (let i = 0; i < n; i++) { let r = 0; for (let b = 0; b < bits; b++) r |= ((i >> b) & 1) << (bits - 1 - b); this.rev[i] = r; }
  }
  run(re, im, inverse) {
    const n = this.n, rev = this.rev, s = inverse ? -1 : 1;
    for (let i = 0; i < n; i++) { const j = rev[i]; if (j > i) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (let len = 2; len <= n; len <<= 1) {
      const half = len >> 1, pas = n / len;
      for (let i = 0; i < n; i += len) for (let k = 0; k < half; k++) {
        const c = this.cos[k * pas], si = s * this.sin[k * pas], a = i + k, b = a + half;
        const tr = re[b] * c + im[b] * si, ti = im[b] * c - re[b] * si;
        re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
      }
    }
  }
}

class DeEsser {
  constructor(fs, canaux) {
    this.fs = fs; this.nc = canaux || 2;
    const N = tailleFFT(fs), hop = N / 4, K = N / 2 + 1;
    this.N = N; this.hop = hop; this.K = K; this.fifoL = N - hop; this.latence = N; this.fft = new FFT(N);
    this.win = new Float64Array(N); for (let i = 0; i < N; i++) this.win[i] = Math.sqrt(0.5 - 0.5 * Math.cos(2 * Math.PI * i / N));
    const mk = () => Array.from({ length: this.nc }, () => new Float64Array(N));
    this.inF = mk(); this.outF = mk(); this.acc = mk(); this.re = mk(); this.im = mk();
    this.ret = Array.from({ length: this.nc }, () => new Float64Array(this.latence));   // entree retardee (bypass, delta)
    this.pRet = 0; this.rover = this.fifoL;
    this.p2 = new Float64Array(K); this.p2l = new Float64Array(K); this.red = new Float64Array(K); this.redL = new Float64Array(K);
    this.tmp = new Float64Array(K); this.gain = new Float64Array(K); this.poids = new Float64Array(K);
    this.binHz = fs / N;
    const tf = hop / fs;   // duree d'une trame
    this.aAtt = 1 - Math.exp(-tf / ATTAQUE); this.aRel = 1 - Math.exp(-tf / RELACHE); this.aTen = Math.exp(-tf / TENUE);
    this.corps = 0;        // densite d'energie du corps de la voix, tenue
    this.k0 = Math.max(1, Math.round(CORPS_BAS / this.binHz)); this.k1 = Math.max(this.k0 + 1, Math.round(CORPS_HAUT / this.binHz));
    this.plancher = 1e-8 * N / 2;   // bruit blanc a -80 dBFS, par case
    this.r = Object.assign({}, REGLAGES); this.mixOn = 1; this.mixDelta = 0;
    // affichage
    this.affE = new Float32Array(NPTS); this.affR = new Float32Array(NPTS); this.affK = new Uint16Array(NPTS);
    for (let p = 0; p < NPTS; p++) this.affK[p] = clamp(Math.round(20 * Math.pow(1000, p / (NPTS - 1)) / this.binHz), 0, K - 1);
    this.redMax = 0; this.redCrete = 0; this.affPlafond = -120;
    this.majPoids();
  }
  regler(r) {
    for (const k in r) if (k in this.r && typeof r[k] === typeof REGLAGES[k]) this.r[k] = r[k];
    this.majPoids();
  }
  majPoids() {   // bande : bas -> haut, bords adoucis sur 1/6 d'octave (pas d'arete dans le spectre)
    const ny = 0.47 * this.fs; let bas = clamp(this.r.bas, 1000, ny), haut = clamp(this.r.haut, 1000, ny);
    if (haut < bas) { const t = bas; bas = haut; haut = t; }
    const b = Math.log2(bas), h = Math.log2(haut), bord = Math.min(1 / 6, (h - b) / 2 + 1e-9);
    for (let k = 0; k < this.K; k++) {
      const f = k * this.binHz; if (f <= 0) { this.poids[k] = 0; continue; }
      const l = Math.log2(f); let w = 0;
      if (l >= b && l <= h) w = Math.min(1, (l - b) / bord, (h - l) / bord);
      this.poids[k] = w <= 0 ? 0 : 0.5 - 0.5 * Math.cos(Math.PI * Math.min(1, w));
    }
  }
  trame() {
    const N = this.N, K = this.K, nc = this.nc, win = this.win, p2 = this.p2, r = this.r;
    p2.fill(0);
    for (let c = 0; c < nc; c++) {
      const re = this.re[c], im = this.im[c], x = this.inF[c];
      for (let i = 0; i < N; i++) { re[i] = x[i] * win[i]; im[i] = 0; }
      this.fft.run(re, im, false);
      for (let k = 0; k < K; k++) p2[k] += (re[k] * re[k] + im[k] * im[k]) / nc;
    }
    // reference : densite du corps de la voix, tenue 400 ms
    let e = 0; for (let k = this.k0; k < this.k1; k++) e += p2[k];
    const dens = e / (this.k1 - this.k0);
    this.corps = Math.max(dens, this.corps * this.aTen);
    const plafond = 10 * Math.log10(Math.max(this.corps, this.plancher)) + r.seuil;
    // energie lissee en frequence (+-2 cases) : une case de bruit varie de +-5 dB
    const pl = this.p2l;
    for (let k = 0; k < K; k++) { let s = 0, n = 0; for (let j = k - 2; j <= k + 2; j++) if (j >= 0 && j < K) { s += p2[j]; n++; } pl[k] = s / n; }
    const red = this.tmp, rmax = Math.max(0, r.reduction);
    let somme = 0, poids = 0;
    for (let k = 0; k < K; k++) {
      const w = this.poids[k]; if (w <= 0) { red[k] = 0; continue; }
      const ex = 10 * Math.log10(pl[k] + 1e-30) - plafond;
      // genou doux de 6 dB, pente 0,8 (rapport 5:1)
      const d = ex <= -GENOU / 2 ? 0 : ex >= GENOU / 2 ? PENTE * ex : PENTE * (ex + GENOU / 2) * (ex + GENOU / 2) / (2 * GENOU);
      red[k] = Math.min(rmax, d);
      somme += red[k] * pl[k] * w; poids += pl[k] * w;
    }
    if (r.large) { const m = poids > 0 ? somme / poids : 0; for (let k = 0; k < K; k++) red[k] = m; }
    // lissage en frequence (deux passes 1-2-1) puis dans le temps (attaque 4 ms, relache 60 ms)
    for (let p = 0; p < 2; p++) { let prev = red[0]; for (let k = 1; k < K - 1; k++) { const cur = red[k]; red[k] = 0.25 * prev + 0.5 * cur + 0.25 * red[k + 1]; prev = cur; } }
    let rm = 0;
    for (let k = 0; k < K; k++) {
      const cible = red[k] * this.poids[k], s = this.red[k];
      this.red[k] = s + (cible > s ? this.aAtt : this.aRel) * (cible - s);
      this.gain[k] = Math.pow(10, -this.red[k] / 20);
      if (this.red[k] > rm) rm = this.red[k];
    }
    this.redMax = rm; if (rm > this.redCrete) this.redCrete = rm;
    for (let p = 0; p < NPTS; p++) { const k = this.affK[p]; this.affE[p] = 10 * Math.log10(pl[k] / (N / 2) + 1e-12); this.affR[p] = this.red[k]; }
    this.affPlafond = plafond - 10 * Math.log10(N / 2);
    // synthese
    const g = 0.5 / N;   // racine Hann x racine Hann = Hann ; somme de 4 Hann decalees = 2 ; IFFT non normalisee
    for (let c = 0; c < nc; c++) {
      const re = this.re[c], im = this.im[c], acc = this.acc[c];
      for (let k = 0; k < K; k++) { re[k] *= this.gain[k]; im[k] *= this.gain[k]; }
      for (let k = 1; k < N / 2; k++) { re[N - k] = re[k]; im[N - k] = -im[k]; }
      this.fft.run(re, im, true);
      for (let i = 0; i < N; i++) acc[i] += re[i] * win[i] * g;
    }
  }
  // ins / outs : tableaux de canaux (Float32Array) ; n echantillons
  bloc(ins, outs, n) {
    const N = this.N, hop = this.hop, L = this.fifoL, LR = this.latence, nc = this.nc;
    const vOn = this.r.on ? 1 : 0, vDelta = this.r.delta ? 1 : 0, aF = 1 - Math.exp(-1 / (0.005 * this.fs));   // fondus de 5 ms
    for (let i = 0; i < n; i++) {
      this.mixOn += aF * (vOn - this.mixOn); this.mixDelta += aF * (vDelta - this.mixDelta);
      const ro = this.rover;
      for (let c = 0; c < nc; c++) {
        const x = ins[c] ? ins[c][i] : 0;
        this.inF[c][ro] = x;
        const sec = this.ret[c][this.pRet]; this.ret[c][this.pRet] = x;
        const mouille = this.outF[c][ro - L];
        const traite = sec + this.mixOn * (mouille - sec);
        outs[c][i] = traite + this.mixDelta * (sec - traite - traite);   // delta : sec - traite
      }
      this.pRet = this.pRet + 1 === LR ? 0 : this.pRet + 1;
      if (++this.rover >= N) {
        this.rover = L;
        this.trame();
        for (let c = 0; c < nc; c++) {
          const acc = this.acc[c], outF = this.outF[c], inF = this.inF[c];
          for (let k = 0; k < hop; k++) outF[k] = acc[k];
          acc.copyWithin(0, hop); acc.fill(0, N - hop);
          inF.copyWithin(0, hop);
        }
      }
    }
  }
  mesures() { const m = { red: this.redMax, crete: this.redCrete, e: Array.from(this.affE), r: Array.from(this.affR), plafond: this.affPlafond, latence: this.latence }; this.redCrete = 0; return m; }
}

const api = { DeEsser, REGLAGES, tailleFFT, NPTS };
if (typeof registerProcessor === 'function') {
  class DrozDeEsser extends AudioWorkletProcessor {
    constructor(options) {
      super(); this.d = new DeEsser(sampleRate, 2); this.compte = 0;
      if (options && options.processorOptions) this.d.regler(options.processorOptions);
      this.d.mixOn = this.d.r.on ? 1 : 0; this.d.mixDelta = this.d.r.delta ? 1 : 0;   // reglages connus des le depart : pas de fondu (export)
      this.port.onmessage = (e) => this.d.regler(e.data);
      this.vide = new Float32Array(128);
    }
    process(inputs, outputs) {
      const x = inputs[0], out = outputs[0], n = out[0].length;
      if (this.vide.length < n) this.vide = new Float32Array(n);
      const a = x && x.length ? x[0] : this.vide, b = x && x.length > 1 ? x[1] : a;
      this.d.bloc([a, b], [out[0], out[1] || out[0]], n);
      if ((this.compte += n) >= 1536) { this.compte = 0; this.port.postMessage(this.d.mesures()); }
      return true;
    }
  }
  registerProcessor('drozvox-deesser', DrozDeEsser);
} else if (typeof module !== 'undefined' && module.exports) module.exports = api;
else if (typeof window !== 'undefined') window.DrozVoxDeEsser = api;
})();
