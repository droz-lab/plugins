#include "Ecriture.h"

#include <cmath>

namespace riff
{
juce::String ecrire (const Riff& r)
{
    juce::String t ((int) r.fam);
    for (int i = 0; i < r.nb; ++i)
    {
        const auto& w = r.v[(size_t) i];
        t << (i == 0 ? ";" : "|") << w.len << ":";
        for (int k = 0; k < w.notes.n; ++k)
        {
            const auto& n = w.notes[k];
            t << (k > 0 ? " " : "") << (int) n.p << ",";
            for (int q = 0; q < n.nbm; ++q)
                t << (q > 0 ? "+" : "") << (int) n.m[(size_t) q];
            for (int x : { (int) n.l, (int) n.a, (int) n.g, (int) n.n, (int) n.k })
                t << "," << x;
        }
    }
    return t;
}

bool lire (const juce::String& t, Riff& sortie)
{
    if (! t.containsChar (';'))
        return false;
    Riff r;
    r.fam = (Famille) juce::jlimit (0, (int) Famille::nb - 1, t.getIntValue());
    const auto voies = juce::StringArray::fromTokens (t.fromFirstOccurrenceOf (";", false, false), "|", "");
    r.nb = juce::jlimit (1, 2, voies.size());
    for (int i = 0; i < juce::jmin (2, voies.size()); ++i)
    {
        auto& w = r.v[(size_t) i];
        w.len = juce::jlimit (2, maxPas, voies[i].getIntValue());
        for (const auto& mot : juce::StringArray::fromTokens (voies[i].fromFirstOccurrenceOf (":", false, false), " ", ""))
        {
            const auto c = juce::StringArray::fromTokens (mot, ",", "");
            if (c.size() < 7)
                continue;
            Note n;
            const int p = c[0].getIntValue();
            if (p < 0 || p >= w.len || w.indice (p) >= 0)
                continue;
            n.p = (uint8_t) p;
            n.nbm = 0;
            for (const auto& m : juce::StringArray::fromTokens (c[1], "+", ""))
                if (n.nbm < maxVoix)
                    n.m[n.nbm++] = (int8_t) juce::jlimit (0, 127, m.getIntValue());
            if (n.nbm == 0)
                continue;
            n.l = (uint8_t) juce::jlimit (1, maxPas, c[2].getIntValue());
            n.a = c[3].getIntValue() != 0;
            n.g = c[4].getIntValue() != 0;
            n.n = c[5].getIntValue() != 0;
            n.k = (Genre) juce::jlimit (0, 3, c[6].getIntValue());
            w.notes.push (n);
        }
        w.ranger();
    }
    sortie = r;
    return true;
}

namespace
{
juce::String idCible (int p)
{
    return estCourbe (p) ? "courbe" + juce::String (courbeDe (p) + 1) + "." + juce::String (reglageDe (p)) : table()[(size_t) p].id;
}
int cible (const juce::String& id)
{
    if (! id.startsWith ("courbe") || ! id.containsChar ('.'))
        return indice (id);
    const int c = id.substring (6).getIntValue() - 1, k = id.fromFirstOccurrenceOf (".", false, false).getIntValue();
    return c >= 0 && c < nbCourbes && k >= 0 && k < nbReglagesCourbe ? cibleCourbe (c, k) : -1;
}
} // namespace

juce::String ecrire (const Mouvements& m)
{
    juce::StringArray l;
    for (const auto& x : m.c)
    {
        if (! x.on)
        {
            l.add ({});
            continue;
        }
        juce::String t;
        t << (int) x.fam << "," << (int) x.pas << "," << (x.muette ? 1 : 0) << "," << (x.evolue ? 1 : 0) << "," << (int) x.reg.graine;
        for (float r : x.reg.v)
            t << "," << juce::String (r, 4);
        t << "," << juce::String (x.amount, 4) << "," << juce::String (x.vitesse, 4);
        if (x.dessinee)
            for (int i = 0; i < x.c.taille(); ++i)
            {
                const auto& p = x.c.point (i);
                t << " " << juce::String (p.x, 5) << "," << juce::String (p.y, 4) << "," << juce::String (p.tension, 3) << "," << (int) p.type;
            }
        l.add (t);
    }
    juce::StringArray q;
    for (const auto& x : m.liens)
        if (x.param >= 0)
            q.add (idCible (x.param) + "," + juce::String ((int) x.courbe) + "," + juce::String (x.moins, 4) + "," + juce::String (x.plus, 4) + ",r");
    return l.joinIntoString (";") + "#" + q.joinIntoString (";");
}

void lire (const juce::String& t, const Valeurs& v, Mouvements& sortie)
{
    Mouvements m;
    const auto courbes = juce::StringArray::fromTokens (t.upToFirstOccurrenceOf ("#", false, false), ";", "");
    const auto borner = [] (const juce::String& s, float a, float b) {
        const float q = s.getFloatValue();
        return std::isfinite (q) ? juce::jlimit (a, b, q) : a;
    };
    for (int i = 0; i < juce::jmin (nbCourbes, courbes.size()); ++i)
    {
        const auto mots = juce::StringArray::fromTokens (courbes[i], " ", "");
        const auto c = juce::StringArray::fromTokens (mots[0], ",", "");
        if (c.size() < 9)
            continue;
        auto& x = m.c[(size_t) i];
        x.on = true;
        x.fam = (uint8_t) juce::jlimit (0, droz::courbes::nombreFamilles - 1, c[0].getIntValue());
        x.pas = (uint8_t) juce::jlimit (1, 128, c[1].getIntValue());
        x.muette = c[2].getIntValue() != 0;
        x.evolue = c[3].getIntValue() != 0;
        x.reg.graine = (uint32_t) juce::jmax (1, c[4].getIntValue());
        for (int k = 0; k < droz::courbes::nombreReglages; ++k)
            x.reg.v[(size_t) k] = borner (c[5 + k], 0, 1);
        if (c.size() >= 11)
        {
            x.amount = borner (c[9], 0, 1);
            x.vitesse = borner (c[10], 0, 1);
        }
        refaire (x);
        if (mots.size() > 1)
        {
            x.c.vider();
            for (int k = 1; k < mots.size(); ++k)
            {
                const auto p = juce::StringArray::fromTokens (mots[k], ",", "");
                if (p.size() >= 4)
                    x.c.ajouter (borner (p[0], 0, 1), borner (p[1], 0, 1), borner (p[2], -1, 1), (droz::courbes::Segment) juce::jlimit (0, 2, p[3].getIntValue()));
            }
            x.c.trier();
            x.dessinee = true;
        }
    }
    for (const auto& mot : juce::StringArray::fromTokens (t.fromFirstOccurrenceOf ("#", false, false), ";", ""))
    {
        const auto c = juce::StringArray::fromTokens (mot, ",", "");
        const int i = c.size() < 4 ? -1 : cible (c[0]), k = c[1].getIntValue();
        if (i < 0 || k < 0 || k >= nbCourbes || ! m.c[(size_t) k].on || m.lienDe (i) >= 0)
            continue;
        if (estCourbe (i) ? ! m.c[(size_t) courbeDe (i)].on || m.boucle (k, courbeDe (i)) : ! table()[(size_t) i].courbable())
            continue;
        float a = borner (c[2], -1, 1), b = borner (c[3], -1, 1);
        if (c[4] != "r" && ! estCourbe (i)) // jusqu'a la 0.2 : deux places fixes, et non un ecart autour du potard
        {
            const float ici = table()[(size_t) i].versPart (v[(size_t) i]);
            a -= ici;
            b -= ici;
        }
        m.liens.push ({ (int16_t) i, (uint8_t) k, a, b });
    }
    sortie = m;
}

juce::String ecrire (const Valeurs& v, std::initializer_list<Groupe> groupes, const juce::String& prefixe)
{
    juce::StringArray l;
    for (int i = 0; i < nbPar; ++i)
    {
        const auto& d = table()[(size_t) i];
        if (std::find (groupes.begin(), groupes.end(), d.groupe) == groupes.end())
            continue;
        const float x = v[(size_t) i];
        l.add ((prefixe.isNotEmpty() && d.id.startsWith (prefixe) ? d.id.substring (prefixe.length()) : d.id) + "="
               + (d.continu() ? juce::String (x, 5) : juce::String (juce::roundToInt (x))));
    }
    return l.joinIntoString (" ");
}

int lire (const juce::String& t, Valeurs& v, const juce::String& prefixe)
{
    int inconnus = 0;
    for (const auto& mot : juce::StringArray::fromTokens (t, " \n", ""))
    {
        if (! mot.containsChar ('='))
            continue;
        const auto id = mot.upToFirstOccurrenceOf ("=", false, false);
        int i = prefixe.isEmpty() ? -1 : indice (prefixe + id);
        if (i < 0)
            i = indice (id);
        const float x = mot.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
        if (i < 0 || ! std::isfinite (x))
        {
            ++inconnus;
            continue;
        }
        const auto& d = table()[(size_t) i];
        v[(size_t) i] = juce::jlimit (d.min, d.max, x);
    }
    return inconnus;
}
} // namespace riff
