#pragma once

// Test de rechargement d'etat (projets Ableton deja sauvegardes).
//
//   CCB<Nom>Snapshot --etat <dossier>            verifie
//   CCB<Nom>Snapshot --etat <dossier> --generer  (re)cree la reference
//
// La reference a ete generee AVANT la refonte de l'interface : chaque parametre
// recoit une valeur connue (differente de son defaut), l'etat est sauvegarde
// exactement comme le fait l'hote (getStateInformation), puis ecrit dans
// tests/etats/<Nom>.etat, avec la liste des valeurs attendues (<Nom>.valeurs).
// La verification recharge ce fichier dans un processeur neuf et compare toutes
// les valeurs : rien ne doit avoir bouge, aucun parametre ne doit manquer.

#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
#include <map>

namespace ccbtest
{
template <typename Processor>
int stateFixtureMain (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "tests/etats");
    const bool generate = argc > 3 && juce::String (argv[3]) == "--generer";
    const juce::String name = juce::String (JucePlugin_Name).removeCharacters (" ");
    const auto stateFile = dir.getChildFile (name + ".etat");
    const auto valuesFile = dir.getChildFile (name + ".valeurs");
    constexpr double zoom = 1.3;

    if (generate)
    {
        dir.createDirectory();
        Processor proc;
        auto& params = proc.getParameters();
        juce::String text;
        for (int i = 0; i < params.size(); ++i)
        {
            auto* p = dynamic_cast<juce::RangedAudioParameter*> (params[i]);
            if (p == nullptr) continue;
            // Valeur connue, differente d'un parametre a l'autre
            const float norm = (float) std::fmod (0.137 + 0.271 * i, 1.0);
            p->setValueNotifyingHost (norm);
            text << p->getParameterID() << "\t" << juce::String (p->convertFrom0to1 (p->getValue()), 9) << "\n";
        }
        proc.uiWidth = juce::roundToInt (Processor::baseWidth * zoom);
        proc.uiHeight = juce::roundToInt (Processor::baseHeight * zoom);
        text << "ui_zoom\t" << juce::String (zoom, 6) << "\n";

        juce::MemoryBlock mb;
        proc.getStateInformation (mb);
        stateFile.replaceWithData (mb.getData(), mb.getSize());
        valuesFile.replaceWithText (text);
        std::printf ("[OK ] reference ecrite : %s (%d parametres)\n", stateFile.getFullPathName().toRawUTF8(), params.size());
        return 0;
    }

    int failures = 0;
    juce::MemoryBlock mb;
    if (! stateFile.loadFileAsData (mb))
    {
        std::printf ("[ECHEC] reference introuvable : %s\n", stateFile.getFullPathName().toRawUTF8());
        return 1;
    }

    std::map<juce::String, double> expected;
    double expectedZoom = 1.0;
    for (const auto& line : juce::StringArray::fromLines (valuesFile.loadFileAsString()))
    {
        if (line.trim().isEmpty()) continue;
        const auto id = line.upToFirstOccurrenceOf ("\t", false, false);
        const double v = line.fromFirstOccurrenceOf ("\t", false, false).getDoubleValue();
        if (id == "ui_zoom") expectedZoom = v; else expected[id] = v;
    }

    Processor proc;
    proc.setStateInformation (mb.getData(), (int) mb.getSize());

    int checked = 0;
    for (auto* ap : proc.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*> (ap);
        if (p == nullptr) continue;
        const auto it = expected.find (p->getParameterID());
        if (it == expected.end())
        {
            std::printf ("  [ECHEC] parametre nouveau, absent de la reference : %s\n", p->getParameterID().toRawUTF8());
            ++failures;
            continue;
        }
        const double v = p->convertFrom0to1 (p->getValue());
        const double tol = 1.0e-5 * juce::jmax (1.0, std::abs (it->second));
        if (std::abs (v - it->second) > tol)
        {
            std::printf ("  [ECHEC] %s : attendu %.9g, recharge %.9g\n", p->getParameterID().toRawUTF8(), it->second, v);
            ++failures;
        }
        ++checked;
        expected.erase (it);
    }
    for (const auto& [id, v] : expected)
    {
        std::printf ("  [ECHEC] parametre de la reference disparu : %s\n", id.toRawUTF8());
        ++failures;
    }

    const double zoomBack = (double) proc.uiWidth.load() / Processor::baseWidth;
    if (std::abs (zoomBack - expectedZoom) > 0.01)
    {
        std::printf ("  [ECHEC] zoom de la fenetre : attendu %.3f, recharge %.3f\n", expectedZoom, zoomBack);
        ++failures;
    }

    std::printf ("[%s] %s : %d parametres recharges a l'identique, zoom fenetre %.2f\n",
                 failures == 0 ? "OK " : "ECHEC", name.toRawUTF8(), checked, zoomBack);
    return failures == 0 ? 0 : 1;
}
} // namespace ccbtest
