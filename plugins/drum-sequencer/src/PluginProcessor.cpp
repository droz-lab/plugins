#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter a chaque changement de format d'etat, et convertir l'ancien dans setStateInformation.
constexpr int versionEtat = 1;

juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

/** Reglages du son d'ecoute par type de son (esquisse, pour entendre le groove sans drum rack). */
struct Timbre
{
    double f0, f1, sweep; // ton : frequence de depart, d'arrivee, duree du glissement (s)
    double f2;            // seconde frequence (cloche), 0 = aucune
    float ton, decTon;    // niveau et duree du ton (s)
    int forme;            // 0 sinus, 1 triangle, 2 carre
    float bruit, decBruit;
    int filtre;           // 0 aucun, 1 passe-haut, 2 passe-bande
    double fBruit, q;
    float pan;
};

Timbre timbreDe (const char* son)
{
    const auto is = [son] (const char* s) { return std::strcmp (son, s) == 0; };
    if (is ("kick")) return { 150, 45, 0.11, 0, 0.95f, 0.40f, 0, 0, 0, 0, 0, 0.7, 0.5f };
    if (is ("snare")) return { 190, 150, 0.10, 0, 0.35f, 0.10f, 1, 0.55f, 0.18f, 2, 1900, 0.8, 0.5f };
    if (is ("ch")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.045f, 1, 7500, 0.7, 0.62f };
    if (is ("ch2")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.03f, 1, 9500, 0.7, 0.38f };
    if (is ("oh")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.36f, 0.26f, 1, 7000, 0.7, 0.6f };
    if (is ("ride")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.26f, 0.45f, 2, 5200, 1.1, 0.35f };
    if (is ("shk")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.07f, 2, 6000, 1.2, 0.7f };
    if (is ("clap")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.5f, 0.16f, 2, 1400, 1.5, 0.45f };
    if (is ("conga")) return { 330, 240, 0.04, 0, 0.7f, 0.22f, 0, 0, 0, 0, 0, 0.7, 0.3f };
    if (is ("bell")) return { 540, 540, 1, 800, 0.12f, 0.16f, 1, 0, 0, 0, 0, 0.7, 0.66f };
    if (is ("rim") || is ("rim2")) return { 1700, 1700, 1, 0, 0.35f, 0.03f, 1, 0.3f, 0.02f, 2, 3000, 2, 0.4f };
    if (is ("tom")) return { 160, 105, 0.15, 0, 0.8f, 0.30f, 0, 0, 0, 0, 0, 0.7, 0.42f };
    if (is ("tomh")) return { 240, 160, 0.12, 0, 0.8f, 0.28f, 0, 0, 0, 0, 0, 0.7, 0.6f };
    if (is ("toml")) return { 115, 72, 0.14, 0, 0.9f, 0.45f, 0, 0, 0, 0, 0, 0.7, 0.35f };
    if (is ("crash")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.3f, 0.9f, 1, 4500, 0.7, 0.6f };
    if (is ("tamb")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.45f, 0.12f, 1, 8000, 0.8, 0.72f };
    if (is ("cab")) return { 0, 0, 1, 0, 0, 0.01f, 0, 0.55f, 0.05f, 1, 9000, 1, 0.3f };
    if (is ("wood")) return { 1100, 900, 0.01, 0, 0.5f, 0.06f, 0, 0, 0, 0, 0, 0.7, 0.68f };
    if (is ("tri")) return { 4200, 4200, 1, 6100, 0.14f, 0.6f, 0, 0, 0, 0, 0, 0.7, 0.7f };
    if (is ("clave")) return { 2500, 2450, 0.01, 0, 0.55f, 0.07f, 0, 0, 0, 0, 0, 0.7, 0.32f };
    if (is ("ka")) return { 720, 600, 0.02, 0, 0.45f, 0.05f, 1, 0.3f, 0.025f, 2, 4000, 1.5, 0.6f };
    if (is ("doum")) return { 120, 80, 0.10, 0, 0.85f, 0.35f, 0, 0, 0, 0, 0, 0.7, 0.45f };
    if (is ("zill")) return { 2900, 2900, 1, 4300, 0.18f, 0.35f, 0, 0, 0, 0, 0, 0.7, 0.65f };
    if (is ("log")) return { 95, 62, 0.06, 0, 0.9f, 0.32f, 0, 0, 0, 0, 0, 0.7, 0.5f };
    return { 400, 400, 1, 0, 0.5f, 0.1f, 0, 0, 0, 0, 0, 0.7, 0.5f };
}
} // namespace

//==============================================================================
namespace ddsui
{
const juce::StringArray& nomsStyles()
{
    static const juce::StringArray noms = [] {
        juce::StringArray n;
        for (int i = 0; i < dds::catalogue().nb; ++i)
            n.add (juce::String::fromUTF8 (dds::styleDuRang (i).nom));
        return n;
    }();
    return noms;
}

const juce::StringArray& nomsFormes()
{
    static const juce::StringArray noms { "AABA", "AAAB", "ABAB", "AABB", "AAAA" };
    return noms;
}

juce::String nomPiste (const dds::Kit& kit, int v)
{
    auto n = juce::String::fromUTF8 (kit.nom[v]);
    if (v >= 8)
        n = "P" + juce::String (v - 7) + juce::String::fromUTF8 (" · ") + n;
    return n;
}
} // namespace ddsui

//==============================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    const auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pStyle = raw ("style");
    pIntensite = raw ("intensite");
    pDensite = raw ("densite");
    pComplexite = raw ("complexite");
    pSymetrie = raw ("symetrie");
    pEnergie = raw ("energie");
    pVariation = raw ("variation");
    pSwing = raw ("swing");
    pHumain = raw ("humain");
    pForme = raw ("forme");
    pGraine = raw ("graine");
    pDose = raw ("dose");
    pFills = raw ("fills");
    pLongueurFill = raw ("longueur_fill");
    pCanal = raw ("canal");
    pEcoute = raw ("ecoute");
    pVolumeEcoute = raw ("volume_ecoute");
    for (int i = 0; i < 4; ++i)
    {
        pVar[(size_t) i] = raw ("var_" + juce::String (i + 1));
        pFill[(size_t) i] = raw ("fill_" + juce::String (i + 1));
    }
    for (int v = 0; v < dds::nbPistes; ++v)
        pMuet[(size_t) v] = raw ("muet_" + juce::String (v + 1));
    for (auto& d : decalage)
        d = 0;
    for (auto& c : coups)
        c = 0;
    sortie.ensureSize (65536);
    reserve.ensureSize (65536);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    // Identifiants (et leur version 1) : ils ne changent JAMAIS apres une sortie. Les libelles peuvent changer.
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using juce::ParameterID;
    // Interrupteurs en liste a deux choix plutot qu'en Bool (docs/PIEGES.md, test "etat").
    const auto onOff = [] (const juce::String& id, const juce::String& name, bool on) {
        return std::make_unique<juce::AudioParameterChoice> (ParameterID { id, 1 }, name, juce::StringArray { "Non", "Oui" }, on ? 1 : 0);
    };
    const auto pourcent = juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
        [] (float v, int) { return juce::String (juce::roundToInt (v)); });
    const auto geste = [&] (const char* id, const char* nom, float def) {
        return std::make_unique<juce::AudioParameterFloat> (ParameterID { id, 1 }, fr (nom), juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), def, pourcent);
    };

    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "style", 1 }, "Style", ddsui::nomsStyles(), 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "intensite", 1 }, fr ("Intensité"), 1, 5, 3));
    layout.add (geste ("densite", "Densité", 50.0f));
    layout.add (geste ("complexite", "Complexité", 40.0f));
    layout.add (geste ("symetrie", "Symétrie", 60.0f));
    layout.add (geste ("energie", "Énergie", 50.0f));
    layout.add (geste ("variation", "Variation", 50.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing", juce::NormalisableRange<float> (50.0f, 75.0f, 1.0f), 52.0f, pourcent));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "humain", 1 }, "Humain", juce::NormalisableRange<float> (0.0f, 25.0f, 1.0f), 6.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "forme", 1 }, "Forme", ddsui::nomsFormes(), 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "graine", 1 }, "Graine", 1, 9999, 1));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "dose", 1 }, "Dose", 1, 5, 2));
    layout.add (onOff ("fills", "Fills", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { "longueur_fill", 1 }, "Longueur fill",
                                                              juce::StringArray { "1 temps", fr ("½ mesure"), "Mesure" }, 0));
    for (int i = 0; i < 4; ++i)
    {
        layout.add (onOff ("var_" + juce::String (i + 1), "Variation mesure " + juce::String (i + 1), i == 2));
        layout.add (onOff ("fill_" + juce::String (i + 1), "Fill mesure " + juce::String (i + 1), i == 3));
    }
    for (int v = 0; v < dds::nbPistes; ++v)
        layout.add (onOff ("muet_" + juce::String (v + 1), fr (dds::donnees::pistesBase[v].nom) + " coupée", false));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { "canal", 1 }, "Canal MIDI", 1, 16, 10));
    layout.add (onOff ("ecoute", fr ("Écoute"), false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "volume_ecoute", 1 }, fr ("Volume écoute"),
                                                             juce::NormalisableRange<float> (-40.0f, 0.0f, 0.1f), -12.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    return layout;
}

//==============================================================================
void PluginProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr > 0.0 ? sr : 48000.0;
    sortie.ensureSize (static_cast<size_t> (std::max (65536, samplesPerBlock * 16)));
    reserve.ensureSize (static_cast<size_t> (std::max (65536, samplesPerBlock * 16)));
    volumeEcoute.reset (sampleRate, 20.0f);
    volumeEcoute.snap (pEcoute->load() > 0.5f ? droz::dbToGain (pVolumeEcoute->load(), -40.0f) : 0.0f);
    for (auto& v : voix)
        v = {};
    wasPlaying = false;
    aGenerer = true;
}

void PluginProcessor::releaseResources()
{
    wasPlaying = false;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (! layouts.getMainInputChannelSet().isDisabled() && layouts.inputBuses.size() > 0)
        return false;
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

dds::Reglages PluginProcessor::reglages() const
{
    dds::Reglages r;
    r.style = static_cast<int> (pStyle->load());
    r.intensite = static_cast<int> (pIntensite->load());
    r.densite = pDensite->load() * 0.01f;
    r.complexite = pComplexite->load() * 0.01f;
    r.symetrie = pSymetrie->load() * 0.01f;
    r.energie = pEnergie->load() * 0.01f;
    r.variation = pVariation->load() * 0.01f;
    r.forme = static_cast<int> (pForme->load());
    r.graine = static_cast<uint32_t> (pGraine->load());
    for (int v = 0; v < dds::nbPistes; ++v)
        r.decalage[v] = decalage[(size_t) v].load (std::memory_order_relaxed);
    return r;
}

dds::Calques PluginProcessor::calques() const
{
    dds::Calques c;
    for (int i = 0; i < 4; ++i)
    {
        c.variation[i] = pVar[(size_t) i]->load() > 0.5f;
        c.fill[i] = pFill[(size_t) i]->load() > 0.5f;
    }
    static constexpr int L[] = { 4, 8, 16 };
    c.longueurFill = L[juce::jlimit (0, 2, static_cast<int> (pLongueurFill->load()))];
    return c;
}

bool PluginProcessor::piste_muette (int v) const { return pMuet[(size_t) v]->load() > 0.5f; }

void PluginProcessor::muter()
{
    const int dose = static_cast<int> (pDose->load());
    auto r = reglages();
    const auto alea = static_cast<uint32_t> (juce::Random::getSystemRandom().nextInt (1 << 30));
    dds::muter (r, dose, alea);
    if (dose >= 5)
    {
        auto* p = apvts.getParameter ("graine");
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (r.graine)));
    }
    else
        for (int v = 0; v < dds::nbPistes; ++v)
            decalage[(size_t) v] = r.decalage[v];
}

void PluginProcessor::choisirStyle (int rang)
{
    auto* p = apvts.getParameter ("style");
    p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (rang)));
    auto* sw = apvts.getParameter ("swing");
    sw->setValueNotifyingHost (sw->convertTo0to1 (static_cast<float> (dds::styleDuRang (rang).swing)));
    for (auto& d : decalage)
        d = 0;
}

//==============================================================================
// Fil audio
void PluginProcessor::lireReglages()
{
    const auto r = reglages();
    cq = calques();
    if (aGenerer || std::memcmp (&r, &genere, sizeof (dds::Reglages)) != 0)
    {
        // Generation sans allocation (tableaux fixes) : quelques dizaines de microsecondes.
        dds::generer (r, partieA, partieB);
        kit = dds::kitDu (dds::styleDuRang (r.style));
        genere = r;
        aGenerer = false;
    }
    courant = r;
}

void PluginProcessor::toutesNotesOff (juce::MidiBuffer& midi, int sample)
{
    const int canal = juce::jlimit (1, 16, static_cast<int> (pCanal->load()));
    for (int v = 0; v < dds::nbPistes; ++v)
        midi.addEvent (juce::MidiMessage::noteOff (canal, juce::jlimit (0, 127, kit.note[v])), sample);
}

// Echange de tampons au lieu d'une copie : le tampon MIDI de l'hote peut etre trop petit et
// grossir (allocation). Au premier bloc, on garde de cote le tampon de l'hote et on prend la
// reserve ; ensuite deux tampons reserves tournent entre l'hote et nous, sans allocation.
void PluginProcessor::livrer (juce::MidiBuffer& midi) noexcept
{
    midi.swapWith (sortie);
    if (! reserveEchangee)
    {
        sortie.swapWith (reserve);
        reserveEchangee = true;
    }
}

void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();
    midi.clear();
    if (wasPlaying)
    {
        sortie.clear();
        toutesNotesOff (sortie, 0);
        livrer (midi);
    }
    wasPlaying = false;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear(); // l'entree MIDI n'est pas utilisee
    sortie.clear();
    nbEv = 0;
    const int numSamples = buffer.getNumSamples();
    const int canal = juce::jlimit (1, 16, static_cast<int> (pCanal->load()));

    const dds::Kit ancienKit = kit;
    const int ancienStyle = genere.style;
    lireReglages();
    if (wasPlaying && ancienStyle != courant.style)
        for (int v = 0; v < dds::nbPistes; ++v)
            sortie.addEvent (juce::MidiMessage::noteOff (canal, juce::jlimit (0, 127, ancienKit.note[v])), 0);

    // Transport : toujours celui de l'hote, jamais une horloge a part.
    bool playing = false;
    double ppq0 = 0.0, bpm = 0.0;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
            if (pos->getIsPlaying() && pos->getPpqPosition().hasValue() && pos->getBpm().hasValue())
            {
                ppq0 = *pos->getPpqPosition();
                bpm = *pos->getBpm();
                playing = bpm > 1.0 && std::isfinite (bpm) && std::isfinite (ppq0) && ppq0 > -1.0e6 && ppq0 < 1.0e9;
            }
    if (bpm > 1.0 && std::isfinite (bpm))
        hostBpm = bpm;
    hostPlaying = playing;

    if (! playing || numSamples == 0)
    {
        if (wasPlaying)
            toutesNotesOff (sortie, 0);
        wasPlaying = false;
        mesureJouee = -1;
        pasJoue = -1;
        livrer (midi);
        rendreEcoute (buffer);
        return;
    }

    const double samplesPerPpq = sampleRate * 60.0 / bpm;
    const double ppq1 = ppq0 + numSamples / samplesPerPpq;
    const auto offsetOf = [&] (double ppq) { return static_cast<int64_t> (std::ceil ((ppq - ppq0) * samplesPerPpq - 1.0e-6)); };

    const bool jumped = ! wasPlaying || std::abs (ppq0 - expectedPpq) > 1.0e-3;
    if (jumped && wasPlaying)
        toutesNotesOff (sortie, 0);

    // Chaque coup est une fonction de la position : une boucle ou un saut rejoue exactement la meme chose.
    const bool fillsOn = pFills->load() > 0.5f;
    const double swing = (pSwing->load() / 100.0 * 2.0 - 1.0) * 0.25;
    const double humainMs = pHumain->load();
    const auto& st = dds::styleDuRang (courant.style);
    // Energie : en plus du groove (accents, open hats), elle regle toute la dynamique.
    // 0 % : vélocités a 35 %, tres doux ; 50 % : telles quelles ; 100 % : +20 %.
    const double gainEnergie = courant.energie < 0.5 ? 0.35 + 1.3 * courant.energie : 1.0 + 0.4 * (courant.energie - 0.5);
    const double secParPpq = 60.0 / bpm;
    const auto premier = static_cast<int64_t> (std::floor (ppq0 * 4.0)) - 4;
    const auto dernier = static_cast<int64_t> (std::floor (ppq1 * 4.0)) + 1;
    for (int64_t n = std::max<int64_t> (0, premier); n <= dernier && nbEv < maxEv - 16; ++n)
    {
        const int bar = static_cast<int> (n / 16), s = static_cast<int> (n % 16), bc = bar % 4;
        const bool vOn = cq.variation[bc];
        const double va = vOn ? std::min (1.0, courant.variation * 1.6) : courant.variation;
        const int cle = vOn ? bc * 2 + 1 : (dds::partieDe (courant.forme, bc) == 'A' ? 0 : 2);
        const double stepPpq = static_cast<double> (n) * 0.25 + (s % 2 == 1 ? swing : 0.0);
        if (stepPpq >= ppq0 && stepPpq < ppq1)
        {
            mesureJouee.store (bar, std::memory_order_relaxed);
            pasJoue.store (s, std::memory_order_relaxed);
        }
        for (int v = 0; v < dds::nbPistes; ++v)
        {
            if (pMuet[(size_t) v]->load() > 0.5f)
                continue;
            const auto c = dds::caseJouee (courant, kit, cq, partieA, partieB, bar, s, v, true, fillsOn);
            const auto& x = c.x;
            if (! x.on)
                continue;
            if (x.prob < 100 && dds::hash (static_cast<int64_t> (courant.graine), cle, v * 64 + s, 31) >= x.prob / 100.0 * (x.ajout ? 1.0 : va))
                continue;
            const double vel0 = dds::borne ((x.vel + (dds::hash (static_cast<int64_t> (courant.graine), n, v, 41) * 2 - 1) * x.ecart) * gainEnergie, 1, 127);
            const double hu = std::max (0.0, dds::hash (n, v, 43) * 2 - 1) * humainMs * st.humain / 1000.0;
            const double tc = st.toucher[v] / 1000.0 * std::min (1.5, humainMs / 6.0);
            const double t0 = stepPpq + (hu + tc) / secParPpq;
            const int r = std::max<int> (1, x.roll);
            const double sub = 0.25 * std::max<int> (1, x.span) / r;
            const double gate = std::min (0.8 * sub, 0.06); // coups courts : jamais deux notes tenues ensemble sur la meme piste
            for (int j = 0; j < r; ++j)
            {
                const double on = t0 + j * sub;
                const int vel = juce::jlimit (1, 127, juce::roundToInt (vel0 * (r > 1 ? 0.6 + 0.4 * (j + 1) / r : 1.0)));
                // Appartenance au bloc decidee sur l'echantillon arrondi : meme resultat quelle que soit la taille de bloc.
                const auto oOn = offsetOf (on);
                if (oOn >= 0 && oOn < numSamples && nbEv < maxEv)
                {
                    evs[(size_t) nbEv++] = { (int) oOn, v, kit.note[v], vel };
                    coups[(size_t) v].fetch_add (1, std::memory_order_relaxed);
                }
                const double off = on + gate;
                const auto oOff = offsetOf (off);
                if (oOff >= 0 && oOff < numSamples && nbEv < maxEv)
                    evs[(size_t) nbEv++] = { (int) oOff, v, kit.note[v], 0 };
            }
        }
    }
    // Tri par position (insertion : peu d'evenements) ; a position egale, les note-off d'abord.
    for (int i = 1; i < nbEv; ++i)
    {
        const Ev e = evs[(size_t) i];
        int j = i - 1;
        while (j >= 0 && (evs[(size_t) j].sample > e.sample || (evs[(size_t) j].sample == e.sample && evs[(size_t) j].vel > 0 && e.vel == 0)))
        {
            evs[(size_t) j + 1] = evs[(size_t) j];
            --j;
        }
        evs[(size_t) j + 1] = e;
    }
    for (int i = 0; i < nbEv; ++i)
    {
        const auto& e = evs[(size_t) i];
        const int note = juce::jlimit (0, 127, e.note);
        if (e.vel > 0)
            sortie.addEvent (juce::MidiMessage::noteOn (canal, note, static_cast<juce::uint8> (e.vel)), e.sample);
        else
            sortie.addEvent (juce::MidiMessage::noteOff (canal, note), e.sample);
    }

    expectedPpq = ppq1;
    wasPlaying = true;
    livrer (midi);
    rendreEcoute (buffer);
}

void PluginProcessor::declencher (int v, float vel)
{
    auto& vx = voix[(size_t) v];
    const auto t = timbreDe (kit.son[v]);
    const float a = std::pow (vel / 127.0f, 1.6f);
    const auto coef = [this] (float dec) { return dec <= 0.0f ? 0.0f : static_cast<float> (std::exp (std::log (0.001) / (dec * sampleRate))); };
    vx.f0 = t.f0;
    vx.f1 = t.f1 > 0 ? t.f1 : t.f0;
    vx.sweep = std::max (0.001, t.sweep);
    vx.f2 = t.f2;
    vx.t = 0.0;
    vx.forme = t.forme;
    vx.envTon = a * t.ton;
    vx.decTon = coef (t.decTon);
    vx.envBruit = a * t.bruit;
    vx.bruit = a * t.bruit;
    vx.decBruit = coef (t.decBruit);
    vx.filtre = t.filtre;
    vx.pan = t.pan;
    vx.claque = std::strcmp (kit.son[v], "clap") == 0 ? 3 : 0;
    {
        const char* son = kit.son[v];
        vx.metal = std::strcmp (son, "ch") == 0 || std::strcmp (son, "ch2") == 0 || std::strcmp (son, "oh") == 0
                   || std::strcmp (son, "ride") == 0 || std::strcmp (son, "crash") == 0;
        vx.echelleMetal = std::strcmp (son, "ch2") == 0 ? 1.18 : (std::strcmp (son, "ride") == 0 ? 0.82 : 1.0);
    }
    vx.tClaque = 0.0;
    if (t.filtre != 0)
    {
        // Energie basse : son plus sourd (filtre plus bas) ; haute : plus brillant.
        const double e = courant.energie, brillance = e < 0.5 ? 0.35 + 1.3 * e : 1.0 + 0.4 * (e - 0.5);
        const double fc = std::min (t.fBruit * brillance, 0.45 * sampleRate);
        vx.g = static_cast<float> (std::tan (juce::MathConstants<double>::pi * fc / sampleRate));
        vx.k = static_cast<float> (1.0 / t.q);
    }
    // charley ferme : coupe l'open hat (meme charley)
    if (std::strcmp (kit.son[v], "ch") == 0 || std::strcmp (kit.son[v], "ch2") == 0)
        for (int o = 0; o < dds::nbPistes; ++o)
            if (std::strcmp (kit.son[o], "oh") == 0)
                voix[(size_t) o].envBruit *= 0.05f;
}

void PluginProcessor::rendreEcoute (juce::AudioBuffer<float>& buffer)
{
    // Batterie d'esquisse, pour entendre le groove sans drum rack (et pour les rendus WAV).
    const bool on = pEcoute->load() > 0.5f;
    volumeEcoute.setTarget (on ? droz::dbToGain (pVolumeEcoute->load(), -40.0f) : 0.0f);
    const int numSamples = buffer.getNumSamples(), numChannels = buffer.getNumChannels();
    if (numChannels == 0)
        return;
    const double dt = 1.0 / sampleRate, twoPi = juce::MathConstants<double>::twoPi;
    int e = 0;
    for (int i = 0; i < numSamples; ++i)
    {
        for (; e < nbEv && evs[(size_t) e].sample <= i; ++e)
            if (evs[(size_t) e].vel > 0)
                declencher (evs[(size_t) e].piste, static_cast<float> (evs[(size_t) e].vel));

        const float g = volumeEcoute.next();
        float left = 0.0f, right = 0.0f;
        for (auto& vx : voix)
        {
            if (vx.envTon < 1.0e-5f && vx.envBruit < 1.0e-5f)
            {
                vx.envTon = vx.envBruit = 0.0f;
                continue;
            }
            float x = 0.0f;
            if (vx.envTon > 1.0e-5f)
            {
                const double f = vx.f0 * std::pow (vx.f1 / vx.f0, std::min (vx.t, vx.sweep) / vx.sweep);
                vx.phase += f * dt;
                vx.phase -= std::floor (vx.phase);
                const double ph = vx.phase;
                double w = vx.forme == 0 ? std::sin (twoPi * ph) : (vx.forme == 1 ? 1.0 - 4.0 * std::abs (ph - 0.5) : (ph < 0.5 ? 1.0 : -1.0));
                if (vx.f2 > 0.0)
                {
                    vx.phase2 += vx.f2 * dt;
                    vx.phase2 -= std::floor (vx.phase2);
                    w = 0.5 * (w + (vx.forme == 2 ? (vx.phase2 < 0.5 ? 1.0 : -1.0) : std::sin (twoPi * vx.phase2)));
                }
                x += vx.envTon * static_cast<float> (w);
                vx.envTon *= vx.decTon;
            }
            if (vx.envBruit > 1.0e-5f)
            {
                alea = alea * 1664525u + 1013904223u;
                float n = static_cast<float> (alea >> 8) / 8388608.0f - 1.0f;
                if (vx.metal)
                {
                    // six carres aux rapports de la 808 : un timbre de cymbale, pas un souffle
                    static constexpr double fm[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
                    float m = 0.0f;
                    for (int j = 0; j < 6; ++j)
                    {
                        vx.phm[j] += fm[j] * 1.7 * vx.echelleMetal * dt;
                        vx.phm[j] -= std::floor (vx.phm[j]);
                        m += vx.phm[j] < 0.5 ? 1.0f : -1.0f;
                    }
                    n = 0.75f * m / 6.0f * 1.6f + 0.25f * n;
                }
                float y = n;
                if (vx.filtre != 0)
                {
                    const float a1 = 1.0f / (1.0f + vx.g * (vx.g + vx.k)), a2 = vx.g * a1, a3 = vx.g * a2;
                    const float v3 = n - vx.ic2;
                    const float v1 = a1 * vx.ic1 + a2 * v3;
                    const float v2 = vx.ic2 + a2 * vx.ic1 + a3 * v3;
                    vx.ic1 = 2.0f * v1 - vx.ic1;
                    vx.ic2 = 2.0f * v2 - vx.ic2;
                    y = vx.filtre == 1 ? n - vx.k * v1 - v2 : v1 * vx.k * 2.0f;
                }
                x += vx.envBruit * y;
                vx.envBruit *= vx.decBruit;
                // clap : trois petits coups avant la queue
                if (vx.claque > 0)
                {
                    vx.tClaque += dt;
                    if (vx.tClaque >= 0.011)
                    {
                        vx.tClaque = 0.0;
                        vx.envBruit = vx.bruit;
                        --vx.claque;
                    }
                }
            }
            vx.t += dt;
            left += x * (1.0f - vx.pan);
            right += x * vx.pan;
        }
        // Limiteur de securite : saturation douce, et aucune valeur non finie ne sort.
        left = std::tanh (left * g);
        right = std::tanh (right * g);
        if (! std::isfinite (left) || ! std::isfinite (right))
        {
            left = right = 0.0f;
            for (auto& vx : voix)
                vx = {};
        }
        buffer.setSample (0, i, numChannels > 1 ? left : 0.5f * (left + right));
        if (numChannels > 1)
            buffer.setSample (1, i, right);
    }
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
// Etat
void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", versionEtat, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    juce::String d;
    for (int v = 0; v < dds::nbPistes; ++v)
        d << (v > 0 ? " " : "") << decalage[(size_t) v].load();
    state.setProperty ("mutations", d, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages actuels plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // version_etat 1 = premier format. Convertir ici les anciens formats quand il y en aura.
    editorWidth = juce::jlimit (baseWidth / 2, baseWidth * 2, static_cast<int> (state.getProperty ("largeur", baseWidth)));
    editorHeight = juce::jlimit (baseHeight / 2, baseHeight * 2, static_cast<int> (state.getProperty ("hauteur", baseHeight)));
    const auto tokens = juce::StringArray::fromTokens (state.getProperty ("mutations").toString(), " ", "");
    for (int v = 0; v < dds::nbPistes; ++v)
        decalage[(size_t) v] = tokens.size() == dds::nbPistes ? juce::jlimit (0, 1000000, tokens[v].getIntValue()) : 0;
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
