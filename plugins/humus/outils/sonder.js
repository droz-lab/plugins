#!/usr/bin/env node
// Joue une voix d'un preset sur le banc d'essai avec des reglages d'essai, et mesure son spectre dans les bandes de mesurer_morceaux.py.
//   node outils/sonder.js <dossier avec banc.js> <essais.json> > resultats.json
// essais.json : [{"preset": "forest", "voix": "batterie", "reglages": {"p1_niveau": 0}, "secondes": 8, "cle": "kick"}]
// `reglages` : valeurs normalisees (0..1), sur le Humus de la voix. Rendu : bandes en dB (puissance moyenne), par double croche (`pas`, 16 valeurs, 0..1).
const path = require('path'), fs = require('fs');
const FS = 48000, N = 4096, LIM = [20, 60, 120, 250, 500, 2000, 6000, 16000];

function fft(re, im) {
  const n = re.length;
  for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } }
  for (let l = 2; l <= n; l <<= 1) {
    const a = -2 * Math.PI / l, wr = Math.cos(a), wi = Math.sin(a);
    for (let i = 0; i < n; i += l) { let r = 1, s = 0; for (let k = i; k < i + l / 2; k++) { const q = k + l / 2, x = re[q] * r - im[q] * s, y = re[q] * s + im[q] * r; re[q] = re[k] - x; im[q] = im[k] - y; re[k] += x; im[k] += y; const t = r * wr - s * wi; s = r * wi + s * wr; r = t; } }
  }
}
const HANN = Float64Array.from({ length: N }, (_, i) => .5 - .5 * Math.cos(2 * Math.PI * i / N));
/** La puissance moyenne d'un signal mono dans les sept bandes. */
function bandes(x) {
  const s = new Float64Array(7); let n = 0;
  for (let d = 0; d + N <= x.length; d += N / 2, n++) {
    const re = new Float64Array(N), im = new Float64Array(N);
    for (let i = 0; i < N; i++) re[i] = x[d + i] * HANN[i];
    fft(re, im);
    for (let k = 1; k < N / 2; k++) { const f = k * FS / N, b = LIM.findIndex((_, i) => f >= LIM[i] && f < LIM[i + 1]); if (b >= 0) s[b] += re[k] * re[k] + im[k] * im[k]; }
  }
  return Array.from(s, v => v / (n || 1) / (N * N * .1875 / 2));
}

class Banc {
  static async ouvrir(dossier) { const b = new Banc(); b.m = await require(path.resolve(dossier, 'banc.js'))(); b.c('banc_creer', null, FS); b.s = b.c('banc_tampon', 'number', N) / 4; b.cat = JSON.parse(b.c('banc_catalogue', 'string')); b.voix = b.cat.voix.map(v => v.id); return b; }
  c(nom, retour, ...a) { return this.m.ccall(nom, retour, a.map(x => typeof x), a); }
  taire() { this.c('banc_lecture', null, 0, 1); for (let k = 0; k < 180; k++) { this.c('banc_rendre', null, N); if (k > 24 && this.m.HEAPF32.subarray(this.s, this.s + 2 * N).every(x => Math.abs(x) < 3e-5)) break; } }
  poser(preset) {
    if (this.pose === preset) return;
    this.c('banc_solo', null, -1); this.taire();
    const i = this.cat.presets.findIndex(p => p.id === 'banque-' + preset);
    if (i < 0) throw new Error('preset inconnu : ' + preset);
    this.c('banc_preset', 'string', -1, i); this.taire(); this.pose = preset; this.tempo = this.cat.presets[i].tempo;
    this.depart = this.voix.map((_, v) => Object.fromEntries(JSON.parse(this.c('banc_reglages', 'string', v)).map(r => [r.id, r.v])));
  }
  /** Le son mono d'une voix seule. Les reglages d'essai sont remis ensuite. */
  jouer(voix, reglages = {}, secondes = 8) {
    const v = this.voix.indexOf(voix), n = Math.ceil(secondes * FS / N), x = new Float32Array(n * N);
    this.c('banc_solo', null, 1 << v);
    for (const [id, r] of Object.entries(reglages)) if (this.c('banc_regler', 'string', v, id, r) === 'null') throw new Error('reglage inconnu : ' + id);
    this.taire(); this.c('banc_lecture', null, 1, 1);
    for (let k = 0; k < n; k++) { this.c('banc_rendre', null, N); const h = this.m.HEAPF32; for (let i = 0; i < N; i++) x[k * N + i] = (h[this.s + i] + h[this.s + N + i]) / 2; }
    this.c('banc_lecture', null, 0, 1);
    for (const id of Object.keys(reglages)) this.c('banc_regler', 'string', v, id, this.depart[v][id]);
    return x;
  }
  pas(x, bas = 1, haut = 1) { // l'energie par double croche d'une mesure
    const d = 60 / this.tempo / 4 * FS, e = new Float64Array(16);
    for (let i = 0; i < x.length; i++) e[Math.floor(i / d) % 16] += x[i] * x[i];
    const m = Math.max(...e); return Array.from(e, v => Math.round(100 * v / m) / 100);
  }
}
/** L'energie par double croche dans deux bandes hautes : 2 a 6 kHz (caisse) et au-dessus de 6 kHz (charleys), 0..1. */
function pasHauts(x, tempo) {
  const n = 1024, d = 60 / tempo / 4 * FS, e = [new Float64Array(16), new Float64Array(16)], c = new Float64Array(16);
  for (let i = 0; i + n <= x.length; i += n / 2) {
    const re = new Float64Array(n), im = new Float64Array(n), k = Math.floor((i + n / 2) / d) % 16;
    for (let j = 0; j < n; j++) re[j] = x[i + j] * (.5 - .5 * Math.cos(2 * Math.PI * j / n));
    fft(re, im); c[k]++;
    for (let j = 43; j < 341; j++) e[j < 128 ? 0 : 1][k] += re[j] * re[j] + im[j] * im[j];
  }
  return e.map(v => { const l = Array.from(v, (y, i) => y / (c[i] || 1)), m = Math.max(...l) + 1e-20; return l.map(y => y / m); });
}
const db = v => Math.round(100 * Math.log10(v + 1e-14)) / 10;
module.exports = { Banc, fft, bandes, pasHauts, db, LIM, FS };

if (require.main === module) (async () => {
  const b = await Banc.ouvrir(process.argv[2]), R = [];
  for (const e of JSON.parse(fs.readFileSync(process.argv[3], 'utf8'))) {
    b.poser(e.preset); const x = b.jouer(e.voix, e.reglages, e.secondes);
    R.push({ cle: e.cle, preset: e.preset, voix: e.voix, bandes: bandes(x).map(db), pas: b.pas(x) });
  }
  process.stdout.write(JSON.stringify(R) + '\n');
})().catch(e => { console.error(e); process.exit(1); });
