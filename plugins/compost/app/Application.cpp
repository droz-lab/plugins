// Etape BC (CHAINE-7.md, question 1 a) : Compost en application autonome. La meme fenetre que le plugin (l'editeur),
// un chef seul, et sous elle une barre de transport puisqu'il n'y a pas d'hote : lecture, tempo, mesure, sortie MIDI
// vers un port du systeme, carte son (l'Ecoute comme son interne), export du cycle en fichier MIDI (tous les roles).
// Rien en ligne, aucun compte (regle 23) : les reglages restent dans un fichier de l'utilisateur.
//
//   Compost                          l'application
//   Compost --capture f.png [--echelle 0.75]  image de la fenetre (xvfb sous Linux), puis quitte
//   Compost --exporter f.mid [--tempo 120]    compose avec les reglages gardes, exporte le cycle, puis quitte

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/ui.h>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Transport.h"

#include <memory>


namespace compost_app
{
namespace m = droz::ui::metrics;
namespace c = droz::ui::colours;
inline juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }

// Les mesures proposees : numerateur, denominateur.
static constexpr int mesures[][2] = { { 2, 4 }, { 3, 4 }, { 4, 4 }, { 5, 4 }, { 6, 8 }, { 7, 8 }, { 12, 8 } };
static constexpr int nbMesures = static_cast<int> (std::size (mesures));

//==============================================================================
/** La barre de transport, sous la fenetre du plugin. Dessinee a la largeur de la page (1100) puis mise a la meme
    echelle que l'editeur. */
class Barre final : public juce::Component, private juce::Timer
{
public:
    static constexpr int hauteur = 56;

    Barre (PluginProcessor& p, Transport& t, juce::AudioDeviceManager& a) : plugin (p), transport (t), audio (a)
    {
        lecture.setClickingTogglesState (false);
        lecture.setTooltip (utf8 ("Lance ou arrête la lecture (barre d'espace). L'arrêt revient au début du morceau et coupe "
                                  "les notes. La sortie MIDI et l'Écoute suivent."));
        lecture.onClick = [this] { basculer(); };
        addAndMakeVisible (lecture);

        tempo.setSliderStyle (juce::Slider::LinearHorizontal);
        tempo.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, m::row);
        tempo.setRange (Transport::tempoMin, Transport::tempoMax, 1.0);
        tempo.setDoubleClickReturnValue (true, Transport::tempoDefaut);
        tempo.setValue (transport.tempoCourant(), juce::dontSendNotification);
        tempo.setTooltip (utf8 ("Le tempo, en noires par minute (30 à 300). Double-clic : 120."));
        tempo.onValueChange = [this] { transport.reglerTempo (tempo.getValue()); };
        addAndMakeVisible (tempo);

        for (int k = 0; k < nbMesures; ++k)
            mesure.addItem (juce::String (mesures[k][0]) + "/" + juce::String (mesures[k][1]), k + 1);
        mesure.setTooltip (utf8 ("La mesure du morceau : la batterie, les accents et la durée des cases la suivent. Défaut : 4/4."));
        mesure.onChange = [this]
        {
            const int k = mesure.getSelectedId() - 1;
            if (k >= 0 && k < nbMesures)
                transport.reglerMesure (mesures[k][0], mesures[k][1]);
        };
        addAndMakeVisible (mesure);

        sortie.setTooltip (utf8 ("Envoie chaque rôle sur un port MIDI du système, sur son canal : basse 1, accords 2, arpège 3, "
                                 "mélodie 4, nappe 5, contrechant 6, batterie 10. Un synthé, un autre logiciel, ou un "
                                 "bouclage (Windows MIDI Services, loopMIDI). Défaut : Coupée."));
        sortie.onChange = [this] { choisirSortie(); };
        addAndMakeVisible (sortie);

        carte.setTooltip (utf8 ("La carte son de l'Écoute (le son interne de Compost, réglé par « Écoute » en haut à droite)."));
        carte.onClick = [this] { ouvrirCarte(); };
        addAndMakeVisible (carte);

        exporter.setTooltip (utf8 ("Exporte le cycle en fichier MIDI : une piste par rôle posé et non muet, sur son canal, "
                                   "avec le tempo et la mesure."));
        exporter.onClick = [this] { lancerExport(); };
        addAndMakeVisible (exporter);

        setLookAndFeel (&look);
        releverSorties();
        relever();
        startTimerHz (15);
    }
    ~Barre() override
    {
        stopTimer();
        if (dialogue != nullptr)
            delete dialogue.getComponent();
        setLookAndFeel (nullptr);
    }

    void reglerMesure (int num, int den)
    {
        for (int k = 0; k < nbMesures; ++k)
            if (mesures[k][0] == num && mesures[k][1] == den)
                mesure.setSelectedId (k + 1, juce::sendNotificationSync);
        if (mesure.getSelectedId() == 0)
            mesure.setSelectedId (3, juce::sendNotificationSync);
    }
    void reglerTempo (double bpm) { tempo.setValue (bpm, juce::sendNotificationSync); }
    bool exigeCarte = true; // capture : pas de carte, le bouton reste dessine comme d'habitude

    void basculer()
    {
        if (transport.enLecture())
            transport.arreter();
        else
            transport.lancer();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (c::background);
        g.setColour (c::line);
        g.fillRect (0, 0, getWidth(), 1);
        g.setFont (droz::ui::caps (9.0f));
        g.setColour (c::dim);
        for (auto& [texte, controle] : libelles)
            g.drawText (droz::ui::upper (texte), controle->getBounds().withY (8).withHeight (14).expanded (16, 0),
                        juce::Justification::centred, false);
        // La position : mesure et temps, comme un DAW (1.1 au debut).
        const int num = transport.numerateur(), den = transport.denominateur();
        const double noiresParTemps = 4.0 / den, ppq = transport.positionNoires();
        const auto mesureCourante = static_cast<int> (std::floor (ppq / (noiresParTemps * num) + 1.0e-9));
        const auto temps = static_cast<int> (std::floor ((ppq - mesureCourante * noiresParTemps * num) / noiresParTemps + 1.0e-9));
        g.drawText ("POSITION", zonePosition.withY (8).withHeight (14), juce::Justification::centred, false);
        g.setColour (transport.enLecture() ? c::accent : c::text);
        g.setFont (droz::ui::body (15.0f));
        g.drawText (juce::String (mesureCourante + 1) + "." + juce::String (temps + 1), zonePosition, juce::Justification::centred, false);
    }

    void resized() override
    {
        const int y = 24;
        int x = m::margin;
        const auto poser = [&] (juce::Component& comp, int largeur, const char* libelle)
        {
            comp.setBounds (x, y, largeur, m::row);
            if (libelle != nullptr)
                libelles.push_back ({ utf8 (libelle), &comp });
            x += largeur + m::gap;
        };
        libelles.clear();
        poser (lecture, 96, "Transport");
        zonePosition = { x, y, 64, m::row };
        x += 64 + m::gap;
        poser (tempo, 200, "Tempo");
        poser (mesure, 76, "Mesure");
        poser (sortie, 260, "Sortie MIDI");
        int d = getWidth() - m::margin;
        exporter.setBounds (d - 132, y, 132, m::row);
        libelles.push_back ({ utf8 ("Fichier"), &exporter });
        d -= 132 + m::gap;
        carte.setBounds (d - 104, y, 104, m::row);
        libelles.push_back ({ utf8 ("Écoute"), &carte });
    }

private:
    void timerCallback() override
    {
        relever();
        if (++tics % 30 == 0) // toutes les deux secondes : un port branche ou debranche
            releverSorties();
        repaint (zonePosition.expanded (0, 20));
    }

    void relever()
    {
        const bool carteOuverte = audio.getCurrentAudioDevice() != nullptr || ! exigeCarte;
        lecture.setEnabled (carteOuverte);
        lecture.setTooltip (carteOuverte ? utf8 ("Lance ou arrête la lecture (barre d'espace). L'arrêt revient au début du morceau et coupe "
                                                 "les notes. La sortie MIDI et l'Écoute suivent.")
                                         : utf8 ("Aucune carte son ouverte : la lecture a besoin d'elle (elle donne le temps). "
                                                 "Choisis-en une avec « Carte son ». L'export marche sans."));
        const bool joue = transport.enLecture();
        lecture.setToggleState (joue, juce::dontSendNotification);
        lecture.setButtonText (joue ? utf8 ("Arrêt") : utf8 ("Lecture"));
    }

    void releverSorties()
    {
        const auto ports = PortVirtuel::portsDisponibles();
        const bool actif = plugin.apvts.getRawParameterValue ("port_virtuel")->load() > 0.5f;
        const auto choisi = plugin.portVirtuel.nomChoisi();
        auto liste = ports;
        if (choisi.isNotEmpty() && ! liste.contains (choisi))
            liste.add (choisi);
        if (liste != vus || actif != actifVu || sortie.getNumItems() == 0)
        {
            vus = liste;
            actifVu = actif;
            sortie.clear (juce::dontSendNotification);
            sortie.addItem (utf8 ("Coupée"), 1);
            for (int k = 0; k < vus.size(); ++k)
                sortie.addItem (ports.contains (vus[k]) ? vus[k] : vus[k] + utf8 (" (absent)"), k + 2);
        }
        const int index = vus.indexOf (choisi);
        sortie.setSelectedId (actif && index >= 0 ? index + 2 : 1, juce::dontSendNotification);
    }

    void choisirSortie()
    {
        const int id = sortie.getSelectedId();
        if (id <= 0)
            return;
        if (id >= 2 && id - 2 < vus.size())
            plugin.portVirtuel.choisir (vus[id - 2]);
        if (auto* param = plugin.apvts.getParameter ("port_virtuel"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (id >= 2 ? 1.0f : 0.0f);
            param->endChangeGesture();
        }
        actifVu = ! actifVu; // force le menu a se refaire
        releverSorties();
    }

    void ouvrirCarte()
    {
        auto selecteur = std::make_unique<juce::AudioDeviceSelectorComponent> (audio, 0, 0, 1, 2, false, false, true, false);
        selecteur->setSize (500, 360);
        selecteur->setLookAndFeel (&look);
        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (selecteur.release());
        o.dialogTitle = utf8 ("Carte son de l'Écoute");
        o.dialogBackgroundColour = c::background;
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = false;
        dialogue = o.launchAsync(); // ferme avec la barre : il parle a la carte son, detruite apres elle
    }

    void lancerExport()
    {
        const auto& table = plugin.tableAffichee();
        auto nom = table.cases > 0 ? PluginProcessor::nomDuClip (table, PluginProcessor::roleAccords).replace ("-Accords-", "-") : juce::String ("Compost");
        const auto depart = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (nom + ".mid");
        choix = std::make_unique<juce::FileChooser> (utf8 ("Exporter le cycle en MIDI"), depart, "*.mid");
        juce::Component::SafePointer<Barre> moi (this);
        choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting,
                            [moi] (const juce::FileChooser& f)
                            {
                                if (moi == nullptr)
                                    return;
                                auto cible = f.getResult();
                                if (cible == juce::File())
                                    return;
                                if (! cible.hasFileExtension ("mid"))
                                    cible = cible.withFileExtension ("mid");
                                juce::String erreur;
                                if (! moi->plugin.ecrireCycle (cible, moi->transport.tempoCourant(), erreur))
                                    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                                            utf8 ("Export"), erreur);
                            });
    }

    PluginProcessor& plugin;
    Transport& transport;
    juce::AudioDeviceManager& audio;
    droz::ui::LookAndFeel look;
    juce::TextButton lecture { utf8 ("Lecture") };
    juce::Slider tempo;
    juce::ComboBox mesure;
    juce::ComboBox sortie;
    juce::TextButton carte { utf8 ("Carte son") };
    juce::TextButton exporter { utf8 ("Exporter MIDI") };
    std::vector<std::pair<juce::String, juce::Component*>> libelles;
    juce::Rectangle<int> zonePosition;
    juce::StringArray vus;
    bool actifVu = false;
    int tics = 0;
    std::unique_ptr<juce::FileChooser> choix;
    juce::Component::SafePointer<juce::DialogWindow> dialogue;
};

//==============================================================================
/** Le contenu de la fenetre : l'editeur du plugin en haut, la barre dessous, a la meme echelle. Suit la taille de
    l'editeur (son coin et ses cases Taille). */
class Contenu final : public juce::Component, private juce::ComponentListener
{
public:
    Contenu (PluginProcessor& p, Transport& t, juce::AudioDeviceManager& a) : barre (p, t, a)
    {
        editeur.reset (p.createEditorAndMakeActive());
        addAndMakeVisible (*editeur);
        addAndMakeVisible (barre);
        editeur->addComponentListener (this);
        suivre();
    }
    ~Contenu() override
    {
        if (editeur != nullptr)
        {
            editeur->removeComponentListener (this);
            if (auto* p = editeur->getAudioProcessor())
                p->editorBeingDeleted (editeur.get());
        }
        editeur = nullptr;
    }

    PluginEditor* editeurCompost() const noexcept { return dynamic_cast<PluginEditor*> (editeur.get()); }
    Barre& laBarre() noexcept { return barre; }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::spaceKey)
        {
            barre.basculer();
            return true;
        }
        return false;
    }

private:
    void componentMovedOrResized (juce::Component&, bool, bool wasResized) override
    {
        if (wasResized)
            suivre();
    }
    void suivre()
    {
        const int l = editeur->getWidth(), h = editeur->getHeight();
        const float e = static_cast<float> (l) / static_cast<float> (PluginEditor::largeurBase);
        const int hb = juce::roundToInt (static_cast<float> (Barre::hauteur) * e);
        editeur->setTopLeftPosition (0, 0);
        barre.setTransform ({});
        barre.setBounds (0, 0, PluginEditor::largeurBase, Barre::hauteur);
        barre.setTransform (juce::AffineTransform::scale (e).translated (0.0f, static_cast<float> (h)));
        setSize (l, h + hb);
    }

    std::unique_ptr<juce::AudioProcessorEditor> editeur;
    Barre barre;
};

//==============================================================================
class Fenetre final : public juce::DocumentWindow
{
public:
    Fenetre (Contenu* contenu, std::function<void()> fermer)
        : juce::DocumentWindow ("Compost", c::background, juce::DocumentWindow::allButtons), quandFermer (std::move (fermer))
    {
        setUsingNativeTitleBar (true);
        setResizable (false, false); // le coin de l'editeur regle la taille
        setContentOwned (contenu, true);
        centreWithSize (getWidth(), getHeight());
    }
    void closeButtonPressed() override { quandFermer(); }

private:
    std::function<void()> quandFermer;
};

//==============================================================================
class Application final : public juce::JUCEApplication, private juce::Timer
{
public:
    const juce::String getApplicationName() override { return "Compost"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String& ligne) override
    {
        const auto args = juce::StringArray::fromTokens (ligne, true);
        juce::PropertiesFile::Options o;
        o.applicationName = "Compost";
        o.folderName = "Droz";
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
        reglages = std::make_unique<juce::PropertiesFile> (o);

        plugin.reset (dynamic_cast<PluginProcessor*> (createPluginFilter()));
        if (plugin == nullptr)
        {
            quit();
            return;
        }
        plugin->autonome = true;
        restaurer();
        moteur = std::make_unique<Moteur> (*plugin, transport);

        const auto valeurApres = [&args] (const char* cle) { const int i = args.indexOf (cle); return i >= 0 && i + 1 < args.size() ? args[i + 1].unquoted() : juce::String(); };
        if (args.contains ("--exporter"))
        {
            exporterEtQuitter (juce::File::getCurrentWorkingDirectory().getChildFile (valeurApres ("--exporter")),
                               valeurApres ("--tempo").getDoubleValue());
            return;
        }

        auto* contenu = new Contenu (*plugin, transport, audio);
        contenu->laBarre().reglerTempo (reglages->getDoubleValue ("tempo", Transport::tempoDefaut));
        contenu->laBarre().reglerMesure (reglages->getIntValue ("mesure_num", 4), reglages->getIntValue ("mesure_den", 4));
        if (args.contains ("--capture"))
        {
            const float e = args.contains ("--echelle") ? valeurApres ("--echelle").getFloatValue() : 1.0f;
            if (auto* ed = contenu->editeurCompost())
                ed->choisirEchelle (e > 0.0f ? e : 1.0f);
            contenu->laBarre().exigeCarte = false;
            fenetre = std::make_unique<Fenetre> (contenu, [this] { systemRequestedQuit(); });
            fenetre->setVisible (true);
            capture = juce::File::getCurrentWorkingDirectory().getChildFile (valeurApres ("--capture"));
            juce::Desktop::getInstance().getMainMouseSource().setScreenPosition ({ 0.0f, 0.0f }); // pas d'info-bulle sur l'image
            moteur->preparer (48000.0, 512); // sans carte son : le chef compose quand meme
            startTimer (2500);
            return;
        }

        const auto audioGarde = reglages->getXmlValue ("audio");
        const auto erreur = audio.initialise (0, 2, audioGarde.get(), true);
        if (erreur.isNotEmpty())
            juce::Logger::writeToLog ("Compost : carte son : " + erreur);
        audio.addAudioCallback (moteur.get());
        if (audio.getCurrentAudioDevice() == nullptr)
            moteur->preparer (48000.0, 512); // pas de carte : la fenetre compose et exporte quand meme

        fenetre = std::make_unique<Fenetre> (contenu, [this] { systemRequestedQuit(); });
        fenetre->setVisible (true);
        contenu->setWantsKeyboardFocus (true);
        contenu->grabKeyboardFocus();
        startTimer (60 * 1000); // sauvegarde de secours, toutes les minutes
    }

    void shutdown() override
    {
        stopTimer();
        if (plugin != nullptr && capture == juce::File() && exportVise == juce::File())
            sauver();
        audio.removeAudioCallback (moteur.get());
        audio.closeAudioDevice();
        fenetre = nullptr; // l'editeur avant le plugin
        moteur = nullptr;
        plugin = nullptr;
        reglages = nullptr;
    }

    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted (const juce::String&) override {}

private:
    void timerCallback() override
    {
        if (exportVise != juce::File())
        {
            essayerExport();
            return;
        }
        if (capture != juce::File())
        {
            stopTimer();
            if (fenetre != nullptr)
                if (auto* contenu = fenetre->getContentComponent())
                {
                    const auto image = contenu->createComponentSnapshot (contenu->getLocalBounds(), true, 1.0f);
                    capture.getParentDirectory().createDirectory();
                    capture.deleteFile();
                    juce::FileOutputStream flux (capture);
                    juce::PNGImageFormat png;
                    if (! flux.openedOk() || ! png.writeImageToStream (image, flux))
                        setApplicationReturnValue (1);
                }
            quit();
            return;
        }
        sauver();
    }

    /** Reglages gardes : l'etat du plugin, le tempo, la mesure, la carte son. Premier lancement : l'Ecoute a 80 % et
        "Tous les roles" (sinon on n'entendrait rien). Toujours un chef. */
    void restaurer()
    {
        const auto etat = reglages->getValue ("etat");
        juce::MemoryBlock bloc;
        if (etat.isNotEmpty() && bloc.fromBase64Encoding (etat) && bloc.getSize() > 0)
            plugin->setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        else
        {
            regler ("temoin", 80.0f);
            regler ("sortie", 1.0f);
        }
        regler ("mode", 0.0f);
    }
    void regler (const char* id, float valeur)
    {
        if (auto* p = plugin->apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (valeur));
    }
    void sauver()
    {
        juce::MemoryBlock bloc;
        plugin->getStateInformation (bloc);
        reglages->setValue ("etat", bloc.toBase64Encoding());
        reglages->setValue ("tempo", transport.tempoCourant());
        reglages->setValue ("mesure_num", transport.numerateur());
        reglages->setValue ("mesure_den", transport.denominateur());
        if (const auto xml = audio.createStateXml())
            reglages->setValue ("audio", xml.get());
        reglages->saveIfNeeded();
    }

    void exporterEtQuitter (const juce::File& cible, double bpm)
    {
        exportVise = cible;
        exportTempo = bpm > 0.0 ? bpm : reglages->getDoubleValue ("tempo", Transport::tempoDefaut);
        transport.reglerMesure (reglages->getIntValue ("mesure_num", 4), reglages->getIntValue ("mesure_den", 4));
        moteur->preparer (48000.0, 512);
        plugin->setNonRealtime (true); // rien vers le port MIDI pendant l'export
        moteur->bloc (512); // la mesure arrive au plugin avant que le chef compose
        startTimer (50); // la boucle de messages tourne : le chef compose, la minuterie du plugin suit
    }
    // Quelques blocs a l'arret : la signature arrive au plugin, le chef compose sur son fil ; puis l'export.
    void essayerExport()
    {
        moteur->bloc (512);
        juce::String erreur;
        // La table doit etre composee sur la mesure gardee (une table de l'etat d'avant le premier bloc est en 4/4).
        plugin->rafraichirTableAffichee();
        const bool memeMesure = std::abs (plugin->tableAffichee().mesureLignes - plugin->vuMesureNoires.load()) < 1.0e-9;
        const bool fait = memeMesure && plugin->tableAffichee().cases > 0 && plugin->ecrireCycle (exportVise, exportTempo, erreur);
        if (! fait && ++essaisExport < 200)
            return;
        stopTimer();
        if (! fait)
        {
            const auto message = "Compost : export impossible. " + erreur;
            std::fprintf (stderr, "%s\n", message.toRawUTF8());
            // Sous Windows l'application n'a pas de console : le message va aussi a cote du fichier vise.
            exportVise.withFileExtension ("txt").replaceWithText (message);
        }
        setApplicationReturnValue (fait ? 0 : 1);
        quit();
    }

    std::unique_ptr<juce::PropertiesFile> reglages;
    std::unique_ptr<PluginProcessor> plugin;
    Transport transport;
    std::unique_ptr<Moteur> moteur;
    juce::AudioDeviceManager audio;
    std::unique_ptr<Fenetre> fenetre;
    juce::File capture;
    juce::File exportVise;
    double exportTempo = Transport::tempoDefaut;
    int essaisExport = 0;
};

} // namespace compost_app

START_JUCE_APPLICATION (compost_app::Application)
