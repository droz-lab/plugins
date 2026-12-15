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
                pareil = i1.notes[i].pas == i2.notes[i].pas && std::abs (i1.notes[i].debut - i2.notes[i].debut) < 1.0e-12 && i1.notes[i].hauteurOrigine == i2.notes[i].hauteurOrigine;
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

    // Kick du Drum Sequencer (basse en croches, kick sur les 4 temps)
    {
        gen::Demande d;
        d.role = gen::Role::basse;
        d.jeu = 4;
        d.harmonie = gen::harmonieLocale();
        const auto idee = gen::composer (gen::base(), d);
        auto t = std::make_unique<gen::Table>();
        gen::Jeu j;
        j.role = gen::Role::basse;
        j.vie = 0.0f;
        j.energie = 0.9f;
        j.kicks = 0x1111; // 4 temps
        j.kick = 2;
        gen::interpreter (idee, d.harmonie, j, 0, *t);
        bool libre = t->nb > 0;
        for (int i = 0; i < t->nb; ++i)
            libre = libre && ! gen::surKick (j.kicks, t->notes[(size_t) i].debut);
        verifier (libre, "kick : Evite laisse les temps au kick");
        j.kick = 1;
        gen::interpreter (idee, d.harmonie, j, 0, *t);
        bool chaqueKick = true;
        for (double x = 0.0; x < t->cycle; x += 1.0)
        {
            bool trouve = false;
            for (int i = 0; i < t->nb; ++i)
                trouve = trouve || std::abs (t->notes[(size_t) i].debut - x) < 1.0e-6;
            chaqueKick = chaqueKick && trouve;
        }
        verifier (chaqueKick, "kick : Suit joue sur chaque frappe");
    }

    // Memoires : garder, changer, rappeler ; Program Change a la bascule ; etat
    {
        struct Tete final : juce::AudioPlayHead
        {
            double ppq = 0.0;
            bool joue = true;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p;
                p.setIsPlaying (joue);
                p.setPpqPosition (ppq);
                p.setBpm (120.0);
                return p;
            }
        } tete;
        PluginProcessor a;
        a.prepareToPlay (48000.0, 512);
        a.setPlayHead (&tete);
        regler (a, "role", 1.0f);
        regler (a, "pc", 1.0f);
        regler (a, "pc_msb", 2.0f);
        regler (a, "pc_lsb", 3.0f);
        regler (a, "pc_prog", 4.0f);
        a.composerMaintenant();
        a.garderDans (3);
        verifier (a.estPleine (3) && ! a.estPleine (4), "memoire : case 4 gardee, case 5 vide");
        regler (a, "role", 6.0f);
        regler (a, "pc", 0.0f);
        a.composerMaintenant();
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        int pcVus = 0, noteOns = 0;
        auto bloc = [&]
        {
            midi.clear();
            buf.clear();
            a.processBlock (buf, midi);
            for (const auto m : midi)
            {
                const auto msg = m.getMessage();
                if (msg.isProgramChange() && msg.getProgramChangeNumber() == 3)
                    ++pcVus;
                if (msg.isNoteOn())
                    ++noteOns;
            }
            tete.ppq += 512.0 / 48000.0 * 2.0;
        };
        for (int i = 0; i < 20; ++i)
            bloc();
        a.rappeler (3);
        a.composerMaintenant();
        for (int i = 0; i < 400; ++i)
            bloc();
        verifier ((int) a.apvts.getRawParameterValue ("role")->load() == 1, "memoire : le role revient");
        verifier (pcVus == 1, "memoire : un Program Change (playlist 2, song 3, preset 4) a la bascule");
        verifier (a.caseJouee.load() == 3, "memoire : case jouee affichee");
        verifier (noteOns > 0, "lecture : des notes sortent");
        juce::MemoryBlock etat;
        a.getStateInformation (etat);
        PluginProcessor b;
        b.setStateInformation (etat.getData(), (int) etat.getSize());
        PluginProcessor::Memoire m;
        verifier (b.lireMemoire (3, m) && m.pcProg == 4 && m.role == 1, "memoire : relue avec l'etat");
        a.setPlayHead (nullptr);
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
            p->composerMaintenant();
            auto v = std::make_unique<PluginProcessor::Vue>();
            p->lireVue (*v);
            verifier (v->relie, "Cosmogony qui mene est vu (meme horloge)");
            lien.quitterMeneur (instance);
        }
        else
            std::printf ("  (un autre Cosmogony mene sur cette machine : test sauté)\n");
    }

    // Captures des 4 onglets (ORBITER_CAPTURES=<dossier>) : pour la PR et pour Zomban
    if (const char* dossier = std::getenv ("ORBITER_CAPTURES"))
    {
        static const char* nomsPages[4] = { "jeu", "sortie", "memoires", "courbes" };
        for (int page = 0; page < 4; ++page)
        {
            PluginProcessor a;
            a.prepareToPlay (48000.0, 512);
            a.pageAffichee = page;
            a.garderDans (0);
            a.garderDans (2);
            a.caseJouee = 2;
            for (int c = 0; c < 4; ++c)
                regler (a, ("c" + juce::String (c + 1) + "_dose").toRawUTF8(), 30.0f + 10.0f * (float) c);
            a.composerMaintenant();
            std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
            ed->setSize (1000, 700);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (juce::String (dossier) + "/orbiter-" + nomsPages[page] + ".png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
            ed.reset();
        }
    }

    std::printf (echecs == 0 ? "Tout passe.\n" : "%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
