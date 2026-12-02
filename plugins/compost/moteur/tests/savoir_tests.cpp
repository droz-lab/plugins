// Tests du chargement de la base de connaissances. Sans dependance : un echec s'affiche et compte.
#include "essais.h"

#include "compost/savoir.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace
{

bool contient (const compost::Base& base, const std::string& a, const std::string& b)
{
    for (const auto& e : base.erreurs)
        if (e.find (a) != std::string::npos && e.find (b) != std::string::npos)
            return true;
    return false;
}

void baseValide (const std::filesystem::path& dossier)
{
    const auto base = compost::chargerBase (dossier);
    for (const auto& e : base.erreurs)
        std::cout << "  " << e << "\n";
    verifier (base.valide(), "la base d'exemple se charge sans erreur");
    verifier (base.regles.size() == 3, "trois regles lues");
    if (base.regles.size() != 3)
        return;

    // L'ordre est celui du manifeste puis du fichier : il ne depend pas du systeme de fichiers.
    verifier (base.regles[0].id == "exemple-mesure" && base.regles[1].id == "exemple-traite"
                  && base.regles[2].id == "exemple-perso", "ordre du manifeste respecte");

    const auto* r = base.trouver ("exemple-traite");
    verifier (r != nullptr, "trouver() rend la regle");
    if (r != nullptr)
    {
        verifier (r->niveau == compost::Niveau::convention && std::string (compost::lettre (r->niveau)) == "C", "niveau C");
        verifier (r->famille == compost::Famille::stylistique, "famille stylistique");
        verifier (r->profils.size() == 1 && r->profils[0] == "exemple-profil", "profil lu");
        verifier (r->source.licence == "CC BY" && r->source.url.empty(), "source lue, adresse facultative");
        verifier (r->fichier == "regles/exemples-a.json", "fichier d'origine garde");
    }
    const auto* p = base.trouver ("exemple-perso");
    verifier (p != nullptr && p->niveau == compost::Niveau::imaginaire && p->signe == "fx"
                  && p->famille == compost::Famille::aucune, "regle de niveau I signee, sans famille");
    verifier (base.trouver ("inconnue") == nullptr, "trouver() rend nul pour un identifiant absent");

    // Meme base, meme resultat.
    const auto encore = compost::chargerBase (dossier);
    bool pareil = encore.regles.size() == base.regles.size();
    for (size_t i = 0; pareil && i < base.regles.size(); ++i)
        pareil = encore.regles[i].id == base.regles[i].id && encore.regles[i].test == base.regles[i].test;
    verifier (pareil, "deux chargements donnent la meme base");
}

void baseInvalide (const std::filesystem::path& dossier)
{
    const auto base = compost::chargerBase (dossier);
    verifier (! base.valide(), "la base fautive est refusee");
    verifier (base.regles.empty(), "aucune regle rendue quand il y a une erreur");

    const char* f = "regles/fautes.json";
    verifier (contient (base, f, "regles[0].id"), "identifiant mal forme signale");
    verifier (contient (base, f, "regles[1].source"), "source manquante signalee");
    verifier (contient (base, f, "regles[2].niveau"), "niveau inconnu signale");
    verifier (contient (base, f, "regles[3].niveau"), "choix Fx hors niveau I signale");
    verifier (contient (base, f, "regles[4].signe"), "niveau I sans signature signale");
    verifier (contient (base, f, "regles[5].profils"), "regle stylistique sans profil signalee");
    verifier (contient (base, f, "regles[6].test"), "test manquant signale");
    verifier (contient (base, f, "regles[7].source.licence"), "licence manquante signalee");
    verifier (contient (base, f, "regles[8].nivau"), "champ inconnu signale par son nom");
    verifier (contient (base, f, "\"doublon\" existe deja"), "identifiant en double signale");
    verifier (contient (base, "regles/absent.json", "introuvable"), "fichier absent signale");
    verifier (contient (base, "regles/casse.json", "JSON illisible"), "JSON casse signale");
    verifier (contient (base, "regles/vieux.json", "format"), "format inconnu signale");
    verifier (base.erreurs.size() == 13, "treize erreurs, pas une de plus (" + std::to_string (base.erreurs.size()) + ")");
}

// Tous les fichiers d'un dossier, lus en memoire, nommes comme dans la base ("regles/a.json").
struct EnMemoire
{
    std::vector<std::string> noms, contenus;

    explicit EnMemoire (const std::filesystem::path& dossier)
    {
        std::vector<std::filesystem::path> chemins;
        for (const auto& e : std::filesystem::recursive_directory_iterator (dossier))
            if (e.is_regular_file())
                chemins.push_back (e.path());
        std::sort (chemins.begin(), chemins.end());
        for (const auto& c : chemins)
        {
            std::ifstream f (c, std::ios::binary);
            std::ostringstream t;
            t << f.rdbuf();
            noms.push_back (std::filesystem::relative (c, dossier).generic_string());
            contenus.push_back (t.str());
        }
    }

    std::vector<compost::FichierBase> fichiers() const
    {
        std::vector<compost::FichierBase> v;
        for (size_t i = 0; i < noms.size(); ++i)
            v.push_back ({ noms[i], contenus[i] });
        return v;
    }
};

// Meme base sur disque et en memoire : memes erreurs dans le meme ordre, memes objets dans le meme ordre.
bool memeBase (const compost::Base& a, const compost::Base& b)
{
    auto ids = [] (const auto& liste)
    {
        std::vector<std::string> v;
        for (const auto& x : liste)
            v.push_back (x.id);
        return v;
    };
    bool pareil = a.erreurs == b.erreurs && ids (a.regles) == ids (b.regles) && ids (a.systemes) == ids (b.systemes)
                  && ids (a.modes) == ids (b.modes) && ids (a.tables) == ids (b.tables) && ids (a.fonctions) == ids (b.fonctions)
                  && ids (a.profils) == ids (b.profils) && ids (a.ecritures) == ids (b.ecritures);
    for (size_t i = 0; pareil && i < a.regles.size(); ++i)
        pareil = a.regles[i].titre == b.regles[i].titre && a.regles[i].fichier == b.regles[i].fichier
                 && a.regles[i].test == b.regles[i].test && a.regles[i].niveau == b.regles[i].niveau;
    for (size_t i = 0; pareil && i < a.modes.size(); ++i)
        pareil = a.modes[i].degres == b.modes[i].degres && a.modes[i].alias == b.modes[i].alias;
    for (size_t i = 0; pareil && i < a.tables.size(); ++i)
        pareil = a.tables[i].comptages.size() == b.tables[i].comptages.size();
    return pareil;
}

// Base lue en memoire (palier 2, etape 1 : la base embarquee dans le plugin).
void baseEnMemoire (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    for (const auto& d : { exemples / "valide", exemples / "invalide", savoir })
    {
        const EnMemoire m (d);
        verifier (memeBase (compost::chargerBase (d), compost::chargerBase (m.fichiers())),
                  "memoire : meme base, memes erreurs, meme ordre que sur disque (" + d.filename().string() + ")");
    }

    const EnMemoire m (exemples / "valide");

    // Un fichier nomme par le manifeste et absent : introuvable, comme sur disque.
    auto sansUn = m.fichiers();
    for (auto i = sansUn.begin(); i != sansUn.end(); ++i)
        if (i->nom == "regles/exemples-a.json")
        {
            sansUn.erase (i);
            break;
        }
    const auto b1 = compost::chargerBase (sansUn);
    verifier (! b1.valide() && b1.regles.empty() && contient (b1, "regles/exemples-a.json", "introuvable"), "memoire : fichier absent signale");

    // Sans manifeste : introuvable.
    verifier (contient (compost::chargerBase (std::vector<compost::FichierBase> {}), "base.json", "introuvable"), "memoire : base vide refusee");

    // Deux fichiers de meme nom ("./" ne compte pas) : erreur, rien n'est lu.
    auto double_ = m.fichiers();
    double_.push_back ({ "./regles/exemples-a.json", double_.front().contenu });
    const auto b2 = compost::chargerBase (double_);
    verifier (! b2.valide() && b2.regles.empty() && contient (b2, "exemples-a.json", "en double"), "memoire : fichier en double refuse");

    // Un contenu fautif est refuse avec le meme message que sur disque.
    auto casse = m.fichiers();
    for (auto& f : casse)
        if (f.nom == "base.json")
            f.contenu = "{";
    const auto b3 = compost::chargerBase (casse);
    verifier (! b3.valide() && contient (b3, "base.json", "JSON illisible"), "memoire : JSON casse signale");
}

void baseReelle (const std::filesystem::path& dossier)
{
    const auto base = compost::chargerBase (dossier);
    for (const auto& e : base.erreurs)
        std::cout << "  " << e << "\n";
    verifier (base.valide(), "la base savoir/ est valide");
    std::cout << "base savoir/ : " << base.systemes.size() << " systeme(s), " << base.modes.size() << " mode(s), "
              << base.regles.size() << " regle(s) et notice(s)\n";

    // Chaque regle et chaque notice nomme un test qui existe ici.
    for (const auto& r : base.regles)
        verifier (testConnu (r.test), "la regle \"" + r.id + "\" nomme un test connu (\"" + r.test + "\")");
}
}

void essaisSavoir (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    baseValide (exemples / "valide");
    baseInvalide (exemples / "invalide");
    verifier (! compost::chargerBase (exemples / "nulle-part").valide(), "dossier absent : erreur, pas de plantage");
    baseReelle (savoir);
    baseEnMemoire (exemples, savoir);
}
