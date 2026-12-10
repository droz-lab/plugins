#pragma once
// Droz Vox, interface : pages Multibande, Doubleur, Harmonies, Reverbe (reprises du prototype HTML).

#include "PagesA.h"

namespace vue
{
//==============================================================================
// MULTIBANDE : trois bandes. Glisser une bande = son gain ; losanges = coupures ; dans chaque bande, deux traits :
// plein = seuil de compression (vers le bas), pointille = seuil de remontee (vers le haut). Molette sur un trait = ratio.
inline juce::String idMb (int b, const char* s) { return "mb" + juce::String (b + 1) + "_" + s; }
inline juce::Colour coulMb (int b) { return colours::track ((b % 7) + 1); }
inline vox::BandeMb lireBandeMb (Apvts& a, int b)
{
    vox::BandeMb B;
    B.gain = valeur (a, idMb (b, "gain"));
    B.seuil = valeur (a, idMb (b, "seuil"));
    B.ratio = valeur (a, idMb (b, "ratio"));
    B.seuilHaut = valeur (a, idMb (b, "seuilh"));
    B.ratioHaut = valeur (a, idMb (b, "ratioh"));
    B.maxHaut = valeur (a, idMb (b, "maxh"));
    B.vitesse = valeur (a, idMb (b, "vitesse"));
    B.on = actif (a, idMb (b, "on"));
    B.solo = actif (a, idMb (b, "solo"));
    return B;
}
inline std::array<double, nbMb + 1> bordsMb (Apvts& a)
{
    std::array<double, nbMb + 1> b {};
    b[0] = 20;
    for (int k = 0; k < nbMb - 1; ++k)
        b[(size_t) k + 1] = valeur (a, "mb_coup" + juce::String (k + 1));
    b[nbMb] = 20000;
    return b;
}

class EcranMulti : public Ecran
{
public:
    EcranMulti (PluginProcessor& p, std::function<void (int)> choisir, std::function<int()> choisie)
        : proc (p), a (p.apvts), surChoix (std::move (choisir)), sel (std::move (choisie))
    {
        setTooltip ("Multibande : glisser une bande haut / bas = sa hauteur (gain). Trait plein = seuil de compression (vers le bas), pointillé = seuil de remontée (vers le haut) : glisser haut / bas, molette = ratio. Losanges = coupures. Maj = fin, double-clic = défaut. Couleur pleine = ce que la compression fait en direct ; trait blanc = réponse totale."_u);
    }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1); }
    float hS() const { return zone().getHeight() - 16; }
    float yG (double db) const { return zone().getY() + hS() * 0.5f - (float) juce::jlimit (-24.0, 24.0, db) * hS() * 0.42f / 24; }
    float pxDb() const { return hS() * 0.42f / 24; }
    // echelle de niveau (seuils) : 0 dB en haut, -80 dB en bas
    float yL (double L) const { return zone().getY() + 14 + (float) juce::jlimit (0.0, 1.0, -L / 80) * (hS() - 28); }
    double L (float y) const { return -80.0 * (y - zone().getY() - 14) / (hS() - 28); }
    std::pair<float, float> xBande (int b) const
    {
        const Echelle e (zone());
        const auto bo = bordsMb (a);
        return { b ? e.x (bo[(size_t) b]) : zone().getX(), b < nbMb - 1 ? e.x (bo[(size_t) b + 1]) : zone().getRight() };
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const Echelle e (z);
        const float h = hS(), y0 = z.getY();
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (colours::text.withAlpha (0.08f));
            g.drawVerticalLine ((int) e.x (f), y0, y0 + h);
        }
        texte (g, "100", e.x (100) + 3, y0 + h + 8, 9.0f, colours::dim);
        texte (g, "1k", e.x (1000) + 3, y0 + h + 8, 9.0f, colours::dim);
        texte (g, "10k", e.x (10000) + 3, y0 + h + 8, 9.0f, colours::dim);
        for (int db : { 12, -12 })
        {
            g.setColour (colours::text.withAlpha (0.05f));
            g.drawHorizontalLine ((int) yG (db), z.getX(), z.getRight());
            texte (g, (db > 0 ? "+" : "") + juce::String (db), z.getRight() - 4, yG (db) - 7, 9.0f, colours::dim, juce::Justification::centredRight);
        }
        const bool on = actif (a, "mb_on");
        if (on)
        {
            spectre.maj (proc.sMb, proc.frequence.load());
            spectre.dessiner (g, e, [&] (float db) { return y0 + h - juce::jlimit (0.0f, 1.0f, (db + 110) / 100) * h * 0.92f; }, y0 + h,
                              colours::text.withAlpha (0.25f), 1.5f, colours::text.withAlpha (0.04f));
        }
        g.setColour (colours::text.withAlpha (0.14f));
        g.drawHorizontalLine ((int) yG (0), z.getX(), z.getRight());
        bool solo = false;
        for (int b = 0; b < nbMb; ++b)
            solo = solo || actif (a, idMb (b, "solo"));
        std::array<double, nbMb> gains {};
        for (int b = 0; b < nbMb; ++b)
        {
            const auto B = lireBandeMb (a, b);
            const auto [xa, xb] = xBande (b);
            const auto col = coulMb (b);
            const bool choisie = b == sel(), sur = survol.b == b;
            const bool muet = ! B.on || (solo && ! B.solo);
            const float al = muet ? 0.35f : 1.0f;
            g.setColour (col.withAlpha (al * (choisie ? 0.16f : (sur ? 0.11f : 0.06f))));
            g.fillRect (xa, y0, xb - xa, h);
            const float dy = on && B.on ? proc.mesMb[(size_t) b].load() : 0.0f;
            const float yg = yG (B.on ? B.gain : 0.0);
            if (std::abs (dy) > 0.05f)
            {
                const float y1 = yG ((B.on ? B.gain : 0.0) + dy);
                g.setColour (col.withAlpha (al * 0.55f));
                g.fillRect (xa + 4, std::min (yg, y1), xb - xa - 8, std::abs (y1 - yg));
            }
            // seuils : compression (plein) et remontee (pointille)
            const bool surS = survol.b == b && survol.quoi == 1, surH = survol.b == b && survol.quoi == 2;
            const float ys = yL (B.seuil), yh = yL (B.seuilHaut);
            g.setColour (col.withAlpha (al * 0.05f));
            g.fillRect (xa, y0, xb - xa, ys - y0);
            g.setColour (col.withAlpha (al * (surS ? 1.0f : 0.8f)));
            g.drawLine (xa + 4, ys, xb - 4, ys, surS ? 2.0f : 1.2f);
            pointilles (g, { xa + 4, yh, xb - 4, yh }, col.withAlpha (al * (surH ? 1.0f : 0.7f)), surH ? 2.0f : 1.2f, 4, 4);
            if (xb - xa > 90)
            {
                texte (g, "COMP " + juce::String (B.seuil, 1) + " dB  " + juce::String (B.ratio, 1) + ":1", xb - 8, ys - 8, 8.0f,
                       surS ? colours::text : col.withAlpha (al), juce::Justification::centredRight, true);
                texte (g, juce::String (u8 ("REMONTÉE ")) + juce::String (B.seuilHaut, 1) + " dB  " + juce::String (B.ratioHaut, 2) + ":1", xb - 8,
                       yh + 9, 8.0f, surH ? colours::text : col.withAlpha (al * 0.8f), juce::Justification::centredRight, true);
            }
            // niveau de la bande en direct (barre fine a gauche)
            if (on && B.on)
            {
                const float lv = proc.mesMbNiv[(size_t) b].load();
                if (lv > -79)
                {
                    g.setColour (colours::text.withAlpha (0.55f * al));
                    g.fillRect (xa + 6, yL (lv), 3.0f, y0 + h - 14 - yL (lv));
                }
            }
            // gain
            g.setColour (col.withAlpha (al));
            g.drawLine (xa + 14, yg, xb - 4, yg, choisie || (sur && survol.quoi == 0) ? 2.5f : 1.5f);
            if (choisie || sur)
                g.fillRect ((xa + xb) / 2 - 10, yg - 2.5f, 20.0f, 5.0f);
            texte (g, juce::String (b + 1) + (B.solo ? " S" : "") + (! B.on ? " x" : ""), xa + 14, y0 + 10, 9.0f, choisie ? colours::text : col,
                   juce::Justification::centredLeft, true);
            juce::String info;
            if (std::abs (B.gain) > 0.05)
                info << "gain " << fmtDb (B.gain);
            if (std::abs (dy) > 0.05f)
                info << (info.isEmpty() ? "" : " · ") << (dy > 0 ? "remonte +" : "baisse -") << juce::String (std::abs (dy), 1);
            if (info.isNotEmpty() && xb - xa > 60)
                texte (g, info, xa + 14, y0 + 24, 10.0f, choisie ? colours::text : colours::dim);
            gains[(size_t) b] = (! B.on ? 1.0 : juce::Decibels::decibelsToGain ((double) B.gain + dy)) * (solo && ! B.solo ? 0.0 : 1.0);
        }
        // reponse totale (LR4 en phase)
        const auto bo = bordsMb (a);
        juce::Path tp;
        for (float x = z.getX(); x <= z.getRight(); x += 2)
        {
            const double f = e.f (x);
            double t = 0;
            for (int b = 0; b < nbMb; ++b)
            {
                double w = 1;
                if (b > 0)
                {
                    const double r = std::pow (f / bo[(size_t) b], 4);
                    w *= r / (1 + r);
                }
                if (b < nbMb - 1)
                {
                    const double r = std::pow (f / bo[(size_t) b + 1], 4);
                    w *= 1 / (1 + r);
                }
                t += w * gains[(size_t) b];
            }
            const float y = yG (20 * std::log10 (std::max (1e-4, t)));
            if (x == z.getX())
                tp.startNewSubPath (x, y);
            else
                tp.lineTo (x, y);
        }
        g.setColour (on ? colours::text : colours::dim);
        g.strokePath (tp, juce::PathStrokeType (1.5f));
        // coupures
        for (int k = 0; k < nbMb - 1; ++k)
        {
            const float x = e.x (bo[(size_t) k + 1]);
            const bool s = survol.c == k || glisse.c == k;
            pointilles (g, { x, y0, x, y0 + h }, s ? colours::text : colours::text.withAlpha (0.45f), s ? 1.5f : 1.0f);
            losange (g, x, y0 + h * 0.88f, s ? 7.0f : 6.0f, s ? colours::text : colours::background, colours::text);
            if (s)
                texte (g, fmtHz (bo[(size_t) k + 1]), x + 10, y0 + h * 0.88f, 10.0f, colours::text);
        }
        if (! on)
            texte (g, u8 ("module éteint : allume-le avec le rond de sa tuile"), z.getX() + 6, y0 + h - 14, 10.0f, colours::dim);
    }

    struct Prise
    {
        int b = -1, quoi = 0, c = -1; // quoi : 0 = gain, 1 = seuil, 2 = seuil haut
    };
    Prise proche (juce::Point<float> p) const
    {
        const Echelle e (zone());
        const auto bo = bordsMb (a);
        for (int k = 0; k < nbMb - 1; ++k)
            if (std::abs (p.x - e.x (bo[(size_t) k + 1])) < 8 && p.y > zone().getY() + hS() * 0.75f)
                return { -1, 0, k };
        for (int b = 0; b < nbMb; ++b)
        {
            const auto [xa, xb] = xBande (b);
            if (p.x < xa || p.x >= xb)
                continue;
            const float ds = std::abs (p.y - yL (valeur (a, idMb (b, "seuil")))), dh = std::abs (p.y - yL (valeur (a, idMb (b, "seuilh"))));
            if (std::min (ds, dh) < 6)
                return { b, ds <= dh ? 1 : 2, -1 };
            for (int k = 0; k < nbMb - 1; ++k)
                if (std::abs (p.x - e.x (bo[(size_t) k + 1])) < 6)
                    return { -1, 0, k };
            return { b, 0, -1 };
        }
        return {};
    }
    juce::String idPrise (const Prise& q) const
    {
        if (q.c >= 0)
            return "mb_coup" + juce::String (q.c + 1);
        return idMb (q.b, q.quoi == 0 ? "gain" : (q.quoi == 1 ? "seuil" : "seuilh"));
    }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        survol = proche (ev.position);
        setMouseCursor (survol.c >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::UpDownResizeCursor);
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (glisse.b < 0 && glisse.c < 0)
            survol = {};
    }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        glisse = proche (ev.position);
        if (glisse.b < 0 && glisse.c < 0)
            return;
        if (glisse.b >= 0)
            surChoix (glisse.b);
        geste (a, idPrise (glisse), true);
        v0 = valeur (a, idPrise (glisse));
        dernier = ev.position;
        acc = {};
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse.b < 0 && glisse.c < 0)
            return;
        acc += (ev.position - dernier) * (ev.mods.isShiftDown() ? 0.2f : 1.0f);
        dernier = ev.position;
        if (glisse.c >= 0)
        {
            const Echelle e (zone());
            const auto bo = bordsMb (a);
            const int k = glisse.c;
            const double lo = k ? bo[(size_t) k] * 1.26 : 30.0, hi = k < nbMb - 2 ? bo[(size_t) k + 2] / 1.26 : 16000.0;
            regler (a, idPrise (glisse), (float) std::round (juce::jlimit (lo, hi, e.f (e.x (v0) + acc.x))));
        }
        else if (glisse.quoi == 0)
            regler (a, idPrise (glisse), std::round (juce::jlimit (-24.0f, 24.0f, v0 - acc.y / pxDb()) * 2) / 2);
        else
            regler (a, idPrise (glisse), (float) (std::round (juce::jlimit (-80.0, 0.0, L (yL (v0) + acc.y)) * 2) / 2));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse.b >= 0 || glisse.c >= 0)
            geste (a, idPrise (glisse), false);
        glisse = {};
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const auto q = proche (ev.position);
        if (q.b >= 0 || q.c >= 0)
            parDefaut (a, idPrise (q));
    }
    void mouseWheelMove (const juce::MouseEvent& ev, const juce::MouseWheelDetails& w) override
    {
        const auto q = proche (ev.position);
        if (q.b < 0 || q.quoi == 0 || w.deltaY == 0)
            return;
        const juce::String id = idMb (q.b, q.quoi == 1 ? "ratio" : "ratioh");
        const float k = std::pow (ev.mods.isShiftDown() ? 1.02f : 1.08f, w.deltaY > 0 ? 1.0f : -1.0f);
        reglerGeste (a, id, valeur (a, id) * k);
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    std::function<void (int)> surChoix;
    std::function<int()> sel;
    Prise survol, glisse;
    float v0 = 0;
    juce::Point<float> dernier, acc;
    Spectre spectre;
};

// Courbe de la bande choisie : niveau d'entree -> sortie, le point = la bande en ce moment.
class Transfert : public Ecran
{
public:
    Transfert (PluginProcessor& p, std::function<int()> choisie) : proc (p), a (p.apvts), sel (std::move (choisie))
    {
        setTooltip ("Courbe de la bande choisie : niveau d'entrée (de gauche à droite) et de sortie (de bas en haut). Orange = seuil de compression, bleu = seuil de remontée. Le point = la bande en ce moment."_u);
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const int b = sel();
        const auto B = lireBandeMb (a, b);
        auto X = [&] (double db) { return z.getX() + 4 + (float) (db + 80) / 80 * (z.getWidth() - 8); };
        auto Y = [&] (double db) { return z.getBottom() - 4 - (float) (db + 80) / 80 * (z.getHeight() - 8); };
        g.setColour (colours::text.withAlpha (0.12f));
        g.drawLine (X (-80), Y (-80), X (0), Y (0), 1.0f);
        pointilles (g, { X (B.seuil), z.getY(), X (B.seuil), z.getBottom() }, colours::accent.withAlpha (0.5f), 1.0f, 2, 3);
        pointilles (g, { X (B.seuilHaut), z.getY(), X (B.seuilHaut), z.getBottom() }, colours::track (1).withAlpha (0.5f), 1.0f, 2, 3);
        const double q = valeur (a, "mb_quantite") / 100.0;
        juce::Path p;
        for (int L = -80; L <= 0; ++L)
        {
            const float y = Y (L + q * vox::bandeGainDb (L, B));
            if (L == -80)
                p.startNewSubPath (X (L), y);
            else
                p.lineTo (X (L), y);
        }
        g.setColour (coulMb (b));
        g.strokePath (p, juce::PathStrokeType (2.0f));
        if (actif (a, "mb_on"))
        {
            const double L = juce::jlimit (-80.0, 0.0, (double) proc.mesMbNiv[(size_t) b].load());
            const float x = X (L), y = Y (L + proc.mesMb[(size_t) b].load());
            g.setColour (colours::text);
            g.fillEllipse (x - 3.5f, y - 3.5f, 7, 7);
        }
        texte (g, u8 ("entrée"), z.getRight() - 4, z.getBottom() - 8, 8.0f, colours::dim, juce::Justification::centredRight);
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    std::function<int()> sel;
};

class PageMulti : public Page
{
public:
    explicit PageMulti (PluginProcessor& p)
        : Page (p), ecran (p, [this] (int b) { choisir (b); }, [this] { return sel; }), transfert (p, [this] { return sel; })
    {
        ajouter (ecran);
        ajouter (transfert);
        ajouter (bOn.bouton);
        ajouter (bSolo.bouton);
        for (auto* q : { &maxh, &vitesse, &entree, &quantite, &sortie })
            ajouter (q->knob);
        entree.lier (a, "mb_entree");
        quantite.lier (a, "mb_quantite");
        sortie.lier (a, "mb_sortie");
        choisir (1);
    }
    void choisir (int b)
    {
        sel = juce::jlimit (0, nbMb - 1, b);
        bOn.lier (a, idMb (sel, "on"));
        bSolo.lier (a, idMb (sel, "solo"));
        maxh.lier (a, idMb (sel, "maxh"));
        vitesse.lier (a, idMb (sel, "vitesse"));
        repaint();
    }
    void suivre() override { repaint (zoneBande); }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        auto bas = r.removeFromBottom (m::row + m::knobHeight + 3 * m::gap);
        r.removeFromBottom (m::gap);
        ecran.setBounds (r);
        auto glob = bas.removeFromRight (3 * m::knobWidth + 8 + 2 * m::gap);
        bas.removeFromRight (m::gap);
        cadres.push_back ({ glob, "Global" });
        auto gi = glob.reduced (m::gap).withTrimmedTop (m::row + 4);
        rangee (gi, { &entree, &quantite, &sortie });
        cadres.push_back ({ bas, {} });
        zoneBande = bas;
        auto in = bas.reduced (m::gap);
        auto tete = in.removeFromTop (m::row);
        bSolo.bouton.setBounds (tete.removeFromRight (70));
        tete.removeFromRight (4);
        bOn.bouton.setBounds (tete.removeFromRight (80));
        in.removeFromTop (6);
        rangee (in, { &maxh, &vitesse }, 8);
        transfert.setBounds (in.removeFromLeft (std::min (200, in.getWidth())).withHeight (m::knobHeight - 8));
    }
    void dessinerPlus (juce::Graphics& g) override
    {
        auto in = zoneBande.reduced (m::gap);
        const auto bo = bordsMb (a);
        g.setColour (coulMb (sel));
        g.fillEllipse ((float) in.getX(), in.getY() + m::row / 2.0f - 4, 8, 8);
        texte (g, "Bande " + juce::String (sel + 1), (float) in.getX() + 14, in.getY() + m::row / 2.0f, 10.0f, colours::text, juce::Justification::centredLeft, true);
        texte (g, fmtHz (bo[(size_t) sel]) + " - " + fmtHz (bo[(size_t) sel + 1]), (float) in.getX() + 100, in.getY() + m::row / 2.0f, 11.0f, colours::dim);
    }

private:
    int sel = 1;
    EcranMulti ecran;
    Transfert transfert;
    juce::Rectangle<int> zoneBande;
    Bascule bOn { "Active", "Allumer / contourner la bande choisie (contournée : ni compression ni gain)."_u };
    Bascule bSolo { "Solo", "Écouter la bande choisie seule (plusieurs solos possibles)."_u };
    Potard maxh { "Remontée max"_u, "Remontée maximale de la bande : le souffle et les silences ne montent jamais plus que ça."_u, " dB" };
    Potard vitesse { "Vitesse", "Bande choisie : 0 = très rapide, 100 = lent."_u, " %" };
    Potard entree { "Entrée"_u, "Niveau envoyé dans le multibande : plus fort = il travaille plus."_u, " dB" };
    Potard quantite { "Quantité"_u, "Dosage de la compression (haut et bas) sur toutes les bandes. Les gains de bande restent."_u, " %" };
    Potard sortie { "Sortie", "Niveau de sortie du module."_u, " dB" };
};

//==============================================================================
// DOUBLEUR : image stereo en losange (M/S) ; les deux points orange sont les copies.
class EcranDoubleur : public Ecran
{
public:
    explicit EcranDoubleur (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        tl.resize (2048);
        tr.resize (2048);
        setTooltip ("Image stéréo de la lead : la trace montre la largeur (verticale = mono, étalée = large). Les deux points sont les copies : leur place suit Largeur, leur mouvement suit Variation."_u);
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const float cx = z.getCentreX(), cy = z.getCentreY(), R = std::min (z.getWidth() * 0.42f, z.getHeight() * 0.44f);
        g.setColour (colours::text.withAlpha (0.08f));
        juce::Path l;
        l.startNewSubPath (cx, cy - R);
        l.lineTo (cx + R, cy);
        l.lineTo (cx, cy + R);
        l.lineTo (cx - R, cy);
        l.closeSubPath();
        g.strokePath (l, juce::PathStrokeType (1.0f));
        g.drawLine (cx, cy - R, cx, cy + R);
        g.drawLine (cx - R * 0.7f, cy - R * 0.7f, cx + R * 0.7f, cy + R * 0.7f);
        g.drawLine (cx + R * 0.7f, cy - R * 0.7f, cx - R * 0.7f, cy + R * 0.7f);
        texte (g, "G", cx - R * 0.72f, cy - R * 0.72f - 6, 9.0f, colours::dim, juce::Justification::centredRight, true);
        texte (g, "D", cx + R * 0.72f, cy - R * 0.72f - 6, 9.0f, colours::dim, juce::Justification::centredLeft, true);
        texte (g, "MONO", cx, cy - R - 10, 9.0f, colours::dim, juce::Justification::centred, true);
        // trace : mid vers le haut, side sur le cote
        proc.sDbG.lire (tl.data(), (int) tl.size());
        proc.sDbD.lire (tr.data(), (int) tr.size());
        float pk = 1e-4f;
        for (size_t i = 0; i < tl.size(); ++i)
            pk = std::max ({ pk, std::abs (tl[i]), std::abs (tr[i]) });
        pkL = std::max (pk, pkL * 0.9f);
        const float sc = R * 0.9f / std::max (0.05f, pkL);
        juce::Path p;
        for (size_t i = 0; i < tl.size(); i += 2)
        {
            const float x = cx + (tr[i] - tl[i]) * 0.7071f * sc, y = cy - (tl[i] + tr[i]) * 0.7071f * sc;
            if (i == 0)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        g.setColour (colours::accent.withAlpha (0.4f));
        g.strokePath (p, juce::PathStrokeType (1.0f));
        const bool on = actif (a, "db_on");
        if (on)
        {
            const float larg = valeur (a, "db_largeur") / 100, vol = juce::Decibels::decibelsToGain (valeur (a, "db_volume")),
                        var = valeur (a, "db_variation") / 100, des = valeur (a, "db_desaccord");
            for (int v = 0; v < 2; ++v)
            {
                const float s = v == 0 ? -1.0f : 1.0f;
                const float dA = proc.mesDerive[(size_t) v][0].load(), dB = proc.mesDerive[(size_t) v][1].load();
                const float an = s * larg * juce::MathConstants<float>::pi / 4 + 0.08f * dB * var,
                            r = R * (0.45f + 0.35f * std::sqrt (vol)) * (1 + 0.15f * dA * var);
                const float x = cx + std::sin (an) * r, y = cy - std::cos (an) * r;
                g.setColour (colours::accent);
                g.fillEllipse (x - 5, y - 5, 10, 10);
                texte (g, (s < 0 ? "+" : "-") + juce::String (des, 1) + " ct", x, y + 14, 9.0f, colours::dim, juce::Justification::centred);
            }
        }
        g.setColour (colours::text);
        g.fillEllipse (cx - 4, cy - R * 0.25f - 4, 8, 8);
        texte (g, "LEAD", cx + 8, cy - R * 0.25f, 9.0f, colours::dim, juce::Justification::centredLeft, true);
        texte (g, on ? "copies " + fmtDb (valeur (a, "db_volume")) + u8 (", écart ") + juce::String (valeur (a, "db_ecart"), 1) + " ms" : u8 ("doubleur éteint"),
               z.getX() + 6, z.getBottom() - 10, 10.0f, colours::dim);
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    std::vector<float> tl, tr;
    float pkL = 0.05f;
};

class PageDoubleur : public Page
{
public:
    explicit PageDoubleur (PluginProcessor& p) : Page (p), ecran (p)
    {
        ajouter (ecran);
        for (auto* q : { &volume, &largeur, &ecart, &desaccord, &variation })
            ajouter (q->knob);
        volume.lier (a, "db_volume");
        largeur.lier (a, "db_largeur");
        ecart.lier (a, "db_ecart");
        desaccord.lier (a, "db_desaccord");
        variation.lier (a, "db_variation");
    }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        cadres.push_back ({ r, "Doubleur" });
        auto in = r.reduced (m::gap).withTrimmedTop (m::row + 4);
        auto bas = in.removeFromBottom (m::knobHeight);
        in.removeFromBottom (m::gap);
        ecran.setBounds (in);
        rangee (bas, { &volume, &largeur, &ecart, &desaccord, &variation }, 8);
    }
    void dessinerPlus (juce::Graphics& g) override
    {
        texte (g, "lead seulement", (float) getWidth() - m::gap, m::gap + m::row / 2.0f, 11.0f, colours::dim, juce::Justification::centredRight);
    }

private:
    EcranDoubleur ecran;
    Potard volume { "Volume", "Niveau des deux copies par rapport à la lead."_u, " dB" };
    Potard largeur { "Largeur", "0 = copies au centre (épaissit), 100 = une copie à fond à gauche, l'autre à droite."_u, " %" };
    Potard ecart { "Écart"_u, "Retard des copies : court = une voix plus épaisse, long = deux chanteurs."_u, " ms" };
    Potard desaccord { "Désaccord"_u, "Une copie un peu plus haute, l'autre un peu plus basse (en cents)."_u, " ct" };
    Potard variation { "Variation", "Dérive lente du retard, de la justesse et du niveau de chaque copie : sonne comme une vraie seconde prise."_u, " %" };
};

//==============================================================================
// HARMONIES
inline juce::String idV (int v, const juce::String& s) { return juce::String ("h") + minuscules[v] + "_" + s; }
inline juce::String idVq (int v, int b, const char* s) { return idV (v, "eq" + juce::String (b + 1) + "_" + s); }

// courbe complete d'une voix (coupe-bas, coupe-haut 24 dB/oct, 4 bandes), en dB
inline double reponseVoix (Apvts& a, int v, double f, double fs)
{
    double mag = 1;
    vox::BandeEq lc;
    lc.type = vox::coupeBas;
    lc.f = valeur (a, idV (v, "lc"));
    lc.q = 0.7071;
    lc.pente = 24;
    vox::BandeEq hc = lc;
    hc.type = vox::coupeHaut;
    hc.f = valeur (a, idV (v, "hc"));
    mag *= vox::reponseEq (lc, f, fs, 0) * vox::reponseEq (hc, f, fs, 0);
    for (int b = 0; b < 4; ++b)
    {
        vox::BandeEq e;
        e.type = vox::typeEqVoix[b];
        e.f = valeur (a, idVq (v, b, "freq"));
        e.q = valeur (a, idVq (v, b, "q"));
        e.g = valeur (a, idVq (v, b, "gain"));
        mag *= vox::reponseEq (e, f, fs, e.g);
    }
    return 20 * std::log10 (std::max (1e-6, mag));
}

// EQ d'une voix, en grand : losanges = coupe-bas / coupe-haut, points 1 a 4 = bandes.
class EcranEqVoix : public Ecran
{
public:
    EcranEqVoix (PluginProcessor& p, std::function<void()> fermer) : proc (p), a (p.apvts), surFermer (std::move (fermer))
    {
        setTooltip ("Filtre et EQ de la voix : losanges = coupe-bas / coupe-haut (24 dB/oct, glisser de côté) ; points 1 à 4 = bandes (fréquence, gain), molette = largeur. Maj = fin, double-clic = remise à plat. Fond : spectre de la voix."_u);
    }
    int voix = 0;
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1).withTrimmedTop (22); }
    float eqY (double db) const
    {
        const auto z = zone();
        return z.getY() + z.getHeight() / 2 - (float) db / 18 * (z.getHeight() / 2 - 10);
    }
    float fPoint (int k) const
    {
        return k == 0 ? valeur (a, idV (voix, "lc")) : (k == 5 ? valeur (a, idV (voix, "hc")) : valeur (a, idVq (voix, k - 1, "freq")));
    }
    float yPoint (int k) const { return k == 0 || k == 5 ? eqY (-3) : eqY (valeur (a, idVq (voix, k - 1, "gain"))); }
    void draw (juce::Graphics& g, juce::Rectangle<float> zz, double) override
    {
        fondEcran (g, zz);
        const auto col = coulVoix (voix);
        g.setColour (col);
        g.fillEllipse (zz.getX() + 8, zz.getY() + 7, 8, 8);
        texte (g, "EQ voix " + juce::String (lettres[voix]), zz.getX() + 22, zz.getY() + 11, 10.0f, colours::text, juce::Justification::centredLeft, true);
        texte (g, "FERMER  x", zz.getRight() - 8, zz.getY() + 11, 9.0f, colours::dim, juce::Justification::centredRight, true);
        const auto z = zone();
        const Echelle e (z, 4);
        const double fs = proc.frequence.load();
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (colours::text.withAlpha (0.08f));
            g.drawVerticalLine ((int) e.x (f), z.getY(), z.getBottom());
        }
        for (int db : { -12, -6, 0, 6, 12 })
        {
            g.setColour (colours::text.withAlpha (db ? 0.06f : 0.16f));
            g.drawHorizontalLine ((int) eqY (db), z.getX(), z.getRight());
        }
        texte (g, "100", e.x (100) + 3, z.getBottom() - 7, 9.0f, colours::dim);
        texte (g, "1k", e.x (1000) + 3, z.getBottom() - 7, 9.0f, colours::dim);
        texte (g, "10k", e.x (10000) + 3, z.getBottom() - 7, 9.0f, colours::dim);
        spectre.maj (proc.sVoix[(size_t) voix], fs);
        spectre.dessiner (g, e, [&] (float db) { return z.getBottom() - juce::jlimit (0.0f, 1.0f, (db + 100) / 90) * z.getHeight() * 0.9f; },
                          z.getBottom(), juce::Colours::transparentBlack, 0.0f, colours::text.withAlpha (0.07f));
        const float xl = e.x (fPoint (0)), xh = e.x (fPoint (5));
        g.setColour (colours::background.withAlpha (0.45f));
        g.fillRect (z.getX(), z.getY(), xl - z.getX(), z.getHeight());
        g.fillRect (xh, z.getY(), z.getRight() - xh, z.getHeight());
        juce::Path p;
        for (float x = z.getX(); x <= z.getRight(); x += 2)
        {
            const float y = juce::jlimit (z.getY() - 2, z.getBottom() + 2, eqY (reponseVoix (a, voix, e.f (x), fs)));
            if (x == z.getX())
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (2.0f));
        for (int k = 0; k < 6; ++k)
        {
            const float x = e.x (fPoint (k)), y = yPoint (k);
            const bool on = survol == k || glisse == k;
            if (k == 0 || k == 5)
            {
                pointilles (g, { x, z.getY(), x, z.getBottom() }, col.withAlpha (on ? 0.5f : 0.22f), 1.0f);
                const float r = on ? 7.0f : 6.0f;
                losange (g, x, y, r, on ? col : colours::background, col);
                texte (g, k == 0 ? "LC" : "HC", x, y + r + 8, 8.0f, colours::dim, juce::Justification::centred, true);
                continue;
            }
            g.setColour (on ? col : colours::background);
            g.fillEllipse (x - 5, y - 5, 10, 10);
            g.setColour (col);
            g.drawEllipse (x - 5, y - 5, 10, 10, 1.5f);
            texte (g, juce::String (k), x, y + 0.5f, 8.0f, on ? colours::background : colours::text, juce::Justification::centred, true);
        }
        const int ie = glisse >= 0 ? glisse : survol;
        if (ie >= 0)
        {
            juce::String t;
            if (ie == 0 || ie == 5)
            {
                const float f = fPoint (ie);
                const bool ouvert = (ie == 0 && f <= 20.5f) || (ie == 5 && f >= 19999);
                t = juce::String (ie == 0 ? "Coupe-bas " : "Coupe-haut ") + (ouvert ? juce::String ("ouvert") : fmtHz (f)) + "  24 dB/oct";
            }
            else
            {
                t = fmtHz (fPoint (ie)) + "  " + fmtDb (valeur (a, idVq (voix, ie - 1, "gain"))) + "  Q " + juce::String (valeur (a, idVq (voix, ie - 1, "q")), 1);
            }
            texte (g, t, z.getRight() - 6, z.getY() + 10, 10.0f, colours::text, juce::Justification::centredRight);
        }
    }
    int proche (juce::Point<float> p) const
    {
        const Echelle e (zone(), 4);
        int best = -1;
        float bd = 22;
        for (int k = 0; k < 6; ++k)
        {
            const float nx = e.x (fPoint (k));
            float d = p.getDistanceFrom ({ nx, yPoint (k) });
            if ((k == 0 || k == 5) && std::abs (p.x - nx) < 7)
                d = std::min (d, std::abs (p.x - nx));
            if (d < bd)
            {
                bd = d;
                best = k;
            }
        }
        return best;
    }
    void ids (int k, juce::String& f, juce::String& gn) const
    {
        f = k == 0 ? idV (voix, "lc") : (k == 5 ? idV (voix, "hc") : idVq (voix, k - 1, "freq"));
        gn = k == 0 || k == 5 ? juce::String() : idVq (voix, k - 1, "gain");
    }
    void mouseMove (const juce::MouseEvent& ev) override { survol = proche (ev.position); }
    void mouseExit (const juce::MouseEvent&) override { survol = -1; }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        if (ev.position.y < 24 && ev.position.x > getWidth() - 90)
        {
            surFermer();
            return;
        }
        glisse = proche (ev.position);
        if (glisse < 0)
            return;
        juce::String f, gn;
        ids (glisse, f, gn);
        geste (a, f, true);
        if (gn.isNotEmpty())
            geste (a, gn, true);
        virt = { Echelle (zone(), 4).x (fPoint (glisse)), yPoint (glisse) };
        dernier = ev.position;
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse < 0)
            return;
        virt += (ev.position - dernier) * (ev.mods.isShiftDown() ? 0.2f : 1.0f);
        dernier = ev.position;
        const double f = Echelle (zone(), 4).f (virt.x);
        juce::String fi, gn;
        ids (glisse, fi, gn);
        if (glisse == 0)
            regler (a, fi, (float) std::round (juce::jlimit (20.0, valeur (a, idV (voix, "hc")) / 1.25, f)));
        else if (glisse == 5)
            regler (a, fi, (float) std::round (juce::jlimit (valeur (a, idV (voix, "lc")) * 1.25, 20000.0, f)));
        else
        {
            const auto z = zone();
            regler (a, fi, (float) std::round (f));
            regler (a, gn, std::round (juce::jlimit (-18.0f, 18.0f, (z.getY() + z.getHeight() / 2 - virt.y) / (z.getHeight() / 2 - 10) * 18) * 2) / 2);
        }
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse >= 0)
        {
            juce::String f, gn;
            ids (glisse, f, gn);
            geste (a, f, false);
            if (gn.isNotEmpty())
                geste (a, gn, false);
        }
        glisse = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const int k = proche (ev.position);
        if (k == 0)
            reglerGeste (a, idV (voix, "lc"), 20);
        else if (k == 5)
            reglerGeste (a, idV (voix, "hc"), 20000);
        else if (k > 0)
        {
            parDefaut (a, idVq (voix, k - 1, "gain"));
            parDefaut (a, idVq (voix, k - 1, "q"));
        }
    }
    void mouseWheelMove (const juce::MouseEvent& ev, const juce::MouseWheelDetails& w) override
    {
        const int k = proche (ev.position);
        if (k < 1 || k > 4 || w.deltaY == 0)
            return;
        const juce::String id = idVq (voix, k - 1, "q");
        reglerGeste (a, id, juce::jlimit (0.3f, 8.0f, valeur (a, id) * (w.deltaY > 0 ? 1.12f : 1 / 1.12f)));
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    std::function<void()> surFermer;
    int survol = -1, glisse = -1;
    juce::Point<float> virt, dernier;
    Spectre spectre;
};

// Vignette : la courbe complete de la voix en petit ; un clic ouvre l'EQ.
class Vignette : public Ecran
{
public:
    Vignette (PluginProcessor& p, int v) : proc (p), a (p.apvts), voix (v)
    {
        setTooltip ("Filtre et EQ de la voix : la courbe complète. Clique pour ouvrir l'égaliseur."_u);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const float top = z.getY() + 4, bas = z.getBottom() - 4;
        auto yDb = [&] (double db) { return juce::jlimit (top, bas, top + (float) (18 - db) / 48 * (bas - top)); };
        g.setColour (colours::text.withAlpha (0.1f));
        g.drawHorizontalLine ((int) yDb (0), z.getX(), z.getRight());
        const Echelle e (z, 4);
        const double fs = proc.frequence.load();
        juce::Path p;
        for (float x = z.getX() + 4; x <= z.getRight() - 4; x += 2)
        {
            const float y = yDb (reponseVoix (a, voix, e.f (x), fs));
            if (x == z.getX() + 4)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        const auto col = coulVoix (voix);
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (1.5f));
        p.lineTo (z.getRight() - 4, bas);
        p.lineTo (z.getX() + 4, bas);
        p.closeSubPath();
        g.setColour (col.withAlpha (isMouseOver() ? 0.16f : 0.08f));
        g.fillPath (p);
        texte (g, ouvert ? "EQ  -" : "EQ  +", z.getRight() - 5, z.getY() + 8, 8.0f, isMouseOver() ? colours::text : colours::dim,
               juce::Justification::centredRight, true);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains (e.getPosition()) && surClic)
            surClic();
    }
    bool ouvert = false;
    std::function<void()> surClic;

private:
    PluginProcessor& proc;
    Apvts& a;
    int voix;
};

// Une tranche : pastille, bouton VOIX A, nom de l'intervalle ; Degre, Formant, Humain, Pan ; fader Volume ; vignette EQ.
class TrancheVoix : public juce::Component, private juce::Timer
{
public:
    TrancheVoix (PluginProcessor& p, int v) : a (p.apvts), voix (v), vignette (p, v)
    {
        on.bouton.setButtonText ("Voix " + juce::String (lettres[v]));
        on.lier (a, idV (v, "on"));
        degre.lier (a, idV (v, "degre"));
        formant.lier (a, idV (v, "formant"));
        humain.lier (a, idV (v, "humain"));
        pan.lier (a, idV (v, "pan"));
        volume.lier (a, idV (v, "volume"));
        addAndMakeVisible (on.bouton);
        for (auto* q : { &degre, &formant, &humain, &pan })
            addAndMakeVisible (q->knob);
        addAndMakeVisible (volume);
        addAndMakeVisible (vignette);
        startTimerHz (6);
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (colours::background.withAlpha (0.35f));
        g.fillRoundedRectangle (r, m::corner);
        g.setColour (colours::line);
        g.drawRoundedRectangle (r, m::corner, 1.0f);
        g.setColour (coulVoix (voix));
        g.fillEllipse (10, 10 + m::row / 2.0f - 4, 8, 8);
        texte (g, PluginProcessor::nomDegre ((int) valeur (a, idV (voix, "degre")), false), (float) on.bouton.getRight() + 10, 10 + m::row / 2.0f, 12.0f,
               colours::dim);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10);
        auto t = r.removeFromTop (m::row);
        t.removeFromLeft (16);
        on.bouton.setBounds (t.removeFromLeft (76));
        r.removeFromTop (6);
        vignette.setBounds (r.removeFromBottom (42));
        r.removeFromBottom (8);
        volume.setBounds (r.removeFromRight (56));
        const int w = r.getWidth() / 2, h = r.getHeight() / 2;
        degre.knob.setBounds (r.getX(), r.getY(), w, h);
        formant.knob.setBounds (r.getX() + w, r.getY(), w, h);
        humain.knob.setBounds (r.getX(), r.getY() + h, w, h);
        pan.knob.setBounds (r.getX() + w, r.getY() + h, w, h);
    }
    void timerCallback() override
    {
        const float al = actif (a, idV (voix, "on")) ? 1.0f : 0.4f;
        for (auto* q : { &degre, &formant, &humain, &pan })
            q->knob.setAlpha (al);
        volume.setAlpha (al);
        vignette.setAlpha (al);
        repaint (0, 0, getWidth(), 10 + m::row + 4);
    }
    Vignette& vign() { return vignette; }

private:
    Apvts& a;
    int voix;
    Bascule on { "Voix", "Allumer ou éteindre cette voix d'harmonie."_u };
    Potard degre { "Degré"_u, "Intervalle en degrés de la gamme, de deux octaves en dessous à deux octaves au-dessus. +2 = tierce, +4 = quinte, -7 = octave en dessous."_u };
    Potard formant { "Formant", "Timbre de cette voix sans changer sa note : négatif = plus grave et sombre, positif = plus clair."_u, " dt" };
    Potard humain { "Humain", "Léger décalage de temps et de justesse : sonne comme un vrai choriste."_u, " %" };
    Potard pan { "Pan", "Place gauche / droite (aussi à la souris sur le placement, au-dessus). -1 = gauche, +1 = droite."_u };
    Fader volume { "Volume", "Volume de cette voix (aussi à la souris sur le placement : en haut = plus fort)."_u, " dB" };
    Vignette vignette;
};

// Placement : une tete par voix (x = pan, y = volume), la lead au centre.
class EcranScene : public Ecran
{
public:
    explicit EcranScene (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        setTooltip ("Placement : chaque tête est une voix. Glisser de gauche à droite = sa place dans la stéréo ; de haut en bas = son volume (en haut = plus fort). Maj = fin, double-clic = place et volume par défaut. La lead (orange) reste au centre."_u);
    }
    struct Geo
    {
        juce::Rectangle<float> z;
        float x (double p) const { return z.getCentreX() + (float) p * (z.getWidth() / 2 - 34); }
        float y (double v) const { return z.getY() + 22 + (float) (6 - v) / 42 * (z.getHeight() - 48); }
        double p (float px) const { return juce::jlimit (-1.0, 1.0, (double) (px - z.getCentreX()) / (z.getWidth() / 2 - 34)); }
        double v (float py) const { return juce::jlimit (-36.0, 6.0, 6 - (double) (py - z.getY() - 22) / (z.getHeight() - 48) * 42); }
    };
    Geo geo() const { return { getLocalBounds().toFloat().reduced (1) }; }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const auto S = geo();
        for (int v : { 0, -12, -24 })
        {
            g.setColour (colours::text.withAlpha (0.06f));
            g.drawHorizontalLine ((int) S.y (v), S.x (-1), S.x (1));
            texte (g, juce::String (v) + " dB", z.getX() + 6, S.y (v), 9.0f, colours::dim);
        }
        g.setColour (colours::text.withAlpha (0.12f));
        g.drawVerticalLine ((int) z.getCentreX(), z.getY() + 8, z.getBottom() - 20);
        for (double p : { -1.0, -0.5, 0.5, 1.0 })
        {
            g.setColour (colours::text.withAlpha (0.05f));
            g.drawVerticalLine ((int) S.x (p), z.getY() + 8, z.getBottom() - 20);
        }
        texte (g, "G", S.x (-1), z.getBottom() - 10, 9.0f, colours::dim, juce::Justification::centred, true);
        texte (g, "D", S.x (1), z.getBottom() - 10, 9.0f, colours::dim, juce::Justification::centred, true);
        texte (g, "CENTRE", z.getCentreX(), z.getBottom() - 10, 9.0f, colours::dim, juce::Justification::centred, true);
        const bool lead = ! actif (a, "harm_seules");
        juce::Path tri;
        tri.addTriangle (z.getCentreX() - 6, z.getY() + 4, z.getCentreX() + 6, z.getY() + 4, z.getCentreX(), z.getY() + 12);
        g.setColour (lead ? colours::accent : colours::line);
        g.fillPath (tri);
        texte (g, lead ? "LEAD" : u8 ("LEAD COUPÉE"), z.getCentreX() + 10, z.getY() + 8, 8.0f, lead ? colours::accent : colours::dim,
               juce::Justification::centredLeft, true);
        const bool module = actif (a, "harm_on");
        for (int v = 0; v < 4; ++v)
        {
            const float pn = valeur (a, idV (v, "pan")), vol = valeur (a, idV (v, "volume"));
            const float x = S.x (pn), y = S.y (vol) - 8;
            const auto col = coulVoix (v);
            const bool on = module && actif (a, idV (v, "on")), act = survol == v || glisse == v;
            float niv = 0;
            if (on)
                niv = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (proc.mesVoix[(size_t) v].load() + 1e-6f) + 40) / 40);
            if (niv > 0.02f)
            {
                const float rr = 14 + 16 * niv;
                g.setColour (col.withAlpha (0.12f + 0.2f * niv));
                g.fillEllipse (x - rr, y + 6 - rr, 2 * rr, 2 * rr);
            }
            dessinerTete (g, { x, y }, act ? 7.5f : 6.5f, col, on, on ? 1.0f : 0.45f);
            texte (g, juce::String (lettres[v]) + "  " + PluginProcessor::nomDegre ((int) valeur (a, idV (v, "degre")), true), x, y + 32, 9.0f,
                   on ? colours::text : colours::dim, juce::Justification::centred);
            if (act)
                texte (g, (std::abs (pn) < 0.02f ? juce::String ("C") : juce::String (pn < 0 ? "G " : "D ") + juce::String (juce::roundToInt (std::abs (pn) * 100)))
                              + "  " + fmtDb (vol),
                       x, y - 18, 10.0f, colours::text, juce::Justification::centred);
        }
        if (! module)
            texte (g, u8 ("module éteint"), z.getRight() - 6, z.getY() + 10, 10.0f, colours::dim, juce::Justification::centredRight);
    }
    int proche (juce::Point<float> p) const
    {
        const auto S = geo();
        int best = -1;
        float bd = 22;
        for (int v = 0; v < 4; ++v)
            if (const float d = p.getDistanceFrom ({ S.x (valeur (a, idV (v, "pan"))), S.y (valeur (a, idV (v, "volume"))) + 2 }); d < bd)
            {
                bd = d;
                best = v;
            }
        return best;
    }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        survol = proche (ev.position);
        setMouseCursor (survol >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (glisse < 0)
            survol = -1;
    }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        glisse = proche (ev.position);
        if (glisse < 0)
            return;
        geste (a, idV (glisse, "pan"), true);
        geste (a, idV (glisse, "volume"), true);
        const auto S = geo();
        virt = { S.x (valeur (a, idV (glisse, "pan"))), S.y (valeur (a, idV (glisse, "volume"))) };
        dernier = ev.position;
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse < 0)
            return;
        virt += (ev.position - dernier) * (ev.mods.isShiftDown() ? 0.2f : 1.0f);
        dernier = ev.position;
        const auto S = geo();
        regler (a, idV (glisse, "pan"), (float) (std::round (S.p (virt.x) * 100) / 100));
        regler (a, idV (glisse, "volume"), (float) (std::round (S.v (virt.y) * 2) / 2));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse >= 0)
        {
            geste (a, idV (glisse, "pan"), false);
            geste (a, idV (glisse, "volume"), false);
        }
        glisse = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        if (const int v = proche (ev.position); v >= 0)
        {
            parDefaut (a, idV (v, "pan"));
            parDefaut (a, idV (v, "volume"));
        }
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    int survol = -1, glisse = -1;
    juce::Point<float> virt, dernier;
};

class PageHarmonies : public Page
{
public:
    explicit PageHarmonies (PluginProcessor& p)
        : Page (p), scene (p), eqVoix (p, [this] { ouvrir (-1); }), t0 (p, 0), t1 (p, 1), t2 (p, 2), t3 (p, 3)
    {
        ajouter (scene);
        addChildComponent (eqVoix);
        ajouter (seules.bouton);
        seules.lier (a, "harm_seules");
        int v = 0;
        for (auto* t : { &t0, &t1, &t2, &t3 })
        {
            ajouter (*t);
            t->vign().surClic = [this, v] { ouvrir (ouverte == v ? -1 : v); };
            ++v;
        }
    }
    void ouvrir (int v)
    {
        ouverte = v;
        int k = 0;
        for (auto* t : { &t0, &t1, &t2, &t3 })
        {
            t->vign().ouvert = k == v;
            t->vign().repaint();
            ++k;
        }
        if (v >= 0)
            eqVoix.voix = v;
        eqVoix.setVisible (v >= 0);
        scene.setVisible (v < 0);
    }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        cadres.push_back ({ r, "Harmonies" });
        auto in = r.reduced (m::gap);
        auto tete = in.removeFromTop (m::row);
        seules.bouton.setBounds (tete.removeFromRight (160));
        in.removeFromTop (8);
        auto bas = in.removeFromBottom (std::min (290, in.getHeight() / 2 + 60));
        in.removeFromBottom (m::gap);
        scene.setBounds (in);
        eqVoix.setBounds (in);
        const int w = (bas.getWidth() - 3 * 10) / 4;
        for (auto* t : { &t0, &t1, &t2, &t3 })
        {
            t->setBounds (bas.removeFromLeft (w));
            bas.removeFromLeft (10);
        }
    }

private:
    EcranScene scene;
    EcranEqVoix eqVoix;
    TrancheVoix t0, t1, t2, t3;
    int ouverte = -1;
    Bascule seules { "Harmonies seules", "Harmonies seules : la lead se tait (et son envoi en réverbe), on n'entend que les voix d'harmonie. Pour les écouter ou les exporter."_u };
};

//==============================================================================
// REVERBE : la bande Focus eclairee (courbe des filtres 12 dB/oct) avec ses deux poignees, et derriere la queue
// comme une brume de particules qui monte de la bande : elle s'allume avec le niveau de la reverbe.
class EcranReverbe : public Ecran
{
public:
    explicit EcranReverbe (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        setTooltip ("Focus : seule la bande éclairée alimente la réverbe. Poignées = coupe-bas / coupe-haut (glisser, Maj = fin, double-clic = défaut). Glisser dans la bande : la déplacer entière."_u);
    }
    juce::Rectangle<float> zoneR() const
    {
        const auto z = getLocalBounds().toFloat().reduced (1);
        return { z.getX() + 10, z.getY() + 24, z.getWidth() - 20, z.getHeight() - 40 };
    }
    static float rvX (juce::Rectangle<float> z, double f) { return z.getX() + (float) (std::log (juce::jlimit (20.0, 20000.0, f) / 20) / std::log (1000.0)) * z.getWidth(); }
    static double rvF (juce::Rectangle<float> z, float x) { return 20 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) (x - z.getX()) / std::max (1.0f, z.getWidth()))); }
    static float rvY (juce::Rectangle<float> z, double db) { return z.getY() + (float) (6 - juce::jlimit (-42.0, 6.0, db)) / 48 * z.getHeight(); }
    static double reponse (double f, double lo, double hi)
    {
        const double h = 1 / std::sqrt (1 + std::pow (lo / f, 4)), l = 1 / std::sqrt (1 + std::pow (f / hi, 4));
        return 20 * std::log10 (std::max (1e-6, h * l));
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> zz, double t) override
    {
        fondEcran (g, zz);
        const auto z = zoneR();
        const double dt = juce::jlimit (0.0, 0.2, t - tPrec);
        tPrec = t;
        const float decay = valeur (a, "rv_decay"), taille = valeur (a, "rv_taille") / 100, larg = valeur (a, "rv_largeur") / 100;
        const double lo = valeur (a, "rv_focusbas"), hi = valeur (a, "rv_focushaut");
        avancer (dt, decay, taille, lo, hi);
        g.setGradientFill (juce::ColourGradient (colours::accent.withAlpha (0.0f), 0, zz.getY(), colours::accent.withAlpha (0.07f), 0, zz.getBottom(), false));
        g.fillRect (zz);
        for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
        {
            const float x = rvX (z, f);
            g.setColour (colours::text.withAlpha (0.06f));
            g.drawVerticalLine ((int) x, z.getY(), z.getBottom());
            texte (g, f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), x, z.getBottom() + 8, 9.0f, colours::dim, juce::Justification::centred);
        }
        for (int d : { 0, -12, -24, -36 })
        {
            g.setColour (colours::text.withAlpha (d ? 0.05f : 0.12f));
            g.drawHorizontalLine ((int) rvY (z, d), z.getX(), z.getRight());
        }
        // brume
        {
            juce::Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (z.toNearestInt());
            const float base = (18 + 52 * taille) * (z.getHeight() / 260), eclat = 0.05f + 0.55f * niveau, wid = juce::jlimit (0.0f, 1.5f, larg);
            const auto cb = colours::accent.interpolatedWith (colours::text, 0.4f); // orange eclairci
            for (auto& p : parts)
            {
                if (! p.vivant)
                    continue;
                const float u = p.age / p.vie, env = std::sin (juce::MathConstants<float>::pi * juce::jlimit (0.0f, 1.0f, u));
                const float al = juce::jlimit (0.0f, 1.0f, env * eclat * p.eclat * 0.55f);
                if (al < 0.004f)
                    continue;
                const float r = base * p.r * (1 + 0.9f * u) * (0.75f + 0.25f * wid);
                const float px = z.getX() + p.x * z.getWidth(), py = z.getBottom() - p.y * z.getHeight();
                juce::ColourGradient gr (cb.withAlpha (al), px, py, cb.withAlpha (0.0f), px + r, py, true);
                gr.addColour (0.35, cb.withAlpha (al * 0.55f));
                gr.addColour (0.7, cb.withAlpha (al * 0.12f));
                g.setGradientFill (gr);
                g.fillEllipse (px - r, py - r, 2 * r, 2 * r);
            }
        }
        // bande Focus
        const float xl = rvX (z, lo), xh = rvX (z, hi);
        g.setColour (colours::background.withAlpha (0.5f));
        g.fillRect (z.getX(), z.getY(), std::max (0.0f, xl - z.getX()), z.getHeight());
        g.fillRect (xh, z.getY(), std::max (0.0f, z.getRight() - xh), z.getHeight());
        juce::Path c;
        for (float x = z.getX(); x <= z.getRight() + 0.5f; x += 2)
        {
            const float y = rvY (z, reponse (rvF (z, x), lo, hi));
            if (x == z.getX())
                c.startNewSubPath (x, y);
            else
                c.lineTo (x, y);
        }
        const auto coul = colours::accent;
        for (int k = 3; k >= 1; --k) // lueur
        {
            g.setColour (coul.withAlpha ((0.05f + 0.06f * niveau) * (4 - k) / 3));
            g.strokePath (c, juce::PathStrokeType (2.0f + 2.5f * k));
        }
        g.setColour (coul);
        g.strokePath (c, juce::PathStrokeType (2.0f));
        juce::Path rem (c);
        rem.lineTo (z.getRight(), z.getBottom());
        rem.lineTo (z.getX(), z.getBottom());
        rem.closeSubPath();
        g.setGradientFill (juce::ColourGradient (coul.withAlpha (0.10f + 0.22f * niveau), 0, rvY (z, 0), coul.withAlpha (0.015f), 0, z.getBottom(), false));
        g.fillPath (rem);
        for (int h = 0; h < 2; ++h)
        {
            const float x = h ? xh : xl, y = rvY (z, -3);
            const bool act = survol == h || survol == 2 || glisse == h || glisse == 2;
            const float r = act ? 7.0f : 6.0f;
            pointilles (g, { x, z.getY(), x, z.getBottom() }, coul.withAlpha (act ? 0.5f : 0.22f), 1.0f);
            g.setColour (colours::background);
            g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
            g.setColour (act ? colours::text : coul);
            g.drawEllipse (x - r, y - r, 2 * r, 2 * r, 2.0f);
            const juce::String txt = (h ? "HIGH " : "LOW ") + fmtHz (h ? hi : lo);
            const float lt = juce::GlyphArrangement::getStringWidth (body (10.0f), txt);
            bool gauche = ! h;
            if (h && x + 10 + lt > z.getRight() - 4)
                gauche = true;
            if (! h && x - 10 - lt < z.getX() + 4)
                gauche = false;
            texte (g, txt, gauche ? x - 10 : x + 10, y + (h ? -18.0f : 18.0f), 10.0f, act ? colours::text : colours::text.withAlpha (0.75f),
                   gauche ? juce::Justification::centredRight : juce::Justification::centredLeft);
        }
        const juce::String dec = decay < 1 ? juce::String (juce::roundToInt (decay * 1000)) + " ms" : juce::String (decay, 2) + " s";
        texte (g, "DECAY " + dec + "  //  SIZE " + juce::String (juce::roundToInt (taille * 100)) + " %  //  PRE "
                      + juce::String (juce::roundToInt (valeur (a, "rv_predelai"))) + " ms",
               z.getX(), zz.getY() + 12, 10.0f, colours::text.withAlpha (0.8f));
        texte (g, actif (a, "rv_on") ? "MODERN" : u8 ("ÉTEINTE"), z.getRight(), zz.getY() + 12, 9.0f, colours::dim, juce::Justification::centredRight, true);
    }

    int touche (juce::Point<float> p) const
    {
        const auto z = zoneR();
        const float xl = rvX (z, valeur (a, "rv_focusbas")), xh = rvX (z, valeur (a, "rv_focushaut")), yh = rvY (z, -3);
        const float dl = p.getDistanceFrom ({ xl, yh }), dh = p.getDistanceFrom ({ xh, yh });
        if (dl < 16 || dh < 16)
            return dl <= dh ? 0 : 1;
        if (p.y >= z.getY() && p.y <= z.getBottom())
        {
            if (std::abs (p.x - xl) < 7)
                return 0;
            if (std::abs (p.x - xh) < 7)
                return 1;
            if (p.x > xl && p.x < xh)
                return 2;
        }
        return -1;
    }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        survol = touche (ev.position);
        setMouseCursor (survol == 2 ? juce::MouseCursor::DraggingHandCursor
                                    : (survol >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor));
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (glisse < 0)
            survol = -1;
    }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        glisse = touche (ev.position);
        if (glisse < 0)
            return;
        geste (a, "rv_focusbas", true);
        geste (a, "rv_focushaut", true);
        lo0 = valeur (a, "rv_focusbas");
        hi0 = valeur (a, "rv_focushaut");
        dx = 0;
        dernier = ev.position.x;
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse < 0)
            return;
        dx += (ev.position.x - dernier) * (ev.mods.isShiftDown() ? 0.2f : 1.0f);
        dernier = ev.position.x;
        const auto z = zoneR();
        const double lo = valeur (a, "rv_focusbas"), hi = valeur (a, "rv_focushaut");
        if (glisse == 0)
            regler (a, "rv_focusbas", (float) juce::jlimit (20.0, std::min (2000.0, hi / 1.25), rvF (z, rvX (z, lo0) + dx)));
        else if (glisse == 1)
            regler (a, "rv_focushaut", (float) std::round (juce::jlimit (std::max (1000.0, lo * 1.25), 20000.0, rvF (z, rvX (z, hi0) + dx))));
        else
        {
            double k = std::pow (1000.0, dx / std::max (1.0f, z.getWidth()));
            k = juce::jlimit (std::max (20 / lo0, 1000 / hi0), std::min (2000 / lo0, 20000 / hi0), k);
            regler (a, "rv_focusbas", (float) (lo0 * k));
            regler (a, "rv_focushaut", (float) std::round (hi0 * k));
        }
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse >= 0)
        {
            geste (a, "rv_focusbas", false);
            geste (a, "rv_focushaut", false);
        }
        glisse = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const int h = touche (ev.position);
        if (h == 0 || h == 2)
            parDefaut (a, "rv_focusbas");
        if (h == 1 || h == 2)
            parDefaut (a, "rv_focushaut");
    }

private:
    struct Part
    {
        bool vivant = false;
        float x = 0, y = 0, vie = 1, vy = 0, vx = 0, r = 1, eclat = 1, age = 0;
    };
    float rnd()
    {
        graine = (uint32_t) (((uint64_t) graine * 16807u) % 2147483647u);
        return graine / 2147483647.0f;
    }
    void naitre (Part& p, float decay, float taille, double lo, double hi, bool init)
    {
        const float l = (float) (std::log (lo / 20) / std::log (1000.0)), h = (float) (std::log (hi / 20) / std::log (1000.0)), c = 0.5f * (rnd() + rnd());
        const float dN = std::log (decay / 0.2f) / std::log (100.0f);
        p.x = juce::jlimit (0.0f, 1.0f, l + (h - l) * c);
        p.y = rnd() * 0.08f;
        p.vie = (1.4f + 5.5f * dN) * (0.7f + 0.6f * rnd());
        p.vy = (0.25f + 0.7f * dN) / p.vie * (0.6f + 0.8f * rnd());
        p.vx = (rnd() * 2 - 1) * (0.008f + 0.035f * taille);
        p.r = 0.6f + 0.7f * rnd();
        p.eclat = 0.6f + 0.8f * rnd();
        p.age = init ? rnd() * p.vie : 0;
        if (init)
            p.y += p.vy * p.age;
        p.vivant = true;
    }
    void avancer (double dt, float decay, float taille, double lo, double hi)
    {
        if (! init)
        {
            for (auto& p : parts)
                naitre (p, decay, taille, lo, hi, true);
            init = true;
        }
        const float wet = actif (a, "rv_on") ? proc.mesReverbe.load() : 0.0f;
        const float cible = juce::jlimit (0.0f, 1.0f, (20 * std::log10 (wet + 1e-7f) + 60) / 54);
        const float k = (float) (cible > niveau ? 1 - std::exp (-dt / 0.12) : 1 - std::exp (-dt / 0.9));
        niveau += (cible - niveau) * k;
        for (auto& p : parts)
        {
            if (! p.vivant)
                continue;
            p.age += (float) dt;
            p.x += p.vx * (float) dt;
            p.y += p.vy * (float) dt;
            p.vx += (rnd() * 2 - 1) * 0.004f * (float) dt;
            if (p.age >= p.vie || p.x < -0.05f || p.x > 1.05f)
                p.vivant = false;
        }
        for (auto& p : parts)
            if (! p.vivant)
                naitre (p, decay, taille, lo, hi, false);
    }

    PluginProcessor& proc;
    Apvts& a;
    std::array<Part, 110> parts {};
    uint32_t graine = 0x5EED;
    bool init = false;
    float niveau = 0;
    double tPrec = 0, lo0 = 150, hi0 = 12000;
    int survol = -1, glisse = -1;
    float dx = 0, dernier = 0;
};

class PageReverbe : public Page
{
public:
    explicit PageReverbe (PluginProcessor& p) : Page (p), ecran (p)
    {
        ajouter (ecran);
        const char* ids[] = { "rv_decay", "rv_taille", "rv_predelai", "rv_diffusion", "rv_premieres", "rv_amorti", "rv_graves", "rv_profondeur", "rv_vitmod",
                              "rv_largeur", "rv_retour" };
        int i = 0;
        for (auto* q : tous())
        {
            ajouter (q->knob);
            q->lier (a, ids[i++]);
        }
        envois[0] = std::make_unique<Fader> ("Lead", "Envoi de la lead (et de ses copies du doubleur) dans la réverbe."_u, " %");
        envois[0]->lier (a, "rv_lead");
        for (int v = 0; v < 4; ++v)
        {
            envois[(size_t) v + 1] = std::make_unique<Fader> ("Voix " + juce::String (lettres[v]),
                                                              "Envoi de la voix d'harmonie "_u + lettres[v] + u8 (" dans la réverbe (après son volume)."), " %");
            envois[(size_t) v + 1]->lier (a, idV (v, "envoi"));
            envois[(size_t) v + 1]->couleurLibelle = coulVoix (v);
        }
        for (auto& f : envois)
            ajouter (*f);
    }
    std::vector<Potard*> tous() { return { &decay, &taille, &predelai, &diffusion, &premieres, &amorti, &graves, &profondeur, &vitmod, &largeur, &retour }; }
    void suivre() override
    {
        for (int v = 0; v < 4; ++v)
            envois[(size_t) v + 1]->setAlpha (actif (a, idV (v, "on")) && actif (a, "harm_on") ? 1.0f : 0.45f);
    }
    void resized() override
    {
        cadres.clear();
        sections.clear();
        auto r = getLocalBounds();
        cadres.push_back ({ r, u8 ("Réverbe") });
        auto in = r.reduced (m::gap).withTrimmedTop (m::row + 4);
        auto bas = in.removeFromBottom (m::knobHeight + 16);
        in.removeFromBottom (m::gap);
        auto env = in.removeFromRight (5 * 60 + 4 * 6);
        in.removeFromRight (m::gap);
        ecran.setBounds (in);
        zoneEnvois = env;
        env.removeFromTop (18);
        for (auto& f : envois)
        {
            f->setBounds (env.removeFromLeft (60));
            env.removeFromLeft (6);
        }
        const int kw = std::min (m::knobWidth, (bas.getWidth() - 3 * 18) / 11);
        auto groupe = [&] (const char* nom, std::initializer_list<Potard*> ps) {
            auto s = bas.removeFromLeft (kw * (int) ps.size());
            sections.push_back ({ s, u8 (nom) });
            auto k = s.withTrimmedTop (16);
            for (auto* p : ps)
                p->knob.setBounds (k.removeFromLeft (kw).withHeight (m::knobHeight));
            bas.removeFromLeft (18);
        };
        groupe ("Espace", { &decay, &taille, &predelai, &diffusion, &premieres });
        groupe ("Tonalité", { &amorti, &graves });
        groupe ("Mouvement", { &profondeur, &vitmod, &largeur });
        groupe ("Sortie", { &retour });
    }
    void dessinerPlus (juce::Graphics& g) override
    {
        texte (g, "hall de CCB Reverb", (float) getWidth() - m::gap, m::gap + m::row / 2.0f, 11.0f, colours::dim, juce::Justification::centredRight);
        for (auto& [s, nom] : sections)
            texte (g, nom, (float) s.getX() + 6, (float) s.getY() + 6, 9.0f, colours::dim, juce::Justification::centredLeft, true);
        texte (g, "Envois", (float) zoneEnvois.getX(), (float) zoneEnvois.getY() + 6, 9.0f, colours::dim, juce::Justification::centredLeft, true);
    }

private:
    EcranReverbe ecran;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> sections;
    juce::Rectangle<int> zoneEnvois;
    std::array<std::unique_ptr<Fader>, 5> envois;
    Potard decay { "Decay", "Temps de réverbération (RT60) : 0,2 à 20 s."_u, " s" };
    Potard taille { "Size", "Taille de la salle."_u, " %" };
    Potard predelai { "Pré-délai"_u, "Silence avant la réverbe : garde l'attaque de la voix nette."_u, " ms" };
    Potard diffusion { "Diffusion", "Densité de l'attaque : bas = échos distincts, haut = brume immédiate."_u, " %" };
    Potard premieres { "ER Level", "Niveau des premières réflexions de la salle."_u, " dB" };
    Potard amorti { "Damping", "Au-dessus de cette fréquence, les aigus de la queue s'éteignent plus vite."_u, " Hz" };
    Potard graves { "Bass Mult", "Multiplie le decay dans le grave : 0,5x = grave court et propre, 2x = grave qui gronde."_u, "x" };
    Potard profondeur { "Depth", "Profondeur de modulation : la queue chorusse doucement."_u, " %" };
    Potard vitmod { "Rate", "Vitesse de la modulation."_u, " Hz" };
    Potard largeur { "Width", "Largeur : 0 = mono, 100 = naturel, 150 = élargie."_u, " %" };
    Potard retour { "Retour", "Niveau de retour de la réverbe. Le dosage par voix se fait avec les envois."_u, " dB" };
};
} // namespace vue
