// Oracle music21 : memes notes pour les modes et pour les accords chiffres.
// Le fichier de reference est ecrit par outils/donnees/oracle_music21.py (music21, hors compilation)
// et garde dans le depot : ce test le relit a chaque passage, sans Python.
#include "essais.h"

#include "compost/accords.h"
#include "compost/savoir.h"

#include "choc/text/choc_JSON.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace
{
using namespace compost;

std::string noms (const Systeme& s, const std::vector<Degre>& notes)
{
    std::string t;
    for (const auto& n : notes)
        t += (t.empty() ? "" : " ") + s.nomNote (n, "en");
    return t;
}

std::string attendu (const choc::value::ValueView& notes)
{
    std::string t;
    for (uint32_t i = 0; i < notes.size(); ++i)
        t += (t.empty() ? "" : " ") + std::string (notes[i].getString());
    return t;
}
}

void essaisOracle (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    const auto* s = base.systeme ("12-tet");
    std::ifstream flux (exemples / "oracle" / "music21.json", std::ios::binary);
    std::ostringstream tampon;
    tampon << flux.rdbuf();
    verifier (s != nullptr && flux.good(), "oracle : base et fichier de reference lisibles");
    if (s == nullptr || ! flux.good())
        return;

    choc::value::Value oracle;
    try
    {
        oracle = choc::json::parse (tampon.str());
    }
    catch (const std::exception& e)
    {
        verifier (false, std::string ("oracle : fichier de reference illisible : ") + e.what());
        return;
    }

    int modes = 0, accords = 0;
    for (uint32_t i = 0; i < oracle["modes"].size(); ++i)
    {
        const auto cas = oracle["modes"][i];
        const std::string id (cas["mode"].getString());
        const auto* m = base.mode (id);
        const auto tonique = s->lireNote (cas["tonique"].getString());
        verifier (m != nullptr && tonique.has_value(), "oracle : mode connu : " + id);
        if (m == nullptr || ! tonique)
            continue;
        std::vector<Degre> notes;
        for (const auto& d : m->degres)
            notes.push_back (s->note (*tonique, d));
        const auto lu = noms (*s, notes);
        verifier (lu == attendu (cas["notes"]), "oracle : " + id + " sur " + std::string (cas["tonique"].getString()) + " : moteur \""
                                                    + lu + "\", music21 \"" + attendu (cas["notes"]) + "\"");
        ++modes;
    }
    for (uint32_t i = 0; i < oracle["accords"].size(); ++i)
    {
        const auto cas = oracle["accords"][i];
        const std::string chiffrage (cas["chiffrage"].getString());
        const std::string ton (cas["tonique"].getString());
        const auto a = lireAccord (*s, chiffrage);
        const auto tonique = s->lireNote (ton);
        verifier (a && tonique.has_value(), "oracle : chiffrage lu : " + chiffrage + " " + a.erreur);
        if (! a || ! tonique)
            continue;
        const auto lu = noms (*s, notesAccord (*s, *tonique, *a.valeur));
        verifier (lu == attendu (cas["notes"]), "oracle : " + chiffrage + " en " + ton + " : moteur \"" + lu + "\", music21 \""
                                                    + attendu (cas["notes"]) + "\"");
        ++accords;
    }
    verifier (modes == 84 && accords == 4048, "oracle : 84 modes et 4048 accords compares, comme le fichier de reference en contient");
    std::cout << "oracle music21 " << oracle["music21"].getString() << " : " << modes << " modes, " << accords << " accords compares\n";
}
