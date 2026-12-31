#include "Vignettes.h"

#include "Moteur.h"

#include <juce_cryptography/juce_cryptography.h>

#include <cmath>
#include <vector>

namespace centre::vignettes
{
static juce::File dossier (const juce::File& dossierDonnees)
{
    return dossierDonnees.getChildFile ("vignettes");
}

juce::File fichier (const juce::File& dossierDonnees, const juce::String& adresse)
{
    if (dossierDonnees == juce::File())
        return {};
    return dossier (dossierDonnees).getChildFile (juce::String::toHexString (adresse.hashCode64()) + ".png");
}

juce::Image reduire (const juce::Image& image, int largeur)
{
    if (! image.isValid())
        return image;
    const juce::SoftwareImageType logiciel;
    const auto source = logiciel.convert (image.convertedToFormat (juce::Image::ARGB));
    const int ls = source.getWidth(), hs = source.getHeight();
    if (ls <= largeur)
        return source;
    const int ld = largeur, hd = juce::jmax (1, juce::roundToInt ((double) hs * ld / ls));
    juce::Image sortie (juce::Image::ARGB, ld, hd, false, logiciel);
    const juce::Image::BitmapData lu (source, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData ecrit (sortie, juce::Image::BitmapData::writeOnly);

    // Moyenne ponderee des pixels couverts, en largeur puis en hauteur. Quatre octets par pixel (ARGB premultiplie).
    const double px = (double) ls / ld, py = (double) hs / hd;
    const auto poids = [] (int i, double debut, double fin) { return (float) (juce::jmin (fin, i + 1.0) - juce::jmax (debut, (double) i)); };
    std::vector<float> ligne ((size_t) ld * 4), somme ((size_t) ld * 4);
    for (int y = 0; y < hd; ++y)
    {
        std::fill (somme.begin(), somme.end(), 0.0f);
        const double y0 = y * py, y1 = juce::jmin ((double) hs, y0 + py);
        for (int sy = (int) y0; sy < juce::jmin (hs, (int) std::ceil (y1)); ++sy)
        {
            const auto* octets = lu.getLinePointer (sy);
            const float wy = poids (sy, y0, y1);
            for (int x = 0; x < ld; ++x)
            {
                const double x0 = x * px, x1 = juce::jmin ((double) ls, x0 + px);
                for (int sx = (int) x0; sx < juce::jmin (ls, (int) std::ceil (x1)); ++sx)
                {
                    const float w = wy * poids (sx, x0, x1);
                    for (int c = 0; c < 4; ++c)
                        somme[(size_t) (x * 4 + c)] += w * (float) octets[sx * lu.pixelStride + c];
                }
            }
        }
        auto* vers = ecrit.getLinePointer (y);
        const float total = (float) (px * py);
        for (int x = 0; x < ld; ++x)
            for (int c = 0; c < 4; ++c)
                vers[x * ecrit.pixelStride + c] = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (somme[(size_t) (x * 4 + c)] / total));
    }
    return sortie;
}

bool intacte (const juce::MemoryBlock& contenu, const juce::String& adresse)
{
    const auto empreinte = adresse.contains ("?v=") ? adresse.fromLastOccurrenceOf ("?v=", false, false) : juce::String();
    return empreinte.isEmpty() || juce::SHA256 (contenu).toHexString().startsWithIgnoreCase (empreinte);
}

juce::Image charger (const juce::String& source, const juce::String& adresse, const juce::File& dossierDonnees)
{
    if (adresse.isEmpty())
        return {};
    const auto garde = fichier (dossierDonnees, adresse);
    if (garde.existsAsFile())
        if (const auto image = juce::ImageFileFormat::loadFrom (garde); image.isValid())
            return image;

    juce::MemoryBlock contenu;
    if (! lireContenu (source, adresse, contenu) || ! intacte (contenu, adresse))
        return {};
    const auto image = reduire (juce::ImageFileFormat::loadFrom (contenu.getData(), contenu.getSize()), largeurMax);
    if (image.isValid() && garde != juce::File())
    {
        garde.getParentDirectory().createDirectory();
        // Ecrite a cote puis mise en place : une fermeture au milieu ne laisse pas d'image coupee.
        juce::TemporaryFile temporaire (garde);
        bool ecrite = false;
        {
            juce::FileOutputStream flux (temporaire.getFile());
            ecrite = flux.openedOk() && juce::PNGImageFormat().writeImageToStream (image, flux);
        }
        if (ecrite)
            temporaire.overwriteTargetFileWithTemporary();
    }
    return image;
}

void menage (const juce::File& dossierDonnees, const juce::StringArray& adresses)
{
    if (dossierDonnees == juce::File())
        return;
    juce::StringArray utiles;
    for (const auto& a : adresses)
        utiles.add (fichier (dossierDonnees, a).getFileName());
    for (const auto& f : dossier (dossierDonnees).findChildFiles (juce::File::findFiles, false, "*.png"))
        if (! utiles.contains (f.getFileName()))
            f.deleteFile();
}
} // namespace centre::vignettes
