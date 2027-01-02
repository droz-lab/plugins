// Pieces communes aux pages de la Drum Machine : contexte partage, petits potards, formes d'onde, defilement de sons.
#pragma once

#include "../PluginProcessor.h"

#include "../../../drum-sequencer/src/Reperes.h"

#include <droz/controles.h>
#include <droz/icones.h>
#include <droz/ui.h>

#include <functional>
#include <map>

namespace ddm::ui
{
namespace couleurs = droz::ui::colours;
inline juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

/** Couleur d'un groupe : un trait, un point, une onde. */
inline juce::Colour couleurGroupe (const Reglages& r, int g) { return droz::reperes::son (r.groupes[(size_t) juce::jlimit (0, droz::kit::maxGroupes - 1, g)].couleur); }

/** Une forme d'onde reduite : creux et cretes par colonne. */
struct Onde
{
    std::vector<float> bas, haut;
    bool vide() const noexcept { return bas.empty(); }
};

inline Onde reduire (const std::vector<float>& g, const std::vector<float>& d, int colonnes)
{
    Onde o;
    const size_t n = g.size();
    if (n == 0 || colonnes <= 0)
        return o;
    o.bas.resize ((size_t) colonnes);
    o.haut.resize ((size_t) colonnes);
    float plus = 1.0e-5f;
    for (int c = 0; c < colonnes; ++c)
    {
        float b = 0.0f, h = 0.0f;
        for (size_t i = n * (size_t) c / (size_t) colonnes; i < n * (size_t) (c + 1) / (size_t) colonnes; ++i)
        {
            const float x = 0.5f * (g[i] + d[i]);
            b = std::min (b, x);
            h = std::max (h, x);
        }
        o.bas[(size_t) c] = b;
        o.haut[(size_t) c] = h;
        plus = std::max ({ plus, -b, h });
    }
    for (int c = 0; c < colonnes; ++c)
    {
        o.bas[(size_t) c] /= plus;
        o.haut[(size_t) c] /= plus;
    }
    return o;
}

inline void dessinerOnde (juce::Graphics& g, juce::Rectangle<float> r, const Onde& o, juce::Colour c)
{
    if (o.vide())
        return;
    g.setColour (c);
    const float pas = r.getWidth() / (float) o.bas.size(), cy = r.getCentreY(), a = r.getHeight() * 0.5f;
    juce::RectangleList<float> traits;
    traits.ensureStorageAllocated ((int) o.bas.size());
    for (size_t i = 0; i < o.bas.size(); ++i)
    {
        const float y0 = cy - o.haut[i] * a, y1 = cy - o.bas[i] * a;
        traits.addWithoutMerging ({ r.getX() + (float) i * pas, y0 - 0.4f, pas, std::max (0.8f, y1 - y0 + 0.8f) });
    }
    g.fillRectList (traits);
}

/** Ce que les pages partagent. Tout vit sur le fil des messages. */
struct Contexte
{
    explicit Contexte (PluginProcessor& proc) : p (proc) {}
    PluginProcessor& p;
    Modele m;           // copie du kit, relue a chaque changement
    int piste = 0;      // piste choisie
    std::function<void (int)> allerSon;                  // ouvre la page Son sur une piste
    std::function<void (int)> choisirSonPour;            // ouvre la bibliotheque de sons pour une piste
    std::function<void (int)> choisirSonGroupe;          // la meme, pour toutes les sortes de sons d'un groupe
    std::function<void (int)> sonsProches;               // la meme, rangee du plus proche au plus lointain
    std::function<void (bool)> ouvrirCartes;             // la bibliotheque de patterns, ou celle des kits (vrai)
    std::function<void()> ouvrirSnareYoy;                // l'ecran de Droz Snare sur la piste choisie
    std::function<void()> selectionChange;
    std::function<void (const juce::String&)> dire;      // message dans le pied

    const Piste& laPiste() const { return m.r.pistes[(size_t) piste]; }
    void choisir (int i)
    {
        if (i == piste)
            return;
        piste = i;
        if (selectionChange)
            selectionChange();
    }

    /** Un son vient d'etre pose et entendu : il entre dans les derniers sons. */
    void noter (Passage q) { p.fil.noter (std::move (q)); }
    /** La cle de favori du son d'une piste, vide pour un son personnel. */
    juce::String cleDuSon (int i) const
    {
        const auto& e = m.extra[(size_t) i];
        return m.sampleSeul (i) ? "ech:" + e.sample : e.son.isNotEmpty() && e.sample.isEmpty() ? "son:" + e.son : juce::String();
    }
    /** Met ou retire des favoris, et le dit. */
    void aimer (const juce::String& cle, const juce::String& nom = {})
    {
        if (cle.isEmpty())
            return dire (fr ("Ce son est à toi seul : enregistre-le dans la bibliothèque pour le garder."));
        const bool oui = ! p.dossiers->favori (cle);
        p.dossiers->aimer (cle, oui);
        dire (fr (oui ? "Ajouté aux favoris" : "Retiré des favoris") + (nom.isEmpty() ? juce::String (".") : " : " + nom));
    }

    /** Le de sur une piste : tire, joue, et le dit. */
    void varier (int i)
    {
        if (p.varier ({ i }) == 0)
            return dire (! m.extra[(size_t) i].cadenas && m.extra[(size_t) i].yoy.isNotEmpty() ? fr ("Cette snare vient de Droz Snare : son dé est dans son écran.") : m.extra[(size_t) i].cadenas ? fr ("Cette piste est au cadenas : le dé n'y touche pas.") : fr ("Pas d'autre sample proche dans les dossiers visibles."));
        p.ecouter (i);
        dire (fr ("Varié : ") + p.modele().nom (i) + fr (". Ctrl + Z revient."));
    }

    /** L'ordre d'affichage : par groupe, puis par numero. */
    std::vector<int> ordre() const
    {
        std::vector<int> v;
        for (int g = 0; g < droz::kit::maxGroupes; ++g)
            for (int i = 0; i < nbPistes; ++i)
                if (m.r.pistes[(size_t) i].active != 0 && m.r.pistes[(size_t) i].groupe == g)
                    v.push_back (i);
        return v;
    }

    /** Un coup de la piste, tel qu'il sonne avec ses reglages du moment. */
    void rendreCoup (int i, std::vector<float>& g, std::vector<float>& d, float secondes, int couche = -1) const
    {
        const auto& q = m.r.pistes[(size_t) i];
        const auto* mere = m.mere (i);
        const auto mac = p.macros (i);
        const auto mm = mere != nullptr ? p.macros (q.varianteDe) : Macros {};
        const auto& audio = m.extra[(size_t) i].audio;
        usine::rendreCoup (q, mac, mere, mere != nullptr ? &mm : nullptr, 48000.0, g, d, secondes, couche, 0.8f, audio != nullptr ? audio->vue() : Son2 {});
    }

    /** Empreinte de tout ce qui change la forme d'onde d'une piste. */
    uint64_t empreinte (int i) const
    {
        uint64_t h = 1469598103934665603ull;
        auto ajoute = [&h] (uint64_t x) { h = (h ^ x) * 1099511628211ull; };
        auto macros = [&] (int j) { for (float v : p.macros (j)) ajoute ((uint64_t) juce::roundToInt (v * 10000.0f)); };
        ajoute (p.revision.load());
        ajoute ((uint64_t) i);
        macros (i);
        if (const auto* mere = m.mere (i); mere != nullptr)
            macros (m.r.pistes[(size_t) i].varianteDe);
        return h;
    }

    /** Onde d'un son d'usine, gardee (bibliotheque). */
    const Onde& ondeSon (const char* id)
    {
        auto& o = ondes[id];
        if (o.vide())
            if (const auto* s = usine::trouverSon (id))
            {
                Piste q, mere;
                const auto mac = usine::poserSon (q, *s, false);
                const auto mm = usine::poserSon (mere, *usine::trouverSon (s->machine == Machine::snareFantome ? "s-boombap" : "k-deep"), false);
                std::vector<float> g, d;
                usine::rendreCoup (q, mac, &mere, &mm, 48000.0, g, d, s->machine == Machine::hat || s->machine == Machine::lame || s->machine == Machine::fm ? 0.18f : 0.4f);
                o = reduire (g, d, 90);
            }
        return o;
    }
    bool ondeConnue (const char* id) const { return ondes.count (id) != 0; }

private:
    std::map<juce::String, Onde> ondes;
};

/** Les sons d'usine qui vont sur une piste : meme machine d'abord. */
inline std::vector<const usine::Son*> sonsPour (Machine m)
{
    std::vector<const usine::Son*> v;
    for (const auto& s : usine::sons())
        if (s.machine == m)
            v.push_back (&s);
    return v;
}

/** Passe au son d'usine suivant ou precedent de la meme machine, et le joue. */
inline void sonVoisin (Contexte& c, int piste, int sens)
{
    const auto& p = c.m.r.pistes[(size_t) piste];
    if (p.active == 0)
        return;
    if (c.m.sampleSeul (piste)) // un sample : le voisin dans le meme dossier
    {
        const auto l = c.p.dossiers->liste();
        if (const auto* ici = l->trouver (c.m.extra[(size_t) piste].sample))
        {
            std::vector<const Echantillon*> v;
            for (const auto& q : l->v)
                if (q.s->cle == ici->s->cle)
                    v.push_back (q.s.get());
            const int n = (int) v.size(), k = (int) (std::find (v.begin(), v.end(), ici->s.get()) - v.begin());
            const auto* s = v[(size_t) (((k + sens) % n + n) % n)];
            if (c.p.chargerEchantillon (piste, *s))
            {
                c.p.ecouter (piste);
                c.noter (Passage::de (s->shared_from_this()));
            }
            return;
        }
        if (c.m.extra[(size_t) piste].yoy.isNotEmpty())
            return c.dire (fr ("Cette snare vient de Droz Snare : ses presets sont dans son écran."));
        return c.dire (fr ("Ce sample n'est pas dans tes dossiers : passe par la bibliothèque pour en changer."));
    }
    const auto v = sonsPour (p.machine);
    if (v.empty())
        return;
    int k = sens > 0 ? -1 : (int) v.size();
    for (size_t i = 0; i < v.size(); ++i)
        if (c.m.extra[(size_t) piste].son == v[i]->id)
            k = (int) i;
    const int n = (int) v.size();
    const auto& s = *v[(size_t) (((k + sens) % n + n) % n)];
    c.p.chargerSon (piste, s);
    c.p.ecouter (piste);
    c.noter (Passage::de (s));
}

//==============================================================================
/** Petit potard des tuiles : l'arc Droz, le nom dessous, la valeur a la place du nom pendant le geste. */
class MiniPotard : public juce::Component, public juce::TooltipClient
{
public:
    MiniPotard()
    {
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.onDragStart = [this] { geste = true; repaint(); };
        slider.onDragEnd = [this] { geste = false; repaint(); };
        slider.onValueChange = [this] { if (geste) repaint(); };
        addAndMakeVisible (slider);
        setRepaintsOnMouseActivity (true);
    }
    std::function<void()> onNom; // clic sur le nom
    void mouseUp (const juce::MouseEvent& e) override { if (onNom && surNom (e.getPosition()) && ! e.mouseWasDraggedSinceMouseDown()) onNom(); }
    void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (onNom && surNom (e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    juce::String getTooltip() override { return onNom ? fr ("Clic : montrer un autre réglage à cette place.") : juce::String(); }
    void decrire (const juce::String& leNom, const juce::String& aide)
    {
        if (leNom == nom && slider.getTooltip() == aide)
            return;
        nom = leNom;
        slider.setTooltip (aide);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (geste || (onNom && isMouseOver() && surNom (getMouseXYRelative())) ? couleurs::text : couleurs::dim);
        g.setFont (droz::ui::body (taillePolice));
        g.drawText (geste ? slider.getTextFromValue (slider.getValue()) : nom, getLocalBounds().removeFromBottom (12), juce::Justification::centred, false);
    }
    void resized() override
    {
        const int t = getHeight() - 8;
        slider.setBounds (getLocalBounds().withHeight (t).withSizeKeepingCentre (std::min (t, getWidth() + 8), t).withY (-2));
    }
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    float taillePolice = 10.0f;

private:
    bool surNom (juce::Point<int> p) const { return p.y >= getHeight() - 13; }
    juce::String nom;
    bool geste = false;
};

/** Ligne "‹ nom ›" : fleches pour defiler, clic sur le nom pour choisir dans la bibliotheque. */
class Defileur : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<void (int)> onPas;
    std::function<void()> onNom;
    bool cadre = false;
    juce::Colour teinte = couleurs::text; // avec un cadre
    void setTexte (const juce::String& t) { if (t != texte) { texte = t; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds();
        if (cadre)
        {
            g.setColour (couleurs::panel);
            g.fillRoundedRectangle (r.toFloat().reduced (0.5f), droz::ui::metrics::corner);
            g.setColour (isMouseOver() ? couleurs::dim : couleurs::line);
            g.drawRoundedRectangle (r.toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.0f);
        }
        const auto souris = getMouseXYRelative();
        const int l = largeurFleche();
        auto fleche = [&] (juce::Rectangle<int> z, float sens) {
            g.setColour (isMouseOver() && z.contains (souris) ? couleurs::accent : couleurs::dim);
            const auto c = z.toFloat().getCentre();
            juce::Path p;
            p.startNewSubPath (c.x - 2.0f * sens, c.y - 4.0f);
            p.lineTo (c.x + 2.0f * sens, c.y);
            p.lineTo (c.x - 2.0f * sens, c.y + 4.0f);
            g.strokePath (p, juce::PathStrokeType (1.5f));
        };
        fleche (r.withWidth (l), -1.0f);
        fleche (r.withLeft (r.getRight() - l), 1.0f);
        g.setColour (cadre ? teinte : couleurs::dim);
        g.setFont (droz::ui::body (cadre ? 13.0f : 11.0f));
        g.drawText (texte, r.reduced (l, 0), juce::Justification::centred, true);
    }
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mouseWasClicked())
            return;
        if (e.x < largeurFleche()) { if (onPas) onPas (-1); }
        else if (e.x >= getWidth() - largeurFleche()) { if (onPas) onPas (1); }
        else if (onNom) onNom();
    }

private:
    int largeurFleche() const { return cadre ? 28 : 16; }
    juce::String texte;
};

/** Bouton M ou S : une lettre, orange quand c'est allume. */
class Lettre : public juce::Button
{
public:
    Lettre (const juce::String& l, const juce::String& aide) : juce::Button (l), lettre (l)
    {
        setClickingTogglesState (true);
        setTooltip (aide);
    }
    void paintButton (juce::Graphics& g, bool survol, bool) override
    {
        g.setColour (getToggleState() ? couleurs::accent : survol ? couleurs::text : couleurs::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (lettre, getLocalBounds(), juce::Justification::centred);
    }

private:
    juce::String lettre;
};

/** Cadenas sans cadre : ferme et orange, ou ouvert. */
class PetitCadenas : public juce::Button
{
public:
    explicit PetitCadenas (const juce::String& aide) : juce::Button ("Cadenas")
    {
        setClickingTogglesState (true);
        setTooltip (aide);
    }
    void paintButton (juce::Graphics& g, bool survol, bool) override
    {
        const auto z = getLocalBounds().toFloat();
        const float t = juce::jmin (13.0f, z.getWidth(), z.getHeight());
        droz::reperes::dessinerCadenas (g, z.withSizeKeepingCentre (t, t), getToggleState(), getToggleState() ? couleurs::accent : survol ? couleurs::text : couleurs::dim);
    }
};

/** Petit de sans cadre, pour les tuiles. */
class PetitDe : public juce::Button
{
public:
    PetitDe() : juce::Button (fr ("Varier")) {}
    void paintButton (juce::Graphics& g, bool survol, bool) override
    {
        droz::ui::dessinerDe (g, getLocalBounds().toFloat().withSizeKeepingCentre (13.0f, 13.0f), survol ? couleurs::accent : couleurs::dim);
    }
};

/** Une page : relit le kit quand il change, bat a 30 images par seconde quand elle est visible. */
class Page : public juce::Component
{
public:
    explicit Page (Contexte& contexte) : c (contexte) {}
    virtual void rafraichir() {} // le kit ou la selection a change
    virtual void tic() {}        // 30 fois par seconde, page visible

protected:
    Contexte& c;
};

/** Attache un parametre a un controle et garde le double-clic sur la valeur d'origine du son. */
using AttacheSlider = juce::AudioProcessorValueTreeState::SliderAttachment;
using AttacheBouton = juce::AudioProcessorValueTreeState::ButtonAttachment;

/** Menu d'une piste : groupe, note, sortie, coupee par, retirer. ou : l'endroit clique, a l'ecran (sinon la cible). */
void menuPiste (Contexte& c, int piste, juce::Component* cible, juce::Rectangle<int> ou = {});
} // namespace ddm::ui
