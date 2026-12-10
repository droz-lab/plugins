// DrozTune : le visuel. Meme charte que Derive : fond noir, geometries en traits fins, fractale qui tourne
// au centre, orange pour ce qui joue.
// La roue : les 12 notes en couronne (Do en haut, sens horaire), chaque secteur sa geometrie, allumee si la
// note est dans la gamme. Une spirale des octaves y trace la voix : blanc = la voix d'origine, orange = la voix
// corrigee. Au centre, la fractale a autant de cotes que la gamme a de notes ; elle se tord quand la voix est
// fausse et s'aligne en etoile nette quand elle est juste.
// La frise : la hauteur dans le temps, lignes des notes de la gamme, blanc = origine, orange = sortie.
// Ce fichier decrit le visuel du futur plugin (classe Visual de droz::ui).
(function (G) {
'use strict';
const D = G.DrozTune;
const TRAIT = 'rgba(236,239,241,', ORANGE = 'rgba(255,91,31,';
const angleNote = (pc) => -Math.PI / 2 + pc * Math.PI / 6;   // angle ecran
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);

// ---------------------------------------------------------------------------------------------
// Fond de la roue (repeint quand la gamme change)
const MOTIFS = [
  (g, S, C, a, l) => { for (let k = -20; k <= 20; k++) { const b = a + k * l / 40; g.beginPath(); g.moveTo(C + Math.cos(b) * S * 0.09, C + Math.sin(b) * S * 0.09); g.lineTo(C + Math.cos(b) * S, C + Math.sin(b) * S); g.stroke(); } },
  (g, S, C, a, l) => { for (let r = S * 0.09, p = S * 0.03; r < S * 0.75; r += p, p = Math.max(p * 0.92, S * 0.004)) { g.beginPath(); g.arc(C, C, r, a - l, a + l); g.stroke(); } },
  (g, S, C, a, l, zx, zy) => { for (let r = S * 0.2; r > 1; r *= 0.85) { g.beginPath(); g.arc(zx, zy, r, 0, 2 * Math.PI); g.stroke(); } },
  (g, S, C, a, l, zx, zy) => { for (let k = 0, r = S * 0.24; k < 24 && r > 1; k++, r *= 0.87) { g.beginPath(); for (let j = 0; j <= 3; j++) { const b = a + k * 0.23 + j * 2 * Math.PI / 3; const x = zx + Math.cos(b) * r, y = zy + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); } g.stroke(); } },
  (g, S, C, a, l, zx, zy) => { for (let bras = 0; bras < 5; bras++) { g.beginPath(); for (let j = 0; j < 400; j++) { const th = j * 0.05, r = S * 0.004 * Math.exp(0.2 * th); if (r > S * 0.25) break; const b = th + bras * 2 * Math.PI / 5; const x = zx + Math.cos(b) * r, y = zy + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); } g.stroke(); } },
  (g, S, C, a, l) => { for (let r0 = S * 0.1; r0 < S * 0.75; r0 += S * 0.03) { g.beginPath(); for (let j = 0; j <= 40; j++) { const b = a - l + j * l * 2 / 40, r = r0 * (1 + 0.05 * Math.sin(j * 1.2 + r0 / S * 30)); const x = C + Math.cos(b) * r, y = C + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); } g.stroke(); } },
];

function peindreRoue(px, dpr, tonique, gamme) {
  const c = document.createElement('canvas'); c.width = c.height = px;
  const g = c.getContext('2d'), S = px, C = S / 2, l = Math.PI / 12, lw = Math.max(1, dpr);
  const deg = (D.GAMMES[gamme] || D.GAMMES.chromatique).deg, dans = new Array(12).fill(false);
  deg.forEach((d) => { dans[(d + tonique) % 12] = true; });
  g.fillStyle = '#0a0b0d'; g.fillRect(0, 0, S, S);
  for (let pc = 0; pc < 12; pc++) {
    const a = angleNote(pc);
    g.save(); g.beginPath(); g.moveTo(C, C); g.arc(C, C, S, a - l, a + l); g.closePath(); g.clip();
    g.lineWidth = lw; g.strokeStyle = TRAIT + (dans[pc] ? (pc === tonique ? '.24)' : '.15)') : '.045)');
    MOTIFS[pc % MOTIFS.length](g, S, C, a, l, C + Math.cos(a) * S * 0.3, C + Math.sin(a) * S * 0.3);
    g.restore();
  }
  g.strokeStyle = TRAIT + '.2)'; g.lineWidth = lw;
  for (let pc = 0; pc < 12; pc++) { const a = angleNote(pc) + l; g.beginPath(); g.moveTo(C + Math.cos(a) * S * 0.07, C + Math.sin(a) * S * 0.07); g.lineTo(C + Math.cos(a) * S, C + Math.sin(a) * S); g.stroke(); }
  let r = g.createRadialGradient(C, C, 0, C, C, S * 0.2);
  r.addColorStop(0, 'rgba(10,11,13,1)'); r.addColorStop(0.5, 'rgba(10,11,13,.95)'); r.addColorStop(1, 'rgba(10,11,13,0)');
  g.fillStyle = r; g.fillRect(0, 0, S, S);
  r = g.createRadialGradient(C, C, S * 0.44, C, C, S * 0.75);
  r.addColorStop(0, 'rgba(10,11,13,0)'); r.addColorStop(1, 'rgba(10,11,13,.85)');
  g.fillStyle = r; g.fillRect(0, 0, S, S);
  return { c, dans };
}

// position sur la spirale : angle = note, rayon = octave (dans la tessiture du fichier)
function surSpirale(m, S, bas, haut) {
  const u = clamp((m - bas) / Math.max(1, haut - bas), 0, 1), r = S * (0.17 + 0.25 * u), a = angleNote(((m % 12) + 12) % 12);
  return [S / 2 + Math.cos(a) * r, S / 2 + Math.sin(a) * r];
}

/** etat = { S, dpr, t, fond, dans, tonique, nDeg, bas, haut, brut: [midi...], sortie: [midi...] (traine, la plus recente en dernier),
            ecart (demi-tons, voix - note), niveau, cible (midi ou null), joue, traite } */
function rendreRoue(g, e) {
  const S = e.S, C = S / 2, dpr = e.dpr;
  g.setTransform(1, 0, 0, 1, 0, 0); g.drawImage(e.fond, 0, 0);
  // fractale : cotes = notes de la gamme ; torsion = justesse
  const faux = clamp(Math.abs(e.ecart || 0) * 2, 0, 1), cotes = Math.max(3, e.nDeg);
  const rot = (e.cible != null ? angleNote(((Math.round(e.cible) % 12) + 12) % 12) + Math.PI / 2 : 0) + e.t * 0.08;
  const torsion = 0.03 + faux * 0.45 * Math.sin(e.t * 1.3), souffle = 1 + e.niveau * 1.5;
  g.lineWidth = Math.max(1, dpr);
  for (let j = 0; j < 30; j++) {
    const r = S * 0.155 * Math.pow(0.9, j) * souffle;
    if (r < 2) break;
    g.strokeStyle = j % 3 === 0 && e.joue ? ORANGE + (0.15 + 0.55 * (1 - faux) * (1 - j / 30)).toFixed(3) + ')' : TRAIT + (0.06 + 0.12 * (1 - j / 30)).toFixed(3) + ')';
    g.beginPath();
    for (let q = 0; q <= cotes; q++) { const b = rot * (j % 2 ? -1 : 1) + j * torsion + q * 2 * Math.PI / cotes; const x = C + Math.cos(b) * r, y = C + Math.sin(b) * r; q ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.stroke();
  }
  // guide de la spirale
  g.strokeStyle = TRAIT + '.14)'; g.lineWidth = Math.max(1, dpr); g.setLineDash([2 * dpr, 4 * dpr]); g.beginPath();
  for (let m = e.bas, i = 0; m <= e.haut; m += 0.1, i++) { const [x, y] = surSpirale(m, S, e.bas, e.haut); i ? g.lineTo(x, y) : g.moveTo(x, y); }
  g.stroke(); g.setLineDash([]);
  // noms des notes
  g.font = '400 ' + Math.round(Math.max(10, S / 44)) + 'px "Lexend Exa", sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
  const pcCible = e.cible != null ? ((Math.round(e.cible) % 12) + 12) % 12 : -1;
  for (let pc = 0; pc < 12; pc++) {
    const a = angleNote(pc), x = C + Math.cos(a) * S * 0.455, y = C + Math.sin(a) * S * 0.455;
    g.fillStyle = pc === pcCible && e.joue ? '#ff5b1f' : e.dans[pc] ? '#eceff1' : 'rgba(142,151,159,.45)';
    g.fillText(D.NOTES_FR[pc].toUpperCase(), x, y);
  }
  // traines
  const traine = (pts, coul, larg) => {
    g.lineWidth = larg * dpr; let prev = null;
    for (let i = 0; i < pts.length; i++) {
      const m = pts[i];
      if (!m) { prev = null; continue; }
      const p = surSpirale(m, S, e.bas, e.haut);
      if (prev && Math.abs(pts[i - 1] - m) < 3) { g.strokeStyle = coul + (0.08 + 0.8 * i / pts.length).toFixed(3) + ')'; g.beginPath(); g.moveTo(prev[0], prev[1]); g.lineTo(p[0], p[1]); g.stroke(); }
      prev = p;
    }
  };
  traine(e.brut, TRAIT, 1.5);
  traine(e.sortie, ORANGE, 2);
  const b = e.brut[e.brut.length - 1], s = e.sortie[e.sortie.length - 1];
  if (b && s) {
    const pb = surSpirale(b, S, e.bas, e.haut), ps = surSpirale(s, S, e.bas, e.haut);
    g.strokeStyle = TRAIT + '.5)'; g.lineWidth = Math.max(1, dpr); g.setLineDash([3 * dpr, 3 * dpr]);
    g.beginPath(); g.moveTo(pb[0], pb[1]); g.lineTo(ps[0], ps[1]); g.stroke(); g.setLineDash([]);
    g.fillStyle = e.traite ? 'rgba(236,239,241,.7)' : '#eceff1'; g.beginPath(); g.arc(pb[0], pb[1], (e.traite ? 3.5 : 5.5) * dpr, 0, 2 * Math.PI); g.fill();
    g.fillStyle = '#ff5b1f'; g.beginPath(); g.arc(ps[0], ps[1], (e.traite ? 6 : 3.5) * dpr, 0, 2 * Math.PI); g.fill();
    if (e.traite) { g.strokeStyle = '#ff5b1f'; g.lineWidth = 2 * dpr; g.beginPath(); g.arc(ps[0], ps[1], (10 + 20 * e.niveau) * dpr, 0, 2 * Math.PI); g.stroke(); }
  }
}

// ---------------------------------------------------------------------------------------------
// La frise : hauteur dans le temps. d = { hop, fs, brut: Float32Array midi (0 = rien), sortie, rms, duree, dans, tonique }
// vue = { t0, t1 } secondes ; pos = tete de lecture (s). Renvoie la zone de l'apercu (pour les clics).
function rendreFrise(g, W, H, dpr, d, vue, pos) {
  g.setTransform(1, 0, 0, 1, 0, 0);
  g.fillStyle = '#0a0b0d'; g.fillRect(0, 0, W, H);
  const hA = Math.round(30 * dpr), hP = H - hA - 6 * dpr, gauche = Math.round(44 * dpr);
  if (!d) return { hA, hP };
  const tX = (t) => gauche + (t - vue.t0) / (vue.t1 - vue.t0) * (W - gauche);
  // tessiture visible
  let lo = 200, hi = -200;
  const k0 = Math.max(0, Math.floor(vue.t0 * d.fs / d.hop)), k1 = Math.min(d.brut.length - 1, Math.ceil(vue.t1 * d.fs / d.hop));
  for (let k = k0; k <= k1; k++) { const m = d.brut[k]; if (m) { lo = Math.min(lo, m, d.sortie[k] || m); hi = Math.max(hi, m, d.sortie[k] || m); } }
  if (lo > hi) { lo = d.bas; hi = d.haut; }
  lo = Math.floor(lo) - 2; hi = Math.ceil(hi) + 2; if (hi - lo < 8) { const c = (hi + lo) / 2; lo = Math.floor(c - 4); hi = Math.ceil(c + 4); }
  const marge = 10 * dpr, mY = (m) => hP - marge - (m - lo) / (hi - lo) * (hP - 2 * marge);
  g.font = '400 ' + Math.round(10 * dpr) + 'px "Hanken Grotesk", sans-serif'; g.textAlign = 'right'; g.textBaseline = 'middle';
  const pas = Math.max(1, Math.ceil(12 * dpr / (hP / (hi - lo))));
  for (let m = lo; m <= hi; m++) {
    const pc = ((m % 12) + 12) % 12, y = Math.round(mY(m)) + 0.5;
    g.strokeStyle = d.dans[pc] ? TRAIT + (pc === d.tonique ? '.28)' : '.16)') : TRAIT + '.05)'; g.lineWidth = 1;
    g.beginPath(); g.moveTo(gauche, y); g.lineTo(W, y); g.stroke();
    if (d.dans[pc] && (m - lo) % pas === 0) { g.fillStyle = pc === d.tonique ? '#eceff1' : '#8e979f'; g.fillText(D.nomNote(m), gauche - 6 * dpr, y); }
  }
  // courbes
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
  courbe(d.brut, TRAIT + '.7)', 1.5);
  courbe(d.sortie, '#ff5b1f', 2);
  // tete de lecture
  const xp = tX(pos);
  if (xp >= gauche) { g.strokeStyle = '#ff5b1f'; g.lineWidth = 2 * dpr; g.beginPath(); g.moveTo(xp, 0); g.lineTo(xp, hP); g.stroke(); }
  // apercu de tout le fichier : enveloppe, fenetre visible, tete
  const yA = H - hA;
  g.fillStyle = '#16181b'; g.fillRect(0, yA, W, hA);
  g.fillStyle = TRAIT + '.35)';
  const n = d.rms.length; let mx = 1e-9; for (let k = 0; k < n; k++) mx = Math.max(mx, d.rms[k]);
  for (let x = 0; x < W; x += Math.max(1, dpr)) { const k = Math.floor(x / W * n), h = Math.sqrt(d.rms[k] / mx) * (hA - 6 * dpr); g.fillRect(x, yA + (hA - h) / 2, Math.max(1, dpr), h); }
  g.strokeStyle = TRAIT + '.6)'; g.lineWidth = Math.max(1, dpr);
  g.strokeRect(vue.t0 / d.duree * W + 0.5, yA + 0.5, Math.max(2, (vue.t1 - vue.t0) / d.duree * W) - 1, hA - 1);
  g.fillStyle = '#ff5b1f'; g.fillRect(pos / d.duree * W - dpr, yA, 2 * dpr, hA);
  return { hA, hP, gauche };
}

G.DrozTuneVisuel = { peindreRoue, rendreRoue, rendreFrise, surSpirale };
})(window);
