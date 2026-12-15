#include "PluginEditor.h"

namespace
{
using Pad = droz::ui::PadDerive;

/** Comment le pad dessine chaque quartier : le motif de fond de son effet, ce qu'il fait a l'image, son rang dans la
    chaine (celle du son : par famille d'effet, puis dans l'ordre du pad). */
std::vector<Pad::Zone> zonesDuPad (const derive::Config& cfg)
{
    using M = Pad::Motif;
    using E = Pad::Effet;
    struct Dessin { M motif; E effet; };
    const Dessin dessins[derive::nZones] = {
        { M::rayons, E::stretchVertical },   // Stretch
        { M::damier, E::gate },              // Gate
        { M::cercles, E::filtre },           // Filtre
        { M::tunnel, E::delai },             // Delai
        { M::tapis, E::stutterMosaique },    // Stutter
        { M::trame, E::crush },              // Crush
        { M::moire, E::gate },               // Gate 3
        { M::arcs, E::stretchHorizontal },   // Stretch 2
        { M::scie, E::disto },               // Disto
        { M::anneaux, E::gate },             // Gate 2
        { M::spirale, E::filtreDisto },      // Filtre + Disto
        { M::triangle, E::stutterBandes },   // Stutter 2
    };
    std::vector<Pad::Zone> z;
    for (int i = 0; i < cfg.n; ++i)
    {
        const int e = cfg.zone[(size_t) i];
        z.push_back ({ juce::String::fromUTF8 (derive::zones()[(size_t) e].nom), dessins[e].motif, dessins[e].effet,
                       (float) derive::angleQuartier (i, cfg.n), derive::rangChaine (e) * derive::maxQuartiers + i });
    }
    return z;
}

juce::String divNom (double d)
{
    struct N { double v; const char* t; };
    static const N noms[] = { { 4, "1/1" }, { 2, "1/2" }, { 1, "1/4" }, { 0.5, "1/8" }, { 0.25, "1/16" }, { 0.125, "1/32" },
                              { 0.0625, "1/64" }, { 1.0 / 3, "1/8T" }, { 1.0 / 6, "1/16T" } };
    for (const auto& n : noms)
        if (std::abs (d - n.v) < 1e-9) return n.t;
    return juce::String (d, 3);
}
juce::String hz (double v) { return v >= 1000 ? juce::String (v / 1000, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; }
juce::String signe (double v, const char* unite)
{
    if (std::abs (v) < 0.05) v = 0.0; // pas de "-0.0"
    return (v > 0 ? "+" : "") + juce::String (v, 1) + unite;
}
juce::String pc (double v) { return juce::String (juce::roundToInt (v * 100)) + " %"; }

/** Ce que fait la zone en ce moment, en mots (comme dans le prototype). */
juce::String decrire (int z, const derive::Reglages& s)
{
    using derive::Type;
    switch (derive::zones()[(size_t) z].type)
    {
        case Type::stretch: return divNom (s.rate) + ", grain " + hz (s.grain);
        case Type::gate:
        {
            static const char* motifs[] = { "Hasard", "7 sur 16", "R\xc3\xa9gulier", "5 sur 8", "3 sur 8" };
            int i = 0;
            for (int j = 0; j < 5; ++j) if (derive::MOTIF_CODE[j] == s.motif) i = j;
            return divNom (s.division) + ", " + juce::String::fromUTF8 (motifs[i]) + (s.motif == 0 ? ", " + pc (s.duree) : juce::String());
        }
        case Type::stutter: return divNom (s.tranche) + ", " + signe (s.hauteur, " dt") + (s.jeu < 1 ? ", joue " + pc (s.jeu) : juce::String());
        case Type::filtre: return juce::String (s.forme < -0.33 ? "passe-bas" : s.forme > 0.33 ? "passe-haut" : "passe-bande") + juce::String::fromUTF8 (", fermé ") + pc (s.ferme);
        case Type::disto:
        {
            static const char* formes[] = { "Douce", "Asym\xc3\xa9trique", "Repli" };
            return juce::String::fromUTF8 (formes[juce::jmin (2, (int) std::floor (s.caractere * 3))]) + ", " + signe (s.drive, " dB");
        }
        case Type::filtredisto: return hz (s.coupure) + ", " + signe (s.drive, " dB");
        case Type::crush: return juce::String (s.bits, 1) + " bits, " + hz (s.rateCrush);
        case Type::gatelibre: return (s.hz < 10 ? juce::String (s.hz, 1) : juce::String (juce::roundToInt (s.hz))) + juce::String::fromUTF8 (" Hz, dérive ") + pc (s.derive);
        case Type::delai:
            return (s.temps < 10 ? juce::String (s.temps, 1) : juce::String (juce::roundToInt (s.temps))) + " ms"
                   + (s.temps < 25 ? " (" + hz (1000 / s.temps) + ")" : juce::String()) + ", feedback " + pc (s.feedback);
    }
    return {};
}
} // namespace

//==============================================================================
juce::Rectangle<float> ListeQuartiers::bouton (int i, int rang) const
{
    return { (float) getWidth() - 18.0f * (float) (rang + 1), (float) i * hauteurLigne(), 18.0f, 16.0f };
}

ListeQuartiers::Touche ListeQuartiers::toucher (juce::Point<float> p) const
{
    const int i = (int) std::floor (p.y / hauteurLigne());
    if (i < 0 || i >= cfg.n || p.x < 0 || p.x > (float) getWidth()) return {};
    if (bouton (i, 0).contains (p)) return { Cible::supprimer, i };
    if (bouton (i, 1).contains (p)) return { Cible::dupliquer, i };
    return { Cible::ligne, i };
}

int ListeQuartiers::place (float y) const
{
    return juce::jlimit (0, cfg.n, juce::roundToInt (y / hauteurLigne()));
}

void ListeQuartiers::paint (juce::Graphics& g)
{
    namespace c = droz::ui::colours;
    const float h = hauteurLigne();
    const bool compact = h < 31.0f; // peu de place : pas de ligne de description
    for (int i = 0; i < cfg.n; ++i)
    {
        const int e = cfg.zone[(size_t) i];
        auto r = juce::Rectangle<float> (0, (float) i * h, (float) getWidth(), h);
        const bool actif = k[(size_t) i] >= 0.01f;
        if (glisse && appui.i == i)
        {
            g.setColour (c::line.withAlpha (0.5f));
            g.fillRect (r);
        }
        auto haut = r.removeFromTop (16);
        g.setColour (actif ? c::accent : c::line);
        g.fillEllipse (haut.getX() + 1, haut.getCentreY() - 4, 8, 8);
        g.setColour (c::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (juce::String::fromUTF8 (derive::zones()[(size_t) e].nom), haut.withTrimmedLeft (18).withTrimmedRight (76),
                    juce::Justification::centredLeft, true);
        g.setColour (c::dim);
        g.drawText (juce::String (juce::roundToInt (k[(size_t) i] * 100)), haut.withTrimmedRight (40).removeFromRight (36),
                    juce::Justification::centredRight, false);
        // + et x : plus visibles sous la souris, eteints quand l'action est impossible
        const bool peutDupliquer = cfg.place (derive::zones()[(size_t) e].type), peutSupprimer = cfg.n > 1;
        for (int rang = 0; rang < 2; ++rang)
        {
            const bool possible = rang == 0 ? peutSupprimer : peutDupliquer;
            const bool dessus = survol.i == i && survol.cible == (rang == 0 ? Cible::supprimer : Cible::dupliquer);
            g.setColour (! possible ? c::line : dessus ? c::accent : c::dim);
            g.setFont (droz::ui::body (15.0f));
            g.drawText (rang == 0 ? juce::String::fromUTF8 ("×") : juce::String ("+"), bouton (i, rang), juce::Justification::centred, false);
        }
        auto bas = r.withTrimmedLeft (18);
        if (! compact)
        {
            g.setFont (droz::ui::body (11.0f));
            g.setColour (c::dim.withMultipliedAlpha (actif ? 1.0f : 0.45f));
            g.drawText (textes[(size_t) i], bas.removeFromTop (13), juce::Justification::centredLeft, true);
        }
        else
            bas.removeFromTop (2);
        const auto barre = bas.removeFromTop (2);
        g.setColour (c::line);
        g.fillRect (barre);
        g.setColour (c::accent);
        g.fillRect (barre.withWidth (barre.getWidth() * juce::jlimit (0.0f, 1.0f, k[(size_t) i])));
    }
    // ou tombera la ligne glissee
    if (glisse && vers >= 0 && vers != appui.i && vers != appui.i + 1)
    {
        g.setColour (c::accent);
        g.fillRect (0.0f, juce::jlimit (0.0f, (float) getHeight() - 2.0f, (float) vers * h - 1.0f), (float) getWidth(), 2.0f);
    }
}

void ListeQuartiers::mouseMove (const juce::MouseEvent& e)
{
    const auto t = toucher (e.position);
    if (t.cible != survol.cible || t.i != survol.i)
    {
        survol = t;
        setMouseCursor (t.cible == Cible::ligne ? juce::MouseCursor::DraggingHandCursor
                        : t.cible == Cible::rien ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
        repaint();
    }
}

void ListeQuartiers::mouseExit (const juce::MouseEvent&)
{
    survol = {};
    repaint();
}

void ListeQuartiers::mouseDown (const juce::MouseEvent& e)
{
    appui = toucher (e.position);
    glisse = false;
    vers = -1;
}

void ListeQuartiers::mouseDrag (const juce::MouseEvent& e)
{
    if (appui.cible != Cible::ligne || cfg.n < 2) return;
    if (! glisse && e.getDistanceFromDragStart() < 4) return;
    glisse = true;
    vers = place (e.position.y);
    repaint();
}

void ListeQuartiers::mouseUp (const juce::MouseEvent& e)
{
    auto c = cfg;
    const auto t = toucher (e.position);
    if (glisse)
    {
        // deplacer la ligne appui.i juste avant la ligne vers
        int dest = vers > appui.i ? vers - 1 : vers;
        if (dest >= 0 && dest != appui.i)
        {
            const auto z = c.zone[(size_t) appui.i];
            if (dest > appui.i)
                for (int i = appui.i; i < dest; ++i) c.zone[(size_t) i] = c.zone[(size_t) i + 1];
            else
                for (int i = appui.i; i > dest; --i) c.zone[(size_t) i] = c.zone[(size_t) i - 1];
            c.zone[(size_t) dest] = z;
        }
    }
    else if (t.i == appui.i && t.cible == appui.cible && t.i >= 0)
    {
        if (t.cible == Cible::supprimer && c.n > 1)
        {
            for (int i = t.i; i < c.n - 1; ++i) c.zone[(size_t) i] = c.zone[(size_t) i + 1];
            --c.n;
        }
        else if (t.cible == Cible::dupliquer && c.place (derive::zones()[(size_t) c.zone[(size_t) t.i]].type))
        {
            for (int i = c.n; i > t.i + 1; --i) c.zone[(size_t) i] = c.zone[(size_t) i - 1];
            c.zone[(size_t) t.i + 1] = c.zone[(size_t) t.i];
            ++c.n;
        }
    }
    glisse = false;
    vers = -1;
    appui = {};
    repaint();
    if (c != cfg && changer) changer (c);
}

juce::String ListeQuartiers::getTooltip()
{
    const auto t = toucher (getMouseXYRelative().toFloat());
    if (t.i < 0) return {};
    const auto type = derive::zones()[(size_t) cfg.zone[(size_t) t.i]].type;
    switch (t.cible)
    {
        case Cible::supprimer:
            return cfg.n > 1 ? juce::String::fromUTF8 ("Supprimer ce quartier : ses voisins s'élargissent.")
                             : juce::String::fromUTF8 ("Il faut garder au moins un quartier.");
        case Cible::dupliquer:
            if (cfg.n >= derive::maxQuartiers) return juce::String::fromUTF8 ("16 quartiers au plus.");
            if (! cfg.place (type)) return juce::String::fromUTF8 ("4 Stretch et 4 Stutter au plus (ils gardent du son en mémoire).");
            return juce::String::fromUTF8 ("Dupliquer ce quartier : la copie se place juste après, dans le sens des aiguilles d'une montre.");
        case Cible::ligne:
            return juce::String::fromUTF8 ("Glisser pour changer l'ordre des quartiers autour du pad (du haut, dans le sens des aiguilles d'une montre). Les voisins se mélangent.");
        case Cible::rien: break;
    }
    return {};
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      maintienAttachment (p.apvts, "maintien", maintien),
      retourAttachment (p.apvts, "retour", retour.slider),
      mixAttachment (p.apvts, "mix", mix.slider),
      sortieAttachment (p.apvts, "sortie", sortie.slider),
      fonduAttachment (p.apvts, "fondu", fondu.slider)
{
    paramX = p.apvts.getParameter ("x");
    paramY = p.apvts.getParameter ("y");

    maintien.setClickingTogglesState (true);
    maintien.setTooltip (juce::String::fromUTF8 ("Allumé : le point reste où on le lâche. Éteint : il revient au centre (son propre)."));

    liste.changer = [this] (const derive::Config& c) { processor.setConfig (c); };
    ajouter.setTooltip (juce::String::fromUTF8 ("Ajouter un quartier à la fin (juste avant le haut du pad)."));
    ajouter.onClick = [this] { menuAjouter(); };
    usine.setTooltip (juce::String::fromUTF8 ("Revenir aux 12 quartiers d'origine, dans l'ordre d'origine."));
    usine.onClick = [this] { processor.setConfig (derive::Config::usine()); };

    cfg = processor.getConfig();
    versionVue = processor.versionConfig.load();
    construirePad();
    addAndMakeVisible (liste);
    addAndMakeVisible (ajouter);
    addAndMakeVisible (usine);
    addAndMakeVisible (maintien);
    addAndMakeVisible (retour);
    addAndMakeVisible (mix);
    addAndMakeVisible (sortie);
    addAndMakeVisible (fondu);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (760, 560, 1600, 1200);
    setSize (width, height);
    ready = true;
    startTimerHz (30);
}

void PluginEditor::construirePad()
{
    const auto bornes = pad != nullptr ? pad->getBounds() : juce::Rectangle<int>();
    if (pad != nullptr)
    {
        if (appui) { appui = false; finGeste(); }
        removeChildComponent (pad.get());
    }
    pad = std::make_unique<Pad> (zonesDuPad (cfg));
    pad->setTooltip (juce::String::fromUTF8 ("Promène le point : le centre est propre ; en t'éloignant l'effet entre puis devient extrême, en tournant tu balaies son autre réglage. Double-clic : retour au centre."));
    pad->lire = [this] (Pad::Etat& e) { lireEtat (e); };
    pad->surAppui = [this] { appui = true; retourEnCours = false; debutGeste(); };
    pad->surPoint = [this] (float x, float y) { placer (x, y); };
    pad->surLacher = [this]
    {
        appui = false;
        if (processor.apvts.getRawParameterValue ("maintien")->load() < 0.5f)
        {
            retourEnCours = true;
            retourDebut = juce::Time::getMillisecondCounterHiRes();
            retourX0 = paramX->convertFrom0to1 (paramX->getValue());
            retourY0 = paramY->convertFrom0to1 (paramY->getValue());
        }
        else
            finGeste();
    };
    pad->surDoubleClic = [this]
    {
        retourEnCours = false;
        debutGeste();
        placer (0.5f, 0.5f);
        finGeste();
    };
    addAndMakeVisible (*pad);
    pad->setBounds (bornes);
    liste.cfg = cfg;
    liste.k.fill (0.0f);
    ajouter.setEnabled (cfg.n < derive::maxQuartiers);
    liste.repaint();
}

void PluginEditor::menuAjouter()
{
    juce::PopupMenu menu;
    for (int z = 0; z < derive::nZones; ++z)
        menu.addItem (z + 1, juce::String::fromUTF8 (derive::zones()[(size_t) z].nom), cfg.place (derive::zones()[(size_t) z].type));
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ajouter),
                        [safe = juce::Component::SafePointer<PluginEditor> (this)] (int r)
                        {
                            if (safe == nullptr || r <= 0) return;
                            auto c = safe->cfg;
                            if (! c.place (derive::zones()[(size_t) r - 1].type)) return;
                            c.zone[(size_t) c.n++] = (int8_t) (r - 1);
                            safe->processor.setConfig (c);
                        });
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    if (geste) finGeste();
    setLookAndFeel (nullptr);
}

void PluginEditor::debutGeste()
{
    if (geste) return;
    geste = true;
    paramX->beginChangeGesture();
    paramY->beginChangeGesture();
}

void PluginEditor::finGeste()
{
    if (! geste) return;
    geste = false;
    paramX->endChangeGesture();
    paramY->endChangeGesture();
}

void PluginEditor::placer (float x, float y)
{
    paramX->setValueNotifyingHost (paramX->convertTo0to1 (x));
    paramY->setValueNotifyingHost (paramY->convertTo0to1 (y));
}

void PluginEditor::lireEtat (Pad::Etat& e)
{
    e.x = paramX->convertFrom0to1 (paramX->getValue());
    e.y = paramY->convertFrom0to1 (paramY->getValue());
    std::array<float, derive::maxQuartiers> kPoint {}, u {};
    const double b = derive::carte (e.x, e.y, cfg.n, processor.apvts.getRawParameterValue ("fondu")->load(), kPoint, &u);
    const bool joue = processor.sonPresent.load();
    e.noires = processor.noires.load();
    e.k.fill (0.0f);
    for (int i = 0; i < cfg.n; ++i)
    {
        const int z = cfg.zone[(size_t) i];
        e.k[(size_t) i] = processor.dosages[(size_t) i].load();
        const auto s = derive::reglages (z, u[(size_t) i], b);
        auto& p = e.p[(size_t) i];
        switch (derive::zones()[(size_t) z].type)
        {
            case derive::Type::stutter: p = { (float) s.tranche, (float) s.hauteur, (float) s.jeu, (float) s.chute }; break;
            case derive::Type::stretch: p = { (float) s.rate, (float) s.grain, 0, 0 }; break;
            case derive::Type::filtre: p = { (float) s.forme, (float) s.ferme, (float) s.reso, 0 }; break;
            case derive::Type::disto: p = { (float) s.drive, (float) s.caractere, 0, 0 }; break;
            case derive::Type::filtredisto: p = { (float) s.coupure, (float) s.drive, 0, 0 }; break;
            case derive::Type::delai: p = { (float) s.temps, (float) s.feedback, 0, 0 }; break;
            case derive::Type::crush: p = { (float) s.bits, (float) s.rateCrush, 0, 0 }; break;
            case derive::Type::gate:
            {
                const double pos = e.noires / s.division;
                const auto step = (int64_t) std::floor (pos);
                p = { (derive::Gate::stepOn (s.motif, step) && pos - (double) step < s.duree) ? 1.0f : 0.0f, 0, 0, 0 };
                break;
            }
            case derive::Type::gatelibre:
            {
                // la Gate 3 est a 100 % des 17 % de dosage : l'image s'eteint aussi fort que le son
                const float k = e.k[(size_t) i], w = (float) derive::smooth01 (k * 6.0f);
                const float ferme = w * (1.0f - processor.ouvertures[(size_t) i].load());
                p = { k > 1.0e-3f ? juce::jlimit (0.0f, 1.0f, 1.0f - ferme / k) : 1.0f, 0, 0, 0 };
                break;
            }
        }
        liste.textes[(size_t) i] = decrire (z, s);
    }
    std::copy_n (e.k.begin(), derive::maxQuartiers, liste.k.begin());
    e.onde = joue;
    if (joue)
    {
        std::array<float, PluginProcessor::tailleOnde> o {};
        processor.lireOnde (o);
        for (int i = 0; i < Pad::tailleOnde; ++i)
            e.echantillons[(size_t) i] = o[(size_t) (i * PluginProcessor::tailleOnde / Pad::tailleOnde)];
    }
}

void PluginEditor::timerCallback()
{
    // quartiers changes (par la liste, Usine, ou un projet recharge) : on refait le pad
    if (const int v = processor.versionConfig.load(); v != versionVue)
    {
        versionVue = v;
        const auto c = processor.getConfig();
        if (c != cfg)
        {
            cfg = c;
            construirePad();
        }
    }
    // retour au centre quand Maintien est eteint (courbe douce, comme le prototype)
    if (retourEnCours && ! appui)
    {
        const float duree = juce::jmax (1.0f, processor.apvts.getRawParameterValue ("retour")->load());
        const float u = juce::jmin (1.0f, (float) (juce::Time::getMillisecondCounterHiRes() - retourDebut) / duree);
        const float e = 1.0f - std::pow (1.0f - u, 3.0f);
        placer (retourX0 + (0.5f - retourX0) * e, retourY0 + (0.5f - retourY0) * e);
        if (u >= 1.0f)
        {
            retourEnCours = false;
            finGeste();
        }
    }
    // le cote suit les gates, plus legerement que le pad
    const float o = 0.45f + 0.55f * pad->ouvertureGlobale();
    if (std::abs (o - ouvertAffiche) > 0.01f)
    {
        ouvertAffiche = o;
        liste.setAlpha (o);
    }
    liste.repaint();
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Derive", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, juce::String::fromUTF8 (
        "Centre : son propre. En t'éloignant du centre, l'effet entre puis devient extrême. En tournant dans une zone, tu balaies son autre réglage. Double-clic : valeur par défaut."));
    droz::ui::drawPanel (g, cadreFacade, juce::String::fromUTF8 ("Façade"));
    droz::ui::drawPanel (g, cadreListe, "Quartiers");
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    namespace m = droz::ui::metrics;
    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    auto cote = area.removeFromRight (4 * m::knobWidth + 5 * m::gap);
    area.removeFromRight (m::margin);
    const int c = juce::jmin (area.getWidth(), area.getHeight());
    pad->setBounds (area.withSizeKeepingCentre (c, c));

    cadreFacade = cote.removeFromTop (14 + 4 + m::row + 8 + m::knobHeight + 2 * m::gap);
    cote.removeFromTop (m::gap);
    cadreListe = cote;

    auto f = cadreFacade.reduced (m::gap);
    f.removeFromTop (18);
    maintien.setBounds (f.removeFromTop (m::row).withWidth (120));
    f.removeFromTop (8);
    auto knobs = f.removeFromTop (m::knobHeight);
    for (auto* k : { &retour, &mix, &sortie, &fondu })
    {
        k->setBounds (knobs.removeFromLeft (m::knobWidth));
        knobs.removeFromLeft (m::gap);
    }

    auto l = cadreListe.reduced (m::gap);
    // Ajouter et Usine sur la ligne du titre du cadre : la liste garde toute la hauteur
    auto boutons = l.removeFromTop (m::row).translated (0, -4);
    usine.setBounds (boutons.removeFromRight (76));
    boutons.removeFromRight (8);
    ajouter.setBounds (boutons.removeFromRight (88));
    l.removeFromTop (4);
    liste.setBounds (l);
}
