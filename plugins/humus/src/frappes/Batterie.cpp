#include "Batterie.h"

#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

// Les tris de sons ci-dessous ont un cas par defaut voulu : un son ajoute a la Drum Machine tombe dans les percussions.
#if defined(__GNUC__) || defined(__clang__)
 #pragma GCC diagnostic ignored "-Wswitch-enum"
#endif

namespace humus
{
using Son = droz::kit::Son;

const char* Batterie::nomDuKit (int r) noexcept
{
    return r >= 0 && r < nombreDeKits() ? ddm::usine::kits()[static_cast<size_t> (r)].nom : "";
}

const char* Batterie::identifiantDuKit (int r) noexcept
{
    return r >= 0 && r < nombreDeKits() ? ddm::usine::kits()[static_cast<size_t> (r)].id : "";
}

int Batterie::rangDuKit (const char* id) noexcept
{
    const auto& tous = ddm::usine::kits();
    for (size_t i = 0; i < tous.size(); ++i)
        if (std::strcmp (tous[i].id, id) == 0)
            return static_cast<int> (i);
    return -1;
}

Piece Batterie::pieceDe (Son s) noexcept
{
    switch (s)
    {
        case Son::kick: case Son::kickFantome: return pKick;
        case Son::snare: case Son::snareFantome: return pCaisse;
        case Son::clap: return pClap;
        case Son::rim: return pRim;
        case Son::hatFerme: case Son::hatPedale: case Son::hatOuvert:
        case Son::shaker: case Son::cabasa: case Son::tambourin: return pCharleys;
        case Son::ride: case Son::clocheRide: return pRide;
        case Son::crash: return pCrash;
        default: return pToms; // toms et percussions
    }
}

namespace
{
// Part de chaque son dans la piece et dans l'echo, d'apres la Drum Machine (`envoiReverb` et `envoiDelai`, src/Modele.cpp,
// qui depend de JUCE). Le grave et les cymbales restent secs.
float partReverb (Son s) noexcept
{
    switch (s)
    {
        case Son::kick: case Son::kickFantome: return 0.0f;
        case Son::snare: case Son::clap: case Son::glitch: return 1.0f;
        case Son::rim: return 0.85f;
        case Son::snareFantome: case Son::crash: case Son::peau: return 0.55f;
        case Son::hatFerme: case Son::hatPedale: case Son::hatOuvert: case Son::ride: return 0.25f;
        case Son::shaker: case Son::cabasa: case Son::tambourin: case Son::tom: case Son::tomBasse: case Son::tomAigu: return 0.4f;
        default: return 0.7f;
    }
}
float partDelai (Son s) noexcept
{
    switch (s)
    {
        case Son::kick: case Son::kickFantome: case Son::crash: case Son::ride: case Son::hatPedale: case Son::hatOuvert: case Son::tomBasse: return 0.0f;
        case Son::rim: case Son::glitch: return 1.0f;
        case Son::snare: case Son::snareFantome: case Son::hatFerme: case Son::peau: return 0.25f;
        default: return 0.5f;
    }
}

/** La macro qui rend un son plus sombre ou plus clair, selon sa machine (ddm::info). */
size_t macroCouleur (ddm::Machine m, Son s) noexcept
{
    using M = ddm::Machine;
    if (m == M::snareFantome && s == Son::rim)
        return 2; // un rim n'a presque pas de bruit a colorer : c'est la durete du bois qui s'entend
    switch (m)
    {
        case M::kick: case M::lame: case M::fm: return 7;
        case M::kickFantome: case M::cymbale: return 2;
        case M::snare: case M::snareFantome: case M::grains: return 3;
        case M::clap: case M::hat: return 4;
        case M::tole: return 1;
        default: return 6; // peau
    }
}
} // namespace

const Batterie::KitPret& Batterie::preparerKit (int r)
{
    static std::mutex verrou;
    static std::vector<std::unique_ptr<const KitPret>> prets (ddm::usine::kits().size());
    const std::lock_guard<std::mutex> garde (verrou);
    auto& place = prets[static_cast<size_t> (r)];
    if (place != nullptr)
        return *place;

    const auto& k = ddm::usine::kits()[static_cast<size_t> (r)];
    auto pret = std::make_unique<KitPret>();
    auto& p = pret->reglages.pistes;
    pret->taille = k.taille;
    pret->ton = k.ton;
    for (int i = 0; i < ddm::nbPistes; ++i)
    {
        const auto n = static_cast<size_t> (i);
        const auto* s = ddm::usine::trouverSon (k.sons[i]);
        if (s == nullptr)
            continue;
        p[n].son = ddm::usine::roleSon (i, s);
        pret->macros[n] = ddm::usine::poserSon (p[n], *s, false);
        for (size_t j = 0; j < n; ++j)
            if (p[j].active != 0 && p[j].note == p[n].note)
                p[n].note = 255; // deux pistes du meme son : la premiere repond a la note
        pret->niveaux[n] = std::pow (10.0f, k.niveaux[i] * 0.05f);
        pret->reverbs[n] = std::sqrt (std::clamp (k.reverb * partReverb (p[n].son), 0.0f, 1.0f));
        pret->delais[n] = std::sqrt (std::clamp (k.delai * partDelai (p[n].son), 0.0f, 1.0f));
    }
    const auto lier = [&p] (size_t piste, size_t origine, ddm::Machine m) {
        if (p[piste].active != 0 && p[piste].machine == m && p[origine].active != 0)
            p[piste].varianteDe = static_cast<std::int8_t> (origine);
    };
    lier (1, 0, ddm::Machine::kickFantome);
    lier (3, 2, ddm::Machine::snareFantome);
    lier (12, 2, ddm::Machine::snareFantome);
    if (p[6].active != 0 && p[4].active != 0)
        p[6].coupePar = 4; // le charley ferme coupe l'ouvert
    for (size_t i = 0; i < p.size(); ++i)
        if (p[i].active != 0)
        {
            const int m = p[i].varianteDe;
            ddm::usine::peser (p[i], pret->macros[i], m >= 0 ? &p[static_cast<size_t> (m)] : nullptr,
                               m >= 0 ? &pret->macros[static_cast<size_t> (m)] : nullptr);
        }
    place = std::move (pret);
    return *place;
}

void Batterie::preparer (double frequence)
{
    moteur.prepare (frequence);
    teuf.preparer (frequence);
    pasVolume = 1.0f - std::exp (static_cast<float> (-1.0 / (0.005 * frequence)));
    volumeTeuf = commun.volume;
    if (kit() < 0)
        poserKit (0);
    joue = nullptr; // le rendu suivant reprend le kit
}

void Batterie::poserKit (int r)
{
    r = std::clamp (r, 0, nombreDeKits() - 1);
    demande.store (&preparerKit (r), std::memory_order_release);
    rang.store (r);
}

void Batterie::prendreKit() noexcept
{
    const auto* k = demande.load (std::memory_order_acquire);
    if (k == nullptr || k == joue)
        return;
    joue = k;
    moteur.configurer (k->reglages, {}, 0);
    appliquer();
}

void Batterie::regler (const ReglagesFrappes& r, const MessagesFrappes& m) noexcept
{
    reglages = frappes::assainir (r);
    messages = m;
    prendreKit();
    appliquer();
}

void Batterie::transport (double bpm) noexcept
{
    const double t = std::isfinite (bpm) && bpm > 0.0 ? std::clamp (bpm, 20.0, 999.0) : 120.0;
    tempo = t;
    secondesDelai = 0.75 * 60.0 / t; // la croche pointee
}

void Batterie::appliquer() noexcept
{
    if (joue == nullptr)
        return;
    const auto& r = reglages;
    // Eclat : a gauche le filtre du kit se ferme ; a droite chaque son s'eclaircit (le filtre du kit y couperait le grave).
    const float eclat = 2.0f * (r.eclat - 0.5f) - (1.0f - messages.eclat);
    commun.filtre = std::clamp (eclat, -1.0f, 0.0f);
    const float clair = 0.5f * std::max (0.0f, eclat);
    commun.disto = 0.6f * r.saturation;
    commun.grave = 0.5f * r.epaisseur;
    commun.clipper = 0.4f * r.epaisseur;
    commun.largeur = 2.0f * r.espace;
    commun.volume = frappes::sortieDe (r, messages);
    commun.taille = joue->taille;
    commun.ton = joue->ton;
    commun.secondesDelai = secondesDelai;
    const float envoi = std::sqrt (2.0f * r.espace); // les envois sont au carre dans la Drum Machine
    for (size_t i = 0; i < pistes.size(); ++i)
    {
        const auto& p = joue->reglages.pistes[i];
        const auto& piece = r.pieces[static_cast<size_t> (pieceDe (p.son))];
        auto& q = pistes[i];
        q.macros = joue->macros[i];
        auto& couleur = q.macros[macroCouleur (p.machine, p.son)];
        couleur = std::clamp (couleur + (piece.couleur - 0.5f) + clair, 0.0f, 1.0f);
        q.niveau = joue->niveaux[i] * frappes::gainDe (piece.niveau);
        q.reverb = joue->reverbs[i] * envoi;
        q.delai = joue->delais[i] * envoi;
    }
    moteur.regler (pistes, commun);
}

int Batterie::noteOn (int numero, float velocite) noexcept
{
    prendreKit();
    float transpose = 0.0f;
    const int piste = moteur.pisteDeNote (numero, transpose);
    if (piste < 0)
        return -1;
    const auto son = moteur.piste (piste).son;
    const int piece = pieceDe (son);
    if (son == Son::kick && saveur > 0) // les notes fantomes restent au kit : un kick de teuf couperait la basse du precedent
    {
        // Les macros du role gardent leur sens : Saturation pousse plus fort, Epaisseur ajoute la note pure, Couleur et Eclat
        // ouvrent ou ferment les filtres.
        const auto& r = reglages;
        const auto& p = r.pieces[pKick];
        auto k = saveursKick[static_cast<size_t> (saveur)].reglages;
        k.pousse += 10.0f * r.saturation;
        k.sub += 0.35f * r.epaisseur;
        k.gain += 4.0f * r.saturation; // la premiere saturation rend moins fort quand on la pousse
        const float eclat = 2.0f * (r.eclat - 0.5f) - (1.0f - messages.eclat);
        teuf.jouer (k, tempo, frappes::forceDe (velocite, r, messages), transpose + p.hauteur + frappes::accordDe (r, messages),
                    frappes::tempsDe (r, pKick), 3.0f * (p.couleur - 0.5f) + 1.5f * eclat);
        return piece;
    }
    if (son == Son::kick)
        teuf.toutCouper(); // on vient de revenir au kick du kit : la longue basse ne reste pas dessous
    moteur.jouer (piste, frappes::forceDe (velocite, reglages, messages),
                  transpose + reglages.pieces[static_cast<size_t> (piece)].hauteur + frappes::accordDe (reglages, messages),
                  frappes::tempsDe (reglages, piece));
    return piece;
}

void Batterie::rendre (float* gauche, float* droite, int nombre) noexcept
{
    prendreKit();
    std::fill_n (gauche, nombre, 0.0f);
    std::fill_n (droite, nombre, 0.0f);
    float* sorties[ddm::Moteur::nbBus][2] {};
    sorties[0][0] = gauche;
    sorties[0][1] = droite;
    moteur.rendre (sorties, nombre, nullptr, -1.0, 0.0);
    const float volume = commun.volume * frappes::gainDe (reglages.pieces[pKick].niveau); // suivi en direct, comme celui du kit
    if (saveur == 0 && ! teuf.sonne())
    {
        volumeTeuf = volume;
        return;
    }
    // Le kick de teuf s'ajoute au kit, au centre, puis un genou retient la somme sous 1.
    constexpr int tranche = 64;
    float mono[tranche];
    for (int fait = 0; fait < nombre; fait += tranche)
    {
        const int n = std::min (tranche, nombre - fait);
        std::fill_n (mono, n, 0.0f);
        teuf.ajouter (mono, n);
        for (int i = 0; i < n; ++i)
        {
            volumeTeuf += (volume - volumeTeuf) * pasVolume;
            for (float* s : { gauche + fait + i, droite + fait + i })
            {
                const float x = *s + mono[i] * volumeTeuf, a = std::abs (x);
                *s = a <= 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.0f), x);
            }
        }
    }
}
} // namespace humus
