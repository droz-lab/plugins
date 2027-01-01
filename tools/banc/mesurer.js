#!/usr/bin/env node
// Mesure l'equilibre des presets sur le banc d'essai : niveau percu de chaque voix et du melange, cretes, grave et brillance.
//   node tools/banc/mesurer.js <dossier avec banc.js> [--presets psytrance,tribe] [--secondes 16] [--part 0/4] > mesures.json
//   --wav <dossier> : ecrit aussi le son de chaque voix (<preset>-<voix>.wav, stereo, flottants), pour d'autres mesures
//   --gains gains.json : {"tribe": {"batterie": 3, "nappe": -2}}, en dB, apres les effets de la voix ;
//   pour essayer une correction sans toucher aux sons
// Niveau : ponderation K (ITU-R BS.1770), fenetres de 400 ms, porte absolue a -70 et relative a -10, comme un LUFS integre.
// `bas` : ce que la voix pese sous 120 Hz, en dB. Grosse caisse et basse s'y comparent mieux qu'au niveau percu
// (mono, sans porte : ne pas le soustraire de `niveau`).
// `sous` : ce que la voix pese par rapport au melange, en dB. `presence` : part du temps ou la voix est a moins de 10 dB de son niveau.
const path = require('path');
const arg = (nom, defaut) => { const i = process.argv.indexOf('--' + nom); return i < 0 ? defaut : process.argv[i + 1]; };
const creer = require(path.resolve(process.argv[2], 'banc.js'));
const N = 4096, FS = 48000, PAS = 4800, FEN = 4; // 100 ms, fenetres de 4 pas

// Deux filtres de la norme a 48 kHz, et trois bandes a un pole double pour situer le timbre.
const K = [[1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585], [1, -2, 1, -1.99004745483398, 0.99007225036621]];
function butter(type, f) {
  const w = 2 * Math.PI * f / FS, a = Math.sin(w) / Math.SQRT2, c = Math.cos(w), n = 1 + a, s = type === 'bas' ? 1 - c : 1 + c;
  return [s / 2 / n, (type === 'bas' ? s : -s) / n, s / 2 / n, -2 * c / n, (1 - a) / n];
}
const chaine = etages => { const e = etages.map(() => [0, 0]); return x => { for (let i = 0; i < etages.length; i++) { const [b0, b1, b2, a1, a2] = etages[i], z = e[i], y = b0 * x + z[0]; z[0] = b1 * x - a1 * y + z[1]; z[1] = b2 * x - a2 * y; x = y; } return x; }; };

const fs = require('fs'), dossier = arg('wav');
/** Un WAV stereo en flottants, ecrit bloc par bloc. */
class Wav {
  constructor(nom) { this.f = fs.openSync(path.join(dossier, nom + '.wav'), 'w'); this.n = 0; fs.writeSync(this.f, Buffer.alloc(44)); }
  bloc(g, d) { const b = new Float32Array(2 * g.length); for (let i = 0; i < g.length; i++) { b[2 * i] = g[i]; b[2 * i + 1] = d[i]; } this.n += fs.writeSync(this.f, Buffer.from(b.buffer)); }
  fin() {
    const e = Buffer.alloc(44);
    e.write('RIFF', 0); e.writeUInt32LE(36 + this.n, 4); e.write('WAVEfmt ', 8); e.writeUInt32LE(16, 16); e.writeUInt16LE(3, 20); e.writeUInt16LE(2, 22);
    e.writeUInt32LE(FS, 24); e.writeUInt32LE(FS * 8, 28); e.writeUInt16LE(8, 32); e.writeUInt16LE(32, 34); e.write('data', 36); e.writeUInt32LE(this.n, 40);
    fs.writeSync(this.f, e, 0, 44, 0); fs.closeSync(this.f);
  }
}

class Mesure {
  constructor() { this.k = [chaine(K), chaine(K)]; this.grave = chaine([butter('bas', 120)]); this.aigu = chaine([butter('haut', 4000)]); this.pas = []; this.somme = 0; this.n = 0; this.crete = 0; this.eg = this.ea = this.et = this.nb = 0; }
  bloc(g, d) {
    for (let i = 0; i < g.length; i++) {
      const l = g[i], r = d[i], kl = this.k[0](l), kr = this.k[1](r), m = (l + r) / 2, bas = this.grave(m), haut = this.aigu(m);
      this.somme += kl * kl + kr * kr; this.crete = Math.max(this.crete, Math.abs(l), Math.abs(r));
      this.eg += bas * bas; this.ea += haut * haut; this.et += m * m; this.nb++;
      if (++this.n === PAS) { this.pas.push(this.somme / PAS); this.somme = this.n = 0; }
    }
  }
  bilan() {
    const lk = e => -0.691 + 10 * Math.log10(e + 1e-12), f = [];
    for (let i = 0; i + FEN <= this.pas.length; i++) f.push((this.pas[i] + this.pas[i + 1] + this.pas[i + 2] + this.pas[i + 3]) / FEN);
    const moy = l => l.reduce((a, b) => a + b, 0) / l.length, dites = f.filter(e => lk(e) > -70);
    if (!dites.length) return null;
    const porte = lk(moy(dites)) - 10, fortes = dites.filter(e => lk(e) > porte), r = x => Math.round(x * 10) / 10;
    return { niveau: r(lk(moy(fortes))), crete: r(20 * Math.log10(this.crete)), bas: r(10 * Math.log10(this.eg / (this.nb || 1) + 1e-12)), grave: r(10 * Math.log10(this.eg / this.et)), aigu: r(10 * Math.log10(this.ea / this.et)), presence: Math.round(100 * fortes.length / f.length) };
  }
}

(async () => {
  const m = await creer(), c = (n, r, ...a) => m.ccall(n, r, a.map(() => 'number'), a);
  c('banc_creer', null, FS);
  const s = c('banc_tampon', 'number', N) / 4, p = c('banc_pistes', 'number') / 4, cat = JSON.parse(c('banc_catalogue', 'string'));
  const voulus = arg('presets', ''), [part, parts] = arg('part', '0/1').split('/').map(Number), blocs = Math.ceil(arg('secondes', 16) * FS / N), sorties = [];
  const gains = arg('gains') ? JSON.parse(require('fs').readFileSync(arg('gains'), 'utf8')) : {};
  const ids = cat.presets.map(p => p.id.replace('banque-', '')), voix = cat.voix.map(v => v.id);
  for (const id of [...(voulus ? voulus.split(',') : []), ...Object.keys(gains)]) if (!ids.includes(id)) throw new Error(`preset inconnu : ${id}`);
  for (const v of Object.values(gains).flatMap(g => Object.keys(g))) if (!voix.includes(v)) throw new Error(`voix inconnue : ${v}`);
  for (const [i, pr] of cat.presets.entries()) {
    const id = pr.id.replace('banque-', '');
    if (voulus ? !voulus.split(',').includes(id) : i % parts !== part) continue;
    const erreur = c('banc_preset', 'string', -1, i);
    if (erreur) throw new Error(`${id} : ${erreur}`);
    for (let k = 0; k < 180; k++) { // les queues du preset d'avant (reverbe) s'eteignent : 2 s au moins, 15 s au plus
      c('banc_rendre', null, N);
      const h = m.HEAPF32;
      if (k > 24 && h.subarray(s, s + 2 * N).every(x => Math.abs(x) < 3e-5)) break;
    }
    cat.voix.forEach((v, j) => c('banc_gain', null, j, 10 ** (((gains[id] || {})[v.id] || 0) / 20)));
    c('banc_lecture', null, 1, 1);
    const melange = new Mesure(), voix = cat.voix.map(() => new Mesure()), wav = dossier ? cat.voix.map(v => new Wav(`${id}-${v.id}`)) : [];
    for (let k = 0; k < blocs; k++) {
      c('banc_rendre', null, N);
      const h = m.HEAPF32;
      melange.bloc(h.subarray(s, s + N), h.subarray(s + N, s + 2 * N));
      voix.forEach((v, j) => { const o = p + 2 * j * N; v.bloc(h.subarray(o, o + N), h.subarray(o + N, o + 2 * N)); if (wav[j]) wav[j].bloc(h.subarray(o, o + N), h.subarray(o + N, o + 2 * N)); });
    }
    wav.forEach(w => w.fin());
    const etat = JSON.parse(c('banc_etat', 'string')), total = melange.bilan();
    c('banc_lecture', null, 0, 1);
    sorties.push({ id, nom: pr.nom, tempo: pr.tempo, melange: total, voix: Object.fromEntries(cat.voix.map((v, j) => {
      const b = etat.voix[j].muet ? null : voix[j].bilan();
      return [v.id, b && { ...b, sous: Math.round((b.niveau - total.niveau) * 10) / 10, son: etat.voix[j].son }];
    })) });
  }
  process.stdout.write(JSON.stringify(sorties, null, 1) + '\n');
})().catch(e => { console.error(e.message); process.exit(1); });
