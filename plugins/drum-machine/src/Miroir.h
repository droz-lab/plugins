// « Joue avec » en miroir (Zomban, 02/01) : quand une partie de Droz Riff joue avec un role du sequenceur, le reglage se voit et
// se change des deux cotes. Protocole : droz/boson.h (LienMiroir). Le lien lui-meme vit dans la structure du sequenceur
// (dds::Structure) ; ici on guette ce que la personne y change, et on y pose ce qui arrive d'en face.
#pragma once

#include <droz/boson.h>

#include <array>
#include <atomic>
#include <cstdint>

class SeqProcessor;

namespace ddm
{
class Miroir
{
public:
    /** Fil audio : un lien pour nous entre dans la file. */
    void entendre (const droz::boson::Evenement& e, uint32_t moi) noexcept;
    /** Fil de l'interface, plusieurs fois par seconde. envoyer : un evenement a ecrire dans Boson. */
    template <typename Envoi> void suivre (SeqProcessor& seq, uint32_t moi, Envoi&& envoyer)
    {
        Sortie s;
        accorder (seq, moi, s);
        for (int i = 0; i < s.nb; ++i)
            envoyer (droz::boson::lienMiroir (droz::boson::Source::drumMachine, s.l[(size_t) i]));
    }
    /** Un projet vient de se rouvrir : ses liens sont deja connus en face, rien a envoyer. */
    void relire() noexcept { aRelire.store (true); }

private:
    static constexpr int nbRoles = 5;
    struct Lien
    {
        uint32_t piste = 0;          // la piste liee, comme dds::Structure::lien
        uint8_t relation = 0;
        bool autre = false;          // c'est l'autre qui s'adapte
        uint32_t partenaire = 0;     // son instance (24 bits) ; 0 : pas encore trouvee
        droz::boson::Partie voix = droz::boson::Partie::tout, part = droz::boson::Partie::tout; // chez lui, chez nous
        uint8_t numero = 0;
        bool connu = false;          // numero est bien le dernier de ce partenaire ; sinon ce qui arrive de lui est accepte
        bool aEnvoyer = false;
    };
    struct Sortie { std::array<droz::boson::LienMiroir, 16> l {}; int nb = 0; };
    void accorder (SeqProcessor&, uint32_t moi, Sortie&);
    void recevoir (SeqProcessor&, uint32_t moi, const droz::boson::LienMiroir&, Sortie&);
    void dire (int role, uint32_t moi, bool retire, Sortie&);
    /** Les roles que ce lien tient ensemble : tous si l'autre joue avec toute la batterie. */
    bool ensemble (int a, int b) const noexcept;

    std::array<Lien, nbRoles> liens {};
    std::array<droz::boson::LienMiroir, 16> recus {};
    std::atomic<uint32_t> ecrit { 0 }, lu { 0 };
    std::atomic<bool> aRelire { true };
};
} // namespace ddm
