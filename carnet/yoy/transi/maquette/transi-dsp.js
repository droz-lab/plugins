/* Droz Transi, maquette : modele (reglages, courbes, liens, random) et son d'esquisse.
   Aucune API Web Audio ici : boucles par echantillon, testable avec node (voir test.js).
   Les effets imitent grossierement les modules CCB : ils servent a juger les courbes, pas la qualite finale.

   Position d'un point de courbe : p dans [-1, 1]. -1 = debut, 0 = ligne centrale, 1 = fin.
   Deplacer le centre ou changer la duree etire donc les courbes tout seul. Valeurs y dans [0, 1]. */
(function (root) {
'use strict';
const SR = 44100, K = 64, TAIL = 3.5;
const clamp = (x, a, b) => x < a ? a : x > b ? b : x;

// ---------------------------------------------------------------- reglages
// n nom, f famille (couleur), a..b plage, d defaut, u unite, log echelle, r plage musicale du random
const P = {
  vol:      { n: 'Volume', f: 'vol', a: -60, b: 6, d: 0, u: 'dB', r: [-9, 0] },
  pan:      { n: 'Pan', f: 'pan', a: -100, b: 100, d: 0, u: 'pan', r: [-60, 60] },
  pitch:    { n: 'Pitch', f: 'pitch', a: -48, b: 48, d: 0, u: 'dt', r: [-14, 14] },
  out:      { n: 'Sortie', f: 'vol', a: -60, b: 6, d: 0, u: 'dB' },
  passage:  { n: 'Passage', f: 'pan', a: 0, b: 100, d: 0, u: '%', r: [0, 80] },
  pass_w:   { n: 'Passage durée', f: 'pan', a: .05, b: 3, d: .5, u: 's', log: 1, r: [.2, 1.5] },
  wt_lvl:   { n: 'Onde niveau', f: 'src', a: 0, b: 100, d: 70, u: '%', r: [20, 100] },
  wt_pos:   { n: 'Onde position', f: 'src', a: 0, b: 100, d: 30, u: '%', r: [0, 100] },
  wt_det:   { n: 'Désaccord', f: 'src', a: 0, b: 100, d: 20, u: '%', r: [5, 70] },
  wt_bld:   { n: 'Blend', f: 'src', a: 0, b: 100, d: 75, u: '%', r: [40, 100] },
  wt_spr:   { n: 'Spread', f: 'src', a: 0, b: 100, d: 70, u: '%', r: [30, 100] },
  wt_str:   { n: 'Stretch', f: 'src', a: -100, b: 100, d: 0, u: '%', r: [-40, 60] },
  wt_shift: { n: 'Shift', f: 'src', a: 0, b: 600, d: 0, u: 'Hz', r: [0, 160] },
  nz_lvl:   { n: 'Noise niveau', f: 'src', a: 0, b: 100, d: 60, u: '%', r: [15, 100] },
  nz_tone:  { n: 'Noise couleur', f: 'src', a: -100, b: 100, d: 0, u: '%', r: [-70, 50] },
  sm_scan:  { n: 'Vitesse de scan', f: 'src', a: .05, b: 4, d: 1, u: 'x', log: 1, r: [.4, 1.8] },
  gr_pos:   { n: 'Position', f: 'src', a: 0, b: 100, d: 25, u: '%', r: [5, 90] },
  gr_size:  { n: 'Taille', f: 'src', a: 5, b: 1000, d: 120, u: 'ms', log: 1, r: [40, 400] },
  gr_dens:  { n: 'Densité', f: 'src', a: 1, b: 150, d: 25, u: '/s', log: 1, r: [10, 90] },
  gr_spray: { n: 'Spray', f: 'src', a: 0, b: 100, d: 20, u: '%', r: [2, 50] },
  gr_rev:   { n: 'Envers', f: 'src', a: 0, b: 100, d: 0, u: '%', r: [0, 100] },
  gr_wide:  { n: 'Largeur', f: 'src', a: 0, b: 100, d: 60, u: '%', r: [30, 100] },
  f_lp:     { n: 'Coupe-haut', f: 'filter', a: 40, b: 20000, d: 20000, u: 'Hz', log: 1, r: [250, 12000] },
  f_hp:     { n: 'Coupe-bas', f: 'filter', a: 20, b: 10000, d: 20, u: 'Hz', log: 1, r: [20, 400] },
  f_res:    { n: 'Résonance', f: 'filter', a: 0, b: 100, d: 10, u: '%', r: [0, 60] },
  f_drv:    { n: 'Filtre drive', f: 'filter', a: 0, b: 100, d: 0, u: '%', r: [0, 40] },
  c_bits:   { n: 'Bits', f: 'crush', a: 1, b: 16, d: 8, u: 'bits', r: [3, 12] },
  c_rate:   { n: 'Rate', f: 'crush', a: 200, b: 44100, d: 9000, u: 'Hz', log: 1, r: [1500, 20000] },
  c_mix:    { n: 'Crush mix', f: 'crush', a: 0, b: 100, d: 50, u: '%', r: [10, 70] },
  d_drv:    { n: 'Drive', f: 'dist', a: 0, b: 100, d: 35, u: '%', r: [10, 75] },
  d_tone:   { n: 'Disto tone', f: 'dist', a: 300, b: 20000, d: 9000, u: 'Hz', log: 1, r: [1500, 14000] },
  d_mix:    { n: 'Disto mix', f: 'dist', a: 0, b: 100, d: 60, u: '%', r: [20, 100] },
  m_amt:    { n: 'Multibande', f: 'mb', a: 0, b: 100, d: 40, u: '%', r: [10, 70] },
  m_time:   { n: 'Multi temps', f: 'mb', a: 10, b: 400, d: 80, u: 'ms', log: 1, r: [30, 250] },
  dl_time:  { n: 'Délai temps', f: 'delay', a: 10, b: 1500, d: 300, u: 'ms', log: 1, r: [60, 700] },
  dl_fb:    { n: 'Feedback', f: 'delay', a: 0, b: 95, d: 45, u: '%', r: [15, 75] },
  dl_tone:  { n: 'Délai tone', f: 'delay', a: -100, b: 100, d: 0, u: '%', r: [-60, 40] },
  dl_age:   { n: 'Age', f: 'delay', a: 0, b: 100, d: 25, u: '%', r: [0, 70] },
  dl_wid:   { n: 'Délai largeur', f: 'delay', a: 0, b: 150, d: 100, u: '%', r: [60, 150] },
  dl_foc:   { n: 'M/S Focus', f: 'delay', a: -100, b: 100, d: 0, u: '%', r: [-70, 70] },
  dl_off:   { n: 'Offset', f: 'delay', a: -50, b: 50, d: 0, u: '%', r: [-20, 20] },
  dl_duck:  { n: 'Délai ducking', f: 'delay', a: 0, b: 100, d: 0, u: '%' },
  dl_mix:   { n: 'Délai mix', f: 'delay', a: 0, b: 100, d: 30, u: '%', r: [10, 60] },
  r_dec:    { n: 'Reverb durée', f: 'reverb', a: .2, b: 20, d: 3.5, u: 's', log: 1, r: [1, 9] },
  r_size:   { n: 'Taille salle', f: 'reverb', a: 10, b: 100, d: 60, u: '%', r: [30, 100] },
  r_damp:   { n: 'Amorti', f: 'reverb', a: 300, b: 18000, d: 4500, u: 'Hz', log: 1, r: [1200, 9000] },
  r_mix:    { n: 'Reverb mix', f: 'reverb', a: 0, b: 100, d: 30, u: '%', r: [10, 65] },
  r_pre:    { n: 'Pre-delay', f: 'reverb', a: 0, b: 500, d: 20, u: 'ms', r: [0, 90] },
  r_diff:   { n: 'Diffusion', f: 'reverb', a: 0, b: 100, d: 75, u: '%', r: [40, 100] },
  r_er:     { n: 'ER Level', f: 'reverb', a: -40, b: 0, d: -12, u: 'dB', r: [-30, -4] },
  r_lo:     { n: 'Focus Lo', f: 'reverb', a: 20, b: 1000, d: 80, u: 'Hz', log: 1, r: [40, 400] },
  r_hi:     { n: 'Focus Hi', f: 'reverb', a: 1000, b: 20000, d: 14000, u: 'Hz', log: 1, r: [3000, 18000] },
  r_bass:   { n: 'Bass Mult', f: 'reverb', a: .5, b: 2, d: 1, u: 'x', log: 1, r: [.6, 1.5] },
  r_mod:    { n: 'Reverb mod', f: 'reverb', a: 0, b: 100, d: 35, u: '%', r: [10, 70] },
  r_rate:   { n: 'Reverb mod vitesse', f: 'reverb', a: .05, b: 5, d: .5, u: 'Hz', log: 1, r: [.1, 2] },
  r_wid:    { n: 'Reverb largeur', f: 'reverb', a: 0, b: 150, d: 100, u: '%', r: [70, 150] },
  r_duck:   { n: 'Reverb duck', f: 'reverb', a: 0, b: 100, d: 0, u: '%' },
  r_drel:   { n: 'Duck release', f: 'reverb', a: 50, b: 2000, d: 400, u: 'ms', log: 1 },
  r_frz:    { n: 'Freeze', f: 'reverb', a: 0, b: 1, d: 0, u: 'on' },
  l1_spd:   { n: 'LFO 1 vitesse', f: 'lfo', a: .05, b: 40, d: 2, u: 'Hz', log: 1, r: [.3, 14] },
  l1_amt:   { n: 'LFO 1 dose', f: 'lfo', a: 0, b: 100, d: 30, u: '%', r: [5, 70] },
  l2_spd:   { n: 'LFO 2 vitesse', f: 'lfo', a: .05, b: 40, d: .5, u: 'Hz', log: 1, r: [.1, 8] },
  l2_amt:   { n: 'LFO 2 dose', f: 'lfo', a: 0, b: 100, d: 30, u: '%', r: [5, 70] },
  e_low:    { n: 'EQ grave', f: 'eq', a: -18, b: 18, d: 0, u: 'dB', r: [-4, 5] },
  e_mid:    { n: 'EQ médium', f: 'eq', a: -18, b: 18, d: 0, u: 'dB', r: [-5, 4] },
  e_freq:   { n: 'EQ fréquence', f: 'eq', a: 150, b: 8000, d: 1000, u: 'Hz', log: 1, r: [300, 4000] },
  e_high:   { n: 'EQ aigu', f: 'eq', a: -18, b: 18, d: 0, u: 'dB', r: [-5, 5] },
  k_thr:    { n: 'Seuil', f: 'comp', a: -48, b: 0, d: -18, u: 'dB', r: [-28, -8] },
  k_rat:    { n: 'Ratio', f: 'comp', a: 1, b: 20, d: 3, u: ':1', log: 1, r: [1.5, 8] },
  k_mix:    { n: 'Comp mix', f: 'comp', a: 0, b: 100, d: 100, u: '%', r: [40, 100] },
  m_in:     { n: 'Entrée', f: 'vol', a: -60, b: 12, d: 0, u: 'dB' }
};
const norm = (id, x) => { const q = P[id]; return clamp(q.log ? Math.log(x / q.a) / Math.log(q.b / q.a) : (x - q.a) / (q.b - q.a), 0, 1); };
const real = (id, y) => { const q = P[id]; return q.log ? q.a * Math.pow(q.b / q.a, y) : q.a + (q.b - q.a) * y; };
function texte(id, y) {
  const q = P[id], x = real(id, y);
  switch (q.u) {
    case 'dB': return q.a === -60 && y <= 0 ? 'silence' : (x > 0 ? '+' : '') + x.toFixed(1) + ' dB';
    case 'pan': return Math.abs(x) < 1 ? 'centre' : Math.abs(x).toFixed(0) + (x < 0 ? ' G' : ' D');
    case 'Hz': return x >= 1000 ? (x / 1000).toFixed(x >= 10000 ? 1 : 2) + ' kHz' : x.toFixed(x < 10 ? 2 : 0) + ' Hz';
    case 'dt': return (x > 0 ? '+' : '') + x.toFixed(1) + ' dt';
    case 'x': return x.toFixed(2) + ' x';
    case 's': return x.toFixed(2) + ' s';
    case ':1': return x.toFixed(1) + ':1';
    case 'on': return x >= .5 ? 'tenu' : 'libre';
    case 'bits': return x.toFixed(1) + ' bits';
    default: return x.toFixed(0) + ' ' + q.u;
  }
}
const FX = {
  filter: { n: 'Filtre', p: ['f_lp', 'f_hp', 'f_res', 'f_drv'], m: 'fmode' },
  crush:  { n: 'Crush', p: ['c_bits', 'c_rate', 'c_mix'], m: 'cmode' },
  dist:   { n: 'Distorsion', p: ['d_drv', 'd_tone', 'd_mix'], m: 'dmode' },
  mb:     { n: 'Multibande', p: ['m_amt', 'm_time'] },
  delay:  { n: 'Délai', c: ['dl_time', 'dl_fb', 'dl_tone', 'dl_mix'], p: ['dl_time', 'dl_fb', 'dl_tone', 'dl_age', 'dl_wid', 'dl_foc', 'dl_mix', 'dl_off', 'dl_duck'], m: 'dlmode' },
  reverb: { n: 'Reverb', c: ['r_mix', 'r_dec', 'r_size', 'r_damp'], p: ['r_mix', 'r_dec', 'r_size', 'r_pre', 'r_diff', 'r_er', 'r_lo', 'r_hi', 'r_damp', 'r_bass', 'r_mod', 'r_rate', 'r_wid', 'r_duck', 'r_drel', 'r_frz'], m: 'rmode' },
  eq:     { n: 'EQ', p: ['e_low', 'e_mid', 'e_freq', 'e_high'] },
  comp:   { n: 'Compression', p: ['k_thr', 'k_rat', 'k_mix'] }
};
const CH = {
  table: ['Basique', 'Harmoniques', 'Pulse (PWM)', 'Formant'],
  noise: ['Blanc', 'Rose', 'Vinyle', 'Digital', 'Vent', 'Pluie', 'Radio'],
  fmode: ['Ladder', 'Diode', 'Clean'], cmode: ['Linear', 'µ-law', 'Sampler'],
  dmode: ['Soft', 'Tube', 'Diode', 'Fuzz', 'Fold'], dlmode: ['Stereo', 'Ping-Pong', 'Mid-Side'], rmode: ['Modern', 'Vintage'],
  dlsync: ['ms', 'Sync'], dltc: ['Tape', 'Jump'], dlpp: ['Gauche', 'Droite'], rpsync: ['ms', 'Sync'],
  shape: ['Sinus', 'Triangle', 'Scie', 'Carré', 'Hasard']
};
const SRC = {
  synth: { n: 'Synthé', p: ['wt_lvl', 'wt_pos', 'wt_det', 'wt_bld', 'wt_spr', 'wt_str', 'wt_shift', 'nz_lvl', 'nz_tone'] },
  sample: { n: 'Sample', p: ['sm_scan'] },
  grain: { n: 'Granulaire', p: ['gr_pos', 'gr_size', 'gr_dens', 'gr_spray', 'gr_rev', 'gr_wide'] }
};
const LFX = ['filter', 'crush', 'dist', 'mb', 'delay', 'reverb'], MFX = ['filter', 'eq', 'dist', 'comp', 'mb', 'delay', 'reverb'];
const BASE = ['vol', 'pan', 'pitch', 'passage', 'pass_w', 'out'], LFO = ['l1_spd', 'l1_amt', 'l2_spd', 'l2_amt'];
/** Reglages d'une lane, dans l'ordre d'affichage. */
function paramsOf(L) {
  if (L.type === 'master') return ['m_in'].concat(...MFX.map(f => FX[f].p));
  return BASE.concat(SRC[L.type].p, LFO, ...LFX.map(f => FX[f].p));
}

// ---------------------------------------------------------------- modele
let uid = 1;
function lane(type, o) {
  o = o || {};
  const m = type === 'master', ids = paramsOf({ type }), v = {};
  ids.forEach(i => v[i] = norm(i, o.v && i in o.v ? o.v[i] : P[i].d));
  const L = {
    id: 'l' + (uid++) + Math.random().toString(36).slice(2, 6), name: o.name || (m ? 'Master' : ''), type, seed: o.seed || 1, on: true, solo: false, lock: false, vr: {}, open: !!o.open, gen: {},
    v, curves: {}, links: {}, act: null,
    order: (o.order || (m ? MFX : LFX)).slice(), fx: {},
    ch: Object.assign({ table: 0, noise: 1, fmode: 2, cmode: 0, dmode: 0, dlmode: 1, rmode: 0, dlsync: 0, dltc: 0, dlpp: 0, rpsync: 0, uni: 5, root: 45 }, o.ch),
    lfo: [0, 1].map(i => Object.assign({ on: false, shape: 0, target: i ? 'pan' : 'vol' }, o.lfo && o.lfo[i])),
    smp: Object.assign({ id: 'cymbale', start: -1, loop: false, rev: false, tape: false, fit: 0 }, o.smp)
  };
  L.order.forEach(f => L.fx[f] = !!(o.fx && o.fx.includes(f)));
  for (const i in o.c || {}) L.curves[i] = o.c[i].map(q => ({ p: q[0], y: norm(i, q[1]), t: q[2] || 0 }));
  for (const i in o.l || {}) L.links[i] = { m: o.l[i][0], a: norm(i, o.l[i][1]), b: norm(i, o.l[i][2]) };
  L.act = Object.keys(L.curves)[0] || Object.keys(L.links)[0] || (m ? 'm_in' : 'vol');
  return L;
}
const forme = (x, t) => Math.abs(t) < 1e-3 ? x : (Math.exp(t * 6 * x) - 1) / (Math.exp(t * 6) - 1);
/** Valeur d'une courbe en p. Deux points au meme p = coupure nette (le dernier gagne). */
function at(pts, p) {
  const n = pts.length;
  if (!n) return 0;
  if (p < pts[0].p) return pts[0].y;
  let i = n - 1;
  while (i > 0 && pts[i].p > p) i--;
  if (i === n - 1) return pts[i].y;
  const a = pts[i], b = pts[i + 1];
  return a.y + (b.y - a.y) * forme((p - a.p) / (b.p - a.p), a.t);
}
/** Fonction p -> valeur [0,1] d'un reglage : lien, sinon courbe, sinon valeur fixe. */
function source(st, L, id) {
  const k = L.links[id];
  if (k && st.masters[k.m]) { const c = st.masters[k.m].pts; return p => k.a + (k.b - k.a) * at(c, p); }
  const c = L.curves[id];
  if (c) return p => at(c, p);
  const v = L.v[id];
  return () => v;
}
const dur = st => st.bars * 240 / st.bpm;
function pOf(st, t) { const T = dur(st), c = st.centre * T; return t < c ? t / c - 1 : T - c < 1e-6 ? 0 : Math.min(1, (t - c) / (T - c)); }
function tOf(st, p) { const T = dur(st), c = st.centre * T; return p < 0 ? (p + 1) * c : c + p * (T - c); }

// ---------------------------------------------------------------- hasard seme
function rng(s) { s = (s >>> 0) || 1; return () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; }

/** Random d'une courbe. Garde : le nombre de points, leur ordre, le sens de chaque segment, les extremites et le centre en p,
    et (garde = true) la hauteur du point le plus haut. */
function rndCurve(pts, a, R, garde) {
  if (!pts.length) return pts;
  const g = [0, 1].map(() => Math.exp((R() - .5) * 1.4 * a));
  const q = pts.map(o => ({ p: o.p === 0 ? 0 : o.p < 0 ? -Math.pow(-o.p, g[0]) : Math.pow(o.p, g[1]), y: o.y, t: clamp(o.t + (R() - .5) * 1.3 * a, -1, 1) }));
  let k = 0;
  pts.forEach((o, i) => { if (garde ? o.y > pts[k].y : Math.abs(o.p) < Math.abs(pts[k].p)) k = i; });
  if (!garde) q[k].y = clamp(q[k].y + (R() - .5) * .5 * a, .02, .98);
  const pas = (i, j) => {                       // de j (deja pose) vers i
    const d = pts[i].y - pts[j].y;
    if (Math.abs(d) < 1e-6) { q[i].y = q[j].y; return; }
    const bord = d > 0 ? 1 : 0, place = Math.abs(bord - q[j].y);
    let m = Math.abs(d) * Math.exp((R() - .5) * 1.8 * a);
    if (garde && pts[i].y <= .001) m = place;   // un silence reste un silence
    m = Math.min(m, place * (garde && pts[i].y <= .001 ? 1 : .97));
    q[i].y = q[j].y + Math.sign(d) * m;
  };
  for (let i = k - 1; i >= 0; i--) pas(i, i + 1);
  for (let i = k + 1; i < pts.length; i++) pas(i, i - 1);
  return q;
}
/** Le son d'une lane sert-il a quelque chose ici ? Sinon le hasard n'y touche pas : ce que yoy a eteint reste eteint. */
function actif(L, i) {
  const f = Object.keys(FX).find(k => FX[k].p.includes(i)); if (f) return !!L.fx[f];
  if (L.type === 'master') return true;
  if (/^l[12]_/.test(i)) return L.lfo[+i[1] - 1].on;
  const vit = j => !!(L.curves[j] || L.links[j] || L.v[j] > 0);
  if (/^wt_/.test(i)) return vit('wt_lvl');
  if (/^nz_/.test(i)) return vit('nz_lvl');
  if (/^pass/.test(i)) return vit('passage');
  return true;
}
/** Courbes maitresses verrouillees, ou qui pilotent une lane ou un reglage verrouille (il changerait quand meme). */
const tenues = st => { const o = new Set(); st.masters.forEach((m, i) => { if (m.lock) o.add(i); }); st.lanes.concat([st.master]).forEach(L => { for (const i in L.links) if (L.lock || L.vr[i]) o.add(L.links[i].m); }); return o; };
function rndLien(l, k, R) {
  const sens = l.b - l.a, e = () => (R() - .5) * .5 * k, x = clamp(l.a + e(), 0, 1), y = clamp(l.b + e(), 0, 1);
  if (Math.sign(y - x) === Math.sign(sens) && Math.abs(y - x) > .04) { l.a = x; l.b = y; }
}
/** Random du preset en cours. a = 0..1 : distance a l'etat actuel. Ne touche ni aux samples, ni au type des lanes, ni a la
    duree, ni au centre, ni a l'entree du master, ni au mode des filtres. N'allume et n'eteint rien. Saute ce qui est verrouille : lane entiere (L.lock), reglage ou choix (L.vr). */
function randomize(st, a, seed) {
  const s = JSON.parse(JSON.stringify(st)), R = rng(seed);
  if (a <= 0) return s;
  const pic = (l, i) => { let j = Math.floor(R() * (l.length - 1)); return j >= i ? j + 1 : j; };
  const proba = (de, max) => R() < clamp((a - de) / (1 - de), 0, 1) * max, fixe = tenues(s);
  s.masters.forEach((m, i) => { const c = rndCurve(m.pts, a, R, true); if (!fixe.has(i)) m.pts = c; });
  s.lanes.concat([s.master]).forEach(L => {
    if (L.lock) return;
    const M = L.type === 'master', k = M ? a * .5 : a, vivant = paramsOf(L).filter(i => actif(L, i) && !L.vr[i]);
    vivant.forEach(i => {
      const r = P[i].r; if (!r) return;
      if (L.curves[i]) L.curves[i] = rndCurve(L.curves[i], k, R, i === 'vol');
      else if (L.links[i]) rndLien(L.links[i], k, R);
      else if (i === 'pitch' || i === 'pan') L.v[i] = clamp(L.v[i] + (R() - .5) * .3 * k, 0, 1);
      else { const c = norm(i, r[0]) + R() * (norm(i, r[1]) - norm(i, r[0])); L.v[i] += (c - L.v[i]) * k * (.4 + .6 * R()); }
    });
    if (!M) {
      if (L.type === 'synth') [['table', 'wt_lvl'], ['noise', 'nz_lvl']].forEach(([c, n]) => { if (actif(L, n) && !L.vr[c] && proba(.3, .7)) L.ch[c] = pic(CH[c], L.ch[c]); });
      L.lfo.forEach((f, j) => { if (f.on && !L.vr['shape' + j] && proba(.3, .7)) f.shape = pic(CH.shape, f.shape); });
    }
    [['cmode', 'crush'], ['dmode', 'dist'], ['dlmode', 'delay'], ['rmode', 'reverb']].forEach(([c, f]) => { if (L.fx[f] && !L.vr[c] && proba(.4, .6)) L.ch[c] = pic(CH[c], L.ch[c]); });
    if (!M && proba(.7, .8)) for (let i = L.order.length - 1; i > 0; i--) { const j = Math.floor(R() * (i + 1)); [L.order[i], L.order[j]] = [L.order[j], L.order[i]]; }
  });
  return s;
}
/** Modules de source : p reglages que le de du module bouge (jamais le niveau), c choix qu'il change, s = il lit un sample. */
const MOD = { onde: { t: 'synth', p: ['wt_pos', 'wt_str', 'wt_shift'], c: 'table', niv: 'wt_lvl' }, uni: { t: 'synth', p: ['wt_det', 'wt_bld', 'wt_spr'], c: 'uni', niv: 'wt_lvl' }, noise: { t: 'synth', p: ['nz_tone'], c: 'noise', niv: 'nz_lvl' }, sample: { t: 'sample', p: ['sm_scan'], s: 1 }, grain: { t: 'grain', p: SRC.grain.p, s: 1 } };
const VOIX = [1, 2, 3, 4, 5, 7, 9, 12, 16];
const autre = (l, x, R) => { const q = l.filter(y => y !== x); return q.length ? q[Math.floor(R() * q.length)] : x; };
function changer(L, q, sons, R) { if (q.s) { if (!L.vr.smp) L.smp.id = autre(sons, L.smp.id, R); } else if (!L.vr[q.c]) L.ch[q.c] = autre(q.c === 'uni' ? VOIX : CH[q.c].map((_, i) => i), L.ch[q.c], R); }
/** De d'un module : un autre son, et ses reglages libres bougent selon a. Les courbes, liens et niveaux restent. */
function deModule(st, id, m, a, seed, sons) {
  const s = JSON.parse(JSON.stringify(st)), R = rng(seed), L = s.lanes.find(l => l.id === id), q = MOD[m]; if (!L || L.lock || L.type !== q.t) return s;
  changer(L, q, sons, R);
  q.p.forEach(i => { const r = P[i].r, y = R(), z = R(); if (!L.vr[i] && !L.curves[i] && !L.links[i]) L.v[i] += (norm(i, r[0]) + y * (norm(i, r[1]) - norm(i, r[0])) - L.v[i]) * a * (.6 + .4 * z); });
  return s;
}
/** Random des sources : chaque lane libre prend une autre table, un autre bruit, un autre sample. Aucun reglage ni courbe ne bouge. */
function sources(st, seed, sons) {
  const s = JSON.parse(JSON.stringify(st)), R = rng(seed);
  s.lanes.forEach(L => { if (!L.lock) for (const m in MOD) { const q = MOD[m]; if (m !== 'uni' && q.t === L.type && (!q.niv || actif(L, q.niv))) changer(L, q, sons, R); } });
  return s;
}
// Role de chaque reglage dans une transition : m monte jusqu'au centre puis redescend, c creuse au centre, t traverse du debut a la
// fin, r se resserre jusqu'au centre. Suivi de la chance d'etre choisi.
const ROLE = {
  f_lp: ['m', 5], pitch: ['m', 4], pan: ['t', 3], wt_pos: ['m', 3], wt_det: ['m', 1], wt_str: ['m', 1], wt_shift: ['m', 1], nz_tone: ['m', 2], sm_scan: ['m', 2],
  gr_pos: ['t', 4], gr_dens: ['m', 3], gr_size: ['c', 2], gr_spray: ['m', 1], gr_wide: ['m', 1], f_hp: ['c', 1.5], f_res: ['m', 1.5], c_rate: ['c', 2], c_mix: ['m', 1],
  d_drv: ['m', 2], d_mix: ['m', 1], m_amt: ['m', 1.5], dl_time: ['r', 2], dl_fb: ['m', 1.5], dl_mix: ['c', 1], r_mix: ['c', 2.5], r_size: ['t', .7], l1_spd: ['m', 2], l2_spd: ['m', 1.5], l1_amt: ['m', 1], l2_amt: ['m', 1], e_high: ['m', 1.5], e_low: ['m', 1]
};
/** Automations seulement : fait varier les courbes et les liens existants, et en dessine de nouvelles, coherentes avec la bascule.
    Aucun potard, effet, son ou choix ne change. ids : lanes concernees (rien = toutes, courbes maitresses comprises).
    Les courbes nees ici et pas retouchees depuis (L.gen garde leur trace) sont remplacees au tirage suivant, elles ne s'empilent pas. */
function automations(st, a, seed, ids) {
  const s = JSON.parse(JSON.stringify(st)); if (a <= 0) return s;
  const R = rng(seed), fixe = tenues(s), amp = .3 + .7 * a, tens = () => (R() - .5) * .9;
  if (!ids) s.masters.forEach((m, i) => { const c = rndCurve(m.pts, a, R, true); if (!fixe.has(i)) m.pts = c; });
  s.lanes.concat([s.master]).forEach(L => {
    const M = L.type === 'master', id = M ? 'master' : L.id; if (L.lock || (ids && !ids.includes(id))) return;
    const g = L.gen || {}; L.gen = {};
    for (const i in g) if (L.curves[i] && JSON.stringify(L.curves[i]) === g[i]) { if (L.vr[i]) L.gen[i] = g[i]; else delete L.curves[i]; }
    for (const i in L.curves) if (!L.vr[i]) L.curves[i] = rndCurve(L.curves[i], a, R, i === 'vol' || i === 'm_in' || i === 'out');
    for (const i in L.links) if (!L.vr[i]) rndLien(L.links[i], a, R);
    const pose = (i, q) => { L.curves[i] = q.map(o => ({ p: o[0], y: clamp(o[1], 0, 1), t: o[2] || 0 })); L.gen[i] = JSON.stringify(L.curves[i]); };
    if (!M && !L.vr.vol && !L.curves.vol && !L.links.vol) pose('vol', [[-1, 0, tens()], [0, L.v.vol || norm('vol', 0), tens()], [1, 0]]);
    const vol = L.curves.vol || [], coupe = vol.some((o, i) => i && o.p === 0 && vol[i - 1].p === 0 && o.y < vol[i - 1].y - .2);
    let libres = paramsOf(L).filter(i => ROLE[i] && !L.vr[i] && !L.curves[i] && !L.links[i] && actif(L, i));
    for (let n = Math.min(libres.length, 1 + Math.round(a * (M ? 1 : 3))); n > 0; n--) {
      let x = R() * libres.reduce((z, i) => z + ROLE[i][1], 0), i = libres[0]; for (const j of libres) { x -= ROLE[j][1]; if (x <= 0) { i = j; break; } }
      libres = libres.filter(j => j !== i);
      const q = P[i].r, r0 = norm(i, q[0]), r1 = norm(i, q[1]), v = L.v[i], ro = ROLE[i][0], w = (r1 - r0) * amp, k = () => .55 + .45 * R();
      if (ro === 't') { const u = Math.max(v, r0), d = w * k(), lo = clamp(u - d / 2, r0, Math.max(r0, r1 - d)), sg = i === 'pan' && R() < .5; pose(i, sg ? [[-1, lo + d, tens()], [1, lo]] : [[-1, lo, tens()], [1, lo + d]]); continue; }
      // le potard donne la valeur a la bascule ; s'il est trop pres du bord pour laisser de la place, c'est l'autre bout qui part de lui
      const haut = ro === 'm'; let c = v;
      if (haut) { if (c > r1) c = r1; if (c - r0 < w * .4) c = Math.min(1, c + w * k()); } else { if (c < r0) c = r0; if (r1 - c < w * .4) c = Math.max(0, c - w * k()); }
      const bout = () => haut ? Math.max(Math.min(r0, c), c - w * k()) : Math.min(Math.max(r1, c), c + w * k()), d = bout(), f = bout();
      pose(i, ro === 'r' ? [[-1, d, tens()], [0, c], [1, c]] : coupe ? [[-1, d, tens()], [0, c], [0, d], [1, d]] : [[-1, d, tens()], [0, c, tens()], [1, f]]);
    }
  });
  return s;
}
/** Un etat garde par la premiere maquette devient lisible ici. */
function migrer(st) {
  const hz = y => 200 * Math.pow(90, y), vieux = !('m_in' in st.master.v);
  st.lanes.concat([st.master]).forEach(L => {
    if (vieux) {
      const t = y => norm('dl_tone', Math.log(Math.min(20000, hz(y)) / 20000) / Math.log(.02) * -100), s = y => norm('m_in', -24 + 36 * y);
      [['dl_tone', 'dl_tone', t], ['m_out', 'm_in', s]].forEach(([i, j, f]) => { if (i in L.v) L.v[j] = f(L.v[i]); if (L.curves[i]) { L.curves[j] = L.curves[i].map(o => ({ p: o.p, y: f(o.y), t: o.t })); if (i !== j) delete L.curves[i]; } if (L.links[i]) { L.links[j] = { m: L.links[i].m, a: f(L.links[i].a), b: f(L.links[i].b) }; if (i !== j) delete L.links[i]; } });
      delete L.v.m_out; if (L.act === 'm_out') L.act = 'm_in'; L.ch.fmode = 2;
      if (L.type !== 'master' && ['Souffle', 'Corps', 'Texture', 'Glisse 1', 'Glisse 2', 'Grave', 'Échos', 'Nappe à l’envers', 'Poussée', 'Chute', 'Frappe', 'Synthé', 'Sample', 'Granulaire'].includes(L.name)) L.name = '';
    }
    paramsOf(L).forEach(i => { if (!(i in L.v)) L.v[i] = norm(i, P[i].d); });
    const n = lane(L.type); for (const c in n.ch) if (!(c in L.ch)) L.ch[c] = n.ch[c]; L.gen = L.gen || {}; L.vr = L.vr || {}; L.lock = !!L.lock; L.seed = L.seed || 1;
  });
  return st;
}
/** Nom affiche : celui choisi, sinon Lane et sa place. */
const nom = (st, L) => L.name || 'Lane ' + (st.lanes.indexOf(L) + 1);

// ---------------------------------------------------------------- sources
const SIN = new Float32Array(2049); for (let i = 0; i <= 2048; i++) SIN[i] = Math.sin(2 * Math.PI * i / 2048);
const tables = {};
function harm(t, f, k) {                       // amplitude de l'harmonique k, frame f (0..n-1)
  if (t === 0) return f === 0 ? +(k === 1) : f === 1 ? (k & 1 ? (k & 2 ? -1 : 1) / (k * k) * .85 : 0) : f === 2 ? .55 / k : (k & 1 ? .75 / k : 0);
  if (t === 1) { const c = 1 + f * 2.2; return Math.exp(-Math.pow((k - c) / (1 + f * .5), 2)) + .25 * +(k === 1); }
  if (t === 2) return .9 / k * Math.sin(Math.PI * k * (.5 - f * .064));
  const c = 3 + f * 3; return (.7 * Math.exp(-Math.pow((k - c) / 2, 2)) + .5 * Math.exp(-Math.pow((k - c * 2.6) / 3, 2)) + .12 / k);
}
function table(t) {
  if (tables[t]) return tables[t];
  const nf = t === 0 ? 4 : 8, N = 2048, mips = 10, d = [], h = [];
  for (let f = 0; f < nf; f++) {
    const a = []; for (let k = 1; k <= 512; k++) a.push(harm(t, f, k));
    h.push(a); const row = []; let g = 1;
    for (let m = 0; m < mips; m++) {
      const w = new Float32Array(N + 1), H = 512 >> m;
      for (let k = 1; k <= H; k++) { const c = a[k - 1]; if (Math.abs(c) < 1e-5) continue; for (let i = 0; i < N; i++) w[i] += c * SIN[(i * k) & 2047]; }
      if (m === 0) { let x = 0; for (let i = 0; i < N; i++) x = Math.max(x, Math.abs(w[i])); g = .8 / (x || 1); }
      for (let i = 0; i < N; i++) w[i] *= g; w[N] = w[0]; row.push(w);
    }
    d.push(row); for (let k = 0; k < a.length; k++) a[k] *= g;
  }
  return tables[t] = { nf, d, h };
}
function synth(L, g, A, B, n, R) {
  const T = table(L.ch.table), U = clamp(L.ch.uni || 1, 1, 16), ph = [], pa = [], NP = 28, gl = new Float32Array(U), gr = new Float32Array(U);
  for (let u = 0; u < U; u++) ph.push(R());
  for (let i = 0; i < NP * U; i++) pa.push(R());
  const lv = g('wt_lvl'), po = g('wt_pos'), de = g('wt_det'), bl = g('wt_bld'), sp = g('wt_spr'), sx = g('wt_str'), sh = g('wt_shift'), pi = g('pitch');
  let inh = false; for (let i = 0; i < sx.length; i++) if (Math.abs(sx[i]) > 1 || sh[i] > .5) { inh = true; break; }
  for (let k = 0, s = 0; s < n; k++, s += K) {
    const e = Math.min(n, s + K), amp = Math.pow(lv[k] / 100, 1.5) * .55; if (amp < 1e-5) continue;
    const f0 = 440 * Math.pow(2, (L.ch.root - 69 + pi[k]) / 12), fp = po[k] / 100 * (T.nf - 1), a = Math.floor(fp), b = Math.min(T.nf - 1, a + 1), x = fp - a, det = Math.pow(de[k] / 100, 1.5);
    // comme l'oscillateur d'IDGems : Blend dose les voix de cote, Spread les ecarte, le niveau total reste le meme
    let som = 0; for (let u = 0; u < U; u++) { const z = U === 1 ? 0 : 2 * u / (U - 1) - 1, c = U === 1 || Math.abs(z) <= 1 / (U - 1) + 1e-4 ? 1 : bl[k] / 100, q = (z * sp[k] / 100 + 1) * Math.PI / 4; som += c * c; gl[u] = c * Math.cos(q) * 1.414; gr[u] = c * Math.sin(q) * 1.414; }
    const no = amp / Math.sqrt(som);
    for (let u = 0; u < U; u++) {
      const z = U === 1 ? 0 : 2 * u / (U - 1) - 1, fu = Math.min(f0 * Math.pow(2, z * det / 12), SR * .45), l = gl[u] * no, r = gr[u] * no;
      if (inh) {
        for (let j = 0; j < NP; j++) {
          const f = fu * Math.pow(j + 1, 1 + sx[k] / 250) + sh[k] * (j & 1 ? 1 : .6), am = f > SR * .45 || f < 15 ? 0 : T.h[a][j] + (T.h[b][j] - T.h[a][j]) * x, inc = f / SR; let q = pa[u * NP + j];
          if (Math.abs(am) > 1e-4) { const al = am * l, ar = am * r; for (let i = s; i < e; i++) { q += inc; if (q >= 1) q -= 1; const y = SIN[(q * 2048) | 0]; A[i] += al * y; B[i] += ar * y; } } else q = (q + inc * (e - s)) % 1;
          pa[u * NP + j] = q;
        }
        continue;
      }
      const inc = fu / SR, m = clamp(Math.ceil(Math.log2(1024 * inc)), 0, 9), ta = T.d[a][m], tb = T.d[b][m]; let q = ph[u];
      for (let i = s; i < e; i++) {
        q += inc; if (q >= 1) q -= 1;
        const w = q * 2048, j = w | 0, fr = w - j, va = ta[j] + (ta[j + 1] - ta[j]) * fr, vb = tb[j] + (tb[j + 1] - tb[j]) * fr, y = va + (vb - va) * x;
        A[i] += y * l; B[i] += y * r;
      }
      ph[u] = q;
    }
  }
}
function noise(type, g, A, B, n, R) {
  const lv = g('nz_lvl'), to = g('nz_tone'), S = [0, 1].map(() => ({ b: [0, 0, 0, 0, 0, 0, 0], h: 0, c: 0, l: 0, i1: 0, i2: 0, d: 0, o: 0 }));
  let drift = R() * 6, bf = 800, bq = 2;
  for (let k = 0, s = 0; s < n; k++, s += K) {
    const e = Math.min(n, s + K), amp = Math.pow(lv[k] / 100, 1.5) * .5, tn = to[k] / 100;
    drift += K / SR;
    if (type === 4) { bf = 350 + 900 * (.5 + .5 * Math.sin(drift * 1.9) * Math.sin(drift * .73 + 1)); bq = 3; }
    if (type === 6) { bf = 1500 + 900 * Math.sin(drift * 5.3) * Math.sin(drift * 1.1); bq = 2; }
    const G = Math.tan(Math.PI * bf / SR), a1 = 1 / (1 + G * (G + 1 / bq));
    const cut = tn < 0 ? 20000 * Math.pow(.01, -tn) : 20 * Math.pow(400, tn), lc = 1 - Math.exp(-2 * Math.PI * cut / SR);
    for (let c = 0; c < 2; c++) {
      const O = c ? B : A, z = S[c], b = z.b;
      for (let i = s; i < e; i++) {
        const w = R() * 2 - 1; let y = w * .5;
        if (type !== 0 && type !== 3) {
          b[0] = .99886 * b[0] + w * .0555179; b[1] = .99332 * b[1] + w * .0750759; b[2] = .969 * b[2] + w * .153852; b[3] = .8665 * b[3] + w * .3104856;
          b[4] = .55 * b[4] + w * .5329522; b[5] = -.7616 * b[5] - w * .016898; y = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + w * .5362) * .16; b[6] = w * .115926;
        }
        if (type === 2) { if (R() < .0006) z.c = (R() * 2 - 1) * 1.6; z.c *= .82; y = y * .25 + z.c; }
        else if (type === 3) { if ((z.h += .08) >= 1) { z.h -= 1; z.o = Math.round(w * 3) / 3 * .6; } y = z.o; }
        else if (type === 5) { if (R() < .004) z.c = .5 + R(); z.c *= .985; y = y * .3 + w * z.c * .5; }
        else if (type === 4 || type === 6) {
          const v3 = y * 2 - z.i2, v1 = a1 * z.i1 + G * a1 * v3, v2 = z.i2 + G * v1; z.i1 = 2 * v1 - z.i1; z.i2 = 2 * v2 - z.i2; y = v1 * (type === 6 ? 1.6 : 1.1);
          if (type === 6 && R() < .0002) z.c = 1; if (type === 6) { z.c *= .999; y += w * .25 * z.c; }
        }
        if (tn < -.01) { z.l += (y - z.l) * lc; z.d += (z.l - z.d) * lc; y = z.d * (1 - tn * 1.5); } else if (tn > .01) { z.l += (y - z.l) * lc; y -= z.l; }
        O[i] += y * amp;
      }
    }
  }
}
const lire = (d, x) => { const i = x | 0, f = x - i; return i < 0 || i >= d.length - 1 ? 0 : d[i] + (d[i + 1] - d[i]) * f; };
/** Place du sample dans la fenetre et sa vitesse a chaque pas. Avec Fit, la courbe de scan garde sa forme, et sa moyenne
    est ajustee pour finir pile au bon endroit. */
function placer(st, L, S, g) {
  const T = dur(st), c = st.centre * T, q = L.smp, t0 = q.fit ? 0 : clamp(tOf(st, q.start), 0, T), len = S ? S.L.length / S.sr : 0;
  const sc = g('sm_scan'), pi = g('pitch'), fin = q.fit === 1 ? T : q.fit === 2 ? c : T, dt = K / SR, v = i => sc[i] * (q.tape ? Math.pow(2, pi[i] / 12) : 1);
  const i0 = Math.floor(t0 / dt); let mul = 1, t1 = fin;
  if (q.fit) { let s = 0; for (let i = i0; i * dt < fin && i < sc.length; i++) s += v(i) * dt; mul = s > 0 ? len / s : 1; }
  else if (!q.loop) { let s = 0, i = i0; for (; i * dt < T && i < sc.length && s < len; i++) s += v(i) * dt; t1 = Math.min(T, i * dt); }
  return { t0, t1, len, v: i => v(i) * mul };
}
function sample(st, L, S, g, A, B, n) {
  if (!S) return;
  const q = L.smp, b = placer(st, L, S, g), N = S.L.length, pi = g('pitch'), s0 = Math.round(b.t0 * SR), s1 = Math.min(n, Math.round(b.t1 * SR)), D = 220;
  const wrap = x => q.loop && !q.fit ? ((x % N) + N) % N : x, dir = x => q.rev ? N - 1 - x : x;
  if (q.tape) {
    let x = 0;
    for (let i = s0; i < s1; i++) { x += b.v(Math.floor(i / K)) * S.sr / SR; const y = dir(wrap(x)), f = Math.min(1, (i - s0) / D, (s1 - i) / D); A[i] += lire(S.L, y) * f; B[i] += lire(S.R, y) * f; }
    return;
  }
  const H = 1536, W = H * 2; let x = 0;       // grains de 70 ms, moitie recouverts : la hauteur ne depend pas du scan
  for (let i = s0; i < s1; i += H) {
    const r = Math.pow(2, pi[Math.floor(i / K)] / 12) * S.sr / SR, x0 = dir(wrap(x)), sg = q.rev ? -1 : 1;
    for (let j = 0; j < W && i + j - H < s1; j++) {
      const o = i + j - H; if (o < s0) continue;
      const w = .5 - .5 * Math.cos(2 * Math.PI * j / W), y = x0 + sg * (j - H) * r, f = Math.min(1, (o - s0) / D, (s1 - o) / D) * w;
      A[o] += lire(S.L, y) * f; B[o] += lire(S.R, y) * f;
    }
    for (let j = 0; j < H; j += K) x += b.v(Math.floor((i + j) / K)) * S.sr / SR * K;
  }
}
function grain(L, S, g, A, B, n, R) {
  if (!S) return [];
  const ev = [], po = g('gr_pos'), si = g('gr_size'), de = g('gr_dens'), sp = g('gr_spray'), rv = g('gr_rev'), wi = g('gr_wide'), pi = g('pitch'), N = S.L.length;
  let t = 0;
  while (t < n) {
    const k = Math.floor(t / K), W = Math.max(64, Math.round(si[k] / 1000 * SR)), am = .9 / Math.sqrt(Math.max(1, de[k] * si[k] / 1000));
    const r = Math.pow(2, pi[k] / 12) * S.sr / SR, x0 = clamp(po[k] / 100 + (R() - .5) * sp[k] / 100, 0, 1) * (N - 2), sg = R() * 100 < rv[k] ? -1 : 1;
    const z = (R() * 2 - 1) * wi[k] / 100, l = am * Math.cos((z + 1) * Math.PI / 4) * 1.41, rr = am * Math.sin((z + 1) * Math.PI / 4) * 1.41, t0 = Math.floor(t);
    for (let j = 0; j < W && t0 + j < n; j++) { const w = .5 - .5 * Math.cos(2 * Math.PI * j / W), y = x0 + sg * j * r; if (y < 0 || y >= N - 1) break; A[t0 + j] += lire(S.L, y) * w * l; B[t0 + j] += lire(S.R, y) * w * rr; }
    ev.push({ t: t0 / SR, d: W / SR, x: x0 / N, v: sg * r * SR / N, z });
    t += SR / de[k] * (.6 + .8 * R());
  }
  return ev;
}

// ---------------------------------------------------------------- divisions du tempo (memes que CCB : D pointe, T triolet)
const DIV = []; [[64, .0625], [32, .125], [16, .25], [8, .5], [4, 1], [2, 2]].forEach(([n, b]) => DIV.push({ n: '1/' + n + 'T', b: b * 2 / 3 }, { n: '1/' + n, b }, { n: '1/' + n + 'D', b: b * 1.5 })); DIV.push({ n: '1 mes.', b: 4 });
function division(ms, bpm) { let m = null, e = 1e9; DIV.forEach(q => { const x = q.b * 60000 / bpm, d = Math.abs(Math.log(x / ms)); if (d < e && x < 1900) { e = d; m = { n: q.n, ms: x }; } }); return m; }

// ---------------------------------------------------------------- effets (en place)
const E = {
  filter(A, B, n, g, L) {
    const lp = g('f_lp'), hp = g('f_hp'), rs = g('f_res'), dr = g('f_drv'), z = [0, 1].map(() => new Float64Array(8)), md = L.ch.fmode;
    for (let k = 0, s = 0; s < n; k++, s += K) {
      const e = Math.min(n, s + K), gl = Math.tan(Math.PI * Math.min(lp[k], SR * .45) / SR), gh = Math.tan(Math.PI * hp[k] / SR), q = 1.41 - rs[k] / 100 * 1.3;
      const d = 1 + dr[k] / 100 * 7, on = lp[k] < 19500, oh = hp[k] > 21, c1 = 1 / (1 + gl * (gl + q)), c2 = 1 / (1 + gl * (gl + 1.41)), h1 = 1 / (1 + gh * (gh + q)), h2 = 1 / (1 + gh * (gh + 1.41));
      for (let c = 0; c < 2; c++) {
        const X = c ? B : A, y = z[c];
        for (let i = s; i < e; i++) {
          let x = X[i];
          if (d > 1.01) x = md === 1 ? (x > 0 ? 1 - Math.exp(-x * d) : Math.tanh(x * d * .7)) / Math.sqrt(d) : md === 0 ? Math.tanh(x * d) / Math.sqrt(d) : x;
          if (oh) for (let j = 0; j < 4; j += 2) { const G = gh, r = j ? h2 : h1, v3 = x - y[j + 1], v1 = r * y[j] + G * r * v3, v2 = y[j + 1] + G * v1; y[j] = 2 * v1 - y[j]; y[j + 1] = 2 * v2 - y[j + 1]; x = x - (j ? 1.41 : q) * v1 - v2; }
          if (on) for (let j = 4; j < 8; j += 2) { const G = gl, r = j > 4 ? c2 : c1, v3 = x - y[j + 1], v1 = r * y[j] + G * r * v3, v2 = y[j + 1] + G * v1; y[j] = 2 * v1 - y[j]; y[j + 1] = 2 * v2 - y[j + 1]; x = v2; }
          X[i] = x;
        }
      }
    }
  },
  crush(A, B, n, g, L) {
    const bi = g('c_bits'), ra = g('c_rate'), mx = g('c_mix'), md = L.ch.cmode, h = [0, 0]; let ph = 1;
    for (let i = 0; i < n; i++) {
      const k = (i / K) | 0, m = mx[k] / 100, q = Math.pow(2, bi[k] - 1); ph += ra[k] / SR;
      if (ph >= 1) { ph %= 1; for (let c = 0; c < 2; c++) { let x = clamp((c ? B : A)[i], -1, 1); h[c] = md === 1 ? (v => Math.sign(v) * (Math.pow(256, Math.abs(v)) - 1) / 255)(Math.round(Math.sign(x) * Math.log(1 + 255 * Math.abs(x)) / 5.545 * q) / q) : Math.round(x * q) / q; } }
      A[i] += (h[0] - A[i]) * m; B[i] += (h[1] - B[i]) * m;
    }
  },
  dist(A, B, n, g, L) {
    const dr = g('d_drv'), to = g('d_tone'), mx = g('d_mix'), md = L.ch.dmode, z = [0, 0], dc = [0, 0];
    for (let i = 0; i < n; i++) {
      const k = (i / K) | 0, d = Math.pow(10, dr[k] / 100 * 2), m = mx[k] / 100, co = 1 - Math.exp(-2 * Math.PI * Math.min(to[k], 20000) / SR), ag = Math.pow(d, -.6);
      for (let c = 0; c < 2; c++) {
        const X = c ? B : A, x = X[i], u = x * d; let y;
        if (md === 0) y = Math.tanh(u); else if (md === 1) y = u > 0 ? 1 - Math.exp(-u) : Math.tanh(u * .6) * .9; else if (md === 2) y = u / (1 + Math.abs(u)) * 1.2; else if (md === 3) y = clamp(u * 1.8, -.8, .8); else y = Math.sin(u * 1.5) * .9;
        dc[c] += (y - dc[c]) * .001; y = (y - dc[c]) * ag * 1.6; z[c] += (y - z[c]) * co; X[i] = x + (z[c] - x) * m;
      }
    }
  },
  mb(A, B, n, g) {
    const am = g('m_amt'), ti = g('m_time'), a1 = 1 - Math.exp(-2 * Math.PI * 160 / SR), a2 = 1 - Math.exp(-2 * Math.PI * 2500 / SR), z = [0, 0, 0, 0], ev = [0, 0, 0], gn = [1, 1, 1];
    for (let i = 0; i < n; i++) {
      const k = (i / K) | 0, a = am[k] / 100, x = A[i], y = B[i];
      z[0] += (x - z[0]) * a1; z[1] += (y - z[1]) * a1; z[2] += (x - z[2]) * a2; z[3] += (y - z[3]) * a2;
      const b = [z[0], z[1], z[2] - z[0], z[3] - z[1], x - z[2], y - z[3]], r = Math.exp(-1 / (ti[k] / 1000 * SR)); let l = 0, m = 0;
      for (let j = 0; j < 3; j++) {
        const p = Math.max(Math.abs(b[j * 2]), Math.abs(b[j * 2 + 1])); ev[j] = p > ev[j] ? ev[j] + (p - ev[j]) * .02 : p + (ev[j] - p) * r;
        if (!(i & 15)) { const db = 20 * Math.log10(ev[j] + 1e-6), up = db > -62 ? clamp((-24 - db) * .55, -18, 18) : clamp(18 + (db + 62), 0, 18); gn[j] += (Math.pow(10, up * a / 20) - gn[j]) * .05; }
        l += b[j * 2] * gn[j]; m += b[j * 2 + 1] * gn[j];
      }
      A[i] = l; B[i] = m;
    }
  },
  delay(A, B, n, g, L, st) {
    const ti = g('dl_time'), fb = g('dl_fb'), to = g('dl_tone'), ag = g('dl_age'), wi = g('dl_wid'), fo = g('dl_foc'), mx = g('dl_mix'), of = g('dl_off'), du = g('dl_duck');
    const N = 1 << 17, l = new Float32Array(N), r = new Float32Array(N), md = L.ch.dlmode, sync = L.ch.dlsync === 1, saut = L.ch.dltc === 1, cible = k => (sync ? division(ti[k], st.bpm).ms : ti[k]) / 1000 * SR;
    let d = cible(0), d2 = d, fd = 0, z1 = 0, z2 = 0, h1 = 0, h2 = 0, ev = 0, ph = 0, tg = d, co = 1, ch = 0, dr = 1, wo = 0;
    const rd = (b, x) => { x += N; const i = x | 0, f = x - i; return b[i & N - 1] * (1 - f) + b[i + 1 & N - 1] * f; };
    for (let i = 0; i < n; i++) {
      const k = (i / K) | 0;
      if (!(i % K)) { const t = to[k] / 100, a = ag[k] / 100; tg = cible(k); co = 1 - Math.exp(-2 * Math.PI * Math.min(18000 * (1 - .7 * a), 20000 * Math.pow(.02, Math.max(0, -t))) / SR); ch = t > .01 ? 1 - Math.exp(-2 * Math.PI * 20 * Math.pow(100, t) / SR) : 0; dr = 1 + a * 1.5; ph += K / SR; wo = a * (22 * Math.sin(ph * 4.1) + 7 * Math.sin(ph * 39)); }
      if (!saut) d += (tg - d) * .0008; else { if (fd <= 0 && Math.abs(tg - d) > d * .01) { d2 = tg; fd = 1; } if (fd > 0 && (fd -= 1 / 1300) <= 0) d = d2; }
      const w = i & N - 1, f = fb[k] / 100, m = mx[k] / 100, q = 1 + of[k] / 100, x = A[i], y = B[i];
      let y1 = rd(l, w - Math.max(20, d + wo)), y2 = rd(r, w - Math.max(20, (md === 1 ? d : d * q) + wo));
      if (fd > 0) { y1 = y1 * fd + rd(l, w - d2 - wo) * (1 - fd); y2 = y2 * fd + rd(r, w - (md === 1 ? d2 : d2 * q) - wo) * (1 - fd); }
      z1 += (y1 - z1) * co; z2 += (y2 - z2) * co; let a = z1, b = z2; if (ch) { h1 += (a - h1) * ch; h2 += (b - h2) * ch; a -= h1; b -= h2; }
      let u, v;
      if (md === 1) { l[w] = Math.tanh(((x + y) * .6 + b * f) * dr) / dr; r[w] = a; u = L.ch.dlpp ? y2 : y1; v = L.ch.dlpp ? y1 : y2; }
      else if (md === 2) { l[w] = Math.tanh(((x + y) * .5 + a * f) * dr) / dr; r[w] = Math.tanh(((x - y) * .5 + b * f) * dr) / dr; const p = fo[k] / 100, M = y1 * Math.min(1, 1 - p), Z = y2 * Math.min(1, 1 + p); u = M + Z; v = M - Z; }
      else { l[w] = Math.tanh((x + a * f) * dr) / dr; r[w] = Math.tanh((y + b * f) * dr) / dr; u = y1; v = y2; }
      if (md !== 2) { const M = (u + v) / 2, Z = (u - v) / 2 * wi[k] / 100; u = M + Z; v = M - Z; }
      const p = Math.max(Math.abs(x), Math.abs(y)); ev += (p - ev) * (p > ev ? .01 : .0001); const e = m * (1 - du[k] / 100 * Math.min(1, ev * 5));
      A[i] = x * (1 - m * .5) + u * e; B[i] = y * (1 - m * .5) + v * e;
    }
  },
  reverb(A, B, n, g, L, st) {
    const mx = g('r_mix'), de = g('r_dec'), sz = g('r_size'), da = g('r_damp'), pr = g('r_pre'), di = g('r_diff'), er = g('r_er'), lo = g('r_lo'), hi = g('r_hi'), ba = g('r_bass'), dep = g('r_mod'), rt = g('r_rate'), wi = g('r_wid'), du = g('r_duck'), rl = g('r_drel'), fz = g('r_frz');
    const base = [1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797], N = 8192, vt = L.ch.rmode === 1, NP = 1 << 15, pl = new Float32Array(NP), pq = new Float32Array(NP), fin = dur(st) * SR, cbas = 1 - Math.exp(-2 * Math.PI * 220 / SR);
    const l = base.map(() => new Float32Array(N)), z = new Float64Array(8), zb = new Float64Array(8), y = new Float64Array(8), ap = [[347, 0], [113, 0], [509, 1], [199, 1]].map(q => ({ d: q[0], c: q[1], b: new Float32Array(1024) })), F = [[0, 0, 0], [0, 0, 0]], v = [0, 0];
    const pre = k => (L.ch.rpsync === 1 ? Math.min(500, division(Math.max(8, pr[k]), st.bpm).ms) : pr[k]) / 1000 * SR, RE = [[.011, 0, .8], [.017, 1, .7], [.023, 1, .55], [.031, 0, .5], [.041, 1, .4], [.053, 0, .35]];
    let sc = sz[0] / 100 * 2 + .3, G = new Float64Array(8), Gb = new Float64Array(8), ph = 0, pd = pre(0), tp = pd, co = 1, cl = 0, ch = 1, eg = 0, ev = 0, rr = 0, tenu = 0;
    for (let i = 0; i < n; i++) {
      const k = (i / K) | 0, m = mx[k] / 100; sc += (sz[k] / 100 * 2 + .3 - sc) * .0002; const gele = fz[k] >= .5 && i < fin ? 1 : 0; tenu += (gele - tenu) * .001;
      if (!(i % K)) {
        for (let j = 0; j < 8; j++) { G[j] = Math.pow(10, -3 * base[j] * sc / SR / de[k]); Gb[j] = Math.pow(10, -3 * base[j] * sc / SR / (de[k] * ba[k])); }
        tp = pre(k); co = 1 - Math.exp(-2 * Math.PI * Math.min(da[k], vt ? 5000 : 18000) / SR); cl = 1 - Math.exp(-2 * Math.PI * lo[k] / SR); ch = 1 - Math.exp(-2 * Math.PI * hi[k] / SR); eg = er[k] <= -39.9 ? 0 : Math.pow(10, er[k] / 20); rr = 1 - Math.exp(-1 / (rl[k] / 1000 * SR));
      }
      ph += rt[k] * (vt ? 2.2 : 1) / SR; pd += (tp - pd) * .0008;
      for (let c = 0; c < 2; c++) { const q = F[c]; let x = c ? B[i] : A[i]; q[0] += (x - q[0]) * cl; x -= q[0]; q[1] += (x - q[1]) * ch; (c ? pq : pl)[i & NP - 1] = q[1]; }
      const ip = i - (pd | 0), dif = di[k] / 100 * .8; v[0] = pl[ip & NP - 1]; v[1] = pq[ip & NP - 1]; let e0 = 0, e1 = 0;
      if (eg) for (const q of RE) { const a = ip - ((q[0] * SR * sc * .7) | 0), x = (q[1] ? pq : pl)[a & NP - 1] * q[2]; if (q[1]) e1 += x; else e0 += x; }
      for (const a of ap) { const o = a.b[i - a.d & 1023], x = v[a.c] - o * dif; a.b[i & 1023] = x; v[a.c] = o + x * dif; }
      let su = 0; const mo = SIN[(ph % 1 * 2048) | 0] * dep[k] / 35 * (vt ? 9 : 4);
      for (let j = 0; j < 8; j++) { const x = i - base[j] * sc + (j & 1 ? mo : -mo) + N * 4, a = x | 0, f = x - a, o = l[j][a & N - 1] * (1 - f) + l[j][a + 1 & N - 1] * f; z[j] += (o - z[j]) * co; zb[j] += (z[j] - zb[j]) * cbas; const w = z[j] * G[j] + zb[j] * (Gb[j] - G[j]); y[j] = w + (o - w) * tenu; su += y[j]; }
      su *= .25;
      for (let j = 0; j < 8; j++) l[j][i & N - 1] = y[j] - su + v[j & 1] * .35 * (1 - tenu);
      const x0 = A[i], x1 = B[i], p = Math.max(Math.abs(x0), Math.abs(x1)); ev += (p - ev) * (p > ev ? .01 : rr);
      let u = y[0] + y[2] - y[4] + y[6] + e0 * eg, w = y[1] - y[3] + y[5] + y[7] + e1 * eg; const M = (u + w) / 2, Z = (u - w) / 2 * wi[k] / 100, e = m * (1 - du[k] / 100 * Math.min(1, ev * 5));
      A[i] = x0 * (1 - m * .6) + (M + Z) * e; B[i] = x1 * (1 - m * .6) + (M - Z) * e;
    }
  },
  eq(A, B, n, g) {
    const lo = g('e_low'), mi = g('e_mid'), fr = g('e_freq'), hi = g('e_high'), z = [0, 1].map(() => [0, 0, 0, 0]), a1 = 1 - Math.exp(-2 * Math.PI * 140 / SR), a2 = 1 - Math.exp(-2 * Math.PI * 5000 / SR);
    for (let k = 0, s = 0; s < n; k++, s += K) {
      const gl = Math.pow(10, lo[k] / 20) - 1, gm = Math.pow(10, mi[k] / 20) - 1, gh = Math.pow(10, hi[k] / 20) - 1, G = Math.tan(Math.PI * fr[k] / SR), r = 1 / (1 + G * (G + 1));
      for (let c = 0; c < 2; c++) { const X = c ? B : A, y = z[c]; for (let i = s; i < Math.min(n, s + K); i++) { const x = X[i]; y[0] += (x - y[0]) * a1; y[1] += (x - y[1]) * a2; const v3 = x - y[3], v1 = r * y[2] + G * r * v3, v2 = y[3] + G * v1; y[2] = 2 * v1 - y[2]; y[3] = 2 * v2 - y[3]; X[i] = x + y[0] * gl + v1 * gm + (x - y[1]) * gh; } }
    }
  },
  comp(A, B, n, g) {
    const th = g('k_thr'), ra = g('k_rat'), mx = g('k_mix'); let ev = 0;
    for (let i = 0; i < n; i++) { const k = (i / K) | 0, p = Math.max(Math.abs(A[i]), Math.abs(B[i])); ev += (p - ev) * (p > ev ? .003 : .0002); const o = 20 * Math.log10(ev + 1e-6) - th[k], sl = 1 - 1 / ra[k], w = Math.pow(10, (-(o > 0 ? o * sl : 0) - th[k] * sl * .35) / 20), m = mx[k] / 100, q = 1 + (w - 1) * m; A[i] *= q; B[i] *= q; }
  }
};

// ---------------------------------------------------------------- rendu
/** Valeurs reelles d'un reglage a chaque pas de K echantillons, LFO compris. */
function ticks(st, L, nt) {
  const cache = {}, dt = K / SR, ps = new Float32Array(nt); for (let i = 0; i < nt; i++) ps[i] = pOf(st, i * dt);
  const nu = id => { const f = source(st, L, id), a = new Float32Array(nt); for (let i = 0; i < nt; i++) a[i] = f(ps[i]); return a; };
  const lf = L.type === 'master' ? [] : L.lfo.map((o, j) => {
    if (!o.on) return null;
    const sp = nu('l' + (j + 1) + '_spd'), am = nu('l' + (j + 1) + '_amt'), w = new Float32Array(nt), R = rng(77 + j); let ph = 0, h = R() * 2 - 1;
    for (let i = 0; i < nt; i++) { ph += real('l1_spd', sp[i]) * dt; if (ph >= 1) { ph %= 1; h = R() * 2 - 1; } w[i] = (o.shape === 0 ? Math.sin(2 * Math.PI * ph) : o.shape === 1 ? 1 - 4 * Math.abs(ph - .5) : o.shape === 2 ? 1 - 2 * ph : o.shape === 3 ? (ph < .5 ? 1 : -1) : h) * am[i] * .5; }
    return { t: o.target, w };
  });
  return id => {
    if (cache[id]) return cache[id];
    const a = nu(id);
    lf.forEach(o => { if (o && o.t === id) for (let i = 0; i < nt; i++) a[i] = clamp(id === 'vol' && a[i] <= 0 ? 0 : a[i] + o.w[i] * (id === 'vol' ? .5 : 1) - (id === 'vol' ? Math.abs(o.w[i]) * .5 : 0), 0, 1); });
    for (let i = 0; i < nt; i++) a[i] = real(id, a[i]);
    return cache[id] = a;
  };
}
const lin = (db, bas) => db <= bas + .01 ? 0 : Math.pow(10, db / 20);
function gain(A, B, n, f) { let g0 = f(0); for (let k = 0, s = 0; s < n; k++, s += K) { const g1 = f(k + 1), e = Math.min(n, s + K); for (let i = s; i < e; i++) { const x = (i - s) / K, l = g0[0] + (g1[0] - g0[0]) * x, r = g0[1] + (g1[1] - g0[1]) * x; A[i] *= l; B[i] *= r; } g0 = g1; } }
function renderLane(st, L, samples) {
  const T = dur(st), nw = Math.round(T * SR), n = nw + Math.round(TAIL * SR), nt = Math.ceil(n / K) + 2, g0 = ticks(st, L, nt), R = rng(1234 + L.seed * 977);
  const A = new Float32Array(n), B = new Float32Array(n), c = st.centre * T, pas = g0('passage'), pw = g0('pass_w');
  let doux = false; for (let i = 0; i < nt; i++) if (pas[i] > .5) { doux = true; break; }
  let pit = g0('pitch'); if (doux) { pit = pit.slice(); for (let i = 0; i < nt; i++) pit[i] -= 4 * pas[i] / 100 * Math.tanh((i * K / SR - c) / pw[i] * 2); }
  const g = id => id === 'pitch' ? pit : g0(id), S = samples[L.smp.id]; let ev = null;
  if (L.type === 'synth') { synth(L, g, A, B, nw, R); noise(L.ch.noise, g, A, B, nw, R); }
  else if (L.type === 'sample') sample(st, L, S, g, A, B, nw);
  else ev = grain(L, S, g, A, B, nw, R);
  const D = 256; for (let i = 0; i < D; i++) { const w = i / D; A[i] *= w; B[i] *= w; A[nw - 1 - i] *= w; B[nw - 1 - i] *= w; }
  for (let i = nw; i < n; i++) A[i] = B[i] = 0;
  const vo = g('vol'); gain(A, B, n, k => { const x = lin(vo[Math.min(k, nt - 1)], -60); return [x, x]; });
  L.order.forEach(f => { if (L.fx[f]) E[f](A, B, n, g, L, st); });
  if (doux) {                                 // l'air entre le son et l'oreille : plus loin = plus sombre et moins fort
    let l = 0, r = 0; for (let i = 0; i < n; i++) { const k = (i / K) | 0, a = pas[k] / 100, d = Math.abs(i / SR - c) / pw[k], co = 1 - Math.exp(-2 * Math.PI * (18000 / (1 + d * d * 5 * a)) / SR); l += (A[i] - l) * co; r += (B[i] - r) * co; A[i] += (l - A[i]) * a; B[i] += (r - B[i]) * a; }
  }
  const pa = g('pan'), ou = g('out');
  gain(A, B, n, k => { k = Math.min(k, nt - 1); const a = pas[k] / 100, d = (k * K / SR - c) / pw[k], z = clamp(pa[k] / 100 + a * Math.tanh(d * 1.6) * .9, -1, 1), o = lin(ou[k], -60) * Math.pow(1 / (1 + d * d), a * .6), x = (z + 1) * Math.PI / 4; return [o * Math.min(1, Math.cos(x) * 1.414), o * Math.min(1, Math.sin(x) * 1.414)]; });
  return { L: A, R: B, ev };
}
function renderMaster(st, bufs) {
  const n = Math.round(dur(st) * SR) + Math.round(TAIL * SR), nt = Math.ceil(n / K) + 2, A = new Float32Array(n), B = new Float32Array(n), g = ticks(st, st.master, nt);
  bufs.forEach(b => { for (let i = 0; i < n; i++) { A[i] += b.L[i] * .7; B[i] += b.R[i] * .7; } });
  // entree fixe en tete de chaine : on peut couper le son et laisser sonner les effets
  const o = g('m_in'); gain(A, B, n, k => { const x = lin(o[Math.min(k, nt - 1)], -60); return [x, x]; });
  st.master.order.forEach(f => { if (st.master.fx[f]) E[f](A, B, n, g, st.master, st); });
  // limiteur : plafond -0,3 dB, anticipation 2 ms, puis arret net des valeurs non finies ; fondu en toute fin de queue
  const LA = 88, C = .966, fin = Math.round(.25 * SR); let e = 1;
  const need = new Float32Array(n); for (let i = 0; i < n; i++) { if (!isFinite(A[i])) A[i] = 0; if (!isFinite(B[i])) B[i] = 0; const p = Math.max(Math.abs(A[i]), Math.abs(B[i])); need[i] = p > C ? C / p : 1; }
  const q = []; let h = 0;
  for (let i = 0, j = 0; i < n; i++) { for (; j < Math.min(n, i + LA); j++) { while (q.length > h && need[q[q.length - 1]] >= need[j]) q.pop(); q.push(j); } while (q[h] < i) h++; const m = need[q[h]]; e = m < e ? Math.max(m, e - (1 - m) / LA * 1.5) : e + (m - e) * .0004; const f = n - i < fin ? (n - i) / fin : 1; A[i] = clamp(A[i] * e, -C, C) * f; B[i] = clamp(B[i] * e, -C, C) * f; if (h > 4096) { q.splice(0, h); h = 0; } }
  return { L: A, R: B, sr: SR };
}
function render(st, samples) { const solo = st.lanes.some(l => l.solo); return renderMaster(st, st.lanes.filter(l => l.on && (!solo || l.solo)).map(l => renderLane(st, l, samples))); }

// ---------------------------------------------------------------- sons de test (fabriques ici, libres)
function sonsTest() {
  const mk = (n, s, f) => { const N = Math.round(s * SR), L = new Float32Array(N), R = new Float32Array(N); f(L, R, N); let p = 0; for (let i = 0; i < N; i++) p = Math.max(p, Math.abs(L[i]), Math.abs(R[i])); for (let i = 0; i < N; i++) { L[i] *= .8 / p; R[i] *= .8 / p; } return { name: n, L, R, sr: SR }; };
  return {
    cymbale: mk('Cymbale (test)', 2.5, (L, R, N) => { const r = rng(5), f = Array.from({ length: 34 }, () => 320 * Math.pow(2, r() * 4.6)), a = f.map(() => r() * 6), b = f.map(() => r() * 6); for (let i = 0; i < N; i++) { const t = i / SR; let x = 0, y = 0; for (let j = 0; j < 34; j++) { const e = Math.exp(-t * (1 + j * .11)); x += Math.sin(6.2832 * f[j] * t + a[j]) * e; y += Math.sin(6.2832 * f[j] * 1.002 * t + b[j]) * e; } const h = Math.exp(-t * 5) * 9; L[i] = x + (r() - .5) * h; R[i] = y + (r() - .5) * h; } }),
    foret: mk('Forêt, vent (test)', 4, (L, R, N) => { const r = rng(9); [L, R].forEach((X, c) => { let a = 0, b = 0; for (let i = 0; i < N; i++) { const t = i / SR, k = .03 + .05 * (.5 + .5 * Math.sin(t * 2.1 + c)); a += (r() - .5 - a) * k; b += (a - b) * k; X[i] = b * (1.2 + Math.sin(t * 3.3 + c * .7)); if (Math.sin(t * 5) > .97) X[i] += .05 * Math.sin(6.2832 * (2600 + 500 * Math.sin(t * 60)) * t) * (c ? .4 : 1); } }); }),
    cordes: mk('Nappe (test)', 4, (L, R, N) => { const r = rng(3), fs = [110, 164.8, 220, 261.6, 329.6]; fs.forEach(f0 => [L, R].forEach(X => { for (let u = 0; u < 3; u++) { const f = f0 * (1 + (r() - .5) * .012); let p = r(), l = 0; for (let i = 0; i < N; i++) { p += f / SR; if (p >= 1) p -= 1; l += (p * 2 - 1 - l) * .12; X[i] += l * Math.min(1, i / 8000, (N - i) / 8000); } } })); })
  };
}

// ---------------------------------------------------------------- presets
const M = (n, pts) => ({ name: n, pts: pts.map(q => ({ p: q[0], y: q[1], t: q[2] || 0 })) });
const etat = o => (o.lanes.forEach((l, i) => l.seed = i + 1), { name: o.name, bars: o.bars, centre: o.centre, bpm: o.bpm || 120, masters: o.masters || [], lanes: o.lanes, master: lane('master', o.master) });
const PRESETS = {
  'Whoosh sombre': () => etat({ name: 'Whoosh sombre', bars: 4, centre: .3125, master: { v: { m_in: 7 } }, masters: [M('M1', [[-1, 0, .25], [0, 1, -.35], [1, 0]])],
    lanes: [
      lane('synth', { open: true, v: { wt_lvl: 0, nz_lvl: 100, nz_tone: -12, r_mix: 40, r_dec: 4, r_damp: 3200, f_res: 22, f_hp: 210 }, ch: { noise: 1 }, fx: ['filter', 'reverb'],
        c: { vol: [[-1, -60], [-.85, -36], [0, 3], [.12, -9], [1, -44]], pan: [[-1, -35], [0, 0], [1, 30]] }, l: { f_lp: [0, 330, 3000] } }),
      lane('synth', { v: { wt_lvl: 75, wt_pos: 35, wt_det: 45, wt_str: 25, nz_lvl: 0, r_mix: 55, r_dec: 5, r_damp: 2400, l1_spd: 3.5, l1_amt: 14, f_hp: 170 }, ch: { root: 52 }, lfo: [{ on: true, target: 'vol' }], fx: ['filter', 'reverb'],
        c: { vol: [[-1, -60], [-.7, -40], [0, -8], [1, -50]], pitch: [[-1, -5, .3], [0, 3, -.3], [1, -7]] }, l: { f_lp: [0, 300, 1300] } }),
      lane('grain', { v: { gr_size: 180, gr_dens: 40, gr_spray: 30, r_mix: 50, pitch: 0, r_damp: 3000, f_hp: 250 }, smp: { id: 'foret' }, fx: ['filter', 'reverb'],
        c: { vol: [[-1, -60], [-.8, -34], [0, 0], [1, -48]], gr_pos: [[-1, 10], [1, 85]] }, l: { f_lp: [0, 300, 4200] } })] }),
  'Sweep atonal': () => etat({ name: 'Sweep atonal', bars: 5, centre: 1, masters: [M('M1', [[-1, 0, .55], [0, 1]])],
    lanes: [
      lane('synth', { open: true, v: { wt_lvl: 95, wt_pos: 12, wt_det: 60, nz_lvl: 0, r_mix: 25, r_damp: 9000 }, ch: { table: 1, root: 53 }, fx: ['reverb'], c: { vol: [[-1, 2], [0, 4]], wt_str: [[-1, -20], [0, 60]], wt_shift: [[-1, 0, .4], [0, 160]] }, l: { pitch: [0, 0, 40] } }),
      lane('synth', { v: { wt_lvl: 90, wt_pos: 10, wt_det: 80, nz_lvl: 0, r_mix: 25, r_damp: 9000 }, ch: { table: 3, root: 56 }, fx: ['reverb'], c: { vol: [[-1, 1], [0, 3]], wt_str: [[-1, -30], [0, 35]] }, l: { pitch: [0, -6, 28] } }),
      lane('synth', { v: { wt_lvl: 90, wt_pos: 60, wt_det: 50, nz_lvl: 60, nz_tone: -60, f_hp: 45, d_drv: 40, d_mix: 60, d_tone: 900 }, ch: { root: 31, noise: 1 }, fx: ['dist', 'filter'], c: { vol: [[-1, -60], [-.7, -30], [-.55, -14], [0, -3]], f_lp: [[-1, 130], [-.06, 260, .6], [0, 6000]] } })] }),
  'Riser à échos': () => etat({ name: 'Riser à échos', bars: 5, centre: .7, masters: [M('M1', [[-1, 0, .3], [0, 1], [0, 0], [1, 0]])],
    lanes: [
      lane('sample', { open: true, v: { r_mix: 12, r_dec: 1.2, dl_fb: 93, dl_mix: 90, dl_tone: -27, dl_age: 10 }, smp: { id: 'cymbale', start: -1 }, fx: ['delay', 'reverb', 'filter'], order: ['delay', 'reverb', 'filter', 'crush', 'dist', 'mb'],
        c: { vol: [[-1, 6], [-.985, -4], [-.97, -60]], dl_time: [[-1, 190], [-.35, 70], [0, 34]], pitch: [[-1, -10], [0, 14]], out: [[-1, 0], [0, -4], [0, -60], [1, -60]] }, l: { f_lp: [0, 900, 9000] } }),
      lane('sample', { v: { r_mix: 35, r_dec: 2.4, r_damp: 5000, pitch: -5 }, smp: { id: 'cordes', rev: true, fit: 2 }, fx: ['filter', 'reverb'], c: { vol: [[-1, -46], [0, 2], [0, -60], [1, -60]] }, l: { f_lp: [0, 300, 7000] } }),
      lane('synth', { v: { wt_lvl: 70, wt_pos: 66, wt_det: 60, nz_lvl: 60, nz_tone: -20, d_drv: 35, r_mix: 12, f_hp: 90 }, ch: { root: 33 }, fx: ['filter', 'dist', 'reverb'], c: { vol: [[-1, -60], [-.6, -36], [0, 0], [0, -60], [1, -60]], pitch: [[-1, -5], [0, 7]] }, l: { f_lp: [0, 200, 5000] } })] }),
  'Downfall': () => etat({ name: 'Downfall', bars: 4, centre: .0625, masters: [M('M1', [[-1, .8], [0, 1, -.4], [1, 0]])],
    lanes: [
      lane('synth', { open: true, v: { wt_lvl: 85, wt_pos: 66, wt_det: 45, nz_lvl: 0, d_drv: 45, r_mix: 30 }, ch: { root: 45 }, fx: ['dist', 'filter', 'reverb'], c: { vol: [[-1, -30], [0, 0], [.7, -10], [1, -60]] }, l: { pitch: [0, -30, 19], f_lp: [0, 90, 7000] } }),
      lane('synth', { v: { wt_lvl: 0, nz_lvl: 90, r_mix: 40, r_dec: 5 }, ch: { noise: 4 }, fx: ['filter', 'reverb'], c: { vol: [[-1, -40], [0, 0], [1, -46]] }, l: { f_lp: [0, 200, 12000] } }),
      lane('sample', { v: { r_mix: 45, r_dec: 6, pitch: -9 }, smp: { id: 'cymbale', start: 0 }, fx: ['reverb'], c: { vol: [[-1, 0], [0, 0], [1, -30]] } })] }),
  'Départ (3 lanes)': () => etat({ name: 'Départ (3 lanes)', bars: 4, centre: .3125, lanes: ['synth', 'sample', 'grain'].map((t, i) => lane(t, { open: !i, fx: ['filter'], c: { vol: [[-1, -60], [0, 0], [1, -60]] } })) })
};

root.Transi = { SR, K, TAIL, P, FX, CH, SRC, LFX, MFX, PRESETS, clamp, norm, real, texte, paramsOf, lane, at, source, dur, pOf, tOf, rndCurve, randomize, automations, sources, deModule, MOD, actif, migrer, nom, division, placer, ticks, renderLane, renderMaster, render, sonsTest, rng };
})(typeof window !== 'undefined' ? window : globalThis);
if (typeof module !== 'undefined') module.exports = globalThis.Transi;
