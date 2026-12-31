// Le lien entre les cibles du mouvement (numeros du moteur, humus::Cible) et les parametres du plugin : l'identifiant
// du potard qui bouge et son nom court dans la liste des liens.
#pragma once

#include "moteur/Moteur.h"

#include <juce_core/juce_core.h>

struct InfoCible
{
    const char* id;
    const char* nom;
};

/** Dans l'ordre de humus::Cible. */
inline const InfoCible& infoCible (int cible) noexcept
{
    static const InfoCible infos[] = {
        { "", "" },
        { "a_forme", "Forme A" }, { "a_epaisseur", "Épaisseur A" }, { "a_niveau", "Niveau A" }, { "a_accord", "Accord A" }, { "a_fin", "Fin A" },
        { "b_forme", "Forme B" }, { "b_epaisseur", "Épaisseur B" }, { "b_niveau", "Niveau B" }, { "b_accord", "Accord B" }, { "b_fin", "Fin B" },
        { "grave", "Grave" }, { "bruit", "Bruit" }, { "bruit_couleur", "Couleur" },
        { "f1_coupure", "Coupure 1" }, { "f1_resonance", "Résonance 1" }, { "f1_env", "Balayage 1" }, { "f1_suivi", "Suivi 1" },
        { "f2_coupure", "Coupure 2" }, { "f2_resonance", "Résonance 2" }, { "f2_env", "Balayage 2" }, { "f2_suivi", "Suivi 2" },
        { "m_energie", "Énergie" }, { "m_souffle", "Souffle" }, { "m_eclat", "Éclat" }, { "m_timbre", "Timbre" },
        { "m_epaisseur", "Épaisseur" }, { "m_espace", "Espace" },
        { "hauteur", "Hauteur" }, { "saturation", "Saturation" },
        { "chene_dose", "Chêne" }, { "tremble_dose", "Tremble" }, { "saule_dose", "Saule" }, { "saule_retours", "Retours" }, { "sequoia_dose", "Séquoia" }
    };
    static_assert (std::size (infos) == humus::nombreDeCibles);
    return infos[juce::jlimit (0, (int) humus::nombreDeCibles - 1, cible)];
}

/** Le numero de cible d'un parametre, 0 s'il ne peut pas bouger. */
inline int cibleDe (const juce::String& id) noexcept
{
    for (int i = 1; i < humus::nombreDeCibles; ++i)
        if (id == infoCible (i).id)
            return i;
    return humus::cAucune;
}
