#include "PluginEditor.h"
#include "moteur/Styles.h"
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
void VuePartie::tracerCourbe (juce::Point<float> p)
{
    constexpr int n = PluginProcessor::pointsPhrase;
    const int i = juce::jlimit (0, n - 1, (int) ((p.x - zoneCourbe.getX()) / juce::jmax (1.0f, zoneCourbe.getWidth()) * n));
    const float v = juce::jlimit (0.0f, 1.0f, 1.0f - (p.y - zoneCourbe.getY()) / juce::jmax (1.0f, zoneCourbe.getHeight()));
    const int a = dernierPointCourbe < 0 ? i : dernierPointCourbe;
    const float va = dernierPointCourbe < 0 ? v : processor.phraseMain[(size_t) a].load();
    const int pas = i >= a ? 1 : -1;
    for (int k = a; ; k += pas)
    {
        const float f = i == a ? 1.0f : (float) (k - a) / (float) (i - a);
        processor.phraseMain[(size_t) k] = va + (v - va) * f;
        if (k == i)
            break;
    }
    dernierPointCourbe = i;
    repaint();
}

void VuePartie::mouseMove (const juce::MouseEvent& e)
{
    if (zoneCourbe.contains (e.position))
    {
        bulle = fr ("La courbe de la phrase (CC envoyé avec les notes, réglé dans l'onglet Courbes). Elle naît des notes selon le rôle, "
                    "suit l'énergie et le drop. Crayon : la redessiner. Gomme ou double-clic : revenir à la courbe de la phrase.");
        setMouseCursor (outil == Outil::gomme || outil == Outil::crayon ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        return;
    }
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
        mesureSurvolee = (int) std::floor (tempsA (e.position.x) / 4.0);
        if (outil == Outil::gomme)
            setMouseCursor (juce::MouseCursor::CrosshairCursor);
        else if (n >= 0)
            setMouseCursor (e.mods.isAltDown() || outil == Outil::velocite ? juce::MouseCursor::UpDownResizeCursor
                                               : (bord ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor));
        else
            setMouseCursor (outil == Outil::crayon ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        static const char* aides[4] = {
            "Sélection : clic = choisir une note (Ctrl : en ajouter), glisser = déplacer les notes choisies, bord droit = longueur. Ctrl+A : tout.",
            "Crayon : clic = poser une note (à la vélocité du voyant VÉL) et tirer pour l'allonger ; sur une note : la déplacer, son bord droit = la longueur.",
            "Gomme : clic ou glisser sur les notes pour les effacer.",
            "Vélocité : glisser haut/bas sur une note pour sa vélocité (sur une note choisie : toutes les notes choisies ; Ctrl+A puis glisser = toutes)." };
        bulle = fr (aides[(int) outil])
                + fr (" Alt + glisser haut/bas sur une note : sa vélocité. Clic droit ou double-clic : effacer. Ctrl+C / Ctrl+V : copier / coller la mesure "
                      "sous la souris (aussi d'un Orbiter à un autre). Suppr : effacer les notes choisies. La partie éditée devient la phrase jouée et reste dans le projet.");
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

bool VuePartie::estChoisie (const gen::Note& n) const
{
    for (const auto& [d, h] : choix)
        if (std::abs (d - n.debut) < 1.0e-6 && h == n.hauteur)
            return true;
    return false;
}

void VuePartie::choisirSeulement (const gen::Note& n)
{
    choix.clear();
    choix.push_back ({ n.debut, n.hauteur });
}

int VuePartie::rangeeA (float py) const
{
    const float hl = zoneNotes.getHeight() / (float) juce::jmax (1, nbRangees);
    return juce::jlimit (0, nbRangees - 1, (int) std::floor ((zoneNotes.getBottom() - py) / juce::jmax (1.0f, hl)));
}

void VuePartie::mouseDrag (const juce::MouseEvent& e)
{
    if (traceCourbe)
    {
        tracerCourbe (e.position);
        return;
    }
    if (! enEdition || attente)
        return;
    constexpr double pas = 0.25; // la double croche
    const double t = tempsA (e.position.x);
    if (geste == Geste::gommer)
    {
        const int i = noteSous (e.position);
        if (i >= 0)
        {
            edition.erase (edition.begin() + i);
            repaint();
        }
        return;
    }
    if (geste == Geste::velocite)
    {
        const int delta = juce::roundToInt ((yDepart - e.position.y) * 0.8f);
        for (const auto& o : origines)
            if (o.i >= 0 && o.i < (int) edition.size())
                edition[(size_t) o.i].force = (uint8_t) juce::jlimit (1, 127, o.force + delta);
        if (noteTenue >= 0 && noteTenue < (int) edition.size())
        {
            velNouvelle = edition[(size_t) noteTenue].force;
            if (surVelocite)
                surVelocite();
        }
        repaint();
        return;
    }
    if (noteTenue < 0 || noteTenue >= (int) edition.size())
        return;
    if (geste == Geste::deplacer)
    {
        // toutes les notes choisies bougent ensemble : du meme temps (a la double croche) et des memes rangees
        const double dt = std::round ((t - tempsDepart) / pas) * pas;
        const int dr = rangeeA (e.position.y) - rangeeDepart;
        choix.clear();
        for (const auto& o : origines)
        {
            if (o.i < 0 || o.i >= (int) edition.size())
                continue;
            auto& n = edition[(size_t) o.i];
            const double longueur = o.fin - o.debut;
            n.debut = juce::jlimit (0.0, juce::jmax (0.0, cycleEdition - longueur), o.debut + dt);
            n.fin = n.debut + longueur;
            n.hauteur = (int16_t) noteDeRangee[(size_t) juce::jlimit (0, nbRangees - 1, o.rangee + dr)];
            choix.push_back ({ n.debut, n.hauteur });
        }
    }
    else if (geste == Geste::longueur)
    {
        auto& n = edition[(size_t) noteTenue];
        n.fin = juce::jlimit (n.debut + pas, cycleEdition, std::round (t / pas) * pas);
    }
    repaint();
}

void VuePartie::mouseUp (const juce::MouseEvent&)
{
    if (traceCourbe)
    {
        traceCourbe = false;
        dernierPointCourbe = -1;
        return;
    }
    if (enEdition && ! attente && geste != Geste::aucun)
    {
        // 0.16 : toucher une note avec l'outil Velocite sans la tirer ne valide rien (pas d'annulation vide)
        const bool velociteInchangee = geste == Geste::velocite
            && std::all_of (origines.begin(), origines.end(), [this] (const Origine& o) {
                   return o.i < 0 || o.i >= (int) edition.size() || (int) edition[(size_t) o.i].force == o.force; });
        if (velociteInchangee)
        {
            enEdition = false;
            geste = Geste::aucun;
            return;
        }
        if (geste == Geste::gommer && edition.size() == avantEdition.size())
        {
            enEdition = false; // rien d'efface
            geste = Geste::aucun;
            return;
        }
        validerEdition();
    }
}

void VuePartie::mouseDown (const juce::MouseEvent& e)
{
    if (zoneCourbe.contains (e.position))
    {
        if (outil == Outil::gomme || e.getNumberOfClicks() >= 2 || e.mods.isPopupMenu())
            processor.effacerPhraseMain();
        else
        {
            if (! processor.phraseDessinee.load()) // on part de la courbe de la phrase
                for (int k = 0; k < PluginProcessor::pointsPhrase; ++k)
                    processor.phraseMain[(size_t) k] = formeVue[(size_t) k];
            processor.phraseDessinee = true;
            traceCourbe = true;
            dernierPointCourbe = -1;
            tracerCourbe (e.position);
        }
        repaint();
        return;
    }
    if (zoneNotes.contains (e.position) && ! zoneBande.contains (e.position))
    {
        if (attente)
            return; // la partie d'avant n'est pas encore revenue
        commencerEdition();
        const int i = noteSous (e.position);
        origines.clear();
        tempsDepart = tempsA (e.position.x);
        yDepart = e.position.y;
        rangeeDepart = rangeeA (e.position.y);
        auto origine = [this] (int k) {
            const auto& n = edition[(size_t) k];
            origines.push_back ({ k, n.debut, n.fin, rangeeDe[(size_t) juce::jlimit (basDessin, hautDessin, (int) n.hauteur)], (int) n.force });
        };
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
        if (outil == Outil::gomme)
        {
            geste = Geste::gommer;
            if (i >= 0)
                edition.erase (edition.begin() + i);
            repaint();
            return;
        }
        if (i >= 0 && (e.mods.isAltDown() || outil == Outil::velocite))
        {
            velNouvelle = edition[(size_t) i].force; // 0.16 : le voyant reprend la note touchee
            if (surVelocite)
                surVelocite();
            // la force : celle de la note, ou de toutes les notes choisies si elle en fait partie
            geste = Geste::velocite;
            noteTenue = i;
            if (estChoisie (edition[(size_t) i]))
            {
                for (int k = 0; k < (int) edition.size(); ++k)
                    if (estChoisie (edition[(size_t) k]))
                        origine (k);
            }
            else
                origine (i);
            return;
        }
        if (outil == Outil::velocite)
        {
            enEdition = false; // Velocite : un clic dans le vide ne fait rien
            return;
        }
        if (i >= 0)
        {
            noteTenue = i;
            velNouvelle = edition[(size_t) i].force;
            if (surVelocite)
                surVelocite();
            const auto r = rectNote (edition[(size_t) i]);
            const bool bord = e.position.x > r.getRight() - juce::jmin (8.0f, r.getWidth() * 0.4f);
            if (outil == Outil::selection && e.mods.isCommandDown())
            {
                // Ctrl : ajouter ou retirer la note du choix, sans la bouger
                const auto& n = edition[(size_t) i];
                if (estChoisie (n))
                    choix.erase (std::remove_if (choix.begin(), choix.end(), [&] (const auto& x) { return std::abs (x.first - n.debut) < 1.0e-6 && x.second == n.hauteur; }), choix.end());
                else
                    choix.push_back ({ n.debut, n.hauteur });
                enEdition = false;
                repaint();
                return;
            }
            if (! estChoisie (edition[(size_t) i]))
                choisirSeulement (edition[(size_t) i]);
            geste = bord ? Geste::longueur : Geste::deplacer;
            for (int k = 0; k < (int) edition.size(); ++k)
                if (k == i || (geste == Geste::deplacer && estChoisie (edition[(size_t) k])))
                    origine (k);
            decalage = tempsDepart - edition[(size_t) i].debut;
        }
        else if (outil == Outil::crayon)
        {
            // une note neuve : une croche a la double croche la plus proche, a la hauteur de la rangee ; on tire pour l'allonger
            constexpr double pas = 0.25;
            gen::Note n;
            n.debut = juce::jlimit (0.0, cycleEdition - pas, std::floor (tempsA (e.position.x) / pas) * pas);
            n.fin = juce::jmin (cycleEdition, n.debut + 0.5);
            n.hauteur = (int16_t) hauteurA (e.position.y);
            n.force = (uint8_t) juce::jlimit (1, 127, velNouvelle);
            edition.push_back (n);
            noteTenue = (int) edition.size() - 1;
            choisirSeulement (n);
            geste = Geste::longueur;
        }
        else
        {
            choix.clear(); // Selection : clic dans le vide = plus rien de choisi
            enEdition = false;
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

// 0.10 : copier / coller une mesure par le presse-papiers (texte), donc aussi d'un Orbiter a un autre
static const char* enteteMesure = "DROZ-ORBITER-MESURE 1";

void VuePartie::copierMesure (int mesure)
{
    processor.lireVue (*vue);
    const auto& t = vue->table;
    if (mesure < 0 || (double) mesure * 4.0 >= t.cycle)
        return;
    const double d0 = mesure * 4.0, d1 = d0 + 4.0;
    juce::String texte (enteteMesure);
    for (int k = 0; k < t.nb; ++k)
    {
        const auto& n = t.notes[(size_t) k];
        if (n.hauteur < 0 || n.debut < d0 || n.debut >= d1)
            continue;
        texte << "\n" << juce::String (n.debut - d0, 4) << " " << juce::String (juce::jmin (n.fin, d0 + 8.0) - d0, 4) << " " << (int) n.hauteur << " " << (int) n.force;
    }
    juce::SystemClipboard::copyTextToClipboard (texte);
}

void VuePartie::collerMesure (int mesure)
{
    const auto texte = juce::SystemClipboard::getTextFromClipboard();
    auto lignes = juce::StringArray::fromLines (texte);
    if (lignes.isEmpty() || lignes[0].trim() != enteteMesure || attente)
        return;
    commencerEdition();
    if (mesure < 0 || (double) mesure * 4.0 >= cycleEdition)
    {
        enEdition = false;
        return;
    }
    const double d0 = mesure * 4.0, d1 = d0 + 4.0;
    edition.erase (std::remove_if (edition.begin(), edition.end(), [&] (const gen::Note& n) { return n.hauteur >= 0 && n.debut >= d0 && n.debut < d1; }),
                   edition.end());
    choix.clear();
    for (int k = 1; k < lignes.size(); ++k)
    {
        auto mots = juce::StringArray::fromTokens (lignes[k], " ", {});
        if (mots.size() < 4)
            continue;
        gen::Note n;
        n.debut = d0 + juce::jlimit (0.0, 3.99, mots[0].getDoubleValue());
        n.fin = juce::jlimit (n.debut + 0.0625, cycleEdition, d0 + mots[1].getDoubleValue());
        n.hauteur = (int16_t) juce::jlimit (0, 127, mots[2].getIntValue());
        n.force = (uint8_t) juce::jlimit (1, 127, mots[3].getIntValue());
        edition.push_back (n);
        choix.push_back ({ n.debut, n.hauteur });
    }
    validerEdition();
}

void VuePartie::effacerChoix()
{
    if (choix.empty() || attente)
        return;
    commencerEdition();
    const auto avant = edition.size();
    edition.erase (std::remove_if (edition.begin(), edition.end(), [this] (const gen::Note& n) { return estChoisie (n); }), edition.end());
    choix.clear();
    if (edition.size() == avant)
    {
        enEdition = false;
        return;
    }
    validerEdition();
}

bool VuePartie::transposer (int pas, int octaves)
{
    if (attente)
        return false;
    const bool toutes = choix.empty();
    commencerEdition();
    const auto& h = harmonieEdition;
    const bool gamme = processor.pianoGamme.load() && h.masque != 0;
    // d'abord les nouvelles hauteurs ; si une seule sortait du clavier, rien ne bouge (l'accord ne se tasse pas)
    std::vector<int> cibles (edition.size(), -1);
    bool bouge = false;
    for (size_t i = 0; i < edition.size(); ++i)
    {
        const auto& n = edition[i];
        if (n.hauteur < 0 || (! toutes && ! estChoisie (n)))
            continue;
        int x = n.hauteur + 12 * octaves;
        const int sens = pas > 0 ? 1 : -1;
        for (int k = 0; k < std::abs (pas); ++k)
        {
            do
                x += sens;
            while (gamme && x > 0 && x < 127 && ! h.dansGamme (((x % 12) + 12) % 12));
        }
        if (x < 0 || x > 127)
        {
            enEdition = false;
            return true;
        }
        cibles[i] = x;
        bouge = bouge || x != (int) n.hauteur;
    }
    if (! bouge)
    {
        enEdition = false;
        return true;
    }
    std::vector<std::pair<double, int>> nouveaux;
    for (size_t i = 0; i < edition.size(); ++i)
        if (cibles[i] >= 0)
        {
            edition[i].hauteur = (int16_t) cibles[i];
            if (! toutes)
                nouveaux.push_back ({ edition[i].debut, cibles[i] });
        }
    choix = nouveaux;
    validerEdition();
    return true;
}

void VuePartie::toutChoisir()
{
    processor.lireVue (*vue);
    choix.clear();
    for (int k = 0; k < vue->table.nb; ++k)
        if (vue->table.notes[(size_t) k].hauteur >= 0)
            choix.push_back ({ vue->table.notes[(size_t) k].debut, vue->table.notes[(size_t) k].hauteur });
    repaint();
}

bool VuePartie::touche (const juce::KeyPress& k)
{
    // Les raccourcis communs (droz::ui::lireTouche) : 1 2 3 (ou V B E) selection, crayon, gomme, 4 Velocite ; Ctrl+C / V ;
    // Suppr. En plus : Ctrl+A choisit toutes les notes.
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() && ! mods.isShiftDown() && juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) k.getKeyCode()) == 'a')
    {
        toutChoisir();
        return true;
    }
    // 25/12 (Zomban) : fleche haut / bas = un pas (de la gamme ou un demi-ton) ; Maj + fleche = une octave
    if (! mods.isCommandDown() && (k.isKeyCode (juce::KeyPress::upKey) || k.isKeyCode (juce::KeyPress::downKey)))
    {
        if (choix.empty())
            return false;
        const int sens = k.isKeyCode (juce::KeyPress::upKey) ? 1 : -1;
        transposer (mods.isShiftDown() ? 0 : sens, mods.isShiftDown() ? sens : 0);
        return true; // meme pendant une recomposition : la fleche ne repart pas vers l'hote
    }
    int n = 0;
    switch (droz::ui::lireTouche (k, n))
    {
        case droz::ui::Raccourci::copier: copierMesure (juce::jmax (0, mesureSurvolee)); return true;
        case droz::ui::Raccourci::coller: collerMesure (juce::jmax (0, mesureSurvolee)); return true;
        case droz::ui::Raccourci::effacer: effacerChoix(); return true;
        case droz::ui::Raccourci::outil:
            if (n > 3)
                return false;
            outil = n == 0 ? Outil::selection : (n == 1 ? Outil::crayon : (n == 2 ? Outil::gomme : Outil::velocite));
            if (surOutil)
                surOutil();
            return true;
        default: return false;
    }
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
    auto bandeCourbe = z.removeFromBottom (z.getHeight() > 240.0f ? 44.0f : 28.0f); // 0.12 : la courbe de phrase
    z.removeFromBottom (4.0f);
    const auto etiquetteCourbe = bandeCourbe.removeFromLeft (46.0f);
    bandeCourbe.removeFromLeft (2.0f);
    zoneCourbe = bandeCourbe;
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
        const auto teinte = sonne ? c::accent : c::text;
        const juce::Rectangle<float> r (x0, y (n.hauteur) + 1.0f, x1 - x0 - 1.0f, juce::jmax (2.0f, hl - 2.0f));
        // 0.16 (Zomban 24/12 : « vélocité affichage comme dans DS ») : la case de la note en fond, la vélocité en
        // hauteur de barre, posee en bas de la case
        const bool horsGamme = gamme && ! h.dansGamme (((n.hauteur % 12) + 12) % 12);
        const float part = juce::jlimit (0.12f, 1.0f, (float) processor.forceSortie (n.force) / 127.0f);
        g.setColour ((sonne ? c::accent : c::text).withAlpha (0.16f));
        g.fillRoundedRectangle (r, 1.5f);
        g.setColour (teinte.withAlpha (1.0f));
        if (horsGamme)
            g.drawRoundedRectangle (r, 1.5f, 1.0f);
        else
            g.fillRoundedRectangle (r.withTop (r.getBottom() - juce::jmax (2.0f, r.getHeight() * part)), 1.5f);
        if (! choix.empty() && estChoisie (n)) // 0.10 : les notes choisies (outil Selection)
        {
            g.setColour (c::accent);
            g.drawRoundedRectangle (r.expanded (1.0f), 2.0f, 1.5f);
        }
    }

    // 0.12 : la courbe de phrase (sa forme, sans l'énergie ni le drop), ou celle redessinee au crayon
    {
        constexpr int np = PluginProcessor::pointsPhrase;
        const int ccP = (int) processor.apvts.getRawParameterValue ("phrase_cc")->load();
        const bool dessinee = processor.phraseDessinee.load();
        constexpr int nl = 256; // le trait : plus fin que les 64 points pour montrer chaque attaque
        std::array<float, nl> ligne {};
        if (! dessinee)
        {
            const int role = (int) processor.apvts.getRawParameterValue ("role")->load();
            const int nbEv = PluginProcessor::evenementsPhrase (t, role, evVue->data(), gen::maxNotes);
            const auto r = PluginProcessor::reglagesPhrase (role);
            droz::phrase::Contexte cx;
            cx.periode = cycle;
            for (int k = 0; k < np; ++k)
            {
                cx.position = cycle * (k + 0.5) / np;
                formeVue[(size_t) k] = droz::phrase::forme (r, cx, evVue->data(), nbEv);
            }
            for (int k = 0; k < nl; ++k)
            {
                cx.position = cycle * (k + 0.5) / nl;
                ligne[(size_t) k] = droz::phrase::forme (r, cx, evVue->data(), nbEv);
            }
        }
        g.setColour (c::background);
        g.fillRoundedRectangle (zoneCourbe, 2.0f);
        g.setColour (c::line);
        g.drawRoundedRectangle (zoneCourbe.reduced (0.5f), 2.0f, 1.0f);
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (8.5f));
        g.drawFittedText (ccP > 0 ? "CC " + juce::String (ccP) : juce::String ("CC OFF"), etiquetteCourbe.toNearestInt(), juce::Justification::centred, 2);
        const auto zc = zoneCourbe.reduced (1.0f, 3.0f);
        g.setColour (c::dim.withAlpha (0.7f));
        g.setFont (droz::ui::body (10.0f));
        g.drawText (dessinee ? fr ("redessinée · gomme : revenir à la phrase") : fr ("courbe de la phrase · crayon : la redessiner"),
                    zc.reduced (6.0f, 0.0f), juce::Justification::bottomRight, false);
        juce::Path p;
        const int nPts = dessinee ? np : nl;
        for (int k = 0; k < nPts; ++k)
        {
            const float val = dessinee ? processor.phraseMain[(size_t) k].load() : ligne[(size_t) k];
            const juce::Point<float> pt (zc.getX() + zc.getWidth() * (k + 0.5f) / (float) nPts, zc.getBottom() - zc.getHeight() * juce::jlimit (0.0f, 1.0f, val));
            if (k == 0)
                p.startNewSubPath (pt);
            else
                p.lineTo (pt);
        }
        g.setColour ((dessinee ? c::accent : c::text).withAlpha (ccP > 0 ? 0.9f : 0.3f));
        g.strokePath (p, juce::PathStrokeType (1.5f));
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
        // une couleur par sens (docs/HABILLAGE.md) : la Vie et l'evolution en ambre, les hauteurs en vert d'eau,
        // les ornements et variations en cyan, le reste en orange
        namespace co = droz::ui::colours;
        droz::ui::colorerCurseur (*curseur, id.startsWith ("vie") || id.contains ("evolution") ? co::evolution
                                            : (id == "octave" || id.contains ("registre") || id.contains ("hauteur") ? co::hauteur
                                            : (id.startsWith ("mel_") || id.contains ("variation") ? co::variation : co::accent)));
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
        if (e.section.isNotEmpty() && ! e.zoneSection.isEmpty())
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
    // 0.10 : un reglage cache (selon le role) ne laisse pas de trou ; son titre de groupe passe au suivant
    auto r = getLocalBounds().reduced (droz::ui::metrics::gap);
    r.removeFromTop (14 + 8);
    const int cols = juce::jmax (1, colonnes);
    const int w = (r.getWidth() - (cols - 1) * droz::ui::metrics::gap) / cols;
    int c = 0, y = r.getY();
    bool ligneResume = false;
    Element* titreEnAttente = nullptr;
    for (auto& e : elements)
    {
        e.zoneSection = {};
        if (! e.c->isVisible())
        {
            if (e.section.isNotEmpty())
                titreEnAttente = &e;
            continue;
        }
        Element* titre = e.section.isNotEmpty() ? &e : titreEnAttente;
        titreEnAttente = nullptr;
        if (titre != nullptr)
        {
            if (c > 0)
                y += Cellule::hauteur + (ligneResume ? 16 : 0) + 6;
            c = 0;
            ligneResume = false;
            titre->zoneSection = { r.getX(), y, r.getWidth(), 20 };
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
    repaint();
}

void LigneCourbe::rafraichir()
{
    const auto n = "c" + juce::String (index + 1) + "_";
    if (auto* pf = processor.apvts.getParameter (n + "forme"))
        forme.setSelectedId (juce::roundToInt (dynamic_cast<juce::RangedAudioParameter*> (pf)->convertFrom0to1 (pf->getValue())), juce::dontSendNotification);
    if (! nom.hasKeyboardFocus (true))
        nom.setText (processor.apvts.state.getProperty (juce::Identifier (n + "nom"), {}).toString(), false);
    repaint();
}

//==============================================================================
void LigneCourbe::Apercu::draw (juce::Graphics& g, juce::Rectangle<float> zone, double)
{
    const auto n = "c" + juce::String (index + 1) + "_";
    const int f = (int) processor.apvts.getRawParameterValue (n + "famille")->load();
    const int m = juce::jlimit (1, 8, (int) processor.apvts.getRawParameterValue (n + "forme")->load());
    const int reprises = processor.courbesReprises.load(); // 0.22 : la courbe peut venir de Biocycles
    if (f * 16 + m != cle || reprises != reprisesVues)
    {
        processor.courbeAffichee (index, courbe);
        cle = f * 16 + m;
        reprisesVues = reprises;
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
    muette.setButtonText ("M");
    muette.setClickingTogglesState (true);
    muette.setTooltip (juce::String::fromUTF8 ("Muter la courbe ") + juce::String (index + 1) + juce::String::fromUTF8 (" (allumé : elle ne sort plus). Encore un clic : elle reprend."));
    aMuette = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, n + "muette", muette);
    muette.onStateChange = [this] { repaint(); };
    addAndMakeVisible (muette);
    // 0.20 (Zomban : « les noms des parametres mappes dans les courbes ») : le VST ne voit pas le mapping de l'hote,
    // on tape le nom ; il est garde dans l'etat (propriete cN_nom)
    const auto cleNom = juce::Identifier (n + "nom");
    nom.setTextToShowWhenEmpty (juce::String::fromUTF8 ("vers…"), droz::ui::colours::dim);
    nom.setTooltip (juce::String::fromUTF8 ("Le paramètre que ce CC pilote (cutoff, résonance…), tapé à la main : le plugin ne voit pas le mapping de Bitwig. Gardé dans le projet."));
    nom.setFont (droz::ui::body (13.0f));
    nom.setText (processor.apvts.state.getProperty (cleNom, {}).toString(), false);
    nom.onTextChange = [this, cleNom] { processor.apvts.state.setProperty (cleNom, nom.getText().substring (0, 40), nullptr); };
    addAndMakeVisible (nom);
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

void LigneCourbe::paint (juce::Graphics&) {}

void LigneCourbe::paintOverChildren (juce::Graphics& g)
{
    if (muette.getToggleState())
    {
        // muette : la ligne s'efface (par-dessus ses controles)
        g.setColour (droz::ui::colours::panel.withAlpha (0.6f));
        g.fillRect (getLocalBounds().withTrimmedLeft (34));
    }
}

void LigneCourbe::resized()
{
    auto r = getLocalBounds();
    const int h = droz::ui::metrics::row;
    muette.setBounds (r.removeFromLeft (28).withSizeKeepingCentre (26, juce::jmin (h, 22)));
    r.removeFromLeft (6);
    if (getHeight() >= 2 * h + 8) // 0.16 : fenetre etroite (a droite), sur deux lignes
    {
        auto l1 = r.removeFromTop (getHeight() / 2).withSizeKeepingCentre (r.getWidth(), h);
        auto l2 = r.withSizeKeepingCentre (r.getWidth(), h);
        const int w = l1.getWidth();
        apercu.setBounds (l1.removeFromLeft (w * 24 / 100));
        l1.removeFromLeft (6);
        famille.setBounds (l1.removeFromLeft (w * 26 / 100));
        l1.removeFromLeft (6);
        forme.setBounds (l1.removeFromLeft (w * 20 / 100));
        l1.removeFromLeft (6);
        nom.setBounds (l1);
        mesures.setBounds (l2.removeFromLeft (w * 22 / 100));
        l2.removeFromLeft (6);
        cc.setBounds (l2.removeFromLeft (w * 26 / 100));
        l2.removeFromLeft (6);
        base.setBounds (l2.removeFromLeft (l2.getWidth() / 2));
        l2.removeFromLeft (6);
        dose.setBounds (l2);
        return;
    }
    apercu.setBounds (r.removeFromLeft (juce::jmin (150, r.getWidth() / 6)));
    r.removeFromLeft (8);
    auto ligne = r.withSizeKeepingCentre (r.getWidth(), h);
    const int w = ligne.getWidth();
    famille.setBounds (ligne.removeFromLeft (w * 18 / 100));
    ligne.removeFromLeft (6);
    forme.setBounds (ligne.removeFromLeft (w * 12 / 100));
    ligne.removeFromLeft (6);
    mesures.setBounds (ligne.removeFromLeft (w * 13 / 100));
    ligne.removeFromLeft (6);
    cc.setBounds (ligne.removeFromLeft (w * 13 / 100));
    ligne.removeFromLeft (6);
    nom.setBounds (ligne.removeFromLeft (w * 13 / 100));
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

    for (auto* o : { &ongletJeu, &ongletCourbes, &ongletMemoires, &ongletSortie, &ongletInteractions })
    {
        o->setClickingTogglesState (false);
        addAndMakeVisible (*o);
    }
    // 21/12 : la page Sortie (reglages du VST) passe dans le menu de l'engrenage, avec la taille de la fenetre
    ongletSortie.setVisible (false);
    reglagesB.setTooltip (fr ("Réglages : taille de la fenêtre (on peut aussi tirer le coin), Sortie et réglages du VST (canaux MIDI, bus suivi, freeze, écoute)."));
    reglagesB.onClick = [this] { menuReglages(); };
    addAndMakeVisible (reglagesB);
    aideB.setTooltip (fr ("Aide : les touches et les notes MIDI de commande (touche ?)."));
    aideB.onClick = [this] { montrerAide(); };
    addAndMakeVisible (aideB);
    for (auto* i : { &infoBas, &infoDroite })
        addChildComponent (*i);
    ongletJeu.setTooltip (fr ("Le jeu : rôle, idée, vie, énergie, gestes."));
    ongletSortie.setTooltip (fr ("La sortie : canaux MIDI, bus suivi, freeze, écoute."));
    ongletMemoires.setTooltip (fr ("Les mémoires : 16 cases par Galaxie, rappelées par Cosmogony ou au clic, avec leur Program Change."));
    ongletJeu.onClick = [this] { montrerPage (0); };
    ongletInteractions.setTooltip (fr ("Interactions : ce que la partie fait face au kick, à la snare, aux hats, à la clave et à deux autres Orbiter (Ignore, Suit, Évite, et la dose)."));
    ongletInteractions.onClick = [this] { montrerPage (4); };
    ongletCourbes.setTooltip (fr ("Les courbes CC : 4 macros, jusqu'à 8, avec les formes de Biocycles."));
    ongletCourbes.onClick = [this] { montrerPage (3); };
    addChildComponent (boutonBiocycles);
    boutonBiocycles.setClickingTogglesState (false);
    boutonBiocycles.setToggleState (true, juce::dontSendNotification);
    boutonBiocycles.setTooltip (fr ("Un Biocycles est posé sur la même piste : il fait les courbes, il suit l'énergie, la grille "
                                    "et les drops d'Orbiter. Les deux ont les mêmes courbes (le second ouvert reprend celles du premier, puis un changement d'un côté passe de l'autre) ; c'est Biocycles qui envoie leurs CC. "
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
    moinsCourbe.onClick = [this] { processor.courbesVisibles = juce::jmax (1, processor.courbesVisibles.load() - 1); montrerPage (3); };
    muterCourbes.setClickingTogglesState (true);
    muterCourbes.setTooltip (fr ("Muter : coupe toutes les courbes d'un coup, la courbe de phrase comprise. Encore un clic : elles reprennent."));
    aMuterCourbes = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "courbes_muettes", muterCourbes);
    addChildComponent (muterCourbes);
    muterPhrase.setButtonText ("M");
    muterPhrase.setClickingTogglesState (true);
    muterPhrase.setTooltip (fr ("Muter la courbe de phrase seule (allumé : elle ne sort plus). Encore un clic : elle reprend."));
    aMuterPhrase = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "phrase_muette", muterPhrase);
    addChildComponent (muterPhrase);
    addChildComponent (plusCourbe);
    addChildComponent (moinsCourbe);

    static const char* nomsDes[5] = { "Rythme", "Hauteurs", "Timbre", "Vie", "Tout" };
    for (int d = 0; d < 5; ++d)
    {
        auto& b = des[(size_t) d];
        b.setButtonText (fr (nomsDes[d]));
        b.setTooltip (fr ("Dé : clic = petite dose (on bouge autour), Maj-clic = grande dose (on tire dans toute la plage). Notes 55 (rythme), 56 (hauteurs), 57 (timbre), 67 (vie), 68 (tout). Avant annule les hauteurs."));
        b.onClick = [this, d]
        {
            const bool grand = juce::ModifierKeys::getCurrentModifiers().isShiftDown() || d == 4;
            processor.lancerDe ((PluginProcessor::Groupe) d, grand);
        };
        addAndMakeVisible (b);
    }
    ongletMemoires.onClick = [this] { montrerPage (2); };

    // 0.10 : la facade de la maquette
    for (juce::Component* c : std::initializer_list<juce::Component*> { &tuiles, &galerie, &avant })
        addAndMakeVisible (*c);
    addChildComponent (choixIdees);
    galerie.surIdees = [this] (int j) { choixIdees.ouvrir (j); };
    choixIdees.surMessage = [this] (const juce::String& t) { direBiblio (t); };
    varier.setTooltip (fr ("Varier : tire au hasard ce que vise le menu à côté. Tout : une grande variation. Rythme, Hauteurs, Timbre, Vie : "
                           "une petite dose (Maj-clic : grande). Nouvelle idée : une idée neuve (note 52). La bande « Avant » garde les idées d'avant."));
    cibleVarier.addItemList ({ "Tout", "Rythme", "Hauteurs", "Timbre", "Vie", fr ("Nouvelle idée") }, 1);
    cibleVarier.setSelectedId (1, juce::dontSendNotification);
    cibleVarier.setTooltip (fr ("Ce que Varier change."));
    varier.onClick = [this]
    {
        const int c = cibleVarier.getSelectedId() - 1;
        if (c == 5)
            processor.demander (PluginProcessor::Geste::regenerer);
        else if (c == 0)
            processor.lancerDe (PluginProcessor::Groupe::tout, true);
        else
            processor.lancerDe ((PluginProcessor::Groupe) (c - 1), juce::ModifierKeys::getCurrentModifiers().isShiftDown());
    };
    addAndMakeVisible (varier);
    addAndMakeVisible (cibleVarier);
    {
        static const char* aides[4] = { "Sélection (touche 1 ou V) : choisir des notes (Ctrl : en ajouter), les déplacer ensemble, Alt + glisser = leur vélocité, Suppr = les effacer.",
                                        "Crayon (touche 2 ou B) : clic = poser une note (à la vélocité du voyant VÉL) et tirer pour l'allonger.",
                                        "Gomme (touche 3 ou E) : clic ou glisser sur les notes pour les effacer.",
                                        "Vélocité (touche 4) : glisser haut/bas sur une note pour sa vélocité ; sur une note choisie, toutes les notes choisies bougent (Ctrl+A : toutes)." };
        for (int k = 0; k < 4; ++k)
        {
            auto& b = outils[(size_t) k];
            using I = droz::ui::BoutonIcone::Icone;
            static const I icones[4] = { I::selection, I::crayon, I::gomme, I::velocite };
            b.icone = icones[k];
            b.touche = juce::String (k + 1);
            b.setClickingTogglesState (false);
            b.setTooltip (fr (aides[k]) + fr (" Ctrl+C / Ctrl+V : copier / coller la mesure sous la souris, aussi d'un Orbiter à un autre."));
            b.onClick = [this, k] { visuel.outil = (VuePartie::Outil) k; majOutils(); };
            addAndMakeVisible (b);
        }
        visuel.surOutil = [this] { majOutils(); };
        voyantVel.lire = [this] { return visuel.velNouvelle; };
        voyantVel.regler = [this] (int v) { visuel.velNouvelle = v; };
        visuel.surVelocite = [this] { voyantVel.repaint(); };
        voyantVel.setTooltip (fr ("VÉL : la vélocité des notes posées au crayon. Glisser haut/bas ou molette (Maj : fin). Il reprend la vélocité de la note qu'on touche. Double-clic : 100."));
        addAndMakeVisible (voyantVel);
        // 25/12 (Zomban) : une octave plus bas / plus haut en un clic (les notes choisies, toutes si aucune)
        for (int k = 0; k < 2; ++k)
        {
            auto& b = octaveB[(size_t) k];
            b.setButtonText (k == 0 ? fr ("Oct−") : "Oct+");
            b.setTooltip (fr (k == 0 ? "Une octave plus bas : les notes choisies, toutes si aucune. Flèches haut / bas : un pas (de la gamme en mode Gamme, un demi-ton en chromatique) ; Maj + flèche : une octave."
                                     : "Une octave plus haut : les notes choisies, toutes si aucune. Flèches haut / bas : un pas (de la gamme en mode Gamme, un demi-ton en chromatique) ; Maj + flèche : une octave."));
            b.onClick = [this, k] { visuel.transposer (0, k == 0 ? -1 : 1); };
            addAndMakeVisible (b);
        }
        // 0.21 (Zomban : « ajouter et supprimer des mesures directement ») : la grille autonome, une mesure de moins / de plus
        for (int k = 0; k < 2; ++k)
        {
            auto& b = mesuresB[(size_t) k];
            b.setButtonText (k == 0 ? fr ("Mes−") : "Mes+");
            b.setTooltip (fr (k == 0 ? "Une mesure de moins. Grille autonome : à la grille d'accords (la dernière part). En « Suit Cosmogony » : à la phrase d'Orbiter seulement, la grille de Cosmogony ne bouge pas (la phrase revient alors sur d'autres accords)."
                                     : "Une mesure de plus (16 au plus). Grille autonome : à la grille d'accords. En « Suit Cosmogony » : à la phrase d'Orbiter seulement, la grille de Cosmogony ne bouge pas (32 mesures au plus avant que phrase et grille retombent ensemble)."));
            b.onClick = [this, k] {
                const bool autonome = processor.apvts.getRawParameterValue ("grille_source")->load() > 0.5f;
                if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (autonome ? "grille_mesures" : "phrase_mesures")))
                {
                    int v = juce::roundToInt (p->convertFrom0to1 (p->getValue()));
                    if (autonome)
                        v = juce::jlimit (1, 16, v + (k == 0 ? -1 : 1));
                    else
                    {
                        // 0.22 : la phrase part de la longueur de la grille ; revenue a elle, elle la suit de nouveau (0)
                        const int grille = processor.grilleMesuresVue.load();
                        const int depuis = processor.phraseMesuresJouee.load() > 0 ? processor.phraseMesuresJouee.load() : (v > 0 ? v : grille);
                        v = juce::jlimit (1, 16, depuis + (k == 0 ? -1 : 1));
                        if (v == grille)
                            v = 0;
                    }
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->convertTo0to1 ((float) v));
                    p->endChangeGesture();
                }
            };
            addAndMakeVisible (b);
        }
        // 0.16 : les actions de la grille, dessinees comme dans Biocycles
        static const char* aidesActions[4] = { "Annuler (Ctrl+Z) : la dernière édition ou le dernier réglage.",
                                               "Rétablir (Ctrl+Y).",
                                               "Copier la mesure survolée en dernier (Ctrl+C sous la souris), aussi vers un autre Orbiter.",
                                               "Coller sur la mesure survolée en dernier (Ctrl+V sous la souris)." };
        for (int k = 0; k < 4; ++k)
        {
            auto& b = actionsGrille[(size_t) k];
            using I = droz::ui::BoutonIcone::Icone;
            static const I icones[4] = { I::annuler, I::retablir, I::copier, I::coller };
            b.icone = icones[k];
            b.setTooltip (fr (aidesActions[k]));
            addAndMakeVisible (b);
        }
        actionsGrille[0].onClick = [this] { annuler(); };
        actionsGrille[1].onClick = [this] { refaire(); };
        actionsGrille[2].onClick = [this] { visuel.copierMesure (visuel.derniereMesure()); };
        actionsGrille[3].onClick = [this] { visuel.collerMesure (visuel.derniereMesure()); };
    }
    boutonAvance.setTooltip (fr ("Avancé : moteur, style, source de l'énergie et réglages du rôle."));
    // les pads communs : nom et valeur sur chaque axe, double-clic = valeurs d'usine
    padEnergieVie.setAxes (processor.apvts.getParameter ("energie_fixe"), fr ("Énergie"), processor.apvts.getParameter ("vie"), "Vie");
    padEnergieVie.couleur = droz::ui::colours::evolution;
    padRegistreClave.setAxes (processor.apvts.getParameter ("octave"), "Registre", processor.apvts.getParameter ("clave"), "Clave");
    padRegistreClave.couleur = droz::ui::colours::hauteur;
    addAndMakeVisible (padEnergieVie);
    addAndMakeVisible (padRegistreClave);
    padEnergieVie.setTooltip (fr ("Pad XY. Gauche-droite : l'énergie (utilisée quand la source est Fixe ou sans Cosmogony). Bas-haut : la Vie, combien la partie bouge d'un tour à l'autre. Double-clic : valeurs d'usine."));
    padRegistreClave.setTooltip (fr ("Pad XY. Gauche-droite : le registre, en octaves entières. Bas-haut : combien la partie suit la clave du morceau. Double-clic : valeurs d'usine."));
    boutonAvance.onClick = [this] { ouvrirTiroir (tiroir == 3 ? 0 : 3); };
    addAndMakeVisible (boutonAvance);
    addAndMakeVisible (claveK);
    aClave = std::make_unique<Slider> (s, "clave", claveK.slider);

    // Interactions (onglet) : une ligne par source
    {
        const auto ligne = [&] (const char* nom, const char* origine, const char* rel, const char* dose, int orb, const char* aide) {
            interactions.push_back (std::make_unique<LigneInteraction> (processor, fr (nom), fr (origine), rel, dose, orb, fr (aide)));
            addChildComponent (*interactions.back());
        };
        ligne ("Kick", "Drum Sequencer", "kick", "kick_dose", -1, "Les frappes de kick (note 36) du Drum Sequencer.");
        ligne ("Snare", "Drum Sequencer", "snare", "snare_dose", -1, "Les frappes de snare (note 38) du Drum Sequencer.");
        ligne ("Hats", "Drum Sequencer", "hats", "hats_dose", -1, "Les frappes de hats (note 42) du Drum Sequencer, dès sa version qui les publie.");
        ligne ("Clave", "Drum Sequencer / Cosmogony", "clave_rel", "clave", -1, "Les accents de la clave du morceau. Le potard Clave de la page Jeu est la même dose.");
        ligne ("Orbiter A", "", "orb1", "orb1_dose", 0, "Les notes d'un autre Orbiter, choisi par sa piste.");
        ligne ("Orbiter B", "", "orb2", "orb2_dose", 1, "Les notes d'un autre Orbiter, choisi par sa piste.");
    }
    interactionsUsine.setTooltip (fr ("Remet les relations et les doses des interactions à leurs valeurs d'usine."));
    interactionsUsine.onClick = [this]
    {
        for (auto* id : { "kick", "snare", "hats", "clave_rel", "orb1", "orb2", "kick_dose", "snare_dose", "hats_dose", "clave", "orb1_dose", "orb2_dose" })
            if (auto* prm = processor.apvts.getParameter (id))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->getDefaultValue());
                prm->endChangeGesture();
            }
    };
    addChildComponent (interactionsUsine);
    ongletSortie.onClick = [this] { montrerPage (1); };

    // Memoires
    for (int gx = 0; gx < PluginProcessor::nbGalaxies; ++gx)
        galaxie.addItem ("Galaxy " + juce::String (gx + 1), gx + 1);
    galaxie.setTooltip (fr ("La Galaxie dont on voit les 16 cases. Cosmogony la choisit quand il arme un snapshot."));
    galaxie.onChange = [this] { processor.galaxie = galaxie.getSelectedItemIndex(); majCases(); };
    addAndMakeVisible (galaxie);
    // Les 16 cases communes : vide = ranger, pleine = rappeler (a la quantif), Maj = ecraser, Alt = vider, clic droit = menu
    grilleMem.lire = [this] (int c)
    {
        droz::ui::CaseMemoire m;
        const int idx = processor.galaxie.load() * PluginProcessor::nbCasesMemoire + c;
        m.pleine = processor.estPleine (idx);
        m.active = idx == processor.caseJouee.load();
        m.attente = idx == processor.caseEnAttente.load() && ! m.active;
        if (c == processor.caseChoisie.load())
            m.couleur = droz::ui::colours::text; // la case ou Garder (bouton du haut, note 58) range
        return m;
    };
    grilleMem.ranger = [this] (int c) { processor.caseChoisie = c; processor.demander (PluginProcessor::Geste::garder); };
    grilleMem.rappeler = [this] (int c)
    {
        processor.caseChoisie = c;
        processor.rappeler (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + c);
    };
    grilleMem.vider = [this] (int c) { processor.effacer (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + c); };
    grilleMem.setTooltip (fr ("Case vide : range ce qui joue. Case pleine : la rappelle (à la quantif). Maj + clic : écrase. Alt + clic : vide. "
                              "Clic droit : menu. La bande claire : la case où Garder range. Notes 36 à 51 : les rappeler. "
                              "Cosmogony les rappelle au snapshot de la même case."));
    addAndMakeVisible (grilleMem);
    garderIci.setTooltip (fr ("Range le jeu actuel (rôle, idée, vie, Program Change) dans la case choisie (note 58)."));
    garderIci.onClick = [this] { processor.demander (PluginProcessor::Geste::garder); };
    effacer.setTooltip (fr ("Vide la case choisie."));
    effacer.onClick = [this]
    {
        processor.effacer (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + processor.caseChoisie.load());
        majCases();
    };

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
    remplir (freezeLongueur, "freeze_longueur");
    remplir (quantif, "quantif");
    ajouterMenu (role, fr ("Le rôle joué : sub, basse, drone, pad, accords, arpège, lead, contrechant, acid, percs synthé, ear candy FX ou transitions."));
    ajouterMenu (jeu, fr ("La façon de jouer le rôle (les jeux de Compost)."));
    ajouterMenu (moteur, fr ("Compost : écrit d'après la grille. Markov : réécrit les intervalles de l'idée (rôles à une voix)."));
    ajouterMenu (style, fr ("Le style d'écriture. Suit Cosmogony : prend le style choisi là-bas."));
    ajouterMenu (energieSource, fr ("D'où vient l'énergie : le bus de Cosmogony, l'énergie générale, ou la valeur fixe."));
    ajouterMenu (quantif, fr ("Quand un changement d'idée, un geste ou une mémoire prend effet : comme Cosmogony (à la mesure sans lui), tout de suite, au temps, à la mesure, en fin de grille, ou au cycle (4 tours)."));
    ajouterMenu (freezeLongueur, fr ("Longueur de la boucle figée par Freeze : de ½ temps à 4 mesures."));
    aFreezeLongueur = std::make_unique<Combo> (s, "freeze_longueur", freezeLongueur);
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

    regenerer.setTooltip (fr ("Varier : une nouvelle idée (note 52). Avant la défait."));
    muter.setTooltip (fr ("Muter : fait évoluer l'idée sans la jeter (note 66)."));
    revenir.setTooltip (fr ("Avant : revient à l'idée d'avant (note 62), jusqu'à 10 pas."));
    garder.setTooltip (fr ("Garder : range l'idée dans la mémoire choisie (note 58)."));
    freeze.setTooltip (fr ("Freeze : fige la partie et la boucle sur la longueur choisie à côté (note 54). La grille continue derrière."));
    regenerer.onClick = [this] { processor.demander (PluginProcessor::Geste::regenerer); };
    muter.onClick = [this] { processor.demander (PluginProcessor::Geste::muter); };
    // 0.16 (Zomban 24/12 : « en plus de muter, tous les modes comme dans Cosmogony ») ; Ctrl+Z annule
    developper.setTooltip (fr ("Développer : un cran plus haut. L'énergie monte (+15), la Vie et les ornements aussi, l'idée évolue (note 59). Ctrl+Z annule."));
    contraster.setTooltip (fr ("Contraster : l'idée B. Un autre jeu du rôle, l'autre registre, l'énergie de l'autre côté (note 60). Ctrl+Z annule."));
    depouiller.setTooltip (fr ("Dépouiller : l'essentiel seulement. Moins d'énergie (-25), moins de Vie, plus de silences (note 61). Ctrl+Z annule."));
    developper.onClick = [this] { processor.gesteDeveloppement (1); };
    contraster.onClick = [this] { processor.gesteDeveloppement (2); };
    depouiller.onClick = [this] { processor.gesteDeveloppement (3); };
    for (auto* b : { &developper, &contraster, &depouiller })
        addAndMakeVisible (*b);
    revenir.onClick = [this] { processor.demander (PluginProcessor::Geste::revenir); };
    garder.onClick = [this] { processor.demander (PluginProcessor::Geste::garder); };
    freeze.setClickingTogglesState (true);
    for (juce::TextButton* b : std::initializer_list<juce::TextButton*> { &regenerer, &muter, &revenir, &garder, &freeze })
        addAndMakeVisible (*b);
    aFreeze = std::make_unique<Bouton> (s, "freeze", freeze);

    // Reglages propres a chaque role (montres selon le role)
    // 0.10 : dans le tiroir Avance ; le kick et la clave passent dans l'onglet Interactions (et le potard Clave)
    const auto ajouterAvance = [&] (const char* id, const char* nom, const char* aide) {
        cellulesAvance.push_back (std::make_unique<Cellule> (s, id, fr (nom), fr (aide)));
        tiroirAvance.ajouter (*cellulesAvance.back());
    };
    tiroirAvance.section (fr ("Le moteur"));
    ajouterAvance ("moteur", "Moteur", "Compost : écrit d'après la grille. Markov : réécrit les intervalles de l'idée (rôles à une voix).");
    ajouterAvance ("style", "Style", "Le style d'écriture. Suit Cosmogony : prend le style choisi là-bas.");
    ajouterAvance ("energie_source", "Énergie", "D'où vient l'énergie : le bus de Cosmogony, l'énergie générale, ou la valeur fixe (potard Énergie).");
    ajouterAvance ("energie_decalage", "Énergie décalée", "Ajoutée à l'énergie suivie (Cosmogony ou fixe). Développer la monte, Dépouiller la baisse. Double-clic : 0.");
    ajouterAvance ("force_globale", "Vélocité générale", "Multiplie la vélocité de toutes les notes jouées (25 à 200 %). Double-clic : 100 %.");
    tiroirAvance.section (fr ("Le rôle"));
    const auto ajouterRole = [&] (const char* id, const char* nom, const char* aide) {
        cellulesRole.push_back (std::make_unique<Cellule> (s, id, fr (nom), fr (aide)));
        tiroirAvance.ajouter (*cellulesRole.back());
    };
    ajouterRole ("subdivision", "Subdivision", "Rejoue chaque note sur sa durée en noires, croches, doubles croches ou triolets. Selon le jeu : comme le jeu l'écrit.");
    ajouterRole ("approche", "Approche", "Comment la basse arrive sur l'accord suivant : note de gamme voisine (diatonique) ou demi-ton (chromatique).");
    ajouterRole ("glide", "Glide", "Les notes se chevauchent un peu : le portamento d'un synthé mono en mode legato.");
    ajouterRole ("nappe_voix", "Voix", "Nombre de notes tenues (3 à 6).");
    ajouterRole ("nappe_ouverture", "Ouverture", "Serrée : les voix dans une octave. Ouverte (drop 2), Large (drop 2 et 4) : plus d'air.");
    ajouterRole ("nappe_rejeu", "Rejeu", "Tenue : les notes communes restent liées. Par accord ou par mesure : tout est rejoué (l'enveloppe repart).");
    ajouterRole ("nappe_place", "Place", "Autour : dans le registre des accords. Dessus : une octave plus haut.");
    ajouterRole ("nappe_evite", "Évite le lead", "Une note tenue à un demi-ton d'une note d'un autre Orbiter (lead, contrechant, arpège, acid) change d'octave au tour suivant.");
    ajouterRole ("acc_sons", "Sons", "Triades ou accords de quatre sons (septièmes).");
    ajouterRole ("acc_basse", "Avec la basse", "Garde la voix grave dans les accords (sinon le rôle Basse la joue).");
    ajouterRole ("arp_vitesse", "Vitesse", "La durée d'un pas de l'arpège.");
    ajouterRole ("arp_octaves", "Octaves", "Sur combien d'octaves l'arpège monte (1 à 4). Double-clic : 2.");
    ajouterRole ("arp_gate", "Gate", "Part du pas que dure la note : court = détaché, plus de 100 % = lié. Double-clic : 80 %.");
    ajouterRole ("arp_redemarrage", "Redémarrage", "Quand le motif repart : à chaque accord, à chaque mesure, jamais (continu), ou de la note la plus proche.");
    ajouterRole ("mel_forme", "Forme", "La forme rythmique de la phrase : AABA, période, sentence... Selon le jeu : celle du jeu.");
    ajouterRole ("mel_phrase", "Phrase", "Longueur d'une phrase en mesures. La grille : toute la grille (4 mesures au plus pour le jeu Réponse, qui joue en fin de phrase).");
    ajouterRole ("mel_ambitus", "Ambitus", "Écart entre la note la plus grave et la plus aiguë, en demi-tons. Double-clic : 12.");
    ajouterRole ("mel_ornements", "Ornements", "Appoggiatures et retards écrits dans l'idée. Double-clic : 20 %.");
    ajouterRole ("mel_passage", "Passage", "Notes de passage qui remplissent les tierces et les quartes. Double-clic : 30 %.");
    ajouterRole ("mel_liees", "Liées", "Deux mêmes notes qui se suivent n'en font qu'une.");
    ajouterRole ("contre_place", "Place", "Sous la mélodie (comme un cor sous le chant) ou au-dessus (un descant).");
    ajouterRole ("contre_contraire", "Contraire", "Poids du mouvement contraire face à la mélodie. Double-clic : 60 %.");
    ajouterRole ("phrase_plan", "Phrase", "0.21 : la mesure 1 posée sur la grille. AAAB : trois fois, puis une variation écrite sur l'accord de la mesure 4 (une autre variation sur un autre accord). AAAB AAAC : la mesure 8 varie autrement. Aucune : la mesure se répète.");
    ajouterRole ("liaisons", "Liaisons", "La part des barres où la dernière note, tenue, passe sur l'accord suivant (seulement si elle y est juste). Double-clic : 30 %.");
    ajouterRole ("acid_silences", "Silences", "Les trous de la ligne : 0 elle roule, 50 % elle respire comme le corpus, 100 % pleine de silences. Double-clic : 50 %.");
    ajouterRole ("acid_slides", "Slides", "Notes liées à la suivante (portamento du synthé en legato). 50 % : comme le corpus. Double-clic : 50 %.");
    ajouterRole ("acid_accents", "Accents", "Notes accentuées (vélocité haute, CC timbre à 110). 50 % : comme le corpus. Double-clic : 50 %.");
    ajouterRole ("acid_longueur", "Longueur", "La ligne fait une ou deux mesures, puis se répète sur la grille.");
    ajouterRole ("perc_couleur", "Couleur", "Pluck : les notes de l'accord, en haut. Bois et peau : deux percussions accordées. Noise : trois touches fixes (60, 62, 64) pour un bruit.");
    ajouterRole ("perc_evite", "Évite", "Laisse les temps libres pour le kick et la caisse claire (le coup glisse d'une double croche).");
    ajouterRole ("rarete", "Rareté", "0 : environ un objet par mesure. 100 % : environ un toutes les 16 mesures. Un objet se tait si une autre piste joue à sa place. Double-clic : 60 %.");
    ajouterRole ("trans_fins", "Fins de grille", "Un petit passage à la fin de chaque grille (coup inverse, bruit montant). Les drops de Cosmogony jouent toujours leur montée et leur impact.");
    ajouterRole ("cc_a", "CC timbre", "Envoyé avec chaque attaque : l'accent (acid), le bruit (percs), la rafale (ear candy), la courbe de montée (transitions). 0 : aucun. Double-clic : 70.");
    ajouterRole ("cc_b", "CC longueur", "Percs : la longueur de chaque coup (haut = court). 0 : aucun. Double-clic : 72.");

    // 0.12 : la courbe de phrase, en tete de l'onglet Courbes
    cellulesPhrase.push_back (std::make_unique<Cellule> (s, "phrase_cc", fr ("CC de la phrase"), fr ("Le CC de la courbe écrite avec les notes (sa forme dépend du rôle). 0 : éteinte. Double-clic : 74.")));
    cellulesPhrase.push_back (std::make_unique<Cellule> (s, "phrase_dose", fr ("Dose"), fr ("Combien la courbe de phrase bouge autour de sa base. Double-clic : 60 %.")));
    cellulesPhrase.push_back (std::make_unique<Cellule> (s, "phrase_base", fr ("Base"), fr ("La valeur du CC au repos. Double-clic : 64.")));
    for (auto& cp : cellulesPhrase)
        addChildComponent (*cp);

    // Tiroir Vie
    const auto ajouterVie = [&] (const char* id, const char* nom, const char* aide, const char* resume) {
        cellulesVie.push_back (std::make_unique<Cellule> (s, id, fr (nom), fr (aide)));
        addChildComponent (*cellulesVie.back()); // 0.11 (Zomban) : la Vie se lit dans la fenetre, plus dans un tiroir
        juce::ignoreUnused (resume);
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
    boutonVie.setButtonText (fr ("Vie en détail…"));
    tiroirAvance.note = fr ("Les réglages qui changent moins souvent.");
    addChildComponent (tiroirAvance);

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
    // 0.16 : les deux fenetres a onglets (bas et droite), comme le DS
    for (auto* e : { &enteteBas, &enteteDroite })
        addAndMakeVisible (*e);
    // 0.16 : les dessins communs des pages (comme les tiroirs de Biocycles), animes sur la page choisie ou au survol
    for (auto* e : { &enteteBas, &enteteDroite })
        e->dessinerIcone = [this] (juce::Graphics& g, juce::Rectangle<float> z, int k, juce::Colour encre, double t) {
            if (k < 0 || k >= (int) pagesEntete.size())
                return;
            using P = droz::ui::Page;
            const int p = pagesEntete[(size_t) k];
            droz::ui::dessinerPage (g, z, p == 0 ? P::jeu : (p == 2 ? P::memoires : (p == 3 ? P::courbes : P::interactions)), encre, t);
        };
    enteteBas.onChoix = [this] (int k) {
        const auto l = pagesDispo();
        if (k < 0 || k >= (int) l.size())
            return;
        sortieOuverte = false;
        dispo.choisir (false, l[(size_t) k]);
        dispo.basReplie = false;
        majPages();
    };
    enteteDroite.onChoix = [this] (int k) {
        const auto l = pagesDispo();
        if (k < 0 || k >= (int) l.size())
            return;
        dispo.choisir (true, l[(size_t) k]);
        dispo.droiteReplie = false;
        if (sortieOuverte && dispo.bas == l[(size_t) k])
            sortieOuverte = false;
        majPages();
    };
    enteteBas.onReplie = [this] (bool r) {
        sortieOuverte = false;
        dispo.replier (false, r);
        majPages();
    };
    enteteDroite.onReplie = [this] (bool r) {
        dispo.replier (true, r);
        majPages();
    };
    {
        const int code = processor.disposition.load();
        const int pa = processor.pageAffichee.load();
        if (code >= 0)
        {
            dispo.bas = code & 15;
            dispo.droite = (code >> 4) & 15;
            dispo.basReplie = (code & 256) != 0;
            dispo.droiteReplie = (code & 512) != 0;
        }
        else
        {
            dispo.bas = pa == 1 ? 0 : pa;   // projet d'avant la 0.16 : sa page en bas, les memoires a droite
            dispo.droite = dispo.bas == 2 ? 0 : 2;
        }
        sortieOuverte = pa == 1;
    }
    majPages();

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    look.curseursPoint = true; // la serie du live : le point lumineux sur tous les curseurs
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (900, 720, 2200, 1500); // 0.10 : tuiles, vignettes et barre Decider autour de la grille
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
        { "subdivision", "glide", "phrase_plan", "liaisons" },                                // sub
        { "subdivision", "approche", "glide", "phrase_plan", "liaisons" },                    // basse
        { "nappe_voix", "nappe_ouverture", "nappe_place" },                                         // drone
        { "nappe_voix", "nappe_ouverture", "nappe_rejeu", "nappe_place", "nappe_evite", "phrase_plan" }, // pad
        { "acc_sons", "acc_basse", "phrase_plan" },                                                 // accords
        { "arp_vitesse", "arp_octaves", "arp_gate", "arp_redemarrage", "phrase_plan", "liaisons" }, // arpege
        { "mel_forme", "mel_phrase", "mel_ambitus", "mel_ornements", "mel_passage", "mel_liees", "glide" }, // lead
        { "contre_place", "contre_contraire", "mel_forme", "mel_phrase", "mel_ambitus", "mel_ornements", "glide" }, // contrechant
        { "acid_silences", "acid_slides", "acid_accents", "acid_longueur", "cc_a" },                // acid
        { "perc_couleur", "perc_evite", "cc_a", "cc_b" },                                   // percs synthe
        { "rarete", "cc_a" },                                                                       // ear candy
        { "trans_fins", "cc_a" }                                                                    // transitions
    };
    visiblesRole.clear();
    for (auto* id : parRole[(size_t) juce::jlimit (0, (int) parRole.size() - 1, r)])
        if (auto* c = cellule (id))
            visiblesRole.push_back (c);
    for (auto& c : cellulesRole)
        c->setVisible (std::find (visiblesRole.begin(), visiblesRole.end(), c.get()) != visiblesRole.end());
    tiroirAvance.resized();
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
    tiroirVie.setVisible (t == 1);
    tiroirGrille.setVisible (t == 2);
    tiroirAvance.setVisible (t == 3);
    boutonVie.setToggleState (t == 1, juce::dontSendNotification);
    boutonGrille.setToggleState (t == 2, juce::dontSendNotification);
    boutonAvance.setToggleState (t == 3 || t == 1, juce::dontSendNotification);
    resized();
}

void PluginEditor::majOutils()
{
    for (int k = 0; k < 4; ++k)
        outils[(size_t) k].setToggleState ((int) visuel.outil == k, juce::dontSendNotification);
}

void PluginEditor::majCases()
{
    const int gx = processor.galaxie.load();
    if (galaxie.getSelectedItemIndex() != gx)
        galaxie.setSelectedItemIndex (gx, juce::dontSendNotification);
    grilleMem.suivre();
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
    if (visuel.touche (k)) // outils et copier / coller de la grille
        return true;
    int n = 0;
    switch (droz::ui::lireTouche (k, n))
    {
        case droz::ui::Raccourci::annuler: annuler(); return true;
        case droz::ui::Raccourci::retablir: refaire(); return true;
        case droz::ui::Raccourci::aide: montrerAide(); return true;
        default: return false; // pas de drop local : D et Echap repartent a l'hote
    }
}

void PluginEditor::montrerAide()
{
    const auto texte = fr ("Touches : 1 2 3 4 (ou V B E) sélection, crayon, gomme, vélocité. Ctrl+Z annule, Ctrl+Maj+Z ou Ctrl+Y rétablit. "
                           "Ctrl+C / Ctrl+V copie ou colle la mesure survolée, Ctrl+A choisit toutes les notes, Suppr les efface. "
                           "Flèches haut / bas : monte ou descend les notes choisies d'un pas (de la gamme en mode Gamme, un demi-ton en chromatique), Maj + flèche : d'une octave. ?: cette aide.\n\n"
                           "Notes MIDI de commande (canal réglé derrière l'engrenage, 16 par défaut) : 36 à 51 mémoires 1 à 16, 52 Varier, "
                           "54 Freeze, 55 56 57 varier le rythme, les hauteurs, le timbre, 58 Garder, 59 Développer, 60 Contraster, "
                           "61 Dépouiller, 62 Avant, 64 / 65 octave plus bas / plus haut, 66 Muter, 67 dé de la Vie, 68 dé de tout.");
    const auto f = droz::ui::body (13.0f);
    auto l = std::make_unique<juce::Label> (juce::String(), texte);
    l->setFont (f);
    l->setColour (juce::Label::textColourId, droz::ui::colours::text);
    l->setJustificationType (juce::Justification::topLeft);
    juce::AttributedString as;
    as.append (texte, f);
    juce::TextLayout tl;
    tl.createLayout (as, 400.0f);
    l->setSize (420, (int) tl.getHeight() + 20);
    juce::CallOutBox::launchAsynchronously (std::move (l), aideB.getBounds(), this);
}

void PluginEditor::menuReglages()
{
    juce::PopupMenu mr, taille;
    static const int pourcents[] = { 90, 100, 125, 150 };
    for (int i = 0; i < 4; ++i)
        taille.addItem (10 + i, juce::String (pourcents[i]) + " %", true, std::abs (getWidth() - 1080 * pourcents[i] / 100) < 4);
    mr.addSubMenu (fr ("Taille de la fenêtre"), taille);
    mr.addItem (1, fr ("Sortie et réglages du VST (canaux, bus, freeze, écoute)"), true, sortieOuverte);
    juce::Component::SafePointer<PluginEditor> moi (this);
    mr.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&reglagesB), [moi] (int r) {
        if (moi == nullptr)
            return;
        if (r >= 10 && r < 14)
            moi->setSize (1080 * pourcents[r - 10] / 100, 860 * pourcents[r - 10] / 100);
        else if (r == 1)
        {
            if (moi->sortieOuverte)
            {
                moi->sortieOuverte = false;
                moi->majPages();
            }
            else
                moi->montrerPage (1);
        }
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

std::vector<int> PluginEditor::pagesDispo() const
{
    if (courbesCachees)
        return { 0, 2, 4 };
    return { 0, 3, 2, 4 };
}

juce::String PluginEditor::nomPage (int p)
{
    switch (p)
    {
        case 0: return "Jeu";
        case 2: return fr ("Mémoires");
        case 3: return "Courbes";
        case 4: return "Interactions";
        default: return "Sortie";
    }
}

juce::String PluginEditor::aidePage (int p)
{
    switch (p)
    {
        case 0: return fr ("Le jeu : les pads Énergie / Vie et Registre / Clave, la Vie en détail.");
        case 2: return fr ("Les mémoires : 16 cases par Galaxie, rappelées par Cosmogony ou au clic, avec leur Program Change.");
        case 3: return fr ("Les courbes CC : la courbe de la phrase, 4 macros, jusqu'à 8.");
        case 4: return fr ("Interactions : ce que la partie fait face au kick, à la snare, aux hats, à la clave et à deux autres Orbiter.");
        default: return {};
    }
}

int PluginEditor::codeDispo (const droz::ui::Disposition& d)
{
    return (d.bas & 15) | ((d.droite & 15) << 4) | (d.basReplie ? 256 : 0) | (d.droiteReplie ? 512 : 0);
}

void PluginEditor::montrerPage (int p)
{
    // 0.16 : une page s'ouvre dans la fenetre du bas, sauf si la fenetre de droite la montre deja ; Sortie (engrenage)
    // prend la fenetre du bas jusqu'au choix d'une autre page
    if (p == 1)
        sortieOuverte = true;
    else
    {
        sortieOuverte = false;
        if (! (p == dispo.droite && ! dispo.droiteReplie))
        {
            dispo.choisir (false, p);
            dispo.basReplie = false;
        }
    }
    majPages();
}

void PluginEditor::majPages()
{
    {
        // les pages qui existent (Courbes se cache quand un Biocycles lie fait les courbes)
        const auto l = pagesDispo();
        const auto dedans = [&l] (int x) { return std::find (l.begin(), l.end(), x) != l.end(); };
        if (! dedans (dispo.bas))
            dispo.bas = l[0] == dispo.droite ? l[1] : l[0];
        if (! dedans (dispo.droite) || dispo.droite == dispo.bas)
            for (int x : l)
                if (x != dispo.bas)
                {
                    dispo.droite = x;
                    break;
                }
        juce::StringArray noms, aides;
        int kBas = -1, kDroite = -1;
        for (size_t k = 0; k < l.size(); ++k)
        {
            noms.add (nomPage (l[k]));
            aides.add (aidePage (l[k]));
            if (l[k] == dispo.bas)
                kBas = (int) k;
            if (l[k] == dispo.droite)
                kDroite = (int) k;
        }
        pagesEntete = l;
        enteteBas.setPages (noms, aides);
        enteteDroite.setPages (noms, aides);
        infoBas.setTooltip (aidePage (pageBas()));
        infoDroite.setTooltip (aidePage (pageDroite()));
        infoDroite.setVisible (! dispo.droiteReplie);
        enteteBas.setEtat (sortieOuverte ? -1 : kBas, kDroite, dispo.basReplie && ! sortieOuverte);
        enteteDroite.setEtat (kDroite, sortieOuverte ? -1 : kBas, dispo.droiteReplie);
    }
    cachesParDebord.clear(); // la visibilite est reprise ici
    page = pageBas();
    processor.pageAffichee = page;
    processor.disposition = codeDispo (dispo);
    ongletJeu.setToggleState (affichee (0), juce::dontSendNotification);
    ongletSortie.setToggleState (sortieOuverte, juce::dontSendNotification);
    reglagesB.setToggleState (sortieOuverte, juce::dontSendNotification);
    ongletMemoires.setToggleState (affichee (2), juce::dontSendNotification);
    ongletCourbes.setToggleState (affichee (3), juce::dontSendNotification);
    ongletInteractions.setToggleState (affichee (4), juce::dontSendNotification);
    for (juce::Component* o : std::initializer_list<juce::Component*> { &ongletJeu, &ongletSortie, &ongletMemoires, &ongletCourbes, &ongletInteractions })
        o->setVisible (false); // 0.16 : les en-tetes des fenetres remplacent la colonne d'onglets
    visuel.setVisible (true); // 0.8 (Zomban) : la grille reste visible sur toutes les pages
    for (int c = 0; c < (int) lignes.size(); ++c)
        lignes[(size_t) c]->setVisible (affichee (3) && c < processor.courbesVisibles.load());
    plusCourbe.setVisible (affichee (3));
    muterCourbes.setVisible (affichee (3));
    muterPhrase.setVisible (affichee (3));
    for (auto& cp : cellulesPhrase)
        cp->setVisible (affichee (3));
    moinsCourbe.setVisible (affichee (3));
    for (auto& b : des)
        b.setVisible (false); // 0.10 : Varier et sa cible remplacent les 5 des
    for (juce::Component* c : std::initializer_list<juce::Component*> { &galaxie, &grilleMem, &pc, &sel, &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        c->setVisible (affichee (2));
    for (auto& b : patternsB)
        b.setVisible (affichee (2));
    avant.setVisible (affichee (2));
    // 0.10 : role et jeu passent en tuiles et vignettes ; moteur, style et source de l'energie dans Avance ; Revenir dans la bande Avant
    for (juce::Component* c : std::initializer_list<juce::Component*> { &role, &jeu, &moteur, &style, &energieSource, &revenir, &regenerer })
        c->setVisible (false);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &vie, &octave, &energieFixe, &claveK })
        c->setVisible (false); // 0.11 : les deux pads XY les remplacent (attaches gardees)
    for (juce::Component* c : std::initializer_list<juce::Component*> { &padEnergieVie, &padRegistreClave, &boutonAvance })
        c->setVisible (affichee (0));
    for (auto& cv : cellulesVie)
        cv->setVisible (affichee (0));
    for (auto& l : interactions)
        l->setVisible (affichee (4));
    interactionsUsine.setVisible (affichee (4));
    roleCellules = -1;
    majRole();
    freezeMesures.setVisible (false); // 0.16 : remplace par le menu de longueur a cote du flocon
    for (juce::Component* c : std::initializer_list<juce::Component*> { &canal, &canalCmd, &bus, &ecoute, &grilleSource, &quantif })
        c->setVisible (affichee (1));
    majOutils();
    resized();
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
    const bool cachees = false; // 0.22 : lie, l'onglet reste : ce sont les memes courbes que dans Biocycles
    if (cachees == courbesCachees)
        return;
    courbesCachees = cachees;
    ongletCourbes.setVisible (! cachees);
    resized();
    majPages(); // Courbes sort des onglets (ou y revient)
}

void PluginEditor::timerCallback()
{
    if (const int r = processor.courbesReprises.load(); r != reprisesVues)
    {
        // 0.22 : les courbes viennent d'etre reprises du Biocycles de la piste
        reprisesVues = r;
        for (auto& l : lignes)
            if (l != nullptr)
                l->rafraichir();
        majPages();
    }
    {
        // 0.16 : l'animation des dessins d'onglets (le temps reste petit : pas d'angle enorme, voir PIEGES)
        const double t = std::fmod (juce::Time::getMillisecondCounterHiRes() * 0.001, 3600.0);
        for (auto* e : { &enteteBas, &enteteDroite })
            if (e->isShowing() && e->getHeight() <= droz::ui::EnteteOnglets::hauteur) // replie a droite : pas de dessin
            {
                e->temps = t;
                e->repaint();
            }
    }
    padEnergieVie.suivre();
    padRegistreClave.suivre();
    noterHistorique();
    if (const bool pm = processor.phraseImposee(); pm != phraseMain)
    {
        phraseMain = pm;
        repaint (aideEdition);
    }
    majLienBiocycles();
    remplirJeux();
    majRole();
    tuiles.suivre();
    galerie.suivre();
    avant.suivre();
    if (affichee (4))
        for (auto& l : interactions)
            l->suivre();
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
        if (v.style > 0 && v.style < gen::nbStyles)
            texte += fr ("  ·  style ") + juce::String::fromUTF8 (gen::profilStyle ((gen::Style) v.style).nom).toLowerCase();
    }
    if (! v.autonome && processor.phraseMesuresJouee.load() > 0) // 0.22 : la phrase a sa propre longueur
        texte += fr ("  ·  phrase ") + juce::String (processor.phraseMesuresJouee.load()) + fr (" mesures sur une grille de ")
                 + juce::String (processor.grilleMesuresVue.load());
    else if (! v.autonome && processor.apvts.getRawParameterValue ("phrase_mesures")->load() > 0.5f)
        texte += fr ("  ·  phrase trop longue sur cette grille (plus de 32 mesures avant de retomber ensemble) : elle suit la grille");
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
// 0.10 : hauteur du cadre de la page, en bas (la grille prend le reste au-dessus)
static int hauteurPage (int page, int courbes)
{
    if (page == 3)
        return juce::jmax (150, 18 + Cellule::hauteur + 10 + courbes * 40 + m::gap + m::row + 2 * m::gap);
    if (page == 2)
        return hauteurBas();
    if (page == 4)
        return 18 + 22 + 6 * LigneInteraction::hauteur + 8 + m::row + 2 * m::gap;
    if (page == 0)
        return 18 + 10 + 2 * (Cellule::hauteur + 18) + 22 + 2 * m::gap; // 0.11 : pads XY + Vie en entier
    return 18 + 14 + m::knobHeight + 2 * m::gap; // Sortie
}
static constexpr int largeurOnglets = 150;

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);
    auto name = fr (JucePlugin_Name);
    if (name.startsWithIgnoreCase ("droz "))
        name = name.substring (5);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, pied);
    if (! zoneGrille.isEmpty())
    {
        g.setColour (c::panel);
        g.fillRoundedRectangle (zoneGrille.toFloat(), m::corner);
        g.setColour (c::line);
        g.drawHorizontalLine (barreEdition.getBottom() + 3, (float) zoneGrille.getX() + 6.0f, (float) zoneGrille.getRight() - 6.0f);
    }
    if (! aideEdition.isEmpty() && phraseMain)
    {
        g.setColour (c::accent);
        g.setFont (droz::ui::body (11.5f));
        g.drawFittedText (fr ("Partie imposée (éditée ou chargée) · Varier > Nouvelle idée revient au moteur · Ctrl+Z annule"),
                          aideEdition, juce::Justification::centredLeft, 2, 0.8f);
    }
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (fr ("1 · Qu'est-ce qui joue")), zoneQuoi, juce::Justification::centredLeft);

    // 0.16 : le cadre de chaque page montree (fenetre du bas, fenetre de droite)
    for (int p = 0; p < 5; ++p)
        if (! zonesPage[(size_t) p].isEmpty())
        {
            const auto z = zonesPage[(size_t) p];
            g.saveState();
            g.reduceClipRegion (z);
            peindrePage (g, p, z);
            if (pagesTronquees[(size_t) p])
            {
                const auto t = z.reduced (m::gap, 6).removeFromBottom (14);
                g.setColour (c::panel);
                g.fillRect (t.expanded (0, 2));
                g.setColour (c::dim);
                g.setFont (droz::ui::body (11.0f));
                g.drawFittedText (fr ("La suite : replie la fenêtre du bas, ou ouvre cette page en bas."), t, juce::Justification::centredLeft, 1, 0.8f);
            }
            g.restoreState();
        }
}

void PluginEditor::peindrePage (juce::Graphics& g, int pageIci, juce::Rectangle<int> bas)
{
    if (pageIci == 3)
    {
        droz::ui::drawPanel (g, bas, fr ("Courbes CC (dose = macro)"));
        g.setColour (c::accent);
        g.setFont (droz::ui::caps (9.0f));
        const bool etroit = bas.getWidth() < 600;
        const auto zt = bas.reduced (m::gap).withTrimmedTop (18).withHeight (etroit ? 30 : Cellule::hauteur).withWidth (140);
        g.drawFittedText (droz::ui::upper (fr ("Courbe de phrase")), zt, juce::Justification::centredLeft, 1);
        g.setColour (c::dim);
        g.setFont (droz::ui::body (10.5f));
        g.drawFittedText (fr ("écrite avec les notes"), zt.withTrimmedTop (16), juce::Justification::centredLeft, 1);
    }
    else if (pageIci == 0)
    {
        droz::ui::drawPanel (g, bas, fr ("2 · Quel caractère"));
        static const char* titres[3] = { "Vie · les notes", "Vie · le toucher", "Vie · le temps" };
        static const char* resumes[9] = { "des notes se taisent", "petites notes juste avant", "une note voisine, une octave", "en avance, en retard, doublée",
                                          "les forces bougent", "décalages de quelques ms", "notes plus courtes ou liées",
                                          "A A B A : un tour varie plus", "les variations reviennent" };
        for (int gI = 0; gI < 3; ++gI)
        {
            const auto zt = zonesVie[(size_t) gI];
            if (zt.isEmpty())
                continue;
            g.setColour (c::accent);
            g.setFont (droz::ui::caps (9.0f));
            g.drawText (droz::ui::upper (fr (titres[gI])), zt, juce::Justification::centredLeft);
            g.setColour (c::line);
            g.fillRect (zt.getX(), zt.getBottom() - 2, zt.getWidth(), 1);
        }
        g.setFont (droz::ui::body (11.0f));
        g.setColour (c::dim);
        for (size_t i = 0; i < cellulesVie.size() && i < 9; ++i)
        {
            const auto b = cellulesVie[i]->getBounds();
            if (cellulesVie[i]->isVisible())
                g.drawFittedText (fr (resumes[i]), b.getX(), b.getBottom() + 1, b.getWidth(), 15, juce::Justification::centredLeft, 1, 0.85f);
        }
        if (! zoneResumeAvance.isEmpty())
        {
            juce::StringArray noms { "moteur", "style", fr ("énergie") };
            const int r = (int) processor.apvts.getRawParameterValue ("role")->load();
            juce::ignoreUnused (r);
            for (auto* c : visiblesRole)
                if (auto* prm = processor.apvts.getParameter (c->id))
                    noms.add (prm->getName (40).toLowerCase());
            g.setColour (c::dim);
            g.setFont (droz::ui::body (12.0f));
            g.drawFittedText (noms.joinIntoString (", "), zoneResumeAvance, juce::Justification::topLeft, 3, 0.85f);
        }
    }
    else if (pageIci == 2)
    {
        droz::ui::drawPanel (g, zoneMemGauche, fr ("Mémoires"));
        if (zoneMemDroite.getHeight() > 120)
            droz::ui::drawPanel (g, zoneMemDroite, fr ("Preset du synthé"));
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (fr ("Avant · un clic revient à cette idée")), zoneAvant, juce::Justification::centredLeft);
        if (! zonePatterns.isEmpty())
        {
            g.setColour (droz::ui::colours::dim);
            g.setFont (droz::ui::caps (9.0f));
            g.drawText (fr ("Patterns · clic vide = ranger, plein = jouer, Alt = vider"), zonePatterns.withHeight (16), juce::Justification::centredLeft);
        }
    }
    else if (pageIci == 4)
    {
        droz::ui::drawPanel (g, bas, fr ("Interactions"));
        auto z = bas.reduced (m::gap);
        z.removeFromTop (18);
        juce::String nomRole;
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("role")))
            nomRole = ch->getCurrentChoiceName().toLowerCase();
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.5f));
        const bool etroit = bas.getWidth() < 600;
        g.drawFittedText (fr ("Ce que la partie (") + nomRole + fr (") fait face aux autres pistes. Suit : joue avec leurs coups. Évite : leur laisse la place."),
                          z.removeFromTop (etroit ? 32 : 20), juce::Justification::centredLeft, etroit ? 2 : 1, 0.8f);
    }
    else
    {
        droz::ui::drawPanel (g, bas, fr ("Réglages généraux"));
        if (grilleSource.isVisible()) // 25/12 : la source de la grille d'accords vit ici
        {
            g.setColour (c::dim);
            g.setFont (droz::ui::caps (11.0f));
            g.drawText (droz::ui::upper (fr ("Grille d'accords")), grilleSource.getBounds().translated (0, -24).withHeight (18), juce::Justification::centredLeft, false);
            g.drawText (droz::ui::upper (fr ("Quand ça change")), quantif.getBounds().translated (0, -24).withHeight (18), juce::Justification::centredLeft, false);
        }
    }
}

void PluginEditor::resized()
{
    choixIdees.setBounds (getLocalBounds());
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

    // 0.10 (maquette « chemin créatif ») : de haut en bas, la ligne d'outils, les roles, les jeux, la grille, Decider, la page.
    auto haut = area.removeFromTop (m::row);
    // 0.16 : le voyant de liaison dans l'en-tete, comme les autres plugins (a gauche du numero de version)
    voyant.setBounds (getWidth() - m::margin - 70 - 60, (m::header - m::row) / 2, 60, m::row);
    reglagesB.setBounds (haut.removeFromRight (m::row + 6));
    haut.removeFromRight (4);
    aideB.setBounds (haut.removeFromRight (m::row + 6)); // dans l'ordre commun : ?, puis l'engrenage
    haut.removeFromRight (4);
    if (boutonBiocycles.isVisible())
    {
        boutonBiocycles.setBounds (haut.removeFromRight (100));
        haut.removeFromRight (4);
    }
    {
        // 0.16 (Zomban 24/12 : « la ligne Varier va avec la ligne de biblio ») : Bibliotheque, Varier et sa cible,
        // Muter, Garder, Freeze, la quantification
        biblioB.setBounds (haut.removeFromLeft (juce::jmin (124, haut.getWidth())));
        haut.removeFromLeft (6);
        varier.setBounds (haut.removeFromLeft (juce::jmin (100, haut.getWidth())));
        haut.removeFromLeft (6);
        cibleVarier.setBounds (haut.removeFromLeft (juce::jmin (76, haut.getWidth())));
        haut.removeFromLeft (8);
        // 0.16 : les gestes de Cosmogony a cote de Muter
        // 0.16 (doc d'homogeneisation) : Varier, Developper, Contraster, Depouiller dans l'ordre de Cosmogony, puis Muter
        const int wg = juce::jlimit (60, 112, (haut.getWidth() - 8 * 6 - (m::row + 10) - 76 - 116 - 2 * 60) / 3);
        for (juce::Component* b : std::initializer_list<juce::Component*> { &developper, &contraster, &depouiller, &muter, &garder })
        {
            const int l = b == &muter || b == &garder ? 60 : wg;
            b->setBounds (haut.removeFromLeft (juce::jmin (l, haut.getWidth())));
            haut.removeFromLeft (6);
        }
        freeze.setBounds (haut.removeFromLeft (juce::jmin (m::row + 10, haut.getWidth()))); // le flocon, puis sa longueur (comme le DS)
        haut.removeFromLeft (4);
        freezeLongueur.setBounds (haut.removeFromLeft (juce::jmin (76, haut.getWidth())));
    } // 25/12 (Zomban) : la quantif passe dans les reglages generaux (engrenage)
    area.removeFromTop (8);
    zoneQuoi = area.removeFromTop (14);
    area.removeFromTop (4);
    tuiles.setBounds (area.removeFromTop (46));
    area.removeFromTop (8);
    galerie.setBounds (area.removeFromTop (18 + 6 + 54));
    area.removeFromTop (10);

    // 0.16 (Zomban 24/12, regle commune avec le DS et Cosmogony) : la fenetre du bas prend toute la largeur ; la
    // fenetre de droite longe la zone de travail (grille et Decider) et s'arrete 8 px au-dessus de celle du bas.
    // Repliees : une bande de 24 px en bas, de 28 px a droite, et la zone de travail prend la place.
    zonesPage = {};
    zoneAvant = {};
    for (auto* c : cachesParDebord) // ce qui ne tenait pas au placement d'avant (autre taille de fenetre)
        c->setVisible (true);
    cachesParDebord.clear();
    {
        const bool basFerme = dispo.basReplie && ! sortieOuverte;
        const int hb = droz::ui::EnteteOnglets::hauteur + (basFerme ? 0 : 6 + hauteurPage (pageBas(), processor.courbesVisibles.load()));
        auto bas = area.removeFromBottom (hb);
        area.removeFromBottom (8);
        enteteBas.setBounds (bas.removeFromTop (droz::ui::EnteteOnglets::hauteur));
        infoBas.setVisible (! basFerme);
        if (! basFerme)
        {
            bas.removeFromTop (6);
            zonesPage[(size_t) pageBas()] = bas;
            infoBas.setBounds (bas.getRight() - 22, bas.getY() + 5, 16, 16); // le « i » au bout du titre du panneau
            infoBas.toFront (false);
        }
    }
    {
        auto col = area.removeFromRight (dispo.droiteReplie ? droz::ui::EnteteOnglets::largeurRepliee : largeurDroite);
        area.removeFromRight (m::gap);
        if (dispo.droiteReplie)
            enteteDroite.setBounds (col);
        else
        {
            enteteDroite.setBounds (col.removeFromTop (droz::ui::EnteteOnglets::hauteur));
            col.removeFromTop (6);
            zonesPage[(size_t) pageDroite()] = col;
            infoDroite.setBounds (col.getRight() - 22, col.getY() + 5, 16, 16);
            infoDroite.toFront (false);
        }
    }

    // 0.16 (Zomban 24/12 : « mets les modes d'édition dans la grille, avec les images comme dans Biocycles ») : la
    // barre d'edition est la premiere ligne du cadre de la grille : les outils, Annuler / Retablir, Copier / Coller,
    // la velocite de toutes les notes (pres des notes), puis l'aide.
    zoneGrille = area;
    {
        auto b = area.removeFromTop (34).reduced (6, 4);
        barreEdition = b;
        const int h = b.getHeight();
        for (auto& o : outils)
        {
            o.setBounds (b.removeFromLeft (h + 8));
            b.removeFromLeft (3);
        }
        b.removeFromLeft (m::gap);
        for (int k = 0; k < 4; ++k)
        {
            actionsGrille[(size_t) k].setBounds (b.removeFromLeft (h + 4));
            b.removeFromLeft (k == 1 ? m::gap : 3);
        }
        b.removeFromLeft (m::gap - 3);
        voyantVel.setBounds (b.removeFromLeft (juce::jmin (74, b.getWidth())));
        b.removeFromLeft (m::gap);
        for (auto& o : octaveB)
        {
            o.setBounds (b.removeFromLeft (juce::jmin (46, b.getWidth())));
            b.removeFromLeft (3);
        }
        b.removeFromLeft (m::gap - 3);
        for (auto& o : mesuresB)
        {
            o.setBounds (b.removeFromLeft (juce::jmin (46, b.getWidth())));
            b.removeFromLeft (3);
        }
        b.removeFromLeft (m::gap - 3);
        // a droite : l'harmonie de la grille (d'ou elle vient, son tiroir) et l'affichage des hauteurs
        boutonGamme.setBounds (b.removeFromRight (juce::jmin (90, b.getWidth())));
        b.removeFromRight (4);
        boutonGrille.setBounds (b.removeFromRight (juce::jmin (76, b.getWidth())));
        b.removeFromRight (4);
        aideEdition = b; // 25/12 : « Suit Cosmogony / Autonome » passe dans les reglages generaux (engrenage)
    }

    visuel.setBounds (area);
    tiroirVie.setBounds (area.reduced (m::gap));
    tiroirGrille.setBounds (area.reduced (m::gap));
    tiroirAvance.setBounds (area.reduced (m::gap));

    pagesTronquees = {};
    for (int p = 0; p < 5; ++p)
        if (! zonesPage[(size_t) p].isEmpty())
        {
            placerPage (p, zonesPage[(size_t) p]);
            // 0.16 : ce qui ne tient pas dans la fenetre (la droite, quand le bas est ouvert) se cache ; un mot le dit
            const auto z = zonesPage[(size_t) p];
            const auto liste = composantsPage (p);
            int limite = z.getBottom() - 2;
            for (auto* c : liste)
                if (c->isVisible() && (c->getBottom() > limite || c->getHeight() < 8))
                    limite = z.getBottom() - 22; // il faut couper : on garde la place du mot qui le dit
            for (auto* c : liste)
                if (c->isVisible() && (c->getBottom() > limite || c->getHeight() < 8))
                {
                    c->setVisible (false);
                    cachesParDebord.push_back (c);
                    pagesTronquees[(size_t) p] = true;
                }
        }
}

std::vector<juce::Component*> PluginEditor::composantsPage (int p)
{
    std::vector<juce::Component*> v;
    if (p == 0)
    {
        v = { &padEnergieVie, &padRegistreClave, &boutonAvance };
        for (auto& c : cellulesVie)
            v.push_back (c.get());
    }
    else if (p == 2)
    {
        v = { &galaxie, &grilleMem, &avant, &pc, &sel, &pcMsb, &pcLsb, &pcProg, &selCc, &selVal };
        for (auto& b : patternsB)
            v.push_back (&b);
    }
    else if (p == 3)
    {
        v = { &muterCourbes, &muterPhrase, &plusCourbe, &moinsCourbe };
        for (auto& c : cellulesPhrase)
            v.push_back (c.get());
        for (auto& l : lignes)
            v.push_back (l.get());
    }
    else if (p == 4)
    {
        for (auto& l : interactions)
            v.push_back (l.get());
        v.push_back (&interactionsUsine);
    }
    else
        v = { &canal, &canalCmd, &bus, &ecoute, &grilleSource, &quantif };
    return v;
}

void PluginEditor::placerPage (int pageIci, juce::Rectangle<int> bas)
{
    const bool etroit = bas.getWidth() < 600; // la fenetre de droite

    if (pageIci == 3)
    {
        auto z = bas.reduced (m::gap);
        z.removeFromTop (18);
        if (etroit)
        {
            // 0.16 : a droite, le titre sur sa ligne, les trois reglages de la phrase sur deux lignes
            muterPhrase.setBounds (z.removeFromTop (30).removeFromRight (26).withSizeKeepingCentre (26, 22));
            const int wc = (z.getWidth() - m::gap) / 2;
            for (size_t k = 0; k < cellulesPhrase.size(); ++k)
                cellulesPhrase[k]->setBounds (z.getX() + (int) (k % 2) * (wc + m::gap), z.getY() + (int) (k / 2) * (Cellule::hauteur + 4), wc, Cellule::hauteur);
            z.removeFromTop (2 * (Cellule::hauteur + 4) + 6);
        }
        else
        {
            auto lp = z.removeFromTop (Cellule::hauteur);
            lp.removeFromLeft (150); // le titre « Courbe de phrase »
            for (auto& cp : cellulesPhrase)
            {
                cp->setBounds (lp.removeFromLeft (150));
                lp.removeFromLeft (m::gap);
            }
            muterPhrase.setBounds (lp.removeFromLeft (26).withSizeKeepingCentre (26, 22));
            z.removeFromTop (10);
        }
        auto boutons = z.removeFromBottom (m::row);
        muterCourbes.setBounds (boutons.removeFromLeft (190));
        moinsCourbe.setBounds (boutons.removeFromRight (110));
        boutons.removeFromRight (6);
        plusCourbe.setBounds (boutons.removeFromRight (110));
        z.removeFromBottom (m::gap);
        const int hl = etroit ? 72 : 40; // a droite, une courbe sur deux lignes
        for (int c = 0; c < (int) lignes.size(); ++c)
        {
            auto& l = *lignes[(size_t) c];
            // plus de place : posee sous la fenetre, la boucle de debord de resized() la cache (et la rend ensuite)
            if (z.getHeight() < hl)
                l.setBounds (z.getX(), bas.getBottom() + 4, z.getWidth(), hl);
            else
                l.setBounds (z.removeFromTop (hl).reduced (0, 3));
        }
        return;
    }

    if (pageIci == 0)
    {
        auto z = bas.reduced (m::gap);
        boutonAvance.setBounds (z.removeFromTop (18).withTrimmedRight (26).removeFromRight (110).withSizeKeepingCentre (110, 20)); // le « i » a sa droite
        z.removeFromTop (10);
        if (etroit)
        {
            // 0.16 : a droite, les deux pads cote a cote, puis la Vie en trois groupes de deux colonnes
            const int cote = juce::jmin (120, (z.getWidth() - m::gap) / 2);
            auto lp = z.removeFromTop (cote);
            padEnergieVie.setBounds (lp.removeFromLeft ((lp.getWidth() - m::gap) / 2));
            lp.removeFromLeft (m::gap);
            padRegistreClave.setBounds (lp);
            z.removeFromTop (m::gap);
            static const int groupesE[3][2] = { { 0, 4 }, { 4, 3 }, { 7, 2 } };
            const int w = (z.getWidth() - 8) / 2;
            for (int gI = 0; gI < 3; ++gI)
            {
                zonesVie[(size_t) gI] = z.removeFromTop (16);
                z.removeFromTop (4);
                const int rangs = (groupesE[gI][1] + 1) / 2;
                for (int k = 0; k < groupesE[gI][1]; ++k)
                {
                    const size_t idx = (size_t) (groupesE[gI][0] + k);
                    if (idx < cellulesVie.size())
                        cellulesVie[idx]->setBounds (z.getX() + (k % 2) * (w + 8), z.getY() + (k / 2) * (Cellule::hauteur + 16), w, Cellule::hauteur);
                }
                z.removeFromTop (rangs * (Cellule::hauteur + 16));
            }
            zoneResumeAvance = {};
            return;
        }
        // Deux pads XY carres-ish a gauche, la Vie en trois groupes a droite
        const int cote = juce::jmin (z.getHeight(), 190, z.getWidth() / 5);
        padEnergieVie.setBounds (z.removeFromLeft (cote + 20).withHeight (cote));
        z.removeFromLeft (m::gap);
        padRegistreClave.setBounds (z.removeFromLeft (cote + 20).withHeight (cote));
        z.removeFromLeft (m::gap * 2);
        static const int groupes[3][2] = { { 0, 4 }, { 4, 3 }, { 7, 2 } }; // notes, toucher, plusieurs tours
        static const int poids[3] = { 2, 2, 1 };
        const int large = z.getWidth() - 2 * m::gap;
        for (int gI = 0; gI < 3; ++gI)
        {
            auto colonne = z.removeFromLeft (gI == 2 ? z.getWidth() : large * poids[gI] / 5);
            z.removeFromLeft (m::gap);
            zonesVie[(size_t) gI] = colonne.removeFromTop (18);
            colonne.removeFromTop (4);
            const int cols = gI == 2 ? 1 : 2;
            const int w = (colonne.getWidth() - (cols - 1) * 8) / cols;
            for (int k = 0; k < groupes[gI][1]; ++k)
            {
                const size_t idx = (size_t) (groupes[gI][0] + k);
                if (idx < cellulesVie.size())
                    cellulesVie[idx]->setBounds (colonne.getX() + (k % cols) * (w + 8), colonne.getY() + (k / cols) * (Cellule::hauteur + 18), w, Cellule::hauteur);
            }
        }
        zoneResumeAvance = {};
    }
    else if (pageIci == 4)
    {
        auto z = bas.reduced (m::gap);
        z.removeFromTop (18 + (etroit ? 34 : 22));
        for (auto& l : interactions) // a droite, un Orbiter suivi sur deux lignes (son menu de pistes)
            l->setBounds (z.removeFromTop (LigneInteraction::hauteur * (etroit && l->suitUnOrbiter() ? 2 : 1)));
        z.removeFromTop (8);
        interactionsUsine.setBounds (z.removeFromTop (m::row).removeFromRight (180));
    }
    else if (pageIci == 2)
    {
        // 0.16 : a droite, les memoires au-dessus du preset du synthe (cases sur 4 colonnes)
        const int colonnes = etroit ? 4 : 8;
        zoneMemGauche = etroit ? bas.removeFromTop (18 + m::row + m::gap + 4 * (m::row + 2 + 6) + hauteurAvant + 2 * m::gap) : bas.removeFromLeft (bas.getWidth() / 2);
        bas.removeFromLeft (etroit ? 0 : m::gap);
        bas.removeFromTop (etroit ? m::gap : 0);
        zoneMemDroite = bas;
        auto gauche = zoneMemGauche.reduced (m::gap);
        auto droite = bas.reduced (m::gap);
        {
            // 0.16 : « Avant », les 8 dernieres idees, sous les cases
            auto za = gauche.removeFromBottom (hauteurAvant);
            zoneAvant = za.removeFromTop (16);
            za.removeFromTop (4);
            avant.setBounds (za);
        }
        gauche.removeFromTop (18);
        droite.removeFromTop (18);
        auto r1 = gauche.removeFromTop (m::row);
        galaxie.setBounds (r1.removeFromLeft (etroit ? 112 : 160));
        gauche.removeFromTop (m::gap);
        const int rangees = 16 / colonnes;
        grilleMem.setBounds (gauche.withHeight (juce::jmin (gauche.getHeight(), rangees * 40 + (rangees - 1) * 6)));
        // Patterns : sous le Program Change, a droite
        const int hk = etroit ? m::knobHeight - 24 : m::knobHeight; // a droite : des potards un peu plus bas, des patterns lisibles
        auto pat = droite.withTrimmedTop (m::row + 4 + hk + m::gap + 18);
        zonePatterns = pat.withTrimmedTop (-18);
        const int hp = juce::jmin (m::row, (pat.getHeight() - 4 * (rangees - 1)) / rangees);
        for (int rangee = 0; rangee < rangees; ++rangee)
        {
            auto r = pat.removeFromTop (hp);
            const int wc = (r.getWidth() - (colonnes - 1) * 4) / colonnes;
            for (int c = 0; c < colonnes; ++c)
            {
                patternsB[(size_t) (rangee * colonnes + c)].setBounds (r.removeFromLeft (wc));
                r.removeFromLeft (4);
            }
            pat.removeFromTop (4);
        }
        auto t = droite.removeFromTop (m::row);
        pc.setBounds (t.removeFromLeft (t.getWidth() * 3 / 5));
        sel.setBounds (t);
        droite.removeFromTop (4);
        auto knobs = droite.removeFromTop (hk);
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
        z.removeFromTop (18 + 14);
        auto knobs = z.removeFromTop (m::knobHeight);
        for (auto* k : { &canal, &canalCmd, &bus })
        {
            k->setBounds (knobs.removeFromLeft (m::knobWidth));
            knobs.removeFromLeft (m::gap);
        }
        ecoute.setBounds (knobs.removeFromLeft (120).withSizeKeepingCentre (120, m::row));
        knobs.removeFromLeft (m::gap);
        grilleSource.setBounds (knobs.removeFromLeft (juce::jmin (150, knobs.getWidth())).withSizeKeepingCentre (juce::jmin (150, knobs.getWidth()), m::row));
        knobs.removeFromLeft (m::gap * 2);
        quantif.setBounds (knobs.removeFromLeft (juce::jmin (150, knobs.getWidth())).withSizeKeepingCentre (juce::jmin (150, knobs.getWidth()), m::row));
    }
}
