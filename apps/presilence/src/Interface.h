// Droz Pre-Silence : la fenetre. Habillage Droz (droz::ui) seulement. Fiche : apps/presilence/FICHE.md.
#pragma once

#include "Moteur.h"

#include <droz/ui.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace presilence
{
// Apercu du debut du fichier ecrit : les 2 premieres secondes, silence compris. Calcule hors du fil de la fenetre.
struct Apercu
{
    std::vector<float> crete;  // une valeur 0..1 par colonne
    double duree = 2.0;        // secondes montrees
    double silence = 0.0;      // secondes de silence en tete
    juce::String nom;
};

inline Apercu calculerApercu (const juce::File& fichier, double silenceSecondes, int colonnes = 480)
{
    Apercu a;
    a.nom = fichier.getFileName();
    a.silence = silenceSecondes;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (fichier.createInputStream().release(), true));
    if (r == nullptr || r->lengthInSamples <= 0)
        return a;
    a.duree = juce::jmax (2.0, silenceSecondes + 1.0);
    const auto total = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (a.duree * r->sampleRate));
    juce::AudioBuffer<float> b ((int) r->numChannels, total);
    r->read (&b, 0, total, 0, true, true);
    const double parColonne = a.duree * r->sampleRate / colonnes;
    a.crete.assign ((size_t) colonnes, 0.0f);
    for (int c = 0; c < colonnes; ++c)
    {
        const int debut = (int) (c * parColonne);
        const int fin = juce::jmin (total, (int) ((c + 1) * parColonne));
        float m = 0.0f;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = debut; i < fin; ++i)
                m = juce::jmax (m, std::abs (b.getSample (ch, i)));
        a.crete[(size_t) c] = juce::jmin (1.0f, m);
    }
    return a;
}

// Le visuel : le debut du fichier, le silence ajoute en orange (c'est le reglage), l'audio en blanc.
class Visuel final : public droz::ui::Visual
{
public:
    void montrer (Apercu a) { apercu = std::move (a); }
    void survol (bool s) { survole = s; }
    void prets (int n) { enAttente = n; }
    void avancement (float p, const juce::String& nom)
    {
        progres = p;
        enCours = nom;
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> zone, double) override
    {
        using namespace droz::ui;
        auto z = zone.reduced (16.0f, 12.0f);

        if (survole)
        {
            g.setColour (colours::accent);
            g.drawRoundedRectangle (zone.reduced (2.0f), metrics::corner, metrics::stroke);
        }

        if (apercu.crete.empty())
        {
            g.setColour (colours::line);
            const float dash[] = { 6.0f, 6.0f };
            juce::Path cadre;
            cadre.addRoundedRectangle (z, metrics::corner);
            juce::Path pointilles;
            juce::PathStrokeType (1.0f).createDashedStroke (pointilles, cadre, dash, 2);
            g.fillPath (pointilles);
            g.setColour (survole ? colours::text : colours::dim);
            g.setFont (caps (10.0f));
            g.drawText (upper (enAttente > 0 ? juce::String (enAttente) + fr (enAttente > 1 ? " fichiers prêts · règle puis Print" : " fichier prêt · règle puis Print")
                                             : fr ("Glisse tes WAV ici")),
                        z, juce::Justification::centred);
        }
        else
        {
            auto bas = z.removeFromBottom (16.0f);
            const float milieu = z.getCentreY();
            const float demi = z.getHeight() * 0.5f;
            const auto n = (int) apercu.crete.size();
            const float xSilence = z.getX() + (float) (apercu.silence / apercu.duree) * z.getWidth();

            // Audio : une barre par colonne, en blanc.
            g.setColour (colours::text.withAlpha (0.85f));
            for (int c = 0; c < n; ++c)
            {
                const float x = z.getX() + z.getWidth() * (float) c / (float) n;
                if (x < xSilence)
                    continue;
                const float h = juce::jmax (1.0f, apercu.crete[(size_t) c] * demi);
                g.fillRect (x, milieu - h, juce::jmax (1.0f, z.getWidth() / (float) n), 2.0f * h);
            }
            // Silence : trait plat orange et accolade.
            g.setColour (colours::accent);
            g.fillRect (z.getX(), milieu - 1.0f, xSilence - z.getX(), metrics::stroke);
            if (apercu.silence > 0.0)
            {
                g.fillRect (z.getX(), z.getY(), 1.0f, z.getHeight());
                g.fillRect (xSilence, z.getY(), 1.0f, z.getHeight());
                g.setFont (body (13.0f));
                g.drawText (juce::String (juce::roundToInt (apercu.silence * 1000.0)) + " ms",
                            juce::Rectangle<float> (z.getX(), z.getY(), juce::jmax (60.0f, xSilence - z.getX()), 18.0f),
                            juce::Justification::centred);
            }
            // Repere du temps et nom du fichier.
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText (apercu.nom, bas, juce::Justification::centredLeft, true);
            g.drawText (fr ("début du fichier, ") + juce::String (apercu.duree, 1).replace (".", ",") + " s",
                        bas, juce::Justification::centredRight);
        }

        if (enCours.isNotEmpty())
        {
            auto barre = zone.removeFromBottom (3.0f);
            g.setColour (colours::line);
            g.fillRect (barre);
            g.setColour (colours::accent);
            g.fillRect (barre.withWidth (barre.getWidth() * progres));
        }
    }

private:
    Apercu apercu;
    bool survole = false;
    int enAttente = 0;
    float progres = 0.0f;
    juce::String enCours;
};

struct Options
{
    bool synchrone = false; // captures : traitement sur place, aucun reglage lu ni ecrit
};

class Fenetre final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit Fenetre (const Options& o) : options (o)
    {
        if (! options.synchrone)
        {
            juce::PropertiesFile::Options p;
            p.applicationName = "DrozPreSilence";
            p.folderName = "Droz";
            p.filenameSuffix = ".settings";
            p.osxLibrarySubFolder = "Application Support";
            reglagesFichier = std::make_unique<juce::PropertiesFile> (p);
            reglages.silenceMs = reglagesFichier->getIntValue ("silence_ms", 200);
            reglages.resolution = reglagesFichier->getIntValue ("resolution", 0);
            reglages.frequence = reglagesFichier->getDoubleValue ("frequence", 0.0);
            reglages.dither = reglagesFichier->getBoolValue ("dither", true);
        }

        addAndMakeVisible (visuel);

        silence.slider.setRange (0.0, silenceMax, 1.0);
        silence.slider.setSkewFactorFromMidPoint (400.0);
        silence.slider.setDoubleClickReturnValue (true, 200.0);
        silence.slider.setValue (reglages.silenceMs, juce::dontSendNotification);
        silence.slider.onValueChange = [this] { reglages.silenceMs = (int) silence.slider.getValue(); garder(); };
        addAndMakeVisible (silence);

        resolution.addItem (fr ("Comme l'original"), 1);
        resolution.addItem ("16 bits", 2);
        resolution.addItem ("24 bits", 3);
        resolution.addItem ("32 bits flottant", 4);
        for (int i = 0; i < 4; ++i)
            if (resolutions[i] == reglages.resolution)
                resolution.setSelectedId (i + 1, juce::dontSendNotification);
        resolution.setTooltip (fr ("Résolution du fichier écrit. « Comme l'original » : aucun changement."));
        resolution.onChange = [this] { reglages.resolution = resolutions[juce::jmax (0, resolution.getSelectedId() - 1)]; garder(); };
        addAndMakeVisible (resolution);

        frequence.addItem (fr ("Comme l'original"), 1);
        frequence.addItem ("44,1 kHz", 2);
        frequence.addItem ("48 kHz", 3);
        frequence.addItem ("88,2 kHz", 4);
        frequence.addItem ("96 kHz", 5);
        for (int i = 0; i < 5; ++i)
            if (juce::exactlyEqual (frequences[i], reglages.frequence))
                frequence.setSelectedId (i + 1, juce::dontSendNotification);
        frequence.setTooltip (fr ("Fréquence d'échantillonnage du fichier écrit. Si elle change, le son est rééchantillonné (r8brain, qualité mastering)."));
        frequence.onChange = [this] { reglages.frequence = frequences[juce::jmax (0, frequence.getSelectedId() - 1)]; garder(); };
        addAndMakeVisible (frequence);

        dither.setButtonText ("Dither");
        dither.setToggleState (reglages.dither, juce::dontSendNotification);
        dither.setTooltip (fr ("Ajoute un bruit de dither TPDF quand le fichier doit être réarrondi (résolution plus basse ou fréquence changée). Le silence reste à zéro."));
        dither.onClick = [this] { reglages.dither = dither.getToggleState(); garder(); };
        addAndMakeVisible (dither);

        choisir.setButtonText (fr ("Choisir…"));
        choisir.setTooltip (fr ("Ajouter un ou plusieurs WAV à la liste. Les fichiers écrits vont à côté des originaux, qui ne sont jamais modifiés."));
        choisir.onClick = [this] { ouvrirSelecteur(); };
        addAndMakeVisible (choisir);

        print.setButtonText ("Print");
        print.setTooltip (fr ("Écrit les fichiers de la liste avec les réglages du moment (Entrée). Rien n'est écrit avant."));
        print.onClick = [this] { imprimer(); };
        addAndMakeVisible (print);

        vider.setButtonText ("Vider");
        vider.setTooltip (fr ("Retire tous les fichiers de la liste, sans rien écrire."));
        vider.onClick = [this] { aImprimer.clear(); majBoutons(); repaint(); };
        addAndMakeVisible (vider);
        majBoutons();
        setWantsKeyboardFocus (true);

        silence.slider.setTooltip (fr ("Silence ajouté avant l'audio, en millisecondes. Double-clic : 200 ms."));

        setLookAndFeel (&lnf); // apres avoir ajoute les controles (docs/PIEGES.md)
        tooltips = std::make_unique<juce::TooltipWindow> (this, 600);

        const int l = reglagesFichier != nullptr ? reglagesFichier->getIntValue ("largeur", 640) : 640;
        const int h = reglagesFichier != nullptr ? reglagesFichier->getIntValue ("hauteur", 480) : 480;
        setSize (juce::jlimit (560, 2400, l), juce::jlimit (440, 2000, h));
    }

    ~Fenetre() override
    {
        stop = true;
        pool.removeAllJobs (true, 30000);
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace droz::ui;
        g.fillAll (colours::background);
        auto zone = drawHeader (g, getLocalBounds(), "Pre-Silence", DROZ_PRESILENCE_VERSION_TEXTE);
        drawFooter (g, zone, pied);

        g.setColour (colours::dim);
        g.setFont (caps (9.0f));
        for (auto* c : { (juce::Component*) &resolution, (juce::Component*) &frequence })
            g.drawText (upper (c == &resolution ? fr ("Résolution") : fr ("Fréquence")),
                        c->getBounds().translated (0, -18).withHeight (14), juce::Justification::centredLeft);

        const auto interieur = drawPanel (g, zoneJournal, "Fichiers");
        g.setFont (body (13.0f));
        auto ligne = interieur.withHeight (20);
        if (journal.isEmpty() && aImprimer.isEmpty())
        {
            g.setColour (colours::dim);
            g.drawText (fr ("Rien encore. Glisse des WAV : ils attendent ici, puis Print les écrit."), ligne, juce::Justification::centredLeft, true);
        }
        for (auto& f : aImprimer)
        {
            if (ligne.getBottom() > interieur.getBottom())
                break;
            g.setColour (colours::text);
            g.drawText (f.getFileName(), ligne, juce::Justification::centredLeft, true);
            g.setColour (colours::dim);
            g.drawText (fr ("en attente"), ligne, juce::Justification::centredRight, true);
            ligne.translate (0, 20);
        }
        for (int i = journal.size(); --i >= 0;)
        {
            if (ligne.getBottom() > interieur.getBottom())
                break;
            const bool reussi = journal[i].startsWith ("+");
            g.setColour (reussi ? colours::ok : colours::text);
            g.drawText (journal[i].substring (1), ligne, juce::Justification::centredLeft, true);
            ligne.translate (0, 20);
        }
    }

    void resized() override
    {
        using namespace droz::ui;
        if (reglagesFichier != nullptr)
        {
            reglagesFichier->setValue ("largeur", getWidth());
            reglagesFichier->setValue ("hauteur", getHeight());
        }
        auto zone = getLocalBounds().withTrimmedTop (metrics::header).withTrimmedBottom (metrics::footer).reduced (metrics::margin);
        auto bas = zone.removeFromBottom (juce::jmin (148, zone.getHeight() / 3));
        zoneJournal = bas;
        zone.removeFromBottom (metrics::gap);

        auto rang = zone.removeFromBottom (metrics::knobHeight);
        zone.removeFromBottom (metrics::gap);
        visuel.setBounds (zone);

        silence.setBounds (rang.removeFromLeft (metrics::knobWidth));
        rang.removeFromLeft (metrics::gap * 2);
        const int largeurMenu = juce::jmin (180, (rang.getWidth() - 3 * metrics::gap - 110) / 2);
        const int yMenu = rang.getY() + 18; // libelles des menus alignes sur celui du potard
        resolution.setBounds (rang.getX(), yMenu, largeurMenu, metrics::row);
        frequence.setBounds (rang.getX() + largeurMenu + metrics::gap, yMenu, largeurMenu, metrics::row);
        dither.setBounds (frequence.getRight() + metrics::gap, yMenu, 100, metrics::row);
        const int y2 = yMenu + metrics::row + metrics::gap * 2;
        print.setBounds (rang.getRight() - 120, y2, 120, metrics::row + 8);
        choisir.setBounds (print.getX() - metrics::gap - 110, y2 + 4, 110, metrics::row);
        vider.setBounds (choisir.getX() - metrics::gap - 90, y2 + 4, 90, metrics::row);
    }

    bool isInterestedInFileDrag (const juce::StringArray& fichiers) override
    {
        for (auto& f : fichiers)
            if (juce::File (f).hasFileExtension ("wav;wave"))
                return true;
        return false;
    }
    void fileDragEnter (const juce::StringArray&, int, int) override { visuel.survol (true); }
    void fileDragExit (const juce::StringArray&) override { visuel.survol (false); }
    void filesDropped (const juce::StringArray& fichiers, int, int) override
    {
        visuel.survol (false);
        for (auto& f : fichiers)
            ajouter (juce::File (f));
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::returnKey)
        {
            imprimer();
            return true;
        }
        return false;
    }

    // Met un fichier dans la liste d'attente. Rien n'est ecrit avant Print.
    void ajouter (const juce::File& fichier)
    {
        if (! fichier.hasFileExtension ("wav;wave"))
        {
            journal.add ("-" + fichier.getFileName() + fr (" : pas un fichier WAV, ignoré"));
            repaint();
            return;
        }
        aImprimer.addIfNotAlreadyThere (fichier);
        pied = juce::String (aImprimer.size()) + fr (" fichier(s) en attente. Règle, puis Print (ou Entrée).");
        majBoutons();
        repaint();
    }

    // Print : ecrit tous les fichiers de la liste, avec les reglages du moment.
    void imprimer()
    {
        const auto liste = aImprimer;
        aImprimer.clear();
        majBoutons();
        for (auto& f : liste)
            lancer (f);
        repaint();
    }

    int nombreEnAttente() const { return aImprimer.size(); }

private:
    // Traite un fichier (file d'attente, un a la fois). En mode synchrone (captures) : sur place.
    void lancer (const juce::File& fichier)
    {
        const auto r = reglages;
        if (options.synchrone)
        {
            const auto res = traiter (fichier, r);
            fini (res, res.ok ? calculerApercu (res.sortie, (double) res.zeros / juce::jmax (1.0, res.frequenceSortie)) : Apercu {});
            return;
        }
        ++enAttente;
        pied = fr ("En cours : ") + fichier.getFileName();
        repaint();
        juce::Component::SafePointer<Fenetre> moi (this);
        pool.addJob ([moi, fichier, r, arret = &stop]
        {
            auto res = traiter (fichier, r, arret, [moi, nom = fichier.getFileName()] (float p)
            {
                juce::MessageManager::callAsync ([moi, p, nom] { if (moi != nullptr) moi->visuel.avancement (p, nom); });
            });
            auto apercu = res.ok ? calculerApercu (res.sortie, (double) res.zeros / juce::jmax (1.0, res.frequenceSortie)) : Apercu {};
            juce::MessageManager::callAsync ([moi, res, apercu]
            {
                if (moi != nullptr)
                {
                    --moi->enAttente;
                    moi->fini (res, apercu);
                }
            });
        });
    }

public:
    bool occupee() const { return enAttente > 0; }
    juce::Image capture (float echelle) { return createComponentSnapshot (getLocalBounds(), true, echelle); }

private:
    void majBoutons()
    {
        const bool prets = ! aImprimer.isEmpty();
        print.setEnabled (prets);
        print.setToggleState (prets, juce::dontSendNotification); // plein orange quand il y a quelque chose a ecrire
        vider.setEnabled (prets);
        visuel.prets (aImprimer.size());
    }

    void fini (const Resultat& res, const Apercu& apercu)
    {
        journal.add ((res.ok ? "+" : "-") + res.message);
        while (journal.size() > 40)
            journal.remove (0);
        if (res.ok)
            visuel.montrer (apercu);
        visuel.avancement (0.0f, enAttente > 0 ? fr ("…") : juce::String());
        pied = res.message;
        if (enAttente > 0)
            pied = juce::String (enAttente) + fr (" fichier(s) en attente · ") + pied;
        repaint();
    }

    void garder()
    {
        if (reglagesFichier == nullptr)
            return;
        reglagesFichier->setValue ("silence_ms", reglages.silenceMs);
        reglagesFichier->setValue ("resolution", reglages.resolution);
        reglagesFichier->setValue ("frequence", reglages.frequence);
        reglagesFichier->setValue ("dither", reglages.dither);
    }

    void ouvrirSelecteur()
    {
        selecteur = std::make_unique<juce::FileChooser> (fr ("Choisir des WAV"), juce::File(), "*.wav;*.wave");
        selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                    | juce::FileBrowserComponent::canSelectMultipleItems,
                                [this] (const juce::FileChooser& c)
                                {
                                    for (auto& f : c.getResults())
                                        ajouter (f);
                                });
    }

    Options options;
    Reglages reglages;
    std::unique_ptr<juce::PropertiesFile> reglagesFichier;

    droz::ui::LookAndFeel lnf;
    Visuel visuel;
    droz::ui::Knob silence { "Silence", {}, " ms" };
    juce::ComboBox resolution, frequence;
    juce::ToggleButton dither;
    juce::TextButton choisir, print, vider;
    juce::Array<juce::File> aImprimer;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    std::unique_ptr<juce::FileChooser> selecteur;

    juce::Rectangle<int> zoneJournal;
    juce::StringArray journal;
    juce::String pied = fr ("Glisse un ou plusieurs WAV, règle, puis Print. Les originaux ne sont jamais modifiés.");

    juce::ThreadPool pool { juce::ThreadPoolOptions {}.withNumberOfThreads (1).withThreadName ("presilence") };
    std::atomic<bool> stop { false };
    int enAttente = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fenetre)
};
} // namespace presilence
