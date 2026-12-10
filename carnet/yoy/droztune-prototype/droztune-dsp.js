// DrozTune, moteur du prototype (navigateur et node).
// Chaine : detection de hauteur (YIN sur signal decime, affinee a pleine frequence)
//          -> choix de la note cible dans la gamme (avec hysteresis)
//          -> courbe de correction lissee (Vitesse), vibrato garde (Vibrato), dosage (Force)
//          -> transposition TD-PSOLA (grains synchrones de la periode : les formants restent en place).
// Tout est causal avec une petite avance (fenetre d'analyse + 2 periodes) : transposable tel quel en plugin.
(function (racine) {
'use strict';

const NOTES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
const NOTES_FR = ['Do', 'Do#', 'Re', 'Mib', 'Mi', 'Fa', 'Fa#', 'Sol', 'Sol#', 'La', 'Sib', 'Si'];
const GAMMES = {
  chromatique: { nom: 'Chromatique', deg: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11] },
  majeur: { nom: 'Majeur', deg: [0, 2, 4, 5, 7, 9, 11] },
  mineur: { nom: 'Mineur', deg: [0, 2, 3, 5, 7, 8, 10] },
  mineurH: { nom: 'Mineur harmonique', deg: [0, 2, 3, 5, 7, 8, 11] },
  pentaMaj: { nom: 'Penta majeure', deg: [0, 2, 4, 7, 9] },
  pentaMin: { nom: 'Penta mineure', deg: [0, 3, 5, 7, 10] },
};

const PARAMS = [
  { id: 'vitesse', nom: 'Vitesse', min: 0, max: 400, def: 40, unite: 'ms', aide: "Temps pour rejoindre la note juste. 0 = effet robot (marches nettes), 40 a 120 = correction pop, 200 et plus = correction discrete." },
  { id: 'vibrato', nom: 'Vibrato', min: 0, max: 100, def: 70, unite: '%', aide: "Part du vibrato d'origine gardee. 0 = voix figee sur la note, 100 = vibrato intact (seul le centre de la note est corrige)." },
  { id: 'force', nom: 'Force', min: 0, max: 100, def: 100, unite: '%', aide: "Quantite de correction. 100 = jusqu'a la note juste, 50 = moitie du chemin." },
  { id: 'tolerance', nom: 'Tolerance', min: 0, max: 50, def: 0, unite: 'ct', aide: "Ecart en cents laisse tel quel : une note deja presque juste n'est pas touchee. 0 = tout est corrige." },
  { id: 'formant', nom: 'Formant', min: -12, max: 12, def: 0, unite: 'dt', aide: "Timbre de la voix sans changer la note. Negatif = plus grave et sombre, positif = plus clair et plus petit." },
  { id: 'transpo', nom: 'Transpo', min: -12, max: 12, def: 0, unite: 'dt', aide: "Transposition en demi-tons, apres la correction." },
];

// ---------- outils ----------
const midiDeHz = (f) => 69 + 12 * Math.log2(f / 440);
const hzDeMidi = (m) => 440 * Math.pow(2, (m - 69) / 12);
function nomNote(m) { const r = Math.round(m); return NOTES_FR[((r % 12) + 12) % 12] + (Math.floor(r / 12) - 1); }

// passe-bas simple (biquad RBJ) en place, pour la decimation
function passeBas(x, fs, fc) {
  const w = 2 * Math.PI * fc / fs, c = Math.cos(w), s = Math.sin(w), al = s / (2 * 0.7071);
  const b0 = (1 - c) / 2, b1 = 1 - c, b2 = b0, a0 = 1 + al, a1 = -2 * c, a2 = 1 - al;
  const y = new Float32Array(x.length);
  let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  for (let i = 0; i < x.length; i++) {
    const v = (b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0;
    x2 = x1; x1 = x[i]; y2 = y1; y1 = v; y[i] = v;
  }
  return y;
}

// ---------- 1. analyse de hauteur ----------
// Renvoie { hop, f0: Float32Array (0 = non voise), ap: aperiodicite, rms }
function analyser(mono, fs, opts) {
  opts = opts || {};
  const fmin = opts.fmin || 65, fmax = opts.fmax || 1100;
  const hop = Math.round(fs * 0.004);                 // une trame toutes les 4 ms
  const D = Math.max(1, Math.round(fs / 12000));      // decimation vers ~12 kHz
  const fsd = fs / D;
  const lp = passeBas(passeBas(mono, fs, fsd * 0.42), fs, fsd * 0.42);
  const nd = Math.floor(mono.length / D);
  const xd = new Float32Array(nd);
  for (let i = 0; i < nd; i++) xd[i] = lp[i * D];
  const tauMin = Math.max(2, Math.floor(fsd / fmax)), tauMax = Math.ceil(fsd / fmin);
  const W = Math.ceil(tauMax * 1.6);                  // fenetre d'integration (decimee)
  const nT = Math.floor(mono.length / hop) + 1;
  const f0 = new Float32Array(nT), ap = new Float32Array(nT), rms = new Float32Array(nT);
  const d = new Float32Array(tauMax + 2);
  // niveau de reference pour le seuil de silence
  let crete = 0; for (let i = 0; i < mono.length; i++) crete = Math.max(crete, Math.abs(mono[i]));
  const seuilRms = Math.max(1e-4, crete * 0.01);      // -40 dB sous la crete du fichier
  const Wf = Math.round(W * D);                        // fenetre pleine frequence (affinage)
  for (let k = 0; k < nT; k++) {
    const c = k * hop;
    // rms pleine frequence sur ~20 ms
    let e = 0, n = 0;
    for (let i = Math.max(0, c - 480); i < Math.min(mono.length, c + 480); i++) { e += mono[i] * mono[i]; n++; }
    rms[k] = n ? Math.sqrt(e / n) : 0;
    const cd = Math.floor(c / D) - (W >> 1);
    if (rms[k] < seuilRms || cd < 0 || cd + W + tauMax >= nd) { f0[k] = 0; ap[k] = 1; continue; }
    // fonction de difference cumulee normalisee (YIN)
    d[0] = 1; let somme = 0;
    for (let t = 1; t <= tauMax; t++) {
      let s = 0;
      for (let i = 0; i < W; i++) { const v = xd[cd + i] - xd[cd + i + t]; s += v * v; }
      somme += s; d[t] = somme > 0 ? s * t / somme : 1;
    }
    let tau = -1;
    for (let t = tauMin; t < tauMax; t++) {
      if (d[t] < 0.15) { while (t + 1 < tauMax && d[t + 1] < d[t]) t++; tau = t; break; }
    }
    if (tau < 0) { // pas sous le seuil : minimum global, juge plus loin par l'aperiodicite
      let best = 1e9; for (let t = tauMin; t < tauMax; t++) if (d[t] < best) { best = d[t]; tau = t; }
    }
    ap[k] = d[tau];
    // interpolation parabolique
    let tf = tau;
    if (tau > 1 && tau < tauMax) { const a = d[tau - 1], b = d[tau], cc = d[tau + 1], den = a - 2 * b + cc; if (den > 0) tf = tau + 0.5 * (a - cc) / den; }
    // affinage a pleine frequence : minimum de la difference autour de tf*D
    const T0 = tf * D, cf = c - (Wf >> 1);
    if (cf >= 0 && cf + Wf + T0 + D + 2 < mono.length) {
      const lo = Math.max(2, Math.floor(T0 - D - 1)), hi = Math.ceil(T0 + D + 1);
      let bt = -1, bv = 1e30; const dv = [];
      for (let t = lo; t <= hi; t++) {
        let s = 0; for (let i = 0; i < Wf; i += 1) { const v = mono[cf + i] - mono[cf + i + t]; s += v * v; }
        dv.push(s); if (s < bv) { bv = s; bt = t; }
      }
      let tff = bt; const j = bt - lo;
      if (j > 0 && j < dv.length - 1) { const a = dv[j - 1], b = dv[j], cc = dv[j + 1], den = a - 2 * b + cc; if (den > 0) tff = bt + 0.5 * (a - cc) / den; }
      f0[k] = fs / tff;
    } else f0[k] = fsd / tf;
    if (ap[k] > 0.35) f0[k] = 0;
  }
  // nettoyage : mediane sur 5 trames (sauts d'octave isoles), trous courts combles, ilots courts retires
  const m = new Float32Array(nT);
  for (let k = 0; k < nT; k++) {
    if (!f0[k]) { m[k] = 0; continue; }
    const v = [];
    for (let j = k - 2; j <= k + 2; j++) if (j >= 0 && j < nT && f0[j]) v.push(midiDeHz(f0[j]));
    v.sort((a, b) => a - b);
    let med = v[v.length >> 1];
    let x = midiDeHz(f0[k]);
    // une trame a une octave de la mediane : on la ramene
    while (x - med > 9) x -= 12; while (med - x > 9) x += 12;
    m[k] = Math.abs(x - med) > 2 ? med : x;
  }
  const ilot = Math.round(0.03 * fs / hop);           // voise de moins de 30 ms : bruit
  // morceau de moins de 30 ms separe du reste par un saut impossible (plus de 3 demi-tons d'une trame a l'autre) :
  // erreur de lecture (souvent une octave et demie trop bas en tout debut de trait rapide), on l'ecarte
  for (let k = 0; k < nT;) {
    if (!m[k]) { k++; continue; }
    let j = k + 1; while (j < nT && m[j] && Math.abs(m[j] - m[j - 1]) <= 3) j++;
    const saut = (j < nT && m[j]) || (k > 0 && m[k - 1]);
    if (saut && j - k < ilot) for (let q = k; q < j; q++) m[q] = 0;
    k = j;
  }
  for (let k = 0; k < nT;) {
    if (!m[k]) { k++; continue; }
    let j = k; while (j < nT && m[j]) j++;
    if (j - k < ilot) for (let q = k; q < j; q++) m[q] = 0;
    k = j;
  }
  const trou = Math.round(0.02 * fs / hop);           // trou de moins de 20 ms entre deux notes proches : comble
  for (let k = 1; k < nT;) {
    if (m[k] || !m[k - 1]) { k++; continue; }
    let j = k; while (j < nT && !m[j]) j++;
    if (j < nT && j - k <= trou && Math.abs(m[j] - m[k - 1]) < 1.5) for (let q = k; q < j; q++) m[q] = m[k - 1] + (m[j] - m[k - 1]) * (q - k + 1) / (j - k + 1);
    k = j;
  }
  const out = new Float32Array(nT);
  for (let k = 0; k < nT; k++) out[k] = m[k] ? hzDeMidi(m[k]) : 0;
  return { hop, fs, f0: out, ap, rms };
}

// ---------- 2. marques de periode (une par cycle, calees sur la meme phase) ----------
function marquer(mono, fs, an) {
  const N = mono.length, hop = an.hop;
  const Tu = Math.round(fs * 0.005);                  // pas fixe hors voix
  const lp = passeBas(mono, fs, 1200);                // pour trouver l'impulsion de chaque cycle
  const f0At = (t) => { const k = Math.min(an.f0.length - 1, Math.max(0, Math.round(t / hop))); return an.f0[k]; };
  const pos = [], voise = [];
  let t = 0, prevV = false;
  while (t < N) {
    const f = f0At(t);
    if (f > 0) {
      const T = fs / f;
      let cand;
      if (!prevV) {
        // entree dans une zone voisee : on se cale sur le pic du cycle
        let bi = t, bv = -1;
        for (let i = t; i < Math.min(N, t + Math.round(T)); i++) { const v = Math.abs(lp[i]); if (v > bv) { bv = v; bi = i; } }
        cand = bi;
        // marque hors voix trop proche du premier cycle : on la retire
        while (pos.length > 1 && !voise[voise.length - 1] && cand - pos[pos.length - 1] < Tu / 2) { pos.pop(); voise.pop(); }
      } else {
        // suivi : periode suivante, affinee par correlation avec le cycle precedent
        const p = pos[pos.length - 1], c0 = Math.round(p + T), r = Math.max(1, Math.round(T / 8)), L = Math.round(T / 2);
        let bc = c0, bs = -1e30;
        for (let c = c0 - r; c <= c0 + r; c++) {
          if (c + L >= N || p - L < 0) break;
          let s = 0, e = 1e-12;
          for (let i = -L; i < L; i += 2) { s += lp[p + i] * lp[c + i]; e += lp[c + i] * lp[c + i]; }
          s /= Math.sqrt(e);
          if (s > bs) { bs = s; bc = c; }
        }
        cand = bc;
      }
      if (cand <= (pos.length ? pos[pos.length - 1] : -1)) cand = (pos.length ? pos[pos.length - 1] : 0) + Math.max(1, Math.round(T));
      pos.push(cand); voise.push(1); prevV = true; t = cand + 1;
      if (cand >= N) break;
    } else {
      const c = pos.length ? pos[pos.length - 1] + Tu : 0;
      pos.push(c); voise.push(0); prevV = false; t = c + 1;
    }
  }
  return { pos: Int32Array.from(pos), voise: Uint8Array.from(voise) };
}

// ---------- 3. courbe de correction (en demi-tons, une valeur par trame) ----------
// notes autorisees : p.notes (12 booleens, gamme libre) sinon tonique + gamme
function masqueGamme(p) {
  if (Array.isArray(p.notes) && p.notes.length === 12 && p.notes.some(Boolean)) return p.notes.map(Boolean);
  const deg = (GAMMES[p.gamme] || GAMMES.chromatique).deg, t = p.tonique | 0, d = new Array(12).fill(false);
  deg.forEach((x) => { d[(x + t) % 12] = true; });
  return d;
}
// Principe : sortie = voix + correction ; la correction vise (note - voix) et rejoint sa cible en "vitesse" ms.
// Vibrato garde : on vise (note - centre) au lieu de (note - voix), le centre etant la voix sans son vibrato.
// Pour qu'une glissade ne soit pas prise pour du vibrato (crochet en fin de transition), le centre repart de la
// voix a chaque changement de note et la part de vibrato garde remonte en douceur (150 ms).
function corriger(an, p) {
  const nT = an.f0.length, dt = an.hop / an.fs;
  const dans = masqueGamme(p);
  const plusProche = (m) => {
    const b = Math.round(m); let best = b, bd = 99;
    for (let q = b - 6; q <= b + 6; q++) if (dans[((q % 12) + 12) % 12] && Math.abs(q - m) < bd) { bd = Math.abs(q - m); best = q; }
    return best;
  };
  const vit = Math.max(0, p.vitesse) / 1000, vib = clamp01(p.vibrato / 100), force = clamp01(p.force / 100), tol = Math.max(0, p.tolerance) / 100, transpo = p.transpo || 0;
  const aRet = vit > 0 ? Math.exp(-dt / (vit / 3)) : 0;      // ~95 % du chemin en "vitesse" ms
  const aC = Math.exp(-dt * 2 * Math.PI * 3.5);               // centre : 2 etages a 3,5 Hz (vibrato 5-7 Hz retire)
  const aD = Math.exp(-dt * 2 * Math.PI * 8);                 // hauteur de decision : 2 etages a 8 Hz
  const trouCourt = Math.round(0.06 / dt);                    // consonne : correction tenue
  const aTenue = Math.exp(-dt / 0.15);                        // silence plus long : la correction s'efface
  const corr = new Float32Array(nT), cible = new Float32Array(nT), sortie = new Float32Array(nT);
  const aTrans = Math.exp(-dt / (Math.min(vit, 0.06) / 3));   // apres un changement de note : l'ancienne correction s'efface vite
  const attenteMin = Math.round(0.03 / dt);
  const nStable = Math.max(2, Math.round(0.04 / dt)), hist = new Float32Array(nStable);   // 40 dernieres ms de la voix
  let nh = 0;
  const nVit = Math.min(nStable - 1, Math.max(1, Math.round(0.012 / dt))), nAvance = Math.max(1, Math.round(0.03 / dt));   // vitesse sur 12 ms ; anticipation 30 ms
  let c = 0, c1 = 0, c2 = 0, d1 = 0, d2 = 0, note = 0, w = 1, attente = 0, silence = 1e9, sens = 0, mPrec = 0;
  for (let k = 0; k < nT; k++) {
    const f = an.f0[k];
    if (!f) {
      silence++; if (silence > trouCourt) c *= aTenue;
      corr[k] = c + transpo; continue;
    }
    const m = midiDeHz(f);
    let depart = false;
    if (silence > trouCourt) { c1 = c2 = d1 = d2 = m; note = plusProche(m); w = 0; attente = 0; depart = true; nh = 0; }
    if (silence > 0) nh = 0;
    silence = 0;
    hist[nh % nStable] = m; nh++;
    c1 = aC * c1 + (1 - aC) * m; c2 = aC * c2 + (1 - aC) * c1;
    d1 = aD * d1 + (1 - aD) * m; d2 = aD * d2 + (1 - aD) * d1;
    // changement de note : la candidate doit etre la plus proche pendant 30 ms (les notes traversees par une
    // glissade ne sont pas visees, un vibrato large ne fait pas basculer), ou franchement plus proche tout de suite
    // voix loin de la note visee (saut, reprise apres une glissade) : on vise directement la bonne note
    if (Math.abs(m - note) > 1.1) { d1 = d2 = m; const n2 = plusProche(m); if (n2 !== note) { sens = Math.sign(n2 - note); note = n2; c1 = c2 = m; w = 0; attente = 0; } }
    const cand = plusProche(d2);
    if (cand !== note) {
      const avance = Math.abs(d2 - note) - Math.abs(d2 - cand);   // de combien la candidate est plus proche
      attente = avance > 0.06 ? attente + 1 : 0;
      // le centre (sans vibrato) doit etre d'accord, sinon il faut que la voix y reste longtemps : un vibrato large
      // qui franchit la frontiere ne fait pas sauter la note
      const centreDAccord = Math.abs(c2 - cand) < Math.abs(c2 - note);
      // ...ou la voix est posee : un vibrato bouge toujours (plus de 20 ct en 40 ms), une note tenue non. Dans un trait
      // rapide, un demi-ton arrive un peu bas ne doit pas attendre le centre lent (90 ms) : c'etait l'accroc.
      let posee = false;
      if (nh >= nStable) { let lo = 1e9, hi = -1e9; for (let j = 0; j < nStable; j++) { lo = Math.min(lo, hist[j]); hi = Math.max(hi, hist[j]); } posee = hi - lo < 0.1 && Math.abs(m - cand) < Math.abs(m - note) - 0.1; }
      if ((attente >= attenteMin && centreDAccord) || (posee && attente >= 2) || attente >= 3 * attenteMin || avance > 0.5 || Math.abs(d2 - note) > 1.5) { sens = Math.sign(cand - note); note = cand; c1 = c2 = m; w = 0; attente = 0; }
    } else attente = 0;
    // fin de transition : tant que la voix continue d'aller vers la nouvelle note, le centre la suit (sinon la fin
    // de la montee est prise pour du vibrato et la note arrive 10 ct trop haut)
    if (w < 1 && sens && (m - mPrec) * sens > 0.004) { c1 = c2 = m; } else if (w >= 1) sens = 0;
    w = Math.min(1, w + dt / 0.15);
    const ws = w * w * (3 - 2 * w);
    const V = Math.max(-0.8, Math.min(0.8, m - c2));           // vibrato estime, borne
    let e = note - m + vib * ws * V;
    if (tol > 0) { const a = Math.abs(e); e = a <= tol ? 0 : Math.sign(e) * (a - tol) * (a < 2 * tol ? (a - tol) / tol : 1); }
    e = Math.max(-2, Math.min(2, e * force));  // borne : une erreur de detection ne fait pas de cri
    const aR = w < 1 ? Math.min(aRet, aTrans + (aRet - aTrans) * ws) : aRet;
    // changement de note en attente de confirmation : la correction reste ou elle est (tirer vers l'ancienne note
    // pendant que la voix monte vers la nouvelle faisait un recul)
    // detection rapide (sans le retard du lissage) : la voix a passe la moitie du chemin vers une autre note
    // ...et anticipee : on regarde ou est la voix 30 ms plus tard (analyse en avance ; dans le plugin = 30 ms de
    // latence). Si elle file vers une autre note, la correction ne la retient pas au passage d'une note de la gamme
    // (palier de 40 ms puis depart : l'accroc de la montee a 1,6 s du fichier de yoy). Si elle se pose, rien ne change.
    let mV = m;
    if (k + nAvance < nT && an.f0[k + nAvance]) { const mF = midiDeHz(an.f0[k + nAvance]), v = nh > nVit ? (m - hist[(nh - 1 - nVit) % nStable]) / (nVit * dt) : 0; if (Math.abs(mF - m) > 0.4 && (mF - m) * v > 0 && Math.abs(v) > 10) mV = mF; }
    const cRapide = plusProche(mV), enRoute = cRapide !== note && Math.abs(mV - note) - Math.abs(mV - cRapide) > 0.06;
    // gel selon la vitesse : nul en robot (tenir la note jusqu'a la bascule EST l'effet marche), entier des 30 ms
    const gel = !depart && (attente > 0 || enRoute) ? clamp01((vit - 0.01) / 0.02) : 0;
    c = depart ? e : gel * c + (1 - gel) * (aR * c + (1 - aR) * e);   // debut de phrase : juste tout de suite
    // pendant le gel, la sortie ne passe pas au-dela de la note vers laquelle la voix se dirige
    if (gel > 0 && enRoute) { const eR = force * (cRapide - m); c = cRapide > note ? Math.min(c, eR) : Math.max(c, eR); }
    // arrivee sur une note (attaque par en dessous, fin de montee) : tant que la voix va vers la note, la sortie ne
    // la depasse pas (sinon elle passe au-dessus puis redescend : petit crochet)
    if (w < 1 && !depart) { const v = (m - mPrec) / dt; if (Math.abs(v) > 2 && Math.sign(v) === Math.sign(note - m)) c = v > 0 ? Math.min(c, Math.max(0, e)) : Math.max(c, Math.min(0, e)); }
    mPrec = m;
    corr[k] = c + transpo; cible[k] = note + transpo; sortie[k] = m + c + transpo;
  }
  return { corr, cible, sortie };
}
function clamp01(x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

// ---------- 4. transposition TD-PSOLA ----------
// canaux : tableau de Float32Array (meme longueur). corr : demi-tons par trame. formant : demi-tons.
// Chaque grain (deux periodes, centre sur un cycle de la voix) est repose a l'ecart de la nouvelle periode :
// la note change, l'enveloppe du spectre (les formants) reste. Formant : le grain est comprime ou etire dans le
// temps, ce qui deplace l'enveloppe sans toucher a la note.
function psola(canaux, fs, mk, corr, hop, formant) {
  const N = canaux[0].length, pos = mk.pos, vo = mk.voise, M = pos.length;
  const sorties = canaux.map(() => new Float32Array(N));
  const fr = Math.pow(2, (formant || 0) / 12);
  const ratioAt = (t) => {
    const u = t / hop, k = Math.floor(u), f = u - k;
    const a = corr[Math.min(corr.length - 1, Math.max(0, k))], b = corr[Math.min(corr.length - 1, Math.max(0, k + 1))];
    return Math.pow(2, (a + (b - a) * f) / 12);
  };
  const lire = (x, t) => { // Hermite 4 points
    const i = Math.floor(t), f = t - i;
    const xm1 = x[i - 1] || 0, x0 = x[i] || 0, x1 = x[i + 1] || 0, x2 = x[i + 2] || 0;
    const c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
  };
  let ts = M ? pos[0] : N, k = 0;
  while (ts < N && M > 1) {
    while (k + 1 < M && Math.abs(pos[k + 1] - ts) <= Math.abs(pos[k] - ts)) k++;
    const a = pos[k];
    const Tl = k > 0 ? a - pos[k - 1] : (k + 1 < M ? pos[k + 1] - a : 64);
    const Tr = k + 1 < M ? pos[k + 1] - a : Tl;
    const r = ratioAt(ts);                                     // aussi hors voix : pas de retour brutal dans les consonnes
    // energie constante : r grains par periode d'origine, grain voise de duree 1/fr
    const voise = vo[k] === 1;
    const Wl = voise ? Tl / fr : Tl, Wr = voise ? Tr / fr : Tr;
    const g = (voise ? Math.sqrt(fr) : 1) / Math.sqrt(r);
    const i0 = Math.ceil(ts - Wl), i1 = Math.floor(ts + Wr);
    for (let i = Math.max(0, i0); i <= Math.min(N - 1, i1); i++) {
      const u = i - ts;
      const w = u < 0 ? 0.5 + 0.5 * Math.cos(Math.PI * u / Wl) : 0.5 + 0.5 * Math.cos(Math.PI * u / Wr);
      const src = a + u * fr;
      for (let c = 0; c < canaux.length; c++) sorties[c][i] += w * g * lire(canaux[c], src);
    }
    ts += Math.max(1, Tr / r);   // a r = 1 on retombe pile sur la marque suivante : sortie = entree
  }
  return sorties;
}

// ---------- 4b. suivi de niveau ----------
// Une transposition forte avec formants gardes deplace l'energie (une soprano montee d'une octave perd jusqu'a
// 20 dB : ses nouvelles harmoniques tombent entre ses resonances). La sortie suit donc le niveau de l'entree,
// mesure sur ~25 ms, avec une compensation bornee (-6 a +18 dB) et lissee. Silences : on ne touche a rien.
function suivreNiveau(entree, sorties, fs) {
  const N = entree[0].length, H = 256, W = Math.round(fs * 0.025), nF = Math.ceil(N / H) + 1;
  const g = new Float32Array(nF);
  let crete = 0; for (const x of entree) for (let i = 0; i < N; i += 4) crete = Math.max(crete, Math.abs(x[i]));
  const seuil = (crete * 0.003) ** 2 * W;                       // -50 dB sous la crete
  const aG = Math.exp(-H / fs / 0.02);
  let gl = 1;
  for (let f = 0; f < nF; f++) {
    const c = f * H, a = Math.max(0, c - (W >> 1)), b = Math.min(N, c + (W >> 1));
    let ei = 0, eo = 0;
    for (let i = a; i < b; i += 2) for (let k = 0; k < entree.length; k++) { ei += entree[k][i] * entree[k][i]; eo += sorties[k][i] * sorties[k][i]; }
    const cible = ei < seuil || eo <= 1e-12 ? 1 : Math.min(8, Math.max(0.5, Math.sqrt(ei / eo)));
    gl = aG * gl + (1 - aG) * cible; g[f] = gl;
  }
  for (let i = 0; i < N; i++) { const u = i / H, f = Math.floor(u), t = u - f, v = g[f] + (g[Math.min(nF - 1, f + 1)] - g[f]) * t; for (const y of sorties) y[i] *= v; }
  return sorties;
}

// ---------- 4c. harmonies ----------
// Intervalles en degres de la gamme : une tierce suit la gamme (majeure ou mineure selon la note).
// Gammes a 7 notes : la gamme elle-meme. Pentatoniques et chromatique : la gamme a 7 notes parente.
const INTERVALLES = [
  { degre: -7, nom: 'Octave dessous' }, { degre: -5, nom: 'Sixte dessous' }, { degre: -4, nom: 'Quinte dessous' },
  { degre: -3, nom: 'Quarte dessous' }, { degre: -2, nom: 'Tierce dessous' }, { degre: 0, nom: 'Unisson (doublage)' },
  { degre: 2, nom: 'Tierce' }, { degre: 3, nom: 'Quarte' }, { degre: 4, nom: 'Quinte' }, { degre: 5, nom: 'Sixte' }, { degre: 7, nom: 'Octave' },
];
function masqueHarmonie(p) {
  const m = masqueGamme(p);
  if (m.filter(Boolean).length === 7) return m;
  const parent = p.gamme === 'pentaMin' || p.gamme === 'mineur' || p.gamme === 'mineurH' ? 'mineur' : 'majeur';
  return masqueGamme({ gamme: parent, tonique: p.tonique });
}
function noteHarmonie(note, degre, dans) {
  let q = note, n = Math.abs(degre); const s = Math.sign(degre);
  if (!dans[((q % 12) + 12) % 12]) { // note hors de la gamme parente : on part de la plus proche en dessous
    while (!dans[((q % 12) + 12) % 12]) q--;
  }
  while (n > 0) { q += s; if (dans[((q % 12) + 12) % 12]) n--; }
  return q + (note - Math.round(note));
}
// Derive lente et deterministe (somme de sinus a frequences non liees), entre -1 et 1
function derive(t, graine) { return (Math.sin(2 * Math.PI * (0.31 + 0.07 * graine) * t + graine * 1.7) + 0.6 * Math.sin(2 * Math.PI * (0.53 + 0.05 * graine) * t + graine * 2.9)) / 1.6; }
// Courbe de correction d'une voix d'harmonie : correction principale + ecart d'intervalle + derive "humaine"
function courbeHarmonie(an, cr, p, h, graine) {
  const nT = cr.corr.length, dt = an.hop / an.fs, dans = masqueHarmonie(p), transpo = p.transpo || 0;
  const out = new Float32Array(nT), a = Math.exp(-dt / 0.012), hum = Math.max(0, h.humain || 0) / 100;
  let ecart = 0, ecartL = 0, init = false;
  for (let k = 0; k < nT; k++) {
    if (cr.cible[k]) { const note = cr.cible[k] - transpo; ecart = noteHarmonie(note, h.degre | 0, dans) - note; if (!init) { ecartL = ecart; init = true; } }
    ecartL = a * ecartL + (1 - a) * ecart;
    out[k] = cr.corr[k] + ecartL + hum * 0.1 * derive(k * dt, graine);   // jusqu'a +-10 cents
  }
  return out;
}

// ---------- 5. securite de sortie ----------
function limiter(canaux) {
  for (const x of canaux) for (let i = 0; i < x.length; i++) {
    let v = x[i]; if (!Number.isFinite(v)) v = 0;
    // ecretage doux seulement au-dela de -1 dBFS
    const a = Math.abs(v);
    if (a > 0.89) v = Math.sign(v) * (0.89 + 0.11 * Math.tanh((a - 0.89) / 0.11));
    x[i] = v;
  }
  return canaux;
}

// ---------- tonalite probable (profils de Krumhansl) ----------
function devinerTonalite(an) {
  const h = new Float64Array(12);
  for (let k = 0; k < an.f0.length; k++) if (an.f0[k]) { const m = Math.round(midiDeHz(an.f0[k])); h[((m % 12) + 12) % 12] += an.rms[k]; }
  const maj = [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88];
  const min = [6.33, 2.68, 3.52, 5.38, 2.6, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17];
  const corr = (prof, t) => { let mx = 0, my = 0; for (let i = 0; i < 12; i++) { mx += h[(i + t) % 12]; my += prof[i]; } mx /= 12; my /= 12; let s = 0, sx = 0, sy = 0; for (let i = 0; i < 12; i++) { const a = h[(i + t) % 12] - mx, b = prof[i] - my; s += a * b; sx += a * a; sy += b * b; } return s / Math.sqrt(sx * sy + 1e-12); };
  let best = { tonique: 0, gamme: 'majeur', score: -2 };
  for (let t = 0; t < 12; t++) {
    const a = corr(maj, t), b = corr(min, t);
    if (a > best.score) best = { tonique: t, gamme: 'majeur', score: a };
    if (b > best.score) best = { tonique: t, gamme: 'mineur', score: b };
  }
  return best;
}

// ---------- tout en un ----------
// prep = preparer(canaux, fs) une fois par fichier ; rendre(prep, params) a chaque reglage.
function preparer(canaux, fs) {
  const N = canaux[0].length, mono = new Float32Array(N);
  for (const x of canaux) for (let i = 0; i < N; i++) mono[i] += x[i] / canaux.length;
  const an = analyser(mono, fs);
  const mk = marquer(mono, fs, an);
  return { canaux, fs, mono, an, mk };
}
function rendre(prep, p) {
  const cr = corriger(prep.an, p);
  const out = limiter(suivreNiveau(prep.canaux, psola(prep.canaux, prep.fs, prep.mk, cr.corr, prep.an.hop, p.formant || 0), prep.fs));
  // harmonies : voix mono, avant mixage (volume, pan, filtre, EQ, reverbe se font a l'ecoute)
  const harmonies = (p.harmonies || []).map((h, i) => {
    if (!h || !h.on) return null;
    const c = courbeHarmonie(prep.an, cr, p, h, i + 1);
    return limiter(suivreNiveau([prep.mono], psola([prep.mono], prep.fs, prep.mk, c, prep.an.hop, h.formant || 0), prep.fs))[0];
  });
  return { canaux: out, courbe: cr, harmonies };
}

// ---------- WAV ----------
function wav(canaux, fs) {
  const n = canaux[0].length, nc = canaux.length, buf = new ArrayBuffer(44 + n * nc * 2), v = new DataView(buf);
  const ecr = (o, s) => { for (let i = 0; i < s.length; i++) v.setUint8(o + i, s.charCodeAt(i)); };
  ecr(0, 'RIFF'); v.setUint32(4, 36 + n * nc * 2, true); ecr(8, 'WAVE'); ecr(12, 'fmt ');
  v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, nc, true); v.setUint32(24, fs, true);
  v.setUint32(28, fs * nc * 2, true); v.setUint16(32, nc * 2, true); v.setUint16(34, 16, true); ecr(36, 'data'); v.setUint32(40, n * nc * 2, true);
  let o = 44;
  for (let i = 0; i < n; i++) for (let c = 0; c < nc; c++) { const s = Math.max(-1, Math.min(1, canaux[c][i])); v.setInt16(o, s < 0 ? s * 32768 : s * 32767, true); o += 2; }
  return buf;
}

const api = { INTERVALLES, masqueHarmonie, noteHarmonie, courbeHarmonie, suivreNiveau, masqueGamme, NOTES, NOTES_FR, GAMMES, PARAMS, midiDeHz, hzDeMidi, nomNote, analyser, marquer, corriger, psola, limiter, devinerTonalite, preparer, rendre, wav };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else racine.DrozTune = api;
})(typeof self !== 'undefined' ? self : this);

// ---------- calcul en arriere-plan (Web Worker) : la page ne gele pas pendant l'analyse ----------
if (typeof WorkerGlobalScope !== 'undefined' && typeof self !== 'undefined' && self instanceof WorkerGlobalScope) {
  const D = self.DrozTune;
  let prep = null;
  self.onmessage = (e) => {
    const m = e.data;
    try {
      if (m.type === 'charger') {
        prep = D.preparer(m.canaux, m.fs);
        const ton = D.devinerTonalite(prep.an);
        self.postMessage({ type: 'pret', hop: prep.an.hop, f0: prep.an.f0, rms: prep.an.rms, tonalite: ton });
      } else if (m.type === 'rendre' && prep) {
        const r = D.rendre(prep, m.params);
        const hs = r.harmonies.filter(Boolean);
        self.postMessage({ type: 'rendu', id: m.id, canaux: r.canaux, harmonies: r.harmonies, sortie: r.courbe.sortie, cible: r.courbe.cible }, r.canaux.concat(hs).map((c) => c.buffer));
      }
    } catch (err) { self.postMessage({ type: 'erreur', message: String(err && err.message || err) }); }
  };
}
