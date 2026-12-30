// Interface de Compost : le bandeau des accords (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

//==============================================================================
Selecteur::Selecteur (PluginProcessor& p) : processor (p)
{
    setWantsKeyboardFocus (true);

    fermerBouton.setButtonText ("x");
    fermerBouton.setTooltip (utf8 ("Lâche la case sans rien changer (Échap). Les accords restent là, à écouter et à glisser."));
    fermerBouton.onClick = [this] { fermer(); };

    saisie.setTooltip (utf8 ("Chiffrage dans l'écriture affichée (réglage Chiffrage) : en classique, VII = sol majeur en la mineur et "
                             "bVII = VII abaissé ; en moderne, bVII = sol majeur en la mineur. L'autre écriture sert si celle-ci ne se lit "
                             "pas. Entrée : le garder à la case."));
    saisie.setTextToShowWhenEmpty (utf8 ("chiffrage"), c::dim);
    saisie.setFont (droz::ui::body (14.0f));
    saisie.onReturnKey = [this] { valider(); };
    saisie.onEscapeKey = [this] { fermer(); };

    // Etape CC (R7 de Fx) : la saisie, la duree, le motif et "x" de la case ouverte vivent dans la rangee du haut du
    // bandeau, a droite des suggestions : plus rien ne flotte sur la partition (aucune note cachee).
    addChildComponent (fermerBouton);
    addChildComponent (saisie);

    // Etape Y : duree et motif de cet accord (de la case ouverte). "Comme la progression" et "comme le role" : les
    // reglages Duree et Motif du role Accords.
    // Etape AA : en crans compacts (une rangee), du plus court au plus long apres "comme le cycle".
    static_assert (compost_plugin::nbDureesCase == 5);
    dureeCase.compact = true;
    dureeCase.options = { "Cycle", "1/2", "1", "2", "4" };
    dureeCase.curseur.setRange (0.0, compost_plugin::nbDureesCase - 1, 1.0);
    dureeCase.curseur.setDoubleClickReturnValue (true, 0.0);
    dureeCase.setTooltip (utf8 ("Durée de cet accord, en mesures : comme le cycle (réglage Durée des accords), ou 1/2, 1, 2, 4. "
                                "Les autres accords gardent la leur ; la portée montre chaque accord sur sa durée. Double-clic : comme le cycle."));
    motifCase.addItem (utf8 ("Motif : comme le rôle"), 1);
    {
        const auto noms = PluginProcessor::nomsDesMotifs();
        for (const auto& entree : compost_plugin::ordreDesMotifs (compost_plugin::baseEmbarquee()))
        {
            if (entree.rang < 0)
                motifCase.addSectionHeading (utf8 (entree.intitule.c_str()));
            else
                motifCase.addItem (utf8 ("Motif : ") + noms[entree.rang], entree.rang + 2);
        }
    }
    motifCase.setTooltip (utf8 ("Motif de cet accord : comme le rôle (réglage Motif des accords), ou un motif à lui (plaqué, "
                                "croches, skank...). Il se joue depuis le début de l'accord, sur toute sa durée."));
    dureeCase.curseur.onValueChange = [this] { dureeCase.repaint(); changerCase(); };
    motifCase.onChange = [this] { changerCase(); };
    addChildComponent (dureeCase);
    addChildComponent (motifCase);
    autresEmprunts.setTooltip (utf8 ("Les autres emprunts, qui ne tiennent pas dans la rangée : un choix fait entendre l'accord "
                                     "(et l'essaie sur la case ouverte, comme un clic sur un bouton)."));
    autresEmprunts.setWantsKeyboardFocus (false);
    autresEmprunts.setMouseClickGrabsKeyboardFocus (false);
    autresEmprunts.onClick = [this]
    {
        juce::PopupMenu menu;
        std::vector<juce::String> caches;
        for (const auto& x : ailleurs)
            if (! x.bouton->isVisible())
            {
                caches.push_back (x.chiffrage);
                menu.addItem (static_cast<int> (caches.size()), x.affiche, x.bouton->isEnabled(), x.bouton->getToggleState());
            }
        juce::Component::SafePointer<Selecteur> moi (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&autresEmprunts), [moi, caches] (int r)
        {
            if (moi != nullptr && r > 0 && r <= static_cast<int> (caches.size()))
                moi->cliquer (caches[static_cast<size_t> (r - 1)]);
        });
    };
    addChildComponent (autresEmprunts);
    // Etape CC : les notes de la tete qui ne tiennent pas, en menu (un choix fait entendre la note).
    autresPuces.setTooltip (utf8 ("Les autres notes de la voix dans cette case, qui ne tiennent pas dans la rangée : un choix la fait entendre."));
    autresPuces.setWantsKeyboardFocus (false);
    autresPuces.setMouseClickGrabsKeyboardFocus (false);
    autresPuces.onClick = [this]
    {
        juce::PopupMenu menu;
        std::vector<int> hauteurs;
        for (const auto& x : puces)
            if (! x.bouton->isVisible())
            {
                hauteurs.push_back (x.hauteur);
                menu.addItem (static_cast<int> (hauteurs.size()), x.texte, sorteTete == 1);
            }
        const int voix = roleTete == compost_plugin::partieBasse ? 0 : compost_plugin::voixTable - 1;
        juce::Component::SafePointer<Selecteur> moi (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&autresPuces), [moi, hauteurs, voix] (int r)
        {
            if (moi != nullptr && r > 0 && r <= static_cast<int> (hauteurs.size()))
                moi->processor.ecouterNote (voix, hauteurs[static_cast<size_t> (r - 1)]);
        });
    };
    addChildComponent (autresPuces);
    panneau.setVisible (false); // etape CC : plus de panneau sur la partition (garde vide pour l'editeur)
}

void Selecteur::montrerCase()
{
    if (caseOuverte < 0)
        return;
    const auto pc = processor.parCasesCourantes();
    dureeCase.curseur.setValue (pc.duree[static_cast<size_t> (caseOuverte)], juce::dontSendNotification);
    dureeCase.repaint();
    motifCase.setSelectedId (pc.motif[static_cast<size_t> (caseOuverte)] + 1, juce::dontSendNotification);
}

void Selecteur::changerCase()
{
    if (caseOuverte < 0)
        return;
    processor.reglerCase (caseOuverte, dureeCase.choisie(), juce::jmax (0, motifCase.getSelectedId() - 1));
    if (auto* parent = getParentComponent())
        parent->repaint(); // la marque de la case sur la portee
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
    ouvertA = juce::Time::getMillisecondCounter();
    annonce = false;
    message.clear();
    saisie.clear();
    recues = false;
    suggestions = {};

    compost_plugin::Reglages r;
    processor.reglagesDuChef (r);
    actuel = i >= 0 ? utf8 (r.chiffrage (i)) : juce::String();
    const auto& table = processor.tableAffichee();
    joue = i >= 0 && i < table.cases ? utf8 (table.chiffrages[i]) : juce::String();
    duMode = compost_plugin::accordsDuModeDe (compost_plugin::baseEmbarquee(), r);
    emprunts = compost_plugin::empruntsDe (compost_plugin::baseEmbarquee(), r);

    // Les suggestions : hors du fil de message (jusqu'a 0,5 s). Le resultat est depose dans le courrier et releve par
    // la minuterie ; une reponse d'une ouverture plus ancienne est ignoree. En attendant, les suggestions d'avant
    // restent affichees, attenuees (retour 8 de Fx du 04/12 : pas de clignotement).
    const int g = ++generation;
    calcul.removeAllJobs (false, 0); // un calcul d'une ouverture plus ancienne, pas encore commence, ne sert plus
    if (i >= 0)
    {
        enAttente = true;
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
    }
    else
    {
        stopTimer();
        enAttente = false;
        enTete.clear(); // sans case, pas de suggestion : la palette seule
    }

    saisie.setVisible (i >= 0);
    fermerBouton.setVisible (i >= 0);
    dureeCase.setVisible (i >= 0);
    motifCase.setVisible (i >= 0);
    if (surPanneau != nullptr)
        surPanneau();
    montrerCase();
    reconstruire();
    if (i >= 0 && isShowing())
        grabKeyboardFocus();
}

void Selecteur::fermer()
{
    const bool avait = caseOuverte >= 0;
    ouvrir (-1);
    if (avait && surFermeture != nullptr)
        surFermeture();
}

void Selecteur::dire (const juce::String& texte)
{
    message = texte;
    repaint();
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
    if (recues || caseOuverte < 0)
        return recues;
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
    enAttente = false;
    reconstruire();
    return true;
}

void Selecteur::valider()
{
    // Entree : le texte tape d'abord, sinon l'accord a l'essai ; rien : rien ne change.
    if (const auto texte = saisie.getText().trim(); texte.isNotEmpty())
        choisir (texte, true);
    else if (preselection.isNotEmpty())
        choisir (preselection, false, false);
}

void Selecteur::cliquer (const juce::String& chiffrage)
{
    // Sans case choisie : la palette, on entend seulement (poser se fait en glissant sur une case).
    if (caseOuverte < 0)
    {
        processor.ecouterChiffrage (chiffrage);
        return;
    }
    // Le geste unique (etape R, retour 10 de Fx, PALIER-4.md 2.1) : clic = entendre et essayer ; reclic sur l'accord a
    // l'essai = le garder ; clic sur l'accord garde (allume) = liberer la case.
    if (actuel.isNotEmpty() && chiffrage == actuel)
        choisir (chiffrage);
    else if (preselection.isNotEmpty() && chiffrage == preselection)
        choisir (chiffrage, false, false);
    else
        preselectionner (chiffrage);
}

void Selecteur::preselectionner (const juce::String& chiffrage)
{
    processor.ecouterChiffrage (chiffrage);
    preselection = chiffrage;
    message.clear();
    repaint();
}

void Selecteur::glisser (const juce::String& chiffrage, juce::Component& source)
{
    // On tire un accord vers la partition (retour 8 de Fx du 04/12) : on l'entend, et une petite carte suit la souris.
    // Cycle (la cible) le pose a la case ou on le lache.
    auto* conteneur = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (conteneur == nullptr || conteneur->isDragAndDropActive())
        return;
    processor.ecouterChiffrage (chiffrage);
    // A l'echelle de la page (la carte est un enfant de l'editeur, que l'hote met deja a l'echelle de l'ecran).
    const auto* parent = getParentComponent();
    const float e = juce::jlimit (0.5f, 4.0f, parent != nullptr ? std::sqrt (std::abs (parent->getTransform().getDeterminant())) : 1.0f);
    const int l = juce::roundToInt (72.0f * e), h = juce::roundToInt (28.0f * e);
    juce::Image carte (juce::Image::ARGB, l, h, true);
    {
        juce::Graphics g (carte);
        const auto fond = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (l), static_cast<float> (h)).reduced (1.0f);
        g.setColour (c::panel);
        g.fillRoundedRectangle (fond, m::corner * e);
        g.setColour (c::text);
        g.drawRoundedRectangle (fond, m::corner * e, 1.5f * e);
        g.setFont (droz::ui::body (15.0f * e));
        g.drawFittedText (afficher (chiffrage), carte.getBounds().reduced (4), juce::Justification::centred, 1);
    }
    conteneur->startDragging (juce::String (Cycle::prefixeAccord) + chiffrage, &source, juce::ScaledImage (carte), false);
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
        // Le selecteur reste sur la case et se remet a jour (retours de Fx sur le 0.0.5 : pas de fermeture automatique).
        // Plus tard, sur le fil de message : on est peut-etre dans le clic d'un bouton que la remise a jour detruit.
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
            if (moi != nullptr && moi->caseOuverte == i)
                moi->ouvrir (i);
        });
        return;
    }
    message = erreur;
    repaint();
}

juce::String Selecteur::afficher (const juce::String& classique) const
{
    return utf8 (compost_plugin::chiffrageAffiche (compost_plugin::baseEmbarquee(), processor.reglagesAffiches().gamme, // etape AI : le mode de la partie
                                                   classique.toStdString(), valeur (processor, "chiffrage") == 1));
}

Selecteur::Choix& Selecteur::ajouter (std::vector<Choix>& liste, const juce::String& chiffrage)
{
    Choix choix;
    choix.chiffrage = chiffrage;
    choix.affiche = afficher (chiffrage);
    choix.bouton = std::make_unique<BoutonTirable>();
    ++boutonsCrees;
    // Le texte du bouton passe en capitales dans l'habillage : le chiffrage, lui, garde sa casse (iv n'est pas IV).
    // On le dessine donc par-dessus, dans paint ; le bouton garde le cadre, le survol, l'etat allume.
    choix.bouton->setButtonText ({});
    choix.bouton->setClickingTogglesState (false);
    // Un seul geste (etape R) : clic = entendre et essayer, reclic = garder, clic sur l'accord garde = liberer. Un
    // double-clic est donc un essai puis un "garder". Le bouton ne prend pas le focus clavier : Entree reste au selecteur.
    choix.bouton->setWantsKeyboardFocus (false);
    choix.bouton->setMouseClickGrabsKeyboardFocus (false); // etape BA4 : Echap et Entree restent au selecteur, meme depuis le panneau
    choix.bouton->onClick = [this, chiffrage] { cliquer (chiffrage); };
    auto* source = choix.bouton.get();
    choix.bouton->tirer = [this, chiffrage, source] { glisser (chiffrage, *source); };
    addAndMakeVisible (*choix.bouton); // etape CC : les suggestions en tete du bandeau, la palette dessous
    liste.push_back (std::move (choix));
    return liste.back();
}

void Selecteur::regler (Choix& choix, const juce::String& aide)
{
    const bool fixe = caseOuverte >= 0 && actuel.isNotEmpty() && choix.chiffrage == actuel;
    choix.bouton->setToggleState (fixe, juce::dontSendNotification);
    choix.bouton->setTooltip (fixe ? utf8 ("Gardé à cette case. Clic : libère la case (rendue à la progression choisie).") : aide);
}

void Selecteur::reconstruire()
{
    // Rien ne clignote : les boutons du mode et des emprunts ne sont refaits que si leur liste (ou l'ecriture) change,
    // sinon seul leur etat est mis a jour (un clic commence pendant le calcul n'est pas perdu) ; les suggestions d'avant
    // restent, attenuees, jusqu'a l'arrivee des nouvelles.
    const bool erreur = recues && ! suggestions.erreur.empty();
    const bool palette = caseOuverte < 0;
    const juce::String geste = palette ? utf8 ("Clic : l'entendre. Glisser sur une case de la partition : le poser.")
                                       : utf8 ("Clic : l'entendre et l'essayer ; reclic : le garder. Glisser sur une case : le poser.");

    if (recues)
    {
        // Les suggestions du moteur, les plus probables d'abord.
        enTete.clear();
        if (! erreur)
            for (const auto& s : suggestions.accords)
            {
                if (static_cast<int> (enTete.size()) >= suggestionsTete) // etape CC : celles qui tiennent dans la tete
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
                aide << ". " << geste;
                auto& choix = ajouter (enTete, utf8 (s.chiffrage));
                choix.probabilite = s.probabilite;
                regler (choix, aide);
            }
    }
    else
        for (auto& choix : enTete) // celles d'avant : attenuees, pas cliquables (elles valaient pour une autre case)
        {
            choix.bouton->setEnabled (false);
            choix.bouton->setToggleState (caseOuverte >= 0 && actuel.isNotEmpty() && choix.chiffrage == actuel, juce::dontSendNotification);
        }

    // Les listes voulues. Un accord fixe absent des listes (tape a la main : "V7/ii", ou un quatre sons en triades)
    // entre en tete des emprunts, allume, pour qu'un clic le libere.
    juce::StringArray voulusMode, voulusAilleurs;
    for (const auto& x : duMode)
        voulusMode.add (utf8 (x));
    bool present = false;
    for (const auto& x : duMode)
        present = present || utf8 (x) == actuel;
    for (const auto& e : emprunts)
        present = present || utf8 (e.chiffrage) == actuel;
    if (! palette && actuel.isNotEmpty() && ! present)
        voulusAilleurs.add (actuel);
    for (const auto& e : emprunts)
        voulusAilleurs.add (utf8 (e.chiffrage));

    const auto memes = [] (const std::vector<Choix>& liste, const juce::StringArray& voulus)
    {
        if (static_cast<int> (liste.size()) != voulus.size())
            return false;
        for (int k = 0; k < voulus.size(); ++k)
            if (liste[static_cast<size_t> (k)].chiffrage != voulus[k])
                return false;
        return true;
    };
    const int ecriture = valeur (processor, "chiffrage") + 2 * processor.reglagesAffiches().gamme; // etape AI : le mode de la partie
    if (ecriture != modeAffiche || ! memes (mode, voulusMode))
    {
        mode.clear();
        for (const auto& x : voulusMode)
            ajouter (mode, x);
    }
    if (ecriture != modeAffiche || ! memes (ailleurs, voulusAilleurs))
    {
        ailleurs.clear();
        for (const auto& x : voulusAilleurs)
            ajouter (ailleurs, x);
    }
    modeAffiche = ecriture;

    // Les accords du mode, a place fixe (ordre des degres) : on les retrouve toujours au meme endroit. Ceux que le
    // moteur ne peut pas poser a cette case (voisine identique, garde) sont grises.
    for (auto& choix : mode)
    {
        double p = -1.0;
        for (const auto& s : suggestions.accords)
            if (utf8 (s.chiffrage) == choix.chiffrage)
                p = s.probabilite;
        juce::String aide;
        if (palette || ! recues || erreur)
            aide << utf8 ("Accord du mode. ") << geste;
        else if (p >= 0.0)
            aide << utf8 ("Accord du mode, ") << pourcent (p) << utf8 (" à cette case. ") << geste;
        else
            aide << utf8 ("Accord du mode que le moteur ne pose pas à cette case (même accord qu'une voisine fixée, ou impossible ici).");
        regler (choix, aide);
        choix.bouton->setEnabled (choix.bouton->getToggleState() || palette || ! recues || erreur || p >= 0.0); // l'accord fixe reste cliquable : il libere
    }
    {
        const int decalage = voulusAilleurs.size() - static_cast<int> (emprunts.size()); // 1 : l'accord fixe en tete
        for (int k = 0; k < static_cast<int> (ailleurs.size()); ++k)
        {
            juce::String aide;
            if (k >= decalage)
                aide << utf8 ("Hors du mode : ") << utf8 (emprunts[static_cast<size_t> (k - decalage)].origine) << ". " << geste
                     << utf8 (" Le moteur garde la conduite des voix.");
            regler (ailleurs[static_cast<size_t> (k)], aide);
        }
    }

    // Une preselection que les suggestions arrivees grisent (le moteur ne la pose pas a cette case) est oubliee.
    for (const auto* liste : { &enTete, &mode, &ailleurs })
        for (const auto& x : *liste)
            if (preselection.isNotEmpty() && x.chiffrage == preselection && ! x.bouton->isEnabled() && ! enAttente)
                preselection.clear();

    refairePuces();
    resized();
    repaint();
}

namespace
{
// Etape CC : le nom d'une frappe General MIDI (portee de batterie, Cycle : hauteur = numero de l'instrument).
// Etape CF : le nom d'un FX (36 a 41).
juce::String nomDeFrappeFx (int n)
{
    switch (n)
    {
        case 36: return "Impact";
        case 37: return utf8 ("Coup inversé");
        case 38: return "Roulement";
        case 39: return utf8 ("Montée");
        case 40: return "Bruit montant";
        case 41: return "Bruit descendant";
        case 42: return utf8 ("Écho"); // etape DB
        case 43: return "Coupure";
        case 44: return "Descente";
        case 45: return "Balayage";
        default: return juce::String (n);
    }
}

juce::String nomDeFrappe (int n)
{
    switch (n)
    {
        case 35: case 36: return utf8 ("Grosse caisse");
        case 37: return utf8 ("Bord");
        case 38: case 40: return utf8 ("Caisse claire");
        case 39: return utf8 ("Clap");
        case 42: return utf8 ("Charley");
        case 44: return utf8 ("Charley pied");
        case 46: return utf8 ("Charley ouvert");
        case 49: case 57: return utf8 ("Crash");
        case 51: case 59: return utf8 ("Ride");
        case 53: return utf8 ("Cloche ride");
        case 54: return utf8 ("Tambourin");
        case 56: return utf8 ("Cloche");
        case 41: case 43: case 45: case 47: case 48: case 50: return utf8 ("Tom");
        default: return utf8 ("Frappe ") + juce::String (n);
    }
}
} // namespace

void Selecteur::suivreRole()
{
    // La voix affichee (clic sur une portee) ou la partition (nouvelle composition) ont change : la tete suit.
    if (caseOuverte < 0)
        return;
    const int vu = processor.roleAfficheVu();
    const auto numero = processor.tableAffichee().numero;
    if (vu != roleTete || (sorteTete != 0 && (numero != numeroTete || cleDesLignes() != cleTete)))
    {
        refairePuces();
        resized();
        repaint();
    }
}

juce::String Selecteur::cleDesLignes() const
{
    // Ce dont depend la ligne jouee d'une voix, en plus de la table : les notes communes tenues et la mesure.
    return juce::String (valeur (processor, "communes")) + "/" + juce::String (valeur (processor, "communes_basse")) + "/"
           + juce::String (processor.vuMesureNoires.load());
}

void Selecteur::refairePuces()
{
    // Etape CC (R7 de Fx) : la tete du bandeau selon la voix affichee. Accords et Nappe : les accords suggeres par le
    // moteur (cartes). Basse, Arpege, Melodie, Contrechant : les notes que la voix joue dans la case, du grave a l'aigu
    // (clic : l'entendre). Batterie : ses frappes dans la case, avec leur nombre.
    const int vu = processor.roleAfficheVu();
    roleTete = vu;
    numeroTete = processor.tableAffichee().numero;
    sorteTete = vu == compost_plugin::partieAccords || vu == compost_plugin::partieNappe ? 0
              : (vu == compost_plugin::partieBatterie || vu == compost_plugin::partieFx ? 2 : 1); // etape CF : les FX en frappes
    puces.clear();
    autresPuces.setVisible (false);
    for (auto& choix : enTete)
        choix.bouton->setVisible (sorteTete == 0);
    if (caseOuverte < 0 || sorteTete == 0 || notesDeCase == nullptr)
        return;
    auto notes = notesDeCase (vu, caseOuverte);
    cleTete = cleDesLignes();
    if (sorteTete == 1)
        std::sort (notes.begin(), notes.end(), [] (const NoteDeCase& a, const NoteDeCase& b) { return a.hauteur < b.hauteur; });
    for (const auto& note : notes)
    {
        const int hauteur = note.hauteur, nombre = note.nombre;
        Puce x;
        x.hauteur = hauteur;
        x.nombre = nombre;
        if (sorteTete == 1)
            x.texte = note.nom; // ecrit comme la portee (octaves a la francaise : La3 = 440 Hz, bemols selon le ton)
        else
            x.texte = (vu == compost_plugin::partieFx ? nomDeFrappeFx (hauteur) : nomDeFrappe (hauteur)) + utf8 (" ×") + juce::String (nombre);
        x.bouton = std::make_unique<juce::TextButton>();
        x.bouton->setButtonText ({}); // le texte est dessine par-dessus (l'habillage passerait en capitales)
        x.bouton->setWantsKeyboardFocus (false);
        x.bouton->setMouseClickGrabsKeyboardFocus (false);
        if (sorteTete == 1)
        {
            const int voix = vu == compost_plugin::partieBasse ? 0 : compost_plugin::voixTable - 1;
            x.bouton->onClick = [this, voix, hauteur] { processor.ecouterNote (voix, hauteur); };
            x.bouton->setTooltip (utf8 ("Note de ") + utf8 (nomDePortee (vu)) + utf8 (" dans cette case, jouée ") + juce::String (nombre)
                                  + utf8 (" fois. Clic : l'entendre seule. Pour la changer : la portée (glisser une note des Accords) ou "
                                          "le menu de motifs sous le nom de la voix."));
        }
        else
        {
            x.bouton->setTooltip (vu == compost_plugin::partieFx
                                      ? utf8 ("FX dans cette case (note ") + juce::String (hauteur)
                                            + utf8 (", canal 8). Ils suivent la forme : le jeu, sous le nom de la voix, et les parties voisines.")
                                      : utf8 ("Frappes de la batterie dans cette case (General MIDI ") + juce::String (hauteur)
                                            + utf8 (", canal 10). Pour les changer : le patron, sous le nom de la voix."));
            x.bouton->setEnabled (false); // a lire : la pre-ecoute n'a pas de son de batterie
        }
        addAndMakeVisible (*x.bouton);
        puces.push_back (std::move (x));
    }
}

namespace
{
constexpr int libelleSelecteur = 108; // etape BA4 : "Palette / d'accords", sur deux lignes, a gauche de la rangee
constexpr int largeurCarte = 80, largeurMode = 42, largeurEmprunt = 48;
} // namespace

void Selecteur::placer (std::vector<Choix>& liste, juce::Rectangle<int> premiere, juce::Rectangle<int> seconde, int largeur)
{
    // Deux rangees de boutons au plus ; ce qui ne tient plus est cache (reste la saisie), jamais ecrase.
    auto* ligne = &premiere;
    for (auto& choix : liste)
    {
        if (ligne->getWidth() < largeur && ligne == &premiere)
            ligne = &seconde;
        const bool tient = ligne->getWidth() >= largeur;
        choix.bouton->setVisible (tient);
        if (tient)
        {
            choix.bouton->setBounds (ligne->removeFromLeft (largeur));
            ligne->removeFromLeft (4);
        }
    }
}

void Selecteur::resized()
{
    // Etape CC (R7 de Fx) : deux rangees. Etape DG (Fx, 30/12/2026) : la palette en haut, les suggestions dessous. La palette
    // (comme a l'etape BA4) : les accords de la gamme et les emprunts cote a cote, chaque groupe sous son intitule ; ce qui ne
    // tient pas passe en "+N". Les suggestions (la tete) : leur titre a gauche, celles de la case selon la voix affichee, puis a
    // droite la duree, le motif et la saisie de la case.
    auto tout = getLocalBounds().reduced (m::gap, 6);
    auto zone = tout.removeFromTop (14 + 26);
    tout.removeFromTop (6);
    auto haut = tout.removeFromTop (14 + 26);

    libelleTete = haut.removeFromLeft (libelleSelecteur);
    haut.removeFromLeft (8);
    {
        // La case ouverte, a droite : intitules au-dessus (dessines par paint), controles a la meme hauteur, "x" au bout.
        const bool ouverte = caseOuverte >= 0;
        auto droite = haut.removeFromRight (ouverte ? 176 + 8 + 168 + 8 + 96 + 8 + 24 : 0);
        libelleCase = droite.removeFromTop (14);
        auto r = droite.removeFromTop (m::row);
        dureeCase.setBounds (r.removeFromLeft (176));
        r.removeFromLeft (8);
        motifCase.setBounds (r.removeFromLeft (168));
        r.removeFromLeft (8);
        saisie.setBounds (r.removeFromLeft (96));
        r.removeFromLeft (8);
        fermerBouton.setBounds (r.removeFromLeft (24));
        haut.removeFromRight (m::gap);
    }
    zoneDetail = haut.removeFromTop (14);
    zoneEnTete = haut.removeFromTop (26);
    {
        auto cartes = zoneEnTete;
        for (auto& choix : enTete)
        {
            const bool tient = sorteTete == 0 && cartes.getWidth() >= largeurCarte;
            choix.bouton->setVisible (tient);
            if (tient)
            {
                choix.bouton->setBounds (cartes.removeFromLeft (largeurCarte));
                cartes.removeFromLeft (4);
            }
        }
        // Les notes ou frappes, a la largeur de leur nom ; celles qui ne tiennent pas : "+N" au bout (un menu).
        auto place = zoneEnTete;
        int largeurs = 0;
        for (const auto& x : puces)
            largeurs += juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), x.texte)) + 18 + 4;
        if (largeurs > place.getWidth() + 4)
            autresPuces.setBounds (place.removeFromRight (44));
        int cachees = 0;
        for (auto& x : puces)
        {
            const int l = juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), x.texte)) + 18;
            const bool tient = cachees == 0 && place.getWidth() >= l;
            x.bouton->setVisible (tient);
            cachees += tient ? 0 : 1;
            if (tient)
            {
                x.bouton->setBounds (place.removeFromLeft (l));
                place.removeFromLeft (4);
            }
        }
        autresPuces.setButtonText ("+" + juce::String (cachees));
        autresPuces.setVisible (cachees > 0);
    }

    libelleEnTete = zone.removeFromLeft (libelleSelecteur);
    zone.removeFromLeft (8);
    auto intitules = zone.removeFromTop (14);
    auto rangee = zone.removeFromTop (26);
    const int lMode = 7 * (largeurMode + 4) - 4;
    libelleMode = intitules.removeFromLeft (lMode);
    placer (mode, rangee.removeFromLeft (lMode + 4), {}, largeurMode);
    intitules.removeFromLeft (m::gap + 4);
    rangee.removeFromLeft (m::gap);
    libelleEmprunts = intitules;
    libelleSaisie = {};
    zoneEmprunts = rangee;
    // Etape BA4 : ce qui ne tient pas passe dans le menu "+N" au bout de la rangee (16 emprunts au plus).
    const int tiennent = (rangee.getWidth() + 4) / (largeurEmprunt + 4);
    const bool debordent = static_cast<int> (ailleurs.size()) > tiennent;
    auto place = rangee;
    if (debordent)
        autresEmprunts.setBounds (place.removeFromRight (44));
    placer (ailleurs, place, {}, largeurEmprunt);
    int caches = 0;
    for (const auto& x : ailleurs)
        caches += x.bouton->isVisible() ? 0 : 1;
    autresEmprunts.setButtonText ("+" + juce::String (caches));
    autresEmprunts.setVisible (caches > 0);
}

juce::String Selecteur::detail() const
{
    if (message.isNotEmpty())
        return message;
    juce::String t;
    if (caseOuverte < 0)
        return t;
    if (preselection.isNotEmpty())
        t << utf8 ("À l'essai : ") << afficher (preselection) << utf8 (". Recliquer pour le garder (ou Entrée).");
    else if (actuel.isNotEmpty())
        t << utf8 ("Gardée : ") << afficher (actuel) << utf8 (". Cliquer l'accord allumé la libère.");
    else
        t << utf8 ("Libre") << (joue.isNotEmpty() ? utf8 (" : ") + afficher (joue) : juce::String())
          << utf8 (". Clic : essayer ; reclic : garder.");
    const bool caches = std::any_of (ailleurs.begin(), ailleurs.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); })
                        || std::any_of (mode.begin(), mode.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); });
    if (caches)
        t << utf8 (" D'autres accords : taper le chiffrage.");
    return t;
}

void Selecteur::paint (juce::Graphics& g)
{
    const auto fond = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (fond, m::corner);
    g.setColour (c::line);
    g.drawRoundedRectangle (fond.reduced (0.5f), m::corner, 1.0f);
    // Un filet entre la tete (la case) et la palette.
    g.setColour (c::line);
    g.fillRect (juce::Rectangle<int> (m::gap, 6 + 14 + 26 + 2, getWidth() - 2 * m::gap, 1));

    // Les titres, a gauche de chaque rangee (etape BA4) : "SUGGESTIONS" (la case), "PALETTE / D'ACCORDS".
    g.setFont (droz::ui::policeLibelle (13.0f)); // etape AB2 : titres de zone en capitales 12 (PALIER-5.md 3.3)
    g.setColour (caseOuverte >= 0 ? c::text : c::dim);
    g.drawText (droz::ui::libelle (utf8 ("Suggestions")), libelleTete.withTrimmedTop (14).withHeight (26), juce::Justification::centredLeft);
    g.setColour (c::text);
    g.drawText (droz::ui::libelle (utf8 ("Palette")), libelleEnTete.withSizeKeepingCentre (libelleEnTete.getWidth(), 32).withHeight (16),
                juce::Justification::centredLeft);
    g.drawText (droz::ui::libelle (utf8 ("d'accords")), libelleEnTete.withSizeKeepingCentre (libelleEnTete.getWidth(), 32).withTrimmedTop (16),
                juce::Justification::centredLeft);
    // Etape BA3 (PALIER-5.md 8) : "Dans la gamme · La eolien" et "Hors gamme · dominantes secondaires et emprunts", en texte
    // de 12 (le nom du groupe en clair, la precision en gris).
    const auto intitule = [&g] (juce::Rectangle<int> zone, const juce::String& nom, const juce::String& suite)
    {
        const auto police = droz::ui::body (13.0f);
        g.setFont (police);
        g.setColour (c::text);
        const int l = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, nom)) + 1;
        g.drawText (nom, zone.removeFromLeft (l), juce::Justification::centredLeft, false);
        g.setColour (c::dim);
        g.drawText (utf8 (" · ") + suite, zone, juce::Justification::centredLeft, true);
    };
    {
        const auto& noms = PluginProcessor::nomsDesNotes();
        const int t = valeur (processor, "tonique"), gm = valeur (processor, "gamme");
        const auto ton = (t >= 0 && t < noms.size() ? noms[t] : juce::String()) + " "
                         + (gm >= 0 && gm < compost_plugin::nbModes ? PluginProcessor::nomsDesModes()[gm].toLowerCase() : juce::String());
        intitule (libelleMode, utf8 ("Dans la gamme"), ton.trim());
        // Le message d'un glisser refuse (sans case ouverte) prend la place de la precision des emprunts.
        intitule (libelleEmprunts, utf8 ("Hors gamme"), message.isNotEmpty() && caseOuverte < 0 ? message : utf8 ("dominantes secondaires et emprunts · à glisser sur une case"));
    }
    if (ailleurs.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (utf8 ("Aucun emprunt pour cette gamme."), zoneEmprunts, juce::Justification::centredLeft);
    }

    // La tete : sans case, ce qu'un clic y montrera ; avec une case, "Case n · accords / notes de X / frappes" et son etat.
    g.setFont (droz::ui::body (14.0f));
    if (caseOuverte < 0)
    {
        g.setColour (c::dim);
        g.drawFittedText (utf8 ("Clic sur une case de la partition : ses suggestions ici, selon la voix affichée (accords, notes ou frappes)."),
                          zoneEnTete, juce::Justification::centredLeft, 1, 0.85f);
        return;
    }
    {
        const int vu = roleTete;
        juce::String nom = utf8 ("Case ") + juce::String (caseOuverte + 1);
        nom << (sorteTete == 0 ? utf8 (" · accords") : sorteTete == 1 ? utf8 (" · notes de ") + utf8 (nomDePortee (vu)) : utf8 (" · frappes"));
        juce::String etat;
        if (sorteTete == 0)
            etat = detail();
        else
        {
            etat = sorteTete == 1 ? utf8 ("clic sur une note : l'entendre seule") : utf8 ("à lire : le patron les donne");
            if (message.isNotEmpty())
                etat = message;
            else if (actuel.isNotEmpty())
                etat << utf8 (" · accord gardé : ") << afficher (actuel);
        }
        intitule (zoneDetail, nom, etat);
        auto l = libelleCase;
        g.setFont (droz::ui::body (13.0f));
        g.setColour (c::dim);
        g.drawText (utf8 ("Durée de cet accord"), dureeCase.getBounds().withY (l.getY()).withHeight (14), juce::Justification::centred, false);
        g.drawText (utf8 ("Motif de cet accord"), motifCase.getBounds().withY (l.getY()).withHeight (14), juce::Justification::centred, false);
        g.drawText (utf8 ("Ou taper"), saisie.getBounds().withY (l.getY()).withHeight (14), juce::Justification::centred, false);
    }
    g.setFont (droz::ui::body (14.0f));
    g.setColour (c::dim);
    if (sorteTete == 0)
    {
        if (enTete.empty() && ! recues && annonce)
            g.drawText (utf8 ("Le moteur classe les accords de cette case..."), zoneEnTete, juce::Justification::centredLeft);
        else if (recues && ! suggestions.erreur.empty())
            g.drawFittedText (utf8 ("Pas de suggestion : ") + utf8 (suggestions.erreur), zoneEnTete, juce::Justification::centredLeft, 2);
    }
    else if (puces.empty())
        g.drawText (utf8 ("Cette voix se tait dans cette case."), zoneEnTete, juce::Justification::centredLeft);
}

void Selecteur::ecrireChoix (juce::Graphics& g, const Choix& choix) const
{
    // Le chiffrage de chaque bouton, en gardant sa casse ; le bouton allume (case fixee ici) est plein orange. Une
    // carte de suggestion porte aussi son pourcentage, a droite.
    const auto& b = *choix.bouton;
    const float alpha = b.isEnabled() ? 1.0f : 0.35f;
    auto zone = b.getBounds().reduced (4, 0);
    if (choix.probabilite >= 0.0)
    {
        g.setColour ((b.getToggleState() ? c::background : c::dim).withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (13.0f));
        g.drawText (pourcent (choix.probabilite), zone.removeFromRight (32), juce::Justification::centredRight);
    }
    g.setColour ((b.getToggleState() ? c::background : c::text).withMultipliedAlpha (alpha));
    g.setFont (droz::ui::body (14.0f));
    g.drawFittedText (choix.affiche, zone, juce::Justification::centred, 1);
    if (preselection.isNotEmpty() && choix.chiffrage == preselection && ! b.getToggleState() && b.isEnabled())
    {
        g.setColour (c::text);
        g.drawRoundedRectangle (b.getBounds().toFloat().reduced (0.5f), m::corner, m::stroke);
    }
}

void Selecteur::paintOverChildren (juce::Graphics& g)
{
    // Etape CC : les cartes de suggestion (filet de probabilite sous chacune) et les notes ou frappes de la tete.
    const float attenue = enAttente ? 0.35f : 1.0f;
    for (const auto& choix : enTete)
    {
        if (! choix.bouton->isVisible())
            continue;
        const auto piste = juce::Rectangle<float> (static_cast<float> (choix.bouton->getX()), static_cast<float> (choix.bouton->getBottom()) + 2.0f,
                                                   static_cast<float> (choix.bouton->getWidth()), m::stroke);
        g.setColour (c::line.withMultipliedAlpha (attenue));
        g.fillRect (piste);
        g.setColour (c::valeur.withMultipliedAlpha (attenue));
        g.fillRect (piste.withWidth (piste.getWidth() * (float) juce::jlimit (0.0, 1.0, choix.probabilite)));
        ecrireChoix (g, choix);
    }
    g.setFont (droz::ui::body (14.0f));
    for (const auto& x : puces)
        if (x.bouton->isVisible())
        {
            g.setColour (sorteTete == 2 ? c::dim : Cycle::couleurVoix (roleTete));
            g.drawText (x.texte, x.bouton->getBounds(), juce::Justification::centred, false);
        }
    for (const auto* liste : { &mode, &ailleurs })
        for (const auto& choix : *liste)
            if (choix.bouton->isVisible())
                ecrireChoix (g, choix);
}

bool Selecteur::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey && caseOuverte >= 0)
    {
        fermer();
        return true;
    }
    if (k == juce::KeyPress::returnKey && caseOuverte >= 0)
    {
        valider();
        return true;
    }
    return false;
}
