#include "PluginEditor.h"

namespace colours = droz::ui::colours;
namespace metrics = droz::ui::metrics;

namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

constexpr int W = PluginProcessor::baseWidth, H = PluginProcessor::baseHeight;
constexpr int gaucheX = 16, gaucheW = 760;
constexpr int droiteX = 792, droiteW = 312;
const juce::Rectangle<int> zoneSequence { gaucheX, 92, gaucheW, 82 };
const juce::Rectangle<int> zoneGrille { gaucheX, 216, gaucheW, 386 };
const juce::Rectangle<int> zoneMutation { droiteX, 92, droiteW, 232 };
const juce::Rectangle<int> zoneMemoires { droiteX, 336, droiteW, 240 };
const juce::Rectangle<int> zoneJeu { droiteX, 588, droiteW, 104 };
const juce::Rectangle<int> zoneSortie { droiteX, 704, droiteW, 160 };
constexpr int barreY = 184; // annuler, retablir, copier, effacer, suivre

/** Couleur du groupe d'une piste (un repere a cote du nom, jamais en fond). */
juce::Colour couleurGroupe (int v)
{
    return v < 4 ? colours::track (6) : (v < 8 ? colours::track (3) : colours::track (2));
}

void cadre (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& titre)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r.toFloat(), metrics::corner);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (titre), r.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft, false);
}
} // namespace

//==============================================================================
juce::Rectangle<int> Grille::ligne (juce::Rectangle<int> zone, int v)
{
    const int groupe = v < 4 ? 0 : (v < 8 ? 1 : 2);
    const int y = zone.getY() + espaceGroupe + v * hauteurLigne + groupe * espaceGroupe;
    return { zone.getX(), y, zone.getWidth(), hauteurLigne };
}

void Grille::calculer()
{
    vu = processor.reglages();
    versionVue = processor.versionEditionsUI();
    dds::generer (vu, a, b, &processor.editions());
    kit = dds::kitDu (dds::styleDuRang (vu.style));
    aCalculer = false;
}

int Grille::mesureVue() const
{
    const bool joue = processor.hostPlaying.load();
    const int mj = processor.mesureJouee.load();
    const int bar = (suivre && joue && mj >= 0) ? mj : mesureAffichee;
    return ((bar % 4) + 4) % 4;
}

int Grille::partieVue() const
{
    return dds::partieDe (processor.reglages().forme, mesureVue()) == 'B' ? 1 : 0;
}

juce::Rectangle<float> Grille::rectCase (juce::Rectangle<int> zone, int v, int s) const
{
    const auto l = ligne (zone, v);
    const int x0 = zone.getX() + largeurNoms, largeur = zone.getRight() - 8 - x0;
    const float pasW = (largeur - 3 * 6.0f) / 16.0f;
    const float x = x0 + s * pasW + (s / 4) * 6.0f;
    return { x + 1.0f, l.getY() + 2.0f, pasW - 2.0f, l.getHeight() - 4.0f };
}

bool Grille::caseSous (juce::Point<int> p, int& v, int& s) const
{
    const auto zone = getLocalBounds().reduced (1);
    for (int vv = 0; vv < dds::nbPistes; ++vv)
    {
        const auto l = ligne (zone, vv);
        if (p.y < l.getY() || p.y >= l.getBottom())
            continue;
        for (int ss = 0; ss < 16; ++ss)
        {
            const auto c = rectCase (zone, vv, ss).expanded (1.5f, 2.0f);
            if (c.contains (p.toFloat()))
            {
                v = vv;
                s = ss;
                return true;
            }
        }
    }
    return false;
}

void Grille::mouseDown (const juce::MouseEvent& e)
{
    if (auto* parent = getParentComponent())
        parent->grabKeyboardFocus();
    geste = Geste::aucun;
    int v = -1, s = -1;
    if (! caseSous (e.getPosition(), v, s))
        return;
    if (processor.verrouillee (v))
        return; // piste verrouillee : on ne l'ecrit pas (ouvrir le cadenas d'abord)

    // on fige la mesure regardee : la grille ne saute plus pendant qu'on ecrit
    mesureAffichee = mesureVue();
    suivre = false;
    if (surEdition)
        surEdition();
    calculer();
    partieGeste = partieVue();
    gv = v;
    gs = s;
    bouge = false;
    proba = e.mods.isShiftDown();
    std::fill (std::begin (visite), std::end (visite), false);
    visite[s] = true;
    processor.debutGeste();

    const dds::Pas cur = base (partieGeste, v, s);
    if (e.mods.isPopupMenu())
    {
        processor.ecrirePas (partieGeste, v, s, dds::Pas {});
        ajout = false;
        geste = Geste::peindre; // glisser = effacer la ligne
    }
    else if (e.mods.isCommandDown() || e.mods.isCtrlDown())
    {
        dds::Pas x = cur.on ? cur : dds::note (derniereVel);
        x.roll = cur.on ? static_cast<uint8_t> (cur.roll >= 4 ? 1 : cur.roll + 1) : 2;
        x.span = 1;
        processor.ecrirePas (partieGeste, v, s, x);
    }
    else if (cur.on)
    {
        geste = Geste::ajuster;
        valeurDepart = proba ? cur.prob : cur.vel;
        yDepart = e.getPosition().y;
    }
    else
    {
        processor.ecrirePas (partieGeste, v, s, dds::note (derniereVel));
        ajout = true;
        geste = Geste::peindre;
    }
    calculer();
    repaint();
}

void Grille::mouseDrag (const juce::MouseEvent& e)
{
    if (geste == Geste::aucun)
        return;
    const auto zone = getLocalBounds().reduced (1);
    // la case de la meme ligne sous la souris (seule la position horizontale compte)
    int s = -1;
    for (int ss = 0; ss < 16; ++ss)
    {
        const auto c = rectCase (zone, gv, ss).expanded (1.5f, 0.0f);
        if (e.position.x >= c.getX() && e.position.x < c.getRight())
            s = ss;
    }

    if (geste == Geste::ajuster)
    {
        const int dy = yDepart - e.getPosition().y;
        if (! bouge && s >= 0 && s != gs && std::abs (dy) < 6)
        {
            geste = Geste::peindre; // glisser de cote : remplir la ligne
            ajout = true;
        }
        else if (bouge || std::abs (dy) >= 3)
        {
            bouge = true;
            dds::Pas x = base (partieGeste, gv, gs);
            if (proba)
                x.prob = static_cast<uint8_t> (juce::jlimit (0, 100, valeurDepart + dy / 2));
            else
            {
                x.vel = static_cast<uint8_t> (juce::jlimit (1, 127, valeurDepart + dy / 2));
                derniereVel = x.vel;
            }
            x.on = true;
            processor.ecrirePas (partieGeste, gv, gs, x);
            calculer();
            repaint();
            return;
        }
    }
    if (geste == Geste::peindre && s >= 0 && ! visite[s])
    {
        visite[s] = true;
        const dds::Pas cur = base (partieGeste, gv, s);
        if (ajout && ! cur.on)
            processor.ecrirePas (partieGeste, gv, s, dds::note (derniereVel));
        else if (! ajout && cur.on)
            processor.ecrirePas (partieGeste, gv, s, dds::Pas {});
        calculer();
        repaint();
    }
}

void Grille::mouseUp (const juce::MouseEvent&)
{
    if (geste == Geste::ajuster && ! bouge)
    {
        processor.ecrirePas (partieGeste, gv, gs, dds::Pas {}); // simple clic sur une note : on l'enleve
        calculer();
        repaint();
    }
    geste = Geste::aucun;
}

void Grille::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    const auto r = processor.reglages();
    if (aCalculer || versionVue != processor.versionEditionsUI() || std::memcmp (&r, &vu, sizeof (dds::Reglages)) != 0)
        calculer();
    const auto cq = processor.calques();
    const bool joue = processor.hostPlaying.load();
    const int mj = processor.mesureJouee.load(), pj = processor.pasJoue.load();
    const int bar = (suivre && joue && mj >= 0) ? mj : mesureAffichee;
    const bool memeMesure = joue && mj >= 0 && (mj % 4) == (bar % 4);
    const int partie = dds::partieDe (r.forme, ((bar % 4) + 4) % 4) == 'B' ? 1 : 0;
    const auto& ed = processor.editions();

    const auto zone = area.toNearestInt();
    static const char* groupes[] = { "Kick et snare", "Hats", "Percussions" };
    g.setFont (droz::ui::caps (8.0f));
    g.setColour (colours::dim);
    for (int k = 0; k < 3; ++k)
    {
        const auto l = ligne (zone, k * 4);
        g.drawText (droz::ui::upper (fr (groupes[k])), l.getX() + 10, l.getY() - espaceGroupe, 200, espaceGroupe, juce::Justification::centredLeft);
    }
    g.drawText (fr ("ÉDITION ") + (partie == 1 ? "B" : "A"), zone.getRight() - 108, zone.getY(), 100, espaceGroupe, juce::Justification::centredRight);

    const bool fillsOn = processor.apvts.getRawParameterValue ("fills")->load() > 0.5f;
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        const auto l = ligne (zone, v);
        const bool muet = processor.piste_muette (v);
        const bool verrou = ed.verrou[v];
        if (verrou)
        {
            g.setColour (colours::accent.withAlpha (0.07f));
            g.fillRect (l.withTrimmedLeft (4).withTrimmedRight (4));
        }
        g.setColour (couleurGroupe (v).withAlpha (muet ? 0.35f : 1.0f));
        g.fillRect (l.getX() + 8, l.getY() + 6, 3, l.getHeight() - 12);
        g.setColour (muet ? colours::dim : colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (ddsui::nomPiste (kit, v), l.getX() + 16, l.getY(), largeurNoms - 78, l.getHeight(), juce::Justification::centredLeft, true);

        for (int s = 0; s < 16; ++s)
        {
            const auto c = rectCase (zone, v, s);
            g.setColour (colours::background.withAlpha ((s / 4) % 2 == 0 ? 0.55f : 0.35f));
            g.fillRoundedRectangle (c, 2.0f);
            const auto cs = dds::caseJouee (r, kit, cq, a, b, bar, s, v, ! verrou, fillsOn && ! verrou);
            if (cs.x.on)
            {
                const juce::Colour col = cs.origine == dds::Origine::fill ? colours::track (4)
                                         : cs.origine == dds::Origine::variation ? colours::track (1)
                                                                                 : colours::text;
                const float h = juce::jmax (3.0f, c.getHeight() * cs.x.vel / 127.0f);
                auto barre = c.withTop (c.getBottom() - h).reduced (2.0f, 0.0f);
                g.setColour (col.withAlpha ((muet ? 0.3f : 1.0f) * (0.35f + 0.65f * cs.x.prob / 100.0f)));
                if (cs.x.roll > 1)
                {
                    const int n = cs.x.roll;
                    const float w = (barre.getWidth() - (n - 1) * 1.5f) / n;
                    for (int j = 0; j < n; ++j)
                        g.fillRect (barre.getX() + j * (w + 1.5f), barre.getY(), w, barre.getHeight());
                }
                else
                    g.fillRoundedRectangle (barre, 1.5f);
            }
            else if (cs.origine != dds::Origine::base)
            {
                // note coupee par un calque : un trait de la couleur du calque
                g.setColour ((cs.origine == dds::Origine::fill ? colours::track (4) : colours::track (1)).withAlpha (0.8f));
                g.drawLine (c.getX() + 3, c.getBottom() - 3, c.getRight() - 3, c.getY() + 3, 1.0f);
            }
            if (! verrou && ed.def[partie][v][s] != 0)
            {
                // pas ecrit a la main : un petit point
                g.setColour (colours::accent);
                g.fillEllipse (c.getX() + 2.0f, c.getY() + 2.0f, 3.5f, 3.5f);
            }
            if (memeMesure && s == pj)
            {
                g.setColour (colours::accent);
                g.drawRoundedRectangle (c, 2.0f, 1.5f);
            }
        }
    }
}

//==============================================================================
void Cadenas::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = getToggleState();
    const auto r = getLocalBounds().toFloat().reduced (5.0f, 4.0f);
    const auto col = on ? colours::accent : (over ? colours::text : colours::dim);
    const float w = juce::jmin (r.getWidth(), 12.0f), h = juce::jmin (r.getHeight(), 14.0f);
    const juce::Rectangle<float> boite (r.getCentreX() - w / 2, r.getCentreY() - h / 2 + h * 0.4f, w, h * 0.6f);
    g.setColour (col);
    g.fillRoundedRectangle (boite, 1.5f);
    juce::Path anse;
    const float ax = boite.getX() + w * 0.2f, aw = w * 0.6f, top = boite.getY() - h * 0.4f;
    anse.startNewSubPath (ax, boite.getY());
    anse.lineTo (ax, top + aw / 2);
    anse.addCentredArc (ax + aw / 2, top + aw / 2, aw / 2, aw / 2, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
    if (on)
        anse.lineTo (ax + aw, boite.getY());
    else
        anse.lineTo (ax + aw, top + aw / 2 + 1.0f); // ouvert : l'anse ne redescend pas
    g.strokePath (anse, juce::PathStrokeType (1.6f));
}

//==============================================================================
juce::Rectangle<float> PadsMemoire::pad (int i) const
{
    const float gapp = 6.0f;
    const float w = (getWidth() - 3 * gapp) / 4.0f, h = (getHeight() - 3 * gapp) / 4.0f;
    return { (i % 4) * (w + gapp), (i / 4) * (h + gapp), w, h };
}

void PadsMemoire::paint (juce::Graphics& g)
{
    const int active = processor.memoireActive.load(), attente = processor.memoireEnAttente.load();
    const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
    for (int i = 0; i < PluginProcessor::nbMemoires; ++i)
    {
        const auto c = pad (i);
        const bool pleine = processor.memoire (i).pleine;
        g.setColour (pleine ? colours::line : colours::background);
        g.fillRoundedRectangle (c, metrics::corner);
        if (pleine)
        {
            g.setColour (colours::track (i % colours::trackCount));
            g.fillRoundedRectangle (c.getX() + 6, c.getY() + 6, 8.0f, 8.0f, 2.0f);
        }
        const bool lisere = i == active || (i == attente && clignote);
        g.setColour (lisere ? colours::accent : colours::line);
        g.drawRoundedRectangle (c.reduced (0.5f), metrics::corner, lisere ? 2.0f : 1.0f);
        g.setColour (pleine ? colours::text : colours::dim);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (juce::String (i + 1), c.toNearestInt(), juce::Justification::centred);
    }
}

void PadsMemoire::mouseUp (const juce::MouseEvent& e)
{
    int i = -1;
    for (int k = 0; k < PluginProcessor::nbMemoires; ++k)
        if (pad (k).contains (e.position))
            i = k;
    if (i < 0)
        return;
    const bool pleine = processor.memoire (i).pleine;
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addItem (1, fr (pleine ? "Écraser avec le pattern actuel" : "Ranger le pattern actuel"));
        m.addItem (2, fr ("Rappeler"), pleine);
        m.addItem (3, fr ("Vider"), pleine);
        juce::Component::SafePointer<PadsMemoire> moi (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [moi, i] (int choix) {
            if (moi == nullptr)
                return;
            if (choix == 1)
                moi->processor.rangerMemoire (i);
            else if (choix == 2)
                moi->processor.rappelerMemoire (i);
            else if (choix == 3)
                moi->processor.viderMemoire (i);
            moi->repaint();
        });
        return;
    }
    if (! pleine || e.mods.isShiftDown())
        processor.rangerMemoire (i);
    else
        processor.rappelerMemoire (i);
    repaint();
}

//==============================================================================
Contenu::Contenu (PluginProcessor& p) : processor (p), grille (p), pads (p)
{
    auto& apvts = processor.apvts;

    styleBox.addItemList (ddsui::nomsStyles(), 1);
    styleBox.setTooltip (fr ("Style : le groove est réécrit dans l'esprit du style (grooves complets, cellules, fills). Remet aussi le swing du style."));
    styleAttachment = std::make_unique<ComboAttachment> (apvts, "style", styleBox);
    styleBox.onChange = [this] {
        const int rang = styleBox.getSelectedItemIndex();
        if (rang >= 0)
            processor.choisirStyle (rang);
    };
    addAndMakeVisible (styleBox);

    formeBox.addItemList (ddsui::nomsFormes(), 1);
    formeBox.setTooltip (fr ("Forme du cycle de 4 mesures : A et B sont deux patterns frères."));
    formeAttachment = std::make_unique<ComboAttachment> (apvts, "forme", formeBox);
    addAndMakeVisible (formeBox);

    for (int i = 0; i < 4; ++i)
    {
        auto& vb = varBoutons[(size_t) i];
        vb.setButtonText ("Var");
        vb.setClickingTogglesState (true);
        vb.setTooltip (fr ("Variation sur cette mesure : quelques notes ajoutées, retirées ou roulées (nouvelles à chaque cycle)."));
        varAttachments[(size_t) i] = std::make_unique<ButtonAttachment> (apvts, "var_" + juce::String (i + 1), vb);
        addAndMakeVisible (vb);
        auto& fb = fillBoutons[(size_t) i];
        fb.setButtonText ("Fill");
        fb.setClickingTogglesState (true);
        fb.setTooltip (fr ("Fill à la fin de cette mesure : un nouveau break à chaque passage."));
        fillAttachments[(size_t) i] = std::make_unique<ButtonAttachment> (apvts, "fill_" + juce::String (i + 1), fb);
        addAndMakeVisible (fb);
    }

    suivre.setButtonText ("Suivre");
    suivre.setToggleState (true, juce::dontSendNotification);
    suivre.setTooltip (fr ("Visualisation : pendant la lecture, la grille montre la mesure qui joue, avec ses variations et ses fills."));
    suivre.onClick = [this] { grille.suivre = suivre.getToggleState(); };
    addAndMakeVisible (suivre);

    addAndMakeVisible (grille);
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        auto& m = muets[(size_t) v];
        m.setButtonText ("M");
        m.setClickingTogglesState (true);
        m.setTooltip (fr ("Couper cette piste (rien n'est envoyé en MIDI)."));
        muetAttachments[(size_t) v] = std::make_unique<ButtonAttachment> (apvts, "muet_" + juce::String (v + 1), m);
        addAndMakeVisible (m);
        auto& cd = cadenas[(size_t) v];
        cd.setTooltip (fr ("Verrou : la piste garde exactement ce qu'elle joue (A et B). Mutation, style, variations et fills ne la touchent plus."));
        cd.onClick = [this, v] {
            processor.verrouiller (v, ! processor.verrouillee (v));
            majBoutons();
            grille.repaint();
        };
        addAndMakeVisible (cd);
    }
    grille.surEdition = [this] {
        suivre.setToggleState (false, juce::dontSendNotification);
        repaint (zoneSequence);
    };

    struct DefBouton
    {
        juce::TextButton* b;
        const char* texte;
        const char* aide;
    };
    const DefBouton barre[] = {
        { &annulerB, "Annuler", "Annuler (Ctrl+Z) : notes écrites, verrous, mutations, style, mémoires rangées." },
        { &retablirB, "Rétablir", "Rétablir (Ctrl+Maj+Z ou Ctrl+Y)." },
        { &copierAB, "Copier A vers B", "Copie la partie A dans la partie B (pistes non verrouillées), pour faire de B une variante de A." },
        { &copierBA, "Copier B vers A", "Copie la partie B dans la partie A (pistes non verrouillées)." },
        { &effacerB, "Effacer mes notes", "Rend toutes les pistes non verrouillées au générateur (les notes écrites à la main disparaissent)." },
    };
    for (const auto& d : barre)
    {
        d.b->setButtonText (fr (d.texte));
        d.b->setTooltip (fr (d.aide));
        addAndMakeVisible (*d.b);
    }
    annulerB.onClick = [this] { processor.annuler(); majBoutons(); grille.repaint(); };
    retablirB.onClick = [this] { processor.retablir(); majBoutons(); grille.repaint(); };
    copierAB.onClick = [this] { processor.copierPartie (0); grille.repaint(); };
    copierBA.onClick = [this] { processor.copierPartie (1); grille.repaint(); };
    effacerB.onClick = [this] { processor.effacerEditions(); grille.repaint(); };

    pads.setTooltip (fr ("Mémoires : case vide = ranger le pattern ; case pleine = le rappeler (à la bascule choisie dessous) ; "
                         "Maj + clic = écraser ; clic droit = menu (vider)."));
    addAndMakeVisible (pads);
    static const char* nomsBascule[] = { "Temps", "Mesure", "Cycle" };
    for (int i = 0; i < 3; ++i)
    {
        auto& bb = bascules[(size_t) i];
        bb.setButtonText (nomsBascule[i]);
        bb.setTooltip (fr ("Bascule : pendant la lecture, une mémoire rappelée part au prochain temps, à la prochaine mesure ou au début du cycle."));
        bb.onClick = [this, i] { choisirValeur ("bascule", i); };
        addAndMakeVisible (bb);
    }

    for (int i = 0; i < 5; ++i)
    {
        auto& d = doses[(size_t) i];
        d.setButtonText (juce::String (i + 1));
        d.setTooltip (fr ("Dose de mutation : 1 = quelques pistes changent à peine, 5 = tout est recréé."));
        d.onClick = [this, i] { choisirValeur ("dose", i + 1); };
        addAndMakeVisible (d);
        auto& t = intensites[(size_t) i];
        t.setButtonText (juce::String (i + 1));
        t.setTooltip (fr ("Intensité visée : 1 = nu, 5 = sommet. Le groove est choisi parmi ceux de ce niveau."));
        t.onClick = [this, i] { choisirValeur ("intensite", i + 1); };
        addAndMakeVisible (t);
    }
    muterBouton.setButtonText ("Muter");
    muterBouton.setTooltip (fr ("Muter : selon la dose, quelques pistes changent de cellules, ou tout le groove est retiré."));
    muterBouton.onClick = [this] { processor.muter(); };
    addAndMakeVisible (muterBouton);

    struct DefPotard
    {
        const char* id;
        const char* nom;
        const char* aide;
        const char* suffixe;
    };
    static const DefPotard defs[8] = {
        { "densite", "Densité", "Densité : les coups doux tombent d'abord ; au maximum les hats se remplissent.", " %" },
        { "complexite", "Complexité", "Complexité : rolls, décalages, anticipations du kick, ghosts. Au minimum : vraiment simple.", " %" },
        { "symetrie", "Symétrie", "Symétrie : la seconde moitié de la mesure rejoue la première (haut) ou s'en écarte (bas).", " %" },
        { "energie", "Énergie", "Énergie : vélocités, open hats, accents. Au minimum, plus d'open hat.", " %" },
        { "variation", "Variation", "Variation : dose d'ornements dans les mesures « Var », et des coups probables.", " %" },
        { "swing", "Swing", "Swing des doubles croches paires (50 % = droit).", " %" },
        { "humain", "Humain", "Humain : léger retard aléatoire et toucher propre au style.", " ms" },
        { "volume_ecoute", "Écoute", "Volume du son d'écoute (batterie d'esquisse, à allumer à droite).", " dB" },
    };
    for (int i = 0; i < 8; ++i)
    {
        auto& pt = potards[(size_t) i];
        pt.knob = std::make_unique<droz::ui::Knob> (fr (defs[i].nom), fr (defs[i].aide) + fr (" Double-clic : valeur par défaut."), fr (defs[i].suffixe));
        pt.attachment = std::make_unique<SliderAttachment> (apvts, defs[i].id, pt.knob->slider);
        if (auto* param = apvts.getParameter (defs[i].id))
            pt.knob->slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        addAndMakeVisible (*pt.knob);
    }

    fills.setButtonText ("Fills");
    fills.setTooltip (fr ("Fills allumés : un break à la fin des mesures marquées « Fill »."));
    fillsAttachment = std::make_unique<ButtonAttachment> (apvts, "fills", fills);
    addAndMakeVisible (fills);
    longueurFill.addItemList ({ "1 temps", fr ("½ mesure"), "Mesure" }, 1);
    longueurFill.setTooltip (fr ("Longueur du fill, à la fin de la mesure."));
    longueurAttachment = std::make_unique<ComboAttachment> (apvts, "longueur_fill", longueurFill);
    addAndMakeVisible (longueurFill);

    canal.setTooltip (fr ("Canal MIDI de sortie (10 = batterie General MIDI). Double-clic : 10."));
    canalAttachment = std::make_unique<SliderAttachment> (apvts, "canal", canal);
    canal.setDoubleClickReturnValue (true, 10.0);
    addAndMakeVisible (canal);
    ecoute.setButtonText (fr ("Écoute"));
    ecoute.setTooltip (fr ("Écoute : une batterie d'esquisse joue le groove, pour l'entendre sans drum rack."));
    ecouteAttachment = std::make_unique<ButtonAttachment> (apvts, "ecoute", ecoute);
    addAndMakeVisible (ecoute);

    tailleBox.addItemList ({ "75 %", "100 %", "125 %", "150 %" }, 1);
    tailleBox.setTooltip (fr ("Taille de la fenêtre (on peut aussi tirer le coin)."));
    tailleBox.setText ("Taille", juce::dontSendNotification);
    tailleBox.onChange = [this] {
        static constexpr int P[] = { 75, 100, 125, 150 };
        const int i = tailleBox.getSelectedItemIndex();
        if (i >= 0 && changerTaille)
            changerTaille (P[i]);
    };
    addAndMakeVisible (tailleBox);

    // Apres avoir ajoute les controles : ils reprennent l'habillage.
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);
    majBoutons();
    setSize (W, H); // en dernier : resized() a besoin de tous les controles
    startTimerHz (15);
}

Contenu::~Contenu()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Contenu::choisirValeur (const char* id, int valeur)
{
    if (auto* p = processor.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (valeur)));
        p->endChangeGesture();
    }
    majBoutons();
}

void Contenu::majBoutons()
{
    const int dose = static_cast<int> (processor.apvts.getRawParameterValue ("dose")->load());
    const int inten = static_cast<int> (processor.apvts.getRawParameterValue ("intensite")->load());
    for (int i = 0; i < 5; ++i)
    {
        doses[(size_t) i].setToggleState (i < dose, juce::dontSendNotification);
        intensites[(size_t) i].setToggleState (i + 1 == inten, juce::dontSendNotification);
    }
    const int bascule = static_cast<int> (processor.apvts.getRawParameterValue ("bascule")->load());
    for (int i = 0; i < 3; ++i)
        bascules[(size_t) i].setToggleState (i == bascule, juce::dontSendNotification);
    for (int v = 0; v < dds::nbPistes; ++v)
        cadenas[(size_t) v].setToggleState (processor.verrouillee (v), juce::dontSendNotification);
    annulerB.setEnabled (processor.peutAnnuler());
    retablirB.setEnabled (processor.peutRetablir());
}

bool Contenu::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    if (! m.isCommandDown())
        return false;
    const int code = k.getKeyCode();
    if ((code == 'Z' || code == 'z') && ! m.isShiftDown())
        processor.annuler();
    else if (((code == 'Z' || code == 'z') && m.isShiftDown()) || code == 'Y' || code == 'y')
        processor.retablir();
    else
        return false;
    majBoutons();
    grille.repaint();
    return true;
}

void Contenu::timerCallback()
{
    majBoutons();
    pads.repaint();
    const int mj = processor.mesureJouee.load();
    if (mj != derniereMesure)
    {
        derniereMesure = mj;
        repaint (zoneSequence);
        repaint (getLocalBounds().removeFromBottom (metrics::footer));
    }
}

juce::Rectangle<int> Contenu::caseMesure (int i) const
{
    const int w = (zoneSequence.getWidth() - 24 - 3 * 8) / 4;
    return { zoneSequence.getX() + 12 + i * (w + 8), zoneSequence.getY() + 36, w, 36 };
}

void Contenu::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < 4; ++i)
        if (caseMesure (i).withTrimmedRight (100).contains (e.getPosition()))
        {
            grille.mesureAffichee = i;
            grille.suivre = false;
            suivre.setToggleState (false, juce::dontSendNotification);
            repaint (zoneSequence);
        }
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto name = juce::String::fromUTF8 ("Droz Drum Sequencer").substring (5);
    droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);

    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("STYLE", gaucheX, 56, 60, 24, juce::Justification::centredLeft);
    const double bpm = processor.hostBpm.load();
    g.setFont (droz::ui::body (13.0f));
    g.drawText (bpm > 1.0 ? fr ("Tempo du DAW : ") + juce::String (bpm, 1) + " BPM" : fr ("Tempo : celui du DAW"), 360, 56, 260, 24,
                juce::Justification::centredLeft);

    // Sequence : la forme et les 4 mesures du cycle
    cadre (g, zoneSequence, fr ("Séquence"));
    const int forme = static_cast<int> (processor.apvts.getRawParameterValue ("forme")->load());
    const int mj = processor.mesureJouee.load();
    const bool joue = processor.hostPlaying.load() && mj >= 0;
    const int vue = (grille.suivre && joue) ? mj % 4 : grille.mesureAffichee;
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i).toFloat();
        g.setColour (i == vue ? colours::line : colours::background);
        g.fillRoundedRectangle (c, metrics::corner);
        g.setColour (i == vue ? colours::text : colours::line);
        g.drawRoundedRectangle (c.reduced (0.5f), metrics::corner, 1.0f);
        if (joue && mj % 4 == i)
        {
            g.setColour (colours::accent);
            g.fillRect (c.withTop (c.getBottom() - 3.0f).reduced (2.0f, 0.0f));
        }
        g.setColour (i == vue ? colours::text : colours::dim);
        g.setFont (droz::ui::caps (14.0f));
        g.drawText (juce::String::charToString (dds::partieDe (forme, i)), c.withTrimmedLeft (12).toNearestInt(), juce::Justification::centredLeft);
    }

    // legende de la grille
    {
        int x = gaucheX + 4;
        const int y = zoneGrille.getBottom() + 4;
        g.setFont (droz::ui::body (11.0f));
        for (const auto& [col, txt] : { std::pair<juce::Colour, const char*> { colours::text, "groove" }, { colours::track (1), "variation" }, { colours::track (4), "fill" } })
        {
            g.setColour (col);
            g.fillRoundedRectangle ((float) x, (float) y + 8, 10.0f, 8.0f, 1.5f);
            g.setColour (colours::dim);
            g.drawText (fr (txt), x + 14, y, 70, metrics::row, juce::Justification::centredLeft);
            x += 90;
        }
        g.drawText (fr ("· point = écrit · glisser ↕ vélocité (Maj : proba) · ↔ remplir · Ctrl : roll · clic droit : effacer"),
                    x, y, gaucheX + gaucheW - x, metrics::row, juce::Justification::centredLeft);
    }
    cadre (g, zoneMutation, "Mutation");
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("DOSE", zoneMutation.getX() + 12, zoneMutation.getY() + 28, 200, 14, juce::Justification::centredLeft);
    g.drawText (droz::ui::upper (fr ("Vers l'intensité")), zoneMutation.getX() + 12, zoneMutation.getY() + 78, 200, 14, juce::Justification::centredLeft);
    g.drawText (fr ("BASCULE DES MÉMOIRES"), zoneMutation.getX() + 12, zoneMutation.getY() + 182, 280, 14, juce::Justification::centredLeft);
    cadre (g, zoneMemoires, fr ("Mémoires"));
    cadre (g, zoneJeu, "Jeu");
    cadre (g, zoneSortie, "Sortie MIDI");
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawFittedText (fr ("Une note par piste (kick 36, snare 38, charley 42...). Ableton : piste du drum rack, MIDI From = cette piste, "
                          "puis « Droz Drum Sequencer »."),
                      zoneSortie.getX() + 12, zoneSortie.getY() + 94, zoneSortie.getWidth() - 24, 56, juce::Justification::topLeft, 4);

    const int graine = static_cast<int> (processor.apvts.getRawParameterValue ("graine")->load());
    juce::String pied = ddsui::nomsStyles()[static_cast<int> (processor.apvts.getRawParameterValue ("style")->load())]
                        + fr (" · ") + dds::formeTexte (forme) + fr (" · graine ") + juce::String (graine);
    pied << (joue ? fr (" · mesure ") + juce::String (mj % 4 + 1) + fr (" du cycle") : fr (" · à l'arrêt (le DAW lance la lecture)"));
    droz::ui::drawFooter (g, getLocalBounds(), pied + fr ("   ·   Zomban & Opus"));
}

void Contenu::resized()
{
    styleBox.setBounds (gaucheX + 48, 56, 280, metrics::row);
    tailleBox.setBounds (W - 16 - 96, 56, 96, metrics::row);

    formeBox.setBounds (zoneSequence.getX() + 100, zoneSequence.getY() + 6, 92, metrics::row);
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i);
        fillBoutons[(size_t) i].setBounds (c.getRight() - 6 - 44, c.getY() + 7, 44, 22);
        varBoutons[(size_t) i].setBounds (c.getRight() - 6 - 44 - 4 - 44, c.getY() + 7, 44, 22);
    }
    {
        int x = gaucheX;
        const std::pair<juce::TextButton*, int> barre[] = { { &annulerB, 76 }, { &retablirB, 76 }, { &copierAB, 118 }, { &copierBA, 118 }, { &effacerB, 130 } };
        for (const auto& [b, w] : barre)
        {
            b->setBounds (x, barreY, w, metrics::row);
            x += w + 6;
        }
    }
    suivre.setBounds (gaucheX + gaucheW - 90, barreY, 90, metrics::row);

    grille.setBounds (zoneGrille);
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        const auto l = Grille::ligne ({ 0, 0, zoneGrille.getWidth(), zoneGrille.getHeight() }, v);
        muets[(size_t) v].setBounds (zoneGrille.getX() + Grille::largeurNoms - 32, zoneGrille.getY() + l.getY() + 4, 24, l.getHeight() - 8);
        cadenas[(size_t) v].setBounds (zoneGrille.getX() + Grille::largeurNoms - 60, zoneGrille.getY() + l.getY() + 2, 26, l.getHeight() - 4);
    }

    const int ky = zoneGrille.getBottom() + 34;
    for (int i = 0; i < 8; ++i)
        potards[(size_t) i].knob->setBounds (gaucheX + i * (metrics::knobWidth + 12), ky, metrics::knobWidth, metrics::knobHeight);

    const int bx = zoneMutation.getX() + 12, bw = (zoneMutation.getWidth() - 24 - 4 * 6) / 5;
    for (int i = 0; i < 5; ++i)
    {
        doses[(size_t) i].setBounds (bx + i * (bw + 6), zoneMutation.getY() + 46, bw, metrics::row);
        intensites[(size_t) i].setBounds (bx + i * (bw + 6), zoneMutation.getY() + 96, bw, metrics::row);
    }
    muterBouton.setBounds (bx, zoneMutation.getY() + 136, zoneMutation.getWidth() - 24, 36);
    const int bbw = (zoneMutation.getWidth() - 24 - 2 * 6) / 3;
    for (int i = 0; i < 3; ++i)
        bascules[(size_t) i].setBounds (bx + i * (bbw + 6), zoneMutation.getY() + 198, bbw, metrics::row);
    pads.setBounds (zoneMemoires.getX() + 12, zoneMemoires.getY() + 30, zoneMemoires.getWidth() - 24, zoneMemoires.getHeight() - 42);

    fills.setBounds (zoneJeu.getX() + 12, zoneJeu.getY() + 30, 120, metrics::row);
    longueurFill.setBounds (zoneJeu.getX() + 12, zoneJeu.getY() + 64, zoneJeu.getWidth() - 24, metrics::row);

    canal.setBounds (zoneSortie.getX() + 12, zoneSortie.getY() + 30, zoneSortie.getWidth() - 24, metrics::row);
    ecoute.setBounds (zoneSortie.getX() + 12, zoneSortie.getY() + 62, 140, metrics::row);
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p), contenu (p)
{
    addAndMakeVisible (contenu);
    contenu.changerTaille = [this] (int pourcent) { setSize (W * pourcent / 100, H * pourcent / 100); };

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (W) / H);
    setSize (width, height);
    ready = true;
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Le contenu est dessine a sa taille de base et mis a l'echelle d'un bloc (ratio garde).
    const float s = juce::jmin (getWidth() / static_cast<float> (W), getHeight() / static_cast<float> (H));
    contenu.setTransform (juce::AffineTransform::scale (s));
}
