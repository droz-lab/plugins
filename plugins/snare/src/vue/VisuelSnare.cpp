#include "vue/VisuelSnare.h"

#include "moteur/Moteur.h"

#include <map>

namespace snare::vue
{
using namespace droz::ui;

Enveloppe VisuelSnare::pressePapier;
int VisuelSnare::pressePapierType = -1;

namespace
{
constexpr float hRegle = 18.0f, hEtiquettes = 18.0f;
const juce::String aideSon = fr ("Forme d'onde du coup (master compris) et trait de chaque layer.\n"
                                 "Bandeau du haut (la règle) : glisser à gauche / à droite = se déplacer, en haut / en bas = zoomer. "
                                 "Double-clic : tout voir. Molette : zoom.\n"
                                 "Ctrl + Maj + glisser : fait défiler le contenu du sample choisi.\n"
                                 "Layer choisi : glisser le corps = le décaler, les bords = le raccourcir, les points du haut = ses fondus "
                                 "(ils ne se croisent jamais), les coins du bas = le bord en gardant le haut du fondu. Glisser la pente "
                                 "d'un fondu vers le haut ou le bas = sa courbe ; clic droit dessus = droite.\n"
                                 "Parts : glisser une frontière de côté (la déplacer) ou en haut / en bas (épaisseur du fondu), ou le bord d'un fondu. Clic droit sur un fondu : sa courbe.\n"
                                 "Déposer un fichier sur une zone : il va dans le premier layer vide de ce rôle.");
const juce::String aideEnv = fr ("Enveloppe du layer choisi.\n"
                                 "Double-clic : ajouter un point. Glisser un point : le déplacer (avec tous les points choisis). "
                                 "Clic droit : le supprimer.\n"
                                 "Glisser dans le vide : choisir des points au rectangle (Maj : en ajouter). Suppr : retirer les points choisis.\n"
                                 "Glisser un segment vers le haut ou le bas : sa courbure ; clic droit sur un segment courbe : droit.\n"
                                 "Touche B : crayon, dessinez la courbe à main levée.\n"
                                 "Bandeau du haut : glisser = se déplacer et zoomer ; double-clic = tout voir. Molette : zoom.");
} // namespace

VisuelSnare::VisuelSnare (Contexte& c) : ctx (c)
{
    setTooltip (aideSon);
}

void VisuelSnare::setOnglet (int o)
{
    mode = std::clamp (o, 0, 4);
    choisi = -1;
    setTooltip (mode == son ? aideSon : aideEnv);
    repaint();
}

//==============================================================================
juce::Rectangle<float> VisuelSnare::zoneCourbe() const
{
    auto a = getLocalBounds().toFloat().reduced (1.0f);
    a.removeFromTop (hRegle + hEtiquettes);
    a.removeFromBottom (4.0f);
    return a.reduced (6.0f, 4.0f);
}

juce::Rectangle<float> VisuelSnare::zoneRegle() const
{
    return getLocalBounds().toFloat().reduced (1.0f).removeFromTop (hRegle);
}

juce::Rectangle<float> VisuelSnare::zoneEtiquettes() const
{
    return getLocalBounds().toFloat().reduced (1.0f).withTrimmedTop (hRegle).removeFromTop (hEtiquettes).reduced (6.0f, 0.0f);
}

juce::Rectangle<float> VisuelSnare::zoneLecture() const
{
    return zoneEtiquettes().removeFromRight (220.0f);
}

//==============================================================================
VisuelSnare::Etendue VisuelSnare::etendueLayer (int k) const
{
    Etendue e;
    if (k < 0 || k >= nbSamples)
        return e;
    const auto& u = ctx.m.etat().l[k];
    if (u.ech == nullptr)
        return e;
    const auto pre = prefixe (k);
    const double rate = std::pow (2.0, (ctx.m.param (pre + "pitch") + ctx.m.param ("pitch_master")) / 12.0);
    e.debut = ctx.m.param ("prt_on") > 0.5f ? ctx.m.param (pre + "decal") : 0.0f; // hors Parts : cale a gauche
    float longueur = u.duree;
    if (longueur <= 0.0f)
        longueur = (float) (std::max (0, u.ech->taille() - u.ech->transitoire - u.defil) / u.ech->sr * 1000.0 / rate);
    e.fin = e.debut + std::max (1.0f, longueur);
    e.fadeIn = ctx.m.param (pre + "fin");
    e.fadeOut = ctx.m.param (pre + "fout");
    e.ok = true;
    return e;
}

bool VisuelSnare::fondusPropres (int k) const
{
    if (k < 0 || k >= nbSamples)
        return false;
    return ! (ctx.m.param ("prt_on") > 0.5f && static_cast<int> (std::lround (ctx.m.param (prefixe (k) + "role"))) != 0);
}

Role VisuelSnare::zoneEn (float t) const
{
    const auto p = ctx.m.lireParams();
    float b[2], x[2];
    Moteur::zonesEffectives (p, b, x);
    return t < b[0] ? Role::attaque : (t < b[1] ? Role::corps : Role::queue);
}

//==============================================================================
void VisuelSnare::draw (juce::Graphics& g, juce::Rectangle<float>, double)
{
    auto r = ctx.m.apercu();
    if (r != nullptr)
    {
        dernier = r;
        vue.tMax = (float) (r->sr > 0.0 ? r->mix.size() / r->sr * 1000.0 : 1000.0);
        if (vue.tMax < 50.0f)
            vue.tMax = 1000.0f;
    }
    const auto a = zoneCourbe();

    // regle des temps, en haut : c'est aussi le bandeau qui sert a naviguer (glisser = deplacer, zoomer)
    {
        auto regle = zoneRegle();
        const bool actif = geste_ == Geste::nav || regle.contains (souris);
        g.setColour (actif ? colours::line.withAlpha (0.6f) : colours::line.withAlpha (0.3f));
        g.fillRect (regle);
        g.setColour (colours::line);
        g.fillRect (regle.removeFromBottom (1.0f));
        g.setFont (body (10.0f));
        auto repere = [&] (float t) {
            const float x = vue.x (t, a);
            g.setColour (colours::line);
            g.fillRect (x, a.getY(), 1.0f, a.getHeight());
            g.setColour (colours::dim);
            g.drawText (juce::String (t < 10.0f && t != std::round (t) ? t : std::round (t), t < 10.0f && t != std::round (t) ? 1 : 0)
                            + (t == 0.0f ? " ms" : ""),
                        juce::Rectangle<float> (x + 3.0f, regle.getY() + 1.0f, 60.0f, hRegle - 2.0f), juce::Justification::centredLeft, false);
        };
        if (vue.log)
        {
            // axe logarithmique : 0, 0,5, 1, 2, 5, 10, 20, 50 ms..., en sautant ceux qui se touchent
            float dernierX = -1.0e9f;
            for (float t : { 0.0f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
            {
                if (t < vue.t0 || t > vue.t1)
                    continue;
                const float x = vue.x (t, a);
                if (x - dernierX < 34.0f || x > a.getRight() - 30.0f)
                    continue;
                repere (t);
                dernierX = x;
            }
        }
        else
        {
            const float pas = pasRegle (vue.t1 - vue.t0);
            for (float t = std::ceil (vue.t0 / pas) * pas; t <= vue.t1; t += pas)
            {
                if (vue.x (t, a) > a.getRight() - 30.0f)
                    break;
                repere (t);
            }
        }
        g.setColour (colours::dim);
        g.setFont (caps (8.0f));
        g.drawText (vue.log ? "LOG" : "LIN", zoneRegle().reduced (6.0f, 0.0f), juce::Justification::centredRight, false);
    }

    if (mode == son)
        dessinerSon (g, a, r.get());
    else
        dessinerEnveloppe (g, a, r.get());

    // tete de lecture : chaque coup joue
    const double pos = ctx.m.hote().positionCoup();
    if (pos >= 0.0)
    {
        const float t = (float) (pos * 1000.0);
        if (t >= vue.t0 && t <= vue.t1)
        {
            g.setColour (colours::accent);
            g.fillRect (vue.x (t, a) - 1.0f, a.getY() - 4.0f, 2.0f, a.getHeight() + 8.0f);
        }
    }
}

void VisuelSnare::dessinerSon (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu* r)
{
    const auto p = ctx.m.lireParams();
    if (p.parts)
        dessinerParts (g, a);

    // ligne du zero
    g.setColour (colours::line);
    g.fillRect (a.getX(), a.getCentreY(), a.getWidth(), 1.0f);

    if (r != nullptr && ! r->mix.empty())
    {
        dessinerTraces (g, a, *r, false);
        if (r->crete > 0.966f)
        {
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText (fr ("Crête au plafond : le limiteur de sécurité travaille"), a.reduced (6.0f), juce::Justification::bottomLeft);
        }
    }
    else if (r == nullptr || r->mix.empty())
    {
        g.setColour (colours::dim);
        g.setFont (body (13.0f));
        g.drawText (fr ("Déposez un sample ici, ou choisissez-en un dans la Bibliothèque."), a, juce::Justification::centred);
    }

    // layer choisi : son cadre, ses fondus, ses poignees
    if (ctx.layer < nbSamples)
        dessinerLibre (g, a);

    // lecture du defilement
    if (ctx.layer < nbSamples)
        if (const auto& u = ctx.m.etat().l[ctx.layer]; u.ech != nullptr)
        {
            const float ms = (float) (u.defil / u.ech->sr * 1000.0);
            g.setColour (geste_ == Geste::defil ? colours::accent : colours::dim);
            g.setFont (body (11.0f));
            juce::String t = nomLayer (ctx.layer) + fr (" défilement ") + (ms >= 0.0f ? "+" : "") + juce::String (ms, 2) + " ms";
            if (u.alignMs != 0.0f || u.alignInverse)
                t << fr ("  · aligné ") << juce::String (u.alignMs, 2) << " ms" << (u.alignInverse ? fr (" Ø") : juce::String());
            g.drawText (t, zoneLecture(), juce::Justification::centredRight, true);
        }
}

void VisuelSnare::dessinerTraces (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu& r, bool attenue)
{
    const float f = attenue ? 0.55f : 1.0f;
    // la somme : matiere blanche, discrete, avec son detail
    if (! ctx.sommeCachee)
    {
        g.setColour (colours::text.withAlpha (0.16f * f));
        g.fillPath (formeOnde (r.mix, r.sr, vue, a));
    }
    // les autres layers : contour seul ; le layer survole (tuile) ressort ; le layer choisi en dernier, rempli
    auto trace = [&] (int k, bool sel) {
        if (r.traces[k].empty() || ! ctx.traceVisible (k))
            return;
        const auto c = contourOnde (r.traces[k], r.sr, vue, a);
        const bool vu = ctx.survol == k;
        if (sel || vu)
        {
            g.setColour (couleurLayer (k).withAlpha ((sel ? 0.22f : 0.14f) * f));
            g.fillPath (c);
        }
        g.setColour (couleurLayer (k).withAlpha ((sel || vu ? 1.0f : 0.6f) * f));
        g.strokePath (c, juce::PathStrokeType (sel ? 1.8f : (vu ? 1.6f : 1.0f), juce::PathStrokeType::curved));
    };
    for (int k = 0; k < nbLayers; ++k)
        if (k != ctx.layer)
            trace (k, false);
    trace (ctx.layer, true);
}

void VisuelSnare::dessinerParts (juce::Graphics& g, juce::Rectangle<float> a)
{
    const auto p = ctx.m.lireParams();
    float b[2], x[2];
    Moteur::zonesEffectives (p, b, x);
    float rho[2] { 1.0f, 1.0f };
    // ressemblance mesuree au dernier apercu : on la redemande au moteur sur le modele courant
    {
        auto m = ctx.m.construire();
        if (p.autoCourbe[0] || p.autoCourbe[1])
            Moteur::mesurerRho (p, m, dernier != nullptr ? dernier->sr : 48000.0);
        rho[0] = m.rho[0];
        rho[1] = m.rho[1];
    }

    // fondus croises : bande grise, courbes d'entree et de sortie
    for (int i = 0; i < 2; ++i)
    {
        const float xa = vue.x (b[i] - x[i] * 0.5f, a), xb = vue.x (b[i] + x[i] * 0.5f, a);
        g.setColour (colours::line.withAlpha (0.45f));
        g.fillRect (juce::Rectangle<float> (xa, a.getY(), std::max (1.0f, xb - xa), a.getHeight()));
    }
    // gain de chaque partie dans le temps (trait fin, gris)
    const Role roles[3] { Role::attaque, Role::corps, Role::queue };
    for (auto role : roles)
    {
        // trace seulement la ou la partie joue (gain > 0)
        juce::Path c;
        bool ouvert = false;
        for (int px = 0; px <= (int) a.getWidth(); px += 2)
        {
            const float t = vue.t (a.getX() + (float) px, a);
            const float gz = Moteur::gainZone (role, t, p, rho);
            const float y = a.getY() + (1.0f - gz) * a.getHeight() * 0.25f;
            if (gz <= 0.001f)
            {
                if (ouvert)
                    c.lineTo (a.getX() + (float) px, y);
                ouvert = false;
                continue;
            }
            if (! ouvert)
                c.startNewSubPath (a.getX() + (float) px, y);
            else
                c.lineTo (a.getX() + (float) px, y);
            ouvert = true;
        }
        g.setColour (colours::dim.withAlpha (0.7f));
        g.strokePath (c, juce::PathStrokeType (1.0f));
    }
    // frontieres
    for (int i = 0; i < 2; ++i)
    {
        const bool actif = (geste_ == Geste::frontiere || geste_ == Geste::fondu) && gesteIndex == i;
        g.setColour (actif ? colours::accent : colours::dim);
        g.fillRect (vue.x (b[i], a) - 0.5f, a.getY() - 2.0f, actif ? 2.0f : 1.0f, a.getHeight() + 4.0f);
    }
    // etiquettes des parties, avec leur de (hasard) et leur cadenas (verrou)
    const auto et = zoneEtiquettes();
    const float bornes[4] { vue.t0, b[0], b[1], vue.t1 };
    g.setFont (caps (9.0f));
    for (int i = 0; i < 3; ++i)
    {
        rectDe[i] = rectVerrou[i] = {};
        const float xa = std::max (et.getX(), vue.x (bornes[i], a)), xb = std::min (et.getRight() - 220.0f, vue.x (bornes[i + 1], a));
        if (xb - xa < 40.0f)
            continue;
        const bool verrou = ctx.m.etat().verrouPartie[i];
        // zone etroite : le de et le cadenas seuls (le titre revient en zoomant)
        const auto titre = xb - xa >= 100.0f ? upper (nomRole (roles[i])) : juce::String();
        g.setColour (colours::dim);
        g.drawText (titre, juce::Rectangle<float> (xa + 4.0f, et.getY(), xb - xa - 4.0f, et.getHeight()), juce::Justification::centredLeft, true);
        const float xi = xa + (titre.isEmpty() ? 4.0f : 10.0f + (float) juce::GlyphArrangement::getStringWidthInt (caps (9.0f), titre));
        rectDe[i] = juce::Rectangle<float> (xi, et.getY() + 1.0f, 16.0f, 16.0f);
        rectVerrou[i] = rectDe[i].translated (18.0f, 0.0f);
        Icone::dessiner (g, Icone::Forme::de, rectDe[i], false, rectDe[i].contains (souris));
        Icone::dessiner (g, Icone::Forme::cadenas, rectVerrou[i], verrou, rectVerrou[i].contains (souris));
    }
}

void VisuelSnare::dessinerLibre (juce::Graphics& g, juce::Rectangle<float> a)
{
    const auto e = etendueLayer (ctx.layer);
    if (! e.ok)
        return;
    const float xa = vue.x (e.debut, a), xb = vue.x (e.fin, a);
    const auto c = couleurLayer (ctx.layer);
    g.setColour (c.withAlpha (0.8f));
    g.drawRect (juce::Rectangle<float> (xa, a.getY(), std::max (2.0f, xb - xa), a.getHeight()), 1.0f);
    if (! fondusPropres (ctx.layer))
        return; // Parts : ce sont les fondus croises qui se reglent
    // fondus : du coin du bas au point du haut, avec leur courbe
    const auto pre = prefixe (ctx.layer);
    const float cin = ctx.m.param (pre + "cin") * 0.01f, cout = ctx.m.param (pre + "cout") * 0.01f;
    const float tIn = e.debut + e.fadeIn, tOut = e.fin - e.fadeOut;
    auto pente = [&] (float t0, float t1, float courbe, bool entree, bool chaud) {
        juce::Path f;
        const int n = 48;
        for (int i = 0; i <= n; ++i)
        {
            const float u = (float) i / (float) n;
            const float t = t0 + u * (t1 - t0);
            const float gn = entree ? formeSegment (u, courbe) : formeSegment (1.0f - u, courbe);
            const juce::Point<float> q (vue.x (t, a), a.getBottom() - gn * a.getHeight());
            if (i == 0)
                f.startNewSubPath (q);
            else
                f.lineTo (q);
        }
        g.setColour (chaud ? colours::accent : c);
        g.strokePath (f, juce::PathStrokeType (chaud ? metrics::stroke : 1.2f));
    };
    const bool chaudIn = geste_ == Geste::courbeIn || (geste_ == Geste::aucun && survolSeg == 1000);
    const bool chaudOut = geste_ == Geste::courbeOut || (geste_ == Geste::aucun && survolSeg == 1001);
    if (e.fadeIn > 0.0f)
        pente (e.debut, tIn, cin, true, chaudIn);
    g.setColour (c);
    g.fillRect (vue.x (tIn, a), a.getY(), std::max (0.0f, vue.x (tOut, a) - vue.x (tIn, a)), 1.2f);
    if (e.fadeOut > 0.0f)
        pente (tOut, e.fin, cout, false, chaudOut);
    // poignees : points du haut (fondus), coins du bas (bord en gardant le haut du fondu), bord droit
    g.setColour (c);
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ vue.x (tIn, a), a.getY() + 3.5f }));
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ vue.x (tOut, a), a.getY() + 3.5f }));
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ xa + 3.5f, a.getBottom() - 3.5f }));
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ xb - 3.5f, a.getBottom() - 3.5f }));
    g.fillRect (juce::Rectangle<float> (xb - 1.5f, a.getCentreY() - 12.0f, 3.0f, 24.0f));
}

//==============================================================================
// Enveloppes
const Enveloppe& VisuelSnare::env() const
{
    if (mode == master)
        return ctx.m.etat().envMaster;
    return ctx.m.etat().l[ctx.layer].env[std::clamp (mode - 1, 0, 2)];
}

VisuelSnare::Axe VisuelSnare::axe() const
{
    if (estVolume())
        return { 0.0f, 1.0f, false };
    if (mode == filtre)
        return { -1.0f, 1.0f, false };
    if (ctx.layer == idxSynth)
        return { 20.0f, 2000.0f, logPitch };
    return { -24.0f, 24.0f, false }; // samples : +/- 24 demi-tons, +24 tout en haut
}

float VisuelSnare::uDe (float v) const
{
    const auto x = axe();
    const float u = x.log ? std::log (std::max (v, x.lo) / x.lo) / std::log (x.hi / x.lo) : (v - x.lo) / (x.hi - x.lo);
    return std::clamp (u, 0.0f, 1.0f);
}

float VisuelSnare::vDeU (float u) const
{
    const auto x = axe();
    u = std::clamp (u, 0.0f, 1.0f);
    return x.log ? x.lo * std::pow (x.hi / x.lo, u) : x.lo + u * (x.hi - x.lo);
}

float VisuelSnare::yDe (float v, juce::Rectangle<float> a) const { return a.getBottom() - uDe (v) * a.getHeight(); }

float VisuelSnare::vDe (float y, juce::Rectangle<float> a) const { return vDeU ((a.getBottom() - y) / a.getHeight()); }

float VisuelSnare::arrondir (float v) const
{
    if (! aimant || mode != pitch)
        return v;
    if (ctx.layer == idxSynth)
    {
        const float n = std::round (12.0f * std::log2 (std::max (v, 1.0f) / 440.0f));
        return 440.0f * std::pow (2.0f, n / 12.0f);
    }
    return std::round (v);
}

juce::String VisuelSnare::texteValeur (float v) const
{
    if (estVolume())
        return v <= 0.001f ? fr ("silence") : juce::String (20.0f * std::log10 (v), 1) + " dB";
    if (mode == pitch)
    {
        if (ctx.layer == idxSynth)
            return texteHz (v) + "  " + nomNote (v);
        return (v >= 0.0f ? "+" : "") + juce::String (v, std::abs (v - std::round (v)) < 0.005f ? 0 : 2) + " st";
    }
    // filtre : position finale (potard + enveloppe)
    const float x = std::clamp (ctx.m.param (prefixe (ctx.layer) + "filtre") / 100.0f + v, -1.0f, 1.0f);
    if (std::abs (x) < 0.01f)
        return fr ("transparent");
    if (x < 0.0f)
        return fr ("passe-bas ") + texteHz (20000.0f * std::pow (40.0f / 20000.0f, -x));
    return fr ("passe-haut ") + texteHz (10.0f * std::pow (12000.0f / 10.0f, x));
}

int VisuelSnare::pointSous (juce::Point<float> p) const
{
    const auto a = zoneCourbe();
    const auto& e = env();
    for (int i = e.n - 1; i >= 0; --i)
        if (juce::Point<float> (vue.x (e.p[i].t, a), yDe (e.p[i].v, a)).getDistanceFrom (p) < 8.0f)
            return i;
    return -1;
}

int VisuelSnare::segmentSous (juce::Point<float> p) const
{
    const auto a = zoneCourbe();
    const auto& e = env();
    const float t = vue.t (p.x, a);
    for (int i = 0; i + 1 < e.n; ++i)
        if (t > e.p[i].t && t < e.p[i + 1].t && std::abs (yDe (e.valeur (t), a) - p.y) < 10.0f)
            return i;
    return -1;
}

void VisuelSnare::modifierEnv (const std::function<void (Enveloppe&)>& f)
{
    const int k = ctx.layer, type = std::clamp (mode - 1, 0, 2);
    const bool m = mode == master;
    ctx.m.modifier ([&] (EtatUi& x) { f (m ? x.envMaster : x.l[k].env[type]); });
    aChange = true;
}

void VisuelSnare::dessinerEnveloppe (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu* r)
{
    struct TraitCrayon
    {
        // le trait en cours, dessine par-dessus tout a la fin de la fonction
        VisuelSnare& v;
        juce::Graphics& g;
        juce::Rectangle<float> a;
        ~TraitCrayon()
        {
            if (v.crayon)
            {
                g.setColour (colours::accent);
                g.setFont (caps (9.0f));
                g.drawText (fr ("CRAYON (B) : DESSINEZ LA COURBE"), a.reduced (6.0f, 4.0f), juce::Justification::bottomRight);
            }
            if (v.geste_ != Geste::crayonTrait || v.trait.size() < 2)
                return;
            juce::Path p;
            p.startNewSubPath (v.vue.x (v.trait[0].x, a), v.yDe (v.trait[0].y, a));
            for (size_t i = 1; i < v.trait.size(); ++i)
                p.lineTo (v.vue.x (v.trait[i].x, a), v.yDe (v.trait[i].y, a));
            g.setColour (colours::accent);
            g.strokePath (p, juce::PathStrokeType (metrics::stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    } traitCrayon { *this, g, a };
    // les memes formes d'onde que dans Son, attenuees : la courbe passe devant
    if (r != nullptr && ! r->mix.empty())
        dessinerTraces (g, a, *r, true);

    // reperes de valeur
    const auto x = axe();
    g.setFont (body (10.0f));
    auto repere = [&] (float v, const juce::String& t) {
        const float y = yDe (v, a);
        g.setColour (colours::line);
        g.fillRect (a.getX(), y, a.getWidth(), 1.0f);
        g.setColour (colours::dim);
        // trop pres du titre en haut : l'etiquette passe sous la ligne
        const float ye = y - 13.0f < a.getY() + 16.0f ? y + 2.0f : y - 13.0f;
        g.drawText (t, juce::Rectangle<float> (a.getX() + 2.0f, ye, 120.0f, 12.0f), juce::Justification::centredLeft);
    };
    if (estVolume())
        for (float db : { 0.0f, -6.0f, -12.0f, -24.0f })
            repere (std::pow (10.0f, db / 20.0f), juce::String ((int) db) + " dB");
    else if (mode == filtre)
    {
        repere (0.0f, fr ("potard"));
        repere (-0.5f, fr ("plus sourd"));
        repere (0.5f, fr ("plus fin"));
    }
    else if (ctx.layer == idxSynth)
        for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f })
            repere (hz, texteHz (hz));
    else
        for (float st : { -24.0f, -12.0f, 0.0f, 12.0f, 24.0f })
            repere (st, (st > 0 ? "+" : "") + juce::String ((int) st) + " st");
    juce::ignoreUnused (x);

    const auto& e = env();
    const auto& u = ctx.m.etat().l[ctx.layer];
    const auto c = couleurLayer (ctx.layer);
    if (e.n == 0)
        return;

    // la courbe
    juce::Path courbe;
    int seg = 0;
    for (int px = 0; px <= (int) a.getWidth(); ++px)
    {
        const float t = vue.t (a.getX() + (float) px, a);
        const float y = yDe (e.valeur (t, seg), a);
        if (px == 0)
            courbe.startNewSubPath (a.getX(), y);
        else
            courbe.lineTo (a.getX() + (float) px, y);
    }
    g.setColour (c);
    g.strokePath (courbe, juce::PathStrokeType (metrics::stroke));

    // segment survole (ou en train d'etre courbe) : il s'eclaire et pulse, on voit ce qui va se courber
    const int segVu = geste_ == Geste::courbe ? gesteIndex : (geste_ == Geste::aucun ? survolSeg : -1);
    if (segVu >= 0 && segVu + 1 < e.n)
    {
        juce::Path s;
        const float xa = std::max (a.getX(), vue.x (e.p[segVu].t, a)), xb = std::min (a.getRight(), vue.x (e.p[segVu + 1].t, a));
        for (float px = xa; px <= xb; px += 1.0f)
        {
            const float y = yDe (e.valeur (vue.t (px, a)), a);
            if (px == xa)
                s.startNewSubPath (px, y);
            else
                s.lineTo (px, y);
        }
        const float pouls = geste_ == Geste::courbe ? 1.0f : 0.55f + 0.45f * std::sin ((float) juce::Time::getMillisecondCounterHiRes() * 0.008f);
        g.setColour (colours::accent.withAlpha (0.35f * pouls));
        g.strokePath (s, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colours::accent);
        g.strokePath (s, juce::PathStrokeType (metrics::stroke));
    }

    // verrou de phase (SYNTH, pitch)
    if (mode == pitch && ctx.layer == idxSynth)
    {
        const float tv = u.verrou >= 0 && u.verrou < e.n ? e.p[u.verrou].t : 0.0f;
        const float xv = vue.x (tv, a);
        g.setColour (colours::dim);
        for (float y = a.getY(); y < a.getBottom(); y += 6.0f)
            g.fillRect (xv, y, 1.0f, 3.0f);
        g.setFont (caps (9.0f));
        g.drawText ("PHASE " + juce::String (juce::roundToInt (ctx.m.param ("syn_phase"))) + fr ("°"),
                    juce::Rectangle<float> (xv + 4.0f, a.getY(), 100.0f, 12.0f), juce::Justification::centredLeft);
    }

    // les points
    for (int i = 0; i < e.n; ++i)
    {
        const juce::Point<float> q (vue.x (e.p[i].t, a), yDe (e.p[i].v, a));
        const bool sel = i == choisi || choisiPt (i), sur = i == survol;
        const float rr = sel || sur ? 5.0f : 4.0f;
        g.setColour (sel ? colours::accent : colours::text);
        if (e.p[i].suit && ctx.layer == idxSynth && mode == pitch)
            g.drawEllipse (q.x - rr - 2.0f, q.y - rr - 2.0f, 2.0f * rr + 4.0f, 2.0f * rr + 4.0f, 1.2f);
        g.fillEllipse (q.x - rr, q.y - rr, 2.0f * rr, 2.0f * rr);
    }

    // points ecrases pendant le deplacement : gris, a leur place ; ils reviennent si on recule
    if (geste_ == Geste::point && ecrases != 0)
        for (int j = 0; j < base.n && j < 32; ++j)
            if ((ecrases >> j & 1u) != 0)
            {
                const juce::Point<float> q (vue.x (base.p[j].t, a), yDe (base.p[j].v, a));
                g.setColour (colours::dim.withAlpha (0.6f));
                g.drawEllipse (q.x - 4.0f, q.y - 4.0f, 8.0f, 8.0f, 1.2f);
                g.drawLine (q.x - 3.0f, q.y - 3.0f, q.x + 3.0f, q.y + 3.0f, 1.0f);
            }

    // selection au rectangle
    if (geste_ == Geste::rectangle && ! cadre.isEmpty())
    {
        g.setColour (colours::accent.withAlpha (0.12f));
        g.fillRect (cadre);
        g.setColour (colours::accent);
        g.drawRect (cadre, 1.0f);
    }

    // valeur lue
    const int i = geste_ == Geste::point ? choisi : (survol >= 0 ? survol : choisi);
    if (i >= 0 && i < e.n)
    {
        const juce::Point<float> q (vue.x (e.p[i].t, a), yDe (e.p[i].v, a));
        const auto t = texteMs (e.p[i].t) + "   " + texteValeur (e.p[i].v);
        g.setFont (body (12.0f));
        const float w = (float) juce::GlyphArrangement::getStringWidthInt (body (12.0f), t) + 12.0f;
        auto bulle = juce::Rectangle<float> (q.x + 10.0f, q.y - 26.0f, w, 18.0f);
        if (bulle.getRight() > a.getRight())
            bulle.setX (q.x - 10.0f - w);
        if (bulle.getY() < a.getY())
            bulle.setY (q.y + 10.0f);
        g.setColour (colours::background);
        g.fillRoundedRectangle (bulle, metrics::corner);
        g.setColour (colours::text);
        g.drawText (t, bulle, juce::Justification::centred);
    }
    else if (geste_ == Geste::courbe && gesteIndex >= 0 && gesteIndex < e.n)
    {
        g.setColour (colours::text);
        g.setFont (body (12.0f));
        g.drawText (fr ("courbure ") + juce::String (juce::roundToInt (e.p[gesteIndex].courbe * 100.0f)) + " %",
                    zoneLecture(), juce::Justification::centredRight);
    }
    else if (const int nsel = juce::countNumberOfBits (selection); nsel > 1)
    {
        g.setColour (colours::dim);
        g.setFont (body (12.0f));
        g.drawText (juce::String (nsel) + fr (" points choisis · Suppr : les retirer"), zoneLecture(), juce::Justification::centredRight);
    }

    g.setColour (colours::dim);
    g.setFont (caps (9.0f));
    const char* titres[] { "", "VOLUME", "PITCH", "FILTRE", "MASTER ENV (TOUT LE COUP)" };
    g.drawText ((mode == master ? juce::String() : nomLayer (ctx.layer) + " · ") + titres[mode] + " · " + juce::String (e.n) + " / " + juce::String (maxPoints) + " POINTS",
                zoneEtiquettes(), juce::Justification::centredLeft);
}

//==============================================================================
// Outils de l'editeur
juce::StringArray VisuelSnare::nomsFormes() const
{
    if (estVolume())
        return { fr ("Plat"), fr ("Coup court"), fr ("Coup moyen"), fr ("Coup long"), fr ("Attaque douce") };
    if (mode == pitch)
        return ctx.layer == idxSynth ? juce::StringArray { fr ("Chute rapide (snare)"), fr ("Chute lente"), fr ("Tenu"), fr ("Montée") }
                                     : juce::StringArray { fr ("Plat"), fr ("Chute rapide"), fr ("Chute lente"), fr ("Montée") };
    return { fr ("Neutre"), fr ("Se ferme"), fr ("S'ouvre"), fr ("Claque puis s'assourdit") };
}

void VisuelSnare::appliquerForme (int f)
{
    if (mode == son)
        return;
    ctx.m.toucher();
    const bool synth = ctx.layer == idxSynth;
    modifierEnv ([&] (Enveloppe& e) {
        e.vider();
        if (estVolume())
        {
            switch (f)
            {
                case 1: e.ajouter (0, 1); e.ajouter (3, 1, 0.6f); e.ajouter (90, 0); break;
                case 2: e.ajouter (0, 1); e.ajouter (5, 1, 0.5f); e.ajouter (220, 0); break;
                case 3: e.ajouter (0, 1); e.ajouter (10, 0.9f, 0.4f); e.ajouter (600, 0); break;
                case 4: e.ajouter (0, 0, -0.3f); e.ajouter (6, 1, 0.5f); e.ajouter (250, 0); break;
                default: e.ajouter (0, 1); break;
            }
        }
        else if (mode == pitch)
        {
            if (synth)
                switch (f)
                {
                    case 1: e.ajouter (0, 330, 0.4f); e.ajouter (120, 160); e.ajouter (250, 150); break;
                    case 2: e.ajouter (0, 200); e.ajouter (250, 200); break;
                    case 3: e.ajouter (0, 160, -0.3f); e.ajouter (60, 220); e.ajouter (200, 220); break;
                    default: e.ajouter (0, 400, 0.6f); e.ajouter (35, 180); e.ajouter (180, 170); break;
                }
            else
                switch (f)
                {
                    case 1: e.ajouter (0, 7, 0.6f); e.ajouter (40, 0); break;
                    case 2: e.ajouter (0, 4, 0.2f); e.ajouter (200, -2); break;
                    case 3: e.ajouter (0, -3, -0.2f); e.ajouter (120, 2); break;
                    default: e.ajouter (0, 0); break;
                }
        }
        else
            switch (f)
            {
                case 1: e.ajouter (0, 0, 0.4f); e.ajouter (200, -0.6f); break;
                case 2: e.ajouter (0, -0.5f, -0.3f); e.ajouter (150, 0); break;
                case 3: e.ajouter (0, 0.3f, 0.5f); e.ajouter (20, 0, 0.3f); e.ajouter (250, -0.5f); break;
                default: e.ajouter (0, 0); break;
            }
    });
    ctx.m.valider();
    if (ctx.layer == idxSynth && mode == pitch)
        ctx.m.modifier ([] (EtatUi& x) { x.l[idxSynth].verrou = -1; }, true);
    choisi = -1;
    if (geste)
        geste();
}

void VisuelSnare::copier()
{
    pressePapier = env();
    pressePapierType = mode;
    ctx.m.dire (fr ("Enveloppe copiée"));
}

bool VisuelSnare::peutColler() const { return pressePapierType == mode && mode != son; }

void VisuelSnare::coller()
{
    if (! peutColler())
        return ctx.m.dire (fr ("Rien à coller : copiez d'abord une enveloppe du même type"));
    ctx.m.toucher();
    modifierEnv ([] (Enveloppe& e) { e = pressePapier; });
    ctx.m.valider();
    ctx.m.dire (fr ("Enveloppe collée"));
    if (geste)
        geste();
}

void VisuelSnare::debutEtirement()
{
    ctx.m.toucher();
    for (int i = 0; i < 3; ++i)
        etirementBase[i] = ctx.m.etat().l[ctx.layer].env[i];
    etirementMaster = ctx.m.etat().envMaster;
}

void VisuelSnare::etirer (float f)
{
    if (mode == son)
        return;
    const int k = ctx.layer, type = mode - 1;
    const bool tous = lier;
    if (mode == master)
    {
        ctx.m.modifier ([&] (EtatUi& x) {
            auto e = etirementMaster;
            for (int j = 0; j < e.n; ++j)
                e.p[j].t *= f;
            x.envMaster = e;
        });
        aChange = true;
        return;
    }
    ctx.m.modifier ([&] (EtatUi& x) {
        for (int i = 0; i < 3; ++i)
        {
            if (! tous && i != type)
                continue;
            auto e = etirementBase[i];
            for (int j = 0; j < e.n; ++j)
                e.p[j].t *= f;
            x.l[k].env[i] = e;
        }
    });
    aChange = true;
}

void VisuelSnare::finEtirement()
{
    ctx.m.valider();
    if (geste && aChange)
        geste();
    aChange = false;
}

void VisuelSnare::phaseIci()
{
    if (ctx.layer != idxSynth || mode != pitch)
        return;
    const int i = choisi;
    ctx.m.toucher();
    ctx.m.modifier ([i] (EtatUi& x) { x.l[idxSynth].verrou = i; }, true);
    ctx.m.dire (i < 0 ? fr ("Phase fixée au début du coup") : fr ("Phase fixée sur le point choisi"));
    if (geste)
        geste();
}

void VisuelSnare::suitLaNote()
{
    if (ctx.layer != idxSynth || mode != pitch || choisi < 0)
        return ctx.m.dire (fr ("Choisissez d'abord un point (clic) sur l'enveloppe de pitch de SYNTH"));
    const int i = choisi;
    ctx.m.toucher();
    modifierEnv ([i] (Enveloppe& e) {
        if (i < e.n)
            e.p[i].suit = ! e.p[i].suit;
    });
    ctx.m.valider();
}

juce::Point<float> VisuelSnare::positionPoint (int i) const
{
    const auto a = zoneCourbe();
    const auto& e = env();
    if (i < 0 || i >= e.n)
        return {};
    return { vue.x (e.p[i].t, a), yDe (e.p[i].v, a) };
}

void VisuelSnare::montrerTout()
{
    float fin = 0.0f;
    if (dernier != nullptr && ! dernier->mix.empty())
    {
        for (size_t i = dernier->mix.size(); i-- > 0;)
            if (std::abs (dernier->mix[i]) > 0.001f)
            {
                fin = (float) (i / dernier->sr * 1000.0);
                break;
            }
    }
    if (mode != son)
        fin = std::max (fin, env().duree());
    vue.t0 = 0.0f;
    vue.t1 = std::clamp (fin * 1.1f + 10.0f, 20.0f, vue.tMax);
    repaint();
}

//==============================================================================
// Souris
void VisuelSnare::debutParam (const juce::String& id)
{
    gesteParam = id;
    if (auto* p = ctx.m.apvts.getParameter (id))
        p->beginChangeGesture();
    valeurDepart = ctx.m.param (id);
}

void VisuelSnare::reglerParam (float v)
{
    if (auto* p = ctx.m.apvts.getParameter (gesteParam))
    {
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        aChange = true;
    }
}

void VisuelSnare::finParam()
{
    if (auto* p = ctx.m.apvts.getParameter (gesteParam))
        p->endChangeGesture();
    gesteParam = {};
}

VisuelSnare::Geste VisuelSnare::gesteSous (juce::Point<float> q, const juce::ModifierKeys& m, int& index) const
{
    const auto a = zoneCourbe();
    if (zoneRegle().contains (q))
        return Geste::nav;
    if (mode != son)
    {
        if ((index = pointSous (q)) >= 0)
            return Geste::point;
        if ((index = segmentSous (q)) >= 0)
            return Geste::courbe;
        return Geste::aucun;
    }
    if ((m.isCommandDown() || m.isCtrlDown()) && m.isShiftDown())
        return ctx.layer < nbSamples && ctx.m.etat().l[ctx.layer].ech != nullptr ? Geste::defil : Geste::aucun;

    // layer choisi : poignees des fondus et des bords (avant les frontieres des parties : on les voit par-dessus)
    if (ctx.layer < nbSamples && fondusPropres (ctx.layer))
    {
        const auto e = etendueLayer (ctx.layer);
        if (e.ok)
        {
            const float xa = vue.x (e.debut, a), xb = vue.x (e.fin, a);
            const float xi = vue.x (e.debut + e.fadeIn, a), xo = vue.x (e.fin - e.fadeOut, a);
            const bool haut = q.y < a.getY() + 12.0f, bas = q.y > a.getBottom() - 12.0f;
            if (haut && std::abs (q.x - xi) < 7.0f && (std::abs (q.x - xi) <= std::abs (q.x - xo)))
                return Geste::fadeIn;
            if (haut && std::abs (q.x - xo) < 7.0f)
                return Geste::fadeOut;
            if (bas && std::abs (q.x - (xa + 3.5f)) < 7.0f)
                return Geste::debut;
            if (bas && std::abs (q.x - (xb - 3.5f)) < 7.0f)
                return Geste::bord;
            // pentes des fondus : glisser = leur courbe
            auto surPente = [&] (float t0, float t1, bool entree, float courbe) {
                if (vue.x (t1, a) - vue.x (t0, a) < 6.0f || q.x < vue.x (t0, a) || q.x > vue.x (t1, a))
                    return false;
                const float u = (vue.t (q.x, a) - t0) / std::max (1.0e-3f, t1 - t0);
                const float gn = entree ? formeSegment (u, courbe) : formeSegment (1.0f - u, courbe);
                return std::abs (a.getBottom() - gn * a.getHeight() - q.y) < 10.0f;
            };
            const auto pre = prefixe (ctx.layer);
            if (surPente (e.debut, e.debut + e.fadeIn, true, ctx.m.param (pre + "cin") * 0.01f))
                return Geste::courbeIn;
            if (surPente (e.fin - e.fadeOut, e.fin, false, ctx.m.param (pre + "cout") * 0.01f))
                return Geste::courbeOut;
            if (std::abs (q.x - xb) < 5.0f)
                return Geste::finAvec; // bord droit : la fin bouge et le fondu de sortie la suit
        }
    }
    const auto p = ctx.m.lireParams();
    if (p.parts)
    {
        float b[2], x[2];
        Moteur::zonesEffectives (p, b, x);
        for (int i = 0; i < 2; ++i)
            if (std::abs (q.x - vue.x (b[i], a)) < 5.0f)
            {
                index = i;
                return Geste::frontiere;
            }
        for (int i = 0; i < 2; ++i)
            if (std::abs (q.x - vue.x (b[i] - x[i] * 0.5f, a)) < 4.0f || std::abs (q.x - vue.x (b[i] + x[i] * 0.5f, a)) < 4.0f)
            {
                index = i;
                return Geste::fondu;
            }
    }
    if (ctx.layer < nbSamples)
    {
        const auto e = etendueLayer (ctx.layer);
        if (e.ok && p.parts && q.x > vue.x (e.debut, a) && q.x < vue.x (e.fin, a))
            return Geste::deplacer;
    }
    return Geste::aucun;
}

void VisuelSnare::setLogTemps (bool oui)
{
    vue.log = oui;
    repaint();
}

bool VisuelSnare::supprimerSelection()
{
    if (mode == son || selection == 0)
        return false;
    const auto& e = env();
    if (juce::countNumberOfBits (selection) >= e.n)
    {
        ctx.m.dire (fr ("Une enveloppe garde au moins un point"));
        return true;
    }
    ctx.m.toucher();
    const auto sel = selection;
    modifierEnv ([sel] (Enveloppe& x) {
        int k = 0;
        for (int j = 0; j < x.n; ++j)
            if ((sel >> j & 1u) == 0)
                x.p[k++] = x.p[j];
        x.n = k;
    });
    if (ctx.layer == idxSynth && mode == pitch)
        ctx.m.modifier ([] (EtatUi& x) { x.l[idxSynth].verrou = -1; });
    ctx.m.valider();
    selection = 0;
    choisi = survol = survolSeg = -1;
    if (geste)
        geste();
    return true;
}

namespace
{
/** Le curseur du mode crayon : un vrai crayon aux couleurs Droz (contour clair, pointe orange), pointe = point actif. */
juce::MouseCursor curseurCrayon()
{
    static const juce::MouseCursor c = [] {
        constexpr int t = 24;
        juce::Image img (juce::Image::ARGB, t, t, true);
        juce::Graphics g (img);
        // dessine a plat (pointe a gauche, en 0,0), puis tourne de 45 degres vers le haut a droite
        const auto pose = juce::AffineTransform::rotation (-juce::MathConstants<float>::pi / 4.0f).translated (1.5f, (float) t - 1.5f);
        juce::Path pointe, corps, gomme;
        pointe.addTriangle (0.0f, 0.0f, 8.0f, -3.4f, 8.0f, 3.4f);
        corps.addRectangle (8.0f, -3.4f, 15.0f, 6.8f);
        gomme.addRoundedRectangle (23.0f, -3.4f, 4.0f, 6.8f, 1.2f);
        for (auto* p : { &pointe, &corps, &gomme })
            p->applyTransform (pose);
        g.setColour (droz::ui::colours::panel);
        g.fillPath (corps);
        g.setColour (droz::ui::colours::dim);
        g.fillPath (gomme);
        g.setColour (droz::ui::colours::accent);
        g.fillPath (pointe);
        g.setColour (droz::ui::colours::text);
        for (auto* p : { &pointe, &corps, &gomme })
            g.strokePath (*p, juce::PathStrokeType (1.1f, juce::PathStrokeType::mitered));
        return juce::MouseCursor (img, 1, t - 2);
    }();
    return c;
}
} // namespace

void VisuelSnare::mouseMove (const juce::MouseEvent& ev)
{
    souris = ev.position;
    int i = -1;
    const auto gs = gesteSous (ev.position, ev.mods, i);
    survol = gs == Geste::point ? i : -1;
    survolSeg = gs == Geste::courbe ? i : (gs == Geste::courbeIn ? 1000 : (gs == Geste::courbeOut ? 1001 : -1));
    switch (gs)
    {
        case Geste::frontiere: setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor); break;
        case Geste::fondu:
        case Geste::bord:
        case Geste::finAvec:
        case Geste::debut:
        case Geste::fadeIn:
        case Geste::fadeOut: setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); break;
        case Geste::nav:
        case Geste::defil:
        case Geste::deplacer: setMouseCursor (juce::MouseCursor::DraggingHandCursor); break;
        case Geste::point: setMouseCursor (juce::MouseCursor::PointingHandCursor); break;
        case Geste::courbe:
        case Geste::courbeIn:
        case Geste::courbeOut: setMouseCursor (juce::MouseCursor::UpDownResizeCursor); break;
        case Geste::aucun:
        case Geste::rectangle:
        case Geste::crayonTrait:
        case Geste::glisserVue: setMouseCursor (juce::MouseCursor::NormalCursor); break;
    }
    if (crayon && mode != son && zoneCourbe().contains (ev.position))
        setMouseCursor (curseurCrayon());
}

void VisuelSnare::mouseExit (const juce::MouseEvent&)
{
    survol = survolSeg = -1;
    souris = { -1.0f, -1.0f };
}

void VisuelSnare::mouseDown (const juce::MouseEvent& ev)
{
    const auto a = zoneCourbe();
    aChange = false;
    ctx.m.toucher();
    int i = -1;
    geste_ = gesteSous (ev.position, ev.mods, i);
    gesteIndex = i;
    tDepart = vue.t (ev.position.x, a);

    if (geste_ == Geste::nav)
    {
        vueDepart = vue;
        return;
    }
    // crayon : on dessine la courbe a main levee (clic droit garde son role)
    if (crayon && mode != son && ! ev.mods.isPopupMenu() && a.contains (ev.position))
    {
        geste_ = Geste::crayonTrait;
        trait.clear();
        trait.push_back ({ std::max (0.0f, tDepart), vDe (ev.position.y, a) });
        repaint();
        return;
    }

    // de et cadenas des parties
    if (mode == son && ctx.m.lireParams().parts && ! ev.mods.isPopupMenu())
        for (int z = 0; z < 3; ++z)
        {
            const Role roles[3] { Role::attaque, Role::corps, Role::queue };
            if (rectDe[z].contains (ev.position))
            {
                ctx.m.tirerPartie (roles[z]);
                geste_ = Geste::aucun;
                if (geste)
                    geste();
                return;
            }
            if (rectVerrou[z].contains (ev.position))
            {
                ctx.m.modifier ([z] (EtatUi& x) { x.verrouPartie[z] = ! x.verrouPartie[z]; }, true);
                geste_ = Geste::aucun;
                return;
            }
        }

    // clic droit
    if (ev.mods.isPopupMenu())
    {
        const auto gs = geste_;
        geste_ = Geste::aucun;
        if (mode != son)
        {
            if (const int pt = pointSous (ev.position); pt >= 0 && env().n > 1)
            {
                // clic droit sur un point choisi parmi plusieurs : ils partent tous
                if (choisiPt (pt) && juce::countNumberOfBits (selection) > 1)
                {
                    supprimerSelection();
                    return;
                }
                modifierEnv ([pt] (Enveloppe& e) {
                    for (int j = pt; j + 1 < e.n; ++j)
                        e.p[j] = e.p[j + 1];
                    --e.n;
                });
                if (ctx.layer == idxSynth && mode == pitch)
                    ctx.m.modifier ([pt] (EtatUi& x) {
                        auto& v = x.l[idxSynth].verrou;
                        v = v == pt ? -1 : (v > pt ? v - 1 : v);
                    });
                choisi = survol = survolSeg = -1;
                selection = 0;
                ctx.m.valider();
                if (geste)
                    geste();
            }
            else if (const int sg = segmentSous (ev.position); sg >= 0 && std::abs (env().p[sg].courbe) > 1.0e-4f)
            {
                // clic droit sur un segment courbe : il redevient droit
                modifierEnv ([sg] (Enveloppe& e) { e.p[sg].courbe = 0.0f; });
                ctx.m.valider();
                if (geste)
                    geste();
            }
            return;
        }
        // Son : clic droit sur la pente d'un fondu = droite
        if (gs == Geste::courbeIn || gs == Geste::courbeOut)
        {
            ctx.m.setParam (prefixe (ctx.layer) + (gs == Geste::courbeIn ? "cin" : "cout"), 0.0f);
            ctx.m.valider();
            if (geste)
                geste();
            return;
        }
        // Son : clic droit sur un fondu croise = sa courbe
        const auto p = ctx.m.lireParams();
        if (p.parts)
        {
            float b[2], x[2];
            Moteur::zonesEffectives (p, b, x);
            for (int z = 0; z < 2; ++z)
                if (std::abs (tDepart - b[z]) <= x[z] * 0.5f + 2.0f)
                {
                    juce::PopupMenu menu;
                    const juce::String n (z + 1);
                    const bool autoC = ! (ctx.m.param ("prt_a" + n) > 0.5f);
                    const float c = ctx.m.param ("prt_c" + n);
                    menu.addItem (1, fr ("Auto (selon la ressemblance des deux sons)"), true, autoC);
                    menu.addItem (2, fr ("Linéaire (sons identiques en phase)"), true, ! autoC && c < 1.0f);
                    menu.addItem (3, fr ("Mi-chemin"), true, ! autoC && std::abs (c - 50.0f) < 1.0f);
                    menu.addItem (4, fr ("Puissance constante (sons sans rapport)"), true, ! autoC && c > 99.0f);
                    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, sur = juce::Component::SafePointer<juce::Component> (this), n] (int r) {
                        // fenetre fermee pendant que le menu etait ouvert (docs/PIEGES.md) : plus rien a toucher
                        if (sur == nullptr)
                            return;
                        if (r <= 0)
                            return;
                        ctx.m.toucher();
                        ctx.m.setParam ("prt_a" + n, r == 1 ? 0.0f : 1.0f);
                        if (r > 1)
                            ctx.m.setParam ("prt_c" + n, r == 2 ? 0.0f : (r == 3 ? 50.0f : 100.0f));
                        if (geste)
                            geste();
                    });
                    return;
                }
        }
        return;
    }

    const auto pre = prefixe (std::min (ctx.layer, idxSynth));
    switch (geste_)
    {
        case Geste::frontiere:
            sensFrontiere = 0;
            debutParam (i == 0 ? "prt_f1" : "prt_f2");
            break;
        case Geste::fondu: debutParam (i == 0 ? "prt_x1" : "prt_x2"); break;
        case Geste::deplacer: debutParam (pre + "decal"); break;
        case Geste::fadeIn: debutParam (pre + "fin"); break;
        case Geste::fadeOut: debutParam (pre + "fout"); break;
        case Geste::courbeIn: debutParam (pre + "cin"); break;
        case Geste::courbeOut: debutParam (pre + "cout"); break;
        case Geste::debut:
        {
            // coin bas gauche : le debut du son bouge, le haut du fondu d'entree reste ou il est (comme Ableton)
            const auto e = etendueLayer (ctx.layer);
            const auto& u = ctx.m.etat().l[ctx.layer];
            hautFondu = e.debut + e.fadeIn;
            finDepart = e.fin;
            defilDepart = u.defil;
            valeurDepart = e.debut;
            for (auto id : { "decal", "fin" })
                if (auto* p = ctx.m.apvts.getParameter (pre + id))
                    p->beginChangeGesture();
            break;
        }
        case Geste::bord:
        {
            // coin bas droit ou bord droit : la fin bouge, le haut du fondu de sortie reste en place
            const auto e = etendueLayer (ctx.layer);
            hautFondu = e.fin - e.fadeOut;
            debutParam (pre + "fout");
            break;
        }
        case Geste::finAvec:
        {
            // bord droit : si on pousse plus loin que les fondus, ils raccourcissent (sortie, puis entree)
            const auto e = etendueLayer (ctx.layer);
            fondusDepart[0] = e.fadeIn;
            fondusDepart[1] = e.fadeOut;
            for (auto id : { "fin", "fout" })
                if (auto* p = ctx.m.apvts.getParameter (pre + id))
                    p->beginChangeGesture();
            break;
        }
        case Geste::defil: defilDepart = ctx.m.etat().l[ctx.layer].defil; break;
        case Geste::point:
            // clic sur un point hors de la selection : il devient la selection (Maj : il s'y ajoute)
            if (! choisiPt (i))
                selection = ev.mods.isShiftDown() ? selection | (1u << i) : (1u << i);
            else if (ev.mods.isShiftDown())
                selection &= ~(1u << i);
            choisi = i;
            base = env();
            selectionGeste = selection | (1u << i);
            ecrases = 0;
            verrouGeste = ctx.m.etat().l[idxSynth].verrou;
            break;
        case Geste::courbe: valeurDepart = env().p[i].courbe; break;
        case Geste::nav:
        case Geste::rectangle:
        case Geste::aucun:
        case Geste::crayonTrait:
        case Geste::glisserVue: break;
    }
    if (geste_ == Geste::aucun)
    {
        if (mode != son)
        {
            // glisser dans le vide : selection au rectangle (Maj : ajoute a la selection)
            geste_ = Geste::rectangle;
            selectionDepart = ev.mods.isShiftDown() ? selection : 0u;
            if (! ev.mods.isShiftDown())
            {
                selection = 0;
                choisi = -1;
            }
            cadre = {};
        }
        else
        {
            geste_ = Geste::glisserVue;
            vueDepart = vue;
        }
    }
}

void VisuelSnare::mouseDrag (const juce::MouseEvent& ev)
{
    const auto a = zoneCourbe();
    const float t = vue.t (ev.position.x, a);
    const float dt = t - tDepart;
    const auto pre = prefixe (std::min (ctx.layer, idxSynth));
    if (geste_ == Geste::crayonTrait)
    {
        trait.push_back ({ std::max (0.0f, t), vDe (std::clamp (ev.position.y, a.getY(), a.getBottom()), a) });
        repaint();
        return;
    }
    switch (geste_)
    {
        case Geste::nav:
        {
            // comme la regle d'Ableton : gauche / droite = se deplacer, bas = zoomer (autour du point attrape), haut = dezoomer
            vue = vueDepart;
            const float facteur = std::exp ((float) -ev.getDistanceFromDragStartY() * 0.012f);
            vue.zoomer (vue.t (ev.mouseDownPosition.x, a), facteur);
            const float largeur = vue.t1 - vue.t0;
            vue.deplacer (-(float) ev.getDistanceFromDragStartX() / a.getWidth() * (vue.log ? 0.0f : largeur));
            if (vue.log)
            {
                // en log, on glisse sur l'axe deforme : le point attrape suit la souris
                const float voulu = vue.t (ev.position.x, a), attrape = vueDepart.t (ev.mouseDownPosition.x, a);
                vue.deplacer (attrape - voulu);
            }
            break;
        }
        case Geste::frontiere:
        {
            // la jonction : tirer de cote la deplace, tirer en haut / en bas regle l'epaisseur du fondu entre les parties
            const auto d = ev.getOffsetFromDragStart();
            if (sensFrontiere == 0 && std::max (std::abs (d.x), std::abs (d.y)) >= 4)
            {
                sensFrontiere = std::abs (d.y) > std::abs (d.x) ? 2 : 1;
                if (sensFrontiere == 2)
                {
                    finParam();
                    debutParam (gesteIndex == 0 ? "prt_x1" : "prt_x2");
                }
            }
            if (sensFrontiere == 1)
                reglerParam (std::max (0.5f, t));
            else if (sensFrontiere == 2)
            {
                // vers le haut : plus epais ; echelle proportionnelle (x2 tous les 60 px)
                const float maxi = gesteIndex == 0 ? 50.0f : 200.0f;
                reglerParam (std::clamp (std::max (0.1f, valeurDepart) * std::exp2 ((float) -d.y / 60.0f), 0.1f, maxi));
            }
            break;
        }
        case Geste::fondu:
        {
            float b[2], x[2];
            Moteur::zonesEffectives (ctx.m.lireParams(), b, x);
            reglerParam (std::max (0.1f, 2.0f * std::abs (t - b[gesteIndex])));
            break;
        }
        case Geste::deplacer: reglerParam (std::max (0.0f, valeurDepart + dt)); break;
        case Geste::fadeIn:
        {
            // le haut du fondu d'entree s'arrete contre celui du fondu de sortie : ils ne se croisent jamais
            const auto e = etendueLayer (ctx.layer);
            reglerParam (std::clamp (t - e.debut, 0.0f, std::min (200.0f, std::max (0.0f, e.fin - e.fadeOut - e.debut))));
            break;
        }
        case Geste::fadeOut:
        {
            const auto e = etendueLayer (ctx.layer);
            reglerParam (std::clamp (e.fin - t, 0.0f, std::min (1000.0f, std::max (0.0f, e.fin - e.fadeIn - e.debut))));
            break;
        }
        case Geste::courbeIn:
        case Geste::courbeOut:
        {
            // la courbe suit la souris : descendre creuse la courbe (fondu de sortie plus tight), monter la bombe
            reglerParam (std::clamp (valeurDepart - (float) ev.getDistanceFromDragStartY() / 1.2f, -100.0f, 100.0f));
            break;
        }
        case Geste::debut:
        {
            const auto& u = ctx.m.etat().l[ctx.layer];
            if (u.ech == nullptr)
                break;
            const double rate = std::pow (2.0, ctx.m.param (pre + "pitch") / 12.0);
            const int k = ctx.layer;
            if (! ctx.m.lireParams().parts)
            {
                // hors Parts, le son reste cale a gauche : rogner le debut fait glisser le contenu vers la gauche,
                // le haut du fondu d'entree reste sur le meme endroit du son
                const float msDefil = (float) (defilDepart / (u.ech->sr * rate) * 1000.0);
                const float delta = std::clamp (dt, -std::max (0.0f, msDefil), std::max (0.0f, hautFondu - 0.5f));
                const int defil = defilDepart + (int) std::lround (delta * 0.001 * u.ech->sr * rate);
                const float duree = finDepart - delta;
                ctx.m.modifier ([k, defil, duree] (EtatUi& x) {
                    x.l[k].defil = defil;
                    x.l[k].duree = std::max (2.0f, duree);
                });
                if (auto* p = ctx.m.apvts.getParameter (pre + "fin"))
                    p->setValueNotifyingHost (p->convertTo0to1 (std::max (0.0f, hautFondu - delta)));
                aChange = true;
                break;
            }
            // nouveau debut entre 0 et le haut du fondu d'entree ; le contenu reste a sa place (on rogne le debut)
            const float d = std::clamp (valeurDepart + dt, 0.0f, std::max (0.0f, hautFondu - 0.5f));
            const float delta = d - valeurDepart;
            const int defil = defilDepart + (int) std::lround (delta * 0.001 * u.ech->sr * rate);
            const float duree = finDepart - d;
            ctx.m.modifier ([k, defil, duree] (EtatUi& x) {
                x.l[k].defil = defil;
                x.l[k].duree = std::max (2.0f, duree);
            });
            for (auto [id, v] : { std::pair { "decal", d }, { "fin", hautFondu - d } })
                if (auto* p = ctx.m.apvts.getParameter (pre + id))
                    p->setValueNotifyingHost (p->convertTo0to1 (v));
            aChange = true;
            break;
        }
        case Geste::bord:
        {
            // la fin bouge, le haut du fondu de sortie reste en place (jamais avant lui)
            const float debut = etendueLayer (ctx.layer).debut;
            const int k = ctx.layer;
            const float fin = std::max (hautFondu + 0.5f, std::max (debut + 2.0f, t));
            const float d = fin - debut;
            ctx.m.modifier ([k, d] (EtatUi& x) { x.l[k].duree = d; });
            reglerParam (std::clamp (fin - hautFondu, 0.0f, 1000.0f));
            aChange = true;
            break;
        }
        case Geste::finAvec:
        {
            // bord droit : la fin bouge et le fondu de sortie garde sa longueur (il suit le bord). Quand son haut arrive
            // au debut (ou au haut du fondu d'entree), on peut continuer : le fondu de sortie raccourcit jusqu'a 0, puis
            // celui d'entree. Le layer garde au moins 2 ms. Revenir dans le meme geste rend les fondus.
            const auto e = etendueLayer (ctx.layer);
            const int k = ctx.layer;
            const float d = std::max (2.0f, t - e.debut);
            const float fout = std::clamp (d - fondusDepart[0], 0.0f, fondusDepart[1]);
            const float fin = std::min (fondusDepart[0], d);
            ctx.m.modifier ([k, d] (EtatUi& x) { x.l[k].duree = d; });
            for (auto [id, v] : { std::pair { "fout", fout }, { "fin", fin } })
                if (auto* p = ctx.m.apvts.getParameter (pre + id); p != nullptr && std::abs (ctx.m.param (pre + id) - v) > 1.0e-4f)
                    p->setValueNotifyingHost (p->convertTo0to1 (v));
            aChange = true;
            break;
        }
        case Geste::defil:
        {
            const auto& u = ctx.m.etat().l[ctx.layer];
            if (u.ech == nullptr)
                break;
            const double rate = std::pow (2.0, ctx.m.param (pre + "pitch") / 12.0);
            // glisser vers la droite : le contenu arrive plus tard
            const int d = defilDepart - (int) std::lround (dt * 0.001 * u.ech->sr * rate);
            const int k = ctx.layer;
            const int maxi = u.ech->taille() - u.ech->transitoire - 16;
            ctx.m.modifier ([k, d, maxi] (EtatUi& x) { x.l[k].defil = std::clamp (d, -48000 * 2, std::max (0, maxi)); });
            aChange = true;
            break;
        }
        case Geste::point:
        {
            // Tous les points choisis bougent ensemble. Un voisin non choisi fait butee ; en poussant ~12 px de plus, on
            // passe et les points depasses sont ecrases (gris pendant le geste, retires au lacher, revenus si on recule).
            const auto sel = selectionGeste;
            const float duU = -(float) ev.getDistanceFromDragStartY() / a.getHeight();
            const float force = 12.0f * (vue.t1 - vue.t0) / std::max (1.0f, a.getWidth());
            float bas = -1.0e9f, haut = 1.0e9f, basDur = -1.0e9f;
            for (int j = 0; j < base.n; ++j)
            {
                if ((sel >> j & 1u) == 0)
                    continue;
                basDur = std::max (basDur, -base.p[j].t); // pas avant 0 ms
                if (j > 0 && (sel & 1u) == 0)
                    basDur = std::max (basDur, base.p[0].t - base.p[j].t); // le premier point ne s'ecrase pas
                for (int l = j - 1; l >= 0; --l)
                    if ((sel >> l & 1u) == 0)
                    {
                        bas = std::max (bas, base.p[l].t - base.p[j].t);
                        break;
                    }
                for (int r = j + 1; r < base.n; ++r)
                    if ((sel >> r & 1u) == 0)
                    {
                        haut = std::min (haut, base.p[r].t - base.p[j].t);
                        break;
                    }
            }
            float dtg = dt;
            if (dtg < bas)
                dtg = dtg > bas - force ? bas : dtg + force; // continu : le point repart d'ou il butait
            else if (dtg > haut)
                dtg = dtg < haut + force ? haut : dtg - force;
            dtg = std::max (dtg, basDur);
            const auto b = base;
            const bool seul = juce::countNumberOfBits (sel) == 1;
            const int i0 = gesteIndex;
            const float nvSeul = arrondir (vDe (ev.position.y, a));
            Enveloppe ne = b;
            ne.n = 0;
            std::uint32_t nsel = 0, ecr = 0;
            int nchoisi = -1;
            for (int j = 0; j < b.n; ++j)
            {
                const bool s = (sel >> j & 1u) != 0;
                if (! s && j > 0)
                {
                    // depasse par un point choisi ?
                    bool depasse = false;
                    for (int q = 0; q < b.n && ! depasse; ++q)
                        if ((sel >> q & 1u) != 0)
                            depasse = dtg > 0.0f ? (b.p[j].t > b.p[q].t && b.p[j].t < b.p[q].t + dtg)
                                                 : (dtg < 0.0f && b.p[j].t < b.p[q].t && b.p[j].t > b.p[q].t + dtg);
                    if (depasse)
                    {
                        ecr |= 1u << j;
                        continue;
                    }
                }
                auto p = b.p[j];
                if (s)
                {
                    p.t = std::max (0.0f, p.t + dtg);
                    p.v = seul && j == i0 ? nvSeul : arrondir (vDeU (uDe (p.v) + duU));
                    nsel |= 1u << ne.n;
                    if (j == i0)
                        nchoisi = ne.n;
                }
                ne.p[ne.n++] = p;
            }
            modifierEnv ([&ne] (Enveloppe& e) { e = ne; });
            if (ecr != ecrases && ctx.layer == idxSynth && mode == pitch)
            {
                // points ecrases : le verrou de phase ne vise plus le bon point ; revenus : il revient
                const int v = ecr == 0 ? verrouGeste : -1;
                ctx.m.modifier ([v] (EtatUi& x) { x.l[idxSynth].verrou = v; });
            }
            ecrases = ecr;
            selection = nsel;
            choisi = nchoisi;
            break;
        }
        case Geste::courbe:
        {
            const int i = gesteIndex;
            // vers le haut = segment bombe vers le haut
            const float sens = env().p[i + 1].v >= env().p[i].v ? 1.0f : -1.0f;
            const float c = std::clamp (valeurDepart - sens * ev.getDistanceFromDragStartY() / 120.0f, -1.0f, 1.0f);
            modifierEnv ([i, c] (Enveloppe& e) {
                if (i < e.n)
                    e.p[i].courbe = c;
            });
            break;
        }
        case Geste::rectangle:
        {
            cadre = juce::Rectangle<float> (ev.mouseDownPosition, ev.position).getIntersection (a.expanded (8.0f));
            selection = selectionDepart;
            const auto& e = env();
            for (int j = 0; j < e.n && j < 32; ++j)
                if (cadre.contains (vue.x (e.p[j].t, a), yDe (e.p[j].v, a)))
                    selection |= 1u << j;
            choisi = selection != 0 ? (int) juce::findHighestSetBit (selection) : -1;
            break;
        }
        case Geste::glisserVue:
        {
            vue = vueDepart;
            vue.deplacer (-(float) ev.getDistanceFromDragStartX() / a.getWidth() * (vue.t1 - vue.t0));
            break;
        }
        case Geste::aucun: break;
    }
    repaint();
}

void VisuelSnare::appliquerTrait()
{
    if (trait.size() < 2)
        return; // un simple clic au crayon ne touche a rien
    const auto a = zoneCourbe();
    // un point par tranche de 2 pixels ; repasser sur un endroit remplace ce qui y etait dessine
    const float pas = std::max (0.01f, (vue.t1 - vue.t0) / std::max (1.0f, a.getWidth()) * 2.0f);
    std::map<int, juce::Point<float>> tranches;
    for (const auto& q : trait)
        tranches[(int) std::floor (q.x / pas)] = q;
    std::vector<juce::Point<float>> pts;
    for (const auto& [i, q] : tranches)
        pts.push_back (q);
    const float t0 = pts.front().x, t1 = pts.back().x;
    // simplification (Ramer-Douglas-Peucker) en coordonnees normalisees, jusqu'a tenir dans les 32 points
    const auto& e0 = env();
    int dehors = 0;
    for (int j = 0; j < e0.n; ++j)
        dehors += (e0.p[j].t < t0 - 0.01f || e0.p[j].t > t1 + 0.01f) ? 1 : 0;
    const float largeur = std::max (0.5f, t1 - t0);
    auto nx = [&] (const juce::Point<float>& q) { return juce::Point<float> ((q.x - t0) / largeur, uDe (q.y)); };
    std::vector<int> garde;
    for (float eps = 0.008f;; eps *= 1.5f)
    {
        std::vector<bool> k (pts.size(), false);
        k.front() = k.back() = true;
        std::function<void (size_t, size_t)> rdp = [&] (size_t i, size_t j) {
            if (j <= i + 1)
                return;
            const auto pa = nx (pts[i]), pb = nx (pts[j]);
            float dmax = -1.0f;
            size_t imax = i;
            for (size_t l = i + 1; l < j; ++l)
            {
                juce::Point<float> proche;
                const float d = juce::Line<float> (pa, pb).getDistanceFromPoint (nx (pts[l]), proche);
                if (d > dmax)
                {
                    dmax = d;
                    imax = l;
                }
            }
            if (dmax > eps)
            {
                k[imax] = true;
                rdp (i, imax);
                rdp (imax, j);
            }
        };
        rdp (0, pts.size() - 1);
        garde.clear();
        for (size_t l = 0; l < pts.size(); ++l)
            if (k[l])
                garde.push_back ((int) l);
        if ((int) garde.size() + dehors <= maxPoints || eps > 1.0f)
            break;
    }
    const bool demiTons = aimant && mode == pitch && ctx.layer != idxSynth;
    modifierEnv ([&] (Enveloppe& e) {
        Enveloppe n;
        for (int j = 0; j < e.n; ++j)
            if (e.p[j].t < t0 - 0.01f || e.p[j].t > t1 + 0.01f)
                n.p[n.n++] = e.p[j];
        for (int l : garde)
        {
            if (n.n >= maxPoints)
                break;
            const float v = demiTons ? std::round (pts[(size_t) l].y) : pts[(size_t) l].y;
            n.ajouter (pts[(size_t) l].x, v);
        }
        // plus de place : le dernier point du trait est garde (la fin du dessin compte autant que son debut)
        if (n.n >= maxPoints && ! garde.empty())
        {
            const auto& q = pts[(size_t) garde.back()];
            n.p[maxPoints - 1] = { q.x, demiTons ? std::round (q.y) : q.y, 0.0f, true };
        }
        n.trier();
        e = n;
    });
    // les points de SYNTH ont change : le verrou de phase ne designe plus le bon point
    if (ctx.layer == idxSynth && mode == pitch)
        ctx.m.modifier ([] (EtatUi& x) { x.l[idxSynth].verrou = -1; });
    selection = 0;
    choisi = survol = survolSeg = -1;
}

void VisuelSnare::mouseUp (const juce::MouseEvent&)
{
    if (geste_ == Geste::crayonTrait)
        appliquerTrait();
    trait.clear();
    if (geste_ == Geste::debut || geste_ == Geste::finAvec)
    {
        const auto pre = prefixe (ctx.layer);
        for (auto id : geste_ == Geste::debut ? std::initializer_list<const char*> { "decal", "fin" }
                                              : std::initializer_list<const char*> { "fin", "fout" })
            if (auto* p = ctx.m.apvts.getParameter (pre + id))
                p->endChangeGesture();
    }
    if (gesteParam.isNotEmpty())
        finParam();
    if (geste_ != Geste::glisserVue && geste_ != Geste::nav && geste_ != Geste::rectangle)
        ctx.m.valider();
    geste_ = Geste::aucun;
    cadre = {};
    ecrases = 0;
    if (aChange && geste)
        geste();
    aChange = false;
}

void VisuelSnare::mouseDoubleClick (const juce::MouseEvent& ev)
{
    const auto a = zoneCourbe();
    if (zoneRegle().contains (ev.position))
        return montrerTout();

    if (mode == son)
    {
        // double-clic sur la lecture du defilement : retour a l'alignement sur le transitoire
        if (zoneLecture().contains (ev.position) && ctx.layer < nbSamples)
        {
            const int k = ctx.layer;
            ctx.m.toucher();
            ctx.m.modifier ([k] (EtatUi& x) { x.l[k].defil = 0; }, true);
            ctx.m.dire (fr ("Défilement remis à zéro : le sample est aligné sur son transitoire"));
            if (geste)
                geste();
            return;
        }
        // double-clic sur une frontiere : valeur par defaut
        int i = -1;
        const auto gs = gesteSous (ev.position, ev.mods, i);
        if (gs == Geste::frontiere || gs == Geste::fondu)
        {
            const juce::String id = (gs == Geste::frontiere ? "prt_f" : "prt_x") + juce::String (i + 1);
            if (auto* p = ctx.m.apvts.getParameter (id))
                p->setValueNotifyingHost (p->getDefaultValue());
        }
        return;
    }

    if (pointSous (ev.position) >= 0)
        return;
    if (env().n >= maxPoints)
        return ctx.m.dire (fr ("32 points au plus par enveloppe"));
    const float t = std::max (0.0f, vue.t (ev.position.x, a));
    const float v = arrondir (vDe (ev.position.y, a));
    ctx.m.toucher();
    int nouveau = -1;
    modifierEnv ([&] (Enveloppe& e) {
        e.ajouter (t, v);
        e.trier();
        for (int j = 0; j < e.n; ++j)
            if (e.p[j].t == t && e.p[j].v == v)
                nouveau = j;
    });
    // le verrou de phase suit son point
    if (ctx.layer == idxSynth && mode == pitch && nouveau >= 0)
        ctx.m.modifier ([nouveau] (EtatUi& x) {
            auto& vr = x.l[idxSynth].verrou;
            if (vr >= nouveau)
                ++vr;
        });
    ctx.m.valider();
    choisi = nouveau;
    if (geste)
        geste();
}

void VisuelSnare::mouseWheelMove (const juce::MouseEvent& ev, const juce::MouseWheelDetails& w)
{
    const auto a = zoneCourbe();
    if (ev.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY))
    {
        const float d = (std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : -w.deltaY);
        vue.deplacer (d * 0.3f * (vue.t1 - vue.t0));
    }
    else
        vue.zoomer (vue.t (ev.position.x, a), w.deltaY > 0 ? 0.8f : 1.25f);
    repaint();
}

//==============================================================================
// Depots
void VisuelSnare::filesDropped (const juce::StringArray& fichiers, int x, int)
{
    if (fichiers.isEmpty() || ! ctx.deposer)
        return;
    const bool parts = ctx.m.lireParams().parts;
    const auto role = parts ? zoneEn (vue.t ((float) x, zoneCourbe())) : Role::libre;
    ctx.deposer (fichiers[0], -1, role, parts);
}

bool VisuelSnare::isInterestedInDragSource (const SourceDetails& d)
{
    const auto s = d.description.toString();
    return s.startsWith ("biblio:") || s == "export";
}

void VisuelSnare::itemDropped (const SourceDetails& d)
{
    if (! ctx.deposer)
        return;
    const bool parts = ctx.m.lireParams().parts;
    const auto role = parts ? zoneEn (vue.t ((float) d.localPosition.x, zoneCourbe())) : Role::libre;
    ctx.deposer (d.description.toString(), -1, role, parts);
}
} // namespace snare::vue
