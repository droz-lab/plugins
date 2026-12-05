#include "PluginEditor.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace
{
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;

juce::String utf8 (const char* texte) { return juce::String::fromUTF8 (texte); }
juce::String utf8 (const std::string& texte) { return juce::String::fromUTF8 (texte.c_str()); }

int valeur (const PluginProcessor& p, const char* id)
{
    return juce::roundToInt (p.apvts.getRawParameterValue (id)->load());
}

constexpr int suggestionsMax = 8; // en tete du selecteur

// Portee de percussion (etape V, PALIER-4.md 4.2 et 7.2) : cinq lignes, de haut en bas cymbales (crash, ride),
// charley (ferme, ouvert, au pied), toms, caisse claire (et cercle, clap), kick. Une tete par frappe a sa date dans sa
// case : en croix pour les cymbales et le charley (un rond pour le charley ouvert), pleine pour les peaux ; une note
// fantome plus petite et grise. Rang de ligne -1 : instrument inconnu (pas dessine).
int ligneDePercussion (int note) noexcept
{
    switch (note)
    {
        case 49: case 57: case 51: case 59: return 0;
        case 42: case 44: case 46: return 1;
        case 41: case 43: case 45: case 47: case 48: case 50: return 2;
        case 37: case 38: case 39: case 40: return 3;
        case 35: case 36: return 4;
        default: return -1;
    }
}

const char* nomDuRole (int partie)
{
    switch (partie)
    {
        case compost_plugin::partieBasse: return "la basse";
        case compost_plugin::partieArpege: return "l'arpège";
        case compost_plugin::partieMelodie: return "la mélodie";
        case compost_plugin::partieBatterie: return "la batterie";
        default: return "les accords";
    }
}

// Une probabilite en pourcentage entier ; une part non nulle qui s'arrondirait a 0 s'ecrit "< 1 %".
juce::String pourcent (double p)
{
    const int n = juce::roundToInt (p * 100.0);
    return (n == 0 && p > 0.0) ? juce::String ("< 1 %") : juce::String (n) + " %";
}
}

//==============================================================================
namespace
{
const char* nomDePortee (int role)
{
    switch (role)
    {
        case compost_plugin::partieBasse: return "Basse";
        case compost_plugin::partieArpege: return "Arp\xc3\xa8ge";
        case compost_plugin::partieMelodie: return "M\xc3\xa9lodie";
        case compost_plugin::partieBatterie: return "Batterie";
        default: return "Accords";
    }
}
constexpr int toutesLesPortees = (1 << compost_plugin::nbRoles) - 1;
constexpr float hauteurNoms = 15.0f; // bande des noms de notes au-dessus d'une portee peu dense
} // namespace

void BoutonSon::paintButton (juce::Graphics& g, bool survole, bool)
{
    // Haut-parleur dans un carre de 20 : corps, pavillon, deux ondes ; muet : eteint (line) et barre.
    const bool muet = getToggleState();
    const auto zone = getLocalBounds().toFloat().withSizeKeepingCentre (20.0f, 20.0f);
    const auto t = juce::AffineTransform::translation (zone.getX(), zone.getY());
    juce::Path corps;
    corps.startNewSubPath (3.0f, 7.5f);
    corps.lineTo (6.5f, 7.5f);
    corps.lineTo (11.0f, 3.5f);
    corps.lineTo (11.0f, 16.5f);
    corps.lineTo (6.5f, 12.5f);
    corps.lineTo (3.0f, 12.5f);
    corps.closeSubPath();
    const auto couleur = (muet ? c::line : (survole ? c::text : c::dim)).withMultipliedAlpha (isEnabled() ? 1.0f : 0.35f);
    g.setColour (muet && survole ? c::dim : couleur);
    g.fillPath (corps, t);
    if (! muet)
    {
        juce::Path ondes;
        ondes.addCentredArc (11.0f, 10.0f, 3.0f, 3.0f, 0.0f, 0.5f, 2.64f, true);
        ondes.addCentredArc (11.0f, 10.0f, 6.0f, 6.0f, 0.0f, 0.5f, 2.64f, true);
        g.strokePath (ondes, juce::PathStrokeType (1.5f), t);
    }
    else
    {
        g.setColour (c::dim.withMultipliedAlpha (isEnabled() ? 1.0f : 0.35f));
        g.drawLine (zone.getX() + 13.0f, zone.getY() + 6.5f, zone.getX() + 19.0f, zone.getY() + 13.5f, 1.5f);
        g.drawLine (zone.getX() + 19.0f, zone.getY() + 6.5f, zone.getX() + 13.0f, zone.getY() + 13.5f, 1.5f);
    }
}

Cycle::Cycle (PluginProcessor& p) : processor (p)
{
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        auto& son = muets[static_cast<size_t> (r)];
        son.setTooltip (utf8 ("Muet : fait taire ") + utf8 (nomDuRole (r))
                        + utf8 (" sur toutes les pistes qui jouent ce rôle (le haut-parleur est barré). Automatisable et mappable en "
                                "pad (paramètre Muet). Défaut : le rôle joue."));
        addChildComponent (son);
        attachesMuets.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, PluginProcessor::idsMuets[r], son));
        auto& x = retraits[static_cast<size_t> (r)];
        x.setButtonText ("x");
        x.setTooltip (utf8 ("Retire cette portée : le rôle ne joue plus, ses réglages sont gardés. « + Ajouter un rôle » la remet."));
        x.onClick = [this, r] { retirer (r); };
        addChildComponent (x);
    }
    ajout.setButtonText (utf8 ("+ Ajouter un rôle"));
    ajout.setTooltip (utf8 ("Remet la portée d'un rôle retiré (Accords, Basse, Arpège, Mélodie, Batterie) : il rejoue, avec ses réglages."));
    ajout.onClick = [this]
    {
        const auto absents = rolesAbsents();
        if (absents.empty())
            return;
        juce::PopupMenu menu;
        menu.setLookAndFeel (&getLookAndFeel());
        for (const int r : absents)
            menu.addItem (r + 1, utf8 (nomDePortee (r)));
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ajout),
                            [garde = juce::Component::SafePointer<Cycle> (this)] (int choisi)
                            {
                                if (garde != nullptr && choisi > 0)
                                    garde->ajouter (choisi - 1);
                            });
    };
    addChildComponent (ajout);
    annuler.setButtonText (utf8 ("Annuler la note"));
    annuler.setTooltip (utf8 ("Revient aux notes imposées d'avant le dernier changement."));
    annuler.onClick = [this]
    {
        if (processor.annulerNote())
        {
            messageNote = utf8 ("Note annulée : la conduite d'avant revient.");
            messageJusqua = juce::Time::getMillisecondCounterHiRes() + 4000.0;
        }
        actualiser();
        repaint();
    };
    addChildComponent (annuler);
}

Cycle::~Cycle() = default;

int Cycle::accordsDuCycle (const compost_plugin::Table& t) const
{
    // La longueur du cycle de la table affichee (pas le reglage courant : la table peut avoir du retard sur lui, ou
    // rester celle d'avant si la composition a echoue).
    return juce::jlimit (1, compost_plugin::accordsMax, t.accords > 0 ? t.accords : valeur (processor, "accords"));
}
bool Cycle::chef() const { return valeur (processor, "mode") == 0; }

const juce::String& Cycle::affiche (const compost_plugin::Table& t, int k)
{
    const int moderne = valeur (processor, "chiffrage");
    if (moderne != vusModerne || t.gamme != vusGamme || std::memcmp (vusChiffrages, t.chiffrages, sizeof (vusChiffrages)) != 0)
    {
        vusModerne = moderne;
        vusGamme = t.gamme;
        std::memcpy (vusChiffrages, t.chiffrages, sizeof (vusChiffrages));
        for (int i = 0; i < compost_plugin::casesMax; ++i)
        {
            const std::string classique (t.chiffrages[i], ::strnlen (t.chiffrages[i], compost_plugin::chiffrageMax));
            textes[i] = utf8 (compost_plugin::chiffrageAffiche (compost_plugin::baseEmbarquee(), t.gamme, classique, moderne == 1));
        }
    }
    return textes[juce::jlimit (0, compost_plugin::casesMax - 1, k)];
}

void Cycle::rafraichir (const compost_plugin::Table& t)
{
    const int communes = valeur (processor, "communes") + 2 * valeur (processor, "communes_basse");
    const double mesure = processor.vuMesureNoires.load();
    if (lignesPretes && t.numero == numeroVu && communes == communesVues && mesure == mesureVue && t.cases == casesVues)
        return;
    numeroVu = t.numero;
    communesVues = communes;
    mesureVue = mesure;
    casesVues = t.cases;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        lignes[static_cast<size_t> (r)] = compost_plugin::portee::ligneJouee (t, r, processor.tenirCommunes (r), mesure);
    lignesPretes = true;
}

const compost_plugin::portee::LigneJouee& Cycle::ligne (int role, const compost_plugin::Table& t)
{
    rafraichir (t);
    return lignes[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))];
}

Cycle::Geometrie Cycle::geometrie (const compost_plugin::Table& t)
{
    namespace pt = compost_plugin::portee;
    rafraichir (t);
    Geometrie g;
    g.zone = getLocalBounds().toFloat().reduced (1.0f).reduced (static_cast<float> (m::gap), static_cast<float> (m::gap) * 0.5f);
    auto reste = g.zone;
    g.chiffrages = reste.removeFromTop (hauteurChiffrages);
    const int posees = processor.porteesAffichees();
    if (chef() && posees != toutesLesPortees)
        reste.removeFromBottom (hauteurAjout);
    const int cases = juce::jlimit (1, compost_plugin::casesMax, t.cases);
    for (int k = 0; k < compost_plugin::casesMax; ++k)
    {
        const int debut = k - compost_plugin::suiteDe (t, k);
        g.debutAccord[static_cast<size_t> (k)] = static_cast<std::int8_t> (debut);
        g.casesAccord[static_cast<size_t> (k)] = static_cast<std::int8_t> (juce::jlimit (1, compost_plugin::casesMax, juce::jmin (compost_plugin::longueurDe (t, k), cases - debut)));
    }

    // Ce qu'il faut a chaque portee : en pas (demi-interlignes) de la note la plus basse a la plus haute, deux pas de
    // marge de chaque cote ; une bande pour les noms des notes quand la portee est peu dense ; la batterie a ses cinq
    // lignes plus ecartees (leurs noms a gauche se lisent).
    struct Besoin { int haut = 0, bas = 0; bool noms = false; };
    std::array<Besoin, compost_plugin::nbRoles> besoins {};
    int totalPas = 0, nbBatterie = 0;
    float fixe = 0.0f;
    for (const int role : ordre)
    {
        if ((posees & (1 << role)) == 0)
            continue;
        auto& r = g.rangees[static_cast<size_t> (g.n)];
        r.role = role;
        if (role == compost_plugin::partieBatterie)
            ++nbBatterie;
        else
        {
            const auto& l = lignes[static_cast<size_t> (role)];
            r.cleDeFa = l.valide ? l.cleDeFa : role == compost_plugin::partieBasse;
            auto& b = besoins[static_cast<size_t> (g.n)];
            b.haut = pt::pasLigneHaute (r.cleDeFa) + 1;
            b.bas = pt::pasLigneBasse (r.cleDeFa) - 1;
            if (l.valide)
            {
                b.haut = juce::jmax (b.haut, l.pasMax);
                b.bas = juce::jmin (b.bas, l.pasMin);
                b.noms = l.attaques <= cases && cases <= compost_plugin::accordsMax;
            }
            totalPas += b.haut - b.bas + 4;
            fixe += b.noms ? hauteurNoms : 0.0f;
        }
        ++g.n;
    }
    if (g.n == 0)
        return g;
    const float pourBatterie = nbBatterie > 0 ? juce::jmin (84.0f, juce::jmax (68.0f, reste.getHeight() / static_cast<float> (g.n))) : 0.0f;
    g.interligne = totalPas > 0 ? juce::jlimit (3.5f, 8.0f, 2.0f * (reste.getHeight() - fixe - pourBatterie) / static_cast<float> (totalPas)) : 6.0f;
    const float demi = g.interligne * 0.5f;
    float pris = pourBatterie + fixe;
    for (int i = 0; i < g.n; ++i)
        if (g.rangees[static_cast<size_t> (i)].role != compost_plugin::partieBatterie)
            pris += static_cast<float> (besoins[static_cast<size_t> (i)].haut - besoins[static_cast<size_t> (i)].bas + 4) * demi;
    const float marge = juce::jmax (0.0f, (reste.getHeight() - pris) / static_cast<float> (g.n)); // le reste, partage
    float y = reste.getY();
    for (int i = 0; i < g.n; ++i)
    {
        auto& r = g.rangees[static_cast<size_t> (i)];
        const auto& b = besoins[static_cast<size_t> (i)];
        if (r.role == compost_plugin::partieBatterie)
        {
            const float h = pourBatterie + marge;
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), h };
            r.ecart = juce::jlimit (13.0f, 18.0f, (h - 16.0f) / 4.0f);
            r.yDoCentral = y + (h - 4.0f * r.ecart) * 0.5f;
        }
        else
        {
            const float h = static_cast<float> (b.haut - b.bas + 4) * demi + (b.noms ? hauteurNoms : 0.0f) + marge;
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), h };
            r.yDoCentral = y + marge * 0.5f + (b.noms ? hauteurNoms : 0.0f) + static_cast<float> (b.haut + 2) * demi;
        }
        y = r.zone.getBottom();
    }
    const int quintes = t.orthographiee ? t.quintes : 0;
    g.xPortees = g.zone.getX() + largeurNoms;
    // La batterie ecrit le nom de ses lignes a la place de la cle : il leur faut leur largeur meme a petit interligne.
    g.xCases = g.xPortees + juce::jmax (pt::largeurDebut (quintes, g.interligne), nbBatterie > 0 ? 46.0f : 0.0f);
    g.largeurCase = (g.zone.getRight() - g.xCases) / static_cast<float> (cases);
    return g;
}

float Cycle::xNote (const Geometrie& g, float debutCases) const noexcept
{
    // La tete commence un peu apres la date : la place de l'alteration, sans mordre sur la barre.
    return g.xCases + debutCases * g.largeurCase + 1.5f * g.interligne;
}

juce::Rectangle<float> Cycle::boite (int k, const Geometrie& g) const
{
    // Etape Y : la boite d'un accord couvre toutes ses cases (un accord de 2 mesures sur une grille d'une mesure).
    const bool dedans = k >= 0 && k < compost_plugin::casesMax;
    const int debut = dedans ? g.debutAccord[static_cast<size_t> (k)] : k;
    const int n = dedans ? juce::jmax (1, static_cast<int> (g.casesAccord[static_cast<size_t> (k)])) : 1;
    const float bas = g.n > 0 ? g.rangees[static_cast<size_t> (g.n - 1)].zone.getBottom() : g.zone.getBottom();
    return juce::Rectangle<float> (g.xCases + g.largeurCase * static_cast<float> (debut), g.chiffrages.getY(), g.largeurCase * static_cast<float> (n),
                                   bas - g.chiffrages.getY())
        .reduced (2.0f, 0.0f);
}

int Cycle::caseSous (juce::Point<float> position) const
{
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return -1;
    const auto g = const_cast<Cycle*> (this)->geometrie (table);
    for (int k = 0; k < table.cases; ++k)
        if (boite (k, g).contains (position))
            return compost_plugin::caseDuCycle (table, k);
    return -1;
}

int Cycle::roleSous (juce::Point<float> position) const
{
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return -1;
    const auto g = const_cast<Cycle*> (this)->geometrie (table);
    for (int i = 0; i < g.n; ++i)
        if (g.rangees[static_cast<size_t> (i)].zone.contains (position))
            return g.rangees[static_cast<size_t> (i)].role;
    return -1;
}

std::vector<int> Cycle::rolesAbsents() const
{
    std::vector<int> absents;
    const int posees = processor.porteesAffichees();
    for (const int role : ordre)
        if ((posees & (1 << role)) == 0)
            absents.push_back (role);
    return absents;
}

void Cycle::ajouter (int role)
{
    if (! chef())
        return;
    processor.poserPortee (role, true);
    actualiser();
    repaint();
}

void Cycle::retirer (int role)
{
    // Sur un chef seulement, et jamais la derniere portee. La portee du role de la piste retiree : la piste prend le
    // role de la premiere portee qui reste (on ne regle pas un role qu'on ne voit plus).
    const int posees = processor.porteesAffichees();
    if (! chef() || (posees & ~(1 << role)) == 0)
        return;
    processor.poserPortee (role, false);
    if (processor.roleDeLaPiste() == role)
        for (const int autre : ordre)
            if (autre != role && (posees & (1 << autre)) != 0)
            {
                processor.choisirRole (autre);
                break;
            }
    actualiser();
    repaint();
}

void Cycle::actualiser()
{
    processor.rafraichirTableAffichee(); // etape AA : copie seulement si la table a change (minuterie, dessin, gestes finis)
    const auto& table = processor.tableAffichee();
    const int posees = processor.porteesAffichees();
    const int mode = valeur (processor, "mode");
    {
        // Etape Z : Annuler, en haut a gauche (au-dessus des noms des portees), quand il y a quelque chose a annuler.
        const bool montrer = mode == 0 && processor.peutAnnulerNote();
        if (montrer != annuler.isVisible())
            annuler.setVisible (montrer);
        const auto zone = getLocalBounds().toFloat().reduced (1.0f).reduced (static_cast<float> (m::gap), static_cast<float> (m::gap) * 0.5f);
        annuler.setBounds (juce::roundToInt (zone.getX()), juce::roundToInt (zone.getY()) + 4, 132, 22);
    }
    if (posees == porteesVues && mode == modeVu && getLocalBounds() == boundsVus && table.numero == numeroPlace && lignesPretes
        && table.numero == numeroVu && valeur (processor, "communes") + 2 * valeur (processor, "communes_basse") == communesVues)
        return;
    porteesVues = posees;
    modeVu = mode;
    boundsVus = getLocalBounds();
    numeroPlace = table.numero;
    const bool estChef = mode == 0;
    const bool vide = table.cases <= 0 || table.cases > compost_plugin::casesMax;
    const auto g = vide ? Geometrie {} : geometrie (table);
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        const auto* rangee = g.rangeeDe (r);
        auto& son = muets[static_cast<size_t> (r)];
        auto& x = retraits[static_cast<size_t> (r)];
        son.setVisible (rangee != nullptr);
        x.setVisible (rangee != nullptr && estChef && g.n > 1);
        if (rangee == nullptr)
            continue;
        const int cy = juce::roundToInt (rangee->zone.getCentreY());
        const int x0 = juce::roundToInt (rangee->zone.getX());
        son.setBounds (x0 + 92, cy - 11, 24, 22);
        x.setBounds (x0 + 120, cy - 10, 20, 20);
    }
    const bool manque = estChef && ! vide && posees != toutesLesPortees;
    ajout.setVisible (manque);
    if (manque)
        ajout.setBounds (juce::roundToInt (g.zone.getX()),
                         g.n > 0 ? juce::roundToInt (g.rangees[static_cast<size_t> (g.n - 1)].zone.getBottom()) + 4 : juce::roundToInt (g.chiffrages.getBottom()) + 4,
                         150, 22);
}

juce::String Cycle::aideDeCase (int k)
{
    const auto& table = processor.tableAffichee();
    if (k < 0 || k >= table.cases || k >= compost_plugin::casesMax)
        return utf8 ("La partition : une portée par rôle, ce que chacun joue sur le cycle (un trait = la durée de la note). Clic sur "
                     "une portée ou son nom : cette piste joue ce rôle. Clic sur une case : l'entendre et choisir son accord ; "
                     "clic sur un chiffrage : pareil, sans changer de rôle ; clic sur une note : l'entendre seule.");
    juce::String t;
    t << utf8 ("Case ") << juce::String (compost_plugin::caseDuCycle (table, k) + 1) << " : " << affiche (table, k);
    if (table.orthographiee)
    {
        static const char* voix[compost_plugin::voixTable] = { "basse", "t\xc3\xa9nor", "alto", "soprano" };
        t << ". ";
        for (int v = compost_plugin::voixTable - 1; v >= 0; --v)
            t << utf8 (voix[v]) << " " << compost_plugin::portee::nom (table.lettres[k][v], table.alterations[k][v])
              << juce::String (table.octaves[k][v] - 1) << (v > 0 ? ", " : "");
        t << utf8 (" (octaves à la française : La3 = 440 Hz)");
    }
    if (chef())
    {
        const bool imposee = processor.casesSaisies()[static_cast<size_t> (compost_plugin::caseDuCycle (table, k))][0] != 0;
        t << (imposee ? utf8 (". Accord gardé (carré orange)") : utf8 (". Accord libre, tiré par la progression"))
          << utf8 (". Clic : l'entendre et choisir son accord dans le bandeau dessous (ou y glisser un accord) ; clic sur une note : l'entendre seule ; "
                   "glisser une note des Accords vers le haut ou le bas : elle prend un autre son de l'accord et s'impose (cerclée d'orange), "
                   "la conduite se refait autour ; double-clic sur une note cerclée : la libérer.");
    }
    return t;
}

juce::String Cycle::accordGlisse (const juce::var& description)
{
    const auto texte = description.toString();
    return texte.startsWith (prefixeAccord) ? texte.fromFirstOccurrenceOf (prefixeAccord, false, false) : juce::String();
}

bool Cycle::isInterestedInDragSource (const SourceDetails& d)
{
    return chef() && isEnabled() && accordGlisse (d.description).isNotEmpty();
}

void Cycle::itemDragMove (const SourceDetails& d)
{
    const int k = caseSous (d.localPosition.toFloat());
    if (k != visee)
    {
        visee = k;
        repaint();
    }
}

void Cycle::itemDragExit (const SourceDetails&)
{
    visee = -1;
    repaint();
}

void Cycle::itemDropped (const SourceDetails& d)
{
    const int k = caseSous (d.localPosition.toFloat());
    visee = -1;
    repaint();
    if (const auto chiffrage = accordGlisse (d.description); k >= 0 && chiffrage.isNotEmpty() && chef() && depot != nullptr)
        depot (k, chiffrage);
}

void Cycle::mouseMove (const juce::MouseEvent& e)
{
    const auto& table = processor.tableAffichee();
    int k = -1, role = -1;
    bool surNom = false;
    if (table.cases > 0 && table.cases <= compost_plugin::casesMax)
    {
        const auto g = geometrie (table);
        for (int i = 0; i < table.cases; ++i)
            if (boite (i, g).contains (e.position))
                k = i;
        for (int i = 0; i < g.n; ++i)
            if (g.rangees[static_cast<size_t> (i)].zone.contains (e.position))
                role = g.rangees[static_cast<size_t> (i)].role;
        surNom = role >= 0 && e.position.x < g.xCases;
    }
    if (k != survolee || role != roleSurvole)
    {
        survolee = k;
        roleSurvole = role;
        if (surNom)
            setTooltip (utf8 ("Portée ") + utf8 (nomDePortee (role)) + utf8 (" : clic pour que cette piste joue ce rôle (ses autres réglages s'affichent en bas, sous les motifs)."));
        else
            setTooltip (aideDeCase (k));
        setMouseCursor ((k >= 0 || role >= 0) && isEnabled() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void Cycle::mouseExit (const juce::MouseEvent&)
{
    survolee = -1;
    roleSurvole = -1;
    repaint();
}

namespace
{
// Etape Z : les voix imposees (case de la table, voix) que montre la note "n" de la portee Accords. La portee fusionne les
// notes communes tenues d'un accord au suivant et les unissons (une seule tete) : on regarde toutes les cases que la
// note couvre et toutes les voix a sa hauteur.
std::vector<std::pair<int, int>> imposeesSous (const compost_plugin::Table& t, const compost_plugin::portee::NoteJouee& n)
{
    std::vector<std::pair<int, int>> v;
    const int k0 = juce::jlimit (0, juce::jmax (0, t.cases - 1), static_cast<int> (n.debut + 1.0e-4f));
    const int k1 = juce::jlimit (k0, juce::jmax (0, t.cases - 1), static_cast<int> (std::ceil (n.fin - 1.0e-4f)) - 1);
    for (int k = k0; k <= k1 && k < compost_plugin::casesMax; ++k)
        for (int voix = 1; voix < compost_plugin::voixTable; ++voix)
            if ((t.imposees[k] & (1u << voix)) != 0 && t.hauteurs[k][voix] == n.hauteur)
                v.emplace_back (k, voix);
    return v;
}
}

int Cycle::cibleSous (const compost_plugin::Table& table, const Geometrie& geo, int k, int hauteur, float y) const
{
    // Les sons de l'accord (classes des quatre voix de la case), de part et d'autre de la note prise, sur une octave et
    // demie : celui dont la tete serait la plus proche de "y" (orthographe simple dans l'armature, comme les notes
    // entrantes).
    const auto* rangee = geo.rangeeDe (compost_plugin::partieAccords);
    if (rangee == nullptr || k < 0 || k >= table.cases || k >= compost_plugin::casesMax)
        return hauteur;
    const auto mise = compost_plugin::portee::miseSeule (geo.interligne, rangee->yDoCentral);
    const int quintes = table.orthographiee ? table.quintes : 0;
    int meilleure = hauteur;
    float ecart = std::abs (mise.y (compost_plugin::portee::noteEntrante (hauteur, quintes).pas, false) - y);
    for (int h = juce::jmax (1, hauteur - 18); h <= juce::jmin (127, hauteur + 18); ++h)
    {
        bool dans = false;
        for (int v = 0; v < compost_plugin::voixTable; ++v)
            dans = dans || (table.hauteurs[k][v] - h) % 12 == 0;
        if (! dans || h == hauteur)
            continue;
        const float d = std::abs (mise.y (compost_plugin::portee::noteEntrante (h, quintes).pas, false) - y);
        if (d < ecart - 0.5f)
        {
            ecart = d;
            meilleure = h;
        }
    }
    return meilleure;
}

bool Cycle::deposerNote (int k, int voix, int hauteur)
{
    const auto& table = processor.tableAffichee();
    if (k < 0 || k >= table.cases || k >= compost_plugin::casesMax)
        return false;
    juce::String erreur;
    const bool ok = processor.imposerNote (compost_plugin::caseDuCycle (table, k), voix, hauteur, erreur);
    const auto nom = [&] (int h)
    {
        const auto n = compost_plugin::portee::noteEntrante (h, table.orthographiee ? table.quintes : 0);
        return compost_plugin::portee::nom (n.lettre, n.alteration, n.octave);
    };
    messageNote = ok ? nom (hauteur) + utf8 (" imposé : la conduite se refait autour (double-clic sur la note : la libérer).")
                     : utf8 ("Impossible d'imposer ") + nom (hauteur) + " : " + erreur;
    messageJusqua = juce::Time::getMillisecondCounterHiRes() + (ok ? 4000.0 : 9000.0);
    actualiser();
    repaint();
    return ok;
}

void Cycle::mouseDown (const juce::MouseEvent& e)
{
    prise = {};
    if (! chef() || ! isEnabled())
        return;
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return;
    const auto g = geometrie (table);
    const auto* rangee = g.rangeeDe (compost_plugin::partieAccords);
    if (rangee == nullptr || ! rangee->zone.contains (e.position) || e.position.x < g.xCases)
        return;
    const auto mise = compost_plugin::portee::miseSeule (g.interligne, rangee->yDoCentral);
    // De la fin vers le debut : a deux tetes l'une sur l'autre, celle dessinee par-dessus. Une tete fusionnee (unisson)
    // porte la voix la plus grave : on prend la plus haute des voix d'accord a cette hauteur dans sa case.
    const auto& notes = lignes[compost_plugin::partieAccords].notes;
    for (auto it = notes.rbegin(); it != notes.rend(); ++it)
    {
        const auto& n = *it;
        if (! compost_plugin::portee::boiteNoteJouee (xNote (g, n.debut), mise, n).contains (e.position))
            continue;
        const int k = juce::jlimit (0, table.cases - 1, static_cast<int> (n.debut + 1.0e-4f));
        int voix = -1;
        for (int v = compost_plugin::voixTable - 1; v >= 1 && voix < 0; --v)
            if (table.hauteurs[k][v] == n.hauteur)
                voix = v;
        if (voix < 0)
            continue;
        prise.k = k;
        prise.voix = voix;
        prise.hauteur = prise.cible = n.hauteur;
        prise.y0 = e.position.y;
        prise.numero = table.numero;
        return;
    }
}

void Cycle::mouseDrag (const juce::MouseEvent& e)
{
    if (prise.k < 0)
        return;
    if (! prise.glisse && std::abs (e.position.y - prise.y0) < 3.0f)
        return;
    prise.glisse = true;
    const auto& table = processor.tableAffichee();
    const int cible = cibleSous (table, geometrie (table), prise.k, prise.hauteur, e.position.y);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    if (cible != prise.cible)
    {
        prise.cible = cible;
        processor.ecouterNote (prise.voix, cible); // on entend ou l'on va
    }
    repaint();
}

void Cycle::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! isEnabled())
        return;
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return;
    const auto g = geometrie (table);
    // Etape AA : un double-clic sur le nom d'une portee (a gauche des cases) : cette piste joue ce role.
    if (e.position.x < g.xCases)
    {
        for (int i = 0; i < g.n; ++i)
            if (const auto& r = g.rangees[static_cast<size_t> (i)]; r.zone.contains (e.position))
            {
                if (processor.roleDeLaPiste() != r.role)
                    processor.choisirRole (r.role);
                else
                    processor.afficherRole (-1);
                return;
            }
        return;
    }
    if (! chef())
        return;
    const auto* rangee = g.rangeeDe (compost_plugin::partieAccords);
    if (rangee == nullptr || ! rangee->zone.contains (e.position))
        return;
    const auto mise = compost_plugin::portee::miseSeule (g.interligne, rangee->yDoCentral);
    for (const auto& n : lignes[compost_plugin::partieAccords].notes)
    {
        const auto sous = imposeesSous (table, n);
        if (! sous.empty() && compost_plugin::portee::boiteNoteJouee (xNote (g, n.debut), mise, n).contains (e.position))
        {
            for (const auto& [k, v] : sous)
                processor.libererNote (compost_plugin::caseDuCycle (table, k), v);
            messageNote = utf8 ("Note libérée : la conduite se refait.");
            messageJusqua = juce::Time::getMillisecondCounterHiRes() + 4000.0;
            actualiser();
            repaint();
            return;
        }
    }
}

void Cycle::mouseUp (const juce::MouseEvent& e)
{
    if (prise.k >= 0 && prise.glisse)
    {
        const auto p = prise;
        prise = {};
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        if (processor.tableAffichee().numero != p.numero)
        {
            // Le chef a publie une autre table pendant le glisser : la case visee n'est peut-etre plus la meme.
            messageNote = utf8 ("Impossible : la partition a changé pendant le glisser, recommencer.");
            messageJusqua = juce::Time::getMillisecondCounterHiRes() + 6000.0;
        }
        else if (p.cible != p.hauteur)
            deposerNote (p.k, p.voix, p.cible);
        repaint();
        return;
    }
    prise = {};
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return;
    const auto g = geometrie (table);
    int k = -1;
    for (int i = 0; i < table.cases; ++i)
        if (boite (i, g).contains (e.position))
            k = i;
    const auto ouvrir = [&]
    {
        // On entend l'accord de la case (chef comme pupitre), puis, sur un chef, le selecteur s'ouvre.
        if (k < 0)
            return;
        processor.ecouter (table.hauteurs[k]);
        if (chef() && isEnabled() && clic != nullptr)
            clic (compost_plugin::caseDuCycle (table, k));
    };
    // Sur un chiffrage : la case, sans changer de role.
    if (g.chiffrages.contains (e.position))
    {
        ouvrir();
        return;
    }
    const Rangee* rangee = nullptr;
    for (int i = 0; i < g.n; ++i)
        if (g.rangees[static_cast<size_t> (i)].zone.contains (e.position))
            rangee = &g.rangees[static_cast<size_t> (i)];
    if (rangee == nullptr)
        return;
    // Sur une portee ou son nom : elle est affichee, ses reglages dans le cadre du bas (etape AA, question 1 du 05/12,
    // SUPPOSE a). Le role JOUE ne change pas : un double-clic sur le nom le change (mouseDoubleClick). Un pupitre ne
    // montre que sa portee (question 2) : un clic sur son nom ouvre le menu des roles (geste explicite).
    if (isEnabled() && chef())
        processor.afficherRole (rangee->role);
    else if (isEnabled() && e.position.x < g.xCases)
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&getLookAndFeel());
        menu.addSectionHeader (utf8 ("Cette piste joue"));
        for (const int r : ordre)
            menu.addItem (r + 1, utf8 (nomDePortee (r)), true, r == processor.roleDeLaPiste());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                            [garde = juce::Component::SafePointer<Cycle> (this)] (int choisi)
                            {
                                if (garde != nullptr && choisi > 0)
                                    garde->jouerRole (choisi - 1);
                            });
        return;
    }
    if (e.position.x < g.xCases)
        return;
    // Sur une tete de note : on entend cette note seule (rien d'autre).
    if (rangee->role != compost_plugin::partieBatterie)
    {
        const auto mise = compost_plugin::portee::miseSeule (g.interligne, rangee->yDoCentral);
        for (const auto& n : lignes[static_cast<size_t> (rangee->role)].notes)
            if (compost_plugin::portee::boiteNoteJouee (xNote (g, n.debut), mise, n).contains (e.position))
            {
                processor.ecouterNote (n.voix, n.hauteur);
                return;
            }
    }
    ouvrir();
}

void Cycle::jouerRole (int role)
{
    if (role >= 0 && role < compost_plugin::nbRoles && processor.roleDeLaPiste() != role)
        processor.choisirRole (role);
    actualiser();
    repaint();
}

void Cycle::dessinerBatterie (juce::Graphics& g, const compost_plugin::Table& table, const Geometrie& geo, const Rangee& rangee, int caseJouee,
                              juce::Colour clair, float alpha)
{
    // Portee de percussion : cinq lignes, de haut en bas cymbales, charley, toms, caisse claire, kick. Une tete par
    // frappe a sa date : en croix pour les cymbales et le charley (un rond pour le charley ouvert), pleine pour les
    // peaux ; une note fantome plus petite et grise.
    batterieDessinee = 0;
    const float y0 = rangee.yDoCentral, ecart = rangee.ecart;
    if (table.alerteBatterie[0] != 0 || table.nbBatterie <= 0)
    {
        g.setColour (c::dim.withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (13.0f));
        const auto texte = table.alerteBatterie[0] != 0 ? utf8 (table.alerteBatterie) : utf8 ("La batterie n'a aucune frappe dans ce cycle.");
        g.drawFittedText (texte, juce::Rectangle<float> (geo.xCases, rangee.zone.getY(), geo.zone.getRight() - geo.xCases, rangee.zone.getHeight()).toNearestInt(),
                          juce::Justification::centred, 2);
        return;
    }
    const auto matiere = c::dim.withMultipliedAlpha (0.6f * alpha);
    g.setColour (matiere);
    for (int l = 0; l < 5; ++l)
        g.fillRect (juce::Rectangle<float> (geo.xCases - 6.0f, y0 + static_cast<float> (l) * ecart - 0.5f, geo.zone.getRight() - geo.xCases + 6.0f, 1.0f));
    // Noms des lignes a la place de la cle (texte de 12 points, PALIER-4.md 4.11), a droite du haut-parleur.
    g.setColour (c::dim.withMultipliedAlpha (alpha));
    g.setFont (droz::ui::body (12.0f));
    static const char* const courts[] = { "Cymb.", "Charl.", "Toms", "Caisse", "Kick" };
    for (int l = 0; l < 5; ++l)
        g.drawText (utf8 (courts[l]), juce::Rectangle<float> (geo.xPortees - 4.0f, y0 + static_cast<float> (l) * ecart - 7.0f, geo.xCases - geo.xPortees - 6.0f, 14.0f),
                    juce::Justification::centredRight, false);
    // Barres de mesure : a chaque fin de mesure du cycle.
    const int parMesure = juce::jmax (1, table.accordsParMesure);
    g.setColour (matiere);
    for (int k = 0; k < table.cases; ++k)
        if ((k + 1) % parMesure == 0 || k + 1 == table.cases)
        {
            const float x = geo.xCases + geo.largeurCase * static_cast<float> (k + 1) - (k + 1 == table.cases ? 1.0f : 0.0f);
            g.fillRect (juce::Rectangle<float> (x - 0.5f, y0, 1.0f, 4.0f * ecart));
        }
    const float r = juce::jlimit (3.0f, 6.0f, ecart * 0.32f);
    for (const auto& note : lignes[compost_plugin::partieBatterie].notes)
    {
        const int l = ligneDePercussion (note.hauteur);
        if (l < 0)
            continue;
        const int k = juce::jlimit (0, table.cases - 1, static_cast<int> (note.debut));
        const float x = geo.xCases + note.debut * geo.largeurCase + r + 3.0f;
        const float y = y0 + static_cast<float> (l) * ecart;
        const bool fantome = note.force < compost::forceAttaque - 20;
        const float rr = fantome ? r * 0.65f : r;
        g.setColour ((k == caseJouee && alpha > 0.9f ? c::accent : (fantome ? c::dim : clair)).withMultipliedAlpha (alpha));
        if (l <= 1)
        {
            if (note.hauteur == 46) // charley ouvert : un rond
                g.drawEllipse (x - rr, y - rr, 2.0f * rr, 2.0f * rr, 1.5f);
            else
            {
                g.drawLine (x - rr, y - rr, x + rr, y + rr, 1.6f);
                g.drawLine (x - rr, y + rr, x + rr, y - rr, 1.6f);
            }
        }
        else
            g.fillEllipse (x - rr, y - rr * 0.8f, 2.0f * rr, 1.6f * rr);
        ++batterieDessinee;
    }
}

void Cycle::dessinerRole (juce::Graphics& g, const compost_plugin::Table& table, const Geometrie& geo, const Rangee& rangee, juce::Colour clair,
                          float alpha, double positionCases)
{
    namespace pt = compost_plugin::portee;
    const auto& l = lignes[static_cast<size_t> (rangee.role)];
    const auto mise = pt::miseSeule (geo.interligne, rangee.yDoCentral);
    const int quintes = table.orthographiee ? table.quintes : 0;
    const auto matiere = c::dim.withMultipliedAlpha (0.6f * alpha);
    pt::dessinerPorteeSeule (g, geo.xPortees, geo.zone.getRight(), mise, rangee.cleDeFa, matiere);
    pt::dessinerCleSeule (g, geo.xPortees, mise, rangee.cleDeFa, quintes, c::dim.withMultipliedAlpha (alpha));
    const int parMesure = juce::jmax (1, table.accordsParMesure);
    for (int k = 0; k < table.cases; ++k)
        if ((k + 1) % parMesure == 0 || k + 1 == table.cases)
            pt::dessinerBarreSeule (g, geo.xCases + geo.largeurCase * static_cast<float> (k + 1) - (k + 1 == table.cases ? 1.0f : 0.0f), mise,
                                    rangee.cleDeFa, matiere);
    notesDessinees[static_cast<size_t> (rangee.role)] = 0;
    if (! l.valide)
    {
        juce::String texte = utf8 ("Rien à jouer pour ce rôle dans ce cycle.");
        if (rangee.role == compost_plugin::partieMelodie)
            texte = utf8 ("Pas de mélodie pour cette progression (voir le pied de la fenêtre).");
        g.setColour (c::dim.withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (13.0f));
        g.drawText (texte, juce::Rectangle<float> (geo.xCases, mise.y (pt::pasLigneHaute (rangee.cleDeFa), false) - 20.0f, geo.zone.getRight() - geo.xCases, 16.0f),
                    juce::Justification::centred, false);
        return;
    }
    // Portee peu dense (une attaque par case au plus) : le nom des notes de chaque attaque, du grave a l'aigu, dans la
    // bande au-dessus de la portee.
    const bool noms = l.attaques <= table.cases && table.cases <= compost_plugin::accordsMax;
    const auto police = droz::ui::body (13.0f);
    juce::String ecrits;
    float xNoms = 0.0f, debutNoms = -1.0f;
    const auto ecrire = [&]
    {
        if (ecrits.isEmpty())
            return;
        const float largeur = juce::GlyphArrangement::getStringWidth (police, ecrits) + 4.0f;
        const float place = geo.xCases + (std::floor (debutNoms + 1.0e-4f) + 1.0f) * geo.largeurCase - xNoms;
        if (largeur <= place)
        {
            g.setColour (clair.withMultipliedAlpha (alpha * 0.85f));
            g.setFont (police);
            g.drawText (ecrits, juce::Rectangle<float> (xNoms, rangee.yDoCentral - static_cast<float> (juce::jmax (static_cast<int> (l.pasMax), pt::pasLigneHaute (rangee.cleDeFa) + 1) + 2) * geo.interligne * 0.5f - hauteurNoms,
                                                        largeur, hauteurNoms),
                        juce::Justification::centredLeft, false);
        }
        ecrits.clear();
    };
    for (const auto& n : l.notes)
    {
        const float x = xNote (geo, n.debut);
        const float xFin = geo.xCases + n.fin * geo.largeurCase - 2.0f;
        const bool sonne = positionCases >= 0.0 && positionCases >= n.debut - 1.0e-4 && positionCases < n.fin && alpha > 0.9f;
        pt::dessinerNoteJouee (g, x, xFin, mise, n, rangee.cleDeFa, (sonne ? c::accent : clair).withMultipliedAlpha (alpha));
        ++notesDessinees[static_cast<size_t> (rangee.role)];
        if (noms)
        {
            if (n.debut != debutNoms)
            {
                ecrire();
                debutNoms = n.debut;
                xNoms = x - 1.0f;
            }
            ecrits << (ecrits.isEmpty() ? "" : " ") << pt::nom (n.lettre, n.alteration, n.octave);
        }
    }
    ecrire();
    if (rangee.role != compost_plugin::partieAccords)
        return;
    // Etape Z : les notes imposees, cerclees d'orange ("c'est regle ici") ; pendant un glisser, la note visee en clair.
    notesImposeesDessinees = 0;
    for (const auto& n : l.notes)
    {
        if (imposeesSous (table, n).empty())
            continue;
        const auto b = pt::boiteNoteJouee (xNote (geo, n.debut), mise, n);
        g.setColour (c::accent.withMultipliedAlpha (alpha));
        g.drawEllipse (b.withSizeKeepingCentre (b.getWidth() * 0.85f + 4.0f, geo.interligne + 6.0f), 1.5f);
        ++notesImposeesDessinees;
    }
    if (prise.k >= 0 && prise.glisse)
    {
        for (const auto& n : l.notes)
        {
            const int k = juce::jlimit (0, table.cases - 1, static_cast<int> (n.debut + 1.0e-4f));
            if (k != prise.k || n.hauteur != prise.hauteur)
                continue;
            const auto e = pt::noteEntrante (prise.cible, table.orthographiee ? table.quintes : 0);
            auto fantome = n;
            fantome.pas = static_cast<short> (e.pas);
            fantome.lettre = static_cast<signed char> (e.lettre);
            fantome.alteration = static_cast<signed char> (e.alteration);
            fantome.octave = static_cast<signed char> (e.octave);
            fantome.alterationVisible = e.alterationVisible;
            fantome.decalee = false;
            const float x = xNote (geo, n.debut);
            pt::dessinerNoteJouee (g, x, x, mise, fantome, rangee.cleDeFa, c::accent);
            g.setColour (c::text);
            g.setFont (droz::ui::body (13.0f));
            g.drawText (pt::nom (e.lettre, e.alteration, e.octave), juce::Rectangle<float> (x + 14.0f, mise.y (e.pas, false) - 8.0f, 60.0f, 16.0f),
                        juce::Justification::centredLeft, false);
            break;
        }
    }
}

void Cycle::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    namespace pt = compost_plugin::portee;
    processor.rafraichirTableAffichee(); // etape AA : avant de prendre la table (copie seulement si elle a change)
    const auto& table = processor.tableAffichee();
    const int caseJouee = processor.vuCase.load();
    const int role = processor.roleDeLaPiste();
    const int vu = processor.roleAfficheVu(); // etape AA : la portee dont les reglages sont affiches (nom en clair)
    const bool estChef = chef();
    entrantesDessinees = 0;
    porteesDessinees = 0;
    actualiser(); // ne fait rien si rien n'a bouge (une nouvelle table peut deplacer les portees, donc leurs boutons)

    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (estChef ? utf8 ("Le chef compose...") : utf8 ("Aucun chef dans ce processus : le pupitre se tait."),
                    area.reduced (static_cast<float> (m::gap)), juce::Justification::centred);
        return;
    }

    // Cases imposees : celles du chef (sur un pupitre, on ne les connait pas : rien n'est marque).
    const auto saisies = processor.casesSaisies();
    const int accords = accordsDuCycle (table);
    const auto geo = geometrie (table);

    // La position de la lecture dans le cycle, en cases (-1 a l'arret).
    double position = -1.0;
    if (processor.vuLecture.load() && caseJouee >= 0)
    {
        const double noiresCase = compost_plugin::noiresParCase (table, processor.vuMesureNoires.load());
        const double cycle = noiresCase * table.cases;
        if (cycle > 1.0e-6)
        {
            double dans = std::fmod (processor.vuPpq.load(), cycle);
            if (dans < 0.0)
                dans += cycle;
            position = dans / noiresCase;
        }
    }

    // Les cases : une colonne sur toutes les portees, le chiffrage en haut, la jouee en orange.
    const auto parCase = processor.parCasesCourantes();
    for (int k = 0; k < table.cases; ++k)
    {
        if (compost_plugin::suiteDe (table, k) > 0)
            continue; // etape Y : la suite d'un accord, dessinee avec lui
        const auto b = boite (k, geo);
        const int indice = compost_plugin::caseDuCycle (table, k);
        juce::ignoreUnused (accords);
        const bool jouee = caseJouee >= k && caseJouee < k + compost_plugin::longueurDe (table, k);
        const bool imposee = estChef && saisies[static_cast<size_t> (indice)][0] != 0;

        g.setColour (c::background);
        g.fillRoundedRectangle (b, m::corner);
        if (indice == visee && estChef) // un accord glisse au-dessus : c'est ici qu'il se posera
        {
            g.setColour (c::text);
            g.drawRoundedRectangle (b.reduced (1.0f), m::corner, m::stroke);
        }
        else if (jouee)
        {
            g.setColour (c::accent);
            g.drawRoundedRectangle (b.reduced (1.0f), m::corner, m::stroke);
        }
        else if (indice == ouverte && estChef)
        {
            g.setColour (c::text);
            g.drawRoundedRectangle (b.reduced (0.5f), m::corner, 1.0f);
        }
        else if (k == survolee && estChef)
        {
            g.setColour (c::dim);
            g.drawRoundedRectangle (b.reduced (0.5f), m::corner, 1.0f);
        }

        auto titre = b.withHeight (hauteurChiffrages);
        g.setColour (jouee ? c::accent : c::text);
        g.setFont (droz::ui::body (17.0f));
        g.drawFittedText (affiche (table, k), titre.toNearestInt().reduced (12, 0).withTrimmedTop (4), juce::Justification::centred, 1);
        if (imposee) // accord garde : un carre plein ("c'est regle ici")
        {
            g.setColour (c::accent);
            g.fillRect (juce::Rectangle<float> (titre.getX() + 6.0f, titre.getCentreY() - 1.0f, 6.0f, 6.0f));
        }
        // Etape Y (PALIER-4.md 4.6) : une case qui a sa propre duree ou son propre motif porte une marque discrete, un
        // coin creux en haut a droite (sur un chef : un pupitre ne connait pas les cases du chef).
        if (estChef && parCase.differe (indice))
        {
            const float x = titre.getRight() - 12.0f, y = titre.getY() + 5.0f;
            juce::Path coin;
            coin.addTriangle (x, y, x + 7.0f, y, x + 7.0f, y + 7.0f);
            g.setColour (c::dim);
            g.strokePath (coin, juce::PathStrokeType (1.2f));
        }
    }

    if (geo.n == 0)
        return;

    // Les portees : sur un chef toutes en clair ; sur un pupitre la sienne en clair, les autres en gris (SUPPOSE : voir
    // le contexte aide) ; un role muet s'efface (35 %, comme un controle desactive).
    for (int i = 0; i < geo.n; ++i)
    {
        const auto& rangee = geo.rangees[static_cast<size_t> (i)];
        const bool choisie = rangee.role == role;
        const bool muette = processor.muet (rangee.role);
        const bool enClair = estChef || choisie;
        const float alpha = muette ? 0.35f : (enClair ? 1.0f : 0.7f);
        const auto clair = enClair ? c::text : c::dim;

        if (choisie) // le role de la piste : "c'est regle ici"
        {
            g.setColour (c::accent);
            g.fillRect (juce::Rectangle<float> (rangee.zone.getX(), rangee.zone.getCentreY() - 12.0f, 3.0f, 24.0f));
        }
        g.setColour ((choisie || rangee.role == vu || rangee.role == roleSurvole ? c::text : c::dim).withMultipliedAlpha (muette ? 0.6f : 1.0f));
        g.setFont (droz::ui::body (15.0f));
        g.drawText (utf8 (nomDePortee (rangee.role)), juce::Rectangle<float> (rangee.zone.getX() + 10.0f, rangee.zone.getCentreY() - 11.0f, 80.0f, 22.0f),
                    juce::Justification::centredLeft, false);
        if (i > 0)
        {
            g.setColour (c::line.withMultipliedAlpha (0.6f));
            g.fillRect (juce::Rectangle<float> (rangee.zone.getX(), rangee.zone.getY() - 0.5f, largeurNoms - 10.0f, 1.0f));
        }

        if (rangee.role == compost_plugin::partieBatterie)
            dessinerBatterie (g, table, geo, rangee, caseJouee, clair, alpha);
        else
            dessinerRole (g, table, geo, rangee, clair, alpha, position);
        ++porteesDessinees;
    }

    // Le trait de lecture, sur toutes les portees.
    if (position >= 0.0)
    {
        const float x = geo.xCases + static_cast<float> (position) * geo.largeurCase;
        g.setColour (c::accent.withMultipliedAlpha (0.8f));
        g.fillRect (juce::Rectangle<float> (x - 0.75f, geo.rangees[0].zone.getY(), 1.5f, geo.rangees[static_cast<size_t> (geo.n - 1)].zone.getBottom() - geo.rangees[0].zone.getY()));
    }

    // Etape Z : le dernier message des notes imposees (refus, ou ce qui vient de se faire), quelques secondes, dans la
    // rangee des chiffrages a gauche (au-dessus des noms des portees, sous le bouton Annuler).
    if (messageNote.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() < messageJusqua)
    {
        const bool refus = messageNote.startsWith (utf8 ("Impossible"));
        const auto zone = juce::Rectangle<float> (geo.xCases, geo.rangees[0].zone.getY() - 2.0f, geo.zone.getRight() - geo.xCases, 18.0f);
        g.setColour (c::background.withAlpha (0.92f));
        g.fillRect (zone);
        g.setColour (refus ? c::accent : c::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (messageNote, zone.toNearestInt().reduced (4, 0), juce::Justification::centredLeft, 1);
    }
    else if (messageNote.isNotEmpty())
        messageNote.clear();

    // Les notes MIDI qui entrent dans le plugin (etape R, retour 11 volet 2), le temps qu'elles sonnent : en gris, au
    // bout de la case jouee (la premiere a l'arret), sur la portee du role de la piste (la premiere a hauteurs sinon).
    {
        const Rangee* cible = nullptr;
        for (int i = 0; i < geo.n; ++i)
        {
            const auto& r = geo.rangees[static_cast<size_t> (i)];
            if (r.role == compost_plugin::partieBatterie)
                continue;
            if (cible == nullptr || r.role == role)
                cible = &r;
        }
        if (cible != nullptr)
        {
            const int k = juce::jlimit (0, table.cases - 1, caseJouee >= 0 ? caseJouee : 0);
            const float x = geo.xCases + geo.largeurCase * static_cast<float> (k + 1) - 3.0f * geo.interligne;
            const auto mise = pt::miseSeule (geo.interligne, cible->yDoCentral);
            for (int h = 0; h < 128; ++h)
                if (processor.noteEntrante (h))
                {
                    const auto e = pt::noteEntrante (h, table.orthographiee ? table.quintes : 0);
                    pt::NoteJouee n;
                    n.pas = static_cast<short> (e.pas);
                    n.lettre = static_cast<signed char> (e.lettre);
                    n.alteration = static_cast<signed char> (e.alteration);
                    n.octave = static_cast<signed char> (e.octave);
                    n.alterationVisible = e.alterationVisible;
                    pt::dessinerNoteJouee (g, x, x, mise, n, cible->cleDeFa, c::dim);
                    ++entrantesDessinees;
                }
        }
    }
}

//==============================================================================
Selecteur::Selecteur (PluginProcessor& p) : processor (p)
{
    setWantsKeyboardFocus (true);

    fermerBouton.setButtonText ("x");
    fermerBouton.setTooltip (utf8 ("Lâche la case sans rien changer (Échap). Les accords restent là, à écouter et à glisser."));
    fermerBouton.onClick = [this] { fermer(); };

    saisie.setTooltip (utf8 ("Chiffrage dans l'écriture affichée (réglage Chiffrage) : en classique, VII = sol majeur en la mineur et "
                             "bVII = VII abaissé ; en moderne, bVII = sol majeur en la mineur. L'autre écriture sert si celle-ci ne se lit "
                             "pas. Entrée : le garder à la case."));
    saisie.setTextToShowWhenEmpty (utf8 ("chiffrage"), c::dim);
    saisie.setFont (droz::ui::body (13.0f));
    saisie.onReturnKey = [this] { valider(); };
    saisie.onEscapeKey = [this] { fermer(); };

    addChildComponent (fermerBouton);
    addChildComponent (saisie);

    // Etape Y : duree et motif de cet accord (de la case ouverte). "Comme la progression" et "comme le role" : les
    // reglages Duree et Motif du role Accords.
    // Etape AA : en crans compacts (une rangee), du plus court au plus long apres "comme le cycle".
    static_assert (compost_plugin::nbDureesCase == 5);
    dureeCase.compact = true;
    dureeCase.libelleCompact = utf8 ("Durée");
    dureeCase.options = { "Cycle", "1/2", "1", "2", "4" };
    dureeCase.curseur.setRange (0.0, compost_plugin::nbDureesCase - 1, 1.0);
    dureeCase.curseur.setDoubleClickReturnValue (true, 0.0);
    dureeCase.setTooltip (utf8 ("Durée de cet accord, en mesures : comme le cycle (réglage Durée des accords), ou 1/2, 1, 2, 4. "
                                "Les autres accords gardent la leur ; la portée montre chaque accord sur sa durée. Double-clic : comme le cycle."));
    motifCase.addItem (utf8 ("Motif : comme le rôle"), 1);
    {
        const auto noms = PluginProcessor::nomsDesMotifs();
        for (const auto& entree : compost_plugin::ordreDesMotifs (compost_plugin::baseEmbarquee()))
        {
            if (entree.rang < 0)
                motifCase.addSectionHeading (utf8 (entree.intitule.c_str()));
            else
                motifCase.addItem (utf8 ("Motif : ") + noms[entree.rang], entree.rang + 2);
        }
    }
    motifCase.setTooltip (utf8 ("Motif de cet accord : comme le rôle (réglage Motif des accords), ou un motif à lui (plaqué, "
                                "croches, skank...). Il se joue depuis le début de l'accord, sur toute sa durée."));
    dureeCase.curseur.onValueChange = [this] { dureeCase.repaint(); changerCase(); };
    motifCase.onChange = [this] { changerCase(); };
    addChildComponent (dureeCase);
    addChildComponent (motifCase);
}

void Selecteur::montrerCase()
{
    if (caseOuverte < 0)
        return;
    const auto pc = processor.parCasesCourantes();
    dureeCase.curseur.setValue (pc.duree[static_cast<size_t> (caseOuverte)], juce::dontSendNotification);
    dureeCase.repaint();
    motifCase.setSelectedId (pc.motif[static_cast<size_t> (caseOuverte)] + 1, juce::dontSendNotification);
}

void Selecteur::changerCase()
{
    if (caseOuverte < 0)
        return;
    processor.reglerCase (caseOuverte, dureeCase.choisie(), juce::jmax (0, motifCase.getSelectedId() - 1));
    if (auto* parent = getParentComponent())
        parent->repaint(); // la marque de la case sur la portee
}

Selecteur::~Selecteur()
{
    stopTimer();
    calcul.removeAllJobs (true, 5000);
}

void Selecteur::ouvrir (int i)
{
    caseOuverte = i;
    preselection.clear();
    ouvertA = juce::Time::getMillisecondCounter();
    annonce = false;
    message.clear();
    saisie.clear();
    recues = false;
    suggestions = {};

    compost_plugin::Reglages r;
    processor.reglagesDuChef (r);
    actuel = i >= 0 ? utf8 (r.chiffrage (i)) : juce::String();
    const auto& table = processor.tableAffichee();
    joue = i >= 0 && i < table.cases ? utf8 (table.chiffrages[i]) : juce::String();
    duMode = compost_plugin::accordsDuModeDe (compost_plugin::baseEmbarquee(), r);
    emprunts = compost_plugin::empruntsDe (compost_plugin::baseEmbarquee(), r);

    // Les suggestions : hors du fil de message (jusqu'a 0,5 s). Le resultat est depose dans le courrier et releve par
    // la minuterie ; une reponse d'une ouverture plus ancienne est ignoree. En attendant, les suggestions d'avant
    // restent affichees, attenuees (retour 8 de Fx du 04/12 : pas de clignotement).
    const int g = ++generation;
    calcul.removeAllJobs (false, 0); // un calcul d'une ouverture plus ancienne, pas encore commence, ne sert plus
    if (i >= 0)
    {
        enAttente = true;
        auto boite = courrier;
        auto& proc = processor;
        calcul.addJob ([boite, g, &proc, i]
        {
            auto s = proc.suggestions (i);
            const juce::ScopedLock verrou (boite->verrou);
            boite->generation = g;
            boite->suggestions = std::move (s);
        });
        startTimerHz (20);
    }
    else
    {
        stopTimer();
        enAttente = false;
        enTete.clear(); // sans case, pas de suggestion : la palette seule
    }

    saisie.setVisible (i >= 0);
    fermerBouton.setVisible (i >= 0);
    dureeCase.setVisible (i >= 0);
    motifCase.setVisible (i >= 0);
    montrerCase();
    reconstruire();
    if (i >= 0 && isShowing())
        grabKeyboardFocus();
}

void Selecteur::fermer()
{
    const bool avait = caseOuverte >= 0;
    ouvrir (-1);
    if (avait && surFermeture != nullptr)
        surFermeture();
}

void Selecteur::dire (const juce::String& texte)
{
    message = texte;
    repaint();
}

void Selecteur::timerCallback()
{
    if (relever())
        return;
    if (! annonce && juce::Time::getMillisecondCounter() - ouvertA >= delaiAnnonce)
    {
        annonce = true;
        repaint();
    }
}

bool Selecteur::relever()
{
    if (recues || caseOuverte < 0)
        return recues;
    std::optional<compost::Suggestions> s;
    {
        const juce::ScopedLock verrou (courrier->verrou);
        if (courrier->generation == generation && courrier->suggestions.has_value())
            s = std::move (courrier->suggestions);
        courrier->suggestions.reset();
    }
    if (! s.has_value())
        return false;
    stopTimer();
    suggestions = std::move (*s);
    recues = true;
    enAttente = false;
    reconstruire();
    return true;
}

void Selecteur::valider()
{
    // Entree : le texte tape d'abord, sinon l'accord a l'essai ; rien : rien ne change.
    if (const auto texte = saisie.getText().trim(); texte.isNotEmpty())
        choisir (texte, true);
    else if (preselection.isNotEmpty())
        choisir (preselection, false, false);
}

void Selecteur::cliquer (const juce::String& chiffrage)
{
    // Sans case choisie : la palette, on entend seulement (poser se fait en glissant sur une case).
    if (caseOuverte < 0)
    {
        processor.ecouterChiffrage (chiffrage);
        return;
    }
    // Le geste unique (etape R, retour 10 de Fx, PALIER-4.md 2.1) : clic = entendre et essayer ; reclic sur l'accord a
    // l'essai = le garder ; clic sur l'accord garde (allume) = liberer la case.
    if (actuel.isNotEmpty() && chiffrage == actuel)
        choisir (chiffrage);
    else if (preselection.isNotEmpty() && chiffrage == preselection)
        choisir (chiffrage, false, false);
    else
        preselectionner (chiffrage);
}

void Selecteur::preselectionner (const juce::String& chiffrage)
{
    processor.ecouterChiffrage (chiffrage);
    preselection = chiffrage;
    message.clear();
    repaint();
}

void Selecteur::glisser (const juce::String& chiffrage, juce::Component& source)
{
    // On tire un accord vers la partition (retour 8 de Fx du 04/12) : on l'entend, et une petite carte suit la souris.
    // Cycle (la cible) le pose a la case ou on le lache.
    auto* conteneur = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (conteneur == nullptr || conteneur->isDragAndDropActive())
        return;
    processor.ecouterChiffrage (chiffrage);
    // A l'echelle de la page (la carte est un enfant de l'editeur, que l'hote met deja a l'echelle de l'ecran).
    const auto* parent = getParentComponent();
    const float e = juce::jlimit (0.5f, 4.0f, parent != nullptr ? std::sqrt (std::abs (parent->getTransform().getDeterminant())) : 1.0f);
    const int l = juce::roundToInt (72.0f * e), h = juce::roundToInt (28.0f * e);
    juce::Image carte (juce::Image::ARGB, l, h, true);
    {
        juce::Graphics g (carte);
        const auto fond = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (l), static_cast<float> (h)).reduced (1.0f);
        g.setColour (c::panel);
        g.fillRoundedRectangle (fond, m::corner * e);
        g.setColour (c::text);
        g.drawRoundedRectangle (fond, m::corner * e, 1.5f * e);
        g.setFont (droz::ui::body (15.0f * e));
        g.drawFittedText (afficher (chiffrage), carte.getBounds().reduced (4), juce::Justification::centred, 1);
    }
    conteneur->startDragging (juce::String (Cycle::prefixeAccord) + chiffrage, &source, juce::ScaledImage (carte), false);
}

void Selecteur::choisir (const juce::String& chiffrage, bool tape, bool peutLiberer)
{
    if (caseOuverte < 0)
        return;
    // Recliquer l'accord deja fixe a cette case la libere (retour de Fx du 2026-12-02 : pas de bouton dedie).
    const bool liberer = peutLiberer && ! tape && actuel.isNotEmpty() && chiffrage == actuel;
    juce::String erreur;
    if (processor.saisirCase (caseOuverte, liberer ? juce::String() : chiffrage, erreur, tape))
    {
        // Le selecteur reste sur la case et se remet a jour (retours de Fx sur le 0.0.5 : pas de fermeture automatique).
        // Plus tard, sur le fil de message : on est peut-etre dans le clic d'un bouton que la remise a jour detruit.
        preselection.clear();
        message.clear();
        {
            compost_plugin::Reglages r;
            processor.reglagesDuChef (r);
            actuel = utf8 (r.chiffrage (caseOuverte)); // le classique range, meme si on a tape du moderne
        }
        repaint();
        juce::Component::SafePointer<Selecteur> moi (this);
        const int i = caseOuverte;
        juce::MessageManager::callAsync ([moi, i]
        {
            if (moi != nullptr && moi->caseOuverte == i)
                moi->ouvrir (i);
        });
        return;
    }
    message = erreur;
    repaint();
}

juce::String Selecteur::afficher (const juce::String& classique) const
{
    return utf8 (compost_plugin::chiffrageAffiche (compost_plugin::baseEmbarquee(), valeur (processor, "gamme"),
                                                   classique.toStdString(), valeur (processor, "chiffrage") == 1));
}

Selecteur::Choix& Selecteur::ajouter (std::vector<Choix>& liste, const juce::String& chiffrage)
{
    Choix choix;
    choix.chiffrage = chiffrage;
    choix.affiche = afficher (chiffrage);
    choix.bouton = std::make_unique<BoutonTirable>();
    ++boutonsCrees;
    // Le texte du bouton passe en capitales dans l'habillage : le chiffrage, lui, garde sa casse (iv n'est pas IV).
    // On le dessine donc par-dessus, dans paint ; le bouton garde le cadre, le survol, l'etat allume.
    choix.bouton->setButtonText ({});
    choix.bouton->setClickingTogglesState (false);
    // Un seul geste (etape R) : clic = entendre et essayer, reclic = garder, clic sur l'accord garde = liberer. Un
    // double-clic est donc un essai puis un "garder". Le bouton ne prend pas le focus clavier : Entree reste au selecteur.
    choix.bouton->setWantsKeyboardFocus (false);
    choix.bouton->onClick = [this, chiffrage] { cliquer (chiffrage); };
    auto* source = choix.bouton.get();
    choix.bouton->tirer = [this, chiffrage, source] { glisser (chiffrage, *source); };
    addAndMakeVisible (*choix.bouton);
    liste.push_back (std::move (choix));
    return liste.back();
}

void Selecteur::regler (Choix& choix, const juce::String& aide)
{
    const bool fixe = caseOuverte >= 0 && actuel.isNotEmpty() && choix.chiffrage == actuel;
    choix.bouton->setToggleState (fixe, juce::dontSendNotification);
    choix.bouton->setTooltip (fixe ? utf8 ("Gardé à cette case. Clic : libère la case (rendue à la progression choisie).") : aide);
}

void Selecteur::reconstruire()
{
    // Rien ne clignote : les boutons du mode et des emprunts ne sont refaits que si leur liste (ou l'ecriture) change,
    // sinon seul leur etat est mis a jour (un clic commence pendant le calcul n'est pas perdu) ; les suggestions d'avant
    // restent, attenuees, jusqu'a l'arrivee des nouvelles.
    const bool erreur = recues && ! suggestions.erreur.empty();
    const bool palette = caseOuverte < 0;
    const juce::String geste = palette ? utf8 ("Clic : l'entendre. Glisser sur une case de la partition : le poser.")
                                       : utf8 ("Clic : l'entendre et l'essayer ; reclic : le garder. Glisser sur une case : le poser.");

    if (recues)
    {
        // Les suggestions du moteur, les plus probables d'abord.
        enTete.clear();
        if (! erreur)
            for (const auto& s : suggestions.accords)
            {
                if (static_cast<int> (enTete.size()) >= suggestionsMax)
                    break;
                juce::String aide;
                aide << utf8 ("Probabilité à cette case dans le style : ") << pourcent (s.probabilite)
                     << " (" << juce::String (s.information, 1) << " bit)";
                if (! s.fonctions.empty())
                {
                    aide << utf8 (". Fonction : ");
                    for (size_t f = 0; f < s.fonctions.size(); ++f)
                        aide << (f > 0 ? ", " : "") << utf8 (s.fonctions[f]);
                }
                aide << ". " << geste;
                auto& choix = ajouter (enTete, utf8 (s.chiffrage));
                choix.probabilite = s.probabilite;
                regler (choix, aide);
            }
    }
    else
        for (auto& choix : enTete) // celles d'avant : attenuees, pas cliquables (elles valaient pour une autre case)
        {
            choix.bouton->setEnabled (false);
            choix.bouton->setToggleState (caseOuverte >= 0 && actuel.isNotEmpty() && choix.chiffrage == actuel, juce::dontSendNotification);
        }

    // Les listes voulues. Un accord fixe absent des listes (tape a la main : "V7/ii", ou un quatre sons en triades)
    // entre en tete des emprunts, allume, pour qu'un clic le libere.
    juce::StringArray voulusMode, voulusAilleurs;
    for (const auto& x : duMode)
        voulusMode.add (utf8 (x));
    bool present = false;
    for (const auto& x : duMode)
        present = present || utf8 (x) == actuel;
    for (const auto& e : emprunts)
        present = present || utf8 (e.chiffrage) == actuel;
    if (! palette && actuel.isNotEmpty() && ! present)
        voulusAilleurs.add (actuel);
    for (const auto& e : emprunts)
        voulusAilleurs.add (utf8 (e.chiffrage));

    const auto memes = [] (const std::vector<Choix>& liste, const juce::StringArray& voulus)
    {
        if (static_cast<int> (liste.size()) != voulus.size())
            return false;
        for (int k = 0; k < voulus.size(); ++k)
            if (liste[static_cast<size_t> (k)].chiffrage != voulus[k])
                return false;
        return true;
    };
    const int ecriture = valeur (processor, "chiffrage") + 2 * valeur (processor, "gamme");
    if (ecriture != modeAffiche || ! memes (mode, voulusMode))
    {
        mode.clear();
        for (const auto& x : voulusMode)
            ajouter (mode, x);
    }
    if (ecriture != modeAffiche || ! memes (ailleurs, voulusAilleurs))
    {
        ailleurs.clear();
        for (const auto& x : voulusAilleurs)
            ajouter (ailleurs, x);
    }
    modeAffiche = ecriture;

    // Les accords du mode, a place fixe (ordre des degres) : on les retrouve toujours au meme endroit. Ceux que le
    // moteur ne peut pas poser a cette case (voisine identique, garde) sont grises.
    for (auto& choix : mode)
    {
        double p = -1.0;
        for (const auto& s : suggestions.accords)
            if (utf8 (s.chiffrage) == choix.chiffrage)
                p = s.probabilite;
        juce::String aide;
        if (palette || ! recues || erreur)
            aide << utf8 ("Accord du mode. ") << geste;
        else if (p >= 0.0)
            aide << utf8 ("Accord du mode, ") << pourcent (p) << utf8 (" à cette case. ") << geste;
        else
            aide << utf8 ("Accord du mode que le moteur ne pose pas à cette case (même accord qu'une voisine fixée, ou impossible ici).");
        regler (choix, aide);
        choix.bouton->setEnabled (choix.bouton->getToggleState() || palette || ! recues || erreur || p >= 0.0); // l'accord fixe reste cliquable : il libere
    }
    {
        const int decalage = voulusAilleurs.size() - static_cast<int> (emprunts.size()); // 1 : l'accord fixe en tete
        for (int k = 0; k < static_cast<int> (ailleurs.size()); ++k)
        {
            juce::String aide;
            if (k >= decalage)
                aide << utf8 ("Hors du mode : ") << utf8 (emprunts[static_cast<size_t> (k - decalage)].origine) << ". " << geste
                     << utf8 (" Le moteur garde la conduite des voix.");
            regler (ailleurs[static_cast<size_t> (k)], aide);
        }
    }

    // Une preselection que les suggestions arrivees grisent (le moteur ne la pose pas a cette case) est oubliee.
    for (const auto* liste : { &enTete, &mode, &ailleurs })
        for (const auto& x : *liste)
            if (preselection.isNotEmpty() && x.chiffrage == preselection && ! x.bouton->isEnabled() && ! enAttente)
                preselection.clear();

    resized();
    repaint();
}

namespace
{
constexpr int libelleSelecteur = 104;    // colonne des libelles, a gauche des rangees
constexpr int largeurCarte = 80, largeurMode = 50, largeurEmprunt = 60, hauteurCartes = 30;
} // namespace

void Selecteur::placer (std::vector<Choix>& liste, juce::Rectangle<int> premiere, juce::Rectangle<int> seconde, int largeur)
{
    // Deux rangees de boutons au plus ; ce qui ne tient plus est cache (reste la saisie), jamais ecrase.
    auto* ligne = &premiere;
    for (auto& choix : liste)
    {
        if (ligne->getWidth() < largeur && ligne == &premiere)
            ligne = &seconde;
        const bool tient = ligne->getWidth() >= largeur;
        choix.bouton->setVisible (tient);
        if (tient)
        {
            choix.bouton->setBounds (ligne->removeFromLeft (largeur));
            ligne->removeFromLeft (4);
        }
    }
}

void Selecteur::resized()
{
    auto zone = getLocalBounds().reduced (m::gap, 8);

    // Premiere rangee : la case (ou la palette) et ses suggestions, une carte chacune (chiffrage et pourcentage, un
    // filet de probabilite dessous), toujours aux memes places ; a droite, l'etat de la case.
    auto haut = zone.removeFromTop (hauteurCartes);
    fermerBouton.setBounds (haut.removeFromRight (m::row).withHeight (m::row));
    haut.removeFromRight (m::gap);
    libelleEnTete = haut.removeFromLeft (libelleSelecteur);
    zoneEnTete = haut.removeFromLeft (suggestionsMax * (largeurCarte + 4) - 4);
    haut.removeFromLeft (m::gap);
    zoneDetail = haut;
    {
        auto cartes = zoneEnTete.withHeight (m::row);
        for (auto& choix : enTete)
        {
            choix.bouton->setBounds (cartes.removeFromLeft (largeurCarte));
            cartes.removeFromLeft (4);
        }
    }
    zone.removeFromTop (4);

    // Deuxieme rangee : les accords du mode, puis les emprunts ; troisieme : la saisie a la main sous les accords du
    // mode, et la suite des emprunts sous les premiers.
    auto milieu = zone.removeFromTop (m::row);
    zone.removeFromTop (4);
    auto bas = zone.removeFromTop (m::row);
    libelleMode = milieu.removeFromLeft (libelleSelecteur);
    libelleSaisie = bas.removeFromLeft (libelleSelecteur);
    placer (mode, milieu.removeFromLeft (7 * (largeurMode + 4)), {}, largeurMode);
    {
        // Etape Y : sous les accords du mode, la saisie puis la duree et le motif de cet accord.
        auto rangee = bas.removeFromLeft (7 * (largeurMode + 4));
        saisie.setBounds (rangee.removeFromLeft (84));
        rangee.removeFromLeft (4);
        dureeCase.setBounds (rangee.removeFromLeft (176)); // etape AA : crans compacts
        rangee.removeFromLeft (4);
        motifCase.setBounds (rangee);
    }
    milieu.removeFromLeft (m::gap);
    bas.removeFromLeft (m::gap);
    libelleEmprunts = milieu.removeFromLeft (84);
    bas.removeFromLeft (84);
    zoneEmprunts = milieu;
    placer (ailleurs, milieu, bas, largeurEmprunt);
}

juce::String Selecteur::detail() const
{
    if (message.isNotEmpty())
        return message;
    juce::String t;
    if (caseOuverte < 0)
        return t;
    if (preselection.isNotEmpty())
        t << utf8 ("À l'essai : ") << afficher (preselection) << utf8 (". Recliquer pour le garder (ou Entrée).");
    else if (actuel.isNotEmpty())
        t << utf8 ("Gardée : ") << afficher (actuel) << utf8 (". Cliquer l'accord allumé la libère.");
    else
        t << utf8 ("Libre") << (joue.isNotEmpty() ? utf8 (" : ") + afficher (joue) : juce::String())
          << utf8 (". Clic : essayer ; reclic : garder.");
    const bool caches = std::any_of (ailleurs.begin(), ailleurs.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); })
                        || std::any_of (mode.begin(), mode.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); });
    if (caches)
        t << utf8 (" D'autres accords : taper le chiffrage.");
    return t;
}

void Selecteur::paint (juce::Graphics& g)
{
    const auto fond = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (fond, m::corner);
    g.setColour (c::line);
    g.drawRoundedRectangle (fond.reduced (0.5f), m::corner, 1.0f);

    const bool palette = caseOuverte < 0;
    const auto libelle = [&g] (juce::Rectangle<int> zone, const juce::String& texte, juce::Colour couleur)
    {
        g.setColour (couleur);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (droz::ui::upper (texte), zone, juce::Justification::centredLeft);
    };
    // Le titre de la premiere rangee : la case choisie, et dessous ce que montrent ses cartes.
    libelle (libelleEnTete.withHeight (15), palette ? utf8 ("Accords") : utf8 ("Case ") + juce::String (caseOuverte + 1), c::text);
    g.setColour (c::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (palette ? utf8 ("à glisser") : utf8 ("suggestions"), libelleEnTete.withTrimmedTop (15), juce::Justification::centredLeft);
    libelle (libelleMode, utf8 ("Du mode"), c::dim);
    libelle (libelleEmprunts, utf8 ("Emprunts"), c::dim);
    if (! palette)
        libelle (libelleSaisie, utf8 ("Ou taper"), c::dim);

    g.setColour (c::dim);
    g.setFont (droz::ui::body (13.0f));
    if (palette)
        g.drawFittedText (utf8 ("Cliquer une case de la partition : les accords les plus probables à cet endroit s'affichent ici. "
                                "Glisser un accord du mode ou un emprunt sur une case le pose ; un clic le fait entendre."),
                          zoneEnTete.withRight (zoneDetail.getRight()), juce::Justification::centredLeft, 2);
    else if (enTete.empty() && ! recues && annonce)
        g.drawText (utf8 ("Le moteur classe les accords de cette case..."), zoneEnTete.withHeight (m::row), juce::Justification::centredLeft);
    else if (recues && ! suggestions.erreur.empty())
        g.drawFittedText (utf8 ("Pas de suggestion : ") + utf8 (suggestions.erreur), zoneEnTete, juce::Justification::centredLeft, 2);

    // A droite des cartes : l'etat de la case, ou le message d'une saisie refusee.
    if (! palette || message.isNotEmpty())
    {
        g.setColour (message.isNotEmpty() ? c::text : c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (detail(), palette ? zoneDetail.withLeft (zoneEnTete.getX()) : zoneDetail, juce::Justification::centredLeft, 2, 0.8f);
    }

    const float attenue = enAttente ? 0.35f : 1.0f;
    for (const auto& choix : enTete)
    {
        // Filet de probabilite sous la carte : piste grise, part en orange.
        const auto piste = juce::Rectangle<float> (static_cast<float> (choix.bouton->getX()), static_cast<float> (choix.bouton->getBottom()) + 3.0f,
                                                   static_cast<float> (choix.bouton->getWidth()), m::stroke);
        g.setColour (c::line.withMultipliedAlpha (attenue));
        g.fillRect (piste);
        g.setColour (c::accent.withMultipliedAlpha (attenue));
        g.fillRect (piste.withWidth (piste.getWidth() * (float) juce::jlimit (0.0, 1.0, choix.probabilite)));
    }
    if (ailleurs.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (utf8 ("Aucun emprunt pour cette gamme."), zoneEmprunts, juce::Justification::centredLeft);
    }
}

void Selecteur::paintOverChildren (juce::Graphics& g)
{
    // Le chiffrage de chaque bouton, en gardant sa casse ; le bouton allume (case fixee ici) est plein orange. Une
    // carte de suggestion porte aussi son pourcentage, a droite.
    const auto ecrire = [&g, this] (const Choix& choix)
    {
        const auto& b = *choix.bouton;
        const float alpha = b.isEnabled() ? 1.0f : 0.35f;
        auto zone = b.getBounds().reduced (4, 0);
        if (choix.probabilite >= 0.0)
        {
            g.setColour ((b.getToggleState() ? c::background : c::dim).withMultipliedAlpha (alpha));
            g.setFont (droz::ui::body (12.0f));
            g.drawText (pourcent (choix.probabilite), zone.removeFromRight (32), juce::Justification::centredRight);
        }
        g.setColour ((b.getToggleState() ? c::background : c::text).withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (choix.affiche, zone, juce::Justification::centred, 1);
        if (preselection.isNotEmpty() && choix.chiffrage == preselection && ! b.getToggleState() && b.isEnabled())
        {
            g.setColour (c::text);
            g.drawRoundedRectangle (b.getBounds().toFloat().reduced (0.5f), m::corner, m::stroke);
        }
    };

    for (const auto* liste : { &enTete, &mode, &ailleurs })
        for (const auto& choix : *liste)
            if (choix.bouton->isVisible())
                ecrire (choix);
}

bool Selecteur::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey && caseOuverte >= 0)
    {
        fermer();
        return true;
    }
    if (k == juce::KeyPress::returnKey && caseOuverte >= 0)
    {
        valider();
        return true;
    }
    return false;
}

//==============================================================================
namespace
{
// Part du style en pourcentage, virgule decimale : "3,1 %", "0,04 %", "< 0,01 %".
juce::String partTexte (double p)
{
    const double x = p * 100.0;
    if (x > 0.0 && x < 0.01)
        return utf8 ("< 0,01 %");
    // Arrondi a la main : juce::String (double, n) ne borne pas toujours les decimales.
    const int decimales = x >= 10.0 ? 0 : (x >= 0.1 ? 1 : 2);
    const int echelle = decimales == 0 ? 1 : (decimales == 1 ? 10 : 100);
    const auto n = static_cast<juce::int64> (std::llround (x * echelle));
    juce::String t (n / echelle);
    if (decimales > 0)
        t << "," << juce::String (n % echelle).paddedLeft ('0', decimales);
    return t + " %";
}

// Nom court d'un style pesable (champ "style" de son profil dans la base embarquee), "?" s'il manque.
juce::String nomStyle (int k)
{
    if (k < 0 || k >= compost_plugin::nbStylesPeses)
        return "?";
    const auto* p = compost_plugin::baseEmbarquee().profil (compost_plugin::stylesPeses[k]);
    return p != nullptr ? juce::String::fromUTF8 (p->style.c_str()) : juce::String ("?");
}

// Nom court d'un style sur son etiquette de la banque (etape X : les noms de PALIER-4.md 4.4, qui tiennent sur une
// etiquette) ; l'info-bulle donne le nom complet.
juce::String nomEtiquette (int k)
{
    static const char* const noms[compost_plugin::nbStylesPeses] = { "Pop rock", "Jazz", "Blues", "Latin", "Folk", "Soul funk",
                                                                     "Classique", "Electro", "Hip-hop", "Reggae", "Metal", "Punk" };
    return k >= 0 && k < compost_plugin::nbStylesPeses ? juce::String (noms[k]) : juce::String ("?");
}

// Les poids de style, pour savoir s'ils ont change (selecteur, menu des formes).
juce::String empreintePoids (PluginProcessor& p)
{
    juce::String t;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        t << juce::roundToInt (p.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f) << ",";
    return t;
}

// Score de style, une decimale, virgule : "2,6".
juce::String scoreTexte (float x)
{
    const auto n = static_cast<juce::int64> (std::llround (std::min (99.0f, std::max (0.0f, x)) * 10.0f));
    return juce::String (n / 10) + "," + juce::String (n % 10);
}

// Un grand nombre, par paquets de trois chiffres : "116 532 962".
juce::String nombreTexte (double n)
{
    if (! std::isfinite (n) || n < 0.0)
        return "?";
    auto t = juce::String (static_cast<juce::int64> (std::llround (std::min (n, 9.0e18))));
    for (int i = t.length() - 3; i > 0; i -= 3)
        t = t.substring (0, i) + juce::String (" ") + t.substring (i);
    return t;
}
} // namespace

ListeProgressions::ListeProgressions (PluginProcessor& p) : processor (p), boite ("progressions", this)
{
    boite.setRowHeight (hauteurLigne);
    boite.setColour (juce::ListBox::backgroundColourId, c::panel);
    boite.setColour (juce::ListBox::outlineColourId, c::line);
    boite.setOutlineThickness (1);
    boite.setTooltip (utf8 ("Les progressions du style, de la plus commune à la plus rare. Clic : l'entendre et l'essayer. "
                            "Reclic (ou Entrée) : la garder, ses accords vont au cycle."));
    addAndMakeVisible (boite);
    // Etape X : plus de menu de style (les etiquettes de la banque sont les poids) ; un filtre garde par un etat d'avant
    // se montre et s'enleve ici.
    sansFiltreStyle.setTooltip (utf8 ("Ce morceau garde un filtre de style d'une version d'avant : seules les progressions "
                                      "courantes dans ce style sont montrées. Clic : tout montrer."));
    sansFiltreStyle.onClick = [this]
    {
        processor.filtreStyle = -1;
        relever();
    };
    addChildComponent (sansFiltreStyle);
    recherche.setTextToShowWhenEmpty (utf8 ("Chercher : ii V I"), c::dim);
    recherche.setTooltip (utf8 ("Taper des accords (chiffrage classique ou moderne, séparés par des espaces) : la liste ne montre "
                                "que les progressions qui les jouent à la suite, le dernier pouvant être le début d'un chiffrage "
                                "(\"ii V\" trouve ii V7). Majuscules et minuscules comptent (ii n'est pas II). Vide : toutes."));
    recherche.setFont (droz::ui::body (14.0f));
    recherche.setColour (juce::TextEditor::backgroundColourId, c::panel);
    recherche.setColour (juce::TextEditor::outlineColourId, c::line);
    recherche.setColour (juce::TextEditor::focusedOutlineColourId, c::dim);
    recherche.setColour (juce::TextEditor::textColourId, c::text);
    recherche.setIndents (6, 4);
    recherche.onTextChange = [this] { chercher (recherche.getText()); };
    recherche.onEscapeKey = [this] { recherche.clear(); chercher ({}); };
    addAndMakeVisible (recherche);
    filtreFam.addItem (utf8 ("Toutes les familles"), 1);
    for (int k = 0; k < compost::nbFamilles; ++k)
        filtreFam.addItem (utf8 (compost::familles()[static_cast<size_t> (k)].nom), k + 2);
    filtreFam.setTooltip (utf8 ("Entrée par famille de fonctions : montre seulement les progressions qui la portent "
                                "(cadences, schémas comme l'andalouse ou l'axe I V vi IV, emprunts...), toujours de la plus "
                                "commune à la plus rare. S'ajoute au filtre par style. Rien n'est retiré du catalogue : le "
                                "curseur Commune → Rare et le dé parcourent toujours toute la liste. Par défaut : toutes."));
    filtreFam.setSelectedId (processor.filtreFamille.load() + 2, juce::dontSendNotification);
    filtreFam.onChange = [this]
    {
        processor.filtreFamille = juce::jlimit (-1, compost::nbFamilles - 1, filtreFam.getSelectedId() - 2);
        relever();
    };
    addAndMakeVisible (filtreFam);
    relever();
    startTimerHz (10);
}

ListeProgressions::~ListeProgressions()
{
    stopTimer();
}

bool ListeProgressions::relever()
{
    const auto nouvelle = processor.chef().liste();
    const int moderne = valeur (processor, "chiffrage");
    const auto choixActuel = processor.choixCourant();
    bool changee = false;
    if (nouvelle != vue || moderne != vusModerne)
    {
        const bool autreListe = nouvelle != vue;
        vue = nouvelle;
        vusModerne = moderne;
        textes.clear();
        accordsAffiches.clear();
        accordsClassiques.clear();
        if (vue != nullptr)
        {
            const auto& base = compost_plugin::baseEmbarquee();
            for (const auto& l : vue->lignes)
            {
                juce::String t;
                juce::StringArray affiches, classiques;
                for (const auto& a : l.cases)
                {
                    const auto affiche = utf8 (compost_plugin::chiffrageAffiche (base, vue->contexte.gamme, a, moderne == 1));
                    t << (t.isEmpty() ? "" : "  ") << affiche;
                    affiches.add (affiche);
                    classiques.add (utf8 (a));
                }
                textes.push_back (t);
                accordsAffiches.push_back (affiches);
                accordsClassiques.push_back (classiques);
            }
            info.clear();
            if (! vue->erreur.empty())
                info = utf8 ("Liste impossible : ") + utf8 (vue->erreur);
            else
                info << utf8 ("Montrées : ") << partTexte (vue->masse) << utf8 (" du style, sur ")
                     << nombreTexte (vue->permises) << (vue->permises > 9.0e15 ? utf8 (" environ") : juce::String())
                     << utf8 (" progressions permises");
        }
        filtrer();
        boite.updateContent();
        if (autreListe)
        {
            boite.deselectAllRows(); // une ligne preselectionnee dans l'ancienne liste ne designe plus la meme progression
            essai = -1;
        }
        choixVu = {};                // pour retrouver la ligne jouee dans la nouvelle liste
        jouee = -2;
        changee = true;
    }
    if (const int f = processor.filtreStyle.load(), g = processor.filtreFamille.load(); f != filtreVu || g != filtreFamilleVu)
    {
        // Un filtre a change (menu, etat relu) : autres rangees montrees, la selection ne vaut plus.
        filtreFam.setSelectedId (g + 2, juce::dontSendNotification);
        sansFiltreStyle.setButtonText (utf8 ("Style ") + nomStyle (f) + utf8 (" seulement  \xc3\x97"));
        sansFiltreStyle.setVisible (f >= 0);
        resized();
        filtrer();
        boite.updateContent();
        boite.deselectAllRows();
        essai = -1;
        jouee = -2;
        changee = true;
    }
    if (const bool a = aJour(); a != aJourVu)
    {
        aJourVu = a;
        changee = true;
    }
    if (changee || ! (choixActuel == choixVu))
    {
        choixVu = choixActuel;
        const int avant = jouee;
        jouee = -1;
        horsListe = false;
        if (vue != nullptr && choixActuel.rempli && compost_plugin::memeListe (vue->contexte, choixActuel.contexte))
        {
            horsListe = true;
            for (size_t i = 0; i < vue->lignes.size() && jouee < 0; ++i)
            {
                const auto& l = vue->lignes[i];
                bool meme = static_cast<int> (l.cases.size()) == choixActuel.contexte.accords;
                for (size_t k = 0; k < l.cases.size() && meme; ++k)
                    meme = compost_plugin::accordDuChoix (choixActuel, static_cast<int> (k)) == l.cases[k];
                if (meme)
                    jouee = static_cast<int> (i);
            }
            horsListe = jouee < 0 && vue->erreur.empty();
        }
        if (jouee >= 0 && jouee != avant && rangeeDe (jouee) >= 0)
            boite.scrollToEnsureRowIsOnscreen (rangeeDe (jouee));
        changee = true;
    }
    if (changee)
    {
        boite.repaint();
        repaint();
    }
    return vue != nullptr;
}

void ListeProgressions::filtrer()
{
    filtreVu = processor.filtreStyle.load();
    filtreFamilleVu = processor.filtreFamille.load();
    montrees.clear();
    if (vue == nullptr)
        return;
    const bool filtrant = filtreVu >= 0 && vue->notee;
    const bool parFamille = filtreFamilleVu >= 0 && vue->familles;
    const bool parRecherche = ! cherches.isEmpty() && accordsAffiches.size() == vue->lignes.size();
    for (size_t i = 0; i < vue->lignes.size(); ++i)
        if ((! filtrant || compost_plugin::montreeParFiltre (vue->lignes[i], filtreVu))
            && (! parFamille || compost_plugin::montreeParFamille (vue->lignes[i], filtreFamilleVu))
            && (! parRecherche || contient (accordsAffiches[i], cherches) || contient (accordsClassiques[i], cherches)))
            montrees.push_back (static_cast<int> (i));
}

bool ListeProgressions::contient (const juce::StringArray& accords, const juce::StringArray& voulus)
{
    // Les accords voulus a la suite dans la progression ; le dernier peut n'etre que le debut d'un chiffrage. Les
    // majuscules comptent (ii n'est pas II). Rien de voulu : oui.
    const int n = accords.size(), k = voulus.size();
    if (k == 0)
        return true;
    for (int debut = 0; debut + k <= n; ++debut)
    {
        bool ok = true;
        for (int j = 0; j < k && ok; ++j)
            ok = j + 1 < k ? accords[debut + j] == voulus[j] : accords[debut + j].startsWith (voulus[j]);
        if (ok)
            return true;
    }
    return false;
}

void ListeProgressions::chercher (const juce::String& texte)
{
    juce::StringArray voulus;
    voulus.addTokens (texte.replace (",", " ").replace ("-", " "), " ", "");
    voulus.removeEmptyStrings();
    voulus.trim();
    if (recherche.getText() != texte)
        recherche.setText (texte, juce::dontSendNotification);
    if (voulus == cherches)
        return;
    cherches = voulus;
    filtrer();
    boite.updateContent();
    boite.deselectAllRows();
    essai = -1;
    if (jouee >= 0 && rangeeDe (jouee) >= 0)
        boite.scrollToEnsureRowIsOnscreen (rangeeDe (jouee));
    boite.repaint();
    repaint();
}

int ListeProgressions::ligneDe (int rangee) const noexcept
{
    return rangee >= 0 && rangee < nbMontrees() ? montrees[static_cast<size_t> (rangee)] : -1;
}

int ListeProgressions::rangeeDe (int ligne) const noexcept
{
    const auto it = std::lower_bound (montrees.begin(), montrees.end(), ligne);
    return it != montrees.end() && *it == ligne ? static_cast<int> (it - montrees.begin()) : -1;
}

juce::String ListeProgressions::chiffrage (int ligne) const
{
    return ligne >= 0 && ligne < static_cast<int> (textes.size()) ? textes[static_cast<size_t> (ligne)] : juce::String();
}

juce::String ListeProgressions::etiquette (int ligne) const
{
    // Le style ou la progression est la plus courante, avec son score (etape H, regle style-score), s'il depasse 1 ;
    // sinon la rotation d'une boucle deja listee (etape G). Les familles de fonctions ont leur texte (famillesTexte).
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    if (vue->notee)
    {
        const auto meilleur = std::max_element (l.scores.begin(), l.scores.end());
        if (*meilleur >= static_cast<float> (compost::seuilFiltreStyle))
            return nomStyle (static_cast<int> (meilleur - l.scores.begin())) + " " + scoreTexte (*meilleur);
    }
    return l.rotationDe >= 0 ? utf8 ("rotation du ") + juce::String (l.rotationDe + 1) : juce::String();
}

juce::String ListeProgressions::famillesTexte (int ligne) const
{
    if (vue == nullptr || ! vue->familles || ligne < 0 || ligne >= nbLignes())
        return {};
    return utf8 (compost::nomsFamilles (vue->lignes[static_cast<size_t> (ligne)].familles));
}

juce::String ListeProgressions::texteLigne (int ligne) const
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    return juce::String (ligne + 1) + "  " + chiffrage (ligne) + "  " + partTexte (vue->lignes[static_cast<size_t> (ligne)].part)
           + (etiquette (ligne).isNotEmpty() ? "  " + etiquette (ligne) : juce::String())
           + (famillesTexte (ligne).isNotEmpty() ? "  [" + famillesTexte (ligne) + "]" : juce::String());
}

juce::String ListeProgressions::getTooltipForRow (int rangee)
{
    const int ligne = ligneDe (rangee);
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    juce::String t;
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    t << utf8 ("N° ") << (ligne + 1) << " : " << chiffrage (ligne) << utf8 (". Part du style : ") << partTexte (l.part)
      << utf8 (" (probabilité du modèle de style, pas un nombre de morceaux).");
    if (vue->notee)
    {
        // Les styles du plus au moins courant : 1 = aussi courante qu'en moyenne des styles.
        std::array<int, compost_plugin::nbStylesPeses> ordre {};
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            ordre[static_cast<size_t> (k)] = k;
        std::stable_sort (ordre.begin(), ordre.end(), [&] (int a, int b) { return l.scores[static_cast<size_t> (a)] > l.scores[static_cast<size_t> (b)]; });
        t << utf8 (" Scores de style (1 = aussi courante qu'en moyenne) : ");
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            t << (k > 0 ? ", " : "") << nomStyle (ordre[static_cast<size_t> (k)]) << " " << scoreTexte (l.scores[static_cast<size_t> (ordre[static_cast<size_t> (k)])]);
        t << ".";
    }
    if (vue->familles && l.familles != 0)
    {
        t << utf8 (" Familles de fonctions : ");
        bool premiere = true;
        for (int k = 0; k < compost::nbFamilles; ++k)
            if ((l.familles & (1u << k)) != 0)
            {
                t << (premiere ? "" : ", ") << utf8 (compost::familles()[static_cast<size_t> (k)].nom);
                premiere = false;
            }
        t << ".";
    }
    if (l.rotationDe >= 0)
        t << utf8 (" Même boucle que le n° ") << (l.rotationDe + 1) << utf8 (", jouée à partir d'une autre case.");
    t << utf8 (" Clic : l'entendre et l'essayer. Reclic : la garder.");
    return t;
}

void ListeProgressions::paintListBoxItem (int rangee, juce::Graphics& g, int largeur, int hauteur, bool selectionnee)
{
    const int ligne = ligneDe (rangee);
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return;
    const bool joue = ligne == jouee;
    if (selectionnee)
    {
        g.setColour (c::line);
        g.fillRect (0, 0, largeur, hauteur);
    }
    // Premiere ligne : rang, accords, style, part. Seconde, en petit sous les accords : les familles de fonctions.
    auto tout = juce::Rectangle<int> (0, 0, largeur, hauteur).reduced (6, 2);
    auto zone = tout.removeFromTop (juce::jmin (20, tout.getHeight()));
    auto dessous = tout;
    g.setFont (droz::ui::body (12.0f));
    g.setColour (joue ? c::accent : c::dim);
    g.drawText (juce::String (ligne + 1), zone.removeFromLeft (30), juce::Justification::centredRight);
    zone.removeFromLeft (10);
    dessous.removeFromLeft (40);
    g.setColour (joue ? c::accent : c::dim);
    g.drawText (partTexte (vue->lignes[static_cast<size_t> (ligne)].part), zone.removeFromRight (54), juce::Justification::centredRight);
    const auto e = etiquette (ligne);
    // L'etiquette (style le plus courant et son score, ou rotation) des qu'il reste assez de place pour les accords.
    if (e.isNotEmpty() && zone.getWidth() >= 150)
        g.drawText (e, zone.removeFromRight (72), juce::Justification::centredRight, true);
    g.setFont (droz::ui::body (14.0f));
    g.setColour (joue ? c::accent : c::text);
    g.drawText (chiffrage (ligne), zone, juce::Justification::centredLeft, true);
    if (const auto f = famillesTexte (ligne); f.isNotEmpty() && dessous.getHeight() >= 8)
    {
        g.setFont (droz::ui::body (12.0f));
        g.setColour (joue ? c::accent : c::dim);
        g.drawText (f, dessous, juce::Justification::centredLeft, true);
    }
}

bool ListeProgressions::aJour() const
{
    // La liste vaut pour les reglages courants (gamme, style, sons, longueur, cases fixees) : sinon, elle se recalcule.
    return vue != nullptr && compost_plugin::memeListe (vue->contexte, processor.contexteCourant());
}

void ListeProgressions::cliquer (int ligne)
{
    // Le geste unique (etape R) : le premier clic fait entendre et met a l'essai, le second sur la meme ligne la garde.
    if (ligne >= 0 && ligne == essai)
        choisir (ligne);
    else
        preselectionner (ligne);
}

void ListeProgressions::preselectionner (int ligne)
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes() || ! aJour())
        return;
    essai = ligne;
    if (rangeeDe (ligne) >= 0)
        boite.selectRow (rangeeDe (ligne));
    processor.ecouterProgression (vue->lignes[static_cast<size_t> (ligne)].cases);
}

bool ListeProgressions::choisir (int ligne)
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes() || ! aJour())
        return false;
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    if (rangeeDe (ligne) >= 0)
        boite.selectRow (rangeeDe (ligne));
    essai = -1;
    const bool ok = processor.choisirDansListe (l.cases, l.debut + l.part / 2.0);
    relever();
    return ok;
}

void ListeProgressions::resized()
{
    // De haut en bas : ce que montre la liste (et le filtre de style d'un etat d'avant), la recherche et la famille cote a
    // cote, la liste, l'aide du geste.
    auto zone = getLocalBounds();
    zoneInfo = zone.removeFromTop (16);
    if (sansFiltreStyle.isVisible())
        sansFiltreStyle.setBounds (zoneInfo.removeFromRight (juce::jmin (170, zoneInfo.getWidth() / 2)).withHeight (16));
    zone.removeFromTop (4);
    auto filtres = zone.removeFromTop (m::row);
    zone.removeFromTop (6);
    const int moitie = (filtres.getWidth() - m::gap / 2) / 2;
    recherche.setBounds (filtres.removeFromLeft (moitie));
    filtres.removeFromLeft (m::gap / 2);
    filtreFam.setBounds (filtres);
    zoneAide = zone.removeFromBottom (18);
    zone.removeFromBottom (4);
    boite.setBounds (zone);
}

void ListeProgressions::paint (juce::Graphics& g)
{
    g.setFont (droz::ui::body (12.0f));
    g.setColour (c::dim);
    const bool chef = valeur (processor, "mode") == 0;
    juce::String texte = info;
    if (! chef)
        texte = utf8 ("Pupitre : la progression se choisit sur le chef.");
    else if (vue == nullptr || ! aJour())
        texte = utf8 ("Le chef classe les progressions...");
    g.drawText (texte, zoneInfo, juce::Justification::centredLeft, true);
    juce::String aide = essai >= 0 ? utf8 ("À l'essai : recliquer la ligne pour la garder.") : utf8 ("Clic : entendre et essayer. Reclic : garder.");
    if (chef && vue != nullptr && (filtreVu >= 0 || filtreFamilleVu >= 0 || ! cherches.isEmpty()) && aJour())
        aide = (filtreVu >= 0 && ! vue->notee) ? utf8 ("Scores de style indisponibles : filtre sans effet.")
               : (filtreFamilleVu >= 0 && ! vue->familles) ? utf8 ("Familles indisponibles : filtre sans effet.")
                                                            : juce::String (nbMontrees()) + utf8 (" sur ") + juce::String (nbLignes());
    if (chef && vue != nullptr && aJour() && ! cherches.isEmpty() && nbMontrees() == 0)
        aide = utf8 ("Aucune progression de la liste ne joue ces accords à la suite.");
    const bool rare = chef && horsListe && aJour();
    if (rare)
        aide = utf8 ("Jouée : hors de la liste (plus rare).");
    g.setColour (rare ? c::accent : c::dim);
    g.drawText (aide, zoneAide, juce::Justification::centredLeft, true);
}

//==============================================================================
BandeParties::BandeParties (PluginProcessor& p) : processor (p)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

int BandeParties::nbCases() const
{
    return processor.formeEnBoucle() ? PluginProcessor::nbEmplacements : static_cast<int> (processor.planDeForme().suite.size());
}

int BandeParties::emplacementDe (int i) const
{
    if (processor.formeEnBoucle())
        return i;
    const auto& suite = processor.planDeForme().suite;
    return i >= 0 && i < static_cast<int> (suite.size()) ? suite[static_cast<size_t> (i)] : -1;
}

juce::String BandeParties::nomCase (int i) const
{
    const int e = emplacementDe (i);
    const auto& noms = processor.planDeForme().emplacements;
    return e >= 0 && e < static_cast<int> (noms.size()) ? compost_plugin::accentuer (noms[static_cast<size_t> (e)]) : juce::String();
}

juce::Rectangle<int> BandeParties::zoneCase (int i) const
{
    const int n = nbCases();
    if (n <= 0 || i < 0 || i >= n)
        return {};
    constexpr int ecart = 4;
    const int l = (getWidth() - (n - 1) * ecart) / n;
    return { i * (l + ecart), 0, l, getHeight() };
}

int BandeParties::caseSous (juce::Point<int> p) const
{
    for (int i = 0; i < nbCases(); ++i)
        if (zoneCase (i).contains (p))
            return i;
    return -1;
}

int BandeParties::caseJouee() const
{
    const int courant = processor.emplacementCourant();
    if (processor.formeEnBoucle())
        return courant;
    const int position = processor.partieDansLaForme();
    return position >= 0 && position < nbCases() && emplacementDe (position) == courant ? position : -1;
}

bool BandeParties::actualiser()
{
    // Ce qui change le dessin : la forme, la partie jouee, l'emplacement, et en lecture enchainee la case du cycle.
    const bool avance = processor.apvts.getRawParameterValue ("enchainer")->load() > 0.5f && processor.vuLecture.load();
    juce::String cle;
    cle << valeur (processor, "forme") << "/" << processor.emplacementCourant() << "/" << processor.partieDansLaForme() << "/"
        << (avance ? processor.vuCase.load() : -1) << "/" << (avance ? processor.vuCases.load() : 0) << "/" << survolee;
    if (cle == vu)
        return false;
    vu = cle;
    repaint();
    return true;
}

void BandeParties::paint (juce::Graphics& g)
{
    const int n = nbCases();
    const int jouee = caseJouee();
    const int courant = processor.emplacementCourant();
    const bool avance = processor.apvts.getRawParameterValue ("enchainer")->load() > 0.5f && processor.vuLecture.load();
    for (int i = 0; i < n; ++i)
    {
        const auto zone = zoneCase (i).toFloat().reduced (0.5f);
        const bool pleine = i == jouee;
        const bool soeur = ! pleine && emplacementDe (i) == courant; // meme emplacement que la partie jouee
        if (pleine)
        {
            g.setColour (c::accent);
            g.fillRoundedRectangle (zone, m::corner);
        }
        else
        {
            g.setColour (i == survolee ? c::line : c::panel);
            g.fillRoundedRectangle (zone, m::corner);
            g.setColour (soeur ? c::accent : (i == survolee ? c::dim : c::line));
            g.drawRoundedRectangle (zone, m::corner, soeur ? 1.5f : 1.0f);
        }
        // Le nom en capitales de droz::ui ; trop large : un corps plus petit, puis coupe.
        const auto texte = droz::ui::upper (nomCase (i));
        auto police = droz::ui::caps (10.0f);
        if (juce::GlyphArrangement::getStringWidth (police, texte) > zone.getWidth() - 6.0f)
            police = droz::ui::caps (8.5f);
        g.setFont (police);
        g.setColour (pleine ? c::background : (soeur ? c::text : c::dim));
        g.drawText (texte, zoneCase (i).reduced (3, 0), juce::Justification::centred, true);
        // Enchainer en lecture : un filet sous la partie jouee avance avec le cycle.
        if (pleine && avance && processor.vuCases.load() > 0 && processor.vuCase.load() >= 0)
        {
            const float part = static_cast<float> (processor.vuCase.load() + 1) / static_cast<float> (processor.vuCases.load());
            g.setColour (c::background.withAlpha (0.6f));
            g.fillRect (zone.withTop (zone.getBottom() - 3.0f).withWidth (zone.getWidth() * juce::jlimit (0.0f, 1.0f, part)));
        }
    }
}

void BandeParties::mouseUp (const juce::MouseEvent& e)
{
    if (const int i = caseSous (e.getPosition()); i >= 0)
    {
        processor.choisirPartie (i);
        actualiser();
    }
}

void BandeParties::mouseMove (const juce::MouseEvent& e)
{
    survolee = caseSous (e.getPosition());
    actualiser();
}

void BandeParties::mouseExit (const juce::MouseEvent&)
{
    survolee = -1;
    actualiser();
}

juce::String BandeParties::getTooltip()
{
    const int i = survolee;
    if (i < 0)
        return utf8 ("Les parties de la forme, dans l'ordre. Clic : la partie jouée (ses réglages et sa progression reviennent).");
    const int e = emplacementDe (i);
    juce::String t = nomCase (i) + utf8 (" : partie ") + juce::String (i + 1) + utf8 (" de la forme, emplacement ") + juce::String (e + 1)
                     + utf8 (" (un pad : réglage Emplacement = ") + juce::String (e + 1) + ").";
    int memes = 0;
    for (int k = 0; k < nbCases(); ++k)
        memes += emplacementDe (k) == e ? 1 : 0;
    if (memes > 1 && ! processor.formeEnBoucle())
        t << utf8 (" Ses ") << memes << utf8 (" passages partagent la même progression et les mêmes réglages.");
    t << utf8 (" Clic : la jouer.");
    return t;
}

//==============================================================================
Crans::Crans()
{
    curseur.setSliderSnapsToMousePosition (true);
    addAndMakeVisible (curseur);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Crans::resized()
{
    curseur.setVisible (! compact);
    curseur.setBounds (compact ? getLocalBounds() : getLocalBounds().removeFromTop (hauteurCurseur));
}

juce::Rectangle<float> Crans::zoneOption (int i) const
{
    auto zone = getLocalBounds().toFloat();
    if (libelleCompact.isNotEmpty())
        zone.removeFromLeft (juce::GlyphArrangement::getStringWidth (droz::ui::body (12.0f), libelleCompact) + 8.0f);
    const int n = juce::jmax (1, options.size());
    const float l = zone.getWidth() / static_cast<float> (n);
    return { zone.getX() + l * static_cast<float> (i), zone.getY(), l, zone.getHeight() };
}

float Crans::xOption (int i) const
{
    if (compact)
        return zoneOption (i).getCentreX();
    return static_cast<float> (curseur.getX()) + static_cast<float> (curseur.getPositionOfValue (curseur.getMinimum() + i));
}

void Crans::paint (juce::Graphics& g)
{
    const int n = options.size();
    if (n == 0)
        return;
    const float alpha = isEnabled() ? 1.0f : 0.35f;
    if (compact)
    {
        // Une rangee d'options, la courante sur fond clair (les crans eux-memes) ; le libelle devant, en gris.
        const auto police = droz::ui::body (12.0f);
        g.setFont (police);
        if (libelleCompact.isNotEmpty())
        {
            g.setColour (c::dim.withMultipliedAlpha (alpha));
            g.drawText (libelleCompact, getLocalBounds().toFloat().withWidth (juce::GlyphArrangement::getStringWidth (police, libelleCompact) + 4.0f),
                        juce::Justification::centredLeft, false);
        }
        const int courante = choisie();
        g.setColour (c::line.withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (zoneOption (0).getUnion (zoneOption (n - 1)).reduced (0.5f), 3.0f, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            const auto z = zoneOption (i);
            if (i == courante)
            {
                g.setColour (c::accent.withMultipliedAlpha (alpha));
                g.fillRoundedRectangle (z.reduced (2.0f), 3.0f);
            }
            g.setColour ((i == courante ? c::background : c::dim).withMultipliedAlpha (alpha));
            g.drawText (options[i], z, juce::Justification::centred, false);
        }
        return;
    }
    // Un petit trait a chaque cran, de part et d'autre de la piste (le curseur la dessine par-dessus).
    const float cy = static_cast<float> (curseur.getY()) + static_cast<float> (curseur.getHeight()) * 0.5f;
    g.setColour (c::line.withMultipliedAlpha (alpha));
    for (int i = 0; i < n; ++i)
        g.fillRect (juce::Rectangle<float> (xOption (i) - 1.0f, cy - 5.0f, 2.0f, 10.0f));

    // Les options sous le curseur, la courante en clair ; aucune ne deborde du composant.
    const auto police = droz::ui::body (12.0f);
    g.setFont (police);
    const int courante = choisie();
    for (int i = 0; i < n; ++i)
    {
        const float l = juce::GlyphArrangement::getStringWidth (police, options[i]) + 4.0f;
        const float x = juce::jlimit (0.0f, juce::jmax (0.0f, static_cast<float> (getWidth()) - l), xOption (i) - l * 0.5f);
        g.setColour ((i == courante ? c::text : c::dim).withMultipliedAlpha (alpha));
        g.drawText (options[i], juce::Rectangle<float> (x, static_cast<float> (hauteurCurseur), l, static_cast<float> (hauteurOptions)),
                    juce::Justification::centred, false);
    }
}

void Crans::mouseUp (const juce::MouseEvent& e)
{
    // Un clic sur une option la choisit. Un geste complet pour l'hote et les macros (etape XM : l'attache seule n'en fait
    // pas, le clic passait pour une automation).
    if (! isEnabled() || options.isEmpty() || e.mouseWasDraggedSinceMouseDown())
        return;
    int meilleure = 0;
    for (int i = 1; i < options.size(); ++i)
        if (std::abs (xOption (i) - e.position.x) < std::abs (xOption (meilleure) - e.position.x))
            meilleure = i;
    {
        const juce::Slider::ScopedDragNotification geste (curseur);
        curseur.setValue (curseur.getMinimum() + meilleure, juce::sendNotificationSync);
    }
    if (surChoix)
        surChoix();
    repaint();
}

//==============================================================================
namespace
{
// Le de (retour 5 de Fx : "Nouvelle" devient un symbole) : une face de cinq, les points en creux.
juce::Path faceDeDe()
{
    juce::Path p;
    p.addRoundedRectangle (0.0f, 0.0f, 20.0f, 20.0f, 4.0f);
    for (const auto& point : { juce::Point<float> (5.5f, 5.5f), { 14.5f, 5.5f }, { 10.0f, 10.0f }, { 5.5f, 14.5f }, { 14.5f, 14.5f } })
        p.addEllipse (point.x - 1.9f, point.y - 1.9f, 3.8f, 3.8f);
    p.setUsingNonZeroWinding (false);
    return p;
}

} // namespace

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      cycle (p),
      selecteur (p),
      liste (p)
{
    processor.rafraichirTableAffichee(); // etape AA : cache de la table avant le premier dessin
    addAndMakeVisible (contenu);
    contenu.peindre = [this] (juce::Graphics& g) { peindre (g); };
    auto& ici = contenu;

    contenu.clic = [this] (juce::Point<int> position)
    {
        // Le nom d'un role, dans le bandeau des motifs : ses reglages s'affichent (comme un clic sur sa portee, etape AA).
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (zonesRoles[static_cast<size_t> (r)].contains (position))
                processor.afficherRole (r);
    };
    contenu.doubleClic = [this] (juce::Point<int> position)
    {
        // Etape AA : un double-clic sur le nom d'un role : cette piste joue ce role.
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (zonesRoles[static_cast<size_t> (r)].contains (position) && processor.roleDeLaPiste() != r)
                processor.choisirRole (r);
    };

    contenu.aide = [this] (juce::Point<int> position)
    {
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (zonesRoles[static_cast<size_t> (r)].contains (position))
                return utf8 ("Clic : les réglages de ") + utf8 (nomDuRole (r)) + utf8 (" s'affichent dessous. Double-clic : cette piste joue ce rôle (marque orange).");
        return juce::String();
    };

    // groupes : des intitules dans le menu (nom, nombre d'options), dans l'ordre des valeurs du reglage ; libelle nul :
    // pas de libelle au-dessus (bandeau des motifs : le nom du role est dessine a part).
    using Groupes = std::initializer_list<std::pair<const char*, int>>;
    const auto menu = [&] (juce::ComboBox& boite, const char* id, const char* libelle, const char* aide, Groupes groupes = {})
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)); choix != nullptr && groupes.size() > 0)
        {
            int k = 0;
            for (const auto& groupe : groupes)
            {
                boite.addSectionHeading (utf8 (groupe.first));
                for (int j = 0; j < groupe.second && k < choix->choices.size(); ++j, ++k)
                    boite.addItem (choix->choices[k], k + 1);
            }
            jassert (k == choix->choices.size());
        }
        else if (choix != nullptr)
            boite.addItemList (choix->choices, 1);
        else if (auto* entier = dynamic_cast<juce::AudioParameterInt*> (p.apvts.getParameter (id)); entier != nullptr && boite.getNumItems() == 0)
            for (int v = entier->getRange().getStart(); v <= entier->getRange().getEnd(); ++v)
                boite.addItem (juce::String (v), v - entier->getRange().getStart() + 1); // deja rempli (etendue) : garde ses textes
        boite.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (boite);
        attachesMenus.push_back (std::make_unique<AttacheMenu> (p.apvts, id, boite));
        if (libelle != nullptr)
            libelles.push_back ({ utf8 (libelle), &boite, {} });
    };
    const auto curseur = [&] (juce::Slider& s, const char* id, const char* libelle, const char* aide, int largeurTexte)
    {
        s.setTextBoxStyle (s.getTextBoxPosition(), false, largeurTexte, m::row);
        s.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (s);
        attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, id, s)); // double-clic : valeur par defaut
        libelles.push_back ({ utf8 (libelle), &s, {} });
    };
    // Curseur a crans (retour 7) : les options du parametre, ou des noms courts donnes ici (l'info-bulle dit tout).
    const auto crans = [&] (Crans& x, const char* id, const char* libelle, const char* aide, juce::StringArray options = {})
    {
        if (options.isEmpty())
        {
            if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
                options = choix->choices;
            else if (auto* entier = dynamic_cast<juce::AudioParameterInt*> (p.apvts.getParameter (id)))
                for (int v = entier->getRange().getStart(); v <= entier->getRange().getEnd(); ++v)
                    options.add (juce::String (v));
        }
        x.options = options;
        x.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (x);
        attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, id, x.curseur)); // double-clic : defaut
        x.curseur.onValueChange = [&x] { x.repaint(); };
        libelles.push_back ({ utf8 (libelle), &x, {} });
    };

    // Bandeau superieur (etape W) : les reglages essentiels de l'instance. Le role se choisit en cliquant sa portee.
    crans (mode, "mode", "Mode",
           "Chef : compose la progression et l'impose. Pupitre : joue la partie de son rôle (cliquer sa portée), montre les "
           "autres en gris et les réglages de son rôle (ce qu'on y change va au chef). Défaut : Chef.");
    crans (redemarrage, "redemarrage", "Redémarrage",
           "Quand un changement s'entend (un autre accord, une autre progression, un réglage). Instantané : tout de suite, les "
           "notes en cours sont coupées proprement. Mesure : au début de la mesure suivante. Cycle : au retour du cycle. "
           "Les pupitres suivent le chef. Défaut : Instantané (un morceau d'avant la 0.1.11 garde Mesure).");
    {
        // Taille (retours 1 et 2 du 04/12) : un petit menu, 50 a 200 % ; le coin regle entre les paliers.
        for (int k = 0; k < nbPaliers; ++k)
            taille.addItem (juce::String (juce::roundToInt (paliers[k] * 100.0f)) + " %", k + 1);
        taille.setTooltip (utf8 ("Taille de la fenêtre, de 50 à 200 %. Le coin en bas à droite règle entre les paliers ; la taille "
                                 "est gardée avec le morceau. Défaut : 100 %."));
        taille.onChange = [this]
        {
            if (const int id = taille.getSelectedId(); id >= 1 && id <= nbPaliers)
                choisirEchelle (paliers[id - 1]);
        };
        ici.addAndMakeVisible (taille);
        libelles.push_back ({ utf8 ("Taille"), &taille, {} });
    }
    menu (tonique, "tonique", "Tonique", "Transpose la progression. Défaut : La.");
    {
        // Gamme : modes diatoniques du plus sombre au plus lumineux, puis les autres par familles, chacune dans le meme
        // sens (etape R, retour 3), sous un intitule chacune.
        const auto noms = PluginProcessor::nomsDesModes();
        for (int e = 0; e < compost_plugin::nbEntreesModes; ++e)
        {
            const auto& entree = compost_plugin::ordreDesModes[e];
            if (entree.intitule != nullptr)
                gamme.addSectionHeading (utf8 (entree.intitule));
            else if (const int r = compost_plugin::rangDuMode (entree.mode); r >= 0)
                gamme.addItem (noms[r], r + 1);
        }
        gamme.setTooltip (utf8 ("Le mode : les accords sont ceux de la gamme. Modes diatoniques du plus sombre (Locrien) au plus "
                                "lumineux (Lydien), puis les autres par familles, chacune dans le même sens (degrés abaissés "
                                "d'abord). Défaut : Eolien (mineur naturel)."));
        ici.addAndMakeVisible (gamme);
        attacheGamme = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("gamme"),
            [this] (float v) { gamme.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        gamme.onChange = [this]
        {
            if (const int id = gamme.getSelectedId(); id > 0 && attacheGamme != nullptr)
                attacheGamme->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheGamme->sendInitialUpdate();
        libelles.push_back ({ utf8 ("Mode"), &gamme, {} }); // etape X : "Tonalite et mode" (le reglage garde son nom)
    }
    // Etiquettes de style de la banque (etape X) : chacune est un poids "poids_..." ; allumee = 100 %, eteinte = 0 %.
    // Plusieurs allumees se melangent a parts egales ; aucune = tous les styles (PluginProcessor, poidsEffectifs).
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        auto& b = etiquettes[static_cast<size_t> (k)];
        b.setButtonText (nomEtiquette (k));
        b.setClickingTogglesState (false);
        b.setTooltip (utf8 ("Style ") + nomStyle (k)
                      + utf8 (" : allumé, ses enchaînements mesurés classent la liste et guident le dé (poids 100 %). Plusieurs "
                              "allumés se mélangent ; aucun : tous les styles. Ce n'est pas une porte : toutes les progressions "
                              "restent dans la liste. Chaque style est un réglage automatisable (Poids ")
                      + nomStyle (k).toLowerCase() + utf8 (", de 0 à 100 %). Défaut : Pop rock seul."));
        b.onClick = [this, k] { basculerStyle (k); };
        ici.addAndMakeVisible (b);
    }
    releverStyles();
    curseur (rang, "rang", "Commune → Rare",
             "Où chercher la progression, de la plus commune (à gauche) à la plus rare (à droite), en part du style : "
             "le milieu (50 %) est la progression médiane du style tel qu'il est mesuré ; au-delà de la liste, les rares. "
             "Glisser vise une progression (la graine revient à 0). Double-clic : 50 %.", 56);
    rang.onDragStart = [this]
    {
        // Glisser le curseur vise une progression precise : la graine revient a 0 (sinon le de tire autour).
        if (valeur (processor, "graine") != 0)
            if (auto* param = processor.apvts.getParameter ("graine"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (0.0f);
                param->endChangeGesture();
            }
    };
    curseur (graine, "graine", "Graine",
             "0 : la progression visée par le curseur Commune → Rare. Autre valeur (1 à 9999) : une voisine tirée près du "
             "rang, toujours la même pour une valeur. Automatisable et mappable dans Live. Double-clic : 0.", 44);

    de.setShape (faceDeDe(), false, true, false);
    de.setTooltip (utf8 ("Hasard : tire une autre progression près de la position Commune → Rare (à plus ou moins 5 % du "
                         "style), mêmes réglages. Le tirage change la graine (paramètre Graine de l'hôte) : il se retrouve, s'automatise et se mappe."));
    de.onClick = [this] { nouvelleGraine(); };
    ici.addAndMakeVisible (de);

    // Forme du morceau (etape X, retour 6 de Fx sur la 0.1.5 ; PALIER-4.md 6) : le menu des formes, la bande des parties
    // (qui remplace les 8 emplacements), Enchainer.
    forme.setTooltip (utf8 ("La forme du morceau : ses parties (Intro, Couplet, Refrain...) dans l'ordre. Chaque partie garde sa "
                            "progression et ses réglages ; deux parties de même nom partagent les leurs. Classées de la plus "
                            "courante à la plus rare (sources dans le savoir de Compost), celles des styles allumés d'abord. "
                            "Boucle : une seule partie et 8 emplacements, comme avant. Automatisable (Forme du morceau). Défaut : Boucle."));
    attacheForme = std::make_unique<juce::ParameterAttachment> (
        *p.apvts.getParameter ("forme"), [this] (float v) { forme.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
    forme.onChange = [this]
    {
        if (const int id = forme.getSelectedId(); id > 0 && id - 1 != valeur (processor, "forme"))
        {
            processor.choisirForme (id - 1);
            parties.actualiser();
        }
    };
    releverFormes();
    attacheForme->sendInitialUpdate();
    ici.addAndMakeVisible (forme);
    libelles.push_back ({ utf8 ("Forme du morceau"), &forme, {} });
    ici.addAndMakeVisible (parties);
    ici.addAndMakeVisible (macros); // etape XM
    libelles.push_back ({ utf8 ("Parties : clic, la partie jouée (un pad par partie)"), &parties, {} });
    enchainer.setButtonText (utf8 ("Enchaîner"));
    enchainer.setTooltip (utf8 ("Allumé : en lecture, les parties de la forme s'enchaînent seules, chacune joue un tour de son cycle "
                                "puis la suivante prend la main (au retour du cycle). Éteint : la partie jouée se choisit à la main "
                                "ou par pad (réglage Emplacement). Automatisable. Défaut : éteint."));
    ici.addAndMakeVisible (enchainer);
    attacheEnchainer = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "enchainer", enchainer);

    ici.addAndMakeVisible (liste);
    ici.addAndMakeVisible (cycle);
    cycle.setTooltip (utf8 ("La partition : une portée par rôle, ce que chacun joue sur le cycle. Clic sur une portée ou son nom : cette piste joue ce rôle. Clic sur une case : l'entendre et choisir son accord ; clic sur une note : l'entendre seule."));
    cycle.clic = [this] (int i) { ouvrirSelecteur (i); };

    // Bandeau du bas : les motifs de chaque role, puis les autres reglages du role choisi.
    menu (accords, "accords", "Accords", "Longueur du cycle, de 2 à 8 accords. Défaut : 4.");
    crans (sons, "sons", "Sons", "Triades ou accords de quatre sons. Défaut : Triades.");
    crans (duree, "duree_accord", "Durée",
           "Durée d'un accord : 1/2, 1, 2 ou 4 mesures (le rythme harmonique). Une case peut avoir la sienne (Durée de cet accord, "
           "dans le bandeau des accords). Défaut : 4 mesures.",
           { "1/2", "1", "2", "4" });
    curseur (gateAccords, "accords_gate", "Gate",
             "Gate des accords : la part de chaque frappe du motif qui sonne. 100 % : le motif tel qu'il est écrit (un plaqué tient "
             "tout l'accord) ; moins : plus détaché. Double-clic : 100 %.", 44);
    {
        // Motif : par groupes d'usage de la base, sous un intitule chacun, du plus simple au plus dense dans un groupe.
        const auto noms = PluginProcessor::nomsDesMotifs();
        for (const auto& entree : compost_plugin::ordreDesMotifs (compost_plugin::baseEmbarquee()))
        {
            if (entree.rang < 0)
                motif.addSectionHeading (utf8 (entree.intitule.c_str()));
            else
                motif.addItem (noms[entree.rang], entree.rang + 1);
        }
        motif.setTooltip (utf8 ("Motif d'accords : comment chaque accord est joué pendant sa durée. Rangés par familles "
                                "(tenus, pop rock folk, basse et accord, contretemps, funk, afro-latins, jazz, arpèges), "
                                "du plus simple au plus dense dans chacune ; le curseur au-dessus les parcourt tous, du plus "
                                "simple au plus dense. Un motif plus court que l'accord se répète, plus long il est coupé. "
                                "Défaut : Plaqué."));
        ici.addAndMakeVisible (motif);
        attacheMotif = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("motif"),
            [this] (float v) { motif.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        motif.onChange = [this]
        {
            if (const int id = motif.getSelectedId(); id > 0 && attacheMotif != nullptr)
                attacheMotif->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheMotif->sendInitialUpdate();
    }
    crans (texture, "texture", "Conduite des voix",
           "Comment les notes passent d'un accord au suivant. Classique : chaque voix a son chemin, comme un chœur (elles "
           "évitent quintes et octaves parallèles, unissons et mouvements directs ; au moins quatre voix en automatique). "
           "En bloc : les voix bougent ensemble, comme un pad ou un power chord (parallèles, unissons, directes permis ; "
           "une voix par son de l'accord). Défaut : Classique.");
    texture.curseur.onValueChange = [this]
    {
        texture.repaint();
        contenu.repaint(); // la phrase a cote du curseur dit l'effet du choix courant (retour 11 du 04/12)
    };
    crans (sortie, "sortie", "Sortie",
           "Son rôle : la partie choisie seulement, sur son canal (basse 1, accords 2, arpège 3, mélodie 4, batterie 10). Tous les "
           "rôles : chaque rôle posé (non muet) sur son canal, ensemble, pour une seule piste qui joue tout. Défaut : Son rôle.",
           { utf8 ("Son rôle"), utf8 ("Tous") });
    curseur (ecoute, "temoin", "Écoute",
             "Écoute au casque : le petit son interne, pour entendre sans synthé (clics et batterie compris). Une pré-écoute, "
             "pas une sortie : le vrai son vient du MIDI, vers les instruments du DAW. Son volume ; double-clic : 30 % (défaut).", 44);
    ecoute.setTextValueSuffix (" %");
    // Roles (etape N, paliers/PALIER-3.md) : basse et arpege lies aux accords, calcules par le chef.
    {
        // Etape YB : le menu par familles (ordreDesJeuxBasse) ; les valeurs du reglage restent dans leur ordre (id = rang + 1).
        auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("basse_jeu"));
        for (const auto& entree : compost_plugin::ordreDesJeuxBasse())
        {
            if (entree.rang < 0)
                basseJeu.addSectionHeading (utf8 (entree.intitule.c_str()));
            else if (choix != nullptr && entree.rang < choix->choices.size())
                basseJeu.addItem (choix->choices[entree.rang], entree.rang + 1);
        }
        basseJeu.setTooltip (utf8 ("Jeu de basse : comment la basse joue chaque accord. Suivre le motif : la voix grave, avec le motif "
                                   "d'accords. Tenue : une note par accord. Pédale : la tonique tenue sous tous les accords. Pulsée : "
                                   "la note à chaque temps. Contretemps : entre les temps (house). Croches, Octaves : en croches. "
                                   "Fondamentale-quinte, 1-5-8, Arpège 1-3-5 : une note par temps. Poussée : 1, 3 et le « et » du 4 "
                                   "(pop). Reggae : rien sur le 1. Tumbao : les contretemps du tresillo, l'accord suivant anticipé "
                                   "(salsa). Funk : le 1 appuyé, octaves fantômes. Shuffle : boogie 1 3 5 6 7 6 5 3 en ternaire. "
                                   "Marchante : walking bass. Défaut : Suivre le motif."));
        ici.addAndMakeVisible (basseJeu);
        attacheBasseJeu = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("basse_jeu"),
            [this] (float v) { basseJeu.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        basseJeu.onChange = [this]
        {
            if (const int id = basseJeu.getSelectedId(); id > 0 && attacheBasseJeu != nullptr)
                attacheBasseJeu->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attacheBasseJeu->sendInitialUpdate();
    }
    menu (basseApproche, "basse_approche", "Basse : approche",
          "La note juste avant l'accord suivant. Selon le jeu : diatonique en marchante, aucune sinon. Corpus jazz : tirée "
          "avec les fréquences mesurées dans des walking bass de jazz (FiloBass). Défaut : Selon le jeu.");
    menu (arpegeOrdre, "arpege_ordre", nullptr,
          "Ordre d'arpège : dans quel ordre l'arpège joue les notes de l'accord (sans la basse), de la plus grave à la plus aiguë. Alberti : "
          "bas, haut, milieu, haut. Mélange : chaque note une fois par tour, ordre tiré (toujours le même pour une graine). "
          "Défaut : Montant.",
          { { "Une direction", 2 }, { "Aller-retour", 2 }, { "Vers le centre, vers les bords", 2 }, { "Autour d'une note", 2 }, { "Figures", 2 } });
    menu (arpegeVitesse, "arpege_vitesse", "Vitesse",
          "Durée d'un pas de l'arpège, en valeur de note (triolet, pointée). Défaut : 1/4 (une note par temps).");
    crans (arpegeOctaves, "arpege_octaves", "Octaves",
           "Sur combien d'octaves l'arpège monte (descend, en ordre descendant) avant de repartir. Défaut : 1.");
    curseur (arpegeGate, "arpege_gate", "Gate",
             "Durée de chaque note, en part du pas : moins de 100 % détaché, plus de 100 % lié. Double-clic : 10 % (très détaché).", 44);
    crans (arpegeRedemarrage, "arpege_redemarrage", "Redémarrage",
           "Où l'arpège repart du début : à chaque accord, à chaque mesure, jamais (continu), ou à chaque accord sur la note la "
           "plus proche de la dernière jouée. Défaut : À chaque accord.",
           { utf8 ("Accord"), utf8 ("Mesure"), utf8 ("Continu"), utf8 ("Proche") });
    // Melodie (etape P) : compost::composerMelodie, reglages du chef.
    menu (melodieDensite, "melodie_densite", nullptr,
          "Densité de mélodie : combien de notes chante la mélodie. Rondes : une note par mesure (et par accord). Blanches : une "
          "note par temps fort. Noires : une par temps. Croches : une par temps, et un temps coupé en deux croches par "
          "demi-mesure. Les fins de phrase restent longues. Défaut : Rondes.",
          { { "Du plus calme au plus dense", 4 } });
    {
        // Etape ZM (PALIER-4.md 4.9) : l'etendue montree en notes, du bas vers le haut ; la valeur reste en demi-tons. Les
        // textes avant le menu (qui garde ceux qu'il trouve).
        static const char* const classes[12] = { "Do", "Do#", "R\xc3\xa9", "R\xc3\xa9#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
        const auto nomNote = [] (int h) { return utf8 (classes[((h % 12) + 12) % 12]) + juce::String (h / 12 - 2); };
        for (int v = compost_plugin::ambitusMelodieMin; v <= compost_plugin::ambitusMelodieMax; ++v)
        {
            const int lo = (compost_plugin::registreMelodieBas + compost_plugin::registreMelodieHaut - v) / 2;
            melodieAmbitus.addItem (nomNote (lo) + utf8 (" à ") + nomNote (lo + v), v - compost_plugin::ambitusMelodieMin + 1);
        }
    }
    menu (melodieAmbitus, "melodie_ambitus", "Étendue",
          "Étendue de la mélodie : de sa note la plus grave à la plus aiguë (octaves à la française : Do3 = do du milieu du "
          "piano). Du plus resserré au plus large ; la mélodie reste au milieu de Do3 à Sol4. Défaut : la plus resserrée.");

    crans (melodiePhrase, "melodie_phrase", "Phrase",
           "Longueur d'une phrase en mesures : la mélodie respire et cadence à la fin de chaque phrase, la deuxième reprend "
          "le début de la première. Crans de 1 à 16 mesures (les nombres sous le curseur : 1, 4, 8, 12, 16). Défaut : 4.",
           { "1", "", "", "4", "", "", "", "8", "", "", "", "12", "", "", "", "16" });
    curseur (melodieOrnements, "melodie_ornements", "Ornements",
             "Chance qu'un temps fort qui change d'accord porte une appoggiature ou un retard (une note étrangère qui se "
             "résout). 0 % : que des notes de l'accord sur les temps forts. Double-clic : 0 %.", 44);
    // Etape ZM (retour 15 de Fx du 04/12).
    menu (melodieForme, "melodie_forme", "Forme",
          "Forme de la phrase : comment les durées des notes alternent dans une phrase. Égale : la même densité partout. ab, "
          "aaba, abac, Période (abab) : la phrase coupée en parts, les lettres b et c plus rapides ou plus lentes que a. "
          "Sentence : une idée dite deux fois, puis une suite plus rapide vers la fin. Mélangée : chaque mesure un peu "
          "différente, la même d'une phrase à l'autre. La fin de phrase reste longue. Défaut : Égale.");
    curseur (melodiePassage, "melodie_passage", "Notes de passage",
             "Chance qu'un saut de tierce ou de quarte entre deux notes se remplisse de notes de passage (les notes de la "
             "gamme entre les deux), à la fin de la première. 0 % : aucune. Double-clic : 0 %.", 44);
    curseur (melodieSilences, "melodie_silences", "Silences",
             "Chance qu'une note d'au moins un temps s'arrête à sa moitié et laisse un silence (jamais la dernière note "
             "d'une phrase). 0 % : la mélodie chante sans trou. Double-clic : 0 %.", 44);
    crans (melodieLiees, "melodie_liees", "Notes répétées",
           "Deux mêmes notes qui se suivent dans la mélodie. Liées : une seule note tenue sur les deux. Rejouées : la note "
           "repart. Défaut : Liées.");
    crans (melodieGlide, "melodie_glide", "Glide",
           "Allumé : deux notes différentes qui se suivent se chevauchent un peu (une triple croche), pour qu'un synthé "
           "mono en mode legato glisse de l'une à l'autre (portamento). Le glissement se règle sur le synthé. Défaut : Éteint.");
    // Batterie (etape V, PALIER-4.md 7.2) : reglages du chef, joues par un pupitre Batterie.
    {
        // Patron : par style, du plus simple au plus dense dans chacun (comme le menu Motif).
        const auto& base = compost_plugin::baseEmbarquee();
        for (const auto& entree : compost_plugin::ordreDesPatrons (base))
        {
            if (entree.rang < 0)
                batteriePatron.addSectionHeading (utf8 (entree.intitule.c_str()));
            else if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("batterie_patron")))
                batteriePatron.addItem (choix->choices[entree.rang], entree.rang + 1);
        }
        batteriePatron.setTooltip (utf8 ("Patron de batterie : un rythme relevé dans une source par style (Native Instruments, "
                                         "MusicRadar, Wikipedia...), du plus simple au plus dense dans chaque style ; le curseur "
                                         "au-dessus les parcourt tous, du plus simple au plus dense. Il se répète sur "
                                         "tout le cycle, en 4/4 (hors 4/4, la batterie se tait). NI : Native Instruments. Défaut : Rock simple."));
        ici.addAndMakeVisible (batteriePatron);
        attachePatron = std::make_unique<juce::ParameterAttachment> (
            *p.apvts.getParameter ("batterie_patron"),
            [this] (float v) { batteriePatron.setSelectedId (juce::roundToInt (v) + 1, juce::dontSendNotification); });
        batteriePatron.onChange = [this]
        {
            if (const int id = batteriePatron.getSelectedId(); id > 0 && attachePatron != nullptr)
                attachePatron->setValueAsCompleteGesture (static_cast<float> (id - 1));
        };
        attachePatron->sendInitialUpdate();
    }
    crans (batterieBasseKick, "batterie_basse_kick", "Basse et kick",
           "Comment la basse (un jeu de basse choisi) se cale sur le kick. Libre : elle garde son jeu. Suit : une note sur chaque "
           "kick (rock, funk, trap, drum and bass). Évite : une note entre deux kicks, coupée au kick suivant (house, techno). "
           "Sans effet si la basse suit le motif (choisir un jeu de basse) ou hors 4/4. Défaut : Libre.",
           { utf8 ("Libre"), utf8 ("Suit"), utf8 ("Évite") });
    crans (batterieVitesse, "batterie_vitesse", "Vitesse",
           "Vitesse de lecture du patron, calée sur la mesure : x2 le joue deux fois par mesure, x4 quatre fois ; /2 étale une "
           "mesure du patron sur deux, /4 sur quatre. Le remplissage garde sa vitesse. Comme la macro Vitesse du rack FLX_MIDI. "
           "Défaut : x1.",
           { "/4", "/2", "x1", "x2", "x4" });
    crans (batterieRemplissage, "batterie_remplissage", "Remplissage",
           "Une mesure de remplissage (fill) en fin de phrase : toutes les 4 mesures, toutes les 8, ou à la fin du cycle ; crash "
           "et kick au temps qui suit. Les patrons jazz et shuffle n'en ont pas. Défaut : Aucun.",
           { utf8 ("Aucun"), utf8 ("4"), utf8 ("8"), utf8 ("Cycle") });

    crans (chiffrage, "chiffrage", "Chiffrage",
           "Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporté à la gamme majeure de la "
           "tonique (bVII, IM7, Vsus4). Affichage seulement. Défaut : Classique.");
    crans (communes, "communes", "Notes communes",
           "Une note commune à deux accords voisins, quand le motif est plaqué. Tenues : elle continue sans être rejouée. "
           "Rejouées : elle repart à chaque accord (piano, guitare). Vaut pour les accords de cette piste et leur clip. "
           "Défaut : Tenues.");
    crans (communesBasse, "communes_basse", "Notes communes",
           "La même note de basse sous deux accords voisins, quand la basse suit un motif plaqué. Rejouées : elle repart à "
           "chaque accord. Tenues : elle continue sans être rejouée. Vaut pour la basse de cette piste et son clip. "
           "Défaut : Rejouées (un morceau d'avant la 0.1.12 garde son réglage).");

    // Les curseurs de motif (retour 10 de Fx du 04/12) : un par role, au meme niveau. Basse, arpege et melodie : les
    // valeurs du reglage, dans leur ordre. Accords et batterie : tous les motifs du plus simple au plus dense
    // (echelleDesMotifs, echelleDesPatrons), le reglage garde le rang du motif.
    echelleMotifs = compost_plugin::echelleDesMotifs (compost_plugin::baseEmbarquee());
    echellePatrons = compost_plugin::echelleDesPatrons (compost_plugin::baseEmbarquee());
    echelleJeuxBasse = compost_plugin::echelleDesJeuxBasse();
    const auto glisse = [&] (int role, const char* aide)
    {
        auto& g = glisses[static_cast<size_t> (role)];
        g.setSliderStyle (juce::Slider::LinearHorizontal);
        g.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        g.setSliderSnapsToMousePosition (true);
        g.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (g);
    };
    const auto glisseParEchelle = [&] (int role, const char* id, const std::vector<int>& echelle,
                                       std::unique_ptr<juce::ParameterAttachment>& attache)
    {
        auto& g = glisses[static_cast<size_t> (role)];
        auto* param = p.apvts.getParameter (id);
        const auto positionDe = [&echelle] (int rang)
        {
            const auto it = std::find (echelle.begin(), echelle.end(), rang);
            return it != echelle.end() ? static_cast<double> (it - echelle.begin()) : 0.0;
        };
        g.setRange (0.0, static_cast<double> (juce::jmax<size_t> (2, echelle.size()) - 1), 1.0);
        g.setDoubleClickReturnValue (true, positionDe (juce::roundToInt (param->convertFrom0to1 (param->getDefaultValue()))));
        attache = std::make_unique<juce::ParameterAttachment> (
            *param, [&g, positionDe] (float v) { g.setValue (positionDe (juce::roundToInt (v)), juce::dontSendNotification); });
        auto* a = attache.get();
        g.onDragStart = [a] { a->beginGesture(); };
        g.onDragEnd = [a] { a->endGesture(); };
        g.onValueChange = [&g, &echelle, a]
        {
            const int k = juce::roundToInt (g.getValue());
            if (k >= 0 && k < static_cast<int> (echelle.size()))
                a->setValueAsPartOfGesture (static_cast<float> (echelle[static_cast<size_t> (k)]));
        };
        attache->sendInitialUpdate();
    };
    glisse (compost_plugin::partieAccords, "Glisser : passe d'un motif d'accords au suivant, du plus simple (plaqué) au plus dense, toutes "
                                          "familles confondues. Le menu dessous dit le motif et les range par familles. Double-clic : Plaqué.");
    glisseParEchelle (compost_plugin::partieAccords, "motif", echelleMotifs, attacheGlisseMotif);
    glisse (compost_plugin::partieBasse, "Glisser : passe d'un jeu de basse au suivant, du plus simple (la basse qui suit les accords, "
                                        "la pédale) au plus dense (croches, shuffle). Le menu dessous dit le jeu et les range par "
                                        "familles. Double-clic : Suivre le motif.");
    glisseParEchelle (compost_plugin::partieBasse, "basse_jeu", echelleJeuxBasse, attacheGlisseBasse);
    glisse (compost_plugin::partieArpege, "Glisser : passe d'un ordre d'arpège au suivant. Le menu dessous dit l'ordre et les range par "
                                         "sortes. Double-clic : Montant.");
    attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, "arpege_ordre", glisses[compost_plugin::partieArpege]));
    glisse (compost_plugin::partieMelodie, "Glisser : la densité de la mélodie, des rondes aux croches. Double-clic : Rondes.");
    attachesCurseurs.push_back (std::make_unique<AttacheCurseur> (p.apvts, "melodie_densite", glisses[compost_plugin::partieMelodie]));
    glisse (compost_plugin::partieBatterie, "Glisser : passe d'un patron de batterie au suivant, du plus simple au plus dense, tous styles "
                                           "confondus. Le menu dessous dit le patron et les range par styles. Double-clic : Rock simple.");
    glisseParEchelle (compost_plugin::partieBatterie, "batterie_patron", echellePatrons, attacheGlissePatron);

    // Port MIDI virtuel (etape J) : propre a l'instance.
    port.setTooltip (utf8 ("Envoie aussi la sortie de cette instance sur un port MIDI du système (sous Windows : un "
                           "bouclage de Windows MIDI Services, à créer avant). Dans Live, chaque piste de son écoute ce port "
                           "sur son canal : basse canal 1, accords canal 2 (Sortie sur 4 voix). Essai : le retard "
                           "n'est pas compensé et l'export hors temps réel ne passe pas par le port. Défaut : Coupé."));
    port.onChange = [this]
    {
        const int id = port.getSelectedId();
        if (id <= 0 || id == idSansPort)
            return;
        if (id >= 2 && id - 2 < portsVus.size())
            processor.portVirtuel.choisir (portsVus[id - 2]);
        if (auto* param = processor.apvts.getParameter ("port_virtuel"))
        {
            const float v = id >= 2 ? 1.0f : 0.0f;
            if (std::abs (param->getValue() - v) > 0.5f)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (v);
                param->endChangeGesture();
            }
        }
    };
    port.avantOuverture = [this] { releverPorts (true); };
    ici.addAndMakeVisible (port);
    libelles.push_back ({ utf8 ("Port MIDI"), &port, {} });
    releverPorts (true);

    const auto preparerClip = [this, &ici] (BoutonClip& bouton, int roleDuClip, const char* texte, const char* aide)
    {
        bouton.setButtonText (utf8 (texte));
        bouton.setTooltip (utf8 (aide));
        bouton.tirer = [this, &bouton, roleDuClip]
        {
            const auto fichier = processor.ecrireClip (roleDuClip);
            if (fichier.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, &bouton);
        };
        ici.addAndMakeVisible (bouton);
    };
    preparerClip (clipBasse, PluginProcessor::roleBasse, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la basse en clip (la ligne du jeu de basse, ou la voix grave "
                  "jouée avec le motif).");
    preparerClip (clipAccords, PluginProcessor::roleAccords, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle des accords en clip (trois voix du haut, jouées avec le motif).");
    preparerClip (clipArpege, PluginProcessor::roleArpege, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de l'arpège en clip, avec ses réglages.");
    preparerClip (clipMelodie, PluginProcessor::roleMelodie, "Clip",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la mélodie en clip, avec ses réglages.");
    preparerClip (clipBatterie, PluginProcessor::roleBatterie, "Clip",
                  "À tirer vers une piste MIDI du DAW (un Drum Rack) : dépose le cycle de la batterie en clip, notes General MIDI "
                  "sur le canal 10 (kick 36, caisse claire 38, charley 42...).");

    // Le selecteur d'accords : un bandeau sous la partition, toujours la sur un chef (etape WB). Sans case choisie, la
    // palette du mode et des emprunts ; un accord glisse sur une case la pose.
    ici.addAndMakeVisible (selecteur);
    selecteur.surFermeture = [this]
    {
        cycle.ouverte = -1;
        contenu.repaint();
    };
    selecteur.ouvrir (-1);
    cycle.depot = [this] (int indice, const juce::String& chiffrage)
    {
        // Plus tard, sur le fil de message : on est dans la fin du glisser d'un bouton que la remise a jour peut detruire.
        juce::Component::SafePointer<PluginEditor> moi (this);
        juce::MessageManager::callAsync ([moi, indice, chiffrage]
        {
            if (moi != nullptr)
                moi->poserAccord (indice, chiffrage);
        });
    };

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md, Interface). Rapport fixe : la page se met a l'echelle.
    const auto depart = tailleDepart (processor.editorWidth.load(), processor.editorHeight.load());
    setResizable (true, true);
    setResizeLimits (largeurMin, hauteurMin, juce::roundToInt (largeurBase * echelleMax), juce::roundToInt (hauteurBase * echelleMax));
    if (auto* contrainte = getConstrainer())
        contrainte->setFixedAspectRatio (static_cast<double> (largeurBase) / static_cast<double> (hauteurBase));
    contenu.placer = [this] { placer(); };
    setSize (depart.x, depart.y);
    ready = true;
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();

    dernierEtat = etat();
    adapter();
    releverTaille();
    startTimerHz (10);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    // Les curseurs de motif des accords et de la batterie parlent a des attaches detruites avant eux : un curseur
    // detruit en plein glisser appelle encore onDragEnd.
    for (auto& g : glisses)
        g.onDragStart = g.onDragEnd = g.onValueChange = nullptr;
    setLookAndFeel (nullptr);
}

juce::Point<int> PluginEditor::tailleDepart (int largeur, int hauteur) noexcept
{
    // Une taille gardee au rapport de la page (0.1.6 et plus) : son echelle, bornee. Une autre (avant 0.1.6, ou vide) :
    // 100 %.
    float e = 1.0f;
    if (largeur > 0 && hauteur > 0)
    {
        const double rapport = static_cast<double> (largeur) / static_cast<double> (hauteur);
        const double voulu = static_cast<double> (largeurBase) / static_cast<double> (hauteurBase);
        const double avantX = static_cast<double> (largeurBase) / static_cast<double> (hauteurAvantX);
        if (std::abs (rapport - avantX) < 0.01)
        {
            // Une taille gardee par les 0.1.6 a 0.1.12 (page de 1100 x 780) : la meme echelle, a la nouvelle hauteur.
            e = juce::jlimit (echelleMin, echelleMax, static_cast<float> (largeur) / static_cast<float> (largeurBase));
            return { juce::roundToInt (static_cast<float> (largeurBase) * e), juce::roundToInt (static_cast<float> (hauteurBase) * e) };
        }
        if (std::abs (rapport - voulu) < 0.02) // un hote qui ajoute quelques points (1160 x 920) garde sa taille
        {
            e = static_cast<float> (largeur) / static_cast<float> (largeurBase);
            if (e >= echelleMin && e <= echelleMax)
                return { largeur, hauteur }; // reprise telle quelle (l'hote la redonne au pixel pres)
            e = juce::jlimit (echelleMin, echelleMax, e);
        }
    }
    return { juce::roundToInt (static_cast<float> (largeurBase) * e), juce::roundToInt (static_cast<float> (hauteurBase) * e) };
}

void PluginEditor::choisirEchelle (float e)
{
    e = juce::jlimit (echelleMin, echelleMax, e);
    setSize (juce::roundToInt (static_cast<float> (largeurBase) * e), juce::roundToInt (static_cast<float> (hauteurBase) * e));
}

void PluginEditor::ouvrirSelecteur (int indice)
{
    if (valeur (processor, "mode") != 0)
        return;
    cycle.ouverte = indice;
    selecteur.ouvrir (indice);
    contenu.repaint();
}

void PluginEditor::poserAccord (int indice, const juce::String& chiffrage)
{
    // Un accord glisse sur une case (retour 8 de Fx du 04/12) : il y est garde, et la case devient la case choisie.
    if (valeur (processor, "mode") != 0)
        return;
    juce::String erreur;
    const bool pose = processor.saisirCase (indice, chiffrage, erreur);
    ouvrirSelecteur (indice);
    if (! pose)
        selecteur.dire (erreur);
}

juce::ComboBox& PluginEditor::menuDuRole (int role) noexcept
{
    switch (role)
    {
        case compost_plugin::partieBasse: return basseJeu;
        case compost_plugin::partieArpege: return arpegeOrdre;
        case compost_plugin::partieMelodie: return melodieDensite;
        case compost_plugin::partieBatterie: return batteriePatron;
        default: return motif;
    }
}

juce::Button& PluginEditor::clipDuRole (int role) noexcept
{
    switch (role)
    {
        case compost_plugin::partieBasse: return clipBasse;
        case compost_plugin::partieArpege: return clipArpege;
        case compost_plugin::partieMelodie: return clipMelodie;
        case compost_plugin::partieBatterie: return clipBatterie;
        default: return clipAccords;
    }
}

juce::String PluginEditor::phraseConduite() const
{
    return valeur (processor, "texture") == 0 ? utf8 ("Chaque voix a son chemin, comme un chœur.")
                                              : utf8 ("Les voix bougent ensemble, comme un pad ou un power chord.");
}

void PluginEditor::nouvelleGraine()
{
    auto* param = processor.apvts.getParameter ("graine");
    const int avant = valeur (processor, "graine");
    // Le hasard de l'interface choisit seulement la graine : le rendu, lui, reste deterministe (meme graine, memes notes).
    // De 1 a 9999 (0 vise la progression du rang, sans tirage), jamais la meme.
    int suivante = 1 + juce::Random::getSystemRandom().nextInt (9998);
    if (avant >= 1 && suivante >= avant)
        ++suivante;
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (suivante)));
    param->endChangeGesture();
}

void PluginEditor::basculerStyle (int k)
{
    // Une etiquette : 100 % <-> 0 %. Un poids partiel (un etat d'avant, "un peu de" a 35 %, ou une automation) compte
    // comme allume : le clic l'eteint.
    if (k < 0 || k >= compost_plugin::nbStylesPeses)
        return;
    if (auto* param = processor.apvts.getParameter (compost_plugin::idsPoids[k]))
    {
        const bool allume = processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() > 0.005f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (allume ? 0.0f : 1.0f));
        param->endChangeGesture();
    }
    releverStyles();
    releverFormes();
}

void PluginEditor::releverStyles()
{
    // Les etiquettes montrent les poids tels qu'ils sont (automation, emplacement, etat) : allumee si le poids n'est pas
    // nul ; un poids partiel le dit dans son texte ("Latin 35 %").
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        const int w = juce::roundToInt (processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f);
        auto& b = etiquettes[static_cast<size_t> (k)];
        b.setToggleState (w > 0, juce::dontSendNotification);
        const auto texte = w > 0 && w < 100 ? nomEtiquette (k) + " " + juce::String (w) + " %" : nomEtiquette (k);
        if (b.getButtonText() != texte)
            b.setButtonText (texte);
    }
}

void PluginEditor::releverFormes()
{
    // Le menu des formes, de la plus courante a la plus rare, celles des styles allumes d'abord (regle
    // forme-filtre-style) ; refait seulement quand cet ordre change.
    if (const auto e = empreintePoids (processor); e == poidsDesFormes && forme.getNumItems() > 0)
        return;
    else
        poidsDesFormes = e;
    const auto& base = compost_plugin::baseEmbarquee();
    std::vector<std::pair<std::string, double>> poids;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        poids.emplace_back (compost_plugin::stylesPeses[k], processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load());
    const auto classees = compost::formesClassees (base, poids);
    juce::String cle;
    for (const auto* f : classees)
        cle << f->numero << ",";
    if (cle == formesVues && forme.getNumItems() > 0)
        return;
    formesVues = cle;
    forme.clear (juce::dontSendNotification);
    for (const auto* f : classees)
        forme.addItem (compost_plugin::accentuer (f->nom), f->numero + 1);
    forme.setSelectedId (valeur (processor, "forme") + 1, juce::dontSendNotification);
}

juce::String PluginEditor::etat() const
{
    const auto& commun = partage();
    const int instances = commun.instances.load();
    const int chefs = commun.chefs.load();
    const bool chef = valeur (processor, "mode") == 0;

    juce::String texte;
    if (chef)
        texte << "Chef : " << juce::String (juce::jmax (0, instances - juce::jmax (1, chefs))) << " pupitre(s) vu(s)";
    else if (processor.vuChefPresent.load())
        texte << utf8 ("Pupitre : suit le chef");
    else
        texte << utf8 ("Pupitre : AUCUN chef vu dans ce processus, silence");
    if (const auto& t = processor.tableAffichee(); t.alerte[0] != 0)
        texte << utf8 (" - ligne refusée, elle se tait : ") << juce::String::fromUTF8 (t.alerte, static_cast<int> (::strnlen (t.alerte, sizeof (t.alerte))));
    if (chefs > 1)
        texte << " - attention, " << juce::String (chefs) << utf8 (" chefs : les pupitres suivent le premier déclaré");

    // Le chef : le message si la derniere composition a echoue (la table d'avant reste).
    if (chef)
    {
        const auto erreur = processor.chef().erreur();
        if (! erreur.empty())
            texte << utf8 (" - composition impossible : ") << utf8 (erreur);
    }

    switch (processor.portVirtuel.etat())
    {
        case PortVirtuel::Etat::ouvert: texte << utf8 (" - port MIDI ouvert"); break;
        case PortVirtuel::Etat::absent: texte << utf8 (" - port MIDI ABSENT ou pris par un autre logiciel"); break;
        case PortVirtuel::Etat::sansPort: texte << utf8 (" - port MIDI : aucun choisi"); break;
        case PortVirtuel::Etat::coupe: break;
    }
    if (processor.vuLecture.load())
        texte << " - " << juce::String (processor.vuBpm.load(), 1) << " BPM";
    else
        texte << utf8 (" - à l'arrêt : lance la lecture du DAW");
    return texte;
}

void PluginEditor::releverPorts (bool relire)
{
    // Le menu montre le port choisi, meme absent du systeme. "relire" refait la liste des ports du systeme (a la
    // construction et a l'ouverture du menu) ; sinon, seul un nom choisi ailleurs (etat, preset) s'ajoute.
    const auto choisi = processor.portVirtuel.nomChoisi();
    const bool manque = choisi.isNotEmpty() && ! portsVus.contains (choisi);
    if (relire || manque || port.getNumItems() == 0)
    {
        const auto presents = relire ? PortVirtuel::portsDisponibles() : portsPresents;
        auto ports = presents;
        if (choisi.isNotEmpty() && ! ports.contains (choisi))
            ports.add (choisi);
        if (ports != portsVus || presents != portsPresents || port.getNumItems() == 0)
        {
            portsVus = ports;
            portsPresents = presents;
            port.clear (juce::dontSendNotification);
            port.addItem (utf8 ("Coupé"), 1);
            for (int k = 0; k < portsVus.size(); ++k)
                port.addItem (presents.contains (portsVus[k]) ? portsVus[k] : portsVus[k] + utf8 (" (absent)"), k + 2);
        }
    }
    // Allume sans port (automation, ou nom vide) : un article a part, pour que "Coupe" reste un vrai choix.
    const bool actif = processor.apvts.getRawParameterValue ("port_virtuel")->load() > 0.5f;
    const int index = portsVus.indexOf (choisi);
    if (actif && index < 0)
    {
        if (port.indexOfItemId (idSansPort) < 0)
            port.addItem (utf8 ("Allumé, aucun port choisi"), idSansPort);
        port.setSelectedId (idSansPort, juce::dontSendNotification);
        return;
    }
    if (port.indexOfItemId (idSansPort) >= 0)
    {
        // l'article a part disparait : on refait le menu
        port.clear (juce::dontSendNotification);
        port.addItem (utf8 ("Coupé"), 1);
        for (int k = 0; k < portsVus.size(); ++k)
            port.addItem (portsPresents.contains (portsVus[k]) ? portsVus[k] : portsVus[k] + utf8 (" (absent)"), k + 2);
    }
    port.setSelectedId (actif ? index + 2 : 1, juce::dontSendNotification);
}


void PluginEditor::adapter()
{
    // Chef ou pupitre, et le role : ce que montre la page (placer decide de chaque controle). Rien n'est grise (retour 2).
    dernierMode = valeur (processor, "mode");
    dernierePartie = processor.roleAfficheVu();
    if (dernierMode != 0 && selecteur.indice() >= 0)
        selecteur.fermer();
    else if (dernierMode == 0 && selecteur.indice() < 0)
        selecteur.ouvrir (-1); // la palette, pour les reglages de ce chef
    placer();
    cycle.actualiser();
    contenu.repaint();
}

void PluginEditor::timerCallback()
{
    processor.rafraichirTableAffichee(); // etape AA : la seule copie de la table, quand elle a change
    const int courant = processor.emplacementCourant();
    parties.actualiser();
    macros.actualiser();
    releverTaille();
    cycle.actualiser(); // portees posees, table : les boutons des portees suivent

    if (valeur (processor, "mode") != dernierMode || processor.roleAfficheVu() != dernierePartie)
        adapter();
    releverStyles();
    releverFormes();
    if (forme.getSelectedId() != valeur (processor, "forme") + 1)
        forme.setSelectedId (valeur (processor, "forme") + 1, juce::dontSendNotification);
    releverPorts (false); // la liste des ports n'est relue qu'a l'ouverture du menu (pas d'enumeration en boucle)

    // Selecteur ouvert : si la gamme, les sons, la longueur du cycle, la tonique ou l'emplacement changent (geste,
    // automation, preset), ce qu'il propose ne vaut plus : on le rouvre sur la meme case si elle est encore dans le
    // cycle, sinon on le ferme.
    const juce::String empreinte = juce::String (valeur (processor, "gamme")) + "/" + juce::String (valeur (processor, "sons"))
                                   + "/" + juce::String (valeur (processor, "accords")) + "/" + juce::String (valeur (processor, "tonique"))
                                   + "/" + juce::String (courant) + "/" + juce::String (valeur (processor, "chiffrage"))
                                   + "/" + formesVues + "/" + empreintePoids (processor);
    if (empreinte != derniereEmpreinte)
    {
        derniereEmpreinte = empreinte;
        if (valeur (processor, "mode") == 0)
        {
            // Le bandeau se remet a jour sur place (memes boutons s'ils valent encore, anciennes suggestions attenuees).
            const int i = selecteur.indice();
            if (i >= 0 && i < valeur (processor, "accords"))
                ouvrirSelecteur (i);
            else if (i >= 0)
                selecteur.fermer();
            else
                selecteur.ouvrir (-1);
        }
    }

    const auto nouveau = etat();
    if (nouveau != dernierEtat)
    {
        dernierEtat = nouveau;
        contenu.repaint();
    }
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background); // le contenu se dessine a l'echelle par-dessus (peindre)
}

void PluginEditor::releverTaille()
{
    // Le menu Taille montre le palier courant, ou la taille reglee au coin ("83 %").
    int palier = 0;
    for (int k = 0; k < nbPaliers; ++k)
        if (std::abs (echelle() - paliers[k]) < 0.01f)
            palier = k + 1;
    if (palier > 0)
        taille.setSelectedId (palier, juce::dontSendNotification);
    else if (! taille.isPopupActive())
    {
        taille.setSelectedId (0, juce::dontSendNotification);
        taille.setText (juce::String (juce::roundToInt (echelle() * 100.0f)) + " %", juce::dontSendNotification);
    }
}

juce::String PluginEditor::etatCourt (bool ligneDuHaut) const
{
    if (ligneDuHaut)
        return processor.vuLecture.load() ? utf8 ("Lecture, ") + juce::String (processor.vuBpm.load(), 1).replaceCharacter ('.', ',') + " BPM"
                                          : utf8 ("À l'arrêt");
    if (valeur (processor, "mode") == 0)
    {
        const auto& commun = partage();
        const int pupitres = juce::jmax (0, commun.instances.load() - juce::jmax (1, commun.chefs.load()));
        return juce::String (pupitres) + (pupitres > 1 ? " pupitres vus" : " pupitre vu");
    }
    return processor.vuChefPresent.load() ? utf8 ("Suit le chef") : utf8 ("Aucun chef vu");
}

void PluginEditor::peindre (juce::Graphics& g)
{
    g.fillAll (c::background);
    auto area = droz::ui::drawHeader (g, juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), "Compost", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, dernierEtat);

    const bool chef = valeur (processor, "mode") == 0;
    const int partie = processor.roleAfficheVu(); // etape AA : les reglages de la portee affichee
    {
        // Le bandeau du bas, reserve aux motifs (etape WB) : le nom de chaque role au-dessus de son curseur, celui de la
        // piste en clair avec sa marque orange ("c'est regle ici", comme sa portee) ; puis les autres reglages du role.
        droz::ui::drawPanel (g, cadre);
        static const char* const titres[compost_plugin::nbRoles] = { "Basse : jeu", "Accords : motif", "Arp\xc3\xa8ge : ordre",
                                                                     "M\xc3\xa9lodie : densit\xc3\xa9", "Batterie : patron" };
        g.setFont (droz::ui::caps (11.0f));
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
        {
            const auto z = zonesRoles[static_cast<size_t> (r)];
            if (z.isEmpty())
                continue;
            if (r == processor.roleDeLaPiste()) // la marque orange : le role JOUE, comme sur sa portee (etape AA)
            {
                g.setColour (c::accent);
                g.fillRect (z.withWidth (3));
            }
            g.setColour (r == partie ? c::text : c::dim); // en clair : le role affiche
            g.drawText (droz::ui::upper (utf8 (titres[r])), z.withTrimmedLeft (9), juce::Justification::centredLeft);
        }
        if (! zoneTitreRole.isEmpty())
        {
            g.setColour (c::text);
            g.setFont (droz::ui::caps (11.0f));
            g.drawText (droz::ui::upper (utf8 (nomDePortee (partie))), zoneTitreRole.withHeight (14), juce::Justification::centredLeft);
            g.setColour (c::dim);
            g.setFont (droz::ui::body (12.0f));
            g.drawFittedText (utf8 ("autres r\xc3\xa9glages"), zoneTitreRole.withTrimmedTop (16).withHeight (18), juce::Justification::centredLeft, 1);
        }
        if (! zonePhrase.isEmpty()) // ce que fait la conduite des voix choisie, en clair (retour 11 de Fx du 04/12)
        {
            g.setColour (c::dim);
            g.setFont (droz::ui::body (12.0f));
            g.drawFittedText (phraseConduite(), zonePhrase, juce::Justification::centredLeft, 3);
        }
    }
    if (liste.isVisible())
        droz::ui::drawPanel (g, cadreListe, utf8 ("Progressions"));

    // Filet sous le bandeau superieur : les reglages de l'instance au-dessus, le morceau dessous.
    g.setColour (c::line);
    g.fillRect (juce::Rectangle<int> (bande.getX(), bande.getBottom() + m::gap / 2, bande.getWidth(), 1));

    // L'etat, a droite du bandeau : lecture et tempo, pupitres vus (chef) ou chef suivi (pupitre).
    g.setColour (c::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (etatCourt (true), zoneEtat.withHeight (zoneEtat.getHeight() / 2).withTrimmedTop (6), juce::Justification::centredRight, true);
    g.drawText (etatCourt (false), zoneEtat.withTrimmedTop (zoneEtat.getHeight() / 2).withTrimmedBottom (6), juce::Justification::centredRight, true);

    // Le casque de l'Ecoute (retour 2 du 04/12 : une pre-ecoute, a ne pas confondre avec une sortie).
    {
        const auto z = zoneCasque.toFloat();
        const float cx = z.getCentreX(), cy = z.getCentreY();
        juce::Path arceau;
        arceau.addCentredArc (cx, cy + 1.0f, 5.5f, 5.5f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
        g.setColour (c::dim);
        g.strokePath (arceau, juce::PathStrokeType (1.5f));
        g.fillRoundedRectangle (cx - 7.0f, cy, 3.5f, 6.0f, 1.0f);
        g.fillRoundedRectangle (cx + 3.5f, cy, 3.5f, 6.0f, 1.0f);
    }

    // Pupitre : ce qu'il suit, en lecture (retour 2 : un pupitre dit qui il suit et la tonalite).
    if (! chef)
    {
        const auto& t = processor.tableAffichee();
        juce::String texte = utf8 ("Pupitre de ") + utf8 (nomDuRole (partie));
        if (processor.vuChefPresent.load() && t.cases > 0)
        {
            texte << utf8 (" : suit le chef.");
            if (t.tonique >= 0 && t.gamme >= 0 && t.gamme < compost_plugin::nbModes)
                texte << utf8 (" Tonalité : ") << PluginProcessor::nomsDesNotes()[t.tonique] << " "
                      << PluginProcessor::nomsDesModes()[t.gamme].toLowerCase() << ".";
            texte << utf8 (" Cliquer une portée change de rôle ; ce qu'on règle ici s'écrit dans le chef.");
        }
        else
            texte << utf8 (" : aucun chef vu dans ce processus, il se tait.");
        g.setColour (c::text);
        g.setFont (droz::ui::body (15.0f));
        g.drawFittedText (texte, zoneTitrePupitre, juce::Justification::centredLeft, 1);
    }

    g.setFont (droz::ui::caps (11.0f));
    for (const auto& l : libelles)
    {
        if (! l.controle->isVisible())
            continue;
        g.setColour (c::dim);
        g.drawText (droz::ui::upper (l.texte), l.zone, juce::Justification::centredLeft);
    }
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // La page se dessine a la taille de base et se met a l'echelle de la fenetre (rapport fixe).
    const float e = juce::jmin (static_cast<float> (getWidth()) / static_cast<float> (largeurBase),
                                static_cast<float> (getHeight()) / static_cast<float> (hauteurBase));
    contenu.setTransform (juce::AffineTransform::scale (juce::jmax (0.1f, e)));
    contenu.setBounds (0, 0, largeurBase, hauteurBase);
    placer();
    releverTaille();
}

void PluginEditor::placer()
{
    const bool chef = valeur (processor, "mode") == 0;
    const int partie = processor.roleAfficheVu(); // etape AA : les reglages de la portee affichee, pas forcement celle jouee

    auto area = juce::Rectangle<int> (0, 0, largeurBase, hauteurBase);
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    const auto libelleDe = [this] (juce::Component* controle) -> juce::Rectangle<int>&
    {
        for (auto& l : libelles)
            if (l.controle == controle)
                return l.zone;
        jassertfalse;
        return libelles.front().zone;
    };
    const auto hauteurDe = [] (juce::Component* controle) { return dynamic_cast<Crans*> (controle) != nullptr ? Crans::hauteur : m::row; };
    // Une colonne : libelle au-dessus, controle dessous (un curseur a crans a ses options sous lui).
    const auto colonne = [&] (juce::Rectangle<int>& ligne, int largeur, juce::Component* controle)
    {
        auto col = ligne.removeFromLeft (juce::jmin (largeur, ligne.getWidth()));
        ligne.removeFromLeft (juce::jmin (m::gap, ligne.getWidth()));
        libelleDe (controle) = col.removeFromTop (14);
        controle->setBounds (col.removeFromTop (hauteurDe (controle)));
        controle->setVisible (true);
    };
    const int hC = 14 + Crans::hauteur; // une rangee : libelle, curseur a crans et ses options

    // Ce que montre la page : la forme, la tonalite et la banque de progressions sur un chef seulement ; le cadre du bas
    // montre les reglages du role choisi. La graine n'est plus en facade (le de la tire ; elle reste un parametre de
    // l'hote).
    juce::Component* duChef[] = { &tonique, &gamme, &rang, &de, &liste, &forme, &parties, &enchainer };
    for (auto* x : duChef)
        x->setVisible (chef);
    for (auto& b : etiquettes)
        b.setVisible (chef);
    graine.setVisible (false);
    juce::Component* cadreTout[] = { &motif, &texture, &communes, &communesBasse, &basseJeu, &basseApproche, &arpegeOrdre,
                                     &arpegeVitesse, &arpegeOctaves, &arpegeGate, &arpegeRedemarrage, &melodieDensite,
                                     &melodieAmbitus, &melodiePhrase, &melodieOrnements, &melodieForme, &melodiePassage,
                                     &melodieSilences, &melodieLiees, &melodieGlide, &clipBasse, &clipAccords, &clipArpege,
                                     &clipMelodie, &accords, &sons, &duree, &gateAccords, &batteriePatron, &batterieBasseKick,
                                     &batterieRemplissage, &batterieVitesse, &clipBatterie };
    for (auto* x : cadreTout)
        x->setVisible (false); // places plus bas selon le cas
    for (auto& g : glisses)
        g.setVisible (false);
    for (auto& z : zonesRoles)
        z = {};
    zoneTitreRole = {};
    zonePhrase = {};
    selecteur.setVisible (chef);

    // Bandeau superieur (etape W) : Chef / Pupitre, Sortie, Chiffrage, Port MIDI, Redemarrage, Ecoute, Taille, etat.
    bande = area.removeFromTop (hC);
    {
        auto ligne = bande;
        colonne (ligne, 96, &mode);
        colonne (ligne, 108, &sortie);
        colonne (ligne, 124, &chiffrage);
        colonne (ligne, 140, &port);
        colonne (ligne, 180, &redemarrage);
        colonne (ligne, 124, &ecoute);
        colonne (ligne, 70, &taille);
        zoneEtat = ligne;
        auto& libelleEcoute = libelleDe (&ecoute);
        zoneCasque = libelleEcoute.withWidth (16);
        libelleEcoute = libelleEcoute.withTrimmedLeft (20);
    }
    area.removeFromTop (m::gap);

    // Le bandeau des macros (etape XM, retour 3 de Fx du 04/12), chef et pupitre : sous le bandeau superieur, au-dessus
    // du morceau. La partition cede sa hauteur (page de 1100 x 880 gardee : SUPPOSE).
    macros.setBounds (area.removeFromTop (BandeMacros::hauteur));
    area.removeFromTop (m::gap);

    // Sous le bandeau (chef, etape X) : la forme du morceau (menu, bande des parties, Enchainer) ; un pupitre dit ce
    // qu'il suit.
    const int hL = 14 + m::row; // une rangee : libelle, menu ou bouton
    if (chef)
    {
        auto ligne = area.removeFromTop (hL);
        colonne (ligne, 210, &forme);
        auto droite = ligne.removeFromRight (104);
        ligne.removeFromRight (m::gap);
        enchainer.setBounds (droite.removeFromBottom (m::row));
        colonne (ligne, ligne.getWidth(), &parties);
        zoneTitrePupitre = {};
    }
    else
        zoneTitrePupitre = area.removeFromTop (m::row + 4);
    area.removeFromTop (m::gap);

    // La banque de progressions a droite, de la forme jusqu'au selecteur (chef seulement), 360 points : les etiquettes de
    // style (3 rangees de 4), la liste (recherche et famille au-dessus), puis la position Commune -> Rare et le de.
    const auto placerListe = [this, chef, &libelleDe] (juce::Rectangle<int>& zone)
    {
        if (! chef)
        {
            cadreListe = {};
            zoneRang = {};
            return;
        }
        cadreListe = zone.removeFromRight (360);
        zone.removeFromRight (m::gap);
        auto dedans = cadreListe.reduced (m::gap / 2 + 2).withTrimmedTop (18); // sous le titre du cadre (drawPanel)
        constexpr int colonnes = 4, hEtiquette = 20, ecart = 4;
        const int l = (dedans.getWidth() - (colonnes - 1) * ecart) / colonnes;
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        {
            const int x = dedans.getX() + (k % colonnes) * (l + ecart), y = dedans.getY() + (k / colonnes) * (hEtiquette + ecart);
            etiquettes[static_cast<size_t> (k)].setBounds (x, y, l, hEtiquette);
        }
        const int rangees = (compost_plugin::nbStylesPeses + colonnes - 1) / colonnes;
        dedans.removeFromTop (rangees * (hEtiquette + ecart) + 4);
        auto bas = dedans.removeFromBottom (14 + m::row);
        zoneRang = bas.removeFromTop (14);
        libelleDe (&rang) = zoneRang;
        de.setBounds (bas.removeFromRight (m::row).reduced (1));
        bas.removeFromRight (8);
        rang.setBounds (bas);
        dedans.removeFromBottom (6);
        liste.setBounds (dedans);
    };

    // Le bandeau du bas, reserve aux motifs (etape WB, retours 9 et 10 de Fx du 04/12). Une colonne par role, dans
    // l'ordre des portees : son nom et son clip a tirer, son curseur de motif, le menu qui dit le motif. Chef : les cinq
    // roles au meme niveau, et dessous les autres reglages du role choisi. Pupitre : son role seul, ses autres reglages
    // a cote, sur une rangee (rien de grise, retour 2 du 03/12).
    constexpr int hNom = 16, hGlisse = 20, hMotif = hNom + 2 + hGlisse + 2 + m::row; // 64
    const auto colonneMotif = [&] (juce::Rectangle<int> col, int role)
    {
        auto nom = col.removeFromTop (hNom);
        auto& clip = clipDuRole (role);
        clip.setBounds (nom.removeFromRight (44));
        clip.setVisible (true);
        nom.removeFromRight (6);
        zonesRoles[static_cast<size_t> (role)] = nom;
        col.removeFromTop (2);
        auto& g = glisses[static_cast<size_t> (role)];
        g.setBounds (col.removeFromTop (hGlisse));
        g.setVisible (true);
        col.removeFromTop (2);
        auto& menuRole = menuDuRole (role);
        menuRole.setBounds (col.removeFromTop (m::row));
        menuRole.setVisible (true);
    };
    // Les autres reglages du role choisi, de gauche a droite dans "ligne".
    const auto autresReglages = [&] (juce::Rectangle<int> ligne)
    {
        switch (partie)
        {
            case compost_plugin::partieBasse:
                colonne (ligne, 200, &basseApproche);
                colonne (ligne, 150, &communesBasse);
                break;
            case compost_plugin::partieArpege:
                colonne (ligne, 110, &arpegeVitesse);
                colonne (ligne, 110, &arpegeOctaves);
                colonne (ligne, 140, &arpegeGate);
                colonne (ligne, 200, &arpegeRedemarrage);
                break;
            case compost_plugin::partieMelodie:
                // Etape ZM : l'etendue en notes, la phrase et sa forme, puis les curseurs et les interrupteurs.
            {
                // Pupitre : la colonne de son motif prend la gauche de la rangee, les colonnes se resserrent.
                const bool serre = ligne.getWidth() < 932;
                colonne (ligne, serre ? 116 : 132, &melodieAmbitus);
                colonne (ligne, serre ? 96 : 112, &melodiePhrase); // etape AA : crans de 1 a 16
                colonne (ligne, serre ? 84 : 92, &melodieForme);
                colonne (ligne, serre ? 84 : 100, &melodieOrnements); // etape AA : 20 points de moins chacun pour les crans
                colonne (ligne, serre ? 84 : 100, &melodiePassage);   // de la phrase
                colonne (ligne, serre ? 84 : 100, &melodieSilences);
                colonne (ligne, serre ? 104 : 120, &melodieLiees);
                colonne (ligne, serre ? 80 : 92, &melodieGlide);
            }
                break;
            case compost_plugin::partieBatterie:
                colonne (ligne, 200, &batterieBasseKick);
                colonne (ligne, 220, &batterieVitesse); // etape YB
                colonne (ligne, 240, &batterieRemplissage);
                break;
            default:
                // Accords : la conduite des voix et sa phrase, puis sur un chef le cycle (nombre d'accords, sons, duree),
                // et les notes communes de la piste.
                colonne (ligne, 140, &texture);
                zonePhrase = ligne.removeFromLeft (juce::jmin (160, ligne.getWidth())).withHeight (hC);
                ligne.removeFromLeft (juce::jmin (m::gap, ligne.getWidth()));
                if (chef)
                {
                    colonne (ligne, 60, &accords);
                    colonne (ligne, 124, &sons);
                    colonne (ligne, 116, &duree); // etape AA : crans 1/2, 1, 2, 4
                }
                colonne (ligne, 130, &gateAccords); // etape Y
                colonne (ligne, 150, &communes);
                break;
        }
    };
    const int largeurColonne = (area.getWidth() - 2 * m::gap - (compost_plugin::nbRoles - 1) * m::gap) / compost_plugin::nbRoles;
    if (chef)
    {
        cadre = area.removeFromBottom (8 + hMotif + 8 + hC + 8);
        auto interieur = cadre.reduced (m::gap, 8);
        auto rangee = interieur.removeFromTop (hMotif);
        for (const int role : Cycle::ordre)
        {
            colonneMotif (rangee.removeFromLeft (largeurColonne), role);
            rangee.removeFromLeft (m::gap);
        }
        interieur.removeFromTop (8);
        auto ligne = interieur.removeFromTop (hC);
        zoneTitreRole = ligne.removeFromLeft (96);
        ligne.removeFromLeft (m::gap);
        autresReglages (ligne);
    }
    else
    {
        cadre = area.removeFromBottom (8 + hMotif + 8);
        auto interieur = cadre.reduced (m::gap, 8);
        colonneMotif (interieur.removeFromLeft (largeurColonne), partie);
        interieur.removeFromLeft (2 * m::gap);
        autresReglages (interieur.withTrimmedTop (hMotif - hC)); // alignes sur le menu du motif
    }
    area.removeFromBottom (m::gap);

    // Le selecteur d'accords : un bandeau sous la partition, a hauteur fixe, toujours la sur un chef (rien ne saute
    // quand on choisit une case). Rien ne se recouvre.
    if (chef)
    {
        selecteur.setBounds (area.removeFromBottom (Selecteur::hauteur));
        area.removeFromBottom (m::gap);
    }
    // La banque, au-dessus du selecteur ; a sa gauche la tonalite puis la partition.
    placerListe (area);

    // A gauche de la banque : tonalite et mode sur leur ligne (chef), puis la partition.
    if (chef)
    {
        auto ligne = area.removeFromTop (hL);
        colonne (ligne, 80, &tonique);
        colonne (ligne, 220, &gamme);
        area.removeFromTop (m::gap);
    }

    cycle.setBounds (area);
}

//==============================================================================
// Bandeau des macros (etape XM).
BandeMacros::BandeMacros (PluginProcessor& p) : processor (p), macros (p.lesMacros())
{
    remplirPages();
    pages.setTooltip (utf8 ("Pages de macros : chaque page donne aux 8 macros d'autres réglages à piloter (Jeu, Rythme, "
                            "Mélodie, Libre). Changer de page ne change pas le son : les macros se posent là où sont leurs "
                            "réglages. Dernier article : remettre la page comme à l'origine."));
    pages.onChange = [this]
    {
        const int id = pages.getSelectedId();
        if (id == 100)
            macros.retablirPage();
        else if (id >= 1 && id <= compost_plugin::Macros::nbPages)
            macros.choisirPage (id - 1);
        ouvrir (-1);
        remplirPages();
    };
    addAndMakeVisible (pages);

    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
    {
        auto& s = potards[static_cast<size_t> (k)];
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setTooltip (utf8 ("Macro ") + juce::String (k + 1)
                      + utf8 (" : pilote ses réglages, chacun dans sa plage. Automatisable et mappable dans Live (Macro ")
                      + juce::String (k + 1) + utf8 ("). Un réglage que l'hôte automatise reste à l'hôte. Double-clic : 0 %."));
        attaches.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, compost_plugin::Macros::ids[k], s));
        addAndMakeVisible (s);
    }

    de.setShape (faceDeDe(), false, true, false);
    de.setTooltip (utf8 ("Hasard : tire les valeurs des macros qui ont des réglages (tirage semé : le même numéro de tirage "
                         "donne les mêmes valeurs). Annuler revient en arrière."));
    de.onClick = [this]
    {
        macros.tirer();
        actualiser();
    };
    addAndMakeVisible (de);
    annuler.setButtonText ("Annuler");
    annuler.setTooltip (utf8 ("Remet les macros et leurs réglages d'avant le dernier tirage du dé (16 tirages au plus)."));
    annuler.onClick = [this]
    {
        macros.annuler();
        actualiser();
    };
    addAndMakeVisible (annuler);

    assigner.setButtonText ("Assigner");
    assigner.setClickingTogglesState (false);
    assigner.setTooltip (utf8 ("Puis toucher un contrôle de la page (curseur, menu, bouton) : son réglage s'ajoute à cette "
                               "macro, sur toute sa plage. Recliquer : annule. 6 réglages par macro au plus."));
    assigner.onClick = [this]
    {
        macros.apprendre (macros.apprentissage() == detail ? -1 : detail);
        actualiser();
    };
    addChildComponent (assigner);
    fini.setButtonText ("Fini");
    fini.setTooltip (utf8 ("Revenir aux 8 macros."));
    fini.onClick = [this] { ouvrir (-1); };
    addChildComponent (fini);

    for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
    {
        for (auto* s : { &mins[static_cast<size_t> (i)], &maxs[static_cast<size_t> (i)] })
        {
            s->setSliderStyle (juce::Slider::LinearHorizontal);
            s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s->setRange (0.0, 1.0, 0.01);
            s->onValueChange = [this, i]
            {
                if (detail >= 0)
                    macros.reglerPlage (detail, i, static_cast<float> (mins[static_cast<size_t> (i)].getValue()),
                                        static_cast<float> (maxs[static_cast<size_t> (i)].getValue()));
            };
            addChildComponent (*s);
        }
        mins[static_cast<size_t> (i)].setDoubleClickReturnValue (true, 0.0);
        maxs[static_cast<size_t> (i)].setDoubleClickReturnValue (true, 1.0);
        mins[static_cast<size_t> (i)].setTooltip (utf8 ("Bas de la plage : ce que vaut le réglage quand la macro est à 0 %. "
                                                       "Au-dessus du haut : le sens s'inverse. Double-clic : 0 %."));
        maxs[static_cast<size_t> (i)].setTooltip (utf8 ("Haut de la plage : ce que vaut le réglage quand la macro est à 100 %. "
                                                       "Double-clic : 100 %."));
        auto& x = retraits[static_cast<size_t> (i)];
        x.setButtonText ("x");
        x.setTooltip (utf8 ("Retirer ce réglage de la macro."));
        x.onClick = [this, i]
        {
            macros.retirer (detail, i);
            ciblesVues = -1;
            actualiser();
        };
        addChildComponent (x);
    }
}

BandeMacros::~BandeMacros()
{
    for (auto& s : mins)
        s.onValueChange = nullptr;
    for (auto& s : maxs)
        s.onValueChange = nullptr;
    if (macros.apprentissage() >= 0)
        macros.apprendre (-1); // fenetre fermee : plus personne pour toucher un controle
}

void BandeMacros::remplirPages()
{
    pages.clear (juce::dontSendNotification);
    for (int k = 0; k < compost_plugin::Macros::nbPages; ++k)
        pages.addItem (macros.pageVue (k).nom, k + 1);
    pages.addSeparator();
    pages.addItem (utf8 ("Rétablir la page ") + macros.pageVue (macros.page()).nom, 100);
    pages.setSelectedId (macros.page() + 1, juce::dontSendNotification);
    pageVue = macros.page();
}

void BandeMacros::ouvrir (int k)
{
    detail = juce::jlimit (-1, compost_plugin::Macros::nb - 1, k);
    if (detail < 0 && macros.apprentissage() >= 0)
        macros.apprendre (-1);
    ciblesVues = -1;
    placer();
    repaint();
}

void BandeMacros::resized() { placer(); }

void BandeMacros::placer()
{
    auto zone = getLocalBounds();
    auto gauche = zone.removeFromLeft (120);
    zone.removeFromLeft (m::gap);
    zoneTitre = gauche.removeFromTop (14);
    pages.setBounds (gauche.removeFromTop (m::row + 4).withTrimmedTop (4));
    auto droite = zone.removeFromRight (106);
    zone.removeFromRight (m::gap);
    {
        auto bas = droite.withTrimmedTop (18).removeFromTop (m::row);
        de.setBounds (bas.removeFromLeft (m::row).reduced (1));
        bas.removeFromLeft (6);
        annuler.setBounds (bas);
    }

    const bool enDetail = detail >= 0;
    for (auto& s : potards)
        s.setVisible (! enDetail);
    assigner.setVisible (enDetail);
    fini.setVisible (enDetail);
    if (! enDetail)
    {
        const int l = zone.getWidth() / compost_plugin::Macros::nb;
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            auto cellule = juce::Rectangle<int> (zone.getX() + k * l, zone.getY(), l - 6, zone.getHeight());
            cellules[static_cast<size_t> (k)] = cellule;
            potards[static_cast<size_t> (k)].setBounds (cellule.removeFromLeft (42).withSizeKeepingCentre (42, 42));
        }
        for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
        {
            mins[static_cast<size_t> (i)].setVisible (false);
            maxs[static_cast<size_t> (i)].setVisible (false);
            retraits[static_cast<size_t> (i)].setVisible (false);
            colonnes[static_cast<size_t> (i)] = {};
        }
        zoneEntete = {};
        return;
    }

    // Le detail d'une macro : son nom et ses boutons, puis une colonne par reglage.
    zoneEntete = zone.removeFromLeft (170);
    zone.removeFromLeft (m::gap);
    {
        auto boutons = zoneEntete.withTrimmedTop (zoneEntete.getHeight() - m::row);
        assigner.setBounds (boutons.removeFromLeft (92));
        boutons.removeFromLeft (6);
        fini.setBounds (boutons);
    }
    const auto& mac = macros.macro (detail);
    const int n = static_cast<int> (mac.cibles.size());
    const int l = zone.getWidth() / compost_plugin::Macros::ciblesMax;
    for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
    {
        const bool la = i < n;
        auto col = juce::Rectangle<int> (zone.getX() + i * l, zone.getY(), l - 10, zone.getHeight());
        colonnes[static_cast<size_t> (i)] = la ? col : juce::Rectangle<int>();
        auto& x = retraits[static_cast<size_t> (i)];
        auto& lo = mins[static_cast<size_t> (i)];
        auto& hi = maxs[static_cast<size_t> (i)];
        x.setVisible (la);
        lo.setVisible (la);
        hi.setVisible (la);
        if (! la)
            continue;
        auto haut = col.removeFromTop (18);
        x.setBounds (haut.removeFromRight (24));
        col.removeFromTop (2);
        lo.setBounds (col.removeFromTop (14).withTrimmedLeft (32)); // etape AA : MIN et MAX en 12 points
        col.removeFromTop (2);
        hi.setBounds (col.removeFromTop (14).withTrimmedLeft (32));
        const auto& c = mac.cibles[static_cast<size_t> (i)];
        if (! lo.isMouseButtonDown())
            lo.setValue (c.min, juce::dontSendNotification);
        if (! hi.isMouseButtonDown())
            hi.setValue (c.max, juce::dontSendNotification);
    }
    ciblesVues = n;
}

juce::Rectangle<int> BandeMacros::zoneNom (int k) const
{
    if (detail >= 0 || k < 0 || k >= compost_plugin::Macros::nb)
        return {};
    return cellules[static_cast<size_t> (k)].withTrimmedLeft (46);
}

int BandeMacros::macroSous (juce::Point<int> p) const
{
    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        if (zoneNom (k).contains (p))
            return k;
    return -1;
}

void BandeMacros::mouseUp (const juce::MouseEvent& e)
{
    if (const int k = macroSous (e.getPosition()); k >= 0 && ! e.mouseWasDraggedSinceMouseDown())
        ouvrir (k);
}

void BandeMacros::mouseMove (const juce::MouseEvent& e)
{
    const int k = macroSous (e.getPosition());
    setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (k != survolee)
    {
        survolee = k;
        repaint();
    }
}

juce::String BandeMacros::getTooltip()
{
    const int k = macroSous (getMouseXYRelative());
    if (k < 0)
        return {};
    const auto& mac = macros.macro (k);
    juce::String t = utf8 ("Macro ") + juce::String (k + 1) + " : ";
    if (mac.cibles.empty())
        t << utf8 ("aucun réglage.");
    else
        for (size_t i = 0; i < mac.cibles.size(); ++i)
            t << (i > 0 ? ", " : "") << macros.nomReglage (mac.cibles[i].id) << " (" << juce::roundToInt (mac.cibles[i].min * 100.0f)
              << utf8 (" à ") << juce::roundToInt (mac.cibles[i].max * 100.0f) << " %)";
    return t + utf8 (" Clic : voir, assigner, régler les plages.");
}

void BandeMacros::actualiser()
{
    if (macros.page() != pageVue)
        remplirPages();
    annuler.setEnabled (macros.peutAnnuler());
    assigner.setToggleState (detail >= 0 && macros.apprentissage() == detail, juce::dontSendNotification);
    juce::String etat;
    etat << macros.page() << "/" << macros.apprentissage() << "/" << detail << "/" << (int) macros.peutAnnuler();
    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        etat << "|" << macros.nomDe (k) << "=" << macros.texteValeur (k) << "#" << (int) macros.macro (k).cibles.size();
    if (detail >= 0)
    {
        const auto& mac = macros.macro (detail);
        for (const auto& c : mac.cibles)
            etat << "|" << c.id << ":" << c.min << ":" << c.max << (macros.tenuParHote (c.id) ? "H" : "");
        if (static_cast<int> (mac.cibles.size()) != ciblesVues)
            placer();
    }
    if (etat != vu)
    {
        vu = etat;
        if (detail >= 0)
            placer(); // les plages (un autre geste, un etat relu)
        repaint();
    }
}

void BandeMacros::paint (juce::Graphics& g)
{
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (12.0f));
    g.drawText ("MACROS", zoneTitre, juce::Justification::centredLeft);
    if (detail < 0)
    {
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            const auto z = zoneNom (k);
            const auto& mac = macros.macro (k);
            const bool vide = mac.cibles.empty();
            const bool apprend = macros.apprentissage() == k;
            g.setFont (droz::ui::caps (12.0f));
            g.setColour (apprend ? c::accent : (survolee == k ? c::text : c::dim));
            g.drawFittedText (droz::ui::upper (macros.nomDe (k)), z.withHeight (30), juce::Justification::topLeft, 2, 0.8f);
            g.setFont (droz::ui::body (12.0f));
            g.setColour (vide ? c::dim : c::text);
            const auto texte = vide ? utf8 ("libre") : macros.texteValeur (k);
            g.drawFittedText (texte, z.withTrimmedTop (32).withHeight (18), juce::Justification::centredLeft, 1, 0.9f);
            if (mac.cibles.size() > 1)
            {
                g.setColour (c::dim);
                g.setFont (droz::ui::body (12.0f));
                g.drawText ("x" + juce::String (static_cast<int> (mac.cibles.size())), z.withTrimmedTop (32).withHeight (18),
                            juce::Justification::centredRight);
            }
        }
        return;
    }

    // Detail : "MACRO 3" puis son nom, ou la consigne pendant l'apprentissage.
    const auto& mac = macros.macro (detail);
    g.setColour (c::text);
    g.setFont (droz::ui::caps (12.0f));
    g.drawText (droz::ui::upper (utf8 ("Macro ") + juce::String (detail + 1)), zoneEntete.withHeight (15), juce::Justification::centredLeft);
    g.setFont (droz::ui::body (12.0f));
    const bool apprend = macros.apprentissage() == detail;
    g.setColour (apprend ? c::accent : c::dim);
    g.drawFittedText (apprend ? utf8 ("Toucher un contrôle de la page…") : macros.nomDe (detail),
                      zoneEntete.withTrimmedTop (15).withHeight (15), juce::Justification::centredLeft, 1, 0.9f);
    for (int i = 0; i < static_cast<int> (mac.cibles.size()) && i < compost_plugin::Macros::ciblesMax; ++i)
    {
        const auto col = colonnes[static_cast<size_t> (i)];
        const auto& cible = mac.cibles[static_cast<size_t> (i)];
        const bool hote = macros.tenuParHote (cible.id);
        g.setFont (droz::ui::body (12.0f));
        g.setColour (hote ? c::dim : c::text);
        g.drawFittedText (macros.nomReglage (cible.id) + (hote ? utf8 (" (hôte)") : juce::String()), col.withHeight (18).withTrimmedRight (28),
                          juce::Justification::centredLeft, 1, 0.8f);
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (12.0f));
        g.drawText ("MIN", juce::Rectangle<int> (col.getX(), col.getY() + 20, 30, 14), juce::Justification::centredLeft);
        g.drawText ("MAX", juce::Rectangle<int> (col.getX(), col.getY() + 36, 30, 14), juce::Justification::centredLeft);
    }
    if (mac.cibles.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        auto z = getLocalBounds().withTrimmedLeft (zoneEntete.getRight() + 12).withRight (annuler.getX() - 24);
        g.drawFittedText (utf8 ("Aucun réglage : « Assigner », puis toucher un contrôle de la page."), z, juce::Justification::centredLeft, 2);
    }
}
