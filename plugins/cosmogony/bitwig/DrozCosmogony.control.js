// Droz Cosmogony : script de controleur Bitwig qui applique le tempo demande par Cosmogony.
// Installation : copier ce fichier dans Documents/Bitwig Studio/Controller Scripts/Droz/,
// puis Bitwig > Reglages > Controleurs > + Ajouter > Droz > Cosmogony (une seule fois).
// Cosmogony envoie en OSC sur 127.0.0.1:9102 : /cosmo/tempo f(BPM) f(rampe en mesures, 0 = d'un coup) f(noires par mesure).
loadAPI(17);

host.defineController("Droz", "Cosmogony", "1.0", "6f1b7d2c-3c1e-4b8e-9f5a-2d0c0c05a0c1", "Droz (Zomban)");
host.defineMidiPorts(0, 0);

var PORT = 9102;
var transport;
var tempoBitwig = 120;
var derniereDemande = null;     // "bpm|rampe" deja traitee
var rampe = null;               // { depart, arrivee, debutMs, dureeMs }

function init() {
    transport = host.createTransport();
    transport.tempo().value().markInterested();
    transport.tempo().value().addRawValueObserver(function (v) { tempoBitwig = v; });
    host.addDatagramPacketObserver("Droz Cosmogony", PORT, recevoir);
    host.showPopupNotification("Droz Cosmogony : tempo a l'ecoute (port " + PORT + ")");
}

// --- Lecture OSC minimale (adresse, types, flottants big-endian) ---
function octet(d, i) { return d[i] & 0xff; }

function chaine(d, i) {
    var s = "";
    while (i < d.length && octet(d, i) !== 0) { s += String.fromCharCode(octet(d, i)); i++; }
    var fin = i + 1;
    while (fin % 4 !== 0) fin++;
    return { texte: s, suite: fin };
}

function flottant(d, i) {
    var b = (octet(d, i) << 24) | (octet(d, i + 1) << 16) | (octet(d, i + 2) << 8) | octet(d, i + 3);
    var signe = (b >>> 31) ? -1 : 1;
    var exp = (b >>> 23) & 0xff;
    var man = b & 0x7fffff;
    if (exp === 0) return signe * man * Math.pow(2, -149);
    if (exp === 255) return NaN;
    return signe * (1 + man / 8388608) * Math.pow(2, exp - 127);
}

function recevoir(donnees) {
    var a = chaine(donnees, 0);
    if (a.texte !== "/cosmo/tempo") return;
    var t = chaine(donnees, a.suite);
    if (t.texte.indexOf(",ff") !== 0) return;
    var i = t.suite;
    var bpm = flottant(donnees, i);
    var mesures = flottant(donnees, i + 4);
    var noires = t.texte.length >= 4 ? flottant(donnees, i + 8) : 4;
    if (!(bpm >= 20 && bpm <= 666)) return;
    var cle = bpm.toFixed(2) + "|" + mesures.toFixed(2);
    if (cle === derniereDemande) return; // renvoi periodique : rien de neuf
    derniereDemande = cle;
    if (!(mesures > 0) || Math.abs(bpm - tempoBitwig) < 0.01) {
        rampe = null;
        regler(bpm);
        return;
    }
    // Duree de la rampe au tempo moyen : N mesures de "noires" noires
    var moyen = (bpm + tempoBitwig) / 2;
    var dureeMs = mesures * (noires > 0 ? noires : 4) * 60000 / moyen;
    rampe = { depart: tempoBitwig, arrivee: bpm, debutMs: Date.now(), dureeMs: dureeMs };
    pas();
}

function regler(bpm) {
    transport.tempo().value().setRaw(bpm);
}

function pas() {
    if (rampe === null) return;
    var x = (Date.now() - rampe.debutMs) / rampe.dureeMs;
    if (x >= 1) {
        regler(rampe.arrivee);
        rampe = null;
        return;
    }
    regler(rampe.depart + (rampe.arrivee - rampe.depart) * x);
    host.scheduleTask(pas, 50);
}

function flush() {}

function exit() {}
