#include "modele/Bibliotheque.h"

#include <SnareSons.h>
#include <SnareUsine.h>

namespace snare
{
namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
const char* extensions = "*.wav;*.aif;*.aiff;*.flac;*.mp3";
constexpr int maxFichiers = 5000;

juce::File fichierReglages() { return Bibliotheque::dossierDroz().getChildFile ("reglages.xml"); }

/** "Test-1-Seche.wav" -> "Test 1 Seche" */
juce::String joli (const juce::String& fichier)
{
    return fichier.upToLastOccurrenceOf (".", false, false).replaceCharacter ('-', ' ').replaceCharacter ('_', ' ');
}
} // namespace

Bibliotheque::Bibliotheque()
{
    if (auto xml = juce::XmlDocument::parse (fichierReglages()))
    {
        for (auto* e : xml->getChildWithTagNameIterator ("FAVORI"))
            favoris.addIfNotAlreadyThere (e->getStringAttribute ("cle"));
        for (auto* e : xml->getChildWithTagNameIterator ("DOSSIER"))
            dossiers.addIfNotAlreadyThere (e->getStringAttribute ("chemin"));
    }
    rafraichir();
}

juce::File Bibliotheque::dossierDroz()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Droz").getChildFile ("Snare");
}
juce::File Bibliotheque::dossierUsine() { return dossierDroz().getChildFile ("Usine"); }
juce::File Bibliotheque::dossierPresets() { return dossierDroz().getChildFile ("Presets"); }

int Bibliotheque::nbTests() { return SnareSons::namedResourceListSize; }
int Bibliotheque::nbIntegres() { return SnareSons::namedResourceListSize + SnareUsine::namedResourceListSize; }

juce::String Bibliotheque::nomIntegre (int index)
{
    if (index < 0 || index >= nbIntegres())
        return {};
    return index < nbTests() ? juce::String (SnareSons::originalFilenames[index])
                             : juce::String (SnareUsine::originalFilenames[index - nbTests()]);
}

juce::String Bibliotheque::cleIntegre (int index)
{
    return (index < nbTests() ? "test:" : "usine:") + nomIntegre (index);
}

Chargement Bibliotheque::chargerIntegre (int index, Decodeur& d)
{
    if (index < 0 || index >= nbIntegres())
        return { nullptr, fr ("Son de test introuvable") };
    int taille = 0;
    const auto* data = index < nbTests() ? SnareSons::getNamedResource (SnareSons::namedResourceList[index], taille)
                                         : SnareUsine::getNamedResource (SnareUsine::namedResourceList[index - nbTests()], taille);
    if (data == nullptr)
        return { nullptr, fr ("Son de test introuvable") };
    return d.depuisMemoire (data, static_cast<size_t> (taille), nomIntegre (index), cleIntegre (index));
}

void Bibliotheque::scanner (const juce::File& racine, const juce::String& nomRacine)
{
    if (! racine.isDirectory())
        return;
    juce::Array<juce::File> fichiers;
    for (const auto& it : juce::RangedDirectoryIterator (racine, true, extensions, juce::File::findFiles))
    {
        fichiers.add (it.getFile());
        if (liste.size() + fichiers.size() >= maxFichiers)
            break;
    }
    struct Tri
    {
        static int compareElements (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareNatural (b.getFullPathName());
        }
    } tri;
    fichiers.sort (tri);
    for (const auto& f : fichiers)
    {
        Entree e;
        e.cle = f.getFullPathName();
        e.racine = nomRacine;
        e.chemin = f.getRelativePathFrom (racine).replaceCharacter ('\\', '/');
        e.nom = f.getFileNameWithoutExtension();
        e.fichier = f;
        liste.add (e);
    }
}

void Bibliotheque::rafraichir()
{
    liste.clear();
    for (int i = 0; i < nbIntegres(); ++i)
    {
        Entree e;
        const auto nom = nomIntegre (i);
        e.cle = cleIntegre (i);
        if (i < nbTests())
        {
            e.racine = "Sons de test";
            e.chemin = nom;
        }
        else
        {
            e.racine = "Usine Droz";
            e.chemin = (nom.containsIgnoreCase ("noise") ? "Bruits/" : "Snares/") + nom;
        }
        e.nom = joli (nomIntegre (i));
        e.integre = i;
        liste.add (e);
    }
    scanner (dossierUsine(), "Usine");
    for (const auto& d : dossiers)
        scanner (juce::File (d), juce::File (d).getFileName());
}

juce::Array<Entree> Bibliotheque::filtrer (const juce::String& recherche, bool favorisSeuls) const
{
    juce::Array<Entree> out;
    const auto mots = juce::StringArray::fromTokens (recherche.trim(), " ", "");
    for (const auto& e : liste)
    {
        if (favorisSeuls && ! favoris.contains (e.cle))
            continue;
        bool ok = true;
        for (const auto& m : mots)
            ok = ok && (e.chemin.containsIgnoreCase (m) || e.racine.containsIgnoreCase (m));
        if (ok)
            out.add (e);
    }
    return out;
}

const Entree* Bibliotheque::trouver (const juce::String& cle) const
{
    for (const auto& e : liste)
        if (e.cle == cle)
            return &e;
    return nullptr;
}

const Entree* Bibliotheque::voisine (const juce::String& cle, int sens) const
{
    int i = -1;
    for (int k = 0; k < liste.size(); ++k)
        if (liste.getReference (k).cle == cle)
            i = k;
    if (liste.isEmpty())
        return nullptr;
    if (i < 0)
        return &liste.getReference (sens > 0 ? 0 : liste.size() - 1);
    // meme racine et meme dossier ; on boucle
    const auto& ici = liste.getReference (i);
    const auto dossier = ici.chemin.upToLastOccurrenceOf ("/", false, false);
    juce::Array<int> voisins;
    for (int k = 0; k < liste.size(); ++k)
    {
        const auto& e = liste.getReference (k);
        if (e.racine == ici.racine && e.chemin.upToLastOccurrenceOf ("/", false, false) == dossier)
            voisins.add (k);
    }
    const int pos = voisins.indexOf (i);
    const int n = voisins.size();
    return &liste.getReference (voisins[((pos + sens) % n + n) % n]);
}

Chargement Bibliotheque::charger (const Entree& e, Decodeur& d) const
{
    auto c = e.integre >= 0 ? chargerIntegre (e.integre, d) : d.depuisFichier (e.fichier);
    return c;
}

void Bibliotheque::basculerFavori (const juce::String& cle)
{
    if (favoris.contains (cle))
        favoris.removeString (cle);
    else
        favoris.add (cle);
    sauver();
}

void Bibliotheque::ajouterDossier (const juce::File& f)
{
    if (f.isDirectory())
    {
        dossiers.addIfNotAlreadyThere (f.getFullPathName());
        sauver();
        rafraichir();
    }
}

void Bibliotheque::retirerDossier (const juce::String& chemin)
{
    dossiers.removeString (chemin);
    sauver();
    rafraichir();
}

void Bibliotheque::sauver() const
{
    juce::XmlElement xml ("DROZ_SNARE");
    for (const auto& f : favoris)
        xml.createNewChildElement ("FAVORI")->setAttribute ("cle", f);
    for (const auto& d : dossiers)
        xml.createNewChildElement ("DOSSIER")->setAttribute ("chemin", d);
    dossierDroz().createDirectory();
    xml.writeTo (fichierReglages());
}
} // namespace snare
