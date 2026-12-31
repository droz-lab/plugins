// Interface de Compost : le panneau des presets (etape EB).
#include "BanquePresets.h"
#include "EditeurCommun.h"

#include <algorithm>
#include <numeric>

namespace
{
constexpr int lColonne = 188, ecart = 10, marge = 22, hLigne = 23, hTitre = 26, lignesMiensVues = 3, hPied = 52;
}

BanquePresets::BanquePresets()
{
    sauver.setButtonText (utf8 ("Sauver…"));
    sauver.setTooltip (utf8 ("Garde les réglages du moment dans un preset à toi (un fichier .compost)."));
    renommer.setButtonText (utf8 ("Renommer…"));
    renommer.setTooltip (utf8 ("Renomme ton preset en cours."));
    dossier.setButtonText (utf8 ("Dossier"));
    dossier.setTooltip (utf8 ("Ouvre le dossier de tes presets : copie les fichiers pour les partager."));
    int id = 1;
    for (auto* b : { &sauver, &renommer, &dossier })
    {
        b->onClick = [this, id] { if (choisir) choisir (id); };
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (*b);
        ++id;
    }
    setWantsKeyboardFocus (true);
}

void BanquePresets::montrer (Liste l)
{
    donnees = std::move (l);
    survolee = -1;
    disposer();
    repaint();
}

void BanquePresets::disposer()
{
    const int avant = visee >= 0 && visee < static_cast<int> (cases.size()) ? cases[static_cast<size_t> (visee)].article.id : 0;
    cases.clear();
    cadres.assign (donnees.groupes.size(), {});

    // La famille la plus fournie au centre sur deux colonnes, puis une a gauche, une a droite, en s'eloignant.
    std::vector<int> tri (donnees.groupes.size());
    std::iota (tri.begin(), tri.end(), 0);
    std::stable_sort (tri.begin(), tri.end(), [this] (int a, int b)
                      { return donnees.groupes[static_cast<size_t> (a)].articles.size() > donnees.groupes[static_cast<size_t> (b)].articles.size(); });
    std::vector<int> ordre;
    for (size_t k = 0; k < tri.size(); ++k)
        ordre.insert (k % 2 == 1 ? ordre.begin() : ordre.end(), tri[k]);
    const int nbColonnes = donnees.groupes.empty() ? 4 : static_cast<int> (donnees.groupes.size()) + 1;
    largeur = 2 * marge + nbColonnes * lColonne + (nbColonnes - 1) * ecart;

    int x = marge, bas = marge;
    const int haut = donnees.titre.isEmpty() ? 14 : 38;
    for (const int k : ordre)
    {
        const auto& g = donnees.groupes[static_cast<size_t> (k)];
        const int colonnes = k == tri.front() ? 2 : 1;
        const int n = static_cast<int> (g.articles.size()), parColonne = (n + colonnes - 1) / colonnes;
        const int l = colonnes * lColonne + (colonnes - 1) * ecart;
        for (int i = 0; i < n; ++i)
            cases.push_back ({ g.articles[static_cast<size_t> (i)],
                               { x + (i / parColonne) * (lColonne + ecart), haut + hTitre + (i % parColonne) * hLigne, lColonne, hLigne } });
        cadres[static_cast<size_t> (k)] = { x, haut, l, hTitre + parColonne * hLigne };
        bas = juce::jmax (bas, cadres[static_cast<size_t> (k)].getBottom());
        x += l + ecart;
    }

    for (auto* b : { &sauver, &renommer, &dossier })
        b->setVisible (donnees.avecMiens);
    yMiens = yPied = 0;
    if (donnees.avecMiens)
    {
        yMiens = donnees.groupes.empty() ? 14 : bas + 14;
        const int n = static_cast<int> (donnees.miens.size());
        lignesMiens = (n + nbColonnes - 1) / nbColonnes;
        premiereLigne = juce::jlimit (0, juce::jmax (0, lignesMiens - lignesMiensVues), premiereLigne);
        const int vues = juce::jlimit (1, lignesMiensVues, lignesMiens);
        for (int i = premiereLigne * nbColonnes; i < juce::jmin (n, (premiereLigne + vues) * nbColonnes); ++i)
        {
            // Une ligne incomplete se centre.
            const int ligne = i / nbColonnes, surLaLigne = juce::jmin (nbColonnes, n - ligne * nbColonnes);
            const int l = surLaLigne * lColonne + (surLaLigne - 1) * ecart;
            cases.push_back ({ donnees.miens[static_cast<size_t> (i)],
                               { (largeur - l) / 2 + (i % nbColonnes) * (lColonne + ecart), yMiens + hTitre + (ligne - premiereLigne) * hLigne, lColonne, hLigne } });
        }
        bas = yMiens + hTitre + vues * hLigne;
    }
    yPied = bas + 10;
    hauteur = donnees.avecMiens ? yPied + hPied : yPied + 24;
    renommer.setEnabled (donnees.renommable);

    visee = -1;
    for (int i = 0; i < static_cast<int> (cases.size()); ++i)
        if (avant != 0 && cases[static_cast<size_t> (i)].article.id == avant)
            visee = i;
    resized();
}

void BanquePresets::resized()
{
    constexpr int l = 96;
    int x = (largeur - 3 * l - 2 * ecart) / 2;
    for (auto* b : { &sauver, &renommer, &dossier })
    {
        b->setBounds (x, yPied, l, m::row);
        x += l + ecart;
    }
}

juce::Rectangle<int> BanquePresets::zoneDe (int id) const
{
    for (const auto& x : cases)
        if (x.article.id == id)
            return x.zone;
    return {};
}

int BanquePresets::caseA (juce::Point<int> p) const
{
    for (size_t i = 0; i < cases.size(); ++i)
        if (cases[i].zone.contains (p))
            return static_cast<int> (i);
    return -1;
}

void BanquePresets::paint (juce::Graphics& g)
{
    const auto zone = getLocalBounds().toFloat();
    g.setColour (c::background.withAlpha (0.6f));
    g.fillRoundedRectangle (zone, m::corner);
    g.setColour (c::panel);
    g.fillRoundedRectangle (zone.reduced (2.0f), m::corner);
    g.setColour (c::contour);
    g.drawRoundedRectangle (zone.reduced (2.5f), m::corner, 1.0f);

    if (donnees.titre.isNotEmpty())
    {
        g.setColour (c::text);
        g.setFont (droz::ui::body (15.0f));
        g.drawText (donnees.titre, getLocalBounds().withY (12).withHeight (20), juce::Justification::centred, true);
    }
    const auto entete = [&g] (const juce::String& nom, juce::Rectangle<int> r)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText (droz::ui::libelle (nom), r.withHeight (hTitre - 6), juce::Justification::centred, true);
        g.setColour (c::line);
        g.fillRect (r.getX(), r.getY() + hTitre - 5, r.getWidth(), 1);
    };
    for (size_t k = 0; k < cadres.size(); ++k)
        entete (donnees.groupes[k].nom, cadres[k]);
    if (donnees.avecMiens)
    {
        auto nom = utf8 ("Mes presets");
        if (lignesMiens > lignesMiensVues)
            nom << utf8 (" (molette : la suite)");
        entete (nom, { marge, yMiens, largeur - 2 * marge, hTitre });
        if (donnees.miens.empty())
        {
            g.setColour (c::dim);
            g.setFont (droz::ui::body (13.0f));
            g.drawText (utf8 ("Aucun pour l'instant : Sauver garde ce que tu entends."), 0, yMiens + hTitre, largeur, hLigne, juce::Justification::centred, true);
        }
    }
    for (int i = 0; i < static_cast<int> (cases.size()); ++i)
    {
        const auto& x = cases[static_cast<size_t> (i)];
        const auto r = x.zone.toFloat().reduced (0.0f, 1.0f);
        const float alpha = x.article.actif ? 1.0f : 0.35f;
        if (x.article.coche || (i == survolee && x.article.actif))
        {
            g.setColour (x.article.coche ? c::choix : c::line);
            g.fillRoundedRectangle (r, m::corner);
        }
        if (i == visee)
        {
            g.setColour (c::text.withAlpha (0.7f));
            g.drawRoundedRectangle (r.reduced (0.5f), m::corner, 1.0f);
        }
        auto texte = x.zone.reduced (8, 0);
        g.setFont (droz::ui::body (13.0f));
        g.setColour ((x.article.coche ? c::surChoix : c::dim).withMultipliedAlpha (alpha));
        if (x.article.detail.isNotEmpty())
        {
            const int l = juce::roundToInt (std::ceil (juce::GlyphArrangement::getStringWidth (droz::ui::body (13.0f), x.article.detail)));
            g.drawText (x.article.detail, texte.removeFromRight (l + 1), juce::Justification::centredRight, false);
            texte.removeFromRight (6);
        }
        g.setColour ((x.article.coche ? c::surChoix : c::text).withMultipliedAlpha (alpha));
        g.drawText (x.article.nom, texte, juce::Justification::centredLeft, true);
    }
    g.setColour (c::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (utf8 ("Clic : pose le preset, le panneau reste ouvert. Double-clic : pose et ferme. Flèches et Entrée : au clavier."),
                0, hauteur - 24, largeur, 16, juce::Justification::centred, true);
}

void BanquePresets::mouseMove (const juce::MouseEvent& e)
{
    if (const int i = caseA (e.getPosition()); i != survolee)
    {
        survolee = i;
        repaint();
    }
}

void BanquePresets::mouseExit (const juce::MouseEvent&)
{
    survolee = -1;
    repaint();
}

void BanquePresets::mouseUp (const juce::MouseEvent& e)
{
    const int i = caseA (e.getPosition());
    if (i < 0 || i != caseA (e.getMouseDownPosition()) || ! cases[static_cast<size_t> (i)].article.actif || e.getNumberOfClicks() > 1)
        return;
    visee = i;
    if (choisir)
        choisir (cases[static_cast<size_t> (i)].article.id); // peut remontrer la liste : plus rien a lire apres
}

void BanquePresets::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (caseA (e.getPosition()) >= 0 && fermer)
        fermer(); // le premier clic a deja pose le preset
}

void BanquePresets::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! donnees.avecMiens || e.y < yMiens || lignesMiens <= lignesMiensVues || juce::approximatelyEqual (w.deltaY, 0.0f))
        return;
    premiereLigne += w.deltaY > 0.0f ? -1 : 1;
    disposer();
    repaint();
}

bool BanquePresets::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        if (fermer)
            fermer();
        return true;
    }
    if (k.getModifiers().isAnyModifierKeyDown() || cases.empty())
        return false;
    if (k == juce::KeyPress::returnKey)
    {
        if (visee < 0 || ! cases[static_cast<size_t> (visee)].article.actif)
            return false;
        if (choisir)
            choisir (cases[static_cast<size_t> (visee)].article.id);
        return true;
    }
    const int dx = k == juce::KeyPress::rightKey ? 1 : (k == juce::KeyPress::leftKey ? -1 : 0);
    const int dy = k == juce::KeyPress::downKey ? 1 : (k == juce::KeyPress::upKey ? -1 : 0);
    if (dx == 0 && dy == 0)
        return false;
    if (visee < 0) // le depart : le preset en cours, sinon le premier
    {
        visee = 0;
        for (int i = static_cast<int> (cases.size()); --i >= 0;)
            if (cases[static_cast<size_t> (i)].article.coche)
                visee = i;
        repaint();
        return true;
    }
    // La case la plus proche dans la direction demandee ; s'ecarter de l'axe compte double.
    const auto ici = cases[static_cast<size_t> (visee)].zone.getCentre();
    int mieux = -1, cout = 0;
    for (int i = 0; i < static_cast<int> (cases.size()); ++i)
    {
        const auto d = cases[static_cast<size_t> (i)].zone.getCentre() - ici;
        const int avance = dx != 0 ? d.x * dx : d.y * dy, cote = std::abs (dx != 0 ? d.y : d.x);
        if (avance <= 0)
            continue;
        if (const int prix = avance + 2 * cote; mieux < 0 || prix < cout)
        {
            mieux = i;
            cout = prix;
        }
    }
    if (dy != 0 && donnees.avecMiens && lignesMiens > lignesMiensVues && ici.y >= yMiens && (mieux < 0 || cases[static_cast<size_t> (mieux)].zone.getY() < yMiens)
        && premiereLigne + dy >= 0 && premiereLigne + dy <= lignesMiens - lignesMiensVues)
    {
        // Au bord des presets de l'utilisateur : ils defilent, la case visee garde sa place a l'ecran.
        premiereLigne += dy;
        disposer();
        visee = -1;
        for (int i = 0; i < static_cast<int> (cases.size()); ++i)
        {
            const auto centre = cases[static_cast<size_t> (i)].zone.getCentre();
            if (centre.y == ici.y && (visee < 0 || std::abs (centre.x - ici.x) < std::abs (cases[static_cast<size_t> (visee)].zone.getCentreX() - ici.x)))
                visee = i;
        }
    }
    else if (mieux >= 0)
        visee = mieux;
    repaint();
    return true;
}

juce::String BanquePresets::getTooltip() { return survolee >= 0 && survolee < static_cast<int> (cases.size()) ? cases[static_cast<size_t> (survolee)].article.aide : juce::String(); }
