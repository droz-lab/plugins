#include "PageLive.h"

namespace ddm::ui
{
namespace
{
using droz::ui::metrics::corner;

constexpr const char* nomsButs[] = { "Densité", "Complexité", "Symétrie", "Frappe", "Ornements", "Swing", "Humain", "Évolution", "Vie",
                                     "Filtre", "Disto", "Clipper", "Punch", "Grave", "Court", "Grain", "Loin", "Largeur", "Volume", "Pièce", "Retour délai",
                                     "Niveau", "Délai", "Reverb", "Clarté", "Longueur", "Hauteur", "Écart", "Coups vivants" };
static_assert (std::size (nomsButs) == (size_t) live::nbButs);

juce::String texteCible (const live::Cible& c)
{
    auto t = fr (nomsButs[c.but]);
    if (c.but < live::finPiece || c.familles == live::tous)
        return t;
    if (c.familles == live::saufKick)
        return t + " sauf kick";
    static constexpr const char* f[] = { "kick", "snare", "hats", "cymbales", "percus" };
    juce::StringArray l;
    for (int i = 0; i < live::nbFamilles; ++i)
        if ((c.familles >> i & 1) != 0)
            l.add (f[i]);
    return t + " " + l.joinIntoString (", ");
}

juce::String aideMacro (const live::Macro& m)
{
    if (const auto* r = live::raccourci (live::rangMacro (m.id)))
        return fr (m.aide) + fr (r->sequences ? "\nC'est le même réglage que sur la page Séquences." : "\nC'est le même réglage que sur la page Synthèse.") + fr ("\nDouble-clic : valeur de départ.");
    juce::StringArray l;
    for (const auto& c : m.cibles)
        if (c.but < live::nbButs)
            l.add (texteCible (c));
    return fr (m.aide) + fr ("\nElle bouge : ") + l.joinIntoString (", ") + fr (".\nDouble-clic : au neutre.");
}

bool espace (uint8_t b)
{
    return b == live::kLoin || b == live::kLargeur || b == live::kTaille || b == live::kRetour || b == live::sDelai || b == live::sReverb || b == live::sEcart;
}
juce::Colour teinteDe (uint8_t but) { return but < live::nbJeu ? couleurs::variation : espace (but) ? couleurs::hauteur : couleurs::accent; }
/** La couleur d'une macro : celle de ce qu'elle bouge d'abord. */
juce::Colour teinteDe (const live::Macro& m) { return teinteDe (m.cibles[0].but); }

/** Ce qu'une macro bouge, avec sa pastille : cyan le jeu, orange le son, vert d'eau l'espace. Couleur transparente : un titre de rangee. */
using Effet = std::pair<juce::String, juce::Colour>;
std::vector<Effet> effetsDe (const live::Macro& m)
{
    std::vector<Effet> l;
    if (const auto* r = live::raccourci (live::rangMacro (m.id)))
        return { { fr (r->sequences ? "↔ Séquences" : "↔ Synthèse"), teinteDe (m) } };
    for (const auto& q : m.cibles)
        if (q.but < live::nbButs && (q.plus != 0.0f || q.moins != 0.0f))
            l.push_back ({ texteCible (q), teinteDe (q.but) });
    return l;
}

/** Une ligne de la bibliotheque de macros : le nom et ce qu'elle bouge ; sous la souris, ce qu'on entend. */
struct LigneMacro final : juce::PopupMenu::CustomComponent
{
    LigneMacro (juce::String n, juce::String a, std::vector<Effet> l, bool ici) : juce::PopupMenu::CustomComponent (true), nom (std::move (n)), aide (std::move (a)), effets (std::move (l)), choisie (ici) {}
    void getIdealSize (int& w, int& h) override { w = 350; h = 50; }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().reduced (4, 1);
        if (isItemHighlighted() || choisie)
        {
            g.setColour (choisie ? couleurs::accent.withAlpha (0.18f) : couleurs::line);
            g.fillRoundedRectangle (r.toFloat(), corner);
        }
        r.reduce (10, 4);
        auto l = r.removeFromTop (16);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (13.5f));
        g.drawText (nom, l, juce::Justification::centredLeft, true);
        const auto police = droz::ui::body (11.0f);
        g.setFont (police);
        g.setColour (couleurs::dim.brighter (0.15f));
        if (isItemHighlighted())
            return g.drawFittedText (aide, r, juce::Justification::topLeft, 2, 1.0f);
        int x = r.getX(), y = r.getY();
        for (const auto& [t, teinte] : effets)
        {
            const bool tete = teinte.isTransparent();
            const int w = juce::GlyphArrangement::getStringWidthInt (police, t) + (tete ? 6 : 18);
            if (x > r.getX() && (tete || x + w > r.getRight() + 8))
            {
                x = r.getX();
                y += 13;
            }
            if (y + 13 > r.getBottom() + 1)
                break;
            if (! tete)
            {
                g.setColour (teinte);
                g.fillEllipse ((float) x, (float) y + 4.0f, 5.0f, 5.0f);
            }
            g.setColour (tete ? couleurs::text : couleurs::dim.brighter (0.15f));
            g.drawText (t, x + (tete ? 0 : 8), y, w, 13, juce::Justification::centredLeft, false);
            x += w;
        }
    }
    juce::String nom, aide;
    std::vector<Effet> effets;
    bool choisie;
};

juce::String titre (const char* t) { return droz::ui::upper (fr (t)); }
} // namespace

//==============================================================================
void Cran::regler (const juce::String& nom, int largeurNom, const juce::StringArray& textes, std::function<int()> lire, std::function<void (int)> ecrire, juce::Colour couleur)
{
    libelle = nom;
    large = largeurNom;
    cases = textes;
    lit = std::move (lire);
    ecrit = std::move (ecrire);
    teinte = couleur;
}

void Cran::relier (juce::RangedAudioParameter* p, const juce::String& nom, int largeurNom, const juce::StringArray& textes, juce::Colour couleur)
{
    jassert (p != nullptr);
    const auto debut = p->getNormalisableRange().start;
    regler (nom, largeurNom, textes, [p, debut] { return juce::roundToInt (p->convertFrom0to1 (p->getValue()) - debut); },
            [p, debut] (int i) {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 (debut + (float) i));
                p->endChangeGesture();
            }, couleur);
}

void Cran::tic()
{
    if (const int v = lit ? lit() : -1; v != vu)
    {
        vu = v;
        repaint();
    }
}

juce::Rectangle<float> Cran::rCase (int i) const
{
    const float e = 3.0f, w = ((float) (getWidth() - large) + e) / (float) std::max (1, cases.size());
    return { (float) large + w * (float) i, 0.0f, w - e, (float) getHeight() };
}

void Cran::paint (juce::Graphics& g)
{
    if (large > 0)
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (libelle, 0, 0, large - 6, getHeight(), juce::Justification::centredLeft);
    }
    const auto souris = getMouseXYRelative().toFloat();
    for (int i = 0; i < cases.size(); ++i)
    {
        const auto r = rCase (i).reduced (0.5f);
        const bool oui = i == vu, sur = isMouseOver() && r.contains (souris);
        g.setColour (oui ? teinte : sur ? couleurs::line : couleurs::background);
        g.fillRoundedRectangle (r, corner);
        if (! oui)
        {
            g.setColour (couleurs::line);
            g.drawRoundedRectangle (r, corner, 1.0f);
        }
        g.setColour (oui ? couleurs::surAccent : couleurs::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (cases[i], r.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.8f);
    }
}

void Cran::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < cases.size(); ++i)
        if (rCase (i).contains (e.position) && ecrit && ! e.mods.isPopupMenu())
            ecrit (i);
    tic();
}

//==============================================================================
Fleches::Fleches()
{
    valeur.cadre = true;
    valeur.onPas = [this] (int sens) { aller (rang() + sens); };
    valeur.onNom = [this] {
        juce::PopupMenu m;
        for (size_t i = 0; i < crans.size(); ++i)
            m.addItem ((int) i + 1, crans[i].second, true, (int) i == rang());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (valeur).withMinimumWidth (valeur.getWidth()), [moi = juce::Component::SafePointer<Fleches> (this)] (int r) {
            if (moi != nullptr && r > 0)
                moi->aller (r - 1);
        });
    };
    addAndMakeVisible (valeur);
}

void Fleches::relier (std::function<int()> lire, std::function<void (int)> ecrire, const juce::String& nom, int largeurNom, std::vector<std::pair<int, juce::String>> ordre, const juce::String& aide, juce::Colour couleur)
{
    libelle = nom;
    large = largeurNom;
    crans = std::move (ordre);
    lit = std::move (lire);
    ecrit = std::move (ecrire);
    valeur.teinte = couleur;
    valeur.setTooltip (aide + fr (" Flèches : un cran. Clic au centre : la liste."));
    resized();
    tic();
}

void Fleches::relier (juce::RangedAudioParameter* p, const juce::String& nom, int largeurNom, std::vector<std::pair<int, juce::String>> ordre, const juce::String& aide, juce::Colour couleur)
{
    jassert (p != nullptr);
    relier ([p] { return juce::roundToInt (p->convertFrom0to1 (p->getValue())); },
            [p] (int v) {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 ((float) v));
                p->endChangeGesture();
            }, nom, largeurNom, std::move (ordre), aide, couleur);
}

int Fleches::rang() const
{
    const int v = lit ? lit() : 0;
    for (size_t i = 0; i < crans.size(); ++i)
        if (crans[i].first == v)
            return (int) i;
    return 0;
}

void Fleches::aller (int r)
{
    if (r >= 0 && r < (int) crans.size() && ecrit)
        ecrit (crans[(size_t) r].first);
    tic();
}

void Fleches::tic()
{
    if (const int r = rang(); r != vu && ! crans.empty())
    {
        vu = r;
        valeur.setTexte (crans[(size_t) r].second);
    }
}

void Fleches::paint (juce::Graphics& g)
{
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (libelle, 0, 0, large - 6, getHeight(), juce::Justification::centredLeft);
}

//==============================================================================
Pousse::Pousse (const char* nom, juce::Colour c, Dessin d, bool t) : juce::Button (fr (nom)), aTenir (t), teinte (c), dessin (std::move (d)) {}

void Pousse::etat (bool allume, float part, bool bat)
{
    if (allume == on && juce::exactlyEqual (part, rempli) && bat == attend && ! bat)
        return;
    on = allume;
    rempli = part;
    attend = bat;
    repaint();
}

void Pousse::buttonStateChanged()
{
    if (const bool b = isDown(); aTenir && b != std::exchange (tenu, b) && tenir)
        tenir (b);
}

void Pousse::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    auto r = getLocalBounds().toFloat();
    const auto bas = r.removeFromBottom (18.0f);
    r = r.reduced (1.0f);
    const bool plein = (on && rempli >= 1.0f) || appui || tenu;
    g.setColour (plein ? teinte : survol ? couleurs::line.withAlpha (0.6f) : couleurs::background);
    g.fillRoundedRectangle (r, corner + 1.0f);
    if (on && ! plein)
    {
        g.setColour (teinte.withAlpha (0.55f));
        g.fillRoundedRectangle (r.withTop (r.getBottom() - r.getHeight() * rempli), corner + 1.0f);
    }
    const bool eteint = attend && (juce::Time::getMillisecondCounter() / 200) % 2 == 0;
    g.setColour (eteint ? couleurs::line : teinte);
    g.drawRoundedRectangle (r, corner + 1.0f, 2.0f);
    const auto encre = plein ? couleurs::surAccent : on ? couleurs::text : teinte;
    dessin (g, r.withTrimmedBottom (24.0f).withSizeKeepingCentre (30.0f, 30.0f).translated (0.0f, 2.0f), encre);
    g.setColour (encre);
    g.setFont (droz::ui::caps (10.5f));
    g.drawText (droz::ui::upper (getName()), r.removeFromBottom (28.0f), juce::Justification::centred, false);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (aTenir ? "tenir" : "toucher", bas, juce::Justification::centredBottom, false);
}

//==============================================================================
void ChoixMacro::montrer (int r)
{
    if (r != vu)
    {
        vu = r;
        repaint();
    }
}

void ChoixMacro::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (couleurs::background);
    g.fillRoundedRectangle (r, corner);
    g.setColour (isMouseOver() ? couleurs::dim : couleurs::line);
    g.drawRoundedRectangle (r, corner, 1.0f);
    auto t = getLocalBounds().reduced (10, 0);
    const auto f = t.removeFromRight (10).toFloat();
    juce::Path p;
    p.startNewSubPath (f.getX() + 1.0f, f.getCentreY() - 2.0f);
    p.lineTo (f.getCentreX(), f.getCentreY() + 2.5f);
    p.lineTo (f.getRight() - 1.0f, f.getCentreY() - 2.0f);
    g.setColour (couleurs::dim);
    g.strokePath (p, juce::PathStrokeType (1.4f));
    g.setColour (vu < 0 ? couleurs::dim : couleurs::text);
    g.setFont (droz::ui::body (13.0f));
    juce::String nom = "Rien";
    if (vu >= 0 && sorte == pad)
        nom = fr (live::padsLive[vu].nom) + (vu == live::padRolls ? juce::String() : fr (" · ") + fr (live::macros[live::rangMacro (live::padsLive[vu].x)].nom) + fr (" × ") + fr (live::macros[live::rangMacro (live::padsLive[vu].y)].nom));
    else if (vu >= 0)
        nom = fr (live::macros[vu].nom);
    g.drawFittedText (nom, t.withTrimmedRight (4), juce::Justification::centredLeft, 1, 0.75f);
}

void ChoixMacro::mouseDown (const juce::MouseEvent&)
{
    juce::PopupMenu m;
    if (sorte == pad)
    {
        int n = 0;
        for (int i = 0; i < live::nbPadsLive; ++i)
        {
            if (live::padRetire (i))
                continue;
            if (n > 0 && n % 5 == 0)
                m.addColumnBreak();
            ++n;
            const auto& q = live::padsLive[i];
            if (i == live::padRolls)
                m.addCustomItem (i + 1, std::make_unique<LigneMacro> (fr (q.nom), fr ("Tant que tu tiens, la piste choisie à côté de « Roll » roule. À droite : plus vite. En haut : ça monte."), std::vector<Effet> { { "Rolls", couleurs::variation } }, i == vu), nullptr, fr (q.nom));
            else
            {
                const auto &x = live::macros[live::rangMacro (q.x)], &y = live::macros[live::rangMacro (q.y)];
                std::vector<Effet> l;
                for (const auto& [fleche, macro] : { std::pair { "→ ", &x }, { "↑ ", &y } })
                {
                    l.push_back ({ fr (fleche) + fr (macro->nom), juce::Colours::transparentBlack });
                    for (auto& t : effetsDe (*macro))
                        l.push_back (std::move (t));
                }
                m.addCustomItem (i + 1, std::make_unique<LigneMacro> (fr (q.nom), fr ("→ ") + fr (x.nom) + fr (" : ") + fr (x.aide).upToFirstOccurrenceOf (".", false, false) + fr (".\n↑ ") + fr (y.nom) + fr (" : ") + fr (y.aide).upToFirstOccurrenceOf (".", false, false) + ".",
                                                                      std::move (l), i == vu), nullptr, fr (q.nom));
            }
        }
    }
    else
    {
        if (sorte == macroOuRien)
            m.addItem (1000, "Rien", true, vu < 0);
        int k = 0;
        for (const auto& ra : live::rayons)
        {
            if (k == 1 || k == 2)
                m.addColumnBreak();
            ++k;
            if (k == 5) // Mix, sous Espace : assez court pour finir la colonne
                m.addSeparator();
            m.addSectionHeader (fr (ra.nom));
            for (const char* id : ra.ids)
                if (id != nullptr)
                {
                    const int i = live::rangMacro (id);
                    m.addCustomItem (i + 1, std::make_unique<LigneMacro> (fr (live::macros[i].nom), fr (live::macros[i].aide), effetsDe (live::macros[i]), i == vu), nullptr, fr (live::macros[i].nom));
                }
        }
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [moi = juce::Component::SafePointer<ChoixMacro> (this)] (int r) {
        if (moi != nullptr && r > 0 && moi->choisi)
            moi->choisi (r == 1000 ? -1 : r - 1);
    });
}

//==============================================================================
PageLive::Potard::Potard (PageLive& p) : page (p)
{
    choix.setTooltip (fr ("La macro à cette place. Clic : la bibliothèque de macros, avec ce que fait chacune."));
    addAndMakeVisible (choix);
    addAndMakeVisible (bouton);
}

void PageLive::Potard::montrer (int m)
{
    if (m == macro)
        return;
    macro = m;
    lien = nullptr;
    choix.montrer (m);
    bouton.setVisible (m >= 0);
    if (m >= 0)
    {
        lien = std::make_unique<AttacheSlider> (page.c.p.apvts, PluginProcessor::idLive (m), bouton);
        bouton.setDoubleClickReturnValue (true, 0.0);
        bouton.setColour (juce::Slider::rotarySliderFillColourId, teinteDe (live::macros[m]));
    }
    repaint();
}

void PageLive::Potard::resized()
{
    choix.setBounds (5, 0, getWidth() - 10, 26);
    bouton.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    bouton.setBounds (0, 30, getWidth(), 88);
}

void PageLive::Potard::paint (juce::Graphics& g)
{
    if (macro < 0)
        return;
    // Ce que le drop ou un fill y ajoute en ce moment
    const float voulue = live::raccourci (macro) != nullptr ? 0.0f : (float) bouton.getValue() * 0.01f;
    if (std::abs (entendue - voulue) > 0.02f)
    {
        const float cx = (float) getWidth() * 0.5f, demi = 34.0f;
        g.setColour (couleurs::fill);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (cx + demi * std::min (voulue, entendue), 120.0f, cx + demi * std::max (voulue, entendue), 122.0f));
    }
}

void PageLive::Bulle::montrer (int m, juce::Rectangle<int> potard, juce::Rectangle<int> dans)
{
    if (m < 0)
        return setVisible (false);
    if (m == macro && isVisible())
        return;
    macro = m;
    const auto n = (int) effetsDe (live::macros[m]).size();
    const int w = 268, h = 30 + 34 + 15 * ((n + 1) / 2) + 24;
    setBounds (juce::jlimit (dans.getX(), dans.getRight() - w, potard.getCentreX() - w / 2), potard.getBottom() + 4, w, h);
    setVisible (true);
    toFront (false);
    repaint();
}

void PageLive::Bulle::paint (juce::Graphics& g)
{
    if (macro < 0)
        return;
    const auto& m = live::macros[macro];
    const auto r = getLocalBounds().toFloat();
    g.setColour (couleurs::background);
    g.fillRoundedRectangle (r, corner + 1.0f);
    g.setColour (teinteDe (m));
    g.drawRoundedRectangle (r.reduced (0.5f), corner + 1.0f, 1.0f);
    auto z = getLocalBounds().reduced (12, 8);
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (13.5f));
    g.drawText (fr (m.nom), z.removeFromTop (18), juce::Justification::centredLeft);
    g.setColour (couleurs::dim.brighter (0.15f));
    g.setFont (droz::ui::body (11.5f));
    g.drawFittedText (fr (m.aide), z.removeFromTop (32), juce::Justification::topLeft, 2, 1.0f);
    z.removeFromTop (4);
    const auto effets = effetsDe (m);
    for (size_t i = 0; i < effets.size(); ++i)
    {
        const float x = (float) (z.getX() + (int) (i % 2) * z.getWidth() / 2), y = (float) z.getY() + 15.0f * (float) (i / 2);
        g.setColour (effets[i].second);
        g.fillEllipse (x, y + 5.0f, 5.0f, 5.0f);
        g.setColour (couleurs::text);
        g.drawText (effets[i].first, juce::Rectangle<float> (x + 10.0f, y, (float) z.getWidth() * 0.5f - 12.0f, 15.0f), juce::Justification::centredLeft, true);
    }
    g.setColour (couleurs::dim);
    g.drawText (fr (live::raccourci (macro) != nullptr ? "Double-clic : valeur de départ." : "Double-clic : au neutre."), getLocalBounds().reduced (12, 6).removeFromBottom (15), juce::Justification::centredLeft);
}

//==============================================================================
void PageLive::Reperage::tic()
{
    const auto cq = seq.calques();
    int64_t h = seq.hostPlaying.load() ? 1 + (int64_t) std::max (0, seq.mesureJouee.load()) * 64 + std::max (0, seq.pasJoue.load()) : 0;
    for (int i = 0; i < 4; ++i)
        h = h * 8 + (cq.variation[i] ? 1 : 0) + (cq.fill[i] ? 2 : 0) + (seq.mesureCoupee (i) ? 4 : 0);
    h = h * 100 + seq.reglages().forme + cq.arc * 20;
    if (h != vu)
    {
        vu = h;
        repaint();
    }
}

void PageLive::Reperage::paint (juce::Graphics& g)
{
    const auto r = seq.reglages();
    const auto cq = seq.calques();
    const bool joue = seq.hostPlaying.load() && seq.mesureJouee.load() >= 0;
    const int mj = joue ? seq.mesureJouee.load() : 0, pj = joue ? seq.pasJoue.load() : -1;
    const int N = std::max (1, r.pas), bt = std::max (1, dds::pasParTemps (N));
    for (int i = 0; i < 4; ++i)
    {
        const auto c = mesure (i).toFloat();
        const bool ici = joue && mj % 4 == i, coupee = seq.mesureCoupee (i);
        g.setColour (ici ? couleurs::line.withAlpha (0.55f) : couleurs::background);
        g.fillRoundedRectangle (c, corner);
        g.setColour (ici ? couleurs::accent : isMouseOver() && c.contains (getMouseXYRelative().toFloat()) ? couleurs::dim : couleurs::line);
        g.drawRoundedRectangle (c.reduced (0.5f), corner, 1.0f);
        const float a = coupee ? 0.3f : 1.0f; // grisee, jamais barree
        g.setColour ((ici ? couleurs::text : couleurs::dim).withMultipliedAlpha (a));
        g.setFont (droz::ui::caps (14.0f));
        g.drawText (juce::String::charToString ((juce::juce_wchar) dds::partieDe (r.forme, i)), c.withTrimmedLeft (10.0f).withHeight (26.0f), juce::Justification::centredLeft);
        g.setFont (droz::ui::caps (8.5f));
        float x = c.getX() + 30.0f;
        for (auto [oui, nom, teinte] : { std::tuple { cq.variation[i], "VAR", couleurs::variation }, { cq.fill[i], "FILL", couleurs::fill } })
            if (oui)
            {
                g.setColour (teinte.withMultipliedAlpha (a));
                g.drawText (nom, juce::Rectangle<float> (x, c.getY(), 32.0f, 26.0f), juce::Justification::centredLeft);
                x += 32.0f;
            }
        // les pas de la mesure, celui qui joue allume
        const auto l = c.reduced (8.0f, 0.0f).withTop (c.getBottom() - 15.0f).withBottom (c.getBottom() - 7.0f);
        const float w = l.getWidth() / (float) N;
        for (int s = 0; s < N; ++s)
        {
            g.setColour (ici && s == pj ? couleurs::accent : ici && s < pj ? couleurs::accent.withAlpha (0.35f) : (s / bt % 2 == 0 ? couleurs::line.brighter (0.1f) : couleurs::line.darker (0.25f)).withMultipliedAlpha (a));
            g.fillRoundedRectangle (l.getX() + w * (float) s + 1.0f, l.getY(), std::max (1.0f, w - 2.0f), l.getHeight(), 1.0f);
        }
    }
    // l'arc : ou il en est, et sa hauteur
    const auto z = getLocalBounds().removeFromBottom (18).toFloat();
    g.setFont (droz::ui::body (11.5f));
    g.setColour (couleurs::dim);
    if (cq.arc <= 0)
    {
        g.drawText (joue ? "Mesure " + juce::String (mj + 1) + fr (" depuis le départ · arc éteint") : fr ("À l'arrêt · arc éteint"), z, juce::Justification::centredLeft);
        return;
    }
    const int la = joue ? mj % cq.arc : -1;
    g.drawText ("Arc " + juce::String (std::max (0, la) + 1) + "/" + juce::String (cq.arc), z.withWidth (72.0f), juce::Justification::centredLeft);
    const auto b = z.withTrimmedLeft (72.0f);
    const float w = b.getWidth() / (float) cq.arc;
    for (int i = 0; i < cq.arc; ++i)
    {
        const float h = juce::jlimit (0.12f, 1.0f, 0.5f + (float) dds::arcQ (cq, i));
        g.setColour (i == la ? couleurs::evolution : couleurs::evolution.withAlpha (i < la ? 0.5f : 0.22f));
        g.fillRect (b.getX() + w * (float) i, b.getBottom() - h * b.getHeight(), std::max (1.0f, w - 1.0f), h * b.getHeight());
    }
}

void PageLive::Reperage::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 4; ++i)
        if (mesure (i).contains (e.getPosition()))
            seq.basculerMesure (i);
    tic();
}

//==============================================================================
void PageLive::PadRolls::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (couleurs::background);
    g.fillRoundedRectangle (r, corner);
    g.setColour (couleurs::line.withAlpha (0.45f));
    for (int k = 1; k < 5; ++k)
        g.fillRect (r.getX() + r.getWidth() * 0.2f * (float) k, r.getY(), 1.0f, r.getHeight());
    g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f);
    g.setColour (tenu ? couleurs::fill : couleurs::line);
    g.drawRoundedRectangle (r, corner, 1.0f);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    const auto t = r.reduced (7.0f, 6.0f);
    g.drawText (fr ("↑ MONTE"), t, juce::Justification::topLeft);
    g.drawText (fr ("PLUS VITE →"), t, juce::Justification::bottomRight);
    if (tenu)
        droz::ui::dessinerPoint (g, { r.getX() + seq.padRollX.load() * r.getWidth(), r.getBottom() - seq.padRollY.load() * r.getHeight() }, couleurs::fill, 1.0f, true, 14.0f);
    else
    {
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("Tenir : ça roule"), r, juce::Justification::centred);
    }
}

void PageLive::PadRolls::mouseDrag (const juce::MouseEvent& e)
{
    tenu = true;
    seq.padRollY.store (juce::jlimit (0.0f, 1.0f, 1.0f - e.position.y / (float) std::max (1, getHeight())));
    seq.padRollX.store (juce::jlimit (0.0f, 1.0f, e.position.x / (float) std::max (1, getWidth())));
    repaint();
}

void PageLive::PadRolls::lacher()
{
    if (std::exchange (tenu, false))
        seq.padRollX.store (-1.0f);
    repaint();
}

//==============================================================================
std::vector<int> PageLive::Tuile::pistes() const
{
    if (! groupe)
        return { numero };
    std::vector<int> v;
    for (int i = 0; i < nbPistes; ++i)
        if (const auto& q = page.c.m.r.pistes[(size_t) i]; q.active != 0)
        {
            using namespace droz::kit;
            const int g = q.groupe == gKick ? 0 : q.groupe == gSnare ? 1 : q.groupe == gHats || q.groupe == gCymbales ? 2 : 3;
            if (g == numero)
                v.push_back (i);
        }
    return v;
}

void PageLive::Tuile::paint (juce::Graphics& g)
{
    static constexpr uint8_t groupeDe[] = { droz::kit::gKick, droz::kit::gSnare, droz::kit::gHats, droz::kit::gPercs1 };
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto teinte = couleurGroupe (page.c.m.r, groupe ? groupeDe[numero] : page.c.m.r.pistes[(size_t) numero].groupe);
    g.setColour (muette ? couleurs::panel : groupe ? couleurs::background.interpolatedWith (teinte, 0.2f) : couleurs::background);
    g.fillRoundedRectangle (r, corner);
    g.setColour (seule ? couleurs::text : muette ? (groupe ? teinte.withAlpha (0.5f) : couleurs::line) : isMouseOver() ? teinte.brighter (0.4f) : teinte);
    g.drawRoundedRectangle (r, corner, seule || groupe ? 2.0f : 1.25f);
    const auto t = getLocalBounds().reduced (10, 7);
    if (groupe)
    {
        static constexpr const char* noms[] = { "Kick", "Snares", "Hats", "Percs" };
        g.setColour (seule ? couleurs::text : muette ? couleurs::dim : teinte);
        g.setFont (droz::ui::caps (14.0f));
        g.drawText (droz::ui::upper (noms[numero]), getLocalBounds().withTrimmedBottom (muette || seule ? 12 : 0), juce::Justification::centred, false);
        if (muette || seule)
        {
            g.setFont (droz::ui::body (11.0f));
            g.drawText (fr (seule ? "seuls" : "coupés"), t, juce::Justification::centredBottom, false);
        }
        return;
    }
    g.setColour (muette ? couleurs::dim : couleurs::text);
    g.setFont (droz::ui::body (13.0f));
    g.drawFittedText (fr (droz::kit::info (page.c.m.r.pistes[(size_t) numero].son).nom), t.withHeight (18), juce::Justification::centredLeft, 1, 0.8f);
    if (muette || seule)
    {
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr (seule ? "seule" : "coupée"), t, juce::Justification::bottomLeft);
        return;
    }
    const auto b = t.toFloat().removeFromBottom (4.0f);
    g.setColour (couleurs::line);
    g.fillRoundedRectangle (b, 2.0f);
    if (niveau > 0.02f)
    {
        g.setColour (teinte);
        g.fillRoundedRectangle (b.withWidth (std::max (4.0f, b.getWidth() * niveau)), 2.0f);
    }
}

void PageLive::Tuile::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        page.startTimer (groupe ? nbPistes + numero : numero, 260);
}

void PageLive::Tuile::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    page.stopTimer (groupe ? nbPistes + numero : numero);
    if (std::exchange (seule, false))
        for (int i : pistes())
            page.poser (page.c.p.parametre (i, "solo"), 0.0f);
    else if (page.isShowing())
        for (int i : pistes())
            page.poser (page.c.p.parametre (i, "coupe"), muette ? 0.0f : 1.0f);
    tic();
    repaint();
}

void PageLive::Tuile::tic()
{
    const auto l = pistes();
    const bool m = ! l.empty() && std::all_of (l.begin(), l.end(), [this] (int i) { return page.c.p.parametre (i, "coupe")->getValue() > 0.5f; });
    const float x = groupe ? 0.0f : std::clamp (1.0f + droz::gainToDb (page.c.p.moteur.vues.cretes[(size_t) numero].load(), -48.0f) / 48.0f, 0.0f, 1.0f);
    if (std::abs (x - niveau) > 0.015f || m != muette)
    {
        niveau = x;
        muette = m;
        repaint();
    }
}

//==============================================================================
namespace
{
Pousse::Dessin repere (droz::reperes::Repere q)
{
    return [q] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) { droz::reperes::dessinerRepere (g, r, q, c); };
}
} // namespace

PageLive::PageLive (Contexte& contexte)
    : Page (contexte), seq (*contexte.p.seq), drop ("Drop", couleurs::accent, repere (droz::reperes::Repere::drop), false),
      freeze ("Freeze", couleurs::variation, [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour t) { droz::ui::dessinerFlocon (g, r, t); }, false),
      fill ("Fill", couleurs::fill, repere (droz::reperes::Repere::fill), true), roll ("Roll", couleurs::evolution, repere (droz::reperes::Repere::roll), true),
      build ("Build", couleurs::text, repere (droz::reperes::Repere::base), false)
{
    using R = droz::reperes::Repere;
    auto& ds = seq.apvts;
    drop.setTooltip (fr ("Lance un drop : la montée part à la mesure suivante, puis l'impact. Un second appui annule."));
    drop.onClick = [this] { seq.demanderDrop(); };
    freeze.setTooltip (fr ("Fige et boucle ce qui vient de jouer. Rien de nouveau n'entre tant qu'il tient."));
    freeze.onClick = [this] { auto* p = seq.apvts.getParameter ("freeze"); poser (p, p->getValue() > 0.5f ? 0.0f : 1.0f); };
    fill.setTooltip (fr ("Tant que tu tiens, le batteur part en fill, avec toutes les pistes, même pendant un Build."));
    fill.tenir = [this] (bool oui) { seq.fillTenu = oui; };
    roll.setTooltip (fr ("Tant que tu tiens, ça roule : sur le hat, ou sur la piste choisie dessous. Marche aussi pendant un Build. Le pad « Rolls » change la vitesse sous la main."));
    roll.tenir = [this] (bool oui) {
        if (oui)
            seq.padRollY.store (0.75f);
        seq.padRollX.store (oui ? (float) (c.p.nbRolls.load() - 2) * 0.25f : -1.0f);
    };
    build.setTooltip (fr ("Quelques sons seulement, la partie A, sans fill, variation, arc ni crash. Monte les étapes pour faire entrer les autres. Un second appui, ou l'impact d'un drop, rend les séquences complètes."));
    build.onClick = [this] {
        c.p.basculerBuild();
        c.dire (c.p.buildActif() ? "Build : " + fr (PluginProcessor::nomEtape (c.p.cheminBuild.load(), c.p.etapeBuild.load())) + fr (". Un second appui rend les séquences complètes.") : fr ("Séquences complètes."));
    };
    montee.relier (ds.getParameter ("drop_montee"), fr ("Montée"), 72, { { 0, "1 mesure" }, { 1, "2 mesures" }, { 2, "4 mesures" }, { 3, "8 mesures" }, { 4, "16 mesures" }, { 5, "32 mesures" } }, fr ("Longueur de la montée du drop."), couleurs::accent);
    respiration.relier (ds.getParameter ("drop_respiration"), "Respiration", 72, { { 0, "Aucune" }, { 1, fr ("½ temps") }, { 2, "1 temps" }, { 3, "2 temps" }, { 4, "1 mesure" } }, fr ("Le trou juste avant l'impact. Se change pendant la montée."), couleurs::accent);
    intensite.relier (ds.getParameter ("drop_intensite"), "Force", 72, { { 1, fr ("1 · on le devine") }, { 2, fr ("2 · léger") }, { 3, fr ("3 · net") }, { 4, fr ("4 · fort") }, { 5, fr ("5 · abusé") } }, fr ("Force du drop."), couleurs::accent);
    longueurFreeze.relier (ds.getParameter ("freeze_longueur"), "Freeze", 72, { { 4, fr ("½ temps") }, { 5, "1 temps" }, { 6, "2 temps" }, { 0, fr ("½ mesure") }, { 1, "1 mesure" }, { 2, "2 mesures" }, { 3, "4 mesures" } }, fr ("Longueur de la boucle du freeze."), couleurs::variation);
    std::vector<std::pair<int, juce::String>> l;
    for (int i = 0; i < PluginProcessor::nbChemins; ++i)
        l.push_back ({ i, fr (PluginProcessor::nomChemin (i)) });
    chemin.relier ([this] { return c.p.cheminBuild.load(); }, [this] (int v) { c.p.reglerBuild (v, c.p.etapeBuild.load()); relierEtapes(); }, "Chemin", 50, l, fr ("L'ordre dans lequel les sons entrent pendant un Build."));
    relierEtapes();
    rouleur.relier ([this] { return c.p.rouleur.load(); }, [this] (int v) { c.p.reglerRouleur (v); }, "Roll", 50,
                    { { PluginProcessor::rHat, "Hat" }, { PluginProcessor::rSnare, "Snare" }, { PluginProcessor::rKick, "Kick" }, { PluginProcessor::rPercs, "Percus" }, { PluginProcessor::rSnareHat, "Snare + hat" }, { PluginProcessor::rTourne, fr ("Tour à tour") } },
                    fr ("Ce que Roll fait rouler. Percus et Tour à tour changent de piste à chaque temps."), couleurs::evolution);
    nbRolls.relier ([this] { return c.p.nbRolls.load(); }, [this] (int v) {
                        c.p.reglerNbRolls (v);
                        if (roll.isDown()) // tenu en ce moment : il suit
                            seq.padRollX.store ((float) (v - 2) * 0.25f);
                    }, "Nombre", 50, { { 2, fr ("× 2 par pas") }, { 3, fr ("× 3 par pas") }, { 4, fr ("× 4 par pas") }, { 6, fr ("× 6 par pas") } }, fr ("Combien de coups Roll joue dans chaque pas."), couleurs::evolution);

    varier.setTooltip (fr ("Une autre idée : le pattern, les sons, ou les deux (« Agit sur »)."));
    varier.onClick = [this] { inventer (PluginProcessor::gVarier); };
    biblio.setTooltip (fr ("Choisir un pattern ou un kit. Il tombe à la même bascule que les mémoires."));
    biblio.onClick = [this] { if (c.ouvrirCartes) c.ouvrirCartes (c.p.porteeVarier.load() == PluginProcessor::pSons); };
    static constexpr const char* nomsGestes[] = { "Développer", "Contraster", "Dépouiller" };
    static constexpr const char* aidesGestes[] = { "Un cran plus haut : le motif s'enrichit, les sons s'ouvrent un peu.", "L'autre idée : même style, motif opposé, sons un peu à l'inverse.", "L'essentiel seulement : moins de coups, sons plus courts et plus sombres." };
    static constexpr R reperesGestes[] = { R::developper, R::contraster, R::depouiller };
    for (size_t i = 0; i < gestes.size(); ++i)
    {
        gestes[i].repere = reperesGestes[i];
        gestes[i].setButtonText (fr (nomsGestes[i]));
        gestes[i].setTooltip (fr (aidesGestes[i]));
        gestes[i].onClick = [this, i] { inventer ((PluginProcessor::Geste) ((int) i + 1)); };
        addAndMakeVisible (gestes[i]);
    }
    avant.setTooltip (fr ("Revient à l'idée d'avant, pattern et sons. Si une idée attend encore, elle est oubliée."));
    avant.onClick = [this] { c.dire (fr (c.p.avantLive() ? "Revenu à l'idée d'avant." : "Rien avant.")); };
    portee.regler ("Agit sur", 56, { "Tout", "Pattern", "Sons" }, [this] { return c.p.porteeMemoire.load(); }, [this] (int i) { c.p.porteeMemoire = c.p.porteeVarier = i; });
    portee.setTooltip (fr ("Ce que changent les boutons du dessus et le rappel d'une mémoire : le pattern et les sons, ou l'un des deux."));
    bascule.relier (ds.getParameter ("bascule"), fr ("Tombe à"), 56, { "Temps", "Mesure", fr ("Séquence"), "Cosmo" });
    bascule.setTooltip (fr ("Quand la nouvelle idée ou la mémoire entre : au temps, à la mesure, au cycle, ou comme le dit Cosmogony."));
    reprendre.regler ("Macros", 46, { "Non", "Oui" }, [this] { return c.p.rappelMacros.load() ? 1 : 0; }, [this] (int i) { c.p.rappelMacros = i == 1; });
    reprendre.setTooltip (fr ("Une mémoire rangée ici garde aussi la position des macros. Oui : la rappeler les remet. Non : elles restent où elles sont."));
    memoires.titre = false;
    memoires.reserve = 690.0f;
    memoires.macrosDe = [this] (int i) { return c.p.memoireAvecMacros (i); };
    memoires.kitDe = [this] (int i) { return c.p.memoireAvecSons (i); };
    memoires.setTooltip (fr ("Case vide : y ranger le pattern, le kit et les macros. Pleine : la rappeler. Maj + clic : écraser. Alt + clic : vider. Clic droit : nom et couleur."));

    layouts.setTooltip (fr ("Les huit macros, les quatre pads et le ressort de cette page : charger un layout, ou garder celui-ci. Les réglages ne bougent pas."));
    layouts.onClick = [this] { menuLayouts(); };
    neutre.setButtonText ("Neutre");
    neutre.setTooltip (fr ("Toutes les macros au neutre, même celles qui ne sont pas montrées. Les raccourcis (↔) reviennent à leur valeur de départ, sauf le swing, qui vient du style."));
    neutre.onClick = [this] { c.p.neutreLive(); c.dire ("Macros au neutre."); };
    ressort.setClickingTogglesState (true);
    ressort.taille = 20.0f;
    ressort.setColour (juce::TextButton::buttonOnColourId, couleurs::variation);
    ressort.setTooltip (fr ("Allumé : un pad lâché revient au neutre. Éteint : il reste où tu l'as laissé."));
    ressort.onClick = [this] { c.p.changerMontre ([this] (live::Montre& m) { m.ressort = ressort.getToggleState(); }); };

    reperage.setTooltip (fr ("Où on en est : la mesure et le pas qui jouent, et l'arc. Toucher une mesure : la couper, ou la rendre."));
    lienEvolution = std::make_unique<AttacheSlider> (ds, "evolution", evolution);
    lienOrnements = std::make_unique<AttacheSlider> (ds, "variation", ornements);
    evolution.setTooltip (fr ("Évolution : ce qui change à chaque cycle. 0 : rien ne bouge. Le même réglage que dans l'onglet Règles."));
    ornements.setTooltip (fr ("Ornements : ce que les mesures « Var » ajoutent. Le même réglage que dans l'onglet Règles."));
    lienIntensite = std::make_unique<AttacheSlider> (ds, "intensite_visee", intensiteVisee);
    intensiteVisee.setDoubleClickReturnValue (true, 3.0);
    intensiteVisee.setTooltip (fr ("Intensité : vers quel niveau va Varier, de 1 (groove nu) à 5 (sommet). Le même réglage que sur la page Séquences."));
    intensiteVisee.onValueChange = [this] { repaint (zMem); };
    addAndMakeVisible (intensiteVisee);
    for (auto* q : { &evolution, &ornements })
        q->setPopupDisplayEnabled (true, true, this);
    garder.setButtonText ("Garder");
    garder.setTooltip (fr ("Écrit dans la grille ce que l'évolution joue en ce moment."));
    garder.onClick = [this] { c.dire (fr (seq.garderEvolution() ? "Le pattern du moment est gardé." : "Rien à garder : l'évolution n'a encore rien changé.")); };
    revenir.setButtonText (fr ("Départ"));
    revenir.setTooltip (fr ("Oublie ce que l'évolution a changé : le pattern de départ revient tout de suite."));
    revenir.onClick = [this] { seq.oublierEvolution(); c.dire (fr ("Retour au pattern de départ.")); };
    addChildComponent (bulle);

    for (auto* q : std::initializer_list<juce::Component*> { &reperage, &evolution, &ornements, &garder, &revenir, &nbRolls, &drop, &freeze, &fill, &roll, &build, &montee, &respiration, &intensite, &longueurFreeze, &chemin, &etape, &rouleur, &layouts, &varier, &biblio, &avant, &memoires, &portee, &bascule, &reprendre,
                                                              &neutre, &ressort, &dropMacro, &fillMacro, &dropDose, &fillDose })
        addAndMakeVisible (*q);

    for (auto [b, dose, ld, nom, aide] : { std::tuple { &dropMacro, &dropDose, &lienDropDose, "drop", "La macro que la montée d'un drop pousse petit à petit, et lâche à l'impact. Plus le drop est fort, plus elle va loin." },
                                          { &fillMacro, &fillDose, &lienFillDose, "fill", "La macro que chaque fill pousse, un peu autrement à chaque fois." } })
    {
        b->setTooltip (fr (aide));
        b->choisi = [this, id = "live_" + juce::String (nom) + "_macro"] (int m) { auto* p = c.p.apvts.getParameter (id); poser (p, p->convertTo0to1 ((float) (m + 1))); };
        *ld = std::make_unique<AttacheSlider> (c.p.apvts, "live_" + juce::String (nom) + "_dose", *dose);
        dose->setTooltip (fr ("De combien, à gauche dans l'autre sens. Double-clic : dose de départ."));
        dose->setPopupDisplayEnabled (true, true, this);
    }
    for (int i = 0; i < nbM; ++i)
    {
        auto& q = potards[(size_t) i];
        q = std::make_unique<Potard> (*this);
        q->choix.choisi = [this, i] (int m) {
            if (m >= 0)
                c.p.montrerMacro (i, m);
            rafraichir();
        };
        addAndMakeVisible (*q);
    }
    padMontre.fill (-1);
    for (int k = 0; k < nbP; ++k)
    {
        auto& b = choixPads[(size_t) k];
        b = std::make_unique<ChoixMacro> (ChoixMacro::pad);
        b->setTooltip (fr ("Le pad à cette place. Clic : tous les pads, avec ce que fait chaque axe."));
        b->choisi = [this, k] (int m) {
            if (m < 0)
                return;
            c.p.changerMontre ([=] (live::Montre& v) { v.p[(size_t) k] = (int8_t) m; });
            montrerPad (k, m);
        };
        addAndMakeVisible (*b);
        auto& pad = pads[(size_t) k];
        pad.lache = [this, k] {
            if (const int m = padMontre[(size_t) k]; ressort.getToggleState() && m >= 0 && m != live::padRolls)
                for (int axe = 0; axe < 2; ++axe)
                {
                    const int rang = live::rangMacro (axe == 0 ? live::padsLive[m].x : live::padsLive[m].y);
                    auto* q = c.p.apvts.getParameter (PluginProcessor::idLive (rang));
                    // un raccourci revient ou il etait : c'est un reglage du morceau, pas un effet
                    poser (q, live::raccourci (rang) != nullptr ? pads[(size_t) k].avant[(size_t) axe] : q->getDefaultValue());
                }
        };
        pad.prend = [this, k] {
            if (const int m = padMontre[(size_t) k]; m >= 0 && m != live::padRolls)
                pads[(size_t) k].avant = { c.p.apvts.getParameter (PluginProcessor::idLive (live::rangMacro (live::padsLive[m].x)))->getValue(),
                                           c.p.apvts.getParameter (PluginProcessor::idLive (live::rangMacro (live::padsLive[m].y)))->getValue() };
        };
        addChildComponent (pad);
        auto& pr = padsRolls[(size_t) k];
        pr = std::make_unique<PadRolls> (seq);
        pr->setTooltip (fr ("Tenir : la piste choisie à côté de « Roll » roule. À droite : plus vite. En haut : ça monte, en bas ça descend."));
        addChildComponent (*pr);
    }
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& t = tuiles[(size_t) i];
        t = std::make_unique<Tuile> (*this, i, false);
        t->setTooltip (fr ("Toucher : couper ou rendre la piste. Tenir : elle joue seule tant que tu tiens."));
        addChildComponent (*t);
    }
    static constexpr const char* aidesGroupes[] = { "Tous les kicks", "Snares, claps et rims", "Hats, ride et crash", "Toutes les percussions" };
    for (int i = 0; i < nbGroupes; ++i)
    {
        auto& t = groupes[(size_t) i];
        t = std::make_unique<Tuile> (*this, i, true);
        t->setTooltip (fr (aidesGroupes[i]) + fr (". Toucher : couper ou rendre. Tenir : seuls tant que tu tiens."));
        addAndMakeVisible (*t);
    }
}

void PageLive::relierEtapes()
{
    cheminVu = c.p.cheminBuild.load();
    std::vector<std::pair<int, juce::String>> l;
    for (int i = 0; i < PluginProcessor::nbEtapes; ++i)
        l.push_back ({ i, juce::String (i + 1) + fr (" · ") + fr (PluginProcessor::nomEtape (cheminVu, i)) });
    etape.relier ([this] { return c.p.etapeBuild.load(); }, [this] (int v) { c.p.reglerBuild (c.p.cheminBuild.load(), v); }, fr ("Étape"), 50, l, fr ("Où en est le Build : chaque étape ajoute des sons. La cinquième joue toutes les pistes, sans crash, fill ni variation."));
}

//==============================================================================
// Un layout tient dans une ligne : les macros par leur nom stable, les pads par leur rang, le ressort
juce::String PageLive::layoutEnCours() const
{
    const auto v = c.p.montre();
    juce::StringArray t;
    for (const int m : v.m)
        t.add (m >= 0 ? live::macros[m].id : "-");
    for (const int q : v.p)
        t.add (juce::String (q));
    t.add (v.ressort ? "1" : "0");
    return t.joinIntoString (" ");
}

void PageLive::poserLayout (const juce::String& texte)
{
    const auto t = juce::StringArray::fromTokens (texte, " ", "");
    live::Montre v;
    if (t.size() != nbM + nbP + 1)
        return c.dire (fr ("Ce layout ne se lit pas : rien n'a changé."));
    for (int i = 0; i < nbM; ++i)
        if (const int r = live::macroActuelle (live::rangMacro (t[i].toRawUTF8())); r >= 0)
            v.m[(size_t) i] = (int8_t) r;
    for (size_t i = 0; i < v.m.size(); ++i) // jamais deux fois la meme
        while (std::find (v.m.begin(), v.m.begin() + (int) i, v.m[i]) != v.m.begin() + (int) i)
            v.m[i] = (int8_t) live::macroVoisine (v.m[i], 1);
    for (int i = 0; i < nbP; ++i)
        v.p[(size_t) i] = live::padActuel[juce::jlimit (0, live::nbPadsLive - 1, t[nbM + i].getIntValue())];
    v.ressort = t[nbM + nbP] == "1";
    c.p.changerMontre ([&v] (live::Montre& m) { m = v; });
    rafraichir();
}

bool PageLive::garderLayout (const juce::String& nom)
{
    const auto t = layoutEnCours();
    return rangement.changer ([&] (Rangement& r) { r.noms[nom] = t; });
}

void PageLive::menuLayouts()
{
    rangement.lire();
    juce::StringArray noms;
    for (const auto& [nom, t] : rangement.noms)
        noms.add (nom);
    const auto ici = layoutEnCours();
    juce::PopupMenu m, retirer;
    m.addSectionHeader ("Droz");
    for (int i = 0; i < (int) std::size (live::layoutsDroz); ++i)
        m.addItem (50 + i, fr (live::layoutsDroz[i].nom) + " : " + fr (live::layoutsDroz[i].idee), true, ici == live::layoutsDroz[i].texte);
    m.addSectionHeader (fr ("Les miens"));
    for (int i = 0; i < noms.size(); ++i)
    {
        m.addItem (100 + i, noms[i], true, rangement.noms[noms[i]] == ici);
        retirer.addItem (10000 + i, noms[i]);
    }
    m.addItem (1, fr ("Layout de départ"));
    m.addSeparator();
    m.addItem (2, fr ("Garder celui-ci…"));
    if (! noms.isEmpty())
        m.addSubMenu ("Supprimer", retirer);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (layouts), [moi = juce::Component::SafePointer<PageLive> (this), noms] (int r) {
        if (moi == nullptr || r <= 0)
            return;
        auto& p = *moi;
        if (r == 1)
        {
            p.c.p.changerMontre ([] (live::Montre& v) { v = {}; });
            p.rafraichir();
        }
        else if (r == 2)
            p.nommerLayout();
        else if (r >= 50 && r < 50 + (int) std::size (live::layoutsDroz))
        {
            p.poserLayout (live::layoutsDroz[r - 50].texte);
            p.c.dire ("Layout : " + fr (live::layoutsDroz[r - 50].nom));
        }
        else if (r >= 10000)
            p.rangement.changer ([&] (Rangement& q) { q.noms.erase (noms[r - 10000]); });
        else
        {
            p.poserLayout (p.rangement.noms[noms[r - 100]]);
            p.c.dire ("Layout : " + noms[r - 100]);
        }
    });
}

void PageLive::nommerLayout()
{
    if (fenetreNom != nullptr)
        return;
    auto* f = new juce::AlertWindow (fr ("Garder ce layout"), fr ("Un nom déjà pris est remplacé."), juce::MessageBoxIconType::NoIcon, this);
    f->setLookAndFeel (&getLookAndFeel());
    f->addTextEditor ("nom", {});
    f->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    f->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    fenetreNom = f;
    f->enterModalState (true, juce::ModalCallbackFunction::create ([moi = juce::Component::SafePointer<PageLive> (this), fen = juce::Component::SafePointer<juce::AlertWindow> (f)] (int r) {
        if (moi == nullptr || fen == nullptr || r != 1)
            return;
        if (const auto nom = fen->getTextEditorContents ("nom").trim(); nom.isNotEmpty())
            moi->c.dire (moi->garderLayout (nom) ? fr ("Layout gardé : ") + nom : fr ("Le layout n'a pas pu être écrit sur le disque."));
    }), true);
}

void PageLive::inventer (PluginProcessor::Geste g)
{
    static constexpr const char* fait[] = { "Varié", "Développé", "Contrasté", "Dépouillé" };
    static constexpr const char* quoi[] = { "pattern et sons", "le pattern", "les sons" };
    if (! c.p.transformer (g))
        return c.dire (fr ("Toutes les pistes sont au cadenas : rien ne change."));
    c.dire (fr (fait[g]) + " : " + fr (quoi[juce::jlimit (0, 2, c.p.porteeVarier.load())]) + fr (seq.memoireArmee() == SeqProcessor::caseIdee ? ", à la prochaine bascule. Avant revient." : ". Avant revient."));
}

void PageLive::poser (juce::RangedAudioParameter* p, float v01)
{
    if (p == nullptr || juce::exactlyEqual (p->getValue(), v01))
        return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (v01);
    p->endChangeGesture();
}

void PageLive::timerCallback (int rang)
{
    stopTimer (rang);
    auto& t = tuile (rang);
    t.seule = true;
    for (int i : t.pistes())
        poser (c.p.parametre (i, "solo"), 1.0f);
    t.repaint();
}

void PageLive::lacher()
{
    seq.fillTenu = false;
    seq.padRollX.store (-1.0f);
    for (int i = 0; i < nbPistes + nbGroupes; ++i)
    {
        stopTimer (i);
        if (std::exchange (tuile (i).seule, false))
            for (int k : tuile (i).pistes())
                poser (c.p.parametre (k, "solo"), 0.0f);
    }
    for (auto& r : padsRolls)
        r->lacher();
}

void PageLive::montrerPad (int k, int m)
{
    if (m < 0 || m == padMontre[(size_t) k])
        return;
    padMontre[(size_t) k] = m;
    const bool rolls = m == live::padRolls;
    auto& pad = pads[(size_t) k];
    padsRolls[(size_t) k]->lacher();
    padsRolls[(size_t) k]->setVisible (rolls);
    pad.setVisible (! rolls);
    choixPads[(size_t) k]->montrer (m);
    if (rolls)
        return;
    const auto &x = live::macros[live::rangMacro (live::padsLive[m].x)], &y = live::macros[live::rangMacro (live::padsLive[m].y)];
    pad.couleur = teinteDe (x);
    pad.setAxes (c.p.apvts.getParameter ("live_" + juce::String (x.id)), titre (x.nom), c.p.apvts.getParameter ("live_" + juce::String (y.id)), titre (y.nom));
    pad.setTooltip (fr ("→ ") + fr (x.nom) + " : " + fr (x.aide) + fr ("\n↑ ") + fr (y.nom) + " : " + fr (y.aide) + fr ("\nDouble-clic : au neutre."));
}

void PageLive::rafraichir()
{
    const auto v = c.p.montre();
    for (int i = 0; i < nbM; ++i)
        potards[(size_t) i]->montrer (v.m[(size_t) i]);
    for (int k = 0; k < nbP; ++k)
        montrerPad (k, v.p[(size_t) k]);
    ressort.setToggleState (v.ressort, juce::dontSendNotification);

    // Les groupes, puis les pistes dans leur ordre, quatre par rangee
    auto z = zPistes.reduced (12).withTrimmedTop (26);
    const int e = 6, w = (z.getWidth() - 3 * e) / 4;
    auto hg = z.removeFromTop (58);
    z.removeFromTop (12);
    for (int i = 0; i < nbGroupes; ++i)
    {
        groupes[(size_t) i]->setBounds (hg.getX() + i * (w + e), hg.getY(), w, hg.getHeight());
        groupes[(size_t) i]->repaint();
    }
    const auto o = c.ordre();
    for (auto& t : tuiles)
        t->setVisible (std::find (o.begin(), o.end(), t->numero) != o.end());
    const int h = (z.getHeight() - 3 * e) / 4;
    for (size_t i = 0; i < o.size(); ++i)
    {
        auto& t = *tuiles[(size_t) o[i]];
        t.setBounds (z.getX() + (int) (i % 4) * (w + e), z.getY() + (int) (i / 4) * (h + e), w, h);
        t.repaint();
    }
}

void PageLive::tic()
{
    const int ph = seq.dropPhase.load();
    const float part = juce::jlimit (0.0f, 1.0f, seq.dropProgression.load());
    drop.etat (ph == 1 || ph == 2 || ph == 3, ph == 1 ? 0.08f + 0.9f * part : 1.0f, ph == 4 || ph == 2);
    freeze.etat (seq.apvts.getRawParameterValue ("freeze")->load() > 0.5f);
    fill.etat (seq.fillTenu.load());
    roll.etat (seq.padRollX.load() >= 0.0f);
    build.etat (c.p.buildActif());
    if (c.p.cheminBuild.load() != cheminVu)
        relierEtapes();
    for (auto* q : { &montee, &respiration, &intensite, &longueurFreeze, &chemin, &etape, &rouleur, &nbRolls })
        q->tic();
    reperage.tic();
    {
        int dessus = -1;
        for (int i = 0; i < nbM; ++i)
            if (const auto& q = *potards[(size_t) i]; q.macro >= 0 && q.isMouseOver (true) && ! q.choix.isMouseButtonDown())
                dessus = i;
        bulle.montrer (dessus < 0 ? -1 : potards[(size_t) dessus]->macro, dessus < 0 ? juce::Rectangle<int>() : potards[(size_t) dessus]->getBounds(), getLocalBounds());
    }
    for (auto* q : { &portee, &bascule, &reprendre })
        q->tic();
    if (const auto v = c.p.montre(); v.m != montreVu.m || v.p != montreVu.p || v.ressort != montreVu.ressort) // la tablette les change aussi
    {
        montreVu = v;
        rafraichir();
    }
    for (auto [b, id] : { std::pair { &dropMacro, "live_drop_macro" }, { &fillMacro, "live_fill_macro" } })
        b->montrer (juce::roundToInt (c.p.apvts.getRawParameterValue (id)->load()) - 1);
    memoires.repaint();
    for (auto& q : potards)
        if (q->macro >= 0)
            if (const float v = c.p.valeursLive[(size_t) q->macro].load(); std::abs (v - q->entendue) > 0.01f)
            {
                q->entendue = v;
                q->repaint (0, 118, q->getWidth(), 6);
            }
    for (auto& p : pads)
        if (p.isVisible())
            p.suivre();
    for (auto& t : tuiles)
        if (t->isVisible())
            t->tic();
    for (auto& t : groupes)
        t->tic();
}

void PageLive::resized()
{
    // Trois rangees : pousser et choisir, tourner, toucher
    auto r = getLocalBounds();
    const int e = 12;
    auto haut = r.removeFromTop (274);
    r.removeFromTop (e);
    zMacros = r.removeFromTop (174); // 02/01/2027, Zomban : plus basse, ce que fait une macro se lit sous la souris
    r.removeFromTop (e);
    zPistes = r.removeFromRight (590);
    r.removeFromRight (e);
    zVisu = r.removeFromBottom (128);
    r.removeFromBottom (e);
    zPads = r;
    zPousser = haut.removeFromLeft (470);
    haut.removeFromLeft (e);
    zMem = haut;

    auto d = zPousser.reduced (e);
    d.removeFromTop (18);
    auto l = d.removeFromTop (104);
    int k = 0;
    for (auto* q : { &drop, &freeze, &fill, &roll, &build })
        q->setBounds (l.getX() + 90 * k++, l.getY(), 86, l.getHeight());
    d.removeFromTop (12);
    auto g = d.removeFromLeft (222);
    d.removeFromLeft (16);
    k = 0;
    for (auto* q : { &montee, &respiration, &intensite, &longueurFreeze })
        q->setBounds (g.getX(), g.getY() + 30 * k++, g.getWidth(), 26);
    k = 0;
    for (auto* q : { &chemin, &etape, &rouleur, &nbRolls })
        q->setBounds (d.getX(), d.getY() + 30 * k++, d.getWidth(), 26);

    auto m = zMem.reduced (e, 10);
    l = m.removeFromTop (32);
    intensiteVisee.setBounds (l.removeFromLeft (226).withTrimmedLeft (60).withTrimmedRight (28).withSizeKeepingCentre (138, 22));
    juce::Component* rangee[] = { &varier, &biblio, &gestes[0], &gestes[1], &gestes[2], &avant };
    const int wb = (l.getWidth() - 5 * 6) / 6;
    for (int i = 0; i < 6; ++i)
        rangee[i]->setBounds (l.getX() + i * (wb + 6), l.getY(), wb, l.getHeight());
    m.removeFromTop (10);
    memoires.setBounds (m);
    memoires.toBack();
    portee.setBounds (m.getX(), m.getY(), 56 + 186, 26);
    bascule.setBounds (m.getX() + 256, m.getY(), 56 + 240, 26);
    reprendre.setBounds (m.getX() + 566, m.getY(), 46 + 72, 26);

    auto z = zMacros.reduced (e, 8);
    auto t = z.removeFromTop (26);
    layouts.setBounds (t.getX() + 288, t.getY(), 104, 26);
    neutre.setBounds (t.removeFromRight (100));
    t.removeFromRight (24);
    fillDose.setBounds (t.removeFromRight (100));
    fillMacro.setBounds (t.removeFromRight (136).withTrimmedRight (6));
    t.removeFromRight (74);
    dropDose.setBounds (t.removeFromRight (100));
    dropMacro.setBounds (t.removeFromRight (136).withTrimmedRight (6));
    z.removeFromTop (6);
    for (int i = 0; i < nbM; ++i)
        potards[(size_t) i]->setBounds (z.getX() + z.getWidth() * i / nbM, z.getY(), z.getWidth() / nbM, z.getHeight());

    auto v = zVisu.reduced (e, 10);
    auto cote = v.removeFromRight (236);
    v.removeFromRight (18);
    reperage.setBounds (v.withTrimmedTop (22));
    cote.removeFromTop (4);
    for (auto* q : { &evolution, &ornements })
        q->setBounds (cote.removeFromTop (34).withTrimmedLeft (76).withSizeKeepingCentre (160, 22));
    cote.removeFromTop (6);
    garder.setBounds (cote.removeFromTop (26).removeFromLeft (115));
    revenir.setBounds (garder.getBounds().translated (121, 0));

    auto p = zPads.reduced (e, 8);
    ressort.setBounds (p.removeFromTop (26).removeFromRight (110));
    p.removeFromTop (6);
    const int wp = (p.getWidth() - 3 * 8) / nbP;
    for (int i = 0; i < nbP; ++i)
    {
        juce::Rectangle<int> q { p.getX() + i * (wp + 8), p.getY(), wp, p.getHeight() };
        choixPads[(size_t) i]->setBounds (q.removeFromTop (26));
        q.removeFromTop (4);
        pads[(size_t) i].setBounds (q);
        padsRolls[(size_t) i]->setBounds (q);
    }
    rafraichir();
}

void PageLive::paint (juce::Graphics& g)
{
    for (const auto& z : { zPousser, zMem, zMacros, zPads, zVisu, zPistes })
        droz::ui::drawPanel (g, z);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    auto t = [&g] (const char* s, juce::Rectangle<int> z, int haut = 8) { g.drawText (titre (s), z.getX() + 12, z.getY() + haut, 200, 24, juce::Justification::centredLeft); };
    t ("À pousser", zPousser, 4);
    t ("Macros", zMacros);
    t ("Pads", zPads);
    t ("Où on en est", zVisu, 6);
    t ("Pistes", zPistes, 7);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (fr ("toucher : couper  ·  tenir : seule"), zPistes.reduced (12, 7).removeFromTop (24), juce::Justification::centredRight);
    for (auto [q, nom] : { std::pair { &evolution, "Évolution" }, { &ornements, "Ornements" } })
        g.drawText (fr (nom), q->getX() - 76, q->getY(), 72, q->getHeight(), juce::Justification::centredLeft);
    g.drawText (fr ("Intensité"), intensiteVisee.getX() - 60, intensiteVisee.getY(), 58, intensiteVisee.getHeight(), juce::Justification::centredLeft);
    g.setColour (couleurs::text);
    g.drawText (juce::String (juce::roundToInt (intensiteVisee.getValue())), intensiteVisee.getRight(), intensiteVisee.getY(), 18, intensiteVisee.getHeight(), juce::Justification::centredRight);
    g.setColour (couleurs::dim);
    g.drawText ("Le drop pousse", dropMacro.getX() - 106, dropMacro.getY(), 100, 26, juce::Justification::centredRight);
    g.drawText ("les fills", fillMacro.getX() - 66, fillMacro.getY(), 60, 26, juce::Justification::centredRight);
    auto l = juce::Rectangle<int> (zMacros.getX() + 90, zMacros.getY() + 8, 200, 24);
    for (auto [teinte, nom] : { std::pair { couleurs::variation, "le jeu" }, { couleurs::accent, "le son" }, { couleurs::hauteur, "l'espace" } })
    {
        g.setColour (teinte);
        g.fillEllipse ((float) l.getX(), (float) l.getCentreY() - 2.5f, 5.0f, 5.0f);
        g.setColour (couleurs::dim);
        g.drawText (nom, l.withTrimmedLeft (10), juce::Justification::centredLeft);
        l.removeFromLeft (64);
    }
}
} // namespace ddm::ui
