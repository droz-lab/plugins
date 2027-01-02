// Compost.amxd, objet v8.codebox « cases » (build.py copie ce fichier dans le device).
// Deux choses, demandees par Fx le 02/01/2027 :
//  1. « Configurer » : ouvre la fenetre de Compost ; chaque reglage qu'on y touche prend un des 32 potards « Reglage n » du
//     device, donc se mappe et s'automatise dans Live. Le plugin tient la table (src/CasesLive.h), ce script la montre.
//  2. Un preset pose dans la fenetre regle le tempo et la gamme du Set (boutons « Tempo » et « Gamme »).
// Le trajet potard vers plugin reste en objets Max (pas ici) : ce script tourne sur le fil lent, l'automation n'y passe pas.
inlets = 1;
outlets = 1; // vers vst~

var NB = 32;
var CONFIGURER = 0, CASE1 = 0, PRESET = 0; // rangs vst~, poses par build.py
var LARGEUR = 0, PAS = 0;                  // largeur du device sans case, et d'une colonne
var TENUE = 600;                           // ms : apres un geste sur un potard, le retour du plugin attend

var pret = false, actif = false, revision = -1, tour = 0;
var compteurPreset = -1;
var largeurVue = -1;
var cases = [];
for (var k = 0; k < NB; k++) cases.push({ rang: -1, nom: "Reglage " + (k + 1), texte: null, valeur: -1000, rendu: -1000, geste: -100000 });
var bascule = 0;

var patch = this.patcher;
function dire(nom) {
    var o = patch.getnamed(nom);
    if (o) o.message.apply(o, Array.prototype.slice.call(arguments, 1));
}
// Un ordre au plugin. JUCE ignore une valeur egale a celle qu'il lit (0) ou a la precedente : jamais 0, et on alterne.
function ordre(rang, oui) {
    bascule = 1 - bascule;
    outlet(0, rang, (oui ? 0.8 : 0.2) + 0.1 * bascule);
}
function maintenant() { return new Date().getTime(); }

// Le Set est charge (live.thisdevice, puis une attente : vst~ a repris son etat).
function demarrer() {
    revision = -1;
    compteurPreset = -1; // le preset deja pose n'est pas rejoue a l'ouverture du Set
    largeurVue = -1;
    for (var k = 0; k < NB; k++) {
        cases[k].rang = -1; // inconnu : la premiere reponse pose tout
        cases[k].texte = null;
    }
    pret = true;
}

// Toutes les 250 ms. Les cases vides ne sont relues que si la table a change.
function releve() {
    if (!pret) return;
    tour++;
    outlet(0, "get", CONFIGURER);
    outlet(0, "get", PRESET);
    if (tour % 2 === 0)
        for (var k = 0; k < NB; k++)
            if (cases[k].rang > 0) outlet(0, "get", CASE1 + k);
}

// Reponse de vst~ a « get n » : n, valeur, texte.
function list() {
    if (!pret) return;
    var a = Array.prototype.slice.call(arguments);
    if (a.length < 3) return;
    var n = a[0], t = a.slice(2).join(" ").split("|");
    if (n === CONFIGURER) {
        if (t.length < 2) return;
        var oui = t[0] === "1";
        if (oui !== actif) {
            actif = oui; // « Termine » ou la fenetre fermee : le bouton suit
            dire("Configurer", "set", actif ? 1 : 0);
            for (var j = 0; j < NB; j++) montrer(j);
        }
        if (t[1] !== String(revision)) {
            revision = t[1];
            for (var k = 0; k < NB; k++) outlet(0, "get", CASE1 + k);
        }
    } else if (n === PRESET) {
        if (t.length >= 4) preset(t);
    } else if (n >= CASE1 && n < CASE1 + NB) {
        uneCase(n - CASE1, t);
    }
}

function uneCase(k, t) {
    var c = cases[k], rang = parseInt(t[0], 10) || 0;
    if (rang <= 0 || t.length < 4) rang = 0;
    if (rang !== c.rang) {
        c.rang = rang;
        c.valeur = c.rendu = -1000;
        c.geste = -100000;
        dire("porte" + (k + 1), "int", 0); // rien ne part pendant le changement
        dire("rang" + (k + 1), "set", rang);
        // Le titre du potard est etroit : « Batterie : swing » s'y coupait en « Batterie... » (vu dans Live, 02/01/2027). Le nom
        // complet reste dessous.
        var nom = rang > 0 ? t[2].split(" : ").pop() : "Reglage " + (k + 1);
        nom = nom.charAt(0).toUpperCase() + nom.slice(1);
        if (nom !== c.nom) {
            c.nom = nom;
            dire("Reglage " + (k + 1), "_parameter_shortname", nom);
        }
        if (rang === 0) c.texte = null;
        montrer(k);
        elargir();
    }
    if (rang === 0) return;
    var v = parseFloat(t[1]) * 100, texte = t[2] + "\n" + t.slice(3).join("|");
    // Apres un geste ou une automation, ce que le plugin a retenu (un menu a ses crans) n'est pas repris : le potard reste ou
    // on l'a mis. Il ne suit que ce qui change ensuite dans le plugin.
    var tenu = maintenant() - c.geste <= TENUE, change = isFinite(v) && Math.abs(v - c.rendu) > 0.4;
    if (isFinite(v) && (tenu || change)) c.rendu = v;
    if (!tenu && change && Math.abs(v - c.valeur) > 0.4) {
        c.valeur = v;
        dire("garde" + (k + 1), "float", v); // ce « set » ne repart pas vers le plugin
        dire("Reglage " + (k + 1), "set", v);
    }
    dire("porte" + (k + 1), "int", 1);
    if (texte !== c.texte) {
        c.texte = texte;
        dire("nom" + (k + 1), "set", texte);
    }
}

// Un potard bouge (geste, controleur, automation) : k, valeur.
function bouge(k, v) {
    var c = cases[k - 1];
    if (!c) return;
    c.geste = maintenant();
    c.valeur = v;
}

function configurer(v) {
    actif = !!v;
    ordre(CONFIGURER, actif);
    if (actif) outlet(0, "open");
    for (var k = 0; k < NB; k++) montrer(k);
}

function retirer(k) {
    if (cases[k - 1] && cases[k - 1].rang > 0) ordre(CASE1 + k - 1, true);
}

// Un potard pris se voit, les autres sont caches ; sa croix, seulement pendant Configurer.
function montrer(k) {
    var la = cases[k].rang > 0;
    dire("Reglage " + (k + 1), "hidden", la ? 0 : 1);
    dire("nom" + (k + 1), "hidden", la ? 0 : 1);
    dire("retirer" + (k + 1), "hidden", la && actif ? 0 : 1);
}

// Le device s'elargit avec les cases prises (deux par colonne). Live n'enregistre pas cette largeur : reposee au chargement.
function elargir() {
    var derniere = -1;
    for (var k = 0; k < NB; k++)
        if (cases[k].rang > 0) derniere = k;
    var l = LARGEUR + (Math.floor(derniere / 2) + 1) * PAS;
    if (l !== largeurVue) {
        largeurVue = l;
        dire("cedevice", "setwidth", l);
    }
}

function allume(nom) {
    var o = patch.getnamed(nom);
    if (!o) return false;
    var v = o.getvalueof();
    return Number(Array.isArray(v) ? v[0] : v) > 0;
}

// Un preset vient d'etre pose dans la fenetre (le compteur a change ; le premier releve ne fait que le noter).
function preset(t) {
    var n = parseInt(t[0], 10);
    if (!isFinite(n) || n === compteurPreset) return;
    var premier = compteurPreset < 0;
    compteurPreset = n;
    if (premier) return;
    var tempo = parseFloat(t[1]), tonique = parseInt(t[2], 10), gamme = t[3];
    var veutTempo = allume("TempoDuPreset") && tempo >= 20 && tempo <= 999;
    var veutGamme = allume("GammeDuPreset") && tonique >= 0 && tonique <= 11;
    if (!veutTempo && !veutGamme) return;
    var set = new LiveAPI("live_set");
    if (veutTempo && Math.abs(Number(set.get("tempo")) - tempo) > 0.001) set.set("tempo", tempo);
    if (veutGamme && gamme) { // vide : Live n'a pas cette gamme, il garde la sienne
        set.set("root_note", tonique);
        set.set("scale_name", gamme);
        set.set("scale_mode", 1);
    }
}
