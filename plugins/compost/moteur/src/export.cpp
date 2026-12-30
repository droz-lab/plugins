// Exports d'une composition : MIDI, MusicXML, rapport (paliers/PALIER-1.md, module 11 ; regles export-*).
#include "compost/recette.h"
#include "compost/accordage.h"

#include "compost/batterie.h"
#include "compost/ternaire.h"
#include "compost/lignes.h"
#include "compost/bend.h"
#include "compost/messages.h"
#include "compost/motifs.h"
#include "compost/tension.h"
#include "compost/version.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <tuple>

namespace compost
{
namespace
{
constexpr int roleMessagesFx = 100; // etape CF : la piste FX porte la courbe des FX (pas un role des messages de l'etape AK)
// Etape AE : velocite d'un accord a la case "position" (en cases, fraction comprise) selon la courbe de tension.
int velociteCase (const Composition& c, int velocite, double position)
{
    if (c.tension.empty())
        return velocite;
    const auto k = static_cast<size_t> (std::clamp (static_cast<long> (std::floor (position + 1.0e-9)), 0L,
                                                    static_cast<long> (c.tension.size()) - 1));
    return nuancer (velocite, c.tension[k]);
}

// Resolution du fichier MIDI : ticks par noire. 480 se divise par 2, 3, 4, 5, 6, 8, 10, 12, 16.
constexpr int ticksNoire = 480;

void mot32 (std::vector<std::uint8_t>& o, std::uint32_t v)
{
    for (int k = 3; k >= 0; --k)
        o.push_back (static_cast<std::uint8_t> (v >> (8 * k)));
}
void mot16 (std::vector<std::uint8_t>& o, std::uint32_t v)
{
    o.push_back (static_cast<std::uint8_t> (v >> 8));
    o.push_back (static_cast<std::uint8_t> (v));
}

// Un evenement d'une piste. Ordre a la meme date : meta d'abord, puis fins de note, puis debuts de note
// (regle export-midi-ordre), puis hauteur et canal : le tri ne depend que des valeurs.
struct Evenement
{
    std::uint32_t tick = 0;
    int genre = 0; // 0 meta, 1 fin de note, 2 debut de note
    int note = 0;
    int canal = 0;
    std::vector<std::uint8_t> octets;
    auto cle() const { return std::tie (tick, genre, note, canal); }
};

std::vector<std::uint8_t> meta (std::uint8_t type, const std::vector<std::uint8_t>& donnees)
{
    std::vector<std::uint8_t> o { 0xFF, type };
    const auto l = quantiteVariable (static_cast<std::uint32_t> (donnees.size()));
    o.insert (o.end(), l.begin(), l.end());
    o.insert (o.end(), donnees.begin(), donnees.end());
    return o;
}

std::vector<std::uint8_t> texteMeta (std::uint8_t type, const std::string& t)
{
    return meta (type, std::vector<std::uint8_t> (t.begin(), t.end()));
}

// Une piste : evenements tries, temps delta, un octet de statut a chaque evenement (pas de "running
// status" : la norme le permet sans l'imposer), fin de piste obligatoire a la date "fin".
void ecrirePiste (std::vector<std::uint8_t>& o, std::vector<Evenement> ev, std::uint32_t fin)
{
    std::stable_sort (ev.begin(), ev.end(), [] (const Evenement& a, const Evenement& b) { return a.cle() < b.cle(); });
    std::vector<std::uint8_t> corps;
    std::uint32_t avant = 0;
    for (const auto& e : ev)
    {
        const auto d = quantiteVariable (e.tick - avant);
        corps.insert (corps.end(), d.begin(), d.end());
        corps.insert (corps.end(), e.octets.begin(), e.octets.end());
        avant = e.tick;
    }
    const auto d = quantiteVariable (fin - avant);
    corps.insert (corps.end(), d.begin(), d.end());
    for (std::uint8_t b : { std::uint8_t (0xFF), std::uint8_t (0x2F), std::uint8_t (0x00) })
        corps.push_back (b);
    for (std::uint8_t b : { 'M', 'T', 'r', 'k' })
        o.push_back (b);
    mot32 (o, static_cast<std::uint32_t> (corps.size()));
    o.insert (o.end(), corps.begin(), corps.end());
}

struct Note
{
    int hauteur = 0;
    std::uint32_t debut = 0, fin = 0;
    int velocite = -1; // -1 : celle de la recette
};

// Un accord tenu (meme accord que la case d'avant) a la meme disposition (voix.h) : ses notes se
// prolongent au lieu d'etre rejouees.
// Etape AF : les classes absolues (0 = do) de la gamme de la recette ; vide si le mode ou la tonique ne se lisent pas.
std::vector<int> gammeAbsolue (const Base& base, const Recette& r)
{
    const auto* mode = base.mode (r.mode);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || s->periode != 12 || mode->gamme.periode != 12)
        return {};
    const auto t = s->lireNote (r.tonique);
    if (! t)
        return {};
    std::vector<int> g;
    for (int x : mode->gamme.classes())
        g.push_back (((x + s->classeNote (*t)) % 12 + 12) % 12);
    return g;
}

bool tenu (const Composition& c, size_t k)
{
    return k > 0 && c.accords[k] == c.accords[k - 1] && c.realisation.hauteurs[k] == c.realisation.hauteurs[k - 1];
}

std::string echapper (const std::string& t)
{
    std::string o;
    for (size_t i = 0; i < t.size(); ++i)
    {
        const char ch = t[i];
        // U+FFFE et U+FFFF (EF BF BE, EF BF BF) ne sont pas des caracteres XML : retires.
        if (static_cast<unsigned char> (ch) == 0xEF && i + 2 < t.size() && static_cast<unsigned char> (t[i + 1]) == 0xBF
            && (static_cast<unsigned char> (t[i + 2]) == 0xBE || static_cast<unsigned char> (t[i + 2]) == 0xBF))
        {
            i += 2;
            continue;
        }
        switch (ch)
        {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '"': o += "&quot;"; break;
            case '\'': o += "&apos;"; break;
            default:
                if (static_cast<unsigned char> (ch) >= 0x20 || ch == '\n' || ch == '\t')
                    o += ch;
        }
    }
    return o;
}

int divEntiere (int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }

// Le nom d'une hauteur jouee dans un accord : celui que son degre lui donne dans l'accord (regle
// export-orthographe), et son octave, qui suit le nom (si#3 = do4). Faux si la hauteur n'est pas un son de l'accord.
bool nommer (const Systeme& s, const std::vector<Degre>& sons, int hauteur, Degre& nom, int& octave)
{
    for (const auto& son : sons)
        if (s.classeNote (son) == s.classe (hauteur))
        {
            nom = son;
            octave = divEntiere (hauteur - s.pasNote (son), s.periode) - 1;
            return true;
        }
    return false;
}

// Le systeme des partitions : sept noms en douze pas, notes naturelles de la gamme majeure (do re mi fa
// sol la si), et des noms anglais pour les lettres de MusicXML.
const std::vector<std::string>* lettres (const Systeme& s)
{
    if (s.periode != 12 || s.nominaux() != 7 || s.naturels != std::vector<int> { 0, 2, 4, 5, 7, 9, 11 })
        return nullptr;
    for (const auto& [langue, noms] : s.noms)
        if (langue == "en" && noms.size() == 7)
            return &noms;
    return nullptr;
}

// Quintes d'une note dans le cycle (do = 0, sol = 1, fa = -1), alterations comprises : celle de la
// gamme majeure qui part de cette note.
int quintes (Degre note)
{
    static constexpr std::array<int, 7> parNom { 0, 2, 4, -1, 1, 3, 5 }; // do re mi fa sol la si
    const int n = ((note.nominal % 7) + 7) % 7;
    return parNom[static_cast<size_t> (n)] + 7 * note.alteration;
}

// Alteration que l'armature donne a chaque nom (do = 0 ... si = 6).
std::array<int, 7> alterationsArmature (int q)
{
    static constexpr std::array<int, 7> dieses { 3, 0, 4, 1, 5, 2, 6 };  // fa do sol re la mi si
    static constexpr std::array<int, 7> bemols { 6, 2, 5, 1, 4, 0, 3 };  // si mi la re sol do fa
    std::array<int, 7> a {};
    for (int i = 0; i < std::abs (q); ++i)
        a[static_cast<size_t> (q > 0 ? dieses[static_cast<size_t> (i % 7)] : bemols[static_cast<size_t> (i % 7)])] += q > 0 ? 1 : -1;
    return a;
}
}

std::vector<std::uint8_t> quantiteVariable (std::uint32_t v)
{
    v &= 0x0FFFFFFFu;
    std::uint8_t tampon[4];
    int n = 0;
    do
    {
        tampon[n++] = static_cast<std::uint8_t> (v & 0x7Fu);
        v >>= 7;
    } while (v != 0);
    std::vector<std::uint8_t> o;
    while (n > 0)
    {
        --n;
        o.push_back (static_cast<std::uint8_t> (tampon[n] | (n > 0 ? 0x80u : 0u)));
    }
    return o;
}

bool armature (const Systeme& s, const Mode& m, Degre tonique, Armature& a)
{
    if (lettres (s) == nullptr || m.degres.empty())
        return false;
    // Mode diatonique : une rotation de la gamme majeure. L'armature est celle de cette gamme majeure.
    static const char* modes[7] = { "major", "dorian", "phrygian", "lydian", "mixolydian", "minor", "locrian" };
    if (m.degres.size() == 7)
        for (size_t t = 0; t < 7; ++t)
        {
            bool majeure = true;
            for (size_t j = 0; j < 7 && majeure; ++j)
            {
                const Degre e = s.ecart (m.degres[(t + j) % 7], m.degres[t]);
                majeure = e.nominal == static_cast<int> (j) && e.alteration == 0;
            }
            if (majeure)
            {
                // La tonique est le (7 - t)e degre de cette gamme majeure.
                const size_t rang = (7 - t) % 7;
                a.quintes = quintes (s.note (tonique, m.degres[t]));
                a.mode = modes[rang];
                a.modale = true;
                return true;
            }
        }
    // Sinon : l'armature du majeur ou du mineur de la tonique, selon sa tierce ; le reste en alterations.
    bool tierceMineure = false, tierceMajeure = false;
    for (const auto& d : m.degres)
    {
        tierceMineure = tierceMineure || (d.nominal == 2 && d.alteration == -1);
        tierceMajeure = tierceMajeure || (d.nominal == 2 && d.alteration == 0);
    }
    const bool mineur = tierceMineure && ! tierceMajeure;
    a.quintes = quintes (tonique) - (mineur ? 3 : 0);
    a.mode = mineur ? "minor" : (tierceMajeure ? "major" : "none");
    a.modale = false;
    return true;
}

std::optional<Degre> toniqueSimple (const Systeme& s, const Mode& m, int classe)
{
    std::optional<Degre> mieux;
    std::tuple<int, int, int> rangMieux {};
    for (int nominal = 0; nominal < s.nominaux(); ++nominal)
        for (int alteration = -2; alteration <= 2; ++alteration)
        {
            const Degre candidat { nominal, alteration };
            Armature a;
            if (s.classeNote (candidat) != s.classe (classe) || ! armature (s, m, candidat, a))
                continue;
            // Moins de quintes, puis moins d'alterations sur la tonique, puis les dieses (decision de Fx, 2026-12-02 :
            // fa# majeur, re# mineur).
            const std::tuple<int, int, int> rang { std::abs (a.quintes), std::abs (alteration), a.quintes < 0 ? 1 : 0 };
            if (! mieux || rang < rangMieux)
            {
                mieux = candidat;
                rangMieux = rang;
            }
        }
    return mieux;
}

std::vector<std::uint8_t> exporterMidi (const Base& base, const Composition& c)
{
    if (! c || c.accords.empty())
        return {};
    const Recette& r = c.recette;
    // Etape AL (regle batterie-mesures) : une noire de la grille de composition dure facteurMesure noires reelles (6/8 et
    // 12/8 : 1,5 ; 7/8 : 0,875 ; 1 ailleurs, l'export d'avant a l'octet). Toutes les dates passent par tpn.
    const double tpn = ticksNoire * facteurMesure (r);
    const std::uint32_t dureeAccord = static_cast<std::uint32_t> (std::llround (r.temps * tpn / r.accordsParMesure));
    const size_t n = c.accords.size();
    const std::uint32_t fin = dureeAccord * static_cast<std::uint32_t> (n);
    const int voix = c.realisation.voix;
    if (voix <= 0 || voix > 16 || fin > 0x0FFFFFFFu)
        return {};

    // Les notes de chaque piste. Avec une basse posee (section "roles"), les pistes d'accords ne gardent que les voix
    // au-dessus de la voix grave (regle export-roles) ; sans "roles", tout est comme avant, a l'octet.
    const bool roles = ! r.roles.aucun();
    const int premiere = premiereVoixAccords (c); // basse libre (voix elastiques) : toutes les voix sont d'accord
    if (voix - premiere <= 0)
        return {};
    // Sorties combinables (regle export-sorties) : en voix separees, une piste par voix d'accord, quelle que soit "pistes".
    const bool separees = roles && r.sorties == Sorties::voixSeparees;
    const bool parVoix = r.pistes == Pistes::voix || separees;
    const int pistes = parVoix ? voix - premiere : 1;
    std::vector<std::vector<Note>> notes (static_cast<size_t> (pistes));
    // Un motif autre que le plaque (regle motif-lecture) : les notes viennent de compost::rythmer, une piste a la fois,
    // avec la force de chaque frappe. Sans motif, le chemin d'avant, a l'octet.
    // Etape AH (regle accents-grille-commune) : harmonie.accents "batterie" : le motif des accents de la batterie.
    const auto compile = motifDesAccords (base, c);
    // Etape AH : les gabarits de la mesure de 4 temps ne valent qu'en 4/4.
    const Groove groove = std::abs (facteurMesure (r) - 1.0) > 1.0e-9 ? Groove::aucun : grooveSelonMesure (r.groove, static_cast<double> (r.temps));
    const bool avecMotif = ! compile.frappes.empty();
    // Etape AF (regle accords-ornements) : avec des ornements, les notes des accords passent par compost::orner. Sans
    // motif, le plaque (un accord repris tient, comme le chemin d'avant).
    const std::vector<int> gamme = gammeAbsolue (base, r);
    if (r.ornements.quantite > 0.0 && ! gamme.empty())
    {
        const double noiresParCase = static_cast<double> (r.temps) / r.accordsParMesure;
        MotifCompile plaqueCompile;
        plaqueCompile.frappes.push_back ({ 0.0, 1.0, voixToutes, forceAttaque });
        const MotifCompile& jeu = avecMotif ? compile : plaqueCompile;
        const bool avecPlaque = ! avecMotif || plaque (compile);
        auto hauteurs = c.realisation.hauteurs;
        int decalage = premiere;
        if (c.basseLibre)
        {
            for (auto& h : hauteurs)
                h.insert (h.begin(), h.empty() ? 0 : h.front() - 12);
            decalage = 1;
        }
        std::vector<AccordRythme> accords;
        for (size_t k = 0; k < n; ++k)
        {
            if (avecPlaque && ! accords.empty() && tenu (c, k))
            {
                accords.back().duree += noiresParCase;
                continue;
            }
            accords.push_back ({ &jeu, hauteurs[k], static_cast<double> (k) * noiresParCase, noiresParCase });
        }
        const auto masque = voixToutes & ~((1u << static_cast<unsigned> (decalage)) - 1u);
        ReglagesOrnements ro = r.ornements;
        ro.graine = r.graine;
        const auto ornes = orner (rythmerAccords (accords, false, masque), accords, gamme, ro);
        for (const auto& nr : ornes.notes)
        {
            const auto tick = [tpn] (double noires) { return static_cast<std::uint32_t> (std::llround (noires * tpn)); };
            const auto d = tick (nr.debut), f = tick (nr.fin);
            const int p = parVoix ? std::clamp (nr.voix - decalage, 0, pistes - 1) : 0;
            if (f > d)
                notes[static_cast<size_t> (p)].push_back ({ nr.hauteur, d, f, velociteCase (c, std::clamp (r.velocite * nr.force / forceAttaque, 1, 127),
                                                                                              nr.debut / noiresParCase) });
        }
    }
    else if (avecMotif && ! plaque (compile))
    {
        const double noiresParCase = static_cast<double> (r.temps) / r.accordsParMesure;
        // Basse libre (voix elastiques) : rythmer lit la voix 0 comme la basse du motif ; on lui donne une voix de basse
        // muette en tete, et les voix d'accord gardent le rythme des voix du haut.
        auto hauteurs = c.realisation.hauteurs;
        int decalage = premiere;
        if (c.basseLibre)
        {
            for (auto& h : hauteurs)
                h.insert (h.begin(), h.empty() ? 0 : h.front() - 12);
            decalage = 1;
        }
        for (int p = 0; p < pistes; ++p)
        {
            const auto masque = parVoix ? (1u << static_cast<unsigned> (p + decalage))
                                        : (voixToutes & ~((1u << static_cast<unsigned> (decalage)) - 1u));
            for (const auto& nr : rythmer (compile, hauteurs, noiresParCase, false, masque))
            {
                const auto tick = [tpn] (double noires) { return static_cast<std::uint32_t> (std::llround (noires * tpn)); };
                const auto d = tick (nr.debut), f = tick (nr.fin);
                if (f > d)
                    notes[static_cast<size_t> (p)].push_back ({ nr.hauteur, d, f, velociteCase (c, std::clamp (r.velocite * nr.force / forceAttaque, 1, 127),
                                                                                                   nr.debut / noiresParCase) });
            }
        }
    }
    else
    for (size_t k = 0; k < n; ++k)
    {
        const auto& h = c.realisation.hauteurs[k];
        const std::uint32_t debut = dureeAccord * static_cast<std::uint32_t> (k);
        for (int v = premiere; v < voix; ++v)
        {
            auto& liste = notes[static_cast<size_t> (parVoix ? v - premiere : 0)];
            const int hauteur = h[static_cast<size_t> (v)];
            if (! parVoix)
            {
                // Une seule piste : un unisson entre deux voix ne fait qu'une note.
                bool deja = false;
                for (int w = premiere; w < v; ++w)
                    deja = deja || h[static_cast<size_t> (w)] == hauteur;
                if (deja)
                    continue;
            }
            bool prolongee = false;
            if (tenu (c, k))
                for (auto& note : liste)
                    if (! prolongee && note.hauteur == hauteur && note.fin == debut)
                    {
                        note.fin = debut + dureeAccord;
                        prolongee = true;
                    }
            if (! prolongee)
                liste.push_back ({ hauteur, debut, debut + dureeAccord, c.tension.empty() ? -1 : velociteCase (c, r.velocite, static_cast<double> (k)) });
        }
    }

    // Etape AH (regle groove-gabarits) : les forces du groove, lues sur les dates droites (avant le ternaire).
    if (groove != Groove::aucun)
        for (auto& liste : notes)
            for (auto& note : liste)
            {
                const int v = note.velocite >= 0 ? note.velocite : r.velocite;
                note.velocite = std::clamp (static_cast<int> (std::lround (v * forceGroove (static_cast<double> (note.debut) / tpn, groove))), 1, 127);
            }
    // Etape AG : les accords en ternaire (dates en tics, ramenees en noires pour le calcul commun).
    if (r.ternaire)
        for (auto& liste : notes)
            for (auto& note : liste)
            {
                NoteRythmee x;
                x.debut = static_cast<double> (note.debut) / tpn;
                x.fin = static_cast<double> (note.fin) / tpn;
                std::vector<NoteRythmee> une { x };
                ternariser (une, 1.0);
                note.debut = static_cast<std::uint32_t> (std::llround (une[0].debut * tpn));
                note.fin = std::max (note.debut + 1, static_cast<std::uint32_t> (std::llround (une[0].fin * tpn)));
            }

    // Etape AH : les decalages du groove, apres le ternaire (seules les notes restees sur la grille des doubles croches).
    if (groove != Groove::aucun)
        for (auto& liste : notes)
            for (auto& note : liste)
            {
                NoteRythmee x;
                x.debut = static_cast<double> (note.debut) / tpn;
                x.fin = static_cast<double> (note.fin) / tpn;
                std::vector<NoteRythmee> une { x };
                grooverDates (une, groove);
                note.debut = static_cast<std::uint32_t> (std::llround (std::max (0.0, une[0].debut) * tpn));
                note.fin = std::min (fin, std::max (note.debut + 1, static_cast<std::uint32_t> (std::llround (une[0].fin * tpn))));
            }

    // Etape DB (regle fx-coupure) : les accords se taisent pendant les coupures, comme les lignes (compost::couperLigne) :
    // une note attaquee dans une coupure tombe, une note qui y deborde s'arrete a son debut. Sans coupure : rien.
    for (const auto& cp : c.coupuresFx)
    {
        const auto d = static_cast<std::uint32_t> (std::llround (cp.debut * tpn)), f = static_cast<std::uint32_t> (std::llround (cp.fin * tpn));
        if (f <= d)
            continue;
        const auto marge = std::min (d, static_cast<std::uint32_t> (std::llround (margeCoupureFx * tpn)));
        for (auto& liste : notes)
        {
            for (auto& note : liste)
                if (note.debut < d && note.fin > d)
                    note.fin = d;
            liste.erase (std::remove_if (liste.begin(), liste.end(), [d, f, marge] (const Note& x) { return x.debut >= d - marge && x.debut < f; }), liste.end());
        }
    }

    std::vector<std::uint8_t> o;
    for (std::uint8_t b : { 'M', 'T', 'h', 'd' })
        o.push_back (b);
    mot32 (o, 6);
    mot16 (o, 1);                                       // format 1
    const int pistesRoles = (r.roles.basse ? 1 : 0) + (r.roles.arpege ? 1 : 0) + (r.roles.melodie ? 1 : 0)
                            + (r.roles.nappe ? (separees ? r.roles.reglagesNappe.voix : 1) : 0) // etape AN : une piste par voix en sorties separees
                            + (r.roles.contrechant ? 1 : 0);                                     // etape AO
    const bool unCanal = roles && r.sorties == Sorties::unCanal;
    const int pisteBatterie = r.roles.batterie ? 1 : 0; // regle batterie-export : une piste a part, canal 10, dans tous les cas
    const int pisteFx = r.roles.fx ? 1 : 0;             // etape CF : une piste a part, canal 8, dans tous les cas
    mot16 (o, static_cast<std::uint32_t> (1 + (unCanal ? 1 : pistes + pistesRoles) + pisteBatterie + pisteFx)); // carte de tempo + pistes de notes
    mot16 (o, ticksNoire);

    // Piste 1 : la carte de tempo. Nom de la sequence, mesure, tempo, a la date 0.
    std::vector<Evenement> tempo;
    tempo.push_back ({ 0, 0, 0, 0, texteMeta (0x03, r.titre) });
    const int den = denominateurMesure (r); // etape AL : 2 = noire, 3 = croche (puissance de deux)
    tempo.push_back ({ 0, 0, 1, 0, meta (0x58, { static_cast<std::uint8_t> (numerateurMesure (r)), static_cast<std::uint8_t> (den == 8 ? 3 : 2),
                                                 static_cast<std::uint8_t> (den == 8 && numerateurMesure (r) % 3 == 0 ? 36 : 24), 8 }) });
    const auto us = static_cast<std::uint32_t> (60000000 / r.tempo); // tempo entier de 20 a 400 : exact a la microseconde pres
    tempo.push_back ({ 0, 0, 2, 0, meta (0x51, { static_cast<std::uint8_t> (us >> 16), static_cast<std::uint8_t> (us >> 8),
                                                 static_cast<std::uint8_t> (us) }) });
    // Etape BH (regle accordage-micro) : un accordage autre que le tempere accorde chaque touche (MTS, deux messages
    // systeme exclusif de 64 touches) a la date 0, apres le tempo. Sans accordage : rien, l'export d'avant a l'octet.
    {
        int rang = 3;
        for (const auto& m : messagesMts (ecartsDeRecette (base, r)))
        {
            std::vector<std::uint8_t> ev { 0xF0 };
            const auto l = quantiteVariable (static_cast<std::uint32_t> (m.size() - 1)); // F7 compris, F0 non
            ev.insert (ev.end(), l.begin(), l.end());
            ev.insert (ev.end(), m.begin() + 1, m.end());
            tempo.push_back ({ 0, 0, rang++, 0, ev });
        }
    }
    ecrirePiste (o, tempo, fin);

    // Une piste de notes. Sans "roles" : canal 1 partout (en format 1, les pistes separent deja les voix ; le canal 10
    // est la batterie en General MIDI). Avec "roles" : la table role vers canal, basse 1, accords 2, arpege 3,
    // melodie 4 (regle export-roles).
    // Etape AK (regles messages-*) : les messages de controle de chaque role ton, sur la piste du role. "role" : 0 basse,
    // 1 accords, 2 arpege, 3 melodie ; -1 : aucun. A la meme date, un message passe apres les meta et avant les notes.
    std::vector<double> kicksMessages;
    bool kicksLus = false;
    const auto messagesDe = [&] (int role, std::uint8_t canal, std::vector<Evenement>& ev)
    {
        if (role < 0 || role > 3)
            return;
        const auto& rm = r.messages[static_cast<size_t> (role)];
        if (! rm.actif())
            return;
        if (! kicksLus && r.roles.batterie)
        {
            // Les kicks tels que l'export les joue (ternaire et groove compris).
            LigneRole k;
            auto notesBatterie = c.batterie.notes;
            grooverForces (notesBatterie, groove);
            ternariser (notesBatterie, swingDesRoles (base, r).batterie);
            grooverDates (notesBatterie, groove);
            k.notes = notesBatterie;
            kicksMessages = datesDesKicks (k, static_cast<double> (fin) / tpn);
        }
        kicksLus = true;
        ContexteMessages cm;
        cm.cycle = static_cast<double> (fin) / tpn;
        cm.noiresParCase = static_cast<double> (r.temps) / r.accordsParMesure;
        cm.mesure = static_cast<double> (r.temps);
        cm.cases = static_cast<int> (n);
        cm.tension = c.tension.size() == n ? c.tension.data() : nullptr;
        cm.casesParPhrase = casesParPhrase (static_cast<int> (n), r.phrase);
        cm.kicks = kicksMessages.empty() ? nullptr : kicksMessages.data();
        cm.nbKicks = static_cast<int> (kicksMessages.size());
        if (std::abs (facteurMesure (r) - 1.0) > 1.0e-9) // etape AL : la grille d'un 32e de noire reelle
            cm.pas = pasMessages / facteurMesure (r);
        for (const auto& m : messagesDuCycle (rm, cm))
        {
            const auto tick = static_cast<std::uint32_t> (std::llround (m.date * tpn));
            if (tick < fin)
                ev.push_back ({ tick, 1, -1, canal, { static_cast<std::uint8_t> (0xB0 | canal), static_cast<std::uint8_t> (rm.numero),
                                                      static_cast<std::uint8_t> (m.valeur) } });
        }
    };
    // Etape AM (regle melodie-bend) : la molette de la melodie, sur sa piste, d'apres ses notes telles que l'export les
    // joue (swing et groove compris). Au depart, le RPN 0 annonce l'etendue au synthe. A la meme date, la molette passe
    // apres les fins de notes et avant les attaques (la note attaque deja tournee).
    const auto& rb = r.roles.reglagesMelodie.bend;
    const auto bendDe = [&] (std::uint8_t canal, const std::vector<Note>& liste, std::vector<Evenement>& ev)
    {
        if (! r.roles.melodie || ! rb.actif)
            return;
        unsigned char rpn[18] {};
        octetsRpnEtendue (canal, rb.etendue, rpn);
        for (int i = 0; i < 6; ++i)
            ev.push_back ({ 0, 1, -2, canal, { rpn[3 * i], rpn[3 * i + 1], rpn[3 * i + 2] } });
        auto triees = liste;
        std::stable_sort (triees.begin(), triees.end(), [] (const Note& a, const Note& b) { return a.debut < b.debut; });
        std::vector<NoteRythmee> notesBend;
        // En vraies noires (etape AL : hors 4/4 la grille de composition est etiree) : la glissade dure une vraie double croche.
        const double tn = static_cast<double> (ticksNoire);
        for (const auto& note : triees)
            notesBend.push_back ({ static_cast<double> (note.debut) / tn, static_cast<double> (note.fin) / tn, 0, note.hauteur, forceAttaque });
        const auto g = glissadesDeLigne (notesBend, rb);
        ContexteBend cb;
        cb.glissades = g.data();
        cb.nb = static_cast<int> (g.size());
        cb.etendue = rb.etendue;
        for (const auto& m : messagesBend (cb))
        {
            const auto tick = std::min (fin, static_cast<std::uint32_t> (std::llround (m.date * tn)));
            ev.push_back ({ tick, 1, 128, canal, { static_cast<std::uint8_t> (0xE0 | canal), static_cast<std::uint8_t> (m.valeur & 0x7F),
                                                   static_cast<std::uint8_t> ((m.valeur >> 7) & 0x7F) } });
        }
    };
    // Etape CF (regles fx-*) : la courbe des FX, sur leur piste (grille des messages, comme l'etape AK).
    const auto courbeFx = [&] (std::uint8_t canal, std::vector<Evenement>& ev)
    {
        const int numero = r.roles.reglagesFx.numero;
        if (! r.roles.fx || numero <= 0)
            return;
        double pas = pasMessages;
        if (std::abs (facteurMesure (r) - 1.0) > 1.0e-9)
            pas = pasMessages / facteurMesure (r);
        for (const auto& m : messagesFx (c.rampesFx, static_cast<double> (fin) / tpn, pas))
        {
            const auto tick = static_cast<std::uint32_t> (std::llround (m.date * tpn));
            if (tick < fin)
                ev.push_back ({ tick, 1, -1, canal, { static_cast<std::uint8_t> (0xB0 | canal), static_cast<std::uint8_t> (numero),
                                                      static_cast<std::uint8_t> (m.valeur) } });
        }
    };
    const auto piste = [&] (const std::string& nom, std::uint8_t canal, const std::vector<Note>& liste, int roleMessages = -1,
                            bool bend = false)
    {
        std::vector<Evenement> ev;
        ev.push_back ({ 0, 0, 0, 0, texteMeta (0x03, nom) });
        messagesDe (roleMessages, canal, ev);
        if (roleMessages == roleMessagesFx)
            courbeFx (canal, ev);
        if (bend)
            bendDe (canal, liste, ev);
        for (const auto& note : liste)
        {
            if (note.hauteur < 0 || note.hauteur > 127)
                return false;
            const auto h = static_cast<std::uint8_t> (note.hauteur);
            ev.push_back ({ note.debut, 2, note.hauteur, canal,
                            { static_cast<std::uint8_t> (0x90 | canal), h,
                              static_cast<std::uint8_t> (note.velocite >= 0 ? note.velocite : r.velocite) } });
            ev.push_back ({ note.fin, 1, note.hauteur, canal, { static_cast<std::uint8_t> (0x80 | canal), h, 64 } });
        }
        ecrirePiste (o, ev, fin);
        return true;
    };
    // Etape AG (regle rythme-ternaire) : le swing de chaque role, pose ici seulement (la composition reste ecrite droit).
    const auto swing = swingDesRoles (base, r);
    const auto deLigne = [&] (const LigneRole& l, double sw)
    {
        std::vector<Note> liste;
        auto notesLigne = l.notes;
        grooverForces (notesLigne, groove); // etape AH : forces sur les dates droites
        ternariser (notesLigne, sw);
        grooverDates (notesLigne, groove);  // etape AH : decalages apres le ternaire
        for (const auto& nr : notesLigne)
        {
            const auto d = static_cast<std::uint32_t> (std::llround (nr.debut * tpn));
            const auto f = std::min (fin, static_cast<std::uint32_t> (std::llround (nr.fin * tpn)));
            if (f > d)
                liste.push_back ({ nr.hauteur, d, f, std::clamp (r.velocite * nr.force / forceAttaque, 1, 127) });
        }
        return liste;
    };
    if (unCanal)
    {
        // Tout dans un canal : les notes de tous les roles dans une piste. Deux notes de meme hauteur qui se
        // chevauchent n'en font qu'une : la seconde attaque coupe la premiere, une attaque simultanee garde la plus
        // longue (sinon le note off de l'une eteindrait l'autre).
        std::vector<Note> tout;
        for (const auto& l : notes)
            tout.insert (tout.end(), l.begin(), l.end());
        for (const auto& [l, sw] : { std::pair<const LigneRole*, double> { &c.basse, swing.basse }, { &c.arpege, swing.arpege },
                                     { &c.melodie, swing.melodie }, { &c.nappe, swing.nappe },
                                     { &c.contrechant, swing.contrechant } })
        {
            const auto x = deLigne (*l, sw);
            tout.insert (tout.end(), x.begin(), x.end());
        }
        std::stable_sort (tout.begin(), tout.end(), [] (const Note& a, const Note& b) {
            return std::tie (a.hauteur, a.debut) < std::tie (b.hauteur, b.debut);
        });
        std::vector<Note> fusion;
        for (const auto& note : tout)
        {
            if (! fusion.empty() && fusion.back().hauteur == note.hauteur && note.debut < fusion.back().fin)
            {
                auto& prec = fusion.back();
                if (note.debut == prec.debut)
                {
                    prec.fin = std::max (prec.fin, note.fin);
                    continue;
                }
                prec.fin = note.debut;
            }
            fusion.push_back (note);
        }
        if (! piste ("Compost", 0, fusion))
            return {};
        if (r.roles.batterie && ! piste ("Batterie", 9, deLigne (c.batterie, swing.batterie)))
            return {};
        if (r.roles.fx && ! piste ("FX", 7, deLigne (c.fx, 0.0), roleMessagesFx)) // etape CF
            return {};
        return o;
    }
    if (separees)
    {
        // Tout separe en voix monophoniques : la table des sorties donne le canal de chaque piste.
        const auto table = tableSorties (c);
        if (table.empty())
            return {};
        // Chaque piste monophonique : une note qui deborde sur la suivante (legato de l'arpege) s'arrete a son attaque.
        const auto mono = [] (std::vector<Note> l) {
            std::stable_sort (l.begin(), l.end(), [] (const Note& a, const Note& b) { return a.debut < b.debut; });
            std::vector<Note> m;
            for (const auto& x : l)
            {
                if (! m.empty() && x.debut < m.back().fin)
                {
                    if (x.debut == m.back().debut)
                        continue; // deux attaques ensemble dans une voix : la premiere reste
                    m.back().fin = x.debut;
                }
                m.push_back (x);
            }
            return m;
        };
        size_t i = 0;
        for (const auto& so : table)
        {
            const std::uint8_t canal = static_cast<std::uint8_t> (so.canal);
            bool ok = true;
            if (so.role == "basse") ok = piste (so.nom, canal, mono (deLigne (c.basse, swing.basse)));
            else if (so.role == "arpege") ok = piste (so.nom, canal, mono (deLigne (c.arpege, swing.arpege)));
            else if (so.role == "melodie") ok = piste (so.nom, canal, mono (deLigne (c.melodie, swing.melodie)), -1, true);
            else if (so.role == "batterie") ok = piste (so.nom, canal, deLigne (c.batterie, swing.batterie)); // polyphonique : un instrument par note
            else if (so.role == "contrechant") ok = piste (so.nom, canal, mono (deLigne (c.contrechant, swing.contrechant))); // etape AO
            else if (so.role == "fx") ok = piste (so.nom, canal, deLigne (c.fx, 0.0), roleMessagesFx); // etape CF : polyphonique
            else if (so.role == "nappe") // etape AN : la voix so.voix de la nappe
            {
                LigneRole v;
                for (const auto& nr : c.nappe.notes)
                    if (nr.voix == so.voix)
                        v.notes.push_back (nr);
                ok = piste (so.nom, canal, mono (deLigne (v, swing.nappe)));
            }
            else ok = i < notes.size() && piste (so.nom, canal, mono (notes[i++]));
            if (! ok)
                return {};
        }
        return o;
    }
    if (roles)
    {
        if (r.roles.basse && ! piste ("Basse", 0, deLigne (c.basse, swing.basse), 0))
            return {};
        for (int p = 0; p < pistes; ++p)
            if (! piste (r.pistes == Pistes::voix ? "Voix " + std::to_string (p + 1 + premiere) : std::string ("Accords"), 1,
                         notes[static_cast<size_t> (p)], p == 0 ? 1 : -1)) // etape AK : en pistes par voix, la premiere porte les messages
                return {};
        if (r.roles.arpege && ! piste ("Arpege", 2, deLigne (c.arpege, swing.arpege), 2))
            return {};
        if (r.roles.melodie && ! piste ("Melodie", 3, deLigne (c.melodie, swing.melodie), 3, true))
            return {};
        if (r.roles.nappe && ! piste ("Nappe", 4, deLigne (c.nappe, swing.nappe))) // etape AN : canal 5, polyphonique
            return {};
        if (r.roles.contrechant && ! piste ("Contrechant", 5, deLigne (c.contrechant, swing.contrechant))) // etape AO : canal 6
            return {};
        if (r.roles.fx && ! piste ("FX", 7, deLigne (c.fx, 0.0), roleMessagesFx)) // etape CF : canal 8
            return {};
        if (r.roles.batterie && ! piste ("Batterie", 9, deLigne (c.batterie, swing.batterie)))
            return {};
        return o;
    }

    for (int p = 0; p < pistes; ++p)
    {
        const std::uint8_t canal = 0; // canal 1 partout : en format 1, les pistes separent deja les voix (le canal 10 est la batterie en General MIDI)
        const std::string nom = r.pistes == Pistes::voix ? "Voix " + std::to_string (p + 1) : std::string ("Harmonie");
        std::vector<Evenement> ev;
        ev.push_back ({ 0, 0, 0, 0, texteMeta (0x03, nom) });
        for (const auto& note : notes[static_cast<size_t> (p)])
        {
            if (note.hauteur < 0 || note.hauteur > 127)
                return {};
            const auto h = static_cast<std::uint8_t> (note.hauteur);
            ev.push_back ({ note.debut, 2, note.hauteur, canal,
                            { static_cast<std::uint8_t> (0x90 | canal), h,
                              static_cast<std::uint8_t> (note.velocite >= 0 ? note.velocite : r.velocite) } });
            ev.push_back ({ note.fin, 1, note.hauteur, canal, { static_cast<std::uint8_t> (0x80 | canal), h, 64 } });
        }
        ecrirePiste (o, ev, fin);
    }
    return o;
}

std::optional<Orthographe> orthographier (const Base& base, const Composition& c)
{
    if (! c || c.accords.empty() || c.realisation.hauteurs.size() != c.accords.size())
        return std::nullopt;
    const Mode* mode = base.mode (c.recette.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || lettres (*s) == nullptr)
        return std::nullopt;
    const auto ton = s->lireNote (c.recette.tonique);
    Armature arm;
    if (! ton || ! armature (*s, *mode, *ton, arm))
        return std::nullopt;
    Orthographe o;
    o.quintes = arm.quintes;
    o.notes.resize (c.accords.size());
    for (size_t k = 0; k < c.accords.size(); ++k)
    {
        const auto sons = notesAccord (*s, *ton, c.accords[k]);
        for (const int h : c.realisation.hauteurs[k])
        {
            Degre nom;
            int octave = 0;
            if (! nommer (*s, sons, h, nom, octave))
                return std::nullopt;
            o.notes[k].push_back ({ ((nom.nominal % 7) + 7) % 7, nom.alteration, octave });
        }
    }
    return o;
}

namespace
{
// Une ligne (basse, arpege, melodie) en partie MusicXML d'une portee (regle export-roles). La duree ecrite d'une note va jusqu'a
// l'attaque suivante (ou la fin de la case) quand le silence qui l'en separe est plus court que la moitie de la note :
// le gate et le swing se jouent, ils ne s'ecrivent pas. Grille : 24 divisions par noire, dates arrondies au 1/32 (au
// 1/32 de triolet pour un arpege en triolets). Liaisons aux barres de mesure et entre les morceaux d'une duree.
std::string partieLigne (const Systeme& s, Degre ton, const Mode& mode, const Armature& arm, const Composition& c, const LigneRole& l,
                         const char* id, double pas, int clef)
{
    const Recette& r = c.recette;
    const auto* noms = lettres (s);
    if (noms == nullptr)
        return {};
    constexpr int D = 24;
    const int mesure = r.temps * D;
    const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
    const size_t n = c.accords.size();
    const int mesures = static_cast<int> ((n + static_cast<size_t> (r.accordsParMesure) - 1) / static_cast<size_t> (r.accordsParMesure));
    const int total = mesures * mesure;
    const double pasD = pas * D;
    const int q = std::abs (pasD / 3.0 - std::round (pasD / 3.0)) < 1.0e-9 ? 3 : 2;
    const auto grille = [&] (double noires) { return static_cast<int> (std::llround (noires * D / q)) * q; };

    // Les notes ecrites : (debut, fin, hauteur), sans chevauchement.
    struct Ecrite
    {
        int d, f, h;
        size_t k;
    };
    std::vector<Ecrite> e;
    for (size_t i = 0; i < l.notes.size(); ++i)
    {
        const auto& nr = l.notes[i];
        const size_t k = std::min (n - 1, static_cast<size_t> (std::max (0.0, std::floor (nr.debut / npc + 1.0e-9))));
        const double finCase = static_cast<double> (k + 1) * npc;
        double suivante = finCase;
        if (i + 1 < l.notes.size() && l.notes[i + 1].debut < finCase - 1.0e-9)
            suivante = l.notes[i + 1].debut;
        double f = std::min (nr.fin, suivante);
        if (suivante - f <= 0.5 * (f - nr.debut) + 1.0e-9)
            f = suivante;
        const int d = grille (nr.debut), fi = std::min (grille (f), total);
        if (fi <= d || (! e.empty() && d < e.back().f))
            continue;
        e.push_back ({ d, fi, nr.hauteur, k });
    }

    // Orthographe : le nom que la note a dans son accord, sinon dans la gamme, sinon le moins altere (diese si la ligne
    // monte ensuite, bemol si elle descend).
    std::vector<Degre> gamme;
    for (const auto& d : mode.degres)
        gamme.push_back (s.note (ton, d));
    const auto orthographe = [&] (size_t i, Degre& nom, int& octave)
    {
        const auto sons = notesAccord (s, ton, c.accords[e[i].k]);
        if (nommer (s, sons, e[i].h, nom, octave) || nommer (s, gamme, e[i].h, nom, octave))
            return;
        // Une approche d'un ou deux demi-tons : la lettre voisine de celle de la note suivante (mib vers fa).
        if (i + 1 < e.size() && e[i + 1].h != e[i].h && std::abs (e[i + 1].h - e[i].h) <= 2)
        {
            Degre suivant;
            int o = 0;
            if (nommer (s, notesAccord (s, ton, c.accords[e[i + 1].k]), e[i + 1].h, suivant, o) || nommer (s, gamme, e[i + 1].h, suivant, o))
            {
                const int lettre = (((suivant.nominal + (e[i].h < e[i + 1].h ? -1 : 1)) % 7) + 7) % 7;
                std::vector<Degre> voisins;
                for (int alt = -2; alt <= 2; ++alt)
                    if (s.classeNote (Degre { lettre, alt }) == s.classe (e[i].h))
                        voisins.push_back ({ lettre, alt });
                if (nommer (s, voisins, e[i].h, nom, octave))
                    return;
            }
        }
        const bool monte = i + 1 < e.size() && e[i + 1].h > e[i].h;
        std::vector<Degre> candidats;
        for (int alt : { 0, monte ? 1 : -1, monte ? -1 : 1 })
            for (int lettre = 0; lettre < 7; ++lettre)
                if (s.classeNote (Degre { lettre, alt }) == s.classe (e[i].h))
                    candidats.push_back ({ lettre, alt });
        nommer (s, candidats, e[i].h, nom, octave);
    };

    // Les morceaux d'une duree, du plus long au plus court : (divisions, type, point, triolet).
    struct Morceau
    {
        int duree;
        const char* type;
        bool point, triolet;
    };
    static const Morceau morceaux[] = { { 96, "whole", false, false }, { 72, "half", true, false }, { 48, "half", false, false },
                                        { 36, "quarter", true, false }, { 24, "quarter", false, false }, { 18, "eighth", true, false },
                                        { 16, "quarter", false, true }, { 12, "eighth", false, false }, { 9, "16th", true, false },
                                        { 8, "eighth", false, true }, { 6, "16th", false, false }, { 4, "16th", false, true },
                                        { 3, "32nd", false, false }, { 2, "32nd", false, true } };
    const auto decouper = [&] (int duree)
    {
        std::vector<const Morceau*> o;
        while (duree > 0)
        {
            const Morceau* pris = nullptr;
            for (const auto& m : morceaux)
                if (m.duree <= duree && (q == 3 ? m.duree % 3 == 0 : m.duree % 2 == 0) && (duree - m.duree) % q == 0)
                {
                    pris = &m;
                    break;
                }
            if (pris == nullptr)
                return std::vector<const Morceau*> {};
            o.push_back (pris);
            duree -= pris->duree;
        }
        return o;
    };
    const auto armatureNom = alterationsArmature (arm.quintes);
    static const std::map<int, const char*> signes { { -2, "flat-flat" }, { -1, "flat" }, { 0, "natural" }, { 1, "sharp" }, { 2, "double-sharp" } };

    // Clef : "clef" 0 = fa (basse), 2 = sol (melodie), 1 = sol si la hauteur mediane atteint le do central (arpege).
    bool sol = clef == 2;
    if (clef == 1 && ! e.empty())
    {
        std::vector<int> h;
        for (const auto& x : e)
            h.push_back (x.h);
        std::nth_element (h.begin(), h.begin() + static_cast<std::ptrdiff_t> (h.size() / 2), h.end());
        sol = h[h.size() / 2] >= 60;
    }

    std::string x = "  <part id=\"" + std::string (id) + "\">\n";
    size_t i = 0;
    for (int m = 0; m < mesures; ++m)
    {
        const int m0 = m * mesure, m1 = m0 + mesure;
        x += "    <measure number=\"" + std::to_string (m + 1) + "\">\n";
        if (m == 0)
            x += "      <attributes><divisions>" + std::to_string (D) + "</divisions><key><fifths>" + std::to_string (arm.quintes)
                 + "</fifths><mode>" + arm.mode + "</mode></key><time><beats>" + std::to_string (r.temps)
                 + "</beats><beat-type>4</beat-type></time><clef><sign>" + (sol ? "G" : "F") + "</sign><line>" + (sol ? "2" : "4")
                 + "</line></clef></attributes>\n";
        std::map<std::pair<int, int>, int> enCours;
        int t = m0;
        bool vide = true;
        // Une duree ecrite, morceau par morceau : une note (liee) ou un silence.
        const auto ecrire = [&] (int duree, const Degre* nom, int octave, bool lieAvant, bool lieApres)
        {
            const auto parts = decouper (duree);
            if (parts.empty())
                return false;
            for (size_t p = 0; p < parts.size(); ++p)
            {
                const bool stop = lieAvant || p > 0, start = lieApres || p + 1 < parts.size();
                x += "      <note>";
                if (nom == nullptr)
                    x += "<rest/>";
                else
                {
                    const int lettre = ((nom->nominal % 7) + 7) % 7;
                    x += "<pitch><step>" + (*noms)[static_cast<size_t> (lettre)].substr (0, 1) + "</step>";
                    if (nom->alteration != 0)
                        x += "<alter>" + std::to_string (nom->alteration) + "</alter>";
                    x += "<octave>" + std::to_string (octave) + "</octave></pitch>";
                }
                x += "<duration>" + std::to_string (parts[p]->duree) + "</duration>";
                if (nom != nullptr && stop)
                    x += "<tie type=\"stop\"/>";
                if (nom != nullptr && start)
                    x += "<tie type=\"start\"/>";
                x += std::string ("<voice>1</voice><type>") + parts[p]->type + "</type>" + (parts[p]->point ? "<dot/>" : "");
                if (nom != nullptr && ! stop)
                {
                    const int lettre = ((nom->nominal % 7) + 7) % 7;
                    const auto cle = std::make_pair (lettre, octave);
                    const int courante = enCours.count (cle) ? enCours[cle] : armatureNom[static_cast<size_t> (lettre)];
                    if (nom->alteration != courante)
                    {
                        const auto signe = signes.find (nom->alteration);
                        if (signe == signes.end())
                            return false;
                        x += std::string ("<accidental>") + signe->second + "</accidental>";
                        enCours[cle] = nom->alteration;
                    }
                }
                if (parts[p]->triolet)
                    x += "<time-modification><actual-notes>3</actual-notes><normal-notes>2</normal-notes></time-modification>";
                if (nom != nullptr && (stop || start))
                {
                    x += "<notations>";
                    if (stop)
                        x += "<tied type=\"stop\"/>";
                    if (start)
                        x += "<tied type=\"start\"/>";
                    x += "</notations>";
                }
                x += "</note>\n";
            }
            return true;
        };
        // Une note commencee dans une mesure precedente et liee jusqu'ici : la note de rang i - 1 deborde.
        if (i > 0 && e[i - 1].f > m0)
        {
            Degre nom;
            int octave = 0;
            orthographe (i - 1, nom, octave);
            const int f = std::min (e[i - 1].f, m1);
            if (! ecrire (f - m0, &nom, octave, true, e[i - 1].f > m1))
                return {};
            t = f;
            vide = false;
        }
        while (i < e.size() && e[i].d < m1)
        {
            if (e[i].d > t)
            {
                if (! ecrire (e[i].d - t, nullptr, 0, false, false))
                    return {};
                t = e[i].d;
            }
            Degre nom;
            int octave = 0;
            orthographe (i, nom, octave);
            const int f = std::min (e[i].f, m1);
            if (! ecrire (f - t, &nom, octave, false, e[i].f > m1))
                return {};
            t = f;
            vide = false;
            ++i;
        }
        if (vide && t == m0)
            x += "      <note><rest measure=\"yes\"/><duration>" + std::to_string (mesure) + "</duration><voice>1</voice></note>\n";
        else if (t < m1 && ! ecrire (m1 - t, nullptr, 0, false, false))
            return {};
        if (m + 1 == mesures)
            x += "      <barline location=\"right\"><bar-style>light-heavy</bar-style></barline>\n";
        x += "    </measure>\n";
    }
    x += "  </part>\n";
    return x;
}
}

std::string exporterMusicXml (const Base& base, const Composition& c)
{
    if (! c || c.accords.empty())
        return {};
    const Recette& r = c.recette;
    const Mode* mode = base.mode (r.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || lettres (*s) == nullptr)
        return {};
    const auto& lettresEn = *lettres (*s);
    const auto ton = s->lireNote (r.tonique);
    Armature arm;
    if (! ton || ! armature (*s, *mode, *ton, arm))
        return {};
    const auto armatureNom = alterationsArmature (arm.quintes);

    const int voix = c.realisation.voix;
    // Avec une basse posee (section "roles"), la partie d'accords commence a la voix 1 (regle export-roles).
    const int sansGrave = premiereVoixAccords (c);
    if (voix - sansGrave <= 0)
        return {};
    const int grave = sansGrave + (voix - sansGrave) / 2; // voix de sansGrave a grave - 1 : portee du bas (regle export-portees)
    const int quarts = r.temps / r.accordsParMesure; // duree d'un accord en noires : 4, 3, 2 ou 1
    const char* type = quarts == 4 ? "whole" : quarts >= 2 ? "half" : "quarter";
    const bool point = quarts == 3;
    const size_t n = c.accords.size();
    const size_t parMesure = static_cast<size_t> (r.accordsParMesure);

    std::string x;
    x += "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n";
    x += "<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" \"http://www.musicxml.org/dtds/partwise.dtd\">\n";
    x += "<score-partwise version=\"4.0\">\n";
    x += "  <work><work-title>" + echapper (r.titre) + "</work-title></work>\n";
    x += "  <identification><encoding><software>Compost</software></encoding></identification>\n";
    if (r.roles.aucun())
        x += "  <part-list><score-part id=\"P1\"><part-name>Harmonie</part-name></score-part></part-list>\n";
    else
    {
        // Une partie par role pose, dans l'ordre de la table des canaux : basse, accords, arpege, melodie.
        x += "  <part-list>";
        if (r.roles.basse)
            x += "<score-part id=\"P2\"><part-name>Basse</part-name></score-part>";
        x += "<score-part id=\"P1\"><part-name>Accords</part-name></score-part>";
        if (r.roles.arpege)
            x += "<score-part id=\"P3\"><part-name>Arpege</part-name></score-part>";
        if (r.roles.melodie)
            x += "<score-part id=\"P4\"><part-name>Melodie</part-name></score-part>";
        x += "</part-list>\n";
        if (r.roles.basse)
        {
            const auto partie = partieLigne (*s, *ton, *mode, arm, c, c.basse, "P2", 0.125, 0);
            if (partie.empty())
                return {};
            x += partie;
        }
    }
    x += "  <part id=\"P1\">\n";

    for (size_t m = 0; m * parMesure < n; ++m)
    {
        x += "    <measure number=\"" + std::to_string (m + 1) + "\">\n";
        if (m == 0)
        {
            x += "      <attributes><divisions>1</divisions><key><fifths>" + std::to_string (arm.quintes) + "</fifths><mode>"
                 + arm.mode + "</mode></key><time><beats>" + std::to_string (r.temps)
                 + "</beats><beat-type>4</beat-type></time><staves>2</staves>"
                   "<clef number=\"1\"><sign>G</sign><line>2</line></clef><clef number=\"2\"><sign>F</sign><line>4</line></clef></attributes>\n";
            x += "      <direction placement=\"above\"><direction-type><metronome><beat-unit>quarter</beat-unit><per-minute>"
                 + std::to_string (r.tempo) + "</per-minute></metronome></direction-type><staff>1</staff><sound tempo=\""
                 + std::to_string (r.tempo) + "\"/></direction>\n";
        }
        for (int portee = 1; portee <= 2; ++portee)
        {
            if (portee == 2)
                x += "      <backup><duration>" + std::to_string (r.temps) + "</duration></backup>\n";
            const int vMin = portee == 1 ? grave : sansGrave;
            const int vMax = portee == 1 ? voix : grave;
            // Alterations en cours dans la mesure, par nom et octave : l'armature au depart.
            std::map<std::pair<int, int>, int> enCours;
            for (size_t k = m * parMesure; k < std::min (n, (m + 1) * parMesure); ++k)
            {
                if (portee == 1 && (k == 0 || c.sectionDe[k] != c.sectionDe[k - 1]))
                    x += "      <direction placement=\"above\"><direction-type><rehearsal>"
                         + echapper (r.sections[static_cast<size_t> (c.sectionDe[k])].nom)
                         + "</rehearsal></direction-type><staff>1</staff></direction>\n";
                if (portee == 2 && (! tenu (c, k) || c.sectionDe[k] != c.sectionDe[k - 1]))
                    x += "      <direction placement=\"below\"><direction-type><words>" + echapper (c.chiffrages[k])
                         + "</words></direction-type><staff>2</staff></direction>\n";
                const auto sons = notesAccord (*s, *ton, c.accords[k]);
                bool premiere = true;
                std::vector<int> ecrites;
                if (vMin == vMax)
                {
                    // Portee vide (deux voix, la basse posee a part) : un silence de la duree de l'accord.
                    x += "      <note><rest/><duration>" + std::to_string (quarts) + "</duration><voice>" + std::to_string (portee)
                         + "</voice><type>" + type + "</type>" + (point ? "<dot/>" : "") + "<staff>" + std::to_string (portee) + "</staff></note>\n";
                    continue;
                }
                for (int v = vMin; v < vMax; ++v)
                {
                    const int h = c.realisation.hauteurs[k][static_cast<size_t> (v)];
                    if (std::find (ecrites.begin(), ecrites.end(), h) != ecrites.end())
                        continue; // unisson sur la meme portee : une seule tete
                    ecrites.push_back (h);
                    // Le nom de la note : celui que son degre lui donne dans l'accord (regle export-orthographe).
                    Degre nom;
                    int octave = 0;
                    if (! nommer (*s, sons, h, nom, octave))
                        return {};
                    const int lettre = ((nom.nominal % 7) + 7) % 7;
                    const bool lie = tenu (c, k);
                    const bool lieApres = k + 1 < n && tenu (c, k + 1);
                    x += "      <note>";
                    if (! premiere)
                        x += "<chord/>";
                    premiere = false;
                    x += "<pitch><step>" + lettresEn[static_cast<size_t> (lettre)].substr (0, 1) + "</step>";
                    if (nom.alteration != 0)
                        x += "<alter>" + std::to_string (nom.alteration) + "</alter>";
                    x += "<octave>" + std::to_string (octave) + "</octave></pitch><duration>" + std::to_string (quarts) + "</duration>";
                    if (lie)
                        x += "<tie type=\"stop\"/>";
                    if (lieApres)
                        x += "<tie type=\"start\"/>";
                    x += "<voice>" + std::to_string (portee) + "</voice><type>" + type + "</type>" + (point ? "<dot/>" : "");
                    // Alteration dessinee quand elle differe de ce qui court dans la mesure (armature, puis
                    // alterations deja ecrites a cette octave). Une note liee depuis l'accord d'avant n'en porte pas.
                    const auto cle = std::make_pair (lettre, octave);
                    const int courante = enCours.count (cle) ? enCours[cle] : armatureNom[static_cast<size_t> (lettre)];
                    if (! lie && nom.alteration != courante)
                    {
                        static const std::map<int, const char*> signes {
                            { -2, "flat-flat" }, { -1, "flat" }, { 0, "natural" }, { 1, "sharp" }, { 2, "double-sharp" }
                        };
                        const auto signe = signes.find (nom.alteration);
                        if (signe == signes.end())
                            return {};
                        x += std::string ("<accidental>") + signe->second + "</accidental>";
                        enCours[cle] = nom.alteration;
                    }
                    x += "<staff>" + std::to_string (portee) + "</staff>";
                    if (lie || lieApres)
                    {
                        x += "<notations>";
                        if (lie)
                            x += "<tied type=\"stop\"/>";
                        if (lieApres)
                            x += "<tied type=\"start\"/>";
                        x += "</notations>";
                    }
                    x += "</note>\n";
                }
            }
        }
        if ((m + 1) * parMesure >= n)
            x += "      <barline location=\"right\"><bar-style>light-heavy</bar-style></barline>\n";
        x += "    </measure>\n";
    }
    x += "  </part>\n";
    if (r.roles.arpege)
    {
        const auto partie = partieLigne (*s, *ton, *mode, arm, c, c.arpege, "P3", r.roles.reglagesArpege.pas, 1);
        if (partie.empty())
            return {};
        x += partie;
    }
    if (r.roles.melodie)
    {
        const auto partie = partieLigne (*s, *ton, *mode, arm, c, c.melodie, "P4", 0.5, 2);
        if (partie.empty())
            return {};
        x += partie;
    }
    x += "</score-partwise>\n";
    return x;
}

std::string rapport (const Base& base, const Composition& c)
{
    const Recette& r = c.recette;
    std::string t;
    char tampon[160];
    t += "Compost, moteur " + std::string (versionMoteur) + ", format de base " + std::to_string (formatBase) + "\n";
    t += "Recette : " + r.titre + " ; " + r.tonique + " " + r.mode + ", style " + r.style + ", tempo "
         + std::to_string (r.tempo) + ", mesure " + nomMesure (numerateurMesure (r), denominateurMesure (r))
         + (r.mesureNum > 0 ? " (grille de " + std::to_string (r.temps) + " temps)" : std::string()) + ", graine " + std::to_string (r.graine) + "\n";
    if (! r.accordage.empty()) // etape BH : absent en tempere (le rapport d'avant, a l'octet)
        t += "Accordage : " + r.accordage + " (messages MTS en tete du fichier MIDI)\n";
    if (! r.styles.empty())
    {
        t += "Styles peses :";
        for (const auto& [id, poids] : r.styles)
        {
            std::snprintf (tampon, sizeof tampon, " %s %.2f", id.c_str(), poids);
            t += tampon;
        }
        t += "\n";
    }
    if (! c)
    {
        t += "ERREUR : " + c.erreur + "\n";
        return t;
    }
    const Mode* mode = base.mode (r.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    for (size_t i = 0; i < c.progressions.size(); ++i)
    {
        const auto& p = c.progressions[i];
        const auto& sec = r.sections[i];
        const int cases = sec.mesures * r.accordsParMesure;
        std::snprintf (tampon, sizeof tampon, "%.2f", sec.surprise);
        t += "\nSection " + sec.nom + " : " + std::to_string (sec.mesures) + " mesures, cycle de "
             + std::to_string (p.pas.size()) + " accords joue " + std::to_string (cases / static_cast<int> (p.pas.size()))
             + " fois, surprise " + tampon + "\n";
        if (sec.module && s != nullptr) // etape AI
        {
            const auto* md = base.mode (sec.depuis.mode);
            const auto tp = md != nullptr ? toniqueSimple (*s, *md, sec.depuis.classe) : std::nullopt;
            t += "  modulation : depuis " + (tp ? s->nomNote (*tp) : std::to_string (sec.depuis.classe)) + " " + sec.depuis.mode
                 + ", passage " + nomPassage (sec.passage) + (sec.retour ? ", retour au ton principal" : ", sans retour") + " ; cases de passage :";
            bool une = false;
            for (size_t k = 0; k < sec.passages.size(); ++k)
                if (! sec.passages[k].empty())
                {
                    t += " " + std::to_string (k + 1) + " " + sec.passages[k];
                    une = true;
                }
            t += une ? "\n" : " aucune\n";
        }
        for (const auto& pas : p.pas)
        {
            std::snprintf (tampon, sizeof tampon, "  %-10s %6.2f bits  entropie %5.2f  candidats %2d  contexte %2d", pas.chiffrage.c_str(),
                           pas.information, pas.entropie, pas.candidats, pas.ordre);
            t += tampon;
            if (pas.impose)   t += "  impose";
            if (pas.tenu)     t += "  tenu";
            if (pas.repli)    t += "  repli";
            if (pas.uniforme) t += "  egalite";
            if (! pas.fonctions.empty())
            {
                t += "  fonction";
                for (const auto& f : pas.fonctions)
                    t += " " + f;
            }
            t += "\n";
        }
        std::snprintf (tampon, sizeof tampon, "  total %.2f bits\n", p.information);
        t += tampon;
        // Scores de style du cycle (regle style-score) : 1 = aussi courant qu'en moyenne des styles.
        std::vector<Accord> cycle;
        for (const auto& pas : p.pas)
            cycle.push_back (pas.accord);
        auto libre = demandeDe (r, i);
        libre.cases.assign (cycle.size(), "?"); // le cycle entier est note, cases imposees comprises
        const auto sc = scoresStyle (base, libre, { cycle });
        if (! sc)
            t += "  styles : " + sc.erreur + "\n";
        else if (! sc.scores.empty())
        {
            t += "  styles :";
            for (size_t k = 0; k < sc.noms.size(); ++k)
            {
                std::snprintf (tampon, sizeof tampon, "%s %s %.2f", k == 0 ? "" : " ;", sc.noms[k].c_str(), sc.scores[0][k]);
                t += tampon;
            }
            t += "\n";
        }
        for (const auto& rq : p.remarques)
            t += "  remarque : " + rq + "\n";
    }
    const auto& re = c.realisation;
    t += "\nVoix : " + std::to_string (re.voix) + ", ecriture " + r.ecriture.id + ", texture "
         + (r.ecriture.texture == Texture::fusion ? "fusion" : "independantes") + "\n";
    for (const auto& rq : re.remarques)
        t += "  remarque : " + rq + "\n";
    t += "  cout : " + std::to_string (re.cout.erreurs) + " erreur(s), " + std::to_string (re.cout.avertissements)
         + " avertissement(s), deplacement " + std::to_string (re.cout.deplacement) + " pas\n";
    const auto ton = s != nullptr ? s->lireNote (r.tonique) : std::nullopt;
    for (size_t k = 0; k < re.hauteurs.size() && ton; ++k)
    {
        std::snprintf (tampon, sizeof tampon, "  %3zu  %-10s", k + 1, c.chiffrages[k].c_str());
        t += tampon;
        const auto sons = notesAccord (*s, *ton, c.accords[k]);
        for (int h : re.hauteurs[k])
        {
            Degre nom;
            int octave = 0;
            t += " " + (nommer (*s, sons, h, nom, octave) ? s->nomNote (nom) + std::to_string (octave) : ecrireHauteur (*s, h));
        }
        t += "\n";
    }
    const auto verdict = [&] (const Verdict& v)
    {
        t += "  accord " + std::to_string (v.accord + 1) + (v.voix >= 0 ? ", voix " + std::to_string (v.voix + 1) : std::string())
             + (v.autre >= 0 ? " et " + std::to_string (v.autre + 1) : std::string()) + " : " + nomGravite (v.gravite) + " "
             + v.regle + " : " + v.texte + "\n";
    };
    if (! re.verdicts.empty())
        t += "\nVerdicts du critique :\n";
    for (const auto& v : re.verdicts)
        verdict (v);

    // Les roles poses (section "roles") : chaque note de basse avec sa raison, l'arpege en resume.
    if (r.roles.basse)
    {
        const auto& rb = r.roles.reglagesBasse;
        t += "\nBasse : jeu " + std::string (nomJeu (rb.jeu)) + ", approche " + nomApproche (approcheDe (rb)) + ", registre "
             + (s != nullptr ? ecrireHauteur (*s, rb.registre.bas) + " a " + ecrireHauteur (*s, rb.registre.haut) : std::string())
             + ", " + std::to_string (c.basse.notes.size()) + " notes\n";
        if (r.roles.batterie && basseKickDe (base, r.roles) != BasseKick::libre)
            t += "  rythme recale sur le kick de la batterie : " + std::string (nomBasseKick (basseKickDe (base, r.roles)))
                 + " (regles batterie-basse-suit, batterie-basse-evite) ; le jeu garde ses cibles\n";
        for (size_t i = 0; i < c.basse.notes.size(); ++i)
        {
            const auto& nr = c.basse.notes[i];
            const int mes = static_cast<int> (std::floor (nr.debut / r.temps + 1.0e-9));
            std::snprintf (tampon, sizeof tampon, "  mesure %3d, temps %-5g ", mes + 1, nr.debut - mes * r.temps + 1.0);
            t += tampon + c.basse.raisons[i] + "\n";
        }
        if (! c.basse.verdicts.empty())
            t += "Verdicts du critique sur la basse posee (voix 1 = la basse) :\n";
        for (const auto& v : c.basse.verdicts)
            verdict (v);
    }
    if (r.roles.arpege)
    {
        const auto& ra = r.roles.reglagesArpege;
        const bool sansBasse = ! c.basseLibre && (ra.voix == 1 || (ra.voix < 0 && r.roles.basse));
        std::snprintf (tampon, sizeof tampon, "%.2f", ra.gate);
        t += "\nArpege : ordre " + std::string (nomOrdre (ra.ordre)) + ", vitesse " + ra.vitesse + ", octaves "
             + std::to_string (ra.octaves) + ", gate " + tampon + ", redemarrage " + nomRedemarrage (ra.redemarrage) + ", voix "
             + (sansBasse ? "haut" : "toutes") + ", " + std::to_string (c.arpege.notes.size()) + " notes (regle arpege-ordre)\n";
    }
    if (r.roles.nappe) // etape AN
    {
        t += "\nNappe : " + std::to_string (c.nappe.notes.size()) + " notes, canal 5 (regles nappe-disposition, nappe-conduite)\n";
        for (const auto& x : c.nappe.remarques)
            t += "  " + x + "\n";
    }
    if (r.roles.fx) // etape CF
    {
        const char* jeux[] { "discret", "transitions", "plein" };
        t += "\nFX / Transitions : " + std::to_string (c.fx.notes.size()) + " frappes, canal 8, jeu "
             + jeux[static_cast<int> (r.roles.reglagesFx.jeu)] + ", montee " + std::to_string (r.roles.reglagesFx.montee) + " mesure(s), "
             + (r.roles.reglagesFx.numero > 0 ? "courbe sur le CC " + std::to_string (r.roles.reglagesFx.numero) : std::string ("sans courbe"))
             + " (regles fx-passage, fx-montee, fx-impact, fx-retombee, fx-egal)\n";
        // Etape DB : les options allumees (aucune : le rapport d'avant, a la lettre).
        {
            const auto& rf = r.roles.reglagesFx;
            std::string options;
            for (const auto& [allume, nom] : { std::pair<bool, const char*> { rf.echo, "echo" }, { rf.coupure, "coupure" },
                                               { rf.descente, "descente" }, { rf.balayage, "balayage" } })
                if (allume)
                    options += (options.empty() ? "" : ", ") + std::string (nom);
            if (! options.empty())
                t += "  options : " + options + " (regles fx-echo, fx-coupure, fx-descente, fx-balayage) ; "
                     + std::to_string (c.coupuresFx.size()) + " mesure(s) coupee(s) (tous les roles sauf la batterie et les FX)\n";
        }
        int parNote[nbFrappesFx] {};
        for (const auto& x : c.fx.notes)
            if (x.hauteur >= noteImpact && x.hauteur < noteImpact + nbFrappesFx)
                ++parNote[x.hauteur - noteImpact];
        for (int k = 0; k < nbFrappesFx; ++k)
            if (parNote[k] > 0)
                t += "  " + std::string (nomFrappeFx (noteImpact + k)) + " (" + std::to_string (noteImpact + k) + ") : " + std::to_string (parNote[k]) + "\n";
    }
    if (r.roles.contrechant) // etape AO
    {
        t += "\nContrechant : " + std::to_string (c.contrechant.notes.size()) + " notes, canal 6 (regles contrechant-rythme, "
             "contrechant-mouvement, contrechant-notes-guides)\n";
        for (const auto& x : c.contrechant.remarques)
            t += "  " + x + "\n";
        int erreurs = 0, autres = 0;
        for (const auto& v : c.contrechant.verdicts)
            (v.gravite == Gravite::erreur ? erreurs : autres) += v.gravite == Gravite::licence ? 0 : 1;
        t += "  critique (regle contrechant-critique) : " + std::to_string (erreurs) + " erreur(s), " + std::to_string (autres)
             + " avertissement(s)\n";
        int dites = 0;
        for (const auto& v : c.contrechant.verdicts)
            if (v.gravite != Gravite::licence && dites++ < 12)
                t += "  case " + std::to_string (v.accord + 1) + " : " + v.texte + "\n";
    }
    if (r.roles.melodie)
    {
        const auto& rm = r.roles.reglagesMelodie;
        // Part des sons de l'accord, en duree (TAVERN : 81 % dans les themes ; MPB : environ quatre sur cinq).
        double total = 0.0, sons = 0.0;
        const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
        for (const auto& nr : c.melodie.notes)
        {
            const size_t k = std::min (c.accords.size() - 1, static_cast<size_t> (std::max (0.0, std::floor (nr.debut / npc + 1.0e-9))));
            total += nr.fin - nr.debut;
            if (s != nullptr && ton)
                for (const auto& nom : notesAccord (*s, *ton, c.accords[k]))
                    if (s->classeNote (nom) == s->classe (nr.hauteur))
                    {
                        sons += nr.fin - nr.debut;
                        break;
                    }
        }
        // Etape AC : la fenetre se place au-dessus des accords (regle melodie-registre) ; le rapport dit les notes
        // vraiment chantees.
        int lo = 1000, hi = -1;
        for (const auto& nr : c.melodie.notes)
        {
            lo = std::min (lo, nr.hauteur);
            hi = std::max (hi, nr.hauteur);
        }
        std::snprintf (tampon, sizeof tampon, "%.2f", rm.ornements);
        t += "\nMelodie : densite " + std::string (nomDensite (rm.densite)) + ", ambitus " + std::to_string (rm.ambitus) + " (chante de "
             + (s != nullptr && hi >= 0 ? ecrireHauteur (*s, lo) + " a " + ecrireHauteur (*s, hi) : std::string()) + "), phrases de "
             + std::to_string (rm.phrase) + " mesures, ornements " + tampon;
        // Etape ZM : seulement ce qui differe des valeurs par defaut (un rapport d'avant reste le meme).
        if (rm.forme != FormePhrase::egale)
            t += ", forme " + std::string (nomForme (rm.forme));
        if (rm.passage > 0.0)
        {
            std::snprintf (tampon, sizeof tampon, "%.2f", rm.passage);
            t += ", notes de passage " + std::string (tampon);
        }
        if (rm.silences > 0.0)
        {
            std::snprintf (tampon, sizeof tampon, "%.2f", rm.silences);
            t += ", silences " + std::string (tampon);
        }
        if (rm.liees)
            t += ", notes liees";
        if (rm.glide)
            t += ", glide";
        t += ", " + std::to_string (c.melodie.notes.size()) + " notes";
        std::snprintf (tampon, sizeof tampon, ", sons de l'accord %.0f %% de la duree\n", total > 0.0 ? 100.0 * sons / total : 0.0);
        t += tampon;
        for (const auto& rq : c.melodie.remarques)
            t += "  remarque : " + rq + "\n";
        for (size_t i = 0; i < c.melodie.notes.size(); ++i)
        {
            const auto& nr = c.melodie.notes[i];
            const int mes = static_cast<int> (std::floor (nr.debut / r.temps + 1.0e-9));
            std::snprintf (tampon, sizeof tampon, "  mesure %3d, temps %-5g ", mes + 1, nr.debut - mes * r.temps + 1.0);
            t += tampon + c.melodie.raisons[i] + "\n";
        }
        if (! c.melodie.verdicts.empty())
            t += "Verdicts du critique, basse contre melodie (voix 1 = la basse) :\n";
        for (const auto& v : c.melodie.verdicts)
            verdict (v);
        // Critique "melodie contre accords" (regles critique-*) : il signale et propose, ne corrige rien.
        if (! c.avis.empty())
        {
            t += "Melodie contre accords : " + std::to_string (c.avis.size()) + " avis (il signale et propose, ne corrige rien)\n";
            for (const auto& a : c.avis)
                t += "  " + std::string (nomGravite (a.gravite)) + " " + a.regle + " : " + a.texte + "\n";
            t += "Propositions :\n";
            for (const auto& p : proposer (base, c))
                t += "  " + p.id + " : " + p.texte + " (" + std::to_string (p.avant) + " avis -> " + std::to_string (p.apres) + ")\n";
        }
    }
    if (r.roles.batterie)
    {
        // Batterie (regles batterie-*) : le patron, sa source, la relation basse et kick, le remplissage, une ligne par
        // instrument avec le nombre de frappes ; puis la premiere mesure en grille.
        const auto& rt = r.roles.reglagesBatterie;
        const auto* p = base.patron (rt.patron);
        const auto* notice = base.trouver (rt.patron);
        std::string rang;
        if (p != nullptr)
        {
            const auto liste = patronsDuStyle (base, p->style, p->mesureNum, p->mesureDen);
            for (size_t i = 0; i < liste.size(); ++i)
                if (liste[i] == p)
                    rang = ", densite " + std::to_string (i + 1) + " sur " + std::to_string (liste.size());
        }
        t += "\nBatterie (canal 10, General MIDI) : patron " + rt.patron + (p != nullptr ? " (style " + p->style + rang + ")" : std::string())
             + ", basse et kick " + nomBasseKick (basseKickDe (base, r.roles)) + (r.roles.basse ? "" : " (pas de basse posee)")
             + ", remplissage " + nomRemplissage (rt.remplissage)
             + (rt.vitesse != 1.0 ? std::string (", vitesse ") + (rt.vitesse > 1.0 ? "x" + std::to_string (static_cast<int> (rt.vitesse))
                                                                                    : "/" + std::to_string (static_cast<int> (std::lround (1.0 / rt.vitesse))))
                                  : std::string())
             + ", " + std::to_string (c.batterie.notes.size()) + " frappes\n";
        if (notice != nullptr)
            t += "  " + notice->titre + "\n  source : " + notice->source.ref + (notice->source.url.empty() ? "" : " (" + notice->source.url + ")") + "\n";
        for (const auto& rq : c.batterie.remarques)
            t += "  remarque : " + rq + "\n";
        // Etape AL : la grille du patron joue (son equivalent dans la mesure de la piece, s'il a change).
        const auto* joue = p != nullptr ? patronPourMesure (base, *p, numerateurMesure (r), denominateurMesure (r)) : nullptr;
        if (joue != nullptr)
            for (const auto& lg : joue->lignes)
                t += "  " + lg.instrument + std::string (lg.instrument.size() < 15 ? 15 - lg.instrument.size() : 0, ' ') + lg.grille + "\n";
        int remplis = 0;
        for (const auto& ra : c.batterie.raisons)
            remplis += ra.rfind ("batterie-remplissage", 0) == 0 && ra.find ("apres le remplissage") == std::string::npos ? 1 : 0;
        if (remplis > 0)
            t += "  " + std::to_string (remplis) + " frappes de remplissage (regle batterie-remplissage)\n";
        t += "  la batterie n'est pas ecrite dans la partition MusicXML (regle batterie-export)\n";
    }
    if (r.mesureNum > 0 && std::abs (facteurMesure (r) - 1.0) > 1.0e-9)
    {
        // Etape AL : la partition garde la grille de composition ; le MIDI joue la vraie mesure.
        t += "\nMesure " + nomMesure (numerateurMesure (r), denominateurMesure (r)) + " : la partition MusicXML s'ecrit sur la grille de "
             + std::to_string (r.temps) + " temps (" + std::to_string (r.temps) + "/4), le MIDI joue la vraie mesure (regle batterie-mesures)\n";
    }
    // Etape AK (regles messages-*) : seulement si un role sort des messages (un rapport d'avant reste le meme).
    {
        static constexpr const char* nomsRoles[] = { "basse", "accords", "arpege", "melodie" };
        std::string lignes;
        for (size_t i = 0; i < 4; ++i)
        {
            const auto& m = r.messages[i];
            if (! m.actif())
                continue;
            lignes += "  " + std::string (nomsRoles[i]) + " (canal " + std::to_string (i + 1) + ") : CC " + std::to_string (m.numero)
                      + ", courbe " + nomCourbe (m.courbe);
            if (m.ducking > 0.0)
                lignes += ", ducking " + std::to_string (static_cast<int> (std::lround (m.ducking * 100.0))) + " % sur la grosse caisse";
            lignes += "\n";
        }
        if (! lignes.empty())
            t += "\nMessages de controle (regles messages-courbes, messages-ducking ; un 32e de noire au plus fin, seulement quand la "
                 "valeur change) :\n" + lignes;
    }
    // Etape AM (regle melodie-bend) : seulement si la melodie glisse a la molette (un rapport d'avant reste le meme).
    if (r.roles.melodie && r.roles.reglagesMelodie.bend.actif)
    {
        const auto& rb = r.roles.reglagesMelodie.bend;
        const Groove gr = std::abs (facteurMesure (r) - 1.0) > 1.0e-9 ? Groove::aucun : grooveSelonMesure (r.groove, static_cast<double> (r.temps));
        auto notesBend = c.melodie.notes;
        grooverForces (notesBend, gr);
        ternariser (notesBend, swingDesRoles (base, r).melodie);
        grooverDates (notesBend, gr);
        std::stable_sort (notesBend.begin(), notesBend.end(), [] (const auto& a, const auto& b) { return a.debut < b.debut; });
        const auto g = glissadesDeLigne (notesBend, rb);
        int bornees = 0;
        for (const auto& x : g)
            bornees += x.bornee ? 1 : 0;
        char d[32];
        std::snprintf (d, sizeof d, "%.3g", rb.duree);
        t += "\nPitch bend de la melodie (regle melodie-bend) : etendue +/-" + std::to_string (rb.etendue) + " demi-tons (RPN 0 au depart), "
             + "glissade de " + d + " noire au plus (la moitie de la note au plus), " + std::to_string (g.size()) + " glissades entre notes qui se touchent"
             + (bornees > 0 ? ", " + std::to_string (bornees) + " partent de l'etendue (ecart plus grand)" : std::string())
             + (r.sorties == Sorties::unCanal ? " ; un seul canal : pas de molette (elle tournerait tous les roles)" : std::string()) + "\n";
    }
    if (r.sortiesDonnees)
    {
        t += "\nSorties : " + std::string (nomSorties (r.sorties)) + " (regle export-sorties)\n";
        for (const auto& so : tableSorties (c))
            t += "  " + so.nom + " : canal " + std::to_string (so.canal + 1) + "\n";
    }
    return t;
}
}
