#include "PageBiblio.h"

namespace ddm::ui
{
namespace
{
const char* const caracteres[] = { "lourd", "massif", "claquant", "doux", "sale", "sombre", "froid", "aéré", "acoustique", "hybride", "synthèse", "organique" };
}

PageBiblio::PageBiblio (Contexte& contexte) : Page (contexte), filtres (*this), liste (*this), carte (*this)
{
    for (auto* b : { &bKits, &bSons })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (52);
        addAndMakeVisible (*b);
    }
    bKits.setToggleState (true, juce::dontSendNotification);
    bKits.setTooltip ("Les kits entiers");
    bSons.setTooltip (fr ("Les sons, pour la piste choisie"));
    auto bascule = [this] {
        if (sons == bSons.getToggleState())
            return;
        sons = bSons.getToggleState();
        familles.clear();
        tags.clear();
        energies.clear();
        bProches.setToggleState (false, juce::dontSendNotification);
        relirePresets();
    };
    bKits.onClick = bascule;
    bSons.onClick = bascule;
    addAndMakeVisible (recherche);
    recherche.setTextToShowWhenEmpty ("Chercher...", couleurs::dim);
    recherche.setTooltip (fr ("Cherche dans les noms, les styles et les étiquettes"));
    recherche.onTextChange = [this] { filtrer(); };
    for (auto* t : { &recherche, &nom })
    {
        t->setFont (droz::ui::body (13.0f));
        t->setIndents (8, 5);
    }
    addAndMakeVisible (bAvant);
    bAvant.setTooltip (fr ("Remet le kit tel qu'il était avant d'ouvrir la bibliothèque"));
    bAvant.onClick = [this] {
        if (avant == nullptr)
            return;
        auto maintenant = c.p.photo();
        c.p.remettre (*avant);
        avant = std::move (maintenant); // un second clic revient
        c.dire (fr ("Kit d'avant remis. Un second clic revient à l'autre."));
    };
    for (auto* b : { &bProches, &bCarte })
    {
        b->setClickingTogglesState (true);
        addChildComponent (*b);
    }
    bProches.setTooltip (fr ("Range les sons d'usine du plus proche au plus lointain de celui de la piste. Éteindre puis rallumer : repartir du son du moment."));
    bProches.onClick = [this] {
        if (bProches.getToggleState())
        {
            bCarte.setToggleState (false, juce::dontSendNotification);
            prendreReference (c.piste);
        }
        filtrer();
        vue.setViewPosition (0, 0);
    };
    bCarte.setTooltip (fr ("Tous les sons d'usine sur une carte : deux points voisins se ressemblent"));
    bCarte.onClick = [this] { montrerCarte (bCarte.getToggleState()); };
    addChildComponent (carte);
    carte.setTooltip (fr ("Clic ou glisser d'un point à l'autre : la piste prend le son et le joue. Ctrl + Z revient."));
    infoPage.setTooltip (fr ("Clic sur un kit ou un son : il se charge et se joue. Les filtres se combinent. Proches : les sons qui ressemblent à celui de la piste. "
                          "Carte : à gauche le grave, à droite l'aigu, en bas les sons courts, en haut les longs. Lance ton motif et promène-toi : la piste change de son sans s'arrêter."));
    addAndMakeVisible (infoPage);
    addAndMakeVisible (nom);
    nom.setTextToShowWhenEmpty (fr ("Nom..."), couleurs::dim);
    nom.setTooltip (fr ("Nom sous lequel enregistrer"));
    nom.onReturnKey = [this] { enregistrer(); };
    addAndMakeVisible (bEnregistrer);
    bEnregistrer.setTooltip (fr ("Enregistre le kit (ou le son de la piste choisie) dans la bibliothèque Droz commune"));
    bEnregistrer.onClick = [this] { enregistrer(); };
    addAndMakeVisible (filtres);
    addAndMakeVisible (vue);
    vue.setViewedComponent (&liste, false);
    vue.setScrollBarsShown (true, false);
    vue.setScrollBarThickness (8);
    liste.setTooltip (fr ("Clic : charger et écouter. Clic droit sur un de tes presets : renommer ou supprimer."));
}

void PageBiblio::visibilityChanged()
{
    if (isVisible())
    {
        garderAvant();
        relirePresets();
    }
    else
        ecoute = -1;
}

void PageBiblio::garderAvant() { avant = c.p.photo(); }

void PageBiblio::montrerSons (int piste)
{
    sons = true;
    bSons.setToggleState (true, juce::dontSendNotification);
    tags.clear();
    energies.clear();
    familles = { info (c.m.r.pistes[(size_t) piste].machine).id };
    bProches.setToggleState (false, juce::dontSendNotification);
    recherche.setText ({}, false);
    relirePresets();
    vue.setViewPosition (0, 0);
}

void PageBiblio::prendreReference (int piste)
{
    const juce::ScopedNoDenormals sansDenormaux;
    const auto& p = c.m.r.pistes[(size_t) piste];
    const auto* mere = c.m.mere (piste);
    const auto m = c.p.macros (piste);
    const auto mm = mere != nullptr ? c.p.macros (p.varianteDe) : Macros {};
    const auto& audio = c.m.extra[(size_t) piste].audio;
    reference = timbre::mesurer (p, m, mere, mere != nullptr ? &mm : nullptr, audio != nullptr ? audio->vue() : Son2 {});
    nomReference = c.m.nom (piste);
}

void PageBiblio::montrerProches (int piste)
{
    montrerSons (piste);
    bCarte.setToggleState (false, juce::dontSendNotification);
    bProches.setToggleState (true, juce::dontSendNotification);
    prendreReference (piste);
    filtrer();
}

void PageBiblio::montrerCarte (bool oui)
{
    bCarte.setToggleState (oui, juce::dontSendNotification);
    if (oui)
        bProches.setToggleState (false, juce::dontSendNotification);
    filtrer();
}

void PageBiblio::relirePresets()
{
    droz::biblio::Filtre f;
    f.plugin = "drum-machine";
    f.format = sons ? PluginProcessor::formatSon : PluginProcessor::formatKit;
    f.inclureATrier = true;
    presets = droz::biblio::chercher (f);
    filtrer();
}

void PageBiblio::filtrer()
{
    items.clear();
    gardes.clear();
    const auto texte = droz::biblio::pli (recherche.getText().toStdString());
    auto passe = [&] (const Item& i, const juce::String& famille) {
        if (! familles.empty() && familles.count (famille) == 0)
            return false;
        if (! energies.empty() && energies.count (juce::String (i.energie)) == 0)
            return false;
        const auto mots = juce::StringArray::fromTokens (i.etiquettes, ",", {});
        for (const auto& t : tags)
            if (! mots.contains (t))
                return false;
        return texte.empty() || droz::biblio::pli ((i.nom + " " + i.etiquettes + " " + famille).toStdString()).find (texte) != std::string::npos;
    };
    for (const auto& p : presets)
    {
        Item i;
        i.nom = juce::String::fromUTF8 (p.nom.c_str());
        i.etiquettes = "mes presets";
        juce::String famille;
        if (sons)
            if (const auto x = juce::parseXML (juce::String::fromUTF8 (p.contenu.c_str())))
                famille = x->getStringAttribute ("machine");
        i.preset = p;
        if (passe (i, famille))
            items.push_back (std::move (i));
    }
    if (sons)
    {
        for (const auto& s : usine::sons())
        {
            Item i;
            i.nom = fr (s.nom);
            i.etiquettes = fr (s.etiquettes);
            i.son = &s;
            if (passe (i, info (s.machine).id))
            {
                gardes.insert (&s);
                items.push_back (std::move (i));
            }
        }
        if (bProches.getToggleState())
        {
            // Tes presets n'ont pas d'empreinte : ils restent a la fin
            const auto rang = de::proches (reference, Machine::nb);
            auto place = [&rang] (const Item& i) { return std::find (rang.begin(), rang.end(), i.son) - rang.begin(); };
            std::stable_sort (items.begin(), items.end(), [&place] (const Item& a, const Item& b) { return place (a) < place (b); });
        }
    }
    else
        for (const auto& k : usine::kits())
        {
            Item i;
            i.nom = fr (k.nom);
            i.etiquettes = fr (k.etiquettes);
            i.kit = &k;
            i.energie = k.energie;
            if (passe (i, fr (k.famille)))
                items.push_back (std::move (i));
        }
    bEnregistrer.setButtonText (sons ? "Enregistrer le son" : "Enregistrer le kit");
    bProches.setVisible (sons);
    bCarte.setVisible (sons);
    const bool surCarte = sons && bCarte.getToggleState();
    carte.setVisible (surCarte);
    vue.setVisible (! surCarte);
    filtres.placer();
    resized();
    repaint();
}

bool PageBiblio::choisi (const Item& i) const
{
    if (i.kit != nullptr)
        return c.m.kit == i.kit->id;
    if (i.son != nullptr)
        return c.m.extra[(size_t) c.piste].son == i.son->id;
    return sons ? c.m.extra[(size_t) c.piste].son.isEmpty() && c.m.nom (c.piste) == i.nom : c.m.kit.isEmpty() && c.m.nomKit == i.nom;
}

void PageBiblio::charger (const Item& i)
{
    if (i.kit != nullptr)
        c.p.chargerKit (*i.kit);
    else if (i.son != nullptr)
        c.p.chargerSon (c.piste, *i.son);
    else
    {
        c.p.chargerPreset (i.preset, c.piste);
        droz::biblio::noterRecent (i.preset.id);
    }
    if (sons)
        c.p.ecouter (c.piste);
    else if (c.p.pasCourant.load() < 0) // l'hote est arrete : une mesure pour entendre le kit
        ecoute = 0;
}

void PageBiblio::enregistrer()
{
    const auto t = nom.getText().trim();
    if (t.isEmpty())
        return c.dire (fr ("Donne d'abord un nom, à gauche du bouton Enregistrer."));
    const bool ok = sons ? c.p.enregistrerSon (c.piste, t) : c.p.enregistrerKit (t);
    c.dire (ok ? fr ("Enregistré : ") + t : fr ("L'enregistrement a échoué."));
    nom.clear();
    relirePresets();
}

void PageBiblio::rafraichir() { repaint(); }

void PageBiblio::tic()
{
    // Les ondes de la bibliotheque se rendent peu a peu
    int faites = 0;
    auto prepare = [&] (const char* id) {
        if (id != nullptr && faites < 3 && ! c.ondeConnue (id))
        {
            c.ondeSon (id);
            ++faites;
        }
    };
    const auto visible = vue.getViewArea();
    for (size_t i = 0; vue.isVisible() && i < items.size() && faites < 3; ++i)
        if (liste.carte ((int) i).intersects (visible))
        {
            if (items[i].kit != nullptr)
                for (int p : { 0, 2, 4, 10 })
                    prepare (items[i].kit->sons[p]);
            else if (items[i].son != nullptr)
                prepare (items[i].son->id);
        }
    if (faites > 0)
        liste.repaint();

    if (ecoute >= 0)
    {
        if (ecoute % 4 == 0)
        {
            static constexpr const char* boucle[] = { "x..x..x...x.....", ".........o....o.", "........x.......", "...o.......o....", "x.o.x.o.x.o.xo.o", "................", "......x.........", "................", "o.o.o.o.o.o.o.o." };
            const int pas = ecoute / 4;
            for (int p = 0; p < 9; ++p)
                if (boucle[p][pas] != '.')
                    c.p.ecouter (p, boucle[p][pas] == 'x' ? 0.85f : 0.5f);
        }
        if (++ecoute >= 64)
            ecoute = -1;
    }
}

void PageBiblio::resized()
{
    const int w = getWidth(), h = getHeight();
    bKits.setBounds (0, 0, 70, 28);
    bSons.setBounds (76, 0, 70, 28);
    infoPage.setBounds (156, 6, 16, 16);
    recherche.setBounds (240, 0, 200, 28);
    bProches.setBounds (w - 230 - 12 - 78 - 6 - 92, 0, 92, 28);
    bCarte.setBounds (w - 230 - 12 - 78, 0, 78, 28);
    carte.setBounds (240, 38, w - 240, h - 38);
    bAvant.setBounds (w - 230, 0, 230, 28);
    rGauche = { 0, 38, 230, h - 38 };
    filtres.setBounds (rGauche.withTrimmedBottom (84));
    nom.setBounds (12, h - 70, 206, 26);
    bEnregistrer.setBounds (12, h - 38, 206, 26);
    vue.setBounds (240, 38, w - 240, h - 38);
    const int lignes = ((int) items.size() + liste.colonnes() - 1) / liste.colonnes();
    liste.setSize (vue.getWidth() - 10, std::max (vue.getHeight(), lignes * (liste.hauteur() + 6)));
}

void PageBiblio::paint (juce::Graphics& g)
{
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (rGauche.toFloat(), droz::ui::metrics::corner);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    juce::String t = juce::String ((int) items.size()) + (sons ? " sons" : " kits");
    if (sons)
        t << fr (" · piste ") << fr (droz::kit::info (c.laPiste().son).nom);
    if (sons && bProches.getToggleState() && vue.isVisible())
        t = fr ("proches de ") + nomReference + fr (" · piste ") + fr (droz::kit::info (c.laPiste().son).nom);
    g.drawText (t, 452, 0, (sons ? bProches.getX() : bAvant.getX()) - 460, 28, juce::Justification::centredLeft, true);
}

//==============================================================================
juce::Rectangle<int> PageBiblio::Liste::carte (int i) const
{
    const int n = colonnes(), l = (getWidth() - (n - 1) * 6) / n;
    return { (i % n) * (l + 6), (i / n) * (hauteur() + 6), l, hauteur() };
}

int PageBiblio::Liste::sous (juce::Point<int> p) const
{
    for (int i = 0; i < (int) b.items.size(); ++i)
        if (carte (i).contains (p))
            return i;
    return -1;
}

void PageBiblio::Liste::paint (juce::Graphics& g)
{
    const auto clip = g.getClipBounds();
    if (b.items.empty())
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (fr ("Rien ne correspond : retire un filtre."), getLocalBounds().withHeight (60), juce::Justification::centred);
    }
    for (int i = 0; i < (int) b.items.size(); ++i)
    {
        const auto r = carte (i);
        if (! r.intersects (clip))
            continue;
        const auto& it = b.items[(size_t) i];
        g.setColour (couleurs::panel);
        g.fillRoundedRectangle (r.toFloat(), droz::ui::metrics::corner);
        if (b.choisi (it) || i == survol)
        {
            g.setColour (b.choisi (it) ? couleurs::accent : couleurs::line);
            g.drawRoundedRectangle (r.toFloat().reduced (0.75f), droz::ui::metrics::corner, 1.5f);
        }
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (it.nom, r.getX() + 12, r.getY() + 7, r.getWidth() - 24, 18, juce::Justification::centredLeft, true);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (11.0f));
        const auto e = it.etiquettes.replace (",", fr (" · ")) + (it.energie > 0 ? fr (" · énergie ") + juce::String (it.energie) : juce::String());
        if (it.kit != nullptr)
        {
            g.drawText (e, r.getX() + 12, r.getY() + 25, r.getWidth() - 24, 16, juce::Justification::centredLeft, true);
            int k = 0;
            static constexpr int groupes[] = { 0, 1, 2, 4 };
            const int l = (r.getWidth() - 24 - 24) / 4;
            for (int p : { 0, 2, 4, 10 })
            {
                if (it.kit->sons[p] != nullptr && b.c.ondeConnue (it.kit->sons[p]))
                    dessinerOnde (g, juce::Rectangle<int> (r.getX() + 12 + k * (l + 8), r.getY() + 45, l, 32).toFloat(), b.c.ondeSon (it.kit->sons[p]), couleurs::track (groupes[k]));
                ++k;
            }
        }
        else
        {
            g.drawText (e, r.getX() + 12, r.getY() + 26, r.getWidth() - (it.son != nullptr ? 116 : 24), 28, juce::Justification::topLeft, true);
            if (it.son != nullptr && b.c.ondeConnue (it.son->id))
                dessinerOnde (g, juce::Rectangle<int> (r.getRight() - 100, r.getY() + 12, 88, 34).toFloat(), b.c.ondeSon (it.son->id), couleurGroupe (b.c.m.r, b.c.laPiste().groupe));
        }
    }
}

void PageBiblio::Liste::mouseUp (const juce::MouseEvent& e)
{
    const int i = sous (e.getPosition());
    if (i < 0 || ! e.mouseWasClicked())
        return;
    const auto it = b.items[(size_t) i]; // copie : charger peut refaire la liste
    if (! e.mods.isPopupMenu())
    {
        b.charger (it);
        return;
    }
    if (it.preset.id.empty())
        return;
    juce::PopupMenu m;
    m.addSectionHeader (it.nom);
    m.addItem (1, fr ("Renommer avec le nom tapé à gauche"), b.nom.getText().trim().isNotEmpty());
    m.addItem (2, "Supprimer");
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [&page = b, id = it.preset.id, garde = juce::Component::SafePointer<Liste> (this)] (int r) {
        if (garde == nullptr || r == 0)
            return;
        if (r == 1)
            droz::biblio::renommer (id, page.nom.getText().trim().toStdString());
        else
            droz::biblio::supprimer (id);
        page.relirePresets();
    });
}

//==============================================================================
juce::Point<float> PageBiblio::Carte::place (const timbre::Place& p) const
{
    const auto z = getLocalBounds().toFloat().reduced (30.0f, 26.0f).withTrimmedBottom (30.0f);
    return { z.getX() + p.x * z.getWidth(), z.getBottom() - p.y * z.getHeight() };
}

const usine::Son* PageBiblio::Carte::sous (juce::Point<float> q) const
{
    const usine::Son* s = nullptr;
    float mieux = 20.0f;
    for (const auto& p : timbre::carte())
        if (b.gardes.count (p.son) != 0)
            if (const float d = place (p).getDistanceFrom (q); d < mieux)
            {
                mieux = d;
                s = p.son;
            }
    return s;
}

void PageBiblio::Carte::poser (juce::Point<float> q)
{
    const auto* s = sous (q);
    survoler (s);
    if (s == nullptr || s == pose)
        return;
    pose = s;
    b.c.p.chargerSon (b.c.piste, *s);
    b.c.p.ecouter (b.c.piste);
}

void PageBiblio::Carte::paint (juce::Graphics& g)
{
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    auto teinte = [] (const usine::Son& s) {
        const int g_ = s.machine <= Machine::kickFantome ? droz::kit::gKick : s.machine <= Machine::clap ? droz::kit::gSnare : s.machine <= Machine::grains ? droz::kit::gHats
                       : s.machine == Machine::cymbale ? droz::kit::gCymbales : s.machine <= Machine::lame ? droz::kit::gPercs1 : droz::kit::gPercs2;
        return couleurs::track (g_);
    };
    const auto actuel = b.c.m.extra[(size_t) b.c.piste].son;
    const timbre::Place* ici = nullptr;
    const timbre::Place* vise = nullptr;
    for (const bool dessus : { false, true }) // les sons filtres dessous, petits et eteints
        for (const auto& p : timbre::carte())
        {
            if ((b.gardes.count (p.son) != 0) != dessus)
                continue;
            const auto q = place (p);
            if (dessus)
            {
                g.setColour (teinte (*p.son).withAlpha (0.18f));
                g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (q));
            }
            g.setColour (teinte (*p.son).withAlpha (dessus ? 1.0f : 0.3f));
            g.fillEllipse (juce::Rectangle<float> (dessus ? 11.0f : 4.0f, dessus ? 11.0f : 4.0f).withCentre (q));
            ici = actuel == p.son->id ? &p : ici;
            vise = survol == p.son ? &p : vise;
        }
    if (ici != nullptr) // ses cinq plus proches a l'oreille, meme s'ils sont un peu plus loin sur la carte
    {
        const auto v = de::proches (ici->e, Machine::nb);
        for (size_t i = 0; i < 6 && i < v.size(); ++i)
            if (v[i] != ici->son)
                if (const auto* p = timbre::trouver (v[i]->id))
                {
                    g.setColour (couleurs::text.withAlpha (0.35f));
                    g.drawLine ({ place (*ici), place (*p) }, 1.0f);
                }
        g.setColour (couleurs::accent);
        g.drawEllipse (juce::Rectangle<float> (21.0f, 21.0f).withCentre (place (*ici)), 2.0f);
    }
    auto etiquette = [&] (const timbre::Place& p) {
        const auto t = fr (p.son->nom);
        const auto police = droz::ui::body (13.0f);
        const float l = juce::GlyphArrangement::getStringWidth (police, t) + 16.0f;
        const auto r = juce::Rectangle<float> (l, 22.0f).withCentre (place (p).translated (0.0f, -26.0f)).constrainedWithin (getLocalBounds().toFloat().reduced (4.0f));
        g.setColour (couleurs::background);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (couleurs::text);
        g.setFont (police);
        g.drawText (t, r, juce::Justification::centred);
    };
    if (ici != nullptr && ici != vise)
        etiquette (*ici);
    if (vise != nullptr)
        etiquette (*vise);
    // Reperes et legende
    const auto bas = getLocalBounds().reduced (14, 8).removeFromBottom (18);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (couleurs::dim);
    g.drawText ("GRAVE", bas, juce::Justification::centredLeft);
    g.drawText ("AIGU", bas, juce::Justification::centredRight);
    g.drawText ("LONG", getLocalBounds().reduced (14, 8).removeFromTop (14), juce::Justification::centredLeft);
    g.drawText ("COURT", bas.translated (0, -20), juce::Justification::centredLeft);
    static constexpr const char* noms[] = { "Kick", "Snare et clap", "Hats", "Cymbales", "Peaux et lames", "Cloches et tôles" };
    g.setFont (droz::ui::body (11.0f));
    float x = 90.0f;
    for (int i = 0; i < 6; ++i)
    {
        g.setColour (couleurs::track (i));
        g.fillEllipse (x, (float) bas.getCentreY() - 3.5f, 7.0f, 7.0f);
        g.setColour (couleurs::dim);
        const float l = juce::GlyphArrangement::getStringWidth (droz::ui::body (11.0f), fr (noms[i]));
        g.drawText (fr (noms[i]), juce::Rectangle<float> (x + 12.0f, (float) bas.getY(), l + 4.0f, 18.0f), juce::Justification::centredLeft);
        x += l + 34.0f;
    }
}

//==============================================================================
void PageBiblio::Filtres::placer()
{
    titres.clear();
    puces.clear();
    int x = 12, y = 10;
    const int droite = getWidth() - 10;
    auto titre = [&] (const juce::String& t) {
        if (! puces.empty())
            y += 34;
        titres.push_back ({ t, y });
        y += 20;
        x = 12;
    };
    auto puce = [&] (const juce::String& texte, const juce::String& valeur, int sorte) {
        const int l = juce::GlyphArrangement::getStringWidthInt (droz::ui::body (12.0f), texte) + 16;
        if (x + l > droite)
        {
            x = 12;
            y += 27;
        }
        puces.push_back ({ texte, valeur, sorte, { x, y, l, 23 } });
        x += l + 5;
    };
    if (b.sons)
    {
        titre ("Famille");
        for (int i = 0; i < nbMachines; ++i)
            puce (fr (info ((Machine) i).nom), info ((Machine) i).id, 0);
    }
    else
    {
        titre ("Style");
        juce::StringArray f;
        for (const auto& k : usine::kits())
            f.addIfNotAlreadyThere (fr (k.famille));
        for (const auto& t : f)
            puce (t, t, 0);
    }
    titre (fr ("Caractère"));
    for (const char* t : caracteres)
        puce (fr (t), fr (t), 1);
    if (! b.sons)
    {
        titre (fr ("Énergie"));
        for (int i = 1; i <= 5; ++i)
            puce (juce::String (i), juce::String (i), 2);
    }
    repaint();
}

void PageBiblio::Filtres::paint (juce::Graphics& g)
{
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    for (const auto& t : titres)
        g.drawText (droz::ui::upper (t.first), 12, t.second, 200, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (12.0f));
    for (const auto& p : puces)
    {
        const auto& jeu = p.sorte == 0 ? b.familles : p.sorte == 1 ? b.tags : b.energies;
        const bool on = jeu.count (p.valeur) != 0;
        const auto r = p.r.toFloat().reduced (0.5f);
        g.setColour (on ? couleurs::accent : couleurs::line);
        if (on)
            g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        else
            g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
        g.setColour (on ? couleurs::background : couleurs::text);
        g.drawText (p.texte, p.r, juce::Justification::centred);
    }
}

void PageBiblio::Filtres::mouseUp (const juce::MouseEvent& e)
{
    for (const auto& p : puces)
        if (p.r.contains (e.getPosition()))
        {
            auto& jeu = p.sorte == 0 ? b.familles : p.sorte == 1 ? b.tags : b.energies;
            if (jeu.erase (p.valeur) == 0)
                jeu.insert (p.valeur);
            b.filtrer();
            return;
        }
}
} // namespace ddm::ui
