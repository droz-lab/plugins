#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// v1 : une courbe, "vitesse". v2 : une courbe, "longueur". v3 : 8 onglets.
// v4 (0.5.0) : chaine hebergee, cibles Map, nombre de courbes ouvertes, sortie CC par courbe.
constexpr int stateVersion = 7; // v7 (0.19) : courbes relatives au potard (oN_potard, oN_moins, oN_plus, oN_amount)

// Le CC est reevalue tous les 32 echantillons (< 1 ms) et envoye seulement s'il change.
constexpr int pasEnvoi = 32;

uint32_t melanger (uint32_t a, uint64_t b) noexcept
{
    uint64_t x = (static_cast<uint64_t> (a) << 32) ^ (b * 0x9E3779B97F4A7C15ULL);
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return static_cast<uint32_t> (x);
}

juce::String courbeVersTexte (const courbes::Courbe& c)
{
    juce::StringArray morceaux;
    for (int i = 0; i < c.taille(); ++i)
    {
        const auto& p = c.point (i);
        morceaux.add (juce::String (p.x, 5) + " " + juce::String (p.y, 5) + " " + juce::String (p.tension, 4) + " "
                      + juce::String (static_cast<int> (p.type)));
    }
    return morceaux.joinIntoString (";");
}

bool texteVersCourbe (const juce::String& texte, courbes::Courbe& c)
{
    c.vider();
    for (const auto& morceau : juce::StringArray::fromTokens (texte, ";", ""))
    {
        const auto v = juce::StringArray::fromTokens (morceau, " ", "");
        if (v.size() < 4)
            continue;
        c.ajouter (v[0].getFloatValue(), v[1].getFloatValue(), v[2].getFloatValue(),
                   static_cast<courbes::Segment> (juce::jlimit (0, 2, v[3].getIntValue())));
    }
    c.trier();
    return c.taille() >= 2;
}

juce::String reglageVersTexte (const courbes::Reglage& r)
{
    return juce::String (r.v[0], 4) + " " + juce::String (r.v[1], 4) + " " + juce::String (r.v[2], 4) + " " + juce::String (r.v[3], 4);
}

courbes::Reglage texteVersReglage (const juce::String& t, uint32_t graine)
{
    courbes::Reglage r;
    r.graine = graine;
    const auto v = juce::StringArray::fromTokens (t, " ", "");
    for (int i = 0; i < courbes::nombreReglages; ++i)
    {
        const float x = i < v.size() ? v[i].getFloatValue() : 0.5f;
        r.v[static_cast<size_t> (i)] = std::isfinite (x) ? juce::jlimit (0.0f, 1.0f, x) : 0.5f;
    }
    return r;
}

float defautEvo (int champ)
{
    switch (champ)
    {
        case evo::garder: return 50.0f;
        case evo::revenir: return 5.0f;
        case evo::varier: return 45.0f;
        case evo::changer: return 0.0f; // v0.5 : on reste dans la famille, on en change a la main
        case evo::intensite: return 25.0f; // generations proches : un mouvement plus continu
        case evo::cycles: return 1.0f;
        default: return 50.0f;
    }
}
} // namespace

//==============================================================================
const char* PluginProcessor::nomParametreOnglet (int champ)
{
    static const char* noms[nombreChamps] = { "mute", "solo", "longueur", "ternaire", "grille", "grille_ternaire", "phase", "cc", "canal",
                                              "moins", "plus", "lissage", "swing", "depart", "evolution", "lie", "coherence", "fondu", "verrou", "sortie_cc",
                                              "role", "reference", "couplage", "grain", "tilt", "zone", "potard", "amount", "vers", "vers_reglage" };
    return noms[juce::jlimit (0, nombreChamps - 1, champ)];
}

juce::String PluginProcessor::id (int onglet, const char* base)
{
    return "o" + juce::String (onglet + 1) + "_" + base;
}

juce::RangedAudioParameter* PluginProcessor::param (int onglet, const char* base) const
{
    return apvts.getParameter (id (onglet, base));
}

float PluginProcessor::valeur (int onglet, const char* base) const
{
    if (auto* v = apvts.getRawParameterValue (id (onglet, base)))
        return v->load();
    return 0.0f;
}

juce::String PluginProcessor::idEvoCommun (int champ)
{
    switch (champ)
    {
        case evo::garder: return "p_garder";
        case evo::revenir: return "p_revenir";
        case evo::varier: return "p_varier";
        case evo::changer: return "p_changer";
        case evo::intensite: return "intensite";
        case evo::cycles: return "evol_cycles";
        default: return "poids_" + juce::String (champ - evo::poids0);
    }
}

const std::vector<Duree>& PluginProcessor::longueurs()
{
    static const std::vector<Duree> liste = {
        { "1/32", 0.125, 0, false },          { "1/16 T", 1.0 / 6.0, 0, true },     { "1/16", 0.25, 0, false },
        { "1/8 T", 1.0 / 3.0, 0, true },      { "1/8", 0.5, 0, false },             { "1/4 T", 2.0 / 3.0, 0, true },
        { "1/4", 1.0, 0, false },             { "1/2 T", 4.0 / 3.0, 0, true },      { "1/2", 2.0, 0, false },
        { "1 mesure T", 0, 2.0 / 3.0, true }, { "1 mesure", 0, 1, false },          { "2 mesures T", 0, 4.0 / 3.0, true },
        { "2 mesures", 0, 2, false },         { "4 mesures", 0, 4, false },         { "8 mesures", 0, 8, false },
        { "16 mesures", 0, 16, false },       { "32 mesures", 0, 32, false },
    };
    return liste;
}

const std::vector<std::pair<const char*, double>>& PluginProcessor::mesuresEvolution()
{
    static const std::vector<std::pair<const char*, double>> liste = {
        { "1/4 mesure", 0.25 }, { "1/2 mesure", 0.5 }, { "1 mesure", 1.0 },   { "2 mesures", 2.0 },   { "3 mesures", 3.0 },
        { "4 mesures", 4.0 },   { "6 mesures", 6.0 },  { "8 mesures", 8.0 },  { "12 mesures", 12.0 }, { "16 mesures", 16.0 },
        { "32 mesures", 32.0 },
    };
    return liste;
}

const std::vector<Duree>& PluginProcessor::grilles()
{
    static const std::vector<Duree> liste = {
        { "1/4", 1.0, 0, false }, { "1/8", 0.5, 0, false }, { "1/16", 0.25, 0, false }, { "1/32", 0.125, 0, false },
    };
    return liste;
}

int PluginProcessor::longueurJouee (int index, bool ternaireAutorise)
{
    const auto& l = longueurs();
    index = juce::jlimit (0, static_cast<int> (l.size()) - 1, index);
    if (! ternaireAutorise && l[static_cast<size_t> (index)].ternaire)
        ++index; // la valeur binaire juste au-dessus
    return juce::jlimit (0, static_cast<int> (l.size()) - 1, index);
}

double PluginProcessor::enNoires (const Duree& d, double npm)
{
    return d.mesures > 0.0 ? d.mesures * npm : d.noires;
}

double PluginProcessor::cycleNoires (int t, double npm) const
{
    const int index = longueurJouee (juce::roundToInt (lire (t, longueur)), lire (t, ternaire) > 0.5f);
    return juce::jmax (1.0e-3, enNoires (longueurs()[static_cast<size_t> (index)], npm));
}

double PluginProcessor::caseNoires (int t) const
{
    const auto& gl = grilles();
    const int g = juce::jlimit (0, static_cast<int> (gl.size()) - 1, juce::roundToInt (lire (t, grille)));
    return gl[static_cast<size_t> (g)].noires * (lire (t, grilleTernaire) > 0.5f ? 2.0 / 3.0 : 1.0);
}

//==============================================================================
PluginProcessor::PluginProcessor()
    // Instrument : une sortie. Biocycles FX : une entree et une sortie (le son de la piste traverse la chaine).
    : AudioProcessor (variante::fx ? BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                                   : BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    for (int t = 0; t < nombreOnglets; ++t)
        for (int c = 0; c < nombreChamps; ++c)
            pOnglet[static_cast<size_t> (t)][static_cast<size_t> (c)] = apvts.getRawParameterValue (id (t, nomParametreOnglet (c)));
    for (int c = 0; c < evo::total; ++c)
        evoCommun[static_cast<size_t> (c)] = apvts.getRawParameterValue (idEvoCommun (c));
    pEcoute = apvts.getRawParameterValue ("ecoute_on");
    pRythme = apvts.getRawParameterValue ("evol_rythme");
    pSeedDepart = apvts.getRawParameterValue ("seed_depart");
    pMesures = apvts.getRawParameterValue ("evol_mesures");
    pPartie = apvts.getRawParameterValue ("partie");
    pMemoire = apvts.getRawParameterValue ("memoire");
    curseurBoson = boson.teteActuelle(); // 0.11 : seulement les commandes de Cosmogony arrivees apres l'ouverture
    pEco = apvts.getRawParameterValue ("eco_type");
    pEcoCycle = apvts.getRawParameterValue ("eco_cycle");
    pEcoVie = apvts.getRawParameterValue ("eco_vie");
    pEcoDensite = apvts.getRawParameterValue ("eco_densite");
    // 0.15 : les grands reglages lus et changes par Cosmogony (droz/facade.h)
    mappeur.declarerGrands ({ { "eco_type", droz::boson::Grand::ecosysteme }, { "eco_vie", droz::boson::Grand::vie },
                              { "eco_densite", droz::boson::Grand::densite } });
    // 25/12 : TouchOSC, par Cosmogony (droz/telecommande.h). Etiquettes 0 a 7 : ce que pilote chaque courbe ; 8 : l'ensemble.
    // Notes propres : 100 / 101 = ensemble precedent / suivant (usine, puis les miens ; sans « Depart neutre »).
    mappeur.telecommander (instanceBoson, [this] (int note)
    {
        using droz::gestes::Commande;
        const auto l = droz::gestes::lireNote (note);
        if (l.commande == Commande::memoire) memoireCommandee.store (l.numero);
        else if (l.commande == Commande::varier) varierDemande.store (true);
        else if (l.commande == Commande::garder) garderDemande.store (true);
        else if (note == 100 || note == 101)
        {
            const int n = nomsEnsemblesUsine().size() + (int) biocycles_presets::mesKits().size() - 1; // sans le 0
            const int p = juce::jlimit (0, n, programmeCourant.load());
            chargerProgramme (p == 0 ? (note == 101 ? 1 : n) : 1 + (p - 1 + (note == 101 ? 1 : n - 1)) % n);
        }
    }, [this]
    {
        for (int t = 0; t < nombreOnglets; ++t)
            mappeur.etiqueter (t, nomCible (t));
        mappeur.etiqueter (8, getNomEnsemble());
    });
    courbes::ecosysteme::TableLotkaVolterra::get(); // calculees ici, pas dans le fil audio
    courbes::ecosysteme::TableLorenz::get();
    // v1.0 : taille de fenetre des nouvelles instances = reglage "Taille" du poste (un projet garde la sienne).
    editorWidth = 1400 * preferences::taille() / 100;
    editorHeight = 1000 * preferences::taille() / 100;
    for (int t = 0; t < nombreOnglets; ++t)
    {
        pSorties[static_cast<size_t> (t)] = apvts.getParameter ("sortie_" + juce::String (t + 1));
        pSortieBrut[static_cast<size_t> (t)] = apvts.getRawParameterValue ("sortie_" + juce::String (t + 1));
        indexSortie[static_cast<size_t> (t)] = pSorties[static_cast<size_t> (t)] != nullptr ? pSorties[static_cast<size_t> (t)]->getParameterIndex() : -1;
    }
    hote.onLatence = [this] (int l) { setLatencySamples (l); };
    hote.onPotard = [this] (int e, int q, float v) { potardTourne (e, q, v); };
    hote.onPotardLache = [this] (int e, int q) { potardLache (e, q); };
    midiEntree.ensureSize (8192);
    for (int t = 0; t < nombreOnglets; ++t)
    {
        cibleEmplacement[static_cast<size_t> (t)] = -1;
        cibleParametre[static_cast<size_t> (t)] = -1;
    }

    for (int t = 0; t < nombreOnglets; ++t)
    {
        for (int c = 0; c < evo::total; ++c)
            evoPropre[static_cast<size_t> (t)][static_cast<size_t> (c)] = defautEvo (c);

        // Chaque onglet part d'une famille differente : on voit tout de suite qu'ils sont independants.
        const int f = (t * 3) % courbes::nombreFamilles;
        auto& v = voix[static_cast<size_t> (t)];
        reglageInterface[static_cast<size_t> (t)] = courbes::membre (f, 0);
        courbes::generer (f, reglageInterface[static_cast<size_t> (t)], courbeInterface[static_cast<size_t> (t)]);
        courbePartagee[static_cast<size_t> (t)] = v.base = v.jouee = courbeInterface[static_cast<size_t> (t)];
        reglagePartage[static_cast<size_t> (t)] = v.rBase = v.rJouee = reglageInterface[static_cast<size_t> (t)];
        famillePartagee[static_cast<size_t> (t)] = v.fBase = v.fJouee = f;
        famille[static_cast<size_t> (t)] = f;
        versionCourbe[static_cast<size_t> (t)] = 1;
        lectureUI[static_cast<size_t> (t)].jouee = v.base;
        lectureUI[static_cast<size_t> (t)].familleJouee = f;
        lectureUI[static_cast<size_t> (t)].reglageJouee = v.rBase;
        seedInterface[static_cast<size_t> (t)] = { v.base, f, v.rBase, {} };
        seedPartagee[static_cast<size_t> (t)] = v.base;
        reglageSeedPartage[static_cast<size_t> (t)] = v.rBase;
        familleSeedPartagee[static_cast<size_t> (t)] = f;
        versionSeed[static_cast<size_t> (t)] = 1;
        visible[static_cast<size_t> (t)] = true; // une courbe ouverte est visible
    }
    // v1.0 : sortie MIDI des nouvelles courbes : canal et premier CC choisis dans les Reglages.
    for (int t = 0; t < nombreOnglets; ++t)
        reglerSortieParDefaut (t);
    etatInitial = ecrireEtat (true);
    biocycles_presets::inscrireUsine(); // les 40 ensembles Droz dans la bibliotheque commune (lecture seule)
    startTimerHz (10);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using Float = juce::AudioParameterFloat;
    using Attr = juce::AudioParameterFloatAttributes;

    juce::StringArray nomsLongueurs, nomsGrilles;
    for (const auto& d : longueurs())
        nomsLongueurs.add (d.nom);
    for (const auto& d : grilles())
        nomsGrilles.add (d.nom);

    // Identifiants et numeros de version : NE CHANGENT JAMAIS apres une sortie (projets, automations).
    // Onglets : "o1_longueur", "o2_longueur"... (la v0.2 ne reprend pas les reglages de la v0.1).
    // Interrupteurs : une liste Non / Oui plutot qu'AudioParameterBool (piege note dans PIEGES.md).
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto nom = [t] (const char* n) { return juce::String (t + 1) + " " + n; };
        const auto bascule = [&] (const char* base, const char* n, bool defaut)
        {
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, base), 1 }, nom (n),
                                                                      juce::StringArray { "Non", "Oui" }, defaut ? 1 : 0));
        };
        const auto pourcent = [&] (const char* base, const char* n, float maxi, float defaut)
        {
            layout.add (std::make_unique<Float> (juce::ParameterID { id (t, base), 1 }, nom (n),
                                                 juce::NormalisableRange<float> (0.0f, maxi, 0.1f), defaut, Attr().withLabel ("%")));
        };
        bascule ("mute", "Mute", false); // v0.5 : les courbes fermees ne jouent pas, une courbe ouverte joue
        bascule ("solo", "Solo", false);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "longueur"), 1 }, nom ("Longueur"),
                                                                  nomsLongueurs, longueurParDefaut));
        bascule ("ternaire", "Longueurs ternaires", false);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "grille"), 1 }, nom ("Grille"), nomsGrilles, 2));
        bascule ("grille_ternaire", "Grille ternaire", false);
        pourcent ("phase", "Decalage", 100.0f, 0.0f);
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id (t, "cc"), 1 }, nom ("Numero de CC"), 0, 127, 20 + t));
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id (t, "canal"), 1 }, nom ("Canal MIDI"), 1, 16, 1));
        // 0.19 : la plage est relative au potard (avant : "min" et "max", absolus ; convertis dans lireEtat).
        for (const bool haut : { false, true })
            layout.add (std::make_unique<Float> (juce::ParameterID { id (t, haut ? "plus" : "moins"), 1 }, nom (haut ? "Maximum" : "Minimum"),
                                                 juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), haut ? 50.0f : -50.0f, Attr().withLabel ("%")));
        layout.add (std::make_unique<Float> (juce::ParameterID { id (t, "lissage"), 1 }, nom ("Lissage"),
                                             juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f, 0.5f), 2.0f, Attr().withLabel ("ms")));
        pourcent ("swing", "Swing", 75.0f, 0.0f);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "depart"), 1 }, nom ("Depart"),
                                                                  juce::StringArray { "Tempo", "Note" }, 0));
        bascule ("evolution", "Evolution", false);
        bascule ("lie", "Evolution liee", true);
        pourcent ("coherence", "Coherence", 100.0f, 70.0f);
        pourcent ("fondu", "Fondu", 200.0f, 50.0f); // duree du passage d'une courbe a la suivante, en % d'un cycle
        bascule ("verrou", "Cadenas", false);
    }

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "evol_rythme", 1 }, "Evolution : rythme",
                                                              juce::StringArray { "Chaque iteration", "Toutes les N mesures" }, 0)); // v1.0 : chaque iteration par defaut (demande Zomban)
    {
        juce::StringArray noms;
        for (const auto& m : mesuresEvolution())
            noms.add (m.first);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "evol_mesures", 1 }, "Evolution : tous les", noms, 5));
    }
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "seed_depart", 1 }, "Repartir de la seed a chaque lecture",
                                                              juce::StringArray { "Non", "Oui" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "ecoute_on", 1 }, "Ecoute",
                                                              juce::StringArray { "Non", "Oui" }, 0));

    // Reglages d'evolution communs.
    for (int c = 0; c < evo::total; ++c)
    {
        const auto idc = idEvoCommun (c);
        if (c == evo::cycles)
        {
            layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { idc, 1 }, "Evolution tous les", 1, 16, 1));
            continue;
        }
        juce::String n;
        switch (c)
        {
            case evo::garder: n = "Garder"; break;
            case evo::revenir: n = "Revenir"; break;
            case evo::varier: n = "Varier"; break;
            case evo::changer: n = "Changer de famille"; break;
            case evo::intensite: n = "Intensite"; break;
            default: n = "Poids " + juce::String::fromUTF8 (courbes::nomFamille (c - evo::poids0)); break;
        }
        layout.add (std::make_unique<Float> (juce::ParameterID { idc, 1 }, n,
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defautEvo (c), Attr().withLabel ("%")));
    }

    // v0.5 : ajoutes en fin de liste (les hotes rangent l'automation par position).
    for (int t = 0; t < nombreOnglets; ++t)
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "sortie_cc"), 1 },
                                                                  juce::String (t + 1) + " Sortie CC", juce::StringArray { "Non", "Oui" }, 0));

    // v0.6 : memoire et roles, ajoutes en fin de liste.
    for (int t = 0; t < nombreOnglets; ++t)
    {
        juce::StringArray roles, references { juce::String::fromUTF8 ("Précédente") };
        for (int r = 0; r < static_cast<int> (courbes::Role::nombre); ++r)
            roles.add (juce::String::fromUTF8 (courbes::nomRole (r)));
        for (int k = 0; k < nombreOnglets; ++k)
            references.add ("Courbe " + juce::String (k + 1));
        const auto nom = [t] (const char* n) { return juce::String (t + 1) + " " + n; };
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "role"), 1 }, nom ("Role"), roles, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "reference"), 1 }, nom ("Reference"), references, 0));
        layout.add (std::make_unique<Float> (juce::ParameterID { id (t, "couplage"), 1 }, nom ("Couplage"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, Attr().withLabel ("%")));
        layout.add (std::make_unique<Float> (juce::ParameterID { id (t, "grain"), 1 }, nom ("Grain"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, Attr().withLabel ("%")));
    }

    // v0.7 : tilt, variations sur la fin, parties. Ajoutes en fin de liste.
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto nom = [t] (const char* n) { return juce::String (t + 1) + " " + n; };
        layout.add (std::make_unique<Float> (juce::ParameterID { id (t, "tilt"), 1 }, nom ("Tilt"),
                                             juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, Attr().withLabel ("%")));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "zone"), 1 }, nom ("Varier"),
                                                                  juce::StringArray { juce::String::fromUTF8 ("Toute la courbe"), juce::String::fromUTF8 ("Dernière moitié"),
                                                                                      juce::String::fromUTF8 ("Dernier quart"), juce::String::fromUTF8 ("Dernier huitième") }, 0));
    }
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "partie", 1 }, "Partie",
                                                              juce::StringArray { "Aucune", "A", "B", "C", "D" }, 0));

    // v0.8 : ecosystemes (toutes les courbes ouvertes ensemble). Ajoutes en fin de liste.
    {
        juce::StringArray types;
        for (int k = 0; k < courbes::ecosysteme::nombre; ++k)
            types.add (juce::String::fromUTF8 (courbes::ecosysteme::nom (k)));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "eco_type", 1 }, juce::String::fromUTF8 ("Écosystème"), types, 0));
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "eco_cycle", 1 }, juce::String::fromUTF8 ("Écosystème : cycle"), 1, 64, 16,
                                                               juce::AudioParameterIntAttributes().withLabel ("gen.")));
        layout.add (std::make_unique<Float> (juce::ParameterID { "eco_vie", 1 }, juce::String::fromUTF8 ("Écosystème : vie"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, Attr().withLabel ("%")));
    }
    // v1.0 : densite de l'ecosysteme (une courbe qui s'efface joue aussi moins de mouvements).
    layout.add (std::make_unique<Float> (juce::ParameterID { "eco_densite", 1 }, juce::String::fromUTF8 ("Écosystème : densité"),
                                         juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, Attr().withLabel ("%")));
    // v1.0 : sorties automatisables : la valeur jouee de chaque courbe, que le DAW peut enregistrer en automation.
    for (int t = 0; t < nombreOnglets; ++t)
        layout.add (std::make_unique<Float> (juce::ParameterID { "sortie_" + juce::String (t + 1), 1 }, "Sortie " + juce::String (t + 1),
                                             juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    // 0.11 : memoire (16 cases de la Galaxie affichee). "partie" (A a D) reste pour les anciens projets.
    {
        juce::StringArray noms { "Aucune" };
        for (int c = 1; c <= nombreParties; ++c)
            noms.add (juce::String (c));
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "memoire", 1 }, juce::String::fromUTF8 ("Mémoire"), noms, 0));
    }
    // 0.19 : potard (le point autour duquel la courbe bouge), amount, et la courbe dont elle pilote un reglage.
    {
        juce::StringArray courbesVers { "Aucune" }, reglagesVers;
        for (int k = 1; k <= nombreOnglets; ++k)
            courbesVers.add ("Courbe " + juce::String (k));
        for (int r = 0; r < relatif::nombreReglages; ++r)
            reglagesVers.add (juce::String::fromUTF8 (relatif::nomReglage (r)));
        for (int t = 0; t < nombreOnglets; ++t)
        {
            const auto nom = [t] (const char* n) { return juce::String (t + 1) + " " + n; };
            layout.add (std::make_unique<Float> (juce::ParameterID { id (t, "potard"), 1 }, nom ("Potard"),
                                                 juce::NormalisableRange<float> (0.0f, 100.0f), 50.0f, Attr().withLabel ("%")));
            layout.add (std::make_unique<Float> (juce::ParameterID { id (t, "amount"), 1 }, nom ("Amount"),
                                                 juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, Attr().withLabel ("%")));
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "vers"), 1 }, nom ("Pilote la courbe"), courbesVers, 0));
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id (t, "vers_reglage"), 1 }, nom ("Pilote son reglage"), reglagesVers, 0));
        }
    }
    return layout;
}

//==============================================================================
float PluginProcessor::getEvo (int t, bool communs, int champ) const
{
    champ = juce::jlimit (0, evo::total - 1, champ);
    if (communs)
        return evoCommun[static_cast<size_t> (champ)]->load();
    return evoPropre[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))][static_cast<size_t> (champ)].load();
}

void PluginProcessor::setEvo (int t, bool communs, int champ, float v)
{
    champ = juce::jlimit (0, evo::total - 1, champ);
    if (communs)
    {
        if (auto* p = apvts.getParameter (idEvoCommun (champ)))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
        return;
    }
    const float maxi = champ == evo::cycles ? 16.0f : 100.0f;
    const float mini = champ == evo::cycles ? 1.0f : 0.0f;
    evoPropre[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))][static_cast<size_t> (champ)] = juce::jlimit (mini, maxi, v);
}

bool PluginProcessor::getSolo (int t, bool communs, int f) const
{
    f = juce::jlimit (0, courbes::nombreFamilles - 1, f);
    return communs ? soloCommun[static_cast<size_t> (f)].load()
                   : soloPropre[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))][static_cast<size_t> (f)].load();
}

void PluginProcessor::setSolo (int t, bool communs, int f, bool enSolo)
{
    f = juce::jlimit (0, courbes::nombreFamilles - 1, f);
    if (communs)
        soloCommun[static_cast<size_t> (f)] = enSolo;
    else
        soloPropre[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))][static_cast<size_t> (f)] = enSolo;
}

courbes::Evolution PluginProcessor::lireEvolution (int t, bool communs, int& cycles) const noexcept
{
    const auto lit = [this, t, communs] (int c)
    {
        return communs ? evoCommun[static_cast<size_t> (c)]->load()
                       : evoPropre[static_cast<size_t> (t)][static_cast<size_t> (c)].load();
    };
    courbes::Evolution e;
    e.garder = lit (evo::garder);
    e.revenir = lit (evo::revenir);
    e.varier = lit (evo::varier);
    e.changer = 0.0f; // v0.5 : l'evolution reste dans la famille ; "Autre famille" en change a la main
    e.intensite = lit (evo::intensite) * 0.01f;
    bool unSolo = false;
    for (int f = 0; f < courbes::nombreFamilles; ++f)
        unSolo = unSolo || (communs ? soloCommun[static_cast<size_t> (f)].load() : soloPropre[static_cast<size_t> (t)][static_cast<size_t> (f)].load());
    for (int f = 0; f < courbes::nombreFamilles; ++f)
    {
        const bool enSolo = communs ? soloCommun[static_cast<size_t> (f)].load() : soloPropre[static_cast<size_t> (t)][static_cast<size_t> (f)].load();
        e.poids[static_cast<size_t> (f)] = unSolo ? (enSolo ? 1.0f : 0.0f) : lit (evo::poids0 + f);
    }
    cycles = juce::jmax (1, juce::roundToInt (lit (evo::cycles)));
    return e;
}

//==============================================================================
void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    hote.preparer (sampleRate, samplesPerBlock);
    phaseTon = 0.0;
    ecoute.reset (sr, 20.0f);
    facteurCosmo.reset (sr, 80.0f);
    facteurCosmo.snap (1.0f);
    ton.reset (sr, 1.5f);
    ecoute.snap (pEcoute->load() > 0.5f ? 1.0f : 0.0f);
    ton.snap (0.0f);
    for (int t = 0; t < nombreOnglets; ++t)
    {
        auto& v = voix[static_cast<size_t> (t)];
        v.phaseLibre = v.positionNote = 0.0;
        v.sortie.reset (sr, lire (t, lissage));
        for (auto* s : { &v.decalage, &v.bas, &v.haut, &v.tilt, &v.potard, &v.amount })
            s->reset (sr, 20.0f);
        v.energie.reset (sr, 80.0f);
        v.decalageEco.reset (sr, 80.0f);
        v.energie.snap (1.0f);
        v.decalageEco.snap (0.0f);
        v.tilt.snap (lire (t, tilt) * 0.01f);
        v.decalage.snap (lire (t, phase) * 0.01f);
        v.bas.snap (lire (t, moins) * 0.01f);
        v.haut.snap (lire (t, plus) * 0.01f);
        v.potard.snap (lire (t, potard) * 0.01f);
        v.amount.snap (lire (t, amount) * 0.01f);
        v.ecartLisse.reset (sr, lire (t, lissage));
        v.ecartLisse.snap (0.0f);
        v.derive = 0.0;
        v.etaitVu = v.transformeeValide = false;
        ecartsSource[static_cast<size_t> (t)].assign (static_cast<size_t> (juce::jmax (4096, samplesPerBlock)), 0.0f);
        toursSource[static_cast<size_t> (t)].assign (static_cast<size_t> (juce::jmax (4096, samplesPerBlock)), 0);
        v.prochaineValide = false;
        v.sortie.snap (relatif::borne (v.potard.current() + relatif::ecart (v.jouee.valeur (v.decalage.current()), v.bas.current(), v.haut.current(), v.amount.current()), 0.0f, 1.0f));
        v.valeur = v.sortie.current();
        v.dernierCycle = std::numeric_limits<int64_t>::min();
        v.dernierePeriode = std::numeric_limits<int64_t>::min();
        v.iterations = v.changements = 0;
        v.fondu = 1.0;
        v.dernierCc = v.numero = v.canal = -1; // renvoyer la valeur au redemarrage
        v.compteurEnvoi = 0;
        v.aPublier = true;
    }
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if constexpr (variante::fx)
        return layouts.getMainInputChannelSet() == out;
    return true;
}

bool PluginProcessor::envoie (int t) const noexcept
{
    bool unSolo = false;
    for (int k = 0; k < nombreOnglets; ++k)
        unSolo = unSolo || lire (k, solo) > 0.5f;
    return unSolo ? lire (t, solo) > 0.5f : lire (t, mute) < 0.5f;
}

/** Tire la prochaine courbe de l'onglet. Elle est affichee tout de suite et jouee au prochain changement. */
void PluginProcessor::preparerProchaine (int t, double cycle, double npm, double temps, double positionMesures) noexcept
{
    auto& v = voix[static_cast<size_t> (t)];
    const bool lieAuxAutres = lire (t, lie) > 0.5f;
    int n = 1;
    const auto e = lireEvolution (t, lieAuxAutres, n);

    // Dans combien de temps tombe le prochain changement (pour l'affichage et le tirage commun).
    double noiresAvant = 0.0;
    if (pRythme->load() > 0.5f)
    {
        const auto& liste = mesuresEvolution();
        const int index = juce::jlimit (0, static_cast<int> (liste.size()) - 1, juce::roundToInt (pMesures->load()));
        const float co = cycleOrbiter.load (std::memory_order_relaxed); // 0.14 : calee sur la grille de l'Orbiter suivi
        const double bloc = co > 0.0f ? juce::jmax (0.25, (double) co / npm) : liste[static_cast<size_t> (index)].second;
        const double reste = bloc - std::fmod (juce::jmax (0.0, positionMesures), bloc);
        noiresAvant = reste * npm;
        v.cyclesAvant = juce::jmax (1, static_cast<int> (std::ceil (noiresAvant / cycle - 1.0e-6)));
    }
    else
    {
        v.cyclesAvant = static_cast<int> (n - (v.iterations % n));
        noiresAvant = static_cast<double> (v.cyclesAvant) * cycle;
    }

    // Tirage propre a l'onglet : seme par la graine et le numero du changement (meme suite a chaque lecture
    // depuis la seed, quelle que soit la facon dont le DAW boucle).
    const uint32_t graine = graineEvolution.load (std::memory_order_relaxed);
    courbes::Hasard propre (melanger (graine ^ (0x51ED2700u + static_cast<uint32_t> (t) * 0x9E3779B9u), static_cast<uint64_t> (v.changements + 1)));
    auto issue = courbes::tirerIssue (e, propre);
    int f = -1;
    if (lieAuxAutres)
    {
        // Tirage commun, seme par la mesure (du temps joue) ou tombe le changement : les onglets lies decident
        // ensemble, meme avec des longueurs differentes. La coherence dit a quel point chacun le suit.
        const auto mesure = static_cast<int64_t> (std::floor ((temps + noiresAvant) / npm + 1.0e-6));
        courbes::Hasard commun (melanger (graine, static_cast<uint64_t> (mesure)));
        const auto issueCommune = courbes::tirerIssue (e, commun);
        const int familleCommune = courbes::tirerFamille (e, -1, commun);
        if (propre.suivant() * 100.0f < lirePilote (t, coherence))
        {
            issue = issueCommune;
            f = familleCommune;
        }
    }
    if (issue == courbes::Issue::changer)
    {
        if (f < 0 || f == v.fJouee)
            f = courbes::tirerFamille (e, v.fJouee, propre);
        if (f < 0)
            issue = courbes::Issue::varier; // aucune autre famille autorisee
    }

    v.prochaineEstLaBase = false;
    switch (issue)
    {
        case courbes::Issue::garder:
            v.prochaine = v.jouee;
            v.rProchaine = v.rJouee;
            v.fProchaine = v.fJouee;
            v.prochaineDessinee = v.joueeDessinee;
            v.prochaineEstLaBase = v.joueeEstLaBase;
            break;
        case courbes::Issue::revenir:
        {
            // v0.6 : un souvenir (motif epingle, ancienne generation) ou la courbe de depart.
            // v0.7 : toujours dans la famille jouee.
            courbes::Souvenir depart;
            depart.courbe = v.base;
            depart.famille = v.fBase;
            depart.reglage = v.rBase;
            depart.dessinee = v.baseDessinee;
            const auto& s = courbes::souvenir (v.memoire, v.epingles, v.nbEpingles, depart, v.fJouee, propre);
            v.prochaineEstLaBase = &s == &depart;
            if (v.prochaineEstLaBase && v.fBase != v.fJouee)
            {
                // La seed est d'une autre famille (courbe changee a la main) : on garde la courbe en cours.
                v.prochaine = v.jouee;
                v.rProchaine = v.rJouee;
                v.fProchaine = v.fJouee;
                v.prochaineDessinee = v.joueeDessinee;
                v.prochaineEstLaBase = v.joueeEstLaBase;
                break;
            }
            v.prochaine = s.courbe;
            v.rProchaine = s.reglage;
            v.fProchaine = s.famille;
            v.prochaineDessinee = s.dessinee;
            break;
        }
        case courbes::Issue::varier:
        case courbes::Issue::changer:
        {
            // v0.6 : courbe dessinee ou retouchee a la main (elle n'est plus ce que sa famille donne) : on la
            // deforme doucement au lieu de la remplacer par une courbe de sa famille.
            // v0.7 : on se fie a ce qu'on sait de la courbe (dessinee a la main ou non), pas a sa forme : une courbe
            // rapprochee d'une autre par son role reste une courbe de sa famille.
            const bool dessinee = issue == courbes::Issue::varier && v.joueeDessinee;
            v.prochaineDessinee = dessinee;
            if (dessinee)
            {
                v.fProchaine = v.fJouee;
                v.rProchaine = v.rJouee;
                for (int essai = 0; essai < 6; ++essai)
                {
                    v.prochaine = v.jouee;
                    courbes::muter (v.prochaine, juce::jmin (1.0f, e.intensite + 0.15f + 0.2f * static_cast<float> (essai)),
                                    lirePilote (t, grain) * 0.01f, propre);
                    if (! v.prochaine.memeForme (v.jouee))
                        break;
                }
                break;
            }
            // Une variante (meme famille) ou une autre famille. Si le tirage redonne exactement la courbe en
            // cours (familles tres "carrees"), on retire, avec de plus en plus d'ecart : "varier" doit varier.
            for (int essai = 0; essai < 6; ++essai)
            {
                const float ecart = juce::jmin (1.0f, e.intensite + 0.2f * static_cast<float> (essai));
                if (issue == courbes::Issue::varier)
                {
                    v.fProchaine = v.fJouee;
                    v.rProchaine = courbes::perturber (v.rJouee, juce::jmax (ecart, essai > 0 ? 0.3f : 0.0f), propre);
                }
                else
                {
                    v.fProchaine = f;
                    v.rProchaine = courbes::perturber (courbes::membre (f, courbes::choix (propre.suivant(), courbes::membresParFamille)), ecart, propre);
                }
                courbes::generer (v.fProchaine, v.rProchaine, v.prochaine);
                if (! v.prochaine.memeForme (v.jouee))
                    break;
            }
            break;
        }
    }

    // v0.6 : le role rapproche la courbe tiree de sa courbe de reference.
    const auto roleTire = static_cast<courbes::Role> (juce::jlimit (0, static_cast<int> (courbes::Role::nombre) - 1, juce::roundToInt (lire (t, Champ::role))));
    const int ref = referenceDe (t, nbCourbes.load (std::memory_order_relaxed));
    if (roleTire != courbes::Role::libre && ref >= 0)
    {
        const auto& r = voix[static_cast<size_t> (ref)];
        courbes::Souvenir courbeRef, precedente;
        courbeRef.courbe = r.prochaineValide ? r.prochaine : r.jouee;
        precedente.courbe = r.prochaineValide ? r.jouee : r.memoire.il_y_a (1).courbe;
        courbes::appliquerRole (v.prochaine, roleTire, courbeRef.courbe, precedente.courbe, lirePilote (t, couplage) * 0.01f);
        v.prochaineEstLaBase = v.prochaineEstLaBase && v.prochaine.memeForme (v.base);
    }

    // v0.7 : variations seulement sur la fin : le debut reste celui de la seed.
    if (const int z = juce::roundToInt (lire (t, zone)); z > 0 && issue != courbes::Issue::garder)
    {
        static constexpr float debuts[] = { 0.0f, 0.5f, 0.75f, 0.875f };
        courbes::varierSurLaFin (v.base, v.prochaine, debuts[juce::jlimit (0, 3, z)]);
        v.prochaineEstLaBase = v.prochaineEstLaBase && v.prochaine.memeForme (v.base);
    }
    v.prochaineValide = true;
    v.aPublier = true;
}

void PluginProcessor::repartirDeLaSeed (int t) noexcept
{
    auto& v = voix[static_cast<size_t> (t)];
    v.jouee = v.base;
    v.rJouee = v.rBase;
    v.fJouee = v.fBase;
    v.joueeDessinee = v.baseDessinee;
    v.joueeEstLaBase = true;
    v.prochaineValide = false;
    v.iterations = v.changements = 0;
    v.dernierePeriode = std::numeric_limits<int64_t>::min();
    v.fondu = 1.0;
    v.reprise = true;
    v.compteurEnvoi = 0;
    v.dernierCc = -1;
    v.aPublier = true;
}

/** Debut d'un nouveau cycle de la courbe (en avancant, en bouclant ou apres un saut). */
void PluginProcessor::surCycle (int t, double p, bool saut, double cycleN, double npm, double temps) noexcept
{
    auto& v = voix[static_cast<size_t> (t)];
    if (lire (t, evolution) < 0.5f || lire (t, verrou) > 0.5f)
    {
        // Evolution eteinte ou courbe figee (cadenas) : on garde la courbe en cours.
        if (v.prochaineValide)
        {
            v.prochaineValide = false;
            v.aPublier = true;
        }
        return;
    }

    // Est-ce un moment de changement ? (Jamais au premier cycle d'une lecture : la courbe en cours joue d'abord.)
    const bool premier = v.reprise;
    v.reprise = false;
    const double positionMesures = p * cycleN / npm; // ou on en est, en mesures du DAW
    bool changement = false;
    if (pRythme->load() > 0.5f)
    {
        // Toutes les N mesures : on change a chaque fois qu'on entre dans une nouvelle tranche de N mesures
        // (en avancant ou quand le DAW boucle).
        const auto& liste = mesuresEvolution();
        const int index = juce::jlimit (0, static_cast<int> (liste.size()) - 1, juce::roundToInt (pMesures->load()));
        const double bloc = liste[static_cast<size_t> (index)].second;
        const auto periode = static_cast<int64_t> (std::floor (positionMesures / bloc + 1.0e-6));
        // Nouvelle tranche, ou le DAW reboucle au debut d'une tranche (boucle de N mesures pile).
        const bool debutDeTranche = std::fmod (positionMesures + 1.0e-6, bloc) < 1.0e-3;
        changement = ! premier && v.dernierePeriode != std::numeric_limits<int64_t>::min()
                     && (periode != v.dernierePeriode || (saut && debutDeTranche));
        v.dernierePeriode = periode;
    }
    else
    {
        // Chaque iteration : tous les N cycles joues, quelle que soit la longueur.
        int n = 1;
        lireEvolution (t, lire (t, lie) > 0.5f, n);
        if (! premier)
            ++v.iterations;
        changement = ! premier && v.prochaineValide && v.iterations % n == 0;
    }

    if (changement && v.prochaineValide)
    {
        // La courbe tiree devient la courbe jouee, avec un fondu depuis l'ancienne.
        v.ancienne = v.transformeeValide ? v.transformee : v.jouee; // ce qu'on entendait, macros pilotees comprises
        v.fondu = lirePilote (t, fondu) > 0.0f ? 0.0 : 1.0;
        v.jouee = v.prochaine;
        v.rJouee = v.rProchaine;
        v.fJouee = v.fProchaine;
        v.joueeEstLaBase = v.prochaineEstLaBase;
        v.joueeDessinee = v.prochaineDessinee;
        ++v.changements;
        debutGeneration[static_cast<size_t> (t)].store (temps, std::memory_order_relaxed);
        compteGenerations[static_cast<size_t> (t)].fetch_add (1, std::memory_order_release);

        // Historique : la nouvelle courbe en tete.
        for (int i = Lecture::tailleHistorique - 1; i > 0; --i)
        {
            v.historique[static_cast<size_t> (i)] = v.historique[static_cast<size_t> (i - 1)];
            v.famillesHistorique[static_cast<size_t> (i)] = v.famillesHistorique[static_cast<size_t> (i - 1)];
            v.reglagesHistorique[static_cast<size_t> (i)] = v.reglagesHistorique[static_cast<size_t> (i - 1)];
        }
        v.historique[0] = v.jouee;
        v.famillesHistorique[0] = v.fJouee;
        v.reglagesHistorique[0] = v.rJouee;
        v.nbHistorique = juce::jmin (Lecture::tailleHistorique, v.nbHistorique + 1);
        v.memoire.ajouter (v.jouee, v.fJouee, v.rJouee, v.joueeDessinee);
        v.prochaineValide = false;
    }
    if (! v.prochaineValide || changement)
        preparerProchaine (t, cycleN, npm, temps, positionMesures);
    else
    {
        // Pas de changement : on met juste a jour le compte a rebours affiche.
        v.cyclesAvant = juce::jmax (1, v.cyclesAvant - 1);
    }
    v.aPublier = true;
}

void PluginProcessor::publier (int t) noexcept
{
    const juce::SpinLock::ScopedTryLockType essai (verrouLecture);
    if (! essai.isLocked())
        return; // l'interface lit en ce moment : on reessaie au bloc suivant
    auto& v = voix[static_cast<size_t> (t)];
    auto& l = lectureUI[static_cast<size_t> (t)];
    l.jouee = v.jouee;
    l.familleJouee = v.fJouee;
    l.reglageJouee = v.rJouee;
    l.versionCourbe = v.versionAudio;
    l.joueeEstLaBase = v.joueeEstLaBase;
    l.prochaineValide = v.prochaineValide;
    l.cyclesAvant = v.cyclesAvant;
    if (v.prochaineValide)
    {
        l.prochaine = v.prochaine;
        l.familleProchaine = v.fProchaine;
    }
    l.historique = v.historique;
    l.famillesHistorique = v.famillesHistorique;
    l.reglagesHistorique = v.reglagesHistorique;
    l.nbHistorique = v.nbHistorique;
    v.aPublier = false;
    versionLecture[static_cast<size_t> (t)].fetch_add (1, std::memory_order_release);
}

/** 0.15 : un appui sur une note de la carte commune, sur le canal des commandes, qui a un sens ici. */
bool PluginProcessor::estCommande (const juce::MidiMessage& m) const noexcept
{
    using droz::gestes::Commande;
    if (! m.isNoteOn() || m.getChannel() != canalCommandes.load())
        return false;
    const auto c = droz::gestes::lireNote (m.getNoteNumber()).commande;
    return c == Commande::memoire || c == Commande::varier || c == Commande::garder;
}

/** Fil audio : releve la commande d'une note. Vrai si la note est une commande : elle ne va pas a la chaine, mais ressort
    du plugin (un autre VST de la serie, place apres, peut la lire). Une relache n'est prise que si son appui l'a ete :
    changer de canal pendant qu'une note est tenue ne la laisse pas coincee dans la chaine. */
bool PluginProcessor::commandeNote (const juce::MidiMessage& m) noexcept
{
    using droz::gestes::Commande;
    if (! m.isNoteOnOrOff())
        return false;
    const auto place = static_cast<size_t> ((m.getChannel() - 1) * 128 + m.getNoteNumber());
    if (! m.isNoteOn())
    {
        const bool prise = notesCommande.test (place);
        notesCommande.reset (place);
        return prise;
    }
    if (! estCommande (m))
        return false;
    notesCommande.set (place);
    const auto l = droz::gestes::lireNote (m.getNoteNumber());
    if (l.commande == Commande::memoire)
        memoireCommandee = l.numero;
    else if (l.commande == Commande::varier)
        varierDemande.store (true);
    else
        garderDemande.store (true);
    return true;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    {
        // 0.11 : « Qui ecoute » de Cosmogony, et voyant : un signe chaque seconde, sans allocation
        const auto ms = (uint64_t) juce::Time::getMillisecondCounter();
        if (ms >= presenceMs + 1000 || ms < presenceMs)
        {
            presenceMs = ms;
            boson.envoyer (droz::boson::presence (droz::boson::Source::biocycles, instanceBoson, JucePlugin_VersionCode));
            cosmogonyPresent.store (boson.meneurVivant (ms + 1));
        }
    }
    const int numSamples = buffer.getNumSamples();
    // Biocycles FX : le son de la piste reste dans le tampon ; la chaine le traite plus bas (sans chaine : il passe).
    if constexpr (! variante::fx)
        buffer.clear();

    // Notes recues : gardees pour la chaine hebergee, avant d'ajouter nos CC.
    // 0.9.2 : un Program Change charge un ensemble (sur le fil de l'interface) ; il n'est pas transmis a la chaine.
    midiEntree.clear();
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (commandeNote (msg))
            continue;
        if (msg.isProgramChange())
        {
            const int p = msg.getProgramChangeNumber();
            programmeCourant.store (p);
            programmeDemande.store (p);
        }
        else if (meta.samplePosition < numSamples)
            midiEntree.addEvent (msg, meta.samplePosition);
    }

    // Notes recues (pour le depart "Note"), relevees avant d'ajouter nos CC.
    std::array<int, 64> notes {};
    int nbNotes = 0;
    for (const auto meta : midi)
        if (const auto msg = meta.getMessage(); msg.isNoteOn() && ! estCommande (msg) && nbNotes < static_cast<int> (notes.size()))
            notes[static_cast<size_t> (nbNotes++)] = meta.samplePosition;

    // 0.14 : l'Orbiter de la meme piste, s'il est suivi et vivant
    droz::boson::CaseLien* orbiter = nullptr;
    if (auto* c = lienOrbiter.load(); c != nullptr && suitOrbiter.load()
        && droz::boson::vivant (c->vuMeneurMs.load(), (uint64_t) juce::Time::getMillisecondCounter() + 1))
        orbiter = c;
    cycleOrbiter.store (orbiter != nullptr ? juce::jmax (0.0f, orbiter->cycleNoires.load()) : 0.0f, std::memory_order_relaxed);

    // Cosmogony (Boson) : facteur d'ouverture des courbes, lisse sur le bloc (rampe de cosmoF0 a cosmoF1).
    // 0.14 : un Orbiter suivi sur la piste donne l'energie a la place de Cosmogony (il suit deja son bus).
    float cosmoF0 = 1.0f, cosmoF1 = 1.0f;
    {
        const int s = suitEnergie.load();
        const bool entendu = orbiter == nullptr && s > 0 && boson.meneurVivant ((uint64_t) juce::Time::getMillisecondCounter() + 1) && boson.lire (cosmo);
        cosmogonyEntendu = entendu;
        float cible = 1.0f;
        if (entendu)
        {
            const float e = s == 1 ? cosmo.energie : cosmo.energieBus[static_cast<size_t> (juce::jlimit (0, droz::boson::nbBus - 1, s - 2))];
            cible = std::isfinite (e) ? juce::jlimit (0.2f, 1.8f, 0.2f + 1.6f * e) : 1.0f;
        }
        else if (orbiter != nullptr)
        {
            const float e = orbiter->energie.load();
            cible = std::isfinite (e) ? juce::jlimit (0.2f, 1.8f, 0.2f + 1.6f * e) : 1.0f;
        }
        facteurCosmo.setTarget (cible);
        cosmoF0 = facteurCosmo.current();
        for (int k = 0; k < numSamples; ++k)
            facteurCosmo.next();
        cosmoF1 = facteurCosmo.current();
        facteurCosmoAffiche.store (cosmoF1, std::memory_order_relaxed);
    }

    // Position dans le temps : celle du DAW. A l'arret, le plugin ne joue pas.
    double bpm = 120.0, ppq = 0.0, npm = 4.0;
    double ppqHote = std::numeric_limits<double>::quiet_NaN();
    bool joue = false;
    juce::Optional<juce::AudioPlayHead::PositionInfo> positionBloc;
    if (auto* head = getPlayHead())
    {
        positionBloc = head->getPosition();
        if (const auto& pos = positionBloc)
        {
            if (const auto b = pos->getBpm())
                bpm = juce::jlimit (10.0, 999.0, *b);
            if (const auto s = pos->getTimeSignature(); s && s->numerator > 0 && s->denominator > 0)
                npm = 4.0 * static_cast<double> (s->numerator) / static_cast<double> (s->denominator);
            if (const auto q = pos->getPpqPosition(); q && std::isfinite (*q))
            {
                ppqHote = *q; // meme a l'arret : l'apercu montre ce qui jouera a la reprise
                if (pos->getIsPlaying())
                {
                    ppq = *q;
                    joue = true;
                }
            }
        }
    }
    noiresParMesure.store (npm, std::memory_order_relaxed);
    tempoAffiche.store (bpm, std::memory_order_relaxed);
    const int ongletEcoute = juce::jlimit (0, nombreOnglets - 1, ongletAffiche.load (std::memory_order_relaxed));
    ecoute.setTarget (pEcoute->load() > 0.5f ? 1.0f : 0.0f);

    // 0.14 : drop de l'Orbiter suivi : a l'impact, les courbes repartent de leur seed avec la nouvelle partie.
    bool relancer = false;
    if (orbiter != nullptr)
    {
        const uint32_t n = orbiter->numeroImpact.load (std::memory_order_acquire);
        if (n != impactVu)
        {
            impactVu = n;
            impactAttendu = orbiter->impactNoires.load();
        }
    }
    if (impactAttendu >= 0.0 && joue)
    {
        const double finBloc = ppq + numSamples * bpm / 60.0 / sr;
        if (finBloc > impactAttendu && ppq <= impactAttendu + 1.0)
        {
            relancer = true;
            impactAttendu = -1.0;
        }
        else if (ppq > impactAttendu + 1.0)
            impactAttendu = -1.0; // trop tard (saut dans le morceau) : on oublie
    }
    if (relancer)
    {
        tempsNoires = 0.0;
        for (int t = 0; t < nombreOnglets; ++t)
            repartirDeLaSeed (t);
    }

    // Debut de lecture : option "repartir de la seed a chaque lecture".
    if (joue && ! etaitEnLecture && pSeedDepart->load() > 0.5f)
    {
        tempsNoires = 0.0; // l'horloge commune repart aussi : meme suite a chaque lecture
        for (int t = 0; t < nombreOnglets; ++t)
            repartirDeLaSeed (t);
    }
    const bool parMesures = pRythme->load() > 0.5f;
    double blocMesures = 1.0;
    {
        const auto& liste = mesuresEvolution();
        blocMesures = liste[static_cast<size_t> (juce::jlimit (0, static_cast<int> (liste.size()) - 1, juce::roundToInt (pMesures->load())))].second;
        // 0.14 : l'evolution par mesures se cale sur la grille de l'Orbiter suivi
        if (const float co = cycleOrbiter.load (std::memory_order_relaxed); co > 0.0f)
            blocMesures = juce::jmax (0.25, (double) co / npm);
    }
    etaitEnLecture = joue;
    const double noiresParEchantillon = bpm / 60.0 / sr;
    const int nb = nbCourbes.load (std::memory_order_relaxed);
    tempsAffiche.store (tempsNoires, std::memory_order_relaxed);

    // v0.8 : ecosysteme : energie et decalage de chaque courbe, fonction de la position (en tours).
    const int typeEco = juce::roundToInt (pEco->load());
    const double tours = tempsNoires / (juce::jmax (1.0e-3, dureeGeneration (0)) * juce::jmax (1.0f, pEcoCycle->load()));
    // v1.0 : l'ecosysteme ne touche que les courbes dont l'evolution est allumee ; elles se numerotent entre elles.
    std::array<int, nombreOnglets> rangEco {};
    int nbEco = 0;
    for (int t = 0; t < nombreOnglets; ++t)
        rangEco[static_cast<size_t> (t)] = (t < getNbCourbes() && lire (t, evolution) > 0.5f) ? nbEco++ : -1;
    const float densiteEco = typeEco != 0 ? pEcoDensite->load() * 0.01f : 0.0f;
    densiteAffichee.store (densiteEco, std::memory_order_relaxed);

    // Memoire choisie (bouton, automation, ancien reglage "partie" A-D) : ses courbes deviennent la seed et la courbe jouee.
    {
        const int m = juce::roundToInt (pMemoire->load());
        const int pa = juce::roundToInt (pPartie->load());
        if (m != memoireVue)
        {
            memoireVue = m;
            if (m != memoireIgnoree.exchange (-1) && m > 0)
                appliquerPartieAudio (m - 1);
        }
        if (pa != partieVue)
        {
            partieVue = pa; // ancien projet : A-D = memoires 1 a 4 de la Galaxie affichee
            if (pa > 0 && appliquerPartieAudio (pa - 1))
                memoireAAfficher.store (pa - 1);
        }
        if (memoireCommandee.load() >= 0) // 0.15 : note de commande
        {
            bool libre = false; // verrou pris par l'interface : on reessaie au bloc suivant
            {
                const juce::SpinLock::ScopedTryLockType essai (verrouPartage);
                libre = essai.isLocked();
            }
            if (libre)
            {
                const int c = memoireCommandee.exchange (-1);
                if (c >= 0 && appliquerPartieAudio (c))
                    memoireAAfficher.store (c);
            }
        }
    }
    // 0.11 : snapshots de Cosmogony. Arme : on prepare la Galaxie ; tombe : la memoire de la meme case bascule a la
    // position annoncee (en noires de l'hote). Deja passee : tout de suite. Case vide : rien ne change.
    {
        namespace bo = droz::boson;
        bo::Evenement ev;
        for (int k = 0; k < 64 && boson.recevoir (curseurBoson, ev); ++k)
        {
            if (ev.type != bo::TypeEvenement::commande || ev.source != bo::Source::cosmogony || ! suivreSnapshots.load())
                continue;
            const int g = ev.valeur, c = static_cast<int> (ev.extra);
            if (g < 0 || g >= nombreGalaxies || c < 0 || c >= nombreParties)
                continue;
            // Garder partout : on range les courbes jouees dans cette case de cette Galaxie (sur le fil de l'interface).
            if (ev.note == (uint8_t) bo::Commande::snapshotGarde)
            {
                gardeDemandee.store (g * nombreParties + c);
                continue;
            }
            if (ev.note == (uint8_t) bo::Commande::snapshotArme || ! attenteCosmo)
            {
                galaxieCosmo = g;
                caseCosmo = c;
                attenteCosmo = true;
                cibleCosmo = -1.0;
                galaxieDemandee.store (g);
            }
            if (ev.note == (uint8_t) bo::Commande::snapshotTombe)
                cibleCosmo = std::isfinite (ev.positionNoires) ? ev.positionNoires : 0.0;
        }
        if (attenteCosmo && cibleCosmo >= 0.0)
        {
            const double fin = ppq + numSamples * bpm / 60.0 / sr;
            if (! joue || fin >= cibleCosmo)
            {
                bool pret = false;
                {
                    const juce::SpinLock::ScopedTryLockType essai (verrouPartage);
                    pret = essai.isLocked() && galaxiePartagee == galaxieCosmo;
                }
                if (pret)
                {
                    if (appliquerPartieAudio (caseCosmo))
                        memoireAAfficher.store (caseCosmo);
                    attenteCosmo = false;
                    cibleCosmo = -1.0;
                }
                else if (joue && ppq > cibleCosmo + 4.0)
                {
                    attenteCosmo = false; // la Galaxie n'a pas pu etre preparee a temps : on oublie
                    cibleCosmo = -1.0;
                }
            }
        }
    }

    // 0.12 : une prise du looper de Cosmogony sur « Sortie N » prend le relais de la courbe (lecture des lignes partagees,
    // sans verrou). 0.19 : la main, elle, tourne le potard, et la courbe bouge autour.
    {
        std::array<bool, nombreOnglets> prise {};
        const uint64_t moi = mappeur.instance();
        for (int l = 0; l < droz::boson::maxReglages; ++l)
        {
            uint64_t inst = 0; int numero = 0; float val = 0.0f; uint32_t ver = 0;
            if (! lignesCosmo->lire (l, inst, numero, val, ver) || inst != moi)
                continue;
            for (int t = 0; t < nombreOnglets; ++t)
                if (numero == indexSortie[static_cast<size_t> (t)])
                    prise[static_cast<size_t> (t)] = true;
        }
        for (int t = 0; t < nombreOnglets; ++t)
            relais[static_cast<size_t> (t)].store (prise[static_cast<size_t> (t)], std::memory_order_relaxed);
    }

    // 0.19 : qui pilote qui. Une courbe est calculee avant celle qu'elle pilote.
    std::array<int, nombreOnglets> pilotee, ordre {};
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const int k = juce::roundToInt (lire (t, vers)) - 1;
        pilotee[static_cast<size_t> (t)] = t < nb && k < nb && k != t ? k : -1;
    }
    relatif::ordonner (pilotee, ordre);
    const int charges = potardsCharges.load (std::memory_order_acquire);
    if (int lu = charges; lu >= 2)
        potardsCharges.compare_exchange_strong (lu, 0);

    for (const int t : ordre)
    {
        auto& v = voix[static_cast<size_t> (t)];
        module[static_cast<size_t> (t)] = false;
        if (t >= nb)
        {
            // Courbe fermee : elle ne joue pas.
            ccAffiche[static_cast<size_t> (t)].store (-1, std::memory_order_relaxed);
            continue;
        }
        auto& version = versionCourbe[static_cast<size_t> (t)];
        const double cycle = cycleNoires (t, npm);

        // 0.19 : les courbes qui pilotent celle-ci (deja calculees pour ce bloc).
        struct Entree { const float* ecarts; const uint8_t* tours; int reglage; };
        std::array<Entree, nombreOnglets> entrees {};
        int nbEntrees = 0;
        bool macrosPilotees = false, vitessePilotee = false;
        auto& debut = ecartDebut[static_cast<size_t> (t)];
        debut.fill (0.0f);
        const int dernierIndice = static_cast<int> (ecartsSource[0].size()) - 1;
        for (int s = 0; s < nb; ++s)
            if (pilotee[static_cast<size_t> (s)] == t)
            {
                const int r = juce::jlimit (0, relatif::nombreReglages - 1, juce::roundToInt (lire (s, versReglage)));
                entrees[static_cast<size_t> (nbEntrees++)] = { ecartsSource[static_cast<size_t> (s)].data(), toursSource[static_cast<size_t> (s)].data(), r };
                debut[static_cast<size_t> (r)] += joue ? ecartsSource[static_cast<size_t> (s)][0] : 0.0f;
                macrosPilotees = macrosPilotees || r >= relatif::rMacro1;
                vitessePilotee = vitessePilotee || r == relatif::rVitesse;
            }
        for (int r = 0; r < relatif::nombreReglages; ++r)
            ecartAffiche[static_cast<size_t> (t)][static_cast<size_t> (r)].store (debut[static_cast<size_t> (r)], std::memory_order_relaxed);
        const bool estSource = pilotee[static_cast<size_t> (t)] >= 0;

        // Courbe en cours modifiee dans l'editeur : elle joue tout de suite, l'evolution repart d'elle.
        // La seed d'abord : une courbe et sa seed changees ensemble preparent la suite depuis la nouvelle seed.
        if (v.versionSeedAudio != versionSeed[static_cast<size_t> (t)].load (std::memory_order_acquire))
        {
            const juce::SpinLock::ScopedTryLockType essai (verrouPartage);
            if (essai.isLocked())
            {
                v.base = seedPartagee[static_cast<size_t> (t)];
                v.rBase = reglageSeedPartage[static_cast<size_t> (t)];
                v.fBase = familleSeedPartagee[static_cast<size_t> (t)];
                v.baseDessinee = estDessinee (v.base, v.fBase, v.rBase);
                v.versionSeedAudio = versionSeed[static_cast<size_t> (t)].load (std::memory_order_relaxed);
            }
        }
        if (v.versionAudio != version.load (std::memory_order_acquire))
        {
            const juce::SpinLock::ScopedTryLockType essai (verrouPartage);
            if (essai.isLocked())
            {
                // v0.7 : autre famille (bouton, choix dans la liste) : la memoire repart, elle ne melange pas les familles.
                if (famillePartagee[static_cast<size_t> (t)] != v.fJouee)
                    v.memoire.vider();
                v.jouee = courbePartagee[static_cast<size_t> (t)];
                v.rJouee = reglagePartage[static_cast<size_t> (t)];
                v.fJouee = famillePartagee[static_cast<size_t> (t)];
                v.joueeDessinee = estDessinee (v.jouee, v.fJouee, v.rJouee);
                v.joueeEstLaBase = false;
                v.fondu = 1.0;
                v.versionAudio = version.load (std::memory_order_relaxed);
                v.aPublier = true;
                if (lire (t, evolution) > 0.5f && lire (t, verrou) < 0.5f)
                    preparerProchaine (t, cycle, npm, tempsNoires,
                                       v.dernierCycle == std::numeric_limits<int64_t>::min() ? 0.0 : static_cast<double> (v.dernierCycle) * cycle / npm);
                else
                    v.prochaineValide = false;
            }
        }
        if (oublierDemande[static_cast<size_t> (t)].exchange (false, std::memory_order_acq_rel))
            v.memoire.vider();
        if (v.versionEpinglesAudio != versionEpingles[static_cast<size_t> (t)].load (std::memory_order_acquire))
        {
            const juce::SpinLock::ScopedTryLockType essai (verrouPartage);
            if (essai.isLocked())
            {
                v.epingles = epinglesPartagees[static_cast<size_t> (t)];
                v.nbEpingles = nbEpinglesPartagees[static_cast<size_t> (t)];
                v.versionEpinglesAudio = versionEpingles[static_cast<size_t> (t)].load (std::memory_order_relaxed);
            }
        }

        // 0.19 : courbe muette : ce qu'elle pilotait revient au potard, et le potard le pilote a la main (choix Zomban,
        // 0.12.1). Muette des l'ouverture et jamais touchee : elle n'envoie rien. Au de-mute, la courbe reprend.
        const bool muette = ! envoie (t);
        const float potardLu = lire (t, potard) * 0.01f;
        if (charges == 3) // projet rouvert : rien n'a encore ete touche
            v.etaitVu = v.manuel = v.regleArret = false;
        const bool potardBouge = charges == 0 && v.etaitVu && std::abs (potardLu - v.potardVu) > 1.0e-6f;
        v.manuel = muette && (v.manuel || potardBouge || (v.etaitVu && ! v.etaitMuette));
        v.etaitVu = true;
        v.etaitMuette = muette;
        v.potardVu = potardLu;
        const bool manuelMuet = v.manuel;
        const bool envoi = ! muette || manuelMuet;
        const bool envoiCc = envoi && lire (t, sortieCc) > 0.5f;
        const bool cibleValide = cibleEmplacement[static_cast<size_t> (t)].load (std::memory_order_relaxed) >= 0
                                 && ! hoteTient[static_cast<size_t> (t)].load (std::memory_order_relaxed); // la main tient le potard dans la fenetre du plugin
        if (! cibleValide)
            cleEnvoyee[static_cast<size_t> (t)] = -1;
        const bool modeNote = lire (t, depart) > 0.5f;
        const double pas = noiresParEchantillon / cycle;
        const float fonduJoue = lirePilote (t, fondu);
        const double pasFondu = fonduJoue > 0.0f ? pas / (fonduJoue * 0.01) : 1.0;
        const double cases = cycle / juce::jmax (1.0e-3, caseNoires (t));
        const float swingOnglet = lirePilote (t, PluginProcessor::swing) * 0.01f;
        double position = modeNote ? v.positionNote : (joue ? ppq / cycle : v.phaseLibre);

        v.sortie.reset (sr, lirePilote (t, lissage));
        v.ecartLisse.reset (sr, lirePilote (t, lissage));
        v.decalage.setTarget (lire (t, phase) * 0.01f);
        v.bas.setTarget (lire (t, moins) * 0.01f);
        v.haut.setTarget (lire (t, plus) * 0.01f);
        v.potard.setTarget (potardLu);
        v.amount.setTarget (lire (t, amount) * 0.01f);
        // Nouvelle cible : le potard et la plage viennent de changer pour elle, on ne glisse pas depuis les anciens.
        if (const int cle = cibleEmplacement[static_cast<size_t> (t)].load (std::memory_order_relaxed) * 100000
                            + cibleParametre[static_cast<size_t> (t)].load (std::memory_order_relaxed); cle != v.cleCible)
        {
            v.cleCible = cle;
            v.potard.snap (potardLu);
            v.bas.snap (lire (t, moins) * 0.01f);
            v.haut.snap (lire (t, plus) * 0.01f);
            v.amount.snap (lire (t, amount) * 0.01f);
            v.sortie.snap (relatif::borne (potardLu, 0.0f, 1.0f));
        }
        v.tilt.setTarget (lire (t, tilt) * 0.01f);
        {
            const int rang = rangEco[static_cast<size_t> (t)];
            const auto e = rang >= 0 ? courbes::ecosysteme::etat (typeEco, tours, rang, nbEco, pEcoVie->load() * 0.01f)
                                     : courbes::ecosysteme::Etat {};
            v.energie.setTarget (e.energie);
            v.decalageEco.setTarget (e.decalage);
            energieAffichee[static_cast<size_t> (t)].store (e.energie, std::memory_order_relaxed);
        }
        // Apercu : ou en est la lecture au debut du bloc (a l'arret : ou elle reprendra, si l'hote le dit).
        {
            const double ici = joue ? position : (std::isfinite (ppqHote) && ! modeNote ? ppqHote / cycle : position);
            positionAffichee[static_cast<size_t> (t)].store (ici + static_cast<double> (v.decalage.current()), std::memory_order_relaxed);
            decalageEcoAffiche[static_cast<size_t> (t)].store (v.decalageEco.current(), std::memory_order_relaxed);
        }

        const int numero = juce::jlimit (0, 127, juce::roundToInt (lire (t, cc)));
        const int canalMidi = juce::jlimit (1, 16, juce::roundToInt (lire (t, canal)));
        if (numero != v.numero || canalMidi != v.canal)
        {
            v.numero = numero;
            v.canal = canalMidi;
            v.dernierCc = -1; // nouveau CC ou canal : renvoyer la valeur tout de suite
            v.compteurEnvoi = 0;
        }

        // DAW a l'arret : rien ne joue (pas de CC, pas d'evolution, ecoute muette). Reprise a la lecture.
        if (! joue)
        {
            v.dernierCc = -1;
            v.dernierCycle = std::numeric_limits<int64_t>::min(); // la reprise compte comme un nouveau depart
            v.reprise = true;
            // La prochaine courbe s'affiche deja (evolution allumee pendant l'arret).
            const bool evolue = lire (t, evolution) > 0.5f && lire (t, verrou) < 0.5f;
            if (evolue && ! v.prochaineValide)
                preparerProchaine (t, cycle, npm, tempsNoires, 0.0);
            else if (! evolue && v.prochaineValide)
            {
                v.prochaineValide = false;
                v.aPublier = true;
            }
            if (v.aPublier)
                publier (t);
            ccAffiche[static_cast<size_t> (t)].store (-1, std::memory_order_relaxed);
            // 0.19 : a l'arret, tourner le potard regle directement ce que la courbe pilote.
            v.derive = 0.0;
            v.regleArret = v.regleArret || potardBouge;
            if (v.regleArret)
            {
                v.sortie.setTarget (potardLu);
                for (int i = 0; i < numSamples; ++i)
                {
                    v.valeur = v.sortie.next();
                    if ((i % Hote::tailleTranche) == 0)
                        valeursTranche[static_cast<size_t> (t)][static_cast<size_t> (juce::jmin (i / Hote::tailleTranche, 1023))] = v.valeur;
                }
                valeurAffichee[static_cast<size_t> (t)].store (v.valeur, std::memory_order_relaxed);
                module[static_cast<size_t> (t)] = cibleValide;
            }
            continue;
        }

        v.regleArret = false;
        if (! vitessePilotee)
            v.derive = 0.0;
        // Macros de la famille pilotees : la forme est refaite avec la meme graine quand elles ont vraiment bouge.
        // Une courbe dessinee a la main n'a pas de macros : elle reste telle quelle.
        bool transformee = false;
        const auto refaireForme = [&]
        {
            transformee = macrosPilotees && ! v.joueeDessinee;
            if (! transformee)
            {
                v.transformeeValide = false;
                return;
            }
            auto r = v.rJouee;
            bool bouge = ! v.transformeeValide || v.fTransformee != v.fJouee || v.rTransformee.graine != r.graine;
            for (size_t i = 0; i < r.v.size(); ++i)
            {
                r.v[i] = relatif::borne (r.v[i] + debut[static_cast<size_t> (relatif::rMacro1) + i], 0.0f, 1.0f);
                bouge = bouge || std::abs (r.v[i] - v.rTransformee.v[i]) > 0.004f;
            }
            if (bouge)
            {
                courbes::generer (v.fJouee, r, v.transformee);
                v.rTransformee = r;
                v.fTransformee = v.fJouee;
            }
            v.transformeeValide = true;
        };
        refaireForme();

        int prochaineNote = 0;
        float phaseCourbe = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            if (modeNote && prochaineNote < nbNotes && notes[static_cast<size_t> (prochaineNote)] <= i)
            {
                while (prochaineNote < nbNotes && notes[static_cast<size_t> (prochaineNote)] <= i)
                    ++prochaineNote;
                position = std::floor (position) + 1.0; // une note : la courbe repart du debut (nouveau cycle)
            }

            const double p = position + static_cast<double> (v.decalage.next());
            const auto numeroCycle = static_cast<int64_t> (std::floor (p));
            // Nouveau cycle : on passe au cycle suivant, ou le DAW saute / reboucle (meme dans le cycle en cours,
            // quand la boucle du DAW est plus courte que la courbe).
            const bool premierCycle = v.dernierCycle == std::numeric_limits<int64_t>::min();
            const bool enArriere = ! premierCycle && p < v.derniereP - 0.01;
            // Toutes les N mesures : on verifie aussi a chaque nouvelle tranche, meme au milieu d'une courbe longue.
            const bool nouvelleTranche = parMesures && ! premierCycle
                                         && static_cast<int64_t> (std::floor (p * cycle / npm / blocMesures + 1.0e-6)) != v.dernierePeriode;
            const int indice = juce::jmin (i, dernierIndice);
            const bool nouveauTour = numeroCycle != v.dernierCycle || enArriere;
            if (nouveauTour || nouvelleTranche)
            {
                const bool saut = ! premierCycle && numeroCycle != v.dernierCycle + 1;
                if (premierCycle || enArriere || (saut && numeroCycle != v.dernierCycle))
                    v.derive = 0.0; // depart ou saut du DAW : la lecture se recale
                v.dernierCycle = numeroCycle;
                const auto generation = v.changements;
                surCycle (t, p, saut, cycle, npm, tempsNoires + noiresParEchantillon * i);
                if (v.changements != generation)
                    refaireForme();
            }
            v.derniereP = p;

            // 0.19 : ce que les autres courbes ajoutent aux reglages de celle-ci, a cet instant.
            std::array<float, relatif::nombreReglages> ajout {};
            for (int e = 0; e < nbEntrees; ++e)
            {
                const auto& en = entrees[static_cast<size_t> (e)];
                ajout[static_cast<size_t> (en.reglage)] += en.ecarts[indice];
                if (en.reglage == relatif::rVitesse && en.tours[indice] != 0)
                    v.derive = 0.0; // la courbe qui pilote la vitesse recommence : celle-ci retombe sur la grille
            }
            double pLue = p + static_cast<double> (v.decalageEco.next()); // synchronisation : lecture decalee
            if (nbEntrees > 0)
            {
                // Vitesse et decalage ne changent que la lecture : les cycles (et l'evolution) restent au tempo.
                const float dec = v.decalage.current();
                pLue += v.derive + static_cast<double> (relatif::borne (dec + ajout[relatif::rDecalage], 0.0f, 1.0f) - dec);
                if (vitessePilotee)
                    v.derive += pas * (static_cast<double> (relatif::vitesse (ajout[relatif::rVitesse])) - 1.0);
            }
            const float energieEco = v.energie.next();
            // v1.0 : densite : une courbe qui s'efface tient chaque valeur plus longtemps (moins de mouvements).
            if (const double tenue = densiteEco * (1.0f - energieEco) * 0.25; tenue > 0.004)
                pLue = std::floor (pLue / tenue) * tenue;
            phaseCourbe = courbes::swinguer (static_cast<float> (pLue - std::floor (pLue)), cases, swingOnglet);
            float brut = (transformee ? v.transformee : v.jouee).valeur (phaseCourbe);
            if (v.fondu < 1.0)
            {
                // Fondu : on glisse de l'ancienne courbe vers la nouvelle (en douceur, courbe en S).
                const float w = static_cast<float> (v.fondu * v.fondu * (3.0 - 2.0 * v.fondu));
                brut = v.ancienne.valeur (phaseCourbe) + (brut - v.ancienne.valeur (phaseCourbe)) * w;
                v.fondu = juce::jmin (1.0, v.fondu + pasFondu);
            }
            brut = courbes::tilter (brut, relatif::borne (v.tilt.next() + 2.0f * ajout[relatif::rTilt], -1.0f, 1.0f));
            // Cosmogony : energie 50 % = courbe telle quelle ; plus haut elle s'ouvre, plus bas elle se retire vers le potard.
            // Ecosysteme : pareil, une courbe qui s'efface revient au potard.
            const float gain = energieEco * (cosmoF0 + (cosmoF1 - cosmoF0) * static_cast<float> (i) / static_cast<float> (juce::jmax (1, numSamples)));
            const float lo = relatif::borne (v.bas.next() + 2.0f * ajout[relatif::rMinimum], -1.0f, 1.0f);
            const float hi = relatif::borne (v.haut.next() + 2.0f * ajout[relatif::rMaximum], -1.0f, 1.0f);
            const float dose = relatif::borne (v.amount.next() + ajout[relatif::rAmount], 0.0f, 1.0f);
            const float centre = relatif::borne (v.potard.next() + ajout[relatif::rPotard], 0.0f, 1.0f);
            const float ecart = muette ? 0.0f : relatif::ecart (brut, lo, hi, dose, gain);
            if (estSource)
            {
                v.ecartLisse.setTarget (std::isfinite (ecart) ? ecart : 0.0f);
                ecartsSource[static_cast<size_t> (t)][static_cast<size_t> (indice)] = v.ecartLisse.next();
                toursSource[static_cast<size_t> (t)][static_cast<size_t> (indice)] = nouveauTour ? 1 : 0;
            }
            v.sortie.setTarget (relais[static_cast<size_t> (t)].load (std::memory_order_relaxed)
                                    ? juce::jlimit (0.0f, 1.0f, pSortieBrut[static_cast<size_t> (t)]->load()) // une prise de Cosmogony
                                    : relatif::borne (centre + ecart, 0.0f, 1.0f));
            v.valeur = v.sortie.next();
            if (! std::isfinite (v.valeur))
            {
                v.valeur = 0.0f;
                v.sortie.snap (0.0f);
            }

            if ((i % Hote::tailleTranche) == 0)
                valeursTranche[static_cast<size_t> (t)][static_cast<size_t> (juce::jmin (i / Hote::tailleTranche, 1023))] = v.valeur;
            if ((i % pasEnvoi) == 0)
                pousserTrace (t, tempsNoires + noiresParEchantillon * i, v.valeur, energieEco);

            if (envoiCc && --v.compteurEnvoi <= 0)
            {
                v.compteurEnvoi = pasEnvoi;
                const int valeurCc = juce::jlimit (0, 127, juce::roundToInt (v.valeur * 127.0f));
                if (valeurCc != v.dernierCc)
                {
                    midi.addEvent (juce::MidiMessage::controllerEvent (canalMidi, numero, valeurCc), i);
                    v.dernierCc = valeurCc;
                }
            }

            // Ecoute : un son test dont le volume suit la courbe de l'onglet affiche.
            if (t == ongletEcoute)
            {
                ton.setTarget (envoi ? v.valeur : 0.0f);
                const float volume = ton.next();
                const float e = ecoute.next();
                if (e > 0.0f)
                {
                    const float s = static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * phaseTon)) * 0.3f * e * volume;
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        buffer.getWritePointer (ch)[i] = s;
                }
                phaseTon += 220.0 / sr;
                if (phaseTon >= 1.0)
                    phaseTon -= 1.0;
            }
            position += pas;
        }
        deriveAffichee[static_cast<size_t> (t)].store (v.derive, std::memory_order_relaxed);
        if (! envoiCc)
            v.dernierCc = -1; // a la reprise (dé-mute), renvoyer la valeur tout de suite
        module[static_cast<size_t> (t)] = envoi && cibleValide;

        if (modeNote)
            v.positionNote = position;
        else
            v.phaseLibre = position - std::floor (position);
        if (v.aPublier)
            publier (t);
        phaseAffichee[static_cast<size_t> (t)].store (phaseCourbe, std::memory_order_relaxed);
        valeurAffichee[static_cast<size_t> (t)].store (v.valeur, std::memory_order_relaxed);
        ccAffiche[static_cast<size_t> (t)].store (envoiCc ? v.dernierCc : -1, std::memory_order_relaxed);
    }
    if (joue)
        tempsNoires += noiresParEchantillon * numSamples;
    if (! std::isfinite (tempsNoires))
        tempsNoires = 0.0; // 0.14.3 : jamais une horloge non finie (le dessin en dependait)

    // v1.0 : sorties automatisables : le DAW voit la valeur jouee de chaque courbe (a enregistrer en automation).
    if (joue && sortiesAutomatisables.load (std::memory_order_relaxed))
        for (int t = 0; t < nb; ++t)
            if (auto* q = pSorties[static_cast<size_t> (t)]; q != nullptr && envoie (t) && ! relais[static_cast<size_t> (t)].load (std::memory_order_relaxed))
            {
                const float v = juce::jlimit (0.0f, 1.0f, voix[static_cast<size_t> (t)].valeur);
                if (std::abs (v - derniereSortie[static_cast<size_t> (t)]) > 1.0f / 512.0f)
                {
                    derniereSortie[static_cast<size_t> (t)] = v;
                    q->setValueNotifyingHost (v);
                }
            }

    // Chaine hebergee : par tranches de 64 echantillons, chaque reglage mappe recoit la valeur de sa courbe.
    Hote::Session chaine (hote);
    if (chaine.active())
    {
        for (int debut = 0; debut < numSamples; debut += Hote::tailleTranche)
        {
            const int n = juce::jmin (Hote::tailleTranche, numSamples - debut);
            const int k = juce::jmin (debut / Hote::tailleTranche, 1023);
            for (int t = 0; t < nb; ++t)
            {
                if (! module[static_cast<size_t> (t)])
                    continue;
                // 0.9.1 : valeur toujours finie et dans 0..1, et envoyee seulement quand elle change
                // (moins d'appels au plugin heberge : plantage signale avec Tension + synthes Arturia).
                float valeur = valeursTranche[static_cast<size_t> (t)][static_cast<size_t> (k)];
                valeur = std::isfinite (valeur) ? juce::jlimit (0.0f, 1.0f, valeur) : 0.0f;
                const int emplacement = cibleEmplacement[static_cast<size_t> (t)].load (std::memory_order_relaxed);
                const int parametre = cibleParametre[static_cast<size_t> (t)].load (std::memory_order_relaxed);
                const int cle = emplacement * 100000 + parametre;
                if (cle == cleEnvoyee[static_cast<size_t> (t)] && std::abs (valeur - derniereEnvoyee[static_cast<size_t> (t)]) < 1.0e-5f)
                    continue;
                if (auto* q = chaine.parametre (emplacement, parametre))
                {
                    q->setValue (valeur);
                    derniereEnvoyee[static_cast<size_t> (t)] = valeur;
                    cleEnvoyee[static_cast<size_t> (t)] = cle;
                }
            }
            chaine.traiter (buffer, debut, n, midiEntree, positionBloc, sr, variante::fx);
        }
    }
}

//==============================================================================
void PluginProcessor::pousserTrace (int t, double temps, float valeur, float energie) noexcept
{
    auto& f = traces[static_cast<size_t> (t)];
    const auto scope = f.fifo.write (1);
    if (scope.blockSize1 > 0)
        f.points[static_cast<size_t> (scope.startIndex1)] = { temps, valeur, energie };
    else if (scope.blockSize2 > 0)
        f.points[static_cast<size_t> (scope.startIndex2)] = { temps, valeur };
}

int PluginProcessor::lireTrace (int t, Trace* dest, int maxi) noexcept
{
    auto& f = traces[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
    const auto scope = f.fifo.read (juce::jmin (maxi, f.fifo.getNumReady()));
    int n = 0;
    for (int i = 0; i < scope.blockSize1; ++i)
        dest[n++] = f.points[static_cast<size_t> (scope.startIndex1 + i)];
    for (int i = 0; i < scope.blockSize2; ++i)
        dest[n++] = f.points[static_cast<size_t> (scope.startIndex2 + i)];
    return n;
}

double PluginProcessor::dureeGeneration (int t) const
{
    const double npm = noiresParMesure.load();
    if (pRythme->load() > 0.5f)
    {
        if (const float co = cycleOrbiter.load (std::memory_order_relaxed); co > 0.0f)
            return (double) co; // 0.14 : calee sur la grille de l'Orbiter suivi
        const auto& liste = mesuresEvolution();
        const int index = juce::jlimit (0, static_cast<int> (liste.size()) - 1, juce::roundToInt (pMesures->load()));
        return liste[static_cast<size_t> (index)].second * npm;
    }
    int n = 1;
    lireEvolution (t, lire (t, lie) > 0.5f, n);
    return cycleNoires (t, npm) * n;
}

//==============================================================================
PluginProcessor::Cible PluginProcessor::getCible (int t) const noexcept
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    return { cibleEmplacement[static_cast<size_t> (t)].load(), cibleParametre[static_cast<size_t> (t)].load() };
}

void PluginProcessor::setCible (int t, int e, int q)
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    const bool valide = e >= 0 && q >= 0;
    if (hoteTient[static_cast<size_t> (t)].exchange (false))
        tenirMain (t, false); // la main tenait l'ancien reglage dans la fenetre du plugin
    // Le parametre d'abord a -1 : le fil audio ne voit jamais un melange de l'ancienne et de la nouvelle cible.
    cibleEmplacement[static_cast<size_t> (t)] = -1;
    cibleParametre[static_cast<size_t> (t)] = valide ? q : -1;
    cibleEmplacement[static_cast<size_t> (t)] = valide ? e : -1;
    const juce::ScopedLock sl (verrouInterface);
    nomsCibles[static_cast<size_t> (t)] = valide ? hote.nomParametre (e, q) + " (" + hote.nom (e) + ")" : juce::String();
}

//== 0.19 : courbes relatives au potard, courbes qui pilotent une autre courbe (fil de l'interface) =================
float PluginProcessor::lirePilote (int t, int champ) const noexcept
{
    int r = -1;
    switch (champ)
    {
        case swing: r = relatif::rSwing; break;
        case lissage: r = relatif::rLissage; break;
        case fondu: r = relatif::rFondu; break;
        case couplage: r = relatif::rCouplage; break;
        case grain: r = relatif::rGrain; break;
        case coherence: r = relatif::rCoherence; break;
        default: break;
    }
    const float v = lire (t, champ);
    const float e = r >= 0 ? ecartDebut[static_cast<size_t> (t)][static_cast<size_t> (r)] : 0.0f;
    if (e == 0.0f)
        return v;
    // L'ecart est une part de la course du reglage. Lissage : 0 a 200 ms, course en carre (voir createLayout).
    if (champ == lissage)
    {
        const float n = relatif::borne (std::sqrt (juce::jmax (0.0f, v) / 200.0f) + e, 0.0f, 1.0f);
        return 200.0f * n * n;
    }
    const float maxi = champ == swing ? 75.0f : champ == fondu ? 200.0f : 100.0f;
    return relatif::borne (v + e * maxi, 0.0f, maxi);
}

void PluginProcessor::regler (int t, const char* base, float v)
{
    if (auto* q = param (t, base))
    {
        const float n = q->convertTo0to1 (v);
        if (std::abs (q->getValue() - n) > 1.0e-7f)
            q->setValueNotifyingHost (n);
    }
}

void PluginProcessor::poserPlage (int t, float position)
{
    // De la marge de chaque cote ; pres d'un bord, tout du cote libre.
    regler (t, "moins", position < 0.25f ? 0.0f : position > 0.75f ? -100.0f : -50.0f);
    regler (t, "plus", position < 0.25f ? 100.0f : position > 0.75f ? 0.0f : 50.0f);
    regler (t, "amount", 50.0f);
}

bool PluginProcessor::plageNeuve (int t) const
{
    for (auto* base : { "moins", "plus", "amount" })
        if (auto* q = param (t, base))
            if (std::abs (q->getValue() - q->getDefaultValue()) > 1.0e-4f)
                return false;
    return true;
}

PluginProcessor::Liaison PluginProcessor::getLiaison (int t) const
{
    const int k = juce::roundToInt (valeur (t, "vers")) - 1, nb = nbCourbes.load();
    if (t < 0 || t >= nb || k < 0 || k >= nb || k == t)
        return {};
    return { k, juce::jlimit (0, relatif::nombreReglages - 1, juce::roundToInt (valeur (t, "vers_reglage"))) };
}

bool PluginProcessor::peutPiloter (int source, int courbe) const
{
    const int nb = nbCourbes.load();
    if (source < 0 || courbe < 0 || source >= nb || courbe >= nb || source == courbe)
        return false;
    std::array<int, nombreOnglets> l;
    for (int t = 0; t < nombreOnglets; ++t)
        l[static_cast<size_t> (t)] = getLiaison (t).courbe;
    l[static_cast<size_t> (source)] = courbe;
    return ! relatif::ferme (l, source);
}

int PluginProcessor::piloter (int courbe, int reglage, int source)
{
    const int nb = nbCourbes.load();
    if (courbe < 0 || courbe >= nb || reglage < 0 || reglage >= relatif::nombreReglages)
        return -1;
    if (source < 0)
    {
        for (int t = 0; t < nb; ++t)
            if (const auto l = getLiaison (t); l.courbe == courbe && l.reglage == reglage)
                return t; // deja pilote : on montre sa courbe
        // Une courbe qui ne sert encore a rien, sinon une nouvelle.
        for (int t = 0; t < nb && source < 0; ++t)
            if (! getCible (t).valide() && ! getLiaison (t).valide() && valeur (t, "sortie_cc") < 0.5f && peutPiloter (t, courbe))
                source = t;
        if (source < 0)
            source = ajouterCourbe();
    }
    if (! peutPiloter (source, courbe))
        return -1;
    const bool neuve = plageNeuve (source);
    oublierCible (source);
    regler (source, "vers_reglage", static_cast<float> (reglage));
    regler (source, "vers", static_cast<float> (courbe + 1));
    if (neuve)
        poserPlage (source, positionReglage (courbe, reglage));
    return source;
}

void PluginProcessor::retirerLiaison (int t) { regler (t, "vers", 0.0f); }

float PluginProcessor::positionReglage (int t, int reglage) const
{
    static constexpr const char* bases[] = { "amount", nullptr, "potard", "moins", "plus", "phase", "tilt", "swing", "lissage", "fondu",
                                             "couplage", "grain", "coherence" };
    if (reglage >= relatif::rMacro1)
        return getReglage (t).v[static_cast<size_t> (juce::jlimit (0, 3, reglage - relatif::rMacro1))];
    const char* base = bases[juce::jlimit (0, relatif::rMacro1 - 1, reglage)];
    auto* q = base != nullptr ? param (t, base) : nullptr;
    return q != nullptr ? q->getValue() : 0.5f; // vitesse : x1 au milieu
}

juce::String PluginProcessor::nomReglageCourbe (int t, int reglage) const
{
    if (reglage >= relatif::rMacro1 && reglage < relatif::nombreReglages)
        return juce::String::fromUTF8 (courbes::infoFamille (getFamille (t)).reglages[reglage - relatif::rMacro1]);
    return juce::String::fromUTF8 (relatif::nomReglage (reglage));
}

juce::String PluginProcessor::nomPilote (int t) const
{
    const auto l = getLiaison (t);
    return l.valide() ? nomReglageCourbe (l.courbe, l.reglage) + " de la courbe " + juce::String (l.courbe + 1) : nomCible (t);
}

void PluginProcessor::potardTourne (int e, int q, float v)
{
    for (int t = 0; t < nbCourbes.load(); ++t)
        if (const auto c = getCible (t); c.emplacement == e && c.parametre == q)
        {
            priseHote[static_cast<size_t> (t)] = { e, q };
            hoteTient[static_cast<size_t> (t)] = true;
            if (auto* p = param (t, "potard"))
            {
                if (! mainTenue[static_cast<size_t> (t)].exchange (true))
                    p->beginChangeGesture();
                p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
            }
        }
}

void PluginProcessor::potardLache (int e, int q)
{
    for (int t = 0; t < nombreOnglets; ++t)
        if (priseHote[static_cast<size_t> (t)] == std::pair<int, int> (e, q) && hoteTient[static_cast<size_t> (t)].exchange (false))
            tenirMain (t, false);
}

void PluginProcessor::oublierCibles (int e)
{
    for (int t = 0; t < nombreOnglets; ++t)
        if (cibleEmplacement[static_cast<size_t> (t)].load() == e)
            oublierCible (t);
}

juce::String PluginProcessor::nomCible (int t) const
{
    const juce::ScopedLock sl (verrouInterface);
    return nomsCibles[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

int PluginProcessor::mapper (int e, int q)
{
    const int nb = nbCourbes.load();
    for (int t = 0; t < nb; ++t)
        if (cibleEmplacement[static_cast<size_t> (t)].load() == e && cibleParametre[static_cast<size_t> (t)].load() == q)
            return t; // deja mappe : on montre sa courbe
    int choix = -1;
    const int affichee = ongletAffiche.load();
    const auto libre = [this] (int t) { return cibleEmplacement[static_cast<size_t> (t)].load() < 0 && ! getLiaison (t).valide(); };
    if (affichee < nb && libre (affichee))
        choix = affichee;
    for (int t = 0; t < nb && choix < 0; ++t)
        if (libre (t))
            choix = t;
    if (choix < 0)
        choix = ajouterCourbe();
    if (choix < 0)
        return -1;
    // 0.19 : la courbe bouge autour de la position du potard qu'on vient de toucher. Regle avant de brancher : pas de saut.
    retirerLiaison (choix);
    if (auto* inst = hote.instance (e))
        if (const auto& ps = inst->getParameters(); q >= 0 && q < ps.size())
        {
            const float ici = juce::jlimit (0.0f, 1.0f, ps[q]->getValue());
            if (plageNeuve (choix))
                poserPlage (choix, ici);
            regler (choix, "potard", ici * 100.0f);
        }
    setCible (choix, e, q);
    return choix;
}

void PluginProcessor::reglerParDefaut (int t)
{
    for (int c = 0; c < nombreChamps; ++c)
        if (auto* q = apvts.getParameter (id (t, nomParametreOnglet (c))))
            q->setValueNotifyingHost (q->getDefaultValue());
    for (int c = 0; c < evo::total; ++c)
        evoPropre[static_cast<size_t> (t)][static_cast<size_t> (c)] = defautEvo (c);
    for (auto& s : soloPropre[static_cast<size_t> (t)])
        s = false;
    visible[static_cast<size_t> (t)] = true;
    oublierCible (t);
    {
        const juce::ScopedLock sl (verrouInterface);
        seedsStockees[static_cast<size_t> (t)].clear();
        nbEpinglesInterface[static_cast<size_t> (t)] = 0;
        partagerEpingles (t);
    }
    oublierDemande[static_cast<size_t> (t)] = true;
    reglerSortieParDefaut (t);
}

void PluginProcessor::reglerSortieParDefaut (int t)
{
    const auto regler = [this] (const juce::String& pid, float v)
    {
        if (auto* q = apvts.getParameter (pid))
            q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    regler (id (t, "cc"), static_cast<float> (juce::jmin (127, preferences::premierCc() + t)));
    regler (id (t, "canal"), static_cast<float> (preferences::canalDefaut()));
}

//== v1.0 : export MIDI =========================================================================
namespace
{
/** Tete de lecture d'un rendu hors temps reel : en lecture, a la position voulue. */
struct TeteExport final : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0, npm = 4.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (true);
        p.setBpm (bpm);
        p.setPpqPosition (ppq);
        p.setTimeInSeconds (ppq * 60.0 / bpm);
        p.setTimeSignature (TimeSignature { juce::jmax (1, juce::roundToInt (npm * 2.0)), 8 });
        return p;
    }
};
} // namespace

juce::Array<juce::File> PluginProcessor::exporterMidi (const juce::File& dossier, int generations, bool parCourbe)
{
    // Rendu deterministe : une copie de Courbes (sans la chaine hebergee) joue depuis le debut du morceau,
    // toutes ses courbes envoyant leur CC ; on releve les CC. Meme suite qu'a l'ecoute depuis le debut.
    auto copie = std::make_unique<PluginProcessor>();
    copie->lireEtat (ecrireEtat (true), false, false);
    const int nb = copie->getNbCourbes();
    std::array<int, nombreOnglets> numeros {}, canaux {};
    for (int t = 0; t < nb; ++t)
    {
        // 0.19 : une courbe qui ne fait que piloter une autre courbe n'a rien a exporter.
        if (auto* q = copie->apvts.getParameter (id (t, "sortie_cc")); q != nullptr && ! copie->getLiaison (t).valide())
            q->setValueNotifyingHost (1.0f);
        numeros[static_cast<size_t> (t)] = juce::roundToInt (copie->valeur (t, "cc"));
        canaux[static_cast<size_t> (t)] = juce::roundToInt (copie->valeur (t, "canal"));
    }
    if (auto* q = copie->apvts.getParameter ("ecoute_on"))
        q->setValueNotifyingHost (0.0f);

    TeteExport tete;
    tete.bpm = juce::jlimit (10.0, 999.0, tempoAffiche.load());
    tete.npm = juce::jlimit (0.5, 32.0, noiresParMesure.load());
    constexpr double frequence = 48000.0;
    constexpr int bloc = 512;
    copie->setPlayHead (&tete);
    copie->setRateAndBufferSizeDetails (frequence, bloc);
    copie->prepareToPlay (frequence, bloc);

    const double duree = juce::jmax (1.0, copie->dureeGeneration (0)) * juce::jlimit (1, 64, generations);
    const double noiresParBloc = bloc * tete.bpm / 60.0 / frequence;
    constexpr int ticks = 960;
    std::array<juce::MidiMessageSequence, nombreOnglets> pistes;
    juce::AudioBuffer<float> audio (2, bloc);
    juce::MidiBuffer midi;
    for (double q = 0.0; q < duree; q += noiresParBloc)
    {
        tete.ppq = q;
        midi.clear();
        copie->processBlock (audio, midi);
        for (const auto meta : midi)
        {
            auto m = meta.getMessage();
            if (! m.isController())
                continue;
            const double temps = q + meta.samplePosition * tete.bpm / 60.0 / frequence;
            if (temps >= duree)
                continue;
            for (int t = 0; t < nb; ++t)
                if (m.getControllerNumber() == numeros[static_cast<size_t> (t)] && m.getChannel() == canaux[static_cast<size_t> (t)])
                {
                    m.setTimeStamp (std::round (temps * ticks));
                    pistes[static_cast<size_t> (t)].addEvent (m);
                    break;
                }
        }
    }
    copie->releaseResources();
    copie->setPlayHead (nullptr);

    const auto nouveauFichier = [&] (const juce::String& nom) -> juce::MidiFile
    {
        juce::ignoreUnused (nom);
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (ticks);
        return mf;
    };
    const auto entete = [&] ()
    {
        juce::MidiMessageSequence s;
        s.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / tete.bpm)), 0.0);
        s.addEvent (juce::MidiMessage::timeSignatureMetaEvent (juce::jmax (1, juce::roundToInt (tete.npm * 2.0)), 8), 0.0);
        return s;
    };
    const auto ecrire = [&] (juce::MidiFile& mf, const juce::File& f) -> bool
    {
        f.deleteFile();
        juce::FileOutputStream sortie (f);
        return sortie.openedOk() && mf.writeTo (sortie);
    };

    juce::Array<juce::File> fichiers;
    bool rien = true;
    for (const auto& p : pistes)
        rien = rien && p.getNumEvents() == 0;
    if (rien || ! dossier.createDirectory())
        return fichiers;
    const auto base = juce::File::createLegalFileName ("Biocycles " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"));
    if (parCourbe)
    {
        for (int t = 0; t < nb; ++t)
        {
            if (pistes[static_cast<size_t> (t)].getNumEvents() == 0)
                continue; // courbe muette : pas de clip vide
            auto mf = nouveauFichier ({});
            auto piste = entete();
            piste.addSequence (pistes[static_cast<size_t> (t)], 0.0);
            piste.updateMatchedPairs();
            mf.addTrack (piste);
            const auto f = dossier.getChildFile (base + " - courbe " + juce::String (t + 1) + ".mid");
            if (ecrire (mf, f))
                fichiers.add (f);
        }
    }
    else
    {
        auto mf = nouveauFichier ({});
        auto piste = entete();
        for (int t = 0; t < nb; ++t)
            piste.addSequence (pistes[static_cast<size_t> (t)], 0.0);
        piste.sort();
        mf.addTrack (piste);
        const auto f = dossier.getChildFile (base + ".mid");
        if (ecrire (mf, f))
            fichiers.add (f);
    }
    return fichiers;
}

//== v0.6 : memoire et roles ====================================================================
void PluginProcessor::partagerEpingles (int t)
{
    {
        const juce::SpinLock::ScopedLockType sl (verrouPartage);
        epinglesPartagees[static_cast<size_t> (t)] = epinglesInterface[static_cast<size_t> (t)];
        nbEpinglesPartagees[static_cast<size_t> (t)] = nbEpinglesInterface[static_cast<size_t> (t)];
    }
    versionEpingles[static_cast<size_t> (t)].fetch_add (1, std::memory_order_release);
}

void PluginProcessor::epingler (int t)
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    courbes::Souvenir sv;
    {
        const juce::SpinLock::ScopedLockType sl (verrouLecture);
        const auto& l = lectureUI[static_cast<size_t> (t)];
        sv.courbe = l.jouee;
        sv.famille = l.familleJouee;
        sv.reglage = l.reglageJouee;
    }
    if (sv.courbe.taille() < 2)
    {
        sv.courbe = getCourbe (t);
        sv.famille = getFamille (t);
        sv.reglage = getReglage (t);
    }
    for (int i = 0; i < sv.courbe.taille(); ++i)
        sv.courbe.point (i).choisi = false;
    sv.dessinee = estDessinee (sv.courbe, sv.famille, sv.reglage);
    const juce::ScopedLock sl (verrouInterface);
    auto& liste = epinglesInterface[static_cast<size_t> (t)];
    auto& nb = nbEpinglesInterface[static_cast<size_t> (t)];
    if (nb >= courbes::maxEpingles)
    {
        for (int i = 0; i < courbes::maxEpingles - 1; ++i)
            liste[static_cast<size_t> (i)] = liste[static_cast<size_t> (i + 1)];
        nb = courbes::maxEpingles - 1;
    }
    liste[static_cast<size_t> (nb++)] = sv;
    partagerEpingles (t);
}

int PluginProcessor::getNbEpingles (int t) const
{
    const juce::ScopedLock sl (verrouInterface);
    return nbEpinglesInterface[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

void PluginProcessor::oublier (int t)
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    {
        const juce::ScopedLock sl (verrouInterface);
        nbEpinglesInterface[static_cast<size_t> (t)] = 0;
        partagerEpingles (t);
    }
    oublierDemande[static_cast<size_t> (t)] = true;
}

bool PluginProcessor::estDessinee (const courbes::Courbe& c, int f, const courbes::Reglage& r) noexcept
{
    courbes::Courbe selonFamille;
    courbes::generer (juce::jlimit (0, courbes::nombreFamilles - 1, f), r, selonFamille);
    return ! selonFamille.memeForme (c);
}

//== v0.7 : parties ; 0.11 : 16 memoires par Galaxie ================================================
bool PluginProcessor::appliquerPartieAudio (int c) noexcept
{
    const juce::SpinLock::ScopedTryLockType essai (verrouPartage);
    if (! essai.isLocked() || c < 0 || c >= nombreParties || ! partiesPartagees[static_cast<size_t> (c)].valide)
        return false;
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto& sv = partiesPartagees[static_cast<size_t> (c)].courbes[static_cast<size_t> (t)];
        if (sv.courbe.taille() < 2)
            continue;
        auto& v = voix[static_cast<size_t> (t)];
        v.jouee = v.base = sv.courbe;
        v.rJouee = v.rBase = sv.reglage;
        v.fJouee = v.fBase = sv.famille;
        v.joueeDessinee = v.baseDessinee = sv.dessinee;
        v.joueeEstLaBase = true;
        v.prochaineValide = false;
        v.memoire.vider();
        v.fondu = 1.0;
        v.aPublier = true;
    }
    partiesAppliquees.fetch_add (1, std::memory_order_release);
    return true;
}

void PluginProcessor::partagerParties()
{
    const int g = juce::jlimit (0, nombreGalaxies - 1, galaxie.load());
    {
        const juce::SpinLock::ScopedLockType sl (verrouPartage);
        for (int c = 0; c < nombreParties; ++c)
            partiesPartagees[static_cast<size_t> (c)] = partiesInterface[static_cast<size_t> (g * nombreParties + c)];
        galaxiePartagee = g;
    }
    ++versionParties;
}

void PluginProcessor::demandesDuFilAudio()
{
    // 0.11 : Cosmogony a arme (ou garde) un snapshot : on prepare la Galaxie pour le fil audio, on range ce qu'il faut.
    if (const int g = galaxieDemandee.exchange (-1); g >= 0)
        setGalaxie (g);
    if (const int gc = gardeDemandee.exchange (-1); gc >= 0)
        enregistrerDans (gc / nombreParties, gc % nombreParties);
    // 0.15 : notes de commande. Varier = le bouton Varier sur la courbe affichee. Garder = dans la memoire choisie, sinon
    // la premiere case vide.
    if (varierDemande.exchange (false))
    {
        const int t = juce::jlimit (0, juce::jmax (0, getNbCourbes() - 1), ongletAffiche.load());
        noterPourAnnuler();
        auto& hasard = juce::Random::getSystemRandom();
        const int f = getFamille (t);
        auto reg = getReglage (t);
        reg.graine = static_cast<uint32_t> (hasard.nextInt (1 << 30)) + 1u;
        for (auto& v : reg.v)
            v = hasard.nextFloat();
        courbes::Courbe c;
        courbes::generer (f, reg, c);
        setCourbe (t, c, f, -1, reg);
        if (valeur (t, "evolution") <= 0.5f) // evolution eteinte : la seed suit la courbe (comme l'editeur)
        {
            Seed sd;
            sd.courbe = c;
            sd.famille = f;
            sd.reglage = reg;
            setSeed (t, sd);
        }
    }
    if (garderDemande.exchange (false))
    {
        int p = getPartie();
        for (int k = 0; p < 0 && k < nombreParties; ++k)
            if (! partieValide (k))
                p = k;
        if (p >= 0)
            enregistrerPartie (p);
    }
    // 0.11 : memoire appliquee par le fil audio (Cosmogony, ancien reglage "partie") : le reglage "memoire" la suit.
    if (const int m = memoireAAfficher.exchange (-1); m >= 0 && m != getPartie())
    {
        memoireIgnoree.store (m + 1);
        if (auto* q = apvts.getParameter ("memoire"))
            q->setValueNotifyingHost (q->convertTo0to1 (static_cast<float> (m + 1)));
    }
}

void PluginProcessor::setGalaxie (int g)
{
    g = juce::jlimit (0, nombreGalaxies - 1, g);
    if (g == galaxie.load())
        return;
    galaxie = g;
    const juce::ScopedLock sl (verrouInterface);
    partagerParties();
}

void PluginProcessor::enregistrerPartie (int p)
{
    p = juce::jlimit (0, nombreParties - 1, p);
    enregistrerDans (getGalaxie(), p);
    // Choisie sans etre rejouee : ce sont deja les courbes jouees.
    memoireIgnoree.store (p + 1);
    allerALaPartie (p);
}

void PluginProcessor::enregistrerDans (int g, int p)
{
    g = juce::jlimit (0, nombreGalaxies - 1, g);
    p = juce::jlimit (0, nombreParties - 1, p);
    Partie partie;
    const int nb = getNbCourbes();
    for (int t = 0; t < nb; ++t)
    {
        auto& sv = partie.courbes[static_cast<size_t> (t)];
        {
            const juce::SpinLock::ScopedLockType sl (verrouLecture);
            const auto& l = lectureUI[static_cast<size_t> (t)];
            sv.courbe = l.jouee;
            sv.famille = l.familleJouee;
            sv.reglage = l.reglageJouee;
        }
        if (sv.courbe.taille() < 2)
        {
            sv.courbe = getCourbe (t);
            sv.famille = getFamille (t);
            sv.reglage = getReglage (t);
        }
        for (int i = 0; i < sv.courbe.taille(); ++i)
            sv.courbe.point (i).choisi = false;
        sv.dessinee = estDessinee (sv.courbe, sv.famille, sv.reglage);
    }
    partie.valide = true;
    {
        const juce::ScopedLock sl (verrouInterface);
        partiesInterface[static_cast<size_t> (g * nombreParties + p)] = partie;
        partagerParties();
    }
}

void PluginProcessor::effacerPartie (int p)
{
    p = juce::jlimit (0, nombreParties - 1, p);
    const juce::ScopedLock sl (verrouInterface);
    partiesInterface[static_cast<size_t> (getGalaxie() * nombreParties + p)] = {};
    partagerParties();
}

bool PluginProcessor::partieValide (int p) const
{
    const juce::ScopedLock sl (verrouInterface);
    return partiesInterface[static_cast<size_t> (getGalaxie() * nombreParties + juce::jlimit (0, nombreParties - 1, p))].valide;
}

void PluginProcessor::allerALaPartie (int p)
{
    if (auto* q = apvts.getParameter ("memoire"))
        q->setValueNotifyingHost (q->convertTo0to1 (static_cast<float> (juce::jlimit (-1, nombreParties - 1, p) + 1)));
    suivrePartie (p); // l'interface suit tout de suite ; le son change au bloc suivant
}

int PluginProcessor::getPartie() const noexcept
{
    return juce::roundToInt (pMemoire->load()) - 1;
}

namespace
{
struct ModeEvolution
{
    const char* nom;
    const char* aide;
    float garder, revenir, varier, intensite;
    int role;       // pour les courbes 2 et suivantes (la 1 reste Libre) ; -1 : Libre pour toutes
    float couplage, grain;
    int zone;       // 0 toute la courbe, 2 dernier quart
};

const ModeEvolution& modeEvolutionNumero (int m)
{
    // Roles : 0 Libre, 1 Unisson, 2 Suiveuse, 3 Reponse, 4 Contraire, 5 Canon, 6 Echo.
    static const ModeEvolution modes[] = {
        { "Stable", "Change rarement et peu : la courbe garde son caractère.", 80, 10, 10, 20, -1, 50, 50, 0 },
        { "Évolutif", "Change souvent, par petites touches, et revient parfois en arrière.", 50, 15, 35, 45, -1, 50, 50, 0 },
        { "Chaotique", "Change à chaque fois, beaucoup, jusqu'au détail.", 0, 5, 95, 85, -1, 50, 80, 0 },
        { "Refrain", "Revient souvent à ses anciennes courbes et aux motifs épinglés, comme un refrain.", 35, 45, 20, 35, -1, 50, 40, 0 },
        { "Fin vivante", "Le début reste fixe, seul le dernier quart varie à chaque génération.", 20, 10, 70, 50, -1, 50, 60, 2 },
        { "Dialogue", "Chaque courbe répond à la précédente une demi-courbe plus tard : question, réponse.", 30, 15, 55, 45, 3, 60, 50, 0 },
        { "Miroir", "Chaque courbe va à l'opposé de la précédente : quand l'une monte, l'autre descend.", 30, 15, 55, 45, 4, 90, 50, 0 },
        { "Canon", "Chaque courbe rejoue ce que la précédente vient de jouer.", 30, 15, 55, 45, 5, 75, 50, 0 },
        { "Meute", "Les courbes suivent la première de loin, chacune avec sa nuance.", 35, 15, 50, 40, 2, 50, 50, 0 },
    };
    return modes[juce::jlimit (0, static_cast<int> (std::size (modes)) - 1, m)];
}
constexpr int nombreModesEvolution = 9;
} // namespace

juce::StringArray PluginProcessor::nomsModesEvolution()
{
    juce::StringArray noms;
    for (int m = 0; m < nombreModesEvolution; ++m)
        noms.add (juce::String::fromUTF8 (modeEvolutionNumero (m).nom));
    return noms;
}

juce::String PluginProcessor::aideModeEvolution (int m)
{
    return juce::String::fromUTF8 (modeEvolutionNumero (m).aide);
}

void PluginProcessor::appliquerModeEvolution (int m)
{
    if (m < 0 || m >= nombreModesEvolution)
        return;
    const auto& mode = modeEvolutionNumero (m);
    const auto regler = [this] (const juce::String& pid, float v)
    {
        if (auto* q = apvts.getParameter (pid))
            q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    const int nb = getNbCourbes();
    for (int t = 0; t < nb; ++t)
    {
        // Les reglages communs et ceux propres a chaque courbe : le mode vaut que la courbe soit liee ou non.
        for (const bool communs : { true, false })
        {
            setEvo (t, communs, evo::garder, mode.garder);
            setEvo (t, communs, evo::revenir, mode.revenir);
            setEvo (t, communs, evo::varier, mode.varier);
            setEvo (t, communs, evo::changer, 0.0f); // la courbe reste dans sa famille
            setEvo (t, communs, evo::intensite, mode.intensite);
        }
        regler (id (t, "evolution"), 1.0f);
        regler (id (t, "role"), t == 0 || mode.role < 0 ? 0.0f : static_cast<float> (mode.role));
        regler (id (t, "reference"), 0.0f); // la precedente
        regler (id (t, "couplage"), mode.couplage);
        regler (id (t, "grain"), mode.grain);
        regler (id (t, "zone"), static_cast<float> (mode.zone));
    }
    modeEvolution = m;
}

void PluginProcessor::evolutionPourTous (bool allumee)
{
    for (int t = 0; t < getNbCourbes(); ++t)
        if (auto* q = apvts.getParameter (id (t, "evolution")))
            q->setValueNotifyingHost (allumee ? 1.0f : 0.0f);
}

//==============================================================================
void PluginProcessor::noterPourAnnuler()
{
    auto texte = ecrireEtat (true).toXmlString();
    if (dernierInstantane.isEmpty())
    {
        dernierInstantane = std::move (texte);
        return;
    }
    if (texte == dernierInstantane)
        return;
    annulations.push_back (std::move (dernierInstantane));
    if (annulations.size() > 60)
        annulations.erase (annulations.begin());
    retablissements.clear();
    dernierInstantane = std::move (texte);
}

bool PluginProcessor::annuler()
{
    noterPourAnnuler();
    if (annulations.empty())
        return false;
    retablissements.push_back (std::move (dernierInstantane));
    const auto texte = std::move (annulations.back());
    annulations.pop_back();
    lireEtat (juce::ValueTree::fromXml (texte), true);
    dernierInstantane = ecrireEtat (true).toXmlString();
    return true;
}

bool PluginProcessor::retablir()
{
    noterPourAnnuler();
    if (retablissements.empty())
        return false;
    annulations.push_back (std::move (dernierInstantane));
    const auto texte = std::move (retablissements.back());
    retablissements.pop_back();
    lireEtat (juce::ValueTree::fromXml (texte), true);
    dernierInstantane = ecrireEtat (true).toXmlString();
    return true;
}

void PluginProcessor::chargerEnsemble (const juce::ValueTree& ensemble, const juce::String& nom)
{
    noterPourAnnuler();
    auto copie = ensemble.createCopy();
    copie.setProperty ("ensemble", true, nullptr);
    const int avant = nbCourbes.load(); // 0.9.2 : on garde le nombre de courbes ouvertes
    lireEtat (copie, false, true);
    nbCourbes = juce::jlimit (1, nombreOnglets, avant);
    for (int t = 0; t < avant; ++t)
        visible[static_cast<size_t> (t)] = true;
    const juce::ScopedLock sl (verrouInterface);
    nomEnsemble = nom;
}

// v1.0 : 40 ensembles de depart, en 5 groupes de 8. Les 7 premiers sont ceux de la 0.7 (memes numeros).
namespace
{
struct CourbeDepart
{
    int famille = 0, membre = 0;
    int role = 0;           // 0 Libre, 1 Unisson, 2 Suiveuse, 3 Reponse, 4 Contraire, 5 Canon, 6 Echo
    float couplage = 50.0f;
    int longueur = -1;      // index dans longueurs() ; -1 : par defaut
    float tilt = 0.0f;
    int zone = 0;           // 0 toute la courbe .. 3 dernier huitieme
};

struct EnsembleDepart
{
    const char* groupe;
    const char* nom;
    int mode = -1;          // mode d'evolution applique d'abord (-1 : aucun)
    int eco = 0;            // 0 aucun, 1 proie-predateur, 2 ronde, 3 synchro, 4 nuee, 5 chaos doux, 6 ressort, 7 contagion, 8 tension
    float cycle = 16.0f, vie = 50.0f, densite = 50.0f;
    std::vector<CourbeDepart> courbes;
};

// Familles : 0 Rampes, 1 Ondes, 2 Harmoniques, 3 Pompes, 4 Enveloppes, 5 Pulsations, 6 Rebonds, 7 Marches, 8 Arpeges,
// 9 Gates, 10 Gates euclidiens, 11 Gates nuances, 12 Hasard lisse, 13 Hasard brutal, 14 Hasard nerveux, 15 Derive,
// 16 Organique, 17 Saccades, 18 Echantillonne, 19 Glisses acides, 20 Glitch.
// Longueurs : 2 = 1/16, 4 = 1/8, 6 = 1/4, 8 = 1/2, 10 = 1 mesure, 12 = 2 mesures, 13 = 4, 14 = 8, 15 = 16 mesures.
const std::vector<EnsembleDepart>& ensemblesDepart()
{
    static const std::vector<EnsembleDepart> liste = {
        // Departs (les 7 de la 0.7, puis un).
        { "Départs", "Départ neutre", -1, 0, 16, 50, 50, { { 0, 0 } } },
        { "Départs", "Question et réponse", -1, 0, 16, 50, 50, { { 1, 0 }, { 16, 2, 3, 60 } } },
        { "Départs", "Fixe, la fin bouge", -1, 0, 16, 50, 50, { { 7, 1, 0, 50, -1, 0, 2 } } },
        { "Départs", "Pompe et contre-pompe", -1, 0, 16, 50, 50, { { 3, 0 }, { 3, 2, 4, 80 } } },
        { "Départs", "Quatuor organique", -1, 0, 16, 50, 50, { { 16, 0 }, { 12, 1, 1, 40 }, { 15, 2, 4, 40 }, { 1, 5, 5, 40 } } },
        { "Départs", "Haut et bas", -1, 0, 16, 50, 50, { { 10, 1, 0, 50, -1, 60 }, { 13, 0, 0, 50, -1, -60 } } },
        { "Départs", "Acide en canon", -1, 0, 16, 50, 50, { { 19, 0 }, { 20, 1, 5, 50, -1, 0, 3 } } },
        { "Départs", "Respiration lente", 0, 0, 16, 50, 50, { { 16, 3, 0, 50, 13 } } },
        // Rythme.
        { "Rythme", "Pompe à la noire", 0, 0, 16, 50, 50, { { 3, 1, 0, 50, 6 } } },
        { "Rythme", "Gates croisés", 1, 0, 16, 50, 50, { { 9, 0, 0, 50, 10 }, { 10, 2, 4, 85, 10 } } },
        { "Rythme", "Euclide à trois", 1, 0, 16, 50, 50, { { 10, 0, 0, 50, 10 }, { 10, 3, 0, 50, 10 }, { 10, 6, 0, 50, 12 } } },
        { "Rythme", "Saccades house", 1, 0, 16, 50, 50, { { 17, 1, 0, 50, 10 }, { 3, 0, 0, 50, 6 } } },
        { "Rythme", "Polyrythme échantillonné", 1, 0, 16, 50, 50, { { 18, 2, 0, 50, 10 }, { 18, 5, 0, 50, 11 } } },
        { "Rythme", "Pulsations qui accélèrent", 0, 0, 16, 50, 50, { { 5, 1, 0, 50, 12 }, { 9, 4, 2, 60, 10 } } },
        { "Rythme", "Arpège et son ombre", 7, 0, 16, 50, 50, { { 8, 0, 0, 50, 10 }, { 8, 3, 5, 75, 10 } } },
        { "Rythme", "Gates qui répondent", 5, 0, 16, 50, 50, { { 11, 0, 0, 50, 10 }, { 11, 4, 3, 60, 10 }, { 9, 2, 3, 60, 10 } } },
        // Lent.
        { "Lent", "Marée", 0, 0, 16, 50, 50, { { 16, 0, 0, 50, 13 }, { 1, 2, 2, 50, 14 } } },
        { "Lent", "Dérive nocturne", 1, 0, 16, 50, 50, { { 15, 0, 0, 50, 13 }, { 15, 4, 0, 50, 14 } } },
        { "Lent", "Brume", 1, 4, 8, 50, 30, { { 12, 0, 0, 50, 13 }, { 12, 3, 0, 50, 13 }, { 12, 6, 0, 50, 13 } } },
        { "Lent", "Houle", 0, 0, 16, 50, 50, { { 2, 1, 0, 50, 13 }, { 2, 5, 4, 70, 13 } } },
        { "Lent", "Aube", 0, 8, 8, 60, 20, { { 0, 1, 0, 50, 14, 30 }, { 16, 2, 0, 50, 13 } } },
        { "Lent", "Lente rotation", 1, 2, 12, 60, 30, { { 1, 0, 0, 50, 13 }, { 1, 3, 0, 50, 13 }, { 1, 6, 0, 50, 13 } } },
        { "Lent", "Fonds marins", 1, 5, 16, 50, 40, { { 16, 4, 0, 50, 14 }, { 15, 2, 0, 50, 13 } } },
        { "Lent", "Veille", 3, 0, 16, 50, 50, { { 4, 2, 0, 50, 13 }, { 16, 5, 6, 50, 14 } } },
        // Ecosystemes : un par ecosysteme, pour l'entendre seul.
        { "Écosystèmes", "Proie et prédateur", 1, 1, 4, 80, 50, { { 16, 0 }, { 3, 1 } } },
        { "Écosystèmes", "Ronde à trois", 1, 2, 4, 75, 50, { { 1, 0 }, { 9, 1 }, { 12, 2 } } },
        { "Écosystèmes", "Synchronisation", 1, 3, 6, 70, 40, { { 1, 1 }, { 1, 4 }, { 1, 6 }, { 2, 2 } } },
        { "Écosystèmes", "Nuée", 1, 4, 4, 70, 50, { { 12, 0 }, { 12, 2 }, { 12, 4 }, { 12, 6 } } },
        { "Écosystèmes", "Chaos doux", 1, 5, 8, 70, 50, { { 16, 0 }, { 15, 1 }, { 18, 2 } } },
        { "Écosystèmes", "Ressort", 1, 6, 2, 80, 40, { { 7, 0 }, { 16, 1 }, { 16, 3 } } },
        { "Écosystèmes", "Contagion", 1, 7, 4, 80, 60, { { 14, 0 }, { 11, 1 }, { 9, 2 }, { 17, 3 } } },
        { "Écosystèmes", "Tension", 1, 8, 4, 85, 70, { { 13, 0 }, { 19, 1 } } },
        // Acide et glitch.
        { "Acide et glitch", "303 nerveuse", 2, 0, 16, 50, 50, { { 19, 2, 0, 50, 10 } } },
        { "Acide et glitch", "Acide qui revient", 3, 0, 16, 50, 50, { { 19, 4, 0, 50, 10 }, { 3, 2, 0, 50, 6 } } },
        { "Acide et glitch", "Glitch et silence", 1, 0, 16, 50, 50, { { 20, 0, 0, 50, 10 }, { 9, 5, 4, 70, 10 } } },
        { "Acide et glitch", "Chaos contrôlé", 2, 5, 8, 50, 60, { { 13, 1, 0, 50, 10 }, { 20, 2, 0, 50, 10 } } },
        { "Acide et glitch", "Hasard en dialogue", 5, 0, 16, 50, 50, { { 13, 0, 0, 50, 10 }, { 13, 3, 3, 60, 10 } } },
        { "Acide et glitch", "Nerfs contagieux", 1, 7, 4, 75, 70, { { 14, 1 }, { 14, 4 }, { 17, 2 } } },
        { "Acide et glitch", "Saccades en miroir", 6, 0, 16, 50, 50, { { 17, 0, 0, 50, 10 }, { 17, 5, 4, 90, 10 } } },
        { "Acide et glitch", "Effondrement", 2, 8, 4, 90, 80, { { 13, 4, 0, 50, 10 }, { 19, 6, 0, 50, 10 }, { 20, 3, 0, 50, 10 } } },
    };
    return liste;
}
} // namespace

juce::StringArray PluginProcessor::nomsEnsemblesUsine()
{
    juce::StringArray noms;
    for (const auto& e : ensemblesDepart())
        noms.add (juce::String::fromUTF8 (e.nom));
    return noms;
}

juce::String PluginProcessor::groupeEnsembleUsine (int i)
{
    const auto& l = ensemblesDepart();
    return i >= 0 && i < static_cast<int> (l.size()) ? juce::String::fromUTF8 (l[static_cast<size_t> (i)].groupe) : juce::String();
}

void PluginProcessor::chargerEnsembleUsine (int i)
{
    const auto& liste = ensemblesDepart();
    if (i < 0 || i >= static_cast<int> (liste.size()))
        return;
    const auto& ens = liste[static_cast<size_t> (i)];
    noterPourAnnuler();
    const int avant = nbCourbes.load(); // 0.9.2 : on garde le nombre de courbes ouvertes (demande Zomban)
    lireEtat (etatInitial.createCopy(), false, true);
    const auto regler = [this] (const juce::String& pid, float v)
    {
        if (auto* q = apvts.getParameter (pid))
            q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    const int k = juce::jmax (1, static_cast<int> (ens.courbes.size()));
    const int nb = juce::jlimit (1, nombreOnglets, avant);
    nbCourbes = nb;
    if (ens.mode >= 0)
        appliquerModeEvolution (ens.mode);
    for (int t = 0; t < nb; ++t)
    {
        if (i == 0)
            break; // Depart neutre : la courbe de depart, sans rien regler
        // Plus de courbes ouvertes que dans l'ensemble : on reprend ses courbes, avec un autre membre de la famille.
        const auto& c = ens.courbes[static_cast<size_t> (t % k)];
        const int m = (c.membre + t / k) % courbes::membresParFamille;
        const auto r = courbes::membre (c.famille, m);
        courbes::Courbe forme;
        courbes::generer (c.famille, r, forme);
        setCourbe (t, forme, c.famille, m, r);
        setSeed (t, { forme, c.famille, r, {} });
        visible[static_cast<size_t> (t)] = true;
        // Les 7 ensembles de la 0.7 allumaient l'evolution partout ; les autres aussi (sauf Depart neutre).
        regler (id (t, "evolution"), i == 0 ? 0.0f : 1.0f);
        if (ens.mode < 0 || c.role != 0)
        {
            regler (id (t, "role"), static_cast<float> (c.role));
            regler (id (t, "couplage"), c.couplage);
        }
        if (c.longueur >= 0)
            regler (id (t, "longueur"), static_cast<float> (c.longueur));
        if (c.tilt != 0.0f)
            regler (id (t, "tilt"), c.tilt);
        if (c.zone != 0)
            regler (id (t, "zone"), static_cast<float> (c.zone));
    }
    regler ("eco_type", static_cast<float> (ens.eco));
    regler ("eco_cycle", ens.cycle);
    regler ("eco_vie", ens.vie);
    regler ("eco_densite", ens.densite);
    for (int t = 0; t < nombreOnglets; ++t)
        regler (id (t, "mute"), 0.0f);
    programmeCourant = i;
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
    const juce::ScopedLock sl (verrouInterface);
    nomEnsemble = juce::String::fromUTF8 (ens.nom);
}

void PluginProcessor::setCurrentProgram (int p)
{
    p = juce::jlimit (0, nombreProgrammes - 1, p);
    // Le DAW redonne souvent le programme en cours en rouvrant un projet : on ne recharge rien dans ce cas.
    if (p == programmeCourant.exchange (p))
        return;
    programmeDemande.store (p);
}

const juce::String PluginProcessor::getProgramName (int p)
{
    const auto usine = nomsEnsemblesUsine();
    if (p >= 0 && p < usine.size())
        return usine[p];
    const int k = p - usine.size();
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        const auto kits = biocycles_presets::mesKits();
        if (k >= 0 && k < (int) kits.size())
            return juce::String::fromUTF8 (kits[(size_t) k].nom.c_str());
    }
    return juce::String::fromUTF8 ("Mes ensembles ") + juce::String (k + 1);
}

bool PluginProcessor::chargerProgramme (int p)
{
    const int usine = nomsEnsemblesUsine().size();
    if (p >= 0 && p < usine)
    {
        chargerEnsembleUsine (p);
        return true;
    }
    const auto kits = biocycles_presets::mesKits();
    const int k = p - usine;
    if (k < 0 || k >= (int) kits.size())
        return false;
    biocycles_presets::charger (*this, kits[(size_t) k]);
    programmeCourant = p;
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
    return true;
}

void PluginProcessor::tenirMain (int t, bool oui)
{
    auto* q = t >= 0 && t < nombreOnglets ? param (t, "potard") : nullptr;
    if (q == nullptr || mainTenue[static_cast<size_t> (t)].exchange (oui) == oui)
        return;
    oui ? q->beginChangeGesture() : q->endChangeGesture();
}

void PluginProcessor::bougerMain (int t, float v)
{
    if (auto* q = t >= 0 && t < nombreOnglets ? param (t, "potard") : nullptr)
        q->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
}

void PluginProcessor::publierScenes()
{
    auto m = std::make_unique<droz::boson::MemoiresPubliees>();
    {
        const juce::ScopedLock sl (verrouInterface);
        for (int g = 0; g < nombreGalaxies; ++g)
            for (int c = 0; c < nombreParties; ++c)
            {
                const auto& pa = partiesInterface[(size_t) (g * nombreParties + c)];
                int n = 0;
                for (const auto& x : pa.courbes)
                    n += x.courbe.taille() > 0 ? 1 : 0;
                const auto nom = juce::String (n) + (n > 1 ? " courbes" : " courbe");
                m->poser (g, c, pa.valide, nom.toRawUTF8());
            }
    }
    m->galaxie = (int8_t) juce::jlimit (0, nombreGalaxies - 1, galaxie.load());
    const int p = getPartie();
    m->caseActive = (int8_t) (p >= 0 && p < nombreParties ? p : -1);
    scenesPubliees.zone->publier (instanceBoson, droz::boson::Source::biocycles, *m, (uint64_t) juce::Time::getMillisecondCounter());
}

void PluginProcessor::journalLien (const juce::String& ligne)
{
    // Quelques lignes, seulement aux changements : de quoi voir ou s'arrete un plantage chez Zomban (Bitwig, Windows).
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Droz").getChildFile ("Journal").getChildFile ("lien.txt");
    if (! f.getParentDirectory().createDirectory())
        return;
    if (f.getSize() > 256 * 1024)
        f.deleteFile();
    f.appendText (juce::Time::getCurrentTime().toString (true, true, true, true) + "  Biocycles  " + ligne + "\n", false, false);
}

void PluginProcessor::chercherOrbiter()
{
    // 0.14 : l'Orbiter de la meme piste (meme nom de piste dans la zone Pistes) ; on signe dans sa case pour qu'il
    // sache qu'un Biocycles le suit (il cache alors ses propres courbes).
    namespace bo = droz::boson;
    const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    char nom[bo::tailleNomPiste] {};
    bo::CaseLien* c = nullptr;
    if ((suitOrbiter.load() || partageCourbes.load()) && nomPiste.zone.lire (instanceBoson, nom))
        c = liens.meneurDeLaPiste (nomPiste.zone, bo::Source::orbiter, nom, ms);
    if (auto* ancien = lienOrbiter.load(); ancien != nullptr && ancien != c
        && ancien->suiveur.load() == (instanceBoson & 0xffffffffffffull))
        ancien->vuSuiveurMs.store (0);
    if (c != nullptr)
    {
        c->suiveur.store (instanceBoson & 0xffffffffffffull);
        c->vuSuiveurMs.store (ms, std::memory_order_release);
    }
    if ((c != nullptr) != orbiterLie.load() || (c != nullptr && c != lienOrbiter.load()))
        journalLien (c != nullptr ? "lie a l'Orbiter " + juce::String::toHexString ((juce::int64) c->meneur.load()) + " (piste " + juce::String::fromUTF8 (nom) + ")"
                                  : juce::String ("delie"));
    lienOrbiter.store (c); // le fil audio ne le suit que si Suivre Orbiter est allume
    orbiterLie.store (c != nullptr && suitOrbiter.load());
    orbiterPartage.store (c != nullptr && partageCourbes.load());
}

//==============================================================================
// 0.17 : les courbes partagees avec l'Orbiter de la piste (droz/courbes_partagees.h). Fil de l'interface.
void PluginProcessor::synchroniserCourbes()
{
    namespace bo = droz::boson;
    const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    if (synchroCourbes == nullptr)
        synchroCourbes = std::make_unique<bo::SynchroCourbes> (bo::SynchroCourbes::Cote::biocycles, instanceBoson, ouvertureMs);
    auto* c = orbiterPartage.load() ? lienOrbiter.load() : nullptr;
    const uint64_t meneur = c != nullptr ? c->meneur.load() : 0;
    if (meneur != meneurCourbes)
        synchroCourbes->oublier(); // un autre Orbiter (ou plus aucun) : la regle du premier ouvert repart
    meneurCourbes = meneur;
    if (meneur == 0)
        return;
    auto* e = zoneCourbes.ensemble (meneur, false, ms); // l'Orbiter ouvre l'ensemble de sa piste
    if (e == nullptr)
        return;
    const auto valeur = [this] (int t, const char* base) { return apvts.getRawParameterValue (id (t, base))->load(); };
    const auto regler = [this] (int t, const char* base, float v) {
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id (t, base))))
        {
            const float n = p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (v));
            if (std::abs (p->getValue() - n) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (n);
                p->endChangeGesture();
            }
        }
    };
    const auto noiresDe = [this] (int index) {
        const auto& d = longueurs()[(size_t) juce::jlimit (0, (int) longueurs().size() - 1, index)];
        return d.noires > 0.0 ? d.noires : d.mesures * 4.0;
    };
    const auto remplir = [&] (bo::JeuCourbes& j) {
        const int nb = juce::jlimit (1, bo::courbesPartagees, nbCourbes.load());
        j = {};
        j.nb = nb;
        for (int t = 0; t < nb; ++t)
        {
            auto& o = j.c[(size_t) t];
            o.cc = juce::jlimit (0, 127, (int) valeur (t, "cc"));
            o.famille = getFamille (t);
            o.membre = getMembre (t);
            o.longueurNoires = (float) noiresDe ((int) valeur (t, "longueur"));
            const auto plage = plageAbsolue (t);
            o.bas = plage.first;
            o.haut = plage.second;
            o.muette = valeur (t, "mute") > 0.5f ? 1 : 0;
            bo::ecrirePoints (getCourbe (t), o);
        }
    };
    const auto appliquer = [&] (const bo::JeuCourbes& j) {
        const int nb = juce::jlimit (1, bo::courbesPartagees, (int) j.nb);
        while (nbCourbes.load() < nb && ajouterCourbe() >= 0) {}
        while (nbCourbes.load() > nb)
            retirerCourbe (nbCourbes.load() - 1);
        for (int t = 0; t < nb; ++t)
        {
            const auto& o = j.c[(size_t) t];
            courbes::Courbe k;
            bo::lirePoints (o, k);
            const bool change = (int) valeur (t, "cc") != (int) o.cc || ! k.memeForme (getCourbe (t));
            regler (t, "cc", (float) juce::jlimit (0, 127, (int) o.cc));
            int meilleure = 0;
            double ecart = 1.0e9;
            for (int i = 0; i < (int) longueurs().size(); ++i)
                if (! longueurs()[(size_t) i].ternaire)
                    if (const double e2 = std::abs (std::log2 (noiresDe (i) / std::max (0.125, (double) o.longueurNoires))); e2 < ecart)
                    {
                        ecart = e2;
                        meilleure = i;
                    }
            regler (t, "longueur", (float) meilleure);
            // 0.19 : le format partage garde une plage absolue : on la remet autour de son milieu, sauf si c'est deja la notre.
            const float bas = juce::jlimit (0.0f, 1.0f, o.bas), haut = juce::jlimit (0.0f, 1.0f, o.haut);
            if (const auto plage = plageAbsolue (t); std::abs (plage.first - bas) > 1.0e-3f || std::abs (plage.second - haut) > 1.0e-3f)
            {
                regler (t, "potard", 50.0f * (bas + haut));
                regler (t, "moins", 50.0f * (bas - haut));
                regler (t, "plus", 50.0f * (haut - bas));
                regler (t, "amount", 100.0f);
            }
            regler (t, "mute", o.muette != 0 ? 1.0f : 0.0f);
            if (change)
                regler (t, "sortie_cc", 1.0f); // une courbe d'Orbiter est une courbe CC : elle doit sortir
            if (k.taille() > 0)
            {
                const int f = juce::jlimit (0, courbes::nombreFamilles - 1, (int) o.famille);
                const auto r = o.membre >= 0 ? courbes::membre (f, (int) o.membre) : getReglage (t);
                setCourbe (t, k, f, (int) o.membre, r);
                setSeed (t, { k, f, r, {} });
            }
        }
        courbesReprises.fetch_add (1);
    };
    synchroCourbes->pas (*e, ms, remplir, appliquer);
}

void PluginProcessor::timerCallback()
{
    chercherOrbiter();
    synchroniserCourbes();
    if (const int p = programmeDemande.exchange (-1); p >= 0)
        chargerProgramme (p);

    // Annuler : un instantane quand quelque chose a change, jamais pendant un geste a la souris.
    if (++tictac % 4 == 0 && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        noterPourAnnuler();

    demandesDuFilAudio();
    if (tictac % 10 == 0)
        publierScenes();
    // Une partie appliquee par le fil audio (automation, bouton) : les copies de l'interface la suivent.
    const int vues = partiesAppliquees.load();
    if (vues == partiesVuesInterface)
        return;
    partiesVuesInterface = vues;
    suivrePartie (getPartie());
}

void PluginProcessor::suivrePartie (int p)
{
    if (p < 0 || p >= nombreParties)
        return;
    Partie partie;
    {
        const juce::ScopedLock sl (verrouInterface);
        partie = partiesInterface[static_cast<size_t> (getGalaxie() * nombreParties + p)];
    }
    if (! partie.valide)
        return;
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto& sv = partie.courbes[static_cast<size_t> (t)];
        if (sv.courbe.taille() < 2 || (getCourbe (t).memeForme (sv.courbe) && getFamille (t) == sv.famille))
            continue;
        // La courbe en cours et la seed deviennent celles de la partie (l'interface les affiche, Revenir y ramene).
        auto seed = getSeed (t);
        seed.courbe = sv.courbe;
        seed.famille = sv.famille;
        seed.reglage = sv.reglage;
        setSeed (t, seed);
        setCourbe (t, sv.courbe, sv.famille, -1, sv.reglage);
    }
}

std::pair<float, float> PluginProcessor::plageAbsolue (int t) const
{
    const float p = valeur (t, "potard") * 0.01f, a = valeur (t, "amount") * 0.01f;
    return { relatif::borne (p + a * valeur (t, "moins") * 0.01f, 0.0f, 1.0f), relatif::borne (p + a * valeur (t, "plus") * 0.01f, 0.0f, 1.0f) };
}

int PluginProcessor::referenceDe (int t, int nb) const noexcept
{
    const int numero = juce::roundToInt (lire (t, reference));
    const int r = numero == 0 ? t - 1 : numero - 1;
    return r >= 0 && r < nb && r != t ? r : -1;
}

int PluginProcessor::ajouterCourbe()
{
    const int t = nbCourbes.load();
    if (t >= nombreOnglets)
        return -1;
    reglerParDefaut (t);
    // Une famille differente de la courbe precedente : on voit tout de suite que c'est une autre courbe.
    const int f = (getFamille (juce::jmax (0, t - 1)) + 3) % courbes::nombreFamilles;
    const auto r = courbes::membre (f, 0);
    courbes::Courbe c;
    courbes::generer (f, r, c);
    setCourbe (t, c, f, 0, r);
    setSeed (t, { c, f, r, {} });
    nbCourbes = t + 1;
    return t;
}

void PluginProcessor::retirerCourbe (int k)
{
    const int nb = nbCourbes.load();
    if (k < 0 || k >= nb)
        return;
    if (nb <= 1)
    {
        reglerParDefaut (0);
        return;
    }
    // Les courbes suivantes prennent la place : reglages, courbe, seed, evolution, cible.
    potardsCharges = 1;
    const juce::ScopeGuard places { [this] { potardsCharges = 2; } };
    nbCourbes = nb - 1; // le fil audio arrete tout de suite la derniere
    // 0.19 : celles qui pilotaient la courbe retiree ne pilotent plus rien ; les autres suivent leur courbe, qui recule d'un rang.
    for (int t = 0; t < nb; ++t)
        if (const int k2 = juce::roundToInt (valeur (t, "vers")) - 1; k2 == k)
            retirerLiaison (t);
        else if (k2 > k)
            regler (t, "vers", static_cast<float> (k2));
    for (int t = k; t < nb - 1; ++t)
    {
        for (int c = 0; c < nombreChamps; ++c)
        {
            auto* dst = apvts.getParameter (id (t, nomParametreOnglet (c)));
            auto* src = apvts.getParameter (id (t + 1, nomParametreOnglet (c)));
            if (dst != nullptr && src != nullptr)
                dst->setValueNotifyingHost (src->getValue());
        }
        setCourbe (t, getCourbe (t + 1), getFamille (t + 1), getMembre (t + 1), getReglage (t + 1));
        setSeed (t, getSeed (t + 1));
        {
            const juce::ScopedLock sl (verrouInterface);
            seedsStockees[static_cast<size_t> (t)] = seedsStockees[static_cast<size_t> (t + 1)];
            epinglesInterface[static_cast<size_t> (t)] = epinglesInterface[static_cast<size_t> (t + 1)];
            nbEpinglesInterface[static_cast<size_t> (t)] = nbEpinglesInterface[static_cast<size_t> (t + 1)];
            partagerEpingles (t);
        }
        oublierDemande[static_cast<size_t> (t)] = true; // la memoire du fil audio ne se deplace pas : elle repart
        for (int c = 0; c < evo::total; ++c)
            evoPropre[static_cast<size_t> (t)][static_cast<size_t> (c)] = evoPropre[static_cast<size_t> (t + 1)][static_cast<size_t> (c)].load();
        for (int f = 0; f < courbes::nombreFamilles; ++f)
            soloPropre[static_cast<size_t> (t)][static_cast<size_t> (f)] = soloPropre[static_cast<size_t> (t + 1)][static_cast<size_t> (f)].load();
        visible[static_cast<size_t> (t)] = visible[static_cast<size_t> (t + 1)].load();
        const auto c = getCible (t + 1);
        setCible (t, c.emplacement, c.parametre);
    }
    reglerParDefaut (nb - 1);
    ongletAffiche = juce::jlimit (0, nb - 2, ongletAffiche.load());
}

void PluginProcessor::changerDeFamille (int t, uint32_t graine)
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    courbes::Hasard h (graine);
    const int actuelle = getFamille (t);
    int f = actuelle;
    while (f == actuelle)
        f = courbes::choix (h.suivant(), courbes::nombreFamilles);
    const int m = courbes::choix (h.suivant(), courbes::membresParFamille);
    auto r = courbes::perturber (courbes::membre (f, m), 0.15f, h);
    courbes::Courbe c;
    courbes::generer (f, r, c);
    setCourbe (t, c, f, m, r);
    setSeed (t, { c, f, r, {} }); // "revenir" ramene dans la nouvelle famille, pas dans l'ancienne
}

//==============================================================================
courbes::Courbe PluginProcessor::getCourbe (int t) const
{
    const juce::ScopedLock sl (verrouInterface);
    return courbeInterface[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

courbes::Reglage PluginProcessor::getReglage (int t) const
{
    const juce::ScopedLock sl (verrouInterface);
    return reglageInterface[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

void PluginProcessor::setCourbe (int t, const courbes::Courbe& c, int f, int m, const courbes::Reglage& r)
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    courbes::Courbe propre = c;
    for (int i = 0; i < propre.taille(); ++i)
        propre.point (i).choisi = false;
    {
        const juce::ScopedLock sl (verrouInterface);
        courbeInterface[static_cast<size_t> (t)] = propre;
        reglageInterface[static_cast<size_t> (t)] = r;
    }
    {
        const juce::SpinLock::ScopedLockType sl (verrouPartage);
        courbePartagee[static_cast<size_t> (t)] = propre;
        reglagePartage[static_cast<size_t> (t)] = r;
        famillePartagee[static_cast<size_t> (t)] = f;
    }
    famille[static_cast<size_t> (t)] = f;
    membre[static_cast<size_t> (t)] = m;
    versionCourbe[static_cast<size_t> (t)].fetch_add (1, std::memory_order_release);
}

void PluginProcessor::getLecture (int t, Lecture& l) const
{
    const juce::SpinLock::ScopedLockType sl (verrouLecture);
    l = lectureUI[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

PluginProcessor::Seed PluginProcessor::getSeed (int t) const
{
    const juce::ScopedLock sl (verrouInterface);
    return seedInterface[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

void PluginProcessor::setSeed (int t, const Seed& s)
{
    t = juce::jlimit (0, nombreOnglets - 1, t);
    Seed propre = s;
    for (int i = 0; i < propre.courbe.taille(); ++i)
        propre.courbe.point (i).choisi = false;
    {
        const juce::ScopedLock sl (verrouInterface);
        seedInterface[static_cast<size_t> (t)] = propre;
    }
    {
        const juce::SpinLock::ScopedLockType sl (verrouPartage);
        seedPartagee[static_cast<size_t> (t)] = propre.courbe;
        reglageSeedPartage[static_cast<size_t> (t)] = propre.reglage;
        familleSeedPartagee[static_cast<size_t> (t)] = propre.famille;
    }
    versionSeed[static_cast<size_t> (t)].fetch_add (1, std::memory_order_release);
}

std::vector<PluginProcessor::Seed> PluginProcessor::getSeedsStockees (int t) const
{
    const juce::ScopedLock sl (verrouInterface);
    return seedsStockees[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
}

void PluginProcessor::stockerSeed (int t, const Seed& s)
{
    const juce::ScopedLock sl (verrouInterface);
    auto& liste = seedsStockees[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
    liste.push_back (s);
    if (liste.size() > 32)
        liste.erase (liste.begin());
}

void PluginProcessor::supprimerSeed (int t, int index)
{
    const juce::ScopedLock sl (verrouInterface);
    auto& liste = seedsStockees[static_cast<size_t> (juce::jlimit (0, nombreOnglets - 1, t))];
    if (index >= 0 && index < static_cast<int> (liste.size()))
        liste.erase (liste.begin() + index);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
void PluginProcessor::updateTrackProperties (const TrackProperties& p)
{
    // Hors fil audio (hote) : le nom de la piste pour Qui ecoute de Cosmogony
    if (const auto nom = p.name.value_or (juce::String()); nom.isNotEmpty())
        nomPiste.zone.poser (instanceBoson, droz::boson::Source::biocycles, nom.toRawUTF8(), (uint64_t) juce::Time::getMillisecondCounter());
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto etat = ecrireEtat (false);
    // 0.12 : les prises du looper de Cosmogony retrouvent cette instance (hexa : int64 sans perte)
    etat.setProperty ("instance_mappage", juce::String::toHexString ((juce::int64) mappeur.instance()), nullptr);
    if (auto xml = etat.createXml())
        copyXmlToBinary (*xml, destData);
}

juce::ValueTree PluginProcessor::ecrireEtat (bool ensemble)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("aimant", aimant.load(), nullptr);
    state.setProperty ("onglet_affiche", ongletAffiche.load(), nullptr);
    state.setProperty ("graine_evolution", static_cast<juce::int64> (graineEvolution.load()), nullptr);
    state.setProperty ("insectes", insectes.load(), nullptr);
    state.setProperty ("panneau_evolution", panneauEvolution.load(), nullptr);
    state.setProperty ("nb_courbes", nbCourbes.load(), nullptr);
    state.setProperty ("programme", programmeCourant.load(), nullptr);
    state.setProperty ("galaxie", galaxie.load(), nullptr);
    state.setProperty ("suivre_snapshots", suivreSnapshots.load(), nullptr);
    state.setProperty ("canal_commandes", canalCommandes.load(), nullptr);
    state.setProperty ("mode_evolution", modeEvolution.load(), nullptr);
    state.setProperty ("iterations_visibles", iterationsVisibles.load(), nullptr);
    state.setProperty ("sorties_auto", sortiesAutomatisables.load(), nullptr);
    state.setProperty ("suit_cosmogony", suitEnergie.load(), nullptr);
    state.setProperty ("suit_orbiter_2", suitOrbiter.load(), nullptr);
    state.setProperty ("partage_courbes", partageCourbes.load(), nullptr);
    state.setProperty ("tiroirs", tiroirs.load(), nullptr);
    {
        juce::String solos;
        for (int f = 0; f < courbes::nombreFamilles; ++f)
            solos << (soloCommun[static_cast<size_t> (f)].load() ? "1" : "0");
        state.setProperty ("solos", solos, nullptr);
    }

    for (int i = state.getNumChildren(); --i >= 0;)
        if (state.getChild (i).hasType ("COURBE") || state.getChild (i).hasType ("EVOLUTION") || state.getChild (i).hasType ("SEED")
            || state.getChild (i).hasType ("CIBLE") || state.getChild (i).hasType ("CHAINE") || state.getChild (i).hasType ("EPINGLE")
            || state.getChild (i).hasType ("PARTIE"))
            state.removeChild (i, nullptr);

    if (ensemble)
    {
        // Un ensemble garde les courbes et leurs reglages, pas la chaine hebergee ni la fenetre.
        state.setProperty ("ensemble", true, nullptr);
        for (auto* nom : { "largeur", "hauteur", "onglet_affiche", "panneau_evolution", "insectes", "aimant", "iterations_visibles" })
            state.removeProperty (nom, nullptr);
        // Les sorties automatisables bougent toutes seules pendant la lecture : ni dans un ensemble, ni dans l'annulation.
        state.removeProperty ("sorties_auto", nullptr);
        state.removeProperty ("suit_cosmogony", nullptr);
        state.removeProperty ("suit_orbiter", nullptr);
        state.removeProperty ("suit_orbiter_2", nullptr);
        state.removeProperty ("partage_courbes", nullptr);
        state.removeProperty ("tiroirs", nullptr);
        for (int i = state.getNumChildren(); --i >= 0;)
            if (state.getChild (i).getProperty ("id").toString().startsWith ("sortie_"))
                state.removeChild (i, nullptr);
    }
    else
    {
        state.appendChild (hote.versArbre(), nullptr);
        state.setProperty ("nom_ensemble", getNomEnsemble(), nullptr);
    }
    {
        const juce::ScopedLock sl (verrouInterface);
        for (int i = 0; i < nombreGalaxies * nombreParties; ++i)
        {
            const auto& partie = partiesInterface[static_cast<size_t> (i)];
            if (! partie.valide)
                continue;
            for (int t = 0; t < nombreOnglets; ++t)
            {
                const auto& sv = partie.courbes[static_cast<size_t> (t)];
                juce::ValueTree a ("PARTIE");
                a.setProperty ("galaxie", i / nombreParties, nullptr); // 0.11 (absent : Galaxie 1)
                a.setProperty ("partie", i % nombreParties, nullptr);
                a.setProperty ("onglet", t, nullptr);
                a.setProperty ("points", courbeVersTexte (sv.courbe), nullptr);
                a.setProperty ("famille", sv.famille, nullptr);
                a.setProperty ("graine", static_cast<juce::int64> (sv.reglage.graine), nullptr);
                a.setProperty ("reglages", reglageVersTexte (sv.reglage), nullptr);
                a.setProperty ("dessinee", sv.dessinee, nullptr);
                state.appendChild (a, nullptr);
            }
        }
        for (int t = 0; t < nombreOnglets; ++t)
            for (int i = 0; i < nbEpinglesInterface[static_cast<size_t> (t)]; ++i)
            {
                juce::ValueTree a ("EPINGLE");
                a.setProperty ("onglet", t, nullptr);
                const auto& sv = epinglesInterface[static_cast<size_t> (t)][static_cast<size_t> (i)];
                a.setProperty ("points", courbeVersTexte (sv.courbe), nullptr);
                a.setProperty ("famille", sv.famille, nullptr);
                a.setProperty ("graine", static_cast<juce::int64> (sv.reglage.graine), nullptr);
                a.setProperty ("reglages", reglageVersTexte (sv.reglage), nullptr);
                a.setProperty ("dessinee", sv.dessinee, nullptr);
                state.appendChild (a, nullptr);
            }
    }
    for (int t = 0; t < nombreOnglets && ! ensemble; ++t)
    {
        const auto c = getCible (t);
        if (! c.valide())
            continue;
        juce::ValueTree a ("CIBLE");
        a.setProperty ("onglet", t, nullptr);
        a.setProperty ("emplacement", c.emplacement, nullptr);
        a.setProperty ("parametre", c.parametre, nullptr);
        a.setProperty ("nom", nomCible (t), nullptr);
        state.appendChild (a, nullptr);
    }

    const auto seedVersArbre = [] (const Seed& s, int t, bool stockee)
    {
        juce::ValueTree a ("SEED");
        a.setProperty ("onglet", t, nullptr);
        a.setProperty ("stockee", stockee, nullptr);
        a.setProperty ("nom", s.nom, nullptr);
        a.setProperty ("points", courbeVersTexte (s.courbe), nullptr);
        a.setProperty ("famille", s.famille, nullptr);
        a.setProperty ("graine", static_cast<juce::int64> (s.reglage.graine), nullptr);
        a.setProperty ("reglages", reglageVersTexte (s.reglage), nullptr);
        return a;
    };
    for (int t = 0; t < nombreOnglets; ++t)
    {
        state.appendChild (seedVersArbre (getSeed (t), t, false), nullptr);
        for (const auto& s : getSeedsStockees (t))
            state.appendChild (seedVersArbre (s, t, true), nullptr);
    }

    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto r = getReglage (t);
        juce::ValueTree courbe ("COURBE");
        courbe.setProperty ("onglet", t, nullptr);
        courbe.setProperty ("points", courbeVersTexte (getCourbe (t)), nullptr);
        courbe.setProperty ("famille", getFamille (t), nullptr);
        courbe.setProperty ("membre", getMembre (t), nullptr);
        courbe.setProperty ("graine", static_cast<juce::int64> (r.graine), nullptr);
        courbe.setProperty ("reglages", reglageVersTexte (r), nullptr);
        state.appendChild (courbe, nullptr);

        juce::ValueTree e ("EVOLUTION");
        e.setProperty ("onglet", t, nullptr);
        juce::StringArray valeurs;
        for (int c = 0; c < evo::total; ++c)
            valeurs.add (juce::String (evoPropre[static_cast<size_t> (t)][static_cast<size_t> (c)].load(), 2));
        e.setProperty ("valeurs", valeurs.joinIntoString (" "), nullptr);
        juce::String solos;
        for (int f = 0; f < courbes::nombreFamilles; ++f)
            solos << (soloPropre[static_cast<size_t> (t)][static_cast<size_t> (f)].load() ? "1" : "0");
        e.setProperty ("solos", solos, nullptr);
        e.setProperty ("visible", visible[static_cast<size_t> (t)].load(), nullptr);
        state.appendChild (e, nullptr);
    }
    return state;
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter
    lireEtat (juce::ValueTree::fromXml (*xml));
    if (const auto inst = xml->getStringAttribute ("instance_mappage"); inst.isNotEmpty())
        mappeur.poserInstance ((uint64_t) inst.getHexValue64());
    {
        const juce::ScopedLock sl (verrouInterface);
        nomEnsemble = xml->getStringAttribute ("nom_ensemble");
    }
    annulations.clear();
    retablissements.clear();
    dernierInstantane = {};
}

void PluginProcessor::lireEtat (juce::ValueTree state, bool annulation, bool garderRoutage)
{
    // Avant de toucher au nombre de courbes ouvertes : qui pilote qui en ce moment (voir garderRoutage plus bas).
    std::array<int, nombreOnglets> pilotees;
    for (int t = 0; t < nombreOnglets; ++t)
        pilotees[static_cast<size_t> (t)] = getLiaison (t).courbe;
    std::array<bool, nombreOnglets> changee {};
    const bool ensemble = static_cast<bool> (state.getProperty ("ensemble", false));
    const int versionLue = static_cast<int> (state.getProperty ("version_etat", 1));
    if (versionLue < 4)
    {
        // v0.4 et avant -> v4 : les courbes jouees restent ouvertes et gardent leur CC (le projet sonne pareil).
        int ouvertes = 1;
        for (int t = 0; t < nombreOnglets; ++t)
        {
            const auto p = state.getChildWithProperty ("id", id (t, "mute"));
            bool vue = t == 0;
            for (const auto& e : state)
                if (e.hasType ("EVOLUTION") && static_cast<int> (e.getProperty ("onglet", -1)) == t)
                    vue = static_cast<bool> (e.getProperty ("visible", t == 0));
            if (vue || (p.isValid() && static_cast<float> (p.getProperty ("value", 1.0f)) < 0.5f))
                ouvertes = t + 1;
            auto sortie = state.getChildWithProperty ("id", id (t, "sortie_cc"));
            if (! sortie.isValid())
            {
                sortie = juce::ValueTree ("PARAM");
                sortie.setProperty ("id", id (t, "sortie_cc"), nullptr);
                state.appendChild (sortie, nullptr);
            }
            sortie.setProperty ("value", 1.0f, nullptr);
        }
        state.setProperty ("nb_courbes", ouvertes, nullptr);
    }
    if (versionLue < 7)
    {
        // 0.18 et avant : plage absolue (min, max). Potard = l'ancien minimum, la course part de lui : le son est le meme.
        const auto poser = [&state] (const juce::String& pid, float v)
        {
            auto e = state.getChildWithProperty ("id", pid);
            if (! e.isValid())
            {
                e = juce::ValueTree ("PARAM");
                e.setProperty ("id", pid, nullptr);
                state.appendChild (e, nullptr);
            }
            e.setProperty ("value", v, nullptr);
        };
        for (int t = 0; t < nombreOnglets; ++t)
        {
            const auto a = state.getChildWithProperty ("id", id (t, "min")), b = state.getChildWithProperty ("id", id (t, "max"));
            float bas = a.isValid() ? static_cast<float> (a.getProperty ("value", 0.0f)) : 0.0f;
            float haut = b.isValid() ? static_cast<float> (b.getProperty ("value", 100.0f)) : 100.0f;
            bas = std::isfinite (bas) ? juce::jlimit (0.0f, 100.0f, bas) : 0.0f;
            haut = std::isfinite (haut) ? juce::jlimit (0.0f, 100.0f, haut) : 100.0f;
            poser (id (t, "potard"), bas);
            poser (id (t, "moins"), 0.0f);
            poser (id (t, "plus"), haut >= bas ? 100.0f : -100.0f);
            poser (id (t, "amount"), std::abs (haut - bas));
            poser (id (t, "vers"), 0.0f);
            for (const auto& vieux : { a, b })
                if (vieux.isValid())
                    state.removeChild (vieux, nullptr);
        }
    }
    nbCourbes = juce::jlimit (1, nombreOnglets, static_cast<int> (state.getProperty ("nb_courbes", 1)));
    galaxie = juce::jlimit (0, nombreGalaxies - 1, static_cast<int> (state.getProperty ("galaxie", 0)));
    if (! garderRoutage)
    {
        suivreSnapshots = static_cast<bool> (state.getProperty ("suivre_snapshots", true));
        // projet d'avant la 0.15 : aucune, pour que ses notes du canal 16 continuent d'aller au synthe
        canalCommandes = juce::jlimit (0, 16, static_cast<int> (state.getProperty ("canal_commandes", 0)));
    }
    if (! garderRoutage && state.hasProperty ("programme"))
        programmeCourant = juce::jlimit (0, nombreProgrammes - 1, static_cast<int> (state.getProperty ("programme")));
    modeEvolution = juce::jlimit (-1, 8, static_cast<int> (state.getProperty ("mode_evolution", -1)));
    if (! ensemble)
        iterationsVisibles = juce::jlimit (1, 8, static_cast<int> (state.getProperty ("iterations_visibles", 4)));
    if (! ensemble)
        hote.depuisArbre (state.getChildWithName ("CHAINE"));
    for (int t = 0; t < nombreOnglets && ! ensemble; ++t)
    {
        cibleEmplacement[static_cast<size_t> (t)] = -1;
        cibleParametre[static_cast<size_t> (t)] = -1;
        const juce::ScopedLock sl (verrouInterface);
        nomsCibles[static_cast<size_t> (t)] = {};
    }
    for (const auto& a : state)
    {
        if (! a.hasType ("CIBLE"))
            continue;
        const int t = juce::jlimit (0, nombreOnglets - 1, static_cast<int> (a.getProperty ("onglet", 0)));
        const int e = static_cast<int> (a.getProperty ("emplacement", -1));
        const int q = static_cast<int> (a.getProperty ("parametre", -1));
        if (e < 0 || e >= Hote::maxPlugins || q < 0)
            continue;
        cibleParametre[static_cast<size_t> (t)] = q;
        cibleEmplacement[static_cast<size_t> (t)] = e;
        const juce::ScopedLock sl (verrouInterface);
        nomsCibles[static_cast<size_t> (t)] = a["nom"].toString(); // le plugin peut encore etre en chargement
    }
    // v1/v2 -> v3 : une seule courbe (enfant COURBE sans "onglet") = onglet 1 ; les autres onglets gardent
    // leur courbe par defaut. Les parametres de l'onglet 1 ont garde leurs identifiants.
    if (! ensemble)
    {
        editorWidth = juce::jlimit (840, 2800, static_cast<int> (state.getProperty ("largeur", 1400)));
        editorHeight = juce::jlimit (600, 2000, static_cast<int> (state.getProperty ("hauteur", 1000)));
        aimant = static_cast<bool> (state.getProperty ("aimant", true));
        ongletAffiche = juce::jlimit (0, nombreOnglets - 1, static_cast<int> (state.getProperty ("onglet_affiche", 0)));
        insectes = static_cast<bool> (state.getProperty ("insectes", true));
        sortiesAutomatisables = static_cast<bool> (state.getProperty ("sorties_auto", false));
        suitEnergie = juce::jlimit (0, 9, static_cast<int> (state.getProperty ("suit_cosmogony", 0)));
        suitOrbiter = static_cast<bool> (state.getProperty ("suit_orbiter_2", false)); // 0.14.2 : l'ancienne cle (allumee) est ignoree
        partageCourbes = static_cast<bool> (state.getProperty ("partage_courbes", true));
        // 0.9.2 : la carte Sortie CC ne se rouvre pas toute seule avec le projet (elle s'ouvre par son icone).
        tiroirs = static_cast<int> (state.getProperty ("tiroirs", 0b0100)) & ~0b0010;
        panneauEvolution = static_cast<bool> (state.getProperty ("panneau_evolution", true));
    }
    graineEvolution = static_cast<uint32_t> (static_cast<juce::int64> (state.getProperty ("graine_evolution", 12345)));
    {
        const auto solos = state.getProperty ("solos", "").toString();
        for (int f = 0; f < courbes::nombreFamilles; ++f)
            soloCommun[static_cast<size_t> (f)] = solos[f] == '1';
    }
    {
        const juce::ScopedLock sl (verrouInterface);
        for (auto& l : seedsStockees)
            l.clear();
        nbEpinglesInterface.fill (0);
        partiesInterface.assign (static_cast<size_t> (nombreGalaxies * nombreParties), Partie {});
    }

    for (int i = 0; i < state.getNumChildren(); ++i)
    {
        const auto enfant = state.getChild (i);
        const int t = juce::jlimit (0, nombreOnglets - 1, static_cast<int> (enfant.getProperty ("onglet", 0)));
        if (enfant.hasType ("COURBE"))
        {
            // Annuler : une courbe identique n'est pas rechargee (son evolution continue sans repartir).
            if (annulation && enfant["points"].toString() == courbeVersTexte (getCourbe (t))
                && static_cast<int> (enfant.getProperty ("famille", 0)) == getFamille (t)
                && static_cast<int> (enfant.getProperty ("membre", 0)) == getMembre (t)
                && enfant["reglages"].toString() == reglageVersTexte (getReglage (t)))
                continue;
            changee[static_cast<size_t> (t)] = true;
            courbes::Courbe c;
            if (texteVersCourbe (enfant["points"].toString(), c))
                setCourbe (t, c,
                           juce::jlimit (0, courbes::nombreFamilles - 1, static_cast<int> (enfant.getProperty ("famille", 0))),
                           juce::jlimit (-1, courbes::membresParFamille - 1, static_cast<int> (enfant.getProperty ("membre", 0))),
                           texteVersReglage (enfant["reglages"].toString(),
                                             static_cast<uint32_t> (static_cast<juce::int64> (enfant.getProperty ("graine", 1)))));
        }
        else if (enfant.hasType ("SEED"))
        {
            Seed s;
            s.nom = enfant["nom"].toString();
            s.famille = juce::jlimit (0, courbes::nombreFamilles - 1, static_cast<int> (enfant.getProperty ("famille", 0)));
            s.reglage = texteVersReglage (enfant["reglages"].toString(), static_cast<uint32_t> (static_cast<juce::int64> (enfant.getProperty ("graine", 1))));
            if (texteVersCourbe (enfant["points"].toString(), s.courbe))
            {
                if (static_cast<bool> (enfant.getProperty ("stockee", false)))
                    stockerSeed (t, s);
                else if (! annulation || changee[static_cast<size_t> (t)] || s.nom != getSeed (t).nom
                         || enfant["points"].toString() != courbeVersTexte (getSeed (t).courbe))
                    setSeed (t, s);
            }
        }
        else if (enfant.hasType ("EPINGLE") || enfant.hasType ("PARTIE"))
        {
            courbes::Souvenir sv;
            if (! texteVersCourbe (enfant["points"].toString(), sv.courbe))
                continue;
            sv.famille = juce::jlimit (0, courbes::nombreFamilles - 1, static_cast<int> (enfant.getProperty ("famille", 0)));
            sv.reglage = texteVersReglage (enfant["reglages"].toString(), static_cast<uint32_t> (static_cast<juce::int64> (enfant.getProperty ("graine", 1))));
            sv.dessinee = static_cast<bool> (enfant.getProperty ("dessinee", ! enfant.hasProperty ("reglages"))); // v5 : sans famille, traitee comme dessinee
            const juce::ScopedLock sl (verrouInterface);
            if (enfant.hasType ("PARTIE"))
            {
                // Anciens projets : parties A a D, sans Galaxie = memoires 1 a 4 de la Galaxie 1.
                const int g = juce::jlimit (0, nombreGalaxies - 1, static_cast<int> (enfant.getProperty ("galaxie", 0)));
                const int c = juce::jlimit (0, nombreParties - 1, static_cast<int> (enfant.getProperty ("partie", 0)));
                auto& partie = partiesInterface[static_cast<size_t> (g * nombreParties + c)];
                partie.courbes[static_cast<size_t> (t)] = sv;
                partie.valide = true;
                continue;
            }
            auto& nb = nbEpinglesInterface[static_cast<size_t> (t)];
            if (nb < courbes::maxEpingles)
                epinglesInterface[static_cast<size_t> (t)][static_cast<size_t> (nb++)] = sv;
        }
        else if (enfant.hasType ("EVOLUTION"))
        {
            const auto solos = enfant["solos"].toString();
            for (int f = 0; f < courbes::nombreFamilles; ++f)
                soloPropre[static_cast<size_t> (t)][static_cast<size_t> (f)] = solos[f] == '1';
            visible[static_cast<size_t> (t)] = static_cast<bool> (enfant.getProperty ("visible", t == 0));
            const auto v = juce::StringArray::fromTokens (enfant["valeurs"].toString(), " ", "");
            for (int c = 0; c < evo::total && c < v.size(); ++c)
            {
                const float x = v[c].getFloatValue();
                if (std::isfinite (x))
                    setEvo (t, false, c, x);
            }
        }
    }
    for (int i = state.getNumChildren(); --i >= 0;)
        if (state.getChild (i).hasType ("COURBE") || state.getChild (i).hasType ("EVOLUTION") || state.getChild (i).hasType ("SEED")
            || state.getChild (i).hasType ("CIBLE") || state.getChild (i).hasType ("CHAINE") || state.getChild (i).hasType ("EPINGLE")
            || state.getChild (i).hasType ("PARTIE"))
            state.removeChild (i, nullptr);
    {
        const juce::ScopedLock sl (verrouInterface);
        for (int t = 0; t < nombreOnglets; ++t)
            partagerEpingles (t);
        partagerParties();
    }
    for (int t = 0; t < nombreOnglets; ++t)
        if (! annulation || changee[static_cast<size_t> (t)])
            oublierDemande[static_cast<size_t> (t)] = true;
    state.removeProperty ("ensemble", nullptr);
    if (garderRoutage)
    {
        // Un ensemble ne touche pas a ce qui branche Courbes au projet : sortie CC, numero et canal.
        // 0.19 : ni au potard et a la plage d'une courbe branchee sur un reglage de la chaine.
        // Pareil pour une courbe qui en pilote une autre : elle reste branchee.
        const auto garde = [&] (int t) { return getCible (t).valide() || pilotees[static_cast<size_t> (t)] >= 0; };
        for (int t = 0; t < nombreOnglets; ++t)
            for (auto* base : { "sortie_cc", "cc", "canal", "potard", "moins", "plus", "amount", "vers", "vers_reglage" })
                if (auto* q = param (t, base); q != nullptr && (garde (t) || juce::StringArray { "sortie_cc", "cc", "canal" }.contains (base)))
                {
                    auto enfant = state.getChildWithProperty ("id", id (t, base));
                    if (! enfant.isValid())
                    {
                        enfant = juce::ValueTree ("PARAM");
                        enfant.setProperty ("id", id (t, base), nullptr);
                        state.appendChild (enfant, nullptr);
                    }
                    enfant.setProperty ("value", q->convertFrom0to1 (q->getValue()), nullptr);
                }
        // Les liaisons de l'ensemble s'ajoutent, sauf celles qui feraient une boucle avec celles qui restent.
        std::array<int, nombreOnglets> l;
        for (int t = 0; t < nombreOnglets; ++t)
            l[static_cast<size_t> (t)] = pilotees[static_cast<size_t> (t)];
        for (int t = 0; t < nombreOnglets; ++t)
            if (auto enfant = state.getChildWithProperty ("id", id (t, "vers")); enfant.isValid() && ! garde (t))
            {
                const int k = juce::roundToInt (static_cast<float> (enfant["value"])) - 1;
                l[static_cast<size_t> (t)] = k >= 0 && k < nombreOnglets && k != t ? k : -1;
                if (relatif::ferme (l, t))
                {
                    l[static_cast<size_t> (t)] = -1;
                    enfant.setProperty ("value", 0.0f, nullptr);
                }
            }
    }
    // Annuler un geste de potard compte comme un geste ; un chargement, non.
    if (! annulation)
        potardsCharges = 1;
    apvts.replaceState (state);
    if (! annulation)
        potardsCharges = garderRoutage ? 2 : 3;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
