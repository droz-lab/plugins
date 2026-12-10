// Derive : le visuel du pad. L'image subit ce que subit le son, au meme dosage, dans le meme ordre et
// cale au meme tempo. Crush pixelise, Stretch etire une tranche figee (Stretch 2 dans l'autre sens), Stutter
// repete en mosaique (Stutter 2 en bandes qui s'eteignent), Gate clignote, Filtre floute ou detoure ou ne garde
// qu'une bande, Disto sature, tremble et replie les couleurs.
// Ce fichier decrit le visuel du futur plugin (classe Visual de droz::ui).
(function (G) {
'use strict';
const D = G.Derive;
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const toile = () => { const c = document.createElement('canvas'); return { c, g: c.getContext('2d') }; };
const filtreOk = (() => { try { const g = document.createElement('canvas').getContext('2d'); g.filter = 'blur(1px)'; return g.filter === 'blur(1px)'; } catch (e) { return false; } })();
const ORDRE = ['stutter', 'stutter2', 'stretch', 'stretch2', 'disto', 'filtredisto', 'filtre', 'delai', 'crush'];
const idx = (id) => D.ZONES.findIndex((z) => z.id === id);

// ---------------------------------------------------------------------------------------------
// Le fond : noir, chaque zone a sa geometrie en traits fins (pas de couleur : l'orange est pour ce qui joue).
// Le motif dit ce que fait l'effet : rayons etires (Stretch), arcs serres (Stretch 2), damier (Gate),
// anneaux pleins (Gate 2), cercles qui se resserrent (Filtre), tunnel de triangles (Delai), tapis de
// Sierpinski (Stutter), triangle de Sierpinski (Stutter 2), trame de points (Crush), dents de scie (Disto),
// spirale (Filtre + Disto). Le centre est un trou noir : le son propre.
const TRAIT = 'rgba(236,239,241,';
function peindreFond(px, dpr) {
  const c = document.createElement('canvas'); c.width = c.height = px;
  const g = c.getContext('2d'), S = px, C = S / 2, n = D.ZONES.length, larg = 2 * Math.PI / n;
  g.fillStyle = '#0a0b0d'; g.fillRect(0, 0, S, S);
  const lw = Math.max(1, dpr);
  D.ZONES.forEach((z, i) => {
    const a = -z.angle * Math.PI / 180; // angle ecran (y vers le bas)
    g.save();
    g.beginPath(); g.moveTo(C, C); g.arc(C, C, S, a - larg / 2, a + larg / 2); g.closePath(); g.clip();
    g.lineWidth = lw; g.strokeStyle = TRAIT + '.16)'; g.fillStyle = TRAIT + '.07)';
    const zx = C + Math.cos(a) * S * 0.33, zy = C + Math.sin(a) * S * 0.33;
    MOTIFS[z.type](g, S, C, a, larg, zx, zy, lw, i);
    g.restore();
  });
  // frontieres des zones, fines et coupantes
  g.strokeStyle = TRAIT + '.22)'; g.lineWidth = lw;
  for (let i = 0; i < n; i++) {
    const a = -D.ZONES[i].angle * Math.PI / 180 + larg / 2;
    g.beginPath(); g.moveTo(C + Math.cos(a) * S * 0.06, C + Math.sin(a) * S * 0.06); g.lineTo(C + Math.cos(a) * S, C + Math.sin(a) * S); g.stroke();
  }
  // trou noir au centre, et le bord qui s'enfonce dans l'ombre
  let r = g.createRadialGradient(C, C, 0, C, C, S * 0.22);
  r.addColorStop(0, 'rgba(10,11,13,1)'); r.addColorStop(0.45, 'rgba(10,11,13,.96)'); r.addColorStop(1, 'rgba(10,11,13,0)');
  g.fillStyle = r; g.fillRect(0, 0, S, S);
  r = g.createRadialGradient(C, C, S * 0.45, C, C, S * 0.75);
  r.addColorStop(0, 'rgba(10,11,13,0)'); r.addColorStop(1, 'rgba(10,11,13,.85)');
  g.fillStyle = r; g.fillRect(0, 0, S, S);
  return c;
}
const MOTIFS = {
  stretch(g, S, C, a, larg, zx, zy, lw, i) {
    const pairs = i === 0;
    if (pairs) { // rayons denses, etires vers l'exterieur
      for (let k = -40; k <= 40; k++) {
        const b = a + k * larg / 80; g.beginPath(); g.moveTo(C + Math.cos(b) * S * 0.08, C + Math.sin(b) * S * 0.08); g.lineTo(C + Math.cos(b) * S, C + Math.sin(b) * S); g.stroke();
      }
    } else { // arcs serres, de plus en plus proches : un grain qui monte
      for (let r = S * 0.08, p = S * 0.03; r < S * 0.75; r += p, p = Math.max(p * 0.93, S * 0.004)) { g.beginPath(); g.arc(C, C, r, a - larg, a + larg); g.stroke(); }
    }
  },
  gate(g, S, C, a, larg, zx, zy, lw, i) {
    if (D.ZONES[i].id === 'gate') { // damier polaire
      for (let ri = 0; ri < 18; ri++) for (let ai = -8; ai < 8; ai++) {
        if ((ri + ai) & 1) continue;
        const r0 = S * (0.08 + ri * 0.04), b0 = a + ai * larg / 8;
        g.beginPath(); g.arc(C, C, r0, b0, b0 + larg / 8); g.arc(C, C, r0 + S * 0.04, b0 + larg / 8, b0, true); g.closePath(); g.fill();
      }
    } else { // anneaux pleins reguliers, de plus en plus fins
      for (let r = S * 0.08, p = S * 0.05; r < S * 0.75; r += p * 2, p = Math.max(p * 0.9, S * 0.004)) { g.beginPath(); g.arc(C, C, r, a - larg, a + larg); g.arc(C, C, r + p, a + larg, a - larg, true); g.closePath(); g.fill(); }
    }
  },
  gatelibre(g, S, C) { // anneaux ondules qui se croisent : un moire, rien n'est aligne sur une grille
    for (let r0 = S * 0.1; r0 < S * 0.75; r0 += S * 0.022) {
      g.beginPath();
      for (let j = 0; j <= 180; j++) { const b = j / 180 * 2 * Math.PI, r = r0 * (1 + 0.06 * Math.sin(b * 7 + r0 / S * 40)); const x = C + Math.cos(b) * r, y = C + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
    }
  },
  filtre(g, S, C, a, larg, zx, zy) { // cercles autour du coeur de la zone, qui se resserrent : une resonance
    for (let r = S * 0.25, k = 0; r > 1; r *= 0.86, k++) { g.beginPath(); g.arc(zx, zy, r, 0, 2 * Math.PI); g.stroke(); }
  },
  delai(g, S, C, a, larg, zx, zy) { // tunnel de triangles tournants
    for (let k = 0, r = S * 0.3; k < 26 && r > 1; k++, r *= 0.88) {
      g.beginPath();
      for (let j = 0; j <= 3; j++) { const b = a + k * 0.21 + j * 2 * Math.PI / 3; const x = zx + Math.cos(b) * r, y = zy + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
    }
  },
  stutter(g, S, C, a, larg, zx, zy, lw, i) {
    if (D.ZONES[i].id === 'stutter') { // tapis de Sierpinski : un carre redecoupe a l'infini
      const tapis = (x, y, t, n) => {
        if (n === 0 || t < 3) return;
        const u = t / 3; g.fillRect(x + u, y + u, u, u);
        for (let p = 0; p < 3; p++) for (let q = 0; q < 3; q++) if (p !== 1 || q !== 1) tapis(x + p * u, y + q * u, u, n - 1);
      };
      const t = S * 0.5; g.strokeRect(zx - t / 2, zy - t / 2, t, t); tapis(zx - t / 2, zy - t / 2, t, 4);
    } else { // triangle de Sierpinski
      const tri = (x1, y1, x2, y2, x3, y3, n) => {
        if (n === 0) { g.beginPath(); g.moveTo(x1, y1); g.lineTo(x2, y2); g.lineTo(x3, y3); g.closePath(); g.stroke(); return; }
        const m = (p, q) => (p + q) / 2;
        tri(x1, y1, m(x1, x2), m(y1, y2), m(x1, x3), m(y1, y3), n - 1);
        tri(m(x1, x2), m(y1, y2), x2, y2, m(x2, x3), m(y2, y3), n - 1);
        tri(m(x1, x3), m(y1, y3), m(x2, x3), m(y2, y3), x3, y3, n - 1);
      };
      const r = S * 0.3, p = (k) => [zx + Math.cos(a + k * 2 * Math.PI / 3) * r, zy + Math.sin(a + k * 2 * Math.PI / 3) * r];
      const [p1, p2, p3] = [p(0), p(1), p(2)]; tri(p1[0], p1[1], p2[0], p2[1], p3[0], p3[1], 5);
    }
  },
  crush(g, S, C) { // trame : des points de plus en plus gros vers le bord
    for (let y = 0; y < S; y += S / 64) for (let x = 0; x < S; x += S / 64) {
      const r = Math.hypot(x - C, y - C) / S, t = Math.max(0.6, r * 9);
      g.fillRect(x, y, t, t);
    }
  },
  disto(g, S, C, a, larg) { // dents de scie : des anneaux qui se brisent
    for (let r0 = S * 0.1; r0 < S * 0.75; r0 += S * 0.035) {
      g.beginPath();
      for (let j = 0; j <= 60; j++) { const b = a - larg + j * larg * 2 / 60, r = r0 + ((j % 4) - 1.5) * S * 0.006 * (r0 / S * 6); const x = C + Math.cos(b) * r, y = C + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
    }
  },
  filtredisto(g, S, C, a, larg, zx, zy) { // spirale logarithmique, plusieurs bras
    for (let bras = 0; bras < 6; bras++) {
      g.beginPath();
      for (let j = 0; j < 400; j++) { const th = j * 0.05, r = S * 0.004 * Math.exp(0.18 * th); if (r > S * 0.3) break; const b = th + bras * Math.PI / 3; const x = zx + Math.cos(b) * r, y = zy + Math.sin(b) * r; j ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
    }
  },
};

/** La matiere vivante au centre : une fractale de polygones tournants (le nombre de cotes suit la zone, la torsion
    suit le point, le souffle suit le niveau du son) et l'onde enroulee en anneau, en orange : c'est ce qui joue. */
function matiere(g, S, onde, t, ppq, cx, cy, k, dpr) {
  const C = S / 2;
  let rms = 0;
  if (onde) { for (let i = 0; i < onde.length; i += 4) rms += onde[i] * onde[i]; rms = Math.sqrt(rms / (onde.length / 4)); }
  const tot = Math.min(1, k.reduce((x, y) => x + y, 0));
  let iz = 0; for (let i = 1; i < k.length; i++) if (k[i] > k[iz]) iz = i;
  const cotes = 3 + (iz % 5), torsion = 0.12 + (cx - 0.5) * 0.5, souffle = 1 + rms * 1.8;
  const rot = ppq * Math.PI / 8 + t * 0.1;
  g.lineWidth = Math.max(1, dpr);
  for (let j = 0; j < 34; j++) {
    const r = S * 0.46 * Math.pow(0.9 + (cy - 0.5) * 0.06, j) * souffle;
    if (r < 2) break;
    g.strokeStyle = j % 3 === 0 ? 'rgba(255,91,31,' + (0.12 + 0.5 * tot * (1 - j / 34)).toFixed(3) + ')' : TRAIT + (0.05 + 0.1 * (1 - j / 34)).toFixed(3) + ')';
    g.beginPath();
    for (let q = 0; q <= cotes; q++) { const b = rot * (j % 2 ? -1 : 1) + j * torsion + q * 2 * Math.PI / cotes; const x = C + Math.cos(b) * r, y = C + Math.sin(b) * r; q ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.stroke();
  }
  // l'onde, enroulee autour du trou noir
  g.strokeStyle = 'rgba(255,91,31,.85)'; g.lineWidth = 1.6 * dpr; g.beginPath();
  const N = onde ? 720 : 180;
  for (let i = 0; i <= N; i++) {
    const v = onde ? onde[Math.floor(i / N * (onde.length - 1))] : 0.03 * Math.sin(i / N * 22 * Math.PI + t * 3);
    const b = i / N * 2 * Math.PI - Math.PI / 2, r = S * (0.16 + 0.12 * clamp(v, -1, 1));
    const x = C + Math.cos(b) * r, y = C + Math.sin(b) * r; i ? g.lineTo(x, y) : g.moveTo(x, y);
  }
  g.stroke();
}

class Visuel {
  constructor() {
    this.A = toile(); this.B = toile(); this.petit = toile();
    this.etat = {}; D.ZONES.forEach((z) => { this.etat[z.id] = { snap: toile(), pas: null, larg: 0 }; });
    this.S = 0;
  }
  taille(S) {
    if (S === this.S) return;
    this.S = S;
    [this.A, this.B].forEach((t) => { t.c.width = t.c.height = S; });
    Object.values(this.etat).forEach((e) => { e.pas = null; });
  }
  /** La sortie devient la source de l'etape suivante. */
  tour() { const t = this.A; this.A = this.B; this.B = t; const g = this.B.g; g.setTransform(1, 0, 0, 1, 0, 0); g.globalAlpha = 1; g.filter = 'none'; g.globalCompositeOperation = 'source-over'; }

  /** Dessine la scene (fond + onde), lui applique les effets, rend l'image dans g. Renvoie l'ouverture des gates. */
  rendre(g, fond, onde, k, s, ppq, t, curX, curY, dpr) {
    const S = this.S, A = this.A;
    A.g.setTransform(1, 0, 0, 1, 0, 0); A.g.globalAlpha = 1; A.g.filter = 'none';
    A.g.drawImage(fond, 0, 0);
    matiere(A.g, S, onde, t, ppq, curX, curY, k, dpr);
    for (const id of ORDRE) {
      const i = idx(id), z = D.ZONES[i];
      this[z.type](k[i], s[i], this.etat[id], ppq, t, curX, curY, dpr, id);
    }
    g.setTransform(1, 0, 0, 1, 0, 0); g.globalAlpha = 1;
    g.drawImage(this.A.c, 0, 0);
    // gates : l'image s'eteint sur les pas fermes
    let noir = 0, ouvert = 1;
    for (const id of ['gate', 'gate2']) {
      const i = idx(id), o = Visuel.gateOuvert(s[i], ppq);
      noir = 1 - (1 - noir) * (1 - k[i] * (1 - o) * 0.92);
      ouvert = Math.min(ouvert, 1 - k[i] * (1 - o));
    }
    { // Gate 3 : libre, son ouverture vient du moteur
      const i = idx('gate3'), o = this.g3 === undefined ? 1 : this.g3;
      const w = Math.min(1, k[i] * 6), ww = w * w * (3 - 2 * w); // 100 % des 17 % de dosage, comme le son
      noir = 1 - (1 - noir) * (1 - ww * (1 - o) * 0.92);
      ouvert = Math.min(ouvert, 1 - ww * (1 - o));
    }
    if (noir > 0.003) { g.fillStyle = 'rgba(14,15,17,' + noir.toFixed(3) + ')'; g.fillRect(0, 0, S, S); }
    return ouvert;
  }
  static gateOuvert(s, ppq) {
    const pos = ppq / s.division, step = Math.floor(pos);
    return D.Gate.stepOn(s.motif, step) && pos - step < s.duree ? 1 : 0;
  }

  // Stutter : a chaque temps on fige l'image ; Stutter = mosaique de plus en plus fine, Stutter 2 = bandes
  // verticales repetees qui s'eteignent (chute) et se hachent (jeu)
  stutter(k, s, e, ppq, t, cx, cy, dpr, id) {
    const S = this.S, beat = Math.floor(ppq);
    if (beat !== e.pas) { e.pas = beat; e.snap.c.width = e.snap.c.height = S; e.snap.g.drawImage(this.A.c, 0, 0); }
    const pos = (ppq - beat) / s.tranche, rep = Math.floor(pos), local = pos - rep;
    if (k < 0.01 || rep < 1) return;
    const B = this.B; B.g.drawImage(this.A.c, 0, 0);
    const z = Math.pow(2, s.hauteur * rep / 12), cw = S / z, o = (S - cw) / 2;
    const a = Math.min(1, k * 1.3) * (local > s.jeu ? 0.15 : 1) * Math.pow(1 - s.chute, rep - 1);
    B.g.globalAlpha = a;
    if (id === 'stutter') {
      const n = Math.min(8, rep + 1), w = S / n;
      for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) B.g.drawImage(e.snap.c, o, o, cw, cw, i * w, j * w, w + 1, w + 1);
    } else {
      const n = Math.min(12, rep + 1), w = S / n;
      for (let i = 0; i < n; i++) B.g.drawImage(e.snap.c, o + cw * 0.4, o, cw * 0.2, cw, i * w, 0, w + 1, S);
    }
    this.tour();
  }

  // Stretch : a chaque pas on fige une tranche sous le point et on l'etire. Stretch = tranche verticale
  // etiree en largeur, Stretch 2 = tranche horizontale etiree en hauteur
  stretch(k, s, e, ppq, t, cx, cy, dpr, id) {
    const S = this.S, step = Math.floor(ppq / s.rate), vert = id === 'stretch';
    const larg = Math.max(2, Math.round(S * 0.22 * Math.sqrt(6 / s.grain)));
    if (step !== e.pas || larg !== e.larg) {
      e.pas = step; e.larg = larg;
      if (vert) {
        e.snap.c.width = larg; e.snap.c.height = S;
        const x0 = clamp(Math.round(cx * S - larg / 2), 0, S - larg);
        e.snap.g.drawImage(this.A.c, x0, 0, larg, S, 0, 0, larg, S);
      } else {
        e.snap.c.width = S; e.snap.c.height = larg;
        const y0 = clamp(Math.round((1 - cy) * S - larg / 2), 0, S - larg);
        e.snap.g.drawImage(this.A.c, 0, y0, S, larg, 0, 0, S, larg);
      }
    }
    if (k < 0.01) return;
    const B = this.B; B.g.drawImage(this.A.c, 0, 0);
    B.g.globalAlpha = k; B.g.drawImage(e.snap.c, 0, 0, e.snap.c.width, e.snap.c.height, 0, 0, S, S);
    this.tour();
  }

  // Filtre : passe-bas = flou, passe-haut = contours durs et sombres, passe-bande = seule une bande reste
  filtre(k, s) {
    if (k < 0.01) return;
    const S = this.S, B = this.B, f = k * s.ferme;
    const wl = Math.max(0, -s.forme), wh = Math.max(0, s.forme), wb = 1 - Math.abs(s.forme);
    const fx = [];
    if (wl > 0.01) fx.push('blur(' + (wl * f * 14).toFixed(1) + 'px)');
    if (wh > 0.01) fx.push('contrast(' + (1 + wh * f * 3).toFixed(2) + ') brightness(' + (1 - wh * f * 0.45).toFixed(2) + ') grayscale(' + (wh * f * 0.7).toFixed(2) + ')');
    if (filtreOk && fx.length) B.g.filter = fx.join(' ');
    B.g.drawImage(this.A.c, 0, 0); B.g.filter = 'none';
    if (wb > 0.01) {
      const h = S * (1 - 0.85 * f), y0 = (S - h) / 2, a = (wb * Math.min(1, k * 2) * 0.85).toFixed(3);
      B.g.fillStyle = 'rgba(14,15,17,' + a + ')'; B.g.fillRect(0, 0, S, y0); B.g.fillRect(0, y0 + h, S, S - y0 - h);
    }
    if (s.reso > 0.5) { // la resonance fait un liseré qui vibre
      B.g.strokeStyle = 'rgba(236,239,241,' + (k * (s.reso - 0.5)).toFixed(3) + ')'; B.g.lineWidth = 2;
      B.g.strokeRect(4, 4, S - 8, S - 8);
    }
    this.tour();
  }

  // Disto : contraste et saturation avec le drive, tremblement ; vers le repli, les couleurs s'inversent par endroits
  disto(k, s, e, ppq, t, cx, cy, dpr) {
    if (k < 0.01) return;
    const B = this.B, d = k * s.drive / 40;
    if (filtreOk) B.g.filter = 'contrast(' + (1 + d * 2.2).toFixed(2) + ') saturate(' + (1 + d * 3).toFixed(2) + ')';
    const j = d * 6 * dpr;
    B.g.drawImage(this.A.c, (Math.random() - 0.5) * j, (Math.random() - 0.5) * j);
    B.g.filter = 'none';
    const repli = Math.max(0, s.caractere * 2 - 1) * k;
    if (repli > 0.02) {
      B.g.globalCompositeOperation = 'difference'; B.g.globalAlpha = repli;
      B.g.drawImage(this.A.c, d * 18 * dpr, 0);
    }
    this.tour();
  }

  // Filtre + Disto : sature et floute quand le filtre se ferme
  filtredisto(k, s, e, ppq, t, cx, cy, dpr) {
    if (k < 0.01) return;
    const B = this.B, ferme = 1 - Math.log(s.coupure / 150) / Math.log(40);
    if (filtreOk) B.g.filter = 'contrast(' + (1 + k * s.drive / 14).toFixed(2) + ') saturate(' + (1 + k * s.drive / 10).toFixed(2) + ') blur(' + (k * ferme * 7 * dpr).toFixed(1) + 'px)';
    const j = k * s.drive / 36 * 4 * dpr;
    B.g.drawImage(this.A.c, (Math.random() - 0.5) * j, (Math.random() - 0.5) * j);
    B.g.filter = 'none';
    this.tour();
  }

  // Delai : l'image resonne en tunnel. Copies emboitees, d'autant plus nombreuses et presentes que le
  // feedback monte ; leur ecart suit le temps (long = ecart large, court = anneaux serres qui vibrent)
  delai(k, s, e, ppq, t, cx, cy, dpr) {
    if (k < 0.01) return;
    const S = this.S, B = this.B;
    B.g.drawImage(this.A.c, 0, 0);
    const fb = s.feedback * k, n = Math.round(2 + 10 * fb * fb);
    const pas = 0.02 + 0.2 * Math.log(s.temps / 0.4) / Math.log(150);
    const vib = 1 + 0.004 * Math.sin(t * Math.min(60, 125 / s.temps));
    for (let i = 1; i <= n; i++) {
      const z = Math.pow(1 - pas, i) * vib, o = S * (1 - z) / 2;
      B.g.globalAlpha = Math.pow(fb, i * 0.7) * 0.45;
      B.g.drawImage(this.A.c, o, o, S * z, S * z);
    }
    this.tour();
  }

  // Crush : pixels de plus en plus gros (Rate), couleurs reduites (Bits)
  crush(k, s, e, ppq, t, cx, cy, dpr) {
    if (k < 0.01) return;
    const S = this.S, B = this.B, P = this.petit;
    const bloc = 1 + k * (2 + 38 * Math.log(12000 / s.rate) / Math.log(24)) * dpr;
    const n = Math.max(4, Math.round(S / bloc));
    P.c.width = P.c.height = n;
    P.g.drawImage(this.A.c, 0, 0, n, n);
    const bits = 8 + (s.bits - 8) * k;
    if (bits < 7.5) {
      const img = P.g.getImageData(0, 0, n, n), d = img.data, niv = Math.max(1, Math.pow(2, bits / 1.6) - 1);
      // reduction en luminance seule : gris, ou orange si le pixel l'etait (pas de couleurs parasites)
      for (let i = 0; i < d.length; i += 4) {
        const l = (0.3 * d[i] + 0.59 * d[i + 1] + 0.11 * d[i + 2]) / 255, q = Math.round(l * niv) / niv;
        if (d[i] - d[i + 2] > 50) { d[i] = 255 * Math.min(1, q * 1.6); d[i + 1] = 91 * Math.min(1, q * 1.6); d[i + 2] = 31 * Math.min(1, q * 1.6); }
        else d[i] = d[i + 1] = d[i + 2] = q * 236;
      }
      P.g.putImageData(img, 0, 0);
    }
    B.g.imageSmoothingEnabled = false;
    B.g.drawImage(P.c, 0, 0, n, n, 0, 0, S, S);
    B.g.imageSmoothingEnabled = true;
    this.tour();
  }
}

/** Le reste de la page suit, plus legerement : clignote avec les gates, floute, sature, tremble. */
function pageSuit(el, k, s, ouvert) {
  const f = [];
  let dist = 0, flou = 0, pix = 0, stut = 0;
  D.ZONES.forEach((z, i) => {
    if (z.type === 'disto' || z.type === 'filtredisto') dist += k[i] * s[i].drive / 40;
    if (z.type === 'filtre') flou += k[i] * s[i].ferme * Math.max(0, -s[i].forme);
    if (z.type === 'crush') pix += k[i];
    if (z.type === 'stutter') stut += k[i];
  });
  if (flou > 0.01) f.push('blur(' + (flou * 2).toFixed(2) + 'px)');
  if (dist > 0.01) f.push('contrast(' + (1 + dist * 0.6).toFixed(2) + ') saturate(' + (1 + dist).toFixed(2) + ')');
  if (pix > 0.01) f.push('saturate(' + (1 - Math.min(1, pix) * 0.6).toFixed(2) + ')');
  const filtre = f.join(' ') || 'none';
  const now = performance.now();
  const tr = 'translate(' + ((Math.random() - 0.5) * dist * 4).toFixed(1) + 'px,' + ((Math.random() - 0.5) * dist * 4).toFixed(1) + 'px) scale(' + (1 + Math.min(1, stut) * 0.012 * ((now / 125) & 1)).toFixed(3) + ')';
  if (el._f !== filtre) { el.style.filter = filtre; el._f = filtre; }
  el.style.opacity = (0.45 + 0.55 * ouvert).toFixed(2); el.style.transform = tr;
}

G.DeriveVisuel = { Visuel, pageSuit, peindreFond };
})(window);
