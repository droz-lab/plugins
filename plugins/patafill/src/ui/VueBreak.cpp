#include "VueBreak.h"

#include "../moteur/Generateur.h"

namespace pf::ui
{
namespace c = pf::look::colours;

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
                    "Glisser une pastille : la déplacer ; la lâcher sur une autre : les intervertir.\n"
                    "Maj + clic : ratchet suivant · Ctrl + clic : ratchet précédent · Alt + glisser : vélocité.\n"
                    "Double-clic sur une pastille : la retirer ; ailleurs : ajouter un coup du son choisi.\n"
                    "Clic droit : menu. En bas : la courbe d'accents, à redessiner."));
}

bool VueBreak::editable() const { return ! proc.params.verrou(); }

juce::Rectangle<float> VueBreak::zoneOnde() const
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    r.removeFromTop (16.0f);
    r.removeFromBottom (hauteurAccents + 6.0f);
    return r;
}

juce::Rectangle<float> VueBreak::zoneAccents() const
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    return r.removeFromBottom (hauteurAccents);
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
        meleF (f.accents[i]);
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
    const auto za = zoneAccents();
    const int tps = 4 * ticsParNoire / std::max (1, proc.signatureDen());
    const int mesure = tps * std::max (1, proc.signatureNum());

    g.setColour (c::accent.withAlpha (0.85f));
    g.setFont (pf::look::caps (10.0f));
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
        if (i == selection.coup || i == survol)
        {
            g.setColour (i == selection.coup ? c::text : c::text.withAlpha (0.5f));
            g.drawRoundedRectangle (r.expanded (1.5f), 3.0f, 1.3f);
        }
    }

    // Accents.
    if (f.nbAccents > 0)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::caps (8.0f));
        g.drawText ("ACCENTS", za.withWidth (70.0f).translated (2.0f, -2.0f), juce::Justification::topLeft);
        const float w = (xFin - za.getX()) / static_cast<float> (f.nbAccents);
        juce::Path p;
        for (int i = 0; i < f.nbAccents; ++i)
        {
            const float a = f.accents[i];
            g.setColour (c::line.withAlpha (0.7f));
            g.fillRect (juce::Rectangle<float> (za.getX() + w * static_cast<float> (i) + 1.0f, za.getBottom() - a * za.getHeight(), std::max (1.0f, w - 2.0f), a * za.getHeight()));
            const float x = za.getX() + w * (static_cast<float> (i) + 0.5f);
            const float y = za.getBottom() - a * za.getHeight();
            if (i == 0)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        pf::look::traitLumineux (g, p, c::accent, 1.4f);
    }

    // Tete de lecture.
    if (tete >= 0.0 && f.tics > 0)
    {
        const float x = xDeTic (tete);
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

void VueBreak::dessinerAccents (const juce::MouseEvent& e)
{
    if (edition == nullptr || edition->nbAccents <= 0)
        return;
    const auto za = zoneAccents();
    const float xFin = xDeTic (edition->tics);
    const int i = juce::jlimit (0, edition->nbAccents - 1, static_cast<int> ((e.position.x - za.getX()) / (xFin - za.getX()) * static_cast<float> (edition->nbAccents)));
    edition->accents[i] = juce::jlimit (0.05f, 1.0f, (za.getBottom() - e.position.y) / za.getHeight());
    proc.definirFill (*edition, false);
}

void VueBreak::mouseMove (const juce::MouseEvent& e)
{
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
    if (! editable())
        return;
    edition = std::make_unique<Fill> (proc.fillCourant());
    auto& f = *edition;
    if (zoneAccents().expanded (0.0f, 3.0f).contains (e.position) && e.position.x < xDeTic (f.tics))
    {
        geste = Geste::accents;
        dessinerAccents (e);
        return;
    }
    const int i = coupSous (e.position);
    if (i < 0)
    {
        edition.reset();
        return;
    }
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
    if (e.mods.isShiftDown() || e.mods.isCommandDown() || e.mods.isCtrlDown())
    {
        // Ratchets au clavier : Maj = un coup de plus, Ctrl (Cmd) = un de moins (1 a 4, en boucle).
        const int r = cp.ratchet;
        cp.ratchet = static_cast<std::uint8_t> (e.mods.isShiftDown() ? (r % 4) + 1 : (r + 2) % 4 + 1);
        appliquer (f, true);
        edition.reset();
        return;
    }
    coupGlisse = i;
    ticDepart = ticCible = cp.tic;
    velDepart = cp.velocite;
    geste = e.mods.isAltDown() ? Geste::velocite : Geste::choix;
    proc.ecouterSon (cp.son);
}

void VueBreak::mouseDrag (const juce::MouseEvent& e)
{
    if (edition == nullptr)
        return;
    if (geste == Geste::accents)
    {
        dessinerAccents (e);
        return;
    }
    if (coupGlisse < 0 || coupGlisse >= edition->nbCoups)
        return;
    if (geste == Geste::choix && e.getDistanceFromDragStart() > 4)
        geste = std::abs (e.getDistanceFromDragStartY()) > std::abs (e.getDistanceFromDragStartX()) * 2 ? Geste::velocite : Geste::deplacer;
    if (geste == Geste::velocite)
    {
        edition->coups[coupGlisse].velocite = juce::jlimit (0.05f, 1.0f, velDepart - static_cast<float> (e.getDistanceFromDragStartY()) / 120.0f);
        proc.definirFill (*edition, false);
    }
    else if (geste == Geste::deplacer)
        ticCible = ticDeX (rectCoup (*edition, coupGlisse).getX() + static_cast<float> (e.getDistanceFromDragStartX()), *edition);
}

void VueBreak::mouseUp (const juce::MouseEvent& e)
{
    if (edition != nullptr)
    {
        auto& f = *edition;
        if (geste == Geste::accents || geste == Geste::velocite)
            appliquer (f, true);
        else if (geste == Geste::deplacer && coupGlisse >= 0 && ticCible != ticDepart)
        {
            // Lachee sur un autre coup : les deux s'intervertissent ; sinon le coup change de place.
            int autre = -1;
            for (int k = 0; k < f.nbCoups && autre < 0; ++k)
                if (k != coupGlisse && f.coups[k].tic == ticCible && rectCoup (f, k).expanded (2.0f, 4.0f).contains (juce::Point<float> (rectCoup (f, k).getCentreX(), e.position.y)))
                    autre = k;
            const int son = f.coups[coupGlisse].son;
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
    if (son < 0)
        return;
    const int tic = ticDeX (e.position.x, *f);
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
