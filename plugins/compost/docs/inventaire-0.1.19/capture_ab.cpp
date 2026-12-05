// Outil local de l etape AB (05/12/2026) : captures de l interface et listes reelles du plugin. Pas compile par
// le depot. Pour le refaire : ajouter un add_executable lie a ${cible}, droz::dsp et compost::moteur dans un
// plugin.cmake local (comme compost_routage_tests), puis xvfb-run ./compost_capture_ab (captures) ou avec un argument
// (listes.json). Voir NOTES.md, etape AB.
// Captures de l inventaire (etape AB).
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <cstdio>
#include <memory>
#include "EditeurCommun.h"
#include "compost/formes.h"

namespace
{
struct Tete final : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    bool joue = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (bpm);
        i.setPpqPosition (ppq);
        i.setIsPlaying (joue);
        i.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 });
        return i;
    }
};

void regler (PluginProcessor& p, const char* id, float v)
{
    if (auto* x = p.apvts.getParameter (id))
        x->setValueNotifyingHost (x->convertTo0to1 (v));
}

void ecrire (juce::Component& c, const juce::String& nom)
{
    const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (nom);
    f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
    std::printf ("%s %d x %d\n", nom.toRawUTF8(), img.getWidth(), img.getHeight());
}

void pomper (PluginProcessor& p, Tete& t, int blocs)
{
    juce::AudioBuffer<float> audio (2, 512);
    juce::MidiBuffer midi;
    for (int b = 0; b < blocs; ++b)
    {
        midi.clear();
        t.ppq += 512.0 / 48000.0 * t.bpm / 60.0;
        p.processBlock (audio, midi);
    }
}
} // namespace

static void listes()
{
    PluginProcessor p;
    auto js = [] (const juce::String& t) { return "\"" + t.replace ("\\", "\\\\").replace ("\"", "\\\"") + "\""; };
    juce::String o = "{\n";
    // choix de chaque parametre liste
    o << "\"params\": {\n";
    bool premier = true;
    for (auto* prm : p.getParameters())
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (prm))
        {
            if (! premier) o << ",\n";
            premier = false;
            o << js (c->paramID) << ": [";
            for (int k = 0; k < c->choices.size(); ++k) o << (k ? ", " : "") << js (c->choices[k]);
            o << "]";
        }
    o << "},\n";
    const auto groupes = [&] (const char* nom, const std::vector<compost_plugin::EntreeMotifs>& v, const juce::StringArray& noms)
    {
        o << js (nom) << ": [";
        bool ouvert = false, prem = true;
        for (const auto& e : v)
        {
            if (e.rang < 0)
            {
                if (ouvert) o << "]},";
                o << "{\"groupe\": " << js (juce::String::fromUTF8 (e.intitule.c_str())) << ", \"items\": [";
                ouvert = true; prem = true;
            }
            else if (e.rang < noms.size())
            {
                o << (prem ? "" : ", ") << js (noms[e.rang]);
                prem = false;
            }
        }
        if (ouvert) o << "]}";
        o << "],\n";
    };
    const auto& base = compost_plugin::baseEmbarquee();
    groupes ("motifs", compost_plugin::ordreDesMotifs (base), PluginProcessor::nomsDesMotifs());
    auto choixDe = [&] (const char* id) { return dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id))->choices; };
    groupes ("patrons", compost_plugin::ordreDesPatrons (base), choixDe ("batterie_patron"));
    groupes ("jeuxBasse", compost_plugin::ordreDesJeuxBasse(), choixDe ("basse_jeu"));
    o << "\"modes\": [";
    {
        const auto noms = PluginProcessor::nomsDesModes();
        bool ouvert = false, prem = true;
        for (int e = 0; e < compost_plugin::nbEntreesModes; ++e)
        {
            const auto& en = compost_plugin::ordreDesModes[e];
            if (en.intitule != nullptr)
            {
                if (ouvert) o << "]},";
                o << "{\"groupe\": " << js (juce::String::fromUTF8 (en.intitule)) << ", \"items\": [";
                ouvert = true; prem = true;
            }
            else if (const int r = compost_plugin::rangDuMode (en.mode); r >= 0)
            {
                o << (prem ? "" : ", ") << js (noms[r]);
                prem = false;
            }
        }
        if (ouvert) o << "]}";
    }
    o << "],\n\"formes\": [";
    {
        bool prem = true;
        for (const auto* f : compost::formesClassees (base))
        {
            o << (prem ? "" : ", ") << "{\"nom\": " << js (compost_plugin::accentuer (f->nom)) << ", \"parties\": [";
            for (size_t k = 0; k < f->parties.size(); ++k) o << (k ? ", " : "") << js (juce::String::fromUTF8 (f->parties[k].c_str()));
            o << "]}";
            prem = false;
        }
    }
    o << "],\n\"styles\": [";
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k) o << (k ? ", " : "") << js (nomEtiquette (k));
    o << "],\n\"tonique\": [";
    {
        const auto t = choixDe ("tonique");
        for (int k = 0; k < t.size(); ++k) o << (k ? ", " : "") << js (t[k]);
    }
    o << "],\n\"progressions\": [";
    {
        Tete t; p.setPlayHead (&t); p.setRateAndBufferSizeDetails (48000.0, 512); p.prepareToPlay (48000.0, 512);
        p.chef().attendre (20000); pomper (p, t, 50); p.chef().attendre (20000);
        const auto vue = p.chef().liste();
        int n = 0;
        if (vue != nullptr)
            for (const auto& l : vue->lignes)
            {
                if (n >= 24) break;
                juce::String ch;
                for (const auto& a : l.cases)
                    ch << (ch.isEmpty() ? "" : " ") << juce::String::fromUTF8 (compost_plugin::chiffrageAffiche (base, vue->contexte.gamme, a, false).c_str());
                o << (n ? ", " : "") << "{\"ch\": " << js (ch) << ", \"part\": " << l.part << ", \"fam\": " << js (juce::String::fromUTF8 (compost::nomsFamilles (l.familles).c_str())) << "}";
                ++n;
            }
    }
    o << "]\n}\n";
    juce::File ("listes.json").replaceWithText (o);
    std::printf ("listes.json\n");
}

int main (int argc, char**)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1) { listes(); return 0; }
    static const char* const noms[5] = { "basse", "accords", "arpege", "melodie", "batterie" };
    Tete tc, tp;
    PluginProcessor chef;
    chef.setPlayHead (&tc);
    chef.setRateAndBufferSizeDetails (48000.0, 512);
    chef.prepareToPlay (48000.0, 512);
    for (int r = 0; r < 5; ++r) // toutes les portees posees (une session complete)
        chef.poserPortee (r, true);
    chef.choisirRole (compost_plugin::partieAccords);
    chef.synchroniserPartie();
    regler (chef, "basse_jeu", 3.0f);
    chef.chef().attendre (20000);
    pomper (chef, tc, 200);
    chef.chef().attendre (20000);
    pomper (chef, tc, 40);

    const auto prise = [&] (PluginProcessor& p, int w, int h, const juce::String& nom, int affiche)
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        if (ed == nullptr) { std::printf ("pas d'interface\n"); return; }
        if (affiche >= 0) p.afficherRole (affiche);
        ed->setSize (w, h);
        ed->resized();
        p.synchroniserPartie();
        ed->resized();
        ecrire (*ed, nom);
        p.editorBeingDeleted (ed.get());
    };
    for (int r = 0; r < 5; ++r)
        prise (chef, 1100, 880, juce::String ("chef-100-") + noms[r] + ".png", r);
    prise (chef, 825, 660, "chef-75-accords.png", compost_plugin::partieAccords);
    prise (chef, 825, 660, "chef-75-melodie.png", compost_plugin::partieMelodie);

    for (int r = 0; r < 5; ++r)
    {
        PluginProcessor pup;
        pup.setPlayHead (&tp);
        pup.setRateAndBufferSizeDetails (48000.0, 512);
        pup.prepareToPlay (48000.0, 512);
        regler (pup, "mode", 1.0f);
        regler (pup, "partie", static_cast<float> (r));
        pup.synchroniserPartie();
        pup.synchroniserRoles();
        pomper (chef, tc, 4);
        pomper (pup, tp, 40);
        prise (pup, 1100, 880, juce::String ("pupitre-100-") + noms[r] + ".png", -1);
        if (r == compost_plugin::partieMelodie || r == compost_plugin::partieBasse)
            prise (pup, 825, 660, juce::String ("pupitre-75-") + noms[r] + ".png", -1);
    }
    return 0;
}
