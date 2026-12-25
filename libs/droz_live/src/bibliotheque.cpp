#include <droz/bibliotheque.h>
#include <droz/univers.h>
#include <droz/jeu.h>

#include <algorithm>
#include <cmath>
#include <cctype>
#include <chrono>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <system_error>

namespace droz::biblio
{
namespace
{
const char* const entete = "droz-preset 1";
const char* const dossierATrier = "A trier";

fs::path depuisUtf8 (const std::string& s) { return fs::path (std::u8string (s.begin(), s.end())); }
std::string versUtf8 (const fs::path& p)
{
    const auto u = p.u8string();
    return std::string (u.begin(), u.end());
}

int64_t maintenant()
{
    return std::chrono::duration_cast<std::chrono::seconds> (std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string uneLigne (std::string s)
{
    for (auto& c : s)
        if (c == '\n' || c == '\r')
            c = ' ';
    return s;
}

std::string joindre (const std::vector<std::string>& v, char sep)
{
    std::string r;
    for (size_t i = 0; i < v.size(); ++i)
    {
        if (i > 0)
            r += sep;
        r += v[i];
    }
    return r;
}

std::vector<std::string> couper (const std::string& s, char sep)
{
    std::vector<std::string> r;
    std::string cur;
    for (char c : s)
    {
        if (c == sep)
        {
            r.push_back (cur);
            cur.clear();
        }
        else
            cur += c;
    }
    r.push_back (cur);
    return r;
}

std::string nettoyerEtiquette (std::string e)
{
    for (auto& c : e)
        if (c == ',' || c == '\n' || c == '\r')
            c = ' ';
    while (! e.empty() && e.front() == ' ')
        e.erase (e.begin());
    while (! e.empty() && e.back() == ' ')
        e.pop_back();
    return e;
}

/** Nom de fichier sur : pas de / \ : * ? " < > |, pas plus de 48 octets (sans couper un caractere UTF-8). */
std::string nomDeFichier (const std::string& nom)
{
    std::string r;
    for (unsigned char c : nom)
    {
        if (c < 32 || std::string ("/\\:*?\"<>|").find ((char) c) != std::string::npos)
            r += '_';
        else
            r += (char) c;
    }
    if (r.size() > 48)
    {
        size_t n = 48;
        while (n > 0 && (((unsigned char) r[n]) & 0xC0) == 0x80)
            --n;
        r.resize (n);
    }
    while (! r.empty() && (r.back() == ' ' || r.back() == '.'))
        r.pop_back();
    return r.empty() ? std::string ("preset") : r;
}

std::string lireFichier (const fs::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

bool ecrireFichier (const fs::path& p, const std::string& texte)
{
    std::error_code ec;
    fs::create_directories (p.parent_path(), ec);
    const auto tmp = p.parent_path() / (p.filename().string() + ".tmp");
    {
        std::ofstream f (tmp, std::ios::binary | std::ios::trunc);
        f << texte;
        if (! f)
            return false;
    }
    fs::rename (tmp, p, ec);
    if (ec)
    {
        fs::remove (p, ec);
        fs::rename (tmp, p, ec);
    }
    return ! ec;
}

std::mutex verrouUsine;
std::vector<Preset>& usine()
{
    static std::vector<Preset> u;
    return u;
}

fs::path fichierRacine() { return univers::dossierDroz() / "Bibliotheque.txt"; }

fs::path dossierDocuments()
{
#if defined(_WIN32)
    if (const char* u = std::getenv ("USERPROFILE"); u != nullptr && *u != 0)
        return fs::path (u) / "Documents";
#else
    if (const char* h = std::getenv ("HOME"); h != nullptr && *h != 0)
        return fs::path (h) / "Documents";
#endif
    return univers::dossierDroz();
}

void lireDossier (const fs::path& d, std::vector<Preset>& out)
{
    std::error_code ec;
    if (! fs::is_directory (d, ec))
        return;
    for (auto it = fs::recursive_directory_iterator (d, fs::directory_options::skip_permission_denied, ec);
         ! ec && it != fs::recursive_directory_iterator(); it.increment (ec))
    {
        if (! it->is_regular_file (ec) || it->path().extension() != ".droz")
            continue;
        if (auto p = lireTexte (lireFichier (it->path())))
        {
            p->fichier = it->path();
            out.push_back (std::move (*p));
        }
    }
}

/** Le fichier d'un preset sur disque (bibliotheque seulement, pas les copies emportees). */
std::optional<Preset> surDisque (const std::string& id)
{
    std::vector<Preset> tous;
    lireDossier (racine(), tous);
    for (auto& p : tous)
        if (p.id == id)
            return p;
    return std::nullopt;
}

bool modifier (const std::string& id, auto&& f)
{
    auto p = surDisque (id);
    if (! p)
        return false;
    const auto ancien = p->fichier;
    f (*p);
    if (! enregistrer (*p))
        return false;
    std::error_code ec;
    if (ancien != p->fichier)
        fs::remove (ancien, ec);
    return true;
}

std::string pourcent (const std::string& s)
{
    static const char* hex = "0123456789ABCDEF";
    std::string r;
    for (unsigned char c : s)
    {
        if (c == '%' || c == '|' || c == '\n' || c == '\r' || c == '@' || c == '"' || c == '<' || c == '>' || c == '&')
        {
            r += '%';
            r += hex[c >> 4];
            r += hex[c & 15];
        }
        else
            r += (char) c;
    }
    return r;
}

std::string depourcent (const std::string& s)
{
    std::string r;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '%' && i + 2 < s.size())
        {
            r += (char) std::strtol (s.substr (i + 1, 2).c_str(), nullptr, 16);
            i += 2;
        }
        else
            r += s[i];
    }
    return r;
}

bool estHex (char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }

int entier (const std::string& s, int defaut)
{
    try
    {
        return s.empty() ? defaut : std::stoi (s);
    }
    catch (...)
    {
        return defaut;
    }
}

int64_t entier64 (const std::string& s)
{
    try
    {
        return s.empty() ? 0 : std::stoll (s);
    }
    catch (...)
    {
        return 0;
    }
}

double reel (const std::string& s, double defaut)
{
    try
    {
        return s.empty() ? defaut : std::stod (s);
    }
    catch (...)
    {
        return defaut;
    }
}

/** Lignes "cle=valeur" d'un contenu simple. */
std::map<std::string, std::string> cles (const std::string& contenu)
{
    std::map<std::string, std::string> r;
    std::istringstream s (contenu);
    std::string l;
    while (std::getline (s, l))
    {
        if (! l.empty() && l.back() == '\r')
            l.pop_back();
        const auto eg = l.find ('=');
        if (eg != std::string::npos)
            r[l.substr (0, eg)] = l.substr (eg + 1);
    }
    return r;
}

std::vector<std::string> lignes (const std::string& contenu)
{
    std::vector<std::string> r;
    std::istringstream s (contenu);
    std::string l;
    while (std::getline (s, l))
    {
        if (! l.empty() && l.back() == '\r')
            l.pop_back();
        r.push_back (l);
    }
    return r;
}
} // namespace

//==============================================================================
const char* idType (Type t) noexcept
{
    switch (t)
    {
        case Type::reglages: return "reglages";
        case Type::motifs: return "motifs";
        case Type::sons: return "sons";
        case Type::kit: return "kit";
    }
    return "motifs";
}

const char* nomType (Type t) noexcept
{
    switch (t)
    {
        case Type::reglages: return "R\xc3\xa9glages";
        case Type::motifs: return "Motifs";
        case Type::sons: return "Sons";
        case Type::kit: return "Kits";
    }
    return "Motifs";
}

std::optional<Type> typeDepuisId (const std::string& id)
{
    for (int i = 0; i < nombreTypes; ++i)
        if (id == idType ((Type) i))
            return (Type) i;
    return std::nullopt;
}

const char* idOrigine (Origine o) noexcept
{
    switch (o)
    {
        case Origine::droz: return "droz";
        case Origine::mes: return "mes";
        case Origine::collectif: return "collectif";
    }
    return "mes";
}

const std::vector<SousCategorie>& sousCategories()
{
    static const std::vector<SousCategorie> liste = {
        { sc::jeu, "Jeu", Type::reglages },
        { sc::trajectoire, "Trajectoire", Type::reglages },
        { sc::regles, "R\xc3\xa8gles", Type::reglages },
        { sc::role, "R\xc3\xb4le", Type::reglages },
        { sc::evolution, "\xc3\x89volution", Type::reglages },
        { sc::rythme, "Rythme", Type::motifs },
        { sc::phrase, "Phrase", Type::motifs },
        { sc::harmonie, "Harmonie", Type::motifs },
        { sc::courbe, "Courbe", Type::motifs },
        { sc::faisceau, "Faisceau", Type::motifs },
        { sc::fiche, "Fiche son", Type::sons },
        { sc::son, "Son Droz", Type::sons },
        { sc::kit, "Kit", Type::kit },
    };
    return liste;
}

std::vector<SousCategorie> sousCategoriesDe (Type t)
{
    std::vector<SousCategorie> r;
    for (const auto& s : sousCategories())
        if (s.type == t)
            r.push_back (s);
    return r;
}

const SousCategorie* sousCategorie (const std::string& id)
{
    for (const auto& s : sousCategories())
        if (id == s.id)
            return &s;
    return nullptr;
}

bool Preset::aEtiquette (const std::string& e) const
{
    const auto cible = pli (e);
    return std::any_of (etiquettes.begin(), etiquettes.end(), [&] (const std::string& x) { return pli (x) == cible; });
}

std::string nouvelId()
{
    static std::mutex m;
    static std::mt19937_64 gen ([] {
        std::random_device rd;
        return ((uint64_t) rd() << 32) ^ rd() ^ (uint64_t) std::chrono::high_resolution_clock::now().time_since_epoch().count();
    }());
    std::lock_guard<std::mutex> l (m);
    char t[17];
    std::snprintf (t, sizeof t, "%016llx", (unsigned long long) gen());
    return t;
}

//==============================================================================
std::string ecrireTexte (const Preset& p)
{
    std::string s = entete;
    s += '\n';
    auto ligne = [&] (const char* k, const std::string& v) { s += k; s += '='; s += uneLigne (v); s += '\n'; };
    ligne ("id", p.id);
    ligne ("type", idType (p.type));
    ligne ("sous_categorie", p.sousCat);
    ligne ("nom", p.nom);
    ligne ("plugin", p.plugin);
    ligne ("format", p.format);
    ligne ("version", p.version);
    ligne ("origine", idOrigine (p.origine));
    std::vector<std::string> e;
    for (const auto& x : p.etiquettes)
        if (auto n = nettoyerEtiquette (x); ! n.empty())
            e.push_back (n);
    ligne ("etiquettes", joindre (e, ','));
    ligne ("etoiles", std::to_string (std::clamp (p.etoiles, 0, 3)));
    ligne ("couleur", std::to_string (p.couleur));
    ligne ("a_trier", p.aTrier ? "1" : "0");
    ligne ("cree", std::to_string (p.cree));
    ligne ("modifie", std::to_string (p.modifie));
    s += "---\n";
    s += p.contenu;
    return s;
}

std::optional<Preset> lireTexte (const std::string& texte)
{
    std::istringstream in (texte);
    std::string l;
    if (! std::getline (in, l))
        return std::nullopt;
    if (! l.empty() && l.back() == '\r')
        l.pop_back();
    if (l.rfind ("droz-preset ", 0) != 0)
        return std::nullopt;

    Preset p;
    bool corps = false;
    while (std::getline (in, l))
    {
        if (! l.empty() && l.back() == '\r')
            l.pop_back();
        if (l == "---")
        {
            corps = true;
            break;
        }
        const auto eg = l.find ('=');
        if (eg == std::string::npos)
            continue;
        const auto k = l.substr (0, eg), v = l.substr (eg + 1);
        if (k == "id") p.id = v;
        else if (k == "type") p.type = typeDepuisId (v).value_or (Type::motifs);
        else if (k == "sous_categorie") p.sousCat = v;
        else if (k == "nom") p.nom = v;
        else if (k == "plugin") p.plugin = v;
        else if (k == "format") p.format = v;
        else if (k == "version") p.version = v;
        else if (k == "origine") p.origine = v == "droz" ? Origine::droz : v == "collectif" ? Origine::collectif : Origine::mes;
        else if (k == "etiquettes")
        {
            for (auto& e : couper (v, ','))
                if (auto n = nettoyerEtiquette (e); ! n.empty())
                    p.etiquettes.push_back (n);
        }
        else if (k == "etoiles") p.etoiles = std::clamp (entier (v, 0), 0, 3);
        else if (k == "couleur") p.couleur = entier (v, -1);
        else if (k == "a_trier") p.aTrier = v == "1";
        else if (k == "cree") p.cree = entier64 (v);
        else if (k == "modifie") p.modifie = entier64 (v);
    }
    if (p.id.empty())
        return std::nullopt;
    if (corps)
    {
        const auto pos = in.tellg();
        if (pos >= 0)
            p.contenu = texte.substr ((size_t) pos);
    }
    if (p.sousCat.empty() && p.type == Type::kit)
        p.sousCat = sc::kit;
    return p;
}

//==============================================================================
fs::path racine()
{
    if (const char* t = std::getenv ("DROZ_DONNEES"); t != nullptr && *t != 0)
    {
        std::error_code ec;
        if (! fs::exists (fichierRacine(), ec))
            return fs::path (t) / "Bibliotheque";
    }
    const auto texte = lireFichier (fichierRacine());
    auto ligne = lignes (texte);
    if (! ligne.empty() && ! ligne[0].empty())
        return depuisUtf8 (ligne[0]);
    return dossierDocuments() / "Droz" / depuisUtf8 ("Biblioth\xc3\xa8que");
}

bool choisirRacine (const fs::path& dossier)
{
    std::error_code ec;
    fs::create_directories (dossier, ec);
    if (ec)
        return false;
    return ecrireFichier (fichierRacine(), versUtf8 (dossier) + "\n");
}

fs::path dossierDe (const Preset& p)
{
    if (p.aTrier)
        return racine() / dossierATrier;
    const auto* s = sousCategorie (p.sousCat);
    auto d = racine() / depuisUtf8 (nomType (p.type));
    if (p.type != Type::kit)
        d /= depuisUtf8 (s != nullptr ? s->nom : "Divers");
    return d;
}

bool enregistrer (Preset& p)
{
    if (p.lectureSeule())
        return false;
    if (p.id.empty())
        p.id = nouvelId();
    const auto t = maintenant();
    if (p.cree == 0)
        p.cree = t;
    p.modifie = t;
    if (p.nom.empty())
        p.nom = "Sans nom";

    const auto ancien = surDisque (p.id);
    const auto cible = dossierDe (p) / depuisUtf8 (nomDeFichier (p.nom) + "-" + p.id.substr (0, 6) + ".droz");
    if (! ecrireFichier (cible, ecrireTexte (p)))
        return false;
    std::error_code ec;
    if (ancien && ancien->fichier != cible)
        fs::remove (ancien->fichier, ec);
    p.fichier = cible;
    return true;
}

std::optional<Preset> capturer (Type type, const std::string& sousCat, const std::string& plugin, const std::string& fmt,
                                const std::string& contenu, std::vector<std::string> etiquettes, const std::string& nom)
{
    Preset p;
    p.type = type;
    p.sousCat = sousCat;
    p.plugin = plugin;
    p.format = fmt;
    p.contenu = contenu;
    p.etiquettes = std::move (etiquettes);
    p.aTrier = true;
    p.nom = nom;
    if (p.nom.empty())
    {
        const auto* s = sousCategorie (sousCat);
        const std::time_t t = (std::time_t) maintenant();
        char h[32] = {};
        if (const auto* tm = std::localtime (&t))
            std::strftime (h, sizeof h, " %d-%m %Hh%M", tm);
        p.nom = std::string (s != nullptr ? s->nom : "Capture") + h;
    }
    if (! enregistrer (p))
        return std::nullopt;
    return p;
}

std::vector<Preset> lister()
{
    std::vector<Preset> r;
    {
        std::lock_guard<std::mutex> l (verrouUsine);
        r = usine();
    }
    std::set<std::string> vus;
    for (const auto& p : r)
        vus.insert (p.id);

    std::vector<Preset> disque;
    lireDossier (racine(), disque);
    for (auto& p : disque)
        if (vus.insert (p.id).second)
            r.push_back (std::move (p));

    std::vector<Preset> emportes;
    lireDossier (dossierEmporte(), emportes);
    for (auto& p : emportes)
        if (vus.insert (p.id).second)
            r.push_back (std::move (p));
    return r;
}

std::optional<Preset> trouver (const std::string& id)
{
    if (id.empty())
        return std::nullopt;
    std::error_code ec;
    const auto copie = dossierEmporte() / (id + ".droz");
    if (fs::is_regular_file (copie, ec))
        if (auto p = lireTexte (lireFichier (copie)))
        {
            p->fichier = copie;
            return p;
        }
    if (auto p = surDisque (id))
        return p;
    std::lock_guard<std::mutex> l (verrouUsine);
    for (const auto& p : usine())
        if (p.id == id)
            return p;
    return std::nullopt;
}

bool supprimer (const std::string& id)
{
    auto p = surDisque (id);
    if (! p)
        return false;
    std::error_code ec;
    return fs::remove (p->fichier, ec);
}

bool renommer (const std::string& id, const std::string& nouveauNom)
{
    if (nouveauNom.empty())
        return false;
    return modifier (id, [&] (Preset& p) { p.nom = nouveauNom; });
}

bool ranger (const std::string& id)
{
    return modifier (id, [] (Preset& p) { p.aTrier = false; });
}

bool noter (const std::string& id, int etoiles)
{
    return modifier (id, [&] (Preset& p) { p.etoiles = std::clamp (etoiles, 0, 3); });
}

bool etiqueter (const std::string& id, const std::vector<std::string>& etiquettes)
{
    return modifier (id, [&] (Preset& p) { p.etiquettes = etiquettes; });
}

void ajouterUsine (Preset p)
{
    p.origine = Origine::droz;
    p.aTrier = false;
    std::lock_guard<std::mutex> l (verrouUsine);
    auto& u = usine();
    for (auto& x : u)
        if (x.id == p.id)
        {
            x = std::move (p);
            return;
        }
    u.push_back (std::move (p));
}

void viderUsine()
{
    std::lock_guard<std::mutex> l (verrouUsine);
    usine().clear();
}

//==============================================================================
std::string pli (const std::string& s)
{
    std::string r;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const unsigned char c = (unsigned char) s[i];
        if (c == 0xC3 && i + 1 < s.size())
        {
            const unsigned char d = (unsigned char) s[++i];
            const unsigned char b = d >= 0x80 && d <= 0x9F ? (unsigned char) (d + 0x20) : d; // majuscule -> minuscule
            char base = 0;
            if (b >= 0xA0 && b <= 0xA6) base = 'a';
            else if (b == 0xA7) base = 'c';
            else if (b >= 0xA8 && b <= 0xAB) base = 'e';
            else if (b >= 0xAC && b <= 0xAF) base = 'i';
            else if (b == 0xB1) base = 'n';
            else if (b >= 0xB2 && b <= 0xB6) base = 'o';
            else if (b >= 0xB9 && b <= 0xBC) base = 'u';
            else if (b == 0xBD || b == 0xBF) base = 'y';
            if (base != 0)
                r += base;
            else
            {
                r += (char) c;
                r += (char) d;
            }
        }
        else if (c == 0xC5 && i + 1 < s.size() && ((unsigned char) s[i + 1] == 0x92 || (unsigned char) s[i + 1] == 0x93))
        {
            r += "oe";
            ++i;
        }
        else if (c >= 'A' && c <= 'Z')
            r += (char) (c + 32);
        else
            r += (char) c;
    }
    return r;
}

int comparerNoms (const std::string& a, const std::string& b)
{
    const auto x = pli (a), y = pli (b);
    size_t i = 0, j = 0;
    while (i < x.size() && j < y.size())
    {
        if (std::isdigit ((unsigned char) x[i]) && std::isdigit ((unsigned char) y[j]))
        {
            size_t i2 = i, j2 = j;
            while (i2 < x.size() && std::isdigit ((unsigned char) x[i2])) ++i2;
            while (j2 < y.size() && std::isdigit ((unsigned char) y[j2])) ++j2;
            const auto nx = std::stoll (x.substr (i, std::min<size_t> (i2 - i, 17)));
            const auto ny = std::stoll (y.substr (j, std::min<size_t> (j2 - j, 17)));
            if (nx != ny)
                return nx < ny ? -1 : 1;
            i = i2;
            j = j2;
            continue;
        }
        if (x[i] != y[j])
            return (unsigned char) x[i] < (unsigned char) y[j] ? -1 : 1;
        ++i;
        ++j;
    }
    return x.size() - i == y.size() - j ? 0 : (x.size() - i < y.size() - j ? -1 : 1);
}

bool correspond (const Preset& p, const Filtre& f)
{
    if (f.aTrierSeulement && ! p.aTrier)
        return false;
    if (! f.aTrierSeulement && ! f.inclureATrier && p.aTrier)
        return false;
    if (f.type && p.type != *f.type)
        return false;
    if (! f.sousCat.empty() && p.sousCat != f.sousCat)
        return false;
    if (! f.plugin.empty() && p.plugin != f.plugin)
        return false;
    if (! f.format.empty() && p.format != f.format)
        return false;
    if (f.origine && p.origine != *f.origine)
        return false;
    if (p.etoiles < f.etoilesMin)
        return false;
    if (f.recentsSeulement)
    {
        const auto r = recents();
        if (std::find (r.begin(), r.end(), p.id) == r.end())
            return false;
    }
    for (const auto& e : f.etiquettes)
        if (! p.aEtiquette (e))
            return false;
    if (! f.texte.empty())
    {
        std::string foin = pli (p.nom);
        for (const auto& e : p.etiquettes)
            foin += " " + pli (e);
        for (const auto& mot : couper (pli (f.texte), ' '))
            if (! mot.empty() && foin.find (mot) == std::string::npos)
                return false;
    }
    return true;
}

std::vector<Preset> chercher (const Filtre& f)
{
    std::vector<Preset> r;
    for (auto& p : lister())
        if (correspond (p, f))
            r.push_back (std::move (p));
    std::stable_sort (r.begin(), r.end(), [] (const Preset& a, const Preset& b) {
        if (a.etoiles != b.etoiles)
            return a.etoiles > b.etoiles;
        if (a.modifie != b.modifie)
            return a.modifie > b.modifie;
        return comparerNoms (a.nom, b.nom) < 0;
    });
    if (f.recentsSeulement)
    {
        const auto ordre = recents();
        auto rang = [&] (const Preset& p) { return std::find (ordre.begin(), ordre.end(), p.id) - ordre.begin(); };
        std::stable_sort (r.begin(), r.end(), [&] (const Preset& a, const Preset& b) { return rang (a) < rang (b); });
    }
    return r;
}

std::vector<std::string> etiquettesConnues (const Filtre& f)
{
    Filtre g = f;
    g.etiquettes.clear();
    g.texte.clear();
    std::map<std::string, std::pair<int, std::string>> n;
    for (const auto& p : lister())
        if (correspond (p, g))
            for (const auto& e : p.etiquettes)
            {
                auto& x = n[pli (e)];
                if (x.first++ == 0)
                    x.second = e;
            }
    std::vector<std::pair<int, std::string>> v;
    for (auto& [k, x] : n)
        v.push_back ({ x.first, x.second });
    std::stable_sort (v.begin(), v.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<std::string> r;
    for (auto& x : v)
        r.push_back (x.second);
    return r;
}

//==============================================================================
std::string ecrireRef (const Ref& r)
{
    if (r.vide())
        return {};
    std::string s = "@" + r.id;
    if (r.fige || ! r.retouches.empty())
    {
        s += "|";
        s += r.fige ? "f" : "";
        s += "|" + pourcent (r.fige ? r.copie : std::string());
        s += "|" + pourcent (r.retouches);
    }
    return s;
}

Ref lireRef (const std::string& ligne)
{
    Ref r;
    if (ligne.empty() || ligne[0] != '@')
        return r;
    const auto morceaux = couper (ligne.substr (1), '|');
    r.id = morceaux[0];
    if (morceaux.size() >= 2)
        r.fige = morceaux[1] == "f";
    if (morceaux.size() >= 3)
        r.copie = depourcent (morceaux[2]);
    if (morceaux.size() >= 4)
        r.retouches = depourcent (morceaux[3]);
    if (! r.fige)
        r.copie.clear();
    return r;
}

std::optional<Preset> resoudre (const Ref& r)
{
    if (r.fige && ! r.copie.empty())
        if (auto p = lireTexte (r.copie))
            return p;
    if (auto p = trouver (r.id))
        return p;
    if (! r.copie.empty())
        return lireTexte (r.copie);
    return std::nullopt;
}

Ref figer (const Ref& r)
{
    Ref f = r;
    if (auto p = resoudre (r))
    {
        f.fige = true;
        f.copie = ecrireTexte (*p);
    }
    return f;
}

void Cadenas::basculer (Type t) noexcept
{
    if (t == Type::reglages) reglages = ! reglages;
    else if (t == Type::motifs) motifs = ! motifs;
    else if (t == Type::sons) sons = ! sons;
}

std::string Cadenas::texte() const
{
    std::string s;
    s += reglages ? 'R' : 'r';
    s += motifs ? 'M' : 'm';
    s += sons ? 'S' : 's';
    return s;
}

Cadenas Cadenas::depuisTexte (const std::string& t)
{
    Cadenas c;
    c.reglages = t.find ('R') != std::string::npos;
    c.motifs = t.find ('M') != std::string::npos;
    c.sons = t.find ('S') != std::string::npos;
    return c;
}

//==============================================================================
fs::path dossierEmporte() { return univers::dossierLive() / depuisUtf8 ("Biblioth\xc3\xa8que"); }

BilanEmporter emporter (const std::vector<std::string>& ids)
{
    BilanEmporter b;
    std::set<std::string> faits;
    std::vector<std::string> aFaire = ids;
    // Un kit emporte aussi ce qu'il reference.
    for (size_t i = 0; i < aFaire.size(); ++i)
    {
        const auto id = aFaire[i];
        if (id.empty() || ! faits.insert (id).second)
            continue;
        auto p = trouver (id);
        if (! p)
        {
            b.manquants.push_back (id);
            continue;
        }
        if (p->type == Type::kit)
            for (const auto& x : lireKit (p->contenu).ids)
                aFaire.push_back (x);
        if (ecrireFichier (dossierEmporte() / (id + ".droz"), ecrireTexte (*p)))
            ++b.copies;
    }
    return b;
}

std::vector<std::string> idsCites (const std::string& texte)
{
    std::vector<std::string> r;
    std::set<std::string> vus;
    for (size_t i = 0; i + 16 < texte.size(); ++i)
    {
        if (texte[i] != '@')
            continue;
        bool ok = true;
        for (size_t k = 1; k <= 16 && ok; ++k)
            ok = estHex (texte[i + k]);
        if (ok && (i + 17 >= texte.size() || ! estHex (texte[i + 17])))
        {
            auto id = texte.substr (i + 1, 16);
            if (vus.insert (id).second)
                r.push_back (id);
            i += 16;
        }
    }
    return r;
}

std::string avecExtension (std::string contenu, const std::string& cle, const std::string& valeur)
{
    if (! contenu.empty() && contenu.back() != '\n')
        contenu += '\n';
    return contenu + "x." + cle + "=" + pourcent (valeur) + "\n";
}

std::string lireExtension (const std::string& contenu, const std::string& cle)
{
    const auto k = cles (contenu);
    const auto it = k.find ("x." + cle);
    return it == k.end() ? std::string() : depourcent (it->second);
}

//==============================================================================
std::string ecrireKit (const Kit& k)
{
    std::string s = "ids=" + joindre (k.ids, ',') + "\n---\n" + k.plugin;
    return s;
}

Kit lireKit (const std::string& contenu)
{
    Kit k;
    const auto sep = contenu.find ("\n---\n");
    const auto tete = contenu.substr (0, sep);
    for (const auto& [c, v] : cles (tete))
        if (c == "ids")
            for (auto& id : couper (v, ','))
                if (! id.empty())
                    k.ids.push_back (id);
    if (sep != std::string::npos)
        k.plugin = contenu.substr (sep + 5);
    return k;
}

std::string ecrireCourbe (const courbes::Courbe& c, double longueurTemps, const std::string& famille)
{
    std::ostringstream s;
    s.imbue (std::locale::classic());
    s << "longueur=" << longueurTemps << "\n";
    if (! famille.empty())
        s << "famille=" << uneLigne (famille) << "\n";
    s << "points=";
    for (int i = 0; i < c.taille(); ++i)
    {
        const auto& p = c.point (i);
        if (i > 0)
            s << ';';
        s << p.x << ',' << p.y << ',' << p.tension << ',' << (int) p.type;
    }
    s << "\n";
    return s.str();
}

bool lireCourbe (const std::string& contenu, courbes::Courbe& c, double& longueurTemps, std::string* famille)
{
    const auto k = cles (contenu);
    const auto it = k.find ("points");
    if (it == k.end())
        return false;
    courbes::Courbe n;
    for (const auto& pt : couper (it->second, ';'))
    {
        const auto v = couper (pt, ',');
        if (v.size() < 2)
            continue;
        const int t = v.size() >= 4 ? entier (v[3], 0) : 0;
        n.ajouter ((float) reel (v[0], 0), (float) reel (v[1], 0), v.size() >= 3 ? (float) reel (v[2], 0) : 0.0f,
                   (courbes::Segment) std::clamp (t, 0, 2));
    }
    if (n.taille() == 0)
        return false;
    n.trier();
    c = n;
    longueurTemps = std::max (0.0625, reel (k.count ("longueur") ? k.at ("longueur") : "", 4.0));
    if (famille != nullptr)
        *famille = k.count ("famille") ? k.at ("famille") : std::string();
    return true;
}

std::string ecrireFaisceau (const std::vector<std::string>& courbes)
{
    std::string s;
    for (const auto& c : courbes)
        s += "courbe=" + pourcent (c) + "\n";
    return s;
}

std::vector<std::string> lireFaisceau (const std::string& contenu)
{
    std::vector<std::string> r;
    for (const auto& l : lignes (contenu))
        if (l.rfind ("courbe=", 0) == 0)
            r.push_back (depourcent (l.substr (7)));
    return r;
}

std::string ecrireRythme (const Rythme& r)
{
    std::string s = "pas_par_temps=" + std::to_string (r.pasParTemps) + "\ntemps_par_mesure=" + std::to_string (r.tempsParMesure) + "\n";
    for (const auto& p : r.pistes)
    {
        std::vector<std::string> v, pr;
        for (auto x : p.velocites)
            v.push_back (std::to_string ((int) x));
        for (auto x : p.probabilites)
            pr.push_back (std::to_string ((int) x));
        s += "piste=" + uneLigne (p.role) + "|" + std::to_string (p.note) + "|" + joindre (v, ',') + "|" + joindre (pr, ',') + "\n";
    }
    return s;
}

bool lireRythme (const std::string& contenu, Rythme& r)
{
    Rythme n;
    for (const auto& l : lignes (contenu))
    {
        if (l.rfind ("pas_par_temps=", 0) == 0) n.pasParTemps = std::clamp (entier (l.substr (14), 4), 1, 16);
        else if (l.rfind ("temps_par_mesure=", 0) == 0) n.tempsParMesure = std::clamp (entier (l.substr (17), 4), 1, 32);
        else if (l.rfind ("piste=", 0) == 0)
        {
            const auto m = couper (l.substr (6), '|');
            PisteRythme p;
            p.role = m[0];
            if (m.size() > 1) p.note = std::clamp (entier (m[1], -1), -1, 127);
            if (m.size() > 2 && ! m[2].empty())
                for (auto& x : couper (m[2], ','))
                    p.velocites.push_back ((uint8_t) std::clamp (entier (x, 0), 0, 127));
            if (m.size() > 3 && ! m[3].empty())
                for (auto& x : couper (m[3], ','))
                    p.probabilites.push_back ((uint8_t) std::clamp (entier (x, 100), 0, 100));
            n.pistes.push_back (std::move (p));
        }
    }
    if (n.pistes.empty())
        return false;
    r = std::move (n);
    return true;
}

namespace
{
constexpr int ticksHarmonie = 48; // par mesure : triolets de doubles croches compris
constexpr int dureeMaxHarmonie = 256; // doubles croches (16 mesures), borne contre un fichier abime

/** Durees d'une unite a l'autre, en arrondissant les positions et non chaque duree : trois tiers de mesure font
    5 + 6 + 5 = 16 doubles croches, la grille garde sa longueur. */
std::vector<int> convertirDurees (const std::vector<int>& d, int de, int vers)
{
    std::vector<int> r;
    int t = 0, ecrit = 0;
    for (const int x : d)
    {
        t += x;
        const int n = std::max (1, (t * vers + de / 2) / de - ecrit);
        ecrit += n;
        r.push_back (n);
    }
    return r;
}

bool lirePas (const std::map<std::string, std::string>& k, std::vector<boson::Accord>& g, int dureeMax)
{
    const auto it = k.find ("pas");
    if (it == k.end() || it->second.empty())
        return false;
    std::vector<boson::Accord> n;
    for (const auto& pas : couper (it->second, ';'))
    {
        const auto v = couper (pas, ',');
        if (v.size() < 5 || n.size() >= (size_t) boson::maxPas)
            continue;
        boson::Accord a;
        a.degre = (int8_t) std::clamp (entier (v[0], 1), 0, 7);
        a.alteration = (int8_t) std::clamp (entier (v[1], 0), -1, 1);
        a.qualite = (uint8_t) std::clamp (entier (v[2], 0), 0, 6);
        a.ajouts = (uint8_t) std::clamp (entier (v[3], 0), 0, 15);
        a.duree = (uint16_t) std::clamp (entier (v[4], 16), 1, dureeMax);
        a.tenu = (uint8_t) (v.size() > 5 && entier (v[5], 0) != 0 ? 1 : 0);
        a.octave = (int8_t) (v.size() > 6 ? std::clamp (entier (v[6], 0), -2, 2) : 0); // 25/12 : 7e champ, facultatif
        n.push_back (a);
    }
    if (n.empty())
        return false;
    g = std::move (n);
    return true;
}
} // namespace

std::string ecrireHarmonie (const std::vector<boson::Accord>& g, int parMesure)
{
    std::vector<int> durees;
    for (const auto& a : g)
        durees.push_back (a.duree);
    const auto seiziemes = convertirDurees (durees, parMesure, 16), exactes = convertirDurees (durees, parMesure, ticksHarmonie);
    std::string s = "pas=", ticks;
    for (size_t i = 0; i < g.size(); ++i)
    {
        const auto& a = g[i];
        if (i > 0)
        {
            s += ';';
            ticks += ',';
        }
        s += std::to_string ((int) a.degre) + "," + std::to_string ((int) a.alteration) + "," + std::to_string ((int) a.qualite) + ","
           + std::to_string ((int) a.ajouts) + "," + std::to_string (seiziemes[i]) + "," + std::to_string ((int) a.tenu);
        if (a.octave != 0)
            s += "," + std::to_string ((int) a.octave); // 25/12 : l'octave de l'accord, ecrite seulement si elle sert
        ticks += std::to_string (exactes[i]);
    }
    s += "\n";
    if (parMesure != 16)
        s += "ticks=" + ticks + "\n";
    return s;
}

bool lireHarmonie (const std::string& contenu, std::vector<boson::Accord>& g)
{
    return lirePas (cles (contenu), g, dureeMaxHarmonie);
}

bool lireHarmoniePreset (const Preset& p, std::vector<boson::Accord>& g, int parMesure)
{
    const auto k = cles (p.contenu);
    const auto it = k.find ("ticks");
    const bool enTicks = it == k.end() && p.plugin == "cosmogony"; // Cosmogony 0.8 et avant
    std::vector<boson::Accord> n;
    if (! lirePas (k, n, enTicks ? 3 * dureeMaxHarmonie : dureeMaxHarmonie))
        return false;
    const auto exacts = it != k.end() ? couper (it->second, ',') : std::vector<std::string>();
    const bool exact = exacts.size() == n.size();
    std::vector<int> durees;
    for (size_t i = 0; i < n.size(); ++i)
        durees.push_back (exact ? std::clamp (entier (exacts[i], ticksHarmonie), 1, 3 * dureeMaxHarmonie) : (int) n[i].duree);
    durees = convertirDurees (durees, exact || enTicks ? ticksHarmonie : 16, parMesure);
    for (size_t i = 0; i < n.size(); ++i)
        n[i].duree = (uint16_t) durees[i];
    g = std::move (n);
    return true;
}

std::string ecrirePhrase (const Phrase& p)
{
    std::string s = "longueur=" + std::to_string (p.longueur) + "\nnotes=";
    for (size_t i = 0; i < p.notes.size(); ++i)
    {
        const auto& n = p.notes[i];
        if (i > 0)
            s += ';';
        s += std::to_string (n.debut) + "," + std::to_string (n.duree) + "," + std::to_string (n.hauteur) + "," + std::to_string (n.velocite);
    }
    s += "\n";
    if (p.aContexte)
    {
        char m[8];
        std::snprintf (m, sizeof (m), "%03x", (unsigned) (p.contexte.masque & 0xfff));
        s += "tonique=" + std::to_string (((p.contexte.tonique % 12) + 12) % 12) + "\ngamme=" + m + "\n";
        s += "grille=";
        for (size_t i = 0; i < p.contexte.grille.size(); ++i)
        {
            const auto& a = p.contexte.grille[i];
            if (i > 0)
                s += ';';
            s += std::to_string (a.degre) + "," + std::to_string (a.alteration) + "," + std::to_string (a.qualite) + ","
                 + std::to_string (a.ajouts) + "," + std::to_string (a.duree) + "," + std::to_string (a.tenu);
        }
        s += "\n";
    }
    if (p.lecture != Lecture::accord)
        s += std::string ("lecture=") + idLecture (p.lecture) + "\n";
    if (! p.fonctions.empty())
        s += "fonctions=" + pourcent (p.fonctions) + "\n";
    return s;
}

bool lirePhrase (const std::string& contenu, Phrase& p)
{
    const auto k = cles (contenu);
    if (! k.count ("notes") && ! k.count ("fonctions"))
        return false;
    Phrase n;
    n.longueur = std::clamp (entier (k.count ("longueur") ? k.at ("longueur") : "", 16), 1, 1024);
    if (k.count ("notes") && ! k.at ("notes").empty())
        for (const auto& x : couper (k.at ("notes"), ';'))
        {
            const auto v = couper (x, ',');
            if (v.size() < 3)
                continue;
            NotePhrase np;
            np.debut = std::max (0, entier (v[0], 0));
            np.duree = std::max (1, entier (v[1], 1));
            np.hauteur = std::clamp (entier (v[2], 0), -96, 96);
            np.velocite = v.size() > 3 ? std::clamp (entier (v[3], 100), 1, 127) : 100;
            n.notes.push_back (np);
        }
    if (k.count ("fonctions"))
        n.fonctions = depourcent (k.at ("fonctions"));
    if (k.count ("tonique"))
    {
        n.aContexte = true;
        n.contexte.tonique = ((entier (k.at ("tonique"), 0) % 12) + 12) % 12;
        unsigned m = 0;
        if (k.count ("gamme") && std::sscanf (k.at ("gamme").c_str(), "%x", &m) == 1 && (m & 1u) != 0)
            n.contexte.masque = (uint16_t) (m & 0xfff);
        if (k.count ("grille") && ! k.at ("grille").empty())
            for (const auto& x : couper (k.at ("grille"), ';'))
            {
                const auto v = couper (x, ',');
                if (v.size() < 5 || n.contexte.grille.size() >= (size_t) boson::maxPas)
                    continue;
                boson::Accord a;
                a.degre = (int8_t) std::clamp (entier (v[0], 1), 0, 7);
                a.alteration = (int8_t) std::clamp (entier (v[1], 0), -1, 1);
                a.qualite = (uint8_t) std::clamp (entier (v[2], 0), 0, 6);
                a.ajouts = (uint8_t) std::clamp (entier (v[3], 0), 0, 15);
                a.duree = (uint16_t) std::clamp (entier (v[4], 16), 1, 1024);
                a.tenu = (uint8_t) (v.size() > 5 && entier (v[5], 0) != 0);
                n.contexte.grille.push_back (a);
            }
    }
    if (k.count ("lecture"))
        n.lecture = lectureDepuisId (k.at ("lecture"));
    p = std::move (n);
    return true;
}

std::string ecrireFiche (const FicheSon& f)
{
    std::string s;
    s += "synthe=" + uneLigne (f.synthe) + "\n";
    s += "canal=" + std::to_string (f.canal) + "\n";
    s += "msb=" + std::to_string (f.msb) + "\nlsb=" + std::to_string (f.lsb) + "\n";
    s += "programme=" + std::to_string (f.programme) + "\n";
    s += "cc_selecteur=" + std::to_string (f.ccSelecteur) + "\nvaleur_selecteur=" + std::to_string (f.valeurSelecteur) + "\n";
    s += "vstpreset=" + uneLigne (f.vstpreset) + "\n";
    s += "note=" + uneLigne (f.note) + "\n";
    return s;
}

bool lireFiche (const std::string& contenu, FicheSon& f)
{
    const auto k = cles (contenu);
    if (k.empty())
        return false;
    auto v = [&] (const char* c) { return k.count (c) ? k.at (c) : std::string(); };
    FicheSon n;
    n.synthe = v ("synthe");
    n.canal = std::clamp (entier (v ("canal"), 1), 1, 16);
    n.msb = std::clamp (entier (v ("msb"), -1), -1, 127);
    n.lsb = std::clamp (entier (v ("lsb"), -1), -1, 127);
    n.programme = std::clamp (entier (v ("programme"), -1), -1, 127);
    n.ccSelecteur = std::clamp (entier (v ("cc_selecteur"), -1), -1, 127);
    n.valeurSelecteur = std::clamp (entier (v ("valeur_selecteur"), 0), 0, 127);
    n.vstpreset = v ("vstpreset");
    n.note = v ("note");
    f = std::move (n);
    return true;
}

//==============================================================================
// Harmonie des phrases

const char* idLecture (Lecture l) noexcept
{
    return l == Lecture::gamme ? "gamme" : l == Lecture::fixe ? "fixe" : "accord";
}

const char* nomLecture (Lecture l) noexcept
{
    return l == Lecture::gamme ? "Suit la gamme" : l == Lecture::fixe ? "Fixe" : "Suit l'accord";
}

Lecture lectureDepuisId (const std::string& id)
{
    return id == "gamme" ? Lecture::gamme : id == "fixe" ? Lecture::fixe : Lecture::accord;
}

namespace
{
std::vector<int> gammeDe (uint16_t masque)
{
    std::vector<int> g;
    for (int i = 0; i < 12; ++i)
        if ((masque >> i) & 1u)
            g.push_back (i);
    if (g.size() < 2)
        g = { 0, 2, 4, 5, 7, 9, 11 };
    return g;
}

int mod12 (int x) { return ((x % 12) + 12) % 12; }

/** Degre (rang dans la gamme), octave et ecart en demi-tons d'une hauteur relative a la tonique. */
struct Degre
{
    int rang = 0, octave = 0, ecart = 0;
};
Degre degreDe (int hauteur, const std::vector<int>& g)
{
    Degre d;
    d.octave = (int) std::floor (hauteur / 12.0);
    const int pc = hauteur - 12 * d.octave;
    for (int i = 0; i < (int) g.size(); ++i)
        if (g[(size_t) i] <= pc)
            d.rang = i;
    d.ecart = pc - g[(size_t) d.rang];
    return d;
}
} // namespace

std::vector<int> tonsAccord (const boson::Accord& a, int tonique, uint16_t masque)
{
    const auto g = gammeDe (masque);
    const int n = (int) g.size();
    const int d = std::clamp ((int) a.degre, 1, 7) - 1;
    const auto noteGamme = [&] (int k) { return tonique + g[(size_t) (k % n)] + 12 * (k / n); };
    const int racine = noteGamme (d) + a.alteration;
    const bool septieme = (a.ajouts & 1u) != 0, neuvieme = (a.ajouts & 2u) != 0;
    std::vector<int> t;
    if (a.qualite == 0 && a.alteration == 0)
    {
        t = { noteGamme (d), noteGamme (d + 2), noteGamme (d + 4) };
        if (septieme)
            t.push_back (noteGamme (d + 6));
    }
    else
    {
        static const int intervalles[7][3] = { { 0, 4, 7 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 3, 6 }, { 0, 4, 8 }, { 0, 2, 7 }, { 0, 5, 7 } };
        const auto& iv = intervalles[std::clamp ((int) a.qualite, 0, 6)];
        t = { racine + iv[0], racine + iv[1], racine + iv[2] };
        if (septieme)
            t.push_back (racine + (a.qualite == 3 ? 9 : 10));
    }
    if (neuvieme)
        t.push_back (racine + 14);
    for (auto& x : t)
        x = mod12 (x);
    return t;
}

boson::Accord accordA (const std::vector<boson::Accord>& grille, int seiziemes)
{
    boson::Accord tonique;
    if (grille.empty())
        return tonique;
    int total = 0;
    for (const auto& a : grille)
        total += std::max (1, (int) a.duree);
    int t = ((seiziemes % total) + total) % total;
    int i = 0;
    for (; i < (int) grille.size(); ++i)
    {
        const int d = std::max (1, (int) grille[(size_t) i].duree);
        if (t < d)
            break;
        t -= d;
    }
    i = std::min (i, (int) grille.size() - 1);
    while (i >= 0 && (grille[(size_t) i].degre == 0 || grille[(size_t) i].tenu))
        --i;
    return i >= 0 ? grille[(size_t) i] : tonique;
}

std::string nomTonalite (int tonique, uint16_t masque)
{
    static const char* noms[12] = { "do", "do#", "r\xc3\xa9", "mi\xe2\x99\xad", "mi", "fa", "fa#", "sol", "la\xe2\x99\xad", "la", "si\xe2\x99\xad", "si" };
    std::string r = noms[mod12 (tonique)];
    for (const auto& g : boson::gammes())
        if (g.masque == (masque & 0xfff))
        {
            std::string n = g.nom;
            // "Majeur (ionien)" -> "majeur", "Mineur (éolien)" -> "mineur"
            if (const auto par = n.find (" ("); par != std::string::npos)
                n = n.substr (0, par);
            for (auto& c : n)
                c = (char) std::tolower ((unsigned char) c);
            return r + " " + n;
        }
    return r;
}

std::vector<NotePhrase> rendre (const Phrase& p, const Contexte& cible, Lecture l)
{
    const Contexte origine = p.aContexte ? p.contexte : Contexte {};
    const auto gO = gammeDe (origine.masque), gC = gammeDe (cible.masque);
    std::vector<NotePhrase> r;
    r.reserve (p.notes.size());
    const auto parGamme = [&] (int hauteur) {
        const auto d = degreDe (hauteur, gO);
        const int rangC = (int) gO.size() == (int) gC.size() ? d.rang : d.rang * (int) gC.size() / (int) gO.size();
        return gC[(size_t) rangC] + 12 * d.octave + d.ecart;
    };
    for (auto n : p.notes)
    {
        if (l == Lecture::fixe)
            n.hauteur += origine.tonique - cible.tonique;
        else if (l == Lecture::gamme)
            n.hauteur = parGamme (n.hauteur);
        else
        {
            const auto tO = tonsAccord (accordA (origine.grille, n.debut), origine.tonique, origine.masque);
            const int pc = mod12 (origine.tonique + n.hauteur);
            const auto it = std::find (tO.begin(), tO.end(), pc);
            if (it == tO.end())
                n.hauteur = parGamme (n.hauteur);
            else
            {
                const auto tC = tonsAccord (accordA (cible.grille, n.debut), cible.tonique, cible.masque);
                const int k = std::min ((int) (it - tO.begin()), (int) tC.size() - 1);
                int delta = mod12 (tC[(size_t) k] - cible.tonique - n.hauteur);
                if (delta > 6)
                    delta -= 12;
                n.hauteur += delta;
            }
        }
        n.hauteur = std::clamp (n.hauteur, -96, 96);
        r.push_back (n);
    }
    return r;
}

std::string avecLecture (const std::string& contenu, Lecture l)
{
    std::string r;
    for (const auto& li : lignes (contenu))
        if (li.rfind ("lecture=", 0) != 0)
            r += li + "\n";
    if (l != Lecture::accord)
        r += std::string ("lecture=") + idLecture (l) + "\n";
    return r;
}

//==============================================================================
// Etiquettes communes, recents, hasard

void poserEtiquette (Preset& p, const std::string& c, const std::string& valeur)
{
    const auto prefixe = c + ":";
    p.etiquettes.erase (std::remove_if (p.etiquettes.begin(), p.etiquettes.end(),
                                        [&] (const std::string& e) { return e.rfind (prefixe, 0) == 0; }),
                        p.etiquettes.end());
    if (! valeur.empty())
        p.etiquettes.push_back (prefixe + uneLigne (valeur));
}

std::string etiquette (const Preset& p, const std::string& c)
{
    const auto prefixe = c + ":";
    for (const auto& e : p.etiquettes)
        if (e.rfind (prefixe, 0) == 0)
            return e.substr (prefixe.size());
    return {};
}

std::string afficherEtiquette (const std::string& e)
{
    const auto dp = e.find (':');
    if (dp == std::string::npos)
        return e;
    const auto c = e.substr (0, dp), v = e.substr (dp + 1);
    if (c == cle::energie)
        return "\xc3\xa9nergie " + v;
    if (c == cle::longueur)
        return v + (v == "1" ? " mesure" : " mesures");
    if (c == cle::style || c == cle::role || c == cle::tonalite)
        return v;
    return e;
}

void etiqueterAuto (Preset& p, const Auto& a)
{
    if (! a.style.empty())
        poserEtiquette (p, cle::style, pli (a.style));
    if (! a.role.empty())
        poserEtiquette (p, cle::role, pli (a.role));
    if (a.energie >= 0.0f)
        poserEtiquette (p, cle::energie, std::to_string (std::clamp ((int) std::lround (1.0f + std::clamp (a.energie, 0.0f, 1.0f) * 4.0f), 1, 5)));
    if (a.mesures > 0)
        poserEtiquette (p, cle::longueur, std::to_string (a.mesures));
    if (a.tonique >= 0)
        poserEtiquette (p, cle::tonalite, nomTonalite (a.tonique, a.masque != 0 ? a.masque : 0x0AB5));
}

namespace
{
std::mutex verrouRecents;
fs::path fichierRecents() { return racine() / "recents.txt"; }
} // namespace

void noterRecent (const std::string& id)
{
    if (id.empty())
        return;
    const std::lock_guard<std::mutex> l (verrouRecents);
    auto r = lignes (lireFichier (fichierRecents()));
    r.erase (std::remove_if (r.begin(), r.end(), [&] (const std::string& x) { return x.empty() || x == id; }), r.end());
    r.insert (r.begin(), id);
    if (r.size() > 20)
        r.resize (20);
    std::error_code ec;
    fs::create_directories (racine(), ec);
    ecrireFichier (fichierRecents(), joindre (r, '\n') + "\n");
}

std::vector<std::string> recents()
{
    const std::lock_guard<std::mutex> l (verrouRecents);
    auto r = lignes (lireFichier (fichierRecents()));
    r.erase (std::remove_if (r.begin(), r.end(), [] (const std::string& x) { return x.empty(); }), r.end());
    return r;
}

std::optional<Preset> auHasard (const std::vector<Preset>& candidats, const std::string& eviter, uint64_t& graine)
{
    std::vector<const Preset*> c;
    for (const auto& p : candidats)
        if (p.id != eviter)
            c.push_back (&p);
    if (c.empty())
        return candidats.empty() ? std::nullopt : std::optional<Preset> (candidats.front());
    graine = graine * 6364136223846793005ull + 1442695040888963407ull;
    return *c[(size_t) ((graine >> 33) % c.size())];
}
} // namespace droz::biblio
