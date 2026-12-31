// Le kick de teuf de Humus au bout d'un tuyau, pour outils/tailler_kick.py.
//   entree  noms                                    -> une ligne : le nom de chaque valeur, dans l'ordre
//           kick <bpm> <echantillons> <une valeur par nom> -> un coup, mono, en float 32 bits a 48 kHz
#include "frappes/KickTek.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
 #include <fcntl.h>
 #include <io.h>
#endif

template <typename F>
static void parcourir (humus::ReglagesKick& r, F&& f)
{
#define UN(n) f (#n, r.n)
    UN (hertz); UN (plongeon); UN (chute); UN (pente); UN (glisse); UN (frappe); UN (queue); UN (entree); UN (longueur); UN (rondeur); UN (contre);
    UN (contreNote); UN (contreOuvert); UN (contreChute);
    UN (forme); UN (pousse); UN (biais); UN (bosse); UN (bosseDb); UN (ouvert); UN (ferme); UN (fermeture); UN (ecrase); UN (clic); UN (clicHertz);
    UN (grain); UN (sub); UN (gain);
#undef UN
}

int main()
{
#ifdef _WIN32
    _setmode (_fileno (stdout), _O_BINARY);
#endif
    std::ios::sync_with_stdio (false);
    std::string ordre;
    while (std::cin >> ordre)
    {
        humus::ReglagesKick r;
        if (ordre == "noms")
        {
            parcourir (r, [] (const char* n, float&) { std::printf ("%s ", n); });
            std::printf ("\n");
        }
        else if (ordre == "kick")
        {
            double bpm = 160.0;
            int n = 0;
            std::cin >> bpm >> n;
            parcourir (r, [] (const char*, float& v) { std::cin >> v; });
            std::vector<float> son (static_cast<size_t> (n));
            humus::KickTek k;
            k.preparer (48000.0);
            k.jouer (r, bpm, 1.0f, 0.0f, 1.0f, 0.0f);
            k.ajouter (son.data(), n);
            std::fwrite (son.data(), sizeof (float), son.size(), stdout);
        }
        else
            return 2;
        std::fflush (stdout);
    }
    return 0;
}
