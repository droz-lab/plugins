#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace transi;

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 1 : jusqu'a la 0.2.0, un sample par lane et des lanes Sample. 2 : plusieurs samples par lane audio, pre et post.
// 3 (0.4.0) : lanes Noise a part, plus de tonalite, Pitch general et depart de la note.
constexpr int versionEtat = 3;

std::unique_ptr<juce::AudioParameterFloat> parametre (const juce::String& id, const juce::String& nom, int reglage, float defaut)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, nom, juce::NormalisableRange<float> (0.0f, 1.0f), defaut,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([reglage] (float y, int) { return texteDe (reglage, y); })
            .withValueFromStringFunction ([reglage] (const juce::String& t) { return normeDepuisTexte (reglage, t); }));
}
juce::AudioParameterFloatAttributes pourCent()
{
    return juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float y, int) { return juce::String (juce::roundToInt (y * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return juce::jlimit (0.0f, 1.0f, t.getFloatValue() * 0.01f); });
}
} // namespace

PluginProcessor::PluginProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    courant = presetInit();
    auto fr = [] (const char* s) { return juce::String::fromUTF8 (s); };
    auto ajoute = [this] (auto p, int lane, int id)
    {
        auto* brut = p.get();
        addParameter (p.release());
        if (id >= 0)
        {
            auto d = std::make_unique<Double>();
            d->p = brut;
            d->lane = lane;
            d->id = id;
            doubles.push_back (std::move (d));
        }
        return brut;
    };
    // Les identifiants et leur numero de version ne changent JAMAIS apres une sortie.
    pMesures = ajoute (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "win_bars", 1 }, fr ("Durée"), 1, Etat::maxMesures, courant.mesures,
                                                                  juce::AudioParameterIntAttributes().withLabel ("mesures")), -2, 0);
    pCentre = ajoute (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "win_centre", 1 }, "Centre", juce::NormalisableRange<float> (0.0f, 1.0f), courant.centre, pourCent()), -2, 1);
    pDose = ajoute (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "rnd_amount", 1 }, "Random", juce::NormalisableRange<float> (0.0f, 1.0f), 0.25f, pourCent()), 0, -1);
    pEntree = ajoute (parametre ("master_in", fr ("Entrée master"), m_in, defautDe (m_in)), -1, m_in);
    for (int i = 0; i < Etat::maxLanes; ++i)
    {
        const auto l = "l" + juce::String (i + 1) + "_", n = "Lane " + juce::String (i + 1) + " ";
        auto& q = pLanes[(size_t) i];
        q.volume = ajoute (parametre (l + "vol", n + "Volume", vol, defautDe (vol)), i, vol);
        q.hauteur = ajoute (parametre (l + "pitch", n + "Pitch", pitch, defautDe (pitch)), i, pitch);
        q.coupe = ajoute (parametre (l + "lp", n + "Coupe-haut", f_lp, defautDe (f_lp)), i, f_lp);
        q.passe = ajoute (parametre (l + "passage", n + "Passage", passage, defautDe (passage)), i, passage);
    }
    pSauvage = ajoute (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "rnd_wild", 1 }, "Random sauvage", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, pourCent()), 0, -1);
    publier();
    valider();
    startTimerHz (20);
}

PluginProcessor::~PluginProcessor() { stopTimer(); }

float& PluginProcessor::champ (Etat& e, int lane, int id)
{
    return lane == -1 ? e.master.v[(size_t) id] : e.lanes[(size_t) lane].v[(size_t) id];
}

void PluginProcessor::poserDose (float d)
{
    d = juce::jlimit (0.0f, doseMax, d);
    pDose->setValueNotifyingHost (juce::jmin (1.0f, d));
    pSauvage->setValueNotifyingHost (juce::jmax (0.0f, (d - 1.0f) / (doseMax - 1.0f)));
}
void PluginProcessor::gesteDose (bool debut)
{
    for (auto* q : { pDose, pSauvage })
        debut ? q->beginChangeGesture() : q->endChangeGesture();
}

/** Ce que dit le modele pour un parametre, entre 0 et 1. Negatif : rien (pas de lane a cette place). */
static float duModele (const Etat& e, int lane, int id)
{
    if (lane == -2)
        return id == 0 ? (float) (e.mesures - 1) / (float) (Etat::maxMesures - 1) : e.centre;
    if (lane == -1)
        return e.master.v[(size_t) id];
    return lane < (int) e.lanes.size() ? e.lanes[(size_t) lane].v[(size_t) id] : -1.0f;
}

/** Donne a l'hote ce que le modele vient de changer, et rien d'autre. Le geste reste ouvert jusqu'a valider(). */
void PluginProcessor::pousserParametres (const Etat& e)
{
    for (auto& d : doubles)
        if (const float y = duModele (e, d->lane, d->id); y >= 0.0f && std::abs (d->connu.load() - y) > 1.0e-6f)
        {
            if (! std::exchange (d->tenu, true))
                d->p->beginChangeGesture();
            d->connu = y;
            d->p->setValueNotifyingHost (y);
            d->connu = d->p->getValue();
        }
}

void PluginProcessor::lacher()
{
    for (auto& d : doubles)
        if (std::exchange (d->tenu, false))
            d->p->endChangeGesture();
}

Directs PluginProcessor::directs() const noexcept
{
    Directs d;
    d.mesures = pMesures->get();
    d.centre = pCentre->get();
    d.entree = pEntree->get();
    for (size_t i = 0; i < pLanes.size(); ++i)
        d.lanes[i] = { pLanes[i].volume->get(), pLanes[i].hauteur->get(), pLanes[i].coupe->get(), pLanes[i].passe->get() };
    return d;
}

void PluginProcessor::lireParametres (Etat& e) const
{
    for (auto& d : doubles)
    {
        const float y = d->p->getValue(), m = duModele (e, d->lane, d->id);
        if (m < 0.0f || std::abs (y - m) <= 1.0e-6f)
            continue;
        if (d->lane == -2)
        {
            if (d->id == 0)
                e.mesures = 1 + juce::roundToInt (y * (float) (Etat::maxMesures - 1));
            else
                e.centre = y;
        }
        else
            champ (e, d->lane, d->id) = y;
    }
}

/** Ce que l'hote a bouge depuis la derniere fois entre dans le modele. */
bool PluginProcessor::absorber()
{
    bool bouge = false;
    for (auto& d : doubles)
        if (const float y = d->p->getValue(); std::abs (y - d->connu.load()) > 1.0e-6f)
        {
            d->connu = y;
            if (duModele (courant, d->lane, d->id) < 0.0f)
                continue; // place vide
            bouge = true;
            if (d->lane != -2)
                champ (courant, d->lane, d->id) = y;
            else if (d->id == 0)
                courant.mesures = 1 + juce::roundToInt (y * (float) (Etat::maxMesures - 1));
            else
                courant.centre = y;
        }
    return bouge;
}

/** L'hote (automation, surface de controle) a bouge un parametre : le modele suit, sans entrer dans l'historique. */
void PluginProcessor::recevoirParametres()
{
    if (! absorber())
        return;
    ++versionModele;
    publier();
}

void PluginProcessor::publier()
{
    {
        // Le plan d'abord : il sait ce que l'hote affiche encore, le son ne joue jamais une valeur pour une autre lane
        const auto hote = directs();
        const juce::ScopedLock sl (verrou);
        dernier = courant;
        plan = fairePlan (courant, banque, plan.get(), &hote);
        if (frequence.load() > 0)
            moteur.publier (plan);
    }
    pousserParametres (courant);
    const juce::ScopedLock sl (verrou);
    auto traine = [] (const Lane& l)
    {
        double x = 0;
        if (l.fx[fxDelai])
            x += 6.0;
        if (l.fx[fxReverb])
            x += 1.7 * vraie (r_dec, l.v[r_dec]); // de -60 a -100 dB
        return x;
    };
    double q = 1.0;
    for (const auto& l : courant.lanes)
        q = juce::jmax (q, traine (l));
    queue = q + traine (courant.master); // le master prolonge ce que les lanes laissent
    rendreFond();
}

void PluginProcessor::rendreFond()
{
    if (frequence.load() > 0 && plan != nullptr)
    {
        tempoFond = tempo.load();
        atelier.demander (plan, frequence.load(), tempoFond.load());
    }
}

void PluginProcessor::valider()
{
    lacher();
    if (place >= 0 && versArbre (histoire[(size_t) place]).isEquivalentTo (versArbre (courant)))
        return; // rien n'a change
    histoire.resize ((size_t) (place + 1));
    histoire.push_back (courant);
    if (histoire.size() > 80)
        histoire.erase (histoire.begin());
    place = (int) histoire.size() - 1;
}

void PluginProcessor::aller (int d)
{
    if (place + d < 0 || place + d >= (int) histoire.size())
        return;
    place += d;
    const auto avant = std::move (courant);
    courant = histoire[(size_t) place];
    if (std::abs (courant.depart - avant.depart) > 1.0e-9) // Jouer suit la note
    {
        vue.debut = courant.depart;
        vue.fin = 1;
    }
    for (auto& l : courant.lanes) // annuler ne referme pas les lanes
        if (const auto* a = avant.lane (l.uid))
            l.ouverte = a->ouverte;
    courant.chaque ([&avant] (Lane& l) { if (const auto* a = avant.lane (l.uid)) l.hauteur = a->hauteur; });
    for (size_t i = 0; i < juce::jmin (avant.maitresses.size(), courant.maitresses.size()); ++i)
        courant.maitresses[i].hauteur = avant.maitresses[i].hauteur;
    histoire[(size_t) place] = courant; // sinon le prochain clic croirait a un changement et effacerait Retablir
    ++versionModele;
    ++nbRemplacements;
    publier();
    lacher();
}

void PluginProcessor::timerCallback()
{
    std::unique_ptr<Etat> recu;
    {
        const juce::ScopedLock sl (verrou);
        recu = std::move (aAdopter);
    }
    if (recu != nullptr)
    {
        courant = std::move (*recu);
        vue.debut = courant.depart;
        vue.fin = 1;
        histoire.clear();
        place = -1;
        ++versionModele;
        ++nbRemplacements;
        publier();
        valider();
    }
    recevoirParametres();
    if (std::abs (tempo.load() - tempoFond.load()) > 0.005)
    {
        const juce::ScopedLock sl (verrou);
        rendreFond();
    }
    if (auto r = atelier.dernier(); r != nullptr && r->numero != rendusVus)
    {
        rendusVus = r->numero;
        ecoute.donner (r);
    }
}

float PluginProcessor::niveau (int uid)
{
    float x = 0;
    if (uid == uidMaster)
        x = moteur.niveau (Etat::maxLanes);
    else if (const juce::ScopedLock sl (verrou); plan != nullptr)
        for (size_t i = 0; i < plan->e.lanes.size(); ++i)
            if (plan->e.lanes[i].uid == uid)
                x = moteur.niveau (plan->place[i]);
    const double t = ecoute.temps();
    const auto r = atelier.dernier();
    if (t < 0 || r == nullptr)
        return x;
    if (uid == uidMaster)
    {
        const int n = r->son.getNumSamples(), de = juce::jlimit (0, n, (int) (t * r->sr)), m = juce::jmin (n - de, (int) (0.03 * r->sr));
        return m > 0 ? juce::jmax (x, r->son.getMagnitude (de, m)) : x;
    }
    const auto it = r->lanes.find (uid);
    const int k = (int) (t / r->duree * Rendu::nbCretes);
    return it != r->lanes.end() && k >= 0 && k < (int) it->second->cretes.size() ? juce::jmax (x, it->second->cretes[(size_t) k]) : x;
}

double PluginProcessor::getTailLengthSeconds() const
{
    return pMesures->get() * 240.0 / juce::jlimit (20.0, 999.0, tempo.load()) + queue.load();
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    PlanPtr p;
    {
        const juce::ScopedLock sl (verrou);
        p = plan;
    }
    moteur.prepare (sampleRate, p);
    setLatencySamples (moteur.latence());
    sortie.setSize (2, juce::jmax (1, samplesPerBlock));
    frequence = sampleRate;
    const juce::ScopedLock sl (verrou);
    if (plan != p) // un changement est arrive pendant la preparation
        moteur.publier (plan);
    rendreFond();
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto o = layouts.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::ScopedNoDenormals sansDenormales;
    buffer.clear();
    const int total = buffer.getNumSamples(), canaux = buffer.getNumChannels();
    if (total == 0 || canaux == 0 || sortie.getNumSamples() == 0)
        return;

    const auto debut = juce::Time::getHighResolutionTicks();
    double t = 120.0;
    bool enLecture = false;
    if (auto* tete = getPlayHead())
        if (const auto position = tete->getPosition())
        {
            t = position->getBpm().orFallback (120.0);
            enLecture = position->getIsPlaying();
        }
    t = std::isfinite (t) ? juce::jlimit (20.0, 999.0, t) : 120.0;
    tempo.store (t, std::memory_order_relaxed);
    if (lecturePrecedente && ! enLecture)
        moteur.couper(); // Stop de l'hote : la transition s'arrete, en fondu
    lecturePrecedente = enLecture;

    const auto d = directs();
    auto rendre = [&] (int de, int a)
    {
        while (de < a)
        {
            const int n = juce::jmin (a - de, sortie.getNumSamples());
            sortie.clear (0, n);
            moteur.rendre (d, t, sortie.getWritePointer (0), sortie.getWritePointer (1), n);
            ecoute.rendre (sortie.getWritePointer (0), sortie.getWritePointer (1), n);
            apercu.rendre (sortie.getWritePointer (0), sortie.getWritePointer (1), n, frequence.load (std::memory_order_relaxed));
            if (canaux == 1)
            {
                buffer.addFrom (0, de, sortie, 0, 0, n, 0.5f);
                buffer.addFrom (0, de, sortie, 1, 0, n, 0.5f);
            }
            else
                for (int c = 0; c < 2; ++c)
                    buffer.addFrom (c, de, sortie, c, 0, n);
            de += n;
        }
    };
    if (noteInterface.exchange (false))
        moteur.note();
    int fait = 0;
    for (const auto m : midi)
    {
        if (m.numBytes > 3)
            continue; // un SysEx : le copier allouerait
        const auto msg = m.getMessage();
        const bool on = msg.isNoteOn(), coupe = msg.isAllSoundOff();
        if (! on && ! coupe)
            continue;
        const int ici = juce::jlimit (fait, total, m.samplePosition);
        rendre (fait, ici);
        fait = ici;
        if (on)
            moteur.note();
        else
            moteur.couper();
    }
    rendre (fait, total);
    // La note et l'ecoute peuvent sonner ensemble : le plafond du limiteur tient aussi leur somme
    for (int c = 0; c < canaux; ++c)
        juce::FloatVectorOperations::clip (buffer.getWritePointer (c), buffer.getReadPointer (c), -0.966f, 0.966f, total);

    if (const double sr = frequence.load (std::memory_order_relaxed); sr > 0) // charge, lissee sur un tiers de seconde
    {
        const double duree = total / sr, part = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - debut) / duree;
        const float avant = charge.load (std::memory_order_relaxed);
        charge.store (avant + ((float) part - avant) * (float) juce::jmin (1.0, duree / 0.33), std::memory_order_relaxed);
        nbBlocs.fetch_add (1, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    Etat e;
    {
        const juce::ScopedLock sl (verrou);
        e = dernier;
    }
    lireParametres (e);
    juce::ValueTree t ("ETAT");
    t.setProperty ("version_etat", versionEtat, nullptr);
    t.setProperty ("largeur", editorWidth.load(), nullptr);
    t.setProperty ("hauteur", editorHeight.load(), nullptr);
    t.appendChild (versArbre (e), nullptr);
    juce::ValueTree p ("PARAMETRES"); // ceux de l'hote, places de lane vides comprises
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
            p.setProperty (r->paramID, r->getValue(), nullptr);
    t.appendChild (p, nullptr);
    t.appendChild (banque.versArbre (sonsUtiles (e)), nullptr);
    if (auto xml = t.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("ETAT"))
        return; // etat illisible : on garde les reglages courants plutot que de planter
    const auto t = juce::ValueTree::fromXml (*xml);
    Etat e;
    if (! depuisArbre (t.getChildWithName ("TRANSI"), e))
        return;
    banque.depuisArbre (t.getChildWithName ("SONS"));
    editorWidth = juce::jlimit (PluginEditor::largeurMin, 2400, (int) t.getProperty ("largeur", 1280));
    editorHeight = juce::jlimit (640, 1600, (int) t.getProperty ("hauteur", 820));
    const auto p = t.getChildWithName ("PARAMETRES");
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q); r != nullptr && p.hasProperty (r->paramID))
            if (const float y = p[juce::Identifier (r->paramID)]; std::isfinite (y))
                r->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, y));
    if (! p.hasProperty ("rnd_wild"))
        pSauvage->setValueNotifyingHost (0.0f);
    // Un synthe d'avant la 0.4.0 a pu donner une lane de noise en plus, a la fin : l'hote prend ses valeurs, pas l'inverse
    int lues = 0;
    for (const auto& c : t.getChildWithName ("TRANSI"))
        lues += c.hasType ("LANE") ? 1 : 0;
    for (auto& d : doubles)
        if (d->lane >= lues && d->lane < (int) e.lanes.size())
            d->p->setValueNotifyingHost (e.lanes[(size_t) d->lane].v[(size_t) d->id]);
    lireParametres (e);
    convertirSamples (e, banque.durees()); // projets d'avant la 0.3.0
    convertirTon (e, [this] (const juce::String& id) { return banque.cleDe (id); });
    for (auto& d : doubles) // une conversion a pu bouger un reglage : l'hote doit le savoir, meme s'il sauve aussitot
        if (const float y = duModele (e, d->lane, d->id); y >= 0.0f && std::abs (d->p->getValue() - y) > 1.0e-6f)
            d->p->setValueNotifyingHost (y);

    {
        const juce::ScopedLock sl (verrou);
        aAdopter = std::make_unique<Etat> (e);
        dernier = e;
        for (auto& d : doubles)
            d->connu = d->p->getValue();
        const auto hote = directs();
        plan = fairePlan (e, banque, plan.get(), &hote);
        if (frequence.load() > 0)
            moteur.publier (plan);
    }
    if (juce::MessageManager::existsAndIsCurrentThread())
        timerCallback();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
