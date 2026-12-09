#include "Pool.h"

#include "Fichiers.h"
#include "moteur/Analyse.h"
#include "moteur/KitUsine.h"

#include <PatafillDonnees.h>

#include <algorithm>

namespace pf
{
namespace
{
juce::String nomGenre (Genre g)
{
    return g == Genre::boucle ? "boucle" : g == Genre::tranche ? "tranche" : "oneshot";
}

Genre genreDepuis (const juce::String& s)
{
    return s == "boucle" ? Genre::boucle : s == "tranche" ? Genre::tranche : Genre::oneShot;
}

/** Reglages de depart d'un son selon son tag : neutres, sauf de petites plages de random qui font vivre le fill. */
ReglagesSon reglagesDeDepart (Tag t)
{
    ReglagesSon r;
    r.volume.alea = 1.0f;
    switch (t)
    {
        case Tag::hat: r.pitch.alea = 0.6f; r.volume.alea = 2.0f; break;
        case Tag::snare: r.pitch.alea = 0.4f; break;
        case Tag::tom: r.pitch.alea = 0.3f; break;
        case Tag::kick:
        case Tag::glitch: r.pitch.alea = 0.5f; break;
        case Tag::cymbale:
        case Tag::perc:
        case Tag::misc: break;
    }
    return r;
}

juce::MemoryBlock encoderFlac (const juce::AudioBuffer<float>& a, double sr)
{
    juce::MemoryBlock bloc;
    juce::FlacAudioFormat flac;
    if (! ecrireAudio (flac, std::make_unique<juce::MemoryOutputStream> (bloc, false), a, sr, 24))
        return {};
    return bloc;
}

bool decoderFlac (const juce::MemoryBlock& bloc, juce::AudioBuffer<float>& out, double& sr)
{
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (bloc, false), true));
    if (r == nullptr || r->lengthInSamples <= 0 || r->lengthInSamples > 48000 * 200)
        return false;
    const int canaux = static_cast<int> (std::min<unsigned> (2u, r->numChannels));
    out.setSize (canaux, static_cast<int> (r->lengthInSamples));
    r->read (&out, 0, static_cast<int> (r->lengthInSamples), 0, true, canaux > 1);
    sr = r->sampleRate;
    return true;
}

/** Audio d'un son du kit d'usine, depuis les ressources compilees (kit/<id>.flac). */
bool lireUsineRessource (int index, juce::AudioBuffer<float>& out, double& sr)
{
    int taille = 0;
    const juce::String nom = juce::String (sonUsine (index).id) + "_flac";
    const char* donnees = PatafillDonnees::getNamedResource (nom.toRawUTF8(), taille);
    if (donnees == nullptr || taille <= 0)
        return false;
    juce::MemoryBlock bloc (donnees, static_cast<size_t> (taille));
    return decoderFlac (bloc, out, sr) && out.getNumChannels() > 0;
}

juce::String coupesEnTexte (const std::vector<int>& c)
{
    juce::StringArray a;
    for (int x : c)
        a.add (juce::String (x));
    return a.joinIntoString (",");
}

std::vector<int> coupesDepuis (const juce::String& s)
{
    std::vector<int> c;
    for (auto& t : juce::StringArray::fromTokens (s, ",", ""))
        if (t.isNotEmpty())
            c.push_back (t.getIntValue());
    return c;
}
} // namespace

bool lireUsine (int index, juce::AudioBuffer<float>& out, double& sr) { return lireUsineRessource (index, out, sr); }

Pool::Pool()
{
    formats.registerBasicFormats(); // WAV, AIFF, FLAC, Ogg, MP3 (JUCE_USE_MP3AUDIOFORMAT)
}

std::vector<int> Pool::uids() const
{
    std::vector<int> u;
    for (const auto& s : sons)
        u.push_back (s.uid);
    return u;
}

Pool::Remap Pool::remapDepuis (const std::vector<int>& anciens) const
{
    Remap r (anciens.size(), -1);
    for (size_t i = 0; i < anciens.size(); ++i)
        for (size_t j = 0; j < sons.size(); ++j)
            if (sons[j].uid == anciens[i])
                r[i] = static_cast<int> (j);
    return r;
}

juce::String Pool::nouvelId() const
{
    for (int i = 1;; ++i)
    {
        const auto id = "src" + juce::String (i);
        if (source (id) == nullptr)
            return id;
    }
}

const Source* Pool::source (const juce::String& id) const
{
    for (const auto& s : sources)
        if (s.id == id)
            return &s;
    return nullptr;
}

double Pool::secondesTotal() const
{
    double t = 0.0;
    for (const auto& s : sources)
        if (s.usine < 0 && s.audio != nullptr)
            t += s.audio->getNumSamples() / s.sr;
    return t;
}

std::vector<int> Pool::coupesPour (int index, float sensibilite) const
{
    if (index < 0 || index >= nb())
        return {};
    const auto& s = sons[static_cast<size_t> (index)];
    const auto m = mono (s);
    const auto* so = source (s.source);
    return detecterTransitoires (m.data(), static_cast<int> (m.size()), so != nullptr ? so->sr : 48000.0, sensibilite);
}

std::vector<float> Pool::mono (const Son& s) const
{
    std::vector<float> m;
    const auto* src = source (s.source);
    if (src == nullptr || src->audio == nullptr)
        return m;
    const auto& a = *src->audio;
    const int deb = std::clamp (s.debut, 0, a.getNumSamples());
    const int fin = std::clamp (s.fin, deb, a.getNumSamples());
    m.resize (static_cast<size_t> (fin - deb));
    for (int i = deb; i < fin; ++i)
    {
        float v = 0.0f;
        for (int c = 0; c < a.getNumChannels(); ++c)
            v += a.getSample (c, i);
        m[static_cast<size_t> (i - deb)] = v / static_cast<float> (std::max (1, a.getNumChannels()));
    }
    return m;
}

void Pool::analyserSon (Son& s) const
{
    const auto* src = source (s.source);
    if (src == nullptr)
        return;
    const auto m = mono (s);
    const auto c = analyser (m.data(), static_cast<int> (m.size()), src->sr);
    s.tag = classer (c);
    s.hauteur = c.centroide;
    s.reglages = reglagesDeDepart (s.tag);
}

juce::String Pool::ajouterFichier (const juce::File& fichier, Remap& remap)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (fichier));
    if (r == nullptr)
        return juce::String::fromUTF8 ("format non lu : ") + fichier.getFileName();
    if (r->sampleRate <= 0.0 || r->lengthInSamples <= 0)
        return juce::String::fromUTF8 ("fichier vide : ") + fichier.getFileName();
    const double secondes = static_cast<double> (r->lengthInSamples) / r->sampleRate;
    if (secondes > maxSecondesFichier)
        return fichier.getFileName() + juce::String::fromUTF8 (" : trop long (") + juce::String (secondes, 1)
               + juce::String::fromUTF8 (" s, 30 s au plus par fichier)");
    juce::AudioBuffer<float> a (static_cast<int> (std::min<unsigned> (2u, r->numChannels)), static_cast<int> (r->lengthInSamples));
    r->read (&a, 0, a.getNumSamples(), 0, true, a.getNumChannels() > 1);
    return ajouterAudio (fichier.getFileNameWithoutExtension(), a, r->sampleRate, remap);
}

juce::String Pool::ajouterAudio (const juce::String& nom, const juce::AudioBuffer<float>& audio, double sr, Remap& remap)
{
    const auto avant = uids();
    remap = remapDepuis (avant);
    if (nb() >= maxNbSons)
        return juce::String::fromUTF8 ("pool plein : 128 sons au plus");
    const double secondes = audio.getNumSamples() / sr;
    if (secondesTotal() + secondes > maxSecondesTotal)
        return nom + juce::String::fromUTF8 (" : le pool depasserait 60 s d'audio");

    Source src;
    src.id = nouvelId();
    src.nom = nom;
    src.sr = sr;
    src.audio = std::make_shared<juce::AudioBuffer<float>> (audio);
    src.flac = encoderFlac (audio, sr);
    sources.push_back (std::move (src));

    Son s;
    s.uid = nouvelUid();
    s.nom = nom;
    s.source = sources.back().id;
    s.debut = 0;
    s.fin = audio.getNumSamples();
    analyserSon (s);
    const auto m = mono (s);
    const auto c = analyser (m.data(), static_cast<int> (m.size()), sr);
    const bool boucle = estBoucle (c);
    sons.push_back (s);
    if (boucle)
    {
        sons.back().genre = Genre::boucle;
        sons.back().coupes = detecterTransitoires (m.data(), static_cast<int> (m.size()), sr, sons.back().sensibilite);
        Remap ignore;
        refaireTranches (nb() - 1, ignore);
    }
    remap = remapDepuis (avant);
    return {};
}

void Pool::ajouterUsine()
{
    for (int i = 0; i < nbSonsUsine; ++i)
        ajouterUsine (i); // deja la (bouton "Kit usine" appuye deux fois) ou pool plein : ignore
}

bool Pool::aUsine (int index) const
{
    return index >= 0 && index < nbSonsUsine && source (sonUsine (index).id) != nullptr;
}

bool Pool::ajouterUsine (int i)
{
    if (i < 0 || i >= nbSonsUsine)
        return false;
    const auto& u = sonUsine (i);
    if (source (u.id) != nullptr || nb() >= maxNbSons)
        return false;
    Source src;
    src.id = u.id;
    src.nom = juce::String::fromUTF8 (u.nom);
    src.usine = i;
    src.audio = std::make_shared<juce::AudioBuffer<float>>();
    if (! lireUsine (i, *src.audio, src.sr))
        return false; // ressource absente : ne devrait pas arriver, le kit est compile dans le plugin
    sources.push_back (src);

    Son s;
    s.uid = nouvelUid();
    s.nom = src.nom;
    s.source = src.id;
    s.fin = src.audio->getNumSamples();
    analyserSon (s);
    s.tag = u.tag; // le kit d'usine connait ses tags
    s.reglages = reglagesDeDepart (s.tag);
    sons.push_back (s);
    return true;
}

void Pool::supprimer (int index, Remap& remap)
{
    const auto avant = uids();
    if (index < 0 || index >= nb())
    {
        remap = remapDepuis (avant);
        return;
    }
    const auto src = sons[static_cast<size_t> (index)].source;
    const bool boucle = sons[static_cast<size_t> (index)].genre == Genre::boucle;
    sons.erase (sons.begin() + index);
    if (boucle) // ses tranches partent avec elle
        sons.erase (std::remove_if (sons.begin(), sons.end(), [&] (const Son& s) { return s.source == src && s.genre == Genre::tranche; }), sons.end());
    const bool utilisee = std::any_of (sons.begin(), sons.end(), [&] (const Son& s) { return s.source == src; });
    if (! utilisee)
        sources.erase (std::remove_if (sources.begin(), sources.end(), [&] (const Source& s) { return s.id == src; }), sources.end());
    remap = remapDepuis (avant);
}

void Pool::vider (Remap& remap)
{
    const auto avant = uids();
    sons.clear();
    sources.clear();
    remap = remapDepuis (avant);
}

void Pool::refaireTranches (int indexBoucle, Remap&)
{
    if (indexBoucle < 0 || indexBoucle >= nb())
        return;
    const Son boucle = sons[static_cast<size_t> (indexBoucle)];
    // Retire les anciennes tranches de cette boucle.
    sons.erase (std::remove_if (sons.begin(), sons.end(), [&] (const Son& s) { return s.source == boucle.source && s.genre == Genre::tranche; }), sons.end());
    int pos = 0;
    for (int i = 0; i < nb(); ++i)
        if (sons[static_cast<size_t> (i)].uid == boucle.uid)
            pos = i;

    auto coupes = boucle.coupes;
    std::sort (coupes.begin(), coupes.end());
    coupes.erase (std::unique (coupes.begin(), coupes.end()), coupes.end());
    const int longueur = boucle.fin - boucle.debut;
    std::vector<Son> tranches;
    std::vector<Empreinte> empreintes;
    const auto* src = source (boucle.source);
    const double srSrc = src != nullptr ? src->sr : 48000.0;
    for (size_t k = 0; k < coupes.size(); ++k)
    {
        const int a = std::clamp (coupes[k], 0, longueur);
        const int b = k + 1 < coupes.size() ? std::clamp (coupes[k + 1], 0, longueur) : longueur;
        if (b - a < 64)
            continue;
        if (nb() + static_cast<int> (tranches.size()) >= maxNbSons)
            break;
        Son t;
        t.uid = nouvelUid();
        t.nom = boucle.nom + " " + juce::String (static_cast<int> (tranches.size()) + 1);
        t.source = boucle.source;
        t.genre = Genre::tranche;
        t.debut = boucle.debut + a;
        t.fin = boucle.debut + b;
        // Doublon (ressemblance > 95 % avec une tranche deja gardee) : une boucle rejoue souvent le meme coup.
        const auto m = mono (t);
        const auto e = empreinte (m.data(), static_cast<int> (m.size()), srSrc);
        bool doublon = false;
        for (const auto& autre : empreintes)
            doublon = doublon || ressemblance (e, autre) > 0.95f;
        if (doublon)
            continue;
        empreintes.push_back (e);
        t.nom = boucle.nom + " " + juce::String (static_cast<int> (tranches.size()) + 1);
        analyserSon (t);
        tranches.push_back (t);
    }
    sons.insert (sons.begin() + pos + 1, tranches.begin(), tranches.end());
}

void Pool::changerGenre (int index, Genre g, Remap& remap)
{
    const auto avant = uids();
    if (index >= 0 && index < nb())
    {
        auto& s = sons[static_cast<size_t> (index)];
        if (s.genre != Genre::tranche && g != Genre::tranche && s.genre != g)
        {
            s.genre = g;
            const auto src = s.source;
            if (g == Genre::boucle)
            {
                const auto m = mono (s);
                const auto* so = source (src);
                s.coupes = detecterTransitoires (m.data(), static_cast<int> (m.size()), so != nullptr ? so->sr : 48000.0, s.sensibilite);
                refaireTranches (index, remap);
            }
            else
                sons.erase (std::remove_if (sons.begin(), sons.end(), [&] (const Son& x) { return x.source == src && x.genre == Genre::tranche; }), sons.end());
        }
    }
    remap = remapDepuis (avant);
}

void Pool::redecouper (int index, float sensibilite, Remap& remap)
{
    const auto avant = uids();
    if (index >= 0 && index < nb() && sons[static_cast<size_t> (index)].genre == Genre::boucle)
    {
        auto& s = sons[static_cast<size_t> (index)];
        s.sensibilite = std::clamp (sensibilite, 0.0f, 1.0f);
        const auto m = mono (s);
        const auto* so = source (s.source);
        s.coupes = detecterTransitoires (m.data(), static_cast<int> (m.size()), so != nullptr ? so->sr : 48000.0, s.sensibilite);
        refaireTranches (index, remap);
    }
    remap = remapDepuis (avant);
}

void Pool::appliquerCoupes (int index, std::vector<int> coupes, Remap& remap)
{
    const auto avant = uids();
    if (index >= 0 && index < nb() && sons[static_cast<size_t> (index)].genre == Genre::boucle)
    {
        auto& s = sons[static_cast<size_t> (index)];
        coupes.push_back (0);
        std::sort (coupes.begin(), coupes.end());
        coupes.erase (std::unique (coupes.begin(), coupes.end()), coupes.end());
        s.coupes = coupes;
        refaireTranches (index, remap);
    }
    remap = remapDepuis (avant);
}

std::shared_ptr<DonneesPool> Pool::photo() const
{
    auto p = std::make_shared<DonneesPool>();
    p->info.nb = std::min (nb(), maxSons);
    for (int i = 0; i < p->info.nb; ++i)
    {
        const auto& s = sons[static_cast<size_t> (i)];
        auto& info = p->info.sons[i];
        info.tag = roleMoteur (s.tag);
        info.poids = std::clamp (s.poids, 0.0f, 1.0f);
        info.tirable = s.genre != Genre::boucle && ! s.exclu && s.poids > 0.0f && (typesGen >> static_cast<int> (s.tag) & 1) != 0;
        info.hauteur = s.hauteur;
        info.reglages = s.reglages;
        const auto* src = source (s.source);
        if (src != nullptr && src->audio != nullptr && src->audio->getNumChannels() > 0)
        {
            auto& a = p->audio[i];
            a.g = src->audio->getReadPointer (0);
            a.d = src->audio->getNumChannels() > 1 ? src->audio->getReadPointer (1) : nullptr;
            a.debut = std::clamp (s.debut, 0, src->audio->getNumSamples());
            a.fin = std::clamp (s.fin, a.debut, src->audio->getNumSamples());
            a.sr = src->sr;
            const int moitie = (a.fin - a.debut) / 2;
            a.fonduDebut = std::clamp (static_cast<int> (s.fonduDebut * 0.001 * src->sr), 0, moitie);
            a.fonduFin = std::clamp (static_cast<int> (s.fonduFin * 0.001 * src->sr), 0, moitie);
            if (std::find (p->tampons.begin(), p->tampons.end(), src->audio) == p->tampons.end())
                p->tampons.push_back (src->audio);
        }
        else
            info.tirable = false;
    }
    return p;
}

//==============================================================================
juce::ValueTree Pool::reglagesEnArbre (const ReglagesSon& r)
{
    juce::ValueTree v ("REGLAGES");
    auto plage = [&v] (const char* id, const Plage& p) {
        v.setProperty (id, p.base, nullptr);
        v.setProperty (juce::String (id) + "_a", p.alea, nullptr);
    };
    plage ("pitch", r.pitch);
    plage ("coupe_bas", r.coupeBas);
    plage ("coupe_haut", r.coupeHaut);
    plage ("env_a", r.envA);
    plage ("env_d", r.envD);
    plage ("env_r", r.envR);
    plage ("volume", r.volume);
    plage ("env_s", r.envS);
    plage ("haas", r.haas);
    return v;
}

ReglagesSon Pool::reglagesDepuis (const juce::ValueTree& v)
{
    ReglagesSon r;
    namespace b = bornes;
    auto plage = [&v] (const char* id, Plage& p, float mini, float maxi, float aleaMax) {
        p.base = std::clamp (static_cast<float> (v.getProperty (id, p.base)), mini, maxi);
        p.alea = std::clamp (static_cast<float> (v.getProperty (juce::String (id) + "_a", p.alea)), 0.0f, aleaMax);
        if (! std::isfinite (p.base)) p.base = mini;
        if (! std::isfinite (p.alea)) p.alea = 0.0f;
    };
    plage ("pitch", r.pitch, -b::pitchMax, b::pitchMax, b::largeurMax);
    if (v.hasProperty ("coupe_bas") || ! v.hasProperty ("coupure"))
    {
        plage ("coupe_bas", r.coupeBas, b::coupureMin, b::coupureMax, b::coupureAleaMax);
        plage ("coupe_haut", r.coupeHaut, b::coupureMin, b::coupureMax, b::coupureAleaMax);
    }
    else
    {
        // Ancien format (filtre a mode : passe-bas, passe-haut, passe-bande) : converti en coupe-bas / coupe-haut.
        Plage c { 20000.0f, 0.0f };
        plage ("coupure", c, b::coupureMin, b::coupureMax, b::coupureAleaMax);
        const int mode = std::clamp (static_cast<int> (v.getProperty ("filtre", 0)), 0, 2);
        if (mode == 0)
            r.coupeHaut = c;
        else if (mode == 1)
            r.coupeBas = c;
        else
        {
            r.coupeBas = { std::max (b::coupureMin, c.base * 0.5f), c.alea };
            r.coupeHaut = { std::min (b::coupureMax, c.base * 2.0f), c.alea };
        }
    }
    if (r.coupeHaut.base < r.coupeBas.base)
        std::swap (r.coupeHaut.base, r.coupeBas.base);
    plage ("env_a", r.envA, 0.0f, b::envAMax, 1.0f);
    plage ("env_d", r.envD, b::envDMin, b::envDMax, 1.0f);
    plage ("env_r", r.envR, b::envRMin, b::envRMax, 1.0f);
    plage ("volume", r.volume, b::volumeMin, b::volumeMax, 24.0f);
    plage ("env_s", r.envS, 0.0f, 1.0f, 1.0f);
    plage ("haas", r.haas, -b::haasMax, b::haasMax, b::haasMax);
    return r;
}

juce::ValueTree Pool::enregistrer (bool avecAudio) const
{
    juce::ValueTree v ("POOL");
    v.setProperty ("avec_audio", avecAudio, nullptr);
    v.setProperty ("types_gen", static_cast<int> (typesGen), nullptr);
    v.setProperty ("types_misc", (typesGen >> static_cast<int> (Tag::misc) & 1) != 0, nullptr);
    v.setProperty ("fade_tous_in", fadeTousDebut, nullptr);
    v.setProperty ("fade_tous_out", fadeTousFin, nullptr);
    if (avecAudio)
        for (const auto& s : sources)
        {
            juce::ValueTree t ("SOURCE");
            t.setProperty ("id", s.id, nullptr);
            t.setProperty ("nom", s.nom, nullptr);
            t.setProperty ("sr", s.sr, nullptr);
            t.setProperty ("usine", s.usine, nullptr);
            if (s.usine < 0)
                t.setProperty ("flac", s.flac.toBase64Encoding(), nullptr);
            v.appendChild (t, nullptr);
        }
    for (const auto& s : sons)
    {
        juce::ValueTree t ("SON");
        t.setProperty ("nom", s.nom, nullptr);
        t.setProperty ("source", s.source, nullptr);
        t.setProperty ("genre", nomGenre (s.genre), nullptr);
        t.setProperty ("debut", s.debut, nullptr);
        t.setProperty ("fin", s.fin, nullptr);
        t.setProperty ("tag", static_cast<int> (s.tag), nullptr);
        t.setProperty ("poids", s.poids, nullptr);
        t.setProperty ("exclu", s.exclu, nullptr);
        t.setProperty ("fondu_debut", s.fonduDebut, nullptr);
        t.setProperty ("fondu_fin", s.fonduFin, nullptr);
        t.setProperty ("hauteur", s.hauteur, nullptr);
        t.setProperty ("sensibilite", s.sensibilite, nullptr);
        if (! s.coupes.empty())
            t.setProperty ("coupes", coupesEnTexte (s.coupes), nullptr);
        t.appendChild (reglagesEnArbre (s.reglages), nullptr);
        v.appendChild (t, nullptr);
    }
    return v;
}

void Pool::charger (const juce::ValueTree& v, Remap& remap)
{
    const auto avant = uids();
    typesGen = static_cast<std::uint8_t> (static_cast<int> (v.getProperty ("types_gen", tousLesTypes)) & tousLesTypes);
    // Etat d'avant Misc (vague 5) : la case n'existait pas, elle part cochee.
    if (! v.hasProperty ("types_misc") || static_cast<bool> (v.getProperty ("types_misc")))
        typesGen = static_cast<std::uint8_t> (typesGen | (1 << static_cast<int> (Tag::misc)));
    fadeTousDebut = std::clamp (static_cast<float> (v.getProperty ("fade_tous_in", 0.0f)), 0.0f, 50.0f);
    fadeTousFin = std::clamp (static_cast<float> (v.getProperty ("fade_tous_out", 0.0f)), 0.0f, 200.0f);
    if ((typesGen & ~(1 << static_cast<int> (Tag::cymbale)) & tousLesTypes) == 0)
        typesGen = tousLesTypes; // aucune case : on n'enregistre pas un pool muet
    std::vector<Source> nouvellesSources;
    for (const auto& t : v)
    {
        if (! t.hasType ("SOURCE"))
            continue;
        Source s;
        s.id = t.getProperty ("id").toString();
        s.nom = t.getProperty ("nom").toString();
        s.usine = static_cast<int> (t.getProperty ("usine", -1));
        if (s.id.isEmpty())
            continue;
        // Son d'usine : retrouve par son identifiant (stable), relu depuis le kit compile dans le plugin.
        s.usine = s.usine >= 0 ? indexUsine (s.id.toRawUTF8()) : -1;
        auto lu = std::make_shared<juce::AudioBuffer<float>>();
        if (s.usine >= 0 && lireUsine (s.usine, *lu, s.sr))
            s.audio = lu;
        else
        {
            s.usine = -1;
            if (! s.flac.fromBase64Encoding (t.getProperty ("flac").toString()))
                continue;
            auto a = std::make_shared<juce::AudioBuffer<float>>();
            double sr = 48000.0;
            if (! decoderFlac (s.flac, *a, sr) || a->getNumChannels() == 0)
                continue; // source illisible : ses sons sont ignores
            s.sr = sr;
            s.audio = a;
        }
        nouvellesSources.push_back (std::move (s));
    }

    std::vector<Son> nouveaux;
    for (const auto& t : v)
    {
        if (! t.hasType ("SON") || static_cast<int> (nouveaux.size()) >= maxNbSons)
            continue;
        Son s;
        s.uid = nouvelUid();
        s.nom = t.getProperty ("nom").toString();
        s.source = t.getProperty ("source").toString();
        const auto it = std::find_if (nouvellesSources.begin(), nouvellesSources.end(), [&] (const Source& x) { return x.id == s.source; });
        if (it == nouvellesSources.end())
            continue;
        const int longueur = it->audio->getNumSamples();
        s.genre = genreDepuis (t.getProperty ("genre").toString());
        s.debut = std::clamp (static_cast<int> (t.getProperty ("debut", 0)), 0, longueur);
        s.fin = std::clamp (static_cast<int> (t.getProperty ("fin", longueur)), s.debut, longueur);
        s.tag = sansCymbale (static_cast<Tag> (std::clamp (static_cast<int> (t.getProperty ("tag", 5)), 0, nbTags - 1)));
        s.poids = std::clamp (static_cast<float> (t.getProperty ("poids", 0.5f)), 0.0f, 1.0f);
        s.exclu = static_cast<bool> (t.getProperty ("exclu", false));
        s.fonduDebut = std::clamp (static_cast<float> (t.getProperty ("fondu_debut", 0.0f)), 0.0f, 2000.0f);
        s.fonduFin = std::clamp (static_cast<float> (t.getProperty ("fondu_fin", 0.0f)), 0.0f, 2000.0f);
        s.hauteur = static_cast<float> (t.getProperty ("hauteur", 0.0f));
        s.sensibilite = std::clamp (static_cast<float> (t.getProperty ("sensibilite", 0.5f)), 0.0f, 1.0f);
        s.coupes = coupesDepuis (t.getProperty ("coupes").toString());
        const auto r = t.getChildWithName ("REGLAGES");
        s.reglages = r.isValid() ? reglagesDepuis (r) : reglagesDeDepart (s.tag);
        nouveaux.push_back (s);
    }
    sources = std::move (nouvellesSources);
    sons = std::move (nouveaux);
    remap = remapDepuis (avant);
}

void Pool::appliquerReglagesParNom (const juce::ValueTree& v)
{
    for (const auto& t : v)
    {
        if (! t.hasType ("SON"))
            continue;
        const auto nom = t.getProperty ("nom").toString();
        for (auto& s : sons)
            if (s.nom == nom)
            {
                const auto r = t.getChildWithName ("REGLAGES");
                if (r.isValid())
                    s.reglages = reglagesDepuis (r);
                s.poids = std::clamp (static_cast<float> (t.getProperty ("poids", s.poids)), 0.0f, 1.0f);
                s.exclu = static_cast<bool> (t.getProperty ("exclu", s.exclu));
                s.fonduDebut = std::clamp (static_cast<float> (t.getProperty ("fondu_debut", s.fonduDebut)), 0.0f, 2000.0f);
                s.fonduFin = std::clamp (static_cast<float> (t.getProperty ("fondu_fin", s.fonduFin)), 0.0f, 2000.0f);
                s.tag = sansCymbale (static_cast<Tag> (std::clamp (static_cast<int> (t.getProperty ("tag", static_cast<int> (s.tag))), 0, nbTags - 1)));
            }
    }
}
} // namespace pf
