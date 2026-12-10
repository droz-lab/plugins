// Banc du de-esser DrozVox. node banc/deesser.js [rendus]
// Phrase de synthese : voyelles (voix3) + S dur, S doux, "ts" court, "z" voise (voyelle + souffle), respiration, silence.
// Mesures : transparence, latence, baisse des S, voyelles intactes, delta, bruit musical, frequences, extremes,
// taille de bloc, automation, stereo.
const { DeEsser } = require('../drozvox-deesser.js');
const voix3 = require('./voix3.js');
const D = require('../droztune-dsp.js');
const fsys = require('fs');

let seed = 7; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
function biquad(x, type, f, q, fs) {   // RBJ
  const w = 2 * Math.PI * f / fs, a = Math.sin(w) / (2 * q), c = Math.cos(w); let b0, b1, b2, a0 = 1 + a, a1 = -2 * c, a2 = 1 - a;
  if (type === 'hp') { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; } else if (type === 'lp') { b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; }
  else { b0 = a; b1 = 0; b2 = -a; }   // passe-bande, 0 dB au sommet
  const y = new Float32Array(x.length); let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  for (let i = 0; i < x.length; i++) { const v = (b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0; x2 = x1; x1 = x[i]; y2 = y1; y1 = v; y[i] = v; }
  return y;
}
const rms = (x, a = 0, b = x.length) => { let s = 0; for (let i = a; i < b; i++) s += x[i] * x[i]; return Math.sqrt(s / Math.max(1, b - a)); };
const dB = (v) => 20 * Math.log10(v + 1e-20);
function sifflante(n, fs, centre, niveauRms) {   // bruit filtre 3,5 - 12 kHz, bosse a centre
  let b = new Float32Array(n).map(() => rnd());
  b = biquad(biquad(b, 'hp', 3500, 0.7, fs), 'hp', 3500, 0.7, fs);
  b = biquad(b, 'lp', Math.min(12000, 0.45 * fs), 0.7, fs);
  const bosse = biquad(b, 'bp', centre, 2, fs); for (let i = 0; i < n; i++) b[i] = 0.5 * b[i] + 2 * bosse[i];
  const env = (i) => Math.min(1, i / (0.02 * fs), (n - i) / (0.025 * fs));
  for (let i = 0; i < n; i++) b[i] *= env(i);
  const k = niveauRms / rms(b); for (let i = 0; i < n; i++) b[i] *= k; return b;
}
// construit la phrase ; rend aussi les zones (type, debut, fin)
function phrase(fs, opts = {}) {
  const v = (notes, f) => voix3(fs, { notes, formants: f }).x;
  const A = v([[57, 0.5, 0]]), E = v([[60, 0.45, 0]], [[450, 80], [1900, 120], [2600, 180], [3400, 220]]), O = v([[62, 0.5, 0]], [[500, 80], [850, 90], [2400, 150]]);
  const nivV = rms(A, Math.round(0.05 * fs), A.length - Math.round(0.05 * fs));
  const parts = [], zones = []; let t = 0;
  const pousser = (x, type) => { parts.push(x); zones.push({ type, a: t, b: t + x.length }); t += x.length; };
  const sil = (s) => pousser(new Float32Array(Math.round(s * fs)), 'silence');
  sil(0.1);
  pousser(A, 'voyelle');
  pousser(sifflante(Math.round(0.16 * fs), fs, 6800, nivV * (opts.dur || 0.9)), 'S dur');
  pousser(E, 'voyelle');
  pousser(sifflante(Math.round(0.12 * fs), fs, 8000, nivV * 0.18), 'S doux');
  pousser(O, 'voyelle');
  pousser(sifflante(Math.round(0.05 * fs), fs, 7500, nivV * 0.9), 'ts');
  const Z = v([[59, 0.3, 0]]); const zs = sifflante(Z.length, fs, 6500, nivV * 0.5); for (let i = 0; i < Z.length; i++) Z[i] = 0.7 * Z[i] + zs[i];
  pousser(Z, 'z voise');
  const resp = new Float32Array(Math.round(0.3 * fs)).map(() => rnd()); const rf = biquad(biquad(resp, 'lp', 3000, 0.7, fs), 'hp', 300, 0.7, fs);
  { const k = nivV * 0.08 / rms(rf); for (let i = 0; i < rf.length; i++) rf[i] *= k * Math.sin(Math.PI * i / rf.length); }
  pousser(rf, 'respiration');
  pousser(v([[55, 0.6, 0]]), 'voyelle');
  sil(0.3);
  const x = new Float32Array(t); let o = 0; for (const p of parts) { x.set(p, o); o += p.length; }
  return { x, zones };
}
function traiter(x, fs, reg, blocs, canaux) {   // canaux : [x] ou [xL, xR]
  const ch = canaux || [x], nc = ch.length, d = new DeEsser(fs, nc); d.regler(reg); d.mixOn = d.r.on ? 1 : 0; d.mixDelta = d.r.delta ? 1 : 0;
  const n = ch[0].length + d.latence, outs = ch.map(() => new Float32Array(n));
  let i = 0, b = 0, redMax = 0;
  while (i < n) {
    const m = Math.min(n - i, blocs ? blocs(b++) : 128);
    const ins = ch.map((c) => { const s = new Float32Array(m); for (let k = 0; k < m; k++) s[k] = c[i + k] || 0; return s; });
    const o = ch.map(() => new Float32Array(m));
    if (reg.automation) reg.automation(d, i);
    d.bloc(ins, o, m); redMax = Math.max(redMax, d.redMax);
    o.forEach((s, c) => outs[c].set(s, i)); i += m;
  }
  return { y: outs.map((s) => s.subarray(d.latence)), L: d.latence, redMax, d };
}
function bandeDb(x, a, b, fs, lo, hi) {   // energie dans [lo, hi] d'un segment (filtres 8e ordre : la mesure ne doit pas deborder)
  let y = x.subarray(a, b); for (let k = 0; k < 2; k++) { y = biquad(biquad(y, 'hp', lo, 0.54, fs), 'hp', lo, 1.31, fs); y = biquad(biquad(y, 'lp', hi, 0.54, fs), 'lp', hi, 1.31, fs); }
  return dB(rms(y));
}
let ok = true; const verif = (cond, txt) => { console.log((cond ? '  ok   ' : '  ECHEC ') + txt); if (!cond) ok = false; };

console.log('== 1. Transparence et latence');
for (const fs of [44100, 48000, 96000, 192000]) {
  const { x } = phrase(fs);
  const r0 = traiter(x, fs, { reduction: 0 }), rOff = traiter(x, fs, { on: false, reduction: 24 });
  let e0 = 0, eO = 0; for (let i = 0; i < x.length; i++) { e0 = Math.max(e0, Math.abs(r0.y[0][i] - x[i])); eO = Math.max(eO, Math.abs(rOff.y[0][i] - x[i])); }
  const imp = new Float32Array(8192); imp[100] = 1; const ri = traiter(imp, fs, { reduction: 0 }); let pk = 0, kk = 0; for (let i = 0; i < ri.y[0].length; i++) if (Math.abs(ri.y[0][i]) > pk) { pk = Math.abs(ri.y[0][i]); kk = i; }
  verif(dB(e0) < -100 && dB(eO) < -100 && kk === 100, fs + ' Hz : latence ' + r0.L + ' ech. (' + (r0.L / fs * 1000).toFixed(1) + ' ms), ecart Reduction 0 ' + dB(e0).toFixed(0) + ' dB, eteint ' + dB(eO).toFixed(0) + ' dB, impulsion a ' + kk);
}

console.log('== 2. Ce que fait le reglage par defaut (48 kHz) : baisse par zone, bande 4,5 - 12 kHz et corps 150 - 2500 Hz');
const FS = 48000, P = phrase(FS), x = P.x;
function bilan(reg, titre, montrer) {
  const r = traiter(x, FS, reg), y = r.y[0], res = {};
  for (const z of P.zones) {
    const m = Math.round(0.01 * FS), a = z.a + m, b = z.b - m; if (b <= a) continue;
    const bx = bandeDb(x, a, b, FS, 4500, 12000), by = bandeDb(y, a, b, FS, 4500, 12000), cx = bandeDb(x, a, b, FS, 150, 2500), cy = bandeDb(y, a, b, FS, 150, 2500);
    (res[z.type] = res[z.type] || []).push({ bande: by - bx, corps: cy - cx, tout: dB(rms(y, a, b)) - dB(rms(x, a, b)) });
  }
  const moy = (l, k) => l.reduce((s, o) => s + o[k], 0) / l.length;
  if (montrer) for (const t in res) if (t !== 'silence') console.log('   ' + titre.padEnd(18) + t.padEnd(12) + ' bande ' + moy(res[t], 'bande').toFixed(1).padStart(6) + ' dB   corps ' + moy(res[t], 'corps').toFixed(2).padStart(6) + ' dB   total ' + moy(res[t], 'tout').toFixed(1).padStart(6) + ' dB');
  return { res, moy, r };
}
const def = bilan({}, 'defaut', true);
const g = (t, k) => def.moy(def.res[t], k);
verif(g('S dur', 'bande') < -5, 'S dur baisse de plus de 5 dB dans la bande');
verif(g('ts', 'bande') < -4, '"ts" court (50 ms) baisse de plus de 4 dB');
verif(g('S doux', 'bande') > -3, 'S doux peu touche (moins de 3 dB)');
verif(Math.abs(g('voyelle', 'tout')) < 0.1 && Math.abs(g('voyelle', 'corps')) < 0.05, 'voyelles intactes (moins de 0,1 dB)');
verif(Math.abs(g('z voise', 'corps')) < 0.3, '"z" voise : corps garde (moins de 0,3 dB)');
verif(Math.abs(g('respiration', 'tout')) < 0.5, 'respiration intacte');
// silence : sortie nulle
{ const y = def.r.y[0]; let m = 0; for (const z of P.zones) if (z.type === 'silence') for (let i = z.a; i < z.b; i++) m = Math.max(m, Math.abs(y[i])); verif(m === 0 || dB(m) < -120, 'silence : sortie nulle (' + (m ? dB(m).toFixed(0) + ' dB' : 'zero exact') + ')'); }

console.log('== 3. Reglages');
for (const [nom, reg] of [['Reduction 3', { reduction: 3 }], ['Reduction 24', { reduction: 24 }], ['Seuil -30', { seuil: -30 }], ['Seuil 0', { seuil: 0 }], ['Large', { large: true }], ['Bas 2000', { bas: 2000 }], ['Bande 8-9 k', { bas: 8000, haut: 9000 }]]) bilan(reg, nom, true);
{ const a = bilan({ reduction: 3 }), b = bilan({ reduction: 24 }), m = def, s0 = bilan({ seuil: 0 }), s30 = bilan({ seuil: -30 });
  const ra = a.moy(a.res['S dur'], 'bande'), rm = m.moy(m.res['S dur'], 'bande'), rb = b.moy(b.res['S dur'], 'bande');
  verif(ra > -3.3 && rm < ra - 2 && rb <= rm, 'Reduction est un plafond : 3 dB -> ' + ra.toFixed(1) + ', 8 -> ' + rm.toFixed(1) + ', 24 -> ' + rb.toFixed(1) + ' (le reste vient du Seuil)');
  verif(s30.moy(s30.res['S dur'], 'bande') < s0.moy(s0.res['S dur'], 'bande') - 3, 'Seuil plus bas = plus de baisse');
  const v30 = s30.moy(s30.res['voyelle'], 'tout'); verif(Math.abs(v30) < 1, 'Seuil -30 : voyelles a moins de 1 dB (' + v30.toFixed(2) + ' dB)'); }

console.log('== 4. Delta, bruit musical, crete');
{ const r = traiter(x, FS, {}), rd = traiter(x, FS, { delta: true }); let e = 0; for (let i = 0; i < x.length; i++) e = Math.max(e, Math.abs(r.y[0][i] + rd.y[0][i] - x[i]));
  verif(dB(e) < -100, 'traite + delta = entree (' + dB(e).toFixed(0) + ' dB)');
  // ce qui est retire doit rester dans la bande : sous 2,5 kHz, presque rien (sinon bruit musical / repliement temporel)
  const d = rd.y[0], tot = dB(rms(d)), bas = bandeDb(d, 0, d.length, FS, 30, 2500);
  verif(bas - tot < -35, 'delta sous 2,5 kHz : ' + (bas - tot).toFixed(1) + ' dB sous le delta (moins de -35)');
  let px = 0, py = 0; for (let i = 0; i < x.length; i++) { px = Math.max(px, Math.abs(x[i])); py = Math.max(py, Math.abs(r.y[0][i])); }
  verif(py <= px * 1.06, 'crete de sortie ' + dB(py / px).toFixed(2) + ' dB par rapport a l\'entree');
  // clics : plus grand saut d'un echantillon a l'autre dans le delta, compare au delta lui-meme
  let sj = 0; for (let i = 1; i < d.length; i++) sj = Math.max(sj, Math.abs(d[i] - d[i - 1])); let pd = 0; for (const v of d) pd = Math.max(pd, Math.abs(v));
  console.log('   saut max du delta / crete du delta : ' + (sj / pd).toFixed(2) + ' (bruit 4,5-12 kHz : jusqu\'a ~2 attendu)'); }

console.log('== 5. Robustesse : frequences, blocs irreguliers, automation, extremes, stereo');
for (const fs of [44100, 48000, 96000, 192000]) {
  const { x: xx, zones } = phrase(fs), r = traiter(xx, fs, {}), lo = 4500, hi = Math.min(12000, 0.45 * fs);
  const z = zones.find((q) => q.type === 'S dur'), m = Math.round(0.01 * fs);
  const bd = bandeDb(r.y[0], z.a + m, z.b - m, fs, lo, hi) - bandeDb(xx, z.a + m, z.b - m, fs, lo, hi);
  const vz = zones.filter((q) => q.type === 'voyelle'); let vm = 0; for (const q of vz) vm = Math.max(vm, Math.abs(dB(rms(r.y[0], q.a + m, q.b - m)) - dB(rms(xx, q.a + m, q.b - m))));
  verif(bd < -5 && vm < 0.1, fs + ' Hz : S dur ' + bd.toFixed(1) + ' dB, voyelles ' + vm.toFixed(3) + ' dB');
}
{ const a = traiter(x, FS, {}), b = traiter(x, FS, {}, (k) => [1, 7, 64, 333, 1024, 2, 129][k % 7]); let e = 0; for (let i = 0; i < x.length; i++) e = Math.max(e, Math.abs(a.y[0][i] - b.y[0][i]));
  verif(e === 0, 'blocs irreguliers (1 a 1024) : sortie identique (ecart ' + (e ? dB(e).toFixed(0) + ' dB' : 'nul') + ')'); }
{ let s2 = 99; const r2 = () => { s2 = (s2 * 16807) % 2147483647; return s2 / 2147483647; };
  const reg = { automation: (d, i) => { if ((i >> 7) % 3 === 0) d.regler({ bas: 1000 + 15000 * r2(), haut: 1000 + 19000 * r2(), seuil: -40 + 40 * r2(), reduction: 24 * r2(), large: r2() > 0.5, on: r2() > 0.2, delta: r2() > 0.9 }); } };
  const r = traiter(x, FS, reg); let fin = true, pk = 0; for (const v of r.y[0]) { if (!Number.isFinite(v)) fin = false; pk = Math.max(pk, Math.abs(v)); }
  verif(fin && pk < 2, 'automation au hasard tous les 128 a 384 ech. : valeurs finies, crete ' + dB(pk).toFixed(1) + ' dBFS'); }
for (const [nom, reg] of [['tout au max', { bas: 20000, haut: 20000, seuil: 0, reduction: 24 }], ['bas > haut', { bas: 12000, haut: 3000 }], ['bande 1 k - nyquist', { bas: 1000, haut: 30000, seuil: -40, reduction: 24 }]]) {
  const r = traiter(x, FS, reg); let fin = true, pk = 0; for (const v of r.y[0]) { if (!Number.isFinite(v)) fin = false; pk = Math.max(pk, Math.abs(v)); }
  verif(fin && pk < 1, nom + ' : valeurs finies, crete ' + dB(pk).toFixed(1) + ' dBFS');
}
{ const big = x.map((v) => v * 1.9); const r = traiter(big, FS, {}); let fin = true; for (const v of r.y[0]) if (!Number.isFinite(v)) fin = false; verif(fin, 'entree a +5,6 dBFS : valeurs finies'); }
{ // niveau de la prise : -30 dB -> meme baisse (le module suit la voix, pas un seuil absolu)
  const bas = x.map((v) => v * 0.0316), r = traiter(bas, FS, {}), z = P.zones.find((q) => q.type === 'S dur'), m = Math.round(0.01 * FS);
  const d1 = bandeDb(r.y[0], z.a + m, z.b - m, FS, 4500, 12000) - bandeDb(bas, z.a + m, z.b - m, FS, 4500, 12000);
  verif(Math.abs(d1 - g('S dur', 'bande')) < 0.5, 'prise 30 dB plus basse : meme baisse des S (' + d1.toFixed(1) + ' dB contre ' + g('S dur', 'bande').toFixed(1) + ')'); }
{ // stereo liee : S seulement a gauche -> la droite (voyelle) suit la meme baisse dans la bande, sans bouger son corps
  const L = x, R = x.map((v) => v * 0.5); const r = traiter(null, FS, {}, null, [L, R]);
  let e = 0; for (let i = 0; i < L.length; i++) e = Math.max(e, Math.abs(r.y[1][i] - 0.5 * r.y[0][i]));
  verif(dB(e) < -100, 'stereo liee : meme baisse sur les deux canaux (ecart ' + dB(e).toFixed(0) + ' dB)'); }
{ const d = new DeEsser(FS, 2), n = 128, o1 = new Float32Array(n), o2 = new Float32Array(n), nb = Math.floor(x.length / n), t0 = process.hrtime.bigint();
  for (let k = 0; k < nb; k++) { const s = x.subarray(k * n, k * n + n); d.bloc([s, s], [o1, o2], n); }
  const t = Number(process.hrtime.bigint() - t0) / 1e9 / (nb * n / FS) * 100;
  console.log('   cout : ' + t.toFixed(1) + ' % d\'un coeur en stereo a 48 kHz (JS)'); }

if (process.argv[2] === 'rendus') {
  const O = __dirname + '/../rendus/'; fsys.mkdirSync(O, { recursive: true });
  const st = (c) => Buffer.from(D.wav(c, FS));
  fsys.writeFileSync(O + 'deesser-1-sec.wav', st([x]));
  fsys.writeFileSync(O + 'deesser-2-defaut.wav', st([traiter(x, FS, {}).y[0]]));
  fsys.writeFileSync(O + 'deesser-3-delta.wav', st([traiter(x, FS, { delta: true }).y[0]]));
  fsys.writeFileSync(O + 'deesser-4-reduction24.wav', st([traiter(x, FS, { reduction: 24 }).y[0]]));
  fsys.writeFileSync(O + 'deesser-5-large.wav', st([traiter(x, FS, { large: true }).y[0]]));
  console.log('rendus dans ' + O);
}
console.log(ok ? '\nTOUT VERT' : '\nIL Y A DES ECHECS');
process.exit(ok ? 0 : 1);
