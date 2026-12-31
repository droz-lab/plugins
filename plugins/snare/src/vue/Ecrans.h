// Droz Snare, onglet FX : les ecrans de Patafill (yoy), d'apres les modules de CCB Rack (poignees a attraper,
// courbes, mesures en direct), aux couleurs de droz::ui. Compresseur, EQ (spectre en fond), OTT (bandes), saturation, reverb, clipper, limiteur,
// transient shaper et fader de sortie. Tous relies aux parametres de Snare (ids::, plugin/Parametres.h).
#pragma once

#include "master/ChaineMaster.h"
#include "plugin/Parametres.h"

#include <droz/ui.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <ui/rack/RackSpectrum.h>

#include <array>
#include <functional>

namespace snare::vue
{
using fx::Mesures;

/** Teintes des ecrans, toutes prises dans droz::ui : l'orange pour ce qui se regle, le bleu (piste 2) pour la
    seconde courbe d'un meme ecran, le rose (piste 7) pour ce qui est rogne ou reduit. */
namespace neon
{
inline const juce::Colour ambre = droz::ui::colours::accent, magenta = droz::ui::colours::track (6),
    cyan = droz::ui::colours::track (1), braise = droz::ui::colours::accent, brume = droz::ui::colours::dim,
    corail = droz::ui::colours::track (6), phosphore = droz::ui::colours::accent, violet = droz::ui::colours::accent,
    givre = droz::ui::colours::accent;
}

/** Petit ecran interactif (port de RackScreen de CCB Rack) : des poignees qui pilotent chacune un parametre en X
    et / ou en Y ; Maj = fin, double-clic = defaut, molette ou Alt + haut / bas = un troisieme reglage. */
class Ecran : public juce::Component, public juce::SettableTooltipClient
{
public:
    struct Axe
    {
        juce::RangedAudioParameter* p = nullptr;
        std::function<float (float)> versUnite, depuisUnite;
        juce::String nom;
    };
    static Axe lineaire (juce::RangedAudioParameter*, const juce::String& nom, bool inverse = false);
    static Axe log (juce::RangedAudioParameter*, float lo, float hi, const juce::String& nom);
    static Axe crans (juce::RangedAudioParameter*, const juce::String& nom);

    struct Poignee
    {
        Axe x, y, molette;
        juce::String etiquette;
        float yFixe = 0.5f;
    };

    Ecran (juce::AudioProcessorValueTreeState& s, juce::Colour accent);
    int ajouter (Poignee p);
    void prendrePartout (bool v) { partout = v; }
    virtual void rafraichir() { repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    juce::Colour accent;

protected:
    float vitesseMolette = 1.0f; // EQ : 4 (le Q change vite a la molette)
    virtual juce::Rectangle<float> zoneTrace() const { return getLocalBounds().toFloat().reduced (8.0f); }
    virtual void dessiner (juce::Graphics&, juce::Rectangle<float>) = 0;
    virtual void dessinerPoignees (juce::Graphics&, juce::Rectangle<float>);
    virtual juce::Point<float> position (int i, juce::Rectangle<float>) const;
    float unite (const Axe&) const;
    void fixer (const Axe&, float u);
    float brut (const char* id) const;
    bool actif (int i) const { return i == tire || i == survol; }

    juce::AudioProcessorValueTreeState& etat;
    std::vector<Poignee> poignees;

private:
    int sous (juce::Point<float>) const;
    bool partout = false, modeMolette = false, finPrecedent = false;
    int tire = -1, survol = -1;
    juce::Point<float> depart;
    float departU[3] {};
};

/** Compresseur : courbe entree -> sortie, poignee du coude (seuil), poignee au bout (ratio), niveau qui glisse
    sur la courbe, barre de reduction de gain. */
class EcranComp final : public Ecran
{
public:
    EcranComp (juce::AudioProcessorValueTreeState&, Mesures&);
    void rafraichir() override;
protected:
    juce::Rectangle<float> zoneTrace() const override { return getLocalBounds().toFloat().reduced (8.0f).withTrimmedRight (14.0f); }
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    void dessinerPoignees (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int, juce::Rectangle<float>) const override;
private:
    float sortieA (float entreeDb) const;
    float sortieA (float entreeDb, float ratio) const;
    Mesures& mesures;
    float gr = 0.0f, niveau = -100.0f;
};

/** EQ : spectre (apres l'EQ) en fond, courbe, poignees coupe-bas, cloche 1, cloche 2, coupe-haut. */
class EcranEq final : public Ecran
{
public:
    /** Les reglages pilotes : l'EQ de la chaine, ou celui de la queue de reverb. */
    struct Ids
    {
        const char *on, *lc, *plc, *b1f, *b1g, *b1q, *b2f, *b2g, *b2q, *hc, *phc;
    };
    static const Ids idsChaine, idsReverb;
    EcranEq (juce::AudioProcessorValueTreeState&, Mesures&, std::function<double()> frequence, const Ids& = idsChaine,
             bool avecSpectre = true);
    void rafraichir() override
    {
        if (avecSpectre)
            spectre.update();
        repaint();
    }
    /** Vrai si la courbe n'est pas a plat (un filtre ou une cloche agit). */
    static bool agit (juce::AudioProcessorValueTreeState&, const Ids&);
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
private:
    ccb::RackSpectrum spectre;
    Ids id;
    bool avecSpectre;
};

/** OTT : remontee (cyan) et reduction (rose) de chaque bande, comme le multibande de CCB Rack. */
class EcranOtt final : public Ecran
{
public:
    EcranOtt (juce::AudioProcessorValueTreeState&, Mesures&);
    void rafraichir() override;
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
private:
    Mesures& mesures;
    float bandes[3] {};
};

/** Saturation : courbe de transfert ; la poignee monte le drive. */
class EcranSat final : public Ecran
{
public:
    EcranSat (juce::AudioProcessorValueTreeState&, Mesures&);
    void rafraichir() override;
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int, juce::Rectangle<float>) const override;
private:
    Mesures& mesures;
    float entree = -100.0f, sortie = -100.0f;
};

/** Effet Haas : deux impulsions (gauche en haut, droite en bas), l'une decalee du retard. */
class EcranHaas final : public Ecran
{
public:
    explicit EcranHaas (juce::AudioProcessorValueTreeState&);
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int, juce::Rectangle<float>) const override;
};

/** Tilt (comme la sortie de CCB Rack) : un trait qui pivote autour de 800 Hz, sombre a gauche, brillant a droite.
    Glisser vers le haut = plus brillant ; Maj = fin ; double-clic = 0. */
class EcranTilt final : public Ecran
{
public:
    explicit EcranTilt (juce::AudioProcessorValueTreeState&);
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int i, juce::Rectangle<float>) const override;
};

/** Reverb : la queue (duree en largeur, taille en hauteur), predelai avant la montee. */
class EcranReverb final : public Ecran
{
public:
    explicit EcranReverb (juce::AudioProcessorValueTreeState&);
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
};

/** Transient shaper : la forme d'un coup (attaque en hauteur, maintien en longueur). */
class EcranTransient final : public Ecran
{
public:
    explicit EcranTransient (juce::AudioProcessorValueTreeState&);
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
};

/** Clipper : l'historique du niveau face au seuil (ce qui depasse est rogne, en rouge), la courbe soft / hard,
    et l'interrupteur SOFT | HARD dans l'ecran. Descendre la ligne de seuil = plus de drive. */
class EcranClip final : public Ecran
{
public:
    EcranClip (juce::AudioProcessorValueTreeState&, Mesures&);
    void rafraichir() override;
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int, juce::Rectangle<float>) const override;
private:
    juce::Rectangle<float> zoneHisto (juce::Rectangle<float> p) const { return p.withTrimmedLeft (p.getWidth() * 0.34f); }
    Mesures& mesures;
    std::array<float, 64> histo {};
    size_t tete = 0;
};

/** Limiteur : vu-metre vertical comme un fader ; on descend le seuil pour attraper ce qui depasse (en rouge),
    la reduction de gain a cote. */
class EcranLimiteur final : public Ecran
{
public:
    EcranLimiteur (juce::AudioProcessorValueTreeState&, Mesures&);
    void rafraichir() override;
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int, juce::Rectangle<float>) const override;
private:
    Mesures& mesures;
    float niveau = -100.0f, crete = -100.0f, gr = 0.0f;
    int maintien = 0;
};

/** Fader de sortie vertical, le niveau de sortie bouge a l'interieur. */
class FaderSortie final : public Ecran
{
public:
    FaderSortie (juce::AudioProcessorValueTreeState&, Mesures&);
    void rafraichir() override;
protected:
    void dessiner (juce::Graphics&, juce::Rectangle<float>) override;
    void dessinerPoignees (juce::Graphics&, juce::Rectangle<float>) override;
    juce::Point<float> position (int, juce::Rectangle<float>) const override;
private:
    Mesures& mesures;
    float niveau = -100.0f, crete = -100.0f;
    int maintien = 0;
};
} // namespace snare::vue
