#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <droz/gestes.h>

namespace
{
constexpr int stateVersion = 1;
using namespace riff;

uint32_t melanger (uint32_t a, uint32_t b) noexcept
{
    uint32_t x = a * 2654435761u ^ (b + 0x9E3779B9u);
    x ^= x >> 15;
    x *= 0x85EBCA6Bu;
    return x ^ (x >> 13);
}

//======================================================================================================================
// Un motif en texte : « famille;longueur:pas,hauteurs,duree,accent,glisse,noyau,genre ...|longueur:... »
juce::String ecrire (const Riff& r)
{
    juce::String t ((int) r.fam);
    for (int i = 0; i < r.nb; ++i)
    {
        const auto& w = r.v[(size_t) i];
        t << (i == 0 ? ";" : "|") << w.len << ":";
        for (int k = 0; k < w.notes.n; ++k)
        {
            const auto& n = w.notes[k];
            t << (k > 0 ? " " : "") << (int) n.p << ",";
            for (int q = 0; q < n.nbm; ++q)
                t << (q > 0 ? "+" : "") << (int) n.m[(size_t) q];
            for (int x : { (int) n.l, (int) n.a, (int) n.g, (int) n.n, (int) n.k })
                t << "," << x;
        }
    }
    return t;
}

bool lire (const juce::String& t, Riff& sortie)
{
    if (! t.containsChar (';'))
        return false;
    Riff r;
    r.fam = (Famille) juce::jlimit (0, (int) Famille::nb - 1, t.getIntValue());
    const auto voies = juce::StringArray::fromTokens (t.fromFirstOccurrenceOf (";", false, false), "|", "");
    r.nb = juce::jlimit (1, 2, voies.size());
    for (int i = 0; i < juce::jmin (2, voies.size()); ++i)
    {
        auto& w = r.v[(size_t) i];
        w.len = juce::jlimit (2, maxPas, voies[i].getIntValue());
        for (const auto& mot : juce::StringArray::fromTokens (voies[i].fromFirstOccurrenceOf (":", false, false), " ", ""))
        {
            const auto c = juce::StringArray::fromTokens (mot, ",", "");
            if (c.size() < 7)
                continue;
            Note n;
            const int p = c[0].getIntValue();
            if (p < 0 || p >= w.len || w.indice (p) >= 0)
                continue;
            n.p = (uint8_t) p;
            n.nbm = 0;
            for (const auto& m : juce::StringArray::fromTokens (c[1], "+", ""))
                if (n.nbm < maxVoix)
                    n.m[n.nbm++] = (int8_t) juce::jlimit (0, 127, m.getIntValue());
            if (n.nbm == 0)
                continue;
            n.l = (uint8_t) juce::jlimit (1, maxPas, c[2].getIntValue());
            n.a = c[3].getIntValue() != 0;
            n.g = c[4].getIntValue() != 0;
            n.n = c[5].getIntValue() != 0;
            n.k = (Genre) juce::jlimit (0, 3, c[6].getIntValue());
            w.notes.push (n);
        }
        w.ranger();
    }
    sortie = r;
    return true;
}
} // namespace

//======================================================================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", riff::disposition())
{
    for (int i = 0; i < riff::nbPar; ++i)
    {
        const auto& id = riff::table()[(size_t) i].id;
        bruts[(size_t) i] = apvts.getRawParameterValue (id);
        params.push_back (apvts.getParameter (id));
    }
    for (auto& g : gestes)
        g = -1;
    auto& p = *partage;
    p.riff = p.depart = algos::creer (Famille::imbrique, p.graine, consigne());
    p.trajet.push ({ { Fait::depart, 0, 0 }, p.riff });
    joue = p.riff;
    versionJouee = p.version;

    instance = (uint64_t) juce::Random::getSystemRandom().nextInt64() & 0xffffffffffffull;
    if (instance == 0)
        instance = 1;
    curseur = boson.teteActuelle();
    mappeur.telecommander (instance, [this] (int note) { commande (note); });
    startTimerHz (30);
}

PluginProcessor::~PluginProcessor()
{
    *vie = false;
    stopTimer();
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 48000;
    lireValeurs();
    for (size_t i = 0; i < 2; ++i)
    {
        voix[i].regler (versSon (v, (int) i));
        voix[i].preparer (sr, (uint32_t) i + 1);
        prec[i] = {};
    }
    effets.preparer (sr, tranche);
    volume.reset (sr, 20);
    volume.snap (droz::dbToGain (v[(size_t) gVolume], -47.9f));
    attendu = -1.0e9;
    jouait = false;
    origine = 0;
    oublierDrop();
    dropArme = false;
    phaseDrop = 0;
    premiere = true;
    evolutionDue = false;
    arriveeDue = 0;
    tenues = {};
    transpoClavier = 0;
    compteurPresence = 0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && l.getMainInputChannelSet().isDisabled();
}

void PluginProcessor::updateTrackProperties (const TrackProperties& p)
{
    juce::MessageManager::callAsync ([w = vie, this, n = p.name.value_or (juce::String())] { if (w->load()) mappeur.nommer (n); });
}

//======================================================================================================================
// Fil audio

void PluginProcessor::lireValeurs() noexcept
{
    const bool f = force.load (std::memory_order_acquire);
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = f && table()[i].memoire ? forcees[i] : bruts[i]->load();
}

int PluginProcessor::transposer (int m, int tonique, int mode) noexcept
{
    static constexpr int modes[8][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 },
                                         { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 }, { 0, 1, 3, 5, 6, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 } };
    // Le motif est ecrit en la mineur : chaque degre prend sa place dans le mode, une note de passage reste juste au-dessus du sien.
    const int rel = ((m - 45) % 12 + 12) % 12;
    int d = 6;
    while (modes[1][d] > rel)
        --d;
    const int ecart = rel - modes[1][d];
    const int* cible = modes[juce::jlimit (0, 7, mode)];
    const int suivant = d < 6 ? cible[d + 1] : 12;
    const int la = ecart == 0 ? cible[d] : juce::jmin (cible[d] + ecart, juce::jmax (cible[d], suivant - 1));
    return m - rel + la + ((tonique - 9 + 18) % 12) - 6;
}

int PluginProcessor::hauteurEntendue (int m, int seq) const noexcept
{
    return transposer (m, toniqueVue.load(), modeVu.load()) + decalageVu.load() + 12 * juce::roundToInt (valeur (parSon (seq, sOctave)));
}

void PluginProcessor::suivreCosmogony (double ppq) noexcept
{
    const auto ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    vivant = v[(size_t) gSuivre] > 0.5f && boson.meneurVivant (ms);
    if (vivant)
        boson.lire (etat);
    relie = vivant;
    droz::boson::Evenement e;
    while (boson.recevoir (curseur, e))
        if (vivant && e.type == droz::boson::TypeEvenement::commande)
        {
            const int c = (int) e.extra;
            if (c < 0 || c >= nbMemoires)
                continue;
            if (e.note == (uint8_t) droz::boson::Commande::snapshotTombe)
                demandeMemoire = c | 0x100; // tombe maintenant, sans attendre la mesure
            else if (e.note == (uint8_t) droz::boson::Commande::snapshotGarde)
                demandeGarde = c;
        }

    toniqueVue = vivant ? juce::jlimit (0, 11, (int) etat.tonique) : juce::roundToInt (v[(size_t) gTonalite]);
    modeVu = vivant ? (int) etat.mode : juce::roundToInt (v[(size_t) gMode]);
    decalageVu = juce::roundToInt (v[(size_t) gTransposition]) + (vivant ? (int) etat.transposition : 0) + transpoClavier;

    // Le drop de Cosmogony passe avant le notre
    using Ph = droz::boson::PhaseDrop;
    if (vivant && (etat.drop == Ph::montee || etat.drop == Ph::respiration) && etat.mesureImpact > ppq)
    {
        const auto fin = (long long) std::llround (etat.mesureImpact * 4);
        if (dropFin != fin || dropLocal)
        {
            dropFin = fin;
            dropDebut = fin - 16 * juce::jlimit (1, 32, (int) etat.monteeMesures);
            dropLocal = dropArme = false;
        }
        respiration = etat.drop == Ph::respiration;
    }
    else if (dropDebut != aucunDrop && ! dropLocal && (! vivant || etat.drop == Ph::aucun) && (double) dropFin > ppq * 4 + 0.5)
        oublierDrop(); // annule la-bas
}

/** Une fois par bloc : le changement de role du clavier. */
void PluginProcessor::suivreClavier() noexcept
{
    const int mode = juce::roundToInt (v[(size_t) gClavier]);
    if (mode == dernierClavier)
        return;
    voix[0].relacher();
    voix[1].relacher();
    tenues = {};
    transpoClavier = 0;
    dernierClavier = mode;
}

/** Un message, a son echantillon. */
void PluginProcessor::lireMidi (const juce::MidiMessageMetadata& meta) noexcept
{
    if (meta.numBytes < 1 || meta.numBytes > 3) // jamais un SysEx : le lire alloue
        return;
    const auto m = meta.getMessage();
    if (m.getChannel() == droz::gestes::canalParDefaut)
    {
        if (m.isNoteOn())
            gestes[ecritGeste.fetch_add (1) % gestes.size()] = m.getNoteNumber();
        return;
    }
    if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        tenues = {};
        voix[0].relacher();
        voix[1].relacher();
        return;
    }
    if (! m.isNoteOnOrOff())
        return;
    const int n = m.getNoteNumber();
    if (dernierClavier == 2)
    {
        if (m.isNoteOn())
        {
            decalageVu = decalageVu.load() - transpoClavier + juce::jlimit (-24, 24, n - 60);
            transpoClavier = juce::jlimit (-24, 24, n - 60);
        }
        return;
    }
    auto& w = voix[(size_t) dernierClavier];
    if (m.isNoteOn())
    {
        const bool lie = std::find (tenues.begin(), tenues.end(), true) != tenues.end();
        tenues[(size_t) n] = true;
        w.jouer (&n, 1, m.getVelocity() > 100, true, 60.0f, lie);
    }
    else
    {
        tenues[(size_t) n] = false;
        if (std::find (tenues.begin(), tenues.end(), true) == tenues.end())
            w.relacher();
    }
}

/** Pose une memoire : le motif, puis ses reglages, forces jusqu'a ce que l'interface les ait ecrits. Verrou deja pris. */
void PluginProcessor::rappeler (int i) noexcept
{
    auto& p = *partage;
    const auto& m = p.memoires[(size_t) i];
    if (! m.pleine)
        return;
    avant = false;
    evolutionDue = false;
    arriveeDue = 0;
    p.riff = p.depart = m.riff;
    p.trajet.n = 0;
    p.trajet.push ({ { Fait::memoire, (uint8_t) (i + 1), 0 }, p.riff });
    p.ici = 0;
    versionJouee = ++p.version;
    joue = p.riff;
    forcees = m.valeurs;
    force.store (true, std::memory_order_release);
    active = i;
    tombee = i;
    lireValeurs();
}

/** Ce qu'on entend est ce qu'on garde : modifier la version d'avant repart d'elle. */
void PluginProcessor::quitterAvant (Partage& p) noexcept
{
    if (avant.exchange (false))
        p.ici = juce::jmax (0, p.ici - 1);
}

void PluginProcessor::ajouterEtape (Partage& p, const Compte& c) noexcept
{
    quitterAvant (p);
    if (p.trajet.n > 0)
        p.trajet.n = juce::jlimit (1, p.trajet.n, p.ici + 1); // depuis une etape passee, on repart de la
    if (p.trajet.n == maxTrajet)
        p.trajet.retirer (1); // le depart reste
    p.trajet.push ({ c, p.riff });
    p.ici = p.trajet.n - 1;
    ++p.version;
}

void PluginProcessor::oublierDrop() noexcept
{
    dropDebut = dropFin = aucunDrop;
    dropLocal = respiration = false;
}

void PluginProcessor::arrivee() noexcept
{
    origine = dropFin;
    oublierDrop();
    premiere = true;
    evolutionDue = false;
    arriveeDue = juce::roundToInt (v[(size_t) gAuDrop]);
}

/** Ce qui change le motif attend le verrou : pris, on reessaie au pas suivant. */
void PluginProcessor::changerMotif (long long k) noexcept
{
    if (arriveeDue == 0 && ! evolutionDue)
        return;
    const juce::SpinLock::ScopedTryLockType l (verrou);
    if (! l.isLocked())
        return;
    auto& p = *partage;
    const auto g = melanger (p.graine, (uint32_t) k);
    if (arriveeDue != 0)
    {
        quitterAvant (p);
        if (arriveeDue == 1)
            ajouterEtape (p, algos::developper (p.riff, g));
        else
        {
            p.riff = p.depart;
            algos::propre (p.riff);
            ajouterEtape (p, { Fait::retour, 0, 0 });
        }
        arriveeDue = 0;
    }
    else
    {
        evolutionDue = false;
        if (avant.load()) // on compare : le riff attend
            return;
        const auto c = algos::etape (p.riff, g, v[(size_t) parSon (1, sOn)] < 0.5f);
        ajouterEtape (p, c);
    }
    joue = p.riff;
    versionJouee = p.version;
}

void PluginProcessor::jouerPas (long long k, double secondesParPas) noexcept
{
    const bool mesure = k % 16 == 0;
    if (const int d = demandeMemoire.load(); d >= 0 && (mesure || (d & 0x100) != 0))
    {
        const juce::SpinLock::ScopedTryLockType l (verrou);
        if (l.isLocked()) // sinon au pas suivant
        {
            int prevu = d;
            demandeMemoire.compare_exchange_strong (prevu, -1);
            rappeler (d & 0xff);
            for (int i = 0; i < 2; ++i)
                voix[(size_t) i].regler (versSon (v, i));
        }
        else if (mesure)
            demandeMemoire = d | 0x100;
    }
    if (const int d = demandeDrop.exchange (0); d == 1)
        dropArme = dropDebut == aucunDrop;
    else if (d == 2)
    {
        dropArme = false;
        if (dropLocal)
            oublierDrop();
    }
    if (mesure && dropArme)
    {
        static constexpr int mesures[] = { 1, 2, 4, 8 };
        dropArme = false;
        dropLocal = true;
        respiration = false;
        dropDebut = k;
        dropFin = k + 16 * mesures[juce::jlimit (0, 3, juce::roundToInt (v[(size_t) gMontee]))];
    }
    if (dropDebut != aucunDrop && k >= dropFin)
    {
        if (k - dropFin < 16)
        {
            arrivee();
            phaseDrop = 3;
        }
        else // un saut bien apres l'impact : il a eu lieu sans nous
        {
            oublierDrop();
            phaseDrop = 0;
        }
    }
    else if (mesure && dropDebut == aucunDrop && phaseDrop.load() == 3)
        phaseDrop = 0;

    const bool monte = dropDebut != aucunDrop && k >= dropDebut;
    static constexpr int periodes[] = { 0, 1, 2, 4, 8, 16 };
    if (mesure && ! monte) // on compte les mesures jouees : une boucle de l'hote n'arrete pas l'evolution
    {
        const int e = periodes[juce::jlimit (0, 5, juce::roundToInt (v[(size_t) gEvolution]))];
        if (e == 0)
            depuis = 0;
        else if (premiere)
            depuis = (int) (juce::jmax (0LL, (k - origine) / 16) % e);
        else if (++depuis >= e)
        {
            depuis = 0;
            evolutionDue = true;
        }
        premiere = false;
    }
    changerMotif (k);

    const long long rel = k - (monte ? dropDebut : origine);
    const float f = monte ? (float) rel / (float) juce::jmax (1LL, dropFin - dropDebut) : 0;
    const bool muet = monte && (respiration || (dropLocal && k >= dropFin - 2));
    if (dropDebut != aucunDrop || dropArme)
        phaseDrop = monte ? (muet ? 2 : 1) : 4;
    else if (phaseDrop.load() != 3)
        phaseDrop = 0;
    avancementDrop = f;
    const int cycle = juce::roundToInt (v[(size_t) gAccents]);
    for (int i = 0; i < 2; ++i)
    {
        auto& w = voix[(size_t) i];
        auto& pr = prec[(size_t) i];
        const auto& seq = joue.v[(size_t) i];
        if (i >= joue.nb || v[(size_t) parSon (i, sOn)] < 0.5f || seq.len < 1)
        {
            if (pr.fin >= 0)
                w.relacher();
            pr = {};
            pasVu[(size_t) i] = -1;
            continue;
        }
        long long pos = rel;
        if (monte) // la boucle raccourcit : 8 pas, 4, puis 2
        {
            const int boucle = f < 0.5f ? 8 : f < 0.75f ? 4 : 2;
            pos = rel % boucle + (seq.len > 32 && seq.notes.n > 0 ? seq.notes[0].p : 0);
        }
        const int pas = (int) (((pos % seq.len) + seq.len) % seq.len);
        pasVu[(size_t) i] = pas;
        if (muet)
        {
            w.relacher();
            pr = {};
            continue;
        }
        const int q = seq.indice (pas);
        if (q < 0)
            continue;
        const auto& n = seq.notes[q];
        bool accent = n.a != 0;
        if (cycle > 1)
        {
            const int c = (int) (((k - origine) % cycle + cycle) % cycle);
            accent = c == 0 || c == juce::roundToInt ((float) cycle * 0.6f);
        }
        std::array<int, maxVoix> m {};
        for (int x = 0; x < n.nbm; ++x)
            m[(size_t) x] = juce::jlimit (0, 127, transposer (n.m[(size_t) x], toniqueVue.load(), modeVu.load()) + decalageVu.load()
                                                      + 12 * juce::roundToInt (v[(size_t) parSon (i, sOctave)]));
        w.jouer (m.data(), n.nbm, accent, n.g != 0, (float) (n.l * secondesParPas), pr.lie && pr.fin == k);
        pr = { n.g != 0, k + n.l };
    }
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), nc = buffer.getNumChannels();
    buffer.clear();
    dernierBloc = juce::Time::getMillisecondCounter();
    if (n == 0 || nc == 0)
        return;
    {
        const juce::SpinLock::ScopedTryLockType l (verrou);
        if (l.isLocked() && partage->version != versionJouee)
        {
            joue = partage->riff;
            versionJouee = partage->version;
        }
    }
    lireValeurs();

    // Transport : l'hote, ou notre propre lecture quand il est arrete
    bool lecture = false;
    double ppq = 0, bpm = 120;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            lecture = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
            ppq = pos->getPpqPosition().orFallback (0.0);
            bpm = pos->getBpm().orFallback (120.0);
        }
    if (! std::isfinite (bpm) || bpm < 10 || bpm > 1000)
        bpm = 120;
    if (! std::isfinite (ppq) || std::abs (ppq) > 1.0e9)
        lecture = false;
    if (! lecture && ecoute.load())
    {
        lecture = true;
        ppq = ppqInterne;
        ppqInterne += n * bpm / 60 / sr;
    }
    else if (! ecoute.load())
        ppqInterne = 0;
    suivreCosmogony (ppq);
    suivreClavier();
    auto recu = midi.cbegin();

    const double parEch = bpm * 4 / 60 / sr, debut = ppq * 4; // en doubles croches
    const double decale = 0.5 * v[(size_t) gSwing];
    const auto quand = [decale] (long long k) { return (double) k + ((k & 1) != 0 ? decale : 0.0); };
    if (lecture)
    {
        if (! jouait || std::abs (debut - attendu) > 0.05) // depart, saut, retour de boucle
        {
            const auto prevu = prochain;
            prochain = (long long) std::floor (debut);
            while (quand (prochain) < debut - 0.02)
                ++prochain;
            prec = {};
            if (jouait)
                for (auto& w : voix)
                    w.relacher();
            if (! jouait)
                premiere = true;
            if (! jouait || prochain < origine)
                origine = 0;
            if (dropLocal) // retour de boucle : la montee continue la ou elle en etait
            {
                dropDebut += prochain - prevu;
                dropFin += prochain - prevu;
            }
        }
        attendu = debut + n * parEch;
        positionVue = debut - (double) origine;
    }
    else if (jouait)
    {
        for (auto& w : voix)
            w.relacher();
        prec = {};
        pasVu[0] = pasVu[1] = -1;
        oublierDrop();
        dropArme = false;
        phaseDrop = 0;
    }
    jouait = lecture;
    joueVu = lecture;

    const bool monte = lecture && dropDebut != aucunDrop && debut >= (double) dropDebut;
    const float ouvre = (vivant ? (juce::jlimit (0.0f, 1.0f, etat.energie) - 0.5f) * 1.2f : 0.0f)
                      + (monte ? 1.1f * juce::jlimit (0.0f, 1.0f, (float) ((debut - (double) dropDebut) / (double) juce::jmax (1LL, dropFin - dropDebut))) : 0.0f);
    for (int i = 0; i < 2; ++i)
    {
        voix[(size_t) i].regler (versSon (v, i));
        voix[(size_t) i].ouvrir (ouvre);
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = nc > 1 ? buffer.getWritePointer (1) : nullptr;
    const float ensemble = joue.nb > 1 && v[(size_t) parSon (1, sOn)] > 0.5f ? 1.05f : 1.25f;
    for (int fait = 0; fait < n;)
    {
        const int m = juce::jmin (tranche, n - fait);
        juce::FloatVectorOperations::clear (tL.data(), m);
        juce::FloatVectorOperations::clear (tR.data(), m);
        for (int i = 0; i < m;)
        {
            int fin = m;
            for (; recu != midi.cend(); ++recu)
            {
                const int s = juce::jlimit (0, n - 1, (*recu).samplePosition) - fait;
                if (s > i)
                {
                    fin = juce::jmin (fin, s);
                    break;
                }
                lireMidi (*recu);
            }
            while (lecture)
            {
                const int s = juce::jmax (0, (int) std::ceil ((quand (prochain) - debut) / parEch - 0.5)) - fait;
                if (s > i)
                {
                    fin = juce::jmin (fin, s);
                    break;
                }
                jouerPas (prochain++, 15.0 / bpm);
            }
            for (auto& w : voix)
                w.rendre (tL.data() + i, tR.data() + i, fin - i);
            i = fin;
        }
        effets.traiter (tL.data(), tR.data(), m, versEffets (v));
        volume.setTarget (droz::dbToGain (v[(size_t) gVolume], -47.9f));
        for (int i = 0; i < m; ++i)
        {
            const float g = volume.next() * ensemble;
            const auto borner = [] (float x) { // securite : transparent sous -2 dB, jamais au-dessus de 0
                if (! std::isfinite (x))
                    return 0.0f;
                const float a = std::abs (x);
                return a < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), x);
            };
            const float l = borner (tL[(size_t) i] * g), r = borner (tR[(size_t) i] * g);
            if (R != nullptr)
            {
                L[fait + i] = l;
                R[fait + i] = r;
            }
            else
                L[fait + i] = 0.5f * (l + r);
        }
        fait += m;
    }
    for (size_t i = 0; i < 2; ++i)
    {
        reductionVue[i] = voix[i].reduction();
        calcule[i] = ! voix[i].auRepos();
    }
    ecraseVu = effets.reduction();

    compteurPresence += n;
    if (compteurPresence >= (int) sr)
    {
        compteurPresence = 0;
        if (v[(size_t) gSuivre] > 0.5f)
            boson.envoyer (droz::boson::presence (droz::boson::Source::inconnue, instance, JucePlugin_VersionCode));
    }
}

//======================================================================================================================
// Fil de l'interface

uint32_t PluginProcessor::graineNeuve() { return (uint32_t) juce::Random::getSystemRandom().nextInt (1000000); }

Consigne PluginProcessor::consigne() const noexcept
{
    Consigne c;
    c.imb = valeur (gImbrication);
    c.rich = 1 + juce::roundToInt (valeur (gRichesse));
    c.lien = juce::roundToInt (valeur (gLiaisons));
    static constexpr int air[] = { 1, 2, 3 };
    c.air = air[juce::jlimit (0, 2, juce::roundToInt (valeur (gAir)))];
    return c;
}

bool PluginProcessor::lireVue (Vue& w) const
{
    const juce::SpinLock::ScopedLockType l (verrou);
    if (w.version == partage->version)
        return false;
    w.riff = partage->riff;
    w.trajet = partage->trajet;
    w.ici = partage->ici;
    w.version = partage->version;
    return true;
}

riff::Riff PluginProcessor::motif() const
{
    const juce::SpinLock::ScopedLockType l (verrou);
    return partage->riff;
}

PluginProcessor::Instant PluginProcessor::instant() const
{
    Instant i;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        i.riff = partage->riff;
        i.depart = partage->depart;
    }
    for (int k = 0; k < nbPar; ++k)
        i.valeurs[(size_t) k] = valeur (k);
    return i;
}

void PluginProcessor::retenir()
{
    passe.push_back (instant());
    if (passe.size() > 60)
        passe.erase (passe.begin());
    futur.clear();
}

void PluginProcessor::poser (int i, float x)
{
    auto& p = parametre (i);
    const float n = p.convertTo0to1 (x);
    if (std::abs (n - p.getValue()) < 1.0e-6f)
        return;
    p.beginChangeGesture();
    p.setValueNotifyingHost (n);
    p.endChangeGesture();
}

void PluginProcessor::restaurer (const Instant& i)
{
    demandeMemoire = -1; // annuler, c'est aussi decommander
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        auto& p = *partage;
        p.riff = i.riff;
        p.depart = i.depart;
        algos::propre (p.riff);
        p.trajet.n = 0;
        p.trajet.push ({ { Fait::depart, 0, 0 }, p.riff });
        p.ici = 0;
        ++p.version;
    }
    avant = false;
    for (int k = 0; k < nbPar; ++k)
        if (table()[(size_t) k].memoire)
            poser (k, i.valeurs[(size_t) k]);
}

void PluginProcessor::annuler()
{
    if (passe.empty())
        return;
    futur.push_back (instant());
    const auto i = passe.back();
    passe.pop_back();
    restaurer (i);
}

void PluginProcessor::retablir()
{
    if (futur.empty())
        return;
    passe.push_back (instant());
    const auto i = futur.back();
    futur.pop_back();
    restaurer (i);
}

/** Calcule hors du verrou, pose dessous. */
void PluginProcessor::appliquer (const std::function<Compte (Riff&)>& f, bool nouveauDepart)
{
    retenir();
    auto r = passe.back().riff;
    const auto c = f (r);
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    p.riff = r;
    if (nouveauDepart)
    {
        p.depart = r;
        p.trajet.n = 0;
        p.ici = 0;
        p.graine = graineNeuve();
    }
    ajouterEtape (p, c);
}

void PluginProcessor::varierMotif (Famille f)
{
    appliquer ([this, f] (Riff& r) {
        r = algos::creer (f, graineNeuve(), consigne());
        return Compte { Fait::depart, 0, 0 };
    }, true);
}
void PluginProcessor::unPas()
{
    const bool une = valeur (parSon (1, sOn)) < 0.5f;
    appliquer ([une] (Riff& r) { return algos::etape (r, graineNeuve(), une); });
}
void PluginProcessor::developper() { appliquer ([] (Riff& r) { return algos::developper (r, graineNeuve()); }); }
void PluginProcessor::contraster() { appliquer ([] (Riff& r) { return algos::contraster (r, graineNeuve()); }); }
void PluginProcessor::depouiller() { appliquer ([] (Riff& r) { return algos::depouiller (r, graineNeuve()); }); }
void PluginProcessor::seulNoyau() { appliquer ([] (Riff& r) { return algos::seulNoyau (r); }); }
void PluginProcessor::ornements()
{
    const int q = juce::roundToInt (valeur (gOrnements));
    appliquer ([q] (Riff& r) { return algos::ornements (r, graineNeuve(), q); });
}
void PluginProcessor::noyauNeuf()
{
    const auto c = consigne();
    appliquer ([c] (Riff& r) { return algos::noyauNeuf (r, graineNeuve(), c); });
}
void PluginProcessor::seconde()
{
    const double imb = valeur (gImbrication);
    appliquer ([imb] (Riff& r) {
        auto g = graineNeuve();
        static constexpr int longueurs[] = { 7, 9, 10, 12, 14, 16 };
        const int len = r.nb > 1 && ! r.v[1].lente() ? r.v[1].len : longueurs[g % 6];
        return algos::seconde (r, g, len, imb);
    });
    poser (parSon (1, sOn), 1);
}
void PluginProcessor::revenir()
{
    Riff d;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        d = partage->depart;
    }
    appliquer ([&d] (Riff& r) {
        const auto e = algos::ecart (r, d);
        r = d;
        algos::propre (r);
        return Compte { Fait::retour, (uint8_t) juce::jmin (255, e.plus + e.moins), 0 };
    });
}

void PluginProcessor::allerA (int e)
{
    avant = false;
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    if (e < 0 || e >= p.trajet.n)
        return;
    p.riff = p.trajet[e].riff;
    p.ici = e;
    ++p.version;
}

void PluginProcessor::avantApres()
{
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    if (p.ici < 1 && ! avant.load())
        return;
    const bool a = ! avant.load();
    avant = a;
    p.riff = p.trajet[a ? p.ici - 1 : p.ici].riff;
    ++p.version;
}

void PluginProcessor::longueur (int seq, int len)
{
    appliquer ([seq, len] (Riff& r) {
        auto& w = r.v[(size_t) seq];
        w.len = juce::jlimit (2, maxPas, len);
        for (int i = w.notes.n - 1; i >= 0; --i)
            if (w.notes[i].p >= w.len)
                w.notes.retirer (i);
        return Compte { Fait::main, 0, (uint8_t) (r.nb > 1 ? seq + 1 : 0) };
    });
}

void PluginProcessor::editer (const std::function<void (Riff&)>& f, bool debut)
{
    if (debut)
        retenir();
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    quitterAvant (p);
    auto r = p.riff;
    f (r);
    for (auto& w : r.v)
        w.ranger();
    p.riff = r;
    if (p.trajet.n > 0 && p.ici == p.trajet.n - 1 && p.trajet[p.ici].quoi.fait == Fait::main)
    {
        p.trajet[p.ici].riff = r;
        ++p.version;
    }
    else
        ajouterEtape (p, { Fait::main, 0, 0 });
}

//----------------------------------------------------------------------------------------------------------------------
// Sons

void PluginProcessor::choisirSon (int seq, int rang)
{
    retenir();
    poserSon (seq, rang);
}
void PluginProcessor::poserSon (int seq, int rang)
{
    Valeurs x {};
    depuisSon (sons()[(size_t) juce::jlimit (0, nbSons - 1, rang)].son, x, seq);
    for (int p = sSource; p <= sNiveau; ++p)
        poser (parSon (seq, p), x[(size_t) parSon (seq, p)]);
}

/** Part d'un son proche du metier du motif et le deplace : le filtre, la matiere, la compression. Jamais un tirage tout au hasard. */
void PluginProcessor::varierSon (int seq)
{
    retenir();
    auto& r = juce::Random::getSystemRandom();
    Valeurs x {};
    const int src = juce::roundToInt (valeur (parSon (seq, sSource)));
    int rang = r.nextInt (nbSons);
    if (r.nextFloat() < 0.6f) // le plus souvent, la meme famille de source
        for (int essai = 0; essai < 20 && (int) sons()[(size_t) rang].son.source != src; ++essai)
            rang = r.nextInt (nbSons);
    auto s = sons()[(size_t) rang].son;
    const auto bouger = [&r] (float a, float de, float min, float max) { return juce::jlimit (min, max, a + (r.nextFloat() * 2 - 1) * de); };
    s.cut = bouger (s.cut, 0.6f, 3.2f, 8.5f);
    s.res = bouger (s.res, 0.14f, 0.02f, 0.88f);
    s.env = bouger (s.env, 0.7f, 0.2f, 4);
    s.dec = juce::jlimit (0.04f, 0.8f, s.dec * std::exp2 (r.nextFloat() * 2 - 1));
    s.drive = bouger (s.drive, 0.2f, 0.05f, 0.9f);
    s.comp = bouger (s.comp, 0.2f, 0.1f, 0.85f);
    s.make = s.comp * 0.55f;
    s.pomp = bouger (s.pomp, 0.25f, 0, 0.8f);
    s.chaud = bouger (s.chaud, 0.15f, 0.25f, 0.8f);
    s.larg = bouger (s.larg, 0.2f, 0.15f, 0.9f);
    s.onde = bouger (s.onde, 0.25f, 0, 1);
    s.indice = bouger (s.indice, 0.7f, 0.4f, 3.5f);
    s.tenue = juce::jlimit (0.08f, 1.2f, s.tenue * std::exp2 (r.nextFloat() - 0.5f));
    if (r.nextFloat() < 0.35f)
        s.sat = (Saturation) r.nextInt ((int) Saturation::nb);
    if (s.source == Source::fm && r.nextFloat() < 0.4f)
    {
        static constexpr float rapports[] = { 0.5f, 1, 2, 3, 3.51f, 4, 5.4f, 7 };
        s.ratio = rapports[r.nextInt (8)];
    }
    depuisSon (s, x, seq);
    for (int p = sSource; p <= sNiveau; ++p)
        poser (parSon (seq, p), x[(size_t) parSon (seq, p)]);
}

void PluginProcessor::choisirIdee (int rang)
{
    const auto& i = textes::idees()[(size_t) juce::jlimit (0, (int) textes::idees().size() - 1, rang)];
    appliquer ([&i, this] (Riff& r) {
        r = algos::creer (i.fam, i.graine, consigne());
        return Compte { Fait::depart, 0, 0 };
    }, true);
    poserSon (0, i.son1); // un seul « annuler » pour toute l'idee
    poserSon (1, i.son2);
    poser (parSon (0, sOn), 1);
    poser (parSon (1, sOn), 1);
    poser (fCorps, (float) i.corps);
    poser (fCorpsDose, i.corpsDose);
    poser (fEcrase, i.ecrase);
    poser (fReverb, i.reverb);
}

//----------------------------------------------------------------------------------------------------------------------
// Memoires

void PluginProcessor::rangerMemoire (int i)
{
    if (i < 0 || i >= nbMemoires)
        return;
    const auto x = instant();
    bool neuve = false;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        auto& m = partage->memoires[(size_t) i];
        neuve = ! m.pleine;
        m.pleine = true;
        m.riff = x.riff;
        algos::propre (m.riff);
        m.valeurs = x.valeurs;
        if (neuve)
            m.couleur = (int) x.riff.fam % droz::ui::colours::nbCouleursMemoire;
    }
    if (neuve || noms[(size_t) i].isEmpty())
        noms[(size_t) i] = textes::u (textes::famille (x.riff.fam).nom);
    active = i;
}

void PluginProcessor::rappelerMemoire (int i)
{
    if (! memoirePleine (i))
        return;
    retenir();
    if (joueVu.load() && juce::Time::getMillisecondCounter() - dernierBloc.load() < 300)
    {
        demandeMemoire = i; // le fil audio la pose a la mesure
        return;
    }
    demandeMemoire = -1;
    avant = false;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        auto& p = *partage;
        const auto& m = p.memoires[(size_t) i];
        p.riff = p.depart = m.riff;
        p.trajet.n = 0;
        p.trajet.push ({ { Fait::memoire, (uint8_t) (i + 1), 0 }, p.riff });
        p.ici = 0;
        ++p.version;
    }
    Valeurs x;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        x = partage->memoires[(size_t) i].valeurs;
    }
    for (int k = 0; k < nbPar; ++k)
        if (table()[(size_t) k].memoire)
            poser (k, x[(size_t) k]);
    active = i;
}

void PluginProcessor::viderMemoire (int i)
{
    const juce::SpinLock::ScopedLockType l (verrou);
    partage->memoires[(size_t) i].pleine = false;
    noms[(size_t) i].clear();
    if (active.load() == i)
        active = -1;
}
void PluginProcessor::nommerMemoire (int i, const juce::String& n) { noms[(size_t) i] = n.substring (0, 40); }
void PluginProcessor::colorerMemoire (int i, int c)
{
    const juce::SpinLock::ScopedLockType l (verrou);
    partage->memoires[(size_t) i].couleur = c;
}
bool PluginProcessor::memoirePleine (int i) const
{
    const juce::SpinLock::ScopedLockType l (verrou);
    return i >= 0 && i < nbMemoires && partage->memoires[(size_t) i].pleine;
}
int PluginProcessor::couleurMemoire (int i) const
{
    const juce::SpinLock::ScopedLockType l (verrou);
    return partage->memoires[(size_t) i].couleur;
}

//----------------------------------------------------------------------------------------------------------------------

void PluginProcessor::drop()
{
    const int p = phaseDropVue();
    demandeDrop = p == 1 || p == 2 || p == 4 ? 2 : 1; // un second appui annule
}
void PluginProcessor::annulerDrop() { demandeDrop = 2; }

void PluginProcessor::commande (int note)
{
    using C = droz::gestes::Commande;
    const auto l = droz::gestes::lireNote (note);
    switch (l.commande)
    {
        case C::memoire: rappelerMemoire (l.numero); break;
        case C::varier: varierMotif(); break;
        case C::varierPartie:
            if (l.numero == 0)
                noyauNeuf();
            else if (l.numero == 1)
                ornements();
            else
                varierSon (0);
            break;
        case C::drop: drop(); break;
        case C::annulerDrop: annulerDrop(); break;
        case C::garder: rangerMemoire (juce::jmax (0, active.load())); break;
        case C::developper: developper(); break;
        case C::contraster: contraster(); break;
        case C::depouiller: depouiller(); break;
        case C::revenir: revenir(); break;
        case C::muter: unPas(); break;
        case C::octaveBas: poser (gTransposition, juce::jmax (-12.0f, valeur (gTransposition) - 12)); break;
        case C::octaveHaut: poser (gTransposition, juce::jmin (12.0f, valeur (gTransposition) + 12)); break;
        case C::freeze:
        case C::aucune: break;
    }
}

void PluginProcessor::timerCallback()
{
    if (const int i = tombee.exchange (-1); i >= 0)
    {
        Valeurs x;
        {
            const juce::SpinLock::ScopedLockType l (verrou);
            x = partage->memoires[(size_t) i].valeurs;
        }
        for (int k = 0; k < nbPar; ++k)
            if (table()[(size_t) k].memoire)
                poser (k, x[(size_t) k]);
        if (tombee.load() < 0)
            force.store (false, std::memory_order_release);
    }
    if (const int g = demandeGarde.exchange (-1); g >= 0)
        rangerMemoire (g);
    for (const uint32_t fin = ecritGeste.load(); luGeste != fin; ++luGeste)
        if (const int note = gestes[luGeste % gestes.size()].exchange (-1); note >= 0)
            commande (note);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }

//======================================================================================================================
// Etat

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("instance_mappage", juce::String::toHexString ((juce::int64) mappeur.instance()), nullptr);
    state.setProperty ("memoire", active.load(), nullptr);
    std::unique_ptr<Partage> p;
    {
        auto copie = std::make_unique<Partage>();
        const juce::SpinLock::ScopedLockType l (verrou);
        *copie = *partage;
        p = std::move (copie);
    }
    state.setProperty ("riff", ecrire (p->riff), nullptr);
    state.setProperty ("depart", ecrire (p->depart), nullptr);
    state.setProperty ("graine", (int) p->graine, nullptr);
    for (int q = state.getNumChildren() - 1; q >= 0; --q)
        if (state.getChild (q).hasType ("MEMOIRE"))
            state.removeChild (q, nullptr);
    for (int i = 0; i < nbMemoires; ++i)
    {
        const auto& m = p->memoires[(size_t) i];
        if (! m.pleine)
            continue;
        juce::ValueTree c ("MEMOIRE");
        c.setProperty ("case", i, nullptr);
        c.setProperty ("nom", noms[(size_t) i], nullptr);
        c.setProperty ("couleur", m.couleur, nullptr);
        c.setProperty ("riff", ecrire (m.riff), nullptr);
        for (int k = 0; k < nbPar; ++k)
            if (const auto& d = table()[(size_t) k]; d.memoire)
                c.setProperty (d.id, m.valeurs[(size_t) k], nullptr);
        state.appendChild (c, nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto state = juce::ValueTree::fromXml (*xml);
    editorWidth = juce::jlimit (840, 2400, (int) state.getProperty ("largeur", 1120));
    editorHeight = juce::jlimit (570, 1700, (int) state.getProperty ("hauteur", 760));
    if (const auto im = state.getProperty ("instance_mappage").toString(); im.isNotEmpty())
        mappeur.poserInstance ((uint64_t) im.getHexValue64());

    auto p = std::make_unique<Partage>();
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        *p = *partage;
    }
    lire (state.getProperty ("riff").toString(), p->riff);
    if (! lire (state.getProperty ("depart").toString(), p->depart))
        p->depart = p->riff;
    p->graine = (uint32_t) (int) state.getProperty ("graine", 7);
    p->trajet.n = 0;
    p->trajet.push ({ { Fait::depart, 0, 0 }, p->riff });
    p->ici = 0;
    std::array<juce::String, nbMemoires> n;
    for (auto& m : p->memoires)
        m = {};
    for (int q = state.getNumChildren() - 1; q >= 0; --q)
    {
        const auto c = state.getChild (q);
        if (! c.hasType ("MEMOIRE"))
            continue;
        const int i = c.getProperty ("case", -1);
        if (i >= 0 && i < nbMemoires)
        {
            auto& m = p->memoires[(size_t) i];
            m.pleine = lire (c.getProperty ("riff").toString(), m.riff);
            m.couleur = c.getProperty ("couleur", 0);
            n[(size_t) i] = c.getProperty ("nom").toString();
            for (int k = 0; k < nbPar; ++k)
            {
                const auto& d = table()[(size_t) k];
                const float x = (float) (double) c.getProperty (d.id, d.defaut);
                m.valeurs[(size_t) k] = std::isfinite (x) ? juce::jlimit (d.min, d.max, x) : d.defaut;
            }
        }
        state.removeChild (q, nullptr);
    }
    active = juce::jlimit (-1, nbMemoires - 1, (int) state.getProperty ("memoire", -1));
    demandeMemoire = -1;
    tombee = -1;
    force = false;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        p->version = partage->version + 1;
        *partage = *p;
    }
    noms = n;
    passe.clear();
    futur.clear();
    avant = false;
    // Un reglage ajoute depuis reprend son defaut, pas la valeur en cours
    for (const auto& d : table())
        if (! state.getChildWithProperty ("id", d.id).isValid())
        {
            juce::ValueTree c ("PARAM");
            c.setProperty ("id", d.id, nullptr);
            c.setProperty ("value", d.defaut, nullptr);
            state.appendChild (c, nullptr);
        }
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PluginProcessor(); }
