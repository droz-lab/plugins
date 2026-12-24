#include "PluginEditor.h"
#include <droz/icones.h>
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
// En-tete, grille vivante et scenes : leur place depend de l'en-tete replie ou non (Contenu::zoneEntete...).
constexpr int basMilieu = 600;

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
    const auto col = ! actif ? colours::line : (on ? texteOn : (over ? colours::text : texteOff));
    g.setColour (col);
    if (icone == Icone::de || icone == Icone::bibliotheque || icone == Icone::flocon || icone == Icone::aide
        || icone == Icone::journal || icone == Icone::live || icone == Icone::pistes)
    {
        // icone commune devant le texte, en orange au survol pour ce qui tire au hasard ou ouvre la bibliotheque
        const auto texte = droz::ui::upper (getButtonText());
        const auto police = droz::ui::caps (9.5f);
        const float t = juce::jmin (r.getHeight() - 6.0f, 14.0f);
        const float lt = texte.isEmpty() ? 0.0f : (float) juce::GlyphArrangement::getStringWidthInt (police, texte);
        const float x0 = juce::jmax (r.getX() + 4.0f, r.getCentreX() - (t + (texte.isEmpty() ? 0.0f : 5.0f + lt)) * 0.5f);
        const juce::Rectangle<float> place (x0, r.getCentreY() - t * 0.5f, t, t);
        const auto couleurIcone = (over && actif && (icone == Icone::de || icone == Icone::bibliotheque)) ? colours::accent
                                : (icone == Icone::flocon && on ? colours::accent : col);
        switch (icone)
        {
            case Icone::de: droz::ui::dessinerDe (g, place, couleurIcone); break;
            case Icone::bibliotheque: droz::ui::dessinerBibliotheque (g, place, couleurIcone); break;
            case Icone::flocon: droz::ui::dessinerFlocon (g, place, couleurIcone); break;
            case Icone::aide: droz::ui::dessinerAide (g, place, couleurIcone); break;
            case Icone::journal: droz::ui::dessinerJournal (g, place, couleurIcone); break;
            case Icone::live: droz::ui::dessinerLive (g, place, couleurIcone); break;
            case Icone::pistes: droz::ui::dessinerPistes (g, place, couleurIcone); break;
            default: break;
        }
        if (texte.isNotEmpty())
        {
            g.setColour (col);
            g.setFont (police);
            g.drawText (texte, juce::Rectangle<float> (place.getRight() + 5.0f, r.getY(), r.getRight() - place.getRight() - 5.0f, r.getHeight()),
                        juce::Justification::centredLeft, false);
        }
        return;
    }
    if (icone == Icone::aucune)
    {
        g.setFont (droz::ui::caps (9.5f));
        g.drawText (droz::ui::upper (getButtonText()), getLocalBounds(), juce::Justification::centred, false);
        return;
    }
    const auto c = r.withSizeKeepingCentre (14.0f, 14.0f);
    const auto ctr = c.getCentre();
    switch (icone)
    {
        case Icone::defaire:
        case Icone::refaire:
        {
            // fleche courbe : un arc puis une pointe (vers la gauche pour Defaire)
            const float sens = icone == Icone::defaire ? 1.0f : -1.0f;
            juce::Path arc;
            arc.addCentredArc (ctr.x, ctr.y + 2.0f, 5.5f, 4.5f, 0.0f, -sens * juce::MathConstants<float>::halfPi, sens * juce::MathConstants<float>::halfPi * 0.9f, true);
            g.strokePath (arc, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const juce::Point<float> q (ctr.x - sens * 5.5f, ctr.y + 2.0f);
            juce::Path pointe;
            pointe.addTriangle (q.x - sens * 3.5f, q.y, q.x + sens * 1.5f, q.y - 3.5f, q.x + sens * 1.5f, q.y + 3.5f);
            g.fillPath (pointe);
            break;
        }
        case Icone::engrenage:
            droz::ui::dessinerEngrenage (g, c, col, on ? fondOn : colours::panel.darker (0.25f)); // icone commune (droz/icones.h)
            break;
        case Icone::agrandir:
        case Icone::reduire:
        {
            // quatre coins : vers l'exterieur (agrandir) ou vers l'interieur (reduire)
            const float a = 6.0f, b = 3.0f;
            for (int k = 0; k < 4; ++k)
            {
                const float sx = (k & 1) ? 1.0f : -1.0f, sy = (k & 2) ? 1.0f : -1.0f;
                const float coin = icone == Icone::agrandir ? a : a - b;
                const float bout = icone == Icone::agrandir ? a - b : a;
                juce::Path l;
                l.startNewSubPath (ctr.x + sx * coin, ctr.y + sy * bout);
                l.lineTo (ctr.x + sx * coin, ctr.y + sy * coin);
                l.lineTo (ctr.x + sx * bout, ctr.y + sy * coin);
                if (icone == Icone::reduire)
                {
                    l.clear();
                    l.startNewSubPath (ctr.x + sx * bout, ctr.y + sy * (a - b));
                    l.lineTo (ctr.x + sx * (a - b), ctr.y + sy * (a - b));
                    l.lineTo (ctr.x + sx * (a - b), ctr.y + sy * bout);
                }
                g.strokePath (l, juce::PathStrokeType (1.5f));
            }
            break;
        }
        case Icone::clavier:
        {
            const auto k = r.withSizeKeepingCentre (18.0f, 12.0f);
            g.drawRoundedRectangle (k, 1.5f, 1.2f);
            for (int i = 1; i < 4; ++i)
                g.drawVerticalLine ((int) (k.getX() + k.getWidth() * (float) i / 4.0f), k.getY() + 1.0f, k.getBottom() - 1.0f);
            for (int i : { 0, 1, 2 })
            {
                const float x = k.getX() + k.getWidth() * ((float) i + 0.75f) / 4.0f;
                g.fillRect (x - 1.5f, k.getY() + 1.0f, 3.0f, k.getHeight() * 0.55f);
            }
            break;
        }
        case Icone::aucune: case Icone::de: case Icone::bibliotheque: case Icone::flocon:
        case Icone::aide: case Icone::journal: case Icone::live: case Icone::pistes: break;
    }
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
    const int col = juce::jlimit (1, 16, colonnes), rangs = (cosmo::nbSnapshots + col - 1) / col;
    const float l = ((float) getWidth() - (float) (col - 1) * 6.0f) / (float) col;
    const float h = ((float) getHeight() - (float) (rangs - 1) * 6.0f) / (float) rangs;
    return { (float) (i % col) * (l + 6.0f), (float) (i / col) * (h + 6.0f), l, h };
}

void PadsSnapshots::paint (juce::Graphics& g)
{
    // 0.8 : une carte par Idee : numero et nom, degres de sa grille, petite barre d'energie, couleur du lead
    const auto snaps = processor.snapshots();
    const auto grilles = processor.grilles();
    const int courant = processor.snapshotCourant.load(), arme = processor.snapshotArme.load();
    const int preparee = processor.preparation().ideePreparee.load();
    const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        const auto c = pad (i);
        const auto& s = snaps[(size_t) i];
        if (s.plein)
        {
            g.setColour (pal::padPlein);
            g.fillRoundedRectangle (c, 3.0f);
        }
        else
        {
            g.setColour (colours::line);
            const float dash[] = { 3.0f, 3.0f };
            juce::Path p;
            p.addRoundedRectangle (c.reduced (0.5f), 3.0f);
            juce::Path pointille;
            juce::PathStrokeType (1.0f).createDashedStroke (pointille, p, dash, 2);
            g.fillPath (pointille);
        }
        if (i == courant)
        {
            g.setColour (colours::accent);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        else if (i == arme || i == preparee)
        {
            g.setColour (clignote ? colours::accent : colours::dim);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 1.5f);
        }
        auto txt = c.reduced (7.0f, 5.0f);
        g.setColour (colours::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (juce::String (i + 1), txt.removeFromTop (12.0f), juce::Justification::centredLeft);
        if (! s.plein)
            continue;
        const auto nom = juce::String::fromUTF8 (s.partie.nom, (int) strnlen (s.partie.nom, sizeof (s.partie.nom)));
        g.setColour (colours::text);
        g.setFont (droz::ui::body (11.5f));
        g.drawText (nom.isNotEmpty() ? nom : fr ("Idée ") + juce::String (i + 1), txt.removeFromTop (15.0f), juce::Justification::centredLeft, true);
        // degres de la grille de l'idee
        juce::String degres;
        if (s.grille >= 0)
        {
            const auto& gr = grilles[(size_t) s.grille];
            for (int k = 0, n = 0; k < gr.nb && n < 5; ++k)
                if (gr.pas[(size_t) k].degre != 0 && ! gr.pas[(size_t) k].tenu)
                {
                    char nm[16] {};
                    cosmo::harmonie::nom (gr.pas[(size_t) k], processor.modeEntendu.load(), nm, (int) sizeof (nm));
                    degres << juce::String::fromUTF8 (nm) << " ";
                    ++n;
                }
        }
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.0f));
        g.drawText (degres.trim(), txt.removeFromBottom (13.0f).withTrimmedRight (12.0f), juce::Justification::centredLeft, true);
        // energie (barre) et couleur du lead
        const auto barre = juce::Rectangle<float> (c.getRight() - 40.0f, c.getY() + 7.0f, 32.0f, 3.0f);
        g.setColour (colours::line);
        g.fillRect (barre);
        g.setColour (i == courant ? colours::accent : colours::text.withAlpha (0.7f));
        g.fillRect (barre.withWidth (barre.getWidth() * s.energie));
        int lead = 0;
        for (int k = 0; k < juce::jmin ((int) s.nbRangs, cosmo::maxRangsIdee); ++k)
            if (s.rangs[(size_t) k].rang == 1)
                lead = 1;
        if (lead > 0)
        {
            g.setColour (ListeRangs::couleurRang (1));
            g.fillEllipse (c.getRight() - 12.0f, c.getBottom() - 12.0f, 6.0f, 6.0f);
        }
    }
}

void PadsSnapshots::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
        if (pad (i).contains (e.position))
        {
            if (e.mods.isPopupMenu() && menu)
                menu (i);
            else if (clic)
                clic (i, e.mods.isShiftDown());
        }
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
        {
            if (e.mods.isPopupMenu() && menuGrille)
                menuGrille (i);
            else if (processor.preparation().etat() == cosmo::prepa::Etat::capture)
                processor.preparation().grillePreparee = i; // 0.8 : on prepare : la grille tombera avec la suite
            else
                processor.envoyer ({ PluginProcessor::Ordre::armerGrille, (int8_t) i });
        }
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
    vueDeroule.setButtonText (fr ("Déroulé"));
    vueDeroule.setClickingTogglesState (true);
    vueDeroule.setRadioGroupId (41);
    vueDeroule.setToggleState (true, juce::dontSendNotification);
    vueDeroule.setTooltip (fr ("Le déroulé : le live comme un sommaire, partie par partie (sa mesure, sa durée), avec ce qui y est tombé."));
    vueDeroule.onClick = [this] { toutVoir = false; actionsVoir = false; rafraichir(); };
    vueTout.setButtonText ("Tout");
    vueTout.setClickingTogglesState (true);
    vueTout.setRadioGroupId (41);
    vueTout.setTooltip (fr ("Le journal brut : une ligne par événement, dans l'ordre."));
    vueTout.onClick = [this] { toutVoir = true; actionsVoir = false; rafraichir(); };
    vueActions.setButtonText ("Actions");
    vueActions.setClickingTogglesState (true);
    vueActions.setRadioGroupId (41);
    vueActions.setTooltip (fr ("Ce que Cosmogony a fait à chaque geste : Varier, Développer, Contraster, Dépouiller, Générer, Choisir, "
                               "Régénérer une piste, un raccourci, un style changé dans un générateur… avec la mesure où c'est arrivé."));
    vueActions.onClick = [this] { actionsVoir = true; rafraichir(); };
    copier.setButtonText ("Copier");
    copier.setTooltip (fr ("Copie ce qui est affiché (déroulé ou journal), pour le coller dans tes notes ou refaire le morceau."));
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
    for (auto* c : { (juce::Component*) &vueDeroule, (juce::Component*) &vueTout, (juce::Component*) &vueActions, (juce::Component*) &copier, (juce::Component*) &vider,
                     (juce::Component*) &fermerB, (juce::Component*) &liste })
        addAndMakeVisible (c);
}

void PanneauJournal::rafraichir()
{
    const auto j = processor.journal();
    juce::StringArray lignes;
    if (actionsVoir)
    {
        for (const auto& a : processor.actions())
            lignes.add (fr ("mes. ") + juce::String (a.mesure) + "  " + a.texte);
        liste.setText (lignes.isEmpty() ? fr ("Rien encore : chaque geste (Varier, Développer, Générer, Régénérer…) écrit ici ce qu'il a changé.")
                                        : lignes.joinIntoString ("\n"), false);
        liste.moveCaretToEnd();
        return;
    }
    if (toutVoir)
    {
        for (const auto& e : j)
            lignes.add (PluginProcessor::texteEntree (e));
    }
    else
    {
        // Deroule : une partie = un titre (sa mesure, sa duree jusqu'a la suivante), puis ce qui y est tombe
        using Q = cosmo::Entree::Quoi;
        for (size_t i = 0; i < j.size(); ++i)
        {
            const auto& e = j[i];
            if (e.quoi == Q::partie)
            {
                int fin = -1;
                for (size_t k = i + 1; k < j.size() && fin < 0; ++k)
                    if (j[k].quoi == Q::partie)
                        fin = (int) j[k].mesure;
                juce::String t = PluginProcessor::texteEntree (e).fromFirstOccurrenceOf ("Partie : ", false, false);
                juce::String l = fr ("▸ mes. ") + juce::String ((int) e.mesure) + "  " + t;
                if (fin > (int) e.mesure)
                    l << fr ("  (") << (fin - (int) e.mesure) << " mes.)";
                else
                    l << fr ("  (en cours)");
                if (! lignes.isEmpty())
                    lignes.add ({});
                lignes.add (l);
            }
            else
            {
                lignes.add ("      " + PluginProcessor::texteEntree (e));
            }
        }
    }
    liste.setText (lignes.isEmpty() ? fr ("Rien encore : les parties, drops, scènes et changements de tonalité s'écrivent ici quand ils tombent. "
                                          "Lance une partie (sous les scènes) pour commencer le déroulé.")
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
    g.drawText ("JOURNAL DU LIVE", 14, 10, 160, 20, juce::Justification::centredLeft);
}

void PanneauJournal::resized()
{
    vueDeroule.setBounds (170, 8, 90, metrics::row);
    vueTout.setBounds (264, 8, 70, metrics::row);
    vueActions.setBounds (338, 8, 90, metrics::row);
    fermerB.setBounds (getWidth() - 14 - 80, 8, 80, metrics::row);
    vider.setBounds (fermerB.getX() - 8 - 80, 8, 80, metrics::row);
    copier.setBounds (vider.getX() - 8 - 80, 8, 80, metrics::row);
    liste.setBounds (getLocalBounds().reduced (14).withTrimmedTop (30));
}

//==== Pistes du live (Boson v2) ==================================================================================
float& PanneauPistes::valeur (droz::boson::v2::Pilotage& p, int c) noexcept
{
    switch (c)
    {
        case 1: return p.densite;
        case 2: return p.complexite;
        case 3: return p.symetrie;
        default: return p.energie;
    }
}

void PanneauPistes::ecrire (int ligne)
{
    if (ligne >= 0 && ligne < nb)
        live.piloter (vues[(size_t) ligne].instance, vues[(size_t) ligne].pilote);
    repaint();
}

void PanneauPistes::toucher (int ligne, int colonne, float v)
{
    if (ligne < 0 || ligne >= nb || colonne < 0 || colonne > 3)
        return;
    auto& p = vues[(size_t) ligne].pilote;
    valeur (p, colonne) = juce::jlimit (0.0f, 1.0f, v);
    p.verrou = 1; // toucher verrouille la piste (comme un bus dans Entrer)
    ecrire (ligne);
}

void PanneauPistes::basculer (int ligne, int bouton)
{
    if (ligne < 0 || ligne >= nb)
        return;
    auto& p = vues[(size_t) ligne].pilote;
    switch (bouton)
    {
        case 0: p.verrou = p.verrou ? 0 : 1; break;
        case 1: p.coupee = p.coupee ? 0 : 1; break;
        case 2: p.solo = p.solo ? 0 : 1; break;
        case 3: p.figee = p.figee ? 0 : 1; break;
        case 4:
            live.ordonner (vues[(size_t) ligne].instance, droz::boson::v2::Ordre::regenerer);
            if (action)
                action (fr ("Régénérer · ") + juce::String::fromUTF8 (vues[(size_t) ligne].id.nom) + fr (" refait sa phrase"));
            repaint();
            return;
        default: return;
    }
    ecrire (ligne);
}

int PanneauPistes::rafraichir (uint64_t maintenantMs)
{
    if (glisse >= 0)
        return nb; // pas de saut sous la souris
    nb = live.lister (vues, maintenantMs);
    repaint();
    return nb;
}

void PanneauPistes::paint (juce::Graphics& g)
{
    namespace v2 = droz::boson::v2;
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (pal::boutonOnLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::text);
    g.drawText (droz::ui::upper (fr ("Pistes du live · ") + juce::String (nb) + " / " + juce::String (v2::maxPistes)), 14, 10, getWidth() - 120, 20,
                juce::Justification::centredLeft);
    const auto fz = zoneFermer();
    g.setColour (fz.contains (getMouseXYRelative()) ? colours::text : colours::dim);
    g.drawRoundedRectangle (fz.toFloat().reduced (0.5f), 3.0f, 1.0f);
    g.drawText (droz::ui::upper (fr ("Fermer")), fz, juce::Justification::centred);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (colours::dim);
    static const char* cols[] = { "Énergie", "Densité", "Complexité", "Symétrie" };
    for (int c = 0; c < 4; ++c)
        g.drawText (droz::ui::upper (fr (cols[c])), 300 + c * 92, haut - 20, 84, 16, juce::Justification::centredLeft);
    g.drawText (droz::ui::upper (fr ("Piste · rôle · bus")), 40, haut - 20, 240, 16, juce::Justification::centredLeft);
    {
        // 0.7 : en bas, tous les plugins relies (ceux sans reglages par piste aussi), qui remplace « Qui ecoute »
        g.setFont (droz::ui::body (11.0f));
        g.setColour (colours::dim);
        const auto t = relies.isEmpty() ? fr ("Reliés : personne pour l'instant (un plugin Droz trop ancien ne se signale pas).")
                                        : fr ("Reliés (") + juce::String (relies.size()) + fr (") : ") + relies.joinIntoString (fr (" · "));
        g.drawFittedText (t, juce::Rectangle<int> (14, getHeight() - 30, getWidth() - 28, 26), juce::Justification::centredLeft, 2, 0.8f);
    }
    if (nb == 0)
    {
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (fr ("Aucun générateur inscrit. Orbiter, le Drum Sequencer et l'Oreille apparaissent ici, "
                              "jusqu'à 32 pistes, chacune avec son jeu propre."), getLocalBounds().reduced (30).withTrimmedTop (haut),
                          juce::Justification::centredTop, 3);
        return;
    }
    static const char* boutons[] = { "V", "M", "S", "F", "R" };
    for (int i = 0; i < nb; ++i)
    {
        const auto& v = vues[(size_t) i];
        const auto zl = zoneLigne (i);
        if (zl.getBottom() > getHeight() - 30)
            break;
        g.setColour (i % 2 ? colours::background.withAlpha (0.35f) : colours::background.withAlpha (0.6f));
        g.fillRect (zl);
        g.setColour (juce::Colour::fromHSV ((float) (i * 0.13 - std::floor (i * 0.13)), 0.6f, 0.9f, 1.0f));
        g.fillEllipse ((float) zl.getX() + 8.0f, (float) zl.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setFont (droz::ui::body (13.0f));
        g.setColour (v.pilote.coupee ? colours::dim : colours::text);
        const auto nom = juce::String::fromUTF8 (v.id.nom).isNotEmpty() ? juce::String::fromUTF8 (v.id.nom) : fr (droz::boson::nomSource (v.id.source));
        g.drawText (nom, zl.getX() + 26, zl.getY(), 150, zl.getHeight(), juce::Justification::centredLeft, true);
        g.setFont (droz::ui::body (11.0f));
        g.setColour (colours::dim);
        g.drawText (fr (v2::nomRole (v.id.role)) + (v.id.bus < droz::boson::nbBus ? fr (" · bus ") + juce::String (v.id.bus + 1) : juce::String()),
                    zl.getX() + 180, zl.getY(), 100, zl.getHeight(), juce::Justification::centredLeft, true);
        auto pilote = v.pilote;
        for (int c = 0; c < 4; ++c)
        {
            const auto zb = zoneBarre (i, c).toFloat();
            g.setColour (colours::line);
            g.fillRoundedRectangle (zb, 3.0f);
            const float val = valeur (pilote, c);
            g.setColour (v.pilote.verrou ? colours::accent : colours::dim.withAlpha (0.6f));
            g.fillRoundedRectangle (zb.withWidth (juce::jmax (3.0f, zb.getWidth() * val)), 3.0f);
            g.setColour (colours::text);
            g.setFont (droz::ui::body (10.0f));
            g.drawText (v.pilote.verrou ? juce::String (juce::roundToInt (val * 100.0f)) : fr ("bus"), zb.toNearestInt(), juce::Justification::centred);
        }
        const uint8_t etats[] = { v.pilote.verrou, v.pilote.coupee, v.pilote.solo, v.pilote.figee, 0 };
        for (int b = 0; b < 5; ++b)
        {
            const auto zb = zoneBouton (i, b).toFloat();
            const bool on = etats[b] != 0;
            g.setColour (on ? (b == 1 ? juce::Colour (0xffd04a3a) : colours::accent) : colours::line);
            g.fillRoundedRectangle (zb, 3.0f);
            g.setColour (on ? juce::Colours::white : colours::text);
            g.setFont (droz::ui::caps (9.0f));
            g.drawText (boutons[b], zb.toNearestInt(), juce::Justification::centred);
        }
    }
    g.setFont (droz::ui::body (11.0f));
    g.setColour (colours::dim);
    g.drawText (fr ("Glisser une barre : la piste joue sa valeur (verrouillée) · V : la rendre à son bus · M coupe · S solo · F fige · R régénère"),
                14, getHeight() - 26, getWidth() - 28, 20, juce::Justification::centredLeft, true);
}

void PanneauPistes::mouseDown (const juce::MouseEvent& e)
{
    const auto pt = e.getPosition();
    if (zoneFermer().contains (pt))
    {
        if (fermer)
            fermer();
        return;
    }
    for (int i = 0; i < nb; ++i)
    {
        for (int c = 0; c < 4; ++c)
            if (zoneBarre (i, c).contains (pt))
            {
                glisse = c;
                glisseLigne = i;
                const auto zb = zoneBarre (i, c);
                toucher (i, c, (float) (pt.x - zb.getX()) / (float) zb.getWidth());
                return;
            }
        for (int b = 0; b < 5; ++b)
            if (zoneBouton (i, b).contains (pt))
            {
                basculer (i, b);
                return;
            }
    }
}

void PanneauPistes::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse < 0)
        return;
    const auto zb = zoneBarre (glisseLigne, glisse);
    toucher (glisseLigne, glisse, (float) (e.x - zb.getX()) / (float) zb.getWidth());
}

void PanneauPistes::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int i = 0; i < nb; ++i)
        for (int c = 0; c < 4; ++c)
            if (zoneBarre (i, c).contains (e.getPosition()))
                toucher (i, c, 0.5f); // valeur par defaut
}

juce::String PanneauPistes::getTooltip()
{
    const auto pt = getMouseXYRelative();
    static const char* aides[] = { "V : verrou. Allumé, la piste joue ses propres valeurs ; éteint, elle suit son bus (et les valeurs générales).",
                                   "M : coupe la piste (le générateur se tait).", "S : solo. Une piste en solo coupe toutes celles qui ne le sont pas.",
                                   "F : fige la piste. Elle garde ce qu'elle joue (plus de régénération ni de variation).",
                                   "R : régénère la piste (nouvelle idée, quantifiée par le générateur)." };
    for (int i = 0; i < nb; ++i)
    {
        for (int b = 0; b < 5; ++b)
            if (zoneBouton (i, b).contains (pt))
                return fr (aides[b]);
        for (int c = 0; c < 4; ++c)
            if (zoneBarre (i, c).contains (pt))
                return fr ("Glisser : la valeur propre de la piste (elle se verrouille). Double-clic : 50 %.");
    }
    return {};
}

//==== Scenes : grille unique ======================================================================================
PanneauScenes::PanneauScenes (PluginProcessor& p) : processor (p)
{
    fermerB.setButtonText ("Fermer");
    fermerB.setTooltip (fr ("Ferme la grille des scènes."));
    fermerB.onClick = [this] { if (fermer) fermer(); };
    addAndMakeVisible (fermerB);
}

juce::Rectangle<int> PanneauScenes::zoneGrille() const
{
    return getLocalBounds().reduced (14).withTrimmedTop (56).withTrimmedBottom (34);
}

std::pair<int, int> PanneauScenes::caseSous (juce::Point<int> pt) const
{
    const auto z = zoneGrille();
    const int gauche = 190;
    const int hLigne = juce::jlimit (22, 40, (z.getHeight() - 22) / juce::jmax (1, (int) lignes.size() + 1));
    if (! z.contains (pt) || pt.x < z.getX() + gauche || pt.y < z.getY() + 22)
        return { -1, -1 };
    const float wCase = (float) (z.getWidth() - gauche) / droz::boson::nbCasesScenes;
    const int c = juce::jlimit (0, droz::boson::nbCasesScenes - 1, (int) ((pt.x - z.getX() - gauche) / wCase));
    const int l = (pt.y - z.getY() - 22) / hLigne;
    if (l > (int) lignes.size())
        return { -1, -1 };
    return { l, c };
}

void PanneauScenes::rafraichir (std::vector<Ligne> l)
{
    lignes = std::move (l);
    repaint();
}

void PanneauScenes::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (pal::boutonOnLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

    const int gal = processor.galaxieCourante();
    const auto noms = processor.nomsGalaxies();
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::text);
    g.drawText (fr ("SCÈNES · ") + (gal >= 0 && gal < noms.size() ? noms[gal] : juce::String ("Galaxy ") + juce::String (gal + 1)).toUpperCase(),
                14, 10, 420, 20, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (11.5f));
    g.setColour (colours::dim);
    g.drawText (fr ("Une ligne par plugin qui écoute, une colonne par case. Clic : la scène part partout, à la quantification."),
                14, 30, getWidth() - 120, 18, juce::Justification::centredLeft);

    const auto z = zoneGrille();
    const int gauche = 190;
    const int hLigne = juce::jlimit (22, 40, (z.getHeight() - 22) / juce::jmax (1, (int) lignes.size() + 1));
    const float wCase = (float) (z.getWidth() - gauche) / droz::boson::nbCasesScenes;
    const int active = processor.snapshotCourant.load(), armee = processor.snapshotArme.load();

    // numeros des cases (colonne active et armee marquees)
    g.setFont (droz::ui::caps (9.0f));
    for (int c = 0; c < droz::boson::nbCasesScenes; ++c)
    {
        const auto cr = juce::Rectangle<float> (z.getX() + gauche + c * wCase, (float) z.getY(), wCase, 20.0f);
        g.setColour (c == active ? colours::accent : c == armee ? colours::accent.withAlpha (0.6f) : colours::dim);
        g.drawText (juce::String (c + 1), cr, juce::Justification::centred);
    }

    const auto ligne = [&] (int i, const juce::String& nom, juce::Colour couleur, auto pleine, auto nomCase, bool publie) {
        const int y = z.getY() + 22 + i * hLigne;
        g.setFont (droz::ui::body (12.5f));
        g.setColour (publie ? colours::text : colours::dim);
        g.drawText (nom, z.getX(), y, gauche - 10, hLigne, juce::Justification::centredLeft, true);
        for (int c = 0; c < droz::boson::nbCasesScenes; ++c)
        {
            auto cr = juce::Rectangle<float> (z.getX() + gauche + c * wCase, (float) y, wCase, (float) hLigne).reduced (2.0f, 3.0f);
            const bool p = pleine (c);
            g.setColour (p ? couleur.withAlpha (survol == c ? 0.9f : 0.7f) : colours::background.withAlpha (survol == c ? 1.0f : 0.6f));
            g.fillRoundedRectangle (cr, 3.0f);
            if (c == active || c == armee)
            {
                g.setColour (colours::accent.withAlpha (c == active ? 1.0f : 0.55f));
                g.drawRoundedRectangle (cr, 3.0f, c == active ? 1.6f : 1.0f);
            }
            const auto t = nomCase (c);
            if (p && t.isNotEmpty() && wCase > 30.0f)
            {
                g.setFont (droz::ui::body (9.5f));
                g.setColour (juce::Colours::white.withAlpha (0.92f));
                g.drawFittedText (t, cr.toNearestInt().reduced (2, 0), juce::Justification::centred, 2, 0.8f);
            }
        }
    };

    const uint32_t pleinsCosmo = processor.snapshotsPleins.load();
    ligne (0, "Cosmogony", colours::accent, [&] (int c) { return ((pleinsCosmo >> c) & 1u) != 0; }, [] (int) { return juce::String(); }, true);
    for (size_t i = 0; i < lignes.size(); ++i)
    {
        const auto& l = lignes[i];
        const auto couleur = colours::track ((int) i);
        if (l.publie && l.m != nullptr)
            ligne ((int) i + 1, l.nom, couleur, [&] (int c) { return l.m->pleine (gal, c); },
                   [&] (int c) { return juce::String::fromUTF8 (l.m->noms[(size_t) juce::jlimit (0, 15, gal)][(size_t) c].data()); }, true);
        else
            ligne ((int) i + 1, l.nom + fr (" (à mettre à jour)"), couleur, [] (int) { return false; }, [] (int) { return juce::String(); }, false);
    }
    if (lignes.empty())
    {
        g.setFont (droz::ui::body (12.5f));
        g.setColour (colours::dim);
        g.drawText (fr ("Aucun plugin Droz n'écoute pour l'instant."), z.withTrimmedTop (22 + hLigne + 8).removeFromTop (24),
                    juce::Justification::centred);
    }

    g.setFont (droz::ui::body (11.5f));
    g.setColour (colours::dim);
    g.drawText (fr ("Program Change sur l'entrée MIDI de Cosmogony : programme 1 à 16 = case, Bank Select (CC 0) 0 à 15 = Galaxy."),
                getLocalBounds().reduced (14, 8).removeFromBottom (20), juce::Justification::centredLeft);
}

void PanneauScenes::resized()
{
    fermerB.setBounds (getWidth() - 14 - 80, 8, 80, metrics::row);
}

void PanneauScenes::mouseDown (const juce::MouseEvent& e)
{
    const auto [l, c] = caseSous (e.getPosition());
    if (c < 0)
        return;
    processor.envoyer ({ PluginProcessor::Ordre::armerSnapshot, (int8_t) c });
    repaint();
}

void PanneauScenes::mouseMove (const juce::MouseEvent& e)
{
    const auto [l, c] = caseSous (e.getPosition());
    if (c != survol)
    {
        survol = c;
        repaint();
    }
    juce::String t;
    if (c >= 0)
    {
        t = fr ("Case ") + juce::String (c + 1) + fr (" : clic = rappeler cette scène partout.");
        const int gal = processor.galaxieCourante();
        if (l >= 1 && l - 1 < (int) lignes.size())
        {
            const auto& x = lignes[(size_t) (l - 1)];
            if (x.publie && x.m != nullptr && x.m->pleine (gal, c))
                t << "\n" << x.nom << " : " << juce::String::fromUTF8 (x.m->noms[(size_t) juce::jlimit (0, 15, gal)][(size_t) c].data());
            else
                t << "\n" << x.nom << fr (" : case vide, il continue ce qu'il joue.");
        }
    }
    setTooltip (t);
}

void PanneauScenes::mouseExit (const juce::MouseEvent&)
{
    survol = -1;
    repaint();
}

//==== Bibliotheque de progressions (Choisir) =====================================================================
PanneauChoisir::PanneauChoisir (PluginProcessor& p) : processor (p)
{
    fermerB.setButtonText ("Fermer");
    fermerB.onClick = [this] { if (fermer) fermer(); };
    garderB.setButtonText ("Garder");
    garderB.setTooltip (fr ("Garde la grille qui joue dans la bibliothèque de presets (Motifs › Harmonie), avec sa tonalité, son mode "
                            "et sa longueur en étiquettes. Orbiter et les autres plugins Droz peuvent la relire."));
    garderB.onClick = [this] { garderGrille(); };
    sourceMenu.addItem (fr ("Catalogue de Compost"), 1);
    sourceMenu.addItem (fr ("Mes grilles"), 2);
    sourceMenu.setSelectedId (1, juce::dontSendNotification);
    sourceMenu.setTooltip (fr ("Catalogue de Compost : les progressions du style, de la plus courante à la plus rare. "
                               "Mes grilles : celles gardées dans la bibliothèque de presets (Motifs › Harmonie), par Cosmogony ou Orbiter."));
    sourceMenu.onChange = [this] { voirSource (sourceMenu.getSelectedId() == 2 ? Source::mesGrilles : Source::compost); };
    famille.addItem (fr ("Familles : toutes"), 1);
    for (int k = 0; k < cosmo::compostlien::nbFamilles(); ++k)
        famille.addItem (fr (cosmo::compostlien::nomFamille (k)), k + 2);
    famille.setSelectedId (1, juce::dontSendNotification);
    famille.setTooltip (fr ("Montre seulement les progressions d'une famille de fonctions (cadences, andalouse, axe I V vi IV, emprunts...)."));
    famille.onChange = [this] { filtrer(); };
    recherche.setFont (droz::ui::body (13.0f));
    recherche.setIndents (8, 5);
    recherche.setTextToShowWhenEmpty (fr ("Chercher : ii V I (ou un nom, une étiquette dans Mes grilles)"), colours::dim);
    recherche.setTooltip (fr ("Des accords à la suite, séparés par des espaces (le dernier peut être un début : « ii V » trouve ii V7). "
                              "Majuscules et minuscules comptent. Vide : toutes."));
    recherche.onTextChange = [this] { filtrer(); };
    recherche.onEscapeKey = [this] { recherche.clear(); filtrer(); };
    boite.setRowHeight (26);
    boite.setColour (juce::ListBox::backgroundColourId, colours::background);
    boite.setColour (juce::ListBox::outlineColourId, colours::line);
    boite.setOutlineThickness (1);
    boite.setTooltip (fr ("Clic : la progression va dans la grille qui joue (Ctrl+Z pour revenir). Double-clic : et fermer."));
    for (auto* c : { (juce::Component*) &fermerB, (juce::Component*) &garderB, (juce::Component*) &sourceMenu, (juce::Component*) &famille,
                     (juce::Component*) &recherche, (juce::Component*) &boite })
        addAndMakeVisible (c);
}

PanneauChoisir::~PanneauChoisir()
{
    vivant->store (false);
}

void PanneauChoisir::ouvrir (int style, int mode, int nb, bool quatreSons, int dureeTicks)
{
    titreCompost = fr ("Bibliothèque · ") + fr (cosmo::compostlien::nomsStyles[juce::jlimit (0, cosmo::compostlien::nbStyles - 1, style)])
                   + fr (" · ") + fr (droz::boson::gamme (mode).nom).toLowerCase() + fr (" · ") + juce::String (nb) + " accords"
                   + (quatreSons ? fr (" · septièmes") : juce::String());
    modeVu = mode;
    catalogue = {};
    calculEnCours = true;
    voirSource (sourceVue); // Mes grilles : relues (noms des accords dans le mode qui joue)
    const int numero = ++demande;
    std::thread ([this, vie = vivant, style, mode, nb, quatreSons, dureeTicks, numero]
    {
        auto b = cosmo::compostlien::bibliotheque (style, mode, nb, quatreSons, 300, dureeTicks);
        juce::MessageManager::callAsync ([this, vie, b = std::move (b), numero]
        {
            if (! vie->load() || numero != demande)
                return;
            montrer (std::move (b));
        });
    }).detach();
}

void PanneauChoisir::montrer (cosmo::compostlien::Bibliotheque b)
{
    catalogue = std::move (b);
    calculEnCours = false;
    if (sourceVue == Source::compost)
        voirSource (Source::compost);
}

void PanneauChoisir::voirSource (Source s)
{
    sourceVue = s;
    sourceMenu.setSelectedId (s == Source::mesGrilles ? 2 : 1, juce::dontSendNotification);
    famille.setVisible (s == Source::compost);
    if (s == Source::compost)
    {
        biblio = catalogue;
        titre = titreCompost;
        message = calculEnCours ? fr ("Compost cherche les progressions du style…")
                  : biblio.erreur.empty() ? juce::String() : fr ("Compost : ") + juce::String::fromUTF8 (biblio.erreur.c_str());
    }
    else
    {
        lireMesGrilles();
    }
    resized();
    filtrer();
}

void PanneauChoisir::lireMesGrilles()
{
    namespace bi = droz::biblio;
    bi::Filtre f;
    f.type = bi::Type::motifs;
    f.sousCat = bi::sc::harmonie;
    f.format = bi::format::harmonie;
    f.inclureATrier = true; // une grille capturee pendant le jam est aussi la
    biblio = {};
    for (const auto& p : bi::chercher (f))
    {
        cosmo::compostlien::Proposition pr;
        if (! bi::lireHarmoniePreset (p, pr.accords, cosmo::ticksMesure) || pr.accords.empty())
            continue;
        char buf[24];
        for (const auto& a : pr.accords)
        {
            cosmo::harmonie::nom (a, modeVu, buf, (int) sizeof (buf));
            pr.chiffrages.emplace_back (buf);
        }
        pr.id = p.id;
        pr.nom = p.nom;
        for (const auto& e : p.etiquettes)
            pr.etiquettes += (pr.etiquettes.empty() ? "" : ", ") + e;
        pr.etoiles = p.etoiles;
        biblio.liste.push_back (std::move (pr));
    }
    titre = fr ("Mes grilles · bibliothèque de presets (Motifs › Harmonie)");
    message = biblio.liste.empty() ? fr ("Aucune grille gardée pour l'instant : « Garder » met ici la grille qui joue.") : juce::String();
}

bool PanneauChoisir::garderGrille()
{
    auto p = cosmo_presets::fabriquer (processor, droz::biblio::sc::harmonie);
    const bool ok = p.has_value() && droz::biblio::enregistrer (*p);
    if (sourceVue == Source::mesGrilles)
    {
        lireMesGrilles();
        filtrer();
    }
    message = ok ? fr ("Gardée : ") + juce::String::fromUTF8 (p->nom.c_str()) + fr (" (Mes grilles)")
                 : fr ("Impossible de garder la grille : la bibliothèque n'est pas accessible.");
    repaint();
    return ok;
}

void PanneauChoisir::filtrer()
{
    visibles.clear();
    const int fam = famille.getSelectedId() - 2;
    juce::StringArray cherche;
    cherche.addTokens (recherche.getText().trim(), " ", "");
    cherche.removeEmptyStrings();
    for (int i = 0; i < (int) biblio.liste.size(); ++i)
    {
        const auto& pr = biblio.liste[(size_t) i];
        if (fam >= 0 && (pr.familles & (1u << fam)) == 0)
            continue;
        if (! cherche.isEmpty())
        {
            const int n = (int) pr.chiffrages.size(), m = cherche.size();
            bool trouve = false;
            for (int d = 0; d + m <= n && ! trouve; ++d)
            {
                bool ok = true;
                for (int k = 0; k < m && ok; ++k)
                {
                    const auto c = juce::String::fromUTF8 (pr.chiffrages[(size_t) (d + k)].c_str());
                    ok = k == m - 1 ? c.startsWith (cherche[k]) : c == cherche[k];
                }
                trouve = ok;
            }
            if (! trouve && sourceVue == Source::mesGrilles)
            {
                const auto texte = droz::biblio::pli (pr.nom + " " + pr.etiquettes);
                trouve = texte.find (droz::biblio::pli (recherche.getText().trim().toStdString())) != std::string::npos;
            }
            if (! trouve)
                continue;
        }
        visibles.push_back (i);
    }
    boite.updateContent();
    boite.repaint();
    repaint();
}

void PanneauChoisir::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) visibles.size())
        return;
    const auto& pr = biblio.liste[(size_t) visibles[(size_t) row]];
    if (selected)
    {
        g.setColour (colours::accent.withAlpha (0.25f));
        g.fillRect (0, 0, w, h);
    }
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (juce::String (visibles[(size_t) row] + 1), 6, 0, 34, h, juce::Justification::centredLeft);
    juce::StringArray noms;
    for (const auto& c : pr.chiffrages)
        noms.add (juce::String::fromUTF8 (c.c_str()));
    if (sourceVue == Source::mesGrilles)
    {
        g.setColour (colours::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (juce::String::fromUTF8 (pr.nom.c_str()), 42, 0, 220, h, juce::Justification::centredLeft, true);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (noms.joinIntoString ("   "), 270, 0, w - 270 - 300, h, juce::Justification::centredLeft, true);
        g.setColour (colours::accent);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (juce::String::repeatedString (fr ("★"), pr.etoiles), w - 300, 0, 60, h, juce::Justification::centredRight);
        g.setColour (colours::dim);
        g.drawText (juce::String::fromUTF8 (pr.etiquettes.c_str()), w - 230, 0, 224, h, juce::Justification::centredLeft, true);
        return;
    }
    g.setColour (colours::text);
    g.setFont (droz::ui::body (14.0f));
    g.drawText (noms.joinIntoString ("   "), 42, 0, w - 42 - 300, h, juce::Justification::centredLeft, true);
    g.setColour (colours::accent);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (juce::String (pr.part * 100.0, pr.part < 0.01 ? 2 : 1) + " %", w - 300, 0, 60, h, juce::Justification::centredRight);
    g.setColour (colours::dim);
    g.drawText (juce::String::fromUTF8 (cosmo::compostlien::nomsFamilles (pr.familles).c_str()), w - 230, 0, 224, h,
                juce::Justification::centredLeft, true);
}

void PanneauChoisir::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < (int) visibles.size() && choisir)
        choisir (biblio.liste[(size_t) visibles[(size_t) row]]);
}

void PanneauChoisir::listBoxItemDoubleClicked (int row, const juce::MouseEvent& e)
{
    listBoxItemClicked (row, e);
    if (fermer)
        fermer();
}

void PanneauChoisir::paint (juce::Graphics& g)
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
    g.drawText (droz::ui::upper (titre), 14, 10, getWidth() - 210, 20, juce::Justification::centredLeft, true);
    g.setFont (droz::ui::body (11.0f));
    g.setColour (message.isNotEmpty() ? colours::accent : colours::dim);
    juce::String bas = message;
    if (bas.isEmpty() && sourceVue == Source::mesGrilles)
        bas = juce::String ((int) visibles.size()) + " / " + juce::String ((int) biblio.liste.size())
              + fr (" grilles gardées · clic : dans la grille qui joue · Live › Bibliothèque pour les renommer, noter, étiqueter");
    if (bas.isEmpty())
        bas = juce::String ((int) visibles.size()) + " / " + juce::String ((int) biblio.liste.size())
              + fr (" progressions, de la plus courante à la plus rare · la liste couvre ") + juce::String (juce::roundToInt (biblio.masse * 100.0))
              + fr (" % du style · moteur de Compost (Fx)");
    g.drawText (bas, 14, getHeight() - 26, getWidth() - 28, 20, juce::Justification::centredLeft, true);
}

void PanneauChoisir::resized()
{
    fermerB.setBounds (getWidth() - 14 - 80, 8, 80, metrics::row);
    garderB.setBounds (fermerB.getX() - 8 - 80, 8, 80, metrics::row);
    sourceMenu.setBounds (14, 38, 190, metrics::row);
    int x = 212;
    if (famille.isVisible())
    {
        famille.setBounds (x, 38, 220, metrics::row);
        x += 228;
    }
    recherche.setBounds (x, 38, getWidth() - x - 14, metrics::row);
    boite.setBounds (14, 70, getWidth() - 28, getHeight() - 70 - 30);
}

//==== Grille vivante =============================================================================================
namespace
{
// 0.7 : 6 lignes (le journal se lit sur la ligne des parties, les frappes des generateurs sous les notes) ; clic sur un nom = replier
const char* nomsLignes[] = { "Accords", "Parties · drops", "Notes", "Batterie", "Courbes", "Boucles", "Musiciens" };
// Hauteur de chaque ligne de la grille vivante, en parts : les notes des Orbiters prennent plus de place (piano roll).
const float partsLignes[] = { 0.9f, 1.4f, 2.2f, 1.3f, 0.9f, 0.8f, 1.5f };
constexpr int nbLignesVue = 7; // 0.7.2 : + Batterie
constexpr float partReplie = 0.32f;
const char* nomsNotes[] = { "do", "do#", "ré", "mib", "mi", "fa", "fa#", "sol", "sol#", "la", "sib", "si" };
} // namespace

void VueLive::noterNote (const droz::boson::Evenement& e)
{
    if (e.source == droz::boson::Source::drumSequencer)
    {
        if (e.valeur > 0)
        {
            coups[(size_t) teteCoups] = { e.positionNoires, e.note, e.valeur };
            teteCoups = (teteCoups + 1) % (int) coups.size();
        }
        return;
    }
    const uint32_t inst = droz::boson::instanceNote (e);
    if (e.valeur == 0)
    {
        // relache : la derniere note tenue de cette voix a cette hauteur
        for (int k = 0; k < (int) notes.size(); ++k)
        {
            auto& n = notes[(size_t) ((teteNotes - 1 - k + (int) notes.size() * 2) % (int) notes.size())];
            if (n.fin < 0.0 && n.instance == inst && n.note == e.note && n.velocite > 0)
            {
                n.fin = juce::jmax (n.debut, e.positionNoires);
                return;
            }
        }
        return;
    }
    auto& n = notes[(size_t) teteNotes];
    n = { e.positionNoires, -1.0, inst, e.note, e.valeur };
    teteNotes = (teteNotes + 1) % (int) notes.size();
}

int VueLive::couleurVoix (uint32_t instance) const
{
    for (size_t i = 0; i < voix.size(); ++i)
        if (voix[i].first == instance)
            return (int) i;
    return (int) (instance % (uint32_t) colours::trackCount);
}

void VueLive::noterEvenement (const droz::boson::Evenement& e)
{
    if (e.type == droz::boson::TypeEvenement::presence || e.type == droz::boson::TypeEvenement::aucun)
        return;
    if (e.type == droz::boson::TypeEvenement::note)
    {
        noterNote (e);
        return;
    }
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
    const int nbLignes = nbLignesVue;
    const uint32_t replies = processor.lignesRepliees.load();
    const auto replie = [replies] (int i) { return ((replies >> i) & 1u) != 0; };
    const auto part = [&] (int i) { return replie (i) ? partReplie : partsLignes[i]; };
    float totalParts = 0.0f;
    for (int i = 0; i < nbLignes; ++i)
        totalParts += part (i);
    const float hUnite = (zone.getHeight() - 4.0f) / totalParts;
    const double npm = juce::jmax (0.5, processor.noiresParMesureVue.load());
    const double maintenant = processor.positionVue.load();
    const double mesuresVues = zoom <= 0 ? 4.0 : (zoom == 1 ? 8.0 : 16.0); // 0.7.2 : molette = zoom
    const double debutFenetre = maintenant - mesuresVues / 4.0 * npm, longueurFenetre = mesuresVues * npm;
    const auto X = [&] (double pos) { return gauche + (float) ((pos - debutFenetre) / longueurFenetre) * largeur; };
    const auto ligne = [&] (int i)
    {
        float y = 2.0f;
        for (int k = 0; k < i; ++k)
            y += part (k) * hUnite;
        return juce::Rectangle<float> (gauche, y, largeur, part (i) * hUnite - 2.0f);
    };
    hauteurUnite = hUnite;

    // Fond des lignes, mesures, noms
    for (int i = 0; i < nbLignes; ++i)
    {
        const auto r = ligne (i);
        g.setColour (colours::panel.brighter (0.04f));
        g.fillRect (r);
        g.setColour (colours::dim);
        g.setFont (droz::ui::caps (8.5f));
        g.drawText ((replie (i) ? fr ("▸ ") : fr ("")) + droz::ui::upper (fr (nomsLignes[i])), 6, (int) r.getY(), (int) gauche - 10,
                    (int) juce::jmax (10.0f, r.getHeight()), juce::Justification::centredLeft);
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
    if (! replie (0))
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

    // 0.7.1 : la clave du morceau, en petits accents au pied de la ligne Accords (orange si Cosmogony l'impose)
    if (! replie (0))
    {
        droz::boson::Clave k;
        if (processor.claveDuMorceau (k) && k.pas >= 2)
        {
            const auto r = ligne (0);
            const double npmK = k.noiresParMesure > 0.0 ? k.noiresParMesure : npm;
            const double dureePas = npmK / k.pas;
            const auto couleur = k.impose != 0 ? colours::accent : colours::text.withAlpha (0.7f);
            const float larg = juce::jmax (2.0f, (float) (dureePas / longueurFenetre) * largeur * 0.7f);
            const int64_t premier = (int64_t) std::floor ((debutFenetre - k.origineNoires) / dureePas);
            g.setColour (couleur);
            for (int64_t p = premier; p < premier + 512; ++p)
            {
                const double pos = k.origineNoires + (double) p * dureePas;
                if (pos > debutFenetre + longueurFenetre)
                    break;
                if (pos >= debutFenetre && k.accent (p))
                    g.fillRect (X (pos), r.getBottom() - 6.0f, larg, 4.0f);
            }
            const int m = k.mesures == 1 && k.pas == 16 ? cosmo::clave::reconnaitre (k.accents[0]) : 0;
            juce::String t = fr ("clave ") + (m > 0 ? fr (cosmo::clave::modeles[m].nom) : fr ("du DS"));
            if (k.impose != 0)
                t << fr (" · imposée");
            g.setFont (droz::ui::body (9.5f));
            g.drawText (t, (int) (r.getRight() - 214.0f), (int) (r.getBottom() - 20.0f), 186, 12, juce::Justification::centredRight);
        }
    }

    // 1. Parties et drops : la partie en cours, celle qui est armee, la montee et l'impact (Nova)
    if (! replie (1))
    {
        const auto r = ligne (1).withTrimmedBottom (ligne (1).getHeight() * 0.42f).reduced (0.0f, 3.0f);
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
    if (! replie (1))
    {
        const auto r = ligne (1).withTrimmedTop (ligne (1).getHeight() * 0.58f).reduced (0.0f, 3.0f);
        g.setFont (droz::ui::body (10.0f));
        // 24/12 : chaque texte s'arrete avant le point suivant (deux evenements proches ne se superposent plus)
        std::vector<std::pair<float, juce::String>> vus;
        for (const auto& e : processor.journal())
        {
            const float x = X (e.position);
            if (x >= gauche && x <= gauche + largeur)
                vus.push_back ({ x, PluginProcessor::texteEntree (e).fromFirstOccurrenceOf ("  ", false, false) });
        }
        std::sort (vus.begin(), vus.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
        for (size_t k = 0; k < vus.size(); ++k)
        {
            const float x = vus[k].first;
            g.setColour (pal::boutonOnLine);
            g.fillEllipse (x - 3.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f);
            const float place = k + 1 < vus.size() ? vus[k + 1].first - x - 10.0f : 120.0f;
            if (place >= 24.0f)
                g.drawText (vus[k].second, (int) x + 5, (int) r.getY(), (int) juce::jmin (120.0f, place), (int) r.getHeight(), juce::Justification::centredLeft, true);
        }
        if (const int arme = processor.snapshotArme.load(); arme >= 0)
        {
            g.setColour (colours::accent);
            g.drawText (fr ("scène ") + juce::String (arme + 1) + fr (" armée"), juce::Rectangle<float> (X (maintenant) + 6.0f, r.getY(), 120.0f, r.getHeight()),
                        juce::Justification::centredLeft, true);
        }
    }

    // 3. Batterie (0.7.2) : les coups du Drum Sequencer en 4 rangs (K, S, HH, Percs) + les commandes des generateurs
    if (! replie (3))
    {
        const auto r = ligne (3).reduced (0.0f, 1.0f);
        const float hr = r.getHeight() / 4.0f;
        const auto rang = [] (int note) { return note <= 36 ? 0 : (note <= 40 ? 1 : ((note == 42 || note == 44 || note == 46) ? 2 : 3)); };
        static const char* nomsRangs[] = { "K", "S", "HH", "P" };
        g.setFont (droz::ui::caps (7.5f));
        for (int k = 0; k < 4; ++k)
        {
            g.setColour (colours::dim.withAlpha (0.8f));
            g.drawText (nomsRangs[k], (int) gauche - 20, (int) (r.getY() + k * hr), 16, (int) hr, juce::Justification::centredRight);
            g.setColour (colours::line.withAlpha (0.25f));
            g.drawHorizontalLine ((int) (r.getY() + (k + 1) * hr), gauche, gauche + largeur);
        }
        int vusDS = 0;
        for (const auto& c : coups)
        {
            const float x = X (c.pos);
            if (c.velocite == 0 || x < gauche || x > gauche + largeur)
                continue;
            ++vusDS;
            const int k = rang (c.note);
            // la snare declenche Cosmogony : en orange ; le kick plein ; hats et percs plus discrets
            const auto col = k == 1 ? colours::accent : (k == 0 ? colours::text : pal::bus[(size_t) (k == 2 ? 2 : 3)]);
            g.setColour (col.withAlpha (0.35f + 0.65f * c.velocite / 127.0f));
            g.fillRect (x - 1.0f, r.getY() + k * hr + 1.0f, 2.5f, hr - 2.0f);
        }
        for (int i = 0; i < nbEv; ++i)
        {
            const auto& e = evs[(size_t) i];
            if (e.source == (uint8_t) droz::boson::Source::cosmogony)
                continue;
            const float x = X (e.pos);
            if (x < gauche || x > gauche + largeur)
                continue;
            if (e.type == (uint8_t) droz::boson::TypeEvenement::frappe)
            {
                if (vusDS > 0)
                    continue; // le DS envoie deja tous ses coups
                const int k = e.note == 36 ? 0 : (e.note == 38 ? 1 : (e.note == 42 ? 2 : 3));
                g.setColour ((k == 1 ? colours::accent : colours::text).withAlpha (0.8f));
                g.fillRect (x - 1.0f, r.getY() + k * hr + 1.0f, 2.5f, hr - 2.0f);
            }
            else
            {
                g.setColour (pal::bus[(size_t) juce::jlimit (0, 7, (int) e.source)]);
                g.fillEllipse (x - 2.5f, r.getY() + 3 * hr + hr * 0.5f - 2.5f, 5.0f, 5.0f);
            }
        }
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.0f));
        if (ecoutent.isEmpty())
            g.drawText (fr ("aucun générateur n'écoute"), r.withTrimmedLeft (6.0f), juce::Justification::centredLeft);
    }

    // 4. Notes : tout ce que jouent les Orbiters, en piano roll (une couleur par Orbiter, la hauteur sur la plage jouee)
    if (! replie (2))
    {
        const auto r = ligne (2).reduced (0.0f, 3.0f);
        int bas = 127, haut = 0, vues = 0;
        bool focusVu = false;
        for (const auto& n : notes)
            focusVu = focusVu || (voixFocus != 0 && n.instance == voixFocus && n.velocite > 0);
        const uint32_t focus = focusVu ? voixFocus : 0u;
        for (const auto& n : notes)
        {
            if (n.velocite == 0 || (focus != 0 && n.instance != focus))
                continue;
            const double fin = n.fin < 0.0 ? maintenant : n.fin;
            if (fin < debutFenetre || n.debut > debutFenetre + longueurFenetre)
                continue;
            bas = juce::jmin (bas, (int) n.note);
            haut = juce::jmax (haut, (int) n.note);
            ++vues;
        }
        if (vues > 0)
        {
            // au moins une octave visible, centree sur ce qui joue
            if (haut - bas < 12)
            {
                const int milieu = (haut + bas) / 2;
                bas = juce::jmax (0, milieu - 6);
                haut = juce::jmin (127, bas + 12);
            }
            const float hn = juce::jmax (1.5f, juce::jmin (6.0f, r.getHeight() / (float) (haut - bas + 1)));
            const auto Y = [&] (int note) { return r.getBottom() - (float) (note - bas + 1) / (float) (haut - bas + 1) * r.getHeight(); };
            // reperes d'octave (les do)
            g.setFont (droz::ui::body (8.5f));
            for (int n = ((bas + 11) / 12) * 12; n <= haut; n += 12)
            {
                g.setColour (colours::line.withAlpha (0.5f));
                g.drawHorizontalLine ((int) (Y (n) + hn), gauche, gauche + largeur);
                g.setColour (colours::dim);
                g.drawText ("Do" + juce::String (n / 12 - 2), (int) gauche - 30, (int) (Y (n) + hn - 6.0f), 28, 12, juce::Justification::centredRight);
            }
            for (const auto& n : notes)
            {
                if (n.velocite == 0)
                    continue;
                const double fin = n.fin < 0.0 ? maintenant : n.fin;
                const float x0 = juce::jmax (gauche, X (n.debut)), x1 = juce::jmin (gauche + largeur, X (juce::jmax (fin, n.debut + 0.0625)));
                if (x1 < gauche || x0 > gauche + largeur || x1 <= x0)
                    continue;
                if (n.note < bas || n.note > haut)
                    continue;
                const auto c = colours::track (couleurVoix (n.instance));
                const float a = focus != 0 && n.instance != focus ? 0.12f : 0.35f + 0.65f * (float) n.velocite / 127.0f;
                g.setColour (c.withAlpha (a));
                g.fillRoundedRectangle (x0, Y (n.note), juce::jmax (2.0f, x1 - x0 - 1.0f), hn, 1.0f);
            }
        }
        // legende : les Orbiters connus, dans leurs couleurs
        g.setFont (droz::ui::body (10.0f));
        if (voix.empty() && vues == 0)
        {
            g.setColour (colours::dim);
            g.drawText (fr ("aucun Orbiter ne joue : leurs notes s'affichent ici, en direct"), r.withTrimmedLeft (6.0f), juce::Justification::centredLeft);
        }
        // 0.7.2 : clic sur un nom = la ligne se cale sur cet Orbiter (les autres en fond) ; re-clic = tous
        float xl = X (maintenant) + 6.0f;
        legendesVues.clear();
        for (size_t i = 0; i < voix.size(); ++i)
        {
            const auto t = voix[i].second;
            const float w = juce::jmin (180.0f, (float) t.length() * 5.6f + 14.0f);
            if (xl + w > gauche + largeur)
                break;
            const bool choisi = focus != 0 && voix[i].first == focus;
            g.setColour (colours::track ((int) i).withAlpha (focus == 0 || choisi ? 1.0f : 0.35f));
            g.fillRect (xl, r.getY() + 4.0f, 8.0f, 3.0f);
            g.setColour (choisi ? colours::text : colours::dim);
            g.drawText (t, (int) xl + 11, (int) r.getY(), (int) w, 12, juce::Justification::centredLeft, true);
            legendesVues.push_back ({ { xl, r.getY() - 1.0f, w + 11.0f, 14.0f }, voix[i].first });
            xl += w + 8.0f;
        }
        if (focus != 0)
        {
            g.setColour (colours::accent);
            g.drawText (fr ("zoom sur une piste · clic sur son nom : toutes"), (int) (gauche + largeur - 260.0f), (int) r.getY(), 254, 12,
                        juce::Justification::centredRight, true);
        }
    }

    // 5. Courbes : energie, densite, complexite, symetrie effectives (le passe)
    if (! replie (4))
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

    // 6. Boucles du looper : chaque prise, repetee sur la fenetre
    if (! replie (5))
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

    // 7. Musiciens (Oreilles) : une voie par musicien, son energie, ses attaques, sa note et sa couleur harmonique
    if (! replie (6))
    {
        const auto r = ligne (6).reduced (0.0f, 2.0f);
        int nbVoies = 0;
        for (const auto& mu : musiciensVus)
            if (mu.instance != 0)
                ++nbVoies;
        if (nbVoies == 0)
        {
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (10.0f));
            g.drawText (fr ("aucun musicien : mets un Droz Oreille sur la piste de chaque musicien"), r.withTrimmedLeft (6.0f),
                        juce::Justification::centredLeft);
        }
        const float hv = r.getHeight() / (float) juce::jmax (1, nbVoies);
        int voie = 0;
        for (auto& vv : voiesVues)
            vv = {};
        for (size_t i = 0; i < musiciensVus.size(); ++i)
        {
            const auto& mu = musiciensVus[i];
            if (mu.instance == 0)
                continue;
            const auto rv = juce::Rectangle<float> (r.getX(), r.getY() + (float) voie * hv, r.getWidth(), hv - 1.0f);
            const auto c = colours::track (6 - (int) i); // couleurs prises par la fin, loin de celles des Orbiters
            voiesVues[(size_t) voie] = { rv, mu.instance };
            ++voie;
            if (voie > 1)
            {
                g.setColour (colours::line.withAlpha (0.4f));
                g.drawHorizontalLine ((int) rv.getY(), gauche, gauche + largeur);
            }
            // energie (aire), attaques (traits)
            juce::Path aire;
            bool ouvert = false;
            float dernierX = gauche;
            for (int k = 0; k < mu.nb; ++k)
            {
                const auto& pt = mu.pts[(size_t) ((mu.tete - mu.nb + k + (int) mu.pts.size()) % (int) mu.pts.size())];
                const float x = X (pt.pos);
                if (x < gauche || x > X (maintenant) + 1.0f)
                    continue;
                const float y = rv.getBottom() - (pt.silence ? 0.0f : pt.energie) * rv.getHeight();
                if (! ouvert) { aire.startNewSubPath (x, rv.getBottom()); ouvert = true; }
                aire.lineTo (x, y);
                dernierX = x;
                if (pt.attaque)
                {
                    g.setColour (c);
                    g.fillRect (x - 0.5f, rv.getY() + 1.0f, 1.5f, juce::jmin (6.0f, rv.getHeight() * 0.3f));
                }
            }
            if (ouvert)
            {
                aire.lineTo (dernierX, rv.getBottom());
                aire.closeSubPath();
                g.setColour (c.withAlpha (0.35f));
                g.fillPath (aire);
            }
            // a droite de la tete de lecture : nom, note, tonalite entendue
            juce::String t = mu.nom;
            if (mu.m.silence)
                t << fr (" · silence");
            else
            {
                if (mu.m.note != droz::boson::ecoute::pasDeNote)
                    t << fr (" · ") << fr (nomsNotes[mu.m.note % 12]) << juce::String ((int) mu.m.note / 12 - 1);
                t << fr (" · ") << juce::String (mu.m.attaquesParTemps, 1) << fr (" att./temps");
            }
            if (mu.m.certitudeChroma > 0.3f)
            {
                const auto ton = droz::boson::ecoute::tonaliteDe (mu.m.chroma);
                if (ton.avance > 0.03f)
                    t << fr (" · ") << fr (nomsNotes[ton.tonique]) << (ton.mineur ? fr (" mineur") : fr (" majeur"));
            }
            g.setColour (c);
            g.fillRect (X (maintenant) + 6.0f, rv.getCentreY() - 1.5f, 8.0f, 3.0f);
            g.setColour (colours::text.withAlpha (0.85f));
            g.setFont (droz::ui::body (juce::jmin (10.5f, juce::jmax (8.0f, hv - 3.0f))));
            g.drawText (t, juce::Rectangle<float> (X (maintenant) + 17.0f, rv.getY(), gauche + largeur - X (maintenant) - 19.0f, rv.getHeight()),
                        juce::Justification::centredLeft, true);
        }
    }

    // Tete de lecture
    g.setColour (colours::accent);
    g.fillRect (X (maintenant) - 0.75f, 0.0f, 1.5f, zone.getHeight());
}

void VueLive::basculerLigne (int i)
{
    if (i >= 0 && i < nbLignesVue)
        processor.lignesRepliees = processor.lignesRepliees.load() ^ (1u << i);
    repaint();
}

void VueLive::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int z = juce::jlimit (0, 2, zoom + (w.deltaY > 0.0f ? -1 : (w.deltaY < 0.0f ? 1 : 0)));
    if (z != zoom)
    {
        zoom = z;
        repaint();
    }
}

void VueLive::mouseUp (const juce::MouseEvent& e)
{
    if (e.x > 96)
    {
        for (const auto& l : legendesVues)
            if (l.first.contains (e.position))
            {
                voixFocus = voixFocus == l.second ? 0u : l.second;
                repaint();
                return;
            }
        for (const auto& vv : voiesVues)
            if (vv.instance != 0 && vv.zone.contains (e.position) && clicMusicien)
            {
                clicMusicien (vv.instance);
                return;
            }
        return;
    }
    const uint32_t replies = processor.lignesRepliees.load();
    float y = 2.0f;
    for (int i = 0; i < nbLignesVue; ++i)
    {
        const float h = (((replies >> i) & 1u) != 0 ? partReplie : partsLignes[i]) * hauteurUnite;
        if (e.position.y >= y && e.position.y < y + h)
        {
            basculerLigne (i);
            return;
        }
        y += h;
    }
}

void VueLive::noterMusiciens (double position, const std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens>& vues, int n)
{
    ++ticMusiciens;
    for (int i = 0; i < n; ++i)
    {
        const auto& v = vues[(size_t) i];
        Musicien* mu = nullptr;
        for (auto& x : musiciensVus)
            if (x.instance == v.instance) { mu = &x; break; }
        if (mu == nullptr)
            for (auto& x : musiciensVus)
                if (x.instance == 0) { mu = &x; *mu = Musicien {}; mu->instance = v.instance; mu->attaquesVues = v.m.attaques; break; }
        if (mu == nullptr)
            continue; // plus de 6 musiciens : les suivants ne sont pas dessines
        mu->vuTic = ticMusiciens;
        mu->nom = juce::String::fromUTF8 (v.nom, (int) strnlen (v.nom, sizeof (v.nom)));
        if (mu->nom.isEmpty())
            mu->nom = fr ("Musicien");
        mu->m = v.m;
        auto& pt = mu->pts[(size_t) mu->tete];
        pt.pos = position;
        pt.energie = v.m.energie;
        pt.note = v.m.note;
        pt.silence = v.m.silence != 0;
        pt.attaque = v.m.attaques != mu->attaquesVues;
        mu->attaquesVues = v.m.attaques;
        mu->tete = (mu->tete + 1) % (int) mu->pts.size();
        mu->nb = juce::jmin (mu->nb + 1, (int) mu->pts.size());
    }
    // un musicien parti (Oreille fermee ou coupee) laisse sa voie au bout de 2 s
    for (auto& x : musiciensVus)
        if (x.instance != 0 && ticMusiciens - x.vuTic > 40)
            x = Musicien {};
}

//==== Aide (0.7) =================================================================================================
void CalqueAide::paint (juce::Graphics& g)
{
    if (etape < 0 || etape >= (int) etapes.size())
        return;
    const auto z = etapes[(size_t) etape].first.toFloat();
    juce::Path voile;
    voile.addRectangle (getLocalBounds().toFloat());
    voile.addRoundedRectangle (z.expanded (4.0f), 6.0f);
    voile.setUsingNonZeroWinding (false);
    g.setColour (juce::Colours::black.withAlpha (0.72f));
    g.fillPath (voile);
    g.setColour (colours::accent);
    g.drawRoundedRectangle (z.expanded (4.0f), 6.0f, 2.0f);
    // la bulle : sous la zone si elle tient, sinon au-dessus
    const float lb = 460.0f;
    juce::AttributedString as;
    as.append (etapes[(size_t) etape].second + "\n\n", droz::ui::body (14.0f), colours::text);
    as.append (juce::String (etape + 1) + " / " + juce::String ((int) etapes.size()) + juce::String::fromUTF8 ("  ·  clic : suite, Échap : fermer"),
               droz::ui::body (11.0f), colours::dim);
    juce::TextLayout tl;
    tl.createLayout (as, lb - 28.0f);
    const float hb = tl.getHeight() + 24.0f;
    float y = z.getBottom() + 14.0f;
    if (y + hb > (float) getHeight() - 8.0f)
        y = juce::jmax (8.0f, z.getY() - 14.0f - hb);
    if (y + hb > (float) getHeight() - 8.0f) // zone trop grande : la bulle au centre
        y = ((float) getHeight() - hb) * 0.5f;
    const float x = juce::jlimit (8.0f, (float) getWidth() - lb - 8.0f, z.getCentreX() - lb * 0.5f);
    const juce::Rectangle<float> bulle (x, y, lb, hb);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (bulle, 6.0f);
    g.setColour (colours::accent);
    g.drawRoundedRectangle (bulle, 6.0f, 1.2f);
    tl.draw (g, bulle.reduced (14.0f, 12.0f));
}

void CalqueAide::mouseUp (const juce::MouseEvent&)
{
    if (++etape >= (int) etapes.size())
        setVisible (false);
    repaint();
}

//==== Table des bus (0.7) ========================================================================================
juce::Rectangle<float> TableBus::barre (int b) const
{
    return { (float) (b * colonne) + 3.0f, (float) yBarre, 16.0f, (float) getHeight() - (float) yBarre - 2.0f };
}

float TableBus::valeurA (float y) const
{
    const auto r = barre (0);
    return juce::jlimit (0.0f, 1.0f, (r.getBottom() - y) / r.getHeight());
}

void TableBus::paint (juce::Graphics& g)
{
    const int entre = processor.busEntre.load();
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const auto tete = juce::Rectangle<float> ((float) (b * colonne), 0.0f, 22.0f, (float) hautTete - 4.0f);
        const bool choisi = b == entre;
        g.setColour (choisi ? colours::accent : colours::panel.darker (0.25f));
        g.fillRoundedRectangle (tete, 3.0f);
        g.setColour (choisi ? juce::Colours::black : colours::text);
        g.setFont (droz::ui::caps (10.0f));
        g.drawText (juce::String (b + 1), tete, juce::Justification::centred);
        const auto r = barre (b);
        const bool verrou = processor.busVerrou[(size_t) b].load();
        const float v = verrou ? processor.busValeur[(size_t) b].load() : processor.energieEntendue.load();
        g.setColour (colours::line);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (pal::bus[(size_t) b].withAlpha (verrou ? 1.0f : 0.35f));
        g.fillRoundedRectangle (r.withTop (r.getBottom() - r.getHeight() * v), 2.0f);
    }
}

void TableBus::mouseDown (const juce::MouseEvent& e)
{
    const int b = busA (e.position.x);
    tire = -1;
    if (e.position.y < (float) hautTete)
    {
        processor.busEntre = processor.busEntre.load() == b ? -1 : b; // mode Entrer
        repaint();
        return;
    }
    if (e.position.y >= (float) yBarre && regler)
    {
        tire = b;
        regler (b, true, valeurA (e.position.y));
    }
}

void TableBus::mouseDrag (const juce::MouseEvent& e)
{
    if (tire >= 0 && regler)
        regler (tire, true, valeurA (e.position.y));
}

void TableBus::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.position.y >= (float) yBarre && regler)
        regler (busA (e.position.x), false, -1.0f); // rejoint le live
}

//==== Bande des Oreilles =========================================================================================
BandeOreille::BandeOreille (PluginProcessor& p) : processor (p)
{
    for (auto* b : { &validerB, &ignorerB, &mixB })
        addAndMakeVisible (*b);
    validerB.setButtonText (fr ("OK"));
    ignorerB.setButtonText (fr ("×"));
    mixB.setButtonText (fr ("Mix"));
    mixB.setClickingTogglesState (true);
    mixA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "mix_musiciens", mixB);
    validerB.setTooltip (fr ("Valider : la proposition part à la mesure suivante."));
    ignorerB.setTooltip (fr ("Ignorer : plus de proposition de ce genre pendant une minute."));
    mixB.setTooltip (fr ("Mix subtil : l'énergie des musiciens pousse celle du live, de 10 % au plus. Coupé par défaut."));
    setTooltip (fr ("Ce que proposent les Oreilles (un Droz Oreille par musicien). Rien ne change sans ton OK, sauf le mix subtil s'il est allumé."));
    validerB.onClick = [this] { if (typeMontre >= 0) processor.validerProposition (typeMontre); rafraichir(); };
    ignorerB.onClick = [this] { if (typeMontre >= 0) processor.ignorerProposition (typeMontre); rafraichir(); };
    rafraichir();
}

juce::String BandeOreille::texteProposition (int type, int v)
{
    if (type == cosmo::Musiciens::tonalite)
        return fr ("passer en ") + fr (nomsNotes[v % 12]) + (v >= 12 ? fr (" mineur") : fr (" majeur"));
    if (type == cosmo::Musiciens::densite)
        return fr ("densité ") + juce::String (v) + " %";
    return fr ("énergie ") + juce::String (v) + " %";
}

void BandeOreille::rafraichir()
{
    typeMontre = -1;
    armee = false;
    for (int t = 0; t < cosmo::Musiciens::nbTypes && typeMontre < 0; ++t)
        if (processor.propositionVue[(size_t) t].load() != cosmo::Musiciens::aucune)
            typeMontre = t;
    const int n = processor.musiciensActifs.load();
    if (typeMontre >= 0)
    {
        armee = processor.propositionArmee[(size_t) typeMontre].load();
        texte = texteProposition (typeMontre, processor.propositionVue[(size_t) typeMontre].load()) + (armee ? fr (" · à la mesure") : fr (" ?"));
    }
    else if (n > 0)
    {
        texte = fr ("Oreille · ") + juce::String (n) + (n > 1 ? fr (" musiciens") : fr (" musicien"));
        if (const float d = processor.decalageMusiciensVu.load(); std::abs (d) > 0.005f)
            texte << fr (" · énergie ") << (d > 0 ? "+" : "") << juce::String (juce::roundToInt (d * 100.0f)) << " %";
    }
    else
        texte = fr ("Oreille · personne");
    validerB.setVisible (typeMontre >= 0 && ! armee);
    ignorerB.setVisible (typeMontre >= 0);
    repaint();
}

void BandeOreille::resized()
{
    const int h = getHeight();
    mixB.setBounds (getWidth() - 42, 0, 42, h);
    ignorerB.setBounds (getWidth() - 42 - 4 - 24, 0, 24, h);
    validerB.setBounds (getWidth() - 42 - 4 - 24 - 4 - 32, 0, 32, h);
}

void BandeOreille::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool prop = typeMontre >= 0;
    g.setColour (prop ? colours::accent.withAlpha (armee ? 0.12f : 0.22f) : colours::panel.brighter (0.04f));
    g.fillRoundedRectangle (r, 4.0f);
    const float droite = prop && ! armee ? 42.0f + 4.0f + 24.0f + 4.0f + 32.0f + 4.0f : (prop ? 42.0f + 4.0f + 24.0f + 4.0f : 46.0f);
    g.setColour (prop ? colours::text : colours::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawFittedText (texte, r.withTrimmedLeft (6.0f).withTrimmedRight (droite).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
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
    const bool arcIci = arcL > 1 && avecArc && (! estForme || processor.apvts.getRawParameterValue ("arc_cible")->load() > 0.5f);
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

//==== 0.8 : Avant, Qui mene, Preparer la suite ========================================================================

juce::Rectangle<float> VignettesAvant::caseN (int i) const
{
    const float l = ((float) getWidth() - 7.0f * 4.0f) / 8.0f;
    return { (float) i * (l + 4.0f), 0.0f, l, (float) getHeight() };
}

void VignettesAvant::paint (juce::Graphics& g)
{
    const int n = processor.avantsPleins.load(), tete = processor.teteAvants.load();
    const char* ids[] = { "energie", "densite", "complexite", "symetrie" };
    for (int i = 0; i < PluginProcessor::nbAvants; ++i)
    {
        const auto c = caseN (i);
        g.setColour (i < n ? pal::padPlein : pal::marche);
        g.fillRoundedRectangle (c, 2.0f);
        if (i >= n)
            continue;
        const int a = ((tete - 1 - i) % PluginProcessor::nbAvants + PluginProcessor::nbAvants) % PluginProcessor::nbAvants;
        for (int k = 0; k < 4; ++k)
        {
            const int idx = processor.idsPrepa.indexOf (ids[k]);
            const float v = idx >= 0 ? processor.avants[(size_t) a].v[(size_t) idx].load() * 0.01f : 0.0f;
            const float w = (c.getWidth() - 10.0f) / 4.0f;
            const float h = juce::jmax (2.0f, v * (c.getHeight() - 8.0f));
            g.setColour (i == 0 ? colours::accent : colours::dim);
            g.fillRect (c.getX() + 4.0f + (float) k * w + 1.0f, c.getBottom() - 4.0f - h, w - 2.0f, h);
        }
    }
}

void VignettesAvant::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < PluginProcessor::nbAvants; ++i)
        if (caseN (i).contains (e.position))
            processor.reprendreAvant (i);
}

juce::Colour ListeRangs::couleurRang (int rang)
{
    switch (rang)
    {
        case 1: return colours::accent;
        case 2: return juce::Colour (0xffe8a35a);
        case 3: return juce::Colour (0xffb9b1a6);
        case 4: return juce::Colour (0xff8e979f);
        case 5: return juce::Colour (0xff626a72);
        default: return colours::line;
    }
}

void ListeRangs::rafraichir()
{
    nb = live.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    // le lead en haut, puis les suiveurs, puis les libres
    std::stable_sort (vues.begin(), vues.begin() + nb, [] (const auto& a, const auto& b)
    {
        const int ra = a.pilote.rang == 0 ? 9 : a.pilote.rang, rb = b.pilote.rang == 0 ? 9 : b.pilote.rang;
        return ra < rb;
    });
    repaint();
}

void ListeRangs::paint (juce::Graphics& g)
{
    if (nb == 0)
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawFittedText (fr ("Aucune piste du live pour l'instant : pose un Orbiter ou le Drum Sequencer."), getLocalBounds(),
                          juce::Justification::topLeft, 3);
        return;
    }
    for (int i = 0; i < nb && (i + 1) * hauteurLigne <= getHeight(); ++i)
    {
        const auto& v = vues[(size_t) i];
        const auto r = juce::Rectangle<int> (0, i * hauteurLigne, getWidth(), hauteurLigne - 2);
        const int rang = v.pilote.rang;
        const auto boite = r.withWidth (24).reduced (0, 1).toFloat();
        g.setColour (rang == 0 ? pal::marche : couleurRang (rang).withAlpha (0.25f));
        g.fillRoundedRectangle (boite, 2.0f);
        g.setColour (couleurRang (rang));
        g.drawRoundedRectangle (boite, 2.0f, 1.0f);
        g.setFont (droz::ui::caps (9.5f));
        g.setColour (rang == 0 ? colours::dim : colours::text);
        g.drawText (rang == 0 ? fr ("–") : juce::String (rang), boite, juce::Justification::centred);
        const auto nom = juce::String::fromUTF8 (v.id.nom, (int) strnlen (v.id.nom, sizeof (v.id.nom)));
        g.setColour (colours::text);
        g.setFont (droz::ui::body (11.5f));
        g.drawText (nom.isNotEmpty() ? nom : fr ("piste ") + juce::String (i + 1), r.withTrimmedLeft (30).withWidth (r.getWidth() / 2 - 30),
                    juce::Justification::centredLeft, true);
        juce::String f;
        if (rang == 1)
            f = fr ("mène");
        else if (rang > 1)
            f = fr (droz::boson::v2::nomFacon ((droz::boson::v2::Facon) v.pilote.facon));
        if (rang > 0)
            f << fr (" · fin : ") << fr (droz::boson::v2::nomFinPhrase ((droz::boson::v2::FinPhrase) v.pilote.finPhrase)).toLowerCase();
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.5f));
        g.drawText (f + (rang > 0 ? fr (" ▾") : juce::String()), r.withTrimmedLeft (r.getWidth() / 2), juce::Justification::centredRight, true);
    }
}

void ListeRangs::mouseUp (const juce::MouseEvent& e)
{
    const int i = e.y / hauteurLigne;
    if (i < 0 || i >= nb)
        return;
    const auto inst = vues[(size_t) i].instance;
    auto pl = vues[(size_t) i].pilote;
    namespace v2 = droz::boson::v2;
    if (e.x < 28 && ! e.mods.isPopupMenu())
    {
        // clic sur le rang : libre -> 1 -> 2 ... -> 5 -> libre ; Maj : dans l'autre sens
        pl.rang = (uint8_t) ((pl.rang + (e.mods.isShiftDown() ? 5 : 1)) % 6);
        live.piloter (inst, pl);
        rafraichir();
        return;
    }
    juce::PopupMenu m, rangM, faconM, finM;
    for (int r = 0; r <= 5; ++r)
        rangM.addItem (100 + r, r == 0 ? fr ("Libre") : (r == 1 ? fr ("1 · lead") : juce::String (r) + (r == 5 ? fr (" · suiveur") : "")), true, pl.rang == r);
    for (int f = 0; f < (int) v2::Facon::nb; ++f)
        faconM.addItem (200 + f, fr (v2::nomFacon ((v2::Facon) f)), true, pl.facon == f);
    for (int f = 0; f < (int) v2::FinPhrase::nb; ++f)
        finM.addItem (300 + f, fr (v2::nomFinPhrase ((v2::FinPhrase) f)), true, pl.finPhrase == f);
    m.addSubMenu (fr ("Rang"), rangM);
    m.addSubMenu (fr ("Façon de jouer avec le lead"), faconM);
    m.addSubMenu (fr ("Fin de phrase"), finM);
    m.showMenuAsync (juce::PopupMenu::Options(), [this, inst] (int r)
    {
        v2::Pilotage p;
        if (r <= 0 || ! live.pilotage (inst, p))
            return;
        if (r >= 300) p.finPhrase = (uint8_t) (r - 300);
        else if (r >= 200) p.facon = (uint8_t) (r - 200);
        else p.rang = (uint8_t) (r - 100);
        live.piloter (inst, p);
        rafraichir();
    });
}

PanneauPreparer::PanneauPreparer (PluginProcessor& p)
    : processor (p), quand (p, "prepa_quand", juce::StringArray { "Cycle", "Mesure", "Drop", "Fondu" }, 0, false)
{
    preparerB.setButtonText (fr ("● Préparer"));
    preparerB.setClickingTogglesState (true);
    preparerB.setTooltip (fr ("Allumé : tout ce que tu touches (ici, dans le DS, les Orbiters, ou au contrôleur mappé dans Bitwig) est noté "
                              "et ne joue pas encore. Éteins-le : tout tombe d'un bloc au moment choisi dans Quand. "
                              "Mappe ce bouton (« Préparer la suite ») à une touche de ton contrôleur."));
    preparerA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "preparer", preparerB);
    addAndMakeVisible (preparerB);
    lancerB.setButtonText (fr ("Lancer"));
    lancerB.setTooltip (fr ("Fait tomber la suite préparée maintenant, sans attendre."));
    lancerB.onClick = [this] { processor.preparation().lancerTout = true; processor.armerPreparation(); };
    addAndMakeVisible (lancerB);
    garderB.setButtonText (fr ("Garder"));
    garderB.setClickingTogglesState (true);
    garderB.setTooltip (fr ("Allumé : quand la suite tombe, elle devient aussi une carte Idée (première case vide)."));
    garderA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "prepa_garder", garderB);
    addAndMakeVisible (garderB);
    raccourcisB.setButtonText (fr ("Raccourcis ▾"));
    raccourcisB.setTooltip (fr ("Préparations toutes faites (Après le drop, Breakdown, Nouveau style) et les tiennes (Mes prépas)."));
    raccourcisB.onClick = [this] { menuRaccourcis(); };
    addAndMakeVisible (raccourcisB);
    quand.setTooltip (fr ("Quand la suite tombe : Cycle = à la fin de la grille ; Mesure = à la prochaine mesure ; Drop = à l'impact "
                          "du prochain drop ; Fondu = à la mesure, en glissant sur 2 mesures."));
    addAndMakeVisible (quand);
    setTooltip (fr ("Ce qui changera. Clic sur une pastille : la retirer."));
}

PanneauPreparer::~PanneauPreparer() = default;

// 0.10 : la page peut etre dans la fenetre du bas (large) ou de droite (etroite)
bool PanneauPreparer::etroit() const noexcept { return getWidth() < 640; }
juce::Rectangle<int> PanneauPreparer::zonePastilles() const
{
    if (etroit())
        return getLocalBounds().withTrimmedTop (150);
    return getLocalBounds().withTrimmedLeft (130).withTrimmedRight (300);
}

void PanneauPreparer::resized()
{
    signature.clear(); // la place des pastilles depend de la largeur : on les recalcule
    if (etroit())
    {
        const int w = getWidth();
        preparerB.setBounds (0, 0, w / 2 - 4, 36);
        lancerB.setBounds (w / 2 + 4, 0, w - w / 2 - 4, 36);
        quand.setBounds (0, 60, w, 26);
        garderB.setBounds (0, 96, 90, metrics::row);
        raccourcisB.setBounds (98, 96, w - 98, metrics::row);
        return;
    }
    preparerB.setBounds (0, 0, 118, 40);
    lancerB.setBounds (0, 48, 118, metrics::row);
    const int x = getWidth() - 290;
    quand.setBounds (x, 16, 290, 26);
    garderB.setBounds (x, 74, 90, metrics::row);
    raccourcisB.setBounds (x + 98, 74, 192, metrics::row);
}

void PanneauPreparer::menuRaccourcis()
{
    juce::PopupMenu m, mes;
    m.addItem (1, fr ("Après le drop : +énergie, +densité, +hats (tombe à l'impact)"));
    m.addItem (2, fr ("Breakdown : on retire kick et snare, tout respire"));
    m.addItem (3, fr ("Nouveau style : le suivant"));
    const auto noms = processor.mesPreparations();
    for (int i = 0; i < noms.size(); ++i)
        mes.addItem (100 + i, noms[i]);
    if (noms.isEmpty())
        mes.addItem (99, fr ("(aucune pour l'instant)"), false);
    m.addSeparator();
    m.addSubMenu (fr ("Mes prépas"), mes);
    m.addItem (4, fr ("Garder ces pastilles dans Mes prépas…"), nbPastilles() > 0);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&raccourcisB), [this] (int r)
    {
        if (r >= 1 && r <= 3)
            processor.raccourciPrepa (r - 1);
        else if (r >= 100)
            processor.reprendrePreparation (r - 100);
        else if (r == 4)
        {
            auto* f = new juce::AlertWindow (fr ("Mes prépas"), fr ("Nom de cette préparation"), juce::MessageBoxIconType::NoIcon);
            f->addTextEditor ("nom", fr ("Ma prépa ") + juce::String (processor.mesPreparations().size() + 1));
            f->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
            f->addButton (fr ("Annuler"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
            juce::Component::SafePointer<PanneauPreparer> moi (this);
            f->enterModalState (true, juce::ModalCallbackFunction::create ([moi, f] (int ok)
            {
                if (ok == 1 && moi != nullptr)
                    moi->processor.garderPreparation (f->getTextEditorContents ("nom"));
            }), true);
        }
    });
}

void PanneauPreparer::rafraichir()
{
    auto& pr = processor.preparation();
    std::vector<Pastille> v;
    juce::String sig;
    for (int k = 0; k < pr.nombre(); ++k)
        if (pr.differe (k))
            if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (processor.idsPrepa[k])))
            {
                const auto texte = [prm] (float brut) { return prm->getText (prm->convertTo0to1 (brut), 24); };
                Pastille p;
                p.locale = k;
                p.texte = prm->getName (40) + " " + texte (pr.valeurJouee (k)) + fr (" → ") + texte (pr.valeurVoulue (k));
                p.couleur = colours::accent;
                v.push_back (p);
            }
    for (int i = 0; i < cosmo::prepa::maxDistants; ++i)
    {
        const auto inst = pr.distants[(size_t) i].instance.load();
        if (inst == 0)
            continue;
        droz::boson::Fiche f;
        char nom[droz::boson::tailleNomParam + 1] {};
        juce::String plugin = fr ("Plugin"), reglage = fr ("réglage ") + juce::String (pr.distants[(size_t) i].numero.load());
        if (processor.annuaire->lire (inst, f, pr.distants[(size_t) i].numero.load(), nom))
        {
            plugin = juce::String::fromUTF8 (f.nom, (int) strnlen (f.nom, sizeof (f.nom))).replace ("Droz ", "");
            reglage = juce::String::fromUTF8 (nom);
        }
        Pastille p;
        p.distante = i;
        p.texte = plugin + fr (" · ") + reglage + " " + juce::String (juce::roundToInt (pr.distants[(size_t) i].depart.load() * 100.0f))
                  + fr (" → ") + juce::String (juce::roundToInt (pr.distants[(size_t) i].cible.load() * 100.0f)) + " %";
        p.couleur = pal::bleu;
        v.push_back (p);
    }
    if (const int g = pr.grillePreparee.load(); g >= 0)
        v.push_back ({ fr ("Grille ") + juce::String (g + 1), -1, -1, 0, colours::text });
    if (const int i = pr.ideePreparee.load(); i >= 0)
        v.push_back ({ fr ("Idée ") + juce::String (i + 1), -1, -1, 1, colours::text });
    if (pr.regenerer.load())
        v.push_back ({ fr ("Varier : chaque piste refait sa phrase"), -1, -1, 2, colours::text });
    for (const auto& p : v)
        sig << p.texte << "|";
    sig << (int) pr.etat();
    if (sig == signature)
        return;
    signature = sig;
    pastilles = std::move (v);
    // mise en page : en ligne, a la suite
    const auto z = zonePastilles().toFloat();
    float x = z.getX(), y = z.getY() + 20.0f;
    const juce::Font f = droz::ui::body (11.0f);
    for (auto& p : pastilles)
    {
        const float w = juce::GlyphArrangement::getStringWidth (f, p.texte) + 34.0f;
        if (x + w > z.getRight() && x > z.getX())
        {
            x = z.getX();
            y += 26.0f;
        }
        p.zone = { x, y, juce::jmin (w, z.getWidth()), 21.0f };
        x += w + 6.0f;
    }
    repaint();
}

void PanneauPreparer::paint (juce::Graphics& g)
{
    const auto z = zonePastilles();
    const auto e = processor.preparation().etat();
    g.setFont (droz::ui::caps (9.5f));
    g.setColour (e == cosmo::prepa::Etat::aucun ? colours::dim : colours::accent);
    static const char* quandTxt[] = { "a la fin de la grille", "a la prochaine mesure", "a l'impact du drop", "a la mesure, en fondu" };
    const int q = juce::jlimit (0, 3, processor.preparation().quand.load());
    juce::String t;
    if (e == cosmo::prepa::Etat::capture)
        t = fr ("on prépare : ce que tu touches est noté");
    else if (e == cosmo::prepa::Etat::arme)
        t = juce::String (nbPastilles()) + fr (" changement(s) prêt(s) · tombent ") + fr (quandTxt[q]).replace ("a ", fr ("à "));
    else
        t = fr ("allume Préparer, ou un geste (Varier, Développer…), ou un raccourci");
    g.drawText (droz::ui::upper (t), z.getX(), z.getY(), z.getWidth(), 16, juce::Justification::centredLeft, true);
    g.setColour (colours::dim);
    if (etroit())
        g.drawText (droz::ui::upper (fr ("Quand")), 0, 44, 100, 14, juce::Justification::centredLeft);
    else
        g.drawText (droz::ui::upper (fr ("Quand")), getWidth() - 290, 0, 100, 14, juce::Justification::centredLeft);
    const juce::Font f = droz::ui::body (11.0f);
    g.setFont (f);
    for (const auto& p : pastilles)
    {
        if (p.zone.getBottom() > (float) z.getBottom())
            break;
        const bool armee = e == cosmo::prepa::Etat::arme;
        g.setColour (p.couleur.withAlpha (0.1f));
        g.fillRoundedRectangle (p.zone, 10.0f);
        g.setColour (p.couleur.withAlpha (armee ? 1.0f : 0.8f));
        if (armee)
        {
            juce::Path c, d;
            c.addRoundedRectangle (p.zone.reduced (0.5f), 10.0f);
            const float dash[] = { 4.0f, 3.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (d, c, dash, 2);
            g.fillPath (d);
        }
        else
            g.drawRoundedRectangle (p.zone.reduced (0.5f), 10.0f, 1.0f);
        g.drawText (p.texte, p.zone.withTrimmedLeft (10.0f).withTrimmedRight (20.0f), juce::Justification::centredLeft, true);
        g.setColour (colours::dim);
        g.drawText (fr ("×"), p.zone.withTrimmedLeft (p.zone.getWidth() - 18.0f), juce::Justification::centredLeft);
    }
}

void PanneauPreparer::mouseUp (const juce::MouseEvent& e)
{
    auto& pr = processor.preparation();
    for (const auto& p : pastilles)
        if (p.zone.contains (e.position))
        {
            if (p.locale >= 0)
                processor.retirerPastille (p.locale);
            else if (p.distante >= 0)
                pr.retirerDistant (p.distante);
            else if (p.extra == 0)
                pr.grillePreparee = -1;
            else if (p.extra == 1)
                pr.ideePreparee = -1;
            else if (p.extra == 2)
                pr.regenerer = false;
            return;
        }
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
      intensite (p, "intensite", { "1", "2", "3", "4", "5" }, 1, true),
      padEnergie (p, "densite", "energie", "Densité", "Énergie"),
      padForme (p, "complexite", "symetrie", "Complexité", "Asymétrie"),
      prises (p),
      pads (p),
      panneauJournal (p),
      panneauScenes (p),
      panneauChoisir (p),
      choixGrilles (p),
      pasGrille (p),
      vue (p),
      bandeOreille (p)
{
    setSize (W, H);
    addAndMakeVisible (bandeOreille);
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
    quantif.addItemList ({ fr ("Immédiat"), "Temps", "Mesure", "Fin de grille", "Cycle" }, 1);
    quantifA = std::make_unique<CA> (apvts, "quantification", quantif);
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
    journalB.icone = Bouton::Icone::journal; // icones des menus (24/12), comme dans Biocycles
    journalB.setTooltip (fr ("Le journal complet du live, à copier pour refaire le morceau."));
    journalB.onClick = [this] { panneauJournal.rafraichir(); panneauJournal.setVisible (! panneauJournal.isVisible()); panneauJournal.toFront (false); };
    ajouter (journalB);
    pistesB.setButtonText (fr ("Pistes"));
    pistesB.icone = Bouton::Icone::pistes;
    pistesB.setTooltip (fr ("Tout ce qui est relié à Cosmogony (ancien « Qui écoute », en bas du panneau) et les pistes du live (Boson v2) : jusqu'à 32 générateurs, chacun avec son énergie, sa densité, sa complexité, "
                            "sa symétrie, et coupe, solo, figer, régénérer. Au-delà des 8 bus."));
    pistesB.onClick = [this] {
        panneauPistes.rafraichir ((uint64_t) juce::Time::getMillisecondCounter() + 1);
        panneauPistes.setVisible (! panneauPistes.isVisible());
        panneauPistes.toFront (false);
    };
    ajouter (pistesB);
    annulerToutB.icone = Bouton::Icone::defaire;
    annulerToutB.appuiLong = [this] { menuHistorique(); };
    annulerToutB.clicDroit = [this] { menuHistorique(); };
    refaireB.icone = Bouton::Icone::refaire;
    aideB.setButtonText ({});
    aideB.icone = Bouton::Icone::aide;
    aideB.setTooltip (fr ("Aide : présente chaque zone de Cosmogony, une par une, et les raccourcis clavier (touche ?)."));
    aideB.onClick = [this] { montrerAide(); };
    ajouter (aideB);
    addChildComponent (calqueAide);
    reglagesB.icone = Bouton::Icone::engrenage;
    reglagesB.setTooltip (fr ("Réglages : taille de la fenêtre, grille seule, paramètres généraux, mix subtil des musiciens."));
    reglagesB.onClick = [this] { menuReglages(); };
    ajouter (reglagesB);
    grilleSeuleB.setTooltip (fr ("Grille seule : replie les scènes et les cadres du bas, pour ne voir que la grille évoluer. Re-clic : tout revient."));
    grilleSeuleB.onClick = [this] { basculerGrilleSeule(); };
    ajouter (grilleSeuleB);
    annulerToutB.setButtonText (fr ("Défaire"));
    annulerToutB.setTooltip (fr ("Annuler (Ctrl+Z ; appui long ou clic droit : la liste des derniers changements) : le dernier changement fait à la main (réglages, grilles, scènes, prises du looper). "
                                 "Le journal, les Galaxies et la partie en cours ne bougent pas."));
    annulerToutB.onClick = [this] { if (processor.annuler()) repaint(); };
    ajouter (annulerToutB);
    refaireB.setButtonText ("Refaire");
    refaireB.setTooltip (fr ("Refaire (Ctrl+Maj+Z ou Ctrl+Y)."));
    refaireB.onClick = [this] { if (processor.refaire()) repaint(); };
    ajouter (refaireB);
    liveB.icone = Bouton::Icone::live;
    liveB.setTooltip (fr ("Le dossier de live, commun à tous les plugins Droz : Cosmogony y range ses Galaxies et le journal. "
                          "Enregistrer, ouvrir un autre live, en créer un, l'enregistrer sous un autre nom (« Live du 9 juin »)."));
    liveB.onClick = [this] { menuLive(); };
    ajouter (liveB);

    // --- En-tete : parametres generaux ---
    tonique.addItemList ({ "Do", fr ("Do♯"), fr ("Ré"), fr ("Mi♭"), "Mi", "Fa", fr ("Fa♯"), "Sol", fr ("La♭"), "La", fr ("Si♭"), "Si" }, 1);
    tonique.setTooltip (fr ("La fondamentale de tout le live. Le changement tombe à la quantification choisie en haut."));
    toniqueA = std::make_unique<CA> (apvts, "tonique", tonique);
    ajouter (tonique);
    generauxOuverts = processor.generauxOuverts.load();
    grilleSeule = processor.grilleSeule.load();
    replierB.setButtonText (generauxOuverts ? fr ("▾") : fr ("▸"));
    replierB.setTooltip (fr ("Replier ou déplier les paramètres généraux. Replié : une ligne qui résume tout, et la grille vivante prend la place."));
    replierB.onClick = [this] { basculerGeneraux(); };
    ajouter (replierB);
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
    tempoS.onValueChange = [this] { repaint (zoneEntete()); };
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
    for (int m = 0; m < cosmo::clave::nbModeles; ++m)
        claveMorceau.addItem (fr (cosmo::clave::modeles[m].nom), m + 1);
    claveMorceau.setTooltip (fr ("La clave du morceau : la phrase d'accents que tout le live suit. « Suivre le DS » : c'est le Drum Sequencer "
                                 "qui la donne. Un modèle : Cosmogony l'impose au DS, à Orbiter et aux autres. Une scène la garde."));
    claveMorceauA = std::make_unique<CA> (apvts, "clave_morceau", claveMorceau);
    ajouter (claveMorceau);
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
    {
        // 0.7 : Arc = un seul menu ; id = 1 (off) ou 2 + longueur * 4 + forme
        static const char* formes[] = { "Montée", "Montée 2e moitié", "Vague", "Montée puis chute" };
        static const char* longueurs[] = { "8", "16", "32" };
        arcChoix.addItem (fr ("Arc off"), 1);
        for (int l = 0; l < 3; ++l)
        {
            arcChoix.addSectionHeading (fr ("Sur ") + longueurs[l] + fr (" mesures"));
            for (int f = 0; f < 4; ++f)
                arcChoix.addItem (fr (formes[f]) + fr (" · ") + longueurs[l], 2 + l * 4 + f);
        }
        arcChoix.setTooltip (fr ("L'arc : énergie et densité montent et descendent mesure par mesure pour tout le live. Off, ou une forme sur "
                                 "8, 16 ou 32 mesures. Ce que l'arc bouge (énergie seule ou aussi la forme) : engrenage."));
        arcChoix.onChange = [this]
        {
            const int id = arcChoix.getSelectedId();
            const auto poser = [this] (const char* pid, int v)
            {
                if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (pid)))
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v));
            };
            if (id <= 1)
                poser ("arc", 0);
            else
            {
                poser ("arc", 1 + (id - 2) / 4);
                poser ("arc_forme", (id - 2) % 4);
            }
        };
        ajouter (arcChoix);
        synchroArc();
    }
    arcCibleBox.addItemList ({ fr ("Bouge : énergie"), fr ("Bouge : énergie + forme") }, 1);
    arcCibleBox.setTooltip (fr ("Ce que l'arc bouge : seulement le geste Énergie, ou aussi le geste Forme (plus complexe et moins carré en montant)."));
    arcCibleA = std::make_unique<CA> (apvts, "arc_cible", arcCibleBox);
    ajouter (arcCibleBox);
    dropB.setTooltip (fr ("Lance un drop : la montée part à la prochaine mesure, puis la respiration et l'impact (Nova). Note MIDI 53 (canal des commandes), un second appui annule ; touche D. "
                          "Le bouton le montre : il clignote quand le drop attend la mesure, se remplit pendant la montée, s'éteint "
                          "à la respiration et éclate à l'impact (le même que dans le Drum Sequencer)."));
    dropB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::drop }); };
    ajouter (dropB);
    annulerB.setButtonText ("Annuler");
    annulerB.setTooltip (fr ("Annule le drop avant l'impact. Note MIDI 62 ou second appui sur 53 ; touche Échap."));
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
    tableBus.regler = [this] (int b, bool v, float x) { envoyerBus (b, v, x); };
    vue.clicMusicien = [this] (uint64_t inst)
    {
        const int n = processor.musiciensVus (vuesMusiciens);
        for (int i = 0; i < n; ++i)
        {
            const auto& v = vuesMusiciens[(size_t) i];
            if (v.instance != inst)
                continue;
            static const char* notes[] = { "do", "do#", "ré", "mib", "mi", "fa", "fa#", "sol", "sol#", "la", "sib", "si" };
            juce::PopupMenu m;
            m.addSectionHeader (juce::String::fromUTF8 (v.nom, (int) strnlen (v.nom, sizeof (v.nom))));
            const auto info = [&m] (const juce::String& t) { m.addItem (t, false, false, [] {}); };
            juce::String ton = fr ("pas encore assez entendu");
            if (v.m.certitudeChroma > 0.3f)
            {
                const auto t = droz::boson::ecoute::tonaliteDe (v.m.chroma);
                ton = fr (notes[t.tonique]) + (t.mineur ? fr (" mineur") : fr (" majeur"));
            }
            info (fr ("Tonalité entendue : ") + ton);
            info (fr ("Énergie : ") + juce::String (juce::roundToInt (v.m.energie * 100.0f)) + " %" + (v.m.silence ? fr (" (silence)") : fr ("")));
            info (fr ("Densité : ") + juce::String (v.m.attaquesParTemps, 1) + fr (" attaques par temps"));
            info (fr ("Placement : ") + (v.m.placementMs >= 0.0f ? "+" : "") + juce::String (juce::roundToInt (v.m.placementMs)) + fr (" ms (+ = en retard)"));
            info (fr ("Jeu : ") + fr (droz::boson::ecoute::nomJeu (v.m.jeu == droz::boson::ecoute::Jeu::autoDetecte ? v.m.jeuDeduit : v.m.jeu)));
            m.addSeparator();
            const bool exclu = processor.musicienExclu (inst);
            m.addItem (fr ("Compter dans les propositions et le mix"), true, ! exclu, [this, inst, exclu] { processor.exclureMusicien (inst, ! exclu); });
            m.showMenuAsync (juce::PopupMenu::Options().withMousePosition());
            return;
        }
    };
    tableBus.setTooltip (fr ("Les 8 bus. Numéro : mode Entrer sur ce bus (orange, il est visé par les plugins qui écoutent ; re-clic = tout le live). "
                             "Barre : glisser = le bus se verrouille à cette énergie ; double-clic = il rejoint le live. Pâle : il suit le live. "
                             "Densité, complexité, symétrie par piste : panneau Pistes."));
    addAndMakeVisible (tableBus);
    tableBus.toBack();
    ajouter (entrer);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        auto& v = verrous[(size_t) b];
        v.setTooltip (fr ("Verrou du bus ") + juce::String (b + 1) + " (" + fr (nomsBus[b])
                      + fr (") : fermé, ce bus garde ses propres réglages et ne suit plus le live ni les drops."));
        v.setToggleState (processor.busVerrou[(size_t) b].load(), juce::dontSendNotification);
        v.onClick = [this, b] { envoyerBus (b, verrous[(size_t) b].getToggleState(), -1.0f); }; // garde l'etat actuel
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
        // 0.7 : chaque FX porte le nom de ce qu'il fait (par defaut, les actions d'usine du Drum Sequencer), renommable au clic droit
        static const char* defauts[] = { "Frz", "1/2", "x2", "-KS", "-Hat", "-Prc", "FX7", "FX8" };
        static const char* longs[] = { "Freeze", "Half-time", "Double-time", "Coupe kick + snare", "Coupe hats", "Coupe percus", "libre", "libre" };
        const auto nom = i < processor.nomsEffets.size() && processor.nomsEffets[i].isNotEmpty() ? processor.nomsEffets[i] : fr (defauts[i]);
        b.setButtonText (nom);
        b.setClickingTogglesState (true);
        b.setTooltip (fr ("FX") + juce::String (i + 1) + fr (" · ") + fr (longs[i]) + fr (" dans le Drum Sequencer (réglable dans son ⚙). Un interrupteur commun, "
                      "que chaque plugin qui écoute relie à ce qu'il veut. Gardé dans les scènes. Clic droit : renommer. TouchOSC : /cosmo/effet/")
                      + juce::String (i + 1) + ".");
        b.clicDroit = [this, i]
        {
            demanderNom (fr ("Nom court du FX") + juce::String (i + 1), effets[(size_t) i].getButtonText(), [this, i] (juce::String n)
            {
                while (processor.nomsEffets.size() < droz::boson::nbEffets)
                    processor.nomsEffets.add ({});
                processor.nomsEffets.set (i, n.trim().substring (0, 5));
                effets[(size_t) i].setButtonText (n.trim().isEmpty() ? "FX" + juce::String (i + 1) : n.trim().substring (0, 5));
            });
        };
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
    filtresB.setTooltip (fr ("Filtrer la liste (un plugin, un type de réglage) et choisir le canal MIDI des prises MIDI."));
    filtresB.onClick = [this] { menuFiltres(); };
    ajouter (filtresB);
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
    pads.menu = [this] (int i)
    {
        const auto snaps = processor.snapshots();
        const auto& s = snaps[(size_t) i];
        juce::PopupMenu m;
        m.addSectionHeader (fr ("Scène ") + juce::String (i + 1));
        m.addItem (fr ("Garder ici (remplace)"), [this, i] { clicSnapshot (i, true); });
        if (s.plein)
        {
            m.addItem (fr ("Renommer…"), [this, i]
            {
                const auto sn = processor.snapshots();
                demanderNom (fr ("Renommer l'idée"), juce::String::fromUTF8 (sn[(size_t) i].partie.nom), [this, i] (juce::String nom)
                { processor.renommerIdee (i, nom); });
            });
            m.addItem (fr ("Préparer cette idée (tombe avec la suite)"), [this, i]
            {
                processor.commencerPreparation();
                processor.preparation().ideePreparee = i;
            });
            const auto regler = [this, i] (bool t, int f, bool pa)
            { processor.envoyer ({ PluginProcessor::Ordre::optionsSnapshot, (int8_t) i, (int8_t) ((t ? 1 : 0) | (pa ? 2 : 0)), (uint8_t) f }); };
            const bool t = s.avecTonalite, pa = s.avecPartie;
            const int f = s.fondu;
            m.addSeparator();
            m.addItem (fr ("♪ Avec tonalité"), true, t, [regler, t, f, pa] { regler (! t, f, pa); });
            m.addItem (fr ("P Avec partie"), true, pa, [regler, t, f, pa] { regler (t, f, ! pa); });
            juce::PopupMenu fm;
            for (int mm : { 0, 1, 2, 4, 8 })
                fm.addItem (mm == 0 ? fr ("Bascule nette") : fr ("Glisse ") + juce::String (mm) + (mm > 1 ? fr (" mesures") : fr (" mesure")),
                            true, f == mm, [regler, t, mm, pa] { regler (t, mm, pa); });
            m.addSubMenu (fr ("~ Arrivée"), fm);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withMousePosition());
    };
    ajouter (pads);
    fondu.addItemList ({ "Bascule nette", "Glisse 1 mesure", "Glisse 2 mesures", "Glisse 4 mesures", "Glisse 8 mesures" }, 1);
    fondu.setSelectedId (1, juce::dontSendNotification);
    fondu.setTooltip (fr ("Comment les prochaines scènes gardées arrivent : d'un coup, ou en glissant sur quelques mesures."));
    pads.setTooltip (fr ("Les 16 scènes de la Galaxy. Clic : rappeler (à la quantification) ou garder si vide. Maj+clic : garder ici. "
                         "Clic droit : options de la scène (♪ avec tonalité, P avec partie, ~ arrivée en glissant)."));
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
    lancerPartie.setTooltip (fr ("La nouvelle partie tombe à la quantification, ou sur l'impact si un drop est en cours. OSC : /cosmo/partie i (0-7). "
                                 "Maj+clic : donne seulement ce nom à la partie en cours, tout de suite (OSC : /cosmo/partie/nom s). "
                                 "Le déroulé de toutes les parties est dans le Journal."));
    lancerPartie.onClick = [this]
    {
        processor.poserNomPartie (nomPartie.getText());
        if (juce::ModifierKeys::currentModifiers.isShiftDown())
            processor.envoyer ({ PluginProcessor::Ordre::renommerPartie });
        else
            processor.envoyer ({ PluginProcessor::Ordre::armerPartie, (int8_t) juce::jmax (0, typePartie.getSelectedItemIndex()) });
    };
    ajouter (lancerPartie);

    // --- Grille vivante ---
    choixGrilles.setTooltip (fr ("Les 8 grilles. Clic : elle jouera à la fin de la grille en cours (ou tout de suite si la grille en cours est vide, transport arrêté)."));
    ajouter (choixGrilles);
    pasGrille.setTooltip (fr ("La grille qui joue, une case par mesure. Un accord de 2 mesures est un seul bloc (tenu) ; rejoué à chaque mesure, il fait deux blocs. "
                              "Clic sur une case : accord, tenu, rejouer, vide, diviser la mesure en 2, 3 ou 4, insérer ou supprimer une mesure. Clic sur + : une mesure de plus. Molette : défiler."));
    ajouter (pasGrille);
    vue.setTooltip (fr ("Ce qui se joue maintenant : accords, parties et drops (Nova), les notes des Orbiters, la batterie du Drum Sequencer "
                        "(K, S, HH, percus), les courbes (énergie, densité, complexité, symétrie), les boucles du looper et les musiciens. "
                        "Le trait orange : maintenant. Molette : 4, 8 ou 16 mesures. Clic sur le nom d'un Orbiter : la ligne Notes se cale sur lui. "
                        "Clic sur le nom d'une ligne : la replier ou la déplier."));
    ajouter (vue);
    saisieB.setButtonText ("Saisie clavier");
    saisieB.icone = Bouton::Icone::clavier;
    saisieB.clicDroit = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader (fr ("Durée des accords saisis ou générés"));
        for (int i = 0; i < dureeSaisie.getNumItems(); ++i)
            m.addItem (dureeSaisie.getItemText (i), true, dureeSaisie.getSelectedItemIndex() == i,
                       [this, i] { dureeSaisie.setSelectedItemIndex (i, juce::sendNotificationSync); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&saisieB));
    };
    saisieB.setClickingTogglesState (true);
    saisieB.setToggleState (processor.saisieClavier.load(), juce::dontSendNotification);
    saisieB.setTooltip (fr ("Saisie clavier (clic droit : durée des accords). Allumé : joue un accord (ou une seule note) sur ton clavier, au relâché il s'ajoute à la grille, en degrés. "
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
    choixGrilles.menuGrille = [this] (int i)
    {
        juce::PopupMenu m;
        m.addSectionHeader (fr ("Grille ") + juce::String (i + 1));
        m.addItem (fr ("Jouer cette grille"), [this, i] { processor.envoyer ({ PluginProcessor::Ordre::armerGrille, (int8_t) i }); });
        m.addItem (fr ("Sortie MIDI des accords (canal 16)"), true, processor.sortieAccords.load(), [this]
        {
            processor.sortieAccords = ! processor.sortieAccords.load();
            sortieB.setToggleState (processor.sortieAccords.load(), juce::dontSendNotification);
        });
        m.addSeparator();
        m.addItem (fr ("Effacer la grille qui joue"), [this] { effacerGrilleB.triggerClick(); });
        m.showMenuAsync (juce::PopupMenu::Options().withMousePosition());
    };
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
    genererB.icone = Bouton::Icone::de; // logos communs Droz (24/12) : de = hasard
    genererB.texteOff = genererB.bordOff = colours::accent;
    genererB.setTooltip (fr ("Le moteur de Compost (de Fx) compose une grille au style du live (paramètres généraux : Compost, sinon Style live), dans la gamme de Cosmogony, et la met "
                             "dans la grille qui joue. Rappuyer = une autre (nouvelle graine)."));
    genererB.onClick = [this] { generer(); };
    ajouter (genererB);
    choisirB.setButtonText (fr ("Bibliothèque")); // 24/12 : un seul mot partout, avec le meme logo
    choisirB.icone = Bouton::Icone::bibliotheque; // logos communs Droz (24/12) : bibliotheque = choisir
    choisirB.setTooltip (fr ("La bibliothèque de progressions du style, comme dans Compost : de la plus commune à la plus rare, avec "
                             "leurs familles (cadences, andalouse, axe I V vi IV...). Filtre par famille ou par accords, clic : dans la grille qui joue."));
    choisirB.onClick = [this]
    {
        panneauChoisir.ouvrir (styleGrille(), processor.modeEntendu.load(), nbAccordsVoulus(),
                               quatreSonsB.getToggleState(), processor.dureeSaisie.load());
        panneauChoisir.setVisible (true);
        panneauChoisir.toFront (true);
    };
    ajouter (choisirB);
    nbMesures.addItemList ({ "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 1);
    nbMesures.setSelectedId (3, juce::dontSendNotification);
    nbMesures.setTooltip (fr ("Longueur de la grille générée ou choisie, en mesures. Le nombre d'accords suit la durée d'un accord "
                              "(menu « accords de ... » : 4 mesures en accords d'une mesure = 4 accords)."));
    ajouter (nbMesures);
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
        "à la souris, choisie dans la bibliothèque du style ou générée par le moteur de Compost). En dessous, tout ce qui se joue maintenant, "
        "sur 8 mesures, dont toutes les notes des Orbiters qui écoutent (une couleur par Orbiter).",
        "Scènes : une case = une scène. En bas, la partie à lancer (type et nom) ; le déroulé des parties est dans le Journal. La garder range l'état de Cosmogony (énergie, verrous, jeu à la main, en option tonalité et partie) "
        "et demande à chaque plugin qui écoute de ranger le sien dans la même case. La rappeler fait tout basculer ensemble. 16 scènes par Galaxy.",
        "Jeu à la main, comme dans le Drum Sequencer : pad Énergie (densité → / énergie ↑) et pad Forme (complexité → / asymétrie ↑) pour "
        "tout le live. L'arc les fait monter et descendre mesure par mesure (8, 16 ou 32 mesures, origine : mesure 1 du morceau) ; le Drum "
        "Sequencer, Biocycles et Orbiter suivent ce même arc. En bas, le drop (montée, respiration, impact Nova) : le bouton Drop "
        "s'anime comme celui du Drum Sequencer. Ctrl+Z annule le dernier changement fait à la main.",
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
    panneauScenes.fermer = [this] { panneauScenes.setVisible (false); };
    addChildComponent (panneauScenes);
    scenesB.setButtonText ("Grille");
    scenesB.setTooltip (fr ("La grille des scènes : les mémoires de chaque plugin qui écoute, case par case, dans la Galaxy courante. "
                            "Clic sur une case : la scène part partout."));
    scenesB.onClick = [this] { rafraichirScenes(); panneauScenes.setVisible (! panneauScenes.isVisible()); panneauScenes.toFront (false); };
    ajouter (scenesB);
    panneauPistes.fermer = [this] { panneauPistes.setVisible (false); };
    panneauPistes.action = [this] (const juce::String& t) { processor.noterAction (t); };
    addChildComponent (panneauPistes);
    panneauChoisir.fermer = [this] { panneauChoisir.setVisible (false); };
    panneauChoisir.choisir = [this] (const cosmo::compostlien::Proposition& pr)
    {
        auto gs = processor.grilles();
        auto& gr = gs[(size_t) juce::jlimit (0, cosmo::nbGrilles - 1, processor.grilleVue.load())];
        gr = cosmo::Grille {};
        for (const auto& a : pr.accords)
            if (gr.nb < cosmo::maxPasGrille)
                gr.pas[(size_t) gr.nb++] = a;
        processor.poserGrilles (gs);
        juce::StringArray noms;
        for (const auto& c : pr.chiffrages)
            noms.add (juce::String::fromUTF8 (c.c_str()));
        messageCompost = fr ("Choisie : ") + noms.joinIntoString (" ");
        processor.noterAction (fr ("Choisir · grille ") + juce::String (processor.grilleVue.load() + 1) + fr (" : ") + noms.joinIntoString (" "));
        repaint();
    };
    addChildComponent (panneauChoisir);

    // 0.8 : Idees, gestes, Avant, la Main (paires de pads), Qui mene, Preparer la suite et les onglets du bas
    garderIdeeB.setButtonText (fr ("Garder"));
    garderIdeeB.setTooltip (fr ("Range ce qui joue (grille, jeu, pads, rangs des pistes) dans la première carte Idée vide."));
    garderIdeeB.onClick = [this]
    {
        const auto sn = processor.snapshots();
        for (int i = 0; i < cosmo::nbSnapshots; ++i)
            if (! sn[(size_t) i].plein)
            {
                clicSnapshot (i, true);
                return;
            }
    };
    ajouter (garderIdeeB);
    const std::pair<Bouton*, const char*> gestes[] = {
        { &varierB, "Varier" }, { &developperB, "Développer ↗" }, { &contrasterB, "Contraster ⇄" }, { &depouillerB, "Dépouiller ↘" } };
    const char* aidesGestes[] = {
        "Varier : la même idée, autrement. Chaque piste refait sa phrase, la forme bouge un peu.",
        "Développer : un cran plus haut (énergie, densité, complexité, registre).",
        "Contraster : l'idée B. Une autre grille si tu en as une, énergie et symétrie opposées, autre clave.",
        "Dépouiller : l'essentiel seulement, pour un breakdown (moins dense, moins d'énergie, le lead seul)." };
    for (int k = 0; k < 4; ++k)
    {
        gestes[k].first->setButtonText (fr (gestes[k].second));
        gestes[k].first->setTooltip (fr (aidesGestes[k]) + fr (" Le geste remplit Préparer la suite et tombe au moment choisi dans Quand."));
        gestes[k].first->onClick = [this, k] { processor.gesteDeveloppement (k); };
        ajouter (*gestes[k].first);
    }
    varierB.icone = Bouton::Icone::de; // 24/12 : le de, comme RND / Varier dans le DS et Orbiter
    varierB.setColour (juce::TextButton::buttonColourId, colours::accent);
    varierB.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff111111));
    avantV.setTooltip (fr ("Avant : les 8 dernières suites tombées (énergie, densité, complexité, symétrie). Clic : y revenir (au moment choisi dans Quand)."));
    ajouter (avantV);
    rangs.setTooltip (fr ("Qui mène dans cette idée. Clic sur le rang : libre, 1 (lead) … 5 (suiveur). Clic sur la ligne : façon de jouer avec le lead "
                          "et fin de phrase. L'idée gardée retient les rangs."));
    ajouter (rangs);
    ajouter (preparer);
    {
        const juce::StringArray pages { "Jeu", fr ("Préparer la suite"), fr ("Bus"), fr ("Looper"), fr ("Mémoires") };
        const juce::StringArray aides {
            fr ("Jeu : deux pads XY au choix, DROP (touche D), Annuler (Échap), montée, respiration, intensité, effets, et qui mène."),
            fr ("Préparer la suite : ce que tu touches est noté, puis tombe d'un bloc au moment choisi (cycle, mesure, drop, fondu)."),
            fr ("Bus : énergie et cadenas des 8 bus, mode Entrer."),
            fr ("Looper : Rec, puis tout ce que tu touches devient une prise qui boucle."),
            fr ("Mémoires : les 16 idées de la Galaxy : clic = la jouer au moment choisi, Garder = ranger ce qui joue, clic droit = renommer, préparer… Avant : les 8 dernières suites.") };
        for (auto* e : { &enteteBas, &enteteDroite })
        {
            e->setPages (pages, aides);
            e->setTooltip (fr ("Choisis la page de cette fenêtre (une page choisie ici quitte l'autre fenêtre). Le chevron replie la fenêtre."));
            ajouter (*e);
        }
        dispo.bas = pageIdees;
        dispo.droite = pageMain;
        dispo.lire (processor.disposition(), nbPages);
        // 24/12 (Zomban) : un petit dessin anime devant chaque onglet, comme les tiroirs de Biocycles
        for (auto* e : { &enteteBas, &enteteDroite })
            e->dessinerIcone = [] (juce::Graphics& g, juce::Rectangle<float> z, int page, juce::Colour encre, double t)
            {
                static const droz::ui::Page dessins[] = { droz::ui::Page::jeu, droz::ui::Page::preparer, droz::ui::Page::bus,
                                                          droz::ui::Page::looper, droz::ui::Page::memoires };
                if (page >= 0 && page < (int) std::size (dessins))
                    droz::ui::dessinerPage (g, z, dessins[page], encre, t);
            };
        enteteBas.onChoix = [this] (int p) { dispo.choisir (false, p); dispo.replier (false, false); appliquerDisposition(); };
        enteteDroite.onChoix = [this] (int p) { dispo.choisir (true, p); dispo.replier (true, false); appliquerDisposition(); };
        enteteBas.onReplie = [this] (bool r) { dispo.replier (false, r); appliquerDisposition(); };
        enteteDroite.onReplie = [this] (bool r) { dispo.replier (true, r); appliquerDisposition(); };
    }
    generateursB.setButtonText (fr ("Générateurs ▾"));
    generateursB.setTooltip (fr ("Les grands réglages de chaque générateur (Drum Sequencer, Orbiter…) : style, clave, énergie, vie… "
                                 "Les changer ici ou dans le générateur, c'est pareil : chacun lit l'autre."));
    generateursB.onClick = [this] { menuGenerateurs(); };
    ajouter (generateursB);
    for (auto* c : { &choixPadA, &choixPadB })
    {
        c->addItemList ({ fr ("Jeu"), fr ("Forme"), fr ("Lumière"), fr ("Conduite"), fr ("Groove"), fr ("Batterie"), fr ("Tension") }, 1);
        c->setTooltip (fr ("Ce que règle ce pad. Jeu : densité / énergie ; Forme : complexité / asymétrie ; Lumière : registre / brillance ; "
                           "Conduite : lead seul → groupe / unisson → dialogue ; Groove : swing / humain ; Batterie : hats et percs / kick et snare ; "
                           "Tension : dissonance / mouvement harmonique."));
        ajouter (*c);
    }
    choixPadA.onChange = [this] { choisirPad (0, choixPadA.getSelectedItemIndex()); };
    choixPadB.onChange = [this] { choisirPad (1, choixPadB.getSelectedItemIndex()); };
    choixPadA.setSelectedItemIndex (juce::jlimit (0, 6, processor.paireA.load()), juce::sendNotificationSync);
    choixPadB.setSelectedItemIndex (juce::jlimit (0, 6, processor.paireB.load()), juce::sendNotificationSync);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    resized(); // en-tete replie : cacher ses controles (setSize en tete du constructeur est passe avant eux)
    timerCallback();
    setWantsKeyboardFocus (true);
    addMouseListener (this, true);
    startTimerHz (20);
}

void Contenu::generer()
{
    const int style = styleGrille();
    const int modeJoue = processor.modeEntendu.load();
    const int nb = nbAccordsVoulus();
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
            processor.noterAction (fr ("Générer · grille ") + juce::String (grille + 1) + fr (", ") + messageCompost);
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
    if (pleine && ! garder && processor.preparation().etat() == cosmo::prepa::Etat::capture)
    {
        processor.preparation().ideePreparee = i; // 0.8 : on prepare : l'idee tombera avec la suite
        return;
    }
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
        // 0.7.2 (bug Zomban) : la fenetre restait affichee apres OK / Annuler. On la cache tout de suite, puis on la
        // detruit hors de son propre rappel.
        f->setVisible (false);
        if (r == 1 && n.isNotEmpty())
            suite (n);
        remplirGalaxies();
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<Contenu> (this), f] {
            if (sp != nullptr && sp->fenetreNom.get() == f)
                sp->fenetreNom.reset();
        });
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
    presetsDroz.ouvrir (*this, cosmo_presets::client (processor, [moi] (const juce::String& m) {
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
            m.addItem (++n, nomEcouteur (x) + "   v" + juce::String (x.majeur) + "." + juce::String (x.mineur) + "."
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
    const bool etaitLibre = ! processor.busVerrou[(size_t) b].load();
    if (etaitLibre)
    {
        // le bus suivait le live : il garde ce qu'il jouait, seul le reglage touche change
        processor.densiteBus[(size_t) b] = processor.densiteEntendue.load();
        processor.complexiteBus[(size_t) b] = processor.complexiteEntendue.load();
        processor.symetrieBus[(size_t) b] = processor.symetrieEntendue.load();
    }
    switch (quoi)
    {
        case 1: processor.densiteBus[(size_t) b] = valeur; break;
        case 2: processor.complexiteBus[(size_t) b] = valeur; break;
        case 3: processor.symetrieBus[(size_t) b] = valeur; break;
        default: break;
    }
    // toucher un reglage du bus le verrouille (son energie garde sa valeur, ou prend la nouvelle)
    envoyerBus (b, true, quoi == 0 ? valeur : (etaitLibre ? processor.energieEntendue.load() : processor.busValeur[(size_t) b].load()));
}

void Contenu::timerCallback()
{
    if (! grilleSeule)
        for (auto* e : { &enteteBas, &enteteDroite })
        {
            e->temps += 1.0 / 20.0; // la minuterie tourne a 20 Hz
            e->repaint();
        }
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
        vue.voix.clear();
        for (const auto& x : presences.liste)
            if (x.vuMs != 0)
            {
                const auto nom = nomEcouteur (x);
                noms.add (nom);
                if (x.source == droz::boson::Source::orbiter)
                    vue.voix.push_back ({ (uint32_t) (x.instance & 0xffffffu), nom });
            }
        texteEcoutent = noms.joinIntoString (", ");
        panneauPistes.relies.clearQuick();
        for (const auto& x : presences.liste)
            if (x.vuMs != 0)
                panneauPistes.relies.add (nomEcouteur (x) + " v" + juce::String (x.majeur) + "." + juce::String (x.mineur) + "." + juce::String (x.correctif));
        vue.ecoutent = noms;
        ecoutentB.setButtonText (fr ("Qui écoute · ") + juce::String (n));
        // Boson v2 : pistes du live (deux fois par seconde)
        if ((tickPistes++ % 10) == 0)
        {
            const int np = panneauPistes.rafraichir (ms + 1);
            pistesB.setButtonText (fr ("Pistes · ") + juce::String (juce::jmax (np, n)));
        }
        const bool mene = processor.actif.load() && processor.meneur.load();
        voyant.setRelie (mene, mene ? (n > 0 ? fr ("écoutent : ") + texteEcoutent : fr ("personne n'écoute encore")) : juce::String());
    }
    vue.noterMusiciens (processor.positionVue.load(), vuesMusiciens, processor.musiciensVus (vuesMusiciens));
    if (tickPistes % 5 == 0)
    {
        synchroArc();
        bandeOreille.rafraichir();
        bool voir = processor.musiciensActifs.load() > 0;
        for (const auto& pv : processor.propositionVue)
            voir = voir || pv.load() != cosmo::Musiciens::aucune;
        for (int i = 0, n = processor.musiciensVus (vuesMusiciens); i < n && ! voir; ++i)
            voir = true;
        if (voir != bandeVisible)
        {
            bandeVisible = voir;
            resized();
        }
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

    {
        // bouton Drop anime (commun avec le Drum Sequencer)
        const int phase = processor.phaseDrop.load();
        float prog = 0.0f;
        if (phase == 1)
        {
            const double debut = processor.debutMonteeVue.load(), impact = processor.mesureImpactVue.load();
            if (impact > debut)
                prog = (float) ((processor.positionVue.load() - debut) / (impact - debut));
        }
        dropB.setEtat (phase, prog, processor.dropArmeVue.load());
    }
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
    // 0.8 : ce qui joue vraiment, pour la paire choisie de chaque pad
    for (int k = 0; k < 2; ++k)
    {
        auto& pad = k == 0 ? padEnergie : padForme;
        const int paire = (k == 0 ? processor.paireA : processor.paireB).load();
        float ex = -1.0f, ey = -1.0f;
        switch (paire)
        {
            case 0: ex = processor.densiteEntendue.load(); ey = processor.energieEntendue.load(); break;
            case 1: ex = processor.complexiteEntendue.load(); ey = processor.symetrieEntendue.load(); break;
            case 4: ex = processor.swingEntendu.load(); ey = processor.humainEntendu.load(); break;
            default:
            {
                const int b = paire == 2 ? 0 : (paire == 3 ? 2 : (paire == 5 ? 6 : 4));
                ex = processor.conduiteEntendue[b].load();
                ey = processor.conduiteEntendue[b + 1].load();
            }
        }
        pad.entenduX = ex;
        pad.entenduY = ey;
        pad.repaint();
    }
    preparer.rafraichir();
    avantV.repaint();
    if (++tickRangs % 10 == 0)
        rangs.rafraichir();
    // Ctrl+Z : l'historique suit l'etat toutes les 0.3 s
    if (tiquesHistorique % 6 == 0)
        processor.suivreHistorique();
    annulerToutB.setEnabled (processor.peutAnnuler());
    refaireB.setEnabled (processor.peutRefaire());
    if (const auto v = processor.versionActions.load(); v != versionActionsVue)
    {
        versionActionsVue = v;
        if (panneauJournal.isVisible())
            panneauJournal.rafraichir();
    }
    if (const auto v = processor.versionJournalVue.load(); v != versionJournalVue)
    {
        versionJournalVue = v;
        if (panneauJournal.isVisible())
            panneauJournal.rafraichir();
        if (panneauScenes.isVisible())
            rafraichirScenes();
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
    repaint (zoneEntete());
    repaint (zoneMain());
    repaint (zoneBas());
    repaint (0, H - metrics::footer, W, metrics::footer);
}

void Contenu::menuFiltres()
{
    const auto depuis = [] (juce::ComboBox& box)
    {
        juce::PopupMenu sm;
        for (int i = 0; i < box.getNumItems(); ++i)
            sm.addItem (box.getItemText (i), true, box.getSelectedItemIndex() == i,
                        [&box, i] { box.setSelectedItemIndex (i, juce::sendNotificationSync); });
        return sm;
    };
    juce::PopupMenu m;
    m.addSubMenu (fr ("Plugin"), depuis (filtrePlugin));
    m.addSubMenu (fr ("Type de réglage"), depuis (filtreType));
    m.addSubMenu (fr ("Canal MIDI des prises MIDI"), depuis (canalLooper));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&filtresB), [this] (int) { resized(); });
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
    const int c = k.getKeyCode();
    if (calqueAide.isVisible() && c == juce::KeyPress::escapeKey)
    {
        calqueAide.setVisible (false);
        return true;
    }
    if (! m.isCommandDown())
    {
        // 0.7 : raccourcis de jeu (D et pas Espace : Espace reste a l'hote, lecture / arret)
        if (c == 'D' || c == 'd') { processor.envoyer ({ PluginProcessor::Ordre::drop }); return true; }
        if (c == juce::KeyPress::escapeKey) { processor.envoyer ({ PluginProcessor::Ordre::annulerDrop }); return true; }
        if (c >= '1' && c <= '8') { processor.envoyer ({ PluginProcessor::Ordre::armerGrille, (int8_t) (c - '1') }); return true; }
        if (k.getTextCharacter() == '?') { montrerAide(); return true; }
        for (int f = 0; f < 12; ++f)
            if (c == juce::KeyPress::F1Key + f)
            {
                const int i = m.isShiftDown() ? 12 + f : f;
                if (i < cosmo::nbSnapshots)
                    clicSnapshot (i, false);
                return true;
            }
        return false;
    }
    if (c == 'g' || c == 'G')
    {
        basculerGrilleSeule();
        return true;
    }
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

juce::Rectangle<int> Contenu::zoneEntete() const { return { 16, 92, 1248, generauxOuverts ? 92 : 28 }; }
// 0.10 (Zomban 24/12) : une fenetre a droite et une en bas, chacune montre la page qu'on choisit (Idees, La main,
// Preparer la suite, Bus, Looper), et chacune se replie. Au-dessus de la fenetre du bas : gestes puis grille vivante.
constexpr int hautBas = 168, largeurMain = 316;
// Regle commune DS / Cosmogony / Orbiter (validee avec Zomban 24/12) : la fenetre du bas prend toute la largeur ;
// celle de droite va du haut de la zone de travail jusqu'a 8 px au-dessus de celle du bas. Repliees : bande de 24 px
// en bas, de 28 px a droite, et la zone de travail prend la place.
juce::Rectangle<int> Contenu::zoneBas() const
{
    const int h = dispo.basReplie ? droz::ui::EnteteOnglets::hauteur : hautBas;
    return { 16, H - metrics::footer - 6 - h, 1248, h }; // au-dessus du pied de page
}
juce::Rectangle<int> Contenu::zoneDroite() const
{
    const int y = zoneEntete().getBottom() + 8;
    const int w = dispo.droiteReplie ? droz::ui::EnteteOnglets::largeurRepliee : largeurMain;
    return { 1264 - w, y, w, zoneBas().getY() - 8 - y };
}
juce::Rectangle<int> Contenu::zonePage (int page) const
{
    if (dispo.bas == page && ! dispo.basReplie)
        return zoneBas().withTrimmedTop (droz::ui::EnteteOnglets::hauteur + 10).reduced (12, 0).withTrimmedBottom (8);
    if (dispo.droite == page && ! dispo.droiteReplie)
        return zoneDroite().withTrimmedTop (droz::ui::EnteteOnglets::hauteur + 10).reduced (12, 0).withTrimmedBottom (8);
    return {};
}
juce::Rectangle<int> Contenu::zoneIdees() const { return zonePage (pageIdees); }
juce::Rectangle<int> Contenu::zoneGestes() const { return { 16, zoneEntete().getBottom() + 8, zoneDroite().getX() - 12 - 16, 32 }; }
juce::Rectangle<int> Contenu::zoneMain() const { return zonePage (pageMain); }
juce::Rectangle<int> Contenu::zoneGrille() const
{
    if (grilleSeule)
    {
        const int y = zoneEntete().getBottom() + 12;
        return { 16, y, 1248, H - metrics::footer - 6 - y };
    }
    const int y = zoneGestes().getBottom() + 8;
    return { 16, y, zoneDroite().getX() - 12 - 16, zoneBas().getY() - 8 - y };
}

void Contenu::choisirPad (int lequel, int paire)
{
    struct Paire { const char *x, *y, *nx, *ny; bool inverser, forme, arc; };
    static const Paire paires[] = {
        { "densite", "energie", "Densité", "Énergie", false, false, true },
        { "complexite", "symetrie", "Complexité", "Asymétrie", true, true, true },
        { "registre", "brillance", "Registre", "Brillance", false, false, false },
        { "groupe", "dialogue", "Lead seul → groupe", "Dialogue", false, false, false },
        { "swing", "humain", "Swing", "Humain", false, false, false },
        { "batt_hats", "batt_ks", "Hats et percs", "Kick et snare", false, false, false },
        { "dissonance", "mouvement", "Dissonance", "Mouvement", false, false, false },
    };
    const auto& q = paires[juce::jlimit (0, 6, paire)];
    (lequel == 0 ? padEnergie : padForme).choisir (q.x, q.y, q.nx, q.ny, q.inverser, q.forme, q.arc);
    (lequel == 0 ? processor.paireA : processor.paireB) = juce::jlimit (0, 6, paire);
}

void Contenu::menuGenerateurs()
{
    namespace b = droz::boson;
    const auto gens = processor.generateurs();
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Grands réglages des générateurs"));
    if (gens.empty())
        m.addItem (fr ("Aucun générateur ne publie encore ses réglages (Drum Sequencer, Orbiter à jour)"), false, false, [] {});
    for (const auto& g : gens)
    {
        juce::PopupMenu sous;
        for (const auto& r : g.grands)
        {
            const auto nom = juce::String::fromUTF8 (r.nom) + " : " + juce::String::fromUTF8 (r.texte);
            juce::PopupMenu choix;
            const auto inst = g.instance;
            const int num = r.numero;
            const auto quoi = juce::String::fromUTF8 (r.nom) + fr (" de ") + g.nom;
            if (r.nbChoix > 0)
            {
                const int actuel = b::choixDeValeur (r.valeur, r.nbChoix);
                for (int k = 0; k < r.nbChoix; ++k)
                {
                    const auto t = juce::String::fromUTF8 (r.choix[k]);
                    choix.addItem (t, true, k == actuel, [this, inst, num, k, n = (int) r.nbChoix, quoi, t]
                    {
                        processor.reglerGenerateur (inst, num, b::valeurDuChoix (k, n), quoi + fr (" : ") + t);
                    });
                }
            }
            else
            {
                for (int pc : { 0, 25, 50, 75, 100 })
                    choix.addItem (juce::String (pc) + " %", true, std::abs (r.valeur * 100.0f - (float) pc) < 12.5f, [this, inst, num, pc, quoi]
                    {
                        processor.reglerGenerateur (inst, num, (float) pc / 100.0f, quoi + fr (" : ") + juce::String (pc) + " %");
                    });
            }
            sous.addSubMenu (nom, choix);
        }
        if (g.grands.empty())
            sous.addItem (fr ("(rien de publié)"), false, false, [] {});
        m.addSubMenu (g.nom, sous);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&generateursB));
}

void Contenu::appliquerDisposition()
{
    processor.poserDisposition (dispo.ecrire());
    resized();
    repaint();
}

std::vector<juce::Component*> Contenu::composantsHorsGrille()
{
    std::vector<juce::Component*> v { &galaxyBox, &pads, &fondu, &avecTonalite, &avecPartie, &typePartie, &nomPartie, &lancerPartie, &scenesB,
                                      &padEnergie, &padForme, &arcBox, &arcFormeBox, &arcProfondeurBox, &arcCibleBox, &dropB, &annulerB,
                                      &montee, &respiration, &intensite, &entrer, &busEnergie, &busDensite, &busComplexite, &busSymetrie,
                                      &canalLooper, &toutEffacerB, &recPrise, &longueurPrise, &filtrePlugin, &filtreType, &prises,
                                      &infos[3], &infos[4], &infos[5], &infos[6], &tableBus, &arcChoix, &filtresB,
                                      &garderIdeeB, &varierB, &developperB, &contrasterB, &depouillerB, &avantV, &choixPadA, &choixPadB,
                                      &rangs, &preparer };
    for (auto& x : verrous) v.push_back (&x);
    for (auto& x : effets) v.push_back (&x);
    return v;
}

void Contenu::basculerGrilleSeule()
{
    grilleSeule = ! grilleSeule;
    processor.grilleSeule = grilleSeule;
    resized();
    repaint();
}

void Contenu::montrerAide()
{
    if (grilleSeule)
        basculerGrilleSeule();
    if (! generauxOuverts)
        basculerGeneraux(); // la quantification est dans les parametres generaux
    auto& e = calqueAide.etapes;
    e.clear();
    e.push_back ({ { 12, 50, 618, 36 }, fr ("Choisir (la bibliothèque des progressions du style) et Générer (le dé : une grille neuve), "
                                          "avec le nombre de mesures, les septièmes et la dose de surprise.") });
    e.push_back ({ { 16 + 618, 92 + 26, 256, 32 }, fr ("Quantification : quand tombe ce que tu demandes (tonalité, grille, scène, partie). Immédiat, au temps, à la mesure, "
                                            "à la fin de la grille ou du cycle.") });
    e.push_back ({ { 630, 50, 640, 40 }, fr ("Live (dossier et Galaxy), Pistes (tout ce qui est relié, et les réglages de chaque piste), Journal "
                                             "(le déroulé du live), flèches Défaire / Refaire (appui long : l'historique), engrenage (taille, grille seule, styles forcés).") });
    e.push_back ({ zoneEntete(), fr ("Paramètres généraux : la tonalité de tout le live, le tempo, le groove et le style. Replier (▾) : une ligne qui résume tout.") });
    e.push_back ({ zoneGrille(), fr ("Grille vivante : 8 grilles d'accords (clic droit : sortie MIDI, effacer), saisie au clavier, Choisir dans la bibliothèque, "
                                     "Générer avec le moteur de Compost. Dessous, ce qui se joue sur 8 mesures : clic sur le nom d'une ligne pour la replier. "
                                     "Le bouton en haut à droite garde seulement la grille.") });
    e.push_back ({ zoneScenes(), fr ("Scènes : 16 cases par Galaxy. Clic : rappeler (à la quantification) ; Maj+clic : garder ici ; clic droit : options "
                                     "(♪ tonalité, P partie, ~ arrivée). F1 à F12 au clavier.") });
    e.push_back ({ zoneMain(), fr ("Jeu à la main : pads Énergie et Forme, l'arc (forme et longueur, profondeur), DROP (touche D), Annuler (Échap), "
                                "montée, respiration, intensité.") });
    e.push_back ({ zoneBas(), fr ("Bus : numéro = mode Entrer sur ce bus, cadenas, barre d'énergie (glisser = verrouiller, double-clic = rejoindre le live). "
                                   "FX1 à FX8 : interrupteurs communs (clic droit : renommer).") });
    e.push_back ({ zoneBas(), fr ("Looper (mapping) : Rec, puis tout ce que tu touches devient une prise qui boucle. Filtres et canal MIDI dans le menu.") });
    e.push_back ({ getLocalBounds().reduced (300, 300), fr ("Raccourcis : D = Drop · Échap = annuler le drop · 1 à 8 = grilles · F1 à F12 (Maj+F1 à F4 : 13 à 16) = scènes · "
                                                             "Ctrl+G = grille seule · Ctrl+Z / Ctrl+Maj+Z = défaire / refaire · ? = cette aide.") });
    calqueAide.etape = 0;
    calqueAide.setBounds (getLocalBounds());
    calqueAide.setVisible (true);
    calqueAide.toFront (false);
    calqueAide.repaint();
}

void Contenu::menuHistorique()
{
    const auto h = processor.historique();
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Revenir à avant…"));
    if (h.isEmpty())
        m.addItem (fr ("Rien à défaire"), false, false, [] {});
    for (int i = 0; i < juce::jmin (h.size(), 20); ++i)
        m.addItem (h[i], [this, i]
        {
            for (int k = 0; k <= i; ++k)
                if (! processor.annuler())
                    break;
            repaint();
        });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&annulerToutB));
}

void Contenu::synchroArc()
{
    const int a = juce::roundToInt (processor.apvts.getRawParameterValue ("arc")->load());
    const int f = juce::roundToInt (processor.apvts.getRawParameterValue ("arc_forme")->load());
    const int id = a <= 0 ? 1 : 2 + (juce::jlimit (1, 3, a) - 1) * 4 + juce::jlimit (0, 3, f);
    if (arcChoix.getSelectedId() != id)
        arcChoix.setSelectedId (id, juce::dontSendNotification);
}

void Contenu::menuReglages()
{
    juce::PopupMenu taille;
    const int actuel = juce::roundToInt (100.0 * processor.editorWidth.load() / W);
    for (int pc : { 75, 100, 125, 150 })
        taille.addItem (juce::String (pc) + " %", true, std::abs (actuel - pc) < 3, [this, pc]
        {
            if (auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                ed->setSize (W * pc / 100, H * pc / 100);
        });
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Réglages de Cosmogony"));
    m.addSubMenu (fr ("Taille de la fenêtre"), taille);
    {
        // 24/12 : les notes de commande, communes au DS et a Orbiter, sur un seul canal
        juce::PopupMenu canal;
        canal.addSectionHeader (fr ("Notes : 36-51 scènes · 52 Varier · 53 Drop · 58 Garder · 59-61 gestes · 62 annuler"));
        for (int c = 1; c <= 16; ++c)
            canal.addItem (fr ("Canal ") + juce::String (c), true, processor.canalCommandes.load() == c, [this, c] { processor.canalCommandes = c; });
        m.addSubMenu (fr ("Canal des notes de commande"), canal);
    }
    {
        // 0.8 : l'arc (forme + longueur, profondeur) quitte la Main
        juce::PopupMenu arc, prof;
        for (int i = 0; i < arcChoix.getNumItems(); ++i)
        {
            const int id = arcChoix.getItemId (i);
            arc.addItem (arcChoix.getItemText (i), true, arcChoix.getSelectedId() == id, [this, id] { arcChoix.setSelectedId (id, juce::sendNotificationSync); });
        }
        for (int i = 0; i < arcProfondeurBox.getNumItems(); ++i)
        {
            const int id = arcProfondeurBox.getItemId (i);
            prof.addItem (arcProfondeurBox.getItemText (i), true, arcProfondeurBox.getSelectedId() == id,
                          [this, id] { arcProfondeurBox.setSelectedId (id, juce::sendNotificationSync); });
        }
        m.addSubMenu (fr ("Arc"), arc);
        m.addSubMenu (fr ("Profondeur de l'arc"), prof);
    }
    m.addItem (fr ("Grille seule (replier scènes et cadres du bas)"), true, grilleSeule, [this] { basculerGrilleSeule(); });
    m.addItem (fr ("Paramètres généraux dépliés"), true, generauxOuverts, [this] { basculerGeneraux(); });
    // 0.7 : un seul Style en facade ; forcer un autre style pour un type de generateur est rare, il est ici
    const auto menuStyle = [this] (juce::ComboBox& box, const char* id)
    {
        juce::PopupMenu sm;
        for (int i = 0; i < box.getNumItems(); ++i)
        {
            const int idx = i;
            sm.addItem (box.getItemText (i), true, box.getSelectedItemIndex() == i, [this, id, idx]
            {
                if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (id)))
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) idx));
                repaint();
            });
        }
        return sm;
    };
    {
        const int cible = juce::roundToInt (processor.apvts.getRawParameterValue ("arc_cible")->load());
        juce::PopupMenu am;
        static const char* noms[] = { "Énergie seule", "Énergie + forme (plus complexe en montant)" };
        for (int i = 0; i < 2; ++i)
            am.addItem (fr (noms[i]), true, cible == i, [this, i]
            {
                if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter ("arc_cible")))
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
            });
        m.addSubMenu (fr ("Ce que l'arc bouge"), am);
    }
    m.addSubMenu (fr ("Forcer un style pour les Drum Sequencer"), menuStyle (styleDS, "style_ds"));
    m.addSubMenu (fr ("Forcer un style pour Compost et Générer"), menuStyle (styleCompostLive, "style_compost"));
    const bool mix = processor.apvts.getRawParameterValue ("mix_musiciens")->load() > 0.5f;
    m.addItem (fr ("Mix subtil des musiciens (Oreille)"), true, mix, [this, mix]
    {
        if (auto* prm = processor.apvts.getParameter ("mix_musiciens"))
            prm->setValueNotifyingHost (mix ? 0.0f : 1.0f);
    });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&reglagesB));
}
juce::Rectangle<int> Contenu::zoneScenes() const { return zoneIdees(); } // 0.8 : les scenes sont les cartes Idees

void Contenu::basculerGeneraux()
{
    generauxOuverts = ! generauxOuverts;
    processor.generauxOuverts = generauxOuverts;
    replierB.setButtonText (generauxOuverts ? fr ("▾") : fr ("▸"));
    resized();
    repaint();
}

int Contenu::styleGrille() const
{
    // 0.6.1 (Zomban) : plus de menu Style dans la grille, il doublait celui des parametres generaux.
    // Compost impose (« Compost ») d'abord, sinon le style du live traduit, sinon Electro.
    const int compost = juce::roundToInt (processor.apvts.getRawParameterValue ("style_compost")->load());
    if (compost > 0)
        return juce::jlimit (0, cosmo::compostlien::nbStyles - 1, compost - 1);
    const int general = juce::roundToInt (processor.apvts.getRawParameterValue ("style_general")->load());
    if (general > 0 && general <= cosmo::nbStylesDS)
        return cosmo::compostDuStyleDS[general - 1];
    return 7; // electro
}

int Contenu::nbAccordsVoulus() const
{
    static const int mesures[] = { 1, 2, 4, 8, 16 };
    const int m = mesures[juce::jlimit (0, 4, nbMesures.getSelectedItemIndex())];
    const int duree = juce::jmax (1, processor.dureeSaisie.load());
    return juce::jlimit (1, 16, (m * cosmo::ticksMesure) / duree);
}

void Contenu::rafraichirScenes()
{
    std::vector<cosmoui::PanneauScenes::Ligne> l;
    for (const auto& x : presences.liste)
    {
        if (x.vuMs == 0)
            continue;
        cosmoui::PanneauScenes::Ligne li;
        li.nom = nomEcouteur (x);
        li.source = x.source;
        li.m = std::make_shared<droz::boson::MemoiresPubliees>();
        li.publie = scenesZone->lire (x.instance, *li.m);
        l.push_back (std::move (li));
    }
    panneauScenes.rafraichir (std::move (l));
}

juce::String Contenu::nomEcouteur (const droz::boson::Presences::Ecouteur& x)
{
    juce::String t = fr (droz::boson::nomSource (x.source));
    char nom[droz::boson::tailleNomPiste];
    if (pistes.lire (x.instance, nom))
        t << fr (" · ") << juce::String::fromUTF8 (nom);
    return t;
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Cosmogony", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, etat);
    legende (g, "Surprise", 472, 56, 60);

    // En-tete : parametres generaux (repliable)
    const auto ze = zoneEntete();
    cadre (g, ze, fr ("Paramètres généraux"));
    if (generauxOuverts)
    {
        legende (g, "Fondamentale", ze.getX() + 12, ze.getY() + 30, 96);
        legende (g, "Gamme", ze.getX() + 212, ze.getY() + 30, 50);
        legende (g, "Transpo.", ze.getX() + 464, ze.getY() + 30, 66);
        legende (g, "Quantif.", ze.getX() + 622, ze.getY() + 30, 90);
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (10.0f));
        g.drawText (juce::String (tempoS.getValue(), 1), ze.getX() + 1080, ze.getY() + 30, 44, metrics::row, juce::Justification::centredLeft);
        legende (g, "Groove", ze.getX() + 12, ze.getY() + 60, 64);
        legende (g, "swing", ze.getX() + 210, ze.getY() + 60, 46);
        legende (g, "humain", ze.getX() + 396, ze.getY() + 60, 54);
        g.setColour (colours::line);
        g.drawVerticalLine (ze.getX() + 596, (float) ze.getY() + 62.0f, (float) ze.getY() + 84.0f);
        legende (g, "Style", ze.getX() + 612, ze.getY() + 60, 48);
        legende (g, "Clave", ze.getX() + 872, ze.getY() + 60, 44);
        juce::String forces;
        if (styleDS.getSelectedItemIndex() > 0)
            forces << fr ("DS : ") << styleDS.getText();
        if (styleCompostLive.getSelectedItemIndex() > 0)
            forces << (forces.isEmpty() ? "" : fr (" · ")) << fr ("Compost : ") << styleCompostLive.getText();
        if (forces.isNotEmpty())
        {
            g.setColour (colours::accent);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (fr ("forcé ") + forces, ze.getX() + 1088, ze.getY() + 60, 150, metrics::row, juce::Justification::centredLeft, true);
        }
    }
    else
    {
        // replie : une ligne qui resume tout
        juce::String t = tonique.getText() + " " + mode.getText().toLowerCase();
        if (transposition.getSelectedId() != 13)
            t << "  " << transposition.getText();
        t << fr ("  ·  ") << juce::String (tempoS.getValue(), 1) << " BPM" << (tempoB.getToggleState() ? fr (" (mène Bitwig)") : "");
        t << fr ("  ·  ") << groove.getText() << fr (" · swing ") << juce::roundToInt (swing.getValue())
          << fr (" · humain ") << juce::roundToInt (humain.getValue());
        if (styleGeneral.getSelectedId() > 1)
            t << fr ("  ·  style ") << styleGeneral.getText();
        if (claveMorceau.getSelectedId() > 1)
            t << fr ("  ·  clave ") << claveMorceau.getText();
        g.setColour (colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (t, ze.getX() + 190, ze.getY(), ze.getWidth() - 190 - 70, ze.getHeight(), juce::Justification::centredLeft, true);
    }
    if (processor.tonaliteEnAttente.load())
    {
        g.setColour (colours::accent);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("changement armé"), ze.getRight() - 200, ze.getY() + 6, 130, 16, juce::Justification::centredRight);
    }

    const auto zg = zoneGrille();
    cadre (g, zg, "Grille vivante");
    if (grilleSeule)
        return; // scenes et cadres du bas replies

    // 0.10 : gestes, puis les deux fenetres a onglets (les en-tetes se dessinent seuls)
    cadre (g, zoneBas(), juce::String());
    cadre (g, zoneDroite(), juce::String());
    if (! legAvant.isEmpty()) // Avant, dans la page Memoires
        legende (g, fr ("Avant"), legAvant.getX(), legAvant.getY() + (legAvant.getHeight() - 16) / 2, legAvant.getWidth());
    if (! legIntensite.isEmpty())
    {
        static const char* phases[] = { "", "Montée…", "Respiration…", "Nova : impact" };
        const int phase = processor.phaseDrop.load();
        legende (g, fr ("Intensité"), legIntensite.getX(), legIntensite.getY(), 74);
        g.setColour (phase == 3 ? colours::accent : colours::text);
        g.setFont (droz::ui::caps (10.0f));
        g.drawText (phase > 0 && phase < 4 ? droz::ui::upper (fr (phases[phase])) : juce::String(), legPhase, juce::Justification::centredRight);
        legende (g, fr ("Qui mène dans cette idée"), legQuiMene.getX(), legQuiMene.getY(), 220);
    }
}

void Contenu::resized()
{
    const int r = metrics::row;
    liveB.setBounds (636, 56, 140, r);
    ecoutentB.setVisible (false); // 0.7 : « Qui ecoute » est dans le panneau Pistes
    pistesB.setBounds (784, 56, 170, r);
    journalB.setBounds (962, 56, 96, r);
    aideB.setBounds (1066, 56, 30, r);
    annulerToutB.setBounds (1102, 56, 48, r);
    refaireB.setBounds (1156, 56, 48, r);
    reglagesB.setBounds (1216, 56, 48, r);
    voyant.setBounds (W - 16 - 60 - 52, 8, 48, 28);

    // En-tete (le Socle) : les controles se cachent quand il est replie
    const auto ze = zoneEntete();
    replierB.setBounds (ze.getRight() - 62, ze.getY() + 4, 26, 20);
    for (auto* c : std::initializer_list<juce::Component*> { &tonique, &mode, &transposition, &quantif, &tempoB, &tempoS, &tempoRampe, &swing, &humain,
                                                             &groove, &styleGeneral, &claveMorceau })
        c->setVisible (generauxOuverts);
    styleDS.setVisible (false);          // 0.7 : forcer un style pour le DS / pour Compost = engrenage
    styleCompostLive.setVisible (false);
    tonique.setBounds (ze.getX() + 110, ze.getY() + 30, 90, r);
    mode.setBounds (ze.getX() + 262, ze.getY() + 30, 190, r);
    transposition.setBounds (ze.getX() + 530, ze.getY() + 30, 80, r);
    quantif.setBounds (ze.getX() + 714, ze.getY() + 30, 130, r);
    infos[7].setBounds (ze.getX() + 848, ze.getY() + 32, 20, 20);
    tempoB.setBounds (ze.getX() + 878, ze.getY() + 30, 64, r);
    tempoS.setBounds (ze.getX() + 946, ze.getY() + 30, 130, r);
    tempoRampe.setBounds (ze.getX() + 1126, ze.getY() + 30, 110, r);
    groove.setBounds (ze.getX() + 80, ze.getY() + 60, 120, r);
    swing.setBounds (ze.getX() + 258, ze.getY() + 60, 130, r);
    humain.setBounds (ze.getX() + 452, ze.getY() + 60, 130, r);
    styleGeneral.setBounds (ze.getX() + 662, ze.getY() + 60, 200, r);
    claveMorceau.setBounds (ze.getX() + 918, ze.getY() + 60, 160, r);
    generateursB.setVisible (generauxOuverts && ! grilleSeule);
    generateursB.setBounds (ze.getX() + 1086, ze.getY() + 60, 150, r);

    for (auto* c : composantsHorsGrille())
        c->setVisible (! grilleSeule);
    infos[7].setVisible (generauxOuverts); // aide de la quantification, dans les parametres generaux

    // Grille vivante : grilles, saisie, Choisir // Generer // mesures / 7e / surprise, puis la grille et la vue du live
    const auto zg = zoneGrille();
    choixGrilles.setBounds (zg.getX() + 12, zg.getY() + 28, 200, r);
    saisieB.setBounds (zg.getX() + 220, zg.getY() + 28, 36, r);
    dureeSaisie.setVisible (false);
    sortieB.setVisible (false);
    effacerGrilleB.setVisible (false);
    bandeOreille.setVisible (bandeVisible);
    bandeOreille.setBounds (zg.getX() + 12, zg.getY() + 58, zg.getWidth() - 24, 22);
    grilleSeuleB.icone = grilleSeule ? Bouton::Icone::reduire : Bouton::Icone::agrandir;
    grilleSeuleB.setBounds (zg.getRight() - 62, zg.getY() + 4, 26, 20);
    // 24/12 (Zomban) : Choisir et Generer a gauche de la ligne du haut, comme la bibliotheque et le de du DS
    choisirB.setBounds (16, 54, 128, 28);
    genererB.setBounds (150, 54, 104, 28);
    nbMesures.setBounds (260, 54, 108, 28);
    quatreSonsB.setBounds (374, 54, 92, 28);
    surprise.setBounds (536, 56, 90, r);
    const int yPas = zg.getY() + 58 + (bandeVisible ? 28 : 0);
    const int hPas = grilleSeule ? 104 : 52;
    pasGrille.setBounds (zg.getX() + 12, yPas, zg.getWidth() - 24, hPas);
    vue.setBounds (zg.getX() + 12, yPas + hPas + 8, zg.getWidth() - 24, zg.getBottom() - 8 - (yPas + hPas + 8));

    for (auto* c : std::initializer_list<juce::Component*> { &fondu, &avecTonalite, &avecPartie, &typePartie, &nomPartie, &lancerPartie })
        c->setBounds (0, 0, 0, 0); // 0.8 : options d'une idee = clic droit ; la partie suit l'idee

    // Gestes et Avant
    const auto zx = zoneGestes();
    int x = zx.getX();
    for (auto* b : { &varierB, &developperB, &contrasterB, &depouillerB })
    {
        b->setBounds (x, zx.getY(), (zx.getWidth() - 3 * 8) / 4, zx.getHeight());
        x += (zx.getWidth() - 3 * 8) / 4 + 8;
    }

    // 0.10 : les deux fenetres a onglets
    {
        const auto zb = zoneBas(), zd = zoneDroite();
        enteteBas.setEtat (dispo.bas, dispo.droite, dispo.basReplie);
        enteteDroite.setEtat (dispo.droite, dispo.bas, dispo.droiteReplie);
        if (dispo.basReplie)
            enteteBas.setBounds (zb.reduced (4, 0)); // bande de 24 px
        else
            enteteBas.setBounds (zb.getX() + 4, zb.getY() + 4, zb.getWidth() - 8, droz::ui::EnteteOnglets::hauteur);
        if (dispo.droiteReplie)
            enteteDroite.setBounds (zd.reduced (0, 4));
        else
            enteteDroite.setBounds (zd.getX() + 4, zd.getY() + 4, zd.getWidth() - 8, droz::ui::EnteteOnglets::hauteur);
        enteteBas.setVisible (! grilleSeule);
        enteteDroite.setVisible (! grilleSeule);
    }
    const auto montrer = [this] (std::initializer_list<juce::Component*> cs, bool v) { for (auto* c : cs) c->setVisible (v && ! grilleSeule); };
    legIntensite = legPhase = legQuiMene = {};

    // Idees : Galaxy, Garder, grille des scenes, puis les 16 cartes (2 rangees en bas, 2 colonnes a droite)
    {
        const auto zi = zonePage (pageIdees);
        montrer ({ &galaxyBox, &garderIdeeB, &scenesB, &pads, &avantV }, ! zi.isEmpty());
        legAvant = {};
        if (! zi.isEmpty())
        {
            const bool large = zi.getWidth() > 600;
            galaxyBox.setBounds (zi.getX(), zi.getY(), large ? 200 : zi.getWidth() - 8 - 64, 22);
            scenesB.setBounds (zi.getRight() - 64, large ? zi.getY() : zi.getY() + 28, 64, 22);
            garderIdeeB.setBounds (large ? zi.getRight() - 64 - 8 - 90 : zi.getX(), large ? zi.getY() : zi.getY() + 28, 90, 22);
            pads.colonnes = large ? 8 : 2;
            // 24/12 : Avant (les 8 dernieres suites) dans la page Memoires, comme dans le DS et Orbiter
            if (large)
                avantV.setBounds (zi.getX() + 208 + 54, zi.getY(), garderIdeeB.getX() - 12 - (zi.getX() + 208 + 54), 22);
            else
                avantV.setBounds (zi.getX() + 54, zi.getY() + 56, zi.getWidth() - 54, 28);
            legAvant = { avantV.getX() - 54, avantV.getY(), 50, avantV.getHeight() };
            const int y0 = zi.getY() + (large ? 28 : 92);
            pads.setBounds (zi.getX(), y0, zi.getWidth(), juce::jmin (zi.getBottom() - y0, large ? 200 : 8 * 66));
        }
    }

    // La main : deux pads (paire au choix), DROP, montee, respiration, intensite, effets, puis Qui mene
    {
        const auto zm = zonePage (pageMain);
        const bool v = ! zm.isEmpty();
        montrer ({ &choixPadA, &choixPadB, &padEnergie, &padForme, &montee, &respiration, &intensite, &rangs }, v);
        for (auto& e : effets)
            e.setVisible (v && ! grilleSeule);
        if (! grilleSeule)
        {
            dropB.setVisible (v);
            annulerB.setVisible (v);
        }
        if (v && zm.getWidth() < 2 * zm.getHeight())
        {
            // en colonne (fenetre de droite)
            const int lp = (zm.getWidth() - 8) / 2, X = zm.getX(), Y = zm.getY();
            choixPadA.setBounds (X, Y, lp, 22);
            choixPadB.setBounds (X + lp + 8, Y, lp, 22);
            padEnergie.setBounds (X, Y + 26, lp, 130);
            padForme.setBounds (X + lp + 8, Y + 26, lp, 130);
            dropB.setBounds (X, Y + 164, 170, 30);
            annulerB.setBounds (X + 178, Y + 164, zm.getWidth() - 178, 30);
            montee.setBounds (X, Y + 200, lp, r);
            respiration.setBounds (X + lp + 8, Y + 200, lp, r);
            legIntensite = { X, Y + 232, 74, 14 };
            intensite.setBounds (X + 80, Y + 228, zm.getWidth() - 80, 26);
            const int we = (zm.getWidth() + 4) / 4;
            for (int i = 0; i < droz::boson::nbEffets; ++i)
                effets[(size_t) i].setBounds (X + (i % 4) * we, Y + 260 + (i / 4) * 28, we - 4, 24);
            legPhase = { X, Y + 318, zm.getWidth(), 14 };
            legQuiMene = { X, Y + 340, 220, 14 };
            rangs.setBounds (X, Y + 358, zm.getWidth(), juce::jmax (0, zm.getBottom() - (Y + 358)));
        }
        else if (v)
        {
            // en ligne (fenetre du bas) : pads, drop, effets, qui mene
            const int X = zm.getX(), Y = zm.getY(), hp = zm.getHeight() - 26;
            choixPadA.setBounds (X, Y, 150, 22);
            choixPadB.setBounds (X + 158, Y, 150, 22);
            padEnergie.setBounds (X, Y + 26, 150, hp);
            padForme.setBounds (X + 158, Y + 26, 150, hp);
            const int x2 = X + 324;
            dropB.setBounds (x2, Y, 150, 28);
            annulerB.setBounds (x2 + 156, Y, 90, 28);
            montee.setBounds (x2, Y + 34, 120, r);
            respiration.setBounds (x2 + 126, Y + 34, 120, r);
            legIntensite = { x2, Y + 70, 74, 14 };
            intensite.setBounds (x2 + 80, Y + 66, 166, 26);
            legPhase = { x2, Y + 100, 246, 14 };
            const int x3 = x2 + 262, we = 64;
            for (int i = 0; i < droz::boson::nbEffets; ++i)
                effets[(size_t) i].setBounds (x3 + (i % 4) * we, Y + (i / 4) * 28, we - 4, 24);
            const int x4 = x3 + 4 * we + 12;
            legQuiMene = { x4, Y, 220, 14 };
            rangs.setBounds (x4, Y + 18, juce::jmax (0, zm.getRight() - x4), zm.getHeight() - 18);
        }
        if (grilleSeule)
        {
            dropB.setVisible (true);
            annulerB.setVisible (true);
            dropB.setBounds (zg.getRight() - 12 - 80 - 8 - 90, zg.getY() + 28, 90, r);
            annulerB.setBounds (zg.getRight() - 12 - 80, zg.getY() + 28, 80, r);
        }
    }
    arcChoix.setBounds (0, 0, 0, 0); // 0.8 : l'arc passe dans l'engrenage
    for (auto* c : std::initializer_list<juce::Component*> { &arcBox, &arcFormeBox, &arcCibleBox, &arcChoix, &arcProfondeurBox })
        c->setBounds (0, 0, 0, 0);

    // Preparer la suite
    {
        const auto zp = zonePage (pagePreparer);
        preparer.setVisible (! zp.isEmpty() && ! grilleSeule);
        preparer.setBounds (zp);
    }
    // Bus
    {
        const auto zbu = zonePage (pageBus);
        tableBus.setVisible (! zbu.isEmpty() && ! grilleSeule);
        for (auto& v : verrous)
            v.setVisible (! zbu.isEmpty() && ! grilleSeule);
        tableBus.setBounds (zbu.getX(), zbu.getY(), juce::jmin (zbu.getWidth(), 8 * cosmoui::TableBus::colonne), zbu.getHeight());
        for (int b = 0; b < droz::boson::nbBus; ++b)
            verrous[(size_t) b].setBounds (zbu.getX() + b * 35, zbu.getY() + cosmoui::TableBus::hautTete, 22, 22);
    }
    entrer.setBounds (0, 0, 0, 0);
    for (auto* c : std::initializer_list<juce::Component*> { &busEnergie, &busDensite, &busComplexite, &busSymetrie })
        c->setBounds (0, 0, 0, 0);
    // Looper
    {
        const auto zl = zonePage (pageLooper);
        montrer ({ &recPrise, &toutEffacerB, &longueurPrise, &filtresB, &prises }, ! zl.isEmpty());
        const bool large = zl.getWidth() > 640;
        recPrise.setBounds (zl.getX(), zl.getY(), 60, r);
        longueurPrise.setBounds (zl.getX() + 66, zl.getY(), 80, r);
        toutEffacerB.setBounds (zl.getX() + 152, zl.getY(), juce::jmin (100, zl.getWidth() - 152), r);
        filtresB.setBounds (large ? zl.getX() + 258 : zl.getX(), large ? zl.getY() : zl.getY() + r + 6, large ? 360 : zl.getWidth(), r);
        if (large)
            prises.setBounds (zl.getX() + 630, zl.getY(), zl.getWidth() - 630, zl.getHeight());
        else
            prises.setBounds (zl.getX(), zl.getY() + 2 * (r + 6), zl.getWidth(), juce::jmax (0, zl.getHeight() - 2 * (r + 6)));
    }
    for (auto* c : std::initializer_list<juce::Component*> { &canalLooper, &filtrePlugin, &filtreType })
        c->setBounds (0, 0, 0, 0);
    {
        juce::String t = fr ("Filtres · ");
        t << (filtrePlugin.getSelectedId() > 1 ? filtrePlugin.getText() : fr ("tous"));
        if (filtreType.getSelectedId() > 1)
            t << fr (" · ") << filtreType.getText();
        t << fr (" · ") << canalLooper.getText();
        filtresB.setButtonText (t);
    }

    infos[0].setBounds (zoneEntete().getRight() - 30, zoneEntete().getY() + 4, 20, 20);
    infos[2].setBounds (zoneGrille().getRight() - 30, zoneGrille().getY() + 4, 20, 20);
    for (int i : { 1, 3, 4, 5, 6 })
        infos[(size_t) i].setVisible (false); // 0.10 : l'aide des fenetres est dans l'info-bulle de leur en-tete et dans « ? »

    panneauJournal.setBounds (300, 130, 680, 600);
    panneauScenes.setBounds (60, 110, W - 120, juce::jmin (560, H - 150));
    panneauPistes.setBounds (180, 110, 880, 700);
    panneauChoisir.setBounds (zoneGrille().getX() + 100, zoneGrille().getY() + 20, 760, juce::jmin (560, H - zoneGrille().getY() - 40));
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
