// Tests du plugin entier : les 8 roles ecrivent une partie, rendu deterministe, etat garde et relu.
#include "../src/moteur/Styles.h"
#include "PluginProcessor.h"
#include <droz/boson.h>
#include "Base.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "moteur/Grille.h"
#include "moteur/Interprete.h"

#include <cstdio>
#include <cstdlib>
#include <set>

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
    // 22/12 : un sub ne se tait jamais tout un tour a cause des silences de la Vie (1 instance sur 30 avant).
    // Instances sur le tas : la pile de main est limitee a 1 Mo sous Windows.
    {
        int muets = 0;
        for (int k = 0; k < 60; ++k)
        {
            auto a = std::make_unique<PluginProcessor>();
            a->prepareToPlay (48000.0, 256);
            regler (*a, "role", 0.0f);
            a->composerMaintenant();
            auto va = std::make_unique<PluginProcessor::Vue>();
            a->lireVue (*va);
            muets += va->table.nb == 0 ? 1 : 0;
            a->releaseResources();
        }
        verifier (muets == 0, "sub : jamais muet tout un tour (60 graines)");
    }
    // 0.19 : les 20 styles ecrivent pour les roles principaux ; swing et basse roulante du style
    {
        int vides = 0;
        bool horsCycle = false;
        for (int st = 1; st < gen::nbStyles; ++st)
            for (int r : { 0, 1, 3, 4, 5, 6 })
            {
                auto a = std::make_unique<PluginProcessor>();
                a->prepareToPlay (48000.0, 256);
                regler (*a, "role", (float) r);
                regler (*a, "style", (float) st);
                a->composerMaintenant();
                auto va = std::make_unique<PluginProcessor::Vue>();
                a->lireVue (*va);
                vides += va->table.nb == 0 ? 1 : 0;
                for (int k = 0; k < va->table.nb; ++k)
                {
                    const auto& n = va->table.notes[(size_t) k];
                    horsCycle = horsCycle || ! std::isfinite (n.debut) || n.debut < 0.0 || n.fin > va->table.cycle + 1.0e-6 || n.fin <= n.debut;
                }
                a->releaseResources();
            }
        std::printf ("     styles : %d parties vides sur %d\n", vides, (gen::nbStyles - 1) * 6);
        verifier (vides == 0, "0.19 : chaque style ecrit une partie pour sub, basse, pad, accords, arpege, lead");
        verifier (! horsCycle, "0.19 : notes dans le cycle, finies, de duree positive, pour tous les styles");
        verifier (gen::retardSwing (0.6, 0.25) > 0.04 && gen::retardSwing (0.6, 0.5) == 0.0 && gen::retardSwing (0.0, 0.25) == 0.0,
                  "0.19 : le swing ne retarde que les doubles-croches de contretemps");
        // Lo-fi hip-hop : des notes jouees en retard sur la grille des doubles-croches (swing)
        auto a = std::make_unique<PluginProcessor>();
        a->prepareToPlay (48000.0, 256);
        regler (*a, "role", 1.0f); // basse en doubles croches
        regler (*a, "style", (float) gen::Style::lofi);
        regler (*a, "subdivision", 3.0f);
        regler (*a, "energie_fixe", 100.0f);
        a->composerMaintenant();
        auto va = std::make_unique<PluginProcessor::Vue>();
        a->lireVue (*va);
        int decalees = 0;
        for (int k = 0; k < va->table.nb; ++k)
        {
            const double q = std::fmod (va->table.notes[(size_t) k].debut, 0.25);
            decalees += (q > 0.02 && q < 0.08) ? 1 : 0;
        }
        verifier (decalees > 0, "0.19 : lo-fi hip-hop, la basse en doubles croches balance (swing)");
        a->releaseResources();
        verifier (std::string (gen::profilStyle (gen::Style::folktronica).profil) == "style-folk" && gen::profilStyle (gen::Style::ambient).palierMax == 2,
                  "0.19 : les 6 styles d'avant gardent leur carte");
    }
    static const char* noms[] = { "sub", "basse", "drone", "pad", "accords", "arpege", "lead", "contrechant", "acid", "percs", "earcandy", "transitions" };
    static_assert (sizeof (noms) / sizeof (noms[0]) == gen::nbRoles);

    for (int r = 0; r < gen::nbRoles; ++r)
    {
        // Chaque instance tire sa graine (deux basses sur deux pistes different) ; meme etat = meme partie.
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
        auto tas_b = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& b = *tas_b;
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
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
        a.prepareToPlay (48000.0, 256);
        regler (a, "role", 5.0f);
        regler (a, "vie", 77.0f);
        a.demander (PluginProcessor::Geste::regenerer);
        a.composerMaintenant();
        juce::MemoryBlock etat;
        a.getStateInformation (etat);
        auto tas_b = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& b = *tas_b;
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

    // 0.21 Phrase : AAAB (la mesure 4 varie, les mesures 2 et 3 reprennent la 1), Frappe, liaisons
    {
        const auto rythme = [] (const gen::Idee& idee, int m) {
            std::vector<std::pair<int, int>> v;
            for (const auto& n : idee.notes)
                if (n.debut >= 4.0 * m - 1.0e-9 && n.debut < 4.0 * (m + 1) - 1.0e-9)
                    v.push_back ({ (int) std::lround ((n.debut - 4.0 * m) * 4.0), (int) n.pas });
            return v;
        };
        int variees = 0, reprises = 0, essais = 0;
        for (int jeu : { 4, 1, 2, 6, 9 })
            for (uint64_t gr = 1; gr <= 4; ++gr)
            {
                gen::Demande d;
                d.role = gen::Role::basse;
                d.jeu = jeu;
                d.graine = gr;
                d.harmonie = gen::harmonieLocale();
                d.harmonie.cases[1].accord.degre = 1; // meme accord sur les mesures 1 et 2 : la reprise se compare
                d.reglages.liaisons = 0.0f;
                const auto idee = gen::composer (gen::base(), d);
                if (! idee)
                    continue;
                ++essais;
                std::vector<std::pair<int, int>> r0 = rythme (idee, 0), r1 = rythme (idee, 1), r3 = rythme (idee, 3);
                reprises += r0 == r1 ? 1 : 0;
                // la mesure 4 : autre rythme ou autres pas que la 1 (accord different : on compare le rythme et le contour)
                std::vector<int> t0, t3;
                for (auto& x : r0) t0.push_back (x.first);
                for (auto& x : r3) t3.push_back (x.first);
                const auto r2 = rythme (idee, 2);
                variees += (t0 != t3 || r3.size() != r0.size() || r3 != r2) ? 1 : 0;
            }
        std::printf ("     phrase : %d reprises, %d variations sur %d\n", reprises, variees, essais);
        verifier (essais >= 15 && reprises == essais, "phrase : les mesures 1 et 2 jouent la meme cellule (meme accord)");
        verifier (variees >= essais * 3 / 4, "phrase : la mesure 4 varie");
        // Aucune : comme avant (pas de reprise forcee)
        gen::Demande d;
        d.role = gen::Role::accords;
        d.jeu = 13; // Frappe
        d.harmonie = gen::harmonieLocale();
        d.reglages.planPhrase = 0;
        const auto fr = gen::composer (gen::base(), d);
        bool courtes = ! fr.notes.empty();
        for (const auto& n : fr.notes)
            courtes = courtes && n.fin - n.debut <= 0.5 + 1.0e-6;
        verifier (courtes, "accords Frappe : une frappe courte (une croche au plus)");
        // liaisons a 100 % : moins d'attaques en debut de mesure qu'a 0 %
        int attaques0 = 0, attaques1 = 0;
        for (float li : { 0.0f, 1.0f })
            for (uint64_t gr = 1; gr <= 6; ++gr)
            {
                gen::Demande e;
                e.role = gen::Role::basse;
                e.jeu = 0; // tenue : la note tient jusqu'a la barre
                e.graine = gr;
                e.harmonie = gen::harmonieLocale();
                e.reglages.liaisons = li;
                for (const auto& n : gen::composer (gen::base(), e).notes)
                    if (n.debut > 0.5 && std::abs (std::fmod (n.debut, 4.0)) < 1.0e-6)
                        (li > 0.5f ? attaques1 : attaques0) += 1;
            }
        std::printf ("     liaisons : %d attaques sur la barre a 0 %%, %d a 100 %%\n", attaques0, attaques1);
        verifier (attaques1 < attaques0, "liaisons : des notes tenues passent la barre");
    }

    // 0.22 : Mes- / Mes+ en « Suit Cosmogony » : la phrase prend sa longueur, la grille ne bouge pas
    {
        const auto g = gen::harmonieLocale();
        gen::Harmonie c, j;
        verifier (gen::etendrePhrase (g, 3, c, j) && c.cycle == 12.0 && j.cycle == 48.0 && j.nbCases == 12
                      && j.cases[3].accord.degre == g.cases[3].accord.degre && j.cases[4].accord.degre == g.cases[0].accord.degre,
                  "phrase de 3 mesures sur une grille de 4 : ecrite sur 3, jouee sur 12 (la grille revient intacte)");
        verifier (! gen::etendrePhrase (g, 4, c, j) && ! gen::etendrePhrase (g, 0, c, j), "phrase de la longueur de la grille : rien a faire");
        auto tas = std::make_unique<PluginProcessor>();
        auto& p = *tas;
        p.prepareToPlay (48000.0, 256);
        regler (p, "grille_source", 0.0f);
        regler (p, "role", 1.0f);
        regler (p, "phrase_mesures", 5.0f);
        p.composerMaintenant();
        auto v = std::make_unique<PluginProcessor::Vue>();
        p.lireVue (*v);
        verifier (p.phraseMesuresJouee.load() == 5 && std::abs (v->table.cycle - 80.0) < 1.0e-6 && v->table.nb > 0,
                  "Suit Cosmogony + phrase de 5 mesures : table de 20 mesures, grille de 4 gardee");
        regler (p, "grille_source", 1.0f); // Autonome : la phrase suit la grille d'Orbiter
        p.composerMaintenant();
        p.lireVue (*v);
        verifier (p.phraseMesuresJouee.load() == 0 && std::abs (v->table.cycle - 16.0) < 1.0e-6, "grille autonome : la phrase suit la grille");
    }

    // 0.21 : l'octave d'un accord (Cosmogony 0.12) deplace la partie sous cet accord
    {
        gen::Demande d;
        d.role = gen::Role::basse;
        d.jeu = 0;
        d.harmonie = gen::harmonieLocale();
        const auto idee = gen::composer (gen::base(), d);
        auto t0 = std::make_unique<gen::Table>(), t1 = std::make_unique<gen::Table>();
        gen::Jeu j;
        j.role = gen::Role::basse;
        j.vie = 0.0f;
        j.energie = 0.5f;
        gen::interpreter (idee, d.harmonie, j, 0, *t0);
        auto h = d.harmonie;
        h.cases[1].accord.octave = -1;
        gen::interpreter (idee, h, j, 0, *t1);
        bool ok = t0->nb == t1->nb && t0->nb > 0;
        for (int i = 0; ok && i < t0->nb; ++i)
        {
            const auto& a = t0->notes[(size_t) i];
            const auto& b = t1->notes[(size_t) i];
            const bool dansDeux = a.debut >= 4.0 - 1.0e-9 && a.debut < 8.0 - 1.0e-9;
            ok = b.hauteur == a.hauteur - (dansDeux ? 12 : 0);
        }
        verifier (ok, "octave d'accord : la mesure 2 a l'octave -1 joue une octave plus bas, le reste ne bouge pas");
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
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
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
        {
            // Grille des scenes de Cosmogony : la memoire gardee est publiee, avec le nom de son role
            a.publierScenes (true);
            droz::boson::Scenes zone;
            auto m = std::make_unique<droz::boson::MemoiresPubliees>();
            verifier (zone.lire (a.instancePresence(), *m) && m->pleine (0, 3) && ! m->pleine (0, 4) && m->noms[0][3][0] != 0,
                      "scenes : memoires publiees pour Cosmogony");
        }
        verifier (noteOns > 0, "lecture : des notes sortent");
        juce::MemoryBlock etat;
        a.getStateInformation (etat);
        auto tas_b = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& b = *tas_b;
        b.setStateInformation (etat.getData(), (int) etat.getSize());
        PluginProcessor::Memoire m;
        verifier (b.lireMemoire (3, m) && m.pcProg == 4 && m.role == 1, "memoire : relue avec l'etat");
        a.setPlayHead (nullptr);
    }

    { // 0.5 : lien avec un Biocycles de la meme piste (zone Liens, retrouve par le nom de piste)
        namespace bo = droz::boson;
        auto p = std::make_unique<PluginProcessor>();
        p->prepareToPlay (48000.0, 256);
        const auto nom = "Essai lien " + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64());
        juce::AudioProcessor::TrackProperties tp;
        tp.name = nom;
        p->updateTrackProperties (tp);
        regler (*p, "energie_source", 2.0f); // Fixe
        regler (*p, "energie_fixe", 80.0f);
        regler (*p, "c1_dose", 50.0f);
        p->composerMaintenant();
        p->entretenirLien();
        bo::Pistes pistes;
        bo::Liens liens;
        const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
        auto* c = liens.meneurDeLaPiste (pistes, bo::Source::orbiter, nom.toRawUTF8(), ms);
        verifier (c != nullptr, "lien : Biocycles retrouve l'Orbiter de sa piste");
        if (c != nullptr)
        {
            verifier (std::abs (c->energie.load() - 0.8f) < 1.0e-4f && c->cycleNoires.load() > 0.0f, "lien : energie et grille d'Orbiter publiees");
            // l'atelier entretient aussi le lien en parallele : on laisse au lien le temps de se poser
            const auto attendre = [&] (bool lie)
            {
                for (int k = 0; k < 100 && (p->biocyclesLie.load() != lie); ++k)
                {
                    p->entretenirLien();
                    juce::Thread::sleep (10);
                }
                juce::Thread::sleep (60);
                return p->biocyclesLie.load() == lie;
            };
            const auto compterCc = [&]
            {
                juce::AudioBuffer<float> buf (2, 256);
                juce::MidiBuffer m;
                int n = 0;
                for (int k = 0; k < 4; ++k)
                {
                    m.clear();
                    p->processBlock (buf, m);
                    for (const auto ev : m)
                        n += ev.getMessage().isController() ? 1 : 0;
                }
                return n;
            };
            verifier (! p->biocyclesLie.load() && compterCc() > 0, "lien : sans Biocycles, les courbes d'Orbiter envoient leurs CC");
            c->suiveur.store (0xB10ull);
            c->vuSuiveurMs.store ((uint64_t) juce::Time::getMillisecondCounter() + 1);
            verifier (attendre (true) && p->courbesCoupees(), "lien : Biocycles qui signe = lie");
            { // 0.22 : courbes partagees. Biocycles ouvert avant Orbiter : Orbiter reprend ses courbes, puis l'inverse
                bo::CourbesPartagees zone;
                bo::SynchroCourbes bio (bo::SynchroCourbes::Cote::biocycles, 0xB10ull, 1);
                auto jb = std::make_unique<bo::JeuCourbes>();
                jb->nb = 2;
                jb->c[0].cc = 71;
                jb->c[0].famille = 1;
                jb->c[0].membre = 2;
                jb->c[0].longueurNoires = 32.0f;
                jb->c[0].bas = 0.25f;
                jb->c[0].haut = 0.75f;
                std::strcpy (jb->c[0].nom, "Cutoff");
                droz::courbes::Courbe dessin;
                dessin.ajouter (0.0f, 0.2f);
                dessin.ajouter (0.3f, 0.9f);
                dessin.ajouter (0.7f, 0.4f);
                bo::ecrirePoints (dessin, jb->c[0]);
                droz::courbes::Courbe forme2;
                droz::courbes::generer (1, droz::courbes::membre (1, 0), forme2);
                bo::ecrirePoints (forme2, jb->c[1]);
                int repris = 0;
                const auto remplirB = [&] (bo::JeuCourbes& j) { j = *jb; };
                const auto appliquerB = [&] (const bo::JeuCourbes& j) { *jb = j; ++repris; };
                p->synchroniserCourbes(); // cree l'ensemble, attend (Biocycles plus ancien)
                auto* e = zone.ensemble (p->instancePresence(), false, ms);
                verifier (e != nullptr, "courbes partagees : Orbiter lie ouvre l'ensemble de sa piste");
                if (e != nullptr)
                {
                    const uint64_t t0 = (uint64_t) juce::Time::getMillisecondCounter() + 1;
                    const bool publie = bio.pas (*e, t0, remplirB, appliquerB) == bo::SynchroCourbes::Fait::publie;
                    p->synchroniserCourbes();
                    const auto v = [&] (const char* id) { return p->apvts.getRawParameterValue (id)->load(); };
                    droz::courbes::Courbe vue;
                    p->courbeAffichee (0, vue);
                    verifier (publie && p->courbesVisibles.load() == 2 && (int) v ("c1_cc") == 71 && (int) v ("c1_famille") == 1
                                  && (int) v ("c1_forme") == 3 && (int) v ("c1_mesures") == 3 && std::abs (v ("c1_dose") - 50.0f) < 0.6f
                                  && std::abs (v ("c1_base") - 64.0f) < 1.1f && vue.memeForme (dessin)
                                  && p->apvts.state.getProperty ("c1_nom").toString() == "Cutoff",
                              "courbes partagees : Orbiter ouvert apres Biocycles reprend ses courbes (CC, forme, longueur, plage, points, nom)");
                    regler (*p, "c2_cc", 33.0f);
                    p->synchroniserCourbes();
                    const auto f = bio.pas (*e, t0 + 300, remplirB, appliquerB);
                    verifier (f == bo::SynchroCourbes::Fait::repris && jb->c[1].cc == 33 && repris == 1,
                              "courbes partagees : une courbe changee dans Orbiter passe dans Biocycles");
                    p->synchroniserCourbes();
                    verifier (bio.pas (*e, t0 + 400, remplirB, appliquerB) == bo::SynchroCourbes::Fait::rien, "courbes partagees : pas de renvoi en boucle");
                }
                p->courbesVisibles = 4;
            }
            regler (*p, "c1_base", 30.0f); // une courbe qui bougerait
            verifier (compterCc() == 0, "lien : courbes d'Orbiter muettes");
            p->garderCourbes = true;
            regler (*p, "c1_base", 90.0f);
            verifier (compterCc() > 0, "lien : Garder les courbes d'Orbiter les rallume");
            c->vuSuiveurMs.store (1);
            verifier (attendre (false), "lien : Biocycles parti = delie");
        }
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

    { // 0.9.1 (Zomban 22/12) : le silence du drop tombe AVANT l'impact (respiration), Orbiter rejoue sur l'impact
        droz::boson::Lien lien;
        const uint64_t instance = 0x0B17E3u;
        if (lien.devenirMeneur (instance, (uint64_t) juce::Time::getMillisecondCounter() + 1))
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
            } tete;
            droz::boson::Etat e;
            e.lecture = 1;
            e.drop = droz::boson::PhaseDrop::montee;
            e.monteeMesures = 4;
            e.respiration = 3; // deux temps
            e.mesureImpact = 32.0;
            e.positionNoires = 24.0;
            lien.publier (e);
            auto p = std::make_unique<PluginProcessor>();
            p->prepareToPlay (48000.0, 512);
            p->setPlayHead (&tete);
            regler (*p, "role", 5.0f);  // arpege : une note a chaque pas
            regler (*p, "jeu", 0.0f);
            regler (*p, "energie_source", 2.0f);
            regler (*p, "energie_fixe", 90.0f);
            tete.ppq = 24.0;
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer m;
            p->processBlock (buf, m);
            p->composerMaintenant();
            int avant = 0, pendant = 0, apres = 0;
            const double pasBloc = 512.0 / 48000.0 * 2.0;
            for (; tete.ppq < 40.0; tete.ppq += pasBloc)
            {
                const auto phase = tete.ppq < 30.0 ? droz::boson::PhaseDrop::montee
                                   : (tete.ppq < 32.25 ? droz::boson::PhaseDrop::respiration : droz::boson::PhaseDrop::impact);
                // (Cosmogony annonce l'impact un peu apres qu'il tombe, l'atelier d'Orbiter tourne a son rythme)
                if (phase != e.drop || std::floor (tete.ppq) != std::floor (e.positionNoires))
                {
                    e.drop = phase;
                    e.positionNoires = tete.ppq;
                    lien.publier (e);
                    p->composerMaintenant();
                }
                m.clear();
                p->processBlock (buf, m);
                for (const auto x : m)
                    if (x.getMessage().isNoteOn())
                    {
                        const double t = tete.ppq + x.samplePosition / 48000.0 * 2.0;
                        if (t < 30.0) ++avant;
                        else if (t < 32.0) ++pendant;
                        else if (t < 35.5) ++apres;
                    }
            }
            std::printf ("  (drop : %d notes avant, %d dans la respiration, %d dans la mesure de l'impact)\n", avant, pendant, apres);
            verifier (avant > 0 && pendant == 0, "drop : silence pendant la respiration (2 temps avant l'impact)");
            verifier (apres > 0, "drop : Orbiter rejoue des la mesure de l'impact");
            p->setPlayHead (nullptr);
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

        auto tas_p = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& p = *tas_p;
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
        static const char* nomsPages[5] = { "jeu", "sortie", "memoires", "courbes", "interactions" };
        for (int page = 0; page < 5; ++page)
        {
            auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
            auto& a = *tas_a;
            a.prepareToPlay (48000.0, 512);
            a.pageAffichee = page;
            a.garderDans (0);
            a.garderDans (2);
            a.caseJouee = 2;
            for (int c = 0; c < 4; ++c)
                regler (a, ("c" + juce::String (c + 1) + "_dose").toRawUTF8(), 30.0f + 10.0f * (float) c);
            if (page == 3)
            {
                regler (a, "c2_muette", 1.0f); // 0.20 : une courbe muette (M allume)
                a.apvts.state.setProperty ("c1_nom", "Cutoff", nullptr); // 0.20 : le nom du parametre mappe
            }
            if (page == 4)
            {
                regler (a, "kick", 2.0f);
                regler (a, "snare", 1.0f);
                regler (a, "kick_dose", 80.0f);
                regler (a, "snare_dose", 40.0f);
                regler (a, "clave", 70.0f);
            }
            for (int k = 0; k < 12; ++k) // 0.10 : quelques tours d'atelier pour les vignettes des jeux
                a.composerMaintenant();
            std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
            ed->setSize (1080, 860);
            if (page == 0) // 0.14 : le selecteur d'idees ouvert, puis la page Jeu seule
            {
                regler (a, "force_globale", 80.0f);
                auto* pe = dynamic_cast<PluginEditor*> (ed.get());
                pe->ouvrirIdees ((int) a.apvts.getRawParameterValue ("jeu")->load());
                for (int k = 0; k < 8; ++k)
                    a.composerMaintenant();
                const auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
                juce::File fi (juce::String (dossier) + "/orbiter-idees.png");
                fi.deleteFile();
                juce::FileOutputStream oi (fi);
                juce::PNGImageFormat().writeImageToStream (im, oi);
                pe->ouvrirIdees (-2);
            }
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
        // 0.16 : fenetres bas et droite (page de droite etroite), et repliees
        struct Dispo16 { const char* nom; int code; };
        static const Dispo16 dispos[] = { { "16-droite-jeu", 2 | (0 << 4) }, { "16-droite-interactions", 3 | (4 << 4) },
                                          { "16-droite-courbes", 0 | (3 << 4) }, { "16-replie", 0 | (2 << 4) | 256 | 512 } };
        for (const auto& dsp : dispos)
        {
            auto tas_a = std::make_unique<PluginProcessor>();
            auto& a = *tas_a;
            a.prepareToPlay (48000.0, 512);
            a.disposition = dsp.code;
            for (int k = 0; k < 12; ++k)
                a.composerMaintenant();
            std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
            ed->setSize (1080, 860);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (juce::String (dossier) + "/orbiter-" + dsp.nom + ".png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
            verifier (a.disposition.load() == dsp.code, "fenetres : la disposition est gardee");
        }

        // 0.4 : roles, piano roll chromatique, tiroirs Vie et Grille
        struct Vue04 { const char* nom; int role; bool chromatique; int tiroir; bool autonome; };
        static const Vue04 vues[] = { { "lead-gamme", 6, false, 0, false }, { "basse-chromatique", 1, true, 0, false },
                                      { "arpege", 5, false, 0, false }, { "pad", 3, true, 0, false },
                                      { "tiroir-vie", 1, false, 1, false }, { "tiroir-grille", 4, false, 2, true },
                                      { "05-acid", 8, false, 0, false }, { "05-percs", 9, true, 0, false },
                                      { "05-earcandy", 10, false, 0, false }, { "05-transitions", 11, true, 0, false },
                                      { "10-avance", 1, false, 3, false }, { "13-pad-avance", 3, false, 3, false } };
        for (const auto& vu : vues)
        {
            auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
            auto& a = *tas_a;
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
            for (int k = 0; k < 12; ++k)
                a.composerMaintenant();
            std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
            ed->setSize (1080, 860);
            if (auto* pe = dynamic_cast<PluginEditor*> (ed.get()))
                pe->ouvrirTiroir (vu.tiroir);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (juce::String (dossier) + (vu.role >= 8 || vu.tiroir == 3 ? "/orbiter-" : "/orbiter-04-") + vu.nom + ".png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
    }

    if (const char* dossier = std::getenv ("ORBITER_CAPTURES"))
    {
        // 0.5 : Biocycles lie sur la piste (bouton dans l'en-tete, onglet Courbes cache)
        namespace bo = droz::boson;
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
        a.prepareToPlay (48000.0, 512);
        const juce::String nom ("Capture lien");
        juce::AudioProcessor::TrackProperties tp;
        tp.name = nom;
        a.updateTrackProperties (tp);
        regler (a, "role", 1.0f);
        a.composerMaintenant();
        a.entretenirLien();
        bo::Pistes pistes;
        bo::Liens liens;
        if (auto* c = liens.meneurDeLaPiste (pistes, bo::Source::orbiter, nom.toRawUTF8(), (uint64_t) juce::Time::getMillisecondCounter() + 1))
        {
            c->suiveur.store (0xB10ull);
            c->vuSuiveurMs.store ((uint64_t) juce::Time::getMillisecondCounter() + 1);
            for (int k = 0; k < 50 && ! a.biocyclesLie.load(); ++k)
            {
                a.entretenirLien();
                juce::Thread::sleep (5);
            }
            std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
            ed->setSize (1000, 760);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (juce::String (dossier) + "/orbiter-05-biocycles-lie.png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
    }

    // Bibliotheque : une phrase enregistree puis chargee ailleurs rejoue la meme partie ; banque de 16 patterns
    {
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
        auto tas_b = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& b = *tas_b;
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
        verifier (neutre.aContexte && ! neutre.contexte.grille.empty(), "bibliotheque : la phrase garde son harmonie (en degres)");
        {
            // Une phrase venue d'ailleurs (un .mid, un autre plugin) : rendue dans l'harmonie qui joue, remise en fonctions.
            auto tas_d = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
            auto& d = *tas_d;
            d.prepareToPlay (48000.0, 256);
            regler (d, "vie", 0.0f);
            d.composerMaintenant();
            verifier (d.chargerPresetPhrase ("longueur=16\nnotes=0,4,0,100;4,4,4,100;8,4,7,100\ntonique=0\ngamme=ab5\ngrille=1,0,0,0,16,0\n"),
                      "bibliotheque : phrase sans idee d'Orbiter chargee (rendue dans l'harmonie)");
            d.composerMaintenant();
            d.composerMaintenant();
            auto vd = std::make_unique<PluginProcessor::Vue>();
            d.lireVue (*vd);
            verifier (vd->table.nb > 0, "bibliotheque : la phrase venue d'ailleurs joue");
            droz::biblio::Phrase relue;
            verifier (droz::biblio::lirePhrase (d.presetPhrase(), relue) && ! relue.fonctions.empty(),
                      "bibliotheque : la phrase venue d'ailleurs se range en fonctions");
            verifier (! d.chargerPresetPhrase ("longueur=16\nnotes=\n"), "bibliotheque : phrase vide refusee");
        }
        verifier (! b.chargerPresetPhrase ("n'importe quoi"), "bibliotheque : preset illisible sans plantage");

        b.rangerPattern (3, "essai");
        verifier (b.patternPlein (3) && ! b.patternPlein (4), "patterns : case 4 rangee");
        juce::MemoryBlock etat;
        b.getStateInformation (etat);
        auto tas_c = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& c = *tas_c;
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
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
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
        struct Rendu { const char* nom; int role; int jeu; int style = 0; };
        using S = gen::Style;
        static const Rendu rendus[] = { { "acid-classique", 8, 1 }, { "acid-minimal", 8, 3 }, { "acid-squelch", 8, 4 },
                                        { "percs-euclide-5-16-pluck", 9, 1 }, { "percs-cellules-bois", 9, 5 },
                                        { "earcandy-melange", 10, 0 }, { "transitions-fins-de-grille", 11, 2 },
                                        // 0.19 : la basse dans chaque nouveau style
                                        { "style-trip-hop-basse", 1, 4, (int) S::tripHop }, { "style-deep-dubstep-basse", 1, 4, (int) S::deepDubstep },
                                        { "style-electro-basse", 1, 4, (int) S::electro }, { "style-downtempo-basse", 1, 4, (int) S::downtempo },
                                        { "style-organic-house-basse", 1, 4, (int) S::organicHouse }, { "style-psytrance-basse", 1, 4, (int) S::psytrance },
                                        { "style-drum-bass-basse", 1, 4, (int) S::drumBass }, { "style-acid-house-basse", 1, 4, (int) S::acidHouse },
                                        { "style-lofi-basse", 1, 4, (int) S::lofi }, { "style-afro-house-basse", 1, 4, (int) S::afroHouse },
                                        { "style-uk-bass-basse", 1, 4, (int) S::ukBass }, { "style-riddim-basse", 1, 4, (int) S::riddim },
                                        { "style-glitch-hop-basse", 1, 4, (int) S::glitchHop }, { "style-future-garage-basse", 1, 4, (int) S::futureGarage } };
        for (const auto& r : rendus)
        {
            Tete tete;
            auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
            auto& a = *tas_a;
            a.prepareToPlay (48000.0, 512);
            a.setPlayHead (&tete);
            regler (a, "role", (float) r.role);
            regler (a, "jeu", (float) r.jeu);
            regler (a, "style", (float) r.style);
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

    // Bibliotheque (0.4.2) : une memoire garde la phrase chargee ; une grille Harmonie devient la grille d'Orbiter
    {
        auto tas_a = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& a = *tas_a;
        auto tas_b = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& b = *tas_b;
        a.prepareToPlay (48000.0, 256);
        b.prepareToPlay (48000.0, 256);
        regler (a, "role", 6.0f);
        a.composerMaintenant();
        const auto phrase = a.presetPhrase();
        droz::biblio::Phrase pa;
        droz::biblio::lirePhrase (phrase, pa);
        verifier (b.chargerPresetPhrase (phrase), "memoire phrase : phrase chargee");
        b.composerMaintenant();
        b.composerMaintenant();
        b.garderDans (5);
        juce::MemoryBlock etat;
        b.getStateInformation (etat);
        auto tas_c = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& c = *tas_c;
        c.prepareToPlay (48000.0, 256);
        c.setStateInformation (etat.getData(), (int) etat.getSize());
        PluginProcessor::Memoire m;
        verifier (c.lireMemoire (5, m) && ! m.phrase.empty(), "memoire phrase : gardee dans l'etat");
        c.demander (PluginProcessor::Geste::regenerer);
        c.composerMaintenant();
        c.rappeler (5);
        c.composerMaintenant();
        c.composerMaintenant();
        droz::biblio::Phrase pc;
        droz::biblio::lirePhrase (c.presetPhrase(), pc);
        verifier (! pa.fonctions.empty() && pc.fonctions == pa.fonctions, "memoire phrase : le rappel rejoue la phrase chargee");

        // Harmonie
        std::vector<droz::boson::Accord> g (3);
        g[0].degre = 1; g[0].duree = 16;
        g[1].degre = 6; g[1].duree = 16;
        g[2].degre = 4; g[2].duree = 32;
        droz::biblio::Preset h;
        h.format = droz::biblio::format::harmonie;
        h.contenu = droz::biblio::ecrireHarmonie (g);
        orbiter_presets::charger (a, h);
        a.composerMaintenant();
        a.composerMaintenant();
        auto va = std::make_unique<PluginProcessor::Vue>();
        a.lireVue (*va);
        verifier (va->autonome && va->harmonie.nbCases == 3 && std::abs (va->harmonie.cycle - 16.0) < 1.0e-6
                      && va->harmonie.cases[1].accord.degre == 6,
                  "harmonie : la grille chargee joue dans Orbiter (autonome)");
        auto relue = orbiter_presets::fabriquer (a, droz::biblio::sc::harmonie);
        std::vector<droz::boson::Accord> g2;
        verifier (relue && droz::biblio::lireHarmonie (relue->contenu, g2) && g2.size() == 3 && g2[2].duree == 32,
                  "harmonie : la grille d'Orbiter se range");
        // Grille rangee par Cosmogony 0.8 (durees en ticks, 48 par mesure) : une mesure reste une mesure
        h.plugin = "cosmogony";
        h.contenu = "pas=1,0,0,0,48,0;6,0,0,0,48,0;4,0,0,0,96,0\n";
        orbiter_presets::charger (a, h);
        a.composerMaintenant();
        a.composerMaintenant();
        a.lireVue (*va);
        verifier (va->harmonie.nbCases == 3 && std::abs (va->harmonie.cycle - 16.0) < 1.0e-6, "harmonie : une grille de Cosmogony garde ses durees");
        a.demander (PluginProcessor::Geste::grille);
        a.composerMaintenant();
        a.composerMaintenant();
        a.lireVue (*va);
        verifier (! (va->harmonie.nbCases == 3 && va->harmonie.cases[1].accord.degre == 6 && va->harmonie.cases[2].accord.degre == 4),
                  "harmonie : Generer revient au generateur");
    }

    // 21/12 : mode Gamme = seulement les notes de la gamme ; grille changee a la main gardee dans l'etat ; Ctrl+Z
    {
        auto tas_g = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& g = *tas_g;
        g.prepareToPlay (48000.0, 512);
        regler (g, "role", 6.0f); // lead : passages chromatiques possibles
        regler (g, "vie", 100.0f);
        g.pianoGamme = true;
        bool horsGamme = false, notes = false;
        auto vg = std::make_unique<PluginProcessor::Vue>();
        for (int k = 0; k < 6; ++k)
        {
            g.demander (PluginProcessor::Geste::regenerer);
            g.composerMaintenant();
            g.composerMaintenant();
            g.lireVue (*vg);
            for (int i = 0; i < vg->table.nb; ++i)
                if (const int hn = vg->table.notes[(size_t) i].hauteur; hn >= 0)
                {
                    notes = true;
                    horsGamme = horsGamme || ! vg->harmonie.dansGamme (hn % 12);
                }
        }
        verifier (notes && ! horsGamme, "gamme : en mode Gamme, aucune note hors de la gamme");

        std::vector<droz::boson::Accord> grille (3);
        grille[0].degre = 1; grille[0].duree = 8; // une demi-mesure
        grille[1].degre = 5; grille[1].duree = 8;
        grille[2].degre = 6; grille[2].duree = 16;
        g.chargerGrille (grille);
        g.composerMaintenant();
        g.composerMaintenant();
        verifier (g.grilleALaMain(), "cases : la grille changee a la main est retenue");
        juce::MemoryBlock etat;
        g.getStateInformation (etat);
        auto tas_g2 = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& g2 = *tas_g2;
        g2.prepareToPlay (48000.0, 512);
        g2.setStateInformation (etat.getData(), (int) etat.getSize());
        g2.composerMaintenant();
        g2.composerMaintenant();
        g2.lireVue (*vg);
        verifier (g2.grilleALaMain() && vg->harmonie.nbCases == 3 && vg->harmonie.cases[1].accord.degre == 5
                      && std::abs (vg->harmonie.cases[0].duree - 2.0) < 1.0e-6,
                  "cases : la grille a la main (demi-mesures comprises) revient avec le projet");
        g2.oublierGrille();
        g2.composerMaintenant();
        g2.composerMaintenant();
        verifier (! g2.grilleALaMain(), "cases : Revenir a la grille generee");

        {
            PluginEditor ed (g);
            const float avant = g.apvts.getRawParameterValue ("vie")->load();
            regler (g, "vie", 10.0f);
            ed.keyPressed (juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)); // note la photo, puis annule
            const bool annule = std::abs (g.apvts.getRawParameterValue ("vie")->load() - avant) < 0.01f;
            ed.keyPressed (juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0));
            const bool refait = std::abs (g.apvts.getRawParameterValue ("vie")->load() - 10.0f) < 0.01f;
            verifier (annule && refait, "ctrl+z : annule puis refait un reglage");
        }
        g.releaseResources();
        g2.releaseResources();
    }

    // 0.8 : la grille editee a la main devient la phrase jouee, et revient avec le projet
    {
        auto tas_e = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& e = *tas_e;
        e.prepareToPlay (48000.0, 512);
        regler (e, "grille_source", 1.0f); // grille propre : un Cosmogony lance a cote (autre test) ne change pas l'harmonie
        regler (e, "role", 1.0f); // basse
        regler (e, "vie", 0.0f);
        regler (e, "octave", 1.0f);
        e.composerMaintenant();
        e.composerMaintenant();
        auto ve = std::make_unique<PluginProcessor::Vue>();
        e.lireVue (*ve);
        std::vector<gen::Note> notes;
        gen::Note n1; n1.debut = 0.0; n1.fin = 1.0; n1.hauteur = (int16_t) (57 + 12); n1.force = 100; // la2 + l'octave reglee
        gen::Note n2; n2.debut = 2.5; n2.fin = 3.0; n2.hauteur = (int16_t) (64 + 12); n2.force = 100;
        notes.push_back (n1);
        notes.push_back (n2);
        e.imposerNotes (notes, ve->harmonie, ve->table.cycle);
        e.composerMaintenant();
        e.composerMaintenant();
        e.lireVue (*ve);
        const auto trouve = [&] (const PluginProcessor::Vue& v, double debut, int hauteur) {
            for (int i = 0; i < v.table.nb; ++i)
                if (std::abs (v.table.notes[(size_t) i].debut - debut) < 1.0e-6 && v.table.notes[(size_t) i].hauteur == hauteur)
                    return true;
            return false;
        };
        verifier (trouve (*ve, 0.0, 69) && trouve (*ve, 2.5, 76), "edition : les notes posees a la main jouent (octave comprise)");
        juce::MemoryBlock etat;
        e.getStateInformation (etat);
        auto tas_e2 = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
        auto& e2 = *tas_e2;
        e2.prepareToPlay (48000.0, 512);
        e2.setStateInformation (etat.getData(), (int) etat.getSize());
        e2.composerMaintenant();
        e2.composerMaintenant();
        auto ve2 = std::make_unique<PluginProcessor::Vue>();
        e2.lireVue (*ve2);
        if (! trouve (*ve2, 2.5, 76))
        {
            std::printf ("[diag] e2 imposee=%d nb=%d octave=%.1f etat=%d :", (int) e2.phraseImposee(), ve2->table.nb,
                         e2.apvts.getRawParameterValue ("octave")->load(), (int) etat.getSize());
            for (int i = 0; i < ve2->table.nb && i < 12; ++i)
                std::printf (" %.2f/%d", ve2->table.notes[(size_t) i].debut, (int) ve2->table.notes[(size_t) i].hauteur);
            std::printf ("\n");
        }
        verifier (trouve (*ve2, 2.5, 76), "edition : la partie editee revient avec le projet");
        e.releaseResources();
        e2.releaseResources();
    }

    // 0.9 : la clave du morceau (publiee par un Drum Sequencer) appuie les accents de la basse
    {
        droz::boson::Claves zone;
        const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
        const uint64_t moi = 0xC1A7E0000000ull + (uint64_t) (ms & 0xffff);
        auto* c = zone.prendre (moi, ms);
        droz::boson::Clave k;
        k.source = droz::boson::Source::drumSequencer;
        k.pas = 16;
        k.mesures = 1;
        k.accents[0] = (1u << 0) | (1u << 3) | (1u << 6) | (1u << 10) | (1u << 12); // 3-3-4-2-4 (son)
        if (c != nullptr)
            droz::boson::Claves::ecrire (*c, k, ms);
        const auto forces = [&] (float dose, int& surAccent, int& horsAccent, int& nbAccent, int& nbHors) {
            auto tas_p = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
            auto& p = *tas_p;
            p.prepareToPlay (48000.0, 512);
            regler (p, "grille_source", 1.0f);
            regler (p, "role", 1.0f); // basse
            regler (p, "vie", 0.0f);
            regler (p, "subdivision", 3.0f); // doubles croches : une note sur chaque pas
            regler (p, "clave", dose);
            p.composerMaintenant();
            p.composerMaintenant();
            auto v = std::make_unique<PluginProcessor::Vue>();
            p.lireVue (*v);
            surAccent = horsAccent = nbAccent = nbHors = 0;
            for (int i = 0; i < v->table.nb; ++i)
            {
                const auto& n = v->table.notes[(size_t) i];
                const double s = n.debut / 0.25;
                const auto r = (int64_t) std::llround (s);
                if (std::abs (s - (double) r) > 0.05 || n.hauteur < 0)
                    continue;
                if (k.accent (r)) { surAccent += n.force; ++nbAccent; }
                else { horsAccent += n.force; ++nbHors; }
            }
            const bool suit = p.suitUneClave();
            p.releaseResources();
            return suit;
        };
        int sa0, ha0, na0, nh0, sa, ha, na, nh;
        forces (0.0f, sa0, ha0, na0, nh0);
        const bool suit = forces (50.0f, sa, ha, na, nh);
        const double ecartSans = na0 > 0 && nh0 > 0 ? (double) sa0 / na0 - (double) ha0 / nh0 : 0.0;
        const double ecartAvec = na > 0 && nh > 0 ? (double) sa / na - (double) ha / nh : 0.0;
        std::printf ("     clave : ecart de velocite accents/autres %.1f sans, %.1f avec (%d/%d notes)\n", ecartSans, ecartAvec, na, nh);
        verifier (c == nullptr || (suit && ecartAvec > ecartSans + 15.0), "clave : la basse appuie les accents de la clave du morceau");
        if (c != nullptr)
            zone.quitter (moi);
    }

    // 0.10 Interactions : la basse evite la snare (plus aucune attaque sur ses frappes) ; suit un autre Orbiter
    {
        const auto attaques = [&] (const char* rel, float valRel, uint16_t frappes, int source, int& sur, int& hors) {
            auto tas_p = std::make_unique<PluginProcessor>(); // sur le tas : 300 Ko, pile de 1 Mo sous Windows
            auto& p = *tas_p;
            p.prepareToPlay (48000.0, 512);
            regler (p, "grille_source", 1.0f);
            regler (p, "role", 1.0f);
            regler (p, "vie", 0.0f);
            regler (p, "subdivision", 3.0f);
            regler (p, "clave", 0.0f);
            regler (p, "phrase_plan", 0.0f); // 0.21 : on compare les attaques d'une meme ligne, sans variation de phrase
            regler (p, "liaisons", 0.0f);
            regler (p, rel, valRel);
            regler (p, "snare_dose", 100.0f);
            regler (p, "orb1_dose", 100.0f);
            p.poserFrappesPourTest (source, frappes);
            p.composerMaintenant();
            p.composerMaintenant();
            auto v = std::make_unique<PluginProcessor::Vue>();
            p.lireVue (*v);
            sur = hors = 0;
            for (int i = 0; i < v->table.nb; ++i)
            {
                const auto& n = v->table.notes[(size_t) i];
                const int pas = (int) std::lround (std::fmod (n.debut, 4.0) * 4.0) % 16;
                ((frappes >> pas) & 1u) ? ++sur : ++hors;
            }
            p.releaseResources();
        };
        const uint16_t snare = (1u << 4) | (1u << 12);
        int sur0, hors0, sur1, hors1;
        attaques ("snare", 0.0f, snare, 1, sur0, hors0);
        attaques ("snare", 2.0f, snare, 1, sur1, hors1);
        std::printf ("     interactions : snare ignoree %d/%d, evitee %d/%d (attaques sur / hors frappes)\n", sur0, hors0, sur1, hors1);
        verifier (sur0 > 0 && sur1 == 0 && hors1 >= hors0 - 2, "interactions : la basse evite la snare");
        attaques ("orb1", 1.0f, (uint16_t) 0x1111, 3, sur1, hors1);
        std::printf ("     interactions : suit l'Orbiter A %d/%d\n", sur1, hors1);
        verifier (sur1 > 0 && hors1 < hors0, "interactions : suit un autre Orbiter (moins de notes hors de ses attaques)");
    }

    // 0.14 Selecteur d'idees : 12 cartes du role, d'un jeu ou de tous ; poser une carte = son jeu et sa graine
    {
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        a.prepareToPlay (48000.0, 512);
        regler (a, "role", 1.0f);
        a.composerMaintenant();
        a.demanderCartes (2, 0);
        for (int k = 0; k < 8; ++k)
            a.composerMaintenant();
        int pretes = 0, avecNotes = 0, duJeu = 0;
        std::set<uint64_t> graines, dessins;
        PluginProcessor::Carte c3;
        for (int k = 0; k < PluginProcessor::nbCartes; ++k)
        {
            PluginProcessor::Carte c;
            if (! a.lireCarte (k, c))
                continue;
            ++pretes;
            avecNotes += c.apercu.nb > 0 ? 1 : 0;
            duJeu += c.jeu == 2 ? 1 : 0;
            graines.insert (c.graine);
            uint64_t h = 1469598103934665603ull;
            for (int n = 0; n < c.apercu.nb; ++n)
                h = (h ^ (uint64_t) std::lround (c.apercu.y[(size_t) n] * 1000.0f + c.apercu.x[(size_t) n] * 100000.0f)) * 1099511628211ull;
            dessins.insert (h);
            if (k == 3)
                c3 = c;
        }
        verifier (pretes == 12 && avecNotes == 12 && duJeu == 12 && graines.size() == 12, "idees : 12 cartes du jeu choisi, toutes differentes");
        std::printf ("     idees : %d dessins differents sur 12\n", (int) dessins.size());
        verifier (dessins.size() >= 6, "idees : les cartes montrent des idees differentes");
        a.demanderCartes (-1, 0);
        for (int k = 0; k < 8; ++k)
            a.composerMaintenant();
        std::set<int> jeux;
        for (int k = 0; k < PluginProcessor::nbCartes; ++k)
            if (PluginProcessor::Carte c; a.lireCarte (k, c))
                jeux.insert (c.jeu);
        verifier (jeux.size() > 4, "idees : tous les jeux melanges");
        a.choisirCarte (c3.jeu, c3.graine, c3.mutation);
        a.composerMaintenant();
        const auto txt = juce::String (a.presetPhrase());
        a.choisirCarte (c3.jeu, PluginProcessor::graineCarte (c3.jeu, 5), 0);
        a.composerMaintenant();
        verifier (a.ideeDroz() == 5, "tablette : l'idee qui joue est reconnue");
        a.choisirCarte (c3.jeu, c3.graine, c3.mutation);
        a.composerMaintenant();
        verifier ((int) a.apvts.getRawParameterValue ("jeu")->load() == c3.jeu
                      && txt.contains ("graine=" + juce::String::toHexString ((juce::int64) c3.graine))
                      && txt.contains ("mutation=" + juce::String ((int) c3.mutation)),
                  "idees : poser une carte prend son jeu et sa graine");
        verifier (a.nbIdeesPassees() >= 1, "idees : l'idee d'avant part dans Avant");
    }

    // 0.20 Bibliotheque facon DS : cartes d'un autre role, d'un style, d'une intensite ; poser change role, style, energie
    {
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        a.prepareToPlay (48000.0, 512);
        regler (a, "role", 1.0f); // basse
        a.composerMaintenant();
        // tout melange : styles et intensites varies, role de la piste
        a.demanderCartes (-1, 0);
        for (int k = 0; k < 8; ++k)
            a.composerMaintenant();
        std::set<int> styles, intensites;
        int roleOk = 0;
        for (int k = 0; k < PluginProcessor::nbCartes; ++k)
            if (PluginProcessor::Carte c; a.lireCarte (k, c))
            {
                styles.insert (c.style);
                intensites.insert (c.intensite);
                roleOk += c.role == 1 ? 1 : 0;
            }
        verifier (roleOk == 12 && styles.size() >= 5 && intensites.size() >= 3 && *styles.begin() >= 1,
                  "bibliotheque : 12 cartes du role de la piste, styles et intensites melanges");
        // filtres : role lead (5), style psytrance, intensite 1 puis 5 : moins de notes a 1 qu'a 5
        const int psy = (int) gen::Style::downtempo; // un style ou les notes tiennent dans la vignette (48 au plus)
        int notes1 = 0, notes5 = 0, filtreOk = 0;
        PluginProcessor::Carte choisie;
        for (int inten : { 1, 5 })
        {
            a.demanderCartes (-1, 0, 5, psy, inten);
            for (int k = 0; k < 8; ++k)
                a.composerMaintenant();
            for (int k = 0; k < PluginProcessor::nbCartes; ++k)
                if (PluginProcessor::Carte c; a.lireCarte (k, c))
                {
                    filtreOk += (c.role == 5 && c.style == psy && c.intensite == inten) ? 1 : 0;
                    (inten == 1 ? notes1 : notes5) += c.apercu.nb;
                    if (k == 2 && inten == 5)
                        choisie = c;
                }
        }
        std::printf ("     bibliotheque : %d notes a l'intensite 1, %d a l'intensite 5\n", notes1, notes5);
        verifier (filtreOk == 24, "bibliotheque : les filtres role, style et intensite sont respectes");
        verifier (notes1 < notes5, "bibliotheque : l'apercu montre l'intensite (moins de notes a 1 qu'a 5)");
        a.choisirCarte (choisie);
        a.composerMaintenant();
        verifier ((int) a.apvts.getRawParameterValue ("role")->load() == 5 && (int) a.apvts.getRawParameterValue ("style")->load() == psy
                      && std::abs (a.apvts.getRawParameterValue ("energie_fixe")->load() - 90.0f) < 0.6f
                      && (int) a.apvts.getRawParameterValue ("jeu")->load() == choisie.jeu,
                  "bibliotheque : poser la carte d'un autre role prend role, style, intensite et jeu");
        // la pre-ecoute est gardee dans le projet
        a.biblioPreecoute = true;
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        auto pb = std::make_unique<PluginProcessor>();
        pb->setStateInformation (mb.getData(), (int) mb.getSize());
        verifier (pb->biblioPreecoute.load(), "bibliotheque : la case pre-ecoute est gardee");
    }
    // 0.20 : muter une seule courbe (son M) ; les autres sortent toujours
    {
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        a.prepareToPlay (48000.0, 512);
        regler (a, "c1_dose", 80.0f);
        regler (a, "c2_dose", 80.0f);
        regler (a, "c1_cc", 21.0f);
        regler (a, "c2_cc", 22.0f);
        regler (a, "c1_muette", 1.0f);
        regler (a, "phrase_muette", 1.0f);
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        std::set<int> ccs;
        for (int b = 0; b < 400; ++b)
        {
            midi.clear();
            buf.clear();
            a.processBlock (buf, midi);
            for (const auto md : midi)
                if (md.getMessage().isController())
                    ccs.insert (md.getMessage().getControllerNumber());
        }
        verifier (ccs.count (22) == 1 && ccs.count (21) == 0 && ccs.count (74) == 0, "courbes : M coupe une seule courbe (et la phrase seule)");
    }
    // 0.20 : les 4 styles du DS 0.34 (rangs 39 a 42) ont leur style d'Orbiter
    verifier (PluginProcessor::styleDuLiveDe (39) == gen::Style::deepDubstep && PluginProcessor::styleDuLiveDe (40) == gen::Style::tripHop
                  && PluginProcessor::styleDuLiveDe (41) == gen::Style::electro && PluginProcessor::styleDuLiveDe (42) == gen::Style::idm && PluginProcessor::styleDuLiveDe (43) == gen::Style::suit,
              "styles du DS 0.34 traduits");

    // 0.15 Facade : les grands reglages publies pour Cosmogony (style, role, jeu, vie, clave)
    {
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        regler (a, "role", 3.0f);
        a.mappeur.nommer ("Piste test"); // republie, avec le role pose (declare par le constructeur)
        droz::boson::LienFacade lien;
        auto f = std::make_unique<droz::boson::Facade>();
        const bool lu = lien.partage() && lien.lireInstance (a.mappeur.instance(), *f, (uint64_t) juce::Time::getMillisecondCounter());
        const auto* r = lu ? f->trouver (droz::boson::Grand::role) : nullptr;
        verifier (lu && f->nbGrands == 5 && r != nullptr && r->nbChoix == 12 && juce::String::fromUTF8 (r->texte) == "Pad"
                      && juce::String::fromUTF8 (f->nom) == "Piste test",
                  "facade : style, role, jeu, vie et clave publies pour Cosmogony");
    }

    // 0.16 Fenetres bas et droite : la disposition est gardee dans le projet
    {
        auto pa = std::make_unique<PluginProcessor>();
        pa->disposition = 3 | (4 << 4) | 512;
        juce::MemoryBlock mb;
        pa->getStateInformation (mb);
        auto pb = std::make_unique<PluginProcessor>();
        pb->setStateInformation (mb.getData(), (int) mb.getSize());
        verifier (pb->disposition.load() == (3 | (4 << 4) | 512), "fenetres : la disposition est relue");
        auto pc = std::make_unique<PluginProcessor>();
        verifier (pc->disposition.load() == -1, "fenetres : un projet neuf prend la disposition par defaut");
    }

    // 0.16 Homogeneisation : notes de commande de la carte commune, et un projet d'avant converti
    {
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        const auto val = [&] (const char* id) { auto* p = a.apvts.getParameter (id); return p->convertFrom0to1 (p->getValue()); };
        a.appliquerNote (54);
        verifier (val ("freeze") > 0.5f, "commandes : la note 54 allume Freeze");
        a.appliquerNote (54);
        a.appliquerNote (65);
        verifier (std::abs (val ("octave") - 1.0f) < 0.1f, "commandes : la note 65 monte d'une octave");
        a.appliquerNote (40);
        verifier (a.caseChoisie.load() == 4, "commandes : la note 40 choisit la memoire 5");
        // carte commune : 59 Developper (energie +15), 53 / 63 (drop) ignorees
        {
            using droz::gestes::Commande;
            verifier (droz::gestes::lireNote (59).commande == Commande::developper && droz::gestes::lireNote (61).commande == Commande::depouiller
                          && droz::gestes::lireNote (66).commande == Commande::muter && droz::gestes::lireNote (56).numero == 1,
                      "commandes : la carte commune (59 Developper, 61 Depouiller, 66 Muter, 56 hauteurs)");
            const float f = val ("freeze"), o = val ("octave");
            a.appliquerNote (53); // pas de drop local : rien ne bouge
            a.appliquerNote (63);
            verifier (std::abs (val ("freeze") - f) < 1.0e-6f && std::abs (val ("octave") - o) < 1.0e-6f, "commandes : 53 et 63 (drop) ignorees");
        }
        verifier (std::lround (val ("quantif")) == 0, "quantif : Suit Cosmogony par defaut");
        verifier (std::lround (val ("freeze_longueur")) == 4, "freeze : 1 mesure par defaut");
        // un etat 0.15 (version_etat 1) : quantif « Fin de grille » (2) et freeze sur 2 mesures
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        auto vt = juce::ValueTree::fromXml (*xml);
        vt.setProperty ("version_etat", 1, nullptr);
        vt.getChildWithProperty ("id", "quantif").setProperty ("value", 2, nullptr);
        vt.getChildWithProperty ("id", "freeze_mesures").setProperty ("value", 2, nullptr);
        vt.removeChild (vt.getChildWithProperty ("id", "freeze_longueur"), nullptr);
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*vt.createXml(), vieux);
        auto pb = std::make_unique<PluginProcessor>();
        pb->setStateInformation (vieux.getData(), (int) vieux.getSize());
        const auto valB = [&] (const char* id) { auto* p = pb->apvts.getParameter (id); return p->convertFrom0to1 (p->getValue()); };
        verifier (std::lround (valB ("quantif")) == 4, "etat 0.15 : Fin de grille reste Fin de grille");
        verifier (std::lround (valB ("freeze_longueur")) == 5, "etat 0.15 : freeze 2 mesures reste 2 mesures");
    }

    // 0.14 Force de toutes les notes : 50 % divise les forces par deux, 100 % les laisse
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
        const auto forces = [&] (float f) {
            Tete tete;
            auto pa = std::make_unique<PluginProcessor>();
            auto& a = *pa;
            a.prepareToPlay (48000.0, 512);
            a.setPlayHead (&tete);
            regler (a, "role", 1.0f);
            regler (a, "vie", 0.0f);
            regler (a, "force_globale", f);
            regler (a, "phrase_plan", 0.0f); // graine tiree par instance : sans plan ni liaisons, les trois instances jouent les memes notes
            regler (a, "liaisons", 0.0f);
            a.composerMaintenant();
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            std::vector<int> v;
            for (int i = 0; i < 300; ++i)
            {
                midi.clear();
                a.processBlock (buf, midi);
                for (const auto m : midi)
                    if (m.getMessage().isNoteOn())
                        v.push_back (m.getMessage().getVelocity());
                tete.ppq += 512.0 / 48000.0 * 2.0;
            }
            return v;
        };
        const auto v100 = forces (100.0f), v50 = forces (50.0f), v200 = forces (200.0f);
        bool moitie = ! v100.empty() && v100.size() == v50.size();
        for (size_t i = 0; moitie && i < v100.size(); ++i)
            moitie = std::abs (v50[i] - (int) std::lround (v100[i] * 0.5)) <= 1;
        bool fort = v200.size() == v100.size();
        for (size_t i = 0; fort && i < v100.size(); ++i)
            fort = v200[i] >= v100[i] && v200[i] <= 127;
        verifier (moitie, "force : 50 % divise les forces par deux");
        std::printf ("     force : %d / %d / %d notes\n", (int) v100.size(), (int) v50.size(), (int) v200.size());
        verifier (fort, "force : 200 % joue plus fort sans depasser 127");
    }

    // 0.16 Gestes de Cosmogony : Developper monte l'energie decalee, Depouiller la baisse, Contraster change de jeu
    {
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        const auto val = [&] (const char* id) { auto* p = a.apvts.getParameter (id); return p->convertFrom0to1 (p->getValue()); };
        regler (a, "role", 1.0f);
        const float jeu0 = val ("jeu");
        a.gesteDeveloppement (1);
        verifier (std::abs (val ("energie_decalage") - 15.0f) < 0.5f, "gestes : Developper monte l'energie de 15");
        a.gesteDeveloppement (3);
        verifier (std::abs (val ("energie_decalage") + 10.0f) < 0.5f, "gestes : Depouiller la baisse de 25");
        a.gesteDeveloppement (2);
        verifier (std::abs (val ("jeu") - jeu0) > 0.5f && std::abs (val ("energie_decalage") - 10.0f) < 0.5f, "gestes : Contraster change de jeu et retourne l'energie");
    }

    // 0.12 Courbe de phrase : CC 74 ecrit avec les notes (basse : s'ouvre sur les attaques), eteinte a 0, courbe dessinee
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
        const auto lire = [&] (float cc, bool dessinee, int& nb, int& mini, int& maxi, bool muettes = false) {
            Tete tete;
            auto pa = std::make_unique<PluginProcessor>();
            auto& a = *pa;
            a.prepareToPlay (48000.0, 512);
            a.setPlayHead (&tete);
            regler (a, "role", 1.0f);
            regler (a, "phrase_cc", cc);
            regler (a, "c1_cc", 74.0f);
            regler (a, "c2_dose", muettes ? 80.0f : 0.0f); // une courbe libre sur un autre CC (21 par defaut ou autre)
            regler (a, "courbes_muettes", muettes ? 1.0f : 0.0f);
            if (dessinee)
            {
                for (int k = 0; k < PluginProcessor::pointsPhrase; ++k)
                    a.phraseMain[(size_t) k] = k < PluginProcessor::pointsPhrase / 2 ? 0.1f : 0.9f;
                a.phraseDessinee = true;
            }
            a.composerMaintenant();
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            nb = 0;
            mini = 127;
            maxi = 0;
            for (int i = 0; i < 400; ++i)
            {
                midi.clear();
                a.processBlock (buf, midi);
                for (const auto m : midi)
                {
                    const auto msg = m.getMessage();
                    if (msg.isController() && (msg.getControllerNumber() == 74 || muettes))
                    {
                        ++nb;
                        mini = std::min (mini, msg.getControllerValue());
                        maxi = std::max (maxi, msg.getControllerValue());
                    }
                }
                tete.ppq += 512.0 / 48000.0 * 2.0;
            }
            a.setPlayHead (nullptr);
            a.releaseResources();
        };
        int nb, mini, maxi;
        lire (74.0f, false, nb, mini, maxi);
        std::printf ("     courbe de phrase : %d CC 74, de %d a %d\n", nb, mini, maxi);
        verifier (nb > 20 && maxi - mini >= 15, "courbe de phrase : la basse envoie un CC 74 qui bouge avec ses notes");
        lire (0.0f, false, nb, mini, maxi);
        verifier (nb == 0, "courbe de phrase : eteinte a 0");
        lire (74.0f, true, nb, mini, maxi);
        std::printf ("     courbe dessinee : %d CC 74, de %d a %d\n", nb, mini, maxi);
        verifier (nb > 2 && mini < 50 && maxi > 78, "courbe de phrase : la courbe dessinee au crayon est jouee");
        lire (74.0f, false, nb, mini, maxi, true);
        verifier (nb == 0, "25/12 : Muter coupe toutes les courbes, la courbe de phrase comprise (aucun CC)");
        // etat : la courbe dessinee revient au rechargement
        auto pa = std::make_unique<PluginProcessor>(), pb = std::make_unique<PluginProcessor>();
        for (int k = 0; k < PluginProcessor::pointsPhrase; ++k)
            pa->phraseMain[(size_t) k] = (float) k / (PluginProcessor::pointsPhrase - 1);
        pa->phraseDessinee = true;
        juce::MemoryBlock mb;
        pa->getStateInformation (mb);
        pb->setStateInformation (mb.getData(), (int) mb.getSize());
        verifier (pb->phraseDessinee.load() && std::abs (pb->phraseMain[40].load() - 40.0f / 63.0f) < 0.01f, "courbe de phrase : la courbe dessinee est gardee dans le projet");
    }

    // 0.13 : Reponse, ear candy derriere un shaker, nappe qui evite le lead, piste coupee depuis Cosmogony
    {
        int mini = 99;
        for (uint64_t g = 1; g <= 12; ++g)
        {
            gen::Demande d;
            d.role = gen::Role::contrechant;
            d.jeu = 2;
            d.graine = g;
            droz::boson::Etat e;
            e.nbPas = 8;
            for (int k = 0; k < 8; ++k)
                e.grille[(size_t) k].degre = (int8_t) (k % 2 == 0 ? 1 : 5);
            d.harmonie = gen::harmonieDe (e, nullptr);
            const auto idee = gen::composer (gen::base(), d);
            int demies = 0; // bit 0 : des notes dans les 4 premieres mesures, bit 1 : dans les 4 dernieres
            for (const auto& n : idee.notes)
                demies |= n.debut < 16.0 - 1.0e-6 ? 1 : 2;
            mini = std::min (mini, (demies & 1) + (demies >> 1));
        }
        verifier (mini == 2, "contrechant Reponse : repond dans chaque moitie d'une grille de 8 mesures (12 graines)");
    }
    {
        droz::boson::Lien lien;
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        a.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        for (int m = 100; m < 103; ++m)
        {
            for (int s = 0; s < 16; ++s)
                lien.envoyer (droz::boson::noteJouee (droz::boson::Source::drumSequencer, 0x777777ull, 70, 90, m * 4.0 + s * 0.25));
            for (int s = 0; s < 16; s += 4)
            {
                droz::boson::Evenement k;
                k.type = droz::boson::TypeEvenement::frappe;
                k.source = droz::boson::Source::drumSequencer;
                k.note = 36;
                k.valeur = 100;
                k.positionNoires = m * 4.0 + s * 0.25;
                lien.envoyer (k);
            }
            midi.clear();
            a.processBlock (buf, midi);
        }
        verifier (a.placesPrises() == 0x1111, "ear candy : derriere un shaker en doubles croches, seul le kick garde sa place");

        // Nappe : do 60 tenu sur 4 temps ; le lead a joue si 59 sur le 3e temps du tour d'avant
        auto t = std::make_unique<gen::Table>();
        t->cycle = 16.0;
        t->nb = 2;
        t->notes[0].debut = 0.0; t->notes[0].fin = 4.0; t->notes[0].hauteur = 60; t->notes[0].force = 90;
        t->notes[1].debut = 4.0; t->notes[1].fin = 8.0; t->notes[1].hauteur = 60; t->notes[1].force = 90;
        a.noterMelodie (59, 4 * 16.0 + 2.0);
        a.eviterMelodie (*t, 5);
        verifier (t->notes[0].hauteur == 48 && t->notes[1].hauteur == 60, "nappe : la note a un demi-ton du lead change d'octave, pas les autres");
        t->notes[0].hauteur = 60;
        a.eviterMelodie (*t, 40);
        verifier (t->notes[0].hauteur == 60, "nappe : un lead d'il y a longtemps ne compte plus");

        // Un projet d'avant la 0.13 garde sa nappe telle quelle
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        auto xml = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
        if (auto* x = xml->getChildByAttribute ("id", "nappe_evite"))
            xml->removeChildElement (x, true);
        xml->removeAttribute ("reponse_8");
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        auto pb = std::make_unique<PluginProcessor>();
        verifier (pb->apvts.getRawParameterValue ("nappe_evite")->load() > 0.5f, "nappe : Evite le lead allume sur une piste neuve");
        const auto rangee = [&] { // l'etat garde le choix : reponse_8 vrai dans un projet d'avant, faux sinon
            juce::MemoryBlock m2;
            pb->getStateInformation (m2);
            return juce::AudioProcessor::getXmlFromBinary (m2.getData(), (int) m2.getSize())->getBoolAttribute ("reponse_8");
        };
        const bool neuve = rangee();
        pb->setStateInformation (vieux.getData(), (int) vieux.getSize());
        verifier (! neuve && rangee(), "contrechant Reponse : phrases de 4 mesures sur une piste neuve, de 8 dans un projet d'avant");
        verifier (pb->apvts.getRawParameterValue ("nappe_evite")->load() < 0.5f, "nappe : Evite le lead eteint dans un projet d'avant");
        pb->setStateInformation (mb.getData(), (int) mb.getSize());
        verifier (pb->apvts.getRawParameterValue ("nappe_evite")->load() > 0.5f, "nappe : le reglage est garde dans le projet");
        a.releaseResources();
    }
    {
        namespace v2 = droz::boson::v2;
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
        const auto ms = [] { return (uint64_t) juce::Time::getMillisecondCounter() + 1; };
        const uint64_t cosmogony = 0xC05A07ull;
        droz::boson::Lien lien;
        auto live = std::make_unique<v2::Live>();
        auto pa = std::make_unique<PluginProcessor>();
        auto& a = *pa;
        regler (a, "role", 3.0f); // pad : des notes tenues
        a.prepareToPlay (48000.0, 512);
        a.setPlayHead (&tete);
        juce::AudioProcessor::TrackProperties tp;
        tp.name = "Pad des Bois";
        a.updateTrackProperties (tp);
        std::array<v2::VuePiste, v2::maxPistes> vues;
        uint64_t moi = 0;
        for (int essai = 0; essai < 40 && moi == 0; ++essai) // l'atelier inscrit chaque seconde
        {
            juce::Thread::sleep (50);
            for (int i = 0, nb = live->lister (vues, ms()); i < nb; ++i)
                if (juce::String::fromUTF8 (vues[(size_t) i].id.nom) == "Pad des Bois" && vues[(size_t) i].id.role == v2::Role::pad)
                    moi = vues[(size_t) i].instance;
        }
        verifier (moi != 0, "Pistes : Orbiter inscrit sous le nom de sa piste, avec son role");
        if (lien.devenirMeneur (cosmogony, ms()))
        {
            droz::boson::Etat e;
            e.lecture = 1;
            lien.publier (e);
            a.composerMaintenant();
            int ons = 0, offs = 0, tenues = 0;
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            const auto jouer = [&] {
                ons = offs = 0;
                lien.devenirMeneur (cosmogony, ms());
                a.composerMaintenant();
                for (int i = 0; i < 800; ++i)
                {
                    midi.clear();
                    a.processBlock (buf, midi);
                    for (const auto m : midi)
                    {
                        ons += m.getMessage().isNoteOn() ? 1 : 0;
                        offs += m.getMessage().isNoteOff() ? 1 : 0;
                    }
                    tete.ppq += 512.0 / 48000.0 * 2.0;
                }
                tenues += ons - offs;
            };
            jouer();
            const int avant = ons;
            v2::Pilotage pl;
            pl.coupee = 1;
            live->piloter (moi, pl);
            jouer();
            verifier (avant > 0 && ons == 0 && tenues == 0, "Pistes : Orbiter coupe se tait et relache ses notes");
            live->piloter (moi, {});
            jouer();
            verifier (ons > 0, "Pistes : Orbiter remis rejoue");
            lien.quitterMeneur (cosmogony);
        }
        else
            std::printf ("  (un autre Cosmogony mene sur cette machine : test sauté)\n");
        a.setPlayHead (nullptr);
        a.releaseResources();
    }

    std::printf (echecs == 0 ? "Tout passe.\n" : "%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
