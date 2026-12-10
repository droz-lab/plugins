// Fractaliseur : moteur de rendu hors temps reel (prototype).
// Chaque etage reprend le rendu precedent : retourner (option), effet a queue,
// rendu complet avec la queue, retourner (option), emboiter avec ce qui existe.
// Tout est deterministe : meme recette + meme graine = meme son.
// Le code est enveloppe dans une fonction pour tourner aussi dans un Worker
// cree depuis un Blob (marche en file:// et dans un artifact).
function drozFractalDSP () {
'use strict';
const SR = 44100;

// ---------- outils ----------
function rng (seed) {
  let a = (seed >>> 0) || 1;
  return () => {
    a = (a + 0x6D2B79F5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}
function buf (n) { n = Math.max(1, Math.round(n)); return { L: new Float32Array(n), R: new Float32Array(n) }; }
function len (b) { return b.L.length; }
function reverse (b) {
  const n = len(b), o = buf(n);
  for (let i = 0; i < n; i++) { o.L[i] = b.L[n - 1 - i]; o.R[i] = b.R[n - 1 - i]; }
  return o;
}
function slice (b, s, e) { return { L: b.L.slice(s, e), R: b.R.slice(s, e) }; }
function pow2 (n) { let p = 1; while (p < n) p <<= 1; return p; }
function coef (hz) { return 1 - Math.exp(-2 * Math.PI * Math.min(hz, SR * 0.45) / SR); }
function fadeIn (b, n) { n = Math.min(n, len(b)); for (let i = 0; i < n; i++) { const g = i / n; b.L[i] *= g; b.R[i] *= g; } }
function fadeOut (b, n) { const N = len(b); n = Math.min(n, N); for (let i = 0; i < n; i++) { const g = i / n; b.L[N - 1 - i] *= g; b.R[N - 1 - i] *= g; } }
function peak (b) { let p = 0; for (let i = 0; i < len(b); i++) { const a = Math.abs(b.L[i]), c = Math.abs(b.R[i]); if (a > p) p = a; if (c > p) p = c; } return p; }
function clean (b) { // aucune valeur non finie ne sort
  for (let i = 0; i < len(b); i++) { if (!Number.isFinite(b.L[i])) b.L[i] = 0; if (!Number.isFinite(b.R[i])) b.R[i] = 0; }
  return b;
}
// Coupe la fin de queue quand elle passe sous le seuil (dB sous le pic), garde au moins minLen.
// Sans ca, une queue retournee commence par des secondes inaudibles.
function trimTail (b, minLen, db) {
  const thr = Math.max(1e-5, peak(b) * Math.pow(10, -db / 20)), blk = 256;
  let n = len(b);
  while (n - blk > minLen) {
    let m = 0;
    for (let i = n - blk; i < n; i++) { const a = Math.abs(b.L[i]) + Math.abs(b.R[i]); if (a > m) m = a; }
    if (m > thr) break;
    n -= blk;
  }
  const o = slice(b, 0, n);
  if (n > minLen) fadeOut(o, Math.min(n - minLen, 4410));
  return o;
}
// Lecture interpolee dans un tampon circulaire.
function readRing (ring, mask, pos) {
  const i = Math.floor(pos), f = pos - i;
  const a = ring[i & mask], c = ring[(i + 1) & mask];
  return a + (c - a) * f;
}
function readLin (arr, pos) {
  const i = Math.floor(pos);
  if (i < 0 || i >= arr.length - 1) return 0;
  const f = pos - i;
  return arr[i] + (arr[i + 1] - arr[i]) * f;
}
// Marche aleatoire lissee, semee : pour le "hasard" des effets.
function drift (r, rate) {
  let v = 0, target = 0, cnt = 0;
  return () => {
    if (--cnt <= 0) { target = r() * 2 - 1; cnt = rate; }
    v += (target - v) * (4 / rate);
    return v;
  };
}

// ---------- effets a queue ----------
// Chacun recoit le son x et rend SEULEMENT l'effet (mouille), queue comprise.

function pingpong (x, p, r) {
  const N = len(x), d0 = p.time * SR / 1000, dmax = d0 * Math.max(1, p.accel) * (1 + p.jitter * 0.3);
  const fb = Math.min(0.95, p.fb / 100);
  const T = Math.min(20 * SR, Math.ceil(dmax * (Math.log(0.001) / Math.log(Math.max(0.05, fb)) + 1)));
  const M = N + T, o = buf(M), size = pow2(dmax + 8), mask = size - 1;
  const bl = new Float32Array(size), br = new Float32Array(size);
  const a = coef(p.damp), ah = coef(60), dr = drift(r, Math.max(64, Math.round(d0)));
  let lpL = 0, lpR = 0, hpL = 0, hpR = 0, w = 0;
  const lnA = Math.log(p.accel);
  for (let i = 0; i < M; i++) {
    const d = d0 * Math.exp(lnA * i / M) * (1 + p.jitter / 100 * 0.3 * dr());
    const dl = readRing(bl, mask, w - d), drr = readRing(br, mask, w - d);
    const xin = i < N ? (x.L[i] + x.R[i]) * 0.5 : 0;
    lpL += a * (drr - lpL); hpL += ah * (lpL - hpL);
    lpR += a * (dl - lpR); hpR += ah * (lpR - hpR);
    bl[w & mask] = xin + (lpL - hpL) * fb;
    br[w & mask] = (lpR - hpR) * fb;
    o.L[i] = dl; o.R[i] = drr;
    w++;
  }
  return o;
}

function reverb (x, p, r) {
  const N = len(x), pre = Math.round(p.pre * SR / 1000);
  const T = Math.ceil(p.decay * 1.2 * SR) + pre, M = N + T, o = buf(M);
  const base = [1117, 1361, 1597, 1847, 2083, 2333, 2579, 2797];
  const L = base.map(b => Math.max(64, Math.round(b * p.size)));
  const lines = L.map(n => new Float32Array(n)), idx = L.map(() => 0);
  const g = L.map(n => Math.pow(10, -3 * n / (SR * p.decay)));
  const lp = new Float32Array(8), a = coef(p.damp);
  const apL = [142, 107, 379, 277], apR = [151, 113, 397, 263];
  const mkAp = ls => ls.map(n => ({ b: new Float32Array(n), i: 0 }));
  const aL = mkAp(apL), aR = mkAp(apR);
  const ap = (list, v) => { for (const q of list) { const d = q.b[q.i]; const s = v + 0.7 * d; q.b[q.i] = s; v = d - 0.7 * s; q.i = (q.i + 1) % q.b.length; } return v; };
  const y = new Float32Array(8), wdt = p.width / 100;
  for (let i = 0; i < M; i++) {
    const j = i - pre;
    let inL = j >= 0 && j < N ? x.L[j] : 0, inR = j >= 0 && j < N ? x.R[j] : 0;
    inL = ap(aL, inL); inR = ap(aR, inR);
    for (let k = 0; k < 8; k++) y[k] = lines[k][idx[k]];
    // Hadamard 8
    for (let h = 1; h < 8; h <<= 1)
      for (let s = 0; s < 8; s += h << 1)
        for (let k = s; k < s + h; k++) { const u = y[k], v = y[k + h]; y[k] = u + v; y[k + h] = u - v; }
    let oL = 0, oR = 0;
    for (let k = 0; k < 8; k++) {
      const out = lines[k][idx[k]];
      if (k & 1) oR += out; else oL += out;
      const v = y[k] * 0.35355339 * g[k];
      lp[k] += a * (v - lp[k]);
      lines[k][idx[k]] = lp[k] + (k < 4 ? inL : inR) * 0.5;
      if (++idx[k] >= L[k]) idx[k] = 0;
    }
    const m = (oL + oR) * 0.5, s = (oL - oR) * 0.5 * wdt;
    o.L[i] = (m + s) * 0.5; o.R[i] = (m - s) * 0.5;
  }
  return o;
}

function spirale (x, p, r) {
  const N = len(x), ratio = Math.pow(2, p.pitch / 12), fb = p.fb / 100, follow = p.follow / 100;
  const parts = []; let off = 0, end = 0;
  for (let k = 1; k <= p.count; k++) {
    off += p.time * SR / 1000 * Math.pow(ratio, -(k - 1) * follow);
    const jit = (r() * 2 - 1) * p.jitter / 100;
    const speed = Math.pow(ratio, k) * Math.pow(2, jit / 12);
    const n = Math.floor(N / speed);
    if (n < 64 || n > 30 * SR) continue;
    parts.push({ off: Math.round(off), speed, n, g: Math.pow(fb, k), side: k & 1 ? 1 : -1 });
    end = Math.max(end, Math.round(off) + n);
  }
  const o = buf(Math.max(N, end) + 1);
  for (const q of parts) {
    const gl = q.g * (1 - 0.6 * Math.max(0, q.side)), gr = q.g * (1 - 0.6 * Math.max(0, -q.side));
    const f = Math.min(88, q.n >> 1);
    for (let j = 0; j < q.n; j++) {
      const s = j * q.speed, e = j < f ? j / f : (q.n - j < f ? (q.n - j) / f : 1);
      o.L[q.off + j] += readLin(x.L, s) * gl * e;
      o.R[q.off + j] += readLin(x.R, s) * gr * e;
    }
  }
  return o;
}

function bande (x, p, r) {
  const N = len(x), d0 = p.time * SR / 1000, fb = Math.min(0.98, p.fb / 100);
  const T = Math.min(20 * SR, Math.ceil(d0 * 1.1 * (Math.log(0.001) / Math.log(Math.max(0.05, fb)) + 1)));
  const M = N + T, o = buf(M), size = pow2(d0 * 1.2 + 16), mask = size - 1;
  const bl = new Float32Array(size), br = new Float32Array(size);
  const a = coef(p.tone), ah = coef(120), drv = p.drive, dr = drift(r, 4000), wow = p.wow / 100;
  const sat = v => Math.tanh(v * drv) / drv;
  let lpL = 0, lpR = 0, hpL = 0, hpR = 0, w = 0;
  for (let i = 0; i < M; i++) {
    const mod = 1 + wow * (0.006 * Math.sin(2 * Math.PI * 0.55 * i / SR) + 0.004 * dr());
    const dl = readRing(bl, mask, w - d0 * mod), drr = readRing(br, mask, w - d0 * 1.031 * mod);
    lpL += a * (dl - lpL); hpL += ah * (lpL - hpL);
    lpR += a * (drr - lpR); hpR += ah * (lpR - hpR);
    const xl = i < N ? x.L[i] : 0, xr = i < N ? x.R[i] : 0;
    bl[w & mask] = xl + sat(lpL - hpL) * fb;
    br[w & mask] = xr + sat(lpR - hpR) * fb;
    o.L[i] = dl; o.R[i] = drr;
    w++;
  }
  return o;
}

const ACCORDS = [[0], [0, 7], [0, 12], [0, 3, 7], [0, 4, 7], [0, 7, 14, 19]];
function resonateur (x, p, r) {
  const N = len(x), T = Math.ceil(p.decay * 1.1 * SR), M = N + T, o = buf(M);
  const iv = ACCORDS[Math.round(p.chord)] || [0];
  const a = coef(p.bright), det = p.spread / 100 * 0.006;
  const voices = [];
  for (const n of iv) for (const ch of [0, 1]) {
    const f = 440 * Math.pow(2, (p.note + n - 69) / 12) * (ch ? 1 + det : 1 - det);
    const D = SR / f, size = pow2(D + 4);
    voices.push({ ch, D, ring: new Float32Array(size), mask: size - 1, g: Math.pow(10, -3 / (f * p.decay)), lp: 0, w: 0 });
  }
  const norm = 0.12 / Math.sqrt(iv.length);
  for (let i = 0; i < M; i++) {
    const xl = i < N ? x.L[i] * norm : 0, xr = i < N ? x.R[i] * norm : 0;
    let oL = 0, oR = 0;
    for (const v of voices) {
      const y = readRing(v.ring, v.mask, v.w - v.D);
      v.lp += a * (y - v.lp);
      v.ring[v.w & v.mask] = (v.ch ? xr : xl) + v.g * v.lp;
      v.w++;
      if (v.ch) oR += y; else oL += y;
    }
    o.L[i] = oL; o.R[i] = oR;
  }
  return o;
}

function nuage (x, p, r) {
  const N = len(x), T = Math.ceil(p.tail * SR), M = N + T, o = buf(M);
  const gs = Math.max(16, Math.round(p.size * SR / 1000)), spread = p.spread * SR;
  const count = Math.round(p.density * M / SR);
  const norm = 1 / Math.sqrt(Math.max(1, p.density * p.size / 1000));
  for (let k = 0; k < count; k++) {
    const t = Math.floor(r() * M);
    let src = t - r() * spread; if (src > N - 1) src = r() * (N - 1); if (src < 0) src = r() * Math.min(N - 1, spread);
    let semis = (r() * 2 - 1) * p.pitch; if (p.oct >= 0.5) semis = Math.round(semis / 12) * 12;
    const speed = Math.pow(2, semis / 12), pan = r();
    const amp = (t < N ? 1 : Math.pow(0.001, (t - N) / T)) * norm;
    const gl = amp * Math.sqrt(1 - pan), gr = amp * Math.sqrt(pan);
    for (let j = 0; j < gs && t + j < M; j++) {
      const s = src + j * speed; if (s >= N - 1) break;
      const w = Math.sin(Math.PI * j / gs); const e = w * w;
      o.L[t + j] += readLin(x.L, s) * gl * e;
      o.R[t + j] += readLin(x.R, s) * gr * e;
    }
  }
  return o;
}

const FX = { pingpong, reverb, spirale, bande, resonateur, nuage };

// Reglages : [id, libelle, min, max, defaut, pas, unite, log, info-bulle]
const SPEC = {
  pingpong: { nom: 'Ping-pong', p: [
    ['time', 'Temps', 20, 1000, 190, 1, 'ms', 1, 'Temps entre deux echos au depart.'],
    ['fb', 'Retour', 0, 95, 60, 1, '%', 0, 'Longueur de la trainee.'],
    ['accel', 'Accélère', 0.25, 4, 0.6, 0.01, '×', 1, 'Temps de fin divise par temps de debut : sous 1, les echos se resserrent.'],
    ['damp', 'Couleur', 500, 16000, 6000, 1, 'Hz', 1, 'Coupe les aigus a chaque echo.'],
    ['jitter', 'Hasard', 0, 100, 0, 1, '%', 0, 'Le temps des echos derive au hasard (seme).']] },
  reverb: { nom: 'Réverb longue', p: [
    ['decay', 'Durée', 0.5, 20, 3.5, 0.1, 's', 1, 'Temps pour descendre de 60 dB.'],
    ['size', 'Taille', 0.3, 2, 1.2, 0.01, '×', 0, 'Taille de la piece : grain de la queue.'],
    ['damp', 'Couleur', 1000, 16000, 7000, 1, 'Hz', 1, 'Amorti des aigus dans la queue.'],
    ['pre', 'Pré-délai', 0, 200, 10, 1, 'ms', 0, 'Attente avant la queue.'],
    ['width', 'Largeur', 0, 100, 100, 1, '%', 0, 'Largeur stereo de la queue.']] },
  spirale: { nom: 'Spirale', p: [
    ['time', 'Écart', 20, 800, 150, 1, 'ms', 1, 'Ecart entre deux copies.'],
    ['count', 'Copies', 2, 12, 6, 1, '', 0, 'Nombre de copies.'],
    ['pitch', 'Hauteur', -12, 12, 12, 1, 'dt', 0, 'Chaque copie monte (ou descend) de tant de demi-tons, en accelerant.'],
    ['fb', 'Retour', 30, 100, 75, 1, '%', 0, 'Niveau de chaque copie par rapport a la precedente.'],
    ['follow', 'Resserre', 0, 100, 100, 1, '%', 0, 'Les ecarts suivent la vitesse : la spirale se resserre.'],
    ['jitter', 'Hasard', 0, 100, 0, 1, '%', 0, 'Desaccord aleatoire de chaque copie (seme).']] },
  bande: { nom: 'Écho à bande', p: [
    ['time', 'Temps', 40, 1200, 280, 1, 'ms', 1, 'Temps de l echo.'],
    ['fb', 'Retour', 0, 98, 55, 1, '%', 0, 'Longueur de la trainee.'],
    ['wow', 'Pleurage', 0, 100, 35, 1, '%', 0, 'Vitesse de bande instable.'],
    ['drive', 'Saturation', 1, 10, 3, 0.1, '×', 0, 'Sature un peu plus a chaque passage.'],
    ['tone', 'Couleur', 800, 12000, 3500, 1, 'Hz', 1, 'Coupe les aigus a chaque passage.']] },
  resonateur: { nom: 'Résonateur', p: [
    ['note', 'Note', 24, 84, 48, 1, 'note', 0, 'Note de la resonance.'],
    ['chord', 'Accord', 0, 5, 1, 1, 'accord', 0, 'Unisson, quinte, octave, mineur, majeur, empilement.'],
    ['decay', 'Durée', 0.3, 15, 4, 0.1, 's', 1, 'Duree de la resonance.'],
    ['bright', 'Brillance', 1000, 16000, 6000, 1, 'Hz', 1, 'Aigus gardes dans la resonance.'],
    ['spread', 'Écart', 0, 100, 30, 1, '%', 0, 'Desaccord gauche/droite.']] },
  nuage: { nom: 'Nuage', p: [
    ['density', 'Densité', 5, 200, 60, 1, '/s', 1, 'Grains par seconde.'],
    ['size', 'Grain', 10, 400, 90, 1, 'ms', 1, 'Longueur d un grain.'],
    ['spread', 'Étalement', 0, 4, 1, 0.01, 's', 0, 'Distance a laquelle un grain va chercher le son.'],
    ['pitch', 'Hauteur', 0, 24, 12, 1, 'dt', 0, 'Ecart de hauteur maximum des grains.'],
    ['tail', 'Traîne', 0.5, 10, 3, 0.1, 's', 1, 'Duree du nuage apres le son.'],
    ['oct', 'Octaves', 0, 1, 1, 1, 'oui', 0, 'Hauteurs arrondies aux octaves.']] }
};
const PLACES = { suite: 'À la suite', avant: 'Avant', dessus: 'Par-dessus', remplace: 'Remplace' };

function defaults (type) { const o = {}; for (const q of SPEC[type].p) o[q[0]] = q[4]; return o; }
function stageDefaults (type) { return { on: 1, type, p: defaults(type), pre: 1, post: 1, place: 'suite', dry: 0, wet: 100, gain: 0, overlap: 0 }; }

// ---------- un etage ----------
function stage (C, st, seed) {
  const r = rng(seed);
  const a = st.pre ? reverse(C) : C;
  let w = clean(FX[st.type](a, st.p, r));
  w = trimTail(w, len(a), st.floor || 45);
  const M = len(w), m = buf(M), dry = st.dry / 100, wet = st.wet / 100 * Math.pow(10, st.gain / 20);
  const na = len(a);
  for (let i = 0; i < M; i++) {
    m.L[i] = w.L[i] * wet + (i < na ? a.L[i] * dry * Math.pow(10, st.gain / 20) : 0);
    m.R[i] = w.R[i] * wet + (i < na ? a.R[i] * dry * Math.pow(10, st.gain / 20) : 0);
  }
  const b = st.post ? reverse(m) : m;
  fadeIn(b, 220);
  return b;
}

function place (C, segs, b, st, k) {
  const nc = len(C), nb = len(b), ov = Math.min(Math.round(st.overlap * SR / 1000), nc, nb);
  let o, at, cAt;
  if (st.place === 'remplace') return { o: b, segs: [{ s: 0, e: nb, k }] };
  if (st.place === 'suite') { o = buf(nc + nb - ov); cAt = 0; at = nc - ov; }
  else if (st.place === 'avant') { o = buf(nc + nb - ov); at = 0; cAt = nb - ov; }
  else { // par-dessus : cale sur la fin si l'etage finit retourne, sinon sur le debut
    const n = Math.max(nc, nb); o = buf(n);
    if (st.post) { cAt = n - nc; at = n - nb; } else { cAt = 0; at = 0; }
  }
  o.L.set(C.L, cAt); o.R.set(C.R, cAt);
  for (let i = 0; i < nb; i++) { o.L[at + i] += b.L[i]; o.R[at + i] += b.R[i]; }
  const ns = segs.map(q => ({ s: q.s + cAt, e: q.e + cAt, k: q.k }));
  ns.push({ s: at, e: at + nb, k });
  return { o, segs: ns };
}

// ---------- recette complete ----------
function render (rec) {
  let C = { L: Float32Array.from(rec.source.L), R: Float32Array.from(rec.source.R) };
  let segs = [{ s: 0, e: len(C), k: -1 }];
  const maxN = Math.round((rec.maxLen || 16) * SR), snaps = [];
  rec.stages.forEach((st, k) => {
    if (!st.on || !FX[st.type]) { snaps.push(null); return; }
    const b = stage(C, Object.assign({}, st, { floor: rec.floor || 45 }), (rec.seed * 7919 + k * 104729) >>> 0);
    const res = place(C, segs, b, st, k);
    C = res.o; segs = res.segs;
    if (len(C) > maxN) { // trop long : on garde la fin (c'est la que tombe le drop)
      const cut = len(C) - maxN;
      C = slice(C, cut, len(C)); fadeIn(C, 2205);
      segs = segs.map(q => ({ s: Math.max(0, q.s - cut), e: q.e - cut, k: q.k })).filter(q => q.e > 0);
    }
    // garde-fou de niveau entre les etages
    const pk = peak(C); if (pk > 4) { const g = 4 / pk; for (let i = 0; i < len(C); i++) { C.L[i] *= g; C.R[i] *= g; } }
    snaps.push(normalize({ L: C.L.slice(), R: C.R.slice() }));
  });
  return { out: normalize(C), segs, snaps };
}
function normalize (b) {
  clean(b);
  const pk = peak(b); if (pk < 1e-9) return b;
  const g = 0.891 / pk; // -1 dBFS
  for (let i = 0; i < len(b); i++) { b.L[i] *= g; b.R[i] *= g; }
  return b;
}

// ---------- recette au hasard (semee) ----------
function randomRecipe (seed) {
  const r = rng(seed * 2654435761 >>> 0);
  const pick = (arr, wts) => { let s = 0; const t = r() * wts.reduce((u, v) => u + v, 0); for (let i = 0; i < arr.length; i++) { s += wts[i]; if (t < s) return arr[i]; } return arr[arr.length - 1]; };
  const types = ['pingpong', 'reverb', 'spirale', 'bande', 'resonateur', 'nuage'];
  const n = 2 + Math.floor(r() * 4), stages = [];
  for (let k = 0; k < n; k++) {
    const type = k === 0 ? pick(types, [4, 1, 2, 2, 1, 1]) : pick(types, [2, 4, 2, 2, 1, 2]);
    const st = stageDefaults(type);
    for (const q of SPEC[type].p) {
      const [id, , lo, hi, , step, , lg] = q;
      // on reste dans le tiers central de la plage, pour des surprises jouables
      const u = 0.15 + r() * 0.7;
      let v = lg ? lo * Math.pow(hi / lo, u) : lo + (hi - lo) * u;
      v = Math.round(v / step) * step; st.p[id] = +v.toFixed(3);
    }
    if (type === 'reverb') st.p.decay = Math.min(st.p.decay, 10);
    if (type === 'spirale') st.p.pitch = pick([12, 7, 5, -12, 19 - 7], [4, 2, 1, 1, 1]);
    st.pre = r() < 0.5 ? 1 : 0; st.post = r() < 0.75 ? 1 : 0;
    st.place = k === 0 ? pick(['remplace', 'dessus'], [2, 1]) : pick(['suite', 'avant', 'dessus', 'remplace'], [5, 2, 2, 1]);
    st.dry = st.place === 'remplace' ? 70 + Math.round(r() * 30) : Math.round(r() * 30);
    st.wet = 60 + Math.round(r() * 40);
    st.gain = -Math.round(r() * 6);
    stages.push(st);
  }
  return stages;
}

function defaultRecipe () {
  const a = stageDefaults('pingpong'); a.pre = 1; a.post = 0; a.place = 'remplace'; a.dry = 100; a.wet = 80;
  const b = stageDefaults('reverb'); b.pre = 0; b.post = 1; b.place = 'suite'; b.dry = 0; b.wet = 100;
  const c = stageDefaults('bande'); c.pre = 0; c.post = 1; c.place = 'suite'; c.dry = 0; c.wet = 100; c.gain = -3;
  return [a, b, c];
}

// ---------- sons de test (semes) ----------
function testSound (name) {
  const r = rng(12345);
  if (name === 'accord') {
    const n = Math.round(1.2 * SR), o = buf(n), fs = [220, 261.63, 329.63];
    let lp = 0, lp2 = 0;
    for (let i = 0; i < n; i++) {
      const t = i / SR; let v = 0;
      fs.forEach((f, j) => { for (const d of [-0.004, 0.004]) v += ((t * f * (1 + d) + j * 0.3) % 1) * 2 - 1; });
      const env = Math.min(1, t * 200) * Math.exp(-t * 2.2), a = coef(300 + 5000 * Math.exp(-t * 4));
      lp += a * (v - lp); lp2 += a * (lp - lp2);
      o.L[i] = o.R[i] = lp2 * env * 0.15;
    }
    return o;
  }
  if (name === 'voix') {
    const n = Math.round(0.9 * SR), o = buf(n), F = [[800, 80, 1], [1150, 90, 0.5], [2900, 120, 0.25]];
    const st = F.map(() => [0, 0]); let ph = 0;
    for (let i = 0; i < n; i++) {
      const t = i / SR, f0 = 140 * (1 + 0.012 * Math.sin(2 * Math.PI * 5.5 * t));
      ph += f0 / SR; let src = 0; if (ph >= 1) { ph -= 1; src = 1; }
      src += (r() - 0.5) * 0.02;
      let v = 0;
      F.forEach(([f, bw, g], j) => { // resonateur a deux poles
        const R = Math.exp(-Math.PI * bw / SR), c = 2 * R * Math.cos(2 * Math.PI * f / SR);
        const y = src + c * st[j][0] - R * R * st[j][1]; st[j][1] = st[j][0]; st[j][0] = y; v += y * g;
      });
      const env = Math.min(1, t * 30) * Math.min(1, (0.9 - t) * 12);
      o.L[i] = o.R[i] = v * env * 0.02;
    }
    return o;
  }
  if (name === 'pluck') {
    const n = Math.round(1.0 * SR), o = buf(n), D = Math.round(SR / 330), ring = new Float32Array(D);
    for (let i = 0; i < D; i++) ring[i] = r() * 2 - 1;
    let prev = 0;
    for (let i = 0; i < n; i++) { const j = i % D, v = ring[j]; ring[j] = 0.996 * 0.5 * (v + prev); prev = v; o.L[i] = o.R[i] = v * 0.5; }
    return o;
  }
  // 'coup' : une caisse claire synthetique
  const n = Math.round(0.4 * SR), o = buf(n); let bp = 0, bp2 = 0, ph = 0;
  for (let i = 0; i < n; i++) {
    const t = i / SR, f = 60 + 120 * Math.exp(-t * 30); ph += f / SR;
    const nz = r() * 2 - 1; bp += coef(5000) * (nz - bp); bp2 += coef(1200) * (bp - bp2);
    const v = Math.sin(2 * Math.PI * ph) * Math.exp(-t * 18) * 0.8 + (bp - bp2) * Math.exp(-t * 14) * 1.6;
    o.L[i] = o.R[i] = Math.tanh(v) * 0.8;
  }
  return o;
}

return { SR, SPEC, PLACES, ACCORDS, render, randomRecipe, defaultRecipe, stageDefaults, testSound, rng };
}

// Worker : recoit une recette, renvoie le rendu.
if (typeof self !== 'undefined' && typeof window === 'undefined' && typeof module === 'undefined') {
  const D = drozFractalDSP();
  self.onmessage = e => {
    const t0 = Date.now();
    const res = D.render(e.data.rec);
    const tr = [res.out.L.buffer, res.out.R.buffer];
    res.snaps.forEach(s => { if (s) tr.push(s.L.buffer, s.R.buffer); });
    self.postMessage({ id: e.data.id, out: res.out, segs: res.segs, snaps: res.snaps, ms: Date.now() - t0 }, tr);
  };
}
if (typeof module !== 'undefined') module.exports = drozFractalDSP;
