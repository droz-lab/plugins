// Les sons d'usine des cinq autres voix de Compost : Accords, Arpege, Contrechant, Batterie et FX, un par preset.
// Inclus par Sons.h, apres les instruments partages (`detail`) dont il se sert. Ne pas inclure seul.
//
// Compost ecrit les accords et l'arpege autour de mi 4, le contrechant entre la 3 et mi 5 : sous la melodie, au-dessus de
// la basse. Accords : une attaque nette, plutot court, la Nappe tient deja le fond. Arpege : court et leger, les notes se
// suivent sans se couvrir. Contrechant : une voix qui tient et qui chante, plus sombre que la melodie.
#pragma once

namespace humus::detail
{
// --- Accords
/** Rhodes : la lame (FM douce), le tintement, le tremolo. */
inline void rhodes (Reglages& r, float mordant, float coupure, float duree) noexcept
{
    r.a = { fmDouce, 0.2f + 0.3f * mordant, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmCloche, 0.1f, 0.0f, 0.2f + 0.2f * mordant, 1, 0.0f, 3.0f };
    r.f1 = { passeBas, coupure, 0.05f, 0.22f, 0.5f };
    r.geste = pince; r.duree = duree; r.saturation = 0.15f + 0.25f * mordant; r.accent = 0.45f; r.espace = 0.55f;
    r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
    lier (r, sOnde3, cSouffle, 0.06f);
}
/** Guitare en contretemps : la main coupe la corde aussitot, le bas est retire. */
inline void skank (Reglages& r, float metal, float duree) noexcept
{
    guitareSeche (r, metal, duree);
    r.f2 = { passeHaut, 320.0f, 0.12f, 0.0f, 0.3f };
    r.routage = Routage::serie;
    r.saturation = 0.3f; r.baffle = 0.45f; r.accent = 0.3f; r.espace = 0.45f;
}
/** Guitare grattee : le plectre s'entend, la caisse resonne un peu. */
inline void guitareGrattee (Reglages& r, float metal, float duree) noexcept
{
    guitareSeche (r, metal, duree);
    r.a.epaisseur = 0.16f; r.bruit = 0.07f; r.bruitCouleur = 0.75f; r.espace = 0.62f;
}
/** Guitares etouffees du metal : la paume sur les cordes, tres sature, tres court. */
inline void paume (Reglages& r, float force, float duree) noexcept
{
    guitareSaturee (r, force, duree);
    r.f1.coupure = 1300.0f; r.f1.balayage = 0.3f; r.a.epaisseur = 0.14f; r.espace = 0.7f; r.accent = 0.55f;
}
/** Accord de synthe bref : deux scies, un filtre qui claque. */
inline void accordBref (Reglages& r, float coupure, float reso, float duree) noexcept
{
    r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { analogique, 0.5f, 0.15f, 0.55f, 0, 0.0f, 7.0f };
    r.f1 = { echelle, coupure, reso, 0.4f, 0.4f };
    r.geste = frappe; r.duree = duree; r.saturation = 0.25f; r.accent = 0.5f; r.espace = 0.65f;
}
/** Piano qui a vecu : les cordes d'une meme note ne sont plus tout a fait d'accord. */
inline void vieuxPiano (Reglages& r, float ecart, float coupure, float duree) noexcept
{
    pianoFeutre (r, coupure, duree);
    r.a.forme = 0.55f; r.a.epaisseur = 0.05f + 0.15f * ecart; r.b.fin = 4.0f + 10.0f * ecart; r.accent = 0.5f;
}

// --- Arpege
/** Harpe : la corde pincee du doigt, sans bruit, qui resonne. */
inline void harpe (Reglages& r, float coupure, float duree) noexcept
{
    r.a = { harmoniques, 0.28f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.18f, 0.0f, 0.6f, 0, 0.0f, 2.0f };
    r.f1 = { passeBas, coupure, 0.05f, 0.38f, 0.7f };
    r.geste = pince; r.duree = duree; r.saturation = 0.05f; r.accent = 0.4f; r.espace = 0.65f;
}
/** Lame de bois frappee (marimba, balafon). `grain` : la calebasse qui gresille. */
inline void lameDeBois (Reglages& r, float grain, float duree) noexcept
{
    r.a = { fmCloche, 0.12f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.05f + 0.3f * grain, 0.0f, 0.6f, 0, 0.0f, 0.0f };
    r.bruit = 0.05f * grain; r.bruitCouleur = 0.6f;
    r.f1 = { passeBas, 1500.0f, 0.08f, 0.35f, 0.7f };
    r.geste = pince; r.duree = duree; r.saturation = 0.06f + 0.3f * grain; r.accent = 0.45f; r.espace = 0.6f;
}
/** Petite cloche : boite a musique, celesta, kalimba. */
inline void petiteCloche (Reglages& r, float metal, int octave, float duree) noexcept
{
    r.a = { fmCloche, 0.08f + 0.2f * metal, 0.0f, 1.0f, octave, 0.0f, 0.0f };
    r.b = { fmDouce, 0.08f, 0.0f, 0.5f, octave, 0.0f, 3.0f };
    r.f1 = { passeBas, 2600.0f, 0.03f, 0.2f, 0.6f };
    r.geste = pince; r.duree = duree; r.saturation = 0.05f; r.accent = 0.35f; r.espace = 0.65f;
}
/** Pince de synthe : une scie, le filtre retombe aussitot. */
inline void pinceSynthe (Reglages& r, float coupure, float reso, float duree) noexcept
{
    r.a = { analogique, 0.0f, 0.14f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { analogique, 0.5f, 0.0f, 0.45f, 0, 0.0f, 6.0f };
    r.f1 = { echelle, coupure, reso, 0.45f, 0.5f };
    r.geste = frappe; r.duree = duree; r.saturation = 0.2f; r.accent = 0.6f; r.espace = 0.65f;
}
/** Sequence qui respire : le filtre se promene sur huit mesures. */
inline void promener (Reglages& r, int pas, float dose) noexcept
{
    r.ondes[0] = { FormeOnde::sinus, true, pas, 1.0f, false };
    lier (r, sOnde1, cCoupure1, dose);
}

// --- Contrechant
/** Violon, alto : l'archet plus haut que `archetGrave`, plus clair. */
inline void archet (Reglages& r, float clair, float duree) noexcept
{
    archetGrave (r, duree);
    r.a.forme = 0.66f + 0.14f * clair; r.f1.coupure = 800.0f + 900.0f * clair; r.baffle = 0.35f; r.accent = 0.3f;
    r.bruit = 0.06f;
}
/** Cuivre seul : la levre s'ouvre avec la force. `sourdine` : resserre et nasille. */
inline void cuivre (Reglages& r, float eclat, float sourdine) noexcept
{
    r.a = { analogique, 0.06f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { harmoniques, 0.45f, 0.0f, 0.4f, 0, 0.0f, 3.0f };
    r.f1 = { echelle, 480.0f + 500.0f * eclat, 0.1f, 0.3f + 0.12f * eclat, 0.6f };
    r.geste = souffle; r.duree = 0.36f; r.saturation = 0.18f + 0.2f * eclat; r.glisse = 0.025f; r.accent = 0.55f;
    if (sourdine > 0.0f)
    {
        r.f2 = { passeBande, 1300.0f, 0.3f * sourdine, 0.05f, 0.3f };
        r.routage = Routage::serie;
    }
    vibrato (r, 5.1f, 0.004f);
}
/** Saxophone : l'anche qui mord et l'air autour. */
inline void saxophone (Reglages& r, float mordant) noexcept
{
    r.a = { analogique, 0.3f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
    r.b = { resonance, 0.3f, 0.0f, 0.55f, 0, 0.0f, 4.0f };
    r.bruit = 0.09f; r.bruitCouleur = 0.6f;
    r.f1 = { passeBas, 800.0f + 900.0f * mordant, 0.15f, 0.22f, 0.5f };
    r.geste = souffle; r.duree = 0.34f; r.saturation = 0.22f + 0.3f * mordant; r.baffle = 0.25f; r.glisse = 0.04f; r.accent = 0.5f;
    vibrato (r, 5.3f, 0.006f);
    lier (r, sPression, cEclat, 0.12f);
}
/** Flute grave et ses cousines : presque pure, du souffle. */
inline void fluteGrave (Reglages& r, float air, float coupure) noexcept
{
    r.a = { fmDouce, 0.14f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { harmoniques, 0.14f, 0.0f, 0.4f, 0, 0.0f, 3.0f };
    r.bruit = 0.04f + 0.12f * air; r.bruitCouleur = 0.6f;
    r.f1 = { passeBas, coupure, 0.08f, 0.15f, 0.6f };
    r.geste = souffle; r.duree = 0.42f; r.saturation = 0.06f; r.glisse = 0.03f; r.accent = 0.3f; r.espace = 0.6f;
    vibrato (r, 5.0f, 0.005f);
}
/** Anche double ou simple : hautbois, clarinette, harmonica. `nez` : de rond a nasillard. */
inline void anche (Reglages& r, float nez, float coupure) noexcept
{
    r.a = { creuse, 0.1f + 0.5f * nez, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { resonance, 0.15f + 0.4f * nez, 0.0f, 0.2f + 0.4f * nez, 0, 0.0f, 2.0f };
    r.bruit = 0.03f; r.bruitCouleur = 0.55f;
    r.f1 = { passeBas, coupure, 0.06f, 0.15f, 0.6f };
    r.geste = souffle; r.duree = 0.32f; r.saturation = 0.1f + 0.1f * nez; r.glisse = 0.02f; r.accent = 0.35f;
    vibrato (r, 5.2f, 0.003f + 0.003f * nez);
}
/** Une voix sans paroles. `grave` : du clair au sombre. */
inline void vocalise (Reglages& r, float sombre, float duree) noexcept
{
    r.a = { voyelles, 0.42f - 0.3f * sombre, 0.18f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.08f, 0.0f, 0.4f, 0, 0.0f, 4.0f };
    r.bruit = 0.06f; r.bruitCouleur = 0.65f;
    r.f1 = { passeBas, 1000.0f - 500.0f * sombre, 0.1f, 0.1f, 0.4f };
    r.f2 = { passeBas, 1200.0f, 0.05f, 0.0f, 0.3f }; // le sifflant des voyelles retire
    r.routage = Routage::serie;
    r.geste = frotte; r.duree = duree; r.saturation = 0.08f; r.glisse = 0.07f; r.espace = 0.7f; r.accent = 0.25f;
    vibrato (r, 5.1f, 0.005f);
    r.ondes[1] = { FormeOnde::derive, true, p2mes, 1.0f, false };
    lier (r, sOnde2, cFormeA, 0.14f);
}
/** Synthe a une voix, tenu et rond, qui glisse. */
inline void chantDeSynthe (Reglages& r, float coupure, float reso, float carre) noexcept
{
    r.a = { analogique, 0.5f * carre, 0.12f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { analogique, 0.0f, 0.0f, 0.4f, -1, 0.0f, 6.0f };
    r.f1 = { echelle, coupure, reso, 0.2f, 0.5f };
    r.geste = tenu; r.duree = 0.6f; r.saturation = 0.25f; r.glisse = 0.06f; r.accent = 0.4f; r.espace = 0.6f;
    vibrato (r, 5.2f, 0.004f);
}

/** Le caractere d'un jeu de FX, en ecarts autour du son d'origine. */
struct CaractereFx { const char* nom; float duree, saturation, espace, couleur, grave, souffles, echo; };

/** Ajoute les cinq voix a la suite de Basse, Melodie et Nappe, preset par preset. */
inline void ajouterLesVoix (std::vector<SonUsine>& s)
{
    constexpr auto A = Role::accords, R = Role::arpege, C = Role::contrechant;
    size_t rang = 0;
    const auto ajouter = [&s, &rang] (int numero, Role role, const char* nom, auto&& regler) {
        auto r = base (role);
        regler (r);
        r.niveau = std::pow (10.0f, niveauxDesVoix[rang++] / 20.0f);
        s.push_back ({ std::string ("humus-") + preset (numero).id + "-" + suffixeDuRole (role), nom, numero, role, r, nullptr, {} });
    };

    // --- 1. Blues lent (12/8)
    ajouter (1, A, "Piano de bar", [] (Reglages& r) { vieuxPiano (r, 0.5f, 1300.0f, 0.5f); });
    ajouter (1, R, "Guitare claire", [] (Reglages& r) { guitareSeche (r, 0.55f, 0.5f); r.baffle = 0.4f; r.saturation = 0.25f; });
    ajouter (1, C, "Saxophone feutré", [] (Reglages& r) { saxophone (r, 0.1f); });
    // --- 2. Ballade jazz
    ajouter (2, A, "Piano de club", [] (Reglages& r) { vieuxPiano (r, 0.15f, 1100.0f, 0.6f); });
    ajouter (2, R, "Harpe douce", [] (Reglages& r) { harpe (r, 700.0f, 0.6f); });
    ajouter (2, C, "Trompette bouchée", [] (Reglages& r) { cuivre (r, 0.25f, 1.0f); });
    // --- 3. Soul (6/8)
    ajouter (3, A, "Guitare à trémolo", [] (Reglages& r) {
        guitareSeche (r, 0.5f, 0.52f); r.saturation = 0.3f; r.baffle = 0.5f;
        r.ondes[1] = { FormeOnde::sinus, true, p8t, 1.0f, false }; lier (r, sOnde2, cSouffle, 0.16f);
    });
    ajouter (3, R, "Rhodes perlé", [] (Reglages& r) { rhodes (r, 0.3f, 1700.0f, 0.42f); });
    ajouter (3, C, "Cor chaud", [] (Reglages& r) { cuivre (r, 0.0f, 0.0f); r.geste = frotte; r.duree = 0.34f; });
    // --- 4. Prelude (arpeges)
    ajouter (4, A, "Clavecin doux", [] (Reglages& r) {
        r.a = { harmoniques, 0.9f, 0.0f, 0.8f, 0, 0.0f, 0.0f }; r.b = { resonance, 0.35f, 0.0f, 0.4f, 1, 0.0f, 0.0f };
        r.bruit = 0.03f; r.bruitCouleur = 0.8f; r.f1 = { passeBas, 2100.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.46f; r.saturation = 0.05f; r.accent = 0.15f; r.espace = 0.55f;
    });
    ajouter (4, R, "Harpe", [] (Reglages& r) { harpe (r, 950.0f, 0.62f); });
    ajouter (4, C, "Alto", [] (Reglages& r) { archet (r, 0.1f, 0.5f); });
    // --- 5. Metal lent (doom)
    ajouter (5, A, "Guitares en quinte", [] (Reglages& r) {
        guitareSaturee (r, 0.95f, 0.72f); r.b = { analogique, 0.0f, 0.0f, 0.6f, -1, 0.0f, 5.0f };
        r.a.epaisseur = 0.2f; r.espace = 0.75f; r.f1.coupure = 1900.0f;
    });
    ajouter (5, R, "Cloches fêlées", [] (Reglages& r) { petiteCloche (r, 0.8f, -1, 0.66f); r.saturation = 0.35f; r.b.fin = 14.0f; });
    ajouter (5, C, "Violoncelle sombre", [] (Reglages& r) { archetGrave (r, 0.62f); r.saturation = 0.3f; });
    // --- 6. Ambient
    ajouter (6, A, "Accords de brume", [] (Reglages& r) {
        r.a = { voyelles, 0.35f, 0.3f, 0.8f, 0, 0.0f, 0.0f }; r.b = { fmDouce, 0.15f, 0.2f, 0.8f, 0, 0.0f, 6.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.7f; r.f1 = { passeBas, 750.0f, 0.12f, 0.2f, 0.5f };
        r.geste = souffle; r.duree = 0.72f; r.saturation = 0.06f; r.espace = 0.8f; r.phaseZero = false; promener (r, p8mes, 0.1f);
    });
    ajouter (6, R, "Gouttes", [] (Reglages& r) { petiteCloche (r, 0.35f, 0, 0.6f); r.espace = 0.85f; r.f1.coupure = 1600.0f; });
    ajouter (6, C, "Voix lointaine", [] (Reglages& r) { vocalise (r, 0.6f, 0.62f); r.espace = 0.85f; });
    // --- 7. Ballade pop
    ajouter (7, A, "Piano de ballade", [] (Reglages& r) { pianoFeutre (r, 1400.0f, 0.62f); r.a.forme = 0.45f; });
    ajouter (7, R, "Guitare en arpèges", [] (Reglages& r) { guitareSeche (r, 0.7f, 0.56f); r.espace = 0.6f; });
    ajouter (7, C, "Violoncelle", [] (Reglages& r) { archetGrave (r, 0.52f); r.f1.coupure = 800.0f; });
    // --- 8. Reggae (one drop)
    ajouter (8, A, "Skank de guitare", [] (Reglages& r) { skank (r, 0.6f, 0.2f); });
    ajouter (8, R, "Clavinet étouffé", [] (Reglages& r) {
        r.a = { analogique, 0.72f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { harmoniques, 0.7f, 0.0f, 0.5f, 0, 0.0f, 4.0f };
        r.f1 = { passeBas, 650.0f, 0.16f, 0.35f, 0.5f }; r.geste = pince; r.duree = 0.2f; r.saturation = 0.3f; r.baffle = 0.5f;
    });
    ajouter (8, C, "Trombone doux", [] (Reglages& r) { cuivre (r, 0.1f, 0.0f); r.glisse = 0.05f; });
    // --- 9. Lo-fi hip-hop
    ajouter (9, A, "Rhodes sur cassette", [] (Reglages& r) {
        rhodes (r, 0.5f, 900.0f, 0.55f); r.bruit = 0.08f; r.bruitCouleur = 0.7f; r.baffle = 0.35f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 1.1f, false }; lier (r, sOnde1, cHauteur, 0.007f);
    });
    ajouter (9, R, "Kalimba", [] (Reglages& r) { petiteCloche (r, 0.1f, 0, 0.36f); r.bruit = 0.05f; r.f1.coupure = 1500.0f; });
    ajouter (9, C, "Flûte poussiéreuse", [] (Reglages& r) {
        fluteGrave (r, 0.7f, 1100.0f); r.saturation = 0.3f; r.baffle = 0.4f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.9f, false }; lier (r, sOnde1, cHauteur, 0.006f);
    });
    // --- 10. Dub (steppers)
    ajouter (10, A, "Skank dub", [] (Reglages& r) {
        skank (r, 0.35f, 0.24f); r.f1.coupure = 620.0f; r.espace = 0.65f; promener (r, p4mes, 0.12f);
    });
    ajouter (10, R, "Orgue bulle", [] (Reglages& r) {
        orgue (r, 0.2f, 0.5f); r.geste = pince; r.duree = 0.24f; r.f1.coupure = 1000.0f; promener (r, p4mes, 0.12f);
    });
    ajouter (10, C, "Cuivres lointains", [] (Reglages& r) { cuivre (r, 0.0f, 0.4f); r.a.epaisseur = 0.2f; r.espace = 0.8f; });
    // --- 11. Trip-hop
    ajouter (11, A, "Orgue fatigué", [] (Reglages& r) {
        orgue (r, 0.45f, 1.0f); r.f1.coupure = 1100.0f; r.bruit = 0.06f; r.baffle = 0.6f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.8f, false }; lier (r, sOnde1, cHauteur, 0.006f);
    });
    ajouter (11, R, "Harpe sur vinyle", [] (Reglages& r) { harpe (r, 650.0f, 0.5f); r.bruit = 0.07f; r.bruitCouleur = 0.75f; r.saturation = 0.3f; r.baffle = 0.4f; });
    ajouter (11, C, "Thérémine", [] (Reglages& r) {
        r.a = { fmDouce, 0.06f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { harmoniques, 0.15f, 0.0f, 0.3f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 1500.0f, 0.05f, 0.0f, 0.5f }; r.geste = souffle; r.duree = 0.55f; r.saturation = 0.2f;
        r.glisse = 0.13f; r.modeGlisse = ModeGlisse::toujours; r.espace = 0.7f; vibrato (r, 5.8f, 0.014f);
    });
    // --- 12. Blues
    ajouter (12, A, "Piano bastringue", [] (Reglages& r) { vieuxPiano (r, 1.0f, 1700.0f, 0.42f); });
    ajouter (12, R, "Guitare claire", [] (Reglages& r) { guitareSeche (r, 0.65f, 0.42f); r.baffle = 0.4f; r.saturation = 0.3f; });
    ajouter (12, C, "Harmonica", [] (Reglages& r) {
        anche (r, 0.6f, 1700.0f); r.b.fin = 9.0f; r.saturation = 0.4f; r.baffle = 0.5f; lier (r, sOnde3, cSouffle, 0.07f);
    });
    // --- 13. Hip-hop (boom bap)
    ajouter (13, A, "Piano échantillonné", [] (Reglages& r) { vieuxPiano (r, 0.35f, 1000.0f, 0.44f); r.saturation = 0.4f; r.baffle = 0.45f; r.bruit = 0.05f; });
    ajouter (13, R, "Boîte à musique", [] (Reglages& r) { petiteCloche (r, 0.5f, 1, 0.42f); r.saturation = 0.2f; });
    ajouter (13, C, "Violon en boucle", [] (Reglages& r) { archet (r, 0.4f, 0.36f); r.saturation = 0.35f; r.baffle = 0.55f; });
    // --- 14. Chillout et downtempo
    ajouter (14, A, "Rhodes tiède", [] (Reglages& r) { rhodes (r, 0.15f, 1300.0f, 0.62f); r.espace = 0.7f; });
    ajouter (14, R, "Pincé de verre", [] (Reglages& r) {
        petiteCloche (r, 0.6f, 0, 0.46f); r.a.epaisseur = 0.12f; r.espace = 0.75f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false }; lier (r, sOnde1, cFormeA, 0.08f);
    });
    ajouter (14, C, "Voix douce", [] (Reglages& r) { vocalise (r, 0.3f, 0.5f); });
    // --- 15. Reggaeton
    ajouter (15, A, "Synthé court", [] (Reglages& r) { accordBref (r, 900.0f, 0.12f, 0.36f); });
    ajouter (15, R, "Marimba", [] (Reglages& r) { lameDeBois (r, 0.0f, 0.3f); });
    ajouter (15, C, "Flûte de synthé", [] (Reglages& r) { fluteGrave (r, 0.2f, 1900.0f); r.a.epaisseur = 0.15f; r.glisse = 0.06f; });
    // --- 16. Classique
    ajouter (16, A, "Piano de concert", [] (Reglages& r) { pianoFeutre (r, 1700.0f, 0.58f); r.a.forme = 0.5f; r.espace = 0.65f; });
    ajouter (16, R, "Harpe", [] (Reglages& r) { harpe (r, 1100.0f, 0.55f); });
    ajouter (16, C, "Hautbois", [] (Reglages& r) { anche (r, 0.75f, 1800.0f); });
    // --- 17. Folk
    ajouter (17, A, "Guitare grattée", [] (Reglages& r) { guitareGrattee (r, 0.8f, 0.5f); });
    ajouter (17, R, "Guitare en arpèges", [] (Reglages& r) { guitareSeche (r, 0.75f, 0.52f); });
    ajouter (17, C, "Violon folk", [] (Reglages& r) { archet (r, 0.6f, 0.36f); r.bruit = 0.09f; });
    // --- 18. Metal (6/8)
    ajouter (18, A, "Guitares étouffées", [] (Reglages& r) { paume (r, 0.9f, 0.34f); });
    ajouter (18, R, "Guitare claire froide", [] (Reglages& r) { guitareSeche (r, 0.6f, 0.58f); r.a.epaisseur = 0.22f; r.espace = 0.75f; });
    ajouter (18, C, "Guitare harmonisée", [] (Reglages& r) { guitareSaturee (r, 0.75f, 0.7f); r.b.octave = 0; r.b.accord = 7.0f; r.b.niveau = 0.4f; r.glisse = 0.03f; vibrato (r, 5.4f, 0.007f); });
    // --- 19. Soul et funk
    ajouter (19, A, "Guitare funk", [] (Reglages& r) { skank (r, 0.9f, 0.18f); r.accent = 0.6f; });
    ajouter (19, R, "Clavinet", [] (Reglages& r) {
        r.a = { analogique, 0.72f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { harmoniques, 0.7f, 0.0f, 0.6f, 0, 0.0f, 4.0f };
        r.f1 = { passeBas, 900.0f, 0.18f, 0.42f, 0.5f }; r.geste = pince; r.duree = 0.26f; r.saturation = 0.4f; r.baffle = 0.5f; r.accent = 0.6f;
    });
    ajouter (19, C, "Trompette", [] (Reglages& r) { cuivre (r, 0.8f, 0.0f); });
    // --- 20. Country (boom-chicka)
    ajouter (20, A, "Guitare au médiator", [] (Reglages& r) { guitareGrattee (r, 1.0f, 0.36f); r.accent = 0.55f; });
    ajouter (20, R, "Banjo", [] (Reglages& r) { guitareSeche (r, 1.0f, 0.3f); r.f1.coupure = 1300.0f; r.baffle = 0.3f; r.saturation = 0.25f; });
    ajouter (20, C, "Guitare à barre", [] (Reglages& r) {
        guitareSeche (r, 0.55f, 0.82f); r.glisse = 0.1f; r.modeGlisse = ModeGlisse::toujours; r.saturation = 0.2f; r.baffle = 0.3f; r.espace = 0.65f; vibrato (r, 5.0f, 0.008f);
    });
    // --- 21. Pop rock
    ajouter (21, A, "Guitare crunch", [] (Reglages& r) { murDeGuitares (r, 0.45f); r.duree = 0.55f; });
    ajouter (21, R, "Guitare carillon", [] (Reglages& r) { guitareSeche (r, 0.95f, 0.5f); r.a.epaisseur = 0.18f; r.b.octave = 1; r.b.niveau = 0.3f; r.espace = 0.7f; });
    ajouter (21, C, "Orgue tenu", [] (Reglages& r) { orgue (r, 0.4f, 1.0f); });
    // --- 22. Afrobeat
    ajouter (22, A, "Guitare highlife", [] (Reglages& r) { skank (r, 0.75f, 0.28f); r.saturation = 0.2f; });
    ajouter (22, R, "Balafon", [] (Reglages& r) { lameDeBois (r, 0.8f, 0.3f); });
    ajouter (22, C, "Saxophone ténor", [] (Reglages& r) { saxophone (r, 0.7f); });
    // --- 23. Pop synthe
    ajouter (23, A, "Polysynthé", [] (Reglages& r) { accordBref (r, 1200.0f, 0.1f, 0.52f); r.geste = tenu; r.a.epaisseur = 0.4f; });
    ajouter (23, R, "Séquence années 80", [] (Reglages& r) { pinceSynthe (r, 900.0f, 0.2f, 0.36f); promener (r, p4mes, 0.08f); });
    ajouter (23, C, "Cuivre de synthé", [] (Reglages& r) { chantDeSynthe (r, 700.0f, 0.08f, 0.0f); r.geste = souffle; r.duree = 0.4f; r.f1.balayage = 0.35f; });
    // --- 24. Country (train)
    ajouter (24, A, "Guitare grattée", [] (Reglages& r) { guitareGrattee (r, 0.95f, 0.32f); });
    ajouter (24, R, "Banjo", [] (Reglages& r) { guitareSeche (r, 1.0f, 0.26f); r.f1.coupure = 1500.0f; r.baffle = 0.3f; r.saturation = 0.3f; });
    ajouter (24, C, "Violon country", [] (Reglages& r) { archet (r, 0.75f, 0.32f); r.glisse = 0.05f; });
    // --- 25. Blues rock
    ajouter (25, A, "Guitare d'ampli", [] (Reglages& r) { murDeGuitares (r, 0.55f); r.duree = 0.46f; r.f1.coupure = 2400.0f; });
    ajouter (25, R, "Guitare claire", [] (Reglages& r) { guitareSeche (r, 0.7f, 0.42f); r.saturation = 0.4f; r.baffle = 0.5f; });
    ajouter (25, C, "Orgue rock", [] (Reglages& r) { orgue (r, 0.65f, 1.0f); r.f1.coupure = 2800.0f; });
    // --- 26. Deep house
    ajouter (26, A, "Rhodes house", [] (Reglages& r) { rhodes (r, 0.6f, 1500.0f, 0.42f); promener (r, p4mes, 0.08f); });
    ajouter (26, R, "Pincé profond", [] (Reglages& r) { pinceSynthe (r, 480.0f, 0.22f, 0.36f); promener (r, p8mes, 0.12f); });
    ajouter (26, C, "Voix chaude", [] (Reglages& r) { vocalise (r, 0.45f, 0.42f); });
    // --- 27. Dub techno
    ajouter (27, A, "Accord dub court", [] (Reglages& r) {
        accordBref (r, 480.0f, 0.3f, 0.4f); r.f1.type = passeBande; r.f1.balayage = 0.2f; r.bruit = 0.08f; r.espace = 0.8f; promener (r, p8mes, 0.14f);
    });
    ajouter (27, R, "Gouttes de tôle", [] (Reglages& r) { petiteCloche (r, 0.7f, 0, 0.34f); r.f1 = { passeBande, 1100.0f, 0.3f, 0.15f, 0.5f }; r.saturation = 0.25f; r.espace = 0.85f; });
    ajouter (27, C, "Souffle tenu", [] (Reglages& r) { vocalise (r, 0.9f, 0.62f); r.bruit = 0.2f; r.f1.resonance = 0.3f; });
    // --- 28. Electro (house)
    ajouter (28, A, "Piano house", [] (Reglages& r) { pianoFeutre (r, 2200.0f, 0.4f); r.a.forme = 0.65f; r.a.epaisseur = 0.12f; r.saturation = 0.3f; r.accent = 0.5f; });
    ajouter (28, R, "Pincé filtré", [] (Reglages& r) { pinceSynthe (r, 700.0f, 0.3f, 0.32f); promener (r, p8mes, 0.14f); });
    ajouter (28, C, "Cordes disco", [] (Reglages& r) { archet (r, 0.7f, 0.42f); r.a.epaisseur = 0.4f; r.espace = 0.75f; });
    // --- 29. Bossa nova
    ajouter (29, A, "Guitare nylon", [] (Reglages& r) { guitareSeche (r, 0.15f, 0.4f); });
    ajouter (29, R, "Vibraphone", [] (Reglages& r) { vibraphone (r, 0.5f); r.b.octave = 0; });
    ajouter (29, C, "Flûte alto", [] (Reglages& r) { fluteGrave (r, 0.4f, 1500.0f); });
    // --- 30. Techno
    ajouter (30, A, "Accord techno", [] (Reglages& r) { accordBref (r, 650.0f, 0.3f, 0.32f); r.saturation = 0.4f; promener (r, p8mes, 0.12f); });
    ajouter (30, R, "Séquence de métal", [] (Reglages& r) {
        r.a = { fmCloche, 0.34f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { analogique, 0.5f, 0.0f, 0.35f, 0, 0.0f, 0.0f };
        r.f1 = { echelle, 520.0f, 0.36f, 0.42f, 0.4f }; r.geste = frappe; r.duree = 0.3f; r.saturation = 0.4f; r.accent = 0.7f; promener (r, p8mes, 0.14f);
    });
    ajouter (30, C, "Sirène douce", [] (Reglages& r) { chantDeSynthe (r, 900.0f, 0.3f, 1.0f); r.glisse = 0.12f; r.modeGlisse = ModeGlisse::toujours; });
    // --- 31. Techno roulante
    ajouter (31, A, "Accord sourd", [] (Reglages& r) { accordBref (r, 380.0f, 0.2f, 0.3f); promener (r, p8mes, 0.12f); });
    ajouter (31, R, "Séquence sourde", [] (Reglages& r) { pinceSynthe (r, 330.0f, 0.34f, 0.28f); r.a = { fmDouce, 0.4f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; promener (r, p8mes, 0.14f); });
    ajouter (31, C, "Fil tendu", [] (Reglages& r) { chantDeSynthe (r, 600.0f, 0.4f, 0.5f); r.a = { resonance, 0.3f, 0.1f, 1.0f, 0, 0.0f, 0.0f }; promener (r, p4mes, 0.12f); });
    // --- 32. Goa
    ajouter (32, A, "Accord goa", [] (Reglages& r) {
        accordBref (r, 800.0f, 0.4f, 0.4f); r.ondes[1] = { FormeOnde::rampe, true, p16, 1.0f, false }; lier (r, sOnde2, cSouffle, -0.25f); promener (r, p4mes, 0.12f);
    });
    ajouter (32, R, "Séquence goa", [] (Reglages& r) { pinceSynthe (r, 520.0f, 0.62f, 0.32f); r.saturation = 0.45f; r.accent = 0.75f; promener (r, p8mes, 0.18f); });
    ajouter (32, C, "Hautbois d'orient", [] (Reglages& r) { anche (r, 1.0f, 1500.0f); r.glisse = 0.07f; r.saturation = 0.35f; r.espace = 0.65f; vibrato (r, 5.6f, 0.012f); });
    // --- 33. Metal
    ajouter (33, A, "Guitares étouffées", [] (Reglages& r) { paume (r, 0.95f, 0.26f); });
    ajouter (33, R, "Guitare claire froide", [] (Reglages& r) { guitareSeche (r, 0.65f, 0.5f); r.a.epaisseur = 0.22f; r.espace = 0.75f; });
    ajouter (33, C, "Guitare harmonisée", [] (Reglages& r) { guitareSaturee (r, 0.85f, 0.66f); r.b.octave = 0; r.b.accord = 7.0f; r.b.niveau = 0.4f; r.glisse = 0.03f; vibrato (r, 5.8f, 0.008f); });
    // --- 34. Jazz
    ajouter (34, A, "Piano de jazz", [] (Reglages& r) { vieuxPiano (r, 0.2f, 1400.0f, 0.44f); });
    ajouter (34, R, "Vibraphone", [] (Reglages& r) { vibraphone (r, 0.46f); r.b.octave = 0; });
    ajouter (34, C, "Saxophone ténor", [] (Reglages& r) { saxophone (r, 0.35f); });
    // --- 35. Trap
    ajouter (35, A, "Piano sombre", [] (Reglages& r) { pianoFeutre (r, 700.0f, 0.62f); r.saturation = 0.2f; r.espace = 0.7f; });
    ajouter (35, R, "Boîte à musique", [] (Reglages& r) { petiteCloche (r, 0.4f, 1, 0.36f); r.f1.coupure = 1800.0f; });
    ajouter (35, C, "Flûte sombre", [] (Reglages& r) { fluteGrave (r, 0.5f, 900.0f); r.glisse = 0.06f; r.espace = 0.75f; });
    // --- 36. Ska
    ajouter (36, A, "Skank de guitare", [] (Reglages& r) { skank (r, 0.8f, 0.16f); });
    ajouter (36, R, "Orgue percussif", [] (Reglages& r) { orgue (r, 0.35f, 0.6f); r.geste = pince; r.duree = 0.22f; });
    ajouter (36, C, "Trombone", [] (Reglages& r) { cuivre (r, 0.5f, 0.0f); r.a.fin = -4.0f; r.glisse = 0.045f; r.duree = 0.3f; });
    // --- 37. Psytrance
    ajouter (37, A, "Accord psy", [] (Reglages& r) { accordBref (r, 900.0f, 0.42f, 0.3f); r.saturation = 0.4f; promener (r, p2mes, 0.12f); });
    ajouter (37, R, "Séquence psy", [] (Reglages& r) {
        pinceSynthe (r, 620.0f, 0.55f, 0.24f); r.saturation = 0.5f; r.accent = 0.75f; promener (r, p8mes, 0.18f);
        r.ondes[1] = { FormeOnde::hasard, true, p16, 1.0f, false }; lier (r, sOnde2, cCoupure1, 0.05f);
    });
    ajouter (37, C, "Voix d'ailleurs", [] (Reglages& r) {
        vocalise (r, 0.1f, 0.4f); r.saturation = 0.3f; r.f1.resonance = 0.35f; r.ondes[0] = { FormeOnde::derive, true, p4, 1.0f, false }; lier (r, sOnde1, cFormeA, 0.3f);
    });
    // --- 38. Jazz valse
    ajouter (38, A, "Piano de jazz", [] (Reglages& r) { vieuxPiano (r, 0.2f, 1300.0f, 0.5f); });
    ajouter (38, R, "Harpe", [] (Reglages& r) { harpe (r, 900.0f, 0.5f); });
    ajouter (38, C, "Clarinette", [] (Reglages& r) { anche (r, 0.0f, 1000.0f); });
    // --- 39. Dark psy
    ajouter (39, A, "Accord de métal", [] (Reglages& r) {
        r.a = { fmCloche, 0.45f, 0.1f, 0.9f, 0, 0.0f, 0.0f }; r.b = { resonance, 0.6f, 0.2f, 0.6f, 0, 0.0f, 13.0f };
        r.f1 = { passeBande, 700.0f, 0.4f, 0.3f, 0.4f }; r.geste = frappe; r.duree = 0.4f; r.saturation = 0.5f; r.espace = 0.8f; promener (r, p2mes, 0.2f);
    });
    ajouter (39, R, "Insectes", [] (Reglages& r) {
        r.a = { fmCreuse, 0.6f, 0.0f, 1.0f, 1, 0.0f, 0.0f }; r.b = { resonance, 0.5f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBande, 1400.0f, 0.5f, 0.3f, 0.5f }; r.geste = frappe; r.duree = 0.2f; r.saturation = 0.45f; r.espace = 0.85f; r.accent = 0.7f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false }; lier (r, sOnde1, cCoupure1, 0.14f);
    });
    ajouter (39, C, "Lamento", [] (Reglages& r) { vocalise (r, 1.0f, 0.56f); r.saturation = 0.4f; r.glisse = 0.15f; r.modeGlisse = ModeGlisse::toujours; });
    // --- 40. Valse
    ajouter (40, A, "Accordéon", [] (Reglages& r) {
        r.a = { harmoniques, 0.65f, 0.0f, 0.9f, 0, 0.0f, 0.0f }; r.b = { harmoniques, 0.5f, 0.0f, 0.8f, 0, 0.0f, 13.0f };
        r.f1 = { passeBas, 1700.0f, 0.06f, 0.08f, 0.4f }; r.geste = souffle; r.duree = 0.16f; r.saturation = 0.15f; r.espace = 0.5f;
    });
    ajouter (40, R, "Célesta", [] (Reglages& r) { petiteCloche (r, 0.2f, 1, 0.42f); });
    ajouter (40, C, "Violon", [] (Reglages& r) { archet (r, 0.6f, 0.42f); });
    // --- 41. Drum and bass
    ajouter (41, A, "Rhodes liquide", [] (Reglages& r) { rhodes (r, 0.4f, 1900.0f, 0.56f); r.a.epaisseur = 0.15f; r.espace = 0.75f; });
    ajouter (41, R, "Pincé de verre", [] (Reglages& r) { petiteCloche (r, 0.55f, 0, 0.36f); r.a.epaisseur = 0.12f; r.espace = 0.75f; });
    ajouter (41, C, "Reese du haut", [] (Reglages& r) { chantDeSynthe (r, 650.0f, 0.2f, 0.0f); r.a.epaisseur = 0.6f; r.b.octave = 0; r.b.epaisseur = 0.4f; promener (r, p2mes, 0.12f); });
    // --- 42. Punk
    ajouter (42, A, "Guitare punk", [] (Reglages& r) { murDeGuitares (r, 0.8f); r.duree = 0.4f; });
    ajouter (42, R, "Guitare hachée", [] (Reglages& r) { paume (r, 0.7f, 0.24f); });
    ajouter (42, C, "Guitare à l'octave", [] (Reglages& r) { guitareSaturee (r, 0.7f, 0.6f); r.b.octave = 1; r.b.niveau = 0.4f; });
    // --- 43. Pop punk
    ajouter (43, A, "Guitare crunch", [] (Reglages& r) { murDeGuitares (r, 0.65f); r.duree = 0.44f; });
    ajouter (43, R, "Guitare carillon", [] (Reglages& r) { guitareSeche (r, 0.95f, 0.4f); r.saturation = 0.45f; r.baffle = 0.5f; r.a.epaisseur = 0.12f; });
    ajouter (43, C, "Guitare à l'octave", [] (Reglages& r) { guitareSaturee (r, 0.6f, 0.6f); r.b.octave = 1; r.b.niveau = 0.45f; r.f1.coupure = 2400.0f; });
    // --- 44. Son et salsa (montuno)
    ajouter (44, A, "Piano montuno", [] (Reglages& r) { pianoFeutre (r, 2300.0f, 0.34f); r.a.forme = 0.62f; r.b.octave = 1; r.b.niveau = 0.35f; r.accent = 0.55f; });
    ajouter (44, R, "Tres", [] (Reglages& r) { guitareSeche (r, 0.85f, 0.3f); r.b = { harmoniques, 0.6f, 0.0f, 0.6f, 1, 0.0f, 6.0f }; });
    ajouter (44, C, "Trompette", [] (Reglages& r) { cuivre (r, 1.0f, 0.0f); r.duree = 0.3f; });
    // --- 45. Hardcore
    ajouter (45, A, "Guitare hardcore", [] (Reglages& r) { murDeGuitares (r, 0.95f); r.duree = 0.32f; r.f1.coupure = 3800.0f; });
    ajouter (45, R, "Guitare hachée", [] (Reglages& r) { paume (r, 0.85f, 0.2f); });
    ajouter (45, C, "Guitare qui grince", [] (Reglages& r) { guitareSaturee (r, 0.9f, 0.6f); r.b.octave = 0; r.b.accord = 1.0f; r.b.niveau = 0.3f; });
    // --- 46. Psychill
    ajouter (46, A, "Accord en écho", [] (Reglages& r) {
        accordBref (r, 560.0f, 0.24f, 0.56f); r.bruit = 0.05f; r.espace = 0.8f; promener (r, p8mes, 0.13f);
    });
    ajouter (46, R, "Pincé cristallin", [] (Reglages& r) {
        pinceSynthe (r, 700.0f, 0.32f, 0.52f); r.b = { fmCloche, 0.16f, 0.0f, 0.5f, 0, 0.0f, 4.0f }; r.saturation = 0.15f; r.espace = 0.82f; promener (r, p8mes, 0.15f);
    });
    ajouter (46, C, "Flûte des dunes", [] (Reglages& r) { fluteGrave (r, 0.6f, 1100.0f); r.glisse = 0.08f; r.espace = 0.82f; vibrato (r, 5.2f, 0.009f); });
    // --- 47. Psybient
    ajouter (47, A, "Accord suspendu", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 0.7f, 0, 0.0f, 0.0f }; r.b = { fmDouce, 0.2f, 0.2f, 0.8f, 0, 0.0f, 6.0f };
        r.f1 = { passeBas, 520.0f, 0.2f, 0.26f, 0.5f }; r.geste = souffle; r.duree = 0.72f; r.saturation = 0.1f; r.espace = 0.86f; r.phaseZero = false; promener (r, p8mes, 0.15f);
    });
    ajouter (47, R, "Perles de lune", [] (Reglages& r) {
        petiteCloche (r, 0.3f, 0, 0.62f); r.f1.coupure = 1400.0f; r.a.epaisseur = 0.1f; r.espace = 0.88f;
        r.ondes[0] = { FormeOnde::derive, true, p2, 1.0f, false }; lier (r, sOnde1, cFormeA, 0.12f);
    });
    ajouter (47, C, "Chant lointain", [] (Reglages& r) { vocalise (r, 0.5f, 0.66f); r.glisse = 0.12f; r.espace = 0.88f; });
    // --- 48. Chillgressive
    ajouter (48, A, "Accord feutré", [] (Reglages& r) { accordBref (r, 600.0f, 0.18f, 0.44f); r.espace = 0.75f; promener (r, p8mes, 0.14f); });
    ajouter (48, R, "Séquence claire", [] (Reglages& r) { pinceSynthe (r, 560.0f, 0.36f, 0.36f); r.saturation = 0.25f; r.espace = 0.75f; promener (r, p8mes, 0.17f); });
    ajouter (48, C, "Voix de velours", [] (Reglages& r) { vocalise (r, 0.35f, 0.46f); r.glisse = 0.09f; r.espace = 0.8f; });
    // --- 49. Psy progressive
    ajouter (49, A, "Accord creux", [] (Reglages& r) { accordBref (r, 680.0f, 0.34f, 0.34f); r.a = { creuse, 0.45f, 0.2f, 1.0f, 0, 0.0f, 0.0f }; r.saturation = 0.35f; promener (r, p8mes, 0.15f); });
    ajouter (49, R, "Séquence à pivot", [] (Reglages& r) {
        pinceSynthe (r, 480.0f, 0.46f, 0.3f); r.b = { fmCreuse, 0.3f, 0.0f, 0.5f, 0, 0.0f, 3.0f }; r.saturation = 0.42f; r.accent = 0.7f; promener (r, p8mes, 0.2f);
    });
    ajouter (49, C, "Voix découpée", [] (Reglages& r) {
        vocalise (r, 0.25f, 0.46f); r.saturation = 0.25f; r.f1.resonance = 0.3f; r.ondes[0] = { FormeOnde::rampe, true, p8, 1.0f, false }; lier (r, sOnde1, cSouffle, -0.3f);
    });
    // --- 50. Psy groovy (offbeat)
    ajouter (50, A, "Accord sec", [] (Reglages& r) { accordBref (r, 760.0f, 0.4f, 0.26f); r.saturation = 0.42f; promener (r, p4mes, 0.14f); });
    ajouter (50, R, "Séquence élastique", [] (Reglages& r) {
        pinceSynthe (r, 560.0f, 0.56f, 0.27f); r.saturation = 0.5f; r.accent = 0.75f; promener (r, p4mes, 0.16f);
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false }; lier (r, sOnde2, cCoupure1, 0.08f);
    });
    ajouter (50, C, "Réponse qui se tord", [] (Reglages& r) {
        chantDeSynthe (r, 640.0f, 0.55f, 0.6f); r.saturation = 0.45f; r.glisse = 0.1f; r.modeGlisse = ModeGlisse::toujours; r.duree = 0.5f; promener (r, p2, 0.12f);
    });
    // --- 51. Full-on
    ajouter (51, A, "Accord en porte", [] (Reglages& r) {
        accordBref (r, 950.0f, 0.34f, 0.5f); r.a.epaisseur = 0.5f; r.saturation = 0.35f; r.espace = 0.75f; promener (r, p4mes, 0.14f);
        r.ondes[1] = { FormeOnde::rampe, true, p16, 1.0f, false }; lier (r, sOnde2, cSouffle, -0.3f);
    });
    ajouter (51, R, "Arpège full-on", [] (Reglages& r) {
        pinceSynthe (r, 700.0f, 0.5f, 0.26f); r.a.epaisseur = 0.2f; r.saturation = 0.5f; r.accent = 0.75f; r.espace = 0.7f; promener (r, p4mes, 0.18f);
    });
    ajouter (51, C, "Réponse métallique", [] (Reglages& r) {
        r.a = { fmCreuse, 0.4f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { analogique, 0.0f, 0.2f, 0.5f, 0, 0.0f, 6.0f };
        r.f1 = { echelle, 620.0f, 0.44f, 0.36f, 0.4f }; r.geste = tenu; r.duree = 0.46f; r.saturation = 0.5f; r.glisse = 0.06f; r.espace = 0.7f; r.accent = 0.6f; promener (r, p2mes, 0.15f);
    });
    // --- 52. Forest
    ajouter (52, A, "Bois creux", [] (Reglages& r) {
        r.a = { resonance, 0.2f, 0.1f, 1.0f, 0, 0.0f, 0.0f }; r.b = { fmCloche, 0.2f, 0.0f, 0.5f, 0, 0.0f, 9.0f };
        r.f1 = { passeBande, 480.0f, 0.42f, 0.26f, 0.4f }; r.geste = frappe; r.duree = 0.36f; r.saturation = 0.4f; r.espace = 0.84f; promener (r, p2mes, 0.2f);
    });
    ajouter (52, R, "Grouillement", [] (Reglages& r) {
        r.a = { resonance, 0.3f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { fmCreuse, 0.5f, 0.0f, 0.5f, 0, 0.0f, 7.0f };
        r.f1 = { passeBande, 520.0f, 0.46f, 0.28f, 0.4f }; r.geste = frappe; r.duree = 0.22f; r.saturation = 0.45f; r.espace = 0.88f; r.accent = 0.7f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false }; lier (r, sOnde1, cCoupure1, 0.18f); lier (r, sOnde1, cFormeA, 0.3f); lier (r, sOnde1, cHauteur, 0.03f);
    });
    ajouter (52, C, "Hululement", [] (Reglages& r) {
        vocalise (r, 0.8f, 0.5f); r.saturation = 0.35f; r.glisse = 0.16f; r.modeGlisse = ModeGlisse::toujours; r.espace = 0.88f;
        r.ondes[0] = { FormeOnde::derive, true, p4, 1.0f, false }; lier (r, sOnde1, cHauteur, 0.03f);
    });
    // --- 53. Hitech
    ajouter (53, A, "Impact de circuit", [] (Reglages& r) {
        r.a = { fmCloche, 0.5f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { analogique, 0.5f, 0.1f, 0.6f, 0, 0.0f, 8.0f };
        r.f1 = { echelle, 620.0f, 0.5f, 0.42f, 0.4f }; r.geste = frappe; r.duree = 0.24f; r.saturation = 0.55f; r.accent = 0.7f; r.espace = 0.7f; promener (r, p1mes, 0.14f);
    });
    ajouter (53, R, "Rafale", [] (Reglages& r) {
        pinceSynthe (r, 640.0f, 0.58f, 0.18f); r.b = { fmCreuse, 0.5f, 0.0f, 0.6f, 0, 0.0f, 0.0f }; r.saturation = 0.58f; r.accent = 0.8f; promener (r, p2mes, 0.16f);
        r.ondes[1] = { FormeOnde::hasard, true, p16, 1.0f, false }; lier (r, sOnde2, cCoupure1, 0.12f); lier (r, sOnde2, cFormeB, 0.3f);
    });
    ajouter (53, C, "Robot bavard", [] (Reglages& r) {
        vocalise (r, 0.1f, 0.34f); r.saturation = 0.5f; r.f1.resonance = 0.4f; r.glisse = 0.03f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false }; lier (r, sOnde1, cFormeA, 0.4f);
    });
    // --- 54. Mentalcore
    ajouter (54, A, "Accord broyé", [] (Reglages& r) {
        accordBref (r, 520.0f, 0.42f, 0.36f); r.b = { fmCreuse, 0.4f, 0.0f, 0.6f, 0, 0.0f, 12.0f }; r.saturation = 0.7f; r.espace = 0.75f; promener (r, p8mes, 0.18f);
    });
    ajouter (54, R, "Boucle mentale", [] (Reglages& r) {
        r.a = { resonance, 0.4f, 0.0f, 1.0f, -1, 0.0f, 0.0f }; r.b = { analogique, 0.0f, 0.0f, 0.7f, -1, 0.0f, 6.0f };
        r.f1 = { echelle, 420.0f, 0.6f, 0.36f, 0.3f }; r.geste = frappe; r.duree = 0.32f; r.saturation = 0.72f; r.accent = 0.7f; r.espace = 0.7f; promener (r, p8mes, 0.22f);
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false }; lier (r, sOnde2, cFormeA, 0.25f); // jamais deux temps pareils
    });
    ajouter (54, C, "Voix d'usine", [] (Reglages& r) {
        vocalise (r, 0.9f, 0.56f); r.saturation = 0.65f; r.f1.resonance = 0.35f; r.glisse = 0.14f; r.modeGlisse = ModeGlisse::toujours; r.espace = 0.8f;
    });
    // --- 55. Acidcore
    ajouter (55, A, "Accord décapant", [] (Reglages& r) { accordBref (r, 440.0f, 0.64f, 0.3f); r.saturation = 0.68f; promener (r, p8mes, 0.18f); });
    ajouter (55, R, "303 saturée", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 340.0f, 0.84f, 0.48f, 0.2f }; r.geste = frappe; r.duree = 0.42f; r.saturation = 0.85f; r.accent = 0.9f; r.glisse = 0.05f; promener (r, p8mes, 0.2f);
        r.ondes[1] = { FormeOnde::hasard, true, p8, 1.0f, false }; lier (r, sOnde2, cBalayage1, 0.14f);
    });
    ajouter (55, C, "Acide tenue", [] (Reglages& r) {
        chantDeSynthe (r, 460.0f, 0.78f, 0.0f); r.b.niveau = 0.0f; r.saturation = 0.75f; r.glisse = 0.12f; r.modeGlisse = ModeGlisse::toujours; promener (r, p4mes, 0.2f);
    });
    // --- 56. Tribe
    ajouter (56, A, "Accord de sono", [] (Reglages& r) { accordBref (r, 470.0f, 0.36f, 0.3f); r.saturation = 0.58f; r.baffle = 0.2f; promener (r, p4mes, 0.15f); });
    ajouter (56, R, "Boucle tribe", [] (Reglages& r) {
        r.a = { analogique, 0.5f, 0.0f, 1.0f, -1, 0.0f, 0.0f }; r.b = { fmCloche, 0.3f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { echelle, 480.0f, 0.5f, 0.42f, 0.3f }; r.geste = frappe; r.duree = 0.28f; r.saturation = 0.6f; r.accent = 0.75f; promener (r, p4mes, 0.18f);
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false }; lier (r, sOnde2, cCoupure1, 0.09f);
    });
    ajouter (56, C, "Sirène de sono", [] (Reglages& r) {
        chantDeSynthe (r, 640.0f, 0.35f, 1.0f); r.saturation = 0.5f; r.glisse = 0.14f; r.modeGlisse = ModeGlisse::toujours;
        r.ondes[0] = { FormeOnde::sinus, true, p2, 1.0f, false }; lier (r, sOnde1, cHauteur, 0.05f);
    });
    // --- 57. Disco
    ajouter (57, A, "Guitare cocotte", [] (Reglages& r) { skank (r, 0.95f, 0.16f); r.accent = 0.6f; r.espace = 0.55f; });
    ajouter (57, R, "Clavinet disco", [] (Reglages& r) {
        r.a = { analogique, 0.72f, 0.0f, 1.0f, 0, 0.0f, 0.0f }; r.b = { harmoniques, 0.65f, 0.0f, 0.6f, 0, 0.0f, 4.0f };
        r.f1 = { passeBas, 760.0f, 0.2f, 0.42f, 0.5f }; r.geste = pince; r.duree = 0.24f; r.saturation = 0.35f; r.baffle = 0.45f; r.accent = 0.6f;
    });
    ajouter (57, C, "Cuivres disco", [] (Reglages& r) { cuivre (r, 0.7f, 0.0f); r.a.epaisseur = 0.22f; r.duree = 0.3f; r.espace = 0.65f; });
    // --- 58. Synthwave
    ajouter (58, A, "Polysynthé de nuit", [] (Reglages& r) { accordBref (r, 880.0f, 0.12f, 0.6f); r.geste = tenu; r.a.epaisseur = 0.42f; r.espace = 0.75f; });
    ajouter (58, R, "Arpège analogique", [] (Reglages& r) { pinceSynthe (r, 640.0f, 0.24f, 0.34f); r.a.epaisseur = 0.18f; r.saturation = 0.28f; r.espace = 0.7f; promener (r, p8mes, 0.15f); });
    ajouter (58, C, "Cuivre analogique", [] (Reglages& r) {
        chantDeSynthe (r, 560.0f, 0.1f, 0.0f); r.a.epaisseur = 0.3f; r.b.octave = 0; r.geste = souffle; r.duree = 0.46f; r.f1.balayage = 0.36f; r.espace = 0.7f;
    });
    // --- 59. Cloud rap
    ajouter (59, A, "Piano noyé", [] (Reglages& r) {
        pianoFeutre (r, 640.0f, 0.68f); r.a.epaisseur = 0.14f; r.espace = 0.85f; r.bruit = 0.05f; r.bruitCouleur = 0.7f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.8f, false }; lier (r, sOnde1, cHauteur, 0.005f);
    });
    ajouter (59, R, "Gouttes de coton", [] (Reglages& r) { petiteCloche (r, 0.15f, 0, 0.56f); r.f1.coupure = 1200.0f; r.a.epaisseur = 0.16f; r.espace = 0.88f; });
    ajouter (59, C, "Voix éthérée", [] (Reglages& r) { vocalise (r, 0.4f, 0.6f); r.a.epaisseur = 0.35f; r.glisse = 0.1f; r.espace = 0.9f; });
    // --- 60. Post-rock
    ajouter (60, A, "Guitare claire", [] (Reglages& r) { guitareSeche (r, 0.7f, 0.68f); r.a.epaisseur = 0.16f; r.saturation = 0.2f; r.baffle = 0.35f; r.espace = 0.8f; });
    ajouter (60, R, "Guitare en trémolo", [] (Reglages& r) {
        guitareSaturee (r, 0.3f, 0.4f); r.f1.coupure = 1700.0f; r.a.epaisseur = 0.14f; r.b.niveau = 0.2f; r.espace = 0.84f;
    });
    ajouter (60, C, "Violoncelle", [] (Reglages& r) { archetGrave (r, 0.6f); r.f1.coupure = 720.0f; r.espace = 0.75f; });
    // --- 61. Rock psyche
    ajouter (61, A, "Guitare à trémolo", [] (Reglages& r) {
        guitareSeche (r, 0.75f, 0.5f); r.saturation = 0.45f; r.baffle = 0.55f; r.espace = 0.65f;
        r.ondes[1] = { FormeOnde::sinus, true, p8t, 1.0f, false }; lier (r, sOnde2, cSouffle, 0.2f);
    });
    ajouter (61, R, "Sitar électrique", [] (Reglages& r) {
        guitareSeche (r, 0.9f, 0.52f); r.b = { resonance, 0.5f, 0.0f, 0.6f, 0, 0.0f, 9.0f }; r.f1.coupure = 1300.0f; r.saturation = 0.35f; r.baffle = 0.3f; r.espace = 0.65f;
    });
    ajouter (61, C, "Flûtes sur bande", [] (Reglages& r) {
        fluteGrave (r, 0.3f, 1300.0f); r.a.epaisseur = 0.22f; r.saturation = 0.28f; r.baffle = 0.35f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 2.2f, false }; lier (r, sOnde1, cHauteur, 0.007f);
    });
    // --- 62. Acid
    ajouter (nombreDePresets, A, "Accord acide", [] (Reglages& r) { accordBref (r, 480.0f, 0.66f, 0.34f); r.saturation = 0.45f; promener (r, p8mes, 0.15f); });
    ajouter (nombreDePresets, R, "Séquence acide", [] (Reglages& r) { pinceSynthe (r, 380.0f, 0.78f, 0.34f); r.b.niveau = 0.0f; r.saturation = 0.5f; r.accent = 0.85f; promener (r, p8mes, 0.18f); });
    ajouter (nombreDePresets, C, "Sirène acide", [] (Reglages& r) { chantDeSynthe (r, 520.0f, 0.75f, 1.0f); r.glisse = 0.1f; r.modeGlisse = ModeGlisse::toujours; promener (r, p4mes, 0.16f); });

    // --- Batterie : un kit de la Drum Machine par preset. La duree, l'espace et la saturation bougent, et quelques pieces (`retouches`).
    struct UnKit { const char* kit; const char* nom; float duree, saturation, espace; };
    static constexpr UnKit kits[nombreDePresets] = {
        { "ronde", "Ronde", 0.5f, 0.0f, 0.5f },          { "ronde", "Ronde, tout doux", 0.46f, 0.0f, 0.6f },
        { "feutre", "Feutre", 0.55f, 0.0f, 0.6f },       { "lichen", "Lichen", 0.5f, 0.0f, 0.6f },
        { "laiton", "Laiton lourd", 0.66f, 0.2f, 0.7f }, { "pluie", "Averse", 0.58f, 0.0f, 0.75f },
        { "laiton", "Laiton feutré", 0.52f, 0.0f, 0.6f }, { "cave", "Cave 140", 0.46f, 0.05f, 0.5f },
        { "cassette", "Cassette", 0.5f, 0.1f, 0.45f },   { "abysse", "Abysse", 0.48f, 0.05f, 0.65f },
        { "bristol", "Bristol", 0.5f, 0.1f, 0.55f },     { "feutre", "Feutre serré", 0.46f, 0.05f, 0.45f },
        { "trottoir", "Trottoir", 0.5f, 0.1f, 0.45f },   { "aes", "Rosée", 0.52f, 0.0f, 0.7f },
        { "eclat", "Éclat", 0.46f, 0.05f, 0.5f },        { "sousbois", "Sous-bois", 0.54f, 0.0f, 0.65f },
        { "sousbois", "Sous-bois sec", 0.44f, 0.0f, 0.5f }, { "laiton", "Laiton", 0.5f, 0.25f, 0.6f },
        { "feutre", "Feutre franc", 0.48f, 0.1f, 0.5f }, { "ronde", "Ronde sèche", 0.42f, 0.0f, 0.4f },
        { "laiton", "Laiton franc", 0.5f, 0.05f, 0.55f }, { "terre", "Terre", 0.48f, 0.0f, 0.55f },
        { "eclat", "Éclat large", 0.58f, 0.05f, 0.75f }, { "racines", "Racines", 0.4f, 0.0f, 0.45f },
        { "laiton", "Laiton d'ampli", 0.5f, 0.15f, 0.5f }, { "parquet", "Parquet", 0.5f, 0.0f, 0.55f },
        { "brume", "Brume", 0.52f, 0.05f, 0.75f },       { "rebond", "Rebond", 0.5f, 0.05f, 0.55f },
        { "lichen", "Lichen fin", 0.42f, 0.0f, 0.5f },   { "hangar", "Hangar", 0.5f, 0.1f, 0.55f },
        { "fumee", "Fumée", 0.42f, 0.1f, 0.6f },         { "medina", "Médina", 0.48f, 0.05f, 0.6f },
        { "laiton", "Laiton de guerre", 0.46f, 0.3f, 0.6f }, { "ronde", "Ronde vive", 0.46f, 0.0f, 0.55f },
        { "bitume", "Bitume", 0.52f, 0.1f, 0.5f },       { "feutre", "Feutre vif", 0.42f, 0.05f, 0.45f },
        { "orbite", "Orbite", 0.48f, 0.05f, 0.5f },      { "ronde", "Ronde à trois temps", 0.5f, 0.0f, 0.6f },
        { "circuit", "Court-circuit", 0.46f, 0.15f, 0.7f }, { "grenier", "Grenier", 0.46f, 0.0f, 0.55f },
        { "ressort", "Ressort 174", 0.48f, 0.1f, 0.55f }, { "parpaing", "Parpaing", 0.44f, 0.15f, 0.5f },
        { "vieux-break", "Vieux break", 0.46f, 0.1f, 0.5f }, { "racines", "Racines claires", 0.42f, 0.0f, 0.5f },
        { "fonderie", "Fonderie", 0.42f, 0.25f, 0.5f },
        // les styles prioritaires : psychill a rock psyche
        { "aes", "Rosée du soir", 0.52f, 0.05f, 0.72f }, { "pluie", "Averse lente", 0.62f, 0.0f, 0.82f },
        { "parquet", "Parquet feutré", 0.5f, 0.05f, 0.65f }, { "orbite", "Orbite basse", 0.5f, 0.05f, 0.55f },
        { "orbite", "Orbite sèche", 0.44f, 0.1f, 0.42f }, { "orbite", "Orbite franche", 0.48f, 0.12f, 0.55f },
        { "orbite", "Orbite noire", 0.46f, 0.15f, 0.75f }, { "circuit", "Circuit éclair", 0.38f, 0.35f, 0.5f },
        { "fonderie", "Fonderie mentale", 0.52f, 0.45f, 0.65f }, { "enclume", "Enclume acide", 0.48f, 0.4f, 0.5f },
        { "hangar", "Hangar de teuf", 0.46f, 0.3f, 0.45f }, { "feutre", "Feutre à paillettes", 0.46f, 0.05f, 0.55f },
        { "parquet", "Parquet néon", 0.54f, 0.1f, 0.75f }, { "bitume", "Bitume mouillé", 0.56f, 0.05f, 0.78f },
        { "laiton", "Laiton de nef", 0.58f, 0.05f, 0.82f }, { "feutre", "Feutre à fuzz", 0.52f, 0.2f, 0.62f },
        { "enclume", "Enclume", 0.46f, 0.2f, 0.5f } };
    // Le kick de teuf (frappes/SaveursKick.h) de chaque style de tekno : 12 Mental, 11 Acide, 7 Roule.
    struct UneSaveur { int preset; int saveur; };
    static constexpr UneSaveur saveurs[] = { { 54, 12 }, { 55, 11 }, { 56, 7 },
        // le kick de chaque style psy et techno : 13 Claque, 14 Souple, 15 Sous-sol, 16 Os, 17 Éclair, 18 Coton, 19 Soleil, 20 Presse, 21 Semelle
        { 51, 13 }, { 37, 13 }, { 50, 14 }, { 49, 14 }, { 52, 15 }, { 39, 16 }, { 53, 17 }, { 46, 18 }, { 48, 18 }, { 32, 19 }, { 30, 20 }, { 31, 20 }, { 28, 21 }, { 26, 21 } };
    // Les pieces d'un kit qu'un style veut autrement : hauteur (demi-tons), longueur, couleur, niveau (dB).
    struct UneRetouche { int preset; int piece; ReglagesPiece reglages; };
    enum : int { kick, caisse, clap, rim, charleys, toms, ride, crash };
    static constexpr UneRetouche retouches[] = {
        { 46, kick, { 0.0f, 0.5f, 0.5f, 0.0f } },    { 46, charleys, { 0.0f, 0.5f, 0.45f, -2.0f } },
        { 49, charleys, { 0.0f, 0.5f, 0.5f, -1.0f } }, { 50, charleys, { 0.0f, 0.42f, 0.55f, 1.0f } },
        { 51, clap, { 0.0f, 0.55f, 0.55f, 1.0f } },   { 51, charleys, { 0.0f, 0.5f, 0.56f, 1.0f } },
        { 52, kick, { 0.0f, 0.5f, 0.5f, 0.0f } },   { 52, caisse, { 0.0f, 0.5f, 0.4f, -4.0f } },
        { 52, charleys, { 0.0f, 0.45f, 0.4f, -2.0f } },
        { 53, kick, { 0.0f, 0.5f, 0.5f, 0.0f } },    { 53, caisse, { 2.0f, 0.4f, 0.6f, -1.0f } },
        { 54, kick, { 0.0f, 0.48f, 0.5f, 0.0f } }, // la Duree du kit ne raccourcit pas le bloc kick et basse
        { 54, charleys, { 0.0f, 0.45f, 0.42f, -3.0f } },
        { 55, kick, { 0.0f, 0.52f, 0.5f, 0.0f } },
        { 55, charleys, { 0.0f, 0.45f, 0.45f, -2.0f } },
        { 56, kick, { 0.0f, 0.54f, 0.5f, 0.0f } },
        { 56, toms, { 0.0f, 0.5f, 0.5f, 1.0f } },
        { 57, charleys, { 0.0f, 0.55f, 0.56f, 1.5f } },
        { 58, caisse, { -3.0f, 0.68f, 0.52f, 2.0f } }, { 58, toms, { -2.0f, 0.62f, 0.5f, 1.0f } }, // la caisse longue des annees 80
        { 59, kick, { -2.0f, 0.68f, 0.42f, 0.0f } },  { 59, charleys, { 0.0f, 0.45f, 0.45f, -2.0f } },
        { 60, crash, { 0.0f, 0.68f, 0.45f, 2.0f } },  { 60, caisse, { -1.0f, 0.58f, 0.46f, 0.0f } },
        { 61, toms, { 0.0f, 0.6f, 0.46f, 1.0f } },    { 61, charleys, { 0.0f, 0.5f, 0.42f, 0.0f } } };

    for (int n = 1; n <= nombreDePresets; ++n)
    {
        const auto& k = kits[n - 1];
        int saveur = 0;
        for (const auto& une : saveurs)
            if (une.preset == n)
                saveur = une.saveur;
        auto r = base (Role::batterie);
        r.duree = k.duree; r.saturation = k.saturation; r.espace = k.espace; r.liens = {};
        r.niveau = std::pow (10.0f, niveauxDesFrappes[n - 1] / 20.0f);
        std::array<ReglagesPiece, nombreDePieces> p {};
        for (const auto& une : retouches)
            if (une.preset == n)
                p[static_cast<size_t> (une.piece)] = une.reglages;
        s.push_back ({ std::string ("humus-") + preset (n).id + "-" + suffixeDuRole (Role::batterie), k.nom, n, Role::batterie, r, k.kit, p, saveur });
    }

    // --- FX : les memes effets, dans le caractere du preset.
    static constexpr CaractereFx caracteres[] = {
        //  nom                       duree  satur. espace couleur grave  souffles echo
        { "Souffles discrets",        0.42f, 0.0f,  0.5f,  0.4f,  -8.0f, -2.0f,  -4.0f },
        { "Voiles",                   0.62f, 0.0f,  0.85f, 0.38f, -6.0f,  1.0f,   0.0f },
        { "Bande qui file",           0.46f, 0.35f, 0.45f, 0.34f, -4.0f,  0.0f,  -1.0f },
        { "Chambre d'écho",           0.55f, 0.15f, 0.75f, 0.42f,  0.0f, -1.0f,   3.0f },
        { "Éboulement",               0.52f, 0.5f,  0.65f, 0.5f,   2.0f,  0.0f,  -4.0f },
        { "Montées franches",         0.5f,  0.1f,  0.6f,  0.55f,  0.0f,  1.0f,   0.0f },
        { "Tunnel",                   0.56f, 0.25f, 0.7f,  0.46f,  1.0f,  0.0f,   1.0f },
        { "Décollage",                0.5f,  0.2f,  0.75f, 0.62f,  0.0f,  2.0f,   1.0f },
        { "Descente de grave",        0.58f, 0.2f,  0.55f, 0.44f,  3.0f, -1.0f,  -1.0f },
        { "Forêt qui grouille",       0.6f,  0.3f,  0.85f, 0.42f, -1.0f,  1.0f,   2.0f },
        { "Coupures nettes",          0.34f, 0.3f,  0.5f,  0.62f, -2.0f,  1.0f,  -1.0f },
        { "Spirale",                  0.6f,  0.45f, 0.7f,  0.5f,   2.0f,  1.0f,   3.0f },
        { "Néons",                    0.6f,  0.1f,  0.8f,  0.55f,  1.0f,  0.0f,   1.0f } };
    enum : int { discret, voile, bande, echo, eboulement, franc, tunnel, decollage, descente, foret, coupures, spirale, neons };
    static constexpr int lequel[nombreDePresets] = {
        discret, discret, discret, discret, eboulement, voile, discret, echo, bande, echo, bande, discret, bande, voile, descente, discret,
        discret, eboulement, discret, discret, franc, franc, franc, discret, franc, voile, echo, franc, discret, tunnel, tunnel, decollage,
        eboulement, discret, descente, franc, decollage, discret, tunnel, discret, descente, eboulement, franc, discret, eboulement,
        voile, voile, voile, decollage, decollage, decollage, foret, coupures, spirale, spirale, tunnel, discret, neons, voile, voile, echo,
        tunnel };
    for (int n = 1; n <= nombreDePresets; ++n)
    {
        const auto& c = caracteres[lequel[n - 1]];
        auto r = base (Role::fx);
        r.duree = c.duree; r.saturation = c.saturation; r.espace = c.espace; r.liens = {};
        r.niveau = std::pow (10.0f, niveauxDesFrappes[nombreDePresets + n - 1] / 20.0f);
        std::array<ReglagesPiece, nombreDePieces> p {};
        for (auto& une : p)
            une.couleur = c.couleur;
        p[0].niveau = p[6].niveau = c.grave;      // Impact, Descente 808
        p[3].niveau = p[4].niveau = c.souffles;   // Montee, Souffles
        p[5].niveau = c.echo;
        s.push_back ({ std::string ("humus-") + preset (n).id + "-" + suffixeDuRole (Role::fx), c.nom, n, Role::fx, r, nullptr, p });
    }
}
} // namespace humus::detail
