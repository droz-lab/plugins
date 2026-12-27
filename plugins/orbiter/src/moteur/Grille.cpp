#include "Grille.h"

#include "compost/progression.h"
#include "compost/savoir.h"

#include <cstdlib>
#include <mutex>

namespace gen
{
const char* const idsStylesGrille[nbStylesGrille] = { "rock-pop-folk", "style-jazz", "style-blues", "style-latin", "style-folk",
                                                      "style-soul-funk", "style-classique", "style-electro", "style-hip-hop",
                                                      "style-reggae", "style-metal", "style-punk" };
const char* const nomsStylesGrille[nbStylesGrille] = { "Pop rock", "Jazz", "Blues", "Latin", "Folk", "Soul et funk",
                                                       "Classique", "Electro", "Hip-hop", "Reggae", "Metal", "Punk" };

namespace
{
/** Un chiffre romain en tete de t (majuscules ou minuscules) : degre 0-6, sa casse, et ce qui suit. */
bool lireRomain (const char*& p, int& degre, bool& minuscule) noexcept
{
    static const char* const romains[] = { "vii", "vi", "v", "iv", "iii", "ii", "i" };
    static const int degres[] = { 6, 5, 4, 3, 2, 1, 0 };
    for (int k = 0; k < 7; ++k)
    {
        const char* r = romains[k];
        int n = 0;
        bool min = true, ok = true;
        for (; r[n] != 0; ++n)
        {
            const char x = p[n];
            if (x == r[n])
                continue;
            if (x == r[n] - 32)
            {
                min = false;
                continue;
            }
            ok = false;
            break;
        }
        if (ok)
        {
            degre = degres[k];
            minuscule = min;
            p += n;
            return true;
        }
    }
    return false;
}
} // namespace

bool lireChiffrage (const Harmonie& h, const std::string& texte, droz::boson::Accord& a)
{
    const char* p = texte.c_str();
    int alteration = 0;
    if (*p == 'b') { alteration = -1; ++p; }
    else if (*p == '#') { alteration = 1; ++p; }
    int degre = 0;
    bool minuscule = false;
    if (! lireRomain (p, degre, minuscule))
        return false;
    bool dim = false, demiDim = false, aug = false, sus2 = false, sus4 = false, sept = false;
    const char* cible = nullptr;
    for (const char* q = p; *q != 0; ++q)
    {
        if (*q == '/') { cible = q + 1; break; }
        if ((unsigned char) q[0] == 0xC2 && (unsigned char) q[1] == 0xB0) dim = true;     // °
        if ((unsigned char) q[0] == 0xC3 && (unsigned char) q[1] == 0xB8) demiDim = true; // ø
        if (*q == '+') aug = true;
        if (q[0] == 's' && q[1] == 'u' && q[2] == 's') { if (q[3] == '2') sus2 = true; else sus4 = true; }
        if (*q == '7' || (q[0] == '6' && q[1] == '5') || (q[0] == '4' && q[1] == '3') || (q[0] == '4' && q[1] == '2')) sept = true;
        if (q[0] == '5' && q[1] == '4') sus4 = true;
    }
    // La fondamentale en demi-tons au-dessus de la tonique (accord secondaire : lu dans la majeure de sa cible)
    int racine = h.modeParent[(size_t) degre] + alteration;
    if (cible != nullptr)
    {
        int altCible = 0;
        if (*cible == 'b') { altCible = -1; ++cible; }
        else if (*cible == '#') { altCible = 1; ++cible; }
        int degreCible = 0;
        bool minCible = false;
        if (! lireRomain (cible, degreCible, minCible))
            return false;
        static const int majeure[7] = { 0, 2, 4, 5, 7, 9, 11 };
        racine = h.modeParent[(size_t) degreCible] + altCible + majeure[degre] + alteration;
    }
    racine = ((racine % 12) + 12) % 12;
    // Le degre du mode le plus proche, et l'alteration qui reste
    int meilleur = 0, ecart = 99;
    for (int d = 0; d < 7; ++d)
    {
        int e = racine - h.modeParent[(size_t) d];
        if (e > 6) e -= 12;
        if (e < -6) e += 12;
        if (std::abs (e) < std::abs (ecart) || (std::abs (e) == std::abs (ecart) && e < 0))
        {
            ecart = e;
            meilleur = d;
        }
    }
    a = {};
    a.degre = (int8_t) (meilleur + 1);
    a.alteration = (int8_t) std::clamp (ecart, -1, 1);
    if (cible == nullptr)
    {
        a.degre = (int8_t) (degre + 1); // le degre ecrit, tel quel (bVI reste un VI bemol)
        a.alteration = (int8_t) std::clamp (alteration, -1, 1);
    }
    a.qualite = (uint8_t) (sus2 ? 5 : sus4 ? 6 : (dim || demiDim) ? 3 : aug ? 4 : (minuscule ? 2 : 1));
    a.ajouts = (uint8_t) (sept || demiDim ? 1 : 0);
    return true;
}

bool genererGrille (const compost::Base& base, const DemandeGrille& d, Harmonie& sortie, std::string& erreur)
{
    static std::mutex verrou; // un calcul a la fois
    const std::lock_guard<std::mutex> l (verrou);
    Harmonie h = harmonieLocale (((d.tonique % 12) + 12) % 12, std::clamp (d.rangGamme, 0, droz::boson::nbGammes - 1));
    compost::Demande dm;
    dm.profil = idsStylesGrille[std::clamp (d.style, 0, nbStylesGrille - 1)];
    dm.mode = droz::boson::gamme (h.rangGamme).id;
    dm.sons = d.septiemes ? 4 : 3;
    const int nb = std::clamp (d.mesures, 1, 16);
    dm.cases.assign ((size_t) nb, "?");
    dm.surprise = std::clamp (d.surprise, 0.0, 1.0);
    dm.cadence = 1.0;
    dm.repetition = -1.0;
    dm.graine = d.graine;
    const auto p = compost::progression (base, dm);
    if (! p)
    {
        erreur = p.erreur;
        return false;
    }
    int n = 0;
    double t = 0.0;
    for (const auto& pas : p.pas)
    {
        if (pas.tenu && n > 0)
        {
            h.cases[(size_t) (n - 1)].duree += 4.0;
            t += 4.0;
            continue;
        }
        droz::boson::Accord a;
        if (! lireChiffrage (h, pas.chiffrage, a))
        {
            erreur = "accord illisible : " + pas.chiffrage;
            return false;
        }
        if (n >= droz::boson::maxPas)
            break;
        auto& c = h.cases[(size_t) n++];
        c.accord = a;
        c.debut = t;
        c.duree = 4.0;
        t += 4.0;
    }
    if (n == 0)
    {
        erreur = "grille vide";
        return false;
    }
    h.nbCases = n;
    h.cycle = t;
    h.deCosmogony = false;
    sortie = h;
    return true;
}
} // namespace gen
