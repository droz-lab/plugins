#pragma once

// Aides communes aux fichiers de l'interface (etape AA de la chaine 6 : PluginEditor.cpp decoupe en un fichier par
// composant, sans changement de comportement). Prive au plugin : inclus seulement par les .cpp de l'interface.
#include "PluginEditor.h"
#include "Savoir.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace compost_editeur
{
inline juce::String utf8 (const char* texte) { return juce::String::fromUTF8 (texte); }
inline juce::String utf8 (const std::string& texte) { return juce::String::fromUTF8 (texte.c_str()); }

inline int valeur (const PluginProcessor& p, const char* id)
{
    return juce::roundToInt (p.apvts.getRawParameterValue (id)->load());
}

inline constexpr int suggestionsMax = 8; // en tete du selecteur (etape BA4, panneau de la case)
inline constexpr int suggestionsTete = 5; // etape CC : la tete du selecteur, a cote de la duree, du motif et de la saisie

// Etape BA4 (notation standard de la batterie, comme la maquette) : une seule portee de cinq lignes, chaque instrument a
// sa place d'usage (en pas : 0 = ligne du bas, 1 = premier interligne... 8 = ligne du haut). Pieds (kick, charley au
// pied) hampes en bas ; mains hampes en haut. Tetes en croix pour les cymbales et le charley. Sans place : pas dessine.
// Source des places : Weinberg, "Guidelines for Drumset Notation", Percussive Notes 1994 (repris par la plupart des
// methodes) ; les toms suivent leur hauteur.
inline constexpr int pasInconnu = -100;
inline int pasDePercussion (int note) noexcept
{
    switch (note)
    {
        case 49: case 57: return 10;           // crash : sur la ligne supplementaire au-dessus
        case 42: case 46: return 9;            // charley ferme, ouvert : interligne au-dessus de la ligne du haut
        case 51: case 59: return 8;            // ride : sur la ligne du haut
        case 50: return 7;                     // tom aigu
        case 48: case 47: return 6;            // toms medium
        case 37: case 38: case 39: case 40: return 5; // caisse claire, cercle, clap
        case 45: return 4;                     // tom grave
        case 41: case 43: return 3;            // tom basse
        case 35: case 36: return 1;            // kick
        case 44: return -1;                    // charley au pied
        default: return pasInconnu;
    }
}
// Etape CF : la voix FX sur la portee rythmique, chaque effet a la place d'un instrument : Impact au kick (pied),
// Roulement a la caisse claire, Bruit descendant au tom aigu, Montee a la ride, Bruit montant au charley ouvert (un rond),
// Coup inverse au crash (au-dessus). Etape DB : Echo au tom medium, Coupure au charley au pied (une croix sous la portee),
// Descente au tom basse, Balayage au charley ferme (une croix au-dessus).
inline int percussionDuFx (int note) noexcept
{
    switch (note)
    {
        case 36: return 36; // Impact
        case 37: return 57; // Coup inverse
        case 38: return 38; // Roulement
        case 39: return 51; // Montee
        case 40: return 46; // Bruit montant
        case 41: return 50; // Bruit descendant
        case 42: return 48; // Echo (etape DB)
        case 43: return 44; // Coupure
        case 44: return 41; // Descente
        case 45: return 42; // Balayage
        default: return -1;
    }
}
inline bool rythmique (int role) noexcept { return role == compost_plugin::partieBatterie || role == compost_plugin::partieFx; }
inline bool auPied (int note) noexcept { return note == 35 || note == 36 || note == 44; }
inline bool teteEnCroix (int note) noexcept { return note == 42 || note == 44 || note == 49 || note == 57 || note == 51 || note == 59; }

inline const char* nomDuRole (int partie)
{
    switch (partie)
    {
        case compost_plugin::partieBasse: return "la basse";
        case compost_plugin::partieArpege: return "l'arpège";
        case compost_plugin::partieMelodie: return "la mélodie";
        case compost_plugin::partieBatterie: return "la batterie";
        case compost_plugin::partieNappe: return "la nappe";
        case compost_plugin::partieContrechant: return "le contrechant";
        case compost_plugin::partieFx: return "les FX";
        default: return "les accords";
    }
}

// Une probabilite en pourcentage entier ; une part non nulle qui s'arrondirait a 0 s'ecrit "< 1 %".
inline juce::String pourcent (double p)
{
    const int n = juce::roundToInt (p * 100.0);
    return (n == 0 && p > 0.0) ? juce::String ("< 1 %") : juce::String (n) + " %";
}

inline const char* nomDePortee (int role)
{
    switch (role)
    {
        case compost_plugin::partieBasse: return "Basse";
        case compost_plugin::partieArpege: return "Arp\xc3\xa8ge";
        case compost_plugin::partieMelodie: return "M\xc3\xa9lodie";
        case compost_plugin::partieBatterie: return "Batterie";
        case compost_plugin::partieNappe: return "Nappe";
        case compost_plugin::partieContrechant: return "Contrechant";
        case compost_plugin::partieFx: return "FX";
        default: return "Accords";
    }
}
inline constexpr int toutesLesPortees = (1 << compost_plugin::nbRoles) - 1;
inline constexpr float hauteurLettres = 14.0f; // etape AM : bande des lettres de la forme au-dessus de la melodie
inline constexpr float hauteurNoms = 15.0f; // bande des noms de notes au-dessus d'une portee peu dense

// Le de (retour 5 de Fx : "Nouvelle" devient un symbole) : une face de cinq, les points en creux.
inline juce::Path faceDeDe()
{
    juce::Path p;
    p.addRoundedRectangle (0.0f, 0.0f, 20.0f, 20.0f, 4.0f);
    for (const auto& point : { juce::Point<float> (5.5f, 5.5f), { 14.5f, 5.5f }, { 10.0f, 10.0f }, { 5.5f, 14.5f }, { 14.5f, 14.5f } })
        p.addEllipse (point.x - 1.9f, point.y - 1.9f, 3.8f, 3.8f);
    p.setUsingNonZeroWinding (false);
    return p;
}

// Etape BA1 : la fleche de retour (annuler le dernier tirage du de) et la roue des Preferences, en traits (ShapeButton).
inline juce::Path flecheRetour()
{
    juce::Path p;
    p.startNewSubPath (6.0f, 2.0f);
    p.lineTo (2.0f, 6.0f);
    p.lineTo (6.0f, 10.0f);
    p.startNewSubPath (2.5f, 6.0f);
    p.lineTo (12.0f, 6.0f);
    p.addCentredArc (12.0f, 11.0f, 5.0f, 5.0f, 0.0f, 0.0f, juce::MathConstants<float>::pi, false);
    p.lineTo (7.0f, 16.0f);
    juce::Path trait;
    juce::PathStrokeType (1.6f).createStrokedPath (trait, p);
    return trait;
}

inline juce::Path roue()
{
    // Etape CB (R2 de Fx) : une roue crantee pleine (8 dents, un trou au centre) ; l'ancien dessin rappelait un soleil.
    juce::Path p;
    constexpr int dents = 8;
    constexpr float rDent = 7.6f, rPied = 5.6f, c = 8.0f;
    const float pas = juce::MathConstants<float>::twoPi / static_cast<float> (dents);
    for (int k = 0; k < dents; ++k)
    {
        const float a = static_cast<float> (k) * pas;
        const float angles[4] = { a - 0.30f * pas, a - 0.18f * pas, a + 0.18f * pas, a + 0.30f * pas };
        const float rayons[4] = { rPied, rDent, rDent, rPied };
        for (int i = 0; i < 4; ++i)
        {
            const float x = c + rayons[i] * std::sin (angles[i]), y = c - rayons[i] * std::cos (angles[i]);
            if (k == 0 && i == 0)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
    }
    p.closeSubPath();
    p.addEllipse (c - 2.4f, c - 2.4f, 4.8f, 4.8f);
    p.setUsingNonZeroWinding (false); // le trou du centre
    p.addRectangle (0.0f, 0.0f, 0.01f, 0.01f); // garde la boite 0..16 (la forme est mise a l'echelle de son bouton)
    p.addRectangle (15.99f, 15.99f, 0.01f, 0.01f);
    return p;
}

// Etape CD (R4) : le cadenas d'une voix, ferme (verrouillee) ou ouvert, en traits pleins (ShapeButton), boite 0..16.
inline juce::Path cadenas (bool ferme)
{
    juce::Path p;
    p.addRoundedRectangle (3.0f, 7.5f, 10.0f, 7.5f, 1.2f);
    juce::Path anse;
    if (ferme)
    {
        anse.startNewSubPath (5.2f, 7.5f);
        anse.lineTo (5.2f, 5.0f);
        anse.addCentredArc (8.0f, 5.0f, 2.8f, 2.8f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, false);
        anse.lineTo (10.8f, 7.5f);
    }
    else
    {
        anse.startNewSubPath (10.8f, 7.5f);
        anse.lineTo (10.8f, 4.0f);
        anse.addCentredArc (13.2f, 4.0f, 2.4f, 2.4f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, false);
        anse.lineTo (15.6f, 5.5f);
    }
    juce::Path trait;
    juce::PathStrokeType (1.6f).createStrokedPath (trait, anse);
    p.addPath (trait);
    p.addRectangle (0.0f, 0.0f, 0.01f, 0.01f); // garde la boite 0..16
    p.addRectangle (15.99f, 15.99f, 0.01f, 0.01f);
    return p;
}

// Part du style en pourcentage, virgule decimale : "3,1 %", "0,04 %", "< 0,01 %".
inline juce::String partTexte (double p)
{
    const double x = p * 100.0;
    if (x > 0.0 && x < 0.01)
        return utf8 ("< 0,01 %");
    // Arrondi a la main : juce::String (double, n) ne borne pas toujours les decimales.
    const int decimales = x >= 10.0 ? 0 : (x >= 0.1 ? 1 : 2);
    const int echelle = decimales == 0 ? 1 : (decimales == 1 ? 10 : 100);
    const auto n = static_cast<juce::int64> (std::llround (x * echelle));
    juce::String t (n / echelle);
    if (decimales > 0)
        t << "," << juce::String (n % echelle).paddedLeft ('0', decimales);
    return t + " %";
}

// Nom court d'un style pesable (champ "style" de son profil dans la base embarquee), "?" s'il manque.
inline juce::String nomStyle (int k)
{
    if (k < 0 || k >= compost_plugin::nbStylesPeses)
        return "?";
    const auto* p = compost_plugin::baseEmbarquee().profil (compost_plugin::stylesPeses[k]);
    return p != nullptr ? juce::String::fromUTF8 (p->style.c_str()) : juce::String ("?");
}

// Nom court d'un style sur son etiquette de la banque (etape X : les noms de PALIER-4.md 4.4, qui tiennent sur une
// etiquette) ; l'info-bulle donne le nom complet.
inline juce::String nomEtiquette (int k)
{
    static const char* const noms[compost_plugin::nbStylesPeses] = { "Pop rock", "Jazz", "Blues", "Latin", "Folk", "Soul funk",
                                                                     "Classique", "Electro", "Hip-hop", "Reggae", "Metal", "Punk" };
    return k >= 0 && k < compost_plugin::nbStylesPeses ? juce::String (noms[k]) : juce::String ("?");
}

// Les poids de style, pour savoir s'ils ont change (selecteur, menu des formes).
inline juce::String empreintePoids (PluginProcessor& p)
{
    juce::String t;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        t << juce::roundToInt (p.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f) << ",";
    return t;
}

// Score de style, une decimale, virgule : "2,6".
inline juce::String scoreTexte (float x)
{
    const auto n = static_cast<juce::int64> (std::llround (std::min (99.0f, std::max (0.0f, x)) * 10.0f));
    return juce::String (n / 10) + "," + juce::String (n % 10);
}

// Un grand nombre, par paquets de trois chiffres : "116 532 962".
inline juce::String nombreTexte (double n)
{
    if (! std::isfinite (n) || n < 0.0)
        return "?";
    auto t = juce::String (static_cast<juce::int64> (std::llround (std::min (n, 9.0e18))));
    for (int i = t.length() - 3; i > 0; i -= 3)
        t = t.substring (0, i) + juce::String (" ") + t.substring (i);
    return t;
}
} // namespace compost_editeur

// Dans chaque fichier de l'interface : les aides et les raccourcis de droz::ui.
using namespace compost_editeur;
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;
