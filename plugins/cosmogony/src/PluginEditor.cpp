#include "PluginEditor.h"
#include "Presets.h"
#include "StylesDS.h"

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
const juce::Rectangle<int> zoneEntete { 16, 92, 1248, 92 };
const juce::Rectangle<int> zoneDeroule { 16, 196, 240, 404 };
const juce::Rectangle<int> zoneGrille { 268, 196, 724, 404 };
const juce::Rectangle<int> zoneScenes { 1004, 196, 260, 404 };
const juce::Rectangle<int> zoneJeu { 16, 612, 520, 216 };
const juce::Rectangle<int> zoneEntrer { 548, 612, 300, 216 };
const juce::Rectangle<int> zoneLooper { 860, 612, 404, 216 };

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
juce::Colour couleurCible (int c)
{
    static const juce::Colour k[cosmo::looper::nbCibles] = {
        juce::Colour (0xffffa43a), juce::Colour (0xff3fc1d9), juce::Colour (0xff62b57a), juce::Colour (0xffb48cf2),
        juce::Colour (0xfff2c94c), juce::Colour (0xffb08560), juce::Colour (0xff8c93e0), juce::Colour (0xffe86fa8),
    };
    return k[juce::jlimit (0, cosmo::looper::nbCibles - 1, c)];
}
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
//==== Grille vivante =============================================================================================
namespace
{
const char* nomsLignes[] = { "Accords", "Parties · drops", "Live", "Générateurs", "Courbes", "Boucles" };
} // namespace

void VueLive::noterEvenement (const droz::boson::Evenement& e)
{
    if (e.type == droz::boson::TypeEvenement::presence || e.type == droz::boson::TypeEvenement::aucun)
        return;
    auto& x = evs[(size_t) teteEv];
    x.pos = e.positionNoires;
    x.type = (uint8_t) e.type;
    x.source = (uint8_t) e.source;
    x.note = e.note;
    x.valeur = e.valeur;
    teteEv = (teteEv + 1) % (int) evs.size();
    nbEv = juce::jmin (nbEv + 1, (int) evs.size());
}

void VueLive::noterCourbes (double position, float e, float d, float c, float s)
{
    auto& p = hist[(size_t) teteHist];
    p.pos = position;
    p.v[0] = e; p.v[1] = d; p.v[2] = c; p.v[3] = s;
    teteHist = (teteHist + 1) % (int) hist.size();
    nbHist = juce::jmin (nbHist + 1, (int) hist.size());
}

void VueLive::paint (juce::Graphics& g)
{
    const auto zone = getLocalBounds().toFloat();
    g.setColour (colours::background.withAlpha (0.6f));
    g.fillRoundedRectangle (zone, metrics::corner);
    const float gauche = 96.0f, largeur = zone.getWidth() - gauche - 6.0f;
    const int nbLignes = 6;
    const float hL = (zone.getHeight() - 4.0f) / (float) nbLignes;
    const double npm = juce::jmax (0.5, processor.noiresParMesureVue.load());
    const double maintenant = processor.positionVue.load();
    const double debutFenetre = maintenant - 2.0 * npm, longueurFenetre = 8.0 * npm;
    const auto X = [&] (double pos) { return gauche + (float) ((pos - debutFenetre) / longueurFenetre) * largeur; };
    const auto ligne = [&] (int i) { return juce::Rectangle<float> (gauche, 2.0f + hL * (float) i, largeur, hL - 2.0f); };

    // Fond des lignes, mesures, noms
    for (int i = 0; i < nbLignes; ++i)
    {
        const auto r = ligne (i);
        g.setColour (colours::panel.brighter (0.04f));
        g.fillRect (r);
        g.setColour (colours::dim);
        g.setFont (droz::ui::caps (8.5f));
        g.drawText (droz::ui::upper (fr (nomsLignes[i])), 6, (int) r.getY(), (int) gauche - 10, (int) r.getHeight(), juce::Justification::centredLeft);
    }
    {
        const double premiere = std::ceil (debutFenetre / npm) * npm;
        g.setFont (droz::ui::body (10.0f));
        for (double m = premiere; m < debutFenetre + longueurFenetre; m += npm)
        {
            const float x = X (m);
            g.setColour (colours::line.withAlpha (0.6f));
            g.drawVerticalLine ((int) x, 2.0f, zone.getBottom() - 2.0f);
            g.setColour (colours::dim);
            g.drawText (juce::String ((int) std::floor (m / npm) + 1), (int) x + 2, 2, 30, 12, juce::Justification::centredLeft);
        }
    }

    // 0. Accords : la grille qui joue, depuis le pas en cours (et les precedents), blocs a leur duree
    {
        const auto r = ligne (0).reduced (0.0f, 3.0f);
        const int gi = juce::jlimit (0, cosmo::nbGrilles - 1, processor.grilleVue.load());
        const auto& gr = grilles[(size_t) gi];
        const int pas = processor.pasVue.load();
        if (pas >= 0 && pas < gr.nb)
        {
            const int mode = processor.modeEntendu.load();
            const double debutPas = processor.debutPasVue.load();
            const auto duree = [&] (int k) { return (double) gr.pas[(size_t) ((k % gr.nb + gr.nb) % gr.nb)].duree / cosmo::ticksMesure * npm; };
            // reculer jusqu'au debut de la fenetre
            int k = pas;
            double t = debutPas;
            for (int garde = 0; garde < 256 && t > debutFenetre; ++garde)
            {
                --k;
                t -= duree (k);
            }
            for (int garde = 0; garde < 512 && t < debutFenetre + longueurFenetre; ++garde, ++k)
            {
                const auto& a = gr.pas[(size_t) ((k % gr.nb + gr.nb) % gr.nb)];
                const double d = duree (k);
                if (a.degre > 0)
                {
                    const float x0 = juce::jmax (gauche, X (t)), x1 = juce::jmin (gauche + largeur, X (t + d));
                    if (x1 > x0 + 1.0f)
                    {
                        const bool enCours = maintenant >= t && maintenant < t + d;
                        g.setColour (enCours ? colours::accent.withAlpha (0.85f) : pal::padPlein.brighter (a.tenu ? 0.05f : 0.2f));
                        g.fillRoundedRectangle (x0 + (a.tenu ? 0.0f : 1.0f), r.getY(), x1 - x0 - (a.tenu ? 0.0f : 2.0f), r.getHeight(), 2.0f);
                        if (! a.tenu)
                        {
                            char nom[24];
                            cosmo::harmonie::nom (a, mode, nom, (int) sizeof (nom));
                            g.setColour (enCours ? juce::Colours::black : colours::text);
                            g.setFont (droz::ui::body (11.0f));
                            g.drawText (juce::String::fromUTF8 (nom), juce::Rectangle<float> (x0 + 3.0f, r.getY(), x1 - x0 - 4.0f, r.getHeight()),
                                        juce::Justification::centredLeft, true);
                        }
                    }
                }
                t += d;
            }
        }
        else
        {
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (fr ("pas de grille qui joue"), r.withTrimmedLeft (6.0f), juce::Justification::centredLeft);
        }
    }

    // 1. Parties et drops : la partie en cours, celle qui est armee, la montee et l'impact (Nova)
    {
        const auto r = ligne (1).reduced (0.0f, 3.0f);
        const auto vp = processor.vuePartie();
        juce::String cours = fr (typesPartie[juce::jlimit (0, 7, (int) vp.courante.type)]);
        if (vp.courante.nom[0] != 0)
            cours << fr (" · ") << nomDe (vp.courante.nom, sizeof (vp.courante.nom));
        const double impact = processor.mesureImpactVue.load();
        const int phase = processor.phaseDrop.load();
        float finCourante = gauche + largeur;
        if (phase != 0 && impact > 0.0)
        {
            const double montee = juce::jmax (1, juce::roundToInt (processor.apvts.getRawParameterValue ("montee")->load())) * npm;
            const float xm = juce::jmax (gauche, X (impact - montee)), xi = juce::jmin (gauche + largeur, X (impact));
            if (xi > xm)
            {
                juce::ColourGradient cg (colours::accent.withAlpha (0.05f), xm, 0.0f, colours::accent.withAlpha (0.6f), xi, 0.0f, false);
                g.setGradientFill (cg);
                g.fillRect (xm, r.getY(), xi - xm, r.getHeight());
            }
            if (X (impact) <= gauche + largeur)
            {
                g.setColour (colours::accent);
                g.fillRect (X (impact) - 1.0f, r.getY() - 2.0f, 3.0f, r.getHeight() + 4.0f);
                g.setFont (droz::ui::caps (9.0f));
                g.drawText ("NOVA", (int) X (impact) + 4, (int) r.getY(), 50, (int) r.getHeight(), juce::Justification::centredLeft);
            }
            finCourante = juce::jmin (finCourante, juce::jmax (gauche, xm));
        }
        g.setColour (pal::bleu.withAlpha (0.25f));
        g.fillRoundedRectangle (gauche, r.getY(), finCourante - gauche, r.getHeight(), 2.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (cours, juce::Rectangle<float> (gauche + 4.0f, r.getY(), juce::jmax (40.0f, finCourante - gauche - 8.0f), r.getHeight()),
                    juce::Justification::centredLeft, true);
        if (vp.enAttente)
        {
            const double prochaine = std::ceil (maintenant / npm + 1e-9) * npm;
            const float xa = X (prochaine);
            g.setColour ((juce::Time::getMillisecondCounter() / 250) % 2 == 0 ? colours::accent : colours::dim);
            g.drawVerticalLine ((int) xa, r.getY(), r.getBottom());
            juce::String a = fr ("→ ") + fr (typesPartie[juce::jlimit (0, 7, (int) vp.armee.type)]);
            if (vp.armee.nom[0] != 0)
                a << fr (" · ") << nomDe (vp.armee.nom, sizeof (vp.armee.nom));
            g.drawText (a, (int) xa + 4, (int) r.getY(), 160, (int) r.getHeight(), juce::Justification::centredLeft, true);
        }
    }

    // 2. Live : ce qui est tombe (journal) et les snapshots armes
    {
        const auto r = ligne (2).reduced (0.0f, 3.0f);
        g.setFont (droz::ui::body (10.0f));
        for (const auto& e : processor.journal())
        {
            const float x = X (e.position);
            if (x < gauche || x > gauche + largeur)
                continue;
            g.setColour (pal::boutonOnLine);
            g.fillEllipse (x - 3.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f);
            juce::String t = PluginProcessor::texteEntree (e).fromFirstOccurrenceOf ("  ", false, false);
            g.drawText (t, (int) x + 5, (int) r.getY(), 120, (int) r.getHeight(), juce::Justification::centredLeft, true);
        }
        if (const int arme = processor.snapshotArme.load(); arme >= 0)
        {
            g.setColour (colours::accent);
            g.drawText (fr ("scène ") + juce::String (arme + 1) + fr (" armée"), juce::Rectangle<float> (X (maintenant) + 6.0f, r.getY(), 120.0f, r.getHeight()),
                        juce::Justification::centredLeft, true);
        }
    }

    // 3. Generateurs : les frappes, fills et commandes des plugins qui ecoutent
    {
        const auto r = ligne (3).reduced (0.0f, 2.0f);
        for (int i = 0; i < nbEv; ++i)
        {
            const auto& e = evs[(size_t) i];
            if (e.source == (uint8_t) droz::boson::Source::cosmogony)
                continue;
            const float x = X (e.pos);
            if (x < gauche || x > gauche + largeur)
                continue;
            const auto c = pal::bus[(size_t) juce::jlimit (0, 7, (int) e.source)];
            g.setColour (c);
            if (e.type == (uint8_t) droz::boson::TypeEvenement::frappe)
            {
                const float h = r.getHeight() * (e.note == 36 ? 1.0f : 0.55f);
                g.fillRect (x - 1.0f, r.getBottom() - h, 2.0f, h);
            }
            else
                g.fillEllipse (x - 3.0f, r.getY() + 1.0f, 6.0f, 6.0f);
        }
        if (ecoutent.isEmpty())
        {
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (10.0f));
            g.drawText (fr ("aucun générateur n'écoute"), r.withTrimmedLeft (6.0f), juce::Justification::centredLeft);
        }
        else
        {
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (10.0f));
            g.drawText (ecoutent.joinIntoString (" · "), juce::Rectangle<float> (X (maintenant) + 6.0f, r.getY(), largeur * 0.7f, 12.0f),
                        juce::Justification::centredLeft, true);
        }
    }

    // 4. Courbes : energie, densite, complexite, symetrie effectives (le passe)
    {
        const auto r = ligne (4).reduced (0.0f, 2.0f);
        const int cibles[4] = { 0, 1, 2, 3 };
        for (int c = 0; c < 4; ++c)
        {
            juce::Path p;
            bool premier = true;
            for (int k = 0; k < nbHist; ++k)
            {
                const auto& pt = hist[(size_t) ((teteHist - nbHist + k + (int) hist.size()) % (int) hist.size())];
                const float x = X (pt.pos);
                if (x < gauche || x > X (maintenant) + 1.0f)
                {
                    premier = true;
                    continue;
                }
                const float y = r.getBottom() - pt.v[c] * r.getHeight();
                if (premier) p.startNewSubPath (x, y); else p.lineTo (x, y);
                premier = false;
            }
            g.setColour (couleurCible (cibles[c]).withAlpha (0.9f));
            g.strokePath (p, juce::PathStrokeType (1.4f));
        }
    }

    // 5. Boucles du looper : chaque prise, repetee sur la fenetre
    {
        const auto r = ligne (5).reduced (0.0f, 2.0f);
        int n = 0;
        for (int i = 0; i < cosmo::looper::nbPrises; ++i)
            n += processor.prisesVues[(size_t) i].utilisee.load() ? 1 : 0;
        const float h = n > 0 ? juce::jmin (6.0f, r.getHeight() / (float) n) : 0.0f;
        int rang = 0;
        for (int i = 0; i < cosmo::looper::nbPrises; ++i)
        {
            const auto& v = processor.prisesVues[(size_t) i];
            if (! v.utilisee.load())
                continue;
            const float y = r.getY() + h * (float) rang++;
            const int ph = v.phase.load();
            const double l = juce::jmax (1, v.mesures.load()) * npm;
            auto c = couleurCible (v.cible.load());
            if (v.muette.load() || ph == 1)
                c = c.withAlpha (0.3f);
            // le debut de la boucle en cours, puis ses tours suivants
            const double depart = maintenant - (double) v.progression.load() * l;
            g.setColour (c);
            for (double t = depart - 2.0 * l; t < debutFenetre + longueurFenetre; t += l)
            {
                const float x0 = juce::jmax (gauche, X (t)), x1 = juce::jmin (gauche + largeur, X (t + l));
                if (x1 > x0 + 1.0f && ph >= 2)
                    g.fillRoundedRectangle (x0 + 1.0f, y, x1 - x0 - 2.0f, juce::jmax (2.0f, h - 1.0f), 1.5f);
            }
        }
        if (n == 0)
        {
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (10.0f));
            g.drawText (fr ("aucune prise : Rec dans le looper"), r.withTrimmedLeft (6.0f), juce::Justification::centredLeft);
        }
    }

    // Tete de lecture
    g.setColour (colours::accent);
    g.fillRect (X (maintenant) - 0.75f, 0.0f, 1.5f, zone.getHeight());
}

//==== Pads XY (repris du Drum Sequencer) =========================================================================
void PadXY::paint (juce::Graphics& g)
{
    const auto z = zone();
    g.setColour (pal::padPlein);
    g.fillRoundedRectangle (z, 3.0f);
    g.setColour (colours::line.withAlpha (0.5f));
    for (int k = 1; k < 4; ++k)
    {
        g.drawVerticalLine (juce::roundToInt (z.getX() + z.getWidth() * k / 4.0f), z.getY(), z.getBottom());
        g.drawHorizontalLine (juce::roundToInt (z.getY() + z.getHeight() * k / 4.0f), z.getX(), z.getRight());
    }
    g.setColour (colours::line);
    g.drawRoundedRectangle (z.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (10.5f));
    g.drawText (fr ("↑ ") + fr (ny), z.reduced (5.0f, 3.0f).removeFromTop (14.0f), juce::Justification::centredLeft);
    g.drawText (fr (nx) + fr (" →"), z.reduced (5.0f, 3.0f).removeFromBottom (14.0f), juce::Justification::centredLeft);

    const float vx = processor.apvts.getParameter (px)->getValue(), vyBrut = processor.apvts.getParameter (py)->getValue();
    const float vy = inverserY ? 1.0f - vyBrut : vyBrut;
    const auto point = [&z] (float x, float y)
    { return juce::Point<float> (z.getX() + 8.0f + x * (z.getWidth() - 16.0f), z.getBottom() - 8.0f - y * (z.getHeight() - 16.0f)); };
    const juce::Point<float> p = point (vx, vy);
    // valeurs de la main, en %
    g.setColour (colours::text.withAlpha (0.8f));
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (juce::String (juce::roundToInt (vx * 100.0f)) + " / " + juce::String (juce::roundToInt (vyBrut * 100.0f)),
                z.reduced (5.0f, 3.0f).removeFromTop (14.0f), juce::Justification::centredRight);

    // l'arc : son chemin autour du point, et ou il en est
    auto* pa = processor.apvts.getRawParameterValue ("arc");
    static constexpr int L[] = { 0, 8, 16, 32 };
    const int arcL = L[juce::jlimit (0, 3, juce::roundToInt (pa->load()))];
    const bool arcIci = arcL > 1 && (! estForme || processor.apvts.getRawParameterValue ("arc_cible")->load() > 0.5f);
    if (arcIci)
    {
        const int forme = juce::roundToInt (processor.apvts.getRawParameterValue ("arc_forme")->load());
        const int prof = juce::roundToInt (processor.apvts.getRawParameterValue ("arc_profondeur")->load());
        // Energie : densite et energie montent ensemble ; Forme : complexite monte, asymetrie monte (symetrie baisse)
        juce::Path chemin;
        for (int b = 0; b < arcL; ++b)
        {
            const float q = PluginProcessor::arcA (forme, prof, arcL, b);
            const auto pt = point (juce::jlimit (0.0f, 1.0f, vx + q), juce::jlimit (0.0f, 1.0f, vy + q));
            if (b == 0)
                chemin.startNewSubPath (pt);
            else
                chemin.lineTo (pt);
        }
        g.setColour (colours::accent.withAlpha (0.7f));
        g.strokePath (chemin, juce::PathStrokeType (1.5f));
        const float q = processor.arcValeurVue.load();
        g.setColour (colours::text);
        g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (point (juce::jlimit (0.0f, 1.0f, vx + q), juce::jlimit (0.0f, 1.0f, vy + q))), 1.5f);
    }
    // ce qui part vraiment (looper compris), en petit point bleu
    if (entenduX >= 0.0f && entenduY >= 0.0f)
    {
        const float ey = inverserY ? 1.0f - entenduY : entenduY;
        g.setColour (pal::bleu.withAlpha (0.8f));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (point (entenduX, ey)));
    }
    g.setColour (colours::accent.withAlpha (tire ? 0.35f : 0.2f));
    g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (p));
    g.setColour (colours::accent);
    g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (p));
}

void PadXY::regler (juce::Point<float> p)
{
    const auto z = zone();
    const float vx = juce::jlimit (0.0f, 1.0f, (p.x - z.getX() - 8.0f) / (z.getWidth() - 16.0f));
    const float vy = juce::jlimit (0.0f, 1.0f, (z.getBottom() - 8.0f - p.y) / (z.getHeight() - 16.0f));
    processor.apvts.getParameter (px)->setValueNotifyingHost (vx);
    processor.apvts.getParameter (py)->setValueNotifyingHost (inverserY ? 1.0f - vy : vy);
    repaint();
}

void PadXY::mouseDown (const juce::MouseEvent& e)
{
    tire = true;
    processor.apvts.getParameter (px)->beginChangeGesture();
    processor.apvts.getParameter (py)->beginChangeGesture();
    regler (e.position);
}

void PadXY::mouseDrag (const juce::MouseEvent& e) { regler (e.position); }

void PadXY::mouseUp (const juce::MouseEvent&)
{
    tire = false;
    processor.apvts.getParameter (px)->endChangeGesture();
    processor.apvts.getParameter (py)->endChangeGesture();
    repaint();
}

void PadXY::mouseDoubleClick (const juce::MouseEvent&)
{
    for (auto* id : { px, py })
    {
        auto* prm = processor.apvts.getParameter (id);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->getDefaultValue());
        prm->endChangeGesture();
    }
    repaint();
}

//==== Looper en mode mapping ======================================================================================
void ListePrises::rafraichir()
{
    plugins.clear();
    types.clear();
    std::vector<std::pair<int64_t, int>> ordre;
    for (int i = 0; i < cosmo::looper::nbPrises; ++i)
    {
        const auto& v = processor.prisesVues[(size_t) i];
        if (! v.utilisee.load())
            continue;
        formes[(size_t) i] = processor.formePrise (i);
        noms[(size_t) i] = processor.nomPrise (i);
        tags[(size_t) i] = processor.tagsPrise (i);
        const auto& t = tags[(size_t) i];
        if (t.size() > 0)
            plugins.addIfNotAlreadyThere (t[0]);
        for (int k = 1; k < t.size(); ++k)
            types.addIfNotAlreadyThere (t[k]);
        const bool garde = (filtrePlugin.isEmpty() || (t.size() > 0 && t[0] == filtrePlugin))
                        && (filtreType.isEmpty() || t.indexOf (filtreType) >= 1);
        if (garde)
            ordre.push_back ({ v.heureMs.load() * 256 + (int64_t) i, i }); // la plus recente en haut
    }
    plugins.sort (true);
    types.sort (true);
    std::sort (ordre.begin(), ordre.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
    visibles.clear();
    for (const auto& o : ordre)
        visibles.push_back (o.second);
    premiere = juce::jlimit (0, juce::jmax (0, (int) visibles.size() - getHeight() / hauteurLigne), premiere);
    repaint();
}

int ListePrises::ligneSous (int y) const
{
    const int k = premiere + y / hauteurLigne;
    return k >= 0 && k < (int) visibles.size() ? visibles[(size_t) k] : -1;
}

void ListePrises::paint (juce::Graphics& g)
{
    static const char* phases[] = { "", "attend", "rec", "boucle" };
    if (visibles.empty())
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawFittedText (fr (processor.recLooper.load()
                                  ? "Rec allumé : touche un geste, un réglage d'un plugin Droz ou joue sur le canal du looper."
                                  : (filtrePlugin.isNotEmpty() || filtreType.isNotEmpty() ? "Aucune prise pour ce filtre."
                                                                                          : "Allume Rec puis touche ce que tu veux enregistrer : chaque réglage touché devient une prise.")),
                          getLocalBounds().reduced (8), juce::Justification::centred, 3);
        return;
    }
    const int nbVisibles = getHeight() / hauteurLigne;
    const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
    for (int k = 0; k < nbVisibles && premiere + k < (int) visibles.size(); ++k)
    {
        const int i = visibles[(size_t) (premiere + k)];
        const auto& v = processor.prisesVues[(size_t) i];
        const auto r = juce::Rectangle<float> (0.0f, (float) (k * hauteurLigne), (float) getWidth() - 6.0f, (float) hauteurLigne - 2.0f);
        g.setColour (colours::panel.brighter (0.05f));
        g.fillRoundedRectangle (r, 2.0f);
        const int cible = v.cible.load(), ph = v.phase.load();
        const bool muette = v.muette.load();
        auto c = couleurCible (cible);
        if (muette)
            c = c.withAlpha (0.35f);
        g.setColour (c);
        g.fillEllipse (r.getX() + 5.0f, r.getY() + 5.0f, 7.0f, 7.0f);
        // ligne 1 : plugin · reglage
        g.setColour (muette ? colours::dim : colours::text);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (noms[(size_t) i], juce::Rectangle<float> (r.getX() + 16.0f, r.getY() + 1.0f, 180.0f, 13.0f), juce::Justification::centredLeft, true);
        // ligne 2 : heure, mesure, longueur, tags
        const auto h = juce::Time ((juce::int64) v.heureMs.load());
        juce::String l2 = h.formatted ("%H:%M") + fr (" · mes. ") + juce::String (v.mesure.load() + 1) + fr (" · ")
                        + juce::String (v.mesures.load()) + fr (" mes.");
        const auto& t = tags[(size_t) i];
        for (int q = 1; q < t.size(); ++q)
            l2 << fr (" · #") << t[q];
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (9.5f));
        g.drawText (l2, juce::Rectangle<float> (r.getX() + 16.0f, r.getY() + 13.0f, 180.0f, 12.0f), juce::Justification::centredLeft, true);
        // forme
        const auto zf = juce::Rectangle<float> (r.getX() + 202.0f, r.getY() + 3.0f, 84.0f, r.getHeight() - 6.0f);
        g.setColour (colours::background);
        g.fillRect (zf);
        const auto& f = formes[(size_t) i];
        g.setColour (c);
        if (cible == (int) cosmo::looper::Cible::midi)
        {
            for (int q = 0; q < 64; ++q)
                if (f[(size_t) q] > 0.0f)
                    g.fillRect (zf.getX() + zf.getWidth() * (float) q / 64.0f, zf.getBottom() - f[(size_t) q] * zf.getHeight(), 2.0f, 2.0f);
        }
        else if (ph == 3)
        {
            juce::Path p;
            for (int q = 0; q < 64; ++q)
            {
                const float x = zf.getX() + zf.getWidth() * (float) q / 63.0f, y = zf.getBottom() - f[(size_t) q] * zf.getHeight();
                if (q == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.strokePath (p, juce::PathStrokeType (1.2f));
        }
        if (ph >= 2)
        {
            g.setColour (colours::text.withAlpha (0.7f));
            g.drawVerticalLine ((int) (zf.getX() + zf.getWidth() * v.progression.load()), zf.getY(), zf.getBottom());
        }
        // etat, M, x
        g.setColour (ph == 2 ? (clignote ? juce::Colour (0xfff2262e) : colours::dim) : (ph == 1 ? colours::accent : colours::dim));
        g.setFont (droz::ui::caps (8.5f));
        g.drawText (droz::ui::upper (fr (muette ? "coupée" : phases[juce::jlimit (0, 3, ph)])), (int) r.getX() + 290, (int) r.getY(), 40,
                    (int) r.getHeight(), juce::Justification::centredLeft);
        const auto zm = juce::Rectangle<float> (r.getRight() - 44.0f, r.getY() + 4.0f, 20.0f, r.getHeight() - 8.0f);
        const auto zx = juce::Rectangle<float> (r.getRight() - 22.0f, r.getY() + 4.0f, 20.0f, r.getHeight() - 8.0f);
        g.setColour (muette ? pal::boutonOn : pal::bouton);
        g.fillRoundedRectangle (zm, 2.0f);
        g.fillRoundedRectangle (zx, 2.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("M", zm, juce::Justification::centred);
        g.drawText (fr ("×"), zx, juce::Justification::centred);
    }
    // barre de defilement
    if ((int) visibles.size() > nbVisibles)
    {
        const float hTotal = (float) getHeight();
        const float part = (float) nbVisibles / (float) visibles.size();
        const float y0 = hTotal * (float) premiere / (float) visibles.size();
        g.setColour (colours::line);
        g.fillRoundedRectangle ((float) getWidth() - 4.0f, y0, 3.0f, juce::jmax (8.0f, hTotal * part), 1.5f);
    }
}

void ListePrises::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int pas = w.deltaY < 0.0f ? 1 : (w.deltaY > 0.0f ? -1 : 0);
    premiere = juce::jlimit (0, juce::jmax (0, (int) visibles.size() - getHeight() / hauteurLigne), premiere + pas);
    repaint();
}

void ListePrises::mouseMove (const juce::MouseEvent& e)
{
    const int i = ligneSous (e.y);
    if (i < 0)
    {
        setTooltip (fr ("Les prises, la plus récente en haut. M = couper / remettre, × = supprimer. Molette : défiler."));
        return;
    }
    setTooltip (noms[(size_t) i] + "\n" + tags[(size_t) i].joinIntoString (fr (" · "))
                + fr ("\nM = couper / remettre, × = supprimer. Clic pendant l'enregistrement : boucler tout de suite."));
}

void ListePrises::mouseUp (const juce::MouseEvent& e)
{
    const int i = ligneSous (e.y);
    if (i < 0 || ! processor.prisesVues[(size_t) i].utilisee.load())
        return;
    using O = PluginProcessor::Ordre;
    const int droite = getWidth() - 6;
    if (e.x >= droite - 22)
        processor.envoyer ({ O::supprimerPrise, (int8_t) i });
    else if (e.x >= droite - 44)
        processor.envoyer ({ O::muterPrise, (int8_t) i, (int8_t) (processor.prisesVues[(size_t) i].muette.load() ? 0 : 1) });
    else if (processor.prisesVues[(size_t) i].phase.load() == 2)
        processor.envoyer ({ O::finirPrise, (int8_t) i }); // clic pendant l'enregistrement : boucler tout de suite
}

} // namespace cosmoui

//==============================================================================
Contenu::Contenu (PluginProcessor& p)
    : processor (p),
      quantif (p, "quantification", { fr ("Immédiat"), "Temps", "Mesure", "Fin de grille", "Cycle" }, 0, false),
      tonique (p, "tonique", { "Do", fr ("Do♯"), fr ("Ré"), fr ("Mi♭"), "Mi", "Fa", fr ("Fa♯"), "Sol", fr ("La♭"), "La", fr ("Si♭"), "Si" }, 0, false),
      intensite (p, "intensite", { "1", "2", "3", "4", "5" }, 1, true),
      padEnergie (p, "densite", "energie", "Densité", "Énergie"),
      padForme (p, "complexite", "symetrie", "Complexité", "Asymétrie"),
      prises (p),
      pads (p),
      panneauJournal (p),
      choixGrilles (p),
      pasGrille (p),
      vue (p)
{
    setSize (W, H);
    auto& apvts = processor.apvts;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    const auto ajouter = [this] (juce::Component& c) { addAndMakeVisible (c); };
    const auto curseur = [&] (cosmoui::Curseur& s, const char* id, juce::Colour c, double defaut, const juce::String& aide,
                              std::unique_ptr<SA>& att)
    {
        s.setRange (0.0, 100.0, 0.1);
        s.setDoubleClickReturnValue (true, defaut);
        s.couleur = c;
        s.setTooltip (aide);
        att = std::make_unique<SA> (apvts, id, s);
        ajouter (s);
    };

    // --- Barre du haut ---
    quantif.setTooltip (fr ("Quand un ordre armé tombe (tonalité, partie, scène) : tout de suite, au temps, à la mesure, en fin de grille ou de cycle (8 mesures)."));
    ajouter (quantif);
    ecoutentB.setButtonText (fr ("Qui écoute · 0"));
    ecoutentB.setTooltip (fr ("Les plugins Droz reliés à Cosmogony (ils se signalent chaque seconde). Clic : la liste, avec leurs versions. "
                              "Un plugin absent de la liste ne suit pas Cosmogony : souvent une version trop ancienne."));
    ecoutentB.onClick = [this] { montrerEcoutent(); };
    ajouter (ecoutentB);
    curseurBoson = bosonUI.teteActuelle();
    addAndMakeVisible (voyant);
    journalB.setButtonText ("Journal");
    journalB.setTooltip (fr ("Le journal complet du live, à copier pour refaire le morceau."));
    journalB.onClick = [this] { panneauJournal.rafraichir(); panneauJournal.setVisible (! panneauJournal.isVisible()); panneauJournal.toFront (false); };
    ajouter (journalB);
    annulerToutB.setButtonText (fr ("Défaire"));
    annulerToutB.setTooltip (fr ("Annuler (Ctrl+Z) : le dernier changement fait à la main (réglages, grilles, scènes, prises du looper). "
                                 "Le journal, les Galaxies et la partie en cours ne bougent pas."));
    annulerToutB.onClick = [this] { if (processor.annuler()) repaint(); };
    ajouter (annulerToutB);
    refaireB.setButtonText ("Refaire");
    refaireB.setTooltip (fr ("Refaire (Ctrl+Maj+Z ou Ctrl+Y)."));
    refaireB.onClick = [this] { if (processor.refaire()) repaint(); };
    ajouter (refaireB);
    liveB.setTooltip (fr ("Le dossier de live, commun à tous les plugins Droz : Cosmogony y range ses Galaxies et le journal. "
                          "Enregistrer, ouvrir un autre live, en créer un, l'enregistrer sous un autre nom (« Live du 9 juin »)."));
    liveB.onClick = [this] { menuLive(); };
    ajouter (liveB);

    // --- En-tete : parametres generaux ---
    tonique.setTooltip (fr ("La tonique de tout le live. Le changement tombe à la quantification choisie en haut."));
    ajouter (tonique);
    {
        juce::String famille;
        for (int r = 0; r < droz::boson::nbGammes; ++r)
        {
            const auto& gm = droz::boson::gamme (r);
            if (fr (gm.famille) != famille)
            {
                famille = fr (gm.famille);
                mode.addSectionHeading (famille);
            }
            mode.addItem (fr (gm.nom), r + 1);
        }
    }
    mode.setTooltip (fr ("La gamme de tout le live : les 25 gammes de Compost. Les accords se bâtissent dessus (une pentatonique prend "
                         "sa gamme à 7 notes la plus proche) ; les générateurs reçoivent la gamme exacte."));
    modeA = std::make_unique<CA> (apvts, "mode", mode);
    ajouter (mode);
    for (int t = -12; t <= 12; ++t)
        transposition.addItem ((t > 0 ? "+" : "") + juce::String (t) + " dt", t + 13);
    transposition.setTooltip (fr ("Tout le live monte ou descend, en demi-tons, à la quantification."));
    transpoA = std::make_unique<CA> (apvts, "transposition", transposition);
    ajouter (transposition);
    curseur (swing, "swing", pal::bleu, 0.0, fr ("Swing de tout le live : 0 = droit, 100 = la double-croche impaire retardée d'un tiers. "
                                                 "Les générateurs qui écoutent l'appliquent. Double-clic : 0."), swingA);
    curseur (humain, "humain", pal::bleu, 0.0, fr ("Humanisation : petits écarts de temps et de force, toujours les mêmes à l'export. Double-clic : 0."), humainA);
    tempoB.setButtonText ("Tempo");
    tempoB.setClickingTogglesState (true);
    tempoB.setTooltip (fr ("Allumé : Cosmogony mène le tempo de Bitwig, par le script de contrôleur « Droz Cosmogony » "
                           "(à ajouter une fois dans Réglages > Contrôleurs). Éteint : le tempo reste celui de Bitwig. TouchOSC : /cosmo/tempo/pilote."));
    tempoBA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "tempo_pilote", tempoB);
    ajouter (tempoB);
    tempoS.setRange (40.0, 240.0, 0.1);
    tempoS.setDoubleClickReturnValue (true, 120.0);
    tempoS.couleur = pal::bleu;
    tempoS.setTooltip (fr ("Le tempo demandé à Bitwig (40 à 240 BPM). Double-clic : 120. TouchOSC : /cosmo/tempo."));
    tempoSA = std::make_unique<SA> (apvts, "tempo", tempoS);
    tempoS.onValueChange = [this] { repaint (zoneEntete); };
    ajouter (tempoS);
    tempoRampe.addItemList ({ fr ("D'un coup"), "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 1);
    tempoRampe.setTooltip (fr ("Comment Bitwig rejoint le nouveau tempo : d'un coup, ou en glissant sur 1 à 16 mesures."));
    tempoRampeA = std::make_unique<CA> (apvts, "tempo_rampe", tempoRampe);
    ajouter (tempoRampe);
    groove.addItemList (PluginProcessor::nomsGrooves(), 1);
    groove.setTooltip (fr ("Le groove commun : où tombe chaque double-croche et avec quelle force (Droit, Shuffle, Dilla, En avant, En arrière)."));
    grooveA = std::make_unique<CA> (apvts, "groove", groove);
    ajouter (groove);
    {
        styleDS.addItem (fr ("Chacun le sien"), 1);
        juce::String famille;
        for (int k = 0; k < cosmo::nbStylesDS; ++k)
        {
            if (fr (cosmo::stylesDS[k].famille) != famille)
            {
                famille = fr (cosmo::stylesDS[k].famille);
                styleDS.addSectionHeading (famille);
            }
            styleDS.addItem (fr (cosmo::stylesDS[k].nom), k + 2);
        }
    }
    styleDS.setTooltip (fr ("Le style imposé au Drum Sequencer (« Chacun le sien » : il garde le sien)."));
    styleDSA = std::make_unique<CA> (apvts, "style_ds", styleDS);
    ajouter (styleDS);
    styleGeneral.addItem (fr ("Aucun"), 1);
    {
        juce::String famille;
        for (int k = 0; k < cosmo::nbStylesDS; ++k)
        {
            if (fr (cosmo::stylesDS[k].famille) != famille)
            {
                famille = fr (cosmo::stylesDS[k].famille);
                styleGeneral.addSectionHeading (famille);
            }
            styleGeneral.addItem (fr (cosmo::stylesDS[k].nom), k + 2);
        }
    }
    styleGeneral.setTooltip (fr ("Le style de tout le live : chaque générateur (Drum Sequencer, Biocycles, Orbiter, Compost) prend le sien "
                                 "le plus proche. Le style DS et le style Compost, s'ils sont choisis, passent devant."));
    styleGeneralA = std::make_unique<CA> (apvts, "style_general", styleGeneral);
    ajouter (styleGeneral);
    styleCompostLive.addItem (fr ("Chacun le sien"), 1);
    for (int k = 0; k < cosmo::compostlien::nbStyles; ++k)
        styleCompostLive.addItem (fr (cosmo::compostlien::nomsStyles[k]), k + 2);
    styleCompostLive.setTooltip (fr ("Le style imposé aux générateurs tirés de Compost (« Chacun le sien » : ils gardent le leur)."));
    styleCompostLiveA = std::make_unique<CA> (apvts, "style_compost", styleCompostLive);
    ajouter (styleCompostLive);

    // --- Jeu a la main ---
    padEnergie.setTooltip (fr ("Geste Énergie : densité (→) et énergie (↑) de tout le live à la fois, comme le pad du Drum Sequencer. "
                               "La ligne orange : le chemin de l'arc ; le cercle blanc : où il en est ; le point bleu : ce qui part vraiment "
                               "(main + arc + looper). Double-clic : 50 / 50."));
    ajouter (padEnergie);
    padForme.inverserY = true;
    padForme.estForme = true;
    padForme.setTooltip (fr ("Geste Forme : complexité (→) et asymétrie (↑). En haut : décalages, phrases qui ne retombent pas carré ; "
                             "en bas : phrases carrées qui se répondent. L'arc le bouge aussi si « Ce que l'arc bouge » le dit. Double-clic : 50 / 50."));
    ajouter (padForme);
    // Arc (repris du Drum Sequencer) : un seul arc pour tout le live, que DS, Biocycles et Orbiter suivent
    arcBox.addItemList ({ "Arc off", "Arc 8 mes.", "Arc 16 mes.", "Arc 32 mes." }, 1);
    arcBox.setTooltip (fr ("L'arc : énergie et densité montent et descendent mesure par mesure, sur 8, 16 ou 32 mesures, pour tout le live. "
                           "Le Drum Sequencer, Biocycles et Orbiter le suivent (leur propre arc se met en pause)."));
    arcA = std::make_unique<CA> (apvts, "arc", arcBox);
    ajouter (arcBox);
    arcFormeBox.addItemList ({ fr ("Montée"), fr ("Montée 2e moitié"), "Vague", fr ("Montée puis chute") }, 1);
    arcFormeBox.setTooltip (fr ("La forme de l'arc."));
    arcFormeA = std::make_unique<CA> (apvts, "arc_forme", arcFormeBox);
    ajouter (arcFormeBox);
    arcProfondeurBox.addItemList ({ fr ("± 10 %"), fr ("± 20 %"), fr ("± 35 %"), fr ("± 50 %") }, 1);
    arcProfondeurBox.setTooltip (fr ("De combien l'arc pousse autour de la main."));
    arcProfondeurA = std::make_unique<CA> (apvts, "arc_profondeur", arcProfondeurBox);
    ajouter (arcProfondeurBox);
    arcCibleBox.addItemList ({ fr ("Bouge : énergie"), fr ("Bouge : énergie + forme") }, 1);
    arcCibleBox.setTooltip (fr ("Ce que l'arc bouge : seulement le geste Énergie, ou aussi le geste Forme (plus complexe et moins carré en montant)."));
    arcCibleA = std::make_unique<CA> (apvts, "arc_cible", arcCibleBox);
    ajouter (arcCibleBox);
    arcDropB.setButtonText ("Fin en drop");
    arcDropB.setClickingTogglesState (true);
    arcDropB.setTooltip (fr ("L'arc finit en drop : la montée part pour que l'impact tombe sur la mesure 1 de l'arc suivant (quand l'hôte joue)."));
    arcDropA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "arc_drop", arcDropB);
    ajouter (arcDropB);
    dropB.setButtonText ("Drop");
    dropB.texteOff = dropB.bordOff = colours::accent;
    dropB.setTooltip (fr ("Lance un drop : la montée part à la prochaine mesure, puis la respiration et l'impact (Nova). Note MIDI 36."));
    dropB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::drop }); };
    ajouter (dropB);
    annulerB.setButtonText ("Annuler");
    annulerB.setTooltip (fr ("Annule le drop avant l'impact. Note MIDI 37."));
    annulerB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::annulerDrop }); };
    ajouter (annulerB);
    for (int m = 1; m <= 32; ++m)
        montee.addItem (fr ("montée ") + juce::String (m) + " mes.", m);
    montee.setTooltip (fr ("Longueur de la montée avant l'impact."));
    monteeA = std::make_unique<CA> (apvts, "montee", montee);
    ajouter (montee);
    respiration.addItemList ({ "resp. aucune", "resp. croche", "resp. 1 temps", "resp. 2 temps", "resp. 1 mesure" }, 1);
    respiration.setTooltip (fr ("Le vide juste avant l'impact."));
    respirationA = std::make_unique<CA> (apvts, "respiration", respiration);
    ajouter (respiration);
    intensite.setTooltip (fr ("Force du drop : 1 très léger, 3 naturel, 5 abusé. Se change en live."));
    ajouter (intensite);

    // --- Mode Entrer et effets ---
    entrer.addItem (fr ("Tout le live"), 1);
    for (int b = 0; b < droz::boson::nbBus; ++b)
        entrer.addItem (juce::String (b + 1) + fr (" · ") + fr (nomsBus[b]), b + 2);
    entrer.setSelectedId (processor.busEntre.load() + 2, juce::dontSendNotification);
    entrer.setTooltip (fr ("Mode Entrer : choisis un bus (une séquence) pour régler son énergie, sa densité, sa complexité et sa symétrie à lui. "
                           "Le toucher le verrouille : il ne suit plus les réglages de tout le live."));
    entrer.onChange = [this] { processor.busEntre = entrer.getSelectedId() - 2; };
    ajouter (entrer);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        auto& v = verrous[(size_t) b];
        v.setTooltip (fr ("Verrou du bus ") + juce::String (b + 1) + " (" + fr (nomsBus[b])
                      + fr (") : fermé, ce bus garde ses propres réglages et ne suit plus le live ni les drops."));
        v.setToggleState (processor.busVerrou[(size_t) b].load(), juce::dontSendNotification);
        v.onClick = [this, b] { envoyerBus (b, verrous[(size_t) b].getToggleState(), processor.busValeur[(size_t) b].load()); };
        ajouter (v);
    }
    const auto curseurBus = [&] (cosmoui::Curseur& s, juce::Colour c, int quoi, const juce::String& aide)
    {
        s.setRange (0.0, 100.0, 1.0);
        s.setDoubleClickReturnValue (true, 50.0);
        s.couleur = c;
        s.setTooltip (aide);
        s.onValueChange = [this, &s, quoi] { reglerBus (quoi, (float) s.getValue() * 0.01f); };
        ajouter (s);
    };
    curseurBus (busEnergie, colours::accent, 0, fr ("Énergie du bus choisi. Le bouger le verrouille. Double-clic : 50 %."));
    curseurBus (busDensite, couleurCible (1), 1, fr ("Densité du bus choisi. Le bouger le verrouille."));
    curseurBus (busComplexite, couleurCible (2), 2, fr ("Complexité du bus choisi. Le bouger le verrouille."));
    curseurBus (busSymetrie, couleurCible (3), 3, fr ("Symétrie du bus choisi. Le bouger le verrouille."));
    for (int i = 0; i < droz::boson::nbEffets; ++i)
    {
        auto& b = effets[(size_t) i];
        b.setButtonText ("FX" + juce::String (i + 1));
        b.setClickingTogglesState (true);
        b.setTooltip (fr ("Effet ") + juce::String (i + 1) + fr (" : un interrupteur commun, que chaque plugin qui écoute relie à ce qu'il veut "
                                                                 "(filtre, delay, glitch...). Gardé dans les scènes. TouchOSC : /cosmo/effet/")
                      + juce::String (i + 1) + ".");
        effetsA[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "effet" + juce::String (i + 1), b);
        ajouter (b);
    }

    // --- Looper : mode mapping ---
    longueurPrise.addItemList ({ "1 mes.", "2 mes.", "4 mes.", "8 mes.", "16 mes." }, 1);
    longueurPrise.setSelectedId (2, juce::dontSendNotification);
    longueurPrise.setTooltip (fr ("Longueur des prochaines prises, calée sur la grille. 2 mesures par défaut."));
    longueurPrise.onChange = [this]
    {
        static const int8_t l[] = { 1, 2, 4, 8, 16 };
        processor.envoyer ({ PluginProcessor::Ordre::longueurGeste, l[juce::jlimit (0, 4, longueurPrise.getSelectedItemIndex())] });
    };
    ajouter (longueurPrise);
    recPrise.setButtonText ("Rec");
    recPrise.setClickingTogglesState (true);
    recPrise.texteOff = recPrise.bordOff = juce::Colour (0xfff2262e);
    recPrise.fondOn = juce::Colour (0xff8a1d22);
    recPrise.bordOn = juce::Colour (0xfff2262e);
    recPrise.setToggleState (processor.recLooper.load(), juce::dontSendNotification);
    recPrise.setTooltip (fr ("Mode mapping : Rec reste allumé. Tout ce que tu touches devient une prise qui part à la prochaine mesure puis boucle : "
                             "les gestes de Cosmogony, un réglage de n'importe quel plugin Droz (geste du Drum Sequencer, filtre d'un synthé dans "
                             "Biocycles...), les notes jouées sur le canal du looper. Éteindre Rec boucle ce qui enregistre. "
                             "La main garde la priorité quand elle reprend un réglage."));
    recPrise.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::recLooper, (int8_t) (recPrise.getToggleState() ? 1 : 0) }); };
    ajouter (recPrise);
    toutEffacerB.setButtonText ("Tout effacer");
    toutEffacerB.setTooltip (fr ("Supprime toutes les prises du looper (Ctrl+Z pour revenir)."));
    toutEffacerB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::toutSupprimerPrises }); };
    ajouter (toutEffacerB);
    filtrePlugin.setTooltip (fr ("Filtre : les prises d'un seul plugin."));
    filtrePlugin.onChange = [this]
    {
        prises.filtrePlugin = filtrePlugin.getSelectedId() > 1 ? filtrePlugin.getText() : juce::String();
        prises.rafraichir();
    };
    ajouter (filtrePlugin);
    filtreType.setTooltip (fr ("Filtre : un type de réglage (Filtre, Volume, Geste, Groove, Effet, Hauteur, Drop, MIDI...)."));
    filtreType.onChange = [this]
    {
        prises.filtreType = filtreType.getSelectedId() > 1 ? filtreType.getText().fromFirstOccurrenceOf ("#", false, false) : juce::String();
        prises.rafraichir();
    };
    ajouter (filtreType);
    remplirFiltres();
    for (int c = 1; c <= 16; ++c)
        canalLooper.addItem ("MIDI ch. " + juce::String (c), c);
    canalLooper.setSelectedId (processor.canalLooper.load(), juce::dontSendNotification);
    canalLooper.setTooltip (fr ("Canal MIDI du looper : avec Rec, les notes reçues sur ce canal font une prise MIDI, rejouée sur le même canal "
                                "(elles ne commandent ni drops ni scènes)."));
    canalLooper.onChange = [this] { processor.canalLooper = juce::jlimit (1, 16, canalLooper.getSelectedId()); };
    ajouter (canalLooper);
    ajouter (prises);

    // --- Scenes ---
    galaxyBox.setTooltip (fr ("Galaxy : un thème préparé, avec ses 16 scènes, ses 8 grilles et sa tonalité. Changer de Galaxy "
                              "garde la courante et charge l'autre (la tonalité tombe à la quantification). TouchOSC : /cosmo/galaxie i."));
    galaxyBox.onChange = [this] { choixGalaxy(); };
    ajouter (galaxyBox);
    pads.setTooltip (fr ("16 scènes. Clic : rappel à la quantification (ou à l'impact pendant un drop), pour tous les plugins qui écoutent. "
                         "Case vide ou Maj+clic : garder partout (chaque plugin range son état dans la case). Notes MIDI 48 à 63."));
    pads.clic = [this] (int i, bool garder) { clicSnapshot (i, garder); };
    ajouter (pads);
    fondu.addItemList ({ "Bascule nette", "Glisse 1 mesure", "Glisse 2 mesures", "Glisse 4 mesures", "Glisse 8 mesures" }, 1);
    fondu.setSelectedId (1, juce::dontSendNotification);
    fondu.setTooltip (fr ("Comment les prochaines scènes gardées arrivent : d'un coup, ou en glissant sur quelques mesures."));
    ajouter (fondu);
    avecTonalite.setButtonText (fr ("Avec tonalité"));
    avecTonalite.setClickingTogglesState (true);
    avecTonalite.setTooltip (fr ("Les scènes gardées à partir de maintenant changent aussi la tonalité quand on les rappelle."));
    ajouter (avecTonalite);
    avecPartie.setButtonText ("Avec partie");
    avecPartie.setClickingTogglesState (true);
    avecPartie.setTooltip (fr ("Les scènes gardées à partir de maintenant changent aussi la partie (type et nom) quand on les rappelle."));
    ajouter (avecPartie);

    // --- Deroule ---
    for (int i = 0; i < 8; ++i)
        typePartie.addItem (fr (typesPartie[i]), i + 1);
    typePartie.setSelectedId (1, juce::dontSendNotification);
    typePartie.setTooltip (fr ("Le type de la prochaine partie : les générateurs s'en servent (une intro plus nue, un pont qui respire...)."));
    ajouter (typePartie);
    nomPartie.setFont (droz::ui::body (13.0f));
    nomPartie.setIndents (8, 5);
    nomPartie.setTextToShowWhenEmpty (fr ("nom de la partie"), colours::dim);
    nomPartie.setInputRestrictions (droz::boson::tailleNom - 1);
    nomPartie.setTooltip (fr ("Un nom libre (« Nuit », « retour du violon »...), gardé dans le déroulé."));
    ajouter (nomPartie);
    lancerPartie.setButtonText ("Lancer");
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
    deroule.setMultiLine (true);
    deroule.setReadOnly (true);
    deroule.setScrollbarsShown (true);
    deroule.setCaretVisible (false);
    deroule.setFont (droz::ui::body (12.0f));
    deroule.setTooltip (fr ("Le déroulé du live, comme un sommaire : parties, drops, scènes, tonalités, mesure par mesure."));
    ajouter (deroule);

    // --- Grille vivante ---
    choixGrilles.setTooltip (fr ("Les 8 grilles. Clic : elle jouera à la fin de la grille en cours (ou tout de suite si la grille en cours est vide, transport arrêté)."));
    ajouter (choixGrilles);
    pasGrille.setTooltip (fr ("La grille qui joue, une case par mesure. Un accord de 2 mesures est un seul bloc (tenu) ; rejoué à chaque mesure, il fait deux blocs. "
                              "Clic sur une case : accord, tenu, rejouer, vide, diviser la mesure en 2, 3 ou 4, insérer ou supprimer une mesure. Clic sur + : une mesure de plus. Molette : défiler."));
    ajouter (pasGrille);
    vue.setTooltip (fr ("Ce qui se joue maintenant, sur 8 mesures : accords, parties et drops (Nova), ce qui tombe, les générateurs qui écoutent, "
                        "les courbes (énergie, densité, complexité, symétrie) et les boucles du looper. Le trait orange : maintenant."));
    ajouter (vue);
    saisieB.setButtonText ("Saisie clavier");
    saisieB.setClickingTogglesState (true);
    saisieB.setToggleState (processor.saisieClavier.load(), juce::dontSendNotification);
    saisieB.setTooltip (fr ("Allumé : joue un accord (ou une seule note) sur ton clavier, au relâché il s'ajoute à la grille, en degrés. "
                            "Pendant la saisie, les notes ne commandent plus les drops ni les scènes."));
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
    effacerGrilleB.setButtonText ("Effacer");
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
    genererB.setTooltip (fr ("Le moteur de Compost (de Fx) compose une grille au style choisi, dans la gamme de Cosmogony, et la met "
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
    surprise.setTooltip (fr ("Surprise : 0 = l'enchaînement le plus attendu du style, 50 = le style tel qu'il est, 100 = tout ce que la gamme permet. Double-clic : 50."));
    ajouter (surprise);

    static const char* aides[] = {
        "Paramètres généraux, l'en-tête de la partition : tonique, gamme (les 25 de Compost), transposition, swing, humanisation, groove et styles. "
        "Style live : un style pour tous les générateurs (chacun prend le sien le plus proche) ; Style DS et Compost passent devant s'ils sont choisis. "
        "Échelles de 0 à 100, les mêmes que dans le Drum Sequencer. Les générateurs Droz qui écoutent Cosmogony les suivent. Un changement de tonalité est armé, puis tombe à la quantification. "
        "Tempo : allumé, Cosmogony mène le tempo de Bitwig (d'un coup ou en glissant), grâce au script « Droz Cosmogony » à ajouter une fois dans Bitwig.",
        "Le déroulé du live : lance une partie (type et nom), elle tombe à la quantification. Tout ce qui tombe s'écrit ici, comme un sommaire, "
        "pour rejouer une impro en morceau. Le bouton Journal en haut le montre en entier, à copier.",
        "La grille vivante : en haut la grille d'accords qui joue (en degrés, elle reste juste quand la tonalité change ; saisie au clavier, "
        "à la souris ou générée par le moteur de Compost). En dessous, tout ce qui se joue maintenant, sur 8 mesures.",
        "Scènes : une case = une scène. La garder range l'état de Cosmogony (énergie, verrous, jeu à la main, en option tonalité et partie) "
        "et demande à chaque plugin qui écoute de ranger le sien dans la même case. La rappeler fait tout basculer ensemble. 16 scènes par Galaxy.",
        "Jeu à la main, comme dans le Drum Sequencer : pad Énergie (densité → / énergie ↑) et pad Forme (complexité → / asymétrie ↑) pour "
        "tout le live. L'arc les fait monter et descendre mesure par mesure (8, 16 ou 32 mesures, origine : mesure 1 du morceau) ; le Drum "
        "Sequencer, Biocycles et Orbiter suivent ce même arc. « Fin en drop » : l'impact tombe sur le début de l'arc suivant. En bas, le drop "
        "(montée, respiration, impact Nova). Ctrl+Z annule le dernier changement fait à la main.",
        "Mode Entrer : choisis un bus pour régler sa séquence à elle ; il se verrouille et ne suit plus le live. Les cadenas montrent les bus "
        "verrouillés. Effets : 8 interrupteurs communs, gardés dans les scènes.",
        "Looper en mode mapping : allume Rec, il reste allumé. Chaque chose touchée devient une prise (une ligne) calée sur la grille, puis boucle : "
        "un geste de Cosmogony, un réglage de n'importe quel plugin Droz (le pad Forme du Drum Sequencer, un filtre d'un synthé dans Biocycles...), "
        "les notes jouées sur le canal du looper. Chaque prise a son heure, sa mesure et ses tags (plugin, type de réglage) ; filtre par plugin ou "
        "par type pour t'y retrouver. 128 prises à la fois ; quand c'est plein, la plus ancienne prise coupée laisse sa place. Plus tard : prises audio.",
        "Quantification : le moment où un ordre armé tombe. Commandes à distance : TouchOSC (port 9100, retours sur 9101), notes MIDI, à la souris.",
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
    setWantsKeyboardFocus (true);
    addMouseListener (this, true);
    startTimerHz (20);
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
    m.addSeparator();
    m.addItem (6, fr ("Bibliothèque de presets…"));
    m.addItem (7, fr ("Emporter les presets dans ce live"));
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
        else if (r == 6)
            ouvrirBibliotheque();
        else if (r == 7)
        {
            processor.enregistrerLive (erreur);
            etat = cosmo_presets::emporterLeLive();
            repaint();
        }
        if (erreur.isNotEmpty())
            etat = erreur;
        remplirGalaxies();
    });
}

void Contenu::ouvrirBibliotheque()
{
    juce::Component::SafePointer<Contenu> moi (this);
    bibliotheque.ouvrir (*this, cosmo_presets::client (processor, [moi] (const juce::String& m) {
                             if (moi == nullptr)
                                 return;
                             moi->etat = m;
                             moi->repaint();
                         }),
                         1, droz::biblio::sc::harmonie);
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

void Contenu::reglerBus (int quoi, float valeur)
{
    const int b = processor.busEntre.load();
    if (b < 0 || b >= droz::boson::nbBus)
        return;
    valeur = juce::jlimit (0.0f, 1.0f, valeur);
    switch (quoi)
    {
        case 1: processor.densiteBus[(size_t) b] = valeur; break;
        case 2: processor.complexiteBus[(size_t) b] = valeur; break;
        case 3: processor.symetrieBus[(size_t) b] = valeur; break;
        default: break;
    }
    // toucher un reglage du bus le verrouille (son energie garde sa valeur, ou prend la nouvelle)
    envoyerBus (b, true, quoi == 0 ? valeur : processor.busValeur[(size_t) b].load());
}

void Contenu::timerCallback()
{
    if (processor.versionGalaxies.load() != versionGalaxiesVue)
        remplirGalaxies();
    {
        // Boson vu par l'interface : qui ecoute (presences) et les evenements pour la grille vivante
        const auto ms = (uint64_t) juce::Time::getMillisecondCounter();
        droz::boson::Evenement e;
        for (int k = 0; k < 512 && bosonUI.recevoir (curseurBoson, e); ++k)
        {
            presences.noter (e, ms);
            vue.noterEvenement (e);
        }
        const int n = presences.nettoyer (ms);
        juce::StringArray noms;
        for (const auto& x : presences.liste)
            if (x.vuMs != 0)
                noms.addIfNotAlreadyThere (fr (droz::boson::nomSource (x.source)));
        texteEcoutent = noms.joinIntoString (", ");
        vue.ecoutent = noms;
        ecoutentB.setButtonText (fr ("Qui écoute · ") + juce::String (n));
        const bool mene = processor.actif.load() && processor.meneur.load();
        voyant.setRelie (mene, mene ? (n > 0 ? fr ("écoutent : ") + texteEcoutent : fr ("personne n'écoute encore")) : juce::String());
    }
    vue.noterCourbes (processor.positionVue.load(), processor.energieEntendue.load(), processor.densiteEntendue.load(),
                      processor.complexiteEntendue.load(), processor.symetrieEntendue.load());

    // Mode Entrer : les curseurs du bus choisi montrent ses valeurs (ou celles du live s'il les suit)
    {
        const int b = processor.busEntre.load();
        const bool unBus = b >= 0 && b < droz::boson::nbBus;
        for (auto* s : { &busEnergie, &busDensite, &busComplexite, &busSymetrie })
            s->setEnabled (unBus);
        for (int k = 0; k < droz::boson::nbBus; ++k)
            verrous[(size_t) k].setToggleState (processor.busVerrou[(size_t) k].load(), juce::dontSendNotification);
        const bool v = unBus && processor.busVerrou[(size_t) b].load();
        const auto montrer = [] (cosmoui::Curseur& s, float x) { if (! s.isMouseButtonDown()) s.setValue (x * 100.0, juce::dontSendNotification); };
        montrer (busEnergie, v ? processor.busValeur[(size_t) b].load() : processor.energieEntendue.load());
        montrer (busDensite, v ? processor.densiteBus[(size_t) b].load() : processor.densiteEntendue.load());
        montrer (busComplexite, v ? processor.complexiteBus[(size_t) b].load() : processor.complexiteEntendue.load());
        montrer (busSymetrie, v ? processor.symetrieBus[(size_t) b].load() : processor.symetrieEntendue.load());
        if (entrer.getSelectedId() != b + 2)
            entrer.setSelectedId (b + 2, juce::dontSendNotification);
    }

    const int phase = processor.phaseDrop.load();
    dropB.setToggleState (phase != 0, juce::dontSendNotification);
    dropB.fondOn = phase == 3 ? colours::accent : pal::boutonOn;
    pads.repaint();
    {
        const auto g = processor.grilles();
        choixGrilles.grilles = g;
        pasGrille.grilles = g;
        vue.grilles = g;
        pasGrille.grille = juce::jlimit (0, cosmo::nbGrilles - 1, processor.grilleVue.load());
        choixGrilles.repaint();
        pasGrille.repaint();
    }
    vue.repaint();
    // Looper : la liste se refait a chaque nouvelle version, et chaque seconde (noms des plugins qui arrivent)
    ++tiquesHistorique;
    if (const auto v = processor.versionLooperVue.load(); v != versionLooperVue || tiquesHistorique % 20 == 0)
    {
        versionLooperVue = v;
        prises.rafraichir();
        remplirFiltres();
    }
    prises.repaint();
    if (recPrise.getToggleState() != processor.recLooper.load())
        recPrise.setToggleState (processor.recLooper.load(), juce::dontSendNotification);
    // pads : ce qui part vraiment (main + arc + looper)
    padEnergie.entenduX = processor.densiteEntendue.load();
    padEnergie.entenduY = processor.energieEntendue.load();
    padForme.entenduX = processor.complexiteEntendue.load();
    padForme.entenduY = processor.symetrieEntendue.load();
    padEnergie.repaint();
    padForme.repaint();
    // Ctrl+Z : l'historique suit l'etat toutes les 0.3 s
    if (tiquesHistorique % 6 == 0)
        processor.suivreHistorique();
    annulerToutB.setEnabled (processor.peutAnnuler());
    refaireB.setEnabled (processor.peutRefaire());
    if (const auto v = processor.versionJournalVue.load(); v != versionJournalVue)
    {
        versionJournalVue = v;
        juce::StringArray lignes;
        for (const auto& e : processor.journal())
            lignes.add (PluginProcessor::texteEntree (e));
        deroule.setText (lignes.isEmpty() ? fr ("Le déroulé s'écrit ici : parties, drops, scènes, tonalités, quand ils tombent.")
                                          : lignes.joinIntoString ("\n"), false);
        deroule.moveCaretToEnd();
        if (panneauJournal.isVisible())
            panneauJournal.rafraichir();
    }

    static const char* notes[] = { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" };
    juce::String s = fr (notes[juce::jlimit (0, 11, processor.toniqueEntendue.load())]) + " "
                     + fr (droz::boson::gamme (processor.modeEntendu.load()).nom).toLowerCase();
    if (const int t = processor.transpoEntendue.load(); t != 0)
        s << (t > 0 ? " +" : " ") << t;
    s << "  ·  Boson : " << (! processor.actif.load() ? fr ("attend que l'hôte lance l'audio")
                             : processor.meneur.load() ? fr ("publie") : fr ("un autre Cosmogony mène"))
      << (processor.bosonPartage() ? "" : fr (" (local)"));
    if (texteEcoutent.isNotEmpty())
        s << fr ("  ·  écoutent : ") << texteEcoutent;
    if (const int port = processor.portOsc(); port > 0)
        s << "  ·  OSC " << port << " (" << (int) processor.messagesOsc() << ")";
    if (messageCompost.isNotEmpty())
        s << "  ·  " << messageCompost;
    etat = s;
    repaint (zoneEntete);
    repaint (zoneJeu);
    repaint (zoneEntrer);
    repaint (0, H - metrics::footer, W, metrics::footer);
}

void Contenu::remplirFiltres()
{
    const auto remplir = [] (juce::ComboBox& b, const juce::String& tous, const juce::StringArray& items, const juce::String& prefixe,
                             const juce::String& choisi)
    {
        juce::StringArray voulu;
        voulu.add (tous);
        for (const auto& x : items)
            voulu.add (prefixe + x);
        juce::StringArray present;
        for (int k = 0; k < b.getNumItems(); ++k)
            present.add (b.getItemText (k));
        if (present == voulu)
            return;
        b.clear (juce::dontSendNotification);
        for (int k = 0; k < voulu.size(); ++k)
            b.addItem (voulu[k], k + 1);
        const int i = choisi.isEmpty() ? 0 : voulu.indexOf (prefixe + choisi);
        b.setSelectedItemIndex (juce::jmax (0, i), juce::dontSendNotification);
    };
    remplir (filtrePlugin, fr ("Tous les plugins"), prises.plugins, {}, prises.filtrePlugin);
    remplir (filtreType, fr ("Tous les types"), prises.types, "#", prises.filtreType);
}

bool Contenu::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    if (! m.isCommandDown())
        return false;
    const int code = k.getKeyCode();
    const bool z = code == 'z' || code == 'Z', y = code == 'y' || code == 'Y';
    if (z && ! m.isShiftDown())
        processor.annuler();
    else if ((z && m.isShiftDown()) || y)
        processor.refaire();
    else
        return false;
    repaint();
    return true;
}

void Contenu::mouseDown (const juce::MouseEvent& e)
{
    // pour que Ctrl+Z arrive ici (sans voler le clavier a une zone de texte)
    if (e.originalComponent != nullptr && ! e.originalComponent->getWantsKeyboardFocus())
        grabKeyboardFocus();
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Cosmogony", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, etat);
    legende (g, "Quantification", 16, 56, 120);

    // En-tete : parametres generaux
    const auto ze = zoneEntete;
    cadre (g, ze, fr ("Paramètres généraux"));
    legende (g, "Gamme", ze.getX() + 384, ze.getY() + 30, 56);
    legende (g, "Transpo.", ze.getX() + 672, ze.getY() + 30, 66);
    if (processor.tonaliteEnAttente.load())
    {
        g.setColour (colours::accent);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("changement armé"), ze.getX() + 200, ze.getY() + 6, 130, 20, juce::Justification::centredLeft);
    }
    g.setColour (colours::text);
    g.setFont (droz::ui::caps (10.0f));
    g.drawText (juce::String (tempoS.getValue(), 1), ze.getX() + 1070, ze.getY() + 30, 48, metrics::row, juce::Justification::centredLeft);
    legende (g, "Swing", ze.getX() + 12, ze.getY() + 60, 50);
    legende (g, "Humain", ze.getX() + 194, ze.getY() + 60, 56);
    legende (g, "Groove", ze.getX() + 384, ze.getY() + 60, 54);
    legende (g, "Style live", ze.getX() + 560, ze.getY() + 60, 74);
    legende (g, "DS", ze.getX() + 806, ze.getY() + 60, 30);
    legende (g, "Compost", ze.getX() + 996, ze.getY() + 60, 66);

    cadre (g, zoneDeroule, fr ("Déroulé"));
    cadre (g, zoneGrille, "Grille vivante");
    legende (g, "Surprise", zoneGrille.getX() + 474, zoneGrille.getY() + 58, 60);
    cadre (g, zoneScenes, fr ("Scènes"));

    // Jeu a la main
    const auto zj = zoneJeu;
    cadre (g, zj, fr ("Jeu à la main"));
    {
        const int arcL = processor.arcMesuresVue.load();
        g.setColour (arcL > 1 ? colours::accent : colours::dim);
        g.setFont (droz::ui::caps (10.0f));
        juce::String t = fr ("arc off");
        if (arcL > 1)
        {
            const int q = juce::roundToInt (processor.arcValeurVue.load() * 100.0f);
            t = fr ("arc · mes. ") + juce::String (juce::roundToInt (processor.arcPhaseVue.load() * (float) arcL) + 1) + " / " + juce::String (arcL)
                + fr (" · ") + (q > 0 ? "+" : "") + juce::String (q) + " %";
        }
        g.drawText (droz::ui::upper (t), zj.getX() + 388, zj.getY() + 84, 120, metrics::row, juce::Justification::centredLeft);
        g.setColour (colours::text);
        g.drawText (droz::ui::upper (fr ("entendu : énergie ") + juce::String (juce::roundToInt (processor.energieEntendue.load() * 100.0f))
                                     + fr (" · densité ") + juce::String (juce::roundToInt (processor.densiteEntendue.load() * 100.0f))),
                    zj.getX() + 272, zj.getY() + 114, 236, metrics::row, juce::Justification::centredLeft);
        legende (g, fr ("Intensité"), zj.getX() + 12, zj.getY() + 180, 80);
        static const char* phases[] = { "", "Montée…", "Respiration…", "Nova : impact" };
        const int phase = processor.phaseDrop.load();
        g.setColour (phase == 3 ? colours::accent : colours::text);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (phase > 0 && phase < 4 ? droz::ui::upper (fr (phases[phase])) : juce::String(),
                    zj.getX() + 260, zj.getY() + 180, 240, metrics::row, juce::Justification::centredLeft);
    }

    // Mode Entrer
    const auto zn = zoneEntrer;
    cadre (g, zn, fr ("Entrer · effets"));
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const int x = zn.getX() + 12 + b * 35;
        g.setColour (pal::bus[b]);
        g.fillRoundedRectangle ((float) x, (float) zn.getY() + 80.0f, 22.0f, 3.0f, 1.5f);
    }
    {
        static const char* noms[] = { "Énergie", "Densité", "Complexité", "Symétrie" };
        for (int i = 0; i < 4; ++i)
            legende (g, fr (noms[i]), zn.getX() + 12, zn.getY() + 88 + i * 22, 76);
    }

    cadre (g, zoneLooper, "Looper");
}

void Contenu::resized()
{
    const int r = metrics::row;
    quantif.setBounds (130, 54, 440, 28);
    liveB.setBounds (636, 56, 140, r);
    ecoutentB.setBounds (784, 56, 120, r);
    journalB.setBounds (912, 56, 90, r);
    annulerToutB.setBounds (1008, 56, 66, r);
    refaireB.setBounds (1078, 56, 66, r);
    voyant.setBounds (W - 16 - 60 - 52, 8, 48, 28);
    infos[7].setBounds (578, 58, 20, 20);

    const auto ze = zoneEntete;
    tonique.setBounds (ze.getX() + 12, ze.getY() + 28, 360, 28);
    mode.setBounds (ze.getX() + 440, ze.getY() + 30, 220, r);
    transposition.setBounds (ze.getX() + 740, ze.getY() + 30, 100, r);
    tempoB.setBounds (ze.getX() + 852, ze.getY() + 30, 70, r);
    tempoS.setBounds (ze.getX() + 928, ze.getY() + 30, 138, r);
    tempoRampe.setBounds (ze.getX() + 1120, ze.getY() + 30, 116, r);
    swing.setBounds (ze.getX() + 62, ze.getY() + 60, 120, r);
    humain.setBounds (ze.getX() + 252, ze.getY() + 60, 120, r);
    groove.setBounds (ze.getX() + 440, ze.getY() + 60, 110, r);
    styleGeneral.setBounds (ze.getX() + 636, ze.getY() + 60, 160, r);
    styleDS.setBounds (ze.getX() + 838, ze.getY() + 60, 150, r);
    styleCompostLive.setBounds (ze.getX() + 1066, ze.getY() + 60, 170, r);

    const auto zd = zoneDeroule;
    typePartie.setBounds (zd.getX() + 12, zd.getY() + 28, 100, r);
    nomPartie.setBounds (zd.getX() + 120, zd.getY() + 28, zd.getWidth() - 132, r);
    lancerPartie.setBounds (zd.getX() + 12, zd.getY() + 58, 104, r);
    renommerB.setBounds (zd.getX() + 124, zd.getY() + 58, zd.getWidth() - 136, r);
    deroule.setBounds (zd.getX() + 12, zd.getY() + 90, zd.getWidth() - 24, zd.getHeight() - 102);

    const auto zg = zoneGrille;
    choixGrilles.setBounds (zg.getX() + 12, zg.getY() + 28, 200, r);
    saisieB.setBounds (zg.getX() + 220, zg.getY() + 28, 110, r);
    dureeSaisie.setBounds (zg.getX() + 338, zg.getY() + 28, 130, r);
    sortieB.setBounds (zg.getX() + 476, zg.getY() + 28, 100, r);
    effacerGrilleB.setBounds (zg.getX() + 584, zg.getY() + 28, zg.getWidth() - 596, r);
    genererB.setBounds (zg.getX() + 12, zg.getY() + 58, 96, r);
    styleCompost.setBounds (zg.getX() + 116, zg.getY() + 58, 130, r);
    nbAccords.setBounds (zg.getX() + 254, zg.getY() + 58, 104, r);
    quatreSonsB.setBounds (zg.getX() + 366, zg.getY() + 58, 100, r);
    surprise.setBounds (zg.getX() + 534, zg.getY() + 58, zg.getWidth() - 546, r);
    pasGrille.setBounds (zg.getX() + 12, zg.getY() + 88, zg.getWidth() - 24, 104);
    vue.setBounds (zg.getX() + 12, zg.getY() + 200, zg.getWidth() - 24, zg.getHeight() - 208);

    const auto zs = zoneScenes;
    galaxyBox.setBounds (zs.getX() + 12, zs.getY() + 28, zs.getWidth() - 24, r);
    pads.setBounds (zs.getX() + 12, zs.getY() + 60, zs.getWidth() - 24, 236);
    fondu.setBounds (zs.getX() + 12, zs.getY() + 304, zs.getWidth() - 24, r);
    avecTonalite.setBounds (zs.getX() + 12, zs.getY() + 336, (zs.getWidth() - 32) / 2, r);
    avecPartie.setBounds (zs.getX() + 20 + (zs.getWidth() - 32) / 2, zs.getY() + 336, (zs.getWidth() - 32) / 2, r);

    const auto zj = zoneJeu;
    padEnergie.setBounds (zj.getX() + 12, zj.getY() + 28, 120, 112);
    padForme.setBounds (zj.getX() + 140, zj.getY() + 28, 120, 112);
    arcBox.setBounds (zj.getX() + 272, zj.getY() + 28, 110, r);
    arcFormeBox.setBounds (zj.getX() + 388, zj.getY() + 28, 120, r);
    arcProfondeurBox.setBounds (zj.getX() + 272, zj.getY() + 56, 110, r);
    arcCibleBox.setBounds (zj.getX() + 388, zj.getY() + 56, 120, r);
    arcDropB.setBounds (zj.getX() + 272, zj.getY() + 84, 110, r);
    dropB.setBounds (zj.getX() + 12, zj.getY() + 146, 90, r);
    annulerB.setBounds (zj.getX() + 110, zj.getY() + 146, 80, r);
    montee.setBounds (zj.getX() + 198, zj.getY() + 146, 130, r);
    respiration.setBounds (zj.getX() + 336, zj.getY() + 146, 130, r);
    intensite.setBounds (zj.getX() + 92, zj.getY() + 178, 150, 28);

    const auto zn = zoneEntrer;
    entrer.setBounds (zn.getX() + 12, zn.getY() + 26, zn.getWidth() - 24, r);
    for (int b = 0; b < droz::boson::nbBus; ++b)
        verrous[(size_t) b].setBounds (zn.getX() + 12 + b * 35, zn.getY() + 56, 22, 22);
    cosmoui::Curseur* bus[] = { &busEnergie, &busDensite, &busComplexite, &busSymetrie };
    for (int i = 0; i < 4; ++i)
        bus[i]->setBounds (zn.getX() + 88, zn.getY() + 88 + i * 22, zn.getWidth() - 100, 22);
    for (int i = 0; i < droz::boson::nbEffets; ++i)
        effets[(size_t) i].setBounds (zn.getX() + 12 + i * 35, zn.getY() + 182, 31, r);
    const auto zl = zoneLooper;
    canalLooper.setBounds (zl.getRight() - 12 - 110, zl.getY() + 6, 110, 20);
    toutEffacerB.setBounds (zl.getX() + 76, zl.getY() + 6, 90, 20);
    recPrise.setBounds (zl.getX() + 12, zl.getY() + 28, 60, r);
    longueurPrise.setBounds (zl.getX() + 78, zl.getY() + 28, 80, r);
    filtrePlugin.setBounds (zl.getX() + 164, zl.getY() + 28, 112, r);
    filtreType.setBounds (zl.getX() + 282, zl.getY() + 28, zl.getWidth() - 294, r);
    prises.setBounds (zl.getX() + 12, zl.getY() + 58, zl.getWidth() - 24, zl.getHeight() - 64);

    const juce::Rectangle<int> zones[] = { zoneEntete, zoneDeroule, zoneGrille, zoneScenes, zoneJeu, zoneEntrer, zoneLooper };
    for (size_t i = 0; i < 7; ++i)
        infos[i].setBounds (zones[i].getRight() - 30, zones[i].getY() + 6, 20, 20);
    infos[6].setBounds (zoneLooper.getRight() - 12 - 110 - 28, zoneLooper.getY() + 6, 20, 20);

    panneauJournal.setBounds (340, 140, 600, 560);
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
