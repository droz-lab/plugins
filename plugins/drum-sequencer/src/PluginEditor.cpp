#include "PluginEditor.h"
#include "Presets.h"
#include "moteur/Courbes.h"

namespace colours = droz::ui::colours;
namespace metrics = droz::ui::metrics;

namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

constexpr int W = PluginProcessor::baseWidth, H = PluginProcessor::baseHeight;
constexpr int gaucheX = 16, gaucheW = 760;
constexpr int droiteX = 792, droiteW = 312;
const juce::Rectangle<int> zoneSequence { gaucheX, 92, gaucheW, 116 };
const juce::Rectangle<int> zoneGrille { gaucheX, 250, gaucheW, 434 };
// 0.16 (Zomban) : plus d'onglets. Colonne de droite : RND + Drop, Memoires (avec swing et humain), Jeu, Gestes.
const juce::Rectangle<int> zoneMutation { droiteX, 92, droiteW, 176 };
const juce::Rectangle<int> zoneMemoires { droiteX, 276, droiteW, 248 };
const juce::Rectangle<int> zoneJeu { droiteX, 532, droiteW, 178 };
const juce::Rectangle<int> zoneGestes { droiteX, 718, droiteW, 196 };
constexpr int barreY = 218;

/** Couleurs du prototype (grille, calques, evolution). Hors de droz::ui pour l'instant : a proposer
    dans l'habillage commun (PR commun:) quand la V1 sera figee. */
namespace pal
{
const juce::Colour cell { 0xff23272c }, cellQ { 0xff2b3036 }, cellLine { 0xff363c44 }, survol { 0xff5a626b }; // 0.12 : plus visibles
const juce::Colour bouton { 0xff2c3137 }, boutonOn { 0xff4a525b }, boutonOnLine { 0xffc9ced3 };
const juce::Colour variation { 0xff3fc1d9 }, fill { 0xffb07cf2 }, evolution { 0xffffa43a }, pitch { 0xff9be7c4 };
const juce::Colour padPlein { 0xff30353b }, marche { 0xff2b3036 }, sombre { 0xff5c646c };
const juce::Colour pistes[dds::nbPistes] = {
    juce::Colour (0xfff2262e), juce::Colour (0xffb01e25), juce::Colour (0xffff7a1a), juce::Colour (0xffc45a12),
    juce::Colour (0xfff2c94c), juce::Colour (0xffe6dc8a), juce::Colour (0xfff2a93b), juce::Colour (0xffd4b254),
    juce::Colour (0xffb08560), juce::Colour (0xff62b57a), juce::Colour (0xff4fa3d9), juce::Colour (0xff8c93e0),
};
// pistes ajoutees : XCOL du prototype
const juce::Colour libres[] = { juce::Colour (0xff45c9ad), juce::Colour (0xfff27ba3), juce::Colour (0xffb48cf2), juce::Colour (0xff9ccf63) };
juce::Colour couleurPiste (int v) { return v < dds::nbPistes ? pistes[v] : libres[(v - dds::nbPistes) % 4]; }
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
    // pistes ajoutees : un 4e groupe, et les lignes se resserrent pour tenir dans la meme hauteur
    const int groupe = v < 4 ? 0 : (v < 8 ? 1 : (v < 12 ? 2 : 3));
    // 0.12 : courbes masquees = la grille grandit, les lignes aussi (jusqu'a 44 px)
    const int nbGroupes = nbV > dds::nbPistes ? 4 : 3;
    const int h = juce::jlimit (12, 44, (zone.getHeight() - nbGroupes * espaceGroupe) / std::max (1, nbV));
    const int y = zone.getY() + (groupe + 1) * espaceGroupe + v * h;
    return { zone.getX(), y, zone.getWidth(), h };
}

void Grille::calculer()
{
    vu = processor.reglages();
    versionVue = processor.versionEditionsUI();
    nbV = processor.nbPistesActives();
    const auto& ed = processor.editions();
    dds::generer (vu, a, b, &ed);
    // evolution : pendant la lecture, la grille montre le pattern du cycle qui joue
    const double evo = processor.apvts.getRawParameterValue ("evolution")->load() / 100.0;
    const int mj = processor.mesureJouee.load();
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
        evolution->cycle = -1; // la base a change : on repartira de zero
    }
    evoVue = evo;
    cacheArc.vider();
    kit = dds::kitDe (vu);
    aCalculer = false;
}

int Grille::mesureVue() const
{
    const bool joue = processor.hostPlaying.load();
    const int mj = processor.mesureJouee.load();
    const int bar = (suivre && joue && mj >= 0) ? mj : mesureAffichee;
    return ((bar % 4) + 4) % 4;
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

juce::Rectangle<int> Grille::boutonReglages (juce::Rectangle<int> zone, int v) const
{
    return boutonVerrou (zone, v).translated (-104, 0);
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
    no.addItem (2000, fr ("Celle du kit : ") + nomNote (kit.note[v]), true, note == 0);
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

    m.addSectionHeader (ddsui::nomPiste (kit, v));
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
    m.addSeparator();
    m.addItem (6000, "Solo", true, processor.reglagePiste (v, C::solo) != 0);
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
    for (int v = 0; v < nbV; ++v)
    {
        if (boutonMuet (zone, v).contains (p))
            return fr ("Couper la piste (rien n'est envoyé en MIDI). Alt + clic ou clic droit : solo (les autres pistes se taisent).");
        if (boutonSolo (zone, v).contains (p))
            return fr ("Solo : seules les pistes en solo jouent (plusieurs possibles).");
        if (boutonReglages (zone, v).contains (p))
            return fr ("Réglages de la piste : longueur (polymétrie), note MIDI, sortie de la hauteur (notes ou CC), évolution (point orange), solo.");
        if (boutonDe (zone, v).contains (p))
            return v >= dds::nbPistes ? fr ("Tirer cette piste au dé : des coups au hasard, selon la densité.")
                                      : fr ("Tirer cette piste au dé : elle change seule, dans l'esprit du style (ses notes écrites en A sont effacées).");
        if (ligne (zone, v).withWidth (largeurNoms - 142).contains (p))
            return fr ("Glisser le nom vers le haut ou le bas : tous les pas de la piste bougent ensemble, selon le mode Glisser "
                       "(Vél, Prob, Écart, Roll, Pitch). Maj : probabilité. Alt : écart.");
        if (boutonVerrou (zone, v).contains (p))
            return fr ("Verrouiller : la piste garde exactement ce qu'elle joue. Régénération, style, variations et fills ne la touchent plus.");
    }
    int v = -1, s = -1;
    if (caseSous (p, v, s))
    {
        const auto& x = base (partieVue(), v, s);
        if (! x.on)
            return fr ("Clic : poser une note (vélocité et probabilité des voyants). Glisser de côté : remplir la ligne.");
        juce::String t = fr ("Vélocité ") + juce::String (x.vel) + fr (" · probabilité ") + juce::String (x.prob) + " %";
        if (x.ecart > 1)
            t << fr (" · écart ±") << juce::String (x.ecart);
        if (x.roll > 1)
            t << fr (" · roll ×") << juce::String (x.roll);
        static const char* CDS[] = { "1:2 (mesures impaires)", "2:2 (mesures paires)", "1:4", "2:4", "3:4", "4:4", "FILL (si fill)", "!FILL (sans fill)", "PRE (comme la condition d'avant)" };
        if (x.cd >= 1 && x.cd <= 9)
            t << fr (" · condition ") << fr (CDS[x.cd - 1]);
        return t + fr ("\nGlisser ↕ : régler · clic : enlever · Ctrl : roll · Maj : probabilité · Alt : écart · Maj + Alt : condition · clic droit : effacer");
    }
    return {};
}

void Grille::mouseMove (const juce::MouseEvent& e)
{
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
        if (boutonReglages (zone, v).contains (e.getPosition()))
        {
            menuPiste (v);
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
    for (int pv = 0; pv < nbV; ++pv)
        if (ligne (zone, pv).withWidth (largeurNoms - 142).contains (e.getPosition()))
            pisteTiree = pv; // glisser le nom : de cote le clip de la piste, en hauteur tous ses pas
    if (pisteTiree >= 0)
    {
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
        if (e.mods.isShiftDown() && selection.active())
        {
            selection.v1 = v;
            selection.s1 = s;
        }
        else
            selection = { v, s, v, s };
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
    const dds::Pas cur = base (partieGeste, v, s);
    if ((e.mods.isShiftDown() && e.mods.isAltDown()) || (mode == ModeGlisser::cond && ! modePitch && ! e.mods.isPopupMenu() && cur.on))
    {
        // Maj + Alt + clic : condition suivante (aucune, 1:2, 2:2, 1:4 ... 4:4, FILL, !FILL, PRE)
        if (cur.on)
        {
            dds::Pas x = cur;
            x.cd = static_cast<uint8_t> ((cur.cd + 1) % 10);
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
    repaint();
}

void Grille::mouseDrag (const juce::MouseEvent& e)
{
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
                    bv = vv;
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
            dds::Pas x = base (partieGeste, gv, gs);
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
        const dds::Pas cur = base (partieGeste, gv, s);
        if (ajout && ! cur.on)
            processor.ecrirePas (partieGeste, gv, s, dds::note (memVel, static_cast<uint8_t> (memProb)));
        else if (! ajout && cur.on)
            processor.ecrirePas (partieGeste, gv, s, dds::Pas {});
        calculer();
        repaint();
    }
}

void Grille::mouseUp (const juce::MouseEvent&)
{
    if (selectionEnCours)
    {
        selectionEnCours = false;
        return;
    }
    if (geste == Geste::ajuster && ! bouge && (modeGeste == ModeGlisser::pitch || modeGeste == ModeGlisser::glisse))
    {
        dds::Pas x = base (partieGeste, gv, gs); // mode Pitch : un simple clic remet la hauteur a 0
        x.pt = 0;
        x.gl = 0;
        x.aPt = false;
        processor.ecrirePas (partieGeste, gv, gs, x);
        calculer();
        repaint();
    }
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
    for (int v = selection.vMin(); v <= selection.vMax(); ++v)
        for (int s = selection.sMin(); s <= selection.sMax(); ++s)
            pressePapier.push_back ({ v - selection.vMin(), s - selection.sMin(), base (partie, v, s) });
    presseH = selection.vMax() - selection.vMin() + 1;
    presseW = selection.sMax() - selection.sMin() + 1;
}

void Grille::effacerSelection()
{
    if (! selection.active())
        return;
    std::vector<PluginProcessor::CasePas> cases;
    for (int v = selection.vMin(); v <= selection.vMax(); ++v)
        for (int s = selection.sMin(); s <= std::min (selection.sMax(), longueur (v) - 1); ++s)
            cases.push_back ({ v, s, dds::Pas {} });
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
        const int v = v0 + c.dv, s = s0 + c.ds;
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
            collerA (survolV, survolS);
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

void Grille::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    const auto r = processor.reglages();
    const double evo = processor.apvts.getRawParameterValue ("evolution")->load() / 100.0;
    const int mjE = processor.mesureJouee.load();
    const int cycleE = (evo > 0.0 && processor.hostPlaying.load() && mjE >= 4) ? std::min (mjE / 4, dds::Evolution::maxCycles) : 0;
    if (aCalculer || versionVue != processor.versionEditionsUI() || std::memcmp (&r, &vu, sizeof (dds::Reglages)) != 0 || cycleE != cycleVu || evo != evoVue)
        calculer();
    const auto cq = processor.calques();
    const bool joue = processor.hostPlaying.load();
    const int mj = processor.mesureJouee.load(), pj = processor.pasJoue.load();
    const int bar = (suivre && joue && mj >= 0) ? mj : mesureAffichee;
    const bool memeMesure = joue && mj >= 0 && (mj % 4) == (bar % 4);
    const auto& ed = processor.editions();
    const bool fillsOn = processor.apvts.getRawParameterValue ("fills")->load() > 0.5f;
    const dds::Motif *A = &a, *B = &b;
    if (cq.arc > 0)
        cacheArc.motifs (vu, &ed, dds::arcQ (cq, bar), a, b, A, B);
    const auto souris = getMouseXYRelative();

    const auto zone = area.toNearestInt();
    static const char* groupes[] = { "Kick + snare", "Hats", "Percus", "Ajoutées" };
    for (int k = 0; k < nbGroupes(); ++k)
    {
        // 0.16 (Zomban) : titre du groupe, puis son de (RND du groupe, quantifie), M et S alignes sur ceux des pistes
        const auto l = ligne (zone, std::min (k * 4, nbV - 1));
        // 0.19 : le mode Entrer de Cosmogony vise ce groupe (bus 1, 3 ou 4) : titre en couleur
        const bool entre = processor.groupeEntreCosmo.load() == k;
        const auto titre = droz::ui::upper (fr (groupes[k]) + (entre ? fr (" · Cosmogony") : juce::String()));
        g.setFont (droz::ui::caps (9.5f));
        g.setColour (entre ? colours::accent : colours::dim);
        g.drawText (titre, l.getX() + 10, l.getY() - espaceGroupe + 2, boutonGroupe (zone, k, 0).getX() - l.getX() - 14, espaceGroupe - 2,
                    juce::Justification::centredLeft, true);
        const auto bd = boutonGroupe (zone, k, 0).toFloat(), bm = boutonGroupe (zone, k, 1).toFloat(), bs = boutonGroupe (zone, k, 2).toFloat();
        const bool gm = processor.groupeMuet (k), gso = processor.groupeSolo (k);
        fondBouton (g, bd, false, bd.contains (souris.toFloat()));
        fondBouton (g, bm, gm, bm.contains (souris.toFloat()));
        fondBouton (g, bs, gso, bs.contains (souris.toFloat()));
        g.setFont (droz::ui::caps (9.0f));
        g.setColour (gm ? juce::Colours::white : colours::dim);
        g.drawText ("M", bm, juce::Justification::centred);
        g.setColour (gso ? colours::accent : colours::dim);
        g.drawText ("S", bs, juce::Justification::centred);
        // de : trois points
        g.setColour (bd.contains (souris.toFloat()) ? colours::text : colours::dim);
        const auto c = bd.getCentre();
        for (auto o : { juce::Point<float> (-4.0f, -3.0f), juce::Point<float> (0.0f, 0.0f), juce::Point<float> (4.0f, 3.0f) })
            g.fillEllipse (c.x + o.x - 1.3f, c.y + o.y - 1.3f, 2.6f, 2.6f);
        g.drawRoundedRectangle (juce::Rectangle<float> (12.0f, 11.0f).withCentre (c), 2.0f, 0.9f);
        {
            // 0.17 : swing et placement du groupe, a droite de l'en-tete
            const auto rs = boutonSwingGroupe (zone, k);
            const int sw = processor.swingGroupe (k), pl = processor.placeGroupe (k);
            const bool propre = sw != 0 || pl != 0;
            juce::String t = sw != 0 ? fr ("swing ") + juce::String (sw) + " %" : fr ("swing général");
            if (pl != 0)
                t << fr (" · ") << (pl > 0 ? "+" : "") << juce::String (pl) << " ms";
            g.setFont (droz::ui::body (11.0f));
            g.setColour (propre ? colours::accent : (rs.contains (souris) ? colours::text : colours::dim.withAlpha (0.7f)));
            g.drawText (t + fr (" ▾"), rs, juce::Justification::centredRight);
        }
        if (k == 3)
        {
            g.setFont (droz::ui::caps (9.5f));
            g.setColour (colours::dim);
            g.drawText (droz::ui::upper (fr ("hors styles")), enTeteGroupe (zone, 0).withY (l.getY() - espaceGroupe + 2), juce::Justification::centredLeft);
            continue;
        }
        const auto r = enTeteGroupe (zone, k);
        const int sg = processor.styleGroupe (k);
        const bool survol = r.contains (souris);
        g.setColour (sg >= 0 ? colours::accent : (survol ? colours::text : colours::dim.withAlpha (0.7f)));
        g.setFont (droz::ui::body (11.0f));
        g.drawText (sg >= 0 ? ddsui::nomsStyles()[sg] + fr (" ▾") : fr ("style principal ▾"), r, juce::Justification::centredLeft);
    }

    for (int v = 0; v < nbV; ++v)
    {
        const auto l = ligne (zone, v);
        const bool muet = processor.piste_muette (v);
        const bool verrou = ed.verrou[v];
        const auto couleur = pal::couleurPiste (v);

        // en-tete : trait de couleur, nom, M, cadenas
        g.setColour (couleur.withMultipliedAlpha (muet ? 0.35f : 1.0f));
        g.fillRoundedRectangle ((float) l.getX() + 6, (float) l.getCentreY() - 9.0f, 3.0f, 18.0f, 1.5f);
        g.setColour (muet ? colours::dim : colours::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (ddsui::nomPiste (kit, v), l.getX() + 16, l.getY(), largeurNoms - 16 - 142, l.getHeight(), juce::Justification::centredLeft, true);
        const auto bm = boutonMuet (zone, v).toFloat(), bv = boutonVerrou (zone, v).toFloat();
        const bool solo = processor.reglagePiste (v, PluginProcessor::ChampPiste::solo) != 0;
        fondBouton (g, bm, muet, bm.contains (souris.toFloat()));
        g.setColour (muet ? juce::Colours::white : colours::dim);
        g.setFont (droz::ui::caps (10.5f));
        g.drawText ("M", bm, juce::Justification::centred);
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
            const bool poly = processor.longueurPiste (v) != 0;
            fondBouton (g, br, poly, br.contains (souris.toFloat()));
            if (dds::evolue (processor.editions(), v))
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
            const auto d = bd.withSizeKeepingCentre (11.0f, 11.0f);
            g.setColour (colours::dim);
            g.drawRoundedRectangle (d, 2.0f, 1.1f);
            const float k = d.getWidth() / 4.0f;
            for (const auto pt : { juce::Point<float> (1, 1), juce::Point<float> (3, 1), juce::Point<float> (2, 2), juce::Point<float> (1, 3), juce::Point<float> (3, 3) })
                g.fillEllipse (d.getX() + pt.x * k - 1.0f, d.getY() + pt.y * k - 1.0f, 2.0f, 2.0f);
        }
        dessinerCadenas (g, bv.withSizeKeepingCentre (12.0f, 12.0f), verrou, verrou ? juce::Colours::white : colours::dim);

        const float alphaPiste = muet ? 0.35f : 1.0f;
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

            // calques (variations, fills) : sur les pistes a la longueur de la mesure ; les autres montrent leur motif
            const bool aMesure = lenP == N;
            const int partie = dds::partieDe (r.forme, ((bar % 4) + 4) % 4) == 'B' ? 1 : 0;
            const auto& b0 = (partie == 1 ? *B : *A).pistes[v].pas[s];
            dds::Case cs { b0, dds::Origine::base };
            if (aMesure)
                cs = dds::caseJouee (r, kit, cq, *A, *B, bar, s, v, ! verrou, fillsOn && ! verrou);
            const bool calque = cs.origine != dds::Origine::base
                                && ((cs.origine == dds::Origine::variation && voirVariations) || (cs.origine == dds::Origine::fill && voirFills));
            const auto colCalque = cs.origine == dds::Origine::fill ? pal::fill : pal::variation;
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
            if (xp.on && xp.cd >= 1 && xp.cd <= 9 && c.getWidth() > 14.0f)
            {
                static const char* CDS[] = { "1:2", "2:2", "1:4", "2:4", "3:4", "4:4", "FILL", "!FILL", "PRE" };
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
        auto r1 = rectCase (zone, selection.vMin(), selection.sMin());
        auto r2 = rectCase (zone, selection.vMax(), selection.sMax());
        const auto sel = r1.getUnion (r2).expanded (2.0f);
        g.setColour (colours::accent.withAlpha (0.10f));
        g.fillRoundedRectangle (sel, 3.0f);
        g.setColour (colours::accent);
        g.drawRoundedRectangle (sel, 3.0f, 1.4f);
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
    const float pasX = std::min (30.0f, (getWidth() - 96.0f) / (float) n);
    return { getWidth() - (n - k) * pasX + 4.0f, 0.0f, pasX - 4.0f, 22.0f };
}

juce::Rectangle<float> PadsMemoire::pad (int i) const
{
    const float gapp = 6.0f, haut = 32.0f;
    const float w = (getWidth() - 3 * gapp) / 4.0f, h = (getHeight() - haut - 3 * gapp) / 4.0f;
    return { (i % 4) * (w + gapp), haut + (i / 4) * (h + gapp), w, h };
}

void PadsMemoire::paint (juce::Graphics& g)
{
    const int active = processor.memoireActive.load(), attente = processor.memoireEnAttente.load();
    const char lettre = static_cast<char> ('A' + banque);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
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
        const auto txt = c.withTrimmedLeft (10.0f).reduced (0.0f, 5.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (10.5f));
        g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> (lettre)) + juce::String (i + 1), txt.withHeight (14.0f),
                    juce::Justification::centredLeft);
        g.setColour (mem.pleine ? colours::text.withAlpha (0.85f) : colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (mem.pleine ? mem.nom : fr ("vide"), txt.withTop (txt.getBottom() - 14.0f).withTrimmedRight (4.0f), juce::Justification::centredLeft, true);
        if (mem.pleine)
        {
            const auto p = pastille (i);
            g.setColour (col);
            g.fillRoundedRectangle (p, 5.0f);
            g.setColour (juce::Colours::white.withAlpha (0.13f));
            g.drawRoundedRectangle (p.expanded (0.5f), 5.0f, 1.0f);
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
        if (pad (i).contains (e.position) && processor.memoire (banque * 16 + i).pleine && ! pastille (i).contains (e.position))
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
                case 1: moi->processor.rangerMemoire (m); break;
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
    if (pleine && pastille (i).contains (e.position))
        choisirCouleur (m);
    else if (pleine && e.mods.isAltDown())
        processor.viderMemoire (m);
    else if (! pleine || e.mods.isShiftDown())
        processor.rangerMemoire (m);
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

void PointInfo::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto c = isMouseOver() ? colours::text : colours::dim;
    g.setColour (c);
    g.drawEllipse (r, 1.2f);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("i", r, juce::Justification::centred, false);
}

void PointInfo::mouseUp (const juce::MouseEvent&)
{
    auto* texte = new juce::Label ({}, getTooltip());
    texte->setFont (droz::ui::body (13.0f));
    texte->setColour (juce::Label::textColourId, colours::text);
    texte->setJustificationType (juce::Justification::topLeft);
    juce::Font f = droz::ui::body (13.0f);
    juce::AttributedString as; as.append (getTooltip(), f);
    juce::TextLayout tl; tl.createLayout (as, 320.0f);
    texte->setSize (340, (int) tl.getHeight() + 16);
    auto* haut = getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously (std::unique_ptr<juce::Component> (texte), haut->getLocalArea (this, getLocalBounds()), haut);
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
    if (icone == Icone::flocon)
    {
        // flocon : six branches, chacune avec deux petites pointes
        const float t = std::min (r.getHeight() - 8.0f, 17.0f), R = t * 0.5f;
        const juce::Point<float> c0 (r.getCentreX(), r.getCentreY());
        g.setColour (on ? couleurTexte : pal::variation);
        juce::Path f;
        for (int k = 0; k < 6; ++k)
        {
            const float a = juce::MathConstants<float>::pi * (0.5f + k / 3.0f);
            const juce::Point<float> u (std::cos (a), -std::sin (a)), n (-u.y, u.x);
            const auto bout = c0 + u * R, m = c0 + u * (R * 0.55f);
            f.startNewSubPath (c0);
            f.lineTo (bout);
            f.startNewSubPath (m + (u * (R * 0.25f)) + n * (R * 0.28f));
            f.lineTo (m);
            f.lineTo (m + (u * (R * 0.25f)) - n * (R * 0.28f));
        }
        g.strokePath (f, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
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
        g.setColour (pal::couleurPiste (n.piste));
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
            t.regler (o, ddsui::nomPiste (kit, v), "note " + juce::String (kit.note[v]));
            t.setVisible (true);
            t.getProperties().set ("rang", nbPistesVisibles++);
        }
        else
            t.setVisible (false);
    }
    setSize (getWidth(), 266 + (nbPistesVisibles + 1) / 2 * 44 + 48);
    resized();
    repaint();
}

void PanneauExport::paint (juce::Graphics& g)
{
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
void Curseur::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (6.0f, 0.0f);
    const float cy = r.getCentreY();
    const float p = r.getX() + r.getWidth() * static_cast<float> (valueToProportionOfLength (getValue()));
    const float a = isEnabled() ? 1.0f : 0.35f;
    g.setColour (juce::Colour (0xff3a4047).withMultipliedAlpha (a));
    g.fillRoundedRectangle (r.getX(), cy - 2.0f, r.getWidth(), 4.0f, 2.0f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillRoundedRectangle (r.getX(), cy - 2.0f, p - r.getX(), 4.0f, 2.0f);
    g.setColour (couleur.withAlpha (0.25f * a));
    g.fillEllipse (p - 8.0f, cy - 8.0f, 16.0f, 16.0f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillEllipse (p - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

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
        case de:
        {
            const auto d = c.reduced (0.5f);
            g.drawRoundedRectangle (d, 2.5f, 1.3f);
            const float k = d.getWidth() / 4.0f;
            for (const auto pt : { juce::Point<float> (1, 1), juce::Point<float> (3, 1), juce::Point<float> (2, 2), juce::Point<float> (1, 3), juce::Point<float> (3, 3) })
                g.fillEllipse (d.getX() + pt.x * k - 1.3f, d.getY() + pt.y * k - 1.3f, 2.6f, 2.6f);
            break;
        }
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
PanneauJeu::PanneauJeu (PluginProcessor& p) : processor (p)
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
    dosageB.setTooltip (fr ("Dosage : la part de chaque type de fill (caisse, toms, hats, coupure, percus, unisson, silence, break, batteur) "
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
    addAndMakeVisible (detailsB);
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
    typeFill.addItemList ({ "auto (selon le style)", "type qui tourne", "Caisse", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" }, 1);
    typeFill.setTooltip (fr ("Chaque fill invente un nouveau break. Auto : type selon le style. Type qui tourne : le type change à chaque fill, "
                             "voisin du précédent (du plus calme au plus fort). Ou un type fixe. Batteur : un vrai break qui passe par tout le kit "
                             "(kick, caisse, toms de l'aigu au grave, hats, percus, ratchets, accents), d'après le moteur de Patafill."));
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
    maj();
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
    importerB.setVisible (! g && ! details);
    doseGroove.setVisible (g && ! details);
    retirerGroove.setVisible (g && ! details);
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
    claveBox.setVisible (! details);
    claveDoseC.setVisible (! details);
    if (! claveDoseC.isMouseButtonDown())
        claveDoseC.setValue (processor.claveDose(), juce::dontSendNotification);
}

void PanneauJeu::paint (juce::Graphics& g)
{
    g.setFont (droz::ui::body (14.0f)); // 0.12 (Zomban) : noms plus grands
    for (const auto& l : lignes)
    {
        if (! l.curseur.isVisible())
            continue;
        const auto b = l.curseur.getBounds();
        const bool court = b.getX() != 106; // 0.16 : Details, Fills et Courbes sur une meme ligne
        g.setColour (l.id == "swing" || l.id == "humain" ? colours::text.withAlpha (0.75f) : l.couleur);
        g.setFont (droz::ui::body (court ? 12.0f : 14.0f));
        g.drawText (l.nom, court ? b.getX() - 58 : 12, b.getY(), court ? 56 : 92, b.getHeight(), juce::Justification::centredLeft);
        g.setColour (colours::text);
        const auto txt = l.id == "humain" ? juce::String (juce::roundToInt (l.curseur.getValue())) + " ms" : juce::String (juce::roundToInt (l.curseur.getValue())) + " %";
        g.drawText (txt, b.getRight() + 2, b.getY(), court ? 30 : 44, b.getHeight(), juce::Justification::centredRight);
        g.setFont (droz::ui::body (14.0f));
    }
    const auto lbl = [&] (const juce::String& t, juce::Colour c, juce::Rectangle<int> r) {
        g.setColour (c);
        g.drawText (t, 12, r.getY(), 92, r.getHeight(), juce::Justification::centredLeft);
    };
    if (details)
    {
        lbl ("Retour", pal::evolution, retourBox.getBounds());
        return;
    }
    lbl ("Variations", pal::variation, changent.getBounds());
    lbl ("Groove", colours::text.withAlpha (0.75f), importerB.getBounds());
    lbl ("Clave", pal::evolution, claveBox.getBounds());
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
    if (processor.editions().groove != 0)
    {
        const auto b = doseGroove.getBounds();
        g.setColour (colours::text);
        g.drawFittedText (juce::String::fromUTF8 (processor.editions().grooveNom), 106, b.getY(), b.getX() - 110, b.getHeight(), juce::Justification::centredLeft, 1);
        g.drawText (juce::String (juce::roundToInt (doseGroove.getValue())) + " %", b.getRight() + 2, b.getY(), 40, b.getHeight(), juce::Justification::centredRight);
    }
    if (message.isNotEmpty())
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (10.5f));
        g.drawFittedText (message, 12, claveBox.getBottom() + 4, getWidth() - 24, getHeight() - claveBox.getBottom() - 6, juce::Justification::topLeft, 2);
    }
}

void PanneauJeu::resized()
{
    // 0.16 : la Vie en tete ; puis Fill, Variations + Dosage, Groove. « Détails » montre les parts de la Vie a la place.
    // Swing et Humain sont passes dans le bloc Memoires (Contenu).
    const int w = getWidth();
    int y = 4;
    const auto ligne = [&] (Ligne& l, int reserveDroite) {
        l.curseur.setVisible (true);
        l.curseur.setBounds (106, y, w - 106 - 12 - 48 - reserveDroite, 24);
        y += 27;
    };
    for (auto& l : lignes)
        l.curseur.setVisible (false);
    detailsB.setBounds (w - 12 - 64, y, 64, 24);
    ligne (lignes[0], 64 + 4);
    y += 3;
    const bool d = details;
    for (juce::Component* c : { (juce::Component*) &fills, (juce::Component*) &typeFill, (juce::Component*) &longueurFill, (juce::Component*) &verrouFill,
                                (juce::Component*) &precedentFill, (juce::Component*) &importerB, (juce::Component*) &changent,
                                (juce::Component*) &verrouVar, (juce::Component*) &dosageB })
        c->setVisible (! d);
    for (juce::Component* c : { (juce::Component*) &garderEvo, (juce::Component*) &retourBox })
        c->setVisible (d);
    claveBox.setVisible (! d);
    claveDoseC.setVisible (! d);
    if (d)
    {
        ligne (lignes[2], 0);
        ligne (lignes[1], 28);
        garderEvo.setBounds (w - 12 - 24, y - 27, 24, 24);
        retourBox.setBounds (106, y, w - 106 - 12, 24);
        y += 27;
        // Fills et Courbes sur une meme ligne (moitie chacun)
        const int hw = (w - 24 - 8) / 2;
        lignes[3].curseur.setVisible (true);
        lignes[3].curseur.setBounds (12 + 50, y, hw - 50 - 30, 24);
        lignes[4].curseur.setVisible (true);
        lignes[4].curseur.setBounds (12 + hw + 8 + 60, y, hw - 60 - 30, 24);
        doseGroove.setVisible (false);
        retirerGroove.setVisible (false);
        return;
    }
    fills.setBounds (12, y, 44, 24);
    const int reste = w - 12 - 2 * 28 - 4 - 60;
    typeFill.setBounds (60, y, reste * 55 / 100, 24);
    longueurFill.setBounds (60 + reste * 55 / 100 + 4, y, reste - reste * 55 / 100 - 4, 24);
    verrouFill.setBounds (w - 12 - 2 * 28 + 4, y, 24, 24);
    precedentFill.setBounds (w - 12 - 24, y, 24, 24);
    y += 28;
    changent.setBounds (92, y, 80, 24);
    verrouVar.setBounds (92 + 84, y, 24, 24);
    dosageB.setBounds (w - 12 - 84, y, 84, 24);
    y += 28;
    importerB.setBounds (92, y, w - 92 - 12, 24);
    doseGroove.setBounds (92 + (w - 104) / 2, y, (w - 104) / 2 - 26 - 44, 24);
    retirerGroove.setBounds (w - 12 - 24, y, 24, 24);
    y += 28;
    claveBox.setBounds (92, y, 120, 24);
    claveDoseC.setBounds (92 + 124, y, w - 92 - 124 - 12 - 40, 24);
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
    const int rangs = nbVu > 4 ? 3 : 2;
    const int w = (getWidth() - 24 - 12) / 2, h = (getHeight() - 30 - 8 - 6 * (rangs - 1)) / rangs;
    for (int i = 0; i < maxAffichees; ++i)
        cartes[(size_t) i]->setBounds (12 + (i % 2) * (w + 12), 30 + (i / 2) * (h + 6), w, h);
}

PanneauCourbes::Carte::Carte (PanneauCourbes& p, int indice) : panneau (p), i (indice)
{
    using namespace dds::courbes;
    for (int k = 0; k < nbParams; ++k)
        param.addItem (fr (NOMS_PARAM[k]), k + 1);
    for (int k = 0; k < nbFormes; ++k)
        forme.addItem (fr (NOMS_FORME[k]), k + 1);
    cible.setTooltip (fr ("À qui parle la courbe : une piste, ou un groupe de pistes."));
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
        cible.addItem (ddsui::nomPiste (panneau.kit, v), ciblePiste + v + 1);
    cible.setSelectedId (c.cible + 1, juce::dontSendNotification);
    param.setSelectedId (c.par + 1, juce::dontSendNotification);
    forme.setSelectedId (c.forme + 1, juce::dontSendNotification);
    verrou.setToggleState (c.verrou != 0, juce::dontSendNotification);
    on.setToggleState (c.on != 0, juce::dontSendNotification);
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
    const int wc = (w - 14 - 50 - 12) / 3;
    cible.setBounds (14, 0, wc + 10, 22);
    param.setBounds (14 + wc + 14, 0, wc - 8, 22);
    forme.setBounds (14 + 2 * wc + 10, 0, w - 50 - 4 - (14 + 2 * wc + 10), 22);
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
        g.drawText (c.par == dds::courbes::pitch ? fr ("±") + juce::String ((int) c.rng) : "CC " + juce::String ((int) c.cc), z, juce::Justification::centred);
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
const char* const nomsDoseFill[9] = { "Caisse", "Toms", "Hats", "Coupure", "Percus", "Unisson", "Silence", "Break", "Batteur" };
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
    {
        static const char* textes[dds::regles::nb] = {
            "Toujours un kick sur le temps 1", "Jamais de kick en même temps que la caisse", "Jamais de charley en même temps que le kick",
            "Pas de ghost de caisse juste avant la caisse", "Toujours un open hat sur le dernier contretemps", "Pas de rolls de charley",
            "Pas de percus sur le temps 1", "Pattern basique : kick, snare et charley seulement",
            "Deux mains, comme un batteur (caisse > percus > hats)", "Jamais de percus en même temps que le kick" };
        for (int i = 0; i < dds::regles::nb; ++i)
        {
            auto& b = regles[(size_t) i];
            b.setButtonText (fr (textes[i]));
            b.setColour (juce::ToggleButton::textColourId, colours::text);
            b.setColour (juce::ToggleButton::tickColourId, colours::accent);
            b.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
            b.setTooltip (fr ("Mes règles : pour tous les styles, sur les notes générées. Ce que tu dessines n'est jamais touché. "
                              "Gardées dans le projet, et sur ce poste pour les prochaines instances."));
            b.setToggleState ((processor.mesRegles() >> i) & 1u, juce::dontSendNotification);
            b.onClick = [this] {
                uint32_t m = 0;
                for (int k = 0; k < dds::regles::nb; ++k)
                    m |= regles[(size_t) k].getToggleState() ? (1u << k) : 0u;
                processor.reglerRegles (m);
            };
            addAndMakeVisible (b);
        }
    }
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
    vieCosmogony.setTooltip (fr ("L'énergie des bus batterie de Cosmogony (1 kick et caisse, 3 hats, 4 percs) pousse ou retient "
                                 "la Vie, par paliers de 25 %, au début d'une mesure. Énergie au milieu = ta Vie telle quelle. "
                                 "Le Freeze bloque aussi ce changement. Gardé dans le projet."));
    vieCosmogony.setToggleState (processor.vieCosmogony.load(), juce::dontSendNotification);
    vieCosmogony.onClick = [this] { processor.vieCosmogony = vieCosmogony.getToggleState(); };
    addAndMakeVisible (vieCosmogony);
    tonaliteCosmogony.setButtonText (fr ("Kick, snare et percs suivent la tonalité"));
    tonaliteCosmogony.setColour (juce::ToggleButton::textColourId, colours::text);
    tonaliteCosmogony.setColour (juce::ToggleButton::tickColourId, colours::accent);
    tonaliteCosmogony.setColour (juce::ToggleButton::tickDisabledColourId, colours::dim);
    tonaliteCosmogony.setTooltip (fr ("Les notes du kick, de la snare et des percussions sont transposées sur la tonique de Cosmogony "
                                      "(tes sons sont supposés accordés en do : en la, ils descendent de 3 demi-tons, au plus ±6). "
                                      "Les hats ne bougent pas. Avec la sortie « note fixe + CC », c'est le CC de hauteur qui bouge. "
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
    g.drawText ("Fills", 14, 114, 70, 24, juce::Justification::centredLeft);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (fr ("SON D'ÉCOUTE"), 14, 148, 200, 14, juce::Justification::centredLeft);
    g.drawText (fr ("FENÊTRE"), 14, 200, 200, 14, juce::Justification::centredLeft);
    g.drawText (fr ("MES RÈGLES"), 14, 280, 200, 14, juce::Justification::centredLeft);
    g.drawText ("COSMOGONY", 14, 524, 200, 14, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (10.0f));
    g.drawText (fr ("tous les styles, notes générées seulement"), 100, 280, getWidth() - 114, 14, juce::Justification::centredLeft);
}
void PanneauPreferences::resized()
{
    fermerB.setBounds (getWidth() - 36, 8, 24, 22);
    canal.setBounds (86, 58, getWidth() - 100, 24);
    canalCommandes.setBounds (86, 86, getWidth() - 100, 24);
    modsFillsBox.setBounds (86, 114, getWidth() - 100, 24);
    ecoute.setBounds (14, 166, 80, 24);
    volume.setBounds (102, 166, getWidth() - 116, 24);
    tailleBox.setBounds (14, 218, getWidth() - 28, 24);
    visiteB.setBounds (14, 248, getWidth() - 28, 24);
    for (int i = 0; i < dds::regles::nb; ++i)
        regles[(size_t) i].setBounds (10, 298 + i * 22, getWidth() - 20, 22);
    suitCosmogony.setBounds (10, 540, getWidth() - 20, 22);
    vieCosmogony.setBounds (10, 562, getWidth() - 20, 22);
    tonaliteCosmogony.setBounds (10, 584, getWidth() - 20, 22);
    snapshotsCosmogony.setBounds (10, 606, getWidth() - 20, 22);
    jeuCosmogony.setBounds (10, 628, getWidth() - 20, 22);
    claveCosmogony.setBounds (10, 650, getWidth() - 20, 22);
    effetsCosmoB.setBounds (14, 656, getWidth() - 28, 24);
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
        ab.setTooltip (fr ("Arc : sur 8 ou 16 mesures, l'arc fait bouger ton point Densité / Énergie autour de tes gestes (ligne orange sur le pad Énergie), "
                           "et pose un fill 2 fois plus long à la fin."));
        ab.onClick = [this, i] { choisirValeur ("arc", i); };
        addAndMakeVisible (ab);
    }
    arcFormeBox.addItemList ({ fr ("Montée"), fr ("Montée sur la 2e moitié"), "Vague", fr ("Montée puis chute") }, 1);
    arcFormeBox.setTooltip (fr ("Forme de l'arc : comment le point Densité / Énergie monte et descend au fil des mesures."));
    arcFormeAttachment = std::make_unique<ComboAttachment> (apvts, "arc_forme", arcFormeBox);
    addAndMakeVisible (arcFormeBox);
    arcProfondeurBox.addItemList ({ fr ("± 10 %"), fr ("± 20 %"), fr ("± 35 %"), fr ("± 50 %") }, 1);
    arcProfondeurBox.setTooltip (fr ("Profondeur : de combien l'arc déplace ton point Densité / Énergie (en plus et en moins). Tes gestes restent la base."));
    arcProfondeurAttachment = std::make_unique<ComboAttachment> (apvts, "arc_profondeur", arcProfondeurBox);
    addAndMakeVisible (arcProfondeurBox);
    arcDropB.setButtonText ("Drop");
    arcDropB.setClickingTogglesState (true);
    arcDropB.fondOn = arcDropB.bordOn = pal::evolution;
    arcDropB.texteOn = juce::Colour (0xff111111);
    arcDropB.setTooltip (fr ("L'arc finit en drop : montée sur son dernier quart (caisse qui se resserre, kick qui s'efface), respiration, "
                             "puis impact quand l'arc repart. Intensité et respiration : celles du Drop (panneau Régénération)."));
    arcDropAtt = std::make_unique<ButtonAttachment> (apvts, "arc_drop", arcDropB);
    addChildComponent (arcDropB); // 0.16 (Zomban) : plus de Drop dans les reglages de l'arc

    // 0.12 : Drop et Freeze
    dropB.setTooltip (fr ("Drop : lance une montée à la mesure suivante (jouée comme un batteur : jeux de caisse, toms, flas, unissons et percus de plus en plus denses, kick qui s'efface, courbes qui s'ouvrent, fin tirée parmi roulement, break, cascade, stop, unisson, hats). Si un arc tourne, l'impact tombe à la fin de l'arc. Puis "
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
                                        "Clic sur une note : sa condition suivante (1:2, 2:2, 1:4… 4:4, FILL, !FILL, PRE, aucune). Raccourci : Maj + Alt + clic.",
                                        "Sélection : tirer un rectangle sur une ou plusieurs pistes. Ctrl+C copier, Ctrl+X couper, Ctrl+V coller "
                                        "(sur la sélection ou la case survolée), Ctrl+D dupliquer à droite, Suppr effacer, Ctrl+A tout, Échap : plus de sélection." };
    static const ModeGlisser valeursModes[] = { ModeGlisser::vel, ModeGlisser::prob, ModeGlisser::ecart, ModeGlisser::roll, ModeGlisser::cond, ModeGlisser::selection };
    for (int i = 0; i < 6; ++i)
    {
        auto& m = modes[(size_t) i];
        m.setButtonText (fr (nomsModes[i]));
        m.setTooltip (fr (aidesModes[i]));
        m.setClickingTogglesState (true);
        m.setRadioGroupId (41);
        m.onClick = [this, i] {
            if (modes[(size_t) i].getToggleState())
                grille.mode = valeursModes[i];
            if (grille.mode != ModeGlisser::selection)
                grille.selection = {};
            grille.repaint();
        };
        addAndMakeVisible (m);
    }
    modes[0].setToggleState (true, juce::dontSendNotification);

    pitchB.setButtonText ("Pitch");
    pitchB.fondOn = pal::pitch.withAlpha (0.25f);
    pitchB.bordOn = pal::pitch;
    pitchB.texteOn = pal::pitch;
    pitchB.setClickingTogglesState (true);
    pitchB.setTooltip (fr ("Mode Pitch : glisser une note vers le haut ou le bas règle sa hauteur (−12 à +12 demi-tons). "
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
    effacerB.setTooltip (fr ("Vide toute la grille (A et B, pistes non verrouillées) pour dessiner. Régénérer refait un groove."));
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
    grille.surEdition = [this] {
        suivreB.setToggleState (false, juce::dontSendNotification);
        repaint (zoneSequence);
    };

    // mutation
    dose.setTooltip (fr ("Dose : 1 = quelques pistes changent à peine, 5 = tout est recréé. Courbes CC : de 1 à 3 elles bougent un peu, à 4 une sur deux change de forme, à 5 toutes changent, cible et paramètre compris (sauf cadenas)."));
    intensite.setTooltip (fr ("Vers l'intensité : 1 = nu, 5 = sommet. Choisir ne change rien : elle s'applique au clic sur Régénérer (le groove est alors choisi parmi ceux de ce niveau). Liseré blanc = l'intensité qui joue."));
    addChildComponent (dose); // 0.16 : remplaces par les curseurs Amount et Intensite (RND facon CCB Rack)
    addChildComponent (intensite);
    muterBouton.setButtonText ("RND");
    muterBouton.setTooltip (fr ("RND : règle Amount (combien ça change) et Intensité (vers quel niveau), puis appuie. Quantifié : "
                                "pendant la lecture, le nouveau groove part à la mesure suivante (le bouton clignote en attendant). "
                                "Note MIDI 52 sur le canal des commandes."));
    muterBouton.texteOff = muterBouton.bordOff = pal::evolution;
    muterBouton.onClick = [this] { lancerRnd (-1); };
    addAndMakeVisible (muterBouton);
    for (auto* c : { &amountC, &intensiteC })
    {
        c->couleur = pal::evolution;
        addAndMakeVisible (*c);
    }
    amountC.setTooltip (fr ("Amount : combien le RND change le groove. 1 = quelques pistes bougent à peine, 5 = tout est recréé. "
                            "Courbes CC : de 1 à 3 elles bougent un peu, à 4 une sur deux change de forme, à 5 toutes changent (sauf cadenas). "
                            "Double-clic : 2."));
    intensiteC.setTooltip (fr ("Intensité : vers quel niveau va le RND, de 1 (groove nu) à 5 (sommet). Ne change rien tant qu'on n'appuie pas sur RND. "
                               "Double-clic : 3."));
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
    static const char* nomsBascule[] = { "Mesure", "Cycle", "Temps" };
    static const int valeursBascule[] = { 1, 2, 0 };
    for (int i = 0; i < 3; ++i)
    {
        auto& bb = bascules[(size_t) i];
        bb.setButtonText (nomsBascule[i]);
        bb.setTooltip (fr ("Bascule : pendant la lecture, une mémoire rappelée part à la prochaine mesure, au début du cycle ou au prochain temps."));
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
    forme.setTooltip (fr ("Forme : vers la droite plus complexe (rolls, décalages, ghosts), vers le haut plus asymétrique. En bas à gauche : basique ; en haut à droite : le plus complexe et asymétrique. Double-clic : défaut."));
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
    prefsB.setTooltip (fr ("Préférences : sortie MIDI (canal) et son d'écoute."));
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
    {
        const char* aides[] = {
            "Séquence : la forme du cycle (AABA, ABAB…). Chaque case est une mesure : clic = la voir et l'éditer. "
            "Var et Fill allument une variation ou un fill sur cette mesure.\nArc : sur 8 ou 16 mesures, l'énergie monte et "
            "redescend toute seule ; « Drop » le fait finir en drop.",
            "RND : Amount dit combien le groove change (1 = il bouge à peine, 5 = tout neuf, courbes comprises), Intensité vers quel niveau. "
            "Règle les deux, puis RND : le nouveau groove part à la mesure suivante. Pour un seul groupe : le dé de son en-tête, dans la grille.\n"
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
            "Glisse le nom d'une piste vers le haut ou le bas : tous ses pas bougent ensemble (mode Glisser, Maj, Alt). L'export MIDI est dans le menu Export.",
            "Courbes : des CC (ou le pitch d'une piste) qui suivent le groove. Cible, paramètre, forme ; le crayon dessine. "
            "Elles bougent avec les gestes, les variations et le curseur Vie ; le RND les change à partir d'Amount 4.",
            "Jeu : Vie règle d'un geste à quel point la batterie bouge (0 = figée, 50 = normal, 100 = très vivante). "
            "« Détails » ouvre ses parts : ornements, évolution, fills, courbes.\nFill : type, longueur, cadenas, retour. "
            "Variations : changent ou fixes. Dosage : la part de chaque type de fill et de variation.\nGroove : un toucher pris d'un clip MIDI.",
        };
        for (int i = 0; i < 7; ++i)
        {
            infos[(size_t) i].setTooltip (fr (aides[i]));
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

    // Apres avoir ajoute les controles : ils reprennent l'habillage.
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);
    montrerOnglet (0);
    majBoutons();
    setSize (W, H); // en dernier : resized() a besoin de tous les controles
    startTimerHz (20);
}

Contenu::~Contenu()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Contenu::montrerOnglet (int o)
{
    // 0.16 (Zomban) : plus d'onglets, Memoires et Jeu sont visibles ensemble
    onglet = o;
    pads.setVisible (true);
    for (auto& bb : bascules)
        bb.setVisible (true);
    jeu.setVisible (true);
    jeu.maj();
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
    static const int valeursBascule[] = { 1, 2, 0 };
    for (int i = 0; i < 3; ++i)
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
    if (grille.commandeClavier (k)) // 0.16 : selection multipiste (copier, coller, dupliquer, effacer)
        return true;
    const auto m = k.getModifiers();
    if (! m.isCommandDown())
        return false;
    const int code = k.getKeyCode();
    if ((code == 'Z' || code == 'z') && ! m.isShiftDown())
        processor.annuler();
    else if (((code == 'Z' || code == 'z') && m.isShiftDown()) || code == 'Y' || code == 'y')
        processor.retablir();
    else
        return false;
    majBoutons();
    grille.repaint();
    return true;
}

void Contenu::timerCallback()
{
    majBoutons();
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
    repaint (zoneGestes.withTrimmedTop (zoneGestes.getHeight() - 44));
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
        message (fr ("RND annulé."));
        return;
    }
    rndArme = groupe;
    rndMesure = processor.mesureJouee.load();
    message (groupe < 0 ? fr ("RND armé : le nouveau groove part à la mesure suivante.")
                        : fr ("Dé du groupe armé : il part à la mesure suivante."));
}

void Contenu::executerRnd (int groupe)
{
    if (groupe == 3)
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
    return {};
}

juce::Rectangle<int> Contenu::caseMesure (int i) const
{
    const int w = (zoneSequence.getWidth() - 24 - 3 * 8) / 4;
    return { zoneSequence.getX() + 12 + i * (w + 8), zoneSequence.getY() + 34, w, 46 }; // 0.12 : place pour le type du prochain fill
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
    if (const auto cq = processor.calques(); cq.arc > 0)
        for (int b = 0; b < cq.arc; ++b)
            if (caseArc (b, cq.arc).expanded (1.0f, 2.0f).contains (e.position))
            {
                voirMesure (b); // clic sur une case de l'arc : la grille montre cette mesure de l'arc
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
    droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);

    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("STYLE", gaucheX, 56, 60, 24, juce::Justification::centredLeft);
    {
        const double bpm = processor.hostBpm.load();
        const auto usuel = ddsui::tempoUsuel (static_cast<int> (processor.apvts.getRawParameterValue ("style")->load()));
        g.setFont (droz::ui::body (13.0f));
        g.setColour (colours::dim);
        g.drawText (bpm > 1.0 ? fr ("Tempo DAW ") + juce::String (bpm, 1) : fr ("Tempo du DAW"), 418, 56, 140, 24, juce::Justification::centredLeft);
        if (usuel.first > 0)
        {
            const double effectif = bpm * processor.vitesse();
            const bool dehors = bpm > 1.0 && (effectif < usuel.first - 0.5 || effectif > usuel.second + 0.5);
            g.setColour (dehors ? colours::accent : colours::dim);
            g.setFont (droz::ui::body (12.0f));
            g.drawText (fr ("usuel ") + juce::String (usuel.first) + "-" + juce::String (usuel.second), 556, 56, 110, 24, juce::Justification::centredLeft);
        }
    }

    // Sequence : la forme et les 4 mesures du cycle
    cadre (g, zoneSequence, fr ("Séquence"));
    const int formeCycle = static_cast<int> (processor.apvts.getRawParameterValue ("forme")->load());
    const int mj = processor.mesureJouee.load();
    const bool joue = processor.hostPlaying.load() && mj >= 0;
    const int vue = grille.mesureVue();
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i).toFloat();
        g.setColour (i == vue ? pal::boutonOn : colours::background);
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
            // 0.12 (comme le prototype) : le type du prochain fill de cette mesure, sous le bouton Fill
            g.setColour (pal::fill);
            g.setFont (droz::ui::caps (8.5f));
            g.drawText (droz::ui::upper (processor.typeFillCase (i)), juce::Rectangle<float> (c.getRight() - 6 - 96, c.getY() + 30, 96, 13).toNearestInt(),
                        juce::Justification::centredRight);
        }
        const auto haut = c.withHeight (34.0f);
        const bool coupee = processor.mesureCoupee (i);
        g.setColour (coupee ? colours::dim.withAlpha (0.4f) : (i == vue ? colours::text : colours::dim));
        g.setFont (droz::ui::caps (22.0f));
        g.drawText (juce::String::charToString (dds::partieDe (formeCycle, i)), haut.withTrimmedLeft (12).translated (0.0f, 2.0f).toNearestInt(), juce::Justification::centredLeft);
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
                g.fillRoundedRectangle (c.withTrimmedTop (34.0f).reduced (2.0f), 2.0f);
            }
        }
    }

    // arc : etiquette, puis une case par mesure (hauteur = energie de l'arc, orange = mesure qui joue, violet = fill de fin d'arc)
    {
        g.setColour (pal::evolution);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("ARC", zoneSequence.getX() + 212, zoneSequence.getY() + 6, 36, metrics::row, juce::Justification::centredLeft);
        const auto cq = processor.calques();
        const auto rangee = juce::Rectangle<int> (zoneSequence.getX() + 12, zoneSequence.getY() + 86, zoneSequence.getWidth() - 24, 24);
        if (cq.arc > 0)
        {
            static const char* nomsArc[] = { "Montée", "Montée sur la 2e moitié", "Vague", "Montée puis chute" };
            g.setColour (colours::dim);
            g.drawText (droz::ui::upper (fr (nomsArc[cq.arcForme])), rangee.withWidth (170), juce::Justification::centredLeft);
            const int Lb = cq.arc;
            const int cb = joue ? mj % Lb : -1;
            const bool vueFixe = ! (grille.suivre && joue);
            for (int b = 0; b < Lb; ++b)
            {
                const auto ca = caseArc (b, Lb);
                const double a = dds::arcA (cq, b);
                const float h = ca.getHeight() * static_cast<float> (0.1 + 0.9 * (a + 1.0) / 2.0);
                const bool finArc = b == Lb - 1 || (cq.longueurFill == 16 && b == Lb - 2);
                g.setColour (b == cb ? colours::accent : (finArc ? pal::melange (pal::fill, 0.55f, juce::Colour (0xff2c3137)) : pal::melange (pal::evolution, 0.35f, juce::Colour (0xff2c3137))));
                g.fillRoundedRectangle (ca.getX(), ca.getBottom() - h, ca.getWidth(), h, 2.0f);
                if (vueFixe && grille.mesureAffichee % Lb == b)
                {
                    g.setColour (pal::boutonOnLine); // la mesure que montre la grille
                    g.drawRoundedRectangle (ca.expanded (1.5f), 3.0f, 1.2f);
                }
            }
            g.setColour (colours::dim);
            g.setFont (droz::ui::body (11.0f));
            const juce::String t = cb >= 0 ? fr ("mesure ") + juce::String (cb + 1) + " / " + juce::String (Lb) + (mj / Lb > 0 ? fr (" · arc ") + juce::String (mj / Lb + 1) : juce::String())
                                           : juce::String (Lb) + " mesures";
            g.drawText (t, rangee.withTrimmedLeft (rangee.getWidth() - 122), juce::Justification::centredRight);
        }
        else
        {
            g.setColour (pal::sombre);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (fr ("Arc éteint : le groove reste sur tes gestes. Sur 8 ou 16 mesures, il monte et descend tout seul."), rangee, juce::Justification::centredLeft);
        }
    }

    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("GLISSER", gaucheX, barreY, 60, metrics::row, juce::Justification::centredLeft);

    cadre (g, zoneMutation, fr ("RND · Drop"), pal::evolution);
    if (processor.editions().sourceGrille)
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr ("· autour de ma grille"), zoneMutation.getX() + 92, zoneMutation.getY() + 8, 160, 14, juce::Justification::centredLeft, false);
    }
    {
        // 0.16 : RND et ses deux reglages, relies par un fil lumineux (comme CCB Rack)
        static const char* nomsDose[] = { "", "très léger", "léger", "moyen", "fort", "tout change" };
        const int d = juce::jlimit (1, 5, juce::roundToInt (amountC.getValue()));
        const int iv = juce::jlimit (1, 5, juce::roundToInt (intensiteC.getValue()));
        const auto lien = [&g] (juce::Rectangle<int> rnd, juce::Rectangle<int> cible, juce::Colour c) {
            const float yR = (float) rnd.getCentreY(), yA = (float) cible.getCentreY();
            const float x0 = (float) rnd.getRight() + 1.0f, x1 = (float) cible.getX() - 2.0f;
            const float xm = (x0 + x1) * 0.5f;
            juce::Path pth;
            pth.startNewSubPath (x0, yR);
            pth.lineTo (xm, yR);
            pth.lineTo (xm, yA);
            pth.lineTo (x1, yA);
            for (int k = 3; k >= 1; --k)
            {
                g.setColour (c.withAlpha (0.10f * (float) (4 - k)));
                g.strokePath (pth, juce::PathStrokeType (1.4f + 2.2f * (float) k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour (c.withAlpha (0.9f));
            g.strokePath (pth, juce::PathStrokeType (1.4f));
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x0, yR }));
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x1, yA }));
        };
        const bool arme = rndArme == -1;
        const auto c = arme ? colours::accent : pal::evolution;
        lien (muterBouton.getBounds(), amountC.getBounds(), c);
        lien (muterBouton.getBounds(), intensiteC.getBounds(), c);
        g.setFont (droz::ui::caps (9.0f));
        g.setColour (colours::dim);
        g.drawText (fr ("AMOUNT · ") + droz::ui::upper (fr (nomsDose[d])), amountC.getX(), amountC.getY() - 13, 200, 12, juce::Justification::centredLeft);
        g.drawText (fr ("INTENSITÉ"), intensiteC.getX(), intensiteC.getY() - 13, 200, 12, juce::Justification::centredLeft);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (juce::String (d), amountC.getRight() + 4, amountC.getY(), 26, amountC.getHeight(), juce::Justification::centredRight);
        g.drawText (juce::String (iv), intensiteC.getRight() + 4, intensiteC.getY(), 26, intensiteC.getHeight(), juce::Justification::centredRight);
        if (arme)
        {
            g.setColour (colours::accent);
            g.setFont (droz::ui::caps (8.5f));
            g.drawText (fr ("ARMÉ"), muterBouton.getBounds().translated (0, muterBouton.getHeight() + 1).withHeight (11), juce::Justification::centred);
        }
    }
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (fr ("INTENSITÉ"), zoneMutation.getX() + 12, dropIntensite.getY(), 64, metrics::row, juce::Justification::centredLeft);

    cadre (g, zoneMemoires, {}); // le titre « Mémoires » est dessine par les pads, a cote des banques
    {
        g.setColour (colours::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("BASCULE", zoneMemoires.getX() + 12, bascules[0].getY(), 70, metrics::row, juce::Justification::centredLeft);
        g.setFont (droz::ui::body (12.0f));
        g.setColour (colours::text.withAlpha (0.8f));
        g.drawText ("Swing", zoneMemoires.getX() + 12, swingC.getY(), 40, swingC.getHeight(), juce::Justification::centredLeft);
        g.drawText ("Humain", humainC.getX() - 54, humainC.getY(), 54, humainC.getHeight(), juce::Justification::centredLeft);
        g.setColour (colours::text);
        g.drawText (juce::String (juce::roundToInt (swingC.getValue())) + " %", swingC.getRight() + 2, swingC.getY(), 36, swingC.getHeight(), juce::Justification::centredRight);
        g.drawText (juce::String (juce::roundToInt (humainC.getValue())) + " ms", humainC.getRight() + 2, humainC.getY(), 40, humainC.getHeight(), juce::Justification::centredRight);
    }
    cadre (g, zoneJeu, "Jeu");

    cadre (g, zoneGestes, "Gestes");
    {
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (9.5f));
        const int y = zoneGestes.getY() + 28;
        g.drawText ("FORME", forme.getX(), y, 140, 14, juce::Justification::centredLeft);
        g.drawText (fr ("ÉNERGIE"), montee.getX(), y, 140, 14, juce::Justification::centredLeft);
        auto pc = [this] (const char* id) { return juce::String (juce::roundToInt (processor.apvts.getRawParameterValue (id)->load())) + " %"; };
        g.setFont (droz::ui::body (11.0f));
        g.setColour (colours::dim);
        const int yb = forme.getBottom() + 4;
        g.drawText (fr ("Complexité ") + pc ("complexite"), forme.getX(), yb, 140, 14, juce::Justification::centredLeft);
        g.drawText (fr ("Asymétrie ") + juce::String (100 - juce::roundToInt (processor.apvts.getRawParameterValue ("symetrie")->load())) + " %", forme.getX(), yb + 14, 140, 14, juce::Justification::centredLeft);
        g.drawText (fr ("Densité ") + pc ("densite"), montee.getX(), yb, 140, 14, juce::Justification::centredLeft);
        g.drawText (fr ("Énergie ") + pc ("energie"), montee.getX(), yb + 14, 140, 14, juce::Justification::centredLeft);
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
    e.push_back ({ zoneMutation.withHeight (88), fr ("3 · RND"),
                   fr ("Règle Amount (1 à 5) et Intensité, puis RND : le nouveau groove part à la mesure suivante. "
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
    fenetreNom->enterModalState (true, juce::ModalCallbackFunction::create ([this, fait] (int r) {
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
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&patternsB), [this] (int r) {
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

void Contenu::resized()
{
    styleBox.setBounds (gaucheX + 48, 56, 200, metrics::row);
    patternsB.setBounds (gaucheX + 252, 56, 80, metrics::row);
    annulerB.setBounds (gaucheX + 338, 56, 30, metrics::row);
    retablirB.setBounds (gaucheX + 372, 56, 30, metrics::row);
    tailleBox.setBounds (0, 0, 0, 0); // 0.16 : dans le menu ⚙
    voyantBoson.setBounds (W - 16 - 60 - 52, 8, 48, 28);
    mesureBox.setBounds (W - 16 - 30 - 8 - 130 - 8 - 92, 56, 92, metrics::row);
    prefsB.setBounds (W - 16 - 30, 56, 30, metrics::row);
    exportB.setBounds (W - 16 - 30 - 8 - 130, 56, 130, metrics::row);
    panneauPrefs.setBounds (W - 16 - 360, 86, 360, 692);
    visite.setBounds (getLocalBounds());
    for (int i = 0; i < 3; ++i)
        vitesses[(size_t) i].setBounds (668 + i * 38, 56, 34, metrics::row);
    panneauExport.setBounds (W - 16 - 440, 86, 440, 600);

    formeBox.setBounds (zoneSequence.getX() + 100, zoneSequence.getY() + 6, 92, metrics::row);
    {
        int x = zoneSequence.getX() + 250;
        for (int i = 0; i < 3; ++i)
        {
            arcBoutons[(size_t) i].setBounds (x, zoneSequence.getY() + 6, i == 0 ? 44 : 36, metrics::row);
            x += (i == 0 ? 44 : 36) + 3;
        }
        arcFormeBox.setBounds (x + 6, zoneSequence.getY() + 6, 148, metrics::row);
        arcDropB.setBounds (x + 158, zoneSequence.getY() + 6, 46, metrics::row);
        arcProfondeurBox.setBounds (x + 208, zoneSequence.getY() + 6, 92, metrics::row);
    }
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i);
        fillBoutons[(size_t) i].setBounds (c.getRight() - 6 - 44, c.getY() + 6, 44, 22);
        varBoutons[(size_t) i].setBounds (c.getRight() - 6 - 44 - 4 - 44, c.getY() + 6, 44, 22);
    }

    {
        // edition : modes, Pitch + gamme collee, B -> A, Effacer ; a droite les voyants
        int x = gaucheX + 58;
        for (int i = 0; i < 6; ++i)
        {
            const int w = i == 2 ? 50 : (i == 1 || i == 4 ? 44 : 40);
            modes[(size_t) i].setBounds (x, barreY, w, metrics::row);
            x += w + 2;
        }
        pitchB.setBounds (x + 4, barreY, 48, metrics::row);
        gammeBox.setBounds (x + 54, barreY, 92, metrics::row);
        x += 152;
        copierB.setBounds (x, barreY, 46, metrics::row);
        effacerB.setBounds (x + 48, barreY, 56, metrics::row);
        voyants.setBounds (gaucheX + gaucheW - 150, barreY, 150, metrics::row);
    }
    // 0.12 : les courbes peuvent se masquer, la grille prend leur place
    const bool masque = processor.courbesMasquees.load();
    const auto zoneGrille = masque ? ::zoneGrille.withBottom (zoneGestes.getBottom() - 30) : ::zoneGrille;
    grille.setBounds (zoneGrille);
    // visualisation : calques et Suivre ensemble
    calqueVar.setBounds (gaucheX, zoneGrille.getBottom() + 6, 84, 22);
    calqueFill.setBounds (gaucheX + 88, zoneGrille.getBottom() + 6, 60, 22);
    suivreB.setBounds (gaucheX + 152, zoneGrille.getBottom() + 6, 64, 22);
    ajouterPisteB.setBounds (gaucheX + gaucheW - 74, zoneGrille.getBottom() + 6, 74, 22);
    courbesVisB.setBounds (gaucheX + gaucheW - 74 - 6 - 84, zoneGrille.getBottom() + 6, 84, 22);
    courbesPanneau.setVisible (! masque);
    if (! masque)
        courbesPanneau.setBounds (gaucheX, zoneGrille.getBottom() + 36, gaucheW, zoneGestes.getBottom() - zoneGrille.getBottom() - 36);


    const int mx = zoneMutation.getX() + 12, ww = zoneMutation.getWidth() - 24;
    {
        // 0.16 : RND facon CCB Rack, relie a ses deux reglages (Amount, Intensite) par un fil lumineux
        const int y0 = zoneMutation.getY() + 30;
        muterBouton.setBounds (mx, y0 + 4, 64, 44);
        const int cx = mx + 64 + 30, cw = ww - (cx - mx) - 34;
        amountC.setBounds (cx, y0 + 14 - 12, cw, 20);
        intensiteC.setBounds (cx, y0 + 40 - 12, cw, 20);
        dose.setBounds (0, 0, 0, 0);
        intensite.setBounds (0, 0, 0, 0);
        for (auto& b : regenParties)
            b.setBounds (0, 0, 0, 0);
    }
    {
        // Drop (montee, respiration, intensite, rotation) et Freeze
        const int yA = zoneMutation.getY() + 88, yB = yA + 27, yC = yB + 27, cw = (ww - 64 - 8) / 2;
        dropB.setBounds (mx, yA, 64, metrics::row);
        dropMonteeBox.setBounds (mx + 68, yA, cw, metrics::row);
        dropRespBox.setBounds (mx + 72 + cw, yA, cw, metrics::row);
        dropIntensite.setBounds (mx + 68, yB, cw, metrics::row);
        rotationB.setBounds (mx + 72 + cw, yB, cw, metrics::row);
        freezeB.setBounds (mx, yC, 64, metrics::row);
        freezeLongueurBox.setBounds (mx + 68, yC, cw, metrics::row);
    }
    {
        // Memoires : banques et pads, bascule, puis swing et humain (gardes par chaque memoire)
        const auto zm = zoneMemoires.reduced (12, 10);
        const int yH = zm.getBottom() - 22, yB = yH - 4 - metrics::row;
        const int bbw = (zm.getWidth() - 70 - 2 * 4) / 3;
        for (int i = 0; i < 3; ++i)
            bascules[(size_t) i].setBounds (zm.getX() + 70 + i * (bbw + 4), yB, bbw, metrics::row);
        const int hw = (zm.getWidth() - 12) / 2;
        swingC.setBounds (zm.getX() + 46, yH, hw - 46 - 50, 22);
        humainC.setBounds (zm.getX() + hw + 12 + 54, yH, hw - 54 - 40, 22);
        pads.setBounds (zm.withBottom (yB - 6));
    }
    ongletMemoires.setBounds (0, 0, 0, 0);
    ongletJeu.setBounds (0, 0, 0, 0);
    {
        constexpr int t = 16;
        infos[0].setBounds (zoneSequence.getRight() - 10 - t, zoneSequence.getY() + 9, t, t);
        infos[1].setBounds (zoneMutation.getRight() - 10 - t, zoneMutation.getY() + 9, t, t);
        infos[2].setBounds (zoneMemoires.getX() + 12 + 72, zoneMemoires.getY() + 13, t, t);
        infos[3].setBounds (zoneGestes.getX() + 76, zoneGestes.getY() + 7, t, t);
        infos[4].setBounds (gaucheX + gaucheW - 150 - 8 - t, barreY + (metrics::row - t) / 2, t, t);
        infos[5].setBounds (courbesPanneau.getRight() - 12 - 84 - 8 - t, courbesPanneau.getY() + 6, t, t);
        infos[5].setVisible (courbesPanneau.isVisible());
        infos[6].setBounds (zoneJeu.getX() + 12 + 30, zoneJeu.getY() + 7, t, t);
    }
    jeu.setBounds (zoneJeu.withTrimmedTop (22));
    panneauDosage.setBounds (droiteX - 8 - 330, zoneJeu.getY() - 280, 330, 432);

    const int gw = (zoneGestes.getWidth() - 24 - 12) / 2;
    const int ph = zoneGestes.getHeight() - 46 - 40;
    forme.setBounds (zoneGestes.getX() + 12, zoneGestes.getY() + 46, gw, ph);
    montee.setBounds (zoneGestes.getX() + 12 + gw + 12, zoneGestes.getY() + 46, gw, ph);
    deForme.setBounds (forme.getRight() - 22, zoneGestes.getY() + 22, 22, 22);
    deMontee.setBounds (montee.getRight() - 22, zoneGestes.getY() + 22, 22, 22);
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
    setSize (width, height > 0 ? height : width * H / W);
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
