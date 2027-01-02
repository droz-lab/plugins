#include "PluginProcessor.h"
#include <droz/courbe_phrase.h>
#include <droz/gestes.h>
#include "moteur/Courbes.h"
#include "moteur/Autour.h"

#include <cstddef>
#include <map>
#include "PluginEditor.h"

namespace
{
// Monter a chaque changement de format d'etat, et convertir l'ancien dans setStateInformation.
constexpr int versionEtat = 1;

juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

/** Reglages du son d'ecoute par type de son (esquisse, pour entendre le groove sans drum rack). */
struct Timbre
{
    double f0, f1, sweep; // ton : frequence de depart, d'arrivee, duree du glissement (s)
    double f2;            // seconde frequence (cloche), 0 = aucune
    float ton, decTon;    // niveau et duree du ton (s)
    int forme;            // 0 sinus, 1 triangle, 2 carre
    float bruit, decBruit;
    int filtre;           // 0 aucun, 1 passe-haut, 2 passe-bande
    double fBruit, q;
    float pan;
};

Timbre timbreDe (const char* son)
{
    const auto is = [son] (const char* s) { return std::strcmp (son, s) == 0; };
    if (is ("kick")) return { 150, 45, 0.11, 0, 0.95f, 0.40f, 0, 0, 0, 0, 0, 0.7, 0.5f };
    if (is ("snare")) return { 190, 150, 0.10, 0, 0.35f, 0.10f, 1, 0.55f, 0.18f, 2, 1900, 0.8, 0.5f };
    if (is ("ch")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.045f, 1, 7500, 0.7, 0.62f };
    if (is ("ch2")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.03f, 1, 9500, 0.7, 0.38f };
    if (is ("oh")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.36f, 0.26f, 1, 7000, 0.7, 0.6f };
    if (is ("ride")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.26f, 0.45f, 2, 5200, 1.1, 0.35f };
    if (is ("shk")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.07f, 2, 6000, 1.2, 0.7f };
    if (is ("clap")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.16f, 2, 1400, 1.5, 0.45f };
    if (is ("conga")) return { 330, 240, 0.04, 0, 0.7f, 0.22f, 0, 0, 0, 0, 0, 0.7, 0.3f };
    if (is ("bell")) return { 540, 540, 1, 800, 0.12f, 0.16f, 1, 0, 0, 0, 0, 0.7, 0.66f };
    if (is ("rim") || is ("rim2")) return { 1700, 1700, 1, 0, 0.35f, 0.03f, 1, 0.3f, 0.02f, 2, 3000, 2, 0.4f };
    if (is ("tom")) return { 160, 105, 0.15, 0, 0.8f, 0.30f, 0, 0, 0, 0, 0, 0.7, 0.42f };
    if (is ("tomh")) return { 240, 160, 0.12, 0, 0.8f, 0.28f, 0, 0, 0, 0, 0, 0.7, 0.6f };
    if (is ("toml")) return { 115, 72, 0.14, 0, 0.9f, 0.45f, 0, 0, 0, 0, 0, 0.7, 0.35f };
    if (is ("crash")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.3f, 0.9f, 1, 4500, 0.7, 0.6f };
    if (is ("tamb")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.45f, 0.12f, 1, 8000, 0.8, 0.72f };
    if (is ("cab")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.55f, 0.05f, 1, 9000, 1, 0.3f };
    if (is ("wood")) return { 1100, 900, 0.01, 0, 0.5f, 0.06f, 0, 0, 0, 0, 0, 0.7, 0.68f };
    if (is ("tri")) return { 4200, 4200, 1, 6100, 0.14f, 0.6f, 0, 0, 0, 0, 0, 0.7, 0.7f };
    if (is ("clave")) return { 2500, 2450, 0.01, 0, 0.55f, 0.07f, 0, 0, 0, 0, 0, 0.7, 0.32f };
    if (is ("ka")) return { 720, 600, 0.02, 0, 0.45f, 0.05f, 1, 0.3f, 0.025f, 2, 4000, 1.5, 0.6f };
    if (is ("doum")) return { 120, 80, 0.10, 0, 0.85f, 0.35f, 0, 0, 0, 0, 0, 0.7, 0.45f };
    if (is ("zill")) return { 2900, 2900, 1, 4300, 0.18f, 0.35f, 0, 0, 0, 0, 0, 0.7, 0.65f };
    if (is ("log")) return { 95, 62, 0.06, 0, 0.9f, 0.32f, 0, 0, 0, 0, 0, 0.7, 0.5f };
    return { 400, 400, 1, 0, 0.5f, 0.1f, 0, 0, 0, 0, 0, 0.7, 0.5f };
}
} // namespace

//==============================================================================
namespace ddsui
{
const juce::StringArray& nomsStyles()
{
    static const juce::StringArray noms = [] {
        juce::StringArray n;
        for (int i = 0; i < dds::catalogue().nb; ++i)
            n.add (juce::String::fromUTF8 (dds::styleDuRang (i).nom));
        return n;
    }();
    return noms;
}

void ajouterStylesParFamille (juce::PopupMenu& m, int base, int coche)
{
    juce::StringArray familles;
    for (int i = 0; i < dds::catalogue().nb; ++i)
        familles.addIfNotAlreadyThere (juce::String::fromUTF8 (dds::styleDuRang (i).famille));
    for (const auto& f : familles)
    {
        juce::PopupMenu sm;
        bool dedans = false;
        for (int i = 0; i < dds::catalogue().nb; ++i)
            if (juce::String::fromUTF8 (dds::styleDuRang (i).famille) == f)
            {
                sm.addItem (base + i, nomsStyles()[i], true, i == coche);
                dedans = dedans || i == coche;
            }
        m.addSubMenu (f, sm, true, nullptr, dedans);
    }
}

const juce::StringArray& nomsFormes()
{
    static const juce::StringArray noms { "AABA", "AAAB", "ABAB", "AABB", "AAAA", "ABAA", "ABBA", "ABBB", "BAAA", "BAAB", "BABA", "BABB", "BBAA", "BBAB", "BBBA", "BBBB" };
    return noms;
}

std::pair<int, int> tempoUsuel (int rang)
{
    static const std::map<juce::String, std::pair<int, int>> T = {
        { "Organic house", { 112, 124 } }, { "Industrial", { 125, 140 } }, { "Mid-tempo", { 95, 110 } }, { "Downtempo", { 80, 100 } },
        { "Folktronica", { 95, 115 } }, { "Trap", { 130, 160 } }, { "Drill UK", { 138, 146 } }, { "Phonk", { 120, 145 } },
        { "Boom bap", { 84, 96 } }, { "Lo-fi", { 70, 90 } }, { "Hip-hop", { 85, 100 } }, { "House", { 118, 128 } },
        { "Deep house", { 115, 124 } }, { "UK garage", { 124, 134 } }, { "UK bass", { 128, 138 } }, { "Dance", { 120, 132 } },
        { "Techno", { 125, 135 } }, { "Dub techno", { 115, 145 } }, { "Minimal", { 120, 128 } }, { "Hard techno", { 140, 160 } },
        { "Trance", { 132, 140 } }, { "Progressive", { 122, 130 } }, { "Psytrance", { 140, 148 } }, { "Psydub", { 90, 110 } },
        { "Dubstep", { 138, 142 } }, { "Riddim", { 140, 150 } }, { "Halftime", { 160, 175 } }, { "Drum & bass", { 170, 178 } },
        { "Liquid", { 168, 176 } }, { "Jungle", { 160, 175 } }, { "Breakbeat", { 125, 140 } }, { "Rock", { 90, 140 } },
        { juce::String::fromUTF8 ("Métal"), { 100, 200 } }, { "Funk", { 95, 115 } }, { "Soul", { 85, 110 } }, { "Afro house", { 118, 124 } },
        { "Amapiano", { 108, 115 } }, { "Dembow", { 88, 100 } }, { "Afrobeat", { 95, 115 } }, { "Reggae one drop", { 110, 140 } },
        { "Deep dubstep", { 136, 142 } }, { "Trip-hop", { 80, 95 } }, { juce::String::fromUTF8 ("Électro"), { 120, 132 } },
        { "IDM / Glitch", { 100, 140 } },
    };
    const auto it = T.find (nomsStyles()[rang]);
    return it != T.end() ? it->second : std::pair<int, int> { 0, 0 };
}

juce::String nomPiste (const dds::Kit& kit, int v)
{
    auto n = juce::String::fromUTF8 (kit.nom[v]);
    if (v >= 8 && v < dds::nbPistes)
        n = "P" + juce::String (v - 7) + juce::String::fromUTF8 (" · ") + n;
    return n;
}
} // namespace ddsui

//==============================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    minuterieScenes.f = [this] { publierScenes(); };
    minuterieScenes.startTimer (1000);
    const auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pStyle = raw ("style");
    pIntensite = raw ("intensite");
    pDensite = raw ("densite");
    pComplexite = raw ("complexite");
    pSymetrie = raw ("symetrie");
    pEnergie = raw ("energie");
    pVariation = raw ("variation");
    pSwing = raw ("swing");
    pHumain = raw ("humain");
    pForme = raw ("forme");
    pGraine = raw ("graine");
    pDose = raw ("dose");
    pFills = raw ("fills");
    pLongueurFill = raw ("longueur_fill");
    pCanal = raw ("canal");
    pEcoute = raw ("ecoute");
    pVolumeEcoute = raw ("volume_ecoute");
    for (int i = 0; i < 4; ++i)
    {
        pVar[(size_t) i] = raw ("var_" + juce::String (i + 1));
        pFill[(size_t) i] = raw ("fill_" + juce::String (i + 1));
    }
    for (int v = 0; v < dds::nbPistes; ++v)
        pMuet[(size_t) v] = raw ("muet_" + juce::String (v + 1));
    pBascule = raw ("bascule");
    pVitesse = raw ("vitesse");
    pVie = raw ("vie");
    pVieFills = raw ("vie_fills");
    pVieCourbes = raw ("vie_courbes");
    pRetour = raw ("evolution_retour");
    pFreeze = raw ("freeze");
    pFreezeLongueur = raw ("freeze_longueur");
    pDropMontee = raw ("drop_montee");
    pDropRespiration = raw ("drop_respiration");
    pDropIntensite = raw ("drop_intensite");
    pDropRotation = raw ("drop_rotation");
    pCanalCommandes = raw ("canal_commandes");
    {
        juce::StringArray ids { "style", "intensite", "densite", "complexite", "symetrie", "energie", "variation", "swing", "humain",
                                "forme", "graine", "fills", "longueur_fill" };
        for (int i = 0; i < 4; ++i)
            ids.add ("var_" + juce::String (i + 1));
        for (int i = 0; i < 4; ++i)
            ids.add ("fill_" + juce::String (i + 1));
        for (int v = 0; v < dds::nbPistes; ++v)
            ids.add ("muet_" + juce::String (v + 1));
        ids.addArray ({ "arc", "arc_forme", "arc_profondeur" });
        ids.addArray ({ "dialogue", "type_fill", "variations_changent" });
        ids.add ("mesure");
        ids.add ("gamme");
        ids.add ("evolution");
        jassert (ids.size() == dds::nbValeurs);
        for (int i = 0; i < dds::nbValeurs; ++i)
        {
            pVal[(size_t) i] = raw (ids[i]);
            paramVal[(size_t) i] = apvts.getParameter (ids[i]);
        }
    }
    creerMappeur();
    synchro.p = this;
    synchro.startTimerHz (30);
    for (auto& d : decalage)
        d = 0;
    for (auto& c : coups)
        c = 0;
    sortie.ensureSize (65536);
    reserve.ensureSize (65536);
    dds::preparerCourbes (editionsUI, pStyle->load());
    editionsUI.ajoutees = (uint8_t) (dds::maxPistes - dds::nbPistes); // 0.29 : les 16 places de la Drum Machine, toutes jouees
    carteNotes = (int) dds::Carte::drozDrumMachine;                      // 0.29 : un nouveau DS suit la Drum Machine s'il y en a une
    publierSons();
    publierEditions();
    // Mes regles : le choix gardé sur le poste sert de départ (un projet relu garde les siennes)
    if (auto x = juce::XmlDocument::parse (dossierBibliotheque().getChildFile ("preferences.xml")))
        reglesActives = static_cast<uint32_t> (x->getIntAttribute ("regles", 0));
}

/** Le sequenceur entre dans la Drum Machine : ses valeurs de depart a elle. */
void PluginProcessor::integrer (dds::Integration* i)
{
    integration = i;
    if (i == nullptr)
        return;
    uint32_t m = reglesActives.load() & ~(uint32_t) dds::regles::pasKickSurCaisse;
    if (auto x = juce::XmlDocument::parse (dossierBibliotheque().getChildFile ("preferences.xml")))
        m = static_cast<uint32_t> (x->getIntAttribute ("regles_drum_machine", (int) m));
    reglesActives = m;
    if (auto* q = apvts.getParameter ("variation"))
        q->setValueNotifyingHost (q->convertTo0to1 (ornementsDeDepart));
}

void PluginProcessor::creerMappeur()
{
    const juce::ScopedLock l (verrouMappeur);
    mappeur = std::make_unique<droz::boson::Mappeur> (*this, droz::boson::Source::drumSequencer, "Drum Sequencer");
    if (instanceMappage != 0)
        mappeur->poserInstance (instanceMappage);
    // 24/12 : les grands reglages que Cosmogony affiche et change (facade, droz/facade.h)
    mappeur->declarerGrands ({ { "style", droz::boson::Grand::style }, { "clave_modele", droz::boson::Grand::clave },
                              { "energie", droz::boson::Grand::energie }, { "densite", droz::boson::Grand::densite },
                              { "complexite", droz::boson::Grand::complexite }, { "symetrie", droz::boson::Grand::symetrie },
                              { "vie", droz::boson::Grand::vie }, { "swing", droz::boson::Grand::swing }, { "humain", droz::boson::Grand::humain } });
    // 25/12 : TouchOSC, par Cosmogony (droz/telecommande.h). Etiquettes 0 a 11 : le nom des pistes du kit ; 12 : l'idee.
    // Notes propres : 100 / 101 = idee precedente / suivante du style (celles de la bibliotheque), a la meme intensite.
    mappeur->telecommander (instanceBoson, [this] (int note)
                            {
                                if (note != 100 && note != 101)
                                    return commanderNote (note);
                                const int k = ideeDroz(), sens = note == 101 ? 1 : nbIdeesDroz - 1;
                                choisirGroove (juce::roundToInt (pVal[(size_t) dds::vStyle]->load()), graineIdee (k < 0 ? 0 : (k + sens) % nbIdeesDroz),
                                               juce::roundToInt (pVal[(size_t) dds::vIntensite]->load()));
                            },
                            [this]
                            {
                                for (int v = 0; v < dds::nbPistes; ++v)
                                    mappeur->etiqueter (v, nomPiste (v));
                                const int k = ideeDroz();
                                mappeur->etiqueter (12, k < 0 ? juce::String::fromUTF8 ("Idée libre") : juce::String::fromUTF8 ("Idée ") + juce::String (k + 1));
                            });
}

int PluginProcessor::ideeDroz() const
{
    const auto* p = apvts.getRawParameterValue ("graine");
    const auto g = static_cast<uint32_t> (juce::jmax (0, juce::roundToInt (p->load())));
    for (int k = 0; k < nbIdeesDroz; ++k)
        if (graineIdee (k) == g)
            return k;
    return -1;
}

void PluginProcessor::veiller (bool endormi)
{
    if (horsLigne.exchange (endormi) == endormi)
        return;
    if (! endormi)
        return creerMappeur();
    {
        const juce::ScopedLock l (verrouMappeur);
        if (mappeur != nullptr)
            instanceMappage = mappeur->instance();
        mappeur.reset();
    }
    scenesBoson->quitter (instanceBoson);
    pistesBoson.quitter (instanceBoson);
    kitsBoson.quitter (instanceBoson);
    live2->quitter (instanceBoson);
    clavesBoson.quitter (instanceBoson);
    maCaseClave = nullptr;
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    // Identifiants (et leur version 1) : ils ne changent JAMAIS apres une sortie. Les libelles peuvent changer.
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using juce::ParameterID;
    // Interrupteurs en liste a deux choix plutot qu'en Bool (docs/PIEGES.md, test "etat").
    const auto onOff = [] (const juce::String& id, const juce::String& name, bool on) {
        return std::make_unique<juce::AudioParameterChoice> (ParameterID { id, 1 }, name, juce::StringArray { "Non", "Oui" }, on ? 1 : 0);
    };
    const auto pourcent = juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
        [] (float v, int) { return juce::String (juce::roundToInt (v)); });
    const auto geste = [&] (const char* id, const char* nom, float def) {
        return std::make_unique<juce::AudioParameterFloat> (ParameterID { id, 1 }, fr (nom), juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), def, pourcent);
    };

    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "style", 1 }, "Style", ddsui::nomsStyles(), 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "intensite", 1 }, fr ("Intensité"), 1, 5, 3));
    layout.add (geste ("densite", "Densité", 50.0f));
    layout.add (geste ("complexite", "Complexité", 40.0f));
    layout.add (geste ("symetrie", "Symétrie", 60.0f));
    layout.add (geste ("energie", "Énergie", 50.0f));
    layout.add (geste ("variation", "Variation", 50.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing", juce::NormalisableRange<float> (50.0f, 75.0f, 1.0f), 52.0f, pourcent));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "humain", 1 }, "Humain", juce::NormalisableRange<float> (0.0f, 25.0f, 1.0f), 6.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "forme", 1 }, "Forme", ddsui::nomsFormes(), 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "graine", 1 }, "Graine", 1, 9999, 1));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "dose", 1 }, "Dose", 1, 5, 2));
    // 0.12 : l'intensite visee (escalier) ne s'applique qu'a la Regeneration ; "intensite" reste celle qui joue
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "intensite_visee", 1 }, fr ("Intensité visée"), 1, 5, 3));
    layout.add (onOff ("fills", "Fills", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "longueur_fill", 1 }, "Longueur fill",
                                                              juce::StringArray { "1 temps", fr ("½ mesure"), "Mesure" }, 0));
    for (int i = 0; i < 4; ++i)
    {
        layout.add (onOff ("var_" + juce::String (i + 1), "Variation mesure " + juce::String (i + 1), i == 2));
        layout.add (onOff ("fill_" + juce::String (i + 1), "Fill mesure " + juce::String (i + 1), i == 3));
    }
    for (int v = 0; v < dds::nbPistes; ++v)
        layout.add (onOff ("muet_" + juce::String (v + 1), fr (dds::donnees::pistesBase[v].nom) + " coupée", false));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "canal", 1 }, "Canal MIDI", 1, 16, 10));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "bascule", 1 }, "Bascule",
                                                              juce::StringArray { "Temps", "Mesure", "Cycle", "Suit Cosmogony" }, 3)); // 24/12 : Suit Cosmogony (droz::gestes::Quand)
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "arc", 1 }, "Arc", juce::StringArray { "Off", "8 mesures", "16 mesures" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "arc_forme", 1 }, "Forme de l'arc",
                                                              juce::StringArray { fr ("Montée"), fr ("Montée sur la 2e moitié"), "Vague", fr ("Montée puis chute") }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "arc_profondeur", 1 }, "Profondeur de l'arc",
                                                              juce::StringArray { fr ("± 10 %"), fr ("± 20 %"), fr ("± 35 %"), fr ("± 50 %") }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "vitesse", 1 }, "Vitesse",
                                                              juce::StringArray { fr ("×½ (half-time)"), fr ("×1"), fr ("×2 (double-time)") }, 1));
    layout.add (geste ("dialogue", "Dialogue (inutilise)", 40.0f)); // identifiant garde (stable a vie) ; retire de l'interface en 0.12
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "type_fill", 1 }, "Type de fill",
                                                              juce::StringArray { "Auto (selon le style)", "Type qui tourne", "Snare", "Toms", "Hats", "Coupure",
                                                                                  "Percus", "Unisson", "Silence", "Break", "Batteur" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "variations_changent", 1 }, "Variations",
                                                              juce::StringArray { "Fixes", "Changent" }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "mesure", 1 }, "Mesure",
                                                              juce::StringArray { "4/4", "12/8 ternaire", "6/8 ternaire", "5/4", "7/8", "9/8", "5/8" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "evolution", 1 }, fr ("Évolution"),
                                                             juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "gamme", 1 }, "Gamme",
                                                              juce::StringArray { "Penta mineure", "Mineure", "Majeure", "Phrygien", "Penta majeure", "Chromatique" }, 0));
    // 0.12 : Vie (un curseur, details dans sa fenetre), Freeze, Drop, arc qui finit en drop, commandes MIDI
    layout.add (geste ("vie", "Vie", 50.0f));
    layout.add (geste ("vie_fills", "Vie : fills", 50.0f));
    layout.add (geste ("vie_courbes", "Vie : courbes", 50.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "evolution_retour", 1 }, fr ("Retour à l'idée"),
                                                              juce::StringArray { "Jamais", "4 cycles", "8 cycles", "16 cycles" }, 0));
    layout.add (onOff ("freeze", "Freeze", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "freeze_longueur", 1 }, "Longueur du freeze",
                                                              juce::StringArray { fr ("½ mesure"), "1 mesure", "2 mesures", "4 mesures",
                                                                                  fr ("½ temps"), "1 temps", "2 temps" }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "drop_montee", 1 }, fr ("Montée du drop"),
                                                              juce::StringArray { "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures", "32 mesures" }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "drop_respiration", 1 }, "Respiration du drop",
                                                              juce::StringArray { "Aucune", "1 croche", "1 temps", "2 temps", "1 mesure" }, 2));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "drop_intensite", 1 }, fr ("Intensité du drop"), 1, 5, 3));
    layout.add (onOff ("drop_rotation", "Drops qui tournent", false));
    layout.add (onOff ("arc_drop", "Arc qui finit en drop", false));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "canal_commandes", 1 }, "Canal des commandes", 0, 16, 16));
    layout.add (onOff ("ecoute", fr ("Écoute"), false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "volume_ecoute", 1 }, fr ("Volume écoute"),
                                                             juce::NormalisableRange<float> (-40.0f, 0.0f, 0.1f), -12.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    {
        // 24/12 (Zomban, lien avec Cosmogony) : le modele de clave devient un parametre choix, lu et change par la
        // facade de Cosmogony (par le nom des choix, ceux de Roles.h ; « Du style » = ne rien imposer)
        juce::StringArray noms;
        for (int k = 0; k < dds::roles::nbModeles; ++k)
            noms.add (juce::String::fromUTF8 (dds::roles::modeles[k].nom));
        layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "clave_modele", 1 }, "Clave", noms, 0));
    }
    return layout;
}

//==============================================================================
void PluginProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr > 0.0 ? sr : 48000.0;
    for (auto& j : jeux)
        j.liens = masquesLiens.data(); // 0.22
    curseurBoson = boson.teteActuelle(); // 0.13 : seulement ce qui arrive apres
    sortie.ensureSize (static_cast<size_t> (std::max (65536, samplesPerBlock * 16)));
    reserve.ensureSize (static_cast<size_t> (std::max (65536, samplesPerBlock * 16)));
    volumeEcoute.reset (sampleRate, 20.0f);
    volumeEcoute.snap (pEcoute->load() > 0.5f ? droz::dbToGain (pVolumeEcoute->load(), -40.0f) : 0.0f);
    for (auto& v : voix)
        v = {};
    wasPlaying = false;
    avantActif = false;
    aGenerer = true;
}

void PluginProcessor::releaseResources()
{
    wasPlaying = false;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (! layouts.getMainInputChannelSet().isDisabled() && layouts.inputBuses.size() > 0)
        return false;
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

//==============================================================================
namespace dds
{
Reglages reglagesDe (const float* val, const int32_t* dec, const Editions* ed) noexcept
{
    Reglages r;
    r.pas = pasDeMesure (val[vMesure]);
    r.gamme = juce::jlimit (0, 5, static_cast<int> (val[vGamme]));
    if (ed != nullptr)
        for (int g = 0; g < 3; ++g)
            r.styleGroupe[g] = (ed->styleGroupe[g] >= 1 && ed->styleGroupe[g] <= catalogue().nb) ? ed->styleGroupe[g] - 1 : -1;
    if (ed != nullptr)
        for (int v = 0; v < maxPistes; ++v)
            r.longueur[v] = (ed->longueur[v] >= 2 && ed->longueur[v] <= maxPas) ? ed->longueur[v] : 0;
    r.style = juce::jlimit (0, catalogue().nb - 1, static_cast<int> (val[vStyle]));
    r.intensite = juce::jlimit (1, 5, static_cast<int> (val[vIntensite]));
    r.densite = val[vDensite] / 100.0;
    r.complexite = val[vComplexite] / 100.0;
    r.symetrie = val[vSymetrie] / 100.0;
    r.energie = val[vEnergie] / 100.0;
    r.variation = val[vVariation] / 100.0;
    r.dialogue = 0.4; // 0.12 : reglage retire de l'interface (doublon avec le geste de forme) ; dosage fixe du prototype
    r.forme = juce::jlimit (0, dds::nbFormesCycle - 1, static_cast<int> (val[vForme]));
    r.courbesVivantes = 1.0;
    r.graine = static_cast<uint32_t> (val[vGraine]);
    for (int v = 0; v < nbPistes; ++v)
        r.decalage[v] = dec[v];
    if (ed != nullptr)
        for (int v = nbPistes; v < maxPistes; ++v)
            r.decalage[v] = ed->decalageLibre[v - nbPistes];
    if (ed != nullptr)
    {
        // 0.17 : roles et clave
        r.claveDose = ed->claveDose == 0 ? 0.5 : juce::jlimit (0, 100, ed->claveDose - 1) / 100.0;
        r.claveModele = ed->claveModele < roles::nbModeles ? ed->claveModele : 0;
        for (int v = 0; v < maxPistes; ++v)
            r.role[v] = ed->role[v] < roles::nbRoles ? ed->role[v] : 0;
        if (ed->claveExtPas == static_cast<uint8_t> (r.pas))
            for (int m = 0; m < 2; ++m)
                r.claveExt[m] = static_cast<uint32_t> (ed->claveExt[m * 4]) | (static_cast<uint32_t> (ed->claveExt[m * 4 + 1]) << 8)
                                | (static_cast<uint32_t> (ed->claveExt[m * 4 + 2]) << 16) | (static_cast<uint32_t> (ed->claveExt[m * 4 + 3]) << 24);
    }
    return r;
}

Calques calquesDe (const float* val) noexcept
{
    Calques c;
    for (int i = 0; i < 4; ++i)
    {
        c.variation[i] = val[vVar1 + i] > 0.5f;
        c.fill[i] = val[vFill1 + i] > 0.5f;
    }
    static constexpr int L[] = { 4, 8, 16 };
    c.longueurFill = L[juce::jlimit (0, 2, static_cast<int> (val[vLongueurFill]))];
    static constexpr int A[] = { 0, 8, 16 };
    static constexpr double P[] = { 0.1, 0.2, 0.35, 0.5 };
    c.arc = A[juce::jlimit (0, 2, static_cast<int> (val[vArc]))];
    c.arcForme = juce::jlimit (0, 3, static_cast<int> (val[vArcForme]));
    c.arcProfondeur = P[juce::jlimit (0, 3, static_cast<int> (val[vArcProfondeur]))];
    c.modeFill = juce::jlimit (0, 1 + dds::nbTypesFill, static_cast<int> (val[vTypeFill]));
    c.varChangent = val[vVarChangent] > 0.5f;
    return c;
}

/** 0.22 : structure dessinee (onglet Structure) : arc de 32 mesures, arc et fills au crayon. */
void calquesStructure (Calques& c, const Structure& st) noexcept
{
    if (st.arc32 != 0 && c.arc == 16)
        c.arc = 32;
    c.main = st.main != 0 && c.arc > 0;
    std::memcpy (c.arcMain, st.arc, sizeof (c.arcMain));
    std::memcpy (c.fillMain, st.fill, sizeof (c.fillMain));
}

void calquesEditions (Calques& c, const Editions& ed) noexcept
{
    c.fillVerrou = ed.fillVerrou != 0;
    c.fillSd = ed.fillSd;
    c.fillTy = juce::jlimit (0, dds::nbTypesFill - 1, static_cast<int> (ed.fillTy));
    c.varVerrou = ed.varVerrou;
    // 0.16 : dosages (0 = 100 %, sinon valeur - 1 en %)
    for (int i = 0; i < 9; ++i)
        c.doseFill[i] = ed.doseFill[i] == 0 ? 1.0 : juce::jlimit (0, 200, ed.doseFill[i] - 1) / 100.0;
    for (int i = 0; i < 4; ++i)
        c.doseVar[i] = ed.doseVar[i] == 0 ? 1.0 : juce::jlimit (0, 200, ed.doseVar[i] - 1) / 100.0;
    for (int ab = 0; ab < 2; ++ab)
        for (int v = 0; v < dds::maxPistes; ++v)
        {
            uint32_t m = 0;
            for (int s = 0; s < dds::maxPas; ++s)
                m |= ed.def[ab][v][s] == 2 ? 1u << s : 0u;
            c.aLaMain[ab][v] = m;
        }
}

double grooveVel (const Editions& ed, int s) noexcept
{
    return ed.groove != 0 ? 1.0 + static_cast<double> (ed.grooveVel[((s % 16) + 16) % 16]) * ed.grooveDose : 1.0;
}

double grooveDecal (const Editions& ed, int s) noexcept
{
    return ed.groove != 0 ? static_cast<double> (ed.grooveDecal[((s % 16) + 16) % 16]) * ed.grooveDose : 0.0;
}

juce::String importerGroove (const juce::MemoryBlock& mid, const juce::String& nom, Editions& ed)
{
    juce::MemoryInputStream in (mid, false);
    juce::MidiFile f;
    if (! f.readFrom (in))
        return juce::String::fromUTF8 ("ce n'est pas un fichier MIDI lisible");
    const int div = f.getTimeFormat();
    if (div <= 0)
        return juce::String::fromUTF8 ("format SMPTE non géré");
    // grooveFrom du prototype : par double-croche, velocite moyenne / velocite moyenne du clip et ecart moyen a la grille
    constexpr int N = 16;
    const double stT = div / 4.0;
    int cnt[N] {};
    double sv[N] {}, sd[N] {}, tv = 0.0;
    int n = 0;
    for (int t = 0; t < f.getNumTracks(); ++t)
        for (const auto* m : *f.getTrack (t))
            if (m->message.isNoteOn() && m->message.getVelocity() > 0)
            {
                const double pos = m->message.getTimeStamp() / stT;
                const double k = std::floor (pos + 0.5);
                const int s = static_cast<int> (((static_cast<int64_t> (k) % N) + N) % N);
                const int vel = m->message.getVelocity();
                ++cnt[s];
                sv[s] += vel;
                sd[s] += pos - k;
                tv += vel;
                ++n;
            }
    if (n == 0)
        return juce::String::fromUTF8 ("aucune note dans ce clip");
    const double mv = tv / n;
    for (int s = 0; s < N; ++s)
    {
        ed.grooveVel[s] = cnt[s] != 0 ? static_cast<float> (juce::jlimit (0.4, 1.4, sv[s] / cnt[s] / mv) - 1.0) : 0.0f;
        ed.grooveDecal[s] = cnt[s] != 0 ? static_cast<float> (juce::jlimit (-0.45, 0.45, sd[s] / cnt[s])) : 0.0f;
    }
    ed.groove = 1;
    ed.grooveNotes = n;
    ed.grooveDose = 1.0f;
    std::memset (ed.grooveNom, 0, sizeof (ed.grooveNom));
    nom.copyToUTF8 (ed.grooveNom, sizeof (ed.grooveNom) - 1);
    return {};
}

void preparerCourbes (Editions& ed, float style) noexcept
{
    courbes::assainir (ed.courbes);
    if (! ed.courbes.pretes) // etat d'avant les courbes : celles du style
        courbes::pourLeStyle (ed.courbes, styleDuRang (juce::jlimit (0, catalogue().nb - 1, static_cast<int> (style))), 1234);
}

bool lireInstantane (const void* data, size_t taille, Instantane& out) noexcept
{
    // Formats successifs : 0.2-0.3 (sans arc), 0.4-0.5 (sans l'onglet Jeu), 0.6 (16 pas par piste), actuel.
    // Ce qui manque garde sa valeur par defaut ; les editions 16 pas sont converties.
    constexpr size_t ed05 = offsetof (Editions06, fillVerrou);
    struct Format
    {
        size_t valeurs;
        size_t editions;
        int ancien; // 0 = editions actuelles, 7 = Editions07, 6 = Editions06
    };
    static constexpr Format formats[] = { { nbValeurs, sizeof (Editions), 0 },
                                          { nbValeurs08, sizeof (Editions), 0 },
                                          { nbValeurs07, sizeof (Editions07), 7 },
                                          { nbValeurs06, sizeof (Editions06), 6 },
                                          { nbValeurs05, ed05, 6 },
                                          { nbValeurs03, ed05, 6 } };
    for (const auto& fm : formats)
    {
        const size_t attendu = fm.valeurs * sizeof (float) + sizeof (Instantane::decalage) + fm.editions;
        if (taille != attendu)
            continue;
        out = {};
        const char* p = static_cast<const char*> (data);
        std::memcpy (out.val, p, fm.valeurs * sizeof (float));
        p += fm.valeurs * sizeof (float);
        std::memcpy (out.decalage, p, sizeof (out.decalage));
        p += sizeof (out.decalage);
        if (fm.ancien == 7)
        {
            auto* vieux = new (std::nothrow) Editions07();
            if (vieux == nullptr)
                return false;
            std::memcpy (vieux, p, fm.editions);
            convertir (*vieux, out.ed);
            delete vieux;
        }
        else if (fm.ancien == 6)
        {
            Editions06 vieux;
            std::memcpy (&vieux, p, fm.editions);
            convertir (vieux, out.ed);
        }
        else
            std::memcpy (&out.ed, p, fm.editions);
        if (fm.valeurs <= nbValeurs03)
        {
            out.val[vArc] = 0.0f;
            out.val[vArcForme] = 0.0f;
            out.val[vArcProfondeur] = 1.0f;
        }
        if (fm.valeurs <= nbValeurs05)
        {
            out.val[vDialogue] = 40.0f;
            out.val[vTypeFill] = 0.0f;
            out.val[vVarChangent] = 1.0f;
        }
        if (fm.valeurs <= nbValeurs06)
            out.val[vMesure] = 0.0f;
        if (fm.valeurs <= nbValeurs07)
            out.val[vGamme] = 0.0f;
        if (fm.valeurs <= nbValeurs08)
            out.val[vEvolution] = 0.0f;
        preparerCourbes (out.ed, out.val[vStyle]);
        return true;
    }
    return false;
}
} // namespace dds

void PluginProcessor::appliquerVie (double vie, double vieFills, double vieCourbes, dds::Reglages& r, dds::Calques& cq, double& evolution) noexcept
{
    // Vie 50 % = les reglages tels quels ; 0 = tout est fige ; 100 = deux fois plus de vie
    const double f = juce::jlimit (0.0, 2.0, vie / 50.0);
    r.variation = juce::jlimit (0.0, 1.0, r.variation * f);
    evolution = juce::jlimit (0.0, 1.0, evolution * f);
    if (r.courbesVivantes > 0.0)
        r.courbesVivantes = juce::jlimit (0.0, 2.0, vieCourbes / 50.0 * f);
    cq.fillsFixes = vieFills / 100.0 * f < 0.25;
    if (f < 0.2)
        cq.varChangent = false;
}

/** « Build » : ce que devient ce reglage, -1 s'il ne bouge pas. */
static float valeurDeBase (int i) noexcept
{
    using namespace dds;
    if (i == vForme)
        return 4.0f; // AAAA
    if (i == vVariation || i == vEvolution || i == vArc || i == vFills || (i >= vVar1 && i < vVar1 + 4))
        return 0.0f;
    return -1.0f;
}

/** L'effet qui passe par ce reglage : suspendu, le reglage compte pour zero. */
static uint32_t effetDe (int i) noexcept
{
    using P = PluginProcessor;
    return i >= dds::vVar1 && i < dds::vVar1 + 4 ? P::eVariations : i == dds::vFills ? P::eFills : i == dds::vArc ? P::eArc : i == dds::vEvolution ? P::eEvolution : 0u;
}

float PluginProcessor::valeurJouee (int i, uint32_t sansEnPlus) const noexcept
{
    const float v = pVal[(size_t) i]->load();
    if (integration == nullptr)
        return v;
    const uint32_t sans = suspendus.load (std::memory_order_relaxed) | sansEnPlus;
    if ((effetDe (i) & sans) != 0)
        return 0.0f;
    if ((sans & eBuild) == 0 && baseMasque.load (std::memory_order_relaxed) != 0 && valeurDeBase (i) >= 0.0f)
        return valeurDeBase (i);
    const float d = (sans & eMacros) != 0 ? 0.0f : integration->decalage (i);
    if (std::abs (d) < 1.0e-3f || paramVal[(size_t) i] == nullptr)
        return v;
    const auto& plage = paramVal[(size_t) i]->getNormalisableRange();
    return plage.snapToLegalValue (juce::jlimit (plage.start, plage.end, v + d));
}

float PluginProcessor::pousseVers (const juce::String& id) const
{
    if (integration == nullptr)
        return -1.0f;
    const auto* p = apvts.getParameter (id);
    if (id == "vie")
        return std::abs (vieJouee() - pVie->load()) < 0.5f || p == nullptr ? -1.0f : p->convertTo0to1 (vieJouee());
    for (int i = 0; i < dds::nbValeurs; ++i)
        if (p != nullptr && paramVal[(size_t) i] == p)
            return std::abs (integration->decalage (i)) < 0.5f ? -1.0f : p->convertTo0to1 (valeurJouee (i));
    return -1.0f;
}

float PluginProcessor::vieJouee() const noexcept
{
    return integration == nullptr ? pVie->load() : juce::jlimit (0.0f, 100.0f, pVie->load() + integration->decalage (dds::nbValeurs));
}

void PluginProcessor::ajouterMacros (float* val) const noexcept
{
    if (integration == nullptr)
        return;
    const uint32_t sans = suspendus.load (std::memory_order_relaxed);
    for (int i = 0; i < dds::nbValeurs; ++i)
        if (const float d = (sans & eMacros) != 0 ? 0.0f : integration->decalage (i); std::abs (d) >= 1.0e-3f && paramVal[(size_t) i] != nullptr)
        {
            const auto& plage = paramVal[(size_t) i]->getNormalisableRange();
            val[i] = plage.snapToLegalValue (juce::jlimit (plage.start, plage.end, val[i] + d));
        }
    if ((sans & eBuild) == 0 && baseMasque.load (std::memory_order_relaxed) != 0)
        for (int i = 0; i < dds::nbValeurs; ++i)
            if (valeurDeBase (i) >= 0.0f)
                val[i] = valeurDeBase (i);
    for (int i = 0; i < dds::nbValeurs; ++i)
        if ((effetDe (i) & sans) != 0)
            val[i] = 0.0f;
}

void PluginProcessor::reglerVie (Jeu& J) const noexcept
{
    J.vie = juce::jlimit (0.0, 2.0, vieJouee() / 50.0 * (1.0 + 0.25 * palierVie));
    J.vieFills = pVieFills->load() / 50.0;
    J.vieCourbes = pVieCourbes->load() / 50.0;
    static constexpr int R[] = { 0, 4, 8, 16 };
    J.retour = R[juce::jlimit (0, 3, static_cast<int> (pRetour->load()))];
    J.regles = reglesActives.load();
    J.carte = carteNotes.load();
    J.leger = integration != nullptr;
    if (J.leger && J.doses == nullptr)
    {
        // hors lecture (export, apercu) : la meme evolution, a la dose du moment pour tous les cycles
        struct Vides
        {
            dds::Evolution::Doses d;
            Vides() noexcept
            {
                for (auto& x : d)
                    x.store (-1.0f);
            }
        };
        static const Vides vides;
        J.doses = &vides.d;
    }
    J.sans = integration != nullptr ? suspendus.load (std::memory_order_relaxed) : 0u;
    J.base = (J.sans & eBuild) != 0 ? 0u : baseMasque.load (std::memory_order_relaxed);
    for (int v = 0; v < dds::maxPistes; ++v)
        J.sons[v] = sonMoteur[(size_t) v].load (std::memory_order_relaxed);
}

void PluginProcessor::reglerRegles (uint32_t m)
{
    reglesActives = m;
    // choix par defaut des prochaines instances, gardé sur le poste
    const auto f = dossierBibliotheque().getChildFile ("preferences.xml");
    f.getParentDirectory().createDirectory();
    juce::XmlElement x ("PREFERENCES");
    if (auto ancien = juce::XmlDocument::parse (f))
        x = *ancien;
    x.setAttribute (integration != nullptr ? "regles_drum_machine" : "regles", static_cast<int> (m));
    x.writeTo (f);
}

void PluginProcessor::Jeu::calculer() noexcept
{
    r = dds::reglagesDe (x.val, x.decalage, &x.ed);
    r.regles = regles;
    r.leger = leger;
    std::copy (std::begin (sons), std::end (sons), std::begin (r.son));
    const int avantN = N;
    const auto avantKit = kit;
    const double avantEvolution = evolution;
    N = r.pas;
    p = dds::dureePas (N);
    cq = dds::calquesDe (x.val);
    dds::calquesEditions (cq, x.ed);
    dds::calquesStructure (cq, st);
    kit = dds::kitDe (r);
    dds::appliquerCarte (kit, static_cast<dds::Carte> (carte));
    evolution = x.val[dds::vEvolution] / 100.0;
    {
        dds::Reglages rv = r;
        appliquerVie (vie * 50.0, vieFills * 50.0, vieCourbes * 50.0, rv, cq, evolution);
        if (fillTenu)
        {
            cq.main = false;
            std::fill (std::begin (cq.fill), std::end (cq.fill), true);
            cq.longueurFill = 16;
        }
        r.courbesVivantes = rv.courbesVivantes;
        r.variation = rv.variation; // la variation ne change pas la generation, seulement la lecture (ornements)
    }
    dds::generer (r, a, b, &x.ed);
    arc.vider();
    arcCycle = -1;
    // autre mesure ou autres sons : l'ancienne evolution ne va plus avec, on refait tout de suite
    if (parTranches && (doses != nullptr || (evolution > 0.0 && avantEvolution > 0.0)) && evo.cycle > parBloc && N == avantN
        && std::memcmp (avantKit.note, kit.note, sizeof (kit.note)) == 0)
    {
        if (enRattrapage)
            encore = true; // celle en cours se finit d'abord, sinon un reglage qui bouge sans arret n'arriverait jamais
        else
            repartir();
        return;
    }
    enRattrapage = encore = false;
    evo.cycle = -1;
    evo.cyclePrec = -1;
}

void PluginProcessor::Jeu::repartir() noexcept
{
    rNouvelle = r;
    evolutionNouvelle = evolution;
    nouvelle.depart (x.ed, a, b);
    viseRattrapage = cycleVise;
    enRattrapage = true;
    encore = false;
}

void PluginProcessor::Jeu::rattraper (int nbMax) noexcept
{
    if (! enRattrapage)
        return;
    // Retour en arriere (boucle) : la partie B n'est ecrite que pres du cycle vise, on repart. Un cycle d'ecart est normal,
    // la lecture en avance demande aussi le suivant.
    if (cycleVise < viseRattrapage - 1)
        repartir();
    viseRattrapage = std::max (viseRattrapage, cycleVise);
    if (! nouvelle.avancer (rNouvelle, evolutionNouvelle, viseRattrapage, nbMax, doses))
        return;
    evo = nouvelle;
    arc.vider();
    arcCycle = -1;
    enRattrapage = false;
    if (encore)
        repartir();
}

int PluginProcessor::Jeu::cycleDe (int bar) const noexcept
{
    // 0.12 : retour a l'idee, l'evolution repart du pattern tous les `retour` cycles
    using E = dds::Evolution;
    const int cy0 = std::max (0, (bar + sautEvo) / 4);
    if (doses == nullptr)
        return evolution > 0.0 ? std::min (retour > 0 ? cy0 % retour : cy0, E::maxCycles) : 0;
    if ((sans & eEvolution) != 0)
        return 0;
    const int cy = cy0 % (retour > 0 ? std::min (retour, E::maxCycles) : E::maxCycles); // elle ne s'arrete jamais : au bout, un nouveau depart
    for (int c = 1; c <= cy; ++c)
        if (E::doseDe (*doses, c, evolution) > 0.0)
            return cy;
    return 0;
}

/** Fil audio : cette mesure joue. Son cycle garde la dose du moment. */
void PluginProcessor::noterCycle (int bar) noexcept
{
    if (jeu->doses == nullptr)
        return;
    using E = dds::Evolution;
    const int tour = jeu->retour > 0 ? std::min (jeu->retour, E::maxCycles) : E::maxCycles;
    const int cy = std::max (0, (bar + jeu->sautEvo) / 4) % tour;
    if (cy != cycleNote)
    {
        if (cy < cycleNote)
            for (int c = cy + 1; c <= E::maxCycles; ++c)
                dosesEvo[(size_t) c].store (-1.0f, std::memory_order_relaxed);
        for (int c = 1; c <= cy; ++c)
            if (auto& d = dosesEvo[(size_t) c]; d.load (std::memory_order_relaxed) < 0.0f)
                d.store ((float) jeu->evolution, std::memory_order_relaxed);
        cycleNote = cy;
        sautEvoVu.store (jeu->sautEvo);
    }
    if (const int vu = jeu->cycleDe (bar); vu != cycleEvoVu.exchange (vu))
        versionEvo.fetch_add (1);
}

void PluginProcessor::reposerEvolution (int cycle) noexcept
{
    for (int c = 0; c <= dds::Evolution::maxCycles; ++c)
        dosesEvo[(size_t) c].store (c <= cycle ? 0.0f : -1.0f, std::memory_order_relaxed);
    for (auto& j : jeux)
    {
        j.evo.cycle = j.evo.cyclePrec = -1;
        j.enRattrapage = j.encore = false;
        j.arc.vider();
        j.arcCycle = -1;
    }
    cycleNote = cycle;
    cycleEvoVu.store (0);
    versionEvo.fetch_add (1);
}

bool PluginProcessor::evoluerVue (dds::Evolution& e, const dds::Reglages& r, dds::Motif& a, dds::Motif& b) const
{
    const int cy = cycleEvolution();
    if (cy <= 0)
        return false;
    const dds::Motif *A, *B;
    e.cycle = e.cyclePrec = -1;
    e.aller (r, 0.0, editionsUI, a, b, cy, A, B, &dosesEvo); // une dose pas encore notee ne compte pas
    a = *A;
    b = *B;
    return true;
}

void PluginProcessor::Jeu::motifs (int bar, bool arcPermis, const dds::Motif*& A, const dds::Motif*& B) noexcept
{
    A = &a;
    B = &b;
    const dds::Editions* ed = &x.ed;
    const int cy = cycleDe (bar);
    cycleVise = cy;
    if (cy > 0)
    {
        evo.aller (r, evolution, x.ed, a, b, cy, A, B, doses);
        ed = cy == evo.cyclePrec ? &evo.edPrec : &evo.ed;
    }
    if (cq.arc > 0 && arcPermis)
    {
        if (arcCycle != cy)
        {
            arc.vider();
            arcCycle = cy;
        }
        const dds::Motif *baseA = A, *baseB = B;
        arc.motifs (r, ed, dds::arcQ (cq, bar), *baseA, *baseB, A, B);
    }
}

dds::Reglages PluginProcessor::reglages() const
{
    float val[dds::nbValeurs];
    int32_t dec[dds::nbPistes];
    for (int i = 0; i < dds::nbValeurs; ++i)
        val[i] = valeurJouee (i);
    for (int v = 0; v < dds::nbPistes; ++v)
        dec[v] = decalage[(size_t) v].load (std::memory_order_relaxed);
    auto r = dds::reglagesDe (val, dec, &editionsUI);
    std::copy (std::begin (kitPerso.son), std::end (kitPerso.son), std::begin (r.son));
    dds::Calques cq;
    double e = 0.0;
    appliquerVie (vieJouee(), pVieFills->load(), pVieCourbes->load(), r, cq, e);
    r.regles = reglesActives.load();
    r.leger = integration != nullptr;
    return r;
}

dds::Calques PluginProcessor::calques() const
{
    float val[dds::nbValeurs];
    for (int i = 0; i < dds::nbValeurs; ++i)
        val[i] = valeurJouee (i);
    auto c = dds::calquesDe (val);
    dds::calquesEditions (c, editionsUI);
    dds::calquesStructure (c, structureUI);
    dds::Reglages r;
    double e = 0.0;
    appliquerVie (vieJouee(), pVieFills->load(), pVieCourbes->load(), r, c, e);
    return c;
}

bool PluginProcessor::piste_muette (int v) const
{
    if (v >= dds::nbPistes)
        return v < dds::maxPistes && editionsUI.muetLibre[v - dds::nbPistes] != 0;
    return pMuet[(size_t) v]->load() > 0.5f;
}

void PluginProcessor::basculerMuet (int v)
{
    if (v < 0 || v >= dds::nbActives (&editionsUI))
        return;
    if (v < dds::nbPistes)
    {
        auto* p = apvts.getParameter ("muet_" + juce::String (v + 1));
        p->beginChangeGesture();
        p->setValueNotifyingHost (piste_muette (v) ? 0.0f : 1.0f);
        p->endChangeGesture();
        return;
    }
    auto& m = editionsUI.muetLibre[v - dds::nbPistes];
    m = m ? 0 : 1;
    publierEditions();
}

bool PluginProcessor::groupeMuet (int g) const
{
    const int a = debutGroupe (g), b = finGroupe (g);
    if (a >= b)
        return false;
    for (int v = a; v < b; ++v)
        if (! piste_muette (v))
            return false;
    return true;
}

bool PluginProcessor::groupeSolo (int g) const
{
    const int a = debutGroupe (g), b = finGroupe (g);
    if (a >= b)
        return false;
    for (int v = a; v < b; ++v)
        if (editionsUI.solo[v] == 0)
            return false;
    return true;
}

void PluginProcessor::basculerMuetGroupe (int g)
{
    const int a = debutGroupe (g), b = finGroupe (g);
    const bool couper = ! groupeMuet (g);
    for (int v = a; v < b; ++v)
        if (piste_muette (v) != couper)
            basculerMuet (v);
}

void PluginProcessor::basculerSoloGroupe (int g)
{
    const int a = debutGroupe (g), b = finGroupe (g);
    if (a >= b)
        return;
    pousserAnnulation();
    const uint8_t s = groupeSolo (g) ? 0 : 1;
    for (int v = a; v < b; ++v)
        editionsUI.solo[v] = s;
    publierEditions();
}

void PluginProcessor::basculerMesure (int k)
{
    if (k < 0 || k > 3)
        return;
    const auto m = static_cast<uint8_t> (editionsUI.mesuresCoupees ^ (1u << k));
    if ((m & 15) == 15)
        return; // au moins une mesure joue
    pousserAnnulation();
    editionsUI.mesuresCoupees = m;
    publierEditions();
}

void PluginProcessor::doserFill (int t, int pourcent)
{
    if (t < 0 || t >= 9)
        return;
    editionsUI.doseFill[t] = static_cast<uint8_t> (1 + juce::jlimit (0, 200, pourcent));
    publierEditions();
}

void PluginProcessor::doserVar (int i, int pourcent)
{
    if (i < 0 || i >= 4)
        return;
    editionsUI.doseVar[i] = static_cast<uint8_t> (1 + juce::jlimit (0, 200, pourcent));
    publierEditions();
}

void PluginProcessor::dosagesParDefaut()
{
    pousserAnnulation();
    for (auto& d : editionsUI.doseFill)
        d = 0;
    for (auto& d : editionsUI.doseVar)
        d = 0;
    publierEditions();
}

void PluginProcessor::ecrireCases (int partie, const std::vector<CasePas>& cases)
{
    if (partie < 0 || partie > 1 || cases.empty())
        return;
    pousserAnnulation();
    const int n = dds::nbActives (&editionsUI);
    for (const auto& c : cases)
        if (c.v >= 0 && c.v < n && c.s >= 0 && c.s < dds::maxPas && ! editionsUI.verrou[c.v])
        {
            editionsUI.def[partie][c.v][c.s] = marqueMain();
            editionsUI.pas[partie][c.v][c.s] = c.x;
        }
    publierEditions();
    memoireActive = -1;
}

void PluginProcessor::updateTrackProperties (const TrackProperties& proprietes)
{
    {
        const juce::SpinLock::ScopedLockType l (verrouNom);
        nomPisteDaw = proprietes.name.value_or (juce::String());
    }
    juce::MessageManager::callAsync ([this, sp = juce::WeakReference<PluginProcessor> (this)] {
        if (sp != nullptr)
            annoncerPiste();
    });
}

//==============================================================================
// 0.17 : roles, clave, swing par groupe
int PluginProcessor::roleEffectif (int v) const
{
    const auto r = reglages();
    const auto kit = dds::kitDe (r);
    dds::roles::Role ro[dds::maxPistes];
    dds::rolesDuKit (dds::styleDuRang (r.style), kit, r.role, ro);
    return v >= 0 && v < dds::maxPistes ? ro[v] : 0;
}

void PluginProcessor::reglerRole (int v, int role)
{
    if (v < 0 || v >= dds::maxPistes || role < 0 || role >= dds::roles::nbRoles || editionsUI.role[v] == role)
        return;
    pousserAnnulation();
    editionsUI.role[v] = static_cast<uint8_t> (role);
    publierEditions();
}

int PluginProcessor::claveDuStyle() const
{
    const auto r = reglages();
    return dds::roles::modeleDuStyle (dds::styleDuRang (r.style), r.graine);
}

void PluginProcessor::reglerClaveModele (int m, bool annulable)
{
    if (m < 0 || m >= dds::roles::nbModeles || editionsUI.claveModele == m)
        return;
    if (annulable)
        pousserAnnulation();
    editionsUI.claveModele = static_cast<uint8_t> (m);
    publierEditions();
}

void PluginProcessor::reglerClaveDose (int pourcent)
{
    const auto v = static_cast<uint8_t> (1 + juce::jlimit (0, 100, pourcent));
    if (editionsUI.claveDose == v)
        return;
    editionsUI.claveDose = v; // l'annulation est posee par debutGeste au debut du glisser
    publierEditions();
}

void PluginProcessor::reglerSwingGroupe (int g, int pourcent, bool annulable)
{
    if (g < 0 || g >= 5)
        return;
    const auto v = static_cast<uint8_t> (pourcent <= 0 ? 0 : 1 + juce::jlimit (50, 75, pourcent));
    if (editionsUI.swingDe (g) == v)
        return;
    if (annulable)
        pousserAnnulation();
    editionsUI.swingDe (g) = v;
    publierEditions();
}

void PluginProcessor::reglerPlaceGroupe (int g, int ms, bool annulable)
{
    if (g < 0 || g >= 5)
        return;
    const auto v = static_cast<int8_t> (juce::jlimit (-20, 30, ms));
    if (editionsUI.placeDe (g) == v)
        return;
    if (annulable)
        pousserAnnulation();
    editionsUI.placeDe (g) = v;
    publierEditions();
}

uint32_t PluginProcessor::claveJouee() const
{
    const auto r = reglages();
    if (r.claveExt[0] != 0)
        return r.claveExt[0];
    return dds::roles::masque (r.claveModele > 0 ? r.claveModele : dds::roles::modeleDuStyle (dds::styleDuRang (r.style), r.graine), r.pas, 0);
}

void PluginProcessor::publierClave()
{
    namespace bo = droz::boson;
    claveVueMs = juce::Time::getMillisecondCounter();
    const uint64_t maintenant = (uint64_t) claveVueMs + 1;
    const int N = dds::pasDeMesure (pVal[(size_t) dds::vMesure]->load());
    // la clave imposee par Cosmogony, ramenee a notre mesure
    bo::Clave k;
    uint8_t ext[8] {}, extPas = 0;
    if (suitClaveCosmogony.load() && clavesBoson.claveDuMorceau (k, maintenant, instanceBoson) && k.impose != 0)
    {
        extPas = static_cast<uint8_t> (N);
        for (int m = 0; m < 2; ++m)
        {
            const uint32_t src = k.accents[m % std::max<int> (1, k.mesures)];
            uint32_t dst = 0;
            for (int s = 0; s < N; ++s)
                if (((s * k.pas) % N) == 0 && ((src >> ((s * k.pas) / N)) & 1u) != 0)
                    dst |= 1u << s;
            for (int b = 0; b < 4; ++b)
                ext[m * 4 + b] = static_cast<uint8_t> ((dst >> (8 * b)) & 0xff);
        }
    }
    claveDeCosmogony = extPas != 0;
    if (extPas != editionsUI.claveExtPas || std::memcmp (ext, editionsUI.claveExt, sizeof (ext)) != 0)
    {
        editionsUI.claveExtPas = extPas;
        std::memcpy (editionsUI.claveExt, ext, sizeof (ext));
        publierEditions();
    }
    // la notre, pour Orbiter, Biocycles et Cosmogony (vide si les roles sont coupes)
    if (horsLigne.load())
        return;
    if (maCaseClave == nullptr)
        maCaseClave = clavesBoson.prendre (instanceBoson, maintenant);
    if (maCaseClave != nullptr)
    {
        bo::Clave c;
        c.source = bo::Source::drumSequencer;
        c.pas = static_cast<uint8_t> (N);
        c.mesures = 1;
        c.accents[0] = claveDose() > 0 ? claveJouee() : 0u;
        c.noiresParMesure = N * dds::dureePas (N);
        c.origineNoires = 0.0;
        bo::Claves::ecrire (*maCaseClave, c, maintenant);
    }
}

/** Une note de la carte commune (droz/gestes.h), recue en MIDI (fil audio) ou de la tablette (fil de l'interface) : elle
    ne pose qu'une demande, la suite se fait au meme endroit dans les deux cas. */
void PluginProcessor::commanderNote (int note) noexcept
{
    using C = droz::gestes::Commande;
    const auto lu = droz::gestes::lireNote (note);
    switch (lu.commande)
    {
        case C::memoire: commandeMemoire.store (lu.numero); break;
        case C::varier: commandeRegenerer.store (1); break;
        case C::varierPartie: commandeRegenerer.store (2 + lu.numero); break;
        case C::drop: dropDemande.store (true); break;
        case C::annulerDrop: // pendant l'impact (3) il n'y a plus rien a annuler : la demande lancerait un autre drop
            if (const int ph = dropPhase.load (std::memory_order_relaxed); ph != 0 && ph != 3) dropDemande.store (true);
            break;
        case C::freeze: commandeFreeze.store (true); break;
        case C::developper: commandeGeste.store (1); break;
        case C::contraster: commandeGeste.store (2); break;
        case C::depouiller: commandeGeste.store (3); break;
        case C::garder: commandeGeste.store (4); break;
        case C::revenir: commandeGeste.store (5); break;
        default: break;
    }
}

void PluginProcessor::annoncerPiste()
{
    juce::String nom;
    {
        const juce::SpinLock::ScopedLockType l (verrouNom);
        nom = nomPisteDaw;
    }
    if (nom.isEmpty())
        nom = "Drum Sequencer";
    pisteAnnonceeMs = juce::Time::getMillisecondCounter();
    if (horsLigne.load())
        return;
    mappeur->nommer (nom); // 24/12 : le nom de la piste dans la facade de Cosmogony
    pistesBoson.poser (instanceBoson, droz::boson::Source::drumSequencer, nom.toRawUTF8(), (uint64_t) juce::Time::getMillisecondCounter() + 1);
}

void PluginProcessor::inscrireLive()
{
    inscritMs = juce::Time::getMillisecondCounter();
    if (horsLigne.load())
        return;
    juce::String nom;
    {
        const juce::SpinLock::ScopedLockType l (verrouNom);
        nom = nomPisteDaw;
    }
    if (nom.isEmpty())
        nom = "Drum Sequencer";
    droz::boson::v2::Identite id;
    id.source = droz::boson::Source::drumSequencer;
    id.role = droz::boson::v2::Role::batterie;
    id.bus = droz::boson::v2::busDuRole (id.role);
    droz::boson::v2::detail::copierNom (id.nom, nom.toRawUTF8());
    live2->inscrire (instanceBoson, id, (uint64_t) juce::Time::getMillisecondCounter() + 1);
}

void PluginProcessor::suivreDrumMachine()
{
    if (integration != nullptr)
        return; // elle donne son kit elle-meme (suivreKit)
    droz::kit::Kit k;
    const bool vue = kitsBoson.lire (droz::boson::Source::drumMachine, k, (uint64_t) juce::Time::getMillisecondCounter() + 1) != 0;
    drumMachineVue = vue;
    if (! vue || carteNotes.load() != (int) dds::Carte::drozDrumMachine)
    {
        signatureDM = 0;
        return;
    }
    suivreKit (k, true);
}

void PluginProcessor::suivreKit (const droz::kit::Kit& k, bool annulable)
{
    uint64_t sig = 1469598103934665603ull;
    int n = 0;
    for (int v = 0; v < droz::kit::maxPistes; ++v)
    {
        const auto& p = k.pistes[(size_t) v];
        if (p.active)
            n = v + 1;
        for (const uint8_t b : { p.active, (uint8_t) p.son, p.note, p.groupe })
            sig = (sig ^ b) * 1099511628211ull;
    }
    for (const auto& g : k.groupes)
    {
        sig = (sig ^ (uint8_t) (g.couleur + 1)) * 1099511628211ull;
        for (const char c : g.nom)
            sig = (sig ^ (uint8_t) c) * 1099511628211ull;
    }
    if (sig == signatureDM || n == 0)
        return;
    signatureDM = sig;
    if (annulable)
        pousserAnnulation();
    n = juce::jlimit (dds::nbPistes, dds::maxPistes, n);
    if (dds::nbActives (&editionsUI) < n || integration != nullptr)
        editionsUI.ajoutees = (uint8_t) (n - dds::nbPistes);
    for (int v = 0; v < n; ++v)
    {
        const auto& p = k.pistes[(size_t) v];
        if (! p.active || (int) p.son >= droz::kit::nbSons)
            continue;
        kitPerso.son[v] = (int8_t) p.son;
        kitPerso.groupe[v] = (int8_t) juce::jlimit (0, droz::kit::maxGroupes - 1, (int) p.groupe);
        editionsUI.note[v] = (uint8_t) juce::jlimit (1, 127, (int) p.note);
    }
    for (int g = 0; g < droz::kit::maxGroupes; ++g)
        if (k.groupes[(size_t) g].actif)
            kitPerso.groupes[g] = k.groupes[(size_t) g];
    ++versionKit;
    publierSons();
    publierEditions();
}

void PluginProcessor::publierScenes()
{
    suivreDrumMachine();
    if (horsLigne.load())
        return;
    auto m = std::make_unique<droz::boson::MemoiresPubliees>();
    for (int g = 0; g < droz::boson::nbGalaxiesScenes && g < nbBanques; ++g)
        for (int c = 0; c < 16; ++c)
        {
            const auto& mem = memoire (g * 16 + c);
            m->poser (g, c, mem.pleine, mem.nom.toRawUTF8());
        }
    kitsBoson.publier (instanceBoson, droz::boson::Source::drumSequencer, kitPublie(), (uint64_t) juce::Time::getMillisecondCounter() + 1);
    m->galaxie = (int8_t) juce::jlimit (0, 15, banqueVue.load());
    const int a = memoireActive.load();
    m->caseActive = (int8_t) (a >= 0 && a / 16 == m->galaxie ? a % 16 : -1);
    scenesBoson->publier (instanceBoson, droz::boson::Source::drumSequencer, *m, (uint64_t) juce::Time::getMillisecondCounter());
}

void PluginProcessor::ajouterPiste()
{
    if (integration != nullptr)
        return integration->ajouterPiste();
    if (editionsUI.ajoutees >= dds::maxPistes - dds::nbPistes)
        return;
    pousserAnnulation();
    const int v = dds::nbPistes + editionsUI.ajoutees;
    for (int ab = 0; ab < 2; ++ab)
        for (int s = 0; s < dds::maxPas; ++s)
            editionsUI.def[ab][v][s] = 0;
    editionsUI.verrou[v] = false;
    editionsUI.longueur[v] = 0;
    editionsUI.note[v] = editionsUI.sortiePitch[v] = editionsUI.ccPitch[v] = editionsUI.ampPitch[v] = editionsUI.solo[v] = editionsUI.evolue[v] = 0;
    editionsUI.muetLibre[v - dds::nbPistes] = 0;
    editionsUI.decalageLibre[v - dds::nbPistes] = 0;
    kitPerso.son[v] = kitPerso.groupe[v] = -1; // 0.29 : la place de la Drum Machine (rim, tom, crash, peau)
    ++versionKit;
    publierSons();
    ++editionsUI.ajoutees;
    publierEditions();
}

void PluginProcessor::retirerPiste (int v)
{
    const int n = dds::nbActives (&editionsUI);
    if (integration != nullptr)
        return integration->retirerPiste (v);
    if (v < dds::nbPistes || v >= n)
        return;
    pousserAnnulation();
    auto& e = editionsUI;
    for (int w = v; w < n - 1; ++w) // les pistes suivantes remontent d'un cran
    {
        for (int ab = 0; ab < 2; ++ab)
            for (int s = 0; s < dds::maxPas; ++s)
            {
                e.def[ab][w][s] = e.def[ab][w + 1][s];
                e.pas[ab][w][s] = e.pas[ab][w + 1][s];
                e.fige[ab][w][s] = e.fige[ab][w + 1][s];
            }
        e.verrou[w] = e.verrou[w + 1];
        e.longueur[w] = e.longueur[w + 1];
        e.note[w] = e.note[w + 1];
        e.sortiePitch[w] = e.sortiePitch[w + 1];
        e.ccPitch[w] = e.ccPitch[w + 1];
        e.ampPitch[w] = e.ampPitch[w + 1];
        e.solo[w] = e.solo[w + 1];
        e.muetLibre[w - dds::nbPistes] = e.muetLibre[w + 1 - dds::nbPistes];
        e.decalageLibre[w - dds::nbPistes] = e.decalageLibre[w + 1 - dds::nbPistes]; // 0.30 : la graine suit sa piste
        kitPerso.son[w] = kitPerso.son[w + 1]; // 0.28 : le son et le groupe suivent leur piste
        kitPerso.groupe[w] = kitPerso.groupe[w + 1];
    }
    kitPerso.son[n - 1] = kitPerso.groupe[n - 1] = -1;
    e.decalageLibre[n - 1 - dds::nbPistes] = 0;
    ++versionKit;
    publierSons();
    --e.ajoutees;
    // courbes qui visaient cette piste : elles passent a "Tout" ; les suivantes suivent leur piste
    for (int i = 0; i < e.courbes.nb; ++i)
    {
        auto& c = e.courbes.c[i];
        const int t = c.cible - dds::courbes::ciblePiste;
        if (t == v)
            c.cible = dds::courbes::gTout;
        else if (t > v && t < dds::maxPistes)
            --c.cible;
    }
    publierEditions();
}

//==============================================================================
// Fil de l'interface : pattern complet, annulation, edition, memoires
dds::Instantane PluginProcessor::instantane() const
{
    dds::Instantane x;
    for (int i = 0; i < dds::nbValeurs; ++i)
        x.val[i] = pVal[(size_t) i]->load();
    for (int v = 0; v < dds::nbPistes; ++v)
        x.decalage[v] = decalage[(size_t) v].load();
    x.ed = editionsUI;
    return x;
}

void PluginProcessor::appliquer (const dds::Instantane& x)
{
    // le menu Style suit le parametre : il ne doit pas relancer choisirStyle (qui efface les notes)
    const juce::ScopedValueSetter<bool> sv (enApplication, true);
    for (int i = 0; i < dds::nbValeurs; ++i)
        if (auto* p = paramVal[(size_t) i]; p != nullptr && std::abs (p->convertFrom0to1 (p->getValue()) - x.val[i]) > 1.0e-4f)
            p->setValueNotifyingHost (p->convertTo0to1 (x.val[i]));
    for (int v = 0; v < dds::nbPistes; ++v)
        decalage[(size_t) v] = x.decalage[v];
    editionsUI = x.ed;
    if (integration != nullptr)
        signatureDM = 0;
    publierEditions();
}

void PluginProcessor::modifierStructure (const std::function<void (dds::Structure&)>& f)
{
    f (structureUI);
    publierEditions();
}

int PluginProcessor::longueurArc() const noexcept
{
    return calques().arc;
}

juce::StringArray PluginProcessor::pistesDuLive() const
{
    juce::StringArray noms;
    char nom[droz::boson::tailleNomPiste];
    for (const auto& a : instancesVues)
        if (const uint64_t inst = a.load (std::memory_order_relaxed); inst != 0 && pistesBoson.lire (inst, nom))
            noms.addIfNotAlreadyThere (juce::String::fromUTF8 (nom));
    noms.sortNatural();
    return noms;
}

bool PluginProcessor::lieARiff (int role) const
{
    uint64_t qui[1];
    const auto s = structure();
    return s.lien[role] != 0 && pistesBoson.chercher (droz::boson::Source::riff, s.lienNom[role], qui, 1) > 0;
}

bool PluginProcessor::nomDuVoisin (uint32_t bas, juce::String& n) const
{
    char nom[droz::boson::tailleNomPiste];
    for (const auto& a : instancesVues)
        if (const uint64_t inst = a.load (std::memory_order_relaxed); inst != 0 && (uint32_t) (inst & 0xffffffull) == bas && pistesBoson.lire (inst, nom))
        {
            n = juce::String::fromUTF8 (nom);
            return true;
        }
    return false;
}

void PluginProcessor::resoudreLiens()
{
    char nom[droz::boson::tailleNomPiste];
    for (int ro = 0; ro < 5; ++ro)
    {
        uint32_t trouve = 0;
        if (structureUI.lien[ro] != 0)
            for (const auto& a : instancesVues)
                if (const uint64_t inst = a.load (std::memory_order_relaxed); inst != 0 && pistesBoson.lire (inst, nom)
                                                                              && dds::inter::hashNom (nom) == structureUI.lien[ro])
                {
                    trouve = static_cast<uint32_t> (inst & 0xffffffull);
                    break;
                }
        lienInstance[(size_t) ro].store (trouve, std::memory_order_relaxed);
    }
}

bool PluginProcessor::lienEntendu (int role) const noexcept
{
    if (role < 1 || role > 5)
        return false;
    const auto vu = lienVuMs[(size_t) role - 1].load (std::memory_order_relaxed);
    return vu != 0 && juce::Time::getMillisecondCounter() - vu < 2000;
}

int PluginProcessor::premierePisteDuRole (int role) const
{
    for (int v = 0; v < nbPistesActives(); ++v)
        if (roleEffectif (v) == role)
            return v;
    return -1;
}

static void sansMarqueMain (dds::Editions& e) noexcept
{
    for (auto& partie : e.def)
        for (auto& piste : partie)
            for (auto& d : piste)
                d = d == 2 ? 1 : d;
}

void PluginProcessor::publierEditions()
{
    ++versionUI;
    if (integration == nullptr) // un projet ou un pattern venu de la Drum Machine : ici, dessine ou ecrit, c'est pareil
        sansMarqueMain (editionsUI);
    {
        const juce::SpinLock::ScopedLockType l (verrouPartage);
        editionsPartagees = editionsUI;
        structurePartagee = structureUI;
    }
    versionEditions.store (versionUI, std::memory_order_release);
}

void PluginProcessor::pousserAnnulation()
{
    annulations.push_back (instantane());
    if (annulations.size() > 100)
    {
        annulations.erase (annulations.begin());
        ++annulationsOubliees;
    }
    retablissements.clear();
    if (integration != nullptr && ! enPreparation.load()) // une preparation rend ensuite les deux listes telles quelles
        integration->copiesOubliees();
}

void PluginProcessor::debutGeste() { pousserAnnulation(); }

void PluginProcessor::ecrirePas (int partie, int v, int s, const dds::Pas& x)
{
    if (partie < 0 || partie > 1 || v < 0 || v >= dds::nbActives (&editionsUI) || s < 0 || s >= dds::maxPas)
        return;
    editionsUI.def[partie][v][s] = marqueMain();
    editionsUI.pas[partie][v][s] = x;
    publierEditions();
}

/** Toute une piste reglee d'un coup : ses notes comptent comme dessinees, ses vides restent ouverts aux variations. */
void PluginProcessor::marquer (int partie, int v, int s, bool note) noexcept
{
    auto& d = editionsUI.def[partie][v][s];
    d = note || d == 2 ? marqueMain() : (uint8_t) 1;
}

void PluginProcessor::ecrirePiste (int v, const dds::Pas (&pas)[2][dds::maxPas], int n)
{
    if (v < 0 || v >= dds::nbActives (&editionsUI))
        return;
    pousserAnnulation();
    for (int ab = 0; ab < 2; ++ab)
        for (int s = 0; s < std::min (n, dds::maxPas); ++s)
        {
            marquer (ab, v, s, pas[ab][s].on);
            editionsUI.pas[ab][v][s] = pas[ab][s];
        }
    publierEditions();
    memoireActive = -1;
}

void PluginProcessor::ecrirePartiePiste (int partie, int v, const dds::Pas* pas, int n, bool annuler)
{
    if (partie < 0 || partie > 1 || v < 0 || v >= dds::nbActives (&editionsUI))
        return;
    if (annuler)
        pousserAnnulation();
    for (int s = 0; s < std::min (n, dds::maxPas); ++s)
    {
        marquer (partie, v, s, pas[s].on);
        editionsUI.pas[partie][v][s] = pas[s];
    }
    publierEditions();
    memoireActive = -1;
}

void PluginProcessor::oublierPas (int partie, int v, int s)
{
    if (partie < 0 || partie > 1 || v < 0 || v >= dds::nbActives (&editionsUI) || s < 0 || s >= dds::maxPas)
        return;
    editionsUI.def[partie][v][s] = 0;
    publierEditions();
}

void PluginProcessor::effacerEditions()
{
    pousserAnnulation();
    for (int v = 0; v < dds::nbPistes; ++v)
        if (! editionsUI.verrou[v])
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                    editionsUI.def[ab][v][s] = 0;
    publierEditions();
}

void PluginProcessor::verrouiller (int v, bool on)
{
    if (v < 0 || v >= dds::nbActives (&editionsUI) || editionsUI.verrou[v] == on)
        return;
    pousserAnnulation();
    if (on)
    {
        // la piste garde exactement ce qu'elle joue maintenant (A et B)
        static dds::Motif a, b; // fil de l'interface seulement
        dds::generer (reglages(), a, b, &editionsUI);
        for (int s = 0; s < dds::maxPas; ++s)
        {
            editionsUI.fige[0][v][s] = a.pistes[v].pas[s];
            editionsUI.fige[1][v][s] = b.pistes[v].pas[s];
        }
    }
    editionsUI.verrou[v] = on;
    publierEditions();
}

void PluginProcessor::tirerPiste (int v)
{
    if (v < 0 || v >= dds::nbActives (&editionsUI) || editionsUI.verrou[v])
        return;
    pousserAnnulation();
    if (v >= dds::nbPistes)
    {
        // 0.29 (metiers) : la piste ajoutee rejoue sa partie avec une autre graine (plus de coups au hasard)
        editionsUI.decalageLibre[v - dds::nbPistes] = (uint8_t) (1 + juce::Random::getSystemRandom().nextInt (254));
        for (int ab = 0; ab < 2; ++ab)
            for (int s = 0; s < dds::maxPas; ++s)
                editionsUI.def[ab][v][s] = 0;
        publierEditions();
        memoireActive = -1;
        return;
    }
    decalage[(size_t) v] = 1 + juce::Random::getSystemRandom().nextInt (9999);
    for (int s = 0; s < dds::maxPas; ++s)
        editionsUI.def[0][v][s] = 0;
    publierEditions();
    memoireActive = -1;
}

void PluginProcessor::reglerLongueur (int v, int pas)
{
    if (v < 0 || v >= dds::nbActives (&editionsUI))
        return;
    pas = (pas >= 2 && pas <= dds::maxPas) ? pas : 0;
    if (editionsUI.longueur[v] == pas)
        return;
    pousserAnnulation();
    editionsUI.longueur[v] = pas;
    editionsUI.polyAuto[v] = 0;
    publierEditions();
}

static uint8_t* champDe (dds::Editions& ed, int v, PluginProcessor::ChampPiste c) noexcept
{
    using C = PluginProcessor::ChampPiste;
    switch (c)
    {
        case C::note: return &ed.note[v];
        case C::sortiePitch: return &ed.sortiePitch[v];
        case C::ccPitch: return &ed.ccPitch[v];
        case C::ampPitch: return &ed.ampPitch[v];
        case C::solo: return &ed.solo[v];
        case C::evolue: return &ed.evolue[v];
    }
    return &ed.note[v];
}

void PluginProcessor::reglerPiste (int v, ChampPiste champ, int valeur)
{
    if (v < 0 || v >= dds::nbActives (&editionsUI))
        return;
    auto* c = champDe (editionsUI, v, champ);
    const auto nv = static_cast<uint8_t> (juce::jlimit (0, 127, valeur));
    if (*c == nv)
        return;
    pousserAnnulation();
    *c = nv;
    publierEditions();
}

int PluginProcessor::reglagePiste (int v, ChampPiste champ) const
{
    if (v < 0 || v >= dds::nbActives (&editionsUI))
        return 0;
    return *champDe (const_cast<dds::Editions&> (editionsUI), v, champ);
}

void PluginProcessor::modifierCourbe (int i, const dds::Courbe& c, bool nouvelleAnnulation)
{
    if (i < 0 || i >= editionsUI.courbes.nb)
        return;
    if (nouvelleAnnulation)
        pousserAnnulation();
    editionsUI.courbes.c[i] = c;
    dds::courbes::assainir (editionsUI.courbes);
    publierEditions();
}

void PluginProcessor::ajouterCourbe()
{
    using namespace dds::courbes;
    auto& cs = editionsUI.courbes;
    if (cs.nb >= dds::Courbes::max)
        return;
    pousserAnnulation();
    // premier couple (cible, parametre) pas encore pris, comme le prototype
    static constexpr uint8_t cand[][2] = { { gHats, decay }, { gPercus, filtre }, { gSnares, effet }, { gHats, pitch }, { gTout, filtre }, { gPercus, pan } };
    uint8_t cible = gTout, par = ccLibre;
    for (const auto& k : cand)
    {
        bool pris = false;
        for (int j = 0; j < cs.nb; ++j)
            pris = pris || (cs.c[j].cible == k[0] && cs.c[j].par == k[1]);
        if (! pris)
        {
            cible = k[0];
            par = k[1];
            break;
        }
    }
    cs.c[cs.nb++] = nouvelle (par, cible, 1 + juce::Random::getSystemRandom().nextInt (9999));
    cs.pretes = 1;
    publierEditions();
}

void PluginProcessor::supprimerCourbe (int i)
{
    auto& cs = editionsUI.courbes;
    if (i < 0 || i >= cs.nb)
        return;
    pousserAnnulation();
    for (int j = i; j + 1 < cs.nb; ++j)
    {
        cs.c[j] = cs.c[j + 1];
        nomsCourbes[(size_t) j] = nomsCourbes[(size_t) j + 1];
    }
    nomsCourbes[(size_t) cs.nb - 1] = {};
    cs.c[--cs.nb] = dds::Courbe {};
    publierEditions();
}

void PluginProcessor::courbeAuDe (int i)
{
    auto& cs = editionsUI.courbes;
    if (i < 0 || i >= cs.nb)
        return;
    pousserAnnulation();
    auto n = dds::courbes::nouvelle (cs.c[i].par, cs.c[i].cible, 1 + juce::Random::getSystemRandom().nextInt (9999));
    n.cc = cs.c[i].cc;
    n.on = cs.c[i].on;
    cs.c[i] = n;
    publierEditions();
}

void PluginProcessor::dessinerCourbe (int i)
{
    auto& cs = editionsUI.courbes;
    if (i < 0 || i >= cs.nb)
        return;
    auto J = std::make_unique<Jeu>();
    J->x = instantane();
    reglerVie (*J);
    J->calculer();
    dds::courbes::echantillonner (cs.c[i], J->r, J->kit, J->cq, J->a, J->b);
    cs.c[i].forme = dds::courbes::dessin;
    publierEditions();
}

bool PluginProcessor::garderEvolution()
{
    auto J = std::make_unique<Jeu>();
    J->x = instantane();
    for (int i = 0; integration != nullptr && i < dds::nbValeurs; ++i)
        J->x.val[i] = valeurJouee (i); // macros, Build et effets suspendus : comme on l'entend
    reglerVie (*J);
    J->calculer();
    const int cy = hostPlaying.load() ? std::max (0, mesureJouee.load() / 4) : 0;
    const bool ici = integration != nullptr;
    const int cyIci = ici ? cycleEvolution() : cy;
    if ((! ici && J->evolution <= 0.0) || cyIci <= 0)
        return false;
    const dds::Motif *A, *B;
    if (ici)
        J->r.variation = reglages().variation;
    J->evo.aller (J->r, ici ? 0.0 : J->evolution, J->x.ed, J->a, J->b, std::min (cyIci, dds::Evolution::maxCycles), A, B, ici ? &dosesEvo : nullptr);
    pousserAnnulation();
    for (int v = 0; v < (ici ? dds::maxPistes : dds::nbPistes); ++v)
        for (int s = 0; s < dds::maxPas; ++s)
        {
            editionsUI.def[0][v][s] = J->evo.ed.def[0][v][s];
            editionsUI.pas[0][v][s] = J->evo.ed.pas[0][v][s];
            if (ici)
            {
                editionsUI.def[1][v][s] = J->evo.ed.def[1][v][s];
                editionsUI.pas[1][v][s] = J->evo.ed.pas[1][v][s];
            }
        }
    publierEditions();
    if (ici)
        oublierEvolution(); // elle est dans la grille : ne pas la rejouer par-dessus
    if (auto* prm = apvts.getParameter ("evolution"))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (0.0f);
        prm->endChangeGesture();
    }
    return true;
}

void PluginProcessor::verrouillerFill()
{
    pousserAnnulation();
    if (editionsUI.fillVerrou != 0)
        editionsUI.fillVerrou = 0;
    else
    {
        dds::DescFill d;
        if (! historiqueFills.empty())
            d = historiqueFills.back();
        else
        {
            // rien n'a encore joue : le premier fill du cycle (comme le prototype)
            const auto c = calques();
            int bar = 3;
            for (int k = 0; k < 4; ++k)
                if (c.fill[k])
                {
                    bar = k;
                    break;
                }
            d = dds::descFill (reglages(), dds::kitDe (reglages()), c, bar);
        }
        editionsUI.fillVerrou = 1;
        editionsUI.fillSd = static_cast<int32_t> (d.sd);
        editionsUI.fillTy = d.ty;
        positionHistorique = static_cast<int> (historiqueFills.size()) - 1;
    }
    publierEditions();
}

void PluginProcessor::fillPrecedent()
{
    if (historiqueFills.empty())
        return;
    pousserAnnulation();
    positionHistorique = (positionHistorique < 0 || editionsUI.fillVerrou == 0) ? static_cast<int> (historiqueFills.size()) - 2 : positionHistorique - 1;
    positionHistorique = std::max (0, positionHistorique);
    const auto& d = historiqueFills[(size_t) positionHistorique];
    editionsUI.fillVerrou = 1;
    editionsUI.fillSd = static_cast<int32_t> (d.sd);
    editionsUI.fillTy = d.ty;
    publierEditions();
}

juce::String PluginProcessor::typeFillAffiche() const
{
    static const char* const noms[] = { "Snare", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" };
    const auto c = calques();
    int bar = 3;
    if (! c.fillVerrou)
    {
        // le prochain fill : a l'arret celui du premier cycle, en lecture la prochaine occurrence
        const int m = std::max (0, mesureJouee.load());
        for (int k = 0; k < 8; ++k)
            if (dds::fillA (c, m + k))
            {
                bar = m + k;
                break;
            }
    }
    const auto r = reglages();
    return noms[juce::jlimit (0, dds::nbTypesFill - 1, dds::descFill (r, dds::kitDe (r), c, bar).ty)];
}

juce::String PluginProcessor::typeFillCase (int q) const
{
    static const char* const noms[] = { "Snare", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" };
    const auto c = calques();
    const int m = hostPlaying.load() ? std::max (0, mesureJouee.load()) : 0;
    int bar = m - (m % 4) + q;
    if (bar < m)
        bar += 4;
    const auto r = reglages();
    return noms[juce::jlimit (0, dds::nbTypesFill - 1, dds::descFill (r, dds::kitDe (r), c, bar).ty)];
}

void PluginProcessor::garderVariations()
{
    pousserAnnulation();
    editionsUI.varVerrou = editionsUI.varVerrou >= 0 ? -1 : std::max (0, mesureJouee.load()) / 4;
    publierEditions();
}

juce::String PluginProcessor::importerGroove (const juce::File& f)
{
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb))
        return juce::String::fromUTF8 ("fichier illisible");
    auto ed = editionsUI;
    const auto err = dds::importerGroove (mb, f.getFileNameWithoutExtension(), ed);
    if (err.isNotEmpty())
        return err;
    pousserAnnulation();
    editionsUI = ed;
    publierEditions();
    return {};
}

void PluginProcessor::retirerGroove()
{
    if (editionsUI.groove == 0)
        return;
    pousserAnnulation();
    editionsUI.groove = 0;
    publierEditions();
}

void PluginProcessor::doserGroove (float dose)
{
    editionsUI.grooveDose = juce::jlimit (0.0f, 1.0f, dose);
    publierEditions();
}

void PluginProcessor::copierPartie (int depuis)
{
    pousserAnnulation();
    static dds::Motif a, b;
    dds::generer (reglages(), a, b, &editionsUI);
    const dds::Motif& src = depuis == 0 ? a : b;
    const int dst = depuis == 0 ? 1 : 0;
    for (int v = 0; v < dds::nbActives (&editionsUI); ++v)
        if (! editionsUI.verrou[v])
            for (int s = 0; s < dds::maxPas; ++s)
            {
                const int de = depuis == 0 ? 0 : 1;
                const auto d = editionsUI.def[de][v][s];
                editionsUI.def[dst][v][s] = d == 2 ? 2 : 1;
                // un pas ecrit se copie tel quel : Complexite et Asymetrie le retoucheront la-bas comme ici, une fois
                editionsUI.pas[dst][v][s] = integration != nullptr && d != 0 ? editionsUI.pas[de][v][s] : src.pistes[v].pas[s];
            }
    publierEditions();
}

bool PluginProcessor::dupliquerPiste (int de, int vers)
{
    const int n = dds::nbActives (&editionsUI);
    if (integration == nullptr || de < 0 || vers < 0 || de >= n || vers >= n || de == vers || editionsUI.verrou[vers] || ! integration->copiePossible (de, vers))
        return false;
    pousserAnnulation();
    static dds::Motif m[2];
    dds::generer (reglages(), m[0], m[1], &editionsUI);
    auto& e = editionsUI;
    for (int ab = 0; ab < 2; ++ab)
        for (int s = 0; s < dds::maxPas; ++s)
        {
            e.def[ab][vers][s] = e.def[ab][de][s] == 2 ? 2 : 1;
            e.pas[ab][vers][s] = e.def[ab][de][s] != 0 ? e.pas[ab][de][s] : m[ab].pistes[de].pas[s]; // comme copierPartie
        }
    e.role[vers] = (uint8_t) roleEffectif (de); // elle se range a cote de son modele
    e.longueur[vers] = e.longueur[de];
    e.polyAuto[vers] = e.polyAuto[de];
    e.evolue[vers] = e.evolue[de];
    publierEditions();
    memoireActive = -1;
    integration->copier (de, vers, marqueAnnulation());
    return true;
}

bool PluginProcessor::annuler()
{
    if (annulations.empty())
        return false;
    retablissements.push_back (instantane());
    const auto x = annulations.back();
    const int marque = marqueAnnulation();
    annulations.pop_back();
    appliquer (x);
    if (integration != nullptr)
        integration->copieDefaite (marque);
    return true;
}

bool PluginProcessor::retablir()
{
    if (retablissements.empty())
        return false;
    annulations.push_back (instantane());
    const auto x = retablissements.back();
    retablissements.pop_back();
    appliquer (x);
    if (integration != nullptr)
        integration->copieRefaite (marqueAnnulation());
    return true;
}

void PluginProcessor::muterRole (int role) { muterRoles (1u << (role - 1)); }

void PluginProcessor::muterRoles (uint32_t roles)
{
    const auto dedans = [&] (int v) { const int r = roleEffectif (v); return r >= 1 && (roles >> (r - 1) & 1u) != 0; };
    uint32_t m = 0;
    for (int v = 0; v < dds::nbPistes; ++v)
        if (dedans (v))
            m |= 1u << v;
    pousserAnnulation();
    const auto gardees = annulations; // une seule etape pour tout
    const int oubliees = annulationsOubliees;
    if (m != 0)
        muter (0, m);
    for (int v = dds::nbPistes; v < nbPistesActives(); ++v) // pistes ajoutees du role : rejouees (autre graine)
        if (dedans (v))
            tirerPiste (v);
    if (integration != nullptr)
    {
        annulations = gardees;
        annulationsOubliees = oubliees;
    }
}

bool PluginProcessor::roleMuet (int role) const
{
    bool une = false;
    for (int v = 0; v < nbPistesActives(); ++v)
        if (roleEffectif (v) == role)
        {
            une = true;
            if (! piste_muette (v))
                return false;
        }
    return une;
}

bool PluginProcessor::roleSolo (int role) const
{
    bool une = false;
    for (int v = 0; v < nbPistesActives(); ++v)
        if (roleEffectif (v) == role)
        {
            une = true;
            if (editionsUI.solo[v] == 0)
                return false;
        }
    return une;
}

void PluginProcessor::basculerMuetRole (int role)
{
    const bool couper = ! roleMuet (role);
    for (int v = 0; v < nbPistesActives(); ++v)
        if (roleEffectif (v) == role && piste_muette (v) != couper)
            basculerMuet (v);
}

void PluginProcessor::basculerSoloRole (int role)
{
    pousserAnnulation();
    const uint8_t sv = roleSolo (role) ? 0 : 1;
    for (int v = 0; v < nbPistesActives(); ++v)
        if (roleEffectif (v) == role)
            editionsUI.solo[v] = sv;
    publierEditions();
}

void PluginProcessor::noterIdee()
{
    // 0.22 : « Avant » garde les 8 dernieres idees (avant un RND ou un style)
    auto x = std::make_unique<dds::Instantane> (instantane());
    idees.push_back (std::move (x));
    if (idees.size() > 8)
        idees.erase (idees.begin());
    ++versionIdees;
}

void PluginProcessor::rappelerIdee (int i)
{
    if (i < 0 || i >= (int) idees.size())
        return;
    pousserAnnulation();
    const auto x = *idees[(size_t) i];
    appliquer (x);
}

void PluginProcessor::muter (int groupe, uint32_t masque)
{
    pousserAnnulation();
    noterIdee();
    const int dose = doseVarier();
    const int intensiteAvant = static_cast<int> (pVal[(size_t) dds::vIntensite]->load());
    // 0.13 (Zomban) : regenerer une partie seulement. Chaque piste a sa propre graine (decalage) : on ne touche qu'a
    // celles du groupe ; l'intensite visee, la forme, la graine generale et les courbes ne bougent pas.
    const bool partiel = masque != 0 || (groupe >= 0 && groupe <= 2);
    // 0.22 : un masque de pistes (le de d'un role) passe avant le groupe
    const auto dansGroupe = [&] (int v) { return ! partiel || (masque != 0 ? v < 32 && ((masque >> v) & 1u) != 0 : (v >= groupe * 4 && v < groupe * 4 + 4)); };
    if (partiel)
    {
        auto r = reglages();
        const auto alea = static_cast<uint32_t> (juce::Random::getSystemRandom().nextInt (1 << 30));
        if (editionsUI.sourceGrille)
        {
            // autour de ma grille : les gestes de batteur seulement sur les pistes du groupe
            static constexpr double Mg[] = { 0.0, 0.1, 0.3, 0.55, 0.8, 1.0 };
            static dds::Motif a, b, A, B;
            dds::generer (r, a, b, &editionsUI);
            bool fige[dds::maxPistes] {};
            for (int v = 0; v < dds::maxPistes; ++v)
                fige[v] = editionsUI.verrou[v] || ! dansGroupe (v);
            const auto kit = dds::kitDe (r);
            const juce::String fam = juce::String::fromUTF8 (dds::styleDuRang (r.style).famille);
            const bool rolls = fam == "Trap / Drill" || fam == "Bass music" || fam == "Hip-hop";
            const bool aB = juce::String (dds::formeTexte (static_cast<int> (apvts.getRawParameterValue ("forme")->load()))).containsChar ('B');
            A = a;
            B = b;
            dds::autour::muterAutour (A, r.pas, Mg[juce::jlimit (0, 5, dose)], 0, 1 + alea, kit, fige, rolls);
            if (aB)
                dds::autour::muterAutour (B, r.pas, Mg[juce::jlimit (0, 5, dose)], 0, 8 + alea, kit, fige, rolls);
            for (int v = 0; v < dds::nbPistes; ++v)
                if (! fige[v])
                    for (int s = 0; s < dds::maxPas; ++s)
                    {
                        editionsUI.def[0][v][s] = 1;
                        editionsUI.pas[0][v][s] = A.pistes[v].pas[s];
                        if (aB)
                        {
                            editionsUI.def[1][v][s] = 1;
                            editionsUI.pas[1][v][s] = B.pistes[v].pas[s];
                        }
                    }
            publierEditions();
            memoireActive = -1;
            return;
        }
        // dose 1-2 : une ou deux pistes du groupe changent de cellules ; 3-4 : les quatre ; 5 : nouveaux grooves pour le groupe.
        // Si rien n'a change (piste vide tiree, style a un seul groove), on recommence, un peu plus fort a chaque essai.
        // 0.22 : les pistes visees (le groupe, ou celles d'un role)
        int liste[dds::nbPistes], nl = 0;
        for (int v = 0; v < dds::nbPistes; ++v)
            if (dansGroupe (v))
                liste[nl++] = v;
        if (nl == 0)
            return;
        static dds::Motif a0, b0, a1, b1; // fil de l'interface seulement
        dds::generer (r, a0, b0, &editionsUI);
        for (int k = 0; k < nl; ++k)
            if (const int v = liste[k]; ! editionsUI.verrou[v])
                for (int ab = 0; ab < 2; ++ab)
                    for (int s = 0; s < dds::maxPas; ++s)
                        editionsUI.def[ab][v][s] = 0;
        const auto depart = r;
        for (int essai = 0; essai < 8; ++essai)
        {
            r = depart;
            const auto al = static_cast<int64_t> (alea) + essai * 7919;
            const int d = juce::jmin (5, dose + essai / 2);
            if (d >= 5)
                for (int k = 0; k < nl; ++k)
                    r.decalage[liste[k]] += static_cast<int> (1 + dds::hash (al, liste[k], 991) * 997);
            else if (d >= 3)
                for (int k = 0; k < nl; ++k)
                    r.decalage[liste[k]] += 1 + essai;
            else
                for (int j = 0; j < juce::jmax (1, d); ++j)
                    r.decalage[liste[static_cast<int> (dds::hash (al, j, 992) * nl) % nl]] += 1 + essai;
            dds::generer (r, a1, b1, &editionsUI);
            bool change = false;
            for (int k = 0; k < nl && ! change; ++k)
                for (int s = 0; s < dds::maxPas && ! change; ++s)
                    change = a0.pistes[liste[k]].pas[s].on != a1.pistes[liste[k]].pas[s].on || b0.pistes[liste[k]].pas[s].on != b1.pistes[liste[k]].pas[s].on;
            if (change)
                break;
        }
        for (int k = 0; k < nl; ++k)
            if (const int v = liste[k]; v >= 8 && editionsUI.polyAuto[v] && ! editionsUI.verrou[v])
            {
                editionsUI.longueur[v] = 0;
                editionsUI.polyAuto[v] = 0;
            }
        publierEditions();
        for (int v = 0; v < dds::nbPistes; ++v)
            decalage[(size_t) v] = r.decalage[v];
        memoireActive = -1;
        return;
    }
    {
        // 0.12 (Zomban) : l'intensite choisie ne change la grille qu'ici
        const float visee = apvts.getRawParameterValue ("intensite_visee")->load();
        if (auto* prm = paramVal[(size_t) dds::vIntensite]; prm != nullptr && std::abs (pVal[(size_t) dds::vIntensite]->load() - visee) > 0.5f)
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (visee));
            prm->endChangeGesture();
        }
    }
    auto r = reglages();
    auto graineMut = static_cast<uint32_t> (juce::Random::getSystemRandom().nextInt (1 << 30));
    const auto departMut = r;
    dds::muter (r, dose, graineMut);
    if (integration != nullptr && ! editionsUI.sourceGrille)
    {
        // Drum Machine 0.8.1 : aux petites doses, une fois sur quatre rien ne bougeait dans la grille ; on retire alors
        static dds::Motif a0, b0, a1, b1; // fil de l'interface seulement
        static dds::Editions apres;
        dds::generer (departMut, a0, b0, &editionsUI);
        apres = editionsUI; // comme plus bas : les pas ecrits s'effacent sur les pistes libres
        for (int v = 0; v < dds::nbPistes; ++v)
            if (! apres.verrou[v])
                for (auto& partie : apres.def)
                    std::fill (std::begin (partie[v]), std::end (partie[v]), (uint8_t) 0);
        const auto change = [&] {
            dds::generer (r, a1, b1, &apres);
            for (int v = 0; v < dds::nbPistes; ++v)
                for (int s = 0; s < departMut.pas; ++s)
                    if (const auto &x = a0.pistes[v].pas[s], &y = a1.pistes[v].pas[s]; x.on != y.on || (x.on && x.vel != y.vel))
                        return true;
            return r.pas != departMut.pas;
        };
        for (int essai = 0; essai < 12 && ! change(); ++essai)
        {
            r = departMut;
            graineMut = static_cast<uint32_t> (juce::Random::getSystemRandom().nextInt (1 << 30));
            dds::muter (r, juce::jmin (dose >= 5 ? 5 : 4, juce::jmax (1, dose) + essai / 4), graineMut);
        }
    }
    {
        // courbes (0.12, Zomban) : doses 1 a 3 = elles bougent un peu (voir plus bas) ; dose 4 = une courbe sur deux change de forme ;
        // dose 5 = toutes changent, adressage compris (cible et parametre) ; dessinees seulement a la dose 5 ; verrouillees jamais
        static constexpr double M[] = { 0.0, 0.0, 0.0, 0.0, 0.5, 1.0 };
        const double m = M[juce::jlimit (0, 5, dose)];
        auto& cs = editionsUI.courbes;
        for (int i = 0; i < cs.nb; ++i)
        {
            auto& c = cs.c[i];
            if (! c.verrou && c.forme != dds::courbes::dessin && dose >= 1 && dose <= 3)
            {
                // petites doses : la courbe garde sa forme et son adressage, elle bouge un peu (phase, courbure, detail)
                const auto h = [&] (int k) { return dds::hash (static_cast<int64_t> (graineMut), i, k); };
                c.ph += (h (1211) - 0.5) * 0.8 * dose;
                c.k = juce::jlimit (0.5, 2.5, c.k * (1.0 + (h (1212) - 0.5) * 0.25 * dose));
                if (h (1213) < dose / 3.0)
                    c.sd = 1 + static_cast<int32_t> (h (1214) * 9999);
            }
            if (! c.verrou && (c.forme != dds::courbes::dessin || m >= 0.95) && dds::hash (static_cast<int64_t> (graineMut), i, 1201) < m)
            {
                auto par = c.par, cible = c.cible;
                if (dose >= 5)
                {
                    // nouvel adressage : un parametre (pas de CC libre) et une cible (groupe ou piste du kit)
                    const auto h = [&] (int k) { return dds::hash (static_cast<int64_t> (graineMut), i, k); };
                    par = static_cast<uint8_t> (juce::jlimit (0, (int) dds::courbes::ccLibre - 1, static_cast<int> (h (1203) * static_cast<int> (dds::courbes::ccLibre))));
                    // deux courbes sur le meme CC se battraient : on passe au parametre suivant (le pitch peut se partager)
                    for (int essai = 0; essai < dds::courbes::ccLibre && par != dds::courbes::pitch; ++essai)
                    {
                        bool pris = false;
                        for (int j = 0; j < cs.nb; ++j)
                            pris = pris || (j != i && cs.c[j].par == par);
                        if (! pris)
                            break;
                        par = static_cast<uint8_t> ((par + 1) % dds::courbes::ccLibre);
                    }
                    const int t = static_cast<int> (h (1204) * (dds::courbes::nbGroupes + dds::nbPistes));
                    cible = static_cast<uint8_t> (t < dds::courbes::nbGroupes ? t : dds::courbes::ciblePiste + (t - dds::courbes::nbGroupes));
                }
                auto n = dds::courbes::nouvelle (par, cible, 1 + static_cast<int64_t> (dds::hash (static_cast<int64_t> (graineMut), i, 1202) * 9999));
                if (par == c.par && c.par == dds::courbes::ccLibre)
                    n.cc = c.cc;
                n.on = c.on;
                c = n;
            }
        }
    }
    if (editionsUI.sourceGrille)
    {
        // Ma grille (mutateAround du prototype) : des gestes de batteur sur la grille qui joue, pas de retour au style
        static constexpr double Mg[] = { 0.0, 0.1, 0.3, 0.55, 0.8, 1.0 };
        const double m = Mg[juce::jlimit (0, 5, dose)];
        const int dI = static_cast<int> (apvts.getRawParameterValue ("intensite_visee")->load()) - intensiteAvant;
        auto& rnd = juce::Random::getSystemRandom();
        const int formeAvant = static_cast<int> (apvts.getRawParameterValue ("forme")->load());
        int forme = formeAvant;
        if (rnd.nextDouble() < (m < 0.15 ? 0.05 : m * 0.7))
        {
            forme = (formeAvant + 1 + rnd.nextInt (4)) % 5;
            auto* p = apvts.getParameter ("forme");
            p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (forme)));
        }
        const bool avaitB = formeAvant != 4, aB = forme != 4;
        static dds::Motif a, b;
        const auto r0 = reglages();
        dds::generer (r0, a, b, &editionsUI);
        const auto kit = dds::kitDe (r0);
        const juce::String fam = juce::String::fromUTF8 (dds::styleDuRang (r0.style).famille);
        const bool rolls = fam == "Trap / Drill" || fam == "Bass music" || fam == "Hip-hop";
        const auto sd = static_cast<uint32_t> (1 + rnd.nextInt (1000000000));
        static dds::Motif A, B;
        A = a;
        dds::autour::muterAutour (A, r0.pas, m, dI, sd, kit, editionsUI.verrou, rolls);
        if (aB)
        {
            B = avaitB ? b : A;
            dds::autour::muterAutour (B, r0.pas, avaitB ? m : 0.25 + 0.4 * m, dI, sd + 7, kit, editionsUI.verrou, rolls);
        }
        for (int v = 0; v < dds::nbPistes; ++v)
            if (! editionsUI.verrou[v])
                for (int s = 0; s < dds::maxPas; ++s)
                {
                    editionsUI.def[0][v][s] = 1;
                    editionsUI.pas[0][v][s] = A.pistes[v].pas[s];
                    if (aB)
                    {
                        editionsUI.def[1][v][s] = 1;
                        editionsUI.pas[1][v][s] = B.pistes[v].pas[s];
                    }
                }
        publierEditions();
        memoireActive = -1;
        return;
    }
    {
        // polymetrie par famille (polyPass du prototype) : avec une chance egale a la dose, une percussion libre
        // tourne sur 12, 6, 10 ou 14 pas ; la longueur posee ainsi revient a la mesure a la mutation suivante
        const auto h = [&] (int k) { return dds::hash (static_cast<int64_t> (graineMut), 77, k); };
        if (h (1) < dose / 5.0)
        {
            for (int v = 0; v < dds::nbPistes; ++v)
                if (editionsUI.polyAuto[v] && ! editionsUI.verrou[v])
                {
                    editionsUI.longueur[v] = 0;
                    editionsUI.polyAuto[v] = 0;
                }
            const auto& st = dds::styleDuRang (static_cast<int> (pVal[(size_t) dds::vStyle] != nullptr ? pVal[(size_t) dds::vStyle]->load() : 0));
            const juce::String fam = juce::String::fromUTF8 (st.famille);
            const double P = fam == "Techno" ? 0.5 : fam == "Trance / Psy" ? 0.55 : fam == "Syncopes" ? 0.4
                           : fam == "House / Garage" ? 0.2 : fam == "Bass music" ? 0.15 : 0.0;
            if (r.pas == 16 && h (2) < P)
            {
                int c[4], n = 0;
                for (int v : { 5, 9, 10, 11 })
                    if (! editionsUI.verrou[v] && ! st.timeline[v] && editionsUI.longueur[v] == 0)
                        c[n++] = v;
                if (n > 0)
                {
                    static constexpr int L[] = { 12, 6, 10, 14 };
                    const int v = c[juce::jmin (n - 1, static_cast<int> (h (3) * n))];
                    editionsUI.longueur[v] = L[juce::jmin (3, static_cast<int> (h (4) * 4))];
                    editionsUI.polyAuto[v] = 1;
                }
            }
        }
    }
    for (int v = 0; v < dds::nbPistes; ++v)
        if (! editionsUI.verrou[v])
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                    editionsUI.def[ab][v][s] = 0;
    publierEditions();
    if (dose >= 5)
    {
        auto* p = apvts.getParameter ("graine");
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (r.graine)));
    }
    else
        for (int v = 0; v < dds::nbPistes; ++v)
            decalage[(size_t) v] = r.decalage[v];
    memoireActive = -1;
}

void PluginProcessor::choisirStyle (int rang)
{
    if (enApplication)
        return;
    pousserAnnulation();
    noterIdee();
    for (int v = 0; v < dds::nbPistes; ++v)
        if (! editionsUI.verrou[v])
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                    editionsUI.def[ab][v][s] = 0;
    publierEditions();
    editionsUI.sourceGrille = 0;
    // courbes du style (les verrouillees restent), styleDefaults du prototype
    {
        // 0.37 : les noms « vers… » suivent les courbes verrouillees (mises en tete par pourLeStyle), les autres repartent vides
        std::array<juce::String, dds::Courbes::max> noms;
        size_t k = 0;
        for (int i = 0; i < editionsUI.courbes.nb; ++i)
            if (editionsUI.courbes.c[i].verrou)
                noms[k++] = nomsCourbes[(size_t) i];
        nomsCourbes = noms;
    }
    dds::courbes::pourLeStyle (editionsUI.courbes, dds::styleDuRang (rang), 1 + juce::Random::getSystemRandom().nextInt (9999));
    publierEditions();
    auto* p = apvts.getParameter ("style");
    p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (rang)));
    auto* sw = apvts.getParameter ("swing");
    sw->setValueNotifyingHost (sw->convertTo0to1 (static_cast<float> (dds::styleDuRang (rang).swing)));
    for (auto& d : decalage)
        d = 0;
    memoireActive = -1;
}

void PluginProcessor::reglerStyleGroupe (int g, int k)
{
    if (g < 0 || g > 2)
        return;
    const auto val = static_cast<uint8_t> (k >= 0 && k < dds::catalogue().nb ? k + 1 : 0);
    if (editionsUI.styleGroupe[g] == val)
        return;
    pousserAnnulation();
    editionsUI.styleGroupe[g] = val;
    for (int v = g * 4; v < g * 4 + 4; ++v) // les notes ecrites du groupe laissent place au nouveau style
        if (! editionsUI.verrou[v])
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                    editionsUI.def[ab][v][s] = 0;
    publierEditions();
    memoireActive = -1;
}

int PluginProcessor::styleGroupe (int g) const noexcept
{
    return (g >= 0 && g <= 2 && editionsUI.styleGroupe[g] > 0) ? editionsUI.styleGroupe[g] - 1 : -1;
}

juce::File PluginProcessor::dossierBibliotheque()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Droz").getChildFile ("Drum Sequencer");
}


void PluginProcessor::grilleVide()
{
    pousserAnnulation();
    for (int v = 0; v < dds::nbActives (&editionsUI); ++v)
        if (! editionsUI.verrou[v])
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                {
                    editionsUI.def[ab][v][s] = 1;
                    editionsUI.pas[ab][v][s] = dds::Pas {};
                }
    editionsUI.sourceGrille = 1;
    publierEditions();
    memoireActive = -1;
}

namespace
{
// feat() du prototype : ce qui caracterise une grille (kick, backbeat, hats, rolls, ghosts, percus)
struct Traits
{
    double kn = 0, kf = 0, ks = 0, b4 = 0, b8 = 0, hn = 0, hr = 0, ho = 0, gs = 0, pc = 0;
};

Traits traits (const dds::Motif& G, int N)
{
    const auto at = [&] (int v, int s) -> const dds::Pas* { return G.pistes[v].pas[s].on ? &G.pistes[v].pas[s] : nullptr; };
    const auto compte = [&] (int v) {
        int n = 0;
        for (int s = 0; s < N; ++s)
            n += at (v, s) != nullptr;
        return n;
    };
    Traits f;
    int kh = 0, kImpair = 0;
    for (int s = 0; s < N; ++s)
        if (at (0, s) != nullptr)
        {
            ++kh;
            kImpair += s % 2;
        }
    bool bb[dds::maxPas] {};
    for (int v : { 2, 8, 9, 10, 11 })
        for (int s = 0; s < N; ++s)
            if (const auto* x = at (v, s); x != nullptr && x->vel >= 85 && x->prob >= 100)
                bb[s] = true;
    int h = 0, hRoll = 0;
    for (int v : { 4, 5, 7 })
        for (int s = 0; s < N; ++s)
            if (const auto* x = at (v, s))
            {
                ++h;
                hRoll += x->roll > 1;
            }
    // q = N / 4 : un indice non entier (mesures impaires) ne tombe sur aucun pas, comme en JS
    const bool qe = N % 4 == 0;
    const int q = N / 4;
    f.kn = kh / 4.0;
    f.kf = qe && at (0, 0) && at (0, q) && at (0, 2 * q) && at (0, 3 * q) ? 1 : 0;
    f.ks = kImpair / double (std::max (1, kh));
    f.b4 = qe && bb[q] && bb[3 * q] ? 1 : 0;
    f.b8 = qe && bb[2 * q] && ! bb[q] ? 1 : 0;
    f.hn = h / double (N);
    f.hr = hRoll / double (std::max (1, h));
    f.ho = compte (6) / 4.0;
    f.gs = compte (3) / 4.0;
    f.pc = (compte (8) + compte (9) + compte (10) + compte (11)) / double (N);
    return f;
}
} // namespace

juce::String PluginProcessor::completer()
{
    const auto r0 = reglages();
    const int N = r0.pas;
    static dds::Motif a, b;
    dds::generer (r0, a, b, &editionsUI);
    const auto dessine = [&] (std::initializer_list<int> vs) {
        for (int v : vs)
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                    if ((ab == 0 ? a : b).pistes[v].pas[s].on)
                        return true;
        return false;
    };
    if (! dessine ({ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }))
        return {};
    // poids FW ; une famille de pistes vide ne compte pas
    double W[10] = { 1, 2, 1.6, 2, 2.6, 1.4, 1.6, 0.8, 0.6, 0.5 };
    if (! dessine ({ 4, 5, 6, 7 }))
        W[5] = W[6] = W[7] = 0;
    if (! dessine ({ 8, 9, 10, 11 }))
        W[9] = 0;
    if (! dessine ({ 1, 3 }))
        W[8] = 0;
    const auto vec = [] (const Traits& t) { return std::array<double, 10> { t.kn, t.kf, t.ks, t.b4, t.b8, t.hn, t.hr, t.ho, t.gs, t.pc }; };
    const auto f = vec (traits (a, N));
    // refs() : 3 graines par style de la meme mesure, gestes au milieu, sans editions
    static std::vector<std::pair<int, std::array<double, 10>>> refs;
    static int refsN = -1;
    if (refsN != N)
    {
        refs.clear();
        for (int i = 0; i < dds::catalogue().nb; ++i)
        {
            const int m = dds::styleDuRang (i).pas > 0 ? dds::styleDuRang (i).pas : 16;
            if (m != N)
                continue;
            for (int sd : { 101, 202, 303 })
            {
                dds::Reglages r;
                r.style = i;
                r.graine = static_cast<uint32_t> (sd);
                r.pas = N;
                static dds::Motif o;
                dds::genererPartie (r, false, nullptr, o);
                refs.push_back ({ i, vec (traits (o, N)) });
            }
        }
        refsN = N;
    }
    int meilleur = r0.style;
    double dMin = 1.0e9;
    for (const auto& [i, rf] : refs)
    {
        double d = 0;
        for (int k = 0; k < 10; ++k)
            d += W[k] * std::abs (f[(size_t) k] - rf[(size_t) k]);
        if (d < dMin)
        {
            dMin = d;
            meilleur = i;
        }
    }
    pousserAnnulation();
    auto& rnd = juce::Random::getSystemRandom();
    const auto regle = [this] (const char* id, float valeur) {
        auto* p = apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
    };
    {
        const juce::ScopedValueSetter<bool> sv (enApplication, true); // le style change sans effacer la grille
        regle ("style", static_cast<float> (meilleur));
    }
    for (auto& g : editionsUI.styleGroupe)
        g = 0;
    // pistes dessinees gardees telles quelles, les autres repartent du style ; B reprend les pistes de A
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        if (editionsUI.verrou[v])
            continue;
        bool notes[2] = { false, false };
        for (int ab = 0; ab < 2; ++ab)
            for (int s = 0; s < dds::maxPas; ++s)
                notes[ab] = notes[ab] || (editionsUI.def[ab][v][s] != 0 && editionsUI.pas[ab][v][s].on);
        if (! notes[0] && ! notes[1])
            for (int ab = 0; ab < 2; ++ab)
                for (int s = 0; s < dds::maxPas; ++s)
                    editionsUI.def[ab][v][s] = 0;
        else if (notes[0] && ! notes[1])
            for (int s = 0; s < dds::maxPas; ++s)
            {
                editionsUI.def[1][v][s] = editionsUI.def[0][v][s];
                editionsUI.pas[1][v][s] = editionsUI.pas[0][v][s];
            }
    }
    // forme avec B, variations et fills tires (VM, FM du prototype)
    const int forme = static_cast<int> (apvts.getRawParameterValue ("forme")->load());
    if (forme == 4) // AAAA
        regle ("forme", static_cast<float> (std::array<int, 3> { 0, 2, 1 }[(size_t) rnd.nextInt (3)])); // AABA, ABAB, AAAB
    static constexpr int VM[5][4] = { { 0, 0, 1, 0 }, { 0, 1, 0, 0 }, { 0, 1, 1, 0 }, { 1, 0, 1, 0 }, { 0, 0, 0, 0 } };
    static constexpr int FM[4][4] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 }, { 0, 1, 0, 1 }, { 0, 0, 1, 1 } };
    const int vm = rnd.nextInt (5), fm = rnd.nextInt (4);
    for (int i = 0; i < 4; ++i)
    {
        regle (("var_" + juce::String (i + 1)).toRawUTF8(), static_cast<float> (VM[vm][i]));
        regle (("fill_" + juce::String (i + 1)).toRawUTF8(), static_cast<float> (FM[fm][i]));
    }
    regle ("longueur_fill", static_cast<float> (std::array<int, 4> { 0, 0, 1, 2 }[(size_t) rnd.nextInt (4)]));
    regle ("type_fill", 0.0f);
    editionsUI.fillVerrou = 0;
    const double orn = rnd.nextDouble();
    regle ("variation", integration != nullptr ? ornementsDeDepart : static_cast<float> (std::round ((0.35 + 0.4 * orn) * 100.0)));
    editionsUI.sourceGrille = 1;
    publierEditions();
    memoireActive = -1;
    const int pct = juce::roundToInt (100.0 * std::exp (-dMin / 2.5));
    return ddsui::nomsStyles()[meilleur] + juce::String::fromUTF8 (" (lu à ") + juce::String (pct) + " %)";
}

void PluginProcessor::rangerMemoire (int i, bool avecSons)
{
    if (i < 0 || i >= nbMemoires)
        return;
    auto& m = memoires[(size_t) i];
    if (! m.pleine)
    {
        m.nom = ddsui::nomsStyles()[static_cast<int> (apvts.getRawParameterValue ("style")->load())];
        m.couleur = (i % 16) % nbCouleursMemoire;
    }
    m.pleine = true;
    if (m.contenu == nullptr)
        m.contenu = std::make_unique<dds::Instantane>();
    *m.contenu = instantane();
    m.version = ++versionMemoires;
    // 0.17 : la memoire cite les presets de la bibliotheque qui l'ont faite, et les emporte dans le dossier de live.
    m.refs.clear();
    std::vector<std::string> ids;
    for (const auto& r : refsCourantes)
        if (! r.empty())
        {
            m.refs += (m.refs.empty() ? "" : " ") + r;
            ids.push_back (droz::biblio::lireRef (r).id);
        }
    if (! ids.empty())
        droz::biblio::emporter (ids);
    memoireActive = i;
    if (integration != nullptr)
        integration->memoireRangee (i, avecSons);
}

void PluginProcessor::ajouterBanque()
{
    banquesVisibles = std::min (nbBanques, banquesVisibles.load() + 1);
}

bool PluginProcessor::banqueVide (int b) const noexcept
{
    for (int i = 0; i < 16; ++i)
        if (memoires[(size_t) (b * 16 + i)].pleine)
            return false;
    return true;
}

bool PluginProcessor::retirerBanque (int b)
{
    const int n = banquesVisibles.load();
    if (n <= 1 || b < 0 || b >= n || ! banqueVide (b))
        return false;
    for (int i = b * 16; i < (n - 1) * 16; ++i)
        std::swap (memoires[(size_t) i], memoires[(size_t) (i + 16)]);
    for (auto* a : { &memoireActive, &memoireEnAttente })
        if (const int m = a->load(); m >= (b + 1) * 16 && m < nbMemoires)
            *a = m - 16;
    banquesVisibles = n - 1;
    if (integration != nullptr)
        integration->banqueRetiree (b, n);
    return true;
}

void PluginProcessor::renommerMemoire (int i, const juce::String& nom)
{
    if (i >= 0 && i < nbMemoires && memoires[(size_t) i].pleine)
        memoires[(size_t) i].nom = nom.trim().substring (0, 24);
}

void PluginProcessor::colorerMemoire (int i, int couleur)
{
    if (i >= 0 && i < nbMemoires)
        memoires[(size_t) i].couleur = juce::jlimit (0, nbCouleursMemoire - 1, couleur);
}

void PluginProcessor::viderMemoire (int i)
{
    if (i < 0 || i >= nbMemoires)
        return;
    memoires[(size_t) i].pleine = false;
    if (integration != nullptr)
        integration->memoireVidee (i);
    if (memoireActive.load() == i)
        memoireActive = -1;
    if (memoireEnAttente.load() == i)
        memoireEnAttente = -1;
}

void PluginProcessor::rappelerMemoire (int i)
{
    if (i < 0 || i >= nbMemoires || ! memoires[(size_t) i].pleine)
        return;
    appliquerBascule(); // celle d'avant vient peut-etre de tomber : la finir avant d'en armer une autre
    // 0.16 (bug Zomban) : une memoire ne touche pas aux sorties (note MIDI, sortie et CC de la hauteur) :
    // sinon la note choisie dans l'engrenage revenait a l'ancienne au premier rappel
    // 0.17 : et les cadenas de la bibliotheque (Reglages, Motifs) gardent ce qui est verrouille.
    auto x = std::make_unique<dds::Instantane> (aTraversCadenas (*memoires[(size_t) i].contenu));
    if (integration != nullptr && ! integration->memoirePrete (i))
        *x = instantane(); // les sons seulement : le pattern bascule sur lui-meme, au meme moment qu'un autre
    if (integration != nullptr)
    {
        uint32_t muets = 0, solos = 0;
        for (int v = 0; v < dds::maxPistes; ++v)
        {
            const bool m = v < dds::nbPistes ? x->val[dds::vMuet1 + v] > 0.5f : x->ed.muetLibre[v - dds::nbPistes] != 0;
            muets |= (uint32_t) m << v;
            solos |= (uint32_t) (x->ed.solo[v] != 0) << v;
        }
        integration->muetsPrets (muets, solos);
    }
    if (! hostPlaying.load())
    {
        pousserAnnulation();
        appliquer (*x);
        memoireActive = i;
        memoireEnAttente = -1;
        if (integration != nullptr)
            integration->memoireAppliquee (i);
        return;
    }
    armer (*x, i);
}

void PluginProcessor::armer (const dds::Instantane& x, int i)
{
    {
        const juce::SpinLock::ScopedLockType l (verrouPartage);
        attentePartagee = x;
    }
    memoireEnAttente = i;
    versionAttente.fetch_add (1, std::memory_order_release);
}

void PluginProcessor::changerALaBascule (const std::function<void()>& f)
{
    appliquerBascule();
    if (integration != nullptr)
        integration->memoirePrete (caseIdee);
    if (! hostPlaying.load())
    {
        if (f) // une idee = une etape d'annulation, meme quand elle en fait plusieurs, ou aucune (les gestes)
        {
            pousserAnnulation();
            const auto gardees = annulations;
            const int oubliees = annulationsOubliees;
            f();
            annulations = gardees;
            annulationsOubliees = oubliees;
        }
        memoireEnAttente = -1;
        if (integration != nullptr)
            integration->memoireAppliquee (caseIdee);
        return;
    }
    // Le changement se fait ici puis se defait : l'audio garde son motif, il ne recoit que le resultat, arme.
    // Un second clic avant la bascule repart de ce qui etait deja prevu.
    const auto depart = instantane();
    auto x = depart;
    ideeSansPattern = ! f && (memoireEnAttente.load() != caseIdee || ideeSansPattern);
    if (! ideeSansPattern)
    {
        enPreparation.store (true, std::memory_order_release);
        const juce::ScopeGuard rendre { [this] { enPreparation.store (false, std::memory_order_release); } };
        if (memoireEnAttente.load() == caseIdee)
        {
            const juce::SpinLock::ScopedLockType l (verrouPartage);
            x = attentePartagee;
        }
        auto gardees = annulations; // une copie : pleine, la liste ne grandit plus et sa taille ne dit rien
        auto retablis = retablissements;
        const int oubliees = annulationsOubliees;
        if (memoireEnAttente.load() == caseIdee)
            appliquer (x);
        if (f)
            f();
        x = instantane();
        appliquer (depart);
        annulations = std::move (gardees); // l'etape d'annulation est celle de la bascule
        retablissements = std::move (retablis);
        annulationsOubliees = oubliees;
    }
    if (integration != nullptr)
    {
        uint32_t muets = 0, solos = 0;
        for (int v = 0; v < dds::maxPistes; ++v)
        {
            muets |= (uint32_t) (v < dds::nbPistes ? x.val[dds::vMuet1 + v] > 0.5f : x.ed.muetLibre[v - dds::nbPistes] != 0) << v;
            solos |= (uint32_t) (x.ed.solo[v] != 0) << v;
        }
        integration->muetsPrets (muets, solos);
    }
    armer (x, caseIdee);
}

void PluginProcessor::groupesEnRoles()
{
    const auto changer = [] (dds::Editions& e) {
        static constexpr int groupe[] = { 0, 0, 2, 2, 1 }; // pouls, backbeat, clave, reponse, accompagnement
        const uint8_t s[] = { e.swingGroupe[0], e.swingGroupe[1], e.swingGroupe[2] };
        const int8_t p[] = { e.placeGroupe[0], e.placeGroupe[1], e.placeGroupe[2] };
        for (int r = 0; r < 5; ++r)
        {
            e.swingDe (r) = s[groupe[r]];
            e.placeDe (r) = p[groupe[r]];
        }
    };
    changer (editionsUI);
    for (auto& m : memoires)
        if (m.contenu != nullptr)
            changer (m.contenu->ed);
    publierEditions();
}

bool PluginProcessor::desarmer()
{
    appliquerBascule();
    if (memoireEnAttente.exchange (-1) < 0)
        return false;
    versionAttente.fetch_add (1, std::memory_order_release);
    return true;
}

void PluginProcessor::tomberMaintenant()
{
    appliquerBascule();
    if (const int m = memoireEnAttente.load(); m >= 0)
    {
        memoireBasculee = m;
        appliquerBascule();
        versionAttente.fetch_add (1, std::memory_order_release); // l'audio ne la rejouera pas
    }
}

void PluginProcessor::suivreJeu()
{
    namespace bo = droz::boson;
    bo::Jeu j;
    if (! jeuCosmogony.load() || ! meneurVivant ((uint64_t) juce::Time::getMillisecondCounter() + 1) || ! lienJeu.lire (j) || j.numero == 0)
    {
        jeuVuValide = false; // au retour de Cosmogony, tout est recopie une fois
        energieVueValide = false;
        appliquerEffets (0); // Cosmogony parti : ce que ses effets avaient pose est rendu
        groupeEntreCosmo = -1;
        return;
    }
    if (! jeuVuValide)
        jeuVu = bo::Jeu {}; // premier contact : seul ce que Cosmogony a change par rapport a ses defauts est recopie
    const auto regler = [this] (const char* id, float v) {
        if (auto* prm = apvts.getParameter (id))
        {
            const float n = prm->convertTo0to1 (v);
            if (std::abs (prm->getValue() - n) > 1.0e-4f)
                prm->setValueNotifyingHost (n);
        }
    };
    // Gestes : la batterie couvre les bus 1 (kick, caisse), 3 (hats) et 4 (percs) : moyenne de leurs valeurs effectives
    const auto bus3 = [&] (const bo::Jeu& x, const std::array<float, bo::nbBus>& b, float g) {
        return (bo::pourBus (x, b, g, 0) + bo::pourBus (x, b, g, 2) + bo::pourBus (x, b, g, 3)) / 3.0f;
    };
    const float d = bus3 (j, j.densiteBus, j.densite), c = bus3 (j, j.complexiteBus, j.complexite), sy = bus3 (j, j.symetrieBus, j.symetrie);
    if (std::abs (d - bus3 (jeuVu, jeuVu.densiteBus, jeuVu.densite)) > 1.0e-3f)
        regler ("densite", std::round (d * 100.0f));
    if (std::abs (c - bus3 (jeuVu, jeuVu.complexiteBus, jeuVu.complexite)) > 1.0e-3f)
        regler ("complexite", std::round (c * 100.0f));
    if (std::abs (sy - bus3 (jeuVu, jeuVu.symetrieBus, jeuVu.symetrie)) > 1.0e-3f)
        regler ("symetrie", std::round (sy * 100.0f));
    // Style : celui du DS choisi dans Cosmogony, sinon le style general du live (0.15) ; « Chacun le sien » laisse le notre
    {
        const auto styleDe = [] (const bo::Jeu& x) { return x.styleDS != bo::aucunRang ? (int) x.styleDS : bo::styleGeneral (x); };
        const int st = styleDe (j);
        if (st >= 0 && st != styleDe (jeuVu) && st < ddsui::nomsStyles().size() && static_cast<int> (pStyle->load()) != st)
            choisirStyle (st);
    }
    // Arc (0.15) : tant que l'arc de Cosmogony tourne (il bouge deja energie et densite), le notre se tait ; il revient apres
    if (j.arcMesures > 0.0f && jeuVu.arcMesures <= 0.0f)
    {
        arcAvantCosmo = static_cast<int> (apvts.getRawParameterValue ("arc")->load());
        if (arcAvantCosmo > 0)
            regler ("arc", 0.0f);
    }
    else if (j.arcMesures <= 0.0f && jeuVu.arcMesures > 0.0f && arcAvantCosmo > 0)
    {
        regler ("arc", (float) arcAvantCosmo);
        arcAvantCosmo = 0;
    }
    // 0.15 (Zomban : « de 0 a 100 entre Cosmogony et DS ») : toute la course de Cosmogony couvre toute celle du DS.
    // Swing 0..1 -> 50..75 %, humain 0..1 -> 0..25 ms
    if (std::abs (j.swing - jeuVu.swing) > 1.0e-3f || j.styleDS != jeuVu.styleDS)
        regler ("swing", juce::jlimit (50.0f, 75.0f, std::round (50.0f + j.swing * 25.0f)));
    if (std::abs (j.humain - jeuVu.humain) > 1.0e-3f)
        regler ("humain", juce::jlimit (0.0f, 25.0f, std::round (j.humain * 25.0f)));
    // Groove : celui de Cosmogony remplace le groove importe ; « Droit » retire seulement celui qu'il avait pose
    if (j.groove != jeuVu.groove && j.groove < bo::nbGrooves)
    {
        if (j.groove == 0)
        {
            if (grooveDeCosmo)
                retirerGroove();
            grooveDeCosmo = false;
        }
        else
        {
            const auto& gr = bo::grooves()[(size_t) j.groove];
            pousserAnnulation();
            for (int s = 0; s < 16; ++s)
            {
                editionsUI.grooveVel[s] = juce::jlimit (-0.6f, 0.4f, gr.force[(size_t) s] - 1.0f);
                editionsUI.grooveDecal[s] = juce::jlimit (-0.45f, 0.45f, gr.decalage[(size_t) s]);
            }
            editionsUI.groove = 1;
            editionsUI.grooveNotes = 0;
            editionsUI.grooveDose = 1.0f;
            std::memset (editionsUI.grooveNom, 0, sizeof (editionsUI.grooveNom));
            (juce::String ("Cosmogony : ") + gr.nom).copyToUTF8 (editionsUI.grooveNom, sizeof (editionsUI.grooveNom) - 1);
            publierEditions();
            grooveDeCosmo = true;
        }
    }
    // 0.15 : l'energie de Cosmogony (moyenne des bus 1, 3, 4) regle l'Energie du DS (velocites), 0-100 % pour 0-100 %
    {
        bo::Etat e;
        if (boson.lire (e))
        {
            const float en = (e.energieBus[0] + e.energieBus[2] + e.energieBus[3]) / 3.0f;
            if (! energieVueValide || std::abs (en - energieVue) > 1.0e-3f)
                regler ("energie", juce::jlimit (0.0f, 100.0f, std::round (en * 100.0f)));
            energieVue = en;
            energieVueValide = true;
        }
    }
    // 0.19 : effets FX1 a FX8 (chacun relie a une action du DS) et mode Entrer (groupe vise : bus 1, 3 ou 4)
    appliquerEffets (j.effets);
    groupeEntreCosmo = j.busEntre == 0 ? 0 : j.busEntre == 2 ? 1 : j.busEntre == 3 ? 2 : -1;
    jeuVu = j;
    jeuVuValide = true;
}

const char* PluginProcessor::nomActionEffet (int a) noexcept
{
    static const char* n[] = { "Rien", "Freeze", "Half-time", "Double-time", "Coupe kick + snare", "Coupe hats", "Coupe percus" };
    return n[a < 0 || a >= (int) ActionEffet::nb ? 0 : a];
}

void PluginProcessor::appliquerEffets (uint8_t bits)
{
    effetsAllumes = bits;
    bool freeze = false;
    int vit = -1; // 0 half-time, 2 double-time
    uint8_t coupes = 0;
    for (int i = 0; i < 8; ++i)
    {
        if (((bits >> i) & 1u) == 0)
            continue;
        switch ((ActionEffet) actionsEffets[(size_t) i].load())
        {
            case ActionEffet::freeze: freeze = true; break;
            case ActionEffet::halfTime: if (vit < 0) vit = 0; break;
            case ActionEffet::doubleTime: vit = 2; break;
            case ActionEffet::coupeKickSnare: coupes |= 1u; break;
            case ActionEffet::coupeHats: coupes |= 2u; break;
            case ActionEffet::coupePercus: coupes |= 4u; break;
            case ActionEffet::rien: case ActionEffet::nb: break;
        }
    }
    const auto poser = [this] (const char* id, float valeur) {
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (valeur));
            prm->endChangeGesture();
        }
    };
    // Freeze : seulement s'il etait eteint ; rendu eteint quand l'effet tombe (un Freeze mis a la main reste)
    if (freeze && ! freezeParCosmo && pFreeze->load() < 0.5f)
    {
        poser ("freeze", 1.0f);
        freezeParCosmo = true;
    }
    else if (! freeze && freezeParCosmo)
    {
        if (pFreeze->load() > 0.5f)
            poser ("freeze", 0.0f);
        freezeParCosmo = false;
    }
    // Vitesse : la valeur d'avant est gardee et rendue
    const int vitesseMain = static_cast<int> (pVitesse->load());
    if (vit >= 0)
    {
        if (vitesseAvantCosmo < 0)
            vitesseAvantCosmo = vitesseMain;
        if (vitesseMain != vit)
            poser ("vitesse", (float) vit);
    }
    else if (vitesseAvantCosmo >= 0)
    {
        poser ("vitesse", (float) vitesseAvantCosmo);
        vitesseAvantCosmo = -1;
    }
    // Coupures de groupe : un groupe deja coupe a la main n'est pas rallume a la fin
    for (int g = 0; g < 3; ++g)
    {
        const uint8_t b = (uint8_t) (1u << g);
        if ((coupes & b) != 0 && (coupesParCosmo & b) == 0)
        {
            if (! groupeMuet (g))
            {
                basculerMuetGroupe (g);
                coupesParCosmo |= b;
            }
        }
        else if ((coupes & b) == 0 && (coupesParCosmo & b) != 0)
        {
            if (groupeMuet (g))
                basculerMuetGroupe (g);
            coupesParCosmo &= (uint8_t) ~b;
        }
    }
}

void PluginProcessor::synchroClave()
{
    // 24/12 : le parametre « Clave » (Cosmogony, automation) et le modele de clave des editions restent d'accord
    auto* pc = apvts.getParameter ("clave_modele");
    if (pc == nullptr)
        return;
    const auto ecrireParam = [pc] (int v) {
        pc->beginChangeGesture();
        pc->setValueNotifyingHost (pc->convertTo0to1 ((float) v));
        pc->endChangeGesture();
    };
    const int vp = juce::jlimit (0, dds::roles::nbModeles - 1, juce::roundToInt (pc->convertFrom0to1 (pc->getValue())));
    const int ve = (int) editionsUI.claveModele;
    int vu = claveParamVu.load();
    if (vu < 0)
    {
        // au depart ou apres un etat charge : les editions (l'etat lu) font foi
        claveParamVu = ve;
        if (vp != ve)
            ecrireParam (ve);
        return;
    }
    if (vp != vu)
    {
        claveParamVu = vp; // l'hote ou Cosmogony a change la clave
        if (vp != ve)
            reglerClaveModele (vp, false); // une automation n'empile pas d'annulations
        return;
    }
    if (ve != vp)
    {
        claveParamVu = ve; // changee dans l'interface ou par une annulation
        ecrireParam (ve);
    }
}

void PluginProcessor::synchroniser()
{
    // historique des breaks : chaque nouveau fill joue (16 au plus)
    if (const int fb = fillJoue.load (std::memory_order_relaxed); fb >= 0 && fb != dernierFillLu)
    {
        dernierFillLu = fb;
        const auto r = reglages();
        const auto d = dds::descFill (r, dds::kitDe (r), calques(), fb);
        if (historiqueFills.empty() || historiqueFills.back().sd != d.sd)
        {
            historiqueFills.push_back (d);
            if (historiqueFills.size() > 16)
                historiqueFills.erase (historiqueFills.begin());
        }
    }
    // 0.12 : commandes venues du fil audio (notes MIDI, fin d'un drop)
    if (const int cr = commandeRegenerer.exchange (0); cr > 0)
        muter (cr - 2);
    if (const int cg = commandeGeste.exchange (0); cg > 0)
    {
        if (cg <= 3)
            geste (cg);
        else if (cg == 4)
        {
            // Garder : la memoire active, sinon la premiere case vide de la banque affichee
            const int b = juce::jlimit (0, nbBanques - 1, banqueVue.load());
            int i = memoireActive.load();
            if (i < b * 16 || i >= b * 16 + 16)
            {
                i = b * 16;
                for (int k = 0; k < 16; ++k)
                    if (! memoire (b * 16 + k).pleine) { i = b * 16 + k; break; }
            }
            rangerMemoire (i);
        }
        else if (cg == 5 && nbIdees() > 0)
            rappelerIdee (nbIdees() - 1);
    }
    if (commandeFreeze.exchange (false))
        if (auto* prm = apvts.getParameter ("freeze"))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (pFreeze->load() > 0.5f ? 0.0f : 1.0f);
            prm->endChangeGesture();
        }
    if (dropRotation.exchange (false))
        if (auto* prm = apvts.getParameter ("drop_intensite"))
        {
            const int i = juce::jlimit (1, 5, static_cast<int> (pDropIntensite->load()));
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (static_cast<float> (i % 5 + 1)));
            prm->endChangeGesture();
        }
    if (const int cm = commandeMemoire.exchange (-1); cm >= 0)
        rappelerMemoire (juce::jlimit (0, nbBanques - 1, banqueVue.load()) * 16 + cm);
    if (const int cc = commandeMemoireCosmo.exchange (-1); cc >= 0)
        rappelerMemoire (cc); // case vide : rien ne change
    if (const int cg = commandeGardeCosmo.exchange (-1); cg >= 0 && cg < nbMemoires)
    {
        banquesVisibles = std::max (banquesVisibles.load(), cg / 16 + 1);
        rangerMemoire (cg);
    }
    suivreJeu();
    appliquerBascule();
}

void PluginProcessor::appliquerBascule()
{
    const int m = memoireBasculee.exchange (-1);
    if (m < 0)
        return;
    dds::Instantane x;
    {
        const juce::SpinLock::ScopedLockType l (verrouPartage);
        x = attentePartagee;
    }
    if (m == caseIdee && ideeSansPattern) // des sons seulement : le pattern et son historique ne bougent pas
        publierEditions(); // l'audio a repris les editions du moment du clic : il relit celles d'aujourd'hui
    else
    {
        if (m == caseIdee) // coupe ou mis en solo pendant l'attente : une idee n'y touche pas, une memoire si
        {
            const auto ici = instantane();
            std::copy_n (ici.val + dds::vMuet1, dds::nbPistes, x.val + dds::vMuet1);
            std::copy (std::begin (ici.ed.muetLibre), std::end (ici.ed.muetLibre), std::begin (x.ed.muetLibre));
            std::copy (std::begin (ici.ed.solo), std::end (ici.ed.solo), std::begin (x.ed.solo));
        }
        pousserAnnulation();
        appliquer (x);
        memoireActive = m < nbMemoires ? m : -1;
    }
    if (memoireEnAttente.load() == m)
        memoireEnAttente = -1;
    if (integration != nullptr)
        integration->memoireAppliquee (m);
    synchroFaite.store (true, std::memory_order_release);
}

//==============================================================================
// Fil audio
void PluginProcessor::lireParametres() noexcept
{
    for (int i = 0; i < dds::nbValeurs; ++i)
        valParams[i] = valeurJouee (i);
    if (fillTenu.load (std::memory_order_relaxed))
        valParams[dds::vFills] = 1.0f;
}

void PluginProcessor::toutesNotesOff (juce::MidiBuffer& midi, int sample)
{
    const int canal = juce::jlimit (1, 16, static_cast<int> (pCanal->load()));
    for (int v = 0; v < dds::maxPistes; ++v)
    {
        midi.addEvent (juce::MidiMessage::noteOff (canal, juce::jlimit (0, 127, jeu->kit.note[v])), sample);
        if (avantActif && avant->kit.note[v] != jeu->kit.note[v])
            midi.addEvent (juce::MidiMessage::noteOff (canal, juce::jlimit (0, 127, avant->kit.note[v])), sample);
    }
    for (int k = 0; k < 128; ++k)
        if (tenue[(size_t) k])
        {
            midi.addEvent (juce::MidiMessage::noteOff (canal, k), sample); // notes transposees par la hauteur
            tenue[(size_t) k] = false;
        }
}

void PluginProcessor::livrer (juce::MidiBuffer& midi) noexcept
{
    midi.swapWith (sortie);
    if (! reserveEchangee)
    {
        sortie.swapWith (reserve);
        reserveEchangee = true;
    }
}

void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();
    midi.clear();
    if (wasPlaying)
    {
        sortie.clear();
        toutesNotesOff (sortie, 0);
        livrer (midi);
    }
    wasPlaying = false;
}

template <typename Emettre>
void PluginProcessor::coupsDuPas (Jeu& J, int64_t n, double secParPpq, int partieForcee, bool variations, bool fillsPermis, Emettre&& emit,
                                  const dds::drop::Temps* T, int decalTonal, int modsFills, bool tonalEnCC) noexcept
{
    const auto& R = J.r;
    const auto& K = J.kit;
    // Un fill tenu a la main (Drum Machine) joue meme fills eteints ou en Build
    const bool fillsOn = fillsPermis && (J.x.val[dds::vFills] > 0.5f || (J.leger && J.fillTenu));
    const int N = J.N;
    const double P = J.p; // duree d'un pas en noires (ternaire : un tiers)
    // swing des doubles-croches paires ; pas de swing en ternaire (le temps est deja divise en 3)
    const double swing = dds::ternaire (N) ? 0.0 : (J.x.val[dds::vSwing] / 100.0 * 2.0 - 1.0) * P;
    const double humainMs = J.x.val[dds::vHumain];
    const auto& st = dds::styleDuRang (R.style);
    // Energie : en plus du groove (accents, open hats), elle regle toute la dynamique.
    // 0 % : velocites a 35 %, tres doux ; 50 % : telles quelles ; 100 % : +20 %.
    const double gainEnergie = R.energie < 0.5 ? 0.35 + 1.3 * R.energie : 1.0 + 0.4 * (R.energie - 0.5);
    // 0.12 : le contenu suit le pas m (cycle recale sur le dernier drop, boucle du freeze) ; le placement suit n
    const int64_t m = T != nullptr ? T->m : dds::pasDesMesuresJouees (n, N, J.x.ed.mesuresCoupees);
    const int bar = static_cast<int> (m / N), s = static_cast<int> (m % N), bc = bar % 4;
    const int sReel = static_cast<int> (n % N);
    const int crash = dds::drop::pisteCrash (K);
    const bool vOn = partieForcee < 0 && variations && J.cq.variation[bc];
    const double va = vOn ? std::min (1.0, R.variation * 1.6) : R.variation;
    const int cle = partieForcee >= 0 ? partieForcee * 2 : (vOn ? bc * 2 + 1 : (dds::partieDe (R.forme, bc) == 'A' ? 0 : 2));
    // groove importe : il remplace le swing (placement) et module le toucher, comme gtOff / gtVel du prototype
    const bool groove = J.x.ed.groove != 0;
    // 0.15 (Zomban) : le swing s'ajoute au groove au lieu d'etre remplace
    const double stepPpq = static_cast<double> (n) * P + (groove ? dds::grooveDecal (J.x.ed, sReel) * P : 0.0) + (sReel % 2 == 1 ? swing : 0.0);
    const double gv = dds::grooveVel (J.x.ed, s);
    // arc : le point Densite / Energie bouge mesure par mesure (motifs calcules une fois par deplacement)
    const dds::Motif *motifA = &J.a, *motifB = &J.b;
    if (partieForcee < 0)
        J.motifs (bar, true, motifA, motifB);
    bool soloActif = false; // une piste en solo : les autres se taisent (lecture et export)
    const int nbV = dds::nbActives (&J.x.ed);
    for (int v = 0; v < nbV; ++v)
        soloActif = soloActif || J.x.ed.solo[v] != 0;
    // 0.16 : on decide d'abord ce que joue chaque piste, puis les regles du pas (deux mains, kick + percus), puis on emet
    const uint32_t base = J.base;
    dds::Pas Xs[dds::maxPistes];
    bool joueV[dds::maxPistes] {}, deFill[dds::maxPistes] {}, orneV[dds::maxPistes] {}, actifV[dds::maxPistes] {}, libreV[dds::maxPistes] {}, rouleV[dds::maxPistes] {};
    for (int v = 0; v < nbV; ++v)
    {
        const bool muet = v < dds::nbPistes ? J.x.val[dds::vMuet1 + v] > 0.5f : J.x.ed.muetLibre[v - dds::nbPistes] != 0;
        if (muet || (soloActif && J.x.ed.solo[v] == 0))
            continue;
        libreV[v] = true;
        // « Build » ecarte cette piste : elle ne joue plus que dans un fill tenu, la montee d'un drop, et tout revient a l'impact
        const bool ecartee = base != 0 && partieForcee < 0 && (base >> v & 1u) == 0 && ! (T != nullptr && T->impact);
        if (ecartee && ! J.fillTenu && ! (T != nullptr && T->montee >= 0.0))
            continue;
        actifV[v] = ! ecartee;
        const bool libre = ! J.x.ed.verrou[v]; // piste verrouillee : ni variation ni fill
        dds::Pas x;
        if (partieForcee >= 0)
            x = (partieForcee == 1 ? J.b : J.a).pistes[v].pas[m % dds::longueurPiste (R, v)];
        else
        {
            auto cq = J.cq;
            if (! variations)
                for (auto& b : cq.variation)
                    b = false;
            const auto cs = dds::caseJouee (R, K, cq, *motifA, *motifB, bar, s, v, libre, fillsOn && libre);
            x = cs.x;
            deFill[v] = cs.origine == dds::Origine::fill;
            orneV[v] = cs.origine != dds::Origine::base;
            if (ecartee && ! deFill[v])
                x = dds::Pas {};
            else if (ecartee)
                actifV[v] = true;
        }
        bool joue = x.on;
        if (! joue && (T == nullptr || (T->montee < 0.0 && ! T->impact)))
            continue;
        if (joue && x.cd != 0 && (J.sans & eTirage) == 0)
        {
            // conditions par pas (Elektron) : 1:2 ... 4:4 selon la mesure, FILL / !FILL selon le fill de la mesure,
            // PRE = comme la derniere condition evaluee sur la piste (on la retrouve en remontant, rendu deterministe)
            const auto fb = [&] (int b) { return partieForcee < 0 && fillsOn && dds::fillA (J.cq, b); };
            // 0.35 (Zomban) : PHR = 1re mesure de la phrase (cycle de 4), APF = la mesure apres un fill, ARC = 1re mesure de l'arc
            // (16 mesures sans arc) ou la mesure de l'impact d'un drop
            const int arcL = J.cq.arc > 0 ? J.cq.arc : 16;
            const bool impactIci = T != nullptr && T->impact;
            const auto passe = [&] (int cd, int b, bool f) {
                static constexpr int den[] = { 2, 2, 4, 4, 4, 4 }, num[] = { 1, 2, 1, 2, 3, 4 };
                if (cd >= 1 && cd <= 6)
                    return b % den[cd - 1] == num[cd - 1] - 1;
                if (cd == 10)
                    return b % 4 == 0;
                if (cd == 11)
                    return b > 0 && fb (b - 1);
                if (cd == 12)
                    return b % arcL == 0 || impactIci;
                return cd == 7 ? f : (cd == 8 ? ! f : true);
            };
            bool ok = true;
            if (x.cd == 9)
            {
                const int lenP = dds::longueurPiste (R, v);
                for (int64_t t = m - 1; t >= std::max<int64_t> (0, m - 4 * N); --t)
                {
                    const int bt = static_cast<int> (t / N), st2 = static_cast<int> (t % N);
                    const dds::Pas y = partieForcee >= 0 ? (partieForcee == 1 ? J.b : J.a).pistes[v].pas[t % lenP]
                                                         : dds::caseJouee (R, K, J.cq, *motifA, *motifB, bt, st2, v, libre, fillsOn && libre).x;
                    if (y.on && y.cd != 0 && y.cd != 9)
                    {
                        ok = passe (y.cd, bt, fb (bt));
                        break;
                    }
                }
            }
            else
                ok = passe (x.cd, bar, fb (bar));
            if (! ok)
                joue = false;
        }
        if (joue && x.prob < 100 && (J.sans & eTirage) == 0
            && ! (J.leger ? dds::pasTire (R, J.cq, variations, partieForcee >= 0 ? J.a : *motifA, partieForcee >= 0 ? J.b : *motifB, bar, s, v, x, partieForcee)
                                              : dds::hash (static_cast<int64_t> (R.graine), cle, v * 64 + s, 31) < x.prob / 100.0 * (x.ajout ? 1.0 : va)))
            joue = false;
        if (T != nullptr)
        {
            // 0.12 : drop (montee, respiration, impact)
            const bool frole = T->leger && T->intensite <= 0;
            if (T->souffle && ! frole)
                continue;
            if (frole && T->montee >= 0.0)
            {
                const bool fin = T->souffle || (T->mesure >= T->nbMesures - 1 && s >= N - dds::pasParTemps (N));
                x = dds::drop::frole (x, joue, v, s, N, T->montee, fin, T->sd);
                joue = x.on;
            }
            else if (T->montee >= 0.0)
            {
                const dds::Pas x0 = x;
                x = dds::drop::monter (x, joue, v, s, N, T->montee, T->intensite, T->sd, crash);
                x = dds::drop::phraser (R, K, x, x0, joue, v, s, N, T->montee, *T, crash); // 0.13 : une phrase par mesure
                joue = x.on;
            }
            else if (T->impact)
            {
                x = dds::drop::impacter (joue ? x : dds::Pas {}, v, T->intensite, crash, T->sd, T->leger);
                joue = x.on;
            }
        }
        Xs[v] = x;
        joueV[v] = joue;
    }
    dds::roles::Role roleJoue[dds::maxPistes] {}; // le swing et le placement de la Drum Machine sont par role
    if (J.leger)
        dds::rolesDuKit (st, K, R.role, roleJoue);
    if (partieForcee < 0 && (T == nullptr || (T->montee < 0.0 && ! T->impact)))
    {
        // 0.22 (Zomban) : interactions. Le rang garde plus ou moins d'ornements, la fin de phrase suit le reglage du role,
        // et le role joue avec sa piste liee (ce qu'elle a joue a la mesure d'avant ; en lecture seulement).
        dds::roles::Role ro[dds::maxPistes];
        dds::rolesDuKit (st, K, R.role, ro);
        // 25/12 (Zomban) : le rang n'est plus reglable. Une piste en Clave : elle mene (rang 1) ; Clave vide : Kick + Snare menent.
        bool claveOccupee = false;
        for (int v = 0; v < std::min (nbV, (int) dds::nbPistes); ++v)
            claveOccupee = claveOccupee || (actifV[v] && ro[v] == dds::roles::clave);
        dds::Structure stR = J.st;
        for (int r = dds::roles::pouls; r <= dds::roles::accompagnement; ++r)
            stR.rang[r - 1] = static_cast<uint8_t> (dds::inter::rangAuto (r, claveOccupee));
        bool roleLead[dds::roles::nbRoles] {};
        for (int r = dds::roles::pouls; r <= dds::roles::accompagnement; ++r)
            roleLead[r] = dds::inter::rang (stR, r) == 1;
        bool leadIci = false;
        for (int v = 0; v < std::min (nbV, (int) dds::nbPistes); ++v)
            leadIci = leadIci || (joueV[v] && roleLead[ro[v]]);
        const int abIci = partieForcee >= 0 ? partieForcee : (dds::partieDe (R.forme, bc) == 'B' ? 1 : 0);
        const auto dessine = [&] (int v) { return J.x.ed.def[abIci][v][m % dds::longueurPiste (R, v)] == 2; };
        int premiere[dds::roles::nbRoles];
        std::fill (std::begin (premiere), std::end (premiere), -1);
        for (int v = 0; v < std::min (nbV, (int) dds::nbPistes); ++v)
            if (premiere[ro[v]] < 0)
                premiere[ro[v]] = v;
        const int64_t barAbs = n / N;
        const int bt = dds::pasParTemps (N);
        for (int v = 0; v < std::min (nbV, (int) dds::nbPistes); ++v)
        {
            if (! actifV[v] || ro[v] < dds::roles::pouls || ro[v] > dds::roles::accompagnement || (J.sans & eLiens) != 0)
                continue;
            const bool libre = ! J.x.ed.verrou[v];
            dds::Pas base = Xs[v];
            if (orneV[v])
                base = dds::caseJouee (R, K, J.cq, *motifA, *motifB, bar, s, v, false, false).x;
            const uint64_t masque = T != nullptr && J.liens != nullptr ? J.liens[ro[v] - 1].pour (barAbs) : 0;
            dds::Pas x = joueV[v] ? Xs[v] : dds::Pas {};
            x = dds::inter::appliquer (stR, x, base, orneV[v] && libre, v, ro[v], s, N, bt, bar, static_cast<uint32_t> (R.graine), masque,
                                       leadIci && ! roleLead[ro[v]], premiere[ro[v]] == v);
            if (dessine (v) && ! deFill[v] && x.on != joueV[v])
                continue; // un pas dessine a la main joue comme la grille le montre
            Xs[v] = x;
            joueV[v] = x.on;
        }
        // pads de jeu : densite des hats (pistes 5 a 8) et des percus (9 a 12), rolls tenus sur le premier hat
        for (int v = 4; v < std::min (nbV, (int) dds::nbPistes); ++v)
        {
            if (! actifV[v] || dessine (v) || (J.sans & ePads) != 0)
                continue;
            const int dens = v < 8 ? J.st.densHats : J.st.densPercs;
            if (dens != 50)
            {
                Xs[v] = dds::densifier (joueV[v] ? Xs[v] : dds::Pas {}, dens, v, s, bt, bar, static_cast<uint32_t> (R.graine), v == 4 || v == 8);
                joueV[v] = Xs[v].on;
            }
        }
        int aTour = -1; // a tour de role : une piste par temps
        if (J.rollTourne)
        {
            int nb = 0, k = 0;
            for (int v = 0; v < nbV; ++v)
                nb += libreV[v] && (J.rollPistes >> v & 1u) != 0;
            const int64_t tour = n / std::max (1, dds::pasParTemps (N));
            for (int v = 0; v < nbV && nb > 0; ++v)
                if (libreV[v] && (J.rollPistes >> v & 1u) != 0 && k++ == (int) (tour % nb))
                    aTour = v;
        }
        for (int v = 0; T != nullptr && J.rollX >= 0.0f && v < nbV; ++v)
        {
            if (! libreV[v] || (J.rollPistes >> v & 1u) == 0 || (J.rollTourne && v != aTour))
                continue;
            const double f = s / static_cast<double> (std::max (1, N - 1));
            const double rampe = J.rollY >= 0.5f ? f : 1.0 - f;
            dds::Pas x = dds::note (55 + 65 * (0.3 + 0.7 * rampe * std::abs (J.rollY * 2.0f - 1.0f)));
            x.roll = static_cast<uint8_t> (2 + juce::roundToInt (J.rollX * 4.0f));
            Xs[v] = x;
            joueV[v] = rouleV[v] = true;
        }
    }
    if ((R.regles & (dds::regles::deuxMains | dds::regles::pasKickPercus)) != 0 && (T == nullptr || T->montee < 0.0))
    {
        // la montee d'un drop garde ses jeux (roulements, unissons) : les regles ne s'y appliquent pas
        uint8_t rolls[dds::maxPistes] {};
        bool garde[dds::maxPistes] {};
        for (int v = 0; v < nbV; ++v)
        {
            rolls[v] = static_cast<uint8_t> (std::max<int> (1, Xs[v].roll));
            garde[v] = (J.leger && rouleV[v]) || (v < dds::nbPistes && J.x.ed.def[dds::partieDe (R.forme, bc) == 'B' ? 1 : 0][v][s] != 0 && ! deFill[v]);
        }
        dds::regles::filtrerPas (R.regles, joueV, rolls, garde, std::min (nbV, (int) dds::nbPistes));
    }
    for (int v = 0; v < nbV; ++v)
    {
        if (! joueV[v])
            continue;
        const dds::Pas x = Xs[v];
        if (J.noter != nullptr)
            J.noter->pas[bc][v][s] = x;
        // 0.16 (Zomban, comme Patafill) : dans les fills, pitch, decay et Haas varient d'un coup a l'autre
        ModFill mf;
        if (modsFills >= 0 && deFill[v] && v >= 2 && v < dds::nbPistes)
        {
            const int64_t sdF = dds::descFill (R, K, J.cq, bar).sd;
            const int FLp = J.cq.longueurFill == 16 ? N : (J.cq.longueurFill == 8 ? N / 2 : dds::pasParTemps (N));
            const double fr = dds::borne ((s - (N - FLp) + 1) / static_cast<double> (std::max (1, FLp)), 0.0, 1.0);
            const double sens = dds::hash (sdF, 971) < 0.5 ? -1.0 : 1.0;
            const double ampli = 2.0 + 5.0 * dds::hash (sdF, 972);
            mf.actif = true;
            mf.pitch = juce::jlimit (-12, 12, static_cast<int> (std::floor (sens * ampli * fr + (dds::hash (sdF, m, v, 973) * 2.0 - 1.0) + 0.5)));
            mf.decay = static_cast<float> (dds::borne (0.5 + (dds::hash (sdF, 974) < 0.5 ? -0.4 : 0.4) * fr + (dds::hash (sdF, m, v, 975) - 0.5) * 0.25, 0.0, 1.0));
            mf.haas = dds::hash (sdF, 977) < 0.65 ? static_cast<float> (((m + v) % 2 == 0 ? -1.0 : 1.0) * (3.0 + 12.0 * dds::hash (sdF, m, v, 976))) : 0.0f;
        }
        if (modsFills >= 0 && v < dds::nbPistes && (J.st.sonPitch != 0 || J.st.sonDecay != 50))
        {
            // 0.22 : pad Son, hauteur et decay de tous les coups (en plus des fills)
            if (! mf.actif)
                mf.decay = J.st.sonDecay / 100.0f;
            mf.actif = true;
            mf.pitch = juce::jlimit (-12, 12, mf.pitch + J.st.sonPitch);
        }
        const double vel0 = dds::borne ((x.vel * gv + (dds::hash (static_cast<int64_t> (R.graine), m, v, 41) * 2 - 1) * x.ecart) * gainEnergie, 1, 127);
        const double hu = std::max (0.0, dds::hash (m, v, 43) * 2 - 1) * humainMs * st.humain / 1000.0;
        const double tc = (v < dds::nbPistes ? st.toucher[v] : 0.0) / 1000.0 * std::min (1.5, humainMs / 6.0);
        // 0.17 (Zomban) : swing et placement par groupe (K+S, hats, percus, ajoutees)
        // Dans la Drum Machine : par role ; une piste sans role (Libre) suit le swing general
        const int grp = J.leger ? (int) roleJoue[v] - 1 : (v < 4 ? 0 : (v < 8 ? 1 : (v < 12 ? 2 : 3)));
        const int swG = grp >= 0 && grp < 5 ? J.x.ed.swingDe (grp) : 0;
        const double swingG = (swG == 0 || dds::ternaire (N) || sReel % 2 == 0) ? 0.0 : ((swG - 1) / 100.0 * 2.0 - 1.0) * P - swing;
        const double placeG = juce::jlimit (-20, 30, grp >= 0 && grp < 5 ? (int) J.x.ed.placeDe (grp) : 0) / 1000.0 / secParPpq;
        const double t0 = stepPpq + swingG + placeG + (hu + tc) / secParPpq;
        const int r = std::max<int> (1, x.roll);
        const double sub = P * std::max<int> (1, x.span) / r;
        const double gate = std::min (0.8 * sub, 0.06); // coups courts : jamais deux notes tenues ensemble sur la meme piste
        // hauteur : note MIDI decalee (defaut) ou note fixe + CC de hauteur (64 = 0), comme midiEv du prototype
        const auto& ed = J.x.ed;
        const int noteBase = ed.note[v] > 0 ? ed.note[v] : K.note[v];
        const bool parCC = ed.sortiePitch[v] == 1;
        // 0.31 : avec une carte de kit (Drum Machine, Addictive Drums), une note decalee jouerait un autre element
        // (un hat 44 descendu de 6 demi-tons sortait en caisse 38) : la note reste celle de l'element
        const bool noteFixe = J.carte != (int) dds::Carte::gm;
        const int numCC = ed.ccPitch[v] > 0 ? ed.ccPitch[v] : 102 + (v % 16);
        const int amp = ed.ampPitch[v] > 0 ? ed.ampPitch[v] : 12;
        // courbes de pitch (pCurve du prototype) : sur le cycle joue, pas sur une partie seule
        const int pc = partieForcee >= 0 || (J.sans & eCourbes) != 0 ? 0 : dds::courbes::pitchDe (ed.courbes, R, K, J.cq, *motifA, *motifB, bar, s, v, fillsOn);
        // La tonalite part toujours en CC de hauteur : la note choisit l'element du kit, elle ne bouge pas (0.26, avant :
        // en la, le kick 36 sortait en 33, un autre element dans Addictive Drums ou un drum rack).
        const bool suitTon = v < 4 || (v >= 8 && v < dds::nbPistes); // pas les hats
        const int dt = suitTon ? decalTonal : 0;
        const int pm = mf.actif && modsFills == 1 ? mf.pitch : 0; // MIDI : le pitch du fill change la note ; Boson : la note reste
        const bool hauteur = x.aPt || x.pt != 0 || x.gl != 0 || pc != 0 || (suitTon && tonalEnCC) || pm != 0;
        // 0.38 : coup de fond (annonce Boson a la Drum Machine) : ni fill, ni roll, ni drop, ni fantome, ni coup incertain
        const bool dansDrop = T != nullptr && (T->montee >= 0.0 || T->impact || T->souffle);
        const bool fond = ! deFill[v] && ! dansDrop && r == 1 && x.prob >= 100 && x.cd == 0 && ! x.ajout && K.place[v] != 1 && K.place[v] != 3;
        for (int j = 0; j < r; ++j)
        {
            const double on = t0 + j * sub;
            const int vel = juce::jlimit (1, 127, juce::roundToInt (vel0 * (r > 1 ? 0.6 + 0.4 * (j + 1) / r : 1.0)));
            const int pt = x.pt + (x.gl != 0 && r > 1 ? static_cast<int> (std::floor (x.gl * j / double (r - 1) + 0.5)) : 0) + pc + dt + pm;
            if (parCC)
                emit (v, on, on + gate, noteBase, vel, hauteur ? numCC : -1, juce::jlimit (0, 127, 64 + static_cast<int> (std::floor (pt * 64.0 / amp + 0.5))), pt, mf, fond);
            else
                emit (v, on, on + gate, juce::jlimit (0, 127, noteFixe ? noteBase : noteBase + pt - dt), vel, suitTon && tonalEnCC ? numCC : -1,
                      juce::jlimit (0, 127, 64 + static_cast<int> (std::floor (dt * 64.0 / amp + 0.5))), pt, mf, fond);
        }
    }
}

template <typename EmettreCC>
void PluginProcessor::courbesDuPas (Jeu& J, int64_t n, bool variations, bool fillsPermis, int* dernier, EmettreCC&& emit,
                                    const dds::drop::Temps* T, bool parCourbe) noexcept
{
    const auto& cs = J.x.ed.courbes;
    if (cs.nb <= 0 || (J.sans & eCourbes) != 0)
        return;
    const int64_t m = T != nullptr ? T->m : dds::pasDesMesuresJouees (n, J.N, J.x.ed.mesuresCoupees);
    const int bar = static_cast<int> (m / J.N), s = static_cast<int> (m % J.N);
    const double montee = T == nullptr || (T->leger && T->intensite <= 0) ? -1.0 : (T->souffle ? 1.0 : T->montee);
    const int intensiteDrop = T == nullptr ? 3 : T->intensite;
    const bool fillsOn = fillsPermis && J.x.val[dds::vFills] > 0.5f;
    auto cq = J.cq;
    if (! variations)
        for (auto& b : cq.variation)
            b = false;
    const dds::Motif *motifA = &J.a, *motifB = &J.b;
    J.motifs (bar, true, motifA, motifB);
    for (int i = 0; i < std::min (cs.nb, dds::Courbes::max); ++i)
    {
        const auto& c = cs.c[i];
        if (! c.on || c.par == dds::courbes::pitch)
            continue;
        int cv = dds::courbes::valeur (c, J.r, J.kit, cq, *motifA, *motifB, bar, s, fillsOn);
        {
            // 0.25 (Zomban) : la courbe vit avec la phrase (brique commune avec Orbiter, droz/courbe_phrase.h) : elle
            // s'ouvre avec l'energie et se developpe sur la mesure B du groupe A A B A, sur sa seconde moitie.
            const int lo = std::min<int> (c.lo, c.hi), hi = std::max<int> (c.lo, c.hi);
            if (hi > lo)
            {
                droz::phrase::Reglages pr;
                pr.developpement = 0.5f;
                droz::phrase::Contexte pc;
                pc.periode = static_cast<double> (J.N);
                pc.position = static_cast<double> (bar) * J.N + s;
                pc.tour = bar;
                pc.tailleGroupe = 4;
                pc.energie = static_cast<float> (J.r.energie);
                const float x = static_cast<float> (cv - lo) / static_cast<float> (hi - lo);
                cv = lo + juce::roundToInt (droz::phrase::moduler (juce::jlimit (0.0f, 1.0f, x), pr, pc) * (float) (hi - lo));
            }
        }
        const int v = juce::jlimit (0, 127, dds::drop::courbe (cv, montee, intensiteDrop));
        if (parCourbe)
            emit (i, v);
        else if (dernier[c.cc & 127] != v)
        {
            dernier[c.cc & 127] = v;
            emit (c.cc & 127, v);
        }
    }
}

double PluginProcessor::tempoExport (const OptionsExport& o) const
{
    if (o.tempoDuStyle)
    {
        const auto t = ddsui::tempoUsuel (static_cast<int> (apvts.getRawParameterValue ("style")->load()));
        if (t.first > 0)
            return std::round ((t.first + t.second) / 2.0);
    }
    return hostBpm.load() > 1.0 ? hostBpm.load() : 120.0;
}

double PluginProcessor::vitesse() const noexcept
{
    static constexpr double F[] = { 0.5, 1.0, 2.0 };
    return F[juce::jlimit (0, 2, static_cast<int> (pVitesse->load()))];
}

std::vector<PluginProcessor::NoteExport> PluginProcessor::notesExport (const OptionsExport& o) const
{
    auto J = std::make_unique<Jeu>();
    J->x = instantane();
    for (int i = 0; integration != nullptr && i < dds::nbValeurs; ++i)
        J->x.val[i] = valeurJouee (i); // macros, Build et effets suspendus : comme on l'entend
    if (o.piste >= 0) // clip d'une piste : le solo des autres pistes ne la coupe pas
        for (auto& so : J->x.ed.solo)
            so = 0;
    reglerVie (*J);
    J->calculer();
    // tempo du motif : celui du DAW x vitesse, ou le milieu du tempo usuel du style
    const double f = facteurExport (o);
    const double bpm = tempoExport (o) * f;
    const int64_t pas = static_cast<int64_t> (longueurExport (o) * f / J->p + 0.5);
    std::vector<NoteExport> out;
    for (int64_t n = 0; n < pas; ++n)
        coupsDuPas (*J, n, 60.0 / bpm, o.partie, o.variations, o.fills, [&] (int v, double on, double off, int note, int vel, int cc, int ccv, int, const ModFill&, bool) {
            if (o.piste < 0 || o.piste == v)
                out.push_back ({ std::max (0.0, on) / f, std::max (0.0, off) / f, v, note, vel, cc, ccv }); // en noires du DAW
        });
    return out;
}

uint32_t PluginProcessor::effetsActifs() const
{
    if (integration == nullptr)
        return 0;
    const auto oui = [&] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    uint32_t b = 0;
    for (int i = 0; i < 4; ++i)
        b |= oui (pVal[(size_t) (dds::vVar1 + i)]) ? eVariations : 0u;
    b |= oui (pVal[dds::vFills]) ? eFills : 0u;
    b |= oui (pVal[dds::vArc]) ? eArc : 0u;
    b |= oui (pVal[dds::vEvolution]) ? eEvolution : 0u;
    if (hostPlaying.load()) // reglage revenu a zero, mais le pattern garde ce qu'elle a fait
        for (const auto& d : dosesEvo)
            b |= d.load (std::memory_order_relaxed) > 0.0f ? eEvolution : 0u;
    for (int i = 0; i < editionsUI.courbes.nb; ++i)
        b |= editionsUI.courbes.c[i].on != 0 ? eCourbes : 0u;
    b |= integration->macrosPoussees().isNotEmpty() ? eMacros : 0u;
    b |= structureUI.densHats != 50 || structureUI.densPercs != 50 ? ePads : 0u;
    for (int r = dds::roles::pouls; r <= dds::roles::accompagnement; ++r)
        b |= dds::inter::relation (structureUI, r) != dds::inter::ignore ? eLiens : 0u;
    b |= baseMasque.load() != 0 ? eBuild : 0u;
    return b;
}

void PluginProcessor::carteJouee (CarteJouee& c, int barre, uint32_t sansEnPlus) const
{
    c = {};
    auto J = std::make_unique<Jeu>();
    J->x = instantane();
    for (int i = 0; i < dds::nbValeurs; ++i)
        J->x.val[i] = valeurJouee (i, sansEnPlus);
    for (int v = 0; v < dds::nbPistes; ++v)
        J->x.val[dds::vMuet1 + v] = 0.0f;
    std::fill (std::begin (J->x.ed.solo), std::end (J->x.ed.solo), (uint8_t) 0);
    std::fill (std::begin (J->x.ed.muetLibre), std::end (J->x.ed.muetLibre), (uint8_t) 0);
    J->st = structureUI;
    reglerVie (*J);
    J->base = 0;
    J->sans |= sansEnPlus;
    J->noter = &c;
    if ((J->sans & eRegles) != 0)
        J->regles = 0;
    if (cycleEvolution() > 0 && (J->sans & eEvolution) == 0)
    {
        J->doses = &dosesEvo;
        J->sautEvo = sautEvoVu.load();
    }
    J->calculer();
    if (J->doses != &dosesEvo)
        J->evolution = 0.0; // la grille montre alors le pattern de depart
    const int b0 = std::max (0, barre) / 4 * 4;
    for (int k = 0; k < 4; ++k)
        for (int s = 0; s < J->N; ++s)
            coupsDuPas (*J, (int64_t) (b0 + k) * J->N + s, 0.5, -1, true, true, [&] (int v, double, double, int, int vel, int, int, int, const ModFill&, bool) {
                c.vel[k][v][s] = std::max (c.vel[k][v][s], (uint8_t) juce::jlimit (1, 127, vel));
            });
}

std::vector<PluginProcessor::CCExport> PluginProcessor::ccExport (const OptionsExport& o) const
{
    std::vector<CCExport> out;
    if (! o.courbes || o.partie >= 0 || o.piste >= 0)
        return out;
    auto J = std::make_unique<Jeu>();
    J->x = instantane();
    for (int i = 0; integration != nullptr && i < dds::nbValeurs; ++i)
        J->x.val[i] = valeurJouee (i); // macros, Build et effets suspendus : comme on l'entend
    reglerVie (*J);
    J->calculer();
    const double f = facteurExport (o);
    const int64_t pas = static_cast<int64_t> (longueurExport (o) * f / J->p + 0.5);
    int dernier[128];
    std::fill (std::begin (dernier), std::end (dernier), -1);
    for (int64_t n = 0; n < pas; ++n)
        courbesDuPas (*J, n, o.variations, o.fills, dernier, [&] (int cc, int val) { out.push_back ({ static_cast<double> (n) * J->p / f, cc, val }); });
    return out;
}

juce::String PluginProcessor::nomExport (const OptionsExport& o) const
{
    const auto style = ddsui::nomsStyles()[static_cast<int> (apvts.getRawParameterValue ("style")->load())];
    juce::String quoi = o.partie >= 0 ? juce::String ("Partie ") + (o.partie == 1 ? "B" : "A")
                                      : (o.piste >= 0 ? ddsui::nomPiste (dds::kitDe (reglages()), o.piste) : juce::String ("Tout"));
    auto nom = "DDS-" + style + "-" + quoi + "-" + juce::String (static_cast<int> (apvts.getRawParameterValue ("graine")->load()));
    return juce::File::createLegalFileName (nom.replaceCharacters (" /\\:", "____")) + ".mid";
}

juce::MemoryBlock PluginProcessor::midiExport (const OptionsExport& o) const
{
    constexpr int ppq = 960;
    const int canal = juce::jlimit (1, 16, static_cast<int> (apvts.getRawParameterValue ("canal")->load()));
    juce::MidiMessageSequence piste;
    const double bpm = tempoExport (o);
    piste.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)), 0.0);
    {
        // signature rythmique du clip (4/4, 12/8, 6/8, 5/4, 7/8, 9/8, 5/8)
        static constexpr int num[] = { 4, 12, 6, 5, 7, 9, 5 }, den[] = { 4, 8, 8, 4, 8, 8, 8 };
        const int m = juce::jlimit (0, 6, static_cast<int> (apvts.getRawParameterValue ("mesure")->load()));
        piste.addEvent (juce::MidiMessage::timeSignatureMetaEvent (num[m], den[m]), 0.0);
    }
    piste.addEvent (juce::MidiMessage::textMetaEvent (3, "Droz Drum Sequencer - " + nomExport (o).upToLastOccurrenceOf (".mid", false, false)), 0.0);
    const double fin = longueurExport (o);
    for (const auto& c : ccExport (o))
        if (c.debut < fin)
            piste.addEvent (juce::MidiMessage::controllerEvent (canal, c.cc, c.val), std::round (c.debut * ppq));
    for (const auto& e : notesExport (o))
    {
        if (e.debut >= fin)
            continue;
        if (e.cc >= 0)
            piste.addEvent (juce::MidiMessage::controllerEvent (canal, e.cc, e.ccv), std::round (e.debut * ppq));
        piste.addEvent (juce::MidiMessage::noteOn (canal, juce::jlimit (0, 127, e.note), static_cast<juce::uint8> (e.vel)), std::round (e.debut * ppq));
        piste.addEvent (juce::MidiMessage::noteOff (canal, juce::jlimit (0, 127, e.note)), std::round (std::min (e.fin, fin) * ppq));
    }
    piste.sort();
    piste.addEvent (juce::MidiMessage::endOfTrack(), fin * ppq); // la longueur du clip = le cycle entier
    piste.updateMatchedPairs();
    juce::MidiFile f;
    f.setTicksPerQuarterNote (ppq);
    f.addTrack (piste);
    juce::MemoryOutputStream flux;
    f.writeTo (flux, 0);
    return flux.getMemoryBlock();
}

dds::drop::Temps PluginProcessor::tempsDe (const Jeu& J, int64_t n) const noexcept
{
    dds::drop::Temps T;
    const int N = J.N;
    const int64_t v = std::max<int64_t> (0, n - decalageDe (n));
    T.intensite = dropDeCosmo ? intensiteCosmo : juce::jlimit (1, 5, static_cast<int> (pDropIntensite->load()));
    if (J.leger)
    {
        T.leger = true;
        T.intensite = dds::drop::intensiteLegere (T.intensite);
    }
    T.sd = 1 + drop.numero * 7919u;
    const int R = dds::drop::pasRespiration (dropDeCosmo ? respirationCosmo : juce::jlimit (0, 4, static_cast<int> (pDropRespiration->load())), N);
    if (drop.actif && n >= drop.debut && n < drop.fin)
    {
        T.montee = static_cast<double> (n - drop.debut) / static_cast<double> (drop.fin - drop.debut);
        T.souffle = R > 0 && n >= drop.fin - R;
        T.nbMesures = static_cast<int> (std::max<int64_t> (1, (drop.fin - drop.debut + N - 1) / N));
        T.mesure = static_cast<int> ((n - drop.debut) / N);
    }
    else if (drop.fin > 0 && n == drop.fin)
        T.impact = true;
    T.m = v;
    if (gelActif && gelLongueur > 0)
    {
        // freeze : le contenu boucle sur la region figee, la timeline continue en arriere-plan
        T.m = gelDebut + (((v - gelDebut) % gelLongueur) + gelLongueur) % gelLongueur;
        T.montee = -1.0;
        T.souffle = T.impact = false;
    }
    T.m = dds::pasDesMesuresJouees (std::max<int64_t> (0, T.m), N, J.x.ed.mesuresCoupees); // 0.16 : 1 a 3 mesures
    return T;
}

void PluginProcessor::annulerAnnonces (double depuisPos) noexcept
{
    // 0.38 : un coup deja annonce qui ne viendra plus (arret, saut) : la meme annonce, force 0
    for (auto& a : annonces)
        if (a.actif)
        {
            if (a.pos >= depuisPos)
                envoyerAnnonce (a.v, a.note, 0, false, 0.0f, a.pos);
            a.actif = false;
        }
}

void PluginProcessor::envoyerAnnonce (int v, int note, int vel, bool fin, float place, double pos) noexcept
{
    if (integration != nullptr)
        integration->annonce (v, vel, fin, place, pos);
    else
        emettre (droz::boson::annonce (droz::boson::Source::drumSequencer, note, vel, fin, place, pos));
}

bool PluginProcessor::dernierDeLaPhrase (Jeu& J, int64_t m, int v) const noexcept
{
    // 0.38 : le dernier coup de fond de la piste dans sa phrase (4 mesures), ou avant son fill
    const int N = J.N;
    const bool fillsOn = J.x.val[dds::vFills] > 0.5f;
    const bool libre = ! J.x.ed.verrou[v];
    const int64_t fin = (m / N / 4 + 1) * 4 * N;
    const dds::Motif *motifA = &J.a, *motifB = &J.b;
    int barVu = -1;
    for (int64_t t = m + 1; t < fin; ++t)
    {
        const int bar = static_cast<int> (t / N), s = static_cast<int> (t % N);
        if (bar != barVu)
        {
            J.motifs (bar, true, motifA, motifB);
            barVu = bar;
        }
        const auto cs = dds::caseJouee (J.r, J.kit, J.cq, *motifA, *motifB, bar, s, v, libre, fillsOn && libre);
        if (cs.origine == dds::Origine::fill)
            return true;
        if (cs.x.on && cs.x.prob >= 100 && cs.x.cd == 0 && cs.x.roll <= 1 && ! cs.x.ajout)
            return false;
    }
    return true;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    {
        // 0.13 : « Qui ecoute » : on se signale a Cosmogony environ chaque seconde (sans allocation)
        const auto ms = (uint64_t) juce::Time::getMillisecondCounter();
        if (ms >= presenceMs + 1000 || ms < presenceMs)
        {
            presenceMs = ms;
            emettre (droz::boson::presence (droz::boson::Source::drumSequencer, instanceBoson, JucePlugin_VersionCode));
        }
        // 0.13 : snapshots de Cosmogony. Arme : on prepare la memoire de la meme case dans la banque de la Galaxy ;
        // tombe : elle bascule a la position annoncee par Cosmogony (pas a notre propre bascule).
        namespace bo = droz::boson;
        bo::Evenement ev;
        for (int k = 0; k < 1024 && ! isole && boson.recevoir (curseurBoson, ev); ++k) // 0.23 : 64 ne suffisait plus (les notes de toutes les pistes passent par Boson)
        {
            if (ev.type == bo::TypeEvenement::presence && ev.source != bo::Source::drumSequencer)
            {
                // 0.22 : les autres plugins Droz qui ecoutent (pour le menu « Joue avec ») ; une case par instance
                const auto inst = static_cast<uint64_t> (ev.positionNoires) & 0xffffffffffffull;
                if (inst != 0)
                {
                    auto& c = instancesVues[(size_t) (inst % instancesVues.size())];
                    c.store (inst, std::memory_order_relaxed);
                }
                continue;
            }
            if (ev.type == bo::TypeEvenement::note && ev.source != bo::Source::drumSequencer && ev.valeur > 0)
            {
                // 0.22 : attaques des pistes liees aux roles, rangees par pas de nos mesures (mesure d'avant = le masque)
                const auto inst = static_cast<uint32_t> (ev.extra);
                const double mes = jeu->N * jeu->p;
                if (mes > 0.0)
                    for (int ro = 0; ro < 5; ++ro)
                        if (inst != 0 && lienInstance[(size_t) ro].load (std::memory_order_relaxed) == inst)
                        {
                            const double pos = ev.positionNoires / vitesse();
                            const auto b = static_cast<int64_t> (std::floor (pos / mes));
                            const int st = juce::jlimit (0, 63, static_cast<int> (std::floor ((pos - b * mes) / jeu->p + 0.25)) % jeu->N);
                            auto& M = masquesLiens[(size_t) ro];
                            if (b != M.bar)
                            {
                                M.barPrec = M.bar;
                                M.prec = M.m;
                                M.bar = b;
                                M.m = 0;
                            }
                            M.m |= uint64_t (1) << st;
                            lienVuMs[(size_t) ro].store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
                        }
                continue;
            }
            if (ev.type != bo::TypeEvenement::commande || ev.source != bo::Source::cosmogony || ! snapshotsCosmogony.load())
                continue;
            const int g = ev.valeur, c = static_cast<int> (ev.extra);
            if (g < 0 || g >= nbBanques || c < 0 || c >= 16)
                continue;
            if (ev.note == (uint8_t) bo::Commande::snapshotArme)
            {
                commandeMemoireCosmo.store (g * 16 + c);
                attenteCosmo = true;
                cibleCosmo = -1.0;
            }
            else if (ev.note == (uint8_t) bo::Commande::snapshotGarde)
                commandeGardeCosmo.store (g * 16 + c); // 0.14 : Cosmogony garde sa scene : on range la notre dans la meme case
            else if (ev.note == (uint8_t) bo::Commande::snapshotTombe)
            {
                if (! attenteCosmo)
                {
                    commandeMemoireCosmo.store (g * 16 + c);
                    attenteCosmo = true;
                }
                cibleCosmo = ev.positionNoires;
            }
        }
    }
    {
        // 0.12 : commandes par notes MIDI entrantes (canal choisi, 0 = coupe). 24/12 : la carte commune droz/gestes.h
        // (36-51 memoires, 52 Varier, 53 Drop, 54 Freeze, 55-57 parties, 58 Garder, 59-61 gestes, 62 Avant, 63 annuler le drop).
        const int cc = static_cast<int> (pCanalCommandes->load());
        if (cc >= 1 && cc <= 16)
            for (const auto meta : midi)
            {
                const auto msg = meta.getMessage();
                if (! msg.isNoteOn() || msg.getChannel() != cc)
                    continue;
                commanderNote (msg.getNoteNumber());
            }
    }
    midi.clear();
    sortie.clear();
    nbEv = 0;
    const int numSamples = buffer.getNumSamples();
    const int canal = juce::jlimit (1, 16, static_cast<int> (pCanal->load()));

    // 1. Le pattern qui joue suit les parametres et les pas ecrits... sauf juste apres une bascule de memoire,
    //    le temps que l'interface recopie la memoire dans les parametres (forcage).
    lireParametres();
    if (forcage && synchroFaite.exchange (false, std::memory_order_acquire))
        forcage = false;
    // 0.12 : le freeze est aussi un cadenas general, rien de nouveau n'entre tant qu'il tient
    if (! enPreparation.load (std::memory_order_acquire) && (integration != nullptr || (! forcage && ! gelActif))) // Drum Machine : meme sous Freeze
        for (auto& j : jeux)
        {
            j.rollX = padRollX.load (std::memory_order_relaxed);
            j.rollY = padRollY.load (std::memory_order_relaxed);
            j.rollPistes = rollPistes.load (std::memory_order_relaxed);
            j.rollTourne = rollTourne.load (std::memory_order_relaxed);
            j.sans = integration != nullptr ? suspendus.load (std::memory_order_relaxed) : 0u;
            j.base = (j.sans & eBuild) != 0 ? 0u : baseMasque.load (std::memory_order_relaxed); // une etape de Build peut changer les pistes sans changer les reglages
        }
    if (! forcage && ! gelActif && ! enPreparation.load (std::memory_order_acquire))
    {
        const float vies[4] = { vieJouee(), pVieFills->load(), pVieCourbes->load(), pRetour->load() };
        if (const uint32_t rg = reglesActives.load (std::memory_order_relaxed); rg != reglesVues)
        {
            reglesVues = rg;
            aGenerer = true;
        }
        if (const auto ct = static_cast<uint32_t> (carteNotes.load (std::memory_order_relaxed)); ct != carteVue)
        {
            carteVue = ct; // 0.24 : nouvelle carte de notes (les notes tenues sont coupees par le changement de kit)
            aGenerer = true;
        }
        if (std::memcmp (vies, vieVue, sizeof (vies)) != 0)
        {
            std::memcpy (vieVue, vies, sizeof (vies));
            aGenerer = true;
        }
        if (const bool ft = fillTenu.load (std::memory_order_relaxed); ft != jeu->fillTenu)
        {
            for (auto& j : jeux)
                j.fillTenu = ft;
            aGenerer = true;
        }
        const uint32_t ve = versionEditions.load (std::memory_order_acquire);
        if (ve != versionEditionsLue)
        {
            const juce::SpinLock::ScopedTryLockType l (verrouPartage);
            if (l.isLocked())
            {
                jeu->x.ed = editionsPartagees;
                for (auto& j : jeux)
                {
                    j.st = structurePartagee;
                    j.liens = masquesLiens.data();
                }
                versionEditionsLue = ve;
                aGenerer = true;
            }
        }
        if (std::memcmp (valParams, jeu->x.val, sizeof (valParams)) != 0)
        {
            std::memcpy (jeu->x.val, valParams, sizeof (valParams));
            aGenerer = true;
        }
        for (int v = 0; v < dds::nbPistes; ++v)
            if (const int d = decalage[(size_t) v].load (std::memory_order_relaxed); d != jeu->x.decalage[v])
            {
                jeu->x.decalage[v] = d;
                aGenerer = true;
            }
    }
    if (aGenerer)
    {
        reglerVie (*jeu);
        jeu->parTranches = ! isNonRealtime() && wasPlaying;
        jeu->calculer(); // sans allocation : quelques dizaines de microsecondes
        aGenerer = false;
    }
    jeu->rattraper (isNonRealtime() ? dds::Evolution::maxCycles : Jeu::parBloc * std::max (1, numSamples / 128));
    // 2. Une memoire rappelee attend sa bascule.
    bool aPlacer = false;
    if (const uint32_t va = versionAttente.load (std::memory_order_acquire); va != versionAttenteLue)
    {
        const juce::SpinLock::ScopedTryLockType l (verrouPartage);
        if (l.isLocked())
        {
            prochain->x = attentePartagee;
            ajouterMacros (prochain->x.val);
            reglerVie (*prochain);
            prochain->doses = integration != nullptr ? &dosesNulles : nullptr;
            prochain->parTranches = false; // une autre memoire : rien a garder de l'ancienne
            prochain->calculer();
            memoireProchaine = memoireEnAttente.load();
            prochainActif = memoireProchaine >= 0; // -1 : oubliee entre-temps
            versionAttenteLue = va;
            aPlacer = prochainActif;
        }
    }
    // style change par les parametres : on coupe les notes de l'ancien kit
    if (wasPlaying && ! avantActif && std::memcmp (kitBlocPrecedent.note, jeu->kit.note, sizeof (jeu->kit.note)) != 0)
        for (int v = 0; v < dds::maxPistes; ++v)
            sortie.addEvent (juce::MidiMessage::noteOff (canal, juce::jlimit (0, 127, kitBlocPrecedent.note[v])), 0);
    kitBlocPrecedent = jeu->kit;

    // Transport : toujours celui de l'hote, jamais une horloge a part.
    bool playing = false;
    double ppq0 = 0.0, bpm = 0.0;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
            if (pos->getIsPlaying() && pos->getPpqPosition().hasValue() && pos->getBpm().hasValue())
            {
                ppq0 = *pos->getPpqPosition();
                bpm = *pos->getBpm();
                playing = bpm > 1.0 && std::isfinite (bpm) && std::isfinite (ppq0) && ppq0 > -1.0e6 && ppq0 < 1.0e9;
            }
    if (bpm > 1.0 && std::isfinite (bpm))
        hostBpm = bpm;
    hostPlaying = playing;
    // Vitesse : le motif lit la position du DAW multipliee (×½ half-time, ×2 double-time). Tout le reste en decoule.
    {
        const double f = vitesse();
        ppq0 *= f;
        bpm *= f;
    }

    // 0.26 : panneau Pistes de Cosmogony (couper, solo, figer, regenerer)
    const auto msLive = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    pilotage.lire (*live2, instanceBoson, meneurVivant (msLive), msLive);
    if (pilotage.regenerer)
        commandeRegenerer.store (1);

    if (! playing || numSamples == 0)
    {
        if (wasPlaying)
        {
            toutesNotesOff (sortie, 0);
            annulerAnnonces (-1.0e18);
        }
        annonceJusqua = -1.0;
        dernierCoupNote.fill (-1.0e18);
        wasPlaying = false;
        dropDemande.store (false);
        dropProgression.store (-1.0f);
        dropPhase.store (0);
        fillEnCours.store (false);
        avantActif = false;
        mesureJouee = -1;
        pasJoue = -1;
        livrer (midi);
        rendreEcoute (buffer);
        return;
    }

    const double samplesPerPpq = sampleRate * 60.0 / bpm;
    const double ppq1 = ppq0 + numSamples / samplesPerPpq;
    const auto offsetOf = [&] (double ppq) { return static_cast<int64_t> (std::ceil ((ppq - ppq0) * samplesPerPpq - 1.0e-6)); };

    const bool jumped = ! wasPlaying || std::abs (ppq0 - expectedPpq) > 1.0e-3;
    if (jumped && wasPlaying)
        toutesNotesOff (sortie, 0);
    // 02/01/2027 (Zomban : « parfois un kick disparait ») : chaque coup se decale un peu (humain, toucher), autrement d'une mesure
    // a l'autre. Quand le DAW boucle, le coup du debut pouvait tomber entre les deux lignes de temps, ou partir deux fois.
    // Un pas appartient au bloc ou tombe sa place exacte : commence avant le saut, il finit ; passe avant le saut, il ne repart pas.
    const double bord = std::max (1.0e-3, 1.5 / samplesPerPpq); // l'hote arrondit la couture
    const bool raccord = integration != nullptr && wasPlaying;
    const double debutCoups = raccord && ! jumped ? expectedPpq : ppq0; // l'hote arrondit sa position : ni trou ni doublon
    if (raccord && jumped)
    {
        sautA = ppq0;
        avanceSaut = enAvance;
        for (int i = 0; i < enRetardNb && resteNb < (int) reste.size(); ++i) // un tour plus court que le retard : les precedents attendent encore
            reste[(size_t) resteNb++] = enRetard[(size_t) i];
    }
    else if (! raccord)
    {
        sautA = -1.0e18;
        avanceSaut.fill (0);
        resteNb = 0;
    }
    enAvance.fill (0);
    enRetardNb = 0;
    if (jumped)
    {
        annulerAnnonces (-1.0e18); // 0.38 : l'ancienne ligne de temps ne viendra plus
        annonceJusqua = -1.0;
        dernierCoupNote.fill (-1.0e18);
        pasVerifie = -1;
        avantActif = false;
        std::fill (std::begin (dernierCC), std::end (dernierCC), -1); // les courbes renvoient tout apres un saut
    }
    if (integration != nullptr)
    {
        const int ici = static_cast<int> (std::floor (ppq0 / (jeu->p * jeu->N) + 1.0e-9)), la = mesureJouee.load (std::memory_order_relaxed);
        if (! wasPlaying)
        {
            for (auto& j : jeux)
            {
                j.doses = &dosesEvo;
                j.sautEvo = 0;
            }
            reposerEvolution (0);
            cycleNote = -1;
        }
        else if (jumped && la >= 0 && ici <= la) // le DAW boucle : l'evolution, elle, continue
            for (auto& j : jeux)
                j.sautEvo += la + 1 - ici;
        if (retourDemande.exchange (false))
            reposerEvolution (std::max (0, cycleNote));
    }
    if (! wasPlaying)
    {
        // nouvelle lecture : le cycle repart du DAW, plus de drop en cours, le freeze se reprend ici
        drop = EtatDrop {};
        dropDeCosmo = false;
        gelActif = false;
    }
    {
        // 0.12 : Freeze et Drop
        const int N = jeu->N;
        const auto n0 = static_cast<int64_t> (std::floor (ppq0 / jeu->p + 1.0e-9));
        const bool gelVoulu = pFreeze->load() > 0.5f || pilotage.p.figee != 0;
        // 0.16 (Zomban) : jusqu'a 1/2 temps (choix ajoutes a la fin : identifiants et anciens projets intacts)
        const int bt = dds::pasParTemps (N);
        const int64_t Lg[7] = { std::max (1, N / 2), N, 2 * N, 4 * N, std::max (1, bt / 2), bt, 2 * bt };
        const int64_t L = Lg[juce::jlimit (0, 6, static_cast<int> (pFreezeLongueur->load()))];
        if (gelVoulu && ! gelActif)
        {
            const int64_t v0 = std::max<int64_t> (0, n0 - decalageDe (n0));
            gelDebut = (v0 / L) * L;
            gelLongueur = L;
            gelActif = true;
        }
        else if (! gelVoulu && gelActif)
        {
            gelActif = false;
            aPlacer = aPlacer || prochainActif; // une memoire rappelee pendant le freeze se place maintenant
        }
        else if (gelActif && L != gelLongueur)
        {
            gelDebut = (gelDebut / L) * L;
            gelLongueur = L;
        }
        gelEnCours.store (gelActif);

        // 0.13 : Suit Cosmogony. Son drop (montee, respiration, intensite) devient le notre, impact sur la meme noire.
        const bool entendu = (suitCosmogony.load() || vieCosmogony.load() || tonaliteCosmogony.load()) && meneurVivant ((uint64_t) juce::Time::getMillisecondCounter() + 1)
                             && boson.lire (cosmo);
        cosmogonyEntendu.store (entendu);
        // 24/12 (gestes communs) : la quantification de Cosmogony, pour « Suit Cosmogony »
        if (static_cast<int> (pBascule->load()) == 3)
        {
            if (entendu)
                quantifCosmo = cosmo.quantif;
            else if (droz::boson::Etat ec; meneurVivant ((uint64_t) juce::Time::getMillisecondCounter() + 1) && boson.lire (ec))
                quantifCosmo = ec.quantif;
            else
                quantifCosmo = 0;
        }
        // 0.13 : tonalite. Les sons sont supposes en do : en la, kick, snare et percus descendent de 3 demi-tons.
        {
            int d = 0;
            if (entendu && tonaliteCosmogony.load() && integration == nullptr) // avec ses sons, la Drum Machine s'accorde elle-meme
            {
                const int t = ((cosmo.tonique + cosmo.transposition) % 12 + 12) % 12;
                d = t > 6 ? t - 12 : t;
            }
            decalTonal = d;
            decalTonalVu.store (d);
            tonalEnvoye = tonalEnvoye || d != 0;
        }
        // 0.13 : l'energie des bus batterie (1 kick+caisse, 3 hats, 4 percs) pousse ou retient la Vie, par paliers,
        // seulement en debut de mesure : changer la Vie relit le pattern, jamais au milieu d'une mesure.
        {
            int cible = 0;
            if (entendu && vieCosmogony.load())
            {
                const float e = (cosmo.energieBus[0] + cosmo.energieBus[2] + cosmo.energieBus[3]) / 3.0f;
                const float brut = (e - 0.5f) * 4.0f; // -2..+2
                cible = palierVie;
                if (std::abs (brut - (float) palierVie) > 0.6f) // hysteresis : pas de va-et-vient sur une frontiere
                    cible = juce::jlimit (-2, 2, static_cast<int> (std::lround (brut)));
            }
            const int64_t mesure = n0 / std::max (1, N);
            if (cible != palierVie && ! gelActif && (mesure != mesureVieVue || jumped))
            {
                palierVie = cible;
                aGenerer = true;
            }
            mesureVieVue = mesure;
            paliersVieCosmo.store (palierVie);
        }
        if (entendu && suitCosmogony.load())
        {
            const double f = vitesse();
            if (cosmo.drop != droz::boson::PhaseDrop::aucun && cosmo.mesureImpact > 0.0)
            {
                const auto fin = static_cast<int64_t> (std::llround (cosmo.mesureImpact * f / jeu->p));
                if (fin > n0 && (! drop.actif || drop.fin != fin))
                {
                    const int64_t dec = decalageDe (n0);
                    const int64_t longueur = std::max<int64_t> (1, static_cast<int64_t> (cosmo.monteeMesures)) * N;
                    drop.fin = fin;
                    drop.debut = std::max<int64_t> (n0, fin - longueur);
                    drop.decalAvant = dec;
                    drop.decalApres = dec + ((fin - dec) % (dds::mesuresDuCycle (jeu->x.ed.mesuresCoupees) * N)); // le cycle se recale sur l'impact, comme un drop local
                    drop.numero += 1;
                    drop.actif = true;
                    drop.rotationFaite = true; // la rotation d'intensite reste a Cosmogony
                    dropDeCosmo = true;
                }
                intensiteCosmo = juce::jlimit (1, 5, static_cast<int> (cosmo.intensite));
                respirationCosmo = juce::jlimit (0, 4, static_cast<int> (cosmo.respiration));
                dropDemande.store (false); // pendant un drop de Cosmogony, le bouton Drop local ne relance rien
            }
            else if (dropDeCosmo && drop.actif && n0 < drop.fin)
            {
                // Cosmogony a annule son drop avant l'impact
                drop.actif = false;
                drop.decalApres = drop.decalAvant;
                drop.debut = drop.fin = 0;
                dropDeCosmo = false;
            }
        }
        if (! drop.actif && jeu->cq.main && jeu->cq.arc > 0 && jeu->st.drop >= 0 && jeu->st.drop < jeu->cq.arc)
        {
            // 0.22 : drop pose dans l'onglet Structure : l'impact tombe sur la mesure marquee de l'arc, la montee juste avant
            static constexpr int mesures[6] = { 1, 2, 4, 8, 16, 32 };
            const int64_t dec = decalageDe (n0);
            const int64_t v0 = std::max<int64_t> (0, n0 - dec);
            const int64_t A = static_cast<int64_t> (jeu->cq.arc) * N;
            const int64_t L = std::min<int64_t> (static_cast<int64_t> (mesures[juce::jlimit (0, 5, static_cast<int> (pDropMontee->load()))]) * N, A - N);
            int64_t fin = (v0 / A) * A + static_cast<int64_t> (jeu->st.drop) * N;
            if (fin <= v0)
                fin += A;
            if (L > 0 && v0 >= fin - L - N && v0 < fin - L)
            {
                drop.debut = fin - L + dec;
                drop.fin = fin + dec;
                drop.decalAvant = dec;
                drop.decalApres = dec + ((drop.fin - dec) % (dds::mesuresDuCycle (jeu->x.ed.mesuresCoupees) * N));
                drop.numero += 1;
                drop.actif = true;
                drop.rotationFaite = false;
                dropDeCosmo = false;
            }
        }
        if (dropDemande.exchange (false))
        {
            if (drop.actif)
            {
                // un second appui annule la montee
                drop.actif = false;
                drop.decalApres = drop.decalAvant;
                drop.debut = drop.fin = 0;
            }
            else
            {
                static constexpr int mesures[6] = { 1, 2, 4, 8, 16, 32 };
                const int64_t dec = decalageDe (n0);
                const int64_t v0 = std::max<int64_t> (0, n0 - dec);
                const int64_t L = static_cast<int64_t> (mesures[juce::jlimit (0, 5, static_cast<int> (pDropMontee->load()))]) * N;
                drop.debut = (v0 / N + 1) * N + dec;
                drop.fin = drop.debut + L;
                if (const int arc = jeu->cq.arc; arc > 0)
                {
                    // 0.13 (Zomban) : un arc tourne, l'impact tombe sur sa fin (quand il repart), pas a la mesure suivante.
                    // Montee de la longueur choisie si elle tient, sinon plus courte ; moins d'une demi-montee (ou moins
                    // d'une mesure) avant la fin : on vise la fin de l'arc suivant.
                    const int64_t A = static_cast<int64_t> (arc) * N;
                    int64_t fin = (v0 / A + 1) * A + dec;
                    if (fin - drop.debut < std::max<int64_t> (N, L / 2))
                        fin += A;
                    drop.fin = fin;
                    drop.debut = std::max (drop.debut, fin - L);
                }
                drop.decalAvant = dec;
                drop.decalApres = dec + ((drop.fin - dec) % (dds::mesuresDuCycle (jeu->x.ed.mesuresCoupees) * N));
                drop.numero += 1;
                drop.actif = true;
                drop.rotationFaite = false;
                dropDeCosmo = false;
            }
        }
        if (drop.actif && n0 > drop.fin)
        {
            drop.actif = false;
            dropDeCosmo = false;
            if (! drop.rotationFaite)
            {
                drop.rotationFaite = true;
                if (pDropRotation->load() > 0.5f)
                    dropRotation.store (true); // l'interface passe a l'intensite suivante
            }
        }
        {
            int ph = 0;
            if (drop.actif && n0 < drop.debut)
                ph = 4;
            else if (drop.actif && n0 < drop.fin)
            {
                const int Rr = dds::drop::pasRespiration (dropDeCosmo ? respirationCosmo : juce::jlimit (0, 4, static_cast<int> (pDropRespiration->load())), N);
                ph = (Rr > 0 && n0 >= drop.fin - Rr) ? 2 : 1;
            }
            else if (drop.fin > 0 && n0 >= drop.fin && n0 < drop.fin + N)
                ph = 3;
            if (ph == 3 && dropPhase.load (std::memory_order_relaxed) != 3)
                baseMasque.store (0); // l'impact d'un drop ouvre tout : Build s'eteint
            dropPhase.store (ph);
        }
        dropProgression.store (! drop.actif ? -1.0f
                                            : (n0 < drop.debut ? 2.0f : static_cast<float> (n0 - drop.debut) / static_cast<float> (drop.fin - drop.debut)));
    }
    if (prochainActif && (aPlacer || jumped))
    {
        // bascule quantisee : prochain temps, prochaine mesure ou prochain cycle de 4 mesures (de la mesure qui joue),
        // sur la grille recalee par le dernier drop
        // 24/12 : 3 = Suit Cosmogony (sa quantification, ou Mesure sans lui), droz::gestes::quandEffectif
        int b = juce::jlimit (0, 3, static_cast<int> (pBascule->load()));
        double q = 0.0;
        if (b == 3)
        {
            using Q = droz::gestes::Quand;
            const auto dc = static_cast<Q> (quantifCosmo < (int) Q::nb ? quantifCosmo : 0);
            switch (droz::gestes::quandEffectif (Q::suitCosmogony, quantifCosmo != 0, dc))
            {
                case Q::immediat: q = 0.25; break; // le pas suivant
                case Q::temps: b = 0; break;
                case Q::finDeGrille: case Q::cycle: b = 2; break;
                default: b = 1; break;
            }
        }
        if (q <= 0.0)
            q = b == 0 ? 1.0 : (b == 1 ? jeu->N * jeu->p : dds::mesuresDuCycle (jeu->x.ed.mesuresCoupees) * jeu->N * jeu->p);
        const double off = static_cast<double> (decalageDe (static_cast<int64_t> (std::floor (ppq0 / jeu->p + 1.0e-9)))) * jeu->p;
        ppqBascule = std::max (0.0, std::ceil ((ppq0 - off) / q - 1.0e-6) * q + off);
    }
    // 0.12 : une memoire armee pendant un drop tombe sur l'impact
    if (prochainActif && drop.actif)
        ppqBascule = static_cast<double> (drop.fin) * jeu->p;
    // 0.13 : rappelee par Cosmogony : elle tombe ou Cosmogony l'a dit (deja passe : tout de suite), sinon elle attend
    if (attenteCosmo)
    {
        const double f = vitesse();
        if (prochainActif)
            ppqBascule = cibleCosmo >= 0.0 ? std::max (0.0, cibleCosmo * f) : 1.0e18;
        else if (cibleCosmo >= 0.0 && ppq0 > cibleCosmo * f + 4.0)
        {
            attenteCosmo = false; // placee, ou case vide : on oublie
            cibleCosmo = -1.0;
        }
    }

    // Chaque coup est une fonction de la position : une boucle ou un saut rejoue exactement la meme chose.
    // Le motif d'un pas depend de sa position par rapport a la bascule ; chaque motif a sa propre grille (mesure, ternaire).
    const double secParPpq = 60.0 / bpm;
    const auto motifA = [&] (double t) -> Jeu* {
        return (prochainActif && t >= ppqBascule - 1.0e-9) ? prochain : ((avantActif && t < ppqBascule - 1.0e-9) ? avant : jeu);
    };
    Jeu* candidats[3] = { avantActif ? avant : nullptr, jeu, prochainActif ? prochain : nullptr };
    for (Jeu* C : candidats)
    {
        if (C == nullptr)
            continue;
        Jeu& J = *C;
        const auto premier = static_cast<int64_t> (std::floor (ppq0 / J.p)) - 4;
        const auto dernier = static_cast<int64_t> (std::floor (ppq1 / J.p)) + 1;
        for (int64_t n = std::max<int64_t> (0, premier); n <= dernier && nbEv < maxEv - 16; ++n)
        {
            if (motifA (static_cast<double> (n) * J.p) != C)
                continue;
            const auto T = tempsDe (J, n);
            const int bar = static_cast<int> (T.m / J.N), s = static_cast<int> (T.m % J.N);
            const double base = static_cast<double> (n) * J.p;
            if (base >= ppq0 && base < ppq1)
            {
                mesureJouee.store (bar, std::memory_order_relaxed);
                if (C == jeu)
                    noterCycle (bar);
                pasJoue.store (s, std::memory_order_relaxed);
                // debut d'un fill : l'interface le garde dans l'historique des breaks (◀)
                const int FL = J.cq.longueurFill == 16 ? J.N : (J.cq.longueurFill == 8 ? J.N / 2 : dds::pasParTemps (J.N));
                if (s == J.N - FL && dds::fillA (J.cq, bar) && ! J.cq.fillVerrou && J.x.val[dds::vFills] > 0.5f)
                    fillJoue.store (bar, std::memory_order_relaxed);
                const auto oc = offsetOf (base);
                courbesDuPas (J, n, true, true, dernierCC, [&] (int cc, int val) {
                    if (oc >= 0 && oc < numSamples && nbEv < maxEv)
                        evs[(size_t) nbEv++] = { (int) oc, -1, -1, -1, nullptr, 0.0f, cc, val, 0, {} };
                }, &T, integration != nullptr);
                {
                    const int FLj = J.cq.longueurFill == 16 ? J.N : (J.cq.longueurFill == 8 ? J.N / 2 : dds::pasParTemps (J.N));
                    fillEnCours.store (s >= J.N - FLj && dds::fillA (J.cq, bar) && J.x.val[dds::vFills] > 0.5f, std::memory_order_relaxed);
                }
            }
            const auto& K = J.kit;
            const float energie = static_cast<float> (J.r.energie);
            std::array<uint8_t, dds::maxPistes> rang {}; // coups deja vus de ce pas, par piste (un roll en a plusieurs)
            coupsDuPas (J, n, secParPpq, -1, true, true, [&] (int v, double on, double off, int note, int vel, int cc, int ccv, int pt, const ModFill& mf, bool) {
                // Appartenance au bloc decidee sur l'echantillon arrondi : meme resultat quelle que soit la taille de bloc.
                auto oOn = offsetOf (on);
                auto oOff = offsetOf (off);
                bool joue = true;
                if (integration != nullptr && v < dds::maxPistes)
                {
                    const double place = static_cast<double> (n) * J.p;
                    if (place < sautA - bord)
                        return; // avant le saut : il est deja parti, ou finit avec l'ancienne ligne de temps
                    const int j = rang[(size_t) v]++;
                    const bool avant = place >= ppq1 - bord;
                    if (place < sautA + 0.1 && j < avanceSaut[(size_t) v])
                        joue = false; // en avance sur sa place : l'ancienne ligne de temps l'a joue
                    else if (on < sautA && place < sautA + 0.25)
                    {
                        joue = jumped;
                        if (jumped)
                            oOn = 0;
                    }
                    else if (on < debutCoups - 1.0e-9 && offsetOf (on + ppq0 - debutCoups) < 0)
                        joue = false; // parti au bloc d'avant
                    else
                        oOn = std::max<int64_t> (0, oOn);
                    if (avant && place < ppq1 + 0.1 && (! joue || oOn < numSamples))
                        ++enAvance[(size_t) v];
                    if (joue)
                        oOff = std::max (oOff, oOn + 1);
                    if (! avant) // si le DAW saute au bloc suivant, ce coup finit quand meme (et sa note s'arrete)
                        for (const bool debut : { true, false })
                            if (const auto o = debut ? oOn : oOff; o >= numSamples && enRetardNb < (int) enRetard.size() && (debut || oOn >= numSamples))
                                enRetard[(size_t) enRetardNb++] = { (int) (o - numSamples), v, note, debut ? vel : 0, K.son[v], energie, debut ? cc : -1, debut ? ccv : 0, debut ? pt : 0, debut ? mf : ModFill {} };
                }
                if (joue && oOn >= 0 && oOn < numSamples && nbEv < maxEv)
                {
                    evs[(size_t) nbEv++] = { (int) oOn, v, note, vel, K.son[v], energie, cc, ccv, pt, mf };
                    coups[(size_t) v].fetch_add (1, std::memory_order_relaxed);
                }
                if (oOff >= 0 && oOff < numSamples && nbEv < maxEv)
                    evs[(size_t) nbEv++] = { (int) oOff, v, note, 0, K.son[v], energie, -1, 0, 0, {} };
            }, &T, decalTonal, integration != nullptr ? 0 : (sortieModsFills.load() <= 1 ? sortieModsFills.load() : -1), tonalEnvoye);
        }
    }
    // Les coups commences avant un saut finissent ici
    for (int i = 0; i < resteNb;)
    {
        auto& e = reste[(size_t) i];
        if (e.sample < numSamples && nbEv < maxEv)
        {
            evs[(size_t) nbEv++] = e;
            coups[(size_t) e.piste].fetch_add (e.vel > 0 ? 1u : 0u, std::memory_order_relaxed);
            e = reste[(size_t) --resteNb];
            continue;
        }
        e.sample -= numSamples;
        ++i;
    }
    {
        // 0.38 (fil Drum Machine) : annonces Boson des coups de fond, avanceAnnonce noires avant leur date
        const double f = vitesse();
        const double hostPos0 = ppq0 / f;
        for (auto& a : annonces)
            if (a.actif && a.pos < hostPos0)
                a.actif = false; // passe
        if (pilotage.muette)
        {
            annulerAnnonces (hostPos0);
            annonceJusqua = ppq1 + droz::boson::avanceAnnonce * f;
            muetteAvant = true;
        }
        else
        {
            if (muetteAvant)
                annonceJusqua = -1.0; // de nouveau audible : on annonce des maintenant, meme en retard
            muetteAvant = false;
            // reverification a chaque nouveau pas : un coup annonce qui ne viendra plus (drop, mute, fill, memoire) s'annule
            const auto pasCourant = static_cast<int64_t> (std::floor (ppq0 / jeu->p));
            if (pasCourant != pasVerifie)
            {
                pasVerifie = pasCourant;
                int64_t vus[maxAnnonces];
                int nbVus = 0;
                for (const auto& a : annonces)
                {
                    if (! a.actif || a.pos < hostPos0)
                        continue;
                    bool deja = false;
                    for (int k = 0; k < nbVus; ++k)
                        deja = deja || vus[k] == a.n;
                    if (! deja && nbVus < maxAnnonces)
                        vus[nbVus++] = a.n;
                }
                for (int k = 0; k < nbVus; ++k)
                {
                    const int64_t n = vus[k];
                    // jusqu'a 2 coups de fond par piste sur ce pas (un pas de la grille de chaque motif)
                    double posDe[dds::maxPistes][2] {};
                    int noteDe[dds::maxPistes][2] {};
                    int nbDe[dds::maxPistes] {};
                    for (Jeu* C : candidats)
                    {
                        if (C == nullptr || motifA (static_cast<double> (n) * C->p) != C)
                            continue;
                        const auto T = tempsDe (*C, n);
                        coupsDuPas (*C, n, secParPpq, -1, true, true, [&] (int v, double on, double, int note, int, int, int, int, const ModFill&, bool fond) {
                            if (fond && v >= 0 && v < dds::maxPistes && nbDe[v] < 2)
                            {
                                posDe[v][nbDe[v]] = on / f;
                                noteDe[v][nbDe[v]++] = note;
                            }
                        }, &T, decalTonal, -1, tonalEnvoye);
                    }
                    const auto vient = [&] (const Annonce& a) {
                        for (int k2 = 0; k2 < nbDe[a.v]; ++k2)
                            if (noteDe[a.v][k2] == a.note && std::abs (posDe[a.v][k2] - a.pos) < 1.0e-6)
                                return true;
                        return false;
                    };
                    for (auto& a : annonces)
                        if (a.actif && a.n == n && a.pos >= hostPos0 && ! vient (a))
                        {
                            envoyerAnnonce (a.v, a.note, 0, false, 0.0f, a.pos);
                            a.actif = false;
                        }
                }
            }
            // nouvelles annonces : de la ou on s'etait arrete (au depart ou apres un saut : des maintenant, meme en retard)
            const double lo = annonceJusqua < 0.0 ? ppq0 : std::max (annonceJusqua, ppq0);
            const double hi = ppq1 + droz::boson::avanceAnnonce * f;
            if (hi > lo)
            {
                for (Jeu* C : candidats)
                {
                    if (C == nullptr)
                        continue;
                    Jeu& J = *C;
                    const auto premier = static_cast<int64_t> (std::floor (lo / J.p)) - 4;
                    const auto dernier = static_cast<int64_t> (std::floor (hi / J.p)) + 1;
                    for (int64_t n = std::max<int64_t> (0, premier); n <= dernier; ++n)
                    {
                        if (motifA (static_cast<double> (n) * J.p) != C)
                            continue;
                        const auto T = tempsDe (J, n);
                        coupsDuPas (J, n, secParPpq, -1, true, true, [&] (int v, double on, double, int note, int vel, int, int, int, const ModFill&, bool fond) {
                            if (on >= hi || note < 0 || note > 127)
                                return;
                            // place libre : le temps depuis le coup precedent de cette note, quel qu'il soit (ghost, fill...)
                            const double posC = on / f;
                            const double avant = dernierCoupNote[(size_t) note];
                            if (posC > avant)
                                dernierCoupNote[(size_t) note] = posC;
                            if (! fond || on < lo)
                                return;
                            int libre = -1;
                            for (int k = 0; k < maxAnnonces && libre < 0; ++k)
                                if (! annonces[(size_t) k].actif)
                                    libre = k;
                            if (libre < 0)
                                return;
                            const double pos = posC;
                            const bool finP = dernierDeLaPhrase (J, T.m, v);
                            const float place = avant > -1.0e17 ? (float) juce::jlimit (0.0, 64.0, pos - avant) : 64.0f;
                            envoyerAnnonce (v, note, vel, finP, place, pos);
                            annonces[(size_t) libre] = { pos, n, note, v, true };
                        }, &T, decalTonal, -1, tonalEnvoye);
                    }
                }
                annonceJusqua = hi;
            }
        }
    }
    // La bascule est passee : le pattern rappele devient le pattern qui joue.
    if (prochainActif && ppq1 > ppqBascule && ! gelActif)
    {
        Jeu* t = avant;
        avant = jeu;
        jeu = prochain;
        prochain = t;
        avantActif = true;
        prochainActif = false;
        forcage = true;
        synchroFaite.store (false);
        kitBlocPrecedent = jeu->kit;
        if (jeu->leger) // le pattern rappele sonne comme on l'a garde : son evolution commence ici
        {
            jeu->doses = &dosesEvo;
            reposerEvolution (std::max (0, cycleNote));
        }
        if (integration != nullptr) // avant memoireBasculee : l'interface qui la voit sait que l'autre moteur est prevenu
            integration->bascule (juce::jlimit (0, juce::jmax (0, numSamples - 1), (int) juce::jlimit<int64_t> (0, numSamples, offsetOf (ppqBascule))), memoireProchaine);
        memoireBasculee.store (memoireProchaine);
    }
    if (avantActif && ppq0 - 2.0 > ppqBascule)
        avantActif = false;

    // Tri par position (insertion : peu d'evenements) ; a position egale, les note-off d'abord.
    for (int i = 1; i < nbEv; ++i)
    {
        const Ev e = evs[(size_t) i];
        int j = i - 1;
        while (j >= 0 && (evs[(size_t) j].sample > e.sample || (evs[(size_t) j].sample == e.sample && evs[(size_t) j].vel > 0 && e.vel == 0)))
        {
            evs[(size_t) j + 1] = evs[(size_t) j];
            --j;
        }
        evs[(size_t) j + 1] = e;
    }
    for (int i = 0; i < nbEv; ++i)
    {
        const auto& e = evs[(size_t) i];
        if (e.note < 0 && integration != nullptr) // e.cc : le numero de la courbe
        {
            const auto& cb = jeu->x.ed.courbes.c[juce::jlimit (0, dds::Courbes::max - 1, e.cc)];
            uint32_t vise = 0;
            for (int v = 0; v < dds::maxPistes; ++v)
                // « Tout » laisse le kick tranquille : une courbe de style le fermait au fil du cycle, il perdait 8 dB (02/01/2027)
                vise |= dds::courbes::vise (cb, jeu->kit, v) && ! (cb.cible == dds::courbes::gTout && jeu->kit.son[v] != nullptr && std::strcmp (jeu->kit.son[v], "kick") == 0) ? 1u << v : 0u;
            integration->courbe (e.sample, e.cc, cb.par, cb.cc, vise, e.ccv);
            continue;
        }
        if (e.note < 0) // courbe CC seule
        {
            sortie.addEvent (juce::MidiMessage::controllerEvent (canal, juce::jlimit (0, 127, e.cc), juce::jlimit (0, 127, e.ccv)), e.sample);
            continue;
        }
        if (pilotage.muette && e.vel > 0)
            continue; // coupee depuis Cosmogony : les note-off passent
        if (integration != nullptr && e.vel > 0)
            integration->coup (e.sample, e.piste, e.vel, e.pt + (e.mf.actif ? e.mf.pitch : 0), e.mf.actif ? e.mf.decay : 0.5f,
                               (ppq0 + e.sample / samplesPerPpq) / vitesse());
        const int note = juce::jlimit (0, 127, e.note);
        if (e.vel > 0 && e.cc >= 0)
            sortie.addEvent (juce::MidiMessage::controllerEvent (canal, juce::jlimit (0, 127, e.cc), juce::jlimit (0, 127, e.ccv)), e.sample);
        if (e.vel > 0)
        {
            // 0.16 : pitch / decay / Haas des fills. MIDI : decay en CC 72, Haas en CC 76 (64 = centre), remis au centre
            // au premier coup apres le fill. Boson : un evenement par parametre, date en noires (le pitch ne change pas la note).
            const int mode = sortieModsFills.load();
            if (e.mf.actif && mode == 1)
            {
                sortie.addEvent (juce::MidiMessage::controllerEvent (canal, 72, juce::jlimit (0, 127, juce::roundToInt (e.mf.decay * 127.0f))), e.sample);
                sortie.addEvent (juce::MidiMessage::controllerEvent (canal, 76, juce::jlimit (0, 127, 64 + juce::roundToInt (e.mf.haas / 20.0f * 63.0f))), e.sample);
                ccFillsPoses = true;
            }
            else if (! e.mf.actif && ccFillsPoses)
            {
                sortie.addEvent (juce::MidiMessage::controllerEvent (canal, 72, 64), e.sample);
                sortie.addEvent (juce::MidiMessage::controllerEvent (canal, 76, 64), e.sample);
                ccFillsPoses = false;
            }
            if (e.mf.actif && mode == 0 && integration == nullptr)
            {
                using PM = droz::boson::ParametreModulation;
                const double pos = (ppq0 + e.sample / samplesPerPpq) / vitesse();
                const auto src = droz::boson::Source::drumSequencer;
                emettre (droz::boson::modulation (src, e.note, PM::pitch, (float) e.mf.pitch, pos));
                emettre (droz::boson::modulation (src, e.note, PM::decay, e.mf.decay, pos));
                emettre (droz::boson::modulation (src, e.note, PM::haas, e.mf.haas, pos));
            }
        }
        if (e.vel > 0)
        {
            // deux pistes sur la meme note (un hat transpose sur la caisse, une ghost) : on relance la note proprement
            if (tenue[(size_t) note])
                sortie.addEvent (juce::MidiMessage::noteOff (canal, note), e.sample);
            tenue[(size_t) note] = true;
            sortie.addEvent (juce::MidiMessage::noteOn (canal, note, static_cast<juce::uint8> (e.vel)), e.sample);
            // 0.21.1 : chaque note jouee part aussi par Boson (grille vivante de Cosmogony), relachee a vel 0
            emettre (droz::boson::noteJouee (droz::boson::Source::drumSequencer, instanceBoson, note, e.vel,
                                                   (ppq0 + e.sample / samplesPerPpq) / vitesse()));
            // 0.13 : frappes de kick (piste 1) et de snare (piste 3) pour les autres plugins Droz (basse qui suit, ducking)
            // 0.21.1 : frappes des hats (pistes 5 a 8, note 42) pour les Interactions d'Orbiter
            const bool hat = e.piste >= 4 && e.piste <= 7;
            if (e.piste == 0 || e.piste == 2 || hat)
            {
                droz::boson::Evenement fr;
                fr.type = droz::boson::TypeEvenement::frappe;
                fr.source = droz::boson::Source::drumSequencer;
                fr.note = e.piste == 0 ? 36 : (hat ? 42 : 38);
                fr.valeur = static_cast<uint8_t> (juce::jlimit (0, 127, e.vel));
                fr.positionNoires = (ppq0 + e.sample / samplesPerPpq) / vitesse();
                emettre (fr);
            }
        }
        else
        {
            if (! tenue[(size_t) note])
                continue; // deja coupee par une relance
            tenue[(size_t) note] = false;
            sortie.addEvent (juce::MidiMessage::noteOff (canal, note), e.sample);
            emettre (droz::boson::noteJouee (droz::boson::Source::drumSequencer, instanceBoson, note, 0,
                                                   (ppq0 + e.sample / samplesPerPpq) / vitesse()));
        }
    }

    expectedPpq = ppq1;
    wasPlaying = true;
    livrer (midi);
    rendreEcoute (buffer);
}

void PluginProcessor::declencher (int v, float vel, const char* son, float energie, int pt)
{
    auto& vx = voix[(size_t) v];
    auto t = timbreDe (son);
    if (pt != 0) // hauteur : l'ecoute suit (comme la voix du prototype)
    {
        const double k = std::pow (2.0, juce::jlimit (-48, 48, pt) / 12.0);
        t.f0 *= k;
        t.f1 *= k;
        t.f2 *= k;
    }
    const float a = std::pow (vel / 127.0f, 1.6f);
    const auto coef = [this] (float dec) { return dec <= 0.0f ? 0.0f : static_cast<float> (std::exp (std::log (0.001) / (dec * sampleRate))); };
    vx.f0 = t.f0;
    vx.f1 = t.f1 > 0 ? t.f1 : t.f0;
    vx.sweep = std::max (0.001, t.sweep);
    vx.f2 = t.f2;
    vx.t = 0.0;
    vx.forme = t.forme;
    vx.envTon = a * t.ton;
    vx.decTon = coef (t.decTon);
    vx.envBruit = a * t.bruit;
    vx.bruit = a * t.bruit;
    vx.decBruit = coef (t.decBruit);
    vx.filtre = t.filtre;
    vx.pan = t.pan;
    vx.claque = std::strcmp (son, "clap") == 0 ? 3 : 0;
    {
        vx.metal = std::strcmp (son, "ch") == 0 || std::strcmp (son, "ch2") == 0 || std::strcmp (son, "oh") == 0
                   || std::strcmp (son, "ride") == 0 || std::strcmp (son, "crash") == 0;
        vx.echelleMetal = std::strcmp (son, "ch2") == 0 ? 1.18 : (std::strcmp (son, "ride") == 0 ? 0.82 : 1.0);
    }
    vx.tClaque = 0.0;
    if (t.filtre != 0)
    {
        // Energie basse : son plus sourd (filtre plus bas) ; haute : plus brillant.
        const double e = energie, brillance = e < 0.5 ? 0.35 + 1.3 * e : 1.0 + 0.4 * (e - 0.5);
        const double fc = std::min (t.fBruit * brillance, 0.45 * sampleRate);
        vx.g = static_cast<float> (std::tan (juce::MathConstants<double>::pi * fc / sampleRate));
        vx.k = static_cast<float> (1.0 / t.q);
    }
    // charley ferme : coupe l'open hat (meme charley)
    if (std::strcmp (son, "ch") == 0 || std::strcmp (son, "ch2") == 0)
        for (int o = 0; o < dds::nbPistes; ++o)
            if (std::strcmp (jeu->kit.son[o], "oh") == 0)
                voix[(size_t) o].envBruit *= 0.05f;
}

void PluginProcessor::rendreEcoute (juce::AudioBuffer<float>& buffer)
{
    // Batterie d'esquisse, pour entendre le groove sans drum rack (et pour les rendus WAV).
    const bool on = pEcoute->load() > 0.5f;
    volumeEcoute.setTarget (on ? droz::dbToGain (pVolumeEcoute->load(), -40.0f) : 0.0f);
    const int numSamples = buffer.getNumSamples(), numChannels = buffer.getNumChannels();
    if (numChannels == 0)
        return;
    const double dt = 1.0 / sampleRate, twoPi = juce::MathConstants<double>::twoPi;
    int e = 0;
    for (int i = 0; i < numSamples; ++i)
    {
        for (; e < nbEv && evs[(size_t) e].sample <= i; ++e)
            if (evs[(size_t) e].vel > 0)
                declencher (evs[(size_t) e].piste, static_cast<float> (evs[(size_t) e].vel), evs[(size_t) e].son, evs[(size_t) e].energie, evs[(size_t) e].pt);

        const float g = volumeEcoute.next();
        float left = 0.0f, right = 0.0f;
        for (auto& vx : voix)
        {
            if (vx.envTon < 1.0e-5f && vx.envBruit < 1.0e-5f)
            {
                vx.envTon = vx.envBruit = 0.0f;
                continue;
            }
            float x = 0.0f;
            if (vx.envTon > 1.0e-5f)
            {
                const double f = vx.f0 * std::pow (vx.f1 / vx.f0, std::min (vx.t, vx.sweep) / vx.sweep);
                vx.phase += f * dt;
                vx.phase -= std::floor (vx.phase);
                const double ph = vx.phase;
                double w = vx.forme == 0 ? std::sin (twoPi * ph) : (vx.forme == 1 ? 1.0 - 4.0 * std::abs (ph - 0.5) : (ph < 0.5 ? 1.0 : -1.0));
                if (vx.f2 > 0.0)
                {
                    vx.phase2 += vx.f2 * dt;
                    vx.phase2 -= std::floor (vx.phase2);
                    w = 0.5 * (w + (vx.forme == 2 ? (vx.phase2 < 0.5 ? 1.0 : -1.0) : std::sin (twoPi * vx.phase2)));
                }
                x += vx.envTon * static_cast<float> (w);
                vx.envTon *= vx.decTon;
            }
            if (vx.envBruit > 1.0e-5f)
            {
                alea = alea * 1664525u + 1013904223u;
                float n = static_cast<float> (alea >> 8) / 8388608.0f - 1.0f;
                if (vx.metal)
                {
                    // six carres aux rapports de la 808 : un timbre de cymbale, pas un souffle
                    static constexpr double fm[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
                    float m = 0.0f;
                    for (int j = 0; j < 6; ++j)
                    {
                        vx.phm[j] += fm[j] * 1.7 * vx.echelleMetal * dt;
                        vx.phm[j] -= std::floor (vx.phm[j]);
                        m += vx.phm[j] < 0.5 ? 1.0f : -1.0f;
                    }
                    n = 0.75f * m / 6.0f * 1.6f + 0.25f * n;
                }
                float y = n;
                if (vx.filtre != 0)
                {
                    const float a1 = 1.0f / (1.0f + vx.g * (vx.g + vx.k)), a2 = vx.g * a1, a3 = vx.g * a2;
                    const float v3 = n - vx.ic2;
                    const float v1 = a1 * vx.ic1 + a2 * v3;
                    const float v2 = vx.ic2 + a2 * vx.ic1 + a3 * v3;
                    vx.ic1 = 2.0f * v1 - vx.ic1;
                    vx.ic2 = 2.0f * v2 - vx.ic2;
                    y = vx.filtre == 1 ? n - vx.k * v1 - v2 : v1 * vx.k * 2.0f;
                }
                x += vx.envBruit * y;
                vx.envBruit *= vx.decBruit;
                // clap : trois petits coups avant la queue
                if (vx.claque > 0)
                {
                    vx.tClaque += dt;
                    if (vx.tClaque >= 0.011)
                    {
                        vx.tClaque = 0.0;
                        vx.envBruit = vx.bruit;
                        --vx.claque;
                    }
                }
            }
            vx.t += dt;
            left += x * (1.0f - vx.pan);
            right += x * vx.pan;
        }
        // Limiteur de securite : saturation douce, et aucune valeur non finie ne sort.
        left = std::tanh (left * g);
        right = std::tanh (right * g);
        if (! std::isfinite (left) || ! std::isfinite (right))
        {
            left = right = 0.0f;
            for (auto& vx : voix)
                vx = {};
        }
        buffer.setSample (0, i, numChannels > 1 ? left : 0.5f * (left + right));
        if (numChannels > 1)
            buffer.setSample (1, i, right);
    }
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
// Etat
void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", versionEtat, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("courbes_masquees", courbesMasquees.load(), nullptr);
    state.setProperty ("compo_repliee", compoRepliee.load(), nullptr);
    state.setProperty ("disposition_ui", dispositionUI.load(), nullptr);
    state.setProperty ("hauteur_bas_ui", hauteurBasUI.load(), nullptr);
    state.setProperty ("edition_repliee", editionRepliee.load(), nullptr);
    state.setProperty ("carte_notes", carteNotes.load(), nullptr);
    state.setProperty ("mods_fills", sortieModsFills.load(), nullptr);
    state.setProperty ("suit_clave_cosmo", suitClaveCosmogony.load(), nullptr);
    state.setProperty ("suit_cosmogony", suitCosmogony.load(), nullptr);
    state.setProperty ("vie_cosmogony", vieCosmogony.load(), nullptr);
    state.setProperty ("tonalite_cosmogony", tonaliteCosmogony.load(), nullptr);
    state.setProperty ("snapshots_cosmogony", snapshotsCosmogony.load(), nullptr);
    state.setProperty ("cadenas_bibliotheque", juce::String (cadenas.texte()), nullptr);
    state.setProperty ("jeu_cosmogony", jeuCosmogony.load(), nullptr);
    {
        juce::String fx;
        for (int i = 0; i < 8; ++i)
            fx << (i > 0 ? " " : "") << (int) actionsEffets[(size_t) i].load();
        state.setProperty ("effets_cosmogony", fx, nullptr);
    }
    const auto monMappage = [this] {
        const juce::ScopedLock l (verrouMappeur);
        return mappeur != nullptr ? mappeur->instance() : instanceMappage;
    }();
    state.setProperty ("instance_mappage", juce::String::toHexString ((juce::int64) monMappage), nullptr);
    state.setProperty ("mes_regles", static_cast<int> (reglesActives.load()), nullptr);
    if (integration != nullptr)
        state.setProperty ("regles_0_11", true, nullptr);
    juce::String d;
    for (int v = 0; v < dds::nbPistes; ++v)
        d << (v > 0 ? " " : "") << decalage[(size_t) v].load();
    state.setProperty ("mutations", d, nullptr);
    // Pas ecrits a la main et memoires : copies brutes de structures de taille fixe (relues seulement si la taille colle).
    state.setProperty ("editions", juce::MemoryBlock (&editionsUI, sizeof (editionsUI)).toBase64Encoding(), nullptr);
    state.setProperty ("structure", juce::MemoryBlock (&structureUI, sizeof (structureUI)).toBase64Encoding(), nullptr); // 0.22
    state.setProperty ("kit", juce::MemoryBlock (&kitPerso, sizeof (kitPerso)).toBase64Encoding(), nullptr);              // 0.28
    {
        juce::StringArray noms; // 0.37 : noms des parametres pilotes par les courbes
        for (const auto& n : nomsCourbes)
            noms.add (n.replaceCharacter ('\n', ' ').replaceCharacter ('\r', ' '));
        state.setProperty ("noms_courbes", noms.joinIntoString ("\n"), nullptr);
    }
    juce::ValueTree mems ("MEMOIRES");
    for (int i = 0; i < nbMemoires; ++i)
        if (memoires[(size_t) i].pleine)
        {
            juce::ValueTree m ("MEMOIRE");
            m.setProperty ("rang", i, nullptr);
            m.setProperty ("contenu", juce::MemoryBlock (memoires[(size_t) i].contenu.get(), sizeof (dds::Instantane)).toBase64Encoding(), nullptr);
            m.setProperty ("nom", memoires[(size_t) i].nom, nullptr);
            m.setProperty ("couleur", memoires[(size_t) i].couleur, nullptr);
            if (! memoires[(size_t) i].refs.empty())
                m.setProperty ("refs", juce::String::fromUTF8 (memoires[(size_t) i].refs.c_str()), nullptr);
            mems.appendChild (m, nullptr);
        }
    state.removeChild (state.getChildWithName ("MEMOIRES"), nullptr);
    state.appendChild (mems, nullptr);
    state.setProperty ("banques", banquesVisibles.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages actuels plutot que de planter
    claveParamVu = -1; // la clave de l'etat lu fera foi au prochain tic

    auto state = juce::ValueTree::fromXml (*xml);
    // version_etat 1 = premier format. Convertir ici les anciens formats quand il y en aura.
    editorWidth = juce::jlimit (baseWidth / 2, baseWidth * 2, static_cast<int> (state.getProperty ("largeur", baseWidth)));
    editorHeight = juce::jlimit (baseHeight / 2, baseHeight * 2, static_cast<int> (state.getProperty ("hauteur", baseHeight)));
    courbesMasquees = static_cast<bool> (state.getProperty ("courbes_masquees", false));
    compoRepliee = static_cast<bool> (state.getProperty ("compo_repliee", false));
    dispositionUI = juce::jlimit (-1, 1023, static_cast<int> (state.getProperty ("disposition_ui", -1)));
    hauteurBasUI = juce::jlimit (120, 420, static_cast<int> (state.getProperty ("hauteur_bas_ui", 172)));
    editionRepliee = static_cast<bool> (state.getProperty ("edition_repliee", false));
    carteNotes = juce::jlimit (0, (int) dds::Carte::nb - 1, static_cast<int> (state.getProperty ("carte_notes", 0)));
    sortieModsFills = juce::jlimit (0, 2, static_cast<int> (state.getProperty ("mods_fills", 0)));
    suitClaveCosmogony = static_cast<bool> (state.getProperty ("suit_clave_cosmo", true));
    suitCosmogony = static_cast<bool> (state.getProperty ("suit_cosmogony", true));
    vieCosmogony = static_cast<bool> (state.getProperty ("vie_cosmogony", true));
    tonaliteCosmogony = static_cast<bool> (state.getProperty ("tonalite_cosmogony", true));
    snapshotsCosmogony = static_cast<bool> (state.getProperty ("snapshots_cosmogony", true));
    cadenas = droz::biblio::Cadenas::depuisTexte (state.getProperty ("cadenas_bibliotheque", "rms").toString().toStdString());
    jeuCosmogony = static_cast<bool> (state.getProperty ("jeu_cosmogony", true));
    if (const auto fx = state.getProperty ("effets_cosmogony").toString(); fx.isNotEmpty())
    {
        juce::StringArray t;
        t.addTokens (fx, " ", "");
        for (int i = 0; i < 8 && i < t.size(); ++i)
            actionsEffets[(size_t) i] = (uint8_t) juce::jlimit (0, (int) ActionEffet::nb - 1, t[i].getIntValue());
    }
    if (const auto im = state.getProperty ("instance_mappage").toString(); im.isNotEmpty())
    {
        const juce::ScopedLock l (verrouMappeur);
        instanceMappage = (uint64_t) im.getHexValue64();
        if (mappeur != nullptr)
            mappeur->poserInstance (instanceMappage);
    }
    if (state.hasProperty ("mes_regles"))
    {
        reglesActives = static_cast<uint32_t> (static_cast<int> (state.getProperty ("mes_regles")));
        if (integration != nullptr && ! state.hasProperty ("regles_0_11")) // Zomban (02/01/2027) : decochee de base, aussi dans les projets d'avant
            reglesActives = reglesActives.load() & ~(uint32_t) dds::regles::pasKickSurCaisse;
    }
    const auto tokens = juce::StringArray::fromTokens (state.getProperty ("mutations").toString(), " ", "");
    for (int v = 0; v < dds::nbPistes; ++v)
        decalage[(size_t) v] = tokens.size() == dds::nbPistes ? juce::jlimit (0, 1000000, tokens[v].getIntValue()) : 0;
    structureUI = {};
    {
        // 0.37 : noms des parametres pilotes par les courbes (absent = vides)
        const auto noms = juce::StringArray::fromLines (state.getProperty ("noms_courbes").toString());
        for (size_t k = 0; k < nomsCourbes.size(); ++k)
            nomsCourbes[k] = (int) k < noms.size() ? noms[(int) k].substring (0, 40) : juce::String();
    }
    {
        // 0.28 : sons et groupes des pistes (lecture tolerante : illisible = ceux du style)
        kitPerso = {};
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (state.getProperty ("kit").toString()) && mb.getSize() == sizeof (KitPerso))
        {
            KitPerso k;
            std::memcpy (static_cast<void*> (&k), mb.getData(), sizeof (KitPerso));
            if (k.version == 1)
            {
                for (int v = 0; v < dds::maxPistes; ++v)
                {
                    k.son[v] = (int8_t) (k.son[v] >= 0 && k.son[v] < droz::kit::nbSons ? k.son[v] : -1);
                    k.groupe[v] = (int8_t) (k.groupe[v] >= 0 && k.groupe[v] < droz::kit::maxGroupes ? k.groupe[v] : -1);
                }
                for (auto& g : k.groupes)
                {
                    g.nom[droz::kit::tailleNom - 1] = 0;
                    g.couleur = (uint8_t) (g.couleur % 8);
                }
                kitPerso = k;
            }
        }
        ++versionKit;
        publierSons();
    }
    {
        // 0.22 : onglets Structure et Interactions (lecture tolerante : un bloc plus court garde les valeurs par defaut)
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (state.getProperty ("structure").toString()) && mb.getSize() > 0)
        {
            std::memcpy (&structureUI, mb.getData(), std::min (mb.getSize(), sizeof (structureUI)));
            if (structureUI.version != 1)
                structureUI = {};
            structureUI.phrase = static_cast<uint8_t> (juce::jlimit (0, 32, (int) structureUI.phrase));
            structureUI.drop = static_cast<int8_t> (juce::jlimit (-1, 31, (int) structureUI.drop));
            for (auto& f : structureUI.fill)
                f = static_cast<uint8_t> (juce::jlimit (0, dds::nbTypesFill, (int) f));
            for (auto& n : structureUI.lienNom)
                n[31] = 0;
        }
    }
    editionsUI = {};
    {
        juce::MemoryBlock mb;
        // 0.2-0.5 : editions plus courtes (sans l'onglet Jeu 0.6) ; le reste garde sa valeur par defaut
        if (mb.fromBase64Encoding (state.getProperty ("editions").toString()))
        {
            if (mb.getSize() == sizeof (dds::Editions))
                std::memcpy (&editionsUI, mb.getData(), mb.getSize());
            else if (mb.getSize() == sizeof (dds::Editions07))
            {
                auto vieux = std::make_unique<dds::Editions07>(); // 0.7 : 12 pistes, pas sans hauteur
                std::memcpy (vieux.get(), mb.getData(), mb.getSize());
                dds::convertir (*vieux, editionsUI);
            }
            else if (mb.getSize() + 4 > offsetof (dds::Editions06, fillVerrou) && mb.getSize() <= sizeof (dds::Editions06))
            {
                dds::Editions06 vieux; // 0.2-0.6 : 16 pas par piste
                std::memcpy (&vieux, mb.getData(), mb.getSize());
                dds::convertir (vieux, editionsUI);
            }
        }
    }
    for (auto& m : memoires)
        m.pleine = false;
    for (const auto& m : state.getChildWithName ("MEMOIRES"))
    {
        const int i = m.getProperty ("rang", -1);
        juce::MemoryBlock mb;
        if (i < 0 || i >= nbMemoires)
            continue;
        if (memoires[(size_t) i].contenu == nullptr)
            memoires[(size_t) i].contenu = std::make_unique<dds::Instantane>();
        memoires[(size_t) i].version = ++versionMemoires;
        if (mb.fromBase64Encoding (m.getProperty ("contenu").toString())
            && dds::lireInstantane (mb.getData(), mb.getSize(), *memoires[(size_t) i].contenu))
        {
            if (integration == nullptr)
                sansMarqueMain (memoires[(size_t) i].contenu->ed);
            memoires[(size_t) i].pleine = true;
            memoires[(size_t) i].nom = m.getProperty ("nom", "").toString();
            memoires[(size_t) i].couleur = juce::jlimit (0, nbCouleursMemoire - 1, static_cast<int> (m.getProperty ("couleur", i % nbCouleursMemoire)));
            memoires[(size_t) i].refs = m.getProperty ("refs", "").toString().toStdString();
        }
    }
    {
        int nb = juce::jlimit (1, nbBanques, static_cast<int> (state.getProperty ("banques", 4)));
        for (int i = 0; i < nbMemoires; ++i) // une memoire au-dela : sa banque reste visible
            if (memoires[(size_t) i].pleine)
                nb = std::max (nb, i / 16 + 1);
        banquesVisibles = nb;
    }
    state.removeChild (state.getChildWithName ("MEMOIRES"), nullptr);
    annulationsOubliees += (int) annulations.size() + 1; // les marques d'avant ne servent plus jamais
    annulations.clear();
    retablissements.clear();
    memoireActive = -1;
    memoireEnAttente = -1;
    const bool viseeConnue = state.getChildWithProperty ("id", "intensite_visee").isValid();
    apvts.replaceState (state);
    if (! viseeConnue)
        if (auto* prm = apvts.getParameter ("intensite_visee"))
            prm->setValueNotifyingHost (prm->convertTo0to1 (pIntensite->load())); // etats d'avant la 0.12 : visee = celle qui joue
    dds::preparerCourbes (editionsUI, pStyle->load());
    if (integration != nullptr)
    {
        carteNotes = (int) dds::Carte::drozDrumMachine;
        signatureDM = 0;
    }
    publierEditions();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}

//==============================================================================
// 24/12 (homogeneisation) : les memes gestes que Cosmogony et Orbiter. Des reglages qui bougent ensemble ; le groove
// suit a la mesure suivante (la generation lit les reglages mesure par mesure). Fil de l'interface.
void PluginProcessor::geste (int g)
{
    const auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const auto poser = [this] (const char* id, float v) {
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (juce::jlimit (0.0f, 100.0f, v)));
            prm->endChangeGesture();
        }
    };
    const auto decaler = [&] (const char* id, float d) { poser (id, val (id) + d); };
    switch (g)
    {
        case 1:
            decaler ("energie", 15.0f);
            decaler ("densite", 15.0f);
            decaler ("complexite", 10.0f);
            break;
        case 2:
            poser ("energie", 100.0f - val ("energie"));
            poser ("symetrie", 100.0f - val ("symetrie"));
            decaler ("densite", val ("densite") > 50.0f ? -25.0f : 25.0f);
            reglerClaveModele (1 + claveModele() % (dds::roles::nbModeles - 1));
            break;
        case 3:
            decaler ("densite", -35.0f);
            decaler ("energie", -25.0f);
            decaler ("complexite", -20.0f);
            break;
        default: break;
    }
    if (integration != nullptr && (g == 1 || g == 3)) // le curseur Energie suit
        poser ("intensite_visee", juce::jlimit (1.0f, 5.0f, val ("intensite_visee") + (g == 1 ? 1.0f : -1.0f)));
}

//==============================================================================
// 0.28 : sons et groupes des pistes (droz/kit.h, commun avec la boite a rythme). Fil de l'interface.
droz::kit::Son PluginProcessor::sonDe (int v) const
{
    if (sonChoisi (v))
        return (droz::kit::Son) kitPerso.son[v];
    const auto kit = dds::kitDe (reglages());
    if (v == 1 || v == 3) // ghost kick, ghost snare (le style ne change pas ces deux places)
        return v == 1 ? droz::kit::Son::kickFantome : droz::kit::Son::snareFantome;
    droz::kit::Son s = droz::kit::Son::peau;
    if (v >= 0 && v < dds::maxPistes && droz::kit::sonDeNote (kit.note[v], s))
        return s;
    return v >= dds::nbPistes ? droz::kit::Son::glitch : droz::kit::Son::peau;
}

int PluginProcessor::groupeDe (int v) const
{
    if (v >= 0 && v < dds::maxPistes && kitPerso.groupe[v] >= 0 && kitPerso.groupes[kitPerso.groupe[v]].actif)
        return kitPerso.groupe[v];
    const int g = droz::kit::groupeParDefaut (sonDe (v));
    return kitPerso.groupes[g].actif ? g : 0;
}

juce::String PluginProcessor::nomPiste (int v) const
{
    if (integration != nullptr)
        if (const auto nom = integration->nomPiste (v); nom.isNotEmpty())
            return nom;
    if (! sonChoisi (v))
        return ddsui::nomPiste (dds::kitDe (reglages()), v);
    return juce::String::fromUTF8 (droz::kit::info (sonDe (v)).nom);
}

juce::String PluginProcessor::nomGroupe (int g) const
{
    g = juce::jlimit (0, droz::kit::maxGroupes - 1, g);
    const juce::String n = juce::String::fromUTF8 (kitPerso.groupes[g].nom);
    return n.isNotEmpty() ? n : juce::String::fromUTF8 (droz::kit::nomGroupe (g));
}

// 0.29 : le moteur (metiers) et la boite a rythme comptent les sons dans le meme ordre
static_assert ((int) droz::kit::Son::nb == (int) dds::metiers::nbSons && (int) droz::kit::Son::crash == (int) dds::metiers::crash
               && (int) droz::kit::Son::peau == (int) dds::metiers::peau && (int) droz::kit::Son::glitch == (int) dds::metiers::glitch);

namespace
{
// la cle du son pour la carte de notes (moteur/Cartes.h)
const char* cleCarte (droz::kit::Son s)
{
    using S = droz::kit::Son;
    switch (s)
    {
        case S::kick: case S::kickFantome: return "kick";
        case S::snare: case S::snareFantome: return "snare";
        case S::rim: return "rim";
        case S::clap: return "clap";
        case S::hatFerme: return "ch";
        case S::hatPedale: return "ch2";
        case S::hatOuvert: return "oh";
        case S::shaker: return "shk";
        case S::cabasa: return "cab";
        case S::tambourin: return "tamb";
        case S::ride: return "ride";
        case S::clocheRide: case S::cloche: case S::triangle: return "bell";
        case S::crash: return "crash";
        case S::tomAigu: return "tomh";
        case S::tom: return "tom";
        case S::tomBasse: return "toml";
        case S::conga: case S::peau: return "conga";
        case S::woodblock: return "wood";
        case S::clave: return "clave";
        default: return nullptr;
    }
}
} // namespace

void PluginProcessor::choisirSon (int v, int s)
{
    if (v < 0 || v >= dds::maxPistes)
        return;
    if (integration != nullptr)
        return integration->choisirSon (v, s);
    kitPerso.son[v] = (int8_t) (s >= 0 && s < droz::kit::nbSons ? s : -1);
    kitPerso.groupe[v] = -1; // le groupe suit le nouveau son (crash -> Cymbales, shaker -> Hats)
    publierSons(); // avant reglerPiste, qui republie les editions : le moteur recalcule avec le nouveau son
    int n = 0;
    if (s >= 0)
    {
        const auto so = (droz::kit::Son) s;
        n = dds::noteCarte (static_cast<dds::Carte> (carteNotes.load()), v, cleCarte (so), droz::kit::info (so).note);
    }
    reglerPiste (v, ChampPiste::note, n);
    ++versionKit;
    publierSons();
}

void PluginProcessor::choisirGroupe (int v, int g)
{
    if (v < 0 || v >= dds::maxPistes || g < -1 || g >= droz::kit::maxGroupes)
        return;
    if (integration != nullptr)
        return integration->choisirGroupe (v, g);
    kitPerso.groupe[v] = (int8_t) g;
    if (g >= 0)
        kitPerso.groupes[g].actif = 1;
    ++versionKit;
    publierSons();
}

void PluginProcessor::renommerGroupe (int g, const juce::String& nom)
{
    if (g < 0 || g >= droz::kit::maxGroupes)
        return;
    droz::kit::copierNom (kitPerso.groupes[g].nom, nom.trim().toRawUTF8());
    if (integration != nullptr)
        integration->changerGroupe (g, kitPerso.groupes[g]);
    ++versionKit;
    publierSons();
}

void PluginProcessor::colorerGroupe (int g, int couleur)
{
    if (g < 0 || g >= droz::kit::maxGroupes)
        return;
    kitPerso.groupes[g].couleur = (uint8_t) juce::jlimit (0, 7, couleur);
    if (integration != nullptr)
        integration->changerGroupe (g, kitPerso.groupes[g]);
    ++versionKit;
    publierSons();
}

int PluginProcessor::ajouterGroupe()
{
    for (int g = 0; g < droz::kit::maxGroupes; ++g)
        if (! kitPerso.groupes[g].actif)
        {
            kitPerso.groupes[g].actif = 1;
            if (integration != nullptr)
                integration->changerGroupe (g, kitPerso.groupes[g]);
            ++versionKit;
            publierSons();
            return g;
        }
    return -1;
}

droz::kit::Kit PluginProcessor::kitPublie() const
{
    droz::kit::Kit k;
    std::copy (std::begin (kitPerso.groupes), std::end (kitPerso.groupes), k.groupes.begin());
    const auto& noms = ddsui::nomsStyles();
    droz::kit::copierNom (k.nom, noms[juce::jlimit (0, juce::jmax (0, noms.size() - 1), (int) apvts.getRawParameterValue ("style")->load())].toRawUTF8());
    const auto kit = dds::kitDe (reglages());
    const auto carte = static_cast<dds::Carte> (carteNotes.load());
    const int n = nbPistesActives();
    for (int v = 0; v < n && v < droz::kit::maxPistes; ++v)
    {
        auto& p = k.pistes[(size_t) v];
        p.active = 1;
        p.son = sonDe (v);
        p.groupe = (uint8_t) groupeDe (v);
        p.role = (droz::kit::Role) juce::jlimit (0, 6, roleEffectif (v));
        const int nn = reglagePiste (v, ChampPiste::note);
        p.note = (uint8_t) juce::jlimit (0, 127, nn > 0 ? nn : dds::noteCarte (carte, v, kit.son[v], kit.note[v]));
        p.varianteDe = (int8_t) (p.son == droz::kit::Son::kickFantome ? 0 : p.son == droz::kit::Son::snareFantome ? 2 : -1);
        p.coupee = piste_muette (v) ? 1 : 0;
        droz::kit::copierNom (p.nom, nomPiste (v).toRawUTF8());
    }
    return k;
}
