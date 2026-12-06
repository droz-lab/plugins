// Tests du pitch bend de la melodie et des reperes de la forme de la phrase (etape AM ; regles melodie-bend et
// melodie-forme-lettres ; test "melodie").
#include "essais.h"

#include "compost/bend.h"
#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace compost;

namespace
{
std::string recette (const std::string& melodie, const std::string& racine = "")
{
    return std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120, "graine": 11,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 8, "progression": [ "I", "vi", "IV", "V", "I", "vi", "IV", "V" ] } ],
      "voix": { "nombre": 4, "texture": "independantes" }, )")
           + racine + "\"roles\": { \"melodie\": " + melodie + " } }";
}

Composition faire (const Base& base, const std::string& json, std::string* erreur = nullptr)
{
    const auto lu = lireRecette (base, json);
    if (! lu)
    {
        if (erreur != nullptr)
            *erreur = lu.erreur;
        return Composition {};
    }
    return composer (base, *lu.valeur);
}

struct EvMidi
{
    int piste = 0;
    std::uint32_t tick = 0;
    std::uint8_t statut = 0, a = 0, b = 0;
};

std::vector<EvMidi> lireMidi (const std::vector<std::uint8_t>& o)
{
    std::vector<EvMidi> ev;
    size_t i = 14;
    int piste = 0;
    const auto vlq = [&] (size_t& j) {
        std::uint32_t v = 0;
        while (j < o.size())
        {
            const auto x = o[j++];
            v = (v << 7) | (x & 0x7Fu);
            if ((x & 0x80u) == 0)
                break;
        }
        return v;
    };
    while (i + 8 <= o.size())
    {
        const std::uint32_t l = (std::uint32_t (o[i + 4]) << 24) | (std::uint32_t (o[i + 5]) << 16) | (std::uint32_t (o[i + 6]) << 8) | o[i + 7];
        size_t j = i + 8;
        const size_t fin = std::min (o.size(), j + l);
        std::uint32_t tick = 0;
        while (j < fin)
        {
            tick += vlq (j);
            const auto s = o[j++];
            if (s == 0xFF)
            {
                ++j;
                j += vlq (j);
                continue;
            }
            EvMidi e { piste, tick, s, 0, 0 };
            const int hi = s >> 4;
            e.a = o[j++];
            if (hi != 0xC && hi != 0xD)
                e.b = o[j++];
            ev.push_back (e);
        }
        i = fin;
        ++piste;
    }
    return ev;
}

std::vector<Glissade> glisser (const std::vector<NoteRythmee>& n, ReglagesBend r)
{
    r.actif = true;
    return glissadesDeLigne (n, r);
}
}

void essaisBend (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    // Valeurs de la molette.
    verifier (valeurBend (0.0, 2) == 8192 && valeurBend (1.0, 2) == 12288 && valeurBend (-1.0, 2) == 4096, "melodie-bend : 8192 +/- 4096 par demi-ton a +/-2");
    verifier (valeurBend (2.0, 2) == 16383 && valeurBend (-2.0, 2) == 0 && valeurBend (7.0, 2) == 16383, "melodie-bend : bornee a 0 et 16383");
    verifier (valeurBend (-12.0, 12) == 0 && valeurBend (6.0, 12) == 12288, "melodie-bend : etendue d'une octave");

    // Glissades : notes qui se touchent et different seulement ; la premiere ne glisse pas.
    {
        const std::vector<NoteRythmee> n { { 0.0, 1.0, 0, 60 }, { 1.0, 2.0, 0, 62 }, { 2.0, 3.0, 0, 62 }, { 3.5, 4.0, 0, 64 },
                                           { 3.9, 5.0, 0, 67 }, { 5.0, 5.1, 0, 72 } };
        const auto g = glisser (n, {});
        verifier (g.size() == 3, "melodie-bend : trois glissades (contact, chevauchement du glide, note courte), aucune sur un silence ni une note repetee");
        if (g.size() == 3)
        {
            verifier (g[0].debut == 1.0 && g[0].ecart == -2.0 && g[0].duree == dureeBendDefaut && ! g[0].bornee, "melodie-bend : do -> re, de -2 demi-tons, une double croche");
            verifier (g[1].debut == 3.9 && g[1].ecart == -2.0 && g[1].bornee, "melodie-bend : mi -> sol en chevauchement, borne a l'etendue");
            verifier (std::abs (g[2].duree - 0.05) < 1.0e-12, "melodie-bend : la moitie d'une note courte au plus");
        }
        ReglagesBend large;
        large.etendue = 12;
        const auto g12 = glisser (n, large);
        verifier (g12.size() == 3 && g12[1].ecart == -3.0 && ! g12[1].bornee, "melodie-bend : a +/-12, l'ecart reel");
        ReglagesBend eteint;
        verifier (glissadesDeLigne (n, eteint).empty(), "melodie-bend : eteint, aucune glissade");
    }

    // Valeur a une date, points de la grille, cycle.
    {
        std::vector<Glissade> g { { 1.0, 0.25, -2.0, false }, { 3.0, 0.1, 1.0, false } };
        ContexteBend c { g.data(), 2, 2, 4.0 };
        verifier (valeurBendA (c, 0.5) == centreBend && valeurBendA (c, 1.0) == 0 && valeurBendA (c, 1.25) == centreBend,
                  "melodie-bend : centre hors glissade, ecart au debut, centre a la fin");
        verifier (valeurBendA (c, 5.0) == 0 && valeurBendA (c, 4.9) == centreBend, "melodie-bend : le cycle se repete");
        // Tous les points d'un cycle, dans l'ordre, par prochaineDateBend : chaque valeur se rapproche du centre.
        double d = 0.0, p = 0.0;
        int points = 0, recule = 0, avant = -1;
        double derniere = -1.0;
        bool finCentre = true;
        while (prochaineDateBend (c, d, p) && p < 4.0 - 1.0e-9 && points < 1000)
        {
            const int v = valeurBendA (c, p);
            recule += p <= derniere ? 1 : 0;
            if (avant >= 0 && std::abs (v - centreBend) > std::abs (avant - centreBend) && std::abs (avant - centreBend) > 0)
                ++recule;
            derniere = p;
            avant = v;
            ++points;
            d = p + 1.0e-6;
            double s = 0.0;
            if (prochaineDateBend (c, d, s) && s > p + 0.5)
                finCentre = finCentre && v == centreBend;
        }
        verifier (recule == 0 && points == 33 + 14, "melodie-bend : 33 + 14 points de grille, croissants, la molette ne s'eloigne jamais du centre");
        verifier (finCentre, "melodie-bend : le dernier point de chaque glissade est le centre");
        verifier (prochaineDateBend (c, 3.2, p) && std::abs (p - 5.0) < 1.0e-12, "melodie-bend : apres la derniere glissade, la premiere du tour suivant");
        const auto m = messagesBend (c);
        verifier (! m.empty() && m.back().valeur == centreBend && m.front().valeur == 0, "melodie-bend : messages du cycle, du bas au centre");
        int auCentre = 0;
        for (const auto& x : m)
            auCentre += x.valeur == centreBend ? 1 : 0;
        verifier (auCentre == 2, "melodie-bend : un retour au centre par glissade");
        // Un ecart plus grand que l'etendue descend en ligne droite depuis l'etendue (le plugin garde l'ecart entier).
        std::vector<Glissade> large { { 0.0, 0.25, -7.0, true } };
        ContexteBend cl { large.data(), 1, 2, 0.0 };
        verifier (valeurBendA (cl, 0.0) == 0 && valeurBendA (cl, 0.125) == valeurBend (-1.0, 2) && messagesBend (cl).front().valeur == 0,
                  "melodie-bend : ecart borne a l'etendue avant la rampe (comme a l'export)");
        // Un depart au milieu d'une glissade lit le point atteint.
        verifier (valeurBendA (c, 1.0 + 0.5 * 0.25) == valeurBend (-1.0, 2), "melodie-bend : a mi-chemin, un demi-ecart");
    }

    // RPN 0.
    {
        unsigned char o[18] {};
        octetsRpnEtendue (3, 12, o);
        const unsigned char attendu[18] = { 0xB3, 101, 0, 0xB3, 100, 0, 0xB3, 6, 12, 0xB3, 38, 0, 0xB3, 101, 127, 0xB3, 100, 127 };
        verifier (std::memcmp (o, attendu, 18) == 0, "melodie-bend : RPN 0 puis RPN nul");
    }

    // Recette, export et rapport.
    const Base base = chargerBase (savoir);
    {
        const auto sans = faire (base, recette (R"({ "densite": "noires", "liees": true })"));
        const auto avec = faire (base, recette (R"({ "densite": "noires", "liees": true, "bend": { "etendue": 12 } })"));
        verifier (sans && avec && sans.melodie.notes == avec.melodie.notes, "melodie-bend : la molette ne change pas les notes");
        verifier (rapport (base, sans).find ("Pitch bend") == std::string::npos && rapport (base, avec).find ("etendue +/-12 demi-tons") != std::string::npos,
                  "melodie-bend : le rapport le dit seulement quand la molette sert");
        const auto ev = lireMidi (exporterMidi (base, avec));
        const auto evSans = lireMidi (exporterMidi (base, sans));
        int rpn = 0, molette = 0, autresCanaux = 0;
        for (const auto& e : ev)
        {
            if (e.statut == 0xB3 && e.tick == 0 && ((e.a == 101 && e.b == 0) || (e.a == 100 && e.b == 0) || (e.a == 6 && e.b == 12)))
                ++rpn;
            if ((e.statut & 0xF0) == 0xE0)
            {
                molette += e.statut == 0xE3 ? 1 : 0;
                autresCanaux += e.statut != 0xE3 ? 1 : 0;
            }
        }
        verifier (rpn == 3, "melodie-bend : le RPN 0 annonce +/-12 au depart, canal de la melodie");
        verifier (molette > 0 && autresCanaux == 0, "melodie-bend : la molette sur le canal de la melodie seulement");
        bool aucuneSans = true;
        for (const auto& e : evSans)
            aucuneSans = aucuneSans && (e.statut & 0xF0) != 0xE0;
        verifier (aucuneSans, "melodie-bend : sans bend, aucune molette");
        // Chaque attaque de la melodie : molette au centre, sauf au debut d'une glissade ; la piece finit au centre.
        int valeur = centreBend, attaquesTournees = 0, attaquesCentre = 0;
        for (const auto& e : ev)
        {
            if (e.statut == 0xE3)
                valeur = e.a | (e.b << 7);
            if (e.statut == 0x93 && e.b > 0)
                (valeur == centreBend ? attaquesCentre : attaquesTournees) += 1;
        }
        verifier (valeur == centreBend, "melodie-bend : la piece finit au centre");
        const auto g = glisser (avec.melodie.notes, ReglagesBend { true, 12, dureeBendDefaut });
        verifier (attaquesTournees == static_cast<int> (g.size()) && attaquesCentre > 0,
                  "melodie-bend : seules les attaques qui glissent partent tournees");
        verifier (exporterMidi (base, avec) == exporterMidi (base, avec), "melodie-bend : meme recette, meme fichier");
    }
    {
        std::string e;
        faire (base, recette (R"({ "bend": { "etendue": 0 } })"), &e);
        verifier (e.find ("roles.melodie.bend.etendue") != std::string::npos, "melodie-bend : etendue 0 refusee");
        e.clear();
        faire (base, recette (R"({ "bend": { "duree": 2 } })"), &e);
        verifier (e.find ("roles.melodie.bend.duree") != std::string::npos, "melodie-bend : duree de 2 noires refusee");
        e.clear();
        faire (base, recette (R"({ "bend": true })"), &e);
        verifier (e.find ("roles.melodie.bend") != std::string::npos, "melodie-bend : un objet attendu");
    }

    // Reperes de la forme (regle melodie-forme-lettres).
    {
        // partDeMesure : la formule de l'etape ZM, a l'identique.
        bool memes = true;
        for (int f = 0; f < 7; ++f)
            for (int longueur = 1; longueur <= 16; ++longueur)
                for (int j = 0; j < longueur; ++j)
                {
                    const auto forme = static_cast<FormePhrase> (f);
                    const int nb = static_cast<int> (std::strlen (lettresDeForme (forme)));
                    const int utiles = std::max (1, longueur - 1);
                    memes = memes && partDeMesure (forme, j, longueur) == std::min (nb - 1, std::min (j, utiles - 1) * nb / utiles);
                }
        verifier (memes, "melodie-forme-lettres : la part de chaque mesure, comme la melodie la compose");
        const auto lettres = [&] (const std::string& m)
        {
            std::string s;
            const auto c = faire (base, recette (m));
            if (! c)
                return std::string ("?");
            ReglagesMelodie rm = c.recette.roles.reglagesMelodie;
            for (const auto& r : reperesForme (c, rm))
            {
                if (r.debutPhrase)
                    s += r.reprise ? "|A'" : "|A";
                if (r.lettre != 0)
                    s += r.lettre;
            }
            return s;
        };
        verifier (lettres (R"({ "phrase": 4 })") == "|A|A'", "melodie-forme-lettres : Egale, deux phrases d'une paire");
        verifier (lettres (R"({ "phrase": 4, "forme": "aaba" })") == "|Aaab|A'aab", "melodie-forme-lettres : aaba sur 4 mesures, le dernier a ne joue pas");
        verifier (lettres (R"({ "phrase": 8, "forme": "abac" })") == "|Aabac", "melodie-forme-lettres : abac sur 8 mesures");
        verifier (lettres (R"({ "phrase": 4, "forme": "sentence" })") == "|Aaab|A'aab", "melodie-forme-lettres : sentence, continuation b");
        verifier (lettres (R"({ "phrase": 8, "forme": "sentence" })") == "|Aaab", "melodie-forme-lettres : sentence sur 8 mesures, la continuation ecrite une fois");
        verifier (lettres (R"({ "phrase": 2, "forme": "melangee" })") == "|A|A'|A|A'", "melodie-forme-lettres : Melangee, phrases seules");
        verifier (lettres (R"({ "phrase": 3 })") == "|A|A'|A", "melodie-forme-lettres : 3 + 3 + 2, la derniere phrase seule");
        const auto c = faire (base, recette (R"({ "phrase": 4, "forme": "ab" })"));
        const auto r = reperesForme (c, c.recette.roles.reglagesMelodie);
        int total = 0;
        for (const auto& x : r)
            total += x.mesures;
        verifier (r.size() == 4 && r[0].date == 0.0 && r[1].date == 8.0 && total == 8, "melodie-forme-lettres : dates en noires, longueurs jusqu'au suivant");
    }
}
