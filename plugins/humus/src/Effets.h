// Les effets de Canopee poses avec chaque son d'usine : un dosage par style et par voix. Pourquoi ces choix, et leurs
// sources : NOTES.md, « Les effets des presets ». Le nom du preset compte, pas son numero.
#pragma once

#include "Sons.h"
#include "canopee/Canopee.h"

#include <initializer_list>
#include <string_view>

namespace humus
{
/** Les rangs de `canopee::noires`, par leur nom. */
enum Pas : int { pMesure, pBlanche, pNoirePointee, pNoire, pCrochePointee, pNoireTriolet, pCroche, pDoublePointee, pCrocheTriolet, pDouble, pTriple };

/** Un dosage qui s'ecrit en une ligne. */
struct Dosage
{
    canopee::Reglages r;
    Dosage& chene (float dose, float couleur = 0.5f, int sorte = canopee::Chene::chaude) { r.chene = { dose, couleur, sorte }; return *this; }
    Dosage& tremble (int sorte, float dose, float hertz, int pas = pCroche) { r.tremble = { dose, hertz, pas, sorte }; return *this; }
    Dosage& saule (int sorte, int pas, float dose, float retours, float couleur) { r.saule = { dose, retours, couleur, pas, sorte }; return *this; }
    Dosage& sequoia (float dose, float taille, float couleur, float reculMs = 20.0f) { r.sequoia = { dose, taille, couleur, 0.001f * reculMs }; return *this; }
    /** Toujours sur le kick ; sans kick, elle ne fait rien. */
    Dosage& pompe (float dose, float retour, bool tout) { r.pompe = { dose, retour, false, tout }; return *this; }
};

inline canopee::Reglages effetsDuPreset (std::string_view style, Role role)
{
    using C = canopee::Chene;
    using T = canopee::Tremble;
    using S = canopee::Saule;
    const auto est = [style] (std::initializer_list<std::string_view> noms) {
        for (const auto n : noms)
            if (n == style)
                return true;
        return false;
    };
    const bool basse = role == Role::basse, batterie = role == Role::batterie, nappe = role == Role::nappe, accords = role == Role::accords,
               solo = role == Role::melodie || role == Role::arpege || role == Role::contrechant, fx = role == Role::fx;
    // Dans un meme style, l'arpege et le contrechant restent derriere la melodie.
    const float derriere = role == Role::melodie ? 1.0f : 0.8f;
    Dosage d;

    // La basse reste au centre et sans queue ; la batterie a deja la reverbe et l'echo de son kit. Le chene seul les touche.
    if (basse || batterie)
    {
        if (est ({ "mentalcore", "acidcore", "tribe" }))
            basse ? d.chene (0.2f, 0.5f, C::dure) : d.chene (0.15f, 0.5f, C::dure);
        else if (est ({ "acid" }) && basse)
            d.chene (0.3f);
        else if (est ({ "techno", "techno-roulante", "trip-hop", "rock-psyche", "dub", "reggae" }) && basse)
            d.chene (0.15f, 0.4f);
        else if (est ({ "lofi", "trip-hop" }) && batterie)
            d.chene (0.18f, 0.35f);
        return d.r;
    }

    // 1. Psytrance
    if (est ({ "psychill", "psybient", "ambient", "chillgressive", "chillout" }))
    {
        const bool large = est ({ "psybient", "ambient" });
        const float taille = large ? 0.85f : 0.7f;
        if (nappe)
            d.tremble (T::choeur, 0.35f, 0.25f).sequoia (0.4f, taille, 0.5f, 40.0f);
        else if (accords)
            d.tremble (T::phaser, 0.3f, 0.12f).saule (S::bande, pCrochePointee, 0.2f, 0.45f, 0.4f).sequoia (0.3f, taille, 0.45f, 30.0f);
        else if (solo)
            d.saule (S::pingPong, large ? pNoire : pCrochePointee, 0.28f * derriere, 0.5f, 0.45f).sequoia (0.3f * derriere * derriere, taille, 0.5f, 40.0f);
        else
            d.saule (S::pingPong, pNoirePointee, 0.25f, 0.55f, 0.45f).sequoia (0.4f, 0.85f, 0.5f);
        if (est ({ "chillgressive" }) && ! fx)
            d.pompe (0.5f, 0.6f, nappe);
    }
    else if (est ({ "psytrance", "psy-progressive", "psy-groovy", "full-on", "forest", "dark-psy", "hitech", "goa" }))
    {
        const bool sombre = est ({ "forest", "dark-psy" }), vite = est ({ "hitech" }), lent = est ({ "psy-progressive", "psy-groovy" });
        const float taille = vite ? 0.3f : sombre ? 0.6f : 0.5f, couleur = sombre ? 0.35f : 0.55f;
        if (nappe)
            d.tremble (T::phaser, 0.3f, 0.1f).sequoia (vite ? 0.15f : 0.28f, taille + 0.15f, couleur, 20.0f).pompe (0.6f, 0.5f, true);
        else if (accords)
            d.saule (S::pingPong, pCrochePointee, 0.2f, 0.4f, couleur).sequoia (0.15f, taille, couleur).pompe (0.6f, 0.5f, false);
        else if (solo)
            d.saule (S::pingPong, pCrochePointee, (est ({ "goa" }) ? 0.3f : 0.24f) * derriere, est ({ "goa" }) || lent ? 0.48f : 0.38f, couleur)
                .sequoia (vite ? 0.08f : 0.14f, taille, couleur).pompe (0.6f, 0.5f, false);
        else
            d.saule (S::pingPong, pCrochePointee, 0.25f, 0.5f, couleur).sequoia (0.28f, 0.7f, couleur).pompe (0.5f, 0.5f, false);
    }
    // 2. Tekno
    else if (est ({ "mentalcore", "acidcore", "tribe" }))
    {
        if (nappe)
            d.chene (0.15f, 0.4f).sequoia (0.25f, 0.65f, 0.4f).pompe (0.75f, 0.6f, true);
        else if (fx)
            d.chene (0.2f, 0.5f, C::dure).saule (S::pingPong, pCrochePointee, 0.25f, 0.5f, 0.45f).sequoia (0.25f, 0.65f, 0.4f);
        else
            d.chene (role == Role::contrechant ? 0.12f : 0.22f, 0.5f, C::dure) /* ces sons saturent deja beaucoup */.saule (S::pingPong, pCrochePointee, 0.18f * derriere, 0.38f, 0.45f)
                .sequoia (0.1f, 0.45f, 0.4f).pompe (0.5f, 0.5f, true);
    }
    else if (est ({ "acid" }))
        d.chene (fx ? 0.0f : 0.3f).saule (S::pingPong, pCrochePointee, 0.18f, 0.4f, 0.5f).sequoia (0.12f, 0.45f, 0.45f).pompe (0.5f, 0.5f, nappe);
    // 3. Reggae, dub, ska
    else if (est ({ "dub" }))
    {
        if (nappe)
            d.sequoia (0.25f, 0.5f, 0.35f);
        else // le petit sequoia sombre tient lieu de reverbe a ressort
            d.saule (S::bande, role == Role::melodie ? pNoire : pCrochePointee, fx ? 0.4f : 0.35f * derriere, 0.6f, 0.35f).sequoia (0.18f, 0.35f, 0.4f, 0.0f);
    }
    else if (est ({ "reggae" }))
    {
        if (nappe)
            d.sequoia (0.18f, 0.45f, 0.4f);
        else
            d.saule (S::bande, pCrochePointee, accords ? 0.14f : 0.2f, 0.42f, 0.35f).sequoia (0.14f, 0.35f, 0.4f, 0.0f);
    }
    else if (est ({ "ska" }))
        d.sequoia (0.1f, 0.3f, 0.45f, 0.0f);
    // 4. Funk, disco, synthwave
    else if (est ({ "synthwave", "pop-synthe" }))
    {
        const float part = est ({ "synthwave" }) ? 1.0f : 0.7f;
        if (nappe || accords)
            d.tremble (T::choeur, 0.5f * part, 0.5f).sequoia (0.25f * part, 0.6f, 0.55f).pompe (0.35f * part, 0.5f, true);
        else
            d.tremble (T::choeur, 0.25f * part, 0.6f).saule (S::stereo, pCrochePointee, 0.2f * part * derriere, 0.38f, 0.5f).sequoia (0.2f * part, 0.55f, 0.55f);
    }
    else if (est ({ "disco" }))
    {
        if (nappe || accords)
            d.tremble (nappe ? T::choeur : T::phaser, 0.3f, nappe ? 0.6f : 0.35f);
        d.sequoia (nappe ? 0.2f : 0.12f, 0.45f, 0.55f);
    }
    else if (est ({ "soul-funk", "soul-ballade", "afrobeat" }))
        d.sequoia (est ({ "soul-ballade" }) ? 0.16f : 0.09f, 0.4f, 0.5f);
    // 5. Trip-hop, hip-hop, cloud
    else if (est ({ "trip-hop" }))
        d.chene (nappe || fx ? 0.0f : accords || role == Role::melodie ? 0.12f : 0.05f, 0.35f).saule (S::bande, pNoire, nappe ? 0.0f : 0.18f * derriere, 0.42f, 0.35f).sequoia (0.22f, 0.6f, 0.4f);
    else if (est ({ "lofi" }))
        d.chene (fx ? 0.0f : 0.2f, 0.3f).tremble (T::choeur, 0.3f, 0.4f).sequoia (0.12f, 0.4f, 0.35f);
    else if (est ({ "cloud" }))
        d.tremble (T::choeur, nappe || accords ? 0.35f : 0.0f, 0.3f).saule (S::pingPong, pNoire, solo ? 0.22f * derriere : 0.0f, 0.45f, 0.4f).sequoia (0.35f, 0.8f, 0.45f, 30.0f);
    else if (est ({ "trap" }))
        d.saule (S::pingPong, pCrochePointee, solo ? 0.15f : 0.0f, 0.35f, 0.4f).sequoia (0.18f, 0.55f, 0.45f);
    else if (est ({ "hip-hop" }))
        d.chene (fx ? 0.0f : 0.12f, 0.4f).sequoia (0.08f, 0.35f, 0.4f);
    // 6. Post-rock et rock psyche. L'ordre des pedales : saturation, delai, reverbe.
    else if (est ({ "post-rock" }))
    {
        if (! nappe)
            d.saule (S::stereo, solo ? pCrochePointee : pNoire, solo ? 0.2f : 0.14f, 0.45f, 0.45f);
        d.sequoia (nappe ? 0.32f : solo ? 0.26f : 0.2f, 0.8f, 0.45f, 50.0f);
    }
    else if (est ({ "rock-psyche" }))
    {
        d.tremble (T::phaser, nappe || accords ? 0.5f : 0.25f, 0.35f).sequoia (0.18f, 0.5f, 0.45f);
        if (! nappe)
            d.saule (S::bande, pNoire, 0.18f, 0.42f, 0.4f);
    }
    // 7. Classique : une salle, rien d'autre
    else if (est ({ "classique", "classique-prelude", "classique-valse" }))
        d.sequoia (nappe ? 0.25f : 0.2f, 0.6f, 0.45f, 25.0f);
    // Les autres styles electroniques
    else if (est ({ "dub-techno" }))
    {
        if (nappe)
            d.sequoia (0.3f, 0.75f, 0.35f).pompe (0.5f, 0.6f, true);
        else
            d.saule (S::bande, pCrochePointee, (accords ? 0.4f : 0.28f), 0.6f, 0.35f).sequoia (0.25f, 0.7f, 0.35f).pompe (0.55f, 0.6f, false);
    }
    else if (est ({ "deep-house", "house", "techno", "techno-roulante", "drum-and-bass" }))
    {
        const bool profond = est ({ "deep-house" });
        if (nappe)
            d.sequoia (0.22f, 0.6f, 0.45f).pompe (0.55f, 0.6f, true);
        else if (accords)
            d.tremble (T::choeur, profond ? 0.3f : 0.0f, 0.4f).saule (S::pingPong, pCrochePointee, profond ? 0.2f : 0.12f, 0.4f, 0.4f).sequoia (0.16f, 0.5f, 0.45f).pompe (0.5f, 0.5f, true);
        else
            d.saule (S::pingPong, pCrochePointee, 0.18f * derriere, 0.4f, 0.45f).sequoia (0.15f, 0.5f, 0.45f).pompe (0.5f, 0.5f, false);
    }
    // Les styles d'instruments : la piece, plus ou moins grande
    else if (est ({ "country", "country-boom-chicka" }))
    {
        if (role == Role::melodie)
            d.saule (S::bande, pDouble, 0.16f, 0.0f, 0.45f); // une seule repetition courte
        d.sequoia (0.1f, 0.35f, 0.5f);
    }
    else if (est ({ "pop-ballade", "jazz-ballade", "folk", "metal-lent" }))
        d.sequoia (nappe ? 0.24f : 0.18f, 0.55f, 0.5f);
    else if (est ({ "metal", "metal-six-huit", "punk", "pop-punk", "punk-hardcore" }))
        d.sequoia (nappe ? 0.14f : 0.07f, 0.35f, 0.45f);
    else // blues, jazz, bossa, salsa, reggaeton, pop rock
        d.sequoia (nappe ? 0.16f : 0.11f, 0.4f, 0.5f);
    // Ces nappes pompaient deja seules, a la noire, avant la vraie pompe : elles gardent leur battement sans kick.
    if (nappe && est ({ "house", "chillgressive", "psy-progressive", "full-on", "tribe" }))
        d.r.pompe.chaqueTemps = true;
    // Celle-ci joue deja sur le contretemps, par une Onde.
    if (nappe && est ({ "psy-groovy" }))
        d.r.pompe.dose = 0.0f;
    return d.r;
}

/** Les effets d'un son d'usine. Un son vide (preset 0) : aucun. */
inline canopee::Reglages effetsDuSon (const SonUsine& son)
{
    if (son.preset <= 0 || son.role == Role::libre)
        return {};
    return effetsDuPreset (preset (son.preset).id, son.role);
}
} // namespace humus
