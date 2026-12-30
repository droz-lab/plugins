// Les sons d'usine de Humus : seize jeux (un par esthetique de la banque principale de Compost, plus Acid), trois sons
// par jeu (Basse, Melodie, Nappe). C++ pur, sans JUCE, comme le moteur : le plugin, les tests et l'outil de
// demonstration lisent la meme table, et Compost pourra l'embarquer avec le moteur.
//
// Un son ne touche ni au Role, ni au Volume, ni au cadenas : ils appartiennent au morceau.
// Numeros et identifiants stables a vie : Compost envoie le numero du jeu (CC 119), un projet garde l'identifiant.
// On ajoute a la fin, on ne renumerote jamais.
#pragma once

#include "moteur/Moteur.h"

#include <cstring>
#include <vector>

namespace humus
{
constexpr int nombreDeJeux = 16;
constexpr int controleurDuJeu = 119; // CC envoye par Compost : la valeur est le numero du jeu, de 1 a 16

struct Jeu
{
    const char* id;
    const char* nom;     // le nom montre (UTF-8)
    const char* cle;     // le champ « esthetique » de plugins/compost/recettes/banque/repertoire.json ; vide : aucun
    int famille;         // colonne de la grille
};

constexpr int nombreDeFamilles = 5;
inline const char* nomDeFamille (int famille) noexcept
{
    static const char* const noms[nombreDeFamilles] = { "Savant", "Chanson et guitares", "Blues, jazz, soul, hip-hop",
                                                        "Caraïbes et Amérique latine", "Électronique" };
    return noms[std::clamp (famille, 0, nombreDeFamilles - 1)];
}

/** Le jeu numero 1 a 16. */
inline const Jeu& jeu (int numero) noexcept
{
    static const Jeu jeux[nombreDeJeux] = {
        { "classique", "Classique", "Classique", 0 },
        { "pop", "Pop rock", "Pop rock", 1 },
        { "folk", "Folk et country", "Folk et country", 1 },
        { "metal", "Metal", "Metal", 1 },
        { "punk", "Punk", "Punk", 1 },
        { "blues", "Blues", "Blues", 2 },
        { "jazz", "Jazz", "Jazz", 2 },
        { "soul", "Soul et funk", "Soul et funk", 2 },
        { "hiphop", "Hip-hop", "Hip-hop", 2 },
        { "reggae", "Reggae", "Reggae", 3 },
        { "latin", "Latin et Brésil", "Latin et Bresil", 3 },
        { "chillout", "Chillout et downtempo", "Chillout et Downtempo", 4 },
        { "electro", "Electro", "Electro", 4 },
        { "techno", "Techno", "Techno", 4 },
        { "psytrance", "Psytrance et goa", "Psytrance et Goa", 4 },
        { "acid", "Acid", "", 4 }
    };
    return jeux[std::clamp (numero, 1, nombreDeJeux) - 1];
}
constexpr int jeuDeDepart = 15; // Psytrance : le jeu pris quand on choisit un role sur un Humus tout neuf

struct SonUsine
{
    const char* id;
    const char* nom;
    int jeu;      // 1 a 16
    Role role;    // basse, melodie ou nappe
    Reglages reglages;
};

namespace detail
{
// Raccourcis d'ecriture de la table.
enum : int { analogique, harmoniques, voyelles, resonance, creuse, fmDouce, fmCreuse, fmCloche };
enum : int { p8mes, p4mes, p2mes, p1mes, p2, p4p, p4, p8p, p4t, p8, p16p, p8t, p16, p16t, p32 }; // rangs de noiresParTour

/** Le depart de chaque role : tout ce qu'un son ne precise pas. */
inline Reglages base (Role role) noexcept
{
    Reglages r;
    r.role = role;
    r.mouvement = 1.0f;
    r.liens = {};
    r.ondes[0] = { FormeOnde::sinus, true, p1mes, 1.0f, false };
    r.ondes[1] = { FormeOnde::sinus, true, p4, 1.0f, false };
    r.ondes[2] = { FormeOnde::sinus, true, p16, 1.0f, false };
    r.phaseZero = role != Role::nappe;
    return r;
}
/** Vibrato : l'Onde 3, libre, sur la Hauteur. `dose` 0,008 = environ un cinquieme de demi-ton de chaque cote. */
inline void vibrato (Reglages& r, float hertz, float dose) noexcept
{
    r.ondes[2] = { FormeOnde::sinus, false, p16, hertz, false };
    r.liens[7] = { sOnde3, cHauteur, dose };
}
/** Une source de plus sur un reglage, dans la premiere place libre. */
inline void lier (Reglages& r, int source, int cible, float dose) noexcept
{
    for (auto& l : r.liens)
        if (l.source == sAucune)
        {
            l = { source, cible, dose };
            return;
        }
}
/** Met les sources du son a la bonne force : tous les sons d'un role sortent au meme niveau (`Humus_demo calibrer`). */
inline void calibrer (Reglages& r, float facteur) noexcept
{
    for (float* v : { &r.a.niveau, &r.b.niveau, &r.grave, &r.bruit })
        *v = std::round (std::clamp (*v * facteur, 0.0f, 1.0f) * 1000.0f) / 1000.0f;
}

inline std::vector<SonUsine> fabriquer()
{
    std::vector<SonUsine> s;
    s.reserve (nombreDeJeux * 3);
    // `niveau` : le facteur de calibrage, mesure (voir `calibrer`).
    const auto ajouter = [&s] (int numero, Role role, const char* id, const char* nom, float niveau, auto&& regler) {
        auto r = base (role);
        regler (r);
        calibrer (r, niveau);
        s.push_back ({ id, nom, numero, role, r });
    };
    using enum TypeFiltre;
    using enum Geste;
    constexpr auto B = Role::basse, M = Role::melodie, N = Role::nappe;

    // --- 1. Classique
    ajouter (1, B, "humus-classique-basse", "Violoncelle", 0.646f, [] (Reglages& r) {
        r.a = { analogique, 0.05f, 0.12f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.35f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 750.0f, 0.12f, 0.2f, 0.4f };
        r.geste = souffle; r.duree = 0.45f; r.saturation = 0.1f; r.glisse = 0.03f; r.accent = 0.3f;
        vibrato (r, 5.2f, 0.005f);
    });
    ajouter (1, M, "humus-classique-melodie", "Flûte", 0.954f, [] (Reglages& r) {
        r.a = { fmDouce, 0.16f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.12f, 0.0f, 0.4f, 0, 0.0f, 3.0f };
        r.bruit = 0.22f; r.bruitCouleur = 0.6f;
        r.f1 = { passeBas, 2200.0f, 0.1f, 0.15f, 0.6f };
        r.geste = souffle; r.duree = 0.4f; r.saturation = 0.05f; r.glisse = 0.025f; r.accent = 0.3f;
        vibrato (r, 5.4f, 0.006f);
    });
    ajouter (1, N, "humus-classique-nappe", "Ensemble de cordes", 0.738f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.1f, 0.35f, 0.6f, -1, 0.0f, 5.0f };
        r.f1 = { passeBas, 1500.0f, 0.08f, 0.15f, 0.5f };
        r.geste = frotte; r.duree = 0.4f; r.saturation = 0.08f; r.espace = 0.65f;
        vibrato (r, 4.8f, 0.003f);
    });

    // --- 2. Pop rock : les synthes des annees 80
    ajouter (2, B, "humus-pop-basse", "Basse synthwave", 0.839f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.15f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.6f, 0, 0.0f, 6.0f };
        r.grave = 0.5f;
        r.f1 = { echelle, 260.0f, 0.3f, 0.5f, 0.4f };
        r.geste = frappe; r.duree = 0.55f; r.saturation = 0.4f;
    });
    ajouter (2, M, "humus-pop-melodie", "Lead années 80", 0.642f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, -1, 0.0f, 4.0f };
        r.f1 = { echelle, 1500.0f, 0.2f, 0.3f, 0.6f };
        r.geste = tenu; r.duree = 0.7f; r.saturation = 0.25f; r.glisse = 0.05f; r.espace = 0.6f;
        vibrato (r, 5.6f, 0.007f);
    });
    ajouter (2, N, "humus-pop-nappe", "Nappe années 80", 0.835f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.5f, 0.9f, 0, 0.0f, -4.0f };
        r.b = { analogique, 0.65f, 0.2f, 0.7f, 0, 0.0f, 6.0f };
        r.f1 = { echelle, 900.0f, 0.15f, 0.3f, 0.5f };
        r.geste = souffle; r.duree = 0.7f; r.saturation = 0.1f; r.espace = 0.62f;
        r.ondes[0] = { FormeOnde::sinus, false, p1mes, 0.45f, false };
        lier (r, sOnde1, cFormeB, 0.12f); // la largeur du carre qui respire
        r.ondes[1] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde2, cCoupure1, 0.05f);
    });

    // --- 3. Folk et country : cordes pincees
    ajouter (3, B, "humus-folk-basse", "Contrebasse folk", 1.000f, [] (Reglages& r) {
        r.a = { fmDouce, 0.3f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.25f; r.bruit = 0.05f; r.bruitCouleur = 0.3f;
        r.f1 = { passeBas, 420.0f, 0.12f, 0.3f, 0.4f };
        r.geste = pince; r.duree = 0.36f; r.saturation = 0.25f; r.accent = 0.35f;
    });
    ajouter (3, M, "humus-folk-melodie", "Guitare pincée", 1.000f, [] (Reglages& r) {
        r.a = { harmoniques, 0.55f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmDouce, 0.35f, 0.0f, 0.5f, 0, 0.0f, 4.0f };
        r.f1 = { passeBas, 700.0f, 0.08f, 0.38f, 0.6f };
        r.geste = pince; r.duree = 0.34f; r.saturation = 0.1f; r.accent = 0.4f;
    });
    ajouter (3, N, "humus-folk-nappe", "Harmonium", 0.954f, [] (Reglages& r) {
        r.a = { harmoniques, 0.6f, 0.12f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { creuse, 0.15f, 0.0f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.55f;
        r.f1 = { passeBas, 1600.0f, 0.15f, 0.1f, 0.4f };
        r.geste = souffle; r.duree = 0.5f; r.saturation = 0.12f; r.espace = 0.45f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.6f, false };
        lier (r, sOnde1, cSouffle, 0.05f); // le soufflet n'est jamais tout a fait regulier
    });

    // --- 4. Metal
    ajouter (4, B, "humus-metal-basse", "Basse saturée", 0.330f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.1f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.6f, 0.0f, 0.6f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 1100.0f, 0.2f, 0.25f, 0.4f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.9f; r.accent = 0.4f;
    });
    ajouter (4, M, "humus-metal-melodie", "Guitare saturée", 0.356f, [] (Reglages& r) {
        r.a = { analogique, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { resonance, 0.4f, 0.1f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 2400.0f, 0.3f, 0.12f, 0.5f };
        r.geste = tenu; r.duree = 0.7f; r.saturation = 0.95f; r.glisse = 0.04f; r.accent = 0.4f;
        vibrato (r, 5.8f, 0.009f);
    });
    ajouter (4, N, "humus-metal-nappe", "Chœur sombre", 0.564f, [] (Reglages& r) {
        r.a = { voyelles, 0.12f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.05f, 0.3f, 0.8f, -1, 0.0f, 6.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.4f;
        r.f1 = { passeBas, 520.0f, 0.12f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.2f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::derive, true, p2mes, 1.0f, false };
        lier (r, sOnde1, cTimbre, 0.1f);
    });

    // --- 5. Punk
    ajouter (5, B, "humus-punk-basse", "Basse au médiator", 0.375f, [] (Reglages& r) {
        r.a = { analogique, 0.7f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.0f, 0.6f, 0, 0.0f, 5.0f };
        r.f1 = { passeBas, 700.0f, 0.2f, 0.42f, 0.4f };
        r.geste = frappe; r.duree = 0.6f; r.saturation = 0.7f;
    });
    ajouter (5, M, "humus-punk-melodie", "Lead nasillard", 0.375f, [] (Reglages& r) {
        r.a = { analogique, 0.82f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.0f, 0.5f, 0, 0.0f, 9.0f };
        r.f1 = { passeBas, 2600.0f, 0.3f, 0.2f, 0.5f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.72f; r.accent = 0.4f;
    });
    ajouter (5, N, "humus-punk-nappe", "Orgue de garage", 0.775f, [] (Reglages& r) {
        r.a = { creuse, 0.4f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 2800.0f, 0.15f, 0.05f, 0.4f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.4f; r.espace = 0.4f;
        vibrato (r, 6.6f, 0.006f);
    });

    // --- 6. Blues
    ajouter (6, B, "humus-blues-basse", "Basse ronde", 0.783f, [] (Reglages& r) {
        r.a = { fmDouce, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.3f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 380.0f, 0.1f, 0.28f, 0.5f };
        r.geste = pince; r.duree = 0.48f; r.saturation = 0.28f; r.glisse = 0.025f; r.accent = 0.4f;
    });
    ajouter (6, M, "humus-blues-melodie", "Harmonica", 0.594f, [] (Reglages& r) {
        r.a = { analogique, 0.72f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.3f, 0.0f, 0.7f, 0, 0.0f, 7.0f };
        r.bruit = 0.12f; r.bruitCouleur = 0.6f;
        r.f1 = { passeBas, 1100.0f, 0.25f, 0.12f, 0.4f };
        r.geste = souffle; r.duree = 0.3f; r.saturation = 0.45f; r.glisse = 0.06f; r.accent = 0.4f;
        vibrato (r, 5.5f, 0.007f);
        lier (r, sOnde3, cSouffle, 0.08f);
    });
    ajouter (6, N, "humus-blues-nappe", "Orgue tournant", 0.612f, [] (Reglages& r) {
        r.a = { creuse, 0.25f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.18f, 0.15f, 0.8f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 2000.0f, 0.1f, 0.05f, 0.4f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.35f; r.espace = 0.6f;
        vibrato (r, 6.3f, 0.005f); // la cabine : la hauteur, l'eclat et la largeur tournent ensemble
        lier (r, sOnde3, cEclat, 0.04f);
        lier (r, sOnde3, cEspace, 0.3f);
    });

    // --- 7. Jazz
    ajouter (7, B, "humus-jazz-basse", "Contrebasse jazz", 0.946f, [] (Reglages& r) {
        r.a = { fmDouce, 0.38f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.15f, 0.0f, 0.6f, 0, 0.0f, 0.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.35f;
        r.f1 = { passeBas, 320.0f, 0.15f, 0.33f, 0.5f };
        r.geste = pince; r.duree = 0.52f; r.saturation = 0.1f; r.glisse = 0.03f; r.accent = 0.35f;
    });
    ajouter (7, M, "humus-jazz-melodie", "Trompette bouchée", 0.731f, [] (Reglages& r) {
        r.a = { resonance, 0.24f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.0f, 0.4f, 0, 0.0f, 0.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.55f;
        r.f1 = { passeBas, 1400.0f, 0.2f, 0.25f, 0.5f };
        r.geste = souffle; r.duree = 0.32f; r.saturation = 0.15f; r.glisse = 0.03f; r.accent = 0.4f;
        vibrato (r, 5.0f, 0.006f);
    });
    ajouter (7, N, "humus-jazz-nappe", "Piano électrique", 1.000f, [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
    });

    // --- 8. Soul et funk
    ajouter (8, B, "humus-soul-basse", "Basse funk", 1.000f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 0, 0.0f, 4.0f };
        r.f1 = { echelle, 230.0f, 0.55f, 0.58f, 0.4f };
        r.geste = frappe; r.duree = 0.45f; r.saturation = 0.3f; r.accent = 0.7f; r.glisse = 0.02f;
    });
    ajouter (8, M, "humus-soul-melodie", "Clavinet", 1.000f, [] (Reglages& r) {
        r.a = { analogique, 0.85f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { resonance, 0.55f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 1300.0f, 0.35f, 0.38f, 0.5f };
        r.f2 = { passeHaut, 350.0f, 0.1f, 0.0f, 0.5f };
        r.routage = Routage::serie;
        r.geste = pince; r.duree = 0.2f; r.saturation = 0.3f; r.accent = 0.6f;
    });
    ajouter (8, N, "humus-soul-nappe", "Cordes disco", 0.794f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.4f, 0.6f, 1, 0.0f, -5.0f };
        r.f1 = { passeBas, 2600.0f, 0.1f, 0.15f, 0.4f };
        r.geste = souffle; r.duree = 0.55f; r.saturation = 0.12f; r.espace = 0.7f;
        vibrato (r, 5.7f, 0.004f);
    });

    // --- 9. Hip-hop
    ajouter (9, B, "humus-hiphop-basse", "Basse 808", 0.649f, [] (Reglages& r) {
        r.a = { fmDouce, 0.1f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 500.0f, 0.05f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.6f; r.saturation = 0.42f; r.glisse = 0.09f; r.accent = 0.3f;
    });
    ajouter (9, M, "humus-hiphop-melodie", "Sifflet west coast", 0.727f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 0.8f, 1, 0.0f, 0.0f };
        r.b = { fmDouce, 0.05f, 0.0f, 0.8f, 1, 0.0f, 0.0f };
        r.f1 = { echelle, 1500.0f, 0.2f, 0.1f, 0.6f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.12f; r.glisse = 0.11f; r.modeGlisse = ModeGlisse::toujours;
        vibrato (r, 5.3f, 0.007f);
    });
    ajouter (9, N, "humus-hiphop-nappe", "Clavier sur cassette", 1.000f, [] (Reglages& r) {
        r.a = { fmDouce, 0.28f, 0.1f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.2f, 0.2f, 0.5f, 0, 0.0f, -6.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.7f;
        r.f1 = { passeBas, 900.0f, 0.1f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.65f; r.saturation = 0.4f; r.espace = 0.45f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 1.1f, false };
        lier (r, sOnde1, cHauteur, 0.007f); // la bande qui pleure
    });

    // --- 10. Reggae
    ajouter (10, B, "humus-reggae-basse", "Basse dub", 0.597f, [] (Reglages& r) {
        r.a = { harmoniques, 0.22f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.35f;
        r.f1 = { passeBas, 230.0f, 0.15f, 0.12f, 0.3f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.25f; r.glisse = 0.03f; r.accent = 0.3f;
    });
    ajouter (10, M, "humus-reggae-melodie", "Mélodica", 0.657f, [] (Reglages& r) {
        r.a = { analogique, 0.6f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.7f, 0.0f, 0.5f, 0, 0.0f, 6.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBas, 1900.0f, 0.12f, 0.15f, 0.5f };
        r.geste = souffle; r.duree = 0.3f; r.saturation = 0.15f; r.accent = 0.3f;
        vibrato (r, 5.0f, 0.005f);
    });
    ajouter (10, N, "humus-reggae-nappe", "Orgue bulle", 0.961f, [] (Reglages& r) {
        r.a = { creuse, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.1f, 0.0f, 0.7f, 1, 0.0f, 0.0f };
        r.f1 = { passeBas, 1100.0f, 0.2f, 0.25f, 0.4f };
        r.geste = pince; r.duree = 0.4f; r.saturation = 0.2f; r.espace = 0.4f; r.phaseZero = true;
        vibrato (r, 6.0f, 0.003f);
    });

    // --- 11. Latin et Bresil
    ajouter (11, B, "humus-latin-basse", "Basse tumbao", 0.998f, [] (Reglages& r) {
        r.a = { fmDouce, 0.45f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.15f, 0.0f, 0.4f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 480.0f, 0.2f, 0.32f, 0.4f };
        r.geste = pince; r.duree = 0.38f; r.saturation = 0.2f; r.glisse = 0.02f; r.accent = 0.5f;
    });
    ajouter (11, M, "humus-latin-melodie", "Marimba", 1.000f, [] (Reglages& r) {
        r.a = { fmCloche, 0.14f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmDouce, 0.05f, 0.0f, 0.7f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 1600.0f, 0.05f, 0.35f, 0.7f };
        r.geste = pince; r.duree = 0.24f; r.saturation = 0.08f; r.accent = 0.4f;
    });
    ajouter (11, N, "humus-latin-nappe", "Section de cuivres", 1.000f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.22f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.15f, 0.0f, 0.5f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 650.0f, 0.12f, 0.42f, 0.5f };
        r.geste = souffle; r.duree = 0.42f; r.saturation = 0.25f; r.espace = 0.5f;
        vibrato (r, 5.2f, 0.003f);
    });

    // --- 12. Chillout et downtempo
    ajouter (12, B, "humus-chillout-basse", "Grave doux", 0.653f, [] (Reglages& r) {
        r.a = { fmDouce, 0.14f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.25f, 0.2f, 0.4f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 300.0f, 0.1f, 0.22f, 0.4f };
        r.geste = souffle; r.duree = 0.3f; r.saturation = 0.18f; r.glisse = 0.06f; r.accent = 0.3f;
    });
    ajouter (12, M, "humus-chillout-melodie", "Cloche de verre", 1.000f, [] (Reglages& r) {
        r.a = { fmCloche, 0.28f, 0.15f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { creuse, 0.7f, 0.2f, 0.35f, 0, 0.0f, 5.0f };
        r.f1 = { passeBas, 2400.0f, 0.1f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.58f; r.saturation = 0.08f; r.espace = 0.5f; r.accent = 0.3f;
        r.ondes[0] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.05f);
    });
    ajouter (12, N, "humus-chillout-nappe", "Brume", 0.620f, [] (Reglages& r) {
        r.a = { voyelles, 0.3f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.45f, 0.5f, 0.7f, -1, 0.0f, 7.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.75f;
        r.f1 = { passeBas, 480.0f, 0.18f, 0.16f, 0.5f };
        r.geste = frotte; r.duree = 0.62f; r.saturation = 0.08f; r.espace = 0.66f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cTimbre, 0.18f);
        lier (r, sPression, cEclat, 0.15f);
    });

    // --- 13. Electro (house, deep house, drum and bass)
    ajouter (13, B, "humus-electro-basse", "Basse house", 0.905f, [] (Reglages& r) {
        r.a = { fmCreuse, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.grave = 0.3f;
        r.f1 = { echelle, 380.0f, 0.2f, 0.4f, 0.5f };
        r.geste = frappe; r.duree = 0.52f; r.saturation = 0.25f;
    });
    ajouter (13, M, "humus-electro-melodie", "Pincé large", 1.000f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 480.0f, 0.25f, 0.55f, 0.6f };
        r.geste = pince; r.duree = 0.3f; r.saturation = 0.2f; r.espace = 0.55f; r.accent = 0.6f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.07f);
    });
    ajouter (13, N, "humus-electro-nappe", "Nappe filtrée", 0.850f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.55f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.25f, 0.4f, 0.6f, -1, 0.0f, 4.0f };
        r.f1 = { echelle, 650.0f, 0.35f, 0.2f, 0.4f };
        r.geste = tenu; r.duree = 0.6f; r.saturation = 0.18f; r.espace = 0.62f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.13f);
        lier (r, sOnde2, cSouffle, 0.18f); // creux sur le temps, plein sur le contretemps
    });

    // --- 14. Techno
    ajouter (14, B, "humus-techno-basse", "Basse roulante", 0.664f, [] (Reglages& r) {
        r.a = { analogique, 0.15f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.4f;
        r.f1 = { echelle, 210.0f, 0.38f, 0.4f, 0.3f };
        r.geste = frappe; r.duree = 0.46f; r.saturation = 0.55f;
        r.ondes[0] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.07f);
    });
    ajouter (14, M, "humus-techno-melodie", "Séquence métal", 0.972f, [] (Reglages& r) {
        r.a = { fmCloche, 0.35f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.4f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { echelle, 700.0f, 0.4f, 0.42f, 0.4f };
        r.geste = frappe; r.duree = 0.42f; r.saturation = 0.35f; r.accent = 0.7f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.14f);
        lier (r, sOnde2, cCoupure1, 0.12f);
    });
    ajouter (14, N, "humus-techno-nappe", "Accord dub", 0.757f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.2f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.12f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBande, 650.0f, 0.3f, 0.18f, 0.3f };
        r.geste = tenu; r.duree = 0.65f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cSouffle, -0.5f); // l'accord qui retombe toutes les croches pointees
    });

    // --- 15. Psytrance et goa
    ajouter (15, B, "humus-psytrance-basse", "Basse psy", 1.0f, [] (Reglages& r) {
        r.saturation = 0.3f; // le reste est le depart du moteur : scie, echelle a 300 Hz, Frappe
    });
    ajouter (15, M, "humus-psytrance-melodie", "Lead psy", 0.913f, [] (Reglages& r) {
        r.a = { resonance, 0.16f, 0.25f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 600.0f, 0.35f, 0.5f, 0.6f };
        r.geste = pince; r.duree = 0.35f; r.saturation = 0.28f; r.glisse = 0.05f; r.accent = 0.6f; r.espace = 0.6f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.12f);
        lier (r, sOnde2, cCoupure1, 0.09f);
    });
    ajouter (15, N, "humus-psytrance-nappe", "Voix cosmiques", 0.583f, [] (Reglages& r) {
        r.a = { voyelles, 0.35f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.5f, 0.6f, -1, 0.0f, 8.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.8f;
        r.f1 = { passeBas, 700.0f, 0.2f, 0.18f, 0.5f };
        r.geste = frotte; r.duree = 0.5f; r.saturation = 0.12f; r.espace = 0.66f;
        r.ondes[0] = { FormeOnde::sinus, true, p2mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p2, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.11f);
        lier (r, sOnde2, cFormeA, 0.28f);
        lier (r, sPression, cEclat, 0.15f);
    });

    // --- 16. Acid
    ajouter (16, B, "humus-acid-basse", "Acid en scie", 0.375f, [] (Reglages& r) {
        r.geste = tenu; r.duree = 0.45f; r.saturation = 0.62f; r.accent = 0.8f; r.glisse = 0.06f;
        r.f1 = { echelle, 330.0f, 0.84f, 0.45f, 0.2f };
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
    });
    ajouter (16, M, "humus-acid-melodie", "Acid en carré", 0.438f, [] (Reglages& r) {
        r.a.forme = 0.5f;
        r.geste = tenu; r.duree = 0.42f; r.saturation = 0.72f; r.accent = 0.85f; r.glisse = 0.06f;
        r.f1 = { echelle, 520.0f, 0.78f, 0.45f, 0.4f };
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cResonance1, 0.12f);
        lier (r, sOnde2, cCoupure1, 0.12f);
    });
    ajouter (16, N, "humus-acid-nappe", "Nappe acide", 0.575f, [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.35f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 550.0f, 0.66f, 0.3f, 0.3f };
        r.geste = tenu; r.duree = 0.7f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.14f);
        lier (r, sOnde2, cCoupure1, 0.05f);
    });
    return s;
}
} // namespace detail

/** Tous les sons, ranges par jeu puis Basse, Melodie, Nappe. Fabriques au premier appel : jamais depuis le fil audio. */
inline const std::vector<SonUsine>& sonsDUsine()
{
    static const std::vector<SonUsine> sons = detail::fabriquer();
    return sons;
}

/** Le rang du son d'un jeu pour un role, -1 si le role n'en a pas (Libre) ou si le jeu est inconnu. */
inline int rangDuSon (int numeroDeJeu, Role role) noexcept
{
    if (numeroDeJeu < 1 || numeroDeJeu > nombreDeJeux || role == Role::libre)
        return -1;
    return 3 * (numeroDeJeu - 1) + (role == Role::basse ? 0 : (role == Role::melodie ? 1 : 2));
}

/** Le rang d'un son par son identifiant, -1 s'il est inconnu. */
inline int rangDuSon (const char* id)
{
    const auto& tous = sonsDUsine();
    for (size_t i = 0; i < tous.size(); ++i)
        if (std::strcmp (tous[i].id, id) == 0)
            return static_cast<int> (i);
    return -1;
}
} // namespace humus
