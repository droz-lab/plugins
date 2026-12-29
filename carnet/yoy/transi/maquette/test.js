// node test.js [dossier] : verifie le modele et le son d'esquisse ; avec un dossier, ecrit un WAV par preset.
// PARTIE=a, b ou c : une partie seulement (elles sont independantes, a lancer ensemble pour aller plus vite).
const T = require('./transi-dsp.js'), fs = require('fs'); let ko = 0; const ok = (c, m) => { console.log((c ? 'ok   ' : 'RATE ') + m); if (!c) ko++; };
const wav = (r, f) => { const n = r.L.length, b = Buffer.alloc(44 + n * 4); b.write('RIFF', 0); b.writeUInt32LE(36 + n * 4, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(r.sr, 24); b.writeUInt32LE(r.sr * 4, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 4, 40); for (let i = 0; i < n; i++) { b.writeInt16LE(Math.round(r.L[i] * 32767), 44 + i * 4); b.writeInt16LE(Math.round(r.R[i] * 32767), 46 + i * 4); } fs.writeFileSync(f, b); };
const S = T.sonsTest(), bon = r => { let p = 0, f = true; for (let i = 0; i < r.L.length; i++) { if (!isFinite(r.L[i] + r.R[i])) f = false; p = Math.max(p, Math.abs(r.L[i]), Math.abs(r.R[i])); } return f && p > .02 && p <= .97; };
const partie = p => !process.env.PARTIE || process.env.PARTIE === p;
if (partie('a')) {
for (const n in T.PRESETS) { const st = T.PRESETS[n](), t = Date.now(), r = T.render(st, S), ms = Date.now() - t; ok(bon(r), `${n} : son fini, entendu, sous le plafond (${ms} ms pour ${T.dur(st).toFixed(1)} s)`); if (process.argv[2]) wav(r, `${process.argv[2]}/${n.normalize('NFD').replace(/[^a-zA-Z0-9]+/g, '-')}.wav`); }
const st = T.PRESETS['Whoosh sombre'](), a = T.render(st, S), b = T.render(st, S); ok(a.L.every((x, i) => x === b.L[i]), 'meme preset, meme son');
ok(Math.abs(T.tOf(st, 0) - .3125 * T.dur(st)) < 1e-9 && Math.abs(T.pOf(st, T.tOf(st, .4)) - .4) < 1e-9, 'temps et position se correspondent');
let sens = true, ordre = true, centre = true, garde = true, loin = [];
for (const n in T.PRESETS) for (const q of [.1, .5, 1]) for (let s = 1; s <= 60; s++) {
  const o = T.PRESETS[n](), r = T.randomize(o, q, s); let d = 0, k = 0;
  if (r.bars !== o.bars || r.centre !== o.centre) garde = false;
  o.lanes.concat([o.master]).forEach((L, i) => { const N = r.lanes[i] || r.master; if (N.type !== L.type || N.smp.id !== L.smp.id || N.v.out !== L.v.out || N.v.m_in !== L.v.m_in || JSON.stringify(N.fx) !== JSON.stringify(L.fx) || N.ch.fmode !== 2 || N.lfo.some((f, j) => f.on !== L.lfo[j].on) || ['wt_lvl', 'nz_lvl', 'passage'].some(c => L.v[c] === 0 && N.v[c] !== 0) || Object.keys(N.links).join() !== Object.keys(L.links).join()) garde = false; for (const c in L.v) { d += Math.abs(N.v[c] - L.v[c]); k++; } });
  const cs = o.masters.map((m, i) => [m.pts, r.masters[i].pts, 1]).concat(...o.lanes.map((L, i) => Object.keys(L.curves).map(c => [L.curves[c], r.lanes[i].curves[c], c === 'vol'])));
  cs.forEach(([x, y, v]) => { let h = 0; x.forEach((u, i) => { if (u.y > x[h].y) h = i; if (i) { if (Math.sign(+(u.y - x[i - 1].y).toFixed(6)) !== Math.sign(+(y[i].y - y[i - 1].y).toFixed(9))) sens = false; if (y[i].p < y[i - 1].p) ordre = false; } if (y[i].y < 0 || y[i].y > 1) ordre = false; if ((u.p === 0) !== (y[i].p === 0)) centre = false; }); if (v && Math.abs(x[h].y - y[h].y) > 1e-9) centre = false; });
  loin.push([q, d / k]);
}
ok(sens, 'random : chaque montee monte, chaque descente descend (900 tirages)'); ok(ordre, 'random : points en ordre et dans la plage'); ok(centre, 'random : sommet garde, points du centre au centre'); ok(garde, 'random : duree, centre, types, samples, liens, sorties, filtre Clean inchanges ; rien ne s allume ni ne s eteint');
const moy = q => { const l = loin.filter(x => x[0] === q); return l.reduce((s, x) => s + x[1], 0) / l.length; }; ok(moy(.1) < moy(.5) && moy(.5) < moy(1), `random : la jauge eloigne (${[.1, .5, 1].map(q => (moy(q) * 100).toFixed(1) + ' %').join(', ')})`);
for (let s = 1; s <= 6; s++) { const o = T.PRESETS[Object.keys(T.PRESETS)[s % 4]](); ok(bon(T.render(T.randomize(o, 1, s), S)), `random a 100 % sur ${o.name} : son fini, entendu`); }
{ const o = T.PRESETS['Départ (3 lanes)'](), L = o.lanes[1], nt = 4000; for (const c of [.2, .5, .9]) for (const tape of [false, true]) { o.centre = c; L.smp.tape = tape; L.curves.pitch = [{ p: -1, y: .4, t: 0 }, { p: 1, y: .7, t: 0 }]; L.curves.sm_scan = [{ p: -1, y: .2, t: 0 }, { p: 1, y: .8, t: 0 }]; for (const fit of [1, 2]) { L.smp.fit = fit; const g = T.ticks(o, L, nt * 2), b = T.placer(o, L, S.cymbale, g); let x = 0; for (let i = 0; i * T.K / T.SR < b.t1; i++) x += b.v(i) * T.K / T.SR; ok(Math.abs(x - 2.5) < .02 && Math.abs(b.t1 - (fit === 1 ? 8 : 8 * c)) < 1e-6, `Fit${fit === 2 ? ' 1/2' : ''} centre ${c}${tape ? ' tape' : ''} : le sample finit au bon endroit`); } } }
}
if (partie('b')) {
// cadenas : une lane verrouillee sonne exactement pareil, meme liee a une courbe maitresse
{ let v = true, bouge = false, son = true; for (const n in T.PRESETS) for (let s = 1; s <= 20; s++) for (const f of ['randomize', 'automations']) { const o = T.PRESETS[n](); o.lanes[0].lock = true; const r = T[f](o, 1, s), ms = Object.values(o.lanes[0].links).map(l => l.m); if (JSON.stringify(o.lanes[0]) !== JSON.stringify(r.lanes[0]) || ms.some(m => JSON.stringify(o.masters[m]) !== JSON.stringify(r.masters[m]))) v = false; if (JSON.stringify(o.lanes[1]) !== JSON.stringify(r.lanes[1])) bouge = true; if (s === 1 && n === 'Whoosh sombre') { const x = T.renderLane(o, o.lanes[0], S), y = T.renderLane(r, r.lanes[0], S); son = son && x.L.every((q, i) => q === y.L[i]); } } ok(v && bouge && son, 'cadenas : lane verrouillee identique au bit pres, les autres bougent'); }
// automations seules
{ const nu = (L, l) => JSON.stringify([L.v, L.fx, L.ch, L.order, L.lfo, L.smp, L.type, L.on]), hors = []; let f = true, seule = true, sens = true, borne = true, pile = true, eteint = true, tot = [];
  for (const n in T.PRESETS) for (const a of [.1, .5, 1]) for (let s = 1; s <= 40; s++) {
    const o = T.PRESETS[n](), r = T.automations(o, a, s), all = x => x.lanes.concat([x.master]); if (r.bars !== o.bars || r.centre !== o.centre) f = false;
    all(o).forEach((L, i) => { const N = all(r)[i]; if (nu(L) !== nu(N)) f = false; for (const c in L.curves) if (!N.curves[c]) f = false; for (const c in N.gen) { const q = N.curves[c], y = q.map(z => z.y); if (!T.actif(L, c)) eteint = false; if (y.some(z => !(z >= 0 && z <= 1)) || q.some((z, j) => j && z.p < q[j - 1].p)) borne = false; const m = q.filter(z => z.p === 0)[0]; if (m && ['f_lp', 'd_drv', 'pitch', 'vol', 'gr_dens'].includes(c) && Math.max(...y) > m.y + 1e-9) sens = false; if (['r_mix', 'f_hp', 'gr_size'].includes(c) && Math.min(...y) < m.y - 1e-9) sens = false; } });
    tot.push([a, r.lanes.reduce((z, L) => z + Object.keys(L.gen).length, 0)]);
    let z = r; for (let k = 0; k < 6; k++) z = T.automations(z, a, s + k * 100); if (z.lanes.some((L, i) => Object.keys(L.curves).length > Object.keys(o.lanes[i].curves).length + 5)) pile = false;
    const id = o.lanes[1].id, u = T.automations(o, a, s, [id]); if (['lanes'].some(() => o.lanes.some((L, i) => (L.id !== id) && JSON.stringify(L) !== JSON.stringify(u.lanes[i]))) || JSON.stringify(o.masters) !== JSON.stringify(u.masters) || JSON.stringify(o.master) !== JSON.stringify(u.master) || JSON.stringify(o.lanes[1]) === JSON.stringify(u.lanes[1])) seule = false;
  }
  const m = q => { const l = tot.filter(x => x[0] === q); return (l.reduce((z, x) => z + x[1], 0) / l.length).toFixed(1); };
  ok(f, 'automations : aucun potard, effet, son ni choix ne change (600 tirages)'); ok(borne, 'automations : courbes en ordre et dans la plage'); ok(sens, 'automations : elles culminent ou creusent a la bascule'); ok(eteint, 'automations : rien sur un effet ou une source eteints'); ok(pile, 'automations : les tirages repetes ne s empilent pas'); ok(seule, 'de d une lane : elle seule change'); ok(+m(.1) < +m(1), `automations : la jauge en ajoute (${m(.1)}, ${m(.5)}, ${m(1)} par preset)`);
  for (const n in T.PRESETS) ok(bon(T.render(T.automations(T.PRESETS[n](), 1, 3), S)), `automations a 100 % sur ${n} : son fini, entendu`); }
}
if (partie('c')) {
// entree du master en tete : la queue sonne apres la coupure
{ const o = T.PRESETS['Whoosh sombre'](), en = (r, a, b) => { let e = 0; for (let i = a * T.SR | 0; i < b * T.SR; i++) e += r.L[i] ** 2; return e; }; o.master.curves.m_in = [{ p: -1, y: .8, t: 0 }, { p: 0, y: .8, t: 0 }, { p: 0, y: 0, t: 0 }, { p: 1, y: 0, t: 0 }]; const sec = en(T.render(o, S), 2.6, 4); o.master.fx.reverb = true; ok(sec < 1e-9 && en(T.render(o, S), 2.6, 4) > 1e-3, 'entree du master : silence sans effet, la reverb continue avec'); }
// modules complets et unisson, pousses a fond
{ const o = T.PRESETS['Whoosh sombre']()  , L = o.lanes[1], vif = (n, f) => { const q = JSON.parse(JSON.stringify(o)); f(q.lanes[1], q); ok(bon(T.render(q, S)), n + ' : son fini, entendu'); return T.renderLane(q, q.lanes[1], S); };
  for (const u of [1, 7, 16]) vif('unisson ' + u, q => { q.ch.uni = u; q.v.wt_det = .6; });
  for (const m of [0, 1, 2]) vif('delai complet ' + T.CH.dlmode[m], q => { q.fx.delay = true; Object.assign(q.ch, { dlmode: m, dlsync: 1, dltc: m & 1 }); ['dl_fb', 'dl_age', 'dl_wid', 'dl_off', 'dl_mix'].forEach(i => q.v[i] = 1); q.curves.dl_time = [{ p: -1, y: 1, t: 0 }, { p: 1, y: .2, t: 0 }]; });
  vif('reverb complete', q => { ['r_dec', 'r_size', 'r_pre', 'r_diff', 'r_er', 'r_bass', 'r_mod', 'r_rate', 'r_wid', 'r_mix'].forEach(i => q.v[i] = 1); q.ch.rmode = 1; q.ch.rpsync = 1; });
  const e = (b, x, y) => { let z = 0; for (let i = x * T.SR | 0; i < y * T.SR; i++) z += b.L[i] ** 2; return z; }, gel = y => vif(y ? 'reverb figee' : 'reverb libre', q => { q.v.r_dec = T.norm('r_dec', .5); q.v.r_mix = 1; q.curves.vol = [{ p: -1, y: .8, t: 0 }, { p: 0, y: .8, t: 0 }, { p: 0, y: 0, t: 0 }]; q.curves.r_frz = [{ p: -1, y: 0, t: 0 }, { p: -.02, y: 0, t: 0 }, { p: -.02, y, t: 0 }, { p: 1, y, t: 0 }]; }), a = gel(1), b = gel(0);
  ok(e(a, 6, 7.5) > 1e-4 && e(b, 6, 7.5) < 1e-6 && e(a, 11, 11.5) < e(a, 7, 7.5) * 1e-3, 'Freeze tient pendant la fenetre puis lache'); ok(T.division(300, 120).n === '1/8' + 'D' || T.division(300, 120).n === '1/8' || T.division(300, 120).n === '1/4T', 'division la plus proche : 300 ms = ' + T.division(300, 120).n); }
}
console.log(ko ? ko + ' rate(s)' : 'tout passe'); process.exit(ko ? 1 : 0);
