#include "Dossiers.h"
#include "Guet.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <dwmapi.h>
 #pragma comment(lib, "dwmapi.lib")
#endif

namespace ddm
{
Guet::Guet() : juce::Thread ("Droz Drum Machine : guet")
{
   #if JUCE_WINDOWS
    HANDLE h = nullptr;
    if (DuplicateHandle (GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &h,
                         THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0))
        filInterface = h;
   #endif
    startTimer ((int) intervalle);
    startThread (juce::Thread::Priority::normal);
}

Guet::~Guet()
{
    stopTimer();
    stopThread (-1); // il ne dort jamais plus d'un quart de seconde
    ecrire (juce::Time::getCurrentTime().toString (true, true, true, true) + "  derniere fenetre fermee");
   #if JUCE_WINDOWS
    if (filInterface != nullptr)
        CloseHandle ((HANDLE) filInterface);
   #endif
}

juce::File Guet::fichier() { return Dossiers::dossierDonnees().getChildFile ("blocage.txt"); }

void Guet::noter (const juce::String& geste)
{
    const auto t = juce::Time::getCurrentTime().formatted ("%H:%M:%S ") + geste;
    const juce::SpinLock::ScopedLockType l (verrou);
    dernier = t;
}

void Guet::fenetre (const void* editeur, void* poignee)
{
    Vue* libre = nullptr;
    for (auto& v : vues)
    {
        if (v.editeur == editeur)
        {
            v.hwnd = poignee;
            if (poignee == nullptr)
                v.editeur = nullptr;
            return;
        }
        if (libre == nullptr && v.editeur == nullptr)
            libre = &v;
    }
    if (libre != nullptr && poignee != nullptr)
    {
        libre->hwnd = poignee;
        libre->editeur = editeur;
    }
}

void Guet::ecrire (const juce::String& texte) const
{
    const auto f = fichier();
    f.getParentDirectory().createDirectory();
    if (f.getSize() > 400000) // il ne grossit pas sans fin
        f.replaceWithText ({});
    f.appendText (texte + "\n");
}

/** Ce que faisait le fil de l'interface. Rien n'est alloue ni verrouille pendant qu'il est arrete : il tient peut-etre
    le verrou de la memoire. On copie sa pile, on le relache, et on cherche ensuite a qui sont les adresses. */
juce::String Guet::pile()
{
    juce::String r;
   #if JUCE_WINDOWS && defined (_M_X64)
    const auto fil = (HANDLE) filInterface;
    if (fil == nullptr)
        return r;
    // jusqu'ou lire : la fin de la zone de memoire de la pile
    CONTEXT c {};
    c.ContextFlags = CONTEXT_CONTROL;
    size_t n = 0;
    if (SuspendThread (fil) == (DWORD) -1)
        return r;
    if (GetThreadContext (fil, &c) != 0)
    {
        MEMORY_BASIC_INFORMATION zone {};
        if (VirtualQuery ((void*) c.Rsp, &zone, sizeof (zone)) != 0 && zone.State == MEM_COMMIT && (zone.Protect & (PAGE_GUARD | PAGE_NOACCESS)) == 0)
        {
            const auto fin = (juce::uint64) zone.BaseAddress + zone.RegionSize;
            const auto* source = (const volatile juce::uint64*) c.Rsp;
            for (n = 0; n < copie.size() && c.Rsp + (n + 1) * 8 <= fin; ++n)
                copie[n] = source[n];
        }
    }
    ResumeThread (fil);
    int lignes = 0;
    const auto nommer = [&] (juce::uint64 a) {
        MEMORY_BASIC_INFORMATION m {};
        if (a < 0x10000 || VirtualQuery ((void*) a, &m, sizeof (m)) == 0 || m.Type != MEM_IMAGE
            || (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0)
            return;
        wchar_t nom[MAX_PATH] {};
        if (GetModuleFileNameW ((HMODULE) m.AllocationBase, nom, MAX_PATH) == 0)
            return;
        r << "    " << juce::File (juce::String (nom)).getFileName() << "+0x" << juce::String::toHexString ((juce::int64) (a - (juce::uint64) m.AllocationBase)) << "\n";
        ++lignes;
    };
    nommer (c.Rip);
    for (size_t i = 0; i < n && lignes < 60; ++i)
        nommer (copie[i]);
   #endif
    return r;
}

/** La fenetre et le curseur tels que Windows les voit, en une ligne. Aucun de ces appels n'attend un autre fil. */
juce::String Guet::etatFenetre ([[maybe_unused]] void* poignee)
{
    juce::String r;
   #if JUCE_WINDOWS
    const auto h = (HWND) poignee;
    if (h == nullptr || ! IsWindow (h))
        return r;
    const auto racine = GetAncestor (h, GA_ROOT);
    DWORD voile = 0;
    DwmGetWindowAttribute (racine, DWMWA_CLOAKED, &voile, sizeof (voile));
    r << (IsWindowVisible (h) ? "visible" : "CACHEE") << (IsIconic (racine) ? ", REDUITE" : "") << (voile != 0 ? ", VOILEE" : "")
      << (IsHungAppWindow (racine) ? ", l'hote NE REPOND PLUS" : "") << (MonitorFromWindow (racine, MONITOR_DEFAULTTONULL) == nullptr ? ", HORS ECRAN" : "");
    CURSORINFO c {};
    c.cbSize = sizeof (c);
    if (GetCursorInfo (&c) != 0)
        r << ((c.flags & CURSOR_SHOWING) == 0 ? ", curseur CACHE" : c.hCursor == nullptr ? ", curseur VIDE" : ", curseur montre");
    RECT q {};
    GetWindowRect (h, &q);
    r << ", place " << (int) q.left << " " << (int) q.top << " " << (int) (q.right - q.left) << "x" << (int) (q.bottom - q.top);
    // Celle qui passe devant son milieu, s'il y en a une (512 : la liste peut changer pendant qu'on la lit)
    const POINT m { (q.left + q.right) / 2, (q.top + q.bottom) / 2 };
    auto w = GetWindow (racine, GW_HWNDPREV);
    for (int i = 0; w != nullptr && i < 512; ++i, w = GetWindow (w, GW_HWNDPREV))
    {
        RECT z {};
        DWORD cachee = 0;
        DwmGetWindowAttribute (w, DWMWA_CLOAKED, &cachee, sizeof (cachee));
        if (! IsWindowVisible (w) || IsIconic (w) || cachee != 0 || GetWindowRect (w, &z) == 0 || ! PtInRect (&z, m))
            continue;
        wchar_t classe[128] {};
        GetClassNameW (w, classe, 128);
        r << ", DERRIERE " << juce::String (classe);
        break;
    }
   #endif
    return r;
}

void Guet::run()
{
    bool bloque = false;
    struct Suivi { juce::String vu, ecrit; int stable = 0; };
    std::array<Suivi, std::tuple_size_v<decltype (vues)>> suivis;
    juce::uint32 debut = 0, prochaine = 0;
    while (! threadShouldExit())
    {
        wait (250);
        const auto t = juce::Time::getMillisecondCounter(), p = pouls.load();
        const auto age = t - p; // le pouls peut etre plus recent que t
        const bool muet = age > patience && age < 0x80000000u;
        const auto quand = [] { return juce::Time::getCurrentTime().toString (true, true, true, true); };
        if (muet && (! bloque || t - debut > prochaine))
        {
            if (! bloque)
            {
                bloque = true;
                debut = p;
                prochaine = 4000;
                ++blocages;
                juce::String g;
                {
                    const juce::SpinLock::ScopedLockType l (verrou);
                    g = dernier;
                }
                ecrire (quand() + "  Droz Drum Machine " + JucePlugin_VersionString + " : l'interface ne repond plus. Dernier geste : " + g);
            }
            else
                prochaine = prochaine * 2;
            ecrire ("  apres " + juce::String (t - debut) + " ms, elle est dans :\n" + pile());
        }
        if (bloque && ! muet)
        {
            bloque = false;
            ecrire (quand() + "  revenue apres " + juce::String ((double) (p - debut) / 1000.0, 1) + " s\n");
        }
        // ce qui change et tient au moins une demi-seconde (l'hote cache le curseur pendant qu'on tourne ses potards)
        for (size_t i = 0; i < vues.size(); ++i)
        {
            auto& q = suivis[i];
            if (const auto e = etatFenetre (vues[i].hwnd.load()); e != q.vu)
            {
                q.vu = e;
                q.stable = 0;
            }
            else if (++q.stable == 2 && e != q.ecrit)
            {
                ecrire (quand() + "  fenetre " + juce::String ((int) i + 1) + " : " + (e.isEmpty() ? juce::String ("fermee") : e));
                q.ecrit = e;
            }
        }
    }
}
} // namespace ddm
