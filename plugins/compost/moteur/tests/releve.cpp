// Releve du moteur pour l'oracle : tous les modes de la base et tous leurs accords de trois et
// quatre sons, avec leurs notes, en JSON sur la sortie. Lu par outils/donnees/oracle_music21.py verifier.
// Usage : compost_moteur_releve <dossier savoir>
#include "compost/accords.h"
#include "compost/savoir.h"

#include <iostream>

namespace
{
using namespace compost;

std::string liste (const Systeme& s, const std::vector<Degre>& notes)
{
    std::string t;
    for (const auto& n : notes)
        t += (t.empty() ? "\"" : ", \"") + s.nomNote (n, "en") + "\"";
    return "[" + t + "]";
}
}

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage : compost_moteur_releve <dossier savoir>\n";
        return 2;
    }
    const auto base = chargerBase (argv[1]);
    if (! base.valide())
    {
        for (const auto& e : base.erreurs)
            std::cerr << e << "\n";
        return 1;
    }

    std::string modes, accords;
    for (const auto& m : base.modes)
    {
        const auto& s = *base.systeme (m.systeme);
        for (const char* ton : { "C", "Eb", "F#", "A" })
        {
            const auto tonique = *s.lireNote (ton);
            std::vector<Degre> notes;
            for (const auto& d : m.degres)
                notes.push_back (s.note (tonique, d));
            modes += std::string (modes.empty() ? "" : ",\n") + "  {\"mode\": \"" + m.id + "\", \"tonique\": \"" + ton
                     + "\", \"notes\": " + liste (s, notes) + "}";

            for (int sons : { 3, 4 })
                for (auto a : accordsDuMode (s, m.degres, sons))
                    for (a.renversement = 0; a.renversement < sons; ++a.renversement)
                        accords += std::string (accords.empty() ? "" : ",\n") + "  {\"mode\": \"" + m.id + "\", \"tonique\": \""
                                   + ton + "\", \"chiffrage\": \"" + ecrireAccordReference (s, a) + "\", \"classique\": \""
                                   + ecrireAccord (s, m.degres, a) + "\", \"notes\": "
                                   + liste (s, notesAccord (s, tonique, a)) + "}";
        }
    }
    std::cout << "{\n\"modes\": [\n" << modes << "\n],\n\"accords\": [\n" << accords << "\n]\n}\n";
    return 0;
}
