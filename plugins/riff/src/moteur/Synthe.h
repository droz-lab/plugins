// Droz Riff : la voix de synthese d'une sequence. Une source, puis toujours la meme chaine :
// filtre > saturation > compression avec make-up > largeur. Source, filtre et saturation tournent a quatre fois la frequence.
// C++ pur. preparer() alloue ; tout le reste est temps reel.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace riff
{
enum class Source : uint8_t { analogique = 0, fm, scies, corde, lame, nb };
enum class Filtre : uint8_t { echelle = 0, diode, cri, doubleBande, nb };
enum class Saturation : uint8_t { lampe = 0, bande, transistor, repli, nb };

/** Le son d'une sequence. Coupure en octaves au-dessus de 20 Hz, enveloppe en octaves, declin et tenue en secondes, le reste de 0 a 1. */
struct Son
{
    Source source = Source::analogique;
    Filtre filtre = Filtre::echelle;
    Saturation sat = Saturation::lampe;
    float onde = 0.15f, sub = 0.35f;    // analogique : scie vers carre, sinus d'une octave sous... la fondamentale
    float ratio = 2.0f, indice = 1.6f;  // FM
    float etouffe = 0.0f;               // corde et lame : les notes sans accent durent moins
    float tenue = 0.8f;
    float cut = 4.4f, res = 0.74f, env = 2.3f, dec = 0.22f;
    float drive = 0.42f, chaud = 0.55f;
    float comp = 0.45f, pomp = 0.3f, make = 0.25f;
    float larg = 0.35f;
    float gain = 0.35f;
};

struct SonNomme
{
    const char* nom;
    Son son;
};
constexpr int nbSons = 14;
const std::array<SonNomme, nbSons>& sons() noexcept;

class Voix
{
public:
    void preparer (double frequence, uint32_t graine);
    void vider() noexcept;
    void regler (const Son& x) noexcept { cible = x; }
    /** Ouverture en plus, en octaves (montee, energie). */
    void ouvrir (float octaves) noexcept { ouverture = octaves; }
    /** duree en secondes ; lie : la note precedente glisse vers celle-ci. */
    void jouer (const int* m, int nb, bool accent, bool glisse, float duree, bool lie) noexcept;
    /** Fin de la note tenue : declin court, sans clic, quelle que soit la source. */
    void relacher() noexcept
    {
        porte = 0;
        for (auto& c : corps)
            c.lache = true;
    }
    /** Ajoute n echantillons a L et R. */
    void rendre (float* L, float* R, int n) noexcept;
    /** Vrai si plus rien ne sonne : le moteur ne calcule alors plus rien. */
    bool auRepos() const noexcept { return repos; }
    /** Reduction de gain de la compression, 1 = rien (pour l'interface). */
    float reduction() const noexcept { return red; }

private:
    struct Corps
    {
        bool actif = false, lache = false;
        float fin = 1; // apres relacher
        float f = 110, a = 1, g = 1, d = 0.2f;
        double p1 = 0, p2 = 0, p3 = 0;
        int t = 0;
        int n = 0, i = 0, taille = 0; // corde : retard, tete, taille du tampon
        float q = 0, l = 0;
    };
    static constexpr int maxCorps = 16;

    float alea() noexcept;
    float poly() noexcept;
    double filtrer (double x, double g, double r) noexcept;
    double saturer (double x, double d, double v) noexcept;
    void lancer (float f, bool accent, int nb, float duree) noexcept;
    void adopterDiscrets() noexcept;

    Son p, cible;
    double sr = 48000, fs = 192000;
    int os = 4;
    uint32_t etatAlea = 1;
    float ouverture = 0;
    std::array<Corps, maxCorps> corps {};
    std::vector<float> cordes;
    int tailleCorde = 0;

    int nbAna = 1;
    std::array<double, 6> phase {}, freq {}, but {};
    double amp = 0, eF = 0;
    long long porte = 0;
    bool acc = false;
    std::array<double, 4> s {};
    double fbh = 0, em = 0, de = 0;
    double cutL = 4, resL = 0.5, drL = 0.3;
    std::array<double, 48> fir {}, z {};
    int nFir = 48, zi = 0;
    double dc = 0, dcx = 0, lo = 0, hi = 0, lo2 = 0, co = 0;
    std::vector<float> dl;
    int di = 0;
    double temps = 0;
    struct Peigne
    {
        std::vector<float> b;
        int i = 0;
        float l = 0;
    };
    std::array<Peigne, 4> peignes;
    float declic = 1; // ferme puis rouvre quand la source, le filtre ou la saturation change
    bool repos = true;
    int silence = 0;
    float red = 1;
};
} // namespace riff
