// Banc des modules Comp, Multibande et Doubleur de DrozVox. node banc/dyn.js [rendus]
const { Comp, Multibande, Doubleur, bandeGainDb, BANDE_MB } = require('../drozvox-dyn.js');
const voix3 = require('./voix3.js');
const D = require('../droztune-dsp.js');
const fsys = require('fs');

const dB = (v) => 20 * Math.log10(Math.max(v, 1e-20));
const rms = (x, a = 0, b = x.length) => { let s = 0; for (let i = a; i < b; i++) s += x[i] * x[i]; return Math.sqrt(s / Math.max(1, b - a)); };
const pk = (x, a = 0, b = x.length) => { let m = 0; for (let i = a; i < b; i++) m = Math.max(m, Math.abs(x[i])); return m; };
const sinus = (fs, f, amp, s) => Float32Array.from({ length: Math.round(s * fs) }, (_, i) => amp * Math.sin(2 * Math.PI * f * i / fs));
let seed = 5; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647 - 0.5; };
function traiter(Classe, fs, reg, L, R, blocs, auto) {
  const m = new Classe(fs); m.regler(reg); if (m.appliquer) m.appliquer(true);
  if (m.s && 'on' in m.s && 'on' in reg) m.s.on = reg.on ? 1 : 0; if ('on' in m && typeof m.on === 'number' && 'on' in reg) m.on = reg.on ? 1 : 0;
  R = R || L; const n = L.length, o0 = new Float32Array(n), o1 = new Float32Array(n); let i = 0, b = 0;
  while (i < n) { const k = Math.min(n - i, blocs ? blocs(b++) : 128); if (auto) auto(m, i); m.bloc([L.subarray(i, i + k), R.subarray(i, i + k)], [o0.subarray(i, i + k), o1.subarray(i, i + k)], k); i += k; }
  return [o0, o1, m];
}
const ecart = (a, b) => { let e = 0; for (let i = 0; i < a.length; i++) e = Math.max(e, Math.abs(a[i] - b[i])); return e; };
const finies = (...xs) => xs.every((x) => x.every(Number.isFinite));
let ok = true; const verif = (c, t) => { console.log((c ? '  ok   ' : '  ECHEC ') + t); if (!c) ok = false; };
const FS = 48000;
// voix de test : phrase chantee avec des ecarts de niveau (forte, douce, forte), et une version stereo
const V = (() => { const a = voix3(FS, { notes: [[57, 0.7, 0], [60, 0.6, 0], [62, 0.8, 0], [55, 0.9, 0]] }).x; const env = (i) => [1, 0.25, 1, 0.5][Math.min(3, Math.floor(i / FS / 0.75))]; return a.map((v, i) => v * env(i)); })();
const V2 = V.map((v, i) => 0.8 * v + 0.2 * (V[i - 7] || 0));

console.log('== COMP');
{ const E = [{ type: 'eteint' }, { type: 'eteint' }, { type: 'eteint' }];
  verif(ecart(traiter(Comp, FS, { on: false }, V, V2)[0], V) === 0, 'module eteint : sortie = entree, a l\'echantillon');
  verif(dB(ecart(traiter(Comp, FS, { etages: E }, V, V2)[0], V)) < -120, 'trois etages eteints : sortie = entree');
  verif(dB(ecart(traiter(Comp, FS, { mix: 0 }, V, V2)[0], V)) < -100, 'Mix 0 : sortie = entree');
  verif(dB(ecart(traiter(Comp, FS, { entree: 6, etages: E }, V, V2)[0], V.map((v) => v * Math.pow(10, 6 / 20)))) < -100, 'Entree +6 dB, etages eteints : la voix monte de 6 dB, rien d\'autre');
  { const s1 = sinus(FS, 1000, 0.1, 1.5), et = [{ type: 'vca', seuil: -20, ratio: 4, vitesse: 0.5 }, { type: 'eteint' }, { type: 'eteint' }];
    const gr = (e) => { const [y] = traiter(Comp, FS, { entree: e, etages: et }, s1); return dB(pk(s1, FS, 1.5 * FS)) + e - dB(pk(y, FS, 1.5 * FS)); };
    verif(gr(12) - gr(0) > 7, 'Entree +12 dB attaque plus l\'etage : reduction ' + gr(0).toFixed(1) + ' -> ' + gr(12).toFixed(1) + ' dB'); }
  verif(new Comp(FS).r.auto === false, 'gain auto eteint par defaut');
  const s = sinus(FS, 1000, 0.5, 1.5);   // -6 dBFS
  for (const [t, ratio, att] of [['vca', 4, 10.5], ['fet', 4, 10.5], ['opto', 3, 9.5]]) {
    const [y] = traiter(Comp, FS, { auto: false, etages: [{ type: t, seuil: -20, ratio, vitesse: 0.5 }, { type: 'eteint' }, { type: 'eteint' }] }, s);
    const gr = dB(pk(s, FS, FS * 1.5)) - dB(pk(y, FS, FS * 1.5));
    verif(Math.abs(gr - att) < 2, t.toUpperCase() + ' seuil -20, sinus -6 dBFS : reduction ' + gr.toFixed(1) + ' dB (theorie ' + att + ')');
  }
  // clipper : plafond tenu et repliement reduit par l'antiderivee
  const s5 = sinus(FS, 4987, 1, 1);
  const [yc] = traiter(Comp, FS, { auto: false, etages: [{ type: 'clip', seuil: -6, ratio: 0.3, vitesse: 0.5 }, { type: 'eteint' }, { type: 'eteint' }] }, s5);
  verif(pk(yc, 2000) <= 0.5 * 1.02, 'Clipper -6 dB, sinus 0 dBFS : crete ' + dB(pk(yc, 2000)).toFixed(2) + ' dBFS');
  // repliement : energie hors harmoniques de 4987 Hz (DFT sur une seconde)
  const horsHarm = (y) => { const N = 16384, o = 8000; let tot = 0, harm = 0; for (let k = 1; k < N / 2; k += 3) { let re = 0, im = 0; for (let i = 0; i < N; i += 1) { const w = 0.5 - 0.5 * Math.cos(2 * Math.PI * i / N), a = 2 * Math.PI * k * i / N; re += y[o + i] * w * Math.cos(a); im -= y[o + i] * w * Math.sin(a); }
    const p = re * re + im * im, f = k * FS / N; let h = false; for (let m = 1; m * 4987 < FS / 2; m++) if (Math.abs(f - m * 4987) < 30) h = true; tot += p; if (h) harm += p; } return dB(Math.sqrt((tot - harm) / tot)); };
  const naif = s5.map((v) => { const T = 0.5, a = 0.15, b = T - a, u = Math.abs(v); return u <= a ? v : Math.sign(v) * (a + b * Math.tanh((u - a) / b)); });
  const rA = horsHarm(yc), rN = horsHarm(naif);
  verif(rA < rN - 5, 'Clipper : repliement ' + rA.toFixed(1) + ' dB contre ' + rN.toFixed(1) + ' dB sans antiderivee');
  const [yv, , m] = traiter(Comp, FS, {}, V, V2);
  const lv = (y, a, b) => dB(rms(y, a * FS, b * FS));
  const avant = lv(V, 0.1, 0.7) - lv(V, 0.85, 1.4), apres = lv(yv, 0.1, 0.7) - lv(yv, 0.85, 1.4);
  verif(apres < avant - 2, 'reglage par defaut sur la voix (doux : ~6 dB de reduction sur les fortes) : ecart forte / douce ' + avant.toFixed(1) + ' dB -> ' + apres.toFixed(1) + ' dB');
  verif(pk(yv) < 0.7, 'reglage par defaut : crete de sortie ' + dB(pk(yv)).toFixed(1) + ' dBFS (clipper -3 dB)');
  verif(dB(ecart(traiter(Comp, FS, {}, new Float32Array(FS))[0], new Float32Array(FS))) < -200, 'silence : sortie nulle');
  const bl = traiter(Comp, FS, {}, V, V2, (k) => [1, 7, 64, 333, 1024, 2, 129][k % 7])[0]; verif(ecart(bl, yv) === 0, 'blocs irreguliers : sortie identique');
  const big = V.map((v) => v * 10); const [yb, yb1] = traiter(Comp, FS, {}, big, big); verif(finies(yb, yb1) && pk(yb) < 1.2, 'entree a +14 dBFS : valeurs finies, crete ' + dB(pk(yb)).toFixed(1) + ' dBFS');
  let s2 = 3; const r2 = () => { s2 = (s2 * 16807) % 2147483647; return s2 / 2147483647; }; const T = ['eteint', 'opto', 'vca', 'fet', 'clip'];
  const [ya, yb2] = traiter(Comp, FS, {}, V, V2, null, (m, i) => { if ((i >> 7) % 2) return; m.regler({ on: r2() > 0.1, mix: 100 * r2(), sortie: -24 + 48 * r2(), auto: r2() > 0.5, etages: [0, 1, 2].map(() => { const t = T[Math.floor(r2() * 5)]; return { type: t, seuil: -60 * r2(), ratio: t === 'clip' ? r2() : 1 + 19 * r2(), vitesse: r2() }; }) }); });
  verif(finies(ya, yb2) && pk(ya) < 30, 'automation au hasard (types, seuils, ratios...) : valeurs finies, crete ' + dB(pk(ya)).toFixed(1) + ' dBFS');
  // clics au changement de type pendant une note : pas de saut plus grand que la pente de la voix
  const saut = (y, a, b) => { let m = 0; for (let i = a + 1; i < b; i++) m = Math.max(m, Math.abs(y[i] - y[i - 1])); return m; };
  const [yt] = traiter(Comp, FS, {}, V, V2, null, (m, i) => { if (i === 128 * 150) m.regler({ etages: [{ type: 'fet' }, { type: 'opto' }, {}] }); });
  const z0 = 128 * 150; verif(saut(yt, z0, z0 + 4800) < 1.5 * saut(yv, z0 - 4800, z0 + 4800) + 1e-3, 'changement de type en pleine note : pas de clic (saut ' + saut(yt, z0, z0 + 4800).toFixed(3) + ' contre ' + saut(yv, z0 - 4800, z0 + 4800).toFixed(3) + ')');
  for (const fs of [44100, 96000, 192000]) { const v = voix3(fs, { notes: [[57, 0.7, 0], [60, 0.6, 0]] }).x; const [y0, y1] = traiter(Comp, fs, {}, v); verif(finies(y0, y1) && Math.abs(dB(rms(y0)) - dB(rms(traiter(Comp, FS, {}, voix3(FS, { notes: [[57, 0.7, 0], [60, 0.6, 0]] }).x)[0]))) < 0.5, fs + ' Hz : meme niveau de sortie qu\'a 48 kHz (a 0,5 dB)'); }
  const t0 = process.hrtime.bigint(); traiter(Comp, FS, {}, V, V2); console.log('   cout : ' + (Number(process.hrtime.bigint() - t0) / 1e9 / (V.length / FS) * 100).toFixed(1) + ' % d\'un coeur (stereo, 3 etages)');
}

console.log('== MULTIBANDE');
{ const BM = (o) => Object.assign({}, BANDE_MB, o), plat = (n) => Array.from({ length: n }, () => BM({ seuil: 0, ratio: 1, ratioHaut: 1, maxHaut: 0 }));
  verif(ecart(traiter(Multibande, FS, { on: false }, V, V2)[0], V) === 0, 'module eteint : sortie = entree');
  // sans compression : somme des bandes plate (passe-tout), quels que soient le nombre de bandes et les coupures
  const repImp = (reg) => { const imp = new Float32Array(8192); imp[0] = 1; const [y] = traiter(Multibande, FS, reg, imp); let mx = -99, mn = 99; for (let k = 2; k < 4000; k += 7) { let re = 0, im = 0; for (let i = 0; i < 8192; i++) { const a = 2 * Math.PI * k * i / 8192; re += y[i] * Math.cos(a); im -= y[i] * Math.sin(a); } const g = dB(Math.hypot(re, im)); mx = Math.max(mx, g); mn = Math.min(mn, g); } return mx - mn; };
  for (const c of [[], [800], [120, 2500], [60, 800, 6000], [90, 400, 1800, 7000]]) {
    const e = repImp({ quantite: 0, coupures: c, bandes: plat(c.length + 1) }); verif(e < 0.05, (c.length + 1) + ' bande(s), coupures ' + (c.join(' / ') || '-') + ' Hz : reponse plate a ' + e.toFixed(3) + ' dB');
  }
  verif(repImp({ quantite: 100, coupures: [120, 2500], bandes: plat(3) }) < 0.05, 'seuils a 0 dB, ratios 1:1 : plate aussi avec Quantite 100');
  // courbe statique par bande : vers le bas au-dessus du seuil, vers le haut sous le seuil haut
  const b0 = BM({ seuil: -20, ratio: 4, seuilHaut: -50, ratioHaut: 2, maxHaut: 12 });
  verif(Math.abs(bandeGainDb(-8, b0) + 9) < 0.01, 'courbe : 12 dB au-dessus du seuil a 4:1 = ' + bandeGainDb(-8, b0).toFixed(2) + ' dB (theorie -9)');
  verif(Math.abs(bandeGainDb(-60, b0) - 5) < 0.01, 'courbe : 10 dB sous le seuil haut a 2:1 = +' + bandeGainDb(-60, b0).toFixed(2) + ' dB (theorie +5)');
  verif(Math.abs(bandeGainDb(-35, b0)) < 1e-9, 'courbe : entre les deux seuils, rien (' + bandeGainDb(-35, b0).toFixed(2) + ' dB)');
  verif(bandeGainDb(-80, b0) <= 12 && bandeGainDb(-100, b0) === 0, 'courbe : remontee bornee a Max (' + bandeGainDb(-80, b0).toFixed(1) + ' dB a -80), nulle dans le silence');
  // une bande seule : sinus dans le medium, compression vers le bas puis vers le haut
  const s = sinus(FS, 1000, 0.5, 1.5), gS = (reg, x) => { const [y] = traiter(Multibande, FS, reg, x); return dB(rms(y, FS, 1.5 * FS)) - dB(rms(x, FS, 1.5 * FS)); };
  const reg3 = (o) => ({ coupures: [200, 5000], bandes: [BM({ seuil: 0, ratio: 1, ratioHaut: 1 }), BM(o), BM({ seuil: 0, ratio: 1, ratioHaut: 1 })] });
  const gd = gS(reg3({ seuil: -20, ratio: 4, ratioHaut: 1 }), s); verif(gd < -8 && gd > -13, 'medium, sinus -9 dB RMS, seuil -20, 4:1 : ' + gd.toFixed(1) + ' dB');
  const faible = sinus(FS, 1000, 0.003, 1.5), gu = gS(reg3({ seuil: 0, ratio: 1, seuilHaut: -30, ratioHaut: 3, maxHaut: 12 }), faible);
  verif(gu > 5 && gu <= 12.1, 'medium, sinus faible (-53 dB), seuil haut -30, 3:1 vers le haut : +' + gu.toFixed(1) + ' dB (borne 12)');
  const gx = gS(reg3({ seuil: -20, ratio: 8 }), sinus(FS, 60, 0.5, 1.5)); verif(Math.abs(gx) < 0.3, 'sinus grave fort : la bande medium ne le touche pas (' + gx.toFixed(2) + ' dB)');
  const gh = gS({ quantite: 0, coupures: [200, 5000], bandes: [BM(), BM({ gain: 6 }), BM()] }, s); verif(Math.abs(gh - 6) < 0.3, 'hauteur de la bande medium +6 dB : ' + gh.toFixed(2) + ' dB sur un sinus a 1 kHz');
  const so = gS({ quantite: 0, coupures: [200, 5000], bandes: [BM({ solo: true }), BM(), BM()] }, s); verif(so < -30, 'solo sur le grave : le medium se tait (' + so.toFixed(1) + ' dB)');
  const [yd] = traiter(Multibande, FS, {}, V, V2);
  const ec = (y) => dB(rms(y, 0.1 * FS, 0.7 * FS)) - dB(rms(y, 0.85 * FS, 1.4 * FS));
  verif(ec(yd) < ec(V) - 1, 'reglage par defaut : ecart forte / douce ' + ec(V).toFixed(1) + ' -> ' + ec(yd).toFixed(1) + ' dB');
  verif(dB(ecart(traiter(Multibande, FS, {}, new Float32Array(FS))[0], new Float32Array(FS))) < -200, 'silence : sortie nulle (pas de remontee du silence)');
  verif(ecart(traiter(Multibande, FS, {}, V, V2, (k) => [1, 7, 64, 333, 1024, 2, 129][k % 7])[0], yd) < 1e-6, 'blocs irreguliers : meme sortie (a 1e-6)');
  // ancien etat (0.6) : bas / haut / gains
  const vieux = new Multibande(FS); vieux.regler({ bas: 150, haut: 3000, gains: [1, 2, 3] }); verif(vieux.r.coupures.join() === '150,3000' && vieux.r.bandes.map((b) => b.gain).join() === '1,2,3', 'ancien format (bas, haut, gains) relu');
  // ajout / retrait de bandes en pleine note : pas de clic
  const t = sinus(FS, 440, 0.3, 1.2);
  const [yt] = traiter(Multibande, FS, { quantite: 0 }, t, null, null, (m, i) => { if (i === 128 * 100) m.regler({ coupures: [120, 600, 2500], bandes: plat(4) }); if (i === 128 * 250) m.regler({ coupures: [], bandes: plat(1) }); });
  let sa = 0; for (let i = 2000; i < yt.length; i++) sa = Math.max(sa, Math.abs(yt[i] - yt[i - 1])); const pente = 2 * Math.PI * 440 / FS * 0.3;
  verif(sa < pente * 1.6, 'ajout puis retrait de bandes sur une note tenue : pas de clic (saut ' + sa.toFixed(4) + ', pente ' + pente.toFixed(4) + ')');
  let s3 = 9; const r3 = () => { s3 = (s3 * 16807) % 2147483647; return s3 / 2147483647; };
  const [ya, ya1] = traiter(Multibande, FS, {}, V, V2, null, (m, i) => { if ((i >> 7) % 2) return; const n = 1 + Math.floor(r3() * 5); m.regler({ on: r3() > 0.1, quantite: 100 * r3(), entree: -24 + 48 * r3(), sortie: -24 + 48 * r3(), coupures: Array.from({ length: n - 1 }, () => 30 + 20000 * r3()), bandes: Array.from({ length: n }, () => BM({ gain: -24 + 48 * r3(), seuil: -80 * r3(), ratio: 1 + 30 * r3(), seuilHaut: -80 * r3(), ratioHaut: 1 + 10 * r3(), maxHaut: 24 * r3(), vitesse: 100 * r3(), solo: r3() > 0.9 })) }); });
  verif(finies(ya, ya1), 'automation au hasard (nombre de bandes, coupures, tout) : valeurs finies, crete ' + dB(pk(ya)).toFixed(1) + ' dBFS');
  const big = V.map((v) => v * 10); verif(finies(...traiter(Multibande, FS, { entree: 24, bandes: [0, 1, 2].map(() => BM({ ratioHaut: 10, maxHaut: 24, seuilHaut: 0 })) }, big).slice(0, 2)), 'remontee a fond, entree +24 dB sur +14 dBFS : valeurs finies');
  for (const fs of [44100, 96000]) { const e = (() => { const imp = new Float32Array(8192); imp[0] = 1; const [y] = traiter(Multibande, fs, { quantite: 0, coupures: [100, 1000, 8000], bandes: plat(4) }, imp); let mx = -99, mn = 99; for (let k = 2; k < 3000; k += 11) { let re = 0, im = 0; for (let i = 0; i < 8192; i++) { const a = 2 * Math.PI * k * i / 8192; re += y[i] * Math.cos(a); im -= y[i] * Math.sin(a); } const g = dB(Math.hypot(re, im)); mx = Math.max(mx, g); mn = Math.min(mn, g); } return mx - mn; })(); verif(e < 0.05, fs + ' Hz, 4 bandes : plate a ' + e.toFixed(3) + ' dB'); }
  const reg5 = { coupures: [100, 400, 1800, 7000], bandes: [0, 1, 2, 3, 4].map(() => BM()) };
  const t0 = process.hrtime.bigint(); traiter(Multibande, FS, reg5, V, V2); console.log('   cout : ' + (Number(process.hrtime.bigint() - t0) / 1e9 / (V.length / FS) * 100).toFixed(1) + ' % d\'un coeur (5 bandes)');
}

console.log('== DOUBLEUR');
{ verif(ecart(traiter(Doubleur, FS, { on: false }, V, V2)[0], V) === 0, 'module eteint : sortie = entree');
  const s = sinus(FS, 440, 0.3, 2);
  const [y0, y1] = traiter(Doubleur, FS, { variation: 0, largeur: 100, desaccord: 9, volume: 0 }, s, s);
  const freq = (d, a, b) => { let n = 0, f0 = -1, l = -1; for (let i = a + 1; i < b; i++) if (d[i - 1] < 0 && d[i] >= 0) { const t = i - d[i] / (d[i] - d[i - 1]); if (f0 < 0) f0 = t; l = t; n++; } return (n - 1) / ((l - f0) / FS); };
  const dl = y0.map((v, i) => v - s[i]), dr = y1.map((v, i) => v - s[i]);
  const fl = freq(dl, FS / 2, 2 * FS), fr = freq(dr, FS / 2, 2 * FS), cl = 1200 * Math.log2(fl / 440), cr = 1200 * Math.log2(fr / 440);
  verif(Math.abs(cl - 9) < 1 && Math.abs(cr + 9) < 1, 'desaccord 9 cents : gauche ' + cl.toFixed(2) + ', droite ' + cr.toFixed(2) + ' cents');
  verif(Math.abs(dB(rms(dl, FS / 2)) - dB(rms(s)) - (-3)) < 1, 'Volume 0 dB, largeur 100 : chaque copie a -3 dB dans son cote (' + (dB(rms(dl, FS / 2)) - dB(rms(s))).toFixed(1) + ' dB)');
  // clics des tetes croisees : enveloppe des copies sur un sinus tenu (une bosse = un raccord mal fait)
  const env = []; for (let i = FS / 2; i + 480 < 2 * FS; i += 480) env.push(dB(rms(dl, i, i + 480)));
  const ondul = Math.max(...env) - Math.min(...env);
  verif(ondul < 6, 'sinus tenu : niveau des copies stable a ' + ondul.toFixed(1) + ' dB pres (raccords des tetes)');
  const [m0, m1] = traiter(Doubleur, FS, { largeur: 0, variation: 0 }, V, V); verif(dB(ecart(m0, m1)) < -100, 'Largeur 0 : copies au centre, gauche = droite');
  const [d0, d1] = traiter(Doubleur, FS, {}, V, V); const sl = d0.map((v, i) => v - V[i]), sr = d1.map((v, i) => v - V[i]);
  let c = 0, a = 0, b = 0; for (let i = 0; i < V.length; i++) { c += sl[i] * sr[i]; a += sl[i] * sl[i]; b += sr[i] * sr[i]; }
  verif(c / Math.sqrt(a * b) < 0.6, 'reglage par defaut : copies gauche / droite differentes (correlation ' + (c / Math.sqrt(a * b)).toFixed(2) + ')');
  const mono = d0.map((v, i) => 0.5 * (v + d1[i])); verif(Math.abs(dB(rms(mono)) - dB(rms(V))) < 2.5, 'repli mono : niveau a ' + (dB(rms(mono)) - dB(rms(V))).toFixed(1) + ' dB de la lead seule');
  verif(ecart(traiter(Doubleur, FS, {}, V, V, (k) => [1, 7, 64, 333, 1024, 2, 129][k % 7])[0], d0) === 0, 'blocs irreguliers : sortie identique');
  verif(ecart(traiter(Doubleur, FS, {}, V, V)[0], d0) === 0, 'derive semee : deux rendus identiques');
  let s4 = 4; const r4 = () => { s4 = (s4 * 16807) % 2147483647; return s4 / 2147483647; };
  const [ya, ya1] = traiter(Doubleur, FS, {}, V, V2, null, (m, i) => { if ((i >> 7) % 2) return; m.regler({ on: r4() > 0.1, volume: -36 + 36 * r4(), largeur: 100 * r4(), ecart: 5 + 55 * r4(), desaccord: 40 * r4(), variation: 100 * r4() }); });
  verif(finies(ya, ya1) && pk(ya) < 1.5, 'automation au hasard : valeurs finies, crete ' + dB(pk(ya)).toFixed(1) + ' dBFS');
  for (const fs of [44100, 96000, 192000]) { const t = sinus(fs, 440, 0.3, 1.5); const [z0] = traiter(Doubleur, fs, { variation: 0, largeur: 100, volume: 0 }, t, t); const f = freq(z0.map((v, i) => v - t[i]), fs / 2, 1.5 * fs) * fs / FS; verif(Math.abs(1200 * Math.log2(f / 440) - 9) < 1, fs + ' Hz : desaccord ' + (1200 * Math.log2(f / 440)).toFixed(2) + ' cents'); }
  const t0 = process.hrtime.bigint(); traiter(Doubleur, FS, {}, V, V2); console.log('   cout : ' + (Number(process.hrtime.bigint() - t0) / 1e9 / (V.length / FS) * 100).toFixed(1) + ' % d\'un coeur');
}

if (process.argv[2] === 'rendus') {
  const O = process.argv[3] || __dirname + '/../rendus/'; fsys.mkdirSync(O, { recursive: true });
  const w = (nom, c) => fsys.writeFileSync(O + nom, Buffer.from(D.wav(c, FS)));
  w('dyn-1-sec.wav', [V]);
  w('dyn-2-comp-defaut.wav', traiter(Comp, FS, {}, V).slice(0, 2));
  w('dyn-3-multibande-defaut.wav', traiter(Multibande, FS, {}, V).slice(0, 2));
  w('dyn-4-multibande-haut-bas.wav', traiter(Multibande, FS, { bandes: [0, 1, 2].map(() => Object.assign({}, BANDE_MB, { seuilHaut: -35, ratioHaut: 3, maxHaut: 12, seuil: -26, ratio: 6 })) }, V).slice(0, 2));
  w('dyn-5-doubleur-defaut.wav', traiter(Doubleur, FS, {}, V).slice(0, 2));
  console.log('rendus dans ' + O);
}
console.log(ok ? '\nTOUT VERT' : '\nIL Y A DES ECHECS');
process.exit(ok ? 0 : 1);
