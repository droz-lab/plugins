#include "Grille.h"

namespace ui = droz::ui;
using namespace riff;

Grille::Grille (PluginProcessor& p, int s) : proc (p), seq (s)
{
    setTooltip (textes::u ("Clic dans le vide : ajoute une note. Glisser : la déplace. Glisser son bord droit : l'allonge. Double-clic : l'enlève. "
                           "Clic droit : noyau, accent, glissé."));
}

void Grille::montrer (const Riff& r, int pasVisibles)
{
    motif = r;
    vue = juce::jmax (8, pasVisibles);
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
        g.drawText (textes::u ("Ce motif se joue à une séquence. « Écrire la 2 » en compose une contre lui."), z, juce::Justification::centred);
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
                if (tour == 0 && n.p == survol)
                {
                    g.setColour (ui::colours::text);
                    g.drawRoundedRectangle (b, 2.0f, 1.0f);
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
                return { i, p.x > b.getRight() - juce::jmin (6.0f, b.getWidth() * 0.3f) };
        }
    return {};
}

void Grille::changer (int pas, const std::function<void (Note&)>& f, bool debut)
{
    proc.editer ([this, pas, &f] (Riff& r) {
        auto& w = r.v[(size_t) seq];
        if (const int i = w.indice (pas); i >= 0)
            f (w.notes[i]);
    }, debut);
}

void Grille::mouseMove (const juce::MouseEvent& e)
{
    const auto c = trouver (e.position);
    const int p = c.note >= 0 ? voie().notes[c.note].p : -1;
    setMouseCursor (c.note < 0 ? juce::MouseCursor::NormalCursor : c.bord ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor);
    if (std::exchange (survol, p) != p)
        repaint();
}
void Grille::mouseExit (const juce::MouseEvent&) { if (std::exchange (survol, -1) != -1) repaint(); }

void Grille::mouseDown (const juce::MouseEvent& e)
{
    geste = Geste::aucun;
    commence = false;
    if (e.getNumberOfClicks() < 2)
        pasNeuf = -1;
    if (! ecrite())
        return;
    const auto c = trouver (e.position);
    if (e.mods.isPopupMenu())
    {
        if (c.note >= 0)
            menu (voie().notes[c.note].p);
        return;
    }
    if (c.note >= 0)
    {
        const auto& n = voie().notes[c.note];
        geste = c.bord ? Geste::allonger : Geste::deplacer;
        pasTenu = n.p;
        prise = pasA (e.position.x) - n.p;
        hauteurTenue = hauteurA (e.position.y);
        return;
    }
    const int p = pasA (e.position.x);
    if (! zone().contains (e.position) || p < 0 || p >= voie().len || voie().indice (p) >= 0)
        return;
    const int m = dansGamme (juce::jlimit (0, 127, hauteurA (e.position.y)));
    proc.editer ([this, p, m] (Riff& r) {
        Note n;
        n.p = (uint8_t) p;
        n.m[0] = (int8_t) m;
        r.v[(size_t) seq].notes.push (n);
    }, true);
    commence = true;
    pasNeuf = p;
    prise = 0;
    geste = Geste::deplacer;
    pasTenu = p;
    hauteurTenue = m;
}

void Grille::mouseDrag (const juce::MouseEvent& e)
{
    if (geste == Geste::aucun || (! commence && e.getDistanceFromDragStart() < 3))
        return;
    const int len = proc.motif().v[(size_t) seq].len;
    const int p0 = pasA (e.position.x), p = juce::jlimit (0, len - 1, p0);
    if (geste == Geste::allonger)
    {
        const int l = juce::jlimit (1, len, p - pasTenu + 1);
        changer (pasTenu, [l] (Note& n) { n.l = (uint8_t) l; }, ! commence);
        commence = true;
        return;
    }
    const int cible = juce::jlimit (0, len - 1, p0 - prise);
    const int h = juce::jlimit (0, 127, hauteurA (e.position.y));
    const int d = h - hauteurTenue, ton = algos::base (motif.fam);
    if (d == 0 && cible == pasTenu)
        return;
    // En degres : un accord garde sa forme dans la gamme
    int degres = 0;
    for (int m = juce::jmin (h, hauteurTenue) + 1; m <= juce::jmax (h, hauteurTenue); ++m)
        degres += algos::dansGamme (m, ton) ? 1 : 0;
    const int sens = d < 0 ? -degres : degres;
    const int depuis = pasTenu;
    bool bouge = false;
    proc.editer ([this, depuis, cible, sens, ton, &bouge] (Riff& r) {
        auto& w = r.v[(size_t) seq];
        const int i = w.indice (depuis);
        if (i < 0)
            return;
        auto& n = w.notes[i];
        if (sens != 0)
            for (int q = 0; q < n.nbm; ++q)
                n.m[(size_t) q] = (int8_t) juce::jlimit (0, 127, algos::marche (n.m[(size_t) q], sens, ton));
        if (w.indice (cible) < 0)
        {
            n.p = (uint8_t) cible;
            bouge = true;
        }
    }, ! commence);
    commence = true;
    if (bouge)
        pasTenu = cible;
    if (sens != 0)
        hauteurTenue = h;
}

void Grille::mouseUp (const juce::MouseEvent&) { geste = Geste::aucun; }

void Grille::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Le premier clic d'un double-clic dans le vide vient d'ajouter la note : elle reste.
    if (e.mods.isPopupMenu() || pasNeuf >= 0)
        return;
    if (const auto c = trouver (e.position); c.note >= 0)
    {
        const int p = voie().notes[c.note].p;
        geste = Geste::aucun;
        proc.editer ([this, p] (Riff& r) {
            auto& w = r.v[(size_t) seq];
            if (const int i = w.indice (p); i >= 0)
                w.notes.retirer (i);
        }, true);
    }
}

void Grille::menu (int pas)
{
    const int i = voie().indice (pas);
    if (i < 0)
        return;
    const auto n = voie().notes[i];
    juce::Component::SafePointer<Grille> moi (this);
    const auto faire = [moi, pas] (std::function<void (Note&)> f) {
        return [moi, pas, f] { if (moi != nullptr) moi->changer (pas, f, true); };
    };
    juce::PopupMenu m;
    m.addItem (textes::u ("Noyau (l'évolution n'y touche pas)"), true, n.n != 0, faire ([] (Note& x) { x.n = ! x.n; }));
    m.addItem ("Accent", true, n.a != 0, faire ([] (Note& x) { x.a = ! x.a; }));
    m.addItem (textes::u ("Glissé vers la suivante"), true, n.g != 0, faire ([] (Note& x) { x.g = ! x.g; }));
    m.addSeparator();
    m.addItem ("Enlever", [moi, pas] {
        if (moi != nullptr)
            moi->proc.editer ([moi, pas] (Riff& r) {
                auto& w = r.v[(size_t) moi->seq];
                if (const int k = w.indice (pas); k >= 0)
                    w.notes.retirer (k);
            }, true);
    });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}
