#include "ProcesseurCommun.h"
#include "Savoir.h"
#include "PluginEditor.h"

#include <cctype>
#include <cmath>
#include <cstring>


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
    noms.add ("Nappe"); // etape AN
    noms.add ("Contrechant"); // etape AO
    noms.add ("FX"); // etape CF
    return noms;
}

int PluginProcessor::roleDeLaPiste() const noexcept
{
    if (choix (pBatterie, 1) == 1)
        return compost_plugin::partieBatterie;
    if (choix (pNappe, 1) == 1) // etape AN
        return compost_plugin::partieNappe;
    if (choix (pFx, 1) == 1) // etape CF
        return compost_plugin::partieFx;
    return choix (pContrechant, 1) == 1 ? compost_plugin::partieContrechant : choix (pPartie, compost_plugin::nbParties - 1); // etape AO
}

int PluginProcessor::roleAfficheVu() const noexcept
{
    const int vu = roleAffiche.load();
    if (vu >= 0 && vu < compost_plugin::nbRoles && (porteesVues() & (1 << vu)) != 0) // etape AB2 : chef et pupitre
        return vu;
    return roleDeLaPiste();
}

std::atomic<std::uint32_t> PluginProcessor::dernierChargement { 0 };

void PluginProcessor::choisirRole (int role)
{
    role = juce::jlimit (0, compost_plugin::nbRoles - 1, role);
    roleAffiche = -1; // etape AA : la portee affichee suit le role qu'on vient de choisir
    roleFenetre = role; // avant les gestes : synchroniserPartie reconnait ce choix
    const auto poser = [this] (const char* id, float valeur)
    {
        if (auto* param = apvts.getParameter (id); param != nullptr && std::abs (param->convertFrom0to1 (param->getValue()) - valeur) > 0.5f)
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (valeur));
            param->endChangeGesture();
        }
    };
    // Etape AN : Batterie et Nappe s'excluent (une piste joue un role) ; un role de "partie" les eteint toutes deux.
    // Etape AO : Contrechant aussi (les trois s'excluent).
    // Etape CF : FX aussi (les quatre s'excluent).
    static constexpr const char* hors[] = { "batterie", "nappe", "contrechant", "fx" };
    static constexpr int rolesHors[] = { compost_plugin::partieBatterie, compost_plugin::partieNappe, compost_plugin::partieContrechant,
                                         compost_plugin::partieFx };
    for (int i = 0; i < 4; ++i)
        if (role == rolesHors[i])
        {
            for (int j = 0; j < 4; ++j)
                if (j != i)
                    poser (hors[j], 0.0f);
            poser (hors[i], 1.0f);
            return;
        }
    poser ("partie", static_cast<float> (role)); // synchroniserPartie suit ("role" pour Basse et Accords)
    for (const char* id : hors)
        poser (id, 0.0f);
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
    pRythmeHarmonique = apvts.getRawParameterValue ("rythme_harmonique");
    pEnergie = apvts.getRawParameterValue ("energie_partie");
    pGateAccords = apvts.getRawParameterValue ("accords_gate");
    pOrnementType = apvts.getRawParameterValue ("accords_ornement");
    pOrnements = apvts.getRawParameterValue ("accords_ornements");
    pTernaire = apvts.getRawParameterValue ("ternaire"); // etape AG
    pBatterieSwing = apvts.getRawParameterValue ("batterie_swing");
    pBatterieFantomes = apvts.getRawParameterValue ("batterie_fantomes");
    pBatterieOuverture = apvts.getRawParameterValue ("batterie_ouverture");
    pGroove = apvts.getRawParameterValue ("groove"); // etape AH
    pAccordsAccents = apvts.getRawParameterValue ("accords_accents");
    pMelodieAccents = apvts.getRawParameterValue ("melodie_accents");
    pTonalite = apvts.getRawParameterValue ("tonalite_partie"); // etape AI
    for (int role = 0; role < compost_plugin::rolesMessages; ++role) // etape AK
    {
        pCourbes[static_cast<size_t> (role)] = apvts.getRawParameterValue (idsCourbes[role]);
        pNumeros[static_cast<size_t> (role)] = apvts.getRawParameterValue (idsNumeros[role]);
        pDucking[static_cast<size_t> (role)] = apvts.getRawParameterValue (idsDucking[role]);
    }
    pPassage = apvts.getRawParameterValue ("passage_partie");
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
    pMelodieBend = apvts.getRawParameterValue ("melodie_bend"); // etape AM
    pAccordage = apvts.getRawParameterValue ("accordage");      // etape BH
    pMicroSortie = apvts.getRawParameterValue ("micro_sortie"); // etape BH
    pBatterie = apvts.getRawParameterValue ("batterie");
    pNappe = apvts.getRawParameterValue ("nappe"); // etape AN
    pNappeVoix = apvts.getRawParameterValue ("nappe_voix");
    pNappeOuverture = apvts.getRawParameterValue ("nappe_ouverture");
    pNappeMotif = apvts.getRawParameterValue ("nappe_motif");
    pNappePlace = apvts.getRawParameterValue ("nappe_place");
    pContrechant = apvts.getRawParameterValue ("contrechant"); // etape AO
    pContrechantJeu = apvts.getRawParameterValue ("contrechant_jeu");
    pPhraseBasse = apvts.getRawParameterValue ("phrase_basse"); // variantes par genre
    pPhraseArpege = apvts.getRawParameterValue ("phrase_arpege");
    pPhraseMelodie = apvts.getRawParameterValue ("phrase_melodie");
    pPhraseContrechant = apvts.getRawParameterValue ("phrase_contrechant");
    pContrechantPlace = apvts.getRawParameterValue ("contrechant_place");
    pContrechantContraire = apvts.getRawParameterValue ("contrechant_contraire");
    pFx = apvts.getRawParameterValue ("fx"); // etape CF
    pFxJeu = apvts.getRawParameterValue ("fx_jeu");
    pFxMontee = apvts.getRawParameterValue ("fx_montee");
    pFxCourbe = apvts.getRawParameterValue ("fx_courbe");
    pFxEcho = apvts.getRawParameterValue ("fx_echo"); // etape DB
    pFxCoupure = apvts.getRawParameterValue ("fx_coupure");
    pFxDescente = apvts.getRawParameterValue ("fx_descente");
    pFxBalayage = apvts.getRawParameterValue ("fx_balayage");
    pBatteriePatron = apvts.getRawParameterValue ("batterie_patron");
    pBatterieBasseKick = apvts.getRawParameterValue ("batterie_basse_kick");
    pBatterieRemplissage = apvts.getRawParameterValue ("batterie_remplissage");
    pBatterieVitesse = apvts.getRawParameterValue ("batterie_vitesse");
    pRedemarrage = apvts.getRawParameterValue ("redemarrage");
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        pMuets[static_cast<size_t> (r)] = apvts.getRawParameterValue (idsMuets[r]);
    pForme = apvts.getRawParameterValue ("forme");
    // Etape AE : la partie de chaque emplacement, pour chaque numero de forme (inconnu : la Boucle).
    {
        const auto& base = compost_plugin::baseEmbarquee();
        const auto& connues = compost::partiesConnues();
        static_assert (formeMax + 1 <= 32);
        for (int numero = 0; numero <= formeMax; ++numero)
        {
            const auto* f = compost::formeDeNumero (base, numero);
            if (f == nullptr)
                continue;
            const auto plan = compost::planForme (*f);
            for (size_t e = 0; e < plan.parties.size() && e < 8; ++e)
                for (size_t k = 0; k < connues.size(); ++k)
                    if (connues[k].first == plan.parties[e])
                        partiesDesFormes[static_cast<size_t> (numero)][e] = static_cast<std::int8_t> (k);
        }
    }
    pEnchainer = apvts.getRawParameterValue ("enchainer");
    roleVu = choix (pRole, 1);
    partieVue = choix (pPartie, compost_plugin::nbParties - 1);
    batterieVue = choix (pBatterie, 1);
    nappeVue = choix (pNappe, 1);
    contrechantVu = choix (pContrechant, 1);
    fxVu = choix (pFx, 1);
    roleAudio = roleVu.load();
    partieAudio = roleEffectif = partieVue.load();
    batterieAudio = choix (pBatterie, 1);
    batterieEffective = batterieAudio == 1;
    nappeAudio = choix (pNappe, 1);
    nappeEffective = nappeAudio == 1 && ! batterieEffective;
    contrechantAudio = choix (pContrechant, 1);
    contrechantEffectif = contrechantAudio == 1 && ! batterieEffective && ! nappeEffective;
    fxAudio = choix (pFx, 1); // etape CF
    fxEffectif = fxAudio == 1 && ! batterieEffective && ! nappeEffective && ! contrechantEffectif;
    partage().instances.fetch_add (1);
    compositeur = std::make_unique<compost_plugin::Chef> (
        compost_plugin::baseEmbarquee(),
        [this] (compost_plugin::Reglages& r) { return reglagesDuChef (r); },
        &partage().diffusion,
        [this] { return partage().meneur.load() == identifiant; },
        identifiant,
        [this] (const compost_plugin::Choix& vu, const compost_plugin::Choix& nouveau) { return retenirChoix (vu, nouveau); });
    macros = std::make_unique<compost_plugin::Macros> (*this);
    // Etape CD (R3) : les echelles des curseurs de motif (du plus simple au plus dense), pour la page Motifs des macros.
    {
        const auto& base = compost_plugin::baseEmbarquee();
        const auto definir = [this] (const char* id, const std::vector<int>& rangs)
        {
            if (auto* p = apvts.getParameter (id))
            {
                std::vector<float> v;
                for (const int r : rangs)
                    v.push_back (p->convertTo0to1 (static_cast<float> (r)));
                macros->definirEchelle (id, v);
            }
        };
        definir ("motif", compost_plugin::echelleDesMotifs (base));
        definir ("batterie_patron", compost_plugin::echelleDesPatrons (base));
        definir ("basse_jeu", compost_plugin::echelleDesJeuxBasse());
    }
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        prendreReference (r); // etape CD : une instance neuve n'a rien de modifie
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
        0.0f, // question 8 du 05/12, reponse de Fx : b, 0 % (muet) par defaut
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
                            juce::String::fromUTF8 ("Poussée"), "Reggae", "Tumbao", "Funk", "Shuffle",
                            // Etape AG (question 7 de Fx) : dix jeux de plus, au bout de la liste.
                            "Roulante", "Psytrance", juce::String::fromUTF8 ("Pointée"), "Galop", "Slap", "Dub", "Drum and bass",
                            "Hip-hop", "Bossa", "Afrobeat", "Deux doubles" }, 0));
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
                                                                           // Etape AC : en intervalle, comme l'interface (la fenetre
                                                                           // suit les accords) ; la valeur reste en demi-tons.
                                                                           return juce::String::fromUTF8 (compost_plugin::nomEtendueMelodie (v));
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
        // Noms courts, dans l'ordre de compost_plugin::patronsDuPlugin (compost_plugin::nomsPatrons). Etape AL : dix
        // patrons hors 4/4 en fin de liste (les rangs d'avant ne bougent pas).
        juce::StringArray patrons;
        for (int i = 0; i < compost_plugin::nbPatrons; ++i)
            patrons.add (juce::String::fromUTF8 (compost_plugin::nomsPatrons[i]));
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
    // Etape AN : le muet de la nappe est declare en fin de liste (les rangs des reglages ne bougent pas).
    static const char* const nomsMuets[compost_plugin::partieNappe] = { "Muet basse", "Muet accords", "Muet arpège", "Muet mélodie", "Muet batterie" };
    for (int r = 0; r < compost_plugin::partieNappe; ++r)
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
        layout.add (std::make_unique<compost_plugin::ReglageMacro> (k));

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
    // Etape AD, en fin de liste (les rangs des parametres d'avant ne bougent pas : device Max, essais) (question 3 du 05/12, reponse a) : le rythme harmonique des progressions. Comme le style : un accord peut
    // etre repris a la case suivante, avec la probabilite mesuree du style (pop rock : Billboard et Rock Corpus ; les
    // autres styles n'en mesurent pas). Un par case : un accord nouveau a chaque case (avant). Accelere : des reprises
    // en debut de phrase, des changements rapides vers la cadence.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rythme_harmonique", 1 }, juce::String::fromUTF8 ("Accords : rythme harmonique"),
        juce::StringArray { "Comme le style", juce::String::fromUTF8 ("Un accord par case"), juce::String::fromUTF8 ("Accélère vers la cadence") }, 0));
    // Etape AE, en fin de liste (rangs d'avant inchanges) : l'energie de la partie jouee, rangee par emplacement. Auto :
    // le profil de la partie de la forme (refrain plus haut et plus plein que le couplet, intro et outro nues). Sans :
    // ni courbe de tension ni profil (le calcul d'avant, celui des etats d'avant l'etape AE). Puis cinq energies.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "energie_partie", 1 }, juce::String::fromUTF8 ("Partie : énergie"),
        juce::StringArray { juce::String::fromUTF8 ("Auto (selon la partie)"), "Sans", "Nue", "Calme", "Moyenne", "Haute", "Pleine" }, 0));
    // Etape AF, en fin de liste (rangs d'avant inchanges ; question 5 du 05/12, reponse b) : les ornements d'accords, un
    // menu du type et la quantite (chance qu'un accord en porte un ; 0 % : aucun, le son d'avant). Ranges dans les
    // emplacements, suivis par les pupitres.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "accords_ornement", 1 }, juce::String::fromUTF8 ("Accords : type d'ornement"),
        juce::StringArray { "Appoggiature", juce::String::fromUTF8 ("Note ajoutée"), "Anticipation", "Les trois" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "accords_ornements", 1 }, juce::String::fromUTF8 ("Accords : ornements"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pourcent));
    // Etape AG, en fin de liste (questions 6 b et 25 a du 05/12) : toute la piste en ternaire (regle rythme-ternaire) ;
    // swing, force des fantomes et ouverture du charley de la batterie. Defauts : la table d'avant. Ranges dans les
    // emplacements ; les trois de la batterie suivis par les pupitres.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "ternaire", 1 }, juce::String::fromUTF8 ("Croches"), juce::StringArray { "Droites", "Ternaires" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "batterie_swing", 1 }, juce::String::fromUTF8 ("Batterie : swing"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pourcent));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "batterie_fantomes", 1 }, juce::String::fromUTF8 ("Batterie : force des fantômes"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), compost_plugin::fantomesDefaut / 100.0f, pourcent));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "batterie_ouverture", 1 }, juce::String::fromUTF8 ("Batterie : ouverture du charley"),
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pourcent));
    // Etape AH, en fin de liste (regles groove-gabarits, accents-grille-commune, melodie-caisse-claire) : le groove de
    // toute la piste ; les accords et la melodie sur les accents. Defauts : la table d'avant. Ranges dans les
    // emplacements ; les deux accents suivis par les pupitres.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "groove", 1 }, "Groove",
        juce::StringArray { "Aucun", "MPC 54 %", "MPC 58 %", "MPC 62 %", "MPC 66 %", "MPC 71 %", juce::String::fromUTF8 ("En arrière"),
                            "En avant", "Accents" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "accords_accents", 1 }, juce::String::fromUTF8 ("Accords : accents"),
        juce::StringArray { "Motif", "Batterie" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "melodie_accents", 1 }, juce::String::fromUTF8 ("Mélodie : accents"),
        juce::StringArray { "Libre", "Batterie", "Accords" }, 0));
    // Etape AI, en fin de liste (regles modulation-*) : la tonalite de la partie jouee, rangee par emplacement. Reglee :
    // la Tonique et le Mode de la partie (comme avant). Ton principal : celui de la premiere partie de la forme. Puis les
    // tons voisins de ce ton principal (et le changement de ton du pop). Passage : comment la partie y entre et en sort.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tonalite_partie", 1 }, juce::String::fromUTF8 ("Partie : tonalité"),
        juce::StringArray { juce::String::fromUTF8 ("Réglée"), "Ton principal", "Dominante", "Sous-dominante", "Relatif",
                            "Relatif de la dominante", "Relatif de la sous-dominante", "Homonyme",
                            juce::String::fromUTF8 ("Demi-ton au-dessus"), juce::String::fromUTF8 ("Ton au-dessus") }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "passage_partie", 1 }, juce::String::fromUTF8 ("Partie : passage"),
        juce::StringArray { "Pivot", "Dominante secondaire", "Directe" }, 0));
    // Etape AJ, en fin de liste (regle critique-voyants) : les voyants du critique sur la partition, propres a l'instance
    // (pas dans les emplacements), affichage seulement : non automatisable.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "critique", 1 }, "Critique",
        juce::StringArray { "Visible", juce::String::fromUTF8 ("Masquée") }, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    // Etape AK, en fin de liste (regles messages-courbes, messages-ducking) : pour chaque role ton, un message de controle
    // sur son canal : sa courbe, son numero, son ducking sur la grosse caisse. Defauts : rien ne sort (comme avant). Suivis
    // par les pupitres (idsRoles) ; pas ranges dans les emplacements (le meme pour toutes les parties, SUPPOSE).
    for (int role = 0; role < compost_plugin::rolesMessages; ++role)
    {
        const juce::String nom = nomsDesParties()[role];
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { idsCourbes[role], 1 }, nom + " : courbe CC",
            juce::StringArray { "Aucune", "Tension", "Arche", juce::String::fromUTF8 ("Montée"), "Vague" }, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { idsNumeros[role], 1 }, nom + " : CC",
            juce::StringArray { "1 Modulation", "11 Expression", "74 Brillance", "7 Volume", "71 Timbre" }, 0));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { idsDucking[role], 1 }, nom + " : ducking",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f, pourcent));
    }
    // Etape AM, en fin de liste (regle melodie-bend) : la molette de la melodie (glissade pour un synthe sans portamento),
    // eteinte ou allumee a l'etendue du synthe (compost::etenduesBend). Defaut : eteinte (comme avant). Suivie par les
    // pupitres (idsRoles) ; pas rangee dans les emplacements (le synthe est le meme pour toutes les parties, SUPPOSE).
    {
        juce::StringArray etendues { juce::String::fromUTF8 ("Éteint") };
        for (const int e : compost::etenduesBend)
            etendues.add (juce::String::fromUTF8 ("±") + juce::String (e) + (e == 1 ? juce::String::fromUTF8 (" demi-ton") : juce::String::fromUTF8 (" demi-tons")));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "melodie_bend", 1 }, juce::String::fromUTF8 ("Mélodie : pitch bend"), etendues, 0));
    }
    // Etape AN, en fin de liste (regles nappe-*) : la Nappe. "nappe" fait de la piste un pupitre Nappe (hors de "partie",
    // comme "batterie" ; les deux s'excluent) ; son muet ; voix, ouverture, motif et place. Suivis par les pupitres
    // (idsRoles) ; pas ranges dans les emplacements (SUPPOSE : une nappe pour tout le morceau, comme la molette).
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "nappe", 1 }, "Joue la nappe", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "muet_nappe", 1 }, "Muet nappe", false));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "nappe_voix", 1 }, "Nappe : voix", compost::voixNappeMin, compost::voixNappeMax, compost_plugin::voixNappeDefaut,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + " voix"; })));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "nappe_ouverture", 1 }, "Nappe : ouverture",
        juce::StringArray { juce::String::fromUTF8 ("Serrée"), "Ouverte", "Large" }, compost_plugin::ouvertureNappeDefaut));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "nappe_motif", 1 }, "Nappe : motif", juce::StringArray { "Tenue", "Par accord", "Par mesure" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "nappe_place", 1 }, "Nappe : place", juce::StringArray { "Autour", "Au-dessus" }, 0));
    // Etape AO, en fin de liste (regles contrechant-*) : le Contrechant. "contrechant" fait de la piste un pupitre
    // Contrechant (hors de "partie" ; batterie, nappe et contrechant s'excluent) ; son muet ; jeu, place, contraire.
    // Suivis par les pupitres (idsRoles), pas ranges dans les emplacements (comme la nappe).
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "contrechant", 1 }, "Joue le contrechant", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "muet_contrechant", 1 }, "Muet contrechant", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "contrechant_jeu", 1 }, "Contrechant : jeu",
        juce::StringArray { "Notes longues", juce::String::fromUTF8 ("Complémentaire"), juce::String::fromUTF8 ("Réponse") },
        compost_plugin::jeuContrechantDefaut));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "contrechant_place", 1 }, "Contrechant : place", juce::StringArray { "Dessous", "Dessus" }, 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "contrechant_contraire", 1 }, "Contrechant : contraire", 0, 100, compost_plugin::contraireContrechantDefaut,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + " %"; })));
    // Etape BH, en fin de liste (regle accordage-micro) : l'accordage du morceau (suivi par les pupitres avec la table du
    // chef) et la sortie micro-tonale de l'instance (MPE ou molette par canal ; pas dans les presets). Defaut : Tempere,
    // MPE (sans effet tant que l'accordage est Tempere : rien ne change pour un Set d'avant).
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "accordage", 1 }, "Accordage",
        juce::StringArray { juce::String::fromUTF8 ("Tempéré"), juce::String::fromUTF8 ("19 pas égaux"),
                            juce::String::fromUTF8 ("31 pas égaux"), "Juste" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "micro_sortie", 1 }, juce::String::fromUTF8 ("Sortie micro-tonale"),
        juce::StringArray { "MPE", "Molette par canal" }, 0));
    // Etape CF, en fin de liste (regles fx-*) : FX / Transitions. "fx" fait de la piste un pupitre FX (hors de
    // "partie" ; batterie, nappe, contrechant et fx s'excluent) ; son muet ; jeu, longueur de la montee, CC de la courbe.
    // Suivis par les pupitres (idsRoles), pas ranges dans les emplacements (comme la nappe et le contrechant).
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "fx", 1 }, "Joue les FX", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "muet_fx", 1 }, "Muet FX", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_jeu", 1 }, "FX : jeu", juce::StringArray { "Discret", "Transitions", "Plein" }, compost_plugin::jeuFxDefaut));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_montee", 1 }, juce::String::fromUTF8 ("FX : montée"),
        juce::StringArray { "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, compost_plugin::monteeFxDefaut));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_courbe", 1 }, "FX : courbe",
        juce::StringArray { "Aucune", juce::String::fromUTF8 ("CC 74 brillance"), "CC 1 modulation", "CC 71 timbre" },
        compost_plugin::courbeFxDefaut));
    // Etape DB, en fin de liste (regles fx-echo, fx-coupure, fx-descente, fx-balayage) : la suite des FX, quatre options
    // a deux positions, coupees par defaut (tout coupe : la 0.1.50 a la note pres). Suivies par les pupitres (idsRoles),
    // pas rangees dans les emplacements (comme fx_montee et fx_courbe).
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_echo", 1 }, juce::String::fromUTF8 ("FX : écho"),
        juce::StringArray { juce::String::fromUTF8 ("Coupé"), juce::String::fromUTF8 ("Allumé") }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_coupure", 1 }, "FX : coupure",
        juce::StringArray { juce::String::fromUTF8 ("Coupé"), juce::String::fromUTF8 ("Allumé") }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_descente", 1 }, "FX : descente",
        juce::StringArray { juce::String::fromUTF8 ("Coupé"), juce::String::fromUTF8 ("Allumé") }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "fx_balayage", 1 }, "FX : balayage", // 0.10.0 : la valeur 1 (Allume) devient 8 mesures, 16 mesures s'ajoute
        juce::StringArray { juce::String::fromUTF8 ("Coupé"), "8 mesures", "16 mesures" }, 0));
    // Variantes par genre, en fin de liste (regle phrase-lecture) : le numero stable de la phrase ecrite que joue une voix,
    // a la place de son jeu. 0 : le jeu. Un numero sans phrase pour ce role joue le jeu aussi.
    for (const auto& [id, nom] : { std::pair { "phrase_basse", "Basse : phrase" }, std::pair { "phrase_arpege", "Arpège : phrase" },
                                   std::pair { "phrase_melodie", "Mélodie : phrase" }, std::pair { "phrase_contrechant", "Contrechant : phrase" } })
        layout.add (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { id, 1 }, juce::String::fromUTF8 (nom), 0, compost_plugin::numeroPhraseMax, 0,
            juce::AudioParameterIntAttributes().withStringFromValueFunction ([role = std::string (id).substr (7)] (int v, int) {
                const auto& base = compost_plugin::baseEmbarquee();
                const auto* p = compost_plugin::phraseDuRole (base, v, role.c_str()).empty() ? nullptr : base.phraseDeNumero (v);
                return p != nullptr ? juce::String::fromUTF8 (p->nom.c_str()) : juce::String::fromUTF8 ("Le jeu");
            })));

    return layout;
}

const char* const PluginProcessor::idsCourbes[compost_plugin::rolesMessages] = { "basse_cc_courbe", "accords_cc_courbe", "arpege_cc_courbe",
                                                                                 "melodie_cc_courbe" };
const char* const PluginProcessor::idsNumeros[compost_plugin::rolesMessages] = { "basse_cc_numero", "accords_cc_numero", "arpege_cc_numero",
                                                                                 "melodie_cc_numero" };
const char* const PluginProcessor::idsDucking[compost_plugin::rolesMessages] = { "basse_ducking", "accords_ducking", "arpege_ducking",
                                                                                 "melodie_ducking" };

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
    coefGain = 1.0f - coef (0.003); // etape AK : le temoin suit les CC 7 et 11 en 3 ms (pas de clic)
    for (int c = 0; c < 16; ++c)
    {
        gainCanal[c] = gainCible[c] = 1.0f;
        facteurCanal[c] = 1.0; // etape AM : molette au centre
    }
    dernierBend = -1; // etape AM : la molette se redit au bloc suivant (le temoin repart du centre)

    // Etape BH : les deux tampons s'echangent a chaque bloc (sortie accordee) : meme reserve. La sortie micro n'est pas
    // oubliee ici : comme les notes ci-dessous, ce qu'elle a accorde s'arrete au bloc suivant sur son canal de sortie.
    sortieMidi.ensureSize (32768);
    tamponMicro.ensureSize (32768);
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
    r.rythmeHarmonique = choix (pRythmeHarmonique, 2);
    r.energie = choix (pEnergie, compost_plugin::nbEnergies - 1); // etape AE
    r.ornementType = choix (pOrnementType, compost_plugin::nbTypesOrnement - 1); // etape AF
    r.ornements = juce::jlimit (0, 100, juce::roundToInt (pOrnements->load() * 100.0f));
    r.partie = partiesDesFormes[static_cast<size_t> (juce::jlimit (0, formeMax, juce::roundToInt (pForme->load())))]
                               [static_cast<size_t> (juce::jlimit (1, nbEmplacements, juce::roundToInt (pEmplacement->load())) - 1)];
    r.partiePrecedente = partieAvant.load(); // etape CF
    r.partieSuivante = partieApres.load();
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
    r.ternaire = choix (pTernaire, 1) == 1; // etape AG
    r.accordage = choix (pAccordage, compost_plugin::nbAccordages - 1); // etape BH
    r.batterieSwing = juce::jlimit (0, 100, juce::roundToInt (pBatterieSwing->load() * 100.0f));
    r.batterieFantomes = juce::jlimit (0, 100, juce::roundToInt (pBatterieFantomes->load() * 100.0f));
    r.batterieOuverture = juce::jlimit (0, 100, juce::roundToInt (pBatterieOuverture->load() * 100.0f));
    r.groove = choix (pGroove, compost_plugin::nbGrooves - 1); // etape AH
    r.accordsAccents = choix (pAccordsAccents, 1) == 1;
    r.melodieAccents = choix (pMelodieAccents, compost_plugin::nbAccentsMelodie - 1);
    // Etape AN : la nappe.
    r.nappeVoix = juce::jlimit (compost::voixNappeMin, compost::voixNappeMax, juce::roundToInt (pNappeVoix->load()));
    r.nappeOuverture = choix (pNappeOuverture, compost_plugin::nbOuverturesNappe - 1);
    r.nappeMotif = choix (pNappeMotif, compost_plugin::nbMotifsNappe - 1);
    r.nappePlace = choix (pNappePlace, compost_plugin::nbPlacesNappe - 1);
    // Etape AO : le contrechant.
    r.contrechantJeu = choix (pContrechantJeu, compost_plugin::nbJeuxContrechant - 1);
    r.phraseBasse = choix (pPhraseBasse, compost_plugin::numeroPhraseMax); // variantes par genre
    r.phraseArpege = choix (pPhraseArpege, compost_plugin::numeroPhraseMax);
    r.phraseMelodie = choix (pPhraseMelodie, compost_plugin::numeroPhraseMax);
    r.phraseContrechant = choix (pPhraseContrechant, compost_plugin::numeroPhraseMax);
    r.contrechantPlace = choix (pContrechantPlace, compost_plugin::nbPlacesContrechant - 1);
    r.contrechantContraire = juce::jlimit (0, 100, juce::roundToInt (pContrechantContraire->load()));
    // Etape CF : les FX.
    r.fxJeu = choix (pFxJeu, compost_plugin::nbJeuxFx - 1);
    r.fxMontee = choix (pFxMontee, compost_plugin::nbMonteesFx - 1);
    r.fxCourbe = choix (pFxCourbe, compost_plugin::nbCourbesFx - 1);
    r.fxEcho = choix (pFxEcho, 1); // etape DB
    r.fxCoupure = choix (pFxCoupure, 1);
    r.fxDescente = choix (pFxDescente, 1);
    r.fxBalayage = choix (pFxBalayage, 2);
    // La partie tourne sur elle-meme : Enchainer coupe, ou une forme d'une seule partie (sa propre voisine).
    r.fxEnBoucle = pEnchainer->load() <= 0.5f || (r.partiePrecedente == r.partie && r.partieSuivante == r.partie);
    // Etape AI : la tonalite de la partie depuis le ton principal (premiere partie de la forme, releve par la minuterie).
    r.tonalite = partiePrincipale() ? compost_plugin::tonaliteReglee : choix (pTonalite, compost_plugin::nbTonalites - 1);
    r.passage = choix (pPassage, compost_plugin::nbPassages - 1);
    r.toniquePrincipale = toniquePrincipale.load();
    r.gammePrincipale = gammePrincipale.load();
    if (r.toniquePrincipale < 0) // pas encore releve : la partie elle-meme
    {
        r.toniquePrincipale = r.tonique;
        r.gammePrincipale = r.gamme;
    }
    compost_plugin::appliquerTonalite (r);
    const double mesure = vuMesureNoires.load();
    r.mesureNoires = std::isfinite (mesure) && mesure > 0.0 ? mesure : 4.0;
    // Etape AL : la signature, et la duree qui en decoule (lues ensemble : jamais l'ancienne duree avec la nouvelle signature).
    const int signature = vuSignature.load();
    r.mesureNum = signature >> 8;
    r.mesureDen = signature & 0xFF;
    if (r.mesureNum >= 1 && r.mesureDen >= 1)
        r.mesureNoires = 4.0 * r.mesureNum / r.mesureDen;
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
        r.retouches = retouches;
        r.choix = choisie;
    }
    for (size_t k = 0; k < r.jeuxSons.size(); ++k)
    {
        r.jeuxSons[k] = static_cast<std::uint8_t> (juce::jlimit (0, 127, jeuxSons[k].load()));
        r.variantesSons[k] = static_cast<std::uint8_t> (juce::jlimit (0, 127, variantesSons[k].load()));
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
                                                        "melodie_glide",
                                                        // Variantes par genre : les phrases ecrites (absentes : le jeu).
                                                        "phrase_basse", "phrase_arpege", "phrase_melodie", "phrase_contrechant",
                                                        // Etape AD : le rythme harmonique (absent : celui de l'etat, ou Comme le style).
                                                        "rythme_harmonique",
                                                        // Etape AE : l'energie de la partie (absente : celle de l'etat ;
                                                        // un etat d'avant l'etape AE : Sans).
                                                        "energie_partie",
                                                        // Etape AF : les ornements d'accords (absents : ceux de l'etat, ou aucun).
                                                        "accords_ornement", "accords_ornements",
                                                        // Etape AG : ternaire, swing, fantomes, ouverture du charley
                                                        // (absents : ceux de l'etat, ou leur defaut).
                                                        "ternaire", "batterie_swing", "batterie_fantomes", "batterie_ouverture",
                                                        // Etape AH : groove, accents des accords et de la melodie
                                                        // (absents : ceux de l'etat, ou leur defaut).
                                                        "groove", "accords_accents", "melodie_accents",
                                                        // Etape AI : tonalite et passage de la partie (absents : Reglee,
                                                        // Pivot : comme avant).
                                                        "tonalite_partie", "passage_partie" };

compost_plugin::Reglages PluginProcessor::reglagesDe (const Emplacement& e, int partie, int toniquePrincipale, int gammePrincipale, bool principal)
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
    r.rythmeHarmonique = entier (nbReglagesEmplacement - 13, 0, 2); // etape AD
    r.energie = entier (nbReglagesEmplacement - 12, 0, compost_plugin::nbEnergies - 1); // etape AE
    r.ornementType = entier (nbReglagesEmplacement - 11, 0, compost_plugin::nbTypesOrnement - 1); // etape AF
    r.ornements = juce::jlimit (0, 100, juce::roundToInt (e.valeurs[nbReglagesEmplacement - 10] * 100.0f));
    r.ternaire = entier (nbReglagesEmplacement - 9, 0, 1) == 1; // etape AG (le ternaire change la table des accords)
    // Etape AH : le groove et les accents changent la table aussi.
    r.groove = entier (nbReglagesEmplacement - 5, 0, compost_plugin::nbGrooves - 1);
    r.accordsAccents = entier (nbReglagesEmplacement - 4, 0, 1) == 1;
    r.melodieAccents = entier (nbReglagesEmplacement - 3, 0, compost_plugin::nbAccentsMelodie - 1);
    r.tonalite = principal ? compost_plugin::tonaliteReglee : entier (nbReglagesEmplacement - 2, 0, compost_plugin::nbTonalites - 1); // etape AI
    r.passage = entier (nbReglagesEmplacement - 1, 0, compost_plugin::nbPassages - 1);
    r.toniquePrincipale = toniquePrincipale >= 0 ? toniquePrincipale : r.tonique;
    r.gammePrincipale = toniquePrincipale >= 0 ? gammePrincipale : r.gamme;
    compost_plugin::appliquerTonalite (r);
    r.partie = partie;
    r.cases = e.cases;
    r.parCase = e.parCase;
    r.retouches = e.retouches; // etape BE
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
    oublierAnnulationRetouche(); // etape BE : une case changee a la main ne s'efface pas en annulant une retouche
    erreur.clear();
    return true;
}

compost_plugin::ParCase PluginProcessor::parCasesCourantes() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return parCases;
}

juce::String PluginProcessor::grilleTexte() const
{
    compost_plugin::Reglages r;
    if (! reglagesDuChef (r))
        return {};
    const auto texte = compost_plugin::grilleDuCycle (compost_plugin::baseEmbarquee(), r, tableAffichee(), choix (pChiffrage, 1) == 1);
    return juce::String::fromUTF8 (texte.c_str());
}

bool PluginProcessor::appliquerGrille (const juce::String& texte, juce::String& erreur, int& position)
{
    return appliquerGrilleEcrite (texte, erreur, position, choix (pChiffrage, 1) == 1);
}

// Etape CE2 : la banque principale lit ses grilles en classique, quel que soit l'affichage choisi (Chiffrage).
bool PluginProcessor::appliquerGrilleEcrite (const juce::String& texte, juce::String& erreur, int& position, bool moderne)
{
    position = 0;
    compost_plugin::Reglages r;
    if (! reglagesDuChef (r))
    {
        erreur = juce::String::fromUTF8 ("la grille s'écrit sur le chef");
        return false;
    }
    const auto c = compost_plugin::lireGrilleCycle (compost_plugin::baseEmbarquee(), r, texte.toStdString(), moderne);
    if (! c)
    {
        erreur = juce::String::fromUTF8 (c.erreur.c_str());
        position = c.position;
        return false;
    }
    // La duree la plus courante de la grille va au reglage Duree, et ses cases restent "comme la progression" : le reglage
    // (et la macro qui le pilote) garde prise sur elles, et dit ce qu'on entend. Les autres cases gardent leur duree. A
    // egalite, celle du reglage reste, sinon la plus courte.
    std::array<int, compost_plugin::nbDureesCase> comptes {};
    const int reglee = choix (pDuree, dureeQuatreMesures) + 1; // le reglage, en rang de duree de case (1 : 1/2 mesure)
    std::array<int, compost_plugin::accordsMax> durees {};
    for (int i = 0; i < c.accords; ++i)
    {
        const int d = c.duree[static_cast<size_t> (i)];
        durees[static_cast<size_t> (i)] = d == compost_plugin::dureeCommeProgression ? reglee : d;
        ++comptes[static_cast<size_t> (durees[static_cast<size_t> (i)])];
    }
    int courante = reglee;
    for (int d = 1; d < compost_plugin::nbDureesCase; ++d)
        if (comptes[static_cast<size_t> (d)] > comptes[static_cast<size_t> (courante)])
            courante = d;
    {
        const juce::SpinLock::ScopedLockType v (verrouCases);
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            const auto k = static_cast<size_t> (i);
            saisies[k] = i < c.accords ? c.cases[k] : compost_plugin::CaseSaisie {};
            parCases.duree[k] = static_cast<std::int8_t> (i < c.accords && durees[k] != courante ? durees[k] : compost_plugin::dureeCommeProgression);
        }
    }
    if (auto* param = apvts.getParameter ("duree_accord"); param != nullptr && courante != reglee)
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (courante - 1)));
        param->endChangeGesture();
    }
    if (auto* param = apvts.getParameter ("accords"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (c.accords)));
        param->endChangeGesture();
    }
    erreur.clear();
    return true;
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
    oublierAnnulationRetouche(); // etape BE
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
    e.retouches = retouches;
    e.choix = choisie;
    return e;
}

void PluginProcessor::appliquer (const Emplacement& e) // fil de message, verrouEmplacements libre
{
    oublierAnnulationRetouche(); // etape BE : pas d'annulation vers un autre emplacement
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
    retouches = e.retouches;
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
    if (numero != formeDuPlan || versionSuite != versionSuiteVue)
    {
        versionSuiteVue = versionSuite.load();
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
        // Etape CD (R5) : la suite changee a la main (parties ajoutees ou supprimees), pour sa forme seulement.
        {
            const juce::ScopedLock v (verrouEmplacements);
            if (formeDeLaSuite == numero && ! suitePerso.empty() && ! planVu.parties.empty() && planVu.parties.front() != "boucle")
            {
                bool valide = true;
                for (const int e : suitePerso)
                    valide = valide && e >= 0 && e < static_cast<int> (planVu.emplacements.size());
                if (valide)
                    planVu.suite = suitePerso;
            }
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

int PluginProcessor::rangDuClimax() const
{
    // La partie la plus energique de la forme (regle forme-profil) : le drop, le refrain, le solo. B et C ne comptent
    // pas : dans un AABA ou un rondo, la partie principale est A (SUPPOSE, a juger a l'oreille par Fx).
    const auto plan = planDeForme();
    int rang = 0;
    double energie = -1.0;
    for (size_t k = 0; k < plan.suite.size(); ++k)
    {
        const auto& partie = plan.parties[static_cast<size_t> (plan.suite[k])];
        if (partie == "b" || partie == "c")
            continue;
        const double e = compost::profilPartie (partie).energie;
        if (e > energie + 1.0e-9) // a egalite, la premiere
        {
            energie = e;
            rang = static_cast<int> (k);
        }
    }
    return rang;
}

void PluginProcessor::choisirForme (int numero, bool auClimax)
{
    {
        // Etape CD : une forme choisie (menu, preset principal) repart de sa suite de la base.
        const juce::ScopedLock v (verrouEmplacements);
        suitePerso.clear();
        formeDeLaSuite = -1;
        suiteReference.clear();
        formeDeReference = -1;
        nomFormeReference.clear();
        ++versionSuite;
    }
    if (auto* param = apvts.getParameter ("forme"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (juce::jlimit (0, formeMax, numero))));
        param->endChangeGesture();
    }
    positionSuite = -1;
    choisirPartie (auClimax ? rangDuClimax() : 0);
}

bool PluginProcessor::principalRange (int forme, int& tonique, int& gamme, int* emplacement) const
{
    const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), juce::jlimit (0, formeMax, forme));
    const int k = f != nullptr ? [&] { const auto plan = compost::planForme (*f); return plan.suite.empty() ? 0 : plan.suite.front(); }() : 0;
    if (emplacement != nullptr)
        *emplacement = juce::jlimit (0, nbEmplacements - 1, k);
    if (k < 0 || k >= nbEmplacements || ! emplacements[k].rempli)
        return false;
    tonique = juce::jlimit (0, 11, juce::roundToInt (emplacements[k].valeurs[0]));
    gamme = juce::jlimit (0, compost_plugin::nbModes - 1, juce::roundToInt (emplacements[k].valeurs[1]));
    return true;
}

void PluginProcessor::releverPrincipal()
{
    if (chargement.load())
        return;
    int t = -1, g = -1, k = 0;
    {
        const juce::ScopedLock v (verrouEmplacements);
        if (! principalRange (juce::roundToInt (pForme->load()), t, g, &k))
            t = g = -1; // emplacement pas encore rempli : la partie jouee sert de ton principal
    }
    emplacementPrincipal = k;
    gammePrincipale = g;
    toniquePrincipale = t;
}

void PluginProcessor::noterVoisines (const compost::PlanForme& plan, int position) noexcept
{
    // Etape CF : la partie d'avant et celle d'apres dans la suite (la forme repart du debut apres la derniere ; la Boucle
    // est sa propre voisine). Aucune position : aucune voisine.
    const int n = static_cast<int> (plan.suite.size());
    const auto rangDe = [&plan] (int emplacement)
    {
        if (emplacement < 0 || emplacement >= static_cast<int> (plan.parties.size()))
            return -1;
        const auto& connues = compost::partiesConnues();
        for (size_t k = 0; k < connues.size(); ++k)
            if (connues[k].first == plan.parties[static_cast<size_t> (emplacement)])
                return static_cast<int> (k);
        return -1;
    };
    if (n <= 0 || position < 0 || position >= n)
    {
        partieAvant = partieApres = -1;
        return;
    }
    partieAvant = rangDe (plan.suite[static_cast<size_t> ((position + n - 1) % n)]);
    partieApres = rangDe (plan.suite[static_cast<size_t> ((position + 1) % n)]);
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
    if (! passageDemande)
        noterVoisines (plan, position); // etape CF (pendant un passage : celles de la partie qui attend son tour)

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
            noterVoisines (plan, suivante); // etape CF : avant que le chef compose la partie suivante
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
    "melodie_forme", "melodie_passage", "melodie_silences", "melodie_liees", "melodie_glide",
    // Etape AF : les ornements d'accords.
    "accords_ornement", "accords_ornements",
    // Etape AG : swing, force des fantomes, ouverture du charley.
    "batterie_swing", "batterie_fantomes", "batterie_ouverture",
    // Etape AH : les accents des accords et de la melodie.
    "accords_accents", "melodie_accents",
    // Etape AK : les messages de controle de chaque role ton (courbe, numero, ducking), rangs 36 a 47.
    "basse_cc_courbe", "basse_cc_numero", "basse_ducking",
    "accords_cc_courbe", "accords_cc_numero", "accords_ducking",
    "arpege_cc_courbe", "arpege_cc_numero", "arpege_ducking",
    "melodie_cc_courbe", "melodie_cc_numero", "melodie_ducking",
    // Etape AM : la molette de la melodie, rang 48.
    "melodie_bend",
    // Etape AN : le muet et les reglages de la nappe, rangs 49 a 53.
    "muet_nappe", "nappe_voix", "nappe_ouverture", "nappe_motif", "nappe_place",
    // Etape AO : le muet et les reglages du contrechant, rangs 54 a 57.
    "muet_contrechant", "contrechant_jeu", "contrechant_place", "contrechant_contraire",
    // Etape CF : le muet et les reglages des FX, rangs 58 a 61.
    "muet_fx", "fx_jeu", "fx_montee", "fx_courbe",
    // Etape DB : les quatre options des FX, rangs 62 a 65.
    "fx_echo", "fx_coupure", "fx_descente", "fx_balayage",
    // Variantes par genre : les phrases ecrites, rangs 66 a 69.
    "phrase_basse", "phrase_arpege", "phrase_melodie", "phrase_contrechant"
};

const char* const PluginProcessor::idsMuets[compost_plugin::nbRoles] = { "muet_basse", "muet_accords", "muet_arpege", "muet_melodie",
                                                                         "muet_batterie", "muet_nappe", "muet_contrechant", "muet_fx" };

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
    return porteesVues(); // etape AB2 : un pupitre montre aussi les autres portees, repliees (Cycle::geometrie)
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
    // Etape AK : + les trois messages de controle de chaque role ton. Etape AM : + la molette de la melodie.
    static constexpr int basse[] = { 2, 3, 36, 37, 38, 66 };
    static constexpr int arpege[] = { 4, 5, 6, 7, 8, 42, 43, 44, 67 };
    static constexpr int melodie[] = { 9, 10, 11, 12, 24, 25, 26, 27, 28, 35, 45, 46, 47, 48, 68 }; // etape AH : accents ; AM : molette
    static constexpr int batterie[] = { 13, 14, 15, 23, 31, 32, 33 }; // etape AG : swing, fantomes, ouverture
    static constexpr int accords[] = { 0, 1, 22, 29, 30, 34, 39, 40, 41 }; // etape AF : type et quantite des ornements ; AH : accents
    static constexpr int nappe[] = { 50, 51, 52, 53 }; // etape AN
    static constexpr int contrechant[] = { 55, 56, 57, 69 }; // etape AO
    static constexpr int fx[] = { 59, 60, 61, 62, 63, 64, 65 }; // etape CF ; etape DB : les quatre options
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
        case compost_plugin::partieNappe: return copier (nappe);
        case compost_plugin::partieContrechant: return copier (contrechant);
        case compost_plugin::partieFx: return copier (fx);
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
    // Etape AO : batterie, nappe, contrechant (dans cet ordre) : les trois reglages qui font jouer a la piste un role hors
    // de "partie". Etape CF : et fx (quatre).
    static constexpr int nbHors = 4;
    static constexpr const char* idsHors[nbHors] = { "batterie", "nappe", "contrechant", "fx" };
    int v[nbHors] = { choix (pBatterie, 1), choix (pNappe, 1), choix (pContrechant, 1), choix (pFx, 1) };
    int* vus[nbHors] = { &batterieVue, &nappeVue, &contrechantVu, &fxVu };
    if (roleVu < 0 || partieVue < 0)
    {
        roleVu = r; // premiere fois, ou apres un etat relu : rien n'a bouge
        partieVue = p;
        for (int i = 0; i < nbHors; ++i)
            *vus[i] = v[i];
        return;
    }
    // 0.10.0 : un role choisi dans la fenetre, et l'hote qui en regle un autre. Juste apres un chargement (10 s apres le
    // dernier etat relu, toutes pistes confondues), c'est le device Max qui renvoie son menu : le choix de la fenetre reste.
    // Le rappel arrive en plusieurs messages : et le device l'envoie deux fois : ils sont ecartes pendant 1,5 s, puis le geste
    // suivant gagne, comme avant. Des que la lecture a tourne, plus aucun rappel n'est attendu.
    if (vuLecture.load())
        rappelAttendu = false;
    if (const int voulu = roleFenetre.load(); voulu >= 0 && roleDeLaPiste() != voulu)
    {
        const auto t = juce::jmax<std::uint32_t> (1u, juce::Time::getMillisecondCounter());
        if (rappelAttendu.load() && t - dernierChargement.load() < 10000u && (rappelEcarte == 0 || t - rappelEcarte < 1500u))
        {
            if (rappelEcarte == 0)
                rappelEcarte = t;
            choisirRole (voulu);
            roleVu = choix (pRole, 1);
            partieVue = choix (pPartie, compost_plugin::nbParties - 1);
            batterieVue = choix (pBatterie, 1);
            nappeVue = choix (pNappe, 1);
            contrechantVu = choix (pContrechant, 1);
            fxVu = choix (pFx, 1);
            return;
        }
        roleFenetre = -1;
    }
    const auto eteindre = [this] (const char* id)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (0.0f);
            param->endChangeGesture();
        }
    };
    // Etape AN, AO : "nappe" et "contrechant" suivent la meme loi que "batterie" (dernier geste gagnant), et les trois
    // s'excluent : celui qu'on vient d'allumer eteint les autres (plusieurs a la fois : le dernier de la liste).
    bool allume[nbHors] {};
    int gagnant = -1;
    for (int i = 0; i < nbHors; ++i)
    {
        allume[i] = v[i] == 1 && *vus[i] != 1;
        if (allume[i])
            gagnant = i;
    }
    if (gagnant >= 0)
        for (int i = 0; i < nbHors; ++i)
            if (i != gagnant && v[i] == 1)
            {
                eteindre (idsHors[i]);
                v[i] = 0;
                allume[i] = false;
            }
    // Etape V : "partie" ou "role" qui bougent (menu Role du device Max, automation) eteignent ceux allumes avant :
    // dernier geste gagnant. Les allumer ne touche pas a "partie" (la piste y revient quand on les eteint).
    const bool roleBouge = r != roleVu || p != partieVue;
    for (int i = 0; i < nbHors; ++i)
    {
        if (roleBouge && v[i] == 1 && ! allume[i])
        {
            eteindre (idsHors[i]);
            v[i] = 0;
        }
        *vus[i] = v[i];
    }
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
    if (tableJouee.partieFormeFx != partieEntreeFx)
    {
        partieEntreeFx = tableJouee.partieFormeFx;
        entreeFxFaite = false;
    }
    if (tableJouee.auCycle)
        vuAdoptionsAuCycle.fetch_add (1); // etape X : la partie suivante est prise (la minuterie baisse le drapeau)
    compost_plugin::completerMotif (tableJouee);
    longueurCase = tableJouee.cases > 0 ? compost_plugin::noiresParCase (tableJouee, mesureNoires) : mesureNoires;
    if (! (longueurCase > 1.0e-3))
        longueurCase = mesureNoires;
    contexteMessages.remplir (tableJouee, longueurCase, mesureNoires); // etape AK
    remplirBend(); // etape AM
}

compost::ReglagesMessages PluginProcessor::reglagesMessages (int role) const noexcept
{
    compost::ReglagesMessages r;
    if (role < 0 || role >= compost_plugin::rolesMessages)
        return r;
    const auto k = static_cast<size_t> (role);
    r.courbe = static_cast<compost::Courbe> (choix (pCourbes[k], compost::nbCourbes - 1));
    r.numero = compost_plugin::numerosMessages[choix (pNumeros[k], compost::nbNumerosProposes - 1)];
    const float d = pDucking[k]->load();
    r.ducking = std::isfinite (d) ? juce::jlimit (0.0, 1.0, static_cast<double> (d)) : 0.0;
    return r;
}

bool PluginProcessor::roleEnvoieMessages (int role) const noexcept
{
    if (role < 0 || role >= compost_plugin::rolesMessages || muetAudio (role))
        return false;
    return joueTout || roleJoue == role;
}

bool PluginProcessor::fxParle() const noexcept
{
    // Etape CF : une instance qui joue les FX (pupitre FX ou "Tous les roles"), non muets, sur une table qui a une courbe.
    return ! muetAudio (roleFx) && (joueTout || roleJoue == roleFx) && contexteMessages.ccFx > 0
           && (contexteMessages.nbRampesFx > 0 || contexteMessages.nbRampesRelance > 0);
}

bool PluginProcessor::prochainMessage (double& date) const noexcept
{
    // Etape AK : le prochain point de la grille (un 32e de noire depuis l'origine des cases) a partir du curseur, si un
    // role que joue l'instance sort des messages.
    if (! (contexteMessages.contexte.cycle > 1.0e-9))
        return false;
    bool actif = false, ducking = false;
    for (int role = 0; role < compost_plugin::rolesMessages; ++role)
    {
        actif = actif || dernierCC[role] >= 0; // un role qui a parle et doit etre rendu a 127
        if (roleEnvoieMessages (role))
        {
            const auto r = reglagesMessages (role);
            actif = actif || r.actif();
            ducking = ducking || r.ducking > 0.0;
        }
    }
    // Etape CF : la courbe des FX parle aussi sur la grille.
    actif = actif || dernierCCFx >= 0 || fxParle();
    if (! actif)
        return false;
    // Un kick hors de la grille (ternaire, groove) a son message a sa date meme.
    date = origine + compost::prochaineDateMessage (contexteMessages.contexte, curseurMessages - origine, ducking && ! muetAudio (roleBatterie));
    return true;
}

void PluginProcessor::envoyerMessages (double date, int echantillon) noexcept
{
    // Etape AK (regle messages-sortie) : la valeur de chaque role a cette date, envoyee si elle change. Un role qui ne sort
    // plus rien (reglage remis a Aucune et 0 %, role muet ou plus joue) ou qui change de numero : son ancien CC revient a
    // 127 une fois (le synthe ne reste pas baisse).
    auto contexte = contexteMessages.contexte;
    if (muetAudio (roleBatterie))
        contexte.nbKicks = 0; // la batterie muette ne fait plus rien baisser
    for (int role = 0; role < compost_plugin::rolesMessages; ++role)
    {
        const auto r = reglagesMessages (role);
        const bool parle = roleEnvoieMessages (role) && r.actif();
        const int canal = role + 1;
        if (dernierCC[role] >= 0 && (! parle || r.numero != dernierNumero[role]))
        {
            if (dernierCC[role] != 127)
                sortieMidi.addEvent (juce::MidiMessage::controllerEvent (canal, dernierNumero[role], 127), echantillon);
            dernierCC[role] = dernierNumero[role] = -1;
        }
        if (! parle)
            continue;
        const int valeur = compost::valeurMessage (r, contexte, date - origine);
        if (valeur != dernierCC[role])
        {
            sortieMidi.addEvent (juce::MidiMessage::controllerEvent (canal, r.numero, valeur), echantillon);
            dernierCC[role] = valeur;
            dernierNumero[role] = r.numero;
        }
    }
    // Etape CF (regle fx-montee) : la courbe des FX au canal 8 ; un CC qui ne parle plus (ou change de numero) revient a 0.
    const bool fx = fxParle();
    const int numeroFx = contexteMessages.ccFx;
    if (dernierCCFx >= 0 && (! fx || numeroFx != dernierNumeroFx))
    {
        if (dernierCCFx != 0)
            sortieMidi.addEvent (juce::MidiMessage::controllerEvent (compost_plugin::canalFx, dernierNumeroFx, 0), echantillon);
        dernierCCFx = dernierNumeroFx = -1;
    }
    if (fx)
    {
        const int valeur = contexteMessages.valeurFx (date - origine, toursAvantSaut);
        if (valeur != dernierCCFx)
        {
            sortieMidi.addEvent (juce::MidiMessage::controllerEvent (compost_plugin::canalFx, numeroFx, valeur), echantillon);
            dernierCCFx = valeur;
            dernierNumeroFx = numeroFx;
        }
    }
}

void PluginProcessor::envoyerJeuxSons (const compost_plugin::Table& t, int echantillon) noexcept
{
    // Un numero nouveau pour un role que joue l'instance : Humus, sur la piste de ce role, charge le son du preset.
    // CC et pas Program Change : un VST3 ne recoit pas les Program Change. Pas de retour au repos : ce n'est pas une courbe.
    for (int role = 0; role < compost_plugin::nbRoles; ++role)
    {
        if (! joueTout && role != roleJoue)
            continue;
        const int jeu = juce::jmin (127, static_cast<int> (t.jeuxSons[static_cast<size_t> (role)]));
        const int variante = juce::jlimit (1, 127, static_cast<int> (t.variantesSons[static_cast<size_t> (role)]));
        const int envoi = jeu + 128 * variante;
        if (jeu == 0 || envoi == jeuxEnvoyes[role])
            continue;
        // La variante du son d'abord, puis le preset : toujours les deux, un Humus d'avant ignore la premiere.
        sortieMidi.addEvent (juce::MidiMessage::controllerEvent (canalDeLigne (role), ccVariante, variante), echantillon);
        sortieMidi.addEvent (juce::MidiMessage::controllerEvent (canalDeLigne (role), ccJeuDeSons, jeu), echantillon);
        jeuxEnvoyes[role] = envoi;
    }
}

void PluginProcessor::relacherMessages (int echantillon) noexcept
{
    // Arret, saut, changement de role : chaque CC envoye revient a 127 (repos), puis tout est oublie.
    for (int role = 0; role < compost_plugin::rolesMessages; ++role)
    {
        if (dernierCC[role] >= 0 && dernierCC[role] != 127)
            sortieMidi.addEvent (juce::MidiMessage::controllerEvent (role + 1, dernierNumero[role], 127), echantillon);
        dernierCC[role] = dernierNumero[role] = -1;
    }
    if (dernierCCFx > 0) // etape CF : la courbe des FX revient a 0
        sortieMidi.addEvent (juce::MidiMessage::controllerEvent (compost_plugin::canalFx, dernierNumeroFx, 0), echantillon);
    dernierCCFx = dernierNumeroFx = -1;
}

int PluginProcessor::etendueBend() const noexcept
{
    // Etape AM : 0 eteint, sinon l'etendue choisie (compost::etenduesBend).
    const int k = choix (pMelodieBend, compost::nbEtenduesBend);
    return k <= 0 ? 0 : compost::etenduesBend[k - 1];
}

bool PluginProcessor::microActif() const noexcept
{
    return tableJouee.accordage > 0 || (tableJouee.cases <= 0 && tableRecue.accordage > 0);
}

const float* PluginProcessor::ecartsJoues() const noexcept
{
    return tableJouee.cases > 0 ? tableJouee.ecarts : tableRecue.ecarts;
}

bool PluginProcessor::melodieEnvoieBend() const noexcept
{
    // Etape BH : sous un accordage, la molette est a l'accordage (MPE : celle de chaque note ; molette par canal : celle
    // du canal) ; la glissade de la melodie ne sait pas encore s'y ajouter, elle se coupe (l'interface le dit).
    return ! microActif() && etendueBend() > 0 && ! muetAudio (roleMelodie) && (joueTout || roleJoue == roleMelodie);
}

void PluginProcessor::remplirBend() noexcept
{
    // Etape AM (regle melodie-bend) : les glissades de la melodie de la table jouee, en noires du cycle. L'ecart est garde
    // entier (etendue maximale) : la valeur le borne a l'etendue du moment (une etendue changee en route vaut tout de
    // suite). La premiere note du cycle ne glisse pas (calculerGlissades ne regarde pas le tour d'avant).
    contexteBend = {};
    const int cases = tableJouee.cases;
    if (cases <= 0 || cases > compost_plugin::casesMax || ! (longueurCase > 1.0e-6))
        return;
    const double cycle = cases * longueurCase;
    int n = juce::jlimit (0, compost_plugin::notesLigneMax, tableJouee.nbMelodie);
    while (n > 0 && static_cast<double> (tableJouee.melodie[n - 1].debut) * longueurCase >= cycle - epsilonNoires)
        --n; // une note au-dela du cycle ne joue pas
    compost::ReglagesBend r;
    r.actif = true;
    r.etendue = 127;
    const auto& t = tableJouee;
    const double lc = longueurCase;
    const int nb = compost::calculerGlissades (n, [&t, lc, cycle] (int i, double& d, double& f, int& h) {
        d = static_cast<double> (t.melodie[i].debut) * lc;
        f = juce::jmin (static_cast<double> (t.melodie[i].fin) * lc, cycle);
        h = t.melodie[i].hauteur;
    }, r, glissades, compost_plugin::notesLigneMax);
    contexteBend.glissades = glissades;
    contexteBend.nb = nb;
    contexteBend.cycle = cycle;
}

bool PluginProcessor::prochainBend (double& date) const noexcept
{
    // Etape AM : le prochain point d'une glissade a partir du curseur, si l'instance joue la melodie molette allumee ; ou
    // tout de suite, si la molette n'est pas au centre et doit y revenir (molette eteinte, role muet ou change).
    const bool parle = melodieEnvoieBend();
    if (! parle)
    {
        if (dernierBend < 0)
            return false;
        date = curseurBend;
        return true;
    }
    if (dernierBend < 0 || etendueAnnoncee != etendueBend())
    {
        date = curseurBend; // le RPN et la valeur du moment, tout de suite
        return true;
    }
    // La molette envoyee n'est pas celle du moment (nouvelle table prise en pleine glissade, etendue changee) : tout de
    // suite aussi, pour ne jamais laisser une note attaquer tournee.
    {
        auto c = contexteBend;
        c.etendue = etendueBend();
        if (compost::valeurBendA (c, curseurBend - origine) != dernierBend)
        {
            date = curseurBend;
            return true;
        }
    }
    double p = 0.0;
    if (! compost::prochaineDateBend (contexteBend, curseurBend - origine, p))
        return false;
    date = origine + p;
    return true;
}

void PluginProcessor::envoyerBend (double date, int echantillon) noexcept
{
    // Etape AM (regle melodie-bend) : la molette de la melodie a cette date, envoyee si elle change ; le RPN 0 annonce
    // l'etendue avant la premiere valeur (et quand elle change). Plus rien a envoyer : elle revient au centre une fois.
    const int canal = roleMelodie + 1;
    if (! melodieEnvoieBend())
    {
        relacherBend (echantillon);
        return;
    }
    const int e = etendueBend();
    if (etendueAnnoncee != e)
    {
        unsigned char rpn[18] {};
        compost::octetsRpnEtendue (canal - 1, e, rpn);
        for (int i = 0; i < 6; ++i)
            sortieMidi.addEvent (juce::MidiMessage::controllerEvent (canal, rpn[3 * i + 1], rpn[3 * i + 2]), echantillon);
        etendueAnnoncee = e;
    }
    auto c = contexteBend;
    c.etendue = e;
    const int v = compost::valeurBendA (c, date - origine);
    if (v != dernierBend)
    {
        sortieMidi.addEvent (juce::MidiMessage::pitchWheel (canal, v), echantillon);
        dernierBend = v;
    }
}

void PluginProcessor::relacherBend (int echantillon) noexcept
{
    // Arret, saut, contournement, molette eteinte, melodie muette ou plus jouee : la molette revient au centre (une fois).
    if (dernierBend >= 0 && dernierBend != compost::centreBend)
        sortieMidi.addEvent (juce::MidiMessage::pitchWheel (roleMelodie + 1, compost::centreBend), echantillon);
    dernierBend = -1;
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

bool PluginProcessor::coupureDuTour (double date, double& debut, double& fin) const noexcept
{
    // Etape DB (regle fx-coupure) : la mesure coupee du tour de cycle qui contient "date", en noires de l'hote. Faux sans
    // coupure dans la table jouee.
    const int cases = tableJouee.cases;
    if (! compost_plugin::aCoupure (tableJouee) || cases <= 0 || cases > compost_plugin::casesMax || ! (longueurCase > 1.0e-9))
        return false;
    const double cycle = cases * longueurCase;
    const double tour = std::floor ((date - origine) / cycle + epsilonNoires);
    debut = origine + tour * cycle + static_cast<double> (tableJouee.coupureDebut) * longueurCase;
    fin = origine + tour * cycle + juce::jmin (static_cast<double> (tableJouee.coupureFin) * longueurCase, cycle);
    return fin > debut + epsilonNoires;
}

void PluginProcessor::frapper (const Attaque* attaques, int n, double date, int echantillon) noexcept
{
    // Les notes de ces attaques : par role joue, les voix de la table, une seule par canal et hauteur (comme
    // compost::rythmer : la plus longue, la plus forte, "entiere" de la premiere).
    struct Cible { int canal, hauteur, velocite; double fin; bool entiere; bool faite; };
    Cible cibles[compost_plugin::voixTable * 2];
    int nc = 0;
    const int cases = tableJouee.cases;
    // Etape DB (regle fx-coupure) : pendant la mesure coupee du cycle, les voix d'accord (et la basse du motif) n'attaquent
    // pas ; une note attaquee avant s'arrete a son debut. Les lignes des roles sont deja coupees dans la table.
    double debutCoupure = 0.0, finCoupure = 0.0;
    const bool aCoupure = coupureDuTour (date, debutCoupure, finCoupure);
    if (aCoupure && date >= debutCoupure - compost::margeCoupureFx && date < finCoupure - epsilonNoires)
        n = 0;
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
                    if ((tableJouee.sansVoix[c] & (1u << static_cast<unsigned> (v))) != 0)
                        continue; // etape AF : la ligne des ornements joue cette voix
                    const int h = juce::jlimit (0, 127, tableJouee.hauteurs[c][v]);
                    const int centiemes = tableJouee.nuance[c] > 0 ? tableJouee.nuance[c] : 100; // etape AE : la courbe de tension
                    const int vel = juce::jlimit (1, 127, reference * attaques[k].force * centiemes / (compost::forceAttaque * 100));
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
    if (aCoupure) // etape DB : rien ne deborde sur la coupure
        for (int i = 0; i < nc; ++i)
            if (cibles[i].fin > debutCoupure)
                cibles[i].fin = debutCoupure;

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
        ajouter (roleAccords, compost_plugin::partieOrnements, tableJouee.nbOrnements); // etape AF
        ajouter (roleNappe, compost_plugin::partieNappe, tableJouee.nbNappe);            // etape AN
        ajouter (roleContrechant, compost_plugin::partieContrechant, tableJouee.nbContrechant); // etape AO
        ajouter (roleFx, compost_plugin::partieFx, tableJouee.nbFx); // etape CF
        return n;
    }
    switch (roleJoue)
    {
        case roleBasse: ajouter (roleBasse, compost_plugin::partieBasse, tableJouee.nbBasse); break;
        case roleArpege: ajouter (roleArpege, compost_plugin::partieArpege, tableJouee.nbArpege); break;
        case roleMelodie: ajouter (roleMelodie, compost_plugin::partieMelodie, tableJouee.nbMelodie); break;
        case roleBatterie: ajouter (roleBatterie, compost_plugin::partieBatterie, tableJouee.nbBatterie); break;
        case roleNappe: ajouter (roleNappe, compost_plugin::partieNappe, tableJouee.nbNappe); break; // etape AN
        case roleContrechant: ajouter (roleContrechant, compost_plugin::partieContrechant, tableJouee.nbContrechant); break; // etape AO
        case roleFx: ajouter (roleFx, compost_plugin::partieFx, tableJouee.nbFx); break; // etape CF
        case roleAccords: ajouter (roleAccords, compost_plugin::partieOrnements, tableJouee.nbOrnements); break; // etape AF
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

bool PluginProcessor::entreeFxDejaJouee (const compost_plugin::NoteLigne* notes, int n, const compost_plugin::NoteLigne& note, double date) noexcept
{
    // Les frappes d'entree d'une partie plus forte : a la date 0 du cycle, avec un impact. Une retombee (bruit descendant
    // sans impact), une montee ou un balayage qui commencent la restent a chaque tour.
    if (note.debut > 1.0e-4f
        || (note.hauteur != compost::noteImpact && note.hauteur != compost::noteBruitDescendant && note.hauteur != compost::noteDescente))
        return false;
    bool impact = false;
    for (int i = 0; i < n && notes[i].debut <= 1.0e-4f; ++i)
        impact = impact || notes[i].hauteur == compost::noteImpact;
    if (! impact)
        return false;
    if (entreeFxFaite)
        return std::abs (date - dateEntreeFx) > epsilonNoires;
    entreeFxFaite = true;
    dateEntreeFx = date;
    return false;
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
    if (ligne == compost_plugin::partieFx
        && (compost_plugin::relanceFxMuette (tableJouee, note.hauteur, toursAvantSaut + tour) || entreeFxDejaJouee (notes, n, note, date)))
        return;
    attaquerLigne (canalDeLigne (ligne), note.hauteur, velociteNote (ligne, note), fin, echantillon);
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
            if (fin > date + epsilonNoires && notes[i].hauteur >= 0 && notes[i].hauteur <= 127
                && ! (ligne == compost_plugin::partieFx
                      && (compost_plugin::relanceFxMuette (tableJouee, notes[i].hauteur, toursAvantSaut + toursLigne[l])
                          || entreeFxDejaJouee (notes, n, notes[i], debutTour + notes[i].debut * longueurCase))))
                attaquerLigne (canalDeLigne (ligne), notes[i].hauteur, velociteNote (ligne, notes[i]), fin, echantillon);
        }
    }
}

void PluginProcessor::reprendreOrnements (double date, int echantillon) noexcept
{
    // Etape AF : entrerCase rattaque les frappes commencees avant "date" qui sonnent encore ; la voix du haut qu'un
    // ornement laisse a la ligne en fait autant (les autres lignes ne se reprennent pas ici, comme avant).
    const double cycle = tableJouee.cases * longueurCase;
    for (int l = 0; l < nbLignes; ++l)
    {
        if (lignesJouees[l] != compost_plugin::partieOrnements)
            continue;
        int n = 0;
        const auto* notes = compost_plugin::ligneDe (tableJouee, compost_plugin::partieOrnements, n);
        const double debutTour = origine + static_cast<double> (toursLigne[l]) * cycle;
        for (int i = 0; i < indicesLigne[l] && i < n; ++i)
        {
            const double fin = debutTour + juce::jmin ((notes[i].fin * longueurCase), cycle);
            if (fin > date + epsilonNoires && notes[i].hauteur <= 127)
                attaquerLigne (canalDeLigne (compost_plugin::partieOrnements), notes[i].hauteur, velociteNote (compost_plugin::partieOrnements, notes[i]),
                               fin, echantillon);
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
    if (! dansLaSuite) // etape BG : un accord commence (ou la lecture entre dans un accord) : il part en OSC, une fois
        oscAccord (echantillon, false);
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
            else if (m.isController() && (m.getControllerNumber() == 7 || m.getControllerNumber() == 11))
                gainCible[juce::jlimit (1, 16, m.getChannel()) - 1] = static_cast<float> (m.getControllerValue()) / 127.0f; // etape AK
            else if (m.isPitchWheel()) // etape AM : la molette, a l'etendue reglee (2 si eteinte) ; etape BH : celle de l'accordage
            {
                const int e = micro.enMarche() ? micro.etendue() : etendueBend() > 0 ? etendueBend() : compost::etendueBendDefaut;
                const double demiTons = static_cast<double> (m.getPitchWheelValue() - compost::centreBend) / compost::centreBend * e;
                facteurCanal[juce::jlimit (1, 16, m.getChannel()) - 1] = std::pow (2.0, demiTons / 12.0);
            }
        }
        for (int c = 0; c < 16; ++c)
            gainCanal[c] += (gainCible[c] - gainCanal[c]) * coefGain;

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
            somme += v.niveau * v.enveloppe * gainCanal[juce::jlimit (1, 16, v.canal) - 1]
                     * static_cast<float> (std::sin (a) + 0.3 * std::sin (2.0 * a) + 0.15 * std::sin (3.0 * a));
            v.phase += v.increment * facteurCanal[juce::jlimit (1, 16, v.canal) - 1];
            if (v.phase >= 1.0)
                v.phase -= std::floor (v.phase);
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
    osc.debutBloc(); // etape BG
    buffer.clear();
    sortieMidi.clear();
    relacherMessages (0); // etape AM : contournement, les CC reviennent a 127
    relacherBend (0);     // et la molette au centre
    etendueAnnoncee = -1;
    for (auto& f : facteurCanal)
        f = 1.0;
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
    osc.pousserNotes (sortieMidi, frequence, oscEnvoie()); // etape BG : les fins de notes partent aussi en OSC
    // Etape BH : contournement, ce qui sonne accorde s'arrete sur son canal de sortie, les molettes reviennent au centre.
    micro.traiter (sortieMidi, tamponMicro, ecartsJoues(), false, choix (pMicroSortie, 1));
    sortieMidi.swapWith (tamponMicro);
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
    portVirtuel.pousser (sortieMidi, frequence, pPort->load() > 0.5f && ! isNonRealtime());
    if (oscLecture)
        osc.pousserTransport (false, oscCommun());
    oscLecture = false;
    oscRecaler = true;
    oscAccordDebut = std::numeric_limits<std::int64_t>::min();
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
    osc.debutBloc(); // etape BG : les dates OSC de ce bloc suivent celles du bloc d'avant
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
        const int nappeLue = choix (pNappe, 1); // etape AN
        const int contrechantLu = choix (pContrechant, 1); // etape AO
        const int fxLu = choix (pFx, 1); // etape CF
        const bool relu = etatRelu.exchange (false); // etat relu : tout bouge ensemble, il fait foi
        const bool roleBouge = partieLue != partieAudio || roleLu != roleAudio;
        // 0.10.0 : un etat relu fait foi meme si "partie" y vaut deja celle du moment (le device Max l'envoie avant l'etat) :
        // "role", qui bouge alors seul, faisait jouer la Basse a une piste Arpege ou Melodie, hors de son muet.
        if (partieLue != partieAudio || relu)
            roleEffectif = partieLue;
        else if (roleLu != roleAudio)
            roleEffectif = roleLu;
        // Etape V : "batterie" qui bouge fait foi ; "partie" ou "role" qui bougent seuls (device Max, automation)
        // l'eteignent tout de suite, ici, a la position du bloc (la minuterie ne recale le reglage qu'apres, et pas a
        // l'export hors temps reel : l'export sonne comme l'ecoute). Etape AN, AO : "nappe" et "contrechant" pareil ;
        // allumer l'un eteint les autres (la minuterie recale les reglages ensuite).
        const int lus[4] = { batterieLue, nappeLue, contrechantLu, fxLu }; // etape CF : + fx
        int* audios[4] = { &batterieAudio, &nappeAudio, &contrechantAudio, &fxAudio };
        bool* effectifs[4] = { &batterieEffective, &nappeEffective, &contrechantEffectif, &fxEffectif };
        int gagnant = -1;
        for (int i = 0; i < 4; ++i)
        {
            if (lus[i] != *audios[i] || relu)
            {
                *effectifs[i] = lus[i] == 1;
                if (lus[i] == 1 && lus[i] != *audios[i] && ! relu)
                    gagnant = i;
            }
            else if (roleBouge)
                *effectifs[i] = false;
        }
        if (gagnant >= 0)
            for (int i = 0; i < 4; ++i)
                if (i != gagnant)
                    *effectifs[i] = false;
        roleAudio = roleLu;
        partieAudio = partieLue;
        for (int i = 0; i < 4; ++i)
            *audios[i] = lus[i];
    }
    // Etape V : la piste joue la batterie quel que soit "partie".
    const int r = batterieEffective ? compost_plugin::partieBatterie
                  : nappeEffective      ? compost_plugin::partieNappe       // etape AN
                  : contrechantEffectif ? compost_plugin::partieContrechant // etape AO
                  : fxEffectif          ? compost_plugin::partieFx          // etape CF
                                        : roleEffectif;
    // Etape AA : "Tous les roles" sur une piste qui ne joue pas la batterie (une piste Batterie joue seule, canal 10).
    const bool tous = choix (pSortie, 1) == 1 && r != compost_plugin::partieBatterie;
    if (r != roleJoue || tous != joueTout)
    {
        roleJoue = r;
        joueTout = tous;
        reprise = true;
        std::fill (std::begin (jeuxEnvoyes), std::end (jeuxEnvoyes), 0); // le jeu de sons du role se redit, a l'arret aussi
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
    int num = 4, den = 4; // etape AL : la signature (3/4 et 6/8 durent pareil, ils ne se jouent pas pareil)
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
            // Etape BG : le debut de la derniere mesure et son numero (OSC : mesure et temps justes si la signature change)
            const auto barre = position->getPpqPositionOfLastBarStart();
            const auto numeroBarre = position->getBarCount();
            oscBarreConnue = barre.hasValue() && numeroBarre.hasValue() && std::isfinite (*barre);
            if (oscBarreConnue)
            {
                oscBarreDebut = *barre;
                oscBarre = *numeroBarre;
            }
            if (const auto sig = position->getTimeSignature())
                if (sig->numerator >= 1 && sig->numerator <= 64 && sig->denominator >= 1 && sig->denominator <= 64)
                {
                    mesure = 4.0 * sig->numerator / sig->denominator;
                    num = sig->numerator;
                    den = sig->denominator;
                }
        }
    if (mesure != mesureNoires || num != mesureNum || den != mesureDen)
    {
        mesureNoires = mesure;
        mesureNum = num;
        mesureDen = den;
        vuSignature = (num << 8) | den; // etape AL : un seul atomique, le chef ne lit jamais une moitie de signature
        vuMesureNoires = mesure;
        reprise = true;
    }

    if (! lecture)
    {
        relacherMessages (0); // etape AK : a l'arret, chaque CC envoye revient a 127
        relacherBend (0);     // etape AM : la molette revient au centre
        etendueAnnoncee = -1; // et l'etendue se redit au depart suivant
        envoyerJeuxSons (tableRecue, 0); // un preset pose a l'arret : le son change tout de suite
        toutCouper (0); // rien si rien ne sonne ; sinon les note-off (arret, ou prepareToPlay rappele)
        enLecture = false;
        if (oscLecture) // etape BG : l'arret part en OSC
            osc.pousserTransport (false, oscCommun());
        oscLecture = false;
        oscRecaler = true;
        oscAccordDebut = std::numeric_limits<std::int64_t>::min();
    }
    else
    {
        const double ppqParEchantillon = bpm / (60.0 * frequence);
        // Etape BG : le depart part en OSC, avant le premier accord et le premier temps. Allumee en pleine lecture : le
        // depart, puis l'accord en cours (plus bas). Coupee : le fil d'envoi dit lui-meme l'arret et la fin des notes.
        const bool oscAllumee = oscCommun() && ! oscLecture;
        if (oscAllumee)
        {
            osc.pousserTransport (true, true);
            oscLecture = true;
            oscRecaler = true;
            oscAccordDebut = std::numeric_limits<std::int64_t>::min();
        }
        else if (oscLecture && ! oscCommun())
            oscLecture = false;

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
            {
                adopter();
                envoyerJeuxSons (tableJouee, 0);
            }
            else
                instantane = true;
        }
        // Etape DB : partie avec une table vide (verrou pris au premier bloc), l'instance prend la premiere table des
        // qu'elle arrive, sans attendre la mesure ou le cycle.
        if (enLecture && tableJouee.cases <= 0 && tableRecue.cases > 0)
            instantane = true;
        if (! enLecture || reprise || instantane || std::abs (ppq - ppqAttendu) > tolerancePpq)
        {
            // Depart ou saut : la grille repart du debut du morceau (etape X : l'origine d'une partie enchainee est
            // oubliee) ; un changement sur place la garde.
            if (! enLecture || std::abs (ppq - ppqAttendu) > tolerancePpq)
            {
                // 0.10.0 : une boucle de l'hote plus courte que la periode de la relance des FX : ses tours s'ajoutent, sinon le
                // tour de la relance ne viendrait jamais. Un depart repart de zero.
                if (! enLecture)
                    toursAvantSaut = 0;
                else if (const double cycle = tableJouee.cases * longueurCase; cycle > epsilonNoires && ppq < ppqAttendu)
                    toursAvantSaut += static_cast<std::int64_t> (std::floor ((ppqAttendu - origine) / cycle + epsilonNoires))
                                      - static_cast<std::int64_t> (std::floor (ppq / cycle + epsilonNoires));
                origine = 0.0;
                dateEntreeFx = -std::numeric_limits<double>::infinity(); // apres un saut, la meme date est un autre tour
                oscAccordDebut = std::numeric_limits<std::int64_t>::min(); // etape BG : apres un saut, l'accord se redit
            }
            toutCouper (0);
            adopter();
            if (! enLecture)
                entreeFxFaite = false; // un depart rejoue l'entree de la partie (une boucle de l'hote, non)
            if (! enLecture) // a chaque depart, les numeros se redisent
                std::fill (std::begin (jeuxEnvoyes), std::end (jeuxEnvoyes), 0);
            envoyerJeuxSons (tableJouee, 0);
            entrerCase (static_cast<std::int64_t> (std::floor ((ppq - origine) / longueurCase + epsilonNoires)), ppq, 0);
            reprendreLigne (ppq, 0);
            enLecture = true;
            // Etape AK : les messages repartent de ce point (les CC du role d'avant rendus a 127, puis chaque valeur renvoyee).
            curseurMessages = ppq;
            relacherMessages (0);
            // Etape AM : la molette repart du centre ; le point du moment (au milieu d'une glissade : sa valeur) suit.
            curseurBend = ppq;
            relacherBend (0);
        }

        // Etape AK : le curseur des messages ne reste jamais derriere le bloc (messages restes inactifs, table arrivee
        // apres le depart) : pas de rafale de points passes.
        // Un point tombe juste avant ce bloc (date arrondie a l'echantillon suivant) reste du : marge d'un pas.
        curseurMessages = juce::jmax (curseurMessages, ppq - compost::pasMessages);
        curseurBend = juce::jmax (curseurBend, ppq - compost::pasBend); // etape AM : de meme pour la molette
        // Les evenements du bloc, dans l'ordre des dates : fins de notes, frappes du motif, changements de case.
        for (int garde = 0; garde < 4096; ++garde)
        {
            const double finCase = origine + static_cast<double> (caseCourante + 1) * longueurCase;
            double frappe = 0.0, noteLigne = 0.0;
            int ligneSuivante = -1;
            const bool aFrappe = prochaineFrappe (frappe);
            const bool aLigne = prochaineNoteLigne (noteLigne, ligneSuivante);
            double message = 0.0;
            const bool aMessage = prochainMessage (message); // etape AK
            double finNote = finCase;
            for (const auto& a : actives)
                if (a.tenue)
                    finNote = juce::jmin (finNote, a.fin);
            double date = juce::jmin (juce::jmin (finCase, aFrappe ? frappe : finCase, finNote), aLigne ? noteLigne : finCase);
            // Etape AK : un message a la meme date passe avant (le synthe a sa valeur quand la note attaque).
            // Sauf a une fin de case ou une nouvelle table sera prise : elle d'abord, le message lit la nouvelle table.
            const bool messageDAbord = aMessage && message <= date + epsilonNoires
                                       && ! (finCase <= message + epsilonNoires && tableRecue.numero != tableJouee.numero);
            if (messageDAbord)
                date = juce::jmin (date, message);
            // Etape AM : la molette a la meme date passe avant aussi (la note qui glisse attaque deja tournee). Meme exception
            // a une fin de case ou une nouvelle table sera prise.
            double bend = 0.0;
            const bool bendDAbord = prochainBend (bend) && bend <= date + epsilonNoires
                                    && ! (finCase <= bend + epsilonNoires && tableRecue.numero != tableJouee.numero);
            if (bendDAbord)
                date = juce::jmin (date, bend);
            const int e = echantillonDe (date);
            if (e >= numSamples)
                break;
            const int ech = juce::jmax (0, e);

            if (bendDAbord && (! messageDAbord || bend <= message))
            {
                // La note de la melodie qui finit a cette date s'arrete d'abord (comme a l'export) : sa queue ne glisse pas.
                for (auto& a : actives)
                    if (a.tenue && a.canal == roleMelodie + 1 && a.fin <= bend + epsilonNoires)
                    {
                        a.tenue = false;
                        sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), ech);
                    }
                envoyerBend (bend, ech);
                curseurBend = bend + 1.0e-6; // le point suivant de la glissade
            }
            else if (messageDAbord)
            {
                envoyerMessages (message, ech);
                curseurMessages = message + 1.0e-6; // le point suivant (grille ou kick)
            }
            else if (finCase <= date + epsilonNoires)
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
                    envoyerJeuxSons (tableJouee, ech); // avant les notes de la nouvelle table
                    suivante = static_cast<std::int64_t> (std::floor ((finCase - origine) / longueurCase + epsilonNoires));
                }
                entrerCase (suivante, finCase, ech, ! nouvelle);
                if (nouvelle)
                {
                    placerLigne (finCase); // la ligne de la nouvelle table, a partir de cette date
                    reprendreOrnements (finCase, ech); // etape AF : la voix du haut d'un accord deja commence, comme ses frappes
                }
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

        if (oscAllumee)
            oscAccord (0, false); // etape BG : l'accord en cours, s'il n'est pas deja parti dans ce bloc
        oscTemps (ppq, ppqParEchantillon, numSamples, bpm); // etape BG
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

    osc.pousserNotes (sortieMidi, frequence, oscEnvoie()); // etape BG : de meme pour l'OSC (avant l'accordage : canaux des roles)
    // Etape BH : l'accordage, en dernier (le temoin, l'hote et le port recoivent les notes accordees).
    micro.traiter (sortieMidi, tamponMicro, ecartsJoues(), microActif(), choix (pMicroSortie, 1));
    sortieMidi.swapWith (tamponMicro);
    vuAccordage.store (microActif() ? (tableJouee.cases > 0 ? tableJouee.accordage : tableRecue.accordage) : 0, std::memory_order_relaxed);
    rendreTemoin (buffer);
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
    portVirtuel.pousser (sortieMidi, frequence, pPort->load() > 0.5f && ! isNonRealtime()); // copie sans verrou ; l'envoi est sur un autre fil
}

void PluginProcessor::oscTemps (double ppq, double ppqParEchantillon, int numSamples, double bpm) noexcept
{
    // Etape BG : chaque temps du bloc (unite du denominateur de la mesure : la noire en 4/4, la croche en 6/8) part en
    // OSC, avec sa mesure et son rang dans la mesure : depuis le debut de la derniere mesure de l'hote s'il le donne, sinon
    // depuis le ppq 0. Un saut, une boucle ou un depart : on se recale et le temps en cours part au debut du bloc.
    if (! oscCommun())
    {
        oscRecaler = true;
        return;
    }
    const double temps = 4.0 / juce::jlimit (1, 64, mesureDen);
    const int parMesure = juce::jlimit (1, 64, mesureNum);
    const double mesure = temps * parMesure;
    const auto annoncer = [&] (std::int64_t k, int echantillon)
    {
        const double date = static_cast<double> (k) * temps;
        std::int64_t m = 0;
        int t = 0;
        if (oscBarreConnue && date >= oscBarreDebut - mesure)
        {
            const double rel = date - oscBarreDebut;
            const auto dm = static_cast<std::int64_t> (std::floor (rel / mesure + 1.0e-9));
            m = oscBarre + dm + 1;
            t = static_cast<int> (std::floor ((rel - static_cast<double> (dm) * mesure) / temps + 1.0e-9)) + 1;
        }
        else
        {
            if (k < 0)
                return;
            m = k / parMesure + 1;
            t = static_cast<int> (k % parMesure) + 1;
        }
        if (m < 1)
            return;
        osc.pousserPosition (echantillon, frequence, static_cast<int> (juce::jmin<std::int64_t> (m, 32767)), juce::jlimit (1, parMesure, t), bpm, true);
    };
    const double attendu = static_cast<double> (oscProchainTemps) * temps;
    if (oscRecaler || attendu < ppq - 1.0e-6 || attendu - ppq > temps + 1.0e-6)
    {
        const auto k = static_cast<std::int64_t> (std::floor (ppq / temps + 1.0e-9));
        annoncer (k, 0);
        oscProchainTemps = k + 1;
        oscRecaler = false;
    }
    const double fin = ppq + numSamples * ppqParEchantillon;
    for (int garde = 0; garde < 256; ++garde)
    {
        const double date = static_cast<double> (oscProchainTemps) * temps;
        if (date >= fin - 1.0e-9)
            break;
        annoncer (oscProchainTemps, juce::jlimit (0, numSamples - 1, static_cast<int> (std::ceil ((date - ppq) / ppqParEchantillon - 1.0e-6))));
        ++oscProchainTemps;
    }
}

void PluginProcessor::oscAccord (int echantillon, bool force) noexcept
{
    // Etape BG : l'accord de la case jouee part en OSC, une fois par accord (debut de l'accord en cases et numero de table) :
    // une reprise sur place (muet, role, sortie) ne le redit pas ; "force" : entree dans un accord apres un depart ou un saut.
    const int cases = tableJouee.cases;
    if (! oscCommun() || caseCourante < 0 || cases <= 0 || cases > compost_plugin::casesMax)
        return;
    const int k = static_cast<int> (((caseCourante % cases) + cases) % cases);
    const std::int64_t debut = caseCourante - compost_plugin::suiteDe (tableJouee, k);
    if (! force && debut == oscAccordDebut && tableJouee.numero == oscAccordTable)
        return;
    oscAccordDebut = debut;
    oscAccordTable = tableJouee.numero;
    osc.pousserAccord (echantillon, frequence, compost_plugin::caseDuCycle (tableJouee, k) + 1, tableJouee.chiffrages[k],
                       tableJouee.fonctions[k], tableJouee.tension[k] / 100.0f, true);
}

bool PluginProcessor::memeJeu (const compost_plugin::Table& a, const compost_plugin::Table& b) const noexcept
{
    if (a.cases != b.cases || a.cases <= 0 || a.cases > compost_plugin::casesMax || a.accordsParMesure != b.accordsParMesure
        || a.mesuresParAccord != b.mesuresParAccord || a.mesureLignes != b.mesureLignes || a.mesureNum != b.mesureNum
        || a.mesureDen != b.mesureDen)
        return false;
    const auto memeLigne = [&] (int partie)
    {
        int na = 0, nb = 0;
        const auto* la = compost_plugin::ligneDe (a, partie, na);
        const auto* lb = compost_plugin::ligneDe (b, partie, nb);
        if (partie == compost_plugin::partieFx && a.relanceFxTours != b.relanceFxTours)
            return false;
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
    // Etape DB : la lecture fait taire les voix du motif pendant la mesure coupee ; les lignes sont coupees dans la table.
    const bool memeCoupure = a.coupureDebut == b.coupureDebut && a.coupureFin == b.coupureFin;
    const auto memeBasse = [&]
    {
        if ((a.nbBasse > 0) != (b.nbBasse > 0))
            return false;
        return a.nbBasse > 0 ? memeLigne (compost_plugin::partieBasse) : (memeCoupure && memeMotif() && memesVoix (0, 0));
    };
    // Etape AF : les ornements (voix laissees a la ligne, et la ligne) font partie du jeu des accords.
    const auto memesAccords = [&] {
        return memeCoupure && memeMotif() && memesVoix (1, compost_plugin::voixTable - 1) && std::memcmp (a.sansVoix, b.sansVoix, sizeof a.sansVoix) == 0
               && memeLigne (compost_plugin::partieOrnements);
    };
    if (joueTout)
        return memeBasse() && memesAccords() && memeLigne (compost_plugin::partieArpege) && memeLigne (compost_plugin::partieMelodie)
               && memeLigne (compost_plugin::partieBatterie) && memeLigne (compost_plugin::partieNappe)
               && memeLigne (compost_plugin::partieContrechant)
               && (muetAudio (roleFx) || memeLigne (compost_plugin::partieFx)); // etape CF : des FX muets ne coupent rien
    switch (roleJoue)
    {
        case roleBasse: return memeBasse();
        case roleArpege: return memeLigne (compost_plugin::partieArpege);
        case roleMelodie: return memeLigne (compost_plugin::partieMelodie);
        case roleBatterie: return memeLigne (compost_plugin::partieBatterie);
        case roleNappe: return memeLigne (compost_plugin::partieNappe); // etape AN
        case roleContrechant: return memeLigne (compost_plugin::partieContrechant); // etape AO
        case roleFx: return memeLigne (compost_plugin::partieFx); // etape CF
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
    static const char* const roles[] = { "Basse", "Accords", "Arpege", "Melodie", "Batterie", "Nappe", "Contrechant", "FX" };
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

juce::MidiMessageSequence PluginProcessor::sequenceDuRole (const compost_plugin::Table& table, int role, int canal, bool& notes) const
{
    notes = false;
    role = juce::jlimit (0, compost_plugin::nbRoles - 1, role);
    canal = juce::jlimit (1, 16, canal);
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
    const bool ligne = role == roleArpege || role == roleMelodie || role == roleBatterie || role == roleNappe // etape AN
                       || role == roleContrechant // etape AO
                       || role == roleFx          // etape CF
                       || (role == roleBasse && table.nbBasse > 0);
    const auto tick = [] (double noires) { return static_cast<double> (juce::roundToInt (noires * ticksParNoire)); };

    juce::MidiMessageSequence sequence, attaques;
    sequence.addEvent (juce::MidiMessage::textMetaEvent (3, nom), 0.0); // 3 = nom de piste
    // Etape AK (regle messages-sortie) : les messages de controle du role, sur le canal du clip, comme a la lecture ;
    // ajoutes avant les notes : a la meme date, le message passe avant la note.
    if (role < compost_plugin::rolesMessages && parCase > 0.0)
        if (const auto r = reglagesMessages (role); r.actif())
        {
            auto contexte = std::make_unique<compost_plugin::ContexteTable>();
            contexte->remplir (table, parCase, mesure);
            auto c = contexte->contexte;
            if (muet (roleBatterie))
                c.nbKicks = 0;
            for (const auto& m : compost::messagesDuCycle (r, c))
                sequence.addEvent (juce::MidiMessage::controllerEvent (canal, r.numero, m.valeur), tick (m.date));
        }
    // Etape CF : la courbe des FX, comme a la lecture.
    if (role == roleFx && table.ccFx > 0 && (table.nbRampesFx > 0 || table.relanceFxTours == 1) && parCase > 0.0)
    {
        auto contexte = std::make_unique<compost_plugin::ContexteTable>();
        contexte->remplir (table, parCase, mesure);
        std::vector<compost::RampeFx> rampes (contexte->rampesFx, contexte->rampesFx + contexte->nbRampesFx);
        if (table.relanceFxTours == 1) // la relance ne va dans le clip (un cycle) que si elle joue a chaque tour
            rampes.insert (rampes.end(), contexte->rampesRelance, contexte->rampesRelance + contexte->nbRampesRelance);
        for (const auto& m : compost::messagesFx (rampes, contexte->contexte.cycle))
            sequence.addEvent (juce::MidiMessage::controllerEvent (canal, contexte->ccFx, m.valeur), tick (m.date));
    }
    for (const auto& n : ligne ? compost_plugin::notesDeLigne (table, role, mesure) : compost_plugin::notesDuRole (table, voixDuRole, tenir, mesure))
    {
        const int h = juce::jlimit (0, 127, n.hauteur);
        int centiemes = 100; // etape AE : les accords prennent la velocite de leur case (les lignes ont deja la leur)
        if (! ligne && parCase > 0.0)
        {
            const int k = static_cast<int> (std::floor (n.debut / parCase + 1.0e-9)) % table.cases;
            centiemes = table.nuance[juce::jlimit (0, compost_plugin::casesMax - 1, k)] > 0 ? table.nuance[juce::jlimit (0, compost_plugin::casesMax - 1, k)] : 100;
        }
        const int velocite = role == roleBatterie || role == roleFx ? juce::jlimit (1, 127, n.force) // etape CF : les FX aussi
                                                  : juce::jlimit (1, 127, reference * n.force * centiemes / (compost::forceAttaque * 100));
        // Etape AM : a la meme date, les fins de notes, puis la molette, puis les attaques (MidiMessageSequence range un
        // ajout apres ceux de meme date) : les attaques attendent la molette.
        attaques.addEvent (juce::MidiMessage::noteOn (canal, h, static_cast<juce::uint8> (velocite)), tick (n.debut));
        notes = true;
        sequence.addEvent (juce::MidiMessage::noteOff (canal, h), tick (n.fin));
    }
    // Etape AM (regle melodie-bend) : la molette de la melodie, comme a la lecture : le RPN 0 au debut, puis chaque glissade
    // (apres les fins de notes, avant les attaques a la meme date). Le clip finit au centre.
    if (role == roleMelodie && etendueBend() > 0)
    {
        const auto notesMelodie = compost_plugin::notesDeLigne (table, role, mesure);
        std::vector<compost::NoteRythmee> notesBend;
        for (const auto& n : notesMelodie)
            notesBend.push_back ({ n.debut, n.fin, 0, n.hauteur, compost::forceAttaque });
        std::stable_sort (notesBend.begin(), notesBend.end(), [] (const auto& a, const auto& b) { return a.debut < b.debut; });
        compost::ReglagesBend rb;
        rb.actif = true;
        rb.etendue = etendueBend();
        const auto g = compost::glissadesDeLigne (notesBend, rb);
        unsigned char rpn[18] {};
        compost::octetsRpnEtendue (canal - 1, rb.etendue, rpn);
        for (int i = 0; i < 6; ++i)
            sequence.addEvent (juce::MidiMessage::controllerEvent (canal, rpn[3 * i + 1], rpn[3 * i + 2]), 0.0);
        compost::ContexteBend cb;
        cb.glissades = g.data();
        cb.nb = static_cast<int> (g.size());
        cb.etendue = rb.etendue;
        for (const auto& m : compost::messagesBend (cb))
            sequence.addEvent (juce::MidiMessage::pitchWheel (canal, m.valeur), tick (m.date));
    }
    for (int i = 0; i < attaques.getNumEvents(); ++i)
        sequence.addEvent (attaques.getEventPointer (i)->message);
    sequence.updateMatchedPairs();
    sequence.addEvent (juce::MidiMessage::endOfTrack(), tick (table.cases * parCase)); // le cycle pile
    return sequence;
}

juce::File PluginProcessor::ecrireClip (int role) const
{
    const auto table = tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return {};
    role = juce::jlimit (0, compost_plugin::nbRoles - 1, role);
    constexpr int ticksParNoire = 960;
    const auto nom = nomDuClip (table, role);
    const int canal = role == roleBatterie ? compost_plugin::canalBatterie : 1; // batterie : canal 10 (regle batterie-gm)
    bool notes = false;
    const auto sequence = sequenceDuRole (table, role, canal, notes);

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
    {
        const juce::ScopedLock v (verrouClip); // etape BE : relache sur la fenetre, ce clip ne se relit pas
        clipEcrit = cible;
    }
    flux->flush();
    return cible;
}

bool PluginProcessor::ecrireCycle (const juce::File& cible, double bpm, juce::String& erreur) const
{
    // Etape BC (CHAINE-7.md ; regle application-export) : le cycle entier, un fichier MIDI de format 1. Piste 1 : tempo,
    // signature et nom du morceau ; puis une piste par role pose et non muet qui joue au moins une note, sur son canal
    // (basse 1, accords 2, arpege 3, melodie 4, nappe 5, contrechant 6, fx 8, batterie 10), dans l'ordre des roles. Chaque
    // piste est le clip du role (ecrireClip) a son canal pres. Fil de message.
    const auto table = tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
    {
        erreur = juce::String::fromUTF8 ("Rien à exporter : le chef n'a pas encore composé.");
        return false;
    }
    constexpr int ticksParNoire = 960;
    const int signature = vuSignature.load();
    const int num = juce::jlimit (1, 64, signature >> 8), den = juce::jlimit (1, 64, signature & 0xff);
    if (! (bpm > 1.0 && bpm < 1000.0))
        bpm = 120.0;

    juce::MidiFile fichier;
    fichier.setTicksPerQuarterNote (ticksParNoire);
    juce::MidiMessageSequence conduite;
    conduite.addEvent (juce::MidiMessage::textMetaEvent (3, "Compost"), 0.0);
    conduite.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / bpm)), 0.0);
    {
        // Signature ecrite a la main : timeSignatureMetaEvent de JUCE pose 1 horloge par clic et 96 triples croches par
        // noire ; la norme attend 24 et 8 (ce qu'ecrivent les DAW).
        int puissance = 0;
        while ((1 << (puissance + 1)) <= den)
            ++puissance;
        const juce::uint8 octets[] = { 0xff, 0x58, 0x04, static_cast<juce::uint8> (num), static_cast<juce::uint8> (puissance), 24, 8 };
        conduite.addEvent (juce::MidiMessage (octets, static_cast<int> (sizeof (octets))), 0.0);
    }
    const double mesure = vuMesureNoires.load();
    const double fin = static_cast<double> (juce::roundToInt (table.cases * compost_plugin::noiresParCase (table, mesure) * ticksParNoire));
    conduite.addEvent (juce::MidiMessage::endOfTrack(), fin);
    fichier.addTrack (conduite);

    const int posees = porteesVues();
    int pistes = 0;
    for (int role = 0; role < compost_plugin::nbRoles; ++role)
    {
        if ((posees & (1 << role)) == 0 || muet (role))
            continue;
        bool notes = false;
        const auto sequence = sequenceDuRole (table, role, canalDeLigne (role), notes);
        if (! notes)
            continue;
        fichier.addTrack (sequence);
        ++pistes;
    }
    if (pistes == 0)
    {
        erreur = juce::String::fromUTF8 ("Rien à exporter : aucun rôle ne joue (tous muets ou retirés).");
        return false;
    }

    cible.getParentDirectory().createDirectory();
    juce::TemporaryFile temporaire (cible); // ecrit a cote, puis remplace : un fichier ouvert ailleurs n'est pas abime
    {
        auto flux = temporaire.getFile().createOutputStream();
        if (flux == nullptr || flux->failedToOpen() || ! fichier.writeTo (*flux, 1))
        {
            erreur = juce::String::fromUTF8 ("Impossible d'écrire ") + cible.getFullPathName();
            return false;
        }
        flux->flush();
    }
    if (! temporaire.overwriteTargetFileWithTemporary())
    {
        erreur = juce::String::fromUTF8 ("Impossible de remplacer ") + cible.getFullPathName();
        return false;
    }
    return true;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}
