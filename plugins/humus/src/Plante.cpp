#include "Plante.h"

#include <HumusPlantes.h>

namespace
{
namespace couleurs = droz::ui::colours;

struct Teinte { float r, v, b; };
Teinte de (juce::uint32 c) { return { (float) ((c >> 16) & 255), (float) ((c >> 8) & 255), (float) (c & 255) }; }
Teinte meler (Teinte a, Teinte b, float t) { return { a.r + (b.r - a.r) * t, a.v + (b.v - a.v) * t, a.b + (b.b - a.b) * t }; }

// Une foliole qui dort, une foliole qui sonne, son plus clair ; puis la terre et la graine.
const Teinte feuilleSombre = de (0x1e2a1e), feuilleVive = de (0x688e52), feuilleClaire = de (0xdae2b4), terre = de (0x967854), bois = de (0xb58c58);

constexpr float repos = 0.20f; // l'eclairage d'une foliole dans le silence
}

const ImageDePlante& planteDuRole (humus::Role role) noexcept
{
#define PLANTE(fichier) HumusPlantes::fichier##_png, HumusPlantes::fichier##_pngSize
    static const ImageDePlante polypode { PLANTE (polypode) }, trefle { PLANTE (trefle) }, prele { PLANTE (prele) }, sceau { PLANTE (sceau) },
        capillaire { PLANTE (capillaire) }, vesce { PLANTE (vesce) }, rhinanthe { PLANTE (rhinanthe) }, pissenlit { PLANTE (pissenlit) }, graine { PLANTE (graine) };
#undef PLANTE
    switch (role)
    {
        case humus::Role::basse: return polypode;        // une fougere de sous-bois, ancree au sol
        case humus::Role::accords: return trefle;        // trois folioles par feuille, comme une triade
        case humus::Role::arpege: return prele;          // un etage de rameaux apres l'autre
        case humus::Role::melodie: return sceau;         // une seule tige qui dessine une courbe
        case humus::Role::nappe: return capillaire;      // un feuillage fin qui remplit l'espace
        case humus::Role::contrechant: return vesce;     // une grimpante : elle s'appuie sur une autre
        case humus::Role::batterie: return rhinanthe;    // ses graines mures sonnent dans leur capsule
        case humus::Role::fx: return pissenlit;          // ses graines partent au vent
        case humus::Role::libre: break;
    }
    return graine; // une pousse, rien de plus
}

Plante::Plante (PluginProcessor& p)
    : processor (p)
{
    setInterceptsMouseClicks (false, false);
    for (auto& cote : niveaux)
        cote.fill (repos);
    notesVues = processor.notesJouees.load (std::memory_order_relaxed);
    teteVue = processor.teteEcoute.load (std::memory_order_acquire);
    ++processor.ecoutes;
}

Plante::~Plante() { --processor.ecoutes; }

void Plante::ecouter()
{
    const double sr = juce::jmax (8000.0, processor.getSampleRate());
    const auto tete = processor.teteEcoute.load (std::memory_order_acquire);
    // L'hote peut cesser d'appeler le plugin (arret, plugin coupe) : l'anneau garde alors son dernier son, qui ne sonne plus.
    ticsSansSon = tete == teteVue ? ticsSansSon + 1 : 0;
    teteVue = tete;
    const bool muet = ticsSansSon > 10;
    // De 40 Hz a 12 kHz, a parts egales pour l'oreille.
    const auto limite = [&] (int i) { return 40.0 * std::pow (300.0, (double) i / paires); };
    for (int cote = 0; cote < 2; ++cote)
    {
        for (int i = 0; i < taille; ++i)
            calcul[(size_t) i] = processor.ecoute[(size_t) cote][(tete + (std::uint32_t) i) & (std::uint32_t) (taille - 1)].load (std::memory_order_relaxed);
        std::fill (calcul.begin() + taille, calcul.end(), 0.0f);
        if (! muet)
        {
            fenetre.multiplyWithWindowingTable (calcul.data(), (size_t) taille);
            fft.performFrequencyOnlyForwardTransform (calcul.data(), true);
        }
        for (int i = 0; i < paires; ++i)
        {
            const int bas = juce::jlimit (1, taille / 2 - 1, juce::roundToInt (limite (i) * taille / sr));
            const int haut = juce::jlimit (bas + 1, taille / 2, juce::roundToInt (limite (i + 1) * taille / sr));
            float crete = 0.0f;
            for (int k = bas; k < haut; ++k)
                crete = juce::jmax (crete, calcul[(size_t) k]);
            // Une sinusoide pleine echelle vaut taille / 4 avec cette fenetre. 3 dB de plus par octave : l'aigu, moins
            // fort dans presque tous les sons, se voit autant que le grave.
            const float db = juce::Decibels::gainToDecibels (crete * 4.0f / (float) taille, -100.0f) + 3.0f * 8.23f * (float) i / (float) paires;
            const float but = ! muet && std::isfinite (db) ? repos + (1.0f - repos) * juce::jlimit (0.0f, 1.0f, (db + 54.0f) / 46.0f) : repos;
            auto& n = niveaux[(size_t) cote][(size_t) (paires - 1 - i)]; // la premiere paire de l'image est la pointe
            const float suite = but > n ? n + (but - n) * 0.7f : juce::jmax (but, n + (but - n) * 0.18f);
            if (std::abs (suite - n) > 0.004f)
                feuillesBougent = true;
            n = suite;
        }
    }
    const auto notes = processor.notesJouees.load (std::memory_order_relaxed);
    const float avant = graine;
    graine = notes != notesVues ? 1.0f : (graine < 0.01f ? 0.0f : graine * 0.86f);
    notesVues = notes;
    if (! juce::exactlyEqual (avant, graine))
        graineBouge = true;
}

void Plante::rafraichir()
{
    const auto& voulue = planteDuRole (processor.role());
    if (&voulue != plante)
    {
        plante = &voulue;
        planche = juce::ImageCache::getFromMemory (plante->png, plante->octets).convertedToFormat (juce::Image::RGB);
        largeurFaite = 0;
        repaint();
    }
    ecouter();
    if (largeurFaite == 0)
        return; // la premiere image dessinera tout
    // Seulement ce qui change : les potards poses autour ne se redessinent pas avec la plante.
    const auto montrer = [this] (juce::Rectangle<int> zone) {
        const float echelle = (float) getWidth() / (float) largeurFaite;
        repaint ((zone.toFloat() * echelle).getSmallestIntegerContainer());
    };
    if (feuillesBougent)
        montrer (feuillage);
    if (graineBouge)
        montrer (zoneGraine);
}

void Plante::preparer (int largeur, int hauteur)
{
    largeurFaite = largeur;
    couleur = juce::Image (juce::Image::ARGB, largeur, hauteur, true, juce::SoftwareImageType());
    forme = juce::SoftwareImageType().convert (planche.rescaled (largeur, hauteur, juce::Graphics::highResamplingQuality)).convertedToFormat (juce::Image::RGB);
    parties.resize (largeur * hauteur);
    // Les numeros de partie ne se melangent pas : le point le plus proche.
    const auto source = juce::SoftwareImageType().convert (planche);
    const juce::Image::BitmapData lu (source, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < hauteur; ++y)
        for (int x = 0; x < largeur; ++x)
            parties.setUnchecked (y * largeur + x, reinterpret_cast<const juce::PixelRGB*> (lu.getPixelPointer (juce::jmin (planche.getWidth() - 1, (2 * x + 1) * planche.getWidth() / (2 * largeur)),
                                                                                                                juce::jmin (planche.getHeight() - 1, (2 * y + 1) * planche.getHeight() / (2 * hauteur))))->getGreen());
    const juce::Image::BitmapData mesures (forme, juce::Image::BitmapData::readOnly);
    feuillage = {};
    zoneGraine = {};
    for (int y = 0; y < hauteur; ++y)
        for (int x = 0; x < largeur; ++x)
        {
            const int partie = parties.getUnchecked (y * largeur + x);
            if (reinterpret_cast<const juce::PixelRGB*> (mesures.getPixelPointer (x, y))->getBlue() == 0 || (partie >= 240 && partie < 248))
                continue;
            auto& zone = partie < 240 ? feuillage : zoneGraine;
            zone = zone.isEmpty() ? juce::Rectangle<int> (x, y, 1, 1) : zone.getUnion ({ x, y, 1, 1 });
        }
    colorer (couleur.getBounds());
}

void Plante::colorer (juce::Rectangle<int> zone)
{
    // Pour chaque partie de la plante, la couleur de chaque clarte.
    constexpr int clartes = 64;
    static thread_local std::array<std::array<juce::PixelARGB, clartes>, 256> table;
    const auto accent = de (couleurs::accent.getARGB());
    for (int partie = 0; partie < 256; ++partie)
    {
        float e = 0.45f; // la tige
        if (partie < 240)
        {
            const auto& cote = niveaux[partie >= 120 ? 1 : 0];
            const float rang = (float) (partie % 120) / 8.0f;
            const int i = juce::jlimit (0, paires - 1, (int) rang), j = juce::jmin (paires - 1, i + 1);
            e = cote[(size_t) i] + (cote[(size_t) j] - cote[(size_t) i]) * juce::jlimit (0.0f, 1.0f, rang - (float) i);
        }
        for (int c = 0; c < clartes; ++c)
        {
            const float l = (float) c / (float) (clartes - 1);
            Teinte t {};
            float force = 1.0f;
            if (partie >= 248)
            {
                t = meler (bois, accent, 0.55f * graine);
                force = (0.25f + 0.75f * l) * (1.0f + 0.3f * graine);
            }
            else if (partie >= 244)
            {
                t = terre;
                force = 0.18f + l;
            }
            else
            {
                t = meler (feuilleSombre, feuilleVive, e);
                force = 0.45f + 0.95f * l;
                const float clair = juce::jmax (0.0f, e - 0.45f) * 1.5f * l;
                t.r = t.r * force + (feuilleClaire.r - feuilleVive.r) * clair;
                t.v = t.v * force + (feuilleClaire.v - feuilleVive.v) * clair;
                t.b = t.b * force + (feuilleClaire.b - feuilleVive.b) * clair;
                force = 1.0f;
                if (partie > 240)
                {   // 241 a 243 : le collet, la tige verte passe au bois
                    const float b = (float) (partie - 240) / 4.0f, f = 0.18f + l;
                    t = { t.r + (terre.r * f - t.r) * b, t.v + (terre.v * f - t.v) * b, t.b + (terre.b * f - t.b) * b };
                }
            }
            const auto octet = [force] (float v) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (v * force)); };
            table[(size_t) partie][(size_t) c] = juce::PixelARGB (255, octet (t.r), octet (t.v), octet (t.b));
        }
    }

    const juce::Image::BitmapData lu (forme, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData ecrit (couleur, juce::Image::BitmapData::readWrite);
    for (int y = zone.getY(); y < zone.getBottom(); ++y)
    {
        const auto* partiesDeLaLigne = parties.getRawDataPointer() + y * couleur.getWidth();
        for (int x = zone.getX(); x < zone.getRight(); ++x)
        {
            const auto* m = reinterpret_cast<const juce::PixelRGB*> (lu.getPixelPointer (x, y));
            const int opacite = m->getBlue();
            if (opacite == 0)
                continue; // l'image est nee transparente
            auto p = table[partiesDeLaLigne[x]][(size_t) (m->getRed() >> 2)];
            if (opacite < 255)
                p.multiplyAlpha (opacite);
            *reinterpret_cast<juce::PixelARGB*> (ecrit.getPixelPointer (x, y)) = p;
        }
    }
}

void Plante::paint (juce::Graphics& g)
{
    if (plante == nullptr || ! planche.isValid())
        return;
    // Dessinee a la taille reelle des points de l'ecran, bornee : au-dela de la planche il n'y a plus de detail.
    const float echelle = juce::jlimit (0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int largeur = juce::jmax (1, juce::roundToInt ((float) getWidth() * echelle));
    if (largeur != largeurFaite)
        preparer (largeur, juce::jmax (1, juce::roundToInt ((float) getHeight() * echelle)));
    else
    {
        if (feuillesBougent)
            colorer (feuillage);
        if (graineBouge)
            colorer (zoneGraine);
    }
    feuillesBougent = graineBouge = false;
    // Point pour point : aucune mise a l'echelle au dessin.
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) largeur));
    g.drawImageAt (couleur, 0, 0);
}
