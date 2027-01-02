#include "Hote.h"

#include <cstring>

#include <droz/ui.h>

namespace
{
/** Fenetre d'un plugin charge. La fermer la cache seulement (comme dans un DAW). */
class FenetrePlugin final : public juce::DocumentWindow
{
public:
    FenetrePlugin (juce::AudioProcessorEditor* editeur, const juce::String& titre)
        : juce::DocumentWindow (titre, droz::ui::colours::background, juce::DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (editeur, true);
        setResizable (editeur->isResizable(), false);
        centreWithSize (getWidth(), getHeight());
        setAlwaysOnTop (true);
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        setVisible (false);
        if (onFermer != nullptr)
            onFermer();
    }

    std::function<void()> onFermer;
};
} // namespace

Hote::Hote()
{
    juce::addDefaultFormatsToManager (formats);
    notesTranche.ensureSize (8192);
    midiVide.ensureSize (1024);
}

Hote::~Hote()
{
    fermerFenetres();
    for (auto& em : emplacements)
        if (em.instance != nullptr)
            em.instance->removeListener (this);
}

//==============================================================================
bool Hote::estCourbes (const juce::PluginDescription& d)
{
    return d.manufacturerName.containsIgnoreCase ("Droz") && (d.name.containsIgnoreCase ("Courbes") || d.name.containsIgnoreCase ("Biocycles"));
}

namespace
{
std::unique_ptr<juce::PropertiesFile> reglagesDroz (const char* application)
{
    juce::PropertiesFile::Options o;
    o.applicationName = application;
    o.filenameSuffix = ".settings";
    o.folderName = "Droz";
    o.osxLibrarySubFolder = "Application Support";
    return std::make_unique<juce::PropertiesFile> (o);
}
} // namespace

juce::StringArray Hote::dossiersAjoutes()
{
    return juce::StringArray::fromLines (reglagesDroz ("DrozCourbes")->getValue ("dossiers_vst3"));
}

void Hote::ajouterDossier (const juce::File& dossier)
{
    auto liste = dossiersAjoutes();
    liste.addIfNotAlreadyThere (dossier.getFullPathName());
    liste.removeEmptyStrings();
    auto r = reglagesDroz ("DrozCourbes");
    r->setValue ("dossiers_vst3", liste.joinIntoString ("\n"));
    r->saveIfNeeded();
}

void Hote::retirerDossier (const juce::String& chemin)
{
    auto liste = dossiersAjoutes();
    liste.removeString (chemin);
    liste.removeEmptyStrings();
    auto r = reglagesDroz ("DrozCourbes");
    r->setValue ("dossiers_vst3", liste.joinIntoString ("\n"));
    r->saveIfNeeded();
}

juce::Array<juce::File> Hote::dossiersRecherche()
{
    juce::Array<juce::File> dossiers;
    const auto ajouter = [&dossiers] (const juce::String& chemin)
    {
        if (chemin.isNotEmpty() && juce::File::isAbsolutePath (chemin))
            if (const juce::File d (chemin); d.isDirectory())
                dossiers.addIfNotAlreadyThere (d);
    };
    juce::VST3PluginFormat vst3;
    const auto parDefaut = vst3.getDefaultLocationsToSearch();
    for (int i = 0; i < parDefaut.getNumPaths(); ++i)
        ajouter (parDefaut[i].getFullPathName());
    // Le dossier ou le Droz Software Center pose les plugins de Droz Lab (choisi par la personne).
    ajouter (reglagesDroz ("DrozSoftwareCenter")->getValue ("dossierVst3"));
   #if JUCE_WINDOWS
    ajouter (juce::WindowsRegistry::getValue ("HKEY_LOCAL_MACHINE\\Software\\DrozLab\\DossierVST3"));
   #endif
    for (const auto& d : dossiersAjoutes())
        ajouter (d);
    return dossiers;
}

juce::Array<juce::File> Hote::paquetsDisponibles()
{
    if (paquetsLus)
        return paquets;
    paquetsLus = true;
    paquets.clear();
    for (const auto& dossier : dossiersRecherche())
        for (const auto& entree : juce::RangedDirectoryIterator (dossier, true, "*.vst3", juce::File::findFilesAndDirectories))
        {
            const auto f = entree.getFile();
            bool dansUnPaquet = false; // le binaire range dans un paquet (Contents/x86_64-win/...) n'est pas un plugin de plus
            for (auto d = f.getParentDirectory(); d != dossier && d != d.getParentDirectory(); d = d.getParentDirectory())
                dansUnPaquet = dansUnPaquet || d.hasFileExtension ("vst3");
            if (dansUnPaquet || f.getFileNameWithoutExtension().containsIgnoreCase ("Courbes") || f.getFileNameWithoutExtension().containsIgnoreCase ("Biocycles"))
                continue; // dans un paquet, ou Courbes / Biocycles lui-meme
            paquets.addIfNotAlreadyThere (f);
        }
    struct ParNom
    {
        static int compareElements (const juce::File& a, const juce::File& b)
        {
            return a.getFileNameWithoutExtension().compareIgnoreCase (b.getFileNameWithoutExtension());
        }
    } tri;
    paquets.sort (tri);
    return paquets;
}

bool Hote::preparerInstance (juce::AudioPluginInstance& p, int& canaux)
{
    const auto total = [&p] { return juce::jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()); };
    p.releaseResources(); // les sorties ne se changent que plugin arrete
    p.enableAllBuses();
    // Un plugin a sorties separees (Droz Drum Machine : 18 canaux) ecrirait au-dela du tampon de travail et ferait planter
    // l'hote. On ne garde alors que sa sortie principale, la seule que la chaine ecoute.
    if (total() > maxCanaux)
        p.disableNonMainBuses();
    if (total() > maxCanaux)
        return false;
    p.setPlayHead (&tete);
    p.setRateAndBufferSizeDetails (sr, tailleTranche);
    p.prepareToPlay (sr, tailleTranche);
    canaux = juce::jlimit (1, maxCanaux, juce::jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels(), 2));
    return true;
}

bool Hote::chargerFichier (int e, const juce::File& paquet, juce::String& erreur)
{
    juce::OwnedArray<juce::PluginDescription> types;
    for (auto* format : formats.getFormats())
        if (format->getName() == "VST3")
            format->findAllTypesForFile (types, paquet.getFullPathName());
    if (types.isEmpty())
    {
        erreur = juce::String::fromUTF8 ("Aucun plugin VST3 lisible dans ") + paquet.getFileName();
        return false;
    }
    return chargerDescription (e, *types[0], nullptr, erreur);
}

int Hote::premierLibre() const noexcept
{
    for (int e = 0; e < maxPlugins; ++e)
        if (! occupe (e) && ! manquant (e))
            return e;
    return -1;
}

bool Hote::idDuPreset (const juce::MemoryBlock& donnees, int& uniqueId) noexcept
{
    // En-tete d'un .vstpreset : "VST3", version (4 octets), identifiant de classe en 32 caracteres hexa.
    // JUCE en tire uniqueId en hachant ses 4 mots de 32 bits (meme calcul que juce_VST3PluginFormatImpl.h).
    if (donnees.getSize() < 48)
        return false;
    const auto* o = static_cast<const char*> (donnees.getData());
    if (std::memcmp (o, "VST3", 4) != 0)
        return false;
    uint32_t valeur = 0;
    for (int mot = 0; mot < 4; ++mot)
    {
        uint32_t m = 0;
        for (int k = 0; k < 8; ++k)
        {
            const int c = juce::CharacterFunctions::getHexDigitValue (static_cast<juce::juce_wchar> (o[8 + mot * 8 + k]));
            if (c < 0)
                return false;
            m = (m << 4) | static_cast<uint32_t> (c);
        }
        valeur = valeur * 31u + m;
    }
    uniqueId = static_cast<int> (valeur);
    return true;
}

int Hote::chargerPreset (const juce::File& preset, juce::String& message)
{
    JUCE_ASSERT_MESSAGE_THREAD
    juce::MemoryBlock donnees;
    int id = 0;
    if (! preset.loadFileAsData (donnees) || ! idDuPreset (donnees, id))
    {
        message = preset.getFileName() + juce::String::fromUTF8 (" n'est pas un preset VST3 lisible.");
        return -1;
    }
    const auto appliquer = [&] (int e)
    {
        auto* client = instance (e) != nullptr ? instance (e)->getVST3Client() : nullptr;
        if (client == nullptr || ! client->setPreset (donnees))
        {
            message = nom (e) + juce::String::fromUTF8 (" a refusé le preset ") + preset.getFileNameWithoutExtension() + ".";
            return -1;
        }
        message = juce::String::fromUTF8 ("Preset ") + preset.getFileNameWithoutExtension() + juce::String::fromUTF8 (" chargé dans ") + nom (e) + ".";
        return e;
    };
    // Le plugin du preset est deja dans la chaine : on lui applique.
    for (int e = 0; e < maxPlugins; ++e)
        if (auto* i = instance (e))
            if (i->getPluginDescription().uniqueId == id)
                return appliquer (e);
    // Sinon on le cherche parmi les plugins installes.
    const int libre = premierLibre();
    if (libre < 0)
    {
        message = juce::String::fromUTF8 ("La chaîne est pleine : retire un plugin avant de glisser ce preset.");
        return -1;
    }
    for (const auto& paquet : paquetsDisponibles())
    {
        juce::OwnedArray<juce::PluginDescription> types;
        for (auto* format : formats.getFormats())
            if (format->getName() == "VST3")
                format->findAllTypesForFile (types, paquet.getFullPathName());
        for (auto* d : types)
            if (d->uniqueId == id)
            {
                juce::String erreur;
                if (! chargerDescription (libre, *d, nullptr, erreur))
                {
                    message = erreur.isNotEmpty() ? erreur : juce::String::fromUTF8 ("Impossible de charger ") + d->name;
                    return -1;
                }
                return appliquer (libre);
            }
    }
    message = juce::String::fromUTF8 ("Le plugin de ce preset n'est pas installé dans les dossiers VST3 habituels.");
    return -1;
}

bool Hote::chargerDescription (int e, const juce::PluginDescription& d, const juce::MemoryBlock* etat, juce::String& erreur)
{
    JUCE_ASSERT_MESSAGE_THREAD
    if (e < 0 || e >= maxPlugins)
        return false;
    if (estCourbes (d))
    {
        erreur = juce::String::fromUTF8 ("Courbes ne peut pas se charger lui-même.");
        return false;
    }

    auto instance = formats.createPluginInstance (d, sr, tailleTranche, erreur);
    auto& em = emplacements[static_cast<size_t> (e)];
    const auto garderPlace = [&]
    {
        retirer (e);
        em.description = d;
        em.decrit = true;
        if (etat != nullptr)
            em.etatGarde = *etat;
        ++versionChaine;
    };
    if (instance == nullptr)
    {
        // Introuvable (desinstalle, autre machine) : on garde sa place, son nom et son etat dans le projet.
        garderPlace();
        return false;
    }

    if (etat != nullptr && etat->getSize() > 0)
        instance->setStateInformation (etat->getData(), static_cast<int> (etat->getSize()));
    int canaux = 2;
    if (! preparerInstance (*instance, canaux))
    {
        erreur = d.name + juce::String::fromUTF8 (" a trop de canaux pour la chaîne (") + juce::String (maxCanaux) + " au plus).";
        if (etat != nullptr) // projet rouvert : sa place et son etat restent dans le projet
            garderPlace();
        return false;
    }
    instance->addListener (this);

    std::unique_ptr<juce::AudioPluginInstance> ancienne;
    fenetres[static_cast<size_t> (e)].reset();
    lacherTout (e);
    {
        const juce::SpinLock::ScopedLockType sl (verrou);
        ancienne = std::move (em.instance);
        em.instance = std::move (instance);
        em.description = d;
        em.decrit = true;
        em.etatGarde.reset();
        em.canaux = canaux;
        nombreCharges = 0;
        for (const auto& x : emplacements)
            nombreCharges += x.instance != nullptr ? 1 : 0;
    }
    if (ancienne != nullptr)
    {
        ancienne->removeListener (this);
        ancienne->releaseResources();
    }
    apresChangement();
    return true;
}

void Hote::retirer (int e)
{
    JUCE_ASSERT_MESSAGE_THREAD
    if (e < 0 || e >= maxPlugins)
        return;
    fenetres[static_cast<size_t> (e)].reset();
    lacherTout (e);
    std::unique_ptr<juce::AudioPluginInstance> ancienne;
    {
        const juce::SpinLock::ScopedLockType sl (verrou);
        auto& em = emplacements[static_cast<size_t> (e)];
        ancienne = std::move (em.instance);
        em.decrit = false;
        em.description = {};
        em.etatGarde.reset();
        nombreCharges = 0;
        for (const auto& x : emplacements)
            nombreCharges += x.instance != nullptr ? 1 : 0;
    }
    if (ancienne != nullptr)
    {
        ancienne->removeListener (this);
        ancienne->releaseResources();
    }
    apresChangement();
}

void Hote::apresChangement()
{
    ++versionChaine;
    int latence = 0;
    for (const auto& em : emplacements)
        if (em.instance != nullptr)
            latence += em.instance->getLatencySamples();
    if (onLatence)
        onLatence (latence);
}

bool Hote::occupe (int e) const noexcept
{
    return e >= 0 && e < maxPlugins && emplacements[static_cast<size_t> (e)].instance != nullptr;
}

bool Hote::manquant (int e) const noexcept
{
    return e >= 0 && e < maxPlugins && emplacements[static_cast<size_t> (e)].decrit && emplacements[static_cast<size_t> (e)].instance == nullptr;
}

juce::String Hote::nom (int e) const
{
    if (e < 0 || e >= maxPlugins)
        return {};
    const auto& em = emplacements[static_cast<size_t> (e)];
    if (em.instance != nullptr)
        return em.instance->getName();
    return em.decrit ? em.description.name : juce::String();
}

int Hote::nombreParametres (int e) const
{
    return occupe (e) ? emplacements[static_cast<size_t> (e)].instance->getParameters().size() : 0;
}

juce::String Hote::nomParametre (int e, int index) const
{
    if (! occupe (e))
        return {};
    const auto& params = emplacements[static_cast<size_t> (e)].instance->getParameters();
    return juce::isPositiveAndBelow (index, params.size()) ? params[index]->getName (48) : juce::String();
}

void Hote::ouvrirFenetre (int e)
{
    JUCE_ASSERT_MESSAGE_THREAD
    if (! occupe (e))
        return;
    auto& fenetre = fenetres[static_cast<size_t> (e)];
    if (fenetre != nullptr)
    {
        fenetre->setVisible (true);
        fenetre->toFront (true);
        return;
    }
    auto& instance = *emplacements[static_cast<size_t> (e)].instance;
    juce::AudioProcessorEditor* editeur = instance.hasEditor() ? instance.createEditorAndMakeActive() : nullptr;
    if (editeur == nullptr)
        editeur = new juce::GenericAudioProcessorEditor (instance);
    auto nouvelle = std::make_unique<FenetrePlugin> (editeur, instance.getName());
    nouvelle->onFermer = [this, e] { lacherTout (e); };
    fenetre = std::move (nouvelle);
}

void Hote::fermerFenetres()
{
    for (auto& f : fenetres)
        f.reset();
}

int Hote::emplacementDe (const juce::AudioProcessor* p) const noexcept
{
    for (int e = 0; e < maxPlugins; ++e)
        if (emplacements[static_cast<size_t> (e)].instance.get() == p)
            return e;
    return -1;
}

void Hote::audioProcessorParameterChangeGestureBegin (juce::AudioProcessor* p, int index)
{
    const int e = emplacementDe (p);
    if (e < 0)
        return;
    toucheEmplacement = e;
    toucheParametre = index;
    ++compteurTouche;
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        const auto& ps = p->getParameters();
        const float depart = index >= 0 && index < ps.size() ? ps[index]->getValue() : 0.0f;
        for (auto& g : gestes)
            if (g.emplacement == e && g.parametre == index)
            {
                g.depart = depart;
                return;
            }
        gestes.push_back ({ e, index, depart });
    }
}

/** Seulement pendant un geste de la main : un plugin peut aussi annoncer les valeurs que la courbe lui envoie. */
void Hote::audioProcessorParameterChanged (juce::AudioProcessor* p, int index, float valeur)
{
    if (! juce::MessageManager::existsAndIsCurrentThread() || gestes.empty() || ! std::isfinite (valeur))
        return;
    const int e = emplacementDe (p);
    for (auto& g : gestes)
        if (g.emplacement == e && g.parametre == index)
        {
            if (std::abs (valeur - g.depart) < 1.0e-4f)
                return; // un clic sans tourner ne deplace pas le potard
            g.depart = -1.0f; // la main a bouge : tout compte, meme le retour au point de depart
            if (onPotard != nullptr)
                onPotard (e, index, valeur);
            return;
        }
}

void Hote::audioProcessorParameterChangeGestureEnd (juce::AudioProcessor* p, int index)
{
    if (! juce::MessageManager::existsAndIsCurrentThread())
        return;
    const int e = emplacementDe (p);
    for (size_t i = 0; i < gestes.size(); ++i)
        if (gestes[i].emplacement == e && gestes[i].parametre == index)
        {
            gestes.erase (gestes.begin() + static_cast<std::ptrdiff_t> (i));
            if (onPotardLache != nullptr)
                onPotardLache (e, index);
            return;
        }
}

void Hote::lacherTout (int e)
{
    for (size_t i = gestes.size(); i-- > 0;)
        if (gestes[i].emplacement == e)
        {
            const int index = gestes[i].parametre;
            gestes.erase (gestes.begin() + static_cast<std::ptrdiff_t> (i));
            if (onPotardLache != nullptr)
                onPotardLache (e, index);
        }
}

//==============================================================================
juce::ValueTree Hote::versArbre() const
{
    juce::ValueTree chaine ("CHAINE");
    for (int e = 0; e < maxPlugins; ++e)
    {
        const auto& em = emplacements[static_cast<size_t> (e)];
        if (! em.decrit)
            continue;
        juce::ValueTree p ("PLUGIN");
        p.setProperty ("emplacement", e, nullptr);
        if (auto xml = em.description.createXml())
            p.setProperty ("description", xml->toString (juce::XmlElement::TextFormat().singleLine()), nullptr);
        juce::MemoryBlock etat;
        if (em.instance != nullptr)
            em.instance->getStateInformation (etat);
        else
            etat = em.etatGarde;
        p.setProperty ("etat", etat.toBase64Encoding(), nullptr);
        chaine.appendChild (p, nullptr);
    }
    return chaine;
}

void Hote::depuisArbre (const juce::ValueTree& chaine)
{
    if (! juce::MessageManager::getInstance()->isThisTheMessageThread())
    {
        juce::WeakReference<Hote> moi (this);
        const auto copie = chaine.createCopy();
        juce::MessageManager::callAsync ([moi, copie]
                                         {
                                             if (moi != nullptr)
                                                 moi->depuisArbre (copie);
                                         });
        return;
    }
    for (int e = 0; e < maxPlugins; ++e)
        retirer (e);
    for (const auto& p : chaine)
    {
        if (! p.hasType ("PLUGIN"))
            continue;
        const int e = static_cast<int> (p.getProperty ("emplacement", -1));
        const auto xml = juce::parseXML (p.getProperty ("description").toString());
        juce::PluginDescription d;
        if (xml == nullptr || ! d.loadFromXml (*xml) || e < 0 || e >= maxPlugins)
            continue;
        juce::MemoryBlock etat;
        etat.fromBase64Encoding (p.getProperty ("etat").toString());
        juce::String erreur;
        chargerDescription (e, d, &etat, erreur);
    }
}

//==============================================================================
void Hote::preparer (double sampleRate, int tailleBloc)
{
    juce::ignoreUnused (tailleBloc);
    const juce::SpinLock::ScopedLockType sl (verrou);
    sr = sampleRate;
    prepare = true;
    for (auto& em : emplacements)
        if (em.instance != nullptr)
            juce::ignoreUnused (preparerInstance (*em.instance, em.canaux)); // meme disposition qu'au chargement
}

void Hote::liberer()
{
    const juce::SpinLock::ScopedLockType sl (verrou);
    for (auto& em : emplacements)
        if (em.instance != nullptr)
            em.instance->releaseResources();
}

juce::AudioProcessorParameter* Hote::Session::parametre (int e, int index) const noexcept
{
    if (! essai.isLocked() || e < 0 || e >= maxPlugins)
        return nullptr;
    const auto& instance = hote.emplacements[static_cast<size_t> (e)].instance;
    if (instance == nullptr)
        return nullptr;
    const auto& params = instance->getParameters();
    return juce::isPositiveAndBelow (index, params.size()) ? params[index] : nullptr;
}

void Hote::Session::traiter (juce::AudioBuffer<float>& sortie, int debut, int n, const juce::MidiBuffer& notes,
                             const juce::Optional<juce::AudioPlayHead::PositionInfo>& position, double sampleRate,
                             bool effet) noexcept
{
    if (! active() || n <= 0)
        return;
    n = juce::jmin (n, tailleTranche);

    // Tete de lecture decalee au debut de la tranche.
    hote.tete.position = position;
    if (hote.tete.position.hasValue() && debut > 0)
    {
        auto& p = *hote.tete.position;
        if (const auto s = p.getTimeInSamples())
            p.setTimeInSamples (*s + debut);
        if (const auto t = p.getTimeInSeconds())
            p.setTimeInSeconds (*t + debut / sampleRate);
        if (const auto q = p.getPpqPosition(); q && p.getIsPlaying())
            p.setPpqPosition (*q + debut / sampleRate * p.getBpm().orFallback (120.0) / 60.0);
    }

    // Notes de la tranche, ramenees au debut de la tranche. Elles vont au premier plugin (l'instrument).
    hote.notesTranche.clear();
    hote.notesTranche.addEvents (notes, debut, n, -debut);

    auto& travail = hote.travail;
    for (int ch = 0; ch < maxCanaux; ++ch)
        juce::FloatVectorOperations::clear (travail.getWritePointer (ch), tailleTranche);

    // Biocycles FX : le son de la piste entre dans la chaine (mono : le meme sur les deux canaux).
    const int canauxSortie = sortie.getNumChannels();
    if (effet && canauxSortie > 0)
        for (int ch = 0; ch < 2; ++ch)
            juce::FloatVectorOperations::copy (travail.getWritePointer (ch), sortie.getReadPointer (juce::jmin (ch, canauxSortie - 1), debut), n);

    bool premier = true;
    for (auto& em : hote.emplacements)
    {
        if (em.instance == nullptr)
            continue;
        juce::AudioBuffer<float> vue (travail.getArrayOfWritePointers(), em.canaux, 0, n);
        // Canaux de sortie au-dela des entrees : le plugin les ecrit, on part de zero pour un instrument.
        if (premier)
            em.instance->processBlock (vue, hote.notesTranche);
        else
        {
            hote.midiVide.clear();
            em.instance->processBlock (vue, hote.midiVide);
        }
        premier = false;
    }

    // Securite : aucune valeur non finie ne sort de Courbes (en effet, le son d'origine reste alors en place).
    for (int ch = 0; ch < canauxSortie; ++ch)
    {
        const auto* src = travail.getReadPointer (juce::jmin (ch, 1));
        bool fini = true;
        for (int i = 0; i < n; ++i)
            fini = fini && std::isfinite (src[i]);
        if (! fini)
            continue;
        if (effet)
            sortie.copyFrom (ch, debut, src, n);
        else
            sortie.addFrom (ch, debut, src, n);
    }
}
