#include "PageBiblio.h"

namespace ddm::ui
{
namespace
{
const char* const caracteres[] = { "lourd", "massif", "claquant", "doux", "sale", "sombre", "froid", "aéré", "acoustique", "hybride", "synthèse", "organique" };
}

PageBiblio::PageBiblio (Contexte& contexte) : Page (contexte), dossiers (*this), filtres (*this), liste (*this), carte (*this), pistes (contexte), bandeFil (contexte)
{
    chargeur.pret = [this] (const EchantillonPtr& s, const SamplePret& q) {
        if (attente.p.ech != s)
            return;
        const auto a = std::exchange (attente, {});
        if (a.revision != c.p.revision.load()) // le kit a change entre-temps (annuler, autre kit, varier) : trop tard
            return;
        if (a.laCase >= 0 && q.audio != nullptr)
            return deposer (a.laCase, a.p);
        if (c.p.chargerEchantillon (a.piste, q))
            entendu (a.piste, a.p, a.depuisFil);
        else
            c.dire (fr ("Ce fichier ne se lit plus : ") + s->nom);
    };
    addChildComponent (pistes);
    pistes.onPiste = [this] (int i) {
        const auto avantId = juce::String (info (c.laPiste().machine).id);
        const bool suit = familles.size() == 1 && familles.count (avantId) != 0; // le filtre pose par la piste d'avant la suit
        c.choisir (i);
        c.p.ecouter (i);
        if (suit)
            familles = { info (c.laPiste().machine).id };
        filtrer();
    };
    addChildComponent (bandeFil);
    bandeFil.onJouer = [this] (int i) { poserSur (c.piste, Passage (c.p.fil.tous()[(size_t) i]), true); };
    bandeFil.onPorter = [this] (const Passage& p, const juce::MouseEvent& e, bool lache) { porter (p, e, lache); };
    bandeFil.onAimer = [this] (const Passage& p) { aimer (p); };
    bandeFil.favori = [this] (const Passage& p) { return estFavori (p); };
    addAndMakeVisible (bFavoris);
    bFavoris.setClickingTogglesState (true);
    bFavoris.setTooltip (fr ("Seulement tes favoris. L'étoile d'un son ou d'un kit l'y met ; touche F : le son de la piste."));
    bFavoris.onClick = [this] { filtrer(); vue.setViewPosition (0, 0); };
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
        voulus = 0;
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
    carte.setTooltip (fr ("Clic ou glisser d'un point à l'autre : la piste prend le son et le joue. Molette : zoom. Glisser le vide : se déplacer. Sortir vers les pistes du bas : poser le son sur une autre. Ctrl + Z revient."));
    infoPage.setTooltip (fr ("Clic sur un kit ou un son : il se charge et se joue. Les filtres se combinent. Proches : les sons qui ressemblent à celui de la piste. "
                          "Carte : à gauche le grave, à droite l'aigu, en bas les sons courts, en haut les longs. Lance ton motif et promène-toi : la piste change de son sans s'arrêter. Glisse un son sur une des pistes du bas pour le poser. Étoile ou touche F : favori. Touche E : épingler le son du moment. Tes dossiers de samples s'ajoutent en bas à gauche."));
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
    liste.setTooltip (fr ("Clic : charger et écouter. Glisser un son sur une piste du bas : le poser. Étoile : favori. Clic droit sur un de tes presets : renommer ou supprimer."));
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

void PageBiblio::montrerSons (int piste, bool toutLeGroupe)
{
    sons = true;
    bSons.setToggleState (true, juce::dontSendNotification);
    tags.clear();
    energies.clear();
    voulus = 0;
    bFavoris.setToggleState (false, juce::dontSendNotification);
    familles = { info (c.m.r.pistes[(size_t) piste].machine).id };
    if (toutLeGroupe)
        for (const auto& q : c.m.r.pistes)
            if (q.active != 0 && q.groupe == c.m.r.pistes[(size_t) piste].groupe)
                familles.insert (info (q.machine).id);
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
        voulus = 0;
        bFavoris.setToggleState (false, juce::dontSendNotification);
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
    const auto aimes = c.p.dossiers->favoris();
    const bool favoris = bFavoris.getToggleState();
    auto passe = [&] (Item& i, const juce::String& famille) {
        i.aime = i.preset.id.empty() ? aimes.count (i.cle) != 0 : i.preset.etoiles > 0;
        if (favoris && ! i.aime)
            return false;
        if (! familles.empty() && familles.count (famille) == 0)
            return false;
        if (voulus != 0 && (i.styles & voulus) == 0)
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
            {
                famille = x->getStringAttribute ("machine");
                for (int m = 0; m < nbMachines; ++m)
                    if (famille == info ((Machine) m).id)
                        i.machine = (Machine) m;
            }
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
            i.machine = s.machine;
            i.styles = styles::de (s);
            i.cle = Passage::cleDe (s);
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
            if (! tags.empty() || (voulus != 0 && (s.s->styles & voulus) == 0) || ! filtre.voit (*s.s) || (! familles.empty() && familles.count (info (s.s->famille).id) == 0)
                || (! texte.empty() && s.s->pli.find (texte) == std::string::npos))
                continue;
            Item i;
            i.cle = Passage::cleDe (*s.s);
            i.aime = ! aimes.empty() && aimes.count (i.cle) != 0;
            if (favoris && ! i.aime)
                continue;
            i.machine = s.s->famille;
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
            i.styles = styles::duNom (fr (k.famille));
            i.cle = Passage::cleKit (k);
            if (passe (i, {}))
                items.push_back (std::move (i));
        }
    bEnregistrer.setButtonText (sons ? "Enregistrer le son" : "Enregistrer le kit");
    bProches.setVisible (sons);
    bCarte.setVisible (sons);
    const bool surCarte = sons && bCarte.getToggleState();
    carte.setVisible (surCarte);
    pistes.setVisible (sons);
    bandeFil.setVisible (sons);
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
    if (sons)
        return poserSur (c.piste, passageDe (i));
    if (i.kit != nullptr)
        c.p.chargerKit (*i.kit);
    else
    {
        c.p.chargerPreset (i.preset, c.piste);
        droz::biblio::noterRecent (i.preset.id);
    }
    if (c.p.pasCourant.load() < 0) // l'hote est arrete : une mesure pour entendre le kit
        ecoute = 0;
}

Passage PageBiblio::passageDe (const Item& i)
{
    return i.son != nullptr ? Passage::de (*i.son) : i.ech != nullptr ? Passage::de (i.ech->shared_from_this()) : Passage::de (i.preset, i.machine);
}

void PageBiblio::poserSur (int piste, const Passage& p, bool depuisFil)
{
    attente = {};
    chargeur.oublier();
    if (p.vide())
        return;
    if (p.ech != nullptr)
    {
        const auto pret = chargeur.trouver (p.ech->chemin);
        if (pret == nullptr)
        {
            attente = { piste, p, depuisFil, -1, c.p.revision.load() };
            return chargeur.vouloir (p.ech);
        }
        if (! c.p.chargerEchantillon (piste, *pret))
            return;
    }
    else if (p.son != nullptr)
        c.p.chargerSon (piste, *p.son);
    else
    {
        c.p.chargerPreset (p.preset, piste);
        droz::biblio::noterRecent (p.preset.id);
    }
    entendu (piste, p, depuisFil);
}

void PageBiblio::entendu (int piste, const Passage& p, bool depuisFil)
{
    c.p.ecouter (piste);
    if (const int i = c.p.fil.trouver (p.cle); depuisFil && i >= 0)
        c.p.fil.aller (i);
    else
        c.noter (p);
}

void PageBiblio::deposer (int laCase, const Passage& p)
{
    if (p.vide() || laCase < 0 || laCase >= nbPistes)
        return;
    if (p.ech != nullptr && chargeur.trouver (p.ech->chemin) == nullptr) // lu d'abord : rien ne bouge s'il est illisible
    {
        attente = { -1, p, false, laCase, c.p.revision.load() };
        chargeur.oublier();
        return chargeur.vouloir (p.ech);
    }
    int piste = c.p.modele().cases()[(size_t) laCase];
    if (piste < 0)
    {
        const auto k = c.p.modele();
        for (int i = nbPistes - 1; i >= 0; --i)
            if (k.r.pistes[(size_t) i].active == 0)
                piste = i;
        if (piste < 0)
            return;
        using S = droz::kit::Son;
        static constexpr S roles[nbMachines] = { S::kick, S::kickFantome, S::snare, S::rim, S::clap, S::hatFerme, S::shaker, S::crash, S::conga, S::cloche, S::glitch, S::metal };
        const auto m = p.machine < Machine::nb ? p.machine : Machine::peau;
        const auto role = roles[(size_t) m];
        c.p.ajouterPiste (piste, role, droz::kit::groupeParDefaut (role), p.son != nullptr ? *p.son : *sonsPour (m).front(), laCase);
    }
    const auto m = c.p.modele();
    poserSur (piste, p, c.p.fil.trouver (p.cle) >= 0);
    c.dire (p.nom + fr (" posé sur ") + fr (droz::kit::info (m.r.pistes[(size_t) piste].son).nom) + fr (". Ctrl + Z revient."));
}

bool PageBiblio::porter (const Passage& p, const juce::MouseEvent& e, bool lache, const PluginProcessor::Avant* avantPromenade)
{
    repaint (cadrePorte());
    ouPorte = e.getEventRelativeTo (this).getPosition();
    const int k = pistes.isVisible() ? pistes.caseSous (pistes.getLocalPoint (this, ouPorte)) : -1;
    porte = lache ? juce::String() : p.nom;
    pistes.viser (lache ? -1 : k);
    repaint (cadrePorte());
    if (! lache || k < 0)
        return false;
    if (avantPromenade != nullptr && c.p.modele().cases()[(size_t) k] != avantPromenade->piste)
    {
        attente = {};
        c.p.rendre (*avantPromenade);
    }
    deposer (k, p);
    return true;
}

void PageBiblio::paintOverChildren (juce::Graphics& g)
{
    if (porte.isEmpty())
        return;
    const auto r = cadrePorte().toFloat().reduced (1.0f);
    g.setColour (couleurs::background);
    g.fillRoundedRectangle (r, droz::ui::metrics::corner);
    g.setColour (couleurs::accent);
    g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.5f);
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (porte, r.reduced (8.0f, 0.0f), juce::Justification::centredLeft, true);
}

bool PageBiblio::estFavori (const Passage& p) const
{
    if (p.preset.id.empty())
        return c.p.dossiers->favori (p.cle);
    const auto i = std::find_if (presets.begin(), presets.end(), [&p] (const auto& q) { return q.id == p.preset.id; });
    return i != presets.end() ? i->etoiles > 0 : p.preset.etoiles > 0;
}

void PageBiblio::aimer (const Passage& p)
{
    if (p.preset.id.empty())
        return c.aimer (p.cle, p.nom); // tic refait la liste
    const bool oui = ! estFavori (p);
    if (! oui)
        for (const auto& q : presets)
            if (q.id == p.preset.id)
                etoilesAvant[q.id] = q.etoiles;
    const auto ancienne = etoilesAvant.find (p.preset.id);
    droz::biblio::noter (p.preset.id, ! oui ? 0 : ancienne != etoilesAvant.end() ? std::max (1, ancienne->second) : 1);
    c.dire (fr (oui ? "Ajouté aux favoris : " : "Retiré des favoris : ") + p.nom);
    relirePresets();
    bandeFil.repaint();
}

bool PageBiblio::touche (const juce::KeyPress& k)
{
    if (! sons || k.getModifiers().isAnyModifierKeyDown())
        return false;
    auto& f = c.p.fil;
    const int sens = k.isKeyCode (juce::KeyPress::leftKey) ? 1 : k.isKeyCode (juce::KeyPress::rightKey) ? -1 : 0;
    const auto lettre = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (sens != 0)
    {
        const int i = f.ici() < 0 ? 0 : f.ici() + sens;
        if (i >= 0 && i < (int) f.tous().size())
        {
            const Passage q = f.tous()[(size_t) i];
            f.aller (i); // meme si le fichier manque : on peut le depasser
            poserSur (c.piste, q, true);
        }
    }
    else if (const auto* q = f.ici() >= 0 ? &f.tous()[(size_t) f.ici()] : nullptr; lettre == 'f' && q != nullptr && ! q->preset.id.empty() && c.cleDuSon (c.piste).isEmpty() && c.m.nom (c.piste) == q->nom)
        aimer (Passage (*q));
    else if (lettre == 'f')
        c.aimer (c.cleDuSon (c.piste), c.m.nom (c.piste));
    else if (lettre == 'e' && f.ici() >= 0)
        f.epingler (f.ici());
    else
        return false;
    return true;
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

void PageBiblio::rafraichir()
{
    // Le son d'une piste a change : seulement ce qui le montre
    repeindreHaut();
    if (carte.isVisible()) carte.repaint();
    if (vue.isVisible())   liste.repaint();
    pistes.repaint();
}

void PageBiblio::tic()
{
    chargeur.livrer();
    if (carte.isVisible())
        carte.tic();
    if (const auto v = c.p.dossiers->version.load(); v != versionVue)
        filtrer();
    else if (c.p.dossiers->enCours.load())
        repaint (rTitreDossiers);
    if (sons)
    {
        pistes.tic();
        bandeFil.tic();
        if (filVu != c.p.fil.version())
        {
            filVu = c.p.fil.version();
            if (carte.isVisible())
                carte.repaint();
        }
    }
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
    bFavoris.setBounds ((sons ? bProches.getX() : w - 230 - 12) - 6 - 84, 0, 84, 28);
    const int bas = sons ? hautPistes + hautFil + 16 : 0;
    pistes.setBounds (240, h - hautPistes, w - 240, hautPistes);
    bandeFil.setBounds (240, h - hautPistes - 8 - hautFil, w - 240, hautFil);
    carte.setBounds (240, 38, w - 240, h - 38 - bas);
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
    vue.setBounds (240, 38, w - 240, h - 38 - bas);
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
    g.drawText (t, 452, 0, bFavoris.getX() - 460, 28, juce::Justification::centredLeft, true);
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
        if (it.aime || i == survol)
            dessinerEtoile (g, etoile (i).toFloat().reduced (4.0f), it.aime, it.aime ? couleurs::accent : couleurs::dim);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (it.nom, r.getX() + 12, r.getY() + 7, r.getWidth() - (it.son != nullptr || it.ech != nullptr ? 128 : 44), 18, juce::Justification::centredLeft, true);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (11.0f));
        const auto e = it.etiquettes.replace (",", fr (" · ")) + (it.energie > 0 ? fr (" · intensité ") + juce::String (it.energie) : juce::String());
        if (it.kit != nullptr)
        {
            g.drawText (e, r.getX() + 12, r.getY() + 25, r.getWidth() - 24, 16, juce::Justification::centredLeft, true);
            int k = 0;
            static constexpr int groupes[] = { 0, 1, 2, 4 };
            const int l = (r.getWidth() - 24 - 24) / 4;
            for (int p : { 0, 2, 4, 10 })
            {
                if (it.kit->sons[p] != nullptr && b.c.ondeConnue (it.kit->sons[p]))
                    dessinerOnde (g, juce::Rectangle<int> (r.getX() + 12 + k * (l + 8), r.getY() + 45, l, 32).toFloat(), b.c.ondeSon (it.kit->sons[p]), droz::reperes::son (groupes[k]));
                ++k;
            }
        }
        else
        {
            g.drawText (e, r.getX() + 12, r.getY() + 26, r.getWidth() - (it.son != nullptr || it.ech != nullptr ? 128 : 24), 28, juce::Justification::topLeft, true);
            if (it.ech != nullptr)
            {
                Onde o;
                for (size_t k = 0; k + 1 < it.ech->onde.size(); k += 2)
                {
                    o.bas.push_back ((float) it.ech->onde[k] / 127.0f);
                    o.haut.push_back ((float) it.ech->onde[k + 1] / 127.0f);
                }
                dessinerOnde (g, juce::Rectangle<int> (r.getRight() - 112, r.getY() + 12, 82, 34).toFloat(), o, couleurGroupe (b.c.m.r, b.c.laPiste().groupe));
            }
            if (it.son != nullptr && b.c.ondeConnue (it.son->id))
                dessinerOnde (g, juce::Rectangle<int> (r.getRight() - 112, r.getY() + 12, 82, 34).toFloat(), b.c.ondeSon (it.son->id), couleurGroupe (b.c.m.r, b.c.laPiste().groupe));
        }
    }
}

void PageBiblio::Liste::mouseDown (const juce::MouseEvent& e)
{
    const int i = sous (e.getPosition());
    tenu = b.sons && i >= 0 && ! e.mods.isPopupMenu() ? passageDe (b.items[(size_t) i]) : Passage();
    glisse = false;
}

void PageBiblio::Liste::mouseDrag (const juce::MouseEvent& e)
{
    if (tenu.vide() || (! glisse && e.getDistanceFromDragStart() < 6))
        return;
    glisse = true;
    b.porter (tenu, e, false);
}

void PageBiblio::Liste::mouseUp (const juce::MouseEvent& e)
{
    if (std::exchange (glisse, false))
    {
        b.porter (std::exchange (tenu, {}), e, true);
        return;
    }
    const int i = sous (e.getPosition());
    if (i < 0 || ! e.mouseWasClicked())
        return;
    const auto it = b.items[(size_t) i]; // copie : charger peut refaire la liste
    if (! e.mods.isPopupMenu())
    {
        if (! etoile (i).contains (e.getPosition()))
            b.charger (it);
        else if (it.kit != nullptr)
            b.c.aimer (it.cle, it.nom);
        else
            b.aimer (passageDe (it));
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
void PageBiblio::Filtres::placer()
{
    titres.clear();
    puces.clear();
    int x = 12, y = 10;
    bool plie = false;
    const int droite = getWidth() - 10;
    auto titre = [&] (const juce::String& t, int sorte) {
        if (! titres.empty())
            y += plie ? 4 : 34;
        plie = b.sons && plies.count (sorte) != 0;
        titres.push_back ({ t, sorte, y });
        y += 20;
        x = 12;
    };
    auto puce = [&] (const juce::String& texte, const juce::String& valeur, int sorte) {
        const int l = juce::GlyphArrangement::getStringWidthInt (droz::ui::body (12.0f), texte) + 14;
        if (! plie && x + l > droite)
        {
            x = 12;
            y += 27;
        }
        puces.push_back ({ texte, valeur, sorte, plie ? juce::Rectangle<int>() : juce::Rectangle<int> (x, y, l, 23) });
        x += l + 5;
    };
    if (b.sons)
    {
        titre ("Famille", 0);
        for (int i = 0; i < nbMachines; ++i)
            puce (fr (info ((Machine) i).nom), info ((Machine) i).id, 0);
    }
    titre ("Style", 3);
    for (const auto& s : styles::noms())
        puce (s, s, 3);
    titre (fr ("Caractère"), 1);
    for (const char* t : caracteres)
        puce (fr (t), fr (t), 1);
    if (! b.sons)
    {
        titre (fr ("Intensité"), 2);
        for (int i = 1; i <= 5; ++i)
            puce (juce::String (i), juce::String (i), 2);
    }
    fin = y + (plie ? 0 : 23);
    repaint();
}

bool PageBiblio::Filtres::allumee (const Puce& p) const
{
    if (p.sorte == 3)
        return (b.voulus & styles::duNom (p.valeur)) != 0;
    return (p.sorte == 0 ? b.familles : p.sorte == 1 ? b.tags : b.energies).count (p.valeur) != 0;
}

void PageBiblio::Filtres::paint (juce::Graphics& g)
{
    for (const auto& t : titres)
    {
        int allumees = 0;
        for (const auto& p : puces)
            allumees += p.sorte == t.sorte && allumee (p) ? 1 : 0;
        float x = 12.0f;
        g.setColour (couleurs::dim);
        if (b.sons) // la section s'ouvre et se ferme
        {
            const auto c = juce::Point<float> (x + 4.0f, (float) t.y + 7.0f);
            juce::Path p;
            if (plies.count (t.sorte) == 0) p.addTriangle (c.x - 4.0f, c.y - 2.5f, c.x + 4.0f, c.y - 2.5f, c.x, c.y + 3.0f);
            else                            p.addTriangle (c.x - 2.5f, c.y - 4.0f, c.x - 2.5f, c.y + 4.0f, c.x + 3.0f, c.y);
            g.fillPath (p);
            x += 14.0f;
        }
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (t.texte), (int) x, t.y, 150, 14, juce::Justification::centredLeft);
        if (allumees > 0)
        {
            g.setColour (couleurs::accent);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (juce::String (allumees), getWidth() - 40, t.y, 28, 14, juce::Justification::centredRight);
        }
    }
    g.setFont (droz::ui::body (12.0f));
    for (const auto& p : puces)
    {
        if (p.r.isEmpty())
            continue;
        const bool on = allumee (p);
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
            if (p.sorte == 3)
                b.voulus ^= styles::duNom (p.valeur);
            else
            {
                auto& jeu = p.sorte == 0 ? b.familles : p.sorte == 1 ? b.tags : b.energies;
                if (jeu.erase (p.valeur) == 0)
                    jeu.insert (p.valeur);
            }
            b.filtrer();
            return;
        }
    for (const auto& t : titres)
        if (b.sons && juce::Rectangle<int> (0, t.y - 4, getWidth(), 22).contains (e.getPosition()))
        {
            if (plies.erase (t.sorte) == 0)
                plies.insert (t.sorte);
            b.resized();
            b.repaint();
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
