// Pad de Derive : la surface de jeu de Derive (yoy), ajoutee a l'habillage commun a sa demande (docs/HABILLAGE.md,
// "Pad Derive"). Fond noir, une geometrie en traits fins par zone (fractales, tunnels, trames), une fractale qui
// tourne au centre, l'onde enroulee en orange. L'image subit ce que subit le son : Stutter la repete, Stretch
// l'etire, Crush la pixelise, Filtre la floute ou la detoure, Disto la sature, Delai la fait resonner en tunnel,
// les gates l'eteignent. Couleurs : celles de droz::ui seulement (fond, texte, orange).
// Traduction de plugins/derive/prototype/derive-visuel.js.
#pragma once

#include "ui.h"

#include <array>
#include <functional>

namespace droz::ui
{
class PadDerive : public Visual, public juce::SettableTooltipClient
{
public:
    static constexpr int maxZones = 16;
    static constexpr int tailleOnde = 1024;

    /** Geometrie du fond d'une zone. */
    enum class Motif { rayons, arcs, damier, anneaux, moire, cercles, tunnel, tapis, triangle, trame, scie, spirale };
    /** Ce que la zone fait a l'image. */
    enum class Effet { aucun, stutterMosaique, stutterBandes, stretchVertical, stretchHorizontal, filtre, disto, filtreDisto,
                       delai, crush, gate };

    struct Zone
    {
        juce::String nom;
        Motif motif = Motif::rayons;
        Effet effet = Effet::aucun;
        float angle = 90.0f; // degres, 90 = en haut, sens trigonometrique
        int rang = 0;        // place dans la chaine des effets de l'image (petit = applique d'abord)
    };

    /** Ce que le pad montre a cette image. Les reglages p[] dependent de l'effet :
        stutter : tranche (noires), hauteur (demi-tons), jeu (0..1), chute (0..1) ;
        stretch : pas (noires), grain (Hz) ; filtre : forme (-1..1), ferme (0..1), resonance ;
        disto : drive (dB), caractere (0..1) ; filtre + disto : coupure (Hz), drive (dB) ;
        delai : temps (ms), feedback ; crush : bits, frequence (Hz) ; gate : ouverture (0..1). */
    struct Etat
    {
        float x = 0.5f, y = 0.5f; // point, y vers le haut
        std::array<float, maxZones> k {};
        std::array<std::array<float, 4>, maxZones> p {};
        double noires = 0.0;
        bool onde = false;
        std::array<float, tailleOnde> echantillons {};
    };

    std::function<void (Etat&)> lire;                // appele a chaque image
    std::function<void (float, float)> surPoint;     // le point bouge (x, y), pendant un appui
    std::function<void()> surAppui, surLacher;       // debut et fin du geste
    std::function<void()> surDoubleClic;             // retour au centre

    explicit PadDerive (std::vector<Zone> z) : zones (std::move (z)) { setRepaintsOnMouseActivity (false); }

    /** Le reste de la fenetre peut suivre les gates : 1 = tout ouvert. */
    float ouvertureGlobale() const { return ouvert; }

    //==========================================================================
    void draw (juce::Graphics& g, juce::Rectangle<float> area, double secondes) override
    {
        temps = secondes;
        if (lire) lire (etat);
        const float echelle = (float) g.getInternalContext().getPhysicalPixelScaleFactor();
        // image de travail plafonnee a 640 px : au-dela, les effets coutent trop cher pour 30 images par seconde
        // (ecran Retina). Les reperes, noms et point sont dessines ensuite a la pleine resolution.
        const int S = juce::jlimit (8, 640, juce::roundToInt (juce::jmin (area.getWidth(), area.getHeight()) * juce::jmin (2.0f, echelle)));
        const float dpr = (float) S / juce::jmin (area.getWidth(), area.getHeight());
        preparer (S, dpr);

        // la scene : fond + matiere, puis les effets dans l'ordre de la chaine
        {
            juce::Graphics ga (A);
            ga.drawImageAt (fond, 0, 0);
            matiere (ga, (float) S, dpr);
        }
        for (const int i : ordreEffets)
            appliquer (i, (float) S, dpr);

        // gates : l'image s'eteint sur les pas fermes
        float noir = 0.0f;
        ouvert = 1.0f;
        for (int i = 0; i < (int) zones.size(); ++i)
            if (zones[(size_t) i].effet == Effet::gate)
            {
                const float k = etat.k[(size_t) i], o = etat.p[(size_t) i][0];
                noir = 1.0f - (1.0f - noir) * (1.0f - k * (1.0f - o) * 0.92f);
                ouvert = juce::jmin (ouvert, 1.0f - k * (1.0f - o));
            }

        const auto carre = carreDans (area);
        g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
        g.drawImage (A, carre);
        if (noir > 0.003f)
        {
            g.setColour (colours::background.withAlpha (noir));
            g.fillRect (carre);
        }
        reperes (g, carre);
    }

    //==========================================================================
    void mouseDown (const juce::MouseEvent& e) override { if (surAppui) surAppui(); point (e); }
    void mouseDrag (const juce::MouseEvent& e) override { point (e); }
    void mouseUp (const juce::MouseEvent&) override { if (surLacher) surLacher(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (surDoubleClic) surDoubleClic(); }
    void resized() override { S0 = 0; }

private:
    //==========================================================================
    juce::Rectangle<float> carreDans (juce::Rectangle<float> area) const
    {
        const float c = juce::jmin (area.getWidth(), area.getHeight());
        return area.withSizeKeepingCentre (c, c);
    }

    void point (const juce::MouseEvent& e)
    {
        const auto c = carreDans (getLocalBounds().toFloat());
        const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - c.getX()) / c.getWidth());
        const float y = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - c.getY()) / c.getHeight());
        if (surPoint) surPoint (x, y);
    }

    static juce::Colour trait (float a) { return colours::text.withAlpha (a); }

    void preparer (int S, float dpr)
    {
        if (S == S0) return;
        S0 = S;
        A = juce::Image (juce::Image::ARGB, S, S, true);
        B = juce::Image (juce::Image::ARGB, S, S, true);
        fond = peindreFond (S, dpr);
        for (auto& e : memoire) { e.pas = std::numeric_limits<int64_t>::min(); e.larg = 0; e.snap = {}; }
        ordreEffets.clear();
        for (int i = 0; i < (int) zones.size(); ++i)
            if (zones[(size_t) i].effet != Effet::aucun && zones[(size_t) i].effet != Effet::gate)
                ordreEffets.push_back (i);
        std::stable_sort (ordreEffets.begin(), ordreEffets.end(),
                          [this] (int a, int b) { return zones[(size_t) a].rang < zones[(size_t) b].rang; });
    }

    /** La sortie devient la source de l'etape suivante. */
    void tour() { std::swap (A, B); }

    //==========================================================================
    // Le fond : noir, chaque zone sa geometrie en traits fins.
    static void arc (juce::Path& p, float cx, float cy, float r, float a0, float a1, bool continuer = false)
    {
        const int n = juce::jmax (4, (int) (std::abs (a1 - a0) * 40.0f));
        for (int j = 0; j <= n; ++j)
        {
            const float b = a0 + (a1 - a0) * (float) j / (float) n;
            const float x = cx + std::cos (b) * r, y = cy + std::sin (b) * r;
            if (j == 0 && ! continuer) p.startNewSubPath (x, y);
            else p.lineTo (x, y);
        }
    }

    juce::Image peindreFond (int Si, float dpr) const
    {
        juce::Image img (juce::Image::ARGB, Si, Si, true);
        juce::Graphics g (img);
        const float S = (float) Si, C = S / 2, n = (float) zones.size(), larg = juce::MathConstants<float>::twoPi / n;
        g.fillAll (colours::background);
        const float lw = juce::jmax (1.0f, dpr);
        for (int i = 0; i < (int) zones.size(); ++i)
        {
            const auto& z = zones[(size_t) i];
            const float a = -z.angle * juce::MathConstants<float>::pi / 180.0f;
            juce::Graphics::ScopedSaveState st (g);
            juce::Path part;
            part.startNewSubPath (C, C);
            arc (part, C, C, S, a - larg / 2, a + larg / 2, true);
            part.closeSubPath();
            g.reduceClipRegion (part);
            const float zx = C + std::cos (a) * S * 0.33f, zy = C + std::sin (a) * S * 0.33f;
            motif (g, z.motif, S, C, a, larg, zx, zy, lw);
        }
        // frontieres des zones, fines et coupantes
        g.setColour (trait (0.22f));
        for (int i = 0; i < (int) zones.size(); ++i)
        {
            const float a = -zones[(size_t) i].angle * juce::MathConstants<float>::pi / 180.0f + larg / 2;
            g.drawLine (C + std::cos (a) * S * 0.06f, C + std::sin (a) * S * 0.06f, C + std::cos (a) * S, C + std::sin (a) * S, lw);
        }
        // trou noir au centre, et le bord qui s'enfonce dans l'ombre
        const auto f = colours::background;
        juce::ColourGradient trou (f, C, C, f.withAlpha (0.0f), C + S * 0.22f, C, true);
        trou.addColour (0.45, f.withAlpha (0.96f));
        g.setGradientFill (trou);
        g.fillRect (0.0f, 0.0f, S, S);
        juce::ColourGradient bord (f.withAlpha (0.0f), C, C, f.withAlpha (0.85f), C + S * 0.75f, C, true);
        bord.addColour (0.6, f.withAlpha (0.0f));
        g.setGradientFill (bord);
        g.fillRect (0.0f, 0.0f, S, S);
        return img;
    }

    static void motif (juce::Graphics& g, Motif m, float S, float C, float a, float larg, float zx, float zy, float lw)
    {
        const auto ligne = trait (0.16f), plein = trait (0.07f);
        const juce::PathStrokeType st (lw);
        juce::Path p;
        switch (m)
        {
            case Motif::rayons: // rayons denses, etires vers l'exterieur
                for (int k = -40; k <= 40; ++k)
                {
                    const float b = a + (float) k * larg / 80.0f;
                    p.startNewSubPath (C + std::cos (b) * S * 0.08f, C + std::sin (b) * S * 0.08f);
                    p.lineTo (C + std::cos (b) * S, C + std::sin (b) * S);
                }
                break;
            case Motif::arcs: // arcs serres, de plus en plus proches : un grain qui monte
                for (float r = S * 0.08f, pas = S * 0.03f; r < S * 0.75f; r += pas, pas = juce::jmax (pas * 0.93f, S * 0.004f))
                    arc (p, C, C, r, a - larg, a + larg);
                break;
            case Motif::damier: // damier polaire
            {
                juce::Path q;
                for (int ri = 0; ri < 18; ++ri)
                    for (int ai = -8; ai < 8; ++ai)
                    {
                        if (((ri + ai) & 1) != 0) continue;
                        const float r0 = S * (0.08f + (float) ri * 0.04f), b0 = a + (float) ai * larg / 8.0f;
                        arc (q, C, C, r0, b0, b0 + larg / 8.0f);
                        arc (q, C, C, r0 + S * 0.04f, b0 + larg / 8.0f, b0, true);
                        q.closeSubPath();
                    }
                g.setColour (plein);
                g.fillPath (q);
                return;
            }
            case Motif::anneaux: // anneaux pleins reguliers, de plus en plus fins
            {
                juce::Path q;
                for (float r = S * 0.08f, pas = S * 0.05f; r < S * 0.75f; r += pas * 2, pas = juce::jmax (pas * 0.9f, S * 0.004f))
                {
                    arc (q, C, C, r, a - larg, a + larg);
                    arc (q, C, C, r + pas, a + larg, a - larg, true);
                    q.closeSubPath();
                }
                g.setColour (plein);
                g.fillPath (q);
                return;
            }
            case Motif::moire: // anneaux ondules qui se croisent
                for (float r0 = S * 0.1f; r0 < S * 0.75f; r0 += S * 0.022f)
                    for (int j = 0; j <= 180; ++j)
                    {
                        const float b = (float) j / 180.0f * juce::MathConstants<float>::twoPi;
                        const float r = r0 * (1.0f + 0.06f * std::sin (b * 7.0f + r0 / S * 40.0f));
                        const float x = C + std::cos (b) * r, y = C + std::sin (b) * r;
                        if (j == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
                    }
                break;
            case Motif::cercles: // cercles autour du coeur de la zone, qui se resserrent : une resonance
                for (float r = S * 0.25f; r > 1.0f; r *= 0.86f)
                    p.addEllipse (zx - r, zy - r, 2 * r, 2 * r);
                break;
            case Motif::tunnel: // tunnel de triangles tournants
            {
                float r = S * 0.3f;
                for (int k = 0; k < 26 && r > 1.0f; ++k, r *= 0.88f)
                    for (int j = 0; j <= 3; ++j)
                    {
                        const float b = a + (float) k * 0.21f + (float) j * juce::MathConstants<float>::twoPi / 3.0f;
                        const float x = zx + std::cos (b) * r, y = zy + std::sin (b) * r;
                        if (j == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
                    }
                break;
            }
            case Motif::tapis: // tapis de Sierpinski
            {
                const float t = S * 0.5f;
                g.setColour (ligne);
                g.drawRect (juce::Rectangle<float> (zx - t / 2, zy - t / 2, t, t), lw);
                g.setColour (plein);
                tapis (g, zx - t / 2, zy - t / 2, t, 4);
                return;
            }
            case Motif::triangle: // triangle de Sierpinski
            {
                const float r = S * 0.3f;
                auto pt = [&] (int k) { return juce::Point<float> (zx + std::cos (a + (float) k * juce::MathConstants<float>::twoPi / 3.0f) * r,
                                                                    zy + std::sin (a + (float) k * juce::MathConstants<float>::twoPi / 3.0f) * r); };
                triangle (p, pt (0), pt (1), pt (2), 5);
                break;
            }
            case Motif::trame: // des points de plus en plus gros vers le bord
            {
                g.setColour (plein);
                for (float y = 0; y < S; y += S / 64.0f)
                    for (float x = 0; x < S; x += S / 64.0f)
                    {
                        const float r = std::hypot (x - C, y - C) / S, t = juce::jmax (0.6f, r * 9.0f);
                        g.fillRect (x, y, t, t);
                    }
                return;
            }
            case Motif::scie: // dents de scie : des anneaux qui se brisent
                for (float r0 = S * 0.1f; r0 < S * 0.75f; r0 += S * 0.035f)
                    for (int j = 0; j <= 60; ++j)
                    {
                        const float b = a - larg + (float) j * larg * 2.0f / 60.0f;
                        const float r = r0 + ((float) (j % 4) - 1.5f) * S * 0.006f * (r0 / S * 6.0f);
                        const float x = C + std::cos (b) * r, y = C + std::sin (b) * r;
                        if (j == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
                    }
                break;
            case Motif::spirale: // spirale logarithmique, plusieurs bras
                for (int bras = 0; bras < 6; ++bras)
                    for (int j = 0; j < 400; ++j)
                    {
                        const float th = (float) j * 0.05f, r = S * 0.004f * std::exp (0.18f * th);
                        if (r > S * 0.3f) break;
                        const float b = th + (float) bras * juce::MathConstants<float>::pi / 3.0f;
                        const float x = zx + std::cos (b) * r, y = zy + std::sin (b) * r;
                        if (j == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
                    }
                break;
        }
        g.setColour (ligne);
        g.strokePath (p, st);
    }

    static void tapis (juce::Graphics& g, float x, float y, float t, int n)
    {
        if (n == 0 || t < 3.0f) return;
        const float u = t / 3.0f;
        g.fillRect (x + u, y + u, u, u);
        for (int p = 0; p < 3; ++p)
            for (int q = 0; q < 3; ++q)
                if (p != 1 || q != 1) tapis (g, x + (float) p * u, y + (float) q * u, u, n - 1);
    }

    static void triangle (juce::Path& p, juce::Point<float> a, juce::Point<float> b, juce::Point<float> c, int n)
    {
        if (n == 0) { p.addTriangle (a, b, c); return; }
        const auto ab = (a + b) / 2.0f, ac = (a + c) / 2.0f, bc = (b + c) / 2.0f;
        triangle (p, a, ab, ac, n - 1);
        triangle (p, ab, b, bc, n - 1);
        triangle (p, ac, bc, c, n - 1);
    }

    //==========================================================================
    /** La matiere vivante au centre : une fractale de polygones tournants et l'onde enroulee en anneau, en orange. */
    void matiere (juce::Graphics& g, float S, float dpr) const
    {
        const float C = S / 2;
        float rms = 0.0f;
        if (etat.onde)
        {
            for (int i = 0; i < tailleOnde; i += 4) rms += etat.echantillons[(size_t) i] * etat.echantillons[(size_t) i];
            rms = std::sqrt (rms / (float) (tailleOnde / 4));
        }
        float tot = 0.0f;
        int iz = 0;
        for (int i = 0; i < (int) zones.size(); ++i)
        {
            tot += etat.k[(size_t) i];
            if (etat.k[(size_t) i] > etat.k[(size_t) iz]) iz = i;
        }
        tot = juce::jmin (1.0f, tot);
        const int cotes = 3 + (iz % 5);
        const float torsion = 0.12f + (etat.x - 0.5f) * 0.5f, souffle = 1.0f + rms * 1.8f;
        const float rot = (float) (etat.noires * juce::MathConstants<double>::pi / 8.0 + temps * 0.1);
        const float lw = juce::jmax (1.0f, dpr);
        for (int j = 0; j < 34; ++j)
        {
            const float r = S * 0.46f * std::pow (0.9f + (etat.y - 0.5f) * 0.06f, (float) j) * souffle;
            if (r < 2.0f) break;
            const float fj = 1.0f - (float) j / 34.0f;
            g.setColour (j % 3 == 0 ? colours::accent.withAlpha (0.12f + 0.5f * tot * fj) : trait (0.05f + 0.1f * fj));
            juce::Path p;
            for (int q = 0; q <= cotes; ++q)
            {
                const float b = rot * (j % 2 != 0 ? -1.0f : 1.0f) + (float) j * torsion + (float) q * juce::MathConstants<float>::twoPi / (float) cotes;
                const float x = C + std::cos (b) * r, y = C + std::sin (b) * r;
                if (q == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.strokePath (p, juce::PathStrokeType (lw));
        }
        // l'onde, enroulee autour du trou noir
        juce::Path o;
        const int N = etat.onde ? 720 : 180;
        for (int i = 0; i <= N; ++i)
        {
            const float v = etat.onde ? etat.echantillons[(size_t) ((float) i / (float) N * (tailleOnde - 1))]
                                      : 0.03f * std::sin ((float) i / (float) N * 22.0f * juce::MathConstants<float>::pi + (float) temps * 3.0f);
            const float b = (float) i / (float) N * juce::MathConstants<float>::twoPi - juce::MathConstants<float>::halfPi;
            const float r = S * (0.16f + 0.12f * juce::jlimit (-1.0f, 1.0f, v));
            const float x = C + std::cos (b) * r, y = C + std::sin (b) * r;
            if (i == 0) o.startNewSubPath (x, y); else o.lineTo (x, y);
        }
        g.setColour (colours::accent.withAlpha (0.85f));
        g.strokePath (o, juce::PathStrokeType (1.6f * dpr));
    }

    //==========================================================================
    // Les effets sur l'image. A = la scene courante ; on dessine dans B puis on echange.
    struct Memoire { juce::Image snap; int64_t pas = std::numeric_limits<int64_t>::min(); int larg = 0; };

    static void copier (const juce::Image& src, juce::Image& dst)
    {
        juce::Graphics g (dst);
        g.drawImageAt (src, 0, 0);
    }

    /** Applique f(r, g, b) (0..1) a chaque pixel, en place. Les images sont opaques. */
    template <typename F>
    static void pixels (juce::Image& img, F&& f)
    {
        juce::Image::BitmapData d (img, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < d.height; ++y)
        {
            auto* ligne = d.getLinePointer (y);
            for (int x = 0; x < d.width; ++x)
            {
                auto* px = reinterpret_cast<juce::PixelARGB*> (ligne + x * d.pixelStride);
                float r = px->getRed() / 255.0f, gg = px->getGreen() / 255.0f, b = px->getBlue() / 255.0f;
                f (r, gg, b);
                px->setARGB (255, (juce::uint8) juce::jlimit (0, 255, (int) (r * 255.0f + 0.5f)),
                             (juce::uint8) juce::jlimit (0, 255, (int) (gg * 255.0f + 0.5f)),
                             (juce::uint8) juce::jlimit (0, 255, (int) (b * 255.0f + 0.5f)));
            }
        }
    }

    /** Contraste, saturation, luminosite, gris : ce que font les filtres CSS du prototype. */
    static void teinte (juce::Image& img, float contraste, float saturation, float lumiere, float gris)
    {
        pixels (img, [=] (float& r, float& g, float& b) {
            float c[3] = { r, g, b };
            for (auto& v : c) v = ((v - 0.5f) * contraste + 0.5f) * lumiere;
            const float l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
            const float s = saturation * (1.0f - gris);
            for (auto& v : c) v = l + (v - l) * s;
            r = c[0]; g = c[1]; b = c[2];
        });
    }

    /** Flou : on reduit puis on agrandit l'image (rapide, assez doux). */
    void flouter (juce::Image& img, float rayon)
    {
        if (rayon < 0.5f) return;
        const int S = img.getWidth();
        const int n = juce::jmax (8, juce::roundToInt ((float) S / (1.0f + rayon * 0.7f)));
        if (petit.getWidth() != n) petit = juce::Image (juce::Image::ARGB, n, n, true);
        {
            juce::Graphics g (petit);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (img, juce::Rectangle<float> (0, 0, (float) n, (float) n));
        }
        juce::Graphics g (img);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (petit, juce::Rectangle<float> (0, 0, (float) S, (float) S));
    }

    void appliquer (int i, float S, float dpr)
    {
        const auto& z = zones[(size_t) i];
        const float k = etat.k[(size_t) i];
        const auto& p = etat.p[(size_t) i];
        auto& e = memoire[(size_t) i];
        switch (z.effet)
        {
            case Effet::stutterMosaique:
            case Effet::stutterBandes: stutter (k, p, e, S, z.effet == Effet::stutterMosaique); break;
            case Effet::stretchVertical:
            case Effet::stretchHorizontal: stretch (k, p, e, S, z.effet == Effet::stretchVertical); break;
            case Effet::filtre: filtre (k, p, S); break;
            case Effet::disto: disto (k, p, S, dpr); break;
            case Effet::filtreDisto: filtreDisto (k, p, dpr); break;
            case Effet::delai: delai (k, p, S); break;
            case Effet::crush: crush (k, p, S, dpr); break;
            case Effet::gate:
            case Effet::aucun: break;
        }
    }

    // Stutter : a chaque temps on fige l'image ; mosaique de plus en plus fine, ou bandes qui s'eteignent.
    void stutter (float k, const std::array<float, 4>& p, Memoire& e, float S, bool mosaique)
    {
        const auto beat = (int64_t) std::floor (etat.noires);
        if (beat != e.pas || ! e.snap.isValid())
        {
            e.pas = beat;
            e.snap = A.createCopy();
        }
        const double pos = (etat.noires - (double) beat) / juce::jmax (1.0e-3f, p[0]);
        const int rep = (int) std::floor (pos);
        const float local = (float) (pos - rep);
        if (k < 0.01f || rep < 1) return;
        copier (A, B);
        juce::Graphics g (B);
        const float zoom = std::pow (2.0f, p[1] * (float) rep / 12.0f), cw = S / zoom, o = (S - cw) / 2;
        const float alpha = juce::jmin (1.0f, k * 1.3f) * (local > p[2] ? 0.15f : 1.0f) * std::pow (1.0f - p[3], (float) rep - 1.0f);
        g.setOpacity (juce::jlimit (0.0f, 1.0f, alpha));
        const auto src = juce::Rectangle<int> (juce::roundToInt (o), juce::roundToInt (o), juce::jmax (1, juce::roundToInt (cw)), juce::jmax (1, juce::roundToInt (cw)));
        if (mosaique)
        {
            const int n = juce::jmin (8, rep + 1);
            const float w = S / (float) n;
            for (int a = 0; a < n; ++a)
                for (int b = 0; b < n; ++b)
                    g.drawImage (e.snap, juce::roundToInt ((float) a * w), juce::roundToInt ((float) b * w), juce::roundToInt (w + 1), juce::roundToInt (w + 1),
                                 src.getX(), src.getY(), src.getWidth(), src.getHeight());
        }
        else
        {
            const int n = juce::jmin (12, rep + 1);
            const float w = S / (float) n;
            const int sx = juce::roundToInt (o + cw * 0.4f), sw = juce::jmax (1, juce::roundToInt (cw * 0.2f));
            for (int a = 0; a < n; ++a)
                g.drawImage (e.snap, juce::roundToInt ((float) a * w), 0, juce::roundToInt (w + 1), (int) S, sx, src.getY(), sw, src.getHeight());
        }
        tour();
    }

    // Stretch : a chaque pas on fige une tranche sous le point et on l'etire.
    void stretch (float k, const std::array<float, 4>& p, Memoire& e, float S, bool vertical)
    {
        const auto pas = (int64_t) std::floor (etat.noires / juce::jmax (1.0e-3f, p[0]));
        const int larg = juce::jmax (2, juce::roundToInt (S * 0.22f * std::sqrt (6.0f / juce::jmax (1.0f, p[1]))));
        const int Si = (int) S;
        if (pas != e.pas || larg != e.larg || ! e.snap.isValid())
        {
            e.pas = pas; e.larg = juce::jmin (larg, Si);
            const int l = e.larg;
            if (vertical)
            {
                const int x0 = juce::jlimit (0, Si - l, juce::roundToInt (etat.x * S - (float) l / 2));
                e.snap = A.getClippedImage ({ x0, 0, l, Si }).createCopy();
            }
            else
            {
                const int y0 = juce::jlimit (0, Si - l, juce::roundToInt ((1.0f - etat.y) * S - (float) l / 2));
                e.snap = A.getClippedImage ({ 0, y0, Si, l }).createCopy();
            }
        }
        if (k < 0.01f) return;
        copier (A, B);
        juce::Graphics g (B);
        g.setOpacity (juce::jlimit (0.0f, 1.0f, k));
        g.drawImage (e.snap, juce::Rectangle<float> (0, 0, S, S), juce::RectanglePlacement::stretchToFit);
        tour();
    }

    // Filtre : passe-bas = flou, passe-haut = contours durs et sombres, passe-bande = seule une bande reste.
    void filtre (float k, const std::array<float, 4>& p, float S)
    {
        if (k < 0.01f) return;
        const float forme = p[0], f = k * p[1], reso = p[2];
        const float wl = juce::jmax (0.0f, -forme), wh = juce::jmax (0.0f, forme), wb = 1.0f - std::abs (forme);
        copier (A, B);
        if (wl > 0.01f) flouter (B, wl * f * 14.0f);
        if (wh > 0.01f) teinte (B, 1.0f + wh * f * 3.0f, 1.0f, 1.0f - wh * f * 0.45f, wh * f * 0.7f);
        juce::Graphics g (B);
        if (wb > 0.01f)
        {
            const float h = S * (1.0f - 0.85f * f), y0 = (S - h) / 2;
            g.setColour (colours::background.withAlpha (wb * juce::jmin (1.0f, k * 2.0f) * 0.85f));
            g.fillRect (0.0f, 0.0f, S, y0);
            g.fillRect (0.0f, y0 + h, S, S - y0 - h);
        }
        if (reso > 0.5f) // la resonance fait un liseré qui vibre
        {
            g.setColour (trait (juce::jlimit (0.0f, 1.0f, k * (reso - 0.5f))));
            g.drawRect (juce::Rectangle<float> (4, 4, S - 8, S - 8), 2.0f);
        }
        tour();
    }

    // Disto : contraste et saturation avec le drive, tremblement ; vers le repli, les couleurs s'inversent par endroits.
    void disto (float k, const std::array<float, 4>& p, float S, float dpr)
    {
        if (k < 0.01f) return;
        const float d = k * p[0] / 40.0f;
        const float j = d * 6.0f * dpr;
        {
            juce::Graphics g (B);
            g.fillAll (colours::background);
            g.drawImageAt (A, juce::roundToInt ((hasard.nextFloat() - 0.5f) * j), juce::roundToInt ((hasard.nextFloat() - 0.5f) * j));
        }
        teinte (B, 1.0f + d * 2.2f, 1.0f + d * 3.0f, 1.0f, 0.0f);
        const float repli = juce::jmax (0.0f, p[1] * 2.0f - 1.0f) * k;
        if (repli > 0.02f)
        {
            // difference avec l'image decalee : B = |B - A(x - dx)| fondu par repli
            const int dx = juce::roundToInt (d * 18.0f * dpr), Si = (int) S;
            juce::Image::BitmapData db (B, juce::Image::BitmapData::readWrite);
            const juce::Image::BitmapData da (A, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < Si; ++y)
                for (int x = dx; x < Si; ++x)
                {
                    auto* q = reinterpret_cast<juce::PixelARGB*> (db.getPixelPointer (x, y));
                    const auto* s = reinterpret_cast<const juce::PixelARGB*> (da.getPixelPointer (x - dx, y));
                    auto mix = [repli] (int b, int a) { return (juce::uint8) juce::jlimit (0, 255, (int) ((float) b + ((float) std::abs (b - a) - (float) b) * repli)); };
                    q->setARGB (255, mix (q->getRed(), s->getRed()), mix (q->getGreen(), s->getGreen()), mix (q->getBlue(), s->getBlue()));
                }
        }
        tour();
    }

    // Filtre + Disto : sature et floute quand le filtre se ferme.
    void filtreDisto (float k, const std::array<float, 4>& p, float dpr)
    {
        if (k < 0.01f) return;
        const float ferme = 1.0f - std::log (juce::jmax (150.0f, p[0]) / 150.0f) / std::log (40.0f);
        const float j = k * p[1] / 36.0f * 4.0f * dpr;
        {
            juce::Graphics g (B);
            g.fillAll (colours::background);
            g.drawImageAt (A, juce::roundToInt ((hasard.nextFloat() - 0.5f) * j), juce::roundToInt ((hasard.nextFloat() - 0.5f) * j));
        }
        teinte (B, 1.0f + k * p[1] / 14.0f, 1.0f + k * p[1] / 10.0f, 1.0f, 0.0f);
        flouter (B, k * ferme * 7.0f * dpr);
        tour();
    }

    // Delai : l'image resonne en tunnel ; copies emboitees, d'autant plus nombreuses que le feedback monte.
    void delai (float k, const std::array<float, 4>& p, float S)
    {
        if (k < 0.01f) return;
        copier (A, B);
        juce::Graphics g (B);
        const float fb = p[1] * k;
        const int n = juce::roundToInt (2.0f + 10.0f * fb * fb);
        const float pas = 0.02f + 0.2f * std::log (juce::jmax (0.4f, p[0]) / 0.4f) / std::log (150.0f);
        const float vib = 1.0f + 0.004f * std::sin ((float) temps * juce::jmin (60.0f, 125.0f / juce::jmax (0.4f, p[0])));
        for (int i = 1; i <= n; ++i)
        {
            const float zz = std::pow (1.0f - pas, (float) i) * vib, o = S * (1.0f - zz) / 2;
            g.setOpacity (juce::jlimit (0.0f, 1.0f, std::pow (fb, (float) i * 0.7f) * 0.45f));
            g.drawImage (A, juce::Rectangle<float> (o, o, S * zz, S * zz));
        }
        tour();
    }

    // Crush : pixels de plus en plus gros (frequence), luminance reduite (bits), gris ou orange.
    void crush (float k, const std::array<float, 4>& p, float S, float dpr)
    {
        if (k < 0.01f) return;
        const float bloc = 1.0f + k * (2.0f + 38.0f * std::log (12000.0f / juce::jmax (1.0f, p[1])) / std::log (24.0f)) * dpr;
        const int n = juce::jmax (4, juce::roundToInt (S / bloc));
        juce::Image pt (juce::Image::ARGB, n, n, true);
        {
            juce::Graphics g (pt);
            g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
            g.drawImage (A, juce::Rectangle<float> (0, 0, (float) n, (float) n));
        }
        const float bits = 8.0f + (p[0] - 8.0f) * k;
        if (bits < 7.5f)
        {
            const float niv = juce::jmax (1.0f, std::pow (2.0f, bits / 1.6f) - 1.0f);
            const auto o = colours::accent;
            pixels (pt, [=] (float& r, float& g, float& b) {
                const float l = 0.3f * r + 0.59f * g + 0.11f * b, q = std::round (l * niv) / niv;
                if (r - b > 50.0f / 255.0f)
                {
                    const float m = juce::jmin (1.0f, q * 1.6f);
                    r = o.getFloatRed() * m; g = o.getFloatGreen() * m; b = o.getFloatBlue() * m;
                }
                else r = g = b = q * colours::text.getFloatRed();
            });
        }
        juce::Graphics g (B);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (pt, juce::Rectangle<float> (0, 0, S, S));
        tour();
    }

    //==========================================================================
    /** Reperes : centre propre, cercles, noms des zones, trace et point. Dessines a la resolution de l'ecran. */
    void reperes (juce::Graphics& g, juce::Rectangle<float> c)
    {
        const float S = c.getWidth(), cx = c.getCentreX(), cy = c.getCentreY();
        g.setColour (trait (0.22f));
        g.drawEllipse (cx - 0.06f * S, cy - 0.06f * S, 0.12f * S, 0.12f * S, 1.0f);
        const float tirets[] = { 3.0f, 5.0f };
        for (const float rr : { 0.20f, 0.35f, 0.50f })
        {
            juce::Path cercle, pointille;
            cercle.addEllipse (cx - rr * S, cy - rr * S, 2 * rr * S, 2 * rr * S);
            juce::PathStrokeType (1.0f).createDashedStroke (pointille, cercle, tirets, 2);
            g.fillPath (pointille);
        }
        g.setFont (caps (juce::jmax (9.0f, S / 52.0f)));
        for (int i = 0; i < (int) zones.size(); ++i)
        {
            const float a = zones[(size_t) i].angle * juce::MathConstants<float>::pi / 180.0f, r = 0.31f;
            const float x = cx + r * std::cos (a) * S, y = cy - r * std::sin (a) * S;
            const float k = etat.k[(size_t) i];
            g.setColour (k > 0.3f ? colours::accent : k > 0.02f ? colours::text : trait (0.6f));
            g.drawText (upper (zones[(size_t) i].nom), juce::Rectangle<float> (x - 80, y - 10, 160, 20), juce::Justification::centred, false);
        }
        g.setColour (trait (0.55f));
        g.drawText ("PROPRE", juce::Rectangle<float> (cx - 80, cy + 0.085f * S - 10, 160, 20), juce::Justification::centred, false);

        // trace du point
        trace[(size_t) tracePos] = { etat.x, etat.y };
        tracePos = (tracePos + 1) % (int) trace.size();
        traceN = juce::jmin (traceN + 1, (int) trace.size());
        juce::Path tp;
        for (int j = 0; j < traceN; ++j)
        {
            const auto q = trace[(size_t) ((tracePos - traceN + j + (int) trace.size()) % (int) trace.size())];
            const float X = c.getX() + q.x * S, Y = c.getY() + (1.0f - q.y) * S;
            if (j == 0) tp.startNewSubPath (X, Y); else tp.lineTo (X, Y);
        }
        g.setColour (colours::accent.withAlpha (0.45f));
        g.strokePath (tp, juce::PathStrokeType (metrics::stroke));
        float tot = 0.0f;
        for (int i = 0; i < (int) zones.size(); ++i) tot += etat.k[(size_t) i];
        tot = juce::jmin (1.0f, tot);
        const float X = c.getX() + etat.x * S, Y = c.getY() + (1.0f - etat.y) * S, rr = 10.0f + 14.0f * tot;
        g.setColour (colours::accent);
        g.drawEllipse (X - rr, Y - rr, 2 * rr, 2 * rr, metrics::stroke);
        g.fillEllipse (X - 5, Y - 5, 10, 10);
    }

    std::vector<Zone> zones;
    std::vector<int> ordreEffets;
    std::array<Memoire, maxZones> memoire {};
    Etat etat;
    juce::Image A, B, fond, petit;
    juce::Random hasard { 0x0D20 };
    std::array<juce::Point<float>, 24> trace {};
    int tracePos = 0, traceN = 0, S0 = 0;
    double temps = 0.0;
    float ouvert = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadDerive)
};
} // namespace droz::ui
