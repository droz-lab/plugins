// Banc de l'EQ dynamique de DrozVox. node banc/eq.js
const { EqDyn, reponse, BANDE0 } = require('../drozvox-eq.js');
const voix3 = require('./voix3.js');
const dB = (v) => 20 * Math.log10(Math.max(v, 1e-20));
const rms = (x, a = 0, b = x.length) => { let s = 0; for (let i = a; i < b; i++) s += x[i] * x[i]; return Math.sqrt(s / Math.max(1, b - a)); };
const pk = (x, a = 0, b = x.length) => { let m = 0; for (let i = a; i < b; i++) m = Math.max(m, Math.abs(x[i])); return m; };
const sinus = (fs, f, amp, s) => Float32Array.from({ length: Math.round(s * fs) }, (_, i) => amp * Math.sin(2 * Math.PI * f * i / fs));
const ecart = (a, b) => { let e = 0; for (let i = 0; i < a.length; i++) e = Math.max(e, Math.abs(a[i] - b[i])); return e; };
const finies = (...xs) => xs.every((x) => x.every(Number.isFinite));
let ok = true; const verif = (c, t) => { console.log((c ? '  ok   ' : '  ECHEC ') + t); if (!c) ok = false; };
const B = (o) => Object.assign({}, BANDE0, o);
function traiter(fs, reg, L, R, blocs, auto) {
  const m = new EqDyn(fs); m.regler(reg); m.appliquer(true);
  R = R || L; const n = L.length, o0 = new Float32Array(n), o1 = new Float32Array(n); let i = 0, b = 0;
  while (i < n) { const k = Math.min(n - i, blocs ? blocs(b++) : 128); if (auto) auto(m, i); m.bloc([L.subarray(i, i + k), R.subarray(i, i + k)], [o0.subarray(i, i + k), o1.subarray(i, i + k)], k); i += k; }
  return [o0, o1, m];
}
const gainA = (fs, reg, f, amp = 0.1) => { const s = sinus(fs, f, amp, 0.6); const [y] = traiter(fs, reg, s); return dB(rms(y, fs * 0.3) / rms(s, fs * 0.3)); };
const FS = 48000;
const V = voix3(FS, { notes: [[57, 0.7, 0], [60, 0.6, 0], [62, 0.8, 0]] }).x, V2 = V.map((v, i) => 0.8 * v + 0.2 * (V[i - 9] || 0));

console.log('== transparence');
verif(ecart(traiter(FS, { bandes: [] }, V, V2)[0], V) === 0, 'aucune bande : sortie = entree, a l\'echantillon');
verif(ecart(traiter(FS, { on: false, bandes: [B({ g: 12 })] }, V, V2)[0], V) === 0, 'module eteint : sortie = entree');
verif(dB(ecart(traiter(FS, { bandes: [B({ g: 0 }), B({ type: 'plateauBas', g: 0, f: 200 }), B({ type: 'plateauHaut', g: 0, f: 8000 })] }, V, V2)[0], V)) < -100, 'cloche et plateaux a 0 dB : sortie = entree');
verif(ecart(traiter(FS, { bandes: [B({ on: false, g: 12 }), null] }, V, V2)[0], V) === 0, 'bande eteinte et case vide : sortie = entree');

console.log('== reponse : mesure = courbe de l\'ecran');
for (const fs of [44100, 48000, 96000]) {
  let pire = 0, txt = '';
  const cas = [B({ f: 1000, g: 9, q: 2 }), B({ f: 300, g: -12, q: 0.7 }), B({ type: 'plateauBas', f: 200, g: 6, q: 0.7 }), B({ type: 'plateauHaut', f: 6000, g: -8, q: 0.7 }),
    B({ type: 'coupeBas', f: 120, pente: 12, q: 0.71 }), B({ type: 'coupeBas', f: 120, pente: 24, q: 0.71 }), B({ type: 'coupeHaut', f: 9000, pente: 48, q: 0.71 }), B({ type: 'coupeBas', f: 200, pente: 24, q: 3 }), B({ type: 'coupeBande', f: 2000, q: 4 })];
  for (const b of cas) for (const f of [60, 150, 400, 1000, 2100, 5000, 12000]) {
    const mes = gainA(fs, { bandes: [b] }, f), th = dB(reponse(b, f, fs));
    if (th > -60) { const e = Math.abs(mes - th); if (e > pire) { pire = e; txt = b.type + ' ' + f + ' Hz : ' + mes.toFixed(2) + ' / ' + th.toFixed(2); } }
  }
  verif(pire < 0.1, fs + ' Hz : ecart max mesure / ecran ' + pire.toFixed(3) + ' dB (' + txt + ')');
}
{ const g = gainA(FS, { bandes: [B({ f: 1000, g: 6, q: 1 })] }, 1000), g2 = gainA(FS, { bandes: [B({ f: 1000, g: 6, q: 1 })] }, 100);
  verif(Math.abs(g - 6) < 0.05 && Math.abs(g2) < 0.3, 'cloche +6 dB a 1 kHz : ' + g.toFixed(2) + ' dB au centre, ' + g2.toFixed(2) + ' dB a 100 Hz');
  const c = gainA(FS, { bandes: [B({ type: 'coupeBas', f: 100, pente: 48 })] }, 50); verif(Math.abs(c + 48) < 3, 'coupe-bas 48 dB/oct a 100 Hz : ' + c.toFixed(1) + ' dB a 50 Hz');
}

console.log('== dynamique');
{ const reg = { bandes: [B({ f: 3000, g: 0, q: 2, dyn: true, plage: -9, seuil: -30 })] };
  const fort = gainA(FS, reg, 3000, 0.5), doux = gainA(FS, reg, 3000, 0.003);
  verif(Math.abs(fort + 9) < 0.3, 'sinus 3 kHz a -6 dBFS (24 dB au-dessus du seuil) : ' + fort.toFixed(2) + ' dB (Plage -9)');
  verif(Math.abs(doux) < 0.1, 'sinus 3 kHz a -50 dBFS (sous le seuil) : ' + doux.toFixed(2) + ' dB');
  const mi = gainA(FS, reg, 3000, dB2(-20)); verif(Math.abs(mi + 5) < 0.6, 'sinus a -20 dBFS (10 dB au-dessus, 2:1) : ' + mi.toFixed(2) + ' dB (theorie -5)');
  const hors = gainA(FS, reg, 300, 0.5); verif(Math.abs(hors) < 0.3, 'sinus fort a 300 Hz (hors bande) : la bande ne bouge pas, ' + hors.toFixed(2) + ' dB');
  const up = gainA(FS, { bandes: [B({ type: 'plateauHaut', f: 5000, g: -3, q: 0.7, dyn: true, plage: 6, seuil: -40 })] }, 10000, 0.5);
  verif(Math.abs(up - 3) < 0.4, 'plateau haut -3 dB, Plage +6 vers le haut, signal fort : ' + up.toFixed(2) + ' dB (theorie +3)');
  // attaque / retour : un S court (80 ms a 6 kHz) sur une voix
  const n = FS, x = new Float32Array(n); for (let i = 0; i < n; i++) x[i] = 0.05 * Math.sin(2 * Math.PI * 220 * i / FS) + (i > 0.4 * FS && i < 0.48 * FS ? 0.4 * Math.sin(2 * Math.PI * 6000 * i / FS) : 0);
  const [y, , m] = traiter(FS, { bandes: [B({ f: 6000, q: 1.5, dyn: true, plage: -12, seuil: -30 })] }, x);
  const avant = dB(rms(x, 0.42 * FS, 0.47 * FS)), apres = dB(rms(y, 0.42 * FS, 0.47 * FS)), corps = dB(rms(y, 0.6 * FS, 0.9 * FS)) - dB(rms(x, 0.6 * FS, 0.9 * FS));
  verif(avant - apres > 8 && Math.abs(corps) < 0.2, 'S de 80 ms : ' + (apres - avant).toFixed(1) + ' dB pendant le S, ' + corps.toFixed(2) + ' dB sur la voix apres');
  verif(m.mesures().niveau[0] < -40, 'niveau du detecteur rapporte a l\'ecran apres le S : ' + m.mesures().niveau[0].toFixed(0) + ' dB');
}
function dB2(d) { return Math.pow(10, d / 20); }

console.log('== robustesse');
{ const reg = { bandes: [B({ f: 800, g: 5 }), B({ type: 'coupeBas', f: 90, pente: 48 }), B({ type: 'plateauHaut', f: 7000, g: 3, dyn: true, plage: -6, seuil: -35 })] };
  const [y] = traiter(FS, reg, V, V2), [yb] = traiter(FS, reg, V, V2, (k) => [1, 7, 64, 333, 1024, 2, 129, 16, 17][k % 9]);
  verif(ecart(y, yb) === 0, 'blocs irreguliers : sortie identique a l\'echantillon');
  verif(dB(ecart(traiter(FS, reg, new Float32Array(FS))[0], new Float32Array(FS))) < -200, 'silence : sortie nulle');
  const bad = V.slice(); bad[1000] = NaN; bad[2000] = Infinity; const [yn, yn1] = traiter(FS, reg, bad); verif(finies(yn, yn1), 'NaN et Inf en entree : sortie finie');
  verif(finies(yn.subarray(3000)) && rms(yn, FS, 2 * FS) > 0.001, 'apres un NaN : le son revient (' + dB(rms(yn, FS, 2 * FS)).toFixed(1) + ' dBFS)');
  let s2 = 3; const r2 = () => { s2 = (s2 * 16807) % 2147483647; return s2 / 2147483647; }; const T = ['cloche', 'plateauBas', 'plateauHaut', 'coupeBas', 'coupeHaut', 'coupeBande'];
  const [ya, yb2] = traiter(FS, reg, V, V2, null, (m, i) => { if ((i >> 7) % 3) return; m.regler({ sortie: -12 + 24 * r2(), bandes: Array.from({ length: 12 }, () => (r2() < 0.2 ? null : B({ on: r2() > 0.1, type: T[Math.floor(r2() * 6)], f: 20 * Math.pow(1000, r2()), g: -30 + 60 * r2(), q: 0.1 * Math.pow(400, r2()), pente: [12, 24, 48][Math.floor(r2() * 3)], dyn: r2() > 0.5, plage: -24 + 48 * r2(), seuil: -60 * r2() }))) }); });
  verif(finies(ya, yb2) && pk(ya) < 1e4, 'automation au hasard sur 12 bandes : valeurs finies, crete ' + dB(pk(ya)).toFixed(1) + ' dBFS');
  // clic : changement de type et de pente pendant une note tenue
  const s = sinus(FS, 440, 0.3, 1);
  const [yc] = traiter(FS, { bandes: [B({ f: 1000, g: 6 })] }, s, null, null, (m, i) => { if (i === 128 * 150) m.regler({ bandes: [B({ type: 'coupeHaut', f: 3000, pente: 48 })] }); if (i === 128 * 250) m.regler({ bandes: [B({ type: 'coupeHaut', f: 3000, pente: 12 })] }); if (i === 128 * 300) m.regler({ bandes: [null] }); });
  let saut = 0; for (let i = 128 * 140; i < yc.length; i++) saut = Math.max(saut, Math.abs(yc[i] - yc[i - 1]));
  let pente = 0; for (let i = 2000; i < 128 * 150; i++) pente = Math.max(pente, Math.abs(yc[i] - yc[i - 1]));   // pente du sinus passe par la cloche
  verif(saut < pente * 1.15, 'changements de type, de pente, retrait de la bande sur une note tenue : pas de clic (saut ' + saut.toFixed(4) + ', pente du sinus ' + pente.toFixed(4) + ')');
  { const s1 = sinus(FS, 8000, 0.1, 0.6); const [y1] = traiter(FS, { bandes: [B({ f: 1000, g: 6 })] }, s1, null, null, (m, i) => { if (i === 128 * 10) m.regler({ bandes: [B({ type: 'plateauHaut', f: 4000, g: 6, q: 0.7 })] }); });
    const g1 = dB(rms(y1, FS * 0.3) / rms(s1, FS * 0.3)), th = dB(reponse(B({ type: 'plateauHaut', f: 4000, g: 6, q: 0.7 }), 8000, FS));
    verif(Math.abs(g1 - th) < 0.05, 'apres un changement de type, la bande revient avec sa nouvelle forme (' + g1.toFixed(2) + ' dB, attendu ' + th.toFixed(2) + ')');
    const [y2] = traiter(FS, { bandes: [B({ type: 'coupeBas', f: 2000, pente: 12 })] }, sinus(FS, 1000, 0.1, 0.6), null, null, (m, i) => { if (i === 128 * 10) m.regler({ bandes: [B({ type: 'coupeBas', f: 2000, pente: 48 })] }); });
    const g2 = dB(rms(y2, FS * 0.3) / (0.1 / Math.SQRT2)); verif(Math.abs(g2 - dB(reponse(B({ type: 'coupeBas', f: 2000, pente: 48 }), 1000, FS))) < 0.1, 'changement de pente 12 -> 48 dB : ' + g2.toFixed(1) + ' dB a une octave sous la coupure'); }
  const fq = sinus(FS, 1000, 0.3, 1); const [yf] = traiter(FS, { bandes: [B({ f: 200, g: 12, q: 4 })] }, fq, null, null, (m, i) => { m.regler({ bandes: [B({ f: 200 * Math.pow(25, (i / FS)), g: 12, q: 4 })] }); });
  let sf = 0; for (let i = 1; i < yf.length; i++) sf = Math.max(sf, Math.abs(yf[i] - yf[i - 1]));
  verif(sf < 2 * Math.PI * 1000 / FS * 0.3 * 4.2, 'cloche +12 dB balayee de 200 Hz a 5 kHz sur un sinus : pas de clic (saut ' + sf.toFixed(3) + ')');
}
console.log('== frequences et cout');
for (const fs of [44100, 88200, 192000]) { const g = gainA(fs, { bandes: [B({ f: 1000, g: -6, q: 1 })] }, 1000); verif(Math.abs(g + 6) < 0.05, fs + ' Hz : cloche -6 dB mesuree ' + g.toFixed(2) + ' dB'); }
{ const reg = { bandes: Array.from({ length: 8 }, (_, k) => B({ f: 80 * Math.pow(2, k), g: k % 2 ? 3 : -3, dyn: k % 2 === 0, seuil: -30, plage: -6 })) };
  const x = V.subarray(0, FS * 2); const t = process.hrtime.bigint(); traiter(FS, reg, x, x); const s = Number(process.hrtime.bigint() - t) / 1e9;
  verif(s / 2 < 0.25, '8 bandes (4 dynamiques), stereo 48 kHz : ' + (100 * s / 2).toFixed(1) + ' % d\'un coeur'); }
if (process.argv[2] === 'rendus') {
  const D = require('../droztune-dsp.js'), fsys = require('fs'), O = process.argv[3] || __dirname + '/../rendus/'; fsys.mkdirSync(O, { recursive: true });
  // voix avec des S marques (bruit filtre) pour entendre la bande dynamique travailler
  let sd = 11; const rn = () => { sd = (sd * 16807) % 2147483647; return sd / 2147483647 - 0.5; };
  const x = V.map((v, i) => { const t = i / FS, s = (t % 0.7) > 0.55 ? 0.25 : 0; return v + s * rn(); });
  const w = (nom, c) => fsys.writeFileSync(O + nom, Buffer.from(D.wav(c, FS)));
  w('eq-1-sec.wav', [x]);
  w('eq-2-statique.wav', traiter(FS, { bandes: [B({ type: 'coupeBas', f: 90, pente: 24 }), B({ f: 350, g: -4, q: 1.2 }), B({ f: 6500, g: 4, q: 1 })] }, x).slice(0, 2));
  w('eq-3-dynamique.wav', traiter(FS, { bandes: [B({ type: 'coupeBas', f: 90, pente: 24 }), B({ f: 350, g: -4, q: 1.2 }), B({ f: 6500, g: 4, q: 1, dyn: true, plage: -14, seuil: -40 })] }, x).slice(0, 2));
  console.log('rendus dans ' + O);
}
console.log(ok ? 'TOUT VERT' : 'DES ECHECS'); process.exit(ok ? 0 : 1);
