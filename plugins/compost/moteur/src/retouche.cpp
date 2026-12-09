// Retouches faites dans Live (etape BE de la chaine 7 ; regles retouche-clip, retouche-ligne, retouche-accords).
#include "compost/retouche.h"

#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <map>
#include <tuple>

namespace compost
{
namespace
{
constexpr int pistesMax = 64;
constexpr size_t notesMax = 20000;
constexpr size_t notesRetoucheMax = 4096;
constexpr double eps = 1.0e-9;

struct Lecteur
{
    const std::uint8_t* o = nullptr;
    size_t n = 0, i = 0;
    bool ok = true;

    bool reste (size_t k) const { return i <= n && n - i >= k; }
    std::uint32_t octet()
    {
        if (! reste (1))
        {
            ok = false;
            return 0;
        }
        return o[i++];
    }
    std::uint32_t mot (int k)
    {
        std::uint32_t v = 0;
        for (int j = 0; j < k; ++j)
            v = (v << 8) | octet();
        return v;
    }
    std::uint32_t quantite() // longueur variable, 4 octets au plus
    {
        std::uint32_t v = 0;
        for (int j = 0; j < 4; ++j)
        {
            const auto b = octet();
            v = (v << 7) | (b & 0x7F);
            if ((b & 0x80) == 0)
                return v;
        }
        ok = false;
        return 0;
    }
};

std::string minuscules (std::string_view s)
{
    // Les accents que la table de Compost peut porter (UTF-8 : e accent aigu, grave), ramenes a la lettre.
    std::string t;
    for (size_t k = 0; k < s.size(); ++k)
    {
        const auto c = static_cast<unsigned char> (s[k]);
        if (c == 0xC3 && k + 1 < s.size())
        {
            const auto d = static_cast<unsigned char> (s[k + 1]);
            ++k;
            if ((d >= 0xA8 && d <= 0xAB) || (d >= 0x88 && d <= 0x8B))
                t += 'e';
            else if ((d >= 0xA0 && d <= 0xA5) || (d >= 0x80 && d <= 0x85))
                t += 'a';
            continue;
        }
        t += static_cast<char> (c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    }
    return t;
}

}

Clip lireClip (const std::uint8_t* octets, size_t taille)
{
    Clip clip;
    Lecteur l { octets, octets == nullptr ? 0 : taille };
    if (! l.reste (14) || l.mot (4) != 0x4D546864) // "MThd"
    {
        clip.erreur = "fichier MIDI illisible : l'en-tete \"MThd\" manque";
        return clip;
    }
    const auto longueurEntete = l.mot (4);
    const auto format = l.mot (2);
    const auto nbPistes = l.mot (2);
    const auto division = l.mot (2);
    if (longueurEntete < 6 || ! l.reste (longueurEntete - 6))
    {
        clip.erreur = "fichier MIDI illisible : en-tete trop court";
        return clip;
    }
    l.i += longueurEntete - 6;
    if (format > 1)
    {
        clip.erreur = "fichier MIDI de format " + std::to_string (format) + " : seuls les formats 0 et 1 se relisent";
        return clip;
    }
    if ((division & 0x8000) != 0 || division == 0)
    {
        clip.erreur = "fichier MIDI en temps SMPTE : attendu une division en ticks par noire";
        return clip;
    }
    if (nbPistes == 0 || nbPistes > pistesMax)
    {
        clip.erreur = "fichier MIDI de " + std::to_string (nbPistes) + " pistes : attendu de 1 a " + std::to_string (pistesMax);
        return clip;
    }
    const double tpn = static_cast<double> (division);
    std::uint32_t ticksTempo = 0xFFFFFFFF, ticksSignature = 0xFFFFFFFF;
    std::uint64_t finMax = 0;
    int piste = 0;
    while (piste < static_cast<int> (nbPistes) && l.reste (8))
    {
        const auto type = l.mot (4);
        const auto longueur = l.mot (4);
        if (! l.reste (longueur))
        {
            clip.erreur = "fichier MIDI illisible : piste " + std::to_string (piste + 1) + " coupee";
            return clip;
        }
        if (type != 0x4D54726B) // pas "MTrk" : un bloc inconnu, saute
        {
            l.i += longueur;
            continue;
        }
        Lecteur p { l.o + l.i, longueur };
        l.i += longueur;
        clip.pistes.emplace_back();
        std::uint64_t tick = 0;
        std::uint32_t statut = 0;
        // Notes en cours : (canal, hauteur) -> debuts dans l'ordre (tick, force).
        std::map<std::pair<int, int>, std::deque<std::pair<std::uint64_t, int>>> ouvertes;
        size_t enCours = 0; // notes commencees et pas encore finies (un fichier hostile n'en accumule pas sans fin)
        const auto fermer = [&] (int canal, int h, std::uint64_t t)
        {
            auto it = ouvertes.find ({ canal, h });
            if (it == ouvertes.end() || it->second.empty())
                return;
            const auto [debut, force] = it->second.front();
            it->second.pop_front();
            --enCours;
            if (t > debut)
                clip.notes.push_back ({ static_cast<double> (debut) / tpn, static_cast<double> (t) / tpn, h, force, canal, piste });
        };
        bool finDePiste = false;
        while (p.reste (1) && ! finDePiste)
        {
            tick += p.quantite();
            std::uint32_t b = p.octet();
            if (! p.ok)
                break;
            if (b == 0xFF)
            {
                const auto meta = p.octet();
                const auto len = p.quantite();
                if (! p.ok || ! p.reste (len))
                {
                    p.ok = false;
                    break;
                }
                const auto* d = p.o + p.i;
                if (meta == 0x03 && clip.pistes.back().empty())
                    clip.pistes.back().assign (reinterpret_cast<const char*> (d), std::min<size_t> (len, 128));
                else if (meta == 0x51 && len == 3 && tick < ticksTempo)
                {
                    const auto us = (static_cast<std::uint32_t> (d[0]) << 16) | (static_cast<std::uint32_t> (d[1]) << 8) | d[2];
                    if (us > 0)
                    {
                        clip.tempo = 60000000.0 / us;
                        ticksTempo = static_cast<std::uint32_t> (std::min<std::uint64_t> (tick, 0xFFFFFFFE));
                    }
                }
                else if (meta == 0x58 && len >= 2 && tick < ticksSignature && d[0] > 0 && d[1] < 8)
                {
                    clip.numerateur = d[0];
                    clip.denominateur = 1 << d[1];
                    ticksSignature = static_cast<std::uint32_t> (std::min<std::uint64_t> (tick, 0xFFFFFFFE));
                }
                else if (meta == 0x2F)
                    finDePiste = true;
                p.i += len;
                continue;
            }
            if (b == 0xF0 || b == 0xF7)
            {
                const auto len = p.quantite();
                if (! p.ok || ! p.reste (len))
                {
                    p.ok = false;
                    break;
                }
                p.i += len;
                statut = 0;
                continue;
            }
            std::uint32_t d1 = 0;
            if (b < 0x80)
            {
                if (statut == 0)
                {
                    p.ok = false;
                    break;
                }
                d1 = b; // statut courant
                b = statut;
            }
            else
            {
                statut = b;
                d1 = p.octet();
            }
            const int canal = static_cast<int> (b & 0x0F);
            const auto genre = b & 0xF0;
            const bool deux = genre != 0xC0 && genre != 0xD0;
            const auto d2 = deux ? p.octet() : 0u;
            if (! p.ok || d1 > 127 || d2 > 127)
            {
                p.ok = false;
                break;
            }
            const int h = static_cast<int> (d1);
            if (genre == 0x90 && d2 > 0)
            {
                ouvertes[{ canal, h }].push_back ({ tick, static_cast<int> (d2) });
                ++enCours;
                if (clip.notes.size() + enCours > notesMax)
                {
                    clip.erreur = "fichier MIDI de plus de " + std::to_string (notesMax) + " notes";
                    return clip;
                }
            }
            else if (genre == 0x80 || genre == 0x90)
                fermer (canal, h, tick);
        }
        if (! p.ok)
        {
            clip.erreur = "fichier MIDI illisible : piste " + std::to_string (piste + 1) + " abimee";
            clip.notes.clear();
            return clip;
        }
        for (auto& [cle, file] : ouvertes) // une note sans fin se ferme a la fin de sa piste
            while (! file.empty())
                fermer (cle.first, cle.second, tick);
        finMax = std::max (finMax, tick);
        ++piste;
        if (clip.notes.size() > notesMax)
        {
            clip.erreur = "fichier MIDI de plus de " + std::to_string (notesMax) + " notes";
            clip.notes.clear();
            return clip;
        }
    }
    if (piste == 0)
    {
        clip.erreur = "fichier MIDI sans piste";
        return clip;
    }
    std::stable_sort (clip.notes.begin(), clip.notes.end(), [] (const NoteClip& a, const NoteClip& b) {
        return std::tie (a.debut, a.hauteur, a.canal, a.piste) < std::tie (b.debut, b.hauteur, b.canal, b.piste);
    });
    clip.longueur = static_cast<double> (finMax) / tpn;
    for (const auto& x : clip.notes)
        clip.longueur = std::max (clip.longueur, x.fin);
    return clip;
}

const std::vector<std::string>& rolesRetouchables()
{
    static const std::vector<std::string> r { "basse", "accords", "arpege", "melodie", "nappe", "contrechant", "batterie" };
    return r;
}

bool roleRetouchable (std::string_view role)
{
    const auto& r = rolesRetouchables();
    return std::find (r.begin(), r.end(), role) != r.end();
}

std::string roleDePiste (std::string_view nom)
{
    // Le nom se lit mot par mot (separateurs : tout ce qui n'est ni lettre ni chiffre ; chiffres de fin ignores) : le
    // premier mot qui nomme un role l'emporte ("Compost-Melodie-la-eolien-i-VI", "Voix 3", "Bass 2").
    const auto t = minuscules (nom);
    const auto roleDuMot = [] (std::string m) -> std::string {
        while (! m.empty() && m.back() >= '0' && m.back() <= '9')
            m.pop_back();
        if (m == "voix" || m == "accord" || m == "harmonie" || m == "chords" || m == "chord")
            return "accords";
        if (m == "melody" || m == "lead")
            return "melodie";
        if (m == "bass")
            return "basse";
        if (m == "drums" || m == "drum")
            return "batterie";
        if (m == "pad")
            return "nappe";
        if (m == "arp" || m == "arpeggio")
            return "arpege";
        if (m == "fx")
            return "fx"; // etape CF : les FX ne se retouchent pas (ecartes par separerRoles)
        return roleRetouchable (m) ? m : std::string();
    };
    std::string mot;
    for (size_t k = 0; k <= t.size(); ++k)
    {
        const char c = k < t.size() ? t[k] : ' ';
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
        {
            mot += c;
            continue;
        }
        if (! mot.empty())
            if (auto r = roleDuMot (mot); ! r.empty())
                return r;
        mot.clear();
    }
    return {};
}

std::vector<NotesDuRole> separerRoles (const Clip& clip, std::string_view parDefaut)
{
    static const std::array<const char*, 16> parCanal { "basse", "accords", "arpege", "melodie", "nappe", "contrechant", "", "fx", "",
                                                        "batterie", "", "", "", "", "", "" };
    std::vector<std::string> nomme (clip.pistes.size());
    for (size_t k = 0; k < clip.pistes.size(); ++k)
        nomme[k] = roleDePiste (clip.pistes[k]);
    int canaux = 0;
    {
        std::array<bool, 16> vus {};
        for (const auto& x : clip.notes)
            if (! vus[static_cast<size_t> (x.canal & 15)])
            {
                vus[static_cast<size_t> (x.canal & 15)] = true;
                ++canaux;
            }
    }
    std::vector<NotesDuRole> sortie;
    for (const auto& role : rolesRetouchables())
        sortie.push_back ({ role, {} });
    const auto rang = [&] (const std::string& role) -> int {
        for (size_t k = 0; k < sortie.size(); ++k)
            if (sortie[k].role == role)
                return static_cast<int> (k);
        return -1;
    };
    const std::string defaut = roleRetouchable (parDefaut) ? std::string (parDefaut) : std::string ("melodie");
    for (const auto& x : clip.notes)
    {
        std::string role;
        if (x.piste >= 0 && x.piste < static_cast<int> (nomme.size()))
            role = nomme[static_cast<size_t> (x.piste)];
        if (role.empty() && canaux > 1)
            role = parCanal[static_cast<size_t> (x.canal & 15)];
        if (role.empty())
            role = parDefaut == "fx" ? std::string ("fx") : defaut;
        if (role == "fx") // etape CF : une piste FX (nom, canal 8, ou le clip du pupitre FX) n'est retouchee nulle part
            continue;
        sortie[static_cast<size_t> (rang (role))].notes.push_back (x);
    }
    sortie.erase (std::remove_if (sortie.begin(), sortie.end(), [] (const NotesDuRole& r) { return r.notes.empty(); }), sortie.end());
    return sortie;
}

AccordReconnu reconnaitreAccord (const Systeme& s, const std::vector<Degre>& mode, int tonique,
                                 const std::vector<std::pair<int, double>>& sons, int basse)
{
    AccordReconnu r;
    const int periode = s.periode > 0 ? s.periode : 12;
    std::vector<double> poids (static_cast<size_t> (periode), 0.0);
    double total = 0.0;
    int grave = 999;
    for (const auto& [h, w] : sons)
    {
        if (! (w > 0.0))
            continue;
        poids[static_cast<size_t> (s.classe (h - tonique))] += w; // relatif a la tonique
        total += w;
        grave = std::min (grave, h);
    }
    if (! (total > 0.0))
        return r;
    // basse -2 : aucune basse jouee dans ces sons (la basse est un autre role) : etat fondamental, sans contrainte.
    const bool libre = basse == -2;
    if (basse < 0)
        basse = grave;
    const int basseRel = libre ? -1 : s.classe (basse - tonique);
    r.basse = libre ? -1 : s.classe (basse);
    for (int k = 0; k < periode; ++k)
        if (poids[static_cast<size_t> (k)] > 0.0)
            r.classes.push_back (s.classe (k + tonique));
    std::sort (r.classes.begin(), r.classes.end());

    std::vector<bool> duMode (static_cast<size_t> (periode), false);
    for (const auto& d : mode)
        duMode[static_cast<size_t> (s.classeRelative (d))] = true;

    // Note de chaque candidat ; a egalite : fondamentale a la basse, du mode, moins de sons, moins d'alterations, ordre fixe.
    struct Note
    {
        double score = -1.0e300;
        int fondBasse = 0, diat = 0, sons = 0, alter = 0;
        bool meilleur (const Note& o) const
        {
            if (std::abs (score - o.score) > 1.0e-9)
                return score > o.score;
            if (fondBasse != o.fondBasse)
                return fondBasse > o.fondBasse;
            if (diat != o.diat)
                return diat > o.diat;
            if (sons != o.sons)
                return sons < o.sons;
            return alter < o.alter;
        }
    };
    Note meilleure;
    bool trouve = false;
    // Les sons absents coutent la moitie du poids moyen d'un son present (une quinte omise reste reconnaissable).
    int presents = 0;
    for (double w : poids)
        presents += w > 0.0 ? 1 : 0;
    const double absent = 0.5 * total / std::max (1, presents);
    for (int nominal = 0; nominal < s.nominaux(); ++nominal)
        for (int alteration = -1; alteration <= 1; ++alteration)
            for (int q = 0; q < static_cast<int> (s.qualites.size()); ++q)
            {
                Accord a;
                a.fondamentale = { nominal, alteration };
                a.qualite = q;
                if (! accordValide (s, a))
                    continue;
                const auto classes = classesAccord (s, a);
                if (classes.empty())
                    continue;
                std::vector<bool> dedans (static_cast<size_t> (periode), false);
                for (int c : classes)
                    dedans[static_cast<size_t> (s.classe (c))] = true;
                if (! libre && ! dedans[static_cast<size_t> (basseRel)])
                    continue; // la basse jouee est un son de l'accord (sinon ce n'est pas un renversement de lui)
                Note n;
                n.score = 0.0;
                for (int k = 0; k < periode; ++k)
                {
                    const double w = poids[static_cast<size_t> (k)];
                    if (dedans[static_cast<size_t> (k)])
                        n.score += w > 0.0 ? w : -absent;
                    else
                        n.score -= w;
                }
                n.fondBasse = libre || s.classe (classes.front()) == basseRel ? 1 : 0;
                n.diat = 1;
                for (int c : classes)
                    n.diat = n.diat && duMode[static_cast<size_t> (s.classe (c))] ? 1 : 0;
                n.sons = static_cast<int> (classes.size());
                n.alter = 0;
                if (trouve && n.score < meilleure.score - 1.0e-9)
                    continue; // la note d'abord : inutile d'ecrire un accord moins bon
                // Le renversement qui met la basse jouee au grave.
                Accord b = a;
                bool place = false;
                for (int inv = 0; inv < n.sons && ! place; ++inv)
                {
                    b.renversement = inv;
                    if (! accordValide (s, b))
                        break;
                    const auto cb = classesAccord (s, b);
                    place = ! cb.empty() && (libre ? inv == 0 : s.classe (cb.front()) == basseRel);
                }
                if (! place)
                    continue;
                const auto texte = ecrireAccord (s, mode, b);
                if (texte.empty())
                    continue;
                // Moins d'alterations ecrites : sol majeur en la mineur s'ecrit VII, pas ##VI.
                for (char ch : texte)
                    n.alter += ch == '#' || ch == 'b' ? 1 : 0;
                if (trouve && ! n.meilleur (meilleure))
                    continue;
                meilleure = n;
                trouve = true;
                r.accord = b;
                r.chiffrage = texte;
                r.diatonique = n.diat != 0;
                double explique = 0.0;
                for (int k = 0; k < periode; ++k)
                    if (dedans[static_cast<size_t> (k)])
                        explique += poids[static_cast<size_t> (k)];
                r.part = explique / total;
            }
    return r;
}

std::vector<AccordReconnu> reconnaitreAccords (const Systeme& s, const std::vector<Degre>& mode, int tonique,
                                               const std::vector<NoteClip>& notes, int cases, double noiresParCase,
                                               const std::vector<NoteClip>& ligneBasse, bool basseAilleurs)
{
    std::vector<AccordReconnu> sortie;
    if (cases <= 0 || ! (noiresParCase > 0.0))
        return sortie;
    for (int k = 0; k < cases; ++k)
    {
        const double a = k * noiresParCase, b = a + noiresParCase;
        std::vector<std::pair<int, double>> sons;
        // La basse : la plus grave des notes qui sonnent au debut de la case ou y attaquent dans son premier huitieme (une
        // basse qui marche ou alterne fondamentale et quinte commence par la fondamentale) ; sinon la plus grave.
        int basse = 999, grave = 999;
        for (const auto& x : notes)
        {
            const double dur = std::min (b, x.fin) - std::max (a, x.debut);
            if (dur <= eps)
                continue;
            sons.push_back ({ x.hauteur, dur });
            grave = std::min (grave, x.hauteur);
            if (x.debut <= a + noiresParCase / 8.0 + eps)
                basse = std::min (basse, x.hauteur);
        }
        if (basse == 999)
            basse = grave;
        int jouee = 999;
        for (const auto& x : ligneBasse)
            if (x.debut <= a + noiresParCase / 8.0 + eps && x.fin > a + eps)
                jouee = std::min (jouee, x.hauteur);
        if (jouee != 999)
        {
            sons.push_back ({ jouee, noiresParCase / 2.0 });
            basse = jouee;
        }
        else if (basseAilleurs)
            basse = -2;
        sortie.push_back (reconnaitreAccord (s, mode, tonique, sons, basse == 999 ? -1 : basse));
    }
    return sortie;
}

namespace
{
bool& rolePose (Roles& r, std::string_view role)
{
    if (role == "basse") return r.basse;
    if (role == "arpege") return r.arpege;
    if (role == "melodie") return r.melodie;
    if (role == "nappe") return r.nappe;
    if (role == "contrechant") return r.contrechant;
    return r.batterie;
}

double noiresDeCase (const Recette& r) { return static_cast<double> (r.temps) / std::max (1, r.accordsParMesure); }
}

RetoucheFaite retoucherLigne (const Base&, Recette& rec, std::string_view role, const std::vector<NoteClip>& notes, double longueur)
{
    RetoucheFaite f;
    if (! roleRetouchable (role) || role == "accords")
    {
        f.erreur = "role \"" + std::string (role) + "\" : attendu basse, arpege, melodie, nappe, contrechant ou batterie (les accords : retoucherAccords)";
        return f;
    }
    if (notes.empty())
    {
        f.erreur = "role \"" + std::string (role) + "\" : le clip n'a aucune note";
        return f;
    }
    if (notes.size() > notesRetoucheMax)
    {
        f.erreur = "role \"" + std::string (role) + "\" : " + std::to_string (notes.size()) + " notes, " + std::to_string (notesRetoucheMax) + " au plus";
        return f;
    }
    const double facteur = facteurMesure (rec) > 0.0 ? facteurMesure (rec) : 1.0;
    Retouche t;
    t.role = std::string (role);
    t.longueur = longueur > 0.0 ? longueur / facteur : 0.0;
    for (const auto& x : notes)
    {
        NoteRythmee n;
        n.debut = x.debut / facteur;
        n.fin = x.fin / facteur;
        n.hauteur = std::clamp (x.hauteur, 0, 127);
        // La force de la recette : l'export joue velocite x force / 85 ; on prend la plus petite force qui redonne la
        // velocite du clip (meme fichier a l'aller-retour).
        const int vel = std::clamp (rec.velocite, 1, 127);
        n.force = std::clamp ((std::clamp (x.force, 1, 127) * forceAttaque + vel - 1) / vel, 1, 127);
        if (t.longueur > 0.0 && n.debut >= t.longueur - eps)
            continue; // au-dela de la boucle
        if (t.longueur > 0.0)
            n.fin = std::min (n.fin, t.longueur);
        t.notes.push_back (n);
    }
    std::stable_sort (t.notes.begin(), t.notes.end(), [] (const NoteRythmee& a, const NoteRythmee& b) {
        return std::tie (a.debut, a.hauteur) < std::tie (b.debut, b.hauteur);
    });
    f.notes = static_cast<int> (t.notes.size());
    if (f.notes == 0)
    {
        f.erreur = "role \"" + std::string (role) + "\" : aucune note dans la boucle";
        return f;
    }
    rec.retouches.erase (std::remove_if (rec.retouches.begin(), rec.retouches.end(), [&] (const Retouche& x) { return x.role == role; }),
                         rec.retouches.end());
    rec.retouches.push_back (std::move (t));
    auto& pose = rolePose (rec.roles, role);
    if (! pose)
        f.remarques.push_back ("role " + std::string (role) + " pose par la retouche");
    pose = true;
    f.remarques.push_back (std::to_string (f.notes) + " notes du clip deviennent la ligne " + std::string (role));
    return f;
}

RetoucheFaite retoucherAccords (const Base& base, Recette& rec, const Composition& c, const std::vector<NoteClip>& notes,
                                const std::vector<NoteClip>& basse)
{
    RetoucheFaite f;
    const Mode* m = base.mode (rec.mode);
    const Systeme* s = m != nullptr ? base.systeme (m->systeme) : nullptr;
    const auto ton = s != nullptr ? s->lireNote (rec.tonique) : std::nullopt;
    if (! c || s == nullptr || ! ton || c.sectionDe.size() != c.accords.size())
    {
        f.erreur = "accords : la composition de la recette manque";
        return f;
    }
    for (size_t i = 0; i < rec.sections.size(); ++i)
        if (rec.sections[i].module)
        {
            f.erreur = "accords : la section \"" + rec.sections[i].nom + "\" module (ses cases de passage se calculent) : retouche refusee";
            return f;
        }
    if (notes.empty())
    {
        f.erreur = "accords : le clip n'a aucune note";
        return f;
    }
    const double facteur = facteurMesure (rec) > 0.0 ? facteurMesure (rec) : 1.0;
    std::vector<NoteClip> grille = notes;
    double fin = 0.0;
    for (auto& x : grille)
    {
        x.debut /= facteur;
        x.fin /= facteur;
        fin = std::max (fin, x.fin);
    }
    const double npc = noiresDeCase (rec);
    const int total = static_cast<int> (c.accords.size());
    const int couvertes = std::min (total, static_cast<int> (std::ceil (fin / npc - 1.0e-6)));
    std::vector<NoteClip> basseGrille = basse;
    for (auto& x : basseGrille)
    {
        x.debut /= facteur;
        x.fin /= facteur;
    }
    // Une basse posee joue a part : sans sa ligne dans le clip, le grave des accords n'est pas la basse (etat fondamental).
    const int premiere = premiereVoixAccords (c);
    const bool basseAilleurs = rec.roles.basse;
    const auto reconnus = reconnaitreAccords (*s, m->degres, s->classeNote (*ton), grille, couvertes, npc, basseGrille, basseAilleurs);
    const int nbVoix = c.realisation.voix;

    Recette r = rec;
    // Debut de chaque section, en cases ; cycle ecrit (une case par accord), "?" la ou la recette laisse libre.
    std::vector<int> debut (rec.sections.size(), -1);
    for (int k = 0; k < total; ++k)
        if (debut[static_cast<size_t> (c.sectionDe[static_cast<size_t> (k)])] < 0)
            debut[static_cast<size_t> (c.sectionDe[static_cast<size_t> (k)])] = k;
    std::vector<std::vector<bool>> pose (rec.sections.size());
    for (size_t i = 0; i < r.sections.size(); ++i)
    {
        const auto cycle = demandeDe (rec, i).cases;
        r.sections[i].progression = cycle;
        pose[i].assign (cycle.size(), false);
    }
    std::vector<NoteImposee> imposees, hautes;
    int divergentes = 0;
    for (const auto& ni : rec.imposees) // les notes imposees hors du clip restent
        if (ni.accord >= couvertes)
        {
            imposees.push_back (ni);
            hautes.push_back (ni);
        }
    for (int k = 0; k < couvertes; ++k)
    {
        const auto& a = reconnus[static_cast<size_t> (k)];
        if (a.chiffrage.empty())
            continue;
        const auto sec = static_cast<size_t> (c.sectionDe[static_cast<size_t> (k)]);
        auto& prog = r.sections[sec].progression;
        if (prog.empty())
            continue;
        const auto j = static_cast<size_t> ((k - debut[sec]) % static_cast<int> (prog.size()));
        if (! pose[sec][j])
        {
            prog[j] = a.chiffrage;
            pose[sec][j] = true;
            ++f.casesReconnues;
        }
        else if (prog[j] != a.chiffrage)
        {
            // Un autre passage du cycle joue un autre accord : le premier fait foi, ses notes ne s'imposent pas ici.
            ++divergentes;
            continue;
        }
        // Les notes qui sonnent au debut de la case (ou attaquent dans son premier huitieme) et sont des sons de l'accord.
        // Seulement les sons de l'accord reconnu : une note etrangere (passage, retard) ne s'impose pas.
        const double t0 = k * npc;
        std::vector<bool> son (static_cast<size_t> (std::max (1, s->periode)), false);
        for (int v : classesAccord (*s, a.accord))
            son[static_cast<size_t> (s->classe (v + s->classeNote (*ton)))] = true;
        std::vector<int> hauteurs;
        for (const auto& x : grille)
            if (x.debut <= t0 + npc / 8.0 + eps && x.fin > t0 + eps && son[static_cast<size_t> (s->classe (x.hauteur))]
                && std::find (hauteurs.begin(), hauteurs.end(), x.hauteur) == hauteurs.end())
                hauteurs.push_back (x.hauteur);
        // Chaque note a sa voix, de la plus haute vers le bas (la voix grave reste a la basse quand elle est posee).
        std::sort (hauteurs.begin(), hauteurs.end());
        const int place = std::max (0, nbVoix - premiere);
        if (static_cast<int> (hauteurs.size()) > place)
            hauteurs.erase (hauteurs.begin(), hauteurs.begin() + (static_cast<long> (hauteurs.size()) - place));
        for (size_t v = 0; v < hauteurs.size(); ++v)
            imposees.push_back ({ k, nbVoix - static_cast<int> (hauteurs.size()) + static_cast<int> (v), hauteurs[v] });
        if (! hauteurs.empty())
            hautes.push_back ({ k, nbVoix - 1, hauteurs.back() });
    }
    if (f.casesReconnues == 0)
    {
        f.erreur = "accords : aucun accord reconnu dans le clip";
        return f;
    }
    if (divergentes > 0)
        f.remarques.push_back (std::to_string (divergentes) + " cases jouent un autre accord qu'au premier passage du cycle : le premier passage fait foi");
    f.notes = static_cast<int> (notes.size());
    const auto essayer = [&] (const std::vector<NoteImposee>& liste) {
        Recette e = r;
        e.imposees = liste;
        return static_cast<bool> (composer (base, e));
    };
    {
        Recette e = r;
        e.imposees.clear();
        if (const auto sans = composer (base, e); ! sans)
        {
            f.erreur = "accords : la progression reconnue ne se compose pas (" + sans.erreur + ")";
            return f;
        }
    }
    if (essayer (imposees))
        r.imposees = imposees;
    else if (essayer (hautes))
    {
        r.imposees = hautes;
        f.remarques.push_back ("la conduite ne tient pas toutes les notes du clip : seule la note haute de chaque case est imposee");
    }
    else
    {
        r.imposees.clear();
        for (const auto& ni : rec.imposees)
            if (ni.accord >= couvertes)
                r.imposees.push_back (ni);
        if (! essayer (r.imposees))
            r.imposees.clear();
        f.remarques.push_back ("la conduite ne tient pas les notes du clip : seuls les accords sont gardes");
    }
    f.imposees = 0;
    for (const auto& ni : r.imposees)
        f.imposees += ni.accord < couvertes ? 1 : 0;
    f.remarques.insert (f.remarques.begin(), std::to_string (f.casesReconnues) + " cases reconnues sur " + std::to_string (couvertes)
                                                 + ", " + std::to_string (f.imposees) + " notes imposees");
    rec = std::move (r);
    return f;
}

bool appliquerRetouche (const Recette& rec, std::string_view role, double longueurPiece, std::vector<NoteRythmee>& ligne,
                        std::vector<std::string>& raisons)
{
    const Retouche* t = nullptr;
    for (const auto& x : rec.retouches)
        if (x.role == role)
            t = &x;
    if (t == nullptr)
        return false;
    ligne.clear();
    raisons.clear();
    const double boucle = t->longueur > 0.0 ? std::max (t->longueur, 1.0) : longueurPiece; // au moins une noire
    if (! (boucle > 0.0))
        return true;
    constexpr size_t produitesMax = 65536; // une recette ecrite a la main ne fait pas exploser la memoire
    for (int tour = 0; tour * boucle < longueurPiece - eps && tour < 4096; ++tour)
        for (const auto& n : t->notes)
        {
            if (ligne.size() >= produitesMax)
                return true;
            NoteRythmee x = n;
            x.debut += tour * boucle;
            x.fin = std::min (x.fin + tour * boucle, longueurPiece);
            if (x.debut >= longueurPiece - eps || x.fin <= x.debut + eps)
                continue;
            ligne.push_back (x);
            raisons.push_back ("retouche : note du clip");
        }
    return true;
}
}
