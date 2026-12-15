#include "PluginProcessor.h"
#include "moteur/KitUsine.h"

#include "FillEtat.h"
#include "Fichiers.h"
#include "PluginEditor.h"
#include "moteur/Generateur.h"
#include "moteur/Rendu.h"

#include <PatafillDonnees.h>

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et convertir l'ancien dans chargerEtat.
constexpr int stateVersion = 1;
constexpr int tailleHistoriqueMax = 50;
} // namespace

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", pf::creerParametres())
{
    {
        const juce::ScopedLock l (verrouModele);
        modele.ajouterUsine();
        publierPhoto();
    }
    // Premier fill : seed 1, reglages par defaut (determinisme : meme ouverture, meme fill).
    pf::Fill f;
    pf::generer (f, paramsGenMessage(), photoPubliee->info, 1u);
    courant = f;
    fillAudio = f;
    pousserHistorique (f);
    photoAudio = photoPubliee;
}

PluginProcessor::~PluginProcessor() = default;

double PluginProcessor::getTailLengthSeconds() const
{
    return params.reverbAllumee() ? 0.5 + 1.5 * params.reverbDuree() : 0.5;
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRateCourant = sampleRate > 0.0 ? sampleRate : 48000.0;
    lecteur.prepare (sampleRateCourant);
    std::fill (std::begin (notesTenues), std::end (notesTenues), false);
    master.prepare (sampleRateCourant, std::max (16, samplesPerBlock));
    master.mesurer (&mesures);
    setLatencySamples (master.latence());
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && layouts.getMainInputChannelSet().isDisabled();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n <= 0 || buffer.getNumChannels() < 2)
        return;

    // Tempo et signature de l'hote, avec repli (120 BPM, 4/4) s'il ne donne rien.
    double b = 120.0;
    int num = 4, den = 4;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            if (const auto x = pos->getBpm(); x && std::isfinite (*x) && *x >= 20.0 && *x <= 999.0)
                b = *x;
            if (const auto ts = pos->getTimeSignature(); ts && ts->numerator >= 1 && ts->numerator <= 16
                                                         && (ts->denominator == 2 || ts->denominator == 4 || ts->denominator == 8 || ts->denominator == 16))
            {
                num = ts->numerator;
                den = ts->denominator;
            }
        }
    bpm.store (b);
    sigNum.store (num);
    sigDen.store (den);

    // Nouvelle photo du pool (essai de prise seulement).
    {
        const juce::SpinLock::ScopedTryLockType l (verrouPhoto);
        if (l.isLocked() && photoPubliee != photoAudio)
        {
            if (photoAncienne != nullptr && lecteur.voixActives() > 0)
                lecteur.couper(); // deux changements pendant que des sons de l'ancienne photo jouent : on coupe
            photoAncienne = photoAudio;
            photoAudio = photoPubliee;
        }
    }
    if (photoAncienne != nullptr && ! lecteur.joue())
        photoAncienne.reset(); // jamais la derniere reference : la liste `retenues` la garde
    if (photoAudio == nullptr)
        return;
    const auto& pool = *photoAudio;

    // Fill envoye par l'interface.
    bool demandeEnAttente = false;
    {
        const juce::SpinLock::ScopedTryLockType l (verrouDemande);
        if (l.isLocked())
        {
            if (demandeNouvelle)
            {
                fillAudio = fillDemande;
                demandeNouvelle = false;
                lecteur.mettreAJour (fillAudio); // edition pendant la lecture : on l'entend tout de suite
            }
        }
        else
            demandeEnAttente = true;
    }
    if (const auto s = seedSuiteDemandee.exchange (0); s != 0)
        seedSuite = s;

    float* g = buffer.getWritePointer (0);
    float* d = buffer.getWritePointer (1);
    const float swing = params.swing();
    lecteur.definirPitchKit (params.pitchKit());
    lecteur.definirMono (params.mono());

    if (! demandeEnAttente && demandeEcoute.exchange (false))
        lecteur.lancer (fillAudio, pool, b, 1.0f, swing, 0);
    if (const int s = demandeSon.exchange (-1); s >= 0)
        lecteur.ecouter (s, pool, 0);

    // Notes : n'importe quelle note lance le fill, a l'echantillon pres (le bloc est coupe a chaque note).
    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOff() || msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            // Gate : le fill s'arrete quand plus aucune note n'est tenue.
            if (msg.isNoteOff())
                notesTenues[msg.getNoteNumber() & 127] = false;
            else
                std::fill (std::begin (notesTenues), std::end (notesTenues), false);
            if (params.gate() && std::none_of (std::begin (notesTenues), std::end (notesTenues), [] (bool x) { return x; }))
            {
                const int t = std::clamp (meta.samplePosition, 0, n - 1);
                if (t > pos)
                {
                    lecteur.process (g + pos, d + pos, t - pos, pool);
                    pos = t;
                }
                lecteur.arreter (0);
            }
            continue;
        }
        if (! msg.isNoteOn())
            continue;
        notesTenues[msg.getNoteNumber() & 127] = true;
        const int t = std::clamp (meta.samplePosition, 0, n - 1);
        if (t > pos)
        {
            lecteur.process (g + pos, d + pos, t - pos, pool);
            pos = t;
        }
        if (params.mode() == 0 && ! params.verrou())
        {
            auto pg = params.generation();
            pg.sigNum = num;
            pg.sigDen = den;
            pf::generer (fillAudio, pg, pool.info, seedSuite);
            seedSuite = pf::seedSuivante (seedSuite);
            seedSuiteEtat.store (seedSuite);
            aPublier = true;
        }
        // La velocite de la note est ignoree : le fill part toujours a pleine force (retours de yoy, 2026-12-09).
        constexpr float gainNote = 1.0f;
        lecteur.lancer (fillAudio, pool, b, gainNote, swing, 0);
    }
    if (pos < n)
        lecteur.process (g + pos, d + pos, n - pos, pool);

    if (aPublier)
    {
        const juce::SpinLock::ScopedTryLockType l (verrouGenere);
        if (l.isLocked())
        {
            fillGenere = fillAudio;
            genereNouveau = true;
            aPublier = false;
        }
    }

    master.process (g, d, n, params.master (ordre.load()));
    tic.store (lecteur.ticCourant());

    // Apercu de l'explorateur du kit d'usine : joue sec, par-dessus la sortie.
    {
        const juce::SpinLock::ScopedTryLockType l (verrouApercu);
        if (l.isLocked() && apercuNouveau)
        {
            apercuAudio = apercuDemande;
            posApercu = 0.0;
            pasApercu = srApercuDemande / std::max (1.0, sampleRateCourant);
            apercuNouveau = false;
        }
    }
    if (apercuAudio != nullptr)
    {
        const auto& a = *apercuAudio;
        const int len = a.getNumSamples();
        const float* ag = a.getReadPointer (0);
        const float* ad = a.getReadPointer (std::min (1, a.getNumChannels() - 1));
        for (int i = 0; i < n; ++i)
        {
            const auto k = static_cast<int> (posApercu);
            if (k + 1 >= len)
            {
                apercuAudio = nullptr;
                break;
            }
            const float t = static_cast<float> (posApercu - k);
            g[i] = std::clamp (g[i] + 0.7f * (ag[k] + t * (ag[k + 1] - ag[k])), -1.0f, 1.0f);
            d[i] = std::clamp (d[i] + 0.7f * (ad[k] + t * (ad[k + 1] - ad[k])), -1.0f, 1.0f);
            posApercu += pasApercu;
        }
    }
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
pf::ParamsGen PluginProcessor::paramsGenMessage() const
{
    auto pg = params.generation();
    pg.sigNum = sigNum.load();
    pg.sigDen = sigDen.load();
    return pg;
}

void PluginProcessor::publierPhoto()
{
    // Appele avec verrouModele pris.
    std::shared_ptr<const pf::DonneesPool> p = modele.photo();
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        photoPubliee = p;
    }
    retenues.push_back (p);
    // Liberation des photos que plus personne ne lit (ni l'audio, ni la publication).
    retenues.erase (std::remove_if (retenues.begin(), retenues.end(),
                                    [] (const std::shared_ptr<const pf::DonneesPool>& x) { return x.use_count() == 1; }),
                    retenues.end());
    ++compteurPool;
}

void PluginProcessor::envoyerAuFilAudio (const pf::Fill& f)
{
    const juce::SpinLock::ScopedLockType l (verrouDemande);
    fillDemande = f;
    demandeNouvelle = true;
}

void PluginProcessor::pousserHistorique (const pf::Fill& f)
{
    if (indexHisto + 1 < static_cast<int> (historique.size()))
        historique.erase (historique.begin() + indexHisto + 1, historique.end());
    historique.push_back (f);
    if (static_cast<int> (historique.size()) > tailleHistoriqueMax)
        historique.erase (historique.begin());
    indexHisto = static_cast<int> (historique.size()) - 1;
}

bool PluginProcessor::recevoirDuFilAudio()
{
    auto f = std::make_unique<pf::Fill>();
    bool nouveau = false;
    {
        const juce::SpinLock::ScopedLockType l (verrouGenere);
        if (genereNouveau)
        {
            *f = fillGenere;
            genereNouveau = false;
            nouveau = true;
        }
    }
    if (nouveau)
    {
        const juce::ScopedLock l (verrouCourant);
        courant = *f;
        pousserHistorique (*f);
    }
    {
        // Menage des photos retenues, meme sans changement du pool.
        const juce::ScopedLock l (verrouModele);
        retenues.erase (std::remove_if (retenues.begin(), retenues.end(),
                                        [] (const std::shared_ptr<const pf::DonneesPool>& x) { return x.use_count() == 1; }),
                        retenues.end());
    }
    return nouveau;
}

void PluginProcessor::definirFill (const pf::Fill& f, bool histo)
{
    {
        const juce::ScopedLock l (verrouCourant);
        courant = f;
        if (histo)
            pousserHistorique (f);
        else if (indexHisto >= 0 && indexHisto < static_cast<int> (historique.size()))
            historique[static_cast<size_t> (indexHisto)] = f;
    }
    envoyerAuFilAudio (f);
}

void PluginProcessor::generer (std::uint32_t seed, bool ecouter)
{
    if (params.verrou())
        return;
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto f = std::make_unique<pf::Fill>();
    pf::generer (*f, paramsGenMessage(), p->info, seed % 1000000u);
    definirFill (*f, true);
    if (ecouter)
        demandeEcoute = true;
}

void PluginProcessor::genererAuHasard (bool ecouter)
{
    generer (static_cast<std::uint32_t> (juce::Random::getSystemRandom().nextInt (1000000)), ecouter);
}

void PluginProcessor::muter()
{
    if (params.verrou())
        return;
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto f = std::make_unique<pf::Fill>();
    const auto graine = ++compteurMutation + static_cast<std::uint32_t> (juce::Random::getSystemRandom().nextInt (100000)) * 64u;
    pf::muter (*f, courant, params.mutation(), paramsGenMessage(), p->info, graine);
    definirFill (*f, true);
    demandeEcoute = true;
}

void PluginProcessor::genererDans (int debut, int fin)
{
    if (params.verrou())
        return;
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto base = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *base = courant;
    }
    auto neuf = std::make_unique<pf::Fill>();
    const auto seed = static_cast<std::uint32_t> (juce::Random::getSystemRandom().nextInt (1000000));
    genererCouvrant (*neuf, p->info, seed, base->tics);
    auto f = std::make_unique<pf::Fill>();
    pf::fusionnerPlage (*f, *base, *neuf, debut, fin);
    definirFill (*f, true);
    demandeEcoute = true;
}

void PluginProcessor::muterDans (int debut, int fin)
{
    if (params.verrou())
        return;
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto base = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *base = courant;
    }
    auto neuf = std::make_unique<pf::Fill>();
    const auto graine = ++compteurMutation + static_cast<std::uint32_t> (juce::Random::getSystemRandom().nextInt (100000)) * 64u;
    pf::muter (*neuf, *base, params.mutation(), paramsGenMessage(), p->info, graine);
    auto f = std::make_unique<pf::Fill>();
    pf::fusionnerPlage (*f, *base, *neuf, debut, fin);
    definirFill (*f, true);
    demandeEcoute = true;
}

void PluginProcessor::genererCouvrant (pf::Fill& neuf, const pf::InfoPool& info, std::uint32_t seed, int ticsBase) const
{
    auto pg = paramsGenMessage();
    pf::generer (neuf, pg, info, seed);
    // Le fill courant est plus long que le reglage : on allonge jusqu'a couvrir toute sa longueur.
    while (neuf.tics < ticsBase && pg.longueur < 4)
    {
        pg.longueur = std::max (pg.longueur + 1, 3);
        pf::generer (neuf, pg, info, seed);
    }
}

void PluginProcessor::regenererEnDirect (int debut, int fin)
{
    if (params.verrou())
        return;
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto ancien = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *ancien = courant;
    }
    auto f = std::make_unique<pf::Fill>();
    if (debut >= 0 && fin > debut)
    {
        // Selection sur le break : seule la plage change, le reste du fill (et ses courbes) ne bouge pas.
        auto neuf = std::make_unique<pf::Fill>();
        genererCouvrant (*neuf, p->info, ancien->seed, ancien->tics);
        pf::fusionnerPlage (*f, *ancien, *neuf, debut, fin);
    }
    else
    {
        pf::generer (*f, paramsGenMessage(), p->info, ancien->seed);
        pf::garderCourbes (*f, *ancien);
    }
    definirFill (*f, false);
}

void PluginProcessor::resetCourbe (int quelle)
{
    auto f = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *f = courant;
    }
    for (int i = 0; i < pf::maxAccents; ++i)
    {
        if (quelle == 0)
            f->accents[i] = 0.8f;
        else if (quelle == 1)
            f->pitchs[i] = 0.0f;
        else if (quelle == 2)
            f->serres[i] = 0.0f;
        else
            f->haass[i] = 0.0f;
    }
    // Les repetitions des ratchets suivent la courbe remise a plat.
    for (int i = 0; i < f->nbCoups; ++i)
        for (int k = 0; k < 4; ++k)
        {
            if (quelle == 0)
                f->coups[i].accentRatchet[k] = -1.0f;
            else if (quelle == 1)
                f->coups[i].pitchRatchet[k] = 0.0f;
            else if (quelle == 2)
                f->coups[i].serreRatchet[k] = 0.0f;
            else if (quelle == 3)
                f->coups[i].haasRatchet[k] = 0.0f;
        }
    definirFill (*f, true);
}

void PluginProcessor::aleaCourbe (int quelle, int debut, int fin)
{
    auto f = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *f = courant;
    }
    auto avant = std::make_unique<pf::Fill> (*f);
    const auto graine = static_cast<std::uint32_t> (juce::Random::getSystemRandom().nextInt (0x7fffffff));
    if (quelle == 0)
        pf::aleaAccents (*f, sigDen.load(), graine);
    else if (quelle == 1)
        pf::aleaPitchs (*f, graine);
    else if (quelle == 2)
        pf::aleaSerres (*f, graine);
    else
        pf::aleaHaas (*f, graine);
    if (fin > debut)
    {
        // Selection : les pas hors de la plage reprennent leur valeur, avec les repetitions de leurs ratchets.
        auto dedans = [debut, fin] (int tic) { return tic >= debut && tic < fin; };
        for (int i = 0; i < f->nbAccents; ++i)
            if (! dedans (i * std::max (1, f->caseTics)))
            {
                f->accents[i] = avant->accents[i];
                f->pitchs[i] = avant->pitchs[i];
                f->serres[i] = avant->serres[i];
                f->haass[i] = avant->haass[i];
            }
        for (int i = 0; i < f->nbCoups; ++i)
            if (! dedans (f->coups[i].tic))
                f->coups[i] = avant->coups[i];
    }
    definirFill (*f, true);
}

bool PluginProcessor::sonTirable (int k) const
{
    if (k < 0 || k >= pool().nb())
        return false;
    const auto& s = pool().son (k);
    return s.genre != pf::Genre::boucle && ! s.exclu && s.poids > 0.0f && (typesGeneration() >> static_cast<int> (s.tag) & 1) != 0;
}

int PluginProcessor::sonAuHasard (int tag) const
{
    const auto& f = courant;
    std::vector<int> cand;
    std::vector<float> poids;
    for (int k = 0; k < pool().nb(); ++k)
    {
        const auto& s = pool().son (k);
        if (! sonTirable (k) || static_cast<int> (s.tag) != tag)
            continue;
        bool dans = false;
        for (int i = 0; i < f.nbCoups && ! dans; ++i)
            dans = f.coups[i].son == k;
        if (! dans)
        {
            cand.push_back (k);
            poids.push_back (std::max (0.02f, s.poids));
        }
    }
    if (cand.empty())
        return -1;
    float total = 0.0f;
    for (auto w : poids)
        total += w;
    float r = juce::Random::getSystemRandom().nextFloat() * total;
    for (size_t i = 0; i < cand.size(); ++i)
    {
        r -= poids[i];
        if (r <= 0.0f)
            return cand[i];
    }
    return cand.back();
}

juce::String PluginProcessor::ajouterSonAuFill (int son)
{
    if (params.verrou())
        return juce::String::fromUTF8 ("Lock : le fill est figé.");
    if (son < 0 || son >= pool().nb())
        return juce::String::fromUTF8 ("Aucun son de ce type hors du fill.");
    auto f = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *f = courant;
    }
    bool vu[pf::maxSons] {};
    int n = 0;
    for (int i = 0; i < f->nbCoups; ++i)
        if (! vu[f->coups[i].son])
        {
            vu[f->coups[i].son] = true;
            ++n;
        }
    if (n >= params.generation().sonsMax)
        return juce::String::fromUTF8 ("Le fill a déjà son nombre maximal de sons (Sons max).");
    const int tic = pf::pasLibre (*f, 0);
    if (tic < 0 || f->nbCoups >= pf::maxCoups)
        return juce::String::fromUTF8 ("Plus de pas libre dans le fill.");
    pf::Coup cp;
    cp.tic = static_cast<std::int16_t> (tic);
    cp.duree = static_cast<std::int16_t> (std::max (1, f->caseTics));
    cp.son = static_cast<std::uint8_t> (son);
    cp.velocite = 0.8f;
    pf::tirerReglages (cp, pool().son (son).reglages, f->seed * 31u + static_cast<std::uint32_t> (tic * 131 + son));
    f->coups[f->nbCoups++] = cp;
    pf::trierCoups (*f);
    definirFill (*f, true);
    ecouterSon (son);
    return {};
}

void PluginProcessor::effetsAuHasard()
{
    const auto graine = static_cast<std::uint32_t> (juce::Random::getSystemRandom().nextInt (0x7fffffff));
    for (const auto& t : pf::tirerEffets (params.chaos(), graine))
        if (auto* prm = apvts.getParameter (t.id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (t.valeur));
            prm->endChangeGesture();
        }
}

void PluginProcessor::effetsAuDepart()
{
    for (const auto* id : pf::idsEffets())
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->getDefaultValue());
            prm->endChangeGesture();
        }
    ordre.store (pf::ordreDefaut);
}

void PluginProcessor::remplacerSon (int ancien, int nouveau)
{
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto f = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *f = courant;
    }
    pf::remplacerSon (*f, ancien, nouveau, p->info);
    definirFill (*f, true);
}

void PluginProcessor::ecouterFill() { demandeEcoute = true; }
void PluginProcessor::ecouterSon (int index) { demandeSon = index; }

bool PluginProcessor::allerA (int index)
{
    if (index < 0 || index >= static_cast<int> (historique.size()) || index == indexHisto)
        return false;
    indexHisto = index;
    {
        const juce::ScopedLock l (verrouCourant);
        courant = historique[static_cast<size_t> (index)];
    }
    envoyerAuFilAudio (courant);
    return true;
}

bool PluginProcessor::annuler() { return allerA (indexHisto - 1); }
bool PluginProcessor::refaire() { return allerA (indexHisto + 1); }

//==============================================================================
void PluginProcessor::appliquerRemap (const pf::Pool::Remap& r)
{
    bool identite = true;
    for (size_t i = 0; i < r.size(); ++i)
        identite = identite && r[i] == static_cast<int> (i);
    if (identite)
        return;
    auto corrige = [&r] (pf::Fill& f) {
        int k = 0;
        for (int i = 0; i < f.nbCoups; ++i)
        {
            const int s = f.coups[i].son;
            const int nouveau = s < static_cast<int> (r.size()) ? r[static_cast<size_t> (s)] : -1;
            if (nouveau < 0)
                continue;
            f.coups[k] = f.coups[i];
            f.coups[k].son = static_cast<std::uint8_t> (nouveau);
            ++k;
        }
        f.nbCoups = k;
    };
    {
        const juce::ScopedLock l (verrouCourant);
        corrige (courant);
        for (auto& h : historique)
            corrige (h);
    }
    envoyerAuFilAudio (courant);
}

juce::String PluginProcessor::ajouterFichiers (const juce::StringArray& fichiers)
{
    juce::StringArray erreurs;
    for (const auto& chemin : fichiers)
    {
        pf::Pool::Remap r;
        juce::String e;
        {
            const juce::ScopedLock l (verrouModele);
            e = modele.ajouterFichier (juce::File (chemin), r);
            publierPhoto();
        }
        appliquerRemap (r);
        if (e.isNotEmpty())
            erreurs.add (e);
    }
    dernierMessage = erreurs.joinIntoString (" ; ");
    return dernierMessage;
}

void PluginProcessor::supprimerSon (int index)
{
    pf::Pool::Remap r;
    {
        const juce::ScopedLock l (verrouModele);
        modele.supprimer (index, r);
        publierPhoto();
    }
    appliquerRemap (r);
}

void PluginProcessor::viderPool()
{
    pf::Pool::Remap r;
    {
        const juce::ScopedLock l (verrouModele);
        modele.vider (r);
        publierPhoto();
    }
    appliquerRemap (r);
}

void PluginProcessor::ajouterKitUsine()
{
    {
        const juce::ScopedLock l (verrouModele);
        modele.ajouterUsine();
        publierPhoto();
    }
}

bool PluginProcessor::ajouterSonUsine (int index)
{
    const juce::ScopedLock l (verrouModele);
    const bool ok = modele.ajouterUsine (index);
    if (ok)
        publierPhoto();
    return ok;
}

bool PluginProcessor::aSonUsine (int index) const
{
    const juce::ScopedLock l (verrouModele);
    return modele.aUsine (index);
}

std::vector<int> PluginProcessor::coupesPour (int index, float sensibilite) const
{
    const juce::ScopedLock l (verrouModele);
    return modele.coupesPour (index, sensibilite);
}

std::uint8_t PluginProcessor::typesGeneration() const
{
    const juce::ScopedLock l (verrouModele);
    return modele.typesGen;
}

void PluginProcessor::typesGeneration (std::uint8_t masque)
{
    const juce::ScopedLock l (verrouModele);
    modele.typesGen = masque & pf::tousLesTypes;
    publierPhoto();
}

void PluginProcessor::ecouterUsine (int index)
{
    if (index < 0 || index >= pf::nbSonsUsine)
        return;
    if (cacheApercu.empty())
    {
        cacheApercu.resize (static_cast<size_t> (pf::nbSonsUsine));
        srCacheApercu.assign (static_cast<size_t> (pf::nbSonsUsine), 48000.0);
    }
    auto& b = cacheApercu[static_cast<size_t> (index)];
    if (b == nullptr)
    {
        auto lu = std::make_unique<juce::AudioBuffer<float>>();
        if (! pf::lireUsine (index, *lu, srCacheApercu[static_cast<size_t> (index)]) || lu->getNumSamples() < 2)
            return;
        b = std::move (lu);
    }
    const juce::SpinLock::ScopedLockType l (verrouApercu);
    apercuDemande = b.get();
    srApercuDemande = srCacheApercu[static_cast<size_t> (index)];
    apercuNouveau = true;
}

void PluginProcessor::changerGenre (int index, pf::Genre g)
{
    pf::Pool::Remap r;
    {
        const juce::ScopedLock l (verrouModele);
        modele.changerGenre (index, g, r);
        publierPhoto();
    }
    appliquerRemap (r);
}

void PluginProcessor::redecouper (int index, float sensibilite)
{
    pf::Pool::Remap r;
    {
        const juce::ScopedLock l (verrouModele);
        modele.redecouper (index, sensibilite, r);
        publierPhoto();
    }
    appliquerRemap (r);
}

void PluginProcessor::appliquerCoupes (int index, const std::vector<int>& coupes)
{
    pf::Pool::Remap r;
    {
        const juce::ScopedLock l (verrouModele);
        modele.appliquerCoupes (index, coupes, r);
        publierPhoto();
    }
    appliquerRemap (r);
}

void PluginProcessor::fondusPourTous (float entreeMs, float sortieMs)
{
    const juce::ScopedLock l (verrouModele);
    modele.fadeTousDebut = std::clamp (entreeMs, 0.0f, 50.0f);
    modele.fadeTousFin = std::clamp (sortieMs, 0.0f, 200.0f);
    for (int i = 0; i < modele.nb(); ++i)
    {
        auto& s = modele.son (i);
        s.fonduDebut = modele.fadeTousDebut;
        s.fonduFin = modele.fadeTousFin;
    }
    publierPhoto();
}

void PluginProcessor::modifierSon (int index, const std::function<void (pf::Son&)>& f, bool retirer)
{
    pf::ReglagesSon reglages;
    {
        const juce::ScopedLock l (verrouModele);
        if (index < 0 || index >= modele.nb())
            return;
        f (modele.son (index));
        reglages = modele.son (index).reglages;
        publierPhoto();
    }
    if (retirer)
    {
        // Le fill courant prend tout de suite les nouveaux reglages, avec le meme hasard (deterministe).
        auto copie = std::make_unique<pf::Fill>();
        {
            const juce::ScopedLock l (verrouCourant);
            *copie = courant;
        }
        pf::retirerSon (*copie, index, reglages);
        definirFill (*copie, false);
    }
}

//==============================================================================
juce::ValueTree PluginProcessor::etatComplet (bool avecAudio)
{
    juce::ValueTree racine ("PATAFILL");
    racine.setProperty ("version_etat", stateVersion, nullptr);
    racine.setProperty ("largeur", editorWidth.load(), nullptr);
    racine.setProperty ("hauteur", editorHeight.load(), nullptr);
    racine.setProperty ("animations", animations.load(), nullptr);
    racine.setProperty ("seed_suite", static_cast<juce::int64> (seedSuiteEtat.load()), nullptr);
    racine.setProperty ("ordre_effets", static_cast<juce::int64> (ordre.load()), nullptr);
    racine.appendChild (apvts.copyState(), nullptr);
    {
        const juce::ScopedLock l (verrouModele);
        racine.setProperty ("nom_preset", nomPreset, nullptr);
        racine.appendChild (modele.enregistrer (avecAudio), nullptr);
    }
    {
        const juce::ScopedLock l (verrouCourant);
        racine.appendChild (pf::fillEnArbre (courant), nullptr);
    }
    return racine;
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto racine = etatComplet (true);
    racine.setProperty ("fichier_preset", fichierPreset.getFullPathName(), nullptr);
    if (auto xml = racine.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("PATAFILL"))
        return; // etat illisible : on garde les reglages courants plutot que de planter
    chargerEtat (juce::ValueTree::fromXml (*xml), false);
}

void PluginProcessor::chargerEtat (const juce::ValueTree& racine, bool depuisPreset)
{
    // version_etat 1 : format actuel. Les formats suivants se convertissent ici.
    if (! depuisPreset)
    {
        editorWidth = juce::jlimit (560, 2800, static_cast<int> (racine.getProperty ("largeur", 1120)));
        editorHeight = juce::jlimit (360, 1800, static_cast<int> (racine.getProperty ("hauteur", 704)));
        animations = static_cast<bool> (racine.getProperty ("animations", true));
        const auto s = static_cast<juce::int64> (racine.getProperty ("seed_suite", 1));
        seedSuiteEtat = static_cast<std::uint32_t> (s);
        seedSuiteDemandee = std::max<std::uint32_t> (1u, static_cast<std::uint32_t> (s));
        const juce::ScopedLock l (verrouModele);
        nomPreset = racine.getProperty ("nom_preset", "").toString();
        const auto chemin = racine.getProperty ("fichier_preset", "").toString();
        fichierPreset = juce::File::isAbsolutePath (chemin) ? juce::File (chemin) : juce::File();
    }

    {
        // Ancien etat a 8 modules : la hauteur est ajoutee en tete (pf::ordreDepuisEtat).
        ordre.store (pf::ordreDepuisEtat (static_cast<juce::int64> (racine.getProperty ("ordre_effets", static_cast<juce::int64> (pf::ordreDefaut)))));
    }
    const auto etatParams = racine.getChildWithName (apvts.state.getType());
    if (etatParams.isValid())
        apvts.replaceState (etatParams);

    const auto arbrePool = racine.getChildWithName ("POOL");
    const bool avecAudio = arbrePool.isValid() && static_cast<bool> (arbrePool.getProperty ("avec_audio", true));
    pf::Pool::Remap r;
    {
        const juce::ScopedLock l (verrouModele);
        if (avecAudio)
            modele.charger (arbrePool, r);
        else if (arbrePool.isValid())
            modele.appliquerReglagesParNom (arbrePool);
        publierPhoto();
    }

    pf::Fill f;
    const auto arbreFill = racine.getChildWithName ("FILL");
    if (avecAudio && pf::fillDepuis (arbreFill, f, modele.nb()))
    {
        const juce::ScopedLock l (verrouCourant);
        courant = f;
        historique.clear();
        indexHisto = -1;
        pousserHistorique (f);
        envoyerAuFilAudio (f);
    }
    else if (avecAudio)
        appliquerRemap (r);
}

bool PluginProcessor::sauverPreset (const juce::File& fichier, bool avecPool)
{
    auto racine = etatComplet (avecPool);
    racine.setProperty ("preset", true, nullptr);
    if (auto xml = racine.createXml())
        if (xml->writeTo (fichier))
        {
            nomPreset = fichier.getFileNameWithoutExtension();
            fichierPreset = fichier;
            return true;
        }
    return false;
}

bool PluginProcessor::chargerPreset (const juce::File& fichier)
{
    const auto xml = juce::XmlDocument::parse (fichier);
    if (xml == nullptr || ! xml->hasTagName ("PATAFILL"))
        return false;
    chargerEtat (juce::ValueTree::fromXml (*xml), true);
    nomPreset = fichier.getFileNameWithoutExtension();
    fichierPreset = fichier;
    return true;
}

juce::File PluginProcessor::dossierPresets()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Droz").getChildFile ("Patafill").getChildFile ("Presets");
}

juce::Array<juce::File> PluginProcessor::presetsUtilisateur()
{
    const auto racine = dossierPresets();
    auto l = racine.findChildFiles (juce::File::findFiles, true, "*.patafill");
    std::sort (l.begin(), l.end(), [&racine] (const juce::File& a, const juce::File& b) {
        // Les presets a la racine d'abord, puis dossier par dossier.
        const auto ra = a.getRelativePathFrom (racine), rb = b.getRelativePathFrom (racine);
        const bool da = a.getParentDirectory() != racine, db = b.getParentDirectory() != racine;
        if (da != db)
            return ! da;
        return ra.compareNatural (rb) < 0;
    });
    return l;
}

namespace
{
struct RessourcePreset
{
    juce::String nom;       // nom du fichier, sans extension
    juce::String categorie; // dossier dans presets/ (vide : a la racine)
    const char* ressource = nullptr;
};

/** Ressources compilees qui sont des presets d'usine, triees par categorie puis par nom de fichier.
    La categorie vient de l'index ecrit a la compilation (une ligne « dossier/fichier.patafill » par preset). */
std::vector<RessourcePreset> ressourcesPresets()
{
    juce::StringPairArray categories;
    {
        int taille = 0;
        if (const char* d = PatafillDonnees::getNamedResource ("index_presets_txt", taille); d != nullptr && taille > 0)
            for (auto ligne : juce::StringArray::fromLines (juce::String::fromUTF8 (d, taille)))
                if (ligne.trim().isNotEmpty())
                {
                    ligne = ligne.trim().replaceCharacter ('\\', '/');
                    categories.set (ligne.fromLastOccurrenceOf ("/", false, false), ligne.upToLastOccurrenceOf ("/", false, false));
                }
    }
    std::vector<RessourcePreset> v;
    for (int i = 0; i < PatafillDonnees::namedResourceListSize; ++i)
    {
        const juce::String f = PatafillDonnees::getNamedResourceOriginalFilename (PatafillDonnees::namedResourceList[i]);
        if (f.endsWithIgnoreCase (".patafill"))
            v.push_back ({ f.upToLastOccurrenceOf (".", false, false), categories[f], PatafillDonnees::namedResourceList[i] });
    }
    std::sort (v.begin(), v.end(), [] (const auto& a, const auto& b) {
        if (a.categorie != b.categorie)
            return a.categorie.compareNatural (b.categorie) < 0;
        return a.nom.compareNatural (b.nom) < 0;
    });
    return v;
}

juce::String nomLisible (const juce::String& fichier)
{
    // "01-Tom roll" -> "Tom roll" : le numero sert seulement a l'ordre.
    auto n = fichier.trimCharactersAtStart ("0123456789").trimCharactersAtStart ("-_ ");
    return n.isEmpty() ? fichier : n;
}
} // namespace

juce::StringArray PluginProcessor::presetsUsine()
{
    juce::StringArray noms { "Init" };
    for (const auto& r : ressourcesPresets())
        noms.add (nomLisible (r.nom));
    return noms;
}

juce::String PluginProcessor::categorieUsine (int index)
{
    const auto res = ressourcesPresets();
    return index >= 1 && index - 1 < static_cast<int> (res.size()) ? res[static_cast<size_t> (index - 1)].categorie : juce::String();
}

bool PluginProcessor::chargerPresetUsine (int index)
{
    if (index <= 0)
    {
        // Init : tous les reglages au depart, kit d'usine, premier fill (seed 1).
        for (auto* prm : getParameters())
            prm->setValueNotifyingHost (prm->getDefaultValue());
        ordre.store (pf::ordreDefaut);
        pf::Pool::Remap r;
        {
            const juce::ScopedLock l (verrouModele);
            modele.vider (r);
            modele.ajouterUsine();
            modele.fadeTousDebut = modele.fadeTousFin = 0.0f;
            modele.typesGen = pf::tousLesTypes;
            publierPhoto();
        }
        auto f = std::make_unique<pf::Fill>();
        pf::generer (*f, paramsGenMessage(), photoPubliee->info, 1u);
        definirFill (*f, true);
        nomPreset = "Init";
        fichierPreset = juce::File();
        return true;
    }
    const auto res = ressourcesPresets();
    if (index - 1 >= static_cast<int> (res.size()))
        return false;
    int taille = 0;
    const char* data = PatafillDonnees::getNamedResource (res[static_cast<size_t> (index - 1)].ressource, taille);
    if (data == nullptr || taille <= 0)
        return false;
    const auto xml = juce::XmlDocument::parse (juce::String::fromUTF8 (data, taille));
    if (xml == nullptr || ! xml->hasTagName ("PATAFILL"))
        return false;
    chargerEtat (juce::ValueTree::fromXml (*xml), true);
    nomPreset = nomLisible (res[static_cast<size_t> (index - 1)].nom);
    fichierPreset = juce::File();
    return true;
}

//==============================================================================
juce::AudioBuffer<float> PluginProcessor::rendreFillCourant (bool queue, double& srOut)
{
    std::shared_ptr<const pf::DonneesPool> p;
    {
        const juce::SpinLock::ScopedLockType l (verrouPhoto);
        p = photoPubliee;
    }
    auto f = std::make_unique<pf::Fill>();
    {
        const juce::ScopedLock l (verrouCourant);
        *f = courant;
    }
    pf::OptionsRendu o;
    o.sr = sampleRateCourant;
    o.bpm = bpm.load();
    o.swing = params.swing();
    o.queue = queue;
    o.pitchKit = params.pitchKit();
    o.mono = params.mono();
    srOut = o.sr;
    return pf::rendreFill (*f, *p, params.master (ordre.load()), o);
}

juce::File PluginProcessor::rendreFichier (bool queue)
{
    double sr = 48000.0;
    const auto audio = rendreFillCourant (queue, sr);
    static const char* longueurs[] = { "1temps", "2temps", "1mesure", "2mesures", "4mesures" };
    const int l = std::clamp (params.generation().longueur, 0, 4);
    pf::Fill f;
    {
        const juce::ScopedLock v (verrouCourant);
        f = courant;
    }
    juce::String nom = "Patafill_" + juce::String (longueurs[l]) + "_" + juce::String (juce::roundToInt (bpm.load())) + "bpm_seed"
                       + juce::String (static_cast<int> (f.seed));
    if (f.mutation != 0)
        nom << "-m" << juce::String (static_cast<int> (f.mutation % 10000u));
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Patafill");
    dossier.createDirectory();
    auto fichier = dossier.getChildFile (nom + ".wav");
    fichier.deleteFile();
    juce::WavAudioFormat wav;
    if (! pf::ecrireAudio (wav, fichier.createOutputStream(), audio, sr, 24))
        return {};
    return fichier;
}

juce::File PluginProcessor::exporterSon (int index)
{
    juce::AudioBuffer<float> a;
    double sr = 48000.0;
    juce::String nom;
    {
        const juce::ScopedLock l (verrouModele);
        if (index < 0 || index >= modele.nb())
            return {};
        const auto& s = modele.son (index);
        const auto* src = modele.source (s.source);
        if (src == nullptr || src->audio == nullptr)
            return {};
        const int d = std::clamp (s.debut, 0, src->audio->getNumSamples());
        const int f = std::clamp (s.fin, d, src->audio->getNumSamples());
        if (f - d < 2)
            return {};
        a.setSize (src->audio->getNumChannels(), f - d);
        for (int c = 0; c < a.getNumChannels(); ++c)
            a.copyFrom (c, 0, *src->audio, c, d, f - d);
        sr = src->sr;
        nom = s.nom;
        // Les fondus du son, comme a la lecture.
        const int fd = std::min (a.getNumSamples() / 2, static_cast<int> (s.fonduDebut * 0.001 * sr));
        const int ff = std::min (a.getNumSamples() / 2, static_cast<int> (s.fonduFin * 0.001 * sr));
        if (fd > 0)
            a.applyGainRamp (0, fd, 0.0f, 1.0f);
        if (ff > 0)
            a.applyGainRamp (a.getNumSamples() - ff, ff, 1.0f, 0.0f);
    }
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Patafill");
    dossier.createDirectory();
    auto fichier = dossier.getChildFile ("Patafill_" + juce::File::createLegalFileName (nom).replaceCharacter (' ', '_') + ".wav");
    fichier.deleteFile();
    juce::WavAudioFormat wav;
    if (! pf::ecrireAudio (wav, fichier.createOutputStream(), a, sr, 24))
        return {};
    return fichier;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
