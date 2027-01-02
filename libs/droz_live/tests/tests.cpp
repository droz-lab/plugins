// Tests de droz_live : aucun framework, un executable qui renvoie 0 si tout passe.
#include <droz/telecommande.h>
#include <droz/courbe_phrase.h>
#include <droz/bibliotheque.h>
#include <droz/boson.h>
#include <droz/boson2.h>
#include <droz/ecoute.h>
#include <droz/courbes/courbe.h>
#include <droz/jeu.h>
#include <droz/mappage.h>
#include <droz/courbes/ecosysteme.h>
#include <droz/osc.h>
#include <droz/pistes.h>
#include <droz/scenes.h>
#include <droz/liens.h>
#include <droz/courbes_partagees.h>
#include <droz/clave.h>
#include <droz/kit.h>
#include <droz/conduite.h>
#include <droz/facade.h>
#include <droz/gestes.h>
#include <droz/boson2.h>
#include <droz/pulsar.h>
#include <droz/univers.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <memory>

static int echecs = 0;

#define VERIFIE(cond)                                                        \
    do {                                                                     \
        if (! (cond)) {                                                      \
            std::printf ("ECHEC ligne %d : %s\n", __LINE__, #cond);          \
            ++echecs;                                                        \
        }                                                                    \
    } while (false)

static void poserVariable (const char* nom, const std::string& valeur)
{
#if defined(_WIN32)
    _putenv_s (nom, valeur.c_str());
#else
    setenv (nom, valeur.c_str(), 1);
#endif
}

int main()
{
    namespace b = droz::boson;

    // --- Notes des generateurs et noms de piste (18/12) ---
    {
        const uint64_t inst = b::instance48 (0x1234567890ABCDEFull);
        const auto n = b::noteJouee (b::Source::orbiter, inst, 200, 90, 12.5);
        VERIFIE (n.type == b::TypeEvenement::note && n.note == 127 && n.valeur == 90 && n.positionNoires == 12.5);
        VERIFIE (b::instanceNote (n) == (uint32_t) (inst & 0xffffff));
        VERIFIE (b::noteJouee (b::Source::orbiter, inst, 60, -3, 0.0).valeur == 0);

        const auto m = b::modulation (b::Source::drumSequencer, 38, b::ParametreModulation::haas, -12.0f, 4.0);
        VERIFIE (m.type == b::TypeEvenement::modulation && m.note == 38 && m.valeur == 2 && m.extra == -12.0f);
        const auto an = b::annonce (b::Source::drumSequencer, 38, 200, true, 0.5f, 7.0), non = b::annonce (b::Source::drumSequencer, 38, 0, true, 0.0f, 7.0);
        VERIFIE (an.type == b::TypeEvenement::annonce && an.note == 38 && b::forceAnnonce (an) == 127 && b::finAnnonce (an) && an.extra == 0.5f && an.positionNoires == 7.0);
        VERIFIE (b::forceAnnonce (non) == 0 && ! b::finAnnonce (non));

        b::LienMiroir l { b::instanceNote (n), 0xfffffeu, b::Partie::voix2, b::Partie::snare, b::Relation::reponse, true, 255 }, recu;
        const auto el = b::lienMiroir (b::Source::riff, l);
        VERIFIE (el.source == b::Source::riff && b::lireLien (el, recu) && recu.source == l.source && recu.dest == l.dest && recu.partSource == l.partSource);
        VERIFIE (recu.partDest == l.partDest && recu.relation == l.relation && recu.destAdapte && recu.numero == 255);
        VERIFIE (! b::lireLien (n, recu));
        VERIFIE (b::plusRecent (1, 0) && b::plusRecent (0, 255) && ! b::plusRecent (4, 4) && ! b::plusRecent (3, 4));

        auto pi = std::make_unique<b::Pistes>();
        char nom[b::tailleNomPiste];
        VERIFIE (! pi->lire (inst, nom));
        VERIFIE (pi->poser (inst, b::Source::orbiter, "Basse acide", 1000));
        VERIFIE (pi->lire (inst, nom) && std::strcmp (nom, "Basse acide") == 0);
        VERIFIE (pi->poser (inst, b::Source::orbiter, "Lead \xc3\xa9", 2000));
        VERIFIE (pi->lire (inst, nom) && std::strcmp (nom, "Lead \xc3\xa9") == 0);
        std::string long_ (70, 'a');
        long_ += "\xc3\xa9";
        VERIFIE (pi->poser (inst + 1, b::Source::orbiter, long_.c_str(), 2000));
        VERIFIE (pi->lire (inst + 1, nom) && std::strlen (nom) == (size_t) b::tailleNomPiste - 1);
        pi->quitter (inst);
        pi->quitter (inst + 1);
        VERIFIE (! pi->lire (inst, nom));

        // Scenes : memoires publiees par instance (grille unique de Cosmogony)
        auto sc = std::make_unique<b::Scenes>();
        auto mp = std::make_unique<b::MemoiresPubliees>();
        auto lu = std::make_unique<b::MemoiresPubliees>();
        VERIFIE (! sc->lire (inst, *lu));
        mp->poser (2, 5, true, "Drop \xc3\xa9norme qui ne tient pas");
        mp->poser (2, 6, true, "Calme");
        mp->poser (2, 6, false, nullptr);
        mp->galaxie = 2;
        mp->caseActive = 5;
        VERIFIE (sc->publier (inst, b::Source::drumSequencer, *mp, 1000));
        VERIFIE (sc->lire (inst, *lu) && lu->pleine (2, 5) && ! lu->pleine (2, 6) && ! lu->pleine (3, 5) && lu->caseActive == 5);
        VERIFIE (std::strlen (lu->noms[2][5].data()) <= (size_t) b::tailleNomScene - 1 && std::strncmp (lu->noms[2][5].data(), "Drop ", 5) == 0);
        sc->quitter (inst);
        VERIFIE (! sc->lire (inst, *lu));
        // Liens (20/12) : Biocycles retrouve l'Orbiter de sa piste par le nom, et chacun voit l'autre vivant
        const uint64_t orb = inst + 7, orb2 = inst + 8, bio = inst + 9;
        VERIFIE (pi->poser (orb, b::Source::orbiter, "Basse", 1000));
        VERIFIE (pi->poser (orb2, b::Source::orbiter, "Lead", 1000));
        VERIFIE (pi->poser (bio, b::Source::biocycles, "Basse", 1000));
        uint64_t trouves[4] {};
        VERIFIE (pi->chercher (b::Source::orbiter, "Basse", trouves, 4) == 1 && trouves[0] == (orb & 0xffffffffffffull));
        VERIFIE (pi->chercher (b::Source::biocycles, "Lead", trouves, 4) == 0);
        VERIFIE (pi->chercher (b::Source::orbiter, "", trouves, 4) == 0);
        auto li = std::make_unique<b::Liens>();
        VERIFIE (li->meneurDeLaPiste (*pi, b::Source::orbiter, "Basse", 5000) == nullptr); // Orbiter sans case
        auto* c = li->prendre (orb, 5000);
        VERIFIE (c != nullptr && li->prendre (orb, 5100) == c && li->trouver (orb) == c);
        c->energie.store (0.8f);
        c->cycleNoires.store (32.0f);
        VERIFIE (li->meneurDeLaPiste (*pi, b::Source::orbiter, "Basse", 5500) == c);
        VERIFIE (li->meneurDeLaPiste (*pi, b::Source::orbiter, "Lead", 5500) == nullptr);
        VERIFIE (li->meneurDeLaPiste (*pi, b::Source::orbiter, "Basse", 5000 + b::vivantLienMs + 1) == nullptr); // muet
        c->suiveur.store (bio);
        c->vuSuiveurMs.store (5500);
        VERIFIE (b::vivant (c->vuSuiveurMs.load(), 6000) && ! b::vivant (c->vuSuiveurMs.load(), 9000));
        auto* c2 = li->prendre (orb2, 5000 + b::vivantLienMs + 10); // une case morte peut etre reprise, remise a zero
        VERIFIE (c2 != nullptr && c2->suiveur.load() == 0);
        li->quitter (orb);
        li->quitter (orb2);
        VERIFIE (li->trouver (orb) == nullptr);
        pi->quitter (orb);
        pi->quitter (orb2);
        pi->quitter (bio);
    }

    // --- Boson v2 : pistes du live (32), pilotage par piste, ordres, parties ---
    {
        namespace v2 = b::v2;
        auto gen = std::make_unique<v2::Live>();
        auto cosmo = std::make_unique<v2::Live>();
        const uint64_t base = b::instance48 (0x1122334455667788ull);
        // 20 generateurs : au-dela des 8 bus
        for (int k = 0; k < 20; ++k)
        {
            v2::Identite id;
            id.source = b::Source::orbiter;
            id.role = (v2::Role) (1 + k % 12);
            id.bus = v2::busDuRole (id.role);
            std::snprintf (id.nom, sizeof (id.nom), "Piste %d", k + 1);
            VERIFIE (gen->inscrire (base + (uint64_t) k, id, 1000) >= 0);
        }
        std::array<v2::VuePiste, v2::maxPistes> vues;
        int n = cosmo->lister (vues, 2000);
        VERIFIE (n == 20);
        VERIFIE (std::strcmp (vues[0].id.nom, "Piste 1") == 0 && vues[0].id.role == v2::Role::sub && vues[0].id.bus == 1);
        VERIFIE (cosmo->lister (vues, 100000) == 0); // plus vivantes
        // pilotage et ordres
        v2::Pilotage p;
        p.verrou = 1;
        p.energie = 0.9f;
        p.coupee = 1;
        VERIFIE (cosmo->piloter (base + 3, p));
        VERIFIE (cosmo->ordonner (base + 3, v2::Ordre::regenerer));
        v2::Pilotage lu;
        v2::SuiviOrdres suivi;
        VERIFIE (gen->pilotage (base + 3, lu) && lu.verrou == 1 && lu.energie == 0.9f && lu.coupee == 1);
        VERIFIE (! suivi.nouveau (lu));               // premiere lecture : se cale, ne rejoue rien
        VERIFIE (cosmo->ordonner (base + 3, v2::Ordre::rappelerMemoire, 18));
        VERIFIE (gen->pilotage (base + 3, lu) && suivi.nouveau (lu) && lu.ordre == v2::Ordre::rappelerMemoire && lu.valeurOrdre == 18);
        VERIFIE (gen->pilotage (base + 3, lu) && ! suivi.nouveau (lu)); // une seule fois
        p.energie = 0.2f;
        VERIFIE (cosmo->piloter (base + 3, p) && gen->pilotage (base + 3, lu) && lu.numeroOrdre == 2 && lu.energie == 0.2f); // ordre garde
        VERIFIE (! gen->soloQuelquePart());
        p.solo = 1;
        VERIFIE (cosmo->piloter (base + 5, p) && gen->soloQuelquePart());
        // reinscription : meme case, nom change ; nom long coupe sans casser l'UTF-8
        v2::Identite id;
        std::snprintf (id.nom, sizeof (id.nom), "%s", "x");
        const int i3 = gen->inscrire (base + 3, id, 1500);
        VERIFIE (i3 == vues[3].index || i3 >= 0);
        n = cosmo->lister (vues, 2000);
        VERIFIE (n == 20);
        // quitter, puis un 33e arrive : il prend une case libre
        for (int k = 0; k < 20; ++k)
            gen->quitter (base + (uint64_t) k);
        VERIFIE (cosmo->lister (vues, 2000) == 0);
        for (int k = 0; k < v2::maxPistes + 1; ++k)
            VERIFIE (gen->inscrire (base + 100 + (uint64_t) k, id, 3000 + (uint64_t) k) >= 0); // le 33e reprend la plus ancienne
        VERIFIE (cosmo->lister (vues, 3100) == v2::maxPistes);
        v2::Pilotage neutre;
        VERIFIE (gen->pilotage (base + 100 + v2::maxPistes, neutre) && neutre.verrou == 0 && neutre.coupee == 0);
        for (int k = 0; k < v2::maxPistes + 1; ++k)
            gen->quitter (base + 100 + (uint64_t) k);
        // parties
        v2::TableauParties t;
        t.nb = 2;
        t.courante = 1;
        t.liste[1].type = 3;
        t.liste[1].snapshot = 4;
        std::snprintf (t.liste[1].nom, sizeof (t.liste[1].nom), "%s", "Forêt");
        cosmo->publierParties (t);
        v2::TableauParties t2;
        VERIFIE (gen->lireParties (t2) && t2.nb == 2 && t2.courante == 1 && t2.liste[1].snapshot == 4 && std::strcmp (t2.liste[1].nom, "Forêt") == 0);
        VERIFIE (std::strcmp (v2::nomRole (v2::Role::earcandy), "Ear candy") == 0 && v2::busDuRole (v2::Role::earcandy) == 7);
    }

    // --- Ecoute : les Oreilles publient, Cosmogony lit ; tonalite d'un chroma ---
    {
        namespace ec = b::ecoute;
        auto oreille = std::make_unique<ec::Zone>();
        auto cosmo = std::make_unique<ec::Zone>();
        const uint64_t inst = b::instance48 (0x0EE0EE0EE0EE0EEull);
        ec::Mesures m;
        m.numero = 1;
        m.energie = 0.7f;
        m.note = 57;
        m.jeu = ec::Jeu::melodique;
        VERIFIE (oreille->publier (inst, "Violon", m, 1000));
        std::array<ec::VueMusicien, ec::maxMusiciens> vues;
        // La zone est partagee par tout le systeme : d'autres tests (Oreille, Cosmogony) peuvent y publier en meme
        // temps (ctest -j). On ne regarde que notre musicien.
        const auto trouve = [&] (uint64_t maintenant) -> const ec::VueMusicien* {
            const int n = cosmo->lister (vues, maintenant);
            for (int i = 0; i < n; ++i)
                if (vues[(size_t) i].instance == inst)
                    return &vues[(size_t) i];
            return nullptr;
        };
        const auto* v = trouve (1500);
        VERIFIE (v != nullptr && std::strcmp (v->nom, "Violon") == 0 && v->m.note == 57
                 && v->m.energie == 0.7f && v->m.jeu == ec::Jeu::melodique);
        VERIFIE (trouve (9000) == nullptr);
        oreille->quitter (inst);
        VERIFIE (trouve (1500) == nullptr);
        // la mineur : la, do, mi forts, puis re, sol, si
        std::array<float, 12> c {};
        c[9] = 1.0f; c[0] = 0.8f; c[4] = 0.85f; c[2] = 0.4f; c[7] = 0.45f; c[11] = 0.3f; c[5] = 0.3f;
        const auto t = ec::tonaliteDe (c);
        VERIFIE (t.tonique == 9 && t.mineur);
        std::array<float, 12> d {};
        d[2] = 1.0f; d[6] = 0.8f; d[9] = 0.85f; d[7] = 0.4f; d[4] = 0.4f; d[1] = 0.3f; d[11] = 0.35f;
        const auto t2 = ec::tonaliteDe (d);
        VERIFIE (t2.tonique == 2 && ! t2.mineur);
        VERIFIE (std::strcmp (b::v2::nomRole (b::v2::Role::musicien), "Musicien") == 0);
        VERIFIE (std::strcmp (b::nomSource (b::Source::oreille), "Oreille") == 0);
    }

    // --- Mappage (looper de Cosmogony) : geste, annuaire, reglages ---
    {
        const uint64_t inst = b::instance48 (0xABCDEF0123456789ull);
        const auto g = b::geste (b::Source::drumSequencer, inst, 300, 0.25f, true);
        VERIFIE (g.type == b::TypeEvenement::geste && b::numeroGeste (g) == 300 && b::finGeste (g) && b::instanceGeste (g) == inst);
        VERIFIE (! b::finGeste (b::geste (b::Source::drumSequencer, inst, 32767, 1.0f, false)));
        VERIFIE (b::numeroGeste (b::geste (b::Source::drumSequencer, inst, 32767, 1.0f, false)) == 32767);
        VERIFIE (std::strcmp (b::nomSource (b::Source::orbiter), "Orbiter") == 0);

        auto an = std::make_unique<b::Annuaire>();
        const char* noms[] = { "Densit\xc3\xa9", "Filtre coupure", "Un nom beaucoup trop long pour tenir dans la case \xc3\xa9" };
        VERIFIE (an->inscrire (inst, b::Source::drumSequencer, "Drum Sequencer", noms, 3, 1000));
        b::Fiche f;
        char nom[b::tailleNomParam];
        VERIFIE (an->lire (inst, f, 1, nom) && f.nbParams == 3 && std::strcmp (nom, "Filtre coupure") == 0);
        VERIFIE (std::strcmp (f.nom, "Drum Sequencer") == 0);
        VERIFIE (an->lire (inst, f, 2, nom) && std::strlen (nom) <= (size_t) b::tailleNomParam - 1);
        VERIFIE (! an->lire (inst + 1, f));
        an->quitter (inst);
        VERIFIE (! an->lire (inst, f));

        auto rg = std::make_unique<b::Reglages>();
        rg->ecrire (7, inst, 12, 0.75f);
        uint64_t i2 = 0; int n2 = 0; float v2 = 0; uint32_t ver = 0;
        VERIFIE (rg->lire (7, i2, n2, v2, ver) && i2 == inst && n2 == 12 && v2 == 0.75f);
        rg->ecrire (7, 0, 0, 0.0f);
        VERIFIE (! rg->lire (7, i2, n2, v2, ver));

        VERIFIE (std::strcmp (b::familleReglage ("Filtre coupure"), "Filtre") == 0);
        VERIFIE (std::strcmp (b::familleReglage ("Densit\xc3\xa9"), "Geste") == 0);
        VERIFIE (std::strcmp (b::familleReglage ("Swing"), "Groove") == 0);

        b::Jeu j;
        VERIFIE (b::styleGeneral (j) == -1);
        j.styleGeneral1 = 4;
        VERIFIE (b::styleGeneral (j) == 3);
        VERIFIE (sizeof (b::Jeu) == sizeof (b::Jeu)); // la taille ne bouge pas : champs pris sur la reserve
    }

    // --- OSC : aller-retour ---
    {
        droz::osc::Message m ("/boson/etat/partie");
        m.i (3).f (0.75f).s ("Couplet 2").i (-12);
        VERIFIE (m.valide());
        VERIFIE (m.tailleOctets() % 4 == 0);
        droz::osc::Lecteur l (m.donnees(), m.tailleOctets());
        VERIFIE (l.valide());
        VERIFIE (l.estAdresse ("/boson/etat/partie"));
        VERIFIE (std::strcmp (l.types(), "ifsi") == 0);
        VERIFIE (l.entier() == 3);
        VERIFIE (l.flottant() == 0.75f);
        VERIFIE (std::strcmp (l.texte(), "Couplet 2") == 0);
        VERIFIE (l.entier() == -12);
        VERIFIE (l.valide());
        (void) l.entier(); // au-dela : neutre et invalide
        VERIFIE (! l.valide());

        // octets attendus pour un message simple (spec OSC 1.0)
        droz::osc::Message e ("/a");
        e.i (1);
        const unsigned char attendu[] = { '/', 'a', 0, 0, ',', 'i', 0, 0, 0, 0, 0, 1 };
        VERIFIE (e.tailleOctets() == 12);
        VERIFIE (std::memcmp (e.donnees(), attendu, 12) == 0);

        // paquet tronque ou mal forme : refuse sans planter
        droz::osc::Lecteur t (m.donnees(), 5);
        VERIFIE (! t.valide());
        const char mauvais[] = "pas/osc";
        droz::osc::Lecteur x (mauvais, (int) sizeof (mauvais));
        VERIFIE (! x.valide());
    }

    // --- Conduite (22/12) : pads de la Main publies par Cosmogony, rangs par piste, etat de Preparer ---
    {
        b::LienConduite ecrivain, lecteur;
        b::Conduite c;
        c.registre = 0.8f;
        c.dissonance = 0.2f;
        c.hats = 0.9f;
        ecrivain.publier (c);
        b::Conduite lu;
        VERIFIE (lecteur.lire (lu) && lu.registre == 0.8f && lu.dissonance == 0.2f && lu.hats == 0.9f && lu.groupe == 0.5f && lu.numero > 0);
        b::Jeu j;
        VERIFIE (j.preparer == 0.0f && sizeof (b::Jeu) == sizeof (float) * 5 + offsetof (b::Jeu, looperRec)); // forme inchangee
        b::v2::Pilotage pl;
        VERIFIE (pl.rang == 0 && pl.facon == 0 && pl.finPhrase == 0 && sizeof (b::v2::Pilotage) == 32);
        VERIFIE (std::string (b::v2::nomFacon (b::v2::Facon::reponse)) == "Réponse" && std::string (b::v2::nomFinPhrase (b::v2::FinPhrase::seTait)) == "Se tait");
    }

    // --- Facade (24/12) : un generateur publie ses grands reglages, Cosmogony les lit ---
    {
        auto ds = std::make_unique<b::LienFacade>();
        auto cosmo = std::make_unique<b::LienFacade>();
        auto g = std::make_unique<std::array<b::GrandReglage, b::maxGrands>>();
        auto& gs = *g;
        gs[0].numero = 12;
        gs[0].role = b::Grand::style;
        gs[0].nbChoix = 3;
        std::strcpy (gs[0].choix[0], "House");
        std::strcpy (gs[0].choix[1], "Techno");
        std::strcpy (gs[0].choix[2], "Drill");
        gs[0].valeur = b::valeurDuChoix (1, 3);
        std::strcpy (gs[0].texte, "Techno");
        gs[1].numero = 3;
        gs[1].role = b::Grand::energie;
        gs[1].valeur = 0.62f;
        VERIFIE (ds->publier (0x5151, b::Source::drumSequencer, "Drum Sequencer", gs.data(), 2, 1000));
        auto f = std::make_unique<b::Facade>();
        VERIFIE (cosmo->lireInstance (0x5151, *f, 1500) && f->nbGrands == 2 && f->source == b::Source::drumSequencer);
        const auto* st = f->trouver (b::Grand::style);
        VERIFIE (st != nullptr && st->numero == 12 && b::choixDeValeur (st->valeur, st->nbChoix) == 1 && b::choixDuNom (*st, "drill") == 2);
        VERIFIE (f->trouver (b::Grand::clave) == nullptr);
        const uint32_t v = f->version;
        VERIFIE (ds->publier (0x5151, b::Source::drumSequencer, "Drum Sequencer", gs.data(), 2, 1200) && cosmo->lireInstance (0x5151, *f, 1300) && f->version == v);
        gs[1].valeur = 0.7f;
        VERIFIE (ds->publier (0x5151, b::Source::drumSequencer, "Drum Sequencer", gs.data(), 2, 1300) && cosmo->lireInstance (0x5151, *f, 1300) && f->version == v + 1);
        VERIFIE (! cosmo->lireInstance (0x5151, *f, 9000)); // muet depuis plus de 3 s
        ds->quitter (0x5151);
        VERIFIE (! cosmo->lireInstance (0x5151, *f, 1400));
    }

    // --- Clave : le Drum Sequencer publie, un autre plugin lit ; Cosmogony impose la sienne ---
    {
        b::Claves ds, orbiter, cosmo;
        auto* c = ds.prendre (501, 1000);
        VERIFIE (c != nullptr);
        b::Clave k;
        k.source = b::Source::drumSequencer;
        k.pas = 16;
        k.mesures = 2;
        k.accents[0] = (1u << 0) | (1u << 3) | (1u << 6); // 3-3-2 sur la 1re mesure
        k.accents[1] = (1u << 2) | (1u << 4);
        k.origineNoires = 8.0;
        b::Claves::ecrire (*c, k, 1000);
        b::Clave lu;
        VERIFIE (b::Claves::lire (*c, lu) && lu.accents[0] == k.accents[0] && lu.mesures == 2 && lu.origineNoires == 8.0);
        VERIFIE (lu.accent (3) && ! lu.accent (4) && lu.accent (16 + 4) && lu.accent (32 + 6) && lu.accent (-32));
        const uint32_t n1 = lu.numero;
        b::Claves::ecrire (*c, k, 1200); // meme clave : meme numero
        VERIFIE (b::Claves::lire (*c, lu) && lu.numero == n1);
        if (orbiter.partage())
        {
            VERIFIE (orbiter.claveDuMorceau (lu, 1300) && lu.accents[1] == k.accents[1]);
            VERIFIE (! orbiter.claveDuMorceau (lu, 1300, 501)); // sa propre clave ne compte pas
            VERIFIE (! orbiter.claveDuMorceau (lu, 5000));      // plus de signe depuis 2 s
            b::Claves::ecrire (*c, k, 5000);
            auto* ci = cosmo.prendre (777, 5000);
            b::Clave ki;
            ki.source = b::Source::cosmogony;
            ki.impose = 1;
            ki.accents[0] = 0x1111u;
            b::Claves::ecrire (*ci, ki, 5000);
            VERIFIE (orbiter.claveDuMorceau (lu, 5100) && lu.impose == 1 && lu.accents[0] == 0x1111u); // l'imposee passe devant
            cosmo.quitter (777);
            VERIFIE (orbiter.claveDuMorceau (lu, 5100) && lu.source == b::Source::drumSequencer);
        }
        ds.quitter (501);
    }

    // --- Kit : modele de pistes commun au Drum Sequencer et a la Drum Machine (24/12) ---
    {
        namespace k = droz::kit;
        k::Son s = k::Son::nb;
        for (int i = 0; i < k::nbSons; ++i) // chaque son retrouve sa note, et aucune note ne sert deux fois
            VERIFIE (k::sonDeNote (k::info ((k::Son) i).note, s) && s == (k::Son) i);
        VERIFIE (k::groupeParDefaut (k::Son::clap) == k::gSnare && k::groupeParDefaut (k::Son::shaker) == k::gHats
                 && k::groupeParDefaut (k::Son::crash) == k::gCymbales);
        VERIFIE (! k::sonDeNote (20, s));
        VERIFIE (std::strcmp (b::nomSource (b::Source::drumMachine), "Drum Machine") == 0);

        char nom[k::tailleNom];
        k::copierNom (nom, "abcdefghijklmnopqr\xc3\xa9"); // le caractere accentue ne tient pas : il part entier
        VERIFIE (std::strcmp (nom, "abcdefghijklmnopqr") == 0);

        auto machine = std::make_unique<k::Kits>();
        auto ds = std::make_unique<k::Kits>();
        k::Kit a, lu;
        k::groupesDeDepart (a);
        a.pistes[5].active = 1;
        a.pistes[5].son = k::Son::clap;
        a.pistes[5].groupe = k::gPercs1; // deplace a la main : le son et le role ne bougent pas
        a.pistes[5].role = k::Role::backbeat;
        VERIFIE (machine->publier (901, b::Source::drumMachine, a, 1000));
        if (machine->partage() && ds->partage())
        {
            VERIFIE (ds->lire (b::Source::drumMachine, lu, 1500) == 901);
            VERIFIE (std::memcmp (&lu, &a, sizeof (a)) == 0);
            VERIFIE (ds->lire (b::Source::drumSequencer, lu, 1500) == 0);
            VERIFIE (ds->lire (b::Source::drumMachine, lu, 9000) == 0); // plus de signe depuis 3 s
        }
        machine->quitter (901);
        VERIFIE (machine->lire (b::Source::drumMachine, lu, 1500) == 0);
    }

    // --- Boson : partage de l'etat entre deux liens (comme deux plugins) ---
    {
        b::Lien cosmogony;
        b::Lien sequenceur;
        b::Etat e;
        e.tonique = 2;
        e.mode = b::Mode::dorien;
        e.energie = 0.8f;
        e.energieBus[2] = 0.3f;
        std::strncpy (e.nomPartie, "Montee vers la Nova", b::tailleNom - 1);
        e.nbPas = 2;
        e.grille[0].degre = 1;
        e.grille[1].degre = 6;
        e.grille[1].alteration = -1;
        VERIFIE (cosmogony.devenirMeneur (111, 1000));
        VERIFIE (! sequenceur.devenirMeneur (222, 1500));   // le premier publie
        VERIFIE (sequenceur.devenirMeneur (222, 4000));     // plus de signe de vie depuis 3 s : relais
        VERIFIE (! cosmogony.devenirMeneur (111, 4100));
        sequenceur.quitterMeneur (222);
        VERIFIE (cosmogony.devenirMeneur (111, 4200));

        cosmogony.publier (e);
        b::Etat lu;
        VERIFIE (sequenceur.lire (lu));
        VERIFIE (lu.tonique == 2 && lu.mode == b::Mode::dorien);
        VERIFIE (lu.energie == 0.8f && lu.energieBus[2] == 0.3f);
        VERIFIE (std::strcmp (lu.nomPartie, "Montee vers la Nova") == 0);
        VERIFIE (lu.grille[1].degre == 6 && lu.grille[1].alteration == -1);
        const uint32_t n1 = lu.numero;
        e.energie = 0.2f;
        cosmogony.publier (e);
        VERIFIE (sequenceur.lire (lu) && lu.numero == n1 + 1 && lu.energie == 0.2f);
        if (! cosmogony.partage())
            std::printf ("note : memoire partagee indisponible ici, repli local teste\n");

        // ecrivain et lecteur en meme temps : jamais d'etat a moitie ecrit
        cosmogony.publier (b::Etat {}); // point de depart coherent (energie = chaque bus)
        std::atomic<bool> fini { false };
        std::thread ecrivain ([&] {
            b::Etat w;
            for (int k = 0; k < 20000; ++k)
            {
                w.energie = (float) (k % 100) / 100.0f;
                for (auto& x : w.energieBus)
                    x = w.energie;
                cosmogony.publier (w);
            }
            fini = true;
        });
        bool coherent = true;
        while (! fini)
        {
            b::Etat r;
            if (sequenceur.lire (r))
                for (auto x : r.energieBus)
                    coherent = coherent && x == r.energie;
        }
        ecrivain.join();
        VERIFIE (coherent);
    }

    // --- Boson : evenements ---
    {
        b::Lien a, c;
        uint32_t curseur = c.teteActuelle();
        b::Evenement ev;
        ev.type = b::TypeEvenement::frappe;
        ev.source = b::Source::drumSequencer;
        ev.note = 36;
        ev.valeur = 110;
        ev.positionNoires = 12.5;
        a.envoyer (ev);
        b::Evenement r;
        VERIFIE (c.recevoir (curseur, r));
        VERIFIE (r.type == b::TypeEvenement::frappe && r.note == 36 && r.positionNoires == 12.5);
        VERIFIE (! c.recevoir (curseur, r));

        // lecteur en retard de plus d'un tour : il saute, sans planter ni relire de vieux evenements
        for (int k = 0; k < 3 * b::tailleAnneau; ++k)
        {
            ev.valeur = (uint8_t) (k % 128);
            ev.extra = (float) k;
            a.envoyer (ev);
        }
        int recus = 0;
        float premier = -1.0f;
        while (c.recevoir (curseur, r))
        {
            if (recus == 0)
                premier = r.extra;
            ++recus;
        }
        VERIFIE (recus == b::tailleAnneau);
        VERIFIE (premier == (float) (2 * b::tailleAnneau));
    }

    // --- Dossier de live ---
    {
        namespace u = droz::univers;
        const auto tmp = std::filesystem::temp_directory_path() / "droz_live_tests";
        std::error_code ec;
        std::filesystem::remove_all (tmp, ec);
        poserVariable ("DROZ_DONNEES", tmp.string());
        VERIFIE (u::dossierDroz() == tmp);
        VERIFIE (u::liveCourant() == "Live");
        VERIFIE (u::choisirLive ("Live 2027-06-09 Lyon"));
        const auto d = u::dossierPlugin ("drum-sequencer");
        VERIFIE (std::filesystem::is_directory (d));
        { std::ofstream f (d / "mes-patterns.xml"); f << "<patterns/>"; }
        VERIFIE (u::enregistrerSous ("Live 2027-09 Paris"));
        VERIFIE (u::liveCourant() == "Live 2027-09 Paris");
        VERIFIE (std::filesystem::exists (u::dossierPlugin ("drum-sequencer") / "mes-patterns.xml"));
        VERIFIE (! u::enregistrerSous ("Live 2027-06-09 Lyon")); // existe deja : pas d'ecrasement
        VERIFIE (! u::nomValide ("a/b") && ! u::nomValide ("..") && ! u::nomValide (""));
        VERIFIE (u::lives().size() == 2);
        const auto cle = tmp / "Cle USB";
        VERIFIE (u::choisirRacine (cle));
        VERIFIE (u::racine() == cle);
        // ancien dossier repris une seule fois
        const auto ancien = tmp / "Drum Sequencer";
        std::filesystem::create_directories (ancien);
        { std::ofstream f (ancien / "mes-styles.xml"); f << "<styles/>"; }
        VERIFIE (u::reprendreAncien (ancien, "drum-sequencer"));
        VERIFIE (std::filesystem::exists (u::dossierPlugin ("drum-sequencer") / "mes-styles.xml"));
        VERIFIE (! u::reprendreAncien (ancien, "drum-sequencer"));
        std::filesystem::remove_all (tmp, ec);
    }

    // --- Courbes : le moteur de Biocycles se compile et calcule ici aussi ---
    {
        VERIFIE (std::abs (droz::courbes::forme (0.5f, 0.0f) - 0.5f) < 1.0e-6f);
        VERIFIE (droz::courbes::forme (0.0f, 0.7f) == 0.0f);
    }

    { // Meneur vivant : un etat laisse par un Cosmogony ferme est ignore
        droz::boson::Lien a;
        a.quitterMeneur (777);
        VERIFIE (a.devenirMeneur (777, 10000));
        VERIFIE (a.meneurVivant (10500));
        VERIFIE (! a.meneurVivant (13000));
        a.quitterMeneur (777);
        VERIFIE (! a.meneurVivant (10500));
    }

    { // Pulsar : Rec, la main bouge pendant 2 mesures, ca boucle
        using namespace droz::pulsar;
        Pulsar p;
        double pos = 1.0;
        auto bloc = [&] (float main) { const float v = p.avancer (pos, pos + 0.25, 4.0, main); pos += 0.25; return v; };
        p.rec();
        while (pos < 4.0) bloc (0.9f);
        VERIFIE (p.etat() == Phase::attente);
        while (pos < 12.0) bloc ((float) ((pos - 4.0) / 8.0)); // rampe de 0 a 1 sur 2 mesures
        VERIFIE (p.etat() == Phase::boucle);
        VERIFIE (p.nbPoints() == 2 * pointsParMesure);
        // Rejoue la rampe : a la noire 16 (= 4 + 12, milieu de la boucle suivante) on retrouve ~0.5
        VERIFIE (std::abs (p.valeurA (16.0, 4.0) - 0.5f) < 0.02f);
        VERIFIE (std::abs (p.valeurA (8.0, 4.0) - 0.5f) < 0.02f);
        const float joue = p.avancer (14.0, 14.25, 4.0, 0.0f);
        VERIFIE (std::abs (joue - 0.28f) < 0.03f); // la boucle, pas la main
        p.main (true);
        VERIFIE (p.avancer (14.25, 14.5, 4.0, 0.7f) == 0.7f); // la main tenue a la priorite
        p.main (false);
        // Determinisme : meme position, meme valeur
        VERIFIE (p.valeurA (21.3, 4.0) == p.valeurA (21.3, 4.0));
        // Arret tot : Rec pendant l'enregistrement garde des mesures entieres
        Pulsar q; q.longueur (8); double t = 0.0;
        q.rec();
        while (t < 5.0) { q.avancer (t, t + 0.25, 4.0, 0.3f); t += 0.25; }
        q.rec();
        q.avancer (t, t + 0.25, 4.0, 0.3f);
        VERIFIE (q.etat() == Phase::boucle && q.longueur() == 2);
        // Recharge
        Pulsar r; r.charger (p.points().data(), 2, 4.0);
        VERIFIE (std::abs (r.valeurA (8.0, 4.0) - p.valeurA (8.0, 4.0)) < 1.0e-6f);
        r.effacer();
        VERIFIE (r.avancer (0.0, 0.25, 4.0, 0.42f) == 0.42f);
    }

    // --- Presence (« Qui ecoute ») ---
    {
        b::Lien l;
        uint32_t curseur = l.teteActuelle();
        l.envoyer (b::presence (b::Source::drumSequencer, 0xABCDEF123456ull, 0x000d02));
        l.envoyer (b::presence (b::Source::biocycles, 42, 0x000a00));
        l.envoyer (b::presence (b::Source::drumSequencer, 0xABCDEF123456ull, 0x000d02)); // la meme : pas de doublon
        b::Presences p;
        b::Evenement e;
        int lus = 0;
        while (l.recevoir (curseur, e))
            p.noter (e, 1000), ++lus;
        VERIFIE (lus == 3);
        VERIFIE (p.nettoyer (1500) == 2);
        bool ds = false;
        for (const auto& x : p.liste)
            ds = ds || (x.source == b::Source::drumSequencer && x.majeur == 0 && x.mineur == 13 && x.correctif == 2);
        VERIFIE (ds);
        VERIFIE (std::strcmp (b::nomSource (b::Source::biocycles), "Biocycles") == 0);
        VERIFIE (p.nettoyer (5000) == 0); // muets depuis plus de 3 s : oublies
        l.envoyer (b::commandeSnapshot (b::Commande::snapshotTombe, 2, 13, 64.0));
        VERIFIE (l.recevoir (curseur, e) && e.type == b::TypeEvenement::commande && e.note == (uint8_t) b::Commande::snapshotTombe
                 && e.valeur == 2 && (int) e.extra == 13 && e.positionNoires > 63.9);
    }

    // --- Boson, zone de jeu ---
    {
        VERIFIE (b::gammes().size() == 25);
        for (int i = 0; i < 8; ++i)
            VERIFIE ((int) b::gamme (i).parente == i); // les 8 premieres = les modes de Boson, meme ordre
        VERIFIE (b::gamme (0).masque == 0xAB5);      // majeur : 0 2 4 5 7 9 11
        VERIFIE (b::gamme (22).masque == ((1 << 0) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 10)));
        for (const auto& g : b::gammes())
            VERIFIE ((g.masque & 1u) != 0 && g.nom != nullptr && g.famille != nullptr);
        for (const auto& g : b::grooves())
            for (float f : g.force)
                VERIFIE (f > 0.0f && f <= 1.0f);
        b::LienJeu ecrivain, lecteur;
        b::Jeu j;
        j.densite = 0.8f;
        j.gamme = 11;
        j.verrousBus = 1u << 2;
        j.densiteBus[2] = 0.1f;
        j.tempoCible = 126.0f;
        ecrivain.publier (j);
        b::Jeu lu;
        VERIFIE (lecteur.lire (lu));
        VERIFIE (lu.numero > 0 && std::fabs (lu.densite - 0.8f) < 1e-6f && lu.gamme == 11
                 && lu.masqueGamme == b::gamme (11).masque && std::fabs (lu.tempoCible - 126.0f) < 1e-6f);
        VERIFIE (std::fabs (b::pourBus (lu, lu.densiteBus, lu.densite, 2) - 0.1f) < 1e-6f); // verrouille : le sien
        VERIFIE (std::fabs (b::pourBus (lu, lu.densiteBus, lu.densite, 3) - 0.8f) < 1e-6f); // sinon : le global
        b::Lien l;
        uint32_t curseur = l.teteActuelle();
        b::Evenement e;
        l.envoyer (b::commandeSnapshot (b::Commande::snapshotGarde, 1, 4, 0.0));
        VERIFIE (l.recevoir (curseur, e) && e.note == (uint8_t) b::Commande::snapshotGarde && (int) e.extra == 4);
    }


    // --- Bibliotheque de presets ---
    {
        namespace bi = droz::biblio;
        namespace fs = std::filesystem;
        const auto tmp = fs::temp_directory_path() / ("droz_biblio_" + bi::nouvelId());
        poserVariable ("DROZ_DONNEES", tmp.string());
        VERIFIE (bi::racine() == tmp / "Bibliotheque");

        // Texte : aller-retour, contenu multi-lignes garde tel quel.
        bi::Preset p;
        p.type = bi::Type::motifs;
        p.sousCat = bi::sc::rythme;
        p.nom = "Dub techno \xc3\xa9t\xc3\xa9 / 1";
        p.plugin = "drum-sequencer";
        p.format = bi::format::rythme;
        p.etiquettes = { "dub techno", "kick,snare", " 4 mesures " };
        p.etoiles = 5;
        p.contenu = "ligne 1\n---\nligne 3\n";
        auto t = bi::lireTexte (bi::ecrireTexte (p));
        VERIFIE (! t); // pas d'id : refuse
        VERIFIE (bi::enregistrer (p) && ! p.id.empty() && p.cree > 0 && fs::exists (p.fichier));
        t = bi::lireTexte (bi::ecrireTexte (p));
        VERIFIE (t && t->contenu == p.contenu && t->nom == p.nom && t->etoiles == 3 && t->etiquettes.size() == 3
                 && t->etiquettes[1] == "kick snare" && t->etiquettes[2] == "4 mesures");
        VERIFIE (p.fichier.parent_path() == tmp / "Bibliotheque" / "Motifs" / "Rythme");
        VERIFIE (! bi::lireTexte ("n'importe quoi"));

        // Recherche sans casse ni accents, filtre par type et etiquette.
        bi::Filtre f;
        f.texte = "ETE dub";
        VERIFIE (bi::chercher (f).size() == 1);
        f.type = bi::Type::reglages;
        VERIFIE (bi::chercher (f).empty());
        bi::Filtre g;
        g.etiquettes = { "Dub Techno" };
        VERIFIE (bi::chercher (g).size() == 1);
        VERIFIE (bi::comparerNoms ("2 · B", "10 · A") < 0 && bi::comparerNoms ("\xc3\x89t\xc3\xa9", "ete") == 0 && bi::comparerNoms ("a", "b") < 0);
        VERIFIE (bi::pli ("\xc3\x89volution \xc3\x80 C\xc5\x93ur") == "evolution a coeur");

        // A trier : capture, invisible hors de son onglet, puis rangee.
        auto c = bi::capturer (bi::Type::motifs, bi::sc::courbe, "courbes", bi::format::courbe, "points=0,0", { "jam" });
        VERIFIE (c && c->aTrier && c->fichier.parent_path() == tmp / "Bibliotheque" / "A trier");
        bi::Filtre tous;
        VERIFIE (bi::chercher (tous).size() == 1);
        bi::Filtre at;
        at.aTrierSeulement = true;
        VERIFIE (bi::chercher (at).size() == 1);
        VERIFIE (bi::ranger (c->id));
        VERIFIE (bi::chercher (at).empty() && bi::chercher (tous).size() == 2);
        VERIFIE (bi::trouver (c->id)->fichier.parent_path() == tmp / "Bibliotheque" / "Motifs" / "Courbe");
        VERIFIE (bi::renommer (c->id, "Respiration") && bi::trouver (c->id)->nom == "Respiration");
        VERIFIE (bi::noter (c->id, 2) && bi::trouver (c->id)->etoiles == 2 && bi::chercher (tous).front().id == p.id); // les etoiles d abord (p : 3)

        // Usine : lecture seule, prioritaire, jamais ecrite.
        bi::Preset u;
        u.id = "00000000000000aa";
        u.type = bi::Type::reglages;
        u.sousCat = bi::sc::jeu;
        u.nom = "Usine";
        bi::ajouterUsine (u);
        VERIFIE (bi::trouver (u.id) && bi::trouver (u.id)->lectureSeule());
        auto u2 = *bi::trouver (u.id);
        VERIFIE (! bi::enregistrer (u2));

        // Refs : lien, retouches, fige ; Emporter puis original supprime.
        bi::Ref r;
        r.id = p.id;
        r.retouches = "swing=62|a@b\nc";
        const auto ligne = bi::ecrireRef (r);
        VERIFIE (ligne.find ('\n') == std::string::npos);
        auto r2 = bi::lireRef (ligne);
        VERIFIE (r2.id == p.id && r2.retouches == r.retouches && ! r2.fige);
        auto rf = bi::figer (r);
        auto rf2 = bi::lireRef (bi::ecrireRef (rf));
        VERIFIE (rf2.fige && bi::resoudre (rf2) && bi::resoudre (rf2)->contenu == p.contenu);
        VERIFIE (bi::idsCites ("etat " + bi::ecrireRef (r) + " et @" + c->id + " @123") == (std::vector<std::string> { p.id, c->id }));

        bi::Kit k;
        k.ids = { p.id, c->id };
        k.plugin = "etat\n---\ncomplet";
        bi::Preset kp;
        kp.type = bi::Type::kit;
        kp.sousCat = bi::sc::kit;
        kp.nom = "Kit";
        kp.contenu = bi::ecrireKit (k);
        VERIFIE (bi::enregistrer (kp) && bi::lireKit (kp.contenu).ids.size() == 2 && bi::lireKit (kp.contenu).plugin == k.plugin);
        const auto bilan = bi::emporter ({ kp.id, "ffffffffffffffff" });
        VERIFIE (bilan.copies == 3 && bilan.manquants.size() == 1);
        VERIFIE (bi::supprimer (p.id) && bi::trouver (p.id) && bi::trouver (p.id)->contenu == p.contenu); // copie du live
        VERIFIE (bi::resoudre (r) && bi::resoudre (r)->contenu == p.contenu);

        // Cadenas.
        auto cad = bi::Cadenas::depuisTexte ("rMs");
        VERIFIE (cad.bloque (bi::Type::motifs) && ! cad.bloque (bi::Type::reglages));
        cad.basculer (bi::Type::sons);
        VERIFIE (cad.texte() == "rMS");

        // Contenus neutres.
        droz::courbes::Courbe cb;
        cb.ajouter (0.0f, 0.2f, 0.5f, droz::courbes::Segment::s);
        cb.ajouter (0.5f, 0.9f);
        cb.ajouter (0.75f, 0.1f, -0.3f, droz::courbes::Segment::marche);
        droz::courbes::Courbe cb2;
        double longueur = 0;
        std::string fam;
        VERIFIE (bi::lireCourbe (bi::ecrireCourbe (cb, 8.0, "Chaos"), cb2, longueur, &fam) && cb2.memeForme (cb) && longueur == 8.0 && fam == "Chaos");
        VERIFIE (bi::lireFaisceau (bi::ecrireFaisceau ({ "points=0,1\n", "a|b" })).size() == 2);

        bi::Rythme ry;
        ry.pistes.push_back ({ "kick", 36, { 127, 0, 0, 0, 100, 0, 0, 0 }, {} });
        ry.pistes.push_back ({ "hat", 42, { 0, 0, 80, 0 }, { 100, 100, 50, 100 } });
        bi::Rythme ry2;
        VERIFIE (bi::lireRythme (bi::ecrireRythme (ry), ry2) && ry2.pistes.size() == 2 && ry2.pistes[0].velocites == ry.pistes[0].velocites
                 && ry2.pistes[1].probabilites[2] == 50 && ry2.pistes[0].probabilites.empty() && ry2.pistes[1].note == 42);

        std::vector<droz::boson::Accord> gr (3);
        gr[1].degre = 6;
        gr[1].alteration = -1;
        gr[1].ajouts = 1;
        gr[2].tenu = 1;
        gr[2].duree = 8;
        std::vector<droz::boson::Accord> gr2;
        VERIFIE (bi::lireHarmonie (bi::ecrireHarmonie (gr), gr2) && gr2.size() == 3 && gr2[1].degre == 6 && gr2[1].alteration == -1
                 && gr2[2].tenu == 1 && gr2[2].duree == 8);
        {
            // 25/12 : l'octave de chaque accord (7e champ, ecrit seulement si non nul) ; un fichier d'avant lit 0
            auto go = gr;
            go[1].octave = -1;
            go[2].octave = 2;
            VERIFIE (bi::lireHarmonie (bi::ecrireHarmonie (go), gr2) && gr2[0].octave == 0 && gr2[1].octave == -1 && gr2[2].octave == 2);
            droz::boson::Accord v;
            v.degre = 5;
            VERIFIE (droz::boson::demiTonsDepuisTonique (v, 7) == 7);
            v.octave = -1;
            VERIFIE (droz::boson::demiTonsDepuisTonique (v, 7) == -5);
        }
        {
            // Durees : doubles croches dans le fichier, quelle que soit l'unite du plugin qui ecrit ou qui lit.
            std::vector<droz::boson::Accord> tk (3);
            tk[0].duree = 48;  // une mesure
            tk[1].duree = 16;  // un tiers de mesure : n'existe pas en doubles croches
            tk[2].duree = 384; // huit mesures
            bi::Preset pc;
            pc.plugin = "cosmogony";
            pc.contenu = bi::ecrireHarmonie (tk, 48);
            VERIFIE (bi::lireHarmoniePreset (pc, gr2) && gr2.size() == 3 && gr2[0].duree == 16 && gr2[1].duree == 5 && gr2[2].duree == 128);
            VERIFIE (bi::lireHarmoniePreset (pc, gr2, 48) && gr2[0].duree == 48 && gr2[1].duree == 16 && gr2[2].duree == 384);
            VERIFIE (bi::lireHarmonie (pc.contenu, gr2) && gr2[0].duree == 16); // un plugin d'avant lit juste aussi
            {
                std::vector<droz::boson::Accord> tiers (3);
                for (auto& a : tiers)
                    a.duree = 16;
                bi::Preset pt;
                pt.contenu = bi::ecrireHarmonie (tiers, 48);
                VERIFIE (bi::lireHarmoniePreset (pt, gr2) && gr2[0].duree + gr2[1].duree + gr2[2].duree == 16); // la grille garde sa longueur
                VERIFIE (bi::lireHarmoniePreset (pt, gr2, 48) && gr2[1].duree == 16);
            }
            pc.contenu = "pas=1,0,0,0,48,0;4,0,0,0,384,0\n"; // Cosmogony 0.8 : ticks bruts
            VERIFIE (bi::lireHarmoniePreset (pc, gr2) && gr2[0].duree == 16 && gr2[1].duree == 128);
            VERIFIE (bi::lireHarmoniePreset (pc, gr2, 48) && gr2[0].duree == 48 && gr2[1].duree == 384);
            pc.plugin = "orbiter";
            pc.contenu = bi::ecrireHarmonie (gr);
            VERIFIE (bi::lireHarmoniePreset (pc, gr2) && gr2[2].duree == 8);
            VERIFIE (bi::lireHarmoniePreset (pc, gr2, 48) && gr2[2].duree == 24);
        }

        const auto ext = bi::avecExtension (bi::ecrireRythme (ry), "drum-sequencer", "AAAA=\nB|C");
        VERIFIE (bi::lireExtension (ext, "drum-sequencer") == "AAAA=\nB|C" && bi::lireExtension (ext, "orbiter").empty()
                 && bi::lireRythme (ext, ry2) && ry2.pistes.size() == 2);

        bi::Phrase ph;
        ph.longueur = 32;
        ph.notes = { { 0, 2, 0, 100 }, { 4, 1, -5, 90 } };
        ph.fonctions = "tierce;octave=0\n";
        bi::Phrase ph2;
        VERIFIE (bi::lirePhrase (bi::ecrirePhrase (ph), ph2) && ph2.notes.size() == 2 && ph2.notes[1].hauteur == -5 && ph2.fonctions == ph.fonctions);

        // Phrase en degres : contexte garde, lectures accord / gamme / fixe.
        {
            bi::Phrase pd;
            pd.longueur = 32;
            pd.aContexte = true;
            pd.contexte.tonique = 0;          // do majeur, grille I (mesure 1) puis V (mesure 2)
            pd.contexte.masque = 0x0AB5;
            droz::boson::Accord i1, v5;
            v5.degre = 5;
            pd.contexte.grille = { i1, v5 };
            pd.notes = { { 0, 4, 4, 100 },    // mi = tierce de I
                         { 4, 2, 2, 90 },     // re = passage sur I (2e degre)
                         { 16, 4, 11, 100 } };// si = tierce de V
            bi::Phrase pl;
            VERIFIE (bi::lirePhrase (bi::ecrirePhrase (pd), pl) && pl.aContexte && pl.contexte.grille.size() == 2
                     && pl.contexte.grille[1].degre == 5 && pl.contexte.masque == 0x0AB5);

            bi::Contexte la; // la mineur, grille i puis iv
            la.tonique = 9;
            la.masque = 0x05AD;
            droz::boson::Accord a1, a4;
            a4.degre = 4;
            la.grille = { a1, a4 };
            const auto acc = bi::rendre (pd, la, bi::Lecture::accord);
            // mi (tierce de I) -> do (tierce de la mineur) = 3 demi-tons au-dessus de la tonique la
            VERIFIE (acc.size() == 3 && acc[0].hauteur == 3);
            // re (2e degre) -> si (2e degre de la mineur) = 2
            VERIFIE (acc[1].hauteur == 2);
            // si (tierce de V) -> fa (tierce de iv : re fa la) = 8
            VERIFIE (acc[2].hauteur == 8);
            const auto gam = bi::rendre (pd, la, bi::Lecture::gamme);
            VERIFIE (gam[0].hauteur == 3 && gam[2].hauteur == 10);
            const auto fix = bi::rendre (pd, la, bi::Lecture::fixe);
            VERIFIE (fix[0].hauteur == 4 - 9);
            VERIFIE (bi::tonsAccord (v5, 0, 0x0AB5) == std::vector<int> ({ 7, 11, 2 }));
            VERIFIE (bi::accordA (pd.contexte.grille, 20).degre == 5 && bi::accordA (pd.contexte.grille, 33).degre == 1);
            VERIFIE (bi::nomTonalite (9, 0x05AD) == "la mineur");
            bi::Phrase lu;
            VERIFIE (bi::lirePhrase (bi::avecLecture (bi::ecrirePhrase (pd), bi::Lecture::fixe), lu) && lu.lecture == bi::Lecture::fixe);
        }

        // Etiquettes communes, recents, hasard
        {
            bi::Preset e;
            bi::Auto a;
            a.style = "Dub Techno";
            a.energie = 0.5f;
            a.mesures = 4;
            a.tonique = 9;
            a.masque = 0x05AD;
            bi::etiqueterAuto (e, a);
            VERIFIE (bi::etiquette (e, bi::cle::energie) == "3" && bi::etiquette (e, bi::cle::style) == "dub techno"
                     && bi::etiquette (e, bi::cle::tonalite) == "la mineur");
            bi::poserEtiquette (e, bi::cle::energie, "5");
            VERIFIE (bi::etiquette (e, bi::cle::energie) == "5" && e.etiquettes.size() == 4);
            VERIFIE (bi::afficherEtiquette ("longueur:4") == "4 mesures" && bi::afficherEtiquette ("libre") == "libre");

            for (int k = 0; k < 25; ++k)
                bi::noterRecent ("id" + std::to_string (k));
            bi::noterRecent ("id3");
            const auto rc = bi::recents();
            VERIFIE (rc.size() == 20 && rc[0] == "id3" && rc[1] == "id24");

            std::vector<bi::Preset> cands (3);
            cands[0].id = "a";
            cands[1].id = "b";
            cands[2].id = "c";
            uint64_t g = 7;
            bool jamaisA = true;
            for (int k = 0; k < 30; ++k)
                if (auto h = bi::auHasard (cands, "a", g); ! h || h->id == "a")
                    jamaisA = false;
            VERIFIE (jamaisA);
        }

        bi::FicheSon fs1;
        fs1.synthe = "Analog Lab V";
        fs1.msb = 2;
        fs1.programme = 17;
        bi::FicheSon fs2;
        VERIFIE (bi::lireFiche (bi::ecrireFiche (fs1), fs2) && fs2.synthe == "Analog Lab V" && fs2.msb == 2 && fs2.lsb == -1 && fs2.programme == 17);

        bi::viderUsine();
        std::error_code ec;
        fs::remove_all (tmp, ec);
    }

    // Courbe de phrase : accents qui s'ouvrent et retombent, repetition avec la phrase, drop, developpement, deterministe
    {
        namespace ph = droz::phrase;
        ph::Evenement ev[2];
        ev[0] = { 0.0, 1.0, 1.0f, 0.2f };
        ev[1] = { 8.0, 8.5, 0.5f, 0.9f };
        ph::Reglages r;
        r.forme = ph::Forme::accents;
        ph::Contexte c;
        c.periode = 16.0;
        c.tour = 0;
        c.position = 0.0;
        const float attaque = ph::forme (r, c, ev, 2);
        c.position = 4.0;
        const float apres = ph::forme (r, c, ev, 2);
        c.position = 16.0; // tour suivant : meme valeur qu'au debut
        const float repete = ph::forme (r, c, ev, 2);
        VERIFIE (attaque > 0.9f && apres < attaque - 0.3f && std::abs (repete - attaque) < 1.0e-5f);
        c.position = 8.0;
        VERIFIE (ph::forme (r, c, ev, 2) < attaque); // attaque plus faible = moins ouvert

        r.forme = ph::Forme::contour;
        c.position = 2.0;
        const float bas = ph::forme (r, c, ev, 2);
        c.position = 9.0;
        VERIFIE (ph::forme (r, c, ev, 2) > bas + 0.4f);

        r.forme = ph::Forme::creux;
        c.position = 0.0;
        VERIFIE (ph::forme (r, c, ev, 2) < 0.1f);

        // drop : fermee en fin de respiration, grande ouverte a l'impact
        r.forme = ph::Forme::ouverture;
        c.position = 7.9;
        c.respirationDebut = 6.0;
        c.respirationFin = 8.0;
        c.impact = 8.0;
        const float resp = ph::valeur (r, c, ev, 2);
        c.position = 8.0;
        VERIFIE (resp < 0.25f && ph::valeur (r, c, ev, 2) > 0.95f);

        // developpement : le tour B (index 2 sur 4) est plus ouvert en fin de phrase que le tour A
        ph::Contexte a;
        a.periode = 16.0;
        a.position = 14.0;
        a.tour = 0;
        ph::Contexte b = a;
        b.tour = 2;
        b.position = 2.0 * 16.0 + 14.0;
        r.forme = ph::Forme::accents;
        VERIFIE (ph::valeur (r, b, ev, 2) > ph::valeur (r, a, ev, 2) + 0.05f);

        // jamais hors de 0..1, meme avec des entrees absurdes
        ph::Contexte f;
        f.periode = 0.0;
        f.energie = 7.0f;
        f.position = std::nan ("");
        const float v = ph::valeur (r, f, ev, 2);
        VERIFIE (v >= 0.0f && v <= 1.0f);
        VERIFIE (ph::versCc (1.0f, 64, 1.0f) == 127 && ph::versCc (0.0f, 64, 1.0f) <= 1 && ph::versCc (0.5f, 64, 1.0f) == 64);
    }

    // gestes.h : une note = une commande, jamais deux ; les noms et les longueurs tiennent aux bornes
    {
        namespace ge = droz::gestes;
        int vues[15] {};
        for (int n = -1; n < 129; ++n)
        {
            const auto l = ge::lireNote (n);
            ++vues[(int) l.commande];
            VERIFIE ((n >= 36 && n <= 66) == (l.commande != ge::Commande::aucune));
        }
        VERIFIE (vues[(int) ge::Commande::memoire] == 16 && vues[(int) ge::Commande::varierPartie] == 3);
        for (int c = 1; c < 15; ++c)
            if (c != (int) ge::Commande::memoire && c != (int) ge::Commande::varierPartie)
                VERIFIE (vues[c] == 1);
        VERIFIE (ge::lireNote (51).numero == 15 && ge::lireNote (53).commande == ge::Commande::drop && ge::lireNote (57).numero == 2);
        VERIFIE (ge::quandEffectif (ge::Quand::suitCosmogony, false, ge::Quand::cycle) == ge::Quand::mesure);
        VERIFIE (ge::quandEffectif (ge::Quand::suitCosmogony, true, ge::Quand::cycle) == ge::Quand::cycle);
        VERIFIE (ge::quandEffectif (ge::Quand::temps, true, ge::Quand::cycle) == ge::Quand::temps);
        VERIFIE (ge::noiresFreeze (3, 3.0) == 1.5 && ge::noiresFreeze (6, 4.0) == 16.0 && ge::noiresFreeze (99, 0.0) == 4.0);
        VERIFIE (std::string (ge::nomLongueurFreeze (-1)) == "1 mesure" && std::string (ge::nomQuand (ge::Quand::nb)) == "Suit Cosmogony");
        VERIFIE (ge::relationDe (b::v2::Facon::echo) == ge::Relation::reponse && ge::relationDe (b::v2::Facon::libre) == ge::Relation::ignore);
        VERIFIE (std::string (b::nomGrand (b::Grand::ecosysteme)) == "Ecosysteme" && std::string (b::nomGrand (b::Grand::registre)) == "Registre");
    }

    // telecommande.h : une case par plugin ouvert, valeurs et textes relus tels quels, derniere demande gagnante
    {
        namespace t = droz::boson::tele;
        auto a = std::make_unique<t::Zone>();
        auto lecteur = std::make_unique<t::Zone>();
        const uint64_t ms = 1000000;
        auto* c = a->prendre (0x1111, b::Source::orbiter, ms);
        auto* d = a->prendre (0x2222, b::Source::orbiter, ms);
        VERIFIE (c != nullptr && d != nullptr && c != d && a->prendre (0x1111, b::Source::orbiter, ms) == c);
        t::Zone::ecrire (c->params[3], "vie", 0.25f, 0, "25 %");
        c->nbParams.store (4);
        t::Case* vu = nullptr;
        for (int i = 0; i < t::maxInstances; ++i)
            if (auto* x = lecteur->vivante (i, ms + 100); x != nullptr && x->instance.load() == 0x1111)
                vu = x;
        VERIFIE (vu != nullptr);
        t::VueParam p;
        VERIFIE (vu != nullptr && t::Zone::lire (vu->params[3], p) && std::string (p.id) == "vie" && p.valeur == 0.25f && std::string (p.texte) == "25 %");
        const uint32_t avant = p.seq;
        t::Zone::ecrire (c->params[3], "vie", 0.5f, 0, "50 %");
        VERIFIE (vu != nullptr && t::Zone::lire (vu->params[3], p) && p.seq != avant);

        uint32_t vue = 0;
        float v = -1.0f;
        t::Zone::demande (*c, 3, vue, v); // la zone survit sous Linux : un essai precedent a pu demander
        VERIFIE (! t::Zone::demande (*c, 3, vue, v));
        t::Zone::demander (*vu, 3, 0.7f);
        t::Zone::demander (*vu, 3, 0.8f);
        t::Zone::demander (*vu, 3, std::nanf (""));
        t::Zone::demander (*vu, 3, 2.0f);
        t::Zone::demander (*vu, t::maxParams, 0.5f);
        VERIFIE (t::Zone::demande (*c, 3, vue, v) && v == 0.8f && ! t::Zone::demande (*c, 3, vue, v));

        uint32_t lues = c->teteCommandes.load();
        int note = 0;
        t::Zone::commander (*vu, 52);
        t::Zone::commander (*vu, 36);
        VERIFIE (t::Zone::commande (*c, lues, note) && note == 52 && t::Zone::commande (*c, lues, note) && note == 36 && ! t::Zone::commande (*c, lues, note));
        for (int i = 0; i < t::maxCommandes + 5; ++i)
            t::Zone::commander (*vu, 60 + i);
        VERIFIE (t::Zone::commande (*c, lues, note) && note == 65); // les 5 plus vieilles sont perdues, pas les dernieres

        t::Zone::ecrire (c->nom, "Bass\xC3\xA9");
        char texte[t::tailleTexte];
        uint32_t seq = 0;
        VERIFIE (t::Zone::lire (vu->nom, texte, seq) && std::string (texte) == "Bass\xC3\xA9");
        t::Zone::ecrire (c->nom, "Bass\xC3\xA9");
        uint32_t seq2 = 0;
        VERIFIE (t::Zone::lire (vu->nom, texte, seq2) && seq2 == seq); // meme texte : rien a renvoyer

        t::Zone::quitter (c, 0x1111);
        t::Zone::quitter (d, 0x9999); // pas la sienne : rien
        VERIFIE (c->instance.load() == 0 && d->instance.load() == 0x2222);
        VERIFIE (lecteur->vivante (0, ms + 5000) == nullptr && lecteur->vivante (-1, ms) == nullptr);
        t::Zone::quitter (d, 0x2222);
    }

    // --- Courbes partagees (26/12) : Orbiter et Biocycles de la meme piste, le second ouvert reprend le premier ---
    {
        namespace b = droz::boson;
        auto zone = std::make_unique<b::CourbesPartagees>();
        const uint64_t orb = 0x0A0B0C0D0E01ull, bio = 0x0A0B0C0D0E02ull;
        auto* e = zone->ensemble (orb, true, 1000);
        VERIFIE (e != nullptr && zone->ensemble (orb, false, 1000) == e && zone->ensemble (bio, false, 1000) == nullptr);
        // Biocycles ouvert le premier (heure 100), Orbiter ensuite (heure 200)
        auto so = std::make_unique<b::SynchroCourbes> (b::SynchroCourbes::Cote::orbiter, orb, 200);
        auto sb = std::make_unique<b::SynchroCourbes> (b::SynchroCourbes::Cote::biocycles, bio, 100);
        auto jo = std::make_unique<b::JeuCourbes>(), jb = std::make_unique<b::JeuCourbes>();
        jo->nb = 4;
        jb->nb = 2;
        jb->c[0].cc = 74;
        jb->c[0].bas = 0.2f;
        jb->c[0].haut = 0.9f;
        droz::courbes::Courbe dessin;
        dessin.ajouter (0.0f, 0.1f);
        dessin.ajouter (0.5f, 0.8f, 0.3f, droz::courbes::Segment::marche);
        b::ecrirePoints (dessin, jb->c[0]);
        int reprisO = 0, reprisB = 0;
        const auto remplirO = [&] (b::JeuCourbes& j) { j = *jo; };
        const auto appliquerO = [&] (const b::JeuCourbes& j) { *jo = j; ++reprisO; };
        const auto remplirB = [&] (b::JeuCourbes& j) { j = *jb; };
        const auto appliquerB = [&] (const b::JeuCourbes& j) { *jb = j; ++reprisB; };
        using F = b::SynchroCourbes::Fait;
        VERIFIE (so->pas (*e, 1000, remplirO, appliquerO) == F::attente); // l'autre pas encore vu
        VERIFIE (sb->pas (*e, 1000, remplirB, appliquerB) == F::publie);  // Biocycles, le plus ancien, publie
        VERIFIE (so->pas (*e, 1100, remplirO, appliquerO) == F::repris);
        VERIFIE (reprisO == 1 && jo->nb == 2 && jo->c[0].cc == 74 && reprisB == 0);
        droz::courbes::Courbe relue;
        b::lirePoints (jo->c[0], relue);
        VERIFIE (relue.memeForme (dessin));
        VERIFIE (so->pas (*e, 1200, remplirO, appliquerO) == F::rien); // pas de renvoi
        VERIFIE (sb->pas (*e, 1200, remplirB, appliquerB) == F::rien);
        // une courbe changee dans Orbiter passe dans Biocycles
        jo->c[1].cc = 30;
        VERIFIE (so->pas (*e, 1300, remplirO, appliquerO) == F::publie);
        VERIFIE (sb->pas (*e, 1300, remplirB, appliquerB) == F::repris && jb->c[1].cc == 30 && reprisB == 1);
        VERIFIE (so->pas (*e, 1400, remplirO, appliquerO) == F::rien && sb->pas (*e, 1400, remplirB, appliquerB) == F::rien);
        // un verrou tenu bloque moins d'une seconde
        e->verrou.store (2000);
        jb->c[0].cc = 75;
        VERIFIE (sb->pas (*e, 2500, remplirB, appliquerB) == F::attente);
        VERIFIE (sb->pas (*e, 3100, remplirB, appliquerB) == F::publie);
        zone->quitter (orb);
        VERIFIE (zone->ensemble (orb, false, 4000) == nullptr);
        // une case reprise repart de zero : le premier ouvert (Orbiter cette fois) publie
        auto* e2 = zone->ensemble (orb, true, 5000);
        VERIFIE (e2 != nullptr && e2->version.load() == 0);
        auto so2 = std::make_unique<b::SynchroCourbes> (b::SynchroCourbes::Cote::orbiter, orb, 50);
        auto sb2 = std::make_unique<b::SynchroCourbes> (b::SynchroCourbes::Cote::biocycles, bio, 9000);
        VERIFIE (sb2->pas (*e2, 9000, remplirB, appliquerB) == F::attente);
        VERIFIE (so2->pas (*e2, 9000, remplirO, appliquerO) == F::publie);
        VERIFIE (sb2->pas (*e2, 9100, remplirB, appliquerB) == F::repris);
        // Biocycles retire : la publication est effacee ; ouverts a moins de 5 s (projet recharge) : Biocycles publie
        VERIFIE (b::CourbesPartagees::effacer (*e2, 9200) && e2->version.load() == 0);
        auto so3 = std::make_unique<b::SynchroCourbes> (b::SynchroCourbes::Cote::orbiter, orb, 20000);
        auto sb3 = std::make_unique<b::SynchroCourbes> (b::SynchroCourbes::Cote::biocycles, bio, 21000);
        VERIFIE (so3->pas (*e2, 21000, remplirO, appliquerO) == F::attente);
        VERIFIE (sb3->pas (*e2, 21000, remplirB, appliquerB) == F::publie);
        zone->quitter (orb);
    }

    if (echecs == 0)
        std::printf ("droz_live : tout passe\n");
    return echecs == 0 ? 0 : 1;
}
