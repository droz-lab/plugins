// Ce que l'interface montre des macros : les six de la page Kit et les axes des deux pads, pour chaque machine.
// Ne change jamais le son. Garde dans le projet, et sur l'ordinateur comme depart des projets suivants.
#pragma once

#include "moteur/Types.h"

#include <juce_core/juce_core.h>

namespace ddm
{
struct Affichage
{
    struct Machine1
    {
        std::array<uint8_t, nbBase> kit {};
        std::array<Pad, 2> pads {};
    };
    std::array<Machine1, nbMachines> m {};
    bool grilleEnMs = false; // la grille de temps de la page Son : en temps du morceau, ou en millisecondes

    Affichage() noexcept
    {
        for (int i = 0; i < nbMachines; ++i)
            m[(size_t) i] = parDefaut ((Machine) i);
    }
    static Machine1 parDefaut (Machine quoi) noexcept
    {
        Machine1 q;
        for (int i = 0; i < nbBase; ++i)
            q.kit[(size_t) i] = (uint8_t) i;
        q.pads = { info (quoi).pads[0], info (quoi).pads[1] };
        return q;
    }
    const Machine1& de (Machine quoi) const noexcept { return m[(size_t) juce::jlimit (0, nbMachines - 1, (int) quoi)]; }

    /** Met une macro a une place de la page Kit. Deja montree ailleurs : les deux echangent. */
    void montrer (Machine quoi, int place, int macro) noexcept
    {
        if (place < 0 || place >= nbBase || macro < 0 || macro >= nbMacros)
            return;
        auto& k = m[(size_t) quoi].kit;
        for (auto& autre : k)
            if (autre == macro)
                autre = k[(size_t) place];
        k[(size_t) place] = (uint8_t) macro;
    }
    /** Change un axe d'un pad. Les deux axes restent differents : ils s'echangent au besoin. */
    void axe (Machine quoi, int pad, bool vertical, int macro) noexcept
    {
        if (pad < 0 || pad > 1 || macro < 0 || macro >= nbMacros)
            return;
        auto& p = m[(size_t) quoi].pads[(size_t) pad];
        auto& ici = vertical ? p.y : p.x;
        auto& autre = vertical ? p.x : p.y;
        if (autre == macro)
            autre = ici;
        ici = (uint8_t) macro;
    }

    /** "kick=0,1,2,3,4,5/1,6,5,9;..." : seulement ce qui a ete change. */
    juce::String versTexte() const
    {
        juce::StringArray t;
        for (int i = 0; i < nbMachines; ++i)
        {
            const auto &q = m[(size_t) i], d = parDefaut ((Machine) i);
            auto ecrire = [] (const Machine1& x) {
                juce::StringArray k, a;
                for (auto v : x.kit) k.add (juce::String ((int) v));
                for (const auto& p : x.pads) { a.add (juce::String ((int) p.x)); a.add (juce::String ((int) p.y)); }
                return k.joinIntoString (",") + "/" + a.joinIntoString (",");
            };
            if (ecrire (q) != ecrire (d))
                t.add (juce::String (info ((Machine) i).id) + "=" + ecrire (q));
        }
        if (grilleEnMs)
            t.add ("grille=ms");
        return t.joinIntoString (";");
    }
    /** Lecture tolerante : une machine illisible garde ses valeurs de depart. */
    static Affichage depuisTexte (const juce::String& texte)
    {
        Affichage r;
        r.grilleEnMs = juce::StringArray::fromTokens (texte, ";", {}).contains ("grille=ms");
        for (const auto& ligne : juce::StringArray::fromTokens (texte, ";", {}))
            for (int i = 0; i < nbMachines; ++i)
                if (ligne.upToFirstOccurrenceOf ("=", false, false) == info ((Machine) i).id)
                {
                    const auto v = ligne.fromFirstOccurrenceOf ("=", false, false);
                    const auto k = juce::StringArray::fromTokens (v.upToFirstOccurrenceOf ("/", false, false), ",", {});
                    const auto a = juce::StringArray::fromTokens (v.fromFirstOccurrenceOf ("/", false, false), ",", {});
                    auto bon = [] (const juce::String& s) { return s.isNotEmpty() && s.length() < 3 && s.containsOnly ("0123456789") && s.getIntValue() < nbMacros; };
                    bool ok = k.size() == nbBase && a.size() == 4;
                    for (const auto& s : k) ok = ok && bon (s);
                    for (const auto& s : a) ok = ok && bon (s);
                    for (int x = 0; ok && x < nbBase; ++x)
                        for (int y = 0; y < x; ++y)
                            ok = ok && k[x].getIntValue() != k[y].getIntValue();
                    ok = ok && a[0].getIntValue() != a[1].getIntValue() && a[2].getIntValue() != a[3].getIntValue();
                    if (! ok)
                        continue;
                    auto& q = r.m[(size_t) i];
                    for (int x = 0; x < nbBase; ++x)
                        q.kit[(size_t) x] = (uint8_t) k[x].getIntValue();
                    for (int x = 0; x < 2; ++x)
                        q.pads[(size_t) x] = { (uint8_t) a[2 * x].getIntValue(), (uint8_t) a[2 * x + 1].getIntValue() };
                }
        return r;
    }
};
} // namespace ddm
