#include "PluginEditor.h"

#include <droz/univers.h>
#include "LienCompost.h"
#include "GrilleEdition.h"

#include <thread>

namespace colours = droz::ui::colours;
namespace metrics = droz::ui::metrics;

namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

constexpr int W = PluginProcessor::baseWidth, H = PluginProcessor::baseHeight;
const juce::Rectangle<int> zoneTonalite { 16, 92, 604, 116 };
const juce::Rectangle<int> zoneDrop { 16, 218, 604, 112 };
const juce::Rectangle<int> zoneEnergie { 16, 340, 604, 326 };
const juce::Rectangle<int> zoneSnapshots { 636, 92, 348, 300 };
const juce::Rectangle<int> zonePartie { 636, 402, 348, 264 };
const juce::Rectangle<int> zoneGrille { 16, 676, 968, 188 };

/** Couleurs du Drum Sequencer (memes valeurs, meme usage). */
namespace pal
{
const juce::Colour bouton { 0xff2c3137 }, boutonOn { 0xff4a525b }, boutonOnLine { 0xffc9ced3 }, survol { 0xff5a626b };
const juce::Colour orange { 0xffffa43a }, marche { 0xff2b3036 }, padPlein { 0xff30353b }, bleu { 0xff3fc1d9 };
const juce::Colour bus[droz::boson::nbBus] = {
    juce::Colour (0xfff2262e), juce::Colour (0xffff7a1a), juce::Colour (0xfff2c94c), juce::Colour (0xffb08560),
    juce::Colour (0xff62b57a), juce::Colour (0xff4fa3d9), juce::Colour (0xff8c93e0), juce::Colour (0xffb48cf2),
};
juce::Colour melange (juce::Colour c, float part, juce::Colour fond) { return fond.interpolatedWith (c, part); }
} // namespace pal

const char* nomsBus[] = { "Kick / Snare", "Basse", "Hats", "Percs", "Drones / Pads", "Accords", "Leads", "FX" };
const char* typesPartie[] = { "Libre", "Intro", "Couplet", "Montée", "Drop", "Respiration", "Pont", "Outro" };

void cadre (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& titre)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r.toFloat(), metrics::corner);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (titre), r.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft, false);
}

void legende (juce::Graphics& g, const juce::String& t, int x, int y, int w = 80)
{
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (t), x, y, w, metrics::row, juce::Justification::centredLeft);
}

void regler (PluginProcessor& p, const char* id, float valeurReelle)
{
    if (auto* prm = p.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (valeurReelle));
        prm->endChangeGesture();
    }
}

juce::String nomDe (const char* n, size_t taille) { return juce::String::fromUTF8 (n, (int) strnlen (n, taille)); }
} // namespace

//==============================================================================
namespace cosmoui
{
void Bouton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState(), actif = isEnabled();
    g.setColour (on ? fondOn : (down ? pal::boutonOn.withAlpha (0.5f) : colours::panel.darker (0.25f)));
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (on ? bordOn : (over && actif ? pal::survol.brighter (0.3f) : bordOff));
    g.drawRoundedRectangle (r, metrics::corner, on ? 1.2f : 1.0f);
    g.setFont (droz::ui::caps (9.5f));
    g.setColour (! actif ? colours::line : (on ? texteOn : (over ? colours::text : texteOff)));
    g.drawText (droz::ui::upper (getButtonText()), getLocalBounds(), juce::Justification::centred, false);
}

void Curseur::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (8.0f, 0.0f);
    const float cy = r.getCentreY();
    const float p = r.getX() + r.getWidth() * static_cast<float> (valueToProportionOfLength (getValue()));
    const float a = isEnabled() ? 1.0f : 0.35f;
    g.setColour (juce::Colour (0xff3a4047).withMultipliedAlpha (a));
    g.fillRoundedRectangle (r.getX(), cy - 2.0f, r.getWidth(), 4.0f, 2.0f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillRoundedRectangle (r.getX(), cy - 2.0f, p - r.getX(), 4.0f, 2.0f);
    g.setColour (couleur.withAlpha (0.25f * a));
    g.fillEllipse (p - 8.0f, cy - 8.0f, 16.0f, 16.0f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillEllipse (p - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

void PointInfo::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (isMouseOver() ? colours::text : colours::dim);
    g.drawEllipse (r, 1.2f);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("i", r, juce::Justification::centred, false);
}

void PointInfo::mouseUp (const juce::MouseEvent&)
{
    auto* texte = new juce::Label ({}, getTooltip());
    texte->setFont (droz::ui::body (13.0f));
    texte->setColour (juce::Label::textColourId, colours::text);
    texte->setJustificationType (juce::Justification::topLeft);
    juce::AttributedString as;
    as.append (getTooltip(), droz::ui::body (13.0f));
    juce::TextLayout tl;
    tl.createLayout (as, 320.0f);
    texte->setSize (340, (int) tl.getHeight() + 16);
    auto* haut = getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously (std::unique_ptr<juce::Component> (texte), haut->getLocalArea (this, getLocalBounds()), haut);
}

int Cases::valeur() const
{
    return juce::roundToInt (processor.apvts.getRawParameterValue (parametre)->load());
}

juce::Rectangle<float> Cases::caseN (int i) const
{
    const int n = libelles.size();
    const float l = ((float) getWidth() - 4.0f * (float) (n - 1)) / (float) n;
    return { (float) i * (l + 4.0f), 0.0f, l, (float) getHeight() };
}

void Cases::paint (juce::Graphics& g)
{
    const int val = valeur() - base;
    for (int i = 0; i < libelles.size(); ++i)
    {
        const auto c = caseN (i);
        const bool cible = i == val, sous = enEscalier && i < val;
        g.setColour (cible ? couleur : (sous ? pal::melange (couleur, 0.35f, pal::marche) : pal::marche));
        g.fillRoundedRectangle (c, 2.0f);
        g.setColour (cible ? juce::Colour (0xff111111) : (sous ? colours::text.withAlpha (0.75f) : colours::text.withAlpha (0.6f)));
        g.setFont (droz::ui::caps (9.5f));
        g.drawText (droz::ui::upper (libelles[i]), c, juce::Justification::centred, false);
    }
}

void Cases::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < libelles.size(); ++i)
        if (caseN (i).expanded (2.0f, 0.0f).contains (e.position) && i + base != valeur())
        {
            regler (processor, parametre, (float) (i + base));
            repaint();
        }
}

juce::Rectangle<float> PadsSnapshots::pad (int i) const
{
    const float l = ((float) getWidth() - 3.0f * 6.0f) / 4.0f, h = ((float) getHeight() - 3.0f * 6.0f) / 4.0f;
    return { (float) (i % 4) * (l + 6.0f), (float) (i / 4) * (h + 6.0f), l, h };
}

void PadsSnapshots::paint (juce::Graphics& g)
{
    const auto snaps = processor.snapshots();
    const int courant = processor.snapshotCourant.load(), arme = processor.snapshotArme.load();
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        const auto c = pad (i);
        const auto& s = snaps[(size_t) i];
        g.setColour (s.plein ? pal::padPlein : pal::marche);
        g.fillRoundedRectangle (c, 3.0f);
        g.setColour (s.plein ? pal::orange : colours::line);
        g.fillRoundedRectangle (c.withWidth (4.0f), 2.0f);
        if (i == courant)
        {
            g.setColour (colours::accent);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        else if (i == arme)
        {
            g.setColour ((juce::Time::getMillisecondCounter() / 250) % 2 == 0 ? colours::accent : colours::dim);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        const auto txt = c.withTrimmedLeft (10.0f).reduced (0.0f, 5.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (10.5f));
        g.drawText (juce::String (i + 1), txt.withHeight (14.0f), juce::Justification::centredLeft);
        juce::String sous = fr ("vide");
        if (s.plein)
        {
            sous = juce::String (juce::roundToInt (s.energie * 100.0f)) + " %";
            if (s.avecTonalite) sous << fr (" · T");
            if (s.avecPartie) sous << fr (" · P");
            if (s.fondu > 0) sous << fr (" · ") << (int) s.fondu << " m";
        }
        g.setColour (s.plein ? colours::text.withAlpha (0.85f) : colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (sous, txt.withTop (txt.getBottom() - 14.0f).withTrimmedRight (4.0f), juce::Justification::centredLeft, true);
    }
}

void PadsSnapshots::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
        if (pad (i).contains (e.position) && clic)
            clic (i, e.mods.isShiftDown());
}

juce::Rectangle<float> ChoixGrilles::caseN (int i) const
{
    const float l = ((float) getWidth() - 7.0f * 4.0f) / 8.0f;
    return { (float) i * (l + 4.0f), 0.0f, l, (float) getHeight() };
}

void ChoixGrilles::paint (juce::Graphics& g)
{
    const int active = processor.grilleVue.load(), armee = processor.grilleArmeeVue.load();
    const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
    for (int i = 0; i < cosmo::nbGrilles; ++i)
    {
        const auto c = caseN (i);
        const bool pleine = ! cosmo::edition::vide (grilles[(size_t) i]);
        g.setColour (i == active ? pal::orange : (pleine ? pal::padPlein : pal::marche));
        g.fillRoundedRectangle (c, 2.0f);
        if (i == armee)
        {
            g.setColour (clignote ? colours::accent : colours::dim);
            g.drawRoundedRectangle (c.reduced (1.0f), 2.0f, 2.0f);
        }
        g.setColour (i == active ? juce::Colour (0xff111111) : (pleine ? colours::text : colours::dim));
        g.setFont (droz::ui::caps (9.5f));
        g.drawText (juce::String (i + 1), c, juce::Justification::centred, false);
    }
}

void ChoixGrilles::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < cosmo::nbGrilles; ++i)
        if (caseN (i).contains (e.position))
            processor.envoyer ({ PluginProcessor::Ordre::armerGrille, (int8_t) i });
}

juce::Rectangle<float> PasGrille::caseMesure (int b) const
{
    const float l = ((float) getWidth() - (parRangee - 1) * 6.0f) / parRangee, h = ((float) getHeight() - 6.0f) / rangees;
    return { (float) (b % parRangee) * (l + 6.0f), (float) (b / parRangee) * (h + 6.0f), l, h };
}

void PasGrille::paint (juce::Graphics& g)
{
    namespace ed = cosmo::edition;
    constexpr int T = cosmo::ticksMesure;
    const auto& gr = grilles[(size_t) grille];
    const int mode = processor.modeEntendu.load();
    const int pasJoue = processor.pasVue.load();
    const int nbM = ed::mesures (gr);
    const int premiere = page * parRangee, visibles = parRangee * rangees;
    // Fond des mesures, avec leurs cases
    for (int v = 0; v < visibles; ++v)
    {
        const int b = premiere + v;
        const auto c = caseMesure (v);
        if (b > nbM)
            continue;
        if (b == nbM)
        {
            g.setColour (pal::marche);
            g.fillRoundedRectangle (c, 3.0f);
            g.setColour (colours::dim);
            g.setFont (droz::ui::caps (14.0f));
            g.drawText ("+", c, juce::Justification::centred, false);
            continue;
        }
        g.setColour (pal::marche);
        g.fillRoundedRectangle (c, 3.0f);
        const int d = ed::division (gr, b);
        g.setColour (colours::line);
        for (int k = 1; k < d; ++k)
        {
            const float x = c.getX() + c.getWidth() * (float) k / (float) d;
            g.drawVerticalLine ((int) x, c.getY() + 4.0f, c.getBottom() - 4.0f);
        }
    }
    // Les accords : un bloc par accord, sur toutes les cases qu'il dure
    int t = 0;
    for (int i = 0; i < gr.nb; ++i)
    {
        const auto& a = gr.pas[(size_t) i];
        const int t0 = t, t1 = t + a.duree;
        t = t1;
        if (a.degre == 0)
            continue; // vide : on voit le fond
        const bool joue = i == pasJoue;
        char nom[24];
        cosmo::harmonie::nom (a, mode, nom, (int) sizeof (nom));
        bool premierMorceau = true;
        for (int b = t0 / T; b * T < t1; ++b)
        {
            const int v = b - premiere;
            if (v < 0 || v >= visibles)
            {
                premierMorceau = false;
                continue;
            }
            const auto c = caseMesure (v);
            const float x0 = c.getX() + c.getWidth() * (float) (std::max (t0, b * T) - b * T) / T;
            const float x1 = c.getX() + c.getWidth() * (float) (std::min (t1, (b + 1) * T) - b * T) / T;
            const bool suiteAvant = t0 < b * T, suiteApres = t1 > (b + 1) * T;
            auto r = juce::Rectangle<float> (x0, c.getY(), x1 - x0, c.getHeight()).reduced (2.0f, 3.0f);
            if (suiteAvant) // un accord tenu : un seul bloc, d'une case a l'autre, par-dessus l'ecart
                r.setLeft (c.getX() - ((v % parRangee) != 0 ? 1.0f : 0.0f));
            if (suiteApres)
                r.setRight (c.getRight() + ((v % parRangee) != parRangee - 1 ? 7.0f : 0.0f));
            g.setColour (joue ? pal::orange : pal::padPlein.brighter (0.25f));
            g.fillRoundedRectangle (r, 3.0f);
            if (suiteApres) g.fillRect (r.withLeft (r.getRight() - 4.0f));
            if (suiteAvant) g.fillRect (r.withWidth (4.0f));
            g.setColour (joue ? juce::Colour (0xff111111) : (premierMorceau ? colours::text : colours::dim));
            g.setFont (droz::ui::body (premierMorceau ? 14.0f : 11.0f));
            g.drawText (premierMorceau ? juce::String::fromUTF8 (nom) : juce::String::fromUTF8 ("—"), r, juce::Justification::centred, false);
            premierMorceau = false;
        }
    }
    // Numeros de mesure, par-dessus
    g.setFont (droz::ui::body (9.5f));
    for (int v = 0; v < visibles && premiere + v < nbM; ++v)
    {
        g.setColour (colours::dim.withAlpha (0.8f));
        g.drawText (juce::String (premiere + v + 1), caseMesure (v).reduced (5.0f, 4.0f), juce::Justification::topLeft, false);
    }
    if (nbM + 1 > visibles || page > 0)
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.0f));
        const int pages = (nbM + 1 + parRangee - 1) / parRangee - rangees + 1;
        g.drawText ("mes. " + juce::String (premiere + 1) + "-" + juce::String (premiere + visibles) + fr ("  (molette pour défiler)"),
                    getLocalBounds().removeFromBottom (12), juce::Justification::bottomRight, false);
        juce::ignoreUnused (pages);
    }
}

void PasGrille::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int nbM = cosmo::edition::mesures (grilles[(size_t) grille]);
    const int maxPage = juce::jmax (0, (nbM + 1 + parRangee - 1) / parRangee - rangees);
    page = juce::jlimit (0, maxPage, page + (w.deltaY < 0 ? 1 : -1));
    repaint();
}

void PasGrille::envoyer()
{
    processor.poserGrilles (grilles);
    repaint();
}

void PasGrille::mouseUp (const juce::MouseEvent& e)
{
    namespace ed = cosmo::edition;
    auto& gr = grilles[(size_t) grille];
    const int nbM = ed::mesures (gr);
    for (int v = 0; v < parRangee * rangees; ++v)
    {
        const auto c = caseMesure (v);
        if (! c.contains (e.position))
            continue;
        const int b = page * parRangee + v;
        if (b == nbM)
        {
            if (ed::insererMesure (gr, nbM - 1))
                envoyer();
        }
        else if (b < nbM)
        {
            const int d = ed::division (gr, b);
            const int k = juce::jlimit (0, d - 1, (int) ((e.position.x - c.getX()) / c.getWidth() * (float) d));
            menu (b, d, k);
        }
        return;
    }
}

void PasGrille::menu (int b, int d, int k)
{
    namespace ed = cosmo::edition;
    constexpr int T = cosmo::ticksMesure;
    const int mode = processor.modeEntendu.load();
    const int t0 = b * T + k * T / d, t1 = t0 + T / d;
    auto& gr = grilles[(size_t) grille];
    int debut = 0;
    const int i = ed::pasA (gr, t0, debut);
    if (i < 0)
        return;
    const auto& a = gr.pas[(size_t) i];
    juce::PopupMenu m, emprunts, qualites, divisions;
    char nom[24];
    for (int deg = 1; deg <= 7; ++deg)
    {
        droz::boson::Accord x;
        x.degre = (int8_t) deg;
        cosmo::harmonie::nom (x, mode, nom, (int) sizeof (nom));
        m.addItem (deg, juce::String::fromUTF8 (nom));
    }
    struct Emprunt { int8_t degre, alteration; uint8_t qualite; };
    static const Emprunt em[] = { { 2, -1, 1 }, { 3, -1, 1 }, { 4, 0, 2 }, { 5, 0, 1 }, { 6, -1, 1 }, { 7, -1, 1 }, { 4, 0, 1 }, { 1, 0, 1 }, { 1, 0, 2 } };
    for (int q = 0; q < (int) std::size (em); ++q)
    {
        droz::boson::Accord x;
        x.degre = em[q].degre; x.alteration = em[q].alteration; x.qualite = em[q].qualite;
        cosmo::harmonie::nom (x, mode, nom, (int) sizeof (nom));
        emprunts.addItem (20 + q, juce::String::fromUTF8 (nom));
    }
    m.addSubMenu (fr ("Emprunts"), emprunts);
    static const char* qn[] = { "Selon la gamme", "Majeur", "Mineur", "Diminué", "Augmenté", "sus2", "sus4" };
    for (int q = 0; q < 7; ++q)
        qualites.addItem (40 + q, fr (qn[q]), a.degre != 0, a.qualite == q);
    m.addSubMenu (fr ("Qualité de l'accord"), qualites, a.degre != 0);
    m.addItem (50, fr ("Septième"), a.degre != 0, (a.ajouts & 1) != 0);
    m.addItem (51, fr ("Neuvième"), a.degre != 0, (a.ajouts & 2) != 0);
    m.addSeparator();
    m.addItem (70, fr ("Tenu : prolonge l'accord d'avant"), t0 > 0, debut < t0);
    m.addItem (71, fr ("Rejouer l'accord d'avant"), t0 > 0);
    m.addItem (72, fr ("Vide (silence)"), true, a.degre == 0);
    m.addSeparator();
    static const char* dn[] = { "Mesure entière (1 case)", "En 2 cases", "En 3 cases (ternaire)", "En 4 cases" };
    for (int n = 1; n <= 4; ++n)
        divisions.addItem (80 + n, fr (dn[n - 1]), true, d == n);
    m.addSubMenu (fr ("Diviser la mesure ") + juce::String (b + 1), divisions);
    m.addItem (90, fr ("Insérer une mesure après"));
    m.addItem (91, fr ("Supprimer la mesure ") + juce::String (b + 1), ed::mesures (gr) > 1);
    juce::Component::SafePointer<PasGrille> moi (this);
    const auto zone = caseMesure (b - page * parRangee);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (zone.toNearestInt())),
                     [moi, b, t0, t1] (int r) {
        if (moi == nullptr || r == 0)
            return;
        auto& g2 = moi->grilles[(size_t) moi->grille];
        int deb = 0;
        const int idx = ed::pasA (g2, t0, deb);
        if (idx < 0)
            return;
        droz::boson::Accord x;
        if (r >= 1 && r <= 7) { x.degre = (int8_t) r; ed::poser (g2, t0, t1, x); }
        else if (r >= 20 && r < 40) { const auto& e2 = em[r - 20]; x.degre = e2.degre; x.alteration = e2.alteration; x.qualite = e2.qualite; ed::poser (g2, t0, t1, x); }
        else if (r >= 40 && r < 47) g2.pas[(size_t) idx].qualite = (uint8_t) (r - 40);
        else if (r == 50) g2.pas[(size_t) idx].ajouts ^= 1;
        else if (r == 51) g2.pas[(size_t) idx].ajouts ^= 2;
        else if (r == 70) ed::tenir (g2, t0, t1);
        else if (r == 71) ed::rejouer (g2, t0, t1);
        else if (r == 72) { x.degre = 0; ed::poser (g2, t0, t1, x); }
        else if (r > 80 && r <= 84) ed::diviser (g2, b, r - 80);
        else if (r == 90) ed::insererMesure (g2, b);
        else if (r == 91) ed::supprimerMesure (g2, b);
        moi->envoyer();
    });
}

void Cadenas::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto r = getLocalBounds().toFloat();
    const bool ferme = getToggleState();
    g.setColour (ferme ? pal::boutonOn : juce::Colours::transparentBlack);
    g.fillRoundedRectangle (r.reduced (0.5f), 3.0f);
    g.setColour (ferme ? pal::boutonOnLine : (over ? pal::survol : pal::bouton));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    // Cadenas du Drum Sequencer (16 x 16) : anse ouverte et penchee quand le bus est libre.
    const auto z = r.reduced (3.0f);
    const float k = juce::jmin (z.getWidth(), z.getHeight()) / 16.0f;
    const auto t = juce::AffineTransform::scale (k).translated (z.getCentreX() - 8.0f * k, z.getCentreY() - 8.0f * k);
    juce::Path anse;
    anse.startNewSubPath (5.0f, 7.0f);
    anse.lineTo (5.0f, 5.0f);
    anse.addCentredArc (8.0f, 5.0f, 3.0f, 3.0f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
    anse.lineTo (11.0f, 7.0f);
    if (! ferme)
        anse.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (18.0f), 11.0f, 7.0f).translated (3.0f, -1.0f));
    const auto col = ferme ? juce::Colours::white : colours::dim;
    g.setColour (col);
    g.strokePath (anse, juce::PathStrokeType (1.6f), t);
    juce::Path corps;
    corps.addRoundedRectangle (3.2f, 7.0f, 9.6f, 7.0f, 1.4f);
    g.fillPath (corps, t);
}

PanneauJournal::PanneauJournal (PluginProcessor& p) : processor (p)
{
    copier.setButtonText ("Copier");
    copier.setTooltip (fr ("Copie tout le journal (une ligne par événement), pour le coller dans tes notes ou refaire le morceau."));
    copier.onClick = [this] { juce::SystemClipboard::copyTextToClipboard (liste.getText()); };
    vider.setButtonText ("Vider");
    vider.setTooltip (fr ("Efface le journal (par exemple avant le live). Ce qui tombe ensuite s'y écrit de nouveau."));
    vider.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::viderJournal }); };
    fermerB.setButtonText ("Fermer");
    fermerB.onClick = [this] { if (fermer) fermer(); };
    liste.setMultiLine (true);
    liste.setReadOnly (true);
    liste.setScrollbarsShown (true);
    liste.setFont (droz::ui::body (13.0f));
    for (auto* c : { (juce::Component*) &copier, (juce::Component*) &vider, (juce::Component*) &fermerB, (juce::Component*) &liste })
        addAndMakeVisible (c);
}

void PanneauJournal::rafraichir()
{
    juce::StringArray lignes;
    for (const auto& e : processor.journal())
        lignes.add (PluginProcessor::texteEntree (e));
    liste.setText (lignes.isEmpty() ? fr ("Rien encore : les parties, drops, snapshots et changements de tonalité s'écrivent ici quand ils tombent.")
                                    : lignes.joinIntoString ("\n"), false);
    liste.moveCaretToEnd();
}

void PanneauJournal::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (pal::boutonOnLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::text);
    g.drawText ("JOURNAL DU LIVE", 14, 10, 300, 20, juce::Justification::centredLeft);
}

void PanneauJournal::resized()
{
    fermerB.setBounds (getWidth() - 14 - 80, 8, 80, metrics::row);
    vider.setBounds (fermerB.getX() - 8 - 80, 8, 80, metrics::row);
    copier.setBounds (vider.getX() - 8 - 80, 8, 80, metrics::row);
    liste.setBounds (getLocalBounds().reduced (14).withTrimmedTop (30));
}
} // namespace cosmoui

//==============================================================================
Contenu::Contenu (PluginProcessor& p)
    : processor (p),
      quantif (p, "quantification", { fr ("Immédiat"), "Temps", "Mesure", "Fin de grille", "Cycle" }, 0, false),
      tonique (p, "tonique", { "Do", fr ("Do♯"), fr ("Ré"), fr ("Mi♭"), "Mi", "Fa", fr ("Fa♯"), "Sol", fr ("La♭"), "La", fr ("Si♭"), "Si" }, 0, false),
      intensite (p, "intensite", { "1", "2", "3", "4", "5" }, 1, true),
      pads (p),
      panneauJournal (p),
      choixGrilles (p),
      pasGrille (p)
{
    setSize (W, H);
    auto& apvts = processor.apvts;
    const auto ajouter = [this] (juce::Component& c) { addAndMakeVisible (c); };

    quantif.setTooltip (fr ("Quand un ordre armé tombe (tonalité, partie, snapshot) : tout de suite, au temps, à la mesure, en fin de grille ou de cycle (8 mesures)."));
    ajouter (quantif);
    ecoutentB.setButtonText (fr ("Qui écoute · 0"));
    ecoutentB.setTooltip (fr ("Les plugins Droz reliés à Cosmogony (ils se signalent chaque seconde). Clic : la liste, avec leurs versions. "
                              "Un plugin absent de la liste ne suit pas Cosmogony : souvent une version trop ancienne."));
    ecoutentB.onClick = [this] { montrerEcoutent(); };
    ajouter (ecoutentB);
    curseurBoson = bosonUI.teteActuelle();
    addAndMakeVisible (voyant);
    journalB.setButtonText ("Journal");
    journalB.setTooltip (fr ("Tout ce qui est tombé pendant le live, mesure par mesure : à copier pour refaire le morceau."));
    journalB.onClick = [this] { panneauJournal.rafraichir(); panneauJournal.setVisible (! panneauJournal.isVisible()); panneauJournal.toFront (false); };
    ajouter (journalB);
    liveB.setTooltip (fr ("Le dossier de live, commun à tous les plugins Droz : Cosmogony y range ses Galaxies et le journal. "
                          "Enregistrer, ouvrir un autre live, en créer un, l'enregistrer sous un autre nom (« Live du 9 juin »)."));
    liveB.onClick = [this] { menuLive(); };
    ajouter (liveB);
    galaxyBox.setTooltip (fr ("Galaxy : un thème préparé, avec ses 16 snapshots, ses 8 grilles et sa tonalité. Changer de Galaxy "
                              "garde la courante et charge l'autre (la tonalité tombe à la quantification). TouchOSC : /cosmo/galaxie i."));
    galaxyBox.onChange = [this] { choixGalaxy(); };
    ajouter (galaxyBox);

    // Tonalite
    tonique.setTooltip (fr ("La tonique de tout le live. Le changement tombe à la quantification choisie en haut."));
    ajouter (tonique);
    mode.addItemList ({ "Majeur", "Mineur", "Dorien", "Phrygien", "Lydien", "Mixolydien", "Locrien", "Mineur harmonique" }, 1);
    mode.setTooltip (fr ("La couleur de la gamme suivie par les générateurs."));
    modeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "mode", mode);
    ajouter (mode);
    for (int t = -12; t <= 12; ++t)
        transposition.addItem ((t > 0 ? "+" : "") + juce::String (t) + " dt", t + 13);
    transposition.setTooltip (fr ("Tout le live monte ou descend, en demi-tons, à la quantification."));
    transpoA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "transposition", transposition);
    ajouter (transposition);

    // Drop
    dropB.setButtonText ("Drop");
    dropB.texteOff = dropB.bordOff = colours::accent;
    dropB.setTooltip (fr ("Lance un drop : la montée part à la prochaine mesure, puis la respiration et l'impact. Note MIDI 36."));
    dropB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::drop }); };
    ajouter (dropB);
    annulerB.setButtonText ("Annuler");
    annulerB.setTooltip (fr ("Annule le drop avant l'impact. Note MIDI 37."));
    annulerB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::annulerDrop }); };
    ajouter (annulerB);
    for (int m = 1; m <= 32; ++m)
        montee.addItem (fr ("montée ") + juce::String (m) + " mes.", m);
    montee.setTooltip (fr ("Longueur de la montée avant l'impact."));
    monteeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "montee", montee);
    ajouter (montee);
    respiration.addItemList ({ "resp. aucune", "resp. croche", "resp. 1 temps", "resp. 2 temps", "resp. 1 mesure" }, 1);
    respiration.setTooltip (fr ("Le vide juste avant l'impact."));
    respirationA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "respiration", respiration);
    ajouter (respiration);
    intensite.setTooltip (fr ("Force du drop : 1 très léger, 3 naturel, 5 abusé. Se change en live."));
    ajouter (intensite);

    // Energie
    energie.setRange (0.0, 100.0, 0.1);
    energie.setDoubleClickReturnValue (true, 50.0);
    energie.setTooltip (fr ("Énergie générale : tous les générateurs qui écoutent deviennent plus denses, plus ouverts. Double-clic : 50 %."));
    energieA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "energie", energie);
    ajouter (energie);
    recB.setButtonText ("Rec geste");
    recB.setTooltip (fr ("Enregistre un geste sur l'énergie : appuie, bouge le curseur Énergie, il boucle. L'enregistrement part à la prochaine mesure. "
                         "Rappuyer pendant l'enregistrement = boucler tout de suite."));
    recB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::recGeste }); };
    ajouter (recB);
    effacerB.setButtonText ("Effacer");
    effacerB.setTooltip (fr ("Efface le geste : l'énergie revient au curseur."));
    effacerB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::effacerGeste }); };
    ajouter (effacerB);
    longueurGeste.addItemList ({ "boucle 1 mes.", "boucle 2 mes.", "boucle 4 mes.", "boucle 8 mes.", "boucle 16 mes." }, 1);
    longueurGeste.setSelectedId (2, juce::dontSendNotification);
    longueurGeste.setTooltip (fr ("Longueur de la boucle du prochain geste. 2 mesures par défaut."));
    longueurGeste.onChange = [this]
    {
        static const int8_t l[] = { 1, 2, 4, 8, 16 };
        processor.envoyer ({ PluginProcessor::Ordre::longueurGeste, l[juce::jlimit (0, 4, longueurGeste.getSelectedItemIndex())] });
    };
    ajouter (longueurGeste);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        auto& v = verrous[(size_t) b];
        v.setTooltip (fr ("Verrou du bus ") + juce::String (b + 1) + " (" + fr (nomsBus[b])
                      + fr (") : fermé, ce bus garde l'énergie de son curseur et ne suit plus l'énergie générale ni les drops."));
        v.setToggleState (processor.busVerrou[(size_t) b].load(), juce::dontSendNotification);
        v.onClick = [this, b] { envoyerBus (b, verrous[(size_t) b].getToggleState(), (float) curseursBus[(size_t) b].getValue() * 0.01f); };
        ajouter (v);
        auto& s = curseursBus[(size_t) b];
        s.couleur = pal::bus[b];
        s.setRange (0.0, 100.0, 1.0);
        s.setDoubleClickReturnValue (true, 50.0);
        s.setValue (processor.busValeur[(size_t) b].load() * 100.0, juce::dontSendNotification);
        s.setTooltip (fr ("Énergie du bus ") + juce::String (b + 1) + fr (". Le bouger verrouille le bus. Double-clic : 50 %."));
        s.onValueChange = [this, b] { envoyerBus (b, true, (float) curseursBus[(size_t) b].getValue() * 0.01f); };
        ajouter (s);
    }

    // Snapshots
    pads.setTooltip (fr ("16 snapshots. Clic : rappel à la quantification (ou à l'impact pendant un drop). Case vide ou Maj+clic : garder l'état actuel. "
                         "Notes MIDI 48 à 63. T = change la tonalité, P = change la partie."));
    pads.clic = [this] (int i, bool garder) { clicSnapshot (i, garder); };
    ajouter (pads);
    fondu.addItemList ({ "Bascule nette", "Glisse 1 mesure", "Glisse 2 mesures", "Glisse 4 mesures", "Glisse 8 mesures" }, 1);
    fondu.setSelectedId (1, juce::dontSendNotification);
    fondu.setTooltip (fr ("Comment les prochains snapshots gardés arrivent : d'un coup, ou en glissant sur quelques mesures."));
    ajouter (fondu);
    avecTonalite.setButtonText (fr ("Avec tonalité"));
    avecTonalite.setClickingTogglesState (true);
    avecTonalite.setTooltip (fr ("Les snapshots gardés à partir de maintenant changent aussi la tonalité quand on les rappelle."));
    ajouter (avecTonalite);
    avecPartie.setButtonText ("Avec partie");
    avecPartie.setClickingTogglesState (true);
    avecPartie.setTooltip (fr ("Les snapshots gardés à partir de maintenant changent aussi la partie (type et nom) quand on les rappelle."));
    ajouter (avecPartie);

    // Partie
    for (int i = 0; i < 8; ++i)
        typePartie.addItem (fr (typesPartie[i]), i + 1);
    typePartie.setSelectedId (1, juce::dontSendNotification);
    typePartie.setTooltip (fr ("Le type de la prochaine partie : les générateurs pourront s'en servir (une intro plus nue, un pont qui respire...)."));
    ajouter (typePartie);
    nomPartie.setFont (droz::ui::body (13.0f));
    nomPartie.setIndents (8, 5);
    nomPartie.setTextToShowWhenEmpty (fr ("nom de la partie"), colours::dim);
    nomPartie.setInputRestrictions (droz::boson::tailleNom - 1);
    nomPartie.setTooltip (fr ("Un nom libre (« Nuit », « retour du violon »...), gardé dans le journal."));
    ajouter (nomPartie);
    lancerPartie.setButtonText ("Lancer la partie");
    lancerPartie.setTooltip (fr ("La nouvelle partie tombe à la quantification, ou sur l'impact si un drop est en cours. OSC : /cosmo/partie i (0-7)."));
    lancerPartie.onClick = [this]
    {
        processor.poserNomPartie (nomPartie.getText());
        processor.envoyer ({ PluginProcessor::Ordre::armerPartie, (int8_t) juce::jmax (0, typePartie.getSelectedItemIndex()) });
    };
    ajouter (lancerPartie);
    renommerB.setButtonText ("Renommer");
    renommerB.setTooltip (fr ("Donne ce nom à la partie en cours, tout de suite. OSC : /cosmo/partie/nom s."));
    renommerB.onClick = [this]
    {
        processor.poserNomPartie (nomPartie.getText());
        processor.envoyer ({ PluginProcessor::Ordre::renommerPartie });
    };
    ajouter (renommerB);

    // Grilles d'accords
    choixGrilles.setTooltip (fr ("Les 8 grilles. Clic : elle jouera à la fin de la grille en cours (ou tout de suite si la grille en cours est vide, transport arrêté)."));
    ajouter (choixGrilles);
    pasGrille.setTooltip (fr ("La grille qui joue, une case par mesure. Un accord de 2 mesures est un seul bloc (tenu) ; rejoué à chaque mesure, il fait deux blocs. "
                              "Clic sur une case : accord, tenu, rejouer, vide, diviser la mesure en 2, 3 ou 4, insérer ou supprimer une mesure. Clic sur + : une mesure de plus. Molette : défiler."));
    ajouter (pasGrille);
    saisieB.setButtonText ("Saisie clavier");
    saisieB.setClickingTogglesState (true);
    saisieB.setToggleState (processor.saisieClavier.load(), juce::dontSendNotification);
    saisieB.setTooltip (fr ("Allumé : joue un accord (ou une seule note) sur ton clavier, au relâché il s'ajoute à la grille, en degrés. "
                            "Pendant la saisie, les notes ne commandent plus les drops ni les snapshots."));
    saisieB.onClick = [this] { processor.saisieClavier = saisieB.getToggleState(); };
    ajouter (saisieB);
    dureeSaisie.addItemList ({ fr ("accords de 1/4 mes."), fr ("accords de 1/2 mes."), fr ("accords de 1 mes."), fr ("accords de 2 mes."), fr ("accords de 4 mes.") }, 1);
    {
        static const int d[] = { 12, 24, 48, 96, 192 };
        int k = 2;
        for (int i = 0; i < 5; ++i)
            if (d[i] == processor.dureeSaisie.load())
                k = i;
        dureeSaisie.setSelectedItemIndex (k, juce::dontSendNotification);
        dureeSaisie.onChange = [this] { static const int dd[] = { 12, 24, 48, 96, 192 }; processor.dureeSaisie = dd[juce::jlimit (0, 4, dureeSaisie.getSelectedItemIndex())]; };
    }
    dureeSaisie.setTooltip (fr ("Durée de chaque accord saisi au clavier ou généré (ensuite, chaque case se règle à la souris)."));
    ajouter (dureeSaisie);
    sortieB.setButtonText ("Sortie MIDI");
    sortieB.setClickingTogglesState (true);
    sortieB.setToggleState (processor.sortieAccords.load(), juce::dontSendNotification);
    sortieB.setTooltip (fr ("Allumé : Cosmogony joue la grille en notes MIDI sur le canal 16 (accords serrés autour du do 3), pour l'entendre sur n'importe quel synthé."));
    sortieB.onClick = [this] { processor.sortieAccords = sortieB.getToggleState(); };
    ajouter (sortieB);
    effacerGrilleB.setButtonText ("Effacer la grille");
    effacerGrilleB.setTooltip (fr ("Remet la grille qui joue à 4 mesures vides (les 7 autres ne bougent pas)."));
    effacerGrilleB.onClick = [this]
    {
        auto g = processor.grilles();
        g[(size_t) juce::jlimit (0, cosmo::nbGrilles - 1, processor.grilleVue.load())] = cosmo::grilleNeuve();
        processor.poserGrilles (g);
    };
    ajouter (effacerGrilleB);

    genererB.setButtonText (fr ("Générer"));
    genererB.texteOff = genererB.bordOff = colours::accent;
    genererB.setTooltip (fr ("Le moteur de Compost (de Fx) compose une grille au style choisi, dans le mode de Cosmogony, et la met "
                             "dans la grille qui joue. Rappuyer = une autre (nouvelle graine)."));
    genererB.onClick = [this] { generer(); };
    ajouter (genererB);
    for (int k = 0; k < cosmo::compostlien::nbStyles; ++k)
        styleCompost.addItem (fr (cosmo::compostlien::nomsStyles[k]), k + 1);
    styleCompost.setSelectedId (8, juce::dontSendNotification); // Electro
    styleCompost.setTooltip (fr ("Le style dont le moteur de Compost a appris les enchaînements."));
    ajouter (styleCompost);
    nbAccords.addItemList ({ "4 accords", "8 accords", "16 accords" }, 1);
    nbAccords.setSelectedId (1, juce::dontSendNotification);
    nbAccords.setTooltip (fr ("Combien d'accords (chacun dure la durée choisie pour la saisie)."));
    ajouter (nbAccords);
    quatreSonsB.setButtonText (fr ("Septièmes"));
    quatreSonsB.setClickingTogglesState (true);
    quatreSonsB.setTooltip (fr ("Allumé : des accords de quatre sons (septièmes) quand le style en joue."));
    ajouter (quatreSonsB);
    surprise.setRange (0.0, 100.0, 1.0);
    surprise.setValue (50.0, juce::dontSendNotification);
    surprise.setDoubleClickReturnValue (true, 50.0);
    surprise.couleur = pal::bleu;
    surprise.setTooltip (fr ("Surprise : 0 = l'enchaînement le plus attendu du style, 50 = le style tel qu'il est, 100 = tout ce que le mode permet. Double-clic : 50."));
    ajouter (surprise);

    static const char* aides[] = {
        "Tonalité de tout le live : tonique, mode, transposition. Un changement est armé, puis tombe à la quantification choisie en haut. "
        "Les générateurs Droz qui écoutent Cosmogony la suivent.",
        "Drop : montée (1 à 32 mesures), respiration (le vide juste avant), impact sur la mesure (Nova). Le Drum Sequencer et Biocycles suivent. "
        "Un snapshot ou une partie armés pendant le drop tombent sur l'impact.",
        "Énergie générale et énergie par bus. Un bus verrouillé (cadenas fermé) garde son curseur et ne suit plus l'énergie générale ni les drops. "
        "Rec geste : bouge l'énergie, elle boucle (2 mesures par défaut), ta main reprend la priorité quand tu touches le curseur.",
        "Snapshots (Constellations) : une photo de l'énergie, des verrous, et en option de la tonalité et de la partie. "
        "Clic = rappel à la quantification ; case vide ou Maj+clic = garder. TouchOSC : /cosmo/snapshot i et /cosmo/garder i.",
        "Partie : un type et un nom, armés puis lancés à la quantification. Tout ce qui tombe (parties, drops, snapshots, tonalité) s'écrit "
        "dans le journal, pour rejouer une impro en morceau.",
        "Quantification : le moment où un ordre armé tombe. Commandes à distance : TouchOSC (port 9100, retours sur 9101), notes MIDI, "
        "à la souris.",
        "Grilles d'accords, en degrés : elles restent justes quand tu changes de tonalité ou transposes. Saisie au clavier (un accord ou une note "
        "par pas) ou pas à pas à la souris. Cosmogony publie l'accord en cours : les générateurs qui écoutent le suivent. « Fin de grille » dans la "
        "quantification = à la fin de la grille qui joue. 8 grilles : la suivante prend la suite à la fin de la grille en cours.",
    };
    for (size_t i = 0; i < infos.size(); ++i)
    {
        infos[i].setTooltip (fr (aides[i]));
        ajouter (infos[i]);
    }

    panneauJournal.fermer = [this] { panneauJournal.setVisible (false); };
    addChildComponent (panneauJournal);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    timerCallback();
    startTimerHz (15);
}

void Contenu::generer()
{
    const int style = juce::jmax (0, styleCompost.getSelectedItemIndex());
    const int modeJoue = processor.modeEntendu.load();
    static const int nbs[] = { 4, 8, 16 };
    const int nb = nbs[juce::jlimit (0, 2, nbAccords.getSelectedItemIndex())];
    const bool quatre = quatreSonsB.getToggleState();
    const double s = surprise.getValue() / 100.0;
    const uint64_t g = graine++;
    const int duree = processor.dureeSaisie.load();
    const int grille = juce::jlimit (0, cosmo::nbGrilles - 1, processor.grilleVue.load());
    messageCompost = fr ("Compost compose…");
    genererB.setEnabled (false);
    repaint();
    // Hors du fil de l'interface : le premier appel charge la base de Compost (quelques Mo).
    std::thread ([this, vie = vivant, style, modeJoue, nb, quatre, s, g, duree, grille]
    {
        auto r = cosmo::compostlien::generer (style, modeJoue, nb, quatre, s, g, duree);
        juce::MessageManager::callAsync ([this, vie, r = std::move (r), grille, style]
        {
            if (! vie->load())
                return;
            genererB.setEnabled (true);
            if (! r.erreur.empty())
            {
                messageCompost = fr ("Compost : ") + juce::String::fromUTF8 (r.erreur.c_str());
                repaint();
                return;
            }
            auto gs = processor.grilles();
            auto& gr = gs[(size_t) grille];
            gr = cosmo::Grille {};
            for (const auto& a : r.accords)
                if (gr.nb < cosmo::maxPasGrille)
                    gr.pas[(size_t) gr.nb++] = a;
            processor.poserGrilles (gs);
            juce::StringArray noms;
            for (const auto& c : r.chiffrages)
                noms.add (juce::String::fromUTF8 (c.c_str()));
            messageCompost = fr (cosmo::compostlien::nomsStyles[style]) + fr (" : ") + noms.joinIntoString (" ");
            repaint();
        });
    }).detach();
}

Contenu::~Contenu()
{
    *vivant = false;
    setLookAndFeel (nullptr);
}

void Contenu::envoyerBus (int b, bool verrou, float valeur)
{
    processor.envoyer ({ PluginProcessor::Ordre::verrouBus, (int8_t) b, (int8_t) (verrou ? 1 : 0), 0, valeur });
}

void Contenu::clicSnapshot (int i, bool garder)
{
    const bool pleine = (processor.snapshotsPleins.load() >> i) & 1u;
    if (! pleine || garder)
    {
        static const uint8_t mesures[] = { 0, 1, 2, 4, 8 };
        const int8_t options = (int8_t) ((avecTonalite.getToggleState() ? 1 : 0) | (avecPartie.getToggleState() ? 2 : 0));
        processor.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, (int8_t) i, options, mesures[juce::jlimit (0, 4, fondu.getSelectedItemIndex())] });
    }
    else
        processor.envoyer ({ PluginProcessor::Ordre::armerSnapshot, (int8_t) i });
}

void Contenu::remplirGalaxies()
{
    versionGalaxiesVue = processor.versionGalaxies.load();
    const auto noms = processor.nomsGalaxies();
    galaxyBox.clear (juce::dontSendNotification);
    for (int i = 0; i < noms.size(); ++i)
        galaxyBox.addItem (noms[i], i + 1);
    galaxyBox.addSeparator();
    galaxyBox.addItem (fr ("+ Nouvelle Galaxy"), 1001);
    galaxyBox.addItem (fr ("Dupliquer celle-ci"), 1002);
    galaxyBox.addItem (fr ("Renommer…"), 1003);
    galaxyBox.addItem (fr ("Supprimer celle-ci"), 1004);
    galaxyBox.setItemEnabled (1001, noms.size() < PluginProcessor::maxGalaxies);
    galaxyBox.setItemEnabled (1002, noms.size() < PluginProcessor::maxGalaxies);
    galaxyBox.setItemEnabled (1004, noms.size() > 1);
    galaxyBox.setSelectedId (processor.galaxieCourante() + 1, juce::dontSendNotification);
    liveB.setButtonText (processor.liveCourant()); // lu sur disque : seulement quand quelque chose change
}

void Contenu::choixGalaxy()
{
    const int id = galaxyBox.getSelectedId();
    const int i = processor.galaxieCourante();
    if (id >= 1 && id <= PluginProcessor::maxGalaxies)
        processor.changerGalaxie (id - 1);
    else if (id == 1001)
        processor.nouvelleGalaxie ({}, false);
    else if (id == 1002)
        processor.nouvelleGalaxie (processor.nomsGalaxies()[i] + fr (" (copie)"), true);
    else if (id == 1003)
        demanderNom (fr ("Renommer la Galaxy"), processor.nomsGalaxies()[i], [this, i] (juce::String n) { processor.renommerGalaxie (i, n); });
    else if (id == 1004)
        processor.supprimerGalaxie (i);
    remplirGalaxies();
}

void Contenu::demanderNom (const juce::String& titre, const juce::String& defaut, std::function<void (juce::String)> suite)
{
    fenetreNom = std::make_unique<juce::AlertWindow> (titre, juce::String(), juce::MessageBoxIconType::NoIcon, this);
    fenetreNom->addTextEditor ("nom", defaut);
    fenetreNom->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    fenetreNom->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto* f = fenetreNom.get();
    f->enterModalState (true, juce::ModalCallbackFunction::create ([this, f, suite] (int r) {
        const auto n = f->getTextEditorContents ("nom").trim();
        if (r == 1 && n.isNotEmpty())
            suite (n);
        remplirGalaxies();
    }), false);
}

void Contenu::menuLive()
{
    juce::PopupMenu m, ouvrir;
    const auto courant = processor.liveCourant();
    m.addSectionHeader (fr ("Live en cours : ") + courant);
    m.addItem (1, fr ("Enregistrer dans « ") + courant + fr (" »"));
    const auto lives = processor.lives();
    for (int i = 0; i < lives.size(); ++i)
        ouvrir.addItem (100 + i, lives[i], lives[i] != courant, lives[i] == courant);
    m.addSubMenu (fr ("Ouvrir un live"), ouvrir, lives.size() > 0);
    m.addItem (2, fr ("Nouveau live…"));
    m.addItem (3, fr ("Enregistrer sous…"));
    m.addSeparator();
    m.addItem (4, fr ("Choisir le dossier des lives (disque, clé USB)…"));
    m.addItem (5, fr ("Montrer le dossier du live"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (liveB), [this, lives] (int r) {
        juce::String erreur;
        if (r == 1)
            processor.enregistrerLive (erreur);
        else if (r >= 100 && r - 100 < lives.size())
        {
            processor.enregistrerLive (erreur); // on garde le live qu'on quitte
            processor.ouvrirLive (lives[r - 100], erreur);
        }
        else if (r == 2 || r == 3)
        {
            demanderNom (r == 2 ? fr ("Nouveau live") : fr ("Enregistrer le live sous"), fr ("Live ") + juce::Time::getCurrentTime().formatted ("%Y-%m-%d"),
                         [this, r] (juce::String n) {
                             juce::String e;
                             if (r == 2) { processor.enregistrerLive (e); processor.ouvrirLive (n, e); }
                             else processor.enregistrerLiveSous (n, e);
                             etat = e.isNotEmpty() ? e : fr ("Live : ") + processor.liveCourant();
                             repaint();
                         });
        }
        else if (r == 4)
        {
            choixDossier = std::make_unique<juce::FileChooser> (fr ("Dossier des lives"), processor.dossierLiveCosmogony().getParentDirectory().getParentDirectory());
            choixDossier->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                       [this] (const juce::FileChooser& fc) {
                                           const auto d = fc.getResult();
                                           if (d.isDirectory())
                                           {
                                               juce::String e;
                                               processor.enregistrerLive (e);
                                               droz::univers::choisirRacine (std::filesystem::path (d.getFullPathName().toStdString()));
                                               processor.ouvrirLive (processor.liveCourant(), e);
                                           }
                                       });
        }
        else if (r == 5)
            processor.dossierLiveCosmogony().getParentDirectory().revealToUser();
        if (erreur.isNotEmpty())
            etat = erreur;
        remplirGalaxies();
    });
}

void Contenu::montrerEcoutent()
{
    juce::PopupMenu m;
    int n = 0;
    for (const auto& x : presences.liste)
        if (x.vuMs != 0)
        {
            m.addItem (++n, fr (droz::boson::nomSource (x.source)) + " " + juce::String (x.majeur) + "." + juce::String (x.mineur) + "."
                                + juce::String (x.correctif), false, false);
        }
    if (n == 0)
        m.addItem (1, fr ("Personne pour l'instant : un plugin Droz trop ancien ne se signale pas."), false, false);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (ecoutentB));
}

void Contenu::timerCallback()
{
    if (processor.versionGalaxies.load() != versionGalaxiesVue)
        remplirGalaxies();
    {
        // Qui ecoute : on lit les presences sur Boson (fil de l'interface, pas le fil audio)
        const auto ms = (uint64_t) juce::Time::getMillisecondCounter();
        droz::boson::Evenement e;
        for (int k = 0; k < 512 && bosonUI.recevoir (curseurBoson, e); ++k)
            presences.noter (e, ms);
        const int n = presences.nettoyer (ms);
        juce::StringArray noms;
        for (const auto& x : presences.liste)
            if (x.vuMs != 0)
                noms.addIfNotAlreadyThere (fr (droz::boson::nomSource (x.source)));
        texteEcoutent = noms.joinIntoString (", ");
        ecoutentB.setButtonText (fr ("Qui écoute · ") + juce::String (n));
        const bool mene = processor.actif.load() && processor.meneur.load();
        voyant.setRelie (mene, mene ? (n > 0 ? fr ("écoutent : ") + texteEcoutent : fr ("personne n'écoute encore")) : juce::String());
    }
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const bool v = processor.busVerrou[(size_t) b].load();
        verrous[(size_t) b].setToggleState (v, juce::dontSendNotification);
        auto& s = curseursBus[(size_t) b];
        // Bus libre : il montre l'energie generale qu'il suit ; verrouille : son propre curseur.
        if (! s.isMouseButtonDown())
            s.setValue ((v ? processor.busValeur[(size_t) b].load() : processor.energieEntendue.load()) * 100.0, juce::dontSendNotification);
        s.setAlpha (v ? 1.0f : 0.5f);
    }
    const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
    const int pg = processor.phaseGeste.load(); // 0 vide, 1 attente, 2 enregistre, 3 boucle
    recB.setToggleState (pg == 3 || ((pg == 1 || pg == 2) && clignote), juce::dontSendNotification);
    recB.setButtonText (pg == 2 ? "Rec " + juce::String (juce::roundToInt (processor.progressionGeste.load() * 100.0f)) + " %"
                                : (pg == 3 ? fr ("Geste en boucle") : juce::String ("Rec geste")));
    const int phase = processor.phaseDrop.load();
    dropB.setToggleState (phase != 0, juce::dontSendNotification);
    dropB.fondOn = phase == 3 ? colours::accent : pal::boutonOn;
    pads.repaint();
    {
        const auto g = processor.grilles();
        choixGrilles.grilles = g;
        pasGrille.grilles = g;
        pasGrille.grille = juce::jlimit (0, cosmo::nbGrilles - 1, processor.grilleVue.load());
        choixGrilles.repaint();
        pasGrille.repaint();
    }
    if (const auto v = processor.versionJournalVue.load(); v != versionJournalVue)
    {
        versionJournalVue = v;
        dernieres.clear();
        const auto j = processor.journal();
        for (int i = juce::jmax (0, (int) j.size() - 5); i < (int) j.size(); ++i)
            dernieres.add (PluginProcessor::texteEntree (j[(size_t) i]));
        if (panneauJournal.isVisible())
            panneauJournal.rafraichir();
    }

    static const char* notes[] = { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" };
    static const char* modes[] = { "majeur", "mineur", "dorien", "phrygien", "lydien", "mixolydien", "locrien", "mineur harmonique" };
    juce::String s = fr (notes[juce::jlimit (0, 11, processor.toniqueEntendue.load())]) + " " + modes[juce::jlimit (0, 7, processor.modeEntendu.load())];
    if (const int t = processor.transpoEntendue.load(); t != 0)
        s << (t > 0 ? " +" : " ") << t;
    s << fr ("  ·  énergie ") << juce::roundToInt (processor.energieEntendue.load() * 100.0f) << " %";
    s << "  ·  Boson : " << (! processor.actif.load() ? fr ("attend que l'hôte lance l'audio")
                             : processor.meneur.load() ? fr ("publie") : fr ("un autre Cosmogony mène"))
      << (processor.bosonPartage() ? "" : fr (" (local)"));
    if (texteEcoutent.isNotEmpty())
        s << fr ("  ·  écoutent : ") << texteEcoutent;
    if (const int port = processor.portOsc(); port > 0)
        s << "  ·  OSC " << port << " (" << (int) processor.messagesOsc() << ")";
    etat = s;
    repaint(); // tonalite armee, phase du drop, partie : petits textes dessines
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Cosmogony", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, etat);
    legende (g, "Quantification", 16, 56, 120);

    // Tonalite
    cadre (g, zoneTonalite, fr ("Tonalité"));
    legende (g, "Mode", zoneTonalite.getX() + 12, zoneTonalite.getY() + 76, 50);
    legende (g, "Transpo.", zoneTonalite.getX() + 284, zoneTonalite.getY() + 76, 70);
    if (processor.tonaliteEnAttente.load())
    {
        g.setColour (colours::accent);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("changement armé"), zoneTonalite.getX() + 470, zoneTonalite.getY() + 76, 124, metrics::row, juce::Justification::centredLeft);
    }

    // Drop
    cadre (g, zoneDrop, "Drop");
    legende (g, fr ("Intensité"), zoneDrop.getX() + 12, zoneDrop.getY() + 78, 80);
    {
        static const char* phases[] = { "", "Montée…", "Respiration…", "Nova : impact" };
        const int phase = processor.phaseDrop.load();
        g.setColour (phase == 3 ? colours::accent : colours::text);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (phase > 0 && phase < 4 ? droz::ui::upper (fr (phases[phase])) : juce::String(),
                    zoneDrop.getX() + 312, zoneDrop.getY() + 78, 280, metrics::row, juce::Justification::centredLeft);
    }

    // Energie
    cadre (g, zoneEnergie, fr ("Énergie"));
    g.setColour (colours::text);
    g.setFont (droz::ui::caps (11.0f));
    g.drawText (juce::String (juce::roundToInt (processor.energieEntendue.load() * 100.0f)) + " %",
                zoneEnergie.getX() + 520, zoneEnergie.getY() + 36, 72, 24, juce::Justification::centredRight);
    legende (g, "Bus", zoneEnergie.getX() + 12, zoneEnergie.getY() + 104, 60);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const int y = zoneEnergie.getY() + 128 + b * 24;
        g.setColour (pal::bus[b]);
        g.fillRoundedRectangle ((float) zoneEnergie.getX() + 12.0f, (float) y + 3.0f, 4.0f, 16.0f, 2.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (fr (nomsBus[b]), zoneEnergie.getX() + 24, y, 110, 22, juce::Justification::centredLeft);
        const bool v = processor.busVerrou[(size_t) b].load();
        g.setColour (v ? colours::text : colours::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (v ? juce::String (juce::roundToInt (processor.busValeur[(size_t) b].load() * 100.0f)) + " %" : fr ("suit"),
                    zoneEnergie.getX() + 532, y, 60, 22, juce::Justification::centredRight);
    }

    // Snapshots
    cadre (g, zoneSnapshots, "Snapshots");

    // Grille
    cadre (g, zoneGrille, fr ("Grille d'accords"));
    legende (g, "Surprise", zoneGrille.getX() + 556, zoneGrille.getY() + 38, 70);
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (12.0f));
    if (messageCompost.isNotEmpty())
        g.drawText (messageCompost, zoneGrille.getRight() - 12 - 150, zoneGrille.getY() + 38, 150, metrics::row, juce::Justification::centredRight, true);

    // Partie
    cadre (g, zonePartie, "Partie");
    {
        const auto vp = processor.vuePartie();
        const int x = zonePartie.getX() + 12, y = zonePartie.getY() + 100;
        legende (g, "En cours", x, y, 80);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (16.0f));
        juce::String cours = fr (typesPartie[juce::jlimit (0, 7, (int) vp.courante.type)]);
        if (vp.courante.nom[0] != 0)
            cours << fr (" · ") << nomDe (vp.courante.nom, sizeof (vp.courante.nom));
        g.drawText (cours, x + 80, y, 244, metrics::row, juce::Justification::centredLeft, true);
        if (vp.enAttente)
        {
            const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
            g.setColour (clignote ? colours::accent : colours::dim);
            g.setFont (droz::ui::body (12.0f));
            juce::String a = fr ("armée : ") + fr (typesPartie[juce::jlimit (0, 7, (int) vp.armee.type)]);
            if (vp.armee.nom[0] != 0)
                a << fr (" · ") << nomDe (vp.armee.nom, sizeof (vp.armee.nom));
            g.drawText (a, x + 80, y + 22, 244, 18, juce::Justification::centredLeft, true);
        }
        legende (g, "Journal", x, y + 48, 80);
        g.setFont (droz::ui::body (12.0f));
        g.setColour (colours::text.withAlpha (0.8f));
        if (dernieres.isEmpty())
        {
            g.setColour (colours::dim);
            g.drawText (fr ("rien encore"), x, y + 72, 320, 18, juce::Justification::centredLeft);
        }
        for (int i = 0; i < dernieres.size(); ++i)
            g.drawText (dernieres[i], x, y + 72 + i * 18, 324, 18, juce::Justification::centredLeft, true);
    }
}

void Contenu::resized()
{
    const int r = metrics::row;
    quantif.setBounds (130, 54, 440, 28);
    liveB.setBounds (636, 56, 116, r);
    ecoutentB.setBounds (758, 56, 110, r);
    voyant.setBounds (W - 16 - 60 - 52, 8, 48, 28);
    journalB.setBounds (874, 56, 110, r);

    const auto zt = zoneTonalite;
    tonique.setBounds (zt.getX() + 12, zt.getY() + 34, zt.getWidth() - 24, 30);
    mode.setBounds (zt.getX() + 62, zt.getY() + 76, 200, r);
    transposition.setBounds (zt.getX() + 356, zt.getY() + 76, 100, r);

    const auto zd = zoneDrop;
    dropB.setBounds (zd.getX() + 12, zd.getY() + 32, 180, 34);
    annulerB.setBounds (zd.getX() + 200, zd.getY() + 32, 100, 34);
    montee.setBounds (zd.getX() + 312, zd.getY() + 37, 136, r);
    respiration.setBounds (zd.getX() + 456, zd.getY() + 37, 136, r);
    intensite.setBounds (zd.getX() + 92, zd.getY() + 78, 200, r);

    const auto ze = zoneEnergie;
    energie.setBounds (ze.getX() + 4, ze.getY() + 34, 520, 28);
    recB.setBounds (ze.getX() + 12, ze.getY() + 70, 140, r);
    effacerB.setBounds (ze.getX() + 160, ze.getY() + 70, 100, r);
    longueurGeste.setBounds (ze.getX() + 268, ze.getY() + 70, 140, r);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const int y = ze.getY() + 128 + b * 24;
        verrous[(size_t) b].setBounds (ze.getX() + 136, y, 22, 22);
        curseursBus[(size_t) b].setBounds (ze.getX() + 164, y, 370, 22);
    }

    const auto zs = zoneSnapshots;
    pads.setBounds (zs.getX() + 12, zs.getY() + 32, zs.getWidth() - 24, 196);
    fondu.setBounds (zs.getX() + 12, zs.getY() + 236, zs.getWidth() - 24, r);
    galaxyBox.setBounds (zs.getX() + 110, zs.getY() + 6, 180, 22);
    avecTonalite.setBounds (zs.getX() + 12, zs.getY() + 266, 158, r);
    avecPartie.setBounds (zs.getX() + 178, zs.getY() + 266, 158, r);

    const auto zp = zonePartie;
    typePartie.setBounds (zp.getX() + 12, zp.getY() + 32, 120, r);
    nomPartie.setBounds (zp.getX() + 140, zp.getY() + 32, zp.getWidth() - 152, r);
    lancerPartie.setBounds (zp.getX() + 12, zp.getY() + 64, 158, r);
    renommerB.setBounds (zp.getX() + 178, zp.getY() + 64, 158, r);

    const auto zg = zoneGrille;
    choixGrilles.setBounds (zg.getX() + 160, zg.getY() + 6, 240, r);
    saisieB.setBounds (zg.getX() + 416, zg.getY() + 6, 130, r);
    dureeSaisie.setBounds (zg.getX() + 554, zg.getY() + 6, 140, r);
    sortieB.setBounds (zg.getX() + 702, zg.getY() + 6, 110, r);
    effacerGrilleB.setBounds (zg.getX() + 820, zg.getY() + 6, 110, r);
    genererB.setBounds (zg.getX() + 12, zg.getY() + 38, 120, r);
    styleCompost.setBounds (zg.getX() + 140, zg.getY() + 38, 140, r);
    nbAccords.setBounds (zg.getX() + 288, zg.getY() + 38, 120, r);
    quatreSonsB.setBounds (zg.getX() + 416, zg.getY() + 38, 120, r);
    surprise.setBounds (zg.getX() + 620, zg.getY() + 38, 170, r);
    pasGrille.setBounds (zg.getX() + 12, zg.getY() + 72, zg.getWidth() - 24, zg.getHeight() - 84);
    infos[6].setBounds (zg.getRight() - 30, zg.getY() + 8, 20, 20);

    const juce::Rectangle<int> zones[] = { zoneTonalite, zoneDrop, zoneEnergie, zoneSnapshots, zonePartie };
    for (size_t i = 0; i < 5; ++i)
        infos[i].setBounds (zones[i].getRight() - 30, zones[i].getY() + 6, 20, 20);
    infos[5].setBounds (578, 58, 20, 20);

    panneauJournal.setBounds (200, 120, 600, 560);
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p), contenu (p)
{
    addAndMakeVisible (contenu);
    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (W) / H);
    setSize (width, height > 0 ? height : width * H / W);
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
