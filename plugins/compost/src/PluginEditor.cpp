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
    const int posees = processor.porteesVues();
    if (chef() && posees != toutesLesPortees)
        reste.removeFromBottom (hauteurAjout);
    const int cases = juce::jlimit (1, compost_plugin::casesMax, t.cases);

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
    g.xCases = g.xPortees + pt::largeurDebut (quintes, g.interligne);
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
    const float bas = g.n > 0 ? g.rangees[static_cast<size_t> (g.n - 1)].zone.getBottom() : g.zone.getBottom();
    return juce::Rectangle<float> (g.xCases + g.largeurCase * static_cast<float> (k), g.chiffrages.getY(), g.largeurCase, bas - g.chiffrages.getY())
        .reduced (2.0f, 0.0f);
}

int Cycle::caseSous (juce::Point<float> position) const
{
    const auto table = processor.tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return -1;
    const auto g = const_cast<Cycle*> (this)->geometrie (table);
    for (int k = 0; k < table.cases; ++k)
        if (boite (k, g).contains (position))
            return k % accordsDuCycle (table);
    return -1;
}

int Cycle::roleSous (juce::Point<float> position) const
{
    const auto table = processor.tableVue();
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
    const int posees = processor.porteesVues();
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
    const int posees = processor.porteesVues();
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
    const auto table = processor.tableVue();
    const int posees = processor.porteesVues();
    const int mode = valeur (processor, "mode");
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
    const auto table = processor.tableVue();
    if (k < 0 || k >= table.cases || k >= compost_plugin::casesMax)
        return utf8 ("La partition : une portée par rôle, ce que chacun joue sur le cycle (un trait = la durée de la note). Clic sur "
                     "une portée ou son nom : cette piste joue ce rôle. Clic sur une case : l'entendre et choisir son accord ; "
                     "clic sur un chiffrage : pareil, sans changer de rôle ; clic sur une note : l'entendre seule.");
    juce::String t;
    t << utf8 ("Case ") << juce::String (k % accordsDuCycle (table) + 1) << " : " << affiche (table, k);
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
        const bool imposee = processor.casesSaisies()[static_cast<size_t> (k % accordsDuCycle (table))][0] != 0;
        t << (imposee ? utf8 (". Accord gardé (carré orange)") : utf8 (". Accord libre, tiré par la progression"))
          << utf8 (". Clic : l'entendre et choisir son accord ; clic sur une note : l'entendre seule.");
    }
    return t;
}

void Cycle::mouseMove (const juce::MouseEvent& e)
{
    const auto table = processor.tableVue();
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
            setTooltip (utf8 ("Portée ") + utf8 (nomDePortee (role)) + utf8 (" : clic pour que cette piste joue ce rôle (ses réglages s'affichent en bas)."));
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

void Cycle::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    const auto table = processor.tableVue();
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
            clic (k % accordsDuCycle (table));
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
    // Sur une portee ou son nom : elle devient le role de la piste (plus de curseur Role, retour 7 du 04/12).
    if (isEnabled() && processor.roleDeLaPiste() != rangee->role)
        processor.choisirRole (rangee->role);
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
}

void Cycle::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    namespace pt = compost_plugin::portee;
    const auto table = processor.tableVue();
    const int caseJouee = processor.vuCase.load();
    const int role = processor.roleDeLaPiste();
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
    for (int k = 0; k < table.cases; ++k)
    {
        const auto b = boite (k, geo);
        const int indice = k % accords;
        const bool jouee = k == caseJouee;
        const bool imposee = estChef && saisies[static_cast<size_t> (indice)][0] != 0;

        g.setColour (c::background);
        g.fillRoundedRectangle (b, m::corner);
        if (jouee)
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
        g.setColour ((choisie || rangee.role == roleSurvole ? c::text : c::dim).withMultipliedAlpha (muette ? 0.6f : 1.0f));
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

    fermerBouton.setButtonText ("Fermer");
    fermerBouton.setTooltip (utf8 ("Ferme le sélecteur sans rien changer (Échap)."));
    fermerBouton.onClick = [this] { fermer(); };

    saisie.setTooltip (utf8 ("Chiffrage dans l'écriture affichée (réglage Chiffrage) : en classique, VII = sol majeur en la mineur et "
                             "bVII = VII abaissé ; en moderne, bVII = sol majeur en la mineur. L'autre écriture sert si celle-ci ne se lit "
                             "pas. Entrée : le garder à la case."));
    saisie.setTextToShowWhenEmpty (utf8 ("chiffrage"), c::dim);
    saisie.setFont (droz::ui::body (13.0f));
    saisie.onReturnKey = [this] { valider(); };
    saisie.onEscapeKey = [this] { fermer(); };

    addAndMakeVisible (fermerBouton);
    addAndMakeVisible (saisie);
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
    actuel = utf8 (r.chiffrage (i));
    const auto table = processor.tableVue();
    joue = i < table.cases ? utf8 (table.chiffrages[i]) : juce::String();
    duMode = compost_plugin::accordsDuModeDe (compost_plugin::baseEmbarquee(), r);
    emprunts = compost_plugin::empruntsDe (compost_plugin::baseEmbarquee(), r);

    // Les suggestions : hors du fil de message (jusqu'a 0,5 s). Le resultat est depose dans le courrier et releve par
    // la minuterie ; une reponse d'une ouverture plus ancienne est ignoree.
    const int g = ++generation;
    calcul.removeAllJobs (false, 0); // un calcul d'une ouverture plus ancienne, pas encore commence, ne sert plus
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

    reconstruire (true);
    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
}

void Selecteur::fermer()
{
    ++generation;
    stopTimer();
    caseOuverte = -1;
    setVisible (false);
    if (surFermeture != nullptr)
        surFermeture();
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
    if (recues)
        return true;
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
    reconstruire (false);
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

void Selecteur::choisir (const juce::String& chiffrage, bool tape, bool peutLiberer)
{
    if (caseOuverte < 0)
        return;
    // Recliquer l'accord deja fixe a cette case la libere (retour de Fx du 2026-12-02 : pas de bouton dedie).
    const bool liberer = peutLiberer && ! tape && actuel.isNotEmpty() && chiffrage == actuel;
    juce::String erreur;
    if (processor.saisirCase (caseOuverte, liberer ? juce::String() : chiffrage, erreur, tape))
    {
        // Le selecteur reste ouvert sur la case et se refait a jour (retours de Fx sur le 0.0.5 : pas de fermeture
        // automatique). Plus tard, sur le fil de message : on est peut-etre dans le clic d'un bouton que la remise a jour
        // detruit.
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
            if (moi == nullptr || ! moi->isVisible() || moi->caseOuverte != i)
                return;
            moi->ouvrir (i);
            if (auto* parent = moi->getParentComponent())
                parent->resized(); // le nombre d'emprunts peut changer (accord tape hors des listes)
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

Selecteur::Choix& Selecteur::ajouter (std::vector<Choix>& liste, const juce::String& chiffrage, const juce::String& aide)
{
    Choix choix;
    choix.chiffrage = chiffrage;
    choix.affiche = afficher (chiffrage);
    choix.bouton = std::make_unique<juce::TextButton>();
    // Le texte du bouton passe en capitales dans l'habillage : le chiffrage, lui, garde sa casse (iv n'est pas IV).
    // On le dessine donc par-dessus, dans paint ; le bouton garde le cadre, le survol, l'etat allume.
    choix.bouton->setButtonText ({});
    const bool fixe = chiffrage == actuel && actuel.isNotEmpty();
    choix.bouton->setTooltip (fixe ? utf8 ("Gardé à cette case. Clic : libère la case (rendue à la progression choisie).") : aide);
    choix.bouton->setClickingTogglesState (false);
    choix.bouton->setToggleState (fixe, juce::dontSendNotification);
    // Un seul geste (etape R) : clic = entendre et essayer, reclic = garder, clic sur l'accord garde = liberer. Un
    // double-clic est donc un essai puis un "garder". Le bouton ne prend pas le focus clavier : Entree reste au selecteur.
    choix.bouton->setWantsKeyboardFocus (false);
    choix.bouton->onClick = [this, chiffrage] { cliquer (chiffrage); };
    addAndMakeVisible (*choix.bouton);
    liste.push_back (std::move (choix));
    return liste.back();
}

void Selecteur::reconstruire (bool tout)
{
    // A l'arrivee des suggestions, seule leur rangee est refaite : les boutons du mode et des emprunts restent en
    // place (un clic commence pendant le calcul n'est pas perdu), on met seulement a jour leur etat.
    enTete.clear();
    if (tout)
    {
        mode.clear();
        ailleurs.clear();
    }
    if (caseOuverte < 0)
        return;

    const bool erreur = recues && ! suggestions.erreur.empty();

    // Les suggestions du moteur, les plus probables d'abord.
    if (recues && ! erreur)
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
            aide << utf8 (". Clic : l'entendre et l'essayer ; reclic : le garder.");
            ajouter (enTete, utf8 (s.chiffrage), aide).probabilite = s.probabilite;
        }

    // Les accords du mode, a place fixe (ordre des degres) : on les retrouve toujours au meme endroit. Ceux que le
    // moteur ne peut pas poser a cette case (voisine identique, garde) sont grises.
    for (size_t k = 0; k < duMode.size(); ++k)
    {
        const auto chiffrage = utf8 (duMode[k]);
        double p = -1.0;
        for (const auto& s : suggestions.accords)
            if (utf8 (s.chiffrage) == chiffrage)
                p = s.probabilite;
        juce::String aide;
        if (! recues || erreur)
            aide << utf8 ("Accord du mode. Clic : l'entendre et l'essayer ; reclic : le garder.");
        else if (p >= 0.0)
            aide << utf8 ("Accord du mode, ") << pourcent (p) << utf8 (" à cette case. Clic : l'entendre et l'essayer ; reclic : le garder.");
        else
            aide << utf8 ("Accord du mode que le moteur ne pose pas à cette case (même accord qu'une voisine fixée, ou impossible ici).");
        if (tout)
            ajouter (mode, chiffrage, aide);
        auto& bouton = *mode[k].bouton;
        if (! bouton.getToggleState())
            bouton.setTooltip (aide);
        bouton.setEnabled (bouton.getToggleState() || ! recues || erreur || p >= 0.0); // l'accord fixe reste cliquable : il libere
    }

    if (tout)
    {
        // Accord fixe absent des listes (tape a la main : "V7/ii", ou un quatre sons en triades) : il entre en tete des
        // emprunts, allume, pour qu'un clic le libere.
        bool present = false;
        for (const auto& x : duMode)
            present = present || utf8 (x) == actuel;
        for (const auto& e : emprunts)
            present = present || utf8 (e.chiffrage) == actuel;
        if (actuel.isNotEmpty() && ! present)
            ajouter (ailleurs, actuel, {});
    }
    if (tout)
        for (const auto& e : emprunts)
            ajouter (ailleurs, utf8 (e.chiffrage),
                 utf8 ("Hors du mode : ") + utf8 (e.origine) + utf8 (". Clic : l'entendre et l'essayer ; reclic : le garder à la case (le moteur garde la conduite des voix)."));

    // Une preselection que les suggestions arrivees grisent (le moteur ne la pose pas a cette case) est oubliee.
    for (const auto* liste : { &enTete, &mode, &ailleurs })
        for (const auto& c : *liste)
            if (preselection.isNotEmpty() && c.chiffrage == preselection && ! c.bouton->isEnabled())
                preselection.clear();

    resized();
    repaint();
}

namespace
{
constexpr int libelleSelecteur = 104;    // colonne des libelles, a gauche des rangees
constexpr int largeurMode = 50, largeurEmprunt = 60, empruntsRangees = 2;

int rangees (int n, int largeur, int largeurBouton)
{
    const int parRangee = juce::jmax (1, (largeur + 4) / (largeurBouton + 4));
    return juce::jmax (1, (n + parRangee - 1) / parRangee);
}
} // namespace

int Selecteur::hauteurVoulue (int largeur) const
{
    const int l = largeur - 2 * m::gap - libelleSelecteur;
    const int rm = rangees (static_cast<int> (mode.size()), l, largeurMode);
    const int re = juce::jmin (empruntsRangees, rangees (static_cast<int> (ailleurs.size()), l, largeurEmprunt));
    return 2 * 10 + m::row + 8 + (m::row + 18) + 8 + rm * (m::row + 4) - 4 + 8 + re * (m::row + 4) - 4;
}

void Selecteur::placer (std::vector<Choix>& liste, juce::Rectangle<int>& zone, int largeur, int rangeesMax)
{
    // Rangees de boutons ; ce qui ne tient plus (rangees au-dela de "rangeesMax", ou hauteur de la fenetre) est cache
    // (reste la saisie), jamais ecrase.
    int n = 1;
    auto ligne = zone.removeFromTop (juce::jmin (m::row, zone.getHeight()));
    for (auto& choix : liste)
    {
        if (ligne.getWidth() < largeur)
        {
            ++n;
            zone.removeFromTop (juce::jmin (4, zone.getHeight()));
            ligne = zone.removeFromTop (n <= rangeesMax ? juce::jmin (m::row, zone.getHeight()) : 0);
        }
        const bool tient = ligne.getHeight() == m::row;
        choix.bouton->setVisible (tient);
        choix.bouton->setBounds (ligne.removeFromLeft (largeur));
        ligne.removeFromLeft (4);
    }
}

void Selecteur::resized()
{
    auto zone = getLocalBounds().reduced (m::gap, 10);

    // En haut : le titre a gauche, la saisie a droite.
    auto haut = zone.removeFromTop (m::row);
    fermerBouton.setBounds (haut.removeFromRight (84));
    haut.removeFromRight (m::gap);
    saisie.setBounds (haut.removeFromRight (120));
    haut.removeFromRight (m::gap);
    titre = haut;
    zone.removeFromTop (8);

    // Suggestions : une rangee de cartes, chiffrage, puis la barre de probabilite et le pourcentage dessous.
    auto ligne = zone.removeFromTop (m::row + 18);
    libelleEnTete = ligne.removeFromLeft (libelleSelecteur).withHeight (m::row);
    zoneEnTete = ligne;
    {
        auto cartes = zoneEnTete.withHeight (m::row);
        const int largeur = juce::jmin (96, (cartes.getWidth() - (suggestionsMax - 1) * 6) / suggestionsMax);
        for (auto& choix : enTete)
        {
            choix.bouton->setBounds (cartes.removeFromLeft (largeur));
            cartes.removeFromLeft (6);
        }
    }
    zone.removeFromTop (8);

    const int l = zone.getWidth() - libelleSelecteur;
    auto blocMode = zone.removeFromTop (rangees (static_cast<int> (mode.size()), l, largeurMode) * (m::row + 4) - 4);
    libelleMode = blocMode.removeFromLeft (libelleSelecteur).withHeight (m::row);
    zoneMode = blocMode;
    placer (mode, blocMode, largeurMode, 8);
    zone.removeFromTop (juce::jmin (8, zone.getHeight()));

    libelleEmprunts = zone.removeFromLeft (libelleSelecteur).withHeight (juce::jmin (m::row, zone.getHeight()));
    zoneEmprunts = zone;
    placer (ailleurs, zone, largeurEmprunt, empruntsRangees);
}

void Selecteur::paint (juce::Graphics& g)
{
    const auto fond = getLocalBounds().toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (fond, m::corner);
    g.setColour (c::line);
    g.drawRoundedRectangle (fond.reduced (0.5f), m::corner, 1.0f);

    juce::String t;
    t << droz::ui::upper (utf8 ("Case ")) << juce::String (caseOuverte + 1);
    g.setColour (c::text);
    g.setFont (droz::ui::caps (11.0f));
    g.drawText (t, titre, juce::Justification::centredLeft);

    // A cote du titre : l'etat de la case, ou le message d'une saisie refusee.
    juce::String detail;
    if (message.isNotEmpty())
        detail = message;
    else if (preselection.isNotEmpty())
        detail << utf8 ("à l'essai : ") << afficher (preselection) << utf8 (". Recliquer pour le garder (ou Entrée).");
    else if (actuel.isNotEmpty())
        detail << utf8 ("gardée : ") << afficher (actuel) << utf8 (". Cliquer l'accord allumé la libère.");
    else
        detail << utf8 ("libre, donnée par la progression choisie") << (joue.isNotEmpty() ? utf8 (" : ") + afficher (joue) : juce::String())
               << utf8 (". Clic : essayer un accord ; reclic : le garder.");
    const bool caches = std::any_of (ailleurs.begin(), ailleurs.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); })
                        || std::any_of (mode.begin(), mode.end(), [] (const Choix& x) { return ! x.bouton->isVisible(); });
    if (caches && message.isEmpty())
        detail << utf8 (" Agrandir la fenêtre pour voir tous les accords, ou taper le chiffrage.");
    g.setColour (message.isNotEmpty() ? c::text : c::dim);
    g.setFont (droz::ui::body (13.0f));
    g.drawFittedText (detail, titre.withTrimmedLeft (72), juce::Justification::centredLeft, 1, 0.75f);

    const auto libelle = [&g] (juce::Rectangle<int> zone, const char* texte)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (droz::ui::upper (utf8 (texte)), zone, juce::Justification::centredLeft);
    };
    libelle (libelleEnTete, "Suggestions");
    libelle (libelleMode, "Du mode");
    libelle (libelleEmprunts, "Emprunts");

    if (! recues && annonce)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (utf8 ("Le moteur classe les accords de cette case..."), zoneEnTete.withHeight (m::row),
                    juce::Justification::centredLeft);
    }
    else if (! suggestions.erreur.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (utf8 ("Pas de suggestion : ") + utf8 (suggestions.erreur), zoneEnTete, juce::Justification::centredLeft, 2);
    }

    for (const auto& choix : enTete)
    {
        // Barre de probabilite sous la carte : piste grise, part en orange, pourcentage a droite.
        auto barre = choix.bouton->getBounds().withY (choix.bouton->getBottom() + 4).withHeight (14);
        auto texte = barre.removeFromRight (34);
        const auto piste = barre.toFloat().withSizeKeepingCentre ((float) barre.getWidth(), m::stroke);
        g.setColour (c::line);
        g.fillRect (piste);
        g.setColour (c::accent);
        g.fillRect (piste.withWidth (piste.getWidth() * (float) juce::jlimit (0.0, 1.0, choix.probabilite)));
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (pourcent (choix.probabilite), texte, juce::Justification::centredRight);
    }
    if (ailleurs.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (utf8 ("Aucun emprunt pour cette gamme."), zoneEmprunts.withHeight (m::row), juce::Justification::centredLeft);
    }
}

void Selecteur::paintOverChildren (juce::Graphics& g)
{
    // Le chiffrage de chaque bouton, en gardant sa casse ; le bouton allume (case fixee ici) est plein orange.
    const auto ecrire = [&g, this] (const Choix& choix)
    {
        const auto& b = *choix.bouton;
        const float alpha = b.isEnabled() ? 1.0f : 0.35f;
        g.setColour ((b.getToggleState() ? c::background : c::text).withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (choix.affiche, b.getBounds().reduced (4, 0), juce::Justification::centred, 1);
        if (preselection.isNotEmpty() && choix.chiffrage == preselection && ! b.getToggleState())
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
    if (k == juce::KeyPress::escapeKey)
    {
        fermer();
        return true;
    }
    if (k == juce::KeyPress::returnKey)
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
    filtre.addItem (utf8 ("Tous les styles"), 1);
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        filtre.addItem (nomStyle (k), k + 2);
    filtre.setTooltip (utf8 ("Montre seulement les progressions courantes dans un style (score d'au moins 1 : au moins "
                             "aussi courantes qu'en moyenne des styles). Rien n'est retiré du catalogue : le curseur "
                             "Commune → Rare et le dé parcourent toujours toute la liste. Par défaut : tous."));
    filtre.setSelectedId (processor.filtreStyle.load() + 2, juce::dontSendNotification);
    filtre.onChange = [this]
    {
        processor.filtreStyle = juce::jlimit (-1, compost_plugin::nbStylesPeses - 1, filtre.getSelectedId() - 2);
        relever();
    };
    addAndMakeVisible (filtre);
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
        if (vue != nullptr)
        {
            const auto& base = compost_plugin::baseEmbarquee();
            for (const auto& l : vue->lignes)
            {
                juce::String t;
                for (const auto& a : l.cases)
                    t << (t.isEmpty() ? "" : "  ") << utf8 (compost_plugin::chiffrageAffiche (base, vue->contexte.gamme, a, moderne == 1));
                textes.push_back (t);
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
        filtre.setSelectedId (f + 2, juce::dontSendNotification);
        filtreFam.setSelectedId (g + 2, juce::dontSendNotification);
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
    for (size_t i = 0; i < vue->lignes.size(); ++i)
        if ((! filtrant || compost_plugin::montreeParFiltre (vue->lignes[i], filtreVu))
            && (! parFamille || compost_plugin::montreeParFamille (vue->lignes[i], filtreFamilleVu)))
            montrees.push_back (static_cast<int> (i));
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
    auto zone = getLocalBounds();
    zoneInfo = zone.removeFromTop (16);
    zoneAide = zone.removeFromBottom (m::row);
    zone.removeFromBottom (6);
    // Les deux entrees de la liste, cote a cote au-dessus des boutons : par style, par famille de fonctions.
    auto filtres = zone.removeFromBottom (m::row);
    zone.removeFromBottom (6);
    const int moitie = (filtres.getWidth() - m::gap) / 2;
    filtre.setBounds (filtres.removeFromLeft (moitie));
    filtres.removeFromLeft (m::gap);
    filtreFam.setBounds (filtres);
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
    if (chef && vue != nullptr && (filtreVu >= 0 || filtreFamilleVu >= 0) && aJour())
        aide = (filtreVu >= 0 && ! vue->notee) ? utf8 ("Scores de style indisponibles : filtre sans effet.")
               : (filtreFamilleVu >= 0 && ! vue->familles) ? utf8 ("Familles indisponibles : filtre sans effet.")
                                                            : juce::String (nbMontrees()) + utf8 (" sur ") + juce::String (nbLignes());
    const bool rare = chef && horsListe && aJour();
    if (rare)
        aide = utf8 ("Jouée : hors de la liste (plus rare).");
    g.setColour (rare ? c::accent : c::dim);
    g.drawText (aide, zoneAide, juce::Justification::centredLeft, true);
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
    curseur.setBounds (getLocalBounds().removeFromTop (hauteurCurseur));
}

float Crans::xOption (int i) const
{
    return static_cast<float> (curseur.getX()) + static_cast<float> (curseur.getPositionOfValue (curseur.getMinimum() + i));
}

void Crans::paint (juce::Graphics& g)
{
    const int n = options.size();
    if (n == 0)
        return;
    const float alpha = isEnabled() ? 1.0f : 0.35f;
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
    // Un clic sur une option la choisit (le curseur prend la valeur : l'attache en fait un geste complet).
    if (! isEnabled() || options.isEmpty() || e.mouseWasDraggedSinceMouseDown())
        return;
    int meilleure = 0;
    for (int i = 1; i < options.size(); ++i)
        if (std::abs (xOption (i) - e.position.x) < std::abs (xOption (meilleure) - e.position.x))
            meilleure = i;
    curseur.setValue (curseur.getMinimum() + meilleure, juce::sendNotificationSync);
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
    addAndMakeVisible (contenu);
    contenu.peindre = [this] (juce::Graphics& g) { peindre (g); };
    auto& ici = contenu;

    const auto menu = [&] (juce::ComboBox& boite, const char* id, const char* libelle, const char* aide)
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
            boite.addItemList (choix->choices, 1);
        else if (auto* entier = dynamic_cast<juce::AudioParameterInt*> (p.apvts.getParameter (id)))
            for (int v = entier->getRange().getStart(); v <= entier->getRange().getEnd(); ++v)
                boite.addItem (juce::String (v), v - entier->getRange().getStart() + 1);
        boite.setTooltip (utf8 (aide));
        ici.addAndMakeVisible (boite);
        attachesMenus.push_back (std::make_unique<AttacheMenu> (p.apvts, id, boite));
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
        libelles.push_back ({ utf8 ("Gamme"), &gamme, {} });
    }
    // Style (etape H, retour d'ecoute 6) : un style principal et "un peu de" un autre, ecrits dans les poids.
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        style.addItem (nomStyle (k), k + 1);
        unPeu.addItem (nomStyle (k), k + 2);
    }
    unPeu.addItem (utf8 ("Rien"), 1);
    style.setTooltip (utf8 ("Le style principal : ses enchaînements mesurés (pop rock : Rock Corpus et Billboard ; jazz, blues, latin, "
                            "folk, soul, classique : ChoCo ; electro, hip-hop, reggae, metal, punk : Chordonomicon) classent la liste et guident les tirages. Ce n'est pas une porte : toutes les progressions "
                            "restent dans la liste. Défaut : Pop rock."));
    unPeu.setTooltip (utf8 ("Mélange un peu d'un second style (35 %) au style principal. Chaque poids est aussi un "
                            "réglage automatisable (Poids jazz, Poids blues...). Défaut : rien."));
    style.onChange = [this] { if (style.getSelectedId() > 0) ecrirePoids (style.getSelectedId() - 1, unPeu.getSelectedId() - 2); };
    unPeu.onChange = [this] { if (style.getSelectedId() > 0) ecrirePoids (style.getSelectedId() - 1, unPeu.getSelectedId() - 2); };
    ici.addAndMakeVisible (style);
    ici.addAndMakeVisible (unPeu);
    libelles.push_back ({ utf8 ("Style"), &style, {} });
    libelles.push_back ({ utf8 ("Un peu de"), &unPeu, {} });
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

    for (int k = 0; k < PluginProcessor::nbEmplacements; ++k)
    {
        auto& b = emplacements[k];
        b.setButtonText (juce::String (k + 1));
        b.setTooltip (utf8 ("Emplacement ") + juce::String (k + 1)
                      + utf8 (" : les réglages du chef et les cases gardées y sont rangés. Automatisable (paramètre Emplacement)."));
        b.onClick = [this, k] { choisirEmplacement (k); };
        ici.addAndMakeVisible (b);
    }
    libelles.push_back ({ utf8 ("Emplacement"), &emplacements[0], {} });

    ici.addAndMakeVisible (liste);
    ici.addAndMakeVisible (cycle);
    cycle.setTooltip (utf8 ("La partition : une portée par rôle, ce que chacun joue sur le cycle. Clic sur une portée ou son nom : cette piste joue ce rôle. Clic sur une case : l'entendre et choisir son accord ; clic sur une note : l'entendre seule."));
    cycle.clic = [this] (int i) { ouvrirSelecteur (i); };

    // Cadre secondaire.
    menu (accords, "accords", "Accords", "Longueur du cycle, de 2 à 8 accords. Défaut : 4.");
    crans (sons, "sons", "Sons", "Triades ou accords de quatre sons. Défaut : Triades.");
    crans (duree, "duree_accord", "Durée",
           "Durée d'un accord : 2 mesures, 1 mesure ou 1/2 mesure (le rythme harmonique). Défaut : 1 mesure.");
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
        motif.setTooltip (utf8 ("Jeu d'accords : comment chaque accord est joué pendant sa durée. Rangés par familles "
                                "(tenus, pop rock folk, basse et accord, contretemps, funk, afro-latins, jazz, arpèges), "
                                "du plus simple au plus dense dans chacune. Un motif plus court que l'accord se répète, "
                                "plus long il est coupé. Défaut : Plaqué."));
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
        libelles.push_back ({ utf8 ("Motif"), &motif, {} });
    }
    crans (texture, "texture", "Conduite des voix",
           "Classique : les voix s'entendent séparées, elles évitent quintes et octaves parallèles, unissons et mouvements "
           "directs (au moins quatre voix en automatique). En bloc : elles peuvent bouger ensemble (parallèles, unissons, "
           "directes permis : pads, power chords), une voix par son de l'accord. Défaut : Classique.");
    crans (sortie, "sortie", "Sortie",
           "Son rôle : la partie choisie seulement, sur son canal (basse 1, accords 2, arpège 3, mélodie 4, batterie 10). 4 voix : "
           "basse canal 1 (la ligne du jeu de basse s'il y en a un) et accords canal 2 ensemble. Défaut : Son rôle.",
           { utf8 ("Son rôle"), utf8 ("4 voix") });
    curseur (ecoute, "temoin", "Écoute",
             "Écoute au casque : le petit son interne, pour entendre sans synthé (clics et batterie compris). Une pré-écoute, "
             "pas une sortie : le vrai son vient du MIDI, vers les instruments du DAW. Son volume ; double-clic : 0 (muet).", 44);
    ecoute.setTextValueSuffix (" %");
    // Roles (etape N, paliers/PALIER-3.md) : basse et arpege lies aux accords, calcules par le chef.
    menu (basseJeu, "basse_jeu", "Basse : jeu",
          "Comment la basse joue chaque accord. Suivre le motif : la voix grave, avec le motif (comme avant). Tenue : une "
          "note par accord. Pulsée : la note à chaque temps. Fondamentale-quinte : basse alternée. Octaves : la note et son "
          "octave en croches. Marchante : une noire par temps, chemin et approche vers l'accord suivant. Défaut : Suivre le motif.");
    menu (basseApproche, "basse_approche", "Basse : approche",
          "La note juste avant l'accord suivant. Selon le jeu : diatonique en marchante, aucune sinon. Corpus jazz : tirée "
          "avec les fréquences mesurées dans des walking bass de jazz (FiloBass). Défaut : Selon le jeu.");
    menu (arpegeOrdre, "arpege_ordre", "Arpège : ordre",
          "Dans quel ordre l'arpège joue les notes de l'accord (sans la basse), de la plus grave à la plus aiguë. Alberti : "
          "bas, haut, milieu, haut. Mélange : chaque note une fois par tour, ordre tiré (toujours le même pour une graine). "
          "Défaut : Montant.");
    menu (arpegeVitesse, "arpege_vitesse", "Vitesse",
          "Durée d'un pas de l'arpège, en valeur de note (triolet, pointée). Défaut : 1/16.");
    crans (arpegeOctaves, "arpege_octaves", "Octaves",
           "Sur combien d'octaves l'arpège monte (descend, en ordre descendant) avant de repartir. Défaut : 1.");
    curseur (arpegeGate, "arpege_gate", "Gate",
             "Durée de chaque note, en part du pas : moins de 100 % détaché, plus de 100 % lié. Double-clic : 80 %.", 44);
    crans (arpegeRedemarrage, "arpege_redemarrage", "Redémarrage",
           "Où l'arpège repart du début : à chaque accord, à chaque mesure, jamais (continu), ou à chaque accord sur la note la "
           "plus proche de la dernière jouée. Défaut : À chaque accord.",
           { utf8 ("Accord"), utf8 ("Mesure"), utf8 ("Continu"), utf8 ("Proche") });
    // Melodie (etape P) : compost::composerMelodie, reglages du chef.
    crans (melodieDensite, "melodie_densite", "Mélodie : densité",
           "Combien de notes chante la mélodie. Blanches : une note par temps fort. Noires : une par temps. Croches : une par "
           "temps, et un temps coupé en deux croches par demi-mesure. Les fins de phrase restent longues. Défaut : Croches.");
    menu (melodieAmbitus, "melodie_ambitus", "Ambitus",
          "Écart entre la note la plus grave et la plus aiguë de la mélodie, en demi-tons, au milieu du registre do4 à sol5 "
          "(Do3 à Sol4 à la française). 12 : une octave. Défaut : 12.");
    menu (melodiePhrase, "melodie_phrase", "Phrase",
          "Longueur d'une phrase en mesures : la mélodie respire et cadence à la fin de chaque phrase, la deuxième reprend "
          "le début de la première. Défaut : 4.");
    curseur (melodieOrnements, "melodie_ornements", "Ornements",
             "Chance qu'un temps fort qui change d'accord porte une appoggiature ou un retard (une note étrangère qui se "
             "résout). 0 % : que des notes de l'accord sur les temps forts. Double-clic : 20 %.", 44);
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
        batteriePatron.setTooltip (utf8 ("Le rythme de la batterie : un patron relevé dans une source par style (Native Instruments, "
                                         "MusicRadar, Wikipedia...), du plus simple au plus dense dans chaque style. Il se répète sur "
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
        libelles.push_back ({ utf8 ("Batterie : patron"), &batteriePatron, {} });
    }
    crans (batterieBasseKick, "batterie_basse_kick", "Basse et kick",
           "Comment la basse (un jeu de basse choisi) se cale sur le kick. Libre : elle garde son jeu. Suit : une note sur chaque "
           "kick (rock, funk, trap, drum and bass). Évite : une note entre deux kicks, coupée au kick suivant (house, techno). "
           "Sans effet si la basse suit le motif (choisir un jeu de basse) ou hors 4/4. Défaut : Libre.",
           { utf8 ("Libre"), utf8 ("Suit"), utf8 ("Évite") });
    crans (batterieRemplissage, "batterie_remplissage", "Remplissage",
           "Une mesure de remplissage (fill) en fin de phrase : toutes les 4 mesures, toutes les 8, ou à la fin du cycle ; crash "
           "et kick au temps qui suit. Les patrons jazz et shuffle n'en ont pas. Défaut : Aucun.",
           { utf8 ("Aucun"), utf8 ("4"), utf8 ("8"), utf8 ("Cycle") });

    crans (chiffrage, "chiffrage", "Chiffrage",
           "Classique : lu dans la gamme (VII en la mineur = sol majeur, V54). Moderne : rapporté à la gamme majeure de la "
           "tonique (bVII, IM7, Vsus4). Affichage seulement. Défaut : Classique.");
    crans (communes, "communes", "Notes communes",
           "Une note commune à deux accords voisins. Tenues : elle continue sans être rejouée. Rejouées : elle repart à "
           "chaque accord (piano, guitare). Vaut pour cette piste et ses clips. Défaut : Tenues.");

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
    preparerClip (clipBasse, PluginProcessor::roleBasse, "Glisser la basse",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la basse en clip (la ligne du jeu de basse, ou la voix grave "
                  "jouée avec le motif).");
    preparerClip (clipAccords, PluginProcessor::roleAccords, "Glisser les accords",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle des accords en clip (trois voix du haut, jouées avec le motif).");
    preparerClip (clipArpege, PluginProcessor::roleArpege, "Glisser l'arpège",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de l'arpège en clip, avec ses réglages.");
    preparerClip (clipMelodie, PluginProcessor::roleMelodie, "Glisser la mélodie",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la mélodie en clip, avec ses réglages.");
    preparerClip (clipBatterie, PluginProcessor::roleBatterie, "Glisser la batterie",
                  "À tirer vers une piste MIDI du DAW (un Drum Rack) : dépose le cycle de la batterie en clip, notes General MIDI "
                  "sur le canal 10 (kick 36, caisse claire 38, charley 42...).");

    // Le selecteur prend la place du cadre secondaire quand une case est choisie, sous le cycle qui reste visible ;
    // cache au depart.
    ici.addChildComponent (selecteur);
    selecteur.surFermeture = [this]
    {
        cycle.ouverte = -1;
        resized();
        repaint();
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
        if (std::abs (rapport - voulu) < 0.01)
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
    resized(); // le selecteur prend la place du cadre secondaire
    repaint();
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

void PluginEditor::choisirEmplacement (int k)
{
    auto* param = processor.apvts.getParameter ("emplacement");
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (k + 1)));
    param->endChangeGesture();
}

void PluginEditor::ecrirePoids (int principal, int secondaire)
{
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        const int voulu = k == principal ? 100 : (k == secondaire ? unPeuPoids : 0);
        if (auto* param = processor.apvts.getParameter (compost_plugin::idsPoids[k]))
        {
            const float v = param->convertTo0to1 (static_cast<float> (voulu) / 100.0f);
            if (std::abs (param->getValue() - v) > 1.0e-4f)
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (v);
                param->endChangeGesture();
            }
        }
    }
}

void PluginEditor::releverStyles()
{
    // Les menus montrent les poids tels qu'ils sont : le plus lourd en principal, le second (s'il y en a un) en "un peu
    // de". Des poids mis autrement (automation) se lisent au plus pres.
    compost_plugin::Poids p {};
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        p[static_cast<size_t> (k)] = juce::roundToInt (processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f);
    const int principal = compost_plugin::styleLePlusLourd (p);
    int secondaire = -1;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        if (k != principal && p[static_cast<size_t> (k)] > 0 && (secondaire < 0 || p[static_cast<size_t> (k)] > p[static_cast<size_t> (secondaire)]))
            secondaire = k;
    style.setSelectedId (principal >= 0 ? principal + 1 : 0, juce::dontSendNotification);
    unPeu.setSelectedId (secondaire >= 0 ? secondaire + 2 : 1, juce::dontSendNotification);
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
    if (const auto t = processor.tableVue(); t.alerte[0] != 0)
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
    dernierePartie = processor.roleDeLaPiste();
    if (dernierMode != 0 && selecteur.isVisible())
        selecteur.fermer();
    placer();
    cycle.actualiser();
    contenu.repaint();
}

void PluginEditor::timerCallback()
{
    const int courant = processor.emplacementCourant();
    for (int k = 0; k < PluginProcessor::nbEmplacements; ++k)
        emplacements[k].setToggleState (k == courant, juce::dontSendNotification);
    releverTaille();
    cycle.actualiser(); // portees posees, table : les boutons des portees suivent

    if (valeur (processor, "mode") != dernierMode || processor.roleDeLaPiste() != dernierePartie)
        adapter();
    releverStyles();
    releverPorts (false); // la liste des ports n'est relue qu'a l'ouverture du menu (pas d'enumeration en boucle)

    // Selecteur ouvert : si la gamme, les sons, la longueur du cycle, la tonique ou l'emplacement changent (geste,
    // automation, preset), ce qu'il propose ne vaut plus : on le rouvre sur la meme case si elle est encore dans le
    // cycle, sinon on le ferme.
    const juce::String empreinte = juce::String (valeur (processor, "gamme")) + "/" + juce::String (valeur (processor, "sons"))
                                   + "/" + juce::String (valeur (processor, "accords")) + "/" + juce::String (valeur (processor, "tonique"))
                                   + "/" + juce::String (courant) + "/" + juce::String (valeur (processor, "chiffrage"))
                                   + "/" + juce::String (style.getSelectedId()) + "/" + juce::String (unPeu.getSelectedId());
    if (empreinte != derniereEmpreinte)
    {
        derniereEmpreinte = empreinte;
        if (selecteur.isVisible())
        {
            const int i = selecteur.indice();
            if (i >= 0 && i < valeur (processor, "accords"))
                ouvrirSelecteur (i);
            else
                selecteur.fermer();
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
    const int partie = processor.roleDeLaPiste();
    if (! selecteur.isVisible())
    {
        // Le cadre du bas : les reglages du role choisi (la portee cliquee), sur un chef comme sur un pupitre.
        juce::String titre;
        switch (partie)
        {
            case compost_plugin::partieBasse: titre = utf8 ("Basse : comment elle joue"); break;
            case compost_plugin::partieArpege: titre = utf8 ("Arpège : comment il joue"); break;
            case compost_plugin::partieMelodie: titre = utf8 ("Mélodie : comment elle chante"); break;
            case compost_plugin::partieBatterie: titre = utf8 ("Batterie : comment elle joue"); break;
            default: titre = utf8 ("Accords : comment ils sont joués"); break;
        }
        droz::ui::drawPanel (g, cadre, titre);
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
        const auto t = processor.tableVue();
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
    const int partie = processor.roleDeLaPiste();
    const bool choix = chef && selecteur.isVisible();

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

    // Ce que montre la page : la progression (tonalite, style, position, emplacements, liste) sur un chef seulement ;
    // le cadre du bas montre les reglages du role choisi. La graine n'est plus en facade (le de la tire ; elle reste un
    // parametre de l'hote).
    juce::Component* duChef[] = { &tonique, &gamme, &style, &unPeu, &rang, &de, &liste };
    for (auto* x : duChef)
        x->setVisible (chef);
    graine.setVisible (false);
    for (auto& b : emplacements)
        b.setVisible (chef);
    juce::Component* cadreTout[] = { &motif, &texture, &communes, &basseJeu, &basseApproche, &arpegeOrdre,
                                     &arpegeVitesse, &arpegeOctaves, &arpegeGate, &arpegeRedemarrage, &melodieDensite,
                                     &melodieAmbitus, &melodiePhrase, &melodieOrnements, &clipBasse, &clipAccords, &clipArpege,
                                     &clipMelodie, &accords, &sons, &duree, &batteriePatron, &batterieBasseKick,
                                     &batterieRemplissage, &clipBatterie };
    for (auto* x : cadreTout)
        x->setVisible (false); // places plus bas selon le cas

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

    // Sous le bandeau : la progression (chef), ou ce que suit le pupitre.
    if (chef)
    {
        auto ligne = area.removeFromTop (hC);
        colonne (ligne, 72, &tonique);
        colonne (ligne, 190, &gamme);
        colonne (ligne, 124, &style);
        colonne (ligne, 124, &unPeu);
        {
            auto col = ligne.removeFromLeft (230);
            ligne.removeFromLeft (m::gap);
            libelleDe (&rang) = col.removeFromTop (14);
            auto l = col.removeFromTop (m::row);
            de.setBounds (l.removeFromRight (m::row).reduced (1));
            l.removeFromRight (8);
            rang.setBounds (l);
        }
        {
            auto col = ligne;
            libelleDe (&emplacements[0]) = col.removeFromTop (14);
            auto l = col.removeFromTop (m::row);
            const int n = PluginProcessor::nbEmplacements;
            const int largeur = juce::jmin (30, (l.getWidth() - (n - 1) * 4) / n);
            for (auto& b : emplacements)
            {
                b.setBounds (l.removeFromLeft (largeur));
                l.removeFromLeft (4);
            }
        }
        zoneTitrePupitre = {};
    }
    else
        zoneTitrePupitre = area.removeFromTop (m::row + 4);
    area.removeFromTop (m::gap);

    // La liste des progressions a droite de la partition, sur sa hauteur (chef seulement) : un tiers de la largeur, de
    // 280 a 360 pixels.
    const auto placerListe = [this, chef] (juce::Rectangle<int>& zone)
    {
        if (! chef)
        {
            cadreListe = {};
            return;
        }
        const int l = juce::jlimit (280, 360, zone.getWidth() / 3);
        cadreListe = zone.removeFromRight (l);
        zone.removeFromRight (m::gap);
        liste.setBounds (cadreListe.reduced (m::gap).withTrimmedTop (18)); // sous le titre du cadre (drawPanel)
    };

    // Une case choisie : le selecteur prend la place du cadre du bas, a la hauteur qu'il lui faut, la partition garde le
    // reste (jamais moins de 200 pixels). Rien ne se recouvre.
    if (choix)
    {
        const int h = juce::jmin (selecteur.hauteurVoulue (area.getWidth()), area.getHeight() - m::gap - 200);
        selecteur.setBounds (area.removeFromBottom (juce::jmax (m::row + 20, h)));
        area.removeFromBottom (m::gap);
        placerListe (area);
        cycle.setBounds (area);
        return;
    }

    // Le cadre du bas : les reglages du role choisi (la portee cliquee), puis sur un chef le cycle (accords, sons,
    // duree), les notes communes de la piste, et le clip du role a glisser.
    cadre = area.removeFromBottom (2 * m::gap + 18 + 2 * hC + m::gap);
    auto interieur = cadre.reduced (m::gap);
    interieur.removeFromTop (18);
    {
        auto ligne = interieur.removeFromTop (hC);
        switch (partie)
        {
            case compost_plugin::partieBasse:
                colonne (ligne, 220, &basseJeu);
                colonne (ligne, 200, &basseApproche);
                break;
            case compost_plugin::partieArpege:
                colonne (ligne, 190, &arpegeOrdre);
                colonne (ligne, 120, &arpegeVitesse);
                colonne (ligne, 130, &arpegeOctaves);
                colonne (ligne, 160, &arpegeGate);
                colonne (ligne, 230, &arpegeRedemarrage);
                break;
            case compost_plugin::partieMelodie:
                colonne (ligne, 200, &melodieDensite);
                colonne (ligne, 100, &melodieAmbitus);
                colonne (ligne, 130, &melodiePhrase);
                colonne (ligne, 180, &melodieOrnements);
                break;
            case compost_plugin::partieBatterie:
                colonne (ligne, 300, &batteriePatron);
                colonne (ligne, 200, &batterieBasseKick);
                colonne (ligne, 240, &batterieRemplissage);
                break;
            default:
                colonne (ligne, 300, &motif);
                colonne (ligne, 160, &texture);
                break;
        }
    }
    interieur.removeFromTop (m::gap);
    {
        auto rangee = interieur.removeFromTop (hC);
        auto* clip = partie == compost_plugin::partieBasse ? &clipBasse
                     : partie == compost_plugin::partieArpege ? &clipArpege
                     : partie == compost_plugin::partieMelodie ? &clipMelodie
                     : partie == compost_plugin::partieBatterie ? &clipBatterie : &clipAccords;
        clip->setBounds (rangee.removeFromRight (200).withTrimmedTop (14).withHeight (m::row));
        clip->setVisible (true);
        rangee.removeFromRight (m::gap);
        if (chef)
        {
            colonne (rangee, 64, &accords);
            colonne (rangee, 130, &sons);
            colonne (rangee, 200, &duree);
        }
        if (partie != compost_plugin::partieBatterie) // la batterie joue seule, sans notes communes
            colonne (rangee, 160, &communes);
    }

    area.removeFromBottom (m::gap);
    placerListe (area);
    cycle.setBounds (area);
}
