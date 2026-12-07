#include "Hote.h"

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

    void closeButtonPressed() override { setVisible (false); }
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
    return d.manufacturerName.containsIgnoreCase ("Droz") && d.name.containsIgnoreCase ("Courbes");
}

juce::Array<juce::File> Hote::paquetsDisponibles()
{
    if (paquetsLus)
        return paquets;
    paquetsLus = true;
    paquets.clear();
    for (auto* format : formats.getFormats())
    {
        if (format->getName() != "VST3")
            continue;
        const auto dossiers = format->getDefaultLocationsToSearch();
        for (int i = 0; i < dossiers.getNumPaths(); ++i)
        {
            const auto dossier = dossiers[i];
            if (! dossier.isDirectory())
                continue;
            for (const auto& entree : juce::RangedDirectoryIterator (dossier, true, "*.vst3", juce::File::findFilesAndDirectories))
            {
                const auto f = entree.getFile();
                if (f.getParentDirectory().hasFileExtension ("vst3") || f.getFileNameWithoutExtension().containsIgnoreCase ("Courbes"))
                    continue; // dans un paquet, ou Courbes lui-meme
                paquets.addIfNotAlreadyThere (f);
            }
        }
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

void Hote::preparerInstance (juce::AudioPluginInstance& p, int& canaux)
{
    p.enableAllBuses();
    p.setPlayHead (&tete);
    p.setRateAndBufferSizeDetails (sr, tailleTranche);
    p.prepareToPlay (sr, tailleTranche);
    canaux = juce::jlimit (1, maxCanaux, juce::jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels(), 2));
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
    if (instance == nullptr)
    {
        // Introuvable (desinstalle, autre machine) : on garde sa place, son nom et son etat dans le projet.
        retirer (e);
        em.description = d;
        em.decrit = true;
        if (etat != nullptr)
            em.etatGarde = *etat;
        ++versionChaine;
        return false;
    }

    if (etat != nullptr && etat->getSize() > 0)
        instance->setStateInformation (etat->getData(), static_cast<int> (etat->getSize()));
    int canaux = 2;
    preparerInstance (*instance, canaux);
    instance->addListener (this);

    std::unique_ptr<juce::AudioPluginInstance> ancienne;
    fenetres[static_cast<size_t> (e)].reset();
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
    fenetre = std::make_unique<FenetrePlugin> (editeur, instance.getName());
}

void Hote::fermerFenetres()
{
    for (auto& f : fenetres)
        f.reset();
}

void Hote::audioProcessorParameterChangeGestureBegin (juce::AudioProcessor* p, int index)
{
    for (int e = 0; e < maxPlugins; ++e)
        if (emplacements[static_cast<size_t> (e)].instance.get() == p)
        {
            toucheEmplacement = e;
            toucheParametre = index;
            ++compteurTouche;
            return;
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
            preparerInstance (*em.instance, em.canaux);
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
                             const juce::Optional<juce::AudioPlayHead::PositionInfo>& position, double sampleRate) noexcept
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

    // Securite : aucune valeur non finie ne sort de Courbes.
    const int canauxSortie = sortie.getNumChannels();
    for (int ch = 0; ch < canauxSortie; ++ch)
    {
        const auto* src = travail.getReadPointer (juce::jmin (ch, 1));
        bool fini = true;
        for (int i = 0; i < n; ++i)
            fini = fini && std::isfinite (src[i]);
        if (fini)
            sortie.addFrom (ch, debut, src, n);
    }
}
