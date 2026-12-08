// Tests de la micro-tonalite (etape BH de la chaine 7 ; regle accordage-micro ; test "accordage") : lecture des
// accordages du systeme, ecarts par degre et par ton (orthographe du mode), messages MTS (aller-retour), champ
// "export.accordage" de la recette et export MIDI (aller-retour : les touches relues ont l'ecart de leur classe).
#include "essais.h"

#include "compost/accordage.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace compost;

namespace
{
bool proche (double a, double b, double tolerance = 0.01) { return std::abs (a - b) <= tolerance; }

std::string lire (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string recette (const std::string& tonique, const std::string& mode, const std::string& export_)
{
    return R"({ "recette": 1, "tonique": ")" + tonique + R"(", "mode": ")" + mode + R"(", "style": "rock-pop-folk", "tempo": 120,
      "graine": 7, "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 4, "accords": 4 } ], "voix": { "nombre": 4, "texture": "independantes" })"
           + (export_.empty() ? std::string() : ", \"export\": " + export_) + " }";
}

// Les messages systeme exclusif MTS d'un fichier MIDI (F0, longueur, donnees jusqu'a F7), F0 remis en tete.
std::vector<std::vector<std::uint8_t>> mtsDuFichier (const std::vector<std::uint8_t>& f)
{
    std::vector<std::vector<std::uint8_t>> m;
    for (size_t i = 0; i + 6 < f.size(); ++i)
    {
        if (f[i] != 0xF0)
            continue;
        size_t j = i + 1;
        std::uint32_t l = 0;
        while (j < f.size() && (f[j] & 0x80) != 0)
            l = (l << 7) | (f[j++] & 0x7F);
        if (j >= f.size())
            break;
        l = (l << 7) | f[j++];
        if (j + l > f.size() || l < 5 || f[j] != 0x7F || f[j + 2] != 0x08 || f[j + 3] != 0x02)
            continue;
        std::vector<std::uint8_t> x { 0xF0 };
        x.insert (x.end(), f.begin() + static_cast<std::ptrdiff_t> (j), f.begin() + static_cast<std::ptrdiff_t> (j + l));
        m.push_back (std::move (x));
        i = j + l - 1;
    }
    return m;
}

std::string systemeModifie (const std::string& original, const std::string& avant, const std::string& apres)
{
    auto s = original;
    const auto p = s.find (avant);
    if (p != std::string::npos)
        s.replace (p, avant.size(), apres);
    return s;
}
}

void essaisAccordage (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "accordage-micro : la base se lit");
    if (! base.valide())
        return;
    const auto* s = base.systeme ("12-tet");
    verifier (s != nullptr && s->accordages.size() == 3, "accordage-micro : trois accordages dans le 12-tet");
    if (s == nullptr)
        return;
    const auto* juste = accordageDe (*s, "juste");
    const auto* a19 = accordageDe (*s, "19-tet");
    const auto* a31 = accordageDe (*s, "31-tet");
    verifier (juste != nullptr && a19 != nullptr && a31 != nullptr && accordageDe (*s, "tempere") == nullptr,
              "accordage-micro : juste, 19-tet, 31-tet ; le tempere n'en est pas un");
    if (juste == nullptr || a19 == nullptr || a31 == nullptr)
        return;

    // Ecarts par degre : faits d'arithmetique (cents = 1200 log2 du rapport ; pas x 1200 / division).
    const auto deg = [&] (const char* t) { return *s->lireDegre (t); };
    verifier (proche (ecartDegre (*s, *juste, deg ("3")), -13.686), "accordage-micro : juste, tierce 5/4 = 386,31 cents (-13,69)");
    verifier (proche (ecartDegre (*s, *juste, deg ("5")), 1.955), "accordage-micro : juste, quinte 3/2 = 701,96 cents (+1,96)");
    verifier (proche (ecartDegre (*s, *juste, deg ("b7")), 17.596), "accordage-micro : juste, b7 = 9/5 (1017,60 cents)");
    verifier (proche (ecartDegre (*s, *a19, deg ("3")), 6 * 1200.0 / 19 - 400), "accordage-micro : 19 pas, tierce = 6 pas");
    verifier (proche (ecartDegre (*s, *a19, deg ("#4")), 9 * 1200.0 / 19 - 600) && proche (ecartDegre (*s, *a19, deg ("b5")), 10 * 1200.0 / 19 - 600),
              "accordage-micro : 19 pas, fa# (9 pas) sous solb (10 pas)");
    verifier (proche (ecartDegre (*s, *a31, deg ("3")), 10 * 1200.0 / 31 - 400) && proche (ecartDegre (*s, *a31, deg ("#4")), 15 * 1200.0 / 31 - 600)
                  && proche (ecartDegre (*s, *a31, deg ("b5")), 16 * 1200.0 / 31 - 600),
              "accordage-micro : 31 pas, tierce = 10 pas, diese = 2 pas");
    verifier (proche (centsDegre (*s, *a19, deg ("9")), 1200.0 + 3 * 1200.0 / 19), "accordage-micro : une neuvieme est une octave plus haut");
    verifier (proche (ecartDegre (*s, *juste, deg ("bb7")), ecartDegre (*s, *juste, deg ("6"))), "accordage-micro : un degre hors de la liste prend celui de sa classe (bb7 comme 6)");

    // Par ton : l'orthographe du mode decide (fa# en lydien, solb en locrien), la tonique deplace la table.
    const auto* ionien = base.mode ("ionien");
    const auto* lydien = base.mode ("lydien");
    const auto* locrien = base.mode ("locrien");
    const auto* eolien = base.mode ("eolien");
    const auto do_ = *s->lireNote ("do");
    const auto la = *s->lireNote ("la");
    if (ionien != nullptr && lydien != nullptr && locrien != nullptr && eolien != nullptr)
    {
        const auto e = ecartsDuTon (*s, *juste, ionien, do_);
        verifier (e.size() == 12 && proche (e[0], 0.0) && proche (e[4], -13.686) && proche (e[7], 1.955) && proche (e[11], -11.731),
                  "accordage-micro : do ionien en juste : do 0, mi -13,69, sol +1,96, si -11,73");
        const auto ly = ecartsDuTon (*s, *a19, lydien, do_);
        const auto lo = ecartsDuTon (*s, *a19, locrien, do_);
        verifier (ly.size() == 12 && lo.size() == 12 && ly[6] < -30.0 && lo[6] > 30.0, "accordage-micro : 19 pas, fa# du lydien bas, solb du locrien haut");
        const auto am = ecartsDuTon (*s, *a19, eolien, la);
        verifier (am.size() == 12 && proche (am[9], 0.0) && proche (am[0], 5 * 1200.0 / 19 - 300) && proche (am[4], 11 * 1200.0 / 19 - 700),
                  "accordage-micro : la mineur en 19 pas : la 0, do = b3 (5 pas), mi = 5 (11 pas)");
        const auto sans = ecartsDuTon (*s, *juste, nullptr, do_);
        verifier (sans.size() == 12 && proche (sans[6], 1200.0 * std::log2 (45.0 / 32.0) - 600, 0.02), "accordage-micro : sans mode, l'orthographe par defaut (#4 = 45/32)");

        // MTS : aller-retour a 100/16384 de cent pres, sur les 128 touches.
        const auto m = messagesMts (e);
        double relu[128];
        verifier (m.size() == 2 && m[0].size() == 8 + 4 * 64 && m[0].front() == 0xF0 && m[0].back() == 0xF7 && lireMts (m, relu),
                  "accordage-micro : deux messages MTS de 64 touches, relus");
        bool memes = true;
        for (int k = 0; k < 128; ++k)
            memes = memes && proche (relu[k], e[static_cast<size_t> (k % 12)], 0.007);
        verifier (memes, "accordage-micro : MTS, chaque touche relue a l'ecart de sa classe (0,007 cent pres)");
        verifier (messagesMts ({}).empty() && messagesMts ({ 0.0, std::nan ("") }).empty(), "accordage-micro : ecarts vides ou non finis, aucun message");
        std::vector<double> bords (12, -60.0);
        const auto mb = messagesMts (bords);
        verifier (mb.size() == 2 && lireMts (mb, relu) && proche (relu[0], 0.0) && proche (relu[1], -60.0, 0.007),
                  "accordage-micro : MTS, la touche 0 ne descend pas sous la hauteur 0");
        auto abime = m;
        abime[0][3] = 0x09;
        verifier (! lireMts (abime, relu), "accordage-micro : un message qui n'est pas un MTS d'accordage est refuse");
    }

    // Recette : champ "export.accordage", erreurs nommees, export MIDI accorde.
    {
        const auto lu = lireRecette (base, recette ("do", "ionien", R"({ "accordage": "juste" })"));
        verifier (static_cast<bool> (lu) && lu.valeur->accordage == "juste", "accordage-micro : export.accordage lu");
        const auto faux = lireRecette (base, recette ("do", "ionien", R"({ "accordage": "24-tet" })"));
        verifier (! faux && faux.erreur.find ("export.accordage") != std::string::npos && faux.erreur.find ("31-tet") != std::string::npos,
                  "accordage-micro : un accordage inconnu est refuse, le message nomme le champ et les accordages connus");
        const auto tempere = lireRecette (base, recette ("do", "ionien", R"({ "accordage": "tempere" })"));
        const auto sans = lireRecette (base, recette ("do", "ionien", ""));
        verifier (tempere && sans && tempere.valeur->accordage.empty(), "accordage-micro : \"tempere\" = pas d'accordage");
        if (lu && tempere && sans)
        {
            const auto cJ = composer (base, *lu.valeur);
            const auto cT = composer (base, *tempere.valeur);
            const auto cS = composer (base, *sans.valeur);
            const auto fJ = exporterMidi (base, cJ), fT = exporterMidi (base, cT), fS = exporterMidi (base, cS);
            verifier (! fJ.empty() && fT == fS && mtsDuFichier (fS).empty(), "accordage-micro : tempere = l'export d'avant, a l'octet, sans MTS");
            const auto mts = mtsDuFichier (fJ);
            double relu[128];
            const auto e = ecartsDeRecette (base, *lu.valeur);
            bool memes = mts.size() == 2 && lireMts (mts, relu) && e.size() == 12;
            for (int k = 0; memes && k < 128; ++k)
                memes = proche (relu[k], e[static_cast<size_t> (k % 12)], 0.007);
            verifier (memes, "accordage-micro : export MIDI juste, MTS relu = ecarts du ton (aller-retour)");
            verifier (fJ.size() == fS.size() + 2 * (1 + 1 + 2 + 7 + 4 * 64), "accordage-micro : l'export accorde ne differe que par les deux messages MTS");
        }
    }

    // Lecture : accordages mal ecrits refuses avec un message.
    {
        const auto original = lire (savoir / "systemes" / "12-tet.json");
        const std::string manifeste = R"({ "format": 1, "systemes": ["s.json"], "regles": [] })";
        const auto essai = [&] (const std::string& contenu)
        {
            return chargerBase (std::vector<FichierBase> { { "base.json", manifeste }, { "s.json", contenu } });
        };
        const auto seul = essai (original);
        verifier (seul.valide(), "accordage-micro : le systeme seul se lit");
        const auto doublon = essai (systemeModifie (original, "\"degres\": \"1 b2 2 b3 3 4 #4 5 b6 6 b7 7\", \"division\": 19",
                                                    "\"degres\": \"1 b2 2 b3 3 4 b5 5 b6 6 b7 #4\", \"division\": 19"));
        verifier (! doublon.valide(), "accordage-micro : deux degres de meme classe refuses");
        const auto deux = essai (systemeModifie (original, "\"division\": 31,", "\"division\": 31, \"rapports\": [\"1/1\"],"));
        verifier (! deux.valide(), "accordage-micro : rapports et division ensemble refuses");
        const auto decroissants = essai (systemeModifie (original, "\"9/8\", \"6/5\"", "\"6/5\", \"9/8\""));
        verifier (! decroissants.valide(), "accordage-micro : rapports decroissants refuses");
        const auto reserve = essai (systemeModifie (original, "\"id\": \"juste\"", "\"id\": \"tempere\""));
        verifier (! reserve.valide(), "accordage-micro : l'identifiant \"tempere\" est reserve");
        const auto naturels = essai (systemeModifie (original, "[0, 3, 6, 8, 11, 14, 17]", "[0, 3, 6, 8, 11, 14, 19]"));
        verifier (! naturels.valide(), "accordage-micro : un naturel hors de la division refuse");
    }
}
