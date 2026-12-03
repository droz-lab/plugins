#include "Portee.h"

#include <CompostNotation.h>

#include <algorithm>
#include <cmath>

namespace compost_plugin::portee
{
namespace
{
// Glyphes SMuFL de Leland (notation/LISEZMOI.md) et leur boite en interlignes (metadata.json de la police : coin
// sud-ouest, coin nord-est, y vers le haut, origine = point d'appui du glyphe).
enum Glyphe
{
    cleSol,
    cleFa,
    ronde,
    bemol,
    becarre,
    diese,
    doubleDiese,
    doubleBemol,
    noire, // tete noire (melodie, etape P)
    nbGlyphes
};
struct Boite
{
    juce::juce_wchar code;
    float x0, y0, x1, y1;
};
constexpr Boite boites[nbGlyphes] = {
    { 0xE050, 0.0f, -2.664f, 2.556f, 4.448f }, // gClef, appui sur la ligne du sol
    { 0xE062, 0.0f, -2.468f, 2.656f, 1.004f }, // fClef, appui sur la ligne du fa
    { 0xE0A2, 0.0f, -0.536f, 1.492f, 0.544f }, // noteheadWhole
    { 0xE260, 0.0f, -0.704f, 0.812f, 1.812f }, // accidentalFlat
    { 0xE261, 0.0f, -1.292f, 0.684f, 1.300f }, // accidentalNatural
    { 0xE262, 0.0f, -1.332f, 0.976f, 1.336f }, // accidentalSharp
    { 0xE263, 0.0f, -0.548f, 1.100f, 0.552f }, // accidentalDoubleSharp
    { 0xE264, 0.0f, -0.704f, 1.484f, 1.812f }, // accidentalDoubleFlat
    { 0xE0A4, 0.0f, -0.532f, 1.300f, 0.528f }, // noteheadBlack (boite mesuree dans Leland.otf, fontTools, 2026-12-03)
};

// Chaque glyphe en chemin, a l'echelle d'un interligne, origine au point d'appui, y vers le bas. Fait une fois, au
// premier dessin (fil de message), depuis la police embarquee : le rendu ne depend pas de la facon dont chaque systeme
// interprete la hauteur d'une police.
const juce::Path& glyphe (Glyphe g)
{
    static const std::array<juce::Path, nbGlyphes> chemins = []
    {
        std::array<juce::Path, nbGlyphes> c;
        auto police = juce::Typeface::createSystemTypefaceFor (CompostNotation::Leland_otf,
                                                               static_cast<size_t> (CompostNotation::Leland_otfSize));
        if (police == nullptr)
            return c;
        const juce::Font f (juce::FontOptions (police).withHeight (100.0f));
        for (int i = 0; i < nbGlyphes; ++i)
        {
            const auto& b = boites[i];
            juce::GlyphArrangement ga;
            ga.addLineOfText (f, juce::String::charToString (b.code), 0.0f, 0.0f);
            juce::Path p;
            ga.createPath (p);
            const auto r = p.getBounds();
            if (r.isEmpty())
                continue;
            const float echelle = (b.y1 - b.y0) / r.getHeight();
            p.applyTransform (juce::AffineTransform::translation (-r.getX(), -r.getY())
                                  .scaled (echelle)
                                  .translated (b.x0, -b.y1));
            c[static_cast<size_t> (i)] = std::move (p);
        }
        return c;
    }();
    return chemins[static_cast<size_t> (g)];
}

void poser (juce::Graphics& g, Glyphe quoi, float x, float y, float interligne)
{
    g.fillPath (glyphe (quoi), juce::AffineTransform::scale (interligne).translated (x, y));
}

Glyphe glypheAlteration (int a) noexcept
{
    switch (a)
    {
        case -2: return doubleBemol;
        case -1: return bemol;
        case 1: return diese;
        case 2: return doubleDiese;
        default: return becarre;
    }
}

float largeurGlyphe (Glyphe g) noexcept { return boites[g].x1 - boites[g].x0; }

constexpr float largeurTete = 1.492f; // ronde, en interlignes
constexpr float pasAlteration = 1.15f; // d'une colonne d'alterations a la suivante
} // namespace

juce::String nom (int lettre, int alteration)
{
    static const char* noms[7] = { "Do", "R\xc3\xa9", "Mi", "Fa", "Sol", "La", "Si" };
    juce::String n = juce::String::fromUTF8 (noms[juce::jlimit (0, 6, lettre)]);
    switch (alteration)
    {
        case -2: return n + "bb";
        case -1: return n + "b";
        case 1: return n + "#";
        case 2: return n + "x";
        default: return n;
    }
}

juce::String nom (int lettre, int alteration, int octave) { return nom (lettre, alteration) + juce::String (octave - 1); }

std::array<int, 7> alterationsArmature (int quintes) noexcept
{
    static constexpr int dieses[7] { 3, 0, 4, 1, 5, 2, 6 }; // fa do sol re la mi si
    static constexpr int bemols[7] { 6, 2, 5, 1, 4, 0, 3 }; // si mi la re sol do fa
    std::array<int, 7> a {};
    for (int i = 0; i < std::abs (quintes) && i < 7; ++i)
        a[static_cast<size_t> (quintes > 0 ? dieses[i % 7] : bemols[i % 7])] += quintes > 0 ? 1 : -1;
    return a;
}

int pasArmature (int quintes, int k) noexcept
{
    // Portee du haut : fa5 do5 sol5 re5 la4 mi5 si4 pour les dieses, si4 mi5 la4 re5 sol4 do5 fa4 pour les bemols.
    static constexpr int dieses[7] { 10, 7, 11, 8, 5, 9, 6 };
    static constexpr int bemols[7] { 6, 9, 5, 8, 4, 7, 3 };
    return quintes >= 0 ? dieses[k % 7] : bemols[k % 7];
}

Modele modeleDe (const Table& t) noexcept
{
    Modele m;
    if (t.cases <= 0 || t.cases > casesMax || ! t.orthographiee)
        return m;
    m.valide = true;
    m.cases = t.cases;
    m.quintes = t.quintes;
    m.accordsParMesure = juce::jmax (1, t.accordsParMesure);
    const auto armatureLettres = alterationsArmature (t.quintes);

    // Alterations en cours dans la mesure, par portee, lettre et octave (-1 a 10).
    int enCours[2][7][12] {};
    for (int i = 0; i < t.cases; ++i)
    {
        if (i % m.accordsParMesure == 0)
            for (auto& portee : enCours)
                for (int l = 0; l < 7; ++l)
                    for (auto& o : portee[l])
                        o = armatureLettres[static_cast<size_t> (l)];

        auto& a = m.accords[static_cast<size_t> (i)];
        a.n = voixTable;
        for (int v = 0; v < voixTable; ++v)
        {
            auto& n = a.notes[static_cast<size_t> (v)];
            n.voix = v;
            n.lettre = juce::jlimit (0, 6, static_cast<int> (t.lettres[i][v]));
            n.alteration = t.alterations[i][v];
            n.octave = t.octaves[i][v];
            n.pas = pas (n.lettre, n.octave);
            n.bas = enBas (v);
            for (int w = 0; w < v; ++w)
                n.unisson = n.unisson || (enBas (w) == n.bas && t.hauteurs[i][w] == t.hauteurs[i][v]);
            if (n.unisson)
                continue;
            // Comme l'export MusicXML : l'alteration se dessine quand elle differe de ce qui court dans la mesure.
            int& courante = enCours[n.bas ? 1 : 0][n.lettre][juce::jlimit (0, 11, n.octave + 1)];
            n.alterationVisible = n.alteration != courante;
            courante = n.alteration;
        }

        // Secondes : sur chaque portee, de bas en haut, une tete a un pas (ou zero) de la precedente non decalee passe
        // a droite.
        for (int portee = 0; portee < 2; ++portee)
        {
            std::array<Note*, voixTable> tri {};
            int k = 0;
            for (auto& n : a.notes)
                if (n.bas == (portee == 1) && ! n.unisson)
                    tri[static_cast<size_t> (k++)] = &n;
            std::sort (tri.begin(), tri.begin() + k, [] (const Note* x, const Note* y) { return x->pas < y->pas; });
            for (int j = 1; j < k; ++j)
            {
                const auto* avant = tri[static_cast<size_t> (j - 1)];
                tri[static_cast<size_t> (j)]->decalee = ! avant->decalee && tri[static_cast<size_t> (j)]->pas - avant->pas <= 1;
            }
        }

        // Colonnes d'alterations : de haut en bas, la premiere colonne ou rien n'est a moins de six pas, mesures a la
        // place dessinee (les deux portees sont ecartees de ecartPortees pas chacune).
        const auto place = [] (const Note* x) { return x->pas + (x->bas ? -ecartPortees : ecartPortees); };
        std::array<Note*, voixTable> visibles {};
        int k = 0;
        for (auto& n : a.notes)
            if (n.alterationVisible && ! n.unisson)
                visibles[static_cast<size_t> (k++)] = &n;
        std::sort (visibles.begin(), visibles.begin() + k, [&place] (const Note* x, const Note* y) { return place (x) > place (y); });
        for (int j = 0; j < k; ++j)
        {
            auto* n = visibles[static_cast<size_t> (j)];
            for (int col = 0;; ++col)
            {
                bool libre = true;
                for (int q = 0; q < j; ++q)
                    libre = libre && ! (visibles[static_cast<size_t> (q)]->colonneAlteration == col
                                        && std::abs (place (visibles[static_cast<size_t> (q)]) - place (n)) < 6);
                if (libre)
                {
                    n->colonneAlteration = col;
                    break;
                }
            }
        }
    }
    return m;
}

//==============================================================================
float largeurDebut (int quintes, float interligne) noexcept
{
    return interligne * (0.6f + 2.8f + 0.8f + static_cast<float> (std::min (7, std::abs (quintes))) * 1.0f + 0.6f);
}

namespace
{
// Deux colonnes d'alterations, deux tetes (seconde), puis deux colonnes de noms de 3,8 interlignes (une seconde pousse
// les noms apres la tete decalee et le second nom dans la colonne suivante) ; en interlignes, plus 8 pixels de marge.
float facteurAccord (bool noms) noexcept
{
    return 2.0f * pasAlteration + 0.3f + 2.0f * largeurTete + (noms ? 0.5f + 2.0f * 3.8f : 0.0f);
}
} // namespace

float largeurAccord (float interligne, bool noms) noexcept { return interligne * facteurAccord (noms) + 8.0f; }

float interligneMax (float largeur, bool noms) noexcept { return (largeur - 8.0f) / facteurAccord (noms); }

void dessinerLignes (juce::Graphics& g, float x0, float x1, const Mise& mise, juce::Colour couleur)
{
    g.setColour (couleur);
    for (int p = 2; p <= 10; p += 2)
    {
        g.fillRect (juce::Rectangle<float> (x0, mise.y (p, false) - 0.5f, x1 - x0, 1.0f));
        g.fillRect (juce::Rectangle<float> (x0, mise.y (-p, true) - 0.5f, x1 - x0, 1.0f));
    }
}

void dessinerBarre (juce::Graphics& g, float x, const Mise& mise, juce::Colour couleur)
{
    g.setColour (couleur);
    g.fillRect (juce::Rectangle<float> (x - 0.5f, mise.y (10, false), 1.0f, mise.y (2, false) - mise.y (10, false)));
    g.fillRect (juce::Rectangle<float> (x - 0.5f, mise.y (-2, true), 1.0f, mise.y (-10, true) - mise.y (-2, true)));
}

float dessinerDebut (juce::Graphics& g, float x, const Mise& mise, int quintes, juce::Colour couleur)
{
    const float s = mise.interligne;
    g.setColour (couleur);
    // Trait d'accolade : les deux portees forment un systeme.
    g.fillRect (juce::Rectangle<float> (x, mise.y (10, false), 1.0f, mise.y (-10, true) - mise.y (10, false)));
    x += 0.6f * s;
    poser (g, cleSol, x, mise.y (4, false), s); // la cle de sol s'appuie sur la ligne du sol4
    poser (g, cleFa, x, mise.y (-4, true), s);  // la cle de fa sur celle du fa3
    x += 2.8f * s + 0.8f * s;
    const int n = std::min (7, std::abs (quintes));
    const auto quoi = quintes > 0 ? diese : bemol;
    for (int k = 0; k < n; ++k)
    {
        poser (g, quoi, x, mise.y (pasArmature (quintes, k), false), s);
        poser (g, quoi, x, mise.y (pasArmature (quintes, k) - 14, true), s);
        x += 1.0f * s;
    }
    return x + 0.6f * s;
}

juce::Rectangle<float> boiteTete (float x, const Mise& mise, const Note& n) noexcept
{
    const float s = mise.interligne;
    const float xn = x - largeurTete * s * 0.5f + (n.decalee ? largeurTete * s : 0.0f);
    return juce::Rectangle<float> (xn, mise.y (n.pas, n.bas) - 0.55f * s, largeurTete * s, 1.1f * s).expanded (0.25f * s, 0.15f * s);
}

int voixSous (juce::Point<float> point, float x, const Mise& mise, const Accord& a) noexcept
{
    int trouvee = -1;
    float meilleure = 1.0e9f;
    for (int v = 0; v < a.n; ++v)
    {
        const auto& n = a.notes[static_cast<size_t> (v)];
        if (n.unisson)
            continue;
        const auto b = boiteTete (x, mise, n);
        if (b.contains (point))
            if (const float d = b.getCentre().getDistanceFrom (point); d < meilleure)
            {
                meilleure = d;
                trouvee = v;
            }
    }
    return trouvee;
}

void dessinerAccord (juce::Graphics& g, float x, const Mise& mise, const Accord& a,
                     const std::function<juce::Colour (int)>& couleur, bool noms)
{
    const float s = mise.interligne;
    const float xTete = x - largeurTete * s * 0.5f;
    bool decalage = false;
    for (int v = 0; v < a.n; ++v)
        decalage = decalage || (a.notes[static_cast<size_t> (v)].decalee && ! a.notes[static_cast<size_t> (v)].unisson);

    for (int v = 0; v < a.n; ++v)
    {
        const auto& n = a.notes[static_cast<size_t> (v)];
        if (n.unisson)
            continue;
        const auto c = couleur (n.voix);
        const float xn = xTete + (n.decalee ? largeurTete * s : 0.0f);

        // Lignes supplementaires, de la couleur de la note.
        g.setColour (c);
        const float l0 = xn - 0.35f * s, l1 = xn + (largeurTete + 0.35f) * s;
        if (! n.bas)
        {
            for (int p = 0; p >= n.pas; p -= 2)
                g.fillRect (juce::Rectangle<float> (l0, mise.y (p, n.bas) - 0.5f, l1 - l0, 1.2f));
            for (int p = 12; p <= n.pas; p += 2)
                g.fillRect (juce::Rectangle<float> (l0, mise.y (p, n.bas) - 0.5f, l1 - l0, 1.2f));
        }
        else
        {
            for (int p = 0; p <= n.pas; p += 2)
                g.fillRect (juce::Rectangle<float> (l0, mise.y (p, n.bas) - 0.5f, l1 - l0, 1.2f));
            for (int p = -12; p >= n.pas; p -= 2)
                g.fillRect (juce::Rectangle<float> (l0, mise.y (p, n.bas) - 0.5f, l1 - l0, 1.2f));
        }

        poser (g, ronde, xn, mise.y (n.pas, n.bas), s);
        if (n.alterationVisible)
        {
            const auto quoi = glypheAlteration (n.alteration);
            const float xa = xTete - 0.25f * s - largeurGlyphe (quoi) * s - static_cast<float> (n.colonneAlteration) * pasAlteration * s;
            poser (g, quoi, xa, mise.y (n.pas, n.bas), s);
        }
    }

    if (! noms)
        return;

    // Noms a droite des tetes ; deux noms trop proches en hauteur passent dans une colonne plus a droite.
    const float taille = juce::jlimit (9.0f, 13.0f, 1.1f * s);
    const auto police = droz::ui::body (taille);
    const float xNoms = xTete + largeurTete * s * (decalage ? 2.0f : 1.0f) + 0.5f * s;
    const float colonne = 3.8f * s;
    std::array<float, voixTable> ys {};
    std::array<int, voixTable> cols {};
    std::array<int, voixTable> ordre {};
    int k = 0;
    for (int v = 0; v < a.n; ++v)
        if (! a.notes[static_cast<size_t> (v)].unisson)
            ordre[static_cast<size_t> (k++)] = v;
    std::sort (ordre.begin(), ordre.begin() + k,
               [&a] (int x, int y) { return a.notes[static_cast<size_t> (x)].pas > a.notes[static_cast<size_t> (y)].pas; });
    g.setFont (police);
    for (int j = 0; j < k; ++j)
    {
        const auto& n = a.notes[static_cast<size_t> (ordre[static_cast<size_t> (j)])];
        const float y = mise.y (n.pas, n.bas);
        int col = 0;
        for (;; ++col)
        {
            bool libre = true;
            for (int q = 0; q < j; ++q)
                libre = libre && ! (cols[static_cast<size_t> (q)] == col && std::abs (ys[static_cast<size_t> (q)] - y) < 0.8f * taille);
            if (libre)
                break;
        }
        ys[static_cast<size_t> (j)] = y;
        cols[static_cast<size_t> (j)] = col;
        g.setColour (couleur (n.voix));
        g.drawText (nom (n.lettre, n.alteration, n.octave),
                    juce::Rectangle<float> (xNoms + static_cast<float> (col) * colonne, y - taille * 0.6f, colonne, taille * 1.2f),
                    juce::Justification::centredLeft, false);
    }
}

//==============================================================================
// Melodie (etape P).
ModeleMelodie modeleMelodie (const Table& t) noexcept
{
    ModeleMelodie m;
    if (t.cases <= 0 || t.cases > casesMax || ! t.orthographiee)
        return m;
    int nb = 0;
    const NoteLigne* ligne = ligneDe (t, partieMelodie, nb);
    if (nb == 0)
        return m;
    static constexpr int naturels[7] { 0, 2, 4, 5, 7, 9, 11 };
    const auto armature = alterationsArmature (t.quintes);
    const int parMesure = std::max (1, t.accordsParMesure);
    const int mpa = std::clamp (t.mesuresParAccord, 1, 2);
    // Alterations en cours dans la mesure, par lettre et octave (-1 a 10) ; +3 : pas encore ecrite (celle de l'armature).
    int enCours[7][12] {};
    int mesure = -1;
    for (int i = 0; i < nb; ++i)
    {
        const auto& x = ligne[i];
        if (x.lettre < 0 || x.lettre > 6 || x.alteration < -2 || x.alteration > 2 || ! (x.debut >= 0.0f))
            return {}; // une note sans orthographe : pas de portee pour la melodie
        const int k = static_cast<int> (x.debut + 1.0e-4f);
        if (k >= t.cases)
            continue; // au-dela du cycle (ne se joue pas)
        // La mesure de la note : une case = mpa mesures, ou 1 / parMesure mesure.
        const int numero = static_cast<int> (std::floor (x.debut * static_cast<float> (mpa) / static_cast<float> (parMesure) + 1.0e-4f));
        if (numero != mesure)
        {
            mesure = numero;
            for (auto& l : enCours)
                for (auto& o : l)
                    o = 3;
        }
        NoteMelodie n;
        n.lettre = x.lettre;
        n.alteration = x.alteration;
        const int base = naturels[x.lettre] + x.alteration;
        const int octave = static_cast<int> (std::floor ((static_cast<double> (x.hauteur) - base) / 12.0)) - 1;
        if (octave < -1 || octave > 10)
            return {};
        n.octave = static_cast<signed char> (octave);
        n.pas = static_cast<short> (pas (n.lettre, octave));
        n.debut = x.debut;
        int& courante = enCours[n.lettre][octave + 1];
        const int attendue = courante == 3 ? armature[static_cast<size_t> (n.lettre)] : courante;
        n.alterationVisible = attendue != n.alteration;
        courante = n.alteration;
        m.notes[static_cast<size_t> (m.n++)] = n;
    }
    m.valide = m.n > 0;
    return m;
}

void dessinerNoteMelodie (juce::Graphics& g, float x, const Mise& mise, const NoteMelodie& n, juce::Colour couleur)
{
    const float s = mise.interligne;
    const float l = largeurGlyphe (noire);
    const float xTete = x - l * s * 0.5f;
    g.setColour (couleur);
    const float l0 = xTete - 0.3f * s, l1 = xTete + (l + 0.3f) * s;
    for (int p = 0; p >= n.pas; p -= 2)
        g.fillRect (juce::Rectangle<float> (l0, mise.y (p, false) - 0.5f, l1 - l0, 1.2f));
    for (int p = 12; p <= n.pas; p += 2)
        g.fillRect (juce::Rectangle<float> (l0, mise.y (p, false) - 0.5f, l1 - l0, 1.2f));
    poser (g, noire, xTete, mise.y (n.pas, false), s);
    if (n.alterationVisible)
    {
        const auto quoi = glypheAlteration (n.alteration);
        poser (g, quoi, xTete - 0.2f * s - largeurGlyphe (quoi) * s, mise.y (n.pas, false), s);
    }
}

NoteEntrante noteEntrante (int hauteur, int quintes) noexcept
{
    // Orthographe la plus simple dans la tonalite : en dieses si l'armature en a (ou n'a rien), en bemols sinon.
    static constexpr int lettresDieses[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
    static constexpr int altDieses[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };
    static constexpr int lettresBemols[12] = { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 };
    static constexpr int altBemols[12] = { 0, -1, 0, -1, 0, 0, -1, 0, -1, 0, -1, 0 };
    const int h = juce::jlimit (0, 127, hauteur);
    const int pc = h % 12;
    NoteEntrante n;
    n.lettre = quintes < 0 ? lettresBemols[pc] : lettresDieses[pc];
    n.alteration = quintes < 0 ? altBemols[pc] : altDieses[pc];
    n.octave = h / 12 - 1;
    n.pas = pas (n.lettre, n.octave);
    n.bas = h < 60; // sous le do central : portee du bas
    n.alterationVisible = n.alteration != alterationsArmature (quintes)[static_cast<size_t> (n.lettre)];
    return n;
}

void dessinerNoteEntrante (juce::Graphics& g, float x, const Mise& mise, const NoteEntrante& n, juce::Colour couleur)
{
    const float s = mise.interligne;
    const float l = largeurGlyphe (noire);
    const float xTete = x - l * s * 0.5f;
    g.setColour (couleur);
    const float l0 = xTete - 0.3f * s, l1 = xTete + (l + 0.3f) * s;
    const auto trait = [&] (int p) { g.fillRect (juce::Rectangle<float> (l0, mise.y (p, n.bas) - 0.5f, l1 - l0, 1.2f)); };
    if (n.bas)
    {
        // Portee du bas : lignes aux pas -2 a -10 ; supplementaires au-dessus (do central) et au-dessous.
        for (int p = 0; p <= n.pas; p += 2)
            trait (p);
        for (int p = -12; p >= n.pas; p -= 2)
            trait (p);
    }
    else
    {
        for (int p = 0; p >= n.pas; p -= 2)
            trait (p);
        for (int p = 12; p <= n.pas; p += 2)
            trait (p);
    }
    poser (g, noire, xTete, mise.y (n.pas, n.bas), s);
    if (n.alterationVisible)
    {
        const auto quoi = glypheAlteration (n.alteration);
        poser (g, quoi, xTete - 0.2f * s - largeurGlyphe (quoi) * s, mise.y (n.pas, n.bas), s);
    }
}
} // namespace compost_plugin::portee
