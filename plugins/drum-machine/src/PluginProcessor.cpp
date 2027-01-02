#include "PluginProcessor.h"
#include "De.h"
#include "ExportAudio.h"
#include "PluginEditor.h"
#include "Sequenceur.h"
#include "Fusion.h"

using namespace ddm;

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 2; // 2 : le sequenceur (SEQUENCEUR, MEMOIRES_SONS)

juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

/** Horloge commune a tous les plugins Droz (boson.h) : depuis le demarrage, jamais une date. */
uint64_t maintenantMs() noexcept { return (uint64_t) juce::Time::getMillisecondCounter() + 1; }

constexpr const char* suffixesKit[] = { "m1", "m2", "m3", "m4", "m5", "m6", "m7", "m8", "m9", "m10", "m11", "m12", "niveau", "pan", "delai", "reverb" }; // ce que la photo du kit garde
constexpr size_t maxHistorique = 50;

} // namespace

PluginProcessor::PluginProcessor (bool sansBoson)
    : AudioProcessor ([] {
          BusesProperties b;
          b = b.withInput ("Basse", juce::AudioChannelSet::stereo(), false).withOutput ("Principale", juce::AudioChannelSet::stereo(), true);
          for (int i = 1; i <= nbSortiesSeparees; ++i)
              b = b.withOutput ("Sortie " + juce::String (i), juce::AudioChannelSet::stereo(), false);
          return b;
      }()),
      apvts (*this, nullptr, "ETAT", createLayout()),
      horsLigne (sansBoson)
{
    auto lien = [this] (const juce::String& nom) { return apvts.getRawParameterValue (nom); };
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& l = liens[(size_t) i];
        for (int m = 0; m < nbMacros; ++m)
            l.m[(size_t) m] = lien (id (i, "m") + juce::String (m + 1));
        l.niveau = lien (id (i, "niveau"));
        l.pan = lien (id (i, "pan"));
        l.delai = lien (id (i, "delai"));
        l.reverb = lien (id (i, "reverb"));
        l.coupe = lien (id (i, "coupe"));
        l.solo = lien (id (i, "solo"));
    }
    pFiltre = lien ("kit_filtre");
    pDisto = lien ("kit_disto");
    pClipper = lien ("kit_clipper");
    pPunch = lien ("kit_punch");
    pGrave = lien ("kit_grave");
    pCourt = lien ("kit_court");
    pSale = lien ("kit_sale");
    pLoin = lien ("kit_loin");
    pLargeur = lien ("kit_largeur");
    pBasse = lien ("kit_basse");
    pVolume = lien ("volume");
    pTaille = lien ("reverb_taille");
    pTon = lien ("reverb_ton");
    pTemps = lien ("delai_temps");
    pEcart = lien ("varier_ecart");
    pRetour = lien ("delai_retour");

    if (! horsLigne) // avant les relais du sequenceur, qui a son propre mappeur
        mappeur = std::make_unique<droz::boson::Mappeur> (*this, droz::boson::Source::drumMachine, "Drum Machine");
    creerSequenceur();

    do
        instance = (uint64_t) juce::Random::getSystemRandom().nextInt64() & 0xffffffffffffull;
    while (instance == 0);
    curseur = boson.teteActuelle();

    // Le kit de depart : ses valeurs sont aussi les valeurs par defaut des parametres.
    const auto& pret = kitDeDepartPret();
    kit.r = pret.r;
    kit.kit = kitDeDepart().id;
    kit.nomKit = fr (kitDeDepart().nom);
    for (int i = 0; i < nbPistes; ++i)
    {
        kit.extra[(size_t) i].son = kitDeDepart().sons[i];
        kit.extra[(size_t) i].macros = pret.macros[(size_t) i];
    }
    {
        const juce::ScopedLock l (verrou);
        pousser();
    }
    for (auto* q : getParameters())
        q->addListener (this);
    dansPhoto.assign ((size_t) getParameters().size(), false);
    auto suivre = [this] (const juce::RangedAudioParameter* q) { dansPhoto[(size_t) q->getParameterIndex()] = true; };
    for (int i = 0; i < nbPistes; ++i)
        for (const char* s : suffixesKit)
            suivre (parametre (i, s));
    for (const char* s : { "reverb_taille", "reverb_ton" })
        suivre (apvts.getParameter (s));
    figer();
    accorder();
    if (mappeur != nullptr)
        mappeur->telecommander (instance, [this] (int note) { commanderTablette (note); }, [this] { etiqueterTablette(); });
    if (! horsLigne)
        startTimer (40);
}

PluginProcessor::~PluginProcessor()
{
    exportAudio.reset();
    stopTimer();
    mappeur.reset();
    detacherSequenceur();
    for (auto* q : getParameters())
        q->removeListener (this);
    kits.quitter (instance);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    // Les identifiants et leur numero de version ne changent JAMAIS apres une sortie.
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto reel = [] (const juce::String& ident, const juce::String& nom, float a, float b, float defaut, const char* unite) {
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ident, 1 }, nom, juce::NormalisableRange<float> (a, b, 0.01f), defaut,
                                                            juce::AudioParameterFloatAttributes().withLabel (unite).withStringFromValueFunction ([b] (float v, int) {
                                                                return juce::String (v, b <= 24.0f ? 1 : 0);
                                                            }));
    };
    auto choix = [] (const juce::String& ident, const juce::String& nom, const juce::StringArray& c, int defaut) {
        return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ident, 1 }, nom, c, defaut);
    };

    layout.add (reel ("kit_filtre", "Kit : Filtre", -100, 100, 0, "%"));
    layout.add (reel ("kit_disto", "Kit : Disto", 0, 100, 0, "%"));
    layout.add (reel ("kit_clipper", "Kit : Clipper", 0, 100, 0, "%"));
    layout.add (reel ("kit_punch", "Kit : Punch", -100, 100, 0, "%"));
    layout.add (reel ("kit_grave", "Kit : Grave", -100, 100, 0, "%"));
    layout.add (reel ("kit_court", "Kit : Court", 0, 100, 0, "%"));
    layout.add (reel ("kit_sale", "Kit : Grain", 0, 100, 0, "%"));
    layout.add (reel ("kit_loin", "Kit : Loin", 0, 100, 0, "%"));
    layout.add (reel ("kit_largeur", "Kit : Largeur", 0, 200, 100, "%"));
    layout.add (reel ("kit_basse", "Kit : Basse libre", 0, 100, 0, "%"));
    layout.add (reel ("volume", "Volume", -60, 6, 0, "dB"));
    layout.add (reel ("reverb_taille", "Reverb : Taille", 0, 100, juce::roundToInt (kitDeDepart().taille * 100.0f), "%"));
    layout.add (reel ("reverb_ton", "Reverb : Ton", 0, 100, juce::roundToInt (kitDeDepart().ton * 100.0f), "%"));
    layout.add (reel ("varier_ecart", fr ("Varier : Écart"), 0, 100, 40, "%"));
    layout.add (choix ("delai_temps", fr ("Délai : Temps"), { "1/16", fr ("1/16 pointé"), "1/8", "1/4 triolet", fr ("1/8 pointé"), "1/4" }, 4));
    layout.add (reel ("delai_retour", fr ("Délai : Retour"), 0, 90, 35, "%"));

    const auto& pret = kitDeDepartPret();
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto k = (size_t) i;
        const juce::String nom = "Piste " + juce::String (i + 1) + " : ";
        auto groupe = std::make_unique<juce::AudioProcessorParameterGroup> ("piste" + juce::String (i + 1), "Piste " + juce::String (i + 1), " | ");
        for (int m = 0; m < nbBase; ++m)
            groupe->addChild (reel (id (i, "m") + juce::String (m + 1), nom + "Macro " + juce::String (m + 1), 0, 100, juce::roundToInt (pret.macros[k][(size_t) m] * 100.0f), "%"));
        groupe->addChild (reel (id (i, "niveau"), nom + "Niveau", -60, 12, pret.niveaux[k], "dB"));
        groupe->addChild (reel (id (i, "pan"), nom + "Panoramique", -100, 100, 0, "%"));
        groupe->addChild (reel (id (i, "delai"), nom + fr ("Délai"), 0, 100, juce::roundToInt (pret.delais[k] * 100.0f), "%"));
        groupe->addChild (reel (id (i, "reverb"), nom + "Reverb", 0, 100, juce::roundToInt (pret.reverbs[k] * 100.0f), "%"));
        groupe->addChild (choix (id (i, "coupe"), nom + "Muet", { "Non", "Oui" }, 0));
        groupe->addChild (choix (id (i, "solo"), nom + "Solo", { "Non", "Oui" }, 0));
        layout.add (std::move (groupe));
    }
    // A la suite de tout : Cosmogony garde ses prises par numero de reglage, un ajout au milieu les decalerait
    for (int i = 0; i < nbPistes; ++i)
    {
        const juce::String n (i + 1);
        auto groupe = std::make_unique<juce::AudioProcessorParameterGroup> ("piste" + n + "plus", "Piste " + n + " : autres macros", " | ");
        for (int m = nbBase; m < nbMacros; ++m)
            groupe->addChild (reel (id (i, "m") + juce::String (m + 1), "Piste " + n + " : Macro " + juce::String (m + 1), 0, 100, juce::roundToInt (pret.macros[(size_t) i][(size_t) m] * 100.0f), "%"));
        layout.add (std::move (groupe));
    }
    // 0.6 : le sequenceur et la page Live. Une macro nouvelle s'ajoute apres celles-ci.
    layout.add (choix ("seq_actif", fr ("Séquenceur"), { "Non", "Oui" }, 1));
    juce::StringArray nomsLive { "Aucune" };
    for (const auto& m : live::macros)
        nomsLive.add (fr (m.nom));
    layout.add (choix ("live_drop_macro", "Live : Macro du drop", nomsLive, 1 + live::rangMacro ("tension")));
    layout.add (reel ("live_drop_dose", "Live : Dose du drop", -100, 100, 45, "%"));
    layout.add (choix ("live_fill_macro", "Live : Macro des fills", nomsLive, 1 + live::rangMacro ("espace")));
    layout.add (reel ("live_fill_dose", "Live : Dose des fills", -100, 100, 25, "%"));
    for (int i = 0; i < live::nbLive; ++i)
        if (const auto* r = live::raccourci (i)) // il se lit comme sur sa page d'origine
            layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { idLive (i), 1 }, "Live : " + fr (live::macros[i].nom),
                                                                     juce::NormalisableRange<float> (live::macros[i].deuxSens ? -100.0f : 0.0f, 100.0f, 0.01f), 0.0f,
                                                                     juce::AudioParameterFloatAttributes().withLabel ("%")
                                                                         .withStringFromValueFunction ([r] (float v, int) { return juce::String (juce::roundToInt (live::lu (*r, v))); })
                                                                         .withValueFromStringFunction ([r] (const juce::String& t) { return live::position (*r, juce::jlimit (r->bas, r->haut, t.getFloatValue())); })));
        else
            layout.add (reel (idLive (i), "Live : " + fr (live::macros[i].nom), live::macros[i].deuxSens ? -100.0f : 0.0f, 100, 0, "%"));
    layout.add (choix ("son_actif", fr ("Synthèse"), { "Non", "Oui" }, 1));
    return layout;
}

//==============================================================================
// Kit (fil des messages, ou celui de l'hote pour l'etat)

void PluginProcessor::pousser()
{
    ++generation;
    Moteur::Samples vues {};
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto k = (size_t) i;
        if (envoyes[k] != kit.extra[k].audio)
        {
            if (envoyes[k] != nullptr)
                retires.push_back ({ envoyes[k], generation });
            envoyes[k] = kit.extra[k].audio;
        }
        if (envoyes[k] != nullptr)
            vues[k] = envoyes[k]->vue();
    }
    {
        const juce::SpinLock::ScopedLockType l (verrouAudio);
        aEnvoyer.r = kit.r;
        aEnvoyer.s = vues;
        aEnvoyer.generation = generation;
        aEnvoyer.neuf = true;
    }
    revision.fetch_add (1);
}

void PluginProcessor::modifier (const std::function<void (Modele&)>& f)
{
    rattraper();
    const juce::ScopedLock l (verrou);
    f (kit);
    pousser();
    dernierGeste = juce::Time::getMillisecondCounter();
    sale = true;
}

static juce::File fichierAffichage() { return Dossiers::dossierDonnees().getChildFile ("macros.txt"); }

void PluginProcessor::changerAffichage (const std::function<void (Affichage&)>& f)
{
    ouvrirAffichage(); // un projet ancien vient peut-etre d'etre recharge : on part du choix garde, pas de l'usine
    juce::String texte;
    {
        const juce::ScopedLock l (verrou);
        f (vueMacros);
        texte = vueMacros.versTexte();
    }
    fichierAffichage().getParentDirectory().createDirectory();
    fichierAffichage().replaceWithText (texte);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
    revision.fetch_add (1);
}

void PluginProcessor::ouvrirAffichage()
{
    const juce::ScopedLock l (verrou);
    if (std::exchange (affichageConnu, true))
        return;
    vueMacros = Affichage::depuisTexte (fichierAffichage().loadFileAsString());
    revision.fetch_add (1); // la tablette relit les macros montrees
}

void PluginProcessor::poser (const char* identifiant, float valeur)
{
    if (auto* p = apvts.getParameter (identifiant); p != nullptr && std::isfinite (valeur))
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
}

void PluginProcessor::poserParams (int piste, const Macros& m, float niveauDb, float delai, float reverb)
{
    auto met = [this, piste] (const juce::String& suffixe, float v) {
        if (auto* p = parametre (piste, suffixe.toRawUTF8()))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    for (int i = 0; i < nbMacros; ++i)
        met ("m" + juce::String (i + 1), m[(size_t) i] * 100.0f);
    met ("niveau", niveauDb);
    met ("delai", (float) juce::roundToInt (delai * 100.0f));
    met ("reverb", (float) juce::roundToInt (reverb * 100.0f));
}

/** Un kit d'usine dans un modele : les sorties choisies restent, elles vont avec le projet, pas avec le kit. */
void PluginProcessor::poserKit (Modele& m, const usine::Kit& k, const KitPret& pret)
{
    std::array<uint8_t, nbPistes> sorties {};
    for (int i = 0; i < nbPistes; ++i)
        sorties[(size_t) i] = m.r.pistes[(size_t) i].sortie;
    m.r = pret.r;
    m.kit = k.id;
    m.nomKit = fr (k.nom);
    m.places = Modele::sansPlaces();
    for (int i = 0; i < nbPistes; ++i)
    {
        m.r.pistes[(size_t) i].sortie = sorties[(size_t) i];
        m.extra[(size_t) i] = {};
        m.extra[(size_t) i].son = k.sons[i];
        m.extra[(size_t) i].macros = pret.macros[(size_t) i];
    }
}

void PluginProcessor::chargerKit (const usine::Kit& k)
{
    const auto pret = preparerKit (k);
    modifier ([&] (Modele& m) { poserKit (m, k, pret); });
    for (int i = 0; i < nbPistes; ++i)
    {
        poserParams (i, pret.macros[(size_t) i], pret.niveaux[(size_t) i], pret.delais[(size_t) i], pret.reverbs[(size_t) i]);
        if (auto* p = parametre (i, "pan"))
            p->setValueNotifyingHost (p->getDefaultValue());
    }
    poser ("reverb_taille", k.taille * 100.0f);
    poser ("reverb_ton", k.ton * 100.0f);
}

void PluginProcessor::chargerSon (int piste, const usine::Son& s)
{
    if (piste < 0 || piste >= nbPistes)
        return;
    Macros m {};
    modifier ([&] (Modele& k) {
        auto& p = k.r.pistes[(size_t) piste];
        auto& e = k.extra[(size_t) piste];
        m = usine::poserSon (p, s, true);
        k.relierVariantes();
        const bool ferme = e.cadenas;
        e = {};
        e.cadenas = ferme;
        e.son = s.id;
        e.macros = m;
        const auto* mere = k.mere (piste);
        const auto mm = mere != nullptr ? macros (p.varianteDe) : Macros {};
        if (mere != nullptr)
            usine::peser (p, m, mere, &mm); // depend des reglages du moment de la piste d'origine
        else
            p.trimDb = poidsSon (p, m, s.id, nullptr, nullptr);
    });
    for (int i = 0; i < nbMacros; ++i)
        if (auto* p = apvts.getParameter (id (piste, "m") + juce::String (i + 1)))
            p->setValueNotifyingHost (m[(size_t) i]);
}

void PluginProcessor::ajouterPiste (int piste, droz::kit::Son son, int groupe, const usine::Son& s, int laCase)
{
    if (piste < 0 || piste >= nbPistes)
        return;
    modifier ([&] (Modele& k) {
        if (laCase >= 0)
            k.echangerCases (laCase, laCase); // rien ne bouge autour : le rangement du moment est garde
        auto& p = k.r.pistes[(size_t) piste];
        p = {};
        p.active = 1;
        p.son = son;
        p.groupe = (uint8_t) juce::jlimit (0, droz::kit::maxGroupes - 1, groupe);
        p.note = noteLibre (k.r, piste, droz::kit::info (son).note);
        accorderHats (k.r, piste, droz::kit::Son::kick);
        auto& g = k.r.groupes[p.groupe];
        if (g.actif == 0)
        {
            g.actif = 1;
            g.couleur = p.groupe;
            droz::kit::copierNom (g.nom, droz::kit::nomGroupe (p.groupe));
        }
        k.places[(size_t) piste] = laCase >= 0 && laCase < nbPistes ? (int8_t) laCase : (int8_t) -1;
    });
    chargerSon (piste, s);
    poserParams (piste, macros (piste), 0.0f, 0.0f, envoiReverb (son, 0.1f));
    for (const char* suffixe : { "pan", "coupe", "solo" }) // la piste d'avant a pu les laisser regles
        if (auto* q = parametre (piste, suffixe))
            q->setValueNotifyingHost (q->getDefaultValue());
}

void PluginProcessor::retirerPiste (int piste)
{
    if (piste < 0 || piste >= nbPistes)
        return;
    modifier ([piste] (Modele& k) {
        k.r.pistes[(size_t) piste] = {};
        k.extra[(size_t) piste] = {};
        k.places[(size_t) piste] = -1;
        for (auto& p : k.r.pistes)
        {
            if (p.varianteDe == piste)
                p.varianteDe = -1;
            p.coupePistes = (uint16_t) (p.coupePistes & ~(1u << piste));
        }
        k.relierVariantes();
    });
}

bool PluginProcessor::chargerSample (int piste, const juce::File& f)
{
    if (piste < 0 || piste >= nbPistes)
        return false;
    const auto s = lireSample (f);
    if (s == nullptr)
        return false;
    modifier ([&] (Modele& k) {
        k.extra[(size_t) piste].sample = f.getFullPathName();
        k.extra[(size_t) piste].audio = s;
        k.extra[(size_t) piste].rogne = true;
        k.extra[(size_t) piste].yoy = {};
    });
    return true;
}

bool PluginProcessor::poserMatiere (int piste, const matieres::Info* quoi)
{
    if (piste < 0 || piste >= nbPistes)
        return false;
    modifier ([&] (Modele& k) {
        auto& e = k.extra[(size_t) piste];
        e.sample = quoi != nullptr ? matieres::cle (*quoi) : juce::String();
        e.audio = quoi != nullptr ? matieres::son (*quoi) : nullptr;
        e.rogne = true;
        e.yoy = {};
    });
    return true;
}

bool PluginProcessor::chargerEchantillon (int piste, const SamplePret& s)
{
    if (piste < 0 || piste >= nbPistes || s.audio == nullptr || s.proche == nullptr)
        return false;
    Macros m {};
    modifier ([&] (Modele& k) { k.poserSample (piste, s, m); });
    poserMacros (piste, m);
    return true;
}

//==============================================================================
// La snare de YoY
juce::File PluginProcessor::dossierSnares() { return Dossiers::dossierDonnees().getChildFile ("Snares YoY"); }

/** Le nom porte l'empreinte des reglages, et rien d'autre : le meme coup, le meme fichier, sur tous les ordinateurs. */
static juce::File fichierYoy (const juce::String& etat) { return PluginProcessor::dossierSnares().getChildFile ("Snare " + juce::String::toHexString (etat.hashCode64()) + ".wav"); }
static juce::String nomYoy (const juce::String& n) { return n == "Nouveau" || n.isEmpty() ? juce::String ("Droz Snare") : n; }

static SamplePtr coupYoy (const yoy::Snare& s)
{
    auto b = s.rendre();
    const int n = juce::jmin (b.getNumSamples(), (int) (secondesSample * yoy::frequence));
    if (n < 2 || b.getNumChannels() < 1 || ! (b.getMagnitude (0, n) > 1.0e-4f) || ! std::isfinite (b.getRMSLevel (0, 0, n)))
        return nullptr;
    auto a = std::make_shared<Sample>();
    a->frequence = yoy::frequence;
    // Le silence du debut s'en va, exactement comme a la relecture du fichier (lireSample)
    const float seuil = b.getMagnitude (0, n) * 0.001f;
    int silence = 0;
    for (bool muet = true; muet && silence < n - 2;)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            muet = muet && std::abs (b.getSample (c, silence)) < seuil;
        silence += muet ? 1 : 0;
    }
    a->audio.setSize (b.getNumChannels(), n - silence);
    for (int c = 0; c < b.getNumChannels(); ++c)
        a->audio.copyFrom (c, 0, b, c, silence, n - silence);
    return a;
}

static bool ecrireWav (const juce::File& f, const Sample& s)
{
    if (f.existsAsFile())
        return true; // le nom porte l'empreinte du son : le meme fichier, le meme coup
    if (! f.getParentDirectory().createDirectory())
        return false;
    const juce::TemporaryFile temporaire (f);
    {
        std::unique_ptr<juce::OutputStream> flux = temporaire.getFile().createOutputStream();
        if (flux == nullptr)
            return false;
        const auto w = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions {}.withSampleRate (s.frequence).withNumChannels (s.audio.getNumChannels()).withBitsPerSample (24));
        if (w == nullptr || ! w->writeFromAudioSampleBuffer (s.audio, 0, s.audio.getNumSamples()))
            return false;
    }
    return temporaire.overwriteTargetFileWithTemporary();
}

bool PluginProcessor::poserSnareYoy (int piste, const yoy::Snare& s, const juce::String& nomAvant)
{
    if (piste < 0 || piste >= nbPistes)
        return false;
    const auto a = coupYoy (s);
    if (a == nullptr)
        return false;
    const auto etat = s.etat();
    const auto nom = nomYoy (s.nom());
    const auto chemin = fichierYoy (etat).getFullPathName();
    CoupsYoy::garder (etat, a);
    const auto avant = modele();
    const auto i = (size_t) piste;
    const auto machine = avant.r.pistes[i].machine == Machine::clap ? Machine::clap : Machine::snare;
    const int d = a->audio.getNumChannels() > 1 ? 1 : 0;
    const auto pret = preparerAudio (a, machine, timbre::mesurerSon (a->audio.getReadPointer (0), a->audio.getReadPointer (d), a->audio.getNumSamples()), chemin, nom);
    if (pret.proche == nullptr)
        return false;
    if (avant.extra[i].yoy.isNotEmpty() && avant.sampleSeul (piste))
        modifier ([&] (Modele& k) {
            auto& e = k.extra[i];
            e.sample = chemin;
            e.audio = a;
            e.yoy = etat;
            const auto ici = juce::String::fromUTF8 (k.r.pistes[i].nom);
            if (ici.isEmpty() || nomAvant.isEmpty() || nomYoy (nomAvant).startsWith (ici)) // coupe a la longueur d'un nom de piste
                droz::kit::copierNom (k.r.pistes[i].nom, nom.toRawUTF8());
            k.r.pistes[i].trimDb = usine::trimPour (k.r.pistes[i].son, k.r.pistes[i].machine, pret.pesee);
        });
    else
    {
        Macros m {};
        modifier ([&] (Modele& k) {
            k.poserSample (piste, pret, m);
            k.extra[i].yoy = etat;
        });
        poserMacros (piste, m);
    }
    return true;
}

void PluginProcessor::ecrireSnareYoy (int piste) const
{
    if (piste < 0 || piste >= nbPistes)
        return;
    const auto e = modele().extra[(size_t) piste];
    if (e.yoy.isNotEmpty() && e.audio != nullptr && juce::File::isAbsolutePath (e.sample))
        ecrireWav (juce::File (e.sample), *e.audio); // sans fichier, le coup se refait depuis ses reglages
}

void PluginProcessor::refaireSnaresYoy()
{
    const auto m = modele();
    std::unique_ptr<yoy::Snare> s; // une seule pour tout le kit : elle relit la bibliotheque de YoY en naissant
    for (size_t i = 0; i < (size_t) nbPistes; ++i)
    {
        const auto& e = m.extra[i];
        if (e.yoy.isEmpty() || e.audio != nullptr || snaresPerdues.count (e.yoy) != 0)
            continue;
        auto a = CoupsYoy::trouver (e.yoy);
        if (a == nullptr)
        {
            if (s == nullptr)
                s = yoy::Snare::creer();
            a = s->poser (e.yoy) ? coupYoy (*s) : nullptr;
        }
        if (a == nullptr)
        {
            snaresPerdues.insert (e.yoy);
            continue;
        }
        // Le chemin vient peut-etre d'un autre ordinateur
        const auto chemin = fichierYoy (e.yoy);
        CoupsYoy::garder (e.yoy, a);
        ecrireWav (chemin, *a);
        rattraper();
        const juce::ScopedLock l (verrou);
        for (auto& q : kit.extra) // pas un geste : rien a annuler
            if (q.yoy == e.yoy && q.audio == nullptr)
            {
                q.audio = a;
                q.sample = chemin.getFullPathName();
            }
        pousser();
    }
}

void PluginProcessor::essayer (std::shared_ptr<const juce::AudioBuffer<float>> son, double frequence)
{
    if (son != nullptr)
        if (const float crete = son->getMagnitude (0, son->getNumSamples()); crete > 1.0f || ! std::isfinite (crete)) // il passe hors du limiteur
        {
            auto sage = std::make_shared<juce::AudioBuffer<float>> (*son);
            std::isfinite (crete) ? sage->applyGain (1.0f / crete) : sage->clear();
            son = std::move (sage);
        }
    Essai e { std::move (son), 0.0, frequence / juce::jmax (1.0, getSampleRate()) };
    const juce::SpinLock::ScopedLockType l (verrouEssai);
    std::swap (essai, e); // l'ancien son se libere ici, pas dans le fil audio
}

void PluginProcessor::rendre (const Avant& a)
{
    if (a.piste < 0 || a.piste >= nbPistes)
        return;
    // Cette piste seule : une note de commande a pu varier le reste pendant le geste
    modifier ([&a] (Modele& k) {
        k.r.pistes[(size_t) a.piste] = a.kit.r.pistes[(size_t) a.piste];
        k.extra[(size_t) a.piste] = a.kit.extra[(size_t) a.piste];
        for (size_t i = 0; i < nbPistes; ++i) // ses fantomes l'avaient peut-etre quittee
            if (a.kit.r.pistes[i].varianteDe == a.piste && k.r.pistes[i].machine == a.kit.r.pistes[i].machine)
                k.r.pistes[i].varianteDe = (int8_t) a.piste;
        k.relierVariantes();
    });
    poserMacros (a.piste, a.macros);
}

void PluginProcessor::poserMacros (int piste, const Macros& m)
{
    for (int i = 0; i < nbMacros; ++i)
        if (auto* p = apvts.getParameter (id (piste, "m") + juce::String (i + 1)))
            p->setValueNotifyingHost (m[(size_t) i]);
}

void PluginProcessor::repartirSorties (bool troisBus)
{
    modifier ([troisBus] (Modele& k) {
        for (auto& p : k.r.pistes)
            p.sortie = (uint8_t) (! troisBus ? 0 : p.groupe <= droz::kit::gSnare ? 1 : p.groupe <= droz::kit::gCymbales ? 2 : 3);
    });
}

std::unique_ptr<juce::XmlElement> PluginProcessor::photo() const
{
    auto x = modele().versXml();
    for (int i = 0; i < nbPistes; ++i)
        for (const char* s : suffixesKit)
            if (auto* p = parametre (i, s))
                x->setAttribute (id (i, s), juce::String (p->convertFrom0to1 (p->getValue()), 3));
    for (const char* s : { "reverb_taille", "reverb_ton" })
        if (auto* p = apvts.getParameter (s))
            x->setAttribute (s, juce::String (p->convertFrom0to1 (p->getValue()), 3));
    return x;
}

void PluginProcessor::remettre (const juce::XmlElement& x)
{
    if (! x.hasTagName ("KIT"))
        return;
    modifier ([&x] (Modele& m) { m.depuisXml (x); });
    poserPhoto (x);
}

void PluginProcessor::poserPhoto (const juce::XmlElement& x)
{
    for (int i = 0; i < nbPistes; ++i)
        for (const char* s : suffixesKit)
            if (auto* p = parametre (i, s); p != nullptr && std::isfinite (x.getDoubleAttribute (id (i, s), std::numeric_limits<double>::quiet_NaN())))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) x.getDoubleAttribute (id (i, s))));
    // Un kit enregistre avant la 0.5 : ses six dernieres macros sont neutres, pas celles du kit d'avant
    for (int i = 0; i < nbPistes; ++i)
        for (int j = nbBase; j < nbMacros; ++j)
        {
            const auto s = "m" + juce::String (j + 1);
            if (auto* p = parametre (i, s.toRawUTF8()); p != nullptr && ! x.hasAttribute (id (i, s.toRawUTF8())))
                p->setValueNotifyingHost (p->convertTo0to1 (neutreMacro (j) * 100.0f));
        }
    for (const char* s : { "reverb_taille", "reverb_ton" })
        if (x.hasAttribute (s))
            poser (s, (float) x.getDoubleAttribute (s));
}

bool PluginProcessor::enregistrerKit (const juce::String& nom)
{
    modifier ([&nom] (Modele& m) { m.nomKit = nom; m.kit = {}; });
    droz::biblio::Preset p;
    p.type = droz::biblio::Type::kit;
    p.sousCat = droz::biblio::sc::kit;
    p.nom = nom.toStdString();
    p.plugin = "drum-machine";
    p.format = formatKit;
    p.version = JucePlugin_VersionString;
    p.contenu = photo()->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()).toStdString();
    return droz::biblio::enregistrer (p);
}

bool PluginProcessor::enregistrerSon (int piste, const juce::String& nom)
{
    const auto m = modele();
    if (piste < 0 || piste >= nbPistes || m.r.pistes[(size_t) piste].active == 0)
        return false;
    auto e = m.extra[(size_t) piste];
    auto q = m.r.pistes[(size_t) piste];
    e.macros = macros (piste);
    e.son = {};
    droz::kit::copierNom (q.nom, nom.toRawUTF8());
    droz::biblio::Preset p;
    p.type = droz::biblio::Type::sons;
    p.sousCat = droz::biblio::sc::son;
    p.nom = nom.toStdString();
    p.plugin = "drum-machine";
    p.format = formatSon;
    p.version = JucePlugin_VersionString;
    p.etiquettes = { juce::String (droz::kit::info (q.son).id).toStdString() };
    p.contenu = Modele::pisteVersXml (q, e)->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()).toStdString();
    if (! droz::biblio::enregistrer (p))
        return false;
    modifier ([&] (Modele& k) { droz::kit::copierNom (k.r.pistes[(size_t) piste].nom, nom.toRawUTF8()); });
    return true;
}

void PluginProcessor::chargerPreset (const droz::biblio::Preset& p, int piste)
{
    const auto x = juce::parseXML (juce::String::fromUTF8 (p.contenu.c_str()));
    if (x == nullptr)
        return;
    if (p.format == formatKit)
        remettre (*x);
    else if (p.format == formatSon && x->hasTagName ("PISTE") && piste >= 0 && piste < nbPistes)
    {
        Macros m {};
        modifier ([&] (Modele& k) {
            Modele::pisteDepuisXml (*x, k.r.pistes[(size_t) piste], k.extra[(size_t) piste], false);
            k.relierVariantes();
            m = k.extra[(size_t) piste].macros;
        });
        for (int i = 0; i < nbMacros; ++i)
            if (auto* q = apvts.getParameter (id (piste, "m") + juce::String (i + 1)))
                q->setValueNotifyingHost (m[(size_t) i]);
    }
}

Macros PluginProcessor::macros (int piste) const noexcept
{
    Macros m {};
    for (int i = 0; i < nbMacros; ++i)
        m[(size_t) i] = liens[(size_t) piste].m[(size_t) i]->load() * 0.01f;
    return m;
}

droz::kit::Kit PluginProcessor::kitPartage() const
{
    const auto m = modele();
    droz::kit::Kit k;
    k.groupes = m.r.groupes;
    droz::kit::copierNom (k.nom, m.nomKit.toRawUTF8());
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto& p = m.r.pistes[(size_t) i];
        auto& q = k.pistes[(size_t) i];
        q.active = p.active;
        q.son = p.son;
        q.groupe = p.groupe;
        q.role = p.role;
        q.note = p.note;
        q.varianteDe = p.varianteDe;
        q.coupee = liens[(size_t) i].coupe->load() > 0.5f ? 1 : 0;
        droz::kit::copierNom (q.nom, p.nom);
    }
    return k;
}

void PluginProcessor::publierKit()
{
    if (! horsLigne)
        kits.publier (instance, droz::boson::Source::drumMachine, kitPartage(), maintenantMs());
}

void PluginProcessor::traiterCommandes()
{
    if (const auto q = commandes.exchange (0); q != 0)
    {
        if ((q & 1u) != 0)
            varierKit (graineCommande.load());
        for (int i = 0; i < 3; ++i)
            if ((q & (2u << i)) != 0)
                varierPartie (i, graineCommande.load());
        if ((q & 16u) != 0)
            annuler();
    }
}

/** TouchOSC, par Cosmogony (droz/telecommande.h). La carte commune, puis des notes propres au plugin :
    100 / 101 kit precedent / suivant, 110+piste varier, 130+piste son precedent, 150+piste son suivant, 170+piste ecouter.
    Page Live (0.7) : 200+place / 208+place macro montree precedente / suivante, 216+place / 220+place pad precedent / suivant,
    230 / 231 fill tenu / lache, 232 / 233 roll tenu / lache, 234 sans kick, 235 sans hats, 236 varier (selon sa portee),
    237 avant, 238 macros au neutre, 239 pads a ressort, 240 a 242 « Agit sur » (tout, pattern, sons),
    246 developper, 247 contraster, 248 depouiller, 249 Build, 250 / 251 son etape
    precedente / suivante, 252 sans snares, 253 sans percus, 254 / 255 son chemin precedent / suivant. */
void PluginProcessor::commanderTablette (int note)
{
    using C = droz::gestes::Commande;
    const auto l = droz::gestes::lireNote (note);
    if (l.commande == C::varier) varierKit();
    else if (l.commande == C::varierPartie) varierPartie (l.numero);
    else if (l.commande == C::revenir) annuler();
    else if (note == 100 || note == 101) kitVoisin (note == 101 ? 1 : -1);
    else if (note >= 110 && note < 110 + nbPistes) varier ({ note - 110 });
    else if (note >= 130 && note < 130 + nbPistes) sonVoisin (note - 130, -1);
    else if (note >= 150 && note < 150 + nbPistes) sonVoisin (note - 150, 1);
    else if (note >= 170 && note < 170 + nbPistes) ecouter (note - 170);
    else if (note >= 200 && note < 216)
    {
        const int place = (note - 200) % live::Montre::nbM, sens = note >= 208 ? 1 : -1;
        montrerMacro (place, live::macroVoisine (montre().m[(size_t) place], sens));
    }
    else if (note >= 216 && note < 224) // les rolls ont leur bouton : pas de pad Rolls sur la tablette
    {
        const auto place = (size_t) (note - 216) % live::Montre::nbP;
        const int sens = note >= 220 ? 1 : -1;
        int q = montre().p[place];
        do
            q = live::padVoisin (q, sens);
        while (q == live::padRolls);
        changerMontre ([=] (live::Montre& v) { v.p[place] = (int8_t) q; });
    }
    else if (note >= 230 && note <= 233)
    {
        const bool tenu = note % 2 == 0;
        if (note < 232)
            seq->fillTenu = tenu;
        else
        {
            seq->padRollY = 0.75f;
            seq->padRollX = tenu ? (float) (nbRolls.load() - 2) * 0.25f : -1.0f;
        }
        if (tenu)
            tenueTabletteMs = juce::Time::getMillisecondCounter() | 1u;
        else if (! seq->fillTenu.load() && seq->padRollX.load() < 0.0f)
            tenueTabletteMs = 0;
    }
    else if (note == 234) couperGroupes (1u << droz::kit::gKick);
    else if (note == 235) couperGroupes (1u << droz::kit::gHats | 1u << droz::kit::gCymbales);
    else if (note == 236) varierPortee();
    else if (note == 237) avantLive();
    else if (note == 238) neutreLive();
    else if (note == 239) changerMontre ([] (live::Montre& v) { v.ressort = ! v.ressort; });
    else if (note >= 240 && note <= 245) // un seul « Agit sur », comme la page Live (243 a 245 : la tablette d'avant)
    {
        porteeMemoire = (note - 240) % 3;
        porteeVarier = porteeMemoire.load();
    }
    else if (note >= 246 && note <= 248) transformer ((Geste) (gDevelopper + note - 246));
    else if (note == 249) basculerBuild();
    else if (note == 250 || note == 251)
        reglerBuild (cheminBuild.load(), etapeBuild.load() + (note == 251 ? 1 : -1));
    else if (note == 254 || note == 255)
        reglerBuild ((cheminBuild.load() + (note == 255 ? 1 : nbChemins - 1)) % nbChemins, etapeBuild.load());
    else if (note == 252) couperGroupes (1u << droz::kit::gSnare);
    else if (note == 253) couperGroupes (~(1u << droz::kit::gKick | 1u << droz::kit::gSnare | 1u << droz::kit::gHats | 1u << droz::kit::gCymbales)); // tout le reste;
}

void PluginProcessor::kitVoisin (int sens)
{
    const auto& k = usine::kits();
    const auto actuel = modele().kit;
    const int n = (int) k.size();
    int i = sens > 0 ? -1 : n;
    for (int j = 0; j < n; ++j)
        if (actuel == k[(size_t) j].id)
            i = j;
    chargerKit (k[(size_t) (((i + sens) % n + n) % n)]);
}

void PluginProcessor::sonVoisin (int piste, int sens)
{
    const auto m = modele();
    const auto& p = m.r.pistes[(size_t) piste];
    if (p.active == 0)
        return;
    std::vector<const usine::Son*> v;
    for (const auto& s : usine::sons())
        if (s.machine == p.machine)
            v.push_back (&s);
    if (v.empty())
        return;
    const int n = (int) v.size();
    int k = sens > 0 ? -1 : n;
    for (int i = 0; i < n; ++i)
        if (m.extra[(size_t) piste].son == v[(size_t) i]->id)
            k = i;
    chargerSon (piste, *v[(size_t) (((k + sens) % n + n) % n)]);
    ecouter (piste);
}

/** Etiquettes : 0 a 15 les pistes (vide = libre), 16 a 31 leurs sons, 32 a 127 les six macros que montre leur page Kit
    (« m7|Clarte » : le reglage, son nom), 128 le kit, 129 la presence du sequenceur (vide = eteint), 130 a 145 la piste de
    chaque case de la page Kit (les 8 principales, puis les 8 secondaires). Page Live : 146 a 153 les macros montrees, 154 a
    157 les pads (leur rang dans Live.h), 158 « ressort,memoire,varier,build,son chemin,son etape ». 159 : la couleur de chaque piste, un
    chiffre par piste (droz::reperes::son). */
void PluginProcessor::etiqueterTablette()
{
    // la tablette repete tant que le doigt reste ; elle s'est tue sans rendre le bouton (reseau coupe) : ni fill ni roll sans fin
    if (const auto t = tenueTabletteMs; t != 0 && juce::Time::getMillisecondCounter() - t > 2500u)
    {
        commanderTablette (231);
        commanderTablette (233);
    }
    {
        const auto v = montre();
        for (size_t i = 0; i < v.m.size(); ++i)
            mappeur->etiqueter (146 + (int) i, juce::String ((int) v.m[i]));
        for (size_t i = 0; i < v.p.size(); ++i)
            mappeur->etiqueter (154 + (int) i, juce::String ((int) v.p[i]));
        mappeur->etiqueter (158, juce::String (v.ressort ? 1 : 0) + "," + juce::String (porteeMemoire.load()) + "," + juce::String (porteeVarier.load())
                                   + "," + juce::String (buildActif() ? 1 : 0) + "," + juce::String (cheminBuild.load()) + "," + juce::String (etapeBuild.load()));
        mappeur->etiqueter (129, seqActif() ? juce::String::toHexString ((juce::int64) (seq->instancePresence() & 0xffffffffffffull)) : juce::String());
    }
    if (const auto r = revision.load(); r == revisionTablette) return;
    else revisionTablette = r;
    const auto m = modele();
    const auto montrees = affichage();
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto& p = m.r.pistes[(size_t) i];
        const bool la = p.active != 0;
        const auto& e = m.extra[(size_t) i];
        juce::String son;
        if (e.yoy.isNotEmpty())
            son = m.nom (i);
        else if (e.sample.isNotEmpty())
            son = matieres::nom (e.sample);
        else
            for (const auto& s : usine::sons())
                if (e.son == s.id)
                    son = fr (s.nom);
        mappeur->etiqueter (i, la ? m.nom (i).isNotEmpty() ? m.nom (i) : fr (droz::kit::info (p.son).nom) : juce::String());
        mappeur->etiqueter (16 + i, la ? son : juce::String());
        for (int k = 0; k < nbBase; ++k)
        {
            const int q = montrees.de (p.machine).kit[(size_t) k];
            mappeur->etiqueter (32 + i * nbBase + k, la ? "m" + juce::String (q + 1) + "|" + fr (info (p.machine).macros[q]) : juce::String());
        }
    }
    mappeur->etiqueter (128, m.nomKit);
    juce::String teintes;
    for (const auto& p : m.r.pistes)
        teintes << juce::jlimit (0, 9, (int) m.r.groupes[(size_t) juce::jlimit (0, droz::kit::maxGroupes - 1, (int) p.groupe)].couleur);
    mappeur->etiqueter (159, teintes);
    const auto cases = m.cases();
    for (int i = 0; i < nbPistes; ++i)
        mappeur->etiqueter (130 + i, juce::String (cases[(size_t) i]));
}

/** Les liens « Joue avec » regles ici partent, ceux regles en face arrivent. */
void PluginProcessor::suivreMiroir()
{
    miroir.suivre (*seq, (uint32_t) (instance & 0xffffffu), [this] (const droz::boson::Evenement& e) { boson.envoyer (e); });
}

void PluginProcessor::timerCallback()
{
    traiterCommandes();
    accorder();
    if (etatNeuf.load() || (sale.load() && tenus.empty() && juce::Time::getMillisecondCounter() - dernierGeste.load() > 250
                            && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()))
        figer();
    suivreMiroir();
    if (battements++ % 12 != 0)
        return;
    publierKit();
    refaireSnaresYoy();
    const auto t = maintenantMs();
    const auto vu = vuSequenceur.load();
    sequenceurVivant = vu != 0 && t < vu + 3000;
    cosmogonyVivant = boson.meneurVivant (t);

    // Libere les samples que plus aucun coup ne lit
    const juce::ScopedLock l (verrou);
    const auto propre = moteur.generationPropre.load (std::memory_order_acquire);
    std::erase_if (retires, [propre] (const Retire& r) { return r.generation <= propre; });
}

//==============================================================================
// Le de et l'historique

/** Le tirage, sans rien poser : k et mac deviennent le nouveau kit. */
bool PluginProcessor::tirer (const std::vector<int>& pistes, juce::int64 graine, Modele& k, std::array<Macros, nbPistes>& mac, std::vector<int>& changees) const
{
    juce::Random hasard (graine);
    // Une piste jouee par un sample seul prend un autre sample, proche, des dossiers visibles
    std::vector<int> synthese, samples;
    for (int i : pistes)
        if (i >= 0 && i < nbPistes)
            (k.sampleSeul (i) ? samples : synthese).push_back (i);
    const float ecart = juce::jlimit (0.0f, 1.0f, pEcart->load() * 0.01f);
    changees = de::varier (k, mac, synthese, ecart, hasard);
    if (! samples.empty())
        dossiers->ouvrir();
    const auto liste = dossiers->liste();
    const auto filtre = dossiers->filtre();
    for (int i : samples)
    {
        const auto* ici = liste->trouver (k.extra[(size_t) i].sample);
        if (! de::libre (k, i) || ici == nullptr)
            continue;
        std::vector<std::pair<float, const Echantillon*>> v;
        for (const auto& q : liste->v)
            if (q.s != ici->s && q.s->famille == ici->s->famille && filtre.voit (*q.s))
                v.push_back ({ timbre::distance (ici->s->e, q.s->e), q.s.get() });
        if (v.empty())
            continue;
        std::stable_sort (v.begin(), v.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
        const int parmi = juce::jlimit (1, (int) v.size(), 3 + juce::roundToInt (ecart * ecart * (float) v.size()));
        const auto& s = *v[(size_t) hasard.nextInt (parmi)].second;
        if (k.poserSample (i, { juce::File (s.chemin), s.nom, s.famille, s.e }, mac[(size_t) i]))
            changees.push_back (i);
    }
    return ! changees.empty();
}

int PluginProcessor::varier (const std::vector<int>& pistes, juce::int64 graine)
{
    figer(); // deux tirages de suite s'annulent un par un
    std::array<Macros, nbPistes> mac {};
    for (int i = 0; i < nbPistes; ++i)
        mac[(size_t) i] = macros (i);
    auto k = modele();
    std::vector<int> changees;
    if (! tirer (pistes, graine, k, mac, changees))
        return 0;
    modifier ([&k] (Modele& m) { m = k; });
    for (int i : changees)
        for (int j = 0; j < nbMacros; ++j)
            if (auto* p = apvts.getParameter (id (i, "m") + juce::String (j + 1)))
                p->setValueNotifyingHost (mac[(size_t) i][(size_t) j]);
    figer();
    return (int) changees.size();
}

int PluginProcessor::varierKit (juce::int64 graine)
{
    std::vector<int> v;
    for (int i = 0; i < nbPistes; ++i)
        v.push_back (i);
    return graine != 0 ? varier (v, graine) : varier (v);
}

int PluginProcessor::varierPartie (int partie, juce::int64 graine)
{
    const auto m = modele();
    std::vector<int> v;
    for (int i = 0; i < nbPistes; ++i)
    {
        const int g = m.r.pistes[(size_t) i].groupe;
        if ((g <= droz::kit::gSnare ? 0 : g <= droz::kit::gCymbales ? 1 : 2) == partie)
            v.push_back (i);
    }
    return graine != 0 ? varier (v, graine) : varier (v);
}

void PluginProcessor::cadenas (int piste, bool ferme)
{
    if (piste >= 0 && piste < nbPistes)
        modifier ([=] (Modele& m) { m.extra[(size_t) piste].cadenas = ferme; });
}

void PluginProcessor::parameterGestureChanged (int numero, bool debut)
{
    if (! juce::MessageManager::existsAndIsCurrentThread())
        return;
    if (debut)
        rattraper();
    std::erase (tenus, numero);
    if (debut)
        tenus.push_back (numero);
    dernierGeste = juce::Time::getMillisecondCounter();
    if (! debut && dansPhoto[(size_t) numero])
        sale = true;
}

void PluginProcessor::finirGestes()
{
    const auto t = tenus; // chaque fin en retire un
    for (int i : t)
        getParameters()[i]->endChangeGesture();
}

juce::String PluginProcessor::texteDuKit() const { return photo()->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()); }

void PluginProcessor::rattraper()
{
    if (! sale.load() && ! etatNeuf.load() && juce::MessageManager::existsAndIsCurrentThread())
        present = texteDuKit();
}

void PluginProcessor::figer()
{
    const bool neuf = etatNeuf.exchange (false);
    if (neuf) // un autre projet : Avant ne remonte pas dans le precedent
        porteesLive.clear();
    if (! neuf && ! sale.load())
        return;
    sale = false;
    const auto s = texteDuKit();
    if (neuf)
    {
        passe.clear();
        futur.clear();
    }
    else if (s == present)
        return;
    else
    {
        passe.push_back (present);
        if (passe.size() > maxHistorique)
            passe.erase (passe.begin());
        futur.clear();
    }
    present = s;
}

bool PluginProcessor::reculer (std::vector<juce::String>& de, std::vector<juce::String>& vers)
{
    figer();
    rattraper();
    if (de.empty())
        return false;
    const auto x = juce::parseXML (de.back());
    de.pop_back();
    if (x == nullptr)
        return false;
    vers.push_back (present);
    remettre (*x);
    present = texteDuKit();
    sale = false;
    return true;
}

void PluginProcessor::updateTrackProperties (const TrackProperties& p)
{
    if (mappeur != nullptr)
        mappeur->nommer (p.name.value_or (juce::String()));
    seq->updateTrackProperties (p);
}

//==============================================================================
// Audio

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    frequence = sampleRate;
    basse.assign ((size_t) juce::jmax (samplesPerBlock, 8192), 0.0f);
    moteur.prepare (sampleRate);
    seq->setRateAndBufferSizeDetails (sampleRate, samplesPerBlock);
    seq->prepareToPlay (sampleRate, samplesPerBlock);
    nbEvsSeq = 0;
    basculeA = -1;
    courbesSon = {};
    niveauDrop = niveauFill = 0.0f;
    baisseBuild = -1.0f; // le premier bloc la pose d'un coup (export, reprise)
    jouait = false;
    dernierPas = -1;
    nbDeparts = 0;
    for (auto& d : devins)
        d.oublier();
    for (auto& p : datePas)
        p.fill (-1);
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    for (int b = 1; b < layouts.outputBuses.size(); ++b)
        if (const auto& c = layouts.outputBuses.getReference (b); ! c.isDisabled() && c != juce::AudioChannelSet::stereo())
            return false;
    for (const auto& c : layouts.inputBuses)
        if (! c.isDisabled() && c != juce::AudioChannelSet::stereo() && c != juce::AudioChannelSet::mono())
            return false;
    return true;
}

void PluginProcessor::lireBoson (double positionNoires, bool joue) noexcept
{
    juce::ignoreUnused (positionNoires, joue);
    if (horsLigne)
        return; // un export garde la tonalite du moment ou il est demande
    droz::boson::Evenement e;
    for (int n = 0; n < 512 && boson.recevoir (curseur, e); ++n)
    {
        miroir.entendre (e, (uint32_t) (instance & 0xffffffu));
        if (e.source != droz::boson::Source::drumSequencer || seqActif()) // il a le sien : celui d'un autre plugin ne le concerne pas
            continue;
        vuSequenceur = maintenantMs();
        if (e.type == droz::boson::TypeEvenement::modulation && e.note < 128 && std::isfinite (e.extra))
        {
            auto& m = modulations[e.note];
            if (std::abs (m.position - e.positionNoires) > 1.0e-6)
                m = { 0.0f, 0.5f, e.positionNoires };
            if (e.valeur == (uint8_t) droz::boson::ParametreModulation::pitch)
                m.tons = juce::jlimit (-24.0f, 24.0f, e.extra);
            else if (e.valeur == (uint8_t) droz::boson::ParametreModulation::decay)
                m.decay = juce::jlimit (0.0f, 1.0f, e.extra);
        }
        else if (e.type == droz::boson::TypeEvenement::annonce && e.note < 128 && std::isfinite (e.positionNoires))
        {
            const int force = droz::boson::forceAnnonce (e);
            annonces.noter (e.note, (float) force / 127.0f, droz::boson::finAnnonce (e), std::isfinite (e.extra) ? e.extra : 0.0f, e.positionNoires);
            float t = 0.0f;
            const int piste = moteur.pisteDeNote (e.note, t);
            if (piste >= 0 && force == 0 && std::abs (elanVers[(size_t) piste] - e.positionNoires) < 0.04) // le coup ne viendra plus
            {
                moteur.couperElan (piste);
                elanVers[(size_t) piste] = -1.0e18;
            }
        }
    }
    droz::boson::Etat etat;
    if (boson.meneurVivant (maintenantMs()))
    {
        if (boson.lire (etat))
            tonique = (((int) etat.tonique + (int) etat.transposition) % 12 + 12) % 12;
    }
    else
        tonique = -1;
}

void PluginProcessor::prevoirElans (double ppq, double noiresParEch, double mesure, double barre, int n, bool joue, bool demarre) noexcept
{
    nbDeparts = 0;
    if (! joue)
    {
        moteur.couperElans(); // le coup annonce ne viendra pas
        annonces.oublier();
        return;
    }
    const double saut = ppq - ppqAttendu;
    bool perdu = demarre;
    ppqAttendu = ppq + n * noiresParEch;
    for (auto& d : devins)
        if (demarre)
            d.oublier();
        else if (std::abs (saut) > 0.05)
            perdu = ! d.sauter (saut) || perdu;
    if (perdu)
        moteur.couperElans();
    const bool saute = demarre || std::abs (saut) > 0.05;
    const auto ms = maintenantMs();
    annonces.avancer (ppq, saute, [&] (int note, bool venu) {
        float t = 0.0f;
        const int i = pisteAnnoncee (note, t);
        if (i < 0)
            return;
        auto& g = guides[(size_t) i];
        g.confiance = venu ? 3 : juce::jmax (0, g.confiance - 1);
        if (venu)
            g.vu = ms;
    });
    // Le Drum Sequencer annonce les coups de cette piste, et ils arrivent : on ne devine plus, meme quand il se tait
    // Le sequenceur d'ici dit tout : jamais de devinette, donc jamais d'elan devant un fill ou un roll
    const bool dIci = seqActif();
    auto guidee = [&] (int i) { if (dIci) return true; const auto& g = guides[(size_t) i]; return g.confiance > 0 && ms < g.vu + 20000; };
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& v = elanVers[(size_t) i];
        if (demarre || v < ppq - 0.05)
            v = -1.0e18;
        if (saute && ! demarre && v > -1.0e17)
        {
            v += saut;
            bool redit = false;
            for (const auto& c : annonces.coups)
            {
                float t = 0.0f;
                redit = redit || (! c.libre && std::abs (c.date - v) < 0.04 && pisteAnnoncee (c.note, t) == i);
            }
            if (guidee (i) && ! redit)
                moteur.couperElan (i); // la boucle ne reprend pas sur ce coup
        }
    }
    auto partir = [&] (int piste, double date, double l, float force) {
        if (nbDeparts >= (int) departs.size())
            return;
        const int quand = juce::jlimit (0, juce::jmax (0, n - 1), (int) std::floor ((date - l - ppq) / noiresParEch + 1.0e-4));
        int k = nbDeparts++;
        for (; k > 0 && departs[(size_t) k - 1].quand > quand; --k)
            departs[(size_t) k] = departs[(size_t) k - 1];
        departs[(size_t) k] = { piste, quand, (int) std::lround (l / noiresParEch), force, (uint32_t) (int64_t) std::llround (date * 48.0) };
        elanVers[(size_t) piste] = date;
    };
    for (auto& c : annonces.coups)
    {
        float t = 0.0f;
        const int i = c.libre || c.vu ? -1 : pisteAnnoncee (c.note, t);
        if (i < 0 || ! guidee (i) || ! moteur.elanPret (i) || moteur.elanDe (i).note != 255)
            continue;
        const auto& e = moteur.elanDe (i);
        int rang = std::min ((int) e.longueur, nbLongueursElan - 1);
        while (rang > 0 && (double) longueursElan[rang] > (double) c.place + 0.03) // pas par-dessus le coup d'avant
            --rang;
        const double l = (double) longueursElan[rang];
        if (c.date - l >= ppq + n * noiresParEch)
            continue; // plus tard
        c.vu = true;
        // Annonce tardive (depart, retour de boucle) : un elan raccourci, jusqu'a la moitie
        if (l <= (double) c.place + 0.03 && c.date - ppq >= 0.5 * l && std::abs (elanVers[(size_t) i] - c.date) > 0.04
            && devins[(size_t) i].rangAnnonce (c.date, c.fin, ppq, mesure, barre, (uint32_t) i) <= e.presence)
            partir (i, c.date, std::min (l, c.date - ppq), c.force);
    }
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& d = devins[(size_t) i];
        d.depuis (ppq);
        if (guidee (i))
            continue;
        const auto& e = moteur.elanDe (i);
        if (! moteur.elanPret (i) || e.note != 255)
            continue;
        const double l = (double) longueursElan[std::min ((int) e.longueur, nbLongueursElan - 1)];
        // Une double croche a la fois : la prevision ne depend pas de la taille du bloc
        const double fin = ppq + n * noiresParEch;
        for (double de = ppq; de < fin && nbDeparts < (int) departs.size();)
        {
            const double a = std::min (fin, (std::floor (de * 4.0) + 1.0) * 0.25), depuis = de;
            de = a;
            double date = 0.0;
            float force = 0.0f;
            if (! d.attendu (depuis + l, a + l, depuis, mesure, l, date, force))
                continue;
            if (d.rang (date, depuis, mesure, barre, (uint32_t) i) > e.presence || ! d.sur (date, depuis, mesure, barre))
                continue;
            partir (i, date, l, force);
        }
    }
}

void PluginProcessor::jouerNote (int note, float force, double position, bool joue) noexcept
{
    float tons = 0.0f, duree = 1.0f;
    if (joue)
    {
        auto& m = modulations[(size_t) note];
        if (std::abs (m.position - position) < 0.03) // la modulation de ce coup, envoyee par le Drum Sequencer
        {
            tons = m.tons;
            duree = std::pow (2.0f, (m.decay - 0.5f) * 3.0f);
        }
        float t = 0.0f;
        if (const int piste = moteur.pisteDeNote (note, t); piste >= 0)
        {
            devins[(size_t) piste].noter (position, force);
            annonces.arrivee (note, position);
            afficherCoup (piste, force, position);
        }
    }
    float t = 0.0f;
    if (const int piste = moteur.pisteDeNote (note, t); piste >= 0)
        tons += tonsLive[(size_t) piste];
    moteur.note (note, force, tons, duree);
}

void PluginProcessor::afficherCoup (int piste, float force, double position) noexcept
{
    const int n = nbPas.load();
    const auto g = (int64_t) std::floor (position * 4.0 + 0.5);
    const auto c = (size_t) (((g % n) + n) % n);
    pasJoues[(size_t) piste][c] = force;
    datePas[(size_t) piste][c] = g;
}

void PluginProcessor::arreterSequenceur (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (! std::exchange (seqTournait, false))
        return;
    seq->setPlayHead (&teteArretee);
    juce::AudioBuffer<float> esquisse (buffer.getArrayOfWritePointers(), juce::jmin (2, buffer.getNumChannels()), buffer.getNumSamples());
    seq->processBlock (esquisse, midi);
    esquisse.clear();
}

void PluginProcessor::sortirNotes (juce::MidiBuffer& midi, bool sort)
{
    if (sort)
    {
        for (const auto meta : midi)
            if (const int s = meta.data[0] & 0xf0; meta.numBytes >= 3 && (s == 0x90 || s == 0x80))
                notesSorties[(size_t) (meta.data[0] & 0x0f)][(size_t) (meta.data[1] & 127)] = s == 0x90 && meta.data[2] > 0;
        return;
    }
    midi.clear();
    for (size_t c = 0; c < notesSorties.size(); ++c)
        if (notesSorties[c].any())
        {
            for (size_t k = 0; k < 128; ++k)
                if (notesSorties[c][k])
                    midi.addEvent (juce::MidiMessage::noteOff ((int) c + 1, (int) k), 0);
            notesSorties[c].reset();
        }
}

void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear();
    arreterSequenceur (buffer, midi);
    sortirNotes (midi, false);
    courbesSon = {};
    jouait = false; // la reprise repart d'un moteur au propre
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    struct Mesure // la duree du bloc, quel que soit le chemin de sortie
    {
        PluginProcessor& p;
        const double duree;
        const juce::int64 debut = juce::Time::getHighResolutionTicks();
        ~Mesure()
        {
            if (duree <= 0.0)
                return;
            const double part = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - debut) / duree;
            const float avant = p.charge.load (std::memory_order_relaxed);
            p.charge.store (avant + ((float) part - avant) * (float) std::min (1.0, duree / 0.33), std::memory_order_relaxed);
            p.nbBlocs.fetch_add (1, std::memory_order_relaxed);
        }
    } mesure { *this, (double) n / std::max (1.0, frequence.load (std::memory_order_relaxed)) };

    // L'entree partage la memoire de la sortie : on la copie avant d'effacer.
    const float* entree = nullptr;
    if (auto* bus = getBus (true, 0); bus != nullptr && bus->isEnabled() && n <= (int) basse.size())
    {
        const auto e = getBusBuffer (buffer, true, 0);
        if (e.getNumChannels() > 0)
        {
            const float g = 1.0f / (float) e.getNumChannels();
            juce::FloatVectorOperations::copyWithMultiply (basse.data(), e.getReadPointer (0), g, n);
            for (int c = 1; c < e.getNumChannels(); ++c)
                juce::FloatVectorOperations::addWithMultiply (basse.data(), e.getReadPointer (c), g, n);
            entree = basse.data();
        }
    }
    basseBranchee = entree != nullptr;
    buffer.clear();

    nbRecues = 0;
    for (const auto meta : midi)
        if (meta.numBytes >= 3 && nbRecues < (int) recues.size())
            recues[(size_t) nbRecues++] = { juce::jlimit (0, n, meta.samplePosition), { meta.data[0], meta.data[1], meta.data[2] } };

    // Transport
    double ppq = 0.0, parMesure = 4.0, debutMesure = 0.0;
    bool joue = false;
    if (auto* tete = getPlayHead())
        if (const auto pos = tete->getPosition())
        {
            if (const auto b = pos->getBpm(); b && *b > 10.0 && *b < 1000.0)
                tempo = *b;
            if (const auto s = pos->getTimeSignature(); s && s->numerator > 0 && s->denominator > 0)
                parMesure = juce::jlimit (0.5, 16.0, 4.0 * s->numerator / s->denominator);
            if (const auto q = pos->getPpqPosition(); q && std::isfinite (*q))
            {
                ppq = *q;
                joue = pos->getIsPlaying();
            }
            debutMesure = std::floor (ppq / parMesure) * parMesure;
            if (const auto d = pos->getPpqPositionOfLastBarStart(); d && std::isfinite (*d) && *d <= ppq + 1.0e-6 && ppq - *d < parMesure + 1.0e-6)
                debutMesure = *d;
        }
    const double noiresParEch = tempo / (60.0 * getSampleRate());
    const bool demarre = joue && ! jouait;
    if (demarre)
        moteur.recommencer();
    jouait = joue;
    const bool sequence = seqActif();
    if (! joue || ! sequence)
        courbesSon = {}; // plus personne ne les tient

    ppqBloc = ppq;
    calculerLive (ppq, n, joue);
    lireBoson (ppq, joue);
    nbEvsSeq = 0;
    basculeA = -1;
    midi.clear();
    if (sequence)
    {
        // Le canal des commandes va au sequenceur ; il rend ses notes dans le meme tampon
        for (int i = 0; i < nbRecues; ++i)
            if (const auto& q = recues[(size_t) i]; (q.o[0] & 0xf0) == 0x90 && q.o[2] > 0 && (q.o[0] & 0x0f) + 1 == canalCommandes.load())
                midi.addEvent (q.o, 3, juce::jlimit (0, juce::jmax (0, n - 1), q.quand));
        seq->setPlayHead (getPlayHead());
        juce::AudioBuffer<float> esquisse (buffer.getArrayOfWritePointers(), juce::jmin (2, buffer.getNumChannels()), n);
        seq->processBlock (esquisse, midi);
        esquisse.clear(); // la batterie d'esquisse du sequenceur : ici il a de vrais sons
        seqTournait = true;
    }
    else
        arreterSequenceur (buffer, midi);
    sortirNotes (midi, sortieMidi.load());
    if (! horsLigne && (depuisPresence += n / getSampleRate()) >= 1.0)
    {
        depuisPresence = 0.0;
        boson.envoyer (droz::boson::presence (droz::boson::Source::drumMachine, instance, JucePlugin_VersionCode));
    }

    {
        const juce::SpinLock::ScopedTryLockType l (verrouAudio);
        if (l.isLocked())
        {
            if (aEnvoyer.neuf)
            {
                moteur.configurer (aEnvoyer.r, aEnvoyer.s, aEnvoyer.generation);
                aEnvoyer.neuf = false;
            }
            if (versionPretsVue != versionPrets)
            {
                *pretsAudio = prets;
                versionPretsVue = versionPrets;
            }
        }
    }
    if ((sonsForces || macrosForcees) && (int32_t) (sonsPoses.load (std::memory_order_acquire) - basculeForcee) >= 0)
        sonsForces = macrosForcees = false;
    if (muetsForces && (int32_t) (muetsPoses.load (std::memory_order_acquire) - basculeForcee) >= 0)
        muetsForces = false;
    lireParametres();

    prevoirElans (ppq, noiresParEch, parMesure, debutMesure, n, joue, demarre);

    // Pas affiches : une case que la tete depasse sans coup s'eteint
    const int np = juce::jlimit (4, maxPas, juce::roundToInt (parMesure * 4.0));
    if (np != nbPas.load())
    {
        nbPas = np;
        for (int i = 0; i < nbPistes; ++i)
            for (int c = 0; c < maxPas; ++c)
                pasJoues[(size_t) i][(size_t) c] = 0.0f;
    }
    if (joue)
    {
        const auto g = (int64_t) std::floor (ppq * 4.0 - 0.6);
        const auto c = (size_t) (((g % np) + np) % np);
        if (g != dernierPas)
        {
            dernierPas = g;
            for (int i = 0; i < nbPistes; ++i)
                if (datePas[(size_t) i][c] != g)
                    pasJoues[(size_t) i][c] = 0.0f;
        }
        const auto v = (int64_t) std::floor (ppq * 4.0);
        pasCourant = (int) (((v % np) + np) % np);
    }
    else
        pasCourant = -1;

    auto dureeElan = [&] (int piste) { return (double) longueursElan[std::min ((int) moteur.elanDe (piste).longueur, nbLongueursElan - 1)] / noiresParEch; };
    for (int i = 0; i < nbPistes; ++i)
        if (const auto e = ecoutes[(size_t) i].exchange (0); e != 0)
        {
            if ((e & drapeauElan) != 0 && moteur.elanPret (i))
                moteur.elan (i, juce::roundToInt (dureeElan (i)), (float) (e & 255u) / 255.0f, true);
            else
                moteur.jouer (i, (float) (e & 255u) / 255.0f, tonsLive[(size_t) i], 1.0f, (e & drapeauElan) != 0 ? -1 : (int) (e >> 8) - 2);
        }

    // Sorties : une sortie eteinte rend ses pistes a la principale
    float* sorties[Moteur::nbBus][2] {};
    for (int b = 0; b < Moteur::nbBus; ++b)
        if (auto* bus = getBus (false, b); bus != nullptr && bus->isEnabled())
        {
            auto t = getBusBuffer (buffer, false, b);
            if (t.getNumChannels() >= 2)
            {
                sorties[b][0] = t.getWritePointer (0);
                sorties[b][1] = t.getWritePointer (1);
            }
        }
    if (sorties[0][0] == nullptr)
        return;

    auto rendre = [&] (int de, int a) {
        if (a <= de)
            return;
        float* s[Moteur::nbBus][2];
        for (int b = 0; b < Moteur::nbBus; ++b)
            for (int c = 0; c < 2; ++c)
                s[b][c] = sorties[b][c] != nullptr ? sorties[b][c] + de : nullptr;
        moteur.rendre (s, a - de, entree != nullptr ? entree + de : nullptr,
                       joue ? (ppq + de * noiresParEch - debutMesure) / parMesure : -1.0, noiresParEch / parMesure);
    };
    int fait = 0, depart = 0;
    auto avancer = [&] (int quand) { // rend jusque-la, en lancant les elans en chemin
        for (; depart < nbDeparts && departs[(size_t) depart].quand < quand; ++depart) // apres les notes du meme echantillon : un coup ne coupe pas l'elan du suivant
        {
            const auto& d = departs[(size_t) depart];
            rendre (fait, d.quand);
            fait = juce::jmax (fait, d.quand);
            moteur.elan (d.piste, d.duree, d.force, false, true, d.graine);
        }
        rendre (fait, quand);
        fait = juce::jmax (fait, quand);
    };
    int evSeq = 0;
    auto sequencer = [&] (int quand) { // ce que le sequenceur joue jusque-la, compris
        while (true)
        {
            const int suivant = evSeq < nbEvsSeq ? evsSeq[(size_t) evSeq].quand : n + 1;
            if (basculeA >= 0 && basculeA <= quand && basculeA <= suivant)
            {
                avancer (basculeA);
                basculeForcee = numeroBascule.load();
                muetsMemoire = muetsAttendus.load();
                muetsForces = true;
                if (pretsAudio->memoire == basculeVers && pretsAudio->memoire >= 0) // les sons de la memoire, au meme instant que son pattern
                {
                    moteur.configurer (pretsAudio->kit.r, pretsAudio->kit.s, pretsAudio->kit.generation);
                    sonsForces = true;
                    pretsAudio->memoire = -1;
                }
                if (pretsAudio->memoireLive == basculeVers && pretsAudio->memoireLive >= 0) // et ses macros
                {
                    macrosMemoire = pretsAudio->macrosLive;
                    macrosForcees = true;
                    pretsAudio->memoireLive = -1;
                    calculerLive (ppqBloc, 0, true);
                }
                lireParametres();
                basculeA = -1;
                continue;
            }
            if (evSeq >= nbEvsSeq || suivant > quand)
                return;
            const auto& e = evsSeq[(size_t) evSeq++];
            avancer (e.quand);
            if (e.type == EvSeq::courbe)
            {
                courbesSon[(size_t) e.piste] = { e.parametre, e.cc, e.pistes, (float) e.valeur, e.noires };
                lireParametres();
            }
            else
                jouerPiste (e.piste, e.force, e.tons, e.duree, e.noires);
        }
    };
    for (int k = 0; k < nbRecues; ++k)
    {
        const int quand = recues[(size_t) k].quand;
        const auto* o = recues[(size_t) k].o;
        sequencer (quand);
        const int statut = o[0] & 0xf0;
        if ((statut == 0x90 || statut == 0x80) && (o[0] & 0x0f) + 1 == canalCommandes.load())
        {
            if (statut == 0x90 && o[2] > 0 && ! sequence) // une commande ne joue aucun son ; le fil des messages l'execute
            {
                using C = droz::gestes::Commande;
                const auto l = droz::gestes::lireNote (o[1] & 127);
                // En lecture, la meme note au meme endroit tire toujours la meme chose ; aux pads, chaque appui surprend
                graineCommande = joue ? 1 + (int64_t) std::llround ((ppq + quand * noiresParEch) * 48.0) : 0;
                commandes.fetch_or (l.commande == C::varier ? 1u : l.commande == C::varierPartie ? 2u << l.numero : l.commande == C::revenir ? 16u : 0u);
            }
            continue;
        }
        if (statut == 0x90 && o[2] > 0)
        {
            avancer (quand);
            if (const int e = moteur.elanDeNote (o[1] & 127); e >= 0)
                moteur.elan (e, juce::roundToInt (dureeElan (e)), (float) o[2] / 127.0f);
            else
                jouerNote (o[1] & 127, (float) o[2] / 127.0f, ppq + quand * noiresParEch, joue);
        }
        else if (statut == 0xb0 && (o[1] == 120 || o[1] == 123))
        {
            avancer (quand);
            moteur.toutCouper();
        }
    }
    sequencer (n);
    avancer (n);

    // Un son a l'essai dans l'ecran de la snare, a part du kit
    if (const juce::SpinLock::ScopedTryLockType l (verrouEssai); l.isLocked() && essai.son != nullptr)
    {
        const auto& b = *essai.son;
        const int fin = b.getNumSamples() - 1, droite = b.getNumChannels() > 1 ? 1 : 0;
        for (int i = 0; i < n && essai.position < (double) fin; ++i, essai.position += essai.pas)
        {
            const int k = (int) essai.position;
            const float q = (float) (essai.position - k);
            sorties[0][0][i] += 0.7f * (b.getSample (0, k) * (1.0f - q) + b.getSample (0, k + 1) * q);
            sorties[0][1][i] += 0.7f * (b.getSample (droite, k) * (1.0f - q) + b.getSample (droite, k + 1) * q);
        }
    }
}

//==============================================================================
ExportAudio& PluginProcessor::exporteur()
{
    if (exportAudio == nullptr)
        exportAudio = std::make_unique<ExportAudio>();
    return *exportAudio;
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
    {
        const juce::ScopedLock l (verrou);
        if (affichageConnu)
            state.setProperty ("macros_montrees", vueMacros.versTexte(), nullptr);
    }
    state.setProperty ("canal_commandes", canalCommandes.load(), nullptr);
    state.setProperty ("instance_mappage", juce::String::toHexString ((juce::int64) (mappeur != nullptr ? mappeur->instance() : 0)), nullptr);
    state.setProperty ("sortie_midi", sortieMidi.load(), nullptr);
    state.setProperty ("portee_memoire", porteeMemoire.load(), nullptr);
    state.setProperty ("rappel_macros", rappelMacros.load(), nullptr);
    state.setProperty ("portee_varier", porteeVarier.load(), nullptr);

    if (auto xml = state.createXml())
    {
        xml->deleteAllChildElementsWithTagName ("KIT");
        xml->addChildElement (modele().versXml().release());
        ecrireFusion (*xml);
        copyXmlToBinary (*xml, destData);
    }
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    if (const auto* k = xml->getChildByName ("KIT"))
    {
        modifier ([k] (Modele& m) { m.depuisXml (*k); });
        xml->deleteAllChildElementsWithTagName ("KIT");
    }
    const bool avant09 = ! xml->hasAttribute ("live_build");
    const bool avecSequenceur = lireFusion (*xml);
    miroir.relire();
    // Une valeur illisible (nan, infini) : on retire la ligne, le parametre reprend son defaut.
    for (auto* e = xml->getFirstChildElement(); e != nullptr;)
    {
        auto* suivant = e->getNextElement();
        if (e->hasAttribute ("value") && ! std::isfinite (e->getDoubleAttribute ("value")))
            xml->removeChildElement (e, true);
        e = suivant;
    }
    editorWidth = juce::jlimit (730, 2920, avecSequenceur ? xml->getIntAttribute ("largeur", 1460) : 1460);
    editorHeight = juce::jlimit (475, 1900, avecSequenceur ? xml->getIntAttribute ("hauteur", 950) : 950);
    // Un projet d'avant la 0.3 a pu jouer ses notes sur le canal 16 : il garde ses notes, sans commandes
    canalCommandes = juce::jlimit (0, 16, xml->getIntAttribute ("canal_commandes", 0));
    {
        const juce::ScopedLock l (verrou);
        affichageConnu = xml->hasAttribute ("macros_montrees"); // sinon, au choix garde sur l'ordinateur
        vueMacros = Affichage::depuisTexte (xml->getStringAttribute ("macros_montrees"));
    }
    if (const auto im = xml->getStringAttribute ("instance_mappage"); im.isNotEmpty() && mappeur != nullptr)
        mappeur->poserInstance ((uint64_t) im.getHexValue64());
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    if (! avecSequenceur) // un projet d'avant la 0.6 : joue par des notes, comme avant
        poser ("seq_actif", 0.0f);
    // Projet d'avant : une macro retiree des menus ne reste pas allumee sans potard pour l'eteindre ; le drop et les fills prennent la remplacante
    if (avant09)
    {
        for (int i = 0; i < live::nbLive; ++i)
            if (live::retiree (i))
                poser (idLive (i).toRawUTF8(), 0.0f);
        for (const char* s : { "live_drop_macro", "live_fill_macro" })
            if (const int m = juce::roundToInt (apvts.getRawParameterValue (s)->load()) - 1; m >= 0)
                poser (s, (float) (1 + live::macroActuelle (juce::jmin (m, live::nbLive - 1))));
        convertirRaccourcis();
    }
    raccourcisConnus = false; // le reglage d'origine a raison
    for (int k = 0; k < live::nbRaccourcis; ++k)
        liveVu[(size_t) k] = pLive[(size_t) live::rangMacro (live::raccourcis[k].id)]->load();
    muetConnu = false;
    etatNeuf = true; // l'historique repart de ce projet
    revision.fetch_add (1);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
