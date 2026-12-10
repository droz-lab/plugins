// Banc des harmonies : justesse de chaque voix vs intervalle voulu, aigu, volume, discontinuites
const D = require(process.argv[2] || '../droztune-dsp.js'); const voix3 = require('./voix3.js'); const fs = require('fs');
const VOIX = {
  basse:   { fs: 44100, o: { notes: [[43,.7,30],[45,.6,-35],[47,.6,25],[40,.8,-30],[38,.7,20]], formants: [[500,70],[900,90],[2400,140],[3200,200]] }, ton: { tonique: 7, gamme: 'majeur' } },
  soprano: { fs: 48000, o: { notes: [[76,.6,-30],[79,.5,35],[81,.7,-25],[84,.6,30],[77,.8,-20]], formants: [[850,120],[1600,150],[2900,200],[3900,250]] }, ton: { tonique: 0, gamme: 'majeur' } },
  souffle: { fs: 44100, o: { notes: [[57,.6,25],[60,.5,-30],[62,.6,35],[64,.5,-25],[57,.8,20]], jit: 0.01, souffle: 0.06 }, ton: { tonique: 9, gamme: 'mineur' } },
  vibLarge:{ fs: 48000, o: { notes: [[62,.9,20],[65,.9,-30],[60,1.0,25]], vib: 0.7, vibF: 6.5 }, ton: { tonique: 2, gamme: 'mineur' } },
  staccato:{ fs: 48000, o: { notes: [[60,.18,30],[62,.18,-30],[64,.18,25],[65,.18,-35],[67,.25,20],[64,.18,-25],[60,.3,30]], silences: 0.12 }, ton: { tonique: 0, gamme: 'majeur' } },
};
const HARM = { tierce: { degre: 2 }, quinte: { degre: 4 }, octaveDessous: { degre: -7 }, sixteDessous: { degre: -5 }, unissonHumain: { degre: 0, humain: 100 }, tierceForm3: { degre: 2, formant: 3 }, quinteFormM3: { degre: 4, formant: -3 } };
const hp2 = (s) => { const o = new Float32Array(s.length); for (let i = 2; i < s.length; i++) o[i] = s[i] - 2 * s[i - 1] + s[i - 2]; return o; };
const pics = (h2) => { let n = 0; const W = 512; for (let i = W; i < h2.length - W; i += W) { const seg = Array.from(h2.subarray(i, i + W), Math.abs).sort((a, b) => a - b); const ref = seg[W >> 1] * 12 + 1e-6; for (let j = i; j < i + W; j++) if (Math.abs(h2[j]) > ref && Math.abs(h2[j]) > 4 * seg[W - 8]) n++; } return n; };
const lignes = [];
for (const [nv, v] of Object.entries(VOIX)) {
  const sr = v.fs, { x } = voix3(sr, v.o); const prep = D.preparer([x], sr);
  const base = Object.assign({ vitesse: 40, vibrato: 70, force: 100, tolerance: 0, transpo: 0, formant: 0 }, v.ton);
  const hs = Object.entries(HARM);
  const r = D.rendre(prep, Object.assign({}, base, { harmonies: hs.map(([, h]) => Object.assign({ on: true }, h)) }));
  const main = r.canaux[0], hm = hp2(main), pm = pics(hm), dans = D.masqueHarmonie(base);
  hs.forEach(([nh, h], i) => {
    const y = r.harmonies[i]; let nan = 0; for (const s of y) if (!Number.isFinite(s)) nan++;
    const an = D.analyser(y, sr, { fmax: 2400, fmin: 40 }), e = [];
    for (let k = 12; k < an.f0.length - 12; k++) { if (!an.f0[k] || !r.courbe.sortie[k] || r.courbe.cible[k - 12] !== r.courbe.cible[k + 12]) continue;
      const note = r.courbe.cible[k], voulu = r.courbe.sortie[k] + D.noteHarmonie(note, h.degre, dans) - note; let m = D.midiDeHz(an.f0[k]);
      e.push(Math.abs(m - voulu) * 100); }
    e.sort((a, b) => a - b);
    const hy = hp2(y); let aigu = -99; const C = Math.round(0.025 * sr);
    for (let i0 = 0; i0 < x.length - C; i0 += C) { let a = 0, b = 0; for (let j = i0; j < i0 + C; j++) { a += hm[j] * hm[j]; b += hy[j] * hy[j]; } if (a < 1e-8) continue; aigu = Math.max(aigu, 10 * Math.log10(b / a)); }
    let vol = 0; const B = Math.round(0.03 * sr);
    for (let i0 = B; i0 < x.length - B; i0 += B) { let ex = 0, ey = 0; for (let j = i0; j < i0 + B; j++) { ex += x[j] * x[j]; ey += y[j] * y[j]; } if (ex / B < 2.5e-4) continue; vol = Math.max(vol, Math.abs(10 * Math.log10((ey + 1e-12) / ex))); }
    lignes.push({ voix: nv, harmonie: nh, nan, justesse_med: e.length ? +e[e.length >> 1].toFixed(1) : null, p95: e.length ? +e[Math.floor(e.length * .95)].toFixed(1) : null, mesures: e.length, aigu_vs_principale: +aigu.toFixed(1), volume_dB: +vol.toFixed(1), discontinuites: pics(hy) - pm });
    if (process.env.WAV) { fs.mkdirSync('rendus', { recursive: true }); fs.writeFileSync('rendus/h-' + nv + '-' + nh + '.wav', Buffer.from(D.wav([main.map((s, j) => 0.6 * s + 0.4 * y[j])], sr))); }
  });
}
console.table(lignes);
