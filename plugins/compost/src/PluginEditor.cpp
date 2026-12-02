#include "PluginEditor.h"
#include "Savoir.h"

#include <cstring>

namespace
{
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;

juce::String utf8 (const char* texte) { return juce::String::fromUTF8 (texte); }
juce::String utf8 (const std::string& texte) { return juce::String::fromUTF8 (texte.c_str()); }

int valeur (const PluginProcessor& p, const char* id)
{
    return juce::roundToInt (p.apvts.getRawParameterValue (id)->load());
}

constexpr int suggestionsMax = 8; // en tete du selecteur

// Une probabilite en pourcentage entier ; une part non nulle qui s'arrondirait a 0 s'ecrit "< 1 %".
juce::String pourcent (double p)
{
    const int n = juce::roundToInt (p * 100.0);
    return (n == 0 && p > 0.0) ? juce::String ("< 1 %") : juce::String (n) + " %";
}
}

//==============================================================================
int Cycle::accordsDuCycle (const compost_plugin::Table& t) const
{
    // La longueur du cycle de la table affichee (pas le reglage courant : la table peut avoir du retard sur lui, ou
    // rester celle d'avant si la composition a echoue).
    return juce::jlimit (1, compost_plugin::accordsMax, t.accords > 0 ? t.accords : valeur (processor, "accords"));
}
bool Cycle::chef() const { return valeur (processor, "mode") == 0; }

const juce::String& Cycle::affiche (const compost_plugin::Table& t, int k)
{
    const int moderne = valeur (processor, "chiffrage");
    if (moderne != vusModerne || t.gamme != vusGamme || std::memcmp (vusChiffrages, t.chiffrages, sizeof (vusChiffrages)) != 0)
    {
        vusModerne = moderne;
        vusGamme = t.gamme;
        std::memcpy (vusChiffrages, t.chiffrages, sizeof (vusChiffrages));
        for (int i = 0; i < compost_plugin::casesMax; ++i)
        {
            const std::string classique (t.chiffrages[i], ::strnlen (t.chiffrages[i], compost_plugin::chiffrageMax));
            textes[i] = utf8 (compost_plugin::chiffrageAffiche (compost_plugin::baseEmbarquee(), t.gamme, classique, moderne == 1));
        }
    }
    return textes[juce::jlimit (0, compost_plugin::casesMax - 1, k)];
}

juce::Rectangle<float> Cycle::boite (int k, int cases) const
{
    const auto zone = getLocalBounds().toFloat().reduced (1.0f).reduced (static_cast<float> (m::gap));
    const float largeur = zone.getWidth() / static_cast<float> (juce::jmax (1, cases));
    return juce::Rectangle<float> (zone.getX() + largeur * static_cast<float> (k), zone.getY(), largeur, zone.getHeight())
        .reduced (3.0f, 0.0f);
}

int Cycle::caseSous (juce::Point<float> position) const
{
    const auto table = processor.tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return -1;
    for (int k = 0; k < table.cases; ++k)
        if (boite (k, table.cases).contains (position))
            return k % accordsDuCycle (table);
    return -1;
}

void Cycle::mouseMove (const juce::MouseEvent& e)
{
    const auto table = processor.tableVue();
    int k = -1;
    if (chef() && isEnabled())
        for (int i = 0; i < table.cases && i < compost_plugin::casesMax; ++i)
            if (boite (i, table.cases).contains (e.position))
                k = i;
    if (k != survolee)
    {
        survolee = k;
        setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void Cycle::mouseExit (const juce::MouseEvent&)
{
    survolee = -1;
    repaint();
}

void Cycle::mouseUp (const juce::MouseEvent& e)
{
    if (! chef() || ! isEnabled() || e.mouseWasDraggedSinceMouseDown())
        return;
    if (const int i = caseSous (e.position); i >= 0 && clic != nullptr)
        clic (i);
}

void Cycle::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    const auto table = processor.tableVue();
    const int caseJouee = processor.vuCase.load();
    const int role = valeur (processor, "role");
    const bool tous = valeur (processor, "sortie") == 1;
    const bool estChef = chef();

    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (estChef ? utf8 ("Le chef compose...") : utf8 ("Aucun chef dans ce processus : le pupitre se tait."),
                    area.reduced (static_cast<float> (m::gap)), juce::Justification::centred);
        return;
    }

    // Cases imposees : celles du chef (sur un pupitre, on ne les connait pas : rien n'est marque).
    const auto saisies = processor.casesSaisies();
    const int accords = accordsDuCycle (table);

    // Registre commun a toutes les cases : les points de chaque voix montent et descendent comme les notes.
    int bas = 127, haut = 0;
    for (int i = 0; i < table.cases; ++i)
        for (int v = 0; v < compost_plugin::voixTable; ++v)
        {
            bas = juce::jmin (bas, table.hauteurs[i][v]);
            haut = juce::jmax (haut, table.hauteurs[i][v]);
        }
    const float etendue = static_cast<float> (juce::jmax (12, haut - bas));

    for (int k = 0; k < table.cases; ++k)
    {
        auto b = boite (k, table.cases);
        const int indice = k % accords;
        const bool jouee = k == caseJouee;
        const bool imposee = estChef && saisies[static_cast<size_t> (indice)][0] != 0;

        g.setColour (c::background);
        g.fillRoundedRectangle (b, m::corner);
        if (jouee)
        {
            g.setColour (c::accent);
            g.drawRoundedRectangle (b.reduced (1.0f), m::corner, m::stroke);
        }
        else if (indice == ouverte && estChef)
        {
            g.setColour (c::text);
            g.drawRoundedRectangle (b.reduced (0.5f), m::corner, 1.0f);
        }
        else if (k == survolee && estChef)
        {
            g.setColour (c::dim);
            g.drawRoundedRectangle (b.reduced (0.5f), m::corner, 1.0f);
        }

        // En haut : le chiffrage ; dessous, fixee (carre plein : reglee ici) ou libre (tiree par la graine).
        auto titre = b.removeFromTop (30.0f);
        g.setColour (jouee ? c::accent : c::text);
        g.setFont (droz::ui::body (17.0f));
        g.drawFittedText (affiche (table, k), titre.toNearestInt().withTrimmedTop (6), juce::Justification::centred, 1);

        auto marque = b.removeFromTop (14.0f);
        if (estChef && b.getWidth() < 48.0f)
        {
            // Case etroite (16 cases a la taille minimale) : le carre seul, ou rien pour une case libre.
            if (imposee)
            {
                g.setColour (c::accent);
                g.fillRect (marque.withSizeKeepingCentre (6.0f, 6.0f));
            }
        }
        else if (estChef)
        {
            g.setFont (droz::ui::caps (9.0f));
            const auto texte = droz::ui::upper (imposee ? utf8 ("fixée") : utf8 ("libre"));
            const float l = juce::GlyphArrangement::getStringWidth (droz::ui::caps (9.0f), texte) + (imposee ? 10.0f : 0.0f);
            auto ligne = marque.withSizeKeepingCentre (l, 10.0f);
            if (imposee)
            {
                g.setColour (c::accent);
                g.fillRect (ligne.removeFromLeft (6.0f).withSizeKeepingCentre (6.0f, 6.0f));
                ligne.removeFromLeft (4.0f);
            }
            g.setColour (c::dim);
            g.drawText (texte, ligne, juce::Justification::centredLeft, false);
        }

        // En bas : le numero de la case dans le cycle.
        auto pied = b.removeFromBottom (18.0f);
        g.setColour (c::line);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (juce::String (indice + 1), pied, juce::Justification::centred, false);

        // Les quatre voix en points, la basse en bas ; celles du role joue en clair, les autres en sourdine.
        auto points = b.reduced (8.0f, 10.0f);
        for (int v = 0; v < compost_plugin::voixTable; ++v)
        {
            const bool duRole = tous || (v == 0 ? role == PluginProcessor::roleBasse : role == PluginProcessor::roleAccords);
            const float y = points.getBottom() - points.getHeight() * static_cast<float> (table.hauteurs[k][v] - bas) / etendue;
            const float r = v == 0 ? 5.0f : 4.0f;
            g.setColour (duRole ? (jouee ? c::accent : c::text) : c::line);
            g.fillEllipse (points.getCentreX() - r, y - r, 2.0f * r, 2.0f * r);
        }
    }
}

//==============================================================================
Selecteur::Selecteur (PluginProcessor& p) : processor (p)
{
    setWantsKeyboardFocus (true);

    fixer.setButtonText ("Fixer");
    fixer.setTooltip (utf8 ("Impose le chiffrage tapé à gauche, lu dans l'écriture affichée (réglage Chiffrage) : en classique, "
                            "VII = sol majeur en la mineur et bVII = VII abaissé ; en moderne, bVII = sol majeur en la mineur. "
                            "Champ vide : libère la case."));
    fixer.onClick = [this] { choisir (saisie.getText(), true); };

    fermerBouton.setButtonText ("Fermer");
    fermerBouton.setTooltip (utf8 ("Ferme le sélecteur sans rien changer (Échap)."));
    fermerBouton.onClick = [this] { fermer(); };

    saisie.setTooltip (utf8 ("Chiffrage dans l'écriture affichée (réglage Chiffrage) ; l'autre écriture sert si celle-ci ne se lit pas. Entrée : fixer."));
    saisie.setTextToShowWhenEmpty (utf8 ("chiffrage"), c::dim);
    saisie.setFont (droz::ui::body (13.0f));
    saisie.onReturnKey = [this] { choisir (saisie.getText(), true); };
    saisie.onEscapeKey = [this] { fermer(); };

    for (auto* b : { &fixer, &fermerBouton })
        addAndMakeVisible (b);
    addAndMakeVisible (saisie);
}

Selecteur::~Selecteur()
{
    stopTimer();
    calcul.removeAllJobs (true, 5000);
}

void Selecteur::ouvrir (int i)
{
    caseOuverte = i;
    message.clear();
    saisie.clear();
    recues = false;
    suggestions = {};

    compost_plugin::Reglages r;
    processor.reglagesDuChef (r);
    actuel = utf8 (r.chiffrage (i));
    const auto table = processor.tableVue();
    joue = i < table.cases ? utf8 (table.chiffrages[i]) : juce::String();
    duMode = compost_plugin::accordsDuModeDe (compost_plugin::baseEmbarquee(), r);
    emprunts = compost_plugin::empruntsDe (compost_plugin::baseEmbarquee(), r);

    // Les suggestions : hors du fil de message (jusqu'a 0,5 s). Le resultat est depose dans le courrier et releve par
    // la minuterie ; une reponse d'une ouverture plus ancienne est ignoree.
    const int g = ++generation;
    calcul.removeAllJobs (false, 0); // un calcul d'une ouverture plus ancienne, pas encore commence, ne sert plus
    auto boite = courrier;
    auto& proc = processor;
    calcul.addJob ([boite, g, &proc, i]
    {
        auto s = proc.suggestions (i);
        const juce::ScopedLock verrou (boite->verrou);
        boite->generation = g;
        boite->suggestions = std::move (s);
    });
    startTimerHz (20);

    reconstruire (true);
    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
}

void Selecteur::fermer()
{
    ++generation;
    stopTimer();
    caseOuverte = -1;
    setVisible (false);
    if (surFermeture != nullptr)
        surFermeture();
}

bool Selecteur::relever()
{
    if (recues)
        return true;
    std::optional<compost::Suggestions> s;
    {
        const juce::ScopedLock verrou (courrier->verrou);
        if (courrier->generation == generation && courrier->suggestions.has_value())
            s = std::move (courrier->suggestions);
        courrier->suggestions.reset();
    }
    if (! s.has_value())
        return false;
    stopTimer();
    suggestions = std::move (*s);
    recues = true;
    reconstruire (false);
    return true;
}

void Selecteur::choisir (const juce::String& chiffrage, bool tape)
{
    if (caseOuverte < 0)
        return;
    // Recliquer l'accord deja fixe a cette case la libere (retour de Fx du 2026-12-02 : pas de bouton dedie).
    const bool liberer = ! tape && actuel.isNotEmpty() && chiffrage == actuel;
    juce::String erreur;
    if (processor.saisirCase (caseOuverte, liberer ? juce::String() : chiffrage, erreur, tape))
    {
        fermer();
        return;
    }
    message = erreur;
    repaint();
}

juce::String Selecteur::afficher (const juce::String& classique) const
{
    return utf8 (compost_plugin::chiffrageAffiche (compost_plugin::baseEmbarquee(), valeur (processor, "gamme"),
                                                   classique.toStdString(), valeur (processor, "chiffrage") == 1));
}

Selecteur::Choix& Selecteur::ajouter (std::vector<Choix>& liste, const juce::String& chiffrage, const juce::String& aide)
{
    Choix choix;
    choix.chiffrage = chiffrage;
    choix.affiche = afficher (chiffrage);
    choix.bouton = std::make_unique<juce::TextButton>();
    // Le texte du bouton passe en capitales dans l'habillage : le chiffrage, lui, garde sa casse (iv n'est pas IV).
    // On le dessine donc par-dessus, dans paint ; le bouton garde le cadre, le survol, l'etat allume.
    choix.bouton->setButtonText ({});
    const bool fixe = chiffrage == actuel && actuel.isNotEmpty();
    choix.bouton->setTooltip (fixe ? utf8 ("Fixé à cette case. Clic : libère la case (rendue à la graine).") : aide);
    choix.bouton->setClickingTogglesState (false);
    choix.bouton->setToggleState (fixe, juce::dontSendNotification);
    choix.bouton->onClick = [this, chiffrage] { choisir (chiffrage); };
    addAndMakeVisible (*choix.bouton);
    liste.push_back (std::move (choix));
    return liste.back();
}

void Selecteur::reconstruire (bool tout)
{
    // A l'arrivee des suggestions, seule leur rangee est refaite : les boutons du mode et des emprunts restent en
    // place (un clic commence pendant le calcul n'est pas perdu), on met seulement a jour leur etat.
    enTete.clear();
    if (tout)
    {
        mode.clear();
        ailleurs.clear();
    }
    if (caseOuverte < 0)
        return;

    const bool erreur = recues && ! suggestions.erreur.empty();

    // Les suggestions du moteur, les plus probables d'abord.
    if (recues && ! erreur)
        for (const auto& s : suggestions.accords)
        {
            if (static_cast<int> (enTete.size()) >= suggestionsMax)
                break;
            juce::String aide;
            aide << utf8 ("Probabilité à cette case dans le style : ") << pourcent (s.probabilite)
                 << " (" << juce::String (s.information, 1) << " bit)";
            if (! s.fonctions.empty())
            {
                aide << utf8 (". Fonction : ");
                for (size_t f = 0; f < s.fonctions.size(); ++f)
                    aide << (f > 0 ? ", " : "") << utf8 (s.fonctions[f]);
            }
            aide << utf8 (". Clic : fixe la case.");
            ajouter (enTete, utf8 (s.chiffrage), aide).probabilite = s.probabilite;
        }

    // Les accords du mode, a place fixe (ordre des degres) : on les retrouve toujours au meme endroit. Ceux que le
    // moteur ne peut pas poser a cette case (voisine identique, garde) sont grises.
    for (size_t k = 0; k < duMode.size(); ++k)
    {
        const auto chiffrage = utf8 (duMode[k]);
        double p = -1.0;
        for (const auto& s : suggestions.accords)
            if (utf8 (s.chiffrage) == chiffrage)
                p = s.probabilite;
        juce::String aide;
        if (! recues || erreur)
            aide << utf8 ("Accord du mode. Clic : fixe la case.");
        else if (p >= 0.0)
            aide << utf8 ("Accord du mode, ") << pourcent (p) << utf8 (" à cette case. Clic : fixe la case.");
        else
            aide << utf8 ("Accord du mode que le moteur ne pose pas à cette case (même accord qu'une voisine fixée, ou impossible ici).");
        if (tout)
            ajouter (mode, chiffrage, aide);
        auto& bouton = *mode[k].bouton;
        if (! bouton.getToggleState())
            bouton.setTooltip (aide);
        bouton.setEnabled (bouton.getToggleState() || ! recues || erreur || p >= 0.0); // l'accord fixe reste cliquable : il libere
    }

    if (tout)
    {
        // Accord fixe absent des listes (tape a la main : "V7/ii", ou un quatre sons en triades) : il entre en tete des
        // emprunts, allume, pour qu'un clic le libere.
        bool present = false;
        for (const auto& x : duMode)
            present = present || utf8 (x) == actuel;
        for (const auto& e : emprunts)
            present = present || utf8 (e.chiffrage) == actuel;
        if (actuel.isNotEmpty() && ! present)
            ajouter (ailleurs, actuel, {});
    }
    if (tout)
        for (const auto& e : emprunts)
            ajouter (ailleurs, utf8 (e.chiffrage),
                 utf8 ("Hors du mode : ") + utf8 (e.origine) + utf8 (". Clic : impose cet accord à la case (le moteur garde la conduite des voix)."));

    resized();
    repaint();
}

void Selecteur::placer (std::vector<Choix>& liste, juce::Rectangle<int>& zone, int largeur)
{
    // Rangees de boutons ; a la taille minimale, ce qui ne tient plus en hauteur est cache (reste la saisie), jamais
    // ecrase.
    auto ligne = zone.removeFromTop (juce::jmin (m::row, zone.getHeight()));
    for (auto& choix : liste)
    {
        if (ligne.getWidth() < largeur)
        {
            zone.removeFromTop (juce::jmin (4, zone.getHeight()));
            ligne = zone.removeFromTop (juce::jmin (m::row, zone.getHeight()));
        }
        const bool tient = ligne.getHeight() == m::row;
        choix.bouton->setVisible (tient);
        choix.bouton->setBounds (ligne.removeFromLeft (largeur));
        ligne.removeFromLeft (4);
    }
}

void Selecteur::resized()
{
    auto zone = getLocalBounds().reduced (m::gap);
    titre = zone.removeFromTop (18);
    zone.removeFromTop (6);

    auto bas = zone.removeFromBottom (m::row);
    fermerBouton.setBounds (bas.removeFromRight (84));
    bas.removeFromRight (m::gap);
    saisie.setBounds (bas.removeFromLeft (120));
    bas.removeFromLeft (4);
    fixer.setBounds (bas.removeFromLeft (64));
    bas.removeFromLeft (m::gap);
    zoneMessage = bas;
    zone.removeFromBottom (m::gap);

    // Suggestions : une rangee de cartes, chiffrage, puis la barre de probabilite et le pourcentage dessous.
    libelleEnTete = zone.removeFromTop (14);
    zoneEnTete = zone.removeFromTop (m::row + 18);
    {
        auto ligne = zoneEnTete.withHeight (m::row);
        const int largeur = juce::jmin (96, (ligne.getWidth() - (suggestionsMax - 1) * 6) / suggestionsMax);
        for (auto& choix : enTete)
        {
            choix.bouton->setBounds (ligne.removeFromLeft (largeur));
            ligne.removeFromLeft (6);
        }
    }
    zone.removeFromTop (8);

    libelleMode = zone.removeFromTop (14);
    zoneMode = zone;
    placer (mode, zone, 56);
    zoneMode = zoneMode.withBottom (zone.getY());
    zone.removeFromTop (8);

    libelleEmprunts = zone.removeFromTop (14);
    zoneEmprunts = zone;
    placer (ailleurs, zone, 64);
}

void Selecteur::paint (juce::Graphics& g)
{
    const auto fond = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (fond, m::corner);
    g.setColour (c::line);
    g.drawRoundedRectangle (fond.reduced (0.5f), m::corner, 1.0f);

    juce::String t;
    t << droz::ui::upper (utf8 ("Case ")) << juce::String (caseOuverte + 1);
    g.setColour (c::text);
    g.setFont (droz::ui::caps (10.0f));
    g.drawText (t, titre, juce::Justification::centredLeft);
    juce::String detail;
    if (actuel.isNotEmpty())
        detail << utf8 ("fixée : ") << afficher (actuel) << utf8 (" (recliquer l'accord allumé la libère)");
    else
        detail << utf8 ("libre, tirée par la graine") << (joue.isNotEmpty() ? utf8 (" : ") + afficher (joue) : juce::String());
    g.setColour (c::dim);
    g.setFont (droz::ui::body (13.0f));
    g.drawText (detail, titre.withTrimmedLeft (72), juce::Justification::centredLeft);

    const auto libelle = [&g] (juce::Rectangle<int> zone, const char* texte)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (utf8 (texte)), zone, juce::Justification::centredLeft);
    };
    libelle (libelleEnTete, "Suggestions du moteur");
    libelle (libelleMode, "Accords du mode");
    libelle (libelleEmprunts, "Emprunts");

    if (! recues)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (utf8 ("Le moteur classe les accords de cette case..."), zoneEnTete.withHeight (m::row),
                    juce::Justification::centredLeft);
    }
    else if (! suggestions.erreur.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (utf8 ("Pas de suggestion : ") + utf8 (suggestions.erreur), zoneEnTete, juce::Justification::centredLeft, 2);
    }

    for (const auto& choix : enTete)
    {
        // Barre de probabilite sous la carte : piste grise, part en orange, pourcentage a droite.
        auto barre = choix.bouton->getBounds().withY (choix.bouton->getBottom() + 4).withHeight (14);
        auto texte = barre.removeFromRight (34);
        const auto piste = barre.toFloat().withSizeKeepingCentre ((float) barre.getWidth(), m::stroke);
        g.setColour (c::line);
        g.fillRect (piste);
        g.setColour (c::accent);
        g.fillRect (piste.withWidth (piste.getWidth() * (float) juce::jlimit (0.0, 1.0, choix.probabilite)));
        g.setColour (c::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (pourcent (choix.probabilite), texte, juce::Justification::centredRight);
    }
    const bool caches = std::any_of (ailleurs.begin(), ailleurs.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); });
    if (caches)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (utf8 ("Agrandir la fenêtre pour tout voir, ou taper le chiffrage en bas."), libelleEmprunts.withTrimmedLeft (80),
                    juce::Justification::centredLeft);
    }
    if (ailleurs.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (utf8 ("Aucun emprunt pour cette gamme."), zoneEmprunts.withHeight (m::row), juce::Justification::centredLeft);
    }

    if (message.isNotEmpty())
    {
        g.setColour (c::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (message, zoneMessage, juce::Justification::centredLeft, 2);
    }
}

void Selecteur::paintOverChildren (juce::Graphics& g)
{
    // Le chiffrage de chaque bouton, en gardant sa casse ; le bouton allume (case fixee ici) est plein orange.
    const auto ecrire = [&g] (const Choix& choix)
    {
        const auto& b = *choix.bouton;
        const float alpha = b.isEnabled() ? 1.0f : 0.35f;
        g.setColour ((b.getToggleState() ? c::background : c::text).withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (choix.affiche, b.getBounds().reduced (4, 0), juce::Justification::centred, 1);
    };

    for (const auto* liste : { &enTete, &mode, &ailleurs })
        for (const auto& choix : *liste)
            if (choix.bouton->isVisible())
                ecrire (choix);
}

bool Selecteur::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        fermer();
        return true;
    }
    return false;
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      cycle (p),
      selecteur (p)
{
    const auto menu = [&] (juce::ComboBox& boite, const char* id, const char* libelle, const char* aide)
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
            boite.addItemList (choix->choices, 1);
        else if (auto* entier = dynamic_cast<juce::AudioParameterInt*> (p.apvts.getParameter (id)))
            for (int v = entier->getRange().getStart(); v <= entier->getRange().getEnd(); ++v)
                boite.addItem (juce::String (v), v - entier->getRange().getStart() + 1);
        boite.setTooltip (utf8 (aide));
        addAndMakeVisible (boite);
        attachesMenus.push_back (std::make_unique<AttacheMenu> (p.apvts, id, boite));
        libelles.push_back ({ utf8 (libelle), &boite, {} });
    };
    const auto curseur = [&] (juce::Slider& s, const char* id, const char* libelle, const char* aide, int largeurTexte)
    {
        s.setTextBoxStyle (s.getTextBoxPosition(), false, largeurTexte, m::row);
        s.setTooltip (utf8 (aide));
        addAndMakeVisible (s);
        attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, id, s)); // double-clic : valeur par defaut
        libelles.push_back ({ utf8 (libelle), &s, {} });
    };

    // Bande : l'instance, puis les reglages du chef.
    menu (mode, "mode", "Mode", "Chef : compose la progression et l'impose. Pupitre : joue la partie de son rôle. Défaut : Chef.");
    menu (role, "role", "Rôle", "Accords : les trois voix du haut. Basse : la voix grave. Défaut : Accords.");
    menu (tonique, "tonique", "Tonique", "Transpose la progression. Défaut : La.");
    {
        // Gamme : modes d'eglise du plus clair au plus sombre, puis les autres par familles, sous un intitule chacune.
        const auto noms = PluginProcessor::nomsDesModes();
        for (int e = 0; e < compost_plugin::nbEntreesModes; ++e)
        {
            const auto& entree = compost_plugin::ordreDesModes[e];
            if (entree.intitule != nullptr)
                gamme.addSectionHeading (utf8 (entree.intitule));
            else if (const int rang = compost_plugin::rangDuMode (entree.mode); rang >= 0)
                gamme.addItem (noms[rang], rang + 1);
        }
        gamme.setTooltip (utf8 ("Le mode : les accords sont ceux de la gamme. Modes d'église du plus clair (Lydien) au plus sombre "
                                "(Locrien), puis les autres par familles. Défaut : Eolien (mineur naturel)."));
        addAndMakeVisible (gamme);
        attacheGamme = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("gamme"),
            [this] (float v) { gamme.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        gamme.onChange = [this]
        {
            if (const int id = gamme.getSelectedId(); id > 0 && attacheGamme != nullptr)
                attacheGamme->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheGamme->sendInitialUpdate();
        libelles.push_back ({ utf8 ("Gamme"), &gamme, {} });
    }
    menu (style, "style", "Style", "Les enchaînements probables. Seul Rock/Pop/Folk a des tables mesurées. Défaut : Rock/Pop/Folk.");
    curseur (surprise, "surprise", "Surprise",
             "0 : la progression la plus probable ; 0,5 : le style tel qu'il est mesuré ; 1 : tout à égalité. Double-clic : 0,5.", 40);
    curseur (graine, "graine", "Graine",
             "Une progression par valeur (0 à 9999), automatisable et mappable dans Live. Double-clic : 0.", 44);

    nouvelle.setButtonText ("Nouvelle");
    nouvelle.setTooltip (utf8 ("Tire une autre graine : une autre progression, mêmes réglages."));
    nouvelle.onClick = [this] { nouvelleGraine(); };
    addAndMakeVisible (nouvelle);

    for (int k = 0; k < PluginProcessor::nbEmplacements; ++k)
    {
        auto& b = emplacements[k];
        b.setButtonText (juce::String (k + 1));
        b.setTooltip (utf8 ("Emplacement ") + juce::String (k + 1)
                      + utf8 (" : les réglages du chef et les cases fixées y sont rangés. Automatisable (paramètre Emplacement)."));
        b.onClick = [this, k] { choisirEmplacement (k); };
        addAndMakeVisible (b);
    }
    libelles.push_back ({ utf8 ("Emplacement"), &emplacements[0], {} });

    addAndMakeVisible (cycle);
    cycle.setTooltip (utf8 ("Le cycle : un accord par case, les quatre voix en points (basse en bas). Clic sur une case : choisir son accord."));
    cycle.clic = [this] (int i) { ouvrirSelecteur (i); };

    // Cadre secondaire.
    menu (accords, "accords", "Accords", "Longueur du cycle, de 2 à 8 accords. Défaut : 4.");
    menu (sons, "sons", "Sons", "Triades ou accords de quatre sons. Défaut : Triades.");
    menu (rythme, "rythme", "Rythme", "Un ou deux accords par mesure. Défaut : un.");
    menu (texture, "texture", "Texture",
          "Indépendantes : les voix évitent quintes et octaves parallèles, conduite classique. Fusion : elles peuvent bouger "
          "ensemble, pads et power chords. Défaut : Indépendantes.");
    menu (sortie, "sortie", "Sortie", "Son rôle : les voix du rôle seulement. Les quatre voix : basse canal 1, accords canal 2. Défaut : Son rôle.");
    curseur (temoin, "temoin", "Témoin", "Niveau du petit son interne, pour entendre sans synthé. Double-clic : 0 (muet).", 48);
    temoin.setTextValueSuffix (" %");
    menu (chiffrage, "chiffrage", "Chiffrage",
          "Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporté à la gamme majeure de la "
          "tonique (bVII, IM7, Vsus4). Affichage seulement. Défaut : Classique.");
    menu (communes, "communes", "Notes communes",
          "Une note commune à deux accords voisins. Tenues : elle continue sans être rejouée. Rejouées : elle repart à "
          "chaque accord (piano, guitare). Vaut pour cette piste et ses clips. Défaut : Tenues.");

    const auto preparerClip = [this] (BoutonClip& bouton, int roleDuClip, const char* texte, const char* aide)
    {
        bouton.setButtonText (utf8 (texte));
        bouton.setTooltip (utf8 (aide));
        bouton.tirer = [this, &bouton, roleDuClip]
        {
            const auto fichier = processor.ecrireClip (roleDuClip);
            if (fichier.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, &bouton);
        };
        addAndMakeVisible (bouton);
    };
    preparerClip (clipBasse, PluginProcessor::roleBasse, "Glisser la basse",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la basse en clip (voix grave, accords tenus).");
    preparerClip (clipAccords, PluginProcessor::roleAccords, "Glisser les accords",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle des accords en clip (trois voix du haut, accords tenus).");

    // Le selecteur s'ouvre par-dessus le cycle et le cadre ; cache au depart.
    addChildComponent (selecteur);
    selecteur.surFermeture = [this]
    {
        cycle.ouverte = -1;
        cycle.repaint();
    };

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md, Interface).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (largeurMin, hauteurMin, 1600, 1200);
    setSize (juce::jmax (largeurMin, width), juce::jmax (hauteurMin, height));
    ready = true;

    dernierEtat = etat();
    griser();
    startTimerHz (10);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PluginEditor::ouvrirSelecteur (int indice)
{
    if (valeur (processor, "mode") != 0)
        return;
    cycle.ouverte = indice;
    selecteur.ouvrir (indice);
    cycle.repaint();
}

void PluginEditor::nouvelleGraine()
{
    auto* param = processor.apvts.getParameter ("graine");
    const int avant = valeur (processor, "graine");
    // Le hasard de l'interface choisit seulement la graine : le rendu, lui, reste deterministe (meme graine, memes notes).
    int suivante = juce::Random::getSystemRandom().nextInt (9999);
    if (suivante >= avant)
        ++suivante; // de 0 a 9999, jamais la meme
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (suivante)));
    param->endChangeGesture();
}

void PluginEditor::choisirEmplacement (int k)
{
    auto* param = processor.apvts.getParameter ("emplacement");
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (k + 1)));
    param->endChangeGesture();
}

void PluginEditor::griser()
{
    // Sur un pupitre, les reglages du chef sont ignores : on les grise (le role, la sortie, le temoin et les clips
    // restent, ils sont propres a la piste).
    const bool chef = valeur (processor, "mode") == 0;
    for (juce::Component* c : std::initializer_list<juce::Component*> { &tonique, &gamme, &style, &surprise, &graine, &nouvelle,
                                                                       &accords, &sons, &rythme, &texture })
        c->setEnabled (chef);
    for (auto& b : emplacements)
        b.setEnabled (chef);
    if (! chef && selecteur.isVisible())
        selecteur.fermer();
    dernierChef = chef;
    repaint();
}

juce::String PluginEditor::etat() const
{
    const auto& commun = partage();
    const int instances = commun.instances.load();
    const int chefs = commun.chefs.load();
    const bool chef = valeur (processor, "mode") == 0;

    juce::String texte;
    if (chef)
        texte << "Chef : " << juce::String (juce::jmax (0, instances - juce::jmax (1, chefs))) << " pupitre(s) vu(s)";
    else if (processor.vuChefPresent.load())
        texte << utf8 ("Pupitre : suit le chef (réglages du chef grisés)");
    else
        texte << utf8 ("Pupitre : AUCUN chef vu dans ce processus, silence");
    if (chefs > 1)
        texte << " - attention, " << juce::String (chefs) << utf8 (" chefs : les pupitres suivent le premier déclaré");

    // Le chef : le message si la derniere composition a echoue (la table d'avant reste).
    if (chef)
    {
        const auto erreur = processor.chef().erreur();
        if (! erreur.empty())
            texte << utf8 (" - composition impossible : ") << utf8 (erreur);
    }

    if (processor.vuLecture.load())
        texte << " - " << juce::String (processor.vuBpm.load(), 1) << " BPM";
    else
        texte << utf8 (" - à l'arrêt : lance la lecture du DAW");
    return texte;
}

void PluginEditor::timerCallback()
{
    const int courant = processor.emplacementCourant();
    for (int k = 0; k < PluginProcessor::nbEmplacements; ++k)
        emplacements[k].setToggleState (k == courant, juce::dontSendNotification);

    if ((valeur (processor, "mode") == 0) != dernierChef)
        griser();

    // Selecteur ouvert : si la gamme, les sons, la longueur du cycle, la tonique ou l'emplacement changent (geste,
    // automation, preset), ce qu'il propose ne vaut plus : on le rouvre sur la meme case si elle est encore dans le
    // cycle, sinon on le ferme.
    const juce::String empreinte = juce::String (valeur (processor, "gamme")) + "/" + juce::String (valeur (processor, "sons"))
                                   + "/" + juce::String (valeur (processor, "accords")) + "/" + juce::String (valeur (processor, "tonique"))
                                   + "/" + juce::String (courant) + "/" + juce::String (valeur (processor, "chiffrage"));
    if (empreinte != derniereEmpreinte)
    {
        derniereEmpreinte = empreinte;
        if (selecteur.isVisible())
        {
            const int i = selecteur.indice();
            if (i >= 0 && i < valeur (processor, "accords"))
                ouvrirSelecteur (i);
            else
                selecteur.fermer();
        }
    }

    const auto nouveau = etat();
    if (nouveau != dernierEtat)
    {
        dernierEtat = nouveau;
        repaint();
    }
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);

    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Compost", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, dernierEtat);

    droz::ui::drawPanel (g, cadre, utf8 ("Cycle et sortie"));

    // Filet entre l'instance (mode, role) et les reglages du chef.
    g.setColour (c::line);
    g.fillRect (juce::Rectangle<int> (mode.getRight() + m::gap, bande.getY(), 1, bande.getHeight()));

    g.setFont (droz::ui::caps (9.0f));
    for (const auto& l : libelles)
    {
        g.setColour (c::dim.withMultipliedAlpha (l.controle->isEnabled() ? 1.0f : 0.35f));
        g.drawText (droz::ui::upper (l.texte), l.zone, juce::Justification::centredLeft);
    }
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    const auto libelleDe = [this] (juce::Component* controle) -> juce::Rectangle<int>&
    {
        for (auto& l : libelles)
            if (l.controle == controle)
                return l.zone;
        jassertfalse;
        return libelles.front().zone;
    };
    // Une colonne : libelle au-dessus, controle dessous.
    const auto colonne = [&] (juce::Rectangle<int>& ligne, int largeur, juce::Component* controle)
    {
        auto col = ligne.removeFromLeft (largeur);
        ligne.removeFromLeft (m::gap);
        libelleDe (controle) = col.removeFromTop (14);
        controle->setBounds (col.removeFromTop (m::row));
        return col;
    };

    // Bande : a gauche l'instance (mode, puis role, l'un sous l'autre), un filet, puis les reglages du chef sur deux
    // rangees : tonique, gamme, style, surprise ; graine et Nouvelle, emplacements.
    bande = area.removeFromTop (2 * (14 + m::row) + m::gap);
    {
        auto dessus = bande.withWidth (132);
        auto dessous = dessus.withTrimmedTop (14 + m::row + m::gap);
        colonne (dessus, dessus.getWidth(), &mode);
        colonne (dessous, dessous.getWidth(), &role);
    }
    auto haut = bande.withHeight (14 + m::row).withTrimmedLeft (132 + 2 * m::gap + 1);
    const int souple = haut.getWidth() - 72 - 3 * m::gap;
    colonne (haut, 72, &tonique);
    colonne (haut, souple * 36 / 100, &gamme);
    colonne (haut, souple * 30 / 100, &style);
    colonne (haut, haut.getWidth(), &surprise);

    // Seconde rangee, sous les reglages du chef : graine et Nouvelle (sous tonique et gamme), emplacements (sous style
    // et surprise).
    const int y2 = bande.getY() + 14 + m::row + m::gap;
    {
        auto col = juce::Rectangle<int> (tonique.getX(), y2, gamme.getRight() - tonique.getX(), 14 + m::row);
        libelleDe (&graine) = col.removeFromTop (14);
        auto ligne = col.removeFromTop (m::row);
        nouvelle.setBounds (ligne.removeFromRight (88));
        ligne.removeFromRight (m::gap);
        graine.setBounds (ligne);
    }
    {
        auto col = juce::Rectangle<int> (style.getX(), y2, bande.getRight() - style.getX(), 14 + m::row);
        libelleDe (&emplacements[0]) = col.removeFromTop (14);
        auto ligne = col.removeFromTop (m::row);
        const int n = PluginProcessor::nbEmplacements;
        const int largeur = juce::jmin (32, (ligne.getWidth() - (n - 1) * 4) / n);
        for (auto& b : emplacements)
        {
            b.setBounds (ligne.removeFromLeft (largeur));
            ligne.removeFromLeft (4);
        }
    }

    area.removeFromTop (m::gap);

    // Cadre secondaire en bas : accords, sons, rythme, texture, sortie, temoin ; puis les deux clips.
    cadre = area.removeFromBottom (m::gap + 18 + 14 + m::row + m::gap + 14 + m::row + m::gap);
    auto interieur = cadre.reduced (m::gap);
    interieur.removeFromTop (18);
    auto ligne = interieur.removeFromTop (14 + m::row);
    const int l = (ligne.getWidth() - 5 * m::gap) / 6;
    colonne (ligne, l * 2 / 3, &accords);
    colonne (ligne, l, &sons);
    colonne (ligne, l * 7 / 6, &rythme);
    colonne (ligne, l * 7 / 6, &texture);
    colonne (ligne, l, &sortie);
    colonne (ligne, ligne.getWidth(), &temoin);
    interieur.removeFromTop (m::gap);
    // Seconde rangee : les deux clips a gauche (alignes sur les menus), l'ecriture et les notes communes a droite.
    auto rangee = interieur.removeFromTop (14 + m::row);
    auto clips = rangee.withTrimmedTop (14);
    clipBasse.setBounds (clips.removeFromLeft (168));
    clips.removeFromLeft (m::gap);
    clipAccords.setBounds (clips.removeFromLeft (168));
    rangee.removeFromLeft (clipAccords.getRight() - rangee.getX() + 2 * m::gap);
    const int moitie = (rangee.getWidth() - m::gap) / 2;
    colonne (rangee, moitie, &chiffrage);
    colonne (rangee, rangee.getWidth(), &communes);

    area.removeFromBottom (m::gap);
    cycle.setBounds (area);

    // Le selecteur couvre le cycle et le cadre secondaire (il s'ouvre sur place).
    selecteur.setBounds (area.withBottom (cadre.getBottom()));
}
