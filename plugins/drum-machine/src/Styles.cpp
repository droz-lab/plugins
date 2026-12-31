#include "Styles.h"

#include <droz/bibliotheque.h>

#include <map>

namespace ddm::styles
{
namespace
{
/** " deep dubstep " : minuscules sans accents, tout signe devient un espace. */
std::string mots (const juce::String& t)
{
    std::string r = " ";
    for (const char c : droz::biblio::pli (t.toStdString()))
    {
        const bool bon = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c & 0x80) != 0;
        if (bon)
            r += c;
        else if (r.back() != ' ')
            r += ' ';
    }
    if (r.back() != ' ')
        r += ' ';
    return r;
}

struct Mot { const char* mot; const char* style; };
// Mots courts : seuls, jamais colles a d'autres lettres. Rien d'ambigu ("metal" est aussi une matiere, "break" un mot courant).
constexpr Mot table[] = {
    { "dubstep", "Bass music" }, { "riddim", "Bass music" }, { "drum bass", "Bass music" }, { "drum and bass", "Bass music" }, { "drum n bass", "Bass music" }, { "dnb", "Bass music" }, { "d b", "Bass music" },
    { "jungle", "Bass music" }, { "uk bass", "Bass music" }, { "bass music", "Bass music" }, { "breakbeat", "Bass music" }, { "breakcore", "Bass music" }, { "neurofunk", "Bass music" }, { "neuro", "Bass music" }, { "halftime", "Bass music" },
    { "trap", "Trap / Drill" }, { "drill", "Trap / Drill" }, { "phonk", "Trap / Drill" },
    { "hip hop", "Hip-hop" }, { "hiphop", "Hip-hop" }, { "boom bap", "Hip-hop" }, { "boombap", "Hip-hop" }, { "lo fi", "Hip-hop" }, { "lofi", "Hip-hop" }, { "rap", "Hip-hop" },
    { "downtempo", "Downtempo" }, { "trip hop", "Downtempo" }, { "triphop", "Downtempo" }, { "folktronica", "Downtempo" }, { "idm", "Downtempo" }, { "ambient", "Downtempo" }, { "chillout", "Downtempo" }, { "chill", "Downtempo" },
    { "house", "House / Garage" }, { "garage", "House / Garage" }, { "ukg", "House / Garage" }, { "2 step", "House / Garage" },
    { "techno", "Techno" }, { "industriel", "Techno" }, { "industrial", "Techno" }, { "electro", "Techno" }, { "hardcore", "Techno" }, { "gabber", "Techno" },
    { "trance", "Trance / Psy" }, { "psytrance", "Trance / Psy" }, { "psy", "Trance / Psy" }, { "goa", "Trance / Psy" },
    { "rock", "Rock / Métal" }, { "punk", "Rock / Métal" }, { "heavy metal", "Rock / Métal" },
    { "funk", "Funk / Soul" }, { "soul", "Funk / Soul" }, { "disco", "Funk / Soul" },
    { "oriental", "Doum-tek" }, { "asie", "Doum-tek" }, { "arab", "Doum-tek" }, { "arabic", "Doum-tek" }, { "middle east", "Doum-tek" }, { "darbuka", "Doum-tek" },
    { "balkan", "Aksak (boiteux)" }, { "balkans", "Aksak (boiteux)" },
    { "ternaire", "Ternaire" },
    { "tribal", "Tribal" }, { "percussions", "Tribal" }, { "taiko", "Tribal" }, { "djembe", "Tribal" }, { "samba", "Tribal" }, { "batucada", "Tribal" }, { "chamanique", "Tribal" },
    { "afro", "Syncopes" }, { "amapiano", "Syncopes" }, { "latin", "Syncopes" }, { "dancehall", "Syncopes" }, { "reggaeton", "Syncopes" }, { "dembow", "Syncopes" },
};
} // namespace

const std::vector<juce::String>& noms()
{
    static const auto v = [] {
        std::vector<juce::String> r;
        for (const auto& k : usine::kits())
            if (const auto n = juce::String::fromUTF8 (k.famille); std::find (r.begin(), r.end(), n) == r.end())
                r.push_back (n);
        jassert (r.size() <= 32);
        return r;
    }();
    return v;
}

uint32_t duNom (const juce::String& style)
{
    const auto& v = noms();
    const auto i = std::find (v.begin(), v.end(), style);
    return i == v.end() ? 0u : 1u << (uint32_t) (i - v.begin());
}

uint32_t lire (const juce::String& texte)
{
    struct Cherche { std::string mot; uint32_t bit; };
    static const auto cherches = [] {
        std::vector<Cherche> r;
        for (const auto& m : table)
            r.push_back ({ std::string (" ") + m.mot + " ", duNom (juce::String::fromUTF8 (m.style)) });
        return r;
    }();
    const auto t = mots (texte);
    uint32_t r = 0;
    for (const auto& c : cherches)
        if (t.find (c.mot) != std::string::npos)
            r |= c.bit;
    return r;
}

uint32_t de (const usine::Son& s)
{
    static const auto connus = [] {
        std::map<juce::String, uint32_t> r;
        for (const auto& q : usine::sons())
            r[q.id] = lire (juce::String::fromUTF8 (q.etiquettes));
        for (const auto& k : usine::kits())
            for (const char* id : k.sons)
                if (id != nullptr)
                    r[id] |= duNom (juce::String::fromUTF8 (k.famille));
        return r;
    }();
    const auto i = connus.find (s.id);
    return i == connus.end() ? 0u : i->second;
}
} // namespace ddm::styles
