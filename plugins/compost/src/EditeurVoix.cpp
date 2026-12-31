// Interface de Compost, etapes DG et EA (disposition symetrique validee par Fx le 31/12/2026 sur la maquette) : a droite de
// chaque portee, le preset et la barre de motif de la voix ; sous la partition, tous les reglages de la voix choisie, sur deux
// lignes centrees. Ceux des autres voix sont a un clic (leur nom, ou leur spore a gauche).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <numeric>

namespace
{
constexpr int hauteurTitre = 14, ecart = 18, largeurNom = 14; // largeurNom : l'espace apres le nom de la voix
}

std::vector<PluginEditor::Reglage> PluginEditor::reglagesDeLigne (int role)
{
    // La premiere ligne, deux a quatre par voix : ce qui se joue le plus.
    switch (role)
    {
        case compost_plugin::partieFx: return { { &fxMontee, 79 }, { &fxCourbe, 79 }, { &fxEcho, 79 }, { &fxCoupure, 79 } };
        case compost_plugin::partieMelodie: return { { &melodieAmbitus, 88 }, { &melodiePhrase, 48 }, { &melodieForme, 82 }, { &melodieOrnements, 98 } };
        case compost_plugin::partieContrechant: return { { &contrechantPlace, 140 }, { &contrechantContraire, 184 } };
        case compost_plugin::partieArpege: return { { &arpegeVitesse, 74 }, { &arpegeOctaves, 84 }, { &arpegeGate, 64 }, { &arpegeRedemarrage, 94 } };
        case compost_plugin::partieNappe: return { { &nappeVoix, 66 }, { &nappeOuverture, 104 }, { &nappePlace, 154 } };
        case compost_plugin::partieBasse:
            return { { &basseApproche, 92 }, { &ccCourbe[compost_plugin::partieBasse], 82 }, { &ccNumero[compost_plugin::partieBasse], 66 },
                     { &ccDucking[compost_plugin::partieBasse], 76 } };
        case compost_plugin::partieBatterie: return { { &batterieVitesse, 64 }, { &batterieBasseKick, 84 }, { &batterieRemplissage, 92 }, { &batterieSwing, 76 } };
        default: return { { &texture, 88 }, { &gateAccords, 64 }, { &ornementType, 90 }, { &ornements, 74 } };
    }
}

std::vector<PluginEditor::Reglage> PluginEditor::reglagesDuBandeau (int role)
{
    std::vector<Reglage> r;
    switch (role)
    {
        case compost_plugin::partieFx: r = { { &fxDescente }, { &fxBalayage } }; break;
        case compost_plugin::partieMelodie:
            r = { { &melodiePassage, 130 }, { &melodieSilences, 130 }, { &melodieLiees }, { &melodieGlide }, { &melodieBend, 110 }, { &melodieAccents } };
            break;
        case compost_plugin::partieContrechant:
        case compost_plugin::partieNappe:
        case compost_plugin::partieArpege: break;
        case compost_plugin::partieBasse: return { { &communesBasse } }; // ses messages sont sur sa ligne
        case compost_plugin::partieBatterie: r = { { &batterieFantomes, 150 }, { &batterieOuverture, 150 } }; break;
        default:
            if (valeur (processor, "mode") == 0) // le cycle ne se regle que sur le chef
                r = { { &accords, 64 }, { &duree }, { &sons }, { &rythme } };
            r.push_back ({ &communes });
            r.push_back ({ &accordsAccents });
            break;
    }
    if (role >= 0 && role < compost_plugin::rolesMessages) // etape AK : les messages de controle des roles ton
    {
        const auto k = static_cast<size_t> (role);
        r.push_back ({ &ccCourbe[k], 110 });
        r.push_back ({ &ccNumero[k], 76 });
        r.push_back ({ &ccDucking[k], 130 });
    }
    return r;
}

void PluginEditor::construireVoix()
{
    auto& ici = contenu;
    bandeau.dessus = [this] (juce::Graphics& g)
    {
        g.setColour (Cycle::couleurVoix (roleDuBandeau));
        g.setFont (droz::ui::body (18.0f));
        g.drawText (utf8 (nomDePortee (roleDuBandeau)), zoneNomDuBandeau, juce::Justification::centredLeft, false);
        // Un curseur sans texte dit sa valeur dans son intitule (« Gate 80 % »).
        const auto police = droz::ui::body (13.0f);
        g.setFont (police);
        for (const auto& x : reglagesDeLigne (roleDuBandeau))
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle); s != nullptr && s->isVisible())
            {
                const auto nom = texteDe (s) + " ", v = s->getTextFromValue (s->getValue());
                const int ln = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, nom)), lv = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, v)) + 2;
                auto z = juce::Rectangle<int> (s->getBounds().getCentreX() - (ln + lv) / 2, s->getY() - hauteurTitre - 1, ln + lv, hauteurTitre);
                g.setColour (c::dim);
                g.drawText (nom, z.removeFromLeft (ln), juce::Justification::centredLeft, false);
                g.setColour (c::text);
                g.drawText (v, z, juce::Justification::centredLeft, false);
            }
    };
    bandeau.fixe = true;
    ici.addAndMakeVisible (bandeau);
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        const auto couleur = static_cast<juce::int64> (Cycle::couleurVoix (r).getARGB());
        auto& barre = glisses[static_cast<size_t> (r)];
        barre.getProperties().set ("motif", juce::String());
        barre.setScrollWheelEnabled (false); // toujours a l'ecran, au bord d'une partition qui defile a la molette
        ici.addChildComponent (barre);
        menuDuRole (r).getProperties().set ("fleche", true);
        menuDuRole (r).toFront (false); // au bout de sa barre
        for (const auto& x : reglagesDeLigne (r))
        {
            bandeau.addChildComponent (x.controle);
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle)) // la valeur est ecrite dans l'intitule
            {
                s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                s->getProperties().set ("voix", couleur);
                s->setScrollWheelEnabled (false);
            }
        }
        for (const auto& x : reglagesDuBandeau (r))
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle))
                s->getProperties().set ("voix", couleur);
        auto& preset = presetsVoix[static_cast<size_t> (r)];
        preset.onClick = [this, r] { ouvrirBanquePresets (! (banquePresets.isVisible() && cibleBanque == r), r); }; // etape EB
        ici.addChildComponent (preset);
    }
    // Les reglages du bandeau y habitent (la liste entiere : un pupitre n'en montre qu'une partie).
    juce::Component* rares[] = { &fxDescente, &fxBalayage, &melodiePassage, &melodieSilences, &melodieLiees, &melodieGlide, &melodieBend, &melodieAccents,
                                 &communesBasse, &batterieFantomes, &batterieOuverture, &accords, &duree, &sons, &rythme, &communes, &accordsAccents };
    for (auto* x : rares)
        bandeau.addChildComponent (x);
    for (int r = 0; r < compost_plugin::rolesMessages; ++r)
        if (r != compost_plugin::partieBasse)
            for (juce::Component* x : { static_cast<juce::Component*> (&ccCourbe[static_cast<size_t> (r)]), static_cast<juce::Component*> (&ccNumero[static_cast<size_t> (r)]),
                                        static_cast<juce::Component*> (&ccDucking[static_cast<size_t> (r)]) })
                bandeau.addChildComponent (x);
    ici.addChildComponent (tableReglages);
    ici.addChildComponent (apercu);
    tableReglages.setInterceptsMouseClicks (false, true); // entre deux reglages, le clic va a la partition (choisir la voix)
    tableReglages.dessin = [this] (juce::Graphics& g)
    {
        for (const auto& [role, zone] : cellulesVides)
        {
            g.setColour (Cycle::couleurVoix (role).withAlpha (0.28f));
            g.fillEllipse (zone.toFloat().withSizeKeepingCentre (7.0f, 4.0f));
        }
        g.setFont (droz::ui::body (12.0f));
        g.setColour (c::dim);
        for (auto* x : tableReglages.getChildren())
            if (x->isVisible())
                g.drawFittedText (texteCourt (x), x->getBounds().withY (x->getY() - 15).withHeight (14).expanded (3, 0), juce::Justification::centred, 1, 0.75f);
    };
    vueReglages.options = { utf8 ("Portées"), utf8 ("Réglages") };
    vueReglages.compact = vueReglages.relief = true;
    vueReglages.curseur.setRange (0.0, 1.0, 1.0);
    vueReglages.curseur.setDoubleClickReturnValue (true, 0.0);
    vueReglages.setTooltip (utf8 ("Portées : ce que joue chaque voix. Réglages : tous les réglages des huit voix, chacun sur la ligne de sa voix."));
    vueReglages.surChoix = [this] { montrerReglages (vueReglages.choisie() == 1); };
    ici.addAndMakeVisible (vueReglages);
    ici.addChildComponent (cycle.boutonAnnuler());
    ici.addChildComponent (cycle.boutonRetouche());
    cycle.placerVoix = [this] (int role, juce::Rectangle<int> ligne) { placerVoix (role, ligne); };
}

juce::String PluginEditor::texteCourt (const juce::Component* x) const
{
    // Dans la vue Reglages, au-dessus d'une colonne : les intitules longs raccourcis (l'info-bulle garde tout).
    const auto t = texteDe (x);
    for (const auto& [long_, court] : { std::pair { "Notes de passage", "Passage" }, std::pair { "Rythme harmonique", "Rythme" }, std::pair { "Notes communes", "Communes" },
                                        std::pair { "Notes répétées", "Répétées" }, std::pair { "Conduite des voix", "Conduite" }, std::pair { "Charley ouvert", "Charley" } })
        if (t == utf8 (long_))
            return utf8 (court);
    return t;
}

juce::String PluginEditor::texteDe (const juce::Component* controle) const
{
    for (const auto& l : libelles)
        if (l.controle == controle)
            return l.texte;
    return {};
}

void PluginEditor::placerVoix (int role, juce::Rectangle<int> ligne)
{
    const bool montre = ! ligne.isEmpty();
    const bool chef = valeur (processor, "mode") == 0;
    auto& barre = glisses[static_cast<size_t> (role)];
    auto& menu = menuDuRole (role);
    auto& preset = presetsVoix[static_cast<size_t> (role)];
    auto& cad = cadenasDuRole (role);
    barre.setVisible (montre);
    menu.setVisible (montre);
    preset.setVisible (montre && chef); // la banque se pose sur le chef, le cadenas la retient
    cad.setVisible (montre && chef);
    if (! montre)
        return;
    // Etape EA : le bloc de droite, son preset puis sa barre de motif (la fleche au bout) ; le cadenas a gauche, apres M et S.
    const auto origine = cycle.getPosition();
    const int cy = ligne.getCentreY() + origine.y, x = cycle.xDroite() + origine.x;
    preset.setBounds (x, cy - 22, Cycle::largeurBloc, 21);
    barre.setBounds (x, cy + 3, Cycle::largeurBloc - 24, 21);
    menu.setBounds (x + Cycle::largeurBloc - 24, cy + 3, 24, 21);
    cad.setBounds (origine.x + Cycle::margeBloc + 49, cy + 4, 18, 18);
}

bool PluginEditor::cotesDuBandeau()
{
    // Dans la vue Reglages, celles des huit voix.
    juce::StringArray cotes;
    const auto relever = [&cotes] (const auto& reglages)
    {
        for (const auto& x : reglages)
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle))
                cotes.add (s->getTextFromValue (s->getValue()));
    };
    if (cycle.sansPortees)
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
        {
            relever (reglagesDeLigne (r));
            relever (reglagesDuBandeau (r));
        }
    else
        relever (reglagesDeLigne (roleDuBandeau));
    if (cotes == cotesVues)
        return false;
    cotesVues = cotes;
    return true;
}

std::vector<int> PluginEditor::rangsDeLaTable()
{
    std::vector<int> v;
    const auto g = cycle.geometrie (processor.tableVue());
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        const auto* rangee = g.rangeeDe (r);
        v.push_back (rangee != nullptr ? juce::roundToInt (rangee->zone.getCentreY()) : -1);
    }
    return v;
}

void PluginEditor::placerTable()
{
    rangsVus = rangsDeLaTable();
    // Etape EB (Fx, 31/12/2026, 15 h 34 : « faire quelque chose pour la symetrie et la coherence visuelle des reglages par voix ») :
    // treize colonnes, les memes pour toutes les voix, en miroir autour du centre. Les trois de droite sont aux messages de
    // controle ; une voix qui n'en a pas se range au milieu. Une case sans reglage porte une petite graine a sa couleur.
    constexpr int gauche = 122, bas = 22, espace = 6;
    constexpr std::array<int, nbColonnesTable> parts { 62, 104, 80, 56, 66, 76, 88, 76, 66, 56, 80, 104, 62 };
    const auto zone = juce::Rectangle<int> (cycle.getX() + gauche, cycle.getY() + static_cast<int> (Cycle::hauteurChiffrages), cycle.xDroite() - 8 - gauche,
                                            cycle.getHeight() - static_cast<int> (Cycle::hauteurChiffrages));
    tableReglages.setBounds (zone);
    const float e = static_cast<float> (zone.getWidth() - (nbColonnesTable - 1) * espace) / static_cast<float> (std::accumulate (parts.begin(), parts.end(), 0));
    cellulesVides.clear();
    const auto g = cycle.geometrie (processor.tableVue());
    for (int role = 0; role < compost_plugin::nbRoles; ++role)
    {
        const auto* rangee = g.rangeeDe (role);
        const int y = rangee != nullptr ? juce::roundToInt (rangee->zone.getCentreY() - Cycle::hauteurChiffrages) - 4 : 0;
        const auto ligne = colonnesDeVoix (role);
        float x = 0.0f;
        for (size_t k = 0; k < ligne.size(); ++k)
        {
            const float l = static_cast<float> (parts[k]) * e;
            const auto cellule = juce::Rectangle<float> (x, static_cast<float> (y), l, static_cast<float> (bas)).toNearestInt();
            x += l + static_cast<float> (espace);
            auto* controle = ligne[k];
            if (controle == nullptr)
            {
                if (rangee != nullptr)
                    cellulesVides.push_back ({ role, cellule });
                continue;
            }
            controle->setVisible (rangee != nullptr);
            controle->setBounds (cellule);
            if (auto* cr = dynamic_cast<Crans*> (controle))
            {
                cr->enListe = true;
                cr->compact = false;
                cr->resized();
            }
            else if (auto* s2 = dynamic_cast<juce::Slider*> (controle))
            {
                s2->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                s2->getProperties().set ("case", true); // une case comme les autres, remplie jusqu'a sa valeur
            }
        }
    }
    tableReglages.repaint();
}

std::array<juce::Component*, PluginEditor::nbColonnesTable> PluginEditor::colonnesDeVoix (int role)
{
    // De gauche a droite ; nullptr : rien dans cette colonne. Les plus larges listes vont aux colonnes les plus larges.
    std::array<juce::Component*, nbColonnesTable> v {};
    const auto poser = [&v] (size_t debut, std::initializer_list<juce::Component*> x) { std::copy (x.begin(), x.end(), v.begin() + static_cast<std::ptrdiff_t> (debut)); };
    switch (role)
    {
        case compost_plugin::partieFx: poser (3, { &fxMontee, &fxCourbe, &fxEcho, nullptr, &fxCoupure, &fxDescente, &fxBalayage }); break;
        case compost_plugin::partieMelodie:
            poser (0, { &melodiePhrase, &melodieAmbitus, &melodieForme, &melodieOrnements, &melodiePassage, &melodieAccents, &melodieBend, &melodieLiees, &melodieGlide, &melodieSilences });
            break;
        case compost_plugin::partieContrechant: poser (5, { &contrechantPlace, nullptr, &contrechantContraire }); break;
        case compost_plugin::partieArpege: poser (0, { &arpegeOctaves, &arpegeVitesse, &arpegeRedemarrage, nullptr, nullptr, nullptr, &arpegeGate }); break;
        case compost_plugin::partieNappe: poser (5, { &nappeVoix, &nappeOuverture, &nappePlace }); break;
        case compost_plugin::partieBasse: poser (1, { &basseApproche, &communesBasse }); break;
        case compost_plugin::partieBatterie:
            poser (3, { &batterieVitesse, &batterieSwing, &batterieBasseKick, nullptr, &batterieRemplissage, &batterieFantomes, &batterieOuverture });
            break;
        default:
            poser (0, { &ornements, &ornementType, &texture, &gateAccords, &accordsAccents, &communes, &sons, &rythme, &duree, &accords });
            break;
    }
    if (role == compost_plugin::partieBasse || (role >= 0 && role < compost_plugin::rolesMessages))
    {
        const auto k = static_cast<size_t> (role);
        poser (10, { &ccCourbe[k], &ccNumero[k], &ccDucking[k] });
    }
    return v;
}

void PluginEditor::montrerReglages (bool oui)
{
    cycle.sansPortees = oui;
    vueReglages.curseur.setValue (oui ? 1.0 : 0.0, juce::dontSendNotification);
    vueReglages.repaint();
    if (oui)
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
        {
            const auto prendre = [this] (juce::Component* x)
            {
                if (auto* s = dynamic_cast<juce::Slider*> (x); s != nullptr && x->getParentComponent() != &tableReglages)
                    zonesDeTexte[s] = { s->getTextBoxPosition(), s->getTextBoxWidth() };
                tableReglages.addChildComponent (x);
            };
            for (const auto& x : reglagesDeLigne (r))
                prendre (x.controle);
            for (const auto& x : reglagesDuBandeau (r))
                prendre (x.controle);
        }
    else
    {
        // Tout ce qui y est revient, quel que soit le mode (relecture : la liste des reglages d'un pupitre est plus courte).
        const auto enfants = tableReglages.getChildren();
        for (auto* x : enfants)
        {
            bandeau.addChildComponent (x);
            if (auto* s = dynamic_cast<juce::Slider*> (x))
                if (const auto it = zonesDeTexte.find (s); it != zonesDeTexte.end())
                {
                    s->getProperties().remove ("case");
                    s->setTextBoxStyle (it->second.first, false, it->second.second, m::row);
                }
        }
    }
    tableReglages.setVisible (oui);
    apercu.setVisible (oui);
    bandeau.setVisible (! oui);
    cycle.replacer();
    placer();
    contenu.repaint();
}

void PluginEditor::placerBandeau (juce::Rectangle<int> zone)
{
    // Etape EA : tous les reglages de la voix choisie, sur deux lignes centrees sous la partition. En haut son nom et ce qui
    // se joue le plus ; une ligne trop longue donne ses derniers reglages a l'autre.
    bandeau.setBounds (zone);
    for (auto* x : bandeau.getChildren())
        x->setVisible (false);
    bandeau.libelles.clear();
    roleDuBandeau = juce::jlimit (0, compost_plugin::nbRoles - 1, processor.roleAfficheVu());
    struct Pose { juce::Component* controle; int largeur; };
    std::array<std::vector<Pose>, 2> lignes;
    const auto mesurer = [this] (const Reglage& r)
    {
        int l = r.largeur;
        if (auto* cr = dynamic_cast<Crans*> (r.controle))
        {
            cr->enListe = cr->options.contains ({});
            cr->compact = ! cr->enListe;
            cr->resized();
            l = cr->compact ? cr->largeurCompacte() : juce::jmax (l, 64);
        }
        // Une liste prend la largeur de son plus long choix (bornee) : rien n'est ecrase.
        if (auto* b = dynamic_cast<juce::ComboBox*> (r.controle))
        {
            float plusLong = 0.0f;
            for (int i = 0; i < b->getNumItems(); ++i)
                plusLong = juce::jmax (plusLong, juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), b->getItemText (i)));
            l = juce::jlimit (juce::jmin (l, 150), 150, juce::roundToInt (plusLong) + 40);
        }
        const float titre = juce::GlyphArrangement::getStringWidth (droz::ui::body (13.0f), texteDe (r.controle));
        const bool cote = dynamic_cast<juce::Slider*> (r.controle) != nullptr && dynamic_cast<juce::Slider*> (r.controle)->getTextBoxPosition() == juce::Slider::NoTextBox;
        return Pose { r.controle, juce::jmax (l, juce::roundToInt (titre) + (cote ? 44 : 4)) };
    };
    for (const auto& r : reglagesDeLigne (roleDuBandeau))
        lignes[0].push_back (mesurer (r));
    for (const auto& r : reglagesDuBandeau (roleDuBandeau))
        lignes[1].push_back (mesurer (r));
    const auto policeNom = droz::ui::body (18.0f);
    const int lNom = juce::roundToInt (juce::GlyphArrangement::getStringWidth (policeNom, utf8 (nomDePortee (roleDuBandeau)))) + 2;
    const auto longueur = [&] (size_t k)
    {
        int l = k == 0 ? lNom + largeurNom : -ecart;
        for (const auto& p : lignes[k])
            l += p.largeur + ecart;
        return k == 0 ? l - ecart : l;
    };
    const int place = bandeau.getWidth();
    while (longueur (1) > place && lignes[1].size() > 1)
    {
        lignes[0].push_back (lignes[1].back());
        lignes[1].pop_back();
    }
    jassert (longueur (0) <= place && longueur (1) <= place);
    for (size_t k = 0; k < 2; ++k)
    {
        int x = (place - longueur (k)) / 2;
        const int y = static_cast<int> (k) * 41 + hauteurTitre + 1;
        if (k == 0)
        {
            zoneNomDuBandeau = { x, y, lNom, m::row };
            x += lNom + largeurNom;
        }
        for (const auto& p : lignes[k])
        {
            p.controle->setBounds (x, y, p.largeur, m::row);
            p.controle->setVisible (true);
            if (auto* s = dynamic_cast<juce::Slider*> (p.controle); s == nullptr || s->getTextBoxPosition() != juce::Slider::NoTextBox)
                bandeau.libelles.push_back ({ texteDe (p.controle), p.controle });
            x += p.largeur + ecart;
        }
    }
    cotesDuBandeau();
    bandeau.repaint();
}

void PluginEditor::choisirPresetVoix (int role, int indice)
{
    juce::String erreur;
    if (! processor.poserPrincipalVoix (role, indice, erreur) && erreur.isNotEmpty())
        selecteur.dire (erreur);
    releverSousPresets();
}

void PluginEditor::choisirVoix (int role)
{
    processor.afficherRole (juce::jlimit (0, compost_plugin::nbRoles - 1, role));
    adapter();
}

std::vector<juce::Component*> PluginEditor::controlesDeLigne (int role)
{
    std::vector<juce::Component*> v;
    for (const auto& x : reglagesDeLigne (role))
        v.push_back (x.controle);
    return v;
}

std::vector<juce::Component*> PluginEditor::controlesDuBandeau (int role)
{
    std::vector<juce::Component*> v;
    for (const auto& x : reglagesDuBandeau (role))
        v.push_back (x.controle);
    return v;
}
