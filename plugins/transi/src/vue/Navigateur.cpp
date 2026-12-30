#include "Navigateur.h"

namespace transi::vue
{
// ---------------------------------------------------------------- un nom
Saisie::Saisie()
{
    texte.setInputRestrictions (60);
    texte.setFont (droz::ui::body (15.0f));
    texte.onReturnKey = [this] { valider(); };
    texte.onEscapeKey = [this] { setVisible (false); };
    oui.onClick = [this] { valider(); };
    non.onClick = [this] { setVisible (false); };
    oui.setTooltip (fr ("Garder ce nom (Entrée)"));
    non.setTooltip (fr ("Ne rien changer (Échap)"));
    addAndMakeVisible (texte);
    addAndMakeVisible (oui);
    addAndMakeVisible (non);
}
void Saisie::demander (const juce::String& t, const juce::String& depart, std::function<juce::String (const juce::String&)> f)
{
    titre = t;
    erreur = {};
    suite = std::move (f);
    texte.setText (depart, false);
    setVisible (true);
    toFront (false);
    texte.selectAll();
    texte.grabKeyboardFocus();
    repaint();
}
void Saisie::valider()
{
    const auto n = Bibliotheque::nomDeFichier (texte.getText());
    erreur = n.isEmpty() ? fr ("Donne un nom.") : suite != nullptr ? suite (n) : juce::String();
    if (erreur.isEmpty())
        setVisible (false);
    repaint();
}
void Saisie::resized()
{
    auto r = cadre().reduced (m::margin).withTrimmedTop (26);
    texte.setBounds (r.removeFromTop (m::row + 4));
    auto b = r.removeFromBottom (m::row);
    oui.setBounds (b.removeFromRight (90));
    b.removeFromRight (6);
    non.setBounds (b.removeFromRight (90));
}
void Saisie::paint (juce::Graphics& g)
{
    g.fillAll (c::background.withAlpha (.7f));
    g.setColour (c::panel);
    g.fillRoundedRectangle (cadre().toFloat(), m::corner);
    g.setColour (c::line);
    g.drawRoundedRectangle (cadre().toFloat().reduced (.5f), m::corner, 1.0f);
    auto r = cadre().reduced (m::margin);
    g.setColour (c::text);
    g.setFont (droz::ui::body (15.0f));
    g.drawText (titre, r.removeFromTop (22), juce::Justification::centredLeft, true);
    g.setColour (c::accent);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (erreur, r.removeFromBottom (m::row).withTrimmedRight (192), juce::Justification::centredLeft, true);
}

// ---------------------------------------------------------------- listes
void peindreLigne (juce::Graphics& g, juce::Rectangle<int> r, bool ici, bool survol)
{
    if (! ici && ! survol)
        return;
    g.setColour (ici ? c::line : c::line.withMultipliedAlpha (.5f));
    g.fillRoundedRectangle (r.toFloat().reduced (0, 1), m::corner);
}
void Lignes::mouseDrag (const juce::MouseEvent& e)
{
    const int i = e.getMouseDownY() / haut;
    if (porter != nullptr && i < combien() && e.getDistanceFromDragStart() > 6 && ! std::exchange (parti, true))
        porter (i);
}
void Lignes::paint (juce::Graphics& g)
{
    const auto z = g.getClipBounds();
    for (int i = juce::jmax (0, z.getY() / haut); i < combien() && i * haut < z.getBottom(); ++i)
        dessiner (g, { 0, i * haut, getWidth(), haut }, i, i == survol);
}
void Lignes::mouseUp (const juce::MouseEvent& e)
{
    if (const int i = e.y / haut; getLocalBounds().contains (e.getPosition()) && i < combien() && ! e.mouseWasDraggedSinceMouseDown())
        clic (i, e.getPosition());
}

static void dessinerEtoile (juce::Graphics& g, juce::Rectangle<float> r, bool pleine, juce::Colour coul)
{
    juce::Path p;
    p.addStar (r.getCentre(), 5, r.getWidth() * .21f, r.getWidth() * .5f);
    g.setColour (coul);
    pleine ? g.fillPath (p) : g.strokePath (p, juce::PathStrokeType (1.1f));
}

Navigateur::Navigateur (Contexte& contexte) : ctx (contexte)
{
    cherche.setTextToShowWhenEmpty ("Chercher", c::dim);
    cherche.setTooltip (fr ("Cherche dans tous les noms de la catégorie choisie"));
    cherche.onTextChange = [this] { filtrer(); };
    cherche.onEscapeKey = [this] { cherche.clear(); filtrer(); ctx.editeur.grabKeyboardFocus(); };
    nom.setTextToShowWhenEmpty ("Nom du preset", c::dim);
    nom.setInputRestrictions (60);
    nom.setTooltip (fr ("Le nom sous lequel enregistrer, ou renommer"));
    nom.onReturnKey = [this] { enregistrer(); };
    for (auto* t : { &cherche, &nom })
        t->setFont (droz::ui::body (14.0f));
    categorie.addItemList (Bibliotheque::categories(), 1);
    categorie.setSelectedId (Bibliotheque::categories().size(), juce::dontSendNotification);
    categorie.setTooltip (fr ("La catégorie où il sera rangé"));
    garder.setTooltip (fr ("Garder ce qui joue maintenant, avec ses samples, dans un fichier à toi"));
    garder.onClick = [this] { enregistrer(); };
    renomme.setTooltip (fr ("Donner ce nom et cette catégorie au preset choisi. Ceux d'usine ne changent pas."));
    renomme.onClick = [this] { renommer(); };
    efface.setTooltip (fr ("Mettre le preset choisi à la corbeille"));
    efface.onClick = [this] { supprimer(); };
    exporte.setTooltip (fr ("Écrire ce qui joue dans un fichier à envoyer. Pour en recevoir un : le déposer sur la fenêtre."));
    exporte.onClick = [this] { exporter(); };
    dossier.setTooltip ("Ouvrir le dossier des presets");
    dossier.onClick = [] { const auto d = Bibliotheque::dossierPresets(); d.createDirectory(); d.startAsProcess(); };
    ferme.setTooltip (fr ("Fermer (Échap)"));
    ferme.onClick = [this] { ctx.vue.navigateur = false; setVisible (false); };

    gauche.combien = [this] { return rayons().size(); };
    gauche.dessiner = [this] (juce::Graphics& g, juce::Rectangle<int> r, int i, bool survol)
    {
        const auto q = rayons()[i];
        const bool ici = q == rayon;
        peindreLigne (g, r, ici, survol);
        g.setFont (droz::ui::body (14.0f));
        g.setColour (ici ? c::accent : c::text);
        g.drawText (q, r.reduced (8, 0), juce::Justification::centredLeft, true);
        g.setColour (c::dim);
        g.drawText (juce::String (compter (q)), r.reduced (8, 0), juce::Justification::centredRight, false);
    };
    gauche.clic = [this] (int i, juce::Point<int>) { choisir (rayons()[i]); };
    liste.combien = [this] { return (int) montres.size(); };
    liste.dessiner = [this] (juce::Graphics& g, juce::Rectangle<int> r, int i, bool survol)
    {
        const auto& f = montres[(size_t) i];
        const auto* k = courant();
        const bool ici = k != nullptr && *k == f, etoile = ctx.p.bibliotheque.etoile (f);
        peindreLigne (g, r, ici, survol);
        if (etoile || survol)
            dessinerEtoile (g, r.removeFromLeft (26).toFloat().withSizeKeepingCentre (13, 13), etoile, etoile ? c::accent : c::dim);
        else
            r.removeFromLeft (26);
        g.setFont (droz::ui::body (14.0f));
        g.setColour (ici ? c::accent : c::text);
        g.drawText (f.nom, r.withTrimmedRight (120), juce::Justification::centredLeft, true);
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText ((f.usine < 0 ? fr ("à moi") : juce::String()) + (rayon == f.categorie ? juce::String() : (f.usine < 0 ? ", " : "") + f.categorie), r.removeFromRight (150).withTrimmedRight (10), juce::Justification::centredRight, true);
    };
    liste.clic = [this] (int i, juce::Point<int> o)
    {
        const auto f = montres[(size_t) i];
        if (o.x < 26)
        {
            ctx.p.bibliotheque.etoiler (f);
            return filtrer();
        }
        charger (f);
    };
    vue.setViewedComponent (&liste, false);
    vue.setScrollBarsShown (true, false);
    vue.setScrollBarThickness (8);
    for (auto* x : std::initializer_list<juce::Component*> { &cherche, &gauche, &vue, &nom, &categorie, &garder, &renomme, &efface, &exporte, &dossier, &ferme })
        addAndMakeVisible (x);
    for (auto* x : std::initializer_list<juce::Component*> { &categorie, &garder, &renomme, &efface, &exporte, &dossier, &ferme })
        x->setWantsKeyboardFocus (false);
    relire();
}

juce::StringArray Navigateur::rayons() const
{
    juce::StringArray r { "Tous", juce::String ("Favoris") };
    r.addArray (Bibliotheque::categories());
    return r;
}
static bool dedans (const Bibliotheque::Fiche& f, const juce::String& rayon, const Bibliotheque& b)
{
    return rayon == "Tous" || (rayon == juce::String ("Favoris") ? b.etoile (f) : f.categorie == rayon);
}
int Navigateur::compter (const juce::String& r) const
{
    return (int) std::count_if (tous.begin(), tous.end(), [&] (const auto& f) { return dedans (f, r, ctx.p.bibliotheque); });
}
void Navigateur::choisir (const juce::String& r)
{
    rayon = r;
    vue.setViewPosition (0, 0);
    filtrer();
}
void Navigateur::relire()
{
    ctx.p.bibliotheque.relire();
    tous = ctx.p.bibliotheque.presets();
    filtrer();
}
void Navigateur::filtrer()
{
    montres.clear();
    const auto q = cherche.getText().trim();
    for (const auto& f : tous)
        if (dedans (f, rayon, ctx.p.bibliotheque) && (q.isEmpty() || f.nom.containsIgnoreCase (q)))
            montres.push_back (f);
    resized();
    repaint();
}
const Bibliotheque::Fiche* Navigateur::courant() const
{
    const auto n = ctx.e().preset.upToLastOccurrenceOf (" *", false, false);
    const Bibliotheque::Fiche* parNom = nullptr;
    int combien = 0;
    for (const auto& f : tous)
        if (f.nom == n)
        {
            if (f.cle() == ctx.vue.preset)
                return &f;
            parNom = &f;
            ++combien;
        }
    return combien == 1 ? parNom : nullptr; // deux du meme nom : plutot aucun que le mauvais
}
void Navigateur::charge (const Bibliotheque::Fiche& f)
{
    nom.setText (f.nom, false);
    categorie.setText (f.categorie, juce::dontSendNotification);
    aConfirmer = {};
    resized();
    repaint();
}
void Navigateur::voisin (int d)
{
    if (montres.empty())
        return;
    const auto* k = courant();
    int i = d > 0 ? -1 : (int) montres.size();
    for (int j = 0; k != nullptr && j < (int) montres.size(); ++j)
        if (montres[(size_t) j] == *k)
            i = j;
    const auto f = montres[(size_t) ((i + d + (int) montres.size()) % (int) montres.size())];
    charger (f);
    repaint();
}

void Navigateur::apres (const juce::String& erreur, const juce::String& dit)
{
    aConfirmer = {};
    relire();
    ctx.dire (erreur.isEmpty() ? dit : erreur);
}
void Navigateur::enregistrer()
{
    const auto n = Bibliotheque::nomDeFichier (nom.getText());
    if (n.isEmpty())
    {
        nom.grabKeyboardFocus();
        return ctx.dire (fr ("Donne un nom au preset."));
    }
    const auto f = Bibliotheque::fichierPour (n, categorie.getText());
    if (f.exists() && aConfirmer != "garder" + f.getFullPathName())
    {
        aConfirmer = "garder" + f.getFullPathName();
        resized();
        return ctx.dire (n + fr (" existe déjà dans ") + categorie.getText() + fr (" : clique encore pour le remplacer."));
    }
    const bool ok = Bibliotheque::ecrirePreset (f, ctx.e(), n, categorie.getText(), ctx.p.banque);
    if (ok)
    {
        ctx.vue.preset = Bibliotheque::Fiche { n, categorie.getText(), -1, f }.cle();
        ctx.p.montrer ([&n] (Etat& e) { e.preset = n; });
        ctx.suite();
    }
    apres (ok ? juce::String() : fr ("Écriture impossible dans ") + f.getParentDirectory().getFullPathName(), n + fr (" enregistré."));
}
void Navigateur::renommer()
{
    const auto* k = courant();
    if (k == nullptr || k->usine >= 0)
        return ctx.dire (fr ("Choisis d'abord un preset à toi : ceux d'usine gardent leur nom."));
    const auto f = *k;
    const auto n = Bibliotheque::nomDeFichier (nom.getText());
    const auto erreur = ctx.p.bibliotheque.deplacer (f, n, categorie.getText());
    if (erreur.isEmpty())
    {
        const bool retouche = ctx.e().preset.endsWithChar ('*');
        ctx.vue.preset = Bibliotheque::Fiche { n, categorie.getText(), -1, {} }.cle();
        ctx.p.montrer ([&] (Etat& e) { e.preset = n + (retouche ? " *" : ""); });
        ctx.suite();
    }
    apres (erreur, fr ("Renommé."));
}
void Navigateur::supprimer()
{
    const auto* k = courant();
    if (k == nullptr || k->usine >= 0)
        return ctx.dire (fr ("Choisis d'abord un preset à toi : ceux d'usine restent."));
    const auto f = *k;
    if (aConfirmer != "effacer" + f.cle())
    {
        aConfirmer = "effacer" + f.cle();
        resized();
        return ctx.dire (fr ("Clique encore pour mettre ") + f.nom + " (" + f.categorie + fr (") à la corbeille."));
    }
    apres (ctx.p.bibliotheque.supprimer (f), f.nom + fr (" est à la corbeille. Le son en cours reste."));
}

void Navigateur::resized()
{
    garder.setButtonText (aConfirmer.startsWith ("garder") ? "Remplacer ?" : "Enregistrer");
    efface.setButtonText (aConfirmer.startsWith ("effacer") ? "Vraiment ?" : "Supprimer");
    auto r = getLocalBounds().reduced (m::gap);
    auto h = r.removeFromTop (m::row);
    h.removeFromLeft (150 + m::gap);
    ferme.setBounds (h.removeFromRight (m::row));
    h.removeFromRight (6);
    cherche.setBounds (h);
    r.removeFromTop (8);
    auto bas = r.removeFromBottom (2 * m::row + 6);
    r.removeFromBottom (10);
    gauche.setBounds (r.removeFromLeft (150));
    r.removeFromLeft (m::gap);
    vue.setBounds (r);
    liste.setSize (r.getWidth() - 10, juce::jmax (1, (int) montres.size() * liste.haut));
    auto a = bas.removeFromTop (m::row);
    bas.removeFromTop (6);
    garder.setBounds (a.removeFromRight (120));
    a.removeFromRight (6);
    categorie.setBounds (a.removeFromRight (150));
    a.removeFromRight (6);
    nom.setBounds (a);
    for (auto* b : { &exporte, &dossier, &efface, &renomme })
    {
        b->setBounds (bas.removeFromRight (100));
        bas.removeFromRight (6);
    }
}
void Navigateur::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (c::dim);
    g.drawRoundedRectangle (r.reduced (.5f), m::corner, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (c::dim);
    g.drawText ("PRESETS", getLocalBounds().reduced (m::gap).removeFromTop (m::row).withTrimmedLeft (8), juce::Justification::centredLeft, false);
    if (montres.empty())
    {
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (rayon == "User" ? fr ("Tes presets arrivent ici : donne un nom en bas, puis Enregistrer.") : rayon == juce::String ("Favoris") ? fr ("Clique sur l'étoile devant un preset pour le retrouver ici.") : fr ("Aucun preset de ce nom."),
                          vue.getBounds().reduced (20), juce::Justification::centred, 3);
    }
}
} // namespace transi::vue
