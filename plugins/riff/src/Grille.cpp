#include "Grille.h"

namespace ui = droz::ui;
using namespace riff;

Grille::Grille (PluginProcessor& p, EditionGrille& e, int s) : proc (p), edition (e), seq (s)
{
    setTooltip (textes::u ("Crayon : un clic pose une note, glisser l'allonge. Sélection : un cadre choisit des notes, glisser les déplace ensemble. "
                           "Avec les deux : glisser une note la déplace, son bord droit l'allonge, un double-clic l'enlève. Clic droit : noyau, accent, glissé."));
}

void Grille::montrer (const Riff& r, int pasVisibles)
{
    motif = r;
    vue = juce::jmax (8, pasVisibles);
    if (! ecrite())
        choisies.reset();
    for (int i = 0; i < maxPas; ++i)
        if (choisies[(size_t) i] && voie().indice (i) < 0)
            choisies.reset ((size_t) i);
    if (geste == Geste::aucun)
    {
        int lo = 127, hi = 0;
        if (ecrite())
            for (const auto& n : voie().notes)
            {
                lo = juce::jmin (lo, n.bas());
                hi = juce::jmax (hi, n.haut());
            }
        if (lo > hi)
            lo = hi = algos::base (r.fam) + 6;
        while (hi - lo < 15)
        {
            ++hi;
            if (hi - lo < 15)
                --lo;
        }
        bas = juce::jmax (0, lo - 1);
        haut = juce::jmin (127, hi + 1);
    }
    repaint();
}

void Grille::suivre()
{
    const int p = proc.pasVu[(size_t) seq].load(), t = proc.toniqueVue.load(), d = proc.decalageVu.load(), m = proc.modeVu.load();
    const bool c = proc.valeur (parSon (seq, sOn)) > 0.5f;
    if (p != pasLu || t != tonique || d != decalage || m != mode || c != calcul)
    {
        pasLu = p;
        tonique = t;
        decalage = d;
        mode = m;
        calcul = c;
        repaint();
    }
}

juce::Rectangle<float> Grille::place (int pas, int m, int duree) const
{
    const auto z = zone();
    const float w = largeurPas(), h = hauteurLigne();
    return { z.getX() + (float) pas * w, z.getY() + (float) (haut - m) * h, (float) duree * w, h };
}

int Grille::dansGamme (int m) const
{
    const int ton = algos::base (motif.fam);
    return algos::dansGamme (m, ton) ? m : m - 1;
}

void Grille::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (ui::colours::panel);
    g.fillRoundedRectangle (r, ui::metrics::corner);
    const auto z = zone();
    const float w = largeurPas(), h = hauteurLigne();
    if (! ecrite())
    {
        g.setColour (ui::colours::dim);
        g.setFont (ui::body (14.0f));
        g.drawText (textes::u ("Cette séquence est vide. Le dé « Séq. 2 » en compose une contre la première, ou clique ici pour l'écrire."), z, juce::Justification::centred);
        return;
    }
    const auto& v = voie();
    const float alpha = calcul ? 1.0f : 0.35f;

    // Lignes de la gamme, la tonique plus claire et nommee
    const int ton = algos::base (motif.fam);
    for (int m = bas; m <= haut; ++m)
    {
        const int d = ((m - ton) % 12 + 12) % 12;
        if (! algos::dansGamme (m, ton))
            continue;
        const auto l = place (0, m, vue);
        g.setColour (ui::colours::line.withAlpha (d == 0 ? 0.34f : 0.12f));
        g.fillRect (l.reduced (0, juce::jmin (0.5f, h * 0.1f)));
        if (d == 0 || d == 7)
        {
            g.setColour (ui::colours::dim.withAlpha (d == 0 ? 1.0f : 0.6f));
            g.setFont (ui::body (11.0f));
            g.drawText (textes::nomNote (proc.hauteurEntendue (m, seq)), juce::Rectangle<float> (4, l.getCentreY() - 7, 28, 14), juce::Justification::centredLeft, false);
        }
    }
    for (int p = 0; p <= vue; p += vue > 64 ? 4 : 1)
    {
        g.setColour (ui::colours::line.withAlpha (p % 16 == 0 ? 0.9f : p % 4 == 0 ? 0.45f : 0.16f));
        g.fillRect (z.getX() + (float) p * w - 0.5f, z.getY(), 1.0f, z.getHeight());
    }

    juce::Graphics::ScopedSaveState garde (g);
    g.reduceClipRegion (z.toNearestInt());
    // La boucle, puis ses retours en transparence
    for (int tour = 0; tour * v.len < vue; ++tour)
    {
        const float a = alpha * (tour == 0 ? 1.0f : 0.28f);
        const int o = tour * v.len;
        if (tour > 0)
        {
            g.setColour (ui::colours::text.withAlpha (0.5f));
            const float x = z.getX() + (float) o * w;
            for (float y = z.getY(); y < z.getBottom(); y += 7)
                g.fillRect (x - 0.5f, y, 1.0f, 4.0f);
        }
        for (int i = 0; i < v.notes.n; ++i)
        {
            const auto& n = v.notes[i];
            const auto c = n.n ? ui::colours::accent : ui::colours::variation;
            const bool joue = tour == 0 && pasLu >= n.p && pasLu < n.p + n.l;
            for (int q = 0; q < n.nbm; ++q)
            {
                auto b = place (o + n.p, n.m[(size_t) q], n.l).reduced (juce::jmin (1.5f, w * 0.12f), 0.5f);
                g.setColour ((joue ? c.brighter (0.7f) : c).withAlpha (a * (n.a ? 1.0f : 0.62f)));
                g.fillRoundedRectangle (b, 2.0f);
                if (tour == 0 && n.c)
                {
                    g.setColour (ui::colours::evolution.withAlpha (alpha));
                    g.drawRoundedRectangle (b.expanded (1.0f), 3.0f, 1.8f);
                }
                if (tour == 0 && (n.p == survol || choisies[n.p]))
                {
                    g.setColour (ui::colours::text);
                    g.drawRoundedRectangle (b, 2.0f, choisies[n.p] ? 2.0f : 1.0f);
                }
            }
            if (n.g && v.notes.n > 1) // glisse : un trait jusqu'a la note suivante
            {
                const auto& s = v.notes[(i + 1) % v.notes.n];
                const auto de = place (o + n.p, n.haut(), n.l), vers = place (o + (s.p > n.p ? s.p : s.p + v.len), s.haut(), 1);
                g.setColour (ui::colours::text.withAlpha (a * 0.8f));
                g.drawLine (de.getRight() - w * 0.4f, de.getCentreY(), vers.getX() + w * 0.2f, vers.getCentreY(), 1.6f);
            }
        }
    }
    for (int p = 0; masque != 0 && p < vue; ++p) // la partie avec qui cette sequence joue
        if ((masque >> (p % 16) & 1) != 0)
        {
            g.setColour (ui::colours::hauteur.withAlpha (0.1f));
            g.fillRect (z.getX() + (float) p * w, z.getY(), w, z.getHeight());
            g.setColour (ui::colours::hauteur.withAlpha (0.9f));
            g.fillRect (z.getX() + (float) p * w + 1, z.getBottom() - 4, w - 2, 3.0f);
        }
    if (! cadre.isEmpty())
    {
        g.setColour (ui::colours::text.withAlpha (0.1f));
        g.fillRect (cadre);
        g.setColour (ui::colours::text.withAlpha (0.7f));
        g.drawRect (cadre, 1.0f);
    }
    if (pasLu >= 0)
    {
        g.setColour (ui::colours::text.withAlpha (0.16f));
        g.fillRect (z.getX() + (float) pasLu * w, z.getY(), w, z.getHeight());
        g.setColour (ui::colours::text.withAlpha (0.8f));
        g.fillRect (z.getX() + (float) pasLu * w, z.getY(), 1.5f, z.getHeight());
    }
}

Grille::Cible Grille::trouver (juce::Point<float> p) const
{
    if (! ecrite())
        return {};
    const auto& v = voie();
    for (int i = v.notes.n - 1; i >= 0; --i)
        for (int q = 0; q < v.notes[i].nbm; ++q)
        {
            const auto b = place (v.notes[i].p, v.notes[i].m[(size_t) q], v.notes[i].l).expanded (0, 2.0f);
            if (b.contains (p))
                return { i, q, p.x > b.getRight() - juce::jmin (6.0f, b.getWidth() * 0.3f) };
        }
    return {};
}

/** Un changement de la boucle ; le premier d'un geste est annulable, les suivants en font partie. */
void Grille::ecrire (const std::function<void (Voie&)>& f)
{
    const bool neuf = ! ecrite();
    proc.editer ([this, &f] (Riff& r) {
        if (seq >= r.nb) // la sequence 2 d'un motif qui n'en avait qu'une
        {
            r.nb = seq + 1;
            r.v[(size_t) seq] = {};
            r.v[(size_t) seq].len = r.v[0].len;
        }
        f (r.v[(size_t) seq]);
    }, ! std::exchange (commence, true));
    motif = proc.motif();
    if (neuf)
        proc.poser (parSon (seq, sOn), 1);
    repaint();
}

void Grille::poser (Voie& w, int p, int m) const
{
    if (const int i = w.indice (p); i >= 0) // un pas deja pris : la hauteur entre dans l'accord
    {
        auto& n = w.notes[i];
        if (n.nbm < maxVoix && std::find (n.m.begin(), n.m.begin() + n.nbm, (int8_t) m) == n.m.begin() + n.nbm)
        {
            n.m[n.nbm++] = (int8_t) m;
            std::sort (n.m.begin(), n.m.begin() + n.nbm);
        }
        return;
    }
    Note n;
    n.p = (uint8_t) p;
    n.m[0] = (int8_t) m;
    w.notes.push (n);
}

void Grille::enlever (const Cible& c)
{
    const int p = voie().notes[c.note].p, v = c.voix;
    ecrire ([p, v] (Voie& w) {
        const int i = w.indice (p);
        if (i < 0)
            return;
        auto& n = w.notes[i];
        if (n.nbm < 2)
        {
            w.notes.retirer (i);
            return;
        }
        for (int q = v; q + 1 < juce::jmin ((int) n.nbm, maxVoix); ++q)
            n.m[(size_t) q] = n.m[(size_t) q + 1];
        --n.nbm;
    });
}

/** Les notes choisies de `depart`, `pas` plus loin et `degres` plus haut. Elles gardent leurs ecarts et remplacent ce qu'elles couvrent. */
void Grille::deplacer (Voie& w, const Voie& depart, Choisies& quoi, int pas, int degres, int ton)
{
    int premier = maxPas, dernier = -1;
    for (const auto& n : depart.notes)
        if (quoi[n.p])
        {
            premier = juce::jmin (premier, (int) n.p);
            dernier = juce::jmax (dernier, (int) n.p);
        }
    if (dernier < 0)
        return;
    pas = juce::jlimit (-premier, depart.len - 1 - dernier, pas);
    Voie x;
    x.len = depart.len;
    Choisies la;
    for (auto n : depart.notes)
        if (quoi[n.p])
        {
            n.p = (uint8_t) (n.p + pas);
            if (degres != 0) // en degres : un accord garde sa forme dans la gamme
                for (int q = 0; q < juce::jmin ((int) n.nbm, maxVoix); ++q)
                    n.m[(size_t) q] = (int8_t) juce::jlimit (0, 127, algos::marche (n.m[(size_t) q], degres, ton));
            la.set (n.p);
            x.notes.push (n);
        }
    for (const auto& n : depart.notes)
        if (! quoi[n.p] && ! la[n.p])
            x.notes.push (n);
    w = x;
    quoi = la;
}

void Grille::toutChoisir (bool oui)
{
    choisies.reset();
    if (oui && ecrite())
        for (const auto& n : voie().notes)
            choisies.set (n.p);
    repaint();
}
bool Grille::effacer()
{
    if (! choix())
        return false;
    commence = false;
    ecrire ([this] (Voie& w) {
        for (int i = w.notes.n; --i >= 0;)
            if (choisies[w.notes[i].p])
                w.notes.retirer (i);
    });
    choisies.reset();
    return true;
}
bool Grille::pousser (int pas, int degres)
{
    if (! choix())
        return false;
    commence = false;
    ecrire ([&] (Voie& w) {
        const auto avant = w;
        deplacer (w, avant, choisies, pas, degres, algos::base (motif.fam));
    });
    return true;
}
static const char* const entete = "DROZ-RIFF-NOTES 1\n";
bool Grille::copier() const
{
    if (! ecrite())
        return false;
    Riff r;
    r.fam = motif.fam;
    r.v[0] = voie();
    if (choix())
        for (int i = r.v[0].notes.n; --i >= 0;)
            if (! choisies[r.v[0].notes[i].p])
                r.v[0].notes.retirer (i);
    if (r.v[0].notes.n == 0)
        return false;
    juce::SystemClipboard::copyTextToClipboard (entete + riff::ecrire (r));
    return true;
}
/** Sous la souris ; sinon a la meme place. Les notes collees restent choisies. */
bool Grille::coller()
{
    const auto t = juce::SystemClipboard::getTextFromClipboard();
    Riff r;
    if (! t.startsWith (entete) || ! lire (t.substring (juce::String (entete).length()).trim(), r) || r.v[0].notes.n == 0)
        return false;
    const int debut = r.v[0].notes[0].p;
    int vers = debut;
    if (isMouseOver())
        vers = juce::jlimit (0, juce::jmax (0, voie().len - 1), pasA ((float) getMouseXYRelative().x));
    commence = false;
    choisies.reset();
    ecrire ([&] (Voie& w) {
        for (auto n : r.v[0].notes)
        {
            const int p = n.p - debut + vers;
            if (p >= w.len)
                continue;
            if (const int i = w.indice (p); i >= 0)
                w.notes.retirer (i);
            n.p = (uint8_t) p;
            w.notes.push (n);
            choisies.set ((size_t) p);
        }
    });
    return true;
}

void Grille::mouseMove (const juce::MouseEvent& e)
{
    const auto c = trouver (e.position);
    const int p = c.note >= 0 ? voie().notes[c.note].p : -1;
    const bool bouge = edition.outil == EditionGrille::selection || edition.outil == EditionGrille::crayon;
    setMouseCursor (c.note < 0 ? (edition.outil == EditionGrille::selection ? juce::MouseCursor::NormalCursor : juce::MouseCursor::CrosshairCursor)
                    : ! bouge  ? juce::MouseCursor::PointingHandCursor
                    : c.bord   ? juce::MouseCursor::LeftRightResizeCursor
                               : juce::MouseCursor::DraggingHandCursor);
    if (std::exchange (survol, p) != p)
        repaint();
}
void Grille::mouseExit (const juce::MouseEvent&) { if (std::exchange (survol, -1) != -1) repaint(); }

void Grille::mouseDown (const juce::MouseEvent& e)
{
    using E = EditionGrille;
    geste = Geste::aucun;
    commence = false;
    if (e.getNumberOfClicks() < 2)
        neuve = -1;
    edition.active = seq;
    if (touchee != nullptr)
        touchee();
    const auto c = trouver (e.position);
    if (e.mods.isPopupMenu())
    {
        if (c.note >= 0)
            menu (voie().notes[c.note].p);
        return;
    }
    const int p = pasA (e.position.x), h = hauteurA (e.position.y);
    ancre = e.position;
    pasTenu = p;
    hauteurTenue = h;
    if (c.note >= 0)
    {
        const auto n = voie().notes[c.note];
        if (edition.outil == E::gomme)
        {
            geste = Geste::gommer;
            enlever (c);
            return;
        }
        if (edition.outil == E::accent)
        {
            geste = Geste::accentuer;
            accentPose = n.a == 0;
            ecrire ([this, &n] (Voie& w) { if (const int i = w.indice (n.p); i >= 0) w.notes[i].a = accentPose; });
            return;
        }
        if (e.mods.isCommandDown())
            choisies.flip (n.p);
        else if (! choisies[n.p])
        {
            choisies.reset();
            choisies.set (n.p);
        }
        geste = c.bord ? Geste::allonger : Geste::deplacer;
        depart = voie();
        auDepart = choisies;
        repaint();
        return;
    }
    if (! zone().contains (e.position))
        return;
    if (edition.outil == E::gomme || edition.outil == E::accent)
    {
        geste = edition.outil == E::gomme ? Geste::gommer : Geste::accentuer;
        accentPose = true;
        return;
    }
    if (edition.outil == E::selection && e.getNumberOfClicks() < 2)
    {
        geste = Geste::lasso;
        if (! e.mods.isCommandDown())
            choisies.reset();
        auDepart = choisies;
        repaint();
        return;
    }
    const int len = ecrite() ? voie().len : motif.v[0].len;
    if (p < 0 || p >= len)
        return;
    const int m = dansGamme (juce::jlimit (0, 127, h));
    ecrire ([&] (Voie& w) { poser (w, p, m); });
    neuve = p;
    choisies.reset();
    choisies.set ((size_t) p);
    depart = voie();
    auDepart = choisies;
    geste = Geste::allonger;
}

void Grille::mouseDrag (const juce::MouseEvent& e)
{
    if (geste == Geste::aucun || (! commence && e.getDistanceFromDragStart() < 3))
        return;
    const int p = pasA (e.position.x), h = juce::jlimit (0, 127, hauteurA (e.position.y));
    if (geste == Geste::lasso)
    {
        cadre = juce::Rectangle<float> (ancre, e.position).getIntersection (zone());
        choisies = auDepart;
        for (const auto& n : voie().notes)
            for (int q = 0; q < n.nbm; ++q)
                if (place (n.p, n.m[(size_t) q], n.l).intersects (cadre))
                    choisies.set (n.p);
        repaint();
        return;
    }
    if (geste == Geste::gommer || geste == Geste::accentuer)
    {
        if (const auto c = trouver (e.position); c.note >= 0)
        {
            if (geste == Geste::gommer)
                enlever (c);
            else if (const auto n = voie().notes[c.note]; (n.a != 0) != accentPose)
                ecrire ([this, &n] (Voie& w) { if (const int i = w.indice (n.p); i >= 0) w.notes[i].a = accentPose; });
        }
        return;
    }
    const int dp = p - pasTenu;
    if (geste == Geste::allonger)
    {
        ecrire ([this, dp] (Voie& w) {
            for (auto& n : w.notes)
                if (const int i = depart.indice (n.p); i >= 0 && choisies[n.p])
                    n.l = (uint8_t) juce::jlimit (1, w.len, depart.notes[i].l + dp);
        });
        return;
    }
    const int ton = algos::base (motif.fam);
    int degres = 0;
    for (int m = juce::jmin (h, hauteurTenue) + 1; m <= juce::jmax (h, hauteurTenue); ++m)
        degres += algos::dansGamme (m, ton) ? 1 : 0;
    if (h < hauteurTenue)
        degres = -degres;
    if (! commence && dp == 0 && degres == 0)
        return;
    auto quoi = auDepart;
    ecrire ([&] (Voie& w) { deplacer (w, depart, quoi, dp, degres, ton); });
    choisies = quoi;
}

void Grille::mouseUp (const juce::MouseEvent&)
{
    geste = Geste::aucun;
    cadre = {};
    repaint();
}

void Grille::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Le premier clic d'un double-clic dans le vide vient de poser la note : elle reste.
    if (e.mods.isPopupMenu() || neuve >= 0 || edition.outil == EditionGrille::gomme || edition.outil == EditionGrille::accent)
        return;
    if (const auto c = trouver (e.position); c.note >= 0)
    {
        geste = Geste::aucun;
        commence = false;
        enlever (c);
    }
}

void Grille::menu (int pas)
{
    const int i = voie().indice (pas);
    if (i < 0)
        return;
    const auto n = voie().notes[i];
    juce::Component::SafePointer<Grille> moi (this);
    if (! choisies[(size_t) pas])
    {
        choisies.reset();
        choisies.set ((size_t) pas);
        repaint();
    }
    const auto faire = [moi] (std::function<void (Note&)> f) { // toutes les notes choisies prennent la meme valeur
        return [moi, f] {
            if (moi == nullptr)
                return;
            moi->commence = false;
            moi->ecrire ([moi, &f] (Voie& w) {
                for (auto& x : w.notes)
                    if (moi->choisies[x.p])
                        f (x);
            });
        };
    };
    juce::PopupMenu m;
    m.addItem (textes::u ("Noyau (l'évolution n'y touche pas)"), true, n.n != 0, faire ([v = n.n == 0] (Note& x) { x.n = v; }));
    m.addItem ("Accent", true, n.a != 0, faire ([v = n.a == 0] (Note& x) { x.a = v; }));
    m.addItem (textes::u ("Glissé vers la suivante"), true, n.g != 0, faire ([v = n.g == 0] (Note& x) { x.g = v; }));
    m.addSeparator();
    m.addItem ("Copier", [moi] { if (moi != nullptr) moi->copier(); });
    m.addItem ("Enlever", [moi] { if (moi != nullptr) moi->effacer(); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}
