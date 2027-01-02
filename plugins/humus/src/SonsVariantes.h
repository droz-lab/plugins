// Les variantes : pour un preset et un role, d'autres sons que le premier, chacun taille pour un motif de Compost
// (compost/recettes/banque/variantes.json : meme preset, meme role, meme numero, meme nom de son ; Humus_sons_tests compare).
// La variante 1 est le son d'origine (Sons.h, SonsVoix.h). Inclus par Sons.h, ne pas inclure seul.
//
// Numeros stables a vie : Compost envoie le numero de la variante (CC 118) juste avant celui du preset (CC 119), un projet
// garde l'identifiant (`humus-psy-groovy-basse-2`). On ajoute a la fin d'un role, on ne renumerote jamais.
// Une basse sonne une octave sous la note ecrite, comme toutes celles de Humus.
#pragma once

#include "NiveauxVariantes.h"

namespace humus::detail
{
/** Basse psy : deux scies ou carres une octave dessous, un filtre en echelle qui claque. `carre` : de la scie au carre. */
inline void basseSeche (Reglages& r, float carre, float coupure, float reso, float claque, float duree) noexcept
{
    r.a = { analogique, 0.5f * carre, 0.0f, 1.0f, -1, 0.0f, 0.0f };
    r.b = { analogique, 0.0f, 0.0f, 0.3f, -1, 0.0f, 0.0f };
    r.f1 = { echelle, coupure, reso, claque, 0.2f };
    r.geste = frappe; r.duree = duree; r.saturation = 0.4f; r.accent = 0.55f; r.grave = 0.1f;
}
/** La boite acide : un oscillateur, un filtre tres resonant, l'accent qui ouvre, la glisse entre deux notes liees. */
inline void boiteAcide (Reglages& r, float carre, float coupure, float reso, float force) noexcept
{
    r.a = { analogique, 0.5f * carre, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.f1 = { echelle, coupure, reso, 0.42f, 0.3f };
    r.geste = frappe; r.duree = 0.36f; r.saturation = force; r.accent = 0.9f; r.glisse = 0.055f; r.modeGlisse = ModeGlisse::liees; r.espace = 0.55f;
}
/** Lead FM : le timbre se tord a chaque note, sans vibrato. */
inline void leadFm (Reglages& r, float metal, float coupure, float duree) noexcept
{
    r.a = { fmCreuse, metal, 0.0f, 1.0f, -1, 0.0f, 0.0f };
    r.b = { fmDouce, 0.5f * metal, 0.0f, 0.4f, -1, 0.0f, 5.0f };
    r.f1 = { echelle, coupure, 0.45f, 0.34f, 0.5f };
    r.geste = frappe; r.duree = duree; r.saturation = 0.45f; r.accent = 0.7f; r.espace = 0.6f;
    r.ondes[0] = { FormeOnde::rampe, true, p8, 1.0f, true };
    lier (r, sOnde1, cFormeA, 0.25f);
}
/** Sirene : une seule voix qui monte et redescend lentement, comme a la main sur un oscillateur. */
inline void sirene (Reglages& r, float carre, float coupure, float derive) noexcept
{
    r.a = { analogique, 0.5f * carre, 0.0f, 1.0f, -1, 0.0f, 0.0f };
    r.b = { resonance, 0.35f, 0.0f, 0.4f, -1, 0.0f, 6.0f };
    r.f1 = { echelle, coupure, 0.5f, 0.15f, 0.5f };
    r.geste = tenu; r.duree = 0.62f; r.saturation = 0.5f; r.glisse = 0.16f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.4f; r.espace = 0.66f;
    r.ondes[0] = { FormeOnde::sinus, true, p2, 1.0f, false };
    lier (r, sOnde1, cHauteur, derive);
    lier (r, sOnde1, cCoupure1, 0.1f);
}
/** Coup d'entrepot : un accord ou une note tres courte, creuse et saturee. */
inline void coupDur (Reglages& r, float metal, float coupure, float duree) noexcept
{
    r.a = { creuse, 0.3f, 0.2f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmCreuse, metal, 0.0f, 0.5f, -1, 0.0f, 8.0f };
    r.f1 = { echelle, coupure, 0.35f, 0.42f, 0.3f };
    r.geste = frappe; r.duree = duree; r.saturation = 0.55f; r.accent = 0.6f; r.espace = 0.65f;
}
/** Goutte : une resonance seche dont la hauteur tombe au depart de la note. */
inline void goutte (Reglages& r, float chute, float coupure, float duree) noexcept
{
    r.a = { resonance, 0.35f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.15f, 0.0f, 0.5f, 0, 0.0f, 3.0f };
    r.f1 = { echelle, coupure, 0.42f, 0.3f, 0.4f }; // un filtre ouvert la rendait percante
    r.geste = frappe; r.duree = duree; r.saturation = 0.35f; r.accent = 0.6f; r.espace = 0.75f;
    r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, true };
    lier (r, sOnde2, cHauteur, chute);
}
/** Nappe hachee par un carre ou une rampe au tempo : elle pulse entre les kicks. */
inline void nappeHachee (Reglages& r, int moteur, float coupure, FormeOnde forme, int pas) noexcept
{
    r.a = { moteur, 0.25f, 0.4f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { analogique, 0.5f, 0.2f, 0.4f, -1, 0.0f, 7.0f };
    r.f1 = { echelle, coupure, 0.34f, 0.1f, 0.4f };
    r.geste = tenu; r.duree = 0.62f; r.saturation = 0.3f; r.espace = 0.76f;
    r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
    r.ondes[1] = { forme, true, pas, 1.0f, false };
    lier (r, sOnde1, cCoupure1, 0.16f);
    lier (r, sOnde2, cSouffle, -0.4f);
}

inline void ajouterLesVariantes (std::vector<SonUsine>& s)
{
    const size_t debut = s.size();
    const auto nouveau = [&s, debut] (int numero, Role role, int variante, const char* nom) -> SonUsine&
    {
        // Le son d'origine d'abord : une batterie ou des FX en gardent ce que la variante ne change pas.
        SonUsine x;
        for (size_t i = 0; i < debut; ++i)
            if (s[i].preset == numero && s[i].role == role)
                x = s[i];
        x.id += "-" + std::to_string (variante);
        x.nom = nom;
        x.variante = variante;
        const size_t rang = s.size() - debut;
        x.reglages.niveau = std::pow (10.0f, niveauxDesVariantes[std::min (rang, std::size (niveauxDesVariantes) - 1)] / 20.0f);
        s.push_back (std::move (x));
        return s.back();
    };
    const auto ajouter = [&nouveau] (int numero, Role role, int variante, const char* nom, auto&& regler)
    {
        auto& x = nouveau (numero, role, variante, nom);
        const float niveau = x.reglages.niveau;
        x.reglages = base (role);
        regler (x.reglages);
        x.reglages.niveau = niveau;
    };
    constexpr auto B = Role::basse, M = Role::melodie, N = Role::nappe, A = Role::accords, R = Role::arpege, C = Role::contrechant;
    enum : int { kick, caisse, clap, rim, charleys, toms };
    // Un autre kit autour du meme kick : la note et la forme du kick tiennent le style.
    const auto batterie = [&nouveau] (int numero, int variante, const char* nom, const char* kit, auto&& regler)
    {
        auto& x = nouveau (numero, Role::batterie, variante, nom);
        x.kit = kit;
        regler (x);
    };
    const auto fx = [&nouveau] (int numero, int variante, const char* nom, float duree, float espace, float couleur, float souffles, float echo)
    {
        auto& x = nouveau (numero, Role::fx, variante, nom);
        x.reglages.duree = duree; x.reglages.espace = espace;
        for (auto& une : x.pieces)
            une.couleur = couleur;
        x.pieces[3].niveau = x.pieces[4].niveau = souffles;
        x.pieces[5].niveau = echo;
    };

    // --- 50. Psy groovy
    ajouter (50, B, 2, "Basse qui claque", [] (Reglages& r) { basseSeche (r, 0.0f, 120.0f, 0.5f, 0.5f, 0.3f); });
    ajouter (50, B, 3, "Basse caoutchouc", [] (Reglages& r) {
        basseSeche (r, 1.0f, 170.0f, 0.3f, 0.3f, 0.42f); r.saturation = 0.5f; r.baffle = 0.25f; r.grave = 0.2f;
    });
    ajouter (50, B, 4, "Basse râpeuse", [] (Reglages& r) {
        basseSeche (r, 0.0f, 150.0f, 0.36f, 0.44f, 0.26f); r.b = { fmCreuse, 0.3f, 0.0f, 0.5f, -1, 0.0f, 0.0f }; r.saturation = 0.55f; r.accent = 0.7f;
    });
    ajouter (50, B, 5, "Basse qui glisse", [] (Reglages& r) {
        basseSeche (r, 0.3f, 140.0f, 0.55f, 0.36f, 0.5f); r.geste = tenu; r.glisse = 0.09f; r.modeGlisse = ModeGlisse::liees;
    });
    ajouter (50, A, 2, "Stab acide", [] (Reglages& r) {
        accordBref (r, 520.0f, 0.62f, 0.2f); r.a.epaisseur = 0.15f; r.saturation = 0.5f; r.accent = 0.7f; promener (r, p4mes, 0.16f);
    });
    ajouter (50, A, 3, "Bois qui cogne", [] (Reglages& r) {
        r.a = { resonance, 0.25f, 0.08f, 1.0f, 0, 0.0f, 0.0f }; r.b = { fmCloche, 0.2f, 0.0f, 0.5f, 0, 0.0f, 6.0f };
        r.f1 = { passeBande, 560.0f, 0.36f, 0.28f, 0.4f }; r.geste = frappe; r.duree = 0.26f; r.saturation = 0.4f; r.accent = 0.6f; r.espace = 0.7f;
        promener (r, p2mes, 0.15f);
    });
    ajouter (50, R, 2, "Séquence FM", [] (Reglages& r) {
        leadFm (r, 0.34f, 620.0f, 0.24f); r.a.octave = r.b.octave = 0; r.saturation = 0.4f; promener (r, p8mes, 0.15f);
    });
    ajouter (50, R, 3, "Élastique sec", [] (Reglages& r) {
        pinceSynthe (r, 210.0f, 0.54f, 0.24f); r.f1.balayage = 0.32f; r.b.niveau = 0.2f; r.saturation = 0.5f; r.accent = 0.85f; promener (r, p8mes, 0.2f);
    });
    ajouter (50, R, 4, "Porte creuse", [] (Reglages& r) {
        r.a = { creuse, 0.4f, 0.12f, 1.0f, 0, 0.0f, 0.0f }; r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 560.0f, 0.38f, 0.2f, 0.4f }; r.geste = tenu; r.duree = 0.28f; r.saturation = 0.4f; r.accent = 0.6f; r.espace = 0.68f; promener (r, p8mes, 0.2f);
    });
    ajouter (50, R, 5, "Billes", [] (Reglages& r) {
        goutte (r, -0.04f, 360.0f, 0.26f); r.b = { fmCloche, 0.14f, 0.0f, 0.3f, 0, 0.0f, 3.0f }; promener (r, p4mes, 0.14f);
    });
    ajouter (50, M, 2, "Lead qui parle", [] (Reglages& r) {
        r.a = { voyelles, 0.35f, 0.05f, 1.0f, -1, 0.0f, 0.0f }; r.b = { analogique, 0.0f, 0.0f, 0.45f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 560.0f, 0.42f, 0.3f, 0.5f }; r.geste = tenu; r.duree = 0.5f; r.saturation = 0.45f; r.glisse = 0.05f; r.accent = 0.65f; r.espace = 0.62f;
        r.ondes[0] = { FormeOnde::sinus, true, p4p, 1.0f, false }; lier (r, sOnde1, cFormeA, 0.35f);
    });
    ajouter (50, M, 3, "Lead haché", [] (Reglages& r) {
        leadFm (r, 0.42f, 520.0f, 0.34f);
        r.ondes[1] = { FormeOnde::carre, true, p16, 1.0f, false }; lier (r, sOnde2, cSouffle, -0.3f);
    });
    ajouter (50, M, 4, "Lead en glissade", [] (Reglages& r) {
        r.a = { analogique, 0.15f, 0.08f, 1.0f, -1, 0.0f, 0.0f }; r.b = { resonance, 0.3f, 0.0f, 0.4f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 480.0f, 0.6f, 0.25f, 0.6f }; r.geste = tenu; r.duree = 0.55f; r.saturation = 0.5f; r.glisse = 0.13f; r.modeGlisse = ModeGlisse::liees;
        r.accent = 0.6f; r.espace = 0.62f; promener (r, p2mes, 0.15f);
    });
    ajouter (50, C, 2, "Zap court", [] (Reglages& r) { goutte (r, -0.12f, 460.0f, 0.28f); r.saturation = 0.45f; });
    ajouter (50, C, 3, "Goutte d'eau", [] (Reglages& r) { goutte (r, 0.06f, 480.0f, 0.34f); r.espace = 0.84f; r.saturation = 0.5f; });
    ajouter (50, N, 2, "Nappe en porte", [] (Reglages& r) { nappeHachee (r, analogique, 680.0f, FormeOnde::rampe, p8); });
    ajouter (50, N, 3, "Bourdon qui parle", [] (Reglages& r) {
        r.a = { voyelles, 0.2f, 0.3f, 1.0f, -1, 0.0f, 0.0f }; r.b = { resonance, 0.2f, 0.2f, 0.4f, 0, 0.0f, 6.0f };
        r.f1 = { passeBas, 760.0f, 0.2f, 0.08f, 0.4f }; r.geste = souffle; r.duree = 0.66f; r.saturation = 0.25f; r.espace = 0.8f;
        r.ondes[0] = { FormeOnde::derive, true, p1mes, 1.0f, false }; lier (r, sOnde1, cFormeA, 0.3f); lier (r, sOnde1, cCoupure1, 0.12f);
    });
    batterie (50, 2, "Médina sèche", "medina", [] (SonUsine& x) { x.pieces[rim] = { 0.0f, 0.5f, 0.55f, 3.0f }; x.reglages.duree = 0.42f; });
    batterie (50, 3, "Orbite balancée", "orbite", [] (SonUsine& x) { x.pieces[charleys].longueur = 0.34f; x.pieces[rim].niveau = 1.0f; });
    batterie (50, 4, "Terre qui roule", "terre", [] (SonUsine& x) { x.pieces[toms] = { 0.0f, 0.46f, 0.5f, 2.0f }; x.pieces[caisse].niveau -= 2.0f; });
    fx (50, 2, "Échos de grotte", 0.62f, 0.8f, 0.45f, 0.0f, 3.0f);

    // --- 54. Mentalcore
    ajouter (54, B, 2, "Basse de hangar", [] (Reglages& r) { basseSeche (r, 0.0f, 320.0f, 0.3f, 0.34f, 0.32f); r.saturation = 0.7f; r.grave = 0.0f; });
    ajouter (54, B, 3, "Basse qui gronde", [] (Reglages& r) {
        basseSeche (r, 1.0f, 280.0f, 0.38f, 0.3f, 0.48f); r.grave = 0.0f; r.b = { fmCreuse, 0.4f, 0.0f, 0.4f, -1, 0.0f, 4.0f }; r.saturation = 0.62f;
    });
    ajouter (54, A, 2, "Coup d'entrepôt", [] (Reglages& r) { coupDur (r, 0.4f, 620.0f, 0.24f); promener (r, p4mes, 0.14f); });
    ajouter (54, R, 2, "Spirale FM", [] (Reglages& r) {
        leadFm (r, 0.3f, 480.0f, 0.24f); r.a.octave = r.b.octave = 0;
        r.ondes[1] = { FormeOnde::sinus, true, p8mes, 1.0f, false }; lier (r, sOnde2, cFormeA, 0.35f); lier (r, sOnde2, cCoupure1, 0.15f);
    });
    ajouter (54, R, 3, "Acide noire", [] (Reglages& r) { boiteAcide (r, 1.0f, 300.0f, 0.74f, 0.6f); promener (r, p8mes, 0.18f); });
    ajouter (54, M, 2, "Sirène à la main", [] (Reglages& r) { sirene (r, 1.0f, 520.0f, 0.05f); });
    ajouter (54, M, 3, "Métal frappé", [] (Reglages& r) {
        leadFm (r, 0.55f, 700.0f, 0.36f); r.b = { fmCloche, 0.3f, 0.0f, 0.4f, -1, 0.0f, 0.0f }; r.saturation = 0.55f; r.espace = 0.7f;
    });
    ajouter (54, C, 2, "Relance creuse", [] (Reglages& r) { goutte (r, -0.08f, 420.0f, 0.34f); r.a = { creuse, 0.4f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.saturation = 0.5f; });
    ajouter (54, N, 2, "Drone haché", [] (Reglages& r) { nappeHachee (r, fmCreuse, 420.0f, FormeOnde::rampe, p4); r.saturation = 0.4f; });
    batterie (54, 2, "Fonderie nue", "fonderie", [] (SonUsine& x) { x.pieces[charleys].longueur = 0.4f; x.pieces[charleys].niveau = 0.0f; });
    batterie (54, 3, "Bitume mental", "bitume", [] (SonUsine& x) { x.pieces[rim] = { -3.0f, 0.45f, 0.45f, 3.0f }; });
    fx (54, 2, "Spirale longue", 0.74f, 0.8f, 0.42f, 1.0f, 3.0f);

    // --- 55. Acidcore
    ajouter (55, B, 2, "Basse courte", [] (Reglages& r) { basseSeche (r, 0.0f, 360.0f, 0.34f, 0.4f, 0.24f); r.saturation = 0.7f; r.grave = 0.0f; });
    ajouter (55, B, 3, "Basse au carré", [] (Reglages& r) { basseSeche (r, 1.0f, 320.0f, 0.44f, 0.36f, 0.34f); r.saturation = 0.68f; r.grave = 0.0f; });
    ajouter (55, A, 2, "Coup acide", [] (Reglages& r) { accordBref (r, 440.0f, 0.68f, 0.22f); r.saturation = 0.55f; promener (r, p4mes, 0.16f); });
    ajouter (55, R, 2, "Acide en scie", [] (Reglages& r) { boiteAcide (r, 0.0f, 380.0f, 0.8f, 0.62f); promener (r, p8mes, 0.22f); });
    ajouter (55, R, 3, "Acide au carré", [] (Reglages& r) {
        boiteAcide (r, 1.0f, 340.0f, 0.82f, 0.7f); promener (r, p4mes, 0.16f);
        r.ondes[1] = { FormeOnde::hasard, true, p8, 1.0f, false }; lier (r, sOnde2, cBalayage1, 0.15f);
    });
    ajouter (55, M, 2, "Riff acide", [] (Reglages& r) { boiteAcide (r, 0.3f, 460.0f, 0.68f, 0.62f); r.a.octave = -1; r.duree = 0.46f; promener (r, p4mes, 0.16f); });
    ajouter (55, M, 3, "Sirène acide", [] (Reglages& r) { sirene (r, 0.0f, 440.0f, 0.04f); r.f1.resonance = 0.7f; });
    ajouter (55, C, 2, "Relance acide", [] (Reglages& r) { boiteAcide (r, 1.0f, 520.0f, 0.66f, 0.5f); r.espace = 0.7f; promener (r, p2mes, 0.15f); });
    ajouter (55, N, 2, "Nappe qui pompe", [] (Reglages& r) { nappeHachee (r, analogique, 480.0f, FormeOnde::rampe, p4); r.f1.resonance = 0.5f; });
    batterie (55, 2, "Enclume nue", "enclume", [] (SonUsine& x) { x.pieces[charleys].longueur = 0.38f; });
    batterie (55, 3, "Fonderie qui roule", "fonderie", [] (SonUsine& x) { x.pieces[caisse].niveau -= 2.0f; x.pieces[charleys].longueur = 0.34f; });
    fx (55, 2, "Filtre qui monte", 0.66f, 0.65f, 0.58f, 2.0f, 0.0f);

    // --- 56. Tribe
    ajouter (56, B, 2, "Basse de teuf", [] (Reglages& r) { basseSeche (r, 0.4f, 340.0f, 0.28f, 0.34f, 0.36f); r.saturation = 0.62f; r.grave = 0.05f; });
    ajouter (56, B, 3, "Basse ronde", [] (Reglages& r) {
        basseSeche (r, 1.0f, 300.0f, 0.2f, 0.26f, 0.34f); r.a = { fmDouce, 0.42f, 0.0f, 1.0f, -1, 0.0f, 0.0f }; r.saturation = 0.62f; r.grave = 0.0f;
    });
    ajouter (56, A, 2, "Stab de teuf", [] (Reglages& r) { accordBref (r, 820.0f, 0.3f, 0.24f); r.a.epaisseur = 0.5f; r.saturation = 0.45f; promener (r, p4mes, 0.12f); });
    ajouter (56, R, 2, "Pompe à scie", [] (Reglages& r) { pinceSynthe (r, 400.0f, 0.34f, 0.26f); r.f1.balayage = 0.34f; r.a.epaisseur = 0.35f; r.saturation = 0.45f; promener (r, p8mes, 0.18f); });
    ajouter (56, R, 3, "Acide ronde", [] (Reglages& r) { boiteAcide (r, 0.4f, 420.0f, 0.62f, 0.45f); promener (r, p8mes, 0.2f); });
    ajouter (56, M, 2, "Riff de teuf", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 1.0f, -1, 0.0f, 0.0f }; r.b = { analogique, 0.5f, 0.0f, 0.5f, -1, 0.0f, 6.0f };
        r.f1 = { echelle, 760.0f, 0.28f, 0.32f, 0.5f }; r.geste = tenu; r.duree = 0.4f; r.saturation = 0.5f; r.accent = 0.55f; r.espace = 0.66f; promener (r, p4mes, 0.12f);
    });
    ajouter (56, M, 3, "Coups de sifflet", [] (Reglages& r) { goutte (r, -0.05f, 560.0f, 0.38f); r.a.octave = r.b.octave = -1; r.saturation = 0.45f; });
    ajouter (56, C, 2, "Relance de cuivre", [] (Reglages& r) { cuivre (r, 0.6f, 0.0f); r.saturation = 0.5f; r.geste = tenu; r.espace = 0.68f; });
    ajouter (56, N, 2, "Nappe qui respire", [] (Reglages& r) { nappeHachee (r, analogique, 620.0f, FormeOnde::sinus, p4); });
    batterie (56, 2, "Hangar qui roule", "hangar", [] (SonUsine& x) { x.pieces[charleys].longueur = 0.36f; x.pieces[caisse].niveau -= 1.0f; });
    batterie (56, 3, "Racines de teuf", "racines", [] (SonUsine& x) { x.pieces[rim] = { -2.0f, 0.5f, 0.5f, 3.0f }; });
    fx (56, 2, "Montée large", 0.7f, 0.8f, 0.52f, 2.0f, 1.0f);
}
} // namespace humus::detail
