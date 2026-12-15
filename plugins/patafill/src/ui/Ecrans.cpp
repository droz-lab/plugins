#include "Ecrans.h"

#include "../moteur/Dynamique.h"

#include <dsp/EqProcessor.h>

namespace pf::ui
{
namespace c = pf::look::colours;

namespace
{
const juce::Colour noir { 0xff05070f };
constexpr float fLo = 20.0f, fHi = 20000.0f;
float uniteFreq (float u) { return fLo * std::pow (fHi / fLo, u); }

void grille (juce::Graphics& g, juce::Rectangle<float> p, int nx, int ny)
{
    g.setColour (c::line.withAlpha (0.35f));
    for (int i = 1; i < nx; ++i)
        g.fillRect (p.getX() + p.getWidth() * static_cast<float> (i) / static_cast<float> (nx), p.getY(), 1.0f, p.getHeight());
    for (int i = 1; i < ny; ++i)
        g.fillRect (p.getX(), p.getY() + p.getHeight() * static_cast<float> (i) / static_cast<float> (ny), p.getWidth(), 1.0f);
}

void remplirDessous (juce::Graphics& g, const juce::Path& courbe, juce::Rectangle<float> p, juce::Colour col)
{
    juce::Path f (courbe);
    f.lineTo (p.getRight(), p.getBottom());
    f.lineTo (p.getX(), p.getBottom());
    f.closeSubPath();
    g.setGradientFill (juce::ColourGradient (col.withAlpha (0.22f), 0.0f, p.getY(), col.withAlpha (0.0f), 0.0f, p.getBottom(), false));
    g.fillPath (f);
}

/** Lisse une mesure : monte tout de suite, descend doucement. */
float suivre (float affiche, float v, float descente = 0.25f) { return v > affiche ? v : affiche + (v - affiche) * descente; }
} // namespace

//==============================================================================
Ecran::Axe Ecran::lineaire (juce::RangedAudioParameter* p, const juce::String& nom, bool inverse)
{
    Axe a;
    a.p = p;
    a.nom = nom;
    if (p != nullptr)
    {
        const auto r = p->getNormalisableRange();
        const float lo = r.start, hi = r.end;
        a.versUnite = [lo, hi, inverse] (float v) { const float u = (v - lo) / std::max (1.0e-6f, hi - lo); return inverse ? 1.0f - u : u; };
        a.depuisUnite = [lo, hi, inverse] (float u) { if (inverse) u = 1.0f - u; return lo + u * (hi - lo); };
    }
    return a;
}

Ecran::Axe Ecran::log (juce::RangedAudioParameter* p, float lo, float hi, const juce::String& nom)
{
    Axe a;
    a.p = p;
    a.nom = nom;
    const float k = std::log (hi / lo);
    a.versUnite = [lo, k] (float v) { return std::log (std::max (1.0e-6f, v) / lo) / k; };
    a.depuisUnite = [lo, k] (float u) { return lo * std::exp (u * k); };
    return a;
}

Ecran::Axe Ecran::crans (juce::RangedAudioParameter* p, const juce::String& nom)
{
    Axe a;
    a.p = p;
    a.nom = nom;
    if (p != nullptr)
    {
        const auto r = p->getNormalisableRange();
        const float lo = r.start, hi = r.end;
        a.versUnite = [lo, hi] (float v) { return (v - lo + 0.5f) / (hi - lo + 1.0f); };
        a.depuisUnite = [lo, hi] (float u) { return juce::jlimit (lo, hi, std::floor (lo + u * (hi - lo + 1.0f))); };
    }
    return a;
}

Ecran::Ecran (juce::AudioProcessorValueTreeState& s, juce::Colour a) : accent (a), etat (s) {}

int Ecran::ajouter (Poignee p)
{
    poignees.push_back (std::move (p));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    return static_cast<int> (poignees.size()) - 1;
}

float Ecran::brut (const char* id) const
{
    if (auto* v = etat.getRawParameterValue (id))
        return v->load();
    return 0.0f;
}

float Ecran::unite (const Axe& a) const
{
    if (a.p == nullptr || ! a.versUnite)
        return 0.5f;
    return juce::jlimit (0.0f, 1.0f, a.versUnite (a.p->convertFrom0to1 (a.p->getValue())));
}

void Ecran::fixer (const Axe& a, float u)
{
    if (a.p == nullptr || ! a.depuisUnite)
        return;
    a.p->setValueNotifyingHost (a.p->convertTo0to1 (a.depuisUnite (juce::jlimit (0.0f, 1.0f, u))));
}

juce::Point<float> Ecran::position (int i, juce::Rectangle<float> z) const
{
    const auto& h = poignees[static_cast<size_t> (i)];
    const float ux = h.x.p != nullptr ? unite (h.x) : 0.5f;
    const float uy = h.y.p != nullptr ? unite (h.y) : h.yFixe;
    return { z.getX() + ux * z.getWidth(), z.getBottom() - uy * z.getHeight() };
}

int Ecran::sous (juce::Point<float> p) const
{
    const auto z = zoneTrace();
    int meilleur = -1;
    float dm = 16.0f;
    for (int i = 0; i < static_cast<int> (poignees.size()); ++i)
    {
        const float d = position (i, z).getDistanceFrom (p);
        if (d < dm)
        {
            dm = d;
            meilleur = i;
        }
    }
    if (meilleur < 0 && partout && poignees.size() == 1 && z.expanded (6.0f).contains (p))
        meilleur = 0;
    return meilleur;
}

void Ecran::mouseMove (const juce::MouseEvent& e)
{
    const int h = sous (e.position);
    if (h != survol)
    {
        survol = h;
        repaint();
    }
}

void Ecran::mouseExit (const juce::MouseEvent&)
{
    if (survol >= 0)
    {
        survol = -1;
        repaint();
    }
}

void Ecran::mouseDown (const juce::MouseEvent& e)
{
    tire = sous (e.position);
    if (tire < 0)
        return;
    auto& h = poignees[static_cast<size_t> (tire)];
    depart = e.position;
    finPrecedent = e.mods.isShiftDown();
    modeMolette = e.mods.isAltDown() && h.molette.p != nullptr;
    if (modeMolette)
    {
        h.molette.p->beginChangeGesture();
        departU[2] = unite (h.molette);
        return;
    }
    const auto z = zoneTrace();
    if (h.x.p != nullptr)
        h.x.p->beginChangeGesture();
    if (h.y.p != nullptr)
        h.y.p->beginChangeGesture();
    if (partout && position (tire, z).getDistanceFrom (e.position) > 16.0f)
    {
        // Prise n'importe ou : la poignee saute sous la souris.
        fixer (h.x, (e.position.x - z.getX()) / z.getWidth());
        fixer (h.y, (z.getBottom() - e.position.y) / z.getHeight());
    }
    departU[0] = unite (h.x);
    departU[1] = unite (h.y);
    repaint();
}

void Ecran::mouseDrag (const juce::MouseEvent& e)
{
    if (tire < 0)
        return;
    const auto& h = poignees[static_cast<size_t> (tire)];
    const auto z = zoneTrace();
    if (e.mods.isShiftDown() != finPrecedent)
    {
        finPrecedent = e.mods.isShiftDown();
        depart = e.position;
        departU[0] = unite (h.x);
        departU[1] = unite (h.y);
        departU[2] = unite (h.molette);
    }
    const float fin = finPrecedent ? 0.2f : 1.0f;
    const auto d = (e.position - depart) * fin;
    if (modeMolette)
        fixer (h.molette, departU[2] - d.y / std::max (1.0f, z.getHeight()));
    else
    {
        fixer (h.x, departU[0] + d.x / std::max (1.0f, z.getWidth()));
        fixer (h.y, departU[1] - d.y / std::max (1.0f, z.getHeight()));
    }
    repaint();
}

void Ecran::mouseUp (const juce::MouseEvent&)
{
    if (tire < 0)
        return;
    auto& h = poignees[static_cast<size_t> (tire)];
    if (modeMolette)
        h.molette.p->endChangeGesture();
    else
    {
        if (h.x.p != nullptr)
            h.x.p->endChangeGesture();
        if (h.y.p != nullptr)
            h.y.p->endChangeGesture();
    }
    modeMolette = false;
    tire = -1;
    repaint();
}

void Ecran::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = sous (e.position);
    if (i < 0)
        return;
    for (auto* a : { &poignees[static_cast<size_t> (i)].x, &poignees[static_cast<size_t> (i)].y })
        if (auto* p = a->p)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    repaint();
}

void Ecran::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int i = sous (e.position);
    if (i < 0 || poignees[static_cast<size_t> (i)].molette.p == nullptr)
    {
        juce::Component::mouseWheelMove (e, w);
        return;
    }
    auto& a = poignees[static_cast<size_t> (i)].molette;
    const float sens = (w.isReversed ? -1.0f : 1.0f) * w.deltaY;
    if (std::abs (sens) < 1.0e-6f)
        return;
    a.p->beginChangeGesture();
    if (a.p->isDiscrete())
    {
        const auto r = a.p->getNormalisableRange();
        const float v = a.p->convertFrom0to1 (a.p->getValue());
        a.p->setValueNotifyingHost (a.p->convertTo0to1 (juce::jlimit (r.start, r.end, v + (sens > 0.0f ? 1.0f : -1.0f))));
    }
    else
        fixer (a, unite (a) + sens * vitesseMolette * (e.mods.isShiftDown() ? 0.03f : 0.12f));
    a.p->endChangeGesture();
    survol = i;
    repaint();
}

void Ecran::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (noir.withAlpha (0.82f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (c::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    const auto z = zoneTrace();
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (r.reduced (1.0f).toNearestInt());
        dessiner (g, z);
    }
    dessinerPoignees (g, z);

    // Valeurs de la poignee survolee ou tiree, en haut de l'ecran.
    const int montre = tire >= 0 ? tire : survol;
    if (montre >= 0)
    {
        const auto& h = poignees[static_cast<size_t> (montre)];
        juce::StringArray lignes;
        for (const auto* a : { &h.x, &h.y, &h.molette })
            if (a->p != nullptr)
                lignes.add ((a->nom.isNotEmpty() ? a->nom + " " : juce::String()) + a->p->getCurrentValueAsText());
        g.setFont (pf::look::body (11.5f));
        const float lh = 14.0f;
        auto boite = r.reduced (5.0f).removeFromTop (lh * static_cast<float> (lignes.size()) + 4.0f);
        int plus = 1;
        for (const auto& l : lignes)
            plus = std::max (plus, l.length());
        g.setColour (noir.withAlpha (0.85f));
        g.fillRect (boite.withWidth (std::min (boite.getWidth(), 6.5f * static_cast<float> (plus) + 10.0f)));
        g.setColour (accent);
        for (int i = 0; i < lignes.size(); ++i)
            g.drawText (lignes[i], boite.reduced (4.0f, 2.0f).withHeight (lh).translated (0.0f, lh * static_cast<float> (i)), juce::Justification::centredLeft);
    }
}

void Ecran::dessinerPoignees (juce::Graphics& g, juce::Rectangle<float> z)
{
    for (int i = 0; i < static_cast<int> (poignees.size()); ++i)
    {
        const auto& h = poignees[static_cast<size_t> (i)];
        const auto p = position (i, z);
        const bool chaud = actif (i);
        const float ray = chaud ? 7.0f : 5.5f;
        if (chaud)
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (ray * 4.0f, ray * 4.0f).withCentre (p));
        }
        g.setColour (noir);
        g.fillEllipse (juce::Rectangle<float> (ray * 2.0f, ray * 2.0f).withCentre (p));
        g.setColour (accent);
        g.drawEllipse (juce::Rectangle<float> (ray * 2.0f, ray * 2.0f).withCentre (p), chaud ? 2.0f : 1.5f);
        if (h.etiquette.isNotEmpty())
        {
            g.setFont (pf::look::caps (8.5f));
            g.setColour (c::text.withAlpha (0.85f));
            const float ty = p.y - ray - 13.0f < z.getY() ? p.y + ray + 1.0f : p.y - ray - 13.0f;
            g.drawText (h.etiquette, juce::Rectangle<float> (p.x - 30.0f, ty, 60.0f, 12.0f), juce::Justification::centred);
        }
    }
}

//==============================================================================
namespace
{
float ratioPourSortie (float sortie0, float seuil, float genou)
{
    // Ratio qui donne cette sortie (dB) pour une entree a 0 dB : recherche par dichotomie (la reduction croit avec le ratio).
    const float voulu = -sortie0;
    float lo = 0.0f, hi = std::log (30.0f);
    for (int k = 0; k < 30; ++k)
    {
        const float m = 0.5f * (lo + hi);
        if (Compresseur::reductionStatique (0.0f, seuil, std::exp (m), genou) < voulu)
            lo = m;
        else
            hi = m;
    }
    return std::exp (0.5f * (lo + hi));
}
} // namespace

EcranComp::EcranComp (juce::AudioProcessorValueTreeState& s, Mesures& m) : Ecran (s, neon::ambre), mesures (m)
{
    Poignee seuil;
    seuil.x = lineaire (s.getParameter (ids::compSeuil), "Seuil");
    ajouter (seuil);
    Poignee rat;
    rat.y.p = s.getParameter (ids::compRatio);
    rat.y.nom = "Ratio";
    rat.y.versUnite = [this] (float r) { return (sortieA (0.0f, r) + 60.0f) / 60.0f; };
    rat.y.depuisUnite = [this] (float u) { return ratioPourSortie (u * 60.0f - 60.0f, brut (ids::compSeuil), brut (ids::compGenou)); };
    rat.molette = lineaire (s.getParameter (ids::compGenou), "Knee");
    ajouter (rat);
    setTooltip (u8 ("Point du coude : gauche / droite = seuil. Point au bout de la courbe : haut / bas = ratio (vers le bas = "
                    "plus de compression), molette = knee. Le point blanc glisse sur la courbe au niveau du signal ; la barre "
                    "de droite montre la réduction de gain. Pas de limite façon VCA : du collage doux à l'écrasement."));
}

float EcranComp::sortieA (float e) const { return sortieA (e, brut (ids::compRatio)); }
float EcranComp::sortieA (float e, float ratio) const
{
    return e - Compresseur::reductionStatique (e, brut (ids::compSeuil), ratio, brut (ids::compGenou));
}

void EcranComp::rafraichir()
{
    gr = suivre (gr, Mesures::prendre (mesures.compReduction, 0.0f));
    niveau = suivre (niveau, Mesures::prendre (mesures.compEntree, -100.0f), 0.2f);
    repaint();
}

void EcranComp::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    grille (g, p, 4, 4);
    auto xDe = [p] (float db) { return p.getX() + (db + 60.0f) / 60.0f * p.getWidth(); };
    auto yDe = [p] (float db) { return p.getBottom() - (juce::jlimit (-66.0f, 0.0f, db) + 60.0f) / 60.0f * p.getHeight(); };
    g.setColour (c::dim.withAlpha (0.35f));
    g.drawLine (p.getX(), p.getBottom(), p.getRight(), p.getY(), 1.0f);
    juce::Path courbe;
    for (int i = 0; i <= 60; ++i)
    {
        const float e = -60.0f + static_cast<float> (i);
        if (i == 0)
            courbe.startNewSubPath (xDe (e), yDe (sortieA (e)));
        else
            courbe.lineTo (xDe (e), yDe (sortieA (e)));
    }
    traitNeon (g, courbe, accent, 1.8f, 0.7f);
    if (niveau > -59.0f && brut (ids::compOn) > 0.5f)
    {
        const float x = std::min (niveau, 0.0f);
        const juce::Point<float> lp (xDe (x), yDe (sortieA (x)));
        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (lp));
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (lp));
    }
    auto barre = juce::Rectangle<float> (p.getRight() + 5.0f, p.getY(), 6.0f, p.getHeight());
    g.setColour (c::line.withAlpha (0.6f));
    g.fillRect (barre);
    g.setColour (accent);
    g.fillRect (barre.withHeight (juce::jlimit (0.0f, 1.0f, gr / 20.0f) * barre.getHeight()));
}

juce::Point<float> EcranComp::position (int i, juce::Rectangle<float> p) const
{
    const float s = brut (ids::compSeuil);
    if (i == 0)
        return { p.getX() + (s + 60.0f) / 60.0f * p.getWidth(), p.getBottom() - (juce::jlimit (-60.0f, 0.0f, sortieA (s)) + 60.0f) / 60.0f * p.getHeight() };
    return { p.getRight() - 4.0f, p.getBottom() - (juce::jlimit (-60.0f, 0.0f, sortieA (0.0f)) + 60.0f) / 60.0f * p.getHeight() };
}

void EcranComp::dessinerPoignees (juce::Graphics& g, juce::Rectangle<float> p)
{
    Ecran::dessinerPoignees (g, p);
    const float r = brut (ids::compRatio);
    const auto hp = position (1, p);
    g.setFont (pf::look::body (11.0f));
    g.setColour (c::text.withAlpha (0.8f));
    g.drawText (juce::String (r, r < 10.0f ? 1 : 0).replace (".", ",") + ":1", juce::Rectangle<float> (hp.x - 52.0f, hp.y + 5.0f, 44.0f, 14.0f),
                juce::Justification::centredRight);
}

//==============================================================================
EcranEq::EcranEq (juce::AudioProcessorValueTreeState& s, Mesures& m, std::function<double()> frequence)
    : Ecran (s, neon::givre), spectre ([&m] (float* d, int n) { return m.spectre.read (d, n); }, std::move (frequence))
{
    vitesseMolette = 4.0f; // retours de yoy : il fallait trop tourner la molette pour changer le Q
    Poignee lc;
    lc.x = log (s.getParameter (ids::eqCoupeBas), fLo, fHi, "Coupe-bas");
    lc.etiquette = "LC";
    lc.molette = crans (s.getParameter (ids::eqPenteBas), "Pente");
    ajouter (lc);
    Poignee b1;
    b1.x = log (s.getParameter (ids::eqB1Freq), fLo, fHi, u8 ("Fréq"));
    b1.y = lineaire (s.getParameter (ids::eqB1Gain), "Gain");
    b1.molette = log (s.getParameter (ids::eqB1Q), 0.3f, 6.0f, "Q");
    b1.etiquette = "1";
    ajouter (b1);
    Poignee b2;
    b2.x = log (s.getParameter (ids::eqB2Freq), fLo, fHi, u8 ("Fréq"));
    b2.y = lineaire (s.getParameter (ids::eqB2Gain), "Gain");
    b2.molette = log (s.getParameter (ids::eqB2Q), 0.3f, 6.0f, "Q");
    b2.etiquette = "2";
    ajouter (b2);
    Poignee hc;
    hc.x = log (s.getParameter (ids::eqCoupeHaut), fLo, fHi, "Coupe-haut");
    hc.etiquette = "HC";
    hc.molette = crans (s.getParameter (ids::eqPenteHaut), "Pente");
    ajouter (hc);
    setTooltip (u8 ("EQ graphique (celui de CCB Rack). LC / HC : gauche / droite = fréquence (tout à gauche / à droite = rien "
                    "n'est coupé), molette = pente 12 / 24 dB/oct. Cloches 1 et 2 : fréquence et gain, molette ou Alt + haut / bas "
                    "= Q. En fond : le spectre du fill après l'EQ. Maj = fin, double-clic = défaut."));
}

void EcranEq::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    g.setColour (c::line.withAlpha (0.35f));
    for (float f : { 100.0f, 1000.0f, 10000.0f })
        g.fillRect (p.getX() + std::log (f / fLo) / std::log (fHi / fLo) * p.getWidth(), p.getY(), 1.0f, p.getHeight());
    if (spectre.hasData())
    {
        auto ligne = spectre.path (p, fLo, fHi, -96.0f, 6.0f, false, 2.0f);
        juce::Path f (ligne);
        f.lineTo (p.getRight(), p.getBottom());
        f.lineTo (p.getX(), p.getBottom());
        f.closeSubPath();
        g.setColour (neon::brume.withAlpha (0.09f));
        g.fillPath (f);
        g.setColour (neon::brume.withAlpha (0.3f));
        g.strokePath (ligne, juce::PathStrokeType (1.0f));
    }
    g.setColour (c::line.withAlpha (0.7f));
    g.fillRect (p.getX(), p.getCentreY(), p.getWidth(), 1.0f);
    ccb::EqProcessor::Settings s;
    s.on = true;
    s.lcHz = brut (ids::eqCoupeBas);
    s.lcSteep = brut (ids::eqPenteBas) > 0.5f;
    s.b1Hz = brut (ids::eqB1Freq);
    s.b1Db = brut (ids::eqB1Gain);
    s.b1Q = brut (ids::eqB1Q);
    s.b2Hz = brut (ids::eqB2Freq);
    s.b2Db = brut (ids::eqB2Gain);
    s.b2Q = brut (ids::eqB2Q);
    s.hcHz = brut (ids::eqCoupeHaut);
    s.hcSteep = brut (ids::eqPenteHaut) > 0.5f;
    s.outputDb = 0.0f;
    const bool on = brut (ids::eqOn) > 0.5f;
    juce::Path courbe;
    const int n = std::max (60, static_cast<int> (p.getWidth()) / 2);
    for (int i = 0; i <= n; ++i)
    {
        const float u = static_cast<float> (i) / static_cast<float> (n);
        const float db = juce::jlimit (-16.0f, 16.0f, ccb::EqProcessor::responseDb (s, uniteFreq (u)));
        const float y = p.getCentreY() - db / 30.0f * p.getHeight();
        if (i == 0)
            courbe.startNewSubPath (p.getX(), y);
        else
            courbe.lineTo (p.getX() + u * p.getWidth(), y);
    }
    traitNeon (g, courbe, on ? neon::cyan : c::dim, 1.8f, on ? 0.6f : 0.0f);
}

//==============================================================================
EcranOtt::EcranOtt (juce::AudioProcessorValueTreeState& s, Mesures& m) : Ecran (s, neon::magenta), mesures (m)
{
    setTooltip (u8 ("OTT (le multibande de CCB Rack) : ce que chaque bande remonte (cyan) ou réduit (rose), en direct."));
    setMouseCursor (juce::MouseCursor::NormalCursor);
}

void EcranOtt::rafraichir()
{
    for (int b = 0; b < 3; ++b)
        bandes[b] += (mesures.ottBandes[b].load (std::memory_order_relaxed) - bandes[b]) * 0.4f;
    repaint();
}

void EcranOtt::dessiner (juce::Graphics& g, juce::Rectangle<float> r)
{
    const float mid = r.getCentreY();
    g.setColour (c::line);
    g.fillRect (r.getX() + 6.0f, mid, r.getWidth() - 12.0f, 1.0f);
    const char* noms[] = { "LOW", "MID", "HIGH" };
    const float bw = (r.getWidth() - 24.0f) / 3.0f;
    for (int b = 0; b < 3; ++b)
    {
        auto col = juce::Rectangle<float> (r.getX() + 12.0f + bw * static_cast<float> (b), r.getY() + 6.0f, bw, r.getHeight() - 12.0f).reduced (14.0f, 0.0f);
        const float db = juce::jlimit (-24.0f, 24.0f, bandes[b]);
        const float h = std::abs (db) / 24.0f * (col.getHeight() * 0.5f - 8.0f);
        g.setColour ((db >= 0.0f ? neon::cyan : neon::magenta).withAlpha (0.8f));
        if (db >= 0.0f)
            g.fillRect (col.getX(), mid - h, col.getWidth(), h);
        else
            g.fillRect (col.getX(), mid, col.getWidth(), h);
        g.setColour (c::dim);
        g.setFont (pf::look::body (10.5f));
        g.drawText (noms[b] + juce::String ("  ") + juce::String (db, 1).replace (".", ","), col.withTrimmedTop (col.getHeight() - 12.0f).expanded (20.0f, 0.0f),
                    juce::Justification::centred);
    }
    g.setColour (c::dim);
    g.setFont (pf::look::body (10.0f));
    g.drawText (u8 ("cyan = remonté   rose = réduit"), r.reduced (4.0f, 0.0f), juce::Justification::topRight);
}

//==============================================================================
EcranSat::EcranSat (juce::AudioProcessorValueTreeState& s, Mesures& m) : Ecran (s, neon::braise), mesures (m)
{
    Poignee d;
    d.y = lineaire (s.getParameter (ids::satDrive), "Drive");
    d.molette = lineaire (s.getParameter (ids::satMix), "Mix");
    ajouter (d);
    prendrePartout (true);
    setTooltip (u8 ("Saturation : la courbe de transfert (entrée en largeur, sortie en hauteur). Haut / bas n'importe où = "
                    "drive ; molette = mix. Le point montre le niveau qui entre ; à droite, niveaux d'entrée et de sortie."));
}

void EcranSat::rafraichir()
{
    // Cretes du bloc, avec une retombee douce pour que l'oeil suive.
    entree = std::max (Mesures::prendre (mesures.satEntree, -100.0f), entree - 1.5f);
    sortie = std::max (Mesures::prendre (mesures.satSortie, -100.0f), sortie - 1.5f);
    repaint();
}

juce::Point<float> EcranSat::position (int, juce::Rectangle<float> p) const
{
    const auto c = p.withTrimmedRight (34.0f);
    return { c.getX() + c.getWidth() * 0.86f, p.getBottom() - unite (poignees[0].y) * p.getHeight() };
}

void EcranSat::dessiner (juce::Graphics& g, juce::Rectangle<float> zone)
{
    auto p = zone.withTrimmedRight (34.0f);
    grille (g, p, 2, 2);
    const bool on = brut (ids::satOn) > 0.5f;
    const float drive = dbEnGain (brut (ids::satDrive));
    const float mix = brut (ids::satMix) * 0.01f;
    const float apres = std::pow (std::max (drive, 1.0f), -0.6f);
    auto transfert = [&] (float x) { return x + mix * (std::tanh (x * drive) * apres - x); };
    g.setColour (c::dim.withAlpha (0.35f));
    g.drawLine (p.getX(), p.getBottom(), p.getRight(), p.getY(), 1.0f);
    auto versEcran = [p] (float x, float y) {
        return juce::Point<float> (p.getX() + (x + 1.0f) * 0.5f * p.getWidth(),
                                   p.getCentreY() - juce::jlimit (-1.1f, 1.1f, y) * p.getHeight() * 0.48f);
    };
    juce::Path courbe;
    for (int i = 0; i <= 80; ++i)
    {
        const float x = -1.0f + 2.0f * static_cast<float> (i) / 80.0f;
        const auto pt = versEcran (x, transfert (x));
        if (i == 0)
            courbe.startNewSubPath (pt);
        else
            courbe.lineTo (pt);
    }
    traitNeon (g, courbe, on ? accent : c::dim, 1.8f, 0.6f);

    // Niveau qui entre : un point qui glisse sur la courbe.
    if (entree > -60.0f)
    {
        const float x = juce::jlimit (0.0f, 1.0f, dbEnGain (entree));
        const auto pt = versEcran (x, transfert (x));
        g.setColour (accent.withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (pt));
        g.setColour (c::text);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (pt));
    }

    // Vu-metres entree / sortie (-48 .. 0 dB).
    auto m = zone.removeFromRight (44.0f).reduced (2.0f, 2.0f);
    for (int k = 0; k < 2; ++k)
    {
        auto b = (k == 0 ? m.removeFromLeft (m.getWidth() * 0.5f) : m).reduced (5.0f, 12.0f);
        g.setColour (noir.withAlpha (0.6f));
        g.fillRoundedRectangle (b, 2.0f);
        const float db = k == 0 ? entree : sortie;
        const float u = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
        g.setColour ((k == 0 ? c::text : accent).withAlpha (on ? 0.9f : 0.4f));
        g.fillRoundedRectangle (b.withTop (b.getBottom() - u * b.getHeight()), 2.0f);
        g.setColour (c::dim);
        g.setFont (pf::look::caps (8.0f));
        g.drawText (k == 0 ? "IN" : "OUT", b.withY (b.getBottom() + 1.0f).withHeight (11.0f).expanded (8.0f, 0.0f), juce::Justification::centred, false);
    }
}

//==============================================================================
EcranHaas::EcranHaas (juce::AudioProcessorValueTreeState& s) : Ecran (s, neon::phosphore)
{
    Poignee h;
    h.x = lineaire (s.getParameter (ids::haasRetard), "Retard");
    h.yFixe = 0.5f;
    ajouter (h);
    prendrePartout (true);
    setTooltip (u8 ("Effet Haas : retarde un côté de quelques millisecondes pour ouvrir la stéréo. Gauche / droite = "
                    "retard (à gauche du centre, la gauche est retardée ; à droite, la droite). Double-clic : 0 ms."));
}

juce::Point<float> EcranHaas::position (int, juce::Rectangle<float> p) const
{
    return { p.getX() + unite (poignees[0].x) * p.getWidth(), p.getCentreY() };
}

void EcranHaas::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    grille (g, p, 4, 2);
    const bool on = brut (ids::haasOn) > 0.5f;
    const float r = brut (ids::haasRetard);
    const float cx = p.getCentreX();
    const float px = p.getWidth() * 0.5f / 20.0f; // pixels par ms
    // Impulsion : une attaque nette, une queue courte.
    auto impulsion = [&] (float x0, float yBase, float h) {
        juce::Path q;
        q.startNewSubPath (x0 - 30.0f, yBase);
        q.lineTo (x0, yBase);
        q.lineTo (x0, yBase - h);
        for (int i = 1; i <= 20; ++i)
        {
            const float t = static_cast<float> (i) / 20.0f;
            q.lineTo (x0 + t * 40.0f, yBase - h * std::exp (-4.0f * t));
        }
        return q;
    };
    const float h = p.getHeight() * 0.32f;
    const float xg = cx + (r < 0.0f ? -r * px : 0.0f) - p.getWidth() * 0.12f;
    const float xd = cx + (r > 0.0f ? r * px : 0.0f) - p.getWidth() * 0.12f;
    traitNeon (g, impulsion (xg, p.getY() + p.getHeight() * 0.45f, h), on ? accent : c::dim, 1.5f, 0.6f);
    traitNeon (g, impulsion (xd, p.getBottom() - 6.0f, h), on ? accent.withRotatedHue (0.08f) : c::dim, 1.5f, 0.6f);
    g.setColour (c::dim);
    g.setFont (pf::look::caps (9.0f));
    g.drawText ("L", p.withHeight (16.0f).reduced (4.0f, 0.0f), juce::Justification::centredLeft);
    g.drawText ("R", p.withTop (p.getBottom() - 16.0f).reduced (4.0f, 0.0f), juce::Justification::centredLeft);
    g.drawText (juce::String (std::abs (r), 1) + " ms" + (r < -0.05f ? "  L" : (r > 0.05f ? "  R" : "")),
                p.withHeight (16.0f).reduced (4.0f, 0.0f), juce::Justification::centredRight);
}

//==============================================================================
EcranHauteur::EcranHauteur (juce::AudioProcessorValueTreeState& s) : Ecran (s, neon::givre.interpolatedWith (neon::violet, 0.45f))
{
    Poignee f;
    f.x = lineaire (s.getParameter (ids::pitchFreq), u8 ("Décalage"));
    f.molette = lineaire (s.getParameter (ids::pitchMix), "Mix");
    f.yFixe = 0.5f;
    f.etiquette = "Hz";
    ajouter (f);
    prendrePartout (true);
    setTooltip (u8 ("Frequency shifter sur tout le fill : décale toutes les fréquences du même nombre de Hz (inharmonique, "
                    "métallique). Gauche / droite = décalage, molette = mix. Double-clic : 0, neutre."));
}

void EcranHauteur::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    grille (g, p, 4, 2);
    const bool on = brut (ids::pitchOn) > 0.5f;
    const float hz = brut (ids::pitchFreq), mix = brut (ids::pitchMix) * 0.01f;
    // Harmoniques d'une fondamentale a 110 Hz, axe log 50 Hz..8 kHz : elles glissent toutes du meme nombre de Hz.
    auto xDe = [&p] (float f) { return p.getX() + p.getWidth() * std::log (std::max (50.0f, f) / 50.0f) / std::log (160.0f); };
    const float bas = p.getBottom() - 4.0f;
    for (int k = 1; k <= 12; ++k)
    {
        const float f0 = 110.0f * static_cast<float> (k);
        const float h = p.getHeight() * 0.55f / std::sqrt (static_cast<float> (k));
        const float x0 = xDe (f0);
        g.setColour (c::dim.withAlpha (0.5f));
        for (float y = bas; y > bas - h; y -= 4.0f)
            g.fillRect (x0 - 0.5f, y - 2.0f, 1.0f, 2.0f);
        const float f1 = f0 + hz;
        if (f1 < 50.0f || f1 > 8000.0f)
            continue;
        juce::Path l;
        l.startNewSubPath (xDe (f1), bas);
        l.lineTo (xDe (f1), bas - h * (0.3f + 0.7f * mix));
        traitNeon (g, l, on ? accent : c::dim, 1.6f, on ? 0.5f : 0.0f);
    }
    g.setFont (pf::look::caps (9.0f));
    g.setColour (on ? accent : c::dim);
    g.drawText ("FREQ SHIFT", zoneMode(), juce::Justification::centredLeft);
    g.setColour (c::dim);
    g.drawText ((hz >= 0.0f ? "+" : "") + juce::String (juce::roundToInt (hz)) + " Hz", zoneMode(), juce::Justification::centredRight);
}

//==============================================================================
EcranTilt::EcranTilt (juce::AudioProcessorValueTreeState& s) : Ecran (s, neon::ambre.interpolatedWith (neon::givre, 0.5f))
{
    Poignee h;
    h.y = lineaire (s.getParameter (ids::tiltPente), "Tilt");
    ajouter (h);
    prendrePartout (true);
    setTooltip (u8 ("Tilt : bascule tout le spectre autour de 800 Hz. Glisser vers le haut = plus brillant (aigus montés, "
                    "graves baissés), vers le bas = plus sombre. ±6 dB, Maj = fin, double-clic = 0."));
}

juce::Point<float> EcranTilt::position (int, juce::Rectangle<float> p) const
{
    return { p.getRight() - p.getWidth() * 0.12f, p.getCentreY() - (unite (poignees[0].y) - 0.5f) * p.getHeight() * 0.8f };
}

void EcranTilt::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    grille (g, p, 4, 2);
    const bool on = brut (ids::tiltOn) > 0.5f;
    const float v = brut (ids::tiltPente), t = v / 6.0f;
    const auto centre = p.getCentre();
    juce::ignoreUnused (t);
    const float demi = p.getWidth() * 0.38f;
    // Le trait pivote autour du centre ; son bout droit est la poignee.
    const auto b = position (0, p);
    const juce::Point<float> a (2.0f * centre.x - b.x, 2.0f * centre.y - b.y);
    g.setColour (c::dim.withAlpha (0.25f));
    g.fillRect (centre.x - demi, centre.y, 2.0f * demi, 1.0f);
    juce::Path l;
    l.startNewSubPath (a);
    l.lineTo (b);
    traitNeon (g, l, on ? accent : c::dim, 1.8f, on ? 0.6f : 0.0f);
    g.setColour (on ? accent : c::dim);
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (centre));
    g.setFont (pf::look::caps (9.0f));
    g.setColour (c::dim);
    g.drawText (u8 ("GRAVES"), p.reduced (4.0f).withHeight (14.0f), juce::Justification::centredLeft);
    g.drawText (u8 ("AIGUS"), p.reduced (4.0f).withHeight (14.0f), juce::Justification::centredRight);
    g.setColour (std::abs (v) < 0.05f ? c::dim : accent);
    g.drawText ((v >= 0.0f ? "+" : "") + juce::String (v, 1) + " dB", p.reduced (4.0f).withTop (p.getBottom() - 18.0f), juce::Justification::centred);
}

//==============================================================================
EcranReverb::EcranReverb (juce::AudioProcessorValueTreeState& s) : Ecran (s, neon::brume)
{
    Poignee h;
    h.x = log (s.getParameter (ids::revDuree), 0.2f, 1.0f, u8 ("Durée"));
    h.y = lineaire (s.getParameter (ids::revTaille), "Taille");
    h.molette = lineaire (s.getParameter (ids::revPredelai), u8 ("Prédélai"));
    ajouter (h);
    setTooltip (u8 ("Reverb (celle de CCB Rack). Fin de la queue : gauche / droite = durée, haut / bas = taille ; molette = prédélai."));
}

void EcranReverb::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    grille (g, p, 4, 4);
    const auto hp = position (0, p);
    const float pre = juce::jlimit (0.0f, 0.25f, brut (ids::revPredelai) / 800.0f) * p.getWidth();
    const float haut = hp.y;
    juce::Path courbe;
    const float x0 = p.getX() + pre;
    courbe.startNewSubPath (p.getX(), p.getBottom());
    courbe.lineTo (x0, p.getBottom());
    courbe.lineTo (x0 + 4.0f, haut);
    const float longueur = std::max (8.0f, hp.x - x0 - 4.0f);
    for (int i = 1; i <= 30; ++i)
    {
        const float u = static_cast<float> (i) / 30.0f;
        courbe.lineTo (x0 + 4.0f + u * longueur, haut + (p.getBottom() - haut) * (1.0f - std::exp (-4.0f * u)) / (1.0f - std::exp (-4.0f)));
    }
    const auto col = brut (ids::revOn) > 0.5f ? accent : c::dim;
    remplirDessous (g, courbe, p, col);
    traitNeon (g, courbe, col, 1.6f, 0.5f);
}

//==============================================================================
EcranTransient::EcranTransient (juce::AudioProcessorValueTreeState& s) : Ecran (s, neon::violet)
{
    Poignee h;
    h.x = lineaire (s.getParameter (ids::tsMaintien), "Maintien");
    h.y = lineaire (s.getParameter (ids::tsAttaque), "Attaque");
    ajouter (h);
    prendrePartout (true);
    setTooltip (u8 ("Transient shaper : la forme d'un coup. Haut / bas = attaque (renforcée ou adoucie), gauche / droite = "
                    "maintien (corps allongé ou raccourci). Le contour pâle : le coup d'origine."));
}

void EcranTransient::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    grille (g, p, 4, 2);
    const float a = brut (ids::tsAttaque) * 0.01f, m = brut (ids::tsMaintien) * 0.01f;
    auto forme = [p] (float att, float mai) {
        juce::Path f;
        const float base = p.getBottom() - 2.0f;
        f.startNewSubPath (p.getX(), base);
        const float pic = juce::jlimit (0.15f, 1.0f, 0.62f + 0.36f * att);
        const float tau = 0.18f * std::exp (1.1f * mai);
        for (int i = 0; i <= 60; ++i)
        {
            const float u = static_cast<float> (i) / 60.0f;
            const float monte = std::min (1.0f, u / 0.03f);
            const float v = u < 0.03f ? monte * pic : (pic * std::exp (-(u - 0.03f) / std::max (0.02f, 0.05f)) * 0.55f + 0.45f * pic * std::exp (-(u - 0.03f) / tau));
            f.lineTo (p.getX() + u * p.getWidth(), base - v * (p.getHeight() - 6.0f));
        }
        return f;
    };
    g.setColour (c::dim.withAlpha (0.5f));
    g.strokePath (forme (0.0f, 0.0f), juce::PathStrokeType (1.0f));
    const auto f = forme (a, m);
    const auto col = brut (ids::tsOn) > 0.5f ? accent : c::dim;
    remplirDessous (g, f, p, col);
    traitNeon (g, f, col, 1.6f, 0.5f);
}

//==============================================================================
namespace
{
constexpr float clipBas = -30.0f, clipHaut = 6.0f; // echelle du clipper (dB)
}

EcranClip::EcranClip (juce::AudioProcessorValueTreeState& s, Mesures& m) : Ecran (s, neon::corail), mesures (m)
{
    Poignee seuil;
    seuil.y.p = s.getParameter (ids::clipSeuil);
    seuil.y.nom = "Seuil";
    seuil.y.versUnite = [] (float db) { return (db - clipBas) / (clipHaut - clipBas); };
    seuil.y.depuisUnite = [] (float u) { return clipBas + u * (clipHaut - clipBas); };
    seuil.molette = lineaire (s.getParameter (ids::clipGenou), "Knee");
    ajouter (seuil);
    histo.fill (-100.0f);
    setTooltip (u8 ("Clipper : le niveau du fill (après l'entrée) face au seuil ; ce qui dépasse, en rouge, est rogné. "
                    "Haut / bas = seuil ; molette = knee (0 % : écrêtage net, 100 % : très doux, la courbe à gauche le montre)."));
}

void EcranClip::rafraichir()
{
    histo[tete] = Mesures::prendre (mesures.clipEntree, -100.0f);
    tete = (tete + 1) % histo.size();
    repaint();
}

juce::Point<float> EcranClip::position (int, juce::Rectangle<float> p) const
{
    const auto h = zoneHisto (p);
    return { h.getRight() - 8.0f, p.getBottom() - unite (poignees[0].y) * p.getHeight() };
}

void EcranClip::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    const float genou = brut (ids::clipGenou) * 0.01f;
    const bool on = brut (ids::clipOn) > 0.5f;
    const float seuilDb = brut (ids::clipSeuil);
    auto yDe = [p] (float db) { return p.getBottom() - (juce::jlimit (clipBas, clipHaut, db) - clipBas) / (clipHaut - clipBas) * p.getHeight(); };
    const float ySeuil = yDe (seuilDb);

    // Courbe de transfert, a gauche (en unites du seuil).
    auto t = p.withWidth (p.getWidth() * 0.3f).reduced (2.0f, 6.0f);
    t = t.withSizeKeepingCentre (std::min (t.getWidth(), t.getHeight()), std::min (t.getWidth(), t.getHeight()));
    grille (g, t, 2, 2);
    juce::Path courbe;
    for (int i = 0; i <= 80; ++i)
    {
        const float x = -2.0f + 4.0f * static_cast<float> (i) / 80.0f;
        const float y = Clipper::statique (x, genou);
        const float px = t.getX() + (x + 2.0f) / 4.0f * t.getWidth();
        const float py = t.getCentreY() - y / 2.0f * t.getHeight() * 0.5f * 1.9f;
        if (i == 0)
            courbe.startNewSubPath (px, py);
        else
            courbe.lineTo (px, py);
    }
    traitNeon (g, courbe, on ? accent : c::dim, 1.5f, 0.5f);

    // Historique du niveau, barres ; au-dessus du seuil : rogne (rouge).
    const auto h = zoneHisto (p);
    grille (g, h, 1, 4);
    const float bw = h.getWidth() / static_cast<float> (histo.size());
    for (size_t k = 0; k < histo.size(); ++k)
    {
        const float v = histo[(tete + k) % histo.size()];
        if (v < clipBas)
            continue;
        const float x = h.getX() + bw * static_cast<float> (k);
        const float y = yDe (v);
        g.setColour (c::text.withAlpha (0.55f));
        g.fillRect (x, std::max (y, ySeuil), std::max (1.0f, bw - 1.0f), p.getBottom() - std::max (y, ySeuil));
        if (y < ySeuil)
        {
            g.setColour (neon::corail.withAlpha (on ? 0.95f : 0.4f));
            g.fillRect (x, y, std::max (1.0f, bw - 1.0f), ySeuil - y);
        }
    }
    // Ligne de seuil (et 0 dBFS en pointille).
    g.setColour (c::dim.withAlpha (0.5f));
    const float y0 = yDe (0.0f);
    for (float x = h.getX(); x < h.getRight(); x += 6.0f)
        g.fillRect (x, y0, 3.0f, 1.0f);
    juce::Path ligne;
    ligne.startNewSubPath (h.getX(), ySeuil);
    ligne.lineTo (h.getRight(), ySeuil);
    traitNeon (g, ligne, on ? accent : c::dim, 1.4f, 0.8f);
    g.setColour (c::dim);
    g.setFont (pf::look::caps (9.0f));
    g.drawText ("KNEE " + juce::String (juce::roundToInt (genou * 100.0f)) + " %", h.withHeight (16.0f).reduced (4.0f, 0.0f),
                juce::Justification::centredRight);
}

//==============================================================================
namespace
{
constexpr float limBas = -36.0f, limHaut = 3.0f;
}

EcranLimiteur::EcranLimiteur (juce::AudioProcessorValueTreeState& s, Mesures& m) : Ecran (s, neon::cyan), mesures (m)
{
    Poignee seuil;
    seuil.y.p = s.getParameter (ids::limSeuil);
    seuil.y.nom = "Seuil";
    seuil.y.versUnite = [] (float db) { return (db - limBas) / (limHaut - limBas); };
    seuil.y.depuisUnite = [] (float u) { return limBas + u * (limHaut - limBas); };
    seuil.molette = lineaire (s.getParameter (ids::limPlafond), "Plafond");
    ajouter (seuil);
    setTooltip (u8 ("Limiteur : le niveau du fill en vu-mètre, comme un fader. Descends le seuil pour attraper ce qui dépasse "
                    "(en rouge) : c'est ramené au plafond, le son monte. Molette ou Alt + haut / bas sur la poignée = plafond. "
                    "La barre de droite : la réduction de gain."));
}

void EcranLimiteur::rafraichir()
{
    const float v = Mesures::prendre (mesures.limEntree, -100.0f);
    niveau = suivre (niveau, v, 0.2f);
    if (v >= crete)
    {
        crete = v;
        maintien = 30;
    }
    else if (--maintien < 0)
        crete -= 0.6f;
    gr = suivre (gr, Mesures::prendre (mesures.limReduction, 0.0f));
    repaint();
}

juce::Point<float> EcranLimiteur::position (int, juce::Rectangle<float> p) const
{
    return { p.getCentreX() - 8.0f, p.getBottom() - unite (poignees[0].y) * p.getHeight() };
}

void EcranLimiteur::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    const bool on = brut (ids::limOn) > 0.5f;
    auto yDe = [p] (float db) { return p.getBottom() - (juce::jlimit (limBas, limHaut, db) - limBas) / (limHaut - limBas) * p.getHeight(); };
    const float ySeuil = yDe (brut (ids::limSeuil));
    // Graduations.
    g.setFont (pf::look::body (9.0f));
    for (float db : { 0.0f, -6.0f, -12.0f, -18.0f, -24.0f, -30.0f })
    {
        g.setColour (c::line.withAlpha (0.5f));
        g.fillRect (p.getX(), yDe (db), p.getWidth(), 1.0f);
        g.setColour (c::dim);
        g.drawText (juce::String (juce::roundToInt (db)), juce::Rectangle<float> (p.getX(), yDe (db) - 6.0f, 22.0f, 12.0f), juce::Justification::centredLeft);
    }
    // Vu-metre (piste centrale).
    const auto piste = juce::Rectangle<float> (p.getCentreX() - 16.0f, p.getY(), 16.0f, p.getHeight());
    g.setColour (noir);
    g.fillRoundedRectangle (piste, 3.0f);
    if (niveau > limBas)
    {
        const float y = yDe (niveau);
        g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.9f), 0.0f, ySeuil, accent.withAlpha (0.35f), 0.0f, p.getBottom(), false));
        g.fillRect (piste.withTop (std::max (y, ySeuil)).reduced (2.0f, 0.0f));
        if (y < ySeuil)
        {
            g.setColour (neon::corail.withAlpha (on ? 0.95f : 0.4f));
            g.fillRect (piste.withTop (y).withBottom (ySeuil).reduced (2.0f, 0.0f));
        }
    }
    if (crete > limBas)
    {
        g.setColour (c::text);
        g.fillRect (piste.getX() + 2.0f, yDe (crete), piste.getWidth() - 4.0f, 1.5f);
    }
    // Seuil : trait horizontal sur toute la largeur.
    juce::Path ligne;
    ligne.startNewSubPath (p.getX() + 24.0f, ySeuil);
    ligne.lineTo (p.getRight() - 14.0f, ySeuil);
    traitNeon (g, ligne, on ? accent : c::dim, 1.4f, 0.8f);
    // Plafond : petite marque a droite du vu-metre.
    g.setColour (c::dim);
    g.drawText ("PLAF. " + juce::String (brut (ids::limPlafond), 1).replace (".", ","), juce::Rectangle<float> (piste.getRight() + 4.0f, yDe (0.0f) - 14.0f, 60.0f, 12.0f), juce::Justification::centredLeft);
    // Reduction de gain, a droite, du haut vers le bas.
    const auto barre = juce::Rectangle<float> (p.getRight() - 8.0f, p.getY(), 6.0f, p.getHeight());
    g.setColour (c::line.withAlpha (0.6f));
    g.fillRect (barre);
    g.setColour (neon::ambre);
    g.fillRect (barre.withHeight (juce::jlimit (0.0f, 1.0f, gr / 18.0f) * barre.getHeight()));
}

//==============================================================================
FaderSortie::FaderSortie (juce::AudioProcessorValueTreeState& s, Mesures& m) : Ecran (s, c::accent), mesures (m)
{
    Poignee v;
    v.y = lineaire (s.getParameter (ids::sortie), "Sortie");
    ajouter (v);
    prendrePartout (true);
    setTooltip (u8 ("Volume de sortie : glisser le fader. Dedans, le niveau réel de la sortie (après le limiteur). Double-clic : 0 dB."));
}

void FaderSortie::rafraichir()
{
    const float v = Mesures::prendre (mesures.sortie, -100.0f);
    niveau = suivre (niveau, v, 0.2f);
    if (v >= crete)
    {
        crete = v;
        maintien = 30;
    }
    else if (--maintien < 0)
        crete -= 0.6f;
    repaint();
}

juce::Point<float> FaderSortie::position (int, juce::Rectangle<float> p) const
{
    return { p.getCentreX(), p.getBottom() - unite (poignees[0].y) * p.getHeight() };
}

void FaderSortie::dessiner (juce::Graphics& g, juce::Rectangle<float> p)
{
    // Piste du fader avec le vu-metre de sortie a l'interieur (-48 .. 0 dBFS sur toute la hauteur).
    const auto piste = juce::Rectangle<float> (p.getCentreX() - 12.0f, p.getY(), 24.0f, p.getHeight());
    g.setColour (noir);
    g.fillRoundedRectangle (piste, 5.0f);
    auto yDe = [p] (float db) { return p.getBottom() - (juce::jlimit (-48.0f, 0.0f, db) + 48.0f) / 48.0f * p.getHeight(); };
    if (niveau > -48.0f)
    {
        const float y = yDe (niveau);
        g.setGradientFill (juce::ColourGradient (c::jeu, 0.0f, p.getY(), c::jeu.withAlpha (0.3f), 0.0f, p.getBottom(), false));
        g.fillRoundedRectangle (piste.withTop (y).reduced (4.0f, 0.0f), 3.0f);
    }
    if (crete > -48.0f)
    {
        g.setColour (c::text);
        g.fillRect (piste.getX() + 4.0f, yDe (crete), piste.getWidth() - 8.0f, 1.5f);
    }
    g.setColour (c::line);
    g.drawRoundedRectangle (piste, 5.0f, 1.0f);
    // Graduations du fader (dB de gain).
    g.setFont (pf::look::body (9.0f));
    const auto* prm = poignees[0].y.p;
    for (float db : { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -24.0f })
    {
        const float u = poignees[0].y.versUnite (db);
        const float y = p.getBottom() - u * p.getHeight();
        g.setColour (std::abs (db) < 0.01f ? c::accent.withAlpha (0.7f) : c::dim);
        g.fillRect (piste.getRight() + 3.0f, y, 6.0f, 1.0f);
        g.drawText ((db > 0.0f ? "+" : "") + juce::String (juce::roundToInt (db)), juce::Rectangle<float> (piste.getRight() + 11.0f, y - 6.0f, 28.0f, 12.0f), juce::Justification::centredLeft);
    }
    juce::ignoreUnused (prm);
}

void FaderSortie::dessinerPoignees (juce::Graphics& g, juce::Rectangle<float> p)
{
    // Capuchon du fader : barre doree.
    const auto pos = position (0, p);
    const auto cap = juce::Rectangle<float> (44.0f, 14.0f).withCentre (pos);
    g.setColour (c::accent.withAlpha (actif (0) ? 0.35f : 0.18f));
    g.fillRoundedRectangle (cap.expanded (4.0f), 5.0f);
    g.setColour (juce::Colour (0xff1b2340));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (c::accent);
    g.drawRoundedRectangle (cap, 3.0f, 1.6f);
    g.fillRect (cap.getX() + 6.0f, pos.y - 0.75f, cap.getWidth() - 12.0f, 1.5f);
}
} // namespace pf::ui
