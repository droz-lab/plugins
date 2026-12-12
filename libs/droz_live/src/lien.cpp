// Ouverture du segment Boson en memoire partagee nommee (Windows : mapping de fichier ; ailleurs : shm_open).
// Si le systeme refuse, repli sur un segment propre au plugin : rien ne casse, le partage manque seulement.
#include <droz/boson.h>
#include <droz/jeu.h>

#include <cstdio>
#include <cwchar>
#include <new>

#if defined(_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#else
 #include <fcntl.h>
 #include <sys/mman.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

namespace droz::boson
{
namespace
{
constexpr uint32_t valeurMagique = 0xB050'0001u;

Segment& segmentLocal()
{
    static Segment s;
    return s;
}

void initialiser (Segment& s)
{
    // Le systeme rend des pages a zero : un segment neuf est deja "vide" (numero 0). On pose seulement la marque.
    uint32_t attendu = 0;
    s.magique.compare_exchange_strong (attendu, valeurMagique, std::memory_order_acq_rel);
}
} // namespace

Lien::Lien()
{
    const size_t taille = sizeof (Segment);
#if defined(_WIN32)
    wchar_t nom[64];
    std::swprintf (nom, 64, L"Local\\%hs", nomSegment);
    HANDLE h = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, (DWORD) taille, nom);
    if (h != nullptr)
    {
        void* p = MapViewOfFile (h, FILE_MAP_ALL_ACCESS, 0, 0, taille);
        if (p != nullptr)
        {
            seg = static_cast<Segment*> (p);
            poignee = h;
            partage_ = true;
        }
        else
            CloseHandle (h);
    }
#else
    char nom[64];
    std::snprintf (nom, sizeof (nom), "/%s", nomSegment);
    const int fd = shm_open (nom, O_CREAT | O_RDWR, 0600);
    if (fd >= 0)
    {
        struct stat st {};
        bool ok = fstat (fd, &st) == 0;
        if (ok && (size_t) st.st_size < taille)
            ok = ftruncate (fd, (off_t) taille) == 0;
        if (ok)
        {
            void* p = mmap (nullptr, taille, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            if (p != MAP_FAILED)
            {
                seg = static_cast<Segment*> (p);
                partage_ = true;
            }
        }
        close (fd);
    }
#endif
    if (seg == nullptr)
        seg = &segmentLocal();
    initialiser (*seg);
}

Lien::~Lien()
{
    if (! partage_)
        return;
#if defined(_WIN32)
    UnmapViewOfFile (seg);
    CloseHandle (static_cast<HANDLE> (poignee));
#else
    munmap (seg, sizeof (Segment));
#endif
}

void* ouvrirPartage (const char* nomZone, std::size_t taille, void*& poignee) noexcept
{
    poignee = nullptr;
#if defined(_WIN32)
    wchar_t nom[64];
    std::swprintf (nom, 64, L"Local\\%hs", nomZone);
    HANDLE h = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, (DWORD) taille, nom);
    if (h == nullptr)
        return nullptr;
    void* p = MapViewOfFile (h, FILE_MAP_ALL_ACCESS, 0, 0, taille);
    if (p == nullptr)
    {
        CloseHandle (h);
        return nullptr;
    }
    poignee = h;
    return p;
#else
    char nom[64];
    std::snprintf (nom, sizeof (nom), "/%s", nomZone);
    const int fd = shm_open (nom, O_CREAT | O_RDWR, 0600);
    if (fd < 0)
        return nullptr;
    struct stat st {};
    bool ok = fstat (fd, &st) == 0;
    if (ok && (size_t) st.st_size < taille)
        ok = ftruncate (fd, (off_t) taille) == 0;
    void* p = ok ? mmap (nullptr, taille, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    close (fd);
    return p == MAP_FAILED ? nullptr : p;
#endif
}

void fermerPartage (void* zone, std::size_t taille, void* poignee) noexcept
{
    if (zone == nullptr)
        return;
#if defined(_WIN32)
    (void) taille;
    UnmapViewOfFile (zone);
    if (poignee != nullptr)
        CloseHandle (static_cast<HANDLE> (poignee));
#else
    (void) poignee;
    munmap (zone, taille);
#endif
}
} // namespace droz::boson
