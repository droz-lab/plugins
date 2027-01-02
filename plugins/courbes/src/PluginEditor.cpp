#include "PluginEditor.h"
#include "Presets.h"

namespace
{
// Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

constexpr float rayonPoint = 5.0f;
constexpr float rayonPrise = 9.0f;
constexpr float taillePoignee = 8.0f;
constexpr size_t maxHistorique = 100;
} // namespace

std::unique_ptr<PluginEditor::Etat> PluginEditor::pressePapier;

//==============================================================================
//==============================================================================
BoutonOnglet::BoutonOnglet (int i) : juce::Button ("Onglet " + juce::String (i + 1)), index (i)
{
    setClickingTogglesState (false);
}

void BoutonOnglet::setInfos (bool a, int c, bool e, bool v, float val, const juce::String& ci, bool s, const juce::String& fam,
                            float po, std::pair<float, float> pl)
{
    if (a != actif || c != cc || e != evolution || v != visible || std::abs (val - valeur) > 0.004f || ci != cible || s != sortieCc || fam != famille
        || std::abs (po - potard) > 0.002f || pl != plage)
    {
        potard = po;
        plage = pl;
        famille = fam;
        cible = ci;
        sortieCc = s;
        actif = a;
        cc = c;
        evolution = e;
        visible = v;
        valeur = val;
        repaint();
    }
}

void BoutonTous::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    juce::TextButton::paintButton (g, survol, appui);
    if (! barre)
        return;
    const auto police = getLookAndFeel().getTextButtonFont (*this, getHeight());
    const float w = juce::GlyphArrangement::getStringWidth (police, getButtonText());
    const auto c = getLocalBounds().toFloat().getCentre();
    g.setColour (findColour (getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId));
    g.drawLine (c.x - w * 0.5f - 3.0f, c.y, c.x + w * 0.5f + 3.0f, c.y, 1.5f);
}

void BoutonOnglet::paintButton (juce::Graphics& g, bool survol, bool)
{
    // Carte de courbe : pastille de sa couleur, numero, reglage pilote, valeur en cours.
    const auto couleur = palette::onglet (index);
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool choisi = getToggleState();
    g.setColour (palette::panneau);
    g.fillRoundedRectangle (r, droz::ui::metrics::corner);
    g.setColour (choisi ? palette::texteDoux : (survol ? palette::grilleForte.brighter (0.2f) : palette::grilleForte));
    g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
    if (choisi)
    {
        g.setColour (couleur);
        g.fillRect (r.withHeight (2.0f).reduced (droz::ui::metrics::corner, 0.0f));
    }

    auto contenu = r.reduced (8.0f, 5.0f);
    contenu.removeFromRight (52.0f + 34.0f); // potard (0.12), V / S / M et fermer
    contenu.removeFromBottom (6.0f); // mini-barre
    // v1.0 : le specimen de la courbe, puis numero et famille.
    const auto icone = contenu.removeFromLeft (26.0f);
    specimens::dessiner (g, index, icone.getCentre(), 24.0f, 0.0f, actif ? couleur : couleur.withAlpha (0.35f), 1.4f);
    contenu.removeFromLeft (6.0f);
    auto ligne = contenu.removeFromTop (contenu.getHeight() * 0.5f);
    g.setColour (actif ? palette::texte : palette::texteDoux);
    g.setFont (droz::ui::body (13.0f).boldened());
    g.drawText (juce::String (index + 1) + juce::String::fromUTF8 (" · ") + famille, ligne, juce::Justification::centredLeft, true);
    g.setFont (droz::ui::body (11.0f));
    g.setColour (cible.isNotEmpty() ? palette::texte : palette::texteDoux);
    juce::String bas = cible.isNotEmpty() ? cible : juce::String::fromUTF8 ("Aucune cible : Map");
    if (sortieCc)
        bas = "CC " + juce::String (cc) + (cible.isNotEmpty() ? "  ·  " + cible : juce::String());
    if (! actif)
        bas = juce::String::fromUTF8 ("muet");
    g.drawText (bas, contenu, juce::Justification::centredLeft, true);
    if (valeur >= 0.0f)
    {
        // Mini-barre : la valeur en cours.
        auto barre = r.reduced (8.0f, 0.0f).removeFromBottom (4.0f).translated (0.0f, -4.0f);
        barre.setRight (getWidth() - 56.0f - 34.0f);
        g.setColour (palette::grilleForte);
        g.fillRect (barre);
        // 0.19 : la plage en clair, du potard a la valeur en plein, et le potard en repere.
        const auto troncon = [&barre] (float a, float b) { return juce::Rectangle<float>::leftTopRightBottom (barre.getX() + barre.getWidth() * juce::jmin (a, b), barre.getY(),
                                                                                                              barre.getX() + barre.getWidth() * juce::jmax (a, b), barre.getBottom()); };
        g.setColour (couleur.withAlpha (0.35f));
        g.fillRect (troncon (plage.first, plage.second));
        g.setColour (couleur);
        g.fillRect (troncon (potard, valeur));
        g.setColour (palette::texte);
        g.fillRect (juce::Rectangle<float> (2.0f, 8.0f).withCentre ({ barre.getX() + barre.getWidth() * potard, barre.getCentreY() }));
    }
}

//==============================================================================
void MiniVue::setCourbe (const courbes::Courbe* c, juce::Colour col, const juce::String& t)
{
    vide = c == nullptr;
    if (c != nullptr)
        courbe = *c;
    couleur = col;
    titre = t;
    repaint();
}

void MiniVue::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (palette::panneauClair);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (palette::texteDoux);
    g.setFont (droz::ui::body (11.0f));
    if (titre.isNotEmpty())
        g.drawText (titre, r.removeFromTop (15.0f).reduced (6.0f, 0.0f), juce::Justification::centredLeft);
    const auto z = r.reduced (6.0f, 4.0f);
    if (vide)
    {
        g.drawText ("-", z, juce::Justification::centred);
        return;
    }
    juce::Path p;
    const int n = juce::jmax (2, juce::roundToInt (z.getWidth()));
    for (int i = 0; i <= n; ++i)
    {
        const float x = static_cast<float> (i) / static_cast<float> (n);
        const juce::Point<float> e { z.getX() + x * z.getWidth(), z.getBottom() - courbe.valeur (juce::jmin (x, 0.99999f)) * z.getHeight() };
        if (i == 0)
            p.startNewSubPath (e);
        else
            p.lineTo (e);
    }
    g.setColour (couleur);
    g.strokePath (p, juce::PathStrokeType (1.6f));
}

//==============================================================================
VueCourbe::VueCourbe()
{
    setWantsKeyboardFocus (true);
    setTooltip (T ("Glisser un point : le déplacer. Glisser sur une ligne : la courber. Glisser dans le vide : sélectionner.\n"
                   "Sélection : glisser pour déplacer, tirer les poignées du cadre pour étirer. Suppr : effacer. Ctrl+A : tout.\n"
                   "Double-clic : ajouter ou supprimer un point. Clic droit sur un point : forme du segment. Maj : sans aimant."));
    calques[0].visible = calques[0].modifiable = true;
}

void VueCourbe::setCourbe (int t, const courbes::Courbe& c)
{
    calques[static_cast<size_t> (t)].courbe = c;
    survole = saisi = {};
    repaint();
}

void VueCourbe::setCalque (int t, bool visible, bool modifiable)
{
    auto& c = calques[static_cast<size_t> (t)];
    if (c.visible == visible && c.modifiable == (visible && modifiable))
        return;
    c.visible = visible;
    c.modifiable = visible && modifiable;
    if (! c.modifiable)
        for (int i = 0; i < c.courbe.taille(); ++i)
            c.courbe.point (i).choisi = false;
    repaint();
}

void VueCourbe::setActif (int t)
{
    actif = juce::jlimit (0, nombreOnglets - 1, t);
    repaint();
}

void VueCourbe::setJouee (const courbes::Courbe* c)
{
    afficheJouee = c != nullptr;
    if (c != nullptr)
        jouee = *c;
    repaint();
}

void VueCourbe::setLecture (int t, float phase)
{
    calques[static_cast<size_t> (t)].lecture = phase;
    repaint();
}

void VueCourbe::setGrille (double c, double parTemps, double parMesure)
{
    cases = juce::jlimit (1.0, 512.0, c);
    casesParTemps = juce::jmax (1.0e-3, parTemps);
    casesParMesure = juce::jmax (1.0e-3, parMesure);
    repaint();
}

int VueCourbe::nombreChoisis() const noexcept
{
    int n = 0;
    for (const auto& c : calques)
        for (int i = 0; i < c.courbe.taille(); ++i)
            n += c.courbe.point (i).choisi ? 1 : 0;
    return n;
}

uint32_t VueCourbe::masqueChoisis() const noexcept
{
    uint32_t m = 0;
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto& c = calques[static_cast<size_t> (t)].courbe;
        for (int i = 0; i < c.taille(); ++i)
            if (c.point (i).choisi)
                m |= 1u << t;
    }
    return m;
}

void VueCourbe::toutDeselectionner()
{
    for (auto& c : calques)
        for (int i = 0; i < c.courbe.taille(); ++i)
            c.courbe.point (i).choisi = false;
}

juce::Rectangle<float> VueCourbe::zone() const
{
    return getLocalBounds().toFloat().reduced (14.0f, 16.0f);
}

juce::Point<float> VueCourbe::versEcran (float x, float y) const
{
    const auto z = zone();
    return { z.getX() + x * z.getWidth(), z.getBottom() - y * z.getHeight() };
}

juce::Point<float> VueCourbe::versCourbe (juce::Point<float> e) const
{
    const auto z = zone();
    return { (e.x - z.getX()) / z.getWidth(), (z.getBottom() - e.y) / z.getHeight() };
}

float VueCourbe::aimanterX (float x, const juce::ModifierKeys& mods) const
{
    if (aimant == mods.isShiftDown())
        return x;
    const float n = static_cast<float> (cases);
    return std::round (x * n) / n;
}

float VueCourbe::aimanterY (float y, const juce::ModifierKeys& mods) const
{
    if (aimant == mods.isShiftDown())
        return y;
    return std::round (y * 16.0f) / 16.0f;
}

VueCourbe::Ref VueCourbe::pointSous (juce::Point<float> e) const
{
    Ref meilleur;
    float distance = rayonPrise;
    // L'onglet principal passe en premier a distance egale.
    for (int k = 0; k < nombreOnglets; ++k)
    {
        const int t = (actif + k) % nombreOnglets;
        const auto& c = calques[static_cast<size_t> (t)];
        if (! c.modifiable)
            continue;
        for (int i = 0; i < c.courbe.taille(); ++i)
        {
            const auto& p = c.courbe.point (i);
            const float d = versEcran (p.x, p.y).getDistanceFrom (e);
            if (d < distance - (meilleur.valide() ? 0.01f : 0.0f))
            {
                distance = d;
                meilleur = { t, i };
            }
        }
    }
    return meilleur;
}

int VueCourbe::segmentSous (const courbes::Courbe& c, float x)
{
    int i = c.taille() - 1;
    for (int k = 0; k < c.taille(); ++k)
        if (c.point (k).x > x)
        {
            i = k - 1;
            break;
        }
    return i < 0 ? c.taille() - 1 : i;
}

int VueCourbe::courbeSous (juce::Point<float> e) const
{
    const float x = juce::jlimit (0.0f, 0.99999f, versCourbe (e).x);
    int meilleur = -1;
    float distance = 7.0f;
    for (int k = 0; k < nombreOnglets; ++k)
    {
        const int t = (actif + k) % nombreOnglets;
        const auto& c = calques[static_cast<size_t> (t)];
        if (! c.modifiable || c.courbe.taille() < 2)
            continue;
        const float d = std::abs (versEcran (x, c.courbe.valeur (x)).y - e.y);
        if (d < distance)
        {
            distance = d;
            meilleur = t;
        }
    }
    return meilleur;
}

juce::Rectangle<float> VueCourbe::boiteSelection (const std::array<Calque, nombreOnglets>& cs) const
{
    float x0 = 2.0f, x1 = -1.0f, y0 = 2.0f, y1 = -1.0f;
    for (const auto& c : cs)
        for (int i = 0; i < c.courbe.taille(); ++i)
            if (c.courbe.point (i).choisi)
            {
                const auto& p = c.courbe.point (i);
                x0 = juce::jmin (x0, p.x);
                x1 = juce::jmax (x1, p.x);
                y0 = juce::jmin (y0, p.y);
                y1 = juce::jmax (y1, p.y);
            }
    if (x1 < x0)
        return {};
    return { x0, y0, x1 - x0, y1 - y0 };
}

juce::Rectangle<float> VueCourbe::boiteEcran() const
{
    if (nombreChoisis() < 2)
        return {};
    const auto b = boiteSelection (calques);
    const auto a = versEcran (b.getX(), b.getBottom()), c = versEcran (b.getRight(), b.getY());
    return juce::Rectangle<float> (a, c).expanded (8.0f);
}

int VueCourbe::poigneeSous (juce::Point<float> e) const
{
    const auto b = boiteEcran();
    if (b.isEmpty() || ! b.expanded (taillePoignee).contains (e))
        return aucune;
    int p = aucune;
    if (std::abs (e.x - b.getX()) < taillePoignee) p |= gauche;
    if (std::abs (e.x - b.getRight()) < taillePoignee) p |= droite;
    if (std::abs (e.y - b.getY()) < taillePoignee) p |= haut;
    if (std::abs (e.y - b.getBottom()) < taillePoignee) p |= bas;
    return p;
}

void VueCourbe::debut()
{
    if (! dejaNote && onDebutModif)
        onDebutModif();
    dejaNote = true;
}

void VueCourbe::modifie (uint32_t masque)
{
    repaint();
    if (onModif && masque != 0)
        onModif (masque);
}

void VueCourbe::supprimerSelection()
{
    const auto masque = masqueChoisis();
    if (masque == 0)
        return;
    debut();
    for (auto& c : calques)
        for (int i = c.courbe.taille(); --i >= 0;)
            if (c.courbe.point (i).choisi && c.courbe.taille() > 2)
                c.courbe.retirer (i);
    dejaNote = false;
    modifie (masque);
}

juce::Path VueCourbe::chemin (const courbes::Courbe& c) const
{
    juce::Path trait;
    const auto z = zone();
    const int largeur = juce::jmax (2, juce::roundToInt (z.getWidth()));
    for (int px = 0; px <= largeur; ++px)
    {
        const float x = static_cast<float> (px) / static_cast<float> (largeur);
        const auto e = versEcran (x, c.valeur (juce::jmin (x, 0.99999f)));
        if (px == 0)
            trait.startNewSubPath (e);
        else
            trait.lineTo (e);
    }
    return trait;
}

void VueCourbe::setSortie (const Sortie& s)
{
    if (s == sortie)
        return;
    sortie = s;
    repaint();
}

juce::Path VueCourbe::cheminSortie (const courbes::Courbe& c) const
{
    // Meme chaine que le fil audio : position + decalage -> courbe -> tilt -> autour du potard -> lissage (un pole).
    constexpr int n = 600;
    std::array<float, n> v {};
    for (int i = 0; i < n; ++i)
    {
        const float x = (static_cast<float> (i) + 0.5f) / static_cast<float> (n);
        const float brut = courbes::tilter (c.valeur (x + sortie.decalage), sortie.tilt);
        v[static_cast<size_t> (i)] = relatif::borne (sortie.potard + relatif::ecart (brut, sortie.moins, sortie.plus, sortie.amount), 0.0f, 1.0f);
    }
    if (sortie.lissage > 1.0e-5f)
    {
        const float a = std::exp (-1.0f / (sortie.lissage * static_cast<float> (n)));
        float y = v[n - 1];
        for (int tour = 0; tour < 3; ++tour) // le cycle boucle : quelques tours pour le regime etabli
            for (int i = 0; i < n; ++i)
            {
                y = v[static_cast<size_t> (i)] + a * (y - v[static_cast<size_t> (i)]);
                if (tour == 2)
                    v[static_cast<size_t> (i)] = y;
            }
    }
    juce::Path p;
    for (int i = 0; i < n; ++i)
    {
        const auto e = versEcran ((static_cast<float> (i) + 0.5f) / static_cast<float> (n), v[static_cast<size_t> (i)]);
        if (i == 0)
            p.startNewSubPath (e);
        else
            p.lineTo (e);
    }
    return p;
}

void VueCourbe::paint (juce::Graphics& g)
{
    const auto z = zone();
    const auto couleur = palette::onglet (actif);
    g.setColour (palette::panneau);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);

    // Grille de l'onglet principal : cases fines, temps plus marques, mesures encore plus.
    const int nb = juce::jmin (256, static_cast<int> (std::ceil (cases - 1.0e-6)));
    for (int i = 0; i <= nb; ++i)
    {
        const double k = static_cast<double> (i);
        if (k > cases + 1.0e-6)
            break;
        const auto multiple = [k] (double m) { const double q = k / m; return std::abs (q - std::round (q)) < 1.0e-4; };
        const float x = z.getX() + z.getWidth() * static_cast<float> (k / cases);
        g.setColour (multiple (casesParMesure) ? palette::grilleMesure : multiple (casesParTemps) ? palette::grilleForte : palette::grille);
        g.drawVerticalLine (juce::roundToInt (x), z.getY(), z.getBottom());
    }
    for (int i = 0; i <= 4; ++i)
    {
        const float y = z.getY() + z.getHeight() * static_cast<float> (i) / 4.0f;
        g.setColour (i % 2 == 0 ? palette::grilleForte : palette::grille);
        g.drawHorizontalLine (juce::roundToInt (y), z.getX(), z.getRight());
    }

    // Autres courbes visibles (affichage multicourbe) : traits fins dans leur couleur.
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const auto& c = calques[static_cast<size_t> (t)];
        if (t == actif || ! c.visible)
            continue;
        const auto col = palette::onglet (t);
        g.setColour (col.withAlpha (0.75f));
        g.strokePath (chemin (c.courbe), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const auto tete = versEcran (c.lecture, c.courbe.valeur (c.lecture));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (tete));
    }

    // Courbe principale, remplie.
    const auto& principale = calques[static_cast<size_t> (actif)].courbe;
    const auto trait = chemin (principale);
    juce::Path remplissage (trait);
    remplissage.lineTo (z.getRight(), z.getBottom());
    remplissage.lineTo (z.getX(), z.getBottom());
    remplissage.closeSubPath();
    g.setColour (couleur.withAlpha (afficheJouee ? 0.06f : 0.12f));
    g.fillPath (remplissage);
    g.setColour (couleur.withAlpha (afficheJouee ? 0.45f : 1.0f));
    g.strokePath (trait, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (afficheJouee)
    {
        g.setColour (palette::lecture.withAlpha (0.9f));
        g.strokePath (chemin (jouee), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const auto& lue = afficheJouee ? jouee : principale;

    // v0.8 : la sortie reelle (decalee, penchee, bornee, lissee), en trait clair par-dessus la courbe dessinee.
    const float bas = sortie.potard + sortie.amount * sortie.moins, haut = sortie.potard + sortie.amount * sortie.plus;
    const bool sortieNeutre = std::abs (sortie.decalage) < 1.0e-4f && std::abs (bas) < 1.0e-3f && std::abs (haut - 1.0f) < 1.0e-3f
                              && std::abs (sortie.tilt) < 1.0e-4f && sortie.lissage < 2.0e-3f;
    if (! sortieNeutre)
    {
        for (const float niveau : { bas, haut })
        {
            const float y = versEcran (0.0f, relatif::borne (niveau, 0.0f, 1.0f)).y;
            g.setColour (palette::lecture.withAlpha (0.35f));
            const float tirets[] = { 6.0f, 4.0f };
            g.drawDashedLine ({ z.getX(), y, z.getRight(), y }, tirets, 2, 1.0f);
        }
        g.setColour (palette::accent.withAlpha (0.5f)); // 0.19 : le potard
        g.drawHorizontalLine (juce::roundToInt (versEcran (0.0f, sortie.potard).y), z.getX(), z.getRight());
        g.setColour (palette::lecture.withAlpha (0.95f));
        g.strokePath (cheminSortie (lue), juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (palette::texteDoux);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (juce::String::fromUTF8 ("trait clair : ce qui sort  ·  ligne orange : le potard"),
                    z.reduced (8.0f, 4.0f).removeFromBottom (14.0f), juce::Justification::bottomRight, false);
    }

    // Tete de lecture de l'onglet principal.
    const float lecture = calques[static_cast<size_t> (actif)].lecture;
    const auto tete = versEcran (lecture, lue.valeur (lecture));
    g.setColour (palette::accent.withAlpha (0.6f));
    g.drawVerticalLine (juce::roundToInt (tete.x), z.getY(), z.getBottom());
    g.setColour (palette::accent);
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (tete));

    // Points des courbes modifiables (le principal par-dessus).
    for (int k = nombreOnglets; --k >= 0;)
    {
        const int t = (actif + k) % nombreOnglets;
        const auto& c = calques[static_cast<size_t> (t)];
        if (! c.modifiable)
            continue;
        const auto col = palette::onglet (t);
        const float base = t == actif ? rayonPoint : rayonPoint - 1.0f;
        for (int i = 0; i < c.courbe.taille(); ++i)
        {
            const auto& p = c.courbe.point (i);
            const auto e = versEcran (p.x, p.y);
            const bool actifPoint = (survole.t == t && survole.i == i) || (saisi.t == t && saisi.i == i);
            const float r = actifPoint ? base + 2.0f : base;
            g.setColour (p.choisi ? col : palette::fond);
            g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (e));
            g.setColour (actifPoint ? palette::texte : col);
            if (p.type == courbes::Segment::marche)
                g.drawRect (juce::Rectangle<float> (r * 1.8f, r * 1.8f).withCentre (e), 2.0f);
            else
                g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (e), 2.0f);
        }
    }

    // Cadre de selection avec poignees.
    const auto b = boiteEcran();
    if (! b.isEmpty())
    {
        g.setColour (palette::texte.withAlpha (0.6f));
        const float tirets[] = { 4.0f, 3.0f };
        g.drawDashedLine ({ b.getTopLeft(), b.getTopRight() }, tirets, 2);
        g.drawDashedLine ({ b.getBottomLeft(), b.getBottomRight() }, tirets, 2);
        g.drawDashedLine ({ b.getTopLeft(), b.getBottomLeft() }, tirets, 2);
        g.drawDashedLine ({ b.getTopRight(), b.getBottomRight() }, tirets, 2);
        g.setColour (palette::texte);
        for (auto p : { b.getTopLeft(), b.getTopRight(), b.getBottomLeft(), b.getBottomRight(),
                        juce::Point<float> (b.getCentreX(), b.getY()), juce::Point<float> (b.getCentreX(), b.getBottom()),
                        juce::Point<float> (b.getX(), b.getCentreY()), juce::Point<float> (b.getRight(), b.getCentreY()) })
            g.fillRect (juce::Rectangle<float> (taillePoignee, taillePoignee).withCentre (p));
    }
    if (mode == Mode::dessin && trace.size() > 1)
    {
        juce::Path p;
        p.startNewSubPath (versEcran (trace.front().x, trace.front().y));
        for (const auto& q : trace)
            p.lineTo (versEcran (q.x, q.y));
        g.setColour (palette::lecture);
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (mode == Mode::cadre)
    {
        g.setColour (palette::texte.withAlpha (0.08f));
        g.fillRect (cadre);
        g.setColour (palette::texte.withAlpha (0.6f));
        g.drawRect (cadre, 1.0f);
    }
}

void VueCourbe::mouseMove (const juce::MouseEvent& e)
{
    const auto s = pointSous (e.position);
    if (s.t != survole.t || s.i != survole.i)
    {
        survole = s;
        repaint();
    }
    const int p = poigneeSous (e.position);
    if ((p & (gauche | droite)) && (p & (haut | bas)))
        setMouseCursor (juce::MouseCursor::TopLeftCornerResizeCursor);
    else if (p & (gauche | droite))
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    else if (p & (haut | bas))
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    else if (crayon)
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
    else if (s.valide())
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    else if (courbeSous (e.position) >= 0)
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    else
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

void VueCourbe::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    dejaNote = false;
    debutSouris = e.position;
    saisi = pointSous (e.position);

    if (e.mods.isPopupMenu())
    {
        if (saisi.valide())
            menuPoint (saisi);
        return;
    }

    if (crayon)
    {
        debut();
        const auto c = versCourbe (e.position);
        trace = { { juce::jlimit (0.0f, 0.9999f, c.x), juce::jlimit (0.0f, 1.0f, c.y) } };
        mode = Mode::dessin;
        return;
    }

    poignee = poigneeSous (e.position);
    if (poignee != aucune && ! saisi.valide())
    {
        depart = calques;
        mode = Mode::etirer;
        return;
    }

    if (saisi.valide())
    {
        auto& p = calques[static_cast<size_t> (saisi.t)].courbe.point (saisi.i);
        if (e.mods.isCommandDown())
            p.choisi = ! p.choisi;
        else if (! p.choisi)
        {
            toutDeselectionner();
            p.choisi = true;
        }
        mode = Mode::deplacer;
    }
    else if (nombreChoisis() >= 2 && boiteEcran().contains (e.position) && courbeSous (e.position) < 0)
    {
        mode = Mode::deplacer; // glisser dans le cadre : deplace toute la selection
    }
    else if (const int t = courbeSous (e.position); t >= 0)
    {
        const auto& c = calques[static_cast<size_t> (t)].courbe;
        calqueTension = t;
        segmentTension = segmentSous (c, juce::jlimit (0.0f, 0.9999f, versCourbe (e.position).x));
        tensionDepart = c.point (segmentTension).tension;
        mode = Mode::tension;
    }
    else
    {
        if (! e.mods.isShiftDown() && ! e.mods.isCommandDown())
            toutDeselectionner();
        cadre = { e.position, e.position };
        mode = Mode::cadre;
    }
    depart = calques;
    repaint();
}

void VueCourbe::mouseDrag (const juce::MouseEvent& e)
{
    switch (mode)
    {
        case Mode::rien: return;

        case Mode::dessin:
        {
            const auto c = versCourbe (e.position);
            trace.push_back ({ juce::jlimit (0.0f, 0.9999f, c.x), juce::jlimit (0.0f, 1.0f, c.y) });
            repaint();
            return;
        }

        case Mode::cadre:
        {
            cadre = juce::Rectangle<float> (debutSouris, e.position);
            calques = depart;
            for (auto& c : calques)
            {
                if (! c.modifiable)
                    continue;
                for (int i = 0; i < c.courbe.taille(); ++i)
                {
                    auto& p = c.courbe.point (i);
                    if (cadre.contains (versEcran (p.x, p.y)))
                        p.choisi = true;
                }
            }
            repaint();
            return;
        }

        case Mode::deplacer:
        {
            if (e.getDistanceFromDragStart() < 2)
                return;
            debut();
            auto delta = versCourbe (e.position) - versCourbe (debutSouris);
            if (saisi.valide())
            {
                // L'aimant s'applique au point tenu ; les autres suivent du meme ecart.
                const auto& tenu = depart[static_cast<size_t> (saisi.t)].courbe.point (saisi.i);
                delta.x = aimanterX (tenu.x + delta.x, e.mods) - tenu.x;
                delta.y = aimanterY (tenu.y + delta.y, e.mods) - tenu.y;
            }
            calques = depart;
            for (auto& c : calques)
            {
                for (int i = 0; i < c.courbe.taille(); ++i)
                {
                    auto& p = c.courbe.point (i);
                    if (! p.choisi)
                        continue;
                    p.x = juce::jlimit (0.0f, 0.9999f, p.x + delta.x);
                    p.y = juce::jlimit (0.0f, 1.0f, p.y + delta.y);
                }
                c.courbe.trier();
            }
            survole = {};
            modifie (masqueChoisis());
            return;
        }

        case Mode::etirer:
        {
            debut();
            const auto b = boiteSelection (depart);
            const auto souris = versCourbe (e.position);
            float x0 = b.getX(), x1 = b.getRight(), y0 = b.getY(), y1 = b.getBottom();
            if (poignee & gauche) x0 = juce::jmin (aimanterX (souris.x, e.mods), x1 - 1.0e-3f);
            if (poignee & droite) x1 = juce::jmax (aimanterX (souris.x, e.mods), x0 + 1.0e-3f);
            if (poignee & bas) y0 = aimanterY (souris.y, e.mods);
            if (poignee & haut) y1 = aimanterY (souris.y, e.mods);
            calques = depart;
            for (auto& c : calques)
            {
                for (int i = 0; i < c.courbe.taille(); ++i)
                {
                    auto& p = c.courbe.point (i);
                    if (! p.choisi)
                        continue;
                    const float u = b.getWidth() > 1.0e-6f ? (p.x - b.getX()) / b.getWidth() : 0.0f;
                    const float v = b.getHeight() > 1.0e-6f ? (p.y - b.getY()) / b.getHeight() : 0.5f;
                    p.x = juce::jlimit (0.0f, 0.9999f, x0 + u * (x1 - x0));
                    p.y = juce::jlimit (0.0f, 1.0f, y0 + v * (y1 - y0));
                }
                c.courbe.trier();
            }
            modifie (masqueChoisis());
            return;
        }

        case Mode::tension:
        {
            if (calqueTension < 0)
                return;
            auto& c = calques[static_cast<size_t> (calqueTension)].courbe;
            if (segmentTension < 0 || segmentTension >= c.taille())
                return;
            debut();
            auto& p = c.point (segmentTension);
            // Le sens suit la pente : tirer vers le haut bombe toujours la courbe vers le haut.
            const auto& suivantPoint = c.point ((segmentTension + 1) % c.taille());
            const float sens = suivantPoint.y >= p.y ? 1.0f : -1.0f;
            const float dy = static_cast<float> (e.getDistanceFromDragStartY()) / 150.0f;
            p.tension = juce::jlimit (-1.0f, 1.0f, tensionDepart + dy * sens);
            modifie (1u << calqueTension);
            return;
        }
    }
}

void VueCourbe::mouseUp (const juce::MouseEvent& e)
{
    if (mode == Mode::dessin)
    {
        appliquerTrace();
        trace.clear();
        mode = Mode::rien;
        dejaNote = false;
        repaint();
        return;
    }
    // Clic simple sur un point deja choisi, sans glisser : il devient le seul choisi.
    if (mode == Mode::deplacer && saisi.valide() && e.getDistanceFromDragStart() < 2 && ! e.mods.isCommandDown())
    {
        toutDeselectionner();
        calques[static_cast<size_t> (saisi.t)].courbe.point (saisi.i).choisi = true;
    }
    mode = Mode::rien;
    saisi = {};
    calqueTension = segmentTension = -1;
    dejaNote = false;
    repaint();
}

namespace
{
/** Douglas-Peucker : garde les points qui s'ecartent de plus de `tolerance` de la ligne simplifiee. */
std::vector<juce::Point<float>> simplifier (const std::vector<juce::Point<float>>& p, float tolerance)
{
    const size_t n = p.size();
    if (n < 3)
        return p;
    std::vector<bool> garde (n, false);
    garde.front() = garde.back() = true;
    std::vector<std::pair<size_t, size_t>> pile { { 0, n - 1 } };
    while (! pile.empty())
    {
        const auto [a, b] = pile.back();
        pile.pop_back();
        float pire = 0.0f;
        size_t indexPire = a;
        const juce::Line<float> ligne (p[a], p[b]);
        for (size_t i = a + 1; i < b; ++i)
        {
            juce::Point<float> proche;
            const float d = ligne.getDistanceFromPoint (p[i], proche);
            if (d > pire)
            {
                pire = d;
                indexPire = i;
            }
        }
        if (pire > tolerance)
        {
            garde[indexPire] = true;
            pile.push_back ({ a, indexPire });
            pile.push_back ({ indexPire, b });
        }
    }
    std::vector<juce::Point<float>> r;
    for (size_t i = 0; i < n; ++i)
        if (garde[i])
            r.push_back (p[i]);
    return r;
}
} // namespace

/** Le trait du crayon remplace la courbe sur la zone dessinee, avec le moins de points possible. */
void VueCourbe::appliquerTrace()
{
    if (trace.size() < 2)
        return;
    // Une valeur par petite tranche de temps (la derniere dessinee gagne) : le trait devient une fonction du temps.
    constexpr int tranches = 512;
    std::array<float, tranches> y {};
    std::array<bool, tranches> vu {};
    for (size_t i = 1; i < trace.size(); ++i)
    {
        const auto a = trace[i - 1], b = trace[i];
        const int ia = juce::jlimit (0, tranches - 1, static_cast<int> (a.x * tranches));
        const int ib = juce::jlimit (0, tranches - 1, static_cast<int> (b.x * tranches));
        const int pas = ib >= ia ? 1 : -1;
        for (int k = ia;; k += pas)
        {
            const float u = ia == ib ? 1.0f : static_cast<float> (k - ia) / static_cast<float> (ib - ia);
            y[static_cast<size_t> (k)] = a.y + (b.y - a.y) * u;
            vu[static_cast<size_t> (k)] = true;
            if (k == ib)
                break;
        }
    }
    std::vector<juce::Point<float>> points;
    for (int k = 0; k < tranches; ++k)
        if (vu[static_cast<size_t> (k)])
            points.push_back ({ static_cast<float> (k) / tranches, y[static_cast<size_t> (k)] });
    if (points.size() < 2)
        return;
    const float x0 = points.front().x, x1 = points.back().x;

    auto& c = calques[static_cast<size_t> (actif)].courbe;
    int gardes = 0;
    for (int i = 0; i < c.taille(); ++i)
        if (c.point (i).x < x0 || c.point (i).x > x1)
            ++gardes;
    // Simplification : on monte la tolerance jusqu'a tenir dans la limite de points.
    std::vector<juce::Point<float>> simples;
    for (float tolerance = 0.008f;; tolerance *= 1.5f)
    {
        simples = simplifier (points, tolerance);
        if (gardes + static_cast<int> (simples.size()) <= courbes::maxPoints || tolerance > 0.5f)
            break;
    }
    for (int i = c.taille(); --i >= 0;)
        if (c.point (i).x >= x0 && c.point (i).x <= x1)
            c.retirer (i);
    for (const auto& q : simples)
        c.ajouter (q.x, q.y);
    c.trier();
    modifie (1u << actif);
}

void VueCourbe::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (crayon)
        return;
    const auto s = pointSous (e.position);
    if (s.valide())
    {
        auto& c = calques[static_cast<size_t> (s.t)].courbe;
        if (c.point (s.i).choisi && nombreChoisis() > 1)
        {
            supprimerSelection();
            return;
        }
        if (c.taille() > 2)
        {
            debut();
            c.retirer (s.i);
            survole = {};
            dejaNote = false;
            modifie (1u << s.t);
        }
        return;
    }
    const auto p = versCourbe (e.position);
    if (p.x < 0.0f || p.x > 1.0f)
        return;
    // Le point s'ajoute a la courbe sous la souris, sinon a l'onglet principal.
    const int cible = courbeSous (e.position) >= 0 ? courbeSous (e.position) : actif;
    auto& c = calques[static_cast<size_t> (cible)].courbe;
    const float x = aimanterX (p.x, e.mods), y = aimanterY (p.y, e.mods);
    const auto type = c.taille() > 0 ? c.point (segmentSous (c, x)).type : courbes::Segment::courbe;
    debut();
    if (c.ajouter (x, y, 0.0f, type))
    {
        c.trier();
        dejaNote = false;
        modifie (1u << cible);
    }
}

bool VueCourbe::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey)
    {
        supprimerSelection();
        return true;
    }
    if (k == juce::KeyPress ('a', juce::ModifierKeys::commandModifier, 0))
    {
        for (auto& c : calques)
            if (c.modifiable)
                for (int i = 0; i < c.courbe.taille(); ++i)
                    c.courbe.point (i).choisi = true;
        repaint();
        return true;
    }
    if (k == juce::KeyPress::escapeKey)
    {
        toutDeselectionner();
        repaint();
        return true;
    }
    return false; // Annuler / Retablir : remonte a l'editeur
}

void VueCourbe::menuPoint (Ref r)
{
    const auto type = calques[static_cast<size_t> (r.t)].courbe.point (r.i).type;
    juce::PopupMenu m;
    m.addSectionHeader (T ("Segment qui part de ce point"));
    m.addItem (1, T ("Courbe"), true, type == courbes::Segment::courbe);
    m.addItem (2, T ("En S"), true, type == courbes::Segment::s);
    m.addItem (3, T ("Marche (tient puis saute)"), true, type == courbes::Segment::marche);
    m.addItem (4, T ("Remettre droit"), type != courbes::Segment::marche);
    m.addSeparator();
    m.addItem (5, T ("Supprimer le point"), calques[static_cast<size_t> (r.t)].courbe.taille() > 2);
    if (nombreChoisis() > 1)
        m.addItem (6, T ("Appliquer la forme à toute la sélection"), true);

    juce::Component::SafePointer<VueCourbe> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                     [moi, r] (int choix)
                     {
                         if (moi == nullptr || choix == 0)
                             return;
                         auto& c = moi->calques[static_cast<size_t> (r.t)].courbe;
                         if (r.i >= c.taille())
                             return;
                         moi->dejaNote = false;
                         moi->debut();
                         auto masque = 1u << r.t;
                         auto& p = c.point (r.i);
                         if (choix == 1) p.type = courbes::Segment::courbe;
                         if (choix == 2) p.type = courbes::Segment::s;
                         if (choix == 3) p.type = courbes::Segment::marche;
                         if (choix == 4) p.tension = 0.0f;
                         if (choix == 6)
                         {
                             const auto modele = p;
                             for (auto& autre : moi->calques)
                                 for (int i = 0; i < autre.courbe.taille(); ++i)
                                     if (autre.courbe.point (i).choisi)
                                     {
                                         autre.courbe.point (i).type = modele.type;
                                         autre.courbe.point (i).tension = modele.tension;
                                     }
                             masque |= moi->masqueChoisis();
                         }
                         if (choix == 5) c.retirer (r.i);
                         moi->dejaNote = false;
                         moi->saisi = moi->survole = {};
                         moi->modifie (masque);
                     });
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p)
{
    PluginProcessor::journalLien (juce::String ("fenetre : ouverture") + (p.orbiterLie.load() ? " (Orbiter lie)" : ""));
    setWantsKeyboardFocus (true);
    vue.setInsectes (false);

    // v0.5 : chaine de plugins charges dans Courbes, et Map.
    for (int e = 0; e < Hote::maxPlugins; ++e)
    {
        auto& b = emplacements[static_cast<size_t> (e)];
        b.setTooltip (variante::fx ? T ("Emplacement ") + juce::String (e + 1) + T (" : un effet ; le son de la piste traverse la chaîne. Clic : charger, ouvrir, retirer. Double-clic : ouvrir sa fenêtre.")
                    : e == 0 ? T ("Emplacement 1 : l'instrument (il reçoit les notes). Clic : charger, ouvrir, retirer. Double-clic : ouvrir sa fenêtre.")
                             : T ("Emplacement ") + juce::String (e + 1) + T (" : un effet après l'instrument. Clic : charger, ouvrir, retirer. Double-clic : ouvrir sa fenêtre."));
        b.occupe = [this, e] { return processor.hote.occupe (e); };
        b.onMenu = [this, e] { menuEmplacement (e); };
        b.onOuvrir = [this, e] { processor.hote.ouvrirFenetre (e); };
        addAndMakeVisible (b);
    }
    preparerBascule (boutonMap, T ("● MAP"), T ("Allumé : touche un réglage d'un plugin chargé (dans sa fenêtre) et il devient une courbe. "
                                         "La courbe affichée le prend si elle est libre, sinon une nouvelle courbe s'ouvre. "
                                         "Marche aussi sur les réglages d'une courbe (Amount, Longueur, Tilt, macros…) : une autre courbe le pilote."));
    boutonMap.onClick = [this]
    {
        processor.modeMap = boutonMap.getToggleState();
        compteurToucheConnu = processor.hote.compteurTouche.load();
        message (processor.modeMap.load() ? T ("Map : touche un réglage dans la fenêtre d'un plugin chargé, ou un réglage d'une courbe (Amount, Longueur, Tilt…).") : juce::String());
    };
    // v1.0 : Map plus visible (texte orange, et il clignote quand il attend un reglage).
    preparerBouton (boutonAjouter, "+", T ("Ouvrir une courbe de plus (jusqu'à 8)."), [this]
                    {
                        const int t = processor.ajouterCourbe();
                        if (t >= 0)
                            lierOnglet (t);
                    });
    for (int t = 0; t < nombreOnglets; ++t)
    {
        preparerBouton (boutonsFermer[static_cast<size_t> (t)], "x",
                        T ("Fermer cette courbe (les suivantes prennent sa place)."), [this, t]
                        {
                            processor.retirerCourbe (t);
                            versionsCalques.fill (-1);
                            lierOnglet (juce::jmin (onglet, processor.getNbCourbes() - 1));
                        });
    }
    preparerBouton (autreFamille, T ("Autre famille"), T ("Le seul bouton qui change la courbe de famille (au hasard). Ensuite l'évolution, la mémoire, "
                                                         "Revenir et les rôles restent dans la nouvelle famille. Pour en choisir une précise : la liste à gauche."),
                    [this]
                    {
                        memoriser();
                        processor.changerDeFamille (onglet, static_cast<uint32_t> (juce::Random::getSystemRandom().nextInt (1 << 30)) + 1u);
                        reprendreCourbe();
                        majEvolution (true);
                        message (T ("Nouvelle famille : ") + T (courbes::nomFamille (processor.getFamille (onglet)))
                                 + T (". L'évolution reste maintenant dans cette famille."));
                    });
    preparerBascule (sortieCc, "Sortie CC", T ("Allumé : la courbe envoie aussi son CC MIDI (pour piloter un appareil hors de Courbes)."));
    addAndMakeVisible (generations);
    generations.setTooltip (T ("Les dernières générations de l'évolution, côte à côte. La génération en cours se dessine pendant la lecture ; "
                               "en pointillés, la suite prévue de la courbe."));
    preparerNom (nomIterations, T ("Générations visibles"));
    for (int k = 1; k <= 8; ++k)
        iterations.addItem (juce::String (k), k);
    iterations.setSelectedId (processor.iterationsVisibles.load(), juce::dontSendNotification);
    iterations.setTooltip (T ("Combien de générations le grand visuel montre côte à côte."));
    iterations.onChange = [this] { processor.iterationsVisibles = juce::jlimit (1, 8, iterations.getSelectedId()); };
    addAndMakeVisible (iterations);

    // v0.6 : memoire et role.
    preparerNom (titreMemoire, T ("Interactions · rôle et mémoire"));
    preparerNom (nomRole, T ("Rôle"));
    preparerNom (nomReference, T ("Écoute"));
    for (int r = 0; r < static_cast<int> (courbes::Role::nombre); ++r)
        role.addItem (T (courbes::nomRole (r)), r + 1);
    role.setTooltip (T ("Comment cette courbe écoute sa référence à chaque génération.\n"
                        "Unisson : elle la suit. Suiveuse : elle la suit de loin, plus petite. Réponse : elle la rejoue une demi-courbe plus tard.\n"
                        "Contraire : elle va à l'opposé. Canon : elle rejoue ce que l'autre vient de jouer. Écho : la même, adoucie et plus faible."));
    addAndMakeVisible (role);
    reference.addItem (T ("Précédente"), 1);
    for (int k = 0; k < nombreOnglets; ++k)
        reference.addItem ("Courbe " + juce::String (k + 1), k + 2);
    reference.setTooltip (T ("La courbe que celle-ci écoute pour son rôle. Précédente : celle juste avant."));
    addAndMakeVisible (reference);
    preparerReglette (couplage, T ("Couplage"), T ("À quel point la courbe obéit à son rôle. 0 % : elle garde sa forme. 50 % : moitié elle, moitié la courbe écoutée. 100 % : une copie transformée de la courbe écoutée (inversée en Contraire, décalée en Réponse...)."), 46);
    preparerReglette (grain, T ("Grain"), T ("Pour une courbe dessinée à la main, ce que Varier déforme. Bas : les grandes bosses ondulent doucement. Haut : seuls les petits détails tremblent, la silhouette reste. Sans effet sur une courbe de famille."), 46);
    preparerBouton (aideMemoire, "?", T ("Explications : rôle, écoute, varier, couplage, grain."), [this]
                    {
                        montrerAide (aideMemoire,
                            T ("RÔLE : comment cette courbe réagit à la courbe qu'elle écoute, à chaque nouvelle génération.\n"
                               "  Libre : elle n'écoute personne.  Unisson : elle la copie.  Suiveuse : elle la suit de loin, en plus petit.\n"
                               "  Réponse : elle rejoue sa forme une demi-courbe plus tard (question / réponse).\n"
                               "  Contraire : elle monte quand l'autre descend.  Canon : elle rejoue ce que l'autre vient de jouer.  Écho : pareil, adouci.\n\n"
                               "ÉCOUTE : la courbe écoutée (Précédente = celle juste à gauche).\n\n"
                               "COUPLAGE : à quel point elle obéit à son rôle.\n"
                               "  0 % : elle garde sa forme.  50 % : moitié elle, moitié l'autre.  100 % : une copie transformée de l'autre.\n\n"
                               "GRAIN : agit quand Varier touche une courbe dessinée à la main.\n"
                               "  Bas : la forme d'ensemble ondule doucement (les grandes bosses bougent).\n"
                               "  Haut : seuls les petits détails tremblent, la silhouette reste.\n\n"
                               "VARIER : où l'évolution a le droit de changer la courbe. Dernier quart : le début reste fixe, seule la fin bouge."));
                    });
    preparerBouton (epingler, T ("Épingler"), T ("Garde la courbe en cours comme motif : Revenir y reviendra, comme à un refrain (4 motifs au plus)."),
                    [this]
                    {
                        processor.epingler (onglet);
                        majEpingles();
                        message (T ("Motif épinglé. Monte Revenir pour l'entendre revenir."));
                    });
    preparerBouton (oublierMemoire, T ("Oublier"), T ("Vide la mémoire de la courbe : ses générations passées et ses motifs épinglés."),
                    [this]
                    {
                        processor.oublier (onglet);
                        majEpingles();
                        message (T ("Mémoire vidée : Revenir ramène à la seed."));
                    });

    preparerBascule (boutonPanneau, T ("Panneau"), T ("Afficher ou masquer le panneau des réglages d'évolution (il n'allume ni n'éteint l'évolution : c'est ALL ÉVOL)."));
    boutonPanneau.setToggleState (processor.panneauEvolution.load(), juce::dontSendNotification);
    boutonPanneau.onClick = [this]
    {
        processor.panneauEvolution = boutonPanneau.getToggleState();
        resized();
        repaint();
    };

    for (int t = 0; t < nombreOnglets; ++t)
    {
        auto* b = onglets.add (new BoutonOnglet (t));
        b->setTooltip (T ("Onglet ") + juce::String (t + 1) + T (" : une courbe et son CC. Point coloré : évolution allumée. Clic droit : retirer le mapping, ouvrir le plugin visé."));
        b->onClick = [this, t] { lierOnglet (t); };
        b->onMenu = [this, t] { menuCourbe (t); };
        addAndMakeVisible (b);

        // 0.12 : potard de la courbe : la courbe bouge autour de lui (0.19).
        auto& k = potards[static_cast<size_t> (t)];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRange (0.0, 1.0);
        k.setScrollWheelEnabled (false);
        k.setColour (juce::Slider::rotarySliderFillColourId, palette::onglet (t));
        k.setDoubleClickReturnValue (true, 0.5);
        k.setTooltip (T ("Potard de la courbe ") + juce::String (t + 1)
                      + T (" : la courbe bouge autour de cette position, de part et d'autre selon Minimum, Maximum et Amount (tiroir Forme). "
                           "Tourner le réglage dans la fenêtre du plugin déplace aussi ce potard. Courbe muette : le réglage revient ici. "
                           "Clic droit : le donner à une autre courbe. Avec Rec allumé dans Cosmogony, le geste devient une prise qui boucle."));
        k.intercepter = [this, t] (const juce::MouseEvent& e) { return clicPilotable (e, t, relatif::rPotard, potards[static_cast<size_t> (t)]); };
        k.onDragStart = [this, t] { processor.tenirMain (t, true); };
        k.onValueChange = [this, t] { processor.bougerMain (t, (float) potards[static_cast<size_t> (t)].getValue()); };
        k.onDragEnd = [this, t] { processor.tenirMain (t, false); };
        addAndMakeVisible (k);
    }

    // Formes et familles.
    for (int f = 0; f < courbes::nombreFamilles; ++f)
        familles.addItem (T (courbes::nomFamille (f)), f + 1);
    familles.onChange = [this]
    {
        const int f = familles.getSelectedId() - 1;
        if (f >= 0 && f != famille)
            choisirMembre (f, 0);
    };
    addAndMakeVisible (familles);
    precedent.setTooltip (T ("Forme précédente de la famille"));
    suivant.setTooltip (T ("Forme suivante de la famille"));
    precedent.onClick = [this] { choisirMembre (famille, (membre < 0 ? 0 : membre + courbes::membresParFamille - 1) % courbes::membresParFamille); };
    suivant.onClick = [this] { choisirMembre (famille, (membre < 0 ? 0 : membre + 1) % courbes::membresParFamille); };
    addAndMakeVisible (precedent);
    addAndMakeVisible (suivant);
    preparerBouton (mesCourbes, T ("Mes courbes"), T ("Enregistrer la courbe pour la retrouver dans tous tes projets, ou en recharger une."),
                    [this] { menuMesCourbes(); });
    preparerBouton (relancer, T ("Relancer"), T ("Seulement pour les familles Hasard et Gates : nouveau tirage au sort avec les mêmes réglages."), [this] { generer (false); });
    preparerBouton (boutonGenerer, T ("Varier"), T ("Invente une nouvelle forme dans cette famille : tous les réglages au hasard (note MIDI 52)."), [this] { generer (true); });
    nomMembre.setColour (juce::Label::textColourId, palette::texteDoux);
    addAndMakeVisible (nomMembre);

    for (auto& r : reglagesFamille)
    {
        r.slider.setRange (0.0, 1.0);
        r.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        r.slider.setDoubleClickReturnValue (true, 0.5);
        r.slider.onDragStart = [this] { memoriser(); };
        r.slider.onValueChange = [this] { regenerer(); };
        addAndMakeVisible (r.slider);
        preparerNom (r.nom, {});
    }

    // Outils.
    boutonAnnuler.setTooltip (T ("Annuler la dernière modification (Ctrl+Z) : courbes, réglages, parties, ensembles. La chaîne de plugins n'est pas concernée."));
    boutonAnnuler.onClick = [this] { annuler(); };
    addAndMakeVisible (boutonAnnuler);
    boutonRetablir.setTooltip (T ("Refaire ce qui a été annulé (Ctrl+Maj+Z)."));
    boutonRetablir.onClick = [this] { retablir(); };
    addAndMakeVisible (boutonRetablir);
    preparerBascule (boutonCrayon, T ("Crayon"), T ("Flèche : sélectionner et déplacer les points. Crayon : dessiner la courbe à main levée "
                                                    "(les points sont ensuite simplifiés). Un clic passe de l'un à l'autre."));
    boutonCrayon.onClick = [this] { vue.setCrayon (boutonCrayon.getToggleState()); };
    preparerBouton (boutonInverser, T ("Inverser"), T ("Retourne la courbe de haut en bas."),
                    [this] { transformer ([] (courbes::Courbe& c) { courbes::inverser (c); return true; }); });
    preparerBouton (boutonRetourner, T ("Retourner"), T ("Joue la courbe à l'envers (de droite à gauche)."),
                    [this] { transformer ([] (courbes::Courbe& c) { courbes::retourner (c); return true; }); });
    preparerBouton (boutonDoubler, T ("×2"), T ("La forme deux fois plus vite, répétée deux fois."),
                    [this] { transformer ([] (courbes::Courbe& c) { return courbes::doubler (c); }); });
    preparerBouton (boutonMoitie, T ("÷2"), T ("Garde la première moitié de la forme, étirée sur tout le cycle."),
                    [this] { transformer ([] (courbes::Courbe& c) { courbes::moitie (c); return true; }); });
    preparerBouton (boutonCopier, T ("Copier"), T ("Copie la courbe de cet onglet."), [this] { pressePapier = std::make_unique<Etat> (etatActuel()); });
    preparerBouton (boutonColler, T ("Coller"), T ("Colle la courbe copiée dans cet onglet."), [this]
                    {
                        if (pressePapier != nullptr)
                            appliquer (*pressePapier, true);
                    });
    // Visible / Solo / Mute dans chaque onglet.
    for (int t = 0; t < nombreOnglets; ++t)
    {
        // v1.0 : E (évolution) remplace V : chaque courbe montre si elle évolue, et l'écosystème ne touche qu'elles.
        auto& v = boutonsVisible[static_cast<size_t> (t)];
        preparerBascule (v, "E", T ("Évolution de cette courbe. Allumée : elle change d'une génération à l'autre et l'écosystème la fait vivre. Éteinte : elle reste fixe."));
        attachesEvolutionOnglet[static_cast<size_t> (t)] = std::make_unique<AttacheBouton> (processor.apvts, PluginProcessor::id (t, "evolution"), v);
        v.onClick = [this, t]
        {
            if (boutonsVisible[static_cast<size_t> (t)].getToggleState())
                ouvrirTiroir (Tiroir::evolution); // v1.0 : tiroir automatique
        };
        auto& so = boutonsSolo[static_cast<size_t> (t)];
        preparerBascule (so, "S", T ("Solo : seuls les onglets en solo envoient leur CC."));
        attachesSolo[static_cast<size_t> (t)] = std::make_unique<AttacheBouton> (processor.apvts, PluginProcessor::id (t, "solo"), so);
        auto& mu = boutonsMute[static_cast<size_t> (t)];
        preparerBascule (mu, "M", T ("Mute : cet onglet n'envoie plus son CC."));
        attachesMute[static_cast<size_t> (t)] = std::make_unique<AttacheBouton> (processor.apvts, PluginProcessor::id (t, "mute"), mu);
        mu.onClick = [this, t]
        {
            // Dé-muter un onglet le rend aussi visible (on peut ensuite le masquer avec V).
            if (! boutonsMute[static_cast<size_t> (t)].getToggleState())
            {
                processor.visible[static_cast<size_t> (t)] = true;
                majCalques();
            }
        };
        juce::ignoreUnused (v, so, mu);
    }
    // v0.7 : ALL MUTE / ALL SOLO / ALL ÉVOL. Barré = pas toutes les courbes ; un clic met tout dans un sens ou dans l'autre.
    const auto tous = [this] (BoutonTous& b, const char* base, const juce::String& texte, const juce::String& aideTexte)
    {
        preparerBouton (b, texte, aideTexte, [this, base]
                        {
                            const int nb = processor.getNbCourbes();
                            bool partout = true;
                            for (int t = 0; t < nb; ++t)
                                partout = partout && processor.valeur (t, base) > 0.5f;
                            if (juce::String (base) == "evolution")
                                processor.evolutionPourTous (! partout);
                            else
                                for (int t = 0; t < (partout ? nombreOnglets : nb); ++t)
                                    if (auto* q = processor.param (t, base))
                                        q->setValueNotifyingHost (partout ? 0.0f : 1.0f);
                            majTous();
                        });
    };
    tous (toutMute, "mute", "ALL MUTE", T ("Barré : toutes les courbes ne sont pas mutées. Un clic les mute toutes ; s'il n'est pas barré, un clic les démute toutes."));
    tous (toutSolo, "solo", "ALL SOLO", T ("Barré : toutes les courbes ne sont pas en solo. Un clic les met toutes en solo ; s'il n'est pas barré, un clic enlève tous les solos."));
    tous (toutEvol, "evolution", T ("ALL ÉVOL"), T ("Barré : l'évolution n'est pas allumée sur toutes les courbes. Un clic l'allume partout ; s'il n'est pas barré, un clic l'éteint partout."));

    // 0.11 : 16 memoires par Galaxy, rappelees aussi par les snapshots de Cosmogony. 0.15 : cases et clics communs
    // (droz::ui::GrilleMemoires) : vide = ranger, pleine = rappeler, Maj = ecraser, Alt = vider, clic droit = menu.
    memoires.lire = [this] (int p)
    {
        droz::ui::CaseMemoire c;
        c.pleine = processor.partieValide (p);
        c.active = c.pleine && p == processor.getPartie();
        c.couleur = palette::texteDoux;
        return c;
    };
    memoires.ranger = [this] (int p)
    {
        processor.enregistrerPartie (p);
        message (T ("Mémoire ") + juce::String (p + 1) + T (" enregistrée : les courbes jouées maintenant."));
    };
    memoires.rappeler = [this] (int p)
    {
        processor.allerALaPartie (p);
        message (T ("Mémoire ") + juce::String (p + 1));
    };
    memoires.vider = [this] (int p)
    {
        processor.effacerPartie (p);
        message (T ("Mémoire ") + juce::String (p + 1) + T (" vidée."));
    };
    memoires.completerMenu = [this] (int, juce::PopupMenu& m)
    {
        juce::Component::SafePointer<PluginEditor> moi (this);
        m.addSeparator();
        m.addItem (T ("Suivre les snapshots de Cosmogony"), true, processor.suivreSnapshots.load(), [moi]
        {
            if (moi == nullptr)
                return;
            moi->processor.suivreSnapshots = ! moi->processor.suivreSnapshots.load();
            moi->message (moi->processor.suivreSnapshots.load() ? T ("Les snapshots de Cosmogony rappellent les mémoires.")
                                                                : T ("Les snapshots de Cosmogony sont ignorés."));
        });
        juce::PopupMenu canaux;
        for (int k = 0; k <= 16; ++k)
            canaux.addItem (k == 0 ? T ("Aucune") : T ("Canal ") + juce::String (k), true, processor.canalCommandes.load() == k, [moi, k]
            {
                if (moi != nullptr)
                    moi->processor.canalCommandes = k;
            });
        m.addSubMenu (T ("Notes MIDI de commande"), canaux);
    };
    memoires.setTooltip (T ("16 mémoires : un instantané de toutes les courbes. Case vide : range ce qui joue. Case pleine : la rappelle. "
                            "Maj + clic : écrase. Alt + clic : vide. Clic droit : menu. Au clavier MIDI : notes 36 à 51, canal 16 "
                            "(52 Varier, 58 Garder ; canal à choisir dans le menu)."));
    addAndMakeVisible (memoires);
    for (int g = 0; g < PluginProcessor::nombreGalaxies; ++g)
        galaxieChoix.addItem ("G" + juce::String (g + 1), g + 1);
    galaxieChoix.setTooltip (T ("Galaxy : ses 16 mémoires sont celles des cases à côté. Comme dans Cosmogony : "
                                "un snapshot de la Galaxy 3, case 5, rappelle la mémoire 5 de la Galaxy 3."));
    galaxieChoix.onChange = [this]
    {
        processor.setGalaxie (galaxieChoix.getSelectedId() - 1);
        majParties();
    };
    addAndMakeVisible (galaxieChoix);
    preparerBouton (boutonEnsembles, T ("Bibliothèque"), T ("Bibliothèque Droz : ensembles (kits de tout Biocycles), courbes et faisceaux (partagés avec les autres plugins Droz), "
                                                         "réglages d'évolution, chaîne de plugins. Un ensemble garde la chaîne, les cibles et la sortie CC. "
                                                         "Program Change : 1 à 40 les ensembles Droz, 41 à 128 mes ensembles (ordre alphabétique)."),
                    [this] { menuEnsembles(); });
    {
        static const char* aides[nombreInfos] = {
            nullptr,
            "Écosystème. Fait vivre ensemble les courbes dont l'évolution (E) est allumée. Cycle : la durée d'un tour, en générations de la courbe 1. "
            "Vie : l'ampleur des mouvements. Densité : une courbe qui se retire tient par paliers. FICHES : le détail de chaque écosystème.",
            "Générations. Le passé à gauche, la génération en cours à droite, la suivante en pointillé. « Générations visibles » règle combien on en voit.",
            "Famille et macros. La famille donne le caractère de la courbe ; l'évolution reste dedans. < et > : membre voisin. "
            "Autre famille : en changer. Les 4 macros appartiennent à la famille affichée.",
            "Éditeur. Flèche : sélectionner, glisser. Crayon : dessiner. Double-clic : ajouter ou retirer un point. "
            "Clic droit : formes toutes faites. Maj : sans aimant. Les outils au-dessus agissent sur la courbe affichée.",
            nullptr,
            "Sortie CC. Envoie la courbe en CC MIDI (numéro et canal). Écoute : un son test qui suit la courbe. "
            "Sorties automatisables : le DAW peut enregistrer les courbes en automation. Retirer le mapping : la courbe ne pilote plus rien." };
        for (int i = 0; i < nombreInfos; ++i)
        {
            if (aides[i] != nullptr)
                infos[static_cast<size_t> (i)].setTooltip (T (aides[i]));
            addAndMakeVisible (infos[static_cast<size_t> (i)]);
        }
        infos[infoChaine].setTooltip (variante::fx
            ? T ("Chaîne. Jusqu'à 4 effets VST3 en série ; le son de la piste les traverse. Clic sur un emplacement : charger, ouvrir, retirer. "
                 "MAP, puis toucher un réglage d'un effet : une courbe le pilote. Clic droit sur l'onglet d'une courbe : retirer son mapping.")
            : T ("Chaîne. Un instrument puis jusqu'à 3 effets VST3, en série. Clic sur un emplacement : charger, ouvrir, retirer. "
                 "MAP, puis toucher un réglage d'un plugin : une courbe le pilote. Clic droit sur l'onglet d'une courbe : retirer son mapping."));
    }

    // v0.7 : tilt et variations sur la fin.
    preparerReglette (tilt, T ("Tilt"), T ("Penche la courbe : vers + elle passe plus de temps en haut, vers - plus de temps en bas. 0 : telle quelle."), 40);
    preparerNom (nomZone, T ("Varier"));
    zone.addItemList ({ T ("Toute la courbe"), T ("Dernière moitié"), T ("Dernier quart"), T ("Dernier huitième") }, 1);
    zone.setTooltip (T ("Où l'évolution a le droit de changer la courbe. Dernier quart : les 3/4 du début restent fixes, seule la fin varie."));
    addAndMakeVisible (zone);

    // v1.0 : plus de bouton "Toutes les courbes" : le grand visuel des generations les montre toutes.
    multi = false;

    vue.onDebutModif = [this] { memoriser(); };
    vue.onModif = [this] (uint32_t masque)
    {
        for (int t = 0; t < nombreOnglets; ++t)
        {
            if ((masque & (1u << t)) == 0)
                continue;
            if (t == onglet)
            {
                modifiee = true;
                envoyerCourbe();
            }
            else
            {
                processor.setCourbe (t, vue.getCourbe (t), processor.getFamille (t), -1, processor.getReglage (t));
                versionsCalques[static_cast<size_t> (t)] = processor.getVersionCourbe (t);
                if (! evolutionAllumee (t))
                    processor.setSeed (t, { vue.getCourbe (t), processor.getFamille (t), processor.getReglage (t), {} });
            }
        }
        majTitreMembre();
    };
    addAndMakeVisible (vue);

    aide.setText (T ("Glisser un point : déplacer  ·  Sur la ligne : courber  ·  Dans le vide : sélectionner  ·  Double-clic : ajouter / supprimer  ·  Clic droit : forme  ·  Maj : sans aimant  ·  Crayon : dessiner"),
                  juce::dontSendNotification);
    aide.setVisible (false); // l'aide va dans le pied de page

    // Temps.
    preparerNom (nomLongueur, T ("Longueur"));
    longueur.setTooltip (T ("Durée d'un cycle de la courbe, calée sur le tempo."));
    longueur.setTextBoxStyle (juce::Slider::TextBoxRight, false, 96, 20);
    longueur.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    longueur.textFromValueFunction = [this] (double v)
    {
        if (longueursAutorisees.empty())
            return juce::String();
        const int i = juce::jlimit (0, static_cast<int> (longueursAutorisees.size()) - 1, juce::roundToInt (v));
        return juce::String (PluginProcessor::longueurs()[static_cast<size_t> (longueursAutorisees[static_cast<size_t> (i)])].nom);
    };
    longueur.onValueChange = [this]
    {
        if (majEnCours || attacheLongueur == nullptr || longueursAutorisees.empty())
            return;
        const int i = juce::jlimit (0, static_cast<int> (longueursAutorisees.size()) - 1, juce::roundToInt (longueur.getValue()));
        attacheLongueur->setValueAsCompleteGesture (static_cast<float> (longueursAutorisees[static_cast<size_t> (i)]));
        majGrille();
    };
    addAndMakeVisible (longueur);
    preparerBascule (ternaire, T ("Ternaire"), T ("Inclure les longueurs ternaires (T) dans le slider Longueur."));
    ternaire.onClick = [this] { majLongueurs(); };

    preparerNom (nomGrille, T ("Grille"));
    for (int i = 0; i < static_cast<int> (PluginProcessor::grilles().size()); ++i)
        grille.addItem (PluginProcessor::grilles()[static_cast<size_t> (i)].nom, i + 1);
    grille.setTooltip (T ("Taille d'une case de la grille (aimant, repères, swing)."));
    grille.onChange = [this] { majGrille(); };
    addAndMakeVisible (grille);
    preparerBascule (grilleTernaire, T ("Ternaire"), T ("Grille en ternaire : chaque case dure 2/3 de la valeur choisie."));
    grilleTernaire.onClick = [this] { majGrille(); };
    preparerBascule (boutonAimant, T ("Aimant"), T ("Les points se collent à la grille. Maj enfoncée : l'inverse."));
    boutonAimant.setToggleState (processor.aimant.load(), juce::dontSendNotification);
    boutonAimant.onClick = [this]
    {
        processor.aimant = boutonAimant.getToggleState();
        vue.setAimant (processor.aimant.load());
    };
    vue.setAimant (processor.aimant.load());
    preparerReglette (swing, T ("Swing"), T ("Retarde une case sur deux de la grille, comme le groove d'une boîte à rythmes."), 52);

    preparerNom (nomDepart, T ("Départ"));
    depart.addItemList ({ "Tempo", "Note" }, 1);
    depart.setTooltip (T ("Tempo : la courbe suit la mesure. Note : elle repart du début à chaque note MIDI reçue."));
    addAndMakeVisible (depart);

    // Sortie.
    preparerReglette (decalage, T ("Décalage"), T ("Décale la courbe dans le temps (100 % = un cycle entier)."), 56);
    preparerReglette (amount, T ("Amount"), T ("De combien la courbe bouge autour du potard. 0 % : le réglage reste exactement où est le potard."), 52);
    preparerReglette (minimum, T ("Minimum"), T ("Jusqu'où la courbe descend, compté depuis le potard, quand elle est en bas."), 56);
    preparerReglette (maximum, T ("Maximum"), T ("Jusqu'où la courbe monte, compté depuis le potard, quand elle est en haut. Plus petit que le minimum : la courbe s'inverse."), 56);
    preparerReglette (lissage, T ("Lissage"), T ("Adoucit les sauts de la courbe (marches, gates)."), 64);

    preparerBascule (ecoute, T ("Écoute"), T ("Son test dont le volume suit la courbe de l'onglet affiché. Éteint = plugin muet."));
    attacheEcoute = std::make_unique<AttacheBouton> (processor.apvts, "ecoute_on", ecoute);
    for (auto* s : { &cc, &canal })
    {
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 40, 22);
        s->setColour (juce::Slider::textBoxOutlineColourId, palette::grilleForte);
        addAndMakeVisible (*s);
    }
    cc.setTooltip (T ("Numéro du contrôleur MIDI envoyé par cet onglet (0 à 127)."));
    canal.setTooltip (T ("Canal MIDI de cet onglet (1 à 16)."));
    preparerNom (nomCc, "CC");
    preparerNom (nomCanal, T ("Canal"));
    lectureCc.setJustificationType (juce::Justification::centredRight);
    lectureCc.setFont (droz::ui::body (13.0f));
    lectureCc.setTooltip (T ("Dernière valeur envoyée (0 à 127)."));
    addAndMakeVisible (lectureCc);

    // Evolution.
    preparerBascule (evolution, T ("Évolution"), T ("Allumé : à chaque génération, la courbe peut rester, revenir à ta courbe ou varier, toujours dans sa famille."));
    preparerBascule (lie, T ("Lié aux autres"), T ("Allumé : cet onglet suit les réglages communs et bouge avec les autres onglets liés. Éteint : ses propres réglages."));
    preparerReglette (coherence, T ("Cohérence"), T ("À quel point cet onglet suit les décisions communes (même moment, même famille). 100 % = toujours, 0 % = jamais. Chaque onglet garde sa propre variante."), 48);
    preparerBascule (cadenas, T ("Cadenas"), T ("Fige la courbe de cet onglet : l'évolution ne la change plus (les autres onglets continuent)."));
    preparerBascule (seedDepart, T ("Seed à chaque lecture"), T ("Allumé : à chaque fois que tu lances la lecture, l'évolution repart de la seed (même suite à chaque fois)."));
    attacheSeedDepart = std::make_unique<AttacheBouton> (processor.apvts, "seed_depart", seedDepart);
    preparerReglette (fondu, T ("Fondu"), T ("Durée du passage en douceur d'une courbe à la suivante, en % d'un cycle. 0 = changement d'un coup."), 52);
    preparerNom (titreHistorique, T ("Historique (clic : reprendre · Maj+clic : garder comme seed)"));
    for (int i = 0; i < PluginProcessor::Lecture::tailleHistorique; ++i)
    {
        auto& h = historiqueVues[static_cast<size_t> (i)];
        h.setTooltip (T ("Une courbe déjà jouée. Clic : la reprendre. Maj+clic : en faire la seed."));
        h.onClic = [this, i] (const juce::ModifierKeys& mods)
        {
            if (i >= derniereLecture.nbHistorique)
                return;
            PluginProcessor::Seed sd;
            sd.courbe = derniereLecture.historique[static_cast<size_t> (i)];
            sd.famille = derniereLecture.famillesHistorique[static_cast<size_t> (i)];
            sd.reglage = derniereLecture.reglagesHistorique[static_cast<size_t> (i)];
            if (mods.isShiftDown())
            {
                processor.setSeed (onglet, sd);
                majEvolution (true);
                return;
            }
            Etat e;
            e.courbe = sd.courbe;
            e.famille = sd.famille;
            e.membre = -1;
            e.reglage = sd.reglage;
            appliquer (e, true);
        };
        addAndMakeVisible (h);
    }
    preparerNom (nomSuite, {});
    preparerBouton (nouvelleSuite, T ("Suite"), T ("Numéro de la suite de tirages. Clic : nouvelle suite (change tous les tirages au sort de l'évolution)."), [this]
                    {
                        suitesPrecedentes.push_back (processor.getGraine());
                        processor.setGraine (static_cast<uint32_t> (juce::Random::getSystemRandom().nextInt (1 << 30)) + 1u);
                        majEvolution (true);
                    });
    preparerBouton (suitePrecedente, T ("◀"), T ("Revenir à la suite d'avant."), [this]
                    {
                        if (suitesPrecedentes.empty())
                            return;
                        processor.setGraine (suitesPrecedentes.back());
                        suitesPrecedentes.pop_back();
                        majEvolution (true);
                    });
    addAndMakeVisible (vueJouee); // la seed
    preparerBouton (revenirSeed, T ("Revenir"), T ("Remet la seed comme courbe en cours (l'évolution repart d'elle)."), [this]
                    {
                        const auto sd = processor.getSeed (onglet);
                        Etat e;
                        e.courbe = sd.courbe;
                        e.famille = sd.famille;
                        e.membre = -1;
                        e.reglage = sd.reglage;
                        appliquer (e, true);
                    });
    preparerBouton (garderSeed, T ("Garder"), T ("La courbe en cours devient la seed : à chaque relecture, l'évolution repart d'elle."),
                    [this] { processor.setSeed (onglet, seedActuelle()); majEvolution (true); });
    preparerBouton (menuSeeds, T ("Seeds"), T ("Stocker la seed, ou reprendre une seed stockée."), [this] { menuDesSeeds(); });
    preparerBouton (fullRandom, T ("Full random"), T ("Remet toutes les familles à chances égales (et enlève les solos)."), [this]
                    {
                        for (int f = 0; f < courbes::nombreFamilles; ++f)
                            processor.setSolo (onglet, evoCommune(), f, false);
                        reglerFamilles ([] (int) { return 50.0f; });
                    });
    preparerBouton (aucunSolo, T ("Aucun solo"), T ("Enlève tous les solos : les chances reviennent aux sliders."), [this]
                    {
                        for (int f = 0; f < courbes::nombreFamilles; ++f)
                            processor.setSolo (onglet, evoCommune(), f, false);
                        majEvolution (true);
                    });
    mesuresEvo.setTooltip (T ("Toutes les courbes changent ensemble, à cet intervalle."));
    for (int i = 0; i < static_cast<int> (PluginProcessor::mesuresEvolution().size()); ++i)
        mesuresEvo.addItem (T (PluginProcessor::mesuresEvolution()[static_cast<size_t> (i)].first), i + 1);
    attacheMesures = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "evol_mesures", mesuresEvo);
    addAndMakeVisible (mesuresEvo);
    addAndMakeVisible (vueProchaine);
    preparerNom (titreReglages, {});
    titreReglages.setColour (juce::Label::textColourId, palette::texte);
    preparerNom (nomEco, T ("Écosystème"));
    nomEco.setColour (juce::Label::textColourId, palette::texte);
    for (int k = 0; k < courbes::ecosysteme::nombre; ++k)
        eco.addItem (T (courbes::ecosysteme::nom (k)), k + 1);
    {
        juce::String aideTypes = T ("Fait vivre toutes les courbes ouvertes ensemble : qui prend de l'ampleur, qui se retire, et quand.\n");
        for (int k = 1; k < courbes::ecosysteme::nombre; ++k)
            aideTypes << "\n" << T (courbes::ecosysteme::nom (k)) << " : " << T (courbes::ecosysteme::aide (k));
        eco.setTooltip (aideTypes);
    }
    attacheEco = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "eco_type", eco);
    eco.onChange = [this]
    {
        aideEco.setText (T (courbes::ecosysteme::aide (eco.getSelectedId() - 1)), juce::dontSendNotification);
    };
    addAndMakeVisible (eco);
    preparerNom (aideEco, T (courbes::ecosysteme::aide (juce::roundToInt (processor.apvts.getRawParameterValue ("eco_type")->load()))));
    aideEco.setColour (juce::Label::textColourId, palette::texteDoux);
    preparerReglette (ecoCycle, T ("Cycle"), T ("Durée d'un tour de l'écosystème, en générations (voir « Évolution : tous les »). Long = changements lents."), 40);
    preparerReglette (ecoVie, T ("Vie"), T ("À quel point l'écosystème agit. 0 % : rien. 100 % : une courbe peut disparaître complètement quand elle se retire."), 30);
    ecoCycle.attache = std::make_unique<AttacheSlider> (processor.apvts, "eco_cycle", ecoCycle.slider);
    ecoVie.attache = std::make_unique<AttacheSlider> (processor.apvts, "eco_vie", ecoVie.slider);
    ecoCycle.slider.setDoubleClickReturnValue (true, 16.0);
    ecoCycle.slider.setTextValueSuffix (T (" gén."));
    ecoVie.slider.setDoubleClickReturnValue (true, 50.0);
    preparerReglette (ecoDensite, T ("Densité"), T ("Ce que l'écosystème fait au détail. Une courbe qui se retire devient aussi plus pauvre : "
                                                     "elle tient ses valeurs par paliers au lieu de glisser. 0 % : seule l'amplitude bouge."), 58);
    ecoDensite.attache = std::make_unique<AttacheSlider> (processor.apvts, "eco_densite", ecoDensite.slider);
    ecoDensite.slider.setDoubleClickReturnValue (true, 50.0);
    preparerBouton (boutonEcoAide, T ("Fiches"), T ("Les fiches des 8 écosystèmes : d'où ils viennent, ce qu'ils imitent, ce qu'ils font au signal."),
                    [this] { ouvrirFiches(); });
    preparerNom (nomPas, {});
    nomPas.setColour (juce::Label::textColourId, palette::texteDoux);
    nomPas.setJustificationType (juce::Justification::centredRight);

    // 0.15 : fenetre du bas a onglets, comme dans Cosmogony, le Drum Sequencer et Orbiter (avant : trois tiroirs).
    enteteBas.setPages ({ T ("Forme"), T ("Évolution"), T ("Interactions") },
                        { T ("Temps, grille, swing, décalage, amount, min / max, tilt, lissage de la courbe affichée."),
                          T ("Tirages de l'évolution, seeds, historique, modes. S'ouvre tout seul quand tu allumes E."),
                          T ("Ce que la courbe fait face à une autre : rôle, écoute, couplage, mémoire, zone qui varie.") });
    enteteBas.dessinerIcone = [] (juce::Graphics& g, juce::Rectangle<float> zoneIcone, int page, juce::Colour encre, double t)
    { panneaux::dessinerOnglet (g, zoneIcone, page, encre, t); };
    enteteBas.onChoix = [this] (int page) { ouvrirTiroir (pagesBas[static_cast<size_t> (page)]); };
    enteteBas.onReplie = [this] (bool replier) { ouvrirTiroir (pagesBas[static_cast<size_t> (pageBas)], ! replier); };
    addAndMakeVisible (enteteBas);

    // v1.0 : export MIDI (clic : dans le dossier Exports ; glisser : directement dans le DAW) et sorties automatisables.
    boutonExporter.setButtonText (T ("⇣ Export MIDI"));
    boutonExporter.setTooltip (T ("Glisse ce bouton sur une piste du DAW : un clip MIDI avec les CC des courbes (évolution et écosystème compris), "
                                  "depuis le début du morceau. Clic : le range dans le dossier Exports. Durée et format : engrenage."));
    boutonExporter.fichiers = [this] { return exporterFichiers(); };
    boutonExporter.onClick = [this] { exporterClic(); };
    addAndMakeVisible (boutonExporter);
    preparerBascule (sortiesAuto, T ("Sorties automatisables"), T ("Allumé : chaque courbe pousse sa valeur sur « Sortie 1 » à « Sortie 8 », des paramètres "
                                                                  "que le DAW sait enregistrer en automation (armer l'écriture d'automation, puis Play)."));
    sortiesAuto.setToggleState (processor.sortiesAutomatisables.load(), juce::dontSendNotification);
    sortiesAuto.onClick = [this]
    {
        processor.sortiesAutomatisables = sortiesAuto.getToggleState();
        message (sortiesAuto.getToggleState() ? T ("Sorties 1-8 actives : arme l'automation dans le DAW sur Biocycles, puis Play.") : juce::String());
    };

    // Cosmogony : l'energie du live ouvre ou referme toutes les courbes.
    preparerNom (nomCosmogony, "Cosmogony");
    suitCosmogony.addItemList ({ T ("Ne suit pas"), T ("Énergie générale"), "Bus 1 Kick/Snare", "Bus 2 Basse", "Bus 3 Hats", "Bus 4 Percs",
                                 "Bus 5 Pads", "Bus 6 Accords", "Bus 7 Leads", "Bus 8 FX" }, 1);
    suitCosmogony.setSelectedItemIndex (juce::jlimit (0, 9, processor.suitEnergie.load()), juce::dontSendNotification);
    suitCosmogony.setTooltip (T ("Avec Cosmogony dans le live : l'énergie choisie ouvre (au-dessus de 50 %) ou referme (en dessous) "
                                 "toutes les courbes. À 50 %, rien ne change. Gardé dans le projet."));
    suitCosmogony.onChange = [this] { processor.suitEnergie = suitCosmogony.getSelectedItemIndex(); };
    addAndMakeVisible (suitCosmogony);
    // 0.14 : un Orbiter sur la meme piste
    suitOrbiterB.setButtonText (T ("Suivre Orbiter"));
    suitOrbiterB.setToggleState (processor.suitOrbiter.load(), juce::dontSendNotification);
    suitOrbiterB.setTooltip (T ("Éteint par défaut depuis la 0.14.2. Avec un Orbiter sur la même piste : son énergie ouvre ou referme les courbes (à la place de Cosmogony), "
                                "l'évolution par mesures se cale sur la longueur de sa grille, et ses drops relancent les courbes "
                                "à l'impact. Orbiter cache alors ses propres courbes. Gardé dans le projet."));
    suitOrbiterB.onClick = [this] { processor.suitOrbiter = suitOrbiterB.getToggleState(); };
    addAndMakeVisible (suitOrbiterB);
    // 0.17 : les memes courbes que l'Orbiter de la piste (le second ouvert reprend celles du premier)
    partageB.setButtonText (T ("Courbes d'Orbiter"));
    partageB.setToggleState (processor.partageCourbes.load(), juce::dontSendNotification);
    partageB.setTooltip (T ("Allumé par défaut. Avec un Orbiter sur la même piste : les deux ont les mêmes courbes. Le second ouvert reprend "
                            "celles du premier, puis une courbe changée d'un côté passe de l'autre. Biocycles envoie leurs CC, Orbiter se tait. "
                            "Indépendant de Suivre Orbiter. Gardé dans le projet."));
    partageB.onClick = [this] { processor.partageCourbes = partageB.getToggleState(); };
    addAndMakeVisible (partageB);

    // v1.0 : engrenage et tuto.
    boutonReglages.setTooltip (T ("Réglages de Biocycles sur ce poste : affichage, dossiers, export, sortie MIDI."));
    boutonReglages.onClick = [this] { ouvrirReglages(); };
    addAndMakeVisible (boutonReglages);
    boutonTuto.setTooltip (T ("Aide : relancer le tuto de premier lancement (touche ?)."));
    boutonTuto.onClick = [this] { lancerTuto(); };
    addAndMakeVisible (boutonTuto);
    addAndMakeVisible (voyantBoson);
    voyantBoson.setRelie (false);
    preparerBouton (retirerMapping, T ("Retirer le mapping"), T ("La courbe affichée ne pilote plus son réglage (le plugin, lui, reste chargé). "
                                                                "Aussi : clic droit sur l'onglet de la courbe."),
                    [this]
                    {
                        const auto nom = processor.nomPilote (onglet);
                        processor.oublierCible (onglet);
                        processor.retirerLiaison (onglet);
                        message (T ("Mapping retiré") + (nom.isNotEmpty() ? T (" : ") + nom : juce::String()) + ".");
                    });
    boutonSortie.setTooltip (T ("Sortie CC de la courbe affichée : départ, écoute, numéro et canal de CC, sorties automatisables."));
    boutonSortie.onClick = [this] { ouvrirTiroir (Tiroir::sortie, ! tiroirOuvert (Tiroir::sortie)); };
    addAndMakeVisible (boutonSortie);
    fondSortie.titre = T ("SORTIE · CC");
    addChildComponent (fondSortie);
    for (auto* e : { &emblemeEco, &emblemeCycle, &emblemeVie, &emblemeDensite })
        addAndMakeVisible (e);

    preparerNom (nomModes, T ("Mode"));
    {
        const auto noms = PluginProcessor::nomsModesEvolution();
        juce::String aideModes = T ("Règle d'un coup toutes les courbes ouvertes : chances (garder, revenir, varier), mémoire et rôles. "
                                    "Allume aussi leur évolution. Tu peux affiner ensuite.\n");
        for (int m = 0; m < noms.size(); ++m)
        {
            modes.addItem (noms[m], m + 1);
            aideModes << "\n" << noms[m] << " : " << PluginProcessor::aideModeEvolution (m);
        }
        modes.setTextWhenNothingSelected (T ("Choisir un mode d'évolution…"));
        modes.setTooltip (aideModes);
        modes.setSelectedId (processor.modeEvolution.load() + 1, juce::dontSendNotification);
        modes.onChange = [this]
        {
            const int m = modes.getSelectedId() - 1;
            if (m < 0)
                return;
            memoriser();
            processor.appliquerModeEvolution (m);
            majEvolution (true);
            message (T ("Mode ") + modes.getText() + " : " + PluginProcessor::aideModeEvolution (m));
        };
        addAndMakeVisible (modes);
    }
    preparerNom (nomCycles, {});
    rythme.addItemList ({ T ("Chaque itération"), T ("Toutes les N mesures") }, 1);
    rythme.setTooltip (T ("Quand l'évolution tire au sort. Chaque itération : à la fin de chaque cycle de la courbe, quelle que soit sa longueur. "
                          "N mesures : toutes les courbes changent au même moment, toutes les N mesures."));
    attacheRythme = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "evol_rythme", rythme);
    rythme.onChange = [this] { majEvolution (true); };
    addAndMakeVisible (rythme);
    cycles.setRange (1.0, 16.0, 1.0);
    cycles.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 36, 22);
    cycles.setColour (juce::Slider::textBoxOutlineColourId, palette::grilleForte);
    cycles.onValueChange = [this]
    {
        if (majEnCours)
            return;
        if (processor.apvts.getRawParameterValue ("evol_rythme")->load() > 0.5f)
        {
            if (auto* mesures = processor.apvts.getParameter ("evol_mesures"))
                mesures->setValueNotifyingHost (mesures->convertTo0to1 (static_cast<float> (cycles.getValue())));
        }
        else
            processor.setEvo (onglet, evoCommune(), evo::cycles, static_cast<float> (cycles.getValue()));
    };
    addAndMakeVisible (cycles);
    preparerNom (titreIssues, T ("À chaque tirage, chances de…"));
    titreIssues.setColour (juce::Label::textColourId, palette::texte);
    static const char* nomsIssues[5] = { "Garder", "Revenir", "Varier", "Changer", "Intensité" };
    static const char* aidesIssues[5] = { "Garder la courbe en cours.", "Revenir à ta courbe (celle de l'éditeur).",
                                          "Inventer une variante dans la même famille.", "Passer à une autre famille (choisie avec les chances par famille).",
                                          "À quel point les variantes s'éloignent : 0 = même réglages, nouveau tirage ; 100 = tout au hasard." };
    for (int i = 0; i < 5; ++i)
    {
        auto& l = issues[static_cast<size_t> (i)];
        preparerNom (l.nom, T (nomsIssues[i]));
        preparerNom (l.pourcent, {});
        l.pourcent.setJustificationType (juce::Justification::centredRight);
        l.slider.setRange (0.0, 100.0, 0.1);
        l.slider.setTooltip (T (aidesIssues[i]));
        l.slider.setDoubleClickReturnValue (true, 50.0);
        l.slider.onValueChange = [this, i]
        {
            if (! majEnCours)
            {
                processor.setEvo (onglet, evoCommune(), i, static_cast<float> (issues[static_cast<size_t> (i)].slider.getValue()));
                majEvolution (true);
            }
        };
        addAndMakeVisible (l.slider);
    }
    preparerNom (titreFamilles, T ("Chances par famille"));
    titreFamilles.setColour (juce::Label::textColourId, palette::texte);
    for (int g = 0; g < courbes::nombreGroupes; ++g)
    {
        preparerNom (nomsGroupes[static_cast<size_t> (g)], T (courbes::nomGroupe (g)));
        nomsGroupes[static_cast<size_t> (g)].setColour (juce::Label::textColourId, palette::texte);
        preparerBouton (groupeTout[static_cast<size_t> (g)], T ("Tout"), T ("Met toutes les familles de ce groupe à 50 %."),
                        [this, g] { reglerFamilles ([this, g] (int f) { return courbes::groupeFamille (f) == g ? 50.0f : processor.getEvo (onglet, evoCommune(), evo::poids0 + f); }); });
        preparerBouton (groupeRien[static_cast<size_t> (g)], T ("Rien"), T ("Met toutes les familles de ce groupe à 0 (jamais choisies)."),
                        [this, g] { reglerFamilles ([this, g] (int f) { return courbes::groupeFamille (f) == g ? 0.0f : processor.getEvo (onglet, evoCommune(), evo::poids0 + f); }); });
    }
    for (int f = 0; f < courbes::nombreFamilles; ++f)
    {
        auto& l = poids[static_cast<size_t> (f)];
        preparerNom (l.nom, T (courbes::nomFamille (f)));
        preparerNom (l.pourcent, {});
        l.pourcent.setJustificationType (juce::Justification::centredRight);
        l.slider.setRange (0.0, 100.0, 0.1);
        l.slider.setDoubleClickReturnValue (true, 50.0);
        l.slider.setTooltip (T ("Chance de choisir cette famille quand l'évolution change de famille. 0 = jamais."));
        l.slider.onValueChange = [this, f]
        {
            if (! majEnCours)
            {
                processor.setEvo (onglet, evoCommune(), evo::poids0 + f, static_cast<float> (poids[static_cast<size_t> (f)].slider.getValue()));
                majEvolution (true);
            }
        };
        addAndMakeVisible (l.slider);
        preparerBouton (l.seule, "S", T ("Solo, comme sur une table de mixage : seules les familles en solo sont tirées, à parts égales "
                                         "(une : 100 %, deux : 50 % chacune…)."),
                        [this, f]
                        {
                            processor.setSolo (onglet, evoCommune(), f, ! processor.getSolo (onglet, evoCommune(), f));
                            majEvolution (true);
                        });
    }

    // 0.15 : curseurs a point lumineux. Ambre : ce qui change avec le temps ; la couleur de la courbe : ses reglages
    // a elle (lierOnglet) ; orange : le reste.
    style.curseursPoint = true;
    for (auto* s : { &ecoCycle.slider, &ecoVie.slider, &fondu.slider, &coherence.slider })
        droz::ui::colorerCurseur (*s, droz::ui::colours::evolution);
    for (auto& l : issues)
        droz::ui::colorerCurseur (l.slider, droz::ui::colours::evolution);

    preparerPilotables();
    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setLookAndFeel (&style); // apres avoir ajoute les controles (docs/PIEGES.md)
    lierOnglet (processor.ongletAffiche.load());
    setResizable (true, true);
    setResizeLimits (840, 600, 2800, 2000); // v0.8 : de 60 % a 200 % (tout grandit ou rapetisse d'un bloc)
    setSize (width, height);
    ready = true;
    appliquerPreferences (false);
    majTiroirs();
    if (! preferences::tutoVu())
        lancerTuto();
    timerCallback(); // premier affichage complet, sans attendre le minuteur
    startTimerHz (30);
    PluginProcessor::journalLien ("fenetre : ouverte");
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//== Preparation des composants =================================================
void PluginEditor::preparerNom (juce::Label& l, const juce::String& texte)
{
    l.setText (texte, juce::dontSendNotification);
    l.setFont (droz::ui::body (13.0f));
    l.setColour (juce::Label::textColourId, palette::texteDoux);
    l.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (l);
}

void PluginEditor::preparerReglette (Reglette& r, const juce::String& nom, const juce::String& aideTexte, int largeurTexte)
{
    r.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, largeurTexte, 20);
    r.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    r.slider.setTooltip (aideTexte + T ("\nDouble-clic : valeur par défaut."));
    addAndMakeVisible (r.slider);
    preparerNom (r.nom, nom);
}

void PluginEditor::preparerBascule (juce::TextButton& b, const juce::String& texte, const juce::String& aideTexte)
{
    b.setButtonText (texte);
    b.setClickingTogglesState (true);
    b.setTooltip (aideTexte);
    addAndMakeVisible (b);
}

void PluginEditor::preparerBouton (juce::TextButton& b, const juce::String& texte, const juce::String& aideTexte, std::function<void()> action)
{
    b.setButtonText (texte);
    b.setTooltip (aideTexte);
    b.onClick = std::move (action);
    addAndMakeVisible (b);
}

void PluginEditor::attacher (Reglette& r, const char* base)
{
    r.attache.reset();
    r.attache = std::make_unique<AttacheSlider> (processor.apvts, PluginProcessor::id (onglet, base), r.slider);
    if (auto* param = processor.param (onglet, base))
        r.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

/** Affiche l'onglet `t` : rattache tous les reglages a ses parametres, reprend sa courbe. */
void PluginEditor::lierOnglet (int t)
{
    onglet = juce::jlimit (0, juce::jmax (0, processor.getNbCourbes() - 1), t);
    generations.setActif (onglet);
    processor.ongletAffiche = onglet;
    for (int i = 0; i < onglets.size(); ++i)
        onglets[i]->setToggleState (i == onglet, juce::dontSendNotification);

    vue.setActif (onglet);
    majCalques();
    for (auto& m : reglagesFamille)
        droz::ui::colorerCurseur (m.slider, palette::onglet (onglet));
    for (auto* s : { &longueur, &swing.slider, &decalage.slider, &amount.slider, &minimum.slider, &maximum.slider, &tilt.slider, &lissage.slider, &couplage.slider, &grain.slider })
        droz::ui::colorerCurseur (*s, palette::onglet (onglet));

    const auto id = [this] (const char* base) { return PluginProcessor::id (onglet, base); };
    attacheLongueur.reset();
    attacheLongueur = std::make_unique<juce::ParameterAttachment> (*processor.param (onglet, "longueur"), [this] (float) { majLongueurs(); }, nullptr);
    attacheTernaire.reset();
    attacheTernaire = std::make_unique<AttacheBouton> (processor.apvts, id ("ternaire"), ternaire);
    attacheGrille.reset();
    attacheGrille = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id ("grille"), grille);
    attacheGrilleTernaire.reset();
    attacheGrilleTernaire = std::make_unique<AttacheBouton> (processor.apvts, id ("grille_ternaire"), grilleTernaire);
    attacheDepart.reset();
    attacheDepart = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id ("depart"), depart);
    attacheCadenas.reset();
    attacheCadenas = std::make_unique<AttacheBouton> (processor.apvts, id ("verrou"), cadenas);
    attacher (fondu, "fondu");
    attacheEvolution.reset();
    attacheEvolution = std::make_unique<AttacheBouton> (processor.apvts, id ("evolution"), evolution);
    attacheLie.reset();
    attacheLie = std::make_unique<AttacheBouton> (processor.apvts, id ("lie"), lie);
    attacheCc.reset();
    attacheCc = std::make_unique<AttacheSlider> (processor.apvts, id ("cc"), cc);
    attacheCanal.reset();
    attacheCanal = std::make_unique<AttacheSlider> (processor.apvts, id ("canal"), canal);
    attacheSortieCc.reset();
    attacheSortieCc = std::make_unique<AttacheBouton> (processor.apvts, id ("sortie_cc"), sortieCc);
    attacher (swing, "swing");
    attacher (decalage, "phase");
    attacher (amount, "amount");
    attacher (minimum, "moins");
    attacher (maximum, "plus");
    attacher (lissage, "lissage");
    attacher (coherence, "coherence");
    attacher (couplage, "couplage");
    attacher (grain, "grain");
    attacher (tilt, "tilt");
    attacheZone.reset();
    attacheZone = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id ("zone"), zone);
    attacheRole.reset();
    attacheRole = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id ("role"), role);
    attacheReference.reset();
    attacheReference = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id ("reference"), reference);
    majEpingles();

    versionConnue = -1;
    versionLectureConnue = -1;
    reprendreCourbe();
    majLongueurs();
    majEvolution (true);
    for (auto* c : getChildren())
        c->repaint();
    repaint();
}

//== Courbe ======================================================================
PluginEditor::Etat PluginEditor::etatActuel() const
{
    Etat e;
    e.courbe = vue.getCourbe (onglet);
    e.famille = famille;
    e.membre = membre;
    e.reglage = reglage;
    e.modifiee = modifiee;
    return e;
}

PluginEditor::Etat PluginEditor::etatOnglet (int t) const
{
    if (t == onglet)
        return etatActuel();
    Etat e;
    e.courbe = processor.getCourbe (t);
    e.famille = processor.getFamille (t);
    e.membre = processor.getMembre (t);
    e.reglage = processor.getReglage (t);
    return e;
}

void PluginEditor::memoriser()
{
    // v0.7 : l'annulation vit dans le processeur (tout l'ensemble, et elle survit a la fermeture de la fenetre).
    processor.noterPourAnnuler();
}

void PluginEditor::appliquer (const Etat& e, bool memoriserAvant)
{
    if (memoriserAvant)
        memoriser();
    famille = e.famille;
    membre = e.membre;
    reglage = e.reglage;
    modifiee = e.modifiee;
    vue.setCourbe (onglet, e.courbe);
    familles.setSelectedId (famille + 1, juce::dontSendNotification);
    afficherReglages();
    envoyerCourbe();
    majTitreMembre();
}

void PluginEditor::annuler()
{
    if (processor.annuler())
        apresAnnulation (T ("Annulé"));
}

void PluginEditor::retablir()
{
    if (processor.retablir())
        apresAnnulation (T ("Rétabli"));
}

void PluginEditor::apresAnnulation (const juce::String& quoi)
{
    reprendreCourbe();
    majCalques();
    resized();
    repaint();
    message (quoi);
}

void PluginEditor::majCalques()
{
    for (int t = 0; t < nombreOnglets; ++t)
    {
        const bool visible = t == onglet || (multi && processor.visible[static_cast<size_t> (t)].load());
        if (visible && t != onglet && processor.getVersionCourbe (t) != versionsCalques[static_cast<size_t> (t)])
        {
            vue.setCourbe (t, processor.getCourbe (t));
            versionsCalques[static_cast<size_t> (t)] = processor.getVersionCourbe (t);
        }
        vue.setCalque (t, visible, true);
    }
}

bool PluginEditor::keyPressed (const juce::KeyPress& k)
{
    if (panneauReglages != nullptr || fiches != nullptr || bibliotheque.ouverte())
        return false; // rien ne change derriere un panneau ouvert
    // 0.15 : raccourcis communs (droz::ui::lireTouche). Pas de drop ici : D et Echap repartent a l'hote.
    using R = droz::ui::Raccourci;
    int numero = 0;
    switch (droz::ui::lireTouche (k, numero))
    {
        case R::annuler: annuler(); return true;
        case R::retablir: retablir(); return true;
        case R::copier: boutonCopier.triggerClick(); return true;
        case R::coller: boutonColler.triggerClick(); return true;
        case R::aide: lancerTuto(); return true;
        case R::outil:
            if (numero > 1)
                return false;
            boutonCrayon.setToggleState (numero == 1, juce::dontSendNotification);
            vue.setCrayon (numero == 1);
            return true;
        case R::effacer:
        case R::drop:
        case R::annulerDrop:
        case R::aucun: break;
    }
    return false;
}

void PluginEditor::choisirMembre (int f, int m)
{
    Etat e;
    e.famille = juce::jlimit (0, courbes::nombreFamilles - 1, f);
    e.membre = juce::jlimit (0, courbes::membresParFamille - 1, m);
    e.reglage = courbes::membre (e.famille, e.membre);
    courbes::generer (e.famille, e.reglage, e.courbe);
    appliquer (e, true);
}

void PluginEditor::generer (bool toutAuHasard)
{
    auto& hasard = juce::Random::getSystemRandom();
    Etat e = etatActuel();
    e.reglage.graine = static_cast<uint32_t> (hasard.nextInt (1 << 30)) + 1u;
    if (toutAuHasard)
        for (auto& v : e.reglage.v)
            v = hasard.nextFloat();
    courbes::generer (e.famille, e.reglage, e.courbe);
    e.membre = -1;
    e.modifiee = false;
    appliquer (e, true);
}

void PluginEditor::regenerer()
{
    if (majEnCours)
        return;
    for (int i = 0; i < courbes::nombreReglages; ++i)
        reglage.v[static_cast<size_t> (i)] = static_cast<float> (reglagesFamille[static_cast<size_t> (i)].slider.getValue());
    courbes::Courbe c;
    courbes::generer (famille, reglage, c);
    membre = -1;
    modifiee = false;
    vue.setCourbe (onglet, c);
    envoyerCourbe();
    majTitreMembre();
}

void PluginEditor::transformer (std::function<bool (courbes::Courbe&)> f)
{
    Etat e = etatActuel();
    if (! f (e.courbe))
        return;
    e.modifiee = true;
    appliquer (e, true);
}

void PluginEditor::afficherReglages()
{
    repaintLogique (zoneMacros); // titre "Macros · famille"
    const juce::ScopedValueSetter<bool> svs (majEnCours, true);
    const auto& info = courbes::infoFamille (famille);
    for (int i = 0; i < courbes::nombreReglages; ++i)
    {
        auto& r = reglagesFamille[static_cast<size_t> (i)];
        r.nom.setText (T (info.reglages[i]), juce::dontSendNotification);
        r.slider.setValue (reglage.v[static_cast<size_t> (i)], juce::dontSendNotification);
        r.slider.setTooltip (T (info.aide) + T ("\nCe réglage refait la forme en direct."));
    }
    familles.setTooltip (T (info.aide));
}

void PluginEditor::envoyerCourbe()
{
    processor.setCourbe (onglet, vue.getCourbe (onglet), famille, membre, reglage);
    versionConnue = processor.getVersionCourbe (onglet);
    // Evolution eteinte : la seed suit la courbe. Allumee : la seed ne change qu'avec "Garder comme seed".
    if (! evolutionAllumee (onglet))
        processor.setSeed (onglet, seedActuelle());
}

bool PluginEditor::evolutionAllumee (int t) const
{
    return processor.valeur (t, "evolution") > 0.5f;
}

PluginProcessor::Seed PluginEditor::seedActuelle() const
{
    PluginProcessor::Seed sd;
    sd.courbe = vue.getCourbe (onglet);
    sd.famille = famille;
    sd.reglage = reglage;
    return sd;
}

void PluginEditor::menuDesSeeds()
{
    const auto stockees = processor.getSeedsStockees (onglet);
    juce::PopupMenu m, supprimer;
    m.addItem (1, T ("Stocker la seed actuelle"));
    for (int i = 0; i < static_cast<int> (stockees.size()); ++i)
    {
        if (i == 0)
            m.addSeparator();
        m.addItem (100 + i, stockees[static_cast<size_t> (i)].nom);
        supprimer.addItem (1000 + i, stockees[static_cast<size_t> (i)].nom);
    }
    if (! stockees.empty())
    {
        m.addSeparator();
        m.addSubMenu (T ("Supprimer"), supprimer);
    }
    juce::Component::SafePointer<PluginEditor> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuSeeds), [moi, stockees] (int choix)
    {
        if (moi == nullptr || choix == 0)
            return;
        const int t = moi->onglet;
        if (choix == 1)
        {
            auto sd = moi->processor.getSeed (t);
            sd.nom = T ("Seed ") + juce::String (stockees.size() + 1) + " (" + T (courbes::nomFamille (sd.famille)) + ")";
            moi->processor.stockerSeed (t, sd);
        }
        else if (choix >= 1000)
            moi->processor.supprimerSeed (t, choix - 1000);
        else if (choix - 100 < static_cast<int> (stockees.size()))
        {
            // Une seed stockee devient la seed et la courbe en cours.
            const auto& sd = stockees[static_cast<size_t> (choix - 100)];
            moi->processor.setSeed (t, sd);
            Etat e;
            e.courbe = sd.courbe;
            e.famille = sd.famille;
            e.membre = -1;
            e.reglage = sd.reglage;
            moi->appliquer (e, true);
        }
        moi->majEvolution (true);
    });
}

void PluginEditor::reprendreCourbe()
{
    versionConnue = processor.getVersionCourbe (onglet);
    famille = processor.getFamille (onglet);
    membre = processor.getMembre (onglet);
    reglage = processor.getReglage (onglet);
    modifiee = false;
    familles.setSelectedId (famille + 1, juce::dontSendNotification);
    vue.setCourbe (onglet, processor.getCourbe (onglet));
    afficherReglages();
    majTitreMembre();
}

void PluginEditor::montrerAide (juce::Component& depuis, const juce::String& texte)
{
    auto etiquette = std::make_unique<juce::Label>();
    etiquette->setText (texte, juce::dontSendNotification);
    etiquette->setFont (droz::ui::body (13.0f));
    etiquette->setJustificationType (juce::Justification::topLeft);
    etiquette->setColour (juce::Label::textColourId, palette::texte);
    etiquette->setSize (560, 330);
    juce::CallOutBox::launchAsynchronously (std::move (etiquette), depuis.getScreenBounds(), nullptr);
}

void PluginEditor::majTous()
{
    const int nb = processor.getNbCourbes();
    bool mute = true, solo = true, evol = true;
    for (int t = 0; t < nb; ++t)
    {
        mute = mute && processor.valeur (t, "mute") > 0.5f;
        solo = solo && processor.valeur (t, "solo") > 0.5f;
        evol = evol && processor.valeur (t, "evolution") > 0.5f;
    }
    toutMute.setBarre (! mute);
    toutSolo.setBarre (! solo);
    toutEvol.setBarre (! evol);
    // Retouches : allume (plein) quand toutes les courbes le sont, comme M, S et E sur les onglets.
    toutMute.setToggleState (mute, juce::dontSendNotification);
    toutSolo.setToggleState (solo, juce::dontSendNotification);
    toutEvol.setToggleState (evol, juce::dontSendNotification);
}

void PluginEditor::majParties()
{
    memoires.suivre();
    galaxieChoix.setSelectedId (processor.getGalaxie() + 1, juce::dontSendNotification);
    const auto nom = processor.getNomEnsemble();
    boutonEnsembles.setButtonText (nom.isEmpty() ? T ("Bibliothèque") : nom);
}

void PluginEditor::menuEnsembles()
{
    // Bibliotheque commune : Kits (ensembles), Courbes, Faisceaux, Evolution, Chaine (fiche son).
    juce::Component::SafePointer<PluginEditor> moi (this);
    auto c = biocycles_presets::client (processor, [moi] (const juce::String& m) {
        if (moi == nullptr)
            return;
        moi->apresAnnulation (m);
        moi->majParties();
    });
    bibliotheque.ouvrir (*this, std::move (c), 3, {}, zoneLogique, juce::AffineTransform::scale (zoom));
}

void PluginEditor::majTitreMembre()
{
    juce::String t;
    if (membre >= 0)
        t << T ("Forme ") << (membre + 1) << " / " << courbes::membresParFamille;
    else
        t << T ("Forme réglée");
    if (modifiee)
        t << T ("  ·  modifiée");
    nomMembre.setText (t, juce::dontSendNotification);
    // v1.0 : nombre de pas des familles a pas (gates, arpeges, sequences...).
    const int pas = courbes::nombrePas (famille, reglage);
    nomPas.setText (pas > 0 ? juce::String (pas) + T (" pas") : juce::String(), juce::dontSendNotification);
    boutonAnnuler.setEnabled (processor.peutAnnuler());
    boutonRetablir.setEnabled (processor.peutRetablir());
    boutonColler.setEnabled (pressePapier != nullptr);
}

void PluginEditor::majLongueurs()
{
    const bool avecTernaire = processor.valeur (onglet, "ternaire") > 0.5f;
    ternaireConnu = avecTernaire;
    longueursAutorisees.clear();
    const auto& l = PluginProcessor::longueurs();
    for (int i = 0; i < static_cast<int> (l.size()); ++i)
        if (avecTernaire || ! l[static_cast<size_t> (i)].ternaire)
            longueursAutorisees.push_back (i);

    const int indexJoue = PluginProcessor::longueurJouee (juce::roundToInt (processor.valeur (onglet, "longueur")), avecTernaire);
    int position = 0;
    for (int i = 0; i < static_cast<int> (longueursAutorisees.size()); ++i)
        if (longueursAutorisees[static_cast<size_t> (i)] == indexJoue)
            position = i;

    const juce::ScopedValueSetter<bool> svs (majEnCours, true);
    longueur.setRange (0.0, static_cast<double> (longueursAutorisees.size() - 1), 1.0);
    longueur.setValue (position, juce::dontSendNotification);
    longueur.updateText();
    majGrille();
}

void PluginEditor::majGrille()
{
    const double npm = processor.noiresParMesure.load();
    const double cycle = processor.cycleNoires (onglet, npm);
    const double caseN = juce::jmax (1.0e-3, processor.caseNoires (onglet));
    vue.setGrille (cycle / caseN, 1.0 / caseN, npm / caseN);
}

//== Mes courbes =================================================================
juce::File PluginEditor::fichierMesCourbes() const
{
    return preferences::fichierMesCourbes();
}

//== v1.0 : tiroirs, export, reglages, tuto ======================================
void PluginEditor::ouvrirTiroir (Tiroir i, bool ouvert)
{
    // Un seul tiroir ouvert a la fois.
    const int bit = 1 << static_cast<int> (i);
    const int avant = processor.tiroirs.load();
    const int sortieBit = 1 << static_cast<int> (Tiroir::sortie);
    int apres = ouvert ? (bit | (avant & sortieBit)) : (avant & ~bit);
    if (i == Tiroir::sortie) // la carte Sortie CC ne ferme pas le tiroir ouvert
        apres = ouvert ? (avant | bit) : (avant & ~bit);
    processor.tiroirs = apres; // meme sans changement : un etat recharge a pu ouvrir une autre page que celle montree
    majTiroirs();
}

void PluginEditor::majTiroirs()
{
    int ouverte = -1;
    for (int k = 0; k < static_cast<int> (pagesBas.size()); ++k)
        if (tiroirOuvert (pagesBas[static_cast<size_t> (k)]))
        {
            if (ouverte < 0)
                ouverte = pageBas = k;
            else // ancien projet avec plusieurs tiroirs ouverts : une page a la fois
                processor.tiroirs = processor.tiroirs.load() & ~(1 << static_cast<int> (pagesBas[static_cast<size_t> (k)]));
        }
    enteteBas.setEtat (pageBas, -1, ouverte < 0);
    boutonSortie.setToggleState (tiroirOuvert (Tiroir::sortie), juce::dontSendNotification);
    resized();
    repaint();
}

juce::StringArray PluginEditor::exporterFichiers()
{
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Biocycles export");
    dossier.deleteRecursively();
    dossier.createDirectory();
    juce::StringArray liste;
    for (const auto& f : processor.exporterMidi (dossier, preferences::exportGenerations(), preferences::exportFormat() == 1))
        liste.add (f.getFullPathName());
    if (liste.isEmpty())
        message (T ("Export : aucune courbe à exporter (une courbe muette ou sans évolution exporte quand même sa forme)."));
    return liste;
}

void PluginEditor::exporterClic()
{
    const auto dossier = preferences::dossierExports();
    dossier.createDirectory();
    const auto fichiers = processor.exporterMidi (dossier, preferences::exportGenerations(), preferences::exportFormat() == 1);
    if (fichiers.isEmpty())
    {
        message (T ("Export : rien à écrire."));
        return;
    }
    fichiers.getFirst().revealToUser();
    message (T ("Export : ") + juce::String (fichiers.size()) + (fichiers.size() > 1 ? T (" fichiers MIDI dans ") : T (" fichier MIDI dans "))
             + dossier.getFullPathName() + T (". Astuce : glisse le bouton directement sur une piste."));
}

void PluginEditor::appliquerPreferences (bool taille)
{
    generations.specimensVisibles = preferences::specimens();
    generations.repaint();
    infobulles.setMillisecondsBeforeTipAppears (preferences::infobulles() ? 500 : 3600000);
    if (taille)
        setSize (1400 * preferences::taille() / 100, 1000 * preferences::taille() / 100);
}

void PluginEditor::ouvrirReglages()
{
    if (panneauReglages != nullptr)
    {
        panneauReglages.reset();
        boutonReglages.setToggleState (false, juce::dontSendNotification);
        return;
    }
    panneauReglages = std::make_unique<panneaux::Reglages>();
    int tailleConnue = preferences::taille();
    panneauReglages->onChange = [this, tailleConnue]() mutable
    {
        const bool taille = preferences::taille() != tailleConnue;
        tailleConnue = preferences::taille();
        appliquerPreferences (taille);
    };
    panneauReglages->onFermer = [this]
    {
        juce::MessageManager::callAsync ([moi = juce::Component::SafePointer<PluginEditor> (this)]
                                         {
                                             if (moi != nullptr && moi->panneauReglages != nullptr)
                                                 moi->ouvrirReglages();
                                         });
    };
    panneauReglages->onTuto = [this]
    {
        juce::MessageManager::callAsync ([moi = juce::Component::SafePointer<PluginEditor> (this)]
                                         {
                                             if (moi == nullptr)
                                                 return;
                                             if (moi->panneauReglages != nullptr)
                                                 moi->ouvrirReglages();
                                             moi->lancerTuto();
                                         });
    };
    panneauReglages->onDossiersVst3 = [this] { menuEmplacement (0); };
    panneauReglages->setLookAndFeel (&style);
    addAndMakeVisible (*panneauReglages);
    boutonReglages.setToggleState (true, juce::dontSendNotification);
    resized();
    panneauReglages->toFront (true);
    panneauReglages->grabKeyboardFocus();
}

void PluginEditor::menuCourbe (int t)
{
    const auto cible = processor.getCible (t);
    const auto nom = processor.nomPilote (t);
    juce::PopupMenu m;
    m.addSectionHeader (T ("Courbe ") + juce::String (t + 1));
    const auto liaison = processor.getLiaison (t);
    m.addItem (1, cible.valide() || liaison.valide() ? T ("Retirer le mapping : ") + processor.nomPilote (t) : T ("Aucun mapping (Map pour en créer un)"),
               cible.valide() || liaison.valide());
    m.addItem (2, T ("Ouvrir le plugin visé"), cible.valide() && processor.hote.occupe (cible.emplacement));
    // 0.19 : piloter un reglage d'une autre courbe. Identifiants : 100 + courbe * 100 + reglage.
    juce::PopupMenu autres;
    for (int k = 0; k < processor.getNbCourbes(); ++k)
    {
        if (k == t)
            continue;
        juce::PopupMenu reglages;
        for (int r = 0; r < relatif::nombreReglages; ++r)
            reglages.addItem (100 + k * 100 + r, processor.nomReglageCourbe (k, r), true, liaison.courbe == k && liaison.reglage == r);
        const bool possible = processor.peutPiloter (t, k);
        autres.addSubMenu (T ("Courbe ") + juce::String (k + 1) + (possible ? juce::String() : T (" (elle pilote déjà celle-ci)")), reglages, possible);
    }
    m.addSubMenu (T ("Piloter une autre courbe"), autres, processor.getNbCourbes() > 1);
    juce::Component::SafePointer<PluginEditor> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (onglets[t]), [moi, t, nom, cible] (int choix)
    {
        if (moi == nullptr)
            return;
        if (choix >= 100)
            moi->brancher ((choix - 100) / 100, (choix - 100) % 100, t);
        else if (choix == 1)
        {
            moi->processor.oublierCible (t);
            moi->processor.retirerLiaison (t);
            moi->message (T ("Courbe ") + juce::String (t + 1) + T (" : mapping retiré (") + nom + ").");
        }
        else if (choix == 2)
            moi->processor.hote.ouvrirFenetre (cible.emplacement);
    });
}

//== 0.19 : une courbe pilote un reglage d'une autre ============================================================
void PluginEditor::preparerPilotables()
{
    pilotables = { { relatif::rAmount, &amount.slider, &amount.nom, {} },       { relatif::rVitesse, &longueur, &nomLongueur, {} },
                   { relatif::rMinimum, &minimum.slider, &minimum.nom, {} },    { relatif::rMaximum, &maximum.slider, &maximum.nom, {} },
                   { relatif::rDecalage, &decalage.slider, &decalage.nom, {} }, { relatif::rTilt, &tilt.slider, &tilt.nom, {} },
                   { relatif::rSwing, &swing.slider, &swing.nom, {} },          { relatif::rLissage, &lissage.slider, &lissage.nom, {} },
                   { relatif::rFondu, &fondu.slider, &fondu.nom, {} },          { relatif::rCouplage, &couplage.slider, &couplage.nom, {} },
                   { relatif::rGrain, &grain.slider, &grain.nom, {} },          { relatif::rCoherence, &coherence.slider, &coherence.nom, {} } };
    for (int i = 0; i < courbes::nombreReglages; ++i)
        pilotables.push_back ({ relatif::rMacro1 + i, &reglagesFamille[static_cast<size_t> (i)].slider, &reglagesFamille[static_cast<size_t> (i)].nom, {} });
    for (auto& p : pilotables)
    {
        p.texte = p.nom->getText();
        p.curseur->intercepter = [this, r = p.reglage, c = p.curseur] (const juce::MouseEvent& e) { return clicPilotable (e, onglet, r, *c); };
    }
}

/** Le nom d'un reglage pilote prend la couleur de la courbe qui le pilote, et la nomme. */
void PluginEditor::majPilotables()
{
    for (auto& p : pilotables)
    {
        int source = -1;
        for (int t = 0; t < processor.getNbCourbes() && source < 0; ++t)
            if (const auto l = processor.getLiaison (t); l.courbe == onglet && l.reglage == p.reglage)
                source = t;
        const auto nom = p.reglage >= relatif::rMacro1 ? processor.nomReglageCourbe (onglet, p.reglage) : p.texte;
        const auto voulu = source < 0 ? nom : nom + T (" · courbe ") + juce::String (source + 1);
        if (p.reglage < relatif::rMacro1 || source >= 0 || p.source >= 0)
            if (p.nom->getText() != voulu)
                p.nom->setText (voulu, juce::dontSendNotification);
        if (source != p.source)
        {
            p.source = source;
            source >= 0 ? p.nom->setColour (juce::Label::textColourId, palette::onglet (source)) : p.nom->setColour (juce::Label::textColourId, palette::texteDoux);
        }
    }
}

bool PluginEditor::clicPilotable (const juce::MouseEvent& e, int courbe, int r, juce::Component& ou)
{
    if (e.mods.isPopupMenu())
    {
        menuPilotable (courbe, r, ou);
        return true;
    }
    if (! processor.modeMap.load())
        return false;
    brancher (courbe, r, -1);
    return true;
}

void PluginEditor::menuPilotable (int courbe, int r, juce::Component& ou)
{
    juce::PopupMenu m;
    m.addSectionHeader (processor.nomReglageCourbe (courbe, r) + T (" de la courbe ") + juce::String (courbe + 1));
    bool pilote = false;
    for (int t = 0; t < processor.getNbCourbes(); ++t)
    {
        if (t == courbe)
            continue;
        const auto l = processor.getLiaison (t);
        const bool ici = l.courbe == courbe && l.reglage == r;
        pilote = pilote || ici;
        const auto deja = ici ? juce::String() : processor.nomPilote (t);
        m.addItem (1 + t, T ("Piloter avec la courbe ") + juce::String (t + 1) + (deja.isNotEmpty() ? T (" (à la place de : ") + deja + ")" : juce::String()),
                   processor.peutPiloter (t, courbe), ici);
    }
    m.addItem (50, T ("Piloter avec une nouvelle courbe"), processor.getNbCourbes() < nombreOnglets);
    if (pilote)
        m.addItem (51, T ("Ne plus piloter ce réglage"));
    juce::Component::SafePointer<PluginEditor> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (ou), [moi, courbe, r] (int choix)
    {
        if (moi == nullptr || choix == 0)
            return;
        auto& pr = moi->processor;
        if (choix == 51)
        {
            for (int t = 0; t < pr.getNbCourbes(); ++t)
                if (const auto l = pr.getLiaison (t); l.courbe == courbe && l.reglage == r)
                    pr.retirerLiaison (t);
            moi->message (T ("Plus aucune courbe ne pilote : ") + pr.nomReglageCourbe (courbe, r) + ".");
        }
        else
            moi->brancher (courbe, r, choix == 50 ? pr.ajouterCourbe() : choix - 1);
    });
}

void PluginEditor::brancher (int courbe, int r, int source)
{
    const int t = processor.piloter (courbe, r, source);
    message (t >= 0 ? T ("Courbe ") + juce::String (t + 1) + T (" → ") + processor.nomPilote (t) + T (". Son Amount dose l'effet.")
                    : T ("Impossible : il n'y a plus de courbe libre, ou cela ferait une boucle."));
    resized(); // une courbe a pu s'ouvrir
    repaint();
}

void PluginEditor::ouvrirFiches()
{
    const int k = juce::roundToInt (processor.apvts.getRawParameterValue ("eco_type")->load());
    fiches = std::make_unique<panneaux::Fiches> (k > 0 ? k : 1);
    const auto fermer = [this]
    {
        juce::MessageManager::callAsync ([moi = juce::Component::SafePointer<PluginEditor> (this)]
                                         {
                                             if (moi != nullptr)
                                                 moi->fiches.reset();
                                         });
    };
    fiches->onFermer = fermer;
    fiches->onChoisir = [this, fermer] (int type)
    {
        if (auto* q = processor.apvts.getParameter ("eco_type"))
            q->setValueNotifyingHost (q->convertTo0to1 (static_cast<float> (type)));
        message (T ("Écosystème : ") + T (courbes::ecosysteme::nom (type)) + T (". Il agit sur les courbes dont E est allumé."));
        fermer();
    };
    fiches->setLookAndFeel (&style);
    addAndMakeVisible (*fiches);
    resized();
    fiches->grabKeyboardFocus();
}

juce::Rectangle<int> PluginEditor::zoneTuto (int etape) const
{
    switch (etape)
    {
        case 0: return emplacements[0].getBounds();
        case 1: return boutonMap.getBounds();
        case 2: return vue.getBounds();
        case 3: return zoneVisuel;
        case 4: return zoneEco.getUnion (onglets[onglet]->getBounds());
        default: return {};
    }
}

void PluginEditor::lancerTuto()
{
    tuto = std::make_unique<panneaux::Tuto>();
    tuto->zone = [this] (int e) { return zoneTuto (e); };
    tuto->onFin = [this]
    {
        juce::MessageManager::callAsync ([moi = juce::Component::SafePointer<PluginEditor> (this)]
                                         {
                                             if (moi != nullptr)
                                                 moi->tuto.reset();
                                         });
    };
    tuto->setLookAndFeel (&style);
    addAndMakeVisible (*tuto);
    tutoVersionCourbe = processor.getVersionCourbe (onglet);
    tutoPhase = -1.0f;
    resized();
    tuto->toFront (false);
}

void PluginEditor::suivreTuto()
{
    if (tuto == nullptr)
        return;
    const int e = tuto->etape();
    bool fait = false;
    switch (e)
    {
        case 0:
            for (int k = 0; k < Hote::maxPlugins; ++k)
                fait = fait || processor.hote.occupe (k);
            break;
        case 1:
            for (int t = 0; t < processor.getNbCourbes(); ++t)
                fait = fait || processor.getCible (t).valide();
            break;
        case 2:
            fait = processor.getVersionCourbe (onglet) != tutoVersionCourbe;
            break;
        case 3:
        {
            const float ph = processor.phaseAffichee[static_cast<size_t> (onglet)].load();
            fait = tutoPhase >= 0.0f && std::abs (ph - tutoPhase) > 1.0e-4f;
            tutoPhase = ph;
            break;
        }
        case 4:
            fait = processor.apvts.getRawParameterValue ("eco_type")->load() > 0.5f;
            break;
        default: break;
    }
    if (fait)
    {
        tuto->gesteFait (e);
        if (tuto != nullptr)
        {
            tutoVersionCourbe = processor.getVersionCourbe (onglet);
            tutoPhase = -1.0f;
        }
    }
}

void PluginEditor::menuMesCourbes()
{
    auto racine = juce::parseXML (fichierMesCourbes());
    juce::PopupMenu m, supprimer;
    m.addItem (1, T ("Enregistrer la courbe actuelle…"));
    int n = 0;
    juce::StringArray noms;
    if (racine != nullptr)
        for (auto* e : racine->getChildIterator())
            noms.add (e->getStringAttribute ("nom"));
    if (! noms.isEmpty())
    {
        m.addSeparator();
        for (const auto& nom : noms)
        {
            m.addItem (100 + n, nom);
            supprimer.addItem (1000 + n, nom);
            ++n;
        }
        m.addSeparator();
        m.addSubMenu (T ("Supprimer"), supprimer);
    }

    juce::Component::SafePointer<PluginEditor> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&mesCourbes), [moi, noms] (int choix)
    {
        if (moi == nullptr || choix == 0)
            return;
        const auto fichier = moi->fichierMesCourbes();
        auto doc = juce::parseXML (fichier);
        if (doc == nullptr)
            doc = std::make_unique<juce::XmlElement> ("MES_COURBES");

        if (choix == 1)
        {
            auto* fenetre = new juce::AlertWindow (T ("Enregistrer la courbe"), T ("Nom de la courbe :"), juce::MessageBoxIconType::NoIcon, moi);
            fenetre->setLookAndFeel (&moi->style);
            fenetre->addTextEditor ("nom", T (courbes::nomFamille (moi->famille)) + " " + juce::String (noms.size() + 1));
            fenetre->addButton (T ("Enregistrer"), 1, juce::KeyPress (juce::KeyPress::returnKey));
            fenetre->addButton (T ("Annuler"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
            fenetre->enterModalState (true, juce::ModalCallbackFunction::create ([moi, fenetre] (int r)
            {
                if (moi == nullptr || r != 1)
                    return;
                const auto nom = fenetre->getTextEditorContents ("nom").trim();
                if (nom.isEmpty())
                    return;
                const auto fichierCible = moi->fichierMesCourbes();
                auto docCible = juce::parseXML (fichierCible);
                if (docCible == nullptr)
                    docCible = std::make_unique<juce::XmlElement> ("MES_COURBES");
                auto* e = docCible->createNewChildElement ("COURBE");
                const auto& c = moi->vue.getCourbe (moi->onglet);
                juce::StringArray points;
                for (int i = 0; i < c.taille(); ++i)
                    points.add (juce::String (c.point (i).x, 5) + " " + juce::String (c.point (i).y, 5) + " "
                                + juce::String (c.point (i).tension, 4) + " " + juce::String (static_cast<int> (c.point (i).type)));
                e->setAttribute ("nom", nom);
                e->setAttribute ("famille", moi->famille);
                e->setAttribute ("points", points.joinIntoString (";"));
                fichierCible.getParentDirectory().createDirectory();
                docCible->writeTo (fichierCible);
            }), true);
            return;
        }

        if (choix >= 1000)
        {
            if (auto* e = doc->getChildElement (choix - 1000))
                doc->removeChildElement (e, true);
            fichier.getParentDirectory().createDirectory();
            doc->writeTo (fichier);
            return;
        }

        if (auto* e = doc->getChildElement (choix - 100))
        {
            Etat etat = moi->etatActuel();
            etat.courbe.vider();
            for (const auto& morceau : juce::StringArray::fromTokens (e->getStringAttribute ("points"), ";", ""))
            {
                const auto v = juce::StringArray::fromTokens (morceau, " ", "");
                if (v.size() >= 4)
                    etat.courbe.ajouter (v[0].getFloatValue(), v[1].getFloatValue(), v[2].getFloatValue(),
                                         static_cast<courbes::Segment> (juce::jlimit (0, 2, v[3].getIntValue())));
            }
            etat.courbe.trier();
            if (etat.courbe.taille() < 2)
                return;
            etat.famille = juce::jlimit (0, courbes::nombreFamilles - 1, e->getIntAttribute ("famille", moi->famille));
            etat.membre = -1;
            etat.modifiee = true;
            moi->appliquer (etat, true);
        }
    });
}

//== Evolution ===================================================================
bool PluginEditor::evoCommune() const
{
    return processor.valeur (onglet, "lie") > 0.5f;
}

void PluginEditor::appliquerStyle (int i)
{
    const auto& s = courbes::styleEvolution (i);
    const bool c = evoCommune();
    processor.setEvo (onglet, c, evo::garder, s.garder);
    processor.setEvo (onglet, c, evo::revenir, s.revenir);
    processor.setEvo (onglet, c, evo::varier, s.varier);
    processor.setEvo (onglet, c, evo::changer, s.changer);
    processor.setEvo (onglet, c, evo::intensite, s.intensite);
    majEvolution (true);
}

void PluginEditor::reglerFamilles (std::function<float (int)> valeurDe)
{
    const bool c = evoCommune();
    std::array<float, courbes::nombreFamilles> v {};
    for (int f = 0; f < courbes::nombreFamilles; ++f)
        v[static_cast<size_t> (f)] = valeurDe (f);
    for (int f = 0; f < courbes::nombreFamilles; ++f)
        processor.setEvo (onglet, c, evo::poids0 + f, v[static_cast<size_t> (f)]);
    majEvolution (true);
}

void PluginEditor::majEvolution (bool forcer)
{
    const bool c = evoCommune();
    const bool allumee = processor.valeur (onglet, "evolution") > 0.5f;
    titreReglages.setText (c ? T ("Réglages communs (tous les onglets liés)") : T ("Réglages de cet onglet seulement"), juce::dontSendNotification);
    coherence.slider.setEnabled (c);
    nouvelleSuite.setButtonText (T ("Suite ") + juce::String (processor.getGraine() % 10000u));
    suitePrecedente.setEnabled (! suitesPrecedentes.empty());

    // Valeurs des sliders (sauf celui qu'on tient), et vraies chances en %.
    const juce::ScopedValueSetter<bool> svs (majEnCours, true);
    float total = 0.0f;
    for (int i = 0; i < 4; ++i)
        total += processor.getEvo (onglet, c, i);
    for (int i = 0; i < 5; ++i)
    {
        auto& l = issues[static_cast<size_t> (i)];
        const float v = processor.getEvo (onglet, c, i);
        if (forcer || ! l.slider.isMouseButtonDown())
            l.slider.setValue (v, juce::dontSendNotification);
        const float affiche = i == evo::intensite ? v : (total > 0.0f ? 100.0f * v / total : 0.0f);
        l.pourcent.setText (juce::String (juce::roundToInt (affiche)) + " %", juce::dontSendNotification);
    }
    const bool parMesures = processor.apvts.getRawParameterValue ("evol_rythme")->load() > 0.5f;
    nomCycles.setText (parMesures ? T ("mesures") : T ("itérations"), juce::dontSendNotification);
    if (forcer || ! cycles.isMouseButtonDown())
        cycles.setValue (parMesures ? processor.apvts.getRawParameterValue ("evol_mesures")->load()
                                    : processor.getEvo (onglet, c, evo::cycles),
                         juce::dontSendNotification);

    const bool evoVisible = tiroirOuvert (Tiroir::evolution);
    mesuresEvo.setVisible (parMesures && evoVisible);
    cycles.setVisible (! parMesures && evoVisible);
    nomCycles.setVisible (! parMesures && evoVisible);

    // Familles : en multi-solo, seules les familles en solo comptent, a parts egales.
    int solos = 0;
    for (int f = 0; f < courbes::nombreFamilles; ++f)
        solos += processor.getSolo (onglet, c, f) ? 1 : 0;
    float totalFamilles = 0.0f;
    for (int f = 0; f < courbes::nombreFamilles; ++f)
        totalFamilles += processor.getEvo (onglet, c, evo::poids0 + f);
    for (int f = 0; f < courbes::nombreFamilles; ++f)
    {
        auto& l = poids[static_cast<size_t> (f)];
        const float v = processor.getEvo (onglet, c, evo::poids0 + f);
        const bool solo = processor.getSolo (onglet, c, f);
        if (forcer || ! l.slider.isMouseButtonDown())
            l.slider.setValue (v, juce::dontSendNotification);
        l.slider.setEnabled (solos == 0);
        l.seule.setToggleState (solo, juce::dontSendNotification);
        const float part = solos > 0 ? (solo ? 100.0f / static_cast<float> (solos) : 0.0f)
                                     : (totalFamilles > 0.0f ? 100.0f * v / totalFamilles : 0.0f);
        l.pourcent.setText (juce::String (juce::roundToInt (part)) + " %", juce::dontSendNotification);
    }
    aucunSolo.setEnabled (solos > 0);
    for (auto& b : groupeTout)
        b.setEnabled (solos == 0);
    for (auto& b : groupeRien)
        b.setEnabled (solos == 0);

    for (auto* comp : std::initializer_list<juce::Component*> { &vueProchaine, &nouvelleSuite, &suitePrecedente, &nomSuite })
        comp->setAlpha (allumee ? 1.0f : 0.4f);
    const auto sd = processor.getSeed (onglet);
    vueJouee.setCourbe (&sd.courbe, palette::onglet (onglet), T ("Seed : ") + T (courbes::nomFamille (sd.famille)));
}

//== Minuteur ====================================================================
void PluginEditor::timerCallback()
{
    {
        // 0.11 : voyant Boson. Cosmogony la, et ce que Biocycles en fait.
        const bool la = processor.cosmogonyPresent.load();
        const int se = processor.suitEnergie.load();
        const bool orb = processor.orbiterLie.load();
        voyantBoson.setRelie (la || orb, orb ? T ("les courbes suivent l'Orbiter de la piste (énergie, grille, drops)")
                                       : se == 0 ? T ("Biocycles ne suit pas son énergie (carte Sortie)")
                                       : se == 1 ? T ("les courbes suivent l'énergie générale")
                                                 : T ("les courbes suivent l'énergie du bus ") + juce::String (se - 1));
        const auto texteOrb = orb ? T ("Orbiter lié") : T ("Suivre Orbiter");
        if (suitOrbiterB.getButtonText() != texteOrb)
            suitOrbiterB.setButtonText (texteOrb);
    }
    // v0.5 : courbes ouvertes, chaine de plugins, Map, grand visuel.
    if (processor.getNbCourbes() != nbCourbesConnu)
    {
        nbCourbesConnu = processor.getNbCourbes();
        if (onglet >= nbCourbesConnu)
            lierOnglet (nbCourbesConnu - 1);
        resized();
        repaint();
    }
    if (processor.hote.versionChaine.load() != versionChaineConnue)
        majChaine();
    const int touche = processor.hote.compteurTouche.load();
    if (touche != compteurToucheConnu)
    {
        compteurToucheConnu = touche;
        if (processor.modeMap.load())
        {
            const int e = processor.hote.toucheEmplacement.load(), q = processor.hote.toucheParametre.load();
            const int t = processor.mapper (e, q);
            if (t >= 0)
            {
                lierOnglet (t); // 0.9.2 : la carte Sortie CC ne s'ouvre plus toute seule (demande Zomban)
                message (T ("Map : ") + processor.nomPilote (t) + T (" → courbe ") + juce::String (t + 1));
            }
            else
                message (T ("Map : les 8 courbes pilotent déjà un réglage. Ferme une courbe ou retire sa cible."));
        }
    }
    generations.lire();
    {
        // v1.0 : Map clignote tant qu'il attend un reglage.
        const bool attend = processor.modeMap.load();
        const bool allume = ! attend || std::fmod (juce::Time::getMillisecondCounterHiRes(), 900.0) < 520.0;
        boutonMap.setAlpha (allume ? 1.0f : 0.45f);
    }
    suivreTuto();
    {
        // 0.14.5 : un temps d'animation qui reste petit (une heure, puis il recommence), quel que soit l'age du PC
        const double temps = std::fmod (juce::Time::getMillisecondCounterHiRes() * 0.001, 3600.0);
        emblemeEco.type = juce::roundToInt (processor.apvts.getRawParameterValue ("eco_type")->load());
        emblemeCycle.valeur = processor.apvts.getRawParameterValue ("eco_cycle")->load();
        emblemeVie.valeur = processor.apvts.getRawParameterValue ("eco_vie")->load() * 0.01f;
        emblemeDensite.valeur = processor.apvts.getRawParameterValue ("eco_densite")->load() * 0.01f;
        for (auto* e : { &emblemeEco, &emblemeCycle, &emblemeVie, &emblemeDensite })
        {
            e->temps = temps;
            e->repaint();
        }
        enteteBas.temps = temps;
        enteteBas.repaint();
    }
    majPilotables();
    majTous();
    majParties(); // partie en cours (automation comprise), parties pleines, nom de l'ensemble
    {
        VueCourbe::Sortie so;
        so.decalage = processor.valeur (onglet, "phase") * 0.01f;
        so.potard = processor.valeur (onglet, "potard") * 0.01f;
        so.moins = processor.valeur (onglet, "moins") * 0.01f;
        so.plus = processor.valeur (onglet, "plus") * 0.01f;
        so.amount = processor.valeur (onglet, "amount") * 0.01f;
        so.tilt = processor.valeur (onglet, "tilt") * 0.01f;
        const double cycleMs = processor.cycleNoires (onglet, processor.noiresParMesure.load()) * 60000.0 / juce::jmax (10.0, processor.tempoAffiche.load());
        so.lissage = cycleMs > 0.0 ? static_cast<float> (processor.valeur (onglet, "lissage") / cycleMs) : 0.0f;
        vue.setSortie (so);
    }
    boutonAnnuler.setEnabled (processor.peutAnnuler());
    boutonRetablir.setEnabled (processor.peutRetablir());
    if (processor.getNbEpingles (onglet) != nbEpinglesConnu)
        majEpingles();
    if (texteMessage.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > finMessage && ! processor.modeMap.load())
    {
        texteMessage.clear();
        repaintLogique (zonePied);
    }

    // Courbe changee ailleurs (projet recharge, preset du DAW) : on la reprend.
    if (processor.getVersionCourbe (onglet) != versionConnue && ! vue.enTrainDeModifier())
        reprendreCourbe();

    // Ce que joue l'evolution.
    const bool allumee = processor.valeur (onglet, "evolution") > 0.5f;
    const auto couleur = palette::onglet (onglet);
    if (processor.getVersionLecture (onglet) != versionLectureConnue)
    {
        versionLectureConnue = processor.getVersionLecture (onglet);
        PluginProcessor::Lecture l;
        processor.getLecture (onglet, l);
        derniereLecture = l;
        for (int i = 0; i < PluginProcessor::Lecture::tailleHistorique; ++i)
            historiqueVues[static_cast<size_t> (i)].setCourbe (i < l.nbHistorique ? &l.historique[static_cast<size_t> (i)] : nullptr,
                                                               i == 0 ? couleur : couleur.withAlpha (0.6f), {});
        // L'evolution a change la courbe : elle remplace la courbe affichee (et devient celle qu'on modifie).
        // Seulement si l'audio a deja pris nos dernieres modifications, et pas pendant qu'on modifie.
        if (allumee && ! vue.enTrainDeModifier() && l.versionCourbe >= processor.getVersionCourbe (onglet))
        {
            const auto& affichee = vue.getCourbe (onglet);
            bool pareille = affichee.taille() == l.jouee.taille();
            for (int i = 0; pareille && i < affichee.taille(); ++i)
                pareille = std::abs (affichee.point (i).x - l.jouee.point (i).x) < 1.0e-6f && std::abs (affichee.point (i).y - l.jouee.point (i).y) < 1.0e-6f
                           && std::abs (affichee.point (i).tension - l.jouee.point (i).tension) < 1.0e-6f;
            if (! pareille)
            {
                vue.setCourbe (onglet, l.jouee);
                famille = l.familleJouee;
                reglage = l.reglageJouee;
                membre = -1;
                modifiee = false;
                familles.setSelectedId (famille + 1, juce::dontSendNotification);
                afficherReglages();
                majTitreMembre();
                nomMembre.setText (T ("Variante de l'évolution"), juce::dontSendNotification);
            }
        }
        if (allumee && l.prochaineValide)
            vueProchaine.setCourbe (&l.prochaine, couleur.withAlpha (0.8f),
                                    T ("Prochaine : ") + T (courbes::nomFamille (l.familleProchaine))
                                        + (l.cyclesAvant > 1 ? T (" (dans ") + juce::String (l.cyclesAvant) + T (" cycles)") : juce::String()));
        else
            vueProchaine.setCourbe (nullptr, couleur, T ("Prochaine"));
    }
    vue.setJouee (nullptr);
    majEvolution (false);

    // Autres courbes affichees (multicourbe) : elles suivent aussi leur evolution.
    for (int t = 0; t < nombreOnglets; ++t)
    {
        if (t == onglet || ! multi || ! processor.visible[static_cast<size_t> (t)].load() || ! evolutionAllumee (t) || vue.enTrainDeModifier())
            continue;
        PluginProcessor::Lecture l;
        processor.getLecture (t, l);
        const auto& affichee = vue.getCourbe (t);
        bool pareille = affichee.taille() == l.jouee.taille();
        for (int i = 0; pareille && i < affichee.taille(); ++i)
            pareille = std::abs (affichee.point (i).x - l.jouee.point (i).x) < 1.0e-6f && std::abs (affichee.point (i).y - l.jouee.point (i).y) < 1.0e-6f;
        if (! pareille && l.versionCourbe >= processor.getVersionCourbe (t))
            vue.setCourbe (t, l.jouee);
    }
    relancer.setEnabled (courbes::groupeFamille (famille) >= 2);

    if ((processor.valeur (onglet, "ternaire") > 0.5f) != ternaireConnu)
        majLongueurs();
    else
        majGrille();

    for (int t = 0; t < nombreOnglets; ++t)
    {
        const int dernier = processor.ccAffiche[static_cast<size_t> (t)].load();
        onglets[t]->setInfos (processor.envoie (t), juce::roundToInt (processor.valeur (t, "cc")),
                              processor.valeur (t, "evolution") > 0.5f, processor.visible[static_cast<size_t> (t)].load(),
                              processor.ccAffiche[static_cast<size_t> (t)].load() < 0 && ! processor.getCible (t).valide()
                                  ? -1.0f
                                  : processor.valeurAffichee[static_cast<size_t> (t)].load(),
                              processor.nomPilote (t), processor.valeur (t, "sortie_cc") > 0.5f,
                              T (courbes::infoFamille (processor.getFamille (t)).nom), processor.valeurPotard (t), processor.plageAbsolue (t));
        juce::ignoreUnused (dernier);
        auto& k = potards[static_cast<size_t> (t)];
        // 0.19 : le potard reste ou on le met ; la courbe bouge autour (petite barre de la carte).
        if (! k.isMouseButtonDown())
            k.setValue (juce::jlimit (0.0f, 1.0f, processor.valeurPotard (t)), juce::dontSendNotification);
        // Estompe quand il ne regle rien : la courbe ne fait que piloter une autre courbe, ou une prise la remplace.
        const bool inutile = processor.getLiaison (t).valide() && processor.valeur (t, "sortie_cc") < 0.5f;
        k.setAlpha (inutile ? 0.35f : processor.relaisActif (t) ? 0.75f : 1.0f);
    }

    majCalques();
    for (int t = 0; t < nombreOnglets; ++t)
        vue.setLecture (t, processor.phaseAffichee[static_cast<size_t> (t)].load());
    const int v = processor.ccAffiche[static_cast<size_t> (onglet)].load();
    lectureCc.setText ("CC " + juce::String (juce::roundToInt (processor.valeur (onglet, "cc"))) + T ("  →  ")
                           + (v < 0 ? juce::String ("-") : juce::String (v)),
                       juce::dontSendNotification);
}

//== Dessin et placement =========================================================
void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (palette::fond);
    g.addTransform (juce::AffineTransform::scale (zoom));
    const juce::Rectangle<int> logique (0, 0, juce::roundToInt (static_cast<float> (getWidth()) / zoom), juce::roundToInt (static_cast<float> (getHeight()) / zoom));
    droz::ui::drawHeader (g, logique, variante::titre, JucePlugin_VersionString);
    juce::String pied = texteMessage;
    if (pied.isEmpty())
        pied = T ("Glisser un point : déplacer  ·  Sur la ligne : courber  ·  Dans le vide : sélectionner  ·  Double-clic : ajouter / supprimer  ·  "
                  "Clic droit : forme  ·  Maj : sans aimant");
    droz::ui::drawFooter (g, logique, pied);
    if (! zoneChaine.isEmpty())
    {
        g.setColour (palette::texteDoux);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (T ("CHAÎNE"), zoneChaine.withWidth (64), juce::Justification::centredLeft);
    }
    if (! zoneEco.isEmpty())
        droz::ui::drawPanel (g, zoneEco);
    if (! zoneEvolution.isEmpty())
        droz::ui::drawPanel (g, zoneEvolution);
    if (! zoneMacros.isEmpty())
    {
        // Les 4 macros appartiennent a la famille : cadre a la couleur de la courbe, nom de la famille en titre.
        const auto couleur = palette::onglet (onglet);
        g.setColour (palette::panneau);
        g.fillRoundedRectangle (zoneMacros.toFloat(), droz::ui::metrics::corner);
        g.setColour (couleur);
        g.drawRoundedRectangle (zoneMacros.toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.2f);
        auto titre = zoneMacros.reduced (12, 4).removeFromLeft (92);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (T ("MACROS"), titre.removeFromTop (titre.getHeight() / 2), juce::Justification::bottomLeft);
        g.setColour (palette::texte);
        g.setFont (droz::ui::caps (9.0f));
        g.drawFittedText (T (courbes::nomFamille (famille)).toUpperCase(), titre, juce::Justification::topLeft, 1, 0.7f);
    }
    if (! zoneGeneral.isEmpty())
    {
        g.setColour (palette::texteDoux);
        g.setFont (droz::ui::caps (10.0f));
        g.drawText (T ("GÉNÉRAL · TOUTES LES FAMILLES"), zoneGeneral.reduced (12, 8).removeFromTop (16), juce::Justification::centredLeft);
    }
}

void PluginEditor::message (const juce::String& texte)
{
    texteMessage = texte;
    finMessage = juce::Time::getMillisecondCounterHiRes() + 5000.0;
    repaintLogique (zonePied);
}

void PluginEditor::majChaine()
{
    versionChaineConnue = processor.hote.versionChaine.load();
    for (int e = 0; e < Hote::maxPlugins; ++e)
    {
        auto& b = emplacements[static_cast<size_t> (e)];
        if (processor.hote.occupe (e))
            b.setButtonText (juce::String (e + 1) + "  " + processor.hote.nom (e));
        else if (processor.hote.manquant (e))
            b.setButtonText (juce::String (e + 1) + T ("  introuvable : ") + processor.hote.nom (e));
        else
            b.setButtonText (juce::String (e + 1) + (e == 0 && ! variante::fx ? T ("  + Instrument") : T ("  + Effet")));
        b.setAlpha (processor.hote.manquant (e) ? 0.5f : 1.0f);
    }
}

void PluginEditor::majEpingles()
{
    nbEpinglesConnu = processor.getNbEpingles (onglet);
    epingler.setButtonText (nbEpinglesConnu > 0 ? T ("Épingler") + " (" + juce::String (nbEpinglesConnu) + ")" : T ("Épingler"));
}

bool PluginEditor::isInterestedInFileDrag (const juce::StringArray& fichiers)
{
    for (const auto& f : fichiers)
        if (f.endsWithIgnoreCase (".vst3") || f.endsWithIgnoreCase (".vstpreset"))
            return true;
    return false;
}

void PluginEditor::filesDropped (const juce::StringArray& fichiers, int, int)
{
    for (const auto& chemin : fichiers)
    {
        const juce::File f (chemin);
        if (f.hasFileExtension ("vstpreset"))
        {
            juce::String texte;
            const int e = processor.hote.chargerPreset (f, texte);
            if (e >= 0)
            {
                processor.hote.ouvrirFenetre (e);
                texte << T (" Allume Map et touche un de ses réglages pour en faire une courbe.");
            }
            message (texte);
            majChaine();
        }
        else if (f.hasFileExtension ("vst3"))
        {
            const int e = processor.hote.premierLibre();
            if (e < 0)
                message (T ("La chaîne est pleine : retire un plugin avant d'en glisser un autre."));
            else
                chargerDans (e, f);
        }
    }
}

void PluginEditor::chargerDans (int e, const juce::File& paquet)
{
    juce::String erreur;
    if (processor.hote.chargerFichier (e, paquet, erreur))
    {
        processor.oublierCibles (e);
        processor.hote.ouvrirFenetre (e);
        message (processor.hote.nom (e) + T (" chargé. Allume Map et touche un de ses réglages pour en faire une courbe."));
    }
    else
        message (erreur.isNotEmpty() ? erreur : T ("Impossible de charger ") + paquet.getFileName());
    majChaine();
}

void PluginEditor::menuEmplacement (int e)
{
    juce::PopupMenu menu, liste;
    const auto paquets = processor.hote.paquetsDisponibles();
    for (int i = 0; i < paquets.size(); ++i)
        liste.addItem (100 + i, paquets[i].getFileNameWithoutExtension());
    if (paquets.isEmpty())
        liste.addItem (-1, T ("Aucun plugin VST3 trouvé dans les dossiers habituels"), false);
    liste.addSeparator();
    liste.addItem (2, T ("Parcourir…"));
    // v0.7.1 : les dossiers ou Courbes cherche, et ceux qu'on ajoute (VST3 installes ailleurs).
    juce::PopupMenu dossiers;
    const auto cherches = Hote::dossiersRecherche();
    const auto ajoutes = Hote::dossiersAjoutes();
    for (const auto& d : cherches)
        dossiers.addItem (-1, d.getFullPathName(), false);
    dossiers.addSeparator();
    dossiers.addItem (4, T ("Ajouter un dossier VST3…"));
    if (! ajoutes.isEmpty())
    {
        juce::PopupMenu retirer;
        for (int i = 0; i < ajoutes.size(); ++i)
            retirer.addItem (1000 + i, ajoutes[i]);
        dossiers.addSubMenu (T ("Ne plus chercher dans"), retirer);
    }
    liste.addSubMenu (T ("Dossiers de recherche"), dossiers);
    liste.addItem (5, T ("Chercher à nouveau (plugin installé depuis)"));
    const bool occupe = processor.hote.occupe (e) || processor.hote.manquant (e);
    if (processor.hote.occupe (e))
        menu.addItem (1, T ("Ouvrir la fenêtre"));
    if (occupe)
    {
        menu.addSubMenu (T ("Remplacer par"), liste);
        menu.addItem (3, T ("Retirer"));
    }
    else
        menu = liste;
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (emplacements[static_cast<size_t> (e)]), [this, e, paquets, ajoutes] (int choix)
                        {
                            if (choix == 5)
                            {
                                processor.hote.relireDossiers();
                                message (juce::String (processor.hote.paquetsDisponibles().size()) + T (" plugins VST3 trouvés."));
                                menuEmplacement (e);
                            }
                            else if (choix >= 1000 && choix - 1000 < ajoutes.size())
                            {
                                Hote::retirerDossier (ajoutes[choix - 1000]);
                                processor.hote.relireDossiers();
                            }
                            else if (choix == 4)
                            {
                                choixFichier = std::make_unique<juce::FileChooser> (T ("Dossier où sont tes VST3"), juce::File());
                                choixFichier->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                                           [this, e] (const juce::FileChooser& fc)
                                                           {
                                                               const auto d = fc.getResult();
                                                               if (! d.isDirectory())
                                                                   return;
                                                               Hote::ajouterDossier (d);
                                                               processor.hote.relireDossiers();
                                                               message (juce::String (processor.hote.paquetsDisponibles().size())
                                                                        + T (" plugins VST3 trouvés. Ce dossier est retenu pour la suite."));
                                                               menuEmplacement (e);
                                                           });
                            }
                            else if (choix == 1)
                                processor.hote.ouvrirFenetre (e);
                            else if (choix == 3)
                            {
                                processor.hote.retirer (e);
                                processor.oublierCibles (e);
                                majChaine();
                            }
                            else if (choix == 2)
                            {
                                choixFichier = std::make_unique<juce::FileChooser> (T ("Choisir un plugin VST3"), juce::File(), "*.vst3");
                                choixFichier->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                                               | juce::FileBrowserComponent::canSelectDirectories,
                                                           [this, e] (const juce::FileChooser& fc)
                                                           {
                                                               const auto f = fc.getResult();
                                                               if (f.exists())
                                                                   chargerDans (e, f);
                                                           });
                            }
                            else if (choix >= 100 && choix - 100 < paquets.size())
                                chargerDans (e, paquets[choix - 100]);
                        });
}

//== Grand visuel ================================================================
namespace
{
// 0.14.3 : plantage chez Zomban (Bitwig, Windows : acces interdit dans juce::Path::lineTo, memoire epuisee). Un trace
// en pointilles sur un chemin aux coordonnees non finies ou immenses fabrique des tirets sans fin. On ne dessine
// en pointilles qu'un chemin sain : fini et pas plus de quelques ecrans de long.
bool cheminSain (const juce::Path& p, juce::Rectangle<float> zone)
{
    const auto b = p.getBounds();
    const auto fini = [] (float v) { return std::isfinite (v); };
    if (! fini (b.getX()) || ! fini (b.getY()) || ! fini (b.getWidth()) || ! fini (b.getHeight()))
        return false;
    const float marge = 4.0f * juce::jmax (100.0f, zone.getWidth() + zone.getHeight());
    return zone.expanded (marge).contains (b);
}

bool pointSain (juce::Point<float> e) { return std::isfinite (e.x) && std::isfinite (e.y) && std::abs (e.x) < 1.0e6f && std::abs (e.y) < 1.0e6f; }
} // namespace

VueGenerations::VueGenerations (PluginProcessor& p) : processor (p) {}

void VueGenerations::lire()
{
    const double maintenant = processor.tempsAffiche.load();
    if (! std::isfinite (maintenant))
        return;
    if (maintenant + 1.0e-6 < dernierTemps)
        for (auto& v : points)
            v.clear(); // la lecture est repartie de zero (seed a chaque lecture) : on repart d'une page blanche
    dernierTemps = maintenant;
    const int k = juce::jlimit (1, 8, processor.iterationsVisibles.load());
    for (int t = 0; t < nombreOnglets; ++t)
    {
        auto& v = points[static_cast<size_t> (t)];
        const double fenetre = processor.dureeGeneration (t) * static_cast<double> (k + 1);
        const double pas = fenetre / 3000.0; // ~3000 points sur la largeur : assez pour les gates, leger a dessiner
        const int n = processor.lireTrace (t, tampon.data(), static_cast<int> (tampon.size()));
        for (int i = 0; i < n; ++i)
            if (! std::isfinite (tampon[static_cast<size_t> (i)].temps) || ! std::isfinite (tampon[static_cast<size_t> (i)].valeur))
                continue;
            else if (v.empty() || tampon[static_cast<size_t> (i)].temps - v.back().temps >= pas || tampon[static_cast<size_t> (i)].temps < v.back().temps)
                v.push_back (tampon[static_cast<size_t> (i)]);
        // On oublie ce qui est sorti de la fenetre.
        const double limite = maintenant - fenetre;
        size_t premier = 0;
        while (premier < v.size() && v[premier].temps < limite)
            ++premier;
        if (v.size() > 12000) // 0.14.3 : jamais plus de quelques ecrans de points, meme si la fenetre ne glisse plus
            premier = juce::jmax (premier, v.size() - 6000);
        if (premier > 0)
            v.erase (v.begin(), v.begin() + static_cast<long> (premier));
    }
}

void VueGenerations::draw (juce::Graphics& g, juce::Rectangle<float> zone, double)
{
    const int nb = processor.getNbCourbes();
    const int k = juce::jlimit (1, 8, processor.iterationsVisibles.load());
    const int t0 = juce::jlimit (0, nombreOnglets - 1, actif);
    const double gen = juce::jmax (1.0e-3, processor.dureeGeneration (t0));
    const double maintenant = processor.tempsAffiche.load();

    // Fenetre : k generations, la generation en cours a droite. Calee sur le dernier vrai changement s'il y en a eu.
    double debutEnCours = std::floor (maintenant / gen) * gen;
    if (processor.compteGenerations[static_cast<size_t> (t0)].load() > 0)
    {
        const double d = processor.debutGeneration[static_cast<size_t> (t0)].load();
        if (d <= maintenant + 1.0e-6)
            debutEnCours = d + std::floor ((maintenant - d) / gen + 1.0e-9) * gen;
    }
    const double debut = debutEnCours - static_cast<double> (k - 1) * gen;
    const double fin = debutEnCours + gen;
    if (! std::isfinite (debut) || ! std::isfinite (fin) || ! (fin > debut))
        return; // 0.14.3 : temps illisible (hote sans position fiable) : rien plutot qu'un dessin sans fin
    auto z = zone.reduced (8.0f, 18.0f).withTrimmedBottom (-10.0f);
    const auto xDe = [&] (double temps) { return z.getX() + static_cast<float> ((temps - debut) / (fin - debut)) * z.getWidth(); };
    const auto yDe = [&] (float v) { return z.getBottom() - juce::jlimit (0.0f, 1.0f, v) * z.getHeight(); };

    // Mesures (fines) et generations (marquees, numerotees).
    const double npm = juce::jmax (1.0, processor.noiresParMesure.load());
    if ((fin - debut) / npm < 160.0)
        for (double m = std::ceil (debut / npm) * npm; m < fin; m += npm)
        {
            g.setColour (palette::grille);
            g.drawVerticalLine (juce::roundToInt (xDe (m)), z.getY(), z.getBottom());
        }
    const int numeroEnCours = processor.compteGenerations[static_cast<size_t> (t0)].load();
    for (int i = 0; i < k; ++i)
    {
        const double d = debut + static_cast<double> (i) * gen;
        const float x = xDe (d);
        g.setColour (palette::grilleForte);
        g.fillRect (x, zone.getY() + 4.0f, 1.0f, zone.getHeight() - 8.0f);
        g.setColour (i == k - 1 ? palette::texte : palette::texteDoux);
        g.setFont (droz::ui::caps (9.0f));
        const int numero = numeroEnCours - (k - 1 - i) + 1;
        g.drawText (numero > 0 ? juce::String::fromUTF8 ("GÉNÉRATION ") + juce::String (numero) : juce::String(),
                    juce::Rectangle<float> (x + 6.0f, zone.getY() + 3.0f, 140.0f, 12.0f), juce::Justification::centredLeft);
    }

    // Courbes jouees : la courbe affichee par-dessus, les autres plus fines. v1.0 : l'epaisseur suit l'energie
    // de l'ecosysteme (une courbe qui domine s'epaissit, une courbe qui se retire devient un fil).
    std::array<juce::Point<float>, nombreOnglets> tetes {};
    std::array<float, nombreOnglets> angles {}, energies {};
    std::array<bool, nombreOnglets> aTete {};
    for (int pass = 0; pass < 2; ++pass)
        for (int t = 0; t < nb; ++t)
        {
            if ((pass == 0) == (t == t0) || ! processor.visible[static_cast<size_t> (t)].load())
                continue;
            const auto& v = points[static_cast<size_t> (t)];
            const bool ecoutee = t == processor.referenceAffichee (t0);
            const float base = t == t0 ? droz::ui::metrics::stroke : (ecoutee ? 1.8f : 1.2f);
            const auto couleur = palette::onglet (t).withAlpha (t == t0 ? 1.0f : (ecoutee ? 0.85f : 0.55f));
            juce::Path p;
            float energieTroncon = -1.0f;
            juce::Point<float> precedent, avant;
            bool commence = false;
            const auto tracer = [&]
            {
                if (p.isEmpty())
                    return;
                const float e = juce::jlimit (0.0f, 1.0f, energieTroncon);
                g.setColour (couleur.withMultipliedAlpha (0.45f + 0.55f * e));
                g.strokePath (p, juce::PathStrokeType (base * (0.45f + 1.35f * e), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                p.clear();
            };
            for (const auto& q : v)
            {
                if (q.temps < debut)
                    continue;
                const juce::Point<float> e { xDe (q.temps), yDe (q.valeur) };
                if (! pointSain (e))
                    continue;
                if (! commence || std::abs (q.energie - energieTroncon) > 0.06f)
                {
                    tracer();
                    energieTroncon = q.energie;
                    p.startNewSubPath (commence ? precedent : e);
                    if (commence)
                        p.lineTo (e);
                }
                else
                    p.lineTo (e);
                if (commence && e.getDistanceFrom (precedent) > 0.5f)
                    avant = precedent;
                precedent = e;
                commence = true;
            }
            tracer();
            if (commence)
            {
                tetes[static_cast<size_t> (t)] = precedent;
                angles[static_cast<size_t> (t)] = avant == juce::Point<float>() ? 0.0f : std::atan2 (precedent.y - avant.y, precedent.x - avant.x);
                energies[static_cast<size_t> (t)] = juce::jlimit (0.0f, 1.0f, v.back().energie);
                aTete[static_cast<size_t> (t)] = v.back().temps >= maintenant - gen * 0.05;
            }
        }

    // v1.0 : les specimens marchent sur la tete de lecture de leur courbe, et se comportent comme l'ecosysteme.
    if (specimensVisibles)
    {
        const int typeEco = juce::roundToInt (processor.apvts.getRawParameterValue ("eco_type")->load());
        const auto horloge = static_cast<float> (std::fmod (juce::Time::getMillisecondCounterHiRes() * 0.001, 3600.0)); // 0.14.5
        // Liens : ressort (fil elastique entre voisines), proie-predateur (la predatrice vise sa proie).
        for (int t = 1; t < nb; ++t)
        {
            const auto a = static_cast<size_t> (t - 1), b = static_cast<size_t> (t);
            if (! aTete[a] || ! aTete[b])
                continue;
            if (typeEco == courbes::ecosysteme::ressort)
            {
                juce::Path fil;
                fil.startNewSubPath (tetes[a]);
                const auto milieu = (tetes[a] + tetes[b]) * 0.5f + juce::Point<float> (0.0f, 6.0f * std::sin (horloge * 7.0f + static_cast<float> (t)));
                fil.quadraticTo (milieu, tetes[b]);
                g.setColour (palette::texteDoux.withAlpha (0.5f));
                g.strokePath (fil, juce::PathStrokeType (1.0f));
            }
            else if (typeEco == courbes::ecosysteme::proiePredateur && t % 2 == 1)
            {
                juce::Path chasse, tirets;
                chasse.startNewSubPath (tetes[b]);
                chasse.lineTo (tetes[a]);
                const float motif[] = { 2.0f, 4.0f };
                if (! cheminSain (chasse, zone))
                    continue;
                juce::PathStrokeType (1.0f).createDashedStroke (tirets, chasse, motif, 2);
                g.setColour (palette::onglet (t).withAlpha (0.6f));
                g.fillPath (tirets);
            }
        }
        for (int t = 0; t < nb; ++t)
        {
            if (! aTete[static_cast<size_t> (t)])
                continue;
            float alpha = 0.35f + 0.65f * energies[static_cast<size_t> (t)];
            if (typeEco == courbes::ecosysteme::synchronisation || typeEco == courbes::ecosysteme::contagion)
                alpha *= 0.55f + 0.45f * std::sin (horloge * 6.0f + (typeEco == courbes::ecosysteme::synchronisation ? 0.0f : static_cast<float> (t) * 0.9f));
            float angle = angles[static_cast<size_t> (t)];
            if (typeEco == courbes::ecosysteme::tension)
                angle += 0.35f * energies[static_cast<size_t> (t)] * std::sin (horloge * 30.0f + static_cast<float> (t)); // il s'agite
            const float taille = (t == t0 ? 26.0f : 20.0f) * (0.75f + 0.35f * energies[static_cast<size_t> (t)]);
            specimens::dessiner (g, t, tetes[static_cast<size_t> (t)], taille, angle, palette::onglet (t).withAlpha (alpha), t == t0 ? 1.8f : 1.4f);
        }
    }

    // v0.6 : la courbe ecoutee (role) est plus marquee, et nommee dans sa couleur.
    if (const int ref = processor.referenceAffichee (t0); ref >= 0)
    {
        const int r = juce::roundToInt (processor.valeur (t0, "role"));
        g.setFont (droz::ui::caps (9.0f));
        g.setColour (palette::onglet (ref));
        g.drawText (juce::String::fromUTF8 (courbes::nomRoleCapitales (r)) + juce::String::fromUTF8 (" DE LA COURBE ") + juce::String (ref + 1),
                    juce::Rectangle<float> (zone.getX() + 14.0f, zone.getBottom() - 16.0f, 260.0f, 12.0f), juce::Justification::centredLeft);
    }

    // Devant la tete de lecture : la suite prevue de la courbe, en pointilles.
    // 0.12.1 : calculee comme l'audio la jouera (position du DAW, swing, tilt, densite et energie de l'ecosysteme,
    // energie Cosmogony, courbe suivante au prochain changement, fondu), et plus a partir de l'horloge interne :
    // avant, l'apercu se decalait des qu'on lancait la lecture ailleurs qu'au debut du morceau.
    // 0.19 : chaque courbe bouge autour de son potard, et celles qui en pilotent une autre sont prevues aussi.
    struct Prevue
    {
        PluginProcessor::Lecture l;
        PluginProcessor::Liaison vers;
        double cycle = 1.0, cases = 1.0, decalageEco = 0.0, tenue = 0.0, pos = 0.0, cycleChange = 0.0, derive = 0.0;
        float potard = 0.5f, moins = 0.0f, plus = 1.0f, amount = 1.0f, swing = 0.0f, tilt = 0.0f, fondu = 0.0f, decalage = 0.0f, energie = 1.0f;
        bool change = false, utile = false, muette = false;
    };
    const float cosmo = processor.facteurCosmoAffiche.load();
    std::vector<Prevue> prevues (static_cast<size_t> (processor.getNbCourbes()));
    if (static_cast<size_t> (t0) >= prevues.size())
        return;
    for (size_t t = 0; t < prevues.size(); ++t)
        prevues[t].vers = processor.getLiaison (static_cast<int> (t));
    prevues[static_cast<size_t> (t0)].utile = true;
    for (size_t tour = 0; tour < prevues.size(); ++tour)
        for (auto& v : prevues)
            v.utile = v.utile || (v.vers.valide() && prevues[static_cast<size_t> (v.vers.courbe)].utile);
    for (size_t i = 0; i < prevues.size(); ++i)
    {
        auto& v = prevues[i];
        if (! v.utile)
            continue;
        const int t = static_cast<int> (i);
        const auto lu = [this, t] (const char* base) { return processor.valeur (t, base) * 0.01f; };
        processor.getLecture (t, v.l);
        v.cycle = juce::jmax (1.0e-3, processor.cycleNoires (t, npm));
        v.cases = v.cycle / juce::jmax (1.0e-3, processor.caseNoires (t));
        v.potard = lu ("potard"); v.moins = lu ("moins"); v.plus = lu ("plus"); v.amount = lu ("amount");
        v.swing = lu ("swing"); v.tilt = lu ("tilt"); v.fondu = lu ("fondu"); v.decalage = lu ("phase");
        v.energie = juce::jlimit (0.0f, 1.0f, processor.energieAffichee[i].load());
        v.decalageEco = processor.decalageEcoAffiche[i].load();
        v.tenue = processor.densiteAffichee.load() * (1.0f - v.energie) * 0.25;
        v.pos = processor.positionAffichee[i].load();
        v.derive = processor.deriveAffichee[i].load();
        v.muette = ! processor.envoie (t);
        // Changement prevu : au debut du cycle numero `cycleChange` (la courbe suivante est deja tiree).
        v.change = v.l.prochaineValide && processor.valeur (t, "depart") < 0.5f;
        v.cycleChange = std::floor (v.pos) + static_cast<double> (juce::jmax (1, v.l.cyclesAvant));
    }
    // Ecart de la courbe t a `temps` (noires). Une vitesse pilotee s'accumule d'un point a l'autre : les points vont dans l'ordre.
    double pasTemps = 0.0;
    const std::function<float (int, double, float&, int)> prevoir = [&] (int t, double temps, float& centre, int profondeur) -> float
    {
        auto& v = prevues[static_cast<size_t> (t)];
        const double p = v.pos + (temps - maintenant) / v.cycle;
        std::array<float, relatif::nombreReglages> ajout {};
        bool vitesse = false;
        for (size_t s = 0; s < prevues.size() && profondeur < nombreOnglets; ++s)
            if (prevues[s].vers.courbe == t)
            {
                float ignore = 0.0f;
                const auto r = static_cast<size_t> (prevues[s].vers.reglage);
                ajout[r] += prevues[s].muette ? 0.0f : prevoir (static_cast<int> (s), temps, ignore, profondeur + 1);
                if (r == relatif::rVitesse)
                {
                    vitesse = true;
                    const double ps = prevues[s].pos + (temps - maintenant) / prevues[s].cycle;
                    if (std::floor (ps) != std::floor (ps - pasTemps / prevues[s].cycle))
                        v.derive = 0.0;
                }
            }
        double pLue = p + v.decalageEco + (vitesse ? v.derive : 0.0) + static_cast<double> (relatif::borne (v.decalage + ajout[relatif::rDecalage], 0.0f, 1.0f) - v.decalage);
        if (vitesse)
            v.derive += pasTemps / v.cycle * (static_cast<double> (relatif::vitesse (ajout[relatif::rVitesse])) - 1.0);
        if (v.tenue > 0.004)
            pLue = std::floor (pLue / v.tenue) * v.tenue;
        const float phase = courbes::swinguer (static_cast<float> (pLue - std::floor (pLue)), v.cases, v.swing);
        float brut = v.l.jouee.valeur (phase);
        if (v.change && p >= v.cycleChange)
        {
            brut = v.l.prochaine.valeur (phase);
            const double w = v.fondu > 0.0f ? juce::jmin (1.0, (p - v.cycleChange) / static_cast<double> (v.fondu)) : 1.0;
            if (w < 1.0)
            {
                const auto ws = static_cast<float> (w * w * (3.0 - 2.0 * w));
                brut = v.l.jouee.valeur (phase) + (brut - v.l.jouee.valeur (phase)) * ws;
            }
        }
        brut = courbes::tilter (brut, relatif::borne (v.tilt + 2.0f * ajout[relatif::rTilt], -1.0f, 1.0f));
        centre = relatif::borne (v.potard + ajout[relatif::rPotard], 0.0f, 1.0f);
        return relatif::ecart (brut, relatif::borne (v.moins + 2.0f * ajout[relatif::rMinimum], -1.0f, 1.0f),
                               relatif::borne (v.plus + 2.0f * ajout[relatif::rMaximum], -1.0f, 1.0f),
                               relatif::borne (v.amount + ajout[relatif::rAmount], 0.0f, 1.0f), v.energie * cosmo);
    };
    const bool relais = processor.relaisActif (t0);
    float valeurMain = 0.0f;
    if (relais)
        if (auto* q = processor.apvts.getRawParameterValue ("sortie_" + juce::String (t0 + 1)))
            valeurMain = juce::jlimit (0.0f, 1.0f, q->load());
    const auto& pts = points[static_cast<size_t> (t0)];
    const double depart = pts.empty() ? maintenant : juce::jmax (maintenant, pts.back().temps);
    if (depart < fin)
    {
        juce::Path suite;
        const int n = juce::jlimit (2, 4000, juce::roundToInt (juce::jlimit (0.0f, 20000.0f, xDe (fin) - xDe (depart))) / 2); // 0.14.3 : borne
        bool commence = false;
        pasTemps = (fin - depart) / static_cast<double> (n);
        for (int i = 0; i <= n; ++i)
        {
            const double temps = depart + (fin - depart) * static_cast<double> (i) / static_cast<double> (n);
            float centre = 0.0f;
            const float e0 = prevoir (t0, temps, centre, 0);
            const float v = relais ? valeurMain : relatif::borne (centre + (prevues[static_cast<size_t> (t0)].muette ? 0.0f : e0), 0.0f, 1.0f);
            const juce::Point<float> e { xDe (temps), yDe (v) };
            if (! pointSain (e))
                continue;
            // juce::Path::isEmpty reste vrai tant qu'il n'y a qu'un depart : s'y fier redemarrait le trait a chaque point (rien de dessine).
            if (! std::exchange (commence, true))
                suite.startNewSubPath (e);
            else
                suite.lineTo (e);
        }
        juce::Path pointilles;
        const float tirets[] = { 3.0f, 4.0f };
        if (cheminSain (suite, zone))
            juce::PathStrokeType (1.2f).createDashedStroke (pointilles, suite, tirets, 2);
        g.setColour (palette::onglet (t0).withAlpha (0.45f));
        g.fillPath (pointilles);
    }

    // Tete de lecture.
    const float xt = xDe (depart);
    g.setColour (palette::accent);
    g.fillRect (xt, zone.getY() + 4.0f, 2.0f, zone.getHeight() - 8.0f);
}

void PluginEditor::placer (Reglette& r, juce::Rectangle<int> zone, bool nomAGauche, int largeurNom)
{
    if (nomAGauche)
        r.nom.setBounds (zone.removeFromLeft (largeurNom));
    else
        r.nom.setBounds (zone.removeFromTop (16));
    r.slider.setBounds (zone);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    namespace m = droz::ui::metrics;
    // Taille logique : au moins 1400 x 1000, le reste de la fenetre est une mise a l'echelle.
    zoom = juce::jlimit (0.6f, 2.0f, juce::jmin (static_cast<float> (getWidth()) / 1400.0f, static_cast<float> (getHeight()) / 1000.0f));
    const juce::Rectangle<int> logique (0, 0, juce::roundToInt (static_cast<float> (getWidth()) / zoom), juce::roundToInt (static_cast<float> (getHeight()) / zoom));
    zoneLogique = logique;
    auto area = logique;
    {
        auto entete = area.removeFromTop (m::header).reduced (m::margin, 0);
        entete.removeFromRight (74);
        voyantBoson.setBounds (entete.removeFromRight (48).withSizeKeepingCentre (48, 28));
    }
    zonePied = area.removeFromBottom (m::footer);
    area.reduce (m::margin, 10);

    // v1.0 (maquette "Interface V1") : une seule colonne. Chaine, onglets + parties, bandeau ecosysteme, grand visuel,
    // famille, outils, editeur, puis trois tiroirs en bas (Forme, Evolution, Memoire) et l'icone Sortie CC.
    boutonPanneau.setVisible (false);
    {
        zoneChaine = area.removeFromTop (36);
        auto ligne = zoneChaine;
        ligne.removeFromLeft (64);
        // A droite, dans l'ordre commun : annuler, retablir, aide, engrenage.
        for (auto* b : std::initializer_list<juce::Component*> { &boutonReglages, &boutonTuto, &boutonRetablir, &boutonAnnuler })
        {
            b->setBounds (ligne.removeFromRight (32).reduced (0, 4));
            ligne.removeFromRight (4);
        }
        ligne.removeFromRight (8);
        boutonEnsembles.setBounds (ligne.removeFromRight (150).reduced (0, 4));
        ligne.removeFromRight (12);
        boutonMap.setBounds (ligne.removeFromRight (110));
        ligne.removeFromRight (16);
        const int w = (ligne.getWidth() - 6 * (Hote::maxPlugins - 1)) / Hote::maxPlugins;
        for (auto& b : emplacements)
        {
            b.setBounds (ligne.removeFromLeft (w).reduced (0, 4));
            ligne.removeFromLeft (6);
        }
    }
    area.removeFromTop (8);

    // Courbes ouvertes, puis "+" ; a droite, toujours visibles : parties A a D et ALL MUTE / SOLO / EVOL.
    {
        auto barre = area.removeFromTop (52);
        auto droite = barre.removeFromRight (8 * 32 + 62 + 12 + 3 * 88);
        for (auto* b : { &toutEvol, &toutSolo, &toutMute })
        {
            b->setVisible (true);
            b->setBounds (droite.removeFromRight (84).reduced (0, 12));
            droite.removeFromRight (4);
        }
        droite.removeFromRight (8);
        // 0.11 : 16 memoires sur deux lignes de 8, et la Galaxie a gauche.
        {
            auto grille = droite.removeFromRight (8 * 32).reduced (0, 2);
            memoires.setBounds (grille);
            droite.removeFromRight (6);
            galaxieChoix.setBounds (droite.removeFromRight (56).withSizeKeepingCentre (56, 26));
        }
        barre.removeFromRight (12);
        const int nb = processor.getNbCourbes();
        const int w = juce::jmin (280, (barre.getWidth() - 52) / juce::jmax (3, nb) - 6);
        for (int t = 0; t < nombreOnglets; ++t)
        {
            const bool ouverte = t < nb;
            for (auto* c : std::initializer_list<juce::Component*> { onglets[t], &potards[static_cast<size_t> (t)], &boutonsVisible[static_cast<size_t> (t)], &boutonsSolo[static_cast<size_t> (t)],
                                                                     &boutonsMute[static_cast<size_t> (t)], &boutonsFermer[static_cast<size_t> (t)] })
                c->setVisible (ouverte);
            if (! ouverte)
                continue;
            auto carte = barre.removeFromLeft (w);
            barre.removeFromLeft (6);
            onglets[t]->setBounds (carte);
            auto colonnes = carte.removeFromRight (52).reduced (3, 3);
            potards[static_cast<size_t> (t)].setBounds (carte.removeFromRight (34).withSizeKeepingCentre (32, 32));
            potards[static_cast<size_t> (t)].toFront (false);
            auto haut = colonnes.removeFromTop (colonnes.getHeight() / 2);
            boutonsVisible[static_cast<size_t> (t)].setBounds (haut.removeFromLeft (haut.getWidth() / 2));
            boutonsSolo[static_cast<size_t> (t)].setBounds (haut);
            boutonsMute[static_cast<size_t> (t)].setBounds (colonnes.removeFromLeft (colonnes.getWidth() / 2));
            boutonsFermer[static_cast<size_t> (t)].setBounds (colonnes);
            boutonsFermer[static_cast<size_t> (t)].toFront (false);
        }
        boutonAjouter.setVisible (nb < nombreOnglets);
        boutonAjouter.setBounds (barre.removeFromLeft (44).reduced (0, 8));
    }
    area.removeFromTop (8);

    // Bandeau ecosysteme : schema anime, nom, puis Cycle / Vie / Densite chacun avec son petit schema.
    {
        zoneEco = area.removeFromTop (54);
        auto ligne = zoneEco.reduced (10, 6);
        emblemeEco.setBounds (ligne.removeFromLeft (76));
        ligne.removeFromLeft (8);
        auto bloc = ligne.removeFromLeft (170);
        nomEco.setBounds (bloc.removeFromTop (18));
        eco.setBounds (bloc.reduced (0, 1));
        ligne.removeFromLeft (16);
        const auto reglette = [&ligne] (panneaux::EmblemeEco& emb, Reglette& r, int largeur, int nom)
        {
            auto z = ligne.removeFromLeft (largeur);
            emb.setBounds (z.removeFromLeft (40).reduced (0, 6));
            z.removeFromLeft (6);
            placer (r, z.withSizeKeepingCentre (z.getWidth(), 24), true, nom);
            ligne.removeFromLeft (14);
        };
        reglette (emblemeCycle, ecoCycle, 220, 40);
        reglette (emblemeVie, ecoVie, 200, 30);
        reglette (emblemeDensite, ecoDensite, 230, 58);
        boutonEcoAide.setBounds (ligne.removeFromLeft (76).withSizeKeepingCentre (76, 26));
        ligne.removeFromLeft (12);
        auto fin = ligne.removeFromRight (200);
        iterations.setBounds (fin.removeFromRight (56).withSizeKeepingCentre (56, 26));
        nomIterations.setBounds (fin);
        nomIterations.setJustificationType (juce::Justification::centredRight);
        aideEco.setBounds (ligne);
    }
    area.removeFromTop (8);
    zoneVisuel = area.removeFromTop (juce::jlimit (130, 210, area.getHeight() * 22 / 100));
    generations.setBounds (zoneVisuel);
    area.removeFromTop (8);

    // Famille de la courbe affichee et ses 4 macros (toujours visibles, dans un cadre a la couleur de la courbe).
    {
        auto haut = area.removeFromTop (40);
        auto f = haut.withSizeKeepingCentre (haut.getWidth(), 32);
        familles.setBounds (f.removeFromLeft (180).reduced (0, 2));
        f.removeFromLeft (6);
        precedent.setBounds (f.removeFromLeft (30).reduced (0, 2));
        f.removeFromLeft (4);
        suivant.setBounds (f.removeFromLeft (30).reduced (0, 2));
        f.removeFromLeft (8);
        autreFamille.setBounds (f.removeFromLeft (140).reduced (0, 2));
        f.removeFromLeft (8);
        nomPas.setBounds (f.removeFromLeft (64));
        nomPas.setJustificationType (juce::Justification::centredLeft);
        haut.removeFromLeft (f.getX() - haut.getX());
        zoneMacros = haut;
        auto m = zoneMacros.reduced (8, 4);
        m.removeFromLeft (96); // "MACROS · famille", dessine dans paint()
        const int w = m.getWidth() / courbes::nombreReglages;
        for (auto& r : reglagesFamille)
            placer (r, m.removeFromLeft (w).withTrimmedRight (14).withSizeKeepingCentre (w - 14, 24), true, 84);
    }
    area.removeFromTop (6);
    // Outils d'edition, toujours visibles, a cote du crayon ; a droite : formes, generer, export.
    {
        auto ligne = area.removeFromTop (28);
        boutonCrayon.setBounds (ligne.removeFromLeft (84));
        ligne.removeFromLeft (12);
        for (auto* b : std::initializer_list<juce::Component*> { &boutonInverser, &boutonRetourner, &boutonDoubler, &boutonMoitie, &boutonCopier, &boutonColler })
        {
            b->setVisible (true);
            b->setBounds (ligne.removeFromLeft (b == &boutonDoubler || b == &boutonMoitie ? 40 : 84));
            ligne.removeFromLeft (b == &boutonRetourner || b == &boutonMoitie ? 12 : 4);
        }
        boutonExporter.setBounds (ligne.removeFromRight (170));
        ligne.removeFromRight (12);
        boutonGenerer.setBounds (ligne.removeFromRight (92));
        ligne.removeFromRight (6);
        relancer.setBounds (ligne.removeFromRight (84));
        ligne.removeFromRight (6);
        mesCourbes.setBounds (ligne.removeFromRight (134));
        ligne.removeFromRight (8);
        nomMembre.setBounds (ligne);
        nomMembre.setJustificationType (juce::Justification::centredRight);
    }
    area.removeFromTop (6);

    // Tiroirs en bas : Forme, Evolution, Memoire (un ouvert a la fois), et l'icone Sortie CC a droite.
    const bool tForme = tiroirOuvert (Tiroir::forme), tSortie = tiroirOuvert (Tiroir::sortie), tEvo = tiroirOuvert (Tiroir::evolution),
               tMem = tiroirOuvert (Tiroir::memoire);
    {
        std::vector<juce::Component*> forme { &nomLongueur, &ternaire, &longueur, &nomGrille, &grille, &grilleTernaire, &boutonAimant,
                                              &swing.nom, &swing.slider, &decalage.nom, &decalage.slider, &amount.nom, &amount.slider, &minimum.nom, &minimum.slider,
                                              &maximum.nom, &maximum.slider, &tilt.nom, &tilt.slider, &lissage.nom, &lissage.slider };
        for (auto* c : forme)
            c->setVisible (tForme);
        for (auto* c : std::initializer_list<juce::Component*> { &fondSortie, &nomDepart, &depart, &ecoute, &sortieCc, &nomCc, &cc, &nomCanal, &canal, &lectureCc, &sortiesAuto, &retirerMapping, &nomCosmogony, &suitCosmogony, &suitOrbiterB, &partageB })
            c->setVisible (tSortie);
        for (auto* c : std::initializer_list<juce::Component*> { &evolution, &nouvelleSuite, &suitePrecedente, &vueJouee, &vueProchaine,
                                                                 &revenirSeed, &garderSeed, &menuSeeds, &lie, &coherence.slider, &coherence.nom,
                                                                 &titreReglages, &modes, &nomModes, &rythme, &cycles, &nomCycles,
                                                                 &mesuresEvo, &titreIssues, &cadenas, &seedDepart, &fondu.slider, &fondu.nom, &titreHistorique })
            c->setVisible (tEvo);
        for (int i = 0; i < static_cast<int> (issues.size()); ++i)
            for (auto* c : std::initializer_list<juce::Component*> { &issues[static_cast<size_t> (i)].nom, &issues[static_cast<size_t> (i)].pourcent,
                                                                     &issues[static_cast<size_t> (i)].slider })
                c->setVisible (tEvo && i != evo::changer);
        for (auto& h : historiqueVues)
            h.setVisible (tEvo);
        for (auto* c : std::initializer_list<juce::Component*> { &nomRole, &role, &nomReference, &reference, &nomZone, &zone, &couplage.slider, &couplage.nom,
                                                                 &grain.slider, &grain.nom, &epingler, &oublierMemoire, &aideMemoire })
            c->setVisible (tMem);
        nomSuite.setVisible (false);
        titreMemoire.setVisible (false);
        for (auto* c : std::initializer_list<juce::Component*> { &titreFamilles, &aucunSolo, &fullRandom })
            c->setVisible (false);
        for (auto& l : poids)
            for (auto* c : std::initializer_list<juce::Component*> { &l.nom, &l.pourcent, &l.slider, &l.seule })
                c->setVisible (false);
        for (int g = 0; g < courbes::nombreGroupes; ++g)
            for (auto* c : std::initializer_list<juce::Component*> { &nomsGroupes[static_cast<size_t> (g)], &groupeTout[static_cast<size_t> (g)],
                                                                     &groupeRien[static_cast<size_t> (g)] })
                c->setVisible (false);
    }
    const int hauteurForme = 140, hauteurEvo = 214, hauteurMem = 96;
    const int contenu = (tForme ? hauteurForme + 6 : 0) + (tEvo ? hauteurEvo + 6 : 0) + (tMem ? hauteurMem + 6 : 0);
    auto bas = area.removeFromBottom (32 + contenu);
    {
        auto ligne = bas.removeFromTop (30);
        boutonSortie.setBounds (ligne.removeFromRight (74));
        ligne.removeFromRight (12);
        enteteBas.setBounds (ligne.withSizeKeepingCentre (ligne.getWidth(), droz::ui::EnteteOnglets::hauteur));
    }
    {
        bas.removeFromTop (2);
    }
    zoneEvolution = bas; // panneau dessine derriere le contenu des tiroirs
    zoneGeneral = {};
    const auto prochain = [&bas] (int hauteur)
    {
        bas.removeFromTop (6);
        return bas.removeFromTop (hauteur);
    };
    if (tForme)
    {
        // Les reglages generaux (les macros de la famille sont en haut, a cote de la famille).
        auto z = prochain (hauteurForme).reduced (10, 8);
        zoneGeneral = z;
        auto gz = zoneGeneral.reduced (12, 8);
        gz.removeFromTop (22); // titre "GENERAL"
        auto ligne = gz.removeFromTop (42);
        auto gauche = ligne.removeFromLeft (ligne.getWidth() * 42 / 100);
        nomLongueur.setBounds (gauche.removeFromTop (16));
        ternaire.setBounds (gauche.removeFromRight (78).reduced (0, 1));
        gauche.removeFromRight (6);
        longueur.setBounds (gauche);
        ligne.removeFromLeft (16);
        auto g = ligne.removeFromLeft (250);
        nomGrille.setBounds (g.removeFromTop (16));
        grille.setBounds (g.removeFromLeft (76).reduced (0, 1));
        g.removeFromLeft (6);
        grilleTernaire.setBounds (g.removeFromLeft (78).reduced (0, 1));
        g.removeFromLeft (6);
        boutonAimant.setBounds (g.removeFromLeft (72).reduced (0, 1));
        ligne.removeFromLeft (16);
        placer (swing, ligne, false, 0);
        gz.removeFromTop (14);
        ligne = gz.removeFromTop (42);
        const int w = ligne.getWidth() / 6;
        for (auto* r : { &amount, &minimum, &maximum, &decalage, &tilt, &lissage })
            placer (*r, ligne.removeFromLeft (w).withTrimmedRight (14), false, 0);
    }
    if (tEvo)
    {
        auto z = prochain (hauteurEvo).reduced (14, 12);
        const int w = (z.getWidth() - 3 * 24) / 4;
        // 1 : evolution, suite, seed jouee et prochaine.
        auto c = z.removeFromLeft (w);
        z.removeFromLeft (24);
        auto ligne = c.removeFromTop (30);
        evolution.setBounds (ligne.removeFromLeft (104));
        ligne.removeFromLeft (4);
        cadenas.setBounds (ligne.removeFromLeft (84));
        ligne.removeFromLeft (4);
        suitePrecedente.setBounds (ligne.removeFromRight (30));
        ligne.removeFromRight (4);
        nouvelleSuite.setBounds (ligne);
        c.removeFromTop (8);
        ligne = c.removeFromTop (110);
        vueJouee.setBounds (ligne.removeFromLeft (ligne.getWidth() / 2 - 4));
        ligne.removeFromLeft (8);
        vueProchaine.setBounds (ligne);
        c.removeFromTop (8);
        ligne = c.removeFromTop (30);
        const int t3 = (ligne.getWidth() - 8) / 3;
        revenirSeed.setBounds (ligne.removeFromLeft (t3));
        ligne.removeFromLeft (4);
        garderSeed.setBounds (ligne.removeFromLeft (t3));
        ligne.removeFromLeft (4);
        menuSeeds.setBounds (ligne);
        // 2 : seed, fondu, historique, lien.
        c = z.removeFromLeft (w);
        z.removeFromLeft (24);
        ligne = c.removeFromTop (30);
        seedDepart.setBounds (ligne.removeFromLeft (160));
        ligne.removeFromLeft (8);
        placer (fondu, ligne, true, 52);
        c.removeFromTop (10);
        titreHistorique.setBounds (c.removeFromTop (18));
        ligne = c.removeFromTop (48);
        {
            const int wh = ligne.getWidth() / PluginProcessor::Lecture::tailleHistorique;
            for (auto& h : historiqueVues)
                h.setBounds (ligne.removeFromLeft (wh).reduced (2, 0));
        }
        c.removeFromTop (16);
        ligne = c.removeFromTop (30);
        lie.setBounds (ligne.removeFromLeft (120));
        ligne.removeFromLeft (10);
        placer (coherence, ligne, true, 76);
        // 3 : mode et rythme.
        c = z.removeFromLeft (w);
        z.removeFromLeft (24);
        titreReglages.setBounds (c.removeFromTop (20));
        ligne = c.removeFromTop (30);
        nomModes.setBounds (ligne.removeFromLeft (48));
        modes.setBounds (ligne.reduced (2, 0));
        c.removeFromTop (14);
        ligne = c.removeFromTop (30);
        rythme.setBounds (ligne.removeFromLeft (160));
        ligne.removeFromLeft (6);
        mesuresEvo.setBounds (ligne.withWidth (120));
        cycles.setBounds (ligne.removeFromLeft (90));
        ligne.removeFromLeft (6);
        nomCycles.setBounds (ligne);
        // 4 : chances.
        c = z;
        titreIssues.setBounds (c.removeFromTop (20));
        c.removeFromTop (4);
        for (int i = 0; i < static_cast<int> (issues.size()); ++i)
        {
            if (i == evo::changer)
                continue;
            auto& l = issues[static_cast<size_t> (i)];
            ligne = c.removeFromTop (30);
            l.nom.setBounds (ligne.removeFromLeft (80));
            l.pourcent.setBounds (ligne.removeFromRight (50));
            l.slider.setBounds (ligne);
            c.removeFromTop (6);
        }
    }
    if (tMem)
    {
        auto z = prochain (hauteurMem).reduced (14, 12);
        auto ligne = z.removeFromTop (28);
        nomRole.setBounds (ligne.removeFromLeft (44));
        role.setBounds (ligne.removeFromLeft (160));
        ligne.removeFromLeft (16);
        nomReference.setBounds (ligne.removeFromLeft (76));
        reference.setBounds (ligne.removeFromLeft (160));
        ligne.removeFromLeft (24);
        nomZone.setBounds (ligne.removeFromLeft (56));
        zone.setBounds (ligne.removeFromLeft (190));
        aideMemoire.setBounds (ligne.removeFromRight (28));
        z.removeFromTop (12);
        ligne = z.removeFromTop (28);
        placer (couplage, ligne.removeFromLeft (400), true, 76);
        ligne.removeFromLeft (24);
        placer (grain, ligne.removeFromLeft (400), true, 76);
        ligne.removeFromLeft (24);
        epingler.setBounds (ligne.removeFromLeft (140));
        ligne.removeFromLeft (6);
        oublierMemoire.setBounds (ligne.removeFromLeft (110));
    }

    area.removeFromBottom (8);
    area.removeFromTop (6);
    vue.setBounds (area);
    // Carte Sortie CC : flottante, au-dessus de l'icone, par-dessus l'editeur.
    if (tSortie)
    {
        auto carte = juce::Rectangle<int> (logique.getRight() - m::margin - 1020, boutonSortie.getY() - 8 - 126, 1020, 126);
        fondSortie.setBounds (carte);
        fondSortie.toFront (false);
        auto lignes = carte.reduced (12, 8).withTrimmedTop (24);
        auto ligne = lignes.removeFromTop (30);
        {
            lignes.removeFromTop (4);
            auto l2 = lignes.removeFromTop (30);
            nomCosmogony.setBounds (l2.removeFromLeft (90));
            suitCosmogony.setBounds (l2.removeFromLeft (200));
            l2.removeFromLeft (12);
            suitOrbiterB.setBounds (l2.removeFromLeft (150));
            l2.removeFromLeft (8);
            partageB.setBounds (l2.removeFromLeft (170));
        }
        for (auto* c : std::initializer_list<juce::Component*> { &nomDepart, &depart, &ecoute, &sortieCc, &nomCc, &cc, &nomCanal, &canal, &lectureCc, &sortiesAuto, &retirerMapping, &nomCosmogony, &suitCosmogony, &suitOrbiterB, &partageB })
            c->toFront (false);
        retirerMapping.setEnabled (processor.getCible (onglet).valide() || processor.getLiaison (onglet).valide());
        nomDepart.setBounds (ligne.removeFromLeft (50));
        depart.setBounds (ligne.removeFromLeft (86));
        ligne.removeFromLeft (12);
        ecoute.setBounds (ligne.removeFromLeft (84));
        ligne.removeFromLeft (8);
        sortieCc.setBounds (ligne.removeFromLeft (96));
        ligne.removeFromLeft (12);
        nomCc.setBounds (ligne.removeFromLeft (28));
        cc.setBounds (ligne.removeFromLeft (104));
        ligne.removeFromLeft (10);
        nomCanal.setBounds (ligne.removeFromLeft (46));
        canal.setBounds (ligne.removeFromLeft (96));
        sortiesAuto.setBounds (ligne.removeFromRight (190));
        ligne.removeFromRight (8);
        retirerMapping.setBounds (ligne.removeFromRight (150));
        ligne.removeFromRight (8);
        lectureCc.setBounds (ligne);
    }
    // 0.9.2 : points « i », dans le coin haut droit de chaque zone.
    {
        constexpr int t = 16;
        const auto coin = [] (juce::Rectangle<int> z, int dx, int dy) { return juce::Rectangle<int> (z.getRight() - dx - t, z.getY() + dy, t, t); };
        infos[infoChaine].setBounds (zoneChaine.getX() + 46, zoneChaine.getCentreY() - t / 2, t, t);
        infos[infoEco].setBounds (coin (zoneEco, 6, 4));
        infos[infoGenerations].setBounds (coin (zoneVisuel, 8, 6));
        infos[infoFamille].setBounds (coin (zoneMacros, 6, 4));
        infos[infoEditeur].setBounds (vue.getX() + 8, vue.getBottom() - 8 - t, t, t);
        const bool unTiroir = tForme || tEvo || tMem;
        infos[infoTiroir].setVisible (unTiroir);
        infos[infoTiroir].setBounds (coin (zoneEvolution, 8, 4));
        infos[infoTiroir].setTooltip (tForme ? T ("Forme. Les réglages communs à toutes les familles : longueur, grille, amount et plage autour du potard, tilt, lissage, swing, décalage. Clic droit sur un réglage : le faire piloter par une autre courbe.")
                                     : tEvo ? T ("Évolution. À chaque génération, la courbe garde, revient à un souvenir ou varie. Mode : règle tout d'un coup. "
                                                 "Seed : la courbe de départ. Historique : clic pour reprendre une génération. Cadenas : figer.")
                                            : T ("Interactions. Rôle et mémoire. Une courbe peut en écouter une autre (sa référence) : unisson, suiveuse, réponse, "
                                                 "contraire, canon, écho. Couplage : à quel point elle obéit. Grain : ce que Varier déforme. Épingler : un motif à retrouver."));
        infos[infoSortie].setVisible (tSortie);
        if (tSortie)
            infos[infoSortie].setBounds (coin (fondSortie.getBounds(), 10, 8));
        for (auto& i : infos)
            i.toFront (false);
    }
    // Panneaux par-dessus tout (les "x" des onglets se remettent devant a chaque placement).
    if (tuto != nullptr)
    {
        tuto->setBounds (logique);
        tuto->toFront (false);
    }
    if (panneauReglages != nullptr)
    {
        panneauReglages->setBounds (logique);
        panneauReglages->toFront (false);
    }
    if (fiches != nullptr)
    {
        fiches->setBounds (logique);
        fiches->toFront (false);
    }
    const auto echelle = juce::AffineTransform::scale (zoom);
    for (auto* c : getChildren())
        if (c != resizableCorner.get() && c != &infobulles)
            c->setTransform (echelle);
    bibliotheque.suivre (logique, echelle);
}
