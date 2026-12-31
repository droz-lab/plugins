#include "Arbre.h"

#include <CanopeeArbres.h>

namespace
{
struct Teinte { float r, v, b; };
constexpr Teinte de (juce::uint32 c) { return { (float) ((c >> 16) & 255), (float) ((c >> 8) & 255), (float) (c & 255) }; }
// Les teintes des plantes de Humus : une feuille qui dort, une feuille qui sonne, son plus clair.
constexpr Teinte sombre = de (0x1e2a1e), vive = de (0x688e52), claire = de (0xdae2b4);
constexpr float repos = 0.22f; // l'eclairage d'une feuille dans le silence
}

Arbre::Arbre (PluginProcessor& p, int leRang)
    : processor (p),
      rang (leRang),
      decalage (leRang & 1)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
#define CANOPEE_IMAGE(nom) { CanopeeArbres::nom##_png, CanopeeArbres::nom##_pngSize }
    static const std::pair<const char*, int> images[] = { CANOPEE_IMAGE (chene), CANOPEE_IMAGE (erable), CANOPEE_IMAGE (hetre), CANOPEE_IMAGE (tremble),
                                                          CANOPEE_IMAGE (bouleau), CANOPEE_IMAGE (ginkgo), CANOPEE_IMAGE (saule), CANOPEE_IMAGE (sequoia) };
#undef CANOPEE_IMAGE
    static_assert (std::size (images) == canopee::Prises::nombre);
    planche = juce::ImageCache::getFromMemory (images[rang].first, images[rang].second).convertedToFormat (juce::Image::ARGB);
    for (auto& cote : niveaux)
        cote.fill (repos);
    teteVue = processor.teteEcoute.load (std::memory_order_acquire);
}

void Arbre::ecouter()
{
    const double sr = juce::jmax (8000.0, processor.getSampleRate());
    const auto tete = processor.teteEcoute.load (std::memory_order_acquire);
    // L'hote peut cesser d'appeler le plugin : l'anneau garde alors son dernier son, qui ne sonne plus.
    ticsSansSon = tete == teteVue ? ticsSansSon + 1 : 0;
    teteVue = tete;
    const auto limite = [] (int i) { return 40.0 * std::pow (300.0, (double) i / bandes); }; // de 40 Hz a 12 kHz
    for (size_t cote = 0; cote < 2; ++cote)
    {
        bool muet = true;
        if (ticsSansSon <= 10)
            for (int i = 0; i < taille; ++i)
            {
                const float x = processor.ecoute[(size_t) rang][cote][(tete + (std::uint32_t) i) & (std::uint32_t) (taille - 1)].load (std::memory_order_relaxed);
                calcul[(size_t) i] = x;
                muet = muet && std::abs (x) < 1.0e-5f;
            }
        if (! muet)
        {
            std::fill (calcul.begin() + taille, calcul.end(), 0.0f);
            fenetre.multiplyWithWindowingTable (calcul.data(), (size_t) taille);
            fft.performFrequencyOnlyForwardTransform (calcul.data(), true);
        }
        for (int i = 0; i < bandes; ++i)
        {
            float but = repos;
            if (! muet)
            {
                const int bas = juce::jlimit (1, taille / 2 - 1, juce::roundToInt (limite (i) * taille / sr));
                const int haut = juce::jlimit (bas + 1, taille / 2, juce::roundToInt (limite (i + 1) * taille / sr));
                const float crete = *std::max_element (calcul.begin() + bas, calcul.begin() + haut);
                // 3 dB de plus par octave : l'aigu se voit autant que le grave. Ce qu'un effet ajoute est plus faible que le
                // son lui-meme : plein feu a -20 dB.
                const float db = juce::Decibels::gainToDecibels (crete * 4.0f / (float) taille, -120.0f) + 3.0f * 8.23f * (float) i / (float) bandes;
                if (std::isfinite (db))
                    but = repos + (1.0f - repos) * juce::jlimit (0.0f, 1.0f, (db + 66.0f) / 46.0f);
            }
            auto& n = niveaux[cote][(size_t) i];
            const float suite = but > n ? n + (but - n) * 0.9f : juce::jmax (but, n + (but - n) * 0.39f);
            bouge = bouge || std::abs (suite - n) > 0.004f;
            n = suite;
        }
    }
}

void Arbre::rafraichir()
{
    if ((++tics & 1) == decalage) // huit arbres : quinze analyses par seconde chacun suffisent a l'oeil
        ecouter();
    if (bouge && largeurFaite > 0)
        repaint();
}

void Arbre::preparer (int largeur, int hauteur)
{
    largeurFaite = largeur;
    couleur = juce::Image (juce::Image::ARGB, largeur, hauteur, true, juce::SoftwareImageType());
    // La planche garde ses proportions, posee en bas au milieu.
    juce::Image petite (juce::Image::ARGB, largeur, hauteur, true, juce::SoftwareImageType());
    {
        const float k = juce::jmin ((float) largeur / (float) planche.getWidth(), (float) hauteur / (float) planche.getHeight());
        const auto reduite = planche.rescaled (juce::jmax (1, juce::roundToInt (k * (float) planche.getWidth())), juce::jmax (1, juce::roundToInt (k * (float) planche.getHeight())),
                                               juce::Graphics::highResamplingQuality);
        juce::Graphics g (petite);
        g.drawImageAt (reduite, (largeur - reduite.getWidth()) / 2, hauteur - reduite.getHeight());
    }
    clarte.assign ((size_t) (largeur * hauteur), 0);
    opacite.assign (clarte.size(), 0);
    const juce::Image::BitmapData lu (petite, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < hauteur; ++y)
        for (int x = 0; x < largeur; ++x)
        {
            const auto c = lu.getPixelColour (x, y);
            clarte[(size_t) (y * largeur + x)] = c.getRed();
            opacite[(size_t) (y * largeur + x)] = c.getAlpha();
        }
}

void Arbre::colorer()
{
    juce::Image::BitmapData ecrit (couleur, juce::Image::BitmapData::writeOnly);
    const int largeur = couleur.getWidth(), hauteur = couleur.getHeight();
    constexpr int clartes = 64;
    std::array<std::array<juce::PixelARGB, clartes>, 2> table;
    for (int y = 0; y < hauteur; ++y)
    {
        // Le grave en bas, l'aigu en haut, un fondu entre deux bandes.
        const float place = juce::jlimit (0.0f, (float) (bandes - 1), (1.0f - ((float) y + 0.5f) / (float) hauteur) * (float) bandes - 0.5f);
        const auto i = (size_t) place, j = juce::jmin ((size_t) bandes - 1, i + 1);
        for (size_t cote = 0; cote < 2; ++cote)
        {
            const float e = niveaux[cote][i] + (niveaux[cote][j] - niveaux[cote][i]) * (place - (float) i);
            for (int c = 0; c < clartes; ++c)
            {
                const float l = (float) c / (float) (clartes - 1), force = 0.45f + 0.95f * l, clair = juce::jmax (0.0f, e - 0.45f) * 1.5f * l;
                const auto ton = [&] (float a, float b, float h) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt ((a + (b - a) * e) * force + (h - b) * clair)); };
                table[cote][(size_t) c] = juce::PixelARGB (255, ton (sombre.r, vive.r, claire.r), ton (sombre.v, vive.v, claire.v), ton (sombre.b, vive.b, claire.b));
            }
        }
        const auto* cl = clarte.data() + y * largeur;
        const auto* op = opacite.data() + y * largeur;
        for (int x = 0; x < largeur; ++x)
        {
            if (op[x] == 0)
                continue; // l'image est nee transparente
            auto p = table[x < largeur / 2 ? 0 : 1][(size_t) (cl[x] >> 2)];
            if (op[x] < 255)
                p.multiplyAlpha ((int) op[x]);
            *reinterpret_cast<juce::PixelARGB*> (ecrit.getPixelPointer (x, y)) = p;
        }
    }
}

void Arbre::paint (juce::Graphics& g)
{
    if (! planche.isValid())
        return;
    // Dessine a la taille reelle des points de l'ecran, bornee : au-dela de la planche il n'y a plus de detail.
    const float echelle = juce::jlimit (0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int largeur = juce::jmax (1, juce::roundToInt ((float) getWidth() * echelle));
    const bool neuf = largeur != largeurFaite;
    if (neuf)
        preparer (largeur, juce::jmax (1, juce::roundToInt ((float) getHeight() * echelle)));
    if (neuf || bouge)
        colorer();
    bouge = false;
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) largeur));
    g.drawImageAt (couleur, 0, 0);
}
