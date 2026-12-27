#include "VueBreak.h"

#include "../moteur/Generateur.h"
#include "Ecrans.h"

namespace pf::ui
{
namespace c = pf::look::colours;

namespace
{
const char* nomsCourbes[] = { "ACCENTS", "PITCH", "TIGHTNESS", "HAAS" };
const juce::Colour teintesCourbes[] = { pf::look::colours::accent, pf::ui::neon::cyan, pf::ui::neon::magenta, pf::ui::neon::phosphore };
// Pitch : plus fin autour de 0 (position = racine de |demi-tons| / 12).
float pitchVersPos (float v) { return (v < 0.0f ? -1.0f : 1.0f) * std::sqrt (std::abs (v) / 12.0f); }
float posVersPitch (float n) { return (n < 0.0f ? -1.0f : 1.0f) * 12.0f * n * n; }
} // namespace

//==============================================================================
RenduBreak::RenduBreak (PluginProcessor& p) : juce::Thread ("Patafill rendu du break"), proc (p)
{
    startThread (juce::Thread::Priority::low);
}

RenduBreak::~RenduBreak()
{
    signalThreadShouldExit();
    notify();
    stopThread (4000);
}

void RenduBreak::demander()
{
    demande = true;
    notify();
}

bool RenduBreak::recuperer (juce::AudioBuffer<float>& a, double& sr)
{
    const juce::ScopedLock l (verrou);
    if (! nouveau)
        return false;
    nouveau = false;
    a.makeCopyOf (resultat);
    sr = srResultat;
    return true;
}

void RenduBreak::run()
{
    while (! threadShouldExit())
    {
        if (! demande.exchange (false))
        {
            wait (200);
            continue;
        }
        travail = true;
        double sr = 48000.0;
        auto b = proc.rendreFillCourant (true, sr);
        travail = false;
        const juce::ScopedLock l (verrou);
        resultat = std::move (b);
        srResultat = sr;
        nouveau = true;
    }
}

//==============================================================================
VueBreak::VueBreak (PluginProcessor& p, Selection& s) : proc (p), selection (s), rendu (p)
{
    setTooltip (u8 ("Le break rendu, chaîne master comprise : chaque réglage se voit sur l'onde.\n"
                    "Glisser une pastille à gauche / droite : la déplacer ; la lâcher sur une autre : les intervertir.\n"
                    "Ctrl (même en cours de route) : la copier, elle écrase le coup visé.\n"
                    "Tirer un rectangle sur le vide : sélectionner des pas. Suppr : effacer · Ctrl + D : dupliquer juste après · "
                    "Ctrl + C / Ctrl + V : copier, coller sous la souris (en écrasant) · Échap : désélectionner.\n"
                    "Avec une sélection, Generate et Mutate ne changent que la sélection.\n"
                    "Glisser en haut / bas : nombre de ratchets (1 à 4) · Maj + clic : ratchet suivant · Alt + glisser : vélocité.\n"
                    "Double-clic sur une pastille : la retirer ; ailleurs : ajouter un coup du son choisi. Lâcher une lane ici : ajouter un de ses coups.\n"
                    "Un seul coup par pas (Suppr : retirer le coup choisi). En bas, en marches : accents, pitch, tightness (en haut épais, "
                    "en bas serré), Haas (±20 ms). Alt : remettre à zéro sous la souris · Maj : réglage fin.\n"
                    "Un pas à ratchet se divise en sous-pas, sur toutes les courbes (accents compris). Double-clic sur une courbe : toute la courbe à zéro. "
                    "Le dé : une courbe au hasard (seulement la sélection s'il y en a une)."));
    setWantsKeyboardFocus (true);
}

bool VueBreak::editable() const { return ! proc.params.verrou(); }

juce::Rectangle<float> VueBreak::zoneOnde() const
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    r.removeFromTop (16.0f);
    r.removeFromBottom (nbCourbes * hauteurCourbe + (nbCourbes - 1) * ecartCourbe + 6.0f);
    return r;
}

juce::Rectangle<float> VueBreak::zoneCourbes() const
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    return r.removeFromBottom (nbCourbes * hauteurCourbe + (nbCourbes - 1) * ecartCourbe);
}

juce::Rectangle<float> VueBreak::zoneCourbe (int k) const
{
    const auto z = zoneCourbes();
    return z.withY (z.getY() + static_cast<float> (k) * (hauteurCourbe + ecartCourbe)).withHeight (hauteurCourbe);
}

juce::Rectangle<float> VueBreak::boutonDe (int k) const
{
    const auto z = zoneCourbe (k);
    const float x = xDeTic (proc.fillCourant().tics) + 10.0f;
    return { x, z.getCentreY() - 9.0f, 18.0f, 18.0f };
}

int VueBreak::sousPas (const Fill& f, int i) const
{
    int n = 1;
    for (int k = 0; k < f.nbCoups; ++k)
        if (f.pasA (f.coups[k].tic) == i)
            n = std::max (n, static_cast<int> (f.coups[k].ratchet));
    return n;
}

float VueBreak::valeurCourbe (const Fill& f, int k, int i, int sous) const
{
    if (sous > 0)
        for (int j = 0; j < f.nbCoups; ++j)
            if (f.pasA (f.coups[j].tic) == i && f.coups[j].ratchet > sous)
            {
                const auto& cp = f.coups[j];
                if (k == 0)
                    return cp.accentRatchet[sous] < 0.0f ? f.accents[i] : cp.accentRatchet[sous];
                return k == 1 ? cp.pitchRatchet[sous] : (k == 2 ? cp.serreRatchet[sous] : cp.haasRatchet[sous]);
            }
    if (k == 0)
        return f.accents[i];
    return k == 1 ? f.pitchs[i] : (k == 2 ? f.serres[i] : f.haass[i]);
}

float VueBreak::xDeTic (double tic) const
{
    const auto& f = proc.fillCourant();
    const auto z = zoneOnde();
    // Le fill occupe 86 % de la largeur ; la queue (reverb, fin des sons) se lit apres, a la meme echelle.
    return z.getX() + z.getWidth() * 0.86f * static_cast<float> (tic / std::max (1, f.tics));
}

int VueBreak::ticDeX (float x, const Fill& f) const
{
    const auto z = zoneOnde();
    const int pas = std::max (1, f.caseTics);
    const double t = (x - z.getX()) / (z.getWidth() * 0.86f) * f.tics;
    return juce::jlimit (0, std::max (0, f.tics - pas), static_cast<int> (std::floor (t / pas + 0.5)) * pas);
}

int VueBreak::laneDe (int son) const
{
    for (size_t k = 0; k < lanes.size(); ++k)
        if (lanes[k] == son)
            return static_cast<int> (k);
    return -1;
}

juce::Colour VueBreak::couleurSon (int son) const
{
    const int l = laneDe (son);
    return l >= 0 ? couleurLane (l) : c::dim;
}

juce::Rectangle<float> VueBreak::rectCoup (const Fill& f, int i) const
{
    const auto z = zoneOnde();
    const auto& cp = f.coups[i];
    // Les coups au meme instant s'empilent.
    int rang = 0;
    for (int k = 0; k < i; ++k)
        rang += f.coups[k].tic == cp.tic ? 1 : 0;
    const float x = xDeTic (cp.tic);
    const float w = std::max (9.0f, xDeTic (cp.tic + cp.duree) - x - 2.0f);
    return { x + 1.0f, z.getY() + 3.0f + static_cast<float> (rang) * (hauteurPastille + 2.0f), w, hauteurPastille };
}

int VueBreak::coupSous (juce::Point<float> p) const
{
    const auto& f = edition != nullptr ? *edition : proc.fillCourant();
    for (int i = f.nbCoups - 1; i >= 0; --i)
        if (rectCoup (f, i).expanded (1.0f, 2.0f).contains (p))
            return i;
    return -1;
}

void VueBreak::resized()
{
    calculerOnde();
}

void VueBreak::surveiller (int versionPool)
{
    // Empreinte de tout ce qui change le son du break : le fill, les parametres, le pool, le tempo.
    const auto& f = proc.fillCourant();
    std::uint64_t h = 1469598103934665603ull;
    auto mele = [&h] (const void* d, size_t n) {
        const auto* o = static_cast<const unsigned char*> (d);
        for (size_t i = 0; i < n; ++i)
            h = (h ^ o[i]) * 1099511628211ull;
    };
    auto meleF = [&mele] (float v) { mele (&v, sizeof v); };
    mele (&f.tics, sizeof f.tics);
    mele (&f.nbCoups, sizeof f.nbCoups);
    for (int i = 0; i < f.nbCoups; ++i)
    {
        const auto& cp = f.coups[i];
        const int ent[] = { cp.tic, cp.duree, cp.son, cp.ratchet, cp.fantome };
        mele (ent, sizeof ent);
        for (float v : { cp.velocite, cp.pitch, cp.coupeBas, cp.coupeHaut, cp.envA, cp.envD, cp.envR, cp.volumeDb })
            meleF (v);
    }
    for (int i = 0; i < f.nbAccents; ++i)
        for (float v : { f.accents[i], f.pitchs[i], f.serres[i] })
            meleF (v);
    for (int i = 0; i < f.nbCoups; ++i)
        for (int k = 1; k < 4; ++k)
        {
            meleF (f.coups[i].pitchRatchet[k]);
            meleF (f.coups[i].serreRatchet[k]);
            meleF (f.coups[i].haasRatchet[k]);
            meleF (f.coups[i].accentRatchet[k]);
        }
    for (auto* prm : proc.getParameters())
        meleF (prm->getValue());
    mele (&versionPool, sizeof versionPool);
    const double bpm = proc.bpmHote();
    mele (&bpm, sizeof bpm);
    if (h != empreinte)
    {
        empreinte = h;
        attente = 3; // ~150 ms apres le dernier changement : un geste continu ne relance pas cent rendus
    }
    if (attente > 0 && --attente == 0)
        rendu.demander();
    if (rendu.recuperer (audio, srAudio))
        calculerOnde();
}

void VueBreak::calculerOnde()
{
    const auto z = zoneOnde();
    const int n = std::max (1, static_cast<int> (z.getWidth()));
    mi.assign (static_cast<size_t> (n), 0.0f);
    ma.assign (static_cast<size_t> (n), 0.0f);
    teintes.assign (static_cast<size_t> (n), c::text);
    const auto& f = proc.fillCourant();
    if (audio.getNumSamples() == 0 || f.tics <= 0)
        return;
    const double bpm = std::clamp (proc.bpmHote(), 20.0, 999.0);
    const double echParTic = srAudio * 60.0 / bpm / ticsParNoire;
    const double echParPixel = f.tics * echParTic / (z.getWidth() * 0.86);
    // Couleur : celle du dernier coup parti a cet instant (le son qu'on entend).
    for (int x = 0; x < n; ++x)
    {
        const auto d = static_cast<int> (x * echParPixel), e = static_cast<int> ((x + 1) * echParPixel);
        float lo = 0.0f, hi = 0.0f;
        for (int i = d; i < std::min (e, audio.getNumSamples()); ++i)
        {
            const float v = 0.5f * (audio.getSample (0, i) + audio.getSample (1, i));
            lo = std::min (lo, v);
            hi = std::max (hi, v);
        }
        mi[static_cast<size_t> (x)] = lo;
        ma[static_cast<size_t> (x)] = hi;
        const double tic = x * echParPixel / echParTic;
        int son = -1;
        for (int k = 0; k < f.nbCoups && f.coups[k].tic <= tic; ++k)
            son = f.coups[k].son;
        teintes[static_cast<size_t> (x)] = son >= 0 ? couleurSon (son) : c::text;
    }
}

void VueBreak::draw (juce::Graphics& g, juce::Rectangle<float>, double)
{
    const Fill& f = edition != nullptr ? *edition : proc.fillCourant();
    const auto z = zoneOnde();
    const auto za = zoneCourbes();
    const int tps = 4 * ticsParNoire / std::max (1, proc.signatureDen());
    const int mesure = tps * std::max (1, proc.signatureNum());

    g.setColour (c::accent.withAlpha (0.85f));
    g.setFont (pf::look::grand (10.0f));
    g.drawText ("BREAK", getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f), juce::Justification::centredLeft);
    g.setColour (c::dim);
    g.setFont (pf::look::body (10.5f));
    g.drawText (rendu.enCours() ? u8 ("rendu…") : u8 ("rendu à jour, chaîne master comprise"),
                getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f).withTrimmedLeft (64.0f), juce::Justification::centredLeft);

    // Grille : temps et mesures.
    const float xFin = xDeTic (f.tics);
    if (f.tics > 0 && f.caseTics > 0)
        for (int tic = 0; tic <= f.tics; tic += f.caseTics)
        {
            const float x = xDeTic (tic);
            const bool m = tic % mesure == 0, temps = tic % tps == 0;
            g.setColour (m ? c::dim.withAlpha (0.6f) : (temps ? c::line : c::line.withAlpha (0.35f)));
            g.fillRect (juce::Rectangle<float> (x - 0.5f, z.getY(), 1.0f, za.getBottom() - z.getY()));
        }
    // Queue : apres la fin du fill, voilee.
    g.setColour (c::background.withAlpha (0.35f));
    g.fillRect (juce::Rectangle<float> (xFin, z.getY(), z.getRight() - xFin, z.getHeight()));

    // Onde : min / max par colonne, couleur du son qui joue.
    const float milieu = z.getCentreY() + hauteurPastille * 0.5f, demi = (z.getHeight() - hauteurPastille - 8.0f) * 0.5f;
    g.setColour (c::line.withAlpha (0.6f));
    g.fillRect (z.getX(), milieu, z.getWidth(), 1.0f);
    for (size_t x = 0; x < mi.size(); ++x)
    {
        const float xx = z.getX() + static_cast<float> (x);
        const float y0 = milieu - ma[x] * demi, y1 = milieu - mi[x] * demi;
        g.setColour (teintes[x].withAlpha (xx > xFin ? 0.35f : 0.9f));
        g.fillRect (xx, y0, 1.0f, std::max (1.0f, y1 - y0));
    }
    if (mi.empty() || audio.getNumSamples() == 0)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (12.0f));
        g.drawText (u8 ("Rendu du break…"), z, juce::Justification::centred);
    }

    // Selection : plage de pas en bleu clair ; rectangle en cours de trace.
    if (aSelection() && selDebut < f.tics)
    {
        const float x0 = xDeTic (selDebut), x1 = xDeTic (std::min (selFin, f.tics));
        const auto r = juce::Rectangle<float> (x0, z.getY(), x1 - x0, za.getBottom() - z.getY());
        g.setColour (c::selection.withAlpha (0.12f));
        g.fillRect (r);
        g.setColour (c::selection.withAlpha (0.8f));
        g.drawRect (r, 1.2f);
    }
    if (geste == Geste::rectangle)
    {
        const auto r = juce::Rectangle<float> (rectA, rectB);
        g.setColour (c::selection.withAlpha (0.15f));
        g.fillRect (r);
        g.setColour (c::selection);
        g.drawRect (r, 1.0f);
    }

    // Pastilles des coups : couleur de la lane, ratchets en tranches, velocite en opacite.
    const double tete = proc.ticLecture();
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto r = rectCoup (f, i);
        if (geste == Geste::deplacer && i == coupGlisse)
            r = r.withX (xDeTic (ticCible) + 1.0f);
        const auto& cp = f.coups[i];
        const float v = juce::jlimit (0.0f, 1.0f, cp.velocite * f.accentA (cp.tic));
        const bool joue = tete >= cp.tic && tete < cp.tic + cp.duree;
        const auto teinte = couleurSon (cp.son);
        // Trait vertical : l'instant du coup sur l'onde.
        g.setColour (teinte.withAlpha (0.35f));
        g.fillRect (r.getX() - 1.0f, r.getBottom(), 1.0f, z.getBottom() - r.getBottom());
        if (joue)
        {
            // Break vivant : la pastille jouee saute (grossit puis revient sur la duree de sa case).
            if (proc.animationsAllumees())
            {
                const float x = juce::jlimit (0.0f, 1.0f, static_cast<float> ((tete - cp.tic) / std::max (1, static_cast<int> (cp.duree))));
                const float pop = 1.0f + 0.45f * (1.0f - x) * (1.0f - x);
                r = r.withSizeKeepingCentre (r.getWidth() * (1.0f + (pop - 1.0f) * 0.5f), r.getHeight() * pop);
                g.setColour (couleurSon (cp.son).withAlpha (0.35f * (1.0f - x)));
                g.fillRoundedRectangle (r.expanded (6.0f * (1.0f - x) + 2.0f), 6.0f);
            }
            g.setColour (c::jeu.withAlpha (0.3f));
            g.fillRoundedRectangle (r.expanded (3.0f), 4.0f);
        }
        const int n = std::max (1, static_cast<int> (cp.ratchet));
        const float largeur = r.getWidth() / static_cast<float> (n);
        g.setColour ((joue ? c::jeu : teinte).withAlpha (cp.fantome ? 0.35f : 0.35f + 0.65f * v));
        for (int k = 0; k < n; ++k)
            g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + largeur * static_cast<float> (k), r.getY(), std::max (2.0f, largeur - (n > 1 ? 2.0f : 0.0f)), r.getHeight()), 3.0f);
        if (cp.fantome)
        {
            g.setColour (teinte);
            g.drawRoundedRectangle (r, 3.0f, 1.0f);
        }
        if (aSelection() && cp.tic >= selDebut && cp.tic < selFin)
        {
            g.setColour (c::selection);
            g.drawRoundedRectangle (r.expanded (1.5f), 3.0f, 1.6f);
        }
        else if (i == selection.coup || i == survol)
        {
            g.setColour (i == selection.coup ? c::text : c::text.withAlpha (0.5f));
            g.drawRoundedRectangle (r.expanded (1.5f), 3.0f, 1.3f);
        }
    }

    // Copie en cours : un "+" a cote de la pastille tiree.
    if (geste == Geste::deplacer && copie && coupGlisse >= 0 && coupGlisse < f.nbCoups)
    {
        const auto r = rectCoup (f, coupGlisse).withX (xDeTic (ticCible) + 1.0f);
        const auto pl = juce::Rectangle<float> (r.getRight() + 2.0f, r.getY() - 9.0f, 11.0f, 11.0f);
        g.setColour (c::jeu);
        g.fillEllipse (pl);
        g.setColour (c::background);
        g.fillRect (pl.withSizeKeepingCentre (7.0f, 1.6f));
        g.fillRect (pl.withSizeKeepingCentre (1.6f, 7.0f));
    }

    // Courbes par pas : accents, pitch, tightness, Haas.
    for (int k = 0; k < nbCourbes; ++k)
        dessinerCourbe (g, f, k);

    // Depot d'une lane.
    if (ticDepot >= 0)
    {
        const float x = xDeTic (ticDepot);
        g.setColour (c::jeu.withAlpha (0.25f));
        g.fillRect (juce::Rectangle<float> (x, z.getY(), xDeTic (ticDepot + std::max (1, f.caseTics)) - x, z.getHeight()));
        g.setColour (c::jeu);
        g.fillRect (juce::Rectangle<float> (x - 1.0f, z.getY(), 2.0f, z.getHeight()));
    }

    // Tete de lecture.
    if (tete >= 0.0 && f.tics > 0)
    {
        const float x = xDeTic (tete);
        if (proc.animationsAllumees())
        {
            // Trainee de lumiere derriere la tete de lecture.
            const float l = 70.0f;
            juce::ColourGradient gr (c::jeu.withAlpha (0.0f), x - l, 0.0f, c::jeu.withAlpha (0.22f), x, 0.0f, false);
            g.setGradientFill (gr);
            g.fillRect (juce::Rectangle<float> (std::max (z.getX(), x - l), z.getY(), std::min (l, x - z.getX()), za.getBottom() - z.getY()));
        }
        g.setColour (c::jeu.withAlpha (0.18f));
        g.fillRect (juce::Rectangle<float> (x - 4.0f, z.getY(), 8.0f, za.getBottom() - z.getY()));
        g.setColour (c::jeu);
        g.fillRect (juce::Rectangle<float> (x - 1.0f, z.getY(), 2.0f, za.getBottom() - z.getY()));
    }

    if (f.nbCoups == 0)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Fill vide : Generate (ou une note MIDI)."), z, juce::Justification::centred);
    }
    if (! editable())
    {
        g.setColour (c::dim);
        g.setFont (pf::look::caps (9.0f));
        g.drawText (u8 ("FIGÉ (LOCK)"), getLocalBounds().toFloat().reduced (12.0f, 6.0f).withHeight (14.0f), juce::Justification::centredRight);
    }
}

void VueBreak::appliquer (const Fill& f, bool historique)
{
    proc.definirFill (f, historique);
    if (historique && fillModifie)
        fillModifie();
}

void VueBreak::dessinerCourbe (juce::Graphics& g, const Fill& f, int k)
{
    const auto zc = zoneCourbe (k);
    const float xFin = xDeTic (f.tics);
    const auto teinte = teintesCourbes[k];
    // Etiquette et de, apres la fin du fill.
    const auto de = boutonDe (k);
    g.setColour (survolDe == k ? teinte.withAlpha (0.25f) : c::background.withAlpha (0.4f));
    g.fillRoundedRectangle (de.expanded (2.0f), 3.0f);
    dessinerDe (g, de, survolDe == k ? c::text : teinte);
    {
        // Reset : fleche en cercle (la courbe revient a plat).
        const auto rs = boutonReset (k);
        const bool sur = survolDe == k + 10;
        g.setColour (sur ? teinte.withAlpha (0.25f) : c::background.withAlpha (0.4f));
        g.fillRoundedRectangle (rs.expanded (2.0f), 3.0f);
        const auto ce = rs.getCentre();
        const float r = rs.getWidth() * 0.32f;
        juce::Path arc;
        arc.addCentredArc (ce.x, ce.y, r, r, 0.0f, 0.5f, 5.6f, true);
        g.setColour (sur ? c::text : teinte);
        g.strokePath (arc, juce::PathStrokeType (1.3f));
        const juce::Point<float> bout (ce.x + r * std::sin (0.5f), ce.y - r * std::cos (0.5f));
        juce::Path tete;
        tete.addTriangle (bout.translated (-3.2f, -2.4f), bout.translated (1.6f, -3.0f), bout.translated (0.4f, 2.2f));
        g.fillPath (tete);
    }
    const float xTexte = boutonReset (k).getRight() + 6.0f;
    g.setColour (c::dim);
    g.setFont (pf::look::caps (8.0f));
    g.drawText (nomsCourbes[k], juce::Rectangle<float> (xTexte, zc.getY(), zc.getRight() - xTexte, zc.getHeight()),
                juce::Justification::centredLeft, false);
    if (f.nbAccents <= 0)
        return;
    const bool bipolaire = k > 0;
    const float base = bipolaire ? zc.getCentreY() : zc.getBottom();
    g.setColour (c::background.withAlpha (0.35f));
    g.fillRect (juce::Rectangle<float> (zc.getX(), zc.getY(), xFin - zc.getX(), zc.getHeight()));
    if (bipolaire)
    {
        g.setColour (c::line.withAlpha (0.8f));
        g.fillRect (zc.getX(), base, xFin - zc.getX(), 1.0f);
    }
    const float w = (xFin - zc.getX()) / static_cast<float> (f.nbAccents);
    juce::Path p;
    bool premier = true;
    for (int i = 0; i < f.nbAccents; ++i)
    {
        const int n = sousPas (f, i);
        const float ws = w / static_cast<float> (n);
        for (int s = 0; s < n; ++s)
        {
            const float v = valeurCourbe (f, k, i, s);
            // Tightness a l'envers : en haut les coups epais, en bas les serres. Haas : +-20 ms.
            const float pos = k == 1 ? pitchVersPos (v) : (k == 2 ? -v : (k == 3 ? v / bornes::haasMax : v));
            const float x0 = zc.getX() + w * static_cast<float> (i) + ws * static_cast<float> (s);
            const float y = bipolaire ? base - pos * zc.getHeight() * 0.5f : base - pos * zc.getHeight();
            g.setColour (teinte.withAlpha (s > 0 ? 0.16f : 0.26f));
            g.fillRect (juce::Rectangle<float> (x0 + 1.0f, std::min (y, base), std::max (1.0f, ws - 2.0f), std::max (1.0f, std::abs (base - y))));
            // En marches : un plateau par pas (ou sous-pas), un point sur le bord de chaque marche.
            if (premier)
                p.startNewSubPath (x0, y);
            else
                p.lineTo (x0, y);
            p.lineTo (x0 + ws, y);
            premier = false;
            g.setColour (teinte.withAlpha (s > 0 ? 0.6f : 0.95f));
            g.fillEllipse (juce::Rectangle<float> (s > 0 ? 3.0f : 4.0f, s > 0 ? 3.0f : 4.0f).withCentre ({ x0 + 1.5f, y }));
        }
    }
    pf::look::traitLumineux (g, p, teinte, 1.3f);
}

void VueBreak::editerCourbe (const juce::MouseEvent& e)
{
    if (edition == nullptr || edition->nbAccents <= 0)
        return;
    auto& f = *edition;
    const int k = courbeEditee;
    const auto zc = zoneCourbe (k);
    const float xFin = xDeTic (f.tics);
    const float rel = juce::jlimit (0.0f, 0.99999f, (e.position.x - zc.getX()) / (xFin - zc.getX())) * static_cast<float> (f.nbAccents);
    const int i = juce::jlimit (0, f.nbAccents - 1, static_cast<int> (rel));
    const int n = sousPas (f, i);
    const int sous = juce::jlimit (0, n - 1, static_cast<int> ((rel - static_cast<float> (i)) * static_cast<float> (n)));
    float v;
    const float actuel = valeurCourbe (f, k, i, sous);
    const float dy = e.position.y - dernierY;
    dernierY = e.position.y;
    if (e.mods.isAltDown())
        v = k == 0 ? 0.8f : 0.0f; // Alt : remise a zero (accents : 0,8, comme le double-clic)
    else if (e.mods.isShiftDown())
    {
        // Maj : reglage fin, relatif, sur le pas sous la souris.
        const float etendue = k == 0 ? 1.0f : (k == 1 ? 24.0f : (k == 2 ? 2.0f : 2.0f * bornes::haasMax));
        const float sens = k == 2 ? 1.0f : -1.0f; // tightness dessinee a l'envers
        v = actuel + sens * dy / zc.getHeight() * etendue * 0.15f;
        v = k == 0 ? juce::jlimit (0.05f, 1.0f, v)
                   : (k == 1 ? juce::jlimit (-12.0f, 12.0f, std::round (v * 100.0f) / 100.0f)
                             : (k == 2 ? juce::jlimit (-1.0f, 1.0f, v) : juce::jlimit (-bornes::haasMax, bornes::haasMax, v)));
    }
    else if (k == 0)
        v = juce::jlimit (0.05f, 1.0f, (zc.getBottom() - e.position.y) / zc.getHeight());
    else
    {
        const float pos = juce::jlimit (-1.0f, 1.0f, (zc.getCentreY() - e.position.y) / (zc.getHeight() * 0.5f));
        if (k == 1)
        {
            v = std::round (posVersPitch (pos));
        }
        else if (k == 2)
            v = std::abs (pos) < 0.04f ? 0.0f : -pos;
        else
            v = std::abs (pos) < 0.04f ? 0.0f : std::round (pos * bornes::haasMax * 2.0f) * 0.5f; // pas de 0,5 ms
    }
    auto courbe = [k] (Fill& ff) { return k == 1 ? ff.pitchs : (k == 2 ? ff.serres : ff.haass); };
    auto ratchets = [k] (Coup& cp) { return k == 0 ? cp.accentRatchet : (k == 1 ? cp.pitchRatchet : (k == 2 ? cp.serreRatchet : cp.haasRatchet)); };
    if (k == 0 && sous == 0)
        f.accents[i] = v;
    else if (sous == 0)
        courbe (f)[i] = v;
    else
        for (int j = 0; j < f.nbCoups; ++j)
            if (f.pasA (f.coups[j].tic) == i && f.coups[j].ratchet > sous)
                ratchets (f.coups[j])[sous] = v;
    proc.definirFill (f, false);
}

void VueBreak::mouseExit (const juce::MouseEvent&)
{
    sourisX = -1.0f;
}

void VueBreak::mouseMove (const juce::MouseEvent& e)
{
    sourisX = e.position.x;
    int d = -1;
    for (int k = 0; k < nbCourbes; ++k)
    {
        if (boutonDe (k).expanded (2.0f).contains (e.position))
            d = k;
        if (boutonReset (k).expanded (2.0f).contains (e.position))
            d = k + 10;
    }
    if (d != survolDe)
    {
        survolDe = d;
        repaint();
    }
    const int s = coupSous (e.position);
    if (s != survol)
    {
        survol = s;
        setMouseCursor (s >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    }
}

void VueBreak::mouseDown (const juce::MouseEvent& e)
{
    geste = Geste::rien;
    copie = false;
    if (! editable())
        return;
    grabKeyboardFocus();
    for (int k = 0; k < nbCourbes; ++k)
    {
        if (boutonDe (k).expanded (2.0f).contains (e.position))
        {
            // Une selection : le de ne tire que ses pas.
            if (aSelection())
                proc.aleaCourbe (k, selDebut, selFin);
            else
                proc.aleaCourbe (k);
            if (fillModifie)
                fillModifie();
            return;
        }
        if (boutonReset (k).expanded (2.0f).contains (e.position))
        {
            proc.resetCourbe (k);
            if (fillModifie)
                fillModifie();
            return;
        }
    }
    edition = std::make_unique<Fill> (proc.fillCourant());
    auto& f = *edition;
    for (int k = 0; k < nbCourbes; ++k)
        if (zoneCourbe (k).expanded (0.0f, 1.5f).contains (e.position) && e.position.x < xDeTic (f.tics))
        {
            geste = Geste::courbe;
            courbeEditee = k;
            dernierY = e.position.y;
            editerCourbe (e);
            return;
        }
    const int i = coupSous (e.position);
    if (i < 0)
    {
        edition.reset();
        // Sur le vide de l'onde : un rectangle de selection (un simple clic l'oublie).
        if (zoneOnde().contains (e.position) && ! e.mods.isPopupMenu())
        {
            geste = Geste::rectangle;
            rectA = rectB = e.position;
        }
        return;
    }
    if (aSelection() && ! (f.coups[i].tic >= selDebut && f.coups[i].tic < selFin))
        oublierSelection();
    selection.coup = i;
    selection.choisirSon (f.coups[i].son);
    selection.prevenir();
    if (e.mods.isPopupMenu())
    {
        edition.reset();
        menuCoup (i);
        return;
    }
    auto& cp = f.coups[i];
    if (e.mods.isShiftDown())
    {
        // Maj + clic : un ratchet de plus (1 a 4, en boucle).
        cp.ratchet = static_cast<std::uint8_t> ((cp.ratchet % 4) + 1);
        appliquer (f, true);
        edition.reset();
        return;
    }
    copie = e.mods.isCommandDown() || e.mods.isCtrlDown();
    coupGlisse = i;
    ticDepart = ticCible = cp.tic;
    velDepart = cp.velocite;
    ratchetDepart = std::max (1, static_cast<int> (cp.ratchet));
    geste = e.mods.isAltDown() && ! copie ? Geste::velocite : Geste::choix;
    proc.ecouterSon (cp.son);
}

void VueBreak::mouseDrag (const juce::MouseEvent& e)
{
    sourisX = e.position.x;
    if (geste == Geste::rectangle)
    {
        rectB = e.position.withX (juce::jlimit (zoneOnde().getX(), xDeTic (proc.fillCourant().tics), e.position.x))
                    .withY (juce::jlimit (zoneOnde().getY(), zoneOnde().getBottom(), e.position.y));
        repaint();
        return;
    }
    if (edition == nullptr)
        return;
    if (geste == Geste::courbe)
    {
        editerCourbe (e);
        return;
    }
    if (coupGlisse < 0 || coupGlisse >= edition->nbCoups)
        return;
    if (geste == Geste::choix && e.getDistanceFromDragStart() > 4)
        geste = ! copie && std::abs (e.getDistanceFromDragStartY()) > std::abs (e.getDistanceFromDragStartX()) * 2 ? Geste::ratchet : Geste::deplacer;
    if (geste == Geste::velocite)
    {
        edition->coups[coupGlisse].velocite = juce::jlimit (0.05f, 1.0f, velDepart - static_cast<float> (e.getDistanceFromDragStartY()) / 120.0f);
        proc.definirFill (*edition, false);
    }
    else if (geste == Geste::ratchet)
    {
        // Haut / bas : le nombre de coups du ratchet, directement (un cran tous les 18 px).
        const int n = juce::jlimit (1, 4, ratchetDepart + juce::roundToInt (-static_cast<float> (e.getDistanceFromDragStartY()) / 18.0f));
        if (n != edition->coups[coupGlisse].ratchet)
        {
            edition->coups[coupGlisse].ratchet = static_cast<std::uint8_t> (n);
            proc.definirFill (*edition, false);
        }
    }
    else if (geste == Geste::deplacer)
    {
        // Ctrl (Cmd) peut s'appuyer en cours de route : le geste devient une copie.
        const bool c2 = copie || e.mods.isCommandDown() || e.mods.isCtrlDown();
        const int t = ticDeX (rectCoup (*edition, coupGlisse).getX() + static_cast<float> (e.getDistanceFromDragStartX()), *edition);
        if (t != ticCible || c2 != copie)
        {
            copie = c2;
            ticCible = t;
            repaint();
        }
    }
}

void VueBreak::mouseUp (const juce::MouseEvent& e)
{
    if (geste == Geste::rectangle)
    {
        geste = Geste::rien;
        const auto& f = proc.fillCourant();
        if (e.getDistanceFromDragStart() < 4 || f.tics <= 0)
            oublierSelection();
        else
        {
            // La plage : les pas que le rectangle touche.
            const float xa = std::min (rectA.x, rectB.x), xb = std::max (rectA.x, rectB.x);
            const auto z = zoneOnde();
            const int pas = std::max (1, f.caseTics);
            const double ta = (xa - z.getX()) / (z.getWidth() * 0.86f) * f.tics, tb = (xb - z.getX()) / (z.getWidth() * 0.86f) * f.tics;
            const int d = juce::jlimit (0, f.tics, static_cast<int> (std::floor (ta / pas)) * pas);
            const int fi = juce::jlimit (0, f.tics, static_cast<int> (std::ceil (tb / pas)) * pas);
            definirSelection (d, std::max (fi, d + pas));
        }
        repaint();
        return;
    }
    if (edition != nullptr)
    {
        auto& f = *edition;
        if (geste == Geste::courbe || geste == Geste::velocite || geste == Geste::ratchet)
            appliquer (f, true);
        else if (geste == Geste::deplacer && copie && coupGlisse >= 0 && ticCible != ticDepart)
        {
            // Ctrl + glisser : une copie du coup a la nouvelle place (elle ecrase le coup qui y etait), l'original reste.
            Coup cp = f.coups[coupGlisse];
            const int occupant = coupA (f, ticCible, coupGlisse);
            if (occupant >= 0)
            {
                for (int k = occupant; k + 1 < f.nbCoups; ++k)
                    f.coups[k] = f.coups[k + 1];
                --f.nbCoups;
            }
            cp.tic = static_cast<std::int16_t> (ticCible);
            f.coups[f.nbCoups++] = cp;
            trierCoups (f);
            for (int k = 0; k < f.nbCoups; ++k)
                if (f.coups[k].tic == ticCible && f.coups[k].son == cp.son)
                    selection.coup = k;
            appliquer (f, true);
        }
        else if (geste == Geste::deplacer && ! copie && coupGlisse >= 0 && ticCible != ticDepart)
        {
            // Lachee sur un autre coup : les deux s'intervertissent ; sinon le coup change de place.
            int autre = -1;
            for (int k = 0; k < f.nbCoups && autre < 0; ++k)
                if (k != coupGlisse && f.coups[k].tic == ticCible && rectCoup (f, k).expanded (2.0f, 4.0f).contains (juce::Point<float> (rectCoup (f, k).getCentreX(), e.position.y)))
                    autre = k;
            const int son = f.coups[coupGlisse].son;
            const int occupant = coupA (f, ticCible, coupGlisse);
            if (autre < 0 && occupant >= 0)
                autre = occupant; // lache sur un pas pris : on intervertit (jamais deux coups sur un pas)
            if (autre >= 0)
                f.coups[autre].tic = static_cast<std::int16_t> (ticDepart);
            f.coups[coupGlisse].tic = static_cast<std::int16_t> (ticCible);
            trierCoups (f);
            for (int k = 0; k < f.nbCoups; ++k)
                if (f.coups[k].tic == ticCible && f.coups[k].son == son)
                    selection.coup = k;
            appliquer (f, true);
        }
    }
    edition.reset();
    geste = Geste::rien;
    coupGlisse = -1;
}

void VueBreak::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! editable())
        return;
    auto f = std::make_unique<Fill> (proc.fillCourant());
    for (int k = 0; k < nbCourbes; ++k)
        if (zoneCourbe (k).contains (e.position) && e.position.x < xDeTic (f->tics) && f->nbAccents > 0)
        {
            // Remise a zero de toute la courbe (accents : 0,8).
            for (int i = 0; i < f->nbAccents; ++i)
                (k == 0 ? f->accents : (k == 1 ? f->pitchs : (k == 2 ? f->serres : f->haass)))[i] = k == 0 ? 0.8f : 0.0f;
            for (int j = 0; j < f->nbCoups; ++j)
                for (int r = 0; r < 4; ++r)
                    if (k == 0)
                        f->coups[j].accentRatchet[r] = -1.0f; // les repetitions suivent de nouveau leur pas
                    else
                        (k == 1 ? f->coups[j].pitchRatchet : (k == 2 ? f->coups[j].serreRatchet : f->coups[j].haasRatchet))[r] = 0.0f;
            appliquer (*f, true);
            return;
        }
    const int i = coupSous (e.position);
    if (i >= 0)
    {
        for (int k = i; k + 1 < f->nbCoups; ++k)
            f->coups[k] = f->coups[k + 1];
        --f->nbCoups;
        selection.coup = -1;
        appliquer (*f, true);
        return;
    }
    // Ajout d'un coup du son choisi (ou du premier son du fill) a cet endroit.
    if (! zoneOnde().contains (e.position) || f->tics <= 0 || f->nbCoups >= maxCoups || e.position.x > xDeTic (f->tics))
        return;
    int son = selection.son;
    if (son < 0 || son >= proc.pool().nb() || proc.pool().son (son).genre == Genre::boucle)
        son = lanes.empty() ? -1 : lanes.front();
    ajouterCoup (son, ticDeX (e.position.x, *f));
}

void VueBreak::ajouterCoup (int son, int tic)
{
    auto f = std::make_unique<Fill> (proc.fillCourant());
    if (son < 0 || son >= proc.pool().nb() || f->nbCoups >= maxCoups || f->tics <= 0)
        return;
    if (coupA (*f, tic) >= 0)
    {
        if (message)
            message (u8 ("Ce pas a déjà un coup : un seul coup par pas."));
        return;
    }
    Coup cp;
    cp.tic = static_cast<std::int16_t> (tic);
    cp.duree = static_cast<std::int16_t> (std::max (1, f->caseTics));
    cp.son = static_cast<std::uint8_t> (son);
    cp.velocite = 0.8f;
    tirerReglages (cp, proc.pool().son (son).reglages, f->seed * 31u + static_cast<std::uint32_t> (tic * 131 + son));
    f->coups[f->nbCoups++] = cp;
    trierCoups (*f);
    for (int k = 0; k < f->nbCoups; ++k)
        if (f->coups[k].tic == tic && f->coups[k].son == son)
            selection.coup = k;
    appliquer (*f, true);
    proc.ecouterSon (son);
}

bool VueBreak::keyPressed (const juce::KeyPress& k)
{
    const bool ctrl = k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown();
    const int code = k.getKeyCode();
    if (ctrl && (code == 'D' || code == 'd'))
    {
        dupliquer();
        return true;
    }
    if (ctrl && (code == 'C' || code == 'c'))
    {
        copier();
        return true;
    }
    if (ctrl && (code == 'V' || code == 'v'))
    {
        const auto& f = proc.fillCourant();
        const int t = sourisX >= zoneOnde().getX() && sourisX <= xDeTic (f.tics) ? ticDeX (sourisX, f) : (aSelection() ? selFin : -1);
        if (t >= 0)
            coller (t);
        return true;
    }
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
    {
        supprimer();
        return true;
    }
    if (code == juce::KeyPress::escapeKey && aSelection())
    {
        oublierSelection();
        return true;
    }
    return false;
}

void VueBreak::definirSelection (int debut, int fin)
{
    selDebut = debut;
    selFin = fin;
    repaint();
    if (selectionChangee)
        selectionChangee();
}

void VueBreak::oublierSelection()
{
    if (! aSelection())
        return;
    definirSelection (0, 0);
}

void VueBreak::retirerPlage (Fill& f, int debut, int fin)
{
    int n = 0;
    for (int i = 0; i < f.nbCoups; ++i)
        if (f.coups[i].tic < debut || f.coups[i].tic >= fin)
            f.coups[n++] = f.coups[i];
    f.nbCoups = n;
}

void VueBreak::supprimer()
{
    if (! editable())
        return;
    auto f = std::make_unique<Fill> (proc.fillCourant());
    if (aSelection())
        retirerPlage (*f, selDebut, selFin);
    else if (selection.coup >= 0 && selection.coup < f->nbCoups)
    {
        for (int k = selection.coup; k + 1 < f->nbCoups; ++k)
            f->coups[k] = f->coups[k + 1];
        --f->nbCoups;
    }
    else
        return;
    selection.coup = -1;
    appliquer (*f, true);
    selection.prevenir();
}

void VueBreak::copier()
{
    const auto& f = proc.fillCourant();
    pressePapiers.clear();
    if (aSelection())
    {
        for (int i = 0; i < f.nbCoups; ++i)
            if (f.coups[i].tic >= selDebut && f.coups[i].tic < selFin)
            {
                auto cp = f.coups[i];
                cp.tic = static_cast<std::int16_t> (cp.tic - selDebut);
                pressePapiers.push_back (cp);
            }
        longueurCopie = selFin - selDebut;
    }
    else if (selection.coup >= 0 && selection.coup < f.nbCoups)
    {
        auto cp = f.coups[selection.coup];
        longueurCopie = std::max (1, static_cast<int> (cp.duree));
        selDebutCopie = cp.tic;
        cp.tic = 0;
        pressePapiers.push_back (cp);
    }
    // Les valeurs des courbes des pas copies partent avec les coups.
    pressePapiersCourbes.clear();
    {
        const int debut = aSelection() ? selDebut : selDebutCopie;
        if (! pressePapiers.empty() && f.caseTics > 0)
            for (int i = 0; i < f.nbAccents; ++i)
            {
                const int t = i * f.caseTics;
                if (t >= debut && t < debut + longueurCopie)
                    pressePapiersCourbes.push_back ({ t - debut, f.accents[i], f.pitchs[i], f.serres[i], f.haass[i] });
            }
    }
    if (message)
        message (pressePapiers.empty() ? u8 ("Rien à copier : choisis un coup ou tire une sélection.")
                                       : juce::String (static_cast<int> (pressePapiers.size())) + u8 (" coup(s) copié(s) : Ctrl + V sous la souris."));
}

void VueBreak::coller (int t)
{
    if (! editable() || longueurCopie <= 0)
        return;
    auto f = std::make_unique<Fill> (proc.fillCourant());
    const int fin = std::min (f->tics, t + longueurCopie);
    retirerPlage (*f, t, fin);
    // Un coup du fill qui commence avant la plage mais la couvre perd sa place aussi (un seul coup par pas).
    for (const auto& c0 : pressePapiers)
    {
        const int occ = coupA (*f, t + c0.tic);
        if (occ >= 0)
        {
            for (int k = occ; k + 1 < f->nbCoups; ++k)
                f->coups[k] = f->coups[k + 1];
            --f->nbCoups;
        }
    }
    for (auto cp : pressePapiers)
    {
        cp.tic = static_cast<std::int16_t> (cp.tic + t);
        if (cp.tic >= f->tics || f->nbCoups >= maxCoups)
            continue;
        f->coups[f->nbCoups++] = cp;
    }
    for (const auto& pc : pressePapiersCourbes)
    {
        const int tc = t + pc.dTic;
        if (tc >= f->tics || f->caseTics <= 0)
            continue;
        const int i = tc / f->caseTics;
        if (i < 0 || i >= f->nbAccents)
            continue;
        f->accents[i] = pc.accent;
        f->pitchs[i] = pc.pitch;
        f->serres[i] = pc.serre;
        f->haass[i] = pc.haas;
    }
    trierCoups (*f);
    appliquer (*f, true);
    if (pressePapiers.size() > 1 || aSelection())
        definirSelection (t, fin);
}

void VueBreak::dupliquer()
{
    if (! editable())
        return;
    const auto& actuel = proc.fillCourant();
    if (aSelection())
    {
        // La selection, juste apres elle ; elle suit la copie (Ctrl + D encore : encore une fois plus loin).
        if (selFin >= actuel.tics)
        {
            if (message)
                message (u8 ("La sélection touche déjà la fin du fill."));
            return;
        }
        const int longueur = selFin - selDebut, cible = selFin, tics = actuel.tics;
        copier();
        coller (cible);
        definirSelection (cible, std::min (tics, cible + longueur));
        return;
    }
    const int i = selection.coup;
    if (i < 0 || i >= actuel.nbCoups)
        return;
    auto f = std::make_unique<Fill> (actuel);
    Coup cp = f->coups[i];
    const int t = cp.tic + std::max<int> (1, cp.duree);
    if (t >= f->tics)
    {
        if (message)
            message (u8 ("Plus de pas après ce coup."));
        return;
    }
    // Les courbes du pas suivent la copie.
    if (f->caseTics > 0)
        for (int d = 0; d < std::max<int> (1, cp.duree); d += f->caseTics)
        {
            const int src = (cp.tic + d) / f->caseTics, dst = (t + d) / f->caseTics;
            if (src >= 0 && src < f->nbAccents && dst >= 0 && dst < f->nbAccents)
            {
                f->accents[dst] = f->accents[src];
                f->pitchs[dst] = f->pitchs[src];
                f->serres[dst] = f->serres[src];
                f->haass[dst] = f->haass[src];
            }
        }
    // Le pas suivant, meme pris : le coup qui y etait est ecrase.
    const int occ = coupA (*f, t, i);
    if (occ >= 0)
    {
        for (int k = occ; k + 1 < f->nbCoups; ++k)
            f->coups[k] = f->coups[k + 1];
        --f->nbCoups;
    }
    cp.tic = static_cast<std::int16_t> (t);
    f->coups[f->nbCoups++] = cp;
    trierCoups (*f);
    for (int k = 0; k < f->nbCoups; ++k)
        if (f->coups[k].tic == t)
            selection.coup = k;
    appliquer (*f, true);
    selection.prevenir();
}

bool VueBreak::isInterestedInDragSource (const SourceDetails& d)
{
    return editable() && d.description.toString().startsWith ("lane:");
}

void VueBreak::itemDragMove (const SourceDetails& d)
{
    const auto p = d.localPosition.toFloat();
    const auto& f = proc.fillCourant();
    const int t = p.x <= xDeTic (f.tics) ? ticDeX (p.x, f) : -1;
    if (t != ticDepot)
    {
        ticDepot = t;
        repaint();
    }
}

void VueBreak::itemDragExit (const SourceDetails&)
{
    ticDepot = -1;
    repaint();
}

void VueBreak::itemDropped (const SourceDetails& d)
{
    const int t = ticDepot;
    ticDepot = -1;
    const int son = d.description.toString().fromFirstOccurrenceOf ("lane:", false, false).getIntValue();
    if (t >= 0)
    {
        selection.choisirSon (son);
        ajouterCoup (son, t);
    }
    repaint();
}

void VueBreak::menuCoup (int i)
{
    juce::PopupMenu menu, sons, ratchets;
    const auto& cp = proc.fillCourant().coups[i];
    for (int k = 0; k < proc.pool().nb(); ++k)
        if (proc.pool().son (k).genre != Genre::boucle)
            sons.addItem (100 + k, proc.pool().son (k).nom + "  (" + u8 (nomTag (proc.pool().son (k).tag)) + ")", true, cp.son == k);
    for (int r = 1; r <= 4; ++r)
        ratchets.addItem (10 + r, r == 1 ? u8 ("Aucun") : juce::String (r) + " coups", true, cp.ratchet == r);
    menu.addSubMenu ("Son", sons);
    menu.addSubMenu ("Ratchet", ratchets);
    menu.addItem (3, "Ghost note", true, cp.fantome != 0);
    menu.addItem (1, u8 ("Écouter ce son"));
    menu.addItem (2, "Retirer le coup");
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, i] (int choix) {
        if (choix <= 0 || i >= proc.fillCourant().nbCoups)
            return;
        auto f = std::make_unique<Fill> (proc.fillCourant());
        auto& c2 = f->coups[i];
        if (choix == 1)
        {
            proc.ecouterSon (c2.son);
            return;
        }
        if (choix == 2)
        {
            for (int k = i; k + 1 < f->nbCoups; ++k)
                f->coups[k] = f->coups[k + 1];
            --f->nbCoups;
            selection.coup = -1;
        }
        else if (choix == 3)
        {
            c2.fantome = c2.fantome ? 0 : 1;
            c2.velocite = c2.fantome ? 0.3f : 0.8f;
        }
        else if (choix >= 10 && choix <= 14)
            c2.ratchet = static_cast<std::uint8_t> (choix - 10);
        else if (choix >= 100)
        {
            const int s = choix - 100;
            c2.son = static_cast<std::uint8_t> (s);
            tirerReglages (c2, proc.pool().son (s).reglages, f->seed * 31u + static_cast<std::uint32_t> (c2.tic * 131 + s));
        }
        appliquer (*f, true);
    });
}
} // namespace pf::ui
