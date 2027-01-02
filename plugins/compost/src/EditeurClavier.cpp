// Interface de Compost : regler au clavier (etape EB, demande de Fx du 31/12/2026 : « un reglage aux fleches du clavier des
// parametres selectionnes »). Le dernier reglage clique est le reglage choisi, encadre d'un filet ; les fleches le font
// bouger d'un cran, avec Maj de dix ; Echap le lache. Espace lance la
// lecture de Live (droz/fenetre.h) ; toute autre touche va a l'hote.
#include "EditeurCommun.h"

#include <cmath>

void PluginEditor::construireClavier()
{
    contenu.setWantsKeyboardFocus (true);
    contenu.touche = [this] (const juce::KeyPress& k) { return toucheReglage (k); };
    contenu.dessus = [this] (juce::Graphics& g)
    {
        const auto* x = reglageChoisi.getComponent();
        if (x == nullptr || ! x->isShowing() || ! contenu.hasKeyboardFocus (true))
            return;
        g.setColour (c::text.withAlpha (0.55f));
        g.drawRoundedRectangle (contenu.getLocalArea (x, x->getLocalBounds()).toFloat().expanded (2.5f), m::corner + 2.0f, 1.0f);
    };
    // Un menu prend le clavier pour lui au clic : ici la page le garde, les fleches passent par le meme chemin pour tous.
    const std::function<void (juce::Component&)> parcourir = [&parcourir] (juce::Component& x)
    {
        if (auto* boite = dynamic_cast<juce::ComboBox*> (&x))
            boite->setWantsKeyboardFocus (false);
        for (auto* enfant : x.getChildren())
            parcourir (*enfant);
    };
    parcourir (contenu);
}

void PluginEditor::choisirReglage (juce::Component* clique)
{
    juce::Component* trouve = nullptr;
    for (auto* x = clique; x != nullptr && x != &contenu; x = x->getParentComponent())
    {
        if (dynamic_cast<Crans*> (x) != nullptr) // il contient un curseur : c'est lui le reglage
        {
            trouve = x;
            break;
        }
        if (trouve == nullptr && (dynamic_cast<juce::Slider*> (x) != nullptr || dynamic_cast<juce::ComboBox*> (x) != nullptr))
            trouve = x;
    }
    if (trouve != reglageChoisi.getComponent())
    {
        reglageChoisi = trouve;
        contenu.repaint();
    }
}

bool PluginEditor::toucheReglage (const juce::KeyPress& k)
{
    auto* x = reglageChoisi.getComponent();
    if (k == juce::KeyPress::escapeKey)
    {
        // Du plus recent au plus ancien : le panneau des presets, la case ouverte, le reglage choisi.
        if (banquePresets.isVisible())
            ouvrirBanquePresets (false);
        else if (selecteur.isVisible() && selecteur.keyPressed (k))
            return true;
        else if (x != nullptr)
            choisirReglage (nullptr);
        else
            return false;
        return true;
    }
    if (x == nullptr)
        return false;
    const auto mod = k.getModifiers();
    if (mod.isCtrlDown() || mod.isAltDown() || mod.isCommandDown() || ! x->isEnabled() || ! x->isVisible())
        return false;
    const int code = k.getKeyCode();
    const bool droite = code == juce::KeyPress::rightKey, gauche = code == juce::KeyPress::leftKey, haut = code == juce::KeyPress::upKey,
               bas = code == juce::KeyPress::downKey;
    if (! droite && ! gauche && ! haut && ! bas)
        return false;
    if (auto* boite = dynamic_cast<juce::ComboBox*> (x))
    {
        // Une liste se lit de haut en bas : bas, le suivant. Un article grise se saute.
        const int pas = droite || bas ? 1 : -1;
        int depart = boite->getSelectedItemIndex();
        if (depart < 0) // un texte hors liste : « Rondo (modifié) » part de Rondo, 93 % part du palier voisin
        {
            const auto texte = boite->getText();
            const int nombre = texte.getIntValue();
            for (int i = 0; i < boite->getNumItems() && depart < 0; ++i)
            {
                const auto article = boite->getItemText (i);
                if (article == texte.upToLastOccurrenceOf (" (", false, false))
                    depart = i;
                else if (nombre > 0 && article.getIntValue() >= nombre)
                    depart = pas > 0 ? i - 1 : i;
            }
            if (depart < 0 && nombre <= 0)
                return true;
        }
        for (int i = depart + pas; i >= 0 && i < boite->getNumItems(); i += pas)
            if (boite->isItemEnabled (boite->getItemId (i)))
            {
                boite->setSelectedItemIndex (i, juce::sendNotificationSync);
                break;
            }
        return true;
    }
    if (auto* crans = dynamic_cast<Crans*> (x))
    {
        const int pas = droite || (crans->enListe ? bas : haut) ? 1 : -1;
        const int i = juce::jlimit (0, juce::jmax (0, crans->options.size() - 1), crans->choisie() + pas);
        if (i != crans->choisie())
            crans->choisir (i);
        return true;
    }
    if (auto* s = dynamic_cast<juce::Slider*> (x))
    {
        // Un cran, ou un centieme de la course quand les crans sont plus fins ; Maj : dix fois plus, sur une course longue.
        const double course = s->getMaximum() - s->getMinimum(), cran = s->getInterval();
        double pas = juce::jmax (cran, course / 100.0);
        if (cran > 0.0)
            pas = std::ceil (pas / cran - 1.0e-6) * cran;
        if (cran > 0.0 && course / cran <= 200.0)
            pas = cran;
        if (mod.isShiftDown() && course / pas > 20.0)
            pas *= 10.0;
        const double v = juce::jlimit (s->getMinimum(), s->getMaximum(), s->getValue() + (droite || haut ? pas : -pas));
        if (! juce::approximatelyEqual (v, s->getValue()))
        {
            const juce::Slider::ScopedDragNotification geste (*s); // un geste complet : Live l'enregistre
            s->setValue (v, juce::sendNotificationSync);
        }
        return true;
    }
    return false;
}
