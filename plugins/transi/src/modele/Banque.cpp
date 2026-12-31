#include "Banque.h"
#include <TransiUsine.h>

namespace transi
{
static juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

const std::vector<Banque::Entree>& Banque::usine()
{
    static const std::vector<Entree> e {
        { "voix-patafora", "Patafora Vox C", "Voix", 0 },
        { "voix-vocal-la", "Vocal Based A", "Voix", 9 },
        { "voix-vocal-la-diese", "Vocal Based A#", "Voix", 10 },
        { "voix-vocal-re", "Vocal Based D", "Voix", 7 }, // mesure : sol mineur
        { "voix-vocal-re-bemol", "Vocal Based Db", "Voix", 1 },
        { "voix-vocal-mi", "Vocal Based E", "Voix", 4 },
        { "voix-vocal-sol-1", "Vocal Based G 01", "Voix", 7 },
        { "voix-vocal-sol-2", "Vocal Based G 02", "Voix", 7 },
        { "instru-bouzouki", "Pluck bouzouki A", "Instruments", 9 },
        { "instru-hang-clara", "Hang Clara C", "Instruments", 0 },
        { "instru-piano-home", "Piano Home C", "Instruments", 0 },
        { "instru-pizz-verb", "Pizz Verb shot A", "Instruments", 9 },
        { "instru-string-swell", "String Swell A", "Instruments", 9 },
        { "sweep-atonal-1", "Atonal Sweep 01", "Sweeps" },
        { "sweep-atonal-2", "Atonal Sweep 02", "Sweeps" },
        { "sweep-ccb-transition", "CCB Transition", "Sweeps" },
        { "sweep-fractal-riser", "Fractal Riser", "Sweeps" },
        { "whoosh-audio-2-2", "Audio 2 02", "Whooshes" },
        { "whoosh-audio-2-4", "Audio 2 04", "Whooshes" },
        { "whoosh-long-12", "Long Whoosh 12", "Whooshes" },
        { "whoosh-spectral-1", "Spectral Whoosh 01", "Whooshes" },
        { "cymbale-transition-1", "Cymbal Transition 01", "Cymbales" },
        { "cymbale-transition-2", "Cymbal Transition 02", "Cymbales" },
        { "cymbale-orchestral-crash-1", "Orchestral Crash 01", "Cymbales" },
        { "tambourin-transition-1", "Tambourine Transition 01", "Cymbales" },
        { "tambourin-transition-2", "Tambourine Transition 02", "Cymbales" },
        { "synth-cymbale", "Cymbale", "Cymbales" },
        { "perc-verb-1", "PercVerb 01", "Percussions" },
        { "perc-verb-2", "PercVerb 02", "Percussions" },
        { "perc-verb-4", "PercVerb 04", "Percussions" },
        { "perc-verb-9", "PercVerb 09", "Percussions" },
        { "perc-verb-15", "PercVerb 15", "Percussions" },
        { "perc-verb-26", "PercVerb 26", "Percussions" },
        { "texture-plastique", "Plastique", "Textures" },
        { "texture-souffle-plastique", "Souffle de plastique", "Textures" },
        { "texture-grains", "Grains", "Textures" },
        { "texture-metal", fr ("Métal qui tinte"), "Textures" },
        { "synth-nappe", "Nappe", "Textures", 9 },
        { "synth-vent", "Vent", "Textures" },
        { "terrain-voiture-velo-1", fr ("Voiture et vélo 1"), "Terrain" },
        { "terrain-voiture-velo-2", fr ("Voiture et vélo 2"), "Terrain" },
        { "terrain-voiture-velo-3", fr ("Voiture et vélo 3"), "Terrain" },
    };
    return e;
}

Banque::Banque() { formats.registerBasicFormats(); }

static bool lireFlux (juce::AudioFormatReader& r, juce::AudioBuffer<float>& a, double& sr)
{
    sr = r.sampleRate;
    if (! (sr >= 4000.0 && sr <= 400000.0) || r.lengthInSamples < 8 || r.numChannels < 1)
        return false;
    const int n = (int) juce::jmin ((double) r.lengthInSamples, Banque::maxSecondes * sr);
    a.setSize (2, n);
    a.clear();
    if (! r.read (&a, 0, n, 0, true, true))
        return false;
    if (r.numChannels == 1)
        a.copyFrom (1, 0, a, 0, 0, n);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i)
            if (! std::isfinite (a.getSample (c, i)))
                a.setSample (c, i, 0.0f);
    return true;
}

float Son::crete (double a, double b) const noexcept
{
    const int n = (int) fines.size(), i0 = juce::jlimit (0, n - 1, (int) (a * n)), i1 = juce::jlimit (i0, n - 1, (int) (b * n));
    float m = 0;
    for (int i = i0; i <= i1; ++i)
        m = juce::jmax (m, fines[(size_t) i]);
    return m;
}

std::shared_ptr<Son> Banque::fabriquer (const juce::String& id, const juce::String& nom, juce::AudioBuffer<float>&& a, double sr)
{
    auto s = std::make_shared<Son>();
    s->id = id;
    s->nom = nom;
    s->audio = std::move (a);
    s->sr = sr;
    const int n = s->longueur();
    s->mono.resize ((size_t) n);
    const auto *l = s->audio.getReadPointer (0), *r = s->audio.getReadPointer (1);
    for (int i = 0; i < n; ++i)
        s->mono[(size_t) i] = 0.5f * (l[i] + r[i]);
    auto dessin = [&] (std::vector<float>& v, int N)
    {
        v.assign ((size_t) N, 0.0f);
        float maxi = 1.0e-6f;
        for (int i = 0; i < N; ++i)
        {
            const int a0 = (int) ((juce::int64) i * n / N), a1 = juce::jmax (a0 + 1, (int) ((juce::int64) (i + 1) * n / N));
            v[(size_t) i] = s->audio.getMagnitude (a0, juce::jmin (a1, n) - a0);
            maxi = juce::jmax (maxi, v[(size_t) i]);
        }
        for (auto& x : v)
            x /= maxi;
    };
    dessin (s->cretes, 600);
    dessin (s->fines, juce::jlimit (1, juce::jmax (1, n), (int) (s->secondes() / 0.003)));
    return s;
}

SonPtr Banque::ranger (const juce::String& id, const juce::String& nom, juce::AudioBuffer<float>&& a, double sr)
{
    SonPtr s = fabriquer (id, nom, std::move (a), sr);
    const juce::ScopedLock sl (verrou);
    sons[id] = s;
    return s;
}

SonPtr Banque::son (const juce::String& id)
{
    {
        const juce::ScopedLock sl (verrou);
        if (auto it = sons.find (id); it != sons.end())
            return it->second;
    }
    const auto s = usineSeule (id);
    if (s == nullptr)
        return nullptr;
    const juce::ScopedLock sl (verrou);
    return sons[id] = s;
}

SonPtr Banque::usineSeule (const juce::String& id)
{
    for (const auto& e : usine())
        if (e.id == id)
            for (int i = 0; i < TransiUsine::namedResourceListSize; ++i)
                if (id + ".flac" == TransiUsine::originalFilenames[i])
                {
                    int taille = 0;
                    const auto* d = TransiUsine::getNamedResource (TransiUsine::namedResourceList[i], taille);
                    juce::AudioBuffer<float> a;
                    double sr = 0;
                    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (d, (size_t) taille, false)));
                    if (r != nullptr && lireFlux (*r, a, sr))
                        return fabriquer (id, e.nom, std::move (a), sr);
                }
    return nullptr;
}

juce::String Banque::nomDe (const juce::String& id) const
{
    for (const auto& e : usine())
        if (e.id == id)
            return e.nom;
    const juce::ScopedLock sl (verrou);
    const auto it = sons.find (id);
    return it != sons.end() ? it->second->nom : juce::String();
}

juce::String Banque::nomPropre (juce::String n)
{
    for (int a = n.indexOfChar ('['); a >= 0; a = n.indexOfChar ('['))
    {
        const int b = n.indexOfChar (a, ']');
        n = n.substring (0, a) + (b >= 0 ? n.substring (b + 1) : juce::String());
    }
    auto chiffres = [&n] (int i, int combien) { for (int k = 0; k < combien; ++k) if (! juce::CharacterFunctions::isDigit (n[i + k])) return false; return true; };
    for (int i = 0; i + 10 <= n.length(); ++i) // 2026-12-30_121316
        if (chiffres (i, 4) && n[i + 4] == '-' && chiffres (i + 5, 2) && n[i + 7] == '-' && chiffres (i + 8, 2) && (i == 0 || ! juce::CharacterFunctions::isDigit (n[i - 1])))
        {
            int j = i + 10;
            if (j < n.length() && (n[j] == '_' || n[j] == ' ' || n[j] == '-') && chiffres (j + 1, 6))
                j += 7;
            n = n.substring (0, i) + n.substring (j);
        }
    n = n.replaceCharacter ('_', ' ');
    while (n.contains ("  "))
        n = n.replace ("  ", " ");
    n = n.trim().trimCharactersAtEnd ("- ").trim();
    return n.isEmpty() ? juce::String ("Sample") : n;
}

int Banque::cleDansNom (const juce::String& nom)
{
    const auto mots = juce::StringArray::fromTokens (nom, " _-", {});
    for (int i = mots.size(); --i >= 0;)
    {
        auto m = mots[i];
        if (m.isEmpty() || m.containsOnly ("0123456789"))
            continue; // un numero d'ordre
        static constexpr int notes[] { 9, 11, 0, 2, 4, 5, 7 }; // A a G
        const auto c = m[0];
        if (c < 'A' || c > 'G')
            return -1;
        int k = notes[c - 'A'];
        m = m.substring (1);
        if (m.startsWithChar ('#'))
            ++k;
        else if (m.startsWithChar ('b'))
            --k;
        if (m.startsWithChar ('#') || m.startsWithChar ('b'))
            m = m.substring (1);
        m = m.trimCharactersAtEnd ("0123456789");
        return m.isEmpty() || m == "m" || m == "min" || m == "maj" ? (k + 12) % 12 : -1;
    }
    return -1;
}

int Banque::cleUsine (const juce::String& id)
{
    for (const auto& e : usine())
        if (e.id == id)
            return e.cle;
    return -1;
}
int Banque::cleDuFichier (const juce::String& nom)
{
    const int k = cleDansNom (nom);
    return k < 0 ? -2 : k;
}
int Banque::cleDe (const juce::String& id) const { return id.startsWith ("perso-") ? cleDansNom (nomDe (id)) : cleUsine (id); }

std::vector<Banque::Entree> Banque::charges() const
{
    const juce::ScopedLock sl (verrou);
    std::vector<Entree> v;
    for (const auto& [id, s] : sons)
        if (id.startsWith ("perso-"))
            v.push_back ({ id, s->nom, fr ("Tes samples") });
    return v;
}

juce::StringArray Banque::tous() const
{
    juce::StringArray a;
    for (const auto& e : usine())
        a.add (e.id);
    for (const auto& e : charges())
        a.add (e.id);
    return a;
}

juce::StringArray Banque::tirables (const juce::StringArray& duProjet) const
{
    juce::StringArray a;
    for (const auto& e : tous())
        if (! e.startsWith ("perso-") || duProjet.contains (e))
            a.add (e);
    return a;
}

SonPtr Banque::lire (const juce::File& f, juce::String& erreur)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    juce::AudioBuffer<float> a;
    double sr = 0;
    if (r == nullptr || ! lireFlux (*r, a, sr))
    {
        erreur = "Fichier illisible : " + f.getFileName() + " (formats lus : WAV, AIFF, FLAC, MP3)";
        return nullptr;
    }
    if ((double) r->lengthInSamples > maxSecondes * sr)
        erreur = fr ("Seule la première minute est gardée : ") + f.getFileName();
    juce::uint64 h = 1469598103934665603ull;
    for (int c = 0; c < 2; ++c)
    {
        const auto* p = reinterpret_cast<const juce::uint8*> (a.getReadPointer (c));
        for (size_t i = 0; i < (size_t) a.getNumSamples() * sizeof (float); ++i)
            h = (h ^ p[i]) * 1099511628211ull;
    }
    const auto id = "perso-" + juce::String::toHexString ((juce::int64) h);
    return fabriquer (id, nomPropre (f.getFileNameWithoutExtension()).substring (0, 60), std::move (a), sr);
}

juce::String Banque::charger (const juce::File& f, juce::String& erreur)
{
    const auto s = lire (f, erreur);
    if (s == nullptr)
        return {};
    const juce::ScopedLock sl (verrou);
    sons[s->id] = s;
    origines[s->id] = f.getFullPathName();
    return s->id;
}

juce::String Banque::fichierDe (const juce::String& id) const
{
    const auto it = origines.find (id);
    return it != origines.end() ? it->second : juce::String();
}

std::vector<Echantillon> Banque::choix (const juce::File& dossier) const
{
    std::vector<Echantillon> v;
    for (const auto& e : usine())
        v.push_back ({ e.id, {}, e.nom, e.famille });
    if (! lu || luDans != dossier)
    {
        lu = true;
        luDans = dossier;
        fichiers = dossier.isDirectory() ? dossier.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg") : juce::Array<juce::File>();
        fichiers.removeIf ([] (const juce::File& f) { return f.getFileName().startsWithChar ('.'); });
        fichiers.sort();
        if (fichiers.size() > maxFichiers)
            fichiers.removeRange (maxFichiers, fichiers.size());
    }
    juce::StringArray chemins;
    for (const auto& f : fichiers)
    {
        chemins.add (f.getFullPathName());
        v.push_back ({ {}, f, nomPropre (f.getFileNameWithoutExtension()), fr ("Mon dossier") });
    }
    for (const auto& e : charges())
        if (! chemins.contains (fichierDe (e.id)))
            v.push_back ({ e.id, {}, e.nom, fr ("Chargés") });
    return v;
}

SonPtr Banque::apercu (const Echantillon& e, juce::String& erreur) { return e.id.isNotEmpty() ? son (e.id) : lire (e.fichier, erreur); }

std::vector<float> Banque::cretes (const Echantillon& e, bool calculer)
{
    if (const auto it = petites.find (e.cle()); it != petites.end())
        return it->second;
    SonPtr s;
    {
        const juce::ScopedLock sl (verrou);
        if (const auto it = sons.find (e.id); it != sons.end())
            s = it->second;
    }
    if (s == nullptr && ! calculer)
        return {};
    juce::String erreur;
    if (s == nullptr)
        s = e.id.isNotEmpty() ? usineSeule (e.id) : lire (e.fichier, erreur);
    std::vector<float> v (nbCretes, 0.0f);
    if (s != nullptr)
        for (int i = 0; i < nbCretes; ++i)
            v[(size_t) i] = s->crete ((double) i / nbCretes, (i + 0.99) / nbCretes);
    return petites[e.cle()] = v;
}

juce::ValueTree Banque::versArbre (const juce::StringArray& utiles) const
{
    juce::ValueTree t ("SONS");
    const juce::ScopedLock sl (verrou);
    for (const auto& id : utiles)
    {
        const auto it = sons.find (id);
        if (it == sons.end() || ! id.startsWith ("perso-"))
            continue;
        auto& texte = flacs[id];
        if (texte.isEmpty())
        {
            juce::MemoryBlock bloc;
            juce::FlacAudioFormat flac;
            std::unique_ptr<juce::OutputStream> flux = std::make_unique<juce::MemoryOutputStream> (bloc, false);
            // FLAC n'accepte que certaines frequences : la vraie est gardee a cote
            const double sr = flac.getPossibleSampleRates().contains ((int) it->second->sr) ? it->second->sr : 48000.0;
            // Le FLAC est a virgule fixe : un son au-dessus de 0 dBFS serait ecrete, on garde donc son gain a part
            juce::AudioBuffer<float> a (it->second->audio);
            a.applyGain (1.0f / juce::jmax (1.0f, a.getMagnitude (0, a.getNumSamples())));
            if (auto w = flac.createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24).withQualityOptionIndex (5)))
                w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
            texte = bloc.toBase64Encoding();
        }
        juce::ValueTree s ("SON");
        s.setProperty ("id", id, nullptr);
        s.setProperty ("nom", it->second->nom, nullptr);
        s.setProperty ("sr", it->second->sr, nullptr);
        s.setProperty ("gain", juce::jmax (1.0f, it->second->audio.getMagnitude (0, it->second->longueur())), nullptr);
        s.setProperty ("flac", texte, nullptr);
        t.appendChild (s, nullptr);
    }
    return t;
}

void Banque::depuisArbre (const juce::ValueTree& t)
{
    for (const auto& s : t)
    {
        const auto id = s["id"].toString();
        {
            const juce::ScopedLock sl (verrou);
            if (! id.startsWith ("perso-") || sons.count (id) > 0)
                continue;
        }
        juce::MemoryBlock bloc;
        if (! bloc.fromBase64Encoding (s["flac"].toString()))
            continue;
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (bloc, false)));
        juce::AudioBuffer<float> a;
        double sr = 0;
        if (r == nullptr || ! lireFlux (*r, a, sr))
            continue;
        if (const double vrai = s["sr"]; vrai >= 4000.0 && vrai <= 400000.0)
            sr = vrai;
        a.applyGain (juce::jlimit (1.0f, 100.0f, (float) s.getProperty ("gain", 1.0f)));
        ranger (id, s["nom"].toString(), std::move (a), sr);
        const juce::ScopedLock sl (verrou);
        flacs[id] = s["flac"].toString();
    }
}
} // namespace transi
