#include "PluginEditor.h"
#include "Presets.h"

namespace
{
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;

juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

/** Nom de note (do re mi) d'une hauteur MIDI, pour les reperes du rouleau. */
juce::String nomNote (int h)
{
    return fr (gen::nomTonique (((h % 12) + 12) % 12)) + juce::String (h / 12 - 1);
}
} // namespace

//==============================================================================
// 21/12 (Zomban) : les cases au-dessus du rouleau se changent a la main (accord de la mesure ou de la demi-mesure).
// La grille retouchee devient la grille d'Orbiter (Autonome), gardee avec le projet ; Revenir = la grille generee.
void VuePartie::mouseMove (const juce::MouseEvent& e)
{
    int i = -1;
    if (zoneBande.contains (e.position))
    {
        processor.lireVue (*vue);
        const auto& h = vue->harmonie;
        const double t = (e.position.x - zoneBande.getX()) / juce::jmax (1.0f, zoneBande.getWidth()) * juce::jmax (1.0, vue->table.cycle);
        i = h.caseA (t);
    }
    if (i < 0 && zoneNotes.contains (e.position))
    {
        const auto copie = edition; // noteSous lit `edition` : on regarde la partie qui joue
        if (! enEdition)
        {
            edition.clear();
            for (int k = 0; k < vue->table.nb; ++k)
                edition.push_back (vue->table.notes[(size_t) k]);
        }
        const int n = noteSous (e.position);
        bool bord = false;
        if (n >= 0)
        {
            const auto r = rectNote (edition[(size_t) n]);
            bord = e.position.x > r.getRight() - juce::jmin (8.0f, r.getWidth() * 0.4f);
        }
        if (! enEdition)
            edition = copie;
        setMouseCursor (n < 0 ? juce::MouseCursor::CrosshairCursor : (bord ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor));
        bulle = fr ("Clic : poser une note · glisser une note : la déplacer · son bord droit : la longueur · double-clic ou clic droit : l'effacer. "
                    "La partie éditée devient la phrase jouée (Vie et énergie s'y appliquent encore) et reste dans le projet. Régénérer revient au moteur.");
        caseSurvolee = -1;
        return;
    }
    if (i != caseSurvolee)
    {
        caseSurvolee = i;
        setMouseCursor (i >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        bulle = (i >= 0 ? fr ("Clic : changer l'accord de cette case (degré, septième, couper en demi-mesures, joindre). "
                                 "La grille retouchée devient celle d'Orbiter et reste dans le projet.")
                           : juce::String());
        repaint();
    }
}

double VuePartie::tempsA (float px) const
{
    return juce::jlimit (0.0, cycleDessin, (double) (px - zoneNotes.getX()) / juce::jmax (1.0f, zoneNotes.getWidth()) * cycleDessin);
}

int VuePartie::hauteurA (float py) const
{
    const float hl = zoneNotes.getHeight() / (float) juce::jmax (1, nbRangees);
    const int r = juce::jlimit (0, nbRangees - 1, (int) std::floor ((zoneNotes.getBottom() - py) / juce::jmax (1.0f, hl)));
    return noteDeRangee[(size_t) r];
}

juce::Rectangle<float> VuePartie::rectNote (const gen::Note& n) const
{
    const float hl = zoneNotes.getHeight() / (float) juce::jmax (1, nbRangees);
    const auto x = [&] (double t) { return zoneNotes.getX() + (float) (t / cycleDessin) * zoneNotes.getWidth(); };
    const int r = rangeeDe[(size_t) juce::jlimit (basDessin, hautDessin, (int) n.hauteur)];
    const float x0 = x (n.debut), x1 = juce::jmax (x0 + 2.0f, x (n.fin));
    return { x0, zoneNotes.getBottom() - (float) (r + 1) * hl + 1.0f, x1 - x0 - 1.0f, juce::jmax (2.0f, hl - 2.0f) };
}

int VuePartie::noteSous (juce::Point<float> p) const
{
    for (int i = (int) edition.size(); --i >= 0;)
        if (edition[(size_t) i].hauteur >= 0 && rectNote (edition[(size_t) i]).expanded (0.0f, 1.0f).contains (p))
            return i;
    return -1;
}

void VuePartie::commencerEdition()
{
    processor.lireVue (*vue);
    edition.clear();
    for (int i = 0; i < vue->table.nb; ++i)
        edition.push_back (vue->table.notes[(size_t) i]);
    harmonieEdition = vue->harmonie;
    cycleEdition = juce::jmax (1.0, vue->table.cycle);
    versionAvant = vue->table.version;
    avantEdition = edition;
    enEdition = true;
    attente = false;
}

void VuePartie::validerEdition()
{
    std::sort (edition.begin(), edition.end(), [] (const gen::Note& a, const gen::Note& b) { return a.debut < b.debut; });
    annulations.push_back ({ nouvelOrdre ? nouvelOrdre() : 1u, avantEdition, harmonieEdition, cycleEdition });
    if (annulations.size() > 64)
        annulations.erase (annulations.begin());
    processor.imposerNotes (edition, harmonieEdition, cycleEdition);
    attente = true; // la copie reste affichee jusqu'a ce que la partie recomposee arrive
    attenteTics = 0;
    geste = Geste::aucun;
    noteTenue = -1;
    repaint();
}

bool VuePartie::annulerEdition()
{
    if (annulations.empty())
        return false;
    const auto a = std::move (annulations.back());
    annulations.pop_back();
    processor.imposerNotes (a.notes, a.harmonie, a.cycle);
    return true;
}

void VuePartie::mouseDrag (const juce::MouseEvent& e)
{
    if (! enEdition || attente || noteTenue < 0 || noteTenue >= (int) edition.size())
        return;
    constexpr double pas = 0.25; // la double croche
    auto& n = edition[(size_t) noteTenue];
    const double t = tempsA (e.position.x);
    if (geste == Geste::deplacer)
    {
        const double longueur = n.fin - n.debut;
        n.debut = juce::jlimit (0.0, juce::jmax (0.0, cycleEdition - longueur), std::round ((t - decalage) / pas) * pas);
        n.fin = n.debut + longueur;
        n.hauteur = (int16_t) hauteurA (e.position.y);
    }
    else if (geste == Geste::longueur)
        n.fin = juce::jlimit (n.debut + pas, cycleEdition, std::round (t / pas) * pas);
    repaint();
}

void VuePartie::mouseUp (const juce::MouseEvent&)
{
    if (enEdition && ! attente && geste != Geste::aucun)
        validerEdition();
}

void VuePartie::mouseDown (const juce::MouseEvent& e)
{
    if (zoneNotes.contains (e.position) && ! zoneBande.contains (e.position))
    {
        if (attente)
            return; // la partie d'avant n'est pas encore revenue
        commencerEdition();
        const int i = noteSous (e.position);
        if (e.mods.isPopupMenu() || e.getNumberOfClicks() >= 2)
        {
            if (i >= 0)
            {
                edition.erase (edition.begin() + i);
                validerEdition();
            }
            else
                enEdition = false;
            return;
        }
        if (i >= 0)
        {
            noteTenue = i;
            const auto r = rectNote (edition[(size_t) i]);
            geste = e.position.x > r.getRight() - juce::jmin (8.0f, r.getWidth() * 0.4f) ? Geste::longueur : Geste::deplacer;
            decalage = tempsA (e.position.x) - edition[(size_t) i].debut;
        }
        else
        {
            // une note neuve : une croche a la double croche la plus proche, a la hauteur de la rangee ; on tire pour l'allonger
            constexpr double pas = 0.25;
            gen::Note n;
            n.debut = juce::jlimit (0.0, cycleEdition - pas, std::floor (tempsA (e.position.x) / pas) * pas);
            n.fin = juce::jmin (cycleEdition, n.debut + 0.5);
            n.hauteur = (int16_t) hauteurA (e.position.y);
            n.force = 100;
            edition.push_back (n);
            noteTenue = (int) edition.size() - 1;
            geste = Geste::longueur;
        }
        repaint();
        return;
    }
    if (! zoneBande.contains (e.position))
        return;
    processor.lireVue (*vue);
    const double t = (e.position.x - zoneBande.getX()) / juce::jmax (1.0f, zoneBande.getWidth()) * juce::jmax (1.0, vue->table.cycle);
    const int i = vue->harmonie.caseA (t);
    if (i >= 0)
        menuCase (i);
}

void VuePartie::menuCase (int i)
{
    const auto h = vue->harmonie; // copie : la vue peut changer pendant que le menu est ouvert
    if (i < 0 || i >= h.nbCases)
        return;
    std::vector<droz::boson::Accord> grille;
    for (int k = 0; k < h.nbCases; ++k)
    {
        auto a = h.cases[(size_t) k].accord;
        a.duree = (uint16_t) juce::jmax (1, (int) std::lround (h.cases[(size_t) k].duree * 4.0));
        grille.push_back (a);
    }
    const auto& ca = grille[(size_t) i];
    juce::PopupMenu menu;
    menu.addSectionHeader (fr ("Case ") + juce::String (i + 1) + " : " + fr (gen::chiffrage (h, ca).c_str()));
    for (int d = 1; d <= 7; ++d)
    {
        droz::boson::Accord a = ca;
        a.degre = (int8_t) d;
        a.alteration = 0;
        a.qualite = 0;
        a.tenu = 0;
        menu.addItem (100 + d, fr (gen::chiffrage (h, a).c_str()), true, ca.degre == d && ca.alteration == 0 && ca.qualite == 0);
    }
    juce::PopupMenu emprunts;
    for (const auto& [d, alt] : std::initializer_list<std::pair<int, int>> { { 3, -1 }, { 6, -1 }, { 7, -1 }, { 2, -1 }, { 4, 1 } })
    {
        droz::boson::Accord a = ca;
        a.degre = (int8_t) d;
        a.alteration = (int8_t) alt;
        a.qualite = 0;
        a.tenu = 0;
        emprunts.addItem (200 + d * 2 + (alt > 0 ? 1 : 0), fr (gen::chiffrage (h, a).c_str()), true, ca.degre == d && ca.alteration == alt);
    }
    menu.addSubMenu (fr ("Emprunts"), emprunts);
    juce::PopupMenu qualite;
    static const char* noms[] = { "Selon la gamme", "Majeur", "Mineur", "Diminué", "Augmenté", "sus2", "sus4" };
    for (int q = 0; q < 7; ++q)
        qualite.addItem (300 + q, fr (noms[q]), true, ca.qualite == q);
    menu.addSubMenu (fr ("Couleur"), qualite);
    menu.addItem (400, fr ("Septième"), true, (ca.ajouts & 1u) != 0);
    menu.addSeparator();
    menu.addItem (500, fr ("Couper en deux (demi-mesures)"), ca.duree >= 2);
    menu.addItem (501, fr ("Joindre à la case suivante"), i + 1 < h.nbCases);
    menu.addSeparator();
    menu.addItem (600, fr ("Revenir à la grille générée"), processor.grilleALaMain());

    const int tonique = ((h.tonique + h.transposition) % 12 + 12) % 12, rangGamme = h.rangGamme;
    juce::Component::SafePointer<VuePartie> moi (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [moi, grille, i, tonique, rangGamme] (int r) mutable
    {
        if (moi == nullptr || r == 0)
            return;
        auto& p = moi->processor;
        if (r == 600)
        {
            p.oublierGrille();
            return;
        }
        auto& a = grille[(size_t) i];
        if (r > 100 && r <= 107)
        {
            a.degre = (int8_t) (r - 100);
            a.alteration = 0;
            a.qualite = 0;
            a.tenu = 0;
        }
        else if (r >= 200 && r < 300)
        {
            a.degre = (int8_t) ((r - 200) / 2);
            a.alteration = (int8_t) (((r - 200) % 2) != 0 ? 1 : -1);
            a.qualite = 0;
            a.tenu = 0;
        }
        else if (r >= 300 && r < 307)
            a.qualite = (uint8_t) (r - 300);
        else if (r == 400)
            a.ajouts = (uint8_t) (a.ajouts ^ 1u);
        else if (r == 500)
        {
            auto b = a;
            b.duree = (uint16_t) (a.duree / 2);
            a.duree = (uint16_t) (a.duree - b.duree);
            if (grille.size() < (size_t) droz::boson::maxPas)
                grille.insert (grille.begin() + i + 1, b);
        }
        else if (r == 501 && i + 1 < (int) grille.size())
        {
            a.duree = (uint16_t) (a.duree + grille[(size_t) i + 1].duree);
            grille.erase (grille.begin() + i + 1);
        }
        // La grille de Cosmogony devient celle d'Orbiter : meme fondamentale et meme gamme
        if (p.apvts.getRawParameterValue ("grille_source")->load() < 0.5f)
            for (const auto& [id, v] : std::initializer_list<std::pair<const char*, int>> { { "grille_tonique", tonique }, { "grille_gamme", rangGamme } })
                if (auto* prm = p.apvts.getParameter (id))
                {
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v));
                    prm->endChangeGesture();
                }
        p.chargerGrille (grille);
    });
}

//==============================================================================
void VuePartie::draw (juce::Graphics& g, juce::Rectangle<float> zone, double)
{
    processor.lireVue (*vue);
    const auto& v = *vue;
    if (enEdition && attente && (v.table.version != versionAvant || ++attenteTics > 40))
        enEdition = attente = false; // la partie recomposee est arrivee (ou trop tard : on lache)
    if (enEdition)
    {
        tableEdition->nb = (int) juce::jmin ((size_t) gen::maxNotes, edition.size());
        tableEdition->cycle = cycleEdition;
        for (int i = 0; i < tableEdition->nb; ++i)
            tableEdition->notes[(size_t) i] = edition[(size_t) i];
    }
    const auto& h = enEdition ? harmonieEdition : v.harmonie;
    const auto& t = enEdition ? *tableEdition : v.table;
    const double cycle = juce::jmax (1.0, t.cycle);
    const bool gamme = processor.pianoGamme.load() && h.masque != 0;

    auto z = zone.reduced (8.0f);
    auto bandeGrille = z.removeFromTop (22.0f);
    z.removeFromTop (4.0f);
    auto clavier = z.removeFromLeft (46.0f);
    z.removeFromLeft (2.0f);
    zoneBande = bandeGrille.withX (z.getX()).withWidth (z.getWidth());
    zoneNotes = z;
    auto x = [&] (double noires) { return z.getX() + (float) (noires / cycle) * z.getWidth(); };

    // Registre : celui de la partie, au moins une octave et demie
    int bas = 127, haut = 0;
    for (int i = 0; i < t.nb; ++i)
    {
        if (t.notes[(size_t) i].hauteur < 0)
            continue; // CC seuls
        bas = juce::jmin (bas, (int) t.notes[(size_t) i].hauteur);
        haut = juce::jmax (haut, (int) t.notes[(size_t) i].hauteur);
    }
    if (t.nb <= 0)
    {
        bas = 45;
        haut = 64;
    }
    bas -= 2;
    haut += 2;
    while (haut - bas < 18)
    {
        --bas;
        ++haut;
    }
    bas = juce::jmax (0, bas);
    haut = juce::jmin (127, haut);
    if (enEdition) // pendant un geste, le registre ne bouge pas sous la souris
    {
        bas = basDessin;
        haut = hautDessin;
    }

    // Les rangees : toutes les notes (chromatique) ou celles de la gamme
    std::array<int, 128> rangee {};   // hauteur -> rangee (hors gamme : celle de la note de gamme juste dessous)
    std::array<int, 128> notesRangee {};
    int nb = 0;
    for (int n = bas; n <= haut; ++n)
    {
        const bool dedans = h.dansGamme (((n % 12) + 12) % 12);
        if (! gamme || dedans || nb == 0)
            notesRangee[(size_t) nb++] = n;
        rangee[(size_t) n] = nb - 1;
    }
    const float hl = z.getHeight() / (float) juce::jmax (1, nb);
    basDessin = bas;
    hautDessin = haut;
    nbRangees = nb;
    cycleDessin = cycle;
    rangeeDe = rangee;
    noteDeRangee = notesRangee;
    auto yR = [&] (int r) { return z.getBottom() - (float) (r + 1) * hl; };
    auto y = [&] (int note) { return yR (rangee[(size_t) juce::jlimit (bas, haut, note)]); };
    const int tonique = ((h.tonique + h.transposition) % 12 + 12) % 12;

    // Fond des rangees et clavier
    g.setFont (droz::ui::body (juce::jlimit (8.0f, 11.0f, hl * 0.8f)));
    for (int r = 0; r < nb; ++r)
    {
        const int n = notesRangee[(size_t) r];
        const int pc = n % 12;
        const bool noire = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        const juce::Rectangle<float> touche (clavier.getX(), yR (r), clavier.getWidth(), hl);
        g.setColour (noire && ! gamme ? c::background : c::text.withAlpha (0.82f));
        g.fillRect (touche.reduced (0.0f, 0.5f));
        if (noire && ! gamme)
        {
            g.setColour (c::background.withAlpha (0.35f));
            g.fillRect (z.getX(), yR (r), z.getWidth(), hl);
        }
        if (pc == tonique)
        {
            g.setColour (c::line.withAlpha (0.7f));
            g.drawHorizontalLine ((int) (yR (r) + hl), z.getX(), z.getRight());
        }
        if (pc == tonique || hl >= 11.0f)
        {
            g.setColour (noire && ! gamme ? c::dim : c::background);
            g.drawText (nomNote (n), touche.reduced (3.0f, 0.0f), juce::Justification::centredRight, false);
        }
    }

    // La grille : une case par accord, son chiffrage ; les notes de l'accord teintees dans sa colonne
    g.setFont (droz::ui::body (12.0f));
    for (int i = 0; i < h.nbCases; ++i)
    {
        const auto& ca = h.cases[(size_t) i];
        const float x0 = x (ca.debut), x1 = x (ca.debut + ca.duree);
        juce::Rectangle<float> r (x0, bandeGrille.getY(), x1 - x0, bandeGrille.getHeight());
        const bool joue = v.lecture && v.position >= ca.debut && v.position < ca.debut + ca.duree;
        g.setColour (i == caseSurvolee ? c::accent.withAlpha (0.8f) : c::line);
        g.drawRoundedRectangle (r.reduced (1.0f), m::corner, 1.0f);
        g.setColour (joue ? c::accent : c::text);
        g.drawText (fr (gen::chiffrage (h, ca.accord).c_str()), r, juce::Justification::centred, false);
        const int racine = h.fondamentale (ca.accord);
        uint16_t sons = 0;
        for (int k : { 0, 2, 4 })
            sons = (uint16_t) (sons | (1u << (((h.hauteur (racine, k, 0)) % 12 + 12) % 12)));
        if ((ca.accord.ajouts & 1u) != 0u)
            sons = (uint16_t) (sons | (1u << (((h.hauteur (racine, 6, 0)) % 12 + 12) % 12)));
        for (int r2 = 0; r2 < nb; ++r2)
        {
            const int pc = notesRangee[(size_t) r2] % 12;
            if (((sons >> pc) & 1u) == 0u)
                continue;
            g.setColour (c::accent.withAlpha (pc == racine ? 0.14f : 0.07f));
            g.fillRect (x0, yR (r2), x1 - x0, hl);
        }
        g.setColour (c::line);
        g.drawVerticalLine ((int) x0, z.getY(), z.getBottom());
    }

    // Les mesures (filets fins)
    g.setColour (c::line.withAlpha (0.5f));
    for (double b = 4.0; b < cycle; b += 4.0)
        g.drawVerticalLine ((int) x (b), z.getY(), z.getBottom());

    if (t.nb <= 0)
    {
        g.setColour (c::dim);
        g.drawText (fr ("La partie s'écrit…"), z, juce::Justification::centred);
        return;
    }

    // Les notes : blanches, orange quand elles sonnent ; hors gamme en mode Gamme : un simple contour
    for (int i = 0; i < t.nb; ++i)
    {
        const auto& n = t.notes[(size_t) i];
        if (n.hauteur < 0)
            continue; // CC seuls (rafale d'ear candy, courbe de transitions)
        const float x0 = x (n.debut), x1 = juce::jmax (x0 + 2.0f, x (n.fin));
        const bool sonne = v.lecture && v.position >= n.debut && v.position < n.fin;
        const auto teinte = (sonne ? c::accent : c::text).withAlpha (0.35f + 0.65f * (float) n.force / 127.0f);
        const juce::Rectangle<float> r (x0, y (n.hauteur) + 1.0f, x1 - x0 - 1.0f, juce::jmax (2.0f, hl - 2.0f));
        g.setColour (teinte);
        if (gamme && ! h.dansGamme (((n.hauteur % 12) + 12) % 12))
            g.drawRoundedRectangle (r, 1.5f, 1.0f);
        else
            g.fillRoundedRectangle (r, 1.5f);
    }

    // Tete de lecture
    if (v.lecture)
    {
        g.setColour (c::accent);
        g.fillRect (x (std::fmod (v.position, cycle)) - 1.0f, zone.getY(), 2.0f, zone.getHeight());
    }
    if (v.gele)
    {
        g.setColour (c::accent);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("FREEZE", zone.reduced (10.0f).removeFromBottom (14.0f), juce::Justification::centredRight);
    }
}

//==============================================================================
Cellule::Cellule (juce::AudioProcessorValueTreeState& s, const juce::String& i, const juce::String& n, const juce::String& aide)
    : id (i), nom (droz::ui::upper (n))
{
    auto* p = s.getParameter (id);
    jassert (p != nullptr);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
    {
        menu = std::make_unique<juce::ComboBox>();
        menu->addItemList (c->choices, 1);
        menu->setTooltip (aide);
        addAndMakeVisible (*menu);
        aMenu = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, *menu);
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr)
    {
        bascule = std::make_unique<juce::ToggleButton> (n);
        bascule->setTooltip (aide);
        addAndMakeVisible (*bascule);
        aBascule = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *bascule);
    }
    else
    {
        curseur = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
        curseur->setTooltip (aide);
        curseur->setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, droz::ui::metrics::row);
        addAndMakeVisible (*curseur);
        aCurseur = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, *curseur);
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            curseur->setDoubleClickReturnValue (true, r->convertFrom0to1 (r->getDefaultValue()));
        if (auto* f = dynamic_cast<juce::AudioParameterFloat*> (p); f != nullptr && f->getLabel() == "%")
            curseur->setTextValueSuffix (" %");
    }
}

void Cellule::paint (juce::Graphics& g)
{
    if (bascule != nullptr)
        return;
    g.setColour (droz::ui::colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (nom, getLocalBounds().removeFromTop (14), juce::Justification::centredLeft, true);
}

void Cellule::resized()
{
    auto r = getLocalBounds();
    if (bascule != nullptr)
    {
        bascule->setBounds (r.withTrimmedTop (14));
        return;
    }
    r.removeFromTop (14);
    if (menu != nullptr)
        menu->setBounds (r);
    if (curseur != nullptr)
        curseur->setBounds (r);
}

void Tiroir::paint (juce::Graphics& g)
{
    // 21/12 : fond opaque (le rouleau ne se lit plus au travers), groupes titres, une ligne sous chaque reglage
    g.setColour (droz::ui::colours::background);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    g.setColour (droz::ui::colours::accent);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.0f);
    auto r = getLocalBounds().reduced (droz::ui::metrics::gap);
    auto ligneTitre = r.removeFromTop (14);
    if (note.isNotEmpty()) // la note se lit sur la ligne du titre, a droite
    {
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (note, ligneTitre.withTrimmedLeft (ligneTitre.getWidth() / 3), juce::Justification::centredRight, 1, 0.85f);
    }
    g.setColour (droz::ui::colours::text);
    g.setFont (droz::ui::caps (10.0f));
    g.drawText (droz::ui::upper (titre), ligneTitre, juce::Justification::centredLeft);
    for (const auto& e : elements)
    {
        if (e.section.isNotEmpty())
        {
            g.setColour (droz::ui::colours::accent);
            g.setFont (droz::ui::caps (9.0f));
            g.drawText (droz::ui::upper (e.section), e.zoneSection.withHeight (14), juce::Justification::centredLeft);
            g.setColour (droz::ui::colours::line);
            g.fillRect (e.zoneSection.getX(), e.zoneSection.getY() + 16, e.zoneSection.getWidth(), 1);
        }
        if (e.resume.isNotEmpty() && e.c->isVisible())
        {
            g.setColour (droz::ui::colours::dim);
            g.setFont (droz::ui::body (11.5f));
            const auto b = e.c->getBounds();
            g.drawFittedText (e.resume, b.getX(), b.getBottom() + 1, b.getWidth(), 15, juce::Justification::centredLeft, 1, 0.9f);
        }
    }
}

void Tiroir::resized()
{
    auto r = getLocalBounds().reduced (droz::ui::metrics::gap);
    r.removeFromTop (14 + 8);
    const int cols = juce::jmax (1, colonnes);
    const int w = (r.getWidth() - (cols - 1) * droz::ui::metrics::gap) / cols;
    int c = 0, y = r.getY();
    bool ligneResume = false;
    for (auto& e : elements)
    {
        if (e.section.isNotEmpty())
        {
            if (c > 0)
                y += Cellule::hauteur + (ligneResume ? 16 : 0) + 6;
            c = 0;
            ligneResume = false;
            e.zoneSection = { r.getX(), y, r.getWidth(), 20 };
            y += 22;
        }
        else if (c >= cols)
        {
            y += Cellule::hauteur + (ligneResume ? 16 : 0) + 10;
            c = 0;
            ligneResume = false;
        }
        const juce::Rectangle<int> b (r.getX() + c * (w + droz::ui::metrics::gap), y, w, Cellule::hauteur);
        e.c->setBounds (dynamic_cast<Cellule*> (e.c) != nullptr ? b : b.withTrimmedTop (14)); // un bouton s'aligne sur les controles
        ligneResume = ligneResume || e.resume.isNotEmpty();
        ++c;
    }
}

//==============================================================================
void LigneCourbe::Apercu::draw (juce::Graphics& g, juce::Rectangle<float> zone, double)
{
    const auto n = "c" + juce::String (index + 1) + "_";
    const int f = (int) processor.apvts.getRawParameterValue (n + "famille")->load();
    const int m = juce::jlimit (1, 8, (int) processor.apvts.getRawParameterValue (n + "forme")->load());
    if (f * 16 + m != cle)
    {
        droz::courbes::generer (f, droz::courbes::membre (f, m - 1), courbe);
        cle = f * 16 + m;
    }
    auto z = zone.reduced (4.0f, 3.0f);
    juce::Path p;
    for (int i = 0; i <= 80; ++i)
    {
        const float x = (float) i / 80.0f;
        const float y = z.getBottom() - courbe.valeur (juce::jmin (x, 0.9999f)) * z.getHeight();
        if (i == 0)
            p.startNewSubPath (z.getX(), y);
        else
            p.lineTo (z.getX() + x * z.getWidth(), y);
    }
    const bool actif = processor.valeurCourbe (index) >= 0;
    g.setColour (actif ? droz::ui::colours::track (index) : droz::ui::colours::line);
    g.strokePath (p, juce::PathStrokeType (droz::ui::metrics::stroke));
    if (actif)
    {
        const float x = z.getX() + processor.phaseCourbe (index) * z.getWidth();
        g.setColour (droz::ui::colours::accent);
        g.fillRect (x - 1.0f, zone.getY(), 2.0f, zone.getHeight());
    }
}

LigneCourbe::LigneCourbe (PluginProcessor& p, int i) : processor (p), index (i), apercu (p, i)
{
    auto& s = processor.apvts;
    const auto n = "c" + juce::String (index + 1) + "_";
    addAndMakeVisible (apercu);
    for (int f = 0; f < droz::courbes::nombreFamilles; ++f)
        famille.addItem (juce::String::fromUTF8 (droz::courbes::nomFamille (f)), f + 1);
    for (int m = 1; m <= droz::courbes::membresParFamille; ++m)
        forme.addItem ("Forme " + juce::String (m), m);
    mesures.addItemList ({ "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 1);
    famille.setTooltip (juce::String::fromUTF8 ("La famille de formes (moteur de Biocycles)."));
    forme.setTooltip (juce::String::fromUTF8 ("Une des 8 formes choisies de la famille."));
    mesures.setTooltip (juce::String::fromUTF8 ("La longueur d'un tour de courbe, calée sur la mesure."));
    cc.setTooltip (juce::String::fromUTF8 ("Le numéro de CC envoyé (74 = filtre sur la plupart des synthés)."));
    base.setTooltip (juce::String::fromUTF8 ("La valeur autour de laquelle la courbe bouge. Double-clic : 64."));
    dose.setTooltip (juce::String::fromUTF8 ("Combien la courbe bouge : 0 = éteinte. C'est la macro. Double-clic : 0."));
    for (auto* c : std::initializer_list<juce::Component*> { &famille, &forme, &mesures, &cc, &base, &dose })
        addAndMakeVisible (c);
    aFamille = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, n + "famille", famille);
    aMesures = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, n + "mesures", mesures);
    aCc = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, n + "cc", cc);
    aBase = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, n + "base", base);
    aDose = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, n + "dose", dose);
    // forme : parametre entier 1-8 relie a la liste a la main (memes valeurs)
    auto* pf = s.getParameter (n + "forme");
    forme.setSelectedId ((int) pf->convertFrom0to1 (pf->getValue()), juce::dontSendNotification);
    forme.onChange = [pf, this] { pf->setValueNotifyingHost (pf->convertTo0to1 ((float) forme.getSelectedId())); };
    cc.textFromValueFunction = [] (double v) { return "CC " + juce::String ((int) v); };
    cc.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789").getDoubleValue(); };
    base.textFromValueFunction = [] (double v) { return "base " + juce::String ((int) v); };
    base.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789").getDoubleValue(); };
    dose.textFromValueFunction = [] (double v) { return "dose " + juce::String ((int) v) + " %"; };
    dose.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789").getDoubleValue(); };
    for (auto* sl : { &cc, &base, &dose })
    {
        sl->setTextBoxStyle (sl == &cc ? juce::Slider::TextBoxLeft : juce::Slider::TextBoxRight, false, sl == &dose ? 92 : 70, droz::ui::metrics::row);
        sl->updateText();
    }
}

void LigneCourbe::paint (juce::Graphics& g)
{
    g.setColour (droz::ui::colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (juce::String (index + 1), getLocalBounds().removeFromLeft (20), juce::Justification::centred);
}

void LigneCourbe::resized()
{
    auto r = getLocalBounds();
    r.removeFromLeft (24);
    apercu.setBounds (r.removeFromLeft (juce::jmin (150, r.getWidth() / 6)));
    r.removeFromLeft (8);
    const int h = droz::ui::metrics::row;
    auto ligne = r.withSizeKeepingCentre (r.getWidth(), h);
    const int w = ligne.getWidth();
    famille.setBounds (ligne.removeFromLeft (w * 18 / 100));
    ligne.removeFromLeft (6);
    forme.setBounds (ligne.removeFromLeft (w * 12 / 100));
    ligne.removeFromLeft (6);
    mesures.setBounds (ligne.removeFromLeft (w * 13 / 100));
    ligne.removeFromLeft (6);
    cc.setBounds (ligne.removeFromLeft (w * 17 / 100));
    ligne.removeFromLeft (6);
    base.setBounds (ligne.removeFromLeft (ligne.getWidth() / 2));
    ligne.removeFromLeft (6);
    dose.setBounds (ligne);
}

//==============================================================================
juce::Component* PluginEditor::ajouterMenu (juce::ComboBox& b, const juce::String& aide)
{
    b.setTooltip (aide);
    addAndMakeVisible (b);
    return &b;
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    auto& s = processor.apvts;
    addAndMakeVisible (visuel);
    addAndMakeVisible (voyant);

    for (auto* o : { &ongletJeu, &ongletCourbes, &ongletMemoires, &ongletSortie })
    {
        o->setClickingTogglesState (false);
        addAndMakeVisible (*o);
    }
    // 21/12 : la page Sortie (reglages du VST) passe dans le menu de l'engrenage, avec la taille de la fenetre
    ongletSortie.setVisible (false);
    reglagesB.setTooltip (fr ("Réglages : taille de la fenêtre (on peut aussi tirer le coin), Sortie et réglages du VST (canaux MIDI, bus suivi, freeze, écoute)."));
    reglagesB.onClick = [this] { menuReglages(); };
    addAndMakeVisible (reglagesB);
    ongletJeu.setTooltip (fr ("Le jeu : rôle, idée, vie, énergie, gestes."));
    ongletSortie.setTooltip (fr ("La sortie : canaux MIDI, bus suivi, freeze, écoute."));
    ongletMemoires.setTooltip (fr ("Les mémoires : 16 cases par Galaxie, rappelées par Cosmogony ou au clic, avec leur Program Change."));
    ongletJeu.onClick = [this] { montrerPage (0); };
    ongletCourbes.setTooltip (fr ("Les courbes CC : 4 macros, jusqu'à 8, avec les formes de Biocycles."));
    ongletCourbes.onClick = [this] { montrerPage (3); };
    addChildComponent (boutonBiocycles);
    boutonBiocycles.setClickingTogglesState (false);
    boutonBiocycles.setToggleState (true, juce::dontSendNotification);
    boutonBiocycles.setTooltip (fr ("Un Biocycles est posé sur la même piste : il fait les courbes, il suit l'énergie, la grille "
                                    "et les drops d'Orbiter. Les courbes d'Orbiter se taisent et leur onglet se cache. "
                                    "Clic : garder quand même les courbes d'Orbiter."));
    boutonBiocycles.onClick = [this]
    {
        juce::PopupMenu menu;
        menu.addItem (1, fr ("Garder les courbes d'Orbiter (elles envoient leurs CC en plus de Biocycles)"), true, processor.garderCourbes.load());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&boutonBiocycles), [this] (int r)
        {
            if (r == 1)
            {
                processor.garderCourbes = ! processor.garderCourbes.load();
                majLienBiocycles();
            }
        });
    };
    for (int c = 0; c < PluginProcessor::nbCourbes; ++c)
    {
        lignes.push_back (std::make_unique<LigneCourbe> (processor, c));
        addChildComponent (*lignes.back());
    }
    plusCourbe.setTooltip (fr ("Ajoute une courbe (jusqu'à 8)."));
    moinsCourbe.setTooltip (fr ("Retire la dernière courbe (4 au moins)."));
    plusCourbe.onClick = [this] { processor.courbesVisibles = juce::jmin (PluginProcessor::nbCourbes, processor.courbesVisibles.load() + 1); montrerPage (3); };
    moinsCourbe.onClick = [this] { processor.courbesVisibles = juce::jmax (4, processor.courbesVisibles.load() - 1); montrerPage (3); };
    addChildComponent (plusCourbe);
    addChildComponent (moinsCourbe);

    static const char* nomsDes[5] = { "Rythme", "Hauteurs", "Timbre", "Vie", "Tout" };
    for (int d = 0; d < 5; ++d)
    {
        auto& b = des[(size_t) d];
        b.setButtonText (fr (nomsDes[d]));
        b.setTooltip (fr ("Dé : clic = petite dose (on bouge autour), Maj-clic = grande dose (on tire dans toute la plage). Notes 56 à 60. Revenir annule les hauteurs."));
        b.onClick = [this, d]
        {
            const bool grand = juce::ModifierKeys::getCurrentModifiers().isShiftDown() || d == 4;
            processor.lancerDe ((PluginProcessor::Groupe) d, grand);
        };
        addAndMakeVisible (b);
    }
    ongletMemoires.onClick = [this] { montrerPage (2); };
    ongletSortie.onClick = [this] { montrerPage (1); };

    // Memoires
    for (int gx = 0; gx < PluginProcessor::nbGalaxies; ++gx)
        galaxie.addItem ("Galaxy " + juce::String (gx + 1), gx + 1);
    galaxie.setTooltip (fr ("La Galaxie dont on voit les 16 cases. Cosmogony la choisit quand il arme un snapshot."));
    galaxie.onChange = [this] { processor.galaxie = galaxie.getSelectedItemIndex(); majCases(); };
    addAndMakeVisible (galaxie);
    for (int c = 0; c < PluginProcessor::nbCasesMemoire; ++c)
    {
        auto& b = cases[(size_t) c];
        b.setTooltip (fr ("Clic : choisir cette case et la rappeler si elle est pleine (à la quantif). Cosmogony la rappelle au snapshot de la même case."));
        b.onClick = [this, c]
        {
            processor.caseChoisie = c;
            processor.rappeler (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + c);
            majCases();
        };
        addAndMakeVisible (b);
    }
    garderIci.setTooltip (fr ("Range le jeu actuel (rôle, idée, vie, Program Change) dans la case choisie (note 53)."));
    garderIci.onClick = [this] { processor.demander (PluginProcessor::Geste::garder); };
    effacer.setTooltip (fr ("Vide la case choisie."));
    effacer.onClick = [this]
    {
        processor.effacer (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + processor.caseChoisie.load());
        majCases();
    };
    addAndMakeVisible (garderIci);
    addAndMakeVisible (effacer);

    // Patterns (16 cases) et bibliotheque
    for (int c = 0; c < PluginProcessor::nbPatterns; ++c)
    {
        auto& b = patternsB[(size_t) c];
        b.onClick = [this, c]
        {
            const auto mods = juce::ModifierKeys::currentModifiers;
            if (mods.isAltDown())
            {
                processor.viderPattern (c);
                direBiblio (fr ("Pattern ") + juce::String (c + 1) + fr (" vidé."));
            }
            else if (mods.isShiftDown() || ! processor.patternPlein (c))
                direBiblio (orbiter_presets::rangerPattern (processor, c));
            else if (processor.rappelerPattern (c))
                direBiblio (fr ("Pattern ") + juce::String (c + 1) + " : " + processor.nomPattern (c));
            majPatterns();
        };
        addAndMakeVisible (b);
    }
    biblioB.setTooltip (fr ("Menu : ouvrir la bibliothèque de presets Droz, ou capturer la phrase qui joue. Bibliothèque : phrases, réglages du rôle, jeu, fiche son, kits, et ce qui a été capturé (« À trier »)."));
    // 21/12 : Capturer passe dans le menu Bibliotheque (comme Patterns du Drum Sequencer)
    biblioB.onClick = [this]
    {
        juce::PopupMenu mb;
        mb.addItem (1, fr ("Ouvrir la bibliothèque de presets…"));
        mb.addItem (2, fr ("Capturer la phrase qui joue (« À trier »)"));
        juce::Component::SafePointer<PluginEditor> moi (this);
        mb.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&biblioB), [moi] (int r) {
            if (moi == nullptr)
                return;
            if (r == 1)
                moi->ouvrirBibliotheque();
            else if (r == 2)
                moi->direBiblio (orbiter_presets::capturer (moi->processor));
        });
    };
    addAndMakeVisible (biblioB);
    pc.setTooltip (fr ("Envoie Bank MSB, Bank LSB puis le Program Change quand ils changent ou qu'une mémoire bascule. Analog Lab V les suit (pas Analog Lab Play)."));
    sel.setTooltip (fr ("Envoie un CC pour un sélecteur d'instruments de Bitwig : la solution pour Vital, qui ignore les Program Change."));
    addAndMakeVisible (pc);
    addAndMakeVisible (sel);
    for (auto* k : { &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        addAndMakeVisible (*k);
    aPc = std::make_unique<Bouton> (s, "pc", pc);
    aSel = std::make_unique<Bouton> (s, "sel", sel);
    aPcMsb = std::make_unique<Slider> (s, "pc_msb", pcMsb.slider);
    aPcLsb = std::make_unique<Slider> (s, "pc_lsb", pcLsb.slider);
    aPcProg = std::make_unique<Slider> (s, "pc_prog", pcProg.slider);
    aSelCc = std::make_unique<Slider> (s, "sel_cc", selCc.slider);
    aSelVal = std::make_unique<Slider> (s, "sel_val", selVal.slider);

    // Menus remplis depuis les parametres (memes libelles)
    auto remplir = [&] (juce::ComboBox& b, const char* id)
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            b.addItemList (choix->choices, 1);
    };
    remplir (role, "role");
    remplir (moteur, "moteur");
    remplir (style, "style");
    remplir (energieSource, "energie_source");
    remplir (quantif, "quantif");
    ajouterMenu (role, fr ("Le rôle joué : sub, basse, drone, pad, accords, arpège, lead, contrechant, acid, percs synthé, ear candy FX ou transitions."));
    ajouterMenu (jeu, fr ("La façon de jouer le rôle (les jeux de Compost)."));
    ajouterMenu (moteur, fr ("Compost : écrit d'après la grille. Markov : réécrit les intervalles de l'idée (rôles à une voix)."));
    ajouterMenu (style, fr ("Le style d'écriture. Suit Cosmogony : prend le style choisi là-bas."));
    ajouterMenu (energieSource, fr ("D'où vient l'énergie : le bus de Cosmogony, l'énergie générale, ou la valeur fixe."));
    ajouterMenu (quantif, fr ("Quand un changement d'idée prend effet : au temps, à la mesure, ou en fin de grille."));
    aRole = std::make_unique<Combo> (s, "role", role);
    aMoteur = std::make_unique<Combo> (s, "moteur", moteur);
    aStyle = std::make_unique<Combo> (s, "style", style);
    aEnergieSource = std::make_unique<Combo> (s, "energie_source", energieSource);
    aQuantif = std::make_unique<Combo> (s, "quantif", quantif);

    // Jeu : sa liste depend du role, le parametre est l'index
    jeu.onChange = [this]
    {
        if (auto* pj = processor.apvts.getParameter ("jeu"))
        {
            const int i = jeu.getSelectedId() - 1; // 0.8 : l'id = index + 1 (la liste est rangee par familles)
            if (i >= 0)
                pj->setValueNotifyingHost (pj->convertTo0to1 ((float) i));
        }
    };

    for (auto* k : { &vie, &octave, &energieFixe, &canal, &canalCmd, &bus, &freezeMesures })
        addAndMakeVisible (*k);
    aVie = std::make_unique<Slider> (s, "vie", vie.slider);
    aOctave = std::make_unique<Slider> (s, "octave", octave.slider);
    aEnergieFixe = std::make_unique<Slider> (s, "energie_fixe", energieFixe.slider);
    aCanal = std::make_unique<Slider> (s, "canal", canal.slider);
    aCanalCmd = std::make_unique<Slider> (s, "canal_cmd", canalCmd.slider);
    aBus = std::make_unique<Slider> (s, "bus", bus.slider);
    aFreezeMesures = std::make_unique<Slider> (s, "freeze_mesures", freezeMesures.slider);

    regenerer.setTooltip (fr ("Nouvelle idée (note 48). Revenir la défait."));
    muter.setTooltip (fr ("Fait évoluer l'idée sans la jeter (note 49)."));
    revenir.setTooltip (fr ("Revient à l'idée d'avant (note 50), jusqu'à 10 pas."));
    garder.setTooltip (fr ("Garde l'idée dans la mémoire armée (note 53)."));
    freeze.setTooltip (fr ("Fige la partie et la boucle (note 51). La grille continue derrière."));
    regenerer.onClick = [this] { processor.demander (PluginProcessor::Geste::regenerer); };
    muter.onClick = [this] { processor.demander (PluginProcessor::Geste::muter); };
    revenir.onClick = [this] { processor.demander (PluginProcessor::Geste::revenir); };
    garder.onClick = [this] { processor.demander (PluginProcessor::Geste::garder); };
    freeze.setClickingTogglesState (true);
    for (juce::TextButton* b : std::initializer_list<juce::TextButton*> { &regenerer, &muter, &revenir, &garder, &freeze })
        addAndMakeVisible (*b);
    aFreeze = std::make_unique<Bouton> (s, "freeze", freeze);

    // Reglages propres a chaque role (montres selon le role)
    const auto ajouterRole = [&] (const char* id, const char* nom, const char* aide) {
        cellulesRole.push_back (std::make_unique<Cellule> (s, id, fr (nom), fr (aide)));
        addChildComponent (*cellulesRole.back());
    };
    ajouterRole ("kick", "Kick", "Face au kick du Drum Sequencer : Ignore, Suit (joue avec les frappes) ou Évite (laisse la place).");
    ajouterRole ("subdivision", "Subdivision", "Rejoue chaque note sur sa durée en noires, croches, doubles croches ou triolets. Selon le jeu : comme le jeu l'écrit.");
    ajouterRole ("approche", "Approche", "Comment la basse arrive sur l'accord suivant : note de gamme voisine (diatonique) ou demi-ton (chromatique).");
    ajouterRole ("glide", "Glide", "Les notes se chevauchent un peu : le portamento d'un synthé mono en mode legato.");
    ajouterRole ("nappe_voix", "Voix", "Nombre de notes tenues (3 à 6).");
    ajouterRole ("nappe_ouverture", "Ouverture", "Serrée : les voix dans une octave. Ouverte (drop 2), Large (drop 2 et 4) : plus d'air.");
    ajouterRole ("nappe_rejeu", "Rejeu", "Tenue : les notes communes restent liées. Par accord ou par mesure : tout est rejoué (l'enveloppe repart).");
    ajouterRole ("nappe_place", "Place", "Autour : dans le registre des accords. Dessus : une octave plus haut.");
    ajouterRole ("acc_sons", "Sons", "Triades ou accords de quatre sons (septièmes).");
    ajouterRole ("acc_basse", "Avec la basse", "Garde la voix grave dans les accords (sinon le rôle Basse la joue).");
    ajouterRole ("arp_vitesse", "Vitesse", "La durée d'un pas de l'arpège.");
    ajouterRole ("arp_octaves", "Octaves", "Sur combien d'octaves l'arpège monte (1 à 4). Double-clic : 2.");
    ajouterRole ("arp_gate", "Gate", "Part du pas que dure la note : court = détaché, plus de 100 % = lié. Double-clic : 80 %.");
    ajouterRole ("arp_redemarrage", "Redémarrage", "Quand le motif repart : à chaque accord, à chaque mesure, jamais (continu), ou de la note la plus proche.");
    ajouterRole ("mel_forme", "Forme", "La forme rythmique de la phrase : AABA, période, sentence... Selon le jeu : celle du jeu.");
    ajouterRole ("mel_phrase", "Phrase", "Longueur d'une phrase en mesures. La grille : toute la grille.");
    ajouterRole ("mel_ambitus", "Ambitus", "Écart entre la note la plus grave et la plus aiguë, en demi-tons. Double-clic : 12.");
    ajouterRole ("mel_ornements", "Ornements", "Appoggiatures et retards écrits dans l'idée. Double-clic : 20 %.");
    ajouterRole ("mel_passage", "Passage", "Notes de passage qui remplissent les tierces et les quartes. Double-clic : 30 %.");
    ajouterRole ("mel_liees", "Liées", "Deux mêmes notes qui se suivent n'en font qu'une.");
    ajouterRole ("contre_place", "Place", "Sous la mélodie (comme un cor sous le chant) ou au-dessus (un descant).");
    ajouterRole ("contre_contraire", "Contraire", "Poids du mouvement contraire face à la mélodie. Double-clic : 60 %.");
    ajouterRole ("acid_silences", "Silences", "Les trous de la ligne : 0 elle roule, 50 % elle respire comme le corpus, 100 % pleine de silences. Double-clic : 50 %.");
    ajouterRole ("acid_slides", "Slides", "Notes liées à la suivante (portamento du synthé en legato). 50 % : comme le corpus. Double-clic : 50 %.");
    ajouterRole ("acid_accents", "Accents", "Notes accentuées (vélocité haute, CC timbre à 110). 50 % : comme le corpus. Double-clic : 50 %.");
    ajouterRole ("acid_longueur", "Longueur", "La ligne fait une ou deux mesures, puis se répète sur la grille.");
    ajouterRole ("perc_couleur", "Couleur", "Pluck : les notes de l'accord, en haut. Bois et peau : deux percussions accordées. Noise : trois touches fixes (60, 62, 64) pour un bruit.");
    ajouterRole ("perc_evite", "Évite", "Laisse les temps libres pour le kick et la caisse claire (le coup glisse d'une double croche).");
    ajouterRole ("clave", "Clave", "Suit la clave du morceau (accents du Drum Sequencer, ou celle de Cosmogony). Jusqu'à 50 % : les notes sur un accent jouent plus fort, les autres un peu plus doux. Au-delà : les notes de basse voisines d'un accent viennent s'y poser. 0 : ignore la clave. Double-clic : 50 %.");
    ajouterRole ("rarete", "Rareté", "0 : environ un objet par mesure. 100 % : environ un toutes les 16 mesures. Un objet se tait si une autre piste joue à sa place. Double-clic : 60 %.");
    ajouterRole ("trans_fins", "Fins de grille", "Un petit passage à la fin de chaque grille (coup inverse, bruit montant). Les drops de Cosmogony jouent toujours leur montée et leur impact.");
    ajouterRole ("cc_a", "CC timbre", "Envoyé avec chaque attaque : l'accent (acid), le bruit (percs), la rafale (ear candy), la courbe de montée (transitions). 0 : aucun. Double-clic : 70.");
    ajouterRole ("cc_b", "CC longueur", "Percs : la longueur de chaque coup (haut = court). 0 : aucun. Double-clic : 72.");

    // Tiroir Vie
    const auto ajouterVie = [&] (const char* id, const char* nom, const char* aide, const char* resume) {
        cellulesVie.push_back (std::make_unique<Cellule> (s, id, fr (nom), fr (aide)));
        tiroirVie.ajouter (*cellulesVie.back(), fr (resume));
    };
    // 21/12 (Zomban : plus clair) : trois groupes, et quelques mots sous chaque reglage
    tiroirVie.section (fr ("Les notes : ce qui change d'un tour à l'autre"));
    ajouterVie ("vie_silences", "Silences", "Des notes tombent pour faire respirer (les ornements d'abord). Double-clic : 50 %.", "des notes se taisent");
    ajouterVie ("vie_ornements", "Ornements", "Appoggiatures avant une note ; fantômes avant une note de basse. Double-clic : 30 %.", "petites notes juste avant");
    ajouterVie ("vie_tonales", "Hauteurs", "Variations tonales : une note voisine dans la gamme, parfois un saut d'octave (lead, arpège). Double-clic : 50 %.", "une note voisine, une octave");
    ajouterVie ("vie_rythme", "Rythme", "Variations rythmiques : anticipation, retard, syncope, une note doublée en doubles croches. Double-clic : 20 %.", "en avance, en retard, doublée");
    tiroirVie.section (fr ("Le toucher"));
    ajouterVie ("vie_velocite", "Vélocité", "Les forces bougent, le temps un peu plus appuyé. Double-clic : 30 %.", "les forces bougent");
    ajouterVie ("vie_humain", "Humain", "Petits décalages de jeu (quelques millisecondes). Double-clic : 0.", "décalages de quelques ms");
    ajouterVie ("vie_longueur", "Longueur", "Les durées varient : plus court (staccato), parfois plus lié. Double-clic : 0.", "notes plus courtes ou liées");
    tiroirVie.section (fr ("Sur plusieurs tours"));
    ajouterVie ("vie_evolution", "Évolution", "Le groupe A A B A : sur 2, 4 ou 8 cycles, le cycle du milieu varie plus. Aucune : chaque tour pareil.", "A A B A : un tour varie plus");
    ajouterVie ("vie_memoire", "Mémoire", "0 : variations neuves à chaque groupe. Plus haut : les mêmes reviennent, comme un refrain. Double-clic : 0.", "les variations reviennent");
    tiroirVie.note = fr ("Le potard Vie multiplie toutes ces doses : à 0, l'idée joue telle quelle.");
    addChildComponent (tiroirVie);
    boutonVie.setTooltip (fr ("Ouvre le détail de Vie : silences, ornements, variations tonales et rythmiques, vélocité, humain, longueur, évolution, mémoire."));
    boutonVie.onClick = [this] { ouvrirTiroir (tiroir == 1 ? 0 : 1); };
    addAndMakeVisible (boutonVie);

    // Grille : suit Cosmogony ou autonome, son tiroir
    remplir (grilleSource, "grille_source");
    ajouterMenu (grilleSource, fr ("Suit Cosmogony : la grille du live. Autonome : Orbiter écrit sa propre grille (bouton Grille)."));
    aGrilleSource = std::make_unique<Combo> (s, "grille_source", grilleSource);
    const auto ajouterGrille = [&] (const char* id, const char* nom, const char* aide) {
        cellulesGrille.push_back (std::make_unique<Cellule> (s, id, fr (nom), fr (aide)));
        tiroirGrille.ajouter (*cellulesGrille.back());
    };
    ajouterGrille ("grille_style", "Style", "Le style de la progression (les mêmes que Cosmogony).");
    tiroirGrille.ajouter (genererGrille);
    ajouterGrille ("grille_mesures", "Mesures", "Nombre de mesures de la grille, un accord par mesure. Double-clic : 4.");
    ajouterGrille ("grille_7e", "7e", "Accords de quatre sons permis.");
    ajouterGrille ("grille_surprise", "Surprises", "0 : les enchaînements les plus courants du style ; haut : des accords plus rares. Double-clic : 50 %.");
    ajouterGrille ("grille_tonique", "Fondamentale", "La tonique de la grille d'Orbiter.");
    ajouterGrille ("grille_gamme", "Mode", "La gamme (25 modes de Compost).");
    ajouterGrille ("grille_macros", "Reçoit les macros", "Cochée : l'énergie, les drops, l'arc, le style et les snapshots de Cosmogony pilotent encore Orbiter.");
    tiroirGrille.note = fr ("En Autonome, Orbiter joue sur cette grille. Générer : une nouvelle progression.");
    genererGrille.setTooltip (fr ("Écrit une nouvelle grille dans le style choisi."));
    genererGrille.onClick = [this] { processor.demander (PluginProcessor::Geste::grille); };
    addChildComponent (tiroirGrille);
    boutonGrille.setTooltip (fr ("Ouvre la grille d'Orbiter (style, Générer, mesures, 7e, surprises, fondamentale, mode, macros)."));
    boutonGrille.onClick = [this] { ouvrirTiroir (tiroir == 2 ? 0 : 2); };
    addAndMakeVisible (boutonGrille);
    boutonGamme.setTooltip (fr ("Le rouleau : seulement les notes de la gamme, ou les 12 notes (chromatique)."));
    boutonGamme.onClick = [this] { processor.pianoGamme = ! processor.pianoGamme.load(); };
    addAndMakeVisible (boutonGamme);

    ecoute.setTooltip (fr ("Une petite voix d'esquisse dans le plugin, pour entendre la partie sans synthé."));
    addAndMakeVisible (ecoute);
    aEcoute = std::make_unique<Bouton> (s, "ecoute", ecoute);

    remplirJeux();
    montrerPage (processor.pageAffichee.load());

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (760, 640, 2000, 1400); // 0.8 : la grille garde de la place au-dessus des onglets
    setSize (width, height);
    setWantsKeyboardFocus (true); // 21/12 : Ctrl+Z / Ctrl+Y
    visuel.nouvelOrdre = [this] { return ++ordreCompteur; };
    ready = true;
    timerCallback();
    startTimerHz (10);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PluginEditor::remplirJeux()
{
    const int r = (int) processor.apvts.getRawParameterValue ("role")->load();
    const int j = (int) processor.apvts.getRawParameterValue ("jeu")->load();
    if (r != roleAffiche)
    {
        roleAffiche = r;
        jeu.clear (juce::dontSendNotification);
        const auto& noms = gen::jeux ((gen::Role) r);
        // 0.8 (Zomban : « trop fouillis ») : les jeux de basse ranges par familles, avec un titre par famille
        struct Famille { const char* titre; std::vector<int> jeux; };
        static const std::vector<Famille> basse {
            { "Posées", { 0, 1, 24, 2, 3, 20 } },
            { "Électro", { 4, 5, 6, 7, 8, 12, 16 } },
            { "Doubles croches", { 25, 26, 27 } },
            { "Groove", { 9, 10, 11, 13, 14, 15, 23 } },
            { "Du monde", { 17, 18, 19 } },
            { "Arpégées", { 21, 22 } } };
        if (r == (int) gen::Role::basse)
        {
            std::vector<bool> mis (noms.size(), false);
            for (const auto& f : basse)
            {
                jeu.addSectionHeading (fr (f.titre));
                for (int k : f.jeux)
                    if (k >= 0 && k < (int) noms.size())
                    {
                        jeu.addItem (fr (noms[(size_t) k]), k + 1);
                        mis[(size_t) k] = true;
                    }
            }
            for (size_t k = 0; k < noms.size(); ++k) // un jeu ajoute plus tard sans famille : a la fin
                if (! mis[k])
                    jeu.addItem (fr (noms[k]), (int) k + 1);
        }
        else
            for (size_t k = 0; k < noms.size(); ++k)
                jeu.addItem (fr (noms[k]), (int) k + 1);
    }
    const int id = juce::jlimit (1, juce::jmax (1, (int) gen::jeux ((gen::Role) r).size()), j + 1);
    if (jeu.getSelectedId() != id)
        jeu.setSelectedId (id, juce::dontSendNotification);
}

Cellule* PluginEditor::cellule (const juce::String& id)
{
    for (auto& c : cellulesRole)
        if (c->id == id)
            return c.get();
    return nullptr;
}

void PluginEditor::majRole()
{
    const int r = (int) processor.apvts.getRawParameterValue ("role")->load();
    if (r == roleCellules)
        return;
    roleCellules = r;
    static const std::vector<std::vector<const char*>> parRole {
        { "subdivision", "glide", "kick", "clave" },                                                         // sub
        { "subdivision", "approche", "glide", "kick", "clave" },                                             // basse
        { "nappe_voix", "nappe_ouverture", "nappe_place" },                                         // drone
        { "nappe_voix", "nappe_ouverture", "nappe_rejeu", "nappe_place" },                          // pad
        { "acc_sons", "acc_basse" },                                                                // accords
        { "arp_vitesse", "arp_octaves", "arp_gate", "arp_redemarrage", "clave" },                            // arpege
        { "mel_forme", "mel_phrase", "mel_ambitus", "mel_ornements", "mel_passage", "mel_liees", "glide" }, // lead
        { "contre_place", "contre_contraire", "mel_forme", "mel_ambitus", "mel_ornements", "glide" }, // contrechant
        { "acid_silences", "acid_slides", "acid_accents", "acid_longueur", "cc_a", "clave" },                // acid
        { "perc_couleur", "perc_evite", "kick", "cc_a", "cc_b", "clave" },                                   // percs synthe
        { "rarete", "cc_a" },                                                                       // ear candy
        { "trans_fins", "cc_a" }                                                                    // transitions
    };
    visiblesRole.clear();
    for (auto* id : parRole[(size_t) juce::jlimit (0, (int) parRole.size() - 1, r)])
        if (auto* c = cellule (id))
            visiblesRole.push_back (c);
    for (auto& c : cellulesRole)
        c->setVisible (page == 0 && std::find (visiblesRole.begin(), visiblesRole.end(), c.get()) != visiblesRole.end());
    resized();
}

void PluginEditor::placerCellules (juce::Rectangle<int> zone, const std::vector<Cellule*>& cs, int colonnes)
{
    const int w = (zone.getWidth() - (colonnes - 1) * 8) / colonnes;
    for (size_t i = 0; i < cs.size(); ++i)
    {
        const int c = (int) i % colonnes, l = (int) i / colonnes;
        cs[i]->setBounds (zone.getX() + c * (w + 8), zone.getY() + l * (Cellule::hauteur + 6), w, Cellule::hauteur);
    }
}

void PluginEditor::ouvrirTiroir (int t)
{
    tiroir = t;
    tiroirVie.setVisible (t == 1 && page == 0);
    tiroirGrille.setVisible (t == 2 && page == 0);
    boutonVie.setToggleState (t == 1, juce::dontSendNotification);
    boutonGrille.setToggleState (t == 2, juce::dontSendNotification);
    resized();
}

void PluginEditor::majCases()
{
    const int gx = processor.galaxie.load();
    if (galaxie.getSelectedItemIndex() != gx)
        galaxie.setSelectedItemIndex (gx, juce::dontSendNotification);
    const int choisie = processor.caseChoisie.load(), jouee = processor.caseJouee.load();
    for (int c = 0; c < PluginProcessor::nbCasesMemoire; ++c)
    {
        const int idx = gx * PluginProcessor::nbCasesMemoire + c;
        auto& b = cases[(size_t) c];
        const bool pleine = processor.estPleine (idx);
        auto texte = juce::String (c + 1);
        if (c == choisie)
            texte = "[ " + texte + " ]";
        if (b.getButtonText() != texte)
            b.setButtonText (texte);
        b.setToggleState (idx == jouee, juce::dontSendNotification);
        b.setAlpha (pleine || c == choisie ? 1.0f : 0.45f);
    }
}

void PluginEditor::majPatterns()
{
    const int joue = processor.patternJoue.load();
    for (int c = 0; c < PluginProcessor::nbPatterns; ++c)
    {
        auto& b = patternsB[(size_t) c];
        const bool plein = processor.patternPlein (c);
        const auto texte = juce::String (c + 1);
        if (b.getButtonText() != texte)
            b.setButtonText (texte);
        b.setToggleState (plein && c == joue, juce::dontSendNotification);
        b.setAlpha (plein ? 1.0f : 0.45f);
        const auto aide = (plein ? processor.nomPattern (c) + fr (" · clic : le jouer ; Maj + clic : ranger la phrase actuelle à la place ; Alt + clic : vider.")
                                 : fr ("Case vide · clic : ranger la phrase qui joue (aussi dans la bibliothèque)."));
        if (b.getTooltip() != aide)
            b.setTooltip (aide);
    }
}

void PluginEditor::direBiblio (const juce::String& t)
{
    messageBiblio = t;
    messageBiblioDebut = juce::Time::getMillisecondCounter();
    pied = {};
}

void PluginEditor::noterHistorique()
{
    // Une photo quand plus aucun bouton de souris n'est tenu et que les reglages ont change : un geste = une etape.
    if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        return;
    auto etat = processor.apvts.copyState();
    if (positionHistorique >= 0 && historique[(size_t) positionHistorique].isEquivalentTo (etat))
        return;
    historique.resize ((size_t) (positionHistorique + 1)); // une nouvelle branche efface ce qui avait ete annule
    ordres.resize (historique.size());
    historique.push_back (std::move (etat));
    ordres.push_back (++ordreCompteur);
    if (historique.size() > 64)
    {
        historique.erase (historique.begin());
        ordres.erase (ordres.begin());
    }
    positionHistorique = (int) historique.size() - 1;
}

bool PluginEditor::annuler()
{
    noterHistorique();
    // 0.8 : la derniere action est peut-etre une edition de notes dans la grille
    const uint32_t ordreReglage = positionHistorique > 0 ? ordres[(size_t) positionHistorique] : 0u;
    if (visuel.dernierOrdre() > ordreReglage)
        return visuel.annulerEdition();
    if (positionHistorique <= 0)
        return false;
    --positionHistorique;
    processor.apvts.replaceState (historique[(size_t) positionHistorique].createCopy());
    return true;
}

bool PluginEditor::refaire()
{
    if (positionHistorique < 0 || positionHistorique + 1 >= (int) historique.size())
        return false;
    ++positionHistorique;
    processor.apvts.replaceState (historique[(size_t) positionHistorique].createCopy());
    return true;
}

bool PluginEditor::keyPressed (const juce::KeyPress& k)
{
    const auto mods = k.getModifiers();
    if (! mods.isCommandDown())
        return false;
    const int c = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) k.getKeyCode());
    if (c == 'z' && ! mods.isShiftDown())
        return annuler() || true;
    if (c == 'y' || (c == 'z' && mods.isShiftDown()))
        return refaire() || true;
    return false;
}

void PluginEditor::menuReglages()
{
    juce::PopupMenu mr, taille;
    static const int pourcents[] = { 75, 100, 125, 150 };
    for (int i = 0; i < 4; ++i)
        taille.addItem (10 + i, juce::String (pourcents[i]) + " %", true, std::abs (getWidth() - 1000 * pourcents[i] / 100) < 4);
    mr.addSubMenu (fr ("Taille de la fenêtre"), taille);
    mr.addItem (1, fr ("Sortie et réglages du VST (canaux, bus, freeze, écoute)"), true, page == 1);
    juce::Component::SafePointer<PluginEditor> moi (this);
    mr.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&reglagesB), [moi] (int r) {
        if (moi == nullptr)
            return;
        if (r >= 10 && r < 14)
            moi->setSize (1000 * pourcents[r - 10] / 100, 760 * pourcents[r - 10] / 100);
        else if (r == 1)
            moi->montrerPage (moi->page == 1 ? 0 : 1);
    });
}

void PluginEditor::ouvrirBibliotheque()
{
    juce::Component::SafePointer<PluginEditor> moi (this);
    bibliotheque.ouvrir (*this, orbiter_presets::client (processor, [moi] (const juce::String& t) {
                             if (moi != nullptr)
                                 moi->direBiblio (t);
                         }),
                         1, droz::biblio::sc::phrase);
    if (auto* n = bibliotheque.navigateur())
        n->poserCadenas (processor.cadenas);
}

void PluginEditor::montrerPage (int p)
{
    page = p;
    processor.pageAffichee = p;
    ongletJeu.setToggleState (page == 0, juce::dontSendNotification);
    ongletSortie.setToggleState (page == 1, juce::dontSendNotification);
    reglagesB.setToggleState (page == 1, juce::dontSendNotification);
    ongletMemoires.setToggleState (page == 2, juce::dontSendNotification);
    ongletCourbes.setToggleState (page == 3, juce::dontSendNotification);
    visuel.setVisible (true); // 0.8 (Zomban) : la grille reste visible sur toutes les pages
    for (int c = 0; c < (int) lignes.size(); ++c)
        lignes[(size_t) c]->setVisible (page == 3 && c < processor.courbesVisibles.load());
    plusCourbe.setVisible (page == 3);
    moinsCourbe.setVisible (page == 3);
    for (auto& b : des)
        b.setVisible (page == 0);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &galaxie, &garderIci, &effacer, &pc, &sel, &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        c->setVisible (page == 2);
    for (auto& b : cases)
        b.setVisible (page == 2);
    for (auto& b : patternsB)
        b.setVisible (page == 2);
    resized();
    for (juce::Component* c : std::initializer_list<juce::Component*> { &role, &jeu, &moteur, &style, &energieSource, &quantif, &boutonVie,
                                                                         &vie, &octave, &energieFixe, &regenerer, &muter, &revenir, &garder, &freeze })
        c->setVisible (page == 0);
    roleCellules = -1;
    majRole();
    ouvrirTiroir (page == 0 ? tiroir : 0);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &canal, &canalCmd, &bus, &freezeMesures, &ecoute })
        c->setVisible (page == 1);
    repaint();
}

void PluginEditor::majLienBiocycles()
{
    const bool lie = processor.biocyclesLie.load();
    if (lie != boutonBiocycles.isVisible())
    {
        boutonBiocycles.setVisible (lie);
        resized();
    }
    boutonBiocycles.setAlpha (processor.garderCourbes.load() ? 0.6f : 1.0f);
    const bool cachees = processor.courbesCoupees();
    if (cachees == courbesCachees)
        return;
    courbesCachees = cachees;
    ongletCourbes.setVisible (! cachees);
    resized();
    if (cachees && page == 3)
        montrerPage (0);
}

void PluginEditor::timerCallback()
{
    noterHistorique();
    if (const bool pm = processor.phraseImposee(); pm != phraseMain)
    {
        phraseMain = pm;
        repaint (aideEdition);
    }
    majLienBiocycles();
    remplirJeux();
    majRole();
    {
        const auto t = processor.pianoGamme.load() ? fr ("Gamme") : fr ("Chromatique");
        if (boutonGamme.getButtonText() != t)
            boutonGamme.setButtonText (t);
        const bool autonome = processor.apvts.getRawParameterValue ("grille_source")->load() > 0.5f;
        boutonGrille.setAlpha (autonome ? 1.0f : 0.5f);
    }
    majCases();
    majPatterns();
    PluginProcessor::Vue v;
    processor.lireVue (v);
    const auto& h = v.harmonie;
    voyant.setRelie (v.relie, fr (gen::nomTonique (h.tonique)) + " " + fr (droz::boson::gammes()[(size_t) juce::jlimit (0, (int) droz::boson::gammes().size() - 1, h.rangGamme)].nom));
    juce::String texte = (v.autonome ? (v.relie ? fr ("Grille d'Orbiter, macros de Cosmogony") : fr ("Grille d'Orbiter"))
                                     : (v.relie ? fr ("Suit Cosmogony") : fr ("Seul (grille de secours)")))
                         + fr ("  ·  énergie ") + juce::String (v.palier + 1) + "/5";
    {
        static const char* noms[] = { "", "ambient", "dub techno", "tech", "dubstep", "IDM", "folktronica" };
        if (v.style > 0 && v.style < 7)
            texte += fr ("  ·  style ") + noms[v.style];
    }
    if (v.arcMesures > 0.0f)
        texte += fr ("  ·  arc ") + juce::String (juce::roundToInt (v.arcPhase * 100.0f)) + " % de " + juce::String (juce::roundToInt (v.arcMesures)) + " mesures";
    if (v.message.isNotEmpty())
        texte += "  ·  " + v.message;
    if (messageBiblio.isNotEmpty() && juce::Time::getMillisecondCounter() - messageBiblioDebut < 6000)
        texte = messageBiblio;
    if (texte != pied)
    {
        pied = texte;
        repaint (getLocalBounds().removeFromBottom (m::footer));
    }
}

static int hauteurBas() { return 18 + 3 * (m::row + 8) + 2 * (Cellule::hauteur + 6) + m::row + 2 * m::gap + 4; }
// 0.8 : hauteur du cadre de la page, sous les onglets (la grille prend le reste au-dessus)
static int hauteurPage (int page, int courbes)
{
    if (page == 3)
        return 18 + courbes * 40 + m::gap + m::row + 2 * m::gap;
    return hauteurBas();
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);
    auto name = fr (JucePlugin_Name);
    if (name.startsWithIgnoreCase ("droz "))
        name = name.substring (5);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, pied);
    if (! aideEdition.isEmpty())
    {
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::body (11.5f));
        if (phraseMain)
        {
            g.setColour (c::accent);
            g.drawFittedText (fr ("Partie imposée (éditée ou chargée) : Vie et énergie la font encore bouger · Régénérer revient au moteur · Ctrl+Z annule"),
                              aideEdition, juce::Justification::centredLeft, 2, 0.8f);
        }
        else
            g.drawFittedText (fr ("Grille : clic = poser une note · glisser = déplacer · bord droit = longueur · double-clic ou clic droit = effacer"),
                              aideEdition, juce::Justification::centredLeft, 2, 0.8f);
    }

    // Cadres de la page
    area.removeFromBottom (m::footer);
    if (page == 3)
    {
        droz::ui::drawPanel (g, area.reduced (m::margin).removeFromBottom (hauteurPage (3, processor.courbesVisibles.load())), fr ("Courbes CC (dose = macro)"));
        return;
    }
    auto bas = area.reduced (m::margin).removeFromBottom (hauteurBas());
    if (page == 0)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() * 3 / 5);
        bas.removeFromLeft (m::gap);
        droz::ui::drawPanel (g, gauche, fr ("Idée"));
        droz::ui::drawPanel (g, bas, fr ("Vie et énergie"));
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (fr ("Varier"), varierZone, juce::Justification::centredLeft);
    }
    else if (page == 2)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() / 2);
        bas.removeFromLeft (m::gap);
        droz::ui::drawPanel (g, gauche, fr ("Mémoires"));
        droz::ui::drawPanel (g, bas, fr ("Preset du synthé"));
        if (! zonePatterns.isEmpty())
        {
            g.setColour (droz::ui::colours::dim);
            g.setFont (droz::ui::caps (9.0f));
            g.drawText (fr ("Patterns · clic vide = ranger, plein = jouer, Alt = vider"), zonePatterns.removeFromTop (16), juce::Justification::centredLeft);
        }
    }
    else
    {
        droz::ui::drawPanel (g, bas, fr ("Sortie MIDI"));
    }
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    bibliotheque.suivre (getLocalBounds());

    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    // 0.8 (Zomban) : en haut, les reglages de la grille ; la grille au milieu, toujours visible, prend la place qui
    // reste ; les onglets EN BAS, juste au-dessus de la page.
    auto haut = area.removeFromTop (m::row);
    voyant.setBounds (haut.removeFromRight (60));
    haut.removeFromRight (4);
    reglagesB.setBounds (haut.removeFromRight (m::row + 6));
    haut.removeFromRight (4);
    if (boutonBiocycles.isVisible())
    {
        boutonBiocycles.setBounds (haut.removeFromRight (100));
        haut.removeFromRight (4);
    }
    {
        const int place = haut.getWidth() - 8;
        const int wg = juce::jmin (100, place / 5), ws = juce::jmin (170, place / 3);
        boutonGamme.setBounds (haut.removeFromRight (wg));
        haut.removeFromRight (8);
        boutonGrille.setBounds (haut.removeFromRight (wg));
        haut.removeFromRight (4);
        grilleSource.setBounds (haut.removeFromRight (ws));
        haut.removeFromRight (m::gap);
        biblioB.setBounds (haut.removeFromLeft (juce::jmin (130, haut.getWidth())));
        haut.removeFromLeft (m::gap);
        aideEdition = haut; // une ligne d'aide pour editer la grille
    }
    area.removeFromTop (m::gap);

    auto bas = area.removeFromBottom (hauteurPage (page, processor.courbesVisibles.load()));
    area.removeFromBottom (m::gap);
    auto onglets = area.removeFromBottom (m::row);
    area.removeFromBottom (6);
    {
        const int wo = juce::jmin (130, onglets.getWidth() / 6);
        ongletJeu.setBounds (onglets.removeFromLeft (wo));
        onglets.removeFromLeft (4);
        if (ongletCourbes.isVisible()) // 0.5 : cache quand un Biocycles lie fait les courbes
        {
            ongletCourbes.setBounds (onglets.removeFromLeft (wo));
            onglets.removeFromLeft (4);
        }
        ongletMemoires.setBounds (onglets.removeFromLeft (wo));
    }
    visuel.setBounds (area);
    tiroirVie.setBounds (area.reduced (m::gap).withTrimmedTop (22));
    tiroirGrille.setBounds (area.reduced (m::gap).withTrimmedTop (22));

    if (page == 3)
    {
        auto z = bas.reduced (m::gap);
        z.removeFromTop (18);
        auto boutons = z.removeFromBottom (m::row);
        moinsCourbe.setBounds (boutons.removeFromRight (110));
        boutons.removeFromRight (6);
        plusCourbe.setBounds (boutons.removeFromRight (110));
        z.removeFromBottom (m::gap);
        for (int c = 0; c < (int) lignes.size(); ++c)
            lignes[(size_t) c]->setBounds (z.removeFromTop (40).reduced (0, 3));
        return;
    }

    if (page == 0)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() * 3 / 5).reduced (m::gap);
        bas.removeFromLeft (m::gap);
        auto droite = bas.reduced (m::gap);
        gauche.removeFromTop (18);
        droite.removeFromTop (18);

        // Idee : 4 menus en 2 rangees, puis les gestes
        auto r1 = gauche.removeFromTop (m::row);
        const int w = (r1.getWidth() - m::gap) / 2;
        role.setBounds (r1.removeFromLeft (w));
        r1.removeFromLeft (m::gap);
        jeu.setBounds (r1);
        gauche.removeFromTop (8);
        auto r2 = gauche.removeFromTop (m::row);
        moteur.setBounds (r2.removeFromLeft (w));
        r2.removeFromLeft (m::gap);
        style.setBounds (r2);
        gauche.removeFromTop (8);
        // 0.8 (Zomban : « trop fouillis ») : les reglages du role, puis une rangee « varier » (les des), puis les gestes
        // avec Quand (la quantification des changements) en tete
        gauche.removeFromTop (8);
        placerCellules (gauche.removeFromTop (2 * Cellule::hauteur + 6), visiblesRole, 4);
        auto gestes = gauche.removeFromBottom (m::row);
        gauche.removeFromBottom (8);
        auto r3 = gauche.removeFromBottom (m::row);
        varierZone = r3.removeFromLeft (64);
        const int wd = (r3.getWidth() - 4 * 4) / 5;
        for (auto& b : des)
        {
            b.setBounds (r3.removeFromLeft (wd));
            r3.removeFromLeft (4);
        }
        quantif.setBounds (gestes.removeFromLeft (juce::jmin (130, gestes.getWidth() / 6)));
        gestes.removeFromLeft (m::gap);
        const int wb = (gestes.getWidth() - 4 * 6) / 5;
        for (juce::TextButton* b : std::initializer_list<juce::TextButton*> { &regenerer, &muter, &revenir, &garder, &freeze })
        {
            b->setBounds (gestes.removeFromLeft (wb));
            gestes.removeFromLeft (6);
        }

        // Vie et energie : 3 potards + la source
        auto knobs = droite.removeFromTop (m::knobHeight);
        for (auto* k : { &vie, &octave, &energieFixe })
        {
            k->setBounds (knobs.removeFromLeft (m::knobWidth));
            knobs.removeFromLeft (m::gap);
        }
        droite.removeFromTop (8);
        auto rs = droite.removeFromTop (m::row);
        energieSource.setBounds (rs.removeFromLeft (juce::jmin (200, rs.getWidth() / 2 - 4)));
        rs.removeFromLeft (8);
        boutonVie.setBounds (rs.withWidth (juce::jmin (140, rs.getWidth())));
    }
    else if (page == 2)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() / 2).reduced (m::gap);
        bas.removeFromLeft (m::gap);
        auto droite = bas.reduced (m::gap);
        gauche.removeFromTop (18);
        droite.removeFromTop (18);
        auto r1 = gauche.removeFromTop (m::row);
        galaxie.setBounds (r1.removeFromLeft (160));
        r1.removeFromLeft (m::gap);
        effacer.setBounds (r1.removeFromRight (100));
        r1.removeFromRight (6);
        garderIci.setBounds (r1.removeFromRight (120));
        gauche.removeFromTop (m::gap);
        const int hc = juce::jmin (m::row + 8, (gauche.getHeight() - 6) / 2);
        for (int rangee = 0; rangee < 2; ++rangee)
        {
            auto r = gauche.removeFromTop (hc);
            const int wc = (r.getWidth() - 7 * 6) / 8;
            for (int c = 0; c < 8; ++c)
            {
                cases[(size_t) (rangee * 8 + c)].setBounds (r.removeFromLeft (wc));
                r.removeFromLeft (6);
            }
            gauche.removeFromTop (6);
        }
        // Patterns : sous le Program Change, a droite
        auto pat = droite.withTrimmedTop (m::row + 4 + m::knobHeight + m::gap + 18);
        zonePatterns = pat.withTrimmedTop (-18);
        const int hp = juce::jmin (m::row, (pat.getHeight() - 6) / 2);
        for (int rangee = 0; rangee < 2; ++rangee)
        {
            auto r = pat.removeFromTop (hp);
            const int wc = (r.getWidth() - 7 * 4) / 8;
            for (int c = 0; c < 8; ++c)
            {
                patternsB[(size_t) (rangee * 8 + c)].setBounds (r.removeFromLeft (wc));
                r.removeFromLeft (4);
            }
            pat.removeFromTop (4);
        }
        auto t = droite.removeFromTop (m::row);
        pc.setBounds (t.removeFromLeft (t.getWidth() * 3 / 5));
        sel.setBounds (t);
        droite.removeFromTop (4);
        auto knobs = droite.removeFromTop (m::knobHeight);
        const int wk = juce::jmin (m::knobWidth, (knobs.getWidth() - 4 * 6) / 5);
        for (auto* k : { &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        {
            k->setBounds (knobs.removeFromLeft (wk));
            knobs.removeFromLeft (6);
        }
    }
    else
    {
        auto z = bas.reduced (m::gap);
        z.removeFromTop (18);
        auto knobs = z.removeFromTop (m::knobHeight);
        for (auto* k : { &canal, &canalCmd, &bus, &freezeMesures })
        {
            k->setBounds (knobs.removeFromLeft (m::knobWidth));
            knobs.removeFromLeft (m::gap);
        }
        ecoute.setBounds (knobs.removeFromLeft (120).withSizeKeepingCentre (120, m::row));
    }
}
