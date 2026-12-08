#include "VuePool.h"

namespace pf::ui
{
namespace c = pf::look::colours;

namespace
{
using H = MiniPotard::Hasard;

// Reglages d'une ligne, en unites affichees (rangees dans le son x echelle).
const MiniPotard::Def defPoids { "Poids", "Poids : probabilité d'être tiré à la génération (0 % = jamais).", 0, 100, 100, 0, "%", 0, H::aucun, 0, 0, 0.01f };
const MiniPotard::Def defPitch { "Pitch", "Hauteur en demi-tons. Hasard : largeur de la cloche (tirage gaussien, le plus souvent près de la base).", -12, 12, 0, 0, "st", 1, H::absolu, 12, 1 };
const MiniPotard::Def defCoupure { "Coupure", "Fréquence de coupure du filtre. Hasard : en octaves autour de la base.", 20, 20000, 20000, 1000, "Hz", 0, H::octaves, 4, 1 };
const MiniPotard::Def defReso { "Réso", "Résonance du filtre.", 0.5f, 10, 0.7f, 2, "", 2, H::absolu, 10, 1 };
const MiniPotard::Def defAttaque { "Attaque", "Transient shaper : renforce (+) ou adoucit (-) l'attaque du son.", -100, 100, 0, 0, "%", 0, H::absolu, 200, 1, 0.01f };
const MiniPotard::Def defCorps { "Corps", "Transient shaper : allonge (+) ou raccourcit (-) le corps du son.", -100, 100, 0, 0, "%", 0, H::absolu, 200, 1, 0.01f };
const MiniPotard::Def defPEnv { "Quantité", "Enveloppe de pitch : le son part plus haut (+) ou plus bas (-) puis revient. Ex. tom qui chute : +7 st.", -24, 24, 0, 0, "st", 1, H::absolu, 24, 1 };
const MiniPotard::Def defPDuree { "Durée", "Durée de l'enveloppe de pitch. Hasard : en proportion de la base.", 5, 1000, 80, 100, "ms", 0, H::proportion, 1, 1 };
const MiniPotard::Def defVolume { "Volume", "Volume du son.", -48, 12, 0, 0, "dB", 1, H::absolu, 24, 1 };

const juce::String legende = juce::String::fromUTF8 ("Glisser : valeur  ·  clic droit glissé (ou Alt) : hasard  ·  double-clic : défaut");

juce::String nombre (float v, int decimales)
{
    return juce::String (v, decimales).replace (".", ",");
}
} // namespace

//==============================================================================
MiniPotard::MiniPotard (const Def& d) : def (d), plage (d.mini, d.maxi)
{
    if (d.centre > 0.0f)
        plage.setSkewForCentre (d.centre);
    base = d.defaut;
    juce::String aide = u8 (d.aide) + u8 ("\nGlisser : valeur. Double-clic : ") + texte (d, d.defaut) + ".";
    if (d.hasard != Hasard::aucun)
        aide << u8 ("\nClic droit glissé (ou Alt + glisser) : plage de hasard, tirée à chaque génération. Alt + double-clic : sans hasard.");
    setTooltip (aide);
    setRepaintsOnMouseActivity (true);
}

juce::String MiniPotard::texte (const Def& d, float v)
{
    const juce::String u = u8 (d.unite);
    if (u == "Hz" && std::abs (v) >= 1000.0f)
        return nombre (v / 1000.0f, 1) + " kHz";
    if (u == "ms" && std::abs (v) >= 1000.0f)
        return nombre (v / 1000.0f, 2) + " s";
    juce::String t = nombre (v, d.decimales);
    if ((u == "st" || u == "dB" || u == "%") && d.mini < 0.0f && v > 0.0f)
        t = "+" + t;
    return u.isEmpty() ? t : t + " " + u;
}

void MiniPotard::definir (float b, float h)
{
    if (enCours())
        return; // la souris a la main : on n'ecrase pas ce qu'elle regle
    if (std::abs (b - base) < 1.0e-6f && std::abs (h - hasard) < 1.0e-6f)
        return;
    base = b;
    hasard = h;
    repaint();
}

void MiniPotard::bornesHasard (float& lo, float& hi) const
{
    lo = hi = base;
    switch (def.hasard)
    {
        case Hasard::absolu: lo = base - hasard * def.hasardFacteur; hi = base + hasard * def.hasardFacteur; break;
        case Hasard::octaves: lo = base * std::exp2 (-hasard); hi = base * std::exp2 (hasard); break;
        case Hasard::proportion: lo = base * (1.0f - hasard); hi = base * (1.0f + hasard); break;
        case Hasard::aucun: break;
    }
}

void MiniPotard::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float d = std::min (r.getWidth(), r.getHeight() - 9.0f) - 2.0f;
    const auto zone = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), r.getY() + 2.0f + d * 0.5f });
    const auto ctr = zone.getCentre();
    const float rayon = d * 0.5f - 3.0f;
    const float debut = -2.4f, fin = 2.4f;
    auto angle = [&] (float n) { return debut + n * (fin - debut); };
    const float a = angle (norm (base));

    // Plage de hasard : anneau exterieur, translucide.
    if (hasard > 0.0f && def.hasard != Hasard::aucun)
    {
        float lo, hi;
        bornesHasard (lo, hi);
        juce::Path anneau;
        anneau.addCentredArc (ctr.x, ctr.y, rayon + 3.5f, rayon + 3.5f, 0.0f, angle (norm (lo)), angle (norm (hi)), true);
        g.setColour (teinte.withAlpha (0.45f));
        g.strokePath (anneau, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }
    juce::Path piste;
    piste.addCentredArc (ctr.x, ctr.y, rayon, rayon, 0.0f, debut, fin, true);
    g.setColour (c::line);
    g.strokePath (piste, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // Arc de valeur depuis le neutre (0 pour les reglages bipolaires, le minimum sinon).
    const float neutre = def.mini < 0.0f && def.maxi > 0.0f ? norm (0.0f) : 0.0f;
    juce::Path valeur;
    valeur.addCentredArc (ctr.x, ctr.y, rayon, rayon, 0.0f, angle (std::min (neutre, norm (base))), angle (std::max (neutre, norm (base))), true);
    g.setColour (teinte);
    g.strokePath (valeur, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const juce::Point<float> bout (ctr.x + (rayon - 1.0f) * std::sin (a), ctr.y - (rayon - 1.0f) * std::cos (a));
    g.setColour (c::text);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (bout));

    // Libelle, ou valeur au survol et pendant le reglage.
    const auto bas = r.withTop (r.getBottom() - 10.0f);
    if (isMouseOverOrDragging())
    {
        g.setColour (glisse == Mode::hasard ? teinte : c::text);
        g.setFont (pf::look::body (9.5f));
        juce::String t = glisse == Mode::hasard ? u8 ("± ") + nombre (hasard, def.hasard == Hasard::octaves ? 2 : def.decimales) : texte (def, base);
        g.drawText (t, bas.expanded (6.0f, 0.0f), juce::Justification::centred, false);
    }
    // Sinon rien : le libelle est dans l'en-tete du tableau (moins charge).
}

void MiniPotard::mouseDown (const juce::MouseEvent& e)
{
    const bool h = (e.mods.isPopupMenu() || e.mods.isAltDown()) && def.hasard != Hasard::aucun;
    glisse = h ? Mode::hasard : Mode::base;
    normDepart = norm (base);
    hasardDepart = hasard;
    repaint();
}

void MiniPotard::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = static_cast<float> (-e.getDistanceFromDragStartY());
    const float finesse = e.mods.isShiftDown() ? 0.2f : 1.0f;
    if (glisse == Mode::base)
        base = plage.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, normDepart + dy / 160.0f * finesse));
    else if (glisse == Mode::hasard)
        hasard = juce::jlimit (0.0f, def.hasardMax, hasardDepart + dy / 160.0f * def.hasardMax * finesse);
    else
        return;
    if (plage.interval > 0.0f)
        base = plage.snapToLegalValue (base);
    if (change)
        change (base, hasard);
    repaint();
}

void MiniPotard::mouseUp (const juce::MouseEvent&)
{
    glisse = Mode::rien;
    repaint();
}

void MiniPotard::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isAltDown() || e.mods.isPopupMenu())
        hasard = 0.0f;
    else
        base = def.defaut;
    glisse = Mode::rien;
    if (change)
        change (base, hasard);
    repaint();
}

//==============================================================================
VueEnveloppe::VueEnveloppe()
{
    plages[0] = { 0.0f, bornes::envAMax };
    plages[0].setSkewForCentre (20.0f);
    plages[1] = { bornes::envDMin, bornes::envDMax };
    plages[1].setSkewForCentre (300.0f);
    plages[2] = { bornes::envRMin, bornes::envRMax };
    plages[2].setSkewForCentre (150.0f);
    majAide();
}

void VueEnveloppe::definir (const ReglagesSon& r)
{
    if (enCours())
        return;
    const float b[3] = { r.envA.base, r.envD.base, r.envR.base };
    const float h[3] = { r.envA.alea, r.envD.alea, r.envR.alea };
    bool pareil = true;
    for (int i = 0; i < 3; ++i)
        pareil = pareil && std::abs (b[i] - bases[i]) < 1.0e-6f && std::abs (h[i] - hasards[i]) < 1.0e-6f;
    if (pareil)
        return;
    for (int i = 0; i < 3; ++i)
    {
        bases[i] = b[i];
        hasards[i] = h[i];
    }
    majAide();
    repaint();
}

void VueEnveloppe::majAide()
{
    auto ms = [] (float v) { return v >= 1000.0f ? nombre (v / 1000.0f, 2) + " s" : nombre (v, v < 10.0f ? 1 : 0) + " ms"; };
    juce::String t = u8 ("Enveloppe de volume. Attaque ") + ms (bases[0]) + u8 (", decay ") + ms (bases[1])
                     + (bases[1] >= bornes::envDMax ? u8 (" (son entier)") : juce::String()) + u8 (", release ") + ms (bases[2]) + ".";
    t << u8 ("\nGlisser un point : le déplacer. Clic droit glissé (ou Alt) : sa plage de hasard. Double-clic : valeurs par défaut.");
    setTooltip (t);
}

float VueEnveloppe::xDe (int p, float v) const
{
    // Trois zones : attaque (20 %), decay (40 %), release (40 %).
    const float w = static_cast<float> (getWidth()) - 8.0f;
    const float departs[3] = { 0.0f, 0.2f, 0.6f }, largeurs[3] = { 0.2f, 0.4f, 0.4f };
    return 4.0f + w * (departs[p] + largeurs[p] * plages[p].convertTo0to1 (juce::jlimit (plages[p].start, plages[p].end, v)));
}

void VueEnveloppe::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.0f, 4.0f);
    const float haut = r.getY() + 2.0f, bas = r.getBottom() - 2.0f;
    const float xA = xDe (0, bases[0]), xD = xDe (1, bases[1]), xR = xDe (2, bases[2]);

    // Plages de hasard : bandes verticales autour des points.
    auto bande = [&] (int p, float lo, float hi) {
        const float x0 = xDe (p, lo), x1 = xDe (p, hi);
        if (x1 - x0 > 1.0f)
        {
            g.setColour (teinte.withAlpha (0.18f));
            g.fillRect (juce::Rectangle<float> (x0, haut, x1 - x0, bas - haut));
        }
    };
    bande (0, bases[0] - hasards[0] * bornes::envAMax * 0.5f, bases[0] + hasards[0] * bornes::envAMax * 0.5f);
    bande (1, bases[1] * (1.0f - hasards[1]), bases[1] * (1.0f + hasards[1]));
    bande (2, bases[2] * (1.0f - hasards[2]), bases[2] * (1.0f + hasards[2]));

    juce::Path p;
    p.startNewSubPath (4.0f, bas);
    p.lineTo (xA, haut);
    p.lineTo (std::max (xA, xD), haut);
    const float x0 = std::max (xA, xD);
    for (int i = 1; i <= 16; ++i)
    {
        const float t = static_cast<float> (i) / 16.0f;
        p.lineTo (x0 + (xR - x0) * t, haut + (bas - haut) * (1.0f - std::pow (1.0f - t, 3.0f)));
    }
    juce::Path plein (p);
    plein.lineTo (xR, bas);
    plein.closeSubPath();
    g.setColour (teinte.withAlpha (0.10f));
    g.fillPath (plein);
    g.setColour (teinte);
    g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (isMouseOverOrDragging())
    {
        const float xs[3] = { xA, x0, xR }, ys[3] = { haut, haut, bas };
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (i == point ? c::text : teinte);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ xs[i], ys[i] }));
        }
    }
}

void VueEnveloppe::mouseDown (const juce::MouseEvent& e)
{
    const float x = static_cast<float> (e.x);
    const float xs[3] = { xDe (0, bases[0]), std::max (xDe (0, bases[0]), xDe (1, bases[1])), xDe (2, bases[2]) };
    point = 0;
    for (int i = 1; i < 3; ++i)
        if (std::abs (xs[i] - x) <= std::abs (xs[point] - x))
            point = i;
    modeHasard = e.mods.isPopupMenu() || e.mods.isAltDown();
    departBase = plages[point].convertTo0to1 (juce::jlimit (plages[point].start, plages[point].end, bases[point]));
    departHasard = hasards[point];
    repaint();
}

void VueEnveloppe::mouseDrag (const juce::MouseEvent& e)
{
    if (point < 0)
        return;
    const float largeurs[3] = { 0.2f, 0.4f, 0.4f };
    const float zone = std::max (10.0f, (static_cast<float> (getWidth()) - 8.0f) * largeurs[point]);
    const float dx = static_cast<float> (e.getDistanceFromDragStartX()) - static_cast<float> (e.getDistanceFromDragStartY());
    if (modeHasard)
        hasards[point] = juce::jlimit (0.0f, 1.0f, departHasard + dx / 120.0f);
    else
        bases[point] = plages[point].convertFrom0to1 (juce::jlimit (0.0f, 1.0f, departBase + dx / zone));
    if (change)
        change (point, bases[point], hasards[point]);
    majAide();
    repaint();
}

void VueEnveloppe::mouseUp (const juce::MouseEvent&)
{
    point = -1;
    repaint();
}

void VueEnveloppe::mouseDoubleClick (const juce::MouseEvent& e)
{
    const float defauts[3] = { 0.0f, bornes::envDMax, 60.0f };
    point = -1;
    for (int i = 0; i < 3; ++i)
    {
        if (e.mods.isAltDown() || e.mods.isPopupMenu())
            hasards[i] = 0.0f;
        else
            bases[i] = defauts[i];
        if (change)
            change (i, bases[i], hasards[i]);
    }
    majAide();
    repaint();
}

//==============================================================================
/** Une ligne du tableau : ecoute, nom et forme d'onde, tag, type, poids, enveloppe, reglages, exclusion. */
class LigneSon final : public juce::Component, public juce::SettableTooltipClient
{
public:
    LigneSon (PluginProcessor& p, Selection& s, VuePool& v, int i) : proc (p), selection (s), vue (v), index (i)
    {
        for (int t = 0; t < nbTags; ++t)
            tag.addItem (u8 (nomTag (static_cast<Tag> (t))), t + 1);
        tag.setTooltip (u8 ("Tag du son : son rôle dans le fill (détecté à l'import, modifiable)."));
        tag.onChange = [this] {
            const int t = tag.getSelectedId() - 1;
            if (t >= 0)
                proc.modifierSon (index, [t] (Son& x) { x.tag = static_cast<Tag> (t); }, false);
        };
        genre.addItem ("One-shot", 1);
        genre.addItem ("Boucle", 2);
        genre.addItem ("Tranche", 3);
        genre.setItemEnabled (3, false);
        genre.setTooltip (u8 ("One-shot ou boucle (détecté à l'import). Une boucle est découpée en tranches sur ses attaques."));
        genre.onChange = [this] {
            const int g = genre.getSelectedId();
            if (g == 1 || g == 2)
                proc.changerGenre (index, g == 2 ? Genre::boucle : Genre::oneShot);
        };
        mode.setTooltip (u8 ("Mode du filtre : LP passe-bas, HP passe-haut, BP passe-bande. Clic : mode suivant."));
        mode.onClick = [this] {
            const int m = (proc.pool().son (index).reglages.filtreMode + 1) % 3;
            proc.modifierSon (index, [m] (Son& x) {
                x.reglages.filtreMode = m;
                // Passer en passe-haut avec la coupure tout en haut couperait tout : on la ramene en bas.
                if (m == 1 && x.reglages.coupure.base > 10000.0f)
                    x.reglages.coupure.base = 20.0f;
                if (m != 1 && x.reglages.coupure.base < 25.0f)
                    x.reglages.coupure.base = m == 2 ? 1000.0f : 20000.0f;
            }, true);
        };
        exclu.setTooltip (u8 ("Exclu : reste dans le pool mais n'est jamais tiré."));
        exclu.onClick = [this] {
            const bool e = exclu.getToggleState();
            proc.modifierSon (index, [e] (Son& x) { x.exclu = e; }, false);
        };
        {
            // Icone ciseaux : deux anneaux et deux lames croisees.
            juce::Path icone;
            icone.addEllipse (0.0f, 10.0f, 5.0f, 5.0f);
            icone.addEllipse (9.0f, 10.0f, 5.0f, 5.0f);
            icone.startNewSubPath (4.0f, 10.5f);
            icone.lineTo (11.0f, 0.0f);
            icone.startNewSubPath (10.0f, 10.5f);
            icone.lineTo (3.0f, 0.0f);
            ciseaux.setShape (icone, false, true, false);
            ciseaux.setOutline (c::dim, 1.2f);
        }
        ciseaux.setTooltip (u8 ("Ouvrir la boucle pour régler ses coupes (chaque tranche devient un son)."));
        ciseaux.onClick = [this] { vue.ouvrirOnde (index); };
        suppr.setTooltip (u8 ("Retirer ce son du pool (une boucle part avec ses tranches)."));
        suppr.onClick = [this] {
            proc.supprimerSon (index);
            selection.son = -1;
            selection.prevenir();
        };

        // Reglages : potards a deux valeurs (base, hasard), relies au son par un accesseur.
        auto relier = [this] (const MiniPotard::Def& d, Plage& (*acces) (ReglagesSon&), bool retirer = true) {
            auto k = std::make_unique<MiniPotard> (d);
            const float e = d.echelle;
            k->change = [this, acces, e, retirer] (float b, float h) {
                proc.modifierSon (index, [acces, e, b, h] (Son& x) {
                    acces (x.reglages).base = b * e;
                    acces (x.reglages).alea = h * e;
                }, retirer);
            };
            addAndMakeVisible (*k);
            potards.push_back ({ std::move (k), acces, e });
        };
        poids = std::make_unique<MiniPotard> (defPoids);
        poids->change = [this] (float b, float) { proc.modifierSon (index, [b] (Son& x) { x.poids = b * 0.01f; }, false); };
        addAndMakeVisible (*poids);
        relier (defPitch, [] (ReglagesSon& r) -> Plage& { return r.pitch; });
        relier (defCoupure, [] (ReglagesSon& r) -> Plage& { return r.coupure; });
        relier (defReso, [] (ReglagesSon& r) -> Plage& { return r.reso; });
        relier (defAttaque, [] (ReglagesSon& r) -> Plage& { return r.tsAttaque; });
        relier (defCorps, [] (ReglagesSon& r) -> Plage& { return r.tsMaintien; });
        relier (defPEnv, [] (ReglagesSon& r) -> Plage& { return r.pitchEnv; });
        relier (defPDuree, [] (ReglagesSon& r) -> Plage& { return r.pitchEnvDuree; });
        relier (defVolume, [] (ReglagesSon& r) -> Plage& { return r.volume; });
        enveloppe.change = [this] (int pt, float b, float h) {
            proc.modifierSon (index, [pt, b, h] (Son& x) {
                Plage& pl = pt == 0 ? x.reglages.envA : (pt == 1 ? x.reglages.envD : x.reglages.envR);
                pl.base = b;
                pl.alea = h;
            }, true);
        };
        for (auto* comp : std::initializer_list<juce::Component*> { &tag, &genre, &mode, &exclu, &ciseaux, &suppr, &enveloppe })
            addAndMakeVisible (comp);
        setTooltip (u8 ("Clic : choisir ce son. Clic sur le triangle : pré-écoute."));
        mettreAJour();
    }

    void mettreAJour()
    {
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        genreSon = static_cast<int> (s.genre);
        tagSon = s.tag;
        const auto teinte = couleurTag (s.tag);
        tag.setSelectedId (static_cast<int> (s.tag) + 1, juce::dontSendNotification);
        genre.setSelectedId (static_cast<int> (s.genre) + 1, juce::dontSendNotification);
        genre.setEnabled (s.genre != Genre::tranche);
        exclu.setToggleState (s.exclu, juce::dontSendNotification);
        ciseaux.setVisible (s.genre == Genre::boucle);
        const char* modes[] = { "LP", "HP", "BP" };
        mode.setButtonText (modes[std::clamp (s.reglages.filtreMode, 0, 2)]);
        poids->definir (s.poids * 100.0f, 0.0f);
        poids->couleur (teinte);
        auto r = s.reglages;
        for (auto& p : potards)
        {
            p.potard->definir (p.acces (r).base / p.echelle, p.acces (r).alea / p.echelle);
            p.potard->couleur (teinte);
        }
        enveloppe.definir (s.reglages);
        enveloppe.couleur (teinte);
        calculerOnde (s);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const bool choisi = selection.son == index;
        const auto teinte = couleurTag (tagSon);
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (choisi ? c::line.withAlpha (0.9f) : teinte.withAlpha (0.05f));
        g.fillRoundedRectangle (r, pf::look::metrics::corner);
        g.setColour (teinte.withAlpha (choisi ? 0.9f : 0.5f));
        g.fillRoundedRectangle (r.withWidth (3.0f), 1.5f);
        const auto col = VuePool::colonnes (getWidth());
        auto zone = [&] (int i) { return juce::Rectangle<int> (col.c[i].getStart(), 0, col.c[i].getLength(), getHeight()); };

        // Ecoute.
        auto jeu = zone (0).toFloat().withSizeKeepingCentre (9.0f, 10.0f);
        juce::Path tri;
        tri.addTriangle (jeu.getX(), jeu.getY(), jeu.getX(), jeu.getBottom(), jeu.getRight(), jeu.getCentreY());
        g.setColour (teinte);
        g.fillPath (tri);
        // Nom.
        g.setColour (genreSon == static_cast<int> (Genre::boucle) ? c::dim : c::text);
        g.setFont (pf::look::body (13.0f));
        const juce::String prefixe = genreSon == static_cast<int> (Genre::tranche) ? u8 ("· ") : juce::String();
        g.drawText (prefixe + nom, zone (2).withTrimmedLeft (4), juce::Justification::centredLeft, true);
        // Forme d'onde, en barres verticales comme une miniature de sample.
        const auto zo = zone (1).toFloat().reduced (0.0f, 6.0f);
        const float milieu = zo.getCentreY();
        g.setColour (teinte.withAlpha (0.85f));
        for (size_t x = 0; x < onde.size(); ++x)
        {
            const float h = std::max (1.0f, onde[x] * zo.getHeight() * 0.5f);
            g.fillRect (juce::Rectangle<float> (zo.getX() + static_cast<float> (x) * 2.0f, milieu - h, 1.0f, 2.0f * h));
        }
    }

    void resized() override
    {
        const auto col = VuePool::colonnes (getWidth());
        auto place = [&] (juce::Component& comp, int i, int h) {
            comp.setBounds (juce::Rectangle<int> (col.c[i].getStart(), 0, col.c[i].getLength(), getHeight()).withSizeKeepingCentre (col.c[i].getLength(), h));
        };
        place (tag, 3, 22);
        place (genre, 4, 22);
        place (*poids, 5, getHeight() - 2);
        place (enveloppe, 6, getHeight());
        const int ids[] = { 7, 9, 10, 11, 12, 13, 14, 15 };
        for (size_t k = 0; k < potards.size(); ++k)
            place (*potards[k].potard, ids[k], getHeight() - 2);
        place (mode, 8, 18);
        place (exclu, 16, 18);
        place (ciseaux, 17, 18);
        place (suppr, 18, 18);
        calculerOnde (proc.pool().son (index));
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        selection.choisirSon (index);
        repaint();
        const auto col = VuePool::colonnes (getWidth());
        if (col.c[0].contains (e.x))
            proc.ecouterSon (index);
        else if (col.c[1].contains (e.x) && genreSon == static_cast<int> (Genre::boucle))
            vue.ouvrirOnde (index);
    }

private:
    /** Miniature : une barre (crete) tous les 2 pixels. */
    void calculerOnde (const Son& s)
    {
        const auto col = VuePool::colonnes (getWidth());
        const int n = std::max (1, col.c[1].getLength() / 2);
        onde.assign (static_cast<size_t> (n), 0.0f);
        const auto* src = proc.pool().source (s.source);
        if (src == nullptr || src->audio == nullptr || s.fin <= s.debut)
            return;
        const auto& a = *src->audio;
        float crete = 1.0e-6f;
        for (int x = 0; x < n; ++x)
        {
            const int d = s.debut + static_cast<int> (static_cast<juce::int64> (s.fin - s.debut) * x / n);
            const int f = std::min (a.getNumSamples(), s.debut + static_cast<int> (static_cast<juce::int64> (s.fin - s.debut) * (x + 1) / n));
            float m = 0.0f;
            for (int i = d; i < f; ++i)
                for (int ch = 0; ch < a.getNumChannels(); ++ch)
                    m = std::max (m, std::abs (a.getSample (ch, i)));
            onde[static_cast<size_t> (x)] = m;
            crete = std::max (crete, m);
        }
        for (auto& v : onde)
            v /= crete;
    }

    PluginProcessor& proc;
    Selection& selection;
    VuePool& vue;

public:
    const int index;

private:
    juce::String nom;
    int genreSon = 0;
    Tag tagSon = Tag::perc;
    std::vector<float> onde;
    juce::ComboBox tag, genre;
    juce::TextButton mode { "LP" }, suppr { "X" };
    juce::ShapeButton ciseaux { "coupes", c::dim, c::accent, c::text };
    juce::ToggleButton exclu;
    std::unique_ptr<MiniPotard> poids;
    struct Relie
    {
        std::unique_ptr<MiniPotard> potard;
        Plage& (*acces) (ReglagesSon&);
        float echelle;
    };
    std::vector<Relie> potards;
    VueEnveloppe enveloppe;
};

//==============================================================================
VueOnde::VueOnde (PluginProcessor& p, Selection& s) : proc (p), selection (s)
{
    sensibilite.setRange (0.0, 100.0, 1.0);
    sensibilite.setValue (50.0, juce::dontSendNotification);
    sensibilite.setDoubleClickReturnValue (true, 50.0);
    sensibilite.setTooltip (u8 ("Sensibilité de la découpe : à droite, le moindre coup devient une tranche. Double-clic : 50 %."));
    redecouper.setTooltip (u8 ("Redécoupe la boucle sur ses transitoires avec cette sensibilité (remplace les coupes à la main)."));
    redecouper.onClick = [this] {
        if (index >= 0)
            proc.redecouper (index, static_cast<float> (sensibilite.getValue() * 0.01));
    };
    addAndMakeVisible (sensibilite);
    addAndMakeVisible (redecouper);
    setTooltip (u8 ("Boucle : glisser une coupe pour la déplacer, double-clic pour en ajouter une, clic droit pour la supprimer."));
    fermer.setTooltip (u8 ("Revenir au tableau des sons."));
    addAndMakeVisible (fermer);
}

juce::Rectangle<int> VueOnde::zoneOnde() const
{
    auto r = getLocalBounds().reduced (pf::look::metrics::gap);
    r.removeFromTop (18);
    r.removeFromBottom (32);
    return r;
}

void VueOnde::calculerOnde()
{
    mini.clear();
    maxi.clear();
    if (index < 0 || index >= proc.pool().nb())
        return;
    const auto& s = proc.pool().son (index);
    const auto* src = proc.pool().source (s.source);
    if (src == nullptr || src->audio == nullptr)
        return;
    const int largeur = std::max (1, zoneOnde().getWidth());
    mini.assign (static_cast<size_t> (largeur), 0.0f);
    maxi.assign (static_cast<size_t> (largeur), 0.0f);
    const auto& a = *src->audio;
    for (int x = 0; x < largeur; ++x)
    {
        const int d = s.debut + static_cast<int> (static_cast<juce::int64> (longueur) * x / largeur);
        const int f = std::max (d + 1, s.debut + static_cast<int> (static_cast<juce::int64> (longueur) * (x + 1) / largeur));
        float lo = 0.0f, hi = 0.0f;
        for (int i = d; i < std::min (f, a.getNumSamples()); ++i)
            for (int ch = 0; ch < a.getNumChannels(); ++ch)
            {
                lo = std::min (lo, a.getSample (ch, i));
                hi = std::max (hi, a.getSample (ch, i));
            }
        mini[static_cast<size_t> (x)] = lo;
        maxi[static_cast<size_t> (x)] = hi;
    }
}

void VueOnde::rafraichir()
{
    index = selection.son;
    if (index >= proc.pool().nb())
        index = -1;
    if (index >= 0)
    {
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        longueur = std::max (1, s.fin - s.debut);
        genre = static_cast<int> (s.genre);
        if (glisse < 0)
            coupes = s.coupes;
        sensibilite.setValue (s.sensibilite * 100.0, juce::dontSendNotification);
    }
    const bool boucle = index >= 0 && genre == static_cast<int> (Genre::boucle);
    sensibilite.setVisible (boucle);
    redecouper.setVisible (boucle);
    calculerOnde();
    repaint();
}

float VueOnde::xDe (int echantillon) const
{
    const auto z = zoneOnde().toFloat();
    return z.getX() + z.getWidth() * static_cast<float> (echantillon) / static_cast<float> (std::max (1, longueur));
}

int VueOnde::echantillonDe (float x) const
{
    const auto z = zoneOnde().toFloat();
    return juce::jlimit (0, longueur, static_cast<int> ((x - z.getX()) / std::max (1.0f, z.getWidth()) * static_cast<float> (longueur)));
}

int VueOnde::coupeProche (float x) const
{
    for (size_t k = 1; k < coupes.size(); ++k) // la coupe 0 (debut) ne bouge pas
        if (std::abs (xDe (coupes[k]) - x) < 5.0f)
            return static_cast<int> (k);
    return -1;
}

void VueOnde::paint (juce::Graphics& g)
{
    // Fond opaque : le tableau est dessous.
    g.setColour (juce::Colour (0xff0a1230));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), pf::look::metrics::corner);
    auto inner = pf::look::drawPanel (g, getLocalBounds(), index >= 0 ? u8 ("Coupes de la boucle · ") + nom : u8 ("Coupes de la boucle"));
    juce::ignoreUnused (inner);
    const auto z = zoneOnde();
    if (index < 0 || mini.empty())
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Choisis un son du pool pour voir sa forme d'onde."), z, juce::Justification::centred);
        return;
    }
    const float milieu = z.toFloat().getCentreY(), demi = z.toFloat().getHeight() * 0.48f;
    g.setColour (c::text.withAlpha (0.75f));
    for (size_t x = 0; x < mini.size(); ++x)
    {
        const float px = static_cast<float> (z.getX()) + static_cast<float> (x);
        g.drawVerticalLine (static_cast<int> (px), milieu - maxi[x] * demi, milieu - mini[x] * demi + 1.0f);
    }
    if (genre == static_cast<int> (Genre::boucle))
    {
        for (size_t k = 0; k < coupes.size(); ++k)
        {
            const float x = xDe (coupes[k]);
            g.setColour (static_cast<int> (k) == glisse ? c::accent : c::dim);
            g.fillRect (juce::Rectangle<float> (x - 1.0f, static_cast<float> (z.getY()), 2.0f, static_cast<float> (z.getHeight())));
            g.setFont (pf::look::body (11.0f));
            g.drawText (juce::String (static_cast<int> (k) + 1), juce::Rectangle<float> (x + 3.0f, static_cast<float> (z.getY()), 24.0f, 12.0f),
                        juce::Justification::centredLeft);
        }
        g.setColour (c::dim);
        g.setFont (pf::look::body (11.0f));
        g.drawText (u8 ("Sensibilité"), getLocalBounds().reduced (pf::look::metrics::gap).removeFromBottom (24).removeFromLeft (70),
                    juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (11.0f));
        const juce::String t = genre == static_cast<int> (Genre::tranche) ? u8 ("Tranche d'une boucle : ses coupes se règlent sur la boucle.")
                                                                          : u8 ("One-shot : joué en entier. Passe-le en boucle pour le découper.");
        g.drawText (t, getLocalBounds().reduced (pf::look::metrics::gap).removeFromBottom (24), juce::Justification::centredLeft);
    }
}

void VueOnde::resized()
{
    auto bas = getLocalBounds().reduced (pf::look::metrics::gap).removeFromBottom (24);
    bas.removeFromLeft (74);
    redecouper.setBounds (bas.removeFromRight (110));
    fermer.setBounds (getLocalBounds().reduced (pf::look::metrics::gap).removeFromTop (20).removeFromRight (80));
    bas.removeFromRight (10);
    sensibilite.setBounds (bas);
    calculerOnde();
}

void VueOnde::mouseDown (const juce::MouseEvent& e)
{
    if (genre != static_cast<int> (Genre::boucle) || index < 0 || ! zoneOnde().expanded (0, 4).contains (e.getPosition()))
        return;
    const int k = coupeProche (static_cast<float> (e.x));
    if (e.mods.isPopupMenu() || e.mods.isAltDown())
    {
        if (k > 0)
        {
            coupes.erase (coupes.begin() + k);
            proc.appliquerCoupes (index, coupes);
        }
        return;
    }
    glisse = k;
    modifie = false;
    repaint();
}

void VueOnde::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse <= 0 || glisse >= static_cast<int> (coupes.size()))
        return;
    const int bas = coupes[static_cast<size_t> (glisse - 1)] + 64;
    const int haut = glisse + 1 < static_cast<int> (coupes.size()) ? coupes[static_cast<size_t> (glisse + 1)] - 64 : longueur - 64;
    coupes[static_cast<size_t> (glisse)] = juce::jlimit (bas, std::max (bas, haut), echantillonDe (static_cast<float> (e.x)));
    modifie = true;
    repaint();
}

void VueOnde::mouseUp (const juce::MouseEvent&)
{
    if (glisse > 0 && modifie)
        proc.appliquerCoupes (index, coupes);
    glisse = -1;
    repaint();
}

void VueOnde::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (genre != static_cast<int> (Genre::boucle) || index < 0 || ! zoneOnde().contains (e.getPosition()))
        return;
    if (coupeProche (static_cast<float> (e.x)) >= 0)
        return;
    coupes.push_back (echantillonDe (static_cast<float> (e.x)));
    proc.appliquerCoupes (index, coupes);
}

//==============================================================================
VuePool::Colonnes VuePool::colonnes (int largeur)
{
    // 0 ecoute, 1 onde, 2 nom, 3 tag, 4 type, 5 poids, 6 enveloppe, 7 pitch, 8 mode, 9 coupure, 10 reso,
    // 11 attaque, 12 corps, 13 quantite, 14 duree, 15 volume, 16 exclu, 17 coupes, 18 retirer.
    static constexpr int fixes[19] = { 22, 64, 0, 78, 84, 46, 124, 46, 28, 46, 46, 46, 46, 46, 46, 46, 22, 22, 22 };
    static constexpr bool groupe[19] = { false, false, false, true, false, true, true, true, true, false, false, true, false, true, false, true, true, false, false };
    constexpr int ecart = 6, ecartGroupe = 18;
    int somme = 8;
    for (int i = 0; i < 19; ++i)
        somme += fixes[i] + (i > 0 ? (groupe[i] ? ecartGroupe : ecart) : 0);
    const int nomLarge = std::max (90, largeur - somme - 4);
    Colonnes col;
    int x = 8;
    for (int i = 0; i < 19; ++i)
    {
        if (i > 0)
            x += groupe[i] ? ecartGroupe : ecart;
        const int w = i == 2 ? nomLarge : fixes[i];
        col.c[i] = { x, x + w };
        x += w;
    }
    return col;
}

VuePool::VuePool (PluginProcessor& p, Selection& s) : proc (p), selection (s), onde (p, s)
{
    defilement.setViewedComponent (&liste, false);
    defilement.setScrollBarsShown (true, false);
    defilement.setScrollBarThickness (6);
    addAndMakeVisible (defilement);
    addChildComponent (onde);
    onde.fermer.onClick = [this] { onde.setVisible (false); };
    ajouter.setTooltip (u8 ("Ajouter des fichiers WAV, AIFF, FLAC ou MP3 (ou les glisser sur le tableau)."));
    ajouter.onClick = [this] {
        choix = std::make_unique<juce::FileChooser> (u8 ("Ajouter des sons"), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::canSelectMultipleItems,
                            [this] (const juce::FileChooser& fc) {
                                juce::StringArray chemins;
                                for (const auto& f : fc.getResults())
                                    chemins.add (f.getFullPathName());
                                if (! chemins.isEmpty())
                                    filesDropped (chemins, 0, 0);
                            });
    };
    vider.setTooltip (u8 ("Retirer tous les sons du pool."));
    vider.onClick = [this] {
        proc.viderPool();
        selection.son = -1;
        selection.prevenir();
    };
    usine.setTooltip (u8 ("Remettre le kit d'usine (18 sons) dans le pool."));
    usine.onClick = [this] { proc.ajouterKitUsine(); };
    addAndMakeVisible (ajouter);
    addAndMakeVisible (vider);
    addAndMakeVisible (usine);
    selection.ecouteurs.push_back ([this] {
        for (auto& l : lignes)
            l->repaint();
        onde.rafraichir();
    });
    reconstruire();
}

VuePool::~VuePool() = default;

void VuePool::reconstruire()
{
    lignes.clear();
    for (int i = 0; i < proc.pool().nb(); ++i)
    {
        lignes.push_back (std::make_unique<LigneSon> (proc, selection, *this, i));
        liste.addAndMakeVisible (*lignes.back());
    }
    liste.sendLookAndFeelChange(); // les zones de texte des nouvelles lignes reprennent l'habillage (docs/PIEGES.md)
    resized();
}

void VuePool::rafraichir()
{
    const bool memeForme = static_cast<int> (lignes.size()) == proc.pool().nb();
    if (memeForme)
        for (auto& l : lignes)
            l->mettreAJour();
    else
        reconstruire();
    if (onde.isVisible())
    {
        onde.rafraichir();
        if (selection.son < 0 || selection.son >= proc.pool().nb() || proc.pool().son (selection.son).genre != Genre::boucle)
            onde.setVisible (false);
    }
    repaint();
}

void VuePool::ouvrirOnde (int index)
{
    selection.choisirSon (index);
    onde.rafraichir();
    onde.setVisible (true);
    onde.toFront (false);
}

void VuePool::montrerSon (int index)
{
    if (index < 0 || index >= static_cast<int> (lignes.size()))
        return;
    const auto r = lignes[static_cast<size_t> (index)]->getBounds();
    const int y = defilement.getViewPositionY(), h = defilement.getViewHeight();
    if (r.getY() < y)
        defilement.setViewPosition (0, r.getY());
    else if (r.getBottom() > y + h)
        defilement.setViewPosition (0, r.getBottom() - h);
}

void VuePool::paint (juce::Graphics& g)
{
    auto inner = pf::look::drawPanel (g, getLocalBounds(), "Sons");
    const auto& pool = proc.pool();
    g.setColour (c::dim);
    g.setFont (pf::look::body (11.0f));
    const auto info = juce::String (pool.nb()) + " / 64 sons  ·  " + juce::String (pool.secondesTotal(), 1).replace (".", ",")
                      + " / 60 s  " + u8 ("·  glisse des WAV, AIFF, FLAC, MP3 sur le tableau");
    g.drawText (info, getLocalBounds().reduced (pf::look::metrics::gap).removeFromTop (14).withTrimmedLeft (52), juce::Justification::centredLeft);
    g.drawText (legende, getLocalBounds().reduced (pf::look::metrics::gap).removeFromTop (14).withTrimmedRight (250),
                juce::Justification::centredRight);

    // En-tete des colonnes, sur les groupes de reglages.
    const auto col = colonnes (liste.getWidth());
    const int x0 = defilement.getX(), y = defilement.getY() - 28;
    auto titre = [&] (int de, int a, const char* t) {
        auto zone = juce::Rectangle<int> (x0 + col.c[de].getStart(), y, col.c[a].getEnd() - col.c[de].getStart(), 12);
        if (a == de)
            zone = zone.expanded (14, 0);
        g.setColour (c::accent.withAlpha (0.75f));
        g.setFont (pf::look::caps (8.0f));
        g.drawText (pf::look::upper (u8 (t)), zone, de == 1 ? juce::Justification::centredLeft : juce::Justification::centred, false);
        if (a > de)
        {
            g.setColour (c::line);
            g.fillRect (zone.getX(), zone.getBottom() + 1, zone.getWidth(), 1);
        }
    };
    titre (1, 2, "Son");
    titre (3, 3, "Tag");
    titre (4, 4, "Type");
    titre (5, 5, "Poids");
    titre (6, 6, "Enveloppe");
    titre (7, 7, "Pitch");
    titre (8, 10, "Filtre");
    titre (11, 12, "Transient");
    titre (13, 14, "Env. de pitch");
    titre (15, 15, "Volume");
    titre (16, 16, "Exclu");
    // Sous-titres des colonnes groupees.
    g.setColour (c::dim);
    g.setFont (pf::look::caps (7.5f));
    const std::pair<int, const char*> sous[] = { { 8, "Mode" }, { 9, "Coupure" }, { 10, "Réso" }, { 11, "Attaque" }, { 12, "Corps" }, { 13, "Quantité" }, { 14, "Durée" } };
    for (const auto& [k, t] : sous)
        g.drawText (pf::look::upper (u8 (t)), juce::Rectangle<int> (x0 + col.c[k].getStart() - 8, y + 15, col.c[k].getLength() + 16, 10), juce::Justification::centred, false);
    juce::ignoreUnused (inner);
    if (pool.nb() == 0)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Pool vide : glisse des sons ici, ou remets le kit d'usine."), defilement.getBounds(), juce::Justification::centred);
    }
    if (survol)
    {
        g.setColour (c::accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), pf::look::metrics::corner, pf::look::metrics::stroke);
    }
}

void VuePool::resized()
{
    auto inner = getLocalBounds().reduced (pf::look::metrics::gap);
    auto haut = inner.removeFromTop (18);
    usine.setBounds (haut.removeFromRight (84).withHeight (18));
    haut.removeFromRight (6);
    vider.setBounds (haut.removeFromRight (60).withHeight (18));
    haut.removeFromRight (6);
    ajouter.setBounds (haut.removeFromRight (76).withHeight (18));
    inner.removeFromTop (32); // en-tete des colonnes
    defilement.setBounds (inner);
    onde.setBounds (getLocalBounds().reduced (4).withTrimmedTop (22));
    const int hLigne = 40;
    const int largeur = inner.getWidth() - 8;
    liste.setSize (largeur, std::max (inner.getHeight(), hLigne * static_cast<int> (lignes.size())));
    for (size_t i = 0; i < lignes.size(); ++i)
        lignes[i]->setBounds (0, static_cast<int> (i) * hLigne, largeur, hLigne - 3);
}

bool VuePool::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3"))
            return true;
    return false;
}

void VuePool::filesDropped (const juce::StringArray& files, int, int)
{
    survol = false;
    juce::StringArray sons;
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3"))
            sons.add (f);
    const auto erreur = proc.ajouterFichiers (sons);
    if (message)
        message (erreur.isEmpty() ? juce::String (sons.size()) + u8 (" fichier(s) ajouté(s) au pool, analysés et tagués.") : erreur);
    rafraichir();
}
} // namespace pf::ui
