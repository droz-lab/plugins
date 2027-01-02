#include "PageKit.h"

#include <set>

namespace ddm::ui
{
void menuPiste (Contexte& c, int piste, juce::Component* cible, juce::Rectangle<int> ou)
{
    const auto p = c.m.r.pistes[(size_t) piste];
    if (p.active == 0)
        return;
    juce::PopupMenu menu, groupes, sons, notes, sorties, coupe;
    for (int g = 0; g < droz::kit::maxGroupes; ++g)
        groupes.addItem (100 + g, c.m.r.groupes[(size_t) g].actif != 0 ? c.m.nomGroupe (g) : fr ("Nouveau groupe ") + juce::String (g + 1), true, p.groupe == g);
    for (int s = 0; s < droz::kit::nbSons; ++s)
        sons.addItem (200 + s, fr (droz::kit::info ((droz::kit::Son) s).nom) + "  (" + juce::String ((int) droz::kit::info ((droz::kit::Son) s).note) + ")", true, (int) p.son == s);
    for (int o = 0; o < 128; o += 12)
    {
        juce::PopupMenu octave;
        for (int n = o; n < std::min (128, o + 12); ++n)
            octave.addItem (300 + n, juce::String (n) + "  " + juce::MidiMessage::getMidiNoteName (n, true, true, 3), true, p.note == n);
        notes.addSubMenu (juce::String (o) + fr (" à ") + juce::String (std::min (127, o + 11)), octave, true, nullptr, p.note / 12 == o / 12);
    }
    sorties.addItem (500, "Principale", true, p.sortie == 0);
    for (int s = 1; s <= nbSortiesSeparees; ++s)
        sorties.addItem (500 + s, "Sortie " + juce::String (s), true, p.sortie == s);
    coupe.addItem (600, fr ("Personne"), true, p.coupePistes == 0);
    for (int i : c.ordre())
        if (i != piste)
            coupe.addItem (601 + i, c.m.nom (i), true, (p.coupePistes >> i & 1) != 0);
    menu.addItem (1, fr ("Ouvrir la page Son"));
    menu.addItem (2, fr ("Choisir un son…"));
    menu.addItem (4, fr ("Sons proches…"));
    menu.addItem (5, "Varier ce son", ! c.m.extra[(size_t) piste].cadenas);
    const auto cle = c.cleDuSon (piste);
    menu.addItem (7, "Favori", cle.isNotEmpty(), c.p.dossiers->favori (cle));
    menu.addItem (6, fr ("Cadenas (le dé n'y touche pas)"), true, c.m.extra[(size_t) piste].cadenas);
    menu.addSeparator();
    menu.addSubMenu ("Groupe", groupes);
    menu.addSubMenu (fr ("Rôle du son"), sons);
    menu.addSubMenu ("Note MIDI (" + juce::String ((int) p.note) + ")", notes);
    menu.addSubMenu ("Sortie", sorties);
    menu.addSubMenu (fr ("Coupée par"), coupe);
    menu.addSeparator();
    menu.addItem (3, "Retirer la piste", c.m.nbActives() > 1);
    menu.setLookAndFeel (&cible->getLookAndFeel());
    auto options = juce::PopupMenu::Options().withTargetComponent (cible);
    if (! ou.isEmpty())
        options = options.withTargetScreenArea (ou);
    menu.showMenuAsync (options, [&c, piste, garde = juce::Component::SafePointer<juce::Component> (cible)] (int r) {
        if (r == 0 || garde == nullptr)
            return;
        auto change = [&c, piste] (const std::function<void (Piste&, Modele&)>& f) { c.p.modifier ([&] (Modele& m) { f (m.r.pistes[(size_t) piste], m); }); };
        if (r == 1) c.allerSon (piste);
        else if (r == 2) c.choisirSonPour (piste);
        else if (r == 3) c.p.retirerPiste (piste);
        else if (r == 4) c.sonsProches (piste);
        else if (r == 5) c.varier (piste);
        else if (r == 7) c.aimer (c.cleDuSon (piste));
        else if (r == 6) c.p.cadenas (piste, ! c.p.modele().extra[(size_t) piste].cadenas);
        else if (r >= 600) change ([r] (Piste& q, Modele&) { q.coupePistes = r == 600 ? (uint16_t) 0 : (uint16_t) (q.coupePistes ^ (1u << (r - 601))); });
        else if (r >= 500) change ([r] (Piste& q, Modele&) { q.sortie = (uint8_t) (r - 500); });
        else if (r >= 300) change ([r] (Piste& q, Modele&) { q.note = (uint8_t) (r - 300); });
        else if (r >= 200) change ([r] (Piste& q, Modele&) { q.son = (droz::kit::Son) (r - 200); q.note = droz::kit::info (q.son).note; });
        else if (r >= 100)
            change ([r] (Piste& q, Modele& m) {
                q.groupe = (uint8_t) (r - 100);
                auto& g = m.r.groupes[q.groupe];
                if (g.actif == 0)
                {
                    g.actif = 1;
                    g.couleur = q.groupe;
                    droz::kit::copierNom (g.nom, droz::kit::nomGroupe (q.groupe));
                }
            });
    });
}

//==============================================================================
Tuile::Tuile (Contexte& contexte, int numero) : piste (numero), c (contexte)
{
    auto& etat = c.p.apvts;
    addAndMakeVisible (muet);
    addAndMakeVisible (solo);
    addAndMakeVisible (son);
    addAndMakeVisible (cadenas);
    cadenas.onClick = [this] { c.p.cadenas (piste, cadenas.getToggleState()); };
    addAndMakeVisible (de);
    de.setTooltip (fr ("Varier : tire une autre version de ce son. L'écart se règle en haut."));
    de.onClick = [this] { c.choisir (piste); c.varier (piste); };
    son.setTooltip (fr ("Flèches : son suivant ou précédent. Clic sur le nom : choisir dans la bibliothèque."));
    son.onPas = [this] (int s) { c.choisir (piste); sonVoisin (c, piste, s); };
    son.onNom = [this] { c.choisirSonPour (piste); };
    reliees.fill (-1);
    for (int i = 0; i < nbBase; ++i)
    {
        auto& k = potards[(size_t) i];
        addAndMakeVisible (k);
        k.onNom = [this, i] { menuMacro (i); };
    }
    relier();
    addAndMakeVisible (niveau);
    niveau.setTooltip (fr ("Niveau de la piste. Double-clic : 0 dB."));
    liens.push_back (std::make_unique<AttacheSlider> (etat, PluginProcessor::id (piste, "niveau"), niveau));
    niveau.setSkewFactorFromMidPoint (-12.0); // apres le lien : avant, la plage est 0-10 et la courbe n'est pas un nombre
    niveau.setDoubleClickReturnValue (true, 0.0);
    lienMuet = std::make_unique<AttacheBouton> (etat, PluginProcessor::id (piste, "coupe"), muet);
    lienSolo = std::make_unique<AttacheBouton> (etat, PluginProcessor::id (piste, "solo"), solo);
    setTooltip (fr ("Clic sur l'onde : écouter. Double-clic : page Son. Glisser le nom sur une autre case : échanger leurs places. Clic droit : note, sortie, groupe."));
}

void Tuile::relier()
{
    const auto voulues = c.p.affichage().de (c.m.r.pistes[(size_t) piste].machine).kit;
    if (std::equal (reliees.begin(), reliees.end(), voulues.begin(), [] (int a, uint8_t b) { return a == b; }))
        return;
    if (! liensMacros.empty())
        c.p.finirGestes();
    liensMacros.clear();
    for (int i = 0; i < nbBase; ++i)
    {
        reliees[(size_t) i] = voulues[(size_t) i];
        liensMacros.push_back (std::make_unique<AttacheSlider> (c.p.apvts, PluginProcessor::id (piste, "m") + juce::String (reliees[(size_t) i] + 1), potards[(size_t) i].slider));
    }
}

void Tuile::menuMacro (int place)
{
    c.choisir (piste);
    const auto machine = c.m.r.pistes[(size_t) piste].machine;
    const auto& inf = info (machine);
    const auto montrees = c.p.affichage().de (machine).kit;
    juce::PopupMenu m;
    m.addSectionHeader (fr ("À cette place, pour chaque piste ") + fr (inf.nom));
    for (int i = 0; i < nbMacros; ++i)
    {
        if (i == nbBase)
            m.addSeparator();
        m.addItem (1 + i, fr (inf.macros[i]) + fr (" : ") + fr (inf.aides[i]), true, std::find (montrees.begin(), montrees.end(), (uint8_t) i) != montrees.end());
    }
    m.addSeparator();
    m.addItem (100, fr ("Remettre les six de départ"));
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&potards[(size_t) place]), [this, place, machine, garde = juce::Component::SafePointer<Tuile> (this)] (int r) {
        if (garde == nullptr || r == 0)
            return;
        c.p.changerAffichage ([&] (Affichage& a) {
            if (r == 100)
                a.m[(size_t) machine].kit = Affichage::parDefaut (machine).kit;
            else
                a.montrer (machine, place, r - 1);
        });
    });
}

void Tuile::rafraichir()
{
    relier();
    const auto& p = c.m.r.pistes[(size_t) piste];
    const auto& inf = info (p.machine);
    for (int i = 0; i < nbBase; ++i)
    {
        const int k = reliees[(size_t) i];
        if (neutreMacro (k) > 0.0f)
            potards[(size_t) i].slider.getProperties().set ("drozMilieu", true);
        else
            potards[(size_t) i].slider.getProperties().remove ("drozMilieu");
        potards[(size_t) i].decrire (fr (inf.macros[k]), fr (inf.aides[k]) + fr (". Double-clic : valeur du son."));
        potards[(size_t) i].slider.setDoubleClickReturnValue (true, c.m.extra[(size_t) piste].macros[(size_t) k] * 100.0f);
    }
    juce::String sous = c.m.nom (piste);
    if (c.m.mere (piste) != nullptr)
        sous << fr (" · lié");
    son.setTexte (sous);
    cadenas.setToggleState (c.m.extra[(size_t) piste].cadenas, juce::dontSendNotification);
    de.setEnabled (! cadenas.getToggleState());
    de.setAlpha (cadenas.getToggleState() ? 0.35f : 1.0f);
    droz::ui::colorerCurseur (niveau, couleurGroupe (c.m.r, p.groupe));
    repaint();
}

bool Tuile::majOnde()
{
    const auto h = c.empreinte (piste);
    if (h == vue)
        return false;
    vue = h;
    std::vector<float> g, d;
    const auto m = c.m.r.pistes[(size_t) piste].machine;
    c.rendreCoup (piste, g, d, m == Machine::hat || m == Machine::lame || m == Machine::fm ? 0.18f : m == Machine::cymbale ? 1.2f : 0.4f);
    onde = reduire (g, d, 110);
    repaint (zoneOnde());
    return true;
}

void Tuile::tic()
{
    const auto f = c.p.moteur.vues.frappes[(size_t) piste].load();
    const int pas = c.p.pasCourant.load();
    if (f != frappesVues)
    {
        frappesVues = f;
        eclat = 1.0f;
    }
    if (eclat > 0.0f || pas != pasVu)
    {
        eclat = eclat > 0.05f ? eclat * 0.8f : 0.0f;
        pasVu = pas;
        repaint (0, 0, getWidth(), 96);
    }
}

void Tuile::paint (juce::Graphics& g)
{
    const auto& p = c.m.r.pistes[(size_t) piste];
    const auto teinte = couleurGroupe (c.m.r, p.groupe);
    const auto r = getLocalBounds().toFloat();
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (r, droz::ui::metrics::corner);
    if (c.piste == piste)
    {
        g.setColour (couleurs::accent);
        g.drawRoundedRectangle (r.reduced (0.75f), droz::ui::metrics::corner, 1.5f);
    }
    const bool muette = muet.getToggleState();
    g.setColour (couleurs::text.withMultipliedAlpha (muette ? 0.4f : 1.0f));
    g.setFont (droz::ui::body (13.0f));
    g.drawText (fr (droz::kit::info (p.son).nom), 8, 7, getWidth() - 48, 18, juce::Justification::centredLeft, true);

    dessinerOnde (g, zoneOnde().toFloat(), onde, teinte.withMultipliedAlpha (muette ? 0.3f : 0.75f + 0.25f * eclat));

    // Ce que joue le Drum Sequencer
    const int n = juce::jmax (1, c.p.nbPas.load()), courant = c.p.pasCourant.load();
    const auto z = zonePas().toFloat();
    const float w = z.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float f = c.p.pasJoues[(size_t) piste][(size_t) i].load();
        const auto cx = z.getX() + (float) i * w;
        if (f > 0.0f)
        {
            const float h = 2.0f + 8.0f * f;
            g.setColour (i == courant ? couleurs::text : teinte);
            g.fillRect (cx + 0.5f, z.getBottom() - h, std::max (1.5f, w - 1.5f), h);
        }
        else
        {
            g.setColour (i == courant ? couleurs::text : couleurs::line);
            g.fillRect (cx + 0.5f, z.getBottom() - 1.5f, std::max (1.5f, w - 1.5f), 1.5f);
        }
    }
}

void Tuile::resized()
{
    const int w = getWidth();
    solo.setBounds (w - 24, 6, 18, 20);
    muet.setBounds (w - 42, 6, 18, 20);
    son.setBounds (2, 26, w - 4, 18);
    const int l = (w - 6) / 3;
    for (int i = 0; i < nbBase; ++i)
        potards[(size_t) i].setBounds (3 + (i % 3) * l, 97 + (i / 3) * 59, l, 57);
    niveau.setBounds (4, getHeight() - 26, w - 46, 20);
    de.setBounds (w - 42, getHeight() - 26, 20, 20);
    cadenas.setBounds (w - 22, getHeight() - 26, 18, 20);
}

void Tuile::mouseDown (const juce::MouseEvent& e)
{
    c.choisir (piste);
    glisse = false;
    if (e.mods.isPopupMenu())
        menuPiste (c, piste, this);
    else if (zoneOnde().getUnion (zonePas()).contains (e.getPosition()))
        c.p.ecouter (piste);
}

void Tuile::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || e.mouseDownPosition.y > 28.0f || (! glisse && e.getDistanceFromDragStart() < 6))
        return;
    glisse = true;
    if (onGlisse)
        onGlisse (piste, e.getEventRelativeTo (getParentComponent()).getPosition(), false);
}

void Tuile::mouseUp (const juce::MouseEvent& e)
{
    if (glisse && onGlisse)
        onGlisse (piste, e.getEventRelativeTo (getParentComponent()).getPosition(), true);
    else if (e.getNumberOfClicks() == 2 && ! e.mods.isPopupMenu())
        c.allerSon (piste);
    glisse = false;
}

//==============================================================================
const std::array<PageKit::Macro, 10>& PageKit::macros()
{
    static const std::array<Macro, 10> t { {
        { "kit_filtre", "Filtre", "À gauche tout s'étouffe, à droite il ne reste que l'aigu." },
        { "kit_disto", "Disto", "De la chaleur, puis une saturation franche." },
        { "kit_clipper", "Clipper", "Les crêtes s'écrasent, le kit devient dense et claquant." },
        { "kit_punch", "Punch", "Attaques adoucies à gauche, plus pointues à droite." },
        { "kit_grave", "Grave", "Le bas s'allège ou s'épaissit." },
        { "kit_court", "Court", "Tous les sons raccourcissent, le kit devient sec." },
        { "kit_sale", "Grain", "Grain numérique, comme un vieux sampler." },
        { "kit_loin", "Loin", "Le kit recule dans la reverb." },
        { "kit_largeur", "Largeur", "Du mono au très large." },
        { "kit_basse", "Basse libre", "La queue du kick raccourcit et les autres sons quittent le grave." },
    } };
    return t;
}

PageKit::PageKit (Contexte& contexte) : Page (contexte)
{
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& t = tuiles[(size_t) i];
        t = std::make_unique<Tuile> (c, i);
        t->onGlisse = [this] (int p, juce::Point<int> ou, bool lache) {
            glissee = p;
            cible = -1;
            int depart = -1;
            for (size_t k = 0; k < places.size(); ++k)
            {
                if (places[k].piste == p)
                    depart = (int) k;
                else if (places[k].r.expanded (3, 14).contains (ou))
                    cible = (int) k;
            }
            if (lache)
            {
                if (cible >= 0 && depart >= 0)
                    c.p.modifier ([depart, k = cible] (Modele& m) { m.echangerCases (depart, k); });
                glissee = cible = -1;
            }
            repaint();
        };
        addChildComponent (*t);
    }
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& m = macros()[i];
        knobs[i] = std::make_unique<droz::ui::Knob> (fr (m.nom), fr (m.aide) + fr (" Double-clic : neutre."), " %");
        addAndMakeVisible (*knobs[i]);
        liens.push_back (std::make_unique<AttacheSlider> (c.p.apvts, m.id, knobs[i]->slider));
    }
    infoMacros.setTooltip (fr ("Dix effets sur tout le kit. Un point cyan montre où une macro de Live pousse l'effet. Au repos ils ne changent rien au son. Le dé et l'annulation n'y touchent pas. Double-clic : valeur neutre. Dans les tuiles, un clic sur le nom d'un réglage en montre un autre à sa place."));
    addAndMakeVisible (infoMacros);
}

void PageKit::varierGroupe (int groupe)
{
    std::vector<int> v;
    for (int i : c.ordre())
        if (c.m.r.pistes[(size_t) i].groupe == groupe)
            v.push_back (i);
    const int n = c.p.varier (v);
    c.dire (n == 0 ? fr ("Tout le groupe est au cadenas : le dé n'y touche pas.") : fr ("Groupe varié : ") + c.m.nomGroupe (groupe) + fr (". Ctrl + Z revient."));
}

juce::Rectangle<int> PageKit::caseN (int n) const
{
    const int ecart = 6, l = (getWidth() - 7 * ecart) / 8;
    return { (n % 8) * (l + ecart), 22 + (n / 8) * 272, l, 244 };
}

void PageKit::placer()
{
    places.clear();
    bandeaux.clear();
    for (auto& t : tuiles)
        t->setVisible (false);
    const auto cases = c.m.cases();
    const auto groupeDe = [&] (int k) { return cases[(size_t) k] >= 0 ? (int) c.m.r.pistes[(size_t) cases[(size_t) k]].groupe : -1; };
    // La case ou proposer un son de plus : une colonne libre, sinon sous une principale
    const auto libre = std::find (cases.begin(), cases.end(), -1);
    std::set<int> vus;
    int avant = -1;
    for (int k = 0; k < nbPistes; ++k)
    {
        const auto r = caseN (k);
        const int i = cases[(size_t) k], g = groupeDe (k);
        places.push_back ({ i, r, i < 0 && k == (int) (libre - cases.begin()) });
        // En bas, le groupe ne s'ecrit que s'il change par rapport a la piste du dessus
        const bool dit = g >= 0 && (k < 8 || g != groupeDe (k - 8));
        if (! dit || k == 8)
            avant = -1;
        if (dit)
        {
            if (g != avant)
                bandeaux.push_back ({ g, r.withY (r.getY() - 22).withHeight (22), ! vus.insert (g).second });
            else
                bandeaux.back().r.setRight (r.getRight());
            avant = g;
        }
        if (i < 0)
            continue;
        tuiles[(size_t) i]->setBounds (r);
        tuiles[(size_t) i]->setVisible (true);
    }
    const int y = 22 + 2 * 272 + 2, x0 = 118, l = (getWidth() - x0 - 8) / 10;
    for (size_t i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (x0 + (int) i * l, y + 8, l, 100);
    infoMacros.setBounds (12, y + 66, 16, 16);
}

void PageKit::rafraichir()
{
    placer();
    for (auto& t : tuiles)
        t->rafraichir();
    repaint();
}

void PageKit::tic()
{
    int refaites = 0;
    for (int k = 0; k < nbPistes; ++k)
    {
        auto& t = *tuiles[(size_t) ((tour + k) % nbPistes)];
        if (! t.isVisible())
            continue;
        t.tic();
        if (refaites < 3 && t.majOnde())
            ++refaites;
    }
    ++tour;
    static constexpr live::But buts[] = { live::kFiltre, live::kDisto, live::kClipper, live::kPunch, live::kGrave, live::kCourt, live::kSale, live::kLoin, live::kLargeur, live::finPiece };
    static_assert (std::size (buts) == std::tuple_size_v<decltype (knobs)>);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& s = knobs[i]->slider;
        const float d = buts[i] == live::finPiece ? 0.0f : c.p.decalagesPiece[(size_t) (buts[i] - live::nbJeu)].load() * 100.0f;
        const float ici = std::abs (d) < 0.5f ? -1.0f : (float) s.valueToProportionOfLength (juce::jlimit (s.getMinimum(), s.getMaximum(), s.getValue() + d));
        if (std::abs (ici - pousses[i]) > 0.004f)
        {
            pousses[i] = ici;
            repaint (knobs[i]->getBounds());
        }
    }
}

void PageKit::paint (juce::Graphics& g)
{
    for (const auto& b : bandeaux)
    {
        const auto teinte = couleurGroupe (c.m.r, b.groupe);
        g.setColour (teinte);
        g.fillRect (b.r.withHeight (2));
        if (! b.suite)
        {
            g.setFont (droz::ui::caps (10.0f));
            g.drawText (droz::ui::upper (c.m.nomGroupe (b.groupe)), b.r.withTrimmedTop (4).withTrimmedRight (52), juce::Justification::centredLeft, true);
            const auto d = deBandeau (b);
            const auto q = biblioBandeau (b);
            droz::ui::dessinerBibliotheque (g, q.toFloat().withSizeKeepingCentre (13.0f, 13.0f), q.contains (getMouseXYRelative()) ? couleurs::accent : couleurs::dim);
            droz::ui::dessinerDe (g, d.toFloat().withSizeKeepingCentre (13.0f, 13.0f), d.contains (getMouseXYRelative()) ? couleurs::accent : couleurs::dim);
        }
    }
    // Une secondaire du meme groupe : un trait la relie a celle du dessus
    for (size_t k = 8; k < places.size(); ++k)
        if (places[k].piste >= 0 && places[k - 8].piste >= 0 && c.m.r.pistes[(size_t) places[k].piste].groupe == c.m.r.pistes[(size_t) places[k - 8].piste].groupe)
        {
            const auto r = places[k].r;
            g.setColour (couleurGroupe (c.m.r, c.m.r.pistes[(size_t) places[k].piste].groupe));
            g.fillRect (r.getX() + 16, places[k - 8].r.getBottom(), 2, r.getY() - places[k - 8].r.getBottom());
        }
    for (const auto& q : places)
        if (q.ajout)
        {
            g.setColour (couleurs::line);
            g.drawRoundedRectangle (q.r.toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.0f);
            g.setColour (couleurs::dim);
            g.setFont (droz::ui::body (22.0f));
            g.drawText ("+", q.r.withTrimmedBottom (50), juce::Justification::centred);
            g.setFont (droz::ui::body (11.0f));
            g.drawFittedText (fr ("Ajouter un son\n") + juce::String (c.m.nbActives()) + " / 16 pistes", q.r.withTrimmedTop (60), juce::Justification::centred, 2);
        }
    const int y = 22 + 2 * 272 + 2;
    auto barre = juce::Rectangle<int> (0, y, getWidth(), getHeight() - y);
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (barre.toFloat(), droz::ui::metrics::corner);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("EFFETS DU KIT", barre.getX() + 12, y + 10, 104, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (11.0f));
    g.drawFittedText (fr ("sur tout le kit"), barre.getX() + 12, y + 28, 96, 30, juce::Justification::topLeft, 2);
}

void PageKit::paintOverChildren (juce::Graphics& g)
{
    // Ou les macros de Live poussent l'effet : un point cyan sur la course du potard
    for (size_t i = 0; i < knobs.size(); ++i)
        if (pousses[i] >= 0.0f)
        {
            auto& s = knobs[i]->slider;
            const auto z = s.getLookAndFeel().getSliderLayout (s).sliderBounds.toFloat().reduced (8.0f);
            const auto o = getLocalPoint (&s, z.getCentre());
            const auto a = s.getRotaryParameters();
            const float r = std::min (z.getWidth(), z.getHeight()) * 0.5f, t = a.startAngleRadians + pousses[i] * (a.endAngleRadians - a.startAngleRadians);
            g.setColour (couleurs::variation);
            g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ o.x + r * std::sin (t), o.y - r * std::cos (t) }));
        }
    if (glissee < 0)
        return;
    if (cible >= 0 && cible < (int) places.size())
    {
        g.setColour (couleurs::accent);
        g.drawRoundedRectangle (places[(size_t) cible].r.toFloat().reduced (1.0f), droz::ui::metrics::corner, 2.0f);
    }
}

void PageKit::mouseUp (const juce::MouseEvent& e)
{
    for (const auto& b : bandeaux)
        if (! b.suite && ! e.mods.isPopupMenu() && deBandeau (b).contains (e.getPosition()))
            return varierGroupe (b.groupe);
        else if (! b.suite && ! e.mods.isPopupMenu() && biblioBandeau (b).contains (e.getPosition()))
            return c.choisirSonGroupe (b.groupe);
    for (const auto& b : bandeaux)
        if (b.r.contains (e.getPosition()))
            return menuGroupe (b.groupe);
    for (size_t k = 0; k < places.size(); ++k)
        if (places[k].piste < 0 && places[k].r.contains (e.getPosition()))
            return menuAjout ((int) k);
}

void PageKit::menuGroupe (int groupe)
{
    juce::PopupMenu m, teintes;
    for (int i = 0; i < couleurs::trackCount; ++i)
    {
        teintes.addColouredItem (100 + i, fr (droz::reperes::nomsSons[i]), droz::reperes::son (i), true, c.m.r.groupes[(size_t) groupe].couleur == i);
    }
    m.addSectionHeader (c.m.nomGroupe (groupe));
    m.addItem (6, fr ("Choisir dans la bibliothèque…"));
    m.addItem (4, "Varier le groupe");
    m.addItem (5, "Cadenas : tout le groupe");
    m.addSeparator();
    m.addSubMenu ("Couleur", teintes);
    m.addItem (1, fr ("Renommer…"));
    m.addItem (2, "Muet : tout le groupe");
    m.addItem (3, "Solo : tout le groupe");
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [this, groupe, garde = juce::Component::SafePointer<PageKit> (this)] (int r) {
        if (garde == nullptr || r == 0)
            return;
        if (r >= 100)
            c.p.modifier ([=] (Modele& k) { k.r.groupes[(size_t) groupe].couleur = (uint8_t) (r - 100); });
        else if (r == 6)
            c.choisirSonGroupe (groupe);
        else if (r == 4)
            varierGroupe (groupe);
        else if (r == 5)
            c.p.modifier ([=] (Modele& k) {
                bool tous = true;
                for (size_t i = 0; i < nbPistes; ++i)
                    if (k.r.pistes[i].active != 0 && k.r.pistes[i].groupe == groupe)
                        tous = tous && k.extra[i].cadenas;
                for (size_t i = 0; i < nbPistes; ++i)
                    if (k.r.pistes[i].active != 0 && k.r.pistes[i].groupe == groupe)
                        k.extra[i].cadenas = ! tous;
            });
        else if (r == 1)
        {
            auto* champ = new juce::TextEditor(); // detruit par la bulle
            champ->setText (c.m.nomGroupe (groupe), false);
            champ->setSize (170, 24);
            champ->setInputRestrictions (droz::kit::tailleNom - 1);
            champ->selectAll();
            auto valide = [this, champ, groupe, garde] {
                if (garde != nullptr)
                {
                    const auto t = champ->getText().trim();
                    if (t.isNotEmpty())
                        c.p.modifier ([&] (Modele& k) { droz::kit::copierNom (k.r.groupes[(size_t) groupe].nom, t.toRawUTF8()); });
                }
                if (auto* b = champ->findParentComponentOfClass<juce::CallOutBox>())
                    b->dismiss();
            };
            champ->onReturnKey = valide;
            juce::Rectangle<int> ou;
            for (const auto& b : bandeaux)
                if (b.groupe == groupe)
                    ou = b.r.withWidth (80);
            juce::CallOutBox::launchAsynchronously (std::unique_ptr<juce::Component> (champ), getTopLevelComponent()->getLocalArea (this, ou), getTopLevelComponent());
        }
        else
        {
            const char* s = r == 2 ? "coupe" : "solo";
            bool tous = true;
            for (int i : c.ordre())
                if (c.m.r.pistes[(size_t) i].groupe == groupe)
                    tous = tous && c.p.parametre (i, s)->getValue() > 0.5f;
            for (int i : c.ordre())
                if (c.m.r.pistes[(size_t) i].groupe == groupe)
                    c.p.parametre (i, s)->setValueNotifyingHost (tous ? 0.0f : 1.0f);
        }
    });
}

void PageKit::menuAjout (int laCase)
{
    int libre = -1;
    for (int i = nbPistes - 1; i >= 0; --i)
        if (c.m.r.pistes[(size_t) i].active == 0)
            libre = i;
    if (libre < 0)
        return;
    struct Ajout { const char* nom; droz::kit::Son son; };
    using S = droz::kit::Son;
    static const Ajout t[] = {
        { "Kick", S::kick }, { "Snare", S::snare }, { "Clap", S::clap }, { "Rim", S::rim },
        { "Hat fermé", S::hatFerme }, { "Hat ouvert", S::hatOuvert }, { "Shaker", S::shaker }, { "Tambourin", S::tambourin },
        { "Ride", S::ride }, { "Crash", S::crash }, { "Tom", S::tom }, { "Peau", S::peau }, { "Conga", S::conga },
        { "Bois", S::woodblock }, { "Cloche", S::cloche }, { "Glitch", S::glitch }, { "Tôle", S::metal },
    };
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Ajouter une piste"));
    for (int i = 0; i < (int) std::size (t); ++i)
        m.addItem (i + 1, fr (t[i].nom));
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [this, libre, laCase, garde = juce::Component::SafePointer<PageKit> (this)] (int r) {
        if (garde == nullptr || r == 0)
            return;
        const auto& a = t[r - 1];
        c.p.ajouterPiste (libre, a.son, droz::kit::groupeParDefaut (a.son), usine::sonDeDepart (a.son), laCase);
        c.choisir (libre);
        c.p.ecouter (libre);
    });
}
} // namespace ddm::ui
