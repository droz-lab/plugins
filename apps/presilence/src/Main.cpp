// Droz Pre-Silence : ajoute un silence avant l'audio d'un WAV. Fiche : apps/presilence/FICHE.md.
//   DrozPreSilence                         la fenetre
//   DrozPreSilence fichier.wav ...          la fenetre, avec ces fichiers dans la liste (glisser sur l'icone), a ecrire par Print
//   DrozPreSilence --capture <dossier>      images de la fenetre, sans ecran (vide, fichier en attente, apres Print)

#define DROZ_PRESILENCE_VERSION_TEXTE DROZ_PRESILENCE_VERSION
#include "Interface.h"

namespace
{
bool ecrire (const juce::Image& image, const juce::File& fichier)
{
    fichier.deleteFile();
    juce::FileOutputStream flux (fichier);
    return flux.openedOk() && juce::PNGImageFormat().writeImageToStream (image, flux);
}

// Un faux master pour la capture : 3 s de batterie synthetique a 48 kHz, 24 bits.
juce::File fauxMaster (const juce::File& dossier)
{
    auto fichier = dossier.getChildFile ("master.wav");
    fichier.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> flux = std::make_unique<juce::FileOutputStream> (fichier);
    auto ecrivain = wav.createWriterFor (flux, juce::AudioFormatWriterOptions {}.withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (24));
    juce::AudioBuffer<float> b (2, 3 * 48000);
    juce::Random alea (7);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const int t = i % 24000;
        const float coup = std::exp (-t / 2400.0f) * std::sin (2.0f * 3.14159f * 60.0f * t / 48000.0f);
        const float charleston = (i % 6000) < 1200 ? (alea.nextFloat() * 2.0f - 1.0f) * std::exp (-(i % 6000) / 300.0f) * 0.3f : 0.0f;
        for (int c = 0; c < 2; ++c)
            b.setSample (c, i, 0.8f * coup + charleston);
    }
    ecrivain->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return fichier;
}

int capturer (const juce::File& sortie)
{
    sortie.createDirectory();
    presilence::Options o;
    o.synchrone = true;
    presilence::Fenetre fenetre (o);
    bool ok = ecrire (fenetre.capture (2.0f), sortie.getChildFile ("presilence.png"));
    fenetre.ajouter (fauxMaster (sortie));
    ok = ecrire (fenetre.capture (2.0f), sortie.getChildFile ("presilence-attente.png")) && ok;
    ok = fenetre.nombreEnAttente() == 1 && ok; // glisser ne doit rien ecrire
    ok = ! sortie.getChildFile ("master_pre200ms.wav").exists() && ok;
    fenetre.imprimer();
    ok = sortie.getChildFile ("master_pre200ms.wav").existsAsFile() && ok;
    ok = ecrire (fenetre.capture (2.0f), sortie.getChildFile ("presilence-fichier.png")) && ok;
    return ok ? 0 : 1;
}

class Cadre final : public juce::DocumentWindow
{
public:
    Cadre()
        : DocumentWindow ("Droz Pre-Silence", droz::ui::colours::background, DocumentWindow::closeButton | DocumentWindow::minimiseButton)
    {
        setUsingNativeTitleBar (true);
        fenetre = new presilence::Fenetre ({});
        setContentOwned (fenetre, true);
        setResizable (true, false);
        setResizeLimits (560, 440, 2400, 2000); // apres setContentOwned : la taille gardee est deja posee (docs/PIEGES.md)
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        if (fenetre->occupee())
        {
            juce::NativeMessageBox::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Droz Pre-Silence",
                                                         presilence::fr ("Un fichier est en cours d'écriture. Attends qu'il finisse avant de fermer."));
            return;
        }
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

    presilence::Fenetre* fenetre = nullptr;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Cadre)
};

class Appli final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Droz Pre-Silence"; }
    const juce::String getApplicationVersion() override { return DROZ_PRESILENCE_VERSION; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        const auto arguments = getCommandLineParameterArray();
        if (const int i = arguments.indexOf ("--capture"); i >= 0)
        {
            setApplicationReturnValue (capturer (juce::File::getCurrentWorkingDirectory().getChildFile (arguments[i + 1].unquoted())));
            quit();
            return;
        }
        cadre = std::make_unique<Cadre>();
        for (auto& a : arguments) // fichiers glisses sur l'icone de l'appli
            if (juce::File::isAbsolutePath (a.unquoted()) && juce::File (a.unquoted()).existsAsFile())
                cadre->fenetre->ajouter (juce::File (a.unquoted()));
    }

    void shutdown() override { cadre = nullptr; }
    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<Cadre> cadre;
};
} // namespace

START_JUCE_APPLICATION (Appli)
