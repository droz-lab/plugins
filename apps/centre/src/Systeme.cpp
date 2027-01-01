#include "Systeme.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shellapi.h>
 #include <restartmanager.h>
 #include <vector>
#endif

namespace centre::systeme
{
juce::File dossierVst3ParDefaut()
{
   #if JUCE_WINDOWS
    // Les installeurs Droz retiennent ici le dossier choisi (tools/installeur.iss).
    const auto retenu = juce::WindowsRegistry::getValue ("HKEY_LOCAL_MACHINE\\Software\\DrozLab\\DossierVST3", {},
                                                         juce::WindowsRegistry::WoW64_64bit);
    if (retenu.isNotEmpty())
        return juce::File (retenu);
    return juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files").getChildFile ("VST3");
   #elif JUCE_MAC
    return juce::File ("~/Library/Audio/Plug-Ins/VST3");
   #else
    return juce::File ("~/.vst3");
   #endif
}

#if JUCE_WINDOWS
// Un argument avec espace est mis entre guillemets. "/DIR=C:\a b" devient /DIR="C:\a b" (forme attendue par Inno Setup).
static juce::String ligneDeCommande (const juce::StringArray& arguments)
{
    juce::StringArray morceaux;
    for (auto a : arguments)
    {
        while (a.endsWithChar ('\\')) // un antislash final avalerait le guillemet fermant
            a = a.dropLastCharacters (1);
        if (! a.containsChar (' '))
            morceaux.add (a);
        else if (a.startsWithChar ('/') && a.containsChar ('='))
            morceaux.add (a.upToFirstOccurrenceOf ("=", true, false) + "\"" + a.fromFirstOccurrenceOf ("=", false, false) + "\"");
        else
            morceaux.add ("\"" + a + "\"");
    }
    return morceaux.joinIntoString (" ");
}

int lancerEtAttendre (const juce::File& programme, const juce::StringArray& arguments, bool enAdmin, juce::String& erreur)
{
    const bool com = SUCCEEDED (CoInitializeEx (nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));
    const auto chemin = programme.getFullPathName();
    const auto parametres = ligneDeCommande (arguments);

    SHELLEXECUTEINFOW info {};
    info.cbSize = sizeof (info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info.lpVerb = enAdmin ? L"runas" : L"open";
    info.lpFile = chemin.toWideCharPointer();
    info.lpParameters = parametres.toWideCharPointer();
    info.nShow = SW_SHOWNORMAL;

    int code = -1;
    if (! ShellExecuteExW (&info) || info.hProcess == nullptr)
    {
        const auto e = GetLastError();
        erreur = e == ERROR_CANCELLED ? juce::String::fromUTF8 ("demande de droits refusée")
                                      : juce::String::fromUTF8 ("lancement impossible (erreur Windows ") + juce::String ((int) e) + ")";
    }
    else
    {
        if (WaitForSingleObject (info.hProcess, 15 * 60 * 1000) != WAIT_OBJECT_0)
            erreur = juce::String::fromUTF8 ("le programme ne répond plus après 15 minutes");
        else
        {
            DWORD sortie = 1;
            GetExitCodeProcess (info.hProcess, &sortie);
            code = (int) sortie;
        }
        CloseHandle (info.hProcess);
    }
    if (com)
        CoUninitialize();
    return code;
}

juce::StringArray quiUtilise (const juce::File& fichier)
{
    juce::StringArray noms;
    if (! fichier.existsAsFile())
        return noms;
    const auto chemin = fichier.getFullPathName();

    // 1. Le gestionnaire de redemarrage de Windows donne le nom des programmes qui ont charge le fichier.
    DWORD session = 0;
    WCHAR cle[CCH_RM_SESSION_KEY + 1] {};
    if (RmStartSession (&session, 0, cle) == ERROR_SUCCESS)
    {
        LPCWSTR fichiers[] = { chemin.toWideCharPointer() };
        if (RmRegisterResources (session, 1, fichiers, 0, nullptr, 0, nullptr) == ERROR_SUCCESS)
        {
            UINT besoin = 0, nombre = 0;
            DWORD raisons = 0;
            if (RmGetList (session, &besoin, &nombre, nullptr, &raisons) == ERROR_MORE_DATA && besoin > 0)
            {
                std::vector<RM_PROCESS_INFO> infos (besoin);
                nombre = besoin;
                if (RmGetList (session, &besoin, &nombre, infos.data(), &raisons) == ERROR_SUCCESS)
                    for (UINT i = 0; i < nombre; ++i)
                        noms.addIfNotAlreadyThere (juce::String (infos[i].strAppName));
            }
        }
        RmEndSession (session);
    }

    // 2. Filet : un fichier charge comme module refuse l'ouverture en ecriture avec une erreur de partage.
    if (noms.isEmpty())
    {
        const HANDLE h = CreateFileW (chemin.toWideCharPointer(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                      nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle (h);
        else
        {
            const auto e = GetLastError();
            if (e == ERROR_SHARING_VIOLATION || e == ERROR_USER_MAPPED_FILE || e == ERROR_LOCK_VIOLATION)
                noms.add ("un autre programme");
        }
    }
    return noms;
}

void* tenir (const juce::File& fichier)
{
    // Charge l'image sans lancer son code : meme verrou que dans un DAW.
    return LoadLibraryExW (fichier.getFullPathName().toWideCharPointer(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
}

void relacher (void* prise)
{
    if (prise != nullptr)
        FreeLibrary ((HMODULE) prise);
}

#else // ------------------------------------------------------------------- Mac (et Linux : captures et essais)

int lancerEtAttendre (const juce::File& programme, const juce::StringArray& arguments, bool, juce::String& erreur)
{
    juce::StringArray commande { programme.getFullPathName() };
    commande.addArray (arguments);
    juce::ChildProcess processus;
    if (! processus.start (commande, 0)) // 0 : sortie ignoree, personne ne la lit
    {
        erreur = "lancement impossible";
        return -1;
    }
    if (! processus.waitForProcessToFinish (15 * 60 * 1000))
    {
        processus.kill();
        erreur = juce::String::fromUTF8 ("le programme ne répond plus après 15 minutes");
        return -1;
    }
    return (int) processus.getExitCode();
}

bool deballer (const juce::File& zip, const juce::File& vers, juce::String& erreur)
{
   #if JUCE_MAC
    const int code = lancerEtAttendre (juce::File ("/usr/bin/ditto"), { "-x", "-k", zip.getFullPathName(), vers.getFullPathName() }, false, erreur);
   #else
    const int code = lancerEtAttendre (juce::File ("/usr/bin/env"), { "unzip", "-q", "-o", zip.getFullPathName(), "-d", vers.getFullPathName() }, false, erreur);
   #endif
    if (code != 0 && erreur.isEmpty())
        erreur = juce::String::fromUTF8 ("zip illisible");
    return code == 0;
}

#if JUCE_MAC
static juce::String valeurXml (const juce::String& ligne)
{
    return ligne.fromFirstOccurrenceOf ("Value=\"", false, false).upToFirstOccurrenceOf ("\"", false, false)
        .replace ("&apos;", "'").replace ("&quot;", "\"").replace ("&lt;", "<").replace ("&gt;", ">").replace ("&amp;", "&");
}
#endif

juce::File userLibrary()
{
    juce::File trouvee;
   #if JUCE_MAC
    // Meme lecture que tools/installeur.iss : ProjectPath est le parent, ProjectName le nom. Le plus recent gagne.
    juce::Time date;
    for (const auto& live : juce::File ("~/Library/Preferences/Ableton").findChildFiles (juce::File::findDirectories, false, "Live *"))
    {
        const auto cfg = live.getChildFile ("Library.cfg");
        juce::StringArray lignes;
        lignes.addLines (cfg.loadFileAsString());
        juce::String parent, nom;
        for (const auto& ligne : lignes)
        {
            if (parent.isEmpty() && ligne.contains ("<ProjectPath ")) parent = valeurXml (ligne);
            if (nom.isEmpty() && ligne.contains ("<ProjectName "))    nom = valeurXml (ligne);
        }
        if (! juce::File::isAbsolutePath (parent) || nom.isEmpty())
            continue;
        const auto dossier = juce::File (parent).getChildFile (nom);
        if (dossier.isDirectory() && cfg.getLastModificationTime() > date)
        {
            trouvee = dossier;
            date = cfg.getLastModificationTime();
        }
    }
    if (trouvee == juce::File())
        if (const juce::File defaut ("~/Music/Ableton/User Library"); defaut.isDirectory())
            trouvee = defaut;
   #endif
    return trouvee;
}

#if JUCE_MAC
juce::StringArray quiUtilise (const juce::File& fichier)
{
    juce::StringArray noms;
    if (! fichier.existsAsFile())
        return noms;
    // Mac ne verrouille pas un plugin charge, mais le remplacer sous un DAW ouvert le laisse sur l'ancienne version
    // (et un DAW qui relit le paquet peut tomber). lsof donne les programmes qui l'ont charge : une ligne "c<nom>" chacun.
    juce::ChildProcess lsof;
    if (! lsof.start (juce::StringArray { "/usr/sbin/lsof", "-w", "-n", "-P", "+c", "0", "-Fc", "--", fichier.getFullPathName() }, juce::ChildProcess::wantStdOut))
        return noms;
    juce::StringArray lignes;
    lignes.addLines (lsof.readAllProcessOutput());
    for (const auto& ligne : lignes)
        if (ligne.startsWithChar ('c'))
            noms.addIfNotAlreadyThere (ligne.substring (1).replace ("\\x20", " "));
    return noms;
}

void* tenir (const juce::File& fichier)
{
    // Le binaire projete en memoire, comme le fait le systeme quand un DAW charge le plugin.
    auto prise = std::make_unique<juce::MemoryMappedFile> (fichier, juce::MemoryMappedFile::readOnly);
    return prise->getData() != nullptr ? prise.release() : nullptr;
}

void relacher (void* prise) { delete static_cast<juce::MemoryMappedFile*> (prise); }
#else
juce::StringArray quiUtilise (const juce::File&) { return {}; }
void* tenir (const juce::File&) { return nullptr; }
void relacher (void*) {}
#endif
#endif
} // namespace centre::systeme
