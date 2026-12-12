// Tests du plugin entier : les 8 roles ecrivent une partie, rendu deterministe, etat garde et relu.
#include "PluginProcessor.h"
#include <droz/boson.h>
#include "Base.h"

#include <cstdio>
#include <cstdlib>

namespace
{
int echecs = 0;
void verifier (bool ok, const char* quoi)
{
    std::printf ("%s %s\n", ok ? "ok  " : "ECHEC", quoi);
    if (! ok)
        ++echecs;
}

void regler (PluginProcessor& p, const char* id, float valeur)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (valeur));
}

uint64_t empreinte (const gen::Table& t)
{
    uint64_t h = 1469598103934665603ull;
    auto melanger = [&] (uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    for (int i = 0; i < t.nb; ++i)
    {
        const auto& n = t.notes[(size_t) i];
        melanger ((uint64_t) std::llround (n.debut * 960.0));
        melanger ((uint64_t) std::llround (n.fin * 960.0));
        melanger ((uint64_t) n.hauteur);
        melanger ((uint64_t) n.force);
    }
    return h;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    {
        for (int r = 0; r < gen::nbRoles; ++r)
        {
            gen::Demande d;
            d.role = (gen::Role) r;
            d.harmonie = gen::harmonieLocale();
            const auto i1 = gen::composer (gen::base(), d);
            const auto i2 = gen::composer (gen::base(), d);
            bool pareil = i1.notes.size() == i2.notes.size();
            for (size_t i = 0; pareil && i < i1.notes.size(); ++i)
                pareil = i1.notes[i].pas == i2.notes[i].pas && i1.notes[i].debut == i2.notes[i].debut && i1.notes[i].hauteurOrigine == i2.notes[i].hauteurOrigine;
            char texte[96];
            std::snprintf (texte, sizeof texte, "composer %d deux fois : meme idee (%zu/%zu)", r, i1.notes.size(), i2.notes.size());
            verifier (pareil, texte);
        }
    }
    static const char* noms[] = { "sub", "basse", "drone", "pad", "accords", "arpege", "lead", "contrechant" };

    for (int r = 0; r < gen::nbRoles; ++r)
    {
        // Chaque instance tire sa graine (deux basses sur deux pistes different) ; meme etat = meme partie.
        PluginProcessor a, b;
        a.prepareToPlay (48000.0, 256);
        regler (a, "role", (float) r);
        juce::MemoryBlock etatA;
        a.getStateInformation (etatA);
        b.prepareToPlay (48000.0, 256);
        b.setStateInformation (etatA.getData(), (int) etatA.getSize());
        a.composerMaintenant();
        b.composerMaintenant();
        auto va = std::make_unique<PluginProcessor::Vue>(), vb = std::make_unique<PluginProcessor::Vue>();
        a.lireVue (*va);
        b.lireVue (*vb);
        char texte[96];
        std::snprintf (texte, sizeof texte, "%s : %d notes sur %.0f noires", noms[r], va->table.nb, va->table.cycle);
        verifier (va->table.nb > 0, texte);
        std::snprintf (texte, sizeof texte, "%s : meme etat, meme partie", noms[r]);
        verifier (empreinte (va->table) == empreinte (vb->table), texte);
        bool bornes = true;
        for (int i = 0; i < va->table.nb; ++i)
        {
            const auto& n = va->table.notes[(size_t) i];
            bornes = bornes && n.hauteur >= 0 && n.hauteur <= 127 && n.fin > n.debut && n.debut >= 0.0 && n.debut < va->table.cycle;
        }
        std::snprintf (texte, sizeof texte, "%s : notes dans les bornes", noms[r]);
        verifier (bornes, texte);
    }

    // Etat : la graine et les reglages reviennent
    {
        PluginProcessor a;
        a.prepareToPlay (48000.0, 256);
        regler (a, "role", 5.0f);
        regler (a, "vie", 77.0f);
        a.demander (PluginProcessor::Geste::regenerer);
        a.composerMaintenant();
        juce::MemoryBlock etat;
        a.getStateInformation (etat);
        PluginProcessor b;
        b.prepareToPlay (48000.0, 256);
        b.setStateInformation (etat.getData(), (int) etat.getSize());
        b.composerMaintenant();
        auto va = std::make_unique<PluginProcessor::Vue>(), vb = std::make_unique<PluginProcessor::Vue>();
        a.lireVue (*va);
        b.lireVue (*vb);
        verifier ((int) b.apvts.getRawParameterValue ("role")->load() == 5, "etat : role relu");
        verifier (empreinte (va->table) == empreinte (vb->table), "etat : meme partie apres relecture");
        b.setStateInformation ("n'importe quoi", 14);
        verifier (true, "etat illisible : pas de plantage");
    }

    { // Cosmogony vu : son pouls est date avec getMillisecondCounter (+1) ; Orbiter doit lire la meme horloge
        droz::boson::Lien lien;
        const uint64_t instance = 0x0B17E2u;
        if (lien.devenirMeneur (instance, (uint64_t) juce::Time::getMillisecondCounter() + 1))
        {
            droz::boson::Etat e;
            lien.publier (e);
            auto p = std::make_unique<PluginProcessor>();
            p->prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buf (2, 256);
            juce::MidiBuffer m;
            p->processBlock (buf, m);
            auto v = std::make_unique<PluginProcessor::Vue>();
            p->lireVue (*v);
            verifier (v->relie, "Cosmogony qui mene est vu (meme horloge)");
            lien.quitterMeneur (instance);
        }
        else
            std::printf ("  (un autre Cosmogony mene sur cette machine : test sauté)\n");
    }

    std::printf (echecs == 0 ? "Tout passe.\n" : "%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
