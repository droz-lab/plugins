// Conduite des voix et critique minimale. Voir include/compost/voix.h et savoir/regles/voix.json.
#include "compost/voix.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

namespace compost
{
namespace
{
// Les regles que ce module sait verifier. Chacune doit exister dans la base, avec sa source et son test.
enum R : int
{
    rTessiture,
    rCroisement,
    rChevauchement,
    rUnisson,
    rEspacement,
    rNoteCommune,
    rParalleles,
    rConsecutives,
    rDirectes,
    rBasse,
    rSons,
    rOmtEspacement,
    rOmtSensible,
    rOmtSeptieme,
    nombreRegles
};

const char* const idsRegles[nombreRegles] = {
    "voix-tessiture", "voix-croisement", "voix-chevauchement", "voix-unisson", "voix-espacement", "voix-note-commune",
    "voix-paralleles", "voix-consecutives", "voix-directes", "voix-basse", "voix-sons",
    "omt-espacement", "omt-doublure-sensible", "omt-doublure-septieme",
};

// Gravite selon la texture (regle voix-gravites). Fusion : ce que Huron 2001 derive du but "voix
// independantes" (unissons, paralleles, directes) devient une licence.
Gravite gravite (int r, Texture t)
{
    switch (r)
    {
        case rUnisson:
        case rDirectes:
            return t == Texture::fusion ? Gravite::licence : Gravite::avertissement;
        case rParalleles:
            return t == Texture::fusion ? Gravite::licence : Gravite::erreur;
        case rNoteCommune:
            return Gravite::avertissement;
        default:
            return Gravite::erreur;
    }
}

// Cout range dans deux entiers : (erreurs, avertissements) puis (deplacement, registre), 32 bits chacun.
// L'addition garde l'ordre lexicographique tant qu'aucun champ ne deborde (bornes verifiees a la demande).
struct Paquet
{
    std::int64_t hi = 0, lo = 0;
    Paquet operator+ (const Paquet& p) const { return { hi + p.hi, lo + p.lo }; }
    Paquet& operator+= (const Paquet& p)
    {
        hi += p.hi;
        lo += p.lo;
        return *this;
    }
    bool operator< (const Paquet& p) const { return hi != p.hi ? hi < p.hi : lo < p.lo; }
    bool operator>= (const Paquet& p) const { return ! (*this < p); }
};
constexpr std::int64_t base32 = std::int64_t (1) << 32;
constexpr Paquet uneErreur { base32, 0 };
constexpr Paquet unAvertissement { 1, 0 };
constexpr Paquet infini { std::numeric_limits<std::int64_t>::max() / 4, 0 };
Paquet deplacement (int pas) { return { 0, static_cast<std::int64_t> (pas) * base32 }; }
Paquet registre (int ecart) { return { 0, ecart }; }

Cout deballer (Paquet p)
{
    Cout c;
    c.erreurs = static_cast<int> (p.hi / base32);
    c.avertissements = static_cast<int> (p.hi % base32);
    c.deplacement = static_cast<int> (p.lo / base32);
    c.registre = static_cast<int> (p.lo % base32);
    return c;
}

int modulo (int a, int n) { return ((a % n) + n) % n; }

struct InfoAccord
{
    std::vector<int> classes;   // classes absolues des sons, sans double
    int basse = 0;              // classe de la basse (renversement)
    int quinte = -1;            // classe de la quinte, si l'accord en a une (seul son qui peut manquer)
    int septieme = -1;          // classe de la septieme, si l'accord en a une
    int fondamentale = -1;      // classe de la fondamentale
};

struct Contexte
{
    const Systeme* s = nullptr;
    int n = 0;                      // nombre de voix
    std::vector<Tessiture> tessitures;
    bool tessitureCommune = true;   // une seule tessiture pour toutes les voix
    Texture texture = Texture::independantes;
    bool actif[nombreRegles] {};
    int periode = 12, quinteJuste = 7, seconde = 2;
    int sensible = -1;              // classe absolue du septieme degre naturel (en 12-tet : un demi-ton sous la tonique)
    std::vector<InfoAccord> infos;  // un par accord de la demande
    std::vector<int> manque;        // par accord : nombre de sons qui peuvent manquer (0 ou 1 : la quinte)
    bool basseLibre = false;        // basse jouee a part (DemandeVoix::basseLibre)

    // Le son qui peut manquer quand il manque une voix : la quinte ; en basse libre, aussi la fondamentale d'un accord
    // d'au moins quatre sons en etat fondamental (elle est dans la basse jouee).
    bool omissible (const InfoAccord& info, int cl) const
    {
        return cl == info.quinte
               || (basseLibre && cl == info.fondamentale && cl == info.basse && info.classes.size() >= 4);
    }
};

struct Sortie
{
    std::vector<Verdict>* liste = nullptr;
    int accord = 0;
    Paquet cout {};
    const Contexte* c = nullptr;

    void dire (int r, int voix, int autre, const char* texte)
    {
        const auto g = gravite (r, c->texture);
        if (g == Gravite::erreur)
            cout += uneErreur;
        else if (g == Gravite::avertissement)
            cout += unAvertissement;
        if (liste != nullptr)
            liste->push_back ({ idsRegles[r], g, accord, voix, autre, texte });
    }
};

// Regles d'un accord seul.
void critiquerAccord (const Contexte& c, int k, const int* h, Sortie& o)
{
    const auto& info = c.infos[static_cast<size_t> (k)];
    const int n = c.n;
    // Registre (regle voix-plus-court-chemin, dernier terme du cout) : ecart au milieu des tessitures, en demi-pas.
    if (c.tessitureCommune)
    {
        int somme = 0;
        for (int v = 0; v < n; ++v)
            somme += 2 * h[v];
        o.cout += registre (std::abs (somme - n * (c.tessitures[0].bas + c.tessitures[0].haut)));
    }
    else
        for (int v = 0; v < n; ++v)
            o.cout += registre (std::abs (2 * h[v] - c.tessitures[static_cast<size_t> (v)].bas - c.tessitures[static_cast<size_t> (v)].haut));
    if (c.actif[rTessiture])
        for (int v = 0; v < n; ++v)
            if (h[v] < c.tessitures[static_cast<size_t> (v)].bas || h[v] > c.tessitures[static_cast<size_t> (v)].haut)
                o.dire (rTessiture, v, -1, "hors de sa tessiture");
    if (c.actif[rCroisement])
        for (int v = 0; v < n; ++v)
            for (int w = v + 1; w < n; ++w)
                if (h[v] > h[w])
                    o.dire (rCroisement, v, w, "voix plus grave au-dessus d'une plus aigue");
    if (c.actif[rUnisson])
        for (int v = 0; v < n; ++v)
            for (int w = v + 1; w < n; ++w)
                if (h[v] == h[w])
                    o.dire (rUnisson, v, w, "deux voix sur la meme hauteur");

    // Basse et sons : la voix la plus grave porte la basse de l'accord ; tous les sons y sont.
    int grave = 0;
    for (int v = 1; v < n; ++v)
        if (h[v] < h[grave])
            grave = v;
    if (c.actif[rBasse] && modulo (h[grave], c.periode) != info.basse)
        o.dire (rBasse, grave, -1, "la voix la plus grave ne porte pas la basse de l'accord (renversement)");
    if (c.actif[rSons])
    {
        int absents = 0;
        bool quinteAbsente = false;
        for (int cl : info.classes)
        {
            bool la = false;
            for (int v = 0; v < n && ! la; ++v)
                la = modulo (h[v], c.periode) == cl;
            if (! la)
            {
                ++absents;
                quinteAbsente = quinteAbsente || c.omissible (info, cl);
            }
        }
        const int permis = c.manque[static_cast<size_t> (k)];
        if (absents > permis || (absents == 1 && permis == 1 && ! quinteAbsente))
            o.dire (rSons, -1, -1, "un son de l'accord manque");
        for (int v = 0; v < n; ++v)
            if (std::find (info.classes.begin(), info.classes.end(), modulo (h[v], c.periode)) == info.classes.end())
                o.dire (rSons, v, -1, "note etrangere a l'accord");
    }

    // Espacement : au plus une octave entre deux voix voisines au-dessus de la plus grave (Huron, regle 3) ;
    // au plus une douzieme entre les deux plus graves (Open Music Theory).
    for (int v = 0; v + 1 < n; ++v)
    {
        const int ecart = h[v + 1] - h[v];
        if (v > 0 && c.actif[rEspacement] && ecart > c.periode)
            o.dire (rEspacement, v, v + 1, "plus d'une octave entre deux voix superieures voisines");
        if (v == 0 && c.actif[rOmtEspacement] && ecart > c.periode + c.quinteJuste)
            o.dire (rOmtEspacement, v, v + 1, "plus d'une douzieme entre les deux voix les plus graves");
    }
    const auto doublure = [&] (int r, int cl, const char* texte) {
        if (! c.actif[r] || cl < 0)
            return;
        int fois = 0, premiere = -1, deuxieme = -1;
        for (int v = 0; v < n; ++v)
            if (modulo (h[v], c.periode) == cl)
            {
                ++fois;
                if (premiere < 0)
                    premiere = v;
                else if (deuxieme < 0)
                    deuxieme = v;
            }
        if (fois > 1)
            o.dire (r, premiere, deuxieme, texte);
    };
    if (std::find (info.classes.begin(), info.classes.end(), c.sensible) != info.classes.end())
        doublure (rOmtSensible, c.sensible, "sensible doublee");
    doublure (rOmtSeptieme, info.septieme, "septieme de l'accord doublee");
}

// Categorie d'un intervalle harmonique pour la fusion : 0 = unisson, 1 = octave (ou composee), 2 = quinte juste
// (ou composee), -1 = autre.
int categorie (const Contexte& c, int intervalle)
{
    const int d = std::abs (intervalle);
    if (d == 0)
        return 0;
    if (d % c.periode == 0)
        return 1;
    if (d % c.periode == c.quinteJuste)
        return 2;
    return -1;
}

Quatuor analyser (const Contexte& c, int basAvant, int basApres, int hautAvant, int hautApres)
{
    Quatuor q;
    q.croisement = hautAvant < basAvant || hautApres < basApres;
    q.chevauchement = hautApres < basAvant || basApres > hautAvant;
    const int db = basApres - basAvant, dh = hautApres - hautAvant;
    if (db == 0 || dh == 0)
        return q; // mouvement oblique ou pas de mouvement : ni parallele ni direct
    q.pasConjoint = std::abs (db) <= c.seconde || std::abs (dh) <= c.seconde;
    const int ca = categorie (c, hautAvant - basAvant), cb = categorie (c, hautApres - basApres);
    if (cb < 0)
        return q;
    if ((db > 0) == (dh > 0))
    {
        // Mouvement semblable : parallele si l'intervalle reste dans sa categorie, direct sinon.
        if (ca == cb)
            (cb == 0 ? q.unissonsParalleles : cb == 1 ? q.octavesParalleles : q.quintesParalleles) = true;
        else
            (cb == 0 ? q.unissonDirect : cb == 1 ? q.octaveDirecte : q.quinteDirecte) = true;
    }
    else
    {
        // Mouvement contraire : unisson et octave se confondent (meme classe de hauteur), comme dans music21.
        const auto fondu = [] (int x) { return x == 0 ? 1 : x; };
        if (ca >= 0 && fondu (ca) == fondu (cb))
            (cb == 2 ? q.quintesContraires : q.octavesContraires) = true;
    }
    return q;
}

// Regles entre deux accords : de a vers b, b etant l'accord de rang k.
void critiquerPassage (const Contexte& c, int k, const int* a, const int* b, Sortie& o)
{
    const int n = c.n;
    for (int v = 0; v < n; ++v)
        o.cout += deplacement (std::abs (b[v] - a[v]));

    const auto& apres = c.infos[static_cast<size_t> (k)];
    // Note commune (Huron D10) : chaque classe commune aux deux accords est gardee, a la meme hauteur, par une
    // voix qui la portait. La voix grave ne compte pas comme porteuse si elle doit prendre une autre basse.
    if (c.actif[rNoteCommune])
        for (int cl : c.infos[static_cast<size_t> (k == 0 ? c.infos.size() - 1 : static_cast<size_t> (k - 1))].classes)
        {
            if (std::find (apres.classes.begin(), apres.classes.end(), cl) == apres.classes.end())
                continue;
            int porteuse = -1;
            bool gardee = false;
            for (int v = 0; v < n; ++v)
            {
                if (modulo (a[v], c.periode) != cl || (v == 0 && ! c.basseLibre && cl != apres.basse))
                    continue;
                if (porteuse < 0)
                    porteuse = v;
                gardee = gardee || b[v] == a[v];
            }
            if (porteuse >= 0 && ! gardee)
                o.dire (rNoteCommune, porteuse, -1, "note commune aux deux accords, gardee par aucune voix");
        }

    for (int v = 0; v < n; ++v)
        for (int w = v + 1; w < n; ++w)
        {
            // v : voix grave, w : voix aigue (ordre de la demande).
            const auto q = analyser (c, a[v], b[v], a[w], b[w]);
            if (c.actif[rChevauchement] && q.chevauchement)
                o.dire (rChevauchement, v, w, "une voix depasse la note precedente de sa voisine");
            if (c.actif[rParalleles])
            {
                if (q.unissonsParalleles)
                    o.dire (rParalleles, v, w, "unissons paralleles");
                if (q.octavesParalleles)
                    o.dire (rParalleles, v, w, "octaves paralleles");
                if (q.quintesParalleles)
                    o.dire (rParalleles, v, w, "quintes paralleles");
            }
            if (c.actif[rConsecutives] && q.octavesContraires)
                o.dire (rConsecutives, v, w, "octaves ou unissons consecutifs par mouvement contraire");
            if (c.actif[rConsecutives] && q.quintesContraires)
                o.dire (rConsecutives, v, w, "quintes consecutives par mouvement contraire");
            if (c.actif[rDirectes] && ! q.pasConjoint)
            {
                if (q.unissonDirect)
                    o.dire (rDirectes, v, w, "unisson direct, aucune voix par degre conjoint");
                if (q.octaveDirecte)
                    o.dire (rDirectes, v, w, "octave directe, aucune voix par degre conjoint");
                if (q.quinteDirecte)
                    o.dire (rDirectes, v, w, "quinte directe, aucune voix par degre conjoint");
            }
        }
}

std::vector<Tessiture> etendre (const std::vector<Tessiture>& t, int n)
{
    if (t.size() == 1)
        return std::vector<Tessiture> (static_cast<size_t> (n), t.front());
    return t;
}

// Dispositions candidates d'un accord : hauteurs croissantes (egalite permise), voix v dans sa tessiture,
// basse dans la voix grave, chaque hauteur dans l'accord, tous les sons presents (la quinte peut manquer
// si le contexte le permet). Ordre : la plus grave voix par voix, basse d'abord.
void candidats (const Contexte& c, int k, std::vector<int>& sortie, size_t limite, bool& deborde)
{
    const auto& info = c.infos[static_cast<size_t> (k)];
    const int n = c.n;
    std::vector<int> h (static_cast<size_t> (n));
    const auto estDans = [&] (int x) {
        return std::find (info.classes.begin(), info.classes.end(), modulo (x, c.periode)) != info.classes.end();
    };
    const int permis = c.manque[static_cast<size_t> (k)];

    const auto complet = [&]() {
        int absents = 0;
        bool quinteAbsente = false;
        for (int cl : info.classes)
        {
            bool la = false;
            for (int v = 0; v < n && ! la; ++v)
                la = modulo (h[static_cast<size_t> (v)], c.periode) == cl;
            if (! la)
            {
                ++absents;
                quinteAbsente = quinteAbsente || c.omissible (info, cl);
            }
        }
        return absents == 0 || (absents == 1 && permis == 1 && quinteAbsente);
    };

    // Profondeur v : choisir h[v] >= h[v-1].
    std::vector<int> pile (static_cast<size_t> (n), 0);
    int v = 0;
    const auto debut = [&] (int voix) {
        const auto& t = c.tessitures[static_cast<size_t> (voix)];
        return voix == 0 ? t.bas : std::max (t.bas, h[static_cast<size_t> (voix - 1)]);
    };
    pile[0] = debut (0);
    for (;;)
    {
        const auto& t = c.tessitures[static_cast<size_t> (v)];
        int x = pile[static_cast<size_t> (v)];
        while (x <= t.haut && ! (v == 0 && ! c.basseLibre ? modulo (x, c.periode) == info.basse : estDans (x)))
            ++x;
        if (x > t.haut)
        {
            if (v == 0)
                return;
            --v;
            ++pile[static_cast<size_t> (v)];
            continue;
        }
        h[static_cast<size_t> (v)] = x;
        pile[static_cast<size_t> (v)] = x;
        if (v + 1 < n)
        {
            ++v;
            pile[static_cast<size_t> (v)] = debut (v);
            continue;
        }
        if (complet())
        {
            if (sortie.size() / static_cast<size_t> (n) >= limite)
            {
                deborde = true;
                return;
            }
            sortie.insert (sortie.end(), h.begin(), h.end());
        }
        ++pile[static_cast<size_t> (v)];
    }
}

// Limites de calcul (regle voix-plus-court-chemin) : au-dela, la demande est refusee avec un message.
constexpr size_t maxCandidats = 20000;     // par accord
constexpr double maxArcs = 8.0e6;          // passages evalues entre deux couches, en tout
constexpr double maxTravail = 1.5e8;      // passages x paires de voix (le critique d'un passage est en n x n)
constexpr double maxOperations = 4.0e8;    // recherche exacte en boucle : candidats du premier accord x arcs

struct Prepare
{
    Contexte c;
    std::string erreur;
    std::vector<std::string> remarques;
};

Prepare preparer (const Base& base, const DemandeVoix& d, bool pourGenerer)
{
    Prepare p;
    auto& c = p.c;
    const auto refuser = [&] (const std::string& champ, const std::string& message) {
        p.erreur = "champ \"" + champ + "\" : " + message;
        return p;
    };
    const auto* mode = base.mode (d.mode);
    if (mode == nullptr)
        return refuser ("mode", "\"" + d.mode + "\" : mode inconnu");
    const auto* s = base.systeme (mode->systeme);
    if (s == nullptr)
        return refuser ("mode", "systeme du mode introuvable");
    c.s = s;
    c.periode = s->periode;
    c.quinteJuste = s->pasRelatif (Degre { 2 * s->saut, 0 });
    c.seconde = s->pasRelatif (Degre { 1, 0 });
    const auto tonique = s->lireNote (d.tonique);
    if (! tonique)
        return refuser ("tonique", "\"" + d.tonique + "\" : note illisible");
    const int classeTonique = s->classeNote (*tonique);
    c.sensible = modulo (classeTonique + s->pasRelatif (Degre { s->nominaux() - 1, 0 }), c.periode);
    const auto* ecriture = base.ecriture (d.ecriture.id);
    if (ecriture == nullptr)
        return refuser ("ecriture", "\"" + d.ecriture.id + "\" : profil d'ecriture inconnu");
    if (ecriture->systeme != mode->systeme)
        return refuser ("ecriture", "le profil d'ecriture et le mode ne sont pas dans le meme systeme de hauteurs");
    if (d.accords.empty())
        return refuser ("accords", "vide : il faut au moins un accord");
    if (d.accords.size() > 256)
        return refuser ("accords", "plus de 256 accords");
    c.texture = d.ecriture.texture;

    // Regles actives.
    for (int r = 0; r < nombreRegles; ++r)
    {
        const auto* regle = base.trouver (idsRegles[r]);
        if (regle == nullptr)
            return refuser ("ecriture", std::string ("la regle \"") + idsRegles[r] + "\" manque dans la base");
        if (regle->famille == Famille::stylistique)
            c.actif[r] = std::find (regle->profils.begin(), regle->profils.end(), ecriture->id) != regle->profils.end();
        else
            c.actif[r] = true;
    }
    for (const auto& id : d.ecriture.eteintes)
    {
        int trouve = -1;
        for (int r = 0; r < nombreRegles; ++r)
            if (id == idsRegles[r])
                trouve = r;
        const auto* regle = base.trouver (id);
        if (trouve < 0 || regle == nullptr || regle->famille != Famille::perceptive)
            return refuser ("ecriture.eteintes", "\"" + id + "\" : seule une regle perceptive de la conduite des voix se debraye");
        c.actif[trouve] = false;
    }
    // Basse jouee a part (regle voix-basse-libre) : la voix grave n'a plus a porter la basse de l'accord.
    c.basseLibre = d.basseLibre;
    if (c.basseLibre)
        c.actif[rBasse] = false;

    // Les accords.
    int sonsMax = 0;
    for (size_t k = 0; k < d.accords.size(); ++k)
    {
        const auto& a = d.accords[k];
        if (! accordValide (*s, a))
            return refuser ("accords", "accord " + std::to_string (k + 1) + " invalide dans ce systeme");
        InfoAccord info;
        Accord racine = a;
        racine.renversement = 0;
        const auto& q = s->qualites[static_cast<size_t> (a.qualite)];
        const auto degres = degresAccord (*s, racine);
        for (size_t t = 0; t < degres.size(); ++t)
        {
            const int cl = modulo (classeTonique + s->classeRelative (degres[t]), c.periode);
            if (std::find (info.classes.begin(), info.classes.end(), cl) == info.classes.end())
                info.classes.push_back (cl);
            if (t == 0)
                info.fondamentale = cl;
            if (t >= 1 && q.noms[t - 1] == 2 * s->saut)
                info.quinte = cl;
            if (t >= 1 && q.noms[t - 1] == 3 * s->saut)
                info.septieme = cl;
        }
        info.basse = modulo (classeTonique + s->classeRelative (degresAccord (*s, a).front()), c.periode);
        sonsMax = std::max (sonsMax, static_cast<int> (info.classes.size()));
        c.infos.push_back (std::move (info));
    }

    // Nombre de voix (regle voix-nombre-auto).
    int n = d.voix;
    if (n < 0 || n > 16)
        return refuser ("voix", "attendu 0 (auto) ou de 1 a 16");
    if (ecriture->voix > 0)
    {
        if (n != 0 && n != ecriture->voix)
            return refuser ("voix", "le profil d'ecriture \"" + ecriture->id + "\" impose " + std::to_string (ecriture->voix) + " voix");
        if (n == 0)
            p.remarques.push_back ("voix : " + std::to_string (ecriture->voix) + ", imposees par le profil d'ecriture \"" + ecriture->id + "\"");
        n = ecriture->voix;
    }
    else if (n == 0)
    {
        if (c.texture == Texture::fusion)
        {
            n = sonsMax;
            p.remarques.push_back ("voix : " + std::to_string (n) + " (auto) : texture fusion, une voix par son de l'accord le plus riche");
        }
        else
        {
            n = std::max (4, sonsMax);
            p.remarques.push_back ("voix : " + std::to_string (n) + " (auto) : voix independantes, au moins quatre (le cas courant de la tradition, Huron 2001), et une par son de l'accord le plus riche");
        }
    }
    if (n < 2)
        return refuser ("voix", "au moins deux voix");
    c.n = n;

    // Sons qui peuvent manquer : la quinte, et seulement s'il n'y a pas assez de voix.
    for (size_t k = 0; k < c.infos.size(); ++k)
    {
        const int sons = static_cast<int> (c.infos[k].classes.size());
        if (sons <= n)
            c.manque.push_back (0);
        else if (sons == n + 1 && (c.infos[k].quinte >= 0 || c.omissible (c.infos[k], c.infos[k].fondamentale)))
        {
            c.manque.push_back (1);
            if (pourGenerer)
                p.remarques.push_back ("accord " + std::to_string (k + 1) + " : "
                                       + (c.infos[k].quinte >= 0 && c.omissible (c.infos[k], c.infos[k].fondamentale) ? "quinte ou fondamentale omise"
                                          : c.infos[k].quinte >= 0 ? "quinte omise" : "fondamentale omise (dans la basse jouee)")
                                       + ", " + std::to_string (n) + " voix pour " + std::to_string (sons) + " sons");
        }
        else
            return refuser ("voix", std::to_string (n) + " voix pour un accord de " + std::to_string (sons) + " sons (accord "
                                        + std::to_string (k + 1) + ") : seule la quinte peut manquer");
    }

    // Tessitures.
    const auto& t = d.tessitures.empty() ? ecriture->tessitures : d.tessitures;
    if (t.size() != 1 && static_cast<int> (t.size()) != n)
        return refuser ("tessitures", "une seule, ou une par voix (" + std::to_string (n) + ")");
    for (const auto& x : t)
        if (x.haut <= x.bas || x.bas < -2 * c.periode || x.haut > 12 * c.periode)
            return refuser ("tessitures", "bornes impossibles");
    c.tessitures = etendre (t, n);
    c.tessitureCommune = t.size() == 1;
    return p;
}

}

Quatuor quatuor (const Systeme& s, int basAvant, int basApres, int hautAvant, int hautApres)
{
    Contexte c;
    c.periode = s.periode;
    c.quinteJuste = s.pasRelatif (Degre { 2 * s.saut, 0 });
    c.seconde = s.pasRelatif (Degre { 1, 0 });
    return analyser (c, basAvant, basApres, hautAvant, hautApres);
}

const char* nomGravite (Gravite g)
{
    switch (g)
    {
        case Gravite::erreur: return "erreur";
        case Gravite::avertissement: return "avertissement";
        case Gravite::licence: return "licence";
    }
    return "";
}

namespace
{
void trier (std::vector<Verdict>& v)
{
    std::stable_sort (v.begin(), v.end(), [] (const Verdict& a, const Verdict& b) {
        if (a.accord != b.accord)
            return a.accord < b.accord;
        return a.voix < b.voix;
    });
}

// Critique complete d'une realisation : un accord a la fois, puis chaque passage (et le retour en boucle).
Paquet toutCritiquer (const Contexte& c, const std::vector<std::vector<int>>& h, bool boucle, std::vector<Verdict>* liste)
{
    Paquet total {};
    const int L = static_cast<int> (h.size());
    for (int k = 0; k < L; ++k)
    {
        Sortie o { liste, k, {}, &c };
        critiquerAccord (c, k, h[static_cast<size_t> (k)].data(), o);
        if (k > 0)
            critiquerPassage (c, k, h[static_cast<size_t> (k - 1)].data(), h[static_cast<size_t> (k)].data(), o);
        total += o.cout;
    }
    if (boucle && L > 1)
    {
        Sortie o { liste, 0, {}, &c };
        critiquerPassage (c, 0, h.back().data(), h.front().data(), o);
        total += o.cout;
    }
    return total;
}
}

Realisation critiquer (const Base& base, const DemandeVoix& d, const std::vector<std::vector<int>>& hauteurs)
{
    Realisation r;
    auto p = preparer (base, d, false);
    if (! p.erreur.empty())
    {
        r.erreur = p.erreur;
        r.verdicts.push_back ({ {}, Gravite::erreur, 0, -1, -1, p.erreur });
        return r;
    }
    if (hauteurs.size() != d.accords.size())
    {
        r.erreur = "champ \"hauteurs\" : une ligne par accord";
        r.verdicts.push_back ({ {}, Gravite::erreur, 0, -1, -1, r.erreur });
        return r;
    }
    for (const auto& ligne : hauteurs)
        if (static_cast<int> (ligne.size()) != p.c.n)
        {
            r.erreur = "champ \"hauteurs\" : " + std::to_string (p.c.n) + " hauteurs par accord";
            r.verdicts.push_back ({ {}, Gravite::erreur, 0, -1, -1, r.erreur });
            return r;
        }
    for (const auto& ligne : hauteurs)
        for (int h : ligne)
            if (h < -2 * p.c.periode || h > 12 * p.c.periode)
            {
                r.erreur = "champ \"hauteurs\" : hauteur " + std::to_string (h) + " hors de [" + std::to_string (-2 * p.c.periode)
                           + ", " + std::to_string (12 * p.c.periode) + "]";
                r.verdicts.push_back ({ {}, Gravite::erreur, 0, -1, -1, r.erreur });
                return r;
            }
    r.voix = p.c.n;
    r.hauteurs = hauteurs;
    r.cout = deballer (toutCritiquer (p.c, hauteurs, d.boucle, &r.verdicts));
    trier (r.verdicts);
    r.remarques = p.remarques;
    return r;
}

Realisation realiser (const Base& base, const DemandeVoix& d)
{
    Realisation r;
    auto p = preparer (base, d, true);
    if (! p.erreur.empty())
    {
        r.erreur = p.erreur;
        return r;
    }
    const auto& c = p.c;
    const int n = c.n;

    // Couches : un accord tenu (meme accord que le precedent) garde la disposition, il ne fait pas de couche.
    std::vector<int> couche (d.accords.size());   // accord -> couche
    std::vector<int> premierDe;                    // couche -> premier accord
    std::vector<int> taille;                       // couche -> nombre d'accords (tenus compris)
    for (size_t k = 0; k < d.accords.size(); ++k)
    {
        if (k > 0 && d.accords[k] == d.accords[k - 1])
        {
            couche[k] = couche[k - 1];
            ++taille.back();
        }
        else
        {
            couche[k] = static_cast<int> (premierDe.size());
            premierDe.push_back (static_cast<int> (k));
            taille.push_back (1);
        }
    }
    const int L = static_cast<int> (premierDe.size());
    // Bornes du cout range dans deux entiers : chaque base32 tient sur 31 bits avec 256 accords et 16 voix.
    std::vector<std::vector<int>> cand (static_cast<size_t> (L));
    for (int l = 0; l < L; ++l)
    {
        bool deborde = false;
        candidats (c, premierDe[static_cast<size_t> (l)], cand[static_cast<size_t> (l)], maxCandidats, deborde);
        if (deborde)
        {
            r.erreur = "champ \"tessitures\" : plus de " + std::to_string (maxCandidats) + " dispositions pour l'accord "
                       + std::to_string (premierDe[static_cast<size_t> (l)] + 1) + " : resserrer les tessitures ou reduire le nombre de voix";
            return r;
        }
        if (cand[static_cast<size_t> (l)].empty())
        {
            r.erreur = "champ \"tessitures\" : aucune disposition possible pour l'accord " + std::to_string (premierDe[static_cast<size_t> (l)] + 1)
                       + " (basse, sons et tessitures incompatibles)";
            return r;
        }
    }
    // Notes imposees (regle voix-note-imposee) : ne restent que les dispositions qui les portent. Un accord tenu partage
    // la disposition de sa couche : la contrainte vaut pour elle.
    for (const auto& ni : d.imposees)
    {
        const std::string quoi = "champ \"imposees\" : note " + ecrireHauteur (*c.s, ni.hauteur)
                                 + (ni.voix >= 0 ? " dans la voix " + std::to_string (ni.voix + 1) : std::string())
                                 + " imposee a l'accord " + std::to_string (ni.accord + 1) + " impossible (regle voix-note-imposee) : ";
        if (ni.accord < 0 || ni.accord >= static_cast<int> (d.accords.size()))
        {
            r.erreur = quoi + "pas d'accord a ce rang";
            return r;
        }
        if (ni.voix < -1 || ni.voix >= n)
        {
            r.erreur = quoi + "pas de voix a ce rang (" + std::to_string (n) + " voix)";
            return r;
        }
        const auto& info = c.infos[static_cast<size_t> (ni.accord)];
        if (std::find (info.classes.begin(), info.classes.end(), modulo (ni.hauteur, c.periode)) == info.classes.end())
        {
            r.erreur = quoi + "ce n'est pas un son de l'accord";
            return r;
        }
        if (ni.voix >= 0)
        {
            const auto& tv = c.tessitures[static_cast<size_t> (ni.voix)];
            if (ni.hauteur < tv.bas || ni.hauteur > tv.haut)
            {
                r.erreur = quoi + "hors de la tessiture de la voix (" + ecrireHauteur (*c.s, tv.bas) + " a " + ecrireHauteur (*c.s, tv.haut) + ")";
                return r;
            }
        }
        auto& liste = cand[static_cast<size_t> (couche[static_cast<size_t> (ni.accord)])];
        std::vector<int> gardes;
        for (size_t i = 0; i + static_cast<size_t> (n) <= liste.size(); i += static_cast<size_t> (n))
        {
            bool porte = false;
            for (int v = 0; v < n && ! porte; ++v)
                porte = (ni.voix < 0 || ni.voix == v) && liste[i + static_cast<size_t> (v)] == ni.hauteur;
            if (porte)
                gardes.insert (gardes.end(), liste.begin() + static_cast<std::ptrdiff_t> (i), liste.begin() + static_cast<std::ptrdiff_t> (i) + n);
        }
        if (gardes.empty())
        {
            r.erreur = quoi + "aucune disposition de l'accord ne la porte (basse de l'accord, voix sans croisement, sons presents, "
                              "tessitures, autres notes imposees)";
            return r;
        }
        liste = std::move (gardes);
    }
    const auto K = [&] (int l) { return static_cast<int> (cand[static_cast<size_t> (l)].size()) / n; };
    const auto H = [&] (int l, int i) { return cand[static_cast<size_t> (l)].data() + static_cast<size_t> (i) * static_cast<size_t> (n); };

    // Arcs : de la couche l vers la suivante (la derniere vers la premiere en boucle).
    const bool boucle = d.boucle;
    const int nArcs = boucle ? L : L - 1;
    double arcs = 0.0;
    for (int l = 0; l < nArcs; ++l)
        arcs += static_cast<double> (K (l)) * K ((l + 1) % L);
    if (arcs > maxArcs || arcs * (n * (n - 1) / 2 + n) > maxTravail)
    {
        r.erreur = "champ \"voix\" : trop de combinaisons a evaluer (" + std::to_string (static_cast<long long> (arcs))
                   + ") : resserrer les tessitures ou reduire le nombre de voix";
        return r;
    }
    const bool cyclique = boucle && L > 1;
    if (cyclique && static_cast<double> (K (0)) * arcs > maxOperations)
    {
        r.erreur = "champ \"boucle\" : recherche exacte en boucle trop longue (" + std::to_string (K (0)) + " dispositions du premier accord) : "
                   "resserrer les tessitures, reduire le nombre de voix, ou demander une progression sans boucle";
        return r;
    }

    // Cout d'un noeud (accord seul) et des arcs (passage + accord d'arrivee).
    std::vector<std::vector<Paquet>> noeud (static_cast<size_t> (L));
    for (int l = 0; l < L; ++l)
        for (int i = 0; i < K (l); ++i)
        {
            Sortie o { nullptr, premierDe[static_cast<size_t> (l)], {}, &c };
            critiquerAccord (c, premierDe[static_cast<size_t> (l)], H (l, i), o);
            // Un accord tenu repete sa disposition : ses verdicts et son registre comptent a chaque repetition.
            Paquet total {};
            for (int fois = 0; fois < taille[static_cast<size_t> (l)]; ++fois)
                total += o.cout;
            noeud[static_cast<size_t> (l)].push_back (total);
        }
    std::vector<std::vector<Paquet>> arc (static_cast<size_t> (nArcs));
    for (int l = 0; l < nArcs; ++l)
    {
        const int m = (l + 1) % L;
        auto& a = arc[static_cast<size_t> (l)];
        a.resize (static_cast<size_t> (K (l)) * static_cast<size_t> (K (m)));
        for (int i = 0; i < K (l); ++i)
            for (int j = 0; j < K (m); ++j)
            {
                Sortie o { nullptr, premierDe[static_cast<size_t> (m)], {}, &c };
                critiquerPassage (c, premierDe[static_cast<size_t> (m)], H (l, i), H (m, j), o);
                a[static_cast<size_t> (i) * static_cast<size_t> (K (m)) + static_cast<size_t> (j)] = o.cout + (m == 0 ? Paquet {} : noeud[static_cast<size_t> (m)][static_cast<size_t> (j)]);
            }
    }

    // Plus court chemin. En boucle : une recherche par disposition du premier accord, retour compris.
    std::vector<int> meilleur (static_cast<size_t> (L), 0);
    Paquet meilleurCout = infini;
    std::vector<std::vector<int>> pred (static_cast<size_t> (L));
    std::vector<Paquet> dist, suivant;
    const int departs = cyclique ? K (0) : 1;
    for (int s0 = 0; s0 < departs; ++s0)
    {
        dist.assign (static_cast<size_t> (K (0)), infini);
        if (cyclique)
            dist[static_cast<size_t> (s0)] = noeud[0][static_cast<size_t> (s0)];
        else
            for (int i = 0; i < K (0); ++i)
                dist[static_cast<size_t> (i)] = noeud[0][static_cast<size_t> (i)];
        for (int l = 0; l + 1 < L; ++l)
        {
            const int km = K (l + 1);
            suivant.assign (static_cast<size_t> (km), infini);
            auto& pr = pred[static_cast<size_t> (l + 1)];
            pr.assign (static_cast<size_t> (km), -1);
            const auto& a = arc[static_cast<size_t> (l)];
            for (int i = 0; i < K (l); ++i)
            {
                const Paquet di = dist[static_cast<size_t> (i)];
                if (di >= infini)
                    continue;
                const Paquet* ligne = a.data() + static_cast<size_t> (i) * static_cast<size_t> (km);
                for (int j = 0; j < km; ++j)
                {
                    const Paquet v = di + ligne[j];
                    if (v < suivant[static_cast<size_t> (j)])
                    {
                        suivant[static_cast<size_t> (j)] = v;
                        pr[static_cast<size_t> (j)] = i;
                    }
                }
            }
            dist.swap (suivant);
        }
        // Fin : meilleur dernier accord (avec le retour au depart en boucle).
        int fin = -1;
        Paquet total = infini;
        for (int i = 0; i < K (L - 1); ++i)
        {
            Paquet v = dist[static_cast<size_t> (i)];
            if (v >= infini)
                continue;
            if (boucle)
                v += L == 1 ? arc[0][static_cast<size_t> (i) * static_cast<size_t> (K (0)) + static_cast<size_t> (i)]
                            : arc[static_cast<size_t> (L - 1)][static_cast<size_t> (i) * static_cast<size_t> (K (0)) + static_cast<size_t> (s0)];
            if (v < total)
            {
                total = v;
                fin = i;
            }
        }
        if (fin >= 0 && total < meilleurCout)
        {
            meilleurCout = total;
            meilleur[static_cast<size_t> (L - 1)] = fin;
            for (int l = L - 1; l > 0; --l)
                meilleur[static_cast<size_t> (l - 1)] = pred[static_cast<size_t> (l)][static_cast<size_t> (meilleur[static_cast<size_t> (l)])];
        }
    }

    r.voix = n;
    for (size_t k = 0; k < d.accords.size(); ++k)
    {
        const int l = couche[k];
        const int* h = H (l, meilleur[static_cast<size_t> (l)]);
        r.hauteurs.emplace_back (h, h + n);
    }
    // Verdicts et cout sur la realisation complete, accords tenus compris.
    r.cout = deballer (toutCritiquer (c, r.hauteurs, boucle, &r.verdicts));
    trier (r.verdicts);
    r.remarques = std::move (p.remarques);
    return r;
}
}
