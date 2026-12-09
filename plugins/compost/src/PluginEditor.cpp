// Interface de Compost : la fenetre : construction, placement, minuterie (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      cycle (p),
      selecteur (p),
      liste (p)
{
    processor.rafraichirTableAffichee(); // etape AA : cache de la table avant le premier dessin
    addAndMakeVisible (contenu);
    contenu.peindre = [this] (juce::Graphics& g) { peindre (g); };
    auto& ici = contenu;

    contenu.clic = [this] (juce::Point<int> position)
    {
        ouvrirPreferences (false); // etape BA1 : un clic ailleurs referme le panneau des Preferences
        // Le nom d'un role, dans le bandeau des motifs : ses reglages s'affichent (comme un clic sur sa portee, etape AA).
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (zonesRoles[static_cast<size_t> (r)].contains (position))
                processor.afficherRole (r);
        if (zoneMorceau.contains (position) && valeur (processor, "mode") == 0) // etape BA3 : MORCEAU replie ou deplie
            replierMorceau (! processor.morceauReplie.load());
    };
    // Etape AB2 : plus de double-clic sur le nom d'un role (il changeait le role joue) : seul le menu "joue" le change.

    contenu.aide = [this] (juce::Point<int> position)
    {
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (zonesRoles[static_cast<size_t> (r)].contains (position))
                return utf8 ("Clic : les réglages de ") + utf8 (nomDuRole (r)) + utf8 (" s'affichent dessous. Le rôle joué par cette piste "
                             "(marque orange) se choisit en haut, « joue ».");
        if (zoneMorceau.contains (position) && valeur (processor, "mode") == 0)
            return processor.morceauReplie.load() ? utf8 ("Clic : déplie le morceau (tonalité, progression, forme et parties).")
                                                  : utf8 ("Clic : replie le morceau en une ligne (la partition gagne la place).");
        return juce::String();
    };

    // groupes : des intitules dans le menu (nom, nombre d'options), dans l'ordre des valeurs du reglage ; libelle nul :
    // pas de libelle au-dessus (bandeau des motifs : le nom du role est dessine a part).
    using Groupes = std::initializer_list<std::pair<const char*, int>>;
    const auto menu = [&] (juce::ComboBox& boite, const char* id, const char* libelle, const char* aide, Groupes groupes = {})
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)); choix != nullptr && groupes.size() > 0)
        {
            int k = 0;
            for (const auto& groupe : groupes)
            {
                boite.addSectionHeading (utf8 (groupe.first));
                for (int j = 0; j < groupe.second && k < choix->choices.size(); ++j, ++k)
                    boite.addItem (choix->choices[k], k + 1);
            }
            jassert (k == choix->choices.size());
        }
        else if (choix != nullptr)
            boite.addItemList (choix->choices, 1);
        else if (auto* entier = dynamic_cast<juce::AudioParameterInt*> (p.apvts.getParameter (id)); entier != nullptr && boite.getNumItems() == 0)
            for (int v = entier->getRange().getStart(); v <= entier->getRange().getEnd(); ++v)
                boite.addItem (juce::String (v), v - entier->getRange().getStart() + 1); // deja rempli (etendue) : garde ses textes
        boite.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (boite);
        attachesMenus.push_back (std::make_unique<AttacheMenu> (p.apvts, id, boite));
        if (libelle != nullptr)
            libelles.push_back ({ utf8 (libelle), &boite, {} });
    };
    const auto curseur = [&] (juce::Slider& s, const char* id, const char* libelle, const char* aide, int largeurTexte)
    {
        s.setTextBoxStyle (s.getTextBoxPosition(), false, largeurTexte, m::row);
        s.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (s);
        attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, id, s)); // double-clic : valeur par defaut
        libelles.push_back ({ utf8 (libelle), &s, {} });
    };
    // Curseur a crans (retour 7) : les options du parametre, ou des noms courts donnes ici (l'info-bulle dit tout).
    const auto crans = [&] (Crans& x, const char* id, const char* libelle, const char* aide, juce::StringArray options = {})
    {
        if (options.isEmpty())
        {
            if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
                options = choix->choices;
            else if (auto* entier = dynamic_cast<juce::AudioParameterInt*> (p.apvts.getParameter (id)))
                for (int v = entier->getRange().getStart(); v <= entier->getRange().getEnd(); ++v)
                    options.add (juce::String (v));
        }
        x.options = options;
        x.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (x);
        attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, id, x.curseur)); // double-clic : defaut
        x.curseur.onValueChange = [&x] { x.repaint(); };
        libelles.push_back ({ utf8 (libelle), &x, {} });
    };

    // Bandeau superieur (etape W) : les reglages essentiels de l'instance. Le role joue : le menu "joue" de l'en-tete (AB2).
    crans (mode, "mode", "Instance",
           "Chef : compose la progression et l'impose. Pupitre : joue la partie de son rôle (choisi à côté, « Joue ») ; sa "
           "portée est ouverte, les autres repliées (un clic en ouvre une et montre ses réglages, ce qu'on y change va au "
           "chef). La bulle : le nombre de pupitres reliés au chef. Défaut : Chef.");
    {
        // Etape AB2 (question 1 du 05/12, reponse de Fx : a) : le role JOUE, dans l'en-tete a droite du titre. C'est le
        // seul geste qui le change ; cliquer une portee l'affiche seulement.
        for (const int r : Cycle::ordre)
            joue.addItem (utf8 (nomDePortee (r)), r + 1);
        // Etape BA1 (PALIER-5.md 8) : "Envoie" (le reglage sortie) fusionne dans ce menu : les roles, puis "Tous les roles".
        joue.addSeparator();
        joue.addItem (utf8 ("Tous les rôles"), idTousLesRoles);
        joue.setTooltip (utf8 ("Le rôle que joue cette piste : sa partie sort en MIDI, sur son canal (marque orange sur sa portée). "
                               "« Tous les rôles » : chaque rôle posé et non muet sort sur son canal (basse 1, accords 2, arpège 3, "
                               "mélodie 4, nappe 5, contrechant 6, batterie 10), pour une seule piste qui joue tout. C'est le seul "
                               "endroit qui le change : cliquer une portée montre seulement ses réglages. Sur un chef, un rôle sans "
                               "portée est grisé. Défaut : Accords."));
        joue.onChange = [this]
        {
            const int id = joue.getSelectedId();
            const auto sortieVaut = [this] (float v)
            {
                if (auto* x = processor.apvts.getParameter ("sortie"); x != nullptr && std::abs (x->getValue() - v) > 0.5f)
                {
                    x->beginChangeGesture();
                    x->setValueNotifyingHost (v);
                    x->endChangeGesture();
                }
            };
            if (id == idTousLesRoles)
            {
                sortieVaut (1.0f);
                adapter();
            }
            else if (id > 0)
            {
                sortieVaut (0.0f);
                if (id - 1 != processor.roleDeLaPiste())
                    cycle.jouerRole (id - 1);
                adapter();
            }
        };
        ici.addAndMakeVisible (joue);
        libelles.push_back ({ utf8 ("Joue"), &joue, {} });
        plus.setButtonText (utf8 ("Plus"));
        plus.setClickingTogglesState (false);
        plus.setTooltip (utf8 ("Les réglages avancés du rôle affiché, sur une rangée dessous. Ouvert ou fermé, c'est gardé pour chaque "
                               "rôle avec le morceau. Rien n'est perdu : un réglage replié garde sa valeur et ses automations."));
        plus.onClick = [this]
        {
            const int r = processor.roleAfficheVu();
            processor.ouvrirPlus (r, ! processor.plusOuvert (r));
            adapter();
        };
        ici.addAndMakeVisible (plus);
        // Etape AK : les messages de controle du role affiche, derriere "Plus", a la place des autres reglages avances.
        boutonCC.setClickingTogglesState (false);
        boutonCC.setTooltip (utf8 ("Messages de contrôle (CC) du rôle affiché : sa courbe, son numéro et le ducking sur la grosse "
                                   "caisse, à la place des autres réglages avancés. « Retour » les rend. Rien n'est perdu."));
        boutonCC.onClick = [this]
        {
            const int r = processor.roleAfficheVu();
            if (r >= 0 && r < compost_plugin::rolesMessages)
                messagesOuverts ^= 1 << r;
            adapter();
        };
        ici.addAndMakeVisible (boutonCC);
        libelles.push_back ({ utf8 ("Messages"), &boutonCC, {} });
    }
    crans (redemarrage, "redemarrage", "Changements",
           "Quand un changement s'entend (un autre accord, une autre progression, un réglage). Direct : tout de suite, les "
           "notes en cours sont coupées proprement. Mesure : au début de la mesure suivante. Cycle : au retour du cycle. "
           "Les pupitres suivent le chef. Défaut : Direct (un morceau d'avant la 0.1.11 garde Mesure).",
           { utf8 ("Direct"), utf8 ("Mesure"), utf8 ("Cycle") }); // etape BA1 : ex-"Redemarrage" (PALIER-5.md 8)
    {
        // Taille (etape CB, R2 de Fx) : un menu, 50, 67, 75, 85, 100, 125, 150, 200 % ; le coin regle entre les paliers.
        // Une vue, pas un reglage de l'hote : la taille est gardee dans l'etat (editorWidth, editorHeight).
        for (int k = 0; k < nbPaliers; ++k)
            taille.addItem (juce::String (juce::roundToInt (paliers[k] * 100.0f)) + " %", k + 1);
        taille.setTooltip (utf8 ("Taille de la fenêtre : 50 à 200 %. Le coin en bas à droite règle entre les paliers ; la taille "
                                 "est gardée avec le morceau. Le zoom de la partition seule : - / + / Ajuster en haut à gauche "
                                 "de la partition, ou Ctrl + molette."));
        taille.onChange = [this]
        {
            if (const int id = taille.getSelectedId(); id >= 1 && id <= nbPaliers)
                choisirEchelle (paliers[id - 1]);
        };
        ici.addAndMakeVisible (taille);
        libelles.push_back ({ utf8 ("Taille %"), &taille, {} });
    }
    menu (tonique, "tonique", "Tonalité", "Tonique de la progression (avec le mode, à côté) : transpose tout. Défaut : La."); // etape BA3 : un intitule pour les deux
    {
        // Gamme : modes diatoniques du plus sombre au plus lumineux, puis les autres par familles, chacune dans le meme
        // sens (etape R, retour 3), sous un intitule chacune.
        const auto noms = PluginProcessor::nomsDesModes();
        for (int e = 0; e < compost_plugin::nbEntreesModes; ++e)
        {
            const auto& entree = compost_plugin::ordreDesModes[e];
            if (entree.intitule != nullptr)
                gamme.addSectionHeading (utf8 (entree.intitule));
            else if (const int r = compost_plugin::rangDuMode (entree.mode); r >= 0)
                gamme.addItem (noms[r], r + 1);
        }
        gamme.setTooltip (utf8 ("Le mode : les accords sont ceux de la gamme. Modes diatoniques du plus sombre (Locrien) au plus "
                                "lumineux (Lydien), puis les autres par familles, chacune dans le même sens (degrés abaissés "
                                "d'abord). Défaut : Eolien (mineur naturel)."));
        ici.addAndMakeVisible (gamme);
        attacheGamme = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("gamme"),
            [this] (float v) { gamme.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        gamme.onChange = [this]
        {
            if (const int id = gamme.getSelectedId(); id > 0 && attacheGamme != nullptr)
                attacheGamme->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheGamme->sendInitialUpdate();
        libelles.push_back ({ utf8 ("Mode"), &gamme, {} }); // etape X : "Tonalite et mode" (le reglage garde son nom)
    }
    // Etiquettes de style de la banque (etape X) : chacune est un poids "poids_..." ; allumee = 100 %, eteinte = 0 %.
    // Plusieurs allumees se melangent a parts egales ; aucune = tous les styles (PluginProcessor, poidsEffectifs).
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        auto& b = etiquettes[static_cast<size_t> (k)];
        b.setButtonText (nomEtiquette (k));
        b.setClickingTogglesState (false);
        b.setTooltip (utf8 ("Style ") + nomStyle (k)
                      + utf8 (" : allumé, ses enchaînements mesurés classent la liste et guident le dé (poids 100 %). Plusieurs "
                              "allumés se mélangent ; aucun : tous les styles. Ce n'est pas une porte : toutes les progressions "
                              "restent dans la liste. Chaque style est un réglage automatisable (Poids ")
                      + nomStyle (k).toLowerCase() + utf8 (", de 0 à 100 %). Défaut : Pop rock seul."));
        b.onClick = [this, k] { basculerStyle (k); };
        banque.addAndMakeVisible (b); // etape BA3 : dans la banque flottante
    }
    releverStyles();
    curseur (rang, "rang", "Commune → Rare",
             "Où chercher la progression, de la plus commune (à gauche) à la plus rare (à droite), en part du style : "
             "le milieu (50 %) est la progression médiane du style tel qu'il est mesuré ; au-delà de la liste, les rares. "
             "Glisser vise une progression (la graine revient à 0). Double-clic : 50 %.", 56);
    rang.onDragStart = [this]
    {
        // Glisser le curseur vise une progression precise : la graine revient a 0 (sinon le de tire autour).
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

    de.setShape (faceDeDe(), false, true, false);
    de.setTooltip (utf8 ("Hasard : tire une autre progression près de la position Commune → Rare (à plus ou moins 5 % du "
                         "style), mêmes réglages. Le tirage change la graine (paramètre Graine de l'hôte) : il se retrouve, s'automatise et se mappe."));
    de.onClick = [this] { nouvelleGraine(); };
    ici.addAndMakeVisible (de);

    // Forme du morceau (etape X, retour 6 de Fx sur la 0.1.5 ; PALIER-4.md 6) : le menu des formes, la bande des parties
    // (qui remplace les 8 emplacements), Enchainer.
    forme.setTooltip (utf8 ("La forme du morceau : ses parties (Intro, Couplet, Refrain...) dans l'ordre. Chaque partie garde sa "
                            "progression et ses réglages ; deux parties de même nom partagent les leurs. Classées de la plus "
                            "courante à la plus rare (sources dans le savoir de Compost), celles des styles allumés d'abord. "
                            "Boucle : une seule partie et 8 emplacements, comme avant. Automatisable (Forme du morceau). Défaut : Boucle."));
    attacheForme = std::make_unique<juce::ParameterAttachment> (
        *p.apvts.getParameter ("forme"), [this] (float v) { forme.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
    forme.onChange = [this]
    {
        if (const int id = forme.getSelectedId(); id > 0 && id - 1 != valeur (processor, "forme"))
        {
            processor.choisirForme (id - 1);
            parties.actualiser();
        }
    };
    releverFormes();
    attacheForme->sendInitialUpdate();
    ici.addAndMakeVisible (forme);
    libelles.push_back ({ utf8 ("Forme"), &forme, {} }); // etape BA3 : a gauche des parties
    ici.addAndMakeVisible (parties);
    ici.addAndMakeVisible (macros); // etape XM
    parties.setTitle (utf8 ("Parties : clic, la partie jouée (un pad par partie)")); // etape BA3 : le titre PARTIES a gauche
    enchainer.setButtonText (utf8 ("Enchaîner"));
    enchainer.setTooltip (utf8 ("Allumé : en lecture, les parties de la forme s'enchaînent seules, chacune joue un tour de son cycle "
                                "puis la suivante prend la main (au retour du cycle). Éteint : la partie jouée se choisit à la main "
                                "ou par pad (réglage Emplacement). Automatisable. Défaut : éteint."));
    ici.addAndMakeVisible (enchainer);
    attacheEnchainer = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "enchainer", enchainer);
    // Etape AE : l'energie de la partie jouee (rangee par partie), dans la rangee de la forme, sans deplacer de bandeau.
    crans (energie, "energie_partie", "Énergie de cette partie",
           "Énergie de la partie jouée, rangée avec elle. Auto : selon la partie de la forme (refrain plus haut, plus fort et "
           "plus plein que le couplet ; intro, outro et break plus nus ; montée qui monte ; cadence conclusive au refrain, "
           "ouverte à l'intro et au pont). Les vélocités de tous les rôles suivent une courbe de tension (énergie de la partie, "
           "tension de chaque accord d'après Lerdahl, arche de la phrase) ; le registre de la mélodie, l'ouverture de l'arpège "
           "et la densité (batterie, arpège, mélodie) suivent l'énergie. Sans : rien de tout cela (comme avant). Défaut : Auto.",
           { "Auto", "Sans", "Nue", "Calme", "Moy.", "Haute", "Pleine" });
    energie.compact = true;
    // Etape AI (regles modulation-*) : la tonalite de la partie jouee et son passage, sur la ligne Tonique et Mode.
    menu (tonalite, "tonalite_partie", "Tonalité de cette partie",
          "Tonalité de la partie jouée, rangée avec elle. Réglée : la Tonique et le Mode ci-contre (comme avant). Ton principal : "
          "celui de la première partie de la forme. Les autres suivent ce ton principal : dominante, sous-dominante, relatif, "
          "relatif de la dominante ou de la sous-dominante (les tons voisins, une altération d'écart au plus), homonyme "
          "(majeur <-> mineur), ou un demi-ton, un ton au-dessus (le changement de ton du pop, au dernier refrain). La partie y "
          "entre et en sort selon le Passage. Défaut : Réglée.");
    menu (passage, "passage_partie", "Passage",
          "Comment la partie entre dans son ton et en sort (seulement si sa Tonalité est un ton voisin du ton principal). "
          "Pivot : un accord commun aux deux tons, puis la dominante et la tonique du nouveau ton ; en fin de cycle, la "
          "dominante du ton principal pour y revenir. Dominante secondaire : la dominante du nouveau ton, puis sa tonique ; "
          "même retour. Directe : rien de préparé, pas de retour. Les cases de passage remplacent ce que le cycle avait à "
          "leur place. Défaut : Pivot.");

    banque.addAndMakeVisible (liste); // etape BA3 : la banque flottante (ajoutee au contenu apres la partition)
    banque.titre = utf8 ("Progressions");
    ici.addAndMakeVisible (cycle);
    cycle.setTooltip (utf8 ("La partition : une portée par rôle, ce que chacun joue sur le cycle. Clic sur une portée ou son nom : ses réglages s'affichent en bas (le rôle joué ne change pas : il se choisit en haut, « joue »). Clic sur une case : l'entendre et choisir son accord ; clic sur une note : l'entendre seule."));
    cycle.clic = [this] (int i) { ouvrirSelecteur (i); };

    // Bandeau du bas : les motifs de chaque role, puis les autres reglages du role choisi.
    menu (accords, "accords", "Accords", "Longueur du cycle, de 2 à 8 accords. Défaut : 4.");
    crans (sons, "sons", "Sons", "Triades ou accords de quatre sons. Défaut : Triades.");
    crans (duree, "duree_accord", "Durée",
           "Durée d'un accord : 1/2, 1, 2 ou 4 mesures (le rythme harmonique). Une case peut avoir la sienne (Durée de cet accord, "
           "dans le bandeau des accords). Défaut : 4 mesures.",
           { "1/2", "1", "2", "4" });
    crans (rythme, "rythme_harmonique", "Rythme harmonique",
           "Rythme harmonique de la progression. Style : un accord peut durer deux cases ou plus, aussi souvent que dans le "
           "style (pop rock : environ une case sur trois, mesuré dans Billboard et Rock Corpus ; les autres styles n'ont pas de "
           "durées mesurées : un accord par case). Par case : un accord nouveau à chaque case. Accélère : les accords durent "
           "plus longtemps en début de phrase et changent plus vite vers la cadence. Défaut : Style.",
           { "Style", "Par case", utf8 ("Accélère") });
    curseur (gateAccords, "accords_gate", "Gate",
             "Gate des accords : la part de chaque frappe du motif qui sonne. 100 % : le motif tel qu'il est écrit (un plaqué tient "
             "tout l'accord) ; moins : plus détaché. Double-clic : 100 %.", 44);
    // Etape AF : ornements d'accords (regle accords-ornements).
    menu (ornementType, "accords_ornement", "Ornement",
          "Type d'ornement des accords, sur leur voix du haut. Appoggiature : la note juste au-dessus attaque sur le changement "
          "d'accord et descend sur la note de l'accord. Note ajoutée : la neuvième (add9) ou la sixte (add6) d'un accord parfait, "
          "dans la gamme. Anticipation : la note du haut de l'accord suivant arrive une croche avant lui. Les trois : un type "
          "tiré pour chaque accord orné. La quantité dit combien d'accords en portent. Défaut : Appoggiature.");
    curseur (ornements, "accords_ornements", "Quantité",
             "Chance qu'un accord porte un ornement (du type choisi à côté), tirée avec la graine : le même réglage redonne les "
             "mêmes ornements ; plus de quantité garde ceux d'avant et en ajoute. 0 % : aucun ornement. Double-clic : 0 %.", 44);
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
        motif.setTooltip (utf8 ("Motif d'accords : comment chaque accord est joué pendant sa durée. Rangés par familles "
                                "(tenus, pop rock folk, basse et accord, contretemps, funk, afro-latins, jazz, arpèges), "
                                "du plus simple au plus dense dans chacune ; le curseur au-dessus les parcourt tous, du plus "
                                "simple au plus dense. Un motif plus court que l'accord se répète, plus long il est coupé. "
                                "Défaut : Plaqué."));
        ici.addAndMakeVisible (motif);
        attacheMotif = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("motif"),
            [this] (float v) { motif.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        motif.onChange = [this]
        {
            if (const int id = motif.getSelectedId(); id > 0 && attacheMotif != nullptr)
                attacheMotif->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheMotif->sendInitialUpdate();
    }
    crans (texture, "texture", "Conduite des voix",
           "Comment les notes passent d'un accord au suivant. Classique : chaque voix a son chemin, comme un chœur (elles "
           "évitent quintes et octaves parallèles, unissons et mouvements directs ; au moins quatre voix en automatique). "
           "En bloc : les voix bougent ensemble, comme un pad ou un power chord (parallèles, unissons, directes permis ; "
           "une voix par son de l'accord). Défaut : Classique.");
    texture.curseur.onValueChange = [this]
    {
        texture.repaint();
        contenu.repaint(); // la phrase a cote du curseur dit l'effet du choix courant (retour 11 du 04/12)
    };
    crans (sortie, "sortie", "Sortie",
           "Son rôle : la partie choisie seulement, sur son canal (basse 1, accords 2, arpège 3, mélodie 4, nappe 5, contrechant 6, batterie 10). Tous les "
           "rôles : chaque rôle posé (non muet) sur son canal, ensemble, pour une seule piste qui joue tout. Défaut : Son rôle.",
           { utf8 ("Son rôle"), utf8 ("Tous les rôles") }); // etape AB2 : le nom de la question 9 (reponse a)
    curseur (ecoute, "temoin", "Écoute",
             "Écoute au casque : le petit son interne, pour entendre sans synthé (clics et batterie compris). Une pré-écoute, "
             "pas une sortie : le vrai son vient du MIDI, vers les instruments du DAW. Son volume ; double-clic : 0 (muet).", 44);
    ecoute.setTextValueSuffix (" %");
    ecoute.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); // etape BA1 : un petit curseur dans l'en-tete (la valeur dans l'aide)
    ecoute.setPopupDisplayEnabled (true, true, &contenu);
    // Roles (etape N, paliers/PALIER-3.md) : basse et arpege lies aux accords, calcules par le chef.
    {
        // Etape YB : le menu par familles (ordreDesJeuxBasse) ; les valeurs du reglage restent dans leur ordre (id = rang + 1).
        auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("basse_jeu"));
        for (const auto& entree : compost_plugin::ordreDesJeuxBasse())
        {
            if (entree.rang < 0)
                basseJeu.addSectionHeading (utf8 (entree.intitule.c_str()));
            else if (choix != nullptr && entree.rang < choix->choices.size())
                basseJeu.addItem (choix->choices[entree.rang], entree.rang + 1);
        }
        basseJeu.setTooltip (utf8 ("Jeu de basse : comment la basse joue chaque accord. Suivre le motif : la voix grave, avec le motif "
                                   "d'accords. Tenue : une note par accord. Pédale : la tonique tenue sous tous les accords. Pulsée : "
                                   "la note à chaque temps. Contretemps : entre les temps (house). Croches, Octaves : en croches. "
                                   "Fondamentale-quinte, 1-5-8, Arpège 1-3-5 : une note par temps. Poussée : 1, 3 et le « et » du 4 "
                                   "(pop). Reggae : rien sur le 1. Tumbao : les contretemps du tresillo, l'accord suivant anticipé "
                                   "(salsa). Funk : le 1 appuyé, octaves fantômes. Shuffle : boogie 1 3 5 6 7 6 5 3 en ternaire. "
                                   "Marchante : walking bass. Défaut : Suivre le motif."));
        ici.addAndMakeVisible (basseJeu);
        attacheBasseJeu = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("basse_jeu"),
            [this] (float v) { basseJeu.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        basseJeu.onChange = [this]
        {
            if (const int id = basseJeu.getSelectedId(); id > 0 && attacheBasseJeu != nullptr)
                attacheBasseJeu->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheBasseJeu->sendInitialUpdate();
    }
    menu (basseApproche, "basse_approche", "Basse : approche",
          "La note juste avant l'accord suivant. Selon le jeu : diatonique en marchante, aucune sinon. Corpus jazz : tirée "
          "avec les fréquences mesurées dans des walking bass de jazz (FiloBass). Défaut : Selon le jeu.");
    menu (arpegeOrdre, "arpege_ordre", nullptr,
          "Ordre d'arpège : dans quel ordre l'arpège joue les notes de l'accord (sans la basse), de la plus grave à la plus aiguë. Alberti : "
          "bas, haut, milieu, haut. Mélange : chaque note une fois par tour, ordre tiré (toujours le même pour une graine). "
          "Défaut : Montant.",
          { { "Une direction", 2 }, { "Aller-retour", 2 }, { "Vers le centre, vers les bords", 2 }, { "Autour d'une note", 2 }, { "Figures", 2 } });
    menu (arpegeVitesse, "arpege_vitesse", "Vitesse",
          "Durée d'un pas de l'arpège, en valeur de note (triolet, pointée). Défaut : 1/4 (une note par temps).");
    crans (arpegeOctaves, "arpege_octaves", "Octaves",
           "Sur combien d'octaves l'arpège monte (descend, en ordre descendant) avant de repartir. Défaut : 1.");
    curseur (arpegeGate, "arpege_gate", "Gate",
             "Durée de chaque note, en part du pas : moins de 100 % détaché, plus de 100 % lié. Double-clic : 10 % (très détaché).", 44);
    crans (arpegeRedemarrage, "arpege_redemarrage", "Redémarrage",
           "Où l'arpège repart du début : à chaque accord, à chaque mesure, jamais (continu), ou à chaque accord sur la note la "
           "plus proche de la dernière jouée. Défaut : À chaque accord.",
           { utf8 ("Accord"), utf8 ("Mesure"), utf8 ("Continu"), utf8 ("Proche") });
    // Melodie (etape P) : compost::composerMelodie, reglages du chef.
    menu (melodieDensite, "melodie_densite", nullptr,
          "Densité de mélodie : combien de notes chante la mélodie. Rondes : une note par mesure (et par accord). Blanches : une "
          "note par temps fort. Noires : une par temps. Croches : une par temps, et un temps coupé en deux croches par "
          "demi-mesure. Les fins de phrase restent longues. Défaut : Rondes.",
          { { "Du plus calme au plus dense", 4 } });
    // Etape AC : l'etendue en intervalle (la fenetre se place au-dessus des accords, ses notes changent avec eux). Les
    // textes avant le menu (qui garde ceux qu'il trouve).
    for (int v = compost_plugin::ambitusMelodieMin; v <= compost_plugin::ambitusMelodieMax; ++v)
        melodieAmbitus.addItem (utf8 (compost_plugin::nomEtendueMelodie (v)), v - compost_plugin::ambitusMelodieMin + 1);
    menu (melodieAmbitus, "melodie_ambitus", "Étendue",
          "Étendue de la mélodie : l'écart entre sa note la plus grave et la plus aiguë, de la septième majeure à la "
          "douzième. Elle chante au-dessus des accords : sa fenêtre commence sur la tonique ou la dominante, juste au-dessus "
          "de la voix haute des accords, et monte vers un seul sommet par phrase. Défaut : la plus resserrée.");

    crans (melodiePhrase, "melodie_phrase", "Phrase",
           "Longueur d'une phrase en mesures : la mélodie respire et cadence à la fin de chaque phrase, la deuxième reprend "
          "le début de la première. Crans de 1 à 16 mesures (les nombres sous le curseur : 1, 4, 8, 12, 16). Défaut : 4.",
           { "1", "", "", "4", "", "", "", "8", "", "", "", "12", "", "", "", "16" });
    curseur (melodieOrnements, "melodie_ornements", "Ornements",
             "Chance qu'un temps fort qui change d'accord porte une appoggiature ou un retard (une note étrangère qui se "
             "résout). 0 % : que des notes de l'accord sur les temps forts. Double-clic : 0 %.", 44);
    // Etape ZM (retour 15 de Fx du 04/12).
    menu (melodieForme, "melodie_forme", "Forme",
          "Forme de la phrase : comment les durées des notes alternent dans une phrase. Égale : la même densité partout. ab, "
          "aaba, abac, Période (abab) : la phrase coupée en parts, les lettres b et c plus rapides ou plus lentes que a. "
          "Sentence : une idée dite deux fois, puis une suite plus rapide vers la fin. Mélangée : chaque mesure un peu "
          "différente, la même d'une phrase à l'autre. La fin de phrase reste longue. Défaut : Égale.");
    curseur (melodiePassage, "melodie_passage", "Notes de passage",
             "Chance qu'un saut de tierce ou de quarte entre deux notes se remplisse de notes de passage (les notes de la "
             "gamme entre les deux), à la fin de la première. 0 % : aucune. Double-clic : 0 %.", 44);
    curseur (melodieSilences, "melodie_silences", "Silences",
             "Chance qu'une note d'au moins un temps s'arrête à sa moitié et laisse un silence (jamais la dernière note "
             "d'une phrase). 0 % : la mélodie chante sans trou. Double-clic : 0 %.", 44);
    crans (melodieLiees, "melodie_liees", "Notes répétées",
           "Deux mêmes notes qui se suivent dans la mélodie. Liées : une seule note tenue sur les deux. Rejouées : la note "
           "repart. Défaut : Liées.");
    crans (melodieGlide, "melodie_glide", "Glide",
           "Allumé : deux notes différentes qui se suivent se chevauchent un peu (une triple croche), pour qu'un synthé "
           "mono en mode legato glisse de l'une à l'autre (portamento). Le glissement se règle sur le synthé. Défaut : Éteint.");
    // Batterie (etape V, PALIER-4.md 7.2) : reglages du chef, joues par un pupitre Batterie.
    {
        // Patron : par style, du plus simple au plus dense dans chacun (comme le menu Motif).
        const auto& base = compost_plugin::baseEmbarquee();
        for (const auto& entree : compost_plugin::ordreDesPatrons (base))
        {
            if (entree.rang < 0)
                batteriePatron.addSectionHeading (utf8 (entree.intitule.c_str()));
            else if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("batterie_patron")))
                batteriePatron.addItem (choix->choices[entree.rang], entree.rang + 1);
        }
        batteriePatron.setTooltip (utf8 ("Patron de batterie : un rythme relevé dans une source par style (Native Instruments, "
                                         "MusicRadar, Wikipedia...), du plus simple au plus dense dans chaque style ; le curseur "
                                         "au-dessus les parcourt tous, du plus simple au plus dense. Il se répète sur "
                                         "tout le cycle, en 4/4 (hors 4/4, la batterie se tait). NI : Native Instruments. Défaut : Rock simple."));
        ici.addAndMakeVisible (batteriePatron);
        attachePatron = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("batterie_patron"),
            [this] (float v) { batteriePatron.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        batteriePatron.onChange = [this]
        {
            if (const int id = batteriePatron.getSelectedId(); id > 0 && attachePatron != nullptr)
                attachePatron->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attachePatron->sendInitialUpdate();
    }
    crans (batterieBasseKick, "batterie_basse_kick", "Basse et kick",
           "Comment la basse (un jeu de basse choisi) se cale sur le kick. Libre : elle garde son jeu. Suit : une note sur chaque "
           "kick (rock, funk, trap, drum and bass). Évite : une note entre deux kicks, coupée au kick suivant (house, techno). "
           "Sans effet si la basse suit le motif (choisir un jeu de basse) ou hors 4/4. Défaut : Libre.",
           { utf8 ("Libre"), utf8 ("Suit"), utf8 ("Évite") });
    crans (batterieVitesse, "batterie_vitesse", "Vitesse",
           "Vitesse de lecture du patron, calée sur la mesure : x2 le joue deux fois par mesure, x4 quatre fois ; /2 étale une "
           "mesure du patron sur deux, /4 sur quatre. Le remplissage garde sa vitesse. Comme la macro Vitesse du rack FLX_MIDI. "
           "Défaut : x1.",
           { "/4", "/2", "x1", "x2", "x4" });
    // Etape AG (question 6 b du 05/12 ; regles rythme-ternaire, batterie-fantomes, batterie-ouverture).
    curseur (batterieSwing, "batterie_swing", "Swing",
             "Swing de la batterie : la seconde croche de chaque temps arrive plus tard. 0 % : droit ; 100 % : ternaire (la "
             "croche au tiers de temps qui suit, longue-courte 2:1) ; 50 % : entre les deux. Les doubles croches suivent. Une "
             "basse qui suit ou évite le kick prend le même swing. Les patrons déjà ternaires (shuffle, jazz) ne bougent pas. "
             "Double-clic : 0 %.", 44);
    curseur (batterieFantomes, "batterie_fantomes", "Fantômes",
             "Force des notes fantômes du patron (les petites notes de caisse claire ou de kick entre les appuis : funk, "
             "techno roulante, bossa), en part de la force d'une frappe. 35 % : celle du patron ; 0 % : elles se taisent ; "
             "100 % : aussi fortes qu'une frappe. Double-clic : 35 %.", 44);
    curseur (batterieOuverture, "batterie_ouverture", "Charley ouvert",
             "Ouverture du charley : sur les contretemps de croche, le charley fermé devient ouvert. 25 % : le « et » du 4 "
             "(il relance la mesure) ; 50 % : et du 2 ; 75 % : et du 3 ; 100 % : tous les contretemps (house). Un contretemps "
             "sans charley n'en gagne pas. Double-clic : 0 %.", 44);
    crans (ternaire, "ternaire", "Croches",
           "Croches de toute la piste. Droites : comme écrit. Ternaires : la seconde croche de chaque temps passe au tiers de "
           "temps qui suit (longue-courte, 2:1), pour tous les rôles (accords, basse, arpège, mélodie, batterie) ; les "
           "valeurs d'un temps et plus ne bougent pas, les triolets non plus. Le clip glissé est en ternaire aussi. Défaut : "
           "Droites.",
           { "Droites", "Ternaires" });
    // Etape AH (regles groove-gabarits, accents-grille-commune, melodie-caisse-claire).
    menu (groove, "groove", "Groove",
          "Groove de toute la piste : un gabarit qui décale et nuance chaque double croche, pour tous les rôles (le clip glissé "
          "aussi). MPC 54 à 71 % : le swing de la MPC de Roger Linn, la seconde double croche de chaque croche retardée (54 % "
          "détend sans sonner swing, 66 % = triolet). En arrière / En avant : les temps 2 et 4 un peu après ou avant "
          "(laid-back, pushed). Accents : la force suit les temps (le 1 plus fort, les doubles croches plus douces). En "
          "Croches ternaires, le swing MPC n'ajoute rien. Défaut : Aucun.");
    // Etape BH (palier 6, regle accordage-micro) : l'accordage du morceau (chef) et la sortie micro-tonale (chaque instance).
    menu (accordage, "accordage", "Accordage",
          "Accordage de toute la piste : la musique reste la même (mêmes notes, mêmes accords), chaque note sonne à la hauteur "
          "que l'accordage donne à son degré dans le ton de la partie. 19 pas égaux : do# plus bas que réb, tierces mineures "
          "presque pures. 31 pas égaux : proche du mésotonique, tierces majeures presque pures. Juste : tierces 5/4 et 6/5, "
          "quintes 3/2 sur la tonique (la quinte du ii est courte de 22 cents). Les pupitres suivent le chef. La glissade de "
          "la mélodie se coupe tant qu'un accordage est choisi. Il faut un synthé MPE, ou la molette par canal (voir dessous). "
          "Défaut : Tempéré.");
    menu (microSortie, "micro_sortie", "Sortie micro-tonale",
          "Comment cette instance envoie les notes accordées (sans effet en Tempéré). MPE : chaque note sur son propre canal "
          "(2 à 16) avec sa molette (±48 demi-tons, annoncée par RPN) ; le synthé doit être en mode MPE (Vital, Surge XT, "
          "Pigments, Live : MPE dans les réglages de la piste) ; les CC et programmes des rôles passent sur le canal 1 (maître), "
          "la batterie reste sur le 10. Molette par canal : la note garde le canal de son rôle, la "
          "molette du canal (±2) prend son écart ; juste pour une ligne (basse, mélodie, contrechant), les notes tenues "
          "ensemble jouent au plus près (le bandeau d'état le compte). Défaut : MPE.");
    crans (accordsAccents, "accords_accents", "Accents",
           "Rythme des accords. Motif : le motif choisi. Batterie : les accords frappent sur les accents de la batterie (kick "
           "et caisse claire de la première mesure du patron, sans les notes fantômes), pour que tout le groupe tape ensemble. "
           "Un motif propre à une case garde la main. Défaut : Motif.");
    crans (melodieAccents, "melodie_accents", "Accents",
           "Grille de la mélodie. Libre : comme composée. Batterie : chaque note proche d'un accent de la batterie (à une double "
           "croche au plus) s'y pose. Accords : sur les attaques des accords. Avec une caisse claire sur 2 et 4 (backbeat), la "
           "mélodie évite de la doubler et appuie plutôt 1, 3 ou les contretemps, sauf la dernière note de la phrase. "
           "Défaut : Libre.");
    // Etape AK (regles messages-courbes, messages-ducking, messages-sortie) : derriere "Plus" de chaque role ton.
    for (int r = 0; r < compost_plugin::rolesMessages; ++r)
    {
        const auto k = static_cast<size_t> (r);
        menu (ccCourbe[k], PluginProcessor::idsCourbes[r], "Courbe CC",
              "Un message de contrôle (CC) qui sort sur le canal du rôle et suit une courbe, de 0 à 127 : Tension (la courbe de "
              "tension, d'une case à la suivante), Arche (chaque phrase monte jusqu'aux deux tiers puis redescend), Montée (tout "
              "le cycle monte, puis repart d'en bas), Vague (une mesure, en bas au temps fort, en haut au milieu). Aucune : le "
              "CC reste à 127, seul le ducking le fait bouger. Dans le synthé, brancher ce CC sur le filtre, le volume... "
              "Défaut : Aucune (rien ne sort).");
        menu (ccNumero[k], PluginProcessor::idsNumeros[r], "CC",
              "Le numéro du message : 1 Modulation (la molette, que presque tout synthé sait router), 11 Expression (le volume "
              "de jeu), 74 Brillance (souvent le filtre), 7 Volume, 71 Timbre (souvent la résonance). Défaut : 1 Modulation.");
        ccDucking[k].setSliderStyle (juce::Slider::LinearHorizontal);
        ccDucking[k].setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, m::row);
        curseur (ccDucking[k], PluginProcessor::idsDucking[r], "Ducking",
                 "Sidechain en MIDI : à chaque coup de grosse caisse de la batterie, le CC du rôle baisse de cette part, puis "
                 "remonte en une croche (plus vite si le kick suivant arrive avant) : la « pompe ». Avec le CC 7 ou 11, "
                 "l'Écoute la fait entendre. Batterie muette : rien ne baisse. Double-clic : 0 %.", 44);
    }
    // Etape AM (regle melodie-bend) : la molette de la melodie, avec les messages de la melodie ("Regler").
    menu (melodieBend, "melodie_bend", "Pitch bend",
          "Glissade pour un synthé sans portamento : quand deux notes différentes se touchent, la seconde part de la hauteur "
          "de la première et glisse jusqu'à la sienne en une double croche (molette sur le canal de la mélodie). Choisir "
          "l'étendue de la molette du synthé (±2 sur la plupart) : Compost l'annonce au départ (RPN), un synthé qui l'ignore "
          "se règle à la main. Un saut plus grand part de l'étendue. La molette revient toujours au centre. "
          "L'Écoute la fait entendre. Défaut : Éteint.");
    // Etape AN (regles nappe-*) : la nappe. Son motif dans la colonne des motifs ; voix, ouverture, place en facade.
    menu (nappeMotif, "nappe_motif", nullptr,
          "Motif de la nappe. Tenue : chaque voix tient sa note, une note commune à deux accords continue sans être rejouée "
          "(le pad qui coule). Par accord : toutes les voix repartent à chaque accord (l'enveloppe du synthé redémarre), avec "
          "un souffle juste avant. Par mesure : elles repartent à chaque barre. Défaut : Tenue.",
          { { "Du plus lisse au plus pulsé", 3 } });
    crans (nappeVoix, "nappe_voix", "Voix",
           "Nombre de notes de la nappe, de 3 à 6. Tous les sons de l'accord sonnent (même une quinte que les accords "
           "laissent) ; au-delà, la fondamentale et les sons suivants sont repris à l'octave. Défaut : 4.");
    crans (nappeOuverture, "nappe_ouverture", "Ouverture",
           "Comment la nappe s'étale. Serrée : les voix dans une octave. Ouverte : la deuxième voix depuis le haut descend "
           "d'une octave (drop 2), plus d'air. Large : deux voix descendues (drop 2 + 4), le grand pad qui couvre deux "
           "octaves. D'un accord à l'autre, chaque voix bouge le moins possible. Défaut : Ouverte.");
    crans (nappePlace, "nappe_place", "Place",
           "Registre de la nappe. Autour : dans celui des accords (autour du mi4), jamais sous le sol2 pour laisser la basse. "
           "Au-dessus : une octave plus haut, au-dessus des accords et souvent de la mélodie. Défaut : Autour.",
           { "Autour", utf8 ("Au-dessus") });
    // Etape AO (regles contrechant-*) : le contrechant. Son jeu dans la colonne des motifs ; place et contraire en facade.
    menu (contrechantJeu, "contrechant_jeu", nullptr,
          "Jeu du contrechant, la seconde ligne qui répond à la mélodie. Notes longues : une note par accord, la tierce ou la "
          "septième qui bouge le moins (une ligne de notes guides). Complémentaire : il bouge quand la mélodie tient ou se tait, "
          "et tient quand elle bouge. Réponse : il ne joue que dans les silences et les notes longues de la mélodie, comme une "
          "réponse à sa question. Toujours au plus loin des quintes et octaves parallèles. Défaut : Complémentaire.",
          { { "Du plus calme au plus bavard", 3 } });
    crans (contrechantPlace, "contrechant_place", "Place",
           "Registre du contrechant. Dessous : vers une octave sous la mélodie, en fond (comme un cor sous le chant), jamais "
           "sous la basse. Dessus : au-dessus de la mélodie (un descant). Il ne croise jamais la mélodie. Défaut : Dessous.",
           { "Dessous", "Dessus" });
    curseur (contrechantContraire, "contrechant_contraire", "Contraire",
             "Combien le contrechant cherche le mouvement contraire : quand la mélodie monte, il descend, et l'inverse (les deux "
             "lignes restent indépendantes). 0 % : indifférent ; 100 % : le plus fort. Défaut : 60 %.", 44);
    crans (batterieRemplissage, "batterie_remplissage", "Remplissage",
           "Une mesure de remplissage (fill) en fin de phrase : toutes les 4 mesures, toutes les 8, ou à la fin du cycle ; crash "
           "et kick au temps qui suit. Les patrons jazz et shuffle n'en ont pas. Défaut : Aucun.",
           { utf8 ("Aucun"), utf8 ("4"), utf8 ("8"), utf8 ("Cycle") });

    crans (chiffrage, "chiffrage", "Chiffrage",
           "Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporté à la gamme majeure de la "
           "tonique (bVII, IM7, Vsus4). Affichage seulement. Défaut : Classique.");
    crans (critique, "critique", "Critique",
           "Les voyants du critique sur la partition : un petit point sur la portée d'un rôle, dans la case où une règle "
           "d'écriture est enfreinte (plein : erreur, cercle : avertissement). Survolez-le : la remarque, la règle, son niveau "
           "de savoir (prouvé, convention, imaginaire perso) et sa source. Rien n'est corrigé d'office. Masquée : plus de "
           "voyants. Affichage seulement. Défaut : Visible.");
    crans (communes, "communes", "Notes communes",
           "Une note commune à deux accords voisins, quand le motif est plaqué. Tenues : elle continue sans être rejouée. "
           "Rejouées : elle repart à chaque accord (piano, guitare). Vaut pour les accords de cette piste et leur clip. "
           "Défaut : Tenues.");
    crans (communesBasse, "communes_basse", "Notes communes",
           "La même note de basse sous deux accords voisins, quand la basse suit un motif plaqué. Rejouées : elle repart à "
           "chaque accord. Tenues : elle continue sans être rejouée. Vaut pour la basse de cette piste et son clip. "
           "Défaut : Rejouées (un morceau d'avant la 0.1.12 garde son réglage).");

    // Les curseurs de motif (retour 10 de Fx du 04/12) : un par role, au meme niveau. Basse, arpege et melodie : les
    // valeurs du reglage, dans leur ordre. Accords et batterie : tous les motifs du plus simple au plus dense
    // (echelleDesMotifs, echelleDesPatrons), le reglage garde le rang du motif.
    echelleMotifs = compost_plugin::echelleDesMotifs (compost_plugin::baseEmbarquee());
    echellePatrons = compost_plugin::echelleDesPatrons (compost_plugin::baseEmbarquee());
    echelleJeuxBasse = compost_plugin::echelleDesJeuxBasse();
    const auto glisse = [&] (int role, const char* aide)
    {
        auto& g = glisses[static_cast<size_t> (role)];
        g.setSliderStyle (juce::Slider::LinearHorizontal);
        g.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        g.setSliderSnapsToMousePosition (true);
        g.setTooltip (utf8 (aide));
        // Etape BA3 : cranté, dans la couleur de la voix (LookCompost::drawLinearSlider) ; son menu abrege par "...".
        g.getProperties().set ("voix", static_cast<juce::int64> (Cycle::couleurVoix (role).getARGB()));
        menuDuRole (role).getProperties().set ("abrege", true);
        ici.addAndMakeVisible (g);
    };
    const auto glisseParEchelle = [&] (int role, const char* id, const std::vector<int>& echelle,
                                       std::unique_ptr<juce::ParameterAttachment>& attache)
    {
        auto& g = glisses[static_cast<size_t> (role)];
        auto* param = p.apvts.getParameter (id);
        const auto positionDe = [&echelle] (int rang)
        {
            const auto it = std::find (echelle.begin(), echelle.end(), rang);
            return it != echelle.end() ? static_cast<double> (it - echelle.begin()) : 0.0;
        };
        g.setRange (0.0, static_cast<double> (juce::jmax<size_t> (2, echelle.size()) - 1), 1.0);
        g.setDoubleClickReturnValue (true, positionDe (juce::roundToInt (param->convertFrom0to1 (param->getDefaultValue()))));
        attache = std::make_unique<juce::ParameterAttachment> (
            *param, [&g, positionDe] (float v) { g.setValue (positionDe (juce::roundToInt (v)), juce::dontSendNotification); });
        auto* a = attache.get();
        g.onDragStart = [a] { a->beginGesture(); };
        g.onDragEnd = [a] { a->endGesture(); };
        g.onValueChange = [&g, &echelle, a]
        {
            const int k = juce::roundToInt (g.getValue());
            if (k >= 0 && k < static_cast<int> (echelle.size()))
                a->setValueAsPartOfGesture (static_cast<float> (echelle[static_cast<size_t> (k)]));
        };
        attache->sendInitialUpdate();
    };
    glisse (compost_plugin::partieAccords, "Glisser : passe d'un motif d'accords au suivant, du plus simple (plaqué) au plus dense, toutes "
                                          "familles confondues. Le menu dessous dit le motif et les range par familles. Double-clic : Plaqué.");
    glisseParEchelle (compost_plugin::partieAccords, "motif", echelleMotifs, attacheGlisseMotif);
    glisse (compost_plugin::partieBasse, "Glisser : passe d'un jeu de basse au suivant, du plus simple (la basse qui suit les accords, "
                                        "la pédale) au plus dense (croches, shuffle). Le menu dessous dit le jeu et les range par "
                                        "familles. Double-clic : Suivre le motif.");
    glisseParEchelle (compost_plugin::partieBasse, "basse_jeu", echelleJeuxBasse, attacheGlisseBasse);
    glisse (compost_plugin::partieArpege, "Glisser : passe d'un ordre d'arpège au suivant. Le menu dessous dit l'ordre et les range par "
                                         "sortes. Double-clic : Montant.");
    attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, "arpege_ordre", glisses[compost_plugin::partieArpege]));
    glisse (compost_plugin::partieMelodie, "Glisser : la densité de la mélodie, des rondes aux croches. Double-clic : Rondes.");
    attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, "melodie_densite", glisses[compost_plugin::partieMelodie]));
    glisse (compost_plugin::partieBatterie, "Glisser : passe d'un patron de batterie au suivant, du plus simple au plus dense, tous styles "
                                           "confondus. Le menu dessous dit le patron et les range par styles. Double-clic : Rock simple.");
    glisseParEchelle (compost_plugin::partieBatterie, "batterie_patron", echellePatrons, attacheGlissePatron);
    glisse (compost_plugin::partieNappe, "Glisser : le motif de la nappe, de Tenue (lisse) à Par mesure (pulsé). Double-clic : Tenue.");
    attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, "nappe_motif", glisses[compost_plugin::partieNappe]));
    glisse (compost_plugin::partieContrechant, "Glisser : le jeu du contrechant, de Notes longues (calme) à Réponse (bavard). Double-clic : Complémentaire.");
    attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, "contrechant_jeu", glisses[compost_plugin::partieContrechant]));

    // Port MIDI virtuel (etape J) : propre a l'instance.
    port.setTooltip (utf8 ("Envoie aussi la sortie de cette instance sur un port MIDI du système (sous Windows : un "
                           "bouclage de Windows MIDI Services, à créer avant). Dans Live, chaque piste de son écoute ce port "
                           "sur son canal : basse 1, accords 2, arpège 3, mélodie 4, nappe 5, contrechant 6, batterie 10 (Sortie : Tous les rôles). Essai : le retard "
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
    ici.addAndMakeVisible (port);
    libelles.push_back ({ utf8 ("Port MIDI"), &port, {} });
    releverPorts (true);

    // Etape BG (CHAINE-7.md, palier 6) : la sortie OSC vers VJ et lumiere, propre a l'instance.
    {
        auto& marche = ligneOsc.marche;
        marche.addItem (utf8 ("Coupé"), 1);
        marche.addItem (utf8 ("Allumé"), 2);
        marche.setSelectedId (processor.oscActif.load() ? 2 : 1, juce::dontSendNotification);
        marche.setTooltip (utf8 ("Envoie ce que joue cette instance en messages OSC (UDP) à un logiciel de VJ ou de lumière "
                                 "(Resolume, TouchDesigner, QLC+, MadMapper...) : départ et arrêt, chaque temps (mesure, temps, "
                                 "tempo), chaque accord (chiffrage, fonction T S D, tension), chaque note par rôle. Adresses : "
                                 "/compost/position, /compost/accord, /compost/<rôle>/note (docs/OSC.md). Défaut : Coupé."));
        marche.onChange = [this]
        {
            processor.oscActif = ligneOsc.marche.getSelectedId() == 2;
            processor.osc.suivre (processor.oscActif.load());
            ligneOsc.essai.setEnabled (processor.oscActif.load());
        };
        ligneOsc.essai.setButtonText (utf8 ("Essai"));
        ligneOsc.essai.setTooltip (utf8 ("Envoie tout de suite le message /compost/essai (texte \"Compost\") à l'adresse ci-dessous, "
                                         "pour vérifier que le logiciel d'en face le reçoit. La sortie doit être Allumée."));
        ligneOsc.essai.onClick = [this] { processor.osc.essai(); };
        ligneOsc.essai.setEnabled (processor.oscActif.load());
        ici.addAndMakeVisible (ligneOsc);
        libelles.push_back ({ utf8 ("OSC (VJ, lumière)"), &ligneOsc, {} });

        adresseOsc.setTooltip (utf8 ("Où partent les messages OSC : hôte:port (adresse IP ou nom de la machine, deux-points, port UDP "
                                     "de 1 à 65535). 127.0.0.1 : cette machine. Entrée pour valider ; une adresse illisible est refusée "
                                     "et l'ancienne revient. Double-clic : 127.0.0.1:9000."));
        adresseOsc.setFont (droz::ui::body (14.0f));
        adresseOsc.setColour (juce::TextEditor::backgroundColourId, c::panel);
        adresseOsc.setColour (juce::TextEditor::outlineColourId, c::line);
        adresseOsc.setColour (juce::TextEditor::focusedOutlineColourId, c::dim);
        adresseOsc.setColour (juce::TextEditor::textColourId, c::text);
        adresseOsc.setIndents (6, 4);
        adresseOsc.setInputRestrictions (300);
        adresseOsc.setText (processor.osc.adresse(), juce::dontSendNotification);
        adresseOsc.onReturnKey = [this] { poserAdresseOsc(); };
        adresseOsc.onFocusLost = [this] { poserAdresseOsc(); };
        adresseOsc.onEscapeKey = [this] { adresseOsc.setText (processor.osc.adresse(), juce::dontSendNotification); };
        adresseOsc.addMouseListener (&doubleClicOsc, false);
        doubleClicOsc.surDoubleClic = [this]
        {
            adresseOsc.setText (SortieOsc::adresseDefaut, juce::dontSendNotification);
            poserAdresseOsc();
        };
        ici.addAndMakeVisible (adresseOsc);
        libelles.push_back ({ utf8 ("Adresse OSC (hôte:port)"), &adresseOsc, {} });
    }

    // Etape BA1 (PALIER-5.md 8, en-tete) : les reglages qu'on regle une fois passent dans les Preferences (la roue, tout a
    // droite de l'en-tete) : un panneau flottant, sur la page, qui ne pousse rien. Le mode Assigner en tete.
    {
        preferences.setShape (roue(), false, true, false);
        preferences.setTooltip (utf8 ("Préférences, réglées une fois : le mode Assigner (macros et contrôleur), le port MIDI, l'OSC, le "
                                      "chiffrage, la critique ; sur un chef, les croches et le groove de toute la piste."));
        preferences.onClick = [this] { ouvrirPreferences (! panneauPrefs.isVisible()); };
        ici.addAndMakeVisible (preferences);
        assignerMidi.setButtonText (utf8 ("Assigner"));
        assignerMidi.setClickingTogglesState (false);
        assignerMidi.setTooltip (utf8 ("Mode Assigner : clique un réglage (curseur, menu, case), il va à la prochaine macro libre de la "
                                       "page Libre, qui prend son nom. Puis, dans Live, mappe cette macro sur un potard ou un pad de ton "
                                       "contrôleur (MIDI Map, Ctrl+M ou Cmd+M). Terminé : fin du mode."));
        assignerMidi.onClick = [this]
        {
            assigner (! modeAssigner);
            ouvrirPreferences (false);
        };
        panneauPrefs.addAndMakeVisible (assignerMidi);
        panneauPrefs.libelles.push_back ({ utf8 ("Macros et contrôleur"), &assignerMidi });
        for (auto* x : std::initializer_list<juce::Component*> { &port, &ligneOsc, &adresseOsc, &chiffrage, &critique, &ternaire, &groove,
                                                                 &accordage, &microSortie }) // etape BH
        {
            juce::String texte;
            for (auto it = libelles.begin(); it != libelles.end(); ++it)
                if (it->controle == x)
                {
                    texte = it->texte;
                    libelles.erase (it);
                    break;
                }
            panneauPrefs.addAndMakeVisible (*x);
            panneauPrefs.libelles.push_back ({ texte, x });
        }
        // Etape BA2 : le fond de la partition, Noir ou Papier (une vue de l'instance, gardee dans l'etat).
        fondPartition.options = { utf8 ("Noir"), utf8 ("Papier") };
        fondPartition.curseur.setRange (0.0, 1.0, 1.0);
        fondPartition.curseur.setValue (processor.partitionPapier.load() ? 1.0 : 0.0, juce::dontSendNotification);
        fondPartition.curseur.setDoubleClickReturnValue (true, 0.0);
        fondPartition.setTooltip (utf8 ("Fond de la partition : Noir (comme la page) ou Papier (clair, encre sombre). Affichage seulement. "
                                        "Double-clic : Noir."));
        fondPartition.surChoix = [this]
        {
            processor.partitionPapier = fondPartition.choisie() == 1;
            cycle.repaint();
        };
        panneauPrefs.addAndMakeVisible (fondPartition);
        panneauPrefs.libelles.push_back ({ utf8 ("Partition"), &fondPartition });
        panneauPrefs.titre = utf8 ("Préférences · v") + JucePlugin_VersionString;
        ici.addChildComponent (panneauPrefs);
        assignerFini.setButtonText (utf8 ("Terminé"));
        assignerFini.setTooltip (utf8 ("Fin du mode Assigner."));
        assignerFini.onClick = [this] { assigner (false); };
        ici.addChildComponent (assignerFini);
        fermeur.surClic = [this] (const juce::MouseEvent& e)
        {
            auto* x = e.eventComponent;
            if (panneauPrefs.isVisible() && x != &panneauPrefs && x != &preferences && ! panneauPrefs.isParentOf (x))
                ouvrirPreferences (false);
            // Etape BF : de meme pour le panneau Sauver / Renommer un preset.
            if (panneauPreset.isVisible() && x != &panneauPreset && x != &boutonPreset && ! panneauPreset.isParentOf (x))
                ouvrirPanneauPreset (false);
            if (fermeur.surClicBanque)
                fermeur.surClicBanque (e);
        };
        contenu.addMouseListener (&fermeur, true);
        // Etape BF (CHAINE-7.md, presets) : le menu Preset dans l'en-tete, entre Joue et le titre ; Sauver et Renommer
        // dans un panneau flottant sous lui (le nom, la portee, Sauver ; un message si le nom existe deja).
        boutonPreset.setButtonText (utf8 ("Aucun"));
        boutonPreset.setTooltip (utf8 ("Presets : des jeux de réglages à rappeler dans un autre morceau ou à partager. Usine : un par "
                                       "style de la banque. Les tiens : un fichier .compost dans Documents/Droz/Compost/Presets (copie-le "
                                       "pour le partager). Un preset garde tous les rôles (le morceau entier : réglages, cases, parties, "
                                       "macros) ou un seul rôle. Sauver, Renommer et le dossier sont dans ce menu."));
        boutonPreset.onClick = [this]
        {
            auto menu = menuPresets();
            menu.setLookAndFeel (&getLookAndFeel());
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&boutonPreset),
                                [garde = juce::Component::SafePointer<PluginEditor> (this)] (int id)
                                {
                                    if (garde != nullptr && id > 0)
                                        garde->choisirDansMenuPresets (id);
                                });
        };
        ici.addAndMakeVisible (boutonPreset);
        libelles.push_back ({ utf8 ("Preset"), &boutonPreset, {} });
        // Etape CE2 (CHAINE-8.md, R4) : le titre au centre ouvre la banque principale en grand menu, classe par familles.
        titre.setButtonText ("Compost");
        titre.setTooltip (utf8 ("Banque principale : environ 45 presets, trois par esthétique, classés par familles (du plus lent au "
                                "plus rapide, tempo conseillé à droite). Un preset principal pose d'un coup le motif de chaque voix, "
                                "les voix coupées, le style, la tonalité, la forme et la grille, qui vont ensemble. Le curseur "
                                "« Banque principale » (ligne Morceau) les parcourt cran par cran. Sur le chef."));
        titre.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        titre.onClick = [this]
        {
            auto menu = menuBanquePrincipale();
            menu.setLookAndFeel (&getLookAndFeel());
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&titre),
                                [garde = juce::Component::SafePointer<PluginEditor> (this)] (int id)
                                {
                                    if (garde != nullptr && id > 0)
                                        garde->choisirPrincipal (id - 1);
                                });
        };
        ici.addAndMakeVisible (titre);
        nomPreset.setFont (droz::ui::body (14.0f));
        nomPreset.setColour (juce::TextEditor::backgroundColourId, c::background);
        nomPreset.setColour (juce::TextEditor::outlineColourId, c::line);
        nomPreset.setColour (juce::TextEditor::focusedOutlineColourId, c::dim);
        nomPreset.setColour (juce::TextEditor::textColourId, c::text);
        nomPreset.setIndents (6, 4);
        nomPreset.setTextToShowWhenEmpty (utf8 ("Nom du preset"), c::dim);
        nomPreset.setInputRestrictions (60);
        nomPreset.setTooltip (utf8 ("Le nom du preset (et de son fichier). Entrée : sauver. Échap : fermer."));
        nomPreset.onReturnKey = [this] { validerPanneauPreset(); };
        nomPreset.onEscapeKey = [this] { ouvrirPanneauPreset (false); };
        nomPreset.onTextChange = [this]
        {
            remplacerPreset = false;
            if (messagePreset.isNotEmpty())
            {
                messagePreset.clear();
                textePreset.texte.clear();
                textePreset.repaint();
                validerPreset.setButtonText (renommage ? utf8 ("Renommer") : utf8 ("Sauver"));
            }
        };
        panneauPreset.addAndMakeVisible (nomPreset);
        panneauPreset.libelles.push_back ({ utf8 ("Nom"), &nomPreset });
        porteePreset.options = { utf8 ("Tous les rôles"), utf8 ("Accords") };
        porteePreset.curseur.setRange (0.0, 1.0, 1.0);
        porteePreset.curseur.setValue (0.0, juce::dontSendNotification);
        porteePreset.curseur.setDoubleClickReturnValue (true, 0.0);
        porteePreset.setTooltip (utf8 ("Ce que garde le preset. Tous les rôles : le morceau entier (réglages, cases, parties, macros ; "
                                       "pas la piste ni la fenêtre). Le rôle affiché : ses réglages seulement, à rappeler sur n'importe "
                                       "quel morceau. Double-clic : Tous les rôles."));
        panneauPreset.addAndMakeVisible (porteePreset);
        panneauPreset.libelles.push_back ({ utf8 ("Garde"), &porteePreset });
        validerPreset.setButtonText (utf8 ("Sauver"));
        validerPreset.setTooltip (utf8 ("Écrit le preset dans ton dossier. Un nom qui existe déjà : un second clic le remplace."));
        validerPreset.onClick = [this] { validerPanneauPreset(); };
        panneauPreset.addAndMakeVisible (validerPreset);
        fermerPreset.setButtonText (utf8 ("Fermer"));
        fermerPreset.setTooltip (utf8 ("Ferme sans rien écrire."));
        fermerPreset.onClick = [this] { ouvrirPanneauPreset (false); };
        panneauPreset.addAndMakeVisible (fermerPreset);
        textePreset.setInterceptsMouseClicks (false, false);
        panneauPreset.addAndMakeVisible (textePreset);
        ici.addChildComponent (panneauPreset);
        macros.surRepli = [this]
        {
            placer();
            contenu.repaint();
        };
    }

    const auto preparerClip = [this, &ici] (BoutonClip& bouton, int roleDuClip, const char* texte, const char* aide)
    {
        bouton.setButtonText (utf8 (texte));
        bouton.setTooltip (utf8 (aide));
        bouton.tirer = [this, &bouton, roleDuClip]
        {
            const auto fichier = processor.ecrireClip (roleDuClip);
            if (fichier.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, &bouton);
        };
        ici.addAndMakeVisible (bouton);
    };
    preparerClip (clipBasse, PluginProcessor::roleBasse, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la basse en clip (la ligne du jeu de basse, ou la voix grave "
                  "jouée avec le motif).");
    preparerClip (clipAccords, PluginProcessor::roleAccords, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle des accords en clip (trois voix du haut, jouées avec le motif).");
    preparerClip (clipArpege, PluginProcessor::roleArpege, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de l'arpège en clip, avec ses réglages.");
    preparerClip (clipMelodie, PluginProcessor::roleMelodie, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la mélodie en clip, avec ses réglages.");
    preparerClip (clipNappe, PluginProcessor::roleNappe, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la nappe en clip, avec ses réglages.");
    preparerClip (clipContrechant, PluginProcessor::roleContrechant, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle du contrechant en clip, avec ses réglages.");
    preparerClip (clipBatterie, PluginProcessor::roleBatterie, "Clip",
                  "À tirer vers une piste MIDI du DAW (un Drum Rack) : dépose le cycle de la batterie en clip, notes General MIDI "
                  "sur le canal 10 (kick 36, caisse claire 38, charley 42...).");

    // Etape BA2 (PALIER-5.md 8) : le Clip de chaque voix au bout de sa portee, ouverte ou repliee.
    cycle.surVue = [this] { if (selecteur.panneauCase().isVisible()) placerPanneauCase(); }; // etape CB
    cycle.placerClip = [this] (int role, juce::Rectangle<int> zone)
    {
        auto& clip = clipDuRole (role);
        clip.setVisible (! zone.isEmpty());
        if (! zone.isEmpty())
            clip.setBounds (zone + cycle.getPosition()); // ajoutes apres la partition : deja par-dessus
    };

    // Le selecteur d'accords : un bandeau sous la partition, toujours la sur un chef (etape WB). Sans case choisie, la
    // palette du mode et des emprunts ; un accord glisse sur une case la pose.
    ici.addAndMakeVisible (selecteur);
    selecteur.surFermeture = [this]
    {
        cycle.ouverte = -1;
        contenu.repaint();
    };
    // Etape BA3 (PALIER-5.md 8) : les panneaux flottants passent par-dessus la partition (ajoutes apres elle) : les
    // reglages de la case ouverte, sous son chiffrage ; la banque de progressions, ouverte par le bouton Progression.
    // Etape BB (CHAINE-7.md ; regle grille-texte) : la grille texte, sous la partition (chef seulement).
    {
        grilleTexte.setTooltip (utf8 ("La grille du cycle en texte : une barre | sépare les mesures, les accords d'une mesure se la "
                                      "partagent. « . » tient l'accord d'avant, « % » répète la mesure d'avant, « ? » laisse la case "
                                      "libre. Ex. : i VI | III VII | iv | V. Écriture du réglage Chiffrage (l'autre en repli). "
                                      "Entrée : la grille devient les cases (2 à 8 accords, de 1/2, 1, 2 ou 4 mesures). Échap : revenir "
                                      "au cycle joué. Une case changée réécrit la grille."));
        grilleTexte.setTextToShowWhenEmpty (utf8 ("i VI | III VII | iv | V"), c::dim);
        grilleTexte.setFont (droz::ui::body (14.0f));
        grilleTexte.setColour (juce::TextEditor::backgroundColourId, c::panel);
        grilleTexte.setColour (juce::TextEditor::outlineColourId, c::line);
        grilleTexte.setColour (juce::TextEditor::focusedOutlineColourId, c::dim);
        grilleTexte.setColour (juce::TextEditor::textColourId, c::text);
        grilleTexte.setIndents (6, 4);
        grilleTexte.setSelectAllWhenFocused (false);
        grilleTexte.onReturnKey = [this] { poserGrilleTexte(); };
        // Un texte laisse sans Entree ne reste pas affiche comme s'il jouait : la grille revient au cycle joue (sauf
        // apres un refus, pour corriger). Un retour a la ligne colle devient une barre (le champ tient sur une ligne).
        grilleTexte.onFocusLost = [this]
        {
            if (grilleMessage.isEmpty() && grilleCycleVue.isNotEmpty())
                grilleTexte.setText (grilleCycleVue, juce::dontSendNotification);
        };
        grilleTexte.setInputFilter (new FiltreGrille(), true);
        grilleTexte.onEscapeKey = [this]
        {
            grilleMessage.clear();
            grilleTexte.setText (grilleCycleVue, juce::dontSendNotification);
            ouvrirGrille (false);
        };
        grilleTexte.onTextChange = [this]
        {
            if (grilleMessage.isNotEmpty())
            {
                grilleMessage.clear();
                montrerRefusGrille();
            }
        };
        // Etape CB (question 2 de Fx, reponse b) : la grille dans un panneau flottant, comme les Preferences.
        panneauGrille.titre = utf8 ("Grille du cycle");
        panneauGrille.dessus = [this] (juce::Graphics& g)
        {
            if (grilleRefus.isVisible())
                return;
            g.setColour (c::dim);
            g.setFont (droz::ui::body (13.0f));
            g.drawFittedText (utf8 ("Une barre | sépare les mesures. Entrée : poser la grille ; Échap : revenir au cycle joué."),
                              aideGrille, juce::Justification::centredLeft, 1, 0.85f);
        };
        panneauGrille.addChildComponent (grilleTexte);
        ici.addChildComponent (panneauGrille);
        boutonGrille.setButtonText (utf8 ("Grille"));
        boutonGrille.setTooltip (utf8 ("La grille du cycle en texte (i VI | III VII | iv | V) : l'ouvrir pour la lire, la copier ou "
                                       "taper une autre grille. Entrée la pose, Échap la referme."));
        boutonGrille.onClick = [this] { ouvrirGrille (! grilleOuverte); };
        ici.addChildComponent (boutonGrille);
        grilleRefus.setFont (droz::ui::body (13.0f));
        grilleRefus.setColour (juce::Label::textColourId, c::text);
        grilleRefus.setColour (juce::Label::backgroundColourId, c::panel);
        grilleRefus.setMinimumHorizontalScale (0.8f);
        grilleRefus.setJustificationType (juce::Justification::centredLeft);
        panneauGrille.addChildComponent (grilleRefus);
    }
    ici.addChildComponent (selecteur.panneauCase());
    selecteur.surPanneau = [this] { placerPanneauCase(); };
    ici.addChildComponent (banque);
    {
        progression.setTooltip (utf8 ("La progression jouée. Clic : ouvre la banque des progressions (styles, recherche, fonctions, "
                                      "liste) par-dessus la partition ; un clic ailleurs la ferme."));
        progression.onClick = [this] { ouvrirBanque (! banque.isVisible()); };
        ici.addAndMakeVisible (progression);
        libelles.push_back ({ utf8 ("Progression"), &progression, {} });
        // Etape CE2 (CHAINE-8.md, R4) : le curseur Presets devient la banque principale, un cran par preset principal,
        // du plus lent au plus rapide (reponse 2 b de Fx) ; lacher le curseur pose le preset (tous les roles).
        presets.setRange (1.0, juce::jmax (2.0, static_cast<double> (PluginProcessor::banquePrincipale().size())), 1.0);
        presets.setSliderSnapsToMousePosition (true);
        presets.setTooltip (utf8 ("Banque principale : un cran par preset principal, du tempo le plus lent (à gauche) au plus "
                                  "rapide. Chaque cran change de style : il pose d'un coup le motif de chaque voix, les voix coupées, "
                                  "la tonalité, la forme et la grille, qui vont ensemble. Le tempo est conseillé (l'hôte garde le "
                                  "sien). Clic sur le titre, en haut au centre : tous les presets, classés par familles. "
                                  "Double-clic : le premier."));
        presets.setDoubleClickReturnValue (true, 1.0); // double-clic : le premier cran
        presets.setScrollWheelEnabled (false); // relecture CE2 : un tour de molette ne pose pas un preset entier
        presets.onDragStart = [this] { presetsDeLUtilisateur = true; };
        presets.onDragEnd = [this]
        {
            presetsDeLUtilisateur = false;
            choisirPreset();
        };
        presets.onValueChange = [this]
        {
            if (! presetsDeLUtilisateur)
                choisirPreset();
            contenu.repaint (zoneTextePresets);
        };
        ici.addAndMakeVisible (presets);
        libelles.push_back ({ utf8 ("Banque principale"), &presets, {} });
        fermeur.surClicBanque = [this] (const juce::MouseEvent& e)
        {
            auto* x = e.eventComponent;
            if (banque.isVisible() && x != &banque && x != &progression && ! banque.isParentOf (x))
                ouvrirBanque (false);
        };
    }
    selecteur.ouvrir (-1);
    cycle.depot = [this] (int indice, const juce::String& chiffrage)
    {
        // Plus tard, sur le fil de message : on est dans la fin du glisser d'un bouton que la remise a jour peut detruire.
        juce::Component::SafePointer<PluginEditor> moi (this);
        juce::MessageManager::callAsync ([moi, indice, chiffrage]
        {
            if (moi != nullptr)
                moi->poserAccord (indice, chiffrage);
        });
    };

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md, Interface). Rapport fixe : la page se met a l'echelle.
    const auto depart = tailleDepart (processor.editorWidth.load(), processor.editorHeight.load());
    setResizable (true, true);
    setResizeLimits (largeurMin, hauteurMin, juce::roundToInt (largeurBase * echelleMax), juce::roundToInt (hauteurBase * echelleMax));
    if (auto* contrainte = getConstrainer())
        contrainte->setFixedAspectRatio (static_cast<double> (largeurBase) / static_cast<double> (hauteurBase));
    contenu.placer = [this] { placer(); };
    setSize (depart.x, depart.y);
    ready = true;
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();

    dernierEtat = etat();
    adapter();
    releverTaille();
    startTimerHz (10);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    contenu.removeMouseListener (&fermeur);
    // Les curseurs de motif des accords et de la batterie parlent a des attaches detruites avant eux : un curseur
    // detruit en plein glisser appelle encore onDragEnd.
    for (auto& g : glisses)
        g.onDragStart = g.onDragEnd = g.onValueChange = nullptr;
    setLookAndFeel (nullptr);
}

juce::Point<int> PluginEditor::tailleDepart (int largeur, int hauteur) noexcept
{
    // Une taille gardee au rapport de la page (0.1.6 et plus) : son echelle, bornee. Une autre (avant 0.1.6, ou vide) :
    // 100 %.
    float e = 1.0f;
    if (largeur > 0 && hauteur > 0)
    {
        const double rapport = static_cast<double> (largeur) / static_cast<double> (hauteur);
        const double voulu = static_cast<double> (largeurBase) / static_cast<double> (hauteurBase);
        const double avantX = static_cast<double> (largeurBase) / static_cast<double> (hauteurAvantX);
        if (std::abs (rapport - avantX) < 0.01)
        {
            // Une taille gardee par les 0.1.6 a 0.1.12 (page de 1100 x 780) : la meme echelle, a la nouvelle hauteur.
            e = juce::jlimit (echelleMin, echelleMax, static_cast<float> (largeur) / static_cast<float> (largeurBase));
            return { juce::roundToInt (static_cast<float> (largeurBase) * e), juce::roundToInt (static_cast<float> (hauteurBase) * e) };
        }
        if (std::abs (rapport - voulu) < 0.02) // un hote qui ajoute quelques points (1160 x 920) garde sa taille
        {
            e = static_cast<float> (largeur) / static_cast<float> (largeurBase);
            if (e >= echelleMin && e <= echelleMax)
                return { largeur, hauteur }; // reprise telle quelle (l'hote la redonne au pixel pres)
            e = juce::jlimit (echelleMin, echelleMax, e);
        }
    }
    return { juce::roundToInt (static_cast<float> (largeurBase) * e), juce::roundToInt (static_cast<float> (hauteurBase) * e) };
}

void PluginEditor::choisirEchelle (float e)
{
    e = juce::jlimit (echelleMin, echelleMax, e);
    setSize (juce::roundToInt (static_cast<float> (largeurBase) * e), juce::roundToInt (static_cast<float> (hauteurBase) * e));
}

void PluginEditor::ouvrirSelecteur (int indice)
{
    if (valeur (processor, "mode") != 0)
        return;
    cycle.ouverte = indice;
    if (indice >= 0)
        ouvrirBanque (false); // etape BA4 : le panneau de la case, plus large, passerait sous la banque
    selecteur.ouvrir (indice);
    contenu.repaint();
}

void PluginEditor::poserAccord (int indice, const juce::String& chiffrage)
{
    // Un accord glisse sur une case (retour 8 de Fx du 04/12) : il y est garde, et la case devient la case choisie.
    if (valeur (processor, "mode") != 0)
        return;
    juce::String erreur;
    const bool pose = processor.saisirCase (indice, chiffrage, erreur);
    ouvrirSelecteur (indice);
    if (! pose)
        selecteur.dire (erreur);
}

juce::ComboBox& PluginEditor::menuDuRole (int role) noexcept
{
    switch (role)
    {
        case compost_plugin::partieBasse: return basseJeu;
        case compost_plugin::partieArpege: return arpegeOrdre;
        case compost_plugin::partieMelodie: return melodieDensite;
        case compost_plugin::partieBatterie: return batteriePatron;
        case compost_plugin::partieNappe: return nappeMotif;
        case compost_plugin::partieContrechant: return contrechantJeu;
        default: return motif;
    }
}

juce::Button& PluginEditor::clipDuRole (int role) noexcept
{
    switch (role)
    {
        case compost_plugin::partieBasse: return clipBasse;
        case compost_plugin::partieArpege: return clipArpege;
        case compost_plugin::partieMelodie: return clipMelodie;
        case compost_plugin::partieBatterie: return clipBatterie;
        case compost_plugin::partieNappe: return clipNappe;
        case compost_plugin::partieContrechant: return clipContrechant;
        default: return clipAccords;
    }
}

juce::String PluginEditor::phraseConduite() const
{
    return valeur (processor, "texture") == 0 ? utf8 ("Chaque voix a son chemin, comme un chœur.")
                                              : utf8 ("Les voix bougent ensemble, comme un pad ou un power chord.");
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

// Etape BA3 (PALIER-5.md 8) ----------------------------------------------------------------------------------------
juce::String PluginEditor::textePresets() const
{
    // Etape CE2 : le cran du preset principal pose et son nom ("12 / 45 Bossa nova") ; aucun : "– / 45".
    if (messagePrincipal.isNotEmpty())
        return messagePrincipal;
    const auto& b = PluginProcessor::banquePrincipale();
    const int k = PluginProcessor::indicePrincipal (processor.principalCourant());
    if (k < 0)
        return utf8 ("– / ") + juce::String (static_cast<int> (b.size()));
    return juce::String (k + 1) + " / " + juce::String (static_cast<int> (b.size())) + " " + b[static_cast<size_t> (k)].nom;
}

bool PluginEditor::releverProgression()
{
    const auto grille = cycle.grilleAffichee();
    if (grille == grilleVue && progression.getButtonText().isNotEmpty())
        return false;
    grilleVue = grille;
    const int avant = progression.largeurVoulue();
    progression.setButtonText (grille.isNotEmpty() ? grille : utf8 ("…"));
    progression.repaint();
    // Le bouton prend la largeur de sa grille (120 a 260) : la ligne ne se replace que si cette largeur change.
    return juce::jlimit (120, 260, avant) != juce::jlimit (120, 260, progression.largeurVoulue());
}

// Etape BB ------------------------------------------------------------------------------------------------------------
void PluginEditor::ouvrirGrille (bool ouvrir)
{
    grilleOuverte = ouvrir && valeur (processor, "mode") == 0;
    if (! grilleOuverte)
    {
        grilleMessage.clear();
        grilleTexte.giveAwayKeyboardFocus();
    }
    placer();
    if (grilleOuverte)
    {
        ouvrirBanque (false); // la banque couvrirait le message d'un refus
        grilleCycleVue.clear(); // relu du cycle joue a l'ouverture
        releverGrille();
        grilleTexte.grabKeyboardFocus(); // Echap et Entree vont au champ
        grilleTexte.moveCaretToEnd();
    }
    montrerRefusGrille();
    contenu.repaint();
}

void PluginEditor::montrerRefusGrille()
{
    grilleRefus.setText (grilleMessage.isNotEmpty() ? utf8 ("Grille refusée : ") + grilleMessage : juce::String(), juce::dontSendNotification);
    grilleRefus.setVisible (grilleOuverte && grilleMessage.isNotEmpty()); // etape CB : par-dessus l'aide du panneau
    // Pas d'etat allume : l'orange est reserve a ce qui joue (PALIER-5.md 3.5) ; le texte dit l'etat.
    boutonGrille.setButtonText (grilleOuverte ? utf8 ("Fermer") : utf8 ("Grille"));
}

void PluginEditor::releverGrille()
{
    if (! grilleTexte.isVisible())
        return;
    const auto texte = processor.grilleTexte();
    if (texte == grilleCycleVue)
        return;
    grilleCycleVue = texte;
    // Pendant la frappe, le texte tape reste : le cycle ne le remplace qu'une fois la grille posee ou abandonnee.
    if (! grilleTexte.hasKeyboardFocus (true))
        grilleTexte.setText (texte, juce::dontSendNotification);
}

void PluginEditor::poserGrilleTexte()
{
    // Entree sur la grille telle que le cycle la joue : rien a poser (les cases libres le restent, la duree aussi).
    if (grilleTexte.getText().trim() == grilleCycleVue.trim())
    {
        grilleMessage.clear();
        grilleTexte.giveAwayKeyboardFocus();
        montrerRefusGrille();
        return;
    }
    juce::String erreur;
    int position = 0;
    if (processor.appliquerGrille (grilleTexte.getText(), erreur, position))
    {
        grilleMessage.clear();
        grilleCycleVue.clear(); // la minuterie reecrit la grille depuis le cycle recompose
        grilleTexte.giveAwayKeyboardFocus();
    }
    else
    {
        grilleMessage = erreur;
        if (position > 0)
            grilleTexte.setCaretPosition (position - 1);
    }
    montrerRefusGrille();
}

void PluginEditor::releverPresets()
{
    // Etape CE2 : le curseur suit le preset principal pose (rien pendant que l'utilisateur le tient) ; le titre le nomme.
    const bool chef = valeur (processor, "mode") == 0;
    const auto id = processor.principalCourant();
    if (id != principalVu) // un autre preset (ou aucun) : le refus d'avant ne se montre plus
    {
        principalVu = id;
        if (id.isNotEmpty())
            messagePrincipal.clear();
    }
    const int k = PluginProcessor::indicePrincipal (id);
    const auto nom = chef && k >= 0 ? PluginProcessor::banquePrincipale()[static_cast<size_t> (k)].nom : juce::String ("Compost");
    if (titre.getButtonText() != nom)
    {
        titre.setButtonText (nom);
        placer();
        contenu.repaint (titre.getBounds().expanded (40, 20));
    }
    titre.setEnabled (chef);
    if (presetsDeLUtilisateur || presets.isMouseButtonDown())
        return;
    presets.setEnabled (PluginProcessor::banquePrincipale().size() > 1);
    if (k >= 0 && juce::roundToInt (presets.getValue()) != k + 1)
    {
        presetsDeLUtilisateur = true; // ce n'est pas un geste : rien a poser
        presets.setValue (static_cast<double> (k + 1), juce::dontSendNotification);
        presetsDeLUtilisateur = false;
    }
    const auto texte = textePresets();
    if (texte != presetsVus)
    {
        presetsVus = texte;
        contenu.repaint (zoneTextePresets);
    }
}

void PluginEditor::choisirPreset()
{
    // Etape CE2 : le cran vise devient le preset principal (clic, glisser lache, molette, clavier, double-clic).
    const int k = juce::roundToInt (presets.getValue()) - 1;
    if (k != PluginProcessor::indicePrincipal (processor.principalCourant()))
        choisirPrincipal (k);
    releverPresets();
}

void PluginEditor::choisirPrincipal (int indice)
{
    juce::String erreur;
    messagePrincipal = processor.poserPrincipal (indice, erreur) ? juce::String() : erreur;
    if (messagePrincipal.isNotEmpty())
        processor.nommerPrincipal ({}); // un preset a moitie pose n'est pas nomme
    releverPresets();
    contenu.repaint();
}

juce::PopupMenu PluginEditor::menuBanquePrincipale() const
{
    // Etape CE2 (R4) : le grand menu, une colonne par famille (l'ordre du cadrage), les presets du plus lent au plus
    // rapide, avec leur tempo conseille ; le preset pose est coche. Identifiants : 1 + indice dans la banque.
    juce::PopupMenu menu;
    const auto& b = PluginProcessor::banquePrincipale();
    const auto courant = processor.principalCourant();
    bool premiere = true;
    for (const auto& f : PluginProcessor::famillesPrincipales())
    {
        std::vector<size_t> rangs;
        for (size_t k = 0; k < b.size(); ++k)
            if (b[k].famille == f.id)
                rangs.push_back (k);
        if (rangs.empty())
            continue;
        if (! premiere)
            menu.addColumnBreak();
        premiere = false;
        menu.addSectionHeader (f.nom);
        for (const auto k : rangs) // deja dans l'ordre des crans : tempo croissant
        {
            const auto& x = b[k];
            auto texte = x.nom + "   " + juce::String (x.tempo);
            if (x.mesure != "4/4")
                texte << " · " << x.mesure;
            juce::PopupMenu::Item item (texte);
            item.itemID = 1 + static_cast<int> (k);
            item.isTicked = x.id == courant;
            menu.addItem (item);
        }
    }
    return menu;
}

void PluginEditor::ouvrirBanque (bool ouvrir)
{
    if (ouvrir && valeur (processor, "mode") != 0)
        ouvrir = false;
    if (ouvrir == banque.isVisible())
        return;
    if (ouvrir)
    {
        ouvrirPreferences (false);
        liste.relever();
    }
    banque.setVisible (ouvrir);
    if (ouvrir)
    {
        banque.toFront (false);
        if (panneauPrefs.isVisible())
            panneauPrefs.toFront (false);
    }
    contenu.repaint();
}

void PluginEditor::replierMorceau (bool replie)
{
    processor.morceauReplie = replie;
    if (replie)
        ouvrirBanque (false);
    placer();
    contenu.repaint();
}

juce::String PluginEditor::resumeMorceau() const
{
    // Ligne Morceau repliee : la tonalite, la progression, la forme et la partie jouee, en une phrase.
    juce::String t;
    t << tonique.getText() << " " << gamme.getText().toLowerCase();
    if (grilleVue.isNotEmpty())
        t << utf8 ("  ·  ") << grilleVue;
    t << utf8 ("  ·  ") << forme.getText();
    if (const int j = parties.caseJouee(); j >= 0)
        t << utf8 ("  ·  ") << parties.nomCase (j);
    return t;
}

void PluginEditor::placerPanneauCase()
{
    // Sous le chiffrage de la case ouverte, aligne sur elle, sans sortir de la partition (rien ne bouge dessous).
    auto& panneau = selecteur.panneauCase();
    const int i = selecteur.indice();
    if (i < 0 || valeur (processor, "mode") != 0)
    {
        panneau.setVisible (false);
        enAvant = false;
        return;
    }
    auto zone = cycle.zoneChiffrageDe (i);
    if (zone.isEmpty())
        zone = { 0, 0, cycle.getWidth(), 30 };
    zone += cycle.getPosition();
    const auto partition = cycle.getBounds();
    const int x = juce::jlimit (partition.getX(), juce::jmax (partition.getX(), partition.getRight() - panneau.getWidth()), zone.getX());
    panneau.setTopLeftPosition (x, zone.getBottom() + 2);
    if (! panneau.isVisible() || ! enAvant)
    {
        // Par-dessus la partition (une fois, a l'ouverture) ; la banque et les Preferences restent au-dessus de lui.
        panneau.setVisible (true);
        panneau.toFront (false);
        if (banque.isVisible())
            banque.toFront (false);
        if (panneauPrefs.isVisible())
            panneauPrefs.toFront (false);
        enAvant = true;
    }
}

void PluginEditor::basculerStyle (int k)
{
    // Une etiquette : 100 % <-> 0 %. Un poids partiel (un etat d'avant, "un peu de" a 35 %, ou une automation) compte
    // comme allume : le clic l'eteint.
    if (k < 0 || k >= compost_plugin::nbStylesPeses)
        return;
    if (auto* param = processor.apvts.getParameter (compost_plugin::idsPoids[k]))
    {
        const bool allume = processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() > 0.005f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (allume ? 0.0f : 1.0f));
        param->endChangeGesture();
    }
    releverStyles();
    releverFormes();
}

void PluginEditor::releverStyles()
{
    // Les etiquettes montrent les poids tels qu'ils sont (automation, emplacement, etat) : allumee si le poids n'est pas
    // nul ; un poids partiel le dit dans son texte ("Latin 35 %").
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        const int w = juce::roundToInt (processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f);
        auto& b = etiquettes[static_cast<size_t> (k)];
        b.setToggleState (w > 0, juce::dontSendNotification);
        const auto texte = w > 0 && w < 100 ? nomEtiquette (k) + " " + juce::String (w) + " %" : nomEtiquette (k);
        if (b.getButtonText() != texte)
            b.setButtonText (texte);
    }
}

void PluginEditor::releverJoue()
{
    // Le menu "joue" montre le role de la piste ; sur un chef, un role sans portee est grise (on ne joue pas un role
    // retire : sa portee se remet par "+").
    const int role = processor.roleDeLaPiste();
    const int posees = valeur (processor, "mode") == 0 ? processor.porteesVues() : toutesLesPortees;
    if (posees != porteesJoueVues || role != joueVu)
    {
        porteesJoueVues = posees;
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            joue.setItemEnabled (r + 1, (posees & (1 << r)) != 0 || r == role);
    }
    // Etape BA1 : "Tous les roles" quand la piste envoie tous les roles (reglage sortie).
    const int voulu = valeur (processor, "sortie") == 1 ? idTousLesRoles : role + 1;
    if (role != joueVu || joue.getSelectedId() != voulu)
        joue.setSelectedId (voulu, juce::dontSendNotification);
    joueVu = role;
}

void PluginEditor::releverFormes()
{
    // Le menu des formes, de la plus courante a la plus rare, celles des styles allumes d'abord (regle
    // forme-filtre-style) ; refait seulement quand cet ordre change.
    if (const auto e = empreintePoids (processor); e == poidsDesFormes && forme.getNumItems() > 0)
        return;
    else
        poidsDesFormes = e;
    const auto& base = compost_plugin::baseEmbarquee();
    std::vector<std::pair<std::string, double>> poids;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        poids.emplace_back (compost_plugin::stylesPeses[k], processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load());
    const auto classees = compost::formesClassees (base, poids);
    juce::String cle;
    for (const auto* f : classees)
        cle << f->numero << ",";
    if (cle == formesVues && forme.getNumItems() > 0)
        return;
    formesVues = cle;
    forme.clear (juce::dontSendNotification);
    for (const auto* f : classees)
        forme.addItem (compost_plugin::accentuer (f->nom), f->numero + 1);
    forme.setSelectedId (valeur (processor, "forme") + 1, juce::dontSendNotification);
}

juce::String PluginEditor::etat() const
{
    const auto& commun = partage();
    const int instances = commun.instances.load();
    const int chefs = commun.chefs.load();
    const bool chef = valeur (processor, "mode") == 0;

    juce::String texte;
    if (processor.autonome) // etape BC : l'application est un chef seul
        texte << "Application autonome";
    else if (chef)
        texte << "Chef : " << juce::String (juce::jmax (0, instances - juce::jmax (1, chefs))) << " pupitre(s) vu(s)";
    else if (processor.vuChefPresent.load())
        texte << utf8 ("Pupitre : suit le chef");
    else
        texte << utf8 ("Pupitre : AUCUN chef vu dans ce processus, silence");
    if (const auto& t = processor.tableAffichee(); t.alerte[0] != 0)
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
    if (processor.oscActif.load()) // etape BG
    {
        texte << utf8 (" - OSC vers ") << processor.osc.adresse();
        if (processor.osc.etat() == SortieOsc::Etat::adresseFausse)
            texte << utf8 (" : adresse INTROUVABLE ou envoi refusé");
        if (const auto perdus = processor.osc.perdus(); perdus > 0)
            texte << " (" << juce::String (static_cast<int> (perdus)) << utf8 (" messages perdus)");
    }

    // Etape BH : l'accordage joue, la sortie, et ce qu'elle ne sait pas faire (notes au plus pres, glissade coupee).
    if (processor.micro.enMarche())
    {
        static const char* const noms[] = { "", "19 pas", "31 pas", "juste" };
        const int a = juce::jlimit (0, compost_plugin::nbAccordages - 1, processor.vuAccordage.load());
        texte << utf8 (" - accordage ") << utf8 (noms[a]) << (processor.micro.modeEnCours() == SortieMicro::mpe ? utf8 (" en MPE") : utf8 (" à la molette"));
        if (const auto n = processor.micro.approchees.load(); n > 0 && processor.micro.modeEnCours() == SortieMicro::molette)
            texte << " (" << juce::String (static_cast<int> (n)) << utf8 (" notes tenues ensemble au plus près : MPE pour les accords)");
        if (valeur (processor, "melodie_bend") > 0)
            texte << utf8 (" ; glissade de la mélodie coupée");
    }
    if (processor.vuLecture.load())
        texte << " - " << juce::String (processor.vuBpm.load(), 1) << " BPM";
    else
        texte << (processor.autonome ? utf8 (" - à l'arrêt : Lecture, en bas à gauche (ou la barre d'espace)")
                                     : utf8 (" - à l'arrêt : lance la lecture du DAW"));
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


void PluginEditor::adapter()
{
    // Chef ou pupitre, et le role : ce que montre la page (placer decide de chaque controle). Rien n'est grise (retour 2).
    dernierMode = valeur (processor, "mode");
    dernierePartie = processor.roleAfficheVu();
    dernierPlus = processor.plusOuverts.load();
    releverJoue();
    if (dernierMode != 0 && selecteur.indice() >= 0)
        selecteur.fermer();
    else if (dernierMode == 0 && selecteur.indice() < 0)
        selecteur.ouvrir (-1); // la palette, pour les reglages de ce chef
    releverTonalite(); // etape AI : le libelle dit le ton de la partie des l'ouverture
    releverProgression(); // etape BA3 : la grille sur le bouton Progression (il prend sa largeur)
    placer();
    cycle.actualiser();
    contenu.repaint();
}

void PluginEditor::releverTonalite()
{
    // Etape AI : un ton voisin decide de la tonique et du mode de la partie : Tonique et Mode grises, le libelle dit le ton.
    const auto r = processor.reglagesAffiches();
    const bool principale = processor.partiePrincipale();
    const bool voisin = r.tonalite != compost_plugin::tonaliteReglee;
    tonique.setEnabled (! voisin);
    gamme.setEnabled (! voisin);
    tonalite.setEnabled (! principale);
    const bool module = compost_plugin::partieModule (r);
    passage.setEnabled (module);
    // Etape CB (question de Fx du 09/12) : grises par choix, pas en attente. L'etat se lit sur le controle (intitule et
    // info-bulle) : la partie principale donne le ton ; le Passage ne sert qu'a une partie qui change de ton.
    const auto bulleTonalite = principale ? utf8 ("Grisée exprès : la partie principale (la première de la forme) donne le ton du "
                                                  "morceau, réglé par la Tonique et le Mode. Choisissez une autre partie pour lui "
                                                  "donner un ton voisin.")
                                          : utf8 ("Tonalité de la partie jouée : Réglée (la Tonique et le Mode) ou un ton voisin du "
                                                  "ton principal (dominante, relatif, homonyme, un demi-ton ou un ton au-dessus). "
                                                  "Défaut : Réglée.");
    if (tonalite.getTooltip() != bulleTonalite)
        tonalite.setTooltip (bulleTonalite);
    const auto bullePassage = module ? utf8 ("Comment la partie entre dans son ton et en sort : Pivot, Dominante secondaire ou "
                                             "Directe. Défaut : Pivot.")
                                     : utf8 ("Grisé exprès : le Passage ne sert qu'à une partie qui change de ton. Donnez-lui "
                                             "d'abord une Tonalité voisine.");
    if (passage.getTooltip() != bullePassage)
        passage.setTooltip (bullePassage);
    const auto textePassage = utf8 (module ? "Passage" : "Passage (sans)");
    for (auto& l : libelles)
        if (l.controle == &passage && l.texte != textePassage)
        {
            l.texte = textePassage;
            repaint();
        }
    juce::String texte = utf8 (principale ? "Tonalité : partie principale, elle donne le ton" : "Tonalité de cette partie");
    if (voisin && r.tonique >= 0 && r.tonique < 12 && r.gamme >= 0 && r.gamme < compost_plugin::nbModes)
        texte << " : " << PluginProcessor::nomsDesNotes()[r.tonique] << " " << PluginProcessor::nomsDesModes()[r.gamme].toLowerCase();
    if (texte == derniereTonalite)
        return;
    derniereTonalite = texte;
    for (auto& l : libelles)
        if (l.controle == &tonalite)
            l.texte = texte;
    repaint();
}

void PluginEditor::timerCallback()
{
    processor.rafraichirTableAffichee(); // etape AA : la seule copie de la table, quand elle a change
    const int courant = processor.emplacementCourant();
    parties.actualiser();
    suivreAssigner(); // etape BA1 : la macro suivante apprend
    suivrePreset();   // etape BF : le nom du preset courant (rappel par l'hote, etat relu)
    if (const int n = nombrePupitres(); n != pupitresVus)
    {
        pupitresVus = n;
        contenu.repaint (zoneBulle.expanded (8));
    }
    macros.actualiser();
    releverTaille();
    cycle.actualiser(); // portees posees, table : les boutons des portees suivent

    if (valeur (processor, "mode") != dernierMode || processor.roleAfficheVu() != dernierePartie
        || processor.plusOuverts.load() != dernierPlus)
        adapter();
    releverJoue();
    releverTonalite();
    releverStyles();
    releverFormes();
    // Etape BA3 : le bouton Progression dit la grille jouee (il prend sa largeur), les Presets suivent la banque, le resume
    // du morceau replie suit tout.
    if (releverProgression())
    {
        placer();
        contenu.repaint();
    }
    releverPresets();
    releverGrille(); // etape BB : la grille texte suit le cycle joue
    if (processor.morceauReplie.load())
        if (const auto r = resumeMorceau(); r != resumeVu)
        {
            resumeVu = r;
            contenu.repaint (zoneResume);
        }
    if (forme.getSelectedId() != valeur (processor, "forme") + 1)
        forme.setSelectedId (valeur (processor, "forme") + 1, juce::dontSendNotification);
    releverPorts (false); // la liste des ports n'est relue qu'a l'ouverture du menu (pas d'enumeration en boucle)
    releverOsc(); // etape BG : etat relu, preset, autre instance de la meme fenetre

    // Selecteur ouvert : si la gamme, les sons, la longueur du cycle, la tonique ou l'emplacement changent (geste,
    // automation, preset), ce qu'il propose ne vaut plus : on le rouvre sur la meme case si elle est encore dans le
    // cycle, sinon on le ferme.
    const juce::String empreinte = juce::String (valeur (processor, "gamme")) + "/" + juce::String (valeur (processor, "sons"))
                                   + "/" + juce::String (valeur (processor, "accords")) + "/" + juce::String (valeur (processor, "tonique"))
                                   + "/" + juce::String (courant) + "/" + juce::String (valeur (processor, "chiffrage"))
                                   + "/" + formesVues + "/" + empreintePoids (processor)
                                   + "/" + juce::String (valeur (processor, "tonalite_partie")) + "/" + juce::String (valeur (processor, "passage_partie"))
                                   + "/" + juce::String (processor.tonPrincipal()) + "/" + juce::String (processor.partiePrincipale() ? 1 : 0);
    if (empreinte != derniereEmpreinte)
    {
        derniereEmpreinte = empreinte;
        if (valeur (processor, "mode") == 0)
        {
            // Le bandeau se remet a jour sur place (memes boutons s'ils valent encore, anciennes suggestions attenuees).
            const int i = selecteur.indice();
            if (i >= 0 && i < valeur (processor, "accords"))
                ouvrirSelecteur (i);
            else if (i >= 0)
                selecteur.fermer();
            else
                selecteur.ouvrir (-1);
        }
    }

    const auto nouveau = etat();
    if (nouveau != dernierEtat)
    {
        dernierEtat = nouveau;
        contenu.repaint();
    }
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background); // le contenu se dessine a l'echelle par-dessus (peindre)
}

void PluginEditor::releverTaille()
{
    // Le menu Taille montre le palier courant ; une taille reglee au coin entre deux paliers : son pourcentage, sans choix.
    int palier = -1;
    for (int k = 0; k < nbPaliers; ++k)
        if (std::abs (echelle() - paliers[k]) < 0.006f)
            palier = k;
    const int pourcent = juce::roundToInt (echelle() * 100.0f);
    const int vu = palier >= 0 ? palier : 1000 + pourcent;
    if (vu != tailleVue)
    {
        tailleVue = vu;
        if (palier >= 0)
            taille.setSelectedId (palier + 1, juce::dontSendNotification);
        else
            taille.setText (juce::String (pourcent) + " %", juce::dontSendNotification);
    }
}

void PluginEditor::PanneauPrefs::paint (juce::Graphics& g)
{
    // Un panneau flottant : fond de cadre, filet, titre ; l'intitule de chaque controle au-dessus de lui.
    const auto z = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (z, 3.0f);
    g.setColour (c::line);
    g.drawRoundedRectangle (z.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (c::dim);
    g.setFont (droz::ui::body (13.0f));
    g.drawText (titre, getLocalBounds().reduced (12, 8).removeFromTop (16), juce::Justification::centredLeft, true);
    g.setFont (droz::ui::body (13.0f));
    for (const auto& l : libelles)
        if (l.second->isVisible())
            g.drawText (l.first, l.second->getBounds().withY (l.second->getY() - 15).withHeight (14), juce::Justification::centred, true);
}

int PluginEditor::nombrePupitres() const
{
    // Les instances du processus moins les chefs (sans chef : toutes sont des pupitres).
    const auto& commun = partage();
    return juce::jmax (0, commun.instances.load() - commun.chefs.load());
}

void PluginEditor::poserAdresseOsc()
{
    // Etape BG : une adresse lisible est prise (le fil d'envoi la lit au message suivant) ; sinon l'ancienne revient.
    processor.osc.choisir (adresseOsc.getText());
    adresseOsc.setText (processor.osc.adresse(), juce::dontSendNotification);
}

void PluginEditor::releverOsc()
{
    const int voulu = processor.oscActif.load() ? 2 : 1;
    if (ligneOsc.marche.getSelectedId() != voulu)
        ligneOsc.marche.setSelectedId (voulu, juce::dontSendNotification);
    if (! adresseOsc.hasKeyboardFocus (true) && adresseOsc.getText() != processor.osc.adresse())
        adresseOsc.setText (processor.osc.adresse(), juce::dontSendNotification);
    ligneOsc.essai.setEnabled (processor.oscActif.load());
}

void PluginEditor::placerPreferences()
{
    // Le panneau sous la roue, cale a droite ; une colonne : Assigner, Port MIDI, OSC et son adresse (etape BG), Chiffrage,
    // Critique, puis Croches et
    // Groove (chef seulement : toute la piste).
    const bool chef = valeur (processor, "mode") == 0;
    ternaire.setVisible (chef);
    groove.setVisible (chef);
    accordage.setVisible (chef); // etape BH : l'accordage vient du chef ; la sortie est a chaque instance
    microSortie.setVisible (true);
    constexpr int largeur = 260, marge = 12;
    int y = marge + 16 + 8;
    for (auto& l : panneauPrefs.libelles)
    {
        auto* x = l.second;
        if (! x->isVisible())
            continue;
        y += 15;
        int h = m::row;
        if (auto* cr = dynamic_cast<Crans*> (x))
        {
            cr->compact = true;
            x->setBounds (marge, y, juce::jmin (largeur - 2 * marge, cr->largeurCompacte()), h);
            x->setBounds (x->getBounds().withX ((largeur - x->getWidth()) / 2));
        }
        else
            x->setBounds (marge, y, largeur - 2 * marge, h);
        y += h + 10;
    }
    panneauPrefs.setBounds (preferences.getRight() - largeur, preferences.getBottom() + 6, largeur, y + 2);
}

// Etape BF (CHAINE-7.md, presets) -------------------------------------------------------------------------------------

juce::PopupMenu PluginEditor::menuPresets()
{
    // Usine (un sous-menu, un preset par style), puis les presets de l'utilisateur (leur portee entre parentheses quand
    // ce n'est pas tous les roles), puis Sauver, Renommer le courant, Ouvrir le dossier.
    const bool chef = valeur (processor, "mode") == 0;
    juce::PopupMenu menu, usine;
    const auto courant = processor.presetCourant();
    const auto usines = PluginProcessor::presetsUsine();
    for (size_t k = 0; k < usines.size(); ++k)
        usine.addItem (1000 + static_cast<int> (k), usines[k].nom, chef,
                       processor.identitePresetCourant().isNotEmpty() ? processor.identitePresetCourant() == usines[k].id : usines[k].nom == courant);
    menu.addSectionHeader (utf8 ("Usine"));
    menu.addSubMenu (utf8 ("Un par style"), usine, chef);
    const auto miens = processor.presetsUtilisateur();
    presetsDuMenu = miens; // relecture : le choix vise la liste montree, meme si le dossier change pendant que le menu est ouvert
    const auto identite = processor.identitePresetCourant();
    const auto estCourant = [&] (const PluginProcessor::Preset& p)
    { return identite.isNotEmpty() ? identite == (p.usine ? p.id : p.fichier.getFullPathName()) : p.nom == courant; };
    menu.addSectionHeader (utf8 ("Mes presets"));
    if (miens.empty())
        menu.addItem (-1, utf8 ("(aucun pour l'instant)"), false);
    for (size_t k = 0; k < miens.size() && k < 500; ++k)
    {
        const auto& p = miens[k];
        auto texte = p.nom;
        if (p.portee != PluginProcessor::presetTous)
            texte << " (" << PluginProcessor::nomDeLaPortee (p.portee) << ")";
        menu.addItem (2000 + static_cast<int> (k), texte, chef || p.portee != PluginProcessor::presetTous, estCourant (p));
    }
    menu.addSeparator();
    menu.addItem (1, utf8 ("Sauver…"));
    const bool renommable = std::any_of (miens.begin(), miens.end(), estCourant);
    menu.addItem (2, utf8 ("Renommer « ") + (courant.isNotEmpty() ? courant : utf8 ("…")) + utf8 (" »…"), renommable);
    menu.addItem (3, utf8 ("Ouvrir le dossier des presets"));
    return menu;
}

void PluginEditor::choisirDansMenuPresets (int id)
{
    juce::String erreur;
    if (id == 1)
        ouvrirPanneauPreset (true, false);
    else if (id == 2)
        ouvrirPanneauPreset (true, true);
    else if (id == 3)
    {
        const auto dossier = processor.dossierPresets();
        dossier.createDirectory();
        dossier.startAsProcess(); // le gestionnaire de fichiers du systeme
    }
    else if (id >= 1000 && id < 2000)
    {
        const auto usines = PluginProcessor::presetsUsine();
        if (id - 1000 < static_cast<int> (usines.size()) && ! processor.rappelerPreset (usines[static_cast<size_t> (id - 1000)], erreur))
            messagePreset = erreur;
    }
    else if (id >= 2000)
    {
        const auto& miens = presetsDuMenu;
        if (id - 2000 < static_cast<int> (miens.size()) && ! processor.rappelerPreset (miens[static_cast<size_t> (id - 2000)], erreur))
            messagePreset = erreur;
    }
    if (erreur.isNotEmpty())
    {
        // Le refus se lit dans le panneau (Fermer le ferme), sous le menu ; rien a sauver (Sauver cache : un Entree
        // reflexe n'ecrit rien).
        renommage = false;
        ouvrirPanneauPreset (true, false);
        validerPreset.setVisible (false);
        nomPreset.setVisible (false);
        porteePreset.setVisible (false);
        panneauPreset.titre = utf8 ("Preset");
        placerPanneauPreset();
        messagePreset = erreur;
        textePreset.texte = erreur;
        textePreset.repaint();
    }
    suivrePreset();
    adapter();
}

void PluginEditor::ouvrirPanneauPreset (bool ouvrir, bool renommer)
{
    if (! ouvrir)
    {
        panneauPreset.setVisible (false);
        nomPreset.giveAwayKeyboardFocus();
        return;
    }
    ouvrirPreferences (false);
    ouvrirBanque (false);
    renommage = renommer;
    remplacerPreset = false;
    messagePreset.clear();
    textePreset.texte.clear();
    const bool chef = valeur (processor, "mode") == 0;
    const auto courant = processor.presetCourant();
    validerPreset.setVisible (true);
    nomPreset.setVisible (true);
    if (renommer)
    {
        presetARenommer = {};
        const auto identite = processor.identitePresetCourant();
        for (const auto& p : processor.presetsUtilisateur())
            if (identite.isNotEmpty() ? identite == p.fichier.getFullPathName() : p.nom == courant)
                presetARenommer = p;
        if (presetARenommer.fichier == juce::File())
        {
            panneauPreset.setVisible (false);
            return;
        }
    }
    panneauPreset.titre = renommer ? utf8 ("Renommer le preset") : utf8 ("Sauver un preset");
    nomPreset.setText (renommer ? presetARenommer.nom : (courant.isNotEmpty() ? courant : juce::String()), juce::dontSendNotification);
    porteeRoleVue = processor.roleAfficheVu();
    porteePreset.options = { utf8 ("Tous les rôles"), PluginProcessor::nomDeLaPortee (porteeRoleVue) };
    porteePreset.curseur.setValue (chef ? 0.0 : 1.0, juce::dontSendNotification);
    porteePreset.setEnabled (chef); // un pupitre ne sauve que son role (le morceau vit dans le chef)
    porteePreset.setVisible (! renommer);
    validerPreset.setButtonText (renommer ? utf8 ("Renommer") : utf8 ("Sauver"));
    placerPanneauPreset();
    panneauPreset.setVisible (true);
    panneauPreset.toFront (false);
    nomPreset.selectAll();
    if (isShowing())
        nomPreset.grabKeyboardFocus();
}

void PluginEditor::placerPanneauPreset()
{
    constexpr int largeur = 300, marge = 12;
    int y = marge + 16 + 8 + 15;
    if (nomPreset.isVisible())
    {
        nomPreset.setBounds (marge, y, largeur - 2 * marge, m::row);
        y += m::row + 10;
    }
    if (porteePreset.isVisible())
    {
        y += 15;
        porteePreset.compact = true;
        const int l = juce::jmin (largeur - 2 * marge, porteePreset.largeurCompacte());
        porteePreset.setBounds ((largeur - l) / 2, y, l, m::row);
        y += m::row + 10;
    }
    textePreset.setBounds (marge, y, largeur - 2 * marge, 30);
    y += 30 + 4;
    fermerPreset.setBounds (largeur - marge - 84, y, 84, m::row);
    validerPreset.setBounds (fermerPreset.getX() - m::gap - 96, y, 96, m::row);
    y += m::row + marge;
    const int x = juce::jlimit (4, largeurBase - largeur - 4, boutonPreset.getX() + boutonPreset.getWidth() / 2 - largeur / 2);
    panneauPreset.setBounds (x, boutonPreset.getBottom() + 6, largeur, y);
}

void PluginEditor::validerPanneauPreset()
{
    if (! validerPreset.isVisible())
        return;
    juce::String erreur;
    const auto nom = nomPreset.getText().trim();
    bool ok = false;
    if (renommage)
        ok = processor.renommerPreset (presetARenommer, nom, erreur);
    else
    {
        const int portee = porteePreset.choisie() == 0 ? PluginProcessor::presetTous : porteeRoleVue;
        ok = processor.sauverPreset (nom, portee, remplacerPreset, erreur);
        if (! ok && erreur.contains (utf8 ("existe déjà")))
        {
            // Un second clic remplace (le bouton le dit).
            remplacerPreset = true;
            erreur << utf8 (" : « Remplacer » l'écrase.");
            validerPreset.setButtonText (utf8 ("Remplacer"));
        }
    }
    if (ok)
    {
        ouvrirPanneauPreset (false);
        suivrePreset();
        return;
    }
    messagePreset = erreur;
    textePreset.texte = erreur;
    textePreset.repaint();
}

void PluginEditor::suivrePreset()
{
    const auto nom = processor.presetCourant();
    const auto texte = nom.isNotEmpty() ? nom : utf8 ("Aucun");
    if (texte == presetVu)
        return;
    presetVu = texte;
    boutonPreset.setButtonText (texte);
    boutonPreset.setTooltip (boutonPreset.getTooltip().upToFirstOccurrenceOf (utf8 ("\n\nCourant"), false, false)
                             + (nom.isNotEmpty() ? utf8 ("\n\nCourant : ") + nom : juce::String()));
    if (ready)
    {
        placer(); // la largeur du bouton suit le nom
        contenu.repaint();
    }
}

void PluginEditor::MessagePreset::paint (juce::Graphics& g)
{
    g.setColour (droz::ui::colours::text);
    g.setFont (droz::ui::body (13.0f));
    g.drawFittedText (texte, getLocalBounds(), juce::Justification::centredLeft, 2, 1.0f);
}

void PluginEditor::ouvrirPreferences (bool ouvrir)
{
    if (ouvrir == panneauPrefs.isVisible())
        return;
    if (ouvrir)
    {
        fondPartition.curseur.setValue (processor.partitionPapier.load() ? 1.0 : 0.0, juce::dontSendNotification); // etat relu entre-temps
        placerPreferences();
        panneauPrefs.toFront (false);
    }
    panneauPrefs.setVisible (ouvrir);
    preferences.setToggleState (ouvrir, juce::dontSendNotification);
}

void PluginEditor::assigner (bool actif)
{
    // Etape BA1 (PALIER-5.md 8 ; point 15 des retours sur la 0.1.5) : le mode Assigner. Les macros passent sur la page
    // Libre ; la prochaine macro libre apprend (le prochain reglage touche par un geste lui va, sur toute sa plage, et
    // elle prend son nom). Le controleur se relie ensuite a la macro dans l'hote (MIDI Map de Live) : regle "assigner"
    // de FICHE.md. Fin : "Termine", ou plus aucune macro libre.
    auto& m = processor.lesMacros();
    modeAssigner = actif;
    derniereAssignee = macroEnAttente = -1;
    if (actif)
    {
        if (m.page() != compost_plugin::Macros::pageLibre)
            m.choisirPage (compost_plugin::Macros::pageLibre);
        macros.ouvrir (-1);
        macros.replier (false);
        suivreAssigner();
    }
    else if (m.apprentissage() >= 0)
        m.apprendre (-1);
    assignerMidi.setToggleState (actif, juce::dontSendNotification);
    macros.actualiser();
    placer();
    contenu.repaint();
}

void PluginEditor::suivreAssigner()
{
    if (! modeAssigner)
        return;
    auto& m = processor.lesMacros();
    if (m.apprentissage() >= 0)
        return; // une macro attend son reglage
    if (m.page() != compost_plugin::Macros::pageLibre)
    {
        assigner (false); // la page a change : le mode s'arrete
        return;
    }
    // La macro qui vient d'apprendre devient la derniere assignee ; la suivante libre apprend.
    const int avant = derniereAssignee;
    if (macroEnAttente >= 0 && ! m.macro (macroEnAttente).cibles.empty())
        derniereAssignee = macroEnAttente;
    macroEnAttente = -1;
    int libre = -1;
    for (int k = 0; k < compost_plugin::Macros::nb && libre < 0; ++k)
        if (m.macro (k).cibles.empty())
            libre = k;
    if (libre < 0)
    {
        if (derniereAssignee != avant || macroEnAttente != -1)
            contenu.repaint(); // une fois : la consigne dit que tout est pris
        return; // plus de macro libre : la consigne le dit, "Termine" ferme
    }
    m.apprendre (libre);
    macroEnAttente = libre;
    contenu.repaint();
}

juce::String PluginEditor::texteAssigner() const
{
    const auto& m = processor.lesMacros();
    const int k = m.apprentissage();
    juce::String t;
    if (derniereAssignee >= 0)
        t << m.nomDe (derniereAssignee) << utf8 (" → Macro ") << (derniereAssignee + 1) << utf8 (". ");
    if (k >= 0)
        t << utf8 ("1. Clique un réglage : il va à la Macro ") << (k + 1)
          << utf8 (", qui prend son nom. 2. Dans Live, MIDI Map (Ctrl+M) : clique Macro ") << (k + 1)
          << utf8 (" du plugin, tourne un potard ou frappe un pad.");
    else
        t << utf8 ("Les 8 macros de la page Libre sont prises : retire un réglage d'une macro (clic sur son nom) ou « Terminé ».");
    return t;
}

juce::String PluginEditor::etatCourt (bool ligneDuHaut) const
{
    if (ligneDuHaut)
        return processor.vuLecture.load() ? utf8 ("Lecture, ") + juce::String (processor.vuBpm.load(), 1).replaceCharacter ('.', ',') + " BPM"
                                          : utf8 ("À l'arrêt");
    if (valeur (processor, "mode") == 0)
    {
        const auto& commun = partage();
        const int pupitres = juce::jmax (0, commun.instances.load() - juce::jmax (1, commun.chefs.load()));
        return juce::String (pupitres) + (pupitres > 1 ? " pupitres vus" : " pupitre vu");
    }
    return processor.vuChefPresent.load() ? utf8 ("Suit le chef") : utf8 ("Aucun chef vu");
}

void PluginEditor::peindre (juce::Graphics& g)
{
    g.fillAll (c::background);
    // Etape BA1 : la version passe dans le titre des Preferences (la droite de l'en-tete porte la roue).
    auto area = droz::ui::drawHeader (g, juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), {}); // etape CE2 : le titre est un bouton
    droz::ui::drawFooter (g, area, dernierEtat);

    const bool chef = valeur (processor, "mode") == 0;
    const int partie = processor.roleAfficheVu(); // etape AA : les reglages de la portee affichee
    {
        // Le bandeau du bas, reserve aux motifs (etape WB) : le nom de chaque role au-dessus de son curseur, celui de la
        // piste en clair avec sa marque orange ("c'est regle ici", comme sa portee) ; puis les autres reglages du role.
        droz::ui::drawPanel (g, cadre);
        static const char* const titres[compost_plugin::nbRoles] = { "Basse : jeu", "Accords : motif", "Arp\xc3\xa8ge : ordre",
                                                                     "M\xc3\xa9lodie : densit\xc3\xa9", "Batterie : patron", "Nappe : motif",
                                                                     "Contrechant : jeu" };
        g.setFont (droz::ui::caps (13.0f)); // etape AB2 : titres de zone en capitales 12 (PALIER-5.md 3.3)
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
        {
            const auto z = zonesRoles[static_cast<size_t> (r)];
            if (z.isEmpty())
                continue;
            if (r == processor.roleDeLaPiste()) // la marque orange : le role JOUE, comme sur sa portee (etape AA)
            {
                g.setColour (c::accent);
                g.fillRect (z.withWidth (3));
            }
            // Etape BA2 : le titre dans la couleur de la voix (la meme que sa portee), plus pale si elle n'est pas affichee.
            // Etape BA3 (PALIER-5.md 8) : "NOM · jeu" sur une ligne ; s'il manque de place, le nom de la voix finit par "...",
            // jamais ce qu'on regle.
            const auto titre = utf8 (titres[r]);
            const auto nom = droz::ui::upper (titre.upToFirstOccurrenceOf (" : ", false, false));
            const auto suite = utf8 (" · ") + titre.fromFirstOccurrenceOf (" : ", false, false);
            auto zt = z.withTrimmedLeft (9);
            const auto policeSuite = droz::ui::body (13.0f);
            const int lSuite = juce::roundToInt (juce::GlyphArrangement::getStringWidth (policeSuite, suite)) + 2;
            const int lNom = juce::jmin (zt.getWidth() - lSuite, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::caps (13.0f), nom)) + 2);
            g.setFont (droz::ui::caps (13.0f));
            g.setColour (Cycle::couleurVoix (r).withMultipliedAlpha (r == partie ? 1.0f : 0.75f));
            g.drawText (nom, zt.removeFromLeft (juce::jmax (0, lNom)), juce::Justification::centredLeft, true);
            g.setFont (policeSuite);
            g.setColour (c::dim);
            g.drawText (suite, zt, juce::Justification::centredLeft, false);
        }
        if (! zoneTitreRole.isEmpty()) // etape AB2 : le nom du role affiche au-dessus de "Plus"
        {
            g.setColour (c::text);
            g.setFont (droz::ui::caps (13.0f));
            g.drawText (droz::ui::upper (utf8 (nomDePortee (partie))), zoneTitreRole, juce::Justification::centredLeft);
        }
        if (! zonePhrase.isEmpty()) // ce que fait la conduite des voix choisie, en clair (retour 11 de Fx du 04/12)
        {
            g.setColour (c::dim);
            g.setFont (droz::ui::body (13.0f));
            g.drawFittedText (phraseConduite(), zonePhrase, juce::Justification::centredLeft, 3);
        }
    }
    // Etape BA3 (PALIER-5.md 8) : les titres MORCEAU (fleche : replier, deplier) et PARTIES dans leur colonne ; replie, le
    // resume du morceau sur la meme ligne ; le texte des Presets ("n / N") a droite de son curseur.
    if (! zoneMorceau.isEmpty())
    {
        const bool replie = processor.morceauReplie.load();
        auto z = zoneMorceau.withHeight (m::row);
        const auto f = z.removeFromLeft (14).toFloat().withSizeKeepingCentre (8.0f, 8.0f);
        juce::Path fleche;
        if (replie)
        {
            fleche.startNewSubPath (f.getX() + 2.0f, f.getY());
            fleche.lineTo (f.getRight() - 1.0f, f.getCentreY());
            fleche.lineTo (f.getX() + 2.0f, f.getBottom());
        }
        else
        {
            fleche.startNewSubPath (f.getX(), f.getY() + 2.0f);
            fleche.lineTo (f.getCentreX(), f.getBottom() - 1.0f);
            fleche.lineTo (f.getRight(), f.getY() + 2.0f);
        }
        g.setColour (c::dim);
        g.strokePath (fleche, juce::PathStrokeType (1.5f));
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("MORCEAU", z.withTrimmedLeft (4), juce::Justification::centredLeft, false);
        if (! zoneResume.isEmpty())
        {
            g.setColour (c::text);
            g.setFont (droz::ui::body (14.0f));
            g.drawText (resumeMorceau(), zoneResume, juce::Justification::centredLeft, true);
        }
    }
    if (! zoneParties.isEmpty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("PARTIES", zoneParties.withHeight (m::row).withTrimmedLeft (18), juce::Justification::centredLeft, false);
    }
    if (! zoneTextePresets.isEmpty() && presets.isVisible())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (textePresets(), zoneTextePresets, juce::Justification::centredLeft, true);
    }

    // Etape BA1 : la bulle du nombre de pupitres, en haut a droite de "Pupitre" (chef comme pupitre ; PALIER-5.md 8).
    if (! zoneBulle.isEmpty()) // etape BC : pas de bulle dans l'application autonome
    {
        const auto texte = juce::String (nombrePupitres());
        const auto police = droz::ui::body (13.0f);
        const float l = juce::jmax (16.0f, juce::GlyphArrangement::getStringWidth (police, texte) + 8.0f);
        const auto bulle = juce::Rectangle<float> (static_cast<float> (zoneBulle.getRight()) - l, static_cast<float> (zoneBulle.getY()), l, 16.0f);
        g.setColour (c::text);
        g.fillRoundedRectangle (bulle, 8.0f);
        g.setColour (c::background);
        g.setFont (police);
        g.drawText (texte, bulle, juce::Justification::centred, false);
    }

    // Etape BA1 : le cadre fin de la roue des Preferences (comme les cases de l'en-tete).
    g.setColour (panneauPrefs.isVisible() ? c::dim : c::line);
    g.drawRoundedRectangle (preferences.getBounds().toFloat().reduced (0.5f), 3.0f, 1.0f);

    // Etape BA1 : le bandeau du mode Assigner (le titre en orange : "c'est regle ici" ; un filet orange dessous).
    if (! zoneAssigner.isEmpty())
    {
        g.setColour (c::panel);
        g.fillRect (zoneAssigner);
        g.setColour (c::accent);
        g.fillRect (zoneAssigner.withTop (zoneAssigner.getBottom() - 1));
        auto z = zoneAssigner.withTrimmedLeft (m::margin).withRight (assignerFini.getX() - m::gap);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("ASSIGNER", z.removeFromLeft (96), juce::Justification::centredLeft);
        g.setColour (c::text);
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (texteAssigner(), z, juce::Justification::centredLeft, 1, 0.8f);
    }

    // Le casque de l'Ecoute (retour 2 du 04/12 : une pre-ecoute, a ne pas confondre avec une sortie).
    {
        const auto z = zoneCasque.toFloat();
        const float cx = z.getCentreX(), cy = z.getCentreY();
        juce::Path arceau;
        arceau.addCentredArc (cx, cy + 1.0f, 5.5f, 5.5f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
        g.setColour (c::dim);
        g.strokePath (arceau, juce::PathStrokeType (1.5f));
        g.fillRoundedRectangle (cx - 7.0f, cy, 3.5f, 6.0f, 1.0f);
        g.fillRoundedRectangle (cx + 3.5f, cy, 3.5f, 6.0f, 1.0f);
    }

    // Etape BA3 (PALIER-5.md 8, "Pupitre") : "PUPITRE", puis "Pupitre de <voix> · suit le chef", la voix dans sa couleur ;
    // le cadre de la fenetre dans la couleur de la voix jouee.
    if (! chef)
    {
        const int joueParLaPiste = processor.roleDeLaPiste();
        const auto couleur = Cycle::couleurVoix (joueParLaPiste);
        g.setColour (couleur);
        g.drawRect (juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), 2);
        auto z = zoneTitrePupitre;
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("PUPITRE", z.removeFromLeft (88).withTrimmedLeft (18), juce::Justification::centredLeft, false);
        z.removeFromLeft (m::gap);
        const auto police = droz::ui::body (14.0f);
        g.setFont (police);
        const auto morceau = [&] (const juce::String& t, juce::Colour col)
        {
            const int l = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, t)) + 1;
            g.setColour (col);
            g.drawText (t, z.removeFromLeft (juce::jmin (l, z.getWidth())), juce::Justification::centredLeft, false);
        };
        const auto& t = processor.tableAffichee();
        morceau (utf8 ("Pupitre de "), c::dim);
        morceau (utf8 (nomDePortee (joueParLaPiste)), couleur);
        if (processor.vuChefPresent.load() && t.cases > 0)
        {
            juce::String suite = utf8 (" · suit le chef");
            if (t.tonique >= 0 && t.gamme >= 0 && t.gamme < compost_plugin::nbModes)
                suite << utf8 (" · ") << PluginProcessor::nomsDesNotes()[t.tonique] << " " << PluginProcessor::nomsDesModes()[t.gamme].toLowerCase();
            morceau (suite, c::dim);
        }
        else
            morceau (utf8 (" · aucun chef vu dans ce processus, il se tait"), c::dim);
    }
    // Etape AB2 (PALIER-5.md 3.3, question 7 a) : les libelles en minuscules, police de texte 12, gris ; les capitales
    // restent aux titres de zone.
    // Etape BA1 (PALIER-5.md 8) : l'intitule de chaque choix centre AU-DESSUS de son controle, jamais a gauche ; 11 points
    // dans l'en-tete (sa hauteur), 12 ailleurs.
    for (const auto& l : libelles)
    {
        if (! l.controle->isVisible())
            continue;
        g.setFont (droz::ui::body (l.zone.getBottom() <= m::header ? 11.0f : 12.0f));
        g.setColour (c::dim);
        g.drawFittedText (l.texte, l.zone, juce::Justification::centred, 1);
    }
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // La page se dessine a la taille de base et se met a l'echelle de la fenetre (rapport fixe).
    const float e = juce::jmin (static_cast<float> (getWidth()) / static_cast<float> (largeurBase),
                                static_cast<float> (getHeight()) / static_cast<float> (hauteurBase));
    contenu.setTransform (juce::AffineTransform::scale (juce::jmax (0.1f, e)));
    contenu.setBounds (0, 0, largeurBase, hauteurBase);
    placer();
    releverTaille();
}

void PluginEditor::placer()
{
    const bool chef = valeur (processor, "mode") == 0;
    const int partie = processor.roleAfficheVu(); // etape AA : les reglages de la portee affichee, pas forcement celle jouee

    auto area = juce::Rectangle<int> (0, 0, largeurBase, hauteurBase);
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
    // Etape BA1 (PALIER-5.md 8, "curseurs a cases") : un curseur a crans dont les options tiennent cote a cote dans sa place
    // devient une rangee de cases (une rangee de haut) ; sinon il garde son curseur et ses options dessous.
    const auto hauteurDe = [] (juce::Component* controle)
    {
        const auto* cr = dynamic_cast<Crans*> (controle);
        return cr != nullptr && ! cr->compact ? Crans::hauteur : m::row;
    };
    const auto ajuster = [] (juce::Component* controle, int largeur)
    {
        if (auto* cr = dynamic_cast<Crans*> (controle); cr != nullptr && cr->libelleCompact.isEmpty())
            cr->compact = cr->largeurCompacte() <= largeur;
    };
    // Une colonne : libelle au-dessus, controle dessous (un curseur a crans a ses options sous lui).
    const auto colonne = [&] (juce::Rectangle<int>& ligne, int largeur, juce::Component* controle)
    {
        auto col = ligne.removeFromLeft (juce::jmin (largeur, ligne.getWidth()));
        ligne.removeFromLeft (juce::jmin (m::gap, ligne.getWidth()));
        libelleDe (controle) = col.removeFromTop (14);
        ajuster (controle, col.getWidth());
        controle->setBounds (col.removeFromTop (hauteurDe (controle)));
        controle->setVisible (true);
    };
    const int hC = 14 + Crans::hauteur; // une rangee : libelle, curseur a crans et ses options

    // Ce que montre la page : la forme, la tonalite et la banque de progressions sur un chef seulement ; le cadre du bas
    // montre les reglages du role choisi. La graine n'est plus en facade (le de la tire ; elle reste un parametre de
    // l'hote).
    // Etape BA3 : la ligne Morceau (tonalite, progression, presets, de, ton et passage de la partie) et la ligne Parties
    // (forme, parties, energie, Enchainer) sur un chef deplie ; la banque, flottante, dans son panneau.
    const bool deplie = chef && ! processor.morceauReplie.load();
    juce::Component* duChef[] = { &tonique, &gamme, &de, &forme, &parties, &enchainer, &energie, &tonalite, &passage, &progression, &presets };
    for (auto* x : duChef)
        x->setVisible (deplie);
    liste.setVisible (chef);
    for (auto& b : etiquettes)
        b.setVisible (chef);
    if (! chef)
        banque.setVisible (false);
    rang.setVisible (false); // etape BA3 : remplace par Presets (le reglage reste pour l'hote)
    graine.setVisible (false);
    juce::Component* cadreTout[] = { &motif, &texture, &communes, &communesBasse, &basseJeu, &basseApproche, &arpegeOrdre,
                                     &arpegeVitesse, &arpegeOctaves, &arpegeGate, &arpegeRedemarrage, &melodieDensite,
                                     &melodieAmbitus, &melodiePhrase, &melodieOrnements, &melodieForme, &melodiePassage,
                                     &melodieSilences, &melodieLiees, &melodieGlide, &accords, &sons, &duree, &rythme, &gateAccords, &ornementType, &ornements, &batteriePatron, &batterieBasseKick,
                                     &batterieRemplissage, &batterieVitesse, &batterieSwing, &batterieFantomes, &batterieOuverture,
                                     &accordsAccents, &melodieAccents, &groove,
                                     &nappeMotif, &nappeVoix, &nappeOuverture, &nappePlace, // etape AN
                                     &contrechantJeu, &contrechantPlace, &contrechantContraire }; // etape AO ; etape BA2 : les Clip suivent les portees
    for (auto* x : cadreTout)
        x->setVisible (false); // places plus bas selon le cas
    boutonCC.setVisible (false);
    for (int r = 0; r < compost_plugin::rolesMessages; ++r) // etape AK
    {
        ccCourbe[static_cast<size_t> (r)].setVisible (false);
        ccNumero[static_cast<size_t> (r)].setVisible (false);
        ccDucking[static_cast<size_t> (r)].setVisible (false);
    }
    melodieBend.setVisible (false); // etape AM
    for (auto& g : glisses)
        g.setVisible (false);
    for (auto& z : zonesRoles)
        z = {};
    zoneTitreRole = {};
    zonePhrase = {};
    selecteur.setVisible (chef);

    // Etape BA1 (PALIER-5.md 8) : une seule ligne d'en-tete, le second bandeau disparait. Le titre reste au centre et le
    // logo a gauche (charte, docs/HABILLAGE.md : drawHeader) ; a gauche du titre, Chef | Pupitre (bulle des pupitres) et
    // le role joue ; a droite, Changements, Taille, Ecoute, puis la roue des Preferences. Chaque intitule centre au-dessus
    // de son controle (11 points), tous les controles a la meme hauteur.
    bande = {};
    zoneEtat = {};
    {
        constexpr int yLibelle = 3, hLibelle = 13, yControle = 18;
        const auto poserEnTete = [&] (juce::Component& x, juce::Rectangle<int> zone)
        {
            x.setBounds (zone.withY (yControle).withHeight (m::row));
            x.setVisible (true);
            for (auto& l : libelles)
                if (l.controle == &x)
                    l.zone = zone.withY (yLibelle).withHeight (hLibelle).expanded (24, 0);
        };
        const auto image = droz::ui::logo();
        const int largeurLogo = image.isValid() ? juce::roundToInt (12.0f * static_cast<float> (image.getWidth()) / static_cast<float> (image.getHeight())) : 0;
        int x = m::margin + largeurLogo + 20;
        if (processor.autonome)
        {
            // Etape BC : l'application autonome est un chef seul, sans pupitre ni bulle.
            mode.setVisible (false);
            zoneBulle = {};
            for (auto& l : libelles)
                if (l.controle == &mode)
                    l.zone = {};
        }
        else
        {
            mode.compact = true;
            const int lMode = mode.largeurCompacte();
            poserEnTete (mode, { x, 0, lMode, 0 });
            zoneBulle = { x + lMode - 2, yControle - 12, 18, 16 }; // au coin, sans couvrir "Pupitre"
            x += lMode + 18;
        }
        poserEnTete (joue, { x, 0, 136, 0 }); // etape BF : 150 (168 avant) pour faire place au menu Preset ; CE2 : 136, au titre
        zoneJoue = {};
        // Etape BF : le menu Preset entre "Joue" et le titre (centre). Etape CE2 : le titre est le bouton de la banque
        // principale, 200 de large au centre (le nom du preset pose ; il se resserre au-dela).
        constexpr int demiTitre = 100;
        poserEnTete (titre, { largeurBase / 2 - demiTitre, 0, 2 * demiTitre, 0 });
        {
            const int xPreset = x + 136 + 16;
            const int finPreset = largeurBase / 2 - demiTitre - 12;
            const int lPreset = juce::jlimit (80, juce::jmax (80, finPreset - xPreset), boutonPreset.largeurVoulue());
            poserEnTete (boutonPreset, { xPreset, 0, lPreset, 0 });
        }

        int d = largeurBase - m::margin;
        preferences.setBounds (d - 34, yControle, 34, m::row);
        preferences.setVisible (true);
        d -= 34 + m::gap;
        const int lEcoute = 16 + 6 + 56;
        poserEnTete (ecoute, { d - 56, 0, 56, 0 });
        for (auto& l : libelles)
            if (l.controle == &ecoute)
                l.zone = juce::Rectangle<int> (d - lEcoute, yLibelle, lEcoute, hLibelle);
        zoneCasque = { d - lEcoute, yControle, 16, m::row };
        d -= lEcoute + m::gap;
        const int lTaille = 76; // etape CB : un menu ("125 %" et sa fleche)
        poserEnTete (taille, { d - lTaille, 0, lTaille, 0 });
        d -= lTaille + m::gap;
        redemarrage.compact = true;
        const int lChang = redemarrage.largeurCompacte();
        poserEnTete (redemarrage, { d - lChang, 0, lChang, 0 });
        sortie.setVisible (false); // etape BA1 : dans le menu "Joue" ("Tous les roles")
    }
    placerPreferences();
    if (panneauPreset.isVisible()) // etape BF : il suit le bouton (sa largeur suit le nom)
        placerPanneauPreset();

    // Etape BA1 : le mode Assigner, un bandeau sous l'en-tete tant qu'il dure (la consigne et "Termine").
    if (modeAssigner)
    {
        zoneAssigner = area.removeFromTop (30).withX (0).withWidth (largeurBase);
        assignerFini.setBounds (zoneAssigner.withTrimmedRight (m::margin).removeFromRight (84).withSizeKeepingCentre (84, 22));
        assignerFini.setVisible (true);
        area.removeFromTop (m::gap / 2);
    }
    else
    {
        zoneAssigner = {};
        assignerFini.setVisible (false);
    }

    // Le bandeau des macros (etape XM, retour 3 de Fx du 04/12 ; etape BA1 : potards, noms et valeurs dessous, repliable),
    // chef et pupitre : sous l'en-tete, au-dessus du morceau.
    macros.setBounds (area.removeFromTop (macros.hauteurVoulue()));
    area.removeFromTop (m::gap);

    // Etape BA3 (PALIER-5.md 8, "Morceau et parties") : sous les macros, la ligne MORCEAU (repliable : un clic sur son
    // titre) puis la ligne PARTIES ; les titres dans une colonne a gauche, chaque intitule au-dessus de son controle.
    const int hL = 14 + m::row; // une rangee : libelle, menu ou bouton
    constexpr int lTitre = 88;
    zoneMorceau = zoneParties = zoneResume = zoneTextePresets = {};
    if (chef && ! deplie)
    {
        auto ligne = area.removeFromTop (m::row);
        zoneMorceau = ligne.removeFromLeft (lTitre);
        zoneResume = ligne.withTrimmedLeft (m::gap);
        zoneTitrePupitre = {};
    }
    else if (chef)
    {
        auto ligne = area.removeFromTop (hL);
        zoneMorceau = ligne.removeFromLeft (lTitre).withTrimmedTop (14);
        ligne.removeFromLeft (m::gap);
        // A droite : le ton de la partie et son passage (etape AI).
        {
            auto droite = ligne.removeFromRight (juce::jmin (300, ligne.getWidth() / 3));
            auto zP = droite.removeFromRight (110);
            droite.removeFromRight (m::gap);
            libelleDe (&tonalite) = droite.removeFromTop (14).expanded (16, 0);
            tonalite.setBounds (droite.removeFromTop (m::row));
            libelleDe (&passage) = zP.removeFromTop (14);
            passage.setBounds (zP.removeFromTop (m::row));
            ligne.removeFromRight (m::gap);
        }
        // Tonalite : la tonique et le mode cote a cote sous un seul intitule.
        {
            const int lGamme = juce::jlimit (150, 230, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), gamme.getText())) + 44);
            auto z = ligne.removeFromLeft (64 + 6 + lGamme);
            ligne.removeFromLeft (m::gap + 4);
            libelleDe (&tonique) = z.removeFromTop (14);
            libelleDe (&gamme) = {};
            auto r = z.removeFromTop (m::row);
            tonique.setBounds (r.removeFromLeft (64));
            r.removeFromLeft (6);
            gamme.setBounds (r);
        }
        // Progression : la grille en cours (ouvre la banque), les Presets en crans "n / N", le de.
        {
            // La place qui reste borne le bouton (son texte finit alors par "...") : Presets, son texte et le de restent.
            constexpr int fixe = 8 + 120 + 6 + 170 + 6 + m::row; // etape CE2 : 45 crans, "12 / 45 Bossa nova"
            const int lProg = juce::jmax (0, juce::jmin (ligne.getWidth() - fixe, juce::jlimit (120, 260, progression.largeurVoulue())));
            auto z = ligne.removeFromLeft (lProg + fixe);
            libelleDe (&progression) = z.withHeight (14).withWidth (lProg);
            z.removeFromTop (14);
            auto r = z.removeFromTop (m::row);
            progression.setBounds (r.removeFromLeft (lProg));
            r.removeFromLeft (8);
            auto zp = r.removeFromLeft (120);
            presets.setBounds (zp);
            libelleDe (&presets) = zp.withY (zp.getY() - 14).withHeight (14).expanded (20, 0).withWidth (120 + 60);
            r.removeFromLeft (6);
            zoneTextePresets = r.removeFromLeft (170);
            r.removeFromLeft (6);
            de.setBounds (r.removeFromLeft (m::row).reduced (1));
        }
        area.removeFromTop (m::gap - 4);

        auto parts = area.removeFromTop (hL);
        zoneParties = parts.removeFromLeft (lTitre).withTrimmedTop (14);
        parts.removeFromLeft (m::gap);
        const int lForme = juce::jlimit (120, 230, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), forme.getText())) + 44);
        colonne (parts, lForme, &forme);
        auto droite = parts.removeFromRight (90);
        parts.removeFromRight (m::gap);
        enchainer.setBounds (droite.withTrimmedTop (14).withHeight (m::row));
        // Etape AE : l'energie de la partie, en cases, entre les parties et Enchainer.
        energie.compact = true;
        auto zoneEnergie = parts.removeFromRight (juce::jmin (energie.largeurCompacte(), parts.getWidth() / 2));
        parts.removeFromRight (m::gap);
        libelleDe (&energie) = zoneEnergie.removeFromTop (14);
        energie.setBounds (zoneEnergie.removeFromTop (m::row));
        parties.setBounds (parts.withTrimmedTop (14).withHeight (m::row).withWidth (juce::jmin (parts.getWidth(), parties.largeurVoulue())));
        zoneTitrePupitre = {};
    }
    else
        zoneTitrePupitre = area.removeFromTop (m::row + 4);
    area.removeFromTop (m::gap);

    // Le bandeau du bas, reserve aux motifs (etape WB, retours 9 et 10 de Fx du 04/12). Une colonne par role, dans
    // l'ordre des portees : son nom et son clip a tirer, son curseur de motif, le menu qui dit le motif. Chef : les cinq
    // roles au meme niveau, et dessous les reglages du role affiche (etape AB2 : grille et "Plus"). Pupitre : la colonne
    // du role affiche seule, le meme bandeau de reglages dessous.
    constexpr int hNom = 16, hGlisse = 20, hMotif = hNom + 2 + hGlisse + 2 + m::row; // 64
    const auto colonneMotif = [&] (juce::Rectangle<int> col, int role)
    {
        auto nom = col.removeFromTop (hNom);
        // Etape BA2 (PALIER-5.md 8) : le bouton Clip n'est plus ici, il est au bout de la portee (Cycle::placerClip).
        zonesRoles[static_cast<size_t> (role)] = nom;
        col.removeFromTop (2);
        auto& g = glisses[static_cast<size_t> (role)];
        g.setBounds (col.removeFromTop (hGlisse));
        g.setVisible (true);
        col.removeFromTop (2);
        auto& menuRole = menuDuRole (role);
        menuRole.setBounds (col.removeFromTop (m::row));
        menuRole.setVisible (true);
    };

    // Etape AB2 (PALIER-5.md 3.2 et 3.4) : les reglages du role affiche sur la grille des cinq colonnes des roles, chacune
    // coupee en deux demi-colonnes. La premiere demi-colonne porte le nom du role et "Plus" ; les reglages en facade
    // suivent (quatre au plus) ; "Plus" ouvre une rangee dessous avec les reglages avances, sur les memes lignes
    // verticales. Rien ne disparait : tous les reglages restent, a un clic au plus.
    const int largeurColonne = (area.getWidth() - 2 * m::gap - (compost_plugin::nbRoles - 1) * m::gap) / compost_plugin::nbRoles;
    const int demi = (largeurColonne - m::gap) / 2;
    const auto xDemi = [&] (int x0, int k) { return x0 + (k / 2) * (largeurColonne + m::gap) + (k % 2) * (demi + m::gap); };
    struct Place { juce::Component* controle; int demis; }; // controle nul : la phrase de la conduite des voix
    std::vector<Place> facade, avances;
    switch (partie)
    {
        case compost_plugin::partieBasse:
            facade = { { &basseApproche, 2 }, { &communesBasse, 2 } };
            break;
        case compost_plugin::partieArpege:
            facade = { { &arpegeVitesse, 2 }, { &arpegeOctaves, 2 }, { &arpegeGate, 2 } };
            avances = { { &arpegeRedemarrage, 2 } };
            break;
        case compost_plugin::partieMelodie:
            // Etape AH : les accents de la melodie en facade (la place libre de la rangee).
            facade = { { &melodieAmbitus, 2 }, { &melodiePhrase, 2 }, { &melodieForme, 1 }, { &melodiePassage, 2 }, { &melodieAccents, 2 } };
            avances = { { &melodieOrnements, 2 }, { &melodieSilences, 2 }, { &melodieLiees, 2 }, { &melodieGlide, 2 } };
            break;
        case compost_plugin::partieBatterie:
            // Etape AG : le Swing en facade ; fantomes et charley ouvert derriere "Plus".
            facade = { { &batterieVitesse, 2 }, { &batterieRemplissage, 2 }, { &batterieSwing, 2 } };
            avances = { { &batterieBasseKick, 2 }, { &batterieFantomes, 2 }, { &batterieOuverture, 2 } };
            break;
        case compost_plugin::partieNappe: // etape AN
            facade = { { &nappeVoix, 2 }, { &nappeOuverture, 2 }, { &nappePlace, 2 } };
            break;
        case compost_plugin::partieContrechant: // etape AO
            facade = { { &contrechantPlace, 2 }, { &contrechantContraire, 2 } };
            break;
        default:
            // Accords : sur un chef le cycle (nombre d'accords, duree, sons), puis la conduite des voix et sa phrase ; le
            // gate et les notes communes de la piste derriere "Plus". Le cycle n'est reglable que sur le chef.
            if (chef)
                facade = { { &accords, 1 }, { &duree, 2 }, { &sons, 2 } };
            facade.push_back ({ &texture, 2 });
            facade.push_back ({ nullptr, 2 });
            avances = { { &gateAccords, 2 }, { &communes, 2 } };
            if (chef)
                avances.push_back ({ &rythme, 2 }); // etape AD : derriere "Plus", comme le cycle seulement sur le chef
            // Etape AF : les ornements d'accords, sur chef et pupitre (le pupitre les demande au chef) ; le menu sur une
            // demi-colonne, pour tenir dans la rangee du chef (9 demi-colonnes).
            avances.push_back ({ &ornementType, 1 });
            avances.push_back ({ &ornements, 2 });
            avances.push_back ({ &accordsAccents, 2 }); // etape AH : sur un chef, une rangee de plus (au-dela de 9 demi-colonnes)
            break;
    }
    // Etape AK : les messages de controle de chaque role ton, derriere "Plus" (regle 18 : la place la plus simple). Le bouton
    // "CC" a la fin des reglages avances ; ouvert, ses trois reglages prennent la place des autres (la rangee ne grandit pas
    // pour la Melodie, ni pour l'Arpege ferme).
    if (partie >= 0 && partie < compost_plugin::rolesMessages)
    {
        const auto k = static_cast<size_t> (partie);
        const bool ouverts = (messagesOuverts >> partie) & 1;
        boutonCC.setButtonText (ouverts ? utf8 ("Retour") : utf8 ("Régler"));
        if (ouverts)
        {
            avances = { { &ccCourbe[k], 2 }, { &ccNumero[k], 2 }, { &ccDucking[k], 2 } };
            if (partie == compost_plugin::partieMelodie)
                avances.push_back ({ &melodieBend, 2 }); // etape AM : 9 demi-colonnes avec le bouton
        }
        avances.push_back ({ &boutonCC, 1 });
    }
    const bool plusOuvert = ! avances.empty() && processor.plusOuvert (partie);
    // Les reglages avances prennent les demi-colonnes libres de la rangee quand ils y tiennent (Arpege, Batterie, Accords
    // d'un pupitre) ; sinon une rangee dessous (Melodie, Accords d'un chef), prise a la partition.
    const auto demisDe = [] (const std::vector<Place>& v) { int n = 0; for (const auto& x : v) n += x.demis; return n; };
    const bool memeRangee = demisDe (facade) + demisDe (avances) <= 9;
    if (plusOuvert && memeRangee)
        facade.insert (facade.end(), avances.begin(), avances.end());
    const auto rangeeDeReglages = [&] (int x0, int y, const std::vector<Place>& places)
    {
        int k = 1; // apres la demi-colonne du nom
        for (const auto& place : places)
        {
            const int x = xDemi (x0, k);
            const int largeur = xDemi (x0, k + place.demis - 1) + demi - x;
            k += place.demis;
            if (place.controle == nullptr)
            {
                zonePhrase = { x, y + 14, largeur, Crans::hauteur };
                continue;
            }
            libelleDe (place.controle) = { x, y, largeur, 14 };
            ajuster (place.controle, largeur);
            place.controle->setBounds (x, y + 14, largeur, hauteurDe (place.controle));
            place.controle->setVisible (true);
        }
    };
    // Etape AH : des reglages avances qui depassent une rangee (9 demi-colonnes) passent a la suivante.
    std::vector<std::vector<Place>> rangeesAvances;
    for (const auto& place : avances)
    {
        if (rangeesAvances.empty() || demisDe (rangeesAvances.back()) + place.demis > 9)
            rangeesAvances.emplace_back();
        rangeesAvances.back().push_back (place);
    }
    const int hReglages = hC + (plusOuvert && ! memeRangee ? static_cast<int> (rangeesAvances.size()) * (8 + hC) : 0);
    cadre = area.removeFromBottom (8 + hMotif + 8 + hReglages + 8);
    {
        auto interieur = cadre.reduced (m::gap, 8);
        const int x0 = interieur.getX();
        auto rangee = interieur.removeFromTop (hMotif);
        if (chef)
            for (const int role : Cycle::ordre)
            {
                colonneMotif (rangee.removeFromLeft (largeurColonne), role);
                rangee.removeFromLeft (m::gap);
            }
        else
            colonneMotif (rangee.removeFromLeft (largeurColonne), partie); // pupitre : le motif du role affiche
        interieur.removeFromTop (8);
        const int y = interieur.getY();
        zoneTitreRole = { x0, y, demi, 14 };
        plus.setVisible (! avances.empty());
        plus.setButtonText (plusOuvert ? utf8 ("Moins") : utf8 ("Plus"));
        // Pas d'etat allume : l'orange est reserve a ce qui joue (PALIER-5.md 3.5) ; le texte dit l'etat (Plus / Moins).
        plus.setBounds (x0, y + 14, juce::jmin (demi, 72), m::row);
        rangeeDeReglages (x0, y, facade);
        if (plusOuvert && ! memeRangee)
            for (size_t k = 0; k < rangeesAvances.size(); ++k)
                rangeeDeReglages (x0, y + static_cast<int> (k + 1) * (hC + 8), rangeesAvances[k]);
    }
    area.removeFromBottom (m::gap);

    // Le selecteur d'accords : un bandeau sous la partition, a hauteur fixe, toujours la sur un chef (rien ne saute
    // quand on choisit une case). Rien ne se recouvre.
    if (chef)
    {
        selecteur.setBounds (area.removeFromBottom (Selecteur::hauteur));
        area.removeFromBottom (m::gap);
    }
    else
        grilleOuverte = false;
    cycle.setBounds (area);
    // Etape BA4 : le bouton "Grille" au coin haut gauche de la partition (colonne des noms, rangee des chiffrages) ; ouvert,
    // le champ couvre la rangee des chiffrages, le message d'un refus a sa droite.
    boutonGrille.setVisible (chef);
    if (chef)
    {
        // En haut de la colonne des Clip (libre a la rangee des chiffrages) : le coin gauche porte deja le zoom, "Annuler la
        // note" et "Rendre les lignes" (Cycle). Etape CB : le panneau flottant s'ouvre dessous, cale a droite ; les
        // chiffrages restent lisibles et cliquables.
        boutonGrille.setBounds (area.getRight() - 68, area.getY() + 5, 64, 24);
        const int lP = juce::jmin (600, area.getWidth() - 2 * m::gap);
        panneauGrille.setBounds (boutonGrille.getRight() - lP, boutonGrille.getBottom() + 4, lP, 116);
        auto dedans = panneauGrille.getLocalBounds().reduced (14, 10);
        dedans.removeFromTop (22); // le titre
        grilleTexte.setBounds (dedans.removeFromTop (30));
        dedans.removeFromTop (6);
        aideGrille = dedans.removeFromTop (20);
        grilleRefus.setBounds (aideGrille);
    }
    grilleTexte.setVisible (chef && grilleOuverte);
    panneauGrille.setVisible (chef && grilleOuverte);
    if (panneauGrille.isVisible())
        panneauGrille.toFront (false);
    montrerRefusGrille();
    // Etape BA3 (PALIER-5.md 8, "Banque") : la banque flottante, a droite par-dessus la partition, sur toute sa hauteur :
    // le titre, les styles en pastilles (a la largeur de leur nom), puis la liste (recherche, fonctions, une ligne par
    // grille). La partition garde toute la largeur.
    if (chef)
    {
        banque.setBounds (area.withTrimmedLeft (juce::jmax (0, area.getWidth() - 380)));
        cadreListe = banque.getBounds();
        auto dedans = banque.getLocalBounds().reduced (14, 10);
        dedans.removeFromTop (20);
        int x = dedans.getX(), y = dedans.getY();
        constexpr int hPastille = 20, ecart = 4;
        for (auto& b : etiquettes)
        {
            const int l = b.largeurVoulue();
            if (x + l > dedans.getRight() && x > dedans.getX())
            {
                x = dedans.getX();
                y += hPastille + ecart;
            }
            b.setBounds (x, y, l, hPastille);
            x += l + ecart;
        }
        dedans.setTop (y + hPastille + 8);
        liste.setBounds (dedans);
    }
    else
        cadreListe = {};

    cycle.replacer(); // etape BA2 : les boutons Clip suivent les portees, meme si la partition n'a que bouge
    placerPanneauCase(); // etape BA3 : sous la case ouverte
}

// Etape BE (retouches faites dans Live) : un clip MIDI glisse sur la fenetre.
bool PluginEditor::isInterestedInFileDrag (const juce::StringArray& fichiers)
{
    const auto exporte = processor.dernierClipEcrit(); // le clip que la fenetre vient de donner passe aussi au-dessus d'elle
    for (const auto& f : fichiers)
        if (juce::File (f).hasFileExtension ("mid;midi") && juce::File (f) != exporte)
            return true;
    return false;
}

void PluginEditor::fileDragEnter (const juce::StringArray&, int, int)
{
    survolClip = true;
    repaint();
}

void PluginEditor::fileDragExit (const juce::StringArray&)
{
    survolClip = false;
    repaint();
}

void PluginEditor::filesDropped (const juce::StringArray& fichiers, int, int)
{
    survolClip = false;
    repaint();
    for (const auto& f : fichiers)
        if (juce::File (f).hasFileExtension ("mid;midi"))
        {
            deposerClip (juce::File (f));
            return;
        }
}

bool PluginEditor::deposerClip (const juce::File& f)
{
    // Un clip sans nom de role ni canaux de la table : les accords (le chef les porte ; SUPPOSE, FICHE.md).
    juce::String message;
    const bool ok = processor.retoucherClip (f, compost_plugin::partieAccords, message);
    dernierMessageRetouche = message;
    cycle.annoncer (message, ! ok);
    cycle.actualiser();
    return ok;
}

void PluginEditor::paintOverChildren (juce::Graphics& g)
{
    if (! survolClip)
        return;
    g.setColour (c::accent);
    g.drawRect (getLocalBounds(), 3);
}

