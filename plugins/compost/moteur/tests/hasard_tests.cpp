// Tests du hasard a compteur (vecteurs de reference publies) et du calcul reproductible.
#include "essais.h"

#include "compost/calcul.h"
#include "compost/hasard.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>

namespace
{
using namespace compost;
using Mots = std::array<std::uint32_t, 4>;

// Proche a "tolerance" pres, en valeur relative.
bool proche (double a, double b, double tolerance)
{
    return std::abs (a - b) <= tolerance * std::max (1.0, std::abs (b));
}
}

void essaisHasard (const std::filesystem::path&, const std::filesystem::path&)
{
    // Vecteurs de reference de Random123 (tests/kat_vectors, lignes "philox4x32 10").
    verifier (philox4x32 ({ 0, 0, 0, 0 }, { 0, 0 }) == Mots { 0x6627e8d5u, 0xe169c58du, 0xbc57ac4cu, 0x9b00dbd8u },
              "Philox4x32-10 : vecteur de reference, tout a zero");
    verifier (philox4x32 ({ 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu }, { 0xffffffffu, 0xffffffffu })
                  == Mots { 0x408f276du, 0x41c83b0eu, 0xa20bc7c6u, 0x6d5451fdu },
              "Philox4x32-10 : vecteur de reference, tout a un");
    verifier (philox4x32 ({ 0x243f6a88u, 0x85a308d3u, 0x13198a2eu, 0x03707344u }, { 0xa4093822u, 0x299f31d0u })
                  == Mots { 0xd16cfe09u, 0x94fdccebu, 0x5001e420u, 0x24126ea1u },
              "Philox4x32-10 : vecteur de reference, decimales de pi");

    // La cle : rangement des champs, stable a vie.
    Cle cle;
    cle.graine = 0x299f31d0a4093822ull;
    cle.role = 0x243f;
    cle.usage = static_cast<Usage> (0x6a88);
    cle.section = 0x85a308d3u;
    cle.mesure = 0x13198a2eu;
    cle.pas = 0x03707344u;
    const auto t = tirer (cle);
    verifier (t.mots == Mots { 0xd16cfe09u, 0x94fdccebu, 0x5001e420u, 0x24126ea1u },
              "cle : compteur = (role x 65536 + usage, section, mesure, pas), graine poids faible d'abord");
    verifier (t.entier() == 0xd16cfe0994fdccebull && t.entier (1) == 0x5001e42024126ea1ull && t.entier (7) == t.entier(),
              "deux entiers de 64 bits par tirage");
    verifier (t.unite() == static_cast<double> (0xd16cfe0994fdccebull >> 11) / 9007199254740992.0, "unite : les 53 bits de poids fort");

    // Sans etat : la meme cle redonne le meme tirage, et chaque champ compte.
    std::set<std::uint64_t> vus;
    bool dansUnite = true;
    double somme = 0.0;
    const int n = 4096;
    for (int i = 0; i < n; ++i)
    {
        Cle k;
        k.graine = 20261201;
        k.mesure = static_cast<std::uint32_t> (i);
        const double u = tirer (k).unite();
        dansUnite = dansUnite && u >= 0.0 && u < 1.0;
        somme += u;
        vus.insert (tirer (k).entier());
    }
    verifier (dansUnite && vus.size() == static_cast<size_t> (n), "4096 mesures : 4096 tirages differents, tous dans [0, 1)");
    verifier (std::abs (somme / n - 0.5) < 0.02, "moyenne des tirages proche de 0,5 (" + std::to_string (somme / n) + ")");
    Cle base;
    base.graine = 7;
    const auto reference = tirer (base).entier();
    auto autre = base;
    bool tousDifferents = true;
    autre.graine = 8;                              tousDifferents &= tirer (autre).entier() != reference; autre = base;
    autre.role = 1;                                tousDifferents &= tirer (autre).entier() != reference; autre = base;
    autre.section = 1;                             tousDifferents &= tirer (autre).entier() != reference; autre = base;
    autre.mesure = 1;                              tousDifferents &= tirer (autre).entier() != reference; autre = base;
    autre.pas = 1;                                 tousDifferents &= tirer (autre).entier() != reference; autre = base;
    autre.usage = static_cast<Usage> (2);          tousDifferents &= tirer (autre).entier() != reference; autre = base;
    autre.graine = 7ull + (1ull << 32);            tousDifferents &= tirer (autre).entier() != reference;
    verifier (tousDifferents && tirer (base).entier() == reference, "chaque champ de la cle change le tirage ; la meme cle le redonne");

    // Calcul reproductible : memes valeurs que la bibliotheque mathematique a 1e-14 pres, et des
    // valeurs exactes aux points remarquables.
    bool logs = true, exps = true;
    for (int i = 1; i <= 2000; ++i)
    {
        const double x = static_cast<double> (i) * static_cast<double> (i) * 1.37e-5;
        logs = logs && proche (logarithme (x), std::log (x), 1e-14);
        const double y = (static_cast<double> (i) - 1000.0) * 0.7;
        exps = exps && proche (exponentielle (y) / std::exp (y), 1.0, 1e-14);
    }
    verifier (logs, "logarithme : comme std::log a 1e-14 pres sur 2000 valeurs");
    verifier (exps, "exponentielle : comme std::exp a 1e-14 pres sur 2000 valeurs");
    verifier (logarithme (1.0) == 0.0 && exponentielle (0.0) == 1.0 && logarithme2 (8.0) == 3.0 && logarithme2 (0.25) == -2.0,
              "valeurs exactes : ln 1, e^0, log2 8, log2 1/4");
    verifier (std::isinf (logarithme (0.0)) && logarithme (0.0) < 0 && std::isinf (logarithme (-1.0)) && exponentielle (-1000.0) == 0.0
                  && std::isinf (exponentielle (1000.0)) && exponentielle (-745.0) > 0.0,
              "bornes : ln 0, ln d'un negatif, exponentielles hors du domaine des doubles");
    verifier (proche (exponentielle (logarithme (1e-300)), 1e-300, 1e-13) && proche (logarithme (exponentielle (700.0)), 700.0, 1e-14),
              "aller et retour aux extremes");
}
