// Interface de Compost : la partition (une portee par role) et le bouton du muet (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include "compost/critique.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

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
    ajout.setTooltip (utf8 ("Remet la portée d'un rôle retiré (Accords, Basse, Arpège, Mélodie, Batterie, Nappe, Contrechant) : il rejoue, avec ses réglages."));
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
    struct Besoin { int haut = 0, bas = 0; bool noms = false; bool lettres = false; }; // etape AM : la bande des lettres de la forme
    std::array<Besoin, compost_plugin::nbRoles> besoins {};
    int totalPas = 0, nbBatterie = 0, ouvertes = 0;
    float fixe = 0.0f;
    // Etape AB2 (question 2 du 05/12, reponse a avec la nuance de Fx) : sur un pupitre, seule la portee affichee est
    // ouverte ; les autres tiennent sur une ligne fine avec leur nom (un clic les ouvre).
    const int ouverte = chef() ? -1 : processor.roleAfficheVu();
    for (const int role : ordre)
    {
        if ((posees & (1 << role)) == 0)
            continue;
        auto& r = g.rangees[static_cast<size_t> (g.n)];
        r.role = role;
        if (ouverte >= 0 && role != ouverte)
        {
            r.repliee = true;
            fixe += hauteurRepliee;
            ++g.n;
            continue;
        }
        ++ouvertes;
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
                b.lettres = role == compost_plugin::partieMelodie && t.nbReperes > 0;
            }
            totalPas += b.haut - b.bas + 4;
            fixe += (b.noms ? hauteurNoms : 0.0f) + (b.lettres ? hauteurLettres : 0.0f);
        }
        ++g.n;
    }
    if (g.n == 0)
        return g;
    // Etape AK : 56 au moins (68 avant) : quand "Plus" ouvre deux rangees de reglages sur un chef (Melodie, Accords), la
    // derniere portee reste dans la partition ; les lignes de la batterie se resserrent (ecart de 10 au plus juste).
    const float pourBatterie = nbBatterie > 0 ? juce::jmin (84.0f, juce::jmax (56.0f, reste.getHeight() / static_cast<float> (juce::jmax (1, ouvertes)))) : 0.0f;
    // Etape AN : 2,8 au plus serre (3,5 avant) : six portees, dont la nappe qui couvre jusqu'a quatre octaves, tiennent.
    // Etape AO : sept portees. Si elles ne tiennent pas a 2,8, les bandes des noms de notes tombent d'abord (les notes
    // restent ; le survol les nomme), puis l'interligne descend jusqu'a 2,4.
    if (totalPas > 0 && 2.0f * (reste.getHeight() - fixe - pourBatterie) / static_cast<float> (totalPas) < 2.8f)
        for (int i = 0; i < g.n; ++i)
            if (auto& b = besoins[static_cast<size_t> (i)]; b.noms)
            {
                b.noms = false;
                fixe -= hauteurNoms;
            }
    g.interligne = totalPas > 0 ? juce::jlimit (2.4f, 8.0f, 2.0f * (reste.getHeight() - fixe - pourBatterie) / static_cast<float> (totalPas)) : 6.0f;
    const float demi = g.interligne * 0.5f;
    float pris = pourBatterie + fixe;
    for (int i = 0; i < g.n; ++i)
        if (const auto& r = g.rangees[static_cast<size_t> (i)]; r.role != compost_plugin::partieBatterie && ! r.repliee)
            pris += static_cast<float> (besoins[static_cast<size_t> (i)].haut - besoins[static_cast<size_t> (i)].bas + 4) * demi;
    // Le reste, partage entre les portees ouvertes (une portee repliee garde sa ligne fine).
    const float marge = juce::jmax (0.0f, (reste.getHeight() - pris) / static_cast<float> (juce::jmax (1, ouvertes)));
    float y = reste.getY();
    for (int i = 0; i < g.n; ++i)
    {
        auto& r = g.rangees[static_cast<size_t> (i)];
        const auto& b = besoins[static_cast<size_t> (i)];
        if (r.repliee)
        {
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), hauteurRepliee };
            r.yDoCentral = r.zone.getCentreY();
        }
        else if (r.role == compost_plugin::partieBatterie)
        {
            const float h = pourBatterie + marge;
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), h };
            r.ecart = juce::jlimit (10.0f, 18.0f, (h - 16.0f) / 4.0f);
            r.yDoCentral = y + (h - 4.0f * r.ecart) * 0.5f;
        }
        else
        {
            const float bandes = (b.noms ? hauteurNoms : 0.0f) + (b.lettres ? hauteurLettres : 0.0f);
            const float h = static_cast<float> (b.haut - b.bas + 4) * demi + bandes + marge;
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), h };
            r.yDoCentral = y + marge * 0.5f + bandes + static_cast<float> (b.haut + 2) * demi;
            r.lettres = b.lettres;
            r.noms = b.noms;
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
    const int affiche = processor.roleAfficheVu(); // etape AB2 : sur un pupitre, la portee ouverte deplace les autres
    if (posees == porteesVues && mode == modeVu && affiche == afficheVu && getLocalBounds() == boundsVus && table.numero == numeroPlace && lignesPretes
        && table.numero == numeroVu && valeur (processor, "communes") + 2 * valeur (processor, "communes_basse") == communesVues)
        return;
    porteesVues = posees;
    modeVu = mode;
    afficheVu = affiche;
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
                     "une portée ou son nom : ses réglages s'affichent en bas (le rôle joué ne change pas : il se choisit en "
                     "haut, « joue »). Clic sur une case : l'entendre et choisir son accord ; clic sur une note : l'entendre seule.");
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
    const bool valide = table.cases > 0 && table.cases <= compost_plugin::casesMax;
    const auto geo = valide ? geometrie (table) : Geometrie {};
    const int voyant = valide ? voyantSous (table, geo, e.position) : -1;
    if (k != survolee || role != roleSurvole || voyant != voyantSurvole)
    {
        survolee = k;
        roleSurvole = role;
        voyantSurvole = voyant;
        const auto* r = role >= 0 ? geo.rangeeDe (role) : nullptr; // etape AJ : plus de pointeur dans une geometrie temporaire
        if (voyant >= 0) // etape AJ : la remarque du critique, sa regle, son niveau et sa source
        {
            setTooltip (texteVoyant (table, voyant));
            numeroBulle = table.numero;
        }
        else if (r != nullptr && r->repliee)
            setTooltip (utf8 ("Portée ") + utf8 (nomDePortee (role)) + utf8 (" repliée : clic pour l'ouvrir et afficher ses réglages en bas "
                                                                             "(ce qu'on y change va au chef). Le rôle joué ne change pas."));
        else if (surNom)
            setTooltip (utf8 ("Portée ") + utf8 (nomDePortee (role)) + utf8 (" : clic pour afficher ses réglages en bas, sous les motifs. Le rôle "
                                                                             "joué par cette piste ne change pas : il se choisit en haut (« joue »)."));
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
    voyantSurvole = -1;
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
    // Etape AB2 : le double-clic sur le nom d'une portee ne change plus le role joue (seul le menu "joue" de l'en-tete
    // le change, question 1 du 05/12) ; il reste celui qui libere une note imposee.
    if (e.position.x < g.xCases || ! chef())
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
    processor.rafraichirTableAffichee(); // etape AA : la table du moment (le glisser a pu durer pendant une publication)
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
    // Sur une portee ou son nom : elle est affichee, ses reglages dans le cadre du bas, chef comme pupitre (etape AB2,
    // question 1 du 05/12, reponse a). Le role JOUE ne change jamais ici : seul le menu "joue" de l'en-tete le change.
    // Sur un pupitre, la portee affichee s'ouvre et les autres se replient (question 2). Une portee repliee : rien d'autre.
    if (isEnabled())
        processor.afficherRole (rangee->role);
    if (rangee->repliee)
    {
        actualiser();
        repaint();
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
    // Le role joue de la piste (etape AB2 : appele par le menu "joue" de l'en-tete, PluginEditor ; plus par la partition).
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
    // Etape AL (regle batterie-mesures) : le patron choisi est d'une autre mesure que celle de l'hote ; celui qui joue a sa
    // place, en petit, au-dessus de la portee a droite.
    if (table.infoBatterie[0] != 0)
    {
        g.setColour (c::dim.withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (12.0f));
        g.drawText (utf8 (table.infoBatterie), juce::Rectangle<float> (geo.xCases, y0 - ecart - 16.0f, geo.zone.getRight() - geo.xCases - 4.0f, 14.0f),
                    juce::Justification::centredRight, true);
    }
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
    const bool noms = rangee.noms; // etape AO : decide par la geometrie (la bande peut tomber faute de place)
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
    // Etape AM (regle melodie-forme-lettres) : au-dessus de la portee de la melodie (et de ses noms de notes), la forme :
    // A ou A' au debut de chaque phrase, avec un filet ; la lettre de chaque part en minuscule. Une lettre qui ne tient
    // pas avant la suivante n'est pas ecrite.
    if (rangee.role == compost_plugin::partieMelodie && rangee.lettres)
    {
        lettresDessinees = 0;
        const int haut = juce::jmax (static_cast<int> (l.pasMax), pt::pasLigneHaute (rangee.cleDeFa) + 1) + 2;
        const float yBas = rangee.yDoCentral - static_cast<float> (haut) * geo.interligne * 0.5f - (noms ? hauteurNoms : 0.0f);
        const auto bande = juce::Rectangle<float> (geo.xCases, yBas - hauteurLettres, geo.zone.getRight() - geo.xCases, hauteurLettres);
        const auto policePhrase = droz::ui::body (12.0f).boldened();
        const auto policePart = droz::ui::body (12.0f).italicised();
        const int nb = juce::jlimit (0, compost_plugin::reperesMax, table.nbReperes);
        for (int i = 0; i < nb; ++i)
        {
            const auto& r = table.reperes[i];
            if (r.debut < 0.0f || r.debut >= static_cast<float> (table.cases))
                continue;
            const float x = geo.xCases + r.debut * geo.largeurCase;
            const float xSuivant = i + 1 < nb ? geo.xCases + table.reperes[i + 1].debut * geo.largeurCase : geo.zone.getRight();
            juce::String phrase, part;
            if (r.phrase != 0)
                phrase = r.phrase == 2 ? "A'" : "A";
            if (r.lettre != 0)
                part = juce::String::charToString (static_cast<juce::juce_wchar> (r.lettre));
            const float lp = phrase.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (policePhrase, phrase) + 3.0f;
            const float lq = part.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (policePart, part) + 3.0f;
            if (x + 3.0f + lp + lq > xSuivant)
                continue;
            if (r.phrase != 0)
            {
                g.setColour (c::dim.withMultipliedAlpha (0.6f * alpha));
                g.fillRect (juce::Rectangle<float> (x - 0.5f, bande.getY() + 1.0f, 1.0f, bande.getHeight() - 2.0f));
                g.setColour (clair.withMultipliedAlpha (alpha));
                g.setFont (policePhrase);
                g.drawText (phrase, juce::Rectangle<float> (x + 3.0f, bande.getY(), lp, bande.getHeight()), juce::Justification::centredLeft, false);
            }
            if (! part.isEmpty())
            {
                g.setColour (c::dim.withMultipliedAlpha (alpha));
                g.setFont (policePart);
                g.drawText (part, juce::Rectangle<float> (x + 3.0f + lp, bande.getY(), lq, bande.getHeight()), juce::Justification::centredLeft, false);
            }
            ++lettresDessinees;
        }
    }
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

bool Cycle::critiqueVisible() const { return valeur (processor, "critique") == 0; }

juce::Rectangle<float> Cycle::boiteVoyant (const Geometrie& g, const Rangee& r, int k) const
{
    // En haut a droite de la case, dans la rangee du role ; sur le filet d'une portee repliee. Diametre : un interligne
    // (6 a 9 pixels a 100 %), au moins 6.
    const float d = juce::jlimit (6.0f, 9.0f, g.interligne);
    const float x = g.xCases + g.largeurCase * static_cast<float> (k + 1) - d - 5.0f;
    const float y = r.repliee ? r.zone.getCentreY() - d * 0.5f : r.zone.getY() + 4.0f;
    return { x, y, d, d };
}

int Cycle::voyantSous (const compost_plugin::Table& t, const Geometrie& g, juce::Point<float> position) const
{
    if (! critiqueVisible())
        return -1;
    for (int i = 0; i < juce::jlimit (0, compost_plugin::remarquesMax, t.nbRemarques); ++i)
    {
        const auto& r = t.remarques[i];
        const auto* rangee = g.rangeeDe (r.role);
        if (rangee != nullptr && r.kase >= 0 && r.kase < t.cases && boiteVoyant (g, *rangee, r.kase).expanded (4.0f).contains (position))
            return r.role * compost_plugin::casesMax + r.kase;
    }
    return -1;
}

juce::String Cycle::texteVoyant (const compost_plugin::Table& t, int cle)
{
    if (cle < 0)
        return {};
    const int role = cle / compost_plugin::casesMax, k = cle % compost_plugin::casesMax;
    juce::String s = utf8 ("Critique, ") + utf8 (nomDePortee (role)) + utf8 (", case ") + juce::String (k + 1);
    if (const auto& ch = affiche (t, k); ch.isNotEmpty())
        s += " (" + ch + ")";
    s += " :";
    for (int i = 0; i < juce::jlimit (0, compost_plugin::remarquesMax, t.nbRemarques); ++i)
    {
        const auto& r = t.remarques[i];
        if (r.role != role || r.kase != k)
            continue;
        const std::string regle (r.regle, ::strnlen (r.regle, compost_plugin::regleMax));
        const auto n = compost::noticeDe (compost_plugin::baseEmbarquee(), regle);
        const juce::String niveau = n.niveau == "prouve" ? utf8 ("prouvé") : utf8 (n.niveau.c_str());
        s += "\n\n" + utf8 (r.erreur ? "Erreur : " : "Avertissement : ") + utf8 (std::string (r.texte, ::strnlen (r.texte, compost_plugin::texteRemarqueMax)).c_str());
        s += "\n" + utf8 ("Règle ") + utf8 (regle);
        if (niveau.isNotEmpty())
            s += utf8 (", savoir : ") + niveau + " (" + utf8 (n.lettre.c_str()) + ")";
        if (! n.source.empty())
        {
            auto source = n.source;
            if (source.size() > 240)
                source = source.substr (0, 237) + "...";
            s += "\n" + utf8 ("Source : ") + utf8 (source.c_str());
        }
    }
    if (t.remarquesEnTrop > 0)
        s += "\n\n" + juce::String (t.remarquesEnTrop) + utf8 (" autre(s) remarque(s) non montrée(s) : l'outil MCP critiquer_composition les donne toutes.");
    s += utf8 ("\n\nRien n'est corrigé d'office. Masquer : réglage Critique, en haut.");
    return s;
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
    porteesRepliees = 0;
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

    // Les portees : sur un chef toutes en clair ; sur un pupitre la portee ouverte en clair, les autres repliees (etape
    // AB2) ; un role muet s'efface (35 %, comme un controle desactive).
    for (int i = 0; i < geo.n; ++i)
    {
        const auto& rangee = geo.rangees[static_cast<size_t> (i)];
        const bool choisie = rangee.role == role;
        const bool muette = processor.muet (rangee.role);
        const bool enClair = estChef || choisie || rangee.role == vu; // etape AB2 : la portee ouverte d'un pupitre, en clair
        const float alpha = muette ? 0.35f : (enClair ? 1.0f : 0.7f);
        const auto clair = enClair ? c::text : c::dim;

        if (choisie) // le role de la piste : "c'est regle ici"
        {
            g.setColour (c::accent);
            const float h = juce::jmin (24.0f, rangee.zone.getHeight() - 4.0f);
            g.fillRect (juce::Rectangle<float> (rangee.zone.getX(), rangee.zone.getCentreY() - h * 0.5f, 3.0f, h));
        }
        g.setColour ((rangee.role == vu || rangee.role == roleSurvole ? c::text : c::dim).withMultipliedAlpha (muette ? 0.6f : 1.0f));
        g.setFont (droz::ui::body (rangee.repliee ? 14.0f : 15.0f));
        g.drawText (utf8 (nomDePortee (rangee.role)), juce::Rectangle<float> (rangee.zone.getX() + 10.0f, rangee.zone.getCentreY() - 11.0f, 80.0f, 22.0f),
                    juce::Justification::centredLeft, false);
        if (i > 0)
        {
            g.setColour (c::line.withMultipliedAlpha (0.6f));
            g.fillRect (juce::Rectangle<float> (rangee.zone.getX(), rangee.zone.getY() - 0.5f, largeurNoms - 10.0f, 1.0f));
        }
        if (rangee.repliee)
        {
            // Etape AB2 : une portee repliee (pupitre) : son nom et un filet, un clic l'ouvre.
            g.setColour ((rangee.role == roleSurvole ? c::dim : c::line).withMultipliedAlpha (muette ? 0.6f : 1.0f));
            g.fillRect (juce::Rectangle<float> (geo.xPortees, rangee.zone.getCentreY() - 0.5f, geo.zone.getRight() - geo.xPortees, 1.0f));
            ++porteesRepliees;
            continue;
        }

        if (rangee.role == compost_plugin::partieBatterie)
            dessinerBatterie (g, table, geo, rangee, caseJouee, clair, alpha);
        else
            dessinerRole (g, table, geo, rangee, clair, alpha, position);
        ++porteesDessinees;
    }

    // Etape AJ (regle critique-voyants) : les voyants du critique, discrets, un par portee et par case remarquee. Une
    // info-bulle de voyant devenue fausse (nouvelle table, Critique masquee) s'efface sans attendre un geste.
    voyantsDessines = 0;
    if (voyantSurvole >= 0 && (! critiqueVisible() || table.numero != numeroBulle))
    {
        voyantSurvole = -1;
        setTooltip (aideDeCase (survolee));
    }
    if (critiqueVisible())
    {
        std::array<std::uint8_t, compost_plugin::nbRoles * compost_plugin::casesMax> vus {}; // 1 : avertissement, 2 : erreur
        for (int i = 0; i < juce::jlimit (0, compost_plugin::remarquesMax, table.nbRemarques); ++i)
        {
            const auto& r = table.remarques[i];
            if (r.role < 0 || r.role >= compost_plugin::nbRoles || r.kase < 0 || r.kase >= table.cases)
                continue;
            auto& v = vus[static_cast<size_t> (r.role * compost_plugin::casesMax + r.kase)];
            v = std::max<std::uint8_t> (v, r.erreur ? 2 : 1);
        }
        for (size_t cle = 0; cle < vus.size(); ++cle)
        {
            if (vus[cle] == 0)
                continue;
            const auto* rangee = geo.rangeeDe (static_cast<int> (cle) / compost_plugin::casesMax);
            if (rangee == nullptr)
                continue;
            const auto b = boiteVoyant (geo, *rangee, static_cast<int> (cle) % compost_plugin::casesMax);
            const bool survole = static_cast<int> (cle) == voyantSurvole;
            g.setColour (c::accent.withMultipliedAlpha (survole ? 1.0f : 0.85f));
            if (vus[cle] == 2)
                g.fillEllipse (b);
            else
                g.drawEllipse (b.reduced (0.75f), 1.5f);
            ++voyantsDessines;
        }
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
    // bout de la case jouee (la premiere a l'arret), sur la portee du role de la piste (la premiere a hauteurs sinon). Etape
    // AB2 : jamais sur une portee repliee (pupitre : la portee ouverte, si elle a des hauteurs ; batterie ouverte : rien).
    {
        const Rangee* cible = nullptr;
        for (int i = 0; i < geo.n; ++i)
        {
            const auto& r = geo.rangees[static_cast<size_t> (i)];
            if (r.role == compost_plugin::partieBatterie || r.repliee)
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
