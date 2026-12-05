#include "PluginProcessor.h"
#include "Savoir.h"
#include "PluginEditor.h"

#include <cctype>
#include <cmath>
#include <cstring>

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 2 (palier 2, etape 2) : role ramene a Basse, Accords ; un ancien Arpege ou Melodie devient Accords.
// 3 (palier 2, etape 4) : cases saisies du cycle (enfant CASES) et emplacements de presets (enfant EMPLACEMENTS).
//   Un etat 2 n'en a pas : cases libres, emplacements vides (le courant prend les reglages de l'etat).
// 4 (0.0.7, strumming) : "rythme" devient muet, remplace par "duree_accord" et "motif" (aussi dans les emplacements).
//   Un etat 3 : "Un par mesure" donne 1 mesure, "Deux par mesure" 1/2 mesure (ce qu'il jouait), motif plaque.
// 5 (0.0.10, rang) : "surprise" devient muet, remplace par "rang" ; la progression choisie est enregistree par ses
//   accords (enfant CHOIX, et attributs "x0" a "x7" de chaque emplacement). Un etat 4 : le chef recalcule une fois la
//   progression a l'ancienne (surprise et graine) et l'enregistre : le morceau sonne pareil (Choix::heritage).
// 6 (0.0.11, styles) : "style" devient muet, remplace par les poids "poids_..." (aussi dans les emplacements) et le
//   filtre de la liste ("filtre_style"). Un etat 5 : la famille choisie devient une ponderation
//   (compost_plugin::poidsDuStyleAncien) ; la progression choisie est gardee (ses accords), le morceau sonne pareil.
//   0.0.12 (familles de fonctions) ajoute "filtre_famille" (identifiant de regle, facultatif : absent = toutes), sans
//   changer de version : un etat 6 d'avant se relit tel quel.
//   Etape K2 (styles de Chordonomicon) ajoute cinq poids ("poids_electro" a "poids_punk", rangs 18 a 22 des
//   emplacements), sans changer de version : absents d'un etat d'avant, ils reprennent leur defaut (0 %), dans les
//   parametres comme dans les emplacements ; le melange, donc le morceau, ne change pas.
// 7 (etape N, palier 3) : le role se choisit par "partie" (Basse, Accords, Arpege, Melodie) ; "role" (Basse, Accords)
//   reste lu comme alias (ancien device Max, automations d'un Set 0.1.0). Un etat 6 : "partie" prend la valeur de
//   "role" ; les reglages des roles (basse_jeu...) prennent leur defaut, la basse "Suivre le motif" (celle du 0.1).
//   Etape W (0.1.11) ajoute "redemarrage", les cinq "muet_...", l'attribut "portees" et les reglages de la batterie
//   dans les emplacements, sans changer de version : un etat d'avant n'a pas "redemarrage" et prend Mesure (ce qu'il
//   jouait ; une instance neuve part en Instantane) ; rien de muet, toutes les portees posees ; un emplacement sans les
//   reglages de la batterie prend ceux de l'etat (ils etaient communs aux emplacements).
//   Etape WB (0.1.12) ajoute "communes_basse" (les notes communes de la basse, Rejouees pour une instance neuve), sans
//   changer de version : un etat d'avant ne l'a pas et prend la valeur de son "communes", qui valait pour la basse
//   aussi. Les nouveaux defauts (arpege 1/4 et gate 10 %, melodie sans ornement et ambitus au plus bas) ne valent que
//   pour une instance neuve : un etat 0.1.3 et plus porte ses valeurs.
// 8 (etape Y de la chaine 5) : duree et motif par case ("d0" a "d7", "m0" a "m7" dans CASES et dans chaque
//   emplacement) ; "duree_accord" gagne "4 mesures" (en fin de liste, defaut des instances neuves) ; "accords_gate"
//   (gate des accords) declare apres tous les autres et range dans les emplacements. Un etat 7 n'a ni champs par case
//   (tout "comme la progression" et "comme le role") ni gate (100 %, les frappes telles quelles) : il sonne pareil.
//   Etape YB (0.1.16) ajoute, sans changer de version : dix jeux de basse au bout de "basse_jeu" (les valeurs d'avant ne
//   changent pas) ; "batterie_vitesse" (/4 a x4) declare apres tous les autres, range dans les emplacements et suivi par
//   les pupitres. Absent d'un etat d'avant : x1, le patron lu comme avant.
// 9 (etape ZM de la chaine 5) : "melodie_densite" gagne Rondes en tete (Rondes, Blanches, Noires, Croches : du plus
//   lent au plus rapide) ; un etat 8 et moins est converti (+1, dans l'etat et chaque emplacement : Croches reste
//   Croches). Cinq reglages declares apres tous les autres, ranges dans les emplacements et suivis par les pupitres :
//   "melodie_forme" (Egale), "melodie_passage" et "melodie_silences" (0 %), "melodie_liees" (Liees pour une instance
//   neuve), "melodie_glide" (eteint). Un etat d'avant prend leur defaut (lecture tolerante).
// 10 (etape AA de la chaine 6, audit du 05/12) : "duree_accord" reordonne du plus court au plus long (1/2 mesure,
//   1 mesure, 2 mesures, 4 mesures) pour ses crans ; un etat 9 et moins est converti (2 mesures et 1/2 mesure
//   echangees, dans l'etat et chaque emplacement : la meme duree). Defaut neuf inchange (4 mesures, rang 3).
constexpr int stateVersion = 10;
constexpr double tolerancePpq = 1.0e-3;
constexpr double epsilonNoires = 1.0e-9;
[[maybe_unused]] constexpr int dureeUneMesure = 1;
constexpr int dureeDemiMesure = 0, dureeDeuxMesures = 2, dureeQuatreMesures = 3; // valeurs du reglage "duree_accord" (etat 10)
// Avant l'etat 10 : 2 mesures, 1 mesure, 1/2 mesure, 4 mesures. Echange 0 <-> 2 pour convertir.
float dureeVersEtat10 (float ancienne) noexcept
{
    if (! std::isfinite (ancienne))
        return ancienne;
    const int v = juce::roundToInt (ancienne);
    return static_cast<float> (v == 0 ? 2 : (v == 2 ? 0 : v));
}

int choix (const std::atomic<float>* p, int max) noexcept
{
    return juce::jlimit (0, max, juce::roundToInt (p->load()));
}
} // namespace

Partage& partage() noexcept
{
    static Partage commun;
    return commun;
}

juce::StringArray PluginProcessor::nomsDesRoles()
{
    return { "Basse", "Accords" };
}

juce::StringArray PluginProcessor::nomsDesParties()
{
    return { "Basse", "Accords", juce::String::fromUTF8 ("Arpège"), juce::String::fromUTF8 ("Mélodie") };
}

juce::StringArray PluginProcessor::nomsDesRolesPiste()
{
    auto noms = nomsDesParties();
    noms.add ("Batterie");
    return noms;
}

int PluginProcessor::roleDeLaPiste() const noexcept
{
    return choix (pBatterie, 1) == 1 ? compost_plugin::partieBatterie : choix (pPartie, compost_plugin::nbParties - 1);
}

int PluginProcessor::roleAfficheVu() const noexcept
{
    const int vu = roleAffiche.load();
    if (choix (pMode, 1) == 0 && vu >= 0 && vu < compost_plugin::nbRoles && (porteesVues() & (1 << vu)) != 0)
        return vu;
    return roleDeLaPiste();
}

void PluginProcessor::choisirRole (int role)
{
    role = juce::jlimit (0, compost_plugin::nbRoles - 1, role);
    roleAffiche = -1; // etape AA : la portee affichee suit le role qu'on vient de choisir
    const auto poser = [this] (const char* id, float valeur)
    {
        if (auto* param = apvts.getParameter (id); param != nullptr && std::abs (param->convertFrom0to1 (param->getValue()) - valeur) > 0.5f)
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (valeur));
            param->endChangeGesture();
        }
    };
    if (role == compost_plugin::partieBatterie)
    {
        poser ("batterie", 1.0f);
        return;
    }
    poser ("partie", static_cast<float> (role)); // synchroniserPartie suit ("role" pour Basse et Accords)
    poser ("batterie", 0.0f);
}

juce::StringArray PluginProcessor::nomsDesModes()
{
    juce::StringArray noms;
    const auto& base = compost_plugin::baseEmbarquee();
    for (int i = 0; i < compost_plugin::nbModes; ++i)
    {
        const auto* m = base.mode (compost_plugin::modesDuPlugin[i]);
        noms.add (juce::String::fromUTF8 (m != nullptr ? m->nom.c_str() : compost_plugin::modesDuPlugin[i]));
    }
    return noms;
}

juce::StringArray PluginProcessor::nomsDesMotifs()
{
    // Noms courts (le titre complet de la base sert d'aide) : d'abord le texte avant les deux-points.
    juce::StringArray noms;
    const auto& base = compost_plugin::baseEmbarquee();
    for (int i = 0; i < compost_plugin::nbMotifs; ++i)
    {
        const auto* r = base.trouver (compost_plugin::motifsDuPlugin[i]);
        auto nom = juce::String::fromUTF8 (r != nullptr ? r->titre.c_str() : compost_plugin::motifsDuPlugin[i]);
        nom = nom.upToFirstOccurrenceOf (":", false, false).upToFirstOccurrenceOf ("(", false, false).trim();
        noms.add (nom);
    }
    return noms;
}

juce::StringArray PluginProcessor::nomsDesNotes()
{
    return { "Do", "Do#", juce::String::fromUTF8 ("Ré"), juce::String::fromUTF8 ("Ré#"), "Mi", "Fa",
             "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout()),
      baseValide (compost_plugin::baseEmbarquee().valide()),
      identifiant (compost_plugin::Diffusion::nouvelIdentifiant())
{
    pMode = apvts.getRawParameterValue ("mode");
    pRole = apvts.getRawParameterValue ("role");
    pTonique = apvts.getRawParameterValue ("tonique");
    pSortie = apvts.getRawParameterValue ("sortie");
    pTemoin = apvts.getRawParameterValue ("temoin");
    pGamme = apvts.getRawParameterValue ("gamme");
    pStyle = apvts.getRawParameterValue ("style");
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        pPoids[static_cast<size_t> (k)] = apvts.getRawParameterValue (compost_plugin::idsPoids[k]);
    pSurprise = apvts.getRawParameterValue ("surprise");
    pRang = apvts.getRawParameterValue ("rang");
    pGraine = apvts.getRawParameterValue ("graine");
    pAccords = apvts.getRawParameterValue ("accords");
    pSons = apvts.getRawParameterValue ("sons");
    pRythme = apvts.getRawParameterValue ("rythme");
    pDuree = apvts.getRawParameterValue ("duree_accord");
    pGateAccords = apvts.getRawParameterValue ("accords_gate");
    pMotif = apvts.getRawParameterValue ("motif");
    pTexture = apvts.getRawParameterValue ("texture");
    pEmplacement = apvts.getRawParameterValue ("emplacement");
    pCommunes = apvts.getRawParameterValue ("communes");
    pCommunesBasse = apvts.getRawParameterValue ("communes_basse");
    pChiffrage = apvts.getRawParameterValue ("chiffrage");
    pPort = apvts.getRawParameterValue ("port_virtuel");
    pPartie = apvts.getRawParameterValue ("partie");
    pBasseJeu = apvts.getRawParameterValue ("basse_jeu");
    pBasseApproche = apvts.getRawParameterValue ("basse_approche");
    pArpegeOrdre = apvts.getRawParameterValue ("arpege_ordre");
    pArpegeVitesse = apvts.getRawParameterValue ("arpege_vitesse");
    pArpegeOctaves = apvts.getRawParameterValue ("arpege_octaves");
    pArpegeGate = apvts.getRawParameterValue ("arpege_gate");
    pArpegeRedemarrage = apvts.getRawParameterValue ("arpege_redemarrage");
    pMelodieDensite = apvts.getRawParameterValue ("melodie_densite");
    pMelodieAmbitus = apvts.getRawParameterValue ("melodie_ambitus");
    pMelodiePhrase = apvts.getRawParameterValue ("melodie_phrase");
    pMelodieOrnements = apvts.getRawParameterValue ("melodie_ornements");
    pMelodieForme = apvts.getRawParameterValue ("melodie_forme");       // etape ZM
    pMelodiePassage = apvts.getRawParameterValue ("melodie_passage");
    pMelodieSilences = apvts.getRawParameterValue ("melodie_silences");
    pMelodieLiees = apvts.getRawParameterValue ("melodie_liees");
    pMelodieGlide = apvts.getRawParameterValue ("melodie_glide");
    pBatterie = apvts.getRawParameterValue ("batterie");
    pBatteriePatron = apvts.getRawParameterValue ("batterie_patron");
    pBatterieBasseKick = apvts.getRawParameterValue ("batterie_basse_kick");
    pBatterieRemplissage = apvts.getRawParameterValue ("batterie_remplissage");
    pBatterieVitesse = apvts.getRawParameterValue ("batterie_vitesse");
    pRedemarrage = apvts.getRawParameterValue ("redemarrage");
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        pMuets[static_cast<size_t> (r)] = apvts.getRawParameterValue (idsMuets[r]);
    pForme = apvts.getRawParameterValue ("forme");
    pEnchainer = apvts.getRawParameterValue ("enchainer");
    roleVu = choix (pRole, 1);
    partieVue = choix (pPartie, compost_plugin::nbParties - 1);
    batterieVue = choix (pBatterie, 1);
    roleAudio = roleVu.load();
    partieAudio = roleEffectif = partieVue.load();
    batterieAudio = choix (pBatterie, 1);
    batterieEffective = batterieAudio == 1;
    partage().instances.fetch_add (1);
    compositeur = std::make_unique<compost_plugin::Chef> (
        compost_plugin::baseEmbarquee(),
        [this] (compost_plugin::Reglages& r) { return reglagesDuChef (r); },
        &partage().diffusion,
        [this] { return partage().meneur.load() == identifiant; },
        identifiant,
        [this] (const compost_plugin::Choix& vu, const compost_plugin::Choix& nouveau) { return retenirChoix (vu, nouveau); });
    macros = std::make_unique<compost_plugin::Macros> (*this);
    startTimerHz (20);
}

PluginProcessor::~PluginProcessor()
{
    stopTimer();
    macros.reset(); // retire ses rappels des parametres
    compositeur.reset(); // arrete le fil du chef avant que les parametres disparaissent
    declarerChef (false);
    partage().instances.fetch_sub (1);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Identifiants et numeros de version : figes a la premiere sortie (0.0.1). Les libelles peuvent changer.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 }, "Mode", juce::StringArray { "Chef", "Pupitre" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "role", 1 }, juce::String::fromUTF8 ("Rôle (ancien, alias)"), nomsDesRoles(), 1,
        juce::AudioParameterChoiceAttributes().withAutomatable (false))); // etape AA : plus automatisable (identifiant garde)
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tonique", 1 }, "Tonique", nomsDesNotes(), 9));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sortie", 1 }, "Sortie",
        juce::StringArray { juce::String::fromUTF8 ("Son rôle"), juce::String::fromUTF8 ("Tous les rôles") }, 0)); // etape AA (question 9)
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "temoin", 1 },
        juce::String::fromUTF8 ("Écoute"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        30.0f, // etape AA (question 8 du 05/12, SUPPOSE a) : 30 %, le clic sur une note s'entend sans synthe
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Palier 2, etape 2 : les reglages du chef (paliers/PALIER-2.md, "Reglages"). Identifiants figes des leur sortie.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "gamme", 1 }, "Gamme", nomsDesModes(), 5)); // eolien
    // Muet depuis 0.0.11 (remplace par les poids des styles) : declare pour garder son identifiant et convertir les etats
    // d'avant.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "style", 1 }, "Style (ancien, muet)",
        juce::StringArray { "Classique", "Rock/Pop/Folk", "Jazz/Funk/Hip-hop", "Electro", "Perso" }, 1,
        juce::AudioParameterChoiceAttributes().withAutomatable (false))); // etape AA
    // Muet depuis 0.0.10 (remplace par "rang") : declare pour garder son identifiant et recalculer les etats d'avant.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "surprise", 1 }, "Surprise (ancien, muet)", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f,
        juce::AudioParameterFloatAttributes().withAutomatable (false))); // etape AA
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "graine", 1 }, "Graine", 0, 9999, 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "accords", 1 }, "Accords", 2, 8, 4));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sons", 1 }, "Sons", juce::StringArray { "Triades", "Quatre sons" }, 0));
    // Muet depuis 0.0.7 (remplace par "duree_accord" et "motif") : declare pour garder son identifiant, ses automations
    // et la lecture des anciens etats.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rythme", 1 }, "Rythme (ancien, muet)",
        juce::StringArray { "Un par mesure", "Deux par mesure" }, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable (false))); // etape AA
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "texture", 1 }, "Conduite des voix",
        juce::StringArray { "Classique", "En bloc" }, 0)); // etape R (retour 13) : ex-"Texture, Voix independantes / en fusion"

    // Palier 2, etape 4 : preset choisi depuis l'hote (plan : plutot que la liste de programmes VST3).
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "emplacement", 1 }, "Emplacement", 1, nbEmplacements, 1));

    // 0.0.3 (retours d'ecoute de Fx, 2026-12-02) : propres a l'instance, pas ranges dans les emplacements.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "chiffrage", 1 }, "Chiffrage", juce::StringArray { "Classique", "Moderne" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "communes", 1 }, juce::String::fromUTF8 ("Accords : notes communes"),
        juce::StringArray { "Tenues", juce::String::fromUTF8 ("Rejouées") }, 0));

    // 0.0.7 (strumming, retour d'ecoute 8) : rythme harmonique et jeu d'accords, ranges dans les emplacements.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "duree_accord", 1 }, juce::String::fromUTF8 ("Accords : durée"),
        juce::StringArray { "1/2 mesure", "1 mesure", "2 mesures", "4 mesures" }, dureeQuatreMesures)); // etape AA : du plus court au plus long (crans)
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "motif", 1 }, juce::String::fromUTF8 ("Accords : motif"), nomsDesMotifs(), 0));

    // 0.0.10 (etape G, retours d'ecoute 2 et 7) : le curseur "Commune -> Rare", en masse cumulee du style (0,5 : la
    // progression mediane du style mesure). Range dans les emplacements.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rang", 1 }, juce::String::fromUTF8 ("Commune → Rare"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 1.0f / compost_plugin::rangEchelle), 0.5f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int)
                                          {
                                              const int d = juce::roundToInt (v * 1000.0f); // dixiemes de pour cent
                                              return juce::String (d / 10) + "," + juce::String (d % 10) + " %";
                                          })
            .withValueFromStringFunction ([] (const juce::String& t)
                                          { return juce::jlimit (0.0f, 1.0f, t.replaceCharacter (',', '.').retainCharacters ("0123456789.").getFloatValue() / 100.0f); })));

    // 0.0.11 (etape H, retour d'ecoute 6) : le poids de chaque style dans le modele (regle style-ponderation), dans
    // l'ordre de compost_plugin::stylesPeses. Pop rock seul par defaut : le modele d'avant. Ranges dans les emplacements.
    const char* nomsPoids[compost_plugin::nbStylesPeses] = { "Poids pop rock", "Poids jazz", "Poids blues", "Poids latin et brésil",
                                                             "Poids folk et country", "Poids soul et funk", "Poids classique",
                                                             "Poids electro", "Poids hip-hop", "Poids reggae", "Poids metal", "Poids punk" };
    // Les poids ajoutes a l'etape K2 (rangs 7 et plus) sont declares en fin de liste, apres port_virtuel : les numeros
    // des reglages d'avant ne bougent pas (un hote ou le device Max qui les designe par leur rang les retrouve).
    const auto ajouterPoids = [&] (int k)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { compost_plugin::idsPoids[k], 1 }, juce::String::fromUTF8 (nomsPoids[k]),
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
            static_cast<float> (compost_plugin::poidsDefaut[static_cast<size_t> (k)]) / 100.0f,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                .withValueFromStringFunction ([] (const juce::String& t)
                                              { return juce::jlimit (0.0f, 1.0f, t.retainCharacters ("0123456789").getFloatValue() / 100.0f); })));
    };
    for (int k = 0; k < 7; ++k)
        ajouterPoids (k);

    // 0.0.13 (etape J, reponse 7c de Fx) : l'option port MIDI virtuel, coupee par defaut, propre a l'instance (pas
    // rangee dans les emplacements). Le nom du port est dans l'etat ("port_nom").
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "port_virtuel", 1 }, "Port MIDI virtuel", false));

    // Etape K2 : les cinq styles de Chordonomicon (electro, hip-hop, reggae, metal, punk).
    for (int k = 7; k < compost_plugin::nbStylesPeses; ++k)
        ajouterPoids (k);

    // Etape N (palier 3) : le role par "partie" (quatre valeurs), declare apres tous les autres (le device Max designe
    // les reglages par leur rang : 33). "role" reste, alias de Basse et Accords (synchroniserPartie).
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "partie", 1 }, juce::String::fromUTF8 ("Rôle"), nomsDesParties(), compost_plugin::partieAccords));
    // Les reglages des roles, sur le chef, ranges dans les emplacements (PALIER-3.md, question 1, SUPPOSE a).
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "basse_jeu", 1 }, juce::String::fromUTF8 ("Basse : jeu"),
        // Etape YB : dix jeux au bout de la liste (compost::JeuBasse, meme ordre) ; les valeurs d'avant ne changent pas.
        juce::StringArray { "Suivre le motif", "Tenue", juce::String::fromUTF8 ("Pulsée"), "Fondamentale-quinte", "Octaves", "Marchante",
                            "Croches", "Contretemps", juce::String::fromUTF8 ("Pédale"), "Fondamentale-quinte-octave", juce::String::fromUTF8 ("Arpège 1-3-5"),
                            juce::String::fromUTF8 ("Poussée"), "Reggae", "Tumbao", "Funk", "Shuffle" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "basse_approche", 1 }, juce::String::fromUTF8 ("Basse : approche"),
        juce::StringArray { "Selon le jeu", "Aucune", "Diatonique", "Par la quinte", "Chromatique", "Corpus jazz" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "arpege_ordre", 1 }, juce::String::fromUTF8 ("Arpège : ordre"),
        juce::StringArray { "Montant", "Descendant", "Montant-descendant", juce::String::fromUTF8 ("Montant-descendant répété"),
                            "Convergent", "Divergent", "Pivot grave", "Pivot aigu", "Alberti", juce::String::fromUTF8 ("Mélange") }, 0));
    {
        juce::StringArray vitesses;
        for (int k = 0; k < compost_plugin::nbVitessesArpege; ++k)
        {
            juce::String v (compost_plugin::vitessesArpege[k]);
            if (v.endsWithChar ('t'))
                v = v.dropLastCharacters (1) + " triolet";
            else if (v.endsWithChar ('.'))
                v = v.dropLastCharacters (1) + juce::String::fromUTF8 (" pointée");
            vitesses.add (v);
        }
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "arpege_vitesse", 1 }, juce::String::fromUTF8 ("Arpège : vitesse"), vitesses, compost_plugin::vitesseArpegeNeuve));
    }
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "arpege_octaves", 1 }, juce::String::fromUTF8 ("Arpège : octaves"), 1, 4, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "arpege_gate", 1 }, juce::String::fromUTF8 ("Arpège : gate"),
        juce::NormalisableRange<float> (0.1f, 2.0f, 0.01f), compost_plugin::gateArpegeNeuf / 100.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
            .withValueFromStringFunction ([] (const juce::String& t)
                                          { return juce::jlimit (0.1f, 2.0f, t.retainCharacters ("0123456789").getFloatValue() / 100.0f); })));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "arpege_redemarrage", 1 }, juce::String::fromUTF8 ("Arpège : redémarrage"),
        juce::StringArray { juce::String::fromUTF8 ("À chaque accord"), juce::String::fromUTF8 ("À chaque mesure"), "Continu", "Au plus proche" }, 0));
    // Etape P : la melodie (compost::ReglagesMelodie), reglages du chef comme ceux de la basse et de l'arpege.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "melodie_densite", 1 }, juce::String::fromUTF8 ("Mélodie : densité"),
        // Etape ZM : Rondes en tete, du plus lent au plus rapide (version d'etat 9, un etat d'avant est converti).
        juce::StringArray { "Rondes", "Blanches", "Noires", "Croches" }, compost_plugin::densiteMelodieNeuve));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "melodie_ambitus", 1 }, juce::String::fromUTF8 ("Mélodie : étendue"), compost_plugin::ambitusMelodieMin,
        compost_plugin::ambitusMelodieMax, compost_plugin::ambitusMelodieNeuf,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
                                                                       {
                                                                           // Etape AA : en notes, comme l'interface ("Do3 à Ré4") ;
                                                                           // la valeur reste en demi-tons.
                                                                           static const char* const classes[12] = { "Do", "Do#", "R\xc3\xa9", "R\xc3\xa9#", "Mi", "Fa",
                                                                                                                    "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
                                                                           const auto nom = [] (int h) { return juce::String::fromUTF8 (classes[((h % 12) + 12) % 12]) + juce::String (h / 12 - 2); };
                                                                           const int lo = (compost_plugin::registreMelodieBas + compost_plugin::registreMelodieHaut - v) / 2;
                                                                           return nom (lo) + juce::String::fromUTF8 (" \xc3\xa0 ") + nom (lo + v);
                                                                       })));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "melodie_phrase", 1 }, juce::String::fromUTF8 ("Mélodie : phrase"), compost_plugin::phraseMelodieMin,
        compost_plugin::phraseMelodieMax, compost_plugin::phraseMelodieDefaut,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + (v > 1 ? " mesures" : " mesure"); })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "melodie_ornements", 1 }, juce::String::fromUTF8 ("Mélodie : ornements"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), compost_plugin::ornementsMelodieNeufs / 100.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
            .withValueFromStringFunction ([] (const juce::String& t)
                                          { return juce::jlimit (0.0f, 1.0f, t.retainCharacters ("0123456789").getFloatValue() / 100.0f); })));

    // Etape V (PALIER-4.md 7.2) : la batterie, reglages du chef comme ceux des autres roles, et "batterie" qui fait de la
    // piste un pupitre Batterie (hors de "partie" : le device Max regle "partie" en k / 3).
    {
        // Noms courts, dans l'ordre de compost_plugin::patronsDuPlugin (les titres de la base sont des phrases ; deux
        // commencent par "Rock"). Le simple d'un style d'abord, puis le patron de la source nommee.
        static const char* const noms[] = {
            "House simple", "House (NI)", "Techno simple", "Techno roulante", "Rock simple", "Rock (NI)", "Funk (NI)",
            "Boom bap simple", "Hip-hop (NI)", "Trap simple", "Trap (NI)", "Drum and bass two-step", "Drum and bass (NI)",
            "Reggae one drop", "Reggae steppers simple", "Reggae steppers", "Dembow", "Bossa nova", "Blues shuffle", "Jazz swing"
        };
        static_assert (std::size (noms) == 20);
        jassert (compost_plugin::nbPatrons == static_cast<int> (std::size (noms)));
        juce::StringArray patrons;
        for (const char* n : noms)
            patrons.add (n);
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "batterie_patron", 1 }, juce::String::fromUTF8 ("Batterie : patron"), patrons, compost_plugin::patronDefaut));
    }
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "batterie_basse_kick", 1 }, juce::String::fromUTF8 ("Batterie : basse et kick"),
        juce::StringArray { "Libre", "Suit le kick", juce::String::fromUTF8 ("Évite le kick") }, compost_plugin::basseKickLibre));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "batterie_remplissage", 1 }, juce::String::fromUTF8 ("Batterie : remplissage"),
        juce::StringArray { "Aucun", "Toutes les 4 mesures", "Toutes les 8 mesures", "Fin du cycle" }, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "batterie", 1 }, "Joue la batterie", false));

    // Etape W (CHAINE-5.md, retours du 04/12), declares apres tous les autres (rangs 49 a 54). "redemarrage" : quand un
    // changement du chef s'entend. Instantane : tout de suite, les notes en cours coupees proprement (defaut des
    // instances neuves) ; Mesure : au debut de la mesure suivante (ce que faisaient les 0.1.x : un etat sans ce reglage
    // le prend) ; Cycle : au retour du cycle.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "redemarrage", 1 }, juce::String::fromUTF8 ("Redémarrage"),
        juce::StringArray { juce::String::fromUTF8 ("Instantané"), "Mesure", "Cycle" }, redemarrageInstantane));
    // Un muet par role (question 7 de PALIER-4.md, decision du 04/12) : automatisable, mappable en pad.
    static const char* const nomsMuets[compost_plugin::nbRoles] = { "Muet basse", "Muet accords", "Muet arpège", "Muet mélodie", "Muet batterie" };
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { idsMuets[r], 1 }, juce::String::fromUTF8 (nomsMuets[r]), false));

    // Etape WB (retour 13 de Fx du 04/12 : "Basse : rejouer les notes tenues par defaut"), declare apres tous les
    // autres (rang 55). Les notes communes de la basse, a part de celles des accords ("communes") : propre a l'instance,
    // comme lui. Rejouees pour une instance neuve ; un etat d'avant prend la valeur de son "communes".
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "communes_basse", 1 }, juce::String::fromUTF8 ("Basse : notes communes"),
        juce::StringArray { "Tenues", juce::String::fromUTF8 ("Rejouées") }, 1));

    // Etape X (retour 6 de Fx sur la 0.1.5, decision du 04/12), declares apres tous les autres (rangs 56 et 57).
    // "forme" : le numero stable de la forme (savoir/formes/formes.json), pas son rang dans un menu : une forme ajoutee a
    // la base ne decale ni les etats ni les automations. 0 = Boucle, le comportement des 0.1.x (un etat sans ce reglage
    // le prend). "enchainer" : les parties de la forme s'enchainent seules en lecture ; coupe = la partie se choisit a
    // la main ou par pad (decision du 04/12, question 5 : les deux, la main par defaut).
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "forme", 1 }, "Forme du morceau", 0, formeMax, 0,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
                                                                         {
                                                                             const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), v);
                                                                             return f != nullptr ? compost_plugin::accentuer (f->nom)
                                                                                                 : juce::String ("Forme ") + juce::String (v);
                                                                         })));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "enchainer", 1 }, juce::String::fromUTF8 ("Enchaîner les parties"), false));

    // Etape XM (retour 3 de Fx du 04/12), declares apres tous les autres (rangs 58 a 65) : huit macros, 0 a 100 %,
    // automatisables et mappables dans Live. Ce qu'elles pilotent (par page) est garde dans l'etat ("MACROS"), pas dans
    // des parametres : une macro sans assignation ne fait rien.
    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { compost_plugin::Macros::ids[k], 1 }, "Macro " + juce::String (k + 1), juce::NormalisableRange<float> (0.0f, 1.0f),
            0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })));

    // Etape Y (retour 14 de Fx du 04/12 : "Accords : ... un gate"), declare apres tous les autres (rang 66) : la part de
    // chaque frappe du motif d'accords qui sonne. 100 % : les frappes du motif telles quelles (le son d'avant ; un etat
    // sans ce reglage le prend). Range dans les emplacements.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "accords_gate", 1 }, juce::String::fromUTF8 ("Accords : gate"), juce::NormalisableRange<float> (0.1f, 1.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })));

    // Etape YB (retour 16 de Fx du 04/12 : jouer la batterie x2, x4, /2, /4, d'apres la macro Vitesse de son rack), declare
    // apres tous les autres (67e reglage, rang 66) : le patron lu plus vite ou plus lentement, cale sur la mesure. x1 (le son d'avant ;
    // un etat sans ce reglage le prend). Range dans les emplacements, suivi par les pupitres.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "batterie_vitesse", 1 }, juce::String::fromUTF8 ("Batterie : vitesse"), juce::StringArray { "/4", "/2", "x1", "x2", "x4" },
        compost_plugin::vitesseBatterieDefaut));

    // Etape ZM (retour 15 de Fx du 04/12 ; PALIER-4.md 4.9), declares apres tous les autres (rangs 67 a 71) : la melodie.
    // Ranges dans les emplacements, suivis par les pupitres. Defauts : la melodie d'avant, sauf les notes liees (defaut de
    // la melodie voulu par Fx : "liee" remplace "tenue").
    const auto pourcent = juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "melodie_forme", 1 }, juce::String::fromUTF8 ("Mélodie : forme"),
        juce::StringArray { juce::String::fromUTF8 ("Égale"), "ab", "aaba", "abac", juce::String::fromUTF8 ("Période"), "Sentence",
                            juce::String::fromUTF8 ("Mélangée") },
        0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "melodie_passage", 1 }, juce::String::fromUTF8 ("Mélodie : notes de passage"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pourcent));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "melodie_silences", 1 }, juce::String::fromUTF8 ("Mélodie : silences"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pourcent));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "melodie_liees", 1 }, juce::String::fromUTF8 ("Mélodie : notes répétées"),
        juce::StringArray { juce::String::fromUTF8 ("Rejouées"), juce::String::fromUTF8 ("Liées") }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "melodie_glide", 1 }, juce::String::fromUTF8 ("Mélodie : glide"),
        juce::StringArray { juce::String::fromUTF8 ("Éteint"), juce::String::fromUTF8 ("Allumé") }, 0));

    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    frequence = sampleRate > 0.0 ? sampleRate : 48000.0;
    oublierEcoute();
    notesEntrantes[0] = 0; // une note tenue dont le note-off ne viendra plus ne reste pas sur la portee
    notesEntrantes[1] = 0;
    temoin.reset (frequence, 20.0f);
    temoin.snap (pTemoin->load() * 0.01f);

    const auto coef = [this] (double secondes) { return static_cast<float> (std::exp (-1.0 / (secondes * frequence))); };
    coefAttaque = coef (0.002);
    coefTenue = coef (0.35);
    coefRelache = coef (0.03);

    sortieMidi.ensureSize (16384);
    sortieMidi.clear();
    // Les notes tenues ne sont pas oubliees : l'hote peut rappeler prepareToPlay en lecture (frequence, taille de
    // bloc), leurs note-off partent au bloc suivant (lecture reprise ou arret).
    for (auto& v : voix)
        v = {};
    for (auto& t : tambours)
        t = {};
    enLecture = false;
    vuCase = -1;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet().isDisabled();
}

void PluginProcessor::declarerChef (bool chef) noexcept
{
    // Un chef sans meneur dans le processus le devient (premier declare) : c'est sa table que suivent les pupitres.
    if (chef)
    {
        std::uint64_t aucun = 0;
        partage().meneur.compare_exchange_strong (aucun, identifiant);
    }
    if (chef == chefDeclare)
        return;
    chefDeclare = chef;
    if (chef)
        partage().chefs.fetch_add (1);
    else
    {
        partage().chefs.fetch_sub (1);
        std::uint64_t moi = identifiant;
        partage().meneur.compare_exchange_strong (moi, 0); // un autre chef pourra mener
    }
}

compost_plugin::Reglages PluginProcessor::reglagesParametres() const noexcept
{
    compost_plugin::Reglages r;
    r.tonique = choix (pTonique, 11);
    r.gamme = choix (pGamme, compost_plugin::nbModes - 1);
    r.style = choix (pStyle, compost_plugin::nbStyles - 1);
    r.surprise = juce::jlimit (0, 100, juce::roundToInt (pSurprise->load() * 100.0f));
    r.graine = choix (pGraine, 9999);
    r.accords = juce::jlimit (2, 8, juce::roundToInt (pAccords->load()));
    r.sons = choix (pSons, 1) == 1 ? 4 : 3;
    const int duree = choix (pDuree, 3);
    r.accordsParMesure = duree == dureeDemiMesure ? 2 : 1;
    r.mesuresParAccord = duree == dureeDeuxMesures ? 2 : (duree == dureeQuatreMesures ? 4 : 1);
    r.gateAccords = juce::jlimit (10, 100, juce::roundToInt (pGateAccords->load() * 100.0f));
    r.motif = choix (pMotif, compost_plugin::nbMotifs - 1);
    r.fusion = choix (pTexture, 1) == 1;
    r.rang = juce::jlimit (0, compost_plugin::rangEchelle, juce::roundToInt (pRang->load() * static_cast<float> (compost_plugin::rangEchelle)));
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        r.poids[static_cast<size_t> (k)] = juce::jlimit (0, 100, juce::roundToInt (pPoids[static_cast<size_t> (k)]->load() * 100.0f));
    r.poids = compost_plugin::poidsEffectifs (r.poids); // etape X : aucune etiquette allumee = tous les styles
    r.basseJeu = choix (pBasseJeu, compost_plugin::nbJeuxBasse - 1);
    r.basseApproche = choix (pBasseApproche, compost_plugin::nbApproches - 1);
    r.arpegeOrdre = choix (pArpegeOrdre, compost_plugin::nbOrdresArpege - 1);
    r.arpegeVitesse = choix (pArpegeVitesse, compost_plugin::nbVitessesArpege - 1);
    r.arpegeOctaves = juce::jlimit (1, 4, juce::roundToInt (pArpegeOctaves->load()));
    r.arpegeGate = juce::jlimit (10, 200, juce::roundToInt (pArpegeGate->load() * 100.0f));
    r.arpegeRedemarrage = choix (pArpegeRedemarrage, compost_plugin::nbRedemarrages - 1);
    r.melodieDensite = choix (pMelodieDensite, compost_plugin::nbDensitesMelodie - 1);
    r.melodieAmbitus = juce::jlimit (compost_plugin::ambitusMelodieMin, compost_plugin::ambitusMelodieMax, juce::roundToInt (pMelodieAmbitus->load()));
    r.melodiePhrase = juce::jlimit (compost_plugin::phraseMelodieMin, compost_plugin::phraseMelodieMax, juce::roundToInt (pMelodiePhrase->load()));
    r.melodieOrnements = juce::jlimit (0, 100, juce::roundToInt (pMelodieOrnements->load() * 100.0f));
    r.melodieForme = choix (pMelodieForme, compost_plugin::nbFormesPhrase - 1); // etape ZM
    r.melodiePassage = juce::jlimit (0, 100, juce::roundToInt (pMelodiePassage->load() * 100.0f));
    r.melodieSilences = juce::jlimit (0, 100, juce::roundToInt (pMelodieSilences->load() * 100.0f));
    r.melodieLiees = choix (pMelodieLiees, 1) == 1;
    r.melodieGlide = choix (pMelodieGlide, 1) == 1;
    r.batteriePatron = choix (pBatteriePatron, compost_plugin::nbPatrons - 1);
    r.batterieBasseKick = choix (pBatterieBasseKick, compost_plugin::nbBasseKick - 1);
    r.batterieRemplissage = choix (pBatterieRemplissage, compost_plugin::nbRemplissages - 1);
    r.batterieVitesse = choix (pBatterieVitesse, compost_plugin::nbVitessesBatterie - 1);
    const double mesure = vuMesureNoires.load();
    r.mesureNoires = std::isfinite (mesure) && mesure > 0.0 ? mesure : 4.0;
    return r;
}

bool PluginProcessor::reglagesDuChef (compost_plugin::Reglages& r) const noexcept
{
    if (choix (pMode, 1) != 0)
        return false;
    r = reglagesParametres();
    {
        const juce::SpinLock::ScopedLockType v (verrouCases); // fil du chef ou de l'interface, jamais le fil audio
        r.cases = saisies;
        r.parCase = parCases;
        r.choix = choisie;
    }
    return true;
}

compost_plugin::Contexte PluginProcessor::contexteCourant() const
{
    auto r = reglagesParametres();
    r.cases = casesSaisies();
    return compost_plugin::contexteDe (r);
}

compost_plugin::Choix PluginProcessor::choixCourant() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return choisie;
}

bool PluginProcessor::retenirChoix (const compost_plugin::Choix& vu, const compost_plugin::Choix& nouveau)
{
    // Un etat ou un emplacement se rappelle : son choix va arriver, celui du chef (fait sur des reglages de passage) ne
    // doit pas le remplacer.
    if (chargement.load() || enApplication.load() || choix (pMode, 1) != 0)
        return false;
    auto r = reglagesParametres();
    const juce::SpinLock::ScopedLockType v (verrouCases);
    r.cases = saisies;
    if (! (choisie == vu) || ! (compost_plugin::contexteDe (r) == nouveau.contexte))
        return false;
    choisie = nouveau;
    return true;
}

bool PluginProcessor::choisirDansListe (const std::vector<std::string>& cases, double position)
{
    if (choix (pMode, 1) != 0)
        return false;
    // Le curseur d'abord (le chef peut choisir au nouveau rang entre-temps), puis les accords, qui l'emportent.
    if (position >= 0.0 && position <= 1.0)
        if (auto* p = apvts.getParameter ("rang"))
        {
            const float v = p->convertTo0to1 (static_cast<float> (position));
            if (std::abs (p->getValue() - v) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (v);
                p->endChangeGesture();
            }
        }
    auto r = reglagesParametres();
    const juce::SpinLock::ScopedLockType v (verrouCases);
    r.cases = saisies;
    compost_plugin::Choix c;
    if (! compost_plugin::remplirChoix (r, cases, c))
        return false;
    for (int i = 0; i < r.accords; ++i)
        if (r.imposee (i) && r.chiffrage (i) != cases[static_cast<size_t> (i)])
            return false; // une case fixee au selecteur reste ce qu'elle est
    choisie = c;
    return true;
}

//==============================================================================
const char* const PluginProcessor::idsEmplacement[] = { "tonique", "gamme", "style", "surprise", "graine",
                                                        "accords", "sons", "duree_accord", "motif", "texture", "rang",
                                                        "poids_pop_rock", "poids_jazz", "poids_blues", "poids_latin",
                                                        "poids_folk", "poids_soul_funk", "poids_classique",
                                                        "poids_electro", "poids_hip_hop", "poids_reggae", "poids_metal", "poids_punk",
                                                        // Etape N : les reglages des roles (absents d'un etat d'avant : leur defaut).
                                                        "basse_jeu", "basse_approche", "arpege_ordre", "arpege_vitesse", "arpege_octaves",
                                                        "arpege_gate", "arpege_redemarrage",
                                                        // Etape P : la melodie (absents d'un etat d'avant : leur defaut).
                                                        "melodie_densite", "melodie_ambitus", "melodie_phrase", "melodie_ornements",
                                                        // Etape W : la batterie (decision du 04/12 ; absents d'un emplacement
                                                        // d'avant : la valeur de l'etat, ils etaient communs aux emplacements).
                                                        "batterie_patron", "batterie_basse_kick", "batterie_remplissage",
                                                        // Etape Y : le gate des accords (absent d'un emplacement d'avant :
                                                        // la valeur de l'etat, ou 100 %).
                                                        "accords_gate",
                                                        // Etape YB : la vitesse de la batterie (absente : celle de l'etat, ou x1).
                                                        "batterie_vitesse",
                                                        // Etape ZM : la melodie (absents : ceux de l'etat, ou leur defaut).
                                                        "melodie_forme", "melodie_passage", "melodie_silences", "melodie_liees",
                                                        "melodie_glide" };

compost_plugin::Reglages PluginProcessor::reglagesDe (const Emplacement& e)
{
    // Memes conversions que reglagesParametres, sur les valeurs rangees (ordre d'idsEmplacement).
    compost_plugin::Reglages r;
    const auto entier = [&] (int k, int bas, int haut) { return juce::jlimit (bas, haut, juce::roundToInt (e.valeurs[k])); };
    r.tonique = entier (0, 0, 11);
    r.gamme = entier (1, 0, compost_plugin::nbModes - 1);
    r.style = entier (2, 0, compost_plugin::nbStyles - 1);
    r.surprise = juce::jlimit (0, 100, juce::roundToInt (e.valeurs[3] * 100.0f));
    r.graine = entier (4, 0, 9999);
    r.accords = entier (5, 2, 8);
    r.sons = entier (6, 0, 1) == 1 ? 4 : 3;
    r.rang = juce::jlimit (0, compost_plugin::rangEchelle, juce::roundToInt (e.valeurs[10] * static_cast<float> (compost_plugin::rangEchelle)));
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        r.poids[static_cast<size_t> (k)] = juce::jlimit (0, 100, juce::roundToInt (e.valeurs[11 + k] * 100.0f));
    r.poids = compost_plugin::poidsEffectifs (r.poids);
    r.cases = e.cases;
    r.parCase = e.parCase;
    return r;
}
static_assert (std::size (PluginProcessor::idsEmplacement) == PluginProcessor::nbReglagesEmplacement);
// Les poids sont ranges a partir du rang 11, dans l'ordre de compost_plugin::idsPoids (verifie par compost_routage).

compost_plugin::CasesSaisies PluginProcessor::casesSaisies() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return saisies;
}

bool PluginProcessor::saisirCase (int i, const juce::String& chiffrage, juce::String& erreur, bool tape)
{
    if (i < 0 || i >= compost_plugin::accordsMax)
    {
        erreur = "case hors du cycle";
        return false;
    }
    const auto texte = chiffrage.trim().toStdString();
    compost_plugin::CaseSaisie c {};
    if (! texte.empty() && texte != "?")
    {
        compost_plugin::Reglages r;
        reglagesDuChef (r);
        r.gamme = choix (pGamme, compost_plugin::nbModes - 1); // aussi sur un pupitre : la gamme de l'instance
        // La case range toujours le chiffrage classique. Le texte tape se lit d'abord dans l'ecriture affichee (reglage
        // "chiffrage") : en moderne, "bVI" est le VI d'eolien ; en classique, ce serait le VI du mode abaisse. L'autre
        // ecriture sert de repli.
        const auto& base = compost_plugin::baseEmbarquee();
        const auto moderne = [&] { return compost_plugin::classiqueDepuisModerne (base, r.gamme, texte); };
        std::string e, e2;
        std::string classique;
        if (tape && choix (pChiffrage, 1) == 1)
        {
            classique = moderne();
            if (classique.empty() || ! compost_plugin::chiffrageLisible (base, r, classique, e2))
                classique = texte;
        }
        else
            classique = texte;
        if (! compost_plugin::chiffrageLisible (base, r, classique, e))
        {
            if (! tape)
            {
                erreur = juce::String::fromUTF8 (e.c_str());
                return false;
            }
            classique = moderne();
            if (classique.empty() || ! compost_plugin::chiffrageLisible (base, r, classique, e2))
            {
                // Le message de la lecture tentee d'abord : l'ecriture affichee.
                erreur = juce::String::fromUTF8 (choix (pChiffrage, 1) == 1 ? "ni en moderne ni en classique : " : "")
                         + juce::String::fromUTF8 (e.c_str());
                return false;
            }
        }
        compost_plugin::saisir (c, classique);
    }
    {
        // Fixer une case a l'accord qu'elle joue deja ne change rien d'autre : la progression choisie reste, son
        // contexte prend la case fixee (relecture de l'etape G).
        auto r = reglagesParametres();
        const juce::SpinLock::ScopedLockType v (verrouCases);
        r.cases = saisies;
        const bool garder = c[0] != 0 && choisie.rempli && ! choisie.heritage && choisie.contexte == compost_plugin::contexteDe (r)
                            && i < r.accords && compost_plugin::accordDuChoix (choisie, i) == std::string (c.data());
        saisies[static_cast<size_t> (i)] = c;
        if (garder)
        {
            r.cases = saisies;
            choisie.contexte = compost_plugin::contexteDe (r);
        }
    }
    erreur.clear();
    return true;
}

compost_plugin::ParCase PluginProcessor::parCasesCourantes() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return parCases;
}

void PluginProcessor::reglerCase (int i, int duree, int motif)
{
    if (i < 0 || i >= compost_plugin::accordsMax)
        return;
    const juce::SpinLock::ScopedLockType v (verrouCases);
    parCases.duree[static_cast<size_t> (i)] = static_cast<std::int8_t> (juce::jlimit (0, compost_plugin::nbDureesCase - 1, duree));
    parCases.motif[static_cast<size_t> (i)] = static_cast<std::int16_t> (juce::jlimit (0, compost_plugin::nbMotifs, motif));
}

bool PluginProcessor::imposerNote (int i, int voix, int hauteur, juce::String& erreur)
{
    compost_plugin::Reglages r;
    if (! reglagesDuChef (r))
    {
        erreur = juce::String::fromUTF8 ("pupitre : les notes s'imposent sur le chef");
        return false;
    }
    if (i < 0 || i >= r.accords || voix < 1 || voix >= compost_plugin::voixTable || hauteur < 1 || hauteur > 127)
    {
        erreur = juce::String::fromUTF8 ("case, voix ou hauteur hors des bornes (seules les voix des accords se déplacent)");
        return false;
    }
    const auto accord = compost_plugin::cleDeNote (r, i);
    if (accord.empty() || accord.size() >= static_cast<size_t> (compost_plugin::chiffrageMax))
    {
        erreur = juce::String::fromUTF8 ("l'accord de cette case n'est pas encore choisi : attendre que le chef ait composé");
        return false;
    }
    const auto vu = r.parCase; // ce qu'on a lu : on n'ecrira que si rien n'a bouge entre-temps
    auto nouveau = r.parCase;
    auto& sur = nouveau.noteSur[static_cast<size_t> (i)];
    if (std::string (sur.data()) != accord)
        nouveau.note[static_cast<size_t> (i)] = {}; // posees sur un autre accord : elles ne valaient plus ici
    compost_plugin::saisir (sur, accord);
    nouveau.note[static_cast<size_t> (i)][static_cast<size_t> (voix)] = static_cast<std::uint8_t> (hauteur);
    r.parCase = nouveau;
    std::string e;
    if (! compost_plugin::conduitePossible (compost_plugin::baseEmbarquee(), r, e))
    {
        // Le message du moteur, raccourci a sa raison (regle voix-note-imposee).
        const std::string marque = "(regle voix-note-imposee) : ";
        const auto p = e.find (marque);
        erreur = p != std::string::npos ? juce::String::fromUTF8 (("règle voix-note-imposee : " + e.substr (p + marque.size())).c_str())
                                        : juce::String::fromUTF8 (e.c_str());
        return false;
    }
    {
        const juce::SpinLock::ScopedLockType v (verrouCases);
        // Un etat ou un emplacement a pu etre remis pendant la verification : on n'ecrase pas ce qu'il a pose.
        if (parCases.note != vu.note || parCases.noteSur != vu.noteSur)
        {
            erreur = juce::String::fromUTF8 ("les réglages ont changé pendant la vérification : recommencer");
            return false;
        }
        historiqueNotes.push_back (parCases);
        if (historiqueNotes.size() > 32)
            historiqueNotes.erase (historiqueNotes.begin());
        parCases.note = nouveau.note;
        parCases.noteSur = nouveau.noteSur;
    }
    erreur.clear();
    return true;
}

void PluginProcessor::libererNote (int i, int voix)
{
    if (i < 0 || i >= compost_plugin::accordsMax)
        return;
    const juce::SpinLock::ScopedLockType v (verrouCases);
    auto& notes = parCases.note[static_cast<size_t> (i)];
    const auto avant = parCases;
    if (voix < 0)
        notes = {};
    else if (voix < compost_plugin::voixTable)
        notes[static_cast<size_t> (voix)] = 0;
    if (! parCases.notesImposees (i))
        parCases.noteSur[static_cast<size_t> (i)] = {};
    if (parCases.note != avant.note)
    {
        historiqueNotes.push_back (avant);
        if (historiqueNotes.size() > 32)
            historiqueNotes.erase (historiqueNotes.begin());
    }
}

bool PluginProcessor::annulerNote()
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    if (historiqueNotes.empty())
        return false;
    // Seules les notes reviennent : la duree et le motif des cases ont pu changer depuis, ils restent.
    parCases.note = historiqueNotes.back().note;
    parCases.noteSur = historiqueNotes.back().noteSur;
    historiqueNotes.pop_back();
    return true;
}

bool PluginProcessor::peutAnnulerNote() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return ! historiqueNotes.empty();
}

compost::Suggestions PluginProcessor::suggestions (int i) const
{
    compost_plugin::Reglages r;
    if (! reglagesDuChef (r))
    {
        compost::Suggestions s;
        s.erreur = "pupitre : la progression se saisit sur le chef";
        return s;
    }
    if (i < 0 || i >= r.accords)
    {
        compost::Suggestions s;
        s.erreur = "case hors du cycle";
        return s;
    }
    return compost_plugin::suggestionsDe (compost_plugin::baseEmbarquee(), r, i);
}

PluginProcessor::Emplacement PluginProcessor::releve() const
{
    Emplacement e;
    e.rempli = true;
    for (int k = 0; k < nbReglagesEmplacement; ++k)
        e.valeurs[k] = apvts.getRawParameterValue (idsEmplacement[k])->load();
    const juce::SpinLock::ScopedLockType v (verrouCases);
    e.cases = saisies;
    e.parCase = parCases;
    e.choix = choisie;
    return e;
}

void PluginProcessor::appliquer (const Emplacement& e) // fil de message, verrouEmplacements libre
{
    for (int k = 0; k < nbReglagesEmplacement; ++k)
        if (auto* p = apvts.getParameter (idsEmplacement[k]))
        {
            const float v = p->convertTo0to1 (e.valeurs[k]);
            if (std::abs (p->getValue() - v) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (v);
                p->endChangeGesture();
            }
        }
    const juce::SpinLock::ScopedLockType v (verrouCases);
    saisies = e.cases;
    parCases = e.parCase;
    historiqueNotes.clear(); // etape Z : on n'annule pas vers un autre emplacement
    choisie = e.choix; // apres les parametres : le choix de l'emplacement l'emporte sur ce que le chef a pu faire entre-temps
}

int PluginProcessor::emplacementCourant() const
{
    const juce::ScopedLock v (verrouEmplacements);
    return courant;
}

void PluginProcessor::synchroniserEmplacement()
{
    if (chargement.load())
        return; // un etat se charge (peut-etre depuis un autre fil) : on attend qu'il soit en place
    Emplacement cible;
    {
        const juce::ScopedLock v (verrouEmplacements);
        const int voulu = juce::jlimit (1, nbEmplacements, juce::roundToInt (pEmplacement->load())) - 1;
        if (voulu == courant && ! rappeler)
        {
            emplacements[courant] = releve(); // ce qu'on vient de tourner est range dans l'emplacement courant
            return;
        }
        if (courant >= 0 && ! rappeler)
            emplacements[courant] = releve();
        rappeler = false;
        courant = voulu;
        if (! emplacements[courant].rempli)
        {
            emplacements[courant] = releve(); // emplacement neuf : copie des reglages du moment
            return;
        }
        cible = emplacements[courant];
        enApplication = true;
    }
    // Hors du verrou : l'hote est prevenu de chaque reglage remis.
    appliquer (cible);
    enApplication = false;
}

const compost::PlanForme& PluginProcessor::planDeForme() const
{
    const int numero = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
    if (numero != formeDuPlan)
    {
        const auto& base = compost_plugin::baseEmbarquee();
        const auto* f = compost::formeDeNumero (base, numero);
        if (f == nullptr)
            f = compost::formeDeNumero (base, 0); // inconnue (une forme d'une version plus recente) : la Boucle
        planVu = f != nullptr ? compost::planForme (*f) : compost::PlanForme {};
        if (planVu.suite.empty()) // base sans formes : une seule partie, comme la Boucle
        {
            for (int i = 0; i < nbEmplacements; ++i)
            {
                planVu.emplacements.push_back ("Partie " + std::to_string (i + 1));
                planVu.parties.push_back ("boucle");
            }
            planVu.suite = { 0 };
        }
        formeDuPlan = numero;
    }
    return planVu;
}

juce::String PluginProcessor::nomDeForme (int numero) const
{
    const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), numero);
    return f != nullptr ? compost_plugin::accentuer (f->nom) : juce::String ("Forme ") + juce::String (numero);
}

bool PluginProcessor::formeEnBoucle() const
{
    const auto& plan = planDeForme();
    return plan.suite.size() == 1 && ! plan.parties.empty() && plan.parties.front() == "boucle";
}

void PluginProcessor::choisirPartie (int rang)
{
    const auto plan = planDeForme();
    int emplacement = -1;
    if (plan.suite.size() == 1 && ! plan.parties.empty() && plan.parties.front() == "boucle")
        emplacement = juce::jlimit (0, nbEmplacements - 1, rang); // la Boucle : les 8 emplacements, comme avant
    else if (rang >= 0 && rang < static_cast<int> (plan.suite.size()))
    {
        emplacement = plan.suite[static_cast<size_t> (rang)];
        positionSuite = rang;
    }
    if (emplacement < 0)
        return;
    if (auto* param = apvts.getParameter ("emplacement"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (emplacement + 1)));
        param->endChangeGesture();
    }
    synchroniserEmplacement();
}

void PluginProcessor::choisirForme (int numero)
{
    if (auto* param = apvts.getParameter ("forme"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (juce::jlimit (0, formeMax, numero))));
        param->endChangeGesture();
    }
    positionSuite = -1;
    choisirPartie (0);
}

void PluginProcessor::synchroniserForme()
{
    if (chargement.load())
        return;
    const auto plan = planDeForme(); // une copie : une automation de "forme" ne la change pas en route
    const int n = static_cast<int> (plan.suite.size());
    const int courantEmp = emplacementCourant();
    const bool boucle = n == 1 && ! plan.parties.empty() && plan.parties.front() == "boucle";

    // La partie jouee suit l'emplacement (clic, pad, automation) : si la suite ne le joue pas a la position notee, la
    // prochaine partie qui le joue (dans l'ordre de la forme, en repartant du debut) ; aucune : -1.
    int position = positionSuite.load();
    if (boucle)
        position = courantEmp >= 0 ? 0 : -1;
    else if (position < 0 || position >= n || plan.suite[static_cast<size_t> (position)] != courantEmp)
    {
        int trouvee = -1;
        for (int k = 0; k < n && trouvee < 0; ++k)
        {
            const int i = (juce::jmax (0, position) + k) % n;
            if (plan.suite[static_cast<size_t> (i)] == courantEmp)
                trouvee = i;
        }
        position = trouvee;
    }
    positionSuite = position;

    // Enchainer (chef, en lecture, forme de plus d'une partie) : pendant la derniere case du cycle joue, la partie
    // suivante devient la partie jouee ; le chef la compose tout de suite et ses tables portent "auCycle" : le fil audio
    // la prend au retour du cycle et la commence a sa premiere case (SUPPOSE : une partie dure un tour de son cycle). Le
    // drapeau tombe quand le fil audio a pris une de ces tables (ou si on arrete). Un passage ne repart qu'apres une case
    // autre que la derniere : un arret puis une reprise dans la derniere case ne sautent pas la partie.
    const bool actif = choix (pMode, 1) == 0 && pEnchainer->load() > 0.5f && ! boucle && n > 1 && vuLecture.load();
    const int cases = vuCases.load(), c = vuCase.load();
    const bool derniere = cases > 0 && c == cases - 1;
    if (passageDemande && (! actif || vuAdoptionsAuCycle.load() != adoptionsAuPassage))
    {
        passageDemande = false;
        chef().auCycle = false;
    }
    if (! derniere && c >= 0)
        autreCaseVue = true;
    if (actif && derniere && ! passageDemande && autreCaseVue)
    {
        passageDemande = true;
        autreCaseVue = false;
        adoptionsAuPassage = vuAdoptionsAuCycle.load();
        chef().auCycle = true;
        const int suivante = (juce::jmax (0, position) + 1) % n;
        positionSuite = suivante;
        const int emplacement = plan.suite[static_cast<size_t> (suivante)];
        if (emplacement != courantEmp)
        {
            if (auto* param = apvts.getParameter ("emplacement"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (emplacement + 1)));
                param->endChangeGesture();
            }
            synchroniserEmplacement();
        }
        else
        {
            // Meme emplacement (refrain, refrain) : rien a recomposer, la table jouee continue.
            passageDemande = false;
            chef().auCycle = false;
        }
    }
}

// Etape R : l'ordre compte (reglagesDuRole) : Accords (motif, conduite des voix), Basse, Arpege, Melodie.
const char* const PluginProcessor::idsRoles[Partage::nbReglagesRoles] = {
    "motif", "texture",
    "basse_jeu", "basse_approche",
    "arpege_ordre", "arpege_vitesse", "arpege_octaves", "arpege_gate", "arpege_redemarrage",
    "melodie_densite", "melodie_ambitus", "melodie_phrase", "melodie_ornements",
    "batterie_patron", "batterie_basse_kick", "batterie_remplissage",
    // Etape W : les muets des roles (dans l'ordre des roles) et le redemarrage, que les pupitres suivent aussi.
    "muet_basse", "muet_accords", "muet_arpege", "muet_melodie", "muet_batterie", "redemarrage",
    // Etape Y : le gate des accords, que les pupitres suivent et peuvent demander au chef.
    "accords_gate",
    // Etape YB : la vitesse de la batterie.
    "batterie_vitesse",
    // Etape ZM : la melodie.
    "melodie_forme", "melodie_passage", "melodie_silences", "melodie_liees", "melodie_glide"
};

const char* const PluginProcessor::idsMuets[compost_plugin::nbRoles] = { "muet_basse", "muet_accords", "muet_arpege", "muet_melodie",
                                                                         "muet_batterie" };

bool PluginProcessor::muet (int role) const noexcept
{
    return role >= 0 && role < compost_plugin::nbRoles && pMuets[static_cast<size_t> (role)]->load() > 0.5f;
}

int PluginProcessor::porteesVues() const noexcept
{
    const int toutes = (1 << compost_plugin::nbRoles) - 1;
    if (choix (pMode, 1) == 0)
        return portees.load() & toutes;
    // Pupitre : les portees du chef, et toujours la sienne (il la joue, meme retiree du chef : elle est alors muette).
    const int duChef = partage().meneur.load() != 0 && partage().rolesPublies.load() ? partage().portees.load() : toutes;
    return (duChef | (1 << roleDeLaPiste())) & toutes;
}

int PluginProcessor::porteesAffichees() const noexcept
{
    if (choix (pMode, 1) == 0)
        return porteesVues();
    return (1 << roleDeLaPiste()) & ((1 << compost_plugin::nbRoles) - 1);
}

void PluginProcessor::poserPortee (int role, bool posee)
{
    if (role < 0 || role >= compost_plugin::nbRoles)
        return;
    const int bit = 1 << role;
    if (auto* param = apvts.getParameter (idsMuets[role]); param != nullptr && (param->getValue() > 0.5f) == posee)
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (posee ? 0.0f : 1.0f);
        param->endChangeGesture();
    }
    portees = posee ? (portees.load() | bit) : (portees.load() & ~bit); // apres le muet : retiree = muette
}

int PluginProcessor::reglagesDuRole (int partie, int (&rangs)[reglagesParRoleMax]) noexcept
{
    static constexpr int basse[] = { 2, 3 };
    static constexpr int arpege[] = { 4, 5, 6, 7, 8 };
    static constexpr int melodie[] = { 9, 10, 11, 12, 24, 25, 26, 27, 28 };
    static constexpr int batterie[] = { 13, 14, 15, 23 };
    static constexpr int accords[] = { 0, 1, 22 };
    const auto copier = [&rangs] (const auto& liste)
    {
        int n = 0;
        for (const int r : liste)
            rangs[n++] = r;
        return n;
    };
    switch (partie)
    {
        case compost_plugin::partieBasse: return copier (basse);
        case compost_plugin::partieArpege: return copier (arpege);
        case compost_plugin::partieMelodie: return copier (melodie);
        case compost_plugin::partieBatterie: return copier (batterie);
        default: return copier (accords);
    }
}

void PluginProcessor::synchroniserRoles()
{
    if (chargement.load())
        return;
    auto& commun = partage();
    const auto differe = [] (float a, float b) { return std::abs (a - b) > 1.0e-4f; };
    const auto ecrire = [this] (int i, float v, bool geste)
    {
        if (auto* param = apvts.getParameter (idsRoles[i]))
        {
            if (geste)
                param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (v));
            if (geste)
                param->endChangeGesture();
        }
    };

    if (choix (pMode, 1) == 0)
    {
        // Chef : seul le meneur (celui que suivent les pupitres) publie et applique les demandes.
        miroirPret = false;
        // Etape W : un role qui rejoue (muet leve par un pupitre ou une automation) retrouve sa portee : une portee
        // retiree est toujours celle d'un role muet.
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (! muet (r) && (portees.load() & (1 << r)) == 0)
                portees = portees.load() | (1 << r);
        if (commun.meneur.load() != identifiant)
        {
            etaitMeneur = false;
            return;
        }
        if (! etaitMeneur)
        {
            // Nouveau meneur : les demandes deposees avant lui ne valent plus.
            for (int i = 0; i < Partage::nbReglagesRoles; ++i)
            {
                demandesVues[i] = commun.numerosDemandes[i].load();
                commun.numerosAppliques[i].store (demandesVues[i]);
            }
            etaitMeneur = true;
        }
        for (int i = 0; i < Partage::nbReglagesRoles; ++i)
        {
            if (const auto n = commun.numerosDemandes[i].load(); n != demandesVues[i])
            {
                demandesVues[i] = n;
                ecrire (i, commun.demandes[i].load(), true); // un geste complet, comme une automation
                commun.numerosAppliques[i].store (n);
            }
            commun.roles[i].store (apvts.getRawParameterValue (idsRoles[i])->load());
        }
        commun.portees.store (portees.load());
        commun.rolesPublies = true;
        return;
    }

    // Pupitre : miroir des reglages du meneur ; un changement fait ici part au chef. Un rappel d'emplacement ou un etat
    // relu sur le pupitre n'est pas un geste : le pupitre se recale sur le chef sans rien lui envoyer.
    etaitMeneur = false;
    if (const int e = emplacementCourant(); e != emplacementRoles || rolesARecaler.exchange (false) || enApplication.load())
    {
        emplacementRoles = e;
        miroirPret = false;
    }
    if (commun.meneur.load() == 0 || ! commun.rolesPublies.load())
    {
        miroirPret = false;
        return;
    }
    for (int i = 0; i < Partage::nbReglagesRoles; ++i)
    {
        const float local = apvts.getRawParameterValue (idsRoles[i])->load();
        if (miroirPret && differe (local, miroirVu[i]))
        {
            // Change ici (interface, automation du pupitre) : la demande part au chef, dernier geste gagnant.
            commun.demandes[i].store (local);
            envoyees[i] = commun.numerosDemandes[i].fetch_add (1) + 1;
            if (envoyees[i] == 0)
                envoyees[i] = 1;
            miroirVu[i] = local;
            continue;
        }
        if (envoyees[i] != 0)
        {
            // Demande pas encore appliquee par le chef : on garde la valeur d'ici (sinon elle reviendrait en arriere).
            if (static_cast<std::int32_t> (commun.numerosAppliques[i].load() - envoyees[i]) < 0)
                continue;
            envoyees[i] = 0;
        }
        const float duChef = commun.roles[i].load();
        if (differe (local, duChef))
            ecrire (i, duChef, false);
        miroirVu[i] = duChef;
    }
    miroirPret = true;
}

void PluginProcessor::synchroniserPartie()
{
    if (chargement.load())
        return;
    const int r = choix (pRole, 1), p = choix (pPartie, compost_plugin::nbParties - 1);
    const auto poser = [this] (const char* id, int valeur)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (valeur)));
            param->endChangeGesture();
        }
    };
    const int b = choix (pBatterie, 1);
    if (roleVu < 0 || partieVue < 0)
    {
        roleVu = r; // premiere fois, ou apres un etat relu : rien n'a bouge
        partieVue = p;
        batterieVue = b;
        return;
    }
    // Etape V : "partie" ou "role" qui bougent (menu Role du device Max, automation) eteignent "batterie" : dernier geste
    // gagnant. Allumer "batterie" ne touche pas a "partie" (la piste y revient quand on l'eteint).
    if ((r != roleVu || p != partieVue) && b == 1 && b == batterieVue)
    {
        if (auto* param = apvts.getParameter ("batterie"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (0.0f);
            param->endChangeGesture();
        }
        batterieVue = 0;
    }
    else
        batterieVue = b;
    if (r != roleVu)
    {
        // "role" a bouge (ancien device Max, automation d'un Set 0.1.0) : il fait foi.
        roleVu = r;
        partieVue = r;
        if (p != r)
            poser ("partie", r);
    }
    else if (p != partieVue)
    {
        partieVue = p;
        if (p <= compost_plugin::partieAccords && r != p)
        {
            roleVu = p;
            poser ("role", p);
        }
    }
}

//==============================================================================
void PluginProcessor::voixOn (int canal, int hauteur, int velocite) noexcept
{
    if (canal == compost_plugin::canalBatterie)
    {
        tambourOn (hauteur, velocite); // numeros General MIDI, pas des hauteurs : la petite batterie (etape W)
        return;
    }
    Voix* cible = &voix[0];
    for (auto& v : voix)
    {
        if (v.libre)
        {
            cible = &v;
            break;
        }
        if (v.enveloppe < cible->enveloppe)
            cible = &v; // toutes prises : on reprend la plus faible
    }
    cible->libre = false;
    cible->tenue = true;
    cible->attaque = true;
    cible->canal = canal;
    cible->hauteur = hauteur;
    cible->phase = 0.0;
    cible->increment = 440.0 * std::pow (2.0, (hauteur - 69) / 12.0) / frequence;
    cible->niveau = 0.17f * static_cast<float> (velocite) / 127.0f; // -12 dBFS au plus par voix, harmoniques comprises
}

void PluginProcessor::tambourOn (int note, int velocite) noexcept
{
    // Une frappe = une voix a duree fixe (pas de note-off). Un ton (sinus qui glisse) et un bruit filtre, chacun avec sa
    // chute : kick, caisse claire, clap, cercle, charleys, toms, cymbales (carte General MIDI, PALIER-4.md 7.1).
    // Le charley ferme ou au pied coupe le charley ouvert, comme sur un vrai.
    if (note == 42 || note == 44)
        for (auto& t : tambours)
            if (t.actif && t.note == 46)
                t.coefBruit = juce::jmin (t.coefBruit, coefRelache);
    Tambour* cible = &tambours[0];
    for (auto& t : tambours)
    {
        if (! t.actif)
        {
            cible = &t;
            break;
        }
        if (t.ton + t.bruit < cible->ton + cible->bruit)
            cible = &t; // toutes prises : on reprend la plus faible
    }
    const auto chute = [this] (double secondes) { return static_cast<float> (std::exp (-1.0 / (secondes * frequence))); };
    const auto ton = [&] (double hz, double hzFin, double glisseSecondes, double chuteSecondes, float niveau)
    {
        cible->frequence = hz / frequence;
        cible->frequenceFin = hzFin / frequence;
        cible->glisse = chute (glisseSecondes);
        cible->coefTon = chute (chuteSecondes);
        cible->niveauTon = niveau;
        cible->ton = 1.0f;
    };
    // "coupure" : le bruit est prive de ce qui est sous cette frequence (0 : bruit entier).
    const auto bruit = [&] (double chuteSecondes, float niveau, double coupure)
    {
        cible->coefBruit = chute (chuteSecondes);
        cible->niveauBruit = niveau;
        cible->passeHaut = coupure > 0.0 ? static_cast<float> (1.0 - std::exp (-6.283185307179586 * juce::jmin (coupure, 0.45 * frequence) / frequence)) : 0.0f;
        cible->bruit = 1.0f;
    };
    *cible = {};
    cible->actif = true;
    cible->note = note;
    cible->graine = 0x9e3779b9u ^ (static_cast<std::uint32_t> (note) * 2654435761u); // semee par la note : rendu deterministe
    switch (note)
    {
        case 35: case 36: ton (130.0, 48.0, 0.035, 0.16, 0.50f); bruit (0.004, 0.10f, 0.0); break;          // kick
        case 38: case 40: ton (210.0, 170.0, 0.03, 0.07, 0.22f); bruit (0.10, 0.30f, 1500.0); break;        // caisse claire
        case 39: bruit (0.09, 0.32f, 1000.0); break;                                                        // clap
        case 37: ton (820.0, 780.0, 0.01, 0.018, 0.22f); bruit (0.012, 0.12f, 2000.0); break;               // cercle
        case 42: case 44: bruit (0.028, 0.22f, 7000.0); break;                                              // charley ferme, au pied
        case 46: bruit (0.20, 0.22f, 7000.0); break;                                                        // charley ouvert
        case 49: case 57: bruit (0.45, 0.24f, 5000.0); break;                                               // crash
        case 51: case 59: ton (3100.0, 3100.0, 0.01, 0.12, 0.03f); bruit (0.22, 0.13f, 6000.0); break;      // ride
        case 41: case 43: case 45: case 47: case 48: case 50:                                               // toms, du grave a l'aigu
        {
            const double hz = 80.0 * std::pow (2.0, (note - 41) / 12.0);
            ton (hz * 1.5, hz, 0.04, 0.17, 0.38f);
            bruit (0.01, 0.06f, 400.0);
            break;
        }
        default: ton (900.0, 900.0, 0.01, 0.03, 0.10f); bruit (0.04, 0.12f, 4000.0); break;                 // autres percussions
    }
    // 0,7 : kick, crash et charley ensemble restent sous la pleine echelle avec l'Ecoute a 100 %.
    const float force = 0.7f * static_cast<float> (juce::jlimit (1, 127, velocite)) / 127.0f;
    cible->niveauTon *= force;
    cible->niveauBruit *= force;
}

void PluginProcessor::voixOff (int canal, int hauteur) noexcept
{
    for (auto& v : voix)
        if (! v.libre && v.tenue && v.canal == canal && v.hauteur == hauteur)
            v.tenue = false;
}

void PluginProcessor::toutCouper (int echantillon) noexcept
{
    for (auto& a : actives)
    {
        if (! a.tenue)
            continue;
        a.tenue = false;
        sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
    }
    vuCase = -1;
}

void PluginProcessor::adopter() noexcept
{
    tableJouee = tableRecue;
    if (tableJouee.auCycle)
        vuAdoptionsAuCycle.fetch_add (1); // etape X : la partie suivante est prise (la minuterie baisse le drapeau)
    compost_plugin::completerMotif (tableJouee);
    longueurCase = tableJouee.cases > 0 ? compost_plugin::noiresParCase (tableJouee, mesureNoires) : mesureNoires;
    if (! (longueurCase > 1.0e-3))
        longueurCase = mesureNoires;
}

void PluginProcessor::bornesAccord (std::int64_t indice, double& debutAccord, double& finAccord) const noexcept
{
    const int cases = tableJouee.cases;
    const int k = cases > 0 ? static_cast<int> (((indice % cases) + cases) % cases) : 0;
    debutAccord = origine + static_cast<double> (indice - compost_plugin::suiteDe (tableJouee, k)) * longueurCase;
    finAccord = debutAccord + static_cast<double> (compost_plugin::longueurDe (tableJouee, k)) * longueurCase;
}

bool PluginProcessor::prochaineFrappe (double& date) const noexcept
{
    // La prochaine frappe du motif dans la case courante (curseur repFrappe, indiceFrappe), si elle tombe avant sa fin.
    // Etape Y : le motif de la case, lu depuis le debut de son accord (qui peut commencer quelques cases avant).
    const int cases = tableJouee.cases;
    if (cases <= 0 || caseCourante < 0)
        return false;
    const auto m = compost_plugin::motifDeCase (tableJouee, static_cast<int> (caseCourante % cases));
    const int n = m.n;
    if (n == 0)
        return false;
    double debutAccord = 0.0, finAccord = 0.0;
    bornesAccord (caseCourante, debutAccord, finAccord);
    const double fin = origine + static_cast<double> (caseCourante + 1) * longueurCase;
    const double l = m.noires > 0.0 ? m.noires : finAccord - debutAccord;
    const int rep = repFrappe + (indiceFrappe >= n ? 1 : 0);
    const int i = indiceFrappe >= n ? 0 : indiceFrappe;
    date = debutAccord + rep * l + m.frappes[i].debut * l;
    return date < fin - epsilonNoires;
}

void PluginProcessor::finir (double date, int echantillon) noexcept
{
    for (auto& a : actives)
        if (a.tenue && a.fin <= date + epsilonNoires)
        {
            a.tenue = false;
            sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
        }
}

void PluginProcessor::frapper (const Attaque* attaques, int n, double date, int echantillon) noexcept
{
    // Les notes de ces attaques : par role joue, les voix de la table, une seule par canal et hauteur (comme
    // compost::rythmer : la plus longue, la plus forte, "entiere" de la premiere).
    struct Cible { int canal, hauteur, velocite; double fin; bool entiere; bool faite; };
    Cible cibles[compost_plugin::voixTable * 2];
    int nc = 0;
    const int cases = tableJouee.cases;
    if (caseCourante >= 0 && cases > 0 && cases <= compost_plugin::casesMax)
    {
        const int c = static_cast<int> (((caseCourante % cases) + cases) % cases);
        for (int r : { roleBasse, roleAccords })
        {
            if (! joueTout && r != roleJoue)
                continue;
            if (muetAudio (r))
                continue; // role muet (etape W) : rien n'attaque, ce qui finit s'arrete quand meme (plus bas)
            if (r == roleBasse && tableJouee.nbBasse > 0)
                continue; // basse posee (etape N) : la ligne de basse joue a la place de la voix grave
            const int premiere = r == roleBasse ? 0 : 1;
            const int derniere = r == roleBasse ? 0 : compost_plugin::voixTable - 1;
            const int reference = r == roleBasse ? velociteBasse : velociteAccords;
            for (int v = premiere; v <= derniere; ++v)
                for (int k = 0; k < n; ++k)
                {
                    if ((attaques[k].voix & (1u << static_cast<unsigned> (v))) == 0)
                        continue;
                    const int h = juce::jlimit (0, 127, tableJouee.hauteurs[c][v]);
                    const int vel = juce::jlimit (1, 127, reference * attaques[k].force / compost::forceAttaque);
                    int j = 0;
                    while (j < nc && ! (cibles[j].canal == r + 1 && cibles[j].hauteur == h))
                        ++j;
                    if (j < nc)
                    {
                        cibles[j].fin = juce::jmax (cibles[j].fin, attaques[k].fin);
                        cibles[j].velocite = juce::jmax (cibles[j].velocite, vel);
                    }
                    else if (nc < static_cast<int> (std::size (cibles)))
                        cibles[nc++] = { r + 1, h, vel, attaques[k].fin, attaques[k].entiere, false };
                }
        }
    }

    // Ce qui finit a cette date s'arrete, sauf une note commune tenue (regle motif-notes-communes : deux notes plaquees
    // entieres, reglage "Tenues") qui se prolonge. Les note-off avant les note-on, au meme echantillon.
    // La basse (canal 1) a son reglage depuis l'etape WB.
    const bool tenirAccords = choix (pCommunes, 1) == 0;
    const bool tenirBasse = choix (pCommunesBasse, 1) == 0;
    for (auto& a : actives)
    {
        if (! a.tenue || a.fin > date + epsilonNoires)
            continue;
        bool prolongee = false;
        const bool tenir = a.canal == roleBasse + 1 ? tenirBasse : tenirAccords;
        if (tenir && a.entiere)
            for (int i = 0; i < nc && ! prolongee; ++i)
                if (! cibles[i].faite && cibles[i].entiere && cibles[i].canal == a.canal && cibles[i].hauteur == a.hauteur)
                {
                    a.fin = cibles[i].fin;
                    cibles[i].faite = prolongee = true;
                }
        if (! prolongee)
        {
            a.tenue = false;
            sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
        }
    }
    for (int i = 0; i < nc; ++i)
    {
        if (cibles[i].faite)
            continue;
        // Rejouee alors qu'elle sonne encore : la precedente s'arrete au meme echantillon.
        for (auto& a : actives)
            if (a.tenue && a.canal == cibles[i].canal && a.hauteur == cibles[i].hauteur)
            {
                a.tenue = false;
                sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
            }
        // Une ecoute fait deja sonner cette note : la lecture la reprend a son compte, sans second note-on (le note-off
        // viendra de la lecture).
        bool reprise = false;
        for (auto& e : ecoute)
            if (e.sonne && e.canal == cibles[i].canal && e.hauteur == cibles[i].hauteur)
            {
                e.sonne = false;
                reprise = true;
            }
        for (auto& a : actives)
        {
            if (a.tenue)
                continue;
            a = { true, cibles[i].canal, cibles[i].hauteur, cibles[i].fin, cibles[i].entiere };
            if (! reprise)
                sortieMidi.addEvent (juce::MidiMessage::noteOn (a.canal, a.hauteur, static_cast<juce::uint8> (cibles[i].velocite)), echantillon);
            break; // table pleine (impossible : 8 notes au plus) : la note n'est pas jouee plutot que sans note-off
        }
    }
}

int PluginProcessor::lignesAJouer (int (&dest)[lignesMax]) const noexcept
{
    int n = 0;
    if (tableJouee.cases <= 0 || tableJouee.cases > compost_plugin::casesMax)
        return 0;
    // Un role muet (etape W) ne joue pas sa ligne. Etape AA (question 9 du 05/12, SUPPOSE a) : "Tous les roles" joue la
    // ligne de chaque role pose (basse, arpege, melodie, batterie) en plus des accords, chacune sur son canal.
    const auto ajouter = [&] (int role, int partie, int nb)
    {
        if (nb > 0 && ! muetAudio (role) && n < lignesMax)
            dest[n++] = partie;
    };
    if (joueTout)
    {
        ajouter (roleBasse, compost_plugin::partieBasse, tableJouee.nbBasse);
        ajouter (roleArpege, compost_plugin::partieArpege, tableJouee.nbArpege);
        ajouter (roleMelodie, compost_plugin::partieMelodie, tableJouee.nbMelodie);
        ajouter (roleBatterie, compost_plugin::partieBatterie, tableJouee.nbBatterie);
        return n;
    }
    switch (roleJoue)
    {
        case roleBasse: ajouter (roleBasse, compost_plugin::partieBasse, tableJouee.nbBasse); break;
        case roleArpege: ajouter (roleArpege, compost_plugin::partieArpege, tableJouee.nbArpege); break;
        case roleMelodie: ajouter (roleMelodie, compost_plugin::partieMelodie, tableJouee.nbMelodie); break;
        case roleBatterie: ajouter (roleBatterie, compost_plugin::partieBatterie, tableJouee.nbBatterie); break;
        default: break;
    }
    return n;
}

void PluginProcessor::placerLigne (double date) noexcept
{
    nbLignes = lignesAJouer (lignesJouees);
    const double cycle = tableJouee.cases * longueurCase;
    for (int l = 0; l < nbLignes; ++l)
    {
        int n = 0;
        const auto* notes = compost_plugin::ligneDe (tableJouee, lignesJouees[l], n);
        auto& tour = toursLigne[l];
        auto& indice = indicesLigne[l];
        tour = static_cast<std::int64_t> (std::floor ((date - origine) / cycle + epsilonNoires));
        indice = 0;
        const double debutTour = origine + static_cast<double> (tour) * cycle;
        while (indice < n && debutTour + (notes[indice].debut * longueurCase) < date - epsilonNoires)
            ++indice;
    }
}

bool PluginProcessor::prochaineNoteLigne (double& date, int& quelle) const noexcept
{
    // La plus proche des notes a venir des lignes jouees ; a egalite, la premiere ligne (ordre fixe : deterministe).
    bool trouvee = false;
    const double cycle = tableJouee.cases * longueurCase;
    if (! (cycle > epsilonNoires))
        return false;
    for (int l = 0; l < nbLignes; ++l)
    {
        int n = 0;
        const auto* notes = compost_plugin::ligneDe (tableJouee, lignesJouees[l], n);
        if (n == 0)
            continue;
        // Une note qui commence au-dela du cycle (table calculee pour une autre mesure) est sautee : la suivante est
        // celle du tour suivant.
        std::int64_t tour = toursLigne[l];
        int i = indicesLigne[l];
        if (i >= n || (notes[i].debut * longueurCase) >= cycle - epsilonNoires)
        {
            ++tour;
            i = 0;
            if ((notes[0].debut * longueurCase) >= cycle - epsilonNoires)
                continue;
        }
        const double d = origine + static_cast<double> (tour) * cycle + (notes[i].debut * longueurCase);
        if (! trouvee || d < date - epsilonNoires)
        {
            date = d;
            quelle = l;
            trouvee = true;
        }
    }
    return trouvee;
}

void PluginProcessor::attaquerLigne (int canal, int hauteur, int velocite, double fin, int echantillon) noexcept
{
    // Rejouee alors qu'elle sonne encore : la precedente s'arrete au meme echantillon.
    for (auto& a : actives)
        if (a.tenue && a.canal == canal && a.hauteur == hauteur)
        {
            a.tenue = false;
            sortieMidi.addEvent (juce::MidiMessage::noteOff (canal, hauteur), echantillon);
        }
    Active* place = nullptr;
    for (auto& a : actives)
        if (! a.tenue)
        {
            place = &a;
            break;
        }
    if (place == nullptr)
        return; // table pleine : la note n'est pas jouee plutot que sans note-off (une ecoute garde la sienne)
    bool reprise = false; // une ecoute la fait deja sonner : la lecture la reprend, sans second note-on
    for (auto& e : ecoute)
        if (e.sonne && e.canal == canal && e.hauteur == hauteur)
        {
            e.sonne = false;
            reprise = true;
        }
    *place = { true, canal, hauteur, fin, false };
    if (! reprise)
        sortieMidi.addEvent (juce::MidiMessage::noteOn (canal, hauteur, static_cast<juce::uint8> (velocite)), echantillon);
}

void PluginProcessor::jouerNoteLigne (double date, int echantillon, int quelle) noexcept
{
    // La note du curseur de la ligne "quelle" (prochaineNoteLigne vient de la dater a "date") : ce qui finit a cette date
    // s'arrete, puis elle attaque, et le curseur passe a la suivante.
    finir (date, echantillon);
    if (quelle < 0 || quelle >= nbLignes)
        return;
    const int ligne = lignesJouees[quelle];
    auto& tour = toursLigne[quelle];
    auto& indice = indicesLigne[quelle];
    int n = 0;
    const auto* notes = compost_plugin::ligneDe (tableJouee, ligne, n);
    const double cycle = tableJouee.cases * longueurCase;
    if (indice >= n || (notes[indice].debut * longueurCase) >= cycle - epsilonNoires)
    {
        ++tour;
        indice = 0;
    }
    if (n == 0)
        return;
    const auto& note = notes[indice];
    ++indice;
    const double fin = origine + static_cast<double> (tour) * cycle + juce::jmin (note.fin * longueurCase, cycle);
    if (fin <= date + epsilonNoires || note.hauteur < 0 || note.hauteur > 127)
        return;
    attaquerLigne (canalDeLigne (ligne), note.hauteur, velociteLigne (ligne, note.force), fin, echantillon);
}

void PluginProcessor::reprendreLigne (double date, int echantillon) noexcept
{
    // Depart, saut, nouvelle table : les notes des lignes commencees avant "date" et qui sonnent encore attaquent
    // tout de suite (comme l'accord en cours), puis chaque curseur va a la premiere note a venir.
    placerLigne (date);
    const double cycle = tableJouee.cases * longueurCase;
    for (int l = 0; l < nbLignes; ++l)
    {
        const int ligne = lignesJouees[l];
        if (ligne == compost_plugin::partieBatterie)
            continue; // une frappe de batterie ne se reprend pas en route (elle sonnerait a cote du temps) : la suivante attaque
        int n = 0;
        const auto* notes = compost_plugin::ligneDe (tableJouee, ligne, n);
        const double debutTour = origine + static_cast<double> (toursLigne[l]) * cycle;
        for (int i = 0; i < indicesLigne[l]; ++i)
        {
            const double fin = debutTour + juce::jmin ((notes[i].fin * longueurCase), cycle);
            if (fin > date + epsilonNoires && notes[i].hauteur >= 0 && notes[i].hauteur <= 127)
                attaquerLigne (canalDeLigne (ligne), notes[i].hauteur, velociteLigne (ligne, notes[i].force), fin, echantillon);
        }
    }
}

void PluginProcessor::entrerCase (std::int64_t indice, double date, int echantillon, bool continuer) noexcept
{
    // Entree dans la case "indice" a la date "date" (son debut, ou plus loin : depart, saut, nouvelle table). Les frappes
    // du motif qui commencent a cette date attaquent ; celles qui ont commence avant et sonnent encore aussi (un accord
    // plaque entendu des le depart, comme avant les motifs) ; le curseur passe a la suivante.
    caseCourante = indice;
    repFrappe = 0;
    indiceFrappe = 0;
    Attaque attaques[attaquesMax];
    int n = 0;
    const int cases = tableJouee.cases;
    if (indice < 0 || cases <= 0 || cases > compost_plugin::casesMax)
    {
        vuCase = -1;
        frapper (attaques, 0, date, echantillon); // ce qui finit s'arrete
        return;
    }
    vuCase = static_cast<int> (((indice % cases) + cases) % cases);
    vuCases = cases;
    // Etape Y : l'accord peut avoir commence quelques cases avant (suite) et finir quelques cases apres. En passant d'une
    // case a la suivante dans un meme accord, ce qui sonne deja continue (pas de nouvelle attaque).
    const double debutCase = origine + static_cast<double> (indice) * longueurCase;
    double debut = 0.0, fin = 0.0;
    bornesAccord (indice, debut, fin);
    const bool dansLaSuite = continuer && compost_plugin::suiteDe (tableJouee, vuCase) > 0;
    const auto m = compost_plugin::motifDeCase (tableJouee, vuCase);
    if (m.basseTenue && ! dansLaSuite)
        attaques[n++] = { 1u, fin, compost::forceAttaque, true };
    const int nf = m.n;
    const double l = m.noires > 0.0 ? m.noires : fin - debut;
    double d = 0.0;
    for (int garde = 0; garde < 4096 && n < attaquesMax && prochaineFrappe (d) && d <= date + epsilonNoires; ++garde)
    {
        if (indiceFrappe >= nf)
        {
            ++repFrappe;
            indiceFrappe = 0;
        }
        const auto& f = m.frappes[indiceFrappe];
        const double finFrappe = juce::jmin (debut + repFrappe * l + f.fin * l, fin);
        if (finFrappe > date + epsilonNoires && ! (dansLaSuite && d < debutCase - epsilonNoires))
            attaques[n++] = { f.voix, finFrappe, f.force, d <= debut + epsilonNoires && finFrappe >= fin - epsilonNoires };
        ++indiceFrappe;
    }
    frapper (attaques, n, date, echantillon);
}

void PluginProcessor::ecouter (const int (&hauteurs)[compost_plugin::voixTable]) noexcept
{
    const juce::SpinLock::ScopedLockType v (verrouEcoute);
    for (int k = 0; k < compost_plugin::voixTable; ++k)
    {
        demandeEcoute.hauteurs[k] = juce::jlimit (0, 127, hauteurs[k]);
        demandeEcoute.seule[k] = false;
    }
    demandeEcoute.noteSeule = false;
    demandeEcoute.nbSuite = 0;
    ++demandeEcoute.numero;
}

void PluginProcessor::ecouterNote (int voix, int hauteur) noexcept
{
    if (voix < 0 || voix >= compost_plugin::voixTable)
        return;
    const juce::SpinLock::ScopedLockType v (verrouEcoute);
    for (int k = 0; k < compost_plugin::voixTable; ++k)
    {
        demandeEcoute.hauteurs[k] = juce::jlimit (0, 127, hauteur);
        demandeEcoute.seule[k] = k == voix;
    }
    demandeEcoute.noteSeule = true;
    demandeEcoute.nbSuite = 0;
    ++demandeEcoute.numero;
}

bool PluginProcessor::ecouterProgression (const std::vector<std::string>& cases)
{
    auto r = reglagesParametres();
    if (cases.empty() || cases.size() > static_cast<size_t> (compost_plugin::accordsMax))
        return false;
    DemandeEcoute d;
    for (size_t i = 0; i < cases.size(); ++i)
        if (! compost_plugin::dispositionEcoute (compost_plugin::baseEmbarquee(), r, cases[i], d.suite[i]))
            return false;
    d.nbSuite = static_cast<int> (cases.size());
    const juce::SpinLock::ScopedLockType v (verrouEcoute);
    const auto numero = demandeEcoute.numero + 1;
    demandeEcoute = d;
    demandeEcoute.numero = numero;
    return true;
}

bool PluginProcessor::ecouterChiffrage (const juce::String& chiffrage)
{
    compost_plugin::Reglages r;
    reglagesDuChef (r);
    r.gamme = choix (pGamme, compost_plugin::nbModes - 1);
    r.tonique = choix (pTonique, 11);
    int h[compost_plugin::voixTable] {};
    if (! compost_plugin::dispositionEcoute (compost_plugin::baseEmbarquee(), r, chiffrage.toStdString(), h))
        return false;
    ecouter (h);
    return true;
}

void PluginProcessor::oublierEcoute() noexcept
{
    // Une demande faite pendant le contournement (ou avant prepareToPlay) ne sonne pas plus tard.
    const juce::SpinLock::ScopedTryLockType v (verrouEcoute);
    if (v.isLocked())
        ecouteVue = demandeEcoute.numero;
}

bool PluginProcessor::lectureFaitSonner (int canal, int hauteur) const noexcept
{
    for (const auto& a : actives)
        if (a.tenue && a.canal == canal && a.hauteur == hauteur)
            return true;
    return false;
}

void PluginProcessor::couperEcoute (int echantillon) noexcept
{
    for (auto& n : ecoute)
    {
        if (n.sonne && ! lectureFaitSonner (n.canal, n.hauteur))
            sortieMidi.addEvent (juce::MidiMessage::noteOff (n.canal, n.hauteur), echantillon);
        n.sonne = false;
    }
    resteEcoute = 0;
}

void PluginProcessor::attaquerEcoute (int echantillon) noexcept
{
    const auto& d = ecouteJouee;
    for (int v = 0; v < compost_plugin::voixTable; ++v)
    {
        int role = v == 0 ? roleBasse : roleAccords;
        // Un arpege ecoute les notes qu'il arpege (les voix du haut), sur son canal ; une melodie n'a rien a ecouter.
        if (! d.noteSeule && ! joueTout && roleJoue == roleArpege && v > 0)
            role = roleArpege;
        if (d.noteSeule ? ! d.seule[v] : (! joueTout && role != roleJoue))
            continue;
        const int canal = role + 1;
        const int h = d.nbSuite > 0 ? d.suite[juce::jlimit (0, compost_plugin::accordsMax - 1, accordEcoute)][v] : d.hauteurs[v];
        bool deja = lectureFaitSonner (canal, h);
        for (const auto& n : ecoute)
            deja = deja || (n.sonne && n.canal == canal && n.hauteur == h);
        if (deja)
            continue;
        ecoute[v] = { canal, h, true };
        sortieMidi.addEvent (juce::MidiMessage::noteOn (canal, h, static_cast<juce::uint8> (velociteDe (role))),
                             echantillon);
    }
}

void PluginProcessor::jouerEcoute (int numSamples) noexcept
{
    // Une nouvelle demande : la precedente s'arrete, la nouvelle attaque au debut du bloc. Verrou pris : on verra la
    // demande au bloc suivant.
    bool nouvelle = false;
    {
        const juce::SpinLock::ScopedTryLockType v (verrouEcoute);
        if (v.isLocked() && demandeEcoute.numero != ecouteVue)
        {
            ecouteJouee = demandeEcoute;
            ecouteVue = ecouteJouee.numero;
            nouvelle = true;
        }
    }
    const auto duree = [this]
    {
        const double s = ecouteJouee.nbSuite > 0 ? dureeEcouteAccord : dureeEcoute;
        return juce::jmax<std::int64_t> (1, static_cast<std::int64_t> (s * frequence));
    };
    if (nouvelle)
    {
        couperEcoute (0);
        ecouteJouee.nbSuite = juce::jlimit (0, compost_plugin::accordsMax, ecouteJouee.nbSuite);
        accordEcoute = 0;
        attaquerEcoute (0);
        resteEcoute = duree();
    }
    // "resteEcoute" : echantillons de l'accord en cours a partir de "pos". Une progression enchaine ses accords, au
    // besoin plusieurs dans le meme bloc.
    int pos = 0;
    while (resteEcoute > 0)
    {
        const std::int64_t dispo = numSamples - pos;
        if (resteEcoute > dispo)
        {
            resteEcoute -= dispo;
            return;
        }
        pos += static_cast<int> (resteEcoute);
        const int ech = juce::jlimit (0, juce::jmax (0, numSamples - 1), pos);
        couperEcoute (ech); // resteEcoute = 0
        if (ecouteJouee.nbSuite > 0 && ++accordEcoute < ecouteJouee.nbSuite)
        {
            attaquerEcoute (ech);
            resteEcoute = duree();
        }
    }
}

void PluginProcessor::rendreTemoin (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numChannels == 0)
        return;

    temoin.setTarget (pTemoin->load() * 0.01f);
    auto* gauche = buffer.getWritePointer (0);
    constexpr double deuxPi = 6.283185307179586;

    auto evenement = sortieMidi.cbegin();
    const auto fin = sortieMidi.cend();

    for (int i = 0; i < numSamples; ++i)
    {
        for (; evenement != fin && (*evenement).samplePosition <= i; ++evenement)
        {
            const auto m = (*evenement).getMessage();
            if (m.isNoteOn())
                voixOn (m.getChannel(), m.getNoteNumber(), m.getVelocity());
            else if (m.isNoteOff())
                voixOff (m.getChannel(), m.getNoteNumber());
        }

        float somme = 0.0f;
        for (auto& v : voix)
        {
            if (v.libre)
                continue;
            if (v.attaque)
            {
                v.enveloppe = 1.0f + (v.enveloppe - 1.0f) * coefAttaque;
                if (v.enveloppe > 0.99f)
                    v.attaque = false;
            }
            else
            {
                v.enveloppe *= v.tenue ? coefTenue : coefRelache;
                if (v.enveloppe < 1.0e-5f)
                {
                    v.libre = true;
                    v.enveloppe = 0.0f;
                    continue;
                }
            }
            const double a = deuxPi * v.phase;
            somme += v.niveau * v.enveloppe
                     * static_cast<float> (std::sin (a) + 0.3 * std::sin (2.0 * a) + 0.15 * std::sin (3.0 * a));
            v.phase += v.increment;
            if (v.phase >= 1.0)
                v.phase -= 1.0;
        }
        for (auto& t : tambours)
        {
            if (! t.actif)
                continue;
            float x = 0.0f;
            if (t.ton > 1.0e-5f)
            {
                x += t.niveauTon * t.ton * static_cast<float> (std::sin (deuxPi * t.phase));
                t.phase += t.frequence;
                if (t.phase >= 1.0)
                    t.phase -= 1.0;
                t.frequence = t.frequenceFin + (t.frequence - t.frequenceFin) * static_cast<double> (t.glisse);
                t.ton *= t.coefTon;
            }
            if (t.bruit > 1.0e-5f)
            {
                t.graine ^= t.graine << 13; // xorshift32 : bruit blanc seme, sans allocation
                t.graine ^= t.graine >> 17;
                t.graine ^= t.graine << 5;
                const float blanc = static_cast<float> (t.graine) * (2.0f / 4294967295.0f) - 1.0f;
                t.grave += (blanc - t.grave) * t.passeHaut; // passe-bas a un pole, retire du bruit : il reste l'aigu
                x += t.niveauBruit * t.bruit * (t.passeHaut > 0.0f ? blanc - t.grave : blanc);
                t.bruit *= t.coefBruit;
            }
            if (t.ton <= 1.0e-5f && t.bruit <= 1.0e-5f)
                t.actif = false;
            somme += x;
        }
        gauche[i] = juce::jlimit (-1.0f, 1.0f, somme * temoin.next());
    }

    for (int ch = 1; ch < numChannels; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
}

//==============================================================================
void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    sortieMidi.clear();
    toutCouper (0); // contournement : tout ce qui sonne s'arrete ; a la reprise, la lecture repart de la position
    couperEcoute (0);
    oublierEcoute();
    for (auto& v : voix)
        v = {};
    for (auto& t : tambours)
        t = {};
    enLecture = false;
    vuLecture = false;
    notesEntrantes[0] = 0;
    notesEntrantes[1] = 0;
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
    portVirtuel.pousser (sortieMidi, frequence, pPort->load() > 0.5f && ! isNonRealtime());
}

void PluginProcessor::releverEntrees (const juce::MidiBuffer& midi) noexcept
{
    // Fil audio : aucune allocation (MidiMessage de moins de 8 octets), deux atomiques.
    // Octets lus tels quels : aucun MidiMessage construit (un sysex en allouerait un).
    std::uint64_t n[2] = { notesEntrantes[0].load (std::memory_order_relaxed), notesEntrantes[1].load (std::memory_order_relaxed) };
    for (const auto meta : midi)
    {
        if (meta.numBytes < 3)
            continue;
        const int statut = meta.data[0] & 0xf0, d1 = meta.data[1] & 0x7f, d2 = meta.data[2] & 0x7f;
        const auto bit = std::uint64_t { 1 } << (d1 % 64);
        if (statut == 0x90 && d2 > 0)
            n[d1 / 64] |= bit;
        else if (statut == 0x80 || statut == 0x90)
            n[d1 / 64] &= ~bit;
        else if (statut == 0xb0 && (d1 == 120 || d1 == 123))
            n[0] = n[1] = 0;
    }
    notesEntrantes[0].store (n[0], std::memory_order_relaxed);
    notesEntrantes[1].store (n[1], std::memory_order_relaxed);
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    sortieMidi.clear(); // le MIDI entrant n'est pas renvoye : la portee le montre seulement (etape R)
    // Etape AA : en rendu hors temps reel (export), la minuterie qui applique les macros ne suit pas le temps du morceau ;
    // les macros automatisees s'appliquent donc ici, en tete de bloc (sans allocation : copie atomique des plages).
    if (isNonRealtime() && macros != nullptr)
        macros->suivreHorsTempsReel();
    releverEntrees (midi); // un seul releve, bloc vide compris (etape AA)

    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0)
    {
        midi.clear(); // bloc vide (parametres seuls chez certains hotes) : ni la lecture ni la grille ne bougent
        return;
    }
    const bool chef = choix (pMode, 1) == 0;
    declarerChef (chef);
    auto& commun = partage();

    // D'ou vient la table : le chef joue la sienne ; un pupitre celle que diffuse le meneur ; sans chef, rien.
    bool reprise = false;
    const auto meneur = commun.meneur.load();
    const auto voulue = chef ? Source::chef : (meneur != 0 ? Source::diffusion : Source::aucune);
    if (voulue != source)
    {
        source = voulue;
        tableRecue = {}; // numero 0 : la table de la nouvelle source sera copiee
        reprise = true;
    }
    // Copie de taille fixe si une plus recente est publiee (ScopedTryLock, aucun calcul ici).
    if (source == Source::chef)
        compositeur->lire (tableRecue);
    else if (source == Source::diffusion)
        commun.diffusion.lire (tableRecue, meneur);
    vuNumeroTable = tableRecue.numero;
    vuChefPresent = source != Source::aucune;

    // Role ou sortie changes : tout s'arrete et la case en cours repart avec les nouvelles voix.
    // Etape N : le role joue est "partie", sauf quand "role" (ancien device Max, automation d'un Set 0.1.x) vient de
    // bouger seul : il fait foi tout de suite, sur le fil audio (la minuterie ne recopie qu'apres, et pas a l'export
    // hors temps reel). Les deux bougent ensemble (etat relu) : "partie".
    {
        const int roleLu = choix (pRole, 1), partieLue = choix (pPartie, compost_plugin::nbParties - 1);
        const int batterieLue = choix (pBatterie, 1);
        const bool roleBouge = partieLue != partieAudio || roleLu != roleAudio;
        if (partieLue != partieAudio)
            roleEffectif = partieLue;
        else if (roleLu != roleAudio)
            roleEffectif = roleLu;
        // Etape V : "batterie" qui bouge fait foi ; "partie" ou "role" qui bougent seuls (device Max, automation)
        // l'eteignent tout de suite, ici, a la position du bloc (la minuterie ne recale le reglage qu'apres, et pas a
        // l'export hors temps reel : l'export sonne comme l'ecoute).
        if (batterieLue != batterieAudio || etatRelu.exchange (false)) // etat relu : tout bouge ensemble, il fait foi
            batterieEffective = batterieLue == 1;
        else if (roleBouge)
            batterieEffective = false;
        roleAudio = roleLu;
        partieAudio = partieLue;
        batterieAudio = batterieLue;
    }
    // Etape V : la piste joue la batterie quel que soit "partie".
    const int r = batterieEffective ? compost_plugin::partieBatterie : roleEffectif;
    // Etape AA : "Tous les roles" sur une piste qui ne joue pas la batterie (une piste Batterie joue seule, canal 10).
    const bool tous = choix (pSortie, 1) == 1 && r != compost_plugin::partieBatterie;
    if (r != roleJoue || tous != joueTout)
    {
        roleJoue = r;
        joueTout = tous;
        reprise = true;
    }
    // Etape W : les muets des roles. Un role que joue l'instance devient muet ou rejoue : tout s'arrete et la case en
    // cours repart (comme un changement de role), le role muet en moins.
    {
        int muets = 0;
        for (int k = 0; k < compost_plugin::nbRoles; ++k)
            if (pMuets[static_cast<size_t> (k)]->load() > 0.5f)
                muets |= 1 << k;
        const int joues = joueTout ? ((1 << compost_plugin::nbRoles) - 1) : (1 << roleJoue); // etape AA : tous les roles
        if (((muets ^ muetsAudio) & joues) != 0)
            reprise = true;
        muetsAudio = muets;
    }
    const int redemarrage = choix (pRedemarrage, 2);

    // Position de l'hote : tout peut manquer (docs/METHODE.md, 5.5). Sans position ou a l'arret : rien ne joue.
    bool lecture = false;
    double ppq = 0.0, bpm = 0.0, mesure = 4.0;
    if (auto* tete = getPlayHead())
        if (const auto position = tete->getPosition())
        {
            const auto p = position->getPpqPosition();
            const auto b = position->getBpm();
            if (position->getIsPlaying() && p.hasValue() && b.hasValue() && *b > 1.0 && std::isfinite (*p) && std::isfinite (*b))
            {
                lecture = true;
                ppq = *p;
                bpm = *b;
            }
            if (const auto sig = position->getTimeSignature())
                if (sig->numerator >= 1 && sig->numerator <= 64 && sig->denominator >= 1 && sig->denominator <= 64)
                    mesure = 4.0 * sig->numerator / sig->denominator;
        }
    if (mesure != mesureNoires)
    {
        mesureNoires = mesure;
        vuMesureNoires = mesure;
        reprise = true;
    }

    if (! lecture)
    {
        toutCouper (0); // rien si rien ne sonne ; sinon les note-off (arret, ou prepareToPlay rappele)
        enLecture = false;
    }
    else
    {
        const double ppqParEchantillon = bpm / (60.0 * frequence);

        // Premier echantillon a la date ou juste apres. Un evenement qui tombe apres le bloc attend le suivant :
        // la date absolue ne depend donc pas de la taille de bloc.
        const auto echantillonDe = [&] (double date)
        {
            return static_cast<int> (std::ceil ((date - ppq) / ppqParEchantillon - 1.0e-6));
        };

        // Depart, boucle, saut, ou changement de source, de role, de sortie, de mesure : la position recue n'est pas
        // celle attendue, ou ce qui sonne n'est plus juste. On coupe tout, la table recue est prise tout de suite, et
        // la case en cours entre au debut du bloc (ce qui y sonne a cette date attaque).
        // Etape W, redemarrage Instantane : une nouvelle table est prise tout de suite, au debut du bloc. Si elle ne
        // change rien a ce que joue l'instance, elle est prise sans rien couper ; sinon les notes en cours s'arretent
        // proprement (note-off) et la case en cours repart avec la nouvelle table.
        bool instantane = false;
        // Etape X : une table composee pour la partie suivante d'une forme enchainee attend le retour du cycle.
        if (enLecture && ! reprise && redemarrage == redemarrageInstantane && tableRecue.numero != tableJouee.numero
            && ! tableRecue.auCycle && std::abs (ppq - ppqAttendu) <= tolerancePpq)
        {
            if (memeJeu (tableJouee, tableRecue))
                adopter();
            else
                instantane = true;
        }
        if (! enLecture || reprise || instantane || std::abs (ppq - ppqAttendu) > tolerancePpq)
        {
            // Depart ou saut : la grille repart du debut du morceau (etape X : l'origine d'une partie enchainee est
            // oubliee) ; un changement sur place la garde.
            if (! enLecture || std::abs (ppq - ppqAttendu) > tolerancePpq)
                origine = 0.0;
            toutCouper (0);
            adopter();
            entrerCase (static_cast<std::int64_t> (std::floor ((ppq - origine) / longueurCase + epsilonNoires)), ppq, 0);
            reprendreLigne (ppq, 0);
            enLecture = true;
        }

        // Les evenements du bloc, dans l'ordre des dates : fins de notes, frappes du motif, changements de case.
        for (int garde = 0; garde < 4096; ++garde)
        {
            const double finCase = origine + static_cast<double> (caseCourante + 1) * longueurCase;
            double frappe = 0.0, noteLigne = 0.0;
            int ligneSuivante = -1;
            const bool aFrappe = prochaineFrappe (frappe);
            const bool aLigne = prochaineNoteLigne (noteLigne, ligneSuivante);
            double finNote = finCase;
            for (const auto& a : actives)
                if (a.tenue)
                    finNote = juce::jmin (finNote, a.fin);
            const double date = juce::jmin (juce::jmin (finCase, aFrappe ? frappe : finCase, finNote), aLigne ? noteLigne : finCase);
            const int e = echantillonDe (date);
            if (e >= numSamples)
                break;
            const int ech = juce::jmax (0, e);

            if (finCase <= date + epsilonNoires)
            {
                // Debut de mesure : une table arrivee entre-temps devient celle qu'on joue. La duree d'un accord peut
                // changer avec elle : on retrouve la case de la nouvelle grille a cette date.
                const double mesures = finCase / mesureNoires;
                const bool debutDeMesure = std::abs (mesures - std::round (mesures)) < 1.0e-6;
                std::int64_t suivante = caseCourante + 1;
                // Redemarrage Cycle (etape W) : la nouvelle table attend le retour du cycle de celle qu'on joue.
                const std::int64_t casesJouees = tableJouee.cases > 0 ? tableJouee.cases : 1;
                const bool finDeCycle = (((caseCourante + 1) % casesJouees) + casesJouees) % casesJouees == 0;
                const bool auCycle = redemarrage == redemarrageCycle || tableRecue.auCycle;
                const bool nouvelle = debutDeMesure && tableRecue.numero != tableJouee.numero && (! auCycle || finDeCycle);
                if (nouvelle)
                {
                    // Etape Y : au milieu d'un accord de plusieurs cases, ce que joue l'ancienne table finit ici (elle le
                    // tenait jusqu'a la fin de son accord) ; une note commune entiere se prolonge si la nouvelle la rejoue.
                    if (tableJouee.decoupee)
                        for (auto& a : actives)
                            if (a.tenue && (a.canal == roleBasse + 1 || a.canal == roleAccords + 1) && a.fin > finCase)
                                a.fin = finCase;
                    // Etape X : la partie suivante d'une forme enchainee commence a sa premiere case, ici.
                    if (tableRecue.auCycle && finDeCycle)
                        origine = finCase;
                    adopter();
                    suivante = static_cast<std::int64_t> (std::floor ((finCase - origine) / longueurCase + epsilonNoires));
                }
                entrerCase (suivante, finCase, ech, ! nouvelle);
                if (nouvelle)
                    placerLigne (finCase); // la ligne de la nouvelle table, a partir de cette date
            }
            else if (aFrappe && frappe <= date + epsilonNoires)
            {
                Attaque attaques[attaquesMax];
                int n = 0;
                // Etape Y : le motif de la case, lu depuis le debut de son accord, jusqu'a la fin de l'accord.
                const int cases = juce::jmax (1, tableJouee.cases);
                const auto m = compost_plugin::motifDeCase (tableJouee, static_cast<int> (((caseCourante % cases) + cases) % cases));
                const int nf = m.n;
                double debut = 0.0, finAccord = 0.0;
                bornesAccord (caseCourante, debut, finAccord);
                const double l = m.noires > 0.0 ? m.noires : finAccord - debut;
                double d = 0.0;
                for (int garde = 0; garde < 4096 && n < attaquesMax && prochaineFrappe (d) && d <= date + epsilonNoires; ++garde)
                {
                    if (indiceFrappe >= nf)
                    {
                        ++repFrappe;
                        indiceFrappe = 0;
                    }
                    const auto& f = m.frappes[indiceFrappe];
                    attaques[n++] = { f.voix, juce::jmin (debut + repFrappe * l + f.fin * l, finAccord), f.force, false };
                    ++indiceFrappe;
                }
                frapper (attaques, n, date, ech);
            }
            else if (aLigne && noteLigne <= date + epsilonNoires)
                jouerNoteLigne (date, ech, ligneSuivante);
            else
                finir (date, ech);
        }

        ppqAttendu = ppq + numSamples * ppqParEchantillon;
        vuPpq = ppq;
        vuBpm = bpm;
    }
    vuLecture = enLecture;
    if (! enLecture)
        vuCase = -1;

    // Role ou sortie changes : roleJoue et joueTout sont a jour (plus haut) avant l'ecoute.
    jouerEcoute (numSamples);

    // A l'arret, le temoin relache tout, sauf les notes d'une ecoute en cours (leur note-off viendra a la fin).
    if (! enLecture && ! ecouteEnCours())
    {
        for (auto& v : voix)
            v.tenue = false;
        for (auto& t : tambours) // la batterie de l'Ecoute s'eteint vite aussi (une cymbale ne traine pas apres l'arret)
        {
            t.coefTon = juce::jmin (t.coefTon, coefRelache);
            t.coefBruit = juce::jmin (t.coefBruit, coefRelache);
        }
    }

    rendreTemoin (buffer);
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
    portVirtuel.pousser (sortieMidi, frequence, pPort->load() > 0.5f && ! isNonRealtime()); // copie sans verrou ; l'envoi est sur un autre fil
}

bool PluginProcessor::memeJeu (const compost_plugin::Table& a, const compost_plugin::Table& b) const noexcept
{
    if (a.cases != b.cases || a.cases <= 0 || a.cases > compost_plugin::casesMax || a.accordsParMesure != b.accordsParMesure
        || a.mesuresParAccord != b.mesuresParAccord || a.mesureLignes != b.mesureLignes)
        return false;
    const auto memeLigne = [&] (int partie)
    {
        int na = 0, nb = 0;
        const auto* la = compost_plugin::ligneDe (a, partie, na);
        const auto* lb = compost_plugin::ligneDe (b, partie, nb);
        return na == nb && (na == 0 || std::memcmp (la, lb, static_cast<size_t> (na) * sizeof (compost_plugin::NoteLigne)) == 0);
    };
    // Les voix d'un role jouees avec le motif d'accords : memes hauteurs, meme motif.
    const auto memeMotif = [&]
    {
        if (a.nbFrappes != b.nbFrappes || a.noiresMotif != b.noiresMotif || a.basseTenue != b.basseTenue)
            return false;
        // Etape Y : memes accords sur les memes cases, memes motifs propres aux cases.
        if (a.decoupee != b.decoupee || a.nbAutres != b.nbAutres || std::memcmp (a.suite, b.suite, sizeof (a.suite)) != 0
            || std::memcmp (a.longueur, b.longueur, sizeof (a.longueur)) != 0 || std::memcmp (a.motifDe, b.motifDe, sizeof (a.motifDe)) != 0)
            return false;
        for (int j = 0; j < juce::jlimit (0, compost_plugin::accordsMax, a.nbAutres); ++j)
        {
            const auto& x = a.autres[j];
            const auto& y = b.autres[j];
            if (x.nbFrappes != y.nbFrappes || x.noiresMotif != y.noiresMotif || x.basseTenue != y.basseTenue
                || std::memcmp (x.frappes, y.frappes, sizeof (x.frappes)) != 0)
                return false;
        }
        const int n = juce::jlimit (0, compost_plugin::frappesMax, a.nbFrappes);
        for (int i = 0; i < n; ++i)
            if (a.frappes[i].debut != b.frappes[i].debut || a.frappes[i].fin != b.frappes[i].fin || a.frappes[i].voix != b.frappes[i].voix
                || a.frappes[i].force != b.frappes[i].force)
                return false;
        return true;
    };
    const auto memesVoix = [&] (int premiere, int derniere)
    {
        for (int k = 0; k < a.cases; ++k)
            for (int v = premiere; v <= derniere; ++v)
                if (a.hauteurs[k][v] != b.hauteurs[k][v])
                    return false;
        return true;
    };
    const auto memeBasse = [&]
    {
        if ((a.nbBasse > 0) != (b.nbBasse > 0))
            return false;
        return a.nbBasse > 0 ? memeLigne (compost_plugin::partieBasse) : (memeMotif() && memesVoix (0, 0));
    };
    const auto memesAccords = [&] { return memeMotif() && memesVoix (1, compost_plugin::voixTable - 1); };
    if (joueTout)
        return memeBasse() && memesAccords() && memeLigne (compost_plugin::partieArpege) && memeLigne (compost_plugin::partieMelodie)
               && memeLigne (compost_plugin::partieBatterie);
    switch (roleJoue)
    {
        case roleBasse: return memeBasse();
        case roleArpege: return memeLigne (compost_plugin::partieArpege);
        case roleMelodie: return memeLigne (compost_plugin::partieMelodie);
        case roleBatterie: return memeLigne (compost_plugin::partieBatterie);
        default: return memesAccords();
    }
}

//==============================================================================
compost_plugin::Table PluginProcessor::tableVue() const
{
    if (choix (pMode, 1) == 0)
        return compositeur->derniere();
    if (const auto meneur = partage().meneur.load(); meneur != 0)
        return partage().diffusion.derniere (meneur);
    return {};
}

bool PluginProcessor::rafraichirTableAffichee()
{
    // Source : 0 sur un chef, l'identifiant du meneur suivi sur un pupitre (0 : aucun, table vide).
    const bool estChef = choix (pMode, 1) == 0;
    const std::uint64_t meneur = estChef ? 0 : partage().meneur.load();
    const std::uint64_t source = estChef ? 0 : (meneur != 0 ? meneur : ~std::uint64_t (1));
    bool change = false;
    if (source != sourceAffichee)
    {
        sourceAffichee = source;
        *affichee = compost_plugin::Table {};
        change = true;
    }
    if (estChef)
        return compositeur->derniereSi (*affichee) || change;
    if (meneur != 0)
        return partage().diffusion.derniereSi (*affichee, meneur) || change;
    return change;
}

juce::String PluginProcessor::nomDuClip (const compost_plugin::Table& table, int role)
{
    // Nom en ASCII (docs/PIEGES.md, Distribution) : il sert au fichier et au clip. Role, tonique, mode, chiffrages :
    // "Compost-Accords-la-eolien-i-VI-III-VII". Ce que Windows refuse dans un nom de fichier est traduit ou retire.
    const auto ascii = [] (const std::string& texte)
    {
        juce::String r;
        for (size_t k = 0; k < texte.size(); ++k)
        {
            const auto c = static_cast<unsigned char> (texte[k]);
            if (std::isalnum (c) != 0 && c < 128)
                r += static_cast<char> (c);
            else if (c == '#')
                r += "d";
            else if (c == '+')
                r += "aug";
            else if (c == '/')
                r += "de";
            else if (c == 0xC2 && k + 1 < texte.size() && static_cast<unsigned char> (texte[k + 1]) == 0xB0) // degre : diminue
            {
                r += "dim";
                ++k;
            }
            else if (c == 0xC3 && k + 1 < texte.size() && static_cast<unsigned char> (texte[k + 1]) == 0xB8) // o barre : semi-diminue
            {
                r += "hdim";
                ++k;
            }
        }
        return r;
    };
    static const char* const roles[] = { "Basse", "Accords", "Arpege", "Melodie", "Batterie" };
    static_assert (std::size (roles) == compost_plugin::nbRoles);
    juce::String nom = juce::String ("Compost-") + roles[juce::jlimit (0, compost_plugin::nbRoles - 1, role)];
    const auto& base = compost_plugin::baseEmbarquee();
    if (table.gamme >= 0 && table.gamme < compost_plugin::nbModes && table.tonique >= 0 && table.tonique < 12)
    {
        const auto* mode = base.mode (compost_plugin::modesDuPlugin[table.gamme]);
        const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
        const auto tonique = systeme != nullptr ? compost::toniqueSimple (*systeme, *mode, table.tonique) : std::nullopt;
        if (tonique)
            nom << "-" << ascii (systeme->nomNote (*tonique));
        nom << "-" << compost_plugin::modesDuPlugin[table.gamme];
    }
    for (int c = 0; c < table.cases && c < compost_plugin::casesMax && nom.length() < 100; ++c)
        nom << "-" << ascii (std::string (table.chiffrages[c], ::strnlen (table.chiffrages[c], compost_plugin::chiffrageMax)));
    return nom;
}

juce::File PluginProcessor::ecrireClip (int role) const
{
    const auto table = tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return {};
    role = juce::jlimit (0, compost_plugin::nbRoles - 1, role);
    constexpr int ticksParNoire = 960;
    const double mesure = vuMesureNoires.load();
    const double parCase = compost_plugin::noiresParCase (table, mesure);

    // Sans nom de piste dans le fichier, Live appelle le clip "Track 0".
    const auto nom = nomDuClip (table, role);

    // Comme a la lecture : le motif de la table, notes communes tenues ou rejouees (regle motif-notes-communes), le clip
    // s'arrete a la fin du cycle.
    const bool tenir = tenirCommunes (role);
    const std::uint32_t voixDuRole = role == roleBasse ? 1u : 0b1110u;
    const int reference = velociteDe (role);
    // Basse posee, arpege, melodie : la ligne de la table ; sinon les voix du role, avec le motif.
    const bool ligne = role == roleArpege || role == roleMelodie || role == roleBatterie || (role == roleBasse && table.nbBasse > 0);
    const int canal = role == roleBatterie ? compost_plugin::canalBatterie : 1; // batterie : canal 10 (regle batterie-gm)
    const auto tick = [] (double noires) { return static_cast<double> (juce::roundToInt (noires * ticksParNoire)); };

    juce::MidiMessageSequence sequence;
    sequence.addEvent (juce::MidiMessage::textMetaEvent (3, nom), 0.0); // 3 = nom de piste
    for (const auto& n : ligne ? compost_plugin::notesDeLigne (table, role, mesure) : compost_plugin::notesDuRole (table, voixDuRole, tenir, mesure))
    {
        const int h = juce::jlimit (0, 127, n.hauteur);
        const int velocite = role == roleBatterie ? juce::jlimit (1, 127, n.force) : juce::jlimit (1, 127, reference * n.force / compost::forceAttaque);
        sequence.addEvent (juce::MidiMessage::noteOn (canal, h, static_cast<juce::uint8> (velocite)), tick (n.debut));
        sequence.addEvent (juce::MidiMessage::noteOff (canal, h), tick (n.fin));
    }
    sequence.updateMatchedPairs();
    sequence.addEvent (juce::MidiMessage::endOfTrack(), tick (table.cases * parCase)); // le cycle pile

    juce::MidiFile fichier;
    fichier.setTicksPerQuarterNote (ticksParNoire);
    fichier.addTrack (sequence);

    // Un fichier du meme nom encore ouvert par le DAW (meme clip tire deux fois) ne s'efface pas : on en prend un autre
    // plutot que d'ecrire a la suite de l'ancien.
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory);
    auto cible = dossier.getChildFile (nom + ".mid");
    if (cible.exists() && ! cible.deleteFile())
        cible = dossier.getNonexistentChildFile (nom, ".mid", false);
    auto flux = cible.createOutputStream();
    if (flux == nullptr || flux->failedToOpen())
        return {};
    flux->setPosition (0);
    flux->truncate();
    fichier.writeTo (*flux);
    flux->flush();
    return cible;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Le verrou des emplacements d'abord : une sauvegarde depuis un autre fil voit les emplacements et les parametres
    // du meme instant. Pendant qu'un emplacement est remis, celui-ci fait foi (au rechargement, il est rappele).
    const juce::ScopedLock verrou (verrouEmplacements);
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    for (const char* type : { "CASES", "CHOIX", "EMPLACEMENTS", "MACROS" })
        state.removeChild (state.getChildWithName (type), nullptr);
    state.appendChild (macros->ecrire(), nullptr); // etape XM : pages, assignations, tirages du de

    const auto ecrireCases = [] (juce::ValueTree& arbre, const compost_plugin::CasesSaisies& c)
    {
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            const auto& texte = c[static_cast<size_t> (i)];
            arbre.setProperty ("c" + juce::String (i),
                               juce::String::fromUTF8 (texte.data(), static_cast<int> (::strnlen (texte.data(), texte.size()))), nullptr);
        }
    };
    // La progression choisie (etape G) : ses accords, si elle vaut pour les reglages qu'on sauve ; au rechargement, son
    // contexte est celui des reglages relus. Sinon rien : le chef choisira au rang.
    const auto ecrireChoix = [] (juce::ValueTree& arbre, const compost_plugin::Choix& c, const compost_plugin::Reglages& r)
    {
        const bool vaut = (c.rempli || c.heritage) && c.contexte == compost_plugin::contexteDe (r);
        arbre.setProperty ("choix", ! vaut ? 0 : (c.heritage ? 2 : 1), nullptr);
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
            arbre.setProperty ("x" + juce::String (i),
                               vaut && c.rempli && ! c.heritage ? juce::String::fromUTF8 (compost_plugin::accordDuChoix (c, i).c_str())
                                                                : juce::String(),
                               nullptr);
    };
    // Etape Y : duree et motif de chaque case ("d" et "m", 0 = comme la progression, comme le role).
    const auto ecrireParCase = [] (juce::ValueTree& arbre, const compost_plugin::ParCase& c)
    {
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            arbre.setProperty ("d" + juce::String (i), static_cast<int> (c.duree[static_cast<size_t> (i)]), nullptr);
            arbre.setProperty ("m" + juce::String (i), static_cast<int> (c.motif[static_cast<size_t> (i)]), nullptr);
            // Etape Z : notes imposees ("n" : hauteurs MIDI des quatre voix, 0 = libre ; "ns" : l'accord sur lequel).
            if (c.notesImposees (i))
            {
                juce::String n;
                for (int v = 0; v < compost_plugin::voixTable; ++v)
                    n << (v > 0 ? "," : "") << static_cast<int> (c.note[static_cast<size_t> (i)][static_cast<size_t> (v)]);
                arbre.setProperty ("n" + juce::String (i), n, nullptr);
                arbre.setProperty ("ns" + juce::String (i), juce::String::fromUTF8 (c.noteSur[static_cast<size_t> (i)].data()), nullptr);
            }
        }
    };
    juce::ValueTree casesArbre ("CASES");
    ecrireCases (casesArbre, casesSaisies());
    ecrireParCase (casesArbre, parCasesCourantes());
    state.appendChild (casesArbre, nullptr);
    {
        juce::ValueTree choixArbre ("CHOIX");
        auto r = reglagesParametres();
        r.cases = casesSaisies();
        ecrireChoix (choixArbre, choixCourant(), r);
        state.appendChild (choixArbre, nullptr);
    }
    {
        if (courant >= 0 && ! enApplication.load() && ! rappeler)
            emplacements[courant] = releve();
        juce::ValueTree tous ("EMPLACEMENTS");
        tous.setProperty ("courant", courant, nullptr);
        for (int k = 0; k < nbEmplacements; ++k)
        {
            juce::ValueTree e ("EMPLACEMENT");
            e.setProperty ("rempli", emplacements[k].rempli, nullptr);
            if (emplacements[k].rempli)
            {
                for (int r = 0; r < nbReglagesEmplacement; ++r)
                    e.setProperty (idsEmplacement[r], emplacements[k].valeurs[r], nullptr);
                ecrireCases (e, emplacements[k].cases);
                ecrireParCase (e, emplacements[k].parCase);
                ecrireChoix (e, emplacements[k].choix, reglagesDe (emplacements[k]));
            }
            tous.appendChild (e, nullptr);
        }
        state.appendChild (tous, nullptr);
    }
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("filtre_style", filtreStyle.load(), nullptr);
    state.setProperty ("portees", portees.load(), nullptr); // etape W : les portees posees (bit r = role r)
    state.setProperty ("port_nom", portVirtuel.nomChoisi(), nullptr); // etape J : le port choisi, par son nom
    // Par son identifiant de regle (stable), pas par son rang dans le menu (qui peut grandir).
    if (const int f = filtreFamille.load(); f >= 0 && f < compost::nbFamilles)
        state.setProperty ("filtre_famille", juce::String (compost::familles()[static_cast<size_t> (f)].id), nullptr);
    else
        state.removeProperty ("filtre_famille", nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    const compost_plugin::Macros::Interne interne (*macros); // ce que l'etat ecrit n'est pas un geste de l'hote
    const auto macrosLues = state.getChildWithName ("MACROS");
    state.removeChild (macrosLues, nullptr);
    chargement = true; // la minuterie ne touche plus aux emplacements ni aux parametres jusqu'a la fin
    // Etat d'avant la version 2 : quatre roles (Basse, Accords, Arpege, Melodie). Arpege et Melodie deviennent Accords.
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 2)
        for (auto enfant : state)
            if (enfant.getProperty ("id").toString() == "role" && static_cast<double> (enfant.getProperty ("value", 0.0)) >= 1.5)
                enfant.setProperty ("value", 1.0, nullptr);
    // Etat d'avant la version 4 (0.0.7) : "rythme" devient "duree_accord" (Deux par mesure : 1/2 mesure, ce qu'il
    // jouait), dans les parametres et dans chaque emplacement ; le motif reste au plaque (valeur par defaut).
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 4)
    {
        const auto duree = [] (const juce::var& rythme)
        {
            const double r = rythme.isVoid() ? 0.0 : static_cast<double> (rythme);
            return std::isfinite (r) && r >= 0.5 ? 2 : 1; // numerotation d'avant l'etat 10 (1/2 mesure : 2), convertie plus bas
        };
        if (! state.getChildWithProperty ("id", "duree_accord").isValid())
        {
            const auto ancien = state.getChildWithProperty ("id", "rythme");
            juce::ValueTree enfant ("PARAM");
            enfant.setProperty ("id", "duree_accord", nullptr);
            enfant.setProperty ("value", duree (ancien.isValid() ? ancien.getProperty ("value") : juce::var()), nullptr);
            state.appendChild (enfant, nullptr);
        }
        auto anciens = state.getChildWithName ("EMPLACEMENTS");
        for (int k = 0; k < anciens.getNumChildren(); ++k)
        {
            auto e = anciens.getChild (k);
            if (! e.hasProperty ("duree_accord"))
                e.setProperty ("duree_accord", duree (e.getProperty ("rythme")), nullptr);
        }
    }
    // Etat d'avant la version 6 (0.0.11) : le reglage "style" devient les poids des styles, dans les parametres et dans
    // chaque emplacement (compost_plugin::poidsDuStyleAncien). Un poids deja la (etat retouche a la main) est garde.
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 6)
    {
        const auto styleDe = [] (const juce::var& v)
        {
            const double x = v.isVoid() ? 1.0 : static_cast<double> (v);
            return std::isfinite (x) ? juce::jlimit (0, compost_plugin::nbStyles - 1, juce::roundToInt (x)) : 1;
        };
        const auto ancien = state.getChildWithProperty ("id", "style");
        const auto poids = compost_plugin::poidsDuStyleAncien (styleDe (ancien.isValid() ? ancien.getProperty ("value") : juce::var()));
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            if (! state.getChildWithProperty ("id", compost_plugin::idsPoids[k]).isValid())
            {
                juce::ValueTree enfant ("PARAM");
                enfant.setProperty ("id", compost_plugin::idsPoids[k], nullptr);
                enfant.setProperty ("value", static_cast<double> (poids[static_cast<size_t> (k)]) / 100.0, nullptr);
                state.appendChild (enfant, nullptr);
            }
        auto anciens = state.getChildWithName ("EMPLACEMENTS");
        for (int k = 0; k < anciens.getNumChildren(); ++k)
        {
            auto e = anciens.getChild (k);
            const auto p = compost_plugin::poidsDuStyleAncien (styleDe (e.getProperty ("style")));
            for (int j = 0; j < compost_plugin::nbStylesPeses; ++j)
                if (! e.hasProperty (compost_plugin::idsPoids[j]))
                    e.setProperty (compost_plugin::idsPoids[j], static_cast<double> (p[static_cast<size_t> (j)]) / 100.0, nullptr);
        }
    }
    // Etat d'avant la version 7 (etape N) : "partie" n'existe pas ; elle prend la valeur de "role" (Basse ou Accords),
    // le role que la piste jouait.
    if (! state.getChildWithProperty ("id", "partie").isValid())
    {
        const auto ancien = state.getChildWithProperty ("id", "role");
        const double v = ancien.isValid() ? static_cast<double> (ancien.getProperty ("value", 1.0)) : 1.0;
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "partie", nullptr);
        enfant.setProperty ("value", std::isfinite (v) && v < 0.5 ? 0.0 : 1.0, nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etat d'avant l'etape W (0.1.x) : pas de "redemarrage". Il prend Mesure, ce que jouaient ces versions (le defaut
    // Instantane ne vaut que pour une instance neuve) : un Set 0.1.x rouvert sonne pareil.
    if (! state.getChildWithProperty ("id", "redemarrage").isValid())
    {
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "redemarrage", nullptr);
        enfant.setProperty ("value", static_cast<double> (redemarrageMesure), nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etat d'avant l'etape WB : pas de "communes_basse". La basse suivait "communes" : elle garde sa valeur (Tenues si
    // l'etat est d'avant 0.0.3), le defaut Rejouees ne vaut que pour une instance neuve.
    if (! state.getChildWithProperty ("id", "communes_basse").isValid())
    {
        const auto ancien = state.getChildWithProperty ("id", "communes");
        const double v = ancien.isValid() ? static_cast<double> (ancien.getProperty ("value", 0.0)) : 0.0;
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "communes_basse", nullptr);
        enfant.setProperty ("value", std::isfinite (v) && v >= 0.5 ? 1.0 : 0.0, nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etat d'avant la version 9 (etape ZM) : "melodie_densite" valait Blanches, Noires, Croches ; Rondes est venue en
    // tete. La valeur monte d'un cran : la meme densite.
    const bool avantRondes = static_cast<int> (state.getProperty ("version_etat", 1)) < 9;
    if (avantRondes)
        if (auto densite = state.getChildWithProperty ("id", "melodie_densite"); densite.isValid())
            if (const auto v = static_cast<double> (densite.getProperty ("value", 2.0)); std::isfinite (v))
                densite.setProperty ("value", juce::jlimit (0.0, 3.0, std::round (v) + 1.0), nullptr);
    // Etat d'avant la version 10 (etape AA) : "duree_accord" reordonne ; 2 mesures et 1/2 mesure echangees.
    const bool avantDureesOrdonnees = static_cast<int> (state.getProperty ("version_etat", 1)) < 10;
    if (avantDureesOrdonnees)
        if (auto duree = state.getChildWithProperty ("id", "duree_accord"); duree.isValid())
            duree.setProperty ("value", dureeVersEtat10 (static_cast<float> (static_cast<double> (duree.getProperty ("value", 3.0)))), nullptr);
    // Absent avant l'etape W : toutes les portees posees.
    portees = static_cast<int> (state.getProperty ("portees", (1 << compost_plugin::nbRoles) - 1)) & ((1 << compost_plugin::nbRoles) - 1);
    if (portees.load() == 0) // illisible ou retouche : jamais aucune portee (on ne pourrait plus en remettre)
        portees = (1 << compost_plugin::nbRoles) - 1;
    filtreStyle = juce::jlimit (-1, compost_plugin::nbStylesPeses - 1, static_cast<int> (state.getProperty ("filtre_style", -1)));
    // Absent avant 0.0.12 : toutes les familles (lecture tolerante, pas de changement de version d'etat).
    filtreFamille = compost::familleDe (state.getProperty ("filtre_famille", {}).toString().toStdString()); // inconnue : -1, toutes
    // Absent avant 0.0.13 : aucun port (l'option reste coupee par son parametre, absent aussi).
    portVirtuel.choisir (state.getProperty ("port_nom", {}).toString().substring (0, 200));
    // Etape R : la page se met a l'echelle ; l'editeur ramene une taille d'avant 0.1.6 (autre rapport) a 100 %
    // (PluginEditor::tailleDepart). Ici, seulement des bornes de bon sens.
    editorWidth = juce::jlimit (400, 2400, static_cast<int> (state.getProperty ("largeur", 1100)));
    editorHeight = juce::jlimit (300, 1800, static_cast<int> (state.getProperty ("hauteur", 880)));
    // Tolerance : un parametre absent de l'etat (etat d'avant son arrivee) reprend sa valeur par defaut, pas la valeur
    // courante de l'instance.
    for (auto* parametre : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parametre))
            if (! state.getChildWithProperty ("id", p->getParameterID()).isValid())
            {
                juce::ValueTree enfant ("PARAM");
                enfant.setProperty ("id", p->getParameterID(), nullptr);
                enfant.setProperty ("value", p->convertFrom0to1 (p->getDefaultValue()), nullptr);
                state.appendChild (enfant, nullptr);
            }

    // Etat d'avant la version 5 (0.0.10) : le rang n'existe pas, la progression venait de surprise et graine. Le choix
    // est marque a recalculer a l'ancienne (Choix::heritage), pour l'etat et chaque emplacement.
    const bool avantRang = static_cast<int> (state.getProperty ("version_etat", 1)) < 5;
    const auto lireChoix = [avantRang] (const juce::ValueTree& arbre, const compost_plugin::Reglages& r)
    {
        compost_plugin::Choix c;
        c.contexte = compost_plugin::contexteDe (r);
        const int type = avantRang ? 2 : static_cast<int> (arbre.getProperty ("choix", 0));
        if (type == 2)
            c.heritage = true;
        else if (type == 1)
        {
            std::vector<std::string> accords;
            for (int i = 0; i < r.accords; ++i)
                accords.push_back (arbre.getProperty ("x" + juce::String (i)).toString().toStdString());
            if (! compost_plugin::remplirChoix (r, accords, c)) // illisible : le chef choisira au rang
                c = {};
        }
        return c;
    };

    // Cases saisies et emplacements (version 3) : lus avec tolerance, retires de l'arbre des parametres.
    const auto lireCases = [] (const juce::ValueTree& arbre)
    {
        compost_plugin::CasesSaisies c {};
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
            compost_plugin::saisir (c[static_cast<size_t> (i)], arbre.getProperty ("c" + juce::String (i)).toString().toStdString());
        return c;
    };
    // Etape Y : absents (etat 7 et avant) ou hors bornes : 0, comme la progression et comme le role.
    const auto lireParCase = [] (const juce::ValueTree& arbre)
    {
        compost_plugin::ParCase c;
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            const auto d = static_cast<double> (arbre.getProperty ("d" + juce::String (i), 0));
            const auto m = static_cast<double> (arbre.getProperty ("m" + juce::String (i), 0));
            const int di = std::isfinite (d) ? juce::roundToInt (d) : 0;
            const int mi = std::isfinite (m) ? juce::roundToInt (m) : 0;
            c.duree[static_cast<size_t> (i)] = static_cast<std::int8_t> (di >= 0 && di < compost_plugin::nbDureesCase ? di : 0);
            c.motif[static_cast<size_t> (i)] = static_cast<std::int16_t> (mi >= 0 && mi <= compost_plugin::nbMotifs ? mi : 0);
            // Etape Z : absentes (etat d'avant) ou illisibles : libres.
            const auto n = juce::StringArray::fromTokens (arbre.getProperty ("n" + juce::String (i)).toString(), ",", "");
            const auto sur = arbre.getProperty ("ns" + juce::String (i)).toString().toStdString();
            if (n.size() == compost_plugin::voixTable && ! sur.empty())
            {
                for (int v = 0; v < compost_plugin::voixTable; ++v)
                {
                    const int h = n[v].trim().getIntValue();
                    c.note[static_cast<size_t> (i)][static_cast<size_t> (v)] = static_cast<std::uint8_t> (h >= 1 && h <= 127 && v > 0 ? h : 0);
                }
                if (c.notesImposees (i))
                    compost_plugin::saisir (c.noteSur[static_cast<size_t> (i)], sur);
            }
        }
        return c;
    };
    const auto casesArbre = state.getChildWithName ("CASES");
    const auto choixArbre = state.getChildWithName ("CHOIX");
    const auto tous = state.getChildWithName ("EMPLACEMENTS");
    const auto lues = lireCases (casesArbre); // arbre absent : toutes libres
    const auto parCasesLues = lireParCase (casesArbre);
    state.removeChild (casesArbre, nullptr);
    state.removeChild (choixArbre, nullptr);
    state.removeChild (tous, nullptr);
    {
        const juce::ScopedLock v (verrouEmplacements);
        for (auto& e : emplacements)
            e = {};
        courant = -1;
        if (tous.isValid())
        {
            for (int k = 0; k < nbEmplacements && k < tous.getNumChildren(); ++k)
            {
                const auto e = tous.getChild (k);
                if (! static_cast<bool> (e.getProperty ("rempli", false)))
                    continue;
                emplacements[k].rempli = true;
                for (int r = 0; r < nbReglagesEmplacement; ++r)
                {
                    const auto* p = apvts.getParameter (idsEmplacement[r]);
                    // Absent de l'emplacement : la valeur de l'etat (un reglage qui n'etait pas encore range par
                    // emplacement valait pour tous : la batterie avant l'etape W), sinon son defaut.
                    float defaut = p != nullptr ? p->convertFrom0to1 (p->getDefaultValue()) : 0.0f;
                    if (const auto global = state.getChildWithProperty ("id", idsEmplacement[r]); global.isValid() && ! e.hasProperty (idsEmplacement[r]))
                        if (const auto v = static_cast<double> (global.getProperty ("value", defaut)); std::isfinite (v))
                            defaut = static_cast<float> (v);
                    auto lu = static_cast<float> (static_cast<double> (e.getProperty (idsEmplacement[r], defaut)));
                    // Etape ZM : la densite de melodie d'un emplacement d'avant la version 9 monte d'un cran (Rondes en
                    // tete) ; absente, elle a pris celle de l'etat, deja convertie.
                    if (avantRondes && e.hasProperty (idsEmplacement[r]) && std::string (idsEmplacement[r]) == "melodie_densite" && std::isfinite (lu))
                        lu = juce::jlimit (0.0f, 3.0f, std::round (lu) + 1.0f);
                    // Etape AA : la duree d'un emplacement d'avant la version 10 (absente : celle de l'etat, convertie).
                    if (avantDureesOrdonnees && e.hasProperty (idsEmplacement[r]) && std::string (idsEmplacement[r]) == "duree_accord")
                        lu = dureeVersEtat10 (lu);
                    emplacements[k].valeurs[r] = std::isfinite (lu) && p != nullptr
                                                     ? p->convertFrom0to1 (p->convertTo0to1 (lu)) // borne et arrondi au pas
                                                     : defaut;
                }
                emplacements[k].cases = lireCases (e);
                emplacements[k].parCase = lireParCase (e);
                emplacements[k].choix = lireChoix (e, reglagesDe (emplacements[k]));
            }
            const int c = static_cast<int> (tous.getProperty ("courant", -1));
            courant = c >= 0 && c < nbEmplacements && emplacements[c].rempli ? c : -1;
        }
        // L'emplacement courant fait foi : la prochaine synchronisation le remet (parametres et cases), ce qui repare un
        // etat sauve pendant qu'un emplacement etait remis.
        rappeler = courant >= 0;
        rolesARecaler = true; // etape R : un pupitre reprend les reglages des roles du chef, il ne lui envoie pas les siens
        const juce::SpinLock::ScopedLockType vc (verrouCases);
        saisies = lues;
        parCases = parCasesLues;
        historiqueNotes.clear();
        choisie = {};
    }
    apvts.replaceState (state);
    // Etape XM : les pages et assignations relues ; les macros relues ne s'appliquent pas (le Set sonne pareil), un
    // etat d'avant XM pose ses macros sur les reglages de la page Jeu.
    macros->lire (macrosLues);
    macros->apresChargement (macrosLues.isValid());
    // "role" et "partie" relus ensemble : synchroniserPartie repart de la (pas de recopie de l'un dans l'autre).
    roleVu = choix (pRole, 1);
    partieVue = choix (pPartie, compost_plugin::nbParties - 1);
    batterieVue = choix (pBatterie, 1);
    etatRelu = true;
    // Le choix de l'etat, pour les reglages relus (son contexte), une fois les parametres en place.
    {
        auto r = reglagesParametres();
        r.cases = lues;
        const auto c = lireChoix (choixArbre, r);
        const juce::SpinLock::ScopedLockType vc (verrouCases);
        choisie = c;
    }
    chargement = false;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
