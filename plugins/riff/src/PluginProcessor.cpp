#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <droz/gestes.h>

namespace
{
constexpr int stateVersion = 2;
using namespace riff;

uint32_t melanger (uint32_t a, uint32_t b) noexcept
{
    uint32_t x = a * 2654435761u ^ (b + 0x9E3779B9u);
    x ^= x >> 15;
    x *= 0x85EBCA6Bu;
    return x ^ (x >> 13);
}

} // namespace

//======================================================================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true).withOutput ("Son 1", juce::AudioChannelSet::stereo(), false).withOutput ("Son 2", juce::AudioChannelSet::stereo(), false)),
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
    for (auto& c : recues)
        c = -1;
    auto& p = *partage;
    p.riff = p.depart = algos::creer (Famille::imbrique, p.graine, consigne());
    p.trajet.push ({ { Fait::depart, 0, 0 }, p.riff, p.mouv });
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
    pistes.quitter (instance);
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 48000;
    lireValeurs();
    calculer (0);
    for (size_t i = 0; i < 2; ++i)
    {
        voix[i].regler (versSon (e, (int) i));
        voix[i].preparer (sr, (uint32_t) i + 1);
        prec[i] = {};
        derniere[i] = {};
        chaines[i].preparer (sr, tranche);
        calme[i] = 1 << 30;
    }
    setLatencySamples (chaines[0].latence());
    libre = 0;
    kick = -1;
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
    voisins.vider();
    reporte = { -1, -1 };
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    for (int i = 1; i < l.outputBuses.size(); ++i)
        if (const auto& b = l.outputBuses.getReference (i); ! b.isDisabled() && b != juce::AudioChannelSet::stereo())
            return false;
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && l.getMainInputChannelSet().isDisabled();
}

bool PluginProcessor::sortieActive (int son) const
{
    const auto* b = getBus (false, son + 1);
    return b != nullptr && b->isEnabled() && b->getNumberOfChannels() == 2;
}

void PluginProcessor::updateTrackProperties (const TrackProperties& p)
{
    juce::MessageManager::callAsync ([w = vie, this, n = p.name.value_or (juce::String())] { if (w->load()) nommerPiste (n); });
}
void PluginProcessor::nommerPiste (const juce::String& n)
{
    mappeur.nommer (n);
    pistes.poser (instance, droz::boson::Source::riff, n.toRawUTF8(), (uint64_t) juce::Time::getMillisecondCounter() + 1);
}

//======================================================================================================================
// Fil audio

void PluginProcessor::lireValeurs() noexcept
{
    const bool f = force.load (std::memory_order_acquire);
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = f && table()[i].memoire() ? forcees[i] : bruts[i]->load();
}

/** Les courbes par-dessus les potards, puis les macros, puis les gestes. */
void PluginProcessor::calculer (double position) noexcept
{
    e = v;
    if (courbes.liens.n > 0)
    {
        appliquerMacros (e); // la macro Mouvement dose les courbes : lue avant elles
        const float dose = e[(size_t) gMouvement];
        e = v;
        jeu.avancer (courbes, position, dose);
        for (const auto& l : courbes.liens)
            if (l.param >= 0 && l.param < nbPar)
            {
                const auto& d = table()[(size_t) l.param];
                if (const float x = jeu.ecart (courbes, l); std::abs (x) > 0)
                    e[(size_t) l.param] = d.dePart (d.versPart (v[(size_t) l.param]) + x);
            }
        for (size_t i = 0; i < tetes.size(); ++i)
            tetes[i].store (jeu.tete ((int) i), std::memory_order_relaxed);
    }
    appliquerMacros (e);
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
    droz::boson::Evenement ev;
    voisins.debutDeBloc();
    while (boson.recevoir (curseur, ev))
    {
        voisins.entendre (ev, instance, (uint32_t) ms);
        if (ev.type == droz::boson::TypeEvenement::frappe && ev.note == 36)
            kick = ev.positionNoires;
        if (vivant && ev.type == droz::boson::TypeEvenement::commande)
        {
            const int c = (int) ev.extra;
            if (c < 0 || c >= nbMemoires)
                continue;
            if (ev.note == (uint8_t) droz::boson::Commande::snapshotTombe)
                demandeMemoire = c | 0x100; // tombe maintenant, sans attendre la mesure
            else if (ev.note == (uint8_t) droz::boson::Commande::snapshotGarde)
                demandeGarde = c;
        }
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
        if (ecritClavier.load())
        {
            auto& c = recues[ecritRecue.fetch_add (1) % recues.size()];
            c = jouait ? (pasVu[(size_t) dernierClavier].load() & 0xff) << 8 | n : 0xff00 | n;
        }
        const float f = m.getFloatVelocity();
        derniere[(size_t) dernierClavier].m[0] = n;
        derniere[(size_t) dernierClavier].nb = 1;
        w.jouer (&n, 1, f, true, 60.0f, lie);
    }
    else
    {
        tenues[(size_t) n] = false;
        if (std::find (tenues.begin(), tenues.end(), true) == tenues.end())
            w.relacher();
        else
            w.relacher (n);
    }
}

/** Une memoire ne rend que les groupes choisis dans Live. */
bool PluginProcessor::rappele (Groupe g, const Valeurs& x) noexcept
{
    switch (g)
    {
        case Groupe::motif: return x[(size_t) lMotif] > 0.5f;
        case Groupe::son1:
        case Groupe::son2: return x[(size_t) lSons] > 0.5f;
        case Groupe::effets: return x[(size_t) lEffets] > 0.5f;
        case Groupe::courbes: return x[(size_t) lCourbes] > 0.5f;
        case Groupe::aucun: break;
    }
    return false;
}

/** Pose une memoire : le motif et les courbes, puis ses reglages, forces jusqu'a ce que l'interface les ait ecrits. Verrou deja pris. */
void PluginProcessor::rappeler (int i) noexcept
{
    auto& p = *partage;
    const auto& m = p.memoires[(size_t) i];
    if (! m.pleine)
        return;
    avant = false;
    evolutionDue = false;
    arriveeDue = 0;
    if (rappele (Groupe::motif, v))
        p.riff = p.depart = m.riff;
    if (rappele (Groupe::courbes, v))
        p.mouv = p.mouvDepart = m.mouv;
    p.trajet.n = 0;
    p.trajet.push ({ { Fait::memoire, (uint8_t) (i + 1), 0 }, p.riff, p.mouv });
    p.ici = 0;
    versionJouee = ++p.version;
    joue = p.riff;
    courbes = p.mouv;
    for (size_t k = 0; k < forcees.size(); ++k)
        forcees[k] = rappele (table()[k].groupe, v) ? m.valeurs[k] : v[k];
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
    p.trajet.push ({ c, p.riff, p.mouv });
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
    arriveeDue = juce::roundToInt (v[(size_t) lAuDrop]);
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
            p.mouv = p.mouvDepart;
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
        if (! faireEvoluerCourbes (p, g))
        {
            const auto c = algos::evoluer (p.riff, g, permis(), e[(size_t) parSon (1, sOn)] < 0.5f);
            if (c.fait == Fait::rien) // rien de permis : on n'ecrit pas une etape vide
                return;
            ajouterEtape (p, c);
        }
    }
    joue = p.riff;
    courbes = p.mouv;
    versionJouee = p.version;
}

algos::Permis PluginProcessor::permis() const noexcept
{
    const auto lire = [this] (int i) { return bruts[(size_t) i]->load(); };
    algos::Permis p;
    p.noyau = lire (eNoyau) > 0.5f;
    p.ornements = lire (eOrnements) > 0.5f;
    p.accents = lire (eAccents) > 0.5f;
    p.hauteurs = lire (eHauteurs) > 0.5f;
    p.longueurs = lire (eLongueurs) > 0.5f;
    p.caractere = juce::roundToInt (lire (gCaractere));
    p.combien = 1 + juce::roundToInt (3 * entendu[(size_t) gBeaucoup].load());
    return p;
}

/** Une courbe marquee « evolue » change de forme ou d'amplitude. Faux si ce n'est pas son tour. Verrou deja pris. */
bool PluginProcessor::faireEvoluerCourbes (Partage& p, uint32_t g) noexcept
{
    const auto q = permis();
    const bool formes = valeur (eCourbes) > 0.5f, amplitudes = valeur (eAmplitudes) > 0.5f;
    Hasard r (g ^ 0xa5a5u);
    Liste<int, nbCourbes> l;
    for (int i = 0; i < nbCourbes; ++i)
        if (const auto& c = p.mouv.c[(size_t) i]; c.on && c.evolue && p.mouv.combien (i) > 0 && ((formes && ! c.dessinee) || amplitudes))
            l.push (i);
    const bool notes = q.noyau || q.ornements || q.accents || q.hauteurs || q.longueurs;
    if (l.n == 0 || (notes && r() > 0.4))
        return false;
    const int i = l[r.rang (l.n)];
    auto& c = p.mouv.c[(size_t) i];
    if (formes && ! c.dessinee && (! amplitudes || r() < 0.6))
        varier (c, 0.15f + 0.3f * entendu[(size_t) gBeaucoup].load(), g);
    else
        for (auto& x : p.mouv.liens)
            if (x.courbe == i)
            {
                const float centre = 0.5f * (x.moins + x.plus), demi = 0.5f * (x.plus - x.moins);
                const float d = std::copysign (juce::jlimit (0.03f, 0.35f, std::abs (demi) * (float) (0.7 + 0.75 * r())), demi);
                x.moins = juce::jlimit (-1.0f, 1.0f, centre - d);
                x.plus = juce::jlimit (-1.0f, 1.0f, centre + d);
            }
    ajouterEtape (p, { Fait::courbes, (uint8_t) (i + 1), 0 });
    return true;
}

/** Une note part : sa voix, et la compression de l'autre son si elle l'ecoute. */
void PluginProcessor::finirNotes (int i, double noires) noexcept
{
    auto& s = sonne[(size_t) i];
    for (int k = 0; k < s.nb; ++k)
        boson.envoyer (droz::boson::noteJouee (droz::boson::Source::riff, instance, s.m[(size_t) k], 0, noires));
    s.nb = 0;
}

void PluginProcessor::jouerNotes (int i, const int* m, int nb, float f, bool glisse, float duree, bool lie) noexcept
{
    finirNotes (i, noiresPas);
    auto& s = sonne[(size_t) i];
    s.nb = nb;
    s.fin = (long long) std::ceil (noiresPas * 4 + duree * bpmVu.load (std::memory_order_relaxed) / 15 - 0.01);
    for (int k = 0; k < nb; ++k)
    {
        s.m[(size_t) k] = m[k];
        boson.envoyer (droz::boson::noteJouee (droz::boson::Source::riff, instance, m[k], juce::roundToInt (127 * juce::jlimit (0.01f, 1.0f, f)), noiresPas));
    }
    voix[(size_t) i].jouer (m, nb, f, glisse, duree, lie);
    auto& d = derniere[(size_t) i];
    d.nb = nb;
    for (int k = 0; k < nb; ++k)
        d.m[(size_t) k] = m[k];
    if (juce::roundToInt (e[(size_t) parSon (1 - i, sPompeDe)]) == (int) Pompe::autre)
        chaines[(size_t) (1 - i)].plonger();
}

void PluginProcessor::jouerPas (long long k, double secondesParPas) noexcept
{
    const bool mesure = k % 16 == 0;
    noiresPas = (double) k / 4 + ((k & 1) != 0 ? 0.125 * v[(size_t) gSwing] : 0.0);
    for (int i = 0; i < 2; ++i)
        if (sonne[(size_t) i].nb > 0 && k >= sonne[(size_t) i].fin)
            finirNotes (i, noiresPas);
    if (mesure)
        voisins.mesure (k / 16);
    if (const int d = demandeMemoire.load(); d >= 0 && (mesure || (d & 0x100) != 0))
    {
        const juce::SpinLock::ScopedTryLockType l (verrou);
        if (l.isLocked()) // sinon au pas suivant
        {
            int prevu = d;
            demandeMemoire.compare_exchange_strong (prevu, -1);
            rappeler (d & 0xff);
            calculer ((double) (k - origine));
            for (int i = 0; i < 2; ++i)
                voix[(size_t) i].regler (versSon (e, i));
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
        dropFin = k + 16 * mesures[juce::jlimit (0, 3, juce::roundToInt (v[(size_t) lMontee]))];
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
        const int tous = periodes[juce::jlimit (0, 5, juce::roundToInt (e[(size_t) gEvolution]))];
        if (tous == 0)
            depuis = 0;
        else if (v[(size_t) lFiger] > 0.5f)
            ;
        else if (premiere)
            depuis = (int) (juce::jmax (0LL, (k - origine) / 16) % tous);
        else if (++depuis >= tous)
        {
            depuis = 0;
            evolutionDue = true;
        }
        mesuresAvantEtape = tous == 0 ? -1 : tous - depuis;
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
            finirNotes (i, noiresPas);
            reporte[(size_t) i] = -1;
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
        if (muet || v[(size_t) lMute] > 0.5f)
        {
            w.relacher();
            pr = {};
            finirNotes (i, noiresPas);
            reporte[(size_t) i] = -1;
            continue;
        }
        const int decalage = decalageVu.load() + 12 * juce::roundToInt (v[(size_t) parSon (i, sOctave)]);
        const auto entendre = [this, decalage] (int x) { return juce::jlimit (0, 127, transposer (x, toniqueVue.load(), modeVu.load()) + decalage); };
        if (v[(size_t) lStutter] > 0.5f && derniere[(size_t) i].nb > 0)
        {
            const auto d = derniere[(size_t) i];
            jouerNotes (i, d.m.data(), d.nb, 0.62f, false, (float) (0.7 * secondesParPas), false);
            pr = {};
            reporte[(size_t) i] = -1;
            continue;
        }
        const auto tirage = [i] (int x) { return (float) (melanger ((uint32_t) (x + 1), (uint32_t) (i + 77)) % 1000) / 1000.0f; };
        const float densite = e[(size_t) gDensite];
        const bool nu = v[(size_t) lNoyau] > 0.5f;
        const int q = seq.indice (pas);

        // Joue avec : les coups de l'autre a la mesure d'avant, au meme endroit
        const auto avec = (Avec) juce::jlimit (0, 6, juce::roundToInt (v[(size_t) (iAvec + i)]));
        const bool adapte = ! monte && v[(size_t) (iAdapte + i)] < 0.5f;
        const auto masque = voisins.masque (i, avec);
        const auto relation = (Jeu2) juce::jlimit (0, 3, juce::roundToInt (v[(size_t) (iRelation + i)]));
        const int ici = (int) (k & 15), tour = (int) ((k - pas) & 15);
        masqueVu[(size_t) i].store ((masque >> tour | masque << (16 - tour)) & 0xffffu, std::memory_order_relaxed); // cale sur la boucle dessinee
        const bool coup = (masque >> ici & 1) != 0;
        const int pousse = std::exchange (reporte[(size_t) i], -1);
        if (masque != 0 && adapte)
        {
            const bool fuit = relation == Jeu2::evite || relation == Jeu2::reponse;
            if (q >= 0 && coup && fuit)
            {
                if (seq.notes[q].n) // le noyau ne disparait pas : il passe juste apres
                    reporte[(size_t) i] = q;
                continue;
            }
            if (q >= 0 && ! coup && relation == Jeu2::suit && ! seq.notes[q].n && pas % 4 != 0 && tirage (pas + 300) < 0.4f)
                continue;
            if (q < 0 && coup && fuit) // encore un coup en face : la note poussee attend
                reporte[(size_t) i] = pousse;
            // une note poussee passe devant un ornement, et reste meme quand on ne joue que le noyau
            const bool tard = pousse >= 0 && pousse < seq.notes.n && ! coup && (q < 0 || ! seq.notes[q].n);
            if (tard || (q < 0 && ! nu))
            {
                const bool juste = (masque >> ((ici + 15) & 15) & 1) != 0;
                const bool plus = pr.fin <= k && seq.notes.n > 0
                                  && ((relation == Jeu2::suit && coup && tirage (pas + 400) < 0.5f) || (relation == Jeu2::unisson && coup)
                                      || (relation == Jeu2::reponse && ! coup && juste && tirage (pas + 500) < 0.6f));
                if (tard || plus)
                {
                    int d = pousse;
                    if (! tard) // la hauteur de la note d'avant : le motif garde ses notes
                    {
                        d = seq.notes.n - 1;
                        for (int x = 0; x < seq.notes.n && seq.notes[x].p < pas; ++x)
                            d = x;
                    }
                    const auto& n = seq.notes[d];
                    std::array<int, maxVoix> m {};
                    const int nb = tard ? n.nbm : 1;
                    for (int x = 0; x < nb; ++x)
                        m[(size_t) x] = entendre (tard ? n.m[(size_t) x] : n.haut());
                    const int l = tard ? juce::jmax (1, n.l - 1) : 1;
                    jouerNotes (i, m.data(), nb, tard ? 0.6f : 0.44f, false, (float) ((tard ? l : 0.8) * secondesParPas), false);
                    pr = { false, k + l };
                    continue;
                }
            }
        }
        if (q < 0)
        {
            // Au-dela de 100 %, une note du noyau laisse un echo trois pas plus loin, si la place est libre
            const int la = seq.indice (pas - 3);
            if (densite > 1 && ! nu && la >= 0 && seq.notes[la].n && seq.notes[la].k == Genre::note && pr.fin <= k && tirage (pas) < (densite - 1) * 0.9f)
            {
                const int m = entendre (seq.notes[la].haut());
                jouerNotes (i, &m, 1, 0.3f, false, (float) (0.8 * secondesParPas), false);
            }
            continue;
        }
        const auto& n = seq.notes[q];
        if (! n.n && n.k != Genre::pedale && (nu || tirage (pas) >= densite))
            continue;
        bool accent = n.a != 0;
        if (cycle > 1)
        {
            const int c = (int) (((k - origine) % cycle + cycle) % cycle);
            accent = c == 0 || c == juce::roundToInt ((float) cycle * 0.6f);
        }
        std::array<int, maxVoix> m {};
        for (int x = 0; x < n.nbm; ++x)
            m[(size_t) x] = entendre (n.m[(size_t) x]);
        const float f0 = (accent ? 0.88f : n.n ? 0.6f : 0.5f) + 0.08f * (tirage (pas + 200) - 0.5f);
        jouerNotes (i, m.data(), n.nbm, f0, n.g != 0, (float) (n.l * secondesParPas), pr.lie && pr.fin == k);
        pr = { n.g != 0, k + n.l };
    }
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), nc = juce::jmin (buffer.getNumChannels(), getMainBusNumOutputChannels());
    buffer.clear();
    dernierBloc = juce::Time::getMillisecondCounter();
    const auto depart = juce::Time::getHighResolutionTicks();
    if (n == 0 || nc == 0)
        return;
    {
        const juce::SpinLock::ScopedTryLockType l (verrou);
        if (l.isLocked() && partage->version != versionJouee)
        {
            joue = partage->riff;
            courbes = partage->mouv;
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
    bpmVu.store (bpm, std::memory_order_relaxed);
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
            reporte = { -1, -1 };
            if (jouait)
                for (int i = 0; i < 2; ++i)
                {
                    voix[(size_t) i].relacher();
                    finirNotes (i, ppq);
                }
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
        for (int i = 0; i < 2; ++i)
            finirNotes (i, ppq);
        reporte = { -1, -1 };
        voisins.arret();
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
    for (auto& w : voix)
        w.ouvrir (ouvre);
    effets.lancer (v[(size_t) lDelayThrow] > 0.5f, v[(size_t) lReverbThrow] > 0.5f);

    auto* L = buffer.getWritePointer (0);
    auto* R = nc > 1 ? buffer.getWritePointer (1) : nullptr;
    std::array<std::array<float*, 2>, 2> sortie {}; // des sons qui sortent a part
    for (int q = 0; q < 2; ++q)
    {
        const bool oui = v[(size_t) (iSortie + q)] > 0.5f && sortieActive (q);
        if (sortieActive (q)) // remplie aussi bouton eteint : le son en sort en fondu
        {
            auto s = getBusBuffer (buffer, false, q + 1);
            sortie[(size_t) q] = { s.getWritePointer (0), s.getWritePointer (1) };
        }
        effets.separer (q, oui);
    }
    for (int fait = 0; fait < n;)
    {
        const int m = juce::jmin (tranche, n - fait);
        calculer (lecture ? debut + fait * parEch - (double) origine : libre + fait * parEch);
        for (int i = 0; i < 2; ++i)
        {
            voix[(size_t) i].regler (versSon (e, i));
            for (auto& c : brut[(size_t) i])
                juce::FloatVectorOperations::clear (c.data(), m);
        }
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
            for (size_t q = 0; q < 2; ++q)
                voix[q].rendre (brut[q][0].data() + i, brut[q][1].data() + i, fin - i);
            i = fin;
        }
        if (kick >= 0)
        {
            const double dans = kick - (ppq + (fait + m) * parEch / 4);
            if (! lecture || dans <= 0 || dans > 2)
            {
                for (int i = 0; i < 2; ++i)
                    if (juce::roundToInt (e[(size_t) parSon (i, sPompeDe)]) == (int) Pompe::kick)
                        chaines[(size_t) i].plonger();
                kick = -1;
            }
        }
        for (size_t q = 0; q < 2; ++q)
        {
            auto& x = brut[q];
            if (voix[q].auRepos() && calme[q] > (int) (0.5 * sr)) // rien n'entre, rien ne sort : la chaine dort
            {
                chaines[q].dormir();
                continue;
            }
            chaines[q].traiter (x[0].data(), x[1].data(), m, versChaine (e, (int) q));
            const auto pic = juce::jmax (juce::FloatVectorOperations::findMaximum (x[0].data(), m), -juce::FloatVectorOperations::findMinimum (x[0].data(), m),
                                         juce::FloatVectorOperations::findMaximum (x[1].data(), m), -juce::FloatVectorOperations::findMinimum (x[1].data(), m));
            calme[q] = pic < 1.0e-5f && voix[q].auRepos() ? calme[q] + m : 0;
        }
        float* un[2] = { brut[0][0].data(), brut[0][1].data() };
        float* deux[2] = { brut[1][0].data(), brut[1][1].data() };
        effets.traiter (un, deux, tL.data(), tR.data(), m, versEffets (e), bpm);
        volume.setTarget (droz::dbToGain (v[(size_t) gVolume], -47.9f));
        for (int i = 0; i < m; ++i)
        {
            const float g = volume.next();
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
            for (int q = 0; q < 2; ++q)
                for (int c = 0; sortie[(size_t) q][0] != nullptr && c < 2; ++c)
                    sortie[(size_t) q][(size_t) c][fait + i] = borner (effets.part (q, c)[i] * g);
        }
        fait += m;
    }
    for (size_t i = 0; i < 2; ++i)
    {
        reductionVue[i] = chaines[i].reduction();
        calcule[i] = ! voix[i].auRepos();
    }
    for (size_t i = 0; i < e.size(); ++i)
        entendu[i].store (e[i], std::memory_order_relaxed);
    if (! lecture)
        libre = std::fmod (libre + n * parEch, 1024.0 * 16);
    ecraseVu = effets.reduction();
    { // la charge, lissee sur un tiers de seconde
        const double duree = n / sr, part = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - depart) / duree;
        const float precedente = charge.load (std::memory_order_relaxed);
        charge.store (precedente + ((float) part - precedente) * (float) juce::jmin (1.0, duree / 0.33), std::memory_order_relaxed);
    }

    compteurPresence += n;
    if (compteurPresence >= (int) sr)
    {
        compteurPresence = 0;
        if (v[(size_t) gSuivre] > 0.5f || v[iAvec] > 0.5f || v[iAvec + 1] > 0.5f)
            boson.envoyer (droz::boson::presence (droz::boson::Source::riff, instance, JucePlugin_VersionCode));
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
    w.mouv = partage->mouv;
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

bool PluginProcessor::pareils (const Instant& a, const Instant& b)
{
    for (size_t k = 0; k < a.valeurs.size(); ++k)
        if (table()[k].memoire() && std::abs (table()[k].versPart (a.valeurs[k]) - table()[k].versPart (b.valeurs[k])) > 1.0e-5f)
            return false;
    return ecrire (a.riff) == ecrire (b.riff) && ecrire (a.depart) == ecrire (b.depart) && ecrire (a.mouv) == ecrire (b.mouv);
}

PluginProcessor::Instant PluginProcessor::instant() const
{
    Instant i;
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        i.riff = partage->riff;
        i.depart = partage->depart;
        i.mouv = partage->mouv;
        i.mouvDepart = partage->mouvDepart;
    }
    i.valeurs = valeurs();
    i.noms = affiches;
    return i;
}

void PluginProcessor::retenir()
{
    poserTombee();
    auto i = instant();
    if (! passe.empty() && pareils (passe.back(), i)) // un clic sans effet n'est pas un pas
        return;
    passe.push_back (std::move (i));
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

PluginProcessor::Valeurs PluginProcessor::valeurs() const noexcept
{
    Valeurs x {};
    for (int k = 0; k < nbPar; ++k)
        x[(size_t) k] = valeur (k);
    return x;
}

void PluginProcessor::poserTout (const Valeurs& x)
{
    {
        const juce::SpinLock::ScopedLockType l (verrou); // le fil audio n'ecrit `forcees` que sous ce verrou
        forcees = x;
        tombee = -1;
        force.store (true, std::memory_order_release);
    }
    for (int k = 0; k < nbPar; ++k)
        if (table()[(size_t) k].memoire())
            poser (k, x[(size_t) k]);
    if (tombee.load() < 0)
        force.store (false, std::memory_order_release);
}

void PluginProcessor::restaurer (const Instant& i)
{
    demandeMemoire = -1; // annuler, c'est aussi decommander
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        auto& p = *partage;
        p.riff = i.riff;
        p.depart = i.depart;
        p.mouv = i.mouv;
        p.mouvDepart = i.mouvDepart;
        algos::propre (p.riff);
        p.trajet.n = 0;
        p.trajet.push ({ { Fait::depart, 0, 0 }, p.riff, p.mouv });
        p.ici = 0;
        ++p.version;
    }
    avant = false;
    affiches = i.noms;
    poserTout (i.valeurs);
}

void PluginProcessor::annuler()
{
    if (demandeMemoire.exchange (-1) >= 0) // une memoire commandee n'est pas encore tombee : c'est elle qu'on annule
    {
        if (! passe.empty() && pareils (passe.back(), instant()))
            passe.pop_back();
        return;
    }
    poserTombee();
    const auto ici = instant();
    while (! passe.empty() && pareils (passe.back(), ici))
        passe.pop_back();
    if (passe.empty())
        return;
    futur.push_back (ici);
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
        p.mouvDepart = p.mouv;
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
        if (r.nb < 2 && valeur (parSon (1, sOn)) > 0.5f) // la sequence 2 est allumee : elle a de quoi jouer
        {
            composerSeconde (r);
            algos::propre (r); // tout est neuf : rien a montrer du doigt
        }
        return Compte { Fait::depart, 0, 0 };
    }, true);
}
/** La sequence 1 seule, dans la meme famille : la 2 reste note pour note. */
void PluginProcessor::reecrirePremiere()
{
    appliquer ([this] (Riff& r) {
        const auto pareil = [&r] (const Riff& x) {
            return x.v[0].len == r.v[0].len && x.v[0].notes.n == r.v[0].notes.n
                   && std::equal (x.v[0].notes.begin(), x.v[0].notes.end(), r.v[0].notes.begin(), [] (const Note& p, const Note& q) { return p.p == q.p && p.l == q.l && p.memes (q); });
        };
        auto x = algos::creer (r.fam, graineNeuve(), consigne());
        for (int k = 0; k < 20 && pareil (x); ++k) // les familles a peu de notes retombent parfois sur les memes : le clic doit s'entendre
            x = algos::creer (r.fam, graineNeuve(), consigne());
        algos::propre (x);
        r.v[0] = x.v[0];
        r.dit = x.dit;
        for (auto& q : r.v[1].notes)
            q.c = 0;
        return Compte { Fait::premiere, 0, 1 };
    });
}
void PluginProcessor::unPas()
{
    const bool une = valeur (parSon (1, sOn)) < 0.5f;
    appliquer ([une, q = permis()] (Riff& r) { return algos::evoluer (r, graineNeuve(), q, une); });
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
Compte PluginProcessor::composerSeconde (Riff& r) const
{
    const auto g = graineNeuve();
    static constexpr int longueurs[] = { 7, 9, 10, 12, 14, 16 };
    const int len = r.nb > 1 && ! r.v[1].lente() ? r.v[1].len : longueurs[g % 6];
    return algos::seconde (r, g, len, valeur (gImbrication));
}
void PluginProcessor::seconde()
{
    appliquer ([this] (Riff& r) { return composerSeconde (r); });
    poser (parSon (1, sOn), 1);
}
/** Allumer une sequence encore vide la compose : sinon le bouton s'allume et rien ne joue. */
void PluginProcessor::allumer (int seq, bool oui)
{
    if (seq == 1 && oui && motif().nb < 2)
        seconde();
    else
    {
        retenir();
        poser (parSon (seq, sOn), oui ? 1.0f : 0.0f);
    }
}
void PluginProcessor::revenir()
{
    Riff d;
    retenir();
    const auto avantLui = passe.size();
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        d = partage->depart;
        partage->mouv = partage->mouvDepart;
    }
    appliquer ([&d] (Riff& r) {
        const auto ec = algos::ecart (r, d);
        r = d;
        algos::propre (r);
        return Compte { Fait::retour, (uint8_t) juce::jmin (255, ec.plus + ec.moins), 0 };
    });
    while (passe.size() > avantLui) // un seul « annuler », avec les courbes
        passe.pop_back();
}

void PluginProcessor::allerA (int etape)
{
    avant = false;
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    if (etape < 0 || etape >= p.trajet.n)
        return;
    p.riff = p.trajet[etape].riff;
    p.mouv = p.trajet[etape].mouv;
    p.ici = etape;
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
    p.mouv = p.trajet[a ? p.ici - 1 : p.ici].mouv;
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
// Courbes

Mouvements PluginProcessor::mouvements() const
{
    const juce::SpinLock::ScopedLockType l (verrou);
    return partage->mouv;
}

void PluginProcessor::editerCourbes (const std::function<void (Mouvements&)>& f, bool debut)
{
    if (debut)
        retenir();
    auto m = mouvements();
    f (m);
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    p.mouv = m;
    if (const int i = avant.load() ? p.ici - 1 : p.ici; i >= 0 && i < p.trajet.n)
        p.trajet[i].mouv = m; // ce n'est pas une etape de l'evolution
    if (p.trajet.n < 2)
        p.mouvDepart = m;
    ++p.version;
}

float PluginProcessor::partCible (int cible) const
{
    if (! estCourbe (cible))
        return table()[(size_t) cible].versPart (valeur (cible));
    const juce::SpinLock::ScopedLockType l (verrou);
    return partage->mouv.c[(size_t) courbeDe (cible)].lire (reglageDe (cible));
}

int PluginProcessor::relier (int param, int courbe)
{
    if (! estCourbe (param) && (param < 0 || param >= nbPar || ! table()[(size_t) param].courbable()))
        return -1;
    const auto avantLui = mouvements();
    if (courbe < 0)
        courbe = avantLui.libre();
    if (courbe < 0 || (avantLui.lienDe (param) < 0 && avantLui.liens.n >= maxLiens))
        return -1;
    if (estCourbe (param) && (! avantLui.c[(size_t) courbeDe (param)].on || avantLui.boucle (courbe, courbeDe (param))))
        return -1;
    const float ici = partCible (param);
    editerCourbes ([param, courbe, ici] (Mouvements& m) {
        auto& c = m.c[(size_t) courbe];
        if (! c.on)
        {
            static constexpr int familles[] = { 1, 1, 12, 15 }; // des formes douces pour commencer
            const auto g = graineNeuve();
            naitre (c, familles[g % 4], (int) (g / 4) % 4, 32);
            c.amount = 0.5f; // de la marge des deux cotes
        }
        const int k = m.lienDe (param), vieille = k >= 0 ? m.liens[k].courbe : -1;
        if (k >= 0)
            m.liens.retirer (k);
        m.liens.push ({ (int16_t) param, (uint8_t) courbe, ici > 0.75f ? -1.0f : ici < 0.25f ? 0.0f : -0.5f, ici > 0.75f ? 0.0f : ici < 0.25f ? 1.0f : 0.5f });
        if (vieille >= 0 && m.combien (vieille) == 0) // elle ne pilote plus rien : la place se libere
            m.retirerCourbe (vieille);
    }, true);
    return courbe;
}

int PluginProcessor::nouvelleCourbe()
{
    const int c = mouvements().libre();
    if (c >= 0)
        editerCourbes ([c] (Mouvements& m) { naitre (m.c[(size_t) c], 1, 0, 32); m.c[(size_t) c].amount = 0.5f; }, true);
    return c;
}

/** Quoi : le reglage qui porte le mieux la source, pas encore pris. Comment : la forme et la longueur qui vont a la facon d'ecrire le motif. */
juce::String PluginProcessor::genererCourbe (int& courbe)
{
    using textes::u;
    courbe = -1;
    const auto m = mouvements();
    const auto r = motif();
    if (m.libre() < 0 || m.liens.n >= maxLiens)
        return u ("Les huit courbes sont prises : supprimes-en une d'abord.");
    Hasard h (graineNeuve());
    // Le son qui a le moins de courbes d'abord
    std::array<int, 2> deja {};
    for (const auto& l : m.liens)
        for (int s = 0; s < 2; ++s)
            deja[(size_t) s] += ! estCourbe (l.param) && table()[(size_t) l.param].groupe == (s == 0 ? Groupe::son1 : Groupe::son2);
    const auto joue2 = r.nb > 1 && valeur (parSon (1, sOn)) > 0.5f, joue1 = valeur (parSon (0, sOn)) > 0.5f;
    const int seq = joue2 && (! joue1 || deja[1] < deja[0]) ? 1 : 0;
    // Par endroits : elle va d'abord la ou rien ne bouge encore, et jamais sur un reglage qui ne s'entend pas
    struct Cible { int p; float poids, force; }; // force : part de l'amplitude habituelle
    struct Endroit { float poids; std::vector<Cible> l; };
    const auto vaut = [this] (int p) { return valeur (p); };
    const auto du = [seq] (int p) { return parSon (seq, p); };
    const auto sur = [&] (int inter, int sons) { return vaut (inter) > 0.5f && (juce::roundToInt (vaut (sons)) == (int) Sur::deux || juce::roundToInt (vaut (sons)) == seq); };
    const auto source = (Source) juce::jlimit (0, 4, juce::roundToInt (vaut (du (sSource))));
    std::vector<Endroit> ou;
    switch (source)
    {
        case Source::fm: ou.push_back ({ 3, { { du (sIndice), 3, 1 }, { du (sRetour), 1, 0.7f } } }); break;
        case Source::wavetable: ou.push_back ({ 3, { { du (sPosition), 3, 1 }, { du (sWarp), 1, 0.8f } } }); break;
        case Source::string: ou.push_back ({ 3, { { du (sPlace), 2, 1 }, { du (sDoigt), 1, 0.8f }, { du (sCaisse), 1, 0.8f }, { du (sMute), 1, 0.6f } } }); break;
        case Source::mallet: ou.push_back ({ 3, { { du (sDurete), 2, 1 }, { du (sClair), 2, 1 }, { du (sAnneau), 1, 0.7f }, { du (sTube), 1, 0.8f } } }); break;
        case Source::analog:
        case Source::nb:
            ou.push_back ({ 3, { { du (sOnde), 3, 1 }, { du (sSub), 1, 0.6f } } });
            if (vaut (du (sUnisson)) > 1.5f)
                ou.back().l.push_back ({ du (sDesaccord), 2, 0.7f });
            break;
    }
    if (vaut (du (sFiltreOn)) > 0.5f)
        ou.push_back ({ 3, { { du (sCut), 3, 1 }, { du (sRes), 1, 0.7f }, { du (sEnv), 1.5f, 0.7f }, { du (sDec), 1, 0.7f } } });
    ou.push_back ({ 2, { { du (sTenue), 2, 0.5f } } });
    if (source != Source::string && source != Source::mallet && vaut (du (sSustain)) > 0.02f)
        ou.back().l.push_back ({ du (sSustain), 1, 0.5f });
    if (vaut (du (sSatOn)) > 0.5f)
        ou.push_back ({ 1.5f, { { du (sDrive), 2, 0.7f }, { du (sChaud), 1, 0.8f } } });
    for (const int q : { sEq1, sEq2 })
        for (const int cloche : { q + 2, q + 4 }) // une cloche a plat ne s'entend pas
            if (vaut (du (q)) > 0.5f && std::abs (vaut (du (cloche + 1))) > 1)
                ou.push_back ({ 0.7f, { { du (cloche), 1, 0.5f } } });
    const auto avecMix = [&] (int mix, float poids, std::initializer_list<Cible> autres) { // Mix a zero : lui seul peut faire entendre l'effet
        ou.push_back ({ 2, { { mix, poids, 0.6f } } });
        if (vaut (mix) > 0.02f)
            ou.back().l.insert (ou.back().l.end(), autres);
    };
    if (vaut (fBypass) < 0.5f && vaut (fDosage) > 0.05f)
    {
        if (vaut (fReverb) > 0.5f)
        {
            ou.push_back ({ 2, { { seq == 0 ? fReverb1 : fReverb2, 3, 0.5f } } });
            if (vaut (seq == 0 ? fReverb1 : fReverb2) > 0.02f)
                ou.back().l.insert (ou.back().l.end(), { { fTaille, 1, 0.6f }, { fDuree, 1, 0.5f }, { fAigu, 1, 0.8f } });
        }
        if (vaut (fDelay) > 0.5f)
        {
            ou.push_back ({ 2, { { seq == 0 ? fDelay1 : fDelay2, 3, 0.5f } } });
            if (vaut (seq == 0 ? fDelay1 : fDelay2) > 0.02f)
                ou.back().l.insert (ou.back().l.end(), { { fFeedback, 1, 0.4f }, { fDelayTon, 1, 0.8f } });
        }
        if (sur (fConv, fConvSur))
            avecMix (fConvMix, 2, { { fConvTon, 2, 1 }, { fConvDecay, 1, 0.8f } });
        if (sur (fLarge, fLargeSur))
            avecMix (fLargeMix, 1, { { fLargeur, 2, 0.8f } });
        if (sur (fLofi, fLofiSur))
            avecMix (fLofiMix, 1, { { fUsure, 2, 0.6f }, { fWow, 1, 0.6f } });
    }
    const auto tirerUn = [&h] (const auto& l, const auto& poids) {
        float somme = 0;
        for (const auto& x : l)
            somme += poids (x);
        float x = (float) h() * somme;
        int k = -1;
        for (size_t i = 0; i < l.size(); ++i)
            if (const float w = poids (l[i]); w > 0 && (k < 0 || x >= 0))
            {
                k = (int) i;
                x -= w;
                if (x < 0)
                    break;
            }
        return k;
    };
    const auto libreLa = [&] (const Cible& c) { return m.lienDe (c.p) >= 0 || c.p == dernierTirage ? 0.0f : c.poids; };
    const auto choisir = [&] { return tirerUn (ou, [&] (const Endroit& x) {
        int prises = 0;
        bool reste = false;
        for (const auto& c : x.l)
        {
            prises += m.lienDe (c.p) >= 0;
            reste |= libreLa (c) > 0;
        }
        return reste ? x.poids / (float) (1 + 5 * prises) : 0.0f;
    }); };
    int endroit = choisir();
    if (endroit < 0 && std::exchange (dernierTirage, -1) >= 0) // il ne restait que le reglage du tirage d'avant
        endroit = choisir();
    if (endroit < 0)
        return u ("Tout ce qui compte dans ce son a déjà sa courbe.");
    const auto cible = ou[(size_t) endroit].l[(size_t) tirerUn (ou[(size_t) endroit].l, libreLa)];
    struct Facon { int fam, membre, pas; float amount; const char* dit; };
    static constexpr Facon facons[(size_t) Famille::nb] = {
        { 1, 0, 96, 0.5f, "une onde lente sur 6 mesures, plus longue que les deux boucles : elle ne retombe pas au même endroit" },
        { 1, 0, 64, 0.6f, "une montée et une descente sur 4 mesures, pour que la ligne s'ouvre et se referme" },
        { 12, 1, 64, 0.4f, "un mouvement doux sur 4 mesures, pour que deux accords pareils ne sonnent pas pareil" },
        { 1, 0, 32, 0.4f, "une onde sur 2 mesures, comme la phrase" },
        { 4, 0, 16, 0.7f, "un geste par mesure, rapide puis long : c'est le son qui fait la phrase" },
        { 12, 2, 48, 0.4f, "un mouvement sur 3 mesures, contre le rythme" },
        { 15, 1, 128, 0.5f, "une dérive sur 8 mesures : les notes ne changent pas, la couleur oui" },
        { 1, 0, 64, 0.35f, "une onde sur 4 mesures, le temps des trois cellules et de la réponse" },
        { 1, 1, 32, 0.3f, "un petit balancement sur 2 mesures, question puis réponse" },
    };
    const auto& f = facons[(size_t) r.fam];
    const int param = cible.p, c = m.libre();
    dernierTirage = param;
    const float ici = partCible (param), sens = h() < 0.25 ? -1.0f : 1.0f;
    const float bas = -juce::jmin (0.5f, ici), haut = juce::jmin (0.5f, 1 - ici); // elle ne bute jamais au bout de la course
    const auto graine = graineNeuve();
    editerCourbes ([&] (Mouvements& x) {
        auto& q = x.c[(size_t) c];
        naitre (q, f.fam, f.membre, f.pas);
        if (f.fam != 1 || (graine & 1) != 0)
            varier (q, f.fam == 1 ? 0.12f : 0.4f, graine);
        q.amount = f.amount * cible.force;
        x.liens.push ({ (int16_t) param, (uint8_t) c, sens > 0 ? bas : haut, sens > 0 ? haut : bas });
    }, true);
    courbe = c;
    const auto& d = table()[(size_t) param];
    return (placeSon (param).seq >= 0 ? d.nom.substring (2) + " du son " + juce::String (seq + 1) : d.nom) + " : " + u (f.dit) + ".";
}

void PluginProcessor::delier (int param)
{
    editerCourbes ([param] (Mouvements& m) { if (const int k = m.lienDe (param); k >= 0) m.retirerLien (k); }, true);
}

//----------------------------------------------------------------------------------------------------------------------
// Sons, effets, presets

namespace
{
/** Les reglages d'un bloc, l'interrupteur d'un effet ou d'un EQ en premier. */
std::vector<int> reglagesDe (int seq, int bloc)
{
    using P = PluginProcessor;
    static const std::vector<int> l[P::nbBlocs] = {
        [] { std::vector<int> x; for (int i = sSource; i <= sTube; ++i) x.push_back (i); x.push_back (sGlide); return x; }(),
        { sFiltre, sCut, sRes, sEnv, sDec, sAccent, sEnvAtt, sFiltreOn },
        { sEq1, sEq1Bas, sEq1F1, sEq1G1, sEq1F2, sEq1G2, sEq1Haut },
        { sSat, sDrive, sChaud, sGraves, sAttaque, sSatOn },
        { sEq2, sEq2Bas, sEq2F1, sEq2G1, sEq2F2, sEq2G2, sEq2Haut },
        { sComp, sForce, sPompe, sPompeDe, sMake, sNiveau, sCompOn },
        { fConv, fConvType, fConvTaille, fConvTon, fConvMix, fConvSur, fConvDecay, fConvAvance, fConvBas, fConvLargeur },
        { fLarge, fLargeType, fLargeur, fVitesse, fLargeMix, fLargeSur },
        { fLofi, fLofiType, fUsure, fWow, fLofiMix, fLofiSur },
        { fDelay, fDelayMode, fDelayTemps, fFeedback, fDelayTon, fDelayAge, fDelayDuck, fDelay1, fDelay2 },
        { fReverb, fRevType, fDuree, fAmorti, fTaille, fAvance, fBasse, fRevLargeur, fNage, fRevDuck, fReverb1, fReverb2, fAigu, fDiffusion, fGrave, fPremieres, fNageVite, fDuckFin },
        { fLimiter, fLimType, fPousse, fRendu, fLimMix, fOttTemps, fOttStyle, fOttEntree, fOttGrave, fOttMedium, fOttAigu },
        { sTenue, sAttaqueA, sSustain, sRelache },
    };
    auto x = l[bloc];
    if (P::estSon (bloc))
        for (auto& i : x)
            i = parSon (seq, i);
    return x;
}
/** Ce qu'un tirage ne touche pas : le niveau, et a qui l'effet s'applique. */
bool tenu (int i) noexcept
{
    const int p = placeSon (i).seq >= 0 ? placeSon (i).p : -1;
    return p == sNiveau || p == sMake || i == fConvSur || i == fLargeSur || i == fLofiSur || i == fRendu;
}
} // namespace

void PluginProcessor::cadenasser (int seq, int bloc, bool oui) noexcept
{
    const auto bit = 1u << placeCadenas (seq, bloc);
    if (oui)
        verrous |= bit;
    else
        verrous &= ~bit;
}

/** Part d'un son (ou d'une chaine) d'usine et le deplace : jamais un tirage tout au hasard. unPeu : part de ce qui est la. */
void PluginProcessor::tirer (Valeurs& x, int seq, int bloc, bool unPeu)
{
    auto& r = juce::Random::getSystemRandom();
    const auto l = reglagesDe (seq, bloc);
    if (bloc == bEq1 || bloc == bEq2)
    {
        const auto eq = [&x, &l] (size_t k) -> float& { return x[(size_t) l[k]]; };
        if (unPeu && eq (0) < 0.5f)
            return;
        eq (0) = 1;
        eq (1) = r.nextFloat() < 0.5f ? 20.0f : 40 + 140 * r.nextFloat();
        eq (2) = 120 * std::exp2 (2.5f * r.nextFloat());
        eq (3) = -7 + 10 * r.nextFloat();
        eq (4) = 900 * std::exp2 (2.6f * r.nextFloat());
        eq (5) = -4 + 9 * r.nextFloat();
        eq (6) = r.nextFloat() < 0.5f ? 20000.0f : 6000 + 9000 * r.nextFloat();
        return;
    }
    for (const int i : l)
    {
        const auto& d = table()[(size_t) i];
        if (! d.continu() || tenu (i))
            continue;
        const int p = placeSon (i).seq >= 0 ? placeSon (i).p : -1;
        if (p == sRelache && x[(size_t) i] > 2.99f) // une note qui finit seule le reste
            continue;
        const float pas = unPeu ? 0.07f : 0.12f;
        x[(size_t) i] = d.dePart (d.versPart (x[(size_t) i]) + (2 * r.nextFloat() - 1) * pas);
    }
}

void PluginProcessor::varierBloc (int seq, int bloc)
{
    if (bloc == bSource || bloc == bEnv) // on reste dans le type de son : la grille du bloc sert a en changer
    {
        varierReglages (seq, bloc);
        return;
    }
    retenir();
    auto& r = juce::Random::getSystemRandom();
    auto x = valeurs(), u = x;
    const auto l = reglagesDe (seq, bloc);
    if (estSon (bloc))
        usine::poserSon (u, seq, r.nextInt ((int) usine::sons().size()));
    else // une chaine ou cet effet est allume
        for (int essai = 0; essai < 60; ++essai)
        {
            usine::poserEffets (u, r.nextInt ((int) usine::effets().size()));
            if (u[(size_t) l[0]] > 0.5f)
                break;
        }
    for (const int i : l)
        x[(size_t) i] = u[(size_t) i];
    if (! estSon (bloc))
        x[(size_t) l[0]] = 1;
    tirer (x, seq, bloc, false);
    retouche (seq, bloc);
    poserTout (x);
}

/** Le son a change de peau : les noms d'avant ne veulent plus rien dire. */
void PluginProcessor::retouche (int seq, int bloc)
{
    affiches.preset = {};
    if (bloc < 0 ? seq >= 0 : estSon (bloc))
        affiches.son[(size_t) seq] = textes::u ("Son au hasard");
    else
        affiches.effets = textes::u ("Effets au hasard");
}

/** Les reglages continus seulement : la source, le filtre, l'instrument restent. Chacun part d'un son d'usine du meme type. */
void PluginProcessor::varierReglages (int seq, int bloc)
{
    retenir();
    auto& r = juce::Random::getSystemRandom();
    auto x = valeurs(), u = x;
    const auto pareil = [&] (int p) { return std::abs (u[(size_t) parSon (seq, p)] - x[(size_t) parSon (seq, p)]) < 0.5f; };
    std::vector<Valeurs> parents; // meme source, et meme facon de jouer
    for (int k = 0; k < (int) usine::sons().size(); ++k)
    {
        usine::poserSon (u, seq, k);
        if (pareil (sSource) && pareil (sPoly))
            parents.push_back (u);
    }
    for (const int b : { (int) bSource, (int) bEnv, (int) bFiltre, (int) bSat, (int) bComp })
    {
        if (bloc >= 0 ? b != bloc : cadenas (seq, b))
            continue;
        for (const int i : reglagesDe (seq, b))
        {
            const auto& d = table()[(size_t) i];
            const int p = placeSon (i).p;
            if (! d.continu() || tenu (i) || (p == sRelache && x[(size_t) i] > 2.99f) || (p == sSustain && x[(size_t) i] < 0.001f))
                continue;
            float vers = d.versPart (x[(size_t) i]);
            if (! parents.empty())
                vers += r.nextFloat() * (d.versPart (parents[(size_t) r.nextInt ((int) parents.size())][(size_t) i]) - vers);
            x[(size_t) i] = d.dePart (vers + (2 * r.nextFloat() - 1) * (p == sAttaqueA || p == sEnvAtt ? 0.06f : 0.16f));
        }
    }
    retouche (seq, -1);
    poserTout (x);
}

void PluginProcessor::varierSon (int seq, bool unPeu)
{
    retenir();
    auto& r = juce::Random::getSystemRandom();
    auto x = valeurs();
    static constexpr int blocsSon[] = { bSource, bFiltre, bEq1, bSat, bEq2, bComp, bEnv };
    if (! unPeu)
    {
        auto u = x;
        const auto src = x[(size_t) parSon (seq, sSource)];
        for (int essai = 0; essai < 20; ++essai) // le plus souvent, la meme famille de source
        {
            usine::poserSon (u, seq, r.nextInt ((int) usine::sons().size()));
            if (cadenas (seq, bSource) || essai > 12 ? std::abs (u[(size_t) parSon (seq, sSource)] - src) < 0.5f : r.nextFloat() < 0.35f)
                break;
        }
        for (const int b : blocsSon)
            if (! cadenas (seq, b))
                for (const int i : reglagesDe (seq, b))
                    x[(size_t) i] = u[(size_t) i];
        retouche (seq, -1);
    }
    for (const int b : blocsSon)
        if (! cadenas (seq, b) && (unPeu || (b != bEq1 && b != bEq2)))
            tirer (x, seq, b, unPeu);
    poserTout (x);
}

void PluginProcessor::varierEffets()
{
    retenir();
    auto& r = juce::Random::getSystemRandom();
    auto x = valeurs(), u = x;
    usine::poserEffets (u, r.nextInt ((int) usine::effets().size()));
    for (int b = bConv; b <= bLimiter; ++b)
        if (! cadenas (0, b))
        {
            for (const int i : reglagesDe (0, b))
                x[(size_t) i] = u[(size_t) i];
            tirer (x, 0, b, false);
        }
    retouche (-1, -1);
    poserTout (x);
}

void PluginProcessor::choisirSon (int seq, int rang)
{
    retenir();
    auto x = valeurs();
    rang = juce::jlimit (0, (int) usine::sons().size() - 1, rang);
    usine::poserSon (x, seq, rang);
    affiches.son[(size_t) seq] = textes::u (usine::sons()[(size_t) rang].nom);
    poserTout (x);
}

void PluginProcessor::choisirEffets (int rang)
{
    retenir();
    auto x = valeurs();
    rang = juce::jlimit (0, (int) usine::effets().size() - 1, rang);
    usine::poserEffets (x, rang);
    affiches.effets = textes::u (usine::effets()[(size_t) rang].nom);
    poserTout (x);
}

/** Un motif tout neuf, et ses courbes s'il en vient avec. */
void PluginProcessor::poserRiff (const Riff& r, const Mouvements* m)
{
    demandeMemoire = -1;
    avant = false;
    const juce::SpinLock::ScopedLockType l (verrou);
    auto& p = *partage;
    p.riff = p.depart = r;
    if (m != nullptr)
        p.mouv = *m;
    p.mouvDepart = p.mouv;
    p.trajet.n = 0;
    p.trajet.push ({ { Fait::depart, 0, 0 }, p.riff, p.mouv });
    p.ici = 0;
    ++p.version;
}

void PluginProcessor::choisirPreset (int rang)
{
    retenir();
    const auto& q = usine::presets()[(size_t) juce::jlimit (0, (int) usine::presets().size() - 1, rang)];
    auto x = valeurs();
    Riff r;
    auto m = std::make_unique<Mouvements>();
    usine::composer (q, x, r, *m);
    poserRiff (r, m.get());
    affiches = { textes::u (q.nom), textes::u (q.effets), { textes::u (q.son1), q.son2 != nullptr ? textes::u (q.son2) : juce::String() } };
    poserTout (x);
}

void PluginProcessor::copierSon (int de, int vers)
{
    retenir();
    auto x = valeurs();
    for (int k = sSource; k < finParSon; ++k)
        if (duSon (k))
            x[(size_t) parSon (vers, k)] = x[(size_t) parSon (de, k)];
    affiches.son[(size_t) vers] = affiches.son[(size_t) de];
    poserTout (x);
}

void PluginProcessor::echangerSons()
{
    retenir();
    auto x = valeurs();
    for (int k = sSource; k < finParSon; ++k)
        if (duSon (k))
            std::swap (x[(size_t) parSon (0, k)], x[(size_t) parSon (1, k)]);
    std::swap (affiches.son[0], affiches.son[1]);
    editerCourbes ([] (Mouvements& m) { // les courbes suivent leur son
        for (auto& l : m.liens)
        {
            if (const auto q = placeSon (l.param); q.seq >= 0 && duSon (q.p))
                l.param = (int16_t) parSon (1 - q.seq, q.p);
        }
    }, false);
    poserTout (x);
}

juce::String PluginProcessor::texteSon (int seq) const
{
    return ecrire (valeurs(), { seq == 0 ? Groupe::son1 : Groupe::son2 }, "s" + juce::String (seq + 1) + "_");
}
juce::String PluginProcessor::texteEffets() const { return ecrire (valeurs(), { Groupe::effets }); }
juce::String PluginProcessor::texteComplet() const
{
    return ecrire (valeurs(), { Groupe::motif, Groupe::son1, Groupe::son2, Groupe::effets, Groupe::courbes }) + "\n" + ecrire (motif()) + "\n" + ecrire (mouvements());
}

void PluginProcessor::poserTexteSon (int seq, const juce::String& t, const juce::String& nom)
{
    retenir();
    auto x = valeurs();
    usine::lireSon (t, x, seq);
    affiches.son[(size_t) seq] = nom;
    poserTout (x);
}
void PluginProcessor::poserTexteEffets (const juce::String& t, const juce::String& nom)
{
    retenir();
    auto x = valeurs();
    for (int i = fConvDecay; i <= fOttAigu; ++i) // un texte d'avant la 0.3 ne les dit pas
        x[(size_t) i] = table()[(size_t) i].defaut;
    lire (t, x);
    affiches.effets = nom;
    poserTout (x);
}
void PluginProcessor::poserTexteMotif (const juce::String& t)
{
    Riff r;
    if (! lire (t, r))
        return;
    retenir();
    poserRiff (r, nullptr);
}
bool PluginProcessor::poserTexteComplet (const juce::String& t, const juce::String& nom)
{
    const auto l = juce::StringArray::fromLines (t);
    Riff r;
    if (l.size() < 3 || ! lire (l[1], r))
        return false;
    retenir();
    auto x = valeurs();
    for (size_t i = xSon; i < x.size(); ++i)
        if (table()[i].memoire())
            x[i] = table()[i].defaut;
    lire (l[0], x);
    if (! l[0].contains ("s1_sustain="))
        for (int q = 0; q < 2; ++q)
            enveloppeDe (x, q);
    auto m = std::make_unique<Mouvements>();
    lire (l[2], x, *m);
    poserRiff (r, m.get());
    affiches = { nom, {}, {} };
    poserTout (x);
    return true;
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
        m.mouv = x.mouv;
        m.valeurs = x.valeurs;
        if (neuve)
            m.couleur = (int) x.riff.fam % droz::ui::colours::nbCouleursMemoire;
    }
    if (neuve || noms[(size_t) i].isEmpty())
        noms[(size_t) i] = textes::u (textes::famille (x.riff.fam).nom);
    nomsDe[(size_t) i] = affiches;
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
    auto x = valeurs();
    {
        const juce::SpinLock::ScopedLockType l (verrou);
        auto& p = *partage;
        const auto& m = p.memoires[(size_t) i];
        if (rappele (Groupe::motif, x))
            p.riff = p.depart = m.riff;
        if (rappele (Groupe::courbes, x))
            p.mouv = p.mouvDepart = m.mouv;
        for (size_t k = 0; k < x.size(); ++k)
            if (table()[k].memoire() && rappele (table()[k].groupe, x))
                x[k] = m.valeurs[k];
        p.trajet.n = 0;
        p.trajet.push ({ { Fait::memoire, (uint8_t) (i + 1), 0 }, p.riff, p.mouv });
        p.ici = 0;
        ++p.version;
    }
    poserTout (x);
    nommerRappel (i);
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
Riff PluginProcessor::riffMemoire (int i) const
{
    const juce::SpinLock::ScopedLockType l (verrou);
    return partage->memoires[(size_t) i].riff;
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
        case C::freeze: poser (lFiger, valeur (lFiger) > 0.5f ? 0.0f : 1.0f); break;
        case C::aucune: break;
    }
}

/** Une memoire tombee dans l'audio : ses reglages entrent dans les parametres. */
void PluginProcessor::poserTombee()
{
    if (const int i = tombee.exchange (-1); i >= 0)
    {
        Valeurs x;
        {
            const juce::SpinLock::ScopedLockType l (verrou);
            x = partage->memoires[(size_t) i].valeurs;
        }
        const auto ici = valeurs();
        for (int k = 0; k < nbPar; ++k)
            if (rappele (table()[(size_t) k].groupe, ici))
                poser (k, x[(size_t) k]);
        nommerRappel (i);
        if (tombee.load() < 0)
            force.store (false, std::memory_order_release);
    }
}

/** Le nom du preset, des sons et des effets suit la memoire, selon ce qu'elle rappelle. */
void PluginProcessor::nommerRappel (int i)
{
    const auto& n = nomsDe[(size_t) i];
    const bool sons = valeur (lSons) > 0.5f, fx = valeur (lEffets) > 0.5f;
    if (sons)
        affiches.son = n.son;
    if (fx)
        affiches.effets = n.effets;
    affiches.preset = sons && fx && valeur (lMotif) > 0.5f ? n.preset : juce::String();
}

//======================================================================================================================
// Joue avec

std::vector<PluginProcessor::Voisin> PluginProcessor::synthes() const
{
    std::array<Voisins::Present, 32> p;
    const int n = voisins.lire (p, juce::Time::getMillisecondCounter());
    std::vector<Voisin> l;
    char nom[droz::boson::tailleNomPiste];
    for (int i = 0; i < n; ++i)
    {
        using S = droz::boson::Source;
        const auto s = p[(size_t) i].source;
        if (s != S::orbiter && s != S::riff) // ceux qui annoncent leurs notes
            continue;
        const bool lu = pistes.lire (p[(size_t) i].instance, nom);
        l.push_back ({ p[(size_t) i].instance, s, lu ? juce::String::fromUTF8 (nom) : juce::String (droz::boson::nomSource (s)) });
    }
    std::sort (l.begin(), l.end(), [] (const Voisin& a, const Voisin& b) { return a.nom == b.nom ? a.instance < b.instance : a.nom.compareNatural (b.nom) < 0; });
    return l;
}
bool PluginProcessor::batterieLa() const
{
    std::array<Voisins::Present, 32> p;
    const int n = voisins.lire (p, juce::Time::getMillisecondCounter());
    return std::any_of (p.begin(), p.begin() + n, [] (const Voisins::Present& x) { return Voisins::batterie (x.source); });
}
juce::String PluginProcessor::nomAvec (int seq) const
{
    const int a = juce::jlimit (0, 6, juce::roundToInt (valeur (iAvec + seq)));
    return a == (int) Avec::synthe && pisteAvec[(size_t) seq].isNotEmpty() ? pisteAvec[(size_t) seq] : table()[(size_t) (iAvec + seq)].choix[a];
}
void PluginProcessor::jouerAvec (int seq, Avec a, const juce::String& piste, uint64_t qui)
{
    voulu[(size_t) seq] = (uint32_t) (qui & 0xffffffu);
    pisteAvec[(size_t) seq] = a == Avec::synthe ? piste.substring (0, 63) : juce::String();
    poser (iAvec + seq, (float) a);
    compteurVoisins = 0;
    suivreVoisins();
}

/** Le lien, tel que l'autre doit l'afficher. Sans partenaire en vue, rien ne part. */
void PluginProcessor::envoyerLien (int seq, int avec, int relation, bool lAutre)
{
    using namespace droz::boson;
    auto& l = lies[(size_t) seq];
    LienMiroir m;
    m.source = (uint32_t) (instance & 0xffffffu);
    m.dest = l.partenaire;
    m.partSource = seq == 0 ? Partie::voix1 : Partie::voix2;
    static constexpr Partie parts[] = { Partie::tout, Partie::kick, Partie::snare, Partie::hats, Partie::percs, Partie::tout, Partie::tout };
    m.partDest = avec == (int) Avec::synthe ? l.part : parts[juce::jlimit (0, 6, avec)];
    m.relation = relation < 0 ? Relation::ignore : (Relation) (relation + 1);
    m.destAdapte = lAutre;
    m.numero = ++l.numero;
    boson.envoyer (lienMiroir (droz::boson::Source::riff, m));
}

/** Trente fois par seconde : les liens regles ici partent, ceux regles en face arrivent ; une fois par seconde, qui est la. */
void PluginProcessor::suivreVoisins()
{
    using namespace droz::boson;
    if (--compteurVoisins <= 0)
    {
        compteurVoisins = 30;
        const auto la = synthes();
        std::array<Voisins::Present, 32> p;
        const int n = voisins.lire (p, juce::Time::getMillisecondCounter());
        uint32_t machine = 0;
        for (int i = 0; i < n; ++i)
            if (Voisins::batterie (p[(size_t) i].source) && (machine == 0 || p[(size_t) i].source == droz::boson::Source::drumMachine))
                machine = (uint32_t) (p[(size_t) i].instance & 0xffffffu);
        const auto present = [&] (uint32_t x) {
            return x != 0 && std::any_of (p.begin(), p.begin() + n, [x] (const Voisins::Present& q) { return (uint32_t) (q.instance & 0xffffffu) == x; });
        };
        for (size_t s = 0; s < 2; ++s)
        {
            const int a = juce::roundToInt (valeur (iAvec + (int) s));
            auto& l = lies[s];
            const bool pose = l.avec == a && l.piste == pisteAvec[s] && (voulu[s] == 0 || l.partenaire == 0 || voulu[s] == l.partenaire); // sinon : d'abord prevenir l'ancien
            uint32_t qui = 0;
            if (a == (int) Avec::synthe)
            {
                // celui qu'on connait, meme si sa piste change de nom ; sinon celui du menu ; sinon le nom, apres avoir rouvert le projet
                const uint32_t connu = pose && present (l.partenaire) ? l.partenaire : present (voulu[s]) ? voulu[s] : 0;
                for (const auto& x : la)
                    if (const auto c = (uint32_t) (x.instance & 0xffffffu); connu != 0 ? c == connu : x.nom == pisteAvec[s] || pisteAvec[s].isEmpty())
                    {
                        qui = c;
                        if (pose)
                            l.piste = pisteAvec[s] = x.nom.substring (0, 63);
                        break;
                    }
            }
            voisins.cible[s] = qui;
            if (a != 0 && pose && ! (a != (int) Avec::synthe && present (l.partenaire)))
                l.partenaire = a == (int) Avec::synthe ? qui : machine;
        }
    }
    Voisins::Recu r;
    while (voisins.prendre (r))
    {
        if (r.lien.partDest != Partie::tout && r.lien.partDest != Partie::voix1 && r.lien.partDest != Partie::voix2)
            continue;
        const bool tambour = Voisins::batterie (r.source);
        static constexpr Avec de[] = { Avec::batterie, Avec::kick, Avec::snare, Avec::hats, Avec::percs, Avec::batterie, Avec::batterie };
        const auto lie = [&] (int i, bool sur) { // notre sequence i est-elle deja liee a cette partie de l'autre ? sur : il l'a dit
            const auto& x = lies[(size_t) i];
            return x.avec != 0 && x.partenaire == r.lien.source
                   && (tambour ? x.avec == (int) de[(size_t) r.lien.partSource] : x.part == r.lien.partSource || (! sur && (x.part == Partie::tout || r.lien.partSource == Partie::tout)));
        };
        int s = r.lien.partDest == Partie::voix2 ? 1 : 0;
        if (r.lien.partDest == Partie::tout) // il ne sait pas laquelle : celle qui est deja liee a lui, sinon une libre
            s = lie (0, true) ? 0 : lie (1, true) ? 1 : lie (0, false) ? 0 : lie (1, false) ? 1 : r.lien.relation == Relation::ignore ? -1 : lies[0].avec != 0 && lies[1].avec == 0 && motif().nb > 1 ? 1 : 0;
        if (s < 0)
            continue;
        auto& l = lies[(size_t) s];
        const bool meme = l.partenaire == r.lien.source && (l.avec == 0 ? l.part == r.lien.partSource : lie (s, false)); // chaque lien a sa suite de numeros
        if (meme && ! plusRecent (r.lien.numero, l.numero) && ! (r.lien.numero == l.numero && r.lien.source > (uint32_t) (instance & 0xffffffu)))
            continue;
        if (r.lien.relation == Relation::ignore)
        {
            if (! meme)
                continue;
            l.avec = 0;
        }
        else
        {
            if (! meme && l.avec != 0 && l.partenaire != 0) // l'ancien ne joue plus avec nous
                envoyerLien (s, l.avec, -1, false);
            if (tambour)
            {
                l.avec = (int) de[(size_t) r.lien.partSource];
                l.piste = {};
            }
            else
            {
                l.avec = (int) Avec::synthe;
                l.piste = nomSource (r.source);
                for (const auto& x : synthes())
                    if ((uint32_t) (x.instance & 0xffffffu) == r.lien.source)
                        l.piste = x.nom;
            }
            l.relation = (int) r.lien.relation - 1;
            l.adapte = r.lien.destAdapte ? 0 : 1;
        }
        l.numero = r.lien.numero;
        l.partenaire = r.lien.source;
        l.part = tambour ? Partie::tout : r.lien.partSource;
        l.aEnvoyer = false;
        voulu[(size_t) s] = 0;
        pisteAvec[(size_t) s] = l.piste;
        poser (iAvec + s, (float) l.avec);
        poser (iRelation + s, (float) l.relation);
        poser (iAdapte + s, (float) l.adapte);
        compteurVoisins = 0;
    }
    for (int s = 0; s < 2; ++s)
    {
        auto& l = lies[(size_t) s];
        const int a = juce::roundToInt (valeur (iAvec + s)), q = juce::roundToInt (valeur (iRelation + s)), d = juce::roundToInt (valeur (iAdapte + s));
        const bool autre = a != l.avec || l.piste != pisteAvec[(size_t) s] || (a == (int) Avec::synthe && voulu[(size_t) s] != 0 && l.partenaire != 0 && voulu[(size_t) s] != l.partenaire);
        if (autre || q != l.relation || d != l.adapte)
        {
            if (autre && l.avec != 0 && l.partenaire != 0) // l'ancien ne joue plus avec nous
                envoyerLien (s, l.avec, -1, false);
            if (autre)
            {
                l.partenaire = 0;
                l.part = Partie::tout;
                compteurVoisins = 0; // on cherche le nouveau au prochain tour
            }
            l.avec = a;
            l.relation = q;
            l.adapte = d;
            l.piste = pisteAvec[(size_t) s];
            l.aEnvoyer = a != 0;
        }
        if (l.aEnvoyer && l.partenaire != 0)
        {
            l.aEnvoyer = false;
            envoyerLien (s, a, q, d != 0);
        }
    }
}

void PluginProcessor::timerCallback()
{
    suivreVoisins();
    poserTombee();
    if (const int g = demandeGarde.exchange (-1); g >= 0)
        rangerMemoire (g);
    for (const uint32_t fin = ecritRecue.load(); luRecue != fin; ++luRecue)
        if (const int c = recues[luRecue % recues.size()].exchange (-1); c >= 0)
            ecrireNote (c >> 8, c & 0xff);
    if (gestesAOter.exchange (false))
        for (int g : { lDelayThrow, lReverbThrow, lStutter, lNoyau, lMute })
            poser (g, 0);
    for (const uint32_t fin = ecritGeste.load(); luGeste != fin; ++luGeste)
        if (const int note = gestes[luGeste % gestes.size()].exchange (-1); note >= 0)
            commande (note);
}

/** Une note du clavier entre dans le noyau : au pas entendu, ou l'une apres l'autre quand rien ne joue. */
void PluginProcessor::ecrireNote (int pas, int note)
{
    const int seq = juce::jlimit (0, 1, juce::roundToInt (valeur (gClavier)));
    const auto r0 = motif();
    if (seq >= r0.nb)
        return;
    const auto maintenant = juce::Time::getMillisecondCounter();
    const int len = r0.v[(size_t) seq].len;
    const bool arret = pas == 0xff;
    if (arret)
    {
        if (maintenant - derniereNote > 70) // sinon : le meme accord
            curseurClavier = (curseurClavier + 2) % len;
        pas = curseurClavier;
    }
    pas = juce::jlimit (0, len - 1, pas);
    int m = note; // la hauteur du motif qui s'entend comme cette note
    const int la = hauteurEntendue (note, seq);
    m += note - la;
    for (int d = 0; d < 4; ++d)
        if (hauteurEntendue (m + d, seq) == note || hauteurEntendue (m - d, seq) == note)
        {
            m = hauteurEntendue (m + d, seq) == note ? m + d : m - d;
            break;
        }
    m = juce::jlimit (12, 108, m);
    editer ([&] (Riff& r) {
        auto& w = r.v[(size_t) seq];
        int i = w.indice (pas);
        if (i >= 0 && maintenant - derniereNote <= 70)
        {
            auto& n = w.notes[i];
            if (n.nbm < maxVoix && std::find (n.m.begin(), n.m.begin() + n.nbm, (int8_t) m) == n.m.begin() + n.nbm)
            {
                n.m[n.nbm++] = (int8_t) m;
                std::sort (n.m.begin(), n.m.begin() + n.nbm);
            }
            return;
        }
        if (i >= 0)
            w.notes.retirer (i);
        Note n;
        n.p = (uint8_t) pas;
        n.m[0] = (int8_t) m;
        n.n = 1;
        w.notes.push (n);
    }, maintenant - derniereNote > 3000);
    derniereNote = maintenant;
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
    state.setProperty ("cadenas", (int) verrous.load(), nullptr);
    state.setProperty ("nom_preset", affiches.preset, nullptr);
    state.setProperty ("nom_effets", affiches.effets, nullptr);
    state.setProperty ("nom_son1", affiches.son[0], nullptr);
    state.setProperty ("nom_son2", affiches.son[1], nullptr);
    state.setProperty ("courbes", ecrire (p->mouv), nullptr);
    state.setProperty ("courbes_depart", ecrire (p->mouvDepart), nullptr);
    state.setProperty ("riff", ecrire (p->riff), nullptr);
    state.setProperty ("depart", ecrire (p->depart), nullptr);
    state.setProperty ("graine", (int) p->graine, nullptr);
    for (int i = 0; i < 2; ++i)
    {
        state.setProperty (i == 0 ? "piste_avec_1" : "piste_avec_2", pisteAvec[(size_t) i], nullptr);
        state.setProperty (i == 0 ? "lien_numero_1" : "lien_numero_2", (int) lies[(size_t) i].numero, nullptr);
        state.setProperty (i == 0 ? "lien_part_1" : "lien_part_2", (int) lies[(size_t) i].part, nullptr);
    }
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
        const auto& nd = nomsDe[(size_t) i];
        c.setProperty ("nom_preset", nd.preset, nullptr);
        c.setProperty ("nom_effets", nd.effets, nullptr);
        c.setProperty ("nom_son1", nd.son[0], nullptr);
        c.setProperty ("nom_son2", nd.son[1], nullptr);
        c.setProperty ("couleur", m.couleur, nullptr);
        c.setProperty ("riff", ecrire (m.riff), nullptr);
        c.setProperty ("courbes", ecrire (m.mouv), nullptr);
        c.setProperty ("reglages", ecrire (m.valeurs, { Groupe::motif, Groupe::son1, Groupe::son2, Groupe::effets, Groupe::courbes }), nullptr);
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
    if ((int) state.getProperty ("version_etat", 1) < 2) // un projet de la 0.1 : le motif et la tonalite restent, la synthese repart de zero
    {
        static const juce::StringArray gardes { "tonalite", "mode", "transposition", "suivre", "volume" };
        for (int q = state.getNumChildren() - 1; q >= 0; --q)
            if (state.getChild (q).hasType ("MEMOIRE") || ! gardes.contains (state.getChild (q).getProperty ("id").toString()))
                state.removeChild (q, nullptr);
    }
    editorWidth = juce::jlimit (896, 2560, (int) state.getProperty ("largeur", 1280));
    editorHeight = juce::jlimit (574, 1640, (int) state.getProperty ("hauteur", 820));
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
    Valeurs lues; // les potards du projet : un vieux lien se lit autour d'eux
    for (size_t k = 0; k < lues.size(); ++k)
        lues[k] = (float) state.getChildWithProperty ("id", table()[k].id).getProperty ("value", table()[k].defaut);
    lire (state.getProperty ("courbes").toString(), lues, p->mouv);
    lire (state.getProperty ("courbes_depart").toString(), lues, p->mouvDepart);
    p->trajet.n = 0;
    p->trajet.push ({ { Fait::depart, 0, 0 }, p->riff, p->mouv });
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
            nomsDe[(size_t) i] = { c.getProperty ("nom_preset").toString(), c.getProperty ("nom_effets").toString(), { c.getProperty ("nom_son1").toString(), c.getProperty ("nom_son2").toString() } };
            for (size_t k = 0; k < m.valeurs.size(); ++k)
                m.valeurs[k] = table()[k].defaut;
            lire (c.getProperty ("reglages").toString(), m.valeurs);
            if (! c.getProperty ("reglages").toString().contains ("s1_sustain="))
                for (int q2 = 0; q2 < 2; ++q2)
                    enveloppeDe (m.valeurs, q2);
            lire (c.getProperty ("courbes").toString(), m.valeurs, m.mouv);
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
    verrous = (uint32_t) (int) state.getProperty ("cadenas", 0);
    affiches = { state.getProperty ("nom_preset").toString(), state.getProperty ("nom_effets").toString(),
                 { state.getProperty ("nom_son1").toString(), state.getProperty ("nom_son2").toString() } };
    passe.clear();
    futur.clear();
    avant = false;
    // Un projet de la 0.2 n'a pas d'enveloppe : celle qui sonne comme avant
    if (! state.getChildWithProperty ("id", table()[(size_t) parSon (0, sSustain)].id).isValid())
        for (int q = 0; q < 2; ++q)
        {
            enveloppeDe (lues, q);
            for (const int k : { (int) sSustain, (int) sRelache })
            {
                juce::ValueTree c ("PARAM");
                c.setProperty ("id", table()[(size_t) parSon (q, k)].id, nullptr);
                c.setProperty ("value", lues[(size_t) parSon (q, k)], nullptr);
                state.appendChild (c, nullptr);
            }
        }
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
    for (int i = 0; i < 2; ++i) // un lien du projet n'est pas un geste : rien a annoncer
    {
        auto& l = lies[(size_t) i];
        const auto vieux = l;
        l = {};
        voulu[(size_t) i] = 0;
        l.part = (droz::boson::Partie) juce::jlimit (0, 6, (int) state.getProperty (i == 0 ? "lien_part_1" : "lien_part_2", 0));
        pisteAvec[(size_t) i] = l.piste = state.getProperty (i == 0 ? "piste_avec_1" : "piste_avec_2").toString().substring (0, 63);
        l.numero = vieux.numero != 0 ? vieux.numero : (uint8_t) (int) state.getProperty (i == 0 ? "lien_numero_1" : "lien_numero_2", 0); // jamais en arriere
        l.avec = juce::roundToInt (valeur (iAvec + i));
        l.relation = juce::roundToInt (valeur (iRelation + i));
        l.adapte = juce::roundToInt (valeur (iAdapte + i));
    }
    gestesAOter = true; // des gestes a tenir : relaches juste apres l'ouverture, jamais colles
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PluginProcessor(); }
