// DrozTune : dessins de la facade (futur droz::ui::Visual et composants du plugin).
// Ton de Derive : fond noir, traits fins, geometrie discrete ; orange = ce qui joue. Couleurs de pistes de la charte
// pour distinguer les voix d'harmonie (un trait, un point), jamais en fond.
(function (G) {
'use strict';
const D = G.DrozTune;
const C = { bg: '#0e0f11', fond: '#0a0b0d', panel: '#22262b', line: '#3a4047', dim: '#8e979f', text: '#eceff1', accent: '#ff5b1f' };
const PISTES = ['#ff5b1f', '#4fb8e8', '#9ccf63', '#e8c547'];
const TRAIT = 'rgba(236,239,241,';
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const alpha = (hex, a) => { const n = parseInt(hex.slice(1), 16); return 'rgba(' + (n >> 16) + ',' + ((n >> 8) & 255) + ',' + (n & 255) + ',' + a + ')'; };

// ---------------------------------------------------------------------------------------------
// Jauge de correction : arc de -50 a +50 cents. Aiguille blanche = ecart de la voix a la note ; arc orange = la
// correction appliquee. Au centre, la note visee en grand. En fond, une geometrie fine qui tourne lentement :
// polygones emboites a autant de cotes que la gamme a de notes ; ils se resserrent quand la voix est juste.
function rendreJauge(g, W, H, dpr, e) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  const cx = W / 2, cy = H * 0.64, R = Math.min(W * 0.42, H * 0.56);
  // geometrie de fond
  const n = Math.max(3, e.nDeg), faux = clamp(Math.abs(e.ecart) / 50, 0, 1);
  g.lineWidth = Math.max(1, dpr);
  for (let j = 0; j < 14; j++) {
    const r = R * 0.95 * Math.pow(0.86 + 0.05 * faux, j);
    g.strokeStyle = TRAIT + (0.035 + 0.05 * (1 - j / 14)).toFixed(3) + ')';
    g.beginPath();
    for (let q = 0; q <= n; q++) { const b = e.t * 0.05 * (j % 2 ? -1 : 1) + j * (0.04 + 0.25 * faux) + q * 2 * Math.PI / n; const x = cx + Math.cos(b) * r, y = cy + Math.sin(b) * r; q ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.stroke();
  }
  // graduations
  const a0 = Math.PI * 1.15, a1 = Math.PI * 1.85, ang = (ct) => a0 + (clamp(ct, -50, 50) + 50) / 100 * (a1 - a0);
  g.strokeStyle = C.line; g.lineWidth = 2 * dpr; g.beginPath(); g.arc(cx, cy, R, a0, a1); g.stroke();
  for (let ct = -50; ct <= 50; ct += 5) {
    const a = ang(ct), l = ct % 25 === 0 ? 14 : ct % 10 === 0 ? 9 : 5;
    g.strokeStyle = ct === 0 ? TRAIT + '.9)' : TRAIT + (ct % 25 === 0 ? '.5)' : '.22)'); g.lineWidth = Math.max(1, dpr);
    g.beginPath(); g.moveTo(cx + Math.cos(a) * (R - 6 * dpr), cy + Math.sin(a) * (R - 6 * dpr)); g.lineTo(cx + Math.cos(a) * (R - (6 + l) * dpr), cy + Math.sin(a) * (R - (6 + l) * dpr)); g.stroke();
  }
  g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = C.dim; g.textAlign = 'center'; g.textBaseline = 'middle';
  [[-50, '-50'], [0, '0'], [50, '+50']].forEach(([ct, s]) => { const a = ang(ct); g.fillText(s, cx + Math.cos(a) * (R + 14 * dpr), cy + Math.sin(a) * (R + 14 * dpr)); });
  if (e.actif) {
    // correction : arc orange de 0 a la correction
    const c = clamp(e.correction, -50, 50);
    g.strokeStyle = C.accent; g.lineWidth = 4 * dpr; g.lineCap = 'butt';
    g.beginPath(); c >= 0 ? g.arc(cx, cy, R, ang(0), ang(c)) : g.arc(cx, cy, R, ang(c), ang(0)); g.stroke();
    // aiguille : ecart de la voix
    const a = ang(e.ecart);
    g.strokeStyle = C.text; g.lineWidth = 2 * dpr; g.lineCap = 'round';
    g.beginPath(); g.moveTo(cx + Math.cos(a) * R * 0.5, cy + Math.sin(a) * R * 0.5); g.lineTo(cx + Math.cos(a) * (R - 4 * dpr), cy + Math.sin(a) * (R - 4 * dpr)); g.stroke();
    g.lineCap = 'butt';
  }
  // note
  g.fillStyle = e.actif ? C.text : C.dim; g.font = '400 ' + Math.round(Math.min(46, R * 0.34) * dpr / dpr) + 'px "Lexend Exa", sans-serif';
  g.fillText(e.note || '-', cx, cy - R * 0.12);
  g.font = '400 ' + Math.round(11 * dpr) + 'px "Lexend Exa", sans-serif'; g.fillStyle = C.dim;
  g.fillText(e.actif ? 'VOIX ' + (e.ecart > 0 ? '+' : '') + Math.round(e.ecart) + ' CT   CORRECTION ' + (e.correction > 0 ? '+' : '') + Math.round(e.correction) + ' CT' : 'EN ATTENTE DE VOIX', cx, cy + R * 0.2);
}

// ---------------------------------------------------------------------------------------------
// Frise : hauteur dans le temps. d = { hop, fs, brut, sortie, harm: [Float32Array|null x3], rms, duree, dans, tonique, bas, haut }
function rendreFrise(g, W, H, dpr, d, vue, pos) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  const hA = Math.round(26 * dpr), hP = H - hA - 4 * dpr, gauche = Math.round(40 * dpr);
  if (!d) {
    g.fillStyle = C.dim; g.font = '400 ' + Math.round(13 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
    g.fillText('Depose une prise de voix seche sur la page, ou appuie sur Fichier.', W / 2, H / 2);
    return { hA, hP, gauche };
  }
  const tX = (t) => gauche + (t - vue.t0) / (vue.t1 - vue.t0) * (W - gauche);
  let lo = 200, hi = -200;
  const k0 = Math.max(0, Math.floor(vue.t0 * d.fs / d.hop)), k1 = Math.min(d.brut.length - 1, Math.ceil(vue.t1 * d.fs / d.hop));
  const courbes = [d.brut, d.sortie].concat(d.harm.filter(Boolean));
  for (let k = k0; k <= k1; k++) for (const a of courbes) { const m = a[k]; if (m) { lo = Math.min(lo, m); hi = Math.max(hi, m); } }
  if (lo > hi) { lo = d.bas; hi = d.haut; }
  lo = Math.floor(lo) - 1; hi = Math.ceil(hi) + 1; if (hi - lo < 8) { const c = (hi + lo) / 2; lo = Math.floor(c - 4); hi = Math.ceil(c + 4); }
  const marge = 8 * dpr, mY = (m) => hP - marge - (m - lo) / (hi - lo) * (hP - 2 * marge);
  g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.textAlign = 'right'; g.textBaseline = 'middle';
  const pas = Math.max(1, Math.ceil(12 * dpr / ((hP - 2 * marge) / (hi - lo))));
  for (let m = lo; m <= hi; m++) {
    const pc = ((m % 12) + 12) % 12, y = Math.round(mY(m)) + 0.5;
    g.strokeStyle = d.dans[pc] ? TRAIT + (pc === d.tonique ? '.26)' : '.13)') : TRAIT + '.04)'; g.lineWidth = 1;
    g.beginPath(); g.moveTo(gauche, y); g.lineTo(W, y); g.stroke();
    if (d.dans[pc] && (m - lo) % pas === 0) { g.fillStyle = pc === d.tonique ? C.text : C.dim; g.fillText(D.nomNote(m), gauche - 6 * dpr, y); }
  }
  const courbe = (arr, coul, lw) => {
    g.strokeStyle = coul; g.lineWidth = lw * dpr; g.lineJoin = 'round'; g.beginPath(); let on = false, prev = 0;
    const step = Math.max(1, Math.floor((k1 - k0) / (W - gauche)));
    for (let k = k0; k <= k1; k += step) {
      const m = arr[k];
      if (!m || (on && Math.abs(m - prev) > 4)) { on = false; if (!m) continue; }
      const x = tX(k * d.hop / d.fs), y = mY(m);
      on ? g.lineTo(x, y) : g.moveTo(x, y); on = true; prev = m;
    }
    g.stroke();
  };
  d.harm.forEach((a, i) => { if (a) courbe(a, alpha(PISTES[i + 1], 0.85), 1.5); });
  courbe(d.brut, TRAIT + '.6)', 1.5);
  courbe(d.sortie, C.accent, 2);
  const xp = tX(pos);
  if (xp >= gauche) { g.strokeStyle = C.accent; g.lineWidth = 2 * dpr; g.beginPath(); g.moveTo(xp, 0); g.lineTo(xp, hP); g.stroke(); }
  const yA = H - hA;
  g.fillStyle = '#16181b'; g.fillRect(0, yA, W, hA);
  g.fillStyle = TRAIT + '.32)';
  const n = d.rms.length; let mx = 1e-9; for (let k = 0; k < n; k++) mx = Math.max(mx, d.rms[k]);
  for (let x = 0; x < W; x += Math.max(1, dpr)) { const k = Math.floor(x / W * n), h = Math.sqrt(d.rms[k] / mx) * (hA - 6 * dpr); g.fillRect(x, yA + (hA - h) / 2, Math.max(1, dpr), h); }
  g.strokeStyle = TRAIT + '.6)'; g.lineWidth = Math.max(1, dpr);
  g.strokeRect(vue.t0 / d.duree * W + 0.5, yA + 0.5, Math.max(2, (vue.t1 - vue.t0) / d.duree * W) - 1, hA - 1);
  g.fillStyle = C.accent; g.fillRect(pos / d.duree * W - dpr, yA, 2 * dpr, hA);
  return { hA, hP, gauche };
}

// ---------------------------------------------------------------------------------------------
// Filtre de voix en miniature (repris de LaneFilterMini, CCB Granular) : coupe-bas et coupe-haut 24 dB/oct, deux
// noeuds a tirer horizontalement, double-clic = grand ouvert. Courbe ecrasee sur ~36 dB.
const fX = (hz, W, dpr) => 4 * dpr + (W - 8 * dpr) * Math.log(clamp(hz, 20, 20000) / 20) / Math.log(1000);
const fHz = (x, W, dpr) => 20 * Math.pow(1000, clamp((x - 4 * dpr) / (W - 8 * dpr), 0, 1));
function rendreFiltre(g, W, H, dpr, lo, hi, coul, survol) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  const top = 6 * dpr, bas = H - 3 * dpr;
  g.beginPath();
  for (let x = 2 * dpr; x <= W - 2 * dpr; x += dpr) {
    const f = fHz(x, W, dpr), rl = f / Math.max(1, lo), rh = Math.max(1, hi) / f;
    const db = -10 * Math.log10(1 + Math.pow(rl, -8)) - 10 * Math.log10(1 + Math.pow(rh, -8));
    const y = clamp(top + (-db / 36) * (bas - top), top, bas);
    x === 2 * dpr ? g.moveTo(x, y) : g.lineTo(x, y);
  }
  g.strokeStyle = coul; g.lineWidth = 1.5 * dpr; g.stroke();
  g.lineTo(W - 2 * dpr, bas); g.lineTo(2 * dpr, bas); g.closePath(); g.fillStyle = alpha(coul.startsWith('#') ? coul : '#ff5b1f', 0.1); g.fill();
  [lo, hi].forEach((hz, i) => {
    const x = fX(hz, W, dpr);
    g.beginPath(); g.arc(x, top + 2 * dpr, 4 * dpr, 0, 2 * Math.PI);
    g.fillStyle = survol === i ? coul : C.fond; g.fill(); g.strokeStyle = coul; g.lineWidth = 1.2 * dpr; g.stroke();
  });
  if (survol >= 0) {
    const hz = survol ? hi : lo, s = (survol ? 'HC ' : 'LC ') + (hz >= 1000 ? (hz / 1000).toFixed(hz >= 10000 ? 0 : 1) + ' kHz' : Math.round(hz) + ' Hz');
    g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = C.text; g.textBaseline = 'bottom';
    g.textAlign = survol ? 'left' : 'right'; g.fillText(s, survol ? 6 * dpr : W - 6 * dpr, H - 2 * dpr);
  }
}

// ---------------------------------------------------------------------------------------------
// EQ 4 bandes : spectre de la voix (apres filtre et EQ) en fond, courbe de reponse, 4 noeuds (x = frequence,
// y = gain -18..+18 dB). reponse : Float32Array de gains lineaires sur les frequences 'freqs'.
const eqY = (db, H, dpr) => H / 2 - db / 18 * (H / 2 - 10 * dpr);
function rendreEQ(g, W, H, dpr, spectre, sr, freqs, reponse, bandes, coul, survol) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  g.lineWidth = 1;
  [100, 1000, 10000].forEach((f) => { const x = Math.round(fX(f, W, dpr)) + 0.5; g.strokeStyle = TRAIT + '.08)'; g.beginPath(); g.moveTo(x, 0); g.lineTo(x, H); g.stroke(); });
  [-12, -6, 0, 6, 12].forEach((db) => { const y = Math.round(eqY(db, H, dpr)) + 0.5; g.strokeStyle = TRAIT + (db ? '.06)' : '.16)'); g.beginPath(); g.moveTo(0, y); g.lineTo(W, y); g.stroke(); });
  g.font = '400 ' + Math.round(9 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = C.dim; g.textBaseline = 'top'; g.textAlign = 'left';
  [[100, '100'], [1000, '1k'], [10000, '10k']].forEach(([f, s]) => g.fillText(s, fX(f, W, dpr) + 3 * dpr, H - 12 * dpr));
  if (spectre) { // spectre en dB (-100..-10) -> hauteur
    g.beginPath(); const n = spectre.length;
    for (let x = 0; x <= W; x += 2 * dpr) {
      const f = fHz(x, W, dpr), b = clamp(Math.round(f / (sr / 2) * n), 1, n - 1), db = spectre[b];
      const y = H - clamp((db + 100) / 90, 0, 1) * H * 0.9;
      x ? g.lineTo(x, y) : g.moveTo(x, y);
    }
    g.lineTo(W, H); g.lineTo(0, H); g.closePath(); g.fillStyle = TRAIT + '.07)'; g.fill();
  }
  if (reponse) {
    g.beginPath();
    for (let i = 0; i < freqs.length; i++) { const x = fX(freqs[i], W, dpr), y = eqY(20 * Math.log10(Math.max(1e-6, reponse[i])), H, dpr); i ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.strokeStyle = coul; g.lineWidth = 2 * dpr; g.stroke();
  }
  bandes.forEach((b, i) => {
    const x = fX(b.f, W, dpr), y = eqY(b.g, H, dpr);
    g.beginPath(); g.arc(x, y, 5 * dpr, 0, 2 * Math.PI); g.fillStyle = survol === i ? coul : C.fond; g.fill();
    g.strokeStyle = coul; g.lineWidth = 1.5 * dpr; g.stroke();
    g.fillStyle = survol === i ? C.fond : C.text; g.font = '600 ' + Math.round(8 * dpr) + 'px "Lexend Exa", sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
    g.fillText(String(i + 1), x, y + 0.5 * dpr);
  });
  if (survol >= 0) {
    const b = bandes[survol];
    g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = C.text; g.textAlign = 'right'; g.textBaseline = 'top';
    g.fillText((b.f >= 1000 ? (b.f / 1000).toFixed(1) + ' kHz' : Math.round(b.f) + ' Hz') + '  ' + (b.g > 0 ? '+' : '') + b.g.toFixed(1) + ' dB' + (b.type === 'peaking' ? '  Q ' + b.q.toFixed(1) : ''), W - 6 * dpr, 5 * dpr);
  }
}

G.DrozTuneVisuel = { C, PISTES, alpha, rendreJauge, rendreFrise, rendreFiltre, rendreEQ, fX, fHz, eqY };
})(window);
