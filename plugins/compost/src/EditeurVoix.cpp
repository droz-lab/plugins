// Interface de Compost, etape DG (CHAINE-9.md ; disposition C choisie par Fx le 30/12/2026 sur la maquette) : la ligne de
// chaque voix (son preset, sa barre de motif, ses reglages principaux) et le bandeau fixe des autres reglages de la voix
// choisie. Plus de roue, de panneau flottant ni de « Plus » : tout est a l'ecran.
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>

namespace
{
constexpr int hauteurTitre = 14, ecartLigne = 8;
}

std::vector<PluginEditor::Reglage> PluginEditor::reglagesDeLigne (int role)
{
    // Deux a quatre par voix, 332 points au plus (ecarts compris) : ce qui se joue le plus.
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
        const int role = roleDuBandeau;
        auto z = bandeau.getLocalBounds().reduced (m::gap, 0);
        g.setColour (Cycle::couleurVoix (role));
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText (droz::ui::libelle (utf8 (nomDePortee (role))), z.removeFromLeft (112), juce::Justification::centredLeft, true);
        if (reglagesDuBandeau (role).empty())
        {
            g.setColour (c::dim);
            g.setFont (droz::ui::body (14.0f));
            g.drawText (utf8 ("Tous les réglages de cette voix sont sur sa ligne."), z, juce::Justification::centredLeft, true);
        }
    };
    bandeau.fixe = true;
    ici.addAndMakeVisible (bandeau);
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        const auto couleur = static_cast<juce::int64> (Cycle::couleurVoix (r).getARGB());
        auto& barre = glisses[static_cast<size_t> (r)];
        barre.getProperties().set ("motif", juce::String());
        ici.addChildComponent (barre);
        menuDuRole (r).getProperties().set ("fleche", true);
        menuDuRole (r).toFront (false); // au bout de sa barre
        for (const auto& x : reglagesDeLigne (r))
        {
            ici.addChildComponent (x.controle);
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle)) // la valeur est ecrite dans l'intitule
            {
                s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                s->getProperties().set ("voix", couleur);
            }
            if (auto* b = dynamic_cast<juce::ComboBox*> (x.controle))
                b->getProperties().set ("abrege", true);
        }
        for (const auto& x : reglagesDuBandeau (r))
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle))
                s->getProperties().set ("voix", couleur);
        auto& preset = presetsVoix[static_cast<size_t> (r)];
        preset.setTooltip (utf8 ("Preset de ") + utf8 (nomDuRole (r))
                           + utf8 (" : la voix prend le motif et les réglages d'un preset de la banque, et son son dans Humus, sans toucher "
                                   "aux autres voix ni à la grille."));
        preset.onClick = [this, r]
        {
            auto menu = menuPresetVoix (r);
            menu.setLookAndFeel (&getLookAndFeel());
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetsVoix[static_cast<size_t> (r)]),
                                [garde = juce::Component::SafePointer<PluginEditor> (this), r] (int id)
                                {
                                    if (garde != nullptr && id > 0)
                                        garde->choisirPresetVoix (r, id - 1);
                                });
        };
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
    cycle.placerVoix = [this] (int role, juce::Rectangle<int> ligne) { placerVoix (role, ligne); };
    cycle.dessus = [this] (juce::Graphics& g) { dessinerIntitules (g); };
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
    const auto reglages = reglagesDeLigne (role);
    for (const auto& x : reglages)
        x.controle->setVisible (montre);
    if (! montre)
        return;
    const auto origine = cycle.getPosition();
    const int cy = ligne.getCentreY(), x0 = ligne.getX() + 8 + origine.x;
    const int fin = x0 + Cycle::largeurTitre;
    preset.setBounds (x0 + 98, cy - 23 + origine.y, 80, 22);
    cad.setBounds (fin - 41, cy - 21 + origine.y, 18, 18);
    barre.setBounds (x0, cy + 3 + origine.y, Cycle::largeurTitre - 26, 21);
    menu.setBounds (fin - 24, cy + 3 + origine.y, 24, 21);
    int x = fin + 14;
    for (const auto& r : reglages)
    {
        if (auto* cr = dynamic_cast<Crans*> (r.controle))
        {
            cr->compact = cr->largeurCompacte() <= r.largeur && ! cr->options.contains ({});
            cr->enListe = ! cr->compact;
            cr->resized();
        }
        r.controle->setBounds (x, cy - 3 + origine.y, r.largeur, m::row);
        x += r.largeur + ecartLigne;
    }
}

void PluginEditor::dessinerIntitules (juce::Graphics& g)
{
    // Un curseur dit sa valeur dans son intitule (« Gate 80 % ») : la barre garde toute la place.
    g.setFont (droz::ui::body (12.0f));
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        for (const auto& x : reglagesDeLigne (r))
        {
            if (! x.controle->isVisible())
                continue;
            auto zone = (x.controle->getBounds() - cycle.getPosition()).translated (0, -hauteurTitre - 2).withHeight (hauteurTitre).expanded (dynamic_cast<juce::Slider*> (x.controle) != nullptr ? 0 : 3, 0);
            const auto texte = x.controle == &texture ? utf8 ("Conduite") : x.controle == &fxCourbe ? utf8 ("Courbe CC") : texteDe (x.controle);
            if (auto* s = dynamic_cast<juce::Slider*> (x.controle))
            {
                const auto v = s->getTextFromValue (s->getValue());
                const int l = juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (12.0f), v)) + 4;
                g.setColour (c::text);
                g.drawText (v, zone.removeFromRight (l), juce::Justification::centredRight, false);
                g.setColour (c::dim);
                g.drawFittedText (texte, zone, juce::Justification::centredLeft, 1, 0.75f);
                continue;
            }
            g.setColour (c::dim);
            g.drawFittedText (texte, zone, juce::Justification::centred, 1, 0.75f);
        }
}

void PluginEditor::placerBandeau (juce::Rectangle<int> zone)
{
    bandeau.setBounds (zone);
    for (auto* x : bandeau.getChildren())
        x->setVisible (false);
    bandeau.libelles.clear();
    auto place = bandeau.getLocalBounds().reduced (m::gap, 0).withTrimmedLeft (112 + m::gap);
    int x = place.getX();
    roleDuBandeau = juce::jlimit (0, compost_plugin::nbRoles - 1, processor.roleAfficheVu());
    for (const auto& r : reglagesDuBandeau (roleDuBandeau))
    {
        int l = r.largeur;
        if (auto* cr = dynamic_cast<Crans*> (r.controle))
        {
            cr->compact = true;
            l = cr->largeurCompacte();
        }
        const auto texte = texteDe (r.controle);
        l = juce::jmax (l, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (13.0f), texte)) + 4);
        r.controle->setBounds (x, 8 + hauteurTitre + 2, l, m::row);
        r.controle->setVisible (true);
        bandeau.libelles.push_back ({ texte, r.controle });
        x += l + 18;
    }
    jassert (x - 18 <= place.getRight());
    bandeau.repaint();
}

juce::PopupMenu PluginEditor::menuPresetVoix (int role) const { return menuBanque (processor.principalDeVoix (role), 1); }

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
