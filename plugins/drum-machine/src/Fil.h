// Les derniers sons essayes : tout ce qu'on entend en se promenant dans la bibliotheque y entre tout seul, le plus recent
// d'abord. Temporaire : vit avec le plugin ouvert, jamais dans le projet. Fil des messages seulement.
#pragma once

#include "Dossiers.h"

namespace ddm
{
/** Un son qu'on peut poser sur une piste : d'usine, un sample ou un preset. */
struct Passage
{
    juce::String cle, nom; // cle : la meme que pour les favoris
    Machine machine = Machine::nb;
    const usine::Son* son = nullptr;
    EchantillonPtr ech;
    droz::biblio::Preset preset;
    bool epingle = false;

    bool vide() const noexcept { return cle.isEmpty(); }
    static juce::String cleKit (const usine::Kit& k) { return juce::String ("kit:") + k.id; }
    static juce::String cleDe (const usine::Son& s) { return juce::String ("son:") + s.id; }
    static juce::String cleDe (const Echantillon& s) { return "ech:" + s.chemin; }
    static Passage de (const usine::Son& s)
    {
        Passage p;
        p.cle = cleDe (s);
        p.nom = juce::String::fromUTF8 (s.nom);
        p.machine = s.machine;
        p.son = &s;
        return p;
    }
    static Passage de (EchantillonPtr s)
    {
        Passage p;
        p.cle = cleDe (*s);
        p.nom = s->nom;
        p.machine = s->famille;
        p.ech = std::move (s);
        return p;
    }
    static Passage de (const droz::biblio::Preset& s, Machine m)
    {
        Passage p;
        p.cle = "preset:" + juce::String (s.id);
        p.nom = juce::String::fromUTF8 (s.nom.c_str());
        p.machine = m;
        p.preset = s;
        return p;
    }
};

class Fil
{
public:
    static constexpr size_t nbMax = 60; // les epingles ne comptent pas
    const std::vector<Passage>& tous() const noexcept { return v; }
    int ici() const noexcept { return courant; }
    /** Augmente a chaque changement. */
    uint32_t version() const noexcept { return tour; }

    /** Un son vient d'etre entendu : il passe devant. */
    void noter (Passage p)
    {
        ++tour;
        const auto i = trouver (p.cle);
        if (i >= 0)
        {
            p.epingle = v[(size_t) i].epingle;
            v.erase (v.begin() + i);
        }
        v.insert (v.begin(), std::move (p));
        courant = 0;
        size_t libres = 0;
        std::erase_if (v, [&libres] (const Passage& q) { return ! q.epingle && ++libres > nbMax; });
    }
    /** Reecoute un son de la bande : il garde sa place. */
    void aller (int i) { if (i >= 0 && i < (int) v.size() && i != courant) { courant = i; ++tour; } }
    int trouver (const juce::String& cle) const
    {
        const auto i = std::find_if (v.begin(), v.end(), [&cle] (const Passage& p) { return p.cle == cle; });
        return i == v.end() ? -1 : (int) (i - v.begin());
    }
    void epingler (int i) { if (i >= 0 && i < (int) v.size()) { v[(size_t) i].epingle = ! v[(size_t) i].epingle; ++tour; } }
    void retirer (int i)
    {
        if (i < 0 || i >= (int) v.size())
            return;
        v.erase (v.begin() + i);
        courant = courant == i ? -1 : courant > i ? courant - 1 : courant;
        ++tour;
    }
    /** Tout, sauf les epingles. */
    void vider()
    {
        const auto cle = courant >= 0 ? v[(size_t) courant].cle : juce::String();
        std::erase_if (v, [] (const Passage& p) { return ! p.epingle; });
        courant = trouver (cle);
        ++tour;
    }

private:
    std::vector<Passage> v; // du plus recent au plus ancien
    int courant = -1;
    uint32_t tour = 1;
};
} // namespace ddm
