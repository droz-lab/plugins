// DrozTune : dessins de la facade (futur droz::ui::Visual et composants du plugin).
// Ton de Derive : fond noir, traits fins, geometrie discrete ; orange = ce qui joue. Couleurs de pistes de la charte
// pour distinguer les voix d'harmonie (un trait, un point), jamais en fond.
(function (G) {
'use strict';
const D = G.DrozTune;
const C = { bg: '#0e0f11', fond: '#0a0b0d', panel: '#22262b', line: '#3a4047', dim: '#8e979f', text: '#eceff1', accent: '#ff5b1f' };
const PISTES = ['#ff5b1f', '#4fb8e8', '#9ccf63', '#e8c547', '#b48cf2', '#45c9ad', '#f27ba3', '#9aa8f5'];   // colours::track de droz::ui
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
// Axe des frequences (20 Hz - 20 kHz, log), commun a la vignette, a l'EQ et a l'ecran de reverbe
const fX = (hz, W, dpr) => 4 * dpr + (W - 8 * dpr) * Math.log(clamp(hz, 20, 20000) / 20) / Math.log(1000);
const fHz = (x, W, dpr) => 20 * Math.pow(1000, clamp((x - 4 * dpr) / (W - 8 * dpr), 0, 1));
const hzTexte = (hz) => (hz >= 1000 ? (hz / 1000).toFixed(hz >= 10000 ? 1 : 2) + ' kHz' : Math.round(hz) + ' Hz');

// Vignette d'une voix : la courbe complete (coupe-bas, coupe-haut, 4 bandes) en petit. Un clic ouvre l'EQ.
// reponse : gains lineaires sur 'freqs'. Echelle : +18 en haut, -30 en bas.
function rendreVignette(g, W, H, dpr, freqs, reponse, coul, survol, ouvert) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  const top = 4 * dpr, bas = H - 4 * dpr, y0 = top + (18 / 48) * (bas - top), yDb = (db) => clamp(top + (18 - db) / 48 * (bas - top), top, bas);
  g.strokeStyle = TRAIT + '.10)'; g.lineWidth = 1; g.beginPath(); g.moveTo(0, Math.round(y0) + 0.5); g.lineTo(W, Math.round(y0) + 0.5); g.stroke();
  g.beginPath();
  for (let i = 0; i < freqs.length; i++) { const x = fX(freqs[i], W, dpr), y = yDb(20 * Math.log10(Math.max(1e-6, reponse[i]))); i ? g.lineTo(x, y) : g.moveTo(x, y); }
  g.strokeStyle = coul; g.lineWidth = 1.5 * dpr; g.stroke();
  g.lineTo(W - 4 * dpr, bas); g.lineTo(4 * dpr, bas); g.closePath(); g.fillStyle = alpha(coul, survol ? 0.16 : 0.08); g.fill();
  g.font = '600 ' + Math.round(8 * dpr) + 'px "Lexend Exa", sans-serif'; g.fillStyle = survol ? C.text : C.dim; g.textAlign = 'right'; g.textBaseline = 'top';
  g.fillText(ouvert ? 'EQ ▴' : 'EQ ▾', W - 5 * dpr, 4 * dpr);
}

// ---------------------------------------------------------------------------------------------
// EQ d'une voix : spectre en fond, courbe complete, noeuds. points : [{type, f, g, q}] ; type 'lc' / 'hc' =
// coupe-bas / coupe-haut (24 dB/oct, glissent en frequence seulement), sinon bande 1..4 (frequence, gain).
const eqY = (db, H, dpr) => H / 2 - db / 18 * (H / 2 - 10 * dpr);
function rendreEQ(g, W, H, dpr, spectre, sr, freqs, reponse, points, coul, survol) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  g.lineWidth = 1;
  [100, 1000, 10000].forEach((f) => { const x = Math.round(fX(f, W, dpr)) + 0.5; g.strokeStyle = TRAIT + '.08)'; g.beginPath(); g.moveTo(x, 0); g.lineTo(x, H); g.stroke(); });
  [-12, -6, 0, 6, 12].forEach((db) => { const y = Math.round(eqY(db, H, dpr)) + 0.5; g.strokeStyle = TRAIT + (db ? '.06)' : '.16)'); g.beginPath(); g.moveTo(0, y); g.lineTo(W, y); g.stroke(); });
  g.font = '400 ' + Math.round(9 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = C.dim; g.textBaseline = 'top'; g.textAlign = 'left';
  [[100, '100'], [1000, '1k'], [10000, '10k']].forEach(([f, s]) => g.fillText(s, fX(f, W, dpr) + 3 * dpr, H - 12 * dpr));
  if (spectre) {
    g.beginPath(); const n = spectre.length;
    for (let x = 0; x <= W; x += 2 * dpr) {
      const f = fHz(x, W, dpr), b = clamp(Math.round(f / (sr / 2) * n), 1, n - 1), db = spectre[b];
      const y = H - clamp((db + 100) / 90, 0, 1) * H * 0.9;
      x ? g.lineTo(x, y) : g.moveTo(x, y);
    }
    g.lineTo(W, H); g.lineTo(0, H); g.closePath(); g.fillStyle = TRAIT + '.07)'; g.fill();
  }
  // hors de la bande laissee par les filtres : voile
  const lc = points.find((p) => p.type === 'lc'), hc = points.find((p) => p.type === 'hc');
  if (lc && hc) { g.fillStyle = 'rgba(10,11,13,.45)'; const xl = fX(lc.f, W, dpr), xh = fX(hc.f, W, dpr); g.fillRect(0, 0, xl, H); g.fillRect(xh, 0, W - xh, H); }
  if (reponse) {
    g.beginPath();
    for (let i = 0; i < freqs.length; i++) { const x = fX(freqs[i], W, dpr), y = clamp(eqY(20 * Math.log10(Math.max(1e-6, reponse[i])), H, dpr), -2, H + 2); i ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.strokeStyle = coul; g.lineWidth = 2 * dpr; g.stroke();
  }
  let nb = 0;
  points.forEach((b, i) => {
    const x = fX(b.f, W, dpr), filtre = b.type === 'lc' || b.type === 'hc', y = eqY(filtre ? -3 : b.g, H, dpr), on = survol === i;
    if (filtre) {   // trait pointille vertical + losange
      g.strokeStyle = alpha(coul, on ? 0.5 : 0.22); g.lineWidth = 1 * dpr; g.setLineDash([3 * dpr, 3 * dpr]); g.beginPath(); g.moveTo(x, 0); g.lineTo(x, H); g.stroke(); g.setLineDash([]);
      const r = (on ? 7 : 6) * dpr; g.beginPath(); g.moveTo(x, y - r); g.lineTo(x + r, y); g.lineTo(x, y + r); g.lineTo(x - r, y); g.closePath();
      g.fillStyle = on ? coul : C.fond; g.fill(); g.strokeStyle = coul; g.lineWidth = 1.5 * dpr; g.stroke();
      g.fillStyle = C.dim; g.font = '600 ' + Math.round(8 * dpr) + 'px "Lexend Exa", sans-serif'; g.textAlign = 'center'; g.textBaseline = 'top';
      g.fillText(b.type === 'lc' ? 'LC' : 'HC', x, y + r + 3 * dpr);
      return;
    }
    nb++;
    g.beginPath(); g.arc(x, y, 5 * dpr, 0, 2 * Math.PI); g.fillStyle = on ? coul : C.fond; g.fill();
    g.strokeStyle = coul; g.lineWidth = 1.5 * dpr; g.stroke();
    g.fillStyle = on ? C.fond : C.text; g.font = '600 ' + Math.round(8 * dpr) + 'px "Lexend Exa", sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
    g.fillText(String(nb), x, y + 0.5 * dpr);
  });
  if (survol >= 0 && points[survol]) {
    const b = points[survol], filtre = b.type === 'lc' || b.type === 'hc';
    g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = C.text; g.textAlign = 'right'; g.textBaseline = 'top';
    const t = filtre ? (b.type === 'lc' ? 'Coupe-bas ' : 'Coupe-haut ') + ((b.type === 'lc' && b.f <= 20.5) || (b.type === 'hc' && b.f >= 19999) ? 'ouvert' : hzTexte(b.f)) + '  24 dB/oct'
      : hzTexte(b.f) + '  ' + (b.g > 0 ? '+' : '') + b.g.toFixed(1) + ' dB' + (b.type === 'peaking' ? '  Q ' + b.q.toFixed(1) : '');
    g.fillText(t, W - 6 * dpr, 5 * dpr);
  }
}

// ---------------------------------------------------------------------------------------------
// Ecran de la reverbe (repris de CCB Reverb, aux couleurs Droz) : la bande Focus eclairee en orange (courbe reelle
// des filtres 12 dB/oct) avec ses deux poignees, et derriere la queue comme une brume de particules qui monte de la
// bande : elle s'allume avec le niveau de la reverbe, s'etend avec Size et Decay, se fige (bleu) en Freeze.
const ECRAN = { haut: 24, bas: 16, dbTop: 6, dbBas: -42 };
function zoneReverbe(W, H, dpr) { const x = 10 * dpr, y = ECRAN.haut * dpr; return { x, y, w: W - 20 * dpr, h: H - (ECRAN.haut + ECRAN.bas) * dpr }; }
const rvX = (z, f) => z.x + Math.log(clamp(f, 20, 20000) / 20) / Math.log(1000) * z.w;
const rvF = (z, x) => 20 * Math.pow(1000, clamp((x - z.x) / Math.max(1, z.w), 0, 1));
const rvY = (z, db) => z.y + (ECRAN.dbTop - clamp(db, ECRAN.dbBas, ECRAN.dbTop)) / (ECRAN.dbTop - ECRAN.dbBas) * z.h;
function creerBrume() {
  let s = 0x5EED; const rnd = () => { s = (s * 16807) % 2147483647; return s / 2147483647; };
  const parts = Array.from({ length: 110 }, () => ({ vivant: false }));
  const naitre = (p, e, init) => {
    const lo = Math.log(e.lo / 20) / Math.log(1000), hi = Math.log(e.hi / 20) / Math.log(1000), c = 0.5 * (rnd() + rnd());
    const dN = Math.log(e.decay / 0.2) / Math.log(100), sz = e.size;
    p.x = clamp(lo + (hi - lo) * c, 0, 1); p.y = rnd() * 0.08;
    p.vie = (1.4 + 5.5 * dN) * (0.7 + 0.6 * rnd()); p.vy = (0.25 + 0.7 * dN) / p.vie * (0.6 + 0.8 * rnd());
    p.vx = (rnd() * 2 - 1) * (0.008 + 0.035 * sz); p.r = 0.6 + 0.7 * rnd(); p.eclat = 0.6 + 0.8 * rnd();
    p.age = init ? rnd() * p.vie : 0; if (init) p.y += p.vy * p.age; p.vivant = true;
  };
  const b = { niveau: 0, gel: 0, init: false };
  b.avancer = (dt, e) => {
    if (!b.init) { parts.forEach((p) => naitre(p, e, true)); b.init = true; }
    const cible = clamp((20 * Math.log10(e.wet + 1e-7) + 60) / 54, 0, 1), k = cible > b.niveau ? 1 - Math.exp(-dt / 0.12) : 1 - Math.exp(-dt / 0.9);
    b.niveau += (cible - b.niveau) * k; b.gel += (e.freeze - b.gel) * (1 - Math.exp(-dt / 0.1));
    const mdt = dt * (1 - b.gel);
    for (const p of parts) { if (!p.vivant) continue; p.age += mdt; p.x += p.vx * mdt; p.y += p.vy * mdt; p.vx += (rnd() * 2 - 1) * 0.004 * mdt; if (p.age >= p.vie || p.x < -0.05 || p.x > 1.05) p.vivant = false; }
    if (1 - b.gel > 0.01) for (const p of parts) if (!p.vivant) naitre(p, e, false);
  };
  b.parts = parts;
  return b;
}
function rendreReverbe(g, W, H, dpr, e, brume, survol) {
  g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = C.fond; g.fillRect(0, 0, W, H);
  const z = zoneReverbe(W, H, dpr), gel = brume.gel, coulBande = gel > 0.5 ? PISTES[1] : C.accent;
  // lueur au bas de l'ecran
  const gr = g.createLinearGradient(0, 0, 0, H); gr.addColorStop(0, 'rgba(255,91,31,0)'); gr.addColorStop(1, alpha(coulBande, 0.07)); g.fillStyle = gr; g.fillRect(0, 0, W, H);
  // grille
  g.lineWidth = 1; g.font = '400 ' + Math.round(9 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.textAlign = 'center'; g.textBaseline = 'top';
  for (const f of [20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000]) { const x = Math.round(rvX(z, f)) + 0.5; g.strokeStyle = TRAIT + '.06)'; g.beginPath(); g.moveTo(x, z.y); g.lineTo(x, z.y + z.h); g.stroke(); g.fillStyle = C.dim; g.fillText(f >= 1000 ? f / 1000 + 'k' : String(f), x, z.y + z.h + 3 * dpr); }
  for (const d of [0, -12, -24, -36]) { const y = Math.round(rvY(z, d)) + 0.5; g.strokeStyle = TRAIT + (d ? '.05)' : '.12)'); g.beginPath(); g.moveTo(z.x, y); g.lineTo(z.x + z.w, y); g.stroke(); }
  // brume
  g.save(); g.beginPath(); g.rect(z.x, z.y, z.w, z.h); g.clip();
  const base = (18 + 52 * e.size) * (z.h / 260), eclat = 0.05 + 0.55 * brume.niveau, wid = clamp(e.width, 0, 1.5);
  const coulB = gel > 0.5 ? [79, 184, 232] : [255, 170, 130];
  for (const p of brume.parts) {
    if (!p.vivant) continue;
    const t = p.age / p.vie, env = Math.sin(Math.PI * clamp(t, 0, 1)), a = clamp(env * eclat * p.eclat * 0.55, 0, 1);
    if (a < 0.004) continue;
    const r = base * p.r * (1 + 0.9 * t) * (0.75 + 0.25 * wid) * dpr, px = z.x + p.x * z.w, py = z.y + z.h - p.y * z.h;
    const rg = g.createRadialGradient(px, py, 0, px, py, r);
    rg.addColorStop(0, 'rgba(' + coulB + ',' + a + ')'); rg.addColorStop(0.35, 'rgba(' + coulB + ',' + a * 0.55 + ')'); rg.addColorStop(0.7, 'rgba(' + coulB + ',' + a * 0.12 + ')'); rg.addColorStop(1, 'rgba(' + coulB + ',0)');
    g.fillStyle = rg; g.fillRect(px - r, py - r, 2 * r, 2 * r);
  }
  g.restore();
  // bande Focus : voile hors bande, courbe reelle des filtres, poignees
  const xl = rvX(z, e.lo), xh = rvX(z, e.hi);
  g.fillStyle = 'rgba(10,11,13,.5)'; g.fillRect(z.x, z.y, Math.max(0, xl - z.x), z.h); g.fillRect(xh, z.y, Math.max(0, z.x + z.w - xh), z.h);
  g.beginPath();
  for (let x = z.x; x <= z.x + z.w + 0.5; x += 2 * dpr) { const y = rvY(z, e.reponse(rvF(z, x))); x === z.x ? g.moveTo(x, y) : g.lineTo(x, y); }
  g.strokeStyle = coulBande; g.lineWidth = 2 * dpr; g.shadowColor = coulBande; g.shadowBlur = (4 + 6 * brume.niveau) * dpr; g.stroke(); g.shadowBlur = 0;
  g.lineTo(z.x + z.w, z.y + z.h); g.lineTo(z.x, z.y + z.h); g.closePath();
  const fg = g.createLinearGradient(0, rvY(z, 0), 0, z.y + z.h); fg.addColorStop(0, alpha(coulBande, 0.10 + 0.22 * brume.niveau)); fg.addColorStop(1, alpha(coulBande, 0.015)); g.fillStyle = fg; g.fill();
  g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif';
  [[xl, e.lo, 'LOW '], [xh, e.hi, 'HIGH ']].forEach(([x, f, nom], h) => {
    const y = rvY(z, -3), actif = survol === h || survol === 2, r = (actif ? 7 : 6) * dpr;
    g.strokeStyle = alpha(coulBande, actif ? 0.5 : 0.22); g.lineWidth = 1 * dpr; g.setLineDash([3 * dpr, 3 * dpr]); g.beginPath(); g.moveTo(x, z.y); g.lineTo(x, z.y + z.h); g.stroke(); g.setLineDash([]);
    g.beginPath(); g.arc(x, y, r, 0, 2 * Math.PI); g.fillStyle = C.fond; g.fill(); g.strokeStyle = actif ? C.text : coulBande; g.lineWidth = 2 * dpr; g.stroke();
    const txt = nom + hzTexte(f), lt = g.measureText(txt).width;
    let gauche = !h; if (h && x + 10 * dpr + lt > z.x + z.w - 4 * dpr) gauche = true; if (!h && x - 10 * dpr - lt < z.x + 4 * dpr) gauche = false;   // l'etiquette va du cote ou elle tient
    g.fillStyle = actif ? C.text : alpha('#eceff1', 0.75); g.textAlign = gauche ? 'right' : 'left'; g.textBaseline = 'middle';
    g.fillText(txt, gauche ? x - 10 * dpr : x + 10 * dpr, y + (h ? -18 : 18) * dpr);
  });
  // informations
  g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.fillStyle = alpha('#eceff1', 0.8); g.textAlign = 'left'; g.textBaseline = 'middle';
  g.fillText('DECAY ' + (e.decay < 1 ? Math.round(e.decay * 1000) + ' ms' : e.decay.toFixed(2) + ' s') + '  //  SIZE ' + Math.round(e.size * 100) + ' %  //  PRE ' + Math.round(e.pre) + ' ms', z.x, 12 * dpr);
  g.textAlign = 'right'; g.font = '600 ' + Math.round(9 * dpr) + 'px "Lexend Exa", sans-serif';
  g.fillStyle = e.vintage ? C.accent : C.dim; g.fillText(e.vintage ? 'VINTAGE // 24 kHz' : 'MODERN', z.x + z.w, 12 * dpr);
  if (gel > 0.02) { g.fillStyle = alpha(PISTES[1], gel); g.fillText('FREEZE', z.x + z.w - (e.vintage ? 140 : 70) * dpr, 12 * dpr); }
}

G.DrozTuneVisuel = { C, PISTES, alpha, rendreJauge, rendreFrise, rendreVignette, rendreEQ, rendreReverbe, creerBrume, zoneReverbe, rvX, rvF, rvY, fX, fHz, eqY, hzTexte };
})(window);
