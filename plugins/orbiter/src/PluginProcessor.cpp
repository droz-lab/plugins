#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Base.h"

#include <cmath>

namespace
{
constexpr int stateVersion = 1;
constexpr uint8_t sourceGenerator = 6; // droz::boson::Source : valeur suivante libre (nom ajoute par la PR commun)

uint64_t fnv (uint64_t h, const void* p, size_t n) noexcept
{
    const auto* c = static_cast<const unsigned char*> (p);
    for (size_t i = 0; i < n; ++i)
        h = (h ^ c[i]) * 0x100000001B3ull;
    return h;
}
template <typename T>
uint64_t mel (uint64_t h, T v) noexcept { return fnv (h, &v, sizeof (T)); }

uint64_t cleHarmonie (const gen::Harmonie& h) noexcept
{
    uint64_t k = 0xCBF29CE484222325ull;
    k = mel (k, h.tonique);
    k = mel (k, h.transposition);
    k = mel (k, h.rangGamme);
    k = mel (k, h.nbCases);
    k = mel (k, h.cycle);
    for (int i = 0; i < h.nbCases; ++i)
    {
        const auto& c = h.cases[(size_t) i];
        k = mel (k, c.accord.degre);
        k = mel (k, c.accord.alteration);
        k = mel (k, c.accord.qualite);
        k = mel (k, c.accord.ajouts);
        k = mel (k, c.debut);
        k = mel (k, c.duree);
    }
    return k;
}

// Meme horloge que Cosmogony pour le pouls du meneur (millisecondes depuis le demarrage, +1 pour ne jamais valoir 0).
// Avec currentTimeMillis (date), meneurVivant etait toujours faux : Orbiter ne voyait jamais Cosmogony.
uint64_t maintenantMs() noexcept { return (uint64_t) juce::Time::getMillisecondCounter() + 1; }
} // namespace

//==============================================================================
struct PluginProcessor::Atelier final : public juce::Thread
{
    explicit Atelier (PluginProcessor& p) : juce::Thread ("Droz Orbiter atelier"), owner (p) {}
    void run() override
    {
        while (! threadShouldExit())
        {
            owner.travailler();
            wait (20);
        }
    }
    PluginProcessor& owner;
};

//==============================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    pRole = apvts.getRawParameterValue ("role");
    pMoteur = apvts.getRawParameterValue ("moteur");
    pJeu = apvts.getRawParameterValue ("jeu");
    pVie = apvts.getRawParameterValue ("vie");
    pOctave = apvts.getRawParameterValue ("octave");
    pEnergieSource = apvts.getRawParameterValue ("energie_source");
    pEnergieFixe = apvts.getRawParameterValue ("energie_fixe");
    pStyle = apvts.getRawParameterValue ("style");
    pQuantif = apvts.getRawParameterValue ("quantif");
    pFreeze = apvts.getRawParameterValue ("freeze");
    pFreezeMesures = apvts.getRawParameterValue ("freeze_mesures");
    pBus = apvts.getRawParameterValue ("bus");
    pCanal = apvts.getRawParameterValue ("canal");
    pCanalCmd = apvts.getRawParameterValue ("canal_cmd");
    pEcoute = apvts.getRawParameterValue ("ecoute");

    instance = juce::Random::getSystemRandom().nextInt64() & 0xffffffffffffull;
    graine = (uint64_t) instance ^ 0x5EEDull;
    curseurEvenements = boson.teteActuelle();
    travailler(); // une premiere partie tout de suite (la fenetre et la capture la montrent)
    atelier = std::make_unique<Atelier> (*this);
    atelier->startThread (juce::Thread::Priority::low);
}

PluginProcessor::~PluginProcessor()
{
    atelier->stopThread (2000);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    const auto fr = [] (const char* s) { return juce::String::fromUTF8 (s); };
    // Identifiants stables a vie apres la premiere sortie (CLAUDE.md).
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "role", 1 }, fr ("Rôle"),
                                                         juce::StringArray { "Sub", "Basse", "Drone", "Pad", "Accords", fr ("Arpège"), "Lead", "Contrechant" }, 1));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "moteur", 1 }, "Moteur", juce::StringArray { "Compost", "Markov" }, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "jeu", 1 }, "Jeu", 0, 24, 4));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "vie", 1 }, "Vie", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 40.0f,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "octave", 1 }, "Octave", -3, 3, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "energie_source", 1 }, fr ("Énergie"),
                                                         juce::StringArray { "Bus", fr ("Générale"), "Fixe" }, 0));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "energie_fixe", 1 }, fr ("Énergie fixe"),
                                                        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 60.0f,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "Style",
                                                         juce::StringArray { "Suit Cosmogony", "Ambient", "Dub techno", "Tech", "Dubstep", "IDM", "Folktronica" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "quantif", 1 }, "Quantif",
                                                         juce::StringArray { "Temps", "Mesure", "Fin de grille" }, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "freeze", 1 }, "Freeze", false));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "freeze_mesures", 1 }, "Freeze mesures", 1, 4, 1));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "bus", 1 }, "Bus suivi", 0, 8, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "canal", 1 }, "Canal MIDI", 1, 16, 1));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "canal_cmd", 1 }, "Canal des commandes", 1, 16, 16));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "ecoute", 1 }, fr ("Écoute"), false));
    return l;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    for (auto& a : actives)
        a = {};
    for (auto& v : voix)
        v = {};
    jouait = false;
    dernierPpq = -1.0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::demander (Geste g) noexcept
{
    gestes.fetch_or (1u << (int) g);
}

void PluginProcessor::appliquerNote (int note) noexcept
{
    switch (note)
    {
        case 48: demander (Geste::regenerer); break;
        case 49: demander (Geste::muter); break;
        case 50: demander (Geste::revenir); break;
        case 51:
            if (auto* p = apvts.getParameter ("freeze"))
                p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
            break;
        case 53: demander (Geste::garder); break;
        case 54:
        case 55:
            if (auto* p = apvts.getParameter ("octave"))
            {
                const int o = juce::jlimit (-3, 3, (int) pOctave->load() + (note == 55 ? 1 : -1));
                p->setValueNotifyingHost (p->convertTo0to1 ((float) o));
            }
            break;
        default: break;
    }
}

//==============================================================================
void PluginProcessor::composerMaintenant()
{
    travailler();
}

void PluginProcessor::travailler()
{
    static juce::CriticalSection verrouAtelier;
    const juce::ScopedLock sl (verrouAtelier);

    const auto role = (gen::Role) juce::jlimit (0, gen::nbRoles - 1, (int) pRole->load());
    const int jeu = (int) pJeu->load() % std::max<int> (1, (int) gen::jeux (role).size());
    const auto moteur = (gen::Moteur) (int) pMoteur->load();
    const auto style = (gen::Style) juce::jlimit (0, gen::nbStyles - 1, (int) pStyle->load());

    // Gestes
    const uint32_t g = gestes.exchange (0);
    if (g & (1u << (int) Geste::regenerer))
    {
        historique.push_back ({ graine.load(), mutation.load() });
        graine = gen::hacher (graine.load() + 0x9E37ull);
        mutation = 0;
    }
    if (g & (1u << (int) Geste::muter))
    {
        historique.push_back ({ graine.load(), mutation.load() });
        mutation = mutation.load() + 1;
    }
    if ((g & (1u << (int) Geste::revenir)) && ! historique.empty())
    {
        graine = historique.back().first;
        mutation = historique.back().second;
        historique.pop_back();
    }
    while (historique.size() > 10)
        historique.erase (historique.begin());
    if (g & (1u << (int) Geste::garder))
        { const juce::SpinLock::ScopedLockType lm (verrouVue); message = juce::String::fromUTF8 ("Garder : les mémoires arrivent avec la 0.3."); }

    // Boson
    droz::boson::Etat etat {};
    droz::boson::Jeu jeuBoson {};
    const bool relie = boson.meneurVivant (maintenantMs()) && boson.lire (etat);
    const bool jeuOk = relie && bosonJeu.lire (jeuBoson);
    const gen::Harmonie harmonie = relie ? gen::harmonieDe (etat, jeuOk ? &jeuBoson : nullptr) : gen::harmonieLocale();
    int bus = (int) pBus->load();
    bus = bus <= 0 ? gen::busDefaut (role) : bus - 1;
    const int source = (int) pEnergieSource->load();
    float energie = pEnergieFixe->load() / 100.0f;
    if (relie && source == 0)
        energie = etat.energieBus[(size_t) juce::jlimit (0, droz::boson::nbBus - 1, bus)];
    else if (relie && source == 1)
        energie = etat.energie;
    const auto drop = relie ? etat.drop : droz::boson::PhaseDrop::aucun;
    const int styleCompost = jeuOk && jeuBoson.styleCompost != droz::boson::aucunRang ? (int) jeuBoson.styleCompost : -1;

    // Idee : recomposee seulement si ce qui l'ecrit change (une nouvelle grille la re-realise, sans la recomposer)
    const int mesures = std::max (1, (int) std::ceil (harmonie.cycle / 4.0 - 1.0e-9));
    uint64_t k = 0xCBF29CE484222325ull;
    k = mel (k, (int) role);
    k = mel (k, jeu);
    k = mel (k, (int) moteur);
    k = mel (k, (int) style);
    k = mel (k, styleCompost);
    k = mel (k, graine.load());
    k = mel (k, mutation.load());
    k = mel (k, mesures);
    bool ideeNeuve = false;
    if (k != cleIdee)
    {
        cleIdee = k;
        gen::Demande d;
        d.role = role;
        d.jeu = jeu;
        d.style = style;
        d.styleCosmogony = styleCompost;
        const bool poly = ! gen::monophonique (role);
        d.graine = (poly && mutation.load() > 0) ? gen::hacher (graine.load() ^ mutation.load()) : graine.load();
        d.harmonie = harmonie;
        gen::Idee nouvelle;
        {
            const gen::LocaleC localeC;
            nouvelle = gen::composer (gen::base(), d);
        }
        if (nouvelle)
        {
            if (! poly && (moteur == gen::Moteur::markov || mutation.load() > 0))
                gen::markov (nouvelle, gen::hacher (graine.load() + 31ull * mutation.load()));
            idee = std::move (nouvelle);
            { const juce::SpinLock::ScopedLockType lm (verrouVue); message = {}; }
            ideeNeuve = true;
        }
        else
            { const juce::SpinLock::ScopedLockType lm (verrouVue); message = juce::String::fromUTF8 (nouvelle.erreur.c_str()); }
    }

    gen::Jeu j;
    j.role = role;
    j.vie = pVie->load() / 100.0f;
    j.octave = (int) pOctave->load();
    j.energie = energie;
    j.drop = drop;
    j.graine = graine.load();

    uint64_t contenu = cleHarmonie (harmonie);
    contenu = mel (contenu, cleIdee);
    contenu = mel (contenu, j.vie);
    contenu = mel (contenu, j.octave);
    contenu = mel (contenu, gen::palier (energie));
    contenu = mel (contenu, (int) drop);
    const uint32_t cycleAudio = cycleCourant.load();
    const bool change = contenu != cleTable || ideeNeuve;
    static thread_local gen::Table calcul; // grosse table : pas sur la pile
    if (change || cycleTablePubliee != cycleAudio + 1u)
    {
        const uint32_t pour = change ? cycleAudio : cycleAudio + 1u;
        gen::interpreter (idee, harmonie, j, pour, calcul);
        calcul.version = ++versionTable;
        {
            const juce::SpinLock::ScopedLockType l (verrouTable);
            tablePubliee = calcul;
            tableChange = change;
            cycleTablePubliee = change ? cycleAudio + 1u : pour; // une fois le changement pris, on prepare le suivant
        }
        cleTable = contenu;
    }

    {
        const juce::SpinLock::ScopedLockType l (verrouVue);
        harmonieVue = harmonie;
    }
    relieVue = relie;
    palierVue = gen::palier (energie);
}

void PluginProcessor::lireVue (Vue& v) const
{
    {
        const juce::SpinLock::ScopedLockType l (verrouTable);
        v.table = tablePubliee;
    }
    {
        const juce::SpinLock::ScopedLockType l (verrouVue);
        v.harmonie = harmonieVue;
        v.message = message;
    }
    v.position = positionVue.load();
    v.relie = relieVue.load();
    v.lecture = lectureVue.load();
    v.gele = geleVue.load();
    v.palier = palierVue.load();
}

//==============================================================================
void PluginProcessor::ecouteNote (int note, int force, bool on) noexcept
{
    if (on)
    {
        auto* v = &voix[0];
        for (auto& x : voix)
            if (x.relache && x.env < v->env)
                v = &x;
        v->note = note;
        v->phase = 0.0;
        v->inc = 440.0 * std::pow (2.0, (note - 69) / 12.0) / sr;
        v->relache = false;
        v->force = (float) force / 127.0f;
    }
    else
        for (auto& x : voix)
            if (x.note == note && ! x.relache)
                x.relache = true;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    // Commandes en notes MIDI (canal des commandes), puis le tampon ne garde que ce qu'on joue
    const int canalCmd = (int) pCanalCmd->load();
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn() && msg.getChannel() == canalCmd)
            appliquerNote (msg.getNoteNumber());
    }
    midi.clear();

    // Presence (Qui ecoute) environ chaque seconde
    compteurPresence += n;
    if (compteurPresence >= (int) sr)
    {
        compteurPresence = 0;
        boson.envoyer (droz::boson::presence ((droz::boson::Source) sourceGenerator, instance, JucePlugin_VersionCode));
    }
    // Les evenements ne servent pas encore (frappes du Drum Sequencer : 0.3) : on suit la tete pour ne pas deborder
    {
        droz::boson::Evenement ev;
        while (boson.recevoir (curseurEvenements, ev)) {}
    }

    // Table publiee par l'atelier -> en attente
    {
        const juce::SpinLock::ScopedTryLockType l (verrouTable);
        if (l.isLocked() && tablePubliee.version != versionVue)
        {
            tableAttente = tablePubliee;
            attente = true;
            attenteChange = tableChange;
            attenteCycle = tableChange ? 0u : cycleTablePubliee;
            versionVue = tablePubliee.version;
        }
    }

    const int canal = (int) pCanal->load();
    const auto toutCouper = [&] (int pos) {
        for (int k = 0; k < 128; ++k)
            if (actives[(size_t) k].note >= 0)
            {
                midi.addEvent (juce::MidiMessage::noteOff (dernierCanal, k), pos);
                ecouteNote (k, 0, false);
                actives[(size_t) k] = {};
            }
    };
    if (canal != dernierCanal)
    {
        toutCouper (0);
        dernierCanal = canal;
    }

    bool lecture = false;
    double ppq = 0.0, bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            lecture = pos->getIsPlaying();
            ppq = pos->getPpqPosition().orFallback (0.0);
            bpm = pos->getBpm().orFallback (120.0);
        }
    lectureVue = lecture;
    if (! lecture)
    {
        if (jouait)
            toutCouper (0);
        jouait = false;
        dernierPpq = -1.0;
        if (attente && tableJouee.nb == 0)
        {
            tableJouee = tableAttente;
            attente = false;
        }
    }
    else
    {
        const double noiresParEch = bpm / 60.0 / sr;
        const double fin = ppq + n * noiresParEch;
        if (dernierPpq >= 0.0 && std::abs (ppq - dernierPpq) > 1.0e-3)
            toutCouper (0); // saut, boucle
        const auto echantillon = [&] (double t) { return juce::jlimit (0, n - 1, (int) std::floor ((t - ppq) / noiresParEch)); };

        // Freeze : la lecture boucle sur 1 a 4 mesures, la timeline continue derriere
        const bool gel = pFreeze->load() > 0.5f;
        if (gel && freezeDebut < 0.0)
            freezeDebut = std::floor (ppq / 4.0) * 4.0;
        if (! gel && freezeDebut >= 0.0)
        {
            freezeDebut = -1.0;
            toutCouper (0);
        }
        geleVue = gel;
        const double longueurGel = 4.0 * juce::jlimit (1, 4, (int) pFreezeMesures->load());
        const auto vers = [&] (double t) { return gel ? freezeDebut + std::fmod (t - freezeDebut, longueurGel) : t; };

        // Joue [a, b) du temps reel ; aM = position lue dans la table (decalee par le freeze)
        const auto jouer = [&] (double a, double b) {
            if (b <= a)
                return;
            const auto& t = tableJouee;
            const double c = t.cycle > 0.0 ? t.cycle : 16.0;
            // fins
            for (int k = 0; k < 128; ++k)
            {
                auto& x = actives[(size_t) k];
                if (x.note >= 0 && x.fin < b)
                {
                    midi.addEvent (juce::MidiMessage::noteOff (canal, k), echantillon (std::max (a, x.fin)));
                    ecouteNote (k, 0, false);
                    x = {};
                }
            }
            // debuts (le segment lu peut boucler a cause du freeze : on le coupe)
            double r = a;
            while (r < b - 1.0e-12)
            {
                const double rm = vers (r);
                double pas = b - r;
                if (gel)
                    pas = std::min (pas, freezeDebut + longueurGel - rm);
                const double bm = rm + pas;
                const double kDebut = std::floor (rm / c), kFin = std::floor ((bm - 1.0e-12) / c);
                for (double kc = kDebut; kc <= kFin; kc += 1.0)
                    for (int i = 0; i < t.nb; ++i)
                    {
                        const auto& no = t.notes[(size_t) i];
                        const double tm = kc * c + no.debut;
                        if (tm < rm - 1.0e-12 || tm >= bm - 1.0e-12)
                            continue;
                        const double tr = r + (tm - rm);
                        const int h = no.hauteur;
                        auto& x = actives[(size_t) h];
                        const int s = echantillon (tr);
                        if (x.note >= 0)
                        {
                            midi.addEvent (juce::MidiMessage::noteOff (canal, h), s);
                            ecouteNote (h, 0, false);
                        }
                        midi.addEvent (juce::MidiMessage::noteOn (canal, h, (juce::uint8) no.force), s);
                        ecouteNote (h, no.force, true);
                        x.note = (int8_t) h;
                        x.fin = tr + (no.fin - no.debut);
                    }
                r += std::max (pas, 1.0e-9);
            }
            for (int k = 0; k < 128; ++k)
            {
                auto& x = actives[(size_t) k];
                if (x.note >= 0 && x.fin < b)
                {
                    midi.addEvent (juce::MidiMessage::noteOff (canal, k), echantillon (std::max (a, x.fin)));
                    ecouteNote (k, 0, false);
                    x = {};
                }
            }
        };

        // Bascule de la table en attente : changement de contenu a la quantif ; evolution au debut de son cycle
        double coupe = fin;
        if (attente)
        {
            const double cJ = tableJouee.cycle > 0.0 ? tableJouee.cycle : 16.0;
            if (tableJouee.nb == 0 && ! jouait)
                coupe = ppq;
            else if (attenteChange)
            {
                const int q = (int) pQuantif->load();
                const double pasQ = q == 0 ? 1.0 : (q == 1 ? 4.0 : cJ);
                const double bord = std::ceil (ppq / pasQ - 1.0e-9) * pasQ;
                coupe = bord < fin ? bord : fin + 1.0;
            }
            else
            {
                const double bord = attenteCycle * cJ;
                coupe = bord <= ppq ? ppq : (bord < fin ? bord : fin + 1.0);
            }
        }
        if (coupe <= fin)
        {
            jouer (ppq, coupe);
            tableJouee = tableAttente;
            attente = false;
            jouer (coupe, fin);
        }
        else
            jouer (ppq, fin);

        const double c = tableJouee.cycle > 0.0 ? tableJouee.cycle : 16.0;
        cycleCourant = (uint32_t) std::max (0.0, std::floor (vers (ppq) / c));
        positionVue = std::fmod (std::max (0.0, vers (ppq)), c);
        jouait = true;
        dernierPpq = fin;
    }

    // Ecoute : esquisse (triangle doux), muette par defaut
    if (pEcoute->load() > 0.5f)
    {
        auto* g = buffer.getWritePointer (0);
        for (auto& v : voix)
        {
            if (v.note < 0)
                continue;
            for (int s = 0; s < n; ++s)
            {
                v.env = v.relache ? v.env * 0.9993f : v.env + (1.0f - v.env) * 0.01f;
                const double ph = v.phase - std::floor (v.phase);
                const float tri = (float) (4.0 * std::abs (ph - 0.5) - 1.0);
                g[s] += tri * v.env * v.force * 0.12f;
                v.phase += v.inc;
            }
            if (v.relache && v.env < 1.0e-4f)
                v = {};
        }
        for (int s = 0; s < n; ++s)
            g[s] = std::tanh (g[s]);
        for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
            buffer.copyFrom (ch, 0, buffer, 0, 0, n);
    }
}

//==============================================================================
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
    state.setProperty ("graine", juce::String::toHexString ((juce::int64) graine.load()), nullptr);
    state.setProperty ("mutation", (int) mutation.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto state = juce::ValueTree::fromXml (*xml);
    editorWidth = juce::jlimit (640, 2000, static_cast<int> (state.getProperty ("largeur", 1000)));
    editorHeight = juce::jlimit (448, 1400, static_cast<int> (state.getProperty ("hauteur", 700)));
    const auto g = state.getProperty ("graine", juce::String()).toString();
    if (g.isNotEmpty())
        graine = (uint64_t) g.getHexValue64();
    mutation = (uint32_t) juce::jmax (0, static_cast<int> (state.getProperty ("mutation", 0)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
