// Tests des motifs de jeu d'accords (regles motif-lecture, motif-notes-communes, motif-basse-tenue ; savoir/motifs/).
#include "essais.h"

#include "compost/motifs.h"
#include "compost/recette.h"

#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
using namespace compost;

bool proche (double a, double b) { return std::abs (a - b) < 1.0e-9; }

// Les attaques d'une grille : (pas, force) par symbole X, x ou g.
std::vector<std::pair<int, int>> attaquesDe (const std::string& grille)
{
    std::vector<std::pair<int, int>> a;
    for (size_t i = 0; i < grille.size(); ++i)
        if (grille[i] == 'X' || grille[i] == 'x' || grille[i] == 'g')
            a.push_back ({ static_cast<int> (i), grille[i] == 'X' ? forceAccent : (grille[i] == 'g' ? forceFantome : forceAttaque) });
    return a;
}

// Quatre voix : do mineur puis la bemol majeur, une note commune (mib4, 63).
const std::vector<std::vector<int>> deuxAccords { { 48, 55, 63, 67 }, { 44, 60, 63, 68 } };
}

void essaisMotifs (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "motifs : la base se charge");
    if (! base.valide())
        return;

    // La bibliotheque demandee par Fx (retour d'ecoute 8) : au moins ces jeux, chacun avec sa notice sourcee.
    for (const char* id : { "motif-plaque", "motif-blanches", "motif-noires", "motif-croches", "motif-doubles", "motif-valse",
                            "motif-skank-ska", "motif-skank-reggae", "motif-gallop", "motif-ghost", "motif-clave-son-3-2",
                            "motif-arpege-montant" })
        verifier (base.motif (id) != nullptr, std::string ("motifs : ") + id + " est dans la base");
    verifier (base.motifs.size() >= 20, "motifs : au moins 20 motifs dans la base");
    for (const auto& m : base.motifs)
    {
        const auto* notice = base.trouver (m.id);
        verifier (notice != nullptr && notice->test == "motifs" && ! notice->source.ref.empty()
                      && (notice->niveau == Niveau::imaginaire || ! notice->source.url.empty()),
                  "motifs : " + m.id + " a sa notice (source avec adresse, niveau, test)");
    }

    // Chaque motif : ses frappes tombent aux pas de sa grille, avec la force du symbole, et rendues sur un accord d'une
    // longueur de motif, ses notes attaquent aux memes dates (regle motif-lecture).
    for (const auto& m : base.motifs)
    {
        const auto c = compiler (m);
        const double longueur = m.dureeAccord ? 4.0 : c.noires;
        std::multiset<std::pair<long long, int>> attendues, frappees, jouees;
        size_t nb = 0;
        for (const auto& l : m.lignes)
            for (const auto& [pas, force] : attaquesDe (l.grille))
            {
                const int paire = pas / 2;
                const double date = (2.0 * paire + (pas % 2 == 0 ? 0.0 : 2.0 * m.swing / 100.0)) / m.pas;
                attendues.insert ({ std::llround (date * 1.0e6), force });
                ++nb;
            }
        for (const auto& f : c.frappes)
        {
            frappees.insert ({ std::llround (f.debut * 1.0e6), f.force });
            verifier (f.fin > f.debut && f.fin <= 1.0 + 1.0e-12, m.id + " : chaque frappe a une duree, dans le motif");
        }
        verifier (c.frappes.size() == nb && frappees == attendues, m.id + " : frappes aux pas de la grille, force du symbole");
        bool triees = true;
        for (size_t i = 1; i < c.frappes.size(); ++i)
            triees = triees && c.frappes[i - 1].debut <= c.frappes[i].debut;
        verifier (triees, m.id + " : frappes triees par date");

        // Rendu sur un seul accord a quatre voix toutes differentes, sans la basse tenue : les dates d'attaque.
        const std::vector<std::vector<int>> un { { 40, 52, 59, 64 } };
        auto sansBasse = c;
        sansBasse.basseTenue = false;
        const auto notes = rythmer (sansBasse, un, longueur, false);
        std::set<long long> datesNotes, datesFrappes;
        for (const auto& n : notes)
            datesNotes.insert (std::llround (n.debut / longueur * 1.0e6));
        for (const auto& f : c.frappes)
            datesFrappes.insert (std::llround (f.debut * 1.0e6));
        verifier (! notes.empty() && datesNotes == datesFrappes, m.id + " : rendu, les notes attaquent aux pas de la grille");

        // Sur une suite d'accords : jamais deux notes de meme hauteur en meme temps, rien hors des cases, et deux
        // rendus identiques (deterministe).
        const std::vector<std::vector<int>> suite { { 48, 55, 63, 67 }, { 44, 60, 63, 68 }, { 46, 58, 62, 65 }, { 43, 59, 62, 67 } };
        for (double parCase : { 2.0, 4.0, 8.0 })
            for (bool tenir : { false, true })
            {
                const auto a = rythmer (c, suite, parCase, tenir), b = rythmer (c, suite, parCase, tenir);
                bool sain = a == b && ! a.empty();
                std::map<int, double> finDe;
                for (const auto& n : a)
                {
                    sain = sain && n.fin > n.debut && n.debut >= -1.0e-12 && n.fin <= 4 * parCase + 1.0e-9;
                    const auto it = finDe.find (n.hauteur);
                    sain = sain && (it == finDe.end() || it->second <= n.debut + 1.0e-9);
                    finDe[n.hauteur] = n.fin;
                }
                verifier (sain, m.id + " : quatre accords de " + std::to_string (parCase) + " noires, aucune note doublee ni hors case");
            }
    }

    // Le plaque : une frappe, toute la duree de l'accord, toutes les voix ; notes communes tenues ou rejouees.
    {
        const auto c = compiler (*base.motif ("motif-plaque"));
        verifier (plaque (c) && ! c.basseTenue, "motif-plaque : une frappe, tout l'accord, toute sa duree");
        const auto tenues = rythmer (c, deuxAccords, 4.0, true), rejouees = rythmer (c, deuxAccords, 4.0, false);
        int longues = 0;
        for (const auto& n : tenues)
            longues += proche (n.debut, 0.0) && proche (n.fin, 8.0) ? 1 : 0;
        verifier (tenues.size() == 7 && longues == 1, "motif-plaque, notes communes tenues : le mib commun dure deux accords");
        // Unisson dans l'accord suivant (texture fusion) : une seule note tenue, comme la lecture.
        const auto unisson = rythmer (c, { { 40, 60, 64, 67 }, { 40, 60, 64, 64 } }, 4.0, true);
        int soixanteQuatre = 0;
        for (const auto& n : unisson)
            soixanteQuatre += n.hauteur == 64 ? 1 : 0;
        verifier (soixanteQuatre == 1, "motif-plaque, notes communes tenues : une note doublee a l'unisson reste une note tenue");
        verifier (rejouees.size() == 8, "motif-plaque, notes communes rejouees : chaque accord rejoue ses quatre notes");
    }

    // Blanches sur un accord par mesure : chaque accord joue deux fois (ce que Fx attendait de "deux par mesure"), et
    // avec un motif rythme, une note commune se rejoue (question 6 du cadrage, choix a).
    {
        const auto c = compiler (*base.motif ("motif-blanches"));
        const auto n = rythmer (c, deuxAccords, 4.0, true);
        std::set<long long> dates;
        for (const auto& x : n)
            dates.insert (std::llround (x.debut * 1000));
        verifier (n.size() == 16 && dates == std::set<long long> { 0, 2000, 4000, 6000 },
                  "motif-blanches : deux attaques par accord d'une mesure, notes communes rejouees");
    }

    // Swing : le shuffle retarde la seconde croche de chaque temps aux deux tiers.
    {
        const auto c = compiler (*base.motif ("motif-shuffle"));
        verifier (c.frappes.size() == 8 && proche (c.frappes[1].debut, 2.0 * 0.66 / 8.0) && proche (c.frappes[2].debut, 0.25),
                  "motif-shuffle : swing 66 %, seconde croche a 0,66 du temps");
    }

    // Note fantome : courte (30 % d'un pas au plus) et douce.
    {
        const auto c = compiler (*base.motif ("motif-ghost"));
        bool ok = c.frappes.size() == 8;
        for (const auto& f : c.frappes)
            if (f.force == forceFantome)
                ok = ok && f.fin - f.debut <= 0.3 / 16 + 1.0e-12;
        verifier (ok, "motif-ghost : notes fantomes courtes et douces");
    }

    // Basse tenue (regle motif-basse-tenue) : le skank ne touche pas la basse, elle tient l'accord ; la valse, si.
    {
        const auto skank = compiler (*base.motif ("motif-skank-reggae"));
        const auto n = rythmer (skank, deuxAccords, 4.0, false, 1u);
        verifier (skank.basseTenue && n.size() == 2 && proche (n[0].fin, 4.0) && proche (n[1].debut, 4.0),
                  "motif-skank-reggae : la basse tient chaque accord entier");
        verifier (! compiler (*base.motif ("motif-valse")).basseTenue, "motif-valse : la basse suit sa ligne B");
        const auto h = rythmer (skank, deuxAccords, 4.0, false, voixToutes & ~1u);
        bool hauts = h.size() == 12;
        for (const auto& x : h)
            hauts = hauts && x.voix > 0;
        verifier (hauts, "motif-skank-reggae : les voix du haut jouent 2 et 4 seulement");
    }

    // Un motif plus long que l'accord est coupe ; plus court, il se repete depuis le debut de l'accord.
    {
        const auto clave = compiler (*base.motif ("motif-clave-son-3-2"));
        const auto n = rythmer (clave, deuxAccords, 2.0, false, voixToutes & ~1u); // demi-mesures
        std::set<long long> dates;
        for (const auto& x : n)
            dates.insert (std::llround (x.debut * 1000));
        // Premiere moitie de la clave (x..x ..x.) sur chaque demi-mesure : 0, 0,75, 1,5 ; puis 2, 2,75, 3,5.
        verifier (dates == std::set<long long> { 0, 750, 1500, 2000, 2750, 3500 }, "motif-clave-son-3-2 : coupe au changement d'accord");
        const auto noires = compiler (*base.motif ("motif-noires"));
        verifier (rythmer (noires, { deuxAccords[0] }, 8.0, false, 2u).size() == 8, "motif-noires : repete sur un accord de deux mesures");
    }

    // Arpege : une note a la fois, de la basse vers le haut.
    {
        const auto c = compiler (*base.motif ("motif-arpege-montant"));
        const auto n = rythmer (c, { deuxAccords[0] }, 4.0, false);
        bool ok = n.size() == 8 && ! c.basseTenue;
        for (size_t i = 0; ok && i < n.size(); ++i)
            ok = n[i].voix == static_cast<int> (i % 4) && proche (n[i].debut, 0.5 * static_cast<double> (i));
        verifier (ok, "motif-arpege-montant : basse, tenor, alto, soprano, en croches");
    }

    // Groupes du menu Motif (etape E) : chaque motif de la base est dans un groupe, chaque groupe est une notice
    // "groupe-motif-..." et porte au moins un motif ; la densite range le menu du plus simple au plus dense.
    {
        std::map<std::string, int> parGroupe;
        for (const auto& r : base.regles)
            if (r.id.rfind ("groupe-motif-", 0) == 0)
                parGroupe[r.id] = 0;
        bool tous = parGroupe.size() >= 6;
        for (const auto& m : base.motifs)
        {
            const auto g = parGroupe.find (m.groupe);
            tous = tous && g != parGroupe.end();
            if (g != parGroupe.end())
                ++g->second;
        }
        for (const auto& [id, n] : parGroupe)
            tous = tous && n > 0;
        verifier (tous, "motifs : chaque motif dans un groupe de la base, aucun groupe vide");
        const auto densite = [&] (const char* id) { const auto* m = base.motif (id); return m != nullptr ? attaquesParMesure (*m) : -1.0; };
        verifier (proche (densite ("motif-plaque"), 1.0) && proche (densite ("motif-croches"), 8.0) && proche (densite ("motif-folk"), 6.0)
                      && proche (densite ("motif-clave-son-3-2"), 5.0) && proche (densite ("motif-stride"), 4.0)
                      && proche (densite ("motif-montuno"), 4.5) && proche (densite ("motif-cloche-12-8"), 7.0)
                      && proche (densite ("motif-bossa"), 8.0) && proche (densite ("motif-valse"), 4.0),
                  "motifs : attaques par mesure de 4/4 (dates distinctes, toutes lignes)");
        verifier (base.motifs.size() >= 35, "motifs : au moins 35 motifs (etape E)");
    }

    // Base invalide : une grille de mauvaise longueur ou un symbole inconnu nomment le champ.
    {
        const std::string manifeste = R"({ "format": 1, "regles": [], "motifs": ["m.json"] })";
        const auto essai = [&] (const std::string& voix)
        {
            const std::string m = R"({ "format": 1, "motifs": [ { "id": "motif-essai", "titre": "essai", "niveau": "C",
                "source": { "ref": "essai", "url": "https://example.org", "licence": "a nous" }, "test": "motifs",
                "mesure": "4/4", "pas": 4, "voix": )" + voix + " } ] }";
            return chargerBase (std::vector<FichierBase> { { "base.json", manifeste }, { "m.json", m } });
        };
        const auto bonne = essai (R"({ "A": "x-x." })");
        verifier (bonne.valide() && bonne.motif ("motif-essai") != nullptr, "motifs : un motif minimal se lit");
        for (const char* faux : { R"({ "A": "x-x" })", R"({ "A": "x-y." })", R"({ "Z": "x..." })", R"({ "A": "-x.." })", R"({ "A": "...." })" })
        {
            const auto b = essai (faux);
            verifier (! b.valide() && ! b.erreurs.empty() && b.erreurs[0].find ("voix") != std::string::npos,
                      std::string ("motifs : grille refusee, le champ est nomme : ") + faux);
        }
        // Un groupe inconnu, ou une regle qui n'est pas un groupe de motifs, est refuse.
        for (const char* faux : { R"({ "A": "x-x." }, "groupe": "groupe-motif-absent")", R"({ "A": "x-x." }, "groupe": "motif-essai")" })
        {
            const auto b = essai (faux);
            verifier (! b.valide() && ! b.erreurs.empty() && b.erreurs[0].find ("groupe") != std::string::npos,
                      std::string ("motifs : groupe refuse, le champ est nomme : ") + faux);
        }
    }

    // Recette : "harmonie.motif" choisit le jeu de l'export MIDI ; sans lui, rien ne change.
    {
        const std::string tete = R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "rock-pop-folk", "tempo": 100, "graine": 7,
            "sections": [{ "mesures": 4, "progression": "auto", "accords": 4 }], )";
        const auto lire = [&] (const std::string& harmonie) { return lireRecette (base, tete + R"("harmonie": { "sons": 3)" + harmonie + " } }"); };
        const auto sans = lire (""), plaqueR = lire (R"(, "motif": "motif-plaque")"), skank = lire (R"(, "motif": "motif-skank-ska")");
        verifier (sans && plaqueR && skank && skank.valeur->motif == "motif-skank-ska", "recette : harmonie.motif se lit");
        verifier (! lire (R"(, "motif": "motif-inconnu")"), "recette : un motif absent de la base est refuse");
        if (sans && plaqueR && skank)
        {
            const auto a = exporterMidi (base, composer (base, *sans.valeur));
            const auto b = exporterMidi (base, composer (base, *plaqueR.valeur));
            const auto c1 = exporterMidi (base, composer (base, *skank.valeur));
            const auto c2 = exporterMidi (base, composer (base, *skank.valeur));
            verifier (! a.empty() && a == b, "recette : motif plaque = export d'avant, a l'octet");
            verifier (! c1.empty() && c1 == c2 && c1 != a && c1.size() > a.size(), "recette : motif skank, meme recette = meme fichier, plus de notes");
        }
    }
}
