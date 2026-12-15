#include "vue/VisuelSnare.h"

#include "moteur/Moteur.h"

namespace snare::vue
{
using namespace droz::ui;

Enveloppe VisuelSnare::pressePapier;
int VisuelSnare::pressePapierType = -1;

namespace
{
constexpr float hRegle = 16.0f, hEtiquettes = 18.0f;
const juce::String aideSon = fr ("Forme d'onde du coup (master compris) et trait de chaque layer.\n"
                                 "Molette : zoom. Maj + molette : déplacer. Double-clic sur la règle : tout voir.\n"
                                 "Ctrl + Maj + glisser : fait défiler le contenu du sample choisi.\n"
                                 "Layer Libre choisi : glisser le corps = le décaler, le bord droit = le raccourcir, "
                                 "les coins du haut = ses fondus.\n"
                                 "Parts : glisser une frontière ou le bord d'un fondu. Clic droit sur un fondu : sa courbe.\n"
                                 "Déposer un fichier sur une zone : il va dans le premier layer vide de ce rôle.");
const juce::String aideEnv = fr ("Enveloppe du layer choisi.\n"
                                 "Double-clic : ajouter un point. Glisser un point : le déplacer. Clic droit : le supprimer.\n"
                                 "Glisser un segment vers le haut ou le bas : sa courbure.\n"
                                 "Molette : zoom. Maj + molette : déplacer. Double-clic sur la règle : tout voir.");
} // namespace

VisuelSnare::VisuelSnare (Contexte& c) : ctx (c)
{
    setTooltip (aideSon);
}

void VisuelSnare::setOnglet (int o)
{
    mode = std::clamp (o, 0, 3);
    choisi = -1;
    setTooltip (mode == son ? aideSon : aideEnv);
    repaint();
}

//==============================================================================
juce::Rectangle<float> VisuelSnare::zoneCourbe() const
{
    auto a = getLocalBounds().toFloat().reduced (1.0f);
    a.removeFromBottom (hRegle);
    a.removeFromTop (hEtiquettes);
    return a.reduced (6.0f, 4.0f);
}

juce::Rectangle<float> VisuelSnare::zoneRegle() const
{
    return getLocalBounds().toFloat().reduced (1.0f).removeFromBottom (hRegle);
}

juce::Rectangle<float> VisuelSnare::zoneEtiquettes() const
{
    return getLocalBounds().toFloat().reduced (1.0f).removeFromTop (hEtiquettes).reduced (6.0f, 0.0f);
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
    const double rate = std::pow (2.0, ctx.m.param (pre + "pitch") / 12.0);
    e.debut = ctx.m.param (pre + "decal");
    float longueur = u.duree;
    if (longueur <= 0.0f)
        longueur = (float) (std::max (0, u.ech->taille() - u.ech->transitoire - u.defil) / u.ech->sr * 1000.0 / rate);
    e.fin = e.debut + std::max (1.0f, longueur);
    e.fadeIn = ctx.m.param (pre + "fin");
    e.fadeOut = ctx.m.param (pre + "fout");
    e.ok = true;
    return e;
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

    // regle des temps
    {
        auto regle = zoneRegle();
        g.setColour (colours::line);
        g.fillRect (regle.removeFromTop (1.0f));
        const float pas = pasRegle (vue.t1 - vue.t0);
        g.setFont (body (10.0f));
        for (float t = std::ceil (vue.t0 / pas) * pas; t <= vue.t1; t += pas)
        {
            const float x = vue.x (t, a);
            if (x > a.getRight() - 30.0f)
                break;
            g.setColour (colours::line);
            g.fillRect (x, a.getY(), 1.0f, a.getHeight());
            g.setColour (colours::dim);
            g.drawText (juce::String (juce::roundToInt (t)) + (t == 0.0f ? " ms" : ""), juce::Rectangle<float> (x + 3.0f, regle.getY() + 1.0f, 60.0f, hRegle - 2.0f),
                        juce::Justification::centredLeft, false);
        }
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
        // resultat : matiere blanche, discrete
        g.setColour (colours::text.withAlpha (0.22f));
        g.fillPath (formeOnde (r->mix, r->sr, vue, a));
        // chaque layer, dans sa couleur ; le layer choisi par-dessus
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < nbLayers; ++k)
            {
                const bool sel = k == ctx.layer;
                if (sel != (pass == 1) || r->traces[k].empty())
                    continue;
                g.setColour (couleurLayer (k).withAlpha (sel ? 1.0f : 0.45f));
                g.strokePath (formeOnde (r->traces[k], r->sr, vue, a), juce::PathStrokeType (sel ? 1.4f : 1.0f));
            }
        if (r->crete > 0.966f)
        {
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText (fr ("Crête au plafond : le limiteur de sécurité travaille"), a.reduced (6.0f), juce::Justification::bottomLeft);
        }
    }
    else
    {
        g.setColour (colours::dim);
        g.setFont (body (13.0f));
        g.drawText (fr ("Déposez un sample ici, ou choisissez-en un dans la Bibliothèque."), a, juce::Justification::centred);
    }

    // layer Libre choisi : son cadre, ses poignees
    if (ctx.layer < nbSamples && static_cast<Role> ((int) ctx.m.param (prefixe (ctx.layer) + "role")) == Role::libre)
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
    // fondus : trait des coins du haut
    juce::Path f;
    f.startNewSubPath (xa, a.getBottom());
    f.lineTo (vue.x (e.debut + e.fadeIn, a), a.getY());
    f.lineTo (vue.x (e.fin - e.fadeOut, a), a.getY());
    f.lineTo (xb, a.getBottom());
    g.strokePath (f, juce::PathStrokeType (1.0f));
    // poignees
    g.setColour (c);
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ vue.x (e.debut + e.fadeIn, a), a.getY() + 3.5f }));
    g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ vue.x (e.fin - e.fadeOut, a), a.getY() + 3.5f }));
    g.fillRect (juce::Rectangle<float> (xb - 1.5f, a.getCentreY() - 12.0f, 3.0f, 24.0f));
}

//==============================================================================
// Enveloppes
const Enveloppe& VisuelSnare::env() const { return ctx.m.etat().l[ctx.layer].env[std::clamp (mode - 1, 0, 2)]; }

VisuelSnare::Axe VisuelSnare::axe() const
{
    if (mode == volume)
        return { 0.0f, 1.0f, false };
    if (mode == filtre)
        return { -1.0f, 1.0f, false };
    if (ctx.layer == idxSynth)
        return { 20.0f, 2000.0f, logPitch };
    return { -48.0f, 48.0f, false };
}

float VisuelSnare::yDe (float v, juce::Rectangle<float> a) const
{
    const auto x = axe();
    float u = x.log ? std::log (std::max (v, x.lo) / x.lo) / std::log (x.hi / x.lo) : (v - x.lo) / (x.hi - x.lo);
    u = std::clamp (u, 0.0f, 1.0f);
    return a.getBottom() - u * a.getHeight();
}

float VisuelSnare::vDe (float y, juce::Rectangle<float> a) const
{
    const auto x = axe();
    const float u = std::clamp ((a.getBottom() - y) / a.getHeight(), 0.0f, 1.0f);
    return x.log ? x.lo * std::pow (x.hi / x.lo, u) : x.lo + u * (x.hi - x.lo);
}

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
    if (mode == volume)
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
    ctx.m.modifier ([&] (EtatUi& x) { f (x.l[k].env[type]); });
    aChange = true;
}

void VisuelSnare::dessinerEnveloppe (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu* r)
{
    // forme d'onde du layer en fond
    if (r != nullptr && ! r->traces[ctx.layer].empty())
    {
        g.setColour (colours::line.withAlpha (0.9f));
        g.fillPath (formeOnde (r->traces[ctx.layer], r->sr, vue, a));
    }

    // reperes de valeur
    const auto x = axe();
    g.setFont (body (10.0f));
    auto repere = [&] (float v, const juce::String& t) {
        const float y = yDe (v, a);
        g.setColour (colours::line);
        g.fillRect (a.getX(), y, a.getWidth(), 1.0f);
        g.setColour (colours::dim);
        g.drawText (t, juce::Rectangle<float> (a.getX() + 2.0f, y - 13.0f, 120.0f, 12.0f), juce::Justification::centredLeft);
    };
    if (mode == volume)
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
        const bool sel = i == choisi, sur = i == survol;
        const float rr = sel || sur ? 5.0f : 4.0f;
        g.setColour (sel ? colours::accent : colours::text);
        if (e.p[i].suit && ctx.layer == idxSynth && mode == pitch)
            g.drawEllipse (q.x - rr - 2.0f, q.y - rr - 2.0f, 2.0f * rr + 4.0f, 2.0f * rr + 4.0f, 1.2f);
        g.fillEllipse (q.x - rr, q.y - rr, 2.0f * rr, 2.0f * rr);
    }

    // valeur lue
    const int i = geste_ == Geste::point ? gesteIndex : (survol >= 0 ? survol : choisi);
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

    g.setColour (colours::dim);
    g.setFont (caps (9.0f));
    const char* titres[] { "", "VOLUME", "PITCH", "FILTRE" };
    g.drawText (nomLayer (ctx.layer) + " · " + titres[mode] + " · " + juce::String (e.n) + " / " + juce::String (maxPoints) + " POINTS",
                zoneEtiquettes(), juce::Justification::centredLeft);
}

//==============================================================================
// Outils de l'editeur
juce::StringArray VisuelSnare::nomsFormes() const
{
    if (mode == volume)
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
        if (mode == volume)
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
}

void VisuelSnare::etirer (float f)
{
    if (mode == son)
        return;
    const int k = ctx.layer, type = mode - 1;
    const bool tous = lier;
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
    if (ctx.layer < nbSamples && static_cast<Role> ((int) ctx.m.param (prefixe (ctx.layer) + "role")) == Role::libre)
    {
        const auto e = etendueLayer (ctx.layer);
        if (e.ok)
        {
            const float xa = vue.x (e.debut, a), xb = vue.x (e.fin, a);
            if (q.y < a.getY() + 12.0f && std::abs (q.x - vue.x (e.debut + e.fadeIn, a)) < 7.0f)
                return Geste::fadeIn;
            if (q.y < a.getY() + 12.0f && std::abs (q.x - vue.x (e.fin - e.fadeOut, a)) < 7.0f)
                return Geste::fadeOut;
            if (std::abs (q.x - xb) < 5.0f)
                return Geste::bord;
            if (q.x > xa && q.x < xb)
                return Geste::deplacer;
        }
    }
    return Geste::aucun;
}

void VisuelSnare::mouseMove (const juce::MouseEvent& ev)
{
    souris = ev.position;
    int i = -1;
    const auto gs = gesteSous (ev.position, ev.mods, i);
    survol = gs == Geste::point ? i : -1;
    switch (gs)
    {
        case Geste::frontiere:
        case Geste::fondu:
        case Geste::bord:
        case Geste::fadeIn:
        case Geste::fadeOut: setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); break;
        case Geste::defil:
        case Geste::deplacer: setMouseCursor (juce::MouseCursor::DraggingHandCursor); break;
        case Geste::point: setMouseCursor (juce::MouseCursor::PointingHandCursor); break;
        case Geste::courbe: setMouseCursor (juce::MouseCursor::UpDownResizeCursor); break;
        case Geste::aucun:
        case Geste::glisserVue: setMouseCursor (juce::MouseCursor::NormalCursor); break;
    }
}

void VisuelSnare::mouseExit (const juce::MouseEvent&)
{
    survol = -1;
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
        geste_ = Geste::aucun;
        if (mode != son)
        {
            if (const int pt = pointSous (ev.position); pt >= 0 && env().n > 1)
            {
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
                choisi = survol = -1;
                ctx.m.valider();
                if (geste)
                    geste();
            }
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
                    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, n] (int r) {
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

    switch (geste_)
    {
        case Geste::frontiere: debutParam (i == 0 ? "prt_f1" : "prt_f2"); break;
        case Geste::fondu: debutParam (i == 0 ? "prt_x1" : "prt_x2"); break;
        case Geste::deplacer: debutParam (prefixe (ctx.layer) + "decal"); break;
        case Geste::fadeIn: debutParam (prefixe (ctx.layer) + "fin"); break;
        case Geste::fadeOut: debutParam (prefixe (ctx.layer) + "fout"); break;
        case Geste::defil: defilDepart = ctx.m.etat().l[ctx.layer].defil; break;
        case Geste::point: choisi = i; break;
        case Geste::courbe: valeurDepart = env().p[i].courbe; break;
        case Geste::bord:
        case Geste::aucun:
        case Geste::glisserVue: break;
    }
    if (geste_ == Geste::aucun && mode != son)
        choisi = -1;
    if (geste_ == Geste::aucun)
    {
        geste_ = Geste::glisserVue;
        vueDepart = vue;
    }
}

void VisuelSnare::mouseDrag (const juce::MouseEvent& ev)
{
    const auto a = zoneCourbe();
    const float t = vue.t (ev.position.x, a);
    const float dt = t - tDepart;
    const auto pre = prefixe (std::min (ctx.layer, idxSynth));
    switch (geste_)
    {
        case Geste::frontiere: reglerParam (std::max (0.5f, t)); break;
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
            const auto e = etendueLayer (ctx.layer);
            reglerParam (std::clamp (t - e.debut, 0.0f, 200.0f));
            break;
        }
        case Geste::fadeOut:
        {
            const auto e = etendueLayer (ctx.layer);
            reglerParam (std::clamp (e.fin - t, 0.0f, 1000.0f));
            break;
        }
        case Geste::bord:
        {
            const float debut = ctx.m.param (pre + "decal");
            const int k = ctx.layer;
            const float d = std::max (2.0f, t - debut);
            ctx.m.modifier ([k, d] (EtatUi& x) { x.l[k].duree = d; });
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
            const int i = gesteIndex;
            const float nt = std::max (0.0f, t);
            const float nv = arrondir (vDe (ev.position.y, a));
            modifierEnv ([&] (Enveloppe& e) {
                if (i >= e.n)
                    return;
                const float lo = i > 0 ? e.p[i - 1].t : 0.0f;
                const float hi = i + 1 < e.n ? e.p[i + 1].t : 1.0e6f;
                e.p[i].t = i == 0 && e.n > 1 ? std::min (nt, hi) : std::clamp (nt, lo, hi);
                e.p[i].v = nv;
            });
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
        case Geste::glisserVue:
        {
            // glisser dans le vide : deplacer la vue
            vue = vueDepart;
            vue.deplacer (-(float) ev.getDistanceFromDragStartX() / a.getWidth() * (vue.t1 - vue.t0));
            break;
        }
        case Geste::aucun: break;
    }
    repaint();
}

void VisuelSnare::mouseUp (const juce::MouseEvent&)
{
    if (gesteParam.isNotEmpty())
        finParam();
    if (geste_ != Geste::glisserVue)
        ctx.m.valider();
    geste_ = Geste::aucun;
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
