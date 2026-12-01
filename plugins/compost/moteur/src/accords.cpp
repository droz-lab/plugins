#include "compost/accords.h"

#include <algorithm>

namespace compost
{
namespace
{
bool commence (std::string_view t, std::string_view debut) { return t.substr (0, debut.size()) == debut; }

// Lit des alterations puis un chiffre romain au debut de t. Rend le nombre de caracteres lus, 0 si rien.
size_t lireRomain (const Systeme& s, std::string_view t, Degre& degre, bool& majuscule)
{
    size_t i = 0;
    int alt = 0;
    while (i < t.size() && (t[i] == 'b' || t[i] == '#'))
    {
        if ((t[i] == 'b' && alt > 0) || (t[i] == '#' && alt < 0))
            return 0;
        alt += t[i] == 'b' ? -1 : 1;
        ++i;
    }
    // Le chiffre le plus long gagne : "VII" avant "V".
    size_t meilleur = 0;
    for (int rang = 1; rang <= s.nominaux(); ++rang)
        for (bool maj : { true, false })
        {
            const auto r = chiffreRomain (rang, maj);
            if (r.size() > meilleur && commence (t.substr (i), r))
            {
                meilleur = r.size();
                degre = { rang - 1, alt };
                majuscule = maj;
            }
        }
    return meilleur == 0 ? 0 : i + meilleur;
}

Degre fondamentaleReelle (const Systeme& s, const Accord& a)
{
    return a.sur ? s.monter (a.sur->degre, a.fondamentale) : a.fondamentale;
}
}

Lu<Accord> lireAccordReference (const Systeme& s, std::string_view texte)
{
    const auto echec = [&] (const std::string& pourquoi) {
        return Lu<Accord> { std::nullopt, "\"" + std::string (texte) + "\" : " + pourquoi };
    };

    Accord a;
    bool majuscule = true;
    const size_t lus = lireRomain (s, texte, a.fondamentale, majuscule);
    if (lus == 0)
        return echec ("attendu des alterations (b ou #) puis un chiffre romain de I a "
                      + chiffreRomain (s.nominaux(), true) + ", tout en majuscules ou tout en minuscules");

    std::string suite (texte.substr (lus));
    for (const auto& [ecrit, compris] : s.alias)
        if (commence (suite, ecrit))
        {
            suite = compris + suite.substr (ecrit.size());
            break;
        }

    if (const auto barre = suite.find ('/'); barre != std::string::npos)
    {
        Cible c;
        const std::string_view cible = std::string_view (suite).substr (barre + 1);
        if (cible.empty() || lireRomain (s, cible, c.degre, c.majuscule) != cible.size())
            return echec ("apres la barre, attendu un degre seul (\"V7/ii\", \"V/bVII\")");
        a.sur = c;
        suite.erase (barre);
    }

    for (size_t q = 0; q < s.qualites.size(); ++q)
    {
        const auto& qualite = s.qualites[q];
        const auto* figures = s.figuresPour (qualite.sons);
        if (qualite.majuscule != majuscule || figures == nullptr)
            continue;
        for (size_t r = 0; r < figures->size(); ++r)
            if (suite == qualite.marque + (*figures)[r] + qualite.suffixe)
            {
                a.qualite = static_cast<int> (q);
                a.renversement = static_cast<int> (r);
                return { a, {} };
            }
    }
    return echec ("\"" + suite + "\" n'est pas une qualite connue pour un chiffre en "
                  + (majuscule ? "majuscules" : "minuscules"));
}

bool accordValide (const Systeme& s, const Accord& a)
{
    if (s.periode < 1 || s.naturels.empty() || a.qualite < 0 || a.qualite >= static_cast<int> (s.qualites.size()))
        return false;
    const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
    return a.renversement >= 0 && a.renversement < q.sons && s.figuresPour (q.sons) != nullptr
           && static_cast<int> (q.pas.size()) == q.sons - 1 && q.noms.size() == q.pas.size();
}

std::string ecrireAccordReference (const Systeme& s, const Accord& a)
{
    if (! accordValide (s, a))
        return {};
    const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
    const auto* figures = s.figuresPour (q.sons);
    std::string t = alterations (a.fondamentale.alteration) + chiffreRomain (a.fondamentale.nominal + 1, q.majuscule)
                    + q.marque + (*figures)[static_cast<size_t> (a.renversement)] + q.suffixe;
    if (a.sur)
        t += "/" + alterations (a.sur->degre.alteration) + chiffreRomain (a.sur->degre.nominal + 1, a.sur->majuscule);
    return t;
}

// ---------------------------------------------------------------------------------------------
// Chiffrage classique : lu dans un mode.
namespace
{
using Mode = std::vector<Degre>;

Mode gammeNaturelle (const Systeme& s)
{
    Mode m;
    for (int k = 0; k < s.nominaux(); ++k)
        m.push_back ({ k, 0 });
    return m;
}

bool dansLeMode (const Systeme& s, const Mode& mode, int classe)
{
    for (const auto& d : mode)
        if (s.classeRelative (d) == classe)
            return true;
    return false;
}

// Les degres du mode qui portent ce chiffre, dans l'ordre du mode.
Mode candidats (const Systeme& s, const Mode& mode, int nominal)
{
    Mode r;
    const int n = s.nominaux();
    for (const auto& d : mode)
        if (s.reduire (d).nominal == ((nominal % n) + n) % n)
            r.push_back (s.reduire (d));
    return r;
}

// Le degre que designe un chiffre dans le mode.
// - Le mode n'a pas ce chiffre (pentatonique) : le degre de la gamme des notes naturelles.
// - Sans alteration : le degre du mode. S'il y en a deux (b7 et 7), celui sur lequel l'accord
//   ecrit tient dans le mode ; a defaut, le plus bas.
// - Avec alteration : # monte depuis le plus bas, b descend depuis le plus haut.
Degre resoudre (const Systeme& s, const Mode& mode, int nominal, int alteration, const std::vector<int>& pasExplicites)
{
    const auto c = candidats (s, mode, nominal);
    if (c.empty())
        return { nominal, alteration };
    if (alteration > 0)
        return { nominal, c.front().alteration + alteration };
    if (alteration < 0)
        return { nominal, c.back().alteration + alteration };
    for (const auto& d : c)
    {
        bool tient = true;
        for (int p : pasExplicites)
            tient = tient && dansLeMode (s, mode, s.classe (s.pasRelatif (d) + p));
        if (tient)
            return d;
    }
    return c.front();
}

// Le texte du chiffre (alterations comprises) qui designe ce degre dans le mode.
std::string ecrireRacine (const Systeme& s, const Mode& mode, Degre racine, bool majuscule, const std::vector<int>& pasExplicites)
{
    racine = s.reduire (racine);
    const auto romain = chiffreRomain (racine.nominal + 1, majuscule);
    const auto c = candidats (s, mode, racine.nominal);
    if (c.empty())
        return alterations (racine.alteration) + romain;
    if (resoudre (s, mode, racine.nominal, 0, pasExplicites) == racine)
        return romain;
    const int monte = racine.alteration - c.front().alteration;
    const int descend = racine.alteration - c.back().alteration;
    return alterations (monte > 0 ? monte : descend) + romain;
}

// La qualite plus courte d'un son dont celle-ci est le prolongement (la triade d'un accord de septieme). -1 si aucune.
// Seules les qualites empilees par le saut du systeme se prolongent : une qualite "propre" (sus4, quinte a vide)
// ne prolonge rien et n'est prolongee par rien.
int base (const Systeme& s, int qualite)
{
    const auto& q = s.qualites[static_cast<size_t> (qualite)];
    if (q.propre)
        return -1;
    for (size_t k = 0; k < s.qualites.size(); ++k)
    {
        const auto& t = s.qualites[k];
        if (! t.propre && t.sons == q.sons - 1 && t.majuscule == q.majuscule && std::equal (t.pas.begin(), t.pas.end(), q.pas.begin()))
            return static_cast<int> (k);
    }
    return -1;
}

// Une qualite s'ecrit par sa seule marque si elle est fixe, propre, ou si elle ne prolonge rien (les triades).
bool directe (const Systeme& s, int qualite)
{
    const auto& q = s.qualites[static_cast<size_t> (qualite)];
    return q.fixe || q.propre || base (s, qualite) < 0;
}

// Parmi les qualites empilees seulement.
int trouverQualite (const Systeme& s, int sons, bool majuscule, const std::vector<int>& pas)
{
    for (size_t k = 0; k < s.qualites.size(); ++k)
        if (! s.qualites[k].propre && s.qualites[k].sons == sons && s.qualites[k].majuscule == majuscule && s.qualites[k].pas == pas)
            return static_cast<int> (k);
    return -1;
}

// Le son du haut d'un accord qui prolonge "triade" sur "racine" : les pas que le mode propose, dans son ordre.
std::vector<int> pasDuHaut (const Systeme& s, const Mode& mode, Degre racine, int sons)
{
    std::vector<int> r;
    for (const auto& d : candidats (s, mode, racine.nominal + s.saut * (sons - 1)))
        r.push_back (s.classe (s.pasRelatif (d) - s.pasRelatif (racine)));
    return r;
}

// Sans le mode : le pas du meme chiffre dans la gamme des notes naturelles, compte depuis son premier nom.
int pasDuHautNaturel (const Systeme& s, int sons) { return s.classe (s.pasRelatif ({ s.saut * (sons - 1), 0 })); }

// La qualite que le mode donne a "triade + son du haut" sur cette racine. -1 si le mode n'en donne aucune de connue.
int prolonger (const Systeme& s, const Mode& mode, Degre racine, int triade)
{
    const auto& t = s.qualites[static_cast<size_t> (triade)];
    for (int p : pasDuHaut (s, mode, racine, t.sons + 1))
    {
        auto pas = t.pas;
        pas.push_back (p);
        if (const int q = trouverQualite (s, t.sons + 1, t.majuscule, pas); q >= 0)
            return q;
    }
    return -1;
}

std::string chiffreDuHaut (const Systeme& s, int sons) { return std::to_string (s.saut * (sons - 1) + 1); }

// La triade simple d'une casse (marque vide) : sert a savoir sur quel degre tient le degre vise d'un accord applique.
std::vector<int> triadeSimple (const Systeme& s, bool majuscule)
{
    for (size_t k = 0; k < s.qualites.size(); ++k)
        if (! s.qualites[k].propre && s.qualites[k].majuscule == majuscule && s.qualites[k].marque.empty()
            && base (s, static_cast<int> (k)) < 0)
            return s.qualites[k].pas;
    return {};
}

// La qualite de "triade + son du haut" : le son vient du mode, ou du crochet qui l'altere ("[b7]").
Lu<int> lireProlongement (const Systeme& s, const Mode& mode, Degre racine, int triade, const std::string& crochet)
{
    const auto& t = s.qualites[static_cast<size_t> (triade)];
    const int sons = t.sons + 1;
    const auto chiffre = chiffreDuHaut (s, sons);
    if (crochet.empty())
    {
        const int trouvee = prolonger (s, mode, racine, triade);
        if (trouvee < 0)
            return { std::nullopt, "le mode ne donne pas de " + chiffre + " connu sur ce degre : l'ecrire entre crochets, [" + chiffre
                                       + "] ou [b" + chiffre + "]" };
        return { trouvee, {} };
    }
    int alt = 0;
    size_t i = 0;
    while (i < crochet.size() && (crochet[i] == 'b' || crochet[i] == '#'))
    {
        if ((crochet[i] == 'b' && alt > 0) || (crochet[i] == '#' && alt < 0))
            return { std::nullopt, "crochet illisible" };
        alt += crochet[i] == 'b' ? -1 : 1;
        ++i;
    }
    if (crochet.substr (i) != chiffre)
        return { std::nullopt, "entre crochets, attendu des alterations puis " + chiffre };
    const auto haut = pasDuHaut (s, mode, racine, sons);
    auto pas = t.pas;
    // Ramene dans la periode : sur un degre altere, le son du mode peut tomber sur la fondamentale par enharmonie.
    pas.push_back (s.classe ((haut.empty() ? pasDuHautNaturel (s, sons) : haut.front()) + alt));
    const int trouvee = trouverQualite (s, sons, t.majuscule, pas);
    if (trouvee < 0)
        return { std::nullopt, "aucune qualite connue avec ce son altere" };
    return { trouvee, {} };
}

Lu<Accord> lireClassique (const Systeme& s, const Mode& mode, std::string_view texte, bool cibleAdmise)
{
    const auto echec = [&] (const std::string& pourquoi) {
        return Lu<Accord> { std::nullopt, "\"" + std::string (texte) + "\" : " + pourquoi };
    };
    Degre ecrit;
    bool majuscule = true;
    const size_t lus = lireRomain (s, texte, ecrit, majuscule);
    if (lus == 0)
        return echec ("attendu des alterations (b ou #) puis un chiffre romain de I a "
                      + chiffreRomain (s.nominaux(), true) + ", tout en majuscules ou tout en minuscules");

    std::string suite (texte.substr (lus));
    for (const auto& [de, vers] : s.alias)
        if (commence (suite, de))
        {
            suite = vers + suite.substr (de.size());
            break;
        }

    // Accord applique : ce qui precede la barre se lit dans la gamme naturelle du degre vise.
    if (const auto barre = suite.find ('/'); barre != std::string::npos)
    {
        if (! cibleAdmise)
            return echec ("un seul degre apres la barre");
        Cible c;
        Degre vise;
        const std::string_view cible = std::string_view (suite).substr (barre + 1);
        if (cible.empty() || lireRomain (s, cible, vise, c.majuscule) != cible.size())
            return echec ("apres la barre, attendu un degre seul (\"V7/ii\", \"V/VII\")");
        c.degre = s.reduire (resoudre (s, mode, vise.nominal, vise.alteration, triadeSimple (s, c.majuscule)));
        auto avant = lireClassique (s, gammeNaturelle (s), std::string (texte.substr (0, lus)) + suite.substr (0, barre), false);
        if (! avant)
            return echec (avant.erreur);
        avant.valeur->sur = c;
        return avant;
    }

    std::string crochet;
    if (const auto ouvre = suite.find ('['); ouvre != std::string::npos)
    {
        if (suite.back() != ']')
            return echec ("crochet non ferme");
        crochet = suite.substr (ouvre + 1, suite.size() - ouvre - 2);
        suite.erase (ouvre);
        if (crochet.empty())
            return echec ("crochet vide");
    }

    // 1. Une qualite qui s'ecrit par sa seule marque : triades, et accords fixes (ø7, °7).
    if (crochet.empty())
        for (size_t q = 0; q < s.qualites.size(); ++q)
        {
            const auto& qualite = s.qualites[q];
            const auto* figures = s.figuresPour (qualite.sons);
            if (qualite.majuscule != majuscule || figures == nullptr || ! directe (s, static_cast<int> (q)))
                continue;
            for (size_t r = 0; r < figures->size(); ++r)
                if (suite == qualite.marque + (*figures)[r] + qualite.suffixe)
                    return { Accord { s.reduire (resoudre (s, mode, ecrit.nominal, ecrit.alteration, qualite.pas)),
                                      static_cast<int> (q), static_cast<int> (r), std::nullopt }, {} };
            // L'ecriture classique de l'etat fondamental : "V54" pour "Vsus4".
            if (! qualite.classique.empty() && suite == qualite.classique)
                return { Accord { s.reduire (resoudre (s, mode, ecrit.nominal, ecrit.alteration, qualite.pas)),
                                  static_cast<int> (q), 0, std::nullopt }, {} };
        }

    // 2. Une triade prolongee d'un son que le mode donne : "7", "65"...
    for (size_t t = 0; t < s.qualites.size(); ++t)
    {
        const auto& triade = s.qualites[t];
        const auto* figures = s.figuresPour (triade.sons + 1);
        if (triade.majuscule != majuscule || figures == nullptr || ! directe (s, static_cast<int> (t)) || triade.fixe || triade.propre)
            continue;
        // "°7" designe deja un accord fixe : la meme marque ne peut pas aussi vouloir dire "triade + septieme du mode".
        bool prise = false;
        for (const auto& q : s.qualites)
            prise = prise || (q.fixe && q.sons == triade.sons + 1 && q.majuscule == majuscule && q.marque == triade.marque
                              && q.suffixe == triade.suffixe);
        if (prise)
            continue;
        for (size_t r = 0; r < figures->size(); ++r)
            if (suite == triade.marque + (*figures)[r])
            {
                const auto racine = s.reduire (resoudre (s, mode, ecrit.nominal, ecrit.alteration, triade.pas));
                const auto qualite = lireProlongement (s, mode, racine, static_cast<int> (t), crochet);
                if (! qualite)
                    return echec (qualite.erreur);
                return { Accord { racine, *qualite.valeur, static_cast<int> (r), std::nullopt }, {} };
            }
    }
    return echec ("\"" + suite + "\" n'est pas une qualite connue pour un chiffre en " + (majuscule ? "majuscules" : "minuscules"));
}

std::string ecrireClassique (const Systeme& s, const Mode& mode, Degre racine, int qualite, int renversement)
{
    const auto& q = s.qualites[static_cast<size_t> (qualite)];
    const auto& figure = (*s.figuresPour (q.sons))[static_cast<size_t> (renversement)];
    if (directe (s, qualite))
    {
        if (renversement == 0 && ! q.classique.empty())
            return ecrireRacine (s, mode, racine, q.majuscule, q.pas) + q.classique;
        return ecrireRacine (s, mode, racine, q.majuscule, q.pas) + q.marque + figure + q.suffixe;
    }

    const int triade = base (s, qualite);
    const auto& t = s.qualites[static_cast<size_t> (triade)];
    std::string texte = ecrireRacine (s, mode, racine, q.majuscule, t.pas) + t.marque + figure;
    if (prolonger (s, mode, s.reduire (racine), triade) != qualite)
    {
        const auto haut = pasDuHaut (s, mode, s.reduire (racine), q.sons);
        const int depart = haut.empty() ? pasDuHautNaturel (s, q.sons) : haut.front();
        // Le plus court chemin, vers le haut ou vers le bas, du son du mode au son voulu.
        const int ecart = s.classe (q.pas.back() - depart + s.periode / 2) - s.periode / 2;
        texte += "[" + alterations (ecart) + chiffreDuHaut (s, q.sons) + "]";
    }
    return texte;
}
}

Lu<Accord> lireAccord (const Systeme& s, const std::vector<Degre>& mode, std::string_view texte)
{
    if (s.periode < 1 || s.naturels.empty())
        return { std::nullopt, "systeme vide" };
    return lireClassique (s, mode, texte, true);
}

std::string ecrireAccord (const Systeme& s, const std::vector<Degre>& mode, const Accord& a)
{
    if (! accordValide (s, a))
        return {};
    if (! a.sur)
        return ecrireClassique (s, mode, a.fondamentale, a.qualite, a.renversement);
    return ecrireClassique (s, gammeNaturelle (s), a.fondamentale, a.qualite, a.renversement) + "/"
           + ecrireRacine (s, mode, a.sur->degre, a.sur->majuscule, triadeSimple (s, a.sur->majuscule));
}

Lu<std::vector<Accord>> lireAccords (const Systeme& s, const std::vector<Degre>& mode, std::string_view texte)
{
    if (s.periode < 1 || s.naturels.empty())
        return { std::nullopt, "systeme vide" };
    // Un retard : "V4-3", "v4-3/ii". On retire le retard, on lit la triade, et l'accord retarde prend sa basse.
    const auto barre = texte.find ('/');
    const std::string_view tete = texte.substr (0, barre);
    const std::string cible = barre == std::string_view::npos ? std::string() : std::string (texte.substr (barre));
    for (size_t q = 0; q < s.qualites.size(); ++q)
    {
        const auto& retard = s.qualites[q].retard;
        if (retard.empty() || tete.size() <= retard.size() || tete.substr (tete.size() - retard.size()) != retard)
            continue;
        const auto resolution = lireClassique (s, mode, std::string (tete.substr (0, tete.size() - retard.size())) + cible, true);
        if (! resolution)
            return { std::nullopt, resolution.erreur };
        const auto& triade = s.qualites[static_cast<size_t> (resolution.valeur->qualite)];
        if (triade.propre || triade.sons != s.qualites[q].sons || resolution.valeur->renversement != 0)
            return { std::nullopt, "\"" + retard + "\" suit le chiffre d'une triade a l'etat fondamental (\"V" + retard + "\")" };
        Accord retarde = *resolution.valeur;
        retarde.qualite = static_cast<int> (q);
        return { std::vector<Accord> { retarde, *resolution.valeur }, {} };
    }
    const auto seul = lireClassique (s, mode, texte, true);
    if (! seul)
        return { std::nullopt, seul.erreur };
    return { std::vector<Accord> { *seul.valeur }, {} };
}

std::string ecrireRetard (const Systeme& s, const std::vector<Degre>& mode, const Accord& retarde, const Accord& resolution)
{
    if (! accordValide (s, retarde) || ! accordValide (s, resolution))
        return {};
    const auto& q = s.qualites[static_cast<size_t> (retarde.qualite)];
    const auto& triade = s.qualites[static_cast<size_t> (resolution.qualite)];
    if (q.retard.empty() || triade.propre || triade.sons != q.sons || retarde.renversement != 0 || resolution.renversement != 0
        || retarde.sur != resolution.sur || s.reduire (retarde.fondamentale) != s.reduire (resolution.fondamentale))
        return {};
    auto texte = ecrireAccord (s, mode, resolution);
    const auto barre = texte.find ('/');
    texte.insert (barre == std::string::npos ? texte.size() : barre, q.retard);
    return texte;
}

std::vector<Degre> degresAccord (const Systeme& s, const Accord& a)
{
    if (! accordValide (s, a))
        return {};
    const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
    const auto f = fondamentaleReelle (s, a);
    std::vector<Degre> sons { s.reduire (f) };
    for (size_t k = 0; k < q.pas.size(); ++k)
        sons.push_back (s.reduire (s.relatif (f.nominal + q.noms[k], s.pasRelatif (f) + q.pas[k])));
    std::rotate (sons.begin(), sons.begin() + a.renversement, sons.end());
    return sons;
}

std::vector<int> classesAccord (const Systeme& s, const Accord& a)
{
    std::vector<int> r;
    for (const auto& d : degresAccord (s, a))
        r.push_back (s.classeRelative (d));
    return r;
}

std::vector<Degre> notesAccord (const Systeme& s, Degre tonique, const Accord& a)
{
    std::vector<Degre> r;
    for (const auto& d : degresAccord (s, a))
        r.push_back (s.note (tonique, d));
    return r;
}

bool accordDansGamme (const Systeme& s, const Gamme& g, const Accord& a)
{
    for (int c : classesAccord (s, a))
        if (! g.contient (c))
            return false;
    return true;
}

std::vector<Accord> accordsDuMode (const Systeme& s, const std::vector<Degre>& mode, int sons, std::vector<std::string>* refus)
{
    std::vector<Accord> accords;
    const int n = s.nominaux();
    const auto dire = [&] (const std::string& m) {
        if (refus != nullptr)
            refus->push_back (m);
    };

    if (sons < 2 || n < 1)
    {
        dire ("un accord a au moins deux sons");
        return accords;
    }

    for (const auto& racine : mode)
    {
        // Pour chaque son au-dessus de la fondamentale : les degres du mode qui portent le bon nom.
        std::vector<std::vector<int>> choix; // pas au-dessus de la fondamentale
        bool complet = true;
        for (int k = 1; k < sons && complet; ++k)
        {
            std::vector<int> candidats;
            const int nom = ((racine.nominal + s.saut * k) % n + n) % n;
            for (const auto& d : mode)
                if (s.reduire (d).nominal == nom)
                    candidats.push_back (s.classe (s.pasRelatif (d) - s.pasRelatif (racine)));
            if (candidats.empty())
            {
                dire ("degre " + s.ecrireDegre (racine) + " : le mode n'a pas de degre " + std::to_string (nom + 1)
                      + ", pas d'accord de " + std::to_string (sons) + " sons");
                complet = false;
            }
            choix.push_back (std::move (candidats));
        }
        if (! complet)
            continue;

        // Toutes les combinaisons, dans l'ordre des degres du mode.
        std::vector<size_t> rang (choix.size(), 0);
        for (;;)
        {
            std::vector<int> pas;
            for (size_t k = 0; k < choix.size(); ++k)
                pas.push_back (choix[k][rang[k]]);

            bool connu = false;
            for (size_t q = 0; q < s.qualites.size() && ! connu; ++q)
                if (! s.qualites[q].propre && s.qualites[q].sons == sons && s.qualites[q].pas == pas)
                {
                    accords.push_back ({ s.reduire (racine), static_cast<int> (q), 0, std::nullopt });
                    connu = true;
                }
            if (! connu)
            {
                std::string liste;
                for (int p : pas)
                    liste += (liste.empty() ? "" : ", ") + std::to_string (p);
                dire ("degre " + s.ecrireDegre (racine) + " : pas de qualite connue pour les pas " + liste);
            }

            size_t k = choix.size();
            while (k > 0 && ++rang[k - 1] == choix[k - 1].size())
                rang[--k] = 0;
            if (k == 0)
                break;
        }
    }
    return accords;
}
}
