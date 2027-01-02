// Etape BC (CHAINE-7.md, question 1 a) : Compost en application autonome. La meme fenetre que le plugin (l'editeur),
// un chef seul, et sous elle une barre de transport puisqu'il n'y a pas d'hote : lecture, tempo, mesure, sortie MIDI
// vers un port du systeme, carte son (l'Ecoute comme son interne), export du cycle en fichier MIDI (tous les roles).
// Rien en ligne, aucun compte (regle 23) : les reglages restent dans un fichier de l'utilisateur.
//
//   Compost                          l'application
//   Compost --capture f.png [--echelle 0.75]  image de la fenetre (xvfb sous Linux), puis quitte
//   Compost --exporter f.mid [--tempo 120]    compose avec les reglages gardes, exporte le cycle, puis quitte
//   Compost [--ouvrir] f.json | f.txt         ouvre une recette ou une grille au lancement (etape BD ; avec --capture :
//                                             l'image apres ouverture)

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/ui.h>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Fichiers.h"
#include "Transport.h"

#include <cstring>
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
/** La barre de transport, sous la fenetre du plugin. Dessinee a la largeur de la page (PluginEditor::largeurBase) puis mise a la meme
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
                                 "mélodie 4, nappe 5, contrechant 6, FX 8, batterie 10. Un synthé, un autre logiciel, ou un "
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

        // Etape BD : grille texte et recette, ouvertes et enregistrees (aussi par glisser-deposer sur la fenetre).
        ouvrirB.setTooltip (utf8 ("Ouvre une grille texte (.txt, « i VI | III VII ») ou une recette (.json) : elle devient le "
                                  "cycle et les réglages du chef. Un clip MIDI (.mid) retouché dans Live : ses notes reprennent "
                                  "leur rôle et le reste se refait autour. On peut aussi glisser le fichier sur la fenêtre."));
        ouvrirB.onClick = [this] { lancerOuverture(); };
        addAndMakeVisible (ouvrirB);
        enregistrerB.setTooltip (utf8 ("Enregistre la grille du cycle joué (.txt) ou la recette du chef (.json, avec le tempo "
                                       "et la mesure), relisibles par Compost et par sa ligne de commande."));
        enregistrerB.onClick = [this] { lancerEnregistrement(); };
        addAndMakeVisible (enregistrerB);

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
        g.setFont (droz::ui::policeLibelle (9.0f));
        g.setColour (c::dim);
        for (auto& [texte, zone] : libelles)
            g.drawText (droz::ui::libelle (texte), zone.withY (8).withHeight (14).expanded (16, 0), juce::Justification::centred, false);
        // La position : mesure et temps, comme un DAW (1.1 au debut).
        const int num = transport.numerateur(), den = transport.denominateur();
        const double noiresParTemps = 4.0 / den, ppq = transport.positionNoires();
        const auto mesureCourante = static_cast<int> (std::floor (ppq / (noiresParTemps * num) + 1.0e-9));
        const auto temps = static_cast<int> (std::floor ((ppq - mesureCourante * noiresParTemps * num) / noiresParTemps + 1.0e-9));
        g.drawText ("Position", zonePosition.withY (8).withHeight (14), juce::Justification::centred, false);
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
                libelles.push_back ({ utf8 (libelle), comp.getBounds() });
            x += largeur + m::gap;
        };
        libelles.clear();
        poser (lecture, 96, "Transport");
        zonePosition = { x, y, 64, m::row };
        x += 64 + m::gap;
        poser (tempo, 156, "Tempo");
        poser (mesure, 72, "Mesure");
        poser (sortie, 200, "Sortie MIDI");
        // A droite : Ecoute, puis Fichier (Ouvrir, Enregistrer, Exporter MIDI) sous un seul intitule.
        int d = getWidth() - m::margin;
        exporter.setBounds (d - 116, y, 116, m::row);
        d -= 116 + m::gap;
        enregistrerB.setBounds (d - 96, y, 96, m::row);
        d -= 96 + m::gap;
        ouvrirB.setBounds (d - 72, y, 72, m::row);
        libelles.push_back ({ utf8 ("Fichier"), ouvrirB.getBounds().getUnion (exporter.getBounds()) });
        d -= 72 + m::gap;
        carte.setBounds (d - 96, y, 96, m::row);
        libelles.push_back ({ utf8 ("Écoute"), carte.getBounds() });
    }

    /** Etape BD : ouvre une grille (.txt) ou une recette (.json) sur le chef ; la recette pose aussi son tempo et sa
        mesure. Un refus ou ce qui n'a pas ete repris s'affiche. Vrai si le fichier a ete applique. */
    bool ouvrirFichier (const juce::File& f, bool afficher = true)
    {
        auto o = ouvrir (plugin, f);
        if (o.ok && o.transport)
        {
            juce::StringArray pas;
            if (o.tempo < Transport::tempoMin || o.tempo > Transport::tempoMax)
                pas.add (utf8 ("le tempo ") + juce::String (o.tempo) + utf8 (" (borné à 30-300)"));
            reglerTempo (juce::jlimit (Transport::tempoMin, Transport::tempoMax, static_cast<double> (o.tempo)));
            bool connue = false;
            for (const auto& mm : mesures)
                connue = connue || (mm[0] == o.num && mm[1] == o.den);
            if (connue)
                reglerMesure (o.num, o.den);
            else
                pas.add (utf8 ("la mesure ") + juce::String (o.num) + "/" + juce::String (o.den) + utf8 (" (absente de la liste)"));
            if (! pas.isEmpty())
                o.message = (o.message.isEmpty() ? utf8 ("Recette ouverte. Pas repris : ") : o.message.dropLastCharacters (1) + " ; ")
                            + pas.joinIntoString (" ; ") + ".";
        }
        if (o.ok)
            dernier = f;
        if (afficher && o.message.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (o.ok ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                                                    o.ok ? utf8 ("Ouvert") : utf8 ("Ouverture"), o.message);
        else if (! afficher && o.message.isNotEmpty())
            juce::Logger::writeToLog ("Compost : " + o.message);
        return o.ok;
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

    juce::File dossierDepart() const
    {
        return dernier != juce::File() ? dernier.getParentDirectory()
                                       : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    }

    void lancerOuverture()
    {
        choix = std::make_unique<juce::FileChooser> (utf8 ("Ouvrir une grille, une recette ou un clip"), dossierDepart(), "*.txt;*.json;*.mid;*.midi");
        juce::Component::SafePointer<Barre> moi (this);
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                            [moi] (const juce::FileChooser& f)
                            {
                                if (moi != nullptr && f.getResult() != juce::File())
                                    moi->ouvrirFichier (f.getResult());
                            });
    }

    void lancerEnregistrement()
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&look);
        menu.addItem (1, utf8 ("Recette (.json) : tous les réglages du chef, tempo et mesure"));
        menu.addItem (2, utf8 ("Grille texte (.txt) : le cycle en degrés"));
        juce::Component::SafePointer<Barre> moi (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&enregistrerB),
                            [moi] (int r)
                            {
                                if (moi != nullptr && r > 0)
                                    moi->choisirEnregistrement (r == 1 ? "json" : "txt");
                            });
    }

    void choisirEnregistrement (const char* extension)
    {
        const auto& table = plugin.tableAffichee();
        auto nom = table.cases > 0 ? PluginProcessor::nomDuClip (table, PluginProcessor::roleAccords).replace ("-Accords-", "-") : juce::String ("Compost");
        const auto depart = dossierDepart().getChildFile (nom).withFileExtension (extension);
        choix = std::make_unique<juce::FileChooser> (std::strcmp (extension, "json") == 0 ? utf8 ("Enregistrer la recette")
                                                                                         : utf8 ("Enregistrer la grille"),
                                                     depart, juce::String ("*.") + extension);
        juce::Component::SafePointer<Barre> moi (this);
        const juce::String ext (extension);
        choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting,
                            [moi, ext] (const juce::FileChooser& f)
                            {
                                if (moi == nullptr || f.getResult() == juce::File())
                                    return;
                                auto cible = f.getResult();
                                if (! cible.hasFileExtension (ext))
                                {
                                    cible = cible.withFileExtension (ext);
                                    if (cible.exists()) // le dialogue n'a pas pu demander pour ce nom-la
                                    {
                                        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, utf8 ("Enregistrement"),
                                                                                utf8 ("« ") + cible.getFileName()
                                                                                    + utf8 (" » existe déjà : rien n'est écrasé. Choisis-le dans la liste ou "
                                                                                            "donne un autre nom."));
                                        return;
                                    }
                                }
                                juce::String erreur, avertissement;
                                if (enregistrer (moi->plugin, cible, moi->transport.tempoCourant(), moi->transport.numerateur(),
                                                 moi->transport.denominateur(), erreur, &avertissement))
                                {
                                    moi->dernier = cible;
                                    if (avertissement.isNotEmpty())
                                        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                                                utf8 ("Enregistrement"), avertissement);
                                }
                                else
                                    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                                            utf8 ("Enregistrement"), erreur);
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
    juce::TextButton ouvrirB { utf8 ("Ouvrir") };
    juce::TextButton enregistrerB { utf8 ("Enregistrer") };
    juce::File dernier; // le dernier fichier ouvert ou enregistre : les dialogues partent de son dossier
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> libelles;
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
class Contenu final : public juce::Component, public juce::FileDragAndDropTarget, private juce::ComponentListener
{
public:
    Contenu (PluginProcessor& p, Transport& t, juce::AudioDeviceManager& a) : barre (p, t, a)
    {
        editeur.reset (p.createEditorAndMakeActive());
        addAndMakeVisible (*editeur);
        addAndMakeVisible (barre);
        editeur->addComponentListener (this);
        if (auto* ed = editeurCompost())
        {
            // La barre compte dans la hauteur ; reduit avant que la fenetre se centre, sa barre de titre reste a l'ecran.
            ed->fenetreHote().enPlus = static_cast<float> (Barre::hauteur) / static_cast<float> (PluginEditor::hauteurBase);
            if (const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            {
                const float tient = droz::ui::echelleQuiTient (d->userBounds.toNearestInt(), PluginEditor::largeurBase, PluginEditor::hauteurBase + Barre::hauteur);
                if (ed->echelle() > tient)
                    ed->choisirEchelle (tient);
            }
        }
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

    // Etape BD : une grille (.txt) ou une recette (.json) glissee sur la fenetre s'ouvre (un clip .mid : message).
    bool isInterestedInFileDrag (const juce::StringArray& fichiers) override
    {
        for (const auto& f : fichiers) // pas les .mid : le clip que l'editeur exporte par glisser passe aussi par ici
            if (const auto g = genreDe (juce::File (f)); g == Genre::grille || g == Genre::recette)
                return true;
        return false;
    }
    void fileDragEnter (const juce::StringArray&, int, int) override { survol = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { survol = false; repaint(); }
    void filesDropped (const juce::StringArray& fichiers, int, int) override
    {
        survol = false;
        repaint();
        for (const auto& f : fichiers)
            if (const auto g = genreDe (juce::File (f)); g == Genre::grille || g == Genre::recette)
            {
                barre.ouvrirFichier (juce::File (f));
                return;
            }
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! survol)
            return;
        g.setColour (c::accent);
        g.drawRect (getLocalBounds(), 3);
    }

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
    bool survol = false; // un fichier est tenu au-dessus de la fenetre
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
        // Etape BD : "--ouvrir f", ou un fichier seul (Ouvrir avec... du systeme), apres les reglages gardes.
        {
            auto aOuvrir = valeurApres ("--ouvrir");
            if (aOuvrir.isEmpty() && args.size() == 1 && genreDe (juce::File::getCurrentWorkingDirectory().getChildFile (args[0].unquoted())) != Genre::inconnu)
                aOuvrir = args[0].unquoted();
            if (aOuvrir.isNotEmpty())
                fichierLancement = juce::File::getCurrentWorkingDirectory().getChildFile (aOuvrir);
        }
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
            if (fichierLancement != juce::File())
                contenu->laBarre().ouvrirFichier (fichierLancement, false);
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
        if (fichierLancement != juce::File())
            contenu->laBarre().ouvrirFichier (fichierLancement);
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
    // Mac : "Ouvrir avec", double-clic ou depot sur l'icone arrivent ici (etape BD).
    void anotherInstanceStarted (const juce::String& ligne) override
    {
        const auto f = juce::File::getCurrentWorkingDirectory().getChildFile (ligne.unquoted().trim());
        const auto g = genreDe (f);
        if (fenetre != nullptr && (g == Genre::grille || g == Genre::recette) && f.existsAsFile())
            if (auto* contenu = dynamic_cast<Contenu*> (fenetre->getContentComponent()))
                contenu->laBarre().ouvrirFichier (f);
    }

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
    juce::File fichierLancement; // etape BD : grille ou recette a ouvrir au lancement
    juce::File exportVise;
    double exportTempo = Transport::tempoDefaut;
    int essaisExport = 0;
};

} // namespace compost_app

START_JUCE_APPLICATION (compost_app::Application)
