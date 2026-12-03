#include "PluginEditor.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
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

Cycle::Geometrie Cycle::geometrie (const compost_plugin::Table& t) const
{
    namespace pt = compost_plugin::portee;
    Geometrie g;
    g.zone = getLocalBounds().toFloat().reduced (1.0f).reduced (static_cast<float> (m::gap), static_cast<float> (m::gap) * 0.5f);
    // De haut en bas dans chaque case : chiffrage (30), fixee ou libre (14), la portee, le numero (16).
    const auto portee = g.zone.withTrimmedTop (44.0f).withTrimmedBottom (16.0f);
    g.interligne = juce::jlimit (4.5f, 14.0f, portee.getHeight() / pt::interlignesSysteme);
    g.yDoCentral = portee.getCentreY();
    const int cases = juce::jlimit (1, compost_plugin::casesMax, t.cases);
    const int quintes = t.orthographiee ? t.quintes : 0;
    // La largeur borne aussi l'interligne : on resserre la portee (jusqu'a 6 pixels) pour garder les noms des notes ;
    // en deca (16 cases dans une fenetre etroite), les noms se cachent et l'info-bulle de la case les donne.
    for (int passe = 0; passe < 2; ++passe)
    {
        g.xCases = g.zone.getX() + pt::largeurDebut (quintes, g.interligne);
        g.largeurCase = (g.zone.getRight() - g.xCases) / static_cast<float> (cases);
        const float pourNoms = pt::interligneMax (g.largeurCase, true);
        if (pourNoms < g.interligne)
            g.interligne = juce::jmax (juce::jmin (6.0f, g.interligne), pourNoms);
    }
    g.xCases = g.zone.getX() + pt::largeurDebut (quintes, g.interligne);
    g.largeurCase = (g.zone.getRight() - g.xCases) / static_cast<float> (cases);
    g.noms = g.largeurCase >= pt::largeurAccord (g.interligne, true);
    return g;
}

float Cycle::xAccord (int k, const Geometrie& g) const
{
    // Tetes un peu a gauche du centre quand les noms suivent : l'ensemble tete et noms reste centre dans la case.
    return g.xCases + g.largeurCase * (static_cast<float> (k) + 0.5f) + (g.noms ? -g.interligne * 1.6f : 0.0f);
}

juce::Rectangle<float> Cycle::boite (int k, const Geometrie& g) const
{
    return juce::Rectangle<float> (g.xCases + g.largeurCase * static_cast<float> (k), g.zone.getY(), g.largeurCase, g.zone.getHeight())
        .reduced (3.0f, 0.0f);
}

int Cycle::caseSous (juce::Point<float> position) const
{
    const auto table = processor.tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return -1;
    const auto g = geometrie (table);
    for (int k = 0; k < table.cases; ++k)
        if (boite (k, g).contains (position))
            return k % accordsDuCycle (table);
    return -1;
}

juce::String Cycle::aideDeCase (int k)
{
    const auto table = processor.tableVue();
    if (k < 0 || k >= table.cases || k >= compost_plugin::casesMax)
        return utf8 ("Le cycle : un accord par case, les quatre voix sur la portée. Clic sur une case : l'entendre et choisir son accord ; clic sur une note : l'entendre seule.");
    juce::String t;
    t << utf8 ("Case ") << juce::String (k % accordsDuCycle (table) + 1) << " : " << affiche (table, k);
    if (table.orthographiee)
    {
        static const char* voix[compost_plugin::voixTable] = { "basse", "t\xc3\xa9nor", "alto", "soprano" };
        t << ". ";
        for (int v = compost_plugin::voixTable - 1; v >= 0; --v)
            t << utf8 (voix[v]) << " " << compost_plugin::portee::nom (table.lettres[k][v], table.alterations[k][v])
              << juce::String (table.octaves[k][v] - 1) << (v > 0 ? ", " : "");
        t << utf8 (" (octaves à la française : La3 = 440 Hz)");
    }
    if (chef())
        t << utf8 (". Clic : l'entendre et choisir son accord ; clic sur une note : l'entendre seule.");
    return t;
}

void Cycle::mouseMove (const juce::MouseEvent& e)
{
    const auto table = processor.tableVue();
    int k = -1;
    if (table.cases > 0 && table.cases <= compost_plugin::casesMax)
    {
        const auto g = geometrie (table);
        for (int i = 0; i < table.cases; ++i)
            if (boite (i, g).contains (e.position))
                k = i;
    }
    if (k != survolee)
    {
        survolee = k;
        setTooltip (aideDeCase (k));
        setMouseCursor (k >= 0 && chef() && isEnabled() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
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
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    // Clic sur une tete de note : on entend cette note seule (rien d'autre). Clic ailleurs dans une case : on entend
    // son accord (chef comme pupitre), puis, sur un chef, le selecteur s'ouvre.
    const auto table = processor.tableVue();
    if (table.cases > 0 && table.cases <= compost_plugin::casesMax)
    {
        const auto g = geometrie (table);
        const auto modele = compost_plugin::portee::modeleDe (table);
        const compost_plugin::portee::Mise mise { g.interligne, g.yDoCentral };
        for (int k = 0; k < table.cases; ++k)
        {
            if (! boite (k, g).contains (e.position))
                continue;
            if (modele.valide)
                if (const int v = compost_plugin::portee::voixSous (e.position, xAccord (k, g), mise, modele.accords[static_cast<size_t> (k)]);
                    v >= 0)
                {
                    processor.ecouterNote (v, table.hauteurs[k][v]);
                    return;
                }
            processor.ecouter (table.hauteurs[k]);
        }
    }
    if (! chef() || ! isEnabled())
        return;
    if (const int i = caseSous (e.position); i >= 0 && clic != nullptr)
        clic (i);
}

void Cycle::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    namespace pt = compost_plugin::portee;
    const auto table = processor.tableVue();
    const int caseJouee = processor.vuCase.load();
    const int role = valeur (processor, "partie");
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
    const auto geo = geometrie (table);
    const pt::Mise mise { geo.interligne, geo.yDoCentral };
    const auto modele = pt::modeleDe (table);

    // Fonds des cases, chiffrage, marque, numero.
    for (int k = 0; k < table.cases; ++k)
    {
        auto b = boite (k, geo);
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

        auto titre = b.removeFromTop (30.0f);
        g.setColour (jouee ? c::accent : c::text);
        g.setFont (droz::ui::body (17.0f));
        g.drawFittedText (affiche (table, k), titre.toNearestInt().withTrimmedTop (6), juce::Justification::centred, 1);

        auto marque = b.removeFromTop (14.0f);
        if (estChef && b.getWidth() < 48.0f)
        {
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

        g.setColour (c::line);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (juce::String (indice + 1), b.removeFromBottom (16.0f), juce::Justification::centred, false);
    }

    if (! modele.valide)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (utf8 ("Portée indisponible pour cette composition (orthographe des notes impossible)."), juce::Rectangle<float> (geo.xCases, mise.y (2, false), geo.zone.getRight() - geo.xCases, 20.0f),
                    juce::Justification::centred, false);
        return;
    }

    // Le systeme : lignes continues sous toutes les cases, cles et armature au debut, barre a chaque fin de mesure.
    const auto matiere = c::dim.withMultipliedAlpha (0.6f);
    pt::dessinerLignes (g, geo.zone.getX(), geo.zone.getRight(), mise, matiere);
    pt::dessinerDebut (g, geo.zone.getX(), mise, modele.quintes, c::dim);
    for (int k = 0; k < table.cases; ++k)
        if ((k + 1) % modele.accordsParMesure == 0 || k + 1 == table.cases)
            pt::dessinerBarre (g, geo.xCases + geo.largeurCase * static_cast<float> (k + 1) - (k + 1 == table.cases ? 1.0f : 0.0f),
                               mise, matiere);

    // Etape P : une piste Melodie montre sa ligne sur la portee du haut, les accords passent en gris, sans leurs noms
    // (la place va aux notes de la melodie).
    const bool voirMelodie = ! tous && role == PluginProcessor::roleMelodie;
    const auto melodie = voirMelodie ? pt::modeleMelodie (table) : pt::ModeleMelodie {};
    auto geoAccords = geo;
    if (melodie.valide)
        geoAccords.noms = false;

    // Les accords : les voix du role joue en clair, les autres en gris ; la case jouee en orange.
    for (int k = 0; k < table.cases; ++k)
    {
        const bool jouee = k == caseJouee;
        const auto couleur = [&] (int v)
        {
            const bool duRole = tous || (v == 0 ? role == PluginProcessor::roleBasse : role == PluginProcessor::roleAccords);
            if (melodie.valide)
                return c::dim.withMultipliedAlpha (0.55f);
            return duRole ? (jouee ? c::accent : c::text) : c::dim;
        };
        pt::dessinerAccord (g, xAccord (k, geoAccords), mise,
                            modele.accords[static_cast<size_t> (k)], couleur, geoAccords.noms);
    }

    // La melodie : chaque note a sa date dans sa case (une marge de part et d'autre), en orange dans la case jouee.
    for (int i = 0; i < melodie.n; ++i)
    {
        const auto& n = melodie.notes[static_cast<size_t> (i)];
        const int k = juce::jlimit (0, table.cases - 1, static_cast<int> (n.debut));
        const auto b = boite (k, geo);
        const float marge = juce::jmin (b.getWidth() * 0.1f, 1.4f * geo.interligne);
        const float x = b.getX() + marge + (n.debut - static_cast<float> (k)) * (b.getWidth() - 2.0f * marge);
        pt::dessinerNoteMelodie (g, x, mise, n, k == caseJouee ? c::accent : c::text);
    }
    if (voirMelodie && ! melodie.valide)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (utf8 (table.nbMelodie > 0 ? "Mélodie sans orthographe : elle joue, la portée ne la montre pas."
                                              : "Pas de mélodie pour cette progression (voir le pied de la fenêtre)."),
                    juce::Rectangle<float> (geo.xCases, mise.y (12, false) - 18.0f, geo.zone.getRight() - geo.xCases, 16.0f),
                    juce::Justification::centred, false);
    }
}

//==============================================================================
Selecteur::Selecteur (PluginProcessor& p) : processor (p)
{
    setWantsKeyboardFocus (true);

    fixer.setButtonText ("Fixer");
    fixer.setTooltip (utf8 ("Impose à la case l'accord présélectionné (cliqué, entendu), ou le chiffrage tapé à gauche s'il y en "
                            "a un, lu dans l'écriture affichée (réglage Chiffrage) : en classique, VII = sol majeur en la mineur et "
                            "bVII = VII abaissé ; en moderne, bVII = sol majeur en la mineur. Rien de présélectionné ni de tapé : "
                            "libère la case. Le sélecteur reste ouvert. Entrée fait la même chose."));
    fixer.onClick = [this] { valider(); };

    fermerBouton.setButtonText ("Fermer");
    fermerBouton.setTooltip (utf8 ("Ferme le sélecteur sans rien changer (Échap)."));
    fermerBouton.onClick = [this] { fermer(); };

    saisie.setTooltip (utf8 ("Chiffrage dans l'écriture affichée (réglage Chiffrage) ; l'autre écriture sert si celle-ci ne se lit pas. Entrée : fixer."));
    saisie.setTextToShowWhenEmpty (utf8 ("chiffrage"), c::dim);
    saisie.setFont (droz::ui::body (13.0f));
    saisie.onReturnKey = [this] { valider(); };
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
    preselection.clear();
    libere.clear();
    ouvertA = juce::Time::getMillisecondCounter();
    annonce = false;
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

void Selecteur::timerCallback()
{
    if (relever())
        return;
    if (! annonce && juce::Time::getMillisecondCounter() - ouvertA >= delaiAnnonce)
    {
        annonce = true;
        repaint();
    }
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

void Selecteur::valider()
{
    if (const auto texte = saisie.getText().trim(); texte.isNotEmpty())
        choisir (texte, true);
    else if (preselection.isNotEmpty())
        choisir (preselection, false, false);
    else
        choisir ({}, true); // rien de choisi : libere la case
}

void Selecteur::preselectionner (const juce::String& chiffrage)
{
    processor.ecouterChiffrage (chiffrage);
    preselection = chiffrage;
    message.clear();
    repaint();
}

void Selecteur::choisir (const juce::String& chiffrage, bool tape, bool peutLiberer)
{
    if (caseOuverte < 0)
        return;
    // Recliquer l'accord deja fixe a cette case la libere (retour de Fx du 2026-12-02 : pas de bouton dedie).
    const bool liberer = peutLiberer && ! tape && actuel.isNotEmpty() && chiffrage == actuel;
    juce::String erreur;
    if (processor.saisirCase (caseOuverte, liberer ? juce::String() : chiffrage, erreur, tape))
    {
        // Le selecteur reste ouvert sur la case et se refait a jour (retours de Fx sur le 0.0.5 : pas de fermeture
        // automatique). Plus tard, sur le fil de message : on est peut-etre dans le clic d'un bouton que la remise a jour
        // detruit.
        preselection.clear();
        message.clear();
        {
            compost_plugin::Reglages r;
            processor.reglagesDuChef (r);
            actuel = utf8 (r.chiffrage (caseOuverte)); // le classique range, meme si on a tape du moderne
        }
        repaint();
        juce::Component::SafePointer<Selecteur> moi (this);
        const int i = caseOuverte;
        juce::MessageManager::callAsync ([moi, i]
        {
            if (moi == nullptr || ! moi->isVisible() || moi->caseOuverte != i)
                return;
            moi->ouvrir (i);
            if (auto* parent = moi->getParentComponent())
                parent->resized(); // le nombre d'emprunts peut changer (accord tape hors des listes)
        });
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
    choix.bouton->setTooltip (fixe ? utf8 ("Fixé à cette case. Clic : libère la case (rendue à la progression choisie).") : aide);
    choix.bouton->setClickingTogglesState (false);
    choix.bouton->setToggleState (fixe, juce::dontSendNotification);
    // Clic : on entend l'accord et il est preselectionne ; "Fixer", Entree ou un double-clic l'imposent (retours de Fx sur
    // le 0.0.5). Recliquer l'accord deja fixe (allume) libere la case tout de suite (retour d'ecoute 10).
    // Le bouton ne prend pas le focus clavier : Entree reste au selecteur ("Fixer"), au lieu de recliquer le bouton.
    choix.bouton->setWantsKeyboardFocus (false);
    choix.bouton->onClick = [this, chiffrage]
    {
        if (actuel.isNotEmpty() && chiffrage == actuel)
        {
            libere = chiffrage; // un double-clic ne doit pas le refixer (son second clic arrive apres la liberation)
            choisir (chiffrage);
        }
        else if (chiffrage != libere)
            preselectionner (chiffrage);
    };
    choix.double_ = std::make_unique<DoubleClic>();
    choix.double_->action = [this, chiffrage]
    {
        if (chiffrage == libere || (actuel.isNotEmpty() && chiffrage == actuel))
            return; // le premier clic l'a liberee : elle le reste
        choisir (chiffrage, false, false); // l'accord double-clique, pas le texte tape
    };
    choix.bouton->addMouseListener (choix.double_.get(), false);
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
            aide << utf8 (". Clic : l'entendre ; Fixer ou double-clic : l'imposer.");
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
            aide << utf8 ("Accord du mode. Clic : l'entendre ; Fixer ou double-clic : l'imposer.");
        else if (p >= 0.0)
            aide << utf8 ("Accord du mode, ") << pourcent (p) << utf8 (" à cette case. Clic : l'entendre ; Fixer ou double-clic : l'imposer.");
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
                 utf8 ("Hors du mode : ") + utf8 (e.origine) + utf8 (". Clic : l'entendre ; Fixer ou double-clic : l'imposer à la case (le moteur garde la conduite des voix)."));

    // Une preselection que les suggestions arrivees grisent (le moteur ne la pose pas a cette case) est oubliee.
    for (const auto* liste : { &enTete, &mode, &ailleurs })
        for (const auto& c : *liste)
            if (preselection.isNotEmpty() && c.chiffrage == preselection && ! c.bouton->isEnabled())
                preselection.clear();

    resized();
    repaint();
}

namespace
{
constexpr int libelleSelecteur = 104;    // colonne des libelles, a gauche des rangees
constexpr int largeurMode = 50, largeurEmprunt = 60, empruntsRangees = 2;

int rangees (int n, int largeur, int largeurBouton)
{
    const int parRangee = juce::jmax (1, (largeur + 4) / (largeurBouton + 4));
    return juce::jmax (1, (n + parRangee - 1) / parRangee);
}
} // namespace

int Selecteur::hauteurVoulue (int largeur) const
{
    const int l = largeur - 2 * m::gap - libelleSelecteur;
    const int rm = rangees (static_cast<int> (mode.size()), l, largeurMode);
    const int re = juce::jmin (empruntsRangees, rangees (static_cast<int> (ailleurs.size()), l, largeurEmprunt));
    return 2 * 10 + m::row + 8 + (m::row + 18) + 8 + rm * (m::row + 4) - 4 + 8 + re * (m::row + 4) - 4;
}

void Selecteur::placer (std::vector<Choix>& liste, juce::Rectangle<int>& zone, int largeur, int rangeesMax)
{
    // Rangees de boutons ; ce qui ne tient plus (rangees au-dela de "rangeesMax", ou hauteur de la fenetre) est cache
    // (reste la saisie), jamais ecrase.
    int n = 1;
    auto ligne = zone.removeFromTop (juce::jmin (m::row, zone.getHeight()));
    for (auto& choix : liste)
    {
        if (ligne.getWidth() < largeur)
        {
            ++n;
            zone.removeFromTop (juce::jmin (4, zone.getHeight()));
            ligne = zone.removeFromTop (n <= rangeesMax ? juce::jmin (m::row, zone.getHeight()) : 0);
        }
        const bool tient = ligne.getHeight() == m::row;
        choix.bouton->setVisible (tient);
        choix.bouton->setBounds (ligne.removeFromLeft (largeur));
        ligne.removeFromLeft (4);
    }
}

void Selecteur::resized()
{
    auto zone = getLocalBounds().reduced (m::gap, 10);

    // En haut : le titre a gauche, la saisie a droite.
    auto haut = zone.removeFromTop (m::row);
    fermerBouton.setBounds (haut.removeFromRight (84));
    haut.removeFromRight (m::gap);
    fixer.setBounds (haut.removeFromRight (64));
    haut.removeFromRight (4);
    saisie.setBounds (haut.removeFromRight (120));
    haut.removeFromRight (m::gap);
    titre = haut;
    zone.removeFromTop (8);

    // Suggestions : une rangee de cartes, chiffrage, puis la barre de probabilite et le pourcentage dessous.
    auto ligne = zone.removeFromTop (m::row + 18);
    libelleEnTete = ligne.removeFromLeft (libelleSelecteur).withHeight (m::row);
    zoneEnTete = ligne;
    {
        auto cartes = zoneEnTete.withHeight (m::row);
        const int largeur = juce::jmin (96, (cartes.getWidth() - (suggestionsMax - 1) * 6) / suggestionsMax);
        for (auto& choix : enTete)
        {
            choix.bouton->setBounds (cartes.removeFromLeft (largeur));
            cartes.removeFromLeft (6);
        }
    }
    zone.removeFromTop (8);

    const int l = zone.getWidth() - libelleSelecteur;
    auto blocMode = zone.removeFromTop (rangees (static_cast<int> (mode.size()), l, largeurMode) * (m::row + 4) - 4);
    libelleMode = blocMode.removeFromLeft (libelleSelecteur).withHeight (m::row);
    zoneMode = blocMode;
    placer (mode, blocMode, largeurMode, 8);
    zone.removeFromTop (juce::jmin (8, zone.getHeight()));

    libelleEmprunts = zone.removeFromLeft (libelleSelecteur).withHeight (juce::jmin (m::row, zone.getHeight()));
    zoneEmprunts = zone;
    placer (ailleurs, zone, largeurEmprunt, empruntsRangees);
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

    // A cote du titre : l'etat de la case, ou le message d'une saisie refusee.
    juce::String detail;
    if (message.isNotEmpty())
        detail = message;
    else if (preselection.isNotEmpty())
        detail << utf8 ("entendu : ") << afficher (preselection) << utf8 (". Fixer, Entrée ou double-clic l'impose à la case.");
    else if (actuel.isNotEmpty())
        detail << utf8 ("fixée : ") << afficher (actuel) << utf8 (". Recliquer l'accord allumé la libère.");
    else
        detail << utf8 ("libre, donnée par la progression choisie") << (joue.isNotEmpty() ? utf8 (" : ") + afficher (joue) : juce::String())
               << utf8 (". Un clic fixe la case.");
    const bool caches = std::any_of (ailleurs.begin(), ailleurs.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); })
                        || std::any_of (mode.begin(), mode.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); });
    if (caches && message.isEmpty())
        detail << utf8 (" Agrandir la fenêtre pour voir tous les accords, ou taper le chiffrage.");
    g.setColour (message.isNotEmpty() ? c::text : c::dim);
    g.setFont (droz::ui::body (13.0f));
    g.drawFittedText (detail, titre.withTrimmedLeft (72), juce::Justification::centredLeft, 1, 0.75f);

    const auto libelle = [&g] (juce::Rectangle<int> zone, const char* texte)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (utf8 (texte)), zone, juce::Justification::centredLeft);
    };
    libelle (libelleEnTete, "Suggestions");
    libelle (libelleMode, "Du mode");
    libelle (libelleEmprunts, "Emprunts");

    if (! recues && annonce)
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
    if (ailleurs.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (utf8 ("Aucun emprunt pour cette gamme."), zoneEmprunts.withHeight (m::row), juce::Justification::centredLeft);
    }
}

void Selecteur::paintOverChildren (juce::Graphics& g)
{
    // Le chiffrage de chaque bouton, en gardant sa casse ; le bouton allume (case fixee ici) est plein orange.
    const auto ecrire = [&g, this] (const Choix& choix)
    {
        const auto& b = *choix.bouton;
        const float alpha = b.isEnabled() ? 1.0f : 0.35f;
        g.setColour ((b.getToggleState() ? c::background : c::text).withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (choix.affiche, b.getBounds().reduced (4, 0), juce::Justification::centred, 1);
        if (preselection.isNotEmpty() && choix.chiffrage == preselection && ! b.getToggleState())
        {
            g.setColour (c::text);
            g.drawRoundedRectangle (b.getBounds().toFloat().reduced (0.5f), m::corner, m::stroke);
        }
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
    if (k == juce::KeyPress::returnKey)
    {
        valider();
        return true;
    }
    return false;
}

//==============================================================================
namespace
{
// Part du style en pourcentage, virgule decimale : "3,1 %", "0,04 %", "< 0,01 %".
juce::String partTexte (double p)
{
    const double x = p * 100.0;
    if (x > 0.0 && x < 0.01)
        return utf8 ("< 0,01 %");
    // Arrondi a la main : juce::String (double, n) ne borne pas toujours les decimales.
    const int decimales = x >= 10.0 ? 0 : (x >= 0.1 ? 1 : 2);
    const int echelle = decimales == 0 ? 1 : (decimales == 1 ? 10 : 100);
    const auto n = static_cast<juce::int64> (std::llround (x * echelle));
    juce::String t (n / echelle);
    if (decimales > 0)
        t << "," << juce::String (n % echelle).paddedLeft ('0', decimales);
    return t + " %";
}

// Nom court d'un style pesable (champ "style" de son profil dans la base embarquee), "?" s'il manque.
juce::String nomStyle (int k)
{
    if (k < 0 || k >= compost_plugin::nbStylesPeses)
        return "?";
    const auto* p = compost_plugin::baseEmbarquee().profil (compost_plugin::stylesPeses[k]);
    return p != nullptr ? juce::String::fromUTF8 (p->style.c_str()) : juce::String ("?");
}

// Score de style, une decimale, virgule : "2,6".
juce::String scoreTexte (float x)
{
    const auto n = static_cast<juce::int64> (std::llround (std::min (99.0f, std::max (0.0f, x)) * 10.0f));
    return juce::String (n / 10) + "," + juce::String (n % 10);
}

// Un grand nombre, par paquets de trois chiffres : "116 532 962".
juce::String nombreTexte (double n)
{
    if (! std::isfinite (n) || n < 0.0)
        return "?";
    auto t = juce::String (static_cast<juce::int64> (std::llround (std::min (n, 9.0e18))));
    for (int i = t.length() - 3; i > 0; i -= 3)
        t = t.substring (0, i) + juce::String (" ") + t.substring (i);
    return t;
}
} // namespace

ListeProgressions::ListeProgressions (PluginProcessor& p) : processor (p), boite ("progressions", this)
{
    boite.setRowHeight (hauteurLigne);
    boite.setColour (juce::ListBox::backgroundColourId, c::panel);
    boite.setColour (juce::ListBox::outlineColourId, c::line);
    boite.setOutlineThickness (1);
    boite.setTooltip (utf8 ("Les progressions du style, de la plus commune à la plus rare. Clic : l'entendre. "
                            "Double-clic, Entrée ou Choisir : la jouer."));
    addAndMakeVisible (boite);
    choisirBouton.setButtonText ("Choisir");
    choisirBouton.setTooltip (utf8 ("Joue la progression sélectionnée : ses accords sont fixés au cycle et enregistrés, "
                                    "le curseur Commune → Rare se pose sur elle. Aussi : double-clic ou Entrée."));
    choisirBouton.onClick = [this] { choisir (ligneDe (boite.getSelectedRow())); };
    addAndMakeVisible (choisirBouton);
    filtre.addItem (utf8 ("Tous les styles"), 1);
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        filtre.addItem (nomStyle (k), k + 2);
    filtre.setTooltip (utf8 ("Montre seulement les progressions courantes dans un style (score d'au moins 1 : au moins "
                             "aussi courantes qu'en moyenne des styles). Rien n'est retiré du catalogue : le curseur "
                             "Commune → Rare et Nouvelle parcourent toujours toute la liste. Par défaut : tous."));
    filtre.setSelectedId (processor.filtreStyle.load() + 2, juce::dontSendNotification);
    filtre.onChange = [this]
    {
        processor.filtreStyle = juce::jlimit (-1, compost_plugin::nbStylesPeses - 1, filtre.getSelectedId() - 2);
        relever();
    };
    addAndMakeVisible (filtre);
    filtreFam.addItem (utf8 ("Toutes les familles"), 1);
    for (int k = 0; k < compost::nbFamilles; ++k)
        filtreFam.addItem (utf8 (compost::familles()[static_cast<size_t> (k)].nom), k + 2);
    filtreFam.setTooltip (utf8 ("Entrée par famille de fonctions : montre seulement les progressions qui la portent "
                                "(cadences, schémas comme l'andalouse ou l'axe I V vi IV, emprunts...), toujours de la plus "
                                "commune à la plus rare. S'ajoute au filtre par style. Rien n'est retiré du catalogue : le "
                                "curseur Commune → Rare et Nouvelle parcourent toujours toute la liste. Par défaut : toutes."));
    filtreFam.setSelectedId (processor.filtreFamille.load() + 2, juce::dontSendNotification);
    filtreFam.onChange = [this]
    {
        processor.filtreFamille = juce::jlimit (-1, compost::nbFamilles - 1, filtreFam.getSelectedId() - 2);
        relever();
    };
    addAndMakeVisible (filtreFam);
    relever();
    startTimerHz (10);
}

ListeProgressions::~ListeProgressions()
{
    stopTimer();
}

bool ListeProgressions::relever()
{
    const auto nouvelle = processor.chef().liste();
    const int moderne = valeur (processor, "chiffrage");
    const auto choixActuel = processor.choixCourant();
    bool changee = false;
    if (nouvelle != vue || moderne != vusModerne)
    {
        const bool autreListe = nouvelle != vue;
        vue = nouvelle;
        vusModerne = moderne;
        textes.clear();
        if (vue != nullptr)
        {
            const auto& base = compost_plugin::baseEmbarquee();
            for (const auto& l : vue->lignes)
            {
                juce::String t;
                for (const auto& a : l.cases)
                    t << (t.isEmpty() ? "" : "  ") << utf8 (compost_plugin::chiffrageAffiche (base, vue->contexte.gamme, a, moderne == 1));
                textes.push_back (t);
            }
            info.clear();
            if (! vue->erreur.empty())
                info = utf8 ("Liste impossible : ") + utf8 (vue->erreur);
            else
                info << utf8 ("Montrées : ") << partTexte (vue->masse) << utf8 (" du style, sur ")
                     << nombreTexte (vue->permises) << (vue->permises > 9.0e15 ? utf8 (" environ") : juce::String())
                     << utf8 (" progressions permises");
        }
        filtrer();
        boite.updateContent();
        if (autreListe)
            boite.deselectAllRows(); // une ligne preselectionnee dans l'ancienne liste ne designe plus la meme progression
        choixVu = {};                // pour retrouver la ligne jouee dans la nouvelle liste
        jouee = -2;
        changee = true;
    }
    if (const int f = processor.filtreStyle.load(), g = processor.filtreFamille.load(); f != filtreVu || g != filtreFamilleVu)
    {
        // Un filtre a change (menu, etat relu) : autres rangees montrees, la selection ne vaut plus.
        filtre.setSelectedId (f + 2, juce::dontSendNotification);
        filtreFam.setSelectedId (g + 2, juce::dontSendNotification);
        filtrer();
        boite.updateContent();
        boite.deselectAllRows();
        jouee = -2;
        changee = true;
    }
    if (const bool a = aJour(); a != aJourVu)
    {
        aJourVu = a;
        changee = true;
    }
    if (changee || ! (choixActuel == choixVu))
    {
        choixVu = choixActuel;
        const int avant = jouee;
        jouee = -1;
        horsListe = false;
        if (vue != nullptr && choixActuel.rempli && compost_plugin::memeListe (vue->contexte, choixActuel.contexte))
        {
            horsListe = true;
            for (size_t i = 0; i < vue->lignes.size() && jouee < 0; ++i)
            {
                const auto& l = vue->lignes[i];
                bool meme = static_cast<int> (l.cases.size()) == choixActuel.contexte.accords;
                for (size_t k = 0; k < l.cases.size() && meme; ++k)
                    meme = compost_plugin::accordDuChoix (choixActuel, static_cast<int> (k)) == l.cases[k];
                if (meme)
                    jouee = static_cast<int> (i);
            }
            horsListe = jouee < 0 && vue->erreur.empty();
        }
        if (jouee >= 0 && jouee != avant && rangeeDe (jouee) >= 0)
            boite.scrollToEnsureRowIsOnscreen (rangeeDe (jouee));
        changee = true;
    }
    if (changee)
    {
        boite.repaint();
        repaint();
    }
    return vue != nullptr;
}

void ListeProgressions::filtrer()
{
    filtreVu = processor.filtreStyle.load();
    filtreFamilleVu = processor.filtreFamille.load();
    montrees.clear();
    if (vue == nullptr)
        return;
    const bool filtrant = filtreVu >= 0 && vue->notee;
    const bool parFamille = filtreFamilleVu >= 0 && vue->familles;
    for (size_t i = 0; i < vue->lignes.size(); ++i)
        if ((! filtrant || compost_plugin::montreeParFiltre (vue->lignes[i], filtreVu))
            && (! parFamille || compost_plugin::montreeParFamille (vue->lignes[i], filtreFamilleVu)))
            montrees.push_back (static_cast<int> (i));
}

int ListeProgressions::ligneDe (int rangee) const noexcept
{
    return rangee >= 0 && rangee < nbMontrees() ? montrees[static_cast<size_t> (rangee)] : -1;
}

int ListeProgressions::rangeeDe (int ligne) const noexcept
{
    const auto it = std::lower_bound (montrees.begin(), montrees.end(), ligne);
    return it != montrees.end() && *it == ligne ? static_cast<int> (it - montrees.begin()) : -1;
}

juce::String ListeProgressions::chiffrage (int ligne) const
{
    return ligne >= 0 && ligne < static_cast<int> (textes.size()) ? textes[static_cast<size_t> (ligne)] : juce::String();
}

juce::String ListeProgressions::etiquette (int ligne) const
{
    // Le style ou la progression est la plus courante, avec son score (etape H, regle style-score), s'il depasse 1 ;
    // sinon la rotation d'une boucle deja listee (etape G). Les familles de fonctions ont leur texte (famillesTexte).
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    if (vue->notee)
    {
        const auto meilleur = std::max_element (l.scores.begin(), l.scores.end());
        if (*meilleur >= static_cast<float> (compost::seuilFiltreStyle))
            return nomStyle (static_cast<int> (meilleur - l.scores.begin())) + " " + scoreTexte (*meilleur);
    }
    return l.rotationDe >= 0 ? utf8 ("rotation du ") + juce::String (l.rotationDe + 1) : juce::String();
}

juce::String ListeProgressions::famillesTexte (int ligne) const
{
    if (vue == nullptr || ! vue->familles || ligne < 0 || ligne >= nbLignes())
        return {};
    return utf8 (compost::nomsFamilles (vue->lignes[static_cast<size_t> (ligne)].familles));
}

juce::String ListeProgressions::texteLigne (int ligne) const
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    return juce::String (ligne + 1) + "  " + chiffrage (ligne) + "  " + partTexte (vue->lignes[static_cast<size_t> (ligne)].part)
           + (etiquette (ligne).isNotEmpty() ? "  " + etiquette (ligne) : juce::String())
           + (famillesTexte (ligne).isNotEmpty() ? "  [" + famillesTexte (ligne) + "]" : juce::String());
}

juce::String ListeProgressions::getTooltipForRow (int rangee)
{
    const int ligne = ligneDe (rangee);
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    juce::String t;
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    t << utf8 ("N° ") << (ligne + 1) << " : " << chiffrage (ligne) << utf8 (". Part du style : ") << partTexte (l.part)
      << utf8 (" (probabilité du modèle de style, pas un nombre de morceaux).");
    if (vue->notee)
    {
        // Les styles du plus au moins courant : 1 = aussi courante qu'en moyenne des styles.
        std::array<int, compost_plugin::nbStylesPeses> ordre {};
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            ordre[static_cast<size_t> (k)] = k;
        std::stable_sort (ordre.begin(), ordre.end(), [&] (int a, int b) { return l.scores[static_cast<size_t> (a)] > l.scores[static_cast<size_t> (b)]; });
        t << utf8 (" Scores de style (1 = aussi courante qu'en moyenne) : ");
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            t << (k > 0 ? ", " : "") << nomStyle (ordre[static_cast<size_t> (k)]) << " " << scoreTexte (l.scores[static_cast<size_t> (ordre[static_cast<size_t> (k)])]);
        t << ".";
    }
    if (vue->familles && l.familles != 0)
    {
        t << utf8 (" Familles de fonctions : ");
        bool premiere = true;
        for (int k = 0; k < compost::nbFamilles; ++k)
            if ((l.familles & (1u << k)) != 0)
            {
                t << (premiere ? "" : ", ") << utf8 (compost::familles()[static_cast<size_t> (k)].nom);
                premiere = false;
            }
        t << ".";
    }
    if (l.rotationDe >= 0)
        t << utf8 (" Même boucle que le n° ") << (l.rotationDe + 1) << utf8 (", jouée à partir d'une autre case.");
    t << utf8 (" Clic : l'entendre. Double-clic : la jouer.");
    return t;
}

void ListeProgressions::paintListBoxItem (int rangee, juce::Graphics& g, int largeur, int hauteur, bool selectionnee)
{
    const int ligne = ligneDe (rangee);
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return;
    const bool joue = ligne == jouee;
    if (selectionnee)
    {
        g.setColour (c::line);
        g.fillRect (0, 0, largeur, hauteur);
    }
    // Premiere ligne : rang, accords, style, part. Seconde, en petit sous les accords : les familles de fonctions.
    auto tout = juce::Rectangle<int> (0, 0, largeur, hauteur).reduced (6, 2);
    auto zone = tout.removeFromTop (juce::jmin (18, tout.getHeight()));
    auto dessous = tout;
    g.setFont (droz::ui::body (11.0f));
    g.setColour (joue ? c::accent : c::dim);
    g.drawText (juce::String (ligne + 1), zone.removeFromLeft (30), juce::Justification::centredRight);
    zone.removeFromLeft (10);
    dessous.removeFromLeft (40);
    g.setColour (joue ? c::accent : c::dim);
    g.drawText (partTexte (vue->lignes[static_cast<size_t> (ligne)].part), zone.removeFromRight (54), juce::Justification::centredRight);
    const auto e = etiquette (ligne);
    // L'etiquette (style le plus courant et son score, ou rotation) des qu'il reste assez de place pour les accords.
    if (e.isNotEmpty() && zone.getWidth() >= 150)
        g.drawText (e, zone.removeFromRight (72), juce::Justification::centredRight, true);
    g.setFont (droz::ui::body (13.0f));
    g.setColour (joue ? c::accent : c::text);
    g.drawText (chiffrage (ligne), zone, juce::Justification::centredLeft, true);
    if (const auto f = famillesTexte (ligne); f.isNotEmpty() && dessous.getHeight() >= 8)
    {
        g.setFont (droz::ui::body (10.0f));
        g.setColour (joue ? c::accent : c::dim);
        g.drawText (f, dessous, juce::Justification::centredLeft, true);
    }
}

bool ListeProgressions::aJour() const
{
    // La liste vaut pour les reglages courants (gamme, style, sons, longueur, cases fixees) : sinon, elle se recalcule.
    return vue != nullptr && compost_plugin::memeListe (vue->contexte, processor.contexteCourant());
}

void ListeProgressions::preselectionner (int ligne)
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes() || ! aJour())
        return;
    if (rangeeDe (ligne) >= 0)
        boite.selectRow (rangeeDe (ligne));
    processor.ecouterProgression (vue->lignes[static_cast<size_t> (ligne)].cases);
}

bool ListeProgressions::choisir (int ligne)
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes() || ! aJour())
        return false;
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    if (rangeeDe (ligne) >= 0)
        boite.selectRow (rangeeDe (ligne));
    const bool ok = processor.choisirDansListe (l.cases, l.debut + l.part / 2.0);
    relever();
    return ok;
}

void ListeProgressions::resized()
{
    auto zone = getLocalBounds();
    zoneInfo = zone.removeFromTop (16);
    auto bas = zone.removeFromBottom (m::row);
    zone.removeFromBottom (6);
    choisirBouton.setBounds (bas.removeFromLeft (84));
    bas.removeFromLeft (m::gap);
    zoneAide = bas;
    // Les deux entrees de la liste, cote a cote au-dessus des boutons : par style, par famille de fonctions.
    auto filtres = zone.removeFromBottom (m::row);
    zone.removeFromBottom (6);
    const int moitie = (filtres.getWidth() - m::gap) / 2;
    filtre.setBounds (filtres.removeFromLeft (moitie));
    filtres.removeFromLeft (m::gap);
    filtreFam.setBounds (filtres);
    boite.setBounds (zone);
}

void ListeProgressions::paint (juce::Graphics& g)
{
    g.setFont (droz::ui::body (11.0f));
    g.setColour (c::dim);
    const bool chef = valeur (processor, "mode") == 0;
    juce::String texte = info;
    if (! chef)
        texte = utf8 ("Pupitre : la progression se choisit sur le chef.");
    else if (vue == nullptr || ! aJour())
        texte = utf8 ("Le chef classe les progressions...");
    g.drawText (texte, zoneInfo, juce::Justification::centredLeft, true);
    juce::String aide = utf8 ("Clic : entendre. Double-clic : jouer.");
    if (chef && vue != nullptr && (filtreVu >= 0 || filtreFamilleVu >= 0) && aJour())
        aide = (filtreVu >= 0 && ! vue->notee) ? utf8 ("Scores de style indisponibles : filtre sans effet.")
               : (filtreFamilleVu >= 0 && ! vue->familles) ? utf8 ("Familles indisponibles : filtre sans effet.")
                                                            : juce::String (nbMontrees()) + utf8 (" sur ") + juce::String (nbLignes());
    const bool rare = chef && horsListe && aJour();
    if (rare)
        aide = utf8 ("Jouée : hors de la liste (plus rare).");
    g.setColour (rare ? c::accent : c::dim);
    g.drawText (aide, zoneAide, juce::Justification::centredLeft, true);
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      cycle (p),
      selecteur (p),
      liste (p)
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
    menu (role, "partie", "Rôle",
          "La partie que joue cette piste. Basse : la voix grave (ou la ligne du jeu de basse). Accords : les trois voix du "
          "haut. Arpège : les notes des accords une à une. Mélodie : une ligne chantée composée sur les accords. Réglages "
          "de l'arpège et de la mélodie en bas, sur le chef. Défaut : Accords.");
    menu (tonique, "tonique", "Tonique", "Transpose la progression. Défaut : La.");
    {
        // Gamme : modes d'eglise du plus clair au plus sombre, puis les autres par familles, sous un intitule chacune.
        const auto noms = PluginProcessor::nomsDesModes();
        for (int e = 0; e < compost_plugin::nbEntreesModes; ++e)
        {
            const auto& entree = compost_plugin::ordreDesModes[e];
            if (entree.intitule != nullptr)
                gamme.addSectionHeading (utf8 (entree.intitule));
            else if (const int r = compost_plugin::rangDuMode (entree.mode); r >= 0)
                gamme.addItem (noms[r], r + 1);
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
    // Style (etape H, retour d'ecoute 6) : un style principal et "un peu de" un autre, ecrits dans les poids.
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        style.addItem (nomStyle (k), k + 1);
        unPeu.addItem (nomStyle (k), k + 2);
    }
    unPeu.addItem (utf8 ("Rien"), 1);
    style.setTooltip (utf8 ("Le style principal : ses enchaînements mesurés (pop rock : Rock Corpus et Billboard ; jazz, blues, latin, "
                            "folk, soul, classique : ChoCo ; electro, hip-hop, reggae, metal, punk : Chordonomicon) classent la liste et guident les tirages. Ce n'est pas une porte : toutes les progressions "
                            "restent dans la liste. Défaut : Pop rock."));
    unPeu.setTooltip (utf8 ("Mélange un peu d'un second style (35 %) au style principal. Chaque poids est aussi un "
                            "réglage automatisable (Poids jazz, Poids blues...). Défaut : rien."));
    style.onChange = [this] { if (style.getSelectedId() > 0) ecrirePoids (style.getSelectedId() - 1, unPeu.getSelectedId() - 2); };
    unPeu.onChange = [this] { if (style.getSelectedId() > 0) ecrirePoids (style.getSelectedId() - 1, unPeu.getSelectedId() - 2); };
    addAndMakeVisible (style);
    addAndMakeVisible (unPeu);
    libelles.push_back ({ utf8 ("Style"), &style, {} });
    libelles.push_back ({ utf8 ("Un peu de"), &unPeu, {} });
    releverStyles();
    curseur (rang, "rang", "Commune → Rare",
             "Où chercher la progression, de la plus commune (à gauche) à la plus rare (à droite), en part du style : "
             "le milieu (50 %) est la progression médiane du style tel qu'il est mesuré ; au-delà de la liste, les rares. "
             "Glisser vise une progression (la graine revient à 0). Double-clic : 50 %.", 56);
    rang.onDragStart = [this]
    {
        // Glisser le curseur vise une progression precise : la graine revient a 0 (sinon Nouvelle tire autour).
        if (valeur (processor, "graine") != 0)
            if (auto* param = processor.apvts.getParameter ("graine"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (0.0f);
                param->endChangeGesture();
            }
    };
    curseur (graine, "graine", "Graine",
             "0 : la progression visée par le curseur Commune → Rare. Autre valeur (1 à 9999) : une voisine tirée près du "
             "rang, toujours la même pour une valeur. Automatisable et mappable dans Live. Double-clic : 0.", 44);

    nouvelle.setButtonText ("Nouvelle");
    nouvelle.setTooltip (utf8 ("Tire au hasard une autre progression près du rang (à plus ou moins 5 % du style) : "
                               "une autre graine, mêmes réglages."));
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

    addAndMakeVisible (liste);
    addAndMakeVisible (cycle);
    cycle.setTooltip (utf8 ("Le cycle : un accord par case, les quatre voix sur la portée. Clic sur une case : l'entendre et choisir son accord ; clic sur une note : l'entendre seule."));
    cycle.clic = [this] (int i) { ouvrirSelecteur (i); };

    // Cadre secondaire.
    menu (accords, "accords", "Accords", "Longueur du cycle, de 2 à 8 accords. Défaut : 4.");
    menu (sons, "sons", "Sons", "Triades ou accords de quatre sons. Défaut : Triades.");
    menu (duree, "duree_accord", "Durée",
          "Durée d'un accord : 2 mesures, 1 mesure ou 1/2 mesure (le rythme harmonique). Défaut : 1 mesure.");
    {
        // Motif : par groupes d'usage de la base, sous un intitule chacun, du plus simple au plus dense dans un groupe.
        const auto noms = PluginProcessor::nomsDesMotifs();
        for (const auto& entree : compost_plugin::ordreDesMotifs (compost_plugin::baseEmbarquee()))
        {
            if (entree.rang < 0)
                motif.addSectionHeading (utf8 (entree.intitule.c_str()));
            else
                motif.addItem (noms[entree.rang], entree.rang + 1);
        }
        motif.setTooltip (utf8 ("Jeu d'accords : comment chaque accord est joué pendant sa durée. Rangés par familles "
                                "(tenus, pop rock folk, basse et accord, contretemps, funk, afro-latins, jazz, arpèges), "
                                "du plus simple au plus dense dans chacune. Un motif plus court que l'accord se répète, "
                                "plus long il est coupé. Défaut : Plaqué."));
        addAndMakeVisible (motif);
        attacheMotif = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("motif"),
            [this] (float v) { motif.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        motif.onChange = [this]
        {
            if (const int id = motif.getSelectedId(); id > 0 && attacheMotif != nullptr)
                attacheMotif->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheMotif->sendInitialUpdate();
        libelles.push_back ({ utf8 ("Motif"), &motif, {} });
    }
    menu (texture, "texture", "Texture",
          "Indépendantes : les voix évitent quintes et octaves parallèles, conduite classique. Fusion : elles peuvent bouger "
          "ensemble, pads et power chords. Défaut : Indépendantes.");
    menu (sortie, "sortie", "Sortie",
          "Son rôle : la partie choisie seulement, sur son canal (basse 1, accords 2, arpège 3). Les quatre voix : basse "
          "canal 1 (la ligne du jeu de basse s'il y en a un), accords canal 2. Défaut : Son rôle.");
    curseur (temoin, "temoin", "Témoin", "Niveau du petit son interne, pour entendre sans synthé. Double-clic : 0 (muet).", 48);
    temoin.setTextValueSuffix (" %");
    // Roles (etape N, paliers/PALIER-3.md) : basse et arpege lies aux accords, calcules par le chef.
    menu (basseJeu, "basse_jeu", "Basse : jeu",
          "Comment la basse joue chaque accord. Suivre le motif : la voix grave, avec le motif (comme avant). Tenue : une "
          "note par accord. Pulsée : la note à chaque temps. Fondamentale-quinte : basse alternée. Octaves : la note et son "
          "octave en croches. Marchante : une noire par temps, chemin et approche vers l'accord suivant. Défaut : Suivre le motif.");
    menu (basseApproche, "basse_approche", "Basse : approche",
          "La note juste avant l'accord suivant. Selon le jeu : diatonique en marchante, aucune sinon. Corpus jazz : tirée "
          "avec les fréquences mesurées dans des walking bass de jazz (FiloBass). Défaut : Selon le jeu.");
    menu (arpegeOrdre, "arpege_ordre", "Arpège : ordre",
          "Dans quel ordre l'arpège joue les notes de l'accord (sans la basse), de la plus grave à la plus aiguë. Alberti : "
          "bas, haut, milieu, haut. Mélange : chaque note une fois par tour, ordre tiré (toujours le même pour une graine). "
          "Défaut : Montant.");
    menu (arpegeVitesse, "arpege_vitesse", "Vitesse",
          "Durée d'un pas de l'arpège, en valeur de note (triolet, pointée). Défaut : 1/16.");
    menu (arpegeOctaves, "arpege_octaves", "Octaves",
          "Sur combien d'octaves l'arpège monte (descend, en ordre descendant) avant de repartir. Défaut : 1.");
    curseur (arpegeGate, "arpege_gate", "Gate",
             "Durée de chaque note, en part du pas : moins de 100 % détaché, plus de 100 % lié. Double-clic : 80 %.", 44);
    menu (arpegeRedemarrage, "arpege_redemarrage", "Redémarrage",
          "Où l'arpège repart du début : à chaque accord, à chaque mesure, jamais (continu), ou à chaque accord sur la note la "
          "plus proche de la dernière jouée. Défaut : À chaque accord.");
    // Melodie (etape P) : compost::composerMelodie, reglages du chef.
    menu (melodieDensite, "melodie_densite", "Mélodie : densité",
          "Combien de notes chante la mélodie. Blanches : une note par temps fort. Noires : une par temps. Croches : une par "
          "temps, et un temps coupé en deux croches par demi-mesure. Les fins de phrase restent longues. Défaut : Croches.");
    menu (melodieAmbitus, "melodie_ambitus", "Ambitus",
          "Écart entre la note la plus grave et la plus aiguë de la mélodie, en demi-tons, au milieu du registre do4 à sol5 "
          "(Do3 à Sol4 à la française). 12 : une octave. Défaut : 12.");
    menu (melodiePhrase, "melodie_phrase", "Phrase",
          "Longueur d'une phrase en mesures : la mélodie respire et cadence à la fin de chaque phrase, la deuxième reprend "
          "le début de la première. Défaut : 4.");
    curseur (melodieOrnements, "melodie_ornements", "Ornements",
             "Chance qu'un temps fort qui change d'accord porte une appoggiature ou un retard (une note étrangère qui se "
             "résout). 0 % : que des notes de l'accord sur les temps forts. Double-clic : 20 %.", 44);

    menu (chiffrage, "chiffrage", "Chiffrage",
          "Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporté à la gamme majeure de la "
          "tonique (bVII, IM7, Vsus4). Affichage seulement. Défaut : Classique.");
    menu (communes, "communes", "Notes communes",
          "Une note commune à deux accords voisins. Tenues : elle continue sans être rejouée. Rejouées : elle repart à "
          "chaque accord (piano, guitare). Vaut pour cette piste et ses clips. Défaut : Tenues.");

    // Port MIDI virtuel (etape J) : propre a l'instance, jamais grise.
    port.setTooltip (utf8 ("Envoie aussi la sortie de cette instance sur un port MIDI du système (sous Windows : un "
                           "bouclage de Windows MIDI Services, à créer avant). Dans Live, chaque piste de son écoute ce port "
                           "sur son canal : basse canal 1, accords canal 2 (Sortie sur Les quatre voix). Essai : le retard "
                           "n'est pas compensé et l'export hors temps réel ne passe pas par le port. Défaut : Coupé."));
    port.onChange = [this]
    {
        const int id = port.getSelectedId();
        if (id <= 0 || id == idSansPort)
            return;
        if (id >= 2 && id - 2 < portsVus.size())
            processor.portVirtuel.choisir (portsVus[id - 2]);
        if (auto* param = processor.apvts.getParameter ("port_virtuel"))
        {
            const float v = id >= 2 ? 1.0f : 0.0f;
            if (std::abs (param->getValue() - v) > 0.5f)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (v);
                param->endChangeGesture();
            }
        }
    };
    port.avantOuverture = [this] { releverPorts (true); };
    addAndMakeVisible (port);
    libelles.push_back ({ utf8 ("Port MIDI"), &port, {} });
    releverPorts (true);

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
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la basse en clip (la ligne du jeu de basse, ou la voix grave "
                  "jouée avec le motif).");
    preparerClip (clipAccords, PluginProcessor::roleAccords, "Glisser les accords",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle des accords en clip (trois voix du haut, jouées avec le motif).");
    preparerClip (clipArpege, PluginProcessor::roleArpege, "Glisser l'arpège",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de l'arpège en clip, avec les réglages de la rangée Rôles.");
    preparerClip (clipMelodie, PluginProcessor::roleMelodie, "Glisser la mélodie",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la mélodie en clip, avec les réglages de la rangée Mélodie.");

    // Le selecteur prend la place du cadre secondaire quand une case est choisie, sous le cycle qui reste visible ;
    // cache au depart.
    addChildComponent (selecteur);
    selecteur.surFermeture = [this]
    {
        cycle.ouverte = -1;
        resized();
        repaint();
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
    resized(); // le selecteur prend la place du cadre secondaire
    repaint();
}

void PluginEditor::nouvelleGraine()
{
    auto* param = processor.apvts.getParameter ("graine");
    const int avant = valeur (processor, "graine");
    // Le hasard de l'interface choisit seulement la graine : le rendu, lui, reste deterministe (meme graine, memes notes).
    // De 1 a 9999 (0 vise la progression du rang, sans tirage), jamais la meme.
    int suivante = 1 + juce::Random::getSystemRandom().nextInt (9998);
    if (avant >= 1 && suivante >= avant)
        ++suivante;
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

void PluginEditor::ecrirePoids (int principal, int secondaire)
{
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        const int voulu = k == principal ? 100 : (k == secondaire ? unPeuPoids : 0);
        if (auto* param = processor.apvts.getParameter (compost_plugin::idsPoids[k]))
        {
            const float v = param->convertTo0to1 (static_cast<float> (voulu) / 100.0f);
            if (std::abs (param->getValue() - v) > 1.0e-4f)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (v);
                param->endChangeGesture();
            }
        }
    }
}

void PluginEditor::releverStyles()
{
    // Les menus montrent les poids tels qu'ils sont : le plus lourd en principal, le second (s'il y en a un) en "un peu
    // de". Des poids mis autrement (automation) se lisent au plus pres.
    compost_plugin::Poids p {};
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        p[static_cast<size_t> (k)] = juce::roundToInt (processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f);
    const int principal = compost_plugin::styleLePlusLourd (p);
    int secondaire = -1;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        if (k != principal && p[static_cast<size_t> (k)] > 0 && (secondaire < 0 || p[static_cast<size_t> (k)] > p[static_cast<size_t> (secondaire)]))
            secondaire = k;
    style.setSelectedId (principal >= 0 ? principal + 1 : 0, juce::dontSendNotification);
    unPeu.setSelectedId (secondaire >= 0 ? secondaire + 2 : 1, juce::dontSendNotification);
}

void PluginEditor::griser()
{
    // Sur un pupitre, les reglages du chef sont ignores : on les grise (le role, la sortie, le temoin et les clips
    // restent, ils sont propres a la piste).
    const bool chef = valeur (processor, "mode") == 0;
    for (juce::Component* c : std::initializer_list<juce::Component*> { &tonique, &gamme, &style, &unPeu, &rang, &graine, &nouvelle,
                                                                       &accords, &sons, &duree, &motif, &texture, &liste,
                                                                       &basseJeu, &basseApproche, &arpegeOrdre, &arpegeVitesse,
                                                                       &arpegeOctaves, &arpegeGate, &arpegeRedemarrage,
                                                                       &melodieDensite, &melodieAmbitus, &melodiePhrase, &melodieOrnements })
        c->setEnabled (chef);
    liste.setAlpha (chef ? 1.0f : 0.35f);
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
    if (const auto t = processor.tableVue(); t.alerte[0] != 0)
        texte << utf8 (" - ligne refusée, elle se tait : ") << juce::String::fromUTF8 (t.alerte, static_cast<int> (::strnlen (t.alerte, sizeof (t.alerte))));
    if (chefs > 1)
        texte << " - attention, " << juce::String (chefs) << utf8 (" chefs : les pupitres suivent le premier déclaré");

    // Le chef : le message si la derniere composition a echoue (la table d'avant reste).
    if (chef)
    {
        const auto erreur = processor.chef().erreur();
        if (! erreur.empty())
            texte << utf8 (" - composition impossible : ") << utf8 (erreur);
    }

    switch (processor.portVirtuel.etat())
    {
        case PortVirtuel::Etat::ouvert: texte << utf8 (" - port MIDI ouvert"); break;
        case PortVirtuel::Etat::absent: texte << utf8 (" - port MIDI ABSENT ou pris par un autre logiciel"); break;
        case PortVirtuel::Etat::sansPort: texte << utf8 (" - port MIDI : aucun choisi"); break;
        case PortVirtuel::Etat::coupe: break;
    }
    if (processor.vuLecture.load())
        texte << " - " << juce::String (processor.vuBpm.load(), 1) << " BPM";
    else
        texte << utf8 (" - à l'arrêt : lance la lecture du DAW");
    return texte;
}

void PluginEditor::releverPorts (bool relire)
{
    // Le menu montre le port choisi, meme absent du systeme. "relire" refait la liste des ports du systeme (a la
    // construction et a l'ouverture du menu) ; sinon, seul un nom choisi ailleurs (etat, preset) s'ajoute.
    const auto choisi = processor.portVirtuel.nomChoisi();
    const bool manque = choisi.isNotEmpty() && ! portsVus.contains (choisi);
    if (relire || manque || port.getNumItems() == 0)
    {
        const auto presents = relire ? PortVirtuel::portsDisponibles() : portsPresents;
        auto ports = presents;
        if (choisi.isNotEmpty() && ! ports.contains (choisi))
            ports.add (choisi);
        if (ports != portsVus || presents != portsPresents || port.getNumItems() == 0)
        {
            portsVus = ports;
            portsPresents = presents;
            port.clear (juce::dontSendNotification);
            port.addItem (utf8 ("Coupé"), 1);
            for (int k = 0; k < portsVus.size(); ++k)
                port.addItem (presents.contains (portsVus[k]) ? portsVus[k] : portsVus[k] + utf8 (" (absent)"), k + 2);
        }
    }
    // Allume sans port (automation, ou nom vide) : un article a part, pour que "Coupe" reste un vrai choix.
    const bool actif = processor.apvts.getRawParameterValue ("port_virtuel")->load() > 0.5f;
    const int index = portsVus.indexOf (choisi);
    if (actif && index < 0)
    {
        if (port.indexOfItemId (idSansPort) < 0)
            port.addItem (utf8 ("Allumé, aucun port choisi"), idSansPort);
        port.setSelectedId (idSansPort, juce::dontSendNotification);
        return;
    }
    if (port.indexOfItemId (idSansPort) >= 0)
    {
        // l'article a part disparait : on refait le menu
        port.clear (juce::dontSendNotification);
        port.addItem (utf8 ("Coupé"), 1);
        for (int k = 0; k < portsVus.size(); ++k)
            port.addItem (portsPresents.contains (portsVus[k]) ? portsVus[k] : portsVus[k] + utf8 (" (absent)"), k + 2);
    }
    port.setSelectedId (actif ? index + 2 : 1, juce::dontSendNotification);
}

void PluginEditor::timerCallback()
{
    const int courant = processor.emplacementCourant();
    for (int k = 0; k < PluginProcessor::nbEmplacements; ++k)
        emplacements[k].setToggleState (k == courant, juce::dontSendNotification);

    if ((valeur (processor, "mode") == 0) != dernierChef)
        griser();
    releverStyles();
    releverPorts (false); // la liste des ports n'est relue qu'a l'ouverture du menu (pas d'enumeration en boucle)

    // Selecteur ouvert : si la gamme, les sons, la longueur du cycle, la tonique ou l'emplacement changent (geste,
    // automation, preset), ce qu'il propose ne vaut plus : on le rouvre sur la meme case si elle est encore dans le
    // cycle, sinon on le ferme.
    const juce::String empreinte = juce::String (valeur (processor, "gamme")) + "/" + juce::String (valeur (processor, "sons"))
                                   + "/" + juce::String (valeur (processor, "accords")) + "/" + juce::String (valeur (processor, "tonique"))
                                   + "/" + juce::String (courant) + "/" + juce::String (valeur (processor, "chiffrage"))
                                   + "/" + juce::String (style.getSelectedId()) + "/" + juce::String (unPeu.getSelectedId());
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

    if (! selecteur.isVisible())
    {
        droz::ui::drawPanel (g, cadre, utf8 ("Cycle, rôles et sortie"));
        g.setColour (c::line);
        g.fillRect (filetRoles);
        g.fillRect (filetMelodie);
    }
    droz::ui::drawPanel (g, cadreListe, utf8 ("Progressions"));

    g.setColour (c::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (valeur (processor, "mode") == 0 ? utf8 ("Clic sur une case : on entend son accord et on le choisit. Clic sur une note : on l'entend seule.")
                                                : utf8 ("Clic sur une case : on entend son accord. Clic sur une note : on l'entend seule."),
                dessusCycle.withTrimmedRight (270), juce::Justification::centredLeft, true);

    // Filet entre l'instance (mode, role) et les reglages du chef.
    g.setColour (c::line);
    g.fillRect (juce::Rectangle<int> (mode.getRight() + m::gap, bande.getY(), 1, bande.getHeight()));

    g.setFont (droz::ui::caps (9.0f));
    for (const auto& l : libelles)
    {
        if (! l.controle->isVisible())
            continue;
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

    // La liste des progressions a droite du cycle, sur sa hauteur (le cadre secondaire et le selecteur gardent toute la
    // largeur) : un tiers de la largeur, de 280 a 380 pixels.
    const auto placerListe = [this] (juce::Rectangle<int>& zone)
    {
        const int l = juce::jlimit (280, 380, zone.getWidth() / 3);
        cadreListe = zone.removeFromRight (l);
        zone.removeFromRight (m::gap);
        liste.setBounds (cadreListe.reduced (m::gap).withTrimmedTop (18)); // sous le titre du cadre (drawPanel)
    };

    // Bande : a gauche l'instance (mode, puis role, l'un sous l'autre), un filet, puis les reglages du chef sur deux
    // rangees : tonique, gamme, style, Commune -> Rare ; graine et Nouvelle, emplacements.
    bande = area.removeFromTop (2 * (14 + m::row) + m::gap);
    {
        auto dessus = bande.withWidth (132);
        auto dessous = dessus.withTrimmedTop (14 + m::row + m::gap);
        colonne (dessus, dessus.getWidth(), &mode);
        colonne (dessous, dessous.getWidth(), &role);
    }
    auto haut = bande.withHeight (14 + m::row).withTrimmedLeft (132 + 2 * m::gap + 1);
    const int souple = haut.getWidth() - 72 - 4 * m::gap;
    colonne (haut, 72, &tonique);
    colonne (haut, souple * 30 / 100, &gamme);
    colonne (haut, souple * 19 / 100, &style);
    colonne (haut, souple * 19 / 100, &unPeu);
    colonne (haut, haut.getWidth(), &rang);

    // Seconde rangee, sous les reglages du chef : graine et Nouvelle (sous tonique et gamme), emplacements (sous style
    // et le rang).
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

    // Au-dessus du cycle : l'aide du clic a gauche, le reglage Chiffrage a droite, la ou se voit son effet (retours de
    // Fx sur le 0.0.4).
    dessusCycle = area.removeFromTop (m::row);
    {
        auto ligne = dessusCycle;
        chiffrage.setBounds (ligne.removeFromRight (170));
        ligne.removeFromRight (8);
        libelleDe (&chiffrage) = ligne.removeFromRight (84);
    }
    area.removeFromTop (8);

    // Une case choisie : le selecteur prend la place du cadre secondaire, a la hauteur qu'il lui faut, le cycle garde
    // le reste (jamais moins de 200 pixels). Rien ne se recouvre.
    const bool choix = selecteur.isVisible();
    for (juce::Component* x : std::initializer_list<juce::Component*> { &accords, &sons, &duree, &motif, &texture, &sortie, &temoin,
                                                                         &communes, &port, &clipBasse, &clipAccords, &clipArpege,
                                                                         &basseJeu, &basseApproche, &arpegeOrdre, &arpegeVitesse,
                                                                         &arpegeOctaves, &arpegeGate, &arpegeRedemarrage, &clipMelodie,
                                                                         &melodieDensite, &melodieAmbitus, &melodiePhrase, &melodieOrnements })
        x->setVisible (! choix);
    if (choix)
    {
        const int h = juce::jmin (selecteur.hauteurVoulue (area.getWidth()), area.getHeight() - m::gap - 200);
        selecteur.setBounds (area.removeFromBottom (juce::jmax (m::row + 20, h)));
        area.removeFromBottom (m::gap);
        placerListe (area);
        cycle.setBounds (area);
        return;
    }

    // Cadre secondaire en bas : accords, sons, duree, motif, texture, sortie, temoin ; les roles (basse, arpege) ; puis
    // les clips.
    cadre = area.removeFromBottom (m::gap + 18 + 4 * (14 + m::row + m::gap));
    auto interieur = cadre.reduced (m::gap);
    interieur.removeFromTop (18);
    auto ligne = interieur.removeFromTop (14 + m::row);
    const int l = (ligne.getWidth() - 6 * m::gap) / 7;
    colonne (ligne, l * 2 / 3, &accords);
    colonne (ligne, l, &sons);
    colonne (ligne, l, &duree);
    colonne (ligne, l * 7 / 6, &motif);
    colonne (ligne, l * 7 / 6, &texture);
    colonne (ligne, l, &sortie);
    colonne (ligne, ligne.getWidth(), &temoin);
    interieur.removeFromTop (m::gap);
    // Rangee des roles : basse (jeu, approche), un filet, arpege (ordre, vitesse, octaves, gate, redemarrage).
    {
        auto roles = interieur.removeFromTop (14 + m::row);
        const int u = (roles.getWidth() - 7 * m::gap - 1) / 8;
        colonne (roles, u * 13 / 10, &basseJeu);
        colonne (roles, u * 11 / 10, &basseApproche);
        filetRoles = roles.removeFromLeft (1).withTrimmedTop (4);
        roles.removeFromLeft (m::gap);
        colonne (roles, u * 13 / 10, &arpegeOrdre);
        colonne (roles, u, &arpegeVitesse);
        colonne (roles, u * 6 / 10, &arpegeOctaves);
        colonne (roles, u * 11 / 10, &arpegeGate);
        colonne (roles, roles.getWidth(), &arpegeRedemarrage);
    }
    interieur.removeFromTop (m::gap);
    // Rangee de la melodie (etape P) : densite, ambitus, phrase, ornements a gauche (sous la basse), un filet, puis les
    // notes communes et le port a droite.
    {
        auto rangee = interieur.removeFromTop (14 + m::row);
        const int u = (rangee.getWidth() - 7 * m::gap - 1) / 8;
        colonne (rangee, u * 13 / 10, &melodieDensite);
        colonne (rangee, u * 8 / 10, &melodieAmbitus);
        colonne (rangee, u * 8 / 10, &melodiePhrase);
        colonne (rangee, u * 12 / 10, &melodieOrnements);
        filetMelodie = rangee.removeFromLeft (1).withTrimmedTop (4);
        rangee.removeFromLeft (m::gap);
        // Notes communes et port se partagent le reste (220 et 260 pixels au plus).
        const int moitie = (rangee.getWidth() - m::gap) / 2;
        colonne (rangee, juce::jmin (moitie, 220), &communes);
        colonne (rangee, juce::jmin (rangee.getWidth(), 260), &port);
    }
    interieur.removeFromTop (m::gap);
    // Derniere rangee : un clip par role, alignes sur les menus.
    auto rangee = interieur.removeFromTop (14 + m::row);
    auto clips = rangee.withTrimmedTop (14);
    const int largeurClip = juce::jlimit (120, 168, (rangee.getWidth() - 3 * m::gap) / 4);
    for (auto* clip : { &clipBasse, &clipAccords, &clipArpege, &clipMelodie })
    {
        clip->setBounds (clips.removeFromLeft (largeurClip));
        clips.removeFromLeft (m::gap);
    }

    area.removeFromBottom (m::gap);
    placerListe (area);
    cycle.setBounds (area);
}
