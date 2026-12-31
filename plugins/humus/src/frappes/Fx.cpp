#include "Fx.h"

namespace humus
{
namespace
{
constexpr float deuxPi = 6.2831853f;
float chute (double secondes, float t60) noexcept { return std::exp (-6.9078f * static_cast<float> (secondes) / std::max (0.01f, t60)); }
float expo (float a, float b, float t) noexcept { return a * std::pow (b / a, t); }
}

void Fx::preparer (double frequence)
{
    sr = static_cast<float> (frequence);
    reverb.prepare (frequence);
    delai.prepare (frequence);
    partCourbe = 1.0f - std::exp (-static_cast<float> (pas) / (0.015f * sr));
    partSortie = 1.0f - std::exp (-1.0f / (0.012f * sr));
    toutCouper();
}

void Fx::toutCouper() noexcept
{
    for (auto& v : voix)
        v = Voix {};
    reverb.reset();
    delai.reset();
    saturG.reset();
    saturD.reset();
    avantControle = 0;
    frappees = 0;
    courbeRecue = courbeLisse = 0.0f;
    courbesRecues = 0;
    std::fill (std::begin (courbesALaNote), std::end (courbesALaNote), 0u);
    caler();
}

/** Les reglages adoucis prennent leur valeur d'un coup : seulement quand rien ne sonne. */
void Fx::caler() noexcept
{
    sortie = frappes::sortieDe (reglages, messages);
    largeur = 2.0f * reglages.espace;
    drive = std::exp2 (4.0f * reglages.saturation);
    compensation = std::pow (drive, -0.55f);
    epaisseur = reglages.epaisseur;
}

void Fx::regler (const ReglagesFrappes& r, const MessagesFrappes& m) noexcept
{
    reglages = frappes::assainir (r);
    messages = m;
}

void Fx::courbe (float valeur) noexcept
{
    courbeRecue = frappes::borner (valeur, 0.0f, 1.0f, courbeRecue);
    ++courbesRecues;
}

void Fx::transport (double bpm, double noiresParMesure) noexcept
{
    tempo = std::isfinite (bpm) && bpm > 0.0 ? std::clamp (bpm, 20.0, 999.0) : 120.0;
    mesure = std::isfinite (noiresParMesure) && noiresParMesure > 0.0 ? std::clamp (noiresParMesure, 1.0, 16.0) : 4.0;
}

void Fx::eteindre (Voix& v, float secondes) noexcept
{
    v.tenue = false;
    v.pasFondu = std::max (v.pasFondu, 1.0f / (secondes * sr));
}

int Fx::frapper (int numero, float velocite, bool seule) noexcept
{
    const int effet = effetDe (numero);
    if (effet < 0 || effet == coupure)
        return -1;
    if (! sonne())
        caler();
    Voix* libre = nullptr;
    for (auto& v : voix)
    {
        if (! v.active)
        {
            if (libre == nullptr)
                libre = &v;
        }
        else if (v.effet == effet)
            eteindre (v, 0.006f); // le meme effet repart : l'ancien s'efface
        else if (effet == impact && (v.effet == montee || v.effet == bruitMontant || v.effet == coupInverse))
            eteindre (v, 0.01f); // l'impact ferme ce qui montait vers lui, meme si une note traine
    }
    if (libre == nullptr)
    {
        libre = &voix[0];
        for (auto& v : voix)
            if (v.age > libre->age)
                libre = &v;
    }
    const auto place = static_cast<size_t> (libre - voix.data());
    const auto piece = static_cast<size_t> (pieceDe (effet));
    *libre = Voix {};
    auto& v = *libre;
    v.active = v.tenue = true;
    v.seule = seule;
    v.effet = effet;
    v.numero = numero;
    v.force = frappes::forceDe (velocite, reglages, messages);
    v.accord = reglages.pieces[piece].hauteur + frappes::accordDe (reglages, messages);
    v.temps = frappes::tempsDe (reglages, static_cast<int> (piece));
    v.graine = (++frappees * 2654435761u) | 1u;
    static constexpr float departs[4] = { 0.0f, 0.37f, 0.71f, 0.13f };
    std::copy (std::begin (departs), std::end (departs), std::begin (v.phase));
    courbesALaNote[place] = courbesRecues;
    controler (v);
    v.niveau += v.pasNiveau * static_cast<float> (pas); // la premiere valeur est prise d'un coup : l'attaque reste franche
    v.pasNiveau = 0.0f;
    return static_cast<int> (piece);
}

void Fx::noteOff (int numero) noexcept
{
    for (auto& v : voix)
        if (v.active && v.tenue && v.numero == numero)
            relacher (v);
}

void Fx::relacher (Voix& v) noexcept
{
    v.tenue = false;
    switch (v.effet)
    {
        case coupInverse: case montee: case bruitMontant: eteindre (v, 0.012f); break; // la fin de la note est le temps vise
        case bruitDescendant: case balayage: eteindre (v, 0.12f); break;
        default: break; // les autres finissent seuls
    }
}

double Fx::dureeEnNoires (const Voix& v) const noexcept
{
    const double mesures = v.effet == coupInverse ? 1.0 : (v.effet == balayage ? 8.0 : 4.0);
    return mesures * mesure * static_cast<double> (v.temps);
}

void Fx::toutEteindre() noexcept
{
    for (auto& v : voix)
        if (v.active)
            eteindre (v, 0.005f);
}

void Fx::toutRelacher() noexcept
{
    for (auto& v : voix)
        if (v.active && v.tenue)
            eteindre (v, 0.05f);
}

bool Fx::sonne() const noexcept
{
    for (const auto& v : voix)
        if (v.active)
            return true;
    return ! reverb.dort();
}

float Fx::bruit (Voix& v) noexcept
{
    v.graine = v.graine * 1664525u + 1013904223u;
    return static_cast<float> (static_cast<std::int32_t> (v.graine)) * (1.0f / 2147483648.0f);
}

/** Toutes les 16 echantillons : hauteurs, filtre, niveaux, ou en est la montee. */
void Fx::controler (Voix& v) noexcept
{
    const auto place = static_cast<size_t> (&v - voix.data());
    const auto& piece = reglages.pieces[static_cast<size_t> (pieceDe (v.effet))];
    const double s = static_cast<double> (v.age) / static_cast<double> (sr); // secondes depuis la frappe
    const float clairVise = 4.0f * (piece.couleur - 0.5f) + 4.0f * (reglages.eclat - 0.5f); // deux octaves de chaque cote
    v.clair += (clairVise - v.clair) * (v.age == 0 ? 1.0f : partCourbe);
    const float clair = std::exp2 (v.clair);
    const float rapport = std::exp2 (v.accord / 12.0f);
    const float sEntree = static_cast<float> (s);
    float frequence = 1000.0f, q = 0.7f, hz = 100.0f, niveau = 0.0f;

    // Une montee suit la courbe des qu'elle bouge (Compost l'envoie en x^2) ; sinon elle compte les temps.
    const auto avancer = [&] (double longueurEnNoires)
    {
        if (courbesRecues - courbesALaNote[place] >= 3u)
            v.suitCourbe = true;
        const float vise = v.suitCourbe ? std::sqrt (courbeLisse)
                                        : static_cast<float> (std::min (1.0, v.noires / (longueurEnNoires * static_cast<double> (v.temps))));
        v.avance += (vise - v.avance) * (v.age == 0 ? 1.0f : std::min (1.0f, 4.0f * partCourbe));
        return v.avance;
    };

    switch (v.effet)
    {
        case impact:
        {
            // Un corps qui tombe d'une octave et demie, un souffle qui se ferme, beaucoup de piece.
            hz = (38.0f + 85.0f * std::exp (-sEntree / 0.07f)) * rapport;
            v.corps = 0.9f * chute (s, 1.9f * v.temps);
            v.souffle = 0.55f * chute (s, 1.5f * v.temps);
            frequence = 180.0f + 7000.0f * std::exp (-sEntree / (0.22f * v.temps));
            niveau = 1.0f;
            v.envoi = 0.55f;
            if (s > 2.2 * static_cast<double> (v.temps))
                v.active = false;
            break;
        }
        case coupInverse:
        {
            // Une cymbale a l'envers : rien, puis tout, sur une mesure.
            const float x = static_cast<float> (std::min (1.0, v.noires / (mesure * static_cast<double> (v.temps))));
            v.souffle = 0.85f;
            v.scies = 0.10f;
            hz = 415.0f * rapport;
            frequence = expo (1500.0f, 7500.0f, x);
            niveau = std::pow (x, 3.2f);
            v.envoi = 0.2f;
            break;
        }
        case roulement:
        {
            // Une caisse seche, plus claire a mesure que les coups forcissent.
            hz = (175.0f + 60.0f * std::exp (-sEntree / 0.012f)) * rapport;
            v.corps = 0.45f * chute (s, 0.16f * v.temps);
            v.souffle = 0.8f * chute (s, 0.22f * v.temps);
            frequence = expo (1400.0f, 5200.0f, v.force);
            niveau = 0.75f;
            v.envoi = 0.12f;
            if (s > 0.3 * static_cast<double> (v.temps))
                v.active = false;
            break;
        }
        case montee:
        {
            // Des scies desaccordees qui grimpent de deux octaves pendant que le filtre s'ouvre.
            const float x = avancer (4.0 * mesure);
            hz = 110.0f * std::exp2 (2.0f * x) * rapport;
            v.scies = 0.42f;
            v.souffle = 0.10f * x;
            frequence = expo (300.0f, 9000.0f, x);
            q = 1.6f;
            niveau = 0.06f + 0.94f * x * x;
            v.envoi = 0.25f;
            break;
        }
        case bruitMontant:
        {
            const float x = avancer (4.0 * mesure);
            v.souffle = 0.95f;
            frequence = expo (280.0f, 9500.0f, x);
            q = 1.1f + 1.4f * x;
            niveau = 0.04f + 0.96f * x * x;
            v.envoi = 0.3f;
            break;
        }
        case bruitDescendant:
        {
            const float x = static_cast<float> (v.noires / (2.0 * mesure * static_cast<double> (v.temps)));
            v.souffle = 0.8f;
            frequence = expo (9000.0f, 160.0f, std::min (1.0f, x));
            q = 0.9f;
            niveau = std::exp (-3.0f * x) * std::min (1.0f, sEntree / 0.004f + 0.25f);
            v.envoi = 0.35f;
            if (niveau < 1.0e-4f)
                v.active = false;
            break;
        }
        case echo:
        {
            // Un coup bref et creux : c'est l'echo, a la croche pointee, qu'on entend.
            hz = 220.0f * rapport;
            v.scies = 0.5f * chute (s, 0.20f * v.temps);
            v.souffle = 0.35f * chute (s, 0.05f * v.temps);
            frequence = 500.0f + 3500.0f * std::exp (-sEntree / 0.05f);
            q = 2.0f;
            niveau = 1.0f;
            v.envoi = 0.15f;
            v.envoiEcho = 0.9f;
            if (s > 0.5 * static_cast<double> (v.temps))
                v.active = false;
            break;
        }
        case descente808:
        {
            // La 808 qui tombe : une mesure, du la grave au bord de l'audible.
            const float x = static_cast<float> (v.noires / (mesure * static_cast<double> (v.temps)));
            hz = expo (110.0f, 32.0f, std::min (1.0f, x)) * rapport;
            v.corps = 0.95f * (x < 0.6f ? 1.0f : std::exp (-9.0f * (x - 0.6f)));
            niveau = 1.0f;
            if (x > 1.6f)
                v.active = false;
            break;
        }
        case balayage:
        {
            // Aller-retour : quatre mesures vers le haut, quatre vers le bas.
            if (courbesRecues - courbesALaNote[place] >= 3u)
                v.suitCourbe = true;
            const double tour = v.noires / (4.0 * mesure * static_cast<double> (v.temps));
            const double dansLeTour = tour - 2.0 * std::floor (0.5 * tour);
            const float vise = v.suitCourbe ? courbeLisse : static_cast<float> (dansLeTour <= 1.0 ? dansLeTour : 2.0 - dansLeTour);
            v.avance += (vise - v.avance) * (v.age == 0 ? 1.0f : std::min (1.0f, 4.0f * partCourbe));
            v.souffle = 0.7f;
            frequence = expo (350.0f, 7000.0f, v.avance);
            q = 2.2f;
            niveau = (0.12f + 0.45f * v.avance) * std::min (1.0f, sEntree / 0.3f);
            v.envoi = 0.3f;
            break;
        }
        default: v.active = false; break;
    }

    frequence = std::clamp (frequence * clair * std::sqrt (rapport), 40.0f, 0.45f * sr);
    for (auto& f : v.filtre)
        f.regle (sr, frequence, q);
    // La scie du milieu, deux autres autour, plus ecartees avec la macro Epaisseur ; et le corps.
    const float ecart = 0.004f + 0.018f * epaisseur;
    static constexpr float place3[3] = { 0.0f, 1.0f, -1.0f };
    for (size_t i = 0; i < 3; ++i)
        v.increment[i] = std::min (0.24f, hz * (1.0f + ecart * place3[i]) / sr);
    if (v.effet == coupInverse) // le metal : des rapports qui ne sont pas des harmoniques
        for (size_t i = 0; i < 3; ++i)
            v.increment[i] = std::min (0.24f, hz * (i == 0 ? 1.0f : (i == 1 ? 1.4827f : 2.546f)) * 3.0f / sr);
    v.increment[3] = std::min (0.24f, hz / sr);
    const float corpsEnPlus = 1.0f + 0.35f * epaisseur;
    v.corps *= corpsEnPlus;
    const float vise = niveau * (0.35f + 0.65f * v.force) * frappes::gainDe (piece.niveau);
    v.pasNiveau = (vise - v.niveau) / static_cast<float> (pas);
}

void Fx::rendre (float* gauche, float* droite, int nombre) noexcept
{
    const float sortieVisee = frappes::sortieDe (reglages, messages);
    const float largeurVisee = 2.0f * reglages.espace;
    const float driveVise = std::exp2 (4.0f * reglages.saturation), compensationVisee = std::pow (driveVise, -0.55f);
    for (int n = 0; n < nombre; ++n)
    {
        if (avantControle <= 0)
        {
            avantControle = pas;
            courbeLisse += (courbeRecue - courbeLisse) * partCourbe;
            epaisseur += (reglages.epaisseur - epaisseur) * partCourbe;
            for (auto& v : voix)
                if (v.active)
                {
                    if (v.seule && v.tenue && v.noires >= dureeEnNoires (v))
                        relacher (v);
                    v.niveau = std::max (0.0f, v.niveau);
                    if (v.age > 0)
                        controler (v);
                }
            // La piece : grande et sombre. Les envois suivent la macro Espace.
            reverb.regler (0.72f, 0.38f);
            delai.regler (0.75 * 60.0 / tempo, 0.55f);
        }
        --avantControle;

        float g = 0.0f, d = 0.0f, rg = 0.0f, rd = 0.0f, eg = 0.0f, ed = 0.0f;
        for (auto& v : voix)
        {
            if (! v.active)
                continue;
            float corps = 0.0f, scies = 0.0f;
            if (v.corps > 0.0f)
            {
                corps = v.satur.tanh (1.6f * std::sin (deuxPi * v.phase[3])) * 0.85f * v.corps;
                v.phase[3] += v.increment[3];
                v.phase[3] -= std::floor (v.phase[3]);
            }
            if (v.scies > 0.0f)
                for (size_t i = 0; i < 3; ++i)
                {
                    const float dt = v.increment[i], t = v.phase[i];
                    float x = 2.0f * t - 1.0f;
                    if (t < dt) { const float u = t / dt; x -= u + u - u * u - 1.0f; }
                    else if (t > 1.0f - dt) { const float u = (t - 1.0f) / dt; x -= u * u + u + u + 1.0f; }
                    scies += x;
                    v.phase[i] = t + dt >= 1.0f ? t + dt - 1.0f : t + dt;
                }
            scies *= 0.6f * v.scies;
            const float commun = bruit (v), cote = bruit (v);
            v.filtre[0].traite (scies + v.souffle * (0.8f * commun + 0.6f * cote));
            v.filtre[1].traite (scies + v.souffle * (0.8f * commun - 0.6f * cote));
            const bool haut = v.effet == coupInverse;
            const bool bande = v.effet == bruitMontant || v.effet == balayage || v.effet == roulement;
            float a = haut ? v.filtre[0].haut : (bande ? 1.6f * v.filtre[0].bande : v.filtre[0].bas);
            float b = haut ? v.filtre[1].haut : (bande ? 1.6f * v.filtre[1].bande : v.filtre[1].bas);
            v.niveau += v.pasNiveau;
            if (v.pasFondu > 0.0f)
            {
                v.fondu -= v.pasFondu;
                if (v.fondu <= 0.0f)
                {
                    v.active = false;
                    continue;
                }
            }
            const float gain = v.niveau * v.fondu;
            a *= gain;
            b *= gain;
            corps *= gain;
            g += a + corps;
            d += b + corps;
            rg += (a + 0.3f * corps) * v.envoi;
            rd += (b + 0.3f * corps) * v.envoi;
            eg += a * v.envoiEcho;
            ed += b * v.envoiEcho * 0.4f;
            ++v.age;
            v.noires += tempo / (60.0 * static_cast<double> (sr));
        }

        largeur += (largeurVisee - largeur) * partSortie;
        drive += (driveVise - drive) * partSortie;
        compensation += (compensationVisee - compensation) * partSortie;
        float echoG = 0.0f, echoD = 0.0f;
        delai.traite (eg, ed, echoG, echoD);
        g += echoG;
        d += echoD;
        reverb.traite ((rg + 0.25f * echoG) * largeur, (rd + 0.25f * echoD) * largeur, g, d);
        const float m = 0.5f * (g + d), c = 0.5f * (g - d) * largeur;
        g = saturG.tanh ((m + c) * drive) * compensation;
        d = saturD.tanh ((m - c) * drive) * compensation;
        sortie += (sortieVisee - sortie) * partSortie;
        if (std::abs (sortieVisee - sortie) < 1.0e-6f)
            sortie = sortieVisee;
        g *= sortie;
        d *= sortie;
        if (! std::isfinite (g) || ! std::isfinite (d))
        {
            toutCouper(); // filet : ne doit jamais arriver
            g = d = 0.0f;
        }
        gauche[n] = std::clamp (g, -1.0f, 1.0f);
        droite[n] = std::clamp (d, -1.0f, 1.0f);
    }
}
} // namespace humus
