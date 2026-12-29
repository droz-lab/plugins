#include "modele/ModeleSnare.h"

namespace snare
{
namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
constexpr int maxAnnulations = 64;
constexpr int etatModeleVersion = 1;
// Presets d'usine, faits avec la banque de yoy. Les trois premiers servent aussi aux tests (bout a bout,
// superpose, mixte avec la chaine FX) : ne pas changer leur nature.
struct PresetUsine
{
    const char* nom;
    const char* categorie;
};
const PresetUsine presetsUsine[] {
    { "Snare - Bout à bout", "Snare" },     { "Heavy - Serum empilée", "Heavy snare" }, { "Snare - Mixte FX", "Snare" },
    { "Snare - Hip hop", "Snare" },         { "Snare - Trap", "Snare" },                { "Heavy - Dub", "Heavy snare" },
    { "Heavy - Big", "Heavy snare" },       { "Clap - Factory", "Clap" },               { "Clap - Snare clap", "Clap" },
    { "Clap - Large", "Clap" },             { "Rim - Tight", "Rim" },                   { "Rim - Sec", "Rim" },
};
constexpr int nbPresetsUsine = (int) (sizeof (presetsUsine) / sizeof (presetsUsine[0]));

double maintenant() { return juce::Time::getMillisecondCounterHiRes(); }

juce::String enveloppeVersTexte (const Enveloppe& env)
{
    juce::String s;
    for (int i = 0; i < env.n; ++i)
        s << juce::String (env.p[i].t, 6) << ":" << juce::String (env.p[i].v, 6) << ":" << juce::String (env.p[i].courbe, 6)
          << ":" << (env.p[i].suit ? 1 : 0) << ";";
    return s;
}

void texteVersEnveloppe (const juce::String& s, Enveloppe& env)
{
    env.vider();
    for (const auto& pt : juce::StringArray::fromTokens (s, ";", ""))
    {
        const auto c = juce::StringArray::fromTokens (pt, ":", "");
        if (c.size() < 3 || env.n >= maxPoints)
            continue;
        Point p;
        p.t = std::clamp (c[0].getFloatValue(), 0.0f, 10000.0f);
        p.v = c[1].getFloatValue();
        p.courbe = std::clamp (c[2].getFloatValue(), -1.0f, 1.0f);
        p.suit = c.size() < 4 || c[3].getIntValue() != 0;
        if (std::isfinite (p.v))
            env.p[env.n++] = p;
    }
    env.trier();
}
} // namespace

ModeleSnare::ModeleSnare (juce::AudioProcessorValueTreeState& s, Hote& hote) : apvts (s), h (hote)
{
    params.attacher (apvts);
    for (auto* p : apvts.processor.getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            apvts.addParameterListener (w->paramID, this);
    etatInitial();
    startTimerHz (15);
}

ModeleSnare::~ModeleSnare()
{
    stopTimer();
    for (auto* p : apvts.processor.getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            apvts.removeParameterListener (w->paramID, this);
}

//==============================================================================
Params ModeleSnare::lireParams() const
{
    Params p;
    params.lire (p);
    return p;
}

ReglagesMaster ModeleSnare::lireMaster() const
{
    ReglagesMaster r;
    params.lire (r);
    r.ordre = e.ordreFx;
    return r;
}

Modele ModeleSnare::construire() const
{
    const juce::ScopedLock l (verrou);
    Modele m;
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto& u = e.l[k];
        auto& x = m.l[k];
        x.ech = k == idxSynth ? nullptr : u.ech.get();
        x.defil = u.defil;
        x.duree = u.duree;
        x.alignMs = u.alignMs;
        x.alignInverse = u.alignInverse;
        for (int j = 0; j < 3; ++j)
            x.env[j] = u.env[j];
        x.verrouPhase = u.verrou;
    }
    m.envMaster = e.envMaster;
    m.generation = generation;
    return m;
}

float ModeleSnare::param (const juce::String& id) const
{
    if (auto* v = apvts.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

void ModeleSnare::setParam (const juce::String& id, float valeur)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
}

juce::String ModeleSnare::nomLayer (int k) const
{
    return k == idxSynth ? juce::String ("SYNTH") : "S" + juce::String (k + 1);
}

void ModeleSnare::dire (const juce::String& t)
{
    texte = t;
    sendChangeMessage();
}

//==============================================================================
void ModeleSnare::publier()
{
    Modele m;
    std::vector<EchPtr> retenus;
    {
        const juce::ScopedLock l (verrou);
        ++generation;
        m = construire();
        for (const auto& u : e.l)
            if (u.ech != nullptr)
            {
                retenus.push_back (u.ech);
                bool vu = false;
                for (auto& [ech, gen] : enService)
                    if (ech == u.ech)
                    {
                        gen = generation;
                        vu = true;
                    }
                if (! vu)
                    enService.emplace_back (u.ech, generation);
            }
    }
    const auto p = lireParams();
    const double sr = h.frequence();
    srPublie = sr;
    if (p.parts && (p.autoCourbe[0] || p.autoCourbe[1]))
        Moteur::mesurerRho (p, m, sr);
    ordrePublie.store (e.ordreFx, std::memory_order_relaxed);
    h.publier (m);
    if (apercuActif)
        calcul.demander (p, m, lireMaster(), sr, std::move (retenus));
}

void ModeleSnare::demanderApercu()
{
    apercuActif = true;
    publier();
}

void ModeleSnare::setApercuActif (bool oui)
{
    apercuActif = oui;
    if (! oui)
        return;
    publier();
    // premiere ouverture : on attend le premier apercu (quelques ms) pour ne pas montrer un ecran vide
    for (int i = 0; i < 60 && calcul.resultat() == nullptr; ++i)
        juce::Thread::sleep (5);
}

void ModeleSnare::parameterChanged (const juce::String&, float) { paramsSales.store (true); }

void ModeleSnare::timerCallback()
{
    const double t = maintenant();
    if (paramsSales.exchange (false))
    {
        publier();
        if (! ignorer && t - derniereInteraction < 2000.0)
        {
            sale = true;
            dernierChangement = t;
            modifiePreset = true;
        }
        sendChangeMessage();
    }
    // l'hote a change de frequence : ressemblance des fondus et apercu recalcules
    if (std::abs (h.frequence() - srPublie) > 0.5)
        publier();
    const bool souris = juce::Desktop::getInstance().getMainMouseSource().isDragging();
    if (sale && ! souris && t - dernierChangement > 300.0)
        valider();
    if (ignorer && t - dernierChangement > 400.0)
        ignorer = false;

    // samples que plus personne ne joue ni ne garde (annulation, A/B) : liberes ici, jamais dans le fil audio
    const auto vue = h.generationVue();
    enService.erase (std::remove_if (enService.begin(), enService.end(),
                                     [vue] (const auto& x) { return x.second < vue && x.first.use_count() == 1; }),
                     enService.end());
}

void ModeleSnare::toucher()
{
    derniereInteraction = maintenant();
    // un nouveau geste : ce qui change ensuite vient de la personne, plus de l'annulation d'avant
    ignorer = false;
}

void ModeleSnare::modifier (const std::function<void (EtatUi&)>& f, bool aValider)
{
    {
        const juce::ScopedLock l (verrou);
        f (e);
        sale = true;
        dernierChangement = maintenant();
        modifiePreset = true;
    }
    publier();
    sendChangeMessage();
    if (aValider)
        valider();
}

ModeleSnare::Instantane ModeleSnare::capturer() const
{
    const juce::ScopedLock l (verrou);
    return { apvts.copyState(), e };
}

void ModeleSnare::appliquer (const Instantane& i)
{
    ignorer = true;
    dernierChangement = maintenant();
    apvts.replaceState (i.params.createCopy());
    {
        const juce::ScopedLock l (verrou);
        e = i.etat;
    }
    paramsSales.store (false);
    publier();
    sendChangeMessage();
}

void ModeleSnare::valider()
{
    const juce::ScopedLock l (verrou);
    // reglages changes par le modele lui-meme (hasard de SYNTH, volume compense...) : la minuterie ne les a pas
    // encore vus. Sans ca, ils n'auraient pas leur propre pas d'annulation et Annuler reviendrait un pas trop loin.
    if (! ignorer && paramsSales.exchange (false))
    {
        publier();
        sale = true;
        dernierChangement = maintenant();
        modifiePreset = true;
        sendChangeMessage();
    }
    if (! sale)
        return;
    pileAnnuler.push_back (valide);
    if (pileAnnuler.size() > maxAnnulations)
        pileAnnuler.erase (pileAnnuler.begin());
    pileRetablir.clear();
    valide = capturer();
    sale = false;
}

void ModeleSnare::annuler()
{
    const juce::ScopedLock l (verrou);
    valider();
    if (pileAnnuler.empty())
        return;
    pileRetablir.push_back (capturer());
    valide = pileAnnuler.back();
    pileAnnuler.pop_back();
    appliquer (valide);
    dire (fr ("Annulé"));
}

void ModeleSnare::retablir()
{
    const juce::ScopedLock l (verrou);
    valider();
    if (pileRetablir.empty())
        return;
    pileAnnuler.push_back (capturer());
    valide = pileRetablir.back();
    pileRetablir.pop_back();
    appliquer (valide);
    dire (fr ("Rétabli"));
}

void ModeleSnare::basculerAB()
{
    valider();
    abSlots[ab] = capturer();
    abRempli[ab] = true;
    ab ^= 1;
    if (! abRempli[ab])
    {
        abSlots[ab] = abSlots[ab ^ 1];
        abRempli[ab] = true;
    }
    pileAnnuler.push_back (valide);
    pileRetablir.clear();
    appliquer (abSlots[ab]);
    valide = capturer();
    dire (ab == 0 ? fr ("Version A") : fr ("Version B"));
}

//==============================================================================
void ModeleSnare::chargerEch (int k, EchPtr ech, const juce::String& source)
{
    if (k < 0 || k >= nbSamples)
        return;
    modifier ([&] (EtatUi& x) {
        auto& u = x.l[k];
        u.ech = std::move (ech);
        u.source = source;
        u.defil = 0;            // aligne sur son transitoire
        u.alignMs = 0.0f;
        u.alignInverse = false;
        u.duree = 0.0f;
    });
    // un bruit (rose, blanc...) dure longtemps et finirait d'un coup : il arrive raccourci, avec un fondu courbe
    const auto& u = e.l[k];
    const auto nom = (u.ech != nullptr ? juce::String (u.ech->nom) : juce::String()) + " " + source;
    if (nom.containsIgnoreCase ("noise") || nom.containsIgnoreCase ("bruit"))
    {
        modifier ([k] (EtatUi& x) { x.l[k].duree = dureeBruitMs; });
        setParam (prefixe (k) + "fin", 0.0f);
        setParam (prefixe (k) + "fout", fonduBruitMs);
        setParam (prefixe (k) + "cout", -40.0f);
    }
}

bool ModeleSnare::chargerFichier (int k, const juce::File& f)
{
    auto c = decodeur.depuisFichier (f);
    if (c.ech == nullptr)
    {
        dire (c.erreur);
        return false;
    }
    chargerEch (k, c.ech, f.getFullPathName());
    valider();
    dire (nomLayer (k) + " : " + f.getFileNameWithoutExtension() + fr (" chargé"));
    return true;
}

bool ModeleSnare::chargerEntree (int k, const Entree& en)
{
    auto c = bibliotheque.charger (en, decodeur);
    if (c.ech == nullptr)
    {
        dire (c.erreur);
        return false;
    }
    chargerEch (k, c.ech, en.cle);
    valider();
    dire (nomLayer (k) + " : " + en.nom + fr (" chargé"));
    return true;
}

int ModeleSnare::premierLayerVide() const
{
    for (int k = 0; k < nbSamples; ++k)
        if (e.l[k].ech == nullptr)
            return k;
    return -1;
}

void ModeleSnare::viderLayer (int k)
{
    if (k < 0 || k >= nbSamples || e.l[k].ech == nullptr)
        return;
    modifier ([k] (EtatUi& x) {
        x.l[k].ech = nullptr;
        x.l[k].source = {};
    }, true);
    dire (nomLayer (k) + fr (" vidé"));
}

void ModeleSnare::reglagesParDefaut (int k, bool viderAussi)
{
    if (k < 0 || k >= nbLayers)
        return;
    viderAussi = viderAussi && k < nbSamples && e.l[k].ech != nullptr;
    toucher();
    for (auto* p : apvts.processor.getParameters())
        if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (w->paramID.startsWith (prefixe (k)) && w->paramID != prefixe (k) + "role")
                w->setValueNotifyingHost (w->getDefaultValue());
    modifier ([k, viderAussi] (EtatUi& x) {
        auto& u = x.l[k];
        if (viderAussi)
        {
            u.ech = nullptr;
            u.source = {};
        }
        u.defil = 0;
        u.duree = 0.0f;
        u.alignMs = 0.0f;
        u.alignInverse = false;
        u.verrou = -1;
        enveloppesParDefaut (u.env, k == idxSynth);
    }, true);
    dire (nomLayer (k) + (viderAussi ? fr (" vidé, réglages par défaut") : fr (" : réglages par défaut")));
}

void ModeleSnare::setOrdreFx (fx::Ordre o)
{
    if (! fx::ordreValide (o))
        return;
    modifier ([o] (EtatUi& x) { x.ordreFx = o; }, true);
}

void ModeleSnare::setRole (int k, Role r)
{
    if (k >= 0 && k < nbSamples)
        setParam (prefixe (k) + "role", static_cast<float> (r));
}

void ModeleSnare::echanger (int a, int b)
{
    if (a == b || a < 0 || b < 0 || a >= nbSamples || b >= nbSamples)
        return;
    toucher();
    // reglages de l'hote : meme suffixe, prefixes echanges
    for (auto* p : apvts.processor.getParameters())
        if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (w->paramID.startsWith (prefixe (a)))
            {
                const auto suffixe = w->paramID.fromFirstOccurrenceOf ("_", false, false);
                if (auto* q = apvts.getParameter (prefixe (b) + suffixe))
                {
                    const float va = w->getValue(), vb = q->getValue();
                    w->setValueNotifyingHost (vb);
                    q->setValueNotifyingHost (va);
                }
            }
    modifier ([a, b] (EtatUi& x) {
        std::swap (x.l[a], x.l[b]);
        std::swap (x.verrouLayer[a], x.verrouLayer[b]);
    }, true);
    dire (nomLayer (a) + fr (" et ") + nomLayer (b) + fr (" échangés"));
}

void ModeleSnare::dupliquer (int a, int b)
{
    if (a == b || a < 0 || b < 0 || a >= nbSamples || b >= nbSamples)
        return;
    toucher();
    for (auto* p : apvts.processor.getParameters())
        if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (w->paramID.startsWith (prefixe (a)))
                if (auto* q = apvts.getParameter (prefixe (b) + w->paramID.fromFirstOccurrenceOf ("_", false, false)))
                    q->setValueNotifyingHost (w->getValue());
    modifier ([a, b] (EtatUi& x) { x.l[b] = x.l[a]; }, true);
    dire (nomLayer (a) + fr (" dupliqué dans ") + nomLayer (b));
}

void ModeleSnare::sampleVoisin (int k, int sens)
{
    if (k < 0 || k >= nbSamples)
        return;
    if (const auto* en = bibliotheque.voisine (e.l[k].source, sens))
        chargerEntree (k, *en);
}

//==============================================================================
void ModeleSnare::tirer (int k, juce::Random& r, const juce::Array<Entree>& choix)
{
    if (choix.isEmpty())
        return;
    const auto& en = choix.getReference (r.nextInt (choix.size()));
    auto c = bibliotheque.charger (en, decodeur);
    if (c.ech == nullptr)
        return;
    // niveaux rapproches : le volume compense l'ecart de niveau avec le sample remplace
    const float ancien = e.l[k].ech != nullptr ? e.l[k].ech->niveauDb : -18.0f;
    const auto pre = prefixe (k);
    setParam (pre + "vol", std::clamp (param (pre + "vol") + ancien - c.ech->niveauDb, -24.0f, 6.0f));
    if (e.hasardReglages)
    {
        const float d = std::clamp (e.doseHasard, 0.0f, 1.0f);
        auto bouge = [&] (const char* s, float ampl, float lo, float hi) {
            setParam (pre + s, std::clamp (param (pre + s) + (r.nextFloat() * 2.0f - 1.0f) * ampl * d, lo, hi));
        };
        bouge ("pitch", 4.0f, -12.0f, 12.0f);
        bouge ("filtre", 40.0f, -70.0f, 60.0f);
        bouge ("sat", 30.0f, 0.0f, 50.0f);
        bouge ("pan", 40.0f, -60.0f, 60.0f);
        bouge ("fout", 80.0f, 2.0f, 400.0f);
    }
    chargerEch (k, c.ech, en.cle);
}

void ModeleSnare::tirerLayer (int k)
{
    toucher();
    if (k == idxSynth)
    {
        if (e.verrouLayer[k])
            return dire (fr ("SYNTH est verrouillé"));
        juce::Random r;
        const float d = e.hasardReglages ? std::max (0.2f, e.doseHasard) : 0.3f;
        setParam ("syn_pitch", std::clamp ((r.nextFloat() * 2.0f - 1.0f) * 5.0f * d, -12.0f, 12.0f));
        setParam ("syn_harm", r.nextFloat() * 60.0f * d);
        valider();
        return dire (fr ("SYNTH tiré au hasard"));
    }
    if (k < 0 || k >= nbSamples)
        return;
    if (e.verrouLayer[k])
        return dire (nomLayer (k) + fr (" est verrouillé"));
    juce::Random r;
    tirer (k, r, bibliotheque.entrees());
    valider();
    dire (nomLayer (k) + fr (" tiré au hasard : ") + (e.l[k].ech != nullptr ? juce::String (e.l[k].ech->nom) : juce::String()));
}

void ModeleSnare::preparerParts()
{
    if (param ("prt_on") < 0.5f)
        return;
    for (int k = 0; k < nbSamples; ++k)
        if (e.l[k].ech != nullptr && static_cast<int> (std::lround (param (prefixe (k) + "role"))) != 0)
            return; // des roles existent deja : on les garde
    toucher();
    juce::Random r;
    const Role roles[3] { Role::attaque, Role::corps, Role::queue };
    int tires = 0;
    for (int k = 0; k < 3; ++k)
    {
        if (e.l[k].ech == nullptr && ! e.verrouLayer[k])
        {
            tirer (k, r, bibliotheque.entrees());
            if (e.l[k].ech != nullptr)
                ++tires;
        }
        setRole (k, roles[k]);
    }
    valider();
    dire (fr ("Parts : S1 = Attaque, S2 = Corps, S3 = Queue")
          + (tires > 0 ? fr (" (") + juce::String (tires) + fr (" tiré(s) au hasard)") : juce::String()));
}

void ModeleSnare::tirerPartie (Role role)
{
    toucher();
    const int i = static_cast<int> (role) - 1;
    if (i < 0 || i > 2)
        return;
    static const char* noms[] { "Attaque", "Corps", "Queue" };
    if (e.verrouPartie[i])
        return dire (juce::String (noms[i]) + fr (" est verrouillée"));
    juce::Random r;
    int n = 0;
    for (int k = 0; k < nbSamples; ++k)
        if (! e.verrouLayer[k] && e.l[k].ech != nullptr && static_cast<int> (std::lround (param (prefixe (k) + "role"))) == static_cast<int> (role))
        {
            tirer (k, r, bibliotheque.entrees());
            ++n;
        }
    if (n == 0) // partie vide : on la remplit dans le premier layer libre
    {
        const int k = premierLayerVide();
        if (k >= 0)
        {
            tirer (k, r, bibliotheque.entrees());
            setRole (k, role);
            setParam ("prt_on", 1.0f);
            ++n;
        }
    }
    valider();
    dire (juce::String (noms[i]) + fr (" : ") + juce::String (n) + fr (" layer(s) tiré(s) au hasard"));
}

void ModeleSnare::tirerTout()
{
    toucher();
    juce::Random r;
    const bool parts = param ("prt_on") > 0.5f;
    int n = 0;
    for (int k = 0; k < nbSamples; ++k)
    {
        if (e.l[k].ech == nullptr || e.verrouLayer[k])
            continue;
        const int role = static_cast<int> (std::lround (param (prefixe (k) + "role")));
        if (parts && role > 0 && e.verrouPartie[role - 1])
            continue;
        tirer (k, r, bibliotheque.entrees());
        ++n;
    }
    if (n == 0 && premierLayerVide() == 0)
        for (int k = 0; k < 3; ++k, ++n)
            tirer (k, r, bibliotheque.entrees());
    if (e.hasardReglages && ! e.verrouLayer[idxSynth])
        setParam ("syn_pitch", std::clamp ((r.nextFloat() * 2.0f - 1.0f) * 4.0f * e.doseHasard, -12.0f, 12.0f));
    valider();
    dire (fr ("Hasard : ") + juce::String (n) + fr (" layer(s) tiré(s). Ctrl+Z pour revenir."));
}

//==============================================================================
void ModeleSnare::aligner (int k)
{
    toucher();
    const auto p = lireParams();
    Modele m = construire();
    std::vector<EchPtr> garde;
    for (const auto& u : e.l)
        garde.push_back (u.ech);
    const auto res = alignerPhases (p, m, h.frequence(), k, e.referenceAlign);
    juce::StringArray faits;
    bool rien = true;
    for (const auto& r : res)
        if (r.applique)
        {
            rien = false;
            faits.add (nomLayer (r.layer) + " " + juce::String (r.decalageMs, 2) + " ms" + (r.inverse ? fr (" inversé") : juce::String())
                       + " (+" + juce::String (r.gainDb, 1) + " dB)");
        }
    if (rien)
        return dire (fr ("Aligner : gain négligeable, rien n'est changé."));
    modifier ([&] (EtatUi& x) {
        for (const auto& r : res)
            if (r.applique)
            {
                x.l[r.layer].alignMs = m.l[r.layer].alignMs;
                x.l[r.layer].alignInverse = m.l[r.layer].alignInverse;
            }
    }, true);
    dire (fr ("Aligné : ") + faits.joinIntoString (", "));
}

//==============================================================================
juce::AudioBuffer<float> ModeleSnare::rendreExport() const
{
    std::vector<EchPtr> garde;
    for (const auto& u : e.l)
        garde.push_back (u.ech);
    const auto p = lireParams();
    Modele m = construire();
    const double sr = h.frequence();
    if (p.parts && (p.autoCourbe[0] || p.autoCourbe[1]))
        Moteur::mesurerRho (p, m, sr);
    auto b = rendreSnare (p, m, lireMaster(), sr, 0, true);
    retirerSilenceDebut (b);
    return b;
}

EchPtr ModeleSnare::rendreLayerSeul (int k) const
{
    if (k < 0 || k >= nbLayers)
        return nullptr;
    const auto p = lireParams();
    auto m = construire();
    if (k != idxSynth && m.l[k].ech == nullptr)
        return nullptr;
    const double sr = h.frequence() > 1000.0 ? h.frequence() : 48000.0;
    if (p.parts && (p.autoCourbe[0] || p.autoCourbe[1]))
        Moteur::mesurerRho (p, m, sr); // memes fondus croises que dans le coup
    // SYNTH : sa longueur n'est pas dans l'apercu ; 4 s au plus, la fin silencieuse est retiree ensuite
    const double s = k == idxSynth ? std::max (Apercu::duree (p, m), 4.0) : Apercu::duree (p, m);
    const int n = static_cast<int> (std::min (s, dureeMaxCoup) * sr);
    auto e = std::make_shared<Echantillon>();
    e->sr = sr;
    e->g.assign (static_cast<size_t> (n), 0.0f);
    e->d.assign (static_cast<size_t> (n), 0.0f);
    OptionsRendu o;
    o.seulLayer = k;
    o.forcerActif = true; // meme coupe (M) ou eteint : on veut l'entendre
    Moteur::rendreCoup (p, m, sr, n, e->g.data(), e->d.data(), o);
    int fin = n;
    while (fin > 0 && std::abs (e->g[static_cast<size_t> (fin - 1)]) < 1.0e-5f && std::abs (e->d[static_cast<size_t> (fin - 1)]) < 1.0e-5f)
        --fin;
    if (fin == 0)
        return nullptr;
    e->g.resize (static_cast<size_t> (fin) + 1, 0.0f);
    e->d.resize (static_cast<size_t> (fin) + 1, 0.0f);
    // joue apres le limiteur : un layer pousse au-dela de 0 dBFS est baisse en bloc plutot qu'ecrete
    float crete = 0.0f;
    for (size_t i = 0; i < e->g.size(); ++i)
        crete = std::max ({ crete, std::abs (e->g[i]), std::abs (e->d[i]) });
    if (! std::isfinite (crete))
        return nullptr;
    if (crete > 0.97f)
        for (size_t i = 0; i < e->g.size(); ++i)
        {
            e->g[i] *= 0.97f / crete;
            e->d[i] *= 0.97f / crete;
        }
    e->nom = nomLayer (k).toStdString();
    return e;
}

double ModeleSnare::ecouterLayer (int k)
{
    auto e = rendreLayerSeul (k);
    if (e == nullptr)
        return 0.0;
    const double d = e->taille() / e->sr;
    h.auditionnerSansFx (std::move (e));
    return d;
}

juce::String ModeleSnare::nomExport() const
{
    return juce::File::createLegalFileName ("Droz Snare - " + preset + ".wav");
}

juce::File ModeleSnare::dossierExports() { return Bibliotheque::dossierDroz().getChildFile ("Exports"); }

bool ModeleSnare::ecrireExportDans (const juce::File& f, juce::String* raison) const
{
    auto dire_ = [raison] (const juce::String& r) {
        if (raison != nullptr)
            *raison = r;
        return false;
    };
    const auto b = rendreExport();
    if (! f.getParentDirectory().createDirectory())
        return dire_ (fr ("dossier impossible à créer : ") + f.getParentDirectory().getFullPathName());
    if (f.exists() && ! f.deleteFile())
        return dire_ (fr ("fichier occupé (ouvert par un autre logiciel ?) : ") + f.getFullPathName());
    juce::WavAudioFormat wav;
    auto flux = std::make_unique<juce::FileOutputStream> (f);
    if (! flux->openedOk())
        return dire_ (fr ("écriture refusée : ") + f.getFullPathName());
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (flux.get(), h.frequence(), 2, 24, {}, 0));
    if (w == nullptr)
        return dire_ (fr ("format WAV refusé"));
    flux.release();
    if (! w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()))
        return dire_ (fr ("disque plein ?"));
    return true;
}

juce::File ModeleSnare::ecrireExport (juce::String* raison) const
{
    // un nouveau nom a chaque export : "Droz Snare - <preset> 001.wav", 002...
    const auto dossier = dossierExports();
    const auto base = nomExport().upToLastOccurrenceOf (".wav", false, true);
    juce::File f;
    for (int i = 1; i < 100000; ++i)
    {
        f = dossier.getChildFile (base + " " + juce::String (i).paddedLeft ('0', 3) + ".wav");
        if (! f.exists())
            break;
    }
    if (! ecrireExportDans (f, raison))
        return {};
    return f;
}

//==============================================================================
const juce::StringArray& ModeleSnare::categoriesPresets()
{
    static const juce::StringArray c { "Snare", "Heavy snare", "Clap", "Rim", "Mes presets" };
    return c;
}

int ModeleSnare::nbExemples() { return nbPresetsUsine; }

std::vector<InfoPreset> ModeleSnare::listePresets() const
{
    if (maintenant() - cachePresetsT < 3000.0)
        return cachePresets;
    std::vector<InfoPreset> l;
    for (int i = 0; i < nbPresetsUsine; ++i)
        l.push_back ({ fr (presetsUsine[i].nom), presetsUsine[i].categorie, i, {} });
    // fichiers : Presets/<categorie>/nom.drozsnare ; ailleurs (ou categorie inconnue) : "Mes presets"
    auto fichiers = Bibliotheque::dossierPresets().findChildFiles (juce::File::findFiles, true, "*.drozsnare");
    struct Tri
    {
        static int compareElements (const juce::File& a, const juce::File& b)
        {
            return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension());
        }
    } tri;
    fichiers.sort (tri);
    for (const auto& f : fichiers)
    {
        auto cat = f.getParentDirectory().getFileName();
        const int c = categoriesPresets().indexOf (cat, true);
        cat = c >= 0 ? categoriesPresets()[c] : categoriesPresets()[categoriesPresets().size() - 1];
        l.push_back ({ f.getFileNameWithoutExtension(), cat, -1, f });
    }
    cachePresets = l;
    cachePresetsT = maintenant();
    return l;
}

juce::StringArray ModeleSnare::nomsPresets() const
{
    juce::StringArray noms;
    for (const auto& p : listePresets())
        noms.add (p.nom);
    return noms;
}

void ModeleSnare::chargerPreset (int index)
{
    const auto l = listePresets();
    if (index < 0 || index >= (int) l.size())
        return;
    const auto& info = l[(size_t) index];
    if (info.usine >= 0)
        return chargerExemple (info.usine);
    const auto f = info.fichier;
    const auto xml = juce::XmlDocument::parse (f);
    const auto t = xml != nullptr ? juce::ValueTree::fromXml (*xml) : juce::ValueTree();
    const auto p = t.getChildWithName (apvts.state.getType());
    const auto m = t.getChildWithName ("MODELE");
    if (! t.hasType ("DROZ_SNARE_PRESET") || ! p.isValid() || ! m.isValid())
        return dire (fr ("Preset illisible : ") + f.getFileName() + fr (" (rien n'a changé)"));
    valider();
    const auto avant = capturer();
    apvts.replaceState (p.createCopy());
    juce::String err;
    if (! depuisArbre (m, err))
    {
        appliquer (avant);
        return dire (fr ("Preset illisible : ") + f.getFileName() + " (" + err + ")");
    }
    pileAnnuler.push_back (avant);
    pileRetablir.clear();
    valide = capturer();
    preset = info.nom;
    fichierPreset = f;
    modifiePreset = false;
    dire (fr ("Preset chargé : ") + preset + (err.isNotEmpty() ? " (" + err + ")" : juce::String()));
}

int ModeleSnare::indexPreset() const
{
    const auto l = listePresets();
    for (size_t i = 0; i < l.size(); ++i)
        if (l[i].nom == preset && (fichierPreset == juce::File() ? l[i].usine >= 0 : l[i].fichier == fichierPreset))
            return (int) i;
    return -1;
}

void ModeleSnare::presetSuivant (int sens)
{
    const int n = (int) listePresets().size();
    if (n == 0)
        return;
    int i = indexPreset();
    i = i < 0 ? 0 : ((i + sens) % n + n) % n;
    chargerPreset (i);
}

bool ModeleSnare::sauverPreset (const juce::String& nom, const juce::String& categorie)
{
    const auto propre = juce::File::createLegalFileName (nom.trim());
    if (propre.isEmpty())
        return false;
    // rangement : Presets/<categorie>/ ; sans categorie donnee, le dossier du preset en cours
    auto dossier = Bibliotheque::dossierPresets();
    const int c = categoriesPresets().indexOf (categorie, true);
    if (c >= 0 && c < categoriesPresets().size() - 1)
        dossier = dossier.getChildFile (categoriesPresets()[c]);
    else if (categorie.isEmpty() && fichierPreset.existsAsFile())
        dossier = fichierPreset.getParentDirectory();
    juce::ValueTree t ("DROZ_SNARE_PRESET");
    t.setProperty ("version", 1, nullptr);
    t.appendChild (apvts.copyState(), nullptr);
    t.appendChild (versArbre (true), nullptr);
    dossier.createDirectory();
    const auto f = dossier.getChildFile (propre + ".drozsnare");
    auto xml = t.createXml();
    if (xml == nullptr || ! xml->writeTo (f))
    {
        dire (fr ("Impossible d'écrire ") + f.getFullPathName());
        return false;
    }
    preset = propre;
    fichierPreset = f;
    modifiePreset = false;
    relirePresets();
    dire (fr ("Preset enregistré : ") + f.getFullPathName());
    return true;
}

bool ModeleSnare::renommerPreset (const juce::String& nouveau)
{
    const auto propre = juce::File::createLegalFileName (nouveau.trim());
    if (! fichierPreset.existsAsFile() || propre.isEmpty())
        return false;
    const auto f = fichierPreset.getSiblingFile (propre + ".drozsnare");
    if (! fichierPreset.moveFileTo (f))
        return false;
    fichierPreset = f;
    preset = propre;
    relirePresets();
    dire (fr ("Preset renommé : ") + propre);
    return true;
}

bool ModeleSnare::supprimerPreset()
{
    if (! fichierPreset.existsAsFile() || ! fichierPreset.deleteFile())
        return false;
    relirePresets();
    dire (fr ("Preset supprimé : ") + preset);
    fichierPreset = juce::File();
    preset = "Nouveau";
    return true;
}

void ModeleSnare::chargerExemple (int k)
{
    if (k < 0 || k >= nbPresetsUsine)
        return;
    valider();
    const auto avant = capturer();
    // reglages a leur valeur par defaut, puis le preset
    for (auto* p : apvts.processor.getParameters())
        p->setValueNotifyingHost (p->getDefaultValue());
    EtatUi x;
    for (int i = 0; i < nbLayers; ++i)
        enveloppesParDefaut (x.l[i].env, i == idxSynth);
    // un son de la banque d'usine, par son nom de fichier ; dureeMs > 0 : layer raccourci a cette longueur
    auto son = [&] (int layer, const char* fichier, float dureeMs = 0.0f) {
        const int i = Bibliotheque::indexIntegre (fichier);
        if (i < 0)
            return;
        auto c = Bibliotheque::chargerIntegre (i, decodeur);
        x.l[layer].ech = c.ech;
        x.l[layer].source = Bibliotheque::cleIntegre (i);
        x.l[layer].duree = dureeMs;
    };
    auto parts = [&] (const char* a, const char* c, const char* q) {
        setParam ("prt_on", 1.0f);
        son (0, a);
        son (1, c);
        son (2, q);
        setRole (0, Role::attaque);
        setRole (1, Role::corps);
        setRole (2, Role::queue);
    };
    auto prm = [&] (std::initializer_list<std::pair<const char*, float>> l) {
        for (auto [id, v] : l)
            setParam (id, v);
    };
    switch (k)
    {
        case 0: // bout a bout : attaque seche, corps lourd, queue de bruit rose
            parts ("Hard-Snare-8.wav", "Snare-Heavy-11.wav", "Pink-noise.wav");
            x.l[2].duree = 260.0f;
            prm ({ { "l3_fout", 200.0f }, { "l3_cout", -40.0f }, { "l3_vol", -6.0f }, { "l3_filtre", 25.0f } });
            break;
        case 1: // superpose : deux heavy empilees + une pointe de bruit blanc
            son (0, "Heavy-Snare-from-Serum-8.wav");
            son (1, "Snare-Heavy-11.wav");
            son (2, "White-noise.wav", 220.0f);
            prm ({ { "l2_vol", -6.0f }, { "l2_filtre", -35.0f }, { "l3_vol", -12.0f }, { "l3_filtre", 30.0f },
                   { "l3_fout", 180.0f }, { "l3_cout", -40.0f }, { "l1_vol", -3.0f } });
            break;
        case 2: // mixte : trois parties + un layer Libre de bruit, chaine FX allumee
            parts ("DnB-Snare-2.wav", "Hip-hop-snare.wav", "Trap-Snare-2.wav");
            son (3, "White-noise.wav", 240.0f);
            prm ({ { "l4_vol", -14.0f }, { "l4_filtre", 40.0f }, { "l4_fout", 200.0f }, { "l4_cout", -40.0f },
                   { "fx_cmp_seuil", -20.0f }, { "fx_cmp_ratio", 4.0f }, { "fx_cmp_gain", 6.0f }, { "fx_eq_lc", 60.0f },
                   { "fx_eq_b1f", 220.0f }, { "fx_eq_b1g", 3.0f }, { "fx_eq_hc", 12000.0f }, { "fx_rev_mix", 15.0f },
                   { "fx_rev_duree", 0.8f }, { "fx_clp_on", 1.0f }, { "fx_clp_in", 3.0f } });
            break;
        case 3: // hip hop
            son (0, "Hip-hop-snare.wav");
            son (1, "Hip-hop-snare-1.wav");
            prm ({ { "l2_vol", -6.0f }, { "l2_filtre", 20.0f }, { "fx_cmp_seuil", -18.0f }, { "fx_cmp_ratio", 3.0f } });
            break;
        case 4: // trap : snare + clap + air
            son (0, "Trap-Snare.wav");
            son (1, "Clap-Factory-1.wav");
            son (2, "White-noise.wav", 160.0f);
            prm ({ { "l2_vol", -5.0f }, { "l3_vol", -16.0f }, { "l3_filtre", 45.0f }, { "l3_fout", 140.0f }, { "l3_cout", -50.0f } });
            break;
        case 5: // heavy dub : longue, reverb
            son (0, "Dub-Snare-YoY-7.wav");
            son (1, "Heavy-Snare-from-Serum-13.wav");
            prm ({ { "l2_vol", -9.0f }, { "l2_filtre", -30.0f }, { "fx_rev_mix", 25.0f }, { "fx_rev_duree", 1.6f },
                   { "fx_cmp_seuil", -22.0f }, { "fx_cmp_ratio", 4.0f }, { "fx_cmp_gain", 4.0f } });
            break;
        case 6: // heavy big : grosse, saturee
            son (0, "Big-snare.wav");
            son (1, "Shatta-snare-2.wav");
            prm ({ { "l2_vol", -6.0f }, { "fx_sat_drive", 9.0f }, { "fx_cmp_seuil", -20.0f }, { "fx_cmp_ratio", 5.0f } });
            break;
        case 7: // clap factory : deux claps empiles
            son (0, "Clap-Factory.wav");
            son (1, "Clap-Factory-3.wav");
            prm ({ { "l2_vol", -4.0f }, { "l2_pan", 25.0f }, { "l1_pan", -10.0f } });
            break;
        case 8: // snare clap
            son (0, "DnB-Snare.wav");
            son (1, "Clap-Factory-2.wav");
            prm ({ { "l2_vol", -3.0f } });
            break;
        case 9: // clap large : reverb et air
            son (0, "Clap-Factory-4.wav");
            son (1, "White-noise.wav", 200.0f);
            prm ({ { "l2_vol", -18.0f }, { "l2_filtre", 40.0f }, { "l2_fout", 170.0f }, { "l2_cout", -40.0f },
                   { "fx_rev_mix", 30.0f }, { "fx_rev_duree", 1.2f } });
            break;
        case 10: // rim tight : court, fin
            son (0, "Snare-Tight-7.wav", 120.0f);
            prm ({ { "l1_filtre", 45.0f }, { "l1_fout", 60.0f }, { "l1_cout", -50.0f } });
            break;
        default: // rim sec : deux attaques courtes
            son (0, "Hip-hop-snare-1.wav", 90.0f);
            son (1, "DnB-Snare-2.wav", 80.0f);
            prm ({ { "l1_filtre", 35.0f }, { "l1_fout", 40.0f }, { "l2_filtre", 50.0f }, { "l2_vol", -6.0f }, { "l2_fout", 40.0f } });
            break;
    }
    {
        const juce::ScopedLock l (verrou);
        e = x;
    }
    paramsSales.store (false);
    publier();
    pileAnnuler.push_back (avant);
    pileRetablir.clear();
    valide = capturer();
    sale = false;
    preset = fr (presetsUsine[k].nom);
    fichierPreset = juce::File();
    modifiePreset = false;
    dire (fr ("Preset chargé : ") + preset);
}

//==============================================================================
void ModeleSnare::etatInitial()
{
    EtatUi x;
    for (int i = 0; i < nbLayers; ++i)
        enveloppesParDefaut (x.l[i].env, i == idxSynth);
    // une snare tout de suite : un son de la banque d'usine dans S1
    if (const int i = Bibliotheque::indexIntegre ("Hip-hop-snare.wav"); i >= 0)
    {
        auto c = Bibliotheque::chargerIntegre (i, decodeur);
        x.l[0].ech = c.ech;
        x.l[0].source = Bibliotheque::cleIntegre (i);
    }
    {
        const juce::ScopedLock l (verrou);
        e = x;
        pileAnnuler.clear();
        pileRetablir.clear();
        sale = false;
    }
    publier();
    valide = capturer();
}

juce::ValueTree ModeleSnare::versArbre (bool avecAudio) const
{
    const juce::ScopedLock l (verrou);
    juce::ValueTree t ("MODELE");
    t.setProperty ("version", etatModeleVersion, nullptr);
    t.setProperty ("refAlign", e.referenceAlign, nullptr);
    t.setProperty ("hasardReglages", e.hasardReglages, nullptr);
    t.setProperty ("doseHasard", e.doseHasard, nullptr);
    t.setProperty ("ecouteAuto", e.ecouteAuto, nullptr);
    t.setProperty ("ordreFx", juce::String::toHexString (static_cast<juce::int64> (e.ordreFx)), nullptr);
    t.setProperty ("envMaster", enveloppeVersTexte (e.envMaster), nullptr);
    juce::String vl, vp;
    for (bool b : e.verrouLayer)
        vl << (b ? "1" : "0");
    for (bool b : e.verrouPartie)
        vp << (b ? "1" : "0");
    t.setProperty ("verrous", vl, nullptr);
    t.setProperty ("verrousParties", vp, nullptr);

    std::vector<const Echantillon*> samples;
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto& u = e.l[k];
        juce::ValueTree c ("LAYER");
        c.setProperty ("index", k, nullptr);
        int idx = -1;
        if (u.ech != nullptr)
        {
            for (size_t i = 0; i < samples.size(); ++i)
                if (samples[i] == u.ech.get())
                    idx = static_cast<int> (i);
            if (idx < 0)
            {
                idx = static_cast<int> (samples.size());
                samples.push_back (u.ech.get());
            }
        }
        c.setProperty ("sample", idx, nullptr);
        c.setProperty ("source", u.source, nullptr);
        c.setProperty ("defil", u.defil, nullptr);
        c.setProperty ("duree", u.duree, nullptr);
        c.setProperty ("alignMs", u.alignMs, nullptr);
        c.setProperty ("alignInverse", u.alignInverse, nullptr);
        c.setProperty ("verrouPhase", u.verrou, nullptr);
        for (int j = 0; j < 3; ++j)
            c.setProperty ("env" + juce::String (j), enveloppeVersTexte (u.env[j]), nullptr);
        t.appendChild (c, nullptr);
    }
    for (size_t i = 0; i < samples.size(); ++i)
    {
        const auto* s = samples[i];
        juce::ValueTree c ("SAMPLE");
        c.setProperty ("index", static_cast<int> (i), nullptr);
        c.setProperty ("nom", juce::String::fromUTF8 (s->nom.c_str()), nullptr);
        c.setProperty ("chemin", juce::String::fromUTF8 (s->chemin.c_str()), nullptr);
        c.setProperty ("sr", s->sr, nullptr);
        if (avecAudio)
        {
            // l'audio est garde dans le projet, compresse sans perte : il se rouvre meme si le fichier a disparu
            const auto flac = const_cast<Decodeur&> (decodeur).versFlac (*s);
            c.setProperty ("flac", flac.toBase64Encoding(), nullptr);
        }
        t.appendChild (c, nullptr);
    }
    return t;
}

bool ModeleSnare::depuisArbre (const juce::ValueTree& t, juce::String& erreur)
{
    if (! t.hasType ("MODELE"))
    {
        erreur = fr ("pas de modèle");
        return false;
    }
    // version 1 : format actuel. Une version plus recente se lit au mieux (champs inconnus ignores).
    std::map<int, EchPtr> samples;
    juce::StringArray perdus;
    for (const auto& c : t)
    {
        if (! c.hasType ("SAMPLE"))
            continue;
        const int idx = c.getProperty ("index", -1);
        const juce::String nom = c.getProperty ("nom").toString(), chemin = c.getProperty ("chemin").toString();
        Chargement ch;
        juce::MemoryBlock flac;
        if (c.hasProperty ("flac") && flac.fromBase64Encoding (c.getProperty ("flac").toString()))
            ch = decodeur.depuisFlac (flac, nom, chemin, static_cast<double> (c.getProperty ("sr", 0.0)));
        if (ch.ech == nullptr && chemin.startsWith ("usine:"))
            for (int i = 0; i < Bibliotheque::nbIntegres(); ++i)
                if (Bibliotheque::cleIntegre (i) == chemin)
                    ch = Bibliotheque::chargerIntegre (i, decodeur);
        if (ch.ech == nullptr && chemin.isNotEmpty() && juce::File::isAbsolutePath (chemin))
            ch = decodeur.depuisFichier (juce::File (chemin));
        if (ch.ech != nullptr)
            samples[idx] = ch.ech;
        else
            perdus.add (nom);
    }
    EtatUi x;
    for (int k = 0; k < nbLayers; ++k)
        enveloppesParDefaut (x.l[k].env, k == idxSynth);
    x.referenceAlign = std::clamp (static_cast<int> (t.getProperty ("refAlign", -1)), -1, nbLayers - 1);
    x.hasardReglages = t.getProperty ("hasardReglages", false);
    x.doseHasard = std::clamp (static_cast<float> (t.getProperty ("doseHasard", 0.3f)), 0.0f, 1.0f);
    x.ecouteAuto = t.getProperty ("ecouteAuto", true);
    {
        const auto o = static_cast<fx::Ordre> (t.getProperty ("ordreFx").toString().getHexValue64());
        x.ordreFx = fx::ordreValide (o) ? o : fx::ordreDefaut;
    }
    if (t.hasProperty ("envMaster")) // 0.2.0 ; absent (etat plus ancien) : a plat
    {
        texteVersEnveloppe (t.getProperty ("envMaster").toString(), x.envMaster);
        if (x.envMaster.n == 0)
            x.envMaster = enveloppePlate (1.0f);
    }
    const auto vl = t.getProperty ("verrous").toString(), vp = t.getProperty ("verrousParties").toString();
    for (int k = 0; k < nbLayers; ++k)
        x.verrouLayer[k] = k < vl.length() && vl[k] == '1';
    for (int k = 0; k < 3; ++k)
        x.verrouPartie[k] = k < vp.length() && vp[k] == '1';
    for (const auto& c : t)
    {
        if (! c.hasType ("LAYER"))
            continue;
        const int k = c.getProperty ("index", -1);
        if (k < 0 || k >= nbLayers)
            continue;
        auto& u = x.l[k];
        if (auto it = samples.find (static_cast<int> (c.getProperty ("sample", -1))); it != samples.end() && k != idxSynth)
            u.ech = it->second;
        u.source = c.getProperty ("source").toString();
        u.defil = std::clamp (static_cast<int> (c.getProperty ("defil", 0)), -2000000, 2000000);
        u.duree = std::clamp (static_cast<float> (c.getProperty ("duree", 0.0f)), 0.0f, 10000.0f);
        u.alignMs = std::clamp (static_cast<float> (c.getProperty ("alignMs", 0.0f)), -50.0f, 50.0f);
        u.alignInverse = c.getProperty ("alignInverse", false);
        u.verrou = std::clamp (static_cast<int> (c.getProperty ("verrouPhase", -1)), -1, maxPoints - 1);
        for (int j = 0; j < 3; ++j)
            if (c.hasProperty ("env" + juce::String (j)))
                texteVersEnveloppe (c.getProperty ("env" + juce::String (j)).toString(), u.env[j]);
    }
    {
        const juce::ScopedLock l (verrou);
        e = x;
        pileAnnuler.clear();
        pileRetablir.clear();
        sale = false;
    }
    paramsSales.store (false);
    publier();
    valide = capturer();
    if (perdus.size() > 0)
        erreur = fr ("samples illisibles : ") + perdus.joinIntoString (", ");
    sendChangeMessage();
    return true;
}
} // namespace snare
