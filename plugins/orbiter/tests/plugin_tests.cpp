// Tests du plugin entier : les 8 roles ecrivent une partie, rendu deterministe, etat garde et relu.
#include "PluginProcessor.h"
#include <droz/boson.h>
#include "Base.h"
#include "PluginEditor.h"
#include "moteur/Grille.h"
#include "moteur/Interprete.h"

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
    static const char* noms[] = { "sub", "basse", "drone", "pad", "accords", "arpege", "lead", "contrechant", "acid", "percs", "earcandy", "transitions" };
    static_assert (sizeof (noms) / sizeof (noms[0]) == gen::nbRoles);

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
        verifier (va->table.nb > 0 || r == (int) gen::Role::earcandy, texte); // l'ear candy peut se taire un tour (Rarete)
        std::snprintf (texte, sizeof texte, "%s : meme etat, meme partie", noms[r]);
        verifier (empreinte (va->table) == empreinte (vb->table), texte);
        bool bornes = true;
        for (int i = 0; i < va->table.nb; ++i)
        {
            const auto& n = va->table.notes[(size_t) i];
            bornes = bornes && (n.hauteur >= 0 || (n.hauteur == -1 && n.fixe)) && n.hauteur <= 127 && n.fin > n.debut && n.debut >= 0.0
                     && n.debut < va->table.cycle;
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

    // 0.4 : basse en doubles croches (Subdivision) et jeux 16e d'Orbiter
    {
        gen::Demande d;
        d.role = gen::Role::basse;
        d.jeu = 0; // tenue
        d.harmonie = gen::harmonieLocale();
        d.reglages.subdivision = 3;
        const auto idee = gen::composer (gen::base(), d);
        bool grille16 = ! idee.notes.empty();
        for (const auto& n : idee.notes)
            grille16 = grille16 && std::abs (n.debut * 4.0 - std::round (n.debut * 4.0)) < 1.0e-6;
        verifier (grille16 && idee.notes.size() >= 32, "subdivision : la tenue rejouee en doubles croches");
        for (int k = 0; k < 3; ++k)
        {
            d.reglages = {};
            d.jeu = gen::premierJeuOrbiter + k;
            const auto i16 = gen::composer (gen::base(), d);
            int nb = 0;
            bool surGrille = true;
            for (const auto& n : i16.notes)
            {
                ++nb;
                surGrille = surGrille && std::abs (n.debut * 4.0 - std::round (n.debut * 4.0)) < 1.0e-6;
            }
            char texte[96];
            std::snprintf (texte, sizeof texte, "jeu 16e %d : %d notes sur la grille des doubles croches", k, nb);
            verifier (surGrille && nb >= 32, texte);
        }
    }
    // 0.4 : reglages de role (arpege a la croche : pas de note entre deux croches)
    {
        gen::Demande d;
        d.role = gen::Role::arpege;
        d.harmonie = gen::harmonieLocale();
        d.reglages.arpVitesse = 1;
        const auto idee = gen::composer (gen::base(), d);
        bool croches = ! idee.notes.empty();
        for (const auto& n : idee.notes)
            croches = croches && std::abs (n.debut * 2.0 - std::round (n.debut * 2.0)) < 1.0e-6;
        verifier (croches, "arpege : la vitesse 1/8 est suivie");
    }
    // 0.4 : grille autonome (generateur de progressions de Compost) et lecture des chiffrages
    {
        gen::Harmonie h = gen::harmonieLocale (9, 1);
        droz::boson::Accord a;
        verifier (gen::lireChiffrage (h, "VII", a) && a.degre == 7 && a.alteration == 0 && a.qualite == 1, "chiffrage : VII en mineur");
        verifier (gen::lireChiffrage (h, "bVI", a) && a.degre == 6 && a.alteration == -1, "chiffrage : bVI lu dans le mode");
        verifier (gen::lireChiffrage (h, "V7", a) && a.degre == 5 && a.qualite == 1 && (a.ajouts & 1), "chiffrage : V7 majeur en mineur");
        verifier (gen::lireChiffrage (h, "iv", a) && a.degre == 4 && a.qualite == 2, "chiffrage : iv");
        gen::DemandeGrille dg;
        dg.mesures = 8;
        dg.graine = 42;
        gen::Harmonie g1, g2;
        std::string e1, e2;
        bool ok1 = false, ok2 = false;
        {
            const gen::LocaleC lc;
            ok1 = gen::genererGrille (gen::base(), dg, g1, e1);
            ok2 = gen::genererGrille (gen::base(), dg, g2, e2);
        }
        verifier (ok1 && g1.nbCases >= 2 && std::abs (g1.cycle - 32.0) < 1.0e-9, "grille autonome : 8 mesures ecrites");
        bool pareil = ok2 && g1.nbCases == g2.nbCases;
        for (int i = 0; pareil && i < g1.nbCases; ++i)
            pareil = g1.cases[(size_t) i].accord.degre == g2.cases[(size_t) i].accord.degre;
        verifier (pareil, "grille autonome : meme graine, meme grille");

        PluginProcessor p;
        p.prepareToPlay (48000.0, 512);
        regler (p, "grille_source", 1.0f);
        regler (p, "grille_mesures", 6.0f);
        p.composerMaintenant();
        auto v = std::make_unique<PluginProcessor::Vue>();
        p.lireVue (*v);
        verifier (v->autonome && std::abs (v->harmonie.cycle - 24.0) < 1.0e-9 && v->table.nb > 0, "grille autonome : Orbiter joue sur sa grille de 6 mesures");
    }
    // 0.4 : Vie a 0 = l'idee seule, quelles que soient les doses ; doses a 0 = l'idee seule aussi
    {
        gen::Demande d;
        d.role = gen::Role::lead;
        d.harmonie = gen::harmonieLocale();
        const auto idee = gen::composer (gen::base(), d);
        auto t1 = std::make_unique<gen::Table>(), t2 = std::make_unique<gen::Table>(), t3 = std::make_unique<gen::Table>();
        gen::Jeu j;
        j.role = gen::Role::lead;
        j.energie = 0.9f;
        j.vie = 0.0f;
        gen::interpreter (idee, d.harmonie, j, 2, *t1);
        j.detail.silences = j.detail.tonales = j.detail.rythme = j.detail.ornements = j.detail.velocite = 1.0f;
        gen::interpreter (idee, d.harmonie, j, 2, *t2);
        verifier (empreinte (*t1) == empreinte (*t2), "vie 0 : les doses ne changent rien");
        j.vie = 1.0f;
        gen::interpreter (idee, d.harmonie, j, 2, *t3);
        verifier (empreinte (*t1) != empreinte (*t3), "vie 100 : la partie varie");
        j.detail = {};
        j.detail.silences = j.detail.tonales = j.detail.rythme = j.detail.ornements = j.detail.velocite = 0.0f;
        gen::interpreter (idee, d.harmonie, j, 2, *t3);
        verifier (empreinte (*t1) == empreinte (*t3), "doses a 0 : l'idee seule meme avec Vie a 100");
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
            ed->setSize (1000, 760);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (juce::String (dossier) + "/orbiter-" + nomsPages[page] + ".png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
            ed.reset();
        }
    }

    if (const char* dossier = std::getenv ("ORBITER_CAPTURES"))
    {
        // 0.4 : roles, piano roll chromatique, tiroirs Vie et Grille
        struct Vue04 { const char* nom; int role; bool chromatique; int tiroir; bool autonome; };
        static const Vue04 vues[] = { { "lead-gamme", 6, false, 0, false }, { "basse-chromatique", 1, true, 0, false },
                                      { "arpege", 5, false, 0, false }, { "pad", 3, true, 0, false },
                                      { "tiroir-vie", 1, false, 1, false }, { "tiroir-grille", 4, false, 2, true },
                                      { "05-acid", 8, false, 0, false }, { "05-percs", 9, true, 0, false },
                                      { "05-earcandy", 10, false, 0, false }, { "05-transitions", 11, true, 0, false } };
        for (const auto& vu : vues)
        {
            PluginProcessor a;
            a.prepareToPlay (48000.0, 512);
            regler (a, "role", (float) vu.role);
            regler (a, "grille_source", vu.autonome ? 1.0f : 0.0f);
            if (vu.role == 1)
            {
                regler (a, "jeu", (float) gen::premierJeuOrbiter + 2.0f);
                regler (a, "kick", 2.0f);
            }
            if (vu.role == 10)
                regler (a, "rarete", 0.0f);
            a.pianoGamme = ! vu.chromatique;
            a.composerMaintenant();
            std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
            ed->setSize (1000, 760);
            if (auto* pe = dynamic_cast<PluginEditor*> (ed.get()))
                pe->ouvrirTiroir (vu.tiroir);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (juce::String (dossier) + (vu.role >= 8 ? "/orbiter-" : "/orbiter-04-") + vu.nom + ".png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
    }

    // Bibliotheque : une phrase enregistree puis chargee ailleurs rejoue la meme partie ; banque de 16 patterns
    {
        PluginProcessor a, b;
        a.prepareToPlay (48000.0, 256);
        b.prepareToPlay (48000.0, 256);
        regler (a, "role", 6.0f);
        regler (a, "vie", 0.0f);
        regler (b, "vie", 0.0f);
        a.composerMaintenant();
        const auto phrase = a.presetPhrase();
        verifier (! phrase.empty(), "bibliotheque : phrase ecrite");
        droz::biblio::Phrase neutre;
        verifier (droz::biblio::lirePhrase (phrase, neutre) && ! neutre.notes.empty() && ! neutre.fonctions.empty(),
                  "bibliotheque : phrase neutre lisible (notes et fonctions)");
        verifier (b.chargerPresetPhrase (phrase), "bibliotheque : phrase chargee");
        b.composerMaintenant();
        b.composerMaintenant();
        auto va = std::make_unique<PluginProcessor::Vue>(), vb = std::make_unique<PluginProcessor::Vue>();
        a.lireVue (*va);
        b.lireVue (*vb);
        verifier ((int) b.apvts.getRawParameterValue ("role")->load() == 6, "bibliotheque : le role vient avec la phrase");
        verifier (va->table.nb > 0 && empreinte (va->table) == empreinte (vb->table), "bibliotheque : meme partie dans une autre instance");
        verifier (! b.chargerPresetPhrase ("longueur=16\nnotes=0,4,0,100\n"), "bibliotheque : phrase sans idee d'Orbiter refusee");
        verifier (! b.chargerPresetPhrase ("n'importe quoi"), "bibliotheque : preset illisible sans plantage");

        b.rangerPattern (3, "essai");
        verifier (b.patternPlein (3) && ! b.patternPlein (4), "patterns : case 4 rangee");
        juce::MemoryBlock etat;
        b.getStateInformation (etat);
        PluginProcessor c;
        c.prepareToPlay (48000.0, 256);
        c.setStateInformation (etat.getData(), (int) etat.getSize());
        verifier (c.patternPlein (3) && c.nomPattern (3) == "essai", "patterns : gardes dans l'etat");
        c.demander (PluginProcessor::Geste::regenerer);
        c.composerMaintenant();
        verifier (c.rappelerPattern (3), "patterns : rappel");
        c.composerMaintenant();
        c.composerMaintenant();
        auto vc = std::make_unique<PluginProcessor::Vue>();
        c.lireVue (*vc);
        verifier (empreinte (vc->table) == empreinte (va->table), "patterns : le pattern rappele rejoue la phrase");
        c.viderPattern (3);
        verifier (! c.patternPlein (3), "patterns : vide");
        b.demander (PluginProcessor::Geste::regenerer);
        b.composerMaintenant();
        b.composerMaintenant();
        b.lireVue (*vb);
        verifier (empreinte (va->table) != empreinte (vb->table), "bibliotheque : Regenerer quitte la phrase chargee");
    }

    // 0.5 : acid (corpus, silences, accents en CC), percs synthe (evite le kick, CC bruit et longueur), ear candy
    // (rarete, places prises), transitions (montee et impact du drop)
    {
        const auto h = gen::harmonieLocale();
        auto t = std::make_unique<gen::Table>();
        int notesPeu = 0, notesBeaucoup = 0;
        bool mono = true, accents = false;
        for (uint64_t g = 1; g <= 20; ++g)
        {
            gen::Demande d;
            d.role = gen::Role::acid;
            d.jeu = 0;
            d.graine = g;
            d.harmonie = h;
            d.reglages.acidSilences = 0.0f;
            notesPeu += (int) gen::composer (gen::base(), d).notes.size();
            d.reglages.acidSilences = 1.0f;
            const auto idee = gen::composer (gen::base(), d);
            notesBeaucoup += (int) idee.notes.size();
            gen::Jeu j;
            j.role = gen::Role::acid;
            j.vie = 0.0f;
            j.energie = 0.9f;
            gen::interpreter (idee, h, j, 0, *t);
            for (int i = 0; i < t->nb; ++i)
            {
                const auto& n = t->notes[(size_t) i];
                accents = accents || n.ccA == 110;
                mono = mono && n.hauteur >= 20 && n.hauteur <= 80;
            }
        }
        verifier (notesPeu > notesBeaucoup, "acid : Silences haut = moins de notes");
        verifier (accents && mono, "acid : accents en CC, registre de basse");

        gen::Demande d;
        d.role = gen::Role::percs;
        d.jeu = 1;
        d.harmonie = h;
        d.reglages.percEvite = false;
        const auto idee = gen::composer (gen::base(), d);
        gen::Jeu j;
        j.role = gen::Role::percs;
        j.vie = 0.0f;
        j.energie = 0.95f;
        j.kicks = 0x1111;
        j.kick = 2;
        gen::interpreter (idee, h, j, 0, *t);
        bool libre = t->nb > 0, cc = true;
        for (int i = 0; i < t->nb; ++i)
        {
            libre = libre && ! gen::surKick (j.kicks, t->notes[(size_t) i].debut);
            cc = cc && t->notes[(size_t) i].ccA >= 0 && t->notes[(size_t) i].ccB >= 0;
        }
        verifier (libre, "percs : le kick du Drum Sequencer garde sa place");
        verifier (cc, "percs : CC bruit et longueur sur chaque coup");

        d.role = gen::Role::earcandy;
        d.jeu = 0;
        int frequent = 0, rare = 0, pris = 0;
        for (uint64_t g = 1; g <= 10; ++g)
        {
            d.graine = g;
            const auto ie = gen::composer (gen::base(), d);
            gen::Jeu je;
            je.role = gen::Role::earcandy;
            je.vie = 0.0f;
            je.energie = 0.9f;
            je.graine = g;
            for (uint32_t c = 0; c < 16; ++c)
            {
                je.rarete = 0.0f;
                je.autres = 0;
                gen::interpreter (ie, h, je, c, *t);
                frequent += t->nb;
                je.autres = 0xffff;
                gen::interpreter (ie, h, je, c, *t);
                pris += t->nb;
                je.rarete = 1.0f;
                je.autres = 0;
                gen::interpreter (ie, h, je, c, *t);
                rare += t->nb;
            }
        }
        verifier (frequent > rare * 3, "ear candy : la Rarete espace les objets");
        verifier (pris == 0, "ear candy : rien quand toutes les places sont prises");

        const auto dr = gen::composerDrop (1, 4, 3);
        bool impact = false, avant = false, courbe = false;
        for (const auto& n : dr)
        {
            impact = impact || (n.hauteur == 36 && std::abs (n.debut) < 1.0e-9);
            avant = avant || (n.hauteur >= 36 && n.debut < 0.0 && n.debut >= -16.0);
            courbe = courbe || (n.hauteur == -1 && n.ccA > 100 && n.debut < 0.0);
        }
        verifier (impact && avant && courbe, "transitions : montee, courbe et impact du drop");

        // lecture : les CC partent avec l'attaque (percs, CC 70 et 72), le transport joue
        struct Tete final : juce::AudioPlayHead
        {
            double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p;
                p.setIsPlaying (true);
                p.setPpqPosition (ppq);
                p.setBpm (120.0);
                return p;
            }
        } tete;
        PluginProcessor a;
        a.prepareToPlay (48000.0, 512);
        a.setPlayHead (&tete);
        regler (a, "role", 9.0f);
        regler (a, "energie_source", 2.0f);
        regler (a, "energie_fixe", 90.0f);
        a.composerMaintenant();
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        int cc70 = 0, cc72 = 0, ons = 0;
        for (int i = 0; i < 200; ++i)
        {
            midi.clear();
            buf.clear();
            a.processBlock (buf, midi);
            for (const auto m : midi)
            {
                const auto msg = m.getMessage();
                if (msg.isController() && msg.getControllerNumber() == 70) ++cc70;
                if (msg.isController() && msg.getControllerNumber() == 72) ++cc72;
                if (msg.isNoteOn()) ++ons;
            }
            tete.ppq += 512.0 / 48000.0 * 2.0;
        }
        verifier (ons > 0 && cc70 >= ons && cc72 >= ons, "percs : un CC bruit et un CC longueur par coup joue");
        a.setPlayHead (nullptr);
    }

    // Rendus des nouveaux roles (ORBITER_RENDUS=<dossier>) : 8 mesures a 120 en MIDI et en WAV (l'esquisse d'Ecoute)
    if (const char* dossier = std::getenv ("ORBITER_RENDUS"))
    {
        struct Tete final : juce::AudioPlayHead
        {
            double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p;
                p.setIsPlaying (true);
                p.setPpqPosition (ppq);
                p.setBpm (120.0);
                return p;
            }
        };
        const juce::File d (juce::String::fromUTF8 (dossier));
        d.createDirectory();
        struct Rendu { const char* nom; int role; int jeu; };
        static const Rendu rendus[] = { { "acid-classique", 8, 1 }, { "acid-minimal", 8, 3 }, { "acid-squelch", 8, 4 },
                                        { "percs-euclide-5-16-pluck", 9, 1 }, { "percs-cellules-bois", 9, 5 },
                                        { "earcandy-melange", 10, 0 }, { "transitions-fins-de-grille", 11, 2 } };
        for (const auto& r : rendus)
        {
            Tete tete;
            PluginProcessor a;
            a.prepareToPlay (48000.0, 512);
            a.setPlayHead (&tete);
            regler (a, "role", (float) r.role);
            regler (a, "jeu", (float) r.jeu);
            regler (a, "ecoute", 1.0f);
            regler (a, "energie_source", 2.0f);
            regler (a, "energie_fixe", 90.0f);
            if (r.role == 9 && r.jeu == 5)
                regler (a, "perc_couleur", 1.0f);
            if (r.role == 10)
                regler (a, "rarete", 15.0f);
            a.composerMaintenant();
            const int blocs = (int) std::ceil (32.0 * 0.5 * 48000.0 / 512.0);
            juce::AudioBuffer<float> tout (2, blocs * 512), buf (2, 512);
            juce::MidiMessageSequence seq;
            juce::MidiBuffer midi;
            for (int i = 0; i < blocs; ++i)
            {
                midi.clear();
                buf.clear();
                a.processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    tout.copyFrom (ch, i * 512, buf, ch, 0, 512);
                for (const auto m : midi)
                {
                    auto msg = m.getMessage();
                    msg.setTimeStamp ((i * 512 + m.samplePosition) / 48000.0 * 2.0 * 960.0);
                    seq.addEvent (msg);
                }
                tete.ppq += 512.0 / 48000.0 * 2.0;
            }
            a.setPlayHead (nullptr);
            seq.updateMatchedPairs();
            juce::MidiFile mf;
            mf.setTicksPerQuarterNote (960);
            mf.addTrack (seq);
            const auto fm = d.getChildFile (juce::String (r.nom) + ".mid");
            fm.deleteFile();
            if (auto os = fm.createOutputStream())
                mf.writeTo (*os);
            const auto fw = d.getChildFile (juce::String (r.nom) + ".wav");
            fw.deleteFile();
            juce::WavAudioFormat wav;
            if (auto os = fw.createOutputStream())
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.release(), 48000.0, 2, 24, {}, 0)))
                    w->writeFromAudioSampleBuffer (tout, 0, tout.getNumSamples());
        }
        // la montee et l'impact d'un drop (4 mesures de montee, intensite 3, jeu Plein), en MIDI : frappes 36-41, CC 70
        juce::MidiMessageSequence seq;
        for (const auto& n : gen::composerDrop (2, 4, 3))
        {
            const double t = (n.debut + 16.0) * 960.0;
            if (n.ccA >= 0)
                seq.addEvent (juce::MidiMessage::controllerEvent (1, 70, n.ccA), t);
            if (n.hauteur >= 0)
            {
                seq.addEvent (juce::MidiMessage::noteOn (1, n.hauteur, (juce::uint8) n.force), t);
                seq.addEvent (juce::MidiMessage::noteOff (1, n.hauteur), (n.fin + 16.0) * 960.0);
            }
        }
        seq.updateMatchedPairs();
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (960);
        mf.addTrack (seq);
        const auto fm = d.getChildFile ("transitions-drop-plein.mid");
        fm.deleteFile();
        if (auto os = fm.createOutputStream())
            mf.writeTo (*os);
        verifier (fm.existsAsFile(), "rendus ecrits");
    }

    std::printf (echecs == 0 ? "Tout passe.\n" : "%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
