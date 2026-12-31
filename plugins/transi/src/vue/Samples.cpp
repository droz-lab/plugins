#include "Samples.h"

namespace transi::vue
{
static const char* const signe = "sample-transi";

Samples::Samples (Contexte& contexte) : ctx (contexte)
{
    cherche.setTextToShowWhenEmpty ("Chercher", c::dim);
    cherche.setTooltip (fr ("Cherche dans les noms de la famille choisie"));
    cherche.setFont (droz::ui::body (14.0f));
    cherche.onTextChange = [this] { filtrer(); };
    cherche.onEscapeKey = [this] { cherche.clear(); filtrer(); ctx.editeur.grabKeyboardFocus(); };
    dossier.setTooltip (fr ("Montrer ici les samples d'un dossier à toi, sous-dossiers compris"));
    dossier.onClick = [this] { choisirDossier(); };
    ouvrir.setTooltip (fr ("Ouvrir ton dossier : ce que tu y ranges apparaît ici"));
    ouvrir.onClick = [] { const auto d = Bibliotheque::dossierSamples(); d.createDirectory(); d.startAsProcess(); };
    vider.setTooltip ("Effacer la recherche");
    vider.setWantsKeyboardFocus (false);
    vider.onClick = [this] { cherche.clear(); filtrer(); };
    ferme.setTooltip (fr ("Fermer la fenêtre (Échap)"));
    ferme.onClick = [this] { fermer(); };

    gauche.combien = [this] { return rayons().size(); };
    gauche.dessiner = [this] (juce::Graphics& g, juce::Rectangle<int> r, int i, bool survol)
    {
        const auto q = rayons()[i];
        peindreLigne (g, r, q == rayon, survol);
        g.setFont (droz::ui::body (14.0f));
        g.setColour (q == rayon ? c::accent : c::text);
        g.drawText (q, r.reduced (8, 0), juce::Justification::centredLeft, true);
        g.setColour (c::dim);
        g.drawText (juce::String (std::count_if (tous.begin(), tous.end(), [&] (const auto& s) { return q == "Tous" || s.famille == q; })), r.reduced (8, 0), juce::Justification::centredRight, false);
    };
    gauche.clic = [this] (int i, juce::Point<int>) { choisir (rayons()[i]); };

    liste.haut = 34;
    liste.setTooltip (fr ("Clic : écouter, encore un clic : arrêter. Glisser vers les lanes : poser le son."));
    liste.combien = [this] { return (int) montres.size(); };
    liste.dessiner = [this] (juce::Graphics& g, juce::Rectangle<int> r, int i, bool survol)
    {
        const auto& s = montres[(size_t) i];
        const bool ici = joue.isNotEmpty() && s.cle() == joue;
        peindreLigne (g, r, ici, survol);
        g.setFont (droz::ui::body (14.0f));
        g.setColour (ici ? c::accent : c::text);
        g.drawText (s.nom, r.withTrimmedLeft (8).withWidth (r.getWidth() - 198), juce::Justification::centredLeft, true);
        const auto z = r.removeFromRight (186).reduced (6, 3).toFloat();
        const auto k = ctx.p.banque.cretes (s, false);
        g.setColour (ici ? c::accent : c::dim);
        for (size_t x = 0; x < k.size(); ++x)
        {
            const float h = juce::jmax (.5f, k[x] * z.getHeight() * .5f);
            g.fillRect (z.getX() + (float) x * z.getWidth() / (float) k.size(), z.getCentreY() - h, z.getWidth() / (float) k.size() * .75f, h * 2);
        }
        if (const double u = ctx.p.apercu.place(); ici && u >= 0)
        {
            g.setColour (c::text);
            g.fillRect (z.getX() + (float) u * z.getWidth(), z.getY(), 1.0f, z.getHeight());
        }
    };
    liste.clic = [this] (int i, juce::Point<int>) { ecouter (i); };
    liste.porter = [this] (int i)
    {
        tenu = montres[(size_t) i];
        if (auto* d = juce::DragAndDropContainer::findParentDragContainerFor (this))
        {
            juce::Image im (juce::Image::ARGB, 180, 26, true);
            {
                juce::Graphics g (im);
                g.setColour (c::panel);
                g.fillRoundedRectangle (im.getBounds().toFloat(), m::corner);
                g.setColour (c::accent);
                g.drawRoundedRectangle (im.getBounds().toFloat().reduced (.5f), m::corner, 1.0f);
                g.setColour (c::text);
                g.setFont (droz::ui::body (13.0f));
                g.drawText (tenu.nom, im.getBounds().reduced (8, 0), juce::Justification::centredLeft, true);
            }
            ctx.p.apercu.jouer (nullptr, 1);
            d->startDragging (signe, &liste, juce::ScaledImage (im));
        }
    };
    vue.setViewedComponent (&liste, false);
    vue.setScrollBarsShown (true, false);
    vue.setScrollBarThickness (8);
    for (auto* x : std::initializer_list<juce::Component*> { &cherche, &gauche, &vue, &dossier, &ouvrir, &ferme })
        addAndMakeVisible (x);
    addChildComponent (vider);
    for (auto* x : { &dossier, &ouvrir })
        x->setWantsKeyboardFocus (false);
}

const Echantillon* Samples::porte (const juce::var& description) const { return description.toString() == signe ? &tenu : nullptr; }

void Samples::effacer (bool oui)
{
    setAlpha (oui ? 0.0f : 1.0f);
    setInterceptsMouseClicks (! oui, ! oui);
}

void Samples::visibilityChanged()
{
    if (isVisible())
    {
        relire();
        return startTimerHz (30);
    }
    stopTimer();
    joue = {};
    ctx.p.apercu.jouer (nullptr, 1);
}

juce::StringArray Samples::rayons() const
{
    juce::StringArray r { "Tous", fr ("Mon dossier") };
    for (const auto& s : tous)
        r.addIfNotAlreadyThere (s.famille);
    return r;
}
void Samples::choisir (const juce::String& f)
{
    rayon = f;
    vue.setViewPosition (0, 0);
    filtrer();
}
void Samples::relire()
{
    ctx.p.banque.relireDossier();
    tous = ctx.samples();
    filtrer();
}
void Samples::filtrer()
{
    if (! rayons().contains (rayon))
        rayon = "Tous";
    montres.clear();
    vider.setVisible (! cherche.isEmpty());
    const auto q = cherche.getText().trim();
    for (const auto& s : tous)
        if ((rayon == "Tous" || s.famille == rayon) && (q.isEmpty() || s.nom.containsIgnoreCase (q)))
            montres.push_back (s);
    resized();
    repaint();
}

void Samples::ecouter (int i)
{
    if (i < 0 || i >= (int) montres.size())
        return;
    const auto s = montres[(size_t) i];
    juce::String erreur;
    const bool arret = std::exchange (joue, s.cle()) == s.cle() && ctx.p.apercu.place() >= 0;
    const auto son = arret ? nullptr : ctx.p.banque.apercu (s, erreur);
    if (arret || son == nullptr)
        joue = {};
    if (erreur.isNotEmpty())
        ctx.dire (erreur);
    if (son != nullptr)
        ctx.p.ecoute.stopper();
    ctx.p.apercu.jouer (son, .7f);
    liste.repaint();
}

/** Une waveform par passage, celles que l'on voit d'abord : la fenetre s'ouvre tout de suite. */
void Samples::timerCallback()
{
    if (joue.isNotEmpty())
        liste.repaint();
    const int de = vue.getViewPositionY() / liste.haut, n = vue.getHeight() / liste.haut + 2;
    for (int i = de; i < juce::jmin (de + n, (int) montres.size()); ++i)
        if (ctx.p.banque.cretes (montres[(size_t) i], false).empty())
        {
            (void) ctx.p.banque.cretes (montres[(size_t) i], true);
            return liste.repaint (0, i * liste.haut, liste.getWidth(), liste.haut);
        }
}

void Samples::resized()
{
    auto r = getLocalBounds().reduced (m::gap);
    auto h = r.removeFromTop (m::row);
    h.removeFromLeft (150 + m::gap);
    ferme.setBounds (h.removeFromRight (m::row));
    h.removeFromRight (6);
    cherche.setBounds (h);
    vider.setBounds (h.removeFromRight (h.getHeight()).reduced (3));
    r.removeFromTop (8);
    auto bas = r.removeFromBottom (m::row);
    r.removeFromBottom (10);
    gauche.setBounds (r.removeFromLeft (150));
    r.removeFromLeft (m::gap);
    vue.setBounds (r);
    liste.setSize (r.getWidth() - 10, juce::jmax (1, (int) montres.size() * liste.haut));
    dossier.setBounds (bas.removeFromRight (180));
    bas.removeFromRight (6);
    ouvrir.setBounds (bas.removeFromRight (160));
}

void Samples::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (c::dim);
    g.drawRoundedRectangle (r.reduced (.5f), m::corner, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.drawText ("SAMPLES", getLocalBounds().reduced (m::gap).removeFromTop (m::row).withTrimmedLeft (8), juce::Justification::centredLeft, false);
    if (montres.empty())
    {
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (rayon == fr ("Mon dossier") && cherche.isEmpty() ? fr ("Range tes samples dans ") + Bibliotheque::dossierSamples().getFullPathName() + fr (", ou choisis un autre dossier en bas.") : fr ("Aucun sample de ce nom."),
                          vue.getBounds().reduced (20), juce::Justification::centred, 5);
    }
}
} // namespace transi::vue
