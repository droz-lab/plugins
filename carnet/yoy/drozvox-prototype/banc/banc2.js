// Banc elargi : plusieurs voix x reglages extremes. node banc2.js [dsp.js]
const D = require(process.argv[2] || '../droztune-dsp.js'); const voix3 = require('./voix3.js'); const fs = require('fs');
const VOIX = {
  basse:   { fs: 44100, o: { notes: [[43,.7,30],[45,.6,-35],[47,.6,25],[40,.8,-30],[38,.7,20]], formants: [[500,70],[900,90],[2400,140],[3200,200]] } },
  soprano: { fs: 48000, o: { notes: [[76,.6,-30],[79,.5,35],[81,.7,-25],[84,.6,30],[77,.8,-20]], formants: [[850,120],[1600,150],[2900,200],[3900,250]] } },
  souffle: { fs: 44100, o: { notes: [[57,.6,25],[60,.5,-30],[62,.6,35],[64,.5,-25],[57,.8,20]], jit: 0.01, souffle: 0.06 } },
  vibLarge:{ fs: 48000, o: { notes: [[62,.9,20],[65,.9,-30],[60,1.0,25]], vib: 0.7, vibF: 6.5 } },
  glisLent:{ fs: 44100, o: { notes: [[57,.8,20],[64,.9,-25],[60,.9,30],[55,1.0,-20]], gl: 0.3 } },
  staccato:{ fs: 48000, o: { notes: [[60,.18,30],[62,.18,-30],[64,.18,25],[65,.18,-35],[67,.25,20],[64,.18,-25],[60,.3,30]], silences: 0.12 } },
};
const REG = { pop: {}, robot: { vitesse: 0, vibrato: 0 }, lent400: { vitesse: 400, vibrato: 100 }, vib0: { vibrato: 0 }, form12: { formant: 12, force: 0 }, formM12: { formant: -12, force: 0 }, trP12: { transpo: 12, vitesse: 0, vibrato: 100 }, trM12: { transpo: -12, vitesse: 0, vibrato: 100 } };
const hp2 = (s) => { const o = new Float32Array(s.length); for (let i = 2; i < s.length; i++) o[i] = s[i] - 2 * s[i - 1] + s[i - 2]; return o; };
const pics = (h2) => { let n = 0; const W = 512; for (let i = W; i < h2.length - W; i += W) { const seg = Array.from(h2.subarray(i, i + W), Math.abs).sort((a, b) => a - b); const ref = seg[W >> 1] * 12 + 1e-6; for (let j = i; j < i + W; j++) if (Math.abs(h2[j]) > ref && Math.abs(h2[j]) > 4 * seg[W - 8]) n++; } return n; };
let lignes = [];
for (const [nv, v] of Object.entries(VOIX)) {
  const sr = v.fs, { x } = voix3(sr, v.o);
  const st = [x, x.map((s, i) => s * 0.7 + 0.3 * (x[i - 3] || 0))];   // stereo legerement differente
  const t0 = Date.now(); const prep = D.preparer(st, sr); const tPrep = (Date.now() - t0) / (x.length / sr);
  const hx = hp2(x), px = pics(hx);
  let det = 0; for (const f of prep.an.f0) if (f) det++;
  for (const [nr, p] of Object.entries(REG)) {
    const P = Object.assign({ tonique: 0, gamme: 'chromatique', vitesse: 40, vibrato: 70, force: 100, tolerance: 0, transpo: 0, formant: 0 }, p);
    const t1 = Date.now(); const r = D.rendre(prep, P); const tR = (Date.now() - t1) / (x.length / sr);
    const y = r.canaux[0];
    let nan = 0, crete = 0; for (const c of r.canaux) for (const s of c) { if (!Number.isFinite(s)) nan++; crete = Math.max(crete, Math.abs(s)); }
    const an = D.analyser(y, sr);
    // justesse : sortie mesuree vs sortie voulue, au coeur des notes
    let e = []; for (let k = 0; k < an.f0.length; k++) if (an.f0[k] && r.courbe.sortie[k] && prep.an.f0[k]) { const kk = [k - 12, k + 12].every(q => r.courbe.cible[q] === r.courbe.cible[k]); if (kk) e.push(Math.abs(D.midiDeHz(an.f0[k]) - r.courbe.sortie[k]) * 100); }
    e.sort((a, b) => a - b);
    const hy = hp2(y); let aigu = -99; const C = Math.round(0.025 * sr);
    for (let i = 0; i < x.length - C; i += C) { let a = 0, b = 0; for (let j = i; j < i + C; j++) { a += hx[j] * hx[j]; b += hy[j] * hy[j]; } if (a < 1e-8) continue; aigu = Math.max(aigu, 10 * Math.log10(b / a)); }
    let vol = 0; const B = Math.round(0.03 * sr); const ref = 0.5 ** 2 * 1e-3;
    for (let i = B; i < x.length - B; i += B) { let ex = 0, ey = 0; for (let j = i; j < i + B; j++) { ex += x[j] * x[j]; ey += y[j] * y[j]; } if (ex / B < ref) continue; vol = Math.max(vol, Math.abs(10 * Math.log10((ey + 1e-12) / ex))); }
    const disc = pics(hy) - px;
    lignes.push({ voix: nv, reglage: nr, nan, crete: +crete.toFixed(2), justesse_med: e.length ? +e[e.length >> 1].toFixed(1) : null, justesse_p95: e.length ? +e[Math.floor(e.length * .95)].toFixed(1) : null, aigu_dB: +aigu.toFixed(1), volume_dB: +vol.toFixed(1), discontinuites: disc, detecte: Math.round(det / prep.an.f0.length * 100), calcul_ms_par_s: Math.round(tPrep + tR) });
    if (process.env.WAV && ['pop', 'robot'].includes(nr)) { fs.mkdirSync('rendus', { recursive: true }); fs.writeFileSync('rendus/' + nv + '-' + nr + '.wav', Buffer.from(D.wav(r.canaux, sr))); }
  }
  if (process.env.WAV) fs.writeFileSync('rendus/' + nv + '-sec.wav', Buffer.from(D.wav(st, sr)));
}
console.table(lignes);
