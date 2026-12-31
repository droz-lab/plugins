// Roseau, le plugin entier : la fenetre d'un projet d'avant la 0.2.0, les deux pages, le roseau qui suit le souffle.
//   Roseau_plugin_tests                      les tests
//   Roseau_plugin_tests captures <dossier>   l'ecran au repos, en jeu, et la page Profil (2x)

#include "../src/PluginEditor.h"

#include <cstdio>
#include <memory>

namespace
{
int echecs = 0;
void verifier (bool vrai, const char* quoi)
{
    std::printf ("%s %s\n", vrai ? "ok   " : "ECHEC", quoi);
    echecs += vrai ? 0 : 1;
}

/** Joue `images` trentiemes de seconde, souffle et tangage donnes (0..127), et fait avancer l'interface d'autant. */
void jouer (PluginProcessor& p, PluginEditor* e, int images, int souffle, int tangage, int roulis, bool note = false)
{
    juce::AudioBuffer<float> son (2, 1600);
    for (int i = 0; i < images; ++i)
    {
        juce::MidiBuffer midi;
        if (note && i == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 11, souffle), 0);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 75, tangage), 0);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 76, roulis), 0);
        p.processBlock (son, midi);
        if (e != nullptr)
            e->rafraichir();
    }
}

juce::Image image (PluginEditor& e, float echelle) { return e.createComponentSnapshot (e.getLocalBounds(), true, echelle); }

/** Clarte moyenne d'une zone, 0..1. */
double clarte (const juce::Image& im, juce::Rectangle<int> zone)
{
    double somme = 0.0;
    for (int y = zone.getY(); y < zone.getBottom(); ++y)
        for (int x = zone.getX(); x < zone.getRight(); ++x)
            somme += im.getPixelAt (x, y).getBrightness();
    return somme / (zone.getWidth() * zone.getHeight());
}

void ecrire (const juce::Image& im, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream flux (f);
    juce::PNGImageFormat().writeImageToStream (im, flux);
}

void regler (PluginProcessor& p, const char* id, float valeur)
{
    auto* parametre = p.apvts.getParameter (id);
    parametre->setValueNotifyingHost (parametre->convertTo0to1 (valeur));
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, 48000.0, 1600);
    p->prepareToPlay (48000.0, 1600);
    regler (*p, "souffle_source", 0.0f); // le profil garde sur cette machine ne doit rien changer ici
    regler (*p, "roulis_repos", 0.0f);
    regler (*p, "cc_glisse", 76.0f);
    regler (*p, "cc_timbre", 75.0f);

    if (argc > 2 && juce::String (argv[1]) == "captures")
    {
        const auto dossier = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        dossier.createDirectory();
        PluginEditor e (*p);
        e.setSize (PluginEditor::largeurBase, PluginEditor::hauteurBase);
        ecrire (image (e, 2.0f), dossier.getChildFile ("repos.png"));
        for (int i = 0; i < 90; ++i)
            jouer (*p, &e, 1, juce::roundToInt (70.0f + 45.0f * std::sin ((float) i * 0.13f)), 92, 40, i == 0);
        ecrire (image (e, 2.0f), dossier.getChildFile ("joue.png"));
        p->page = 1;
        PluginEditor profil (*p);
        profil.setSize (PluginEditor::largeurBase, PluginEditor::hauteurBase);
        ecrire (image (profil, 2.0f), dossier.getChildFile ("profil.png"));
        return 0;
    }

    // Un projet de la 0.1.0 : sa fenetre avait d'autres proportions, elle repart a neuf ; ses reglages restent.
    {
        auto etat = p->apvts.copyState();
        etat.setProperty ("version_etat", 1, nullptr);
        etat.setProperty ("largeur", 1000, nullptr);
        etat.setProperty ("hauteur", 585, nullptr);
        etat.setProperty ("page", 1, nullptr);
        etat.getChildWithProperty ("id", "eclat").setProperty ("value", 72.0f, nullptr);
        juce::MemoryBlock bloc;
        if (auto xml = etat.createXml())
            juce::AudioProcessor::copyXmlToBinary (*xml, bloc);
        p->setStateInformation (bloc.getData(), (int) bloc.getSize());
        verifier (p->editorWidth.load() == 0 && p->editorHeight.load() == 0, "projet 0.1.0 : l'ancienne taille n'est pas reprise");
        verifier (std::abs (p->apvts.getRawParameterValue ("eclat")->load() - 72.0f) < 0.1f && p->page.load() == 1, "projet 0.1.0 : reglages et page gardes");
        PluginEditor e (*p);
        verifier (std::abs ((double) e.getWidth() / e.getHeight() - (double) PluginEditor::largeurBase / PluginEditor::hauteurBase) < 0.01, "projet 0.1.0 : la fenetre s'ouvre aux nouvelles proportions");
    }
    // La taille choisie revient.
    {
        p->editorWidth = 1320;
        p->editorHeight = 768;
        juce::MemoryBlock bloc;
        p->getStateInformation (bloc);
        auto autre = std::make_unique<PluginProcessor>();
        autre->setStateInformation (bloc.getData(), (int) bloc.getSize());
        PluginEditor e (*autre);
        verifier (e.getWidth() == 1320 && e.getHeight() == 768, "taille de la fenetre gardee");
    }
    // Le souffle eclaire les deux roseaux pareil, et le silence les eteint sans les cacher.
    {
        p->page = 0;
        PluginEditor e (*p);
        e.setSize (PluginEditor::largeurBase, PluginEditor::hauteurBase);
        const juce::Rectangle<int> g (8, 60, 280, 540), d (PluginEditor::largeurBase - 288, 60, 280, 540);
        const auto repos = image (e, 1.0f);
        jouer (*p, &e, 60, 127, 64, 0, true);
        const auto joue = image (e, 1.0f);
        jouer (*p, &e, 60, 127, 127, 0);
        const auto penche = image (e, 1.0f);
        jouer (*p, &e, 120, 0, 64, 0);
        const auto fini = image (e, 1.0f);
        verifier (clarte (repos, g) > 0.09, "au repos, le roseau se voit");
        verifier (clarte (joue, g) > 1.4 * clarte (repos, g), "le souffle eclaire le roseau");
        verifier (std::abs (clarte (joue, g) - clarte (joue, d)) < 0.002, "les deux roseaux sont pareils");
        verifier (joue.getPixelAt (550, 190) != repos.getPixelAt (550, 190), "la colonne d'air suit le souffle");
        int differents = 0;
        for (int y = 60; y < 300; ++y)
            for (int x = d.getX(); x < d.getRight(); ++x)
                differents += penche.getPixelAt (x, y) != joue.getPixelAt (x, y) ? 1 : 0;
        verifier (differents > 2000, "le tangage penche les roseaux");
        verifier (std::abs (clarte (fini, g) - clarte (repos, g)) < 0.002, "sans souffle, le roseau revient au repos");
    }
    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
