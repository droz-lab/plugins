// DrozTune : reverbe des harmonies = portage fidele de la reverbe "hall" de CCB Rack
// (plugins/CCB/ccb-rack/shared/dsp/ReverbProcessor.* et reverb/HallEngine.*), memes reglages, memes constantes.
// Differences voulues pour l'harmoniseur : la reverbe rend le wet seul (le dosage se fait par le Recul de chaque
// voix), pas de pre-delai synchronise (pas de tempo dans le prototype), pas de RND.
// Deux modes : PRE PAN = une reverbe commune (centree) ; POST PAN = une reverbe par voix, placee avec son pan.
// Fonctionne en AudioWorklet (ecoute et export WAV) et sous node (tests).
(function () {
'use strict';

const LIGNES = 16, SOUS_BLOC = 16, PRE_MAX_MS = 2000;
const baseLineMs = [33.1, 35.7, 38.9, 41.3, 44.9, 48.2, 52.3, 56.1, 60.7, 65.3, 70.9, 76.2, 82.7, 89.3, 96.8, 104.9];
const lfoSpread = [0.00, 0.53, 0.27, 0.80, 0.13, 0.67, 0.40, 0.93, 0.07, 0.60, 0.33, 0.87, 0.20, 0.73, 0.47, 1.00];
const maxLineMs = 104.9, maxErMs = 92, modernModMs = 0.8, vintageModMs = 1.9, lowShelfHz = 220;
const modernHfRatio = 0.3, vintageHfRatio = 0.22, freezeFadeSeconds = 0.35, minRt = 0.2, maxRt = 20, ln1000 = 6.907755;
const apMs = [[2.3, 3.4, 5.6, 7.9], [2.6, 3.1, 6.1, 7.4]];
const inSignL = [1, 0, -1, 0, 1, 0, 1, 0, -1, 0, 1, 0, -1, 0, -1, 0];
const inSignR = [0, 1, 0, 1, 0, -1, 0, 1, 0, -1, 0, -1, 0, 1, 0, 1];
const outSignL = [1, -1, 1, 1, -1, 1, -1, -1, 1, 1, 1, -1, -1, 1, -1, 1];
const outSignR = [1, 1, -1, 1, 1, -1, -1, 1, -1, 1, -1, -1, 1, 1, 1, -1];
const erMsL = [7.1, 11.3, 17.9, 23.4, 29.8, 36.5, 43.1, 51.7, 58.2, 67.9, 76.4, 88.3];
const erMsR = [8.3, 12.9, 16.1, 25.7, 31.2, 38.9, 41.6, 54.3, 61.9, 70.2, 79.8, 91.5];
const erG = [0.84, -0.72, 0.66, -0.58, 0.52, 0.47, -0.41, 0.36, -0.31, 0.27, -0.23, 0.19];
const butter8Q = [0.50979558, 0.60134489, 0.89997622, 2.56291545];
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const nextPow2 = (v) => { let p = 1; while (p < v) p <<= 1; return p; };
const sizeScale = (s) => 0.22 + 0.78 * clamp(s, 0, 1);
const isPrime = (n) => { if (n < 2) return false; if (n % 2 === 0) return n === 2; for (let d = 3; d * d <= n; d += 2) if (n % d === 0) return false; return true; };
const onePoleK = (sec, rate) => 1 - Math.exp(-SOUS_BLOC / (sec * rate));
const dbToGain = (db) => Math.exp(db * 0.11512925);
const f32 = Math.fround;

// Generateur seme (xorshift 32 bits, identique a ccb::detail::Noise)
class Noise {
  constructor() { this.s = 0x9E3779B9 >>> 0; }
  seed(s) { this.s = (s >>> 0) || (0x9E3779B9 >>> 0); }
  next() { let s = this.s; s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; this.s = s; return s * (1 / 2147483648) - 1; }
}

// Pre-reglages (cible des glissements)
function cibleDefaut() { return { decaySeconds: 2.5, size: 0.6, predelayMs: 20, diffusion: 0.75, erGain: dbToGain(-12), dampingHz: 6500, bassMult: 1, modDepth: 0.35, modRate: 0.5, freeze: false }; }

class HallEngine {
  prepare(rate, vintage) {
    this.rate = rate > 0 ? rate : 48000; this.fr = this.rate; this.vintage = vintage;
    this.lineSize = nextPow2(Math.ceil((maxLineMs + vintageModMs + 2) * 0.001 * this.rate) + 8); this.lineMask = this.lineSize - 1;
    this.lines = new Float32Array(this.lineSize * LIGNES);
    this.preSize = nextPow2(Math.ceil((PRE_MAX_MS + maxErMs + 5) * 0.001 * this.rate) + 8); this.preMask = this.preSize - 1;
    this.pre = [new Float32Array(this.preSize), new Float32Array(this.preSize)];
    this.apLen = [[], []]; this.apBuf = [[], []]; this.apPos = [[0, 0, 0, 0], [0, 0, 0, 0]];
    for (let ch = 0; ch < 2; ch++) for (let k = 0; k < 4; k++) { this.apLen[ch][k] = Math.max(1, Math.round(apMs[ch][k] * 0.001 * this.rate)); this.apBuf[ch][k] = new Float32Array(this.apLen[ch][k]); }
    const A = () => new Float64Array(LIGNES), F = () => new Float32Array(LIGNES);
    this.lenCur = A(); this.lenTarget = A(); this.delayNow = A(); this.delayStep = A(); this.lfoPhase = A();
    this.gainMid = F(); this.kLow = F(); this.kHigh = F(); this.lowState = F(); this.highState = F(); this.drift = F(); this.driftTarget = F(); this.y = F();
    this.rng = new Noise(); this.ditherRng = new Noise();
    this.targets = this.targets || cibleDefaut();
    this.apG = [0, 0];
    this.reset();
  }
  reset() {
    this.lines.fill(0); this.pre[0].fill(0); this.pre[1].fill(0);
    for (let ch = 0; ch < 2; ch++) for (let k = 0; k < 4; k++) { this.apBuf[ch][k].fill(0); this.apPos[ch][k] = 0; }
    this.writePos = this.preWrite = 0; this.lowState.fill(0); this.highState.fill(0); this.y.fill(0);
    this.rng.seed(this.vintage ? 0x2241 : 0x51A7); this.ditherRng.seed(0xD17E);
    for (let i = 0; i < LIGNES; i++) { this.lfoPhase[i] = 2 * Math.PI * lfoSpread[i]; this.drift[i] = this.driftTarget[i] = 0; }
    this.clear = true; this.snapToTargets();
  }
  setTargets(t) { this.targets = t; }
  snapToTargets() {
    const t = this.targets;
    this.logRt = Math.log(clamp(t.decaySeconds, minRt, maxRt)); this.sizeNow = clamp(t.size, 0, 1);
    this.dampNow = t.dampingHz; this.bassNow = t.bassMult; this.diffNow = t.diffusion; this.modDepthNow = t.modDepth; this.modRateNow = t.modRate;
    this.erGainNow = t.erGain; this.erScaleNow = sizeScale(this.sizeNow); this.freezeAmt = t.freeze ? 1 : 0; this.inputGain = 1 - this.freezeAmt;
    this.pdA = this.pdB = Math.round(clamp(t.predelayMs, 0, PRE_MAX_MS) * 0.001 * this.rate); this.pdFading = false; this.pdFade = 0; this.pdFadeInc = 1 / (0.05 * this.fr);
    const sc = sizeScale(this.sizeNow); let prev = 0;
    for (let i = 0; i < LIGNES; i++) { let n = Math.max(prev + 1, Math.round(baseLineMs[i] * sc * 0.001 * this.rate)); while (!isPrime(n)) n++; prev = n; this.lenTarget[i] = this.lenCur[i] = this.delayNow[i] = n; this.delayStep[i] = 0; }
    this.erScaleStep = this.erGainStep = this.inputStep = 0; this.counter = 0;
    if (this.lowG === undefined) { this.lowG = 0; this.highG = 0; this.outScale = 0; this.quantStep = 0; }
  }
  updateSubBlock() {
    const n = SOUS_BLOC, t = this.targets, fr = this.fr;
    const kFast = onePoleK(0.05, fr), kMid = onePoleK(0.12, fr), kSlow = onePoleK(0.25, fr);
    const rtTarget = Math.log(clamp(t.decaySeconds, minRt, maxRt)); this.logRt += (rtTarget - this.logRt) * kMid;
    const prevSize = this.sizeNow;
    this.sizeNow += (clamp(t.size, 0, 1) - this.sizeNow) * kSlow; if (Math.abs(this.sizeNow - t.size) < 1e-4) this.sizeNow = clamp(t.size, 0, 1);
    const dampT = clamp(t.dampingHz, 200, 22000); this.dampNow = Math.exp(Math.log(this.dampNow) + (Math.log(dampT) - Math.log(this.dampNow)) * kMid);
    this.bassNow += (clamp(t.bassMult, 0.5, 2) - this.bassNow) * kMid;
    this.diffNow += (clamp(t.diffusion, 0, 1) - this.diffNow) * kFast;
    this.modDepthNow += (clamp(t.modDepth, 0, 1) - this.modDepthNow) * kMid;
    this.modRateNow += (clamp(t.modRate, 0.01, 10) - this.modRateNow) * kMid;
    const fStep = n / (freezeFadeSeconds * fr);
    this.freezeAmt = t.freeze ? Math.min(1, this.freezeAmt + fStep) : Math.max(0, this.freezeAmt - fStep);
    this.quantStep = (this.vintage && this.freezeAmt <= 0) ? 1 / 16384 : 0;
    this.inputStep = ((1 - this.freezeAmt) - this.inputGain) / n;
    this.erGainStep = (Math.max(0, t.erGain) - this.erGainNow) * kFast / n;
    const erMaxStep = 0.03 / (maxErMs * 0.001 * fr);
    this.erScaleStep = clamp((sizeScale(this.sizeNow) - this.erScaleNow) / n, -erMaxStep, erMaxStep);
    const pdTarget = Math.round(clamp(t.predelayMs, 0, PRE_MAX_MS) * 0.001 * this.rate);
    if (!this.pdFading && Math.abs(pdTarget - this.pdA) >= 1) { this.pdB = pdTarget; this.pdFade = 0; this.pdFading = true; }
    if (this.sizeNow !== prevSize || this.lenTarget[0] <= 0) {
      const sc = sizeScale(this.sizeNow); let prev = 0;
      for (let i = 0; i < LIGNES; i++) { let len = Math.max(prev + 1, Math.round(baseLineMs[i] * sc * 0.001 * this.rate)); while (!isPrime(len)) len++; prev = len; this.lenTarget[i] = len; }
    }
    const kLen = onePoleK(0.08, fr), maxMove = 0.03 * n;
    const sc = sizeScale(this.sizeNow);
    const depthSamples = this.modDepthNow * (this.vintage ? vintageModMs : modernModMs) * 0.001 * fr * (0.4 + 0.6 * sc);
    const sineShare = this.vintage ? 0.55 : 0.78, kDrift = 1 - Math.exp(-n * this.modRateNow * 1.5 / fr), twoPi = 2 * Math.PI;
    const rt = Math.exp(this.logRt), hfRatio = this.vintage ? vintageHfRatio : modernHfRatio, f = this.freezeAmt;
    { const g = Math.tan(Math.PI * lowShelfHz / this.rate); this.lowG = g / (1 + g); }
    { const fc = Math.min(this.dampNow, 0.45 * fr), g = Math.tan(Math.PI * fc / this.rate); this.highG = g / (1 + g); }
    for (let i = 0; i < LIGNES; i++) {
      const diff = this.lenTarget[i] - this.lenCur[i];
      this.lenCur[i] += clamp(diff * kLen, -maxMove, maxMove); if (Math.abs(this.lenTarget[i] - this.lenCur[i]) < 1e-3) this.lenCur[i] = this.lenTarget[i];
      this.lfoPhase[i] += twoPi * (this.modRateNow * (0.62 + 0.76 * lfoSpread[i])) * n / fr;
      if (this.lfoPhase[i] >= twoPi) { this.lfoPhase[i] -= twoPi; this.driftTarget[i] = this.rng.next(); }
      this.drift[i] += (this.driftTarget[i] - this.drift[i]) * kDrift;
      const mod = depthSamples * (sineShare * Math.sin(this.lfoPhase[i]) + (1 - sineShare) * this.drift[i]);
      const dTarget = clamp(this.lenCur[i] + mod, 3, this.lineSize - 8);
      this.delayStep[i] = (dTarget - this.delayNow[i]) / n;
      const lenSec = this.lenCur[i] / this.rate;
      let gM = Math.exp(-ln1000 * lenSec / rt), gL = Math.exp(-ln1000 * lenSec / (rt * this.bassNow)), gH = Math.exp(-ln1000 * lenSec / (rt * hfRatio));
      if (f >= 1) gM = gL = gH = 1; else if (f > 0) { gM += (1 - gM) * f; gL += (1 - gL) * f; gH += (1 - gH) * f; }
      this.gainMid[i] = gM; this.kLow[i] = gL / gM; this.kHigh[i] = gH / gM;
    }
    this.apG[0] = 0.72 * this.diffNow; this.apG[1] = 0.62 * this.diffNow;
    const rtComp = Math.pow(rt / 2.5, -0.25), sizeComp = Math.sqrt(sc / sizeScale(0.6));
    this.outScale = 0.21 * rtComp * Math.pow(sizeComp, 0.5);
  }
  grain(x) {   // convertisseur a "gain-ranging" : mantisse de 10 bits
    if (!(Math.abs(x) > 1e-30) || !Number.isFinite(x)) return 0;
    const e = Math.floor(Math.log2(Math.abs(x))) + 1, step = Math.pow(2, e - 10);
    return Math.round(x / step) * step;
  }
  // un echantillon stereo -> this.oL / this.oR
  process(inL, inR) {
    if (this.counter === 0) this.updateSubBlock();
    if (++this.counter >= SOUS_BLOC) this.counter = 0;
    this.clear = false;
    if (this.vintage) { inL = this.grain(inL); inR = this.grain(inR); }
    const pL = this.pre[0], pR = this.pre[1], pm = this.preMask, pw = this.preWrite;
    pL[pw] = inL; pR[pw] = inR;
    const readPre = (buf, d) => { const pos = pw - d, fl = Math.floor(pos), t = pos - fl, i = fl; const a = buf[i & pm], b = buf[(i + 1) & pm]; return a + (b - a) * t; };
    this.erScaleNow += this.erScaleStep; this.erGainNow += this.erGainStep; this.inputGain += this.inputStep;
    const withEr = this.erGainNow > 1e-5;
    const tete = (pd, o) => {
      o[0] = readPre(pL, pd); o[1] = readPre(pR, pd); o[2] = 0; o[3] = 0;
      if (withEr) { const ms = 0.001 * this.rate * this.erScaleNow; for (let k = 0; k < 12; k++) { o[2] += erG[k] * readPre(pL, pd + erMsL[k] * ms); o[3] += erG[(k + 5) % 12] * readPre(pR, pd + erMsR[k] * ms); } }
    };
    const h = this._h || (this._h = new Float32Array(4)), h2 = this._h2 || (this._h2 = new Float32Array(4));
    tete(this.pdA, h);
    let xL = h[0], xR = h[1], erL = h[2], erR = h[3];
    if (this.pdFading) {
      tete(this.pdB, h2); const f = this.pdFade;
      xL += (h2[0] - xL) * f; xR += (h2[1] - xR) * f; erL += (h2[2] - erL) * f; erR += (h2[3] - erR) * f;
      this.pdFade += this.pdFadeInc; if (this.pdFade >= 1) { this.pdA = this.pdB; this.pdFading = false; this.pdFade = 0; }
    }
    if (withEr) { const cL = erL, cR = erR; erL = (cL + 0.3 * cR) * this.erGainNow; erR = (cR + 0.3 * cL) * this.erGainNow; }
    this.preWrite = (pw + 1) & pm;
    for (let ch = 0; ch < 2; ch++) {
      let x = ch ? xR : xL;
      for (let k = 0; k < 4; k++) {
        const buf = this.apBuf[ch][k], p = this.apPos[ch][k], g = this.apG[k >> 1], dl = buf[p], v = x - g * dl;
        x = g * v + dl; buf[p] = v; this.apPos[ch][k] = p + 1 >= this.apLen[ch][k] ? 0 : p + 1;
      }
      if (ch) xR = x * this.inputGain; else xL = x * this.inputGain;
    }
    let oL = 0, oR = 0; const y = this.y, L = this.lines, ls = this.lineSize, lm = this.lineMask, wp = this.writePos;
    for (let i = 0; i < LIGNES; i++) {
      this.delayNow[i] += this.delayStep[i];
      const pos = wp - this.delayNow[i], fl = Math.floor(pos), t = pos - fl, b = i * ls;
      const xm1 = L[b + ((fl - 1) & lm)], x0 = L[b + (fl & lm)], x1 = L[b + ((fl + 1) & lm)], x2 = L[b + ((fl + 2) & lm)];
      const c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
      let v = ((c3 * t + c2) * t + c1) * t + x0;
      const lsv = this.lowState[i], lv = (v - lsv) * this.lowG, lp = lv + lsv; this.lowState[i] = lp + lv;
      v += (this.kLow[i] - 1) * lp;
      const hsv = this.highState[i], hv = (v - hsv) * this.highG, hp = hv + hsv; this.highState[i] = hp + hv;
      v = this.gainMid[i] * (hp + this.kHigh[i] * (v - hp));
      y[i] = v; oL += outSignL[i] * v; oR += outSignR[i] * v;
    }
    for (let hh = 1; hh < LIGNES; hh <<= 1) for (let i = 0; i < LIGNES; i += hh << 1) for (let j = i; j < i + hh; j++) { const a = y[j], bb = y[j + hh]; y[j] = a + bb; y[j + hh] = a - bb; }
    for (let i = 0; i < LIGNES; i++) {
      let w = 0.25 * y[i] + inSignL[i] * xL + inSignR[i] * xR;
      if (this.quantStep > 0) { const d = 0.5 * (this.ditherRng.next() + this.ditherRng.next()); w = this.quantStep * Math.round(w / this.quantStep + d); }
      L[i * ls + wp] = clamp(w, -64, 64);
    }
    this.writePos = (wp + 1) & lm;
    this.oL = oL * this.outScale + erL; this.oR = oR * this.outScale + erR;
  }
}

// Biquad TDF-II deux canaux (passe-bas RBJ) et SVF TPT, comme ccb::detail
class Biquad {
  constructor() { this.b0 = 1; this.b1 = this.b2 = this.a1 = this.a2 = 0; this.s1 = [0, 0]; this.s2 = [0, 0]; }
  reset() { this.s1[0] = this.s1[1] = this.s2[0] = this.s2[1] = 0; }
  lowPass(fs, f, q) { const w = 2 * Math.PI * clamp(f, 5, 0.45 * fs) / fs, c = Math.cos(w), al = Math.sin(w) / (2 * q), a0 = 1 + al; this.b0 = (1 - c) / 2 / a0; this.b1 = (1 - c) / a0; this.b2 = this.b0; this.a1 = -2 * c / a0; this.a2 = (1 - al) / a0; }
  process(x, ch) { const y = this.b0 * x + this.s1[ch]; this.s1[ch] = this.b1 * x - this.a1 * y + this.s2[ch]; this.s2[ch] = this.b2 * x - this.a2 * y; return y; }
}
class Svf {
  constructor() { this.g = 0; this.k = 1.414; this.a1 = 1; this.a2 = 0; this.a3 = 0; this.ic1 = [0, 0]; this.ic2 = [0, 0]; }
  reset() { this.ic1[0] = this.ic1[1] = this.ic2[0] = this.ic2[1] = 0; }
  set(fs, f, q) { const fc = clamp(f, 5, 0.49 * fs); this.g = Math.tan(Math.PI * fc / fs); this.k = 1 / q; this.a1 = 1 / (1 + this.g * (this.g + this.k)); this.a2 = this.g * this.a1; this.a3 = this.g * this.a2; }
  tick(x, ch) { const v3 = x - this.ic2[ch], v1 = this.a1 * this.ic1[ch] + this.a2 * v3, v2 = this.ic2[ch] + this.a2 * this.ic1[ch] + this.a3 * v3; this.ic1[ch] = 2 * v1 - this.ic1[ch]; this.ic2[ch] = 2 * v2 - this.ic2[ch]; this.low = v2; this.high = x - this.k * v1 - v2; }
}
const hermite = (xm1, x0, x1, x2, t) => { const c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1); return ((c3 * t + c2) * t + c1) * t + x0; };

// Pont de frequence du caractere Vintage (anti-repliement Butterworth 8, Hermite vers 24 kHz et retour)
class VintageBridge {
  prepare(hostRate, engineRate) {
    this.step = hostRate / engineRate; this.aaIn = [0, 1, 2, 3].map(() => new Biquad()); this.aaOut = [0, 1, 2, 3].map(() => new Biquad());
    const band = Math.min(9500, 0.42 * Math.min(hostRate, engineRate));
    for (let k = 0; k < 4; k++) { this.aaIn[k].lowPass(hostRate, band, butter8Q[k]); this.aaOut[k].lowPass(hostRate, band, butter8Q[k]); }
    this.inHist = [new Float32Array(4), new Float32Array(4)]; this.outRing = [new Float32Array(4), new Float32Array(4)]; this.reset();
  }
  reset() { this.aaIn.forEach((b) => b.reset()); this.aaOut.forEach((b) => b.reset()); for (let c = 0; c < 2; c++) { this.inHist[c].fill(0); this.outRing[c].fill(0); } this.nextT = 0; this.lastOutT = -1; }
  process(e, inL, inR) {
    for (const b of this.aaIn) { inL = b.process(inL, 0); inR = b.process(inR, 1); }
    for (let c = 0; c < 2; c++) { const h = this.inHist[c]; h[0] = h[1]; h[1] = h[2]; h[2] = h[3]; h[3] = c ? inR : inL; }
    this.nextT -= 1; this.lastOutT -= 1;
    while (this.nextT <= -1) {
      const t = this.nextT + 2, I = this.inHist;
      e.process(hermite(I[0][0], I[0][1], I[0][2], I[0][3], t), hermite(I[1][0], I[1][1], I[1][2], I[1][3], t));
      for (let c = 0; c < 2; c++) { const o = this.outRing[c]; o[0] = o[1]; o[1] = o[2]; o[2] = o[3]; o[3] = c ? e.oR : e.oL; }
      this.lastOutT = this.nextT; this.nextT += this.step;
    }
    const u = clamp((-1 - 2 * this.step - this.lastOutT) / this.step + 2, 0, 1), O = this.outRing;
    let l = hermite(O[0][0], O[0][1], O[0][2], O[0][3], u), r = hermite(O[1][0], O[1][1], O[1][2], O[1][3], u);
    for (const b of this.aaOut) { l = b.process(l, 0); r = b.process(r, 1); }
    this.oL = l; this.oR = r;
  }
}

const softLimit = (x) => { const ax = Math.abs(x); if (ax <= 1) return x; const y = 1 + 0.6 * Math.tanh((ax - 1) / 0.6); return x < 0 ? -y : y; };

// Reglages "en clair" (memes noms et bornes que CCB Reverb)
const REGLAGES = {
  decay: 2.5, size: 0.6, predelayMs: 20, diffusion: 0.75, dampingHz: 6500, bassMult: 1, erLevelDb: -12,
  modDepth: 0.35, modRate: 0.5, focusLowHz: 80, focusHighHz: 14000, width: 1, freeze: false,
  duckAmount: 0, duckReleaseMs: 400, character: 0, outputDb: 0,
};

// Une reverbe complete (Focus -> moteur(s) -> fondu de caractere -> anti-DC -> Width -> ducking), wet seul
class Reverbe {
  constructor(sr) {
    this.sr = sr; this.fs = sr;
    const vRate = Math.min(24000, sr);
    this.engines = [new HallEngine(), new HallEngine()];
    this.engines[0].prepare(sr, false); this.engines[1].prepare(vRate, true);
    this.bridge = new VintageBridge(); this.bridge.prepare(sr, vRate);
    this.focusHp = new Svf(); this.focusLp = new Svf();
    this.duckAtt = 1 - Math.exp(-1 / (0.005 * sr)); this.duckEnvRel = 1 - Math.exp(-1 / (0.06 * sr));
    this.meterRelease = Math.exp(-1 / (0.3 * sr)); this.dcR = Math.exp(-2 * Math.PI * 5 / sr);
    this.s = Object.assign({}, REGLAGES);
    this.widthNow = 1; this.outNow = 1; this.kSm = 1 - Math.exp(-1 / (0.05 * sr / 6));
    this.dcX = [0, 0]; this.dcY = [0, 0]; this.duckEnv = 0; this.duckGain = 1; this.duckRedDb = 0; this.wetPeak = 0;
    this.appliquer(true);
  }
  regler(s) { Object.assign(this.s, s); this.appliquer(false); }
  appliquer(immediat) {
    const s = this.s;
    const t = { decaySeconds: clamp(s.decay, 0.2, 20), size: clamp(s.size, 0, 1), predelayMs: clamp(s.predelayMs, 0, 500), diffusion: clamp(s.diffusion, 0, 1),
      erGain: s.erLevelDb <= -59.95 ? 0 : dbToGain(clamp(s.erLevelDb, -60, 0)), dampingHz: clamp(s.dampingHz, 1000, 20000), bassMult: clamp(s.bassMult, 0.5, 2),
      modDepth: clamp(s.modDepth, 0, 1), modRate: clamp(s.modRate, 0.05, 5), freeze: !!s.freeze };
    this.engines[0].setTargets(t); this.engines[1].setTargets(Object.assign({}, t));
    this.focusLowTarget = clamp(s.focusLowHz, 20, 2000); this.focusHighTarget = clamp(s.focusHighHz, 1000, 20000);
    this.duckAmountNow = clamp(s.duckAmount, 0, 1); this.duckReleaseSecs = clamp(s.duckReleaseMs * 0.001, 0.05, 2);
    this.widthT = clamp(s.width, 0, 1.5); this.outT = dbToGain(clamp(s.outputDb, -24, 12));
    const c = s.character ? 1 : 0;
    if (immediat) {
      for (const e of this.engines) e.snapToTargets();
      this.charFrom = this.charTo = c; this.charFade = 1; this.focusLowNow = this.focusLowTarget; this.focusHighNow = this.focusHighTarget;
      this.widthNow = this.widthT; this.outNow = this.outT; this.majFocus(true);
    } else if (c !== this.charTo && this.charFade >= 1) {
      this.charFrom = this.charTo; this.charTo = c; this.charFade = 0;
      const e = this.engines[c]; if (!e.clear) e.reset(); e.snapToTargets(); if (c === 1) this.bridge.reset();
    }
  }
  majFocus(immediat) {
    if (!immediat) {
      const k = 1 - Math.exp(-32 / (0.06 * this.fs));
      this.focusLowNow = Math.exp(Math.log(this.focusLowNow) + (Math.log(this.focusLowTarget) - Math.log(this.focusLowNow)) * k);
      this.focusHighNow = Math.exp(Math.log(this.focusHighNow) + (Math.log(this.focusHighTarget) - Math.log(this.focusHighNow)) * k);
    }
    this.focusHp.set(this.sr, this.focusLowNow, 0.70710678); this.focusLp.set(this.sr, this.focusHighNow, 0.70710678);
  }
  moteur(i, l, r) { if (i === 0) { this.engines[0].process(l, r); this.wL = this.engines[0].oL; this.wR = this.engines[0].oR; } else { this.bridge.process(this.engines[1], l, r); this.wL = this.bridge.oL; this.wR = this.bridge.oR; } }
  // bloc : entree inL/inR (Float32Array), sortie ajoutee dans outL/outR avec les gains gl/gr (placement post-pan)
  bloc(inL, inR, outL, outR, n, gl, gr) {
    const charInc = 1 / (0.3 * this.fs);
    for (let start = 0; start < n; start += 32) {
      const m = Math.min(32, n - start);
      this.majFocus(false);
      let red = 0;
      if (this.duckAmountNow > 0) { const envDb = 20 * Math.log10(this.duckEnv + 1e-9), x = clamp((envDb + 50) / 32, 0, 1); red = 30 * this.duckAmountNow * x; }
      const tau = red > this.duckRedDb ? 0.02 : this.duckReleaseSecs / 3;
      this.duckRedDb += (red - this.duckRedDb) * (1 - Math.exp(-m / (tau * this.fs)));
      const duckTarget = dbToGain(-this.duckRedDb), duckStep = (duckTarget - this.duckGain) / m;
      for (let i = start; i < start + m; i++) {
        const xl = inL[i], xr = inR[i];
        this.focusHp.tick(xl, 0); this.focusLp.tick(this.focusHp.high, 0); const fL = this.focusLp.low;
        this.focusHp.tick(xr, 1); this.focusLp.tick(this.focusHp.high, 1); const fR = this.focusLp.low;
        this.moteur(this.charTo, fL, fR); let wL = this.wL, wR = this.wR;
        if (this.charFade < 1) {
          this.moteur(this.charFrom, fL, fR);
          const a = Math.sin(this.charFade * Math.PI / 2), b = Math.cos(this.charFade * Math.PI / 2);
          wL = b * this.wL + a * wL; wR = b * this.wR + a * wR; this.charFade = Math.min(1, this.charFade + charInc);
        }
        const dL = wL - this.dcX[0] + this.dcR * this.dcY[0]; this.dcX[0] = wL; this.dcY[0] = dL;
        const dR = wR - this.dcX[1] + this.dcR * this.dcY[1]; this.dcX[1] = wR; this.dcY[1] = dR;
        this.widthNow += (this.widthT - this.widthNow) * this.kSm; this.outNow += (this.outT - this.outNow) * this.kSm;
        const mid = 0.5 * (dL + dR), side = 0.5 * (dL - dR) * this.widthNow;
        this.duckGain += duckStep;
        const eL = softLimit((mid + side) * this.duckGain) * this.outNow, eR = softLimit((mid - side) * this.duckGain) * this.outNow;
        outL[i] += eL * gl; outR[i] += eR * gr;
        const e = Math.max(Math.abs(xl), Math.abs(xr));
        this.duckEnv += (e > this.duckEnv ? this.duckAtt : this.duckEnvRel) * (e - this.duckEnv);
        this.wetPeak = Math.max(Math.max(Math.abs(eL), Math.abs(eR)), this.wetPeak * this.meterRelease);
      }
      this.duckGain = duckTarget;
    }
  }
  get freeze() { return this.engines[this.charTo].freezeAmt; }
}

// Reponse (dB) du Focus (Butterworth 12 dB/oct passe-haut x passe-bas), pour l'ecran
function focusResponseDb(f, lo, hi) { const a = Math.pow(f / Math.max(1, lo), 4), b = Math.pow(f / Math.max(1, hi), 4); return 10 * Math.log10(Math.max(1e-12, (a / (1 + a)) * (1 / (1 + b)))); }

const NV = 5;   // entrees : 4 harmonies + la lead
// Banc a 5 entrees (4 voix d'harmonie + la lead) : PRE PAN = une reverbe commune, POST PAN = une reverbe par voix
class BancReverbe {
  constructor(sr) { this.sr = sr; this.rev = Array.from({ length: NV }, () => new Reverbe(sr)); this.postPan = false; this.pans = new Array(NV).fill(0); this.gp = Array.from({ length: NV }, () => [1, 1]); this.tmpL = new Float32Array(128); this.tmpR = new Float32Array(128); }
  regler(s) { if ('postPan' in s) { if (!!s.postPan !== this.postPan) { this.postPan = !!s.postPan; } } if (s.pans) for (let v = 0; v < NV; v++) this.pans[v] = typeof s.pans[v] === 'number' ? s.pans[v] : 0; if (s.reglages) for (const r of this.rev) r.regler(s.reglages); }
  // entrees : [[L, R] x 5] (4 harmonies + la lead de DrozVox) ; sortie [L, R]
  bloc(entrees, outL, outR, n) {
    outL.fill(0, 0, n); outR.fill(0, 0, n);
    if (this.tmpL.length < n) { this.tmpL = new Float32Array(n); this.tmpR = new Float32Array(n); }
    if (!this.postPan) {
      const L = this.tmpL, R = this.tmpR; L.fill(0, 0, n); R.fill(0, 0, n);
      for (const e of entrees) if (e) for (let i = 0; i < n; i++) { L[i] += e[0][i]; R[i] += e[1][i]; }
      this.rev[0].bloc(L, R, outL, outR, n, 1, 1);
    } else {
      for (let v = 0; v < NV; v++) {
        const e = entrees[v]; if (!e) continue;
        const p = clamp(this.pans[v], -1, 1), g = this.gp[v], gl = p > 0 ? 1 - p : 1, gr = p < 0 ? 1 + p : 1;   // balance : la reverbe suit le pan de sa voix
        this.rev[v].bloc(e[0], e[1], outL, outR, n, gl, gr); g[0] = gl; g[1] = gr;
      }
    }
  }
  mesures() { const r = this.postPan ? this.rev : [this.rev[0]]; return { wet: Math.max(...r.map((x) => x.wetPeak)), freeze: r[0].freeze }; }
}

const api = { HallEngine, Reverbe, BancReverbe, REGLAGES, focusResponseDb };
if (typeof registerProcessor === 'function') {
  class DrozReverbe extends AudioWorkletProcessor {
    constructor(options) {
      super(); this.banc = new BancReverbe(sampleRate); this.compte = 0;
      if (options && options.processorOptions) this.banc.regler(options.processorOptions);   // reglages des le depart (export identique)
      // reglages deja connus a la creation : pas de glissement au demarrage
      for (const r of this.banc.rev) r.appliquer(true);
      this.port.onmessage = (e) => this.banc.regler(e.data);
    }
    process(inputs, outputs) {
      const out = outputs[0], n = out[0].length, ent = [];
      for (let v = 0; v < NV; v++) { const x = inputs[v]; if (x && x.length) ent.push([x[0], x[1] || x[0]]); else ent.push(null); }
      this.banc.bloc(ent, out[0], out[1] || out[0], n);
      if ((this.compte += n) >= 1536) { this.compte = 0; this.port.postMessage(this.banc.mesures()); }
      return true;
    }
  }
  registerProcessor('droz-reverbe', DrozReverbe);
} else if (typeof module !== 'undefined' && module.exports) module.exports = api;
else if (typeof window !== 'undefined') window.DrozReverbe = api;
})();
