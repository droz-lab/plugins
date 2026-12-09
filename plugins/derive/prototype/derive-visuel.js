// Droz Derive : le visuel du pad. L'image subit ce que subit le son, au meme dosage et cale au meme tempo :
// Crush pixelise, Stretch etire une tranche figee, Stutter repete l'image en mosaique, Gate fait clignoter,
// Smear laisse des trainees, Formant fait onduler, Pitch zoome et teinte, Ring raye, Disto sature et floute.
// Ce fichier decrit le visuel du futur plugin (classe Visual de droz::ui).
(function (G) {
'use strict';
const D = G.Derive;
const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);
const toile = () => { const c = document.createElement('canvas'); return { c, g: c.getContext('2d') }; };
const filtreOk = (() => { try { const g = document.createElement('canvas').getContext('2d'); g.filter = 'blur(1px)'; return g.filter === 'blur(1px)'; } catch (e) { return false; } })();
const Z = {}; D.ZONES.forEach((z, i) => { Z[z.id] = i; });

class Visuel {
  constructor() {
    this.A = toile(); this.B = toile(); this.trace = toile(); this.snapS = toile(); this.snapT = toile(); this.petit = toile();
    this.S = 0; this.beat = null; this.step = null; this.stepRate = 0;
  }
  taille(S) {
    if (S === this.S) return;
    this.S = S;
    [this.A, this.B, this.trace, this.snapT].forEach((t) => { t.c.width = t.c.height = S; });
  }
  /** Echange les deux toiles de travail : la sortie devient la source de l'etape suivante. */
  tour() { const t = this.A; this.A = this.B; this.B = t; this.B.g.setTransform(1, 0, 0, 1, 0, 0); this.B.g.globalAlpha = 1; this.B.g.filter = 'none'; this.B.g.globalCompositeOperation = 'source-over'; }

  /** Dessine la scene (fond + onde), lui applique les effets, et rend l'image dans g.
      k : dosages des 8 zones, s : leurs reglages (REGLAGES), ppq : position en noires, t : temps en s. */
  rendre(g, fond, onde, k, s, ppq, t, curX, dpr) {
    const S = this.S, A = this.A;
    A.g.setTransform(1, 0, 0, 1, 0, 0); A.g.globalAlpha = 1; A.g.filter = 'none';
    A.g.drawImage(fond, 0, 0);
    // grille fine et onde : la matiere que les effets vont tordre
    A.g.strokeStyle = 'rgba(236,239,241,.07)'; A.g.lineWidth = dpr;
    A.g.beginPath();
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

    this.stutter(k[Z.stutter], s[Z.stutter], ppq);
    this.stretch(k[Z.stretch], s[Z.stretch], ppq, curX);
    this.pitch(k[Z.pitch], s[Z.pitch], t);
    this.formant(k[Z.formant], s[Z.formant], t);
    this.smear(k[Z.smear], s[Z.smear]);
    this.disto(k[Z.disto], s[Z.disto], dpr);
    this.crush(k[Z.crush], s[Z.crush], dpr);
    g.setTransform(1, 0, 0, 1, 0, 0); g.globalAlpha = 1;
    g.drawImage(this.A.c, 0, 0);
    // gate : l'image s'eteint sur les pas fermes
    const ouvert = this.gateOuvert(s[Z.gate], ppq);
    const noir = k[Z.gate] * (1 - ouvert) * 0.9;
    if (noir > 0.003) { g.fillStyle = 'rgba(14,15,17,' + noir.toFixed(3) + ')'; g.fillRect(0, 0, S, S); }
    return ouvert;
  }
  gateOuvert(s, ppq) {
    const pos = ppq / s.division, step = Math.floor(pos);
    return D.Gate.stepOn(s.motif, step) && pos - step < 0.5 ? 1 : 0;
  }

  // Stutter : a chaque temps on fige l'image, puis chaque repetition la redecoupe en mosaique plus fine
  stutter(k, s, ppq) {
    const S = this.S, beat = Math.floor(ppq);
    if (beat !== this.beat) { this.beat = beat; this.snapT.g.drawImage(this.A.c, 0, 0); }
    const rep = Math.floor((ppq - beat) / s.tranche);
    if (k < 0.01 || rep < 1) return;
    const B = this.B; B.g.drawImage(this.A.c, 0, 0);
    const n = Math.min(8, rep + 1), w = S / n, z = Math.pow(2, s.hauteur * rep / 12);
    B.g.globalAlpha = Math.min(1, k * 1.3);
    for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) {
      const cw = S / z, o = (S - cw) / 2;
      B.g.drawImage(this.snapT.c, o, o, cw, cw, i * w, j * w, w + 1, w + 1);
    }
    this.tour();
  }

  // Stretch : a chaque pas on fige une tranche verticale sous le point, etiree sur toute la largeur
  stretch(k, s, ppq, curX) {
    const S = this.S, step = Math.floor(ppq / s.rate);
    const larg = Math.max(2, Math.round(S * 0.22 * Math.sqrt(6 / s.grain)));
    if (step !== this.step || larg !== this.snapS.c.width) {
      this.step = step;
      this.snapS.c.width = larg; this.snapS.c.height = S;
      const x0 = clamp(Math.round(curX * S - larg / 2), 0, S - larg);
      this.snapS.g.drawImage(this.A.c, x0, 0, larg, S, 0, 0, larg, S);
    }
    if (k < 0.01) return;
    const B = this.B; B.g.drawImage(this.A.c, 0, 0);
    B.g.globalAlpha = k; B.g.drawImage(this.snapS.c, 0, 0, larg, S, 0, 0, S, S);
    this.tour();
  }

  // Pitch : zoom (vers le haut = on plonge dedans), teinte qui tourne ; Ring : rayures a sa frequence
  pitch(k, s, t) {
    if (k < 0.01) return;
    const S = this.S, B = this.B, z = Math.pow(2, k * s.demitons / 24);
    if (filtreOk) B.g.filter = 'hue-rotate(' + (k * s.demitons * 7).toFixed(1) + 'deg)';
    B.g.setTransform(z, 0, 0, z, S / 2 * (1 - z), S / 2 * (1 - z));
    B.g.drawImage(this.A.c, 0, 0);
    B.g.setTransform(1, 0, 0, 1, 0, 0); B.g.filter = 'none';
    const a = k * s.anneau;
    if (a > 0.02) {
      const bandes = Math.round(4 + 56 * Math.log(s.ring / 30) / Math.log(50)), h = S / bandes, dec = (t * s.ring * 0.02) % 1;
      B.g.fillStyle = 'rgba(14,15,17,' + (0.55 * a).toFixed(3) + ')';
      for (let i = -1; i < bandes; i++) B.g.fillRect(0, (i + dec) * h, S, h / 2);
    }
    this.tour();
  }

  // Formant : les lignes ondulent, plus fort quand le decalage est grand, au rythme du mouvement
  formant(k, s, t) {
    if (k < 0.01) return;
    const S = this.S, B = this.B, h = Math.max(2, Math.round(S / 120));
    const amp = k * S * (0.008 + 0.03 * Math.abs(s.decalage) / 12), ph = t * (0.6 + s.mouvement) * 2 * Math.PI;
    const cycles = 2 + 2 * (s.decalage + 12) / 24;
    for (let y = 0; y < S; y += h) {
      const dx = amp * Math.sin(ph + y / S * cycles * 2 * Math.PI);
      B.g.drawImage(this.A.c, 0, y, S, h, dx, y, S, h);
    }
    this.tour();
  }

  // Smear : l'image bave dans le temps (trainees), la diffusion la floute
  smear(k, s) {
    const T = this.trace;
    T.g.globalAlpha = 1 - k * s.longueur * 0.94;
    if (filtreOk) T.g.filter = k * s.diffusion > 0.05 ? 'blur(' + (k * s.diffusion * 5).toFixed(1) + 'px)' : 'none';
    T.g.drawImage(this.A.c, 0, 0);
    T.g.filter = 'none'; T.g.globalAlpha = 1;
    if (k < 0.01) return;
    this.B.g.drawImage(T.c, 0, 0);
    this.tour();
  }

  // Filtre + Disto : contraste et saturation montent avec le drive, l'image floute quand le filtre se ferme
  disto(k, s, dpr) {
    if (k < 0.01) return;
    const S = this.S, B = this.B;
    const ferme = 1 - Math.log(s.coupure / 150) / Math.log(40);
    if (filtreOk) B.g.filter = 'contrast(' + (1 + k * s.drive / 14).toFixed(2) + ') saturate(' + (1 + k * s.drive / 10).toFixed(2) + ') blur(' + (k * ferme * 7 * dpr).toFixed(1) + 'px)';
    const j = k * s.drive / 36 * 4 * dpr;
    B.g.drawImage(this.A.c, (Math.random() - 0.5) * j, (Math.random() - 0.5) * j);
    B.g.filter = 'none';
    this.tour();
  }

  // Crush : pixels de plus en plus gros (Rate), couleurs reduites (Bits)
  crush(k, s, dpr) {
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

/** Le reste de la page suit, plus legerement : clignote avec la gate, se teinte, floute, tremble. */
function pageSuit(el, k, s, ouvert) {
  const f = [];
  const pi = k[Z.pitch], sm = k[Z.smear], di = k[Z.disto], cr = k[Z.crush];
  if (pi > 0.01) f.push('hue-rotate(' + (pi * s[Z.pitch].demitons * 5).toFixed(0) + 'deg)');
  if (sm > 0.01) f.push('blur(' + (sm * s[Z.smear].longueur * 1.6).toFixed(2) + 'px)');
  if (di > 0.01) f.push('contrast(' + (1 + di * s[Z.disto].drive / 40).toFixed(2) + ')');
  if (cr > 0.01) f.push('saturate(' + (1 - cr * 0.6).toFixed(2) + ')');
  const filtre = f.join(' ') || 'none';
  const op = (1 - k[Z.gate] * (1 - ouvert) * 0.55).toFixed(2);
  const st = k[Z.stutter], fo = k[Z.formant];
  const tr = 'translate(' + ((Math.random() - 0.5) * di * 3).toFixed(1) + 'px,' + ((Math.random() - 0.5) * di * 3).toFixed(1) + 'px) skewX(' + (fo * Math.sin(performance.now() / 300) * 2).toFixed(2) + 'deg) scale(' + (1 + st * 0.01 * ((performance.now() / 125) & 1)).toFixed(3) + ')';
  if (el._f !== filtre) { el.style.filter = filtre; el._f = filtre; }
  el.style.opacity = op; el.style.transform = tr;
}

G.DeriveVisuel = { Visuel, pageSuit };
})(window);
