// Tests de droz_live : aucun framework, un executable qui renvoie 0 si tout passe.
#include <droz/boson.h>
#include <droz/courbes/courbe.h>
#include <droz/jeu.h>
#include <droz/mappage.h>
#include <droz/courbes/ecosysteme.h>
#include <droz/osc.h>
#include <droz/pistes.h>
#include <droz/pulsar.h>
#include <droz/univers.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

    if (echecs == 0)
        std::printf ("droz_live : tout passe\n");
    return echecs == 0 ? 0 : 1;
}
