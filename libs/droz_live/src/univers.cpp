#include <droz/univers.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <system_error>
#include <thread>

namespace droz::univers
{
namespace
{
fs::path fichierReglages() { return dossierDroz() / "Univers.txt"; }

std::map<std::string, std::string> lireReglages()
{
    std::map<std::string, std::string> r;
    std::ifstream f (fichierReglages());
    std::string ligne;
    while (std::getline (f, ligne))
    {
        if (! ligne.empty() && ligne.back() == '\r')
            ligne.pop_back();
        const auto eg = ligne.find ('=');
        if (eg != std::string::npos)
            r[ligne.substr (0, eg)] = ligne.substr (eg + 1);
    }
    return r;
}

bool ecrireReglages (const std::map<std::string, std::string>& r)
{
    std::error_code ec;
    fs::create_directories (dossierDroz(), ec);
    // A cote, puis a sa place : un autre plugin qui lit au meme moment ne voit jamais un fichier a moitie ecrit.
    // Un nom par ecriture : deux plugins (ou deux DAW) qui ecrivent ensemble ne se prennent pas leur fichier.
    const auto p = fichierReglages();
    auto tmp = p;
    tmp += "." + std::to_string (std::random_device {}()) + ".tmp";
    {
        std::ofstream f (tmp, std::ios::trunc);
        for (const auto& [k, v] : r)
            f << k << '=' << v << '\n';
        f.close();
        if (! f)
        {
            fs::remove (tmp, ec);
            return false;
        }
    }
    // rename remplace l'ancien ; sous Windows il peut etre refuse un instant, tant qu'un autre le lit. Jamais d'effacement avant.
    for (int essai = 0; essai < 5; ++essai)
    {
        fs::rename (tmp, p, ec);
        if (! ec)
            return true;
        std::this_thread::sleep_for (std::chrono::milliseconds (4));
    }
    fs::remove (tmp, ec);
    return false;
}

fs::path depuisUtf8 (const std::string& s) { return fs::path (std::u8string (s.begin(), s.end())); }
std::string versUtf8 (const fs::path& p)
{
    const auto u = p.u8string();
    return std::string (u.begin(), u.end());
}
} // namespace

fs::path dossierDroz()
{
    if (const char* t = std::getenv ("DROZ_DONNEES"); t != nullptr && *t != 0)
        return fs::path (t);
#if defined(_WIN32)
    if (const char* a = std::getenv ("APPDATA"); a != nullptr)
        return fs::path (a) / "Droz";
#elif defined(__APPLE__)
    if (const char* h = std::getenv ("HOME"); h != nullptr)
        return fs::path (h) / "Library" / "Droz";
#else
    if (const char* x = std::getenv ("XDG_CONFIG_HOME"); x != nullptr && *x != 0)
        return fs::path (x) / "Droz";
    if (const char* h = std::getenv ("HOME"); h != nullptr)
        return fs::path (h) / ".config" / "Droz";
#endif
    return fs::temp_directory_path() / "Droz";
}

fs::path racine()
{
    const auto r = lireReglages();
    if (auto it = r.find ("racine"); it != r.end() && ! it->second.empty())
        return depuisUtf8 (it->second);
    return dossierDroz() / "Lives";
}

bool choisirRacine (const fs::path& dossier)
{
    std::error_code ec;
    fs::create_directories (dossier, ec);
    if (ec)
        return false;
    auto r = lireReglages();
    r["racine"] = versUtf8 (dossier);
    return ecrireReglages (r);
}

bool nomValide (const std::string& nom)
{
    if (nom.empty() || nom == "." || nom == ".." || nom.size() > 120)
        return false;
    return nom.find_first_of ("/\\:*?\"<>|") == std::string::npos;
}

std::string liveCourant()
{
    const auto r = lireReglages();
    if (auto it = r.find ("live"); it != r.end() && nomValide (it->second))
        return it->second;
    return "Live";
}

fs::path dossierLive()
{
    const auto d = racine() / depuisUtf8 (liveCourant());
    std::error_code ec;
    fs::create_directories (d, ec);
    return d;
}

bool choisirLive (const std::string& nom)
{
    if (! nomValide (nom))
        return false;
    auto r = lireReglages();
    r["live"] = nom;
    if (! ecrireReglages (r))
        return false;
    dossierLive();
    return true;
}

fs::path dossierPlugin (const std::string& plugin)
{
    const auto d = dossierLive() / depuisUtf8 (plugin);
    std::error_code ec;
    fs::create_directories (d, ec);
    return d;
}

std::vector<std::string> lives()
{
    std::vector<std::string> v;
    std::error_code ec;
    // a la main : le ++ d'un « for » leve une exception si le disque s'en va pendant la lecture (cle USB retiree)
    for (auto it = fs::directory_iterator (racine(), ec); ! ec && it != fs::directory_iterator(); it.increment (ec))
        if (std::error_code e; it->is_directory (e))
            v.push_back (versUtf8 (it->path().filename()));
    std::sort (v.begin(), v.end());
    return v;
}

bool enregistrerSous (const std::string& nouveauNom)
{
    if (! nomValide (nouveauNom))
        return false;
    const auto source = dossierLive();
    const auto cible = racine() / depuisUtf8 (nouveauNom);
    std::error_code ec;
    if (fs::exists (cible, ec))
        return false;
    fs::copy (source, cible, fs::copy_options::recursive, ec);
    if (ec)
        return false;
    return choisirLive (nouveauNom);
}

bool reprendreAncien (const fs::path& ancien, const std::string& plugin)
{
    std::error_code ec;
    if (! fs::is_directory (ancien, ec))
        return false;
    const auto cible = dossierPlugin (plugin);
    if (! fs::is_empty (cible, ec))
        return false;
    fs::copy (ancien, cible, fs::copy_options::recursive | fs::copy_options::skip_existing, ec);
    return ! ec;
}
} // namespace droz::univers
