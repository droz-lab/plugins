// Controles graphiques des reglages par son : potard a deux valeurs (base + plage de hasard), enveloppe A / D / R,
// filtre en miniature (coupe-bas et coupe-haut a tirer). Chaque reglage a une base et une plage de hasard tiree a
// chaque generation : glisser = la base, clic droit glisse (ou Alt) = le hasard, double-clic = defaut.
#pragma once

#include "Commun.h"

namespace pf::ui
{
/** Potard compact a deux valeurs : la base (glisser) et la plage de hasard autour d'elle (clic droit glisse,
    ou Alt + glisser), dessinee en anneau exterieur. Libelle sous le potard, remplace par la valeur au survol. */
class MiniPotard final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Hasard { aucun, absolu, octaves, proportion };
    struct Def
    {
        const char* libelle;
        const char* aide;
        float mini, maxi, defaut, centre; // centre > 0 : echelle courbee (frequences, temps)
        const char* unite;
        int decimales;
        Hasard hasard;
        float hasardMax, hasardFacteur; // absolu : demi-largeur = hasard x facteur (unite de la valeur)
        float echelle = 1.0f;           // valeur rangee dans le son = valeur affichee x echelle (base et hasard)
    };

    explicit MiniPotard (const Def& d);
    void definir (float base, float hasard);
    void couleur (juce::Colour c) { teinte = c; repaint(); }
    bool enCours() const { return glisse != Mode::rien; }
    bool montrerLibelle = false; // libelle sous le potard (sinon seulement la valeur au survol)
    std::function<void (float base, float hasard)> change;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    static juce::String texte (const Def& d, float v);

private:
    enum class Mode { rien, base, hasard };
    float norm (float v) const { return plage.convertTo0to1 (juce::jlimit (def.mini, def.maxi, v)); }
    void bornesHasard (float& lo, float& hi) const;

    Def def;
    juce::NormalisableRange<float> plage;
    float base = 0.0f, hasard = 0.0f;
    float normDepart = 0.0f, hasardDepart = 0.0f;
    Mode glisse = Mode::rien;
    juce::Colour teinte { 0xffe3b341 };
};

/** Enveloppe de volume A / D / R dessinee et editable : glisser un point (attaque, decay, release) le deplace,
    clic droit glisse (ou Alt) regle sa plage de hasard. */
class VueEnveloppe final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueEnveloppe();
    void definir (const ReglagesSon& r);
    void couleur (juce::Colour c) { teinte = c; repaint(); }
    bool enCours() const { return point >= 0; }
    std::function<void (int point, float base, float hasard)> change; // point 0 = A, 1 = D, 2 = R, 3 = niveau de maintien

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    float xDe (int p, float v) const;
    void majAide();

    juce::NormalisableRange<float> plages[3];
    float bases[3] {}, hasards[3] {};
    float maintien = 1.0f, hasardMaintien = 0.0f; // niveau apres le decay (0 = forme pointue)
    int point = -1;
    bool modeHasard = false;
    float departBase = 0.0f, departHasard = 0.0f, departMaintien = 1.0f;
    juce::Colour teinte { 0xffe3b341 };
};

/** Filtre du son en miniature : coupe-bas et coupe-haut (12 dB/oct), deux noeuds a tirer de gauche a droite.
    Clic droit glisse (ou Alt) sur un noeud : sa plage de hasard, en octaves, dessinee en bande autour de lui.
    Double-clic : grand ouvert. Inspire du filtre des lanes de CCB Granular. */
class FiltreMini final : public juce::Component, public juce::SettableTooltipClient
{
public:
    FiltreMini();
    void definir (const Plage& bas, const Plage& haut);
    void couleur (juce::Colour c) { teinte = c; repaint(); }
    bool enCours() const { return noeud >= 0; }
    std::function<void (int noeud, float base, float hasard)> change; // noeud 0 = coupe-bas, 1 = coupe-haut

    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { survol = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    float xDe (float hz) const;
    float hzDe (float x) const;
    int noeudProche (float x) const;

    Plage p[2] { { 20.0f, 0.0f }, { 20000.0f, 0.0f } };
    int noeud = -1, survol = -1;
    bool modeHasard = false;
    float departX = 0.0f, departHasard = 0.0f;
    juce::Colour teinte { 0xffe3b341 };
};

/** Reglages d'un son, en unites affichees (rangees dans le son x echelle). */
namespace defs
{
using H = MiniPotard::Hasard;
inline const MiniPotard::Def poids { "Poids", "Poids : probabilité d'être tiré à la génération (0 % = jamais).", 0, 100, 50, 0, "%", 0, H::aucun, 0, 0, 0.01f };
inline const MiniPotard::Def pitch { "Pitch", "Hauteur en demi-tons. Hasard : largeur de la cloche (tirage gaussien, le plus souvent près de la base).", -12, 12, 0, 0, "st", 1, H::absolu, 12, 1 };
inline const MiniPotard::Def haas { "Haas", "Haas : retarde la gauche (-) ou la droite (+) de ce son, en ms. Hasard : largeur de la cloche.", -20, 20, 0, 0, "ms", 1, H::absolu, 20, 1 };
inline const MiniPotard::Def volume { "Volume", "Volume du son.", -48, 12, 0, 0, "dB", 1, H::absolu, 24, 1 };
} // namespace defs
} // namespace pf::ui
