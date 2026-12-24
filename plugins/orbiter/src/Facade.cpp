#include "Facade.h"
#include "Presets.h"

namespace
{
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;

juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

void poser (juce::AudioProcessorValueTreeState& s, const char* id, float v)
{
    if (auto* p = s.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

int valeur (juce::AudioProcessorValueTreeState& s, const char* id)
{
    return (int) std::lround (s.getRawParameterValue (id)->load());
}

/** Le petit dessin de chaque rôle, dans un carré. */
juce::Path iconeRole (int role, juce::Rectangle<float> r)
{
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    auto P = [&] (float u, float v) { return juce::Point<float> (x + u * w, y + v * h); };
    switch (role)
    {
        case 0: // sub : une onde lente
            p.startNewSubPath (P (0.0f, 0.55f));
            p.cubicTo (P (0.2f, 0.1f), P (0.35f, 0.1f), P (0.5f, 0.5f));
            p.cubicTo (P (0.65f, 0.9f), P (0.8f, 0.9f), P (1.0f, 0.45f));
            break;
        case 1: // basse : des pointes
            p.startNewSubPath (P (0.0f, 0.75f));
            for (int k = 0; k < 4; ++k)
            {
                p.lineTo (P (0.125f + 0.25f * (float) k, 0.25f));
                p.lineTo (P (0.25f + 0.25f * (float) k, 0.75f));
            }
            break;
        case 2: // drone : un trait tenu
            p.startNewSubPath (P (0.0f, 0.5f));
            p.lineTo (P (1.0f, 0.5f));
            break;
        case 3: // pad : des couches
            for (float v : { 0.25f, 0.5f, 0.75f })
            {
                p.startNewSubPath (P (0.05f, v));
                p.lineTo (P (0.95f, v));
            }
            break;
        case 4: // accords : des colonnes
            for (float u : { 0.15f, 0.5f, 0.85f })
            {
                p.startNewSubPath (P (u, 0.15f));
                p.lineTo (P (u, 0.85f));
            }
            break;
        case 5: // arpege : un escalier de points
            for (int k = 0; k < 4; ++k)
                p.addRectangle (juce::Rectangle<float> (x + w * (0.05f + 0.25f * (float) k), y + h * (0.75f - 0.2f * (float) k), w * 0.15f, h * 0.1f));
            break;
        case 6: // lead : une phrase qui monte
            p.startNewSubPath (P (0.0f, 0.8f));
            p.cubicTo (P (0.3f, 0.8f), P (0.3f, 0.3f), P (0.55f, 0.4f));
            p.cubicTo (P (0.75f, 0.5f), P (0.8f, 0.2f), P (1.0f, 0.15f));
            break;
        case 7: // contrechant : deux lignes croisees
            p.startNewSubPath (P (0.0f, 0.25f));
            p.cubicTo (P (0.4f, 0.25f), P (0.6f, 0.75f), P (1.0f, 0.75f));
            p.startNewSubPath (P (0.0f, 0.75f));
            p.cubicTo (P (0.4f, 0.75f), P (0.6f, 0.25f), P (1.0f, 0.25f));
            break;
        case 8: // acid : une resonance
            p.startNewSubPath (P (0.0f, 0.8f));
            p.lineTo (P (0.2f, 0.8f));
            p.lineTo (P (0.3f, 0.15f));
            p.lineTo (P (0.4f, 0.8f));
            p.lineTo (P (0.55f, 0.8f));
            p.lineTo (P (0.65f, 0.35f));
            p.lineTo (P (0.75f, 0.8f));
            p.lineTo (P (1.0f, 0.8f));
            break;
        case 9: // percs : trois coups
            for (float u : { 0.15f, 0.5f, 0.85f })
                p.addEllipse (x + w * u - w * 0.1f, y + h * 0.4f, w * 0.2f, h * 0.2f);
            break;
        case 10: // ear candy : une etincelle
            p.startNewSubPath (P (0.5f, 0.0f));
            p.quadraticTo (P (0.55f, 0.45f), P (1.0f, 0.5f));
            p.quadraticTo (P (0.55f, 0.55f), P (0.5f, 1.0f));
            p.quadraticTo (P (0.45f, 0.55f), P (0.0f, 0.5f));
            p.quadraticTo (P (0.45f, 0.45f), P (0.5f, 0.0f));
            p.closeSubPath();
            break;
        default: // transitions : une montee
            p.startNewSubPath (P (0.05f, 0.9f));
            p.lineTo (P (0.95f, 0.1f));
            p.startNewSubPath (P (0.6f, 0.1f));
            p.lineTo (P (0.95f, 0.1f));
            p.lineTo (P (0.95f, 0.45f));
            break;
    }
    return p;
}

const char* aideRole (int r)
{
    static const char* aides[] = {
        "Sub : la fondamentale tout en bas, longue ou pulsée.",
        "Basse : la ligne de basse, une trentaine de jeux rangés par familles.",
        "Drone : des notes tenues, fondamentale et quinte.",
        "Pad : une nappe d'accords qui suit la grille.",
        "Accords : les accords joués en rythme (plaqués, house, skank…).",
        "Arpège : les notes de l'accord une à une.",
        "Lead : une mélodie écrite en phrases.",
        "Contrechant : une seconde voix qui répond au lead.",
        "Acid : une ligne façon 303, avec silences, slides et accents.",
        "Percs synthé : plucks, percussions accordées ou bruit.",
        "Ear candy FX : des sons rares glissés dans les trous des autres pistes.",
        "Transitions : montées, impacts et fins de grille.",
    };
    return aides[juce::jlimit (0, 11, r)];
}

void dessinerApercu (juce::Graphics& g, const PluginProcessor::Apercu& a, juce::Rectangle<float> z, juce::Colour teinte)
{
    g.setColour (teinte);
    const float hn = juce::jlimit (2.0f, 4.0f, z.getHeight() * 0.09f);
    for (int k = 0; k < a.nb; ++k)
    {
        const float x0 = z.getX() + a.x[(size_t) k] * z.getWidth();
        const float wn = juce::jmax (2.5f, a.l[(size_t) k] * z.getWidth() - 1.0f);
        const float y0 = z.getBottom() - a.y[(size_t) k] * z.getHeight() - hn * 0.5f;
        g.fillRect (x0, y0, juce::jmin (wn, z.getRight() - x0), hn);
    }
}
} // namespace

//==============================================================================
juce::Rectangle<float> TuilesRoles::tuile (int i) const
{
    const float w = (float) getWidth(), gap = 6.0f;
    const float tw = (w - 11.0f * gap) / 12.0f;
    return { (float) i * (tw + gap), 0.0f, tw, (float) getHeight() };
}

int TuilesRoles::tuileA (juce::Point<float> p) const
{
    for (int i = 0; i < gen::nbRoles; ++i)
        if (tuile (i).contains (p))
            return i;
    return -1;
}

void TuilesRoles::paint (juce::Graphics& g)
{
    const int r = valeur (processor.apvts, "role");
    roleDessine = r;
    juce::StringArray noms;
    if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("role")))
        noms = ch->choices;
    for (int i = 0; i < gen::nbRoles; ++i)
    {
        const auto t = tuile (i);
        const bool choisi = i == r;
        g.setColour (c::panel);
        g.fillRoundedRectangle (t, m::corner);
        g.setColour (choisi ? c::accent : (i == survol ? c::dim : c::line));
        g.drawRoundedRectangle (t.reduced (0.5f), m::corner, choisi ? 1.5f : 1.0f);
        auto zi = t.reduced (6.0f, 5.0f);
        const auto texte = zi.removeFromBottom (14.0f);
        const float cote = juce::jmin (zi.getHeight(), 22.0f);
        const auto carre = zi.withSizeKeepingCentre (cote * 1.4f, cote);
        g.setColour (choisi ? c::accent : c::dim);
        const auto icone = iconeRole (i, carre);
        if (i == 9 || i == 10)
            g.fillPath (icone);
        else
            g.strokePath (icone, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (choisi ? c::text : c::dim);
        g.setFont (droz::ui::body (12.0f));
        auto nom = i < noms.size() ? noms[i] : juce::String();
        if (i == 10)
            nom = "Ear candy";
        else if (i == 9)
            nom = "Percs";
        g.drawFittedText (nom, texte.toNearestInt(), juce::Justification::centred, 1, 0.75f);
    }
}

void TuilesRoles::mouseDown (const juce::MouseEvent& e)
{
    const int i = tuileA (e.position);
    if (i >= 0 && i != valeur (processor.apvts, "role"))
    {
        poser (processor.apvts, "role", (float) i);
        repaint();
    }
}

void TuilesRoles::mouseMove (const juce::MouseEvent& e)
{
    const int i = tuileA (e.position);
    if (i != survol)
    {
        survol = i;
        setMouseCursor (i >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void TuilesRoles::mouseExit (const juce::MouseEvent&)
{
    survol = -1;
    repaint();
}

juce::String TuilesRoles::getTooltip()
{
    return survol >= 0 ? fr (aideRole (survol)) + fr (" Clic : jouer ce rôle.") : juce::String();
}

void TuilesRoles::suivre()
{
    if (valeur (processor.apvts, "role") != roleDessine)
        repaint();
}

//==============================================================================
void GalerieJeux::majFamilles (int role)
{
    familles.clear();
    const auto& noms = gen::jeux ((gen::Role) role);
    if (role == (int) gen::Role::basse)
    {
        // 0.8 (Zomban : « trop fouillis ») : les jeux de basse par familles
        static const std::vector<std::pair<const char*, std::vector<int>>> basse {
            { "Posées", { 0, 1, 24, 2, 3, 20 } },
            { "Électro", { 4, 5, 6, 7, 8, 12, 16 } },
            { "Doubles croches", { 25, 26, 27 } },
            { "Groove", { 9, 10, 11, 13, 14, 15, 23 } },
            { "Du monde", { 17, 18, 19 } },
            { "Arpégées", { 21, 22 } } };
        std::vector<bool> mis (noms.size(), false);
        for (const auto& [t, js] : basse)
        {
            Famille f { fr (t), {} };
            for (int k : js)
                if (k >= 0 && k < (int) noms.size())
                {
                    f.jeux.push_back (k);
                    mis[(size_t) k] = true;
                }
            familles.push_back (std::move (f));
        }
        for (size_t k = 0; k < noms.size(); ++k) // un jeu ajoute plus tard sans famille : dans la derniere
            if (! mis[k])
                familles.back().jeux.push_back ((int) k);
    }
    else
    {
        Famille f { fr ("Tous"), {} };
        for (size_t k = 0; k < noms.size(); ++k)
            f.jeux.push_back ((int) k);
        familles.push_back (std::move (f));
    }
    roleFamilles = role;
    // la famille du jeu choisi
    const int j = valeur (processor.apvts, "jeu");
    famille = 0;
    for (size_t f = 0; f < familles.size(); ++f)
        if (std::find (familles[f].jeux.begin(), familles[f].jeux.end(), j) != familles[f].jeux.end())
            famille = (int) f;
    debut = 0;
}

int GalerieJeux::parPage() const
{
    return juce::jmax (1, (int) ((getWidth() + 8) / (118 + 8)));
}

void GalerieJeux::paint (juce::Graphics& g)
{
    const int r = valeur (processor.apvts, "role"), j = valeur (processor.apvts, "jeu");
    if (r != roleFamilles)
        majFamilles (r);
    jeuDessine = j;
    const auto& noms = gen::jeux ((gen::Role) r);
    auto zone = getLocalBounds().toFloat();
    auto haut = zone.removeFromTop (18.0f);
    zone.removeFromTop (6.0f);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (c::dim);
    g.drawText (fr ("JEU"), haut.removeFromLeft (44.0f), juce::Justification::centredLeft);
    onglets.clear();
    g.setFont (droz::ui::body (13.0f));
    if (familles.size() > 1)
        for (size_t f = 0; f < familles.size(); ++f)
        {
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), familles[f].titre) + 18.0f;
            const auto o = haut.removeFromLeft (w);
            onglets.push_back (o);
            g.setColour ((int) f == famille ? c::accent : c::dim);
            g.drawText (familles[f].titre, o, juce::Justification::centredLeft);
        }
    // 0.14 : le selecteur d'idees (douze aperçus du jeu choisi, ou de tous les jeux)
    g.setFont (droz::ui::body (12.5f));
    lienIdees = haut.removeFromRight (128.0f);
    g.setColour (survol == -2 ? c::accent : c::text);
    g.drawText (fr ("Plus d'idées ▸"), lienIdees, juce::Justification::centredRight);
    haut.removeFromRight (8.0f);
    g.setFont (droz::ui::body (13.0f));
    const auto& liste = familles.empty() ? std::vector<int> {} : familles[(size_t) juce::jlimit (0, (int) familles.size() - 1, famille)].jeux;
    const int pp = parPage();
    debut = juce::jlimit (0, juce::jmax (0, (int) liste.size() - pp), debut);
    flecheG = flecheD = {};
    if ((int) liste.size() > pp)
    {
        flecheD = haut.removeFromRight (20.0f);
        flecheG = haut.removeFromRight (20.0f);
        g.setColour (debut > 0 ? c::text : c::line);
        g.drawText ("<", flecheG, juce::Justification::centred);
        g.setColour (debut + pp < (int) liste.size() ? c::text : c::line);
        g.drawText (">", flecheD, juce::Justification::centred);
    }
    vignettes.clear();
    zoneVignettes = zone;
    const float wv = juce::jmin (160.0f, (zone.getWidth() - (float) (pp - 1) * 8.0f) / (float) pp);
    for (int k = 0; k < pp && debut + k < (int) liste.size(); ++k)
    {
        const int jeu = liste[(size_t) (debut + k)];
        const juce::Rectangle<float> v (zone.getX() + (float) k * (wv + 8.0f), zone.getY(), wv, zone.getHeight());
        vignettes.push_back ({ jeu, v });
        const bool choisi = jeu == j;
        g.setColour (c::panel);
        g.fillRoundedRectangle (v, m::corner);
        g.setColour (choisi ? c::accent : (jeu == survol ? c::dim : c::line));
        g.drawRoundedRectangle (v.reduced (0.5f), m::corner, choisi ? 1.5f : 1.0f);
        auto in = v.reduced (8.0f, 5.0f);
        const auto texte = in.removeFromBottom (15.0f);
        PluginProcessor::Apercu a;
        if (processor.lireApercuJeu (r, jeu, a))
            dessinerApercu (g, a, in.reduced (0.0f, 2.0f), choisi ? c::accent : c::text.withAlpha (0.8f));
        else
        {
            g.setColour (c::line);
            g.drawText (juce::String::fromUTF8 ("…"), in, juce::Justification::centred);
        }
        g.setColour (choisi ? c::text : c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (jeu < (int) noms.size() ? fr (noms[(size_t) jeu]) : juce::String(), texte.toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
    }
}

void GalerieJeux::mouseDown (const juce::MouseEvent& e)
{
    for (size_t f = 0; f < onglets.size(); ++f)
        if (onglets[f].contains (e.position))
        {
            famille = (int) f;
            debut = 0;
            repaint();
            return;
        }
    if (flecheG.contains (e.position))
    {
        debut = juce::jmax (0, debut - parPage());
        repaint();
        return;
    }
    if (flecheD.contains (e.position))
    {
        debut += parPage();
        repaint();
        return;
    }
    if (lienIdees.contains (e.position))
    {
        if (surIdees)
            surIdees (valeur (processor.apvts, "jeu"));
        return;
    }
    for (const auto& [jeu, v] : vignettes)
        if (v.contains (e.position))
        {
            // 0.14 (comme le DS) : un clic sur le jeu deja choisi ouvre ses idees
            if (jeu == valeur (processor.apvts, "jeu") && surIdees)
                surIdees (jeu);
            else
                poser (processor.apvts, "jeu", (float) jeu);
            repaint();
            return;
        }
}

void GalerieJeux::mouseMove (const juce::MouseEvent& e)
{
    int s = -1;
    for (const auto& [jeu, v] : vignettes)
        if (v.contains (e.position))
            s = jeu;
    if (lienIdees.contains (e.position))
        s = -2;
    bool main = s != -1 || flecheG.contains (e.position) || flecheD.contains (e.position);
    for (const auto& o : onglets)
        main = main || o.contains (e.position);
    setMouseCursor (main ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (s != survol)
    {
        survol = s;
        repaint();
    }
}

void GalerieJeux::mouseExit (const juce::MouseEvent&)
{
    survol = -1;
    repaint();
}

juce::String GalerieJeux::getTooltip()
{
    if (survol < 0)
        return fr ("Les jeux du rôle, rangés par familles. La vignette montre le motif du jeu sur la grille actuelle.");
    const auto& noms = gen::jeux ((gen::Role) valeur (processor.apvts, "role"));
    return (survol < (int) noms.size() ? fr (noms[(size_t) survol]) : juce::String()) + fr (" : clic pour jouer ce jeu (l'idée garde sa graine).");
}

void GalerieJeux::suivre()
{
    const int r = valeur (processor.apvts, "role"), j = valeur (processor.apvts, "jeu");
    int vus = 0;
    PluginProcessor::Apercu a;
    for (const auto& [jeu, v] : vignettes)
        vus += processor.lireApercuJeu (r, jeu, a) ? 1 : 0;
    if (r != roleFamilles || j != jeuDessine || vus != apercusVus)
    {
        apercusVus = vus;
        repaint();
    }
}

//==============================================================================
juce::Rectangle<float> BandeAvant::place (int k) const
{
    const float w = ((float) getWidth() - (float) (nb - 1) * 6.0f) / (float) nb;
    return { (float) k * (w + 6.0f), 0.0f, w, (float) getHeight() };
}

void BandeAvant::paint (juce::Graphics& g)
{
    const int n = processor.nbIdeesPassees();
    nbVu = n;
    for (int k = 0; k < nb; ++k)
    {
        const auto r = place (k);
        const int idx = n - nb + k; // la plus recente a droite
        g.setColour (c::panel);
        g.fillRoundedRectangle (r, m::corner);
        g.setColour (c::line);
        g.drawRoundedRectangle (r.reduced (0.5f), m::corner, 1.0f);
        PluginProcessor::Apercu a;
        if (idx >= 0 && processor.lireIdeePassee (idx, a))
            dessinerApercu (g, a, r.reduced (6.0f, 6.0f), c::text.withAlpha (0.75f));
    }
}

void BandeAvant::mouseDown (const juce::MouseEvent& e)
{
    const int n = processor.nbIdeesPassees();
    for (int k = 0; k < nb; ++k)
        if (place (k).contains (e.position))
        {
            const int idx = n - nb + k;
            if (idx >= 0)
                processor.revenirA (idx);
            return;
        }
}

juce::String BandeAvant::getTooltip()
{
    return fr ("Avant : les 8 dernières idées (la plus récente à droite). Clic : revenir à cette idée.");
}

void BandeAvant::suivre()
{
    if (processor.nbIdeesPassees() != nbVu)
        repaint();
}

//==============================================================================
LigneInteraction::LigneInteraction (PluginProcessor& p, const juce::String& n, const juce::String& o, const char* idRelation,
                                    const char* idDose, int orb, const juce::String& aide)
    : processor (p), nom (n), origine (o), orbiter (orb)
{
    relation = p.apvts.getParameter (idRelation);
    static const char* noms[3] = { "Ignore", "Suit", "Évite" };
    static const char* aides[3] = { "Ignore : la partie ne s'en occupe pas.",
                                    "Suit : les notes sur ses coups jouent plus fort, les autres plus doux, et quelques notes hors de ses coups se taisent.",
                                    "Évite : les notes qui tombent sur ses coups se taisent toutes (une note longue se décale d'une double croche)." };
    for (int k = 0; k < 3; ++k)
    {
        auto& b = choix[(size_t) k];
        b.setButtonText (fr (noms[k]));
        b.setClickingTogglesState (false);
        b.setTooltip (fr (aides[k]) + " " + aide);
        b.onClick = [this, k] {
            if (relation != nullptr)
            {
                relation->beginChangeGesture();
                relation->setValueNotifyingHost (relation->convertTo0to1 ((float) k));
                relation->endChangeGesture();
            }
            suivre();
        };
        addAndMakeVisible (b);
    }
    juce::ignoreUnused (idDose); // 0.11 (Zomban) : plus de dose a regler, la relation suffit
    dose.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, m::row);
    dose.setTextValueSuffix (" %");
    dose.setTooltip (fr ("La force du lien. Double-clic : valeur d'usine."));

    if (orbiter >= 0)
    {
        pistes.setTooltip (fr ("La piste de l'autre Orbiter à suivre ou à éviter (son nom de piste dans le DAW). Gardée avec le projet."));
        pistes.onChange = [this] {
            const int id = pistes.getSelectedId();
            processor.suivrePiste (orbiter, id <= 1 ? juce::String() : pistes.getItemText (pistes.getSelectedItemIndex()));
        };
        addAndMakeVisible (pistes);
    }
    suivre();
}

void LigneInteraction::suivre()
{
    const int v = relation != nullptr ? juce::roundToInt (relation->convertFrom0to1 (relation->getValue())) : 0;
    for (int k = 0; k < 3; ++k)
        choix[(size_t) k].setToggleState (k == v, juce::dontSendNotification);
    if (orbiter < 0)
        return;
    auto noms = processor.autresOrbiters();
    const auto suivie = processor.pisteSuivie (orbiter);
    if (suivie.isNotEmpty())
        noms.addIfNotAlreadyThere (suivie);
    if (noms != pistesVues || pistes.getNumItems() == 0)
    {
        pistesVues = noms;
        pistes.clear (juce::dontSendNotification);
        pistes.addItem (fr ("Aucune piste"), 1);
        for (int k = 0; k < noms.size(); ++k)
            pistes.addItem (noms[k], k + 2);
    }
    const int id = suivie.isEmpty() ? 1 : noms.indexOf (suivie) + 2;
    if (pistes.getSelectedId() != id)
        pistes.setSelectedId (id, juce::dontSendNotification);
}

void LigneInteraction::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    if (getHeight() >= 2 * hauteur - 4) // 0.16 : fenetre etroite (a droite), sur deux lignes
        r = r.removeFromTop (getHeight() / 2);
    g.setColour (c::text);
    g.setFont (droz::ui::body (14.0f));
    g.drawText (nom, r.removeFromLeft (110), juce::Justification::centredLeft);
    if (orbiter < 0 && getWidth() >= 450) // a droite (etroit) : pas la place pour d'ou vient la source
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.5f));
        g.drawText (origine, r.removeFromLeft (170), juce::Justification::centredLeft);
    }
}

void LigneInteraction::resized()
{
    auto r = getLocalBounds();
    const bool deuxLignes = getHeight() >= 2 * hauteur - 4; // 0.16 : fenetre etroite (a droite)
    auto haut = deuxLignes ? r.removeFromTop (getHeight() / 2) : r;
    haut.removeFromLeft (110);
    auto o = haut.removeFromLeft (orbiter < 0 && getWidth() < 450 ? 0 : juce::jmin (170, haut.getWidth()));
    if (orbiter >= 0)
        pistes.setBounds (o.withSizeKeepingCentre (o.getWidth() - 12, m::row).withX (o.getX()));
    if (! deuxLignes)
        r = haut;
    const int wb = juce::jmin (110, (r.getWidth() - 12) / 3);
    for (auto& b : choix)
    {
        b.setBounds (r.removeFromLeft (wb).withSizeKeepingCentre (wb, m::row));
        r.removeFromLeft (6);
    }
}

//==============================================================================
PadXY::PadXY (PluginProcessor& p, const char* idX, const char* idY, const juce::String& nomX, const juce::String& nomY)
    : processor (p), nx (nomX), ny (nomY)
{
    px = p.apvts.getParameter (idX);
    py = p.apvts.getParameter (idY);
}

void PadXY::paint (juce::Graphics& g)
{
    const auto z = zone();
    g.setColour (c::background);
    g.fillRoundedRectangle (z, m::corner);
    g.setColour (c::line.withAlpha (0.6f));
    for (int k = 1; k < 4; ++k)
    {
        g.drawVerticalLine (juce::roundToInt (z.getX() + z.getWidth() * (float) k / 4.0f), z.getY(), z.getBottom());
        g.drawHorizontalLine (juce::roundToInt (z.getY() + z.getHeight() * (float) k / 4.0f), z.getX(), z.getRight());
    }
    g.setColour (c::line);
    g.drawRoundedRectangle (z.reduced (0.5f), m::corner, 1.0f);
    if (px == nullptr || py == nullptr)
        return;
    const float vx = px->getValue(), vy = py->getValue();
    vuX = vx;
    vuY = vy;
    g.setColour (c::dim);
    g.setFont (droz::ui::body (11.5f));
    auto t = z.reduced (6.0f, 4.0f);
    const auto texte = [] (juce::RangedAudioParameter* prm) {
        const float v = prm->convertFrom0to1 (prm->getValue());
        if (dynamic_cast<juce::AudioParameterInt*> (prm) != nullptr)
            return (v > 0.0f ? "+" : "") + juce::String (juce::roundToInt (v)) + " oct";
        return juce::String (juce::roundToInt (v)) + " %";
    };
    g.drawText (fr ("↑ ") + ny + "  " + texte (py), t.removeFromTop (14.0f), juce::Justification::centredLeft);
    g.drawText (nx + "  " + texte (px) + fr (" →"), t.removeFromBottom (14.0f), juce::Justification::centredRight);
    const juce::Point<float> p (z.getX() + 10.0f + vx * (z.getWidth() - 20.0f), z.getBottom() - 10.0f - vy * (z.getHeight() - 20.0f));
    g.setColour (c::accent.withAlpha (tire ? 0.35f : 0.2f));
    g.fillEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (p));
    g.setColour (c::accent);
    g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (p));
}

void PadXY::regler (juce::Point<float> p)
{
    const auto z = zone();
    if (px == nullptr || py == nullptr)
        return;
    px->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (p.x - z.getX() - 10.0f) / juce::jmax (1.0f, z.getWidth() - 20.0f)));
    py->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (z.getBottom() - 10.0f - p.y) / juce::jmax (1.0f, z.getHeight() - 20.0f)));
    repaint();
}

void PadXY::mouseDown (const juce::MouseEvent& e)
{
    if (px == nullptr || py == nullptr)
        return;
    tire = true;
    px->beginChangeGesture();
    py->beginChangeGesture();
    regler (e.position);
}

void PadXY::mouseDrag (const juce::MouseEvent& e)
{
    if (tire)
        regler (e.position);
}

void PadXY::mouseUp (const juce::MouseEvent&)
{
    if (! tire)
        return;
    tire = false;
    px->endChangeGesture();
    py->endChangeGesture();
    repaint();
}

void PadXY::mouseDoubleClick (const juce::MouseEvent&)
{
    for (auto* prm : { px, py })
        if (prm != nullptr)
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->getDefaultValue());
            prm->endChangeGesture();
        }
    repaint();
}

void PadXY::suivre()
{
    if (px != nullptr && py != nullptr && (px->getValue() != vuX || py->getValue() != vuY))
        repaint();
}

//============================================================================== 0.14 ChoixIdees
ChoixIdees::ChoixIdees (PluginProcessor& p) : processor (p)
{
    setWantsKeyboardFocus (true);
    droz.setButtonText (fr ("Idées Droz"));
    droz.setTooltip (fr ("Des idées du générateur pour ce rôle : chaque carte est un aperçu, un clic la pose."));
    droz.onClick = [this] { source = 0; page = 0; remplir(); };
    mes.setButtonText (fr ("Mes phrases"));
    mes.setTooltip (fr ("Les phrases de la bibliothèque commune (Motifs › Phrase) : ce que tu as gardé, rangé ou capturé."));
    mes.onClick = [this] { source = 1; page = 0; remplir(); };
    autres.setButtonText (fr ("Autres idées ↻"));
    autres.setTooltip (fr ("Douze nouvelles cartes."));
    autres.onClick = [this] { ++page; remplir(); };
    garderB.setButtonText (fr ("Garder"));
    garderB.setTooltip (fr ("Ranger la phrase qui joue dans Mes phrases (bibliothèque commune)."));
    garderB.onClick = [this] { garder(); };
    fermerB.setButtonText (fr ("×"));
    fermerB.setTooltip (fr ("Fermer (Échap, ou un clic en dehors). « Avant » ramène les idées d'avant."));
    fermerB.onClick = [this] { fermer(); };
    jeux.setTooltip (fr ("Les idées d'un seul jeu, ou de tous les jeux du rôle."));
    jeux.onChange = [this] { jeu = jeux.getSelectedId() - 2; page = 0; remplir(); };
    for (juce::Component* b : std::initializer_list<juce::Component*> { &droz, &mes, &autres, &garderB, &fermerB, &jeux })
        addAndMakeVisible (*b);
    droz.setClickingTogglesState (false);
    mes.setClickingTogglesState (false);
}

juce::Rectangle<int> ChoixIdees::fenetre() const
{
    const int w = juce::jmin (getWidth() - 40, 880), h = juce::jmin (getHeight() - 40, 520);
    return juce::Rectangle<int> (w, h).withCentre (getLocalBounds().getCentre());
}

void ChoixIdees::ouvrir (int j)
{
    jeu = j;
    page = 0;
    choisie = -1;
    role = valeur (processor.apvts, "role");
    jeux.clear (juce::dontSendNotification);
    jeux.addItem (fr ("Tous les jeux"), 1);
    const auto& noms = gen::jeux ((gen::Role) role);
    for (int k = 0; k < (int) noms.size(); ++k)
        jeux.addItem (fr (noms[(size_t) k]), k + 2);
    jeux.setSelectedId (jeu + 2, juce::dontSendNotification);
    remplir();
    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
    startTimerHz (20);
}

void ChoixIdees::fermer()
{
    stopTimer();
    setVisible (false);
}

void ChoixIdees::remplir()
{
    choisie = -1;
    droz.setToggleState (source == 0, juce::dontSendNotification);
    mes.setToggleState (source == 1, juce::dontSendNotification);
    jeux.setVisible (source == 0);
    autres.setButtonText (source == 0 ? fr ("Autres idées ↻") : fr ("Page suivante ↻"));
    phrases.clear();
    if (source == 0)
        processor.demanderCartes (jeu, page);
    else
    {
        namespace bi = droz::biblio;
        bi::Filtre f;
        f.type = bi::Type::motifs;
        f.sousCat = bi::sc::phrase;
        f.inclureATrier = true;
        for (const auto& p : bi::chercher (f))
        {
            bi::Phrase ph;
            if (! bi::lirePhrase (p.contenu, ph))
                continue;
            Phrase x;
            x.id = p.id;
            x.nom = juce::String::fromUTF8 (p.nom.c_str());
            juce::StringArray et;
            for (const auto& e : p.etiquettes)
                et.add (juce::String::fromUTF8 (e.c_str()));
            x.detail = et.joinIntoString (fr (" · "));
            int bas = 127, haut = -127;
            for (const auto& n : ph.notes)
            {
                bas = juce::jmin (bas, n.hauteur);
                haut = juce::jmax (haut, n.hauteur);
            }
            const float etendue = (float) juce::jmax (6, haut - bas), lg = (float) juce::jmax (1, ph.longueur);
            for (const auto& n : ph.notes)
            {
                auto& a = x.apercu;
                if (a.nb >= (int) a.x.size())
                    break;
                a.x[(size_t) a.nb] = (float) n.debut / lg;
                a.l[(size_t) a.nb] = juce::jmax (0.004f, (float) n.duree / lg);
                a.y[(size_t) a.nb] = (float) (n.hauteur - bas) / etendue * 0.8f + 0.1f;
                ++a.nb;
            }
            phrases.push_back (std::move (x));
        }
        if (page * PluginProcessor::nbCartes >= (int) phrases.size())
            page = 0;
    }
    repaint();
}

void ChoixIdees::timerCallback()
{
    if (valeur (processor.apvts, "role") != role)
    {
        fermer(); // un autre role : ses idees ne sont plus les memes
        return;
    }
    if (source == 0)
        repaint (fenetre());
}

void ChoixIdees::resized()
{
    auto f = fenetre().reduced (16);
    auto h = f.removeFromTop (m::row + 4);
    fermerB.setBounds (h.removeFromRight (m::row + 4));
    h.removeFromRight (8);
    garderB.setBounds (h.removeFromRight (90));
    h.removeFromRight (8);
    autres.setBounds (h.removeFromRight (150));
    h.removeFromRight (8);
    h.removeFromLeft (230); // titre
    droz.setBounds (h.removeFromLeft (110));
    h.removeFromLeft (4);
    mes.setBounds (h.removeFromLeft (120));
    h.removeFromLeft (8);
    jeux.setBounds (h.removeFromLeft (juce::jmin (200, h.getWidth())));
}

juce::Rectangle<float> ChoixIdees::carte (int k) const
{
    auto f = fenetre().reduced (16).toFloat();
    f.removeFromTop ((float) m::row + 4.0f + 12.0f);
    const float gap = 10.0f, w = (f.getWidth() - 3.0f * gap) / 4.0f, h = (f.getHeight() - 2.0f * gap) / 3.0f;
    return { f.getX() + (float) (k % 4) * (w + gap), f.getY() + (float) (k / 4) * (h + gap), w, h };
}

int ChoixIdees::carteA (juce::Point<float> p) const
{
    for (int k = 0; k < PluginProcessor::nbCartes; ++k)
        if (carte (k).contains (p))
            return k;
    return -1;
}

void ChoixIdees::paint (juce::Graphics& g)
{
    g.fillAll (c::background.withAlpha (0.6f)); // le fond : un clic ferme
    const auto f = fenetre().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (f, m::corner);
    g.setColour (c::line);
    g.drawRoundedRectangle (f.reduced (0.5f), m::corner, 1.0f);
    const auto& noms = gen::jeux ((gen::Role) juce::jmax (0, role));
    {
        auto t = f.reduced (16.0f).removeFromTop ((float) m::row + 4.0f).removeFromLeft (222.0f);
        g.setColour (c::text);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (fr ("CHOISIR UNE IDÉE · ") + droz::ui::upper (processor.apvts.getParameter ("role")->getCurrentValueAsText()), t, juce::Justification::centredLeft);
    }
    for (int k = 0; k < PluginProcessor::nbCartes; ++k)
    {
        const auto r = carte (k);
        juce::String nom, detail;
        PluginProcessor::Apercu a;
        bool pret = false;
        if (source == 0)
        {
            PluginProcessor::Carte x;
            if (processor.lireCarte (k, x))
            {
                pret = true;
                a = x.apercu;
                nom = x.jeu < (int) noms.size() ? fr (noms[(size_t) x.jeu]) : juce::String();
                detail = fr ("idée ") + juce::String (page * PluginProcessor::nbCartes + k + 1);
            }
        }
        else
        {
            const int i = page * PluginProcessor::nbCartes + k;
            if (i >= (int) phrases.size())
                continue;
            pret = true;
            a = phrases[(size_t) i].apercu;
            nom = phrases[(size_t) i].nom;
            detail = phrases[(size_t) i].detail;
        }
        const bool choix = k == choisie;
        g.setColour (c::background);
        g.fillRoundedRectangle (r, m::corner);
        g.setColour (choix ? c::accent : (k == survol ? c::dim : c::line));
        g.drawRoundedRectangle (r.reduced (0.5f), m::corner, choix ? 1.5f : 1.0f);
        auto in = r.reduced (10.0f, 8.0f);
        auto bas = in.removeFromBottom (30.0f);
        if (pret)
            dessinerApercu (g, a, in.reduced (0.0f, 4.0f), choix ? c::accent : c::text.withAlpha (0.8f));
        else
        {
            g.setColour (c::line);
            g.drawText (juce::String::fromUTF8 ("…"), in, juce::Justification::centred);
        }
        g.setColour (choix ? c::text : c::text.withAlpha (0.85f));
        g.setFont (droz::ui::body (12.5f));
        g.drawFittedText (nom, bas.removeFromTop (15.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
        g.setColour (c::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawFittedText (detail, bas.toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
    }
    if (source == 1 && phrases.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (fr ("Pas encore de phrase dans la bibliothèque : « Garder » range celle qui joue."),
                          f.reduced (40.0f).toNearestInt(), juce::Justification::centred, 2);
    }
}

void ChoixIdees::poser (int k)
{
    if (source == 0)
    {
        PluginProcessor::Carte x;
        if (k == choisie || ! processor.lireCarte (k, x))
            return; // un double-clic ne pose pas deux fois
        processor.choisirCarte (x.jeu, x.graine, x.mutation);
        choisie = k;
    }
    else
    {
        const int i = page * PluginProcessor::nbCartes + k;
        if (k == choisie || i >= (int) phrases.size())
            return;
        if (auto p = droz::biblio::trouver (phrases[(size_t) i].id))
        {
            const auto m = orbiter_presets::charger (processor, *p);
            if (surMessage)
                surMessage (m);
            choisie = k;
        }
    }
    repaint();
}

void ChoixIdees::mouseDown (const juce::MouseEvent& e)
{
    if (! fenetre().contains (e.getPosition()))
    {
        fermer();
        return;
    }
    if (const int k = carteA (e.position); k >= 0)
        poser (k);
}

void ChoixIdees::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (carteA (e.position) >= 0) // le premier clic l'a deja posee
        fermer();
}

void ChoixIdees::mouseMove (const juce::MouseEvent& e)
{
    const int k = carteA (e.position);
    setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (k != survol)
    {
        survol = k;
        repaint (fenetre());
    }
}

bool ChoixIdees::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        fermer();
        return true;
    }
    return false;
}

void ChoixIdees::garder()
{
    namespace bi = droz::biblio;
    auto p = orbiter_presets::fabriquer (processor, bi::sc::phrase);
    juce::String m;
    if (! p)
        m = fr ("Rien à garder : l'idée n'est pas encore écrite.");
    else
    {
        p->etiquettes.push_back ("gardé");
        m = bi::enregistrer (*p) ? fr ("Gardé dans Mes phrases : ") + juce::String::fromUTF8 (p->nom.c_str())
                                 : fr ("Impossible d'écrire dans la bibliothèque.");
    }
    if (surMessage)
        surMessage (m);
    if (source == 1)
        remplir();
}

//============================================================================== 0.14 BoutonForce
BoutonForce::BoutonForce (PluginProcessor& p) : prm (p.apvts.getParameter ("force_globale"))
{
    setTooltip (fr ("Vélocité de toutes les notes : glisser vers la droite (ou le haut) pour jouer plus fort, molette = 5 %, Maj = réglage fin, double-clic = 100 % (les vélocités telles qu'écrites)."));
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

void BoutonForce::regler (float v)
{
    if (prm != nullptr)
        prm->setValueNotifyingHost (prm->convertTo0to1 (juce::jlimit (25.0f, 200.0f, std::round (v))));
    repaint();
}

void BoutonForce::paint (juce::Graphics& g)
{
    const auto z = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (c::panel);
    g.fillRoundedRectangle (z, m::corner);
    if (prm == nullptr)
        return;
    const float v = prm->convertFrom0to1 (prm->getValue());
    vu = v;
    g.setColour (c::accent.withAlpha (0.35f));
    g.fillRoundedRectangle (z.withWidth (z.getWidth() * (v - 25.0f) / 175.0f), m::corner);
    // le repere des 100 % : un petit trait en bas
    g.setColour (c::dim);
    g.drawVerticalLine (juce::roundToInt (z.getX() + z.getWidth() * 75.0f / 175.0f), z.getBottom() - 5.0f, z.getBottom() - 1.0f);
    g.setColour (std::abs (v - 100.0f) < 0.5f ? c::line : c::accent);
    g.drawRoundedRectangle (z, m::corner, 1.0f);
    g.setColour (c::text);
    g.setFont (droz::ui::caps (10.5f));
    g.drawText (fr ("VÉLOCITÉ ") + juce::String (juce::roundToInt (v)) + " %", z, juce::Justification::centred);
}

void BoutonForce::mouseDown (const juce::MouseEvent&)
{
    if (prm == nullptr)
        return;
    depart = prm->convertFrom0to1 (prm->getValue());
    prm->beginChangeGesture();
}

void BoutonForce::mouseDrag (const juce::MouseEvent& e)
{
    const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
    regler (depart + d * (e.mods.isShiftDown() ? 0.2f : 1.0f));
}

void BoutonForce::mouseUp (const juce::MouseEvent&)
{
    if (prm != nullptr)
        prm->endChangeGesture();
}

void BoutonForce::mouseDoubleClick (const juce::MouseEvent&)
{
    if (prm == nullptr)
        return;
    regler (100.0f); // le geste ouvert par mouseDown est ferme par mouseUp
}

void BoutonForce::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (prm == nullptr || w.deltaY == 0.0f)
        return;
    prm->beginChangeGesture();
    regler (prm->convertFrom0to1 (prm->getValue()) + (w.deltaY > 0.0f ? 5.0f : -5.0f));
    prm->endChangeGesture();
}

void BoutonForce::suivre()
{
    if (prm != nullptr && std::abs (prm->convertFrom0to1 (prm->getValue()) - vu) > 0.25f)
        repaint();
}

void BoutonOutil::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    g.setColour (on ? c::accent : c::background.brighter (appui ? 0.02f : 0.08f));
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (on ? c::accent : (survol ? c::accent : c::line));
    g.drawRoundedRectangle (r, m::corner, 1.0f);
    const auto encre = on ? c::background : (isEnabled() ? c::text : c::dim);
    auto icone = r;
    if (touche.isNotEmpty())
    {
        g.setColour (on ? c::background.withAlpha (0.75f) : c::dim);
        g.setFont (droz::ui::caps (8.5f));
        g.drawText (touche, r.reduced (4.0f, 2.0f).removeFromTop (10.0f), juce::Justification::topLeft);
    }
    const float s = juce::jmin (icone.getHeight(), icone.getWidth()) * 0.62f / 24.0f;
    const auto place = juce::AffineTransform::translation (-12.0f, -12.0f).scaled (s).translated (icone.getCentreX(), icone.getCentreY());
    const juce::PathStrokeType trait (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (encre);
    switch (sorte)
    {
        case 0: // fleche de selection (comme Biocycles)
            g.fillPath (juce::Drawable::parseSVGPath ("M5.5 3l13 8-6 1.5L9.5 19z"), place);
            break;
        case 1: // crayon (comme Biocycles)
            g.strokePath (juce::Drawable::parseSVGPath ("M4 20l1.2-4.8L15.8 4.6a2 2 0 0 1 2.8 0l.8.8a2 2 0 0 1 0 2.8L8.8 18.8zM14 6.4l3.6 3.6"), trait, place);
            break;
        case 2: // gomme : un bloc penche, sa pointe pleine, la ligne effacee dessous
            g.strokePath (juce::Drawable::parseSVGPath ("M9 19l-4.2-4.2a1.6 1.6 0 0 1 0-2.3L13 4.3a1.6 1.6 0 0 1 2.3 0l4.4 4.4a1.6 1.6 0 0 1 0 2.3L12 19zM9 19h11"), trait, place);
            g.fillPath (juce::Drawable::parseSVGPath ("M4.8 14.8a1.6 1.6 0 0 1 0-2.3L8.6 8.7l6.7 6.7L11.6 19H9z"), place);
            break;
        case 3: // annuler : fleche courbe vers la gauche
        case 4: // retablir : la meme, retournee
        {
            auto p = juce::Drawable::parseSVGPath ("M9 7L4.5 11.5 9 16M5 11.5h9.5a5 5 0 0 1 0 10H12");
            const auto t = sorte == 4 ? juce::AffineTransform::scale (-1.0f, 1.0f, 12.0f, 12.0f).followedBy (place) : place;
            g.strokePath (p, trait, t);
            break;
        }
        case 5: // copier : deux feuilles
            g.strokePath (juce::Drawable::parseSVGPath ("M9 8h9.5a1.5 1.5 0 0 1 1.5 1.5V19a1.5 1.5 0 0 1-1.5 1.5H9A1.5 1.5 0 0 1 7.5 19V9.5A1.5 1.5 0 0 1 9 8zM4 15.5V5a1.5 1.5 0 0 1 1.5-1.5H15"), trait, place);
            break;
        case 7: // velocite : trois barres de hauteurs differentes, comme les notes de la grille
            g.fillRoundedRectangle (juce::Rectangle<float> (5.0f, 13.0f, 3.2f, 7.0f).transformedBy (place), 1.0f);
            g.fillRoundedRectangle (juce::Rectangle<float> (10.4f, 6.0f, 3.2f, 14.0f).transformedBy (place), 1.0f);
            g.fillRoundedRectangle (juce::Rectangle<float> (15.8f, 10.0f, 3.2f, 10.0f).transformedBy (place), 1.0f);
            break;
        default: // coller : la planchette et sa feuille
            g.strokePath (juce::Drawable::parseSVGPath ("M8.5 5H6.5A1.5 1.5 0 0 0 5 6.5v13A1.5 1.5 0 0 0 6.5 21h11a1.5 1.5 0 0 0 1.5-1.5v-13A1.5 1.5 0 0 0 17.5 5h-2M9 3.5h6v3H9zM8.5 11.5h7M8.5 15.5h5"), trait, place);
            break;
    }
}

void VoyantVel::paint (juce::Graphics& g)
{
    const int v = lire ? lire() : 100;
    auto z = getLocalBounds().toFloat();
    g.setFont (droz::ui::caps (10.5f));
    g.setColour (isMouseOverOrDragging() ? c::text : c::dim);
    const auto mot = fr ("VÉL");
    const float lm = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), mot) + 8.0f;
    g.drawText (mot, z.removeFromLeft (lm), juce::Justification::centredLeft);
    // la valeur, et sa barre comme les notes de la grille
    auto barre = z.removeFromRight (8.0f).reduced (1.0f, 4.0f);
    g.setColour (c::line);
    g.fillRoundedRectangle (barre, 1.0f);
    g.setColour (c::text);
    g.fillRoundedRectangle (barre.withTop (barre.getBottom() - barre.getHeight() * (float) v / 127.0f), 1.0f);
    g.drawText (juce::String (v), z.withTrimmedRight (4.0f), juce::Justification::centredRight);
}

void VoyantVel::mouseDown (const juce::MouseEvent&) { depart = lire ? lire() : 100; }

void VoyantVel::mouseDrag (const juce::MouseEvent& e)
{
    if (regler)
        regler (juce::jlimit (1, 127, depart - juce::roundToInt ((float) e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 0.2f : 0.8f))));
    repaint();
}

void VoyantVel::mouseDoubleClick (const juce::MouseEvent&)
{
    if (regler)
        regler (100);
    repaint();
}

void VoyantVel::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (regler && lire)
        regler (juce::jlimit (1, 127, lire() + (w.deltaY > 0 ? 5 : -5)));
    repaint();
}
