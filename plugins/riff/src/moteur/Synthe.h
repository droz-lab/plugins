// Droz Riff : les voix d'une sequence. Cinq sources, et un filtre par note : une note qui arrive ne rouvre pas les precedentes.
// Ce qui suit le filtre (EQ, saturation, compression) est dans Chaine.h. C++ pur. preparer() alloue ; le reste est temps reel.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace riff
{
enum class Source : uint8_t { analog = 0, fm, wavetable, string, mallet, nb };
enum class Filtre : uint8_t { ladder = 0, diode, scream, vowel, nb };

/** La source et le filtre. Coupure en octaves au-dessus de 20 Hz, enveloppe en octaves, temps en secondes, le reste de 0 a 1. */
struct Son
{
    Source source = Source::analog;
    bool poly = false; // Analog et Wavetable : une ligne qui glisse, ou des notes qui se recouvrent
    float onde = 0.08f, sub = 0.35f;                 // Analog : saw, square puis pulse
    int unisson = 1;                                 // Analog et Wavetable : 1 a 7
    float desaccord = 0.3f;
    int fmType = 0;                                  // Round, Bell, Metal
    float ratio = 2, indice = 1.6f, retour = 0, fmDec = 0.12f;
    int table = 0;                                   // Basic, Vocal, Digital
    float position = 0.3f, warp = 0;
    int corde = 0;                                   // Guitar, Violin, Viola, Cello
    float doigt = 0.4f, place = 0.4f, mute = 0, caisse = 0.5f, claque = 0, pupitre = 0;
    int matiere = 0;                                 // Wood, Metal, Glass
    float durete = 0.4f, anneau = 0.35f, clair = 0.5f, tube = 0.3f;
    float tenue = 0.8f;
    Filtre filtre = Filtre::ladder;
    bool filtreOn = true;
    float cut = 4.4f, res = 0.74f, env = 2.3f, dec = 0.22f, accent = 0.5f, glide = 0.03f;
    float attaqueF = 0.001f;                         // le filtre
    float attaque = 0.001f, tient = 0, relache = 3;  // l'ampli ; tenue est son Decay. A 3 s sans Sustain, la note finit seule
};

/** Une table d'ondes : 8 dessins, chacun en versions de moins en moins riches pour les notes aigues. `q` de 0 a 1. */
float lireTable (int table, float position, double phase, double hz) noexcept;
/** Forme de l'onde analogique, sans correction : pour le dessin. */
float formeAnalog (float onde, double phase) noexcept;

class Voix
{
public:
    void preparer (double frequence, uint32_t graine);
    void vider() noexcept;
    void regler (const Son& x) noexcept { cible = x; }
    /** Ouverture en plus, en octaves (montee, energie). */
    void ouvrir (float octaves) noexcept { ouverture = octaves; }
    /** force de 0 a 1 (0,5 ordinaire, 0,8 et plus accentuee) ; duree en secondes ; lie : la note d'avant glisse vers celle-ci. */
    void jouer (const int* m, int nb, float force, bool glisse, float duree, bool lie) noexcept;
    /** Fin de la note tenue : declin court, sans clic, quelle que soit la source. */
    void relacher() noexcept;
    void relacher (int note) noexcept; // une touche d'un accord ; en mono, rien
    /** Ajoute n echantillons a L et R. */
    void rendre (float* L, float* R, int n) noexcept;
    /** Vrai si plus rien ne sonne : le moteur ne calcule alors plus rien. */
    bool auRepos() const noexcept { return repos; }

private:
    static constexpr int maxCorps = 18, maxUni = 7, pas = 16, nbModes = 5;
    struct EtatFiltre
    {
        std::array<double, 6> s {};
        double fbh = 0;
    };
    struct Corps
    {
        bool actif = false, lache = false, ligne = false; // ligne : mono, suit la porte
        float fin = 1;
        double hz = 110, but = 110;
        float note = 48, force = 0.5f, acc = 0, gain = 1, d = 0.2f, gL = 1, gR = 1;
        std::array<double, maxUni> phase {};
        double p1 = 0, p2 = 0, p3 = 0, fb = 0;
        long long t = 0, porte = 0;
        int attente = 0;
        double amp = 0, eF = 0, aF = 1, chute = 1, g = -1; // chute : ce qui retombe vers Sustain
        std::array<EtatFiltre, 2> f;
        double avant = 0;
        // corde
        int n = 0, i = 0, taille = 0;
        float ap = 0, apx = 0, apy = 0, lp = 0, a = 1, boucle = 0.99f;
        // lame : des modes qui tournent
        std::array<double, nbModes> re {}, im {}, co {}, si {}, de {};
    };

    bool mono() const noexcept { return ! p.poly && (p.source == Source::analog || p.source == Source::wavetable); }
    float alea() noexcept;
    void adopter() noexcept;
    void prendreNote() noexcept;
    Corps& place() noexcept;
    void lancer (double hz, float note, float force, int nb, float duree, int retard, float cents, float pan, float gain) noexcept;
    void pincer (Corps&, size_t k) noexcept;
    void frapper (Corps&) noexcept;
    void rendreCorps (Corps&, size_t k, int n) noexcept;
    double simple (Corps&, size_t k) noexcept; // sources a la frequence de sortie

    Son p, cible;
    double sr = 48000, fs = 192000;
    int os = 4;
    uint32_t etatAlea = 1;
    float ouverture = 0, charge = 0;
    std::array<Corps, maxCorps> corps {};
    std::vector<float> cordes;
    int tailleCorde = 0;
    double cutL = 4, resL = 0.5;
    std::array<double, 48> fir {};
    std::array<std::array<double, 48>, 2> z {};
    int nFir = 48, zi = 0;
    std::array<std::array<double, pas * 4>, 2> somme {};
    bool stereo = false;
    struct Resonance { double b = 0, a1 = 0, a2 = 0, y1 = 0, y2 = 0, pan = 0; };
    std::array<Resonance, 12> caisse {};
    double cx1 = 0, cx2 = 0, caisseL = 0;
    int caisseDe = -1;
    void reglerCaisse (int type) noexcept;
    void reglerFir() noexcept;
    float declic = 1;
    bool repos = true;
    int silence = 0;
};
} // namespace riff
