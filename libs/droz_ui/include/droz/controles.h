// Controles communs de la serie du live (24/12, Zomban : « homogeneise ») : ecrits une fois ici, repris par Cosmogony, le
// Drum Sequencer, Orbiter, Biocycles, Oreille et les suivants. Regle ecrite : docs/HABILLAGE.md, section « La serie du live ».
//  - Curseur : le point lumineux, dans la couleur du reglage, avec son petit dessin a gauche si on en donne un.
//  - Reglage, dessinerReglage : les petits dessins animes des reglages (energie, vie, densite, swing...).
//  - PadXY : deux reglages a la main, nom et valeur ecrits sur chaque axe.
//  - PointInfo : le « i » d'un panneau.
//  - GrilleMemoires : les 16 cases d'une Galaxy, cases du Drum Sequencer ou version reduite, memes clics partout.
//  - lireTouche : les memes raccourcis clavier partout.
// Couleurs de droz::ui::colours, ou donnees par le plugin quand elles ont un sens (role, piste, groupe).
#pragma once

#include <droz/ui.h>

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace droz::ui
{
//======================================================================================================================
// Petits dessins des reglages

enum class Reglage { aucun, energie, vie, densite, complexite, symetrie, swing, humain, cycle, registre, clave, surprise, intensite, tempo, volume };

/** Dessin d'un reglage dans r. valeur : 0..1 (le dessin la suit). temps : secondes, 0 = au repos. */
inline void dessinerReglage (juce::Graphics& g, juce::Rectangle<float> r, Reglage quoi, juce::Colour c, float valeur = 0.5f, double temps = 0.0)
{
    if (quoi == Reglage::aucun || r.isEmpty())
        return;
    constexpr float pi = juce::MathConstants<float>::pi;
    const float t = (float) std::fmod (temps, 3600.0); // jamais d'angle immense (piege de Biocycles 0.14.5)
    const float v = juce::jlimit (0.0f, 1.0f, std::isfinite (valeur) ? valeur : 0.5f);
    const float x0 = r.getX(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY();
    const float e = juce::jmax (1.2f, h * 0.09f);
    const juce::PathStrokeType trait (e, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    g.setColour (c);
    const auto courbe = [&] (auto&& f) {
        for (int k = 0; k <= 32; ++k)
        {
            const float u = (float) k / 32.0f;
            const juce::Point<float> q (x0 + w * u, f (u));
            k == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
        g.strokePath (p, trait);
    };
    const auto rond = [&g] (float x, float y, float d) { g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ x, y })); };
    switch (quoi)
    {
        case Reglage::energie: // un eclair
        {
            const float k = juce::jmin (w, h) / 24.0f * (1.0f + 0.06f * std::sin (t * (2.0f + 6.0f * v)));
            p.startNewSubPath (14.0f, 2.0f);
            p.lineTo (5.0f, 13.5f);
            p.lineTo (11.0f, 13.5f);
            p.lineTo (10.0f, 22.0f);
            p.lineTo (19.0f, 10.0f);
            p.lineTo (13.0f, 10.0f);
            p.closeSubPath();
            g.fillPath (p, juce::AffineTransform::translation (-12.0f, -12.0f).scaled (k).translated (cx, cy));
            break;
        }
        case Reglage::vie: // un battement dont l'ampleur suit la valeur
            courbe ([&] (float u) { return cy - juce::jmax (0.08f, v) * h * 0.42f * std::sin (u * 3.0f * pi + t * 3.0f); });
            break;
        case Reglage::densite: // de plus en plus de barres
        {
            const int n = 2 + juce::roundToInt (v * 5.0f);
            for (int k = 0; k < n; ++k)
                g.fillRoundedRectangle (x0 + ((float) k + 0.5f) * w / (float) n - e * 0.5f, cy - h * 0.38f, e, h * 0.76f, e * 0.5f);
            break;
        }
        case Reglage::complexite: // une onde simple, puis de plus en plus d'harmoniques
            courbe ([&] (float u) { return cy - h * (0.28f * std::sin (u * 2.0f * pi + t) + 0.16f * v * std::sin (u * 10.0f * pi - t * 1.7f)); });
            break;
        case Reglage::symetrie: // deux moities ; la seconde s'ecarte quand la valeur baisse
            for (int k = 0; k < 2; ++k)
            {
                const float hh = h * (k == 0 ? 0.7f : 0.7f - 0.45f * (1.0f - v)), ww = w * 0.32f;
                g.drawRoundedRectangle (cx + (k == 0 ? -ww - e : e), cy - hh * 0.5f, ww, hh, 1.5f, e * 0.8f);
            }
            break;
        case Reglage::swing: // un pendule
        {
            const float a = (0.25f + 0.45f * v) * (t > 0.0f ? std::sin (t * 3.0f) : 1.0f), l = h * 0.72f;
            const juce::Point<float> haut (cx, r.getY() + h * 0.08f), bas (cx + l * std::sin (a), haut.y + l * std::cos (a));
            g.drawLine ({ haut, bas }, e * 0.8f);
            rond (bas.x, bas.y, h * 0.3f);
            break;
        }
        case Reglage::humain: // des coups un peu a cote de la ligne
            for (int k = 0; k < 4; ++k)
            {
                const float x = x0 + ((float) k + 0.5f) * w * 0.25f, d = v * h * 0.24f * std::sin ((float) k * 2.4f + 0.8f + std::floor (t * 2.0f) * 1.3f);
                rond (x, cy + d, h * 0.2f);
            }
            break;
        case Reglage::cycle: // une boucle et son point
        {
            const float R = juce::jmin (w, h) * 0.38f, a = std::fmod (t * 0.6f, 1.0f) * 2.0f * pi;
            p.addCentredArc (cx, cy, R, R, 0.0f, a, a + 1.6f * pi, true);
            g.strokePath (p, trait);
            rond (cx + R * std::sin (a + 1.6f * pi), cy - R * std::cos (a + 1.6f * pi), h * 0.26f);
            break;
        }
        case Reglage::registre: // trois lignes, la note monte
        {
            for (int k = 0; k < 3; ++k)
                g.fillRect (x0, r.getY() + h * (0.18f + 0.32f * (float) k) - 0.5f, w, 1.0f);
            rond (cx, r.getBottom() - h * (0.18f + 0.64f * v), h * 0.3f);
            break;
        }
        case Reglage::clave: // 3-3-2 sur une ligne
        {
            const int pas[] = { 0, 3, 6 };
            for (int k = 0; k < 8; ++k)
                rond (x0 + ((float) k + 0.5f) * w / 8.0f, cy, h * 0.1f);
            for (int k : pas)
                g.fillRoundedRectangle (x0 + ((float) k + 0.5f) * w / 8.0f - e * 0.7f, cy - h * 0.36f, e * 1.4f, h * 0.72f, e * 0.5f);
            break;
        }
        case Reglage::surprise: // une etoile
        {
            const float R = juce::jmin (w, h) * (0.34f + 0.12f * v), a0 = t * 0.4f;
            for (int k = 0; k < 8; ++k)
            {
                const float a = a0 + (float) k * pi / 4.0f, l = k % 2 == 0 ? R : R * 0.35f;
                const juce::Point<float> q (cx + l * std::sin (a), cy - l * std::cos (a));
                k == 0 ? p.startNewSubPath (q) : p.lineTo (q);
            }
            p.closeSubPath();
            g.fillPath (p);
            break;
        }
        case Reglage::intensite: // un escalier de barres, allumees jusqu'a la valeur
            for (int k = 0; k < 4; ++k)
            {
                const float hh = h * (0.28f + 0.2f * (float) k);
                g.setColour (c.withMultipliedAlpha ((float) k < v * 4.0f + 0.01f ? 1.0f : 0.3f));
                g.fillRoundedRectangle (x0 + (float) k * w * 0.26f, r.getBottom() - h * 0.06f - hh, w * 0.18f, hh, 1.0f);
            }
            break;
        case Reglage::tempo: // un metronome
        {
            const float a = 0.5f * (t > 0.0f ? std::sin (t * (2.0f + 5.0f * v)) : 0.7f);
            p.startNewSubPath (cx - h * 0.34f, r.getBottom() - h * 0.08f);
            p.lineTo (cx - h * 0.14f, r.getY() + h * 0.1f);
            p.lineTo (cx + h * 0.14f, r.getY() + h * 0.1f);
            p.lineTo (cx + h * 0.34f, r.getBottom() - h * 0.08f);
            p.closeSubPath();
            g.strokePath (p, trait);
            g.drawLine (cx, r.getBottom() - h * 0.12f, cx + h * 0.62f * std::sin (a), r.getBottom() - h * 0.12f - h * 0.62f * std::cos (a), e * 0.8f);
            break;
        }
        case Reglage::volume: // des vagues autour d'un haut-parleur
            p.addTriangle (cx - w * 0.02f, cy - h * 0.34f, cx - w * 0.02f, cy + h * 0.34f, cx - w * 0.34f, cy);
            g.fillPath (p);
            p.clear();
            for (int k = 0; k < 1 + juce::roundToInt (v * 2.0f); ++k)
            {
                const float R = h * (0.2f + 0.16f * (float) k);
                p.addCentredArc (cx, cy, R, R, 0.0f, pi * 0.25f, pi * 0.75f, true);
            }
            g.strokePath (p, juce::PathStrokeType (e * 0.8f));
            break;
        case Reglage::aucun: break;
    }
}

//======================================================================================================================
/** Curseur horizontal : le point lumineux, sans case de valeur. Avec un dessin : pose a gauche, dans la meme couleur.
    Double-clic : valeur par defaut (donnee par le SliderAttachment). Demande le droz::ui::LookAndFeel dans l'editeur. */
class Curseur : public juce::Slider
{
public:
    explicit Curseur (juce::Colour c = colours::accent, Reglage d = Reglage::aucun)
        : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox), couleur (c)
    {
        setRepaintsOnMouseActivity (true);
        setDessin (d);
    }

    juce::Colour couleur;
    double temps = 0.0; // secondes : le plugin l'avance s'il veut animer le dessin

    void setDessin (Reglage d)
    {
        dessin = d;
        getProperties().set ("drozGauche", d == Reglage::aucun ? 0 : largeurDessin);
        resized(); // la course change de place
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float p = (float) valueToProportionOfLength (getValue());
        if (dessin != Reglage::aucun)
        {
            const auto place = r.removeFromLeft ((float) largeurDessin);
            dessinerReglage (g, place.withSizeKeepingCentre (18.0f, juce::jmin (16.0f, place.getHeight() - 2.0f)), dessin,
                             couleur.withMultipliedAlpha (isEnabled() ? 1.0f : 0.35f), p, temps);
        }
        dessinerCurseur (g, r, p, couleur, isEnabled(), isMouseOverOrDragging());
    }

private:
    static constexpr int largeurDessin = 26;
    Reglage dessin = Reglage::aucun;
};

//======================================================================================================================
/** Le « i » d'un panneau : son texte (setTooltip) au survol, et dans une bulle au clic. Taille : 16 x 16. */
class PointInfo final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PointInfo() { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (isMouseOver() ? colours::text : colours::dim);
        g.drawEllipse (r, 1.2f);
        g.setFont (caps (9.0f));
        g.drawText ("i", r, juce::Justification::centred, false);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        // l'editeur, pas l'enveloppe de l'hote : la bulle prend ainsi l'habillage Droz
        juce::Component* haut = findParentComponentOfClass<juce::AudioProcessorEditor>();
        if (haut == nullptr)
            haut = getTopLevelComponent();
        if (haut == nullptr || getTooltip().isEmpty())
            return;
        const auto f = body (13.0f);
        auto texte = std::make_unique<juce::Label> (juce::String(), getTooltip());
        texte->setFont (f);
        texte->setColour (juce::Label::textColourId, colours::text);
        texte->setJustificationType (juce::Justification::topLeft);
        juce::AttributedString as;
        as.append (getTooltip(), f);
        juce::TextLayout tl;
        tl.createLayout (as, 320.0f);
        texte->setSize (340, (int) tl.getHeight() + 16);
        juce::CallOutBox::launchAsynchronously (std::move (texte), haut->getLocalArea (this, getLocalBounds()), haut);
    }
};

//======================================================================================================================
/** Pad XY : deux reglages a la main. Le nom et la valeur sont ecrits sur chaque axe, le point est celui des curseurs.
    Double-clic : les deux valeurs par defaut. Le plugin appelle suivre() a chaque tic de l'interface. */
class PadXY : public juce::Component, public juce::SettableTooltipClient
{
public:
    PadXY() { setRepaintsOnMouseActivity (true); }
    ~PadXY() override { finir(); }

    /** Choisit la paire de reglages (peut changer en route). Un reglage nul : l'axe ne bouge pas. */
    void setAxes (juce::RangedAudioParameter* x, const juce::String& nomX, juce::RangedAudioParameter* y, const juce::String& nomY, bool inverserY = false)
    {
        finir();
        px = x; py = y == x ? nullptr : y; nx = nomX; ny = nomY; inverse = inverserY;
        vuX = vuY = -1.0f;
        suivre();
    }

    juce::Colour couleur { colours::accent };
    /** Ce que le plugin ajoute sous le point (chemin de l'arc, valeur entendue...). Zone du pad donnee. */
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> dessinerDessous;

    /** Redessine si un reglage a bouge ailleurs (automation, potard, memoire). */
    void suivre()
    {
        const float x = lire (px, false), y = lire (py, inverse);
        if (x != vuX || y != vuY)
        {
            vuX = x;
            vuY = y;
            repaint();
        }
    }

    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1.0f); }
    /** Place du point pour deux valeurs 0..1 (deja inversees si besoin). */
    juce::Point<float> placeDe (float x, float y) const
    {
        const auto r = zone().reduced (marge);
        return { r.getX() + x * r.getWidth(), r.getBottom() - y * r.getHeight() };
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = zone();
        g.setColour (colours::background);
        g.fillRoundedRectangle (r, metrics::corner);
        g.setColour (colours::line.withAlpha (0.45f));
        for (int k = 1; k < 4; ++k)
        {
            g.fillRect (r.getX() + r.getWidth() * 0.25f * (float) k, r.getY(), 1.0f, r.getHeight());
            g.fillRect (r.getX(), r.getY() + r.getHeight() * 0.25f * (float) k, r.getWidth(), 1.0f);
        }
        if (dessinerDessous)
            dessinerDessous (g, r);
        g.setColour (isMouseOverOrDragging() ? colours::text.withAlpha (0.5f) : colours::line);
        g.drawRoundedRectangle (r, metrics::corner, 1.0f);

        const auto texte = r.reduced (7.0f, 4.0f);
        axe (g, texte, juce::String::fromUTF8 ("↑ ") + ny, py, inverse, juce::Justification::topLeft);
        axe (g, texte, nx + juce::String::fromUTF8 (" →"), px, false, juce::Justification::bottomRight);
        dessinerPoint (g, placeDe (lire (px, false), lire (py, inverse)), couleur, isEnabled() ? 1.0f : 0.35f, tire || isMouseOver(), 14.0f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! e.mods.isLeftButtonDown() || e.mods.isPopupMenu() || ! isEnabled())
            return;
        commencer();
        regler (e.position);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (tire) regler (e.position); }
    void mouseUp (const juce::MouseEvent&) override { finir(); repaint(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! isEnabled() || ! e.mods.isLeftButtonDown() || e.mods.isPopupMenu())
            return;
        commencer();
        for (auto* p : { px, py })
            if (p != nullptr)
                p->setValueNotifyingHost (p->getDefaultValue());
        finir();
        suivre();
    }

private:
    static constexpr float marge = 9.0f;
    static float lire (const juce::RangedAudioParameter* p, bool inv) { return p == nullptr ? 0.5f : inv ? 1.0f - p->getValue() : p->getValue(); }

    void axe (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& nom, const juce::RangedAudioParameter* p, bool inv, juce::Justification j) const
    {
        if (p == nullptr)
            return;
        juce::AttributedString as;
        as.append (nom + "  ", caps (9.0f), colours::dim);
        // axe inverse : la valeur affichee est celle du nom ecrit (« Asymetrie »), pas celle du parametre
        as.append (p->getText (lire (p, inv), 128) + (p->getLabel().isEmpty() ? juce::String() : " " + p->getLabel()), body (12.0f), colours::text);
        as.setWordWrap (juce::AttributedString::none);
        as.setJustification (j);
        as.draw (g, r);
    }

    void commencer()
    {
        if (std::exchange (tire, true))
            return;
        for (auto* p : { px, py })
            if (p != nullptr)
                p->beginChangeGesture();
    }
    void finir()
    {
        if (! std::exchange (tire, false))
            return;
        for (auto* p : { px, py })
            if (p != nullptr)
                p->endChangeGesture();
    }
    void regler (juce::Point<float> q)
    {
        const auto r = zone().reduced (marge);
        if (r.isEmpty())
            return;
        const float x = juce::jlimit (0.0f, 1.0f, (q.x - r.getX()) / r.getWidth()), y = juce::jlimit (0.0f, 1.0f, (r.getBottom() - q.y) / r.getHeight());
        if (px != nullptr)
            px->setValueNotifyingHost (x);
        if (py != nullptr)
            py->setValueNotifyingHost (inverse ? 1.0f - y : y);
        suivre();
    }

    juce::RangedAudioParameter *px = nullptr, *py = nullptr;
    juce::String nx, ny;
    bool inverse = false, tire = false;
    float vuX = -1.0f, vuY = -1.0f;
};

//======================================================================================================================
/** Ce que montre une case de memoire. */
struct CaseMemoire
{
    bool pleine = false, active = false;
    bool attente = false; // rappelee, tombera a la prochaine quantification : elle clignote
    juce::String nom;
    juce::Colour couleur { colours::dim };
};

/** Une case : bande de couleur a gauche, numero, nom, cadre orange si active. Assez basse, elle passe en version reduite
    (numero et nom sur une ligne). `allume` : la phase du clignotement. */
inline void dessinerMemoire (juce::Graphics& g, juce::Rectangle<float> r, int numero, const CaseMemoire& m, bool allume, bool survol)
{
    const bool reduite = r.getHeight() < 34.0f;
    g.setColour (m.pleine ? colours::panel.brighter (survol ? 0.12f : 0.05f) : survol ? colours::panel : colours::panel.darker (0.25f));
    g.fillRoundedRectangle (r, metrics::corner);
    if (m.pleine)
    {
        juce::Graphics::ScopedSaveState garde (g);
        juce::Path forme;
        forme.addRoundedRectangle (r, metrics::corner);
        g.reduceClipRegion (forme);
        g.setColour (m.couleur);
        g.fillRect (r.withWidth (4.0f));
    }
    if (m.active || m.attente)
    {
        g.setColour (m.active || allume ? colours::accent : colours::dim);
        g.drawRoundedRectangle (r.reduced (1.0f), metrics::corner, 2.0f);
    }
    else
    {
        g.setColour (colours::line.withAlpha (m.pleine ? 1.0f : 0.6f));
        g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
    }
    auto t = r.withTrimmedLeft (10.0f).withTrimmedRight (6.0f);
    const auto num = juce::String (numero);
    g.setFont (caps (reduite ? 9.0f : 10.5f));
    g.setColour (m.active ? colours::accent : m.pleine ? colours::text : colours::dim);
    if (reduite && r.getWidth() < 60.0f) // tres etroite : le numero seul (le nom est dans l'info-bulle ou le menu)
    {
        g.drawText (num, r.withTrimmedLeft (3.0f), juce::Justification::centred, false);
        return;
    }
    if (reduite)
        g.drawText (num, t.removeFromLeft (17.0f), juce::Justification::centredLeft, false);
    else
        g.drawText (num, t.removeFromTop (juce::jmin (22.0f, r.getHeight() * 0.5f)), juce::Justification::centredLeft, false);
    g.setFont (body (11.0f));
    g.setColour (m.pleine ? colours::text : colours::dim);
    g.drawText (m.pleine ? m.nom : juce::String ("vide"), reduite ? t : t.withTrimmedBottom (4.0f),
                reduite ? juce::Justification::centredLeft : juce::Justification::bottomLeft, true);
}

/** Les 16 cases d'une Galaxy (4 x 4, 8 x 2 ou 16 x 1 selon la place). Memes clics partout :
    case vide = ranger ce qui joue ; case pleine = la rappeler ; Maj + clic = ecraser ; Alt + clic = vider ; double-clic =
    renommer ; clic droit = menu. Le plugin donne les cases et les actions ; une action absente n'est pas proposee. */
class GrilleMemoires final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    GrilleMemoires()
    {
        setTooltip (juce::String::fromUTF8 ("Case vide : range ce qui joue. Case pleine : la rappelle. Maj + clic : écrase. Alt + clic : vide. "
                                            "Double-clic : renomme. Clic droit : menu."));
    }
    ~GrilleMemoires() override { delete fenetreNom.getComponent(); } // sinon la fenetre modale survivrait a l'editeur

    std::function<CaseMemoire (int)> lire;
    std::function<void (int)> ranger, rappeler, vider;
    std::function<void (int, const juce::String&)> renommer;
    std::function<void (int, int)> colorer;
    std::vector<std::pair<juce::String, juce::Colour>> couleurs; // noms et couleurs du menu Couleur
    std::function<void (int, juce::PopupMenu&)> completerMenu;   // actions propres au plugin, en bas du menu

    /** A appeler a chaque tic de l'interface : relit les cases et ne redessine que si elles ont change. */
    void suivre()
    {
        bool change = false, attente = false;
        for (int i = 0; i < 16; ++i)
        {
            const auto m = lire ? lire (i) : CaseMemoire {};
            auto& v = vues[(size_t) i];
            change = change || m.pleine != v.pleine || m.active != v.active || m.attente != v.attente || m.nom != v.nom || m.couleur != v.couleur;
            attente = attente || m.attente;
            v = m;
        }
        if (attente != isTimerRunning())
            attente ? startTimer (250) : stopTimer();
        if (change)
            repaint();
    }

    juce::Rectangle<float> place (int i) const
    {
        const float e = getHeight() < 90 ? 4.0f : 6.0f, W = (float) getWidth(), H = (float) getHeight();
        const int nc = H < 44.0f ? 16 : W > 3.0f * H ? 8 : 4, nl = 16 / nc;
        const float w = (W - (float) (nc - 1) * e) / (float) nc, h = (H - (float) (nl - 1) * e) / (float) nl;
        return { (float) (i % nc) * (w + e), (float) (i / nc) * (h + e), w, h };
    }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 16; ++i)
            dessinerMemoire (g, place (i), i + 1, vues[(size_t) i], allume, i == survolee);
    }

    void mouseMove (const juce::MouseEvent& e) override { survoler (caseA (e.position)); }
    void mouseExit (const juce::MouseEvent&) override { survoler (-1); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = caseA (e.position);
        appuyee = e.mods.isLeftButtonDown() && ! e.mods.isPopupMenu() ? i : -1;
        if (i >= 0 && e.mods.isPopupMenu())
            menu (i);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const int i = caseA (e.position), a = std::exchange (appuyee, -1);
        // le second appui d'un double-clic ne rejoue pas l'action : il renomme
        if (i < 0 || i != a || e.getNumberOfClicks() > 1)
            return;
        const auto m = lire ? lire (i) : CaseMemoire {};
        if (e.mods.isAltDown())
            faire (m.pleine ? vider : nullptr, i);
        else
            faire (m.pleine && ! e.mods.isShiftDown() ? rappeler : ranger, i);
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int i = caseA (e.position);
        if (i >= 0 && e.mods.isLeftButtonDown() && ! e.mods.isAnyModifierKeyDown() && lire && lire (i).pleine)
            demanderNom (i);
    }

private:
    void timerCallback() override { allume = ! allume; repaint(); }
    void survoler (int i) { if (std::exchange (survolee, i) != i) repaint(); }
    void faire (const std::function<void (int)>& f, int i) { if (f) { f (i); suivre(); } }

    int caseA (juce::Point<float> p) const
    {
        for (int i = 0; i < 16; ++i)
            if (place (i).contains (p))
                return i;
        return -1;
    }

    void menu (int i)
    {
        const bool pleine = lire && lire (i).pleine;
        juce::Component::SafePointer<GrilleMemoires> moi (this);
        const auto action = [moi, i] (std::function<void (int)> GrilleMemoires::* f) {
            return [moi, i, f] { if (moi != nullptr) moi->faire ((*moi).*f, i); };
        };
        juce::PopupMenu m;
        m.addSectionHeader (juce::String::fromUTF8 ("Mémoire ") + juce::String (i + 1));
        if (ranger)
            m.addItem (juce::String::fromUTF8 (pleine ? "Écraser avec ce qui joue" : "Ranger ce qui joue"), action (&GrilleMemoires::ranger));
        if (rappeler)
            m.addItem ("Rappeler", pleine, false, action (&GrilleMemoires::rappeler));
        if (renommer)
            m.addItem (juce::String::fromUTF8 ("Renommer…"), pleine, false, [moi, i] { if (moi != nullptr) moi->demanderNom (i); });
        if (colorer && ! couleurs.empty())
        {
            juce::PopupMenu sous;
            for (int k = 0; k < (int) couleurs.size(); ++k)
            {
                juce::PopupMenu::Item it (couleurs[(size_t) k].first);
                it.colour = couleurs[(size_t) k].second;
                it.isTicked = pleine && lire (i).couleur == it.colour;
                it.action = [moi, i, k] {
                    if (moi != nullptr && moi->colorer)
                    {
                        moi->colorer (i, k);
                        moi->suivre();
                    }
                };
                sous.addItem (it);
            }
            m.addSubMenu ("Couleur", sous, pleine);
        }
        if (vider)
            m.addItem ("Vider", pleine, false, action (&GrilleMemoires::vider));
        if (completerMenu)
            completerMenu (i, m);
        m.setLookAndFeel (&getLookAndFeel());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
    }

    void demanderNom (int i)
    {
        if (! renommer || fenetreNom != nullptr)
            return;
        auto* f = new juce::AlertWindow (juce::String::fromUTF8 ("Renommer la mémoire"), {}, juce::MessageBoxIconType::NoIcon, this);
        f->setLookAndFeel (&getLookAndFeel());
        f->addTextEditor ("nom", lire (i).nom);
        f->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
        f->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<GrilleMemoires> moi (this);
        juce::Component::SafePointer<juce::AlertWindow> fen (f);
        fenetreNom = f;
        f->enterModalState (true, juce::ModalCallbackFunction::create ([moi, fen, i] (int r) {
                                if (moi != nullptr && fen != nullptr && r == 1 && moi->renommer)
                                {
                                    moi->renommer (i, fen->getTextEditorContents ("nom").trim());
                                    moi->suivre();
                                }
                            }),
                            true);
    }

    juce::Component::SafePointer<juce::AlertWindow> fenetreNom;
    std::array<CaseMemoire, 16> vues;
    bool allume = true;
    int survolee = -1, appuyee = -1;
};

//======================================================================================================================
/** Les raccourcis communs. A appeler dans keyPressed ; `aucun` : la touche repart a l'hote (Espace reste a l'hote). */
enum class Raccourci { aucun, outil, drop, annulerDrop, aide, annuler, retablir, copier, coller, effacer };

/** numero : pour `outil`, 0 = selection, 1 = crayon, 2 = gomme, puis les outils du plugin dans l'ordre de sa barre. */
inline Raccourci lireTouche (const juce::KeyPress& k, int& numero)
{
    numero = 0;
    const auto m = k.getModifiers();
    // les touches speciales (F7...) ont un code au-dela de 16 bits, que Windows couperait en une lettre
    const int code = k.getKeyCode();
    const auto c = code > 0 && code < 256 ? juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code) : (juce::juce_wchar) 0;
    if (m.isCommandDown())
    {
        if (c == 'z')
            return m.isShiftDown() ? Raccourci::retablir : Raccourci::annuler;
        return c == 'y' ? Raccourci::retablir : c == 'c' ? Raccourci::copier : c == 'v' ? Raccourci::coller : Raccourci::aucun;
    }
    if (m.isAltDown())
        return Raccourci::aucun;
    if (k.getTextCharacter() == '?')
        return Raccourci::aide;
    if (k.isKeyCode (juce::KeyPress::escapeKey))
        return Raccourci::annulerDrop;
    if (k.isKeyCode (juce::KeyPress::deleteKey) || k.isKeyCode (juce::KeyPress::backspaceKey))
        return Raccourci::effacer;
    const auto outil = [&numero] (int n) { numero = n; return Raccourci::outil; };
    const auto t = k.getTextCharacter();
    for (int n = 0; n < 9; ++n)
        if (c == (juce::juce_wchar) ('1' + n) || t == (juce::juce_wchar) ('1' + n))
            return outil (n);
    // clavier francais : la rangee des chiffres sans Maj. L'apostrophe et le tiret (4 et 6) manquent expres : ce sont de
    // vraies touches sur un clavier anglais ; le code de la touche les couvre la ou le systeme le donne.
    static constexpr juce::juce_wchar azerty[] = { '&', 0xe9, '"', 0, '(', 0, 0xe8, '_', 0xe7 };
    if (! m.isShiftDown())
        for (int n = 0; n < 9; ++n)
            if (azerty[n] != 0 && t == azerty[n])
                return outil (n);
    switch (c)
    {
        case 'v': return outil (0);
        case 'b': return outil (1);
        case 'e': return outil (2);
        case 'd': return Raccourci::drop;
        default: return Raccourci::aucun;
    }
}
} // namespace droz::ui
