#pragma once

#include <droz/ui.h>

#include <array>
#include <functional>

// Etape EA (Fx, 31/12/2026) : l'image de Compost, « l'etape d'avant le vegetal ». Une coupe de sol et, de chaque cote de la
// partition, une gaine de champignon qui porte huit spores, une par voix ; devant le nom de chaque voix, une graine. Trois
// planches du domaine public (images/LISEZMOI.md). Les dessins sont en gris : leurs couleurs viennent de droz::ui.

/** Les huit spores et les huit graines, chacune dans la couleur de sa voix. Faites une fois, partagees entre les fenetres
    ouvertes (juce::SharedResourcePointer), rendues avec la derniere. L'indice est la rangee de la voix (Cycle::ordre). */
struct Teintes
{
    static constexpr int nb = 8;
    Teintes();
    std::array<juce::Image, nb> spore, graine;
    juce::Image gaine, coupe; // la gaine sans ses spores, et la coupe de sol qui s'efface vers la partition
};

/** Le fond de la page : le sol et les deux gaines, sur les cotes seulement. Dessine une fois par taille. */
class Sol
{
public:
    void dessiner (juce::Graphics&, juce::Rectangle<int> page);

private:
    juce::SharedResourcePointer<Teintes> teintes;
    juce::Image cache;
};

/** Une colonne de spores (la droite est le miroir de la gauche). Chaque spore s'eclaire quand sa voix joue. La colonne ne
    prend la souris que sur les spores. */
class Spores final : public juce::Component, public juce::TooltipClient, private juce::Timer
{
public:
    explicit Spores (bool aDroite);
    std::function<float (int rangee)> lumiere; // 0 a 1
    std::function<void (int rangee)> clic;
    std::function<juce::String (int rangee)> aide;

    static constexpr int nb = Teintes::nb, largeur = 142; // jusqu'au bloc du nom des voix
    /** La spore d'une rangee, dans la page. */
    static juce::Rectangle<int> zone (int rangee, bool aDroite, int largeurPage);
    int rangeeSous (juce::Point<int>) const; // -1 : aucune

    /** Relit la lumiere des huit spores ; si l'une a change, toute la colonne se redessine. Vrai alors. */
    bool relever();

    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override { return clic != nullptr && rangeeSous ({ x, y }) >= 0; }
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void visibilityChanged() override { suivre(); }
    void parentHierarchyChanged() override { suivre(); }

private:
    void suivre();
    void timerCallback() override { relever(); }
    juce::SharedResourcePointer<Teintes> teintes;
    bool droite = false;
    std::array<float, nb> vues {}; // la lumiere dessinee ; seul relever() la change
    bool relevees = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Spores)
};
