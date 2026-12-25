#include "PageBiblio.h"

namespace ddm::ui
{
namespace
{
const char* const caracteres[] = { "lourd", "massif", "claquant", "doux", "sale", "sombre", "froid", "aéré", "acoustique", "hybride", "synthèse", "organique" };
}

PageBiblio::PageBiblio (Contexte& contexte) : Page (contexte), dossiers (*this), filtres (*this), liste (*this), carte (*this)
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
    bProches.setTooltip (fr ("Range les sons du plus proche au plus lointain de celui de la piste. Éteindre puis rallumer : repartir du son du moment."));
    bProches.onClick = [this] {
        if (bProches.getToggleState())
        {
            bCarte.setToggleState (false, juce::dontSendNotification);
            prendreReference (c.piste);
        }
        filtrer();
        vue.setViewPosition (0, 0);
    };
    bCarte.setTooltip (fr ("Tous les sons sur une carte, ceux d'usine et ceux de tes dossiers : deux points voisins se ressemblent"));
    bCarte.onClick = [this] { montrerCarte (bCarte.getToggleState()); };
    addChildComponent (carte);
    carte.setTooltip (fr ("Clic ou glisser d'un point à l'autre : la piste prend le son et le joue. Ctrl + Z revient."));
    infoPage.setTooltip (fr ("Clic sur un kit ou un son : il se charge et se joue. Les filtres se combinent. Proches : les sons qui ressemblent à celui de la piste. "
                          "Carte : à gauche le grave, à droite l'aigu, en bas les sons courts, en haut les longs. Lance ton motif et promène-toi : la piste change de son sans s'arrêter. Tes dossiers de samples s'ajoutent en bas à gauche."));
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
    addChildComponent (vueDossiers);
    vueDossiers.setViewedComponent (&dossiers, false);
    vueDossiers.setScrollBarsShown (true, false);
    vueDossiers.setScrollBarThickness (8);
    dossiers.setTooltip (fr ("Clic : montrer ou cacher ce dossier. Ctrl + clic : lui seul. Triangle : ses sous-dossiers. Clic droit : tout revoir, relire, retirer."));
    addChildComponent (bDossier);
    bDossier.setTooltip (fr ("Ajoute un dossier de samples : chaque fichier est écouté et placé sur la carte. Tu peux aussi le glisser ici. Rien n'est copié, tes fichiers restent où ils sont."));
    bDossier.onClick = [this] { choisirDossier(); };
    liste.setTooltip (fr ("Clic : charger et écouter. Clic droit sur un de tes presets : renommer ou supprimer."));
}

void PageBiblio::visibilityChanged()
{
    if (isVisible())
    {
        garderAvant();
        c.p.dossiers->ouvrir();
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

bool PageBiblio::isInterestedInFileDrag (const juce::StringArray& f)
{
    return std::any_of (f.begin(), f.end(), [] (const juce::String& x) { return juce::File (x).isDirectory(); });
}

void PageBiblio::filesDropped (const juce::StringArray& f, int, int)
{
    for (const auto& x : f)
        if (juce::File (x).isDirectory())
            ajouterDossier (juce::File (x));
}

void PageBiblio::choisirDossier()
{
    choix = std::make_unique<juce::FileChooser> ("Ajouter un dossier de samples", juce::File());
    choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [garde = juce::Component::SafePointer<PageBiblio> (this)] (const juce::FileChooser& f) {
        if (garde != nullptr && f.getResult().isDirectory())
            garde->ajouterDossier (f.getResult());
    });
}

void PageBiblio::ajouterDossier (const juce::File& f)
{
    const auto r = c.p.dossiers->ajouter (f);
    c.dire (r == Dossiers::Ajout::ok ? fr ("Dossier ajouté : ") + f.getFileName() + fr (". Ses sons arrivent au fur et à mesure.")
            : r == Dossiers::Ajout::deja ? fr ("Ce dossier est déjà dans la bibliothèque.") : fr ("Ce dossier ne se lit pas."));
    if (r != Dossiers::Ajout::refuse && ! sons)
        bSons.setToggleState (true, juce::sendNotificationSync);
    if (r == Dossiers::Ajout::ok)
    {
        familles.clear(); // sinon on ne verrait arriver qu'une partie
        tags.clear();
        montrerCarte (true);
    }
}

void PageBiblio::filtrer()
{
    items.clear();
    gardes.clear();
    gardesEch.clear();
    versionVue = c.p.dossiers->version.load();
    echantillons = c.p.dossiers->liste();
    const bool avecUsine = c.p.dossiers->visible (Dossiers::usine);
    const auto texte = droz::biblio::pli (recherche.getText().toStdString());
    auto passe = [&] (const Item& i, const juce::String& famille) {
        if (! familles.empty() && familles.count (famille) == 0)
            return false;
        if (! energies.empty() && energies.count (juce::String (i.energie)) == 0)
            return false;
        const auto mots = tags.empty() ? juce::StringArray() : juce::StringArray::fromTokens (i.etiquettes, ",", {});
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
            if (! avecUsine)
                break;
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
        const auto filtre = c.p.dossiers->filtre();
        for (const auto& s : echantillons->v)
        {
            // Il peut y en avoir des milliers : les tests d'abord, les textes ensuite. Les etiquettes ne parlent que des sons d'usine.
            if (! tags.empty() || ! filtre.voit (*s.s) || (! familles.empty() && familles.count (info (s.s->famille).id) == 0)
                || (! texte.empty() && s.s->pli.find (texte) == std::string::npos))
                continue;
            Item i;
            i.nom = s.s->nom;
            i.etiquettes = juce::File::createFileWithoutCheckingPath (s.s->racine).getFileName() + (s.s->sous.isNotEmpty() ? "," + s.s->sous : juce::String());
            i.ech = s.s.get();
            gardesEch.insert (i.ech);
            items.push_back (std::move (i));
        }
        if (bProches.getToggleState())
        {
            // Tes presets n'ont pas d'empreinte : ils restent a la fin
            std::vector<std::pair<float, size_t>> rang;
            for (size_t i = 0; i < items.size(); ++i)
            {
                const auto* p = items[i].son != nullptr ? timbre::trouver (items[i].son->id) : nullptr;
                rang.push_back ({ items[i].ech != nullptr ? timbre::distance (reference, items[i].ech->e) : p != nullptr ? timbre::distance (reference, p->e) : 1.0e9f, i });
            }
            std::stable_sort (rang.begin(), rang.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
            std::vector<Item> ranges;
            for (const auto& r : rang)
                ranges.push_back (std::move (items[r.second]));
            items = std::move (ranges);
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
    carte.refaire();
    dossiers.refaire();
    vueDossiers.setVisible (sons);
    bDossier.setVisible (sons);
    resized();
    repaint();
}

bool PageBiblio::choisi (const Item& i) const
{
    if (i.kit != nullptr)
        return c.m.kit == i.kit->id;
    if (i.son != nullptr)
        return c.m.extra[(size_t) c.piste].son == i.son->id;
    if (i.ech != nullptr)
        return c.m.extra[(size_t) c.piste].sample == i.ech->chemin;
    return sons ? c.m.extra[(size_t) c.piste].son.isEmpty() && c.m.nom (c.piste) == i.nom : c.m.kit.isEmpty() && c.m.nomKit == i.nom;
}

void PageBiblio::charger (const Item& i)
{
    if (i.kit != nullptr)
        c.p.chargerKit (*i.kit);
    else if (i.son != nullptr)
        c.p.chargerSon (c.piste, *i.son);
    else if (i.ech != nullptr)
    {
        if (! c.p.chargerEchantillon (c.piste, *i.ech))
            return c.dire (fr ("Ce fichier ne se lit plus : ") + i.ech->nom);
    }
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
    if (const auto v = c.p.dossiers->version.load(); v != versionVue && sons)
        filtrer();
    else if (c.p.dossiers->enCours.load())
        repaint (rTitreDossiers);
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
    if (sons)
    {
        filtres.placer();
        filtres.setBounds (rGauche.withHeight (filtres.bas() + 4));
        rTitreDossiers = { 12, filtres.getBottom() + 12, 206, 14 };
        bDossier.setBounds (12, h - 106, 206, 26);
        vueDossiers.setBounds (6, rTitreDossiers.getBottom() + 4, 220, bDossier.getY() - rTitreDossiers.getBottom() - 10);
        dossiers.refaire();
    }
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
    if (sons)
    {
        const auto& d = *c.p.dossiers;
        const auto titre = fr ("Dossiers");
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (titre), rTitreDossiers, juce::Justification::centredLeft);
        if (d.enCours.load())
        {
            g.setColour (couleurs::variation);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (d.aFaire.load() > 0 ? "scan " + juce::String (d.faits.load()) + " / " + juce::String (d.aFaire.load()) : juce::String ("lecture..."), rTitreDossiers, juce::Justification::centredRight);
            g.setColour (couleurs::dim);
        }
        else if (echantillons->plein)
        {
            g.setFont (droz::ui::body (11.0f));
            g.drawText (fr ("complet : 30 000 au plus"), rTitreDossiers, juce::Justification::centredRight);
        }
        g.setFont (droz::ui::body (12.0f));
    }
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
            g.drawText (e, r.getX() + 12, r.getY() + 26, r.getWidth() - (it.son != nullptr || it.ech != nullptr ? 116 : 24), 28, juce::Justification::topLeft, true);
            if (it.ech != nullptr)
            {
                Onde o;
                for (size_t k = 0; k + 1 < it.ech->onde.size(); k += 2)
                {
                    o.bas.push_back ((float) it.ech->onde[k] / 127.0f);
                    o.haut.push_back ((float) it.ech->onde[k + 1] / 127.0f);
                }
                dessinerOnde (g, juce::Rectangle<int> (r.getRight() - 100, r.getY() + 12, 88, 34).toFloat(), o, couleurGroupe (b.c.m.r, b.c.laPiste().groupe));
            }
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
namespace
{
juce::Colour teinte (Machine m)
{
    return couleurs::track (m <= Machine::kickFantome ? droz::kit::gKick : m <= Machine::clap ? droz::kit::gSnare : m <= Machine::grains ? droz::kit::gHats
                            : m == Machine::cymbale ? droz::kit::gCymbales : m <= Machine::lame ? droz::kit::gPercs1 : droz::kit::gPercs2);
}
} // namespace

void PageBiblio::Carte::refaire()
{
    points.clear();
    if (b.sons)
    {
        if (b.c.p.dossiers->visible (Dossiers::usine))
            for (const auto& p : timbre::carte())
                points.push_back ({ p.son, nullptr, p.x, p.y, b.gardes.count (p.son) != 0 });
        const auto filtre = b.c.p.dossiers->filtre();
        for (const auto& v : b.echantillons->v)
            if (filtre.voit (*v.s))
                points.push_back ({ nullptr, v.s.get(), v.x, v.y, b.gardesEch.count (v.s.get()) != 0 });
    }
    survol = nullptr;
    voisinsDe = nullptr;
    cinq.clear();
    fond = {};
    repaint();
}

juce::Point<float> PageBiblio::Carte::place (const Point& p) const
{
    const auto z = getLocalBounds().toFloat().reduced (30.0f, 26.0f).withTrimmedBottom (30.0f);
    return { z.getX() + p.x * z.getWidth(), z.getBottom() - p.y * z.getHeight() };
}

const PageBiblio::Carte::Point* PageBiblio::Carte::sous (juce::Point<float> q) const
{
    const Point* s = nullptr;
    float mieux = 20.0f;
    for (const auto& p : points)
        if (p.garde)
            if (const float d = place (p).getDistanceFrom (q); d < mieux)
            {
                mieux = d;
                s = &p;
            }
    return s;
}

const PageBiblio::Carte::Point* PageBiblio::Carte::trouver (const void* qui) const
{
    const auto i = std::find_if (points.begin(), points.end(), [qui] (const Point& p) { return p.qui() == qui; });
    return qui != nullptr && i != points.end() ? &*i : nullptr;
}

void PageBiblio::Carte::poser (juce::Point<float> q)
{
    const auto* s = sous (q);
    survoler (s);
    if (s == nullptr || s->qui() == pose)
        return;
    pose = s->qui();
    if (s->son != nullptr)
        b.c.p.chargerSon (b.c.piste, *s->son);
    else if (! b.c.p.chargerEchantillon (b.c.piste, *s->ech))
        return b.c.dire (fr ("Ce fichier ne se lit plus : ") + s->ech->nom);
    b.c.p.ecouter (b.c.piste);
}

void PageBiblio::Carte::dessinerFond (float echelle)
{
    echelleFond = echelle;
    fond = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt ((float) getWidth() * echelle)), juce::jmax (1, juce::roundToInt ((float) getHeight() * echelle)), true);
    juce::Graphics g (fond);
    // Un tampon par couleur, pose a chaque point : bien plus rapide que des milliers de disques lisses
    std::map<juce::uint32, juce::Image> tampons;
    const float t = juce::jlimit (3.5f, 11.0f, 11.0f * std::sqrt (300.0f / (float) std::max<size_t> (1, points.size()))); // plus il y en a, plus ils sont petits
    for (const bool dessus : { false, true }) // les sons filtres dessous, petits et eteints
        for (const auto& p : points)
        {
            if (p.garde != dessus)
                continue;
            const auto q = place (p);
            const auto c = teinte (p.machine()).withAlpha (dessus ? 1.0f : 0.3f);
            auto& tampon = tampons[c.getARGB()];
            if (tampon.isNull())
            {
                const float cote = std::ceil (2.0f * t * echelle) + 2.0f;
                tampon = juce::Image (juce::Image::ARGB, (int) cote, (int) cote, true);
                juce::Graphics h (tampon);
                const juce::Point<float> centre (cote * 0.5f, cote * 0.5f);
                if (dessus)
                {
                    h.setColour (c.withAlpha (0.18f));
                    h.fillEllipse (juce::Rectangle<float> (2.0f * t * echelle, 2.0f * t * echelle).withCentre (centre));
                }
                const float d = (dessus ? t : t * 0.36f) * echelle;
                h.setColour (c);
                h.fillEllipse (juce::Rectangle<float> (d, d).withCentre (centre));
            }
            g.drawImageAt (tampon, juce::roundToInt (q.x * echelle - (float) tampon.getWidth() * 0.5f), juce::roundToInt (q.y * echelle - (float) tampon.getHeight() * 0.5f));
        }
}

void PageBiblio::Carte::paint (juce::Graphics& g)
{
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    const float echelle = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (fond.isNull() || std::abs (echelle - echelleFond) > 0.01f)
        dessinerFond (echelle);
    g.drawImage (fond, getLocalBounds().toFloat());
    if (points.empty())
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (fr ("Tout est caché : clique sur un dossier à gauche pour le revoir."), getLocalBounds(), juce::Justification::centred);
    }
    const auto& extra = b.c.m.extra[(size_t) b.c.piste];
    const auto* place_ = b.echantillons->trouver (extra.sample);
    const auto* usine_ = extra.son.isNotEmpty() ? timbre::trouver (extra.son.toRawUTF8()) : nullptr;
    const Point* ici = place_ != nullptr && b.c.m.sampleSeul (b.c.piste) ? trouver (place_->s.get()) : usine_ != nullptr ? trouver (usine_->son) : nullptr;
    const Point* vise = trouver (survol);
    if (ici != nullptr) // ses cinq plus proches a l'oreille, meme s'ils sont un peu plus loin sur la carte
    {
        auto empreinte = [] (const Point& p) -> const timbre::Empreinte* {
            if (p.ech != nullptr)
                return &p.ech->e;
            const auto* q = timbre::trouver (p.son->id);
            return q != nullptr ? &q->e : nullptr;
        };
        if (voisinsDe != ici->qui())
        {
            voisinsDe = ici->qui();
            cinq.clear();
            std::vector<std::pair<float, const Point*>> v;
            if (const auto* e = empreinte (*ici))
                for (const auto& p : points)
                    if (const auto* f = &p != ici ? empreinte (p) : nullptr)
                        v.push_back ({ timbre::distance (*e, *f), &p });
            const auto n = std::min<size_t> (5, v.size());
            std::partial_sort (v.begin(), v.begin() + (std::ptrdiff_t) n, v.end(), [] (const auto& p, const auto& q) { return p.first < q.first; });
            for (size_t i = 0; i < n; ++i)
                cinq.push_back (v[i].second);
        }
        g.setColour (couleurs::text.withAlpha (0.35f));
        for (const auto* p : cinq)
            g.drawLine ({ place (*ici), place (*p) }, 1.0f);
        g.setColour (couleurs::accent);
        g.drawEllipse (juce::Rectangle<float> (21.0f, 21.0f).withCentre (place (*ici)), 2.0f);
    }
    auto etiquette = [&] (const Point& p) {
        const auto t = p.nom();
        const auto police = droz::ui::body (13.0f);
        const float l = std::min (320.0f, juce::GlyphArrangement::getStringWidth (police, t) + 16.0f);
        const auto r = juce::Rectangle<float> (l, 22.0f).withCentre (place (p).translated (0.0f, -26.0f)).constrainedWithin (getLocalBounds().toFloat().reduced (4.0f));
        g.setColour (couleurs::background);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (couleurs::text);
        g.setFont (police);
        g.drawText (t, r.reduced (6.0f, 0.0f), juce::Justification::centred, true);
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

//==============================================================================
void PageBiblio::ListeDossiers::refaire()
{
    lignes.clear();
    const auto& d = *b.c.p.dossiers;
    lignes.push_back ({ Dossiers::usine, "Sons d'usine", (int) timbre::carte().size(), 0, false, d.visible (Dossiers::usine), false, 0 });
    for (const auto& r : b.echantillons->racines)
    {
        const bool visible = d.visible (r.chemin), ouvrable = r.sous.size() > 1;
        lignes.push_back ({ r.chemin, juce::File::createFileWithoutCheckingPath (r.chemin).getFileName(), r.nb, 0, ouvrable, visible, r.absente, r.ecartes });
        if (ouvrable && ouverts.count (r.chemin) != 0)
            for (const auto& [nom, nb] : r.sous)
                lignes.push_back ({ Echantillon::cleSous (r.chemin, nom), nom.isEmpty() ? fr ("(à la racine)") : nom, nb, 1, false, visible && d.visible (Echantillon::cleSous (r.chemin, nom)), r.absente, 0 });
    }
    setSize (b.vueDossiers.getWidth() - 10, std::max (b.vueDossiers.getHeight(), (int) lignes.size() * pas));
    repaint();
}

void PageBiblio::ListeDossiers::paint (juce::Graphics& g)
{
    for (size_t i = 0; i < lignes.size(); ++i)
    {
        const auto& l = lignes[i];
        const juce::Rectangle<int> r (0, (int) i * pas, getWidth(), pas);
        if (! r.intersects (g.getClipBounds()))
            continue;
        const int x = 4 + l.retrait * 14;
        if (l.ouvrable)
        {
            const bool ouvert = ouverts.count (l.cle) != 0;
            const auto c = juce::Point<float> ((float) x + 5.0f, (float) r.getCentreY());
            juce::Path p;
            if (ouvert) p.addTriangle (c.x - 4.0f, c.y - 2.5f, c.x + 4.0f, c.y - 2.5f, c.x, c.y + 3.0f);
            else        p.addTriangle (c.x - 2.5f, c.y - 4.0f, c.x - 2.5f, c.y + 4.0f, c.x + 3.0f, c.y);
            g.setColour (couleurs::dim);
            g.fillPath (p);
        }
        const auto voyant = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ (float) x + 20.0f, (float) r.getCentreY() });
        g.setColour (l.visible ? couleurs::accent : couleurs::line);
        if (l.visible) g.fillEllipse (voyant);
        else           g.drawEllipse (voyant.reduced (0.5f), 1.0f);
        g.setColour (l.visible && ! l.absente ? couleurs::text : couleurs::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (l.nom, x + 30, r.getY(), r.getRight() - x - 30 - 50, pas, juce::Justification::centredLeft, true);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (l.absente ? juce::String ("absent") : juce::String (l.nb), r.withTrimmedRight (4), juce::Justification::centredRight);
    }
}

void PageBiblio::ListeDossiers::mouseUp (const juce::MouseEvent& e)
{
    const int i = e.y / pas;
    if (! e.mouseWasClicked() || e.y < 0 || i >= (int) lignes.size())
        return;
    const auto l = lignes[(size_t) i]; // copie : la liste se refait
    auto& d = *b.c.p.dossiers;
    if (! e.mods.isPopupMenu())
    {
        if (l.ouvrable && e.x < 18)
        {
            if (ouverts.erase (l.cle) == 0)
                ouverts.insert (l.cle);
            return refaire();
        }
        if (e.mods.isCommandDown())
            d.seulement (l.cle);
        else
            d.montrer (l.cle, ! l.visible);
        return b.filtrer();
    }
    const bool racine = l.cle != Dossiers::usine && l.retrait == 0;
    juce::PopupMenu m;
    m.addSectionHeader (l.nom);
    m.addItem (1, "Voir seulement ce dossier");
    m.addItem (2, "Tout voir");
    if (racine)
    {
        m.addSeparator();
        if (l.ecartes > 0)
            m.addItem (9, juce::String (l.ecartes) + fr (" fichiers laissés de côté (boucles, longs ou muets)"), false);
        m.addItem (3, "Relire les dossiers");
        m.addItem (4, fr ("Retirer de la bibliothèque (les fichiers restent)"));
    }
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [garde = juce::Component::SafePointer<ListeDossiers> (this), cle = l.cle] (int r) {
        if (garde == nullptr || r == 0)
            return;
        auto& s = *garde->b.c.p.dossiers;
        if (r == 1) s.seulement (cle);
        if (r == 2) s.seulement ({});
        if (r == 3) s.relire();
        if (r == 4) s.retirer (cle);
        garde->b.filtrer();
    });
}
} // namespace ddm::ui
