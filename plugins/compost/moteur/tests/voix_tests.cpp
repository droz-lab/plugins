// Tests de la conduite des voix et du critique (paliers/PALIER-1.md, modules 8 et 9).
#include "essais.h"

#include "compost/voix.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "choc/text/choc_JSON.h"

namespace
{
using namespace compost;

std::vector<Accord> accords (const Base& base, const char* mode, const std::vector<const char*>& chiffrages)
{
    std::vector<Accord> r;
    const auto* m = base.mode (mode);
    const auto* s = base.systeme ("12-tet");
    for (const auto* c : chiffrages)
    {
        const auto a = lireAccord (*s, m->degres, c);
        verifier (a.valeur.has_value(), std::string ("lecture de ") + c);
        if (a)
            r.push_back (*a.valeur);
    }
    return r;
}

DemandeVoix demande (const Base& base, const std::vector<const char*>& chiffrages, int voix = 4,
                     const char* ecriture = "ecriture-libre", Texture t = Texture::independantes, bool boucle = false)
{
    DemandeVoix d;
    d.mode = "ionien";
    d.tonique = "do";
    d.accords = accords (base, "ionien", chiffrages);
    d.voix = voix;
    d.ecriture.id = ecriture;
    d.ecriture.texture = t;
    d.boucle = boucle;
    return d;
}

std::vector<int> ligne (const Systeme& s, std::initializer_list<const char*> notes)
{
    std::vector<int> r;
    for (const auto* n : notes)
    {
        const auto h = lireHauteur (s, n);
        verifier (h.has_value(), std::string ("hauteur ") + n);
        r.push_back (h.value_or (0));
    }
    return r;
}

int compter (const Realisation& r, const std::string& regle, Gravite g)
{
    return static_cast<int> (std::count_if (r.verdicts.begin(), r.verdicts.end(),
                                            [&] (const Verdict& v) { return v.regle == regle && v.gravite == g; }));
}

int compter (const Realisation& r, const std::string& regle)
{
    return static_cast<int> (std::count_if (r.verdicts.begin(), r.verdicts.end(), [&] (const Verdict& v) { return v.regle == regle; }));
}

std::string montrer (const Systeme& s, const Realisation& r)
{
    std::ostringstream o;
    if (! r)
        return "ERREUR " + r.erreur;
    for (const auto& l : r.hauteurs)
    {
        for (int h : l)
            o << ecrireHauteur (s, h) << " ";
        o << "| ";
    }
    for (const auto& v : r.verdicts)
        o << "\n  " << v.accord << " " << v.regle << " " << nomGravite (v.gravite) << " " << v.texte;
    return o.str();
}

void hauteurs (const Systeme& s)
{
    verifier (lireHauteur (s, "do4") == 60 && lireHauteur (s, "la4") == 69 && lireHauteur (s, "fa2") == 41
                  && lireHauteur (s, "sol5") == 79 && lireHauteur (s, "si#3") == 60 && lireHauteur (s, "dob4") == 59
                  && lireHauteur (s, "do-1") == 0 && lireHauteur (s, "C4") == 60 && lireHauteur (s, "Bb3") == 58,
              "hauteurs : notation scientifique (do4 = 60, la4 = 69, l'octave suit le nom)");
    verifier (! lireHauteur (s, "do") && ! lireHauteur (s, "4") && ! lireHauteur (s, "dox4") && ! lireHauteur (s, "do12345"),
              "hauteurs : textes refuses");
    bool allerRetour = true;
    for (int h = -12; h <= 140; ++h)
        allerRetour = allerRetour && lireHauteur (s, ecrireHauteur (s, h)) == h;
    verifier (allerRetour && ecrireHauteur (s, 61) == "do#4" && ecrireHauteur (s, 41) == "fa2", "hauteurs : ecrire puis relire");
}

// Exemples ecrits a la main, verdicts attendus connus.
void critique (const Base& base, const Systeme& s)
{
    // I -> V, conduite d'ecole : la note commune (sol) tenue, les autres au plus pres. Aucun verdict.
    {
        auto d = demande (base, { "I", "V" });
        const auto r = critiquer (base, d, { ligne (s, { "do3", "sol3", "mi4", "do5" }), ligne (s, { "sol2", "sol3", "re4", "si4" }) });
        verifier (r && r.verdicts.empty() && r.cout.deplacement == 8, "critique : I -> V d'ecole, aucun verdict, deplacement 8" + montrer (s, r));
    }
    // I -> ii, tout monte d'un ton : quintes (basse et tenor) et octaves (basse et soprano) paralleles.
    {
        auto d = demande (base, { "I", "ii" });
        const std::vector<std::vector<int>> h { ligne (s, { "do3", "sol3", "mi4", "do5" }), ligne (s, { "re3", "la3", "fa4", "re5" }) };
        const auto r = critiquer (base, d, h);
        verifier (compter (r, "voix-paralleles", Gravite::erreur) == 2 && r.cout.erreurs == 2, "critique : quintes et octaves paralleles" + montrer (s, r));
        d.ecriture.texture = Texture::fusion;
        const auto f = critiquer (base, d, h);
        verifier (compter (f, "voix-paralleles", Gravite::licence) == 2 && f.cout.erreurs == 0, "critique : en texture fusion, des licences" + montrer (s, f));
        d.ecriture.texture = Texture::independantes;
        d.ecriture.eteintes = { "voix-paralleles" };
        const auto e = critiquer (base, d, h);
        verifier (compter (e, "voix-paralleles") == 0 && e.cout.erreurs == 0, "critique : regle debrayee" + montrer (s, e));
    }
    // Quinte puis douzieme par mouvement contraire (do3 sol3 -> sol2 re4) : consecutives, regle de la tradition
    // (Huron, regle 12) active dans le profil d'Open Music Theory seulement ; pas des paralleles.
    {
        auto d = demande (base, { "I", "V" }, 2);
        const std::vector<std::vector<int>> h { ligne (s, { "do3", "sol3" }), ligne (s, { "sol2", "re4" }) };
        const auto r = critiquer (base, d, h);
        verifier (compter (r, "voix-paralleles") == 0 && compter (r, "voix-consecutives") == 0, "critique : contraire, rien en ecriture libre" + montrer (s, r));
        auto o = demande (base, { "I", "V" }, 4, "ecriture-satb-omt");
        const auto x = critiquer (base, o, { ligne (s, { "do3", "sol3", "mi4", "do5" }), ligne (s, { "sol2", "re4", "si4", "re5" }) });
        verifier (compter (x, "voix-consecutives", Gravite::erreur) == 1, "critique OMT : quintes consecutives par mouvement contraire" + montrer (s, x));
    }
    // Croisement et unisson.
    {
        auto d = demande (base, { "I" });
        const auto r = critiquer (base, d, { ligne (s, { "do3", "mi4", "sol3", "do4" }) });
        verifier (compter (r, "voix-croisement", Gravite::erreur) == 2, "critique : croisement (mi4 au-dessus de sol3 et de do4)" + montrer (s, r));
        const auto u = critiquer (base, d, { ligne (s, { "do3", "sol3", "mi4", "mi4" }) });
        verifier (compter (u, "voix-unisson", Gravite::avertissement) == 1 && u.cout.avertissements == 1, "critique : unisson" + montrer (s, u));
    }
    // Octave directe, basse et soprano en mouvement semblable, aucune par degre conjoint.
    {
        auto d = demande (base, { "V", "I" });
        const auto r = critiquer (base, d, { ligne (s, { "sol2", "sol3", "si3", "re4" }), ligne (s, { "do3", "sol3", "mi4", "do5" }) });
        verifier (compter (r, "voix-directes", Gravite::avertissement) >= 1, "critique : octave directe" + montrer (s, r));
        // Le soprano par degre conjoint (si4 -> do5) : rien.
        const auto c = critiquer (base, d, { ligne (s, { "sol2", "sol3", "re4", "si4" }), ligne (s, { "do3", "sol3", "mi4", "do5" }) });
        verifier (compter (c, "voix-directes") == 0, "critique : directe permise si une voix va par degre" + montrer (s, c));
    }
    // Chevauchement : le tenor monte au-dessus de la note precedente de l'alto.
    {
        auto d = demande (base, { "I", "IV" });
        const auto r = critiquer (base, d, { ligne (s, { "do3", "sol3", "do4", "mi4" }), ligne (s, { "fa2", "do4", "fa4", "la4" }) });
        verifier (compter (r, "voix-chevauchement", Gravite::erreur) >= 1, "critique : chevauchement" + montrer (s, r));
    }
    // Basse, sons, note etrangere, espacement, note commune.
    {
        auto d = demande (base, { "I6" });
        const auto r = critiquer (base, d, { ligne (s, { "do3", "sol3", "mi4", "do5" }) });
        verifier (compter (r, "voix-basse") == 1, "critique : I6 demande mi a la basse" + montrer (s, r));
        auto e = demande (base, { "I" });
        const auto x = critiquer (base, e, { ligne (s, { "do3", "re3", "mi4", "do5" }) });
        verifier (compter (x, "voix-sons") == 2, "critique : sol manque, re etranger" + montrer (s, x));
        const auto y = critiquer (base, e, { ligne (s, { "do3", "sol3", "mi4", "sol5" }) });
        verifier (compter (y, "voix-espacement") == 1, "critique : plus d'une octave entre alto et soprano" + montrer (s, y));
        auto f = demande (base, { "I", "vi" });
        const auto z = critiquer (base, f, { ligne (s, { "do3", "sol3", "do4", "mi4" }), ligne (s, { "la2", "la3", "mi4", "la4" }) });
        verifier (compter (z, "voix-note-commune") == 2, "critique : do et mi gardes par aucune voix (D10) ; la basse en est dispensee" + montrer (s, z));
    }
    // Ecriture a quatre voix d'Open Music Theory : sensible doublee, septieme doublee, douzieme entre basse et tenor.
    {
        auto d = demande (base, { "V" }, 4, "ecriture-satb-omt");
        const auto r = critiquer (base, d, { ligne (s, { "sol2", "si3", "re4", "si4" }) });
        verifier (compter (r, "omt-doublure-sensible", Gravite::erreur) == 1, "critique OMT : sensible doublee" + montrer (s, r));
        auto l = demande (base, { "V" }, 4, "ecriture-libre");
        verifier (compter (critiquer (base, l, { ligne (s, { "sol2", "si3", "re4", "si4" }) }), "omt-doublure-sensible") == 0,
                  "critique : regle stylistique inactive hors de son profil");
        auto q = demande (base, { "V7" }, 4, "ecriture-satb-omt");
        const auto sept = critiquer (base, q, { ligne (s, { "sol2", "fa3", "si3", "fa4" }) });
        verifier (compter (sept, "omt-doublure-septieme") == 1 && compter (sept, "voix-sons") == 1, "critique OMT : septieme doublee, re absent" + montrer (s, sept));
        const auto large = critiquer (base, d, { ligne (s, { "sol2", "sol4", "si4", "re5" }) });
        verifier (compter (large, "omt-espacement") == 1, "critique OMT : plus d'une douzieme entre basse et tenor" + montrer (s, large));
    }
    // Demandes refusees.
    {
        auto d = demande (base, { "I" });
        d.ecriture.eteintes = { "voix-basse" };
        verifier (! critiquer (base, d, { ligne (s, { "do3", "sol3", "mi4", "do5" }) }), "critique : voix-basse ne se debraye pas");
        d.ecriture.eteintes = { "omt-doublure-sensible" };
        verifier (! critiquer (base, d, { ligne (s, { "do3", "sol3", "mi4", "do5" }) }), "critique : une regle stylistique ne se debraye pas");
        d.ecriture.eteintes.clear();
        d.ecriture.id = "inconnue";
        verifier (! critiquer (base, d, { ligne (s, { "do3", "sol3", "mi4", "do5" }) }), "critique : profil d'ecriture inconnu");
        auto e = demande (base, { "I" });
        verifier (! critiquer (base, e, { ligne (s, { "do3", "sol3", "mi4" }) }), "critique : trois hauteurs pour quatre voix");
        verifier (! critiquer (base, e, {}), "critique : une ligne par accord");
        verifier (! critiquer (base, e, { { 0, 2000000000, -2000000000, 5 } }), "critique : hauteurs extremes refusees");
    }
}

// Exactitude : sur de petits problemes, le plus court chemin egale le minimum trouve en essayant tout.
void exhaustif (const Base& base, const Systeme& s)
{
    const std::vector<std::vector<const char*>> progressions {
        { "I", "IV", "V" }, { "vi", "ii", "V7" }, { "I6", "ii65", "V" }, { "i", "iv", "V" }, { "V", "V", "IV" }, { "IV", "I", "I" } };
    int essais = 0;
    for (const auto& prog : progressions)
        for (bool boucle : { false, true })
            for (auto texture : { Texture::independantes, Texture::fusion })
            {
                auto d = demande (base, prog, 3, "ecriture-libre", texture, boucle);
                if (prog[0][0] == 'i')
                {
                    d.mode = "eolien";
                    d.accords = accords (base, "eolien", prog);
                    d.tonique = "la";
                }
                d.tessitures = { { 48, 67 } }; // do3 a sol4
                const auto r = realiser (base, d);
                verifier (r.operator bool(), "exhaustif : realisation" + montrer (s, r));
                if (! r)
                    continue;
                // Toutes les dispositions croissantes de chaque accord, filtrees comme les candidats.
                std::vector<std::vector<std::vector<int>>> couches;
                for (size_t k = 0; k < d.accords.size(); ++k)
                {
                    std::vector<std::vector<int>> c;
                    for (int a = 48; a <= 67; ++a)
                        for (int b = a; b <= 67; ++b)
                            for (int e = b; e <= 67; ++e)
                            {
                                DemandeVoix seul = d;
                                seul.accords = { d.accords[k] };
                                seul.boucle = false;
                                const auto v = critiquer (base, seul, { { a, b, e } });
                                if (compter (v, "voix-basse") == 0 && compter (v, "voix-sons") == 0)
                                    c.push_back ({ a, b, e });
                            }
                    couches.push_back (std::move (c));
                }
                Cout meilleur { 1 << 30, 0, 0, 0 };
                std::vector<size_t> i (couches.size(), 0);
                for (;;)
                {
                    std::vector<std::vector<int>> h;
                    bool tenuChange = false; // un accord tenu garde sa disposition
                    for (size_t k = 0; k < couches.size(); ++k)
                    {
                        h.push_back (couches[k][i[k]]);
                        tenuChange = tenuChange || (k > 0 && d.accords[k] == d.accords[k - 1] && h[k] != h[k - 1]);
                    }
                    if (tenuChange)
                    {
                        size_t k = couches.size();
                        while (k > 0 && ++i[k - 1] == couches[k - 1].size())
                            i[--k] = 0;
                        if (k == 0)
                            break;
                        continue;
                    }
                    const auto v = critiquer (base, d, h);
                    meilleur = std::min (meilleur, v.cout);
                    size_t k = couches.size();
                    while (k > 0 && ++i[k - 1] == couches[k - 1].size())
                        i[--k] = 0;
                    if (k == 0)
                        break;
                }
                verifier (r.cout == meilleur, "exhaustif : le chemin trouve est le minimum (" + std::to_string (r.cout.erreurs) + "/"
                                                  + std::to_string (r.cout.avertissements) + "/" + std::to_string (r.cout.deplacement) + "/"
                                                  + std::to_string (r.cout.registre) + " contre " + std::to_string (meilleur.erreurs) + "/"
                                                  + std::to_string (meilleur.avertissements) + "/" + std::to_string (meilleur.deplacement)
                                                  + "/" + std::to_string (meilleur.registre) + ")");
                ++essais;
            }
    verifier (essais == 24, "exhaustif : vingt-quatre problemes, dont huit avec un accord tenu");
}

// Notes imposees (etape Z de la chaine 5 ; regle voix-note-imposee).
void notesImposees (const Base& base, const Systeme& s)
{
    auto d = demande (base, { "I", "vi", "IV", "V" }, 4, "ecriture-libre", Texture::independantes, true);
    const auto libre = realiser (base, d);
    verifier (libre && libre.voix == 4, "note imposee : la realisation libre de reference" + montrer (s, libre));
    if (! libre)
        return;
    // Sans note imposee : la meme realisation (le champ vide ne change rien).
    d.imposees.clear();
    verifier (realiser (base, d).hauteurs == libre.hauteurs, "note imposee : liste vide, realisation identique");

    // Deplacer la voix du haut de l'accord 3 (IV : fa la do) vers un autre son de l'accord, une octave de choix : elle y est,
    // et la conduite se refait (le reste reste un chemin sans erreur).
    const int haut = libre.hauteurs[2][3];
    int cible = -1;
    for (int h = haut + 1; h <= haut + 8 && cible < 0; ++h)
        if (h % 12 == 5 || h % 12 == 9 || h % 12 == 0)
            cible = h;
    d.imposees = { { 2, 3, cible } };
    const auto r = realiser (base, d);
    verifier (r && r.hauteurs[2][3] == cible, "note imposee : la voix du haut de l'accord 3 porte la note" + montrer (s, r));
    verifier (r && r.cout.erreurs == 0, "note imposee : aucune erreur autour" + montrer (s, r));
    const auto c = critiquer (base, d, r.hauteurs);
    verifier (r && c.cout == r.cout, "note imposee : meme critique pour generer et analyser");
    verifier (realiser (base, d).hauteurs == r.hauteurs, "note imposee : meme demande, meme realisation");
    // Sans voix : une voix quelconque la porte.
    d.imposees = { { 2, -1, cible } };
    const auto rq = realiser (base, d);
    bool porte = false;
    for (int h : rq.hauteurs[2])
        porte = porte || h == cible;
    verifier (rq && porte, "note imposee : sans voix, l'accord la porte");

    // Refus, avec la regle et la raison.
    const auto refus = [&] (NoteImposee ni, const char* raison, const std::string& quoi)
    {
        d.imposees = { ni };
        const auto x = realiser (base, d);
        verifier (! x && x.erreur.find ("voix-note-imposee") != std::string::npos && x.erreur.find (raison) != std::string::npos,
                  "note imposee refusee : " + quoi + " (" + x.erreur + ")");
    };
    refus ({ 2, 3, 64 }, "pas un son de l'accord", "mi dans IV");
    refus ({ 2, 3, 120 }, "tessiture", "trop aigue");
    refus ({ 9, 3, 65 }, "pas d'accord", "accord hors de la demande");
    refus ({ 2, 7, 65 }, "pas de voix", "voix hors du nombre");
    refus ({ 2, 0, 69 }, "aucune disposition", "la (tierce) a la basse d'un IV en etat fondamental");

    // Accord tenu : la contrainte vaut pour sa couche, les deux cases ont la meme disposition.
    auto t = demande (base, { "I", "I", "V", "I" });
    const auto rt0 = realiser (base, t);
    t.imposees = { { 1, 3, rt0.hauteurs[1][3] + (rt0.hauteurs[1][3] % 12 == 7 ? 5 : (rt0.hauteurs[1][3] % 12 == 4 ? 3 : 4)) } };
    const auto rt = realiser (base, t);
    verifier (rt && rt.hauteurs[0] == rt.hauteurs[1] && rt.hauteurs[1][3] == t.imposees[0].hauteur, "note imposee : accord tenu" + montrer (s, rt));
}

void generation (const Base& base, const Systeme& s)
{
    // Une cadence a quatre voix, voix independantes : aucune erreur, cout = critique de la realisation.
    auto d = demande (base, { "I", "vi", "IV", "V", "I", "ii", "V7", "I" }, 0, "ecriture-libre", Texture::independantes, true);
    const auto r = realiser (base, d);
    verifier (r && r.voix == 4 && r.cout.erreurs == 0 && r.hauteurs.size() == 8, "generation : huit accords, quatre voix, aucune erreur" + montrer (s, r));
    const auto c = critiquer (base, d, r.hauteurs);
    verifier (c.cout == r.cout && c.verdicts.size() == r.verdicts.size(), "generation : le cout rendu est celui du critique");
    verifier (! r.remarques.empty() && r.remarques.front().find ("auto") != std::string::npos, "generation : le nombre de voix auto est explique");
    const auto r2 = realiser (base, d);
    verifier (r2.hauteurs == r.hauteurs, "generation : meme demande, meme realisation");
    // Les tessitures sont respectees.
    bool dedans = true;
    for (const auto& l : r.hauteurs)
        for (int h : l)
            dedans = dedans && h >= 41 && h <= 79;
    verifier (dedans, "generation : tout entre fa2 et sol5");

    // Profil d'ecriture a quatre voix : nombre impose, refus d'un autre.
    auto o = demande (base, { "I", "IV", "V7", "I" }, 0, "ecriture-satb-omt", Texture::independantes, true);
    const auto ro = realiser (base, o);
    verifier (ro && ro.voix == 4 && ro.cout.erreurs == 0, "generation OMT : quatre voix, aucune erreur" + montrer (s, ro));
    o.voix = 3;
    verifier (! realiser (base, o), "generation OMT : trois voix refusees");

    // Accord tenu : meme disposition.
    auto t = demande (base, { "I", "I", "V", "V", "I" });
    const auto rt = realiser (base, t);
    verifier (rt && rt.hauteurs[0] == rt.hauteurs[1] && rt.hauteurs[2] == rt.hauteurs[3], "generation : accord tenu, disposition gardee");

    // Trois voix pour un accord de septieme : la quinte manque, c'est dit.
    auto q = demande (base, { "V7", "I" }, 3);
    const auto rq = realiser (base, q);
    verifier (rq && rq.cout.erreurs == 0 && ! rq.remarques.empty(), "generation : V7 a trois voix, quinte omise et signalee" + montrer (s, rq));
    q.voix = 2;
    verifier (! realiser (base, q), "generation : deux voix pour un accord de quatre sons, refuse");

    // Texture fusion, accords en bloc : les paralleles sont des licences et ne coutent rien.
    auto f = demande (base, { "I", "ii", "iii", "IV" }, 0, "ecriture-libre", Texture::fusion);
    const auto rf = realiser (base, f);
    verifier (rf && rf.voix == 3 && rf.cout.erreurs == 0, "generation : fusion, trois voix" + montrer (s, rf));

    // Tessiture impossible, profil inconnu.
    auto i = demande (base, { "I" });
    i.tessitures = { { 60, 62 } };
    verifier (! realiser (base, i), "generation : tessiture trop etroite");
    i.tessitures = { { 60, 59 } };
    verifier (! realiser (base, i), "generation : tessiture renversee");
    auto u = demande (base, { "I" });
    u.ecriture.id = "aucune";
    verifier (! realiser (base, u), "generation : profil d'ecriture inconnu");

    // Garde de cout : trop de voix sur une tessiture large.
    auto g = demande (base, { "I", "IV" }, 12);
    g.tessitures = { { 24, 108 } };
    const auto rg = realiser (base, g);
    verifier (! rg && rg.erreur.find ("tessitures") != std::string::npos, "generation : demande trop couteuse refusee avec un message");

    // Une reference gardee : la cadence I IV V7 I a quatre voix d'Open Music Theory.
    std::ostringstream ref;
    for (const auto& l : ro.hauteurs)
        for (int h : l)
            ref << h << " ";
    verifier (ref.str() == "48 60 67 76 53 60 65 69 55 59 65 74 48 60 67 76 ",
              "generation : realisation de reference (si elle change, verifier pourquoi et l'ecouter) : " + ref.str());
}

// Oracle music21 : memes detections sur des quatuors tires au hasard (fichier ecrit par outils/donnees/oracle_music21.py).
void oracle (const std::filesystem::path& exemples, const Systeme& s)
{
    std::ifstream f (exemples / "oracle" / "music21-voix.json");
    verifier (f.good(), "oracle voix : fichier de reference");
    if (! f.good())
        return;
    std::stringstream tout;
    tout << f.rdbuf();
    const auto v = choc::json::parse (tout.str());
    const auto q = v["quatuors"];
    int ecarts = 0;
    const int n = static_cast<int> (q.size());
    for (int i = 0; i < n; ++i)
    {
        const auto e = q[static_cast<uint32_t> (i)];
        // [basAvant, basApres, hautAvant, hautApres, quintes, octaves ou unissons, quinte directe, octave ou unisson direct,
        //  chevauchement, croisement]
        const auto x = quatuor (s, static_cast<int> (e[0].getInt64()), static_cast<int> (e[1].getInt64()),
                                static_cast<int> (e[2].getInt64()), static_cast<int> (e[3].getInt64()));
        const bool attendu[6] = { e[4].getBool(), e[5].getBool(), e[6].getBool(), e[7].getBool(), e[8].getBool(), e[9].getBool() };
        const bool trouve[6] = { x.quintesParalleles || x.quintesContraires, x.octavesParalleles || x.unissonsParalleles || x.octavesContraires, x.quinteDirecte,
                                 x.octaveDirecte || x.unissonDirect, x.chevauchement, x.croisement };
        for (int k = 0; k < 6; ++k)
            if (attendu[k] != trouve[k])
            {
                if (ecarts < 5)
                    std::cout << "  ecart oracle voix, quatuor " << i << ", detection " << k << "\n";
                ++ecarts;
            }
    }
    verifier (n >= 1000 && ecarts == 0, "oracle voix : " + std::to_string (n) + " quatuors, " + std::to_string (ecarts) + " ecart(s) avec music21");
}

// Une regle stylistique qui nomme un profil d'ecriture absent fait refuser la base.
void profilInconnu (const std::filesystem::path& savoir)
{
    namespace fs = std::filesystem;
    const auto copie = fs::temp_directory_path() / "compost-voix-essai";
    std::error_code e;
    fs::remove_all (copie, e);
    fs::copy (savoir, copie, fs::copy_options::recursive, e);
    verifier (! e, "profil inconnu : copie de la base");
    if (e)
        return;
    std::ifstream in (copie / "regles" / "voix.json");
    std::stringstream texte;
    texte << in.rdbuf();
    in.close();
    auto t = texte.str();
    const auto i = t.find ("\"ecriture-satb-omt\"");
    verifier (i != std::string::npos, "profil inconnu : regle a modifier trouvee");
    if (i == std::string::npos)
        return;
    t.replace (i, 19, "\"ecriture-satb-xxx\"");
    std::ofstream (copie / "regles" / "voix.json") << t;
    const auto b = chargerBase (copie);
    bool dit = false;
    for (const auto& m : b.erreurs)
        dit = dit || m.find ("ecriture-satb-xxx") != std::string::npos;
    verifier (! b.valide() && dit, "profil inconnu : base refusee, le message nomme le profil");
    fs::remove_all (copie, e);
}
}

void essaisVoix (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    profilInconnu (savoir);
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "voix : la vraie base se charge");
    const auto* s = base.systeme ("12-tet");
    if (! base.valide() || s == nullptr)
        return;
    verifier (base.ecriture ("ecriture-libre") != nullptr && base.ecriture ("ecriture-satb-omt") != nullptr
                  && base.ecriture ("ecriture-satb-omt")->voix == 4 && base.ecriture ("ecriture-satb-omt")->tessitures.size() == 4
                  && base.ecriture ("ecriture-satb-omt")->tessitures[0] == Tessiture { 41, 62 },
              "voix : profils d'ecriture lus (basse d'Open Music Theory : fa2 a re4)");
    hauteurs (*s);
    critique (base, *s);
    exhaustif (base, *s);
    generation (base, *s);
    notesImposees (base, *s);
    oracle (exemples, *s);
}
