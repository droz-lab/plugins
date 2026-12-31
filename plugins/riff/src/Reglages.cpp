#include "Reglages.h"

#include <cmath>

namespace riff
{
namespace
{
juce::String u (const char* s) { return juce::String::fromUTF8 (s); }

Def nombre (const juce::String& id, const juce::String& nom, float min, float max, float defaut, const juce::String& unite = {}, float milieu = 0)
{
    Def d;
    d.id = id;
    d.nom = nom;
    d.min = min;
    d.max = max;
    d.defaut = defaut;
    d.unite = unite;
    d.milieu = milieu;
    return d;
}
Def parmi (const juce::String& id, const juce::String& nom, std::initializer_list<const char*> choix, int defaut)
{
    Def d;
    d.id = id;
    d.nom = nom;
    for (auto* c : choix)
        d.choix.add (u (c));
    d.max = (float) d.choix.size() - 1;
    d.defaut = (float) defaut;
    return d;
}
Def entier (const juce::String& id, const juce::String& nom, int min, int max, int defaut, const juce::String& unite = {})
{
    auto d = nombre (id, nom, (float) min, (float) max, (float) defaut, unite);
    d.entier = true;
    return d;
}
Def bascule (const juce::String& id, const juce::String& nom, bool defaut)
{
    auto d = nombre (id, nom, 0, 1, defaut ? 1.0f : 0.0f);
    d.bascule = true;
    return d;
}
Def fixe (Def d) { d.memoire = false; return d; }

std::vector<Def> construire()
{
    std::vector<Def> t;
    t.reserve ((size_t) nbPar);
    for (int s = 0; s < 2; ++s)
    {
        const juce::String i = "s" + juce::String (s + 1) + "_", n = juce::String (s + 1) + " ";
        std::array<float, nbPar> v {};
        depuisSon (sons()[s == 0 ? 6 : 7].son, v, s);
        const auto d = [&v, s] (int p) { return v[(size_t) parSon (s, p)]; };
        t.push_back (bascule (i + "on", n + u ("Séquence"), true));
        t.push_back (parmi (i + "source", n + "Source", { "Analogique", "FM", "Scies", "Corde", "Lame" }, (int) d (sSource)));
        t.push_back (parmi (i + "filtre", n + "Filtre", { "Échelle", "Diode", "Cri", "Double" }, (int) d (sFiltre)));
        t.push_back (parmi (i + "sat", n + "Saturation", { "Lampe", "Bande", "Transistor", "Repli" }, (int) d (sSat)));
        t.push_back (nombre (i + "onde", n + "Onde", 0, 1, d (sOnde)));
        t.push_back (nombre (i + "sub", n + "Sub", 0, 1, d (sSub)));
        t.push_back (nombre (i + "ratio", n + "Rapport FM", 0.5f, 12, d (sRatio), "x", 3));
        t.push_back (nombre (i + "indice", n + "Mordant FM", 0, 6, d (sIndice)));
        t.push_back (nombre (i + "etouffe", n + u ("Étouffé"), 0, 0.95f, d (sEtouffe)));
        t.push_back (nombre (i + "tenue", n + "Tenue", 0.03f, 2, d (sTenue), "s", 0.4f));
        t.push_back (nombre (i + "cut", n + "Coupure", 1, 9.4f, d (sCut), "oct"));
        t.push_back (nombre (i + "res", n + u ("Résonance"), 0, 1, d (sRes)));
        t.push_back (nombre (i + "env", n + "Enveloppe", 0, 5, d (sEnv), "oct"));
        t.push_back (nombre (i + "declin", n + u ("Déclin"), 0.02f, 2, d (sDec), "s", 0.2f));
        t.push_back (nombre (i + "drive", n + "Drive", 0, 1, d (sDrive)));
        t.push_back (nombre (i + "chaleur", n + "Chaleur", 0, 1, d (sChaud)));
        t.push_back (nombre (i + "comp", n + "Compression", 0, 1, d (sComp)));
        t.push_back (nombre (i + "pompage", n + "Pompage", 0, 1, d (sPomp)));
        t.push_back (nombre (i + "makeup", n + "Make-up", 0, 1, d (sMake)));
        t.push_back (nombre (i + "largeur", n + "Largeur", 0, 1, d (sLarg)));
        t.push_back (nombre (i + "niveau", n + "Niveau", -48, 6, d (sNiveau), "dB"));
        t.push_back (entier (i + "octave", n + "Octave", -2, 2, 0));
    }
    t.push_back (fixe (parmi ("evolution", u ("Évolution"), { "Arrêtée", "Chaque mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 3)));
    t.push_back (fixe (parmi ("au_drop", "Au drop", { "Continuer", "Développer", "Revenir" }, 0)));
    t.push_back (fixe (parmi ("montee", u ("Montée"), { "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 1)));
    t.push_back (fixe (bascule ("suivre", "Suivre Cosmogony", true)));
    t.push_back (fixe (parmi ("tonalite", u ("Tonalité"), { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" }, 9)));
    t.push_back (fixe (parmi ("mode", "Mode", { "Majeur", "Mineur", "Dorien", "Phrygien", "Lydien", "Mixolydien", "Locrien", "Mineur harmonique" }, 1)));
    t.push_back (fixe (entier ("transposition", "Transposition", -12, 12, 0, "demi-tons")));
    t.push_back (nombre ("swing", "Swing", 0, 1, 0));
    t.push_back (entier ("accents", "Boucle d'accents", 0, 16, 0, "pas"));
    t.push_back (fixe (parmi ("clavier", "Clavier", { "Joue le son 1", "Joue le son 2", "Transpose le riff" }, 0)));
    t.push_back (fixe (nombre ("volume", "Volume", -48, 6, 0, "dB", -12)));
    t.push_back (nombre ("imbrication", "Imbrication", 0, 1, 0.8f));
    t.push_back (parmi ("richesse", "Richesse", { "Simple", "Avec septième", "Riche", "Très riche" }, 2));
    t.push_back (parmi ("liaisons", "Liaisons", { "Aucune", "Une seule", "Quand il y a une raison", "Partout" }, 2));
    t.push_back (parmi ("air", "Air", { "3 accords, 4 mesures", "2 accords, 4 mesures", "3 accords, 8 mesures" }, 1));
    t.push_back (parmi ("ornements", "Ornements", { "Aucun", "Peu", "Moyen", "Beaucoup" }, 2));
    t.push_back (parmi ("corps", "Corps", { "Aucun", "Ampli", "Petit haut-parleur", "Tôle", "Tube", "Cymbale" }, 0));
    t.push_back (nombre ("corps_dose", "Dose du corps", 0, 1, 0.6f));
    t.push_back (parmi ("corps_place", "Place du corps", { "Avant l'écrasement", "Après l'écrasement" }, 0));
    t.push_back (nombre ("ecrase", u ("Écrasement"), 0, 1, 0));
    t.push_back (nombre ("ecrase_sortie", u ("Make-up écrasement"), 0, 1, 0.4f));
    t.push_back (nombre ("reverb", u ("Réverb"), 0, 1, 0.12f));
    t.push_back (parmi ("lieu", "Lieu", { "Pièce", "Plaque", "Hall", "Tunnel" }, 1));
    t.push_back (nombre ("duree", u ("Durée"), 0.2f, 12, 1.6f, "s", 2));
    t.push_back (nombre ("avance", u ("Pré-délai"), 0, 120, 10, "ms", 30));
    t.push_back (nombre ("graves", "Coupe-grave", 40, 1200, 260, "Hz", 260));
    t.push_back (nombre ("aigus", "Aigus", 0, 1, 0.5f));
    t.push_back (nombre ("rev_largeur", u ("Largeur réverb"), 0, 1.5f, 1));
    jassert ((int) t.size() == nbPar);
    return t;
}
} // namespace

const std::vector<Def>& table()
{
    static const auto t = construire();
    return t;
}

juce::AudioProcessorValueTreeState::ParameterLayout disposition()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : table())
    {
        const juce::ParameterID id { d.id, 1 };
        if (d.bascule)
            l.add (std::make_unique<juce::AudioParameterBool> (id, d.nom, d.defaut > 0.5f));
        else if (! d.choix.isEmpty())
            l.add (std::make_unique<juce::AudioParameterChoice> (id, d.nom, d.choix, (int) d.defaut));
        else if (d.entier)
            l.add (std::make_unique<juce::AudioParameterInt> (id, d.nom, (int) d.min, (int) d.max, (int) d.defaut,
                                                             juce::AudioParameterIntAttributes().withLabel (d.unite)));
        else
        {
            juce::NormalisableRange<float> r (d.min, d.max);
            if (d.milieu > d.min && d.milieu < d.max)
                r.setSkewForCentre (d.milieu);
            const bool pourcent = d.part();
            const bool grand = d.max >= 100;
            l.add (std::make_unique<juce::AudioParameterFloat> (
                id, d.nom, r, d.defaut,
                juce::AudioParameterFloatAttributes()
                    .withLabel (pourcent ? juce::String ("%") : d.unite)
                    .withStringFromValueFunction ([pourcent, grand] (float v, int) {
                        return pourcent ? juce::String (juce::roundToInt (v * 100)) : grand ? juce::String (juce::roundToInt (v)) : juce::String (v, 2);
                    })
                    .withValueFromStringFunction ([pourcent] (const juce::String& s) {
                        const float v = s.replaceCharacter (',', '.').getFloatValue();
                        return pourcent ? v / 100 : v;
                    })));
        }
    }
    return l;
}

void depuisSon (const Son& s, std::array<float, nbPar>& v, int seq) noexcept
{
    const auto poser = [&v, seq] (int p, float x) { v[(size_t) parSon (seq, p)] = x; };
    poser (sSource, (float) s.source);
    poser (sFiltre, (float) s.filtre);
    poser (sSat, (float) s.sat);
    poser (sOnde, s.onde);
    poser (sSub, s.sub);
    poser (sRatio, s.ratio);
    poser (sIndice, s.indice);
    poser (sEtouffe, s.etouffe);
    poser (sTenue, s.tenue);
    poser (sCut, s.cut);
    poser (sRes, s.res);
    poser (sEnv, s.env);
    poser (sDec, s.dec);
    poser (sDrive, s.drive);
    poser (sChaud, s.chaud);
    poser (sComp, s.comp);
    poser (sPomp, s.pomp);
    poser (sMake, s.make);
    poser (sLarg, s.larg);
    poser (sNiveau, 20 * std::log10 (s.gain));
}

Son versSon (const std::array<float, nbPar>& v, int seq) noexcept
{
    const auto lire = [&v, seq] (int p) { return v[(size_t) parSon (seq, p)]; };
    Son s;
    s.source = (Source) juce::jlimit (0, (int) Source::nb - 1, juce::roundToInt (lire (sSource)));
    s.filtre = (Filtre) juce::jlimit (0, (int) Filtre::nb - 1, juce::roundToInt (lire (sFiltre)));
    s.sat = (Saturation) juce::jlimit (0, (int) Saturation::nb - 1, juce::roundToInt (lire (sSat)));
    s.onde = lire (sOnde);
    s.sub = lire (sSub);
    s.ratio = lire (sRatio);
    s.indice = lire (sIndice);
    s.etouffe = lire (sEtouffe);
    s.tenue = lire (sTenue);
    s.cut = lire (sCut);
    s.res = lire (sRes);
    s.env = lire (sEnv);
    s.dec = lire (sDec);
    s.drive = lire (sDrive);
    s.chaud = lire (sChaud);
    s.comp = lire (sComp);
    s.pomp = lire (sPomp);
    s.make = lire (sMake);
    s.larg = lire (sLarg);
    const float db = lire (sNiveau);
    s.gain = db <= -47.9f ? 0.0f : std::pow (10.0f, db / 20);
    return s;
}

ReglagesEffets versEffets (const std::array<float, nbPar>& v) noexcept
{
    const auto lire = [&v] (int p) { return v[(size_t) p]; };
    ReglagesEffets r;
    r.corps = (TypeCorps) juce::jlimit (0, (int) TypeCorps::nb - 1, juce::roundToInt (lire (fCorps)));
    r.corpsDose = lire (fCorpsDose);
    r.corpsApres = lire (fCorpsPlace) > 0.5f;
    r.ecrase = lire (fEcrase);
    r.ecraseSortie = lire (fEcraseSortie);
    r.reverb = lire (fReverb);
    r.salle = (Salle) juce::jlimit (0, (int) Salle::nb - 1, juce::roundToInt (lire (fLieu)));
    r.duree = lire (fDuree);
    r.avance = lire (fAvance);
    r.graves = lire (fGraves);
    r.aigus = lire (fAigus);
    r.largeur = lire (fLargeur);
    return r;
}
} // namespace riff
