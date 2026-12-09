// Droz Derive : le visuel du pad. L'image subit ce que subit le son, au meme dosage, dans le meme ordre et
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
    A.g.strokeStyle = 'rgba(236,239,241,.07)'; A.g.lineWidth = dpr; A.g.beginPath();
    for (let i = 1; i < 16; i++) { const p = Math.round(i * S / 16) + 0.5; A.g.moveTo(p, 0); A.g.lineTo(p, S); A.g.moveTo(0, p); A.g.lineTo(S, p); }
    A.g.stroke();
    A.g.strokeStyle = 'rgba(236,239,241,.9)'; A.g.lineWidth = 2 * dpr; A.g.beginPath();
    const N = onde ? onde.length : 256;
    for (let i = 0; i < N; i++) {
      const v = onde ? onde[i] : 0.04 * Math.sin(i / N * 6 * Math.PI + t * 2);
      const x = i / (N - 1) * S, y = S * (0.5 - 0.42 * clamp(v, -1, 1));
      i ? A.g.lineTo(x, y) : A.g.moveTo(x, y);
    }
    A.g.stroke();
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
  // feedback monte ; leur ecart suit la frequence (grave = ecart large, aigu = anneaux serres qui vibrent)
  delai(k, s, e, ppq, t, cx, cy, dpr) {
    if (k < 0.01) return;
    const S = this.S, B = this.B;
    B.g.drawImage(this.A.c, 0, 0);
    const fb = s.feedback * k, n = Math.round(2 + 10 * fb * fb);
    const pas = 0.03 + 0.17 * (1 - Math.log(s.freq / 40) / Math.log(50));
    const vib = 1 + 0.004 * Math.sin(t * Math.min(60, s.freq / 8));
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
      for (let i = 0; i < d.length; i += 4) for (let c = 0; c < 3; c++) d[i + c] = Math.round(Math.round(d[i + c] / 255 * niv) / niv * 255);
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

G.DeriveVisuel = { Visuel, pageSuit };
})(window);
