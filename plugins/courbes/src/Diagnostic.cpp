#include "Diagnostic.h"

#if defined(_WIN32)

 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <shlobj.h>
 #pragma comment(lib, "shell32.lib")

 #include <atomic>
 #include <cstdio>
 #include <cstring>
 #include <cwchar>
 #include <mutex>
 #include <thread>

namespace diagnostic
{
namespace
{
std::mutex verrou;
int instances = 0;
PVOID gestionnaire = nullptr;
std::thread gardien;
std::atomic<bool> fin { false };
std::atomic<ULONGLONG> dernierBattement { 0 };
std::atomic<bool> interfaceActive { false };
HANDLE filInterface = nullptr;
std::atomic<bool> plantageNote { false };
HMODULE notreModule = nullptr;

void chemin (wchar_t* out)
{
    out[0] = 0;
    if (SHGetFolderPathW (nullptr, CSIDL_PERSONAL, nullptr, SHGFP_TYPE_CURRENT, out) != S_OK)
        return;
    wcscat_s (out, MAX_PATH, L"\\Droz");
    CreateDirectoryW (out, nullptr);
    wcscat_s (out, MAX_PATH, L"\\Journal");
    CreateDirectoryW (out, nullptr);
    wcscat_s (out, MAX_PATH, L"\\plantage.txt");
}

void ecrire (const char* texte)
{
    wchar_t f[MAX_PATH + 64];
    chemin (f);
    if (f[0] == 0)
        return;
    HANDLE h = CreateFileW (f, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return;
    SYSTEMTIME t;
    GetLocalTime (&t);
    char entete[64];
    const int n = std::snprintf (entete, sizeof (entete), "%04d-%02d-%02d %02d:%02d:%02d  Biocycles 0.14.4  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    DWORD ecrit = 0;
    WriteFile (h, entete, (DWORD) n, &ecrit, nullptr);
    WriteFile (h, texte, (DWORD) std::strlen (texte), &ecrit, nullptr);
    WriteFile (h, "\r\n", 2, &ecrit, nullptr);
    CloseHandle (h);
}

/** Les adresses de retour d'un contexte (deroulage x64), sans rien allouer. */
int adresses (const CONTEXT& depart, DWORD64* out, int max)
{
    CONTEXT ctx = depart; // copie locale (un CONTEXT aligne ne passe pas par valeur sous MSVC)
    int n = 0;
    for (; n < max && ctx.Rip != 0; ++n)
    {
        out[n] = ctx.Rip;
        DWORD64 base = 0;
        auto* fe = RtlLookupFunctionEntry (ctx.Rip, &base, nullptr);
        if (fe == nullptr)
        {
            // fonction feuille : l'adresse de retour est au sommet de la pile
            if (IsBadReadPtr ((const void*) ctx.Rsp, sizeof (DWORD64)))
                break;
            ctx.Rip = *(const DWORD64*) ctx.Rsp;
            ctx.Rsp += 8;
            continue;
        }
        PVOID donnees = nullptr;
        DWORD64 cadre = 0;
        RtlVirtualUnwind (UNW_FLAG_NHANDLER, base, ctx.Rip, fe, &ctx, &donnees, &cadre, nullptr);
    }
    return n;
}

/** "module+0xdecalage" pour chaque adresse, sur une ligne. */
void decrire (const char* titre, const DWORD64* a, int n)
{
    char ligne[4096];
    int pos = std::snprintf (ligne, sizeof (ligne), "%s :", titre);
    for (int i = 0; i < n && pos < (int) sizeof (ligne) - 96; ++i)
    {
        HMODULE m = nullptr;
        char nom[MAX_PATH] = "?";
        if (GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR) a[i], &m) && m != nullptr)
        {
            GetModuleFileNameA (m, nom, MAX_PATH);
            const char* court = std::strrchr (nom, '\\');
            pos += std::snprintf (ligne + pos, sizeof (ligne) - (size_t) pos, " %s+0x%llx", court != nullptr ? court + 1 : nom,
                                  (unsigned long long) (a[i] - (DWORD64) m));
        }
        else
            pos += std::snprintf (ligne + pos, sizeof (ligne) - (size_t) pos, " ?+0x%llx", (unsigned long long) a[i]);
    }
    ecrire (ligne);
}

LONG WINAPI surException (EXCEPTION_POINTERS* e)
{
    const DWORD code = e->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_STACK_OVERFLOW && code != EXCEPTION_INT_DIVIDE_BY_ZERO
        && code != EXCEPTION_ILLEGAL_INSTRUCTION && code != 0xc000041d)
        return EXCEPTION_CONTINUE_SEARCH;
    HMODULE m = nullptr;
    if (! GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              (LPCSTR) e->ExceptionRecord->ExceptionAddress, &m)
        || m != notreModule || plantageNote.exchange (true))
        return EXCEPTION_CONTINUE_SEARCH;
    DWORD64 a[40];
    const int n = adresses (*e->ContextRecord, a, 40);
    char titre[128];
    std::snprintf (titre, sizeof (titre), "PLANTAGE code 0x%08lx", (unsigned long) code);
    decrire (titre, a, n);
    return EXCEPTION_CONTINUE_SEARCH;
}

void surveiller()
{
    bool signale = false;
    while (! fin.load())
    {
        Sleep (500);
        if (! interfaceActive.load() || filInterface == nullptr)
        {
            signale = false;
            continue;
        }
        const ULONGLONG ecart = GetTickCount64() - dernierBattement.load();
        if (ecart < 4000)
        {
            if (signale)
                ecrire ("le fil de l'interface repond de nouveau");
            signale = false;
            continue;
        }
        if (signale && ecart < 12000)
            continue;
        // Le fil de l'interface ne bat plus : on l'arrete un instant, on lit sa pile, on le relance.
        DWORD64 a[40];
        int n = 0;
        if (SuspendThread (filInterface) != (DWORD) -1)
        {
            CONTEXT ctx {};
            ctx.ContextFlags = CONTEXT_FULL;
            if (GetThreadContext (filInterface, &ctx))
                n = adresses (ctx, a, 40);
            ResumeThread (filInterface);
        }
        char titre[128];
        std::snprintf (titre, sizeof (titre), "INTERFACE BLOQUEE depuis %llu ms", (unsigned long long) ecart);
        decrire (titre, a, n);
        if (signale)
            dernierBattement = GetTickCount64(); // une ligne toutes les ~12 s au plus pendant un blocage
        signale = true;
    }
}
} // namespace

void installer()
{
    const std::lock_guard<std::mutex> l (verrou);
    if (instances++ > 0)
        return;
    GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR) &installer, &notreModule);
    gestionnaire = AddVectoredExceptionHandler (1, surException);
    fin = false;
    gardien = std::thread (surveiller);
    char ligne[128];
    std::snprintf (ligne, sizeof (ligne), "demarrage (gardien pose, module a 0x%llx)", (unsigned long long) (DWORD64) notreModule);
    ecrire (ligne);
}

void retirer()
{
    const std::lock_guard<std::mutex> l (verrou);
    if (--instances > 0)
        return;
    fin = true;
    if (gardien.joinable())
        gardien.join();
    if (gestionnaire != nullptr)
        RemoveVectoredExceptionHandler (gestionnaire);
    gestionnaire = nullptr;
    if (filInterface != nullptr)
        CloseHandle (filInterface);
    filInterface = nullptr;
}

void battement()
{
    if (filInterface == nullptr)
        DuplicateHandle (GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &filInterface,
                         THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);
    dernierBattement = GetTickCount64();
    interfaceActive = true;
}

void interfaceFermee() { interfaceActive = false; }

void noter (const char* texte) { ecrire (texte); }
} // namespace diagnostic

#else

namespace diagnostic
{
void installer() {}
void retirer() {}
void battement() {}
void interfaceFermee() {}
void noter (const char*) {}
} // namespace diagnostic

#endif
