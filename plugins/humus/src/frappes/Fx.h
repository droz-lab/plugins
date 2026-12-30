// Le role FX : les frappes de transition de Compost (canal 8, une note par effet, regle `fx-frappes`), fabriquees par
// synthese. Une montee suit la courbe que Compost envoie, et tombe donc pile sur le temps ; sans courbe, elle compte les
// temps. La reverb et l'echo sont ceux de la Droz Drum Machine (Zomban), par leur chemin.
#pragma once

#include "Frappes.h"

#include "drum-machine/src/moteur/Espace.h"

#include <cstdint>

namespace humus
{
/** Les huit pieces de la facade. Numeros stables : un projet les garde. */
enum PieceFx : int { fImpact, fInverse, fRoulement, fMontee, fSouffles, fEcho, f808, fBalayage };

class Fx
{
public:
    /** Les effets, dans l'ordre des notes de Compost : 36 a 45. La Coupure ne sonne pas : les autres roles se taisent. */
    enum Effet : int { impact, coupInverse, roulement, montee, bruitMontant, bruitDescendant, echo, coupure, descente808, balayage, nombreDEffets };
    static constexpr int premiereNote = 36;
    /** L'effet d'une note, -1 si aucun. Les memes effets a chaque octave, pour jouer au clavier. */
    static int effetDe (int numero) noexcept
    {
        const int e = ((numero - premiereNote) % 12 + 12) % 12;
        return e < nombreDEffets ? e : -1;
    }
    static PieceFx pieceDe (int effet) noexcept
    {
        static constexpr PieceFx t[nombreDEffets] = { fImpact, fInverse, fRoulement, fMontee, fSouffles, fSouffles, fEcho, fEcho, f808, fBalayage };
        return t[std::clamp (effet, 0, static_cast<int> (nombreDEffets) - 1)];
    }

    void preparer (double frequence);
    void regler (const ReglagesFrappes&, const MessagesFrappes&) noexcept;
    /** La courbe des FX de Compost, de 0 a 1 (CC 74, 1 ou 71, selon son reglage). */
    void courbe (float valeur) noexcept;
    void transport (double bpm, double noiresParMesure) noexcept;
    /** Rend la piece frappee, -1 si la note n'a pas d'effet. */
    int noteOn (int numero, float velocite) noexcept { return frapper (numero, velocite, false); }
    /** Pour essayer un effet d'un clic : personne ne relachera la note, il finit seul au bout de sa duree. */
    int essayer (int numero, float velocite) noexcept { return frapper (numero, velocite, true); }
    void noteOff (int numero) noexcept;
    void toutRelacher() noexcept;
    /** CC 120 : tout ce qui sonne s'efface en 5 ms ; la reverbe finit seule. */
    void toutEteindre() noexcept;
    /** Un depart de lecture sonne toujours pareil. */
    void recommencer() noexcept { frappees = 0; }
    void toutCouper() noexcept;
    void rendre (float* gauche, float* droite, int nombre) noexcept;
    bool sonne() const noexcept;

private:
    static constexpr int pas = 16;

    struct Voix
    {
        bool active = false, tenue = false, suitCourbe = false, seule = false;
        int effet = 0, numero = 0;
        float force = 0.0f, accord = 0.0f, temps = 1.0f;
        std::int64_t age = 0;
        double noires = 0.0;       // temps ecoule en noires
        float clair = 0.0f;        // Couleur et Eclat, en octaves, adoucis
        float avance = 0.0f;       // 0..1 : ou en est une montee
        float fondu = 1.0f, pasFondu = 0.0f;
        float niveau = 0.0f, pasNiveau = 0.0f; // interpole sur un pas
        float phase[4] {}, increment[4] {};
        std::uint32_t graine = 1u;
        ddm::Svf filtre[2];
        ddm::Satur satur;
        float envoi = 0.0f, envoiEcho = 0.0f;
        float corps = 0.0f, souffle = 0.0f, scies = 0.0f; // les sources, dosees au pas de controle
    };

    int frapper (int numero, float velocite, bool seule) noexcept;
    void relacher (Voix&) noexcept;
    double dureeEnNoires (const Voix&) const noexcept;
    void caler() noexcept;
    void controler (Voix&) noexcept;
    void eteindre (Voix&, float secondes) noexcept;
    static float bruit (Voix&) noexcept;

    float sr = 48000.0f;
    std::array<Voix, 16> voix {};
    ReglagesFrappes reglages;
    MessagesFrappes messages;
    ddm::Reverb reverb;
    ddm::Delai delai;
    double tempo = 120.0, mesure = 4.0;
    float courbeRecue = 0.0f, courbeLisse = 0.0f;
    std::uint32_t courbesRecues = 0, courbesALaNote[16] {};
    float sortie = 1.0f, largeur = 1.0f, drive = 1.0f, compensation = 1.0f, epaisseur = 0.0f;
    ddm::Satur saturG, saturD;
    float partCourbe = 1.0f, partSortie = 1.0f;
    int avantControle = 0;
    std::uint32_t frappees = 0;
};
} // namespace humus
