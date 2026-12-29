#include "PluginProcessor.h"
#include "PluginEditor.h"


namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 2;

/** Etat de la 0.1.0 (version_etat 1) : la chaine master mst_ devient l'onglet FX (fx_). Les modules allumes gardent
    leurs reglages principaux ; les autres restent neutres. */
void convertirMaster (juce::ValueTree& state)
{
    auto lire = [&state] (const char* id, float& v) {
        const auto c = state.getChildWithProperty ("id", id);
        if (! c.isValid())
            return false;
        v = static_cast<float> (c.getProperty ("value"));
        return true;
    };
    auto ecrire = [&state] (const char* id, float v) {
        auto c = state.getChildWithProperty ("id", id);
        if (! c.isValid())
        {
            c = juce::ValueTree ("PARAM");
            c.setProperty ("id", id, nullptr);
            state.appendChild (c, nullptr);
        }
        c.setProperty ("value", v, nullptr);
    };
    auto copier = [&] (const char* ancien, const char* nouveau, float facteur = 1.0f) {
        float v = 0.0f;
        if (lire (ancien, v))
            ecrire (nouveau, v * facteur);
    };
    auto allume = [&] (const char* id) {
        float v = 0.0f;
        return lire (id, v) && v > 0.5f;
    };
    copier ("mst_out", "fx_sortie");
    if (allume ("mst_tr_on"))
    {
        copier ("mst_tr_att", "fx_ts_att");
        copier ("mst_tr_sus", "fx_ts_main");
    }
    if (allume ("mst_eq_on"))
        for (auto [a, b] : { std::pair { "mst_eq_lc", "fx_eq_lc" }, { "mst_eq_b1f", "fx_eq_b1f" }, { "mst_eq_b1g", "fx_eq_b1g" },
                             { "mst_eq_b2f", "fx_eq_b2f" }, { "mst_eq_b2g", "fx_eq_b2g" }, { "mst_eq_hc", "fx_eq_hc" } })
            copier (a, b);
    if (allume ("mst_cmp_on"))
    {
        copier ("mst_cmp_seuil", "fx_cmp_seuil");
        copier ("mst_cmp_ratio", "fx_cmp_ratio");
        copier ("mst_cmp_gain", "fx_cmp_gain");
    }
    if (allume ("mst_rev_on"))
    {
        copier ("mst_rev_decay", "fx_rev_duree");
        copier ("mst_rev_size", "fx_rev_taille");
        copier ("mst_rev_mix", "fx_rev_mix");
        copier ("mst_rev_damp", "fx_rev_amorti");
        copier ("mst_rev_pre", "fx_rev_pre");
    }
    if (allume ("mst_clp_on"))
        copier ("mst_clp_in", "fx_clp_in");
    if (allume ("mst_sat_on"))
        ecrire ("fx_sat_drive", 6.0f);
}
} // namespace

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", snare::creerLayout())
{
    hote.attacher (apvts);
    hote.lire (params);
    hote.lire (master);
    moteur.setParams (params);
    chaine.prepare (48000.0, 512);
    setLatencySamples (chaine.latence());
    chaine.mesurer (&mesures);
    modele = std::make_unique<snare::ModeleSnare> (apvts, *this);
}

PluginProcessor::~PluginProcessor()
{
    modele = nullptr;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    frequenceCourante.store (sampleRate);
    moteur.prepare (sampleRate);
    chaine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (chaine.latence()); // limiteur a anticipation : 1,5 ms, constante
    travail.setSize (2, std::max (64, samplesPerBlock), false, true, false);
    aCaler = true;
    {
        const juce::SpinLock::ScopedLockType l (verrouModele);
        nouveauModele.store (true);
    }
}

void PluginProcessor::publier (const snare::Modele& m)
{
    const juce::SpinLock::ScopedLockType l (verrouModele);
    aPublier = m;
    nouveauModele.store (true);
}

void PluginProcessor::auditionner (snare::EchPtr e)
{
    audition.store (e.get());
    auditionNeuve.store (true);
    if (e != nullptr)
        auditionsGardees.push_back (std::move (e));
    // le fil audio peut encore lire les precedentes un instant : on en garde quelques-unes
    while (auditionsGardees.size() > 6)
        auditionsGardees.pop_front();
}

void PluginProcessor::auditionnerSansFx (snare::EchPtr e)
{
    ecouteSeul.store (e.get());
    ecouteSeulNeuve.store (true);
    if (e != nullptr)
        auditionsGardees.push_back (std::move (e));
    while (auditionsGardees.size() > 6)
        auditionsGardees.pop_front();
}

void PluginProcessor::rendre (float* L, float* R, int n) noexcept
{
    // rendu par morceaux de la taille du tampon de travail, puis ajout dans la sortie
    for (int pos = 0; pos < n;)
    {
        const int k = std::min (travail.getNumSamples(), n - pos);
        float* tl = travail.getWritePointer (0);
        float* tr = travail.getWritePointer (1);
        moteur.rendre (tl, tr, k);
        for (int i = 0; i < k; ++i)
        {
            L[pos + i] += tl[i];
            R[pos + i] += tr[i];
        }
        pos += k;
    }
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int canaux = buffer.getNumChannels();
    if (n <= 0 || canaux <= 0)
        return;
    buffer.clear();

    if (nouveauModele.load())
    {
        const juce::SpinLock::ScopedTryLockType l (verrouModele);
        if (l.isLocked())
        {
            moteur.setModele (aPublier);
            nouveauModele.store (false);
        }
    }
    hote.lire (params);
    hote.lire (master);
    master.ordre = modele->ordreFx();
    moteur.setParams (params);
    if (aCaler)
    {
        moteur.caler();
        chaine.caler (master);
        aCaler = false;
    }

    // position de l'hote : meme passage du morceau = memes micro-variations
    juce::int64 temps = -1;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (pos->getIsPlaying())
                if (auto t = pos->getTimeInSamples())
                    temps = *t;

    float* L = buffer.getWritePointer (0);
    float* R = canaux > 1 ? buffer.getWritePointer (1) : nullptr;
    // en mono, la droite est rendue dans le meme canal (somme), moyennee avant la chaine master
    float* droite = R != nullptr ? R : L;

    auto declencher = [&] (int offset, int note, float vel) {
        snare::OptionsCoup o;
        o.note = note;
        o.velocite = vel;
        o.graine = temps >= 0 ? static_cast<std::uint32_t> ((temps + offset) & 0x7fffffff) * 2654435761u + 1u
                              : compteurCoups++;
        moteur.declencher (o);
    };

    int pos = 0;
    if (ecouteDemandee.exchange (false))
        declencher (0, 60, 1.0f);
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isNoteOn())
            continue; // one-shot : le relachement est ignore
        const int ici = std::clamp (meta.samplePosition, 0, n);
        if (ici > pos)
        {
            rendre (L + pos, droite + pos, ici - pos);
            pos = ici;
        }
        declencher (ici, msg.getNoteNumber(), msg.getFloatVelocity());
    }
    if (pos < n)
        rendre (L + pos, droite + pos, n - pos);

    // audition d'un sample de la Bibliotheque (avant le master : on l'entend comme le layer)
    if (auditionNeuve.exchange (false))
        auditionPos = 0.0;
    if (const auto* a = audition.load())
    {
        const double pas = a->sr / frequenceCourante.load();
        for (int i = 0; i < n; ++i)
        {
            const int j = static_cast<int> (auditionPos);
            if (j >= a->taille() - 1)
            {
                audition.store (nullptr);
                break;
            }
            const float f = static_cast<float> (auditionPos - j);
            const float g = a->g[static_cast<size_t> (j)] + f * (a->g[static_cast<size_t> (j + 1)] - a->g[static_cast<size_t> (j)]);
            const float d = a->stereo() ? a->d[static_cast<size_t> (j)] + f * (a->d[static_cast<size_t> (j + 1)] - a->d[static_cast<size_t> (j)]) : g;
            L[i] += 0.7f * g;
            if (R != nullptr)
                R[i] += 0.7f * d;
            auditionPos += pas;
        }
    }

    if (R != nullptr)
        chaine.traiter (L, R, n, master);
    else
    {
        // mono : les deux canaux ont ete sommes dans L ; la chaine travaille en stereo sur une copie
        for (int done = 0; done < n;)
        {
            const int k = std::min (travail.getNumSamples(), n - done);
            float* a = travail.getWritePointer (0);
            float* b = travail.getWritePointer (1);
            for (int i = 0; i < k; ++i)
                a[i] = b[i] = 0.5f * L[done + i];
            chaine.traiter (a, b, k, master);
            for (int i = 0; i < k; ++i)
                L[done + i] = 0.5f * (a[i] + b[i]);
            done += k;
        }
    }

    // ecoute d'un layer seul : rendue a la frequence du projet, ajoutee apres les FX, bornee comme la sortie
    if (ecouteSeulNeuve.exchange (false))
        ecouteSeulPos = 0;
    double posSeul = -1.0;
    if (const auto* a = ecouteSeul.load())
    {
        for (int i = 0; i < n; ++i)
        {
            if (ecouteSeulPos >= a->taille())
            {
                // seulement si l'interface n'a pas pose une nouvelle ecoute entre-temps
                auto* attendu = a;
                ecouteSeul.compare_exchange_strong (attendu, nullptr);
                break;
            }
            const auto j = static_cast<size_t> (ecouteSeulPos++);
            const float g = a->g[j], d = a->stereo() ? a->d[j] : g;
            if (R != nullptr)
            {
                L[i] = std::clamp (L[i] + g, -1.0f, 1.0f);
                R[i] = std::clamp (R[i] + d, -1.0f, 1.0f);
            }
            else
                L[i] = std::clamp (L[i] + 0.5f * (g + d), -1.0f, 1.0f);
        }
        if (ecouteSeul.load() == a)
            posSeul = static_cast<double> (ecouteSeulPos) / a->sr;
    }
    genVue.store (moteur.generationMin());
    const double pc = moteur.positionDernierCoup();
    posCoup.store (pc >= 0.0 ? pc : posSeul);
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
    state.appendChild (modele->versArbre (true), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // version_etat 2 : format actuel. 1 (0.1.0) : chaine master mst_, convertie vers l'onglet FX.
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 2)
        convertirMaster (state);
    editorWidth = juce::jlimit (largeurMin, largeurMax, static_cast<int> (state.getProperty ("largeur", 1180)));
    editorHeight = juce::jlimit (hauteurMin, hauteurMax, static_cast<int> (state.getProperty ("hauteur", 820)));
    const auto m = state.getChildWithName ("MODELE").createCopy();
    state.removeChild (state.getChildWithName ("MODELE"), nullptr);
    apvts.replaceState (state);
    if (m.isValid())
    {
        juce::String err;
        modele->depuisArbre (m, err);
        if (err.isNotEmpty())
            modele->dire (juce::String::fromUTF8 ("Projet rouvert, ") + err);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
