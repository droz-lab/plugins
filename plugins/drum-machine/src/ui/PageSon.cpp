#include "PageSon.h"
#include "../Sequenceur.h"

#include <numeric>

#include <juce_dsp/juce_dsp.h>

namespace ddm::ui
{
namespace
{
const juce::Colour& couleurCouche (int i)
{
    static const juce::Colour t[] = { couleurs::dim, couleurs::text, couleurs::track (3), couleurs::track (4) };
    return t[i];
}
constexpr const char* nomsCouches[] = { "Sub", "Corps", "Click", "Matière" };
constexpr const char* naturesCouches[] = { "synthèse", "synthèse", "synthèse", "sample" };
juce::String virgule (double v, int d) { return juce::String (v, d).replaceCharacter ('.', ','); }
/** "G0", ou "G0 +12" : la note la plus proche et l'ecart en centiemes de demi-ton. Do 3 = 60, comme partout dans la serie. */
juce::String nomNote (double hz)
{
    const double n = 69.0 + 12.0 * std::log2 (std::max (1.0, hz) / 440.0);
    const int k = juce::roundToInt (n), ecart = juce::roundToInt ((n - k) * 100.0);
    if (k < 0 || k > 127)
        return {};
    return juce::MidiMessage::getMidiNoteName (k, true, true, 3) + (std::abs (ecart) < 5 ? juce::String() : (ecart > 0 ? " +" : " ") + juce::String (ecart));
}
} // namespace

//==============================================================================
double GrandVisuel::queueHz() const
{
    const float libre = hauteurKick (c.p.macros (c.piste)[0]);
    const int tonique = c.p.tonique.load();
    return c.laPiste().kick.suitTonalite != 0 && tonique >= 0 ? queueSurTonique (libre, tonique) : libre;
}

double GrandVisuel::dureeCourbe() const
{
    const auto m = c.p.macros (c.piste);
    return 1000.0 * (vue == volume ? longueurKick (m[2]) : chuteKick (m[1]));
}

double GrandVisuel::departCourbe() const
{
    float tot = 0.0f;
    for (const auto& q : c.laPiste().kick.couches)
        tot = std::min (tot, q.decalageMs);
    return c.laPiste().kick.couches[(size_t) Couche::corps].decalageMs - tot;
}

juce::Point<float> GrandVisuel::placeDe (const Point& q) const
{
    const auto z = zone().reduced (0.0f, 14.0f);
    return { xDe (departCourbe() + q.x * dureeCourbe()), z.getBottom() - q.y * parValeur() * z.getHeight() };
}

float GrandVisuel::etendueJouee() const { return std::max (0.01f, kickJoue (c.laPiste().kick, c.p.macros (c.piste)).etendue); }

void GrandVisuel::poserHauteur (Kick& k, int point, float demiTons, float facteur)
{
    const int n = std::min<int> (k.hauteur.n, Courbe::maxPoints);
    if (point < 0 || point >= n)
        return;
    std::array<float, Courbe::maxPoints> d {};
    for (int i = 0; i < n; ++i)
        d[(size_t) i] = k.hauteur.p[(size_t) i].y * k.etendue;
    d[(size_t) point] = std::clamp (demiTons / std::max (0.01f, facteur), 0.0f, 72.0f);
    k.etendue = std::clamp (*std::max_element (d.begin(), d.begin() + n), 1.0f, 72.0f);
    for (int i = 0; i < n; ++i)
        k.hauteur.p[(size_t) i].y = std::clamp (d[(size_t) i] / k.etendue, 0.0f, 1.0f);
}

int GrandVisuel::pointSous (juce::Point<float> p) const
{
    const auto& k = courbe();
    int mieux = -1;
    float d = 12.0f;
    for (int i = 0; i < k.n; ++i)
        if (const float e = placeDe (k.p[(size_t) i]).getDistanceFrom (p); e < d)
        {
            d = e;
            mieux = i;
        }
    return mieux;
}

void GrandVisuel::changerCourbe (const std::function<void (Courbe&)>& f)
{
    c.p.modifier ([&] (Modele& m) {
        auto& k = m.r.pistes[(size_t) c.piste].kick;
        auto& x = vue == volume ? k.volume : k.hauteur;
        f (x);
        x.ranger();
    });
}

void GrandVisuel::tic()
{
    const auto h = c.empreinte (c.piste) ^ (uint64_t) (c.p.tonique.load() + 2); // la tonalite deplace la queue
    if (h != empreinteVue || std::abs (ms - msVus) > 0.01)
    {
        empreinteVue = h;
        msVus = ms;
        std::vector<float> d;
        const auto s = (float) (ms * 0.001);
        c.rendreCoup (c.piste, total, d, std::max (s, 0.35f));
        if (estKick())
        {
            for (int i = 0; i < nbCouches; ++i)
                c.rendreCoup (c.piste, ondes[(size_t) i], d, s, i);
            constexpr int ordre = 14, n = 1 << ordre;
            juce::dsp::FFT fft (ordre);
            std::vector<float> t ((size_t) n * 2, 0.0f);
            std::copy_n (total.begin(), std::min ((size_t) n, total.size()), t.begin());
            fft.performFrequencyOnlyForwardTransform (t.data());
            t.resize ((size_t) n / 2);
            spectre = std::move (t);
        }
        repaint();
    }
    if (const double b = c.p.seq->hostBpm.load(); std::abs (b - bpmVu) > 0.01) // la grille suit le tempo
    {
        bpmVu = b;
        repaint();
    }
    if (estKick() && basse && c.p.moteur.vues.basseVue.load())
    {
        basseVue.resize (Vues::nbBasse);
        for (size_t i = 0; i < basseVue.size(); ++i)
            basseVue[i] = c.p.moteur.vues.basse[i].load (std::memory_order_relaxed);
        repaint();
    }
    else if (! basseVue.empty())
    {
        basseVue.clear();
        repaint();
    }
}

void GrandVisuel::trace (juce::Graphics& g, const std::vector<float>& x, double frequence, juce::Colour couleur, float epaisseur, float echelle) const
{
    const auto z = zone();
    const double parPixel = ms * 0.001 * frequence / z.getWidth();
    g.setColour (couleur);
    if (parPixel < 1.0) // moins d'un point par pixel : une ligne
    {
        juce::Path p;
        for (size_t i = 0; i < x.size(); ++i)
        {
            const float px = xDe ((double) i * 1000.0 / frequence);
            if (px > z.getRight())
                break;
            const float y = z.getCentreY() - x[i] * echelle;
            i == 0 ? p.startNewSubPath (px, y) : p.lineTo (px, y);
        }
        g.strokePath (p, juce::PathStrokeType (epaisseur));
        return;
    }
    juce::RectangleList<float> r;
    r.ensureStorageAllocated ((int) z.getWidth() + 2);
    float avant = 0.0f;
    for (int px = 0; px < (int) z.getWidth(); ++px)
    {
        const auto a = (size_t) (px * parPixel), b = std::min (x.size(), (size_t) ((px + 1) * parPixel) + 1);
        if (a >= x.size())
            break;
        float bas = avant, haut = avant;
        for (size_t i = a; i < b; ++i)
        {
            bas = std::min (bas, x[i]);
            haut = std::max (haut, x[i]);
        }
        avant = x[b - 1];
        r.addWithoutMerging ({ z.getX() + (float) px, z.getCentreY() - haut * echelle - epaisseur * 0.5f, 1.0f, (haut - bas) * echelle + epaisseur });
    }
    g.fillRectList (r);
}

void GrandVisuel::peindreTemps (juce::Graphics& g)
{
    const auto z = zone();
    g.setFont (droz::ui::body (11.0f));
    const auto trait = [&] (double t, const juce::String& texte, bool fort) {
        g.setColour (couleurs::line.withAlpha (fort ? 1.0f : 0.6f));
        g.fillRect (xDe (t), z.getY(), 1.0f, z.getHeight());
        g.setColour (fort ? couleurs::text : couleurs::dim);
        g.drawText (texte, juce::Rectangle<float> (xDe (t) + 3.0f, z.getBottom() + 2.0f, 60.0f, 14.0f), juce::Justification::centredLeft);
    };
    if (c.p.affichage().grilleEnMs)
    {
        const double pas = ms <= 60 ? 10 : ms <= 150 ? 20 : ms <= 500 ? 50 : ms <= 1000 ? 100 : 250;
        for (double t = 0; t < ms; t += pas)
            trait (t, juce::String ((int) t) + " ms", false);
        return;
    }
    // En temps du morceau : la plus fine division qui laisse la place d'ecrire. Une position se dit en fraction de ronde (1/16, 3/16).
    const double b = c.p.seq->hostBpm.load(), temps = 60000.0 / (b > 1.0 ? b : 120.0);
    int parTemps = 32;
    while (parTemps > 1 && temps / parTemps / ms * z.getWidth() < 56.0)
        parTemps /= 2;
    for (int k = 0; k * temps / parTemps < ms; ++k)
    {
        const int d = std::gcd (k, parTemps * 4);
        const bool plein = k % parTemps == 0;
        trait (k * temps / parTemps, k == 0 ? juce::String ("0") : plein ? juce::String (k / parTemps) + " temps" : juce::String (k / d) + "/" + juce::String (parTemps * 4 / d), plein && k > 0);
    }
}

void GrandVisuel::paint (juce::Graphics& g)
{
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    const auto z = zone();
    if (estKick() && vue == harmoniques)
        return peindreHarmoniques (g);
    if (estKick() && vue == drive)
        return peindreDrive (g);

    peindreTemps (g);

    float plus = 0.05f;
    for (float x : total)
        plus = std::max (plus, std::abs (x));
    const float e = z.getHeight() * 0.46f / plus;
    if (! estKick())
    {
        trace (g, total, 48000.0, couleurGroupe (c.m.r, c.laPiste().groupe), 1.5f, e);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("clic : écouter · molette : zoom"), z.reduced (10.0f, 4.0f).withTrimmedRight (164.0f), juce::Justification::topRight);
        return;
    }
    g.saveState();
    g.reduceClipRegion (z.toNearestInt());
    if (basse && ! basseVue.empty())
    {
        float cb = 1.0e-3f;
        for (float x : basseVue)
            cb = std::max (cb, std::abs (x));
        trace (g, basseVue, 6000.0, couleurs::track (1), 1.5f, z.getHeight() * 0.3f / cb);
        // Conflits : kick et basse forts en meme temps et de signe oppose, ils s'annulent
        g.setColour (couleurs::accent);
        const auto& corps = total;
        for (float x = z.getX(); x < z.getRight(); x += 3.0f)
        {
            const double t = tempsDe (x) * 0.001;
            const auto a = (size_t) (t * 48000.0), b = (size_t) (t * 6000.0);
            if (a < corps.size() && b < basseVue.size() && corps[a] * basseVue[b] < 0.0f && std::abs (corps[a]) > plus * 0.2f && std::abs (basseVue[b]) > cb * 0.3f)
                g.fillRect (x, z.getBottom() - 5.0f, 3.0f, 5.0f);
        }
    }
    if (somme || ! couches)
        trace (g, total, 48000.0, couleurs::text.withAlpha (couches ? 0.45f : 0.9f), 1.5f, e);
    if (couches)
        for (int i : { 0, 3, 1, 2 })
            if (c.laPiste().kick.couches[(size_t) i].muette == 0)
                trace (g, ondes[(size_t) i], 48000.0, couleurCouche (i).withAlpha (i == 1 ? 0.85f : 0.6f), 1.5f, e);
    peindreCourbe (g);
    g.restoreState();

    // Legende
    float x = z.getRight() - 174.0f; // les boutons de zoom et de grille sont a droite
    auto legende = [&] (const juce::String& t, juce::Colour couleur) {
        g.setFont (droz::ui::body (11.0f));
        const float l = juce::GlyphArrangement::getStringWidth (droz::ui::body (11.0f), t) + 18.0f;
        x -= l;
        g.setColour (couleur);
        g.fillEllipse (x, z.getY() + 9.0f, 7.0f, 7.0f);
        g.setColour (couleurs::text);
        g.drawText (t, juce::Rectangle<float> (x + 11.0f, z.getY() + 4.0f, l, 16.0f), juce::Justification::centredLeft);
    };
    if (basse && ! basseVue.empty())
    {
        legende ("Conflit (en bas)", couleurs::accent);
        legende ("Basse", couleurs::track (1));
    }
    if (couches)
        for (int i = nbCouches - 1; i >= 0; --i)
            if (i != 3 || c.m.extra[(size_t) c.piste].audio != nullptr)
                legende (fr (nomsCouches[i]), couleurCouche (i));
    if (basse && ! c.p.basseBranchee.load())
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("Pour voir la basse : choisis sa piste comme entrée latérale (sidechain) du plugin."), z.reduced (10.0f, 30.0f), juce::Justification::topRight);
    }
}

void GrandVisuel::peindreCourbe (juce::Graphics& g)
{
    const auto& k = courbe();
    const auto z = zone();
    juce::Path p;
    bool debut = true;
    const double t0 = departCourbe(), duree = dureeCourbe();
    const auto cadre = z.reduced (0.0f, 14.0f);
    if (vue == hauteur)
    {
        // Les notes a droite : la queue, puis chaque do au-dessus
        const double queue = queueHz(), haut = queue * std::pow (2.0, demiTonsVus() / 12.0);
        g.setFont (droz::ui::body (11.0f));
        const auto repere = [&] (double hz, juce::Colour couleur, const juce::String& texte) {
            const float y = haut > queue ? cadre.getBottom() - (float) (std::log (hz / queue) / std::log (haut / queue)) * cadre.getHeight() : cadre.getBottom();
            g.setColour (couleurs::line.withAlpha (0.6f));
            g.fillRect (z.getX(), y, z.getWidth(), 1.0f);
            const float l = juce::GlyphArrangement::getStringWidth (droz::ui::body (11.0f), texte) + 6.0f;
            const juce::Rectangle<float> r (z.getRight() - l - 6.0f, y - 15.0f, l, 13.0f);
            g.setColour (couleurs::panel.withAlpha (0.8f));
            g.fillRect (r);
            g.setColour (couleur);
            g.drawText (texte, r, juce::Justification::centredRight);
        };
        for (int n = 12; n <= 120; n += 12)
            if (const double hz = 440.0 * std::pow (2.0, (n - 69) / 12.0); hz > queue * 1.35 && hz < haut * 0.62) // la legende et les boutons tiennent tout en haut
                repere (hz, couleurs::dim, juce::MidiMessage::getMidiNoteName (n, true, true, 3));
        repere (queue, couleurs::accent, fr ("queue ") + nomNote (queue) + fr (" · ") + virgule (queue, 1) + " Hz");
    }
    for (float x = xDe (t0); x <= z.getRight(); x += 1.5f)
    {
        const double u = (tempsDe (x) - t0) / duree;
        if (u > 1.0 && vue == volume)
            break;
        const float y = cadre.getBottom() - k.valeur ((float) u) * parValeur() * cadre.getHeight();
        debut ? p.startNewSubPath (x, y) : p.lineTo (x, y);
        debut = false;
    }
    g.setColour (couleurs::accent);
    g.strokePath (p, juce::PathStrokeType (droz::ui::metrics::stroke));
    for (int i = 0; i < k.n; ++i)
    {
        const auto q = placeDe (k.p[(size_t) i]);
        const float r = i == survol || i == point ? 6.0f : 4.5f;
        g.setColour (couleurs::background);
        g.fillEllipse (q.x - r, q.y - r, 2 * r, 2 * r);
        g.setColour (couleurs::accent);
        g.drawEllipse (q.x - r, q.y - r, 2 * r, 2 * r, 2.0f);
    }
    const int montre = point >= 0 ? point : survol;
    if (montre >= 0 && montre < k.n)
    {
        const auto& q = k.p[(size_t) montre];
        const double hz = queueHz() * std::pow (2.0, kickJoue (c.laPiste().kick, c.p.macros (c.piste)).etendue * q.y / 12.0);
        const auto t = (vue == volume ? virgule (droz::gainToDb (q.y, -60.0f), 1) + " dB" : nomNote (hz) + fr (" · ") + juce::String (juce::roundToInt (hz)) + " Hz")
                       + fr (" · ") + juce::String (juce::roundToInt (q.x * duree)) + " ms";
        auto r = juce::Rectangle<float> (placeDe (q).translated (12.0f, -24.0f), placeDe (q).translated (vue == volume ? 122.0f : 162.0f, -4.0f));
        r = r.constrainedWithin (z);
        g.setColour (couleurs::background);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (t, r, juce::Justification::centred);
    }
}

juce::Rectangle<float> GrandVisuel::barre (int h) const
{
    const auto z = zone().reduced (60.0f, 20.0f);
    const float l = z.getWidth() / 7.0f;
    return { z.getX() + (float) h * l + l * 0.3f, z.getY(), l * 0.4f, z.getHeight() - 8.0f };
}

void GrandVisuel::peindreHarmoniques (juce::Graphics& g)
{
    static constexpr const char* noms[] = { "octave", "quinte", "2 octaves", "tierce", "quinte haute", "septième", "3 octaves" };
    const auto joue = kickJoue (c.laPiste().kick, c.p.macros (c.piste));
    for (int h = 0; h < 7; ++h)
    {
        const auto b = barre (h);
        const float v = c.laPiste().kick.harmoniques[(size_t) h];
        const float jouee = joue.harmoniques[(size_t) h]; // avec la macro Harmoniques
        g.setColour (couleurs::line);
        g.fillRoundedRectangle (b, droz::ui::metrics::corner);
        if (jouee > v + 0.004f)
        {
            g.setColour (couleurs::accent.withAlpha (0.35f));
            g.fillRoundedRectangle (b.withTop (b.getBottom() - jouee * b.getHeight()), droz::ui::metrics::corner);
        }
        g.setColour (couleurs::accent);
        g.fillRoundedRectangle (b.withTop (b.getBottom() - std::max (2.0f, v * b.getHeight())), droz::ui::metrics::corner);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText ("x" + juce::String (h + 2) + "  " + fr (noms[h]), b.expanded (40.0f, 0.0f).withY (b.getBottom() + 4.0f).withHeight (16.0f), juce::Justification::centred);
        g.setColour (couleurs::text);
        g.drawText (juce::String (juce::roundToInt (v * 100.0f)) + " %", b.expanded (20.0f, 0.0f).withY (b.getY() - 18.0f).withHeight (16.0f), juce::Justification::centred);
    }
}

void GrandVisuel::peindreDrive (juce::Graphics& g)
{
    // A gauche ce que la saturation fait a l'onde, a droite le spectre du kick
    auto z = zone().reduced (10.0f, 6.0f);
    auto carre = z.removeFromLeft (z.getHeight());
    z.removeFromLeft (30.0f);
    const auto k = kickJoue (c.laPiste().kick, c.p.macros (c.piste));
    const float dose = c.p.macros (c.piste)[5], gain = dose <= 0.005f ? 1.0f : dbGain (dose * 30.0f), comp = std::pow (gain, -0.62f);
    const float plafond = k.plafondDb < -0.05f ? dbGain (k.plafondDb) : 0.0f;
    g.setColour (couleurs::line);
    g.drawRect (carre, 1.0f);
    g.drawLine (carre.getX(), carre.getCentreY(), carre.getRight(), carre.getCentreY());
    g.drawLine (carre.getCentreX(), carre.getY(), carre.getCentreX(), carre.getBottom());
    juce::Path p;
    for (int i = 0; i <= 160; ++i)
    {
        const float e = (float) i / 80.0f - 1.0f;
        float x = e;
        if (gain > 1.001f)
            switch ((int) k.typeDrive)
            {
                case (int) Drive::lampe: x = (std::tanh (x * gain * 0.8f + 0.35f) - 0.3364f) * comp * 1.15f; break;
                case (int) Drive::clipper: x = std::clamp (x * gain, -1.0f, 1.0f) * comp; break;
                case (int) Drive::repli: x = std::sin (std::clamp (x * std::sqrt (gain) * 1.3f, -9.0f, 9.0f)) * std::sqrt (comp); break;
                default: x = std::tanh (x * gain) * comp; break;
            }
        if (plafond > 0.0f)
            x = std::clamp (x, -plafond, plafond) / std::sqrt (plafond);
        const juce::Point<float> q (carre.getX() + (e + 1.0f) * 0.5f * carre.getWidth(), carre.getCentreY() - std::clamp (x, -1.0f, 1.0f) * carre.getHeight() * 0.48f);
        i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
    }
    g.setColour (couleurs::accent);
    g.strokePath (p, juce::PathStrokeType (2.0f));

    auto xHz = [&z] (float hz) { return z.getX() + z.getWidth() * std::log (hz / 25.0f) / std::log (20000.0f / 25.0f); };
    g.setFont (droz::ui::body (11.0f));
    for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        g.setColour (couleurs::line.withAlpha (0.6f));
        g.fillRect (xHz (hz), z.getY(), 1.0f, z.getHeight());
        g.setColour (couleurs::dim);
        g.drawText (hz >= 1000.0f ? juce::String ((int) hz / 1000) + " kHz" : juce::String ((int) hz) + " Hz", juce::Rectangle<float> (xHz (hz) + 3.0f, z.getBottom() - 4.0f, 50.0f, 16.0f), juce::Justification::centredLeft);
    }
    if (spectre.empty())
        return;
    const float pasHz = 48000.0f / (float) (spectre.size() * 2);
    float plus = 1.0e-6f;
    for (float x : spectre)
        plus = std::max (plus, x);
    juce::Path s;
    bool debut = true;
    for (float px = z.getX(); px <= z.getRight(); px += 2.0f)
    {
        const float a = 25.0f * std::pow (20000.0f / 25.0f, (px - z.getX()) / z.getWidth()), b = a * std::pow (800.0f, 2.0f / z.getWidth());
        float v = 0.0f;
        const auto i0 = (size_t) (a / pasHz), i1 = std::min (spectre.size() - 1, std::max (i0, (size_t) (b / pasHz)));
        for (size_t i = i0; i <= i1; ++i)
            v = std::max (v, spectre[i]);
        const float y = z.getY() - z.getHeight() * std::clamp (droz::gainToDb (v / plus, -72.0f) / 72.0f, -1.0f, 0.0f);
        debut ? s.startNewSubPath (px, y) : s.lineTo (px, y);
        debut = false;
    }
    g.setColour (couleurs::text);
    g.strokePath (s, juce::PathStrokeType (1.5f));
}

void GrandVisuel::mouseMove (const juce::MouseEvent& e)
{
    const int s = estKick() && vue <= volume ? pointSous (e.position) : -1;
    if (s != survol)
    {
        survol = s;
        repaint();
    }
}

void GrandVisuel::mouseDown (const juce::MouseEvent& e)
{
    point = segment = -1;
    if (! estKick())
        return c.p.ecouter (c.piste);
    if (vue == harmoniques)
        return mouseDrag (e);
    if (vue == drive)
        return c.p.ecouter (c.piste);
    if (const int q = pointSous (e.position); q >= 0)
    {
        vusAuDepart = 0.0f;
        vusAuDepart = demiTonsVus();
        point = q;
        return;
    }
    const auto& k = courbe();
    const double u = (tempsDe (e.position.x) - departCourbe()) / dureeCourbe();
    if (e.mods.isAltDown())
    {
        for (int i = 0; i + 1 < k.n; ++i)
            if (u >= k.p[(size_t) i].x && u < k.p[(size_t) i + 1].x)
            {
                segment = i;
                courbureDepart = k.p[(size_t) i].courbure;
            }
    }
    else
        c.p.ecouter (c.piste);
}

void GrandVisuel::mouseDrag (const juce::MouseEvent& e)
{
    if (! estKick())
        return;
    if (vue == harmoniques)
    {
        for (int h = 0; h < 7; ++h)
            if (const auto b = barre (h); e.position.x >= b.getX() - 12.0f && e.position.x <= b.getRight() + 12.0f)
                c.p.modifier ([&] (Modele& m) { m.r.pistes[(size_t) c.piste].kick.harmoniques[(size_t) h] = std::clamp ((b.getBottom() - e.position.y) / b.getHeight(), 0.0f, 1.0f); });
        return;
    }
    if (segment >= 0)
        return changerCourbe ([this, &e] (Courbe& k) { k.p[(size_t) segment].courbure = courbureDepart + (float) e.getDistanceFromDragStartY() * 0.01f; });
    if (point < 0)
        return;
    const auto z = zone().reduced (0.0f, 14.0f);
    const float y = std::clamp ((z.getBottom() - e.position.y) / z.getHeight(), 0.0f, 1.0f);
    const auto& k = courbe();
    if (point == k.n - 1) // le dernier point porte la duree : c'est la macro Chute ou Longueur
    {
        const double t = std::max (1.0, tempsDe (e.position.x) - departCourbe()) * 0.001;
        const double v = vue == volume ? std::log (t / 0.08) / std::log (2.5 / 0.08) : std::log (t / 0.012) / std::log (0.4 / 0.012);
        if (auto* p = c.p.parametre (c.piste, vue == volume ? "m3" : "m2"))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost ((float) std::clamp (v, 0.0, 1.0));
            p->endChangeGesture();
        }
    }
    const float u = (float) ((tempsDe (e.position.x) - departCourbe()) / dureeCourbe());
    changerCourbe ([&] (Courbe& q) {
        auto& a = q.p[(size_t) point];
        if (point > 0 && point < q.n - 1)
            a.x = std::clamp (u, q.p[(size_t) point - 1].x + 0.002f, q.p[(size_t) point + 1].x - 0.002f);
        if (vue == volume && point < q.n - 1)
            a.y = y;
    });
    if (vue == hauteur) // le depart monte seul : la queue et les autres points gardent leur note
    {
        const float demi = (z.getBottom() - e.position.y) / z.getHeight() * demiTonsVus();
        c.p.modifier ([&] (Modele& m) {
            auto& kick = m.r.pistes[(size_t) c.piste].kick;
            poserHauteur (kick, point, demi, etendueJouee() / std::max (0.01f, c.laPiste().kick.etendue));
        });
    }
}

void GrandVisuel::mouseUp (const juce::MouseEvent& e)
{
    if (estKick() && (point >= 0 || segment >= 0 || vue == harmoniques) && e.getNumberOfClicks() < 2)
        c.p.ecouter (c.piste); // on entend ce qu'on vient de changer
    point = segment = -1;
    repaint();
}

void GrandVisuel::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! estKick())
        return;
    if (vue == harmoniques)
        return c.p.modifier ([this] (Modele& m) { m.r.pistes[(size_t) c.piste].kick.harmoniques.fill (0.0f); });
    if (vue == drive)
        return;
    const int i = pointSous (e.position);
    if (i > 0 && i < courbe().n - 1)
        changerCourbe ([i] (Courbe& k) {
            for (int j = i; j + 1 < k.n; ++j)
                k.p[(size_t) j] = k.p[(size_t) j + 1];
            --k.n;
        });
    else if (i < 0 && courbe().n < Courbe::maxPoints)
    {
        const auto u = (float) ((tempsDe (e.position.x) - departCourbe()) / dureeCourbe());
        if (u <= 0.0f || u >= 1.0f)
            return;
        const auto z = zone().reduced (0.0f, 14.0f);
        const float y = std::clamp ((z.getBottom() - e.position.y) / z.getHeight() / parValeur(), 0.0f, 1.0f);
        changerCourbe ([u, y] (Courbe& k) {
            int j = 1;
            while (j < k.n - 1 && k.p[(size_t) j].x < u)
                ++j;
            for (int l = k.n; l > j; --l)
                k.p[(size_t) l] = k.p[(size_t) l - 1];
            k.p[(size_t) j] = { u, y, 0.3f };
            ++k.n;
        });
    }
    survol = point = -1;
}

void GrandVisuel::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    zoomer (std::pow (2.0, -(double) w.deltaY * 1.5));
}

//==============================================================================
std::vector<Exclusions::Case> Exclusions::cases() const
{
    std::vector<int> autres;
    for (int i : c.ordre())
        if (const auto& q = c.m.r.pistes[(size_t) i]; i != c.piste && (q.groupe == droz::kit::gHats || q.groupe == droz::kit::gCymbales))
            autres.push_back (i);
    std::vector<Case> l;
    const int n = (int) autres.size(), demi = getWidth() / 2, w = n == 0 ? 0 : std::min (96, (demi - titre - 8) / n);
    for (int cote = 0; cote < 2; ++cote)
        for (int k = 0; k < n; ++k)
        {
            const int i = autres[(size_t) k];
            const bool oui = cote == 0 ? (c.laPiste().coupePistes >> i & 1) != 0 : (c.m.r.pistes[(size_t) i].coupePistes >> c.piste & 1) != 0;
            l.push_back ({ { cote * demi + titre + k * w, 0, w - 4, getHeight() }, i, cote == 0, oui });
        }
    return l;
}

void Exclusions::paint (juce::Graphics& g)
{
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (fr ("Coupé par"), 0, 0, titre, getHeight(), juce::Justification::centredLeft);
    g.drawText ("Il coupe", getWidth() / 2, 0, titre, getHeight(), juce::Justification::centredLeft);
    const auto souris = getMouseXYRelative();
    for (const auto& q : cases())
    {
        const auto r = q.r.toFloat().reduced (0.5f);
        g.setColour (q.oui ? couleurs::accent : isMouseOver() && q.r.contains (souris) ? couleurs::line : couleurs::background);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        if (! q.oui)
        {
            g.setColour (couleurs::line);
            g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
        }
        g.setColour (q.oui ? couleurs::surAccent : couleurs::text);
        g.drawFittedText (fr (droz::kit::info (c.m.r.pistes[(size_t) q.autre].son).nom), q.r.reduced (3, 0), juce::Justification::centred, 1, 0.75f);
    }
}

void Exclusions::mouseDown (const juce::MouseEvent& e)
{
    for (const auto& q : cases())
        if (q.r.contains (e.getPosition()) && ! e.mods.isPopupMenu())
        {
            const int coupee = q.coupeMoi ? c.piste : q.autre, par = q.coupeMoi ? q.autre : c.piste;
            c.p.modifier ([=] (Modele& m) { auto& p = m.r.pistes[(size_t) coupee]; p.coupePistes = (uint16_t) (p.coupePistes ^ (1u << par)); });
            return;
        }
}

//==============================================================================
CarteCouche::CarteCouche (Contexte& contexte, Couche laCouche) : c (contexte), couche (laCouche)
{
    addAndMakeVisible (muette);
    muette.onClick = [this] { changer ([this] (ReglageCouche& q) { q.muette = muette.getToggleState() ? 1 : 0; }); };
    addAndMakeVisible (niveau);
    niveau.setRange (-60.0, 12.0, 0.1);
    niveau.setSkewFactorFromMidPoint (-10.0);
    niveau.setDoubleClickReturnValue (true, 0.0);
    niveau.setTooltip (fr ("Niveau de la couche. Double-clic : 0 dB."));
    niveau.onValueChange = [this] { changer ([this] (ReglageCouche& q) { q.niveauDb = (float) niveau.getValue(); }); };
    if (couche == Couche::matiere)
    {
        addAndMakeVisible (matiere);
        matiere.cadre = true;
        matiere.setTooltip (fr ("La matière ajoutée au kick : une peau, du bois, une pièce, du vinyle... Flèches : la suivante. Clic : la liste. Un fichier audio glissé sur la page va aussi ici."));
        matiere.onPas = [this] (int s) { voisine (s); };
        matiere.onNom = [this] { menuMatiere(); };
    }
    setTooltip (fr ("Clic : écouter la couche seule. Glisser : la décaler dans le temps. Alt + glisser : tourner sa phase. Double-clic : remettre à zéro."));
}

void CarteCouche::changer (const std::function<void (ReglageCouche&)>& f)
{
    c.p.modifier ([&] (Modele& m) { f (m.r.pistes[(size_t) c.piste].kick.couches[(size_t) couche]); });
}

static std::vector<const matieres::Info*> matieresDe (matieres::Place place)
{
    std::vector<const matieres::Info*> l { nullptr }; // aucune
    for (const auto& i : matieres::toutes())
        if (i.place == place)
            l.push_back (&i);
    return l;
}

void CarteCouche::voisine (int sens)
{
    const auto l = matieresDe (matieres::Place::kick);
    const auto it = std::find (l.begin(), l.end(), matieres::lire (c.m.extra[(size_t) c.piste].sample));
    const int n = (int) l.size(), k = (int) (it - l.begin()) % n;
    c.p.poserMatiere (c.piste, l[(size_t) (((k + sens) % n + n) % n)]);
    c.p.ecouter (c.piste);
}

void CarteCouche::menuMatiere()
{
    const auto l = matieresDe (matieres::Place::kick);
    const auto& ici = c.m.extra[(size_t) c.piste].sample;
    juce::PopupMenu m;
    for (size_t i = 0; i < l.size(); ++i)
        m.addItem ((int) i + 1, l[i] == nullptr ? juce::String ("Aucune") : fr (l[i]->nom), true, l[i] == nullptr ? ici.isEmpty() : l[i] == matieres::lire (ici));
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (matiere), [this, l, garde = juce::Component::SafePointer<CarteCouche> (this)] (int r) {
        if (garde == nullptr || r <= 0)
            return;
        c.p.poserMatiere (c.piste, l[(size_t) r - 1]);
        c.p.ecouter (c.piste);
    });
}

void CarteCouche::rafraichir()
{
    if (couche == Couche::matiere)
    {
        const auto& s = c.m.extra[(size_t) c.piste].sample;
        matiere.setTexte (s.isEmpty() ? juce::String ("Aucune") : matieres::nom (s));
    }
    const auto& q = c.laPiste().kick.couches[(size_t) couche];
    muette.setToggleState (q.muette != 0, juce::dontSendNotification);
    if (! niveau.isMouseButtonDown())
        niveau.setValue (q.niveauDb, juce::dontSendNotification);
    repaint();
}

void CarteCouche::majOnde()
{
    std::vector<float> g, d;
    c.rendreCoup (c.piste, g, d, couche == Couche::click ? 0.05f : 0.3f, (int) couche);
    onde = reduire (g, d, 120);
    repaint();
}

void CarteCouche::paint (juce::Graphics& g)
{
    const auto& q = c.laPiste().kick.couches[(size_t) couche];
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (13.0f));
    const auto nom = fr (nomsCouches[(int) couche]);
    g.drawText (nom, 10, 8, 80, 18, juce::Justification::centredLeft);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (fr (naturesCouches[(int) couche]), 14 + juce::GlyphArrangement::getStringWidthInt (droz::ui::body (13.0f), nom), 8, 60, 18, juce::Justification::centredLeft);
    const bool absent = couche == Couche::matiere && c.m.extra[(size_t) c.piste].audio == nullptr;
    const int haut = couche == Couche::matiere ? 56 : 32; // sous le choix de la matiere
    const juce::Rectangle<int> z (10, haut, getWidth() - 20, 78 - haut);
    if (absent)
    {
        g.setFont (droz::ui::body (11.0f));
        const auto manque = c.m.extra[(size_t) c.piste].sample;
        g.drawFittedText (manque.isEmpty() ? fr ("ou glisse un fichier ici") : fr ("Fichier absent :\n") + juce::File::createFileWithoutCheckingPath (manque).getFileName(), z, juce::Justification::centred, 2);
    }
    else
        dessinerOnde (g, z.toFloat(), onde, couleurCouche ((int) couche).withAlpha (q.muette != 0 ? 0.3f : 1.0f));
    g.setFont (droz::ui::body (11.0f));
    g.setColour (couleurs::dim);
    g.drawText (fr ("Décalage"), 10, 84, 70, 16, juce::Justification::centredLeft);
    g.drawText ("Phase", 10, 102, 70, 16, juce::Justification::centredLeft);
    g.setColour (couleurs::text);
    g.drawText (virgule (q.decalageMs, 1) + " ms", getWidth() - 80, 84, 70, 16, juce::Justification::centredRight);
    const bool polarite = couche == Couche::click || couche == Couche::matiere;
    g.drawText (polarite ? (std::abs (q.phase) > 90.0f ? fr ("inversée") : juce::String ("normale")) : juce::String (juce::roundToInt (q.phase)) + fr ("°"), getWidth() - 80, 102, 70, 16, juce::Justification::centredRight);
}

void CarteCouche::resized()
{
    muette.setBounds (getWidth() - 26, 7, 18, 20);
    matiere.setBounds (8, 30, getWidth() - 16, 22);
    niveau.setBounds (6, getHeight() - 30, getWidth() - 12, 20);
}

void CarteCouche::mouseDown (const juce::MouseEvent&) { depart = c.laPiste().kick.couches[(size_t) couche]; }

void CarteCouche::mouseDrag (const juce::MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 3)
        return;
    const auto dx = (float) e.getDistanceFromDragStartX();
    if (e.mods.isAltDown())
    {
        const bool polarite = couche == Couche::click || couche == Couche::matiere;
        const float p = polarite ? (dx > 20.0f ? 180.0f : dx < -20.0f ? 0.0f : depart.phase) : std::remainder (depart.phase + dx * 1.5f, 360.0f);
        changer ([p] (ReglageCouche& q) { q.phase = p; });
    }
    else
        changer ([&] (ReglageCouche& q) { q.decalageMs = std::clamp (depart.decalageMs + std::round (dx) * 0.1f, -10.0f, 30.0f); });
}

void CarteCouche::mouseUp (const juce::MouseEvent& e) { c.p.ecouter (c.piste, 0.8f, e.mouseWasClicked() ? (int) couche : -1); }

void CarteCouche::mouseDoubleClick (const juce::MouseEvent&)
{
    changer ([] (ReglageCouche& q) { q.decalageMs = 0.0f; q.phase = 0.0f; });
}

//==============================================================================
PageSon::PageSon (Contexte& contexte) : Page (contexte), visuel (contexte), exclusions (contexte)
{
    choixPiste.cadre = choixSon.cadre = true;
    choixPiste.setTooltip (fr ("La piste affichée. Flèches : piste suivante ou précédente."));
    choixPiste.onPas = [this] (int s) {
        const auto o = c.ordre();
        if (o.empty())
            return;
        const auto it = std::find (o.begin(), o.end(), c.piste);
        const int k = it == o.end() ? 0 : (int) (it - o.begin()), n = (int) o.size();
        c.choisir (o[(size_t) (((k + s) % n + n) % n)]);
        c.p.ecouter (c.piste);
    };
    choixPiste.onNom = [this] {
        juce::PopupMenu m;
        for (int i : c.ordre())
            m.addColouredItem (i + 1, fr (droz::kit::info (c.m.r.pistes[(size_t) i].son).nom) + fr (" · ") + c.m.nom (i), couleurGroupe (c.m.r, c.m.r.pistes[(size_t) i].groupe), true, i == c.piste);
        m.setLookAndFeel (&getLookAndFeel());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (choixPiste), [this, garde = juce::Component::SafePointer<PageSon> (this)] (int r) {
            if (garde != nullptr && r > 0)
                c.choisir (r - 1);
        });
    };
    choixSon.setTooltip (fr ("Le son de la piste. Flèches : son suivant ou précédent. Clic : bibliothèque."));
    choixSon.onPas = [this] (int s) { sonVoisin (c, c.piste, s); };
    choixSon.onNom = [this] { c.choisirSonPour (c.piste); };
    biblio.setTooltip (fr ("Choisir un son dans la bibliothèque"));
    biblio.onClick = [this] { c.choisirSonPour (c.piste); };
    de.setTooltip (fr ("Varier : tire une autre version de ce son. L'écart se règle en haut."));
    de.onClick = [this] { c.varier (c.piste); };
    bProches.setTooltip (fr ("Les sons d'usine qui ressemblent le plus à celui-ci"));
    bProches.onClick = [this] { c.sonsProches (c.piste); };
    infoMacros.setTooltip (fr ("Les réglages propres à ce type de son. Les six premiers le fabriquent, les six autres le transforment et ne font rien au départ. Ils sont lus à chaque coup : le changement s'entend au coup suivant. Double-clic : valeur du son d'origine. La page Kit en montre six : clique le nom d'un réglage là-bas pour en montrer un autre."));
    ecouter.setTooltip ("Joue la piste");
    ecouter.onClick = [this] { c.p.ecouter (c.piste); };
    reglages.setTooltip (fr ("Groupe, note MIDI, sortie, coupure"));
    reglages.onClick = [this] { menuPiste (c, c.piste, &reglages); };
    importe.setTooltip (fr ("Ajoute un fichier audio à cette piste. Il reste sur ton ordinateur : le projet garde son chemin."));
    importe.onClick = [this] { importer(); };
    retireSample.setTooltip ("Retire le sample de cette piste");
    retireSample.onClick = [this] {
        c.p.modifier ([this] (Modele& m) {
            m.extra[(size_t) c.piste].sample = {};
            m.extra[(size_t) c.piste].audio = nullptr;
            m.extra[(size_t) c.piste].yoy = {};
            m.r.pistes[(size_t) c.piste].sample = {};
        });
    };
    drozSnare.setTooltip (fr ("Droz Snare, de YoY, sur cette piste : ses six layers, ses enveloppes, ses effets et ses presets. Elle remplace le son de la piste (Ctrl + Z revient). Les macros, la présnare et le mixage continuent d'agir dessus."));
    drozSnare.onClick = [this] { c.ouvrirSnareYoy(); };
    aligner.setTooltip (fr ("Cherche la phase et le décalage où les couches se renforcent au lieu de s'annuler."));
    aligner.onClick = [this] { alignerPhases(); };
    variante.setTooltip (fr ("Le modèle de départ de la synthèse"));
    variante.onChange = [this] {
        const int v = variante.getSelectedId() - 1;
        if (v >= 0 && v != c.laPiste().variante)
        {
            c.p.modifier ([this, v] (Modele& m) { m.r.pistes[(size_t) c.piste].variante = (uint8_t) v; });
            c.p.ecouter (c.piste);
        }
    };
    for (auto* b : std::initializer_list<juce::Component*> { &choixPiste, &choixSon, &biblio, &de, &bProches, &infoMacros, &infoBas, &ecouter, &reglages, &importe, &retireSample, &drozSnare, &aligner, &variante, &visuel })
        addAndMakeVisible (*b);

    zoomMoins.setTooltip (fr ("Voir plus long. Aussi à la molette."));
    zoomMoins.onClick = [this] { visuel.zoomer (1.5); };
    zoomPlus.setTooltip (fr ("Voir l'attaque de plus près. Aussi à la molette."));
    zoomPlus.onClick = [this] { visuel.zoomer (1.0 / 1.5); };
    grille.setTooltip (fr ("La grille : en temps du morceau, ou en millisecondes."));
    grille.onClick = [this] { c.p.changerAffichage ([] (Affichage& a) { a.grilleEnMs = ! a.grilleEnMs; }); };
    exclusions.setTooltip (fr ("Les exclusions entre hats et cymbales. À gauche : quand l'un d'eux joue, ce son s'arrête. À droite : ceux que ce son arrête."));
    for (auto* b : std::initializer_list<juce::Component*> { &zoomMoins, &zoomPlus, &grille, &exclusions })
        addAndMakeVisible (*b);

    static constexpr const char* noms[] = { "Hauteur", "Volume", "Harmoniques", "Drive" };
    static constexpr const char* aides[] = { "La hauteur du kick dans le temps. Le premier point est l'entrée : il monte ou descend sans bouger la queue. Double-clic : ajouter ou retirer un point. Alt + glisser entre deux points : plier la courbe.",
                                             "Le volume du kick dans le temps. Mêmes gestes que la hauteur.", "Les harmoniques du corps : il s'entend mieux sur de petites enceintes. Double-clic : tout à zéro.",
                                             "La saturation et le spectre du kick" };
    for (int i = 0; i < 4; ++i)
    {
        auto& b = vues[(size_t) i];
        b.setButtonText (noms[i]);
        b.setTooltip (fr (aides[i]));
        b.setClickingTogglesState (true);
        b.setRadioGroupId (41);
        b.onClick = [this, i] { visuel.vue = (GrandVisuel::Vue) i; visuel.setTooltip (vues[(size_t) i].getTooltip()); visuel.repaint(); accorderGrille(); };
        addAndMakeVisible (b);
    }
    vues[0].setToggleState (true, juce::dontSendNotification);
    visuel.setTooltip (vues[0].getTooltip());
    auto voir = [this] (juce::TextButton& b, bool& quoi, const char* aide) {
        b.setClickingTogglesState (true);
        b.setToggleState (quoi, juce::dontSendNotification);
        b.setTooltip (fr (aide));
        b.onClick = [this, &b, &quoi] { quoi = b.getToggleState(); visuel.repaint(); };
        addAndMakeVisible (b);
    };
    voir (voirCouches, visuel.couches, "Montre chaque couche");
    voir (voirSomme, visuel.somme, "Montre le kick entier");
    voir (voirBasse, visuel.basse, "Montre la basse qui arrive par l'entrée latérale, et où elle annule le kick");

    for (int i = 0; i < nbCouches; ++i)
    {
        cartes[(size_t) i] = std::make_unique<CarteCouche> (c, (Couche) i);
        addAndMakeVisible (*cartes[(size_t) i]);
    }

    auto choixKick = [this] (juce::ComboBox& b, std::initializer_list<const char*> items, const char* aide, uint8_t Kick::*champ) {
        int k = 1;
        for (const char* t : items)
            b.addItem (fr (t), k++);
        b.setTooltip (fr (aide));
        b.onChange = [this, &b, champ] {
            const int v = b.getSelectedId() - 1;
            if (v >= 0 && v != c.laPiste().kick.*champ)
            {
                c.p.modifier ([this, v, champ] (Modele& m) { m.r.pistes[(size_t) c.piste].kick.*champ = (uint8_t) v; });
                c.p.ecouter (c.piste);
            }
        };
        addAndMakeVisible (b);
    };
    choixKick (typeClick, { "Click : souffle", "Click : mailloche", "Click : tic", "Click : grain" }, "La matière du click", &Kick::typeClick);
    choixKick (typeDrive, { "Drive : bande", "Drive : lampe", "Drive : clipper", "Drive : repli" }, "Le caractère de la saturation", &Kick::typeDrive);
    tonalite.setTooltip (fr ("La fin du kick se pose sur la tonique donnée par Cosmogony, l'attaque ne bouge pas."));
    tonalite.onClick = [this] { c.p.modifier ([this] (Modele& m) { m.r.pistes[(size_t) c.piste].kick.suitTonalite = tonalite.getToggleState() ? 1 : 0; }); };
    addAndMakeVisible (tonalite);
    inverse.setTooltip (fr ("Inverse la phase du sample"));
    inverse.onClick = [this] { c.p.modifier ([this] (Modele& m) { m.r.pistes[(size_t) c.piste].sample.inverse = inverse.getToggleState() ? 1 : 0; }); };
    addAndMakeVisible (inverse);

    auto deKick = [this] (const char* nom, const char* aide, const char* unite, double a, double b, double defaut, double milieu, int dec, float Kick::*champ, double facteur = 1.0) {
        knobsKick.push_back (std::make_unique<KnobModele> (
            c, fr (nom), fr (aide), unite, a, b, defaut, milieu, dec, [champ, facteur] (const Modele& m, int p) { return (double) (m.r.pistes[(size_t) p].kick.*champ) * facteur; },
            [champ, facteur] (Modele& m, int p, double v) { m.r.pistes[(size_t) p].kick.*champ = (float) (v / facteur); }));
        addAndMakeVisible (*knobsKick.back());
    };
    deKick ("Étendue", "De combien de demi-tons le kick tombe", " dt", 0, 72, 46, 0, 0, &Kick::etendue);
    deKick ("Clipper", "Plafond du kick : plus bas, plus dense. 0 : éteint.", " dB", -18, 0, 0, 0, 1, &Kick::plafondDb);
    deKick ("Passe-bas", "Coupe les aigus du kick", " Hz", 60, 20000, 20000, 1500, 0, &Kick::passeBas);
    deKick ("Résonance", "Accent à la coupure du passe-bas", " %", 0, 100, 0, 0, 0, &Kick::resonance, 100.0);
    deKick ("Passe-haut", "Coupe l'extrême grave", " Hz", 10, 400, 20, 60, 0, &Kick::passeHaut);

    auto deSample = [this] (const char* nom, const char* aide, const char* unite, double a, double b, double defaut, double milieu, int dec, float ReglageSample::*champ, double facteur = 1.0) {
        knobsSample.push_back (std::make_unique<KnobModele> (
            c, fr (nom), fr (aide), unite, a, b, defaut, milieu, dec, [champ, facteur] (const Modele& m, int p) { return (double) (m.r.pistes[(size_t) p].sample.*champ) * facteur; },
            [champ, facteur] (Modele& m, int p, double v) { m.r.pistes[(size_t) p].sample.*champ = (float) (v / facteur); }));
        addAndMakeVisible (*knobsSample.back());
    };
    deSample ("Sample", "Niveau du sample", " dB", -60, 12, -6, -12, 1, &ReglageSample::niveauDb);
    deSample ("Accord", "Hauteur du sample", " dt", -24, 24, 0, 0, 1, &ReglageSample::demiTons);
    deSample ("Décalage", "Place du sample dans le temps", " ms", 0, 30, 0, 8, 1, &ReglageSample::decalageMs);
    deSample ("Synthèse", "Niveau du son de synthèse à côté du sample", " %", 0, 100, 100, 0, 0, &ReglageSample::synthese, 100.0);

    for (int i = 0; i < 2; ++i)
    {
        addAndMakeVisible (pads[(size_t) i]);
        pads[(size_t) i].setTooltip (fr ("Glisser : les deux réglages à la fois. Double-clic : valeurs du son."));
        pads[(size_t) i].onNeutre = [this, i] {
            const auto q = c.p.affichage().de (c.laPiste().machine).pads[(size_t) i];
            for (int k : { (int) q.x, (int) q.y })
                if (auto* a = c.p.apvts.getParameter (PluginProcessor::id (c.piste, "m") + juce::String (k + 1)))
                {
                    a->beginChangeGesture();
                    a->setValueNotifyingHost (c.m.extra[(size_t) c.piste].macros[(size_t) k]);
                    a->endChangeGesture();
                }
        };
        axes[(size_t) i].setTooltip (fr ("Choisir les deux réglages de ce pad"));
        axes[(size_t) i].onClick = [this, i] { menuAxes (i); };
        addAndMakeVisible (axes[(size_t) i]);
    }
    facePlus.setTooltip (fr ("Six réglages de plus, neutres au départ : ils transforment le kick"));
    facePads.setTooltip (fr ("Deux réglages à la fois, sous le doigt"));

    // Avant le coup
    for (auto* b : { &faceMatiere, &faceElan, &facePlus, &facePads })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (42);
        b->onClick = [this, b] { montrerFace (b == &faceElan ? elanF : b == &facePlus ? plusF : b == &facePads ? padsF : matiereF); };
        addAndMakeVisible (*b);
    }
    faceElan.setTooltip (fr ("Un son qui monte juste avant le coup et le rend plus massif. Il s'annonce tout seul dès que le motif s'est répété une fois."));
    auto choixElan = [this] (juce::ComboBox& b, std::initializer_list<const char*> items, const char* aide, uint8_t Elan::*champ) {
        int k = 1;
        for (const char* t : items)
            b.addItem (fr (t), k++);
        b.setTooltip (fr (aide));
        b.onChange = [this, &b, champ] {
            const int v = b.getSelectedId() - 1;
            if (v >= 0 && v != c.laPiste().elan.*champ)
                changerElan ([v, champ] (Elan& e) { e.*champ = (uint8_t) v; });
        };
        addAndMakeVisible (b);
    };
    choixElan (typeElan, { "Aucun", "Aspiré : le son à l'envers", "Souffle qui monte", "Petites frappes", "Note qui glisse" }, "Ce qu'on entend avant le coup", &Elan::type);
    choixElan (longueurElan, { "1/32", "1/16 triolet", "1/16", "1/8 triolet", "1/8", "1/8 pointé", "1/4" }, "Combien de temps avant le coup", &Elan::longueur);
    noteElan.addItem ("Automatique", 1);
    for (int n = 0; n < 128; ++n)
        noteElan.addItem ("Note " + juce::MidiMessage::getMidiNoteName (n, true, true, 3) + " (" + juce::String (n) + ")", n + 2);
    noteElan.setTooltip (fr ("Automatique : devant les coups francs que choisit Présence, dès que le motif s'est répété. Ou une note MIDI, pour le placer toi-même."));
    noteElan.onChange = [this] {
        const int v = noteElan.getSelectedId() - 2;
        const auto note = (uint8_t) (v < 0 ? 255 : v);
        if (noteElan.getSelectedId() > 0 && note != c.laPiste().elan.note)
            changerElan ([note] (Elan& e) { e.note = note; });
    };
    addAndMakeVisible (noteElan);
    ecouterElan.setTooltip (fr ("Joue l'élan, puis le coup"));
    ecouterElan.onClick = [this] { c.p.ecouterElan (c.piste); };
    addAndMakeVisible (ecouterElan);
    auto deElan = [this] (const char* nom, const char* aide, const char* unite, double a, double b, double defaut, int dec, std::function<double (const Elan&)> lire, std::function<void (Elan&, double)> ecrire) {
        knobsElan.push_back (std::make_unique<KnobModele> (
            c, fr (nom), fr (aide), unite, a, b, defaut, 0, dec, [lire] (const Modele& m, int p) { return lire (m.r.pistes[(size_t) p].elan); },
            [ecrire] (Modele& m, int p, double v) { ecrire (m.r.pistes[(size_t) p].elan, v); }));
        addAndMakeVisible (*knobsElan.back());
    };
    deElan ("Niveau", "Niveau de l'élan par rapport au coup", " dB", -30, 6, -6, 1, [] (const Elan& e) { return (double) e.niveauDb; }, [] (Elan& e, double v) { e.niveauDb = (float) v; });
    deElan ("Timbre", "À gauche plus sombre ou plus grave, à droite plus clair ou plus aigu", " %", 0, 100, 50, 0, [] (const Elan& e) { return (double) e.timbre * 100.0; }, [] (Elan& e, double v) { e.timbre = (float) (v * 0.01); });
    deElan ("Creux", "Le silence juste avant le coup : il le fait claquer", " ms", 0, 80, 10, 0, [] (const Elan& e) { return (double) e.creuxMs; }, [] (Elan& e, double v) { e.creuxMs = (float) v; });
    deElan ("Présence", "À gauche il ne joue qu'en fin de phrase, puis de plus en plus souvent, à droite devant chaque coup", " %", 0, 100, 25, 0, [] (const Elan& e) { return (double) e.presence * 100.0; }, [] (Elan& e, double v) { e.presence = (float) (v * 0.01); });
    deElan ("Coups", "Nombre de petites frappes", "", 1, 6, 2, 0, [] (const Elan& e) { return (double) e.coups; }, [] (Elan& e, double v) { e.coups = (uint8_t) juce::roundToInt (v); });

    relier();
}

void PageSon::changerElan (const std::function<void (Elan&)>& f)
{
    c.p.modifier ([this, &f] (Modele& m) { f (m.r.pistes[(size_t) c.piste].elan); });
    c.p.ecouterElan (c.piste);
}

int PageSon::pisteFantome() const
{
    for (int i = 0; i < nbPistes; ++i)
        if (c.m.r.pistes[(size_t) i].active != 0 && c.m.r.pistes[(size_t) i].varianteDe == c.piste && c.m.r.pistes[(size_t) i].machine == Machine::kickFantome)
            return i;
    return -1;
}

std::vector<int> PageSon::famille() const
{
    std::vector<int> v;
    if (c.laPiste().active == 0)
        return v;
    const int mere = c.m.mere (c.piste) != nullptr ? c.laPiste().varianteDe : c.piste;
    for (int i = 0; i < nbPistes; ++i)
        if (i != c.piste && c.m.r.pistes[(size_t) i].active != 0 && (i == mere || c.m.r.pistes[(size_t) i].varianteDe == mere))
            i == mere ? (void) v.insert (v.begin(), i) : v.push_back (i); // l'originale d'abord
    if (v.size() > 3)
        v.resize (3);
    return v;
}

juce::Rectangle<int> PageSon::ligneLiee (int k) const
{
    const int n = (int) liees.size(), h = n == 0 ? 0 : (rLiees.getHeight() - 36) / n;
    return { rLiees.getX() + 8, rLiees.getY() + 30 + k * h, rLiees.getWidth() - 16, h - 4 };
}

void PageSon::lacherPads()
{
    for (auto& p : pads)
        p.setAxes (nullptr, {}, nullptr, {}); // finit le geste en cours
    padsRelies = {};
}

void PageSon::accorderPads()
{
    const auto machine = c.laPiste().machine;
    const auto& inf = info (machine);
    const auto choisis = c.p.affichage().de (machine).pads;
    for (int i = 0; i < 2; ++i)
    {
        const auto q = choisis[(size_t) i];
        const auto teinte = couleurGroupe (c.m.r, c.laPiste().groupe);
        const std::array<int, 4> relie { c.piste + 1, (int) machine, q.x, q.y };
        if (relie == padsRelies[(size_t) i] && teinte == pads[(size_t) i].couleur)
            continue; // rien de neuf : ne pas couper un glisser
        padsRelies[(size_t) i] = relie;
        auto param = [this] (int k) { return c.p.apvts.getParameter (PluginProcessor::id (c.piste, "m") + juce::String (k + 1)); };
        pads[(size_t) i].couleur = teinte;
        pads[(size_t) i].setAxes (param (q.x), fr (inf.macros[q.x]), param (q.y), fr (inf.macros[q.y]));
        axes[(size_t) i].setButtonText (fr (inf.macros[q.x]) + " x " + fr (inf.macros[q.y]));
    }
}

void PageSon::menuAxes (int pad)
{
    const auto machine = c.laPiste().machine;
    const auto& inf = info (machine);
    const auto q = c.p.affichage().de (machine).pads[(size_t) pad];
    juce::PopupMenu m, x, y;
    for (int i = 0; i < nbMacros; ++i)
    {
        x.addItem (1 + i, fr (inf.macros[i]), true, q.x == i);
        y.addItem (101 + i, fr (inf.macros[i]), true, q.y == i);
    }
    m.addSectionHeader (fr ("Pour chaque piste ") + fr (inf.nom));
    m.addSubMenu ("Gauche-droite : " + fr (inf.macros[q.x]), x);
    m.addSubMenu ("Bas-haut : " + fr (inf.macros[q.y]), y);
    m.addItem (200, fr ("Remettre le pad de départ"));
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&axes[(size_t) pad]), [this, pad, machine, garde = juce::Component::SafePointer<PageSon> (this)] (int r) {
        if (garde == nullptr || r == 0)
            return;
        c.p.changerAffichage ([&] (Affichage& a) {
            if (r == 200)
                a.m[(size_t) machine].pads[(size_t) pad] = info (machine).pads[pad];
            else
                a.axe (machine, pad, r > 100, (r - 1) % 100);
        });
    });
}

void PageSon::relier()
{
    const auto machine = c.laPiste().machine;
    lacherPads(); // avant finirGestes : chaque geste n'est fini qu'une fois
    c.p.finirGestes();
    liens.clear();
    const auto& inf = info (machine);
    for (int i = 0; i < nbMacros; ++i)
    {
        auto& k = macros[(size_t) i];
        if (k != nullptr)
            removeChildComponent (k.get());
        k = std::make_unique<droz::ui::Knob> (fr (inf.macros[i]), fr (inf.aides[i]) + fr (". Double-clic : valeur du son."), " %");
        if (neutreMacro (i) > 0.0f)
            k->slider.getProperties().set ("drozMilieu", true); // a double sens : l'arc part du centre
        addAndMakeVisible (*k);
        liens.push_back (std::make_unique<AttacheSlider> (c.p.apvts, PluginProcessor::id (c.piste, "m") + juce::String (i + 1), k->slider));
    }
    static constexpr const char* ids[] = { "niveau", "pan", "delai", "reverb" };
    static constexpr const char* noms[] = { "Niveau", "Pan", "Délai", "Reverb" };
    static constexpr const char* aides[] = { "Niveau de la piste", "Gauche ou droite", "Envoi vers le délai", "Envoi vers la reverb" };
    static constexpr const char* unites[] = { " dB", " %", " %", " %" };
    for (int i = 0; i < 4; ++i)
    {
        auto& k = mix[(size_t) i];
        if (k != nullptr)
            removeChildComponent (k.get());
        k = std::make_unique<droz::ui::Knob> (fr (noms[i]), fr (aides[i]), unites[i]);
        addAndMakeVisible (*k);
        liens.push_back (std::make_unique<AttacheSlider> (c.p.apvts, PluginProcessor::id (c.piste, ids[i]), k->slider));
        k->slider.setNumDecimalPlacesToDisplay (i == 0 ? 1 : 0);
    }
    for (auto& k : macros)
        k->slider.setNumDecimalPlacesToDisplay (0);
    mix[0]->slider.setDoubleClickReturnValue (true, 0.0);
    pisteReliee = c.piste;
    machineReliee = machine;
    // Les controles neufs reprennent l'habillage de l'editeur
    for (auto& k : macros)
        k->sendLookAndFeelChange();
    for (auto& k : mix)
        k->sendLookAndFeelChange();
}

void PageSon::accorderGrille()
{
    grille.setButtonText (c.p.affichage().grilleEnMs ? "ms" : "temps");
    const bool temps = ! kick() || visuel.vue <= GrandVisuel::volume;
    for (auto* b : { &zoomMoins, &zoomPlus, &grille })
        b->setVisible (temps);
}

void PageSon::rafraichir()
{
    if (c.laPiste().active == 0)
        if (const auto o = c.ordre(); ! o.empty())
            c.piste = o.front();
    const auto& p = c.laPiste();
    if (pisteReliee != c.piste || machineReliee != p.machine)
        relier();
    choixPiste.setTexte (fr (droz::kit::info (p.son).nom));
    choixSon.setTexte (c.m.nom (c.piste));
    variante.clear (juce::dontSendNotification);
    for (int v = 0; v < nbVariantes (p.machine); ++v)
        variante.addItem (fr (nomVariante (p.machine, v)), v + 1);
    variante.setSelectedId (p.variante + 1, juce::dontSendNotification);
    for (int i = 0; i < nbMacros; ++i)
        macros[(size_t) i]->slider.setDoubleClickReturnValue (true, c.m.extra[(size_t) c.piste].macros[(size_t) i] * 100.0f);

    drozSnare.setVisible (p.active != 0 && (p.machine == Machine::snare || p.machine == Machine::clap));
    drozSnare.setToggleState (c.m.extra[(size_t) c.piste].yoy.isNotEmpty(), juce::dontSendNotification);
    variante.setVisible (c.m.extra[(size_t) c.piste].yoy.isEmpty());
    const bool k = kick(), s = c.m.extra[(size_t) c.piste].sample.isNotEmpty();
    for (auto& v : vues) v.setVisible (k);
    for (auto* b : std::initializer_list<juce::Component*> { &voirCouches, &voirSomme, &voirBasse, &aligner })
        b->setVisible (k);
    if (! k && face > elanF)
        face = matiereF;
    const bool matiere = face == matiereF, elan = face == elanF, actif = p.elan.type != 0;
    for (auto* b : std::initializer_list<juce::Component*> { &typeClick, &typeDrive, &tonalite })
        b->setVisible (k && matiere);
    faceMatiere.setButtonText (k ? fr ("Matière et filtres") : fr ("Couche de sample"));
    faceMatiere.setTooltip (k ? fr ("Click, saturation et filtres du kick") : fr ("Un fichier audio joué avec la synthèse"));
    faceMatiere.setToggleState (matiere, juce::dontSendNotification);
    const auto g = p.groupe == droz::kit::gKick ? "Prékick" : p.groupe == droz::kit::gSnare ? "Présnare" : "Préperc";
    faceElan.setButtonText (fr (g) + (actif ? fr (" ·") : juce::String()));
    faceElan.setToggleState (elan, juce::dontSendNotification);
    facePlus.setToggleState (face == plusF, juce::dontSendNotification);
    facePads.setToggleState (face == padsF, juce::dontSendNotification);
    facePlus.setVisible (k);
    facePads.setVisible (k);
    for (int i = nbBase; i < nbMacros; ++i)
        macros[(size_t) i]->setVisible (! k || face == plusF);
    for (int i = 0; i < 2; ++i)
    {
        pads[(size_t) i].setVisible (! k || face == padsF);
        axes[(size_t) i].setVisible (! k || face == padsF);
    }
    accorderPads();
    typeElan.setVisible (elan);
    infoBas.setTooltip (elan ? fr ("Un son qui monte juste avant le coup et le rend plus massif. La machine l'apprend du motif déjà joué : il part dès la deuxième mesure. Présence : à gauche il ne marque que les fins de phrase, à droite il joue devant chaque coup. Le dé n'y touche pas.")
                             : k && face == plusF ? facePlus.getTooltip()
                             : k && face == padsF ? fr ("Chaque pad tourne deux réglages qui jouent l'un contre l'autre. Le bouton au-dessus en choisit d'autres.")
                             : k ? fr ("La matière de l'attaque, la saturation et les filtres du kick.") : fr ("Un fichier audio joué avec la synthèse. Il reste sur ton ordinateur : le projet garde son chemin. Le dé le laisse en place."));
    typeElan.setSelectedId (p.elan.type + 1, juce::dontSendNotification);
    longueurElan.setSelectedId (p.elan.longueur + 1, juce::dontSendNotification);
    for (int n = 0; n < 128; ++n) // une note qui joue deja une piste, ou l'elan d'une autre, n'est pas libre
    {
        bool libre = true;
        for (int i = 0; i < nbPistes; ++i)
        {
            const auto& q = c.m.r.pistes[(size_t) i];
            libre = libre && (q.active == 0 || (q.note != n && (i == c.piste || q.elan.type == 0 || q.elan.note != n)));
        }
        noteElan.setItemEnabled (n + 2, libre || n == p.elan.note);
    }
    noteElan.setSelectedId (p.elan.note > 127 ? 1 : p.elan.note + 2, juce::dontSendNotification);
    for (auto* b : std::initializer_list<juce::Component*> { &longueurElan, &noteElan, &ecouterElan })
        b->setVisible (elan && actif);
    for (size_t i = 0; i < knobsElan.size(); ++i)
    {
        knobsElan[i]->setVisible (elan && actif && (i != 3 || p.elan.note > 127) && (i < 4 || p.elan.type == (uint8_t) TypeElan::frappes));
        knobsElan[i]->rafraichir();
    }
    for (auto& carte : cartes)
    {
        carte->setVisible (k);
        carte->rafraichir();
    }
    for (auto& q : knobsKick) { q->setVisible (k && matiere); q->rafraichir(); }
    for (auto& q : knobsSample) { q->setVisible (! k && s && matiere); q->rafraichir(); }
    for (auto& q : mix) q->setVisible (! k);
    inverse.setVisible (! k && s && matiere);
    inverse.setToggleState (p.sample.inverse != 0, juce::dontSendNotification);
    retireSample.setVisible (s);
    typeClick.setSelectedId (p.kick.typeClick + 1, juce::dontSendNotification);
    typeDrive.setSelectedId (p.kick.typeDrive + 1, juce::dontSendNotification);
    tonalite.setToggleState (p.kick.suitTonalite != 0, juce::dontSendNotification);
    accorderGrille();
    exclusions.setVisible (cymbale());
    exclusions.repaint();
    visuel.oublier();
    fantomeVu = 0;
    lieesVues = 0;
    liees = k ? std::vector<int>() : famille();
    resized();
    repaint();
}

void PageSon::tic()
{
    visuel.tic();
    for (auto& q : pads)
        q.suivre();
    if (! liees.empty())
    {
        uint64_t h = 1;
        for (int i : liees)
            h = h * 1099511628211ull ^ c.empreinte (i);
        if (h != lieesVues)
        {
            lieesVues = h;
            for (size_t k = 0; k < liees.size(); ++k)
            {
                std::vector<float> g, d;
                c.rendreCoup (liees[k], g, d, 0.4f);
                ondesLiees[k] = reduire (g, d, 60);
            }
            repaint (rLiees);
        }
    }
    if (kick())
    {
        const auto h = c.empreinte (c.piste);
        const int f = pisteFantome();
        const auto hf = h ^ (f >= 0 ? c.empreinte (f) : 1ull);
        if (hf != fantomeVu)
        {
            fantomeVu = hf;
            for (auto& carte : cartes)
                carte->majOnde();
            if (f >= 0)
            {
                std::vector<float> g, d;
                c.rendreCoup (f, g, d, 0.4f);
                ondeFantome = reduire (g, d, 270);
            }
            std::vector<float> g, d;
            c.rendreCoup (c.piste, g, d, 0.4f);
            ondeComplete = reduire (g, d, 270);
            repaint (rFantome);
        }
    }
}

void PageSon::resized()
{
    const int w = getWidth();
    choixPiste.setBounds (0, 0, 150, 28);
    choixSon.setBounds (156, 0, 196, 28);
    biblio.setBounds (358, 0, 30, 28);
    de.setBounds (394, 0, 30, 28);
    bProches.setBounds (430, 0, 88, 28);
    variante.setBounds (524, 0, 122, 28);
    ecouter.setBounds (652, 0, 88, 28);
    retireSample.setBounds (746, 0, 76, 28);
    importe.setBounds (828, 0, 70, 28);
    drozSnare.setBounds (904, 0, 92, 28);
    reglages.setBounds (w - 66, 0, 66, 28);
    if (kick())
    {
        int x = 0;
        for (auto& b : vues)
        {
            const int l = 34 + juce::GlyphArrangement::getStringWidthInt (droz::ui::caps (10.0f), droz::ui::upper (b.getButtonText()));
            b.setBounds (x, 38, l, 24);
            x += l + 6;
        }
        x += 60;
        for (auto* b : { &voirCouches, &voirSomme, &voirBasse })
        {
            b->setBounds (x, 38, 84, 24);
            x += 90;
        }
        aligner.setBounds (w - 180, 38, 180, 24);
        visuel.setBounds (0, 70, w, 222);
        const int lc = 146;
        for (int i = 0; i < nbCouches; ++i)
            cartes[(size_t) i]->setBounds (i * (lc + 8), 320, lc, 156);
        const int xm = nbCouches * (lc + 8), bas = 486;
        rMacros = { xm, 320, w - xm, 156 };
        const int lk = (rMacros.getWidth() - 16) / nbBase;
        for (int i = 0; i < nbBase; ++i)
            macros[(size_t) i]->setBounds (xm + 8 + i * lk, rMacros.getY() + 34, lk, 108);
        rFantome = { 0, bas, 300, getHeight() - bas };
        rFantomeBas = rFantome.withTrimmedTop (rFantome.getHeight() * 56 / 100);
        rForme = { 308, bas, w - 308, getHeight() - bas };
        typeClick.setBounds (rForme.getX() + 14, bas + 48, 168, 24);
        typeDrive.setBounds (rForme.getX() + 14, bas + 80, 168, 24);
        tonalite.setBounds (rForme.getX() + 14, bas + 114, 200, 24);
        for (size_t i = 0; i < knobsKick.size(); ++i)
            knobsKick[i]->setBounds (rForme.getX() + 236 + (int) i * 100, bas + 46, 90, 116);
        const int lp = (rForme.getWidth() - 28) / nbBase;
        for (int i = nbBase; i < nbMacros; ++i)
            macros[(size_t) i]->setBounds (rForme.getX() + 14 + (i - nbBase) * lp, bas + 46, lp, 116);
        const int la = (rForme.getWidth() - 36) / 2;
        for (int i = 0; i < 2; ++i)
        {
            const int x0 = rForme.getX() + 14 + i * (la + 8);
            axes[(size_t) i].setBounds (x0, bas + 36, la, 20);
            pads[(size_t) i].setBounds (x0, bas + 60, la, rForme.getHeight() - 70);
        }
        rSample = rMix = rLiees = {};
    }
    else
    {
        visuel.setBounds (0, 38, w, cymbale() ? 182 : 216);
        exclusions.setBounds (8, 227, w - 16, 26);
        rMacros = { 0, 262, w, 260 };
        const int lk = 104, x0 = 14 + lk * nbBase + 18, la = (w - x0 - 20) / 2;
        for (int i = 0; i < nbMacros; ++i)
            macros[(size_t) i]->setBounds (14 + (i % nbBase) * lk, 288 + (i / nbBase) * 116, lk, 108);
        for (int i = 0; i < 2; ++i)
        {
            axes[(size_t) i].setBounds (x0 + i * (la + 8), 290, la, 20);
            pads[(size_t) i].setBounds (x0 + i * (la + 8), 314, la, 196);
        }
        // Une piste liee a d'autres (fantome, rim) montre a gauche le chemin vers elles, comme la page Kick
        const int decale = liees.empty() ? 0 : 158;
        rLiees = { 0, 530, liees.empty() ? 0 : 150, getHeight() - 530 };
        rSample = { decale, 530, 632, getHeight() - 530 };
        rMix = { decale + 640, 530, w - 640 - decale, getHeight() - 530 };
        for (size_t i = 0; i < knobsSample.size(); ++i)
            knobsSample[i]->setBounds (decale + 10 + (int) i * 100, 562, 90, 108);
        inverse.setBounds (decale + 440, 596, 170, 24);
        const int lm = (rMix.getWidth() - 12) / 4;
        for (int i = 0; i < 4; ++i)
            mix[(size_t) i]->setBounds (rMix.getX() + 6 + i * lm, 562, lm - 2, 108);
        rForme = rFantome = {};
    }
    const auto v = visuel.getBounds();
    grille.setBounds (v.getRight() - 74, v.getY() + 8, 66, 22);
    zoomPlus.setBounds (v.getRight() - 106, v.getY() + 8, 28, 22);
    zoomMoins.setBounds (v.getRight() - 138, v.getY() + 8, 28, 22);
    infoMacros.setBounds (rMacros.getRight() - 24, rMacros.getY() + 8, 16, 16);
    const auto r = kick() ? rForme : rSample;
    auto large = [] (const juce::TextButton& b) { return 26 + juce::GlyphArrangement::getStringWidthInt (droz::ui::caps (10.0f), droz::ui::upper (b.getButtonText())); };
    faceMatiere.setBounds (r.getX() + 8, r.getY() + 6, large (faceMatiere), 22);
    faceElan.setBounds (faceMatiere.getRight() + 6, r.getY() + 6, large (faceElan), 22);
    facePlus.setBounds (faceElan.getRight() + 6, r.getY() + 6, large (facePlus), 22);
    facePads.setBounds (facePlus.getRight() + 6, r.getY() + 6, large (facePads), 22);
    ecouterElan.setBounds (r.getRight() - 98, r.getY() + 6, 90, 22);
    typeElan.setBounds (r.getX() + 14, r.getY() + 38, 190, 24);
    infoBas.setBounds ((kick() ? facePads : faceElan).getRight() + 10, r.getY() + 9, 16, 16);
    longueurElan.setBounds (r.getX() + 14, r.getY() + 68, 190, 24);
    noteElan.setBounds (r.getX() + 14, r.getY() + 98, 190, 24);
    for (size_t i = 0; i < knobsElan.size(); ++i)
        knobsElan[i]->setBounds (r.getX() + 212 + (int) i * 84, r.getY() + 32, 82, 108);
}

static void dessinerAideElan (juce::Graphics& g, juce::Rectangle<int> r)
{
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawFittedText (fr ("Choisis ce qui monte avant le coup. La machine l'apprend du motif : il part dès la deuxième mesure."), r.withTrimmedLeft (220).reduced (12, 32), juce::Justification::centredLeft, 3);
}

void PageSon::paint (juce::Graphics& g)
{
    if (kick())
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("VOIR", voirCouches.getX() - 48, 38, 42, 24, juce::Justification::centredRight);
        g.drawText ("COUCHES", 0, 298, 80, 18, juce::Justification::centredLeft);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("glisser l'onde pour décaler, Alt pour tourner la phase, clic pour écouter la couche seule"), 78, 298, 600, 18, juce::Justification::centredLeft);
        droz::ui::drawPanel (g, rMacros, fr ("Réglages du kick"));
        droz::ui::drawPanel (g, rForme, {});
        if ((face == elanF) && c.laPiste().elan.type == 0)
            dessinerAideElan (g, rForme);
        // Le kick entier (toutes ses couches ensemble), et son fantome dessous, sur la meme duree
        auto z = droz::ui::drawPanel (g, rFantome, "Kick complet");
        const int f = pisteFantome();
        const auto teinte = couleurGroupe (c.m.r, c.laPiste().groupe);
        dessinerOnde (g, z.removeFromTop (rFantomeBas.getY() - z.getY() - 4).toFloat(), ondeComplete, teinte);
        z.removeFromTop (4);
        g.setColour (couleurs::line);
        g.fillRect (z.removeFromTop (1));
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (fr ("Kick fantôme")), z.removeFromTop (20), juce::Justification::centredLeft);
        g.setFont (droz::ui::body (11.0f));
        if (f >= 0)
        {
            g.drawText (fr ("clic : sa page"), z.withY (z.getY() - 20).withHeight (20), juce::Justification::centredRight);
            dessinerOnde (g, z.toFloat(), ondeFantome, teinte);
        }
        else
        {
            g.setColour (couleurs::dim);
            g.drawFittedText (fr ("Pas de kick fantôme lié à ce kick."), z, juce::Justification::centredLeft, 2);
        }
        return;
    }
    droz::ui::drawPanel (g, rMacros, fr ("Réglages du son"));
    droz::ui::drawPanel (g, rSample, {});
    droz::ui::drawPanel (g, rMix, "Mixage");
    if (! liees.empty())
    {
        const bool fantome = c.m.mere (c.piste) != nullptr;
        droz::ui::drawPanel (g, rLiees, fantome ? fr ("Revenir à") : fr ("Liées"));
        for (size_t k = 0; k < liees.size(); ++k)
        {
            const auto& q = c.m.r.pistes[(size_t) liees[k]];
            const auto l = ligneLiee ((int) k);
            const bool dessus = l.contains (getMouseXYRelative());
            g.setColour (dessus ? couleurs::dim : couleurs::line);
            g.drawRoundedRectangle (l.toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.0f);
            dessinerOnde (g, l.reduced (8, 4).withTrimmedTop (18).toFloat(), ondesLiees[k], couleurGroupe (c.m.r, q.groupe).withAlpha (dessus ? 1.0f : 0.7f));
            g.setColour (couleurs::text);
            g.setFont (droz::ui::body (12.0f));
            g.drawText ((fantome && (int) k == 0 ? fr ("‹ ") : juce::String()) + fr (droz::kit::info (q.son).nom), l.reduced (8, 3).withHeight (17), juce::Justification::centredLeft, true);
        }
    }
    if ((face == elanF))
    {
        if (c.laPiste().elan.type == 0)
            dessinerAideElan (g, rSample);
        return;
    }
    const auto& e = c.m.extra[(size_t) c.piste];
    if (e.sample.isEmpty() || e.audio == nullptr)
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (12.0f));
        if (e.sample.isEmpty())
            g.drawFittedText (fr ("Glisse un fichier audio sur cette page pour l'ajouter au son de synthèse."), rSample.reduced (14), juce::Justification::centred, 2);
        else
            g.drawText (fr ("Fichier absent : ") + juce::File::createFileWithoutCheckingPath (e.sample).getFileName(), rSample.getX() + 430, 560, 190, 18, juce::Justification::centredLeft, true);
    }
}

void PageSon::mouseUp (const juce::MouseEvent& e)
{
    for (size_t k = 0; k < liees.size(); ++k)
        if (ligneLiee ((int) k).contains (e.getPosition()))
        {
            const int i = liees[k]; // choisir refait la liste
            c.choisir (i);
            c.p.ecouter (i);
            return;
        }
    if (kick() && rFantome.contains (e.getPosition()) && ! rFantomeBas.contains (e.getPosition()))
        c.p.ecouter (c.piste);
    else if (kick() && rFantomeBas.contains (e.getPosition()))
        if (const int f = pisteFantome(); f >= 0)
        {
            c.choisir (f);
            c.p.ecouter (f);
        }
}

bool PageSon::isInterestedInFileDrag (const juce::StringArray& f)
{
    return f.size() == 1 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3");
}

void PageSon::filesDropped (const juce::StringArray& f, int, int)
{
    if (c.p.chargerSample (c.piste, juce::File (f[0])))
        c.p.ecouter (c.piste);
    else
        c.dire (fr ("Ce fichier ne se lit pas : ") + juce::File (f[0]).getFileName());
}

void PageSon::importer()
{
    choix = std::make_unique<juce::FileChooser> ("Importer un sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [garde = juce::Component::SafePointer<PageSon> (this)] (const juce::FileChooser& f) {
        if (garde != nullptr && f.getResult().existsAsFile())
            garde->filesDropped ({ f.getResult().getFullPathName() }, 0, 0);
    });
}

void PageSon::alignerPhases()
{
    // Reference : le corps. Chaque couche cherche la place ou elle s'ajoute le mieux a lui sur ses 60 premieres ms.
    if (! kick())
        return;
    auto essai = c.m;
    auto& k = essai.r.pistes[(size_t) c.piste].kick;
    const auto mac = c.p.macros (c.piste);
    const auto audio = c.m.extra[(size_t) c.piste].audio;
    auto rendre = [&] (int couche) {
        std::vector<float> g, d;
        usine::rendreCoup (essai.r.pistes[(size_t) c.piste], mac, nullptr, nullptr, 48000.0, g, d, 0.12f, couche, 0.8f, audio != nullptr ? audio->vue() : Son2 {});
        return g;
    };
    for (auto& q : k.couches)
        if (&q != &k.couches[(size_t) Couche::corps])
            q.decalageMs = std::max (0.0f, q.decalageMs);
    k.couches[(size_t) Couche::corps].decalageMs = std::max (0.0f, k.couches[(size_t) Couche::corps].decalageMs);
    const auto corps = rendre ((int) Couche::corps);
    if (std::none_of (corps.begin(), corps.end(), [] (float x) { return std::abs (x) > 1.0e-4f; }))
        return c.dire (fr ("Aligner les phases se fait sur le corps du kick : il est muet."));
    auto accord = [&corps] (const std::vector<float>& x, int saut, size_t n) {
        double s = 0.0;
        for (size_t i = 0; i < n; ++i)
            if (const auto j = (long) i - saut; j >= 0 && j < (long) x.size())
                s += (double) corps[i] * x[(size_t) j];
        return s;
    };
    {
        auto& sub = k.couches[(size_t) Couche::sub];
        double mieux = -1.0e30;
        float garde = sub.phase;
        for (int a = -180; a < 180; a += 10)
        {
            sub.phase = (float) a;
            if (const double s = accord (rendre ((int) Couche::sub), 0, corps.size()); s > mieux)
            {
                mieux = s;
                garde = (float) a;
            }
        }
        sub.phase = garde;
    }
    for (auto couche : { Couche::click, Couche::matiere })
    {
        if (couche == Couche::matiere && audio == nullptr)
            continue;
        auto& q = k.couches[(size_t) couche];
        const auto x = rendre ((int) couche);
        double mieux = 0.0;
        float decalage = q.decalageMs;
        bool retourne = false;
        for (int s = -96; s <= 96; s += 4) // deux millisecondes de chaque cote
        {
            const float nouveau = q.decalageMs + (float) s / 48.0f;
            if (nouveau < 0.0f)
                continue;
            const double a = accord (x, s, 2880);
            if (std::abs (a) > mieux * 1.02)
            {
                mieux = std::abs (a);
                decalage = nouveau;
                retourne = a < 0.0;
            }
        }
        q.decalageMs = std::round (decalage * 10.0f) * 0.1f;
        if (retourne)
            q.phase = std::abs (q.phase) > 90.0f ? 0.0f : 180.0f;
    }
    c.p.modifier ([&] (Modele& m) { m.r.pistes[(size_t) c.piste].kick.couches = k.couches; });
    c.p.ecouter (c.piste);
    c.dire (fr ("Phases alignées : sub ") + juce::String (juce::roundToInt (k.couches[0].phase)) + fr ("°, click ") + virgule (k.couches[2].decalageMs, 1) + " ms");
}
} // namespace ddm::ui
