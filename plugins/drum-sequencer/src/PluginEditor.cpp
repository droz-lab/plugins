#include "PluginEditor.h"
#include "Presets.h"

#include <bit>
#include "moteur/Courbes.h"

namespace colours = droz::ui::colours;
namespace metrics = droz::ui::metrics;

namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

constexpr int W = PluginProcessor::baseWidth, H = PluginProcessor::baseHeight;
constexpr int gaucheX = 16; // 24/12 : la largeur de la colonne principale suit la fenetre de droite (Contenu::gaucheW)
// 0.23 : les zones de la facade sont des membres de Contenu (le bandeau Compo Groove se replie)


/** Couleurs du prototype (grille, calques, evolution). Hors de droz::ui pour l'instant : a proposer
    dans l'habillage commun (PR commun:) quand la V1 sera figee. */
namespace pal
{
const juce::Colour cell { 0xff23272c }, cellQ { 0xff2b3036 }, cellLine { 0xff363c44 }, survol { 0xff5a626b }; // 0.12 : plus visibles
const juce::Colour bouton { 0xff2c3137 }, boutonOn { 0xff4a525b }, boutonOnLine { 0xffc9ced3 };
// 24/12 (homogeneisation) : les couleurs par sens de droz::ui
const juce::Colour variation = colours::variation, fill = colours::fill, evolution = colours::evolution, pitch = colours::hauteur;
const juce::Colour padPlein { 0xff30353b }, marche { 0xff2b3036 }, sombre { 0xff5c646c };
const juce::Colour pistes[dds::nbPistes] = {
    juce::Colour (0xfff2262e), juce::Colour (0xffb01e25), juce::Colour (0xffff7a1a), juce::Colour (0xffc45a12),
    juce::Colour (0xfff2c94c), juce::Colour (0xffe6dc8a), juce::Colour (0xfff2a93b), juce::Colour (0xffd4b254),
    juce::Colour (0xffb08560), juce::Colour (0xff62b57a), juce::Colour (0xff4fa3d9), juce::Colour (0xff8c93e0),
};
// pistes ajoutees : XCOL du prototype
const juce::Colour libres[] = { juce::Colour (0xff45c9ad), juce::Colour (0xfff27ba3), juce::Colour (0xffb48cf2), juce::Colour (0xff9ccf63) };
juce::Colour couleurPiste (int v) { return v < dds::nbPistes ? pistes[v] : libres[(v - dds::nbPistes) % 4]; }
// 0.22 (Zomban) : une couleur par role, sans vert (le violet a la place)
juce::Colour couleurRole (int r)
{
    switch (r)
    {
        case dds::roles::pouls: return juce::Colour (0xfff2262e);
        case dds::roles::backbeat: return juce::Colour (0xffff7a1a);
        case dds::roles::clave: return juce::Colour (0xffff5b1f);
        case dds::roles::reponse: return juce::Colour (0xff9b6cf0);
        case dds::roles::accompagnement: return juce::Colour (0xfff2c94c);
        default: return juce::Colour (0xff8e979f);
    }
}
const juce::Colour memoires[PluginProcessor::nbCouleursMemoire] = {
    juce::Colour (0xffe5484d), juce::Colour (0xfff08a3c), juce::Colour (0xfff2c94c), juce::Colour (0xff62b57a),
    juce::Colour (0xff4fa3d9), juce::Colour (0xff8c93e0), juce::Colour (0xffb48cf2), juce::Colour (0xfff27ba3),
    juce::Colour (0xff45c9ad), juce::Colour (0xffb08560), juce::Colour (0xffeceff1), juce::Colour (0xff8e979f),
};
const char* nomsCouleurs[PluginProcessor::nbCouleursMemoire] = { "Rouge", "Orange", "Jaune", "Vert", "Bleu", "Lavande",
                                                                  "Violet", "Rose", "Turquoise", "Brun", "Blanc", "Gris" };
juce::Colour melange (juce::Colour c, float part, juce::Colour fond) { return fond.interpolatedWith (c, part); }
} // namespace pal

constexpr int rolls[] = { 1, 2, 3, 4, 6, 8 };
int rangRoll (int r)
{
    for (int i = 5; i >= 0; --i)
        if (r >= rolls[i])
            return i;
    return 0;
}

void cadre (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& titre, juce::Colour couleurTitre = colours::dim)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r.toFloat(), metrics::corner);
    if (titre.isNotEmpty())
    {
        g.setColour (couleurTitre);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (titre), r.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft, false);
    }
}

void regler (PluginProcessor& p, const char* id, float valeurReelle)
{
    if (auto* prm = p.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (valeurReelle));
        prm->endChangeGesture();
    }
}

/** Cadenas du prototype (SVG 16 x 16) : anse ouverte et penchee quand la piste est libre. */
void dessinerCadenas (juce::Graphics& g, juce::Rectangle<float> r, bool ferme, juce::Colour col)
{
    const float k = juce::jmin (r.getWidth(), r.getHeight()) / 16.0f;
    const auto t = juce::AffineTransform::scale (k).translated (r.getCentreX() - 8.0f * k, r.getCentreY() - 8.0f * k);
    juce::Path anse;
    anse.startNewSubPath (5.0f, 7.0f);
    anse.lineTo (5.0f, 5.0f);
    anse.addCentredArc (8.0f, 5.0f, 3.0f, 3.0f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
    anse.lineTo (11.0f, 7.0f);
    if (! ferme)
        anse.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (18.0f), 11.0f, 7.0f).translated (3.0f, -1.0f));
    g.setColour (col);
    g.strokePath (anse, juce::PathStrokeType (1.6f), t);
    juce::Path corps;
    corps.addRoundedRectangle (3.2f, 7.0f, 9.6f, 7.0f, 1.4f);
    g.fillPath (corps, t);
}

/** Bouton d'en-tete de piste (M, cadenas) au style du prototype. */
void dessinerIconeBiblio (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    // 0.24 : la bibliotheque = quatre petites cartes ; 24/12 : le dessin commun de droz::ui (tous les plugins)
    droz::ui::dessinerBibliotheque (g, r, c);
}

void fondBouton (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool survol)
{
    g.setColour (on ? pal::boutonOn : juce::Colours::transparentBlack);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on ? pal::boutonOnLine : (survol ? pal::survol : pal::bouton));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
}
} // namespace

//==============================================================================
juce::Rectangle<int> Grille::ligne (juce::Rectangle<int> zone, int v) const
{
    // 0.22 : lignes rangees par role, un petit espace entre deux roles ; elles se resserrent pour tenir dans la hauteur
    const int row = v >= 0 && v < dds::maxPistes ? rangLigne[v] : 0;
    const int nbG = std::max (1, nbRoles);
    const int h = juce::jlimit (12, 44, (zone.getHeight() - (nbG + 1) * espaceGroupe) / std::max (1, nbV));
    const int y = zone.getY() + (groupeLigne[row] + 1) * espaceGroupe + row * h;
    return { zone.getX(), y, zone.getWidth(), h };
}

void Grille::rangerParRole()
{
    // 0.28 (25/12, choix Zomban) : rangee par roles (comme la 0.27) ; le groupe du son (droz/kit.h) est ecrit sous le nom de chaque piste
    static const int ordreRoles[] = { dds::roles::pouls, dds::roles::backbeat, dds::roles::clave, dds::roles::reponse, dds::roles::accompagnement, dds::roles::libre };
    // Roles lus une seule fois : relus dans chaque tour, une piste qui change de role au meme moment (autre fil, tablette,
    // memoire) comptait deux fois et la 17e ligne s'ecrivait hors des tableaux.
    int roles[dds::maxPistes];
    for (int v = 0; v < nbV; ++v)
        roles[v] = processor.roleEffectif (v);
    int row = 0, g = -1;
    nbRoles = 0;
    for (int ro : ordreRoles)
    {
        bool vu1 = false;
        for (int v = 0; v < nbV; ++v)
        {
            int r = roles[v];
            if (r < dds::roles::pouls || r > dds::roles::libre)
                r = dds::roles::libre;
            if (r != ro)
                continue;
            if (! vu1)
            {
                vu1 = true;
                ++g;
                ++nbRoles;
            }
            ordre[row] = v;
            rangLigne[v] = row;
            roleV[v] = ro;
            groupeV[v] = processor.groupeDe (v);
            groupeLigne[row] = g;
            ++row;
        }
    }
    versionKitVue = processor.versionKit.load();
}

void Grille::calculer()
{
    vu = processor.reglages();
    versionVue = processor.versionEditionsUI();
    nbV = processor.nbPistesActives();
    rangerParRole();
    const auto& ed = processor.editions();
    dds::generer (vu, a, b, &ed);
    // evolution : pendant la lecture, la grille montre le pattern du cycle qui joue
    const double evo = processor.apvts.getRawParameterValue ("evolution")->load() / 100.0;
    const int mj = processor.mesureJouee.load();
    if (processor.sons() != nullptr)
    {
        cycleVu = 0;
        versionEvoVue = processor.versionEvo.load();
        if (processor.cycleEvolution() > 0 && (processor.suspendus.load() & PluginProcessor::eEvolution) == 0)
        {
            if (evolution == nullptr)
                evolution = std::make_unique<dds::Evolution>();
            processor.evoluerVue (*evolution, vu, a, b);
        }
        cycleJoue = -1;
        suspendusVus = processor.suspendus.load();
    }
    else
        cycleVu = (evo > 0.0 && processor.hostPlaying.load() && mj >= 4) ? std::min (mj / 4, dds::Evolution::maxCycles) : 0;
    if (cycleVu > 0)
    {
        if (evolution == nullptr)
            evolution = std::make_unique<dds::Evolution>();
        const dds::Motif *A, *B;
        evolution->aller (vu, evo, ed, a, b, cycleVu, A, B);
        const dds::Motif a2 = *A, b2 = *B;
        a = a2;
        b = b2;
        evolution->cycle = evolution->cyclePrec = -1; // la base a change : on repartira de zero
    }
    evoVue = evo;
    cacheArc.vider();
    kit = dds::kitDe (vu);
    aCalculer = false;
}

int Grille::empreinteJeu() const
{
    uint32_t h = 17;
    for (auto* id : { "fills", "type_fill", "longueur_fill", "arc", "arc_forme", "arc_profondeur" })
        if (const auto* x = processor.apvts.getRawParameterValue (id))
            h = h * 31u + (uint32_t) juce::roundToInt (x->load() * 8.0f);
    return (int) (h & 0xffffffu);
}

/** La carte de ce qui sonne, refaite quand le pattern, le cycle (ou, avec un arc, la mesure) change. */
void Grille::suivreJouee (int bar)
{
    if (processor.sons() == nullptr)
        return;
    const auto cq = processor.calques();
    int h = bar / 4 * 8 + empreinteJeu();
    for (int i = 0; i < 4; ++i)
        h = h * 2 + (cq.variation[i] ? 1 : 0) + (cq.fill[i] ? 2 : 0);
    if (h == cycleJoue)
        return;
    cycleJoue = h;
    for (auto& c : cartesSans)
        c = nullptr;
    processor.carteJouee (jouee, bar);
}

const PluginProcessor::CarteJouee& Grille::carteSans (uint32_t effet)
{
    auto& c = cartesSans[(size_t) std::countr_zero (effet)];
    if (c == nullptr)
    {
        c = std::make_unique<PluginProcessor::CarteJouee>();
        processor.carteJouee (*c, barVue(), effet);
    }
    return *c;
}

bool Grille::tirageUtile() const
{
    for (const auto* m : { &a, &b })
        for (int v = 0; v < nbV; ++v)
            for (int s = 0; s < longueur (v); ++s)
                if (const auto& x = m->pistes[v].pas[s]; x.on && (x.prob < 100 || x.cd != 0))
                    return true;
    return false;
}

static constexpr const char* nomsConditions[] = { "1:2 (mesures impaires)", "2:2 (mesures paires)", "1:4", "2:4", "3:4", "4:4", "FILL (si fill)", "!FILL (sans fill)", "PRE (comme la condition d'avant)",
                                                  "PHR (1re mesure de la phrase)", "APF (après un fill)", "ARC (1re mesure de l'arc ou impact du drop)" };

/** Ce que l'effet fait a la case, en trois mots : de « sans » a « avec ». */
static juce::String difference (const dds::Pas& sans, const dds::Pas& avec)
{
    if (sans.on != avec.on)
        return fr (avec.on ? "ajoute le coup" : "tait le coup");
    if (! avec.on)
        return {};
    juce::StringArray t;
    const auto signe = [] (int x) { return (x > 0 ? "+" : "") + juce::String (x); };
    if (std::abs (sans.vel - avec.vel) > 1)
        t.add (fr ("vélocité ") + signe (avec.vel - sans.vel));
    if (sans.roll != avec.roll)
        t.add (fr ("roll ×") + juce::String (avec.roll));
    if (sans.pt != avec.pt)
        t.add ("hauteur " + signe (avec.pt - sans.pt));
    if (sans.prob != avec.prob)
        t.add (fr ("probabilité ") + juce::String (avec.prob) + " %");
    return t.joinIntoString (", ");
}

Grille::Fiche Grille::ficheDe (int v, int s)
{
    using P = PluginProcessor;
    suivreCalcul();
    suivreJouee (barVue());
    Fiche f;
    f.v = v;
    f.s = s;
    f.mesure = mesureVue();
    f.partie = partieVue();
    const auto q = vueIci (v, s);
    f.pas = q.calque ? q.x.x : q.dessous;
    f.dessinee = processor.editions().def[f.partie][v][s] == 2;
    f.verrou = processor.verrouillee (v);
    const bool aMesure = longueur (v) == vu.pas;
    f.sonne = aMesure ? jouee.vel[f.mesure][v][s] != 0 : f.pas.on;
    auto joue = [&] (const P::CarteJouee& c) {
        auto x = c.pas[f.mesure][v][s];
        x.on = c.vel[f.mesure][v][s] != 0;
        return x;
    };
    const auto ici = joue (jouee);
    const uint32_t la = (processor.effetsActifs() | P::eTirage | P::eRegles) & ~processor.suspendus.load();
    struct Def
    {
        uint32_t effet;
        const char* nom;
        juce::Colour couleur;
        bool retirable;
    };
    const Def defs[] = { { P::eMacros, "Macros", colours::text, true }, { P::eVariations, "Variation", colours::variation, true }, { P::eFills, "Fill", colours::fill, false },
                         { P::eArc, "Arc", colours::evolution, true }, { P::eEvolution, "Évolution", colours::evolution, true }, { P::ePads, "Pads de densité", colours::accent, true },
                         { P::eLiens, "Lien entre rôles", colours::variation, true }, { P::eRegles, "Règle", colours::dim, true } };
    if (aMesure)
        for (const auto& d : defs)
        {
            if ((la & d.effet) == 0)
                continue;
            const auto sans = joue (carteSans (d.effet));
            if (const auto t = difference (sans, ici); t.isNotEmpty())
                f.influences.push_back ({ d.effet, d.effet == P::eMacros ? processor.macrosPoussees (true) : fr (d.nom), t, d.couleur, d.retirable, sans });
        }
    if (f.pas.on && (f.pas.prob < 100 || f.pas.cd != 0) && (la & P::eTirage) != 0)
    {
        auto sans = f.pas;
        sans.prob = 100;
        sans.cd = 0;
        juce::String t = f.pas.prob < 100 ? juce::String (f.pas.prob) + " %" : juce::String();
        if (f.pas.cd >= 1 && f.pas.cd <= 12)
            t << (t.isEmpty() ? "" : ", ") << fr (nomsConditions[f.pas.cd - 1]).upToFirstOccurrenceOf (" (", false, false);
        f.influences.push_back ({ P::eTirage, f.pas.prob < 100 ? fr ("Probabilité") : juce::String ("Condition"), t + fr (f.sonne ? "" : " : pas cette fois"), colours::dim, true, sans });
    }
    // Ce qui ne touche que le son du coup
    const auto& cs = processor.editions().courbes;
    for (int i = 0; i < cs.nb && (la & P::eCourbes) != 0; ++i)
        if (const auto& c = cs.c[i]; c.on != 0 && dds::courbes::vise (c, kit, v) && ! (c.cible == dds::courbes::gTout && kit.son[v] != nullptr && std::strcmp (kit.son[v], "kick") == 0))
            f.influences.push_back ({ P::eCourbes, "Courbe " + fr (dds::courbes::NOMS_PARAM[juce::jlimit (0, dds::courbes::nbParams - 1, (int) c.par)]), "sur le son", colours::hauteur, false, {} });
    if (processor.horsBuild (v))
        f.influences.push_back ({ P::eBuild, "Build", fr ("cette piste n'est pas encore entrée"), colours::text, false, {} });
    return f;
}

void Grille::retirer (const Fiche& f, const Influence& i)
{
    if (! i.retirable || f.verrou)
        return;
    auto x = i.sans;
    x.ajout = x.deplace = false;
    processor.debutGeste();
    processor.ecrirePas (f.partie, f.v, f.s, x);
    if (surEdition)
        surEdition();
    calculer();
    repaint();
}

bool Grille::jamais (int v, int s, int partie) const
{
    for (int k = 0; k < 4; ++k)
        if ((dds::partieDe (vu.forme, k) == 'B' ? 1 : 0) == partie && jouee.vel[k][v][s] != 0)
            return false;
    return true;
}

int Grille::barVue() const
{
    const int mj = processor.mesureJouee.load();
    return suivre && processor.hostPlaying.load() && mj >= 0 ? mj : mesureAffichee;
}

int Grille::mesureVue() const { return ((barVue() % 4) + 4) % 4; }

Grille::Vue Grille::vueDe (int v, int s, int bar, const dds::Motif& A, const dds::Motif& B, const dds::Calques& cq, bool fillsOn) const
{
    // calques (variations, fills) : sur les pistes a la longueur de la mesure ; les autres montrent leur motif
    const auto& r = vu;
    const auto& ed = processor.editions();
    const bool verrou = pourLesSons != nullptr ? pourLesSons->cadenas (v) : ed.verrou[v];
    const bool aMesure = longueur (v) == r.pas;
    const int partie = dds::partieDe (r.forme, bar) == 'B' ? 1 : 0;
    Vue q;
    q.dessous = (partie == 1 ? B : A).pistes[v].pas[s];
    q.x = { q.dessous, dds::Origine::base };
    if (! aMesure)
        return q;
    auto& cs = q.x;
    cs = dds::caseJouee (r, kit, cq, A, B, bar, s, v, ! verrou, fillsOn && ! verrou);
    if (processor.sons() != nullptr && cycleJoue >= 0)
    {
        // 02/01/2027 (Zomban : « des cases qui restent eteintes ») : la grille montre ce qui sonne. Une note du pattern que le
        // tirage, un lien ou une regle tait dans tout le cycle ne se montre pas ; muette dans cette mesure seulement, elle palit.
        const bool dessinee = ed.def[partie][v][s] == 2;
        q.tu = cs.x.on && jouee.vel[((bar % 4) + 4) % 4][v][s] == 0;
        if (q.dessous.on && ! dessinee && jamais (v, s, partie))
        {
            q.dessous.on = false;
            if (cs.origine == dds::Origine::base)
                cs.x.on = false;
        }
        if (q.tu && cs.origine != dds::Origine::base && ! dessinee)
            cs = { q.dessous, dds::Origine::base };
    }
    q.calque = cs.origine != dds::Origine::base
               && ((cs.origine == dds::Origine::variation && voirVariations) || (cs.origine == dds::Origine::fill && voirFills));
    q.couleur = cs.origine == dds::Origine::fill ? pal::fill : pal::variation;
    if (v >= 4 && v < dds::nbPistes && ! verrou)
    {
        // 0.23 (Zomban) : ce que font les pads de jeu se voit dans la grille (densite des hats et percus,
        // rolls tenus sur le premier hat), en pointilles orange, comme a la lecture
        const auto& stj = processor.structure();
        const int dens = v < 8 ? stj.densHats : stj.densPercs;
        dds::Pas gx = cs.x;
        if (dens != 50 && (processor.suspendus.load() & PluginProcessor::ePads) == 0 && ed.def[partie][v][s] != 2)
            gx = dds::densifier (gx, dens, v, s, dds::pasParTemps (r.pas), bar, static_cast<uint32_t> (r.graine), v == 4 || v == 8);
        const float rx = processor.padRollX.load();
        if (v == 4 && rx >= 0.0f && processor.sons() == nullptr)
        {
            gx = dds::note (100);
            gx.roll = static_cast<uint8_t> (2 + juce::roundToInt (rx * 4.0f));
        }
        if (gx.on != cs.x.on || gx.roll != cs.x.roll)
        {
            cs.x = gx;
            q.calque = true;
            q.couleur = colours::accent;
            q.tu = false;
        }
    }
    // Drum Machine : le roll tenu va sur les pistes choisies, ou sur une a la fois, temps par temps (PluginProcessor::coupsDuPas)
    if (const float rx = processor.padRollX.load(); rx >= 0.0f && processor.sons() != nullptr)
    {
        const uint32_t choix = processor.rollPistes.load();
        const auto prend = [&] (int k) { return (choix >> k & 1u) != 0 && ! processor.piste_muette (k); };
        bool roule = prend (v);
        if (roule && processor.rollTourne.load())
        {
            int nb = 0, rang = 0;
            for (int k = 0; k < nbV; ++k)
                if (prend (k))
                {
                    rang += k < v ? 1 : 0;
                    ++nb;
                }
            roule = (bar * r.pas + s) / std::max (1, dds::pasParTemps (r.pas)) % nb == rang;
        }
        if (roule)
        {
            cs.x = dds::note (100);
            cs.x.roll = static_cast<uint8_t> (2 + juce::roundToInt (rx * 4.0f));
            q.calque = true;
            q.couleur = colours::accent;
            q.tu = false;
        }
    }
    return q;
}

Grille::Vue Grille::vueIci (int v, int s)
{
    const auto cq = processor.calques();
    const dds::Motif *A = &a, *B = &b;
    suivreJouee (barVue());
    if (cq.arc > 0)
        cacheArc.motifs (vu, &processor.editions(), dds::arcQ (cq, barVue()), a, b, A, B);
    return vueDe (v, s, barVue(), *A, *B, cq, processor.apvts.getRawParameterValue ("fills")->load() > 0.5f && (processor.suspendus.load() & PluginProcessor::eFills) == 0);
}

dds::Pas Grille::pasTouche (int partie, int v, int s)
{
    if (processor.sons() == nullptr || partie != partieVue())
        return base (partie, v, s);
    const auto q = vueIci (v, s);
    if (q.calque && q.x.origine == dds::Origine::fill)
    {
        voirFills = false;
        if (surFillsCaches)
            surFillsCaches();
    }
    auto x = q.calque ? q.x.x : q.dessous;
    x.ajout = x.deplace = false;
    return x;
}

int Grille::partieVue() const
{
    return dds::partieDe (processor.reglages().forme, mesureVue()) == 'B' ? 1 : 0;
}

juce::Rectangle<float> Grille::rectCase (juce::Rectangle<int> zone, int v, int s) const
{
    const auto l = ligne (zone, v);
    const int x0 = zone.getX() + largeurNoms, largeur = zone.getRight() - 6 - x0;
    const int cols = colonnes(), bt = dds::pasParTemps (vu.pas);
    const int espaces = (cols - 1) / bt; // un petit espace entre les temps
    const float pasW = (largeur - espaces * 6.0f) / cols;
    const float x = x0 + s * pasW + (s / bt) * 6.0f;
    return { x + 2.0f, l.getY() + 2.0f, pasW - 4.0f, l.getHeight() - 4.0f };
}

int Grille::colonnes() const noexcept
{
    int c = vu.pas;
    for (int v = 0; v < nbV; ++v)
        c = std::max (c, longueur (v));
    return juce::jlimit (2, dds::maxPas, c);
}

juce::Rectangle<int> Grille::boutonVerrou (juce::Rectangle<int> zone, int v) const
{
    const auto l = ligne (zone, v);
    return { zone.getX() + largeurNoms - 34, l.getY() + 3, 24, l.getHeight() - 6 };
}

juce::Rectangle<int> Grille::boutonSolo (juce::Rectangle<int> zone, int v) const
{
    return boutonVerrou (zone, v).translated (-24, 0).withWidth (22);
}

juce::Rectangle<int> Grille::boutonMuet (juce::Rectangle<int> zone, int v) const
{
    return boutonVerrou (zone, v).translated (-48, 0).withWidth (22);
}

juce::Rectangle<int> Grille::boutonDe (juce::Rectangle<int> zone, int v) const
{
    return boutonVerrou (zone, v).translated (-76, 0);
}

juce::Rectangle<int> Grille::boutonChoix (juce::Rectangle<int> zone, int v) const
{
    return boutonVerrou (zone, v).translated (-102, 0); // 0.24 : bibliotheque, a cote du de
}

juce::Rectangle<int> Grille::boutonReglages (juce::Rectangle<int> zone, int v) const
{
    return boutonVerrou (zone, v).translated (-128, 0);
}

juce::Rectangle<int> Grille::enTeteGroupe (juce::Rectangle<int> zone, int g) const
{
    // 0.16 : le style du groupe passe au-dessus des pas ; la colonne des noms garde le titre et les boutons du groupe
    const auto l = ligne (zone, g * 4);
    return { l.getX() + largeurNoms, l.getY() - espaceGroupe + 2, 300, espaceGroupe - 2 };
}

juce::Rectangle<int> Grille::boutonGroupe (juce::Rectangle<int> zone, int g, int quoi) const
{
    const int v = std::min (g * 4, nbV - 1);
    const auto l = ligne (zone, v);
    const auto col = quoi == 0 ? boutonDe (zone, v) : (quoi == 1 ? boutonMuet (zone, v) : boutonSolo (zone, v));
    return { col.getX(), l.getY() - espaceGroupe + 3, col.getWidth(), espaceGroupe - 5 };
}

juce::Rectangle<int> Grille::boutonSwingGroupe (juce::Rectangle<int> zone, int g) const
{
    const auto l = ligne (zone, std::min (g * 4, nbV - 1));
    return { zone.getRight() - 6 - 190, l.getY() - espaceGroupe + 2, 190, espaceGroupe - 2 };
}

void Grille::menuSwingGroupe (int g)
{
    // 0.17 (Zomban) : swing et placement propres au groupe (ex. snare en retard, kick et hats droits)
    const int sw = processor.swingGroupe (g), pl = processor.placeGroupe (g);
    juce::PopupMenu m, ms, mp;
    ms.addItem (1, fr ("Comme le swing général"), true, sw == 0);
    for (int p = 50; p <= 75; p += (p < 60 ? 2 : 5))
        ms.addItem (p, juce::String (p) + (p == 50 ? fr (" % (droit)") : " %"), true, sw == p);
    for (int ms2 : { -20, -15, -10, -5, 0, 5, 10, 15, 20, 30 })
        mp.addItem (200 + ms2 + 20, (ms2 > 0 ? "+" : "") + juce::String (ms2) + (ms2 < 0 ? fr (" ms (en avant)") : ms2 > 0 ? fr (" ms (en arrière)") : " ms"), true, pl == ms2);
    m.addSectionHeader (fr ("Swing et placement du groupe"));
    m.addSubMenu ("Swing", ms);
    m.addSubMenu ("Placement", mp);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, g] (int r) {
        if (r == 1)
            processor.reglerSwingGroupe (g, 0);
        else if (r >= 50 && r <= 75)
            processor.reglerSwingGroupe (g, r);
        else if (r >= 200)
            processor.reglerPlaceGroupe (g, r - 220);
        else
            return;
        repaint();
    });
}

void Grille::menuStyleGroupe (int g)
{
    // G1 : un style par groupe (kick + snare, hats, percussions), sinon celui du style principal
    const int actuel = processor.styleGroupe (g);
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Style de ce groupe"));
    m.addItem (1, fr ("Comme le style principal"), true, actuel < 0);
    m.addSeparator();
    ddsui::ajouterStylesParFamille (m, 100, actuel);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                     [this, g] (int r) {
                         if (r == 1)
                             processor.reglerStyleGroupe (g, -1);
                         else if (r >= 100)
                             processor.reglerStyleGroupe (g, r - 100);
                         else
                             return;
                         calculer();
                         repaint();
                     });
}

void Grille::menuPiste (int v)
{
    // engrenage : reglages de la piste (longueur = polymetrie, note, sortie de la hauteur, solo)
    using C = PluginProcessor::ChampPiste;
    juce::PopupMenu m, lg, no, so, cc, amp;
    const int actuelle = processor.longueurPiste (v), N = vu.pas;
    lg.addItem (1000, fr ("La mesure (") + juce::String (N) + fr (" pas)"), true, actuelle == 0);
    for (int n : { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 20, 21, 24, 28, 32 })
        if (n != N)
            lg.addItem (1000 + n, juce::String (n) + " pas", true, actuelle == n);

    const auto nomNote = [] (int n) { return juce::MidiMessage::getMidiNoteName (n, true, true, 3) + " (" + juce::String (n) + ")"; };
    const int note = processor.reglagePiste (v, C::note);
    no.addItem (2000, fr ("Celle du kit : ") + nomNote (dds::noteCarte (static_cast<dds::Carte> (processor.carteNotes.load()), v, kit.son[v], kit.note[v])), true, note == 0);
    for (int o = 0; o < 11; ++o)
    {
        juce::PopupMenu oc;
        for (int n = o * 12; n < juce::jmin (128, o * 12 + 12); ++n)
            oc.addItem (2000 + juce::jmax (1, n), nomNote (n), n > 0, note == n);
        // 0.16 (bug Zomban) : la note du kit (0) cochait « Octave -2 », et on ne pouvait plus revenir en arriere
        no.addSubMenu (fr ("Octave ") + juce::String (o - 2), oc, true, nullptr, note > 0 && note >= o * 12 && note < o * 12 + 12);
    }

    const int sortie = processor.reglagePiste (v, C::sortiePitch);
    so.addItem (3000, fr ("Notes : la hauteur change la note (sampler, Simpler)"), true, sortie == 0);
    so.addItem (3001, fr ("CC : note fixe (pad de drum rack), un CC porte la hauteur (64 = 0)"), true, sortie == 1);
    const int numCC = processor.reglagePiste (v, C::ccPitch);
    cc.addItem (4000, fr ("Par défaut : CC ") + juce::String (102 + (v % 16)), true, numCC == 0);
    for (int b = 0; b < 8; ++b)
    {
        juce::PopupMenu bloc;
        for (int n = b * 16; n < b * 16 + 16; ++n)
            bloc.addItem (4000 + juce::jmax (1, n), "CC " + juce::String (n), n > 0, numCC == n);
        cc.addSubMenu ("CC " + juce::String (b * 16) + "-" + juce::String (b * 16 + 15), bloc);
    }
    const int a = processor.reglagePiste (v, C::ampPitch);
    for (int n : { 2, 5, 7, 12, 24 })
        amp.addItem (5000 + n, fr ("±") + juce::String (n) + fr (" demi-tons"), true, (a == 0 ? 12 : a) == n);

    m.addSectionHeader (processor.nomPiste (v));
    {
        // toute la piste (A et B) : velocite, probabilite, ecart, roll, hauteur
        juce::PopupMenu tp, tv, tpr, te, tr;
        int k = 0;
        for (const char* t : { "−20 %", "−10 %", "+10 %", "+20 %", "Toutes à 127", "Toutes à 100", "Toutes à 80", "Toutes à 60" })
            tv.addItem (9000 + k++, fr (t));
        k = 0;
        for (const char* t : { "100 %", "90 %", "75 %", "50 %", "25 %" })
            tpr.addItem (9100 + k++, t);
        k = 0;
        for (const char* t : { "Aucun", "6", "12", "24" })
            te.addItem (9200 + k++, t);
        k = 0;
        for (const char* t : { "Aucun (coup simple)", "2", "3", "4" })
            tr.addItem (9300 + k++, t);
        tp.addSubMenu (fr ("Vélocité"), tv);
        tp.addSubMenu (fr ("Probabilité"), tpr);
        tp.addSubMenu (fr ("Écart de vélocité"), te);
        tp.addSubMenu ("Roll", tr);
        tp.addItem (9400, fr ("Hauteur à 0"));
        {
            // 0.35 (Zomban) : une ligne qui ne joue qu'une fois par phrase ou par arc (la crash par exemple)
            juce::PopupMenu nj;
            k = 0;
            for (const char* t : { "Partout", "1re mesure de la phrase", "Après un fill", "1re mesure de l'arc (et impact du drop)" })
                nj.addItem (9500 + k++, fr (t));
            tp.addSubMenu (fr ("Ne joue que"), nj);
        }
        m.addSubMenu (fr ("Toute la piste (A et B)"), tp);
        m.addSeparator();
    }
    {
        // 0.17 : role de la piste (pouls, backbeat, clave, reponse, accompagnement, libre)
        juce::PopupMenu ro;
        const int choisi = processor.rolePiste (v), effectif = processor.roleEffectif (v);
        ro.addItem (10000, choisi == 0 ? fr ("Celui du style (") + fr (dds::roles::nomRole (effectif)) + ")" : fr ("Celui du style"), true, choisi == 0);
        for (int k = 1; k < dds::roles::nbRoles; ++k)
            ro.addItem (10000 + k, fr (dds::roles::nomRole (k)), true, choisi == k);
        m.addSubMenu (fr ("Rôle : ") + fr (dds::roles::nomRole (effectif)), ro);
    }
    m.addSubMenu (fr ("Longueur (polymétrie)"), lg);
    m.addSubMenu (fr ("Note MIDI"), no);
    m.addSeparator();
    m.addSubMenu (fr ("Sortie de la hauteur"), so);
    m.addSubMenu (fr ("CC de hauteur"), cc, sortie == 1);
    m.addSubMenu (fr ("Plage du CC de hauteur"), amp, sortie == 1);
    if (v < dds::nbPistes)
        m.addItem (7000, fr ("Évolue à chaque cycle"), true, dds::evolue (processor.editions(), v));
    // 24/12 (Zomban) : plus de Solo dans ce menu (le bouton S de la piste suffit)
    m.addSeparator();
    if (v >= dds::nbPistes)
        m.addItem (8000, fr ("Retirer la piste"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (
                         localAreaToGlobal (boutonReglages (getLocalBounds().reduced (1), v))),
                     [this, v] (int r) {
                         using C2 = PluginProcessor::ChampPiste;
                         if (r >= 10000)
                         {
                             processor.reglerRole (v, r - 10000);
                             calculer();
                             repaint();
                             return;
                         }
                         if (r >= 9000)
                         {
                             modifierToutePiste (v, (r - 9000) / 100, (r - 9000) % 100);
                             return;
                         }
                         if (r == 8000)
                             processor.retirerPiste (v);
                         else if (r >= 7000)
                             processor.reglerPiste (v, C2::evolue, dds::evolue (processor.editions(), v) ? 2 : 1);
                         else if (r >= 6000)
                             processor.reglerPiste (v, C2::solo, processor.reglagePiste (v, C2::solo) ? 0 : 1);
                         else if (r >= 5000)
                             processor.reglerPiste (v, C2::ampPitch, r - 5000);
                         else if (r >= 4000)
                             processor.reglerPiste (v, C2::ccPitch, r - 4000 == processor.reglagePiste (v, C2::ccPitch) ? 0 : r - 4000);
                         else if (r >= 3000)
                             processor.reglerPiste (v, C2::sortiePitch, r - 3000);
                         else if (r >= 2000) // recliquer la note cochee : retour a celle du kit
                             processor.reglerPiste (v, C2::note, r - 2000 == processor.reglagePiste (v, C2::note) ? 0 : r - 2000);
                         else if (r >= 1000)
                             processor.reglerLongueur (v, r - 1000);
                         else
                             return;
                         calculer();
                         repaint();
                     });
}

void Grille::menuSon (int v)
{
    // 0.28 : le son de la piste parmi les sons communs avec la boite a rythme (droz/kit.h), ranges par groupe de depart ;
    // il donne la note MIDI (carte de notes du ⚙) et le groupe (un crash va dans Cymbales). Puis le groupe, au choix.
    namespace K = droz::kit;
    const int actuel = processor.sonChoisi (v) ? (int) processor.sonDe (v) : -1;
    juce::PopupMenu m;
    m.addSectionHeader (processor.nomPiste (v) + fr (" : son de la piste"));
    m.addItem (1, fr ("Celui du style"), true, actuel < 0);
    m.addSeparator();
    for (int g = 0; g < K::nbGroupesDepart; ++g)
    {
        juce::PopupMenu sm;
        bool coche = false;
        for (int k = 0; k < K::nbSons; ++k)
            if (K::groupeParDefaut ((K::Son) k) == g)
            {
                sm.addItem (100 + k, fr (K::info ((K::Son) k).nom) + fr ("  ·  note ") + juce::String (K::info ((K::Son) k).note), true, k == actuel);
                coche = coche || k == actuel;
            }
        m.addSubMenu (fr (K::nomGroupe (g)), sm, true, nullptr, coche);
    }
    m.addSeparator();
    {
        juce::PopupMenu gm;
        const int ga = processor.groupeDe (v);
        for (int g = 0; g < K::maxGroupes; ++g)
            if (processor.kitPerso.groupes[g].actif)
                gm.addItem (300 + g, processor.nomGroupe (g), true, g == ga);
        gm.addSeparator();
        gm.addItem (3, fr ("Nouveau groupe"), processor.ajouterGroupeLibre());
        gm.addItem (4, fr ("Celui du son"), processor.kitPerso.groupe[v] >= 0);
        m.addSubMenu (fr ("Groupe"), gm);
    }
    m.addItem (2, fr ("Autres réglages (note, longueur, rôle…)"));
    const auto cible = ligne (getLocalBounds().reduced (1), v).withWidth (largeurNoms - 142);
    juce::Component::SafePointer<Grille> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (cible)), [moi, v] (int r) {
        if (moi == nullptr || r <= 0)
            return;
        auto& p = moi->processor;
        if (r == 2)
        {
            moi->menuPiste (v);
            return;
        }
        if (r == 1)
            p.choisirSon (v, -1);
        else if (r == 3)
            p.choisirGroupe (v, p.ajouterGroupe());
        else if (r == 4)
            p.choisirGroupe (v, -1);
        else if (r >= 300)
            p.choisirGroupe (v, r - 300);
        else if (r >= 100)
            p.choisirSon (v, r - 100);
        moi->calculer();
        moi->repaint();
    });
}

void Grille::menuGroupe (int g)
{
    // 0.28 : renommer un groupe, sa couleur (les memes groupes que la boite a rythme)
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Groupe ") + processor.nomGroupe (g));
    m.addItem (1, fr ("Renommer…"));
    juce::PopupMenu cm;
    for (int c = 0; c < droz::ui::colours::trackCount; ++c)
    {
        const bool ici = processor.sons() != nullptr;
        juce::PopupMenu::Item it (ici ? fr (droz::reperes::nomsSons[c]) : fr ("Couleur ") + juce::String (c + 1));
        it.itemID = 10 + c;
        it.colour = ici ? droz::reperes::son (c) : droz::ui::colours::track (c);
        it.isTicked = processor.kitPerso.groupes[g].couleur == c;
        cm.addItem (it);
    }
    m.addSubMenu (fr ("Couleur"), cm);
    juce::Component::SafePointer<Grille> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [moi, g] (int r) {
        if (moi == nullptr || r <= 0)
            return;
        if (r >= 10)
        {
            moi->processor.colorerGroupe (g, r - 10);
            moi->repaint();
            return;
        }
        auto* f = new juce::AlertWindow (fr ("Renommer le groupe"), {}, juce::MessageBoxIconType::NoIcon, moi.getComponent());
        f->addTextEditor ("nom", moi->processor.nomGroupe (g));
        f->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
        f->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        f->enterModalState (true, juce::ModalCallbackFunction::create ([moi, f, g] (int ok) {
                                if (moi != nullptr && ok == 1)
                                {
                                    moi->processor.renommerGroupe (g, f->getTextEditorContents ("nom"));
                                    moi->repaint();
                                }
                            }),
                            true);
    });
}

void Grille::modifierToutePiste (int v, int champ, int choix)
{
    // les pas qui jouent (generes ou dessines) des deux parties, ecrits avec la modification
    static dds::Pas pas[2][dds::maxPas];
    const int n = longueur (v);
    for (int ab = 0; ab < 2; ++ab)
        for (int s = 0; s < dds::maxPas; ++s)
        {
            auto x = s < n ? base (ab, v, s) : dds::Pas {};
            x.ajout = false;
            x.deplace = false;
            if (x.on)
            {
                const auto vel = [] (double a) { return static_cast<uint8_t> (juce::jlimit (1, 127, juce::roundToInt (a))); };
                switch (champ)
                {
                    case 0:
                    {
                        static constexpr double f[] = { 0.8, 0.9, 1.1, 1.2 };
                        static constexpr int fixe[] = { 127, 100, 80, 60 };
                        x.vel = choix < 4 ? vel (x.vel * f[choix]) : vel (fixe[juce::jlimit (0, 3, choix - 4)]);
                        break;
                    }
                    case 1: { static constexpr int p[] = { 100, 90, 75, 50, 25 }; x.prob = static_cast<uint8_t> (p[juce::jlimit (0, 4, choix)]); break; }
                    case 2: { static constexpr int e[] = { 0, 6, 12, 24 }; x.ecart = static_cast<uint8_t> (e[juce::jlimit (0, 3, choix)]); break; }
                    case 3: x.roll = static_cast<uint8_t> (juce::jlimit (0, 3, choix) + 1); x.span = 1; if (x.roll == 1) x.gl = 0; break;
                    case 4: x.aPt = false; x.pt = 0; x.gl = 0; break;
                    case 5: { static constexpr uint8_t c[] = { 0, 10, 11, 12 }; x.cd = c[juce::jlimit (0, 3, choix)]; break; }
                    default: break;
                }
            }
            pas[ab][s] = x;
        }
    processor.ecrirePiste (v, pas, n);
    calculer();
    repaint();
}

bool Grille::caseSous (juce::Point<int> p, int& v, int& s) const
{
    const auto zone = getLocalBounds().reduced (1);
    for (int vv = 0; vv < nbV; ++vv)
    {
        const auto l = ligne (zone, vv);
        if (p.y < l.getY() || p.y >= l.getBottom())
            continue;
        for (int ss = 0; ss < longueur (vv); ++ss)
            if (rectCase (zone, vv, ss).expanded (3.0f, 2.0f).contains (p.toFloat()))
            {
                v = vv;
                s = ss;
                return true;
            }
    }
    return false;
}

juce::String Grille::getTooltip()
{
    const auto p = getMouseXYRelative();
    const auto zone = getLocalBounds().reduced (1);
    for (int k = 0; k < nbGroupes(); ++k)
    {
        if (boutonGroupe (zone, k, 0).contains (p))
            return k == 3 ? fr ("Dé des pistes ajoutées : des coups au hasard. Pendant la lecture, il part à la mesure suivante.")
                          : fr ("Dé du groupe : un nouveau pattern pour ce groupe seulement, dans son style. Pendant la lecture, il part à la mesure suivante.");
        if (boutonGroupe (zone, k, 1).contains (p))
            return fr ("Couper tout le groupe. Alt + clic ou clic droit : solo du groupe.");
        if (boutonGroupe (zone, k, 2).contains (p))
            return fr ("Solo du groupe : seuls les groupes et pistes en solo jouent.");
        if (k < 3 && enTeteGroupe (zone, k).contains (p))
            return fr ("Style de ce groupe (sinon celui du style principal).");
        if (boutonSwingGroupe (zone, k).contains (p))
            return fr ("Swing et placement du groupe : son propre swing (sinon le général) et une avance ou un retard en ms "
                       "(une snare 10 à 15 ms en retard = le « pocket »). Gardés par les mémoires.");
    }
    for (int v = 0; v < nbV && pourLesSons != nullptr; ++v)
    {
        if (! ligne (zone, v).withWidth (largeurNoms).contains (p) || poignee (zone, v).expanded (2, 0).contains (p) || boutonMuet (zone, v).contains (p) || boutonSolo (zone, v).contains (p))
            continue;
        if (boutonReglages (zone, v).contains (p))
            return fr ("Réglages du son : groupe, rôle, note MIDI, sortie, favori.");
        if (boutonChoix (zone, v).contains (p))
            return fr ("Choisir un son pour cette piste dans la bibliothèque.");
        if (boutonDe (zone, v).contains (p))
            return fr ("Varier le son de cette piste (l'écart du dé est en haut).");
        if (boutonVerrou (zone, v).contains (p))
            return fr ("Cadenas du son : le dé n'y touche plus.");
        return fr ("Choisir cette piste. Clic droit : son menu.");
    }
    for (int v = 0; v < nbV; ++v)
    {
        if (poignee (zone, v).expanded (2, 0).contains (p))
            return fr ("Glisser la piste sur un autre rôle pour qu'elle le prenne (Pouls, Backbeat, Clave, Réponse, Accompagnement, Libre).");
        if (boutonMuet (zone, v).contains (p))
            return processor.horsBuild (v) ? fr ("Build : cette piste n'est pas encore entrée. Un clic la coupe aussi pour la suite.") : fr ("Couper la piste (rien n'est envoyé en MIDI). Alt + clic ou clic droit : solo (les autres pistes se taisent).");
        if (boutonSolo (zone, v).contains (p))
            return fr ("Solo : seules les pistes en solo jouent (plusieurs possibles).");
        if (boutonReglages (zone, v).contains (p))
            return fr ("Réglages de la piste : longueur (polymétrie), note MIDI, sortie de la hauteur (notes ou CC), évolution (point orange), solo.");
        if (boutonChoix (zone, v).contains (p))
            return fr ("Bibliothèque de la piste : choisir parmi des aperçus (idées Droz ou mes phrases), au lieu du dé. "
                       "Si la piste est dans la sélection (Sél. 6), toute la sélection.");
        if (boutonDe (zone, v).contains (p))
            return v >= dds::nbPistes ? fr ("Tirer cette piste au dé : des coups au hasard, selon la densité.")
                                      : fr ("Tirer cette piste au dé : elle change seule, dans l'esprit du style (ses notes écrites en A sont effacées).");
        if (ligne (zone, v).withWidth (largeurNoms - 166).contains (p))
            return fr ("Glisser le nom vers le haut ou le bas : tous les pas de la piste bougent ensemble, selon le mode Glisser "
                       "(Vél, Prob, Écart, Roll, Pitch). Maj : probabilité. Alt : écart.");
        if (boutonVerrou (zone, v).contains (p))
            return fr ("Verrouiller : la piste garde exactement ce qu'elle joue. Régénération, style, variations et fills ne la touchent plus.");
    }
    int v = -1, s = -1;
    if (caseSous (p, v, s) && processor.sons() == nullptr) // la Drum Machine a sa fiche
    {
        const auto& x = base (partieVue(), v, s);
        if (! x.on)
            return fr ("Clic : poser une note (vélocité et probabilité des voyants). Glisser de côté : remplir la ligne.");
        juce::String t = fr ("Vélocité ") + juce::String (x.vel) + fr (" · probabilité ") + juce::String (x.prob) + " %";
        if (processor.sons() != nullptr && x.prob < 100 && vueIci (v, s).tu)
            t << fr (" · ne sort pas dans cette mesure");
        if (x.ecart > 1)
            t << fr (" · écart ±") << juce::String (x.ecart);
        if (x.roll > 1)
            t << fr (" · roll ×") << juce::String (x.roll);
        static const char* CDS[] = { "1:2 (mesures impaires)", "2:2 (mesures paires)", "1:4", "2:4", "3:4", "4:4", "FILL (si fill)", "!FILL (sans fill)", "PRE (comme la condition d'avant)",
                                     "PHR (1re mesure de la phrase)", "APF (après un fill)", "ARC (1re mesure de l'arc ou impact du drop)" };
        if (x.cd >= 1 && x.cd <= 12)
            t << fr (" · condition ") << fr (CDS[x.cd - 1]);
        return t + fr ("\nGlisser ↕ : régler · clic : enlever · Ctrl : roll · Maj : probabilité · Alt : écart · Maj + Alt : condition · clic droit : effacer");
    }
    return {};
}

void Grille::mouseMove (const juce::MouseEvent& e)
{
    {
        bool surPoignee = false;
        const auto zone = getLocalBounds().reduced (1);
        for (int vv = 0; vv < nbV && ! surPoignee; ++vv)
            surPoignee = poignee (zone, vv).expanded (2, 0).contains (e.getPosition());
        setMouseCursor (surPoignee ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    }
    int v = -1, s = -1;
    if (! caseSous (e.getPosition(), v, s))
        v = s = -1;
    survolV = v;
    survolS = s;
}

void Grille::mouseExit (const juce::MouseEvent&)
{
    survolV = survolS = -1;
}

void Grille::mouseDown (const juce::MouseEvent& e)
{
    if (auto* parent = getParentComponent())
        parent->grabKeyboardFocus();
    geste = Geste::aucun;
    const auto zone = getLocalBounds().reduced (1);
    if (! e.mods.isPopupMenu())
        for (int v = 0; v < nbV; ++v)
            if (poignee (zone, v).expanded (2, 0).contains (e.getPosition()))
            {
                pisteRole = v; // 25/12 : glisser la piste sur un autre role
                cibleRole = roleV[v];
                sourisRoleY = e.y;
                repaint();
                return;
            }
    for (int k = 0; k < nbGroupes(); ++k)
    {
        if (k < 3 && enTeteGroupe (zone, k).contains (e.getPosition()))
        {
            menuStyleGroupe (k);
            return;
        }
        if (boutonSwingGroupe (zone, k).contains (e.getPosition()))
        {
            menuSwingGroupe (k);
            return;
        }
        if (boutonGroupe (zone, k, 0).contains (e.getPosition()))
        {
            if (surDeGroupe)
                surDeGroupe (k);
            return;
        }
        if (boutonGroupe (zone, k, 1).contains (e.getPosition()))
        {
            if (e.mods.isAltDown() || e.mods.isPopupMenu())
                processor.basculerSoloGroupe (k);
            else
                processor.basculerMuetGroupe (k);
            calculer();
            repaint();
            return;
        }
        if (boutonGroupe (zone, k, 2).contains (e.getPosition()))
        {
            processor.basculerSoloGroupe (k);
            calculer();
            repaint();
            return;
        }
    }
    for (int v = 0; v < nbV; ++v)
    {
        if (boutonSolo (zone, v).contains (e.getPosition()))
        {
            using C = PluginProcessor::ChampPiste;
            processor.reglerPiste (v, C::solo, processor.reglagePiste (v, C::solo) ? 0 : 1);
            calculer();
            repaint();
            return;
        }
        if (boutonMuet (zone, v).contains (e.getPosition()) && (e.mods.isAltDown() || e.mods.isPopupMenu()))
        {
            using C = PluginProcessor::ChampPiste; // Alt + clic (ou clic droit) : solo
            processor.reglerPiste (v, C::solo, processor.reglagePiste (v, C::solo) ? 0 : 1);
            calculer();
            repaint();
            return;
        }
        if (boutonMuet (zone, v).contains (e.getPosition()))
        {
            processor.basculerMuet (v);
            repaint();
            return;
        }
        if (pourLesSons != nullptr && ! boutonSolo (zone, v).contains (e.getPosition()) && ligne (zone, v).withWidth (largeurNoms).contains (e.getPosition()))
        {
            const auto ou = e.getPosition();
            repaint();
            if (boutonReglages (zone, v).contains (ou) || e.mods.isPopupMenu())
                pourLesSons->menu (v);
            else if (boutonChoix (zone, v).contains (ou))
                pourLesSons->choisir (v);
            else if (boutonDe (zone, v).contains (ou))
                pourLesSons->tirer (v);
            else if (boutonVerrou (zone, v).contains (ou))
                pourLesSons->basculerCadenas (v);
            else if (surPiste)
                surPiste (v);
            return;
        }
        if (boutonReglages (zone, v).contains (e.getPosition()))
        {
            menuPiste (v);
            return;
        }
        if (boutonChoix (zone, v).contains (e.getPosition()))
        {
            if (surChoix)
            {
                uint32_t m = 1u << v;
                juce::String t = processor.nomPiste (v);
                if (selection.active())
                {
                    uint32_t ms = 0;
                    for (int row = selection.vMin(); row <= selection.vMax(); ++row)
                        if (row >= 0 && row < nbV)
                            ms |= 1u << ordre[row];
                    if ((ms >> v) & 1u)
                    {
                        m = ms;
                        t = fr ("la sélection (") + juce::String (std::popcount (ms)) + fr (" pistes)");
                    }
                }
                surChoix (m, t);
            }
            return;
        }
        if (boutonDe (zone, v).contains (e.getPosition()))
        {
            processor.tirerPiste (v);
            calculer();
            repaint();
            return;
        }
        if (boutonVerrou (zone, v).contains (e.getPosition()))
        {
            processor.verrouiller (v, ! processor.verrouillee (v));
            calculer();
            repaint();
            return;
        }
    }

    pisteTiree = -1;
    pisteReglee = false;
    if (e.mods.isPopupMenu())
        for (int pv = 0; pv < nbV; ++pv)
            if (ligne (zone, pv).withWidth (largeurNoms - 142).contains (e.getPosition()))
            {
                // 25/12 : sur la ligne du groupe (sous le nom), le menu du groupe (renommer, couleur)
                const auto lp = ligne (zone, pv);
                if (lp.getHeight() >= 26 && e.x >= lp.getX() + xNom && e.y > lp.getCentreY() + 2)
                    menuGroupe (groupeV[pv]);
                else
                    menuSon (pv); // 24/12 (Zomban) : clic droit sur le nom = le son de la piste (donc sa note MIDI)
                return;
            }
    for (int pv = 0; pv < nbV; ++pv)
        if (ligne (zone, pv).withWidth (largeurNoms - 142).contains (e.getPosition()))
            pisteTiree = pv; // glisser le nom : de cote le clip de la piste, en hauteur tous ses pas
    if (pisteTiree >= 0)
    {
        if (surPiste)
            surPiste (pisteTiree);
        if (surDupliquer)
            selection = {}; // le clavier parle de cette piste
        calculer();
        partiePiste = partieVue();
        modePiste = e.mods.isShiftDown() ? ModeGlisser::prob : e.mods.isAltDown() ? ModeGlisser::ecart : mode;
        for (int s = 0; s < dds::maxPas; ++s)
            pisteDepart[s] = base (partiePiste, pisteTiree, s);
        return;
    }

    int v = -1, s = -1;
    if (mode == ModeGlisser::selection && ! modePitch)
    {
        // 0.16 : mode Sel. : on tire un rectangle sur plusieurs pistes ; clic hors des cases = plus de selection
        if (! caseSous (e.getPosition(), v, s))
        {
            selection = {};
            repaint();
            return;
        }
        // 0.22 : la selection compte en lignes (les pistes sont rangees par role)
        if (e.mods.isShiftDown() && selection.active())
        {
            selection.v1 = rangLigne[v];
            selection.s1 = s;
        }
        else
            selection = { rangLigne[v], s, rangLigne[v], s };
        selectionEnCours = true;
        repaint();
        return;
    }
    if (! caseSous (e.getPosition(), v, s) || processor.verrouillee (v))
        return; // piste verrouillee : on ne l'ecrit pas (ouvrir le cadenas d'abord)

    // on fige la mesure regardee : la grille ne saute plus pendant qu'on ecrit
    {
        const int mj = processor.mesureJouee.load();
        if (suivre && processor.hostPlaying.load() && mj >= 0)
            mesureAffichee = mj % 16; // garde la place dans l'arc
    }
    suivre = false;
    if (surEdition)
        surEdition();
    calculer();
    partieGeste = partieVue();
    gv = v;
    gs = s;
    bouge = false;
    const bool ctrl = e.mods.isCommandDown() || e.mods.isCtrlDown();
    modeGeste = ctrl && e.mods.isAltDown() ? ModeGlisser::pitch
                : modePitch                 ? (e.mods.isAltDown() ? ModeGlisser::glisse : ModeGlisser::pitch)
                : e.mods.isShiftDown()      ? ModeGlisser::prob
                : e.mods.isAltDown()        ? ModeGlisser::ecart
                                            : mode;
    const bool enHauteur = modeGeste == ModeGlisser::pitch || modeGeste == ModeGlisser::glisse;
    std::fill (std::begin (visite), std::end (visite), false);
    visite[s] = true;
    processor.debutGeste();

    auto nouvelle = [this] { return dds::note (memVel, static_cast<uint8_t> (memProb)); };
    const dds::Pas cur = pasTouche (partieGeste, v, s);
    if (outil != 0 && ! e.mods.isPopupMenu())
    {
        // 0.22 : crayon (B) = poser en glissant ; gomme (E) = effacer en glissant
        if (outil == 2)
            processor.ecrirePas (partieGeste, v, s, dds::Pas {});
        else if (! cur.on)
            processor.ecrirePas (partieGeste, v, s, nouvelle());
        ajout = outil == 1;
        geste = Geste::peindre;
        calculer();
        repaint();
        return;
    }
    if ((e.mods.isShiftDown() && e.mods.isAltDown()) || (mode == ModeGlisser::cond && ! modePitch && ! e.mods.isPopupMenu() && cur.on))
    {
        // Maj + Alt + clic : condition suivante (aucune, 1:2, 2:2, 1:4 ... 4:4, FILL, !FILL, PRE)
        if (cur.on)
        {
            dds::Pas x = cur;
            x.cd = static_cast<uint8_t> ((cur.cd + 1) % 13);
            processor.ecrirePas (partieGeste, v, s, x);
        }
        calculer();
        repaint();
        return;
    }
    if (e.mods.isPopupMenu())
    {
        processor.ecrirePas (partieGeste, v, s, dds::Pas {});
        ajout = false;
        geste = Geste::peindre; // glisser = effacer la ligne
    }
    else if (ctrl && ! enHauteur)
    {
        dds::Pas x = cur.on ? cur : nouvelle();
        x.roll = static_cast<uint8_t> (cur.on ? rolls[(rangRoll (cur.roll) + 1) % 6] : 2);
        x.span = 1;
        processor.ecrirePas (partieGeste, v, s, x);
    }
    else if (cur.on)
    {
        // les voyants reprennent la valeur du pas qu'on touche (comme le prototype)
        memVel = cur.vel;
        memProb = cur.prob;
        geste = Geste::ajuster;
        epingle = e.mods.isShiftDown();
        valeurDepart = modeGeste == ModeGlisser::prob    ? cur.prob
                       : modeGeste == ModeGlisser::pitch  ? cur.pt
                       : modeGeste == ModeGlisser::glisse ? cur.gl
                       : modeGeste == ModeGlisser::ecart ? cur.ecart
                       : modeGeste == ModeGlisser::roll ? rangRoll (cur.roll)
                                                        : cur.vel;
        yDepart = e.getPosition().y;
    }
    else
    {
        processor.ecrirePas (partieGeste, v, s, nouvelle());
        ajout = true;
        geste = Geste::peindre;
    }
    calculer();
    pasTouche (partieGeste, v, s); // un fill peut taire ce qu'on vient de poser : il quitte l'affichage
    repaint();
}

int Grille::roleSousY (juce::Rectangle<int> zone, int y) const
{
    // le role de la ligne la plus proche de y
    int meilleur = 1 << 30, ro = 0;
    for (int v = 0; v < nbV; ++v)
    {
        const auto l = ligne (zone, v);
        const int d = y < l.getY() ? l.getY() - y : (y > l.getBottom() ? y - l.getBottom() : 0);
        if (d < meilleur)
        {
            meilleur = d;
            ro = roleV[v];
        }
    }
    return ro;
}

void Grille::mouseDrag (const juce::MouseEvent& e)
{
    if (pisteRole >= 0)
    {
        sourisRoleY = e.y;
        cibleRole = roleSousY (getLocalBounds().reduced (1), e.y);
        repaint();
        return;
    }
    if (selectionEnCours)
    {
        // on suit la souris, meme entre deux cases : la case la plus proche
        const auto zone = getLocalBounds().reduced (1);
        const auto p = e.getPosition().toFloat();
        int bv = selection.v1, bs = selection.s1;
        float meilleur = 1.0e9f;
        for (int vv = 0; vv < nbV; ++vv)
            for (int ss = 0; ss < longueur (vv); ++ss)
            {
                const float d = rectCase (zone, vv, ss).getCentre().getDistanceSquaredFrom (p);
                if (d < meilleur)
                {
                    meilleur = d;
                    bv = rangLigne[vv];
                    bs = ss;
                }
            }
        selection.v1 = bv;
        selection.s1 = bs;
        repaint();
        return;
    }
    if (pisteTiree >= 0)
    {
        const int dy = -e.getDistanceFromDragStartY();
        if (! pisteReglee && std::abs (dy) < 4)
            return;
        if (processor.verrouillee (pisteTiree))
            return;
        // tous les pas qui jouent bougent ensemble, chacun depuis sa valeur de depart
        const int v = pisteTiree, n = longueur (v);
        dds::Pas pas[dds::maxPas];
        for (int s = 0; s < n; ++s)
        {
            auto x = pisteDepart[s];
            x.ajout = false;
            x.deplace = false;
            if (x.on)
                switch (modePiste)
                {
                    case ModeGlisser::prob: x.prob = static_cast<uint8_t> (juce::jlimit (5, 100, x.prob + dy / 2)); break;
                    case ModeGlisser::ecart: x.ecart = static_cast<uint8_t> (juce::jlimit (0, 48, x.ecart + dy / 3)); break;
                    case ModeGlisser::pitch: x.pt = static_cast<int8_t> (juce::jlimit (-12, 12, x.pt + dy / 5)); x.aPt = x.pt != 0; break;
                    case ModeGlisser::roll: x.roll = static_cast<uint8_t> (rolls[juce::jlimit (0, 5, rangRoll (x.roll) + dy / 14)]); x.span = 1; break;
                    case ModeGlisser::glisse:
                        if (x.roll >= 2)
                            x.gl = static_cast<int8_t> (juce::jlimit (-12, 12, x.gl + dy / 5));
                        break;
                    case ModeGlisser::cond: break; // les conditions ne se glissent pas
                    case ModeGlisser::vel:
                    default: x.vel = static_cast<uint8_t> (juce::jlimit (1, 127, x.vel + dy / 2)); break;
                }
            pas[s] = x;
        }
        processor.ecrirePartiePiste (partiePiste, v, pas, n, ! pisteReglee);
        pisteReglee = true;
        if (surEdition)
            surEdition();
        calculer();
        repaint();
        return;
    }
    if (geste == Geste::aucun)
        return;
    const auto zone = getLocalBounds().reduced (1);
    int s = -1;
    for (int ss = 0; ss < longueur (gv); ++ss)
    {
        const auto c = rectCase (zone, gv, ss).expanded (3.0f, 0.0f);
        if (e.position.x >= c.getX() && e.position.x < c.getRight())
            s = ss;
    }

    if (geste == Geste::ajuster)
    {
        const int dy = yDepart - e.getPosition().y;
        if (! bouge && s >= 0 && s != gs && std::abs (dy) < 6)
        {
            geste = Geste::peindre; // glisser de cote : remplir la ligne
            ajout = true;
        }
        else if (bouge || std::abs (dy) >= 3)
        {
            bouge = true;
            dds::Pas x = pasTouche (partieGeste, gv, gs);
            switch (modeGeste)
            {
                case ModeGlisser::prob:
                    x.prob = static_cast<uint8_t> (juce::jlimit (5, 100, (valeurDepart + dy / 2) / 5 * 5));
                    memProb = x.prob;
                    break;
                case ModeGlisser::ecart: x.ecart = static_cast<uint8_t> (juce::jlimit (0, 48, valeurDepart + dy / 3)); break;
                case ModeGlisser::pitch: // -12 a +12 demi-tons
                    x.pt = static_cast<int8_t> (juce::jlimit (-12, 12, valeurDepart + dy / 5));
                    x.aPt = x.pt != 0;
                    break;
                case ModeGlisser::glisse: // le roll monte ou descend
                    x.gl = static_cast<int8_t> (juce::jlimit (-12, 12, valeurDepart + dy / 5));
                    if (x.roll < 2)
                        x.roll = 3;
                    break;
                case ModeGlisser::roll:
                    x.roll = static_cast<uint8_t> (rolls[juce::jlimit (0, 5, valeurDepart + dy / 14)]);
                    break;
                case ModeGlisser::vel:
                default:
                    x.vel = static_cast<uint8_t> (juce::jlimit (1, 127, valeurDepart + dy / 2));
                    memVel = x.vel;
                    break;
            }
            x.on = true;
            processor.ecrirePas (partieGeste, gv, gs, x);
            calculer();
            repaint();
            return;
        }
    }
    if (geste == Geste::peindre && s >= 0 && ! visite[s])
    {
        visite[s] = true;
        const dds::Pas cur = pasTouche (partieGeste, gv, s);
        if (ajout && ! cur.on)
            processor.ecrirePas (partieGeste, gv, s, dds::note (memVel, static_cast<uint8_t> (memProb)));
        else if (! ajout && cur.on)
            processor.ecrirePas (partieGeste, gv, s, dds::Pas {});
        calculer();
        pasTouche (partieGeste, gv, s);
        repaint();
    }
}

void Grille::mouseUp (const juce::MouseEvent&)
{
    if (pisteRole >= 0)
    {
        // 25/12 : lachee sur un autre role, la piste le prend (la grille se range a nouveau)
        const int v = pisteRole;
        pisteRole = -1;
        if (cibleRole >= dds::roles::pouls && cibleRole != roleV[v])
        {
            processor.reglerRole (v, cibleRole);
            if (surEdition)
                surEdition();
        }
        repaint();
        return;
    }
    if (selectionEnCours)
    {
        selectionEnCours = false;
        if (surEpingler && selection.active() && selection.v0 == selection.v1 && selection.s0 == selection.s1)
            surEpingler (ordre[selection.v0], selection.s0);
        return;
    }
    if (geste == Geste::ajuster && ! bouge && (modeGeste == ModeGlisser::pitch || modeGeste == ModeGlisser::glisse))
    {
        dds::Pas x = pasTouche (partieGeste, gv, gs); // mode Pitch : un simple clic remet la hauteur a 0
        x.pt = 0;
        x.gl = 0;
        x.aPt = false;
        processor.ecrirePas (partieGeste, gv, gs, x);
        calculer();
        repaint();
    }
    else if (geste == Geste::ajuster && ! bouge && epingle && surEpingler)
        surEpingler (gv, gs); // Maj + clic sans glisser
    else if (geste == Geste::ajuster && ! bouge)
    {
        processor.ecrirePas (partieGeste, gv, gs, dds::Pas {}); // simple clic sur une note : on l'enleve
        calculer();
        repaint();
    }
    geste = Geste::aucun;
}

void Grille::copierSelection()
{
    if (! selection.active())
        return;
    calculer();
    const int partie = partieVue();
    pressePapier.clear();
    for (int row = selection.vMin(); row <= selection.vMax(); ++row)
        for (int s = selection.sMin(); s <= selection.sMax(); ++s)
            pressePapier.push_back ({ row - selection.vMin(), s - selection.sMin(), pasTouche (partie, ordre[row], s) });
    presseH = selection.vMax() - selection.vMin() + 1;
    presseW = selection.sMax() - selection.sMin() + 1;
}

void Grille::effacerSelection()
{
    if (! selection.active())
        return;
    std::vector<PluginProcessor::CasePas> cases;
    for (int row = selection.vMin(); row <= selection.vMax(); ++row)
    {
        const int v = ordre[row];
        for (int s = selection.sMin(); s <= std::min (selection.sMax(), longueur (v) - 1); ++s)
        {
            pasTouche (partieVue(), v, s);
            cases.push_back ({ v, s, dds::Pas {} });
        }
    }
    processor.ecrireCases (partieVue(), cases);
    calculer();
    repaint();
}

void Grille::collerA (int v0, int s0)
{
    if (pressePapier.empty() || v0 < 0)
        return;
    std::vector<PluginProcessor::CasePas> cases;
    for (const auto& c : pressePapier)
    {
        const int row = v0 + c.dv, s = s0 + c.ds; // v0 : ligne
        const int v = row < nbV ? ordre[row] : nbV;
        if (v < nbV && s < longueur (v))
        {
            auto x = c.x;
            x.ajout = false;
            x.deplace = false;
            cases.push_back ({ v, s, x });
        }
    }
    processor.ecrireCases (partieVue(), cases);
    // la selection devient le bloc colle (Ctrl+D enchaine)
    selection = { v0, s0, std::min (nbV - 1, v0 + presseH - 1), s0 + presseW - 1 };
    calculer();
    for (const auto& q : cases)
        pasTouche (partieVue(), q.v, q.s);
    repaint();
}

bool Grille::commandeClavier (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    const bool cmd = m.isCommandDown() || m.isCtrlDown();
    auto lettre = [code] (char c) { return code == c || code == c + ('a' - 'A'); };
    if (cmd && lettre ('A'))
    {
        selection = { 0, 0, nbV - 1, colonnes() - 1 };
        repaint();
        return true;
    }
    if (code == juce::KeyPress::escapeKey && selection.active())
    {
        selection = {};
        repaint();
        return true;
    }
    if (cmd && lettre ('V') && ! pressePapier.empty())
    {
        if (selection.active())
            collerA (selection.vMin(), selection.sMin());
        else if (survolV >= 0)
            collerA (survolV >= 0 ? rangLigne[survolV] : -1, survolS);
        return true;
    }
    if (cmd && lettre ('D') && ! selection.active() && surDupliquer && pisteChoisie >= 0 && pisteChoisie < nbV)
    {
        calculer();
        if (const int vers = pisteDuDessous (pisteChoisie); vers >= 0)
            surDupliquer (pisteChoisie, vers);
        calculer();
        repaint();
        return true;
    }
    if (! selection.active())
        return false;
    if (cmd && lettre ('C'))
    {
        copierSelection();
        return true;
    }
    if (cmd && lettre ('X'))
    {
        copierSelection();
        effacerSelection();
        return true;
    }
    if (cmd && lettre ('D'))
    {
        // dupliquer : le bloc se recopie juste a sa droite
        copierSelection();
        const int s0 = selection.sMax() + 1;
        if (s0 >= colonnes())
            return true;
        collerA (selection.vMin(), s0);
        return true;
    }
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
    {
        effacerSelection();
        return true;
    }
    return false;
}

void Grille::dessinerNote (juce::Graphics& g, juce::Rectangle<float> c, const dds::Pas& x, juce::Colour col, float alpha, bool trait) const
{
    const float Hc = c.getHeight() - 6.0f;
    const float hp = juce::jmax (3.0f, std::round (x.vel / 127.0f * Hc));
    auto barre = juce::Rectangle<float> (c.getX() + 3.0f, c.getBottom() - 3.0f - hp, c.getWidth() - 6.0f, hp);
    if (x.span > 1)
        barre.setRight (barre.getRight() + c.getWidth() + 4.0f);
    g.setColour (col.withMultipliedAlpha (alpha));
    if (x.roll > 1)
    {
        // roll : n barres separees par un vrai vide, assez hautes pour se voir meme sur un coup doux
        const int n = x.roll;
        const float gap = n > 4 ? 2.0f : 3.0f;
        const float h = juce::jmax (barre.getHeight(), juce::jmin (Hc, 10.0f));
        const float w = (barre.getWidth() - (n - 1) * gap) / n;
        for (int j = 0; j < n; ++j)
        {
            const float hj = h * (0.55f + 0.45f * (j + 1) / n); // crescendo, comme la lecture
            g.fillRoundedRectangle (barre.getX() + j * (w + gap), c.getBottom() - 3.0f - hj, w, hj, 1.5f);
        }
    }
    else
    {
        g.fillRoundedRectangle (barre, 2.0f);
        if (trait)
        {
            g.setColour (juce::Colours::white.withAlpha (0.55f * alpha));
            g.fillRoundedRectangle (barre.withHeight (2.0f), 1.0f);
        }
    }
}

juce::Colour Grille::couleurDe (int v) const
{
    if (processor.sons() == nullptr)
        return pal::couleurRole (roleV[v]);
    return droz::reperes::son (processor.kitPerso.groupes[juce::jlimit (0, droz::kit::maxGroupes - 1, groupeV[v])].couleur);
}

void Grille::suivreCalcul()
{
    const auto r = processor.reglages();
    const double evo = processor.apvts.getRawParameterValue ("evolution")->load() / 100.0;
    const int mjE = processor.mesureJouee.load();
    const int cycleE = (processor.sons() == nullptr && evo > 0.0 && processor.hostPlaying.load() && mjE >= 4) ? std::min (mjE / 4, dds::Evolution::maxCycles) : 0;
    if (aCalculer || versionVue != processor.versionEditionsUI() || versionKitVue != processor.versionKit.load() || std::memcmp (&r, &vu, sizeof (dds::Reglages)) != 0 || cycleE != cycleVu || evo != evoVue || (processor.sons() != nullptr && (versionEvoVue != processor.versionEvo.load() || suspendusVus != processor.suspendus.load())))
        calculer();
}

void Grille::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    suivreCalcul();
    const auto& r = vu;
    const auto cq = processor.calques();
    const bool joue = processor.hostPlaying.load();
    const int mj = processor.mesureJouee.load(), pj = processor.pasJoue.load();
    const int bar = (suivre && joue && mj >= 0) ? mj : mesureAffichee;
    const bool memeMesure = joue && mj >= 0 && (mj % 4) == (bar % 4);
    const auto& ed = processor.editions();
    const bool fillsOn = processor.apvts.getRawParameterValue ("fills")->load() > 0.5f && (processor.suspendus.load() & PluginProcessor::eFills) == 0;
    const dds::Motif *A = &a, *B = &b;
    if (cq.arc > 0)
        cacheArc.motifs (vu, &ed, dds::arcQ (cq, bar), a, b, A, B);
    const auto souris = getMouseXYRelative();
    suivreJouee (bar);

    const auto zone = area.toNearestInt();
    {
        // 25/12 (Zomban) : le role a gauche de ses pistes (nom en capitales et trait de sa couleur sur toute sa hauteur)
        static const char* nomsBandes[] = { "", "Pouls", "Back.", "Clave", "Rép.", "Acc.", "Libre" };
        int row = 0;
        while (row < nbV)
        {
            const int ro = juce::jlimit (1, 6, roleV[ordre[row]]);
            int fin = row;
            while (fin + 1 < nbV && roleV[ordre[fin + 1]] == roleV[ordre[row]])
                ++fin;
            const auto l0 = ligne (zone, ordre[row]), l1 = ligne (zone, ordre[fin]);
            const auto col = processor.sons() != nullptr ? colours::dim : pal::couleurRole (ro);
            if (pisteRole >= 0 && ro == cibleRole)
            {
                // le role vise par le glisser : sa bande s'allume
                g.setColour (col.withAlpha (0.14f));
                g.fillRoundedRectangle (juce::Rectangle<int> (l0.getX() + 2, l0.getY() + 1, largeurNoms - 4, l1.getBottom() - l0.getY() - 2).toFloat(), 4.0f);
            }
            if (processor.sons() != nullptr)
            {
                // 28/12 : l'icone du role au bord de son trait, sur sa premiere piste
                g.setColour (colours::dim);
                g.fillRoundedRectangle ((float) l0.getX() + 6, (float) l0.getY() + 3, 3.0f, (float) (l1.getBottom() - l0.getY() - 6), 1.5f);
                const float t = juce::jmin (19.0f, (float) l0.getHeight() - 4.0f);
                droz::reperes::dessinerRole (g, juce::Rectangle<float> (t, t).withCentre ({ (float) l0.getX() + 27.0f, (float) l0.getCentreY() }), ro, colours::text);
                row = fin + 1;
                continue;
            }
            g.setColour (col);
            g.fillRoundedRectangle ((float) l0.getX() + 6, (float) l0.getY() + 3, 3.0f, (float) (l1.getBottom() - l0.getY() - 6), 1.5f);
            g.setFont (droz::ui::caps (8.5f));
            g.drawFittedText (droz::ui::upper (fr (nomsBandes[ro])), l0.getX() + 13, l0.getY(), 32, l0.getHeight(), juce::Justification::centredLeft, 1, 0.75f);
            row = fin + 1;
        }
    }

    for (int v = 0; v < nbV; ++v)
    {
        const auto l = ligne (zone, v);
        const bool horsBuild = processor.horsBuild (v); // elle entrera plus tard
        const bool coupee = processor.piste_muette (v), muet = coupee || horsBuild;
        const bool verrou = pourLesSons != nullptr ? pourLesSons->cadenas (v) : ed.verrou[v];
        const auto couleur = couleurDe (v);
        if (v == pisteChoisie)
        {
            g.setColour (couleur.withAlpha (0.16f));
            g.fillRoundedRectangle (l.withTrimmedLeft (44).withWidth (largeurNoms - 48).toFloat().reduced (0.0f, 1.0f), 4.0f);
        }

        // en-tete : nom (le role et son trait sont a gauche), M, S, cadenas
        g.setColour (muet ? colours::dim : colours::text);
        g.setFont (droz::ui::body (13.0f));
        {
            // 24/12 : un nom long se serre (puis se coupe) avant l'engrenage, au lieu de passer dessous
            const int x0 = l.getX() + xNom, x1 = boutonReglages (zone, v).getX() - 4;
            {
                // 25/12 : la poignee (2 x 3 points) pour glisser la piste sur un autre role
                const auto pg = poignee (zone, v).toFloat();
                const bool sur = pg.contains (souris.toFloat()) || pisteRole == v;
                g.setColour (sur ? colours::text : colours::line.brighter (0.25f));
                for (int i = 0; i < 2; ++i)
                    for (int j = 0; j < 3; ++j)
                        g.fillEllipse (pg.getCentreX() - 3.5f + i * 5.0f, pg.getCentreY() - 6.0f + j * 5.0f, 2.2f, 2.2f);
                g.setColour (muet ? colours::dim : colours::text);
            }
            // 25/12 (Zomban) : sous le nom, le groupe ou va son son (petites capitales, couleur du groupe) ; ligne basse : un point de couleur ;
            // clic droit sur le nom : son, groupe (nom, couleur)
            const int gr = juce::jlimit (0, droz::kit::maxGroupes - 1, groupeV[v]);
            const int teinte = processor.kitPerso.groupes[gr].couleur;
            const auto cr = (processor.sons() != nullptr ? droz::reperes::son (teinte) : colours::track (teinte)).withMultipliedAlpha (muet ? 0.45f : 1.0f);
            if (l.getHeight() >= 26)
            {
                const int hn = 15, y0 = l.getCentreY() - (hn + 10) / 2;
                g.drawFittedText (processor.nomPiste (v), x0, y0, juce::jmax (10, x1 - x0), hn, juce::Justification::centredLeft, 1, 0.8f);
                g.setColour (cr);
                g.setFont (droz::ui::caps (7.5f));
                g.drawText (sousNom ? droz::ui::upper (sousNom (v)) : fr ("→ ") + droz::ui::upper (processor.nomGroupe (gr)), x0, y0 + hn, juce::jmax (10, x1 - x0), 10, juce::Justification::centredLeft, true);
            }
            else
            {
                g.setColour (cr);
                g.fillEllipse ((float) x0, (float) l.getCentreY() - 3.0f, 6.0f, 6.0f);
                g.setColour (muet ? colours::dim : colours::text);
                g.drawFittedText (processor.nomPiste (v), x0 + 10, l.getY(), juce::jmax (10, x1 - x0 - 10), l.getHeight(), juce::Justification::centredLeft, 1, 0.8f);
            }
        }
        const auto bm = boutonMuet (zone, v).toFloat(), bv = boutonVerrou (zone, v).toFloat();
        const bool solo = processor.reglagePiste (v, PluginProcessor::ChampPiste::solo) != 0;
        fondBouton (g, bm, coupee, bm.contains (souris.toFloat()));
        if (horsBuild && ! coupee)
        {
            g.setColour (colours::text.withAlpha (0.16f));
            g.fillRoundedRectangle (bm, 3.0f);
        }
        g.setColour (muet ? juce::Colours::white : colours::dim);
        g.setFont (droz::ui::caps (10.5f));
        g.drawText (horsBuild && ! coupee ? "B" : "M", bm, juce::Justification::centred);
        {
            const auto bs = boutonSolo (zone, v).toFloat();
            fondBouton (g, bs, solo, bs.contains (souris.toFloat()));
            g.setColour (solo ? colours::accent : colours::dim);
            g.drawText ("S", bs, juce::Justification::centred);
        }
        fondBouton (g, bv, verrou, bv.contains (souris.toFloat()));
        {
            // engrenage, avec la longueur quand elle differe de la mesure
            const auto br = boutonReglages (zone, v).toFloat();
            const bool poly = pourLesSons == nullptr && processor.longueurPiste (v) != 0;
            fondBouton (g, br, poly, br.contains (souris.toFloat()));
            if (pourLesSons == nullptr && dds::evolue (processor.editions(), v))
            {
                g.setColour (pal::evolution); // la piste evolue a chaque cycle
                g.fillEllipse (br.getRight() - 7.0f, br.getY() + 3.0f, 4.5f, 4.5f);
            }
            if (poly)
            {
                g.setColour (juce::Colours::white);
                g.setFont (droz::ui::caps (9.0f));
                g.drawText (juce::String (processor.longueurPiste (v)), br, juce::Justification::centred);
            }
            else
            {
                juce::Path p;
                for (int i = 0; i < 8; ++i)
                {
                    p.addRectangle (-1.2f, -5.5f, 2.4f, 2.6f);
                    p.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::twoPi / 8.0f));
                }
                p.addEllipse (-3.8f, -3.8f, 7.6f, 7.6f);
                g.setColour (colours::dim);
                g.fillPath (p, juce::AffineTransform::translation (br.getCentre()));
                g.setColour (colours::panel);
                g.fillEllipse (br.getCentreX() - 1.6f, br.getCentreY() - 1.6f, 3.2f, 3.2f);
            }
        }
        if (! verrou)
        {
            const auto bd = boutonDe (zone, v).toFloat();
            if (bd.contains (souris.toFloat()))
                fondBouton (g, bd, false, true);
            droz::ui::dessinerDe (g, bd.withSizeKeepingCentre (12.0f, 12.0f), colours::dim); // 24/12 : le de commun
        }
        {
            // 0.24 : bibliotheque (trois cartes empilees), a cote du de
            const auto bc = boutonChoix (zone, v).toFloat();
            if (bc.contains (souris.toFloat()))
                fondBouton (g, bc, false, true);
            dessinerIconeBiblio (g, bc.withSizeKeepingCentre (12.0f, 12.0f), colours::dim);
        }
        dessinerCadenas (g, bv.withSizeKeepingCentre (12.0f, 12.0f), verrou, verrou ? juce::Colours::white : colours::dim);

        const float alphaLigne = muet ? 0.35f : 1.0f;
        const int N = r.pas, bt = dds::pasParTemps (N), lenP = longueur (v), cols = colonnes();
        for (int s = 0; s < cols; ++s)
        {
            const auto c = rectCase (zone, v, s);
            if (s >= lenP)
            {
                // au-dela de la longueur de la piste : rien (la piste reboucle plus tot)
                g.setColour (pal::cell.withAlpha (0.35f));
                g.fillRoundedRectangle (c, 4.0f);
                continue;
            }
            g.setColour (s >= N ? pal::cellQ.brighter (0.06f) : ((s / bt) % 2 == 1 ? pal::cellQ : pal::cell));
            g.fillRoundedRectangle (c, 4.0f);
            const bool survole = v == survolV && s == survolS && ! verrou;
            g.setColour (survole ? pal::survol : (s >= N ? pal::bouton : pal::cellLine));
            g.drawRoundedRectangle (c.reduced (0.5f), 4.0f, 1.0f);

            const bool aMesure = lenP == N;
            const auto vue = vueDe (v, s, bar, *A, *B, cq, fillsOn);
            const auto& b0 = vue.dessous;
            const auto& cs = vue.x;
            const bool calque = vue.calque;
            const float alphaPiste = alphaLigne * (vue.tu ? 0.3f : 1.0f);
            const auto colCalque = vue.couleur;
            const bool tete = aMesure ? (memeMesure && s == pj)
                                      : (joue && mj >= 0 && pj >= 0 && s == static_cast<int> ((static_cast<int64_t> (mj) * N + pj) % lenP));

            if (! calque)
            {
                if (b0.on)
                {
                    auto col = couleur;
                    if (tete)
                        col = col.brighter (0.35f);
                    dessinerNote (g, c, b0, col, alphaPiste * (0.25f + 0.75f * b0.prob / 100.0f), true);
                }
            }
            else if (cs.x.on)
            {
                // note du calque : cadre pointille de la couleur du calque, la note de base s'efface
                if (b0.on)
                    dessinerNote (g, c, b0, couleur, alphaPiste * 0.12f, false);
                const float Hc = c.getHeight() - 6.0f;
                const float hp = juce::jmax (3.0f, std::round (cs.x.vel / 127.0f * Hc));
                const juce::Rectangle<float> o (c.getX() + 3.0f, c.getBottom() - 3.0f - hp, c.getWidth() - 6.0f, hp);
                g.setColour (colCalque.withAlpha (0.3f * alphaPiste));
                g.fillRoundedRectangle (o, 2.0f);
                if (cs.x.roll > 1)
                {
                    const int n = cs.x.roll;
                    const float w = (o.getWidth() - 2.0f - (n - 1) * 2.0f) / n;
                    g.setColour (colCalque.withAlpha (0.6f * alphaPiste));
                    for (int j = 0; j < n; ++j)
                        g.fillRect (o.getX() + 1.0f + j * (w + 2.0f), o.getY() + 1.0f, w, o.getHeight() - 2.0f);
                }
                juce::Path p;
                p.addRoundedRectangle (o.reduced (0.5f), 2.0f);
                juce::Path pointilles;
                const float tirets[] = { 2.0f, 2.0f };
                juce::PathStrokeType (1.0f).createDashedStroke (pointilles, p, tirets, 2);
                g.setColour (colCalque.withMultipliedAlpha (alphaPiste));
                g.fillPath (pointilles);
            }
            else if (b0.on)
            {
                // note coupee par un calque : la note s'efface, un pointille la barre
                dessinerNote (g, c, b0, couleur, alphaPiste * 0.18f, false);
                g.setColour (colCalque);
                const float y = c.getCentreY();
                for (float x = c.getX() + 5.0f; x < c.getRight() - 5.0f; x += 4.0f)
                    g.drawLine (x, y, juce::jmin (x + 2.0f, c.getRight() - 5.0f), y, 1.0f);
            }

            // ecart de velocite : moustache fine autour du haut de la note
            const auto& xe = calque && cs.x.on ? cs.x : b0;
            if (xe.on && xe.ecart > 1 && (calque ? cs.x.on : true))
            {
                const float Hc = c.getHeight() - 6.0f;
                const float hp = juce::jmax (3.0f, std::round (xe.vel / 127.0f * Hc));
                const float sp = std::round (xe.ecart / 127.0f * Hc);
                if (sp > 1.0f)
                {
                    const float lo = juce::jmax (0.0f, hp - sp), hi = juce::jmin (Hc, hp + sp);
                    const float cx = c.getCentreX(), yb = c.getBottom() - 3.0f;
                    g.setColour (colours::text.withMultipliedAlpha (alphaPiste));
                    g.drawLine (cx - 4.5f, yb - hi, cx + 4.5f, yb - hi, 1.0f);
                    g.drawLine (cx - 4.5f, yb - lo, cx + 4.5f, yb - lo, 1.0f);
                    g.drawLine (cx, yb - hi, cx, yb - lo, 1.0f);
                }
            }

            // hauteur : etiquette "+3" (pas) et fleche du roll qui glisse, menthe ou couleur du calque
            const auto& xp = calque ? cs.x : b0;
            if (xp.on && (xp.pt != 0 || xp.gl != 0) && c.getWidth() > 14.0f)
            {
                juce::String t;
                if (xp.pt != 0)
                    t << (xp.pt > 0 ? "+" : "") << (int) xp.pt;
                if (xp.gl != 0)
                    t << juce::String::fromUTF8 (xp.gl > 0 ? "\xe2\x86\x97" : "\xe2\x86\x98") << std::abs ((int) xp.gl);
                g.setFont (droz::ui::caps (9.0f));
                const float w = juce::jmin (c.getWidth() - 2.0f, (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t) + 4.0f);
                const juce::Rectangle<float> et (c.getX() + 1.0f, c.getY() + 1.0f, w, 11.0f);
                g.setColour (juce::Colour (0xe60e0f11).withMultipliedAlpha (alphaPiste));
                g.fillRoundedRectangle (et, 2.0f);
                g.setColour ((calque ? colCalque : pal::pitch).withMultipliedAlpha (alphaPiste));
                g.drawText (t, et, juce::Justification::centred, false);
            }

            // condition (1:2, FILL, PRE...) : petite etiquette en haut a droite, comme le prototype
            if (xp.on && xp.cd >= 1 && xp.cd <= 12 && c.getWidth() > 14.0f)
            {
                static const char* CDS[] = { "1:2", "2:2", "1:4", "2:4", "3:4", "4:4", "FILL", "!FILL", "PRE", "PHR", "APF", "ARC" };
                const juce::String t (CDS[xp.cd - 1]);
                g.setFont (droz::ui::caps (9.0f));
                const float w = juce::jmin (c.getWidth() - 2.0f, (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t) + 5.0f);
                const juce::Rectangle<float> et (c.getRight() - 1.0f - w, c.getY() + 1.0f, w, 12.0f);
                g.setColour (juce::Colour (0xf00e0f11).withMultipliedAlpha (alphaPiste));
                g.fillRoundedRectangle (et, 2.0f);
                g.setColour (juce::Colours::white.withMultipliedAlpha (alphaPiste));
                g.drawText (t, et, juce::Justification::centred, false);
            }

            if (tete)
            {
                g.setColour (colours::accent.withAlpha (0.25f));
                g.drawRoundedRectangle (c.expanded (1.5f), 5.0f, 3.0f);
                g.setColour (colours::accent);
                g.drawRoundedRectangle (c.reduced (0.5f), 4.0f, 1.0f);
            }
        }
    }
    if (selection.active() && selection.vMax() >= nbV)
        selection = {};
    if (selection.active())
    {
        // 0.16 : la selection multipiste (mode Sel.)
        auto r1 = rectCase (zone, ordre[selection.vMin()], selection.sMin());
        auto r2 = rectCase (zone, ordre[selection.vMax()], selection.sMax());
        const auto sel = r1.getUnion (r2).expanded (2.0f);
        g.setColour (colours::accent.withAlpha (0.10f));
        g.fillRoundedRectangle (sel, 3.0f);
        g.setColour (colours::accent);
        g.drawRoundedRectangle (sel, 3.0f, 1.4f);
    }
    if (pisteRole >= 0)
    {
        // 25/12 : la piste glissee suit la souris, dans la couleur du role vise
        const auto l = ligne (zone, pisteRole);
        const auto r = juce::Rectangle<float> ((float) l.getX() + 40.0f, (float) sourisRoleY - 12.0f, (float) largeurNoms - 210.0f, 24.0f);
        g.setColour (colours::panel.withAlpha (0.95f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (processor.sons() != nullptr ? colours::text : pal::couleurRole (juce::jlimit (1, 6, cibleRole)));
        g.drawRoundedRectangle (r, 4.0f, 1.5f);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (processor.nomPiste (pisteRole), r.reduced (8.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }
}

//==============================================================================
static juce::String valeurDe (const juce::AudioProcessorValueTreeState& p, const char* id) { return juce::String (juce::roundToInt (p.getRawParameterValue (id)->load())); }

void BarreEffets::maj()
{
    using P = PluginProcessor;
    const uint32_t sans = processor.suspendus.load(), la = processor.effetsActifs() | (grille.tirageUtile() ? P::eTirage : 0u);
    std::vector<Puce> l;
    l.push_back ({ P::telQuel, "Tel quel", colours::accent, {} });
    const auto macros = processor.macrosPoussees (false);
    const auto build = processor.texteBuild();
    int nbCourbes = 0;
    for (int i = 0; i < processor.editions().courbes.nb; ++i)
        nbCourbes += processor.editions().courbes.c[i].on != 0 ? 1 : 0;
    const Puce defs[] = { { P::eBuild, build, colours::text, {} },
                          { P::eMacros, fr ("Macros : ") + macros, colours::text, {} },
                          { P::eVariations, "Variations", colours::variation, {} },
                          { P::eFills, "Fills", colours::fill, {} },
                          { P::eArc, "Arc", colours::evolution, {} },
                          { P::eEvolution, fr ("Évolution ") + valeurDe (processor.apvts, "evolution"), colours::evolution, {} },
                          { P::eCourbes, juce::String (nbCourbes) + (nbCourbes > 1 ? " courbes" : " courbe"), colours::hauteur, {} },
                          { P::ePads, fr ("Densité hats et percus"), colours::accent, {} },
                          { P::eLiens, fr ("Liens entre rôles"), colours::variation, {} },
                          { P::eTirage, fr ("Probabilités"), colours::dim, {} } };
    for (const auto& d : defs)
        if ((la & d.effet) != 0)
            l.push_back (d);
    juce::String cle (sans);
    for (const auto& q : l)
        cle << "|" << q.texte;
    if (cle == vu)
        return;
    vu = cle;
    // Chacune a sa largeur ; s'il manque de la place, les macros se serrent d'abord
    const auto police = droz::ui::body (12.0f);
    constexpr int e = 6, apres = 14;
    int total = apres;
    std::vector<int> w;
    for (const auto& q : l)
    {
        w.push_back (juce::GlyphArrangement::getStringWidthInt (police, q.texte) + (q.effet == P::telQuel ? 24 : 30));
        total += w.back() + e;
    }
    for (size_t i = 0; i < l.size(); ++i)
        if (l[i].effet == P::eMacros && total > getWidth())
            w[i] = juce::jmax (90, w[i] - (total - getWidth()));
    int x = 0;
    for (size_t i = 0; i < l.size(); ++i)
    {
        l[i].r = { x, 0, juce::jmin (w[i], juce::jmax (0, getWidth() - x)), getHeight() };
        x += w[i] + e + (i == 0 ? apres : 0);
    }
    puces = std::move (l);
    repaint();
}

int BarreEffets::sous (juce::Point<int> p) const
{
    for (size_t i = 0; i < puces.size(); ++i)
        if (puces[i].r.contains (p))
            return (int) i;
    return -1;
}

void BarreEffets::paint (juce::Graphics& g)
{
    const uint32_t sans = processor.suspendus.load();
    const int sur = isMouseOver() ? sous (getMouseXYRelative()) : -1;
    g.setFont (droz::ui::body (12.0f));
    for (size_t i = 0; i < puces.size(); ++i)
    {
        const auto& q = puces[i];
        const auto r = q.r.toFloat().reduced (0.5f);
        if (q.effet == PluginProcessor::telQuel)
        {
            const bool oui = sans == PluginProcessor::telQuel;
            g.setColour (oui ? q.couleur : colours::background);
            g.fillRoundedRectangle (r, metrics::corner);
            g.setColour (oui ? q.couleur : (int) i == sur ? colours::text : colours::line);
            g.drawRoundedRectangle (r, metrics::corner, 1.0f);
            g.setColour (oui ? colours::surAccent : colours::text);
            g.drawText (q.texte, q.r, juce::Justification::centred, false);
            if (puces.size() > 1)
            {
                g.setColour (colours::line);
                g.fillRect ((float) q.r.getRight() + 9.5f, 4.0f, 1.0f, (float) getHeight() - 8.0f);
            }
            continue;
        }
        const bool coupe = (sans & q.effet) != 0; // grise, jamais barre
        g.setColour (coupe ? colours::background : q.couleur.withAlpha ((int) i == sur ? 0.26f : 0.14f));
        g.fillRoundedRectangle (r, metrics::corner);
        g.setColour ((int) i == sur ? q.couleur : coupe ? colours::line : q.couleur.withAlpha (0.5f));
        g.drawRoundedRectangle (r, metrics::corner, 1.0f);
        g.setColour (coupe ? colours::line.brighter (0.2f) : q.couleur);
        g.fillEllipse (r.getX() + 8.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f);
        g.setColour (coupe ? colours::dim.withAlpha (0.6f) : colours::text);
        g.drawText (q.texte, q.r.withTrimmedLeft (20).withTrimmedRight (6), juce::Justification::centredLeft, true);
    }
    if (puces.size() == 1)
    {
        g.setColour (colours::dim);
        g.drawText (fr ("Rien ne change le pattern en ce moment."), puces[0].r.getRight() + 12, 0, 400, getHeight(), juce::Justification::centredLeft, false);
    }
}

void BarreEffets::mouseDown (const juce::MouseEvent& e)
{
    const int i = sous (e.getPosition());
    if (i < 0)
        return;
    const uint32_t q = puces[(size_t) i].effet, sans = processor.suspendus.load();
    if (q != PluginProcessor::telQuel)
        processor.suspendus = sans ^ q;
    else if (sans == q)
        processor.suspendus = avant;
    else
    {
        avant = sans;
        processor.suspendus = q;
    }
    maj();
    grille.repaint();
}

juce::String BarreEffets::getTooltip()
{
    const int i = sous (getMouseXYRelative());
    if (i < 0)
        return {};
    if (i == 0)
        return fr ("La grille seule, sans rien de ce qui la modifie. Un second appui rend tout. Aucun réglage ne bouge.");
    const auto& q = puces[(size_t) i];
    return q.texte + fr ((processor.suspendus.load() & q.effet) != 0 ? "\nSuspendu. Un clic le rend." : "\nAgit en ce moment. Un clic le suspend, sans toucher à son réglage.");
}

//==============================================================================
FicheCase::FicheCase (PluginProcessor& p, Grille& g) : processor (p), grille (g)
{
    static constexpr int bornes[5][3] = { { 1, 127, 100 }, { 0, 100, 100 }, { 0, 60, 4 }, { 0, 5, 0 }, { -24, 24, 0 } };
    static constexpr const char* aides[] = { "Vélocité du coup.", "Chance que le coup sorte, à chaque passage.", "Écart de vélocité, au hasard, d'un passage à l'autre.", "Coups dans ce pas.", "Hauteur du coup, en demi-tons." };
    const juce::Colour teintes[] = { colours::accent, colours::dim.brighter (0.4f), colours::text, colours::evolution, colours::hauteur };
    for (size_t i = 0; i < reglages.size(); ++i)
    {
        auto& c = reglages[i];
        c.couleur = teintes[i];
        c.setRange (bornes[i][0], bornes[i][1], 1.0);
        c.setDoubleClickReturnValue (true, bornes[i][2]);
        c.setTooltip (fr (aides[i]));
        c.onDragStart = [this] { processor.debutGeste(); };
        c.onValueChange = [this] { ecrire(); };
        addChildComponent (c);
    }
    fermerB.setButtonText (fr ("×"));
    fermerB.onClick = [this] { fermer(); };
    effacerB.onClick = [this] {
        processor.debutGeste();
        processor.ecrirePas (f.partie, f.v, f.s, f.pas.on ? dds::Pas {} : dds::note (100));
        grille.repaint();
        relire();
    };
    libreB.setButtonText ("Laisser libre");
    libreB.setTooltip (fr ("Oublie ce qui est dessiné ici : la case revient au pattern du générateur."));
    libreB.onClick = [this] {
        processor.debutGeste();
        processor.oublierPas (f.partie, f.v, f.s);
        grille.repaint();
        relire();
    };
    for (auto* b : { &fermerB, &effacerB, &libreB })
        addChildComponent (*b);
    setInterceptsMouseClicks (false, false);
}

void FicheCase::epingler (int v, int s)
{
    fixe = true;
    setInterceptsMouseClicks (true, true);
    montrer (v, s);
    toFront (false);
}

void FicheCase::fermer()
{
    fixe = false;
    setInterceptsMouseClicks (false, false);
    setVisible (false);
    attente = 0;
    vS = sS = -1;
}

void FicheCase::montrer (int v, int s)
{
    f.v = v;
    f.s = s;
    relire();
    setVisible (true);
}

void FicheCase::relire()
{
    f = grille.ficheDe (f.v, f.s);
    suspendusVus = processor.suspendus.load();
    versionVue = processor.versionEditionsUI();
    mesureVue = f.mesure;
    jeuVu = grille.empreinteJeu();
    const juce::ScopedValueSetter<bool> garde (pose, true);
    const int valeurs[] = { f.pas.vel, f.pas.prob, f.pas.ecart, rangRoll (f.pas.roll), f.pas.pt };
    for (size_t i = 0; i < reglages.size(); ++i)
    {
        if (! reglages[i].isMouseButtonDown())
            reglages[i].setValue (valeurs[i], juce::dontSendNotification);
        reglages[i].setVisible (fixe);
        reglages[i].setEnabled (f.pas.on && ! f.verrou);
    }
    effacerB.setButtonText (f.pas.on ? "Effacer" : "Poser un coup");
    effacerB.setEnabled (! f.verrou);
    libreB.setEnabled (f.dessinee && ! f.verrou);
    for (auto* b : { &fermerB, &effacerB, &libreB })
        b->setVisible (fixe);
    placer();
    repaint();
}

void FicheCase::placer()
{
    yInfluences = fixe ? 166 : f.pas.on ? 80 : 58;
    const int n = juce::jmax (1, (int) f.influences.size());
    const int h = yInfluences + n * 20 + (fixe ? 42 : 28), w = 320;
    const auto c = grille.zoneCase (f.v, f.s).translated (grille.getX(), grille.getY());
    auto* parent = getParentComponent();
    const int W = parent != nullptr ? parent->getWidth() : 1460, H = parent != nullptr ? parent->getHeight() - 30 : 900;
    const int x = c.getRight() + 14 + w < W ? c.getRight() + 14 : c.getX() - 14 - w;
    setBounds (x, juce::jlimit (50, juce::jmax (50, H - h), c.getCentreY() - 40), w, h);
}

void FicheCase::resized()
{
    for (size_t i = 0; i < reglages.size(); ++i)
        reglages[i].setBounds (92, 38 + (int) i * 23, getWidth() - 92 - 66, 20);
    fermerB.setBounds (getWidth() - 32, 7, 22, 22);
    effacerB.setBounds (12, getHeight() - 34, 142, metrics::row);
    libreB.setBounds (166, getHeight() - 34, 142, metrics::row);
}

void FicheCase::ecrire()
{
    if (pose || ! f.pas.on || f.verrou)
        return;
    auto x = f.pas;
    x.vel = (uint8_t) reglages[0].getValue();
    x.prob = (uint8_t) reglages[1].getValue();
    x.ecart = (uint8_t) reglages[2].getValue();
    x.roll = (uint8_t) rolls[juce::jlimit (0, 5, (int) reglages[3].getValue())];
    x.pt = (int8_t) reglages[4].getValue();
    x.aPt = x.aPt || x.pt != 0;
    x.ajout = x.deplace = false;
    processor.ecrirePas (f.partie, f.v, f.s, x);
    grille.repaint();
    if (! isMouseButtonDown (true))
        return relire();
    f.pas = x; // tant qu'on tire, la fiche reste sur sa mesure, meme si la lecture passe a la suivante
    f.dessinee = true;
    versionVue = processor.versionEditionsUI() - 1;
    repaint();
}

void FicheCase::tic()
{
    if (const auto* parent = getParentComponent(); parent == nullptr || ! parent->isVisible())
        return fixe || isVisible() ? fermer() : void();
    if (fixe)
    {
        if (f.v >= grille.nbV || f.s >= grille.longueur (f.v))
            return fermer();
        if (! isMouseButtonDown (true) && (suspendusVus != processor.suspendus.load() || versionVue != processor.versionEditionsUI() || mesureVue != grille.mesureVue() || jeuVu != grille.empreinteJeu()))
            relire();
        return;
    }
    int v = -1, s = -1;
    if (! grille.isMouseOver() || ! grille.caseSurvolee (v, s))
        v = s = -1;
    if (v != vS || s != sS)
    {
        vS = v;
        sS = s;
        attente = isVisible() ? 1 : 0; // une fiche deja ouverte suit vite
        if (v < 0)
            setVisible (false);
        return;
    }
    if (v < 0)
        return;
    if (++attente == 6)
        montrer (v, s);
    else if (attente > 6 && isVisible() && (suspendusVus != processor.suspendus.load() || versionVue != processor.versionEditionsUI() || mesureVue != grille.mesureVue() || jeuVu != grille.empreinteJeu()))
        relire();
}

void FicheCase::mouseDown (const juce::MouseEvent& e)
{
    for (size_t i = 0; i < f.influences.size(); ++i)
        if (f.influences[i].retirable && ! f.verrou && ligneInfluence ((int) i).removeFromRight (24).contains (e.getPosition()))
        {
            grille.retirer (f, f.influences[i]);
            relire();
            return;
        }
}

void FicheCase::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (colours::background);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (fixe ? colours::accent : colours::line.brighter (0.2f));
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setColour (grille.couleurDe (f.v));
    g.fillRoundedRectangle (12.0f, 12.0f, 3.0f, 14.0f, 1.5f);
    g.setColour (colours::text);
    g.setFont (droz::ui::body (13.5f));
    g.drawText (processor.nomPiste (f.v) + fr (" · pas ") + juce::String (f.s + 1), 22, 8, 170, 22, juce::Justification::centredLeft, true);
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (11.5f));
    const int marge = fixe ? 36 : 12;
    g.drawText ("mesure " + juce::String (f.mesure + 1) + (f.partie == 1 ? " (B)" : " (A)") + (f.dessinee ? fr (", dessiné") : juce::String()), 190, 8, getWidth() - 190 - marge, 22, juce::Justification::centredRight, true);
    static constexpr const char* noms[] = { "Vélocité", "Probabilité", "Écart", "Roll", "Hauteur" };
    const juce::String valeurs[] = { juce::String (f.pas.vel), juce::String (f.pas.prob) + " %", fr ("± ") + juce::String (f.pas.ecart), f.pas.roll > 1 ? fr ("× ") + juce::String (f.pas.roll) : juce::String ("non"),
                                     (f.pas.pt > 0 ? "+" : "") + juce::String (f.pas.pt) };
    if (fixe)
        for (int i = 0; i < 5; ++i)
        {
            g.setColour (f.pas.on ? colours::dim : colours::line);
            g.drawText (fr (noms[i]), 12, 38 + i * 23, 78, 20, juce::Justification::centredLeft);
            g.setColour (f.pas.on ? colours::text : colours::line);
            g.drawText (valeurs[i], getWidth() - 62, 38 + i * 23, 50, 20, juce::Justification::centredRight);
        }
    else if (f.pas.on)
    {
        // en deux rangees : ce qui compte toujours, puis le reste
        int x = 12, y = 32;
        for (int i = 0; i < 5; ++i)
        {
            if (i == 3)
            {
                x = 12;
                y += 18;
            }
            const int wn = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), fr (noms[i])) + 5, wv = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), valeurs[i]) + 12;
            g.setColour (colours::dim);
            g.drawText (fr (noms[i]), x, y, wn, 18, juce::Justification::centredLeft);
            g.setColour (colours::text);
            g.drawText (valeurs[i], x + wn, y, wv, 18, juce::Justification::centredLeft);
            x += wn + wv;
        }
    }
    else
    {
        g.setColour (colours::dim);
        g.drawText ("Pas de coup ici.", 12, 32, 200, 18, juce::Justification::centredLeft);
    }
    g.setColour (colours::line);
    g.fillRect (12, yInfluences - 6, getWidth() - 24, 1);
    if (f.influences.empty())
    {
        g.setColour (colours::dim);
        g.drawText (fr ("Rien ne change cette case."), ligneInfluence (0), juce::Justification::centredLeft);
    }
    const auto souris = getMouseXYRelative();
    for (size_t i = 0; i < f.influences.size(); ++i)
    {
        const auto& q = f.influences[i];
        auto l = ligneInfluence ((int) i);
        g.setColour (q.couleur);
        g.fillEllipse ((float) l.getX(), (float) l.getCentreY() - 3.0f, 6.0f, 6.0f);
        if (fixe && q.retirable && ! f.verrou)
        {
            const auto x = l.removeFromRight (24).toFloat().withSizeKeepingCentre (8.0f, 8.0f);
            g.setColour (x.expanded (8.0f, 6.0f).contains (souris.toFloat()) ? colours::text : colours::dim);
            g.drawLine ({ x.getTopLeft(), x.getBottomRight() }, 1.5f);
            g.drawLine ({ x.getTopRight(), x.getBottomLeft() }, 1.5f);
        }
        l.removeFromLeft (12);
        const int wd = juce::jmin (150, juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), q.detail) + 4);
        g.setColour (colours::dim);
        g.drawText (q.detail, l.removeFromRight (wd), juce::Justification::centredRight, true);
        g.setColour (colours::text);
        g.drawText (q.nom, l.withTrimmedRight (6), juce::Justification::centredLeft, true);
    }
    if (! fixe)
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.5f));
        g.drawText (fr ("Maj + clic sur un coup, ou Sél. puis clic : retoucher"), 12, getHeight() - 24, getWidth() - 24, 18, juce::Justification::centredLeft);
    }
}

//==============================================================================
void Voyants::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const auto moitie = [&] (int k) { return k == 0 ? r.withWidth (r.getWidth() * 0.45f) : r.withTrimmedLeft (r.getWidth() * 0.45f); };
    const auto souris = getMouseXYRelative().toFloat();
    for (int k = 0; k < 2; ++k)
    {
        const auto z = moitie (k);
        const bool actif = enCours == k || (isMouseOver() && z.contains (souris));
        g.setFont (droz::ui::caps (9.5f));
        g.setColour (actif ? colours::text : pal::sombre);
        const juce::String nom = k == 0 ? fr ("VÉL") : "PROB";
        const juce::String val = k == 0 ? juce::String (grille.memVel) : juce::String (grille.memProb) + " %";
        g.drawText (nom, z.withWidth (k == 0 ? 30.0f : 38.0f), juce::Justification::centredRight);
        g.setColour (actif ? colours::text : colours::dim);
        g.drawText (val, z.withTrimmedLeft (k == 0 ? 34.0f : 42.0f), juce::Justification::centredLeft);
    }
}

void Voyants::mouseDown (const juce::MouseEvent& e)
{
    enCours = cible (e.position);
    depart = enCours == 0 ? grille.memVel : grille.memProb;
}

void Voyants::mouseDrag (const juce::MouseEvent& e)
{
    const int d = -e.getDistanceFromDragStartY() / 2;
    if (enCours == 0)
        grille.memVel = juce::jlimit (1, 127, depart + d);
    else if (enCours == 1)
        grille.memProb = juce::jlimit (5, 100, (depart + d) / 5 * 5);
    repaint();
}

void Voyants::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (cible (e.position) == 0)
        grille.memVel = 100;
    else
        grille.memProb = 100;
    repaint();
}
void Voyants::mouseUp (const juce::MouseEvent&)
{
    enCours = -1;
    repaint();
}

void Voyants::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int d = w.deltaY > 0 ? 1 : -1;
    if (cible (e.position) == 0)
        grille.memVel = juce::jlimit (1, 127, grille.memVel + d);
    else
        grille.memProb = juce::jlimit (5, 100, grille.memProb + 5 * d);
    repaint();
}

//==============================================================================
int Echelle::valeur() const
{
    return static_cast<int> (processor.apvts.getRawParameterValue (parametre)->load());
}

juce::Rectangle<float> Echelle::caseN (int i) const
{
    const float gap = 4.0f, w = (getWidth() - 4 * gap) / 5.0f;
    const float h = enEscalier ? juce::jmin ((float) getHeight(), 16.0f + 4.0f * i) : (float) getHeight();
    return { i * (w + gap), getHeight() - h, w, h };
}

void Echelle::paint (juce::Graphics& g)
{
    const int val = valeur();
    for (int i = 0; i < 5; ++i)
    {
        const auto c = caseN (i);
        const bool cible = i + 1 == val;
        const bool sous = i + 1 < val;
        g.setColour (cible ? pal::evolution : (sous ? pal::melange (pal::evolution, enEscalier ? 0.30f : 0.40f, pal::marche) : pal::marche));
        g.fillRoundedRectangle (c, 2.0f);
        g.setColour (cible ? juce::Colour (0xff111111) : (sous ? colours::text.withAlpha (0.75f) : colours::dim));
        g.setFont (droz::ui::caps (9.5f));
        g.drawText (juce::String (i + 1), c.withHeight (juce::jmin (c.getHeight(), 18.0f)).translated (0.0f, enEscalier ? 0.0f : (c.getHeight() - 18.0f) / 2),
                    juce::Justification::centred);
        if (enEscalier && i + 1 == static_cast<int> (processor.apvts.getRawParameterValue ("intensite")->load()))
        {
            // liseré blanc : l'intensite qui joue (la visee, orange, s'applique a la Regeneration)
            g.setColour (colours::text);
            g.drawRoundedRectangle (c.reduced (0.5f), 2.0f, 1.3f);
        }
    }
}

void Echelle::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 5; ++i)
    {
        const auto c = caseN (i).withY (0.0f).withHeight ((float) getHeight()).expanded (2.0f, 0.0f);
        if (c.contains (e.position) && i + 1 != valeur())
        {
            regler (processor, parametre, (float) (i + 1));
            repaint();
        }
    }
}

//==============================================================================
void PadXY::paint (juce::Graphics& g)
{
    const auto z = zone();
    g.setColour (pal::cell);
    g.fillRoundedRectangle (z, 3.0f);
    g.setColour (pal::cellLine.brighter (0.15f));
    for (int k = 1; k < 4; ++k)
    {
        g.drawVerticalLine (juce::roundToInt (z.getX() + z.getWidth() * k / 4.0f), z.getY(), z.getBottom());
        g.drawHorizontalLine (juce::roundToInt (z.getY() + z.getHeight() * k / 4.0f), z.getX(), z.getRight());
    }
    g.setColour (colours::line);
    g.drawRoundedRectangle (z.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (10.5f));
    g.drawText (fr ("↑ ") + fr (ny), z.reduced (5.0f, 3.0f).removeFromTop (14.0f), juce::Justification::centredLeft);
    g.drawText (fr (nx) + fr (" →"), z.reduced (5.0f, 3.0f).removeFromBottom (14.0f), juce::Justification::centredLeft);

    const float vx = processor.apvts.getParameter (px)->getValue(), vyBrut = processor.apvts.getParameter (py)->getValue();
    const float vy = inverserY ? 1.0f - vyBrut : vyBrut;
    const auto point = [&z] (float x, float y) { return juce::Point<float> (z.getX() + 8.0f + x * (z.getWidth() - 16.0f), z.getBottom() - 8.0f - y * (z.getHeight() - 16.0f)); };
    const juce::Point<float> p = point (vx, vy);
    if (montrerArc)
    {
        const auto cq = processor.calques();
        if (cq.arc > 0)
        {
            juce::Path chemin;
            for (int b = 0; b < cq.arc; ++b)
            {
                const float q = static_cast<float> (dds::arcQ (cq, b));
                const auto pt = point (juce::jlimit (0.0f, 1.0f, vx + q), juce::jlimit (0.0f, 1.0f, vy + q));
                if (b == 0)
                    chemin.startNewSubPath (pt);
                else
                    chemin.lineTo (pt);
            }
            g.setColour (colours::accent.withAlpha (0.7f));
            g.strokePath (chemin, juce::PathStrokeType (1.5f));
            const int mj = processor.mesureJouee.load();
            if (processor.hostPlaying.load() && mj >= 0)
            {
                const float q = static_cast<float> (dds::arcQ (cq, mj));
                g.setColour (colours::text);
                g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (point (juce::jlimit (0.0f, 1.0f, vx + q), juce::jlimit (0.0f, 1.0f, vy + q))), 1.5f);
            }
        }
    }
    g.setColour (colours::accent.withAlpha (tire ? 0.35f : 0.2f));
    g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (p));
    g.setColour (colours::accent);
    g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (p));
}

void PadXY::regler (juce::Point<float> p)
{
    const auto z = zone();
    const float vx = juce::jlimit (0.0f, 1.0f, (p.x - z.getX() - 8.0f) / (z.getWidth() - 16.0f));
    const float vy = juce::jlimit (0.0f, 1.0f, (z.getBottom() - 8.0f - p.y) / (z.getHeight() - 16.0f));
    processor.apvts.getParameter (px)->setValueNotifyingHost (vx);
    processor.apvts.getParameter (py)->setValueNotifyingHost (inverserY ? 1.0f - vy : vy);
    repaint();
}

void PadXY::mouseDown (const juce::MouseEvent& e)
{
    tire = true;
    processor.apvts.getParameter (px)->beginChangeGesture();
    processor.apvts.getParameter (py)->beginChangeGesture();
    regler (e.position);
}

void PadXY::mouseDrag (const juce::MouseEvent& e) { regler (e.position); }

void PadXY::mouseUp (const juce::MouseEvent&)
{
    tire = false;
    processor.apvts.getParameter (px)->endChangeGesture();
    processor.apvts.getParameter (py)->endChangeGesture();
    repaint();
}

void PadXY::mouseDoubleClick (const juce::MouseEvent&)
{
    for (auto* id : { px, py })
    {
        auto* prm = processor.apvts.getParameter (id);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->getDefaultValue());
        prm->endChangeGesture();
    }
    repaint();
}

//==============================================================================
juce::Rectangle<float> PadsMemoire::boutonBanque (int k) const
{
    // k = nb : le bouton +. Les onglets se resserrent quand les banques s'ajoutent (jusqu'a Z).
    const int nb = processor.banquesVisibles.load(), n = nb + (nb < PluginProcessor::nbBanques ? 1 : 0);
    const float pasX = std::min (titre ? 30.0f : 35.0f, (getWidth() - (titre ? 96.0f : reserve)) / (float) n);
    return { getWidth() - (n - k) * pasX + 4.0f, 0.0f, pasX - 4.0f, titre ? 22.0f : 26.0f };
}

juce::Rectangle<float> PadsMemoire::pad (int i) const
{
    // 24/12 : 4 x 4 dans la fenetre de droite, 8 x 2 dans celle du bas (plus large que haute)
    const float gapp = 6.0f, haut = titre ? 32.0f : 36.0f;
    const int nc = getWidth() > 3 * getHeight() ? 8 : 4, nl = 16 / nc;
    const float w = (getWidth() - (nc - 1) * gapp) / nc, h = (getHeight() - haut - (nl - 1) * gapp) / nl;
    return { (i % nc) * (w + gapp), haut + (i / nc) * (h + gapp), w, h };
}

const droz::reperes::Miniature& PadsMemoire::vignette (int m)
{
    auto& v = vignettes[m];
    if (const auto& mem = processor.memoire (m); v.version != mem.version && mem.contenu != nullptr)
    {
        v.version = mem.version;
        v.dessin = processor.miniature (processor.phraseDe (*mem.contenu));
    }
    return v.dessin;
}

void PadsMemoire::paint (juce::Graphics& g)
{
    const int active = processor.memoireActive.load(), attente = processor.memoireEnAttente.load();
    const char lettre = static_cast<char> ('A' + banque);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    if (titre)
        g.drawText (fr ("MÉMOIRES"), 0, 0, 120, 22, juce::Justification::centredLeft);
    const int nbB = processor.banquesVisibles.load();
    for (int k = 0; k < nbB; ++k)
    {
        const auto r = boutonBanque (k);
        const bool pleine = ! processor.banqueVide (k);
        fondBouton (g, r, k == banque, false);
        g.setColour (k == banque ? juce::Colours::white : (pleine ? colours::text : colours::dim));
        g.setFont (droz::ui::caps (r.getWidth() < 18.0f ? 8.5f : 10.0f));
        g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> ('A' + k)), r, juce::Justification::centred);
    }
    if (nbB < PluginProcessor::nbBanques)
    {
        const auto r = boutonBanque (nbB);
        fondBouton (g, r, false, false);
        g.setColour (colours::dim);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText ("+", r, juce::Justification::centred);
    }

    for (int i = 0; i < 16; ++i)
    {
        const int m = banque * 16 + i;
        const auto c = pad (i);
        const auto& mem = processor.memoire (m);
        const auto col = mem.pleine ? pal::memoires[mem.couleur] : colours::line;
        g.setColour (mem.pleine ? pal::padPlein : pal::marche);
        g.fillRoundedRectangle (c, 3.0f);
        g.setColour (col);
        g.fillRoundedRectangle (c.withWidth (4.0f), 2.0f);
        if (m == active)
        {
            g.setColour (colours::accent);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        else if (m == attente)
        {
            const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
            g.setColour (clignote ? colours::accent : colours::dim);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        // 28/12, Drum Machine : fenetre du bas ouverte, les cases sont trop basses pour deux lignes normales
        const bool basse = processor.sons() != nullptr && c.getHeight() < 36.0f;
        const auto txt = c.withTrimmedLeft (10.0f).reduced (0.0f, basse ? 3.0f : 5.0f);
        const float hl = basse ? txt.getHeight() * 0.5f : 14.0f;
        if (processor.sons() != nullptr && mem.pleine)
        {
            // 28/12 : ce qu'il y a dedans se voit (le pattern en petit, et si le kit y est aussi)
            const auto ligne1 = txt.withHeight (hl).withTrimmedRight (6.0f);
            auto ic = ligne1.withTrimmedRight (18.0f);
            if (kitDe && kitDe (m))
                droz::reperes::dessinerRepere (g, ic.removeFromRight (12.0f).withSizeKeepingCentre (12.0f, 12.0f), droz::reperes::Repere::sons, colours::dim.brighter (0.4f));
            ic.removeFromRight (4.0f);
            if (macrosDe && macrosDe (m))
            {
                // un petit potard
                const auto q = ic.removeFromRight (12.0f).withSizeKeepingCentre (10.0f, 10.0f);
                ic.removeFromRight (4.0f);
                g.setColour (colours::dim.brighter (0.4f));
                g.drawEllipse (q, 1.4f);
                g.drawLine (q.getCentreX(), q.getCentreY(), q.getCentreX() + 2.6f, q.getY() + 1.6f, 1.4f);
            }
            droz::reperes::dessinerRepere (g, ic.removeFromRight (12.0f).withSizeKeepingCentre (12.0f, 12.0f), droz::reperes::Repere::pattern, colours::dim.brighter (0.4f));
            if (const auto zv = txt.withTrimmedTop (17.0f).withTrimmedBottom (15.0f).withTrimmedRight (8.0f); zv.getHeight() >= 12.0f)
                vignette (m).dessiner (g, zv.withHeight (juce::jmin (30.0f, zv.getHeight())), zv.getHeight() >= 20.0f);
        }
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (basse ? 9.0f : 10.5f));
        g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> (lettre)) + juce::String (i + 1), txt.withHeight (hl),
                    juce::Justification::centredLeft);
        g.setColour (mem.pleine ? colours::text.withAlpha (0.85f) : colours::dim);
        g.setFont (droz::ui::body (basse ? 10.0f : 11.0f));
        g.drawText (mem.pleine ? mem.nom : fr ("vide"), txt.withTop (txt.getBottom() - hl).withTrimmedRight (4.0f), juce::Justification::centredLeft, true);
        if (mem.pleine)
        {
            const auto p = pastille (i);
            g.setColour (col);
            const float arrondi = juce::jmin (5.0f, p.getWidth() * 0.3f);
            g.fillRoundedRectangle (p, arrondi);
            g.setColour (juce::Colours::white.withAlpha (0.13f));
            g.drawRoundedRectangle (p.expanded (0.5f), arrondi, 1.0f);
        }
    }
}

void PadsMemoire::renommer (int m)
{
    auto* fenetre = new juce::AlertWindow (fr ("Renommer la mémoire"), {}, juce::MessageBoxIconType::NoIcon, this);
    fenetre->addTextEditor ("nom", processor.memoire (m).nom);
    fenetre->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    fenetre->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PadsMemoire> moi (this);
    fenetre->enterModalState (true, juce::ModalCallbackFunction::create ([moi, fenetre, m] (int r) {
                                  if (moi != nullptr && r == 1)
                                  {
                                      moi->processor.renommerMemoire (m, fenetre->getTextEditorContents ("nom"));
                                      moi->repaint();
                                  }
                              }),
                              true);
}

void PadsMemoire::choisirCouleur (int m)
{
    juce::PopupMenu menu;
    for (int k = 0; k < PluginProcessor::nbCouleursMemoire; ++k)
    {
        juce::PopupMenu::Item it (fr (pal::nomsCouleurs[k]));
        it.itemID = k + 1;
        it.colour = pal::memoires[k];
        it.isTicked = processor.memoire (m).couleur == k;
        menu.addItem (it);
    }
    juce::Component::SafePointer<PadsMemoire> moi (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [moi, m] (int choix) {
        if (moi != nullptr && choix > 0)
        {
            moi->processor.colorerMemoire (m, choix - 1);
            moi->repaint();
        }
    });
}

void PadsMemoire::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int i = 0; i < 16; ++i)
        if (pad (i).contains (e.position) && processor.memoire (banque * 16 + i).pleine && ! pastille (i).expanded (processor.sons() != nullptr ? 3.0f : 0.0f).contains (e.position))
            renommer (banque * 16 + i);
}

void PadsMemoire::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    const int nbB = processor.banquesVisibles.load();
    if (nbB < PluginProcessor::nbBanques && boutonBanque (nbB).contains (e.position))
    {
        processor.ajouterBanque();
        banque = nbB;
        processor.banqueVue = banque;
        repaint();
        return;
    }
    for (int k = 0; k < nbB; ++k)
        if (boutonBanque (k).contains (e.position))
        {
            if (e.mods.isAltDown() || e.mods.isPopupMenu())
            {
                // Alt + clic : supprimer une banque vide (comme le prototype)
                if (processor.retirerBanque (k))
                    banque = std::min (banque, processor.banquesVisibles.load() - 1);
            }
            else
                banque = k;
            processor.banqueVue = banque; // les notes MIDI 36 a 51 rappellent la banque affichee
            repaint();
            return;
        }
    int i = -1;
    for (int k = 0; k < 16; ++k)
        if (pad (k).contains (e.position))
            i = k;
    if (i < 0)
        return;
    const int m = banque * 16 + i;
    const bool pleine = processor.memoire (m).pleine;
    if (e.getNumberOfClicks() > 1)
        return; // double-clic : renommer (mouseDoubleClick)
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu menu;
        menu.addItem (1, fr (pleine ? "Écraser avec le groove actuel" : "Ranger le groove actuel"));
        menu.addItem (2, fr ("Rappeler"), pleine);
        menu.addItem (3, fr ("Renommer…"), pleine);
        menu.addItem (4, fr ("Couleur…"), pleine);
        menu.addItem (5, fr ("Vider"), pleine);
        juce::Component::SafePointer<PadsMemoire> moi (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [moi, m] (int choix) {
            if (moi == nullptr)
                return;
            switch (choix)
            {
                case 1: moi->processor.rangerMemoire (m, moi->avecSons); break;
                case 2: moi->processor.rappelerMemoire (m); break;
                case 3: moi->renommer (m); break;
                case 4: moi->choisirCouleur (m); break;
                case 5: moi->processor.viderMemoire (m); break;
                default: break;
            }
            moi->repaint();
        });
        return;
    }
    if (pleine && pastille (i).expanded (processor.sons() != nullptr ? 3.0f : 0.0f).contains (e.position))
        choisirCouleur (m);
    else if (pleine && e.mods.isAltDown())
        processor.viderMemoire (m);
    else if (! pleine || e.mods.isShiftDown())
        processor.rangerMemoire (m, avecSons);
    else
        processor.rappelerMemoire (m);
    repaint();
}

//==============================================================================
namespace
{
/** Liste des styles avec recherche, ouverte dans une bulle sous le menu Style. */
class ChoixStyle final : public juce::Component, private juce::ListBoxModel
{
public:
    explicit ChoixStyle (ComboStyle& c) : comboSur (&c)
    {
        recherche.setTextToShowWhenEmpty (fr ("Chercher un style…"), colours::dim);
        recherche.setFont (droz::ui::body (14.0f));
        recherche.setColour (juce::TextEditor::backgroundColourId, colours::background);
        recherche.setColour (juce::TextEditor::textColourId, colours::text);
        recherche.setColour (juce::TextEditor::outlineColourId, colours::line);
        recherche.setColour (juce::TextEditor::focusedOutlineColourId, colours::accent);
        recherche.onTextChange = [this] { filtrer(); };
        recherche.onReturnKey = [this] {
            for (const auto& l : lignes)
                if (l.rang >= 0) { choisir (l.rang); return; }
        };
        recherche.onEscapeKey = [this] { fermer(); };
        addAndMakeVisible (recherche);
        liste.setModel (this);
        liste.setRowHeight (24);
        liste.setColour (juce::ListBox::backgroundColourId, colours::panel);
        addAndMakeVisible (liste);
        setSize (300, 440);
        filtrer();
    }

    ~ChoixStyle() override
    {
        // sans ce hidePopup, le ComboBox se croit encore ouvert et ignore les clics suivants (bug 0.12)
        if (comboSur != nullptr)
            comboSur->hidePopup();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6);
        recherche.setBounds (r.removeFromTop (28));
        r.removeFromTop (6);
        liste.setBounds (r);
    }

    void visibilityChanged() override
    {
        if (isShowing())
            juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<juce::TextEditor> (&recherche)] {
                if (sp != nullptr) sp->grabKeyboardFocus();
            });
    }

private:
    struct Ligne { juce::String texte; int rang; }; // rang < 0 : titre de famille
    juce::Component::SafePointer<ComboStyle> comboSur;
    juce::TextEditor recherche;
    juce::ListBox liste;
    std::vector<Ligne> lignes;

    static juce::String sansAccents (const juce::String& t)
    {
        return t.toLowerCase().replaceCharacters (juce::String::fromUTF8 ("éèêëàâäîïôöùûüç"), "eeeeaaaiioouuuc");
    }

    void filtrer()
    {
        const auto q = sansAccents (recherche.getText().trim());
        lignes.clear();
        juce::StringArray familles;
        for (int i = 0; i < dds::catalogue().nb; ++i)
            familles.addIfNotAlreadyThere (juce::String::fromUTF8 (dds::styleDuRang (i).famille));
        for (const auto& f : familles)
        {
            bool titre = false;
            for (int i = 0; i < dds::catalogue().nb; ++i)
            {
                if (juce::String::fromUTF8 (dds::styleDuRang (i).famille) != f)
                    continue;
                const auto nom = ddsui::nomsStyles()[i];
                if (q.isNotEmpty() && ! sansAccents (nom).contains (q) && ! sansAccents (f).contains (q))
                    continue;
                if (! titre) { lignes.push_back ({ f, -1 }); titre = true; }
                lignes.push_back ({ nom, i });
            }
        }
        liste.updateContent();
        liste.repaint();
        const int actuel = comboSur != nullptr ? comboSur->getSelectedItemIndex() : -1;
        for (int k = 0; k < (int) lignes.size(); ++k)
            if (lignes[(size_t) k].rang == actuel && q.isEmpty())
                liste.scrollToEnsureRowIsOnscreen (k);
    }

    int getNumRows() override { return (int) lignes.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool) override
    {
        if (row < 0 || row >= (int) lignes.size())
            return;
        const auto& l = lignes[(size_t) row];
        if (l.rang < 0)
        {
            g.setColour (colours::dim);
            g.setFont (droz::ui::caps (9.0f));
            g.drawText (droz::ui::upper (l.texte), 8, 0, w - 16, h, juce::Justification::bottomLeft, true);
            return;
        }
        const bool actuel = comboSur != nullptr && l.rang == comboSur->getSelectedItemIndex();
        if (actuel)
        {
            g.setColour (colours::line);
            g.fillRoundedRectangle (2.0f, 1.0f, (float) w - 4.0f, (float) h - 2.0f, 4.0f);
        }
        g.setColour (actuel ? colours::accent : colours::text);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (l.texte, 18, 0, w - 26, h, juce::Justification::centredLeft, true);
    }

    void listBoxItemClicked (int row, const juce::MouseEvent&) override
    {
        if (row >= 0 && row < (int) lignes.size() && lignes[(size_t) row].rang >= 0)
            choisir (lignes[(size_t) row].rang);
    }

    void choisir (int rang)
    {
        if (comboSur != nullptr)
            comboSur->setSelectedItemIndex (rang, juce::sendNotificationAsync);
        fermer();
    }

    void fermer()
    {
        if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
            box->dismiss();
    }
};
} // namespace

void ComboStyle::showPopup()
{
    // la bulle reste dans la fenetre du plugin (une fenetre a part se perd derriere celle du DAW)
    auto* haut = getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously (std::make_unique<ChoixStyle> (*this), haut->getLocalArea (this, getLocalBounds()), haut);
}

void Bouton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const bool actif = isEnabled();
    g.setColour (on ? fondOn : (down ? pal::boutonOn.withAlpha (0.5f) : colours::panel.darker (0.25f)));
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (on ? bordOn : (over && actif ? pal::survol.brighter (0.3f) : bordOff));
    g.drawRoundedRectangle (r, metrics::corner, on ? 1.2f : 1.0f);
    auto zt = getLocalBounds();
    g.setFont (droz::ui::caps (9.5f));
    const auto texte = droz::ui::upper (getButtonText());
    if (! pastille.isTransparent())
    {
        const float largeurTexte = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), texte);
        const float x0 = r.getCentreX() - (largeurTexte + 14.0f) / 2.0f;
        const juce::Rectangle<float> carre (x0, r.getCentreY() - 4.5f, 9.0f, 9.0f);
        g.setColour (pastille.withAlpha (on ? 1.0f : 0.35f));
        g.fillRoundedRectangle (carre, 2.0f);
        zt = zt.withTrimmedLeft (juce::roundToInt (x0 + 14.0f)).withWidth (juce::roundToInt (largeurTexte) + 4);
    }
    const auto couleurTexte = ! actif ? colours::line : (on ? texteOn : (over ? colours::text : texteOff));
    g.setColour (couleurTexte);
    if (dessin)
    {
        const float t = std::min (r.getHeight() - 9.0f, 14.0f);
        const auto place = r.withSizeKeepingCentre (t, t).translated (touche.isEmpty() ? 0.0f : -3.0f, 0.0f);
        dessin (g, place, on ? couleurTexte : (over && actif ? colours::text : texteOff.withAlpha (0.85f)));
        if (touche.isNotEmpty())
        {
            g.setFont (droz::ui::caps (7.5f));
            g.setColour (on ? couleurTexte.withAlpha (0.75f) : colours::dim);
            g.drawText (touche, getLocalBounds().reduced (3, 2), juce::Justification::bottomRight);
        }
        return;
    }
    if (icone == Icone::flocon)
    {
        // 24/12 : le flocon commun de droz::ui
        const float t = std::min (r.getHeight() - 8.0f, 17.0f);
        droz::ui::dessinerFlocon (g, r.withSizeKeepingCentre (t, t), on ? couleurTexte : pal::variation);
    }
    else if (icone == Icone::de || icone == Icone::bibliotheque)
    {
        // 24/12 (Zomban) : le de et la bibliotheque, en grand, a la place du texte
        const float t = std::min (r.getHeight() - 14.0f, 26.0f);
        const auto place = r.withSizeKeepingCentre (t, t);
        const auto c = over && actif ? colours::accent : couleurTexte;
        if (icone == Icone::de)
            droz::ui::dessinerDe (g, place, c);
        else
            droz::ui::dessinerBibliotheque (g, place, c);
    }
    else if (icone == Icone::cycle)
    {
        // deux fleches qui tournent en rond
        const float t = std::min (r.getHeight() - 8.0f, 17.0f), R = t * 0.45f;
        const juce::Point<float> c0 (r.getCentreX(), r.getCentreY());
        const float pi = juce::MathConstants<float>::pi;
        juce::Path f;
        for (int k = 0; k < 2; ++k)
        {
            const float a0 = pi * (0.15f + k), a1 = a0 + pi * 0.75f;
            f.addCentredArc (c0.x, c0.y, R, R, 0.0f, a0, a1, true);
            // pointe au bout de l'arc (angles JUCE : 0 = midi, sens horaire)
            const juce::Point<float> bout (c0.x + R * std::sin (a1), c0.y - R * std::cos (a1));
            const juce::Point<float> tg (std::cos (a1), std::sin (a1)), rad (std::sin (a1), -std::cos (a1));
            f.startNewSubPath (bout - tg * (R * 0.5f) + rad * (R * 0.35f));
            f.lineTo (bout);
            f.lineTo (bout - tg * (R * 0.5f) - rad * (R * 0.35f));
        }
        g.strokePath (f, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (icone == Icone::de || icone == Icone::bibliotheque)
        return; // le dessin seul (le texte reste pour l'aide et l'accessibilite)
    if (icone != Icone::aucune)
    {
        if (texte.isEmpty())
            return;
        zt = zt.withTrimmedLeft (24);
    }
    g.drawText (texte, zt, juce::Justification::centred, false);
}

//==============================================================================
juce::File ClipMidi::ecrire (PluginProcessor& p, const PluginProcessor::OptionsExport& o)
{
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Droz Drum Sequencer");
    dossier.createDirectory();
    auto f = dossier.getChildFile (p.nomExport (o));
    f.deleteFile();
    const auto data = p.midiExport (o);
    f.replaceWithData (data.getData(), data.getSize());
    return f;
}

void ClipMidi::glisser (PluginProcessor& p, const PluginProcessor::OptionsExport& o, juce::Component* source)
{
    const auto f = ecrire (p, o);
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, source);
}

void ClipMidi::enregistrer (PluginProcessor& p, const PluginProcessor::OptionsExport& o, std::unique_ptr<juce::FileChooser>& chooser)
{
    const auto data = p.midiExport (o);
    chooser = std::make_unique<juce::FileChooser> (fr ("Enregistrer le clip MIDI"),
                                                   juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (p.nomExport (o)), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [data] (const juce::FileChooser& fc) {
                              auto f = fc.getResult();
                              if (f != juce::File())
                                  f.withFileExtension ("mid").replaceWithData (data.getData(), data.getSize());
                          });
}

void TuileExport::regler (const PluginProcessor::OptionsExport& o, const juce::String& t, const juce::String& st)
{
    options = o;
    titre = t;
    sous = st;
    notes = processor.notesExport (o);
    setTooltip (fr ("Glisser dans le DAW (piste MIDI ou drum rack). Clic : enregistrer le .mid."));
    repaint();
}

void TuileExport::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool survol = isMouseOver();
    g.setColour (pal::cell);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (survol ? pal::survol.brighter (0.3f) : pal::cellLine.brighter (0.2f));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    auto zone = r.reduced (6.0f, 5.0f);
    const auto texte = zone.removeFromBottom (14.0f);
    zone.removeFromBottom (3.0f);
    // mini-rouleau : une rangee par piste presente
    std::vector<int> rangs;
    for (const auto& n : notes)
        if (std::find (rangs.begin(), rangs.end(), n.piste) == rangs.end())
            rangs.push_back (n.piste);
    std::sort (rangs.begin(), rangs.end());
    const double L = processor.longueurExport (options);
    const int mesures = juce::jmax (1, juce::roundToInt (L * processor.vitesse() / processor.mesurePpq()));
    g.setColour (juce::Colour (0xff262a30));
    for (int b = 1; b < mesures; ++b)
        g.fillRect (zone.getX() + zone.getWidth() * b / mesures, zone.getY(), 1.0f, zone.getHeight());
    const float rh = zone.getHeight() / static_cast<float> (juce::jmax<size_t> (1, rangs.size()));
    const float w = juce::jmax (1.5f, zone.getWidth() / static_cast<float> (L * 4.0) * 0.6f);
    for (const auto& n : notes)
    {
        const auto it = std::find (rangs.begin(), rangs.end(), n.piste);
        const float y = zone.getY() + static_cast<float> (it - rangs.begin()) * rh;
        const float h = juce::jmax (1.5f, rh * (0.35f + 0.6f * n.vel / 127.0f));
        g.setColour (processor.sons() != nullptr ? droz::reperes::son (processor.kitPerso.groupes[juce::jlimit (0, droz::kit::maxGroupes - 1, processor.groupeDe (n.piste))].couleur) : pal::couleurPiste (n.piste));
        g.fillRect (zone.getX() + static_cast<float> (n.debut / L) * zone.getWidth(), y + rh - h, w, h);
    }
    g.setColour (colours::text);
    g.setFont (droz::ui::body (11.5f));
    g.drawText (titre, texte, juce::Justification::centredLeft, true);
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (10.5f));
    g.drawText (sous, texte, juce::Justification::centredRight, true);
}

void TuileExport::mouseDrag (const juce::MouseEvent& e)
{
    if (! parti && e.getDistanceFromDragStart() > 6)
    {
        parti = true;
        ClipMidi::glisser (processor, options, this);
    }
}

void TuileExport::mouseUp (const juce::MouseEvent&)
{
    if (! parti)
        ClipMidi::enregistrer (processor, options, chooser);
    parti = false;
}

PanneauExport::PanneauExport (PluginProcessor& p) : processor (p)
{
    variations.setButtonText ("Variations");
    fills.setButtonText ("Fills");
    variations.setTooltip (fr ("Exporter les variations des mesures « Var »."));
    fills.setTooltip (fr ("Exporter les fills (et la fin d'arc)."));
    courbesB.setButtonText ("Courbes");
    courbesB.setTooltip (fr ("Exporter les courbes CC dans le clip du cycle (pas dans les parties ni les pistes seules)."));
    for (auto* b : { &variations, &fills, &courbesB })
    {
        b->setClickingTogglesState (true);
        b->setToggleState (true, juce::dontSendNotification);
        b->onClick = [this] { rafraichir(); };
        addAndMakeVisible (*b);
    }
    static const int nb[] = { 1, 2, 4 };
    for (int i = 0; i < 3; ++i)
    {
        auto& c = cycles[(size_t) i];
        c.setButtonText (juce::String (nb[i]));
        c.setTooltip (fr ("Longueur du clip : 1, 2 ou 4 cycles de 4 mesures (les fills et variations changent d'un cycle à l'autre)."));
        c.setClickingTogglesState (true);
        c.setRadioGroupId (77);
        c.onClick = [this] { rafraichir(); };
        addAndMakeVisible (c);
    }
    cycles[0].setToggleState (true, juce::dontSendNotification);
    tempoDaw.setButtonText ("DAW");
    tempoStyle.setButtonText ("Style");
    tempoDaw.setTooltip (fr ("Tempo du clip : celui du DAW (avec la vitesse ×½ / ×2)."));
    tempoStyle.setTooltip (fr ("Tempo du clip : le milieu du tempo usuel du style."));
    for (auto* b : { &tempoDaw, &tempoStyle })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (78);
        b->onClick = [this] { rafraichir(); };
        addAndMakeVisible (*b);
    }
    tempoDaw.setToggleState (true, juce::dontSendNotification);
    fermerB.setButtonText (fr ("×"));
    fermerB.onClick = [this] { if (fermer) fermer(); };
    addAndMakeVisible (fermerB);
    addAndMakeVisible (tout);
    addAndMakeVisible (partieA);
    addAndMakeVisible (partieB);
    for (auto& t : pistes)
    {
        t = std::make_unique<TuileExport> (processor, chooser);
        addChildComponent (*t);
    }
}

void PanneauExport::rafraichir()
{
    static const int nb[] = { 1, 2, 4 };
    base = {};
    for (int i = 0; i < 3; ++i)
        if (cycles[(size_t) i].getToggleState())
            base.cycles = nb[i];
    base.variations = variations.getToggleState();
    base.fills = fills.getToggleState();
    base.courbes = courbesB.getToggleState();
    base.tempoDuStyle = tempoStyle.getToggleState();
    const auto r = processor.reglages();
    const auto kit = dds::kitDe (r);
    const juce::String mesures = juce::String (4 * base.cycles) + " mesures";
    tout.regler (base, fr ("Tout · ") + dds::formeTexte (r.forme), mesures);
    auto pa = base;
    pa.partie = 0;
    partieA.regler (pa, "Partie A", "1 mesure");
    avecB = juce::String (dds::formeTexte (r.forme)).containsChar ('B');
    auto pb = base;
    pb.partie = 1;
    partieB.regler (pb, "Partie B", "1 mesure");
    partieB.setVisible (avecB);
    nbPistesVisibles = 0;
    for (int v = 0; v < dds::maxPistes; ++v)
    {
        auto o = base;
        o.piste = v;
        auto& t = *pistes[(size_t) v];
        if (v < processor.nbPistesActives() && ! processor.piste_muette (v) && ! processor.notesExport (o).empty())
        {
            t.regler (o, processor.nomPiste (v), "note " + juce::String (processor.reglagePiste (v, PluginProcessor::ChampPiste::note) > 0
                                                                              ? processor.reglagePiste (v, PluginProcessor::ChampPiste::note) : kit.note[v]));
            t.setVisible (true);
            t.getProperties().set ("rang", nbPistesVisibles++);
        }
        else
            t.setVisible (false);
    }
    if (audio != nullptr)
    {
        const bool libre = ! audio->occupe();
        for (auto* b : { &toutB, &groupesB })
            b->setEnabled (libre);
        directB.setToggleState (audio->sortieMidi(), juce::dontSendNotification);
        setSize (largeurGrande, 322 + (nbPistesVisibles + 2) / 3 * 50 + 12);
    }
    else
        setSize (getWidth(), 266 + (nbPistesVisibles + 1) / 2 * 44 + 48);
    resized();
    repaint();
}

void PanneauExport::avecAudio (Audio a)
{
    audio = std::make_unique<Audio> (std::move (a));
    for (int i = 0; i < 3; ++i)
    {
        const int n = 4 << i;
        cycles[(size_t) i].setButtonText (juce::String (n));
        cycles[(size_t) i].setTooltip (juce::String (n) + fr (" mesures de MIDI. Les fills et les variations changent toutes les 4 mesures."));
        auto& b = mesuresAudio[(size_t) i];
        b.setButtonText (juce::String (n));
        b.setTooltip (juce::String (n) + " mesures d'audio, pleines : elles bouclent.");
        b.setClickingTogglesState (true);
        b.setRadioGroupId (79);
        b.setToggleState (n == nbMesuresAudio, juce::dontSendNotification);
        b.onClick = [this, n] { nbMesuresAudio = n; };
        addAndMakeVisible (b);
    }
    tempoDaw.setButtonText ("Du DAW");
    tempoStyle.setButtonText ("Du style");
    toutB.setButtonText (fr ("Tout le kit, un seul fichier…"));
    toutB.setTooltip (fr ("Un WAV stéréo de toute la batterie, comme elle s'entend."));
    toutB.onClick = [this] { audio->exporter (nbMesuresAudio, false); };
    groupesB.setButtonText (fr ("Un fichier par groupe…"));
    groupesB.setTooltip (fr ("Kick, snares, hats… chacun son WAV, tous de la même longueur."));
    groupesB.onClick = [this] { audio->exporter (nbMesuresAudio, true); };
    directB.setButtonText (fr ("Notes en direct vers le DAW"));
    directB.setTooltip (fr ("Allumé : les notes du séquenceur sortent aussi en MIDI pendant la lecture, pour un autre instrument ou un enregistrement."));
    directB.onClick = [this] { audio->basculerSortieMidi(); rafraichir(); };
    for (auto* b : { &toutB, &groupesB, &directB })
        addAndMakeVisible (*b);
}

void PanneauExport::placerGrand()
{
    const int w = largeurMidi - 40, x = 20;
    fermerB.setBounds (getWidth() - 40, 12, 26, 24);
    for (int i = 0; i < 3; ++i)
        cycles[(size_t) i].setBounds (x + 70 + i * 42, 68, 38, 26);
    tempoDaw.setBounds (x + 280, 68, 76, 26);
    tempoStyle.setBounds (x + 360, 68, 76, 26);
    variations.setBounds (x + 70, 102, 96, 26);
    fills.setBounds (x + 170, 102, 64, 26);
    courbesB.setBounds (x + 238, 102, 84, 26);
    tout.setBounds (x, 164, w, 62);
    const int hw = (w - 2 * 8) / 3;
    partieA.setBounds (x, 234, hw, 44);
    partieB.setBounds (x + hw + 8, 234, hw, 44);
    for (auto& t : pistes)
        if (t->isVisible())
        {
            const int k = t->getProperties()["rang"];
            t->setBounds (x + (k % 3) * (hw + 8), 312 + (k / 3) * 50, hw, 44);
        }
    const int xa = largeurMidi + 20, wa = getWidth() - xa - 20;
    for (int i = 0; i < 3; ++i)
        mesuresAudio[(size_t) i].setBounds (xa + 70 + i * 42, 68, 38, 26);
    toutB.setBounds (xa, 108, wa, 38);
    groupesB.setBounds (xa, 154, wa, 38);
    directB.setBounds (xa, 268, wa, 30);
}

void PanneauExport::peindreGrand (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (colours::line.brighter (0.2f));
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.fillRect (largeurMidi, 16, 1, getHeight() - 32);
    const int x = 20, xa = largeurMidi + 20, wa = getWidth() - xa - 20;
    const auto titreDe = [&] (const juce::String& t, const juce::String& aide, int gx, int y, int w) {
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText (t, gx, y, w, 20, juce::Justification::centredLeft);
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (12.5f));
        g.drawFittedText (aide, gx, y + 20, w, 18, juce::Justification::centredLeft, 1, 0.9f);
    };
    titreDe ("MIDI", fr ("Glisse une tuile dans le DAW, ou clique pour enregistrer le fichier."), x, 14, largeurMidi - 40);
    titreDe ("AUDIO", fr ("WAV 24 bits, au tempo du DAW."), xa, 14, wa - 40);
    titreDe ("EN DIRECT", fr ("Pour jouer ou enregistrer un autre instrument."), xa, 224, wa);
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (13.0f));
    g.drawText ("Mesures", x, 68, 70, 26, juce::Justification::centredLeft);
    g.drawText ("Tempo", x + 226, 68, 54, 26, juce::Justification::centredLeft);
    g.drawText ("Avec", x, 102, 70, 26, juce::Justification::centredLeft);
    g.drawText ("Mesures", xa, 68, 70, 26, juce::Justification::centredLeft);
    g.setColour (colours::text);
    g.drawText (juce::String (juce::roundToInt (processor.tempoExport (base))) + " BPM", x + 446, 68, 90, 26, juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.drawText (fr ("Tout le pattern, et une mesure de chaque partie"), x, 140, 500, 20, juce::Justification::centredLeft);
    g.drawText (fr ("Piste par piste"), x, 288, 500, 20, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (12.5f));
    g.drawFittedText (fr ("Tout s'exporte comme il s'entend : mêmes variations, fills, arc et probabilités."), xa, 312, wa, 40, juce::Justification::topLeft, 2, 1.0f);
}

void PanneauExport::paint (juce::Graphics& g)
{
    if (audio != nullptr)
        return peindreGrand (g);
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (colours::accent);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::accent);
    g.drawText ("EXPORT MIDI", 14, 10, 100, 20, juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("CYCLES", 200, 40, 60, 24, juce::Justification::centredLeft);
    g.drawText ("TEMPO", 122, 10, 50, 20, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (juce::String (juce::roundToInt (processor.tempoExport (base))) + " BPM", 270, 10, 70, 20, juce::Justification::centredLeft);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (fr ("TOTALITÉ"), 14, 74, 200, 14, juce::Justification::centredLeft);
    g.drawText ("PARTIES (1 MESURE, SANS CALQUES)", 14, 168, 300, 14, juce::Justification::centredLeft);
    g.drawText ("PISTES (" + juce::String (4 * base.cycles) + " MESURES)", 14, 248, 300, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (10.5f));
    g.drawFittedText (fr ("Ce qui est exporté est exactement ce qui joue : mêmes variations, fills, arc et probabilités tirées. "
                          "Glisser une tuile dans le DAW, ou cliquer pour enregistrer le .mid."),
                      14, getHeight() - 40, getWidth() - 28, 32, juce::Justification::topLeft, 2);
}

void PanneauExport::resized()
{
    if (audio != nullptr)
        return placerGrand();
    const int w = getWidth() - 28;
    fermerB.setBounds (getWidth() - 36, 8, 24, 22);
    variations.setBounds (14, 40, 92, metrics::row);
    fills.setBounds (110, 40, 60, metrics::row);
    courbesB.setBounds (174, 40, 80, metrics::row);
    for (int i = 0; i < 3; ++i)
        cycles[(size_t) i].setBounds (262 + i * 34, 40, 30, metrics::row);
    tempoDaw.setBounds (170, 8, 44, 22);
    tempoStyle.setBounds (218, 8, 48, 22);
    tout.setBounds (14, 92, w, 68);
    const int hw = (w - 8) / 2;
    partieA.setBounds (14, 186, hw, 54);
    partieB.setBounds (14 + hw + 8, 186, hw, 54);
    for (auto& t : pistes)
        if (t->isVisible())
        {
            const int k = t->getProperties()["rang"];
            t->setBounds (14 + (k % 2) * (hw + 8), 266 + (k / 2) * 44, hw, 38);
        }
}

//==============================================================================
void BoutonIcone::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat();
    const bool on = getToggleState() || down;
    fondBouton (g, r, on, over && isEnabled());
    const auto col = (isEnabled() ? juce::Colour (0xffeceff1) : pal::sombre);
    const auto c = r.withSizeKeepingCentre (14.0f, 14.0f);
    g.setColour (col);
    switch (forme)
    {
        case cadenas: dessinerCadenas (g, c, getToggleState(), getToggleState() ? juce::Colours::white : col); break;
        case precedent:
        {
            juce::Path t;
            t.addTriangle (c.getRight() - 3.0f, c.getY() + 2.0f, c.getRight() - 3.0f, c.getBottom() - 2.0f, c.getX() + 3.0f, c.getCentreY());
            g.fillPath (t);
            break;
        }
        case de: droz::ui::dessinerDe (g, c, over && isEnabled() ? colours::accent : col); break; // 24/12 : le de commun
        case engrenage:
        {
            juce::Path p;
            const auto ctr = c.getCentre();
            for (int i = 0; i < 8; ++i) // une dent, puis tout tourne d'un huitieme
            {
                p.addRectangle (-1.6f, -7.0f, 3.2f, 3.5f);
                p.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::twoPi / 8.0f));
            }
            p.addEllipse (-4.8f, -4.8f, 9.6f, 9.6f);
            g.fillPath (p, juce::AffineTransform::translation (ctr));
            g.setColour (on ? pal::boutonOn : colours::panel);
            g.fillEllipse (ctr.x - 2.0f, ctr.y - 2.0f, 4.0f, 4.0f);
            break;
        }
        case croix:
        {
            const auto d = c.reduced (3.0f);
            g.drawLine (d.getX(), d.getY(), d.getRight(), d.getBottom(), 1.5f);
            g.drawLine (d.getRight(), d.getY(), d.getX(), d.getBottom(), 1.5f);
            break;
        }
    }
}

//==============================================================================
PanneauJeu::PanneauJeu (PluginProcessor& p, Sorte so) : processor (p), sorte (p.sons() == nullptr ? complet : so)
{
    auto& apvts = processor.apvts;
    struct Def
    {
        const char* id;
        const char* nom;
        const char* aide;
        juce::uint32 couleur;
    };
    static const Def defs[7] = {
        // 0.12 (Zomban) : un seul curseur Vie ; ses details (Ornements, Evolution, Fills, Courbes) dans la fenetre « Détails »
        { "vie", "Vie", "Vie : à quel point la batterie bouge toute seule. 50 % = les réglages de détail tels quels ; 0 = tout est figé (ornements, évolution, fills toujours pareils, courbes immobiles) ; 100 % = deux fois plus de vie.", 0xffffa43a },
        { "evolution", "Évolution", "Évolution : à chaque cycle, les pistes qui évoluent (engrenage) changent un peu (notes probables retirées, notes du groove voisin ajoutées, vélocités reprises). Elle repart du pattern à chaque lecture depuis le début.", 0xffffa43a },
        { "variation", "Ornements", "Ornements : dose d'ornements dans les mesures « Var », et des coups probables.", 0xff3fc1d9 },
        { "vie_fills", "Fills", "Fills : à quel point chaque fill invente un nouveau break. Bas : les fills rejouent le même break d'un cycle à l'autre.", 0xffb07cf2 },
        { "vie_courbes", "Courbes", "Courbes : à quel point les gestes et les variations font bouger les courbes CC (0 = courbes immobiles).", 0xff9be7c4 },
        { "swing", "Swing", "Swing des doubles croches paires (50 % = droit). Il s'ajoute au groove importé ou venu de Cosmogony.", 0xffff5b1f },
        { "humain", "Humain", "Humain : léger retard aléatoire et toucher propre au style.", 0xffff5b1f },
    };
    for (int i = 0; i < 7; ++i)
    {
        auto& l = lignes[(size_t) i];
        l.id = defs[i].id;
        l.nom = fr (defs[i].nom);
        l.couleur = juce::Colour (defs[i].couleur);
        l.curseur.couleur = l.couleur;
        {
            // 24/12 (homogeneisation) : le petit dessin du reglage, a gauche du curseur
            using Rg = droz::ui::Reglage;
            const auto d = l.id == "vie" ? Rg::vie : l.id == "evolution" ? Rg::cycle : l.id == "swing" ? Rg::swing
                         : l.id == "humain" ? Rg::humain : l.id == "variation" ? Rg::surprise : Rg::aucun;
            l.curseur.setDessin (d);
        }
        l.curseur.setTooltip (fr (defs[i].aide) + fr (" Double-clic : valeur par défaut."));
        l.attachment = std::make_unique<SliderAttachment> (apvts, l.id, l.curseur);
        if (auto* prm = apvts.getParameter (l.id))
            l.curseur.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        l.curseur.onValueChange = [this] { repaint(); };
        addAndMakeVisible (l.curseur);
        l.de.setTooltip (l.nom + fr (" au dé"));
        l.de.onClick = [this, i] {
            auto& li = lignes[(size_t) i];
            // memes tirages que le prototype : swing 50-66 %, humain 0-14 ms, le reste 0-100 %
            const double v = li.id == "swing" ? 50 + alea.nextInt (17)
                             : li.id == "humain" ? alea.nextInt (15)
                             : li.id == "evolution" ? alea.nextInt (61)
                                                    : alea.nextInt (101);
            regler (processor, li.id.toRawUTF8(), static_cast<float> (v));
        };
        addChildComponent (l.de); // 0.12 : un seul de pour tout le Jeu (Zomban)
    }
    deJeu.setTooltip (fr ("Jeu au dé : ornements, évolution, swing et humain tirés d'un coup (la Vie ne bouge pas)."));
    deJeu.onClick = [this] {
        for (auto& l : lignes)
            if (l.id != "vie" && l.id != "vie_fills" && l.id != "vie_courbes")
                l.de.onClick();
    };
    addChildComponent (deJeu); // 0.16 (Zomban) : plus de de pour la Vie ni le Jeu
    // 0.17 (Zomban) : la clave du groove et l'influence des roles
    claveBox.setTooltip (fr ("Clave : la phrase d'accents qui mène le groove (3-3-2, tresillo, son...). La piste « Clave » la joue, "
                             "la réponse joue dans ses trous, kick, snare et hats l'appuient. Rôle de chaque piste : engrenage de la piste. "
                             "Quand Cosmogony impose une clave, elle passe devant (⚙ > Cosmogony)."));
    claveBox.onChange = [this] {
        const int id = claveBox.getSelectedId();
        if (id >= 1)
            processor.reglerClaveModele (id - 1);
    };
    addAndMakeVisible (claveBox);
    claveDoseC.couleur = pal::evolution;
    claveDoseC.setDessin (droz::ui::Reglage::clave);
    claveDoseC.setRange (0.0, 100.0, 1.0);
    claveDoseC.setDoubleClickReturnValue (true, 50.0);
    claveDoseC.setTooltip (fr ("Influence des rôles : 0 % = le groove du style tel quel, 50 % = la clave mène, 100 % = tout tourne autour d'elle. "
                               "Gardée par les mémoires. Double-clic : 50 %."));
    claveDoseC.onDragStart = [this] { processor.debutGeste(); };
    claveDoseC.onValueChange = [this] {
        processor.reglerClaveDose (juce::roundToInt (claveDoseC.getValue()));
        repaint();
    };
    addAndMakeVisible (claveDoseC);
    dosageB.setButtonText ("Dosage");
    dosageB.setTooltip (fr ("Dosage : la part de chaque type de fill (snare, toms, hats, coupure, percus, unisson, silence, break, batteur) "
                            "et de variation (ajouts, trou d'un temps, rolls et retraits, hauteur). 100 % = selon le style."));
    dosageB.onClick = [this] {
        if (ouvrirDosage)
            ouvrirDosage();
    };
    addAndMakeVisible (dosageB);
    detailsB.setButtonText (fr ("Détails"));
    detailsB.setClickingTogglesState (true);
    detailsB.setTooltip (fr ("Les détails de la Vie : ornements, évolution (et son retour à l'idée), fills, courbes, variations qui changent ou fixes."));
    detailsB.onClick = [this] {
        details = detailsB.getToggleState();
        resized();
        repaint();
    };
    addChildComponent (detailsB); // 0.23 (Zomban) : plus de sous-fenetre Details, tout est visible dans Avance
    retourBox.addItemList ({ "jamais", "tous les 4 cycles", "tous les 8 cycles", "tous les 16 cycles" }, 1);
    retourBox.setTooltip (fr ("Retour à l'idée : l'évolution repart du pattern de départ tous les N cycles, au lieu de dériver pour toujours."));
    retourAttachment = std::make_unique<ComboAttachment> (apvts, "evolution_retour", retourBox);
    addChildComponent (retourBox);

    garderEvo.setTooltip (fr ("Garder ce que l'évolution a fait jusqu'ici : le pattern du cycle qui joue s'écrit dans la grille, et l'évolution s'arrête (0 %)."));
    garderEvo.onClick = [this] { processor.garderEvolution(); };
    addAndMakeVisible (garderEvo);

    fills.setButtonText ("Fill");
    fills.texteOff = pal::fill;
    fills.fondOn = fills.bordOn = pal::fill; // code couleur du fill, comme les cases Fill de la sequence
    fills.texteOn = juce::Colour (0xff111111);
    fills.bordOff = pal::fill.withAlpha (0.5f);
    fills.setClickingTogglesState (true);
    fills.setTooltip (fr ("Fills allumés : un break à la fin des mesures marquées « Fill » (chaque fill invente un nouveau break)."));
    fillsAttachment = std::make_unique<ButtonAttachment> (apvts, "fills", fills);
    addAndMakeVisible (fills);
    typeFill.addItemList ({ "auto (selon le style)", "type qui tourne", "Snare", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" }, 1);
    typeFill.setTooltip (fr ("Chaque fill invente un nouveau break. Auto : type selon le style. Type qui tourne : le type change à chaque fill, "
                             "voisin du précédent (du plus calme au plus fort). Ou un type fixe. Batteur : un vrai break qui passe par tout le kit "
                             "(kick, snare, toms de l'aigu au grave, hats, percus, ratchets, accents), d'après le moteur de Patafill."));
    typeAttachment = std::make_unique<ComboAttachment> (apvts, "type_fill", typeFill);
    addAndMakeVisible (typeFill);
    longueurFill.addItemList ({ "1 temps", fr ("½ mesure"), fr ("mesure entière") }, 1);
    longueurFill.setTooltip (fr ("Longueur du fill, à la fin de la mesure."));
    longueurAttachment = std::make_unique<ComboAttachment> (apvts, "longueur_fill", longueurFill);
    addAndMakeVisible (longueurFill);
    verrouFill.onClick = [this] {
        processor.verrouillerFill();
        maj();
    };
    addAndMakeVisible (verrouFill);
    precedentFill.setTooltip (fr ("Revenir au break précédent (et le verrouiller)."));
    precedentFill.onClick = [this] {
        processor.fillPrecedent();
        maj();
    };
    addAndMakeVisible (precedentFill);

    changent.onClick = [this] {
        const bool c = processor.apvts.getRawParameterValue ("variations_changent")->load() > 0.5f;
        regler (processor, "variations_changent", c ? 0.0f : 1.0f);
        if (processor.variationsGardees())
            processor.garderVariations();
        maj();
    };
    changent.setTooltip (fr ("Changent : les variations changent à chaque cycle (comme un batteur). Fixes : chaque mesure garde toujours la même variation."));
    addAndMakeVisible (changent);
    verrouVar.onClick = [this] {
        processor.garderVariations();
        maj();
    };
    addAndMakeVisible (verrouVar);

    importerB.setButtonText (fr ("Importer un .mid"));
    importerB.setTooltip (fr ("Reprend le toucher (vélocités) et le placement (avance, retard, swing) d'un clip MIDI. On peut aussi glisser le .mid ici."));
    importerB.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> (fr ("Groove : choisir un clip MIDI"), juce::File(), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            if (fc.getResult().existsAsFile())
                importer (fc.getResult());
        });
    };
    addAndMakeVisible (importerB);
    doseGroove.setRange (0.0, 100.0, 1.0);
    doseGroove.setDoubleClickReturnValue (true, 100.0);
    doseGroove.setTooltip (fr ("Dose du groove importé. Double-clic : 100 %."));
    doseGroove.onDragStart = [this] { processor.debutGeste(); };
    doseGroove.onValueChange = [this] {
        processor.doserGroove (static_cast<float> (doseGroove.getValue() / 100.0));
        repaint();
    };
    addChildComponent (doseGroove);
    retirerGroove.setTooltip (fr ("Retirer le groove (le swing seul reste)."));
    retirerGroove.onClick = [this] {
        processor.retirerGroove();
        message.clear();
        maj();
    };
    addChildComponent (retirerGroove);
    if (sorte == reglesDuJeu)
    {
        preparerRegles (processor, regles, true);
        for (auto& b : regles)
            addAndMakeVisible (b);
        revenirB.setButtonText ("Revenir");
        revenirB.setTooltip (fr ("Revenir au pattern de départ : l'évolution l'oublie et repart de là, sans arrêter la lecture."));
        revenirB.onClick = [this] { processor.oublierEvolution(); };
        garderB.setButtonText ("Garder");
        garderB.setTooltip (fr ("Garder ce que l'évolution a fait jusqu'ici : le pattern qui joue s'écrit dans la grille, et l'évolution s'arrête (0 %)."));
        garderB.onClick = [this] { processor.garderEvolution(); };
        addAndMakeVisible (revenirB);
        addAndMakeVisible (garderB);
        lignes[1].curseur.setTooltip (fr ("Évolution : à chaque cycle de 4 mesures, quelques coups entrent, sortent ou se décalent sur les pistes qui évoluent (point orange de leur engrenage). "
                                          "Plus haut : plus de changements par cycle. Le réglage compte pour les cycles à venir, celui qui joue ne bouge pas. "
                                          "0 % : ça reste comme c'est. Double-clic : 0 %."));
        lignes[2].curseur.setDoubleClickReturnValue (true, PluginProcessor::ornementsDeDepart);
        lignes[3].nom = fr ("Nouveauté");
    }
    maj();
}

/** « Toujours » et « Jamais » : les regles du batteur, pour tous les styles. */
void preparerRegles (PluginProcessor& p, std::array<juce::ToggleButton, dds::regles::nb>& cases, bool courtes)
{
    static const char* textes[dds::regles::nb] = {
        "Toujours un kick sur le temps 1", "Jamais de kick en même temps que la snare", "Jamais de hat en même temps que le kick",
        "Pas de ghost de snare juste avant la snare", "Toujours un open hat sur le dernier contretemps", "Pas de rolls de hat",
        "Pas de percus sur le temps 1", "Pattern basique : kick, snare et hat seulement",
        "Deux mains, comme un batteur (snare > percus > hats)", "Jamais de percus en même temps que le kick" };
    static const char* courts[dds::regles::nb] = {
        "Un kick sur le temps 1", "De kick sur la snare", "De hat sur le kick", "De ghost juste avant la snare", "Un hat ouvert en fin de mesure",
        "De roll de hat", "De percu sur le temps 1", "Kick, snare et hat seuls", "Deux mains, comme un batteur", "De percu sur le kick" };
    for (int i = 0; i < dds::regles::nb; ++i)
    {
        auto& b = cases[(size_t) i];
        b.setButtonText (fr (courtes ? courts[i] : textes[i]));
        b.setColour (juce::ToggleButton::textColourId, colours::text);
        b.setColour (juce::ToggleButton::tickColourId, colours::accent);
        b.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
        b.setTooltip ((courtes ? fr (textes[i]) + ". " : fr ("Mes règles : ")) + fr (courtes ? "Pour" : "pour") + fr (" tous les styles, sur les notes générées. Ce que tu dessines n'est jamais touché. "
                          "Gardées dans le projet, et sur ce poste pour les prochaines instances."));
        b.setToggleState ((p.mesRegles() >> i) & 1u, juce::dontSendNotification);
        b.onClick = [&p, &cases] {
            uint32_t m = 0;
            for (int k = 0; k < dds::regles::nb; ++k)
                m |= cases[(size_t) k].getToggleState() ? (1u << k) : 0u;
            p.reglerRegles (m);
        };
    }
}

void PanneauJeu::importer (const juce::File& f)
{
    const auto err = processor.importerGroove (f);
    message = err.isEmpty() ? juce::String (processor.editions().grooveNotes) + fr (" notes lues : toucher et placement s'appliquent à tout ce qui joue et à l'export.")
                            : fr ("Import impossible : ") + err;
    maj();
    repaint();
}

bool PanneauJeu::isInterestedInFileDrag (const juce::StringArray& f)
{
    for (const auto& n : f)
        if (n.endsWithIgnoreCase (".mid") || n.endsWithIgnoreCase (".midi"))
            return true;
    return false;
}

void PanneauJeu::filesDropped (const juce::StringArray& f, int, int)
{
    for (const auto& n : f)
        if (n.endsWithIgnoreCase (".mid") || n.endsWithIgnoreCase (".midi"))
        {
            importer (juce::File (n));
            return;
        }
}

void PanneauJeu::maj()
{
    const auto& ed = processor.editions();
    const bool fv = processor.fillVerrouille();
    if (verrouFill.getToggleState() != fv)
        verrouFill.setToggleState (fv, juce::dontSendNotification);
    verrouFill.setTooltip (fv ? fr ("Fill verrouillé (") + processor.typeFillAffiche() + fr (") : clic pour le libérer, chaque cycle aura de nouveau un nouveau break.")
                              : fr ("Verrouiller : garder le break qui vient de jouer (sinon chaque cycle invente un nouveau break). Prochain : ")
                                    + processor.typeFillAffiche() + ".");
    precedentFill.setEnabled (processor.aFillPrecedent());
    const bool c = processor.apvts.getRawParameterValue ("variations_changent")->load() > 0.5f;
    const auto texte = c ? juce::String ("Changent") : juce::String ("Fixes");
    if (changent.getButtonText() != texte || changent.getToggleState() != c)
    {
        changent.setButtonText (texte);
        changent.setToggleState (c, juce::dontSendNotification);
    }
    verrouVar.setEnabled (c);
    if (verrouVar.getToggleState() != processor.variationsGardees())
        verrouVar.setToggleState (processor.variationsGardees(), juce::dontSendNotification);
    verrouVar.setTooltip (processor.variationsGardees() ? fr ("Variations verrouillées : clic pour qu'elles changent de nouveau.")
                                                        : fr ("Garder les variations de ce cycle."));
    const bool g = ed.groove != 0;
    importerB.setVisible (! g && sorte != reglesDuJeu);
    doseGroove.setVisible (g && sorte != reglesDuJeu);
    retirerGroove.setVisible (g && sorte != reglesDuJeu);
    if (sorte == reglesDuJeu)
        for (int i = 0; i < dds::regles::nb; ++i)
            regles[(size_t) i].setToggleState ((processor.mesRegles() >> i) & 1u, juce::dontSendNotification);
    if (g && ! doseGroove.isMouseButtonDown())
        doseGroove.setValue (ed.grooveDose * 100.0, juce::dontSendNotification);
    // 0.17 : clave
    const int cs = processor.claveDuStyle(), cm = processor.claveModele();
    if (cs != claveStyleVu || cm != claveVue)
    {
        claveStyleVu = cs;
        claveVue = cm;
        claveBox.clear (juce::dontSendNotification);
        claveBox.addItem (fr ("Du style (") + fr (dds::roles::modeles[cs].nom) + ")", 1);
        for (int k = 1; k < dds::roles::nbModeles; ++k)
            claveBox.addItem (fr (dds::roles::modeles[k].nom), k + 1);
        claveBox.setSelectedId (cm + 1, juce::dontSendNotification);
    }
    claveBox.setVisible (sorte != reglesDuJeu);
    claveDoseC.setVisible (sorte != reglesDuJeu);
    if (! claveDoseC.isMouseButtonDown())
        claveDoseC.setValue (processor.claveDose(), juce::dontSendNotification);
}

void PanneauJeu::paint (juce::Graphics& g)
{
    const auto col = colonnes();
    const int lg = sorte == groove ? 60 : 84; // largeur des noms
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (8.5f));
    const char* titres[] = { sorte == complet ? "VIE" : "CE QUI BOUGE", "FILLS ET VARIATIONS", sorte == complet ? "GROOVE ET CLAVE" : "TOUJOURS" };
    for (int k = 0; k < 3 && sorte != groove; ++k)
        g.drawText (fr (titres[k]), col.x[k], col.y[k] + 2, col.cw, 14, juce::Justification::centredLeft);
    if (sorte == reglesDuJeu)
        g.drawText ("JAMAIS", regles[1].getX() + 4, regles[1].getY() - 20, 120, 14, juce::Justification::centredLeft);
    g.setColour (colours::line);
    for (int k = 1; k < 3 && sorte != groove; ++k)
    {
        if (col.etroit)
            g.drawHorizontalLine (col.y[k] - 8, 12.0f, (float) getWidth() - 12.0f);
        else
            g.drawVerticalLine (col.x[k] - 10, 4.0f, (float) getHeight() - 4.0f);
    }
    for (const auto& l : lignes)
    {
        if (! l.curseur.isVisible())
            continue;
        const auto b = l.curseur.getBounds();
        g.setColour (l.id == "swing" || l.id == "humain" ? colours::text.withAlpha (0.8f) : l.couleur);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (l.nom, b.getX() - lg, b.getY(), lg - 2, b.getHeight(), juce::Justification::centredLeft);
        g.setColour (colours::text);
        const auto txt = l.id == "humain" ? juce::String (juce::roundToInt (l.curseur.getValue())) + " ms" : juce::String (juce::roundToInt (l.curseur.getValue())) + " %";
        g.drawText (txt, b.getRight() + 2, b.getY(), 42, b.getHeight(), juce::Justification::centredRight);
    }
    const auto lbl = [&] (const juce::String& t, juce::Colour c, juce::Rectangle<int> r) {
        if (r.isEmpty())
            return;
        g.setColour (c);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (t, r.getX() - lg, r.getY(), lg - 2, r.getHeight(), juce::Justification::centredLeft);
    };
    if (sorte == reglesDuJeu)
        lbl ("Fills", pal::fill, typeFill.getBounds());
    lbl ("Retour", pal::evolution, retourBox.getBounds());
    lbl ("Variations", pal::variation, changent.getBounds());
    lbl ("Groove", colours::text.withAlpha (0.8f), importerB.getBounds());
    lbl ("Clave", pal::evolution, claveBox.getBounds());
    if (! claveDoseC.getBounds().isEmpty())
    {
        const auto b = claveDoseC.getBounds();
        g.setColour (colours::text);
        g.drawText (juce::String (juce::roundToInt (claveDoseC.getValue())) + " %", b.getRight() + 2, b.getY(), 38, b.getHeight(), juce::Justification::centredRight);
        if (processor.claveSuivie())
        {
            g.setColour (colours::accent);
            g.setFont (droz::ui::body (10.0f));
            g.drawText (fr ("Cosmogony"), claveBox.getX(), claveBox.getBottom(), 120, 12, juce::Justification::centredLeft);
        }
    }
    if (processor.editions().groove != 0 && sorte != reglesDuJeu)
    {
        const auto b = doseGroove.getBounds();
        g.setColour (colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (juce::String::fromUTF8 (processor.editions().grooveNom), importerB.getX(), b.getY(), b.getX() - importerB.getX() - 4, b.getHeight(), juce::Justification::centredLeft, 1);
        g.drawText (juce::String (juce::roundToInt (doseGroove.getValue())) + " %", b.getRight() + 2, b.getY(), 40, b.getHeight(), juce::Justification::centredRight);
    }
    if (message.isNotEmpty())
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.5f));
        g.drawFittedText (message, 12, getHeight() - 30, getWidth() - 24, 28, juce::Justification::topLeft, 2);
    }
}

/** Drum Machine, onglet Regles : ce qui bouge, les fills et variations, puis toujours et jamais. */
void PanneauJeu::placerRegles()
{
    for (auto* c : getChildren())
        if (c != &revenirB && c != &garderB)
            c->setBounds (0, 0, 0, 0);
    const auto col = colonnes();
    constexpr int lbl = 84, rh = 28;
    const auto ligneY = [&] (int c, int k) { return col.y[c] + 22 + k * rh; };
    const auto curseur = [&] (int i, int c, int k) { lignes[(size_t) i].curseur.setBounds (col.x[c] + lbl, ligneY (c, k), col.w[c] - lbl - 44, 24); };
    for (auto& l : lignes)
        l.curseur.setVisible (false);
    for (int i : { 1, 2, 3, 4 })
        lignes[(size_t) i].curseur.setVisible (true);
    curseur (1, 0, 0);
    retourBox.setBounds (col.x[0] + lbl, ligneY (0, 1), col.w[0] - lbl - 2 * 62 - 4, 24);
    garderB.setBounds (col.x[0] + col.w[0] - 2 * 62, ligneY (0, 1), 58, 24);
    revenirB.setBounds (col.x[0] + col.w[0] - 62, ligneY (0, 1), 62, 24);
    curseur (2, 0, 2);
    curseur (4, 0, 3);
    {
        const int x = col.x[1] + lbl, reste = col.w[1] - lbl - 2 * 28 - 4, t = reste * 55 / 100;
        typeFill.setBounds (x, ligneY (1, 0), t, 24);
        longueurFill.setBounds (x + t + 4, ligneY (1, 0), reste - t, 24);
        verrouFill.setBounds (col.x[1] + col.w[1] - 2 * 28 + 4, ligneY (1, 0), 24, 24);
        precedentFill.setBounds (col.x[1] + col.w[1] - 24, ligneY (1, 0), 24, 24);
    }
    curseur (3, 1, 1);
    changent.setBounds (col.x[1] + lbl, ligneY (1, 2), 80, 24);
    verrouVar.setBounds (col.x[1] + lbl + 84, ligneY (1, 2), 24, 24);
    dosageB.setBounds (col.x[1] + lbl, ligneY (1, 3), 108, 24);
    for (juce::Component* c : { (juce::Component*) &typeFill, (juce::Component*) &longueurFill, (juce::Component*) &verrouFill, (juce::Component*) &precedentFill,
                                (juce::Component*) &changent, (juce::Component*) &verrouVar, (juce::Component*) &dosageB, (juce::Component*) &retourBox })
        c->setVisible (true);
    // « Toujours » : kick au temps 1, hat ouvert, deux mains, basique ; « Jamais » : le reste
    static constexpr int toujours[] = { 0, 4, 8, 7 }, jamais[] = { 1, 2, 3, 5, 6, 9 };
    const int moitie = col.w[2] / 2;
    for (int i = 0; i < 4; ++i)
        regles[(size_t) toujours[i]].setBounds (col.x[2] - 4, col.y[2] + 20 + i * 20, moitie, 20);
    for (int i = 0; i < 6; ++i)
        regles[(size_t) jamais[i]].setBounds (col.x[2] + moitie, col.y[2] + 20 + i * 20, moitie + 4, 20);
    maj();
}

/** Drum Machine, en tete de l'onglet Roles : swing, humain, groove importe et clave, sur une ligne (ou trois, a droite). */
void PanneauJeu::placerGroove()
{
    for (auto* c : getChildren())
        c->setBounds (0, 0, 0, 0);
    for (auto& l : lignes)
        l.curseur.setVisible (false);
    const int w = getWidth();
    const bool e = w < 640;
    constexpr int lbl = 60, rh = 26;
    const int c = e ? (w - 16) / 2 : (w - 32) / 4;
    const auto x = [&] (int k) { return e ? 8 + (k % 2) * c : 16 + k * c; };
    const auto y = [&] (int k) { return 2 + (e ? (k / 2) * rh : 0); };
    lignes[5].curseur.setBounds (x (0) + lbl, y (0), c - lbl - 52, 22);
    lignes[6].curseur.setBounds (x (1) + lbl, y (1), c - lbl - 52, 22);
    lignes[5].curseur.setVisible (true);
    lignes[6].curseur.setVisible (true);
    importerB.setBounds (x (2) + lbl, y (2), c - lbl - 10, 22);
    doseGroove.setBounds (x (2) + lbl + (c - lbl) / 2 - 20, y (2), (c - lbl) / 2 - 50, 22);
    retirerGroove.setBounds (x (2) + c - 30, y (2), 20, 22);
    claveBox.setBounds (x (3) + lbl, y (3), (c - lbl) / 2, 22);
    claveDoseC.setBounds (x (3) + lbl + (c - lbl) / 2 + 4, y (3), (c - lbl) / 2 - 46, 22);
    maj();
}

void PanneauJeu::resized()
{
    // 0.23 (Zomban) : onglet Avance sur toute la largeur, trois colonnes, plus de « Details » :
    // Vie (vie, evolution et son retour, ornements) · Fills et variations · Groove et clave (swing, humain, groove, clave)
    details = false;
    if (sorte == reglesDuJeu)
        return placerRegles();
    if (sorte == groove)
        return placerGroove();
    const int w = getWidth();
    const auto col = colonnes();
    const int cw = col.cw;
    constexpr int lbl = 84, rh = 28;
    // 24/12 : dans la fenetre de droite (etroite), les trois colonnes s'empilent ; les y suivent la colonne
    const int x0 = col.x[0], x1 = col.x[1], x2 = col.x[2];
    const auto ligneY = [&] (int c, int k) { return col.y[c] + 22 + k * rh; };
    const auto curseur = [&] (int i, int x, int y, int reserve) {
        auto& l = lignes[(size_t) i];
        l.curseur.setVisible (true);
        l.curseur.setBounds (x + lbl, y, cw - lbl - 44 - reserve, 24);
    };
    // colonne 1 : la Vie
    curseur (0, x0, ligneY (0, 0), 0);
    curseur (1, x0, ligneY (0, 1), 28);
    garderEvo.setBounds (x0 + cw - 44 - 24, ligneY (0, 1), 24, 24);
    retourBox.setBounds (x0 + lbl, ligneY (0, 2), cw - lbl - 44, 24);
    curseur (2, x0, ligneY (0, 3), 0);
    // colonne 2 : fills et variations
    fills.setBounds (x1, ligneY (1, 0), 44, 24);
    {
        const int reste = cw - 48 - 2 * 28;
        typeFill.setBounds (x1 + 48, ligneY (1, 0), reste * 58 / 100, 24);
        longueurFill.setBounds (x1 + 48 + reste * 58 / 100 + 4, ligneY (1, 0), reste - reste * 58 / 100 - 4, 24);
        verrouFill.setBounds (x1 + cw - 2 * 28 + 4, ligneY (1, 0), 24, 24);
        precedentFill.setBounds (x1 + cw - 24, ligneY (1, 0), 24, 24);
    }
    curseur (3, x1, ligneY (1, 1), 0);
    changent.setBounds (x1 + lbl, ligneY (1, 2), 80, 24);
    verrouVar.setBounds (x1 + lbl + 84, ligneY (1, 2), 24, 24);
    dosageB.setBounds (x1 + cw - 84, ligneY (1, 2), 84, 24);
    curseur (4, x1, ligneY (1, 3), 0);
    // colonne 3 : groove et clave
    curseur (5, x2, ligneY (2, 0), 0);
    curseur (6, x2, ligneY (2, 1), 0);
    importerB.setBounds (x2 + lbl, ligneY (2, 2), cw - lbl, 24);
    doseGroove.setBounds (x2 + lbl + (cw - lbl) / 2, ligneY (2, 2), (cw - lbl) / 2 - 26 - 44, 24);
    retirerGroove.setBounds (x2 + cw - 24, ligneY (2, 2), 24, 24);
    claveBox.setBounds (x2 + lbl, ligneY (2, 3), 128, 24);
    claveDoseC.setBounds (x2 + lbl + 132, ligneY (2, 3), cw - lbl - 132 - 40, 24);
    detailsB.setBounds (0, 0, 0, 0);
    deJeu.setBounds (w - 12 - 24, 0, 22, 20);
    for (juce::Component* c : { (juce::Component*) &fills, (juce::Component*) &typeFill, (juce::Component*) &longueurFill, (juce::Component*) &verrouFill,
                                (juce::Component*) &precedentFill, (juce::Component*) &changent, (juce::Component*) &verrouVar, (juce::Component*) &dosageB,
                                (juce::Component*) &garderEvo, (juce::Component*) &retourBox, (juce::Component*) &claveBox, (juce::Component*) &claveDoseC })
        c->setVisible (true);
    maj();
}

//==============================================================================
//==============================================================================
namespace
{
const juce::Colour couleursCourbes[6] = { juce::Colour (0xff4fb3ff), juce::Colour (0xff7bd88f), juce::Colour (0xfff2c14e), juce::Colour (0xffe07be0),
                                          juce::Colour (0xff45c9ad), juce::Colour (0xfff28b5e) };
}

PanneauCourbes::PanneauCourbes (PluginProcessor& p) : processor (p)
{
    ajouter.setButtonText (fr ("+ Ajouter"));
    ajouter.setTooltip (fr ("Ajouter une courbe (au plus 4) : elle parle à une piste ou à un groupe."));
    ajouter.onClick = [this] {
        processor.ajouterCourbe();
        maj();
    };
    addAndMakeVisible (ajouter);
    for (int i = 0; i < maxAffichees; ++i)
    {
        cartes.push_back (std::make_unique<Carte> (*this, i));
        addChildComponent (*cartes.back());
    }
    maj();
}

void PanneauCourbes::calculer()
{
    const auto r = processor.reglages();
    const auto& ed = processor.editions();
    const auto cq = processor.calques();
    const bool fillsOn = processor.apvts.getRawParameterValue ("fills")->load() > 0.5f;
    auto a = std::make_unique<dds::Motif>(), b = std::make_unique<dds::Motif>();
    dds::generer (r, *a, *b, &ed);
    kit = dds::kitDe (r);
    N = r.pas;
    bt = dds::pasParTemps (N);
    const auto& cs = ed.courbes;
    for (int i = 0; i < std::min (cs.nb, dds::Courbes::max); ++i)
        for (int k = 0; k < 4 * N; ++k)
            valeurs[i][k] = dds::courbes::valeur (cs.c[i], r, kit, cq, *a, *b, 4 + k / N, k % N, fillsOn);
    rVu = r;
    versionVue = processor.versionEditionsUI();
}

void PanneauCourbes::maj()
{
    const auto r = processor.reglages();
    if (versionVue == processor.versionEditionsUI() && std::memcmp (&r, &rVu, sizeof (r)) == 0 && nbVu == processor.courbes().nb)
        return;
    calculer();
    const bool rangs3 = nbVu > 4;
    nbVu = processor.courbes().nb;
    if (rangs3 != (nbVu > 4))
        resized();
    for (int i = 0; i < maxAffichees; ++i)
    {
        cartes[(size_t) i]->setVisible (i < nbVu);
        if (i < nbVu)
            cartes[(size_t) i]->majControles();
    }
    ajouter.setVisible (nbVu < maxAffichees);
    repaint();
}

void PanneauCourbes::paint (juce::Graphics& g)
{
    cadre (g, getLocalBounds(), "Courbes");
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (fr ("générées avec le groove selon le style (forme, fills, silences, accents), ou dessinées au crayon. Sortie : des CC, et des notes transposées pour le pitch."),
                84, 6, getWidth() - 84 - 124, 16, juce::Justification::centredLeft, true);
    if (nbVu == 0)
    {
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("Aucune courbe. « + Ajouter » en crée une."), getLocalBounds().withTrimmedTop (30), juce::Justification::centred);
    }
}

void PanneauCourbes::resized()
{
    ajouter.setBounds (getWidth() - 12 - 84, 4, 84, 20);
    // 24/12 : dans la fenetre de droite (etroite), une seule colonne de cartes
    const int nc = getWidth() < 640 ? 1 : 2;
    const int rangs = nc == 1 ? std::max (2, nbVu) : (nbVu > 4 ? 3 : 2);
    const int w = (getWidth() - 24 - 12 * (nc - 1)) / nc, h = juce::jmin (nc == 1 ? 150 : 1000, (getHeight() - 30 - 8 - 6 * (rangs - 1)) / rangs);
    for (int i = 0; i < maxAffichees; ++i)
        cartes[(size_t) i]->setBounds (12 + (i % nc) * (w + 12), 30 + (i / nc) * (h + 6), w, h);
}

PanneauCourbes::Carte::Carte (PanneauCourbes& p, int indice) : panneau (p), i (indice)
{
    using namespace dds::courbes;
    for (int k = 0; k < nbParams; ++k)
        param.addItem (fr (NOMS_PARAM[k]), k + 1);
    for (int k = 0; k < nbFormes; ++k)
        forme.addItem (fr (NOMS_FORME[k]), k + 1);
    cible.setTooltip (fr ("À qui parle la courbe : une piste, ou un groupe de pistes."));
    if (panneau.processor.sons() != nullptr)
    {
        // les courbes bougent les sons : pas de CC, le dernier choix prend la macro que l'on veut
        param.changeItemText (effet + 1, fr ("Réverbe"));
        param.changeItemText (ccLibre + 1, fr ("Macro au choix"));
    }
    param.setTooltip (fr ("Ce que la courbe règle. Pitch : les notes sont transposées (ou le CC de hauteur de la piste). Les autres : un CC."));
    forme.setTooltip (fr ("Forme : rampe sur le cycle, LFO, pas par temps, suit les accents, souffle (monte dans les fills et les silences), ou dessin au crayon."));
    verrou.setTooltip (fr ("Verrouiller : la mutation et le changement de style gardent cette courbe."));
    de.setTooltip (fr ("Nouvelle courbe au dé (même piste, même paramètre)."));
    croix.setTooltip (fr ("Supprimer la courbe."));
    on.setButtonText ("On");
    on.setTooltip (fr ("Allumer ou éteindre la courbe (éteinte : rien n'est envoyé)."));
    on.setClickingTogglesState (true);
    setTooltip (fr ("Crayon : glisser sur la courbe pour la dessiner. Maj : une ligne droite. Alt : une valeur par temps. Clic droit : ranger ou charger dans la bibliothèque."));
    for (auto* cb : { &cible, &param, &forme })
        addAndMakeVisible (*cb);
    for (juce::Button* b : { (juce::Button*) &verrou, (juce::Button*) &de, (juce::Button*) &croix, (juce::Button*) &on })
        addAndMakeVisible (*b);
    // 0.37 (Zomban) : le nom du parametre que la courbe pilote dans le synthe ou le kit, ecrit sur le trace
    nom.setTextToShowWhenEmpty (fr ("vers…"), colours::dim);
    nom.setFont (droz::ui::body (12.0f));
    nom.setIndents (6, 4);
    nom.setColour (juce::TextEditor::outlineColourId, colours::line);
    nom.setColour (juce::TextEditor::focusedOutlineColourId, colours::line);
    nom.setInputRestrictions (40);
    nom.setSelectAllWhenFocused (true);
    nom.setTooltip (fr ("Le paramètre que cette courbe pilote dans la cible (un filtre, une macro…). Le plugin ne voit pas le mapping de l'hôte : écris-le ici, il est gardé avec le projet."));
    nom.onTextChange = [this] { panneau.processor.nomsCourbes[(size_t) i] = nom.getText().trim(); };
    nom.onReturnKey = [this] { unfocusAllComponents(); };
    addChildComponent (nom);
    nom.setVisible (panneau.processor.sons() == nullptr);

    const auto courbe = [this] { return panneau.processor.courbes().c[i]; };
    cible.onChange = [this, courbe] {
        auto c = courbe();
        const int id = cible.getSelectedId();
        if (id <= 0 || id - 1 == c.cible)
            return;
        c.cible = static_cast<uint8_t> (id - 1);
        panneau.processor.modifierCourbe (i, c);
        panneau.maj();
    };
    param.onChange = [this, courbe] {
        auto c = courbe();
        const int id = param.getSelectedId();
        if (id <= 0 || id - 1 == c.par)
            return;
        // newCC du prototype : nouveau parametre, meme graine ; le dessin reste un dessin
        auto n = dds::courbes::nouvelle (static_cast<uint8_t> (id - 1), c.cible, c.sd, c.forme == dds::courbes::dessin ? -1 : c.forme);
        if (c.forme == dds::courbes::dessin)
        {
            n.forme = dds::courbes::dessin;
            n.nbPts = c.nbPts;
            std::copy (std::begin (c.pts), std::end (c.pts), std::begin (n.pts));
        }
        n.on = c.on;
        n.verrou = c.verrou;
        panneau.processor.modifierCourbe (i, n);
        panneau.maj();
    };
    forme.onChange = [this, courbe] {
        auto c = courbe();
        const int id = forme.getSelectedId();
        if (id <= 0 || id - 1 == c.forme)
            return;
        if (id - 1 == dds::courbes::dessin && c.nbPts == 0)
        {
            panneau.processor.debutGeste();
            panneau.processor.dessinerCourbe (i);
        }
        else
        {
            c.forme = static_cast<uint8_t> (id - 1);
            panneau.processor.modifierCourbe (i, c);
        }
        panneau.maj();
    };
    verrou.onClick = [this, courbe] {
        auto c = courbe();
        c.verrou = c.verrou ? 0 : 1;
        panneau.processor.modifierCourbe (i, c);
        panneau.maj();
    };
    on.onClick = [this, courbe] {
        auto c = courbe();
        c.on = on.getToggleState() ? 1 : 0;
        panneau.processor.modifierCourbe (i, c);
        panneau.maj();
    };
    de.onClick = [this] {
        panneau.processor.courbeAuDe (i);
        panneau.maj();
    };
    croix.onClick = [this] {
        panneau.processor.supprimerCourbe (i);
        panneau.maj();
    };
}

void PanneauCourbes::Carte::majControles()
{
    using namespace dds::courbes;
    const auto& c = panneau.processor.courbes().c[i];
    cible.clear (juce::dontSendNotification);
    cible.addSectionHeading (fr ("Groupes"));
    for (int k = 0; k < nbGroupes; ++k)
        cible.addItem (fr (NOMS_GROUPE[k]), k + 1);
    cible.addSectionHeading (fr ("Pistes"));
    for (int v = 0; v < panneau.processor.nbPistesActives(); ++v)
        cible.addItem (panneau.processor.nomPiste (v), ciblePiste + v + 1);
    cible.setSelectedId (c.cible + 1, juce::dontSendNotification);
    param.setSelectedId (c.par + 1, juce::dontSendNotification);
    forme.setSelectedId (c.forme + 1, juce::dontSendNotification);
    verrou.setToggleState (c.verrou != 0, juce::dontSendNotification);
    on.setToggleState (c.on != 0, juce::dontSendNotification);
    if (! nom.hasKeyboardFocus (true))
        nom.setText (panneau.processor.nomsCourbes[(size_t) i], juce::dontSendNotification);
    repaint();
}

juce::Rectangle<float> PanneauCourbes::Carte::zoneTrace() const
{
    // 5 ou 6 courbes : cartes basses, les quatre boutons en ligne a droite du trace
    const float droite = getHeight() < 64 ? 102.0f : 56.0f;
    return juce::Rectangle<float> (0.0f, 26.0f, (float) getWidth() - droite, (float) getHeight() - 26.0f);
}

juce::Rectangle<int> PanneauCourbes::Carte::zoneNombre() const { return { getWidth() - 50, 0, 50, 22 }; }

void PanneauCourbes::Carte::resized()
{
    const int w = getWidth();
    // 0.37 : le nom « vers… » entre la forme et le numero de CC
    const int wn = nom.isVisible() ? juce::jlimit (70, 130, (w - 14 - 50 - 12) / 4) : 0;
    const int wc = (w - 14 - 50 - 12 - wn - 4) / 3;
    cible.setBounds (14, 0, wc + 10, 22);
    param.setBounds (14 + wc + 14, 0, wc - 8, 22);
    const int xf = 14 + 2 * wc + 10, xn = w - 50 - 4 - wn;
    forme.setBounds (xf, 0, xn - 4 - xf, 22);
    nom.setBounds (xn, 0, wn, 22);
    const int y = 26, h = getHeight() - 26;
    if (getHeight() < 64)
    {
        const int x = w - 98;
        verrou.setBounds (x, y, 23, h);
        on.setBounds (x + 25, y, 26, h);
        de.setBounds (x + 53, y, 21, h);
        croix.setBounds (x + 76, y, 22, h);
        return;
    }
    const int x = w - 52;
    verrou.setBounds (x, y, 24, h / 2 - 1);
    on.setBounds (x + 26, y, 26, h / 2 - 1);
    de.setBounds (x, y + h / 2 + 1, 24, h / 2 - 1);
    croix.setBounds (x + 26, y + h / 2 + 1, 26, h / 2 - 1);
}

void PanneauCourbes::Carte::paint (juce::Graphics& g)
{
    const auto& c = panneau.processor.courbes().c[i];
    const auto col = couleursCourbes[i % 6];
    g.setColour (col);
    g.fillRoundedRectangle (0.0f, 7.0f, 8.0f, 8.0f, 2.0f);

    // nombre : CC (les autres) ou amplitude en demi-tons (pitch)
    {
        const auto z = zoneNombre().toFloat();
        fondBouton (g, z, false, isMouseOver() && z.contains (getMouseXYRelative().toFloat()));
        g.setColour (colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (c.par == dds::courbes::pitch ? fr ("±") + juce::String ((int) c.rng) : panneau.processor.sons() != nullptr ? (c.par == dds::courbes::ccLibre ? "M" + juce::String (c.cc % 12 + 1) : juce::String())
                                                         : "CC " + juce::String ((int) c.cc), z, juce::Justification::centred);
    }

    const auto t = zoneTrace();
    g.setColour (pal::cell);
    g.fillRoundedRectangle (t, 4.0f);
    const int N = panneau.N, T = 4 * N;
    g.setColour (juce::Colour (0xff1e2126));
    for (int k = 1; k < T; ++k)
        if (k % panneau.bt == 0 && k % N != 0)
            g.fillRect (t.getX() + std::round (k / (float) T * t.getWidth()), t.getY(), 1.0f, t.getHeight());
    g.setColour (juce::Colour (0xff2e333a));
    for (int b = 1; b < 4; ++b)
        g.fillRect (t.getX() + std::round (b / 4.0f * t.getWidth()), t.getY(), 2.0f, t.getHeight());
    if (c.par == dds::courbes::pitch)
    {
        g.setColour (juce::Colours::white.withAlpha (0.13f));
        g.fillRect (t.getX(), t.getCentreY(), t.getWidth(), 1.0f);
    }
    juce::Path p;
    const auto yDe = [&] (int v) { return t.getBottom() - 4.0f - (t.getHeight() - 8.0f) * v / 127.0f; };
    for (int k = 0; k < T; ++k)
    {
        const float y = yDe (dessine ? juce::roundToInt (127.0f * enCours.pts[juce::jmin<int> (k, enCours.nbPts - 1)]) : panneau.valeurs[i][k]);
        const float x0 = t.getX() + k / (float) T * t.getWidth(), x1 = t.getX() + (k + 1) / (float) T * t.getWidth();
        if (k == 0)
            p.startNewSubPath (x0, y);
        else
            p.lineTo (x0, y);
        p.lineTo (x1, y);
    }
    const float alpha = c.on ? 1.0f : 0.35f;
    auto rempli = p;
    rempli.lineTo (t.getRight(), t.getBottom());
    rempli.lineTo (t.getX(), t.getBottom());
    rempli.closeSubPath();
    g.setColour (col.withAlpha (0.12f * alpha));
    g.fillPath (rempli);
    g.setColour (col.withAlpha (alpha));
    g.strokePath (p, juce::PathStrokeType (2.0f));
}

void PanneauCourbes::Carte::peindre (int k, float v)
{
    // ccPaint du prototype : trait continu, ligne droite (Maj) ou une valeur par temps (Alt)
    auto* P = enCours.pts;
    const int bt = panneau.bt;
    if (ligne)
    {
        std::copy (std::begin (base.pts), std::end (base.pts), P);
        const int a = std::min (k0, k), b = std::max (k0, k);
        for (int j = a; j <= b; ++j)
        {
            const float f = b == a ? 1.0f : (j - k0) / (float) (k - k0 != 0 ? k - k0 : 1);
            P[j] = v0 + (v - v0) * juce::jlimit (0.0f, 1.0f, f);
        }
    }
    else
    {
        const int a = std::min (lk, k), b = std::max (lk, k);
        for (int j = a; j <= b; ++j)
        {
            const float f = b == a ? 1.0f : (j - lk) / (float) (k - lk);
            const float val = lv + (v - lv) * f;
            if (parTemps)
                for (int q = (j / bt) * bt; q < (j / bt) * bt + bt && q < enCours.nbPts; ++q)
                    P[q] = val;
            else
                P[j] = val;
        }
    }
    lk = k;
    lv = v;
    panneau.processor.modifierCourbe (i, enCours, false);
    repaint();
}

void PanneauCourbes::Carte::mouseDown (const juce::MouseEvent& e)
{
    panneau.processor.courbeVisee = i;
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addItem (1, fr ("Ranger cette courbe dans la bibliothèque"), (bool) panneau.rangerCourbe);
        m.addItem (2, fr ("Remplacer par une courbe de la bibliothèque…"), (bool) panneau.chargerCourbe);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp = juce::Component::SafePointer<Carte> (this)] (int r) {
            if (sp == nullptr)
                return;
            if (r == 1 && sp->panneau.rangerCourbe)
                sp->panneau.rangerCourbe (sp->i);
            else if (r == 2 && sp->panneau.chargerCourbe)
                sp->panneau.chargerCourbe (sp->i);
        });
        return;
    }
    if (zoneNombre().contains (e.getPosition()))
    {
        const auto& c = panneau.processor.courbes().c[i];
        surNombre = true;
        nombreDepart = c.par == dds::courbes::pitch ? c.rng : c.cc;
        panneau.processor.debutGeste();
        if (e.getNumberOfClicks() >= 2) // double-clic : valeur par defaut
        {
            auto n = c;
            if (c.par == dds::courbes::pitch)
                n.rng = 12;
            else
                n.cc = static_cast<uint8_t> (dds::courbes::CPAR[c.par].cc);
            panneau.processor.modifierCourbe (i, n, false);
            panneau.maj();
            surNombre = false;
        }
        return;
    }
    const auto t = zoneTrace();
    if (! t.contains (e.position))
        return;
    const int N = panneau.N, T = 4 * N;
    panneau.processor.debutGeste();
    auto c = panneau.processor.courbes().c[i];
    if (c.forme != dds::courbes::dessin || c.nbPts != T)
    {
        if (c.forme == dds::courbes::dessin && c.nbPts > 0)
        {
            float pts[4 * dds::maxPas];
            for (int k = 0; k < T; ++k)
                pts[k] = c.pts[std::min<int> (c.nbPts - 1, k * c.nbPts / T)];
            std::copy (pts, pts + T, c.pts);
            c.nbPts = static_cast<uint8_t> (T);
        }
        else
        {
            for (int k = 0; k < T; ++k)
                c.pts[k] = panneau.valeurs[i][k] / 127.0f;
            c.nbPts = static_cast<uint8_t> (T);
        }
        c.forme = dds::courbes::dessin;
    }
    enCours = base = c;
    dessine = true;
    ligne = e.mods.isShiftDown();
    parTemps = e.mods.isAltDown();
    const int k = juce::jlimit (0, T - 1, (int) std::floor ((e.position.x - t.getX()) / t.getWidth() * T));
    const float v = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - t.getY() - 2.0f) / (t.getHeight() - 4.0f));
    k0 = lk = k;
    v0 = lv = v;
    forme.setSelectedId (dds::courbes::dessin + 1, juce::dontSendNotification);
    peindre (k, v);
}

void PanneauCourbes::Carte::mouseDrag (const juce::MouseEvent& e)
{
    if (surNombre)
    {
        auto c = panneau.processor.courbes().c[i];
        const int d = -e.getDistanceFromDragStartY() / 4;
        if (c.par == dds::courbes::pitch)
            c.rng = static_cast<uint8_t> (juce::jlimit (1, 24, nombreDepart + d));
        else
            c.cc = static_cast<uint8_t> (juce::jlimit (0, 127, nombreDepart + d));
        panneau.processor.modifierCourbe (i, c, false);
        repaint();
        return;
    }
    if (! dessine)
        return;
    const auto t = zoneTrace();
    const int T = 4 * panneau.N;
    const int k = juce::jlimit (0, T - 1, (int) std::floor ((e.position.x - t.getX()) / t.getWidth() * T));
    const float v = juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - t.getY() - 2.0f) / (t.getHeight() - 4.0f));
    peindre (k, v);
}

void PanneauCourbes::Carte::mouseUp (const juce::MouseEvent&)
{
    surNombre = false;
    if (dessine)
    {
        dessine = false;
        panneau.maj();
    }
}

void PanneauCourbes::Carte::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! zoneNombre().contains (e.getPosition()) || w.deltaY == 0.0f)
        return;
    auto c = panneau.processor.courbes().c[i];
    const int d = w.deltaY > 0 ? 1 : -1;
    if (c.par == dds::courbes::pitch)
        c.rng = static_cast<uint8_t> (juce::jlimit (1, 24, c.rng + d));
    else
        c.cc = static_cast<uint8_t> (juce::jlimit (0, 127, c.cc + d));
    panneau.processor.modifierCourbe (i, c);
    repaint();
}

//==============================================================================
namespace
{
const char* const nomsDoseFill[9] = { "Snare", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" };
const char* const nomsDoseVar[4] = { "Ajouts", "Trou d'un temps", "Retraits", "Rolls et hauteur" };
} // namespace

PanneauDosage::PanneauDosage (PluginProcessor& p) : processor (p)
{
    fermerB.setButtonText (fr ("×"));
    fermerB.onClick = [this] {
        if (fermer)
            fermer();
    };
    addAndMakeVisible (fermerB);
    toutB.setButtonText (fr ("Tout à 100 %"));
    toutB.setTooltip (fr ("Revenir au dosage du style : chaque type à 100 %."));
    toutB.onClick = [this] {
        processor.dosagesParDefaut();
        maj();
    };
    addAndMakeVisible (toutB);
    auto preparer = [this] (Curseur& c, juce::Colour col, const juce::String& aide, std::function<void (int)> doser) {
        c.couleur = col;
        c.setRange (0.0, 200.0, 5.0);
        c.setDoubleClickReturnValue (true, 100.0);
        c.setTooltip (aide + fr (" 0 % : jamais, 100 % : comme le style, 200 % : deux fois plus souvent. Double-clic : 100 %."));
        c.onDragStart = [this] { processor.debutGeste(); };
        c.onValueChange = [this, &c, doser] {
            doser (juce::roundToInt (c.getValue()));
            repaint();
        };
        addAndMakeVisible (c);
    };
    for (int t = 0; t < 9; ++t)
        preparer (fills[(size_t) t], pal::fill, fr ("Part des fills « ") + fr (nomsDoseFill[t]) + fr (" » quand le type de fill est automatique."),
                  [this, t] (int v) { processor.doserFill (t, v); });
    for (int i = 0; i < 4; ++i)
        preparer (vars[(size_t) i], pal::variation, fr ("Variations : ") + fr (nomsDoseVar[i]) + ".",
                  [this, i] (int v) { processor.doserVar (i, v); });
    maj();
}

void PanneauDosage::maj()
{
    for (int t = 0; t < 9; ++t)
        fills[(size_t) t].setValue (processor.doseFill (t), juce::dontSendNotification);
    for (int i = 0; i < 4; ++i)
        vars[(size_t) i].setValue (processor.doseVar (i), juce::dontSendNotification);
    repaint();
}

void PanneauDosage::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (pal::boutonOnLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::text);
    g.drawText (fr ("DOSAGE DES FILLS ET VARIATIONS"), 14, 10, 260, 20, juce::Justification::centredLeft);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (pal::fill);
    g.drawText (fr ("TYPES DE FILL (MODE AUTO)"), 14, 38, 260, 14, juce::Justification::centredLeft);
    g.setColour (pal::variation);
    g.drawText (fr ("VARIATIONS"), 14, 56 + 9 * 24 + 8, 260, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (11.0f));
    auto ligne = [&] (const char* nom, int y, const Curseur& c) {
        g.setColour (colours::text);
        g.drawText (fr (nom), 14, y, 110, 22, juce::Justification::centredLeft);
        g.setColour (juce::roundToInt (c.getValue()) == 100 ? colours::dim : colours::accent);
        g.drawText (juce::String (juce::roundToInt (c.getValue())) + " %", getWidth() - 60, y, 46, 22, juce::Justification::centredRight);
    };
    for (int t = 0; t < 9; ++t)
        ligne (nomsDoseFill[t], 56 + t * 24, fills[(size_t) t]);
    for (int i = 0; i < 4; ++i)
        ligne (nomsDoseVar[i], 56 + 9 * 24 + 26 + i * 24, vars[(size_t) i]);
}

void PanneauDosage::resized()
{
    fermerB.setBounds (getWidth() - 36, 8, 24, 22);
    for (int t = 0; t < 9; ++t)
        fills[(size_t) t].setBounds (124, 56 + t * 24, getWidth() - 124 - 64, 22);
    for (int i = 0; i < 4; ++i)
        vars[(size_t) i].setBounds (124, 56 + 9 * 24 + 26 + i * 24, getWidth() - 124 - 64, 22);
    toutB.setBounds (14, getHeight() - 34, 120, 24);
}

PanneauPreferences::PanneauPreferences (PluginProcessor& p) : processor (p)
{
    auto& apvts = processor.apvts;
    fermerB.setButtonText (fr ("×"));
    fermerB.onClick = [this] {
        if (fermer)
            fermer();
    };
    addAndMakeVisible (fermerB);
    canal.setTooltip (fr ("Canal MIDI de sortie (10 = batterie General MIDI). Une note par piste (kick 36, snare 38, charley 42...). "
                          "Ableton : piste du drum rack, MIDI From = cette piste, puis « Droz Drum Sequencer ». Double-clic : 10."));
    canalAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "canal", canal);
    canal.setDoubleClickReturnValue (true, 10.0);
    addAndMakeVisible (canal);
    ecoute.setButtonText (fr ("Écoute"));
    ecoute.setClickingTogglesState (true);
    ecoute.setTooltip (fr ("Écoute : une batterie d'esquisse joue le groove, pour l'entendre sans drum rack."));
    ecouteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "ecoute", ecoute);
    addAndMakeVisible (ecoute);
    volume.setTooltip (fr ("Volume du son d'écoute (batterie d'esquisse). Double-clic : -12 dB."));
    volume.setTextValueSuffix (" dB");
    volumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "volume_ecoute", volume);
    volume.setDoubleClickReturnValue (true, -12.0);
    addAndMakeVisible (volume);
    canalCommandes.setTooltip (fr ("Canal des commandes : notes MIDI reçues sur ce canal. 36 à 51 = les 16 mémoires de la banque affichée, "
                                   "52 = Régénérer, 53 = Drop, 54 = Freeze. 0 = aucune commande. Double-clic : 16."));
    commandesAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "canal_commandes", canalCommandes);
    canalCommandes.setDoubleClickReturnValue (true, 16.0);
    addAndMakeVisible (canalCommandes);
    preparerRegles (processor, regles, false);
    if (processor.sons() == nullptr) // dans la Drum Machine : l'onglet Regles
        for (auto& b : regles)
            addAndMakeVisible (b);
    suitCosmogony.setButtonText (fr ("Suivre le drop de Cosmogony"));
    suitCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    suitCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    suitCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    suitCosmogony.setTooltip (fr ("Quand Cosmogony lance un drop, le Drum Sequencer fait le sien : même montée, même respiration, "
                                  "même intensité, impact sur la même mesure. Sans Cosmogony, rien ne change. Gardé dans le projet."));
    suitCosmogony.setToggleState (processor.suitCosmogony.load(), juce::dontSendNotification);
    suitCosmogony.onClick = [this] { processor.suitCosmogony = suitCosmogony.getToggleState(); };
    addAndMakeVisible (suitCosmogony);
    vieCosmogony.setButtonText (fr ("L'énergie de Cosmogony règle la Vie"));
    vieCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    vieCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    vieCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    vieCosmogony.setTooltip (fr ("L'énergie des bus batterie de Cosmogony (1 kick et snare, 3 hats, 4 percs) pousse ou retient "
                                 "la Vie, par paliers de 25 %, au début d'une mesure. Énergie au milieu = ta Vie telle quelle. "
                                 "Le Freeze bloque aussi ce changement. Gardé dans le projet."));
    vieCosmogony.setToggleState (processor.vieCosmogony.load(), juce::dontSendNotification);
    vieCosmogony.onClick = [this] { processor.vieCosmogony = vieCosmogony.getToggleState(); };
    addAndMakeVisible (vieCosmogony);
    tonaliteCosmogony.setButtonText (fr ("Kick, snare et percs suivent la tonalité"));
    tonaliteCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    tonaliteCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    tonaliteCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    tonaliteCosmogony.setTooltip (fr ("Le kick, la snare et les percussions s'accordent sur la tonique de Cosmogony par leur CC de hauteur "
                                      "(102 et plus, réglable par piste ; 64 = pas de changement). La note MIDI ne bouge jamais : elle choisit "
                                      "l'élément du kit. Sons supposés accordés en do, au plus ±6 demi-tons. Les hats ne bougent pas. "
                                      "Gardé dans le projet."));
    tonaliteCosmogony.setToggleState (processor.tonaliteCosmogony.load(), juce::dontSendNotification);
    tonaliteCosmogony.onClick = [this] { processor.tonaliteCosmogony = tonaliteCosmogony.getToggleState(); };
    addAndMakeVisible (tonaliteCosmogony);
    snapshotsCosmogony.setButtonText (fr ("Les snapshots de Cosmogony rappellent mes mémoires"));
    snapshotsCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    snapshotsCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    snapshotsCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    snapshotsCosmogony.setTooltip (fr ("Le snapshot 3 de la Galaxy 1 rappelle la mémoire A3, celui de la Galaxy 2 la mémoire B3, etc. "
                                       "Il tombe au moment choisi par Cosmogony (sa quantification ou l'impact), pas à ta bascule. "
                                       "Case vide : rien ne change. Gardé dans le projet."));
    snapshotsCosmogony.setToggleState (processor.snapshotsCosmogony.load(), juce::dontSendNotification);
    snapshotsCosmogony.onClick = [this] { processor.snapshotsCosmogony = snapshotsCosmogony.getToggleState(); };
    addAndMakeVisible (snapshotsCosmogony);
    jeuCosmogony.setButtonText (fr ("Le jeu de Cosmogony règle style, swing, groove, gestes"));
    jeuCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    jeuCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    jeuCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    jeuCosmogony.setTooltip (fr ("Ce que tu bouges dans Cosmogony arrive ici : style (sauf « Chacun le sien »), swing, humain, groove, "
                                 "et densité, complexité, symétrie (moyenne des bus 1, 3 et 4). Seul ce qui change est recopié : "
                                 "tu peux retoucher ici, ta valeur tient jusqu'au prochain mouvement de Cosmogony. "
                                 "« Garder partout » dans Cosmogony range aussi l'état dans la mémoire de la même case. Gardé dans le projet."));
    jeuCosmogony.setToggleState (processor.jeuCosmogony.load(), juce::dontSendNotification);
    jeuCosmogony.onClick = [this] { processor.jeuCosmogony = jeuCosmogony.getToggleState(); };
    addAndMakeVisible (jeuCosmogony);
    claveCosmogony.setButtonText (fr ("Suivre la clave imposée par Cosmogony"));
    claveCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    claveCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    claveCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    claveCosmogony.setTooltip (fr ("Quand Cosmogony impose une clave au morceau, elle remplace celle du Drum Sequencer (Jeu > Clave affiche "
                                   "« Cosmogony »). Le Drum Sequencer publie toujours la sienne pour Orbiter et les autres. Gardé dans le projet."));
    claveCosmogony.setToggleState (processor.suitClaveCosmogony.load(), juce::dontSendNotification);
    claveCosmogony.onClick = [this] { processor.suitClaveCosmogony = claveCosmogony.getToggleState(); };
    addAndMakeVisible (claveCosmogony);
    effetsCosmoB.setButtonText (fr ("Effets FX1 à FX8 de Cosmogony…"));
    effetsCosmoB.setTooltip (fr ("Chaque effet de Cosmogony (FX1 à FX8, zone Entrer) déclenche ici une action tant qu'il est allumé : "
                                 "Freeze, Half-time, Double-time, ou couper un groupe. À l'extinction, tout revient comme avant "
                                 "(un Freeze ou une coupure mis à la main reste). Gardé dans le projet."));
    effetsCosmoB.onClick = [this] { menuEffets(); };
    addAndMakeVisible (effetsCosmoB);
    tailleBox.addItemList ({ "75 %", "100 %", "125 %", "150 %" }, 1);
    tailleBox.setTooltip (fr ("Taille de la fenêtre (on peut aussi tirer le coin). Gardée dans le projet."));
    tailleBox.setTextWhenNothingSelected (fr ("Taille de la fenêtre"));
    tailleBox.onChange = [this] {
        static const int P[] = { 75, 100, 125, 150 };
        const int i = tailleBox.getSelectedItemIndex();
        if (i >= 0 && changerTaille)
            changerTaille (P[i]);
    };
    addAndMakeVisible (tailleBox);
    modsFillsBox.addItemList ({ fr ("Par Boson (sons Droz)"), fr ("En MIDI (note, CC 72 decay, CC 76 Haas)"), fr ("Éteint") }, 1);
    modsFillsBox.setSelectedItemIndex (juce::jlimit (0, 2, processor.sortieModsFills.load()), juce::dontSendNotification);
    modsFillsBox.setTooltip (fr ("Pendant un fill, pitch, decay et effet Haas bougent (comme Patafill). Par Boson (défaut) : "
                                 "les sons Droz les reçoivent, les notes MIDI ne changent pas. En MIDI : la note est transposée, "
                                 "le decay part sur le CC 72 et le Haas sur le CC 76 (64 = au centre), remis à 64 après le fill. Gardé dans le projet."));
    modsFillsBox.onChange = [this] { processor.sortieModsFills = modsFillsBox.getSelectedItemIndex(); };
    addAndMakeVisible (modsFillsBox);
    // 0.24 (Zomban) : carte de notes pour un kit qui ne range pas ses sons en GM (Addictive Drums 2...)
    for (int c = 0; c < (int) dds::Carte::nb; ++c)
        carteBox.addItem (fr (dds::nomCarte (static_cast<dds::Carte> (c))), c + 1);
    carteBox.setSelectedId (processor.carteNotes.load() + 1, juce::dontSendNotification);
    carteBox.setTooltip (fr ("Carte de notes : les notes de toutes les pistes pour ce kit (GM par défaut, ou Addictive Drums 2). "
                             "La note choisie à la main dans l'engrenage d'une piste passe devant."));
    carteBox.onChange = [this] { processor.carteNotes = juce::jmax (0, carteBox.getSelectedId() - 1); };
    addAndMakeVisible (carteBox);
    if (processor.sons() != nullptr) // les sons sont dans le plugin : ni carte de notes, ni batterie d'esquisse
        for (juce::Component* k : { (juce::Component*) &carteBox, (juce::Component*) &modsFillsBox, (juce::Component*) &ecoute, (juce::Component*) &volume, (juce::Component*) &tonaliteCosmogony })
            k->setVisible (false);
    visiteB.setButtonText (fr ("Revoir la visite guidée"));
    visiteB.setTooltip (fr ("Les 6 premiers gestes : choisir, écouter, régénérer, jouer, ranger, glisser."));
    visiteB.onClick = [this] {
        if (revoirVisite)
            revoirVisite();
    };
    addAndMakeVisible (visiteB);
}

void PanneauPreferences::menuEffets()
{
    juce::PopupMenu m;
    for (int i = 0; i < 8; ++i)
    {
        juce::PopupMenu sous;
        const int actuelle = processor.actionsEffets[(size_t) i].load();
        for (int a = 0; a < (int) PluginProcessor::ActionEffet::nb; ++a)
            sous.addItem (1 + i * 16 + a, fr (PluginProcessor::nomActionEffet (a)), true, a == actuelle);
        m.addSubMenu ("FX" + juce::String (i + 1) + fr (" : ") + fr (PluginProcessor::nomActionEffet (actuelle)), sous);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&effetsCosmoB), [this] (int r) {
        if (r <= 0)
            return;
        const int i = (r - 1) / 16, a = (r - 1) % 16;
        if (i < 8 && a < (int) PluginProcessor::ActionEffet::nb)
            processor.actionsEffets[(size_t) i] = (uint8_t) a;
    });
}

void PanneauPreferences::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (pal::boutonOnLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::text);
    g.drawText (fr ("PRÉFÉRENCES"), 14, 10, 200, 20, juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("SORTIE MIDI", 14, 40, 200, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (11.0f));
    g.drawText ("Canal", 14, 58, 56, 24, juce::Justification::centredLeft);
    g.drawText ("Commandes", 14, 86, 70, 24, juce::Justification::centredLeft);
    if (processor.sons() == nullptr)
    {
        g.drawText ("Fills", 14, 114, 70, 24, juce::Justification::centredLeft);
        g.drawText ("Kit", 14, 142, 70, 24, juce::Justification::centredLeft);
    }
    g.setFont (droz::ui::caps (9.0f));
    if (processor.sons() != nullptr)
    {
        // 02/01/2027 : ni son d'ecoute (les sons sont la), ni regles (elles ont leur onglet)
        g.drawText (fr ("FENÊTRE"), 14, 120, 200, 14, juce::Justification::centredLeft);
        g.drawText ("COSMOGONY", 14, 210, 200, 14, juce::Justification::centredLeft);
        return;
    }
    g.drawText (fr ("SON D'ÉCOUTE"), 14, 176, 200, 14, juce::Justification::centredLeft);
    g.drawText (fr ("FENÊTRE"), 14, 228, 200, 14, juce::Justification::centredLeft);
    g.drawText (fr ("MES RÈGLES"), 14, 308, 200, 14, juce::Justification::centredLeft);
    g.drawText ("COSMOGONY", 14, 552, 200, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (10.0f));
    g.drawText (fr ("tous les styles, notes générées seulement"), 100, 280, getWidth() - 114, 14, juce::Justification::centredLeft);
}
void PanneauPreferences::resized()
{
    fermerB.setBounds (getWidth() - 36, 8, 24, 22);
    canal.setBounds (86, 58, getWidth() - 100, 24);
    canalCommandes.setBounds (86, 86, getWidth() - 100, 24);
    if (processor.sons() != nullptr)
    {
        tailleBox.setBounds (14, 138, getWidth() - 28, 24);
        visiteB.setBounds (14, 168, getWidth() - 28, 24);
        int y = 228;
        for (auto* b : { &suitCosmogony, &vieCosmogony, &snapshotsCosmogony, &jeuCosmogony, &claveCosmogony })
        {
            b->setBounds (10, y, getWidth() - 20, 22);
            y += 22;
        }
        effetsCosmoB.setBounds (14, y + 6, getWidth() - 28, 24);
        return;
    }
    modsFillsBox.setBounds (86, 114, getWidth() - 100, 24);
    carteBox.setBounds (86, 142, getWidth() - 100, 24);
    ecoute.setBounds (14, 194, 80, 24);
    volume.setBounds (102, 194, getWidth() - 116, 24);
    tailleBox.setBounds (14, 246, getWidth() - 28, 24);
    visiteB.setBounds (14, 276, getWidth() - 28, 24);
    for (int i = 0; i < dds::regles::nb; ++i)
        regles[(size_t) i].setBounds (10, 326 + i * 22, getWidth() - 20, 22);
    suitCosmogony.setBounds (10, 568, getWidth() - 20, 22);
    vieCosmogony.setBounds (10, 590, getWidth() - 20, 22);
    tonaliteCosmogony.setBounds (10, 612, getWidth() - 20, 22);
    snapshotsCosmogony.setBounds (10, 634, getWidth() - 20, 22);
    jeuCosmogony.setBounds (10, 656, getWidth() - 20, 22);
    claveCosmogony.setBounds (10, 678, getWidth() - 20, 22);
    effetsCosmoB.setBounds (14, 684, getWidth() - 28, 24);
}

//==============================================================================
Visite::Visite()
{
    setInterceptsMouseClicks (true, true);
    passer.setButtonText ("Passer");
    passer.onClick = [this] { aller ((int) etapes.size()); };
    suivant.texteOff = suivant.bordOff = colours::accent;
    suivant.onClick = [this] { aller (etape + 1); };
    addAndMakeVisible (passer);
    addAndMakeVisible (suivant);
}

void Visite::demarrer (std::vector<Etape> e)
{
    etapes = std::move (e);
    setVisible (true);
    toFront (false);
    aller (0);
}

void Visite::aller (int i)
{
    etape = i;
    if (etape >= (int) etapes.size())
    {
        setVisible (false);
        if (fini)
            fini();
        return;
    }
    if (etapes[(size_t) etape].avant)
        etapes[(size_t) etape].avant();
    suivant.setButtonText (etape == (int) etapes.size() - 1 ? "Terminer" : "Suivant");
    resized();
    repaint();
}

juce::Rectangle<int> Visite::bulle() const
{
    if (etape < 0 || etape >= (int) etapes.size())
        return {};
    const auto c = etapes[(size_t) etape].cible;
    const int w = 316, h = 112;
    const int x = juce::jlimit (8, getWidth() - w - 8, c.getX());
    const int y = c.getBottom() + 10 + h < getHeight() ? c.getBottom() + 10 : c.getY() - 10 - h;
    return { x, y, w, h };
}

void Visite::resized()
{
    const auto b = bulle();
    suivant.setBounds (b.getRight() - 96, b.getBottom() - 34, 84, 24);
    passer.setBounds (b.getRight() - 186, b.getBottom() - 34, 84, 24);
}

void Visite::paint (juce::Graphics& g)
{
    if (etape < 0 || etape >= (int) etapes.size())
        return;
    const auto& e = etapes[(size_t) etape];
    const auto c = e.cible.toFloat().expanded (4.0f);
    g.setColour (colours::accent.withAlpha (0.18f));
    g.drawRoundedRectangle (c.expanded (3.0f), 7.0f, 5.0f);
    g.setColour (colours::accent);
    g.drawRoundedRectangle (c, 6.0f, 1.5f);
    const auto b = bulle().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (b.translated (0.0f, 3.0f), 6.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (colours::accent);
    g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.drawText (e.titre, b.reduced (14.0f, 10.0f).removeFromTop (16.0f), juce::Justification::centredLeft);
    juce::AttributedString as;
    as.append (e.texte, droz::ui::body (11.5f), colours::text);
    as.setWordWrap (juce::AttributedString::byWord);
    as.setLineSpacing (2.0f);
    juce::TextLayout tl;
    const auto zt = b.reduced (14.0f, 0.0f).withTrimmedTop (32.0f).withTrimmedBottom (40.0f);
    tl.createLayout (as, zt.getWidth());
    tl.draw (g, zt);
}

//==============================================================================
void Icone::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto r = getLocalBounds().toFloat();
    fondBouton (g, r, false, over && isEnabled());
    const auto c = r.withSizeKeepingCentre (14.0f, 12.0f);
    juce::Path p;
    if (versLaDroite)
    {
        p.addCentredArc (c.getCentreX(), c.getBottom(), 6.0f, 7.0f, 0.0f, -juce::MathConstants<float>::halfPi * 0.95f, juce::MathConstants<float>::halfPi * 0.6f, true);
    }
    else
    {
        p.addCentredArc (c.getCentreX(), c.getBottom(), 6.0f, 7.0f, 0.0f, juce::MathConstants<float>::halfPi * 0.95f, -juce::MathConstants<float>::halfPi * 0.6f, true);
    }
    g.setColour (isEnabled() ? (over ? colours::text : colours::dim) : colours::line);
    g.strokePath (p, juce::PathStrokeType (1.6f));
    const float sx = versLaDroite ? c.getCentreX() + 6.0f * std::sin (-juce::MathConstants<float>::halfPi * 0.95f + juce::MathConstants<float>::halfPi) : 0.0f;
    juce::ignoreUnused (sx);
    // pointe de fleche au bout de l'arc
    const float bout = versLaDroite ? juce::MathConstants<float>::halfPi * 0.6f : -juce::MathConstants<float>::halfPi * 0.6f;
    const juce::Point<float> q (c.getCentreX() + 6.0f * std::sin (bout), c.getBottom() - 7.0f * std::cos (bout));
    juce::Path pointe;
    const float d = versLaDroite ? 1.0f : -1.0f;
    pointe.addTriangle (q.x + d * 3.0f, q.y + 1.0f, q.x - d * 2.0f, q.y - 3.0f, q.x - d * 1.0f, q.y + 4.0f);
    g.fillPath (pointe);
}

//==============================================================================
// 0.22 (Zomban) : la nouvelle facade. Tuiles des roles, pads de jeu au choix, « Avant », onglets Structure et Interactions.
namespace
{
int groupeDuRole (int ro)
{
    return ro == dds::roles::accompagnement ? 1 : ((ro == dds::roles::clave || ro == dds::roles::reponse) ? 2 : 0);
}
const char* nomCourtRole (int ro)
{
    static const char* n[] = { "", "Pouls", "Backbeat", "Clave", "Réponse", "Accomp.", "Libre" };
    return n[ro >= 0 && ro <= 6 ? ro : 0];
}
void puce (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, bool survol, juce::Colour couleurOn = colours::accent)
{
    g.setColour (on ? couleurOn.withAlpha (0.18f) : juce::Colours::transparentBlack);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on ? couleurOn : (survol ? pal::survol : pal::bouton));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (on ? couleurOn : (survol ? colours::text : colours::text.withAlpha (0.85f)));
    g.setFont (droz::ui::caps (8.5f));
    g.drawText (droz::ui::upper (t), r, juce::Justification::centred, true);
}
} // namespace

//------------------------------------------------------------------------------ TuilesRoles
juce::Rectangle<int> TuilesRoles::tuile (int i) const
{
    const int w = (getWidth() - 4 * 6) / 5;
    return { i * (w + 6), 0, w, getHeight() };
}

juce::Rectangle<int> TuilesRoles::rect (int i, Zone z) const
{
    const auto t = tuile (i).reduced (8, 6);
    const int y = t.getY();
    switch (z)
    {
        case Zone::solo: return { t.getRight() - 16, y, 16, 16 };
        case Zone::muet: return { t.getRight() - 34, y, 16, 16 };
        case Zone::de: return { t.getRight() - 52, y, 16, 16 };
        case Zone::reglages: return processor.sons() != nullptr ? juce::Rectangle<int>() : juce::Rectangle<int> { t.getRight() - 88, y, 16, 16 }; // Drum Machine : tout est dans l'onglet Roles
        case Zone::choix: return { t.getX(), y + 38, t.getWidth(), juce::jmax (8, t.getHeight() - 38) }; // 24/12 : la miniature ouvre la bibliotheque
        case Zone::rang: return {}; // 25/12 (Zomban) : le rang n'est plus montre (il reste interne)
        // 24/12 (Zomban : gagner de la place) : tuile compacte, style et lien sur la ligne des pistes
        case Zone::style: return { t.getRight() - (processor.sons() != nullptr ? 84 : 112), y + 19, processor.sons() != nullptr ? 84 : 66, 17 };
        case Zone::lien: return processor.sons() != nullptr ? juce::Rectangle<int> { t.getRight() - 74, y - 1, 18, 18 } : juce::Rectangle<int> { t.getRight() - 42, y + 19, 42, 17 };
        case Zone::clave: return { t.getX(), y + 19, t.getWidth() - (processor.sons() != nullptr ? 88 : 116), 17 };
        default: return {};
    }
}

TuilesRoles::Zone TuilesRoles::sous (juce::Point<int> p, int& i) const
{
    for (i = 0; i < 5; ++i)
        if (tuile (i).contains (p))
        {
            for (auto z : { Zone::rang, Zone::reglages, Zone::de, Zone::choix, Zone::muet, Zone::solo, Zone::style, Zone::lien })
                if (rect (i, z).contains (p))
                    return z;
            if (i == 2 && rect (i, Zone::clave).contains (p))
                return Zone::clave;
            return Zone::aucune;
        }
    i = -1;
    return Zone::aucune;
}

void TuilesRoles::calculer()
{
    rVu = processor.reglages();
    versionVue = processor.versionEditionsUI();
    dds::generer (rVu, a, b, &processor.editions());
    kit = dds::kitDe (rVu);
}

void TuilesRoles::paint (juce::Graphics& g)
{
    const auto r = processor.reglages();
    if (versionVue != processor.versionEditionsUI() || std::memcmp (&r, &rVu, sizeof (r)) != 0)
        calculer();
    const auto souris = getMouseXYRelative();
    const int nbV = processor.nbPistesActives();
    const int N = rVu.pas >= 2 && rVu.pas <= dds::maxPas ? rVu.pas : 16;
    const auto& st = processor.structure();
    for (int i = 0; i < 5; ++i)
    {
        const int ro = i + 1;
        const auto t = tuile (i).toFloat();
        const int p0 = processor.sons() != nullptr ? processor.premierePisteDuRole (ro) : -1;
        const auto col = p0 >= 0 ? grille.couleurDe (p0) : processor.sons() != nullptr ? colours::dim : pal::couleurRole (ro);
        const bool clave = ro == dds::roles::clave;
        g.setColour (colours::panel);
        g.fillRoundedRectangle (t, 4.0f);
        g.setColour (clave ? colours::accent : colours::line);
        g.drawRoundedRectangle (t.reduced (0.5f), 4.0f, 1.0f);
        const auto in = tuile (i).reduced (8, 6);
        const bool ici = processor.sons() != nullptr;
        if (ici) // la couleur dit le son, l'icone le role
            droz::reperes::dessinerRole (g, juce::Rectangle<int> (in.getX(), in.getY(), 16, 16).toFloat(), ro, colours::text);
        g.setColour (ici ? colours::text : col);
        g.setFont (droz::ui::caps (9.5f));
        g.drawText (droz::ui::upper (fr (nomCourtRole (ro))), in.getX() + (ici ? 22 : 0), in.getY(), in.getWidth() - (ici ? 98 : 118), 16, juce::Justification::centredLeft, true);
        // rang, ⚙, de, M, S
        {
            const bool muet = processor.roleMuet (ro), solo = processor.roleSolo (ro);
            const auto ic = [&] (Zone z, const juce::String& txt, bool on, juce::Colour c) {
                const auto q = rect (i, z).toFloat();
                fondBouton (g, q, on, q.contains (souris.toFloat()));
                g.setColour (on ? c : colours::dim);
                g.setFont (droz::ui::caps (8.5f));
                g.drawText (txt, q, juce::Justification::centred);
            };
            ic (Zone::muet, "M", muet, juce::Colours::white);
            ic (Zone::solo, "S", solo, colours::accent);
            if (! ici)
                ic (Zone::reglages, {}, false, colours::dim);
            ic (Zone::de, {}, false, colours::dim);
            // engrenage et de dessines
            const auto cr = rect (i, Zone::reglages).toFloat().getCentre();
            g.setColour (colours::dim);
            if (! ici)
                g.drawEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (cr), 1.3f);
            for (int k = ici ? 6 : 0; k < 6; ++k)
            {
                const float an = k * juce::MathConstants<float>::pi / 3.0f;
                g.drawLine (cr.x + 3.5f * std::cos (an), cr.y + 3.5f * std::sin (an), cr.x + 5.5f * std::cos (an), cr.y + 5.5f * std::sin (an), 1.3f);
            }
            droz::ui::dessinerDe (g, rect (i, Zone::de).toFloat().withSizeKeepingCentre (11.0f, 11.0f), colours::dim); // 24/12 : le de commun
        }
        {
            // 24/12 : la miniature est un bouton (bibliotheque du role)
            const auto zc = rect (i, Zone::choix).toFloat();
            if (zc.contains (getMouseXYRelative().toFloat()) && isMouseOver())
            {
                g.setColour (pal::survol);
                g.drawRoundedRectangle (zc.expanded (2.0f, 1.0f), 3.0f, 1.0f);
            }
        }
        // pistes du role
        juce::StringArray noms;
        bool masque[dds::maxPas] {};
        for (int v = 0; v < nbV; ++v)
            if (processor.roleEffectif (v) == ro)
            {
                noms.add (processor.nomPiste (v));
                for (int s = 0; s < N; ++s)
                    masque[s] = masque[s] || a.pistes[v].pas[s].on;
            }
        if (clave)
        {
            // la clave : ses accents (ceux que le moteur suit), meme quand elle vit dans le kick et la snare
            const uint32_t acc = processor.claveJouee();
            for (int s = 0; s < N && s < 32; ++s)
                masque[s] = ((acc >> s) & 1u) != 0;
        }
        juce::String ligne2 = noms.isEmpty() ? fr ("aucune piste") : (noms.size() > 2 ? noms[0] + fr (" · ") + noms[1] + fr (" · +") + juce::String (noms.size() - 2) : noms.joinIntoString (fr (" · ")));
        if (clave)
        {
            const int mo = processor.claveModele();
            const int mEff = mo > 0 ? mo : processor.claveDuStyle();
            ligne2 = (noms.isEmpty() ? fr ("Kick + snare") : ligne2) + fr (" · ") + fr (dds::roles::modeles[juce::jlimit (0, dds::roles::nbModeles - 1, mEff)].nom) + fr (" ▾");
        }
        g.setColour (noms.isEmpty() ? colours::dim : colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (ligne2, in.getX(), in.getY() + 19, in.getWidth() - (ici ? 88 : 116), 17, juce::Justification::centredLeft, true);
        // mini-ligne des coups (mesure A)
        {
            const float y0 = (float) in.getY() + 40.0f, h = 8.0f, w = (float) in.getWidth() / N;
            for (int s = 0; s < N; ++s)
            {
                g.setColour (masque[s] ? col : colours::line);
                if (masque[s])
                    g.fillRoundedRectangle (in.getX() + s * w + 1.0f, y0, w - 2.0f, h, 1.5f);
                else
                    g.fillRect (in.getX() + s * w + 1.0f, y0 + h - 2.0f, w - 2.0f, 2.0f);
            }
        }
        // style du role (celui de son groupe) et lien
        {
            const auto rs = rect (i, Zone::style).toFloat();
            const int sg = processor.styleGroupe (groupeDuRole (ro));
            const juce::String nomSt = sg >= 0 ? ddsui::nomsStyles()[sg] : ddsui::nomsStyles()[juce::jlimit (0, ddsui::nomsStyles().size() - 1, static_cast<int> (processor.apvts.getRawParameterValue ("style")->load()))];
            g.setColour (rs.contains (souris.toFloat()) ? pal::survol : colours::line);
            g.drawRoundedRectangle (rs.reduced (0.5f), 3.0f, 1.0f);
            g.setColour (sg >= 0 ? colours::accent : colours::text);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (nomSt + fr (" ▾"), rs.reduced (5.0f, 0.0f), juce::Justification::centredLeft, true);
            const auto rl = rect (i, Zone::lien).toFloat();
            const bool lie = st.lien[i] != 0;
            g.setColour (lie ? (processor.lienEntendu (ro) ? colours::accent : colours::accent.withAlpha (0.55f)) : (rl.contains (souris.toFloat()) ? colours::text : colours::dim.withAlpha (0.6f)));
            if (ici)
                droz::reperes::dessinerRepere (g, rl.withSizeKeepingCentre (15.0f, 15.0f), droz::reperes::Repere::lien,
                                               lie || processor.swingGroupe (i) != 0 || processor.placeGroupe (i) != 0 ? colours::accent // un lien, un swing ou un placement a lui
                                               : rl.contains (souris.toFloat()) ? colours::text.withAlpha (1.0f) : colours::dim);
            else
                g.drawText (lie ? fr ("↔ ") + juce::String::fromUTF8 (st.lienNom[i]) : fr ("↔ lier"), rl, juce::Justification::centredRight, true);
        }
    }
}

juce::String TuilesRoles::getTooltip()
{
    int i = -1;
    switch (sous (getMouseXYRelative(), i))
    {
        case Zone::rang: return fr ("Rang du rôle : 1 = il mène (tous ses ornements), 5 = il suit (le plus simple). Clic : choisir.");
        case Zone::reglages: return fr ("Réglages du rôle : swing et placement, rang, fin de phrase.");
        case Zone::de: return fr ("Dé du rôle : nouvelles cellules pour ses pistes seulement, quantifié à la mesure suivante.");
        case Zone::choix: return fr ("Clic sur la miniature : la bibliothèque du rôle, pour choisir sa phrase parmi des aperçus (idées Droz ou mes phrases), au lieu du dé.");
        case Zone::muet: return fr ("Couper toutes les pistes du rôle.");
        case Zone::solo: return fr ("Solo du rôle : les autres se taisent.");
        case Zone::style: return fr ("Style de génération du rôle (partagé avec son groupe : kick + snare, hats, percus).");
        case Zone::clave: return fr ("La clave : celle du style ou un des 12 modèles.");
        case Zone::lien:
        {
            if (processor.sons() == nullptr)
                return fr ("Piste du live avec qui ce rôle joue (onglet Interactions).");
            const auto avec = juce::String::fromUTF8 (processor.structure().lienNom[juce::jlimit (0, 4, i)]);
            return fr ("Onglet Rôles : swing, placement, avec qui ce rôle joue, fin de phrase.") + (avec.isEmpty() ? juce::String() : fr (" En ce moment, il joue avec ") + avec + ".");
        }
        default: break;
    }
    return i >= 0 ? fr ("Glisser une piste (par son nom dans la grille, engrenage > Rôle) pour la changer de rôle.") : juce::String();
}

void TuilesRoles::mouseUp (const juce::MouseEvent& e)
{
    int i = -1;
    const auto z = sous (e.getPosition(), i);
    if (i < 0)
        return;
    const int ro = i + 1;
    const auto opts = juce::PopupMenu::Options().withTargetComponent (this).withMousePosition();
    switch (z)
    {
        case Zone::muet: processor.basculerMuetRole (ro); break;
        case Zone::solo: processor.basculerSoloRole (ro); break;
        case Zone::de:
            if (lancerDe)
                lancerDe (ro);
            break;
        case Zone::choix:
            if (ouvrirChoix)
                ouvrirChoix (ro);
            break;
        case Zone::rang:
        {
            juce::PopupMenu m;
            m.addSectionHeader (fr ("Rang de ce rôle"));
            static const char* noms[] = { "", "1 · il mène", "2 · second", "3 · accompagne", "4 · fond", "5 · suit" };
            const int actuel = dds::inter::rang (processor.structure(), ro);
            for (int k = 1; k <= 5; ++k)
                m.addItem (k, fr (noms[k]), true, k == actuel);
            m.showMenuAsync (opts, [this, garde = juce::Component::SafePointer<TuilesRoles> (this), i] (int r) {
                if (garde == nullptr)
                    return; // fenetre fermee avec le menu ouvert : le rappel part quand meme
                if (r >= 1 && r <= 5)
                    processor.modifierStructure ([i, r] (dds::Structure& s) { s.rang[i] = (uint8_t) r; });
                repaint();
            });
            return;
        }
        case Zone::reglages:
        {
            juce::PopupMenu m, fins;
            const int fa = dds::inter::fin (processor.structure(), ro);
            for (int f = 0; f < dds::inter::nbFins; ++f)
                fins.addItem (300 + f, fr (dds::inter::nomFin (f)), true, f == fa);
            m.addItem (1, fr ("Swing et placement…"));
            m.addSubMenu (fr ("Fin de phrase"), fins);
            m.addItem (2, fr ("Joue avec… (onglet Interactions)"));
            m.showMenuAsync (opts, [this, garde = juce::Component::SafePointer<TuilesRoles> (this), i, ro] (int r) {
                if (garde == nullptr)
                    return; // fenetre fermee avec le menu ouvert : le rappel part quand meme
                if (r == 1)
                    grille.menuSwingGroupe (groupeDuRole (ro));
                else if (r == 2 && ouvrirInteractions)
                    ouvrirInteractions();
                else if (r >= 300)
                    processor.modifierStructure ([i, r] (dds::Structure& s) { s.fin[i] = (uint8_t) (r - 300 + 1); });
                repaint();
            });
            return;
        }
        case Zone::style: grille.menuStyleGroupe (groupeDuRole (ro)); break;
        case Zone::lien:
            if (ouvrirInteractions)
                ouvrirInteractions();
            break;
        case Zone::clave:
        {
            juce::PopupMenu m;
            const int actuel = processor.claveModele();
            m.addItem (1, fr ("Du style (") + fr (dds::roles::modeles[juce::jlimit (0, dds::roles::nbModeles - 1, processor.claveDuStyle())].nom) + ")", true, actuel == 0);
            m.addSeparator();
            for (int k = 1; k < dds::roles::nbModeles; ++k)
                m.addItem (1 + k, fr (dds::roles::modeles[k].nom), true, actuel == k);
            m.showMenuAsync (opts, [this, garde = juce::Component::SafePointer<TuilesRoles> (this)] (int r) {
                if (garde == nullptr)
                    return; // fenetre fermee avec le menu ouvert : le rappel part quand meme
                if (r >= 1)
                    processor.reglerClaveModele (r - 1);
                repaint();
            });
            return;
        }
        default: break;
    }
    repaint();
}

//------------------------------------------------------------------------------ PadJeu
namespace
{
/** Les mots de la Drum Machine : le reglage Energie s'y appelle Frappe, comme dans Live, et Varier n'a plus qu'une Intensite. */
juce::String mots (const PluginProcessor& p, const char* t)
{
    auto s = fr (t);
    if (p.sons() == nullptr)
        return s;
    for (const auto& [de, vers] : { std::pair { "règle Amount (combien ça change) et Énergie (vers quel niveau)", "règle l'intensité (vers quel niveau)" },
                                    { "Règle Amount (1 à 5) et Énergie", "Règle l'intensité" },
                                    { "Amount dit combien le groove change (1 = il bouge à peine, 5 = tout neuf, courbes comprises), Énergie vers quel niveau.", "l'intensité dit vers quel niveau va le groove." },
                                    { "Règle les deux, puis", "Règle-la, puis" }, { "plus d'énergie (", "plus de frappe (" }, { "et énergie (accents", "et frappe (accents" }, { "Énergie", "Frappe" } })
        s = s.replace (fr (de), fr (vers));
    return s;
}

const char* nomsPads[PadJeu::nbModes] = { "Forme", "Énergie", "Rolls (tenir)", "Densité", "Groove", "Son", "Clave" };
const char* axesPads[PadJeu::nbModes][2] = { { "Complexité", "Asymétrie" }, { "Densité", "Énergie" }, { "Vitesse", "Monte / descend" },
                                              { "Hats", "Percus" }, { "Swing", "Humain" }, { "Decay", "Hauteur" }, { "Influence", "Ornements" } };
} // namespace

PadJeu::PadJeu (PluginProcessor& p, int emplacement) : processor (p), place (emplacement)
{
    setRepaintsOnMouseActivity (true);
    for (int k = 0; k < nbModes; ++k)
        choix.addItem (fr (p.sons() != nullptr && k == 1 ? "Frappe" : nomsPads[k]), k + 1);
    choix.setTooltip (mots (p, "Choisir le pad : Forme, Énergie, Rolls (tenir le doigt), Densité des hats et percus, Groove, Son des coups, Clave."));
    choix.onChange = [this] {
        const int k = choix.getSelectedId() - 1;
        if (k >= 0 && k != mode())
            processor.modifierStructure ([this, k] (dds::Structure& s) {
                if (place == 0)
                    s.padA = (uint8_t) k;
                else if (place == 1)
                    s.padB = (uint8_t) k;
                else
                    (place == 2 ? s.padC : s.padD) = (uint8_t) (k + 1);
            });
        repaint();
    };
    addAndMakeVisible (choix);
    majChoix();
}

int PadJeu::mode() const noexcept
{
    const auto& s = processor.structure();
    if (place >= 2)
    {
        // 0.23 : pads 3 et 4 (0 = defaut : Rolls, puis Groove)
        const int m = place == 2 ? s.padC : s.padD;
        return m == 0 ? (place == 2 ? 2 : 4) : juce::jlimit (0, nbModes - 1, m - 1);
    }
    return juce::jlimit (0, nbModes - 1, (int) (place == 0 ? s.padA : s.padB));
}

void PadJeu::majChoix() { choix.setSelectedId (mode() + 1, juce::dontSendNotification); }

void PadJeu::resized() { choix.setBounds (0, 0, getWidth(), 22); }

juce::Rectangle<float> PadJeu::zone() const { return getLocalBounds().withTrimmedTop (26).toFloat().reduced (1.0f); }

void PadJeu::lire (float& x, float& y) const
{
    const auto prm = [this] (const char* id) { return processor.apvts.getParameter (id)->getValue(); };
    const auto& s = processor.structure();
    switch (mode())
    {
        case 0: x = prm ("complexite"); y = 1.0f - prm ("symetrie"); break;
        case 1: x = prm ("densite"); y = prm ("energie"); break;
        case 2: x = juce::jmax (0.0f, processor.padRollX.load()); y = processor.padRollY.load(); break;
        case 3: x = s.densHats / 100.0f; y = s.densPercs / 100.0f; break;
        case 4: x = prm ("swing"); y = prm ("humain"); break;
        case 5: x = s.sonDecay / 100.0f; y = (s.sonPitch + 12) / 24.0f; break;
        default: x = processor.claveDose() / 100.0f; y = prm ("variation"); break;
    }
}

void PadJeu::ecrire (float x, float y)
{
    const auto prm = [this] (const char* id, float v) { processor.apvts.getParameter (id)->setValueNotifyingHost (v); };
    switch (mode())
    {
        case 0: prm ("complexite", x); prm ("symetrie", 1.0f - y); break;
        case 1: prm ("densite", x); prm ("energie", y); break;
        case 2: processor.padRollX.store (x); processor.padRollY.store (y); break;
        case 3: processor.modifierStructure ([x, y] (dds::Structure& s) { s.densHats = (uint8_t) juce::roundToInt (x * 100.0f); s.densPercs = (uint8_t) juce::roundToInt (y * 100.0f); }); break;
        case 4: prm ("swing", x); prm ("humain", y); break;
        case 5: processor.modifierStructure ([x, y] (dds::Structure& s) { s.sonDecay = (uint8_t) juce::roundToInt (x * 100.0f); s.sonPitch = (int8_t) juce::roundToInt (y * 24.0f - 12.0f); }); break;
        default: processor.reglerClaveDose (juce::roundToInt (x * 100.0f)); prm ("variation", y); break;
    }
}

void PadJeu::paint (juce::Graphics& g)
{
    // 24/12 (homogeneisation) : le dessin du pad XY commun (fond, quadrillage, noms des axes, point lumineux) ;
    // la logique reste ici : 4 des 7 pads reglent autre chose que des parametres (rolls tenus, structure, clave)
    const auto z = zone();
    g.setColour (colours::background);
    g.fillRoundedRectangle (z, metrics::corner);
    g.setColour (colours::line.withAlpha (0.45f));
    for (int k = 1; k < 4; ++k)
    {
        g.fillRect (z.getX() + z.getWidth() * 0.25f * (float) k, z.getY(), 1.0f, z.getHeight());
        g.fillRect (z.getX(), z.getY() + z.getHeight() * 0.25f * (float) k, z.getWidth(), 1.0f);
    }
    g.setColour (isMouseOverOrDragging() ? colours::text.withAlpha (0.5f) : colours::line);
    g.drawRoundedRectangle (z, metrics::corner, 1.0f);
    const int m = mode();
    float x = 0.5f, y = 0.5f;
    lire (x, y);
    const auto texte = z.reduced (7.0f, 4.0f);
    const auto axe = [&g, texte] (const juce::String& nom, float v, juce::Justification j, float bas = 0.0f, float haut = 100.0f) {
        juce::AttributedString as;
        as.append (nom + "  ", droz::ui::caps (9.0f), colours::dim);
        as.append (juce::String (juce::roundToInt (bas + v * (haut - bas))), droz::ui::body (12.0f), colours::text);
        as.setWordWrap (juce::AttributedString::none);
        as.setJustification (j);
        as.draw (g, texte);
    };
    const bool repos = m == 2 && processor.padRollX.load() < 0.0f;
    axe (fr ("↑ ") + fr (processor.sons() != nullptr && m == 1 ? "Frappe" : axesPads[m][1]), y, juce::Justification::topLeft);
    const bool swing = m == 4 && processor.sons() != nullptr; // comme sur Live
    axe (fr (axesPads[m][0]) + fr (" →"), repos ? 0.0f : x, juce::Justification::bottomRight, swing ? 50.0f : 0.0f, swing ? 75.0f : 100.0f);
    if (repos)
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("tenir pour rouler"), z, juce::Justification::centred);
        return;
    }
    const auto r = z.reduced (9.0f);
    if (m == 0 || m == 1 || m == 4) // Drum Machine : ou les macros de Live poussent ces deux reglages en ce moment
    {
        static const char* const ids[][2] = { { "complexite", "symetrie" }, { "densite", "energie" }, {}, {}, { "swing", "humain" } };
        const float a = processor.pousseVers (ids[m][0]), b = processor.pousseVers (ids[m][1]);
        if (a >= 0.0f || b >= 0.0f)
        {
            const auto place = [&r] (float u, float v) { return juce::Point<float> (r.getX() + u * r.getWidth(), r.getBottom() - v * r.getHeight()); };
            const auto la = place (a < 0.0f ? x : a, b < 0.0f ? y : m == 0 ? 1.0f - b : b);
            g.setColour (colours::variation.withAlpha (0.6f));
            g.drawLine ({ place (x, y), la }, 1.2f);
            g.setColour (colours::variation);
            g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (la), 1.8f);
        }
    }
    droz::ui::dessinerPoint (g, { r.getX() + x * r.getWidth(), r.getBottom() - y * r.getHeight() }, colours::accent, isEnabled() ? 1.0f : 0.35f,
                             tire || isMouseOver(), 14.0f);
}

void PadJeu::regler (juce::Point<float> p)
{
    const auto z = zone();
    ecrire (juce::jlimit (0.0f, 1.0f, (p.x - z.getX() - 9.0f) / (z.getWidth() - 18.0f)),
            juce::jlimit (0.0f, 1.0f, (z.getBottom() - 9.0f - p.y) / (z.getHeight() - 18.0f)));
    repaint();
}

void PadJeu::mouseDown (const juce::MouseEvent& e)
{
    if (! zone().contains (e.position))
        return;
    tire = true;
    regler (e.position);
}

void PadJeu::mouseDrag (const juce::MouseEvent& e)
{
    if (tire)
        regler (e.position);
}

void PadJeu::mouseUp (const juce::MouseEvent&)
{
    tire = false;
    if (mode() == 2)
        processor.padRollX.store (-1.0f); // Rolls : on relache, le roll s'arrete
    repaint();
}

void PadJeu::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! zone().contains (e.position))
        return;
    // valeurs par defaut
    switch (mode())
    {
        case 3: processor.modifierStructure ([] (dds::Structure& s) { s.densHats = s.densPercs = 50; }); break;
        case 5: processor.modifierStructure ([] (dds::Structure& s) { s.sonDecay = 50; s.sonPitch = 0; }); break;
        case 2: break;
        default:
        {
            const char* ids[nbModes][2] = { { "complexite", "symetrie" }, { "densite", "energie" }, {}, {}, { "swing", "humain" }, {}, { nullptr, "variation" } };
            for (auto* id : ids[mode()])
                if (id != nullptr)
                    if (auto* prm = processor.apvts.getParameter (id))
                        prm->setValueNotifyingHost (prm->getDefaultValue());
            if (mode() == 6)
                processor.reglerClaveDose (50);
        }
    }
    repaint();
}

juce::String PadJeu::getTooltip()
{
    static const char* aides[nbModes] = {
        "Forme : complexité (rolls, syncopes) et asymétrie du groove.",
        "Énergie : densité (combien de coups) et énergie (accents, open hats). Double-clic : valeurs par défaut.",
        "Rolls : tiens le doigt, le premier hat roule (vitesse à droite, monte en haut ou descend en bas). Lâche : il s'arrête.",
        "Densité : moins ou plus de hats (à droite) et de percus (en haut) ; le kick et la snare ne bougent pas.",
        "Groove : swing (à droite) et humain (en haut).",
        "Son : decay (à droite) et hauteur (en haut) de tous les coups, par Boson ou en MIDI comme les fills.",
        "Clave : influence de la clave (à droite) et part des ornements (en haut)." };
    if (processor.sons() != nullptr && mode() == 0)
        return fr ("Complexité, vers la droite : à quel point le rythme est imprévisible, du tout droit au très tordu. Asymétrie, vers le haut : la seconde moitié de la mesure répète la première, puis lui répond, puis s'en éloigne. Un rond cyan montre où une macro de Live les pousse. Double-clic : départ.");
    if (processor.sons() != nullptr && mode() == 2)
        return fr ("Rolls : tiens le doigt, les pistes choisies dans Live roulent (vitesse à droite, monte en haut ou descend en bas). Lâche : ça s'arrête.");
    return mots (processor, aides[mode()]);
}

//------------------------------------------------------------------------------ Historique
juce::Rectangle<float> Historique::vignette (int i) const
{
    // deux rangees de quatre, la plus recente en bas a droite
    const float w = (getWidth() - 3 * 4.0f) / 4.0f, h = (getHeight() - 4.0f) / 2.0f;
    return { (i % 4) * (w + 4.0f), (i / 4) * (h + 4.0f), w, h };
}

void Historique::paint (juce::Graphics& g)
{
    const int n = processor.nbIdees();
    if (versionVue != processor.versionIdees)
    {
        versionVue = processor.versionIdees;
        motifs.clear();
        auto A = std::make_unique<dds::Motif>(), B = std::make_unique<dds::Motif>();
        for (int k = 0; k < n; ++k)
        {
            const auto& x = processor.idee (k);
            const auto r = dds::reglagesDe (x.val, x.decalage, &x.ed);
            dds::generer (r, *A, *B, &x.ed);
            std::array<uint8_t, 3 * 16> m {};
            static const int pistes[3][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 } };
            for (int l = 0; l < 3; ++l)
                for (int s = 0; s < 16; ++s)
                    for (int v : pistes[l])
                        if (const auto& p = A->pistes[v].pas[s]; p.on)
                            m[(size_t) (l * 16 + s)] = (uint8_t) std::max<int> (m[(size_t) (l * 16 + s)], p.vel >= 90 ? 2 : 1);
            motifs.push_back (m);
        }
    }
    const auto souris = getMouseXYRelative().toFloat();
    for (int i = 0; i < 8; ++i)
    {
        const auto v = vignette (i);
        const int k = n - 8 + i; // la plus recente a droite
        const bool plein = k >= 0 && k < (int) motifs.size();
        g.setColour (colours::panel);
        g.fillRoundedRectangle (v, 3.0f);
        g.setColour (plein && v.contains (souris) ? colours::accent : (i == 7 && plein ? colours::accent.withAlpha (0.6f) : colours::line));
        g.drawRoundedRectangle (v.reduced (0.5f), 3.0f, 1.0f);
        if (! plein)
            continue;
        const auto& m = motifs[(size_t) k];
        const auto in = v.reduced (3.0f, 2.0f);
        const float w = in.getWidth() / 16.0f, h = in.getHeight() / 3.0f;
        static const juce::Colour cols[3] = { pal::couleurRole (dds::roles::pouls), pal::couleurRole (dds::roles::backbeat), pal::couleurRole (dds::roles::accompagnement) };
        for (int l = 0; l < 3; ++l)
            for (int s = 0; s < 16; ++s)
                if (const int q = m[(size_t) (l * 16 + s)]; q > 0)
                {
                    g.setColour (cols[l].withAlpha (q == 2 ? 1.0f : 0.55f));
                    g.fillRect (in.getX() + s * w, in.getY() + l * h + h * 0.25f, std::max (1.5f, w - 1.0f), h * 0.5f);
                }
    }
}

void Historique::mouseUp (const juce::MouseEvent& e)
{
    const int n = processor.nbIdees();
    for (int i = 0; i < 8; ++i)
        if (vignette (i).contains (e.position))
            if (const int k = n - 8 + i; k >= 0 && k < n)
            {
                processor.rappelerIdee (k);
                repaint();
            }
}

juce::String Historique::getTooltip()
{
    return fr ("Avant : les 8 dernières idées (avant chaque Varier ou changement de style). Clic : la ramener (Ctrl+Z pour revenir).");
}

//------------------------------------------------------------------------------ PanneauStructure
PanneauStructure::PanneauStructure (PluginProcessor& p) : processor (p) {}

int PanneauStructure::longueur() const
{
    const int L = processor.calques().arc;
    return L > 0 ? L : 4;
}

std::vector<PanneauStructure::Puce> PanneauStructure::puces() const
{
    // quoi : 0 forme du cycle, 1 phrase, 2 arc, 3 forme d'arc, 4 outil
    // 0.23 : dans le bas de la fenetre (environ 220 px de haut) : deux rangees de puces, puis l'arc
    // 24/12 : dans la fenetre de droite (etroite), une rangee par reglage, l'arc dessous
    const bool e = etroit();
    std::vector<Puce> v;
    int x = e ? 12 : 110;
    for (int k = 0; k < 5; ++k) // les 5 formes nommees (les autres se font en cliquant les lettres)
    {
        const auto t = k == 4 ? fr ("A seule") : ddsui::nomsFormes()[k];
        v.push_back ({ { x, e ? 24 : 6, k == 4 ? 70 : 56, 24 }, t, 0, k });
        x += (k == 4 ? 70 : 56) + 4;
    }
    x = getWidth() - (e ? 12 : 16) - 4 * 54;
    static const int phrases[] = { 0, 4, 8, 16 };
    for (int k = 0; k < 4; ++k)
        v.push_back ({ { x + k * 54, e ? 56 : 6, 50, 24 }, k == 0 ? fr ("Grille") : juce::String (phrases[k]), 1, phrases[k] });
    static const char* arcs[] = { "Off", "8", "16", "32" };
    for (int k = 0; k < 4; ++k)
        v.push_back ({ { 60 + k * 50, e ? 88 : 34, 46, 24 }, arcs[k], 2, k });
    static const char* formes[] = { "Montée", "Vague", "Plateau", "Descente", "Escalier" };
    if (e)
    {
        const int fw = (getWidth() - 24 - 4 * 4) / 5;
        for (int k = 0; k < 5; ++k)
            v.push_back ({ { 12 + k * (fw + 4), 138, fw, 22 }, fr (formes[k]), 3, k });
        v.push_back ({ { 12, 168, 78, 22 }, fr ("✎ Crayon"), 4, 0 });
        v.push_back ({ { 94, 168, 78, 22 }, fr ("Gomme"), 4, 1 });
        return v;
    }
    x = 424;
    for (int k = 0; k < 5; ++k)
    {
        v.push_back ({ { x, 35, 76, 22 }, fr (formes[k]), 3, k });
        x += 80;
    }
    v.push_back ({ { getWidth() - 16 - 160, 35, 78, 22 }, fr ("✎ Crayon"), 4, 0 });
    v.push_back ({ { getWidth() - 16 - 78, 35, 78, 22 }, fr ("Gomme"), 4, 1 });
    return v;
}

juce::Rectangle<float> PanneauStructure::zoneBarres() const
{
    if (etroit())
        return { 12.0f, 204.0f, (float) getWidth() - 24.0f, juce::jmax (60.0f, (float) getHeight() - 204.0f - 50.0f - 56.0f) };
    return { 110.0f, 66.0f, (float) getWidth() - 126.0f, (float) getHeight() - 66.0f - 50.0f };
}

juce::Rectangle<float> PanneauStructure::barre (int b) const
{
    const auto z = zoneBarres();
    const int L = longueur();
    const float w = z.getWidth() / L;
    return { z.getX() + b * w + 2.0f, z.getY(), w - 4.0f, z.getHeight() };
}

juce::Rectangle<float> PanneauStructure::caseFill (int b) const
{
    const auto r = barre (b);
    return { r.getX(), r.getBottom() + 20.0f, r.getWidth(), 16.0f };
}

void PanneauStructure::passerEnMain()
{
    // premiere retouche : on part de ce qui joue (la forme d'arc du reglage, les fills des cases du cycle)
    if (processor.structure().main != 0)
        return;
    const auto cq = processor.calques();
    const int L = longueur();
    processor.modifierStructure ([&cq, L] (dds::Structure& s) {
        for (int b = 0; b < 32; ++b)
        {
            s.arc[b] = (int8_t) juce::jlimit (-100, 100, juce::roundToInt (dds::arcA (cq, b % L) * 100.0));
            s.fill[b] = (uint8_t) (cq.fill[b % 4] ? 9 : 0);
        }
        s.main = 1;
    });
}

void PanneauStructure::dessiner (juce::Point<float> p, bool gomme)
{
    const int L = longueur();
    for (int b = 0; b < L; ++b)
    {
        const auto r = barre (b);
        if (p.x < r.getX() - 2.0f || p.x > r.getRight() + 2.0f)
            continue;
        const int val = gomme ? 0 : juce::jlimit (-100, 100, juce::roundToInt ((1.0f - (p.y - r.getY()) / r.getHeight()) * 200.0f - 100.0f));
        processor.modifierStructure ([b, val] (dds::Structure& s) { s.arc[b] = (int8_t) val; });
    }
    repaint();
}

void PanneauStructure::menuFill (int b)
{
    passerEnMain();
    juce::PopupMenu m;
    const auto& s = processor.structure();
    static const char* noms[] = { "Snare", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" };
    m.addSectionHeader (fr ("Fin de la mesure ") + juce::String (b + 1));
    m.addItem (1, fr ("Pas de fill"), true, s.fill[b] == 0);
    for (int t = 0; t < dds::nbTypesFill; ++t)
        m.addItem (10 + t, fr ("Fill ") + fr (noms[t]).toLowerCase(), true, s.fill[b] == t + 1);
    m.addSeparator();
    m.addItem (2, fr ("Le drop tombe ici"), true, s.drop == b);
    m.addItem (3, fr ("Retirer le drop"), s.drop >= 0);
    m.addItem (4, fr ("Voir cette mesure dans la grille"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, garde = juce::Component::SafePointer<PanneauStructure> (this), b] (int r) {
        if (garde == nullptr)
            return; // fenetre fermee avec le menu ouvert : le rappel part quand meme
        if (r == 1)
            processor.modifierStructure ([b] (dds::Structure& x) { x.fill[b] = 0; });
        else if (r >= 10)
            processor.modifierStructure ([b, r] (dds::Structure& x) { x.fill[b] = (uint8_t) (r - 10 + 1); });
        else if (r == 2)
            processor.modifierStructure ([b] (dds::Structure& x) { x.drop = (int8_t) b; });
        else if (r == 3)
            processor.modifierStructure ([] (dds::Structure& x) { x.drop = -1; });
        else if (r == 4 && voirMesure)
            voirMesure (b);
        repaint();
    });
}

void PanneauStructure::mouseDown (const juce::MouseEvent& e)
{
    dessine = false;
    for (const auto& pc : puces())
        if (pc.r.contains (e.getPosition()))
        {
            switch (pc.quoi)
            {
                case 0: processor.apvts.getParameter ("forme")->setValueNotifyingHost (processor.apvts.getParameter ("forme")->convertTo0to1 ((float) pc.valeur)); break;
                case 1: processor.modifierStructure ([&pc] (dds::Structure& s) { s.phrase = (uint8_t) pc.valeur; }); break;
                case 2:
                {
                    auto* a = processor.apvts.getParameter ("arc");
                    a->setValueNotifyingHost (a->convertTo0to1 ((float) std::min (2, pc.valeur)));
                    processor.modifierStructure ([&pc] (dds::Structure& s) { s.arc32 = pc.valeur == 3 ? 1 : 0; });
                    break;
                }
                case 3:
                {
                    if (processor.calques().arc == 0)
                    {
                        auto* a = processor.apvts.getParameter ("arc");
                        a->setValueNotifyingHost (a->convertTo0to1 (2.0f)); // une forme a besoin d'un arc : 16 mesures
                    }
                    const int L = processor.calques().arc > 0 ? processor.calques().arc : 16;
                    const bool toms = dds::kitDe (processor.reglages()).toms;
                    processor.modifierStructure ([&pc, L, toms] (dds::Structure& s) { dds::inter::poserForme (s, pc.valeur, L, s.phrase, toms); });
                    break;
                }
                case 4: outil = pc.valeur; break;
                default: break;
            }
            repaint();
            return;
        }
    const int L = longueur();
    const bool arc = processor.calques().arc > 0;
    for (int b = 0; b < L; ++b)
    {
        if (caseFill (b).expanded (0.0f, 3.0f).contains (e.position))
        {
            if (! arc)
            {
                // arc eteint : les fills sont les cases Fill du cycle
                auto* f = processor.apvts.getParameter ("fill_" + juce::String (b + 1));
                f->setValueNotifyingHost (f->getValue() > 0.5f ? 0.0f : 1.0f);
            }
            else if (e.mods.isPopupMenu() || outil == 1)
                processor.modifierStructure ([b] (dds::Structure& s) { s.fill[b] = 0; if (s.drop == b) s.drop = -1; });
            else
                menuFill (b);
            repaint();
            return;
        }
        // lettre de la mesure : la voir dans la grille
        if (juce::Rectangle<float> (barre (b).getX(), barre (b).getBottom(), barre (b).getWidth(), 20.0f).contains (e.position) && voirMesure)
        {
            voirMesure (b);
            return;
        }
    }
    if (arc && zoneBarres().expanded (2.0f).contains (e.position))
    {
        passerEnMain();
        dessine = true;
        dessiner (e.position, outil == 1 || e.mods.isPopupMenu());
    }
}

void PanneauStructure::mouseDrag (const juce::MouseEvent& e)
{
    if (dessine)
        dessiner (e.position, outil == 1 || e.mods.isPopupMenu());
}

void PanneauStructure::mouseUp (const juce::MouseEvent&) { dessine = false; }

void PanneauStructure::paint (juce::Graphics& g)
{
    // 0.23 : le fond et le titre sont dessines par la fenetre (onglet du bas)
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    const bool e = etroit();
    if (e)
    {
        g.drawText (fr ("SÉQUENCE"), 12, 4, 90, 18, juce::Justification::centredLeft);
        g.drawText (fr ("PHRASE"), 12, 56, 66, 24, juce::Justification::centredLeft);
        g.drawText (fr ("ARC"), 12, 88, 40, 24, juce::Justification::centredLeft);
        g.drawText (fr ("FORMES"), 12, 118, 60, 18, juce::Justification::centredLeft);
    }
    else
    {
        g.drawText (fr ("SÉQUENCE"), 16, 6, 90, 24, juce::Justification::centredLeft);
        g.drawText (fr ("PHRASE"), getWidth() - 16 - 4 * 54 - 70, 6, 66, 24, juce::Justification::centredLeft);
        g.drawText (fr ("ARC"), 16, 34, 40, 24, juce::Justification::centredLeft);
        g.drawText (fr ("FORMES"), 360, 35, 60, 22, juce::Justification::centredLeft);
    }
    const auto& st = processor.structure();
    const auto cq = processor.calques();
    const int forme = static_cast<int> (processor.apvts.getRawParameterValue ("forme")->load());
    const int arcSel = cq.arc == 0 ? 0 : (cq.arc == 8 ? 1 : (cq.arc == 16 ? 2 : 3));
    const auto souris = getMouseXYRelative();
    for (const auto& pc : puces())
    {
        const bool on = (pc.quoi == 0 && pc.valeur == forme) || (pc.quoi == 1 && pc.valeur == st.phrase) || (pc.quoi == 2 && pc.valeur == arcSel)
                        || (pc.quoi == 3 && st.main != 0 && pc.valeur == st.forme && cq.arc > 0) || (pc.quoi == 4 && pc.valeur == outil);
        puce (g, pc.r.toFloat(), pc.texte, on, pc.r.contains (souris), pc.quoi == 4 ? colours::text : colours::accent);
    }
    const int L = longueur();
    const bool arc = cq.arc > 0;
    const int mj = processor.mesureJouee.load();
    const bool joue = processor.hostPlaying.load() && mj >= 0;
    static const char* nomsF[] = { "CAISSE", "TOMS", "HATS", "COUPURE", "PERCUS", "UNISSON", "SILENCE", "BREAK", "BATTEUR" };
    for (int b = 0; b < L; ++b)
    {
        const auto r = barre (b);
        const double a = arc ? dds::arcA (cq, b) : 0.0;
        const float h = r.getHeight() * static_cast<float> (0.08 + 0.92 * (a + 1.0) / 2.0);
        const bool estDrop = arc && st.main != 0 && st.drop == b;
        g.setColour (pal::cell);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (estDrop ? colours::accent : (arc ? juce::Colour (0xff4a525b) : juce::Colour (0xff30353b)));
        g.fillRoundedRectangle (r.withTop (r.getBottom() - h), 2.0f);
        if (joue && mj % L == b)
        {
            g.setColour (colours::text);
            g.drawRoundedRectangle (r.expanded (1.5f), 3.0f, 1.2f);
        }
        g.setColour (b == 0 ? colours::text : colours::dim);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (juce::String::charToString (dds::partieDe (forme, b % 4)), r.withY (r.getBottom() + 2.0f).withHeight (18.0f), juce::Justification::centred);
        const auto cf = caseFill (b);
        const bool aFill = arc ? (st.main != 0 ? st.fill[b] != 0 : dds::fillA (cq, b)) : cq.fill[b % 4];
        if (estDrop)
        {
            g.setColour (colours::accent);
            g.fillRoundedRectangle (cf, 2.0f);
            g.setColour (colours::background);
            g.setFont (droz::ui::caps (8.0f));
            g.drawText ("DROP", cf, juce::Justification::centred);
        }
        else if (aFill)
        {
            g.setColour (pal::fill);
            g.fillRoundedRectangle (cf, 2.0f);
            g.setColour (colours::background);
            g.setFont (droz::ui::caps (cf.getWidth() > 50 ? 8.0f : 6.5f));
            const int t = arc && st.main != 0 ? st.fill[b] - 1 : -1;
            g.drawText (t >= 0 ? nomsF[t] : "FILL", cf, juce::Justification::centred, true);
        }
        else
        {
            g.setColour (cf.contains (souris.toFloat()) ? pal::survol : colours::line.withAlpha (0.6f));
            g.drawRoundedRectangle (cf.reduced (0.5f), 2.0f, 1.0f);
        }
    }
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (10.5f));
    const juce::String aide = arc ? fr ("Crayon : glisser sur les barres. Clic sous une mesure : fill ou drop. Clic droit : l'enlever. Clic sur la lettre : voir la mesure.")
                                  : fr ("Arc éteint : les 4 mesures du cycle et leurs fills (clic sous la mesure). Choisis 8, 16 ou 32, ou une forme.");
    if (e)
        g.drawFittedText (aide, 12, getHeight() - 50, getWidth() - 24, 46, juce::Justification::topLeft, 4);
    else
        g.drawFittedText (aide, 12, 68, 92, getHeight() - 68 - 8, juce::Justification::topLeft, 10);
}

//------------------------------------------------------------------------------ CartePattern
void CartePattern::maj()
{
    auto r = processor.reglages();
    const auto t = nom ? nom() : juce::String();
    const bool e = aime && aime();
    if (! neuf && vuEditions == processor.versionEditionsUI() && vuKit == processor.versionKit.load() && std::memcmp (&r, &rVu, sizeof (r)) == 0 && t == texte && e == etoileVue)
        return;
    neuf = false;
    vuEditions = processor.versionEditionsUI();
    vuKit = processor.versionKit.load();
    rVu = r;
    texte = t;
    etoileVue = e;
    dessin = processor.miniature (processor.phraseActuelle (0xffffu));
    repaint();
}

void CartePattern::paint (juce::Graphics& g)
{
    const auto souris = getMouseXYRelative();
    const auto z = getLocalBounds().toFloat();
    g.setColour (colours::panel);
    g.fillRoundedRectangle (z, metrics::corner);
    g.setColour (isMouseOver() ? colours::dim : colours::line);
    g.drawRoundedRectangle (z.reduced (0.5f), metrics::corner, 1.0f);
    if (neuf)
        maj();
    dessin.dessiner (g, { 7.0f, 7.0f, 92.0f, 40.0f });
    droz::reperes::dessinerRepere (g, etoile().toFloat().withSizeKeepingCentre (15.0f, 15.0f), droz::reperes::Repere::etoile,
                                   etoileVue ? pal::evolution : etoile().contains (souris) ? colours::text : colours::line.brighter (0.4f));
    for (int s : { -1, 1 })
    {
        const auto f = fleche (s).toFloat().getCentre();
        g.setColour (fleche (s).contains (souris) ? colours::accent : colours::dim);
        juce::Path p;
        p.startNewSubPath (f.x - 2.0f * (float) s, f.y - 4.0f);
        p.lineTo (f.x + 2.0f * (float) s, f.y);
        p.lineTo (f.x - 2.0f * (float) s, f.y + 4.0f);
        g.strokePath (p, juce::PathStrokeType (1.5f));
    }
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (texte, xTexte, 29, getWidth() - xTexte - 48, 20, juce::Justification::centredLeft, true);
}

void CartePattern::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (! getLocalBounds().contains (p))
        return;
    if (etoile().contains (p))
    {
        if (aimer) aimer();
    }
    else if (fleche (-1).contains (p) || fleche (1).contains (p))
    {
        if (voisin) voisin (fleche (1).contains (p) ? 1 : -1);
    }
    else if (ouvrir)
        ouvrir();
    maj();
}

juce::String CartePattern::getTooltip()
{
    const auto p = getMouseXYRelative();
    if (etoile().contains (p))
        return fr ("Mettre ce pattern dans les favoris, ou l'en retirer.");
    if (fleche (-1).contains (p) || fleche (1).contains (p))
        return fr ("Pattern précédent ou suivant du même style.");
    return fr ("Le pattern en cours. Clic : la bibliothèque de patterns.");
}

//------------------------------------------------------------------------------ PanneauInteractions
PanneauInteractions::PanneauInteractions (PluginProcessor& p) : processor (p)
{
    for (int i = 0; i < 5; ++i)
    {
        auto& c = avec[(size_t) i];
        c.setTooltip (fr (parRole() ? "La piste du live avec qui ce rôle joue (un Riff, un Orbiter…). Les pistes apparaissent quand leur plugin Droz écoute. Avec Riff, le lien se règle des deux côtés. À droite : qui s'adapte à l'autre."
                                : "La piste du live avec qui ce rôle joue (un Orbiter, une basse…). Les pistes apparaissent quand leur plugin Droz écoute."));
        c.onChange = [this, i] {
            const int id = avec[(size_t) i].getSelectedId();
            const auto nom = id > 1 ? avec[(size_t) i].getText() : juce::String();
            processor.modifierStructure ([i, nom] (dds::Structure& s) {
                std::memset (s.lienNom[i], 0, sizeof (s.lienNom[i]));
                s.lien[i] = nom.isEmpty() ? 0 : dds::inter::hashNom (nom.toRawUTF8());
                s.autreAdapte = (uint8_t) (s.autreAdapte & ~(1 << i)); // un nouveau partenaire : on repart de chez soi
                nom.copyToUTF8 (s.lienNom[i], sizeof (s.lienNom[i]) - 1);
                if (s.lien[i] != 0 && s.relation[i] == 0)
                    s.relation[i] = dds::inter::suit;
            });
            processor.resoudreLiens();
            repaint();
        };
        addAndMakeVisible (c);
        auto& f = fins[(size_t) i];
        f.addItem (fr ("Selon le rôle"), 1);
        for (int k = 0; k < dds::inter::nbFins; ++k)
            f.addItem (fr (dds::inter::nomFin (k)), k + 2);
        f.setTooltip (fr ("Fin de phrase : continue, simplifie, se tait, ornemente, répond (dans les trous du rôle de rang 1) ou varie (un tirage par phrase)."));
        f.onChange = [this, i] {
            const int id = fins[(size_t) i].getSelectedId();
            processor.modifierStructure ([i, id] (dds::Structure& s) { s.fin[i] = (uint8_t) (id <= 1 ? 0 : id - 1); });
        };
        addAndMakeVisible (f);
        if (! parRole())
            continue;
        auto& sw = swings[(size_t) i];
        auto& pl = places[(size_t) i];
        sw.setRange (49.0, 75.0, 1.0); // tout a gauche : comme le swing general
        sw.setDoubleClickReturnValue (true, 49.0);
        sw.setTooltip (fr ("Swing de ce rôle. Tout à gauche : comme le swing général. 50 % : droit. Double-clic : comme le général."));
        sw.onDragStart = pl.onDragStart = [this] { processor.debutGeste(); };
        sw.onValueChange = [this, i] {
            auto& q = swings[(size_t) i];
            const int v = juce::roundToInt (q.getValue());
            processor.reglerSwingGroupe (i, v < 50 ? 0 : v, ! q.isMouseButtonDown());
            repaint();
        };
        pl.setRange (-20.0, 30.0, 1.0);
        pl.setDoubleClickReturnValue (true, 0.0);
        pl.setTooltip (fr ("Placement de ce rôle, en millisecondes : à gauche il pousse, à droite il traîne (une snare 10 à 15 ms en retard, c'est le « pocket »). Double-clic : 0."));
        pl.onValueChange = [this, i] {
            auto& q = places[(size_t) i];
            processor.reglerPlaceGroupe (i, juce::roundToInt (q.getValue()), ! q.isMouseButtonDown());
            repaint();
        };
        addAndMakeVisible (sw);
        addAndMakeVisible (pl);
    }
    maj();
}

juce::Rectangle<int> PanneauInteractions::puceRelation (int i, int k) const
{
    if (etroit())
    {
        const int w = (getWidth() - 16 - 4 * 4) / 5;
        return { 8 + k * (w + 4), ligne (i).getY() + 66, w, 26 };
    }
    const int x0 = getWidth() - 16 - 150 - 12 - 5 * 74;
    return { x0 + k * 74, ligne (i).getCentreY() - hPuce() / 2, 70, hPuce() };
}

bool PanneauInteractions::adaptable (int i) const
{
    const auto s = processor.structure();
    return parRole() && s.lien[i] != 0 && ((s.autreAdapte >> i & 1) != 0 || processor.lieARiff (i));
}

juce::Rectangle<int> PanneauInteractions::puceAdapte (int i) const
{
    const auto a = avec[(size_t) i].getBounds();
    return a.withX (a.getRight() + 6).withWidth (etroit() ? 62 : 112);
}

void PanneauInteractions::resized()
{
    for (int i = 0; i < 5; ++i)
    {
        const auto l = ligne (i);
        if (etroit())
        {
            const int wa = (l.getWidth() - 6) * 55 / 100;
            swings[(size_t) i].setBounds (l.getX() + 92, l.getY() + 12, 64, 20);
            places[(size_t) i].setBounds (l.getX() + 206, l.getY() + 12, 64, 20);
            avec[(size_t) i].setBounds (l.getX(), l.getY() + 34, parRole() ? wa - 68 : wa, 26);
            fins[(size_t) i].setBounds (l.getX() + wa + 6, l.getY() + 34, l.getWidth() - wa - 6, 26);
            continue;
        }
        swings[(size_t) i].setBounds (142, l.getCentreY() - 10, 104, 20);
        places[(size_t) i].setBounds (314, l.getCentreY() - 10, 104, 20);
        avec[(size_t) i].setBounds (debutAvec(), l.getCentreY() - hPuce() / 2, puceRelation (i, 0).getX() - debutAvec() - 12 - (parRole() ? 118 : 0), hPuce());
        fins[(size_t) i].setBounds (getWidth() - 16 - 150, l.getCentreY() - hPuce() / 2, 150, hPuce());
    }
}

void PanneauInteractions::maj()
{
    const auto noms = processor.pistesDuLive();
    const auto& s = processor.structure();
    for (int i = 0; i < 5; ++i)
    {
        auto& c = avec[(size_t) i];
        const juce::String actuel = juce::String::fromUTF8 (s.lienNom[i]);
        if (noms != pistesVues || c.getNumItems() == 0)
        {
            c.clear (juce::dontSendNotification);
            c.addItem (fr ("aucune"), 1);
            int id = 2;
            for (const auto& n : noms)
                c.addItem (n, id++);
            if (actuel.isNotEmpty() && ! noms.contains (actuel))
                c.addItem (actuel, id++); // liee mais pas entendue en ce moment
        }
        int sel = 1;
        for (int k = 0; k < c.getNumItems(); ++k)
            if (actuel.isNotEmpty() && c.getItemText (k) == actuel)
                sel = c.getItemId (k);
        c.setSelectedId (sel, juce::dontSendNotification);
        fins[(size_t) i].setSelectedId (s.fin[i] == 0 ? 1 : s.fin[i] + 1, juce::dontSendNotification);
        if (parRole() && ! swings[(size_t) i].isMouseButtonDown() && ! places[(size_t) i].isMouseButtonDown())
        {
            swings[(size_t) i].setValue (juce::jmax (49, processor.swingGroupe (i)), juce::dontSendNotification);
            places[(size_t) i].setValue (processor.placeGroupe (i), juce::dontSendNotification);
        }
    }
    pistesVues = noms;
    repaint();
}

void PanneauInteractions::paint (juce::Graphics& g)
{
    // 0.23 : fond et titre dessines par la fenetre (onglet du bas)
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (8.5f));
    if (! etroit())
    {
        if (parRole())
        {
            g.drawText ("SWING", 142, 4, 100, 14, juce::Justification::centredLeft);
            g.drawText ("PLACEMENT", 314, 4, 100, 14, juce::Justification::centredLeft);
        }
        g.drawText ("JOUE AVEC", debutAvec(), 4, 100, 14, juce::Justification::centredLeft);
        g.drawText ("COMMENT", puceRelation (0, 0).getX(), 4, 100, 14, juce::Justification::centredLeft);
        g.drawText ("FIN DE PHRASE", getWidth() - 16 - 150, 4, 150, 14, juce::Justification::centredLeft);
    }
    else
        for (int i = 1; i < 5; ++i)
        {
            g.setColour (colours::line.withAlpha (0.6f));
            g.drawHorizontalLine (ligne (i).getY() - 6, 8.0f, (float) getWidth() - 8.0f);
        }
    const auto& s = processor.structure();
    const auto souris = getMouseXYRelative();
    for (int i = 0; i < 5; ++i)
    {
        const int ro = i + 1;
        const auto l = ligne (i);
        g.setColour (parRole() ? colours::text : pal::couleurRole (ro));
        g.setFont (droz::ui::caps (parRole() && etroit() ? 8.5f : 10.0f));
        if (parRole())
        {
            const auto& sw = swings[(size_t) i];
            const auto& pl = places[(size_t) i];
            droz::reperes::dessinerRole (g, juce::Rectangle<int> (l.getX(), l.getCentreY() - 8, 16, 16).toFloat(), ro, colours::text);
            g.drawText (droz::ui::upper (fr (nomCourtRole (ro))), l.getX() + 22, l.getY(), 74, l.getHeight(), juce::Justification::centredLeft);
            const int v = juce::roundToInt (sw.getValue()), ms = juce::roundToInt (pl.getValue());
            g.setFont (droz::ui::body (11.0f));
            g.setColour (v < 50 ? colours::dim : colours::text);
            g.drawText (v < 50 ? fr ("général") : juce::String (v) + " %", sw.getRight() + 4, sw.getY(), 60, 20, juce::Justification::centredLeft);
            g.setColour (ms == 0 ? colours::dim : colours::text);
            g.drawText ((ms > 0 ? "+" : "") + juce::String (ms) + " ms", pl.getRight() + 4, pl.getY(), 60, 20, juce::Justification::centredLeft);
            if (etroit())
            {
                g.setColour (colours::dim);
                g.setFont (droz::ui::caps (7.0f));
                g.drawText ("SWING", sw.getX(), l.getY(), 60, 12, juce::Justification::centredLeft);
                g.drawText ("PLACEMENT", pl.getX(), l.getY(), 80, 12, juce::Justification::centredLeft);
            }
        }
        else
            g.drawText (droz::ui::upper (fr (nomCourtRole (ro))), l.getX(), l.getY(), 120, l.getHeight(), juce::Justification::centredLeft);
        if (s.lien[i] != 0)
        {
            g.setColour (processor.lienEntendu (ro) ? colours::accent : colours::dim.withAlpha (0.5f));
            g.fillEllipse (parRole() && ! etroit() ? (float) debutAvec() - 12.0f : l.getX() + (parRole() ? 0.0f : 110.0f), l.getCentreY() + (parRole() && etroit() ? 10.0f : -3.0f), 6.0f, 6.0f);
        }
        if (adaptable (i))
        {
            const bool autre = (s.autreAdapte >> i & 1) != 0;
            puce (g, puceAdapte (i).toFloat(), etroit() ? fr (autre ? "l'autre" : "ici") : fr (autre ? "l'autre s'adapte" : "ce rôle s'adapte"), autre, puceAdapte (i).contains (souris));
        }
        const int rel = s.lien[i] != 0 ? std::min<int> (s.relation[i], dds::inter::nbRelations - 1) : 0;
        for (int k = 0; k < dds::inter::nbRelations; ++k)
            puce (g, puceRelation (i, k).toFloat(), fr (dds::inter::nomRelation (k)), rel == k && (s.lien[i] != 0 || k == 0),
                  puceRelation (i, k).contains (souris));
    }
}

void PanneauInteractions::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < 5; ++i)
    {
        if (adaptable (i) && puceAdapte (i).contains (e.getPosition()))
            processor.modifierStructure ([i] (dds::Structure& s) { s.autreAdapte = (uint8_t) (s.autreAdapte ^ (1 << i)); });
        for (int k = 0; k < dds::inter::nbRelations; ++k)
            if (puceRelation (i, k).contains (e.getPosition()))
                processor.modifierStructure ([i, k] (dds::Structure& s) { s.relation[i] = (uint8_t) k; });
    }
    repaint();
}


//==============================================================================
Contenu::Contenu (PluginProcessor& p)
    : processor (p), grille (p), dose (p, "dose", false), intensite (p, "intensite_visee", true), dropIntensite (p, "drop_intensite", false), pads (p),
      forme (p, "complexite", "symetrie", "Complexité", "Asymétrie"), montee (p, "densite", "energie", "Densité", "Énergie")
{
    auto& apvts = processor.apvts;

    addAndMakeVisible (voyantBoson); // 0.13 : orbites liees, allumees quand Cosmogony mene
    voyantBoson.setRelie (false);

    styleBox.addItemList (ddsui::nomsStyles(), 1);
    styleBox.setTooltip (fr ("Style : le groove est réécrit dans l'esprit du style (grooves complets, cellules, fills). Remet aussi le swing du style."));
    styleAttachment = std::make_unique<ComboAttachment> (apvts, "style", styleBox);
    styleBox.onChange = [this] {
        const int rang = styleBox.getSelectedItemIndex();
        if (rang >= 0)
            processor.choisirStyle (rang);
    };
    addAndMakeVisible (styleBox);

    annulerB.setTooltip (fr ("Annuler (Ctrl+Z) : notes écrites, verrous, mutations, style, mémoires rangées."));
    retablirB.setTooltip (fr ("Rétablir (Ctrl+Maj+Z ou Ctrl+Y)."));
    annulerB.onClick = [this] { processor.annuler(); majBoutons(); grille.repaint(); };
    retablirB.onClick = [this] { processor.retablir(); majBoutons(); grille.repaint(); };
    addAndMakeVisible (annulerB);
    addAndMakeVisible (retablirB);

    formeBox.addItemList (ddsui::nomsFormes(), 1);
    formeBox.setTooltip (fr ("Forme du cycle de 4 mesures : A et B sont deux patterns frères."));
    formeAttachment = std::make_unique<ComboAttachment> (apvts, "forme", formeBox);
    addAndMakeVisible (formeBox);

    static const char* nomsArc[] = { "Off", "8", "16" };
    for (int i = 0; i < 3; ++i)
    {
        auto& ab = arcBoutons[(size_t) i];
        ab.setButtonText (nomsArc[i]);
        ab.setTooltip (mots (processor, "Arc : sur 8 ou 16 mesures, l'arc fait bouger ton point Densité / Énergie autour de tes gestes (ligne orange sur le pad Énergie), "
                           "et pose un fill 2 fois plus long à la fin."));
        ab.onClick = [this, i] { choisirValeur ("arc", i); };
        addAndMakeVisible (ab);
    }
    arcFormeBox.addItemList ({ fr ("Montée"), fr ("Montée sur la 2e moitié"), "Vague", fr ("Montée puis chute") }, 1);
    arcFormeBox.setTooltip (mots (processor, "Forme de l'arc : comment le point Densité / Énergie monte et descend au fil des mesures."));
    arcFormeAttachment = std::make_unique<ComboAttachment> (apvts, "arc_forme", arcFormeBox);
    addAndMakeVisible (arcFormeBox);
    arcProfondeurBox.addItemList ({ fr ("± 10 %"), fr ("± 20 %"), fr ("± 35 %"), fr ("± 50 %") }, 1);
    arcProfondeurBox.setTooltip (mots (processor, "Profondeur : de combien l'arc déplace ton point Densité / Énergie (en plus et en moins). Tes gestes restent la base."));
    arcProfondeurAttachment = std::make_unique<ComboAttachment> (apvts, "arc_profondeur", arcProfondeurBox);
    addAndMakeVisible (arcProfondeurBox);
    arcDropB.setButtonText ("Drop");
    arcDropB.setClickingTogglesState (true);
    arcDropB.fondOn = arcDropB.bordOn = pal::evolution;
    arcDropB.texteOn = juce::Colour (0xff111111);
    arcDropB.setTooltip (fr ("L'arc finit en drop : montée sur son dernier quart (snare qui se resserre, kick qui s'efface), respiration, "
                             "puis impact quand l'arc repart. Intensité et respiration : celles du Drop (panneau Régénération)."));
    arcDropAtt = std::make_unique<ButtonAttachment> (apvts, "arc_drop", arcDropB);
    addChildComponent (arcDropB); // 0.16 (Zomban) : plus de Drop dans les reglages de l'arc

    // 0.12 : Drop et Freeze
    dropB.setTooltip (fr ("Drop : lance une montée à la mesure suivante (jouée comme un batteur : jeux de snare, toms, flas, unissons et percus de plus en plus denses, kick qui s'efface, courbes qui s'ouvrent, fin tirée parmi roulement, break, cascade, stop, unisson, hats). Si un arc tourne, l'impact tombe à la fin de l'arc. Puis "
                          "une respiration, et l'impact, qui devient la mesure 1 d'un nouveau cycle. Retombe sur le pattern, ou sur la mémoire armée. "
                          "Second appui pendant la montée : annuler. Note MIDI 53 (canal des commandes)."));
    dropB.onClick = [this] { processor.demanderDrop(); };
    addAndMakeVisible (dropB);
    dropMonteeBox.addItemList ({ fr ("montée 1 mes."), fr ("montée 2 mes."), fr ("montée 4 mes."), fr ("montée 8 mes."), fr ("montée 16 mes."), fr ("montée 32 mes.") }, 1);
    dropMonteeBox.setTooltip (fr ("Longueur de la montée du drop, en mesures."));
    dropMonteeAtt = std::make_unique<ComboAttachment> (apvts, "drop_montee", dropMonteeBox);
    addAndMakeVisible (dropMonteeBox);
    dropRespBox.addItemList ({ "sans respiration", "resp. 1 croche", "resp. 1 temps", "resp. 2 temps", "resp. 1 mesure" }, 1);
    dropRespBox.setTooltip (fr ("Respiration : le trou juste avant l'impact. Se change à la volée, même pendant la montée."));
    dropRespAtt = std::make_unique<ComboAttachment> (apvts, "drop_respiration", dropRespBox);
    addAndMakeVisible (dropRespBox);
    dropIntensite.setTooltip (fr ("Intensité du drop : 1 très léger, 3 le plus pratique, 5 abusé (plus de kick, rolls serrés, impact qui cogne). Se change en live."));
    addAndMakeVisible (dropIntensite);
    freezeB.setButtonText ({});
    freezeB.icone = Bouton::Icone::flocon;
    freezeB.setClickingTogglesState (true);
    freezeB.fondOn = freezeB.bordOn = pal::variation;
    freezeB.texteOn = juce::Colour (0xff111111);
    freezeB.setTooltip (fr ("Freeze : fige tout et boucle la ou les dernières mesures. C'est aussi un cadenas général : ce que tu changes pendant "
                            "le freeze n'entre qu'au relâchement. La timeline continue en arrière-plan. Note MIDI 54 (canal des commandes)."));
    freezeAtt = std::make_unique<ButtonAttachment> (apvts, "freeze", freezeB);
    addAndMakeVisible (freezeB);
    // 0.16 (Zomban) : jusqu'a ½ temps. Identifiant = choix du parametre + 1 (les choix ajoutes sont a la fin du parametre)
    freezeLongueurBox.addItem (fr ("boucle ½ temps"), 5);
    freezeLongueurBox.addItem ("boucle 1 temps", 6);
    freezeLongueurBox.addItem ("boucle 2 temps", 7);
    freezeLongueurBox.addItem (fr ("boucle ½ mes."), 1);
    freezeLongueurBox.addItem ("boucle 1 mes.", 2);
    freezeLongueurBox.addItem ("boucle 2 mes.", 3);
    freezeLongueurBox.addItem ("boucle 4 mes.", 4);
    freezeLongueurBox.setTooltip (fr ("Longueur de la boucle du freeze : de ½ temps à 4 mesures."));
    freezeLongueurBox.setSelectedId (1 + static_cast<int> (apvts.getRawParameterValue ("freeze_longueur")->load()), juce::dontSendNotification);
    freezeLongueurBox.onChange = [this] {
        if (const int id = freezeLongueurBox.getSelectedId(); id > 0)
            regler (processor, "freeze_longueur", static_cast<float> (id - 1));
    };
    addAndMakeVisible (freezeLongueurBox);
    rotationB.setButtonText ({});
    rotationB.icone = Bouton::Icone::cycle;
    rotationB.setClickingTogglesState (true);
    rotationB.fondOn = rotationB.bordOn = pal::evolution;
    rotationB.texteOn = juce::Colour (0xff111111);
    rotationB.setTooltip (fr ("Après chaque drop, l'intensité passe à la suivante (1, 2, 3, 4, 5, puis 1). Éteint par défaut."));
    rotationAtt = std::make_unique<ButtonAttachment> (apvts, "drop_rotation", rotationB);
    addAndMakeVisible (rotationB);

    for (int i = 0; i < 4; ++i)
    {
        auto& vb = varBoutons[(size_t) i];
        vb.setButtonText ("Var");
        vb.setClickingTogglesState (true);
        vb.fondOn = vb.bordOn = pal::variation;
        vb.texteOn = juce::Colour (0xff111111);
        vb.setTooltip (fr ("Variation sur cette mesure : quelques notes ajoutées, retirées ou roulées (nouvelles à chaque cycle)."));
        varAttachments[(size_t) i] = std::make_unique<ButtonAttachment> (apvts, "var_" + juce::String (i + 1), vb);
        addAndMakeVisible (vb);
        auto& fb = fillBoutons[(size_t) i];
        fb.setButtonText ("Fill");
        fb.setClickingTogglesState (true);
        fb.fondOn = fb.bordOn = pal::fill;
        fb.texteOn = juce::Colour (0xff111111);
        fb.setTooltip (fr ("Fill à la fin de cette mesure : un nouveau break à chaque passage."));
        fillAttachments[(size_t) i] = std::make_unique<ButtonAttachment> (apvts, "fill_" + juce::String (i + 1), fb);
        addAndMakeVisible (fb);
    }

    // barre d'edition : ce que regle un glisser vertical, copie, effacement, calques, suivre
    static const char* nomsModes[] = { "Vél", "Prob", "Écart", "Roll", "Cond", "Sél." };
    static const char* aidesModes[] = { "Glisser ↕ sur une note : sa vélocité.", "Glisser ↕ sur une note : sa probabilité (par 5 %). Raccourci : Maj.",
                                        "Glisser ↕ sur une note : l'écart de vélocité aléatoire (moustache). Raccourci : Alt.",
                                        "Glisser ↕ sur une note : le roll (1, 2, 3, 4, 6, 8 coups). Raccourci : Ctrl + clic.",
                                        "Clic sur une note : sa condition suivante (1:2, 2:2, 1:4… 4:4, FILL, !FILL, PRE, PHR 1re de phrase, APF après un fill, ARC 1re de l'arc, aucune). Raccourci : Maj + Alt + clic.",
                                        "Sélection : tirer un rectangle sur une ou plusieurs pistes. Ctrl+C copier, Ctrl+X couper, Ctrl+V coller "
                                        "(sur la sélection ou la case survolée), Ctrl+D dupliquer à droite, Suppr effacer, Ctrl+A tout, Échap : plus de sélection." };
    static const ModeGlisser valeursModes[] = { ModeGlisser::vel, ModeGlisser::prob, ModeGlisser::ecart, ModeGlisser::roll, ModeGlisser::cond, ModeGlisser::selection };
    for (int i = 0; i < 6; ++i)
    {
        auto& m = modes[(size_t) i];
        // 24/12 (gestes communs, droz::ui::lireTouche) : 1 Selection, 2 Crayon, 3 Gomme, puis 4 a 8 Vel, Prob, Ecart, Roll, Cond
        const int touche = i == 5 ? 1 : i + 4;
        m.setButtonText (fr (nomsModes[i]) + " " + juce::String (touche));
        static const char* nomsLongs[] = { "Vélocité", "Probabilité", "Écart", "Roll", "Condition", "Sélection" };
        m.setTooltip (fr (nomsLongs[i]) + " (" + juce::String (touche) + ") : " + fr (aidesModes[i]));
        // 24/12 : les dessins communs (droz/icones.h), le raccourci dans le coin
        using D = void (*) (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
        static const D dessins[] = { droz::ui::dessinerVelocite, droz::ui::dessinerProbabilite, droz::ui::dessinerEcart,
                                     droz::ui::dessinerRoll, droz::ui::dessinerCondition, droz::ui::dessinerSelection };
        m.dessin = dessins[i];
        m.touche = juce::String (touche);
        if (integree() && i == 0)
        {
            // 29/12 (Zomban) : plus d'outil Crayon ; la velocite pose, enleve et regle, elle prend son dessin et sa touche
            m.dessin = droz::ui::dessinerCrayon;
            m.touche = "2";
            m.setTooltip (fr ("Écrire (2 ou B) : clic pour poser ou enlever une note, glisser ↕ pour sa vélocité, glisser de côté pour en poser plusieurs."));
        }
        if (integree() && i == 1)
            m.dessin = [] (juce::Graphics& g, juce::Rectangle<float> z, juce::Colour coul) {
                g.setColour (coul);
                g.setFont (droz::ui::caps (z.getHeight() * 0.95f));
                g.drawText ("%", z.expanded (6.0f, 3.0f), juce::Justification::centred, false);
            };
        m.setClickingTogglesState (true);
        m.setRadioGroupId (41);
        m.onClick = [this, i] {
            if (modes[(size_t) i].getToggleState())
                grille.mode = valeursModes[i];
            grille.outil = 0;
            if (grille.mode != ModeGlisser::selection)
                grille.selection = {};
            grille.repaint();
        };
        addAndMakeVisible (m);
    }
    modes[0].setToggleState (true, juce::dontSendNotification);

    pitchB.setButtonText ("Pitch");
    pitchB.dessin = droz::ui::dessinerPitch;
    pitchB.fondOn = pal::pitch.withAlpha (0.25f);
    pitchB.bordOn = pal::pitch;
    pitchB.texteOn = pal::pitch;
    pitchB.setClickingTogglesState (true);
    pitchB.setTooltip (fr ("Pitch. Mode Pitch : glisser une note vers le haut ou le bas règle sa hauteur (−12 à +12 demi-tons). "
                           "Alt + glisser sur un roll : le roll glisse (monte ou descend). Sans ce mode : Ctrl + Alt + glisser. "
                           "Un simple clic sur une note remet son pitch à 0."));
    pitchB.onClick = [this] { grille.modePitch = pitchB.getToggleState(); };
    addAndMakeVisible (pitchB);
    gammeBox.addItemList ({ "Penta mineure", "Mineure", "Majeure", "Phrygien", "Penta majeure", "Chromatique" }, 1);
    gammeBox.setTooltip (fr ("Gamme des percus mélodiques et des variations de hauteur générées."));
    addAndMakeVisible (gammeBox);

    copierB.setTooltip (fr ("Copie l'autre partie dans celle qu'on édite (pistes non verrouillées) : point de départ d'une variante."));
    copierB.onClick = [this] {
        processor.copierPartie (grille.partieVue() == 0 ? 1 : 0);
        grille.repaint();
    };
    addAndMakeVisible (copierB);
    effacerB.setButtonText ("Effacer");
    effacerB.dessin = droz::ui::dessinerEffacer;
    effacerB.setTooltip (fr ("Effacer : vide toute la grille (A et B, pistes non verrouillées) pour dessiner. Régénérer refait un groove."));
    effacerB.onClick = [this] { processor.grilleVide(); grille.repaint(); };
    addAndMakeVisible (effacerB);

    suivreB.setButtonText ("Suivre");
    suivreB.setClickingTogglesState (true);
    suivreB.setToggleState (true, juce::dontSendNotification);
    suivreB.setTooltip (fr ("Pendant la lecture, la grille montre la mesure qui joue, avec ses variations et ses fills. Se coupe dès qu'on écrit."));
    suivreB.onClick = [this] { grille.suivre = suivreB.getToggleState(); repaint (zoneSequence); };
    addAndMakeVisible (suivreB);
    calqueVar.setButtonText ("variation");
    calqueFill.setButtonText ("fill");
    for (auto* cb : { &calqueVar, &calqueFill })
    {
        cb->setClickingTogglesState (true);
        cb->setToggleState (true, juce::dontSendNotification);
        addAndMakeVisible (*cb);
    }
    calqueVar.pastille = pal::variation;
    calqueFill.pastille = pal::fill;
    calqueVar.setTooltip (fr ("Montrer les variations sur la grille (cyan) : la grille saute sur une mesure qui en a."));
    calqueFill.setTooltip (fr ("Montrer les fills sur la grille (violet) : la grille saute sur une mesure qui en a."));
    calqueVar.onClick = [this] {
        grille.voirVariations = calqueVar.getToggleState();
        if (grille.voirVariations)
            sauterAuCalque (false);
        grille.repaint();
    };
    calqueFill.onClick = [this] {
        grille.voirFills = calqueFill.getToggleState();
        if (grille.voirFills)
            sauterAuCalque (true);
        grille.repaint();
    };

    voyants.setTooltip (fr ("Voyants : vélocité et probabilité des nouvelles notes. Glisser ↕ ou molette. Ils reprennent la valeur de la note qu'on touche. Double-clic : 100."));
    addAndMakeVisible (voyants);

    addAndMakeVisible (grille);
    if (integree())
    {
        grille.surEpingler = [this] (int v, int s) { fiche.epingler (v, s); };
        addAndMakeVisible (effets);
        addChildComponent (fiche);
    }
    grille.surFillsCaches = [this] { calqueFill.setToggleState (false, juce::dontSendNotification); };
    grille.surEdition = [this] {
        suivreB.setToggleState (false, juce::dontSendNotification);
        repaint (zoneSequence);
    };

    // mutation
    dose.setTooltip (fr ("Dose : 1 = quelques pistes changent à peine, 5 = tout est recréé. Courbes CC : de 1 à 3 elles bougent un peu, à 4 une sur deux change de forme, à 5 toutes changent, cible et paramètre compris (sauf cadenas)."));
    intensite.setTooltip (fr ("Vers l'intensité : 1 = nu, 5 = sommet. Choisir ne change rien : elle s'applique au clic sur Régénérer (le groove est alors choisi parmi ceux de ce niveau). Liseré blanc = l'intensité qui joue."));
    addChildComponent (dose); // 0.16 : remplaces par les curseurs Amount et Intensite (RND facon CCB Rack)
    addChildComponent (intensite);
    muterBouton.setButtonText ("Varier");
    muterBouton.icone = Bouton::Icone::de; // 24/12 (Zomban) : le de commun a la place du texte
    muterBouton.setTooltip (mots (processor, "Varier : règle Amount (combien ça change) et Énergie (vers quel niveau), puis appuie. Quantifié : "
                                "pendant la lecture, le nouveau groove part à la mesure suivante (le bouton clignote en attendant). "
                                "Note MIDI 52 sur le canal des commandes."));
    muterBouton.texteOff = muterBouton.bordOff = pal::evolution;
    muterBouton.onClick = [this] {
        const int c = rndCible.getSelectedId() - 1; // 0.22 : cible du RND (tout ou un role)
        if (integree())
            return lancerRnd (roles.tout() ? -1 : 100 + (int) roles.masque());
        lancerRnd (c <= 0 ? -1 : 10 + c);
    };
    addAndMakeVisible (muterBouton);
    {
        // 24/12 (homogeneisation, Zomban : « fonce ») : les gestes de Cosmogony et d'Orbiter, dans le meme ordre
        using F = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)>;
        const auto fleche = [] (float ax, float ay, float bx, float by) -> F {
            return [=] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
                juce::Path p;
                droz::ui::detail::fleche (p, droz::ui::detail::en (r, ax, ay), droz::ui::detail::en (r, bx, by), r.getWidth() * 0.3f);
                g.setColour (c);
                g.strokePath (p, droz::ui::detail::trait (r));
            };
        };
        struct G { Bouton* b; int g; const char* nom; const char* aide; F d; };
        const G gs[] = {
            { &developperB, 1, "Développer", "Développer : un cran plus haut (énergie, densité, complexité). Part avec la mesure suivante.", fleche (0.1f, 0.9f, 0.9f, 0.1f) },
            { &contrasterB, 2, "Contraster", "Contraster : l'autre idée (énergie et symétrie opposées, densité inversée, autre clave).",
              [] (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
                  juce::Path p;
                  droz::ui::detail::fleche (p, droz::ui::detail::en (r, 0.05f, 0.3f), droz::ui::detail::en (r, 0.95f, 0.3f), r.getWidth() * 0.25f);
                  droz::ui::detail::fleche (p, droz::ui::detail::en (r, 0.95f, 0.72f), droz::ui::detail::en (r, 0.05f, 0.72f), r.getWidth() * 0.25f);
                  g.setColour (c);
                  g.strokePath (p, droz::ui::detail::trait (r));
              } },
            { &depouillerB, 3, "Dépouiller", "Dépouiller : l'essentiel seulement, pour un breakdown (moins dense, moins d'énergie, plus simple).", fleche (0.1f, 0.1f, 0.9f, 0.9f) } };
        for (const auto& x : gs)
        {
            x.b->setButtonText (fr (x.nom));
            x.b->setTooltip (fr (x.aide));
            x.b->dessin = x.d;
            const int ge = x.g;
            x.b->onClick = [this, ge] { geste (ge); };
            addAndMakeVisible (*x.b);
        }
    }
    for (auto* c : { &amountC, &intensiteC })
    {
        c->couleur = pal::evolution;
        c->setDessin (c == &amountC || integree() ? droz::ui::Reglage::intensite : droz::ui::Reglage::energie);
        addAndMakeVisible (*c);
    }
    amountC.setTooltip (fr ("Amount : combien Varier change le groove. 1 = quelques pistes bougent à peine, 5 = tout est recréé. "
                            "Courbes CC : de 1 à 3 elles bougent un peu, à 4 une sur deux change de forme, à 5 toutes changent (sauf cadenas). "
                            "Double-clic : 2."));
    intensiteC.setTooltip (fr ("Énergie : vers quel niveau va Varier, de 1 (groove nu) à 5 (sommet). Ne change rien tant qu'on n'appuie pas sur Varier. "
                               "Double-clic : 3."));
    if (integree())
    {
        // 02/01/2027 (Zomban) : un seul curseur ; l'ecart au pattern qui joue est fixe (PluginProcessor::doseVarier)
        amountC.setVisible (false);
        intensiteC.setTooltip (fr ("Intensité : vers quel niveau va Varier, de 1 (groove nu) à 5 (sommet). Ne change rien tant qu'on n'appuie pas sur Varier. "
                                   "Double-clic : 3."));
    }
    amountAtt = std::make_unique<SliderAttachment> (apvts, "dose", amountC);
    intensiteAtt = std::make_unique<SliderAttachment> (apvts, "intensite_visee", intensiteC);
    amountC.setDoubleClickReturnValue (true, 2.0);
    intensiteC.setDoubleClickReturnValue (true, 3.0);
    amountC.onValueChange = intensiteC.onValueChange = [this] { repaint (zoneMutation); };
    for (auto* c : { &swingC, &humainC })
    {
        c->couleur = colours::accent;
        addAndMakeVisible (*c);
    }
    swingC.setTooltip (fr ("Swing des doubles croches paires (50 % = droit). Gardé par chaque mémoire. Il s'ajoute au groove importé ou venu de Cosmogony. Double-clic : 52 %."));
    humainC.setTooltip (fr ("Humain : léger retard aléatoire et toucher propre au style. Gardé par chaque mémoire. Double-clic : 6 ms."));
    swingAtt = std::make_unique<SliderAttachment> (apvts, "swing", swingC);
    humainAtt = std::make_unique<SliderAttachment> (apvts, "humain", humainC);
    swingC.setDoubleClickReturnValue (true, 52.0);
    humainC.setDoubleClickReturnValue (true, 6.0);
    swingC.onValueChange = humainC.onValueChange = [this] { repaint (zoneMemoires); };
    grille.surDeGroupe = [this] (int g) { lancerRnd (g); };
    {
        static const char* const noms[] = { "K+S", "Hats", "Percs" };
        static const char* const bulles[] = {
            "Régénérer seulement kick et snare (4 premières pistes). Les autres pistes gardent leur pattern, les cadenas sont respectés. Note MIDI 55 sur le canal des commandes.",
            "Régénérer seulement les hats (pistes 5 à 8). Les autres pistes gardent leur pattern, les cadenas sont respectés. Note MIDI 56 sur le canal des commandes.",
            "Régénérer seulement les percussions (pistes 9 à 12). Les autres pistes gardent leur pattern, les cadenas sont respectés. Note MIDI 57 sur le canal des commandes." };
        for (int g = 0; g < 3; ++g)
        {
            auto& b = regenParties[(size_t) g];
            b.setButtonText (fr (noms[g]));
            b.setTooltip (fr (bulles[g]));
            b.texteOff = b.bordOff = pal::evolution;
            b.onClick = [this, g] { lancerRnd (g); };
            addChildComponent (b); // 0.16 (Zomban) : remplaces par les des de groupe, dans la grille
        }
    }
    // 24/12 (gestes communs) : « Suit Cosmogony » en tete (droz::gestes::Quand)
    static const char* nomsBascule[] = { "Cosmo", "Mesure", "Séquence", "Temps" }; // 0.23 (Zomban) : Cycle -> Sequence
    static const int valeursBascule[] = { 3, 1, 2, 0 };
    for (int i = 0; i < 4; ++i)
    {
        auto& bb = bascules[(size_t) i];
        bb.setButtonText (fr (nomsBascule[i]));
        bb.setTooltip (fr ("Bascule : pendant la lecture, une mémoire rappelée part quand Cosmogony le dit (sa quantification, la mesure "
                           "s'il n'est pas là), à la prochaine mesure, au début de la séquence ou au prochain temps."));
        bb.onClick = [this, i] { choisirValeur ("bascule", valeursBascule[i]); };
        addAndMakeVisible (bb);
    }

    // onglets Memoires / Jeu
    ongletMemoires.setButtonText (fr ("Mémoires"));
    ongletJeu.setButtonText ("Jeu");
    ongletMemoires.onClick = [this] { montrerOnglet (0); };
    ongletJeu.onClick = [this] { montrerOnglet (1); };
    addChildComponent (ongletMemoires); // 0.16 (Zomban) : plus d'onglets, tout est visible
    addChildComponent (ongletJeu);
    pads.setTooltip (fr ("Pad vide : ranger le groove qui joue. Pad plein : y revenir à la bascule. Maj + clic : écraser. Alt + clic : vider. "
                         "Pastille : couleur. Double-clic ou clic droit : renommer, menu. Banques : + en ajoute une (jusqu'à Z), Alt + clic retire une banque vide."));
    addAndMakeVisible (pads);
    addAndMakeVisible (jeu);
    addChildComponent (jeuGroove);
    jeu.ouvrirDosage = [this] {
        panneauDosage.maj();
        panneauDosage.setVisible (! panneauDosage.isVisible());
        panneauDosage.toFront (false);
    };
    panneauDosage.fermer = [this] { panneauDosage.setVisible (false); };
    addChildComponent (panneauDosage);
    addAndMakeVisible (courbesPanneau);
    courbesPanneau.rangerCourbe = [this] (int i) {
        processor.courbeVisee = i;
        auto c = ds_presets::fabriquer (processor, droz::biblio::sc::courbe);
        message (c && droz::biblio::enregistrer (*c) ? fr ("Courbe rangée dans la bibliothèque (Motifs › Courbe) : ") + juce::String::fromUTF8 (c->nom.c_str())
                                                     : fr ("Impossible de ranger la courbe."));
    };
    courbesPanneau.chargerCourbe = [this] (int i) {
        processor.courbeVisee = i;
        ouvrirBibliotheque (droz::biblio::sc::courbe);
    };

    // gestes
    forme.setTooltip (fr (integree() ? "Complexité, vers la droite : à quel point le rythme est imprévisible, du tout droit au très tordu. Asymétrie, vers le haut : la seconde moitié de la mesure répète la première, puis lui répond, puis s'en éloigne. Un rond cyan montre où une macro de Live les pousse. Double-clic : départ."
                                     : "Forme : vers la droite plus complexe (rolls, décalages, ghosts), vers le haut plus asymétrique. En bas à gauche : basique ; en haut à droite : le plus complexe et asymétrique. Double-clic : défaut."));
    forme.inverserY = true;
    montee.setTooltip (fr ("Énergie : vers la droite plus dense, vers le haut plus d'énergie (vélocités, open hats, accents). Double-clic : défaut."));
    montee.montrerArc = true;
    // des des gestes : comme le prototype, chaque axe tire entre 10 et 90 %
    const auto deGestes = [this] (const char* x, const char* y) {
        auto& r = juce::Random::getSystemRandom();
        regler (processor, x, static_cast<float> (juce::roundToInt ((0.1 + 0.8 * r.nextDouble()) * 100.0)));
        regler (processor, y, static_cast<float> (juce::roundToInt ((0.1 + 0.8 * r.nextDouble()) * 100.0)));
    };
    deForme.setTooltip (fr ("Forme au dé (Complexité et Asymétrie)."));
    deForme.onClick = [deGestes] { deGestes ("complexite", "symetrie"); };
    deMontee.setTooltip (fr ("Énergie au dé (Densité et Énergie)."));
    deMontee.onClick = [deGestes] { deGestes ("densite", "energie"); };
    addChildComponent (deForme); // 0.12 : plus de des sur les gestes (Zomban)
    addChildComponent (deMontee);
    addAndMakeVisible (forme);
    addAndMakeVisible (montee);

    tailleBox.addItemList ({ "75 %", "100 %", "125 %", "150 %" }, 1);
    tailleBox.setTooltip (fr ("Taille de la fenêtre (on peut aussi tirer le coin)."));
    tailleBox.setText ("Taille", juce::dontSendNotification);
    tailleBox.onChange = [this] {
        static constexpr int P[] = { 75, 100, 125, 150 };
        const int i = tailleBox.getSelectedItemIndex();
        if (i >= 0 && changerTaille)
            changerTaille (P[i]);
    };
    addChildComponent (tailleBox); // 0.16 (Zomban) : la taille passe dans le menu ⚙
    panneauPrefs.changerTaille = [this] (int pourcent) {
        if (changerTaille)
            changerTaille (pourcent);
    };
    mesureBox.addItemList ({ "4/4", "12/8 ternaire", "6/8 ternaire", "5/4", "7/8", "9/8", "5/8" }, 1);
    mesureBox.setTooltip (fr ("Mesure : 4/4, mesures ternaires (12/8, 6/8 : le temps est divisé en 3, triolets) ou impaires (5/4, 7/8, 9/8, 5/8). "
                              "Les styles en 4/4 sont convertis. Chaque piste peut aussi avoir sa propre longueur (engrenage)."));
    mesureAttachment = std::make_unique<ComboAttachment> (processor.apvts, "mesure", mesureBox);
    gammeAttachment = std::make_unique<ComboAttachment> (processor.apvts, "gamme", gammeBox);
    addAndMakeVisible (mesureBox);
    prefsB.setTooltip (fr (integree() ? "Préférences : sortie MIDI, taille de la fenêtre, lien avec Cosmogony." : "Préférences : sortie MIDI (canal) et son d'écoute."));
    prefsB.onClick = [this] {
        panneauPrefs.setVisible (! panneauPrefs.isVisible());
        panneauPrefs.toFront (false);
    };
    addAndMakeVisible (prefsB);
    panneauPrefs.fermer = [this] { panneauPrefs.setVisible (false); };
    panneauPrefs.revoirVisite = [this] {
        panneauPrefs.setVisible (false);
        lancerVisite();
    };
    addChildComponent (panneauPrefs);
    // 0.24 (Zomban) : bibliotheque visuelle, a cote de chaque de
    addChildComponent (choix);
    choix.surMessage = [this] (const juce::String& t) { message (t); };
    choix.surChange = [this] {
        majBoutons();
        grille.repaint();
        tuiles.repaint();
        repaint();
    };
    grille.surChoix = [this] (uint32_t m, const juce::String& t) { ouvrirChoix (m, t); };
    tuiles.ouvrirChoix = [this] (int ro) { ouvrirChoix (processor.pistesDuRole (ro), fr ("le rôle ") + fr (nomCourtRole (ro))); };
    choixRnd.setButtonText (fr ("Bibliothèque"));
    choixRnd.icone = Bouton::Icone::bibliotheque; // 24/12 : aussi gros que le de, a sa gauche
    choixRnd.setTooltip (fr ("Bibliothèque : choisir au lieu de tirer au dé. Cible de Varier : tout le groove (des grooves complets) ou un rôle."));
    choixRnd.onClick = [this] {
        const int c = rndCible.getSelectedId() - 1;
        if (integree())
        {
            if (ouvrirPatterns)
                ouvrirPatterns (roles.tout() ? 0u : roles.masque());
        }
        else if (c <= 0)
            ouvrirChoix (0, fr ("tout le groove"));
        else
            ouvrirChoix (processor.pistesDuRole (c), fr ("le rôle ") + fr (nomCourtRole (c)));
    };
    addAndMakeVisible (choixRnd);
    {
        const char* aides[] = {
            "Séquence : la forme du cycle (AABA, ABAB…). Chaque case est une mesure : clic = la voir et l'éditer. "
            "Var et Fill allument une variation ou un fill sur cette mesure.\nArc : sur 8 ou 16 mesures, l'énergie monte et "
            "redescend toute seule ; « Drop » le fait finir en drop.",
            "Varier : Amount dit combien le groove change (1 = il bouge à peine, 5 = tout neuf, courbes comprises), Énergie vers quel niveau. "
            "Règle les deux, puis Varier : le nouveau groove part à la mesure suivante. Pour un seul groupe : le dé de son en-tête, dans la grille.\n"
            "Drop : une montée (1 à 32 mesures) jouée comme un batteur (phrases sur 2 ou 4 mesures, fin variée), "
            "une respiration au choix, puis un impact qui relance le cycle. Si un arc tourne, l'impact tombe à sa fin. Intensité 1 léger, 3 normal, 5 abusé ; « Tournent » les fait monter d'un drop à l'autre.\n"
            "Freeze : fige et boucle la ou les dernières mesures ; le morceau continue derrière et reprend à sa place.",
            "Mémoires : clic sur un pad vide = y ranger le groove qui joue ; pad plein = y revenir à la bascule. "
            "Maj+clic : écraser. Alt+clic : vider. Clic droit : nom et couleur.\nBascule : la mémoire rappelée part à la "
            "prochaine mesure, au début du cycle ou au prochain temps. Pendant un drop, elle part à l'impact.\n"
            "Swing et Humain sont gardés par chaque mémoire.\nNotes MIDI 36 à 51 (canal des commandes) : rappeler les 16 pads de la banque affichée.",
            "Gestes : deux pads à jouer en direct.\nForme : vers la droite plus complexe, vers le haut plus asymétrique.\n"
            "Énergie : vers la droite plus dense, vers le haut plus fort (vélocités, open hats, accents).\nDouble-clic : retour au centre.",
            "Grille : le mode choisi dit ce que règle le glisser (Vél, Prob, Écart, Roll, Cond, Pitch).\n"
            "Clic : poser ou retirer un coup. Clic droit : retirer. Ctrl : roll. Maj : probabilité. Alt : écart. Maj+Alt : condition.\n"
            "Glisse le nom d'une piste vers le haut ou le bas : tous ses pas bougent ensemble (mode Glisser, Maj, Alt). Glisse sa poignée (6 points) sur un autre rôle : elle le prend.\n"
            "Les cases :\n"
            "• Barre pleine, couleur du rôle : un coup écrit. Sa hauteur = sa vélocité, plus pâle = probabilité plus basse. Elle s'éclaire quand elle joue.\n"
            "• Petites barres côte à côte : un roll (le nombre de barres = le nombre de coups).\n"
            "• Cadre en pointillés : ce qui joue en plus de ce qui est écrit. Bleu = une variation, violet = un fill, orange = les pads de jeu (Densité, Rolls). La note écrite s'efface dessous.\n"
            "• Note pâle barrée de pointillés : un coup écrit que la variation, le fill ou un pad retire.\n"
            "• Petite moustache en haut : l'écart de vélocité (le coup varie à chaque tour).\n"
            "• Case encadrée plus clair : celle sous la souris. Cases un peu plus claires : le début de chaque temps. Cases foncées en bout de ligne : au-delà de la longueur de la piste (polymétrie).\n"
            "L'export MIDI est dans le menu Export.",
            "Courbes : des CC (ou le pitch d'une piste) qui suivent le groove. Cible, paramètre, forme ; le crayon dessine. "
            "Elles bougent avec les gestes, les variations et le curseur Vie ; Varier les change à partir d'Amount 4.",
            "Jeu : Vie règle d'un geste à quel point la batterie bouge (0 = figée, 50 = normal, 100 = très vivante). "
            "« Détails » ouvre ses parts : ornements, évolution, fills, courbes.\nFill : type, longueur, cadenas, retour. "
            "Variations : changent ou fixes. Dosage : la part de chaque type de fill et de variation.\nGroove : un toucher pris d'un clip MIDI.",
        };
        for (int i = 0; i < 7; ++i)
        {
            infos[(size_t) i].setTooltip (mots (processor, aides[i]));
            addAndMakeVisible (infos[(size_t) i]);
        }
    }
    addChildComponent (visite);
    visite.fini = [] { fichierVisite().create(); };
    // une seule fois, au premier lancement dans un DAW (pas dans les tests ni les captures)
    if (processor.wrapperType != juce::AudioProcessor::wrapperType_Undefined && ! fichierVisite().existsAsFile())
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<Contenu> (this)] {
            if (sp != nullptr)
                sp->lancerVisite();
        });

    const juce::String textesVitesse[] = { fr ("×½"), fr ("×1"), fr ("×2") };
    for (int i = 0; i < 3; ++i)
    {
        auto& vb = vitesses[(size_t) i];
        vb.setButtonText (textesVitesse[i]);
        vb.setTooltip (fr ("Vitesse du motif par rapport au tempo du DAW : ×½ half-time, ×2 double-time. Le DAW garde son tempo "
                           "(un plugin ne peut pas le changer) ; l'indication « usuel » passe en orange quand on en sort."));
        vb.onClick = [this, i] { choisirValeur ("vitesse", i); };
        addAndMakeVisible (vb);
    }
    ajouterPisteB.setButtonText (fr ("+ Piste"));
    ajouterPisteB.setTooltip (fr ("Ajouter une piste libre, hors styles (jusqu'à 4) : à dessiner, ou à tirer au dé. Engrenage : note, longueur, retirer."));
    ajouterPisteB.onClick = [this] {
        processor.ajouterPiste();
        majBoutons();
        grille.repaint();
    };
    addAndMakeVisible (ajouterPisteB);
    courbesVisB.setButtonText ("Courbes");
    courbesVisB.setClickingTogglesState (true);
    courbesVisB.setToggleState (! processor.courbesMasquees.load(), juce::dontSendNotification);
    courbesVisB.setTooltip (fr ("Afficher ou masquer le panneau des courbes CC (elles continuent de jouer). Masquées : la grille prend leur place."));
    courbesVisB.onClick = [this] {
        processor.courbesMasquees = ! courbesVisB.getToggleState();
        resized();
        repaint();
    };
    addAndMakeVisible (courbesVisB);
    patternsB.setButtonText ("Patterns");
    patternsB.setTooltip (fr ("Patterns : la bibliothèque de presets Droz (patterns, réglages de jeu, trajectoire, règles, sons, kits), la capture du jam dans « À trier », une grille vide ou complétée."));
    patternsB.onClick = [this] { menuPatterns(); };
    addAndMakeVisible (patternsB);
    exportB.setButtonText ("Export MIDI");
    exportB.texteOff = exportB.bordOff = colours::accent;
    exportB.setTooltip (fr ("Export MIDI : le cycle, les parties A et B ou chaque piste, à glisser dans le DAW (ou enregistrer)."));
    exportB.onClick = [this] {
        const bool montrer = ! panneauExport.isVisible();
        if (montrer)
            panneauExport.rafraichir();
        panneauExport.setVisible (montrer);
        panneauExport.toFront (false);
    };
    addAndMakeVisible (exportB);
    panneauExport.fermer = [this] { panneauExport.setVisible (false); };
    addChildComponent (panneauExport);

    // 0.22 (Zomban, maquettes 4 et 5) ----------------------------------------------------------------
    addAndMakeVisible (tuiles);
    tuiles.lancerDe = [this] (int ro) { lancerRnd (10 + ro); };
    tuiles.ouvrirInteractions = [this] { montrerOnglet (2); };
    rndCible.addItemList ({ "Tout", "Pouls", "Backbeat", "Clave", fr ("Réponse"), fr ("Accomp.") }, 1);
    rndCible.setSelectedId (1, juce::dontSendNotification);
    rndCible.setTooltip (fr ("Ce que change Varier : tout, ou un seul rôle (les autres ne bougent pas)."));
    addChildComponent (rndCible);
    rndCible.setVisible (! integree());
    if (integree())
    {
        addAndMakeVisible (carte);
        carte.toBack();
        addAndMakeVisible (roles);
        // Drop et Freeze sont sur la page Live
        for (juce::Component* q : std::initializer_list<juce::Component*> { &dropB, &dropMonteeBox, &dropRespBox, &dropIntensite, &rotationB, &freezeB, &freezeLongueurBox, &patternsB })
            q->setVisible (false);
        developperB.setTooltip (developperB.getTooltip() + fr (" Le curseur Intensité monte d'un cran."));
        depouillerB.setTooltip (depouillerB.getTooltip() + fr (" Le curseur Intensité descend d'un cran."));
    }
    crayonB.setButtonText ("Crayon B");
    crayonB.dessin = droz::ui::dessinerCrayon;
    crayonB.touche = "2";
    crayonB.setTooltip (fr ("Crayon (2 ou B) : clic ou glisser sur les cases pour poser des notes, sans en effacer."));
    gommeB.setButtonText ("Gomme E");
    gommeB.dessin = droz::ui::dessinerGomme;
    gommeB.touche = "3";
    gommeB.setTooltip (fr ("Gomme (3 ou E) : clic ou glisser sur les cases pour effacer des notes."));
    for (auto* b : { &crayonB, &gommeB })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (41);
        addAndMakeVisible (*b);
    }
    crayonB.onClick = [this] { grille.outil = crayonB.getToggleState() ? 1 : 0; grille.selection = {}; grille.repaint(); };
    gommeB.onClick = [this] { grille.outil = gommeB.getToggleState() ? 2 : 0; grille.selection = {}; grille.repaint(); };
    for (auto* pj : { &padA, &padB, &padC, &padD })
        addAndMakeVisible (*pj);
    addAndMakeVisible (historique);
    addChildComponent (panneauStructure);
    panneauStructure.voirMesure = [this] (int b) {
        montrerOnglet (0);
        voirMesure (b);
    };
    addChildComponent (panneauInteractions);
    vieK.slider.setRange (0.0, 100.0, 1.0);
    vieAtt = std::make_unique<SliderAttachment> (apvts, "vie", vieK.slider);
    vieK.slider.setDoubleClickReturnValue (true, 50.0);
    addChildComponent (vieK); // 0.23 (Zomban) : Vie et Clave dans Avance
    claveK.slider.setRange (0.0, 100.0, 1.0);
    claveK.slider.setValue (processor.claveDose(), juce::dontSendNotification);
    claveK.slider.setDoubleClickReturnValue (true, 50.0);
    claveK.slider.onValueChange = [this] { processor.reglerClaveDose (juce::roundToInt (claveK.slider.getValue())); };
    addChildComponent (claveK);
    avanceB.setButtonText (fr ("Avancé  ›"));
    avanceB.setTooltip (fr ("Avancé : variations, fills, évolution, groove, dosage, la clave en détail."));
    avanceB.onClick = [this] { montrerOnglet (5); };
    addChildComponent (avanceB); // 0.23 : Avance est un onglet du bas
    {
        static const char* noms[] = { "Jeu", "Structure", "Interactions", "Courbes", "Mémoires", "Avancé" };
        static const char* aides[] = { "Jouer à la main : quatre pads au choix (Forme, Énergie, Rolls, Densité, Groove, Son, Clave).",
                                       "Les phrases et l'arc : séquence, longueur, formes, arc et fills dessinés au crayon, drop.",
                                       "Avec qui chaque rôle joue dans le live (suit, évite, répond…), et ce qu'il fait en fin de phrase.",
                                       "Les courbes CC (modulations) qui jouent avec le groove.",
                                       "Les mémoires (16 cases par banque) et la bascule.",
                                       "Vie, évolution, ornements, fills, variations, swing, humain, groove, clave." };
        for (int k = 0; k < 6; ++k)
        {
            auto& b = onglets[(size_t) k];
            b.setButtonText (fr (noms[k]));
            b.setTooltip (mots (processor, aides[k]));
            b.fondOn = b.bordOn = colours::accent;
            b.texteOn = juce::Colour (0xff111111);
            b.onClick = [this, k] { montrerOnglet (k); };
            addAndMakeVisible (b);
        }
    }
    {
        // 24/12 (Zomban) : la fenetre du bas et celle de droite, chacune avec la page qu'on veut, repliables
        juce::StringArray noms, aides;
        // 25/12 : Live d'abord (onglet 0 = page 6), puis les pages dans leur ordre
        static const char* n[] = { "Live", "Jeu", "Structure", "Interactions", "Courbes", "Mémoires", "Avancé" };
        static const char* a[] = { "En live : les quatre pads et les mémoires, d'un coup d'oeil.",
                                   "Jouer à la main : quatre pads au choix (Forme, Énergie, Rolls, Densité, Groove, Son, Clave).",
                                   "Les phrases et l'arc : séquence, longueur, formes, arc et fills dessinés au crayon, drop.",
                                   "Avec qui chaque rôle joue dans le live (suit, évite, répond…), et ce qu'il fait en fin de phrase.",
                                   "Les courbes CC (modulations) qui jouent avec le groove.",
                                   "Les mémoires (16 cases par banque), la bascule et les 8 dernières idées.",
                                   "Vie, évolution, ornements, fills, variations, swing, humain, groove, clave." };
        for (int k = 0; k < nbPagesUI; ++k)
        {
            const bool duRole = integree() && pageDeOnglet (k) == 2;
            const bool duPattern = integree() && k == 0; // 0.9 : « Live » n'est plus que la grande page
            const bool desRegles = integree() && pageDeOnglet (k) == 5;
            noms.add (fr (duPattern ? "Forme" : duRole ? "Rôles" : desRegles ? "Règles" : n[k]));
            aides.add (fr (desRegles ? "Ce que le batteur a le droit de faire : ce qui bouge à chaque cycle, les fills et les variations, et ce qui est toujours ou jamais joué." : duPattern ? "La forme du pattern : quatre pads (complexité, densité, groove…) et les mémoires." : duRole ? "Pour chaque rôle : son swing, son placement, avec qui il joue dans le live, ce qu'il fait en fin de phrase." : a[k]));
        }
        for (auto* en : { &enteteBas, &enteteDroite })
        {
            en->setPages (noms, aides);
            // 24/12 : un petit dessin anime par page (l'ordre des pages est celui de droz::ui::Page)
            en->dessinerIcone = [ici = integree()] (juce::Graphics& g, juce::Rectangle<float> z, int k, juce::Colour c, double t) {
                // Live : le dessin des pads (Jeu)
                const int pg = pageDeOnglet (k);
                if (ici && pg == 2)
                    return droz::reperes::dessinerRepere (g, z.withSizeKeepingCentre (15.0f, 15.0f), droz::reperes::Repere::lien, c);
                droz::ui::dessinerPage (g, z, static_cast<droz::ui::Page> (pg == pageLive ? 0 : juce::jlimit (0, 5, pg)), c, t);
            };
            const bool d = en == &enteteDroite;
            en->onChoix = [this, d] (int k) {
                const int pg = pageDeOnglet (k);
                // 25/12 : Jeu ou Memoires choisis ici alors que l'autre fenetre est sur Live : Live lui laisse la place
                if ((pg == 0 || pg == 4) && dispo.page (! d) == pageLive)
                    (d ? dispo.bas : dispo.droite) = pg == 0 ? 4 : 0;
                dispo.choisir (d, pg);
                dispo.replier (d, false);
                appliquerDisposition();
            };
            en->onReplie = [this, d] (bool r) {
                dispo.replier (d, r);
                appliquerDisposition();
            };
            addAndMakeVisible (*en);
        }
        const int pk = processor.dispositionUI.load();
        if (pk >= 0)
        {
            dispo.bas = juce::jlimit (0, nbPagesUI - 1, pk & 15);
            dispo.droite = juce::jlimit (0, nbPagesUI - 1, (pk >> 4) & 15);
            dispo.basReplie = (pk >> 8) & 1;
            dispo.droiteReplie = (pk >> 9) & 1;
            if (dispo.bas == dispo.droite)
                dispo.droite = (dispo.bas + 1) % nbPagesUI;
        }
        else
        {
            // 25/12 (Zomban : « 2 fenetres, ca deforme tout ») : une seule fenetre, en bas, sur Live ;
            // celle de droite existe toujours, repliee en bande
            // 25/12 04h29 (Zomban : « a droite avec 4 pads XY, parfait ») : a droite Jeu (4 pads), le bas replie (Memoires)
            dispo.bas = 1;
            dispo.droite = pageLive; // 04h30 : Live a droite = les 4 pads et les memoires dessous
            dispo.basReplie = true;
        }
    }
    addAndMakeVisible (poigneeBas);
    reinitB.setButtonText (fr ("Réinitialiser ▾"));
    reinitB.setTooltip (fr ("Remettre selon le style : les rôles, le swing et le placement des groupes, le style de chaque rôle, la clave."));
    reinitB.onClick = [this] { menuReinitialiser(); };
    addAndMakeVisible (reinitB);
    formeBox.setVisible (false); // 24/12 : un clic sur la lettre d'une mesure la passe de A a B
    resumeSeqB.setTooltip (fr ("Ouvrir l'onglet Structure : séquence, phrase, arc, formes, fills et drop."));
    resumeSeqB.onClick = [this] { montrerOnglet (1); };
    resumeSeqB.texteOff = colours::accent;
    resumeSeqB.bordOff = juce::Colours::transparentBlack;
    addAndMakeVisible (resumeSeqB);
    courbesVisB.setVisible (false);
    processor.courbesMasquees = false;
    for (auto* c : { &arcBoutons[0], &arcBoutons[1], &arcBoutons[2] })
        c->setVisible (false);
    arcFormeBox.setVisible (false);
    forme.setVisible (false);
    montee.setVisible (false);
    for (int i : { 0, 1, 3 })
        infos[(size_t) i].setVisible (false);

    // Apres avoir ajoute les controles : ils reprennent l'habillage.
    look.curseursPoint = true; // 24/12 : les juce::Slider restants prennent aussi le point lumineux
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);
    addMouseListener (&fermeur, true); // 24/12 : clic hors d'une fenetre ouverte = la fermer
    appliquerDisposition();
    majBoutons();
    setSize (W, H); // en dernier : resized() a besoin de tous les controles
    startTimerHz (20);
}

Contenu::~Contenu()
{
    removeMouseListener (&fermeur);
    stopTimer();
    setLookAndFeel (nullptr);
}

void Contenu::montrerOnglet (int o)
{
    // 24/12 : montrer une page. Deja visible (en bas ou a droite) : rien ne bouge ; sinon elle s'ouvre en bas.
    o = juce::jlimit (0, nbPagesUI - 1, o);
    if ((o == 0 || o == 4) && dispo.droite == pageLive && ! pageVisible (o))
        dispo.droite = o == 0 ? 4 : 0; // 25/12 : Live (a droite) laisse la place a Jeu ou Memoires
    if (! pageVisible (o))
    {
        if (dispo.droite == o && dispo.droiteReplie)
            dispo.droiteReplie = false;
        else
        {
            dispo.choisir (false, o);
            dispo.basReplie = false;
        }
    }
    appliquerDisposition();
}

void Contenu::appliquerDisposition()
{
    // 25/12 : Live montre deux pads et les memoires : l'autre fenetre ne montre alors ni Jeu ni Memoires
    for (const bool d : { false, true })
        if (dispo.page (d) == pageLive)
        {
            int& autre = d ? dispo.bas : dispo.droite;
            if (autre == 0 || autre == 4)
                autre = 1;
        }
    processor.dispositionUI = dispo.bas | (dispo.droite << 4) | ((int) dispo.basReplie << 8) | ((int) dispo.droiteReplie << 9);
    onglet = dispo.bas; // le titre du bas
    for (auto* pj : { &padA, &padB, &padC, &padD })
        pj->setVisible (pageVisible (0) || pageVisible (pageLive));
    panneauStructure.setVisible (pageVisible (1));
    arcProfondeurBox.setVisible (pageVisible (1));
    panneauInteractions.setVisible (pageVisible (2));
    if (pageVisible (2))
    {
        panneauInteractions.maj();
        if (integree())
            jeuGroove.maj();
    }
    courbesPanneau.setVisible (pageVisible (3));
    infos[5].setVisible (pageVisible (3));
    pads.setVisible (pageVisible (4) || pageVisible (pageLive));
    historique.setVisible (pageVisible (4));
    for (auto& bb : bascules)
        bb.setVisible (pageVisible (4) || pageVisible (pageLive));
    swingC.setVisible (false);
    humainC.setVisible (false);
    infos[2].setVisible (false);
    jeu.setVisible (pageVisible (5));
    jeuGroove.setVisible (integree() && pageVisible (2));
    infos[6].setVisible (false);
    if (pageVisible (5))
        jeu.maj();
    for (auto& b : onglets)
        b.setVisible (false);
    enteteBas.setEtat (ongletDePage (dispo.bas), ongletDePage (dispo.droite), dispo.basReplie);
    enteteDroite.setEtat (ongletDePage (dispo.droite), ongletDePage (dispo.bas), dispo.droiteReplie);
    if (getWidth() > 0)
        resized();
    if (pageVisible (1))
        arcProfondeurBox.toFront (false);
    repaint();
}

void Contenu::choisirValeur (const char* id, int valeur)
{
    regler (processor, id, static_cast<float> (valeur));
    majBoutons();
}

void Contenu::majBoutons()
{
    ajouterPisteB.setEnabled (processor.nbPistesActives() < dds::maxPistes);
    const int bascule = static_cast<int> (processor.apvts.getRawParameterValue ("bascule")->load());
    static const int valeursBascule[] = { 3, 1, 2, 0 };
    for (int i = 0; i < 4; ++i)
        bascules[(size_t) i].setToggleState (valeursBascule[i] == bascule, juce::dontSendNotification);
    const int vit = static_cast<int> (processor.apvts.getRawParameterValue ("vitesse")->load());
    for (int i = 0; i < 3; ++i)
        vitesses[(size_t) i].setToggleState (i == vit, juce::dontSendNotification);
    const int arc = static_cast<int> (processor.apvts.getRawParameterValue ("arc")->load());
    for (int i = 0; i < 3; ++i)
        arcBoutons[(size_t) i].setToggleState (i == arc, juce::dontSendNotification);
    arcFormeBox.setEnabled (arc > 0);
    arcProfondeurBox.setEnabled (arc > 0);
    annulerB.setEnabled (processor.peutAnnuler());
    retablirB.setEnabled (processor.peutRetablir());
    const juce::String texteCopie = grille.partieVue() == 0 ? fr ("B → A") : fr ("A → B");
    if (copierB.getButtonText() != texteCopie)
        copierB.setButtonText (texteCopie);
}

bool Contenu::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey && choix.isVisible())
    {
        choix.setVisible (false); // 0.24
        repaint();
        return true;
    }
    if (grille.commandeClavier (k)) // 0.16 : selection multipiste (copier, coller, dupliquer, effacer)
        return true;
    // 24/12 (gestes communs) : droz::ui::lireTouche, les memes touches dans tous les plugins Droz
    int n = 0;
    using Rc = droz::ui::Raccourci;
    switch (droz::ui::lireTouche (k, n))
    {
        case Rc::outil:
            if (n == 0) modes[5].triggerClick();
            else if (n == 1) (integree() ? (juce::Button&) modes[0] : (juce::Button&) crayonB).triggerClick();
            else if (n == 2) gommeB.triggerClick();
            else if (n <= 7) modes[(size_t) (n - 3)].triggerClick();
            else return false;
            return true;
        case Rc::drop: dropB.triggerClick(); return true;
        case Rc::annulerDrop:
            if (processor.dropPhase.load() == 0)
                return false;
            dropB.triggerClick(); // un second appui annule
            return true;
        case Rc::aide: lancerVisite(); return true;
        case Rc::annuler: processor.annuler(); break;
        case Rc::retablir: processor.retablir(); break;
        default: return false;
    }
    majBoutons();
    grille.repaint();
    return true;
}

void Contenu::timerCallback()
{
    majBoutons();
    {
        // 24/12 (Zomban : « des animations des menus comme dans Biocycles ») : les dessins des onglets vivent
        const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
        for (auto* en : { &enteteBas, &enteteDroite })
            if (en->isShowing())
            {
                en->temps = std::fmod (t, 3600.0);
                en->repaint();
            }
    }
    {
        // 0.16 : bouton Drop anime (arme, montee, respiration, impact)
        using Ph = droz::ui::BoutonDrop::Phase;
        const int ph = processor.dropPhase.load();
        dropB.setEtat (ph == 4 ? Ph::arme : static_cast<Ph> (juce::jlimit (0, 3, ph)), juce::jlimit (0.0f, 1.0f, processor.dropProgression.load()));
    }
    if (rndArme > -2)
    {
        // 0.16 : RND quantifie, il part juste avant la mesure suivante (ou tout de suite si l'hote ne joue pas)
        const bool joue = processor.hostPlaying.load();
        const int mj = processor.mesureJouee.load(), pj = processor.pasJoue.load();
        if (! joue || mj != rndMesure || pj >= processor.pasParMesure() - 1)
        {
            const int g = rndArme;
            rndArme = -2;
            executerRnd (g);
        }
        muterBouton.setToggleState (rndArme == -1 && (juce::Time::getMillisecondCounter() / 200) % 2 == 0, juce::dontSendNotification);
        grille.repaint();
    }
    else if (muterBouton.getToggleState())
        muterBouton.setToggleState (false, juce::dontSendNotification);
    if (const int id = 1 + static_cast<int> (processor.apvts.getRawParameterValue ("freeze_longueur")->load()); freezeLongueurBox.getSelectedId() != id)
        freezeLongueurBox.setSelectedId (id, juce::dontSendNotification);
    jeu.maj();
    courbesPanneau.maj();
    if (grille.memVel != voyantsVus[0] || grille.memProb != voyantsVus[1])
    {
        voyantsVus[0] = grille.memVel;
        voyantsVus[1] = grille.memProb;
        voyants.repaint();
    }
    dose.repaint();
    intensite.repaint();
    forme.repaint();
    montee.repaint();
    if (pads.isVisible())
        pads.repaint();
    for (int i = 0; i < 4; ++i)
    {
        const auto t = fillBoutons[(size_t) i].getToggleState() ? processor.typeFillCase (i) : juce::String();
        if (t != typesFillVus[i])
        {
            typesFillVus[i] = t;
            repaint (caseMesure (i));
        }
    }
    const int mj = processor.mesureJouee.load();
    if (mj != derniereMesure)
    {
        derniereMesure = mj;
        repaint (zoneSequence);
        repaint (juce::Rectangle<int> (gaucheX + 220, zoneGrille.getBottom(), 380, 30)); // 0.23 : mini-arc
        repaint (getLocalBounds().removeFromBottom (metrics::footer));
    }
    if (const auto tc = cosmoTexte(); tc != texteCosmo)
    {
        voyantBoson.setRelie (tc.isNotEmpty(), tc.fromFirstOccurrenceOf (": ", false, false));
        texteCosmo = tc;
        repaint (getLocalBounds().removeFromBottom (metrics::footer));
    }
    if (messageTexte.isNotEmpty() && juce::Time::getMillisecondCounter() - messageDebut >= 8000)
    {
        messageTexte = {};
        repaint (getLocalBounds().removeFromBottom (metrics::footer));
    }
    {
        // le panneau Regeneration ne se redessine que si le drop avance ou si la source change
        const float pr = processor.dropProgression.load();
        const bool src = processor.editions().sourceGrille != 0;
        if (std::abs (pr - dropVu) > 0.004f || src != sourceVue)
        {
            dropVu = pr;
            sourceVue = src;
            repaint (zoneMutation);
        }
    }
    // 0.22 : tuiles (muets, solos, coups), pads, « Avant », onglets vivants
    ++compteur;
    if (compteur % 4 == 0)
        tuiles.repaint();
    if (integree())
        fiche.tic();
    if (integree() && compteur % 4 == 0)
        effets.maj();
    if (integree() && compteur % 6 == 0)
        carte.maj();
    if (compteur % 2 == 0 && (pageVisible (0) || pageVisible (pageLive)))
        for (auto* pj : { &padA, &padB, &padC, &padD })
            pj->repaint();
    if (const int vi = (int) processor.versionIdees; vi != versionIdeesVue)
    {
        versionIdeesVue = vi;
        historique.repaint();
    }
    if (pageVisible (1) && compteur % 4 == 0)
        panneauStructure.repaint();
    if (pageVisible (2) && compteur % 20 == 0)
    {
        panneauInteractions.maj();
        if (integree())
            jeuGroove.maj();
    }
    if (compteur % 10 == 0)
    {
        for (auto* pj : { &padA, &padB, &padC, &padD })
            pj->majChoix();
        if (! claveK.slider.isMouseButtonDown())
            claveK.slider.setValue (processor.claveDose(), juce::dontSendNotification);
    }
}

void Contenu::lancerRnd (int groupe)
{
    if (! processor.hostPlaying.load())
    {
        executerRnd (groupe);
        return;
    }
    if (rndArme == groupe)
    {
        rndArme = -2; // second appui avant la mesure : on renonce
        message (fr ("Varier annulé."));
        return;
    }
    rndArme = groupe;
    rndMesure = processor.mesureJouee.load();
    message (groupe < 0 ? fr ("Varier armé : le nouveau groove part à la mesure suivante.")
                        : (groupe >= 10 ? fr ("Dé du rôle armé : il part à la mesure suivante.") : fr ("Dé du groupe armé : il part à la mesure suivante.")));
}

void Contenu::executerRnd (int groupe)
{
    if (groupe >= 100)
        processor.muterRoles ((uint32_t) (groupe - 100));
    else if (groupe >= 10)
        processor.muterRole (groupe - 10); // 0.22 : de d'un role (tuile ou cible du RND)
    else if (groupe == 3)
    {
        for (int v = dds::nbPistes; v < processor.nbPistesActives(); ++v)
            processor.tirerPiste (v);
    }
    else
        processor.muter (groupe);
    if (processor.editions().sourceGrille)
        message (fr ("Régénéré autour de ta grille (rechoisir un style y renonce)."));
    grille.repaint();
}

juce::String Contenu::getTooltip()
{
    const auto p = getMouseXYRelative();
    for (int i = 0; i < 4; ++i)
        if (croixMesure (i).expanded (3).contains (p))
            return fr ("Couper cette mesure : le cycle ne joue que les autres (1, 2 ou 3 mesures). Recliquer : elle revient.");
    for (int i = 0; i < 4; ++i)
        if (zoneLettre (i).contains (p))
            return fr ("Clic : passer cette mesure de A à B (ou de B à A). La séquence se lit dans les lettres.");
    if (enTeteEdition().contains (p))
        return fr ("Replier ou déplier la barre d'édition : la grille garde sa taille.");
    return {};
}

juce::Rectangle<int> Contenu::caseMesure (int i) const
{
    const int w = (zoneSequence.getWidth() - 3 * 8) / 4;
    return { zoneSequence.getX() + i * (w + 8), zoneSequence.getY() + 24, w, 32 }; // 24/12 : plus basse, la grille d'abord ; 0.22 : une rangee, le type du fill a cote de la lettre
}

void Contenu::mouseDown (const juce::MouseEvent& e)
{
    mesureTiree = -1;
    tirageFait = false;
    for (int i = 0; i < 4; ++i)
        if (caseMesure (i).withTrimmedRight (100).contains (e.getPosition()))
            mesureTiree = i;
}

void Contenu::mouseDrag (const juce::MouseEvent& e)
{
    // 0.12 (Zomban) : plus d'export en glissant une case de la sequence, tout passe par le menu Export MIDI
    if (mesureTiree >= 0 && e.getDistanceFromDragStart() > 6)
        tirageFait = true;
}

juce::Rectangle<float> Contenu::caseArc (int b, int Lb) const
{
    const auto rangee = juce::Rectangle<int> (zoneSequence.getX() + 12, zoneSequence.getY() + 86, zoneSequence.getWidth() - 24, 24);
    const auto barres = rangee.withTrimmedLeft (176).withTrimmedRight (130).toFloat();
    const float bw = (barres.getWidth() - (Lb - 1) * 2.0f) / Lb;
    return { barres.getX() + b * (bw + 2.0f), barres.getY(), bw, barres.getHeight() };
}

void Contenu::voirMesure (int bar)
{
    grille.mesureAffichee = bar;
    grille.suivre = false;
    suivreB.setToggleState (false, juce::dontSendNotification);
    grille.repaint();
    repaint (zoneSequence);
}

void Contenu::sauterAuCalque (bool fill)
{
    // le calque qu'on allume : la grille montre la mesure la plus proche qui l'a
    const auto cq = processor.calques();
    const int ici = grille.mesureVue(), base = grille.mesureAffichee - ((grille.mesureAffichee % 4) + 4) % 4;
    for (int d = 0; d < 4; ++d)
        for (int sgn : { 1, -1 })
        {
            const int b = ((ici + sgn * d) % 4 + 4) % 4;
            if (fill ? cq.fill[b] : cq.variation[b])
            {
                voirMesure (base + b);
                return;
            }
        }
}

void Contenu::mouseUp (const juce::MouseEvent& e)
{
    if (tirageFait)
        return;
    if (enTeteCompo().contains (e.getPosition()))
    {
        processor.compoRepliee = ! processor.compoRepliee.load(); // 0.23 : replier / deplier Compo Groove
        resized();
        repaint();
        return;
    }
    if (enTeteEdition().contains (e.getPosition()))
    {
        processor.editionRepliee = ! processor.editionRepliee.load();
        resized();
        repaint();
        return;
    }
    for (int i = 0; i < 4; ++i)
        if (zoneLettre (i).contains (e.getPosition()))
        {
            // 24/12 (Zomban) : un clic sur la lettre la passe de A a B (et de B a A)
            const int f = static_cast<int> (processor.apvts.getRawParameterValue ("forme")->load());
            regler (processor, "forme", static_cast<float> (dds::formeBasculee (f, i)));
            voirMesure (grille.mesureAffichee - ((grille.mesureAffichee % 4) + 4) % 4 + i);
            grille.repaint();
            repaint (zoneSequence);
            return;
        }
    for (int i = 0; i < 4; ++i)
        if (croixMesure (i).expanded (3).contains (e.getPosition()))
        {
            processor.basculerMesure (i); // 0.16 : ne jouer que 1, 2 ou 3 mesures du cycle
            grille.repaint();
            repaint (zoneSequence);
            return;
        }
    for (int i = 0; i < 4; ++i)
        if (caseMesure (i).withTrimmedRight (100).contains (e.getPosition()))
        {
            voirMesure (grille.mesureAffichee - ((grille.mesureAffichee % 4) + 4) % 4 + i);
        }
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto name = juce::String::fromUTF8 ("Droz Drum Sequencer").substring (5);
    if (! integree())
        droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);

    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    {
        const double bpm = processor.hostBpm.load();
        const auto usuel = ddsui::tempoUsuel (static_cast<int> (processor.apvts.getRawParameterValue ("style")->load()));
        g.setFont (droz::ui::body (13.0f));
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.5f));
        if (integree())
        {
            // sous les vitesses : le tempo du DAW, puis celui du style
            const double vu = bpm * processor.vitesse();
            juce::String t = bpm > 1.0 ? "DAW " + juce::String (bpm, std::abs (bpm - std::round (bpm)) < 0.05 ? 0 : 1) : fr ("DAW …");
            if (usuel.first > 0)
                t << fr (" · usuel ") << juce::String (usuel.first) << "-" << juce::String (usuel.second);
            g.setFont (droz::ui::body (10.5f));
            g.setColour (usuel.first > 0 && bpm > 1.0 && (vu < usuel.first - 0.5 || vu > usuel.second + 0.5) ? colours::accent : colours::dim);
            g.drawText (t, xVitesses, 82, 126, 24, juce::Justification::centredLeft);
        }
        else
            g.drawText (bpm > 1.0 ? fr ("DAW ") + juce::String (bpm, 1) : fr ("Tempo du DAW"), gaucheX + 112, 82, 100, 24, juce::Justification::centredLeft);
        if (usuel.first > 0 && ! integree())
        {
            const double effectif = bpm * processor.vitesse();
            const bool dehors = bpm > 1.0 && (effectif < usuel.first - 0.5 || effectif > usuel.second + 0.5);
            g.setColour (dehors ? colours::accent : colours::dim);
            g.setFont (droz::ui::body (11.5f));
            g.drawText (fr ("usuel ") + juce::String (usuel.first) + "-" + juce::String (usuel.second), gaucheX + 212, 82, 122, 24, juce::Justification::centredLeft);
        }
    }

    // 1 · qui mene le groove (les tuiles se dessinent elles-memes)
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    {
        // 0.23 (Zomban) : « Compo Groove », repliable d'un clic
        const bool replie = processor.compoRepliee.load();
        g.setColour (enTeteCompo().contains (getMouseXYRelative()) ? colours::text : colours::dim);
        g.drawText (fr (replie ? "▸ COMPO GROOVE" : "▾ COMPO GROOVE"), enTeteCompo(), juce::Justification::centredLeft);
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));

    }

    // Sequence : la forme, le resume (bouton vers Structure) et les 4 mesures du cycle
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (fr ("SÉQUENCE"), zoneSequence.getX(), zoneSequence.getY(), 74, 22, juce::Justification::centredLeft);
    const int formeCycle = static_cast<int> (processor.apvts.getRawParameterValue ("forme")->load());
    const int mj = processor.mesureJouee.load();
    const bool joue = processor.hostPlaying.load() && mj >= 0;
    const int vue = grille.mesureVue();
    {
        const auto cq = processor.calques();
        const auto& st = processor.structure();
        juce::String t = cq.arc > 0 ? fr ("arc ") + juce::String (cq.arc) + fr (" mesures") + (st.main ? fr (" dessiné") : juce::String()) : fr ("arc éteint");
        if (cq.arc > 0 && st.main && st.drop >= 0)
            t << fr (", drop mesure ") << (st.drop + 1);
        if (cq.arc > 0 && joue)
            t << fr (" · mesure ") << (mj % cq.arc + 1);
        t << fr ("  ·  phrase ") << (st.phrase == 0 ? fr ("de la grille") : fr ("de ") + juce::String (st.phrase) + fr (" mesures")) << fr ("  →  onglet Structure");
        if (resumeSeqB.getButtonText() != t)
            resumeSeqB.setButtonText (t);
    }
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i).toFloat();
        g.setColour (i == vue ? pal::boutonOn : colours::panel);
        g.fillRoundedRectangle (c, metrics::corner);
        g.setColour (i == vue ? pal::boutonOnLine : colours::line);
        g.drawRoundedRectangle (c.reduced (0.5f), metrics::corner, i == vue ? 1.5f : 1.0f);
        if (joue && mj % 4 == i)
        {
            g.setColour (colours::accent);
            g.fillRect (c.withTop (c.getBottom() - 3.0f).reduced (2.0f, 0.0f));
        }
        if (fillBoutons[(size_t) i].getToggleState())
        {
            // le type du prochain fill de cette mesure, entre la lettre et les boutons
            g.setColour (pal::fill);
            g.setFont (droz::ui::caps (8.5f));
            g.drawText (droz::ui::upper (processor.typeFillCase (i)), juce::Rectangle<float> (c.getX() + 66, c.getY(), c.getWidth() - 66 - 140, c.getHeight()).toNearestInt(),
                        juce::Justification::centredLeft, true);
        }
        const bool coupee = processor.mesureCoupee (i);
        g.setColour (coupee ? colours::dim.withAlpha (0.4f) : (i == vue ? colours::text : colours::dim));
        g.setFont (droz::ui::caps (20.0f));
        g.drawText (juce::String::charToString (dds::partieDe (formeCycle, i)), c.withTrimmedLeft (12).toNearestInt(), juce::Justification::centredLeft);
        {
            // 0.16 (Zomban) : petite croix = cette mesure ne joue pas (le cycle se raccourcit a 1, 2 ou 3 mesures)
            const auto cx = croixMesure (i).toFloat();
            const bool survol = cx.expanded (3.0f).contains (getMouseXYRelative().toFloat());
            g.setColour (coupee ? colours::accent : (survol ? colours::text : colours::dim.withAlpha (0.55f)));
            const auto q = cx.reduced (3.5f);
            g.drawLine (q.getX(), q.getY(), q.getRight(), q.getBottom(), coupee ? 1.8f : 1.2f);
            g.drawLine (q.getRight(), q.getY(), q.getX(), q.getBottom(), coupee ? 1.8f : 1.2f);
            if (coupee)
            {
                g.setColour (colours::background.withAlpha (0.55f));
                g.fillRoundedRectangle (c.reduced (2.0f), 2.0f);
            }
        }
    }

    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    {
        // 24/12 (Zomban) : la barre d'edition se replie d'un clic sur son titre ; la grille garde sa taille et prend la place
        const bool er = processor.editionRepliee.load();
        g.setColour (enTeteEdition().contains (getMouseXYRelative()) ? colours::text : colours::dim);
        g.drawText (fr (er ? "▸ ÉDITION" : "▾ ÉDITION"), gaucheX, barreY, 70, er ? 16 : metrics::row, juce::Justification::centredLeft);
        g.setColour (colours::dim);
    }
    {
        // 0.23 (Zomban) : mini-arc a cote des calques, pour voir ou on en est dans l'arc
        const auto cq = processor.calques();
        const int L = cq.arc;
        const int mjA = processor.mesureJouee.load();
        const bool jA = processor.hostPlaying.load() && mjA >= 0;
        const auto zr = zoneMiniArc.toFloat(); // 24/12 : a droite de la ligne sequence
        if (L > 0)
        {
            const float bw = (zr.getWidth() - 70.0f) / (float) L;
            const auto& st = processor.structure();
            for (int b = 0; b < L; ++b)
            {
                const double av = dds::arcA (cq, b);
                const float h = 3.0f + 15.0f * (float) ((av + 1.0) / 2.0);
                const bool ici = jA && mjA % L == b;
                const bool vue = ! jA && grille.mesureAffichee % L == b;
                g.setColour (ici ? colours::accent : (vue ? pal::boutonOnLine : juce::Colour (0xff4a525b)));
                g.fillRect (zr.getX() + b * bw + 0.5f, zr.getBottom() - h, std::max (1.0f, bw - 1.5f), h);
                if (st.main && st.drop == b)
                {
                    g.setColour (colours::accent);
                    g.fillRect (zr.getX() + b * bw + 0.5f, zr.getY() - 1.0f, std::max (1.0f, bw - 1.5f), 2.0f);
                }
            }
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (jA ? juce::String (mjA % L + 1) + " / " + juce::String (L) : juce::String (L) + fr (" mes."), zr.withTrimmedLeft (zr.getWidth() - 64.0f).toNearestInt(),
                        juce::Justification::centredRight);
        }
        else
        {
            g.setColour (pal::sombre);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (fr ("arc éteint"), zr.toNearestInt(), juce::Justification::centredLeft);
        }
    }

    // le bas : fond, titre de l'onglet
    {
        g.setColour (colours::panel);
        g.fillRoundedRectangle (zoneJeu.toFloat(), 4.0f);
        g.fillRoundedRectangle (zoneDroite.toFloat(), 4.0f);
        static const char* titres[] = { "JEU · À LA MAIN", "STRUCTURE · PHRASES ET ARC", "INTERACTIONS · RANGS ET LIENS", "COURBES", "", "AVANCÉ", "LIVE · GESTES ET MÉMOIRES" };
        g.setColour (colours::dim);
        g.setFont (droz::ui::caps (9.0f));
        if (! dispo.basReplie)
            g.drawText (fr (integree() && dispo.bas == 2 ? "RÔLES · SWING ET LIENS" : integree() && dispo.bas == 5 ? "RÈGLES" : titres[juce::jlimit (0, nbPagesUI - 1, dispo.bas)]), zoneJeu.getX() + 14, zoneJeu.getY() + 6, 300, 16, juce::Justification::centredLeft);
        if (pageVisible (4) || pageVisible (pageLive))
            g.drawText ("BASCULE", bascules[0].getX() - 70, bascules[0].getY(), 70, metrics::row, juce::Justification::centredLeft);
        if (pageVisible (4))
        {
            g.drawText (fr ("AVANT · LES 8 DERNIÈRES IDÉES"), historique.getX(), historique.getY() - 20, historique.getWidth(), 16, juce::Justification::centredLeft);
        }
    }

    // barre de decision
    {
        static const char* nomsDose[] = { "", "très léger", "léger", "moyen", "fort", "tout change" };
        const int d = juce::jlimit (1, 5, juce::roundToInt (amountC.getValue()));
        const int iv = juce::jlimit (1, 5, juce::roundToInt (intensiteC.getValue()));
        g.setFont (droz::ui::caps (8.5f));
        g.setColour (colours::dim);
        if (! integree())
            g.drawText ("AMOUNT", amountC.getX() - 62, amountC.getY(), 58, amountC.getHeight(), juce::Justification::centredLeft);
        g.drawText (fr (integree() ? "INTENSITÉ" : "ÉNERGIE"), intensiteC.getX() - 62, intensiteC.getY(), 58, intensiteC.getHeight(), juce::Justification::centredLeft);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (12.0f));
        if (! integree())
            g.drawText (juce::String (d), amountC.getRight() + 2, amountC.getY(), 20, amountC.getHeight(), juce::Justification::centredRight);
        g.drawText (juce::String (iv), intensiteC.getRight() + 2, intensiteC.getY(), 20, intensiteC.getHeight(), juce::Justification::centredRight);
        juce::ignoreUnused (nomsDose);
        if (rndArme != -2)
        {
            g.setColour (colours::accent);
            g.setFont (droz::ui::caps (8.5f));
            g.drawText (fr ("ARMÉ"), muterBouton.getBounds().translated (0, muterBouton.getHeight() + 1).withHeight (10), juce::Justification::centred);
        }
        if (processor.editions().sourceGrille && ! integree())
        {
            g.setFont (droz::ui::body (10.5f));
            g.drawText (fr ("autour de ma grille"), rndCible.getX(), rndCible.getBottom() + 1, 120, 12, juce::Justification::centredLeft);
        }
    }

    const int graine = static_cast<int> (processor.apvts.getRawParameterValue ("graine")->load());
    juce::String pied = ddsui::nomsStyles()[static_cast<int> (processor.apvts.getRawParameterValue ("style")->load())]
                        + fr (" · ") + dds::formeTexte (formeCycle) + fr (" · graine ") + juce::String (graine);
    pied << (joue ? fr (" · mesure ") + juce::String (mj % 4 + 1) + fr (" du cycle") : fr (" · à l'arrêt (le DAW lance la lecture)"));
    if (messageTexte.isNotEmpty() && juce::Time::getMillisecondCounter() - messageDebut < 8000)
        pied = messageTexte;
    droz::ui::drawFooter (g, getLocalBounds(), pied + fr ("   ·   Zomban & Opus"));
    if (texteCosmo.isNotEmpty())
    {
        // 0.13 : Cosmogony, a droite du pied de page, en couleur quand il mene
        auto zone = getLocalBounds().removeFromBottom (metrics::footer).reduced (metrics::margin, 0).withTrimmedLeft (getWidth() / 2 - 40);
        const bool la = true;
        if (integree())
            zone.removeFromRight (88); // la charge du processeur
        g.setColour (colours::panel);
        g.fillRect (zone.withTrimmedTop (1));
        g.setFont (droz::ui::body (11.0f));
        g.setColour (la ? colours::accent : colours::dim);
        g.drawText (texteCosmo, zone, juce::Justification::centredRight, true);
    }
}

juce::String Contenu::cosmoTexte() const
{
    droz::boson::Etat e;
    if (! bosonUI.meneurVivant ((uint64_t) juce::Time::getMillisecondCounter() + 1) || ! bosonUI.lire (e))
        return {};
    static const char* notes[] = { "do", "do#", "ré", "mib", "mi", "fa", "fa#", "sol", "lab", "la", "sib", "si" };
    static const char* modes[] = { "majeur", "mineur", "dorien", "phrygien", "lydien", "mixolydien", "locrien", "mineur harm." };
    static const char* parties[] = { "Libre", "Intro", "Couplet", "Montée", "Drop", "Respiration", "Pont", "Outro" };
    const int t = ((e.tonique + e.transposition) % 12 + 12) % 12;
    juce::String s = fr ("Cosmogony : ") + fr (notes[t]) + " " + fr (modes[juce::jlimit (0, 7, (int) e.mode)]);
    s << fr (" · ") << fr (parties[juce::jlimit (0, 7, (int) e.partie)]);
    if (e.nomPartie[0] != 0)
        s << fr (" « ") << juce::String::fromUTF8 (e.nomPartie, (int) strnlen (e.nomPartie, sizeof (e.nomPartie))) << fr (" »");
    const float eb = (e.energieBus[0] + e.energieBus[2] + e.energieBus[3]) / 3.0f;
    s << fr (" · énergie batterie ") << juce::roundToInt (eb * 100.0f) << " %";
    if (e.drop == droz::boson::PhaseDrop::montee) s << fr (" · MONTÉE");
    else if (e.drop == droz::boson::PhaseDrop::respiration) s << fr (" · RESPIRATION");
    else if (e.drop == droz::boson::PhaseDrop::impact) s << fr (" · IMPACT");
    if (processor.vieCosmogony.load())
        if (const int pv = processor.paliersVieCosmo.load(); pv != 0)
            s << fr (" · Vie ") << (pv > 0 ? "+" : "") << pv * 25 << " %";
    if (processor.tonaliteCosmogony.load())
        if (const int d = processor.decalTonalVu.load(); d != 0)
            s << fr (" · kick/snare/percs ") << (d > 0 ? "+" : "") << d << " dt";
    return s;
}

juce::File Contenu::fichierVisite()
{
    const auto d = PluginProcessor::dossierBibliotheque();
    d.createDirectory();
    return d.getChildFile ("visite-vue");
}

void Contenu::lancerVisite()
{
    std::vector<Visite::Etape> e;
    e.push_back ({ styleBox.getBounds().getUnion (patternsB.getBounds()), fr ("1 · CHOISIR"),
                   fr ("Choisis un style, ou pars d'une grille vide : Patterns > Nouveau pattern, puis Compléter ma grille."), nullptr });
    e.push_back ({ grille.getBounds().withHeight (120), fr ("2 · ÉCOUTER"),
                   fr ("Lance la lecture dans le DAW : le plugin suit son transport. Pour l'entendre sans drum rack : ⚙ > Écoute."), nullptr });
    e.push_back ({ zoneMutation.withHeight (88), fr ("3 · Varier"),
                   mots (processor, "Règle Amount (1 à 5) et Énergie, puis Varier : le nouveau groove part à la mesure suivante. "
                       "Chaque groupe de la grille a aussi son dé."), nullptr });
    e.push_back ({ dropB.getBounds().getUnion (freezeLongueurBox.getBounds()).getUnion (rotationB.getBounds()).expanded (6), fr ("4 · JOUER"),
                   fr ("Drop : une montée puis un impact, au moment voulu. Freeze : fige et boucle la mesure, le morceau continue derrière."), nullptr });
    e.push_back ({ pads.getBounds(), fr ("5 · RANGER"),
                   fr ("Clic sur un pad vide : le groove y est rangé (swing et humain compris). Clic sur un pad plein : il revient à la prochaine bascule."),
                   nullptr });
    e.push_back ({ exportB.getBounds(), fr ("6 · GLISSER"),
                   fr ("Export MIDI : glisse le cycle, une partie ou une piste dans ton DAW."), nullptr });
    visite.demarrer (std::move (e));
}

void Contenu::message (const juce::String& t)
{
    messageTexte = t;
    messageDebut = juce::Time::getMillisecondCounter();
    repaint();
}

void Contenu::demanderNom (const juce::String& titre, std::function<void (juce::String)> fait)
{
    fenetreNom = std::make_unique<juce::AlertWindow> (titre, fr ("Même nom : remplace l'ancien."), juce::MessageBoxIconType::NoIcon, this);
    fenetreNom->addTextEditor ("nom", "", fr ("Nom"));
    fenetreNom->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    fenetreNom->addButton (fr ("Annuler"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    fenetreNom->enterModalState (true, juce::ModalCallbackFunction::create ([this, garde = juce::Component::SafePointer<Contenu> (this), fait] (int r) {
        if (garde == nullptr)
            return; // fenetre fermee avec le menu ouvert : le rappel part quand meme
        const auto nom = fenetreNom != nullptr ? fenetreNom->getTextEditorContents ("nom").trim() : juce::String();
        if (r == 1 && nom.isNotEmpty())
            fait (nom);
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<Contenu> (this)] {
            if (sp != nullptr)
                sp->fenetreNom.reset();
        });
    }), false);
}

void Contenu::menuPatterns()
{
    juce::PopupMenu m;
    m.addItem (1, fr ("Bibliothèque de presets…"));
    m.addItem (2, fr ("Capturer ce pattern (« À trier »)"));
    m.addSeparator();
    m.addItem (5, fr ("Nouveau pattern (grille vide, à dessiner)"));
    m.addItem (6, fr ("Compléter ma grille (garde mes pistes, complète dans le style le plus proche)"));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&patternsB), [this, garde = juce::Component::SafePointer<Contenu> (this)] (int r) {
        if (garde == nullptr)
            return; // fenetre fermee avec le menu ouvert : le rappel part quand meme
        if (r == 1)
            ouvrirBibliotheque();
        else if (r == 2)
            message (ds_presets::capturer (processor));
        else if (r == 5)
        {
            processor.grilleVide();
            message (fr ("Grille vide : dessine quelques notes, puis Patterns > Compléter ma grille."));
        }
        else if (r == 6)
        {
            const auto lu = processor.completer();
            message (lu.isEmpty() ? fr ("Dessine d'abord quelques notes, puis Compléter.")
                                  : fr ("Complété dans l'esprit de ") + lu + fr (". Tes pistes dessinées sont gardées ; B reprend tes pistes de A ; variations et fills tirés."));
        }
        majBoutons();
        grille.repaint();
        repaint();
    });
}

void Contenu::ouvrirBibliotheque (const std::string& sc)
{
    juce::Component::SafePointer<Contenu> moi (this);
    bibliotheque.ouvrir (*this, ds_presets::client (processor, [moi] (const juce::String& t) {
                             if (moi == nullptr)
                                 return;
                             moi->message (t);
                             moi->majBoutons();
                             moi->grille.repaint();
                         }),
                         1, sc);
    if (auto* n = bibliotheque.navigateur())
        n->poserCadenas (processor.cadenas);
}

void Contenu::placerZones()
{
    // 0.23 (Zomban) : Compo Groove repliable ; 24/12 : la ligne Bibliotheque + de sous le style, une fenetre a
    // droite et une en bas (repliables), la barre d'edition repliable
    const bool replie = processor.compoRepliee.load();
    const int dw = dispo.droiteReplie ? droz::ui::EnteteOnglets::largeurRepliee : 340;
    gaucheW = W - 2 * gaucheX - dw - 12;
    // 24/12 (Zomban : « optimise ») : style et decision sur une seule ligne, tuiles compactes
    zoneMutation = { gaucheX, 52, W - 2 * gaucheX, 54 };
    zoneTuiles = { gaucheX, 128, gaucheW, replie ? 0 : 60 };
    zoneSequence = { gaucheX, replie ? 130 : 194, gaucheW, 56 };
    barreY = zoneSequence.getBottom() + 6;
    // 24/12 (Zomban) : la fenetre de droite s'arrete au-dessus de celle du bas, qui prend toute la largeur
    const int basW = W - 2 * gaucheX;
    zoneJeu = dispo.basReplie ? juce::Rectangle<int> { gaucheX, H - metrics::footer - 8 - 24, basW, 24 } : juce::Rectangle<int> { gaucheX, H - metrics::footer - 8 - hauteurBasActuelle(), basW, hauteurBasActuelle() };
    zoneOnglet = zoneJeu.withTrimmedTop (28);
    zoneMemoires = zoneOnglet;
    zoneGestes = zoneOnglet;
    const int haut = barreY + (processor.editionRepliee.load() ? 18 : 32);
    zoneGrille = { gaucheX, haut, gaucheW, zoneJeu.getY() - 8 - haut }; // « + Piste » est dans l'en-tete Compo Groove
    if (integree())
        effets.setBounds (zoneGrille.removeFromTop (26).withTrimmedBottom (4));
    zoneDroite = { W - gaucheX - dw, 112, dw, zoneJeu.getY() - 8 - 112 };
    zonePageDroite = zoneDroite.withTrimmedTop (28);
    zoneMiniArc = { zoneSequence.getX() + 760, zoneSequence.getY() + 1, juce::jmax (40, zoneSequence.getWidth() - 760), 20 };
}

void Contenu::fermerDehors (const juce::MouseEvent& e)
{
    auto* ec = e.eventComponent;
    const auto dedans = [ec] (juce::Component& c) { return ec == &c || c.isParentOf (ec); };
    const auto fermer = [this] (juce::Component& c) {
        c.setVisible (false);
        repaint();
    };
    if (choixVientDOuvrir)
        return; // le clic qui vient d'ouvrir la bibliotheque (grille, tuile) ne la referme pas
    if (choix.isVisible() && ! dedans (choix) && ! dedans (choixRnd))
        fermer (choix);
    if (panneauPrefs.isVisible() && ! dedans (panneauPrefs) && ! dedans (prefsB))
        fermer (panneauPrefs);
    if (panneauExport.isVisible() && ! dedans (panneauExport) && ! dedans (exportB))
        fermer (panneauExport);
    if (panneauDosage.isVisible() && ! dedans (panneauDosage) && ! dedans (jeu))
        fermer (panneauDosage);
}

void Contenu::geste (int ge)
{
    processor.geste (ge);
    static const char* textes[] = { "", "Développer : un cran plus haut.", "Contraster : l'autre idée.", "Dépouiller : l'essentiel seulement." };
    message (fr (textes[juce::jlimit (0, 3, ge)]));
    repaint();
}

void Contenu::basculerExport()
{
    panneauPrefs.setVisible (false);
    panneauExport.setVisible (! panneauExport.isVisible());
    if (panneauExport.isVisible())
    {
        panneauExport.rafraichir();
        panneauExport.toFront (false);
    }
    repaint();
}

void Contenu::menuReinitialiser()
{
    // 24/12 (Zomban) : remettre ce que le style decide : roles, swing et placement des groupes, style de chaque role, clave
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Remettre selon le style"));
    m.addItem (1, fr ("Les rôles des pistes"));
    m.addItem (2, fr (integree() ? "Le swing et le placement des rôles (suivent le swing général)" : "Le swing et le placement des groupes (suivent le swing général)"));
    m.addItem (3, fr ("Le style de chaque rôle (suit le style principal)"));
    m.addItem (4, fr ("La clave (celle du style, influence 50 %)"));
    m.addSeparator();
    m.addItem (9, fr ("Tout"));
    juce::Component::SafePointer<Contenu> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&reinitB), [moi] (int r) {
        if (moi == nullptr || r <= 0)
            return;
        auto& p = moi->processor;
        if (r == 1 || r == 9)
            for (int v = 0; v < dds::maxPistes; ++v)
                if (p.rolePiste (v) != 0)
                    p.reglerRole (v, 0);
        if (r == 2 || r == 9)
            for (int g = 0; g < 5; ++g)
            {
                p.reglerSwingGroupe (g, 0);
                p.reglerPlaceGroupe (g, 0);
            }
        if (r == 3 || r == 9)
            for (int g = 0; g < 3; ++g)
                p.reglerStyleGroupe (g, -1);
        if (r == 4 || r == 9)
        {
            p.reglerClaveModele (0);
            p.reglerClaveDose (50);
        }
        moi->grille.repaint();
        moi->tuiles.repaint();
        moi->message (fr ("Remis selon le style."));
        moi->repaint();
    });
}

void Contenu::placerPage (int k, juce::Rectangle<int> zo)
{
    // une page dans le rectangle de la fenetre qui la montre (large en bas, etroite a droite)
    const bool etroit = zo.getWidth() < 640;
    switch (k)
    {
        case 0:
        {
            PadJeu* pj[] = { &padA, &padB, &padC, &padD };
            if (etroit)
            {
                // 24/12 : pas plus hauts que larges (+ le menu), le reste de la fenetre reste libre
                const int pw = (zo.getWidth() - 16 - 12) / 2, ph = juce::jmin ((zo.getHeight() - 8 - 12) / 2, pw + 40);
                for (int i = 0; i < 4; ++i)
                    pj[i]->setBounds (zo.getX() + 8 + (i % 2) * (pw + 12), zo.getY() + 2 + (i / 2) * (ph + 12), pw, ph);
            }
            else
            {
                // 24/12 (Zomban : « pads immenses ») : pads a peu pres carres, la rangee centree
                const int ph = zo.getHeight() - 8;
                const int pw = juce::jmin ((zo.getWidth() - 16 - 3 * 12) / 4, ph + 110);
                const int x0 = zo.getCentreX() - (4 * pw + 3 * 12) / 2;
                for (int i = 0; i < 4; ++i)
                    pj[i]->setBounds (x0 + i * (pw + 12), zo.getY() + 2, pw, ph);
            }
            break;
        }
        case 1:
            panneauStructure.setBounds (zo);
            if (etroit)
                arcProfondeurBox.setBounds (zo.getRight() - 12 - 70, zo.getY() + 88, 70, 24);
            else
                arcProfondeurBox.setBounds (zo.getX() + 264, zo.getY() + 34, 80, 24);
            break;
        case 2:
            if (integree())
                jeuGroove.setBounds (zo.removeFromTop (etroit ? 54 : 26));
            panneauInteractions.setBounds (zo);
            break;
        case 3:
            courbesPanneau.setBounds (zo.reduced (8, 4));
            infos[5].setBounds (courbesPanneau.getRight() - 12 - 84 - 8 - 16, courbesPanneau.getY() + 6, 16, 16);
            break;
        case 4:
        {
            // Memoires : banques et pads, bascule, et les 8 dernieres idees (24/12, Zomban)
            const auto zm = zo.reduced (12, 6);
            const int bbw = etroit ? (zm.getWidth() - 70 - 12) / 4 : 104;
            if (etroit)
            {
                // 24/12 : des cases de memoire plus basses (58 px), Avant prend le reste
                const int hp = juce::jmin (32 + 4 * 58 + 3 * 6, zm.getHeight() - 96 - 22 - metrics::row - 8);
                pads.setBounds (zm.withHeight (hp));
                const int yB = pads.getBottom() + 8;
                for (int i = 0; i < 4; ++i)
                    bascules[(size_t) i].setBounds (zm.getX() + 70 + i * (bbw + 4), yB, bbw, metrics::row);
                const int yH = yB + metrics::row + 22;
                historique.setBounds (zm.getX(), yH, zm.getWidth(), juce::jmin (zm.getBottom() - yH, 136));
            }
            else
            {
                const int wH = 236;
                historique.setBounds (zm.getRight() - wH, zm.getY() + 22, wH, juce::jmin (120, zm.getHeight() - 22));
                const auto zp = zm.withTrimmedRight (wH + 20);
                const int yB = zp.getBottom() - metrics::row;
                for (int i = 0; i < 4; ++i)
                    bascules[(size_t) i].setBounds (zp.getX() + 70 + i * (bbw + 4), yB, bbw, metrics::row);
                pads.setBounds (zp.withBottom (yB - 6));
            }
            break;
        }
        case 5: jeu.setBounds (zo.reduced (4, 2)); break;
        case pageLive:
        {
            // 25/12 (Zomban : « 4 pads et les memoires dessous ») : Live = les 4 pads, puis les memoires reduites et la bascule
            PadJeu* pj[] = { &padA, &padB, &padC, &padD };
            if (etroit)
            {
                const int pw = (zo.getWidth() - 16 - 12) / 2;
                const int ph = juce::jmin (pw + 30, (zo.getHeight() - 8 - 12 - 200) / 2);
                for (int i = 0; i < 4; ++i)
                    pj[i]->setBounds (zo.getX() + 8 + (i % 2) * (pw + 12), zo.getY() + 2 + (i / 2) * (ph + 12), pw, ph);
                const auto zm = zo.withTrimmedTop (2 * ph + 12 + 10).reduced (8, 0);
                const int yB = zm.getBottom() - metrics::row - 4;
                const int bbw = (zm.getWidth() - 70 - 12) / 4;
                for (int i = 0; i < 4; ++i)
                    bascules[(size_t) i].setBounds (zm.getX() + 70 + i * (bbw + 4), yB, bbw, metrics::row);
                pads.setBounds (zm.withBottom (yB - 6));
            }
            else
            {
                const int ph = zo.getHeight() - 8;
                const int pw = juce::jmin (ph + 20, (zo.getWidth() - 60) / 8);
                for (int i = 0; i < 4; ++i)
                    pj[i]->setBounds (zo.getX() + 8 + i * (pw + 12), zo.getY() + 2, pw, ph);
                const auto zm = zo.withLeft (padD.getRight() + 20).reduced (0, 6).withTrimmedRight (12);
                const int yB = zm.getBottom() - metrics::row;
                const int bbw = juce::jmin (104, (zm.getWidth() - 70 - 12) / 4);
                for (int i = 0; i < 4; ++i)
                    bascules[(size_t) i].setBounds (zm.getX() + 70 + i * (bbw + 4), yB, bbw, metrics::row);
                pads.setBounds (zm.withBottom (yB - 6));
            }
            break;
        }
        default: break;
    }
}

int Contenu::hauteurBasActuelle() const
{
    return juce::jlimit (hauteurBasMin, hauteurBasMax, processor.hauteurBasUI.load());
}

void Contenu::reglerHauteurBas (int h)
{
    // 25/12 (Zomban : « un layout ajustable ») : tirer le bord haut de la fenetre du bas ; double-clic = hauteur de depart
    h = juce::jlimit (hauteurBasMin, hauteurBasMax, h);
    if (h == processor.hauteurBasUI.load())
        return;
    processor.hauteurBasUI = h;
    resized();
    repaint();
}

void Contenu::PoigneeBas::paint (juce::Graphics& g)
{
    // un petit trait au centre, plus visible au survol
    g.setColour (isMouseOverOrDragging() ? colours::accent : colours::line);
    const auto c = getLocalBounds().toFloat().getCentre();
    g.fillRoundedRectangle (c.x - 22.0f, c.y - 1.5f, 44.0f, 3.0f, 1.5f);
}

void Contenu::resized()
{
    placerZones();
    // en-tete : bibliotheque, style, tempo ; a droite Cosmogony, export, reglages
    // 24/12 : a gauche de la ligne de decision, sur deux rangs : style, patterns, annuler ; vitesse et tempo
    styleBox.setBounds (gaucheX, 52, 220, metrics::row);
    patternsB.setBounds (gaucheX + 224, 52, 84, metrics::row);
    // 24/12 (homogeneisation) : annuler / retablir juste avant l'engrenage
    annulerB.setBounds (W - 16 - 30 - 8 - 2 * 30 - 4, 52, 30, metrics::row);
    retablirB.setBounds (W - 16 - 30 - 8 - 30, 52, 30, metrics::row);
    tailleBox.setBounds (0, 0, 0, 0); // 0.16 : dans le menu ⚙
    voyantBoson.setVisible (! integree());
    voyantBoson.setBounds (W - 16 - 60 - 52, 8, 48, 28);
    mesureBox.setBounds (W - 16 - 64, 82, 64, metrics::row);
    prefsB.setBounds (W - 16 - 30, 52, 30, metrics::row);
    exportB.setVisible (! integree()); // dans la Drum Machine, l'icone d'export est dans l'en-tete commun
    exportB.setBounds (W - 16 - 64 - 6 - 70, 82, 70, metrics::row);
    panneauPrefs.setBounds (W - 16 - 360, 86, 360, integree() ? 382 : 720);
    visite.setBounds (getLocalBounds());
    for (int i = 0; i < 3; ++i)
        vitesses[(size_t) i].setBounds (integree() ? juce::Rectangle<int> (xVitesses + i * 36, 54, 32, metrics::row) : juce::Rectangle<int> (gaucheX + i * 36, 82, 32, metrics::row));
    if (integree())
    {
        carte.setBounds (gaucheX, 52, 236, 54);
        styleBox.setBounds (gaucheX + CartePattern::xTexte - 6, 55, 106, 24);
        patternsB.setBounds (0, 0, 0, 0);
    }
    panneauExport.setBounds (W - 16 - 440, 86, 440, 600);

    // Compo Groove : les tuiles des roles (repliables)
    tuiles.setVisible (zoneTuiles.getHeight() > 0);
    tuiles.setBounds (zoneTuiles);
    reinitB.setBounds (gaucheX + gaucheW - 132, enTeteCompo().getY() - 4, 132, 18);
    ajouterPisteB.setBounds (reinitB.getX() - 8 - 74, enTeteCompo().getY() - 4, 74, 18);

    // sequence : la forme, un resume (vers l'onglet Structure), puis les 4 mesures du cycle
    formeBox.setBounds (0, 0, 0, 0);
    resumeSeqB.setBounds (zoneSequence.getX() + 78, zoneSequence.getY(), 440, 22);
    // 24/12 (Zomban) : Variation, Fill et Suivre a droite de la ligne sequence, puis le mini-arc
    calqueVar.setBounds (zoneSequence.getX() + 526, zoneSequence.getY(), 84, 22);
    calqueFill.setBounds (zoneSequence.getX() + 614, zoneSequence.getY(), 60, 22);
    suivreB.setBounds (zoneSequence.getX() + 678, zoneSequence.getY(), 64, 22);
    for (auto& ab : arcBoutons)
        ab.setBounds (0, 0, 0, 0);
    arcFormeBox.setBounds (0, 0, 0, 0);
    arcDropB.setBounds (0, 0, 0, 0);
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i);
        fillBoutons[(size_t) i].setBounds (c.getRight() - 28 - 48, c.getY() + 5, 48, 22);
        varBoutons[(size_t) i].setBounds (c.getRight() - 28 - 48 - 4 - 48, c.getY() + 5, 48, 22);
    }

    // barre d'edition (raccourcis 1 a 6, B, E), repliable (24/12), puis la grille rangee par role
    const bool editionVue = ! processor.editionRepliee.load();
    for (juce::Component* c : { (juce::Component*) &modes[0], (juce::Component*) &modes[1], (juce::Component*) &modes[2], (juce::Component*) &modes[3],
                                (juce::Component*) &modes[4], (juce::Component*) &modes[5], (juce::Component*) &crayonB, (juce::Component*) &gommeB,
                                (juce::Component*) &pitchB, (juce::Component*) &gammeBox, (juce::Component*) &copierB, (juce::Component*) &effacerB,
                                (juce::Component*) &voyants, (juce::Component*) &infos[4] })
        c->setVisible (editionVue);
    if (integree())
    {
        crayonB.setVisible (false);
        ajouterPisteB.setVisible (false); // Ctrl + D recopie une piste sur la suivante
    }
    {
        // 24/12 : des icones (comme Biocycles) au lieu des mots, raccourci dans le coin
        // 24/12 (gestes communs) : l'ordre des touches : Selection, Crayon, Gomme, puis les modes du DS
        constexpr int bi = 36;
        int x = gaucheX + 74;
        for (juce::Component* b : { (juce::Component*) &modes[5], integree() ? (juce::Component*) &modes[0] : (juce::Component*) &crayonB, (juce::Component*) &gommeB })
        {
            b->setBounds (x, barreY, bi, metrics::row);
            x += bi + 3;
        }
        x += 10;
        for (int i = integree() ? 1 : 0; i < 5; ++i)
        {
            modes[(size_t) i].setBounds (x, barreY, bi, metrics::row);
            x += bi + 3;
        }
        x += 10;
        pitchB.setBounds (x, barreY, bi, metrics::row);
        gammeBox.setBounds (x + bi + 3, barreY, 120, metrics::row);
        x += bi + 3 + 120 + 10;
        copierB.setBounds (x, barreY, 46, metrics::row);
        effacerB.setBounds (x + 49, barreY, bi, metrics::row);
        voyants.setBounds (gaucheX + gaucheW - 150, barreY, 150, metrics::row);
    }
    grille.setBounds (zoneGrille);
    courbesVisB.setBounds (0, 0, 0, 0);

    // 24/12 (Zomban) : la ligne de decision sous le style : Bibliotheque, le de (RND), cible, Amount, Intensite, Drop, Freeze
    {
        const int y = zoneMutation.getY();
        // 24/12 (homogeneisation) : Varier, Developper, Contraster, Depouiller sur la meme ligne, dans cet ordre
        const int x0 = gaucheX + 330;
        choixRnd.setBounds (x0, y, 58, 54);
        muterBouton.setBounds (x0 + 62, y, 58, 54);
        developperB.setBounds (x0 + 124, y, 40, 54);
        contrasterB.setBounds (x0 + 167, y, 40, 54);
        depouillerB.setBounds (x0 + 210, y, 40, 54);
        rndCible.setBounds (x0 + 256, y + 15, 80, metrics::row);
        amountC.setBounds (x0 + 402, y + 3, 88, 20);
        intensiteC.setBounds (x0 + 402, y + 31, 88, 20);
        dose.setBounds (0, 0, 0, 0);
        intensite.setBounds (0, 0, 0, 0);
        for (auto& rb : regenParties)
            rb.setBounds (0, 0, 0, 0);
        dropB.setBounds (x0 + 520, y, 58, 54);
        dropMonteeBox.setBounds (x0 + 584, y, 104, metrics::row);
        dropRespBox.setBounds (x0 + 584, y + 30, 104, metrics::row);
        dropIntensite.setBounds (x0 + 694, y, 96, metrics::row);
        rotationB.setBounds (x0 + 694, y + 30, 96, metrics::row);
        freezeB.setBounds (x0 + 798, y, 58, 54);
        freezeLongueurBox.setBounds (x0 + 862, y + 15, 86, metrics::row);
        if (integree())
        {
            choixRnd.setBounds (gaucheX + 376, y, 56, 54);
            muterBouton.setBounds (gaucheX + 438, y, 56, 54);
            int x = gaucheX + 500;
            for (auto* b : { &developperB, &contrasterB, &depouillerB })
            {
                b->setBounds (x, y, 40, 54);
                x += 43;
            }
            roles.setBounds (x + 8, y, 322, 54);
            intensiteC.setBounds (gaucheX + 1044, y + 17, 208, 20);
        }
    }

    // 24/12 : le bas et la droite, chacun avec sa page (et son en-tete)
    for (auto& b : onglets)
        b.setBounds (0, 0, 0, 0);
    avanceB.setBounds (0, 0, 0, 0);
    vieK.setBounds (0, 0, 0, 0);
    claveK.setBounds (0, 0, 0, 0);
    swingC.setBounds (0, 0, 0, 0);
    humainC.setBounds (0, 0, 0, 0);
    enteteBas.setBounds (zoneJeu.getX() + 6, zoneJeu.getY() + 2, zoneJeu.getWidth() - 12, 24);
    poigneeBas.setVisible (! dispo.basReplie);
    poigneeBas.setBounds (zoneJeu.getCentreX() - 60, zoneJeu.getY() - 8, 120, 8);
    poigneeBas.setTooltip (fr ("Tirer pour régler la hauteur de la fenêtre du bas (double-clic : hauteur de départ)."));
    if (dispo.droiteReplie)
        enteteDroite.setBounds (zoneDroite);
    else
        enteteDroite.setBounds (zoneDroite.getX() + 6, zoneDroite.getY() + 2, zoneDroite.getWidth() - 12, 24);
    if (! dispo.basReplie)
        placerPage (dispo.bas, zoneOnglet);
    if (! dispo.droiteReplie)
        placerPage (dispo.droite, zonePageDroite.reduced (0, 2));
    panneauDosage.setBounds (W - 16 - 340, zoneJeu.getY() - 440, 330, 432);
    ongletMemoires.setBounds (0, 0, 0, 0);
    ongletJeu.setBounds (0, 0, 0, 0);
    {
        constexpr int t = 16;
        infos[4].setBounds (gaucheX + gaucheW - 150 - 8 - t, barreY + (metrics::row - t) / 2, t, t);
        for (int i : { 0, 1, 2, 3, 6 })
            infos[(size_t) i].setBounds (0, 0, 0, 0);
    }
    forme.setBounds (0, 0, 0, 0);
    montee.setBounds (0, 0, 0, 0);
    deForme.setBounds (0, 0, 0, 0);
    deMontee.setBounds (0, 0, 0, 0);
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p), contenu (p)
{
    addAndMakeVisible (contenu);
    contenu.changerTaille = [this] (int pourcent) { setSize (W * pourcent / 100, H * pourcent / 100); };

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (W) / H);
    // la taille gardee est rendue telle quelle (test commun) ; le contenu garde son ratio a l'interieur
    // 24/12 : la fenetre s'est elargie (fenetre de droite) ; une taille gardee a l'ancien format garde sa hauteur
    int w0 = width, h0 = height > 0 ? height : width * H / W;
    if (std::abs ((double) w0 / h0 - (double) W / H) > 0.05)
        w0 = juce::jlimit (W / 2, W * 2, h0 * W / H);
    setSize (w0, h0);
    ready = true;
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Le contenu est dessine a sa taille de base et mis a l'echelle d'un bloc (ratio garde).
    const float s = juce::jmin (getWidth() / static_cast<float> (W), getHeight() / static_cast<float> (H));
    contenu.setTransform (juce::AffineTransform::scale (s));
}

//------------------------------------------------------------------------------ ChoixPhrases (0.24)
namespace
{
constexpr int nbCartes = 12;

} // namespace

ChoixPhrases::ChoixPhrases (PluginProcessor& p) : processor (p)
{
    setRepaintsOnMouseActivity (true);
    styleBox.addItemList (ddsui::nomsStyles(), 1);
    styleBox.setTooltip (fr ("Style des idées Droz (par défaut, celui du groove)."));
    styleBox.onChange = [this] {
        page = 0;
        remplir();
    };
    addAndMakeVisible (styleBox);
    droz.setButtonText (fr ("Idées Droz"));
    droz.setTooltip (fr ("Des idées du générateur, dans le style choisi : chaque carte est un aperçu, un clic la pose."));
    droz.onClick = [this] {
        source = 0;
        page = 0;
        remplir();
    };
    mes.setButtonText (fr ("Mes phrases"));
    mes.setTooltip (fr ("Ce que tu as gardé (bouton Garder), rangé dans la bibliothèque commune (Motifs › Rythme)."));
    mes.onClick = [this] {
        source = 1;
        page = 0;
        remplir();
    };
    autres.setButtonText (fr ("Autres idées ↻"));
    autres.setTooltip (fr ("Douze nouvelles cartes."));
    autres.onClick = [this] {
        ++page;
        remplir();
    };
    garderB.setButtonText (fr ("Garder"));
    garderB.setTooltip (fr ("Ranger ce que jouent maintenant ces pistes dans Mes phrases."));
    garderB.onClick = [this] { garder(); };
    fermer.setButtonText (fr ("×"));
    fermer.setTooltip (fr ("Fermer (Échap). « Avant » ramène les idées d'avant."));
    fermer.onClick = [this] {
        setVisible (false);
        if (auto* pc = getParentComponent())
            pc->repaint();
    };
    for (auto* b : { &droz, &mes, &autres, &garderB, &fermer })
        addAndMakeVisible (*b);
    for (int i = 0; i < 6; ++i)
    {
        auto& b = intensites[(size_t) i];
        b.setButtonText (i == 0 ? fr ("Toutes") : juce::String (i));
        b.setTooltip (fr ("Intensité des idées Droz (1 très léger … 5 très chargé)."));
        b.onClick = [this, i] {
            intensiteFiltre = i;
            page = 0;
            remplir();
        };
        addAndMakeVisible (b);
    }
}

void ChoixPhrases::ouvrir (uint32_t c, const juce::String& t)
{
    cibles = c;
    titre = t;
    page = 0;
    choisie = -1;
    styleBox.setSelectedId (1 + static_cast<int> (processor.apvts.getRawParameterValue ("style")->load()), juce::dontSendNotification);
    remplir();
    setVisible (true);
    toFront (true);
}

void ChoixPhrases::remplir()
{
    cartes.clear();
    choisie = -1;
    droz.setToggleState (source == 0, juce::dontSendNotification);
    mes.setToggleState (source == 1, juce::dontSendNotification);
    styleBox.setVisible (source == 0);
    autres.setVisible (source == 0);
    for (int i = 0; i < 6; ++i)
    {
        intensites[(size_t) i].setVisible (source == 0);
        intensites[(size_t) i].setToggleState (intensiteFiltre == i, juce::dontSendNotification);
    }
    garderB.setVisible (cibles != 0);
    if (source == 0)
    {
        const int style = juce::jmax (0, styleBox.getSelectedId() - 1);
        for (int i = 0; i < nbCartes; ++i)
        {
            Carte c;
            c.style = style;
            const int k = page * nbCartes + i;
            c.graine = PluginProcessor::graineIdee (k);
            c.intensite = intensiteFiltre > 0 ? intensiteFiltre : 1 + (k % 5);
            c.kit = processor.phraseDroz (c.style, c.graine, c.intensite);
            c.nom = ddsui::nomsStyles()[style];
            c.detail = fr ("idée ") + juce::String (k + 1) + fr (" · intensité ") + juce::String (c.intensite);
            cartes.push_back (std::move (c));
        }
    }
    else
    {
        droz::biblio::Filtre f;
        f.type = droz::biblio::Type::motifs;
        f.sousCat = droz::biblio::sc::rythme;
        f.plugin = ds_presets::plugin;
        for (const auto& p : droz::biblio::chercher (f))
        {
            Carte c;
            c.presetId = p.id;
            c.nom = juce::String::fromUTF8 (p.nom.c_str());
            if (p.format == ds_presets::formatPhrase)
            {
                if (! ds_presets::lirePhraseKit (droz::biblio::lireExtension (p.contenu, ds_presets::plugin), c.kit))
                    continue;
                juce::StringArray et;
                for (const auto& e : p.etiquettes)
                    et.add (juce::String::fromUTF8 (e.c_str()));
                c.detail = et.joinIntoString (fr (" · "));
            }
            else if (cibles == 0)
            {
                // ancien pattern complet : seulement pour tout le groove, sans apercu
                c.patternBlob = droz::biblio::lireExtension (p.contenu, ds_presets::plugin);
                if (c.patternBlob.empty())
                    continue;
                c.detail = fr ("pattern complet");
            }
            else
                continue;
            cartes.push_back (std::move (c));
            if ((int) cartes.size() >= 48)
                break;
        }
    }
    repaint();
}

juce::Rectangle<int> ChoixPhrases::rectCarte (int i) const
{
    const auto zone = getLocalBounds().reduced (12).withTrimmedTop (64);
    const int cols = 4, rows = 3;
    const int w = (zone.getWidth() - (cols - 1) * 8) / cols, h = (zone.getHeight() - (rows - 1) * 8) / rows;
    const int k = i - (source == 1 ? page * nbCartes : 0);
    if (k < 0 || k >= cols * rows)
        return {};
    return { zone.getX() + (k % cols) * (w + 8), zone.getY() + (k / cols) * (h + 8), w, h };
}

void ChoixPhrases::dessinerApercu (juce::Graphics& g, juce::Rectangle<float> r, const Carte& c) const
{
    if (! c.patternBlob.empty())
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("pattern complet"), r, juce::Justification::centred);
        return;
    }
    // lignes : les pistes visees (ou toutes celles de la phrase pour tout le groove)
    std::vector<int> lignes;
    const uint32_t m = cibles != 0 ? cibles : c.kit.pistes;
    for (int v = 0; v < dds::maxPistes; ++v)
        if (((m >> v) & 1u) != 0)
            lignes.push_back (v);
    if (lignes.empty())
        return;
    // pour une cible qui n'est pas dans la phrase, la source est la premiere piste du meme role (comme a la pose)
    const auto source = [&] (int v) {
        if (((c.kit.pistes >> v) & 1u) != 0)
            return v;
        const int ro = processor.roleEffectif (v);
        for (int w = 0; w < dds::maxPistes; ++w)
            if (((c.kit.pistes >> w) & 1u) != 0 && c.kit.role[w] == ro)
                return w;
        for (int w = 0; w < dds::maxPistes; ++w)
            if (((c.kit.pistes >> w) & 1u) != 0)
                return w;
        return -1;
    };
    const int N = juce::jlimit (2, dds::maxPas, c.kit.pas);
    const float hL = r.getHeight() / (float) lignes.size(), wP = r.getWidth() / (float) N;
    for (size_t li = 0; li < lignes.size(); ++li)
    {
        const int v = lignes[li], w = source (v);
        const auto col = pal::couleurRole (w >= 0 ? c.kit.role[w] : processor.roleEffectif (v));
        for (int s = 0; s < N; ++s)
        {
            const auto cell = juce::Rectangle<float> (r.getX() + s * wP, r.getY() + li * hL, wP, hL).reduced (0.8f, hL > 6.0f ? 1.0f : 0.3f);
            g.setColour (((s / dds::pasParTemps (N)) % 2 == 0 ? pal::cellQ : pal::cell).brighter (0.12f));
            g.fillRect (cell);
            if (w >= 0 && c.kit.a[w][s].on)
            {
                const float hv = juce::jmax (1.5f, cell.getHeight() * c.kit.a[w][s].vel / 127.0f);
                g.setColour (col.withAlpha (0.35f + 0.65f * c.kit.a[w][s].prob / 100.0f));
                g.fillRect (cell.withTop (cell.getBottom() - hv));
            }
        }
    }
}

void ChoixPhrases::paint (juce::Graphics& g)
{
    g.setColour (colours::background.withAlpha (0.97f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    g.setColour (colours::accent);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 1.0f);
    g.setColour (colours::text);
    g.setFont (droz::ui::caps (10.5f));
    g.drawText (droz::ui::upper (fr ("Bibliothèque · ") + titre), 14, 8, 420, 18, juce::Justification::centredLeft, true);
    const auto souris = getMouseXYRelative();
    const int premier = source == 1 ? page * nbCartes : 0;
    if (cartes.empty())
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (source == 1 ? fr ("Rien de gardé pour l'instant. Choisis ou dessine une phrase, puis Garder.")
                                      : fr ("Aucune idée pour ce style."),
                          getLocalBounds().reduced (40), juce::Justification::centred, 3);
    }
    for (int i = premier; i < (int) cartes.size() && i < premier + nbCartes; ++i)
    {
        const auto rc = rectCarte (i);
        if (rc.isEmpty())
            continue;
        const auto rf = rc.toFloat();
        const bool survol = rc.contains (souris);
        g.setColour (colours::panel);
        g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (i == choisie ? colours::accent : (survol ? colours::text.withAlpha (0.6f) : colours::line));
        g.drawRoundedRectangle (rf.reduced (0.5f), 4.0f, i == choisie ? 1.6f : 1.0f);
        dessinerApercu (g, rf.reduced (8.0f, 8.0f).withTrimmedBottom (30.0f), cartes[(size_t) i]);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (cartes[(size_t) i].nom, rc.getX() + 8, rc.getBottom() - 34, rc.getWidth() - 16, 16, juce::Justification::centredLeft, true);
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.5f));
        g.drawText (cartes[(size_t) i].detail, rc.getX() + 8, rc.getBottom() - 18, rc.getWidth() - 16, 14, juce::Justification::centredLeft, true);
    }
    if (source == 1 && (int) cartes.size() > nbCartes)
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("page ") + juce::String (page + 1) + " / " + juce::String ((cartes.size() + nbCartes - 1) / nbCartes) + fr (" · molette ou clic droit : page suivante"),
                    getLocalBounds().removeFromBottom (14).withTrimmedLeft (14), juce::Justification::centredLeft);
    }
}

void ChoixPhrases::resized()
{
    const int w = getWidth();
    fermer.setBounds (w - 12 - 26, 6, 26, 22);
    garderB.setBounds (w - 12 - 26 - 8 - 80, 6, 80, 22);
    droz.setBounds (12, 34, 100, 24);
    mes.setBounds (116, 34, 100, 24);
    styleBox.setBounds (228, 34, 180, 24);
    for (int i = 0; i < 6; ++i)
        intensites[(size_t) i].setBounds (416 + (i == 0 ? 0 : 56 + (i - 1) * 30), 34, i == 0 ? 52 : 26, 24);
    autres.setBounds (w - 12 - 130, 34, 130, 24);
}

void ChoixPhrases::mouseUp (const juce::MouseEvent& e)
{
    if (source == 1 && e.mods.isPopupMenu() && (int) cartes.size() > nbCartes)
    {
        page = (page + 1) % (int) ((cartes.size() + nbCartes - 1) / nbCartes);
        repaint();
        return;
    }
    const int premier = source == 1 ? page * nbCartes : 0;
    for (int i = premier; i < (int) cartes.size() && i < premier + nbCartes; ++i)
        if (rectCarte (i).contains (e.getPosition()))
        {
            const auto& c = cartes[(size_t) i];
            juce::String msg;
            if (! c.patternBlob.empty())
                msg = processor.chargerPresetPattern (c.patternBlob) ? fr ("Pattern : ") + c.nom : fr ("Ce pattern est illisible : rien n'a changé.");
            else if (cibles == 0 && c.presetId.empty())
            {
                processor.choisirGroove (c.style, c.graine, c.intensite);
                msg = fr ("Groove : ") + c.nom + fr (" · ") + c.detail + fr (" (« Avant » ramène le précédent)");
            }
            else
            {
                processor.appliquerPhrase (cibles != 0 ? cibles : c.kit.pistes, c.kit);
                msg = fr ("Posé sur ") + titre + fr (" : ") + c.nom + fr (" · ") + c.detail + fr (" (« Avant » ramène le précédent)");
            }
            choisie = i;
            if (surMessage)
                surMessage (msg);
            if (surChange)
                surChange();
            repaint();
            return;
        }
}

void ChoixPhrases::mouseDoubleClick (const juce::MouseEvent& e)
{
    // 24/12 (Zomban) : le premier clic a pose la carte ; le double-clic ferme la bibliotheque
    const int premier = source == 1 ? page * nbCartes : 0;
    for (int i = premier; i < (int) cartes.size() && i < premier + nbCartes; ++i)
        if (rectCarte (i).contains (e.getPosition()))
        {
            setVisible (false);
            if (auto* pc = getParentComponent())
                pc->repaint();
            return;
        }
}

juce::String ChoixPhrases::getTooltip()
{
    const auto p = getMouseXYRelative();
    const int premier = source == 1 ? page * nbCartes : 0;
    for (int i = premier; i < (int) cartes.size() && i < premier + nbCartes; ++i)
        if (rectCarte (i).contains (p))
            return cibles == 0 ? fr ("Clic : ce groove devient le tien (style, idée, intensité). Il reste vivant : variations et fills continuent.")
                               : fr ("Clic : pose cette phrase sur ") + titre + fr (" (pas écrits en A et B). Une autre carte, un autre essai ; « Avant » revient en arrière.");
    return {};
}

void ChoixPhrases::garder()
{
    if (cibles == 0)
        return;
    const auto style = ddsui::nomsStyles()[static_cast<int> (processor.apvts.getRawParameterValue ("style")->load())];
    auto p = ds_presets::presetPhrase (processor, processor.phraseActuelle (cibles), style + fr (" · ") + titre);
    const bool ok = droz::biblio::enregistrer (p);
    if (surMessage)
        surMessage (ok ? fr ("Gardé dans Mes phrases : ") + juce::String::fromUTF8 (p.nom.c_str()) : fr ("Impossible d'écrire dans la bibliothèque."));
    if (ok && source == 1)
        remplir();
}

void Contenu::ouvrirChoix (uint32_t c, const juce::String& t)
{
    choix.setBounds (zoneGrille.getX() + 40, juce::jmax (90, zoneGrille.getY() - 40), zoneGrille.getWidth() - 80, 470);
    choix.ouvrir (c, t);
    choixVientDOuvrir = true;
    juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<Contenu> (this)] {
        if (sp != nullptr)
            sp->choixVientDOuvrir = false;
    });
}

void Contenu::paintOverChildren (juce::Graphics& g)
{
    // 0.24 : icone de la bibliotheque sur son bouton, a cote du RND
    juce::ignoreUnused (g); // 24/12 : l'icone de la bibliotheque est dessinee par son bouton
}
