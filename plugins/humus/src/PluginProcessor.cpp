#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 1 : volume seul (0.1.0). 2 : les reglages de la voix (0.2.0), ajoutes avec leur valeur par defaut.
// 3 : couche B, grave, bruit, filtre 2, routage, macros, page montree (0.3.0), ajoutes avec une valeur neutre.
// 4 : un seul ecran (0.3.1). Plus de page montree ; la fenetre a change de proportions, la taille gardee par un
//     etat plus ancien est oubliee.
// 5 : le mouvement (0.4.0) : trois Ondes, huit liens, Hauteur. Le Mouvement d'avant devient des Ondes et des liens
//     (`convertirMouvement`). La fenetre a encore grandi, meme regle qu'au 4.
// 6 : le son pose (`son`, son identifiant), le dernier jeu recu de Compost (`jeu_recu`) et le cadenas (0.5.0). Un
//     projet plus ancien se rouvre cadenas ferme : Compost ne lui change pas un son regle a la main.
// 7 : Baffle et Niveau du son, ajoutes avec une valeur neutre ; `jeu_recu` garde la valeur du CC 119 telle que recue,
//     esthetique ou preset (0.6.0).
// 8 : cinq roles de plus (Accords, Arpege, Contrechant, Batterie, FX), les huit pieces et le kit, ajoutes neutres. Le kit
//     se garde aussi par son nom (`kit_nom`) : la Drum Machine peut en ajouter ou les ranger autrement (0.7.0).
// 9 : les effets de Canopee, ajoutes doses a zero ; la fenetre s'elargit (1520 x 880), meme regle qu'au 4.
constexpr int stateVersion = 9;
constexpr int aucuneDemande = -1, demandeDeRetour = -2; // valeurs de `sonDemande`, en plus d'un rang
constexpr double voileAuPlus = 0.15; // en secondes : passe ce temps la sortie revient, meme si l'interface est figee
/** Les notes qui frappent chaque piece quand on l'essaie d'un clic. */
constexpr int notesBatterie[humus::nombreDePieces] = { 36, 38, 39, 37, 42, 45, 51, 49 };
constexpr int notesFx[humus::nombreDePieces] = { 36, 37, 38, 39, 40, 42, 44, 45 };
constexpr int ticsDuVoile = 3; // minuterie a 30 ms : la sortie a le temps de s'effacer (15 ms) avant qu'on change le son

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    const auto lire = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    lu = { lire ("volume"), lire ("a_forme"), lire ("a_epaisseur"), lire ("f1_coupure"), lire ("f1_resonance"),
           lire ("f1_env"), lire ("duree"), lire ("saturation"), lire ("role"), lire ("geste"), lire ("f1_type"),
           lire ("glisse"), lire ("glisse_mode"), lire ("accent"), lire ("f1_suivi"), lire ("a_phase"),
           lire ("a_moteur"), lire ("a_niveau"), lire ("a_octave"), lire ("a_accord"), lire ("a_fin"),
           lire ("b_moteur"), lire ("b_forme"), lire ("b_epaisseur"), lire ("b_niveau"), lire ("b_octave"),
           lire ("b_accord"), lire ("b_fin"),
           lire ("grave"), lire ("grave_octave"), lire ("grave_forme"), lire ("bruit"), lire ("bruit_couleur"),
           lire ("f2_type"), lire ("f2_coupure"), lire ("f2_resonance"), lire ("f2_env"), lire ("f2_suivi"), lire ("routage"),
           lire ("m_energie"), lire ("m_souffle"), lire ("m_eclat"), lire ("m_timbre"), lire ("m_epaisseur"),
           lire ("m_mouvement"), lire ("m_espace"), lire ("hauteur"), lire ("cadenas"),
           lire ("baffle"), lire ("niveau_son"), lire ("kit"), {}, {}, {},
           { lire ("chene_dose"), lire ("chene_couleur"), lire ("chene_type") },
           { lire ("tremble_dose"), lire ("tremble_vitesse"), lire ("tremble_pas"), lire ("tremble_type") },
           { lire ("saule_dose"), lire ("saule_retours"), lire ("saule_couleur"), lire ("saule_pas"), lire ("saule_type") },
           { lire ("sequoia_dose"), lire ("sequoia_taille"), lire ("sequoia_couleur"), lire ("sequoia_recul") },
           { lire ("pompe_dose"), lire ("pompe_retour"), lire ("pompe_sur"), lire ("pompe_cible") } };
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        const auto lireOnde = [&] (const char* suffixe) { return apvts.getRawParameterValue (id + suffixe); };
        lu.ondes[i] = { lireOnde ("forme"), lireOnde ("calage"), lireOnde ("pas"), lireOnde ("hz"), lireOnde ("depart") };
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        lu.liens[i] = { apvts.getRawParameterValue (id + "source"), apvts.getRawParameterValue (id + "cible"), apvts.getRawParameterValue (id + "dose") };
    }
    for (int i = 0; i < humus::nombreDePieces; ++i)
    {
        const auto id = "p" + juce::String (i + 1) + "_";
        const auto lirePiece = [&] (const char* suffixe) { return apvts.getRawParameterValue (id + suffixe); };
        lu.pieces[i] = { lirePiece ("hauteur"), lirePiece ("longueur"), lirePiece ("couleur"), lirePiece ("niveau") };
    }
    startTimer (30);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur numero de version (1) ne changent JAMAIS apres une sortie : les projets et les
    // automations des DAW en dependent. Le libelle, lui, peut changer (il changera avec le theme, palier 5).
    // Un nouveau parametre s'ajoute en fin de liste. Prefixes : a_ et b_ = les deux couches, f1_ et f2_ = les deux
    // filtres, m_ = les macros.
    const auto pourcent = [&layout] (const char* id, const char* nom, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaut,
            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choix = [&layout] (const char* id, const char* nom, const juce::StringArray& liste, int defaut = 0) {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, texte (nom), liste, defaut));
    };
    // Coupure : echelle logarithmique, une octave prend la meme course partout.
    const auto coupure = [&layout] (const char* id, const char* nom, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 },
            texte (nom),
            juce::NormalisableRange<float> (
                20.0f, 20000.0f,
                [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
                [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
                [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
            defaut,
            juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                [] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) : juce::String (v / 1000.0f, 2) + " k"; })));
    };
    const auto etendue = [&layout] (const char* id, const char* nom, float bas, float haut, float pas, float defaut, const char* unite) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (bas, haut, pas), defaut,
            juce::AudioParameterFloatAttributes().withLabel (texte (unite))));
    };

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 },
        "Volume",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.01f),
        -6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    pourcent ("a_forme", "Forme", 0.0f);
    pourcent ("a_epaisseur", "Épaisseur", 0.0f);
    coupure ("f1_coupure", "Coupure", 300.0f);
    pourcent ("f1_resonance", "Résonance", 25.0f);
    pourcent ("f1_env", "Balayage", 55.0f);
    pourcent ("duree", "Durée", 50.0f);
    pourcent ("saturation", "Saturation", 20.0f);

    choix ("role", "Rôle", { "Basse", "Libre", texte ("Mélodie"), "Nappe", "Accords", texte ("Arpège"), "Contrechant", "Batterie", "FX" });
    choix ("geste", "Geste", { texte ("Frappé"), texte ("Pincé"), texte ("Soufflé"), texte ("Frotté"), "Tenu" });
    choix ("f1_type", "Filtre", { texte ("Échelle 24 dB"), "Passe-bas 12 dB", "Passe-bande", "Passe-haut" });
    {
        juce::NormalisableRange<float> plage (0.0f, 1000.0f, 1.0f);
        plage.setSkewForCentre (150.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "glisse", 1 }, texte ("Glissé"), plage, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("ms")));
    }
    choix ("glisse_mode", "Quand glisser", { texte ("Notes liées"), "Toujours" });
    pourcent ("accent", "Accent", 50.0f);
    pourcent ("f1_suivi", "Suivi", 50.0f);
    choix ("a_phase", "Départ d'onde", { texte ("Remis à zéro"), "Libre" });

    // 0.3.0 : chaque nouveau reglage a une valeur par defaut qui ne change pas le son d'un projet de la 0.2.0.
    const juce::StringArray moteurs { "Analogique", "Table Harmoniques", "Table Voyelles", texte ("Table Résonance"), "Table Creuse",
                                      "FM douce", "FM creuse", "FM cloche" };
    const juce::StringArray octaves { "-2", "-1", "0", "+1", "+2" };
    const juce::StringArray filtres { texte ("Échelle 24 dB"), "Passe-bas 12 dB", "Passe-bande", "Passe-haut" };
    choix ("a_moteur", "Moteur A", moteurs);
    pourcent ("a_niveau", "Niveau A", 100.0f);
    choix ("a_octave", "Octave A", octaves, 2);
    etendue ("a_accord", "Accord A", -12.0f, 12.0f, 1.0f, 0.0f, "demi-tons");
    etendue ("a_fin", "Fin A", -50.0f, 50.0f, 0.1f, 0.0f, "cents");
    choix ("b_moteur", "Moteur B", moteurs);
    pourcent ("b_forme", "Forme B", 0.0f);
    pourcent ("b_epaisseur", "Épaisseur B", 0.0f);
    pourcent ("b_niveau", "Niveau B", 0.0f);
    choix ("b_octave", "Octave B", octaves, 2);
    etendue ("b_accord", "Accord B", -12.0f, 12.0f, 1.0f, 0.0f, "demi-tons");
    etendue ("b_fin", "Fin B", -50.0f, 50.0f, 0.1f, 0.0f, "cents");
    pourcent ("grave", "Grave", 0.0f);
    choix ("grave_octave", "Octave du grave", { "Une octave dessous", "Deux octaves dessous" });
    choix ("grave_forme", "Forme du grave", { "Son pur", texte ("Carré") });
    pourcent ("bruit", "Bruit", 0.0f);
    pourcent ("bruit_couleur", "Couleur du bruit", 50.0f);
    choix ("f2_type", "Filtre 2", filtres, 1);
    coupure ("f2_coupure", "Coupure 2", 2000.0f);
    pourcent ("f2_resonance", "Résonance 2", 25.0f);
    pourcent ("f2_env", "Balayage 2", 0.0f);
    pourcent ("f2_suivi", "Suivi 2", 50.0f);
    choix ("routage", "Routage", { "Filtre 1 seul", texte ("En série"), texte ("En parallèle"), texte ("Séparés") });
    pourcent ("m_energie", "Énergie", 100.0f);
    pourcent ("m_souffle", "Souffle", 100.0f);
    pourcent ("m_eclat", "Éclat", 50.0f);
    pourcent ("m_timbre", "Timbre", 50.0f);
    pourcent ("m_epaisseur", "Épaisseur en plus", 0.0f);
    pourcent ("m_mouvement", "Mouvement", 100.0f); // 0 jusqu'a la 0.3.1 : sans lien, 100 ne change rien au son
    pourcent ("m_espace", "Espace", 50.0f);

    // 0.4.0 : le mouvement. La source et la cible d'un lien sont des nombres a plage large (0 a 15, 0 a 63) : une
    // source ou une cible ajoutee plus tard ne decalera pas les automations.
    etendue ("hauteur", "Hauteur", -12.0f, 12.0f, 0.01f, 0.0f, "demi-tons");
    static const int pasDeDepart[humus::nombreDOndes] = { 3, 6, 12 }; // une mesure, une noire, une double croche
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        const auto nom = " " + juce::String (i + 1);
        const auto choixOnde = [&] (const char* suffixe, const char* debut, const juce::StringArray& liste, int defaut) {
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id + suffixe, 1 }, texte (debut) + nom, liste, defaut));
        };
        choixOnde ("forme", "Forme Onde", { "Sinus", "Rampe", texte ("Carré"), "Hasard", texte ("Dérive") }, 0);
        choixOnde ("calage", "Calage Onde", { "Tempo", "Libre" }, 0);
        choixOnde ("pas", "Vitesse Onde",
                   { "8 mesures", "4 mesures", "2 mesures", "1 mesure", "1/2", texte ("1/4 pointée"), "1/4", texte ("1/8 pointée"), "1/4 triolet",
                     "1/8", texte ("1/16 pointée"), "1/8 triolet", "1/16", "1/16 triolet", "1/32" },
                   pasDeDepart[i]);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + "hz", 1 },
            "Vitesse libre Onde" + nom,
            juce::NormalisableRange<float> (
                0.02f, 40.0f,
                [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
                [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
                [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
            1.0f,
            juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                [] (float v, int) { return juce::String (v, v < 10.0f ? 2 : 1); })));
        choixOnde ("depart", "Départ Onde", { "Continu", texte ("À la note") }, 0);
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        const auto nom = "Lien " + juce::String (i + 1);
        // Pas d'automation : on ne rebranche pas un lien depuis une courbe. La dose, elle, s'automatise.
        const auto fixe = juce::AudioParameterIntAttributes().withAutomatable (false);
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id + "source", 1 }, nom + " source", 0, 15, 0, fixe));
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id + "cible", 1 }, nom + " cible", 0, 63, 0, fixe));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + "dose", 1 }, nom + " dose", juce::NormalisableRange<float> (-100.0f, 100.0f, 0.01f, 0.5f, true), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
                [] (float v, int) { return juce::String (v, std::abs (v) < 10.0f ? 2 : 1); })));
    }

    // 0.5.0 : le cadenas qui retient le son quand Compost change de preset. Pas d'automation.
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "cadenas", 1 }, "Cadenas", juce::StringArray { "Ouvert", texte ("Fermé") }, 0,
                                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));

    // 0.6.0 : l'ampli, et le niveau propre au son. A zero, rien ne change dans un projet d'avant.
    pourcent ("baffle", "Baffle", 0.0f);
    etendue ("niveau_son", "Niveau du son", -24.0f, 6.0f, 0.1f, 0.0f, "dB");

    // 0.7.0 : les roles Batterie et FX. Huit pieces, les memes quatre reglages ; ce qu'est la piece depend du role
    // (`nomDePiece`). Au depart elles ne changent rien au kit.
    for (int i = 1; i <= humus::nombreDePieces; ++i)
    {
        const auto id = "p" + juce::String (i) + "_";
        const auto nom = [i] (const char* quoi) { return "Pièce " + std::to_string (i) + " " + quoi; };
        etendue ((id + "hauteur").toRawUTF8(), nom ("hauteur").c_str(), -12.0f, 12.0f, 0.1f, 0.0f, "demi-tons");
        pourcent ((id + "longueur").toRawUTF8(), nom ("longueur").c_str(), 50.0f);
        pourcent ((id + "couleur").toRawUTF8(), nom ("couleur").c_str(), 50.0f);
        etendue ((id + "niveau").toRawUTF8(), nom ("niveau").c_str(), humus::niveauMuet, 12.0f, 0.1f, 0.0f, "dB");
    }
    juce::StringArray kits;
    for (int i = 0; i < humus::Batterie::nombreDeKits(); ++i)
        kits.add (texte (humus::Batterie::nomDuKit (i)));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "kit", 1 }, "Kit", kits, 0,
                                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));

    // Les effets de Canopee. Le futur plugin seul reprendra ces identifiants. Doses a zero : rien ne change au son.
    const juce::StringArray durees { "1 mesure", "1/2", texte ("1/4 pointée"), "1/4", texte ("1/8 pointée"), "1/4 triolet", "1/8", texte ("1/16 pointée"), "1/8 triolet", "1/16", "1/32" };
    jassert (durees.size() == canopee::nombreDePas);
    const auto logarithme = [&layout] (const char* id, const char* nom, float bas, float haut, float defaut, const char* unite, int decimales) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom),
            juce::NormalisableRange<float> (
                bas, haut,
                [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
                [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
                [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
            defaut,
            juce::AudioParameterFloatAttributes().withLabel (unite).withStringFromValueFunction ([decimales] (float v, int) { return juce::String (v, decimales); })));
    };
    pourcent ("chene_dose", "Chêne", 0.0f);
    pourcent ("chene_couleur", "Chêne couleur", 50.0f);
    choix ("chene_type", "Chêne écorce", { "Chaude", "Dure", texte ("Repliée") });
    pourcent ("tremble_dose", "Tremble", 0.0f);
    logarithme ("tremble_vitesse", "Tremble vitesse", 0.05f, 10.0f, 0.6f, "Hz", 2);
    choix ("tremble_pas", "Tremble durée", durees, 6);
    choix ("tremble_type", "Tremble sorte", { texte ("Chœur"), texte ("Trémolo"), "Phaser" });
    pourcent ("saule_dose", "Saule", 0.0f);
    choix ("saule_pas", "Saule temps", durees, 4);
    pourcent ("saule_retours", "Saule retours", 40.0f);
    pourcent ("saule_couleur", "Saule couleur", 50.0f);
    choix ("saule_type", "Saule sorte", { "Ping-pong", texte ("Stéréo"), "Bande" });
    pourcent ("sequoia_dose", "Séquoia", 0.0f);
    pourcent ("sequoia_taille", "Séquoia taille", 50.0f);
    pourcent ("sequoia_couleur", "Séquoia couleur", 50.0f);
    etendue ("sequoia_recul", "Séquoia recul", 0.0f, 200.0f, 1.0f, 20.0f, "ms");
    pourcent ("pompe_dose", "Pompe", 0.0f);
    logarithme ("pompe_retour", "Pompe retour", 0.125f, 2.0f, 0.5f, "temps", 2);
    choix ("pompe_sur", "Pompe suit", { "Kick", "Chaque temps" });
    choix ("pompe_cible", "Pompe baisse", { "Queues", "Tout" });

    return layout;
}

humus::Reglages PluginProcessor::lireReglages() const noexcept
{
    const auto rang = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };
    const auto pourcent = [] (const std::atomic<float>* p) { return p->load() * 0.01f; };
    humus::Reglages r;
    r.a = { juce::jlimit (0, humus::nombreDeMoteurs - 1, rang (lu.moteurA)), pourcent (lu.formeA), pourcent (lu.epaisseurA),
            pourcent (lu.niveauA), rang (lu.octaveA) - 2, lu.accordA->load(), lu.finA->load() };
    r.b = { juce::jlimit (0, humus::nombreDeMoteurs - 1, rang (lu.moteurB)), pourcent (lu.formeB), pourcent (lu.epaisseurB),
            pourcent (lu.niveauB), rang (lu.octaveB) - 2, lu.accordB->load(), lu.finB->load() };
    r.grave = pourcent (lu.grave);
    r.graveOctaves = rang (lu.graveOctave) + 1;
    r.graveCarre = rang (lu.graveForme) == 1;
    r.bruit = pourcent (lu.bruit);
    r.bruitCouleur = pourcent (lu.bruitCouleur);
    r.f1 = { static_cast<humus::TypeFiltre> (juce::jlimit (0, 3, rang (lu.filtre1))), lu.coupure1->load(), pourcent (lu.resonance1),
             pourcent (lu.balayage1), pourcent (lu.suivi1) };
    r.f2 = { static_cast<humus::TypeFiltre> (juce::jlimit (0, 3, rang (lu.filtre2))), lu.coupure2->load(), pourcent (lu.resonance2),
             pourcent (lu.balayage2), pourcent (lu.suivi2) };
    r.routage = static_cast<humus::Routage> (juce::jlimit (0, 3, rang (lu.routage)));
    r.duree = pourcent (lu.duree);
    r.saturation = pourcent (lu.saturation);
    r.baffle = pourcent (lu.baffle);
    r.niveau = droz::dbToGain (lu.niveauSon->load(), -60.0f);
    r.glisse = lu.glisse->load() * 0.001f;
    r.accent = pourcent (lu.accent);
    r.role = role();
    r.geste = static_cast<humus::Geste> (juce::jlimit (0, 4, rang (lu.geste)));
    r.modeGlisse = rang (lu.modeGlisse) == 0 ? humus::ModeGlisse::liees : humus::ModeGlisse::toujours;
    r.phaseZero = rang (lu.phase) == 0;
    r.energie = pourcent (lu.energie);
    r.souffle = pourcent (lu.souffle);
    r.eclat = pourcent (lu.eclat);
    r.timbre = pourcent (lu.timbre);
    r.epaisseur = pourcent (lu.epaisseur);
    r.mouvement = pourcent (lu.mouvement);
    r.espace = pourcent (lu.espace);
    r.hauteur = lu.hauteur->load();
    for (size_t i = 0; i < r.ondes.size(); ++i)
    {
        const auto& o = lu.ondes[i];
        r.ondes[i] = { static_cast<humus::FormeOnde> (juce::jlimit (0, 4, rang (o.forme))), rang (o.calage) == 0,
                       juce::jlimit (0, humus::nombreDePas - 1, rang (o.pas)), o.hertz->load(), rang (o.depart) == 1 };
    }
    for (size_t i = 0; i < r.liens.size(); ++i)
        r.liens[i] = { rang (lu.liens[i].source), rang (lu.liens[i].cible), pourcent (lu.liens[i].dose) };
    return r;
}

humus::ReglagesFrappes PluginProcessor::lireFrappes (const humus::Reglages& r) const noexcept
{
    const auto bouge = [this] (float v, humus::Cible c) { return juce::jlimit (0.0f, 1.0f, v + moteur.mouvementDe (c)); };
    humus::ReglagesFrappes f;
    for (size_t i = 0; i < f.pieces.size(); ++i)
    {
        const auto& p = lu.pieces[i];
        f.pieces[i] = { p.hauteur->load(), p.longueur->load() * 0.01f, p.couleur->load() * 0.01f, p.niveau->load() };
    }
    f.energie = bouge (r.energie, humus::cEnergie);
    f.souffle = bouge (r.souffle, humus::cSouffle);
    f.eclat = bouge (r.eclat, humus::cEclat);
    f.timbre = bouge (r.timbre, humus::cTimbre);
    f.epaisseur = bouge (r.epaisseur, humus::cEpaisseur);
    f.espace = bouge (r.espace, humus::cEspace);
    f.saturation = bouge (r.saturation, humus::cSaturation);
    f.hauteur = juce::jlimit (-12.0f, 12.0f, r.hauteur + 24.0f * moteur.mouvementDe (humus::cHauteur));
    f.duree = r.duree;
    f.accent = r.accent;
    return f;
}

void PluginProcessor::poserLeKit()
{
    if (const int voulu = juce::roundToInt (lu.kit->load()); voulu != batterie.kit())
        batterie.poserKit (voulu);
}

void PluginProcessor::lireTransport() noexcept
{
    // Tout peut manquer : la tete de lecture, le tempo, la position (docs/METHODE.md, 5.5).
    double bpm = 0.0, noires = 0.0, mesure = 4.0;
    bool lecture = false;
    if (auto* tete = getPlayHead())
        if (const auto info = tete->getPosition())
        {
            bpm = info->getBpm().orFallback (0.0);
            if (const auto signature = info->getTimeSignature(); signature && signature->numerator > 0 && signature->denominator > 0)
                mesure = 4.0 * signature->numerator / signature->denominator;
            if (const auto ppq = info->getPpqPosition())
            {
                noires = *ppq;
                lecture = info->getIsPlaying();
            }
        }
    moteur.transport (bpm, noires, lecture);
    effets.transport (bpm, noires, lecture);
    if (bpm > 0.0)
        tempo = juce::jlimit (20.0, 999.0, bpm);
    positionNoires = noires;
    batterie.transport (bpm);
    fx.transport (bpm, mesure);
    if (lecture && ! enLecture) // un depart de lecture sonne toujours pareil
    {
        batterie.recommencer();
        fx.recommencer();
    }
    enLecture = lecture;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    moteur.preparer (sampleRate);
    const auto reglages = lireReglages();
    moteur.regler (reglages);
    poserLeKit(); // quel que soit le role : un export, ou une automation du role, n'attend pas la minuterie
    batterie.preparer (sampleRate);
    fx.preparer (sampleRate);
    frequence = sampleRate > 0.0 ? sampleRate : 48000.0;
    effets.preparer (frequence);
    curseurBoson = boson.teteActuelle(); // seulement ce qui se joue a partir de maintenant
    depuisCompost = 1.0e9;
    ouvertureDuLive = 0.0f;
    effets.regler (lireCanopee (reglages));
    moteur.laisserLeVolume (true);
    batterie.regler (lireFrappes (reglages), {});
    fx.regler (lireFrappes (reglages), {});
    reposMax = juce::roundToInt (4.0 * sampleRate);
    reposBatterie = reposFx = reposMax;
    enLecture = etaitEnFx = false;
    grille = 0;
    volume.reset (sampleRate, 20.0f);
    volume.snap (droz::dbToGain (lu.volume->load(), -60.0f) * (joueDesFrappes (reglages.role) ? reglages.niveau : 1.0f));
    voile.reset (sampleRate, 5.0f);
    voile.snap (1.0f);
    echantillonsEffaces = 0;
    niveauSortie = 0.0f;
    voixActives = 0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Instrument : pas d'entree audio, sortie mono ou stereo.
    const auto out = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet().isDisabled()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

canopee::Reglages PluginProcessor::lireCanopee (const humus::Reglages& r) const noexcept
{
    const auto part = [] (const std::atomic<float>* p) { return 0.01f * p->load(); };
    const auto rang = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };
    canopee::Reglages e;
    using R = canopee::Role;
    switch (r.role)
    {
        case humus::Role::basse:       e.role = R::basse; break;
        case humus::Role::melodie:     e.role = R::melodie; break;
        case humus::Role::nappe:       e.role = R::nappe; break;
        case humus::Role::accords:     e.role = R::accords; break;
        case humus::Role::arpege:      e.role = R::arpege; break;
        case humus::Role::contrechant: e.role = R::contrechant; break;
        case humus::Role::batterie:    e.role = R::batterie; break;
        case humus::Role::fx:          e.role = R::fx; break;
        case humus::Role::libre:       e.role = R::libre; break;
    }
    e.espace = r.espace;
    e.chene = { part (lu.chene.dose), part (lu.chene.couleur), rang (lu.chene.sorte) };
    e.tremble = { part (lu.tremble.dose), lu.tremble.hertz->load(), rang (lu.tremble.pas), rang (lu.tremble.sorte) };
    e.saule = { part (lu.saule.dose), part (lu.saule.retours), part (lu.saule.couleur), rang (lu.saule.pas), rang (lu.saule.sorte) };
    e.sequoia = { part (lu.sequoia.dose), part (lu.sequoia.taille), part (lu.sequoia.couleur), 0.001f * lu.sequoia.recul->load() };
    e.pompe = { part (lu.pompe.dose), lu.pompe.retour->load(), lu.pompe.sur->load() > 0.5f, lu.pompe.cible->load() > 0.5f };
    return e;
}

/** Les effets avec le mouvement du moment. Tous les 64 echantillons. */
void PluginProcessor::reglerLesEffets (const humus::Reglages& r) noexcept
{
    auto e = lireCanopee (r);
    const auto bouger = [this] (float& v, int cible) { v = juce::jlimit (0.0f, 1.0f, v + moteur.mouvementDe (cible)); };
    bouger (e.espace, humus::cEspace);
    bouger (e.chene.dose, humus::cChene);
    bouger (e.tremble.dose, humus::cTremble);
    bouger (e.saule.dose, humus::cSaule);
    bouger (e.saule.retours, humus::cRetours);
    bouger (e.sequoia.dose, humus::cSequoia);
    e.ouverture = ouvertureDuLive;
    effets.regler (e);
}

/** Le kick du live, et les montees de Cosmogony. Compost passe devant : tant qu'il joue, le reste ne compte pas. */
void PluginProcessor::ecouterBoson (int numSamples) noexcept
{
    namespace bo = droz::boson;
    depuisCompost = juce::jmin (1.0e9, depuisCompost + numSamples / frequence);
    bo::Evenement ev;
    for (int i = 0; i < bo::tailleAnneau && boson.recevoir (curseurBoson, ev); ++i)
    {
        if (ev.type != bo::TypeEvenement::frappe || ev.note != 36 || ev.valeur == 0)
            continue;
        const bool deCompost = ev.source == bo::Source::compost;
        if (deCompost)
            depuisCompost = 0.0;
        else if (depuisCompost < 8.0)
            continue;
        effets.kick (ev.positionNoires);
        sourceDuKick.store (deCompost ? 1 : ev.source == bo::Source::drumSequencer ? 2 : 3, std::memory_order_relaxed);
    }

    // Pendant l'Inflation de Cosmogony, les queues s'ouvrent peu a peu ; elles reviennent a l'impact.
    float vise = 0.0f;
    if (! compostLa && depuisCompost > 8.0 && enLecture && boson.meneurVivant (juce::Time::getMillisecondCounter() + 1) && boson.lire (live)
        && (live.drop == bo::PhaseDrop::montee || live.drop == bo::PhaseDrop::respiration))
    {
        const double reste = live.mesureImpact - positionNoires, longueur = 4.0 * juce::jmax (1, (int) live.monteeMesures);
        if (reste > 0.0)
            vise = juce::jlimit (0.0f, 1.0f, static_cast<float> (1.0 - reste / longueur));
    }
    ouvertureDuLive = vise; // la dose est lissee dans le moteur d'effets
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0)
        return;

    // Un changement de son se fait sortie effacee. Lu avant les reglages : si le son change entre les deux, ce bloc reste
    // efface. Jamais a l'export (le temps du morceau y file plus vite que la minuterie), ni plus de `voileAuPlus`.
    const bool cacher = effacer.load() && ! isNonRealtime() && echantillonsEffaces < juce::roundToInt (voileAuPlus * getSampleRate());
    echantillonsEffaces = effacer.load() ? juce::jmin (echantillonsEffaces, 1 << 24) + buffer.getNumSamples() : 0;
    voile.setTarget (cacher ? 0.0f : 1.0f);

    const auto reglages = lireReglages();
    const bool enBatterie = reglages.role == humus::Role::batterie, enFx = reglages.role == humus::Role::fx, frappes = enBatterie || enFx;
    moteur.regler (reglages);
    lireTransport();
    ecouterBoson (numSamples);
    // Le Niveau du son : le moteur l'applique lui-meme ; pour les frappes, il s'ajoute au volume.
    // Le volume de Compost (CC 7) passe apres les effets, comme le potard : un fondu ne change pas le grain du chene.
    const auto viserLeVolume = [&]
    {
        const float recu = moteur.recu (humus::Message::volume);
        volume.setTarget (droz::dbToGain (lu.volume->load(), -60.0f) * recu * recu * (frappes ? reglages.niveau : 1.0f));
    };
    viserLeVolume();
    const auto reglerLesFrappes = [&]
    {
        using humus::Message;
        const auto f = lireFrappes (reglages);
        // En FX, Compost envoie sa courbe dans les messages d'Eclat, d'Energie ou de Timbre : ils n'en sont plus.
        if (enBatterie)
            batterie.regler (f, { moteur.recu (Message::energie), moteur.recu (Message::souffle), moteur.recu (Message::eclat),
                                  moteur.recu (Message::timbre), 1.0f });
        if (enFx)
            fx.regler (f, { 1.0f, moteur.recu (Message::souffle), 1.0f, 1.0f, 1.0f });
    };
    if (etaitEnFx && ! enFx)
        fx.toutRelacher(); // une montee tenue n'attend pas sa fin de note, qui peut ne plus venir
    etaitEnFx = enFx;
    // Souffle ou volume a zero : le silence vient de nous, pas de la fin du son. Le repos ne compte pas.
    const bool ferme = reglages.souffle * moteur.recu (humus::Message::souffle) <= 0.0f || moteur.recu (humus::Message::volume) <= 0.0f;

    // Le son se calcule par tranches entre deux messages MIDI : chaque note part a l'echantillon pres, quelle que
    // soit la taille du bloc (l'export sonne comme l'ecoute). Sortie mono : la demi-somme des deux canaux.
    float* gauche = buffer.getWritePointer (0);
    float* droite = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    float crete = 0.0f;
    int position = 0;
    const auto rendre = [&] (int fin)
    {
        constexpr int tranche = 64;
        float g[tranche], d[tranche];
        while (position < fin)
        {
            if (frappes && grille == 0)
                reglerLesFrappes(); // le mouvement avance avec le son
            if (grille == 0)
                reglerLesEffets (reglages);
            const int n = juce::jmin (tranche - grille, fin - position);
            grille = (grille + n) % tranche;
            moteur.rendre (g, d, n);
            const auto ajouter = [&] (auto& frappeur, int& repos, bool sonne)
            {
                if (repos >= reposMax)
                    return;
                float g2[tranche], d2[tranche];
                frappeur.rendre (g2, d2, n);
                bool muet = true;
                for (int i = 0; i < n; ++i)
                {
                    muet = muet && juce::exactlyEqual (g2[i], 0.0f) && juce::exactlyEqual (d2[i], 0.0f);
                    // Deux moteurs ne sonnent ensemble que le temps d'un changement de role : la somme reste bornee.
                    g[i] = juce::jlimit (-1.0f, 1.0f, g[i] + g2[i]);
                    d[i] = juce::jlimit (-1.0f, 1.0f, d[i] + d2[i]);
                }
                if (! muet || sonne)
                    repos = 0;
                else if (! ferme)
                    repos += n;
            };
            ajouter (batterie, reposBatterie, false);
            ajouter (fx, reposFx, fx.sonne());
            effets.rendre (g, d, n);
            for (int i = 0; i < n; ++i)
            {
                const float v = volume.next() * voile.next();
                if (droite != nullptr)
                {
                    gauche[position + i] = g[i] * v;
                    droite[position + i] = d[i] * v;
                }
                else
                    gauche[position + i] = 0.5f * (g[i] + d[i]) * v;
                crete = juce::jmax (crete, std::abs (g[i] * v), std::abs (d[i] * v));
            }
            position += n;
        }
    };

    const auto frapper = [&] (int note, float force, bool clic = false)
    {
        moteur.relancerOndes();
        reglerLesFrappes(); // un message arrive juste avant la note compte pour elle
        const int piece = enBatterie ? batterie.noteOn (note, force) : (clic ? fx.essayer (note, force) : fx.noteOn (note, force));
        (enBatterie ? reposBatterie : reposFx) = 0;
        if (piece >= 0)
        {
            frappees[(size_t) piece].fetch_add (1, std::memory_order_relaxed);
            notesJouees.fetch_add (1, std::memory_order_relaxed);
        }
        if (enBatterie && piece == 0 && enLecture && ! clic)
        {
            // Le kick, au nom de Compost s'il est la, pour la pompe des autres Humus (et de qui suit deja les frappes du Drum Sequencer).
            droz::boson::Evenement coup;
            coup.type = droz::boson::TypeEvenement::frappe;
            coup.source = compostLa ? droz::boson::Source::compost : droz::boson::Source::inconnue; // sans Compost, Cosmogony garde la main
            coup.note = 36;
            coup.valeur = static_cast<std::uint8_t> (juce::jlimit (1, 127, juce::roundToInt (127.0f * force)));
            coup.positionNoires = positionNoires + position * tempo / (60.0 * frequence);
            boson.envoyer (coup);
        }
    };
    if (const int piece = essai.exchange (-1); frappes && juce::isPositiveAndBelow (piece, humus::nombreDePieces))
        frapper (enBatterie ? notesBatterie[piece] : notesFx[piece], 0.8f, true);

    for (const auto meta : midi)
    {
        rendre (juce::jlimit (position, numSamples, meta.samplePosition));
        if (meta.numBytes > 3)
            continue; // SysEx : rien pour nous, et le lire en juce::MidiMessage allouerait
        const auto message = meta.getMessage();
        if (message.isNoteOn() && frappes)
            frapper (message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isNoteOn())
        {
            moteur.noteOn (message.getNoteNumber(), message.getFloatVelocity());
            notesJouees.fetch_add (1, std::memory_order_relaxed);
        }
        else if (message.isNoteOff())
        {
            moteur.noteOff (message.getNoteNumber());
            fx.noteOff (message.getNoteNumber());
        }
        else if (message.isController() && message.getControllerNumber() == humus::controleurDuPreset)
        {
            // La minuterie s'en occupe, sur le fil de l'interface. Un numero inconnu ne chasse pas un numero qui attend.
            if (const int code = message.getControllerValue(); humus::presetDuCode (code) > 0)
            {
                codeRecu.store (code);
                compostLa = true;
            }
        }
        else if (const int numero = message.isController() ? message.getControllerNumber() : -1; enFx && (numero == 74 || numero == 1 || numero == 71))
            fx.courbe (static_cast<float> (message.getControllerValue()) / 127.0f); // la montee de Compost, pas une macro
        else if (message.isController())
        {
            moteur.controleur (numero, message.getControllerValue()); // macros, RPN, CC 120, 121, 123
            viserLeVolume();
            if (numero == 120)
            {
                batterie.toutCouper();
                fx.toutEteindre();
            }
            if (numero == 123)
                fx.toutRelacher();
        }
        else if (message.isChannelPressure())
            moteur.pression (static_cast<float> (message.getChannelPressureValue()) / 127.0f);
        else if (message.isPitchWheel())
            moteur.hauteurMolette (static_cast<float> (message.getPitchWheelValue() - 8192) / 8192.0f);
    }
    rendre (numSamples);

    for (int ch = 2; ch < numChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    niveauSortie.store (crete, std::memory_order_relaxed);
    ouverturePompe.store (effets.ouverturePompe(), std::memory_order_relaxed);
    if (ecoutes.load (std::memory_order_relaxed) > 0 && numChannels > 0)
    {
        const auto* sortieG = buffer.getReadPointer (0);
        const auto* sortieD = buffer.getReadPointer (numChannels > 1 ? 1 : 0);
        auto tete = teteEcoute.load (std::memory_order_relaxed);
        for (int i = juce::jmax (0, numSamples - tailleEcoute); i < numSamples; ++i, ++tete)
        {
            ecoute[0][tete % (std::uint32_t) tailleEcoute].store (sortieG[i], std::memory_order_relaxed);
            ecoute[1][tete % (std::uint32_t) tailleEcoute].store (sortieD[i], std::memory_order_relaxed);
        }
        teteEcoute.store (tete, std::memory_order_release);
    }
    voixActives.store (moteur.voixActives() + (reposBatterie < reposMax ? 1 : 0) + (reposFx < reposMax ? 1 : 0), std::memory_order_relaxed);
    for (int i = 0; i < humus::nombreDeSources; ++i)
        sources[(size_t) i].store (moteur.valeurSource (i), std::memory_order_relaxed);
    for (int i = 0; i < humus::nombreDeCibles; ++i)
        mouvements[(size_t) i].store (moteur.mouvementDe (i), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    const int rang = rangSon.load();
    state.setProperty ("son", rang >= 0 ? juce::String (humus::sonsDUsine()[(size_t) rang].id) : juce::String(), nullptr);
    state.setProperty ("kit_nom", humus::Batterie::identifiantDuKit (juce::roundToInt (lu.kit->load())), nullptr);
    // Enregistre pendant qu'un son attend d'etre pose : le numero n'est pas encore honore, Compost le redonnera.
    state.setProperty ("jeu_recu", sonDemande.load() == aucuneDemande ? dernierCode.load() : 0, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // Etats de la 0.1.0 (version 1, le volume seul) et de la 0.2.0 (version 2, la voix) : rien a convertir, les
    // reglages absents gardent leur valeur par defaut, choisie pour ne pas changer le son. La fenetre de la 0.1.0
    // etait plus petite que le minimum actuel.
    // Jusqu'a la 0.3.1 la fenetre etait plus petite et d'autres proportions : sa taille gardee ne vaut plus, la
    // fenetre reprend sa taille de premiere ouverture (0 = a choisir par l'editeur).
    // Zero : la fenetre n'avait jamais ete ouverte quand l'etat a ete ecrit.
    const int version = static_cast<int> (state.getProperty ("version_etat", 1));
    const bool tailleValable = version >= 9
                               && static_cast<int> (state.getProperty ("largeur", 0)) > 0
                               && static_cast<int> (state.getProperty ("hauteur", 0)) > 0;
    editorWidth = tailleValable ? juce::jlimit (1140, 3040, static_cast<int> (state.getProperty ("largeur"))) : 0;
    editorHeight = tailleValable ? juce::jlimit (660, 1760, static_cast<int> (state.getProperty ("hauteur"))) : 0;
    // Un etat plus ancien ne porte pas les reglages ajoutes depuis : `replaceState` leur laisserait leur valeur
    // du moment. Ils reprennent leur valeur par defaut, choisie pour ne pas changer le son.
    juce::StringArray presents;
    for (const auto& enfant : state)
        presents.add (enfant.getProperty ("id").toString());
    apvts.replaceState (state);
    for (auto* parametre : getParameters())
        if (auto* avecId = dynamic_cast<juce::RangedAudioParameter*> (parametre))
            if (! presents.contains (avecId->getParameterID()))
                avecId->setValueNotifyingHost (avecId->getDefaultValue());
    if (version < 5)
        convertirMouvement (presents.contains ("m_mouvement"));
    // Un son inconnu (projet d'une version plus recente) : les reglages sont la, seul le nom manque.
    rangSon = humus::rangDuSon (state.getProperty ("son", "").toString().toRawUTF8());
    dernierCode = static_cast<int> (state.getProperty ("jeu_recu", 0));
    codeRecu = 0;
    sonDemande = aucuneDemande;
    effacer = false;
    oublierAvant = true; // « Avant » ne remonte pas a un autre projet ; la minuterie vide la liste, sur son fil
    if (version < 6)
        poser ("cadenas", 1.0f);
    if (const auto kit = state.getProperty ("kit_nom", "").toString(); kit.isNotEmpty())
        poser ("kit", (float) juce::jmax (0, humus::Batterie::rangDuKit (kit.toRawUTF8()))); // disparu : le premier
    poserLeKit();
}

//==============================================================================
PluginProcessor::Valeurs PluginProcessor::valeursDe (const humus::SonUsine& son) const
{
    const auto& r = son.reglages;
    const bool frappes = joueDesFrappes (son.role);
    // L'inverse de `lireReglages`, sans ce qui appartient au morceau : Role, Volume, cadenas, et les macros qu'on joue
    // ou que Compost pilote (Energie, Souffle, Eclat, Timbre, Epaisseur).
    Valeurs v;
    const auto mettre = [this, &v] (const juce::String& id, float valeur) {
        if (auto* p = apvts.getParameter (id))
            v.emplace_back (p, p->getNormalisableRange().snapToLegalValue (valeur));
    };
    const auto rang = [] (auto choix) { return static_cast<float> (static_cast<int> (choix)); };
    const auto couche = [&] (const juce::String& id, const humus::ReglagesCouche& c) {
        mettre (id + "moteur", (float) c.moteur);
        mettre (id + "forme", 100.0f * c.forme);
        mettre (id + "epaisseur", 100.0f * c.epaisseur);
        mettre (id + "niveau", 100.0f * c.niveau);
        mettre (id + "octave", (float) (c.octave + 2));
        mettre (id + "accord", c.accord);
        mettre (id + "fin", c.fin);
    };
    const auto filtre = [&] (const juce::String& id, const humus::ReglagesFiltre& f) {
        mettre (id + "type", rang (f.type));
        mettre (id + "coupure", f.coupure);
        mettre (id + "resonance", 100.0f * f.resonance);
        mettre (id + "env", 100.0f * f.balayage);
        mettre (id + "suivi", 100.0f * f.suivi);
    };
    // Batterie et FX : les reglages des voix ne servent pas, ils restent comme ils sont.
    if (! frappes)
    {
        couche ("a_", r.a);
        couche ("b_", r.b);
        mettre ("grave", 100.0f * r.grave);
        mettre ("grave_octave", (float) (r.graveOctaves - 1));
        mettre ("grave_forme", r.graveCarre ? 1.0f : 0.0f);
        mettre ("bruit", 100.0f * r.bruit);
        mettre ("bruit_couleur", 100.0f * r.bruitCouleur);
        filtre ("f1_", r.f1);
        filtre ("f2_", r.f2);
        mettre ("routage", rang (r.routage));
        mettre ("baffle", 100.0f * r.baffle);
        mettre ("glisse", 1000.0f * r.glisse);
        mettre ("geste", rang (r.geste));
        mettre ("glisse_mode", rang (r.modeGlisse));
        mettre ("a_phase", r.phaseZero ? 0.0f : 1.0f);
    }
    mettre ("duree", 100.0f * r.duree);
    mettre ("saturation", 100.0f * r.saturation);
    mettre ("niveau_son", juce::Decibels::gainToDecibels (r.niveau, -24.0f));
    mettre ("accent", 100.0f * r.accent);
    mettre ("m_mouvement", 100.0f * r.mouvement);
    mettre ("m_espace", 100.0f * r.espace);
    mettre ("hauteur", r.hauteur);
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        const auto& o = r.ondes[(size_t) i];
        mettre (id + "forme", rang (o.forme));
        mettre (id + "calage", o.auTempo ? 0.0f : 1.0f);
        mettre (id + "pas", (float) o.pas);
        mettre (id + "hz", o.hertz);
        mettre (id + "depart", o.aLaNote ? 1.0f : 0.0f);
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        const auto& l = r.liens[(size_t) i];
        mettre (id + "source", (float) l.source);
        mettre (id + "cible", (float) l.cible);
        mettre (id + "dose", 100.0f * l.dose);
    }
    if (frappes)
        for (int i = 0; i < humus::nombreDePieces; ++i)
        {
            const auto id = "p" + juce::String (i + 1) + "_";
            const auto& p = son.pieces[(size_t) i];
            mettre (id + "hauteur", p.hauteur);
            mettre (id + "longueur", 100.0f * p.longueur);
            mettre (id + "couleur", 100.0f * p.couleur);
            mettre (id + "niveau", p.niveau);
        }
    const auto e = humus::effetsDuSon (son);
    mettre ("chene_dose", 100.0f * e.chene.dose);
    mettre ("chene_couleur", 100.0f * e.chene.couleur);
    mettre ("chene_type", (float) e.chene.sorte);
    mettre ("tremble_dose", 100.0f * e.tremble.dose);
    mettre ("tremble_vitesse", e.tremble.hertz);
    mettre ("tremble_pas", (float) e.tremble.pas);
    mettre ("tremble_type", (float) e.tremble.sorte);
    mettre ("saule_dose", 100.0f * e.saule.dose);
    mettre ("saule_pas", (float) e.saule.pas);
    mettre ("saule_retours", 100.0f * e.saule.retours);
    mettre ("saule_couleur", 100.0f * e.saule.couleur);
    mettre ("saule_type", (float) e.saule.sorte);
    mettre ("sequoia_dose", 100.0f * e.sequoia.dose);
    mettre ("sequoia_taille", 100.0f * e.sequoia.taille);
    mettre ("sequoia_couleur", 100.0f * e.sequoia.couleur);
    mettre ("sequoia_recul", 1000.0f * e.sequoia.recul);
    mettre ("pompe_dose", 100.0f * e.pompe.dose);
    mettre ("pompe_retour", e.pompe.retour);
    mettre ("pompe_sur", e.pompe.chaqueTemps ? 1.0f : 0.0f);
    mettre ("pompe_cible", e.pompe.tout ? 1.0f : 0.0f);
    if (son.kit != nullptr)
        mettre ("kit", (float) juce::jmax (0, humus::Batterie::rangDuKit (son.kit)));
    return v;
}

PluginProcessor::Valeurs PluginProcessor::valeursDuMoment() const
{
    // Pour la liste des parametres : ceux d'un son des voix, puis ceux que la Batterie y ajoute.
    auto v = valeursDe ({});
    humus::SonUsine batterieDeDepart;
    batterieDeDepart.role = humus::Role::batterie;
    batterieDeDepart.kit = "";
    for (const auto& autre : valeursDe (batterieDeDepart))
        if (std::none_of (v.begin(), v.end(), [&autre] (const auto& deja) { return deja.first == autre.first; }))
            v.push_back (autre);
    for (auto& [parametre, valeur] : v)
        valeur = parametre->convertFrom0to1 (parametre->getValue());
    return v;
}

bool PluginProcessor::pareil (const Valeurs& v)
{
    for (const auto& [parametre, valeur] : v)
        if (std::abs (parametre->getValue() - parametre->convertTo0to1 (valeur)) > 4.0e-4f) // moins d'un cran de potard
            return false;
    return true;
}

void PluginProcessor::appliquer (const Valeurs& v)
{
    // Seulement ce qui change : l'hote ne voit pas bouger le reste.
    for (const auto& [parametre, valeur] : v)
        if (const float cible = parametre->convertTo0to1 (valeur); ! juce::approximatelyEqual (cible, parametre->getValue()))
        {
            parametre->beginChangeGesture();
            parametre->setValueNotifyingHost (cible);
            parametre->endChangeGesture();
        }
}

bool PluginProcessor::sonModifie() const
{
    const int rang = rangSon.load();
    return rang >= 0 && ! pareil (valeursDe (humus::sonsDUsine()[(size_t) rang]));
}

void PluginProcessor::poserSon (int rang)
{
    const auto& sons = humus::sonsDUsine();
    if (! juce::isPositiveAndBelow (rang, (int) sons.size()))
        return;
    avant = valeursDuMoment();
    rangAvant = rangSon.load();
    rangSon = rang;
    appliquer (valeursDe (sons[(size_t) rang]));
}

void PluginProcessor::demanderSon (int rang)
{
    if (! juce::isPositiveAndBelow (rang, (int) humus::sonsDUsine().size()))
        return;
    demander (rang);
}

void PluginProcessor::demander (int quoi)
{
    if (sonDemande.exchange (quoi) == aucuneDemande)
        ticsAvantDePoser = ticsDuVoile;
    effacer = true;
}

void PluginProcessor::demanderRetour()
{
    if (sonDemande.load() != aucuneDemande)
        annulerDemande(); // le son demande n'est pas encore pose : le son d'avant, c'est celui qui est la
    else if (peutRevenir())
        demander (demandeDeRetour);
}

void PluginProcessor::annulerDemande()
{
    sonDemande = aucuneDemande;
    effacer = false;
}

int PluginProcessor::sonVoulu() const noexcept
{
    const int demande = sonDemande.load();
    return demande >= 0 ? demande : (demande == demandeDeRetour ? rangAvant : rangSon.load());
}

void PluginProcessor::revenir()
{
    if (avant.empty())
        return;
    const auto voulu = std::exchange (avant, valeursDuMoment());
    rangAvant = rangSon.exchange (rangAvant);
    appliquer (voulu);
}

void PluginProcessor::roleChoisi()
{
    if (cadenasFerme())
        return;
    const int rang = sonVoulu();
    if (rang >= 0)
    {
        const auto& son = humus::sonsDUsine()[(size_t) rang];
        if (son.role != role() && (sonDemande.load() >= 0 || ! sonModifie()))
            demanderSon (humus::rangDuSon (son.preset, role()));
        return;
    }
    // Aucun son pose : seul un Humus tout neuf, que personne n'a encore regle, recoit le son de son role.
    for (const auto& [parametre, valeur] : valeursDe ({}))
        if (std::abs (parametre->getValue() - parametre->getDefaultValue()) > 4.0e-4f)
            return;
    // Son preset : celui que Compost a deja annonce, sinon celui de depart.
    const int annonceParCompost = humus::presetDuCode (dernierCode.load());
    demanderSon (humus::rangDuSon (annonceParCompost > 0 ? annonceParCompost : humus::presetDeDepart, role()));
}

void PluginProcessor::suivreCompost (int code)
{
    // Le meme numero revient a chaque depart de lecture : seul un nouveau change le son.
    const int numero = humus::presetDuCode (code);
    if (numero == 0 || humus::memeChoix (dernierCode.exchange (code), code))
        return;
    const int rang = humus::rangDuSon (numero, role());
    if (rang < 0 || rang == sonVoulu())
        return; // role Libre, ou ce son est deja la : ses retouches restent
    if (rang == rangSon.load() && ! cadenasFerme())
        return annulerDemande(); // aller-retour rapide : l'autre son n'a pas eu le temps d'arriver
    const auto nomDuPreset = texte (humus::preset (numero).nom);
    if (cadenasFerme())
        annonce = "Compost passe en " + nomDuPreset + texte (". Le cadenas est fermé : ton son reste.");
    else
    {
        demanderSon (rang);
        annonce = "Compost passe en " + nomDuPreset + " : " + texte (humus::sonsDUsine()[(size_t) rang].nom) + texte (". « Avant » rend le son précédent.");
    }
    ++numeroAnnonce;
}

void PluginProcessor::timerCallback()
{
    poserLeKit();
    if (oublierAvant.exchange (false))
    {
        avant.clear();
        rangAvant = -1;
    }
    if (const int code = codeRecu.exchange (0); code > 0)
        suivreCompost (code);
    if (sonDemande.load() != aucuneDemande && --ticsAvantDePoser <= 0)
    {
        if (const int quoi = sonDemande.load(); quoi == demandeDeRetour)
            revenir();
        else
            poserSon (quoi);
        poserLeKit(); // avant que la sortie revienne
        sonDemande = aucuneDemande; // apres la pose : un etat enregistre entre les deux sait que le son attend encore
        effacer = false;
    }
}

void PluginProcessor::poser (const juce::String& id, float valeur)
{
    if (auto* parametre = apvts.getParameter (id))
        parametre->setValueNotifyingHost (parametre->convertTo0to1 (valeur));
}

/** Avant la 0.4.0, Mouvement faisait onduler la Forme, les filtres et la hauteur a des vitesses fixes. Un projet qui
    s'en servait garde son son : trois Ondes libres, quatre liens. Sinon, pas de lien et Mouvement a 100 %. */
void PluginProcessor::convertirMouvement (bool present)
{
    if (! present || lu.mouvement->load() <= 0.0f)
    {
        poser ("m_mouvement", 100.0f);
        return;
    }
    const auto ondes = humus::ondesDOrigine();
    const auto liens = humus::liensDOrigine();
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        poser (id + "calage", 1.0f);
        poser (id + "hz", ondes[(size_t) i].hertz);
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        poser (id + "source", (float) liens[(size_t) i].source);
        poser (id + "cible", (float) liens[(size_t) i].cible);
        poser (id + "dose", 100.0f * liens[(size_t) i].dose);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
