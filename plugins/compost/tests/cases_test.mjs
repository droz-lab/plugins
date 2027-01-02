// Essai du script du device Max (m4l/cases.js), sans Live : node plugins/compost/tests/cases_test.mjs
// Le script est lu dans Compost.maxpat (tel que build.py l'a copie), avec un faux patch, un faux vst~ et un faux Set.
import { readFileSync } from "node:fs";
import vm from "node:vm";
import assert from "node:assert/strict";

const ici = new URL("../m4l/", import.meta.url);
const pat = JSON.parse(readFileSync(new URL("Compost.maxpat", ici), "utf8")).patcher;
const boites = new Map(pat.boxes.map((b) => [b.box.id, b.box]));

// 1. Cablage : chaque cable va d'une sortie a une entree qui existent ; chaque nom n'est pris qu'une fois.
for (const { patchline: l } of pat.lines) {
  const [a, ao] = l.source, [b, bi] = l.destination;
  assert.ok(boites.has(a) && ao < boites.get(a).numoutlets, `source ${a} ${ao}`);
  assert.ok(boites.has(b) && bi < boites.get(b).numinlets, `destination ${b} ${bi}`);
}
const noms = pat.boxes.map((b) => b.box.varname).filter(Boolean);
assert.equal(new Set(noms).size, noms.length);
const longs = pat.boxes.map((b) => b.box.saved_attribute_attributes?.valueof.parameter_longname).filter(Boolean);
assert.equal(new Set(longs).size, longs.length);

function device({ tempo = true, gamme = true } = {}) {
  const objets = new Map(), versPlugin = [], set = { tempo: 120, root_note: 0, scale_name: "Major", scale_mode: 0 }, ecrits = [];
  for (const n of noms) objets.set(n, { recu: {}, message(m, ...v) { this.recu[m] = v.length === 1 ? v[0] : v; }, getvalueof: () => [n === "TempoDuPreset" ? +tempo : +gamme] });
  let heure = 1000;
  const monde = {
    patcher: { getnamed: (n) => objets.get(n) ?? null },
    outlet: (_, ...a) => versPlugin.push(a),
    Date: class { getTime() { return heure; } },
    LiveAPI: class { constructor(c) { assert.equal(c, "live_set"); } get(p) { return [set[p]]; } set(p, v) { set[p] = v; ecrits.push(p); } },
  };
  vm.createContext(monde);
  vm.runInContext(boites.get("cases").code, monde);
  // Le faux plugin : ses cases, son mode, son preset.
  const p = { actif: 0, revision: 1, cases: Array(monde.NB).fill("0"), preset: "0|0|0|" };
  const derniers = new Map();
  const repondre = () => {
    while (versPlugin.length) {
      const [a, b] = versPlugin.shift();
      if (a === "get") {
        const t = b === monde.CONFIGURER ? `${p.actif}|${p.revision}` : b === monde.PRESET ? p.preset : p.cases[b - monde.CASE1];
        monde.list(b, 0, t);
      } else if (a === "open") p.ouvert = true;
      else if (b === 0 || derniers.get(a) === b) continue; // JUCE (VST3) : valeur egale a la lue, ou a la precedente
      else if (derniers.set(a, b) && a === monde.CONFIGURER) p.actif = +(b > 0.5);
      else if (a >= monde.CASE1 && a < monde.CASE1 + monde.NB && b > 0.5) { p.cases[a - monde.CASE1] = "0"; p.revision++; }
      else assert.fail(`inattendu : ${a} ${b}`);
    }
  };
  return { monde, p, set, ecrits, vu: (n) => objets.get(n).recu, tic(n = 2) { for (let i = 0; i < n; i++) { heure += 250; monde.releve(); repondre(); } }, repondre };
}

// Le script copie dans le patch est celui du depot (aux valeurs posees par build.py pres).
{
  const source = readFileSync(new URL("cases.js", ici), "utf8").split(/\r?\n/), copie = boites.get("cases").code.split("\n");
  assert.equal(copie.length, source.length);
  assert.ok(source.filter((l, i) => l !== copie[i]).length <= 3, "cases.js a change : relancer build.py");
}

// 2. Les noms que le script appelle existent tous dans le patch.
for (let k = 1; k <= 32; k++) for (const n of ["Reglage ", "nom", "retirer", "garde", "porte", "rang"]) assert.ok(noms.includes(n + k), n + k);
for (const n of ["Configurer", "TempoDuPreset", "GammeDuPreset", "cedevice"]) assert.ok(noms.includes(n), n);

// 3. Avant que le Set soit charge, rien ne part ; un Set sans case garde la largeur de depart.
{
  const d = device();
  d.tic();
  assert.deepEqual(d.vu("cedevice"), {});
  d.monde.demarrer();
  d.tic();
  assert.equal(d.vu("cedevice").setwidth, 372);
  assert.equal(d.vu("porte1").int, 0);
}

// 4. Configurer, un reglage touche, puis retire.
{
  const d = device();
  d.monde.demarrer();
  d.tic();
  d.monde.configurer(1);
  d.repondre();
  assert.ok(d.p.actif && d.p.ouvert);
  d.p.cases[2] = "40|0.2500|Densité de mélodie|Croches";
  d.p.revision++;
  d.tic();
  assert.equal(d.vu("rang3").set, 40);
  assert.equal(d.vu("porte3").int, 1);
  assert.equal(d.vu("Reglage 3").set, 25);
  assert.equal(d.vu("garde3").float, 25);
  assert.equal(d.vu("Reglage 3").hidden, 0);
  assert.equal(d.vu("retirer3").hidden, 0);
  assert.equal(d.vu("Reglage 3")._parameter_shortname, "Densité de mélodie");
  assert.equal(d.vu("nom3").set, "Densité de mélodie\nCroches");
  assert.equal(d.vu("cedevice").setwidth, 372 + 2 * 66);
  // Le titre du potard est etroit : sans la voix, dite par le texte du dessous.
  d.p.cases[3] = "41|0.5000|Batterie : swing|50 %";
  d.p.revision++;
  d.tic();
  assert.equal(d.vu("Reglage 4")._parameter_shortname, "Swing");
  assert.equal(d.vu("nom4").set, "Batterie : swing\n50 %");
  d.p.cases[3] = "0";
  d.p.revision++;
  d.tic();
  // Le potard bouge : le retour attend, puis suit le plugin.
  d.monde.bouge(3, 80);
  d.p.cases[2] = "40|0.2500|Densité de mélodie|Croches";
  d.tic();
  assert.equal(d.vu("Reglage 3").set, 25);
  d.p.cases[2] = "40|0.6000|Densité de mélodie|Noires";
  d.tic(4);
  assert.equal(d.vu("Reglage 3").set, 60);
  // Le bouton du device ferme et rouvre, autant de fois qu'on veut.
  for (const v of [0, 1, 0, 1]) { d.monde.configurer(v); d.repondre(); d.tic(); assert.equal(d.p.actif, v); }
  // Un reglage a crans : le plugin retient autre chose que le potard ; le potard reste, puis suit un vrai changement.
  d.monde.bouge(3, 30);
  d.p.cases[2] = "40|0.0000|Densité de mélodie|Blanches";
  d.tic(8);
  assert.equal(d.vu("Reglage 3").set, 60);
  d.p.cases[2] = "40|1.0000|Densité de mélodie|Croches";
  d.tic(2);
  assert.equal(d.vu("Reglage 3").set, 100);
  // « Termine » dans la fenetre : le bouton et les croix suivent.
  d.p.actif = 0;
  d.tic();
  assert.equal(d.vu("Configurer").set, 0);
  assert.equal(d.vu("retirer3").hidden, 1);
  d.monde.retirer(3);
  d.repondre();
  d.tic();
  assert.equal(d.vu("Reglage 3").hidden, 1);
  assert.equal(d.vu("porte3").int, 0);
  assert.equal(d.vu("Reglage 3")._parameter_shortname, "Reglage 3");
  assert.equal(d.vu("cedevice").setwidth, 372);
}

// 5. Preset : jamais a l'ouverture du Set, une fois par preset, selon les boutons.
{
  const d = device();
  d.p.preset = "4|174|5|Minor";
  d.monde.demarrer();
  d.tic();
  assert.deepEqual(d.ecrits, []);
  d.p.preset = "5|145|4|Phrygian";
  d.tic(6);
  assert.deepEqual(d.set, { tempo: 145, root_note: 4, scale_name: "Phrygian", scale_mode: 1 });
  assert.equal(d.ecrits.length, 4);
  d.p.preset = "6|0|7|"; // pas de tempo, gamme que Live n'a pas
  d.tic();
  assert.equal(d.ecrits.length, 4);
  d.monde.demarrer(); // Live relance live.thisdevice a l'enregistrement
  d.tic();
  assert.equal(d.ecrits.length, 4);
}
{
  const d = device({ gamme: false });
  d.monde.demarrer();
  d.tic();
  d.p.preset = "1|90|2|Dorian";
  d.tic();
  assert.deepEqual(d.ecrits, ["tempo"]);
  const e = device({ tempo: false, gamme: false });
  e.monde.demarrer();
  e.tic();
  e.p.preset = "1|90|2|Dorian";
  e.tic();
  assert.deepEqual(e.ecrits, []);
}
console.log("device Max : cablage, Configurer, retour, retrait, preset : OK,", pat.boxes.length, "objets");
