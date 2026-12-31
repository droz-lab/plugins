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
    // Etape BA2 (PALIER-5.md 8) : "M" (muet) dans un petit carre ; allume (le role est muet) : plein, "c'est regle
    // ici" ; sinon un cadre fin, la lettre grise (claire au survol).
    const bool muet = getToggleState();
    const float alpha = isEnabled() ? 1.0f : 0.35f;
    const auto zone = getLocalBounds().toFloat().withSizeKeepingCentre (20.0f, 20.0f);
    if (muet)
    {
        g.setColour (c::choix.withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (zone, 3.0f);
    }
    else
    {
        g.setColour ((survole ? c::dim : c::line).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (zone.reduced (0.5f), 3.0f, 1.0f);
    }
    g.setColour ((muet ? c::background : (survole ? c::text : c::dim)).withMultipliedAlpha (alpha));
    g.setFont (droz::ui::body (12.0f));
    g.drawText ("M", zone, juce::Justification::centred, false);
}

juce::Colour Cycle::couleurVoix (int role, bool papier)
{
    // Les couleurs de role de droz::ui, les memes dans Humus (Fx, 30/12/2026) ; l'orange reste a ce qui joue. L'ordre des
    // roles est celui de compost_plugin::partie...
    using Role = c::Role;
    static_assert (compost_plugin::partieBasse == static_cast<int> (Role::basse) && compost_plugin::partieAccords == static_cast<int> (Role::accords)
                   && compost_plugin::partieArpege == static_cast<int> (Role::arpege) && compost_plugin::partieMelodie == static_cast<int> (Role::melodie)
                   && compost_plugin::partieBatterie == static_cast<int> (Role::batterie) && compost_plugin::partieNappe == static_cast<int> (Role::nappe)
                   && compost_plugin::partieContrechant == static_cast<int> (Role::contrechant) && compost_plugin::partieFx == static_cast<int> (Role::fx));
    const auto couleur = c::role (static_cast<Role> (juce::jlimit (0, c::nbRolesDroz - 1, role)));
    return papier ? c::surPapier (couleur) : couleur;
}

Cycle::Encre Cycle::encre (bool papier)
{
    // Noir : le fond et l'encre de la page. Papier : la paire papier / encre de droz::ui.
    if (papier)
        return { c::papier, c::encre.withAlpha (0.55f), c::encre, c::encre.withAlpha (0.6f) };
    return { c::background, c::dim.withMultipliedAlpha (0.6f), c::text, c::dim };
}

void Cycle::montrerSeule (int role)
{
    if (sansPortees)
        return; // etape EB : les reglages de toutes les voix restent la
    // Etape BA2 (chef) : une voix seule en grand ; la meme : tout deplier ; une autre : y passer.
    seule = (role < 0 || role == seule) ? -1 : role;
    if (seule >= 0)
        processor.afficherRole (seule);
    actualiser();
    repaint();
}

bool Cycle::estSolo (int role) const
{
    const int posees = processor.porteesAffichees();
    if ((posees & (1 << role)) == 0 || processor.muet (role))
        return false;
    int autres = 0;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (r != role && (posees & (1 << r)) != 0)
            ++autres;
    if (autres == 0)
        return false;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (r != role && (posees & (1 << r)) != 0 && ! processor.muet (r))
            return false;
    return true;
}

void Cycle::basculerSolo (int role)
{
    // Etape BA2 (SUPPOSE : pas de nouveau reglage, le solo passe par les muets, suivis par les pupitres) : S allume, toutes
    // les voix posees rejouent ; S eteint, cette voix joue seule (les autres voix posees deviennent muettes).
    const int posees = processor.porteesAffichees();
    const bool deja = estSolo (role);
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        if ((posees & (1 << r)) == 0)
            continue;
        const bool voulu = deja ? false : r != role;
        if (auto* x = processor.apvts.getParameter (PluginProcessor::idsMuets[r]); x != nullptr && (x->getValue() > 0.5f) != voulu)
        {
            x->beginChangeGesture();
            x->setValueNotifyingHost (voulu ? 1.0f : 0.0f);
            x->endChangeGesture();
        }
    }
    actualiser();
    repaint();
}

Cycle::Cycle (PluginProcessor& p) : processor (p)
{
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        auto& son = muets[static_cast<size_t> (r)];
        son.setTooltip (utf8 ("M (muet) : fait taire ") + utf8 (nomDuRole (r))
                        + utf8 (" sur toutes les pistes qui jouent ce rôle (allumé : muet). Automatisable et mappable en "
                                "pad (paramètre Muet). Défaut : le rôle joue."));
        auto& solo = solos[static_cast<size_t> (r)];
        solo.setButtonText ("S");
        solo.setClickingTogglesState (false);
        solo.setTooltip (utf8 ("S (solo) : ") + utf8 (nomDuRole (r))
                         + utf8 (" joue seul (les autres voix posées passent en muet) ; reclic : toutes rejouent."));
        solo.onClick = [this, r] { basculerSolo (r); };
        addChildComponent (solo);
        addChildComponent (son);
        attachesMuets.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, PluginProcessor::idsMuets[r], son));
        auto& x = retraits[static_cast<size_t> (r)];
        x.setButtonText ("x");
        x.setTooltip (utf8 ("Retire cette voix : elle ne joue plus, ses réglages sont gardés. « + Ajouter une voix » la remet."));
        x.onClick = [this, r] { retirer (r); };
        addChildComponent (x);
    }
    ajout.setButtonText (utf8 ("+ Ajouter une voix"));
    ajout.setTooltip (utf8 ("Remet la portée d'un rôle retiré (Accords, Basse, Arpège, Mélodie, Batterie, Nappe, Contrechant, FX) : il rejoue, avec ses réglages."));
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
    annuler.setTooltip (utf8 ("Annuler la note. Revient aux notes imposées d'avant le dernier changement."));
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
    // Etape BE : apres une retouche, l'annuler ; plus tard, rendre aux roles retouches leurs lignes composees.
    retouche.onClick = [this]
    {
        if (processor.annulerRetouche())
            annoncer (utf8 ("Retouche annulée : la pièce d'avant revient."), false);
        else if (! processor.retouchesCourantes().vide())
        {
            processor.oublierRetouches (-1);
            annoncer (utf8 ("Lignes rendues : Compost les compose de nouveau."), false);
        }
        actualiser();
        repaint();
    };
    addChildComponent (retouche);
    // Etape CB (R10 de Fx) : le zoom de la partition, en haut a gauche (au-dessus des noms des voix).
    zoomMoins.setButtonText (juce::String::charToString (0x2212));
    zoomMoins.setTooltip (utf8 ("Zoom arrière sur le temps : les mesures se resserrent. Les huit voix et leurs noms ne bougent "
                                "pas. Ctrl + molette : zoom autour du pointeur."));
    zoomMoins.onClick = [this] { zoomer (1.0f / 1.25f, (largeurNoms + static_cast<float> (getWidth()) - largeurDroite) * 0.5f); };
    zoomPlus.setButtonText ("+");
    zoomPlus.setTooltip (utf8 ("Zoom avant sur le temps : les mesures s'élargissent, la molette les fait défiler. Les huit voix et "
                               "leurs noms ne bougent pas. Ctrl + molette : zoom autour du pointeur."));
    zoomPlus.onClick = [this] { zoomer (1.25f, (largeurNoms + static_cast<float> (getWidth()) - largeurDroite) * 0.5f); };
    zoomAjuster.setButtonText (utf8 ("Ajuster"));
    zoomAjuster.setTooltip (utf8 ("Toutes les mesures dans la fenêtre (zoom 100 %)."));
    zoomAjuster.onClick = [this] { ajusterZoom(); };
    for (auto* b : { &zoomMoins, &zoomPlus, &zoomAjuster })
        addAndMakeVisible (*b);
}

void Cycle::zoomer (float facteur, float autour)
{
    // Le temps sous le pointeur reste en place : le defilement suit le facteur reellement applique (borne 1 a zoomMax).
    const auto& table = processor.tableAffichee();
    const auto avant = table.cases > 0 && table.cases <= compost_plugin::casesMax ? geometrie (table) : Geometrie {};
    const float h0 = processor.zoomH.load();
    const float h1 = juce::jlimit (1.0f, PluginProcessor::zoomMax, h0 * facteur);
    if (std::abs (h1 - h0) < 1.0e-4f)
        return;
    const float ax = juce::jmax (0.0f, autour - avant.xCasesFixe);
    defilH = (defilH + ax) * (h1 / h0) - ax;
    processor.zoomH = h1;
    actualiser();
    repaint();
}

void Cycle::ajusterZoom()
{
    processor.zoomH = 1.0f;
    defilH = 0.0f;
    actualiser();
    repaint();
}

void Cycle::defiler (float dx)
{
    defilH += dx;
    actualiser(); // la geometrie borne le defilement
    repaint();
}

void Cycle::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
    if (e.mods.isCommandDown() || e.mods.isCtrlDown())
        zoomer (d > 0.0f ? 1.1f : (d < 0.0f ? 1.0f / 1.1f : 1.0f), e.position.x);
    else if (processor.zoomH.load() <= 1.0001f)
        Component::mouseWheelMove (e, w); // rien a faire defiler : la molette va a qui la veut (hote)
    else
        defiler (-120.0f * d);
}

void Cycle::annoncer (const juce::String& texte, bool refus)
{
    messageNote = refus ? utf8 ("Impossible : ") + texte : texte;
    messageJusqua = juce::Time::getMillisecondCounterHiRes() + (refus ? 9000.0 : 7000.0);
    repaint();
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

Cycle::Geometrie Cycle::geometrie (const compost_plugin::Table& t, bool huitVoix)
{
    namespace pt = compost_plugin::portee;
    rafraichir (t);
    Geometrie g;
    g.zone = getLocalBounds().toFloat();
    g.zone.removeFromRight (largeurDroite); // etape EA : le preset et le motif de chaque voix, au bout des portees
    auto reste = g.zone;
    g.chiffrages = reste.removeFromTop (hauteurChiffrages);
    const int posees = huitVoix ? toutesLesPortees : processor.porteesAffichees();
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
    // marge de chaque cote ; la bande des lettres de la forme (melodie). "fixe" : les portees repliees.
    struct Besoin { int haut = 0, bas = 0; bool noms = false; bool lettres = false; }; // etape AM : la bande des lettres de la forme
    std::array<Besoin, compost_plugin::nbRoles> besoins {};
    int nbBatterie = 0, ouvertes = 0;
    float fixe = 0.0f;
    // Etape AB2 (question 2 du 05/12, reponse a avec la nuance de Fx) : sur un pupitre, seule la portee affichee est
    // ouverte ; les autres tiennent sur une ligne fine avec leur nom (un clic les ouvre).
    // Etape BA2 : sur un chef, la voix seule (double-clic sur son nom) s'ouvre de meme.
    // Etape EB : la vue Reglages les montre toutes.
    const int ouverte = chef() ? (sansPortees ? -1 : seule) : processor.roleAfficheVu();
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
        if (rythmique (role)) // etape CF : les FX aussi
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
                b.noms = false; // etape CB (P3 de Fx) : plus aucun nom de note sur une portee
                b.lettres = role == compost_plugin::partieMelodie && t.nbReperes > 0;
            }
        }
        ++g.n;
    }
    if (g.n == 0)
        return g;
    // Etape CB (R9 de Fx, 09/12) : toutes les voix ouvertes a la meme hauteur, batterie comprise ; un interligne commun,
    // le plus grand qui laisse tenir chaque portee dans sa rangee (plafond : interligneMaxi, ou interligneSeule pour une
    // voix seule). La batterie : 8,5 ecarts (hampes raccourcies) et 8 de marge.
    const float zH = juce::jlimit (1.0f, PluginProcessor::zoomMax, processor.zoomH.load());
    g.portees = reste;
    const float hRangee = juce::jmax (8.0f, (reste.getHeight() - fixe) / static_cast<float> (juce::jmax (1, ouvertes)));
    const float plafond = (ouvertes <= 1 ? interligneSeule : interligneMaxi);
    g.interligne = plafond;
    for (int i = 0; i < g.n; ++i)
        if (const auto& r = g.rangees[static_cast<size_t> (i)]; ! rythmique (r.role) && ! r.repliee)
        {
            const auto& b = besoins[static_cast<size_t> (i)];
            const float bandes = b.lettres ? hauteurLettres : 0.0f;
            g.interligne = juce::jmin (g.interligne, 2.0f * (hRangee - bandes) / static_cast<float> (b.haut - b.bas + 4));
        }
    g.interligne = juce::jmax (2.4f, g.interligne);
    const float demi = g.interligne * 0.5f;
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
        else if (rythmique (r.role))
        {
            // Etape BA4 : une portee de cinq lignes en notation standard. Etape CB : hampes des mains 3 ecarts au-dessus
            // de la ligne du haut, des pieds 1,5 sous la ligne du bas (3,5 et 2 avant) ; l'ecart suit la rangee (4 a 10),
            // sans depasser deux interlignes et demi des autres voix.
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), hRangee };
            r.ecart = juce::jlimit (4.0f, 10.0f, juce::jmin ((hRangee - 8.0f) / 8.5f, juce::jmax (6.0f, 2.5f * g.interligne)));
            const float hauteurUtile = 8.5f * r.ecart;
            r.yDoCentral = y + juce::jmax (4.0f, (hRangee - hauteurUtile) * 0.5f) + 3.0f * r.ecart; // la ligne du haut
        }
        else
        {
            // Etape CB (P3) : plus de bande des noms de notes ; le survol nomme les notes.
            const float bandes = b.lettres ? hauteurLettres : 0.0f;
            const float utile = static_cast<float> (b.haut - b.bas + 4) * demi + bandes;
            r.zone = { g.zone.getX(), y, g.zone.getWidth(), hRangee };
            r.yDoCentral = y + juce::jmax (0.0f, (hRangee - utile) * 0.5f) + bandes + static_cast<float> (b.haut + 2) * demi;
            r.lettres = b.lettres;
            r.noms = false;
        }
        y = r.zone.getBottom();
    }
    const int quintes = t.orthographiee ? t.quintes : 0;
    g.xPortees = g.zone.getX() + largeurNoms;
    // Etape BA4 : la batterie n'ecrit plus le nom de ses lignes (notation standard) ; sa cle tient dans 22.
    // Etape BA2 : le chiffre de mesure apres la cle et l'armure.
    const float interligneCles = g.interligne; // etape DG : a la taille dessinee (bornee avant : la premiere note mordait sur le chiffre de mesure)
    g.xCasesFixe = g.xPortees + juce::jmax (pt::largeurDebut (quintes, interligneCles), nbBatterie > 0 ? 22.0f : 0.0f) + pt::largeurMesure (interligneCles);
    // Etape CB (R10) : les mesures s'etirent du zoom horizontal et defilent sous les cles (qui restent).
    const float largeurVue = juce::jmax (1.0f, g.zone.getRight() - g.xCasesFixe);
    defilH = juce::jlimit (0.0f, largeurVue * (zH - 1.0f), defilH);
    g.xCases = g.xCasesFixe - defilH;
    g.largeurCase = largeurVue * zH / static_cast<float> (cases);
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
    if (position.x < g.xCasesFixe - 2.0f || position.x > g.zone.getRight())
        return -1; // etapes CB et EA : sous les cles ou sous le bloc de droite, rien (une case qui a defile n'y est plus)
    for (int k = 0; k < table.cases; ++k)
        if (boite (k, g).contains (position))
            return compost_plugin::caseDuCycle (table, k);
    return -1;
}

juce::String Cycle::grilleAffichee()
{
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return {};
    juce::StringArray accords;
    std::array<bool, compost_plugin::casesMax> vus {};
    for (int k = 0; k < table.cases; ++k)
    {
        if (table.decoupee && table.suite[k] != 0)
            continue;
        const int i = compost_plugin::caseDuCycle (table, k);
        if (i < 0 || i >= compost_plugin::casesMax || vus[static_cast<size_t> (i)])
            continue;
        vus[static_cast<size_t> (i)] = true;
        accords.add (affiche (table, k));
    }
    return accords.joinIntoString (" ");
}

juce::Rectangle<int> Cycle::zoneChiffrageDe (int indice)
{
    const auto& table = processor.tableAffichee();
    if (indice < 0 || table.cases <= 0 || table.cases > compost_plugin::casesMax || getWidth() <= 0)
        return {};
    const auto g = geometrie (table);
    for (int k = 0; k < table.cases; ++k)
        if (compost_plugin::caseDuCycle (table, k) == indice)
        {
            // Etape CB : une case sortie de la vue (zoom) n'a pas de zone : le panneau se pose au debut des mesures.
            const auto b = boite (k, g).withHeight (hauteurChiffrages);
            const auto vue = b.getIntersection (b.withLeft (g.xCasesFixe).withRight (g.zone.getRight()));
            return (vue.isEmpty() ? b.withX (g.xCasesFixe).withWidth (juce::jmin (b.getWidth(), g.zone.getRight() - g.xCasesFixe)) : vue)
                .getSmallestIntegerContainer();
        }
    return {};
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
    if (estSolo (role))
        basculerSolo (role); // etape BA2 (relecture) : retirer la voix en solo rend la parole aux autres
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
        // Etape Z : Annuler, quand il y a une note a annuler.
        const bool montrer = mode == 0 && processor.peutAnnulerNote();
        if (montrer != annuler.isVisible())
            annuler.setVisible (montrer);
        // Etape EA : au-dessus du bloc de gauche, le zoom ; au-dessus de celui de droite, Reglages (etape EB).
        constexpr int y0 = 5, h0 = 22;
        zoomMoins.setBounds (margeBloc, y0, 24, h0);
        zoomPlus.setBounds (margeBloc + 26, y0, 24, h0);
        zoomAjuster.setBounds (margeBloc + 52, y0, 52, h0);
        const bool zoome = processor.zoomH.load() > 1.0001f;
        zoomMoins.setEnabled (zoome);
        zoomAjuster.setEnabled (zoome);
        zoomPlus.setEnabled (processor.zoomH.load() < PluginProcessor::zoomMax - 1.0e-3f);
        // Etape BE : le bouton des retouches. Etape EB : Annuler et lui sont poses au pied de la page (EditeurPlacement.cpp).
        const bool annulable = processor.peutAnnulerRetouche();
        const bool retouchees = ! processor.retouchesCourantes().vide();
        const bool voir = mode == 0 && (annulable || retouchees);
        if (voir != retouche.isVisible())
            retouche.setVisible (voir);
        const auto texte = annulable ? utf8 ("Annuler la retouche. Revient à la pièce d'avant le dernier clip relu (lignes, accords, notes imposées).")
                                     : utf8 ("Rendre les lignes. Les rôles retouchés dans Live rejouent les lignes que Compost compose.");
        if (retouche.getTooltip() != texte)
            retouche.setTooltip (texte);
        retouche.setButtonText (annulable ? utf8 ("Annuler la retouche") : utf8 ("Rendre les lignes")); // deux gestes differents, deux noms
    }
    const int affiche = processor.roleAfficheVu(); // etape AB2 : sur un pupitre, la portee ouverte deplace les autres
    int muetsMasque = 0;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (processor.muet (r))
            muetsMasque |= 1 << r;
    if (mode != 0)
        seule = -1; // etape BA2 : la voix seule est une vue du chef (un pupitre a deja sa portee ouverte)
    if (seule >= 0 && (posees & (1 << seule)) == 0)
        seule = -1;
    if (posees == porteesVues && mode == modeVu && affiche == afficheVu && getLocalBounds() == boundsVus && table.numero == numeroPlace && lignesPretes
        && table.numero == numeroVu && valeur (processor, "communes") + 2 * valeur (processor, "communes_basse") == communesVues
        && seule == seuleVue && muetsMasque == muetsVus && processor.zoomH.load() == zoomHVu
        && defilH == defilHVu)
        return;
    seuleVue = seule;
    muetsVus = muetsMasque;
    porteesVues = posees;
    modeVu = mode;
    afficheVu = affiche;
    boundsVus = getLocalBounds();
    numeroPlace = table.numero;
    const bool estChef = mode == 0;
    const bool vide = table.cases <= 0 || table.cases > compost_plugin::casesMax;
    const auto g = vide ? Geometrie {} : geometrie (table);
    zoomHVu = processor.zoomH.load();
    defilHVu = defilH; // borne par la geometrie
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        const auto* rangee = g.rangeeDe (r);
        auto& son = muets[static_cast<size_t> (r)];
        auto& x = retraits[static_cast<size_t> (r)];
        auto& solo = solos[static_cast<size_t> (r)];
        son.setVisible (rangee != nullptr);
        solo.setVisible (rangee != nullptr && g.n > 1);
        x.setVisible (rangee != nullptr && estChef && g.n > 1 && r == affiche); // etape EA : sur la rangee choisie seulement
        if (placerClip)
            placerClip (r, rangee != nullptr);
        if (placerVoix)
        {
            const bool deux = rangee != nullptr && ! rangee->repliee && rangee->zone.getHeight() >= hauteurDeuxLignes;
            placerVoix (r, deux                                     ? rangee->zone.withWidth (static_cast<float> (getWidth())).toNearestInt()
                           : vide && ! estChef && r == affiche ? ligneSansTable()
                                                               : juce::Rectangle<int>());
        }
        if (rangee == nullptr)
            continue;
        // Etape EA : sous le nom de la voix, M, S, le cadenas (a l'editeur) puis la croix. Une rangee basse ou repliee n'a
        // pas de seconde ligne : les boutons passent dans le bloc de droite, vide.
        const bool deux = ! rangee->repliee && rangee->zone.getHeight() >= hauteurDeuxLignes;
        const int cy = juce::roundToInt (rangee->zone.getCentreY());
        const int yB = deux ? cy + 3 : cy - 10, xB = deux ? margeBloc : xDroite();
        son.setBounds (xB, yB, 20, 20);
        solo.setBounds (xB + 24, yB, 20, 20);
        x.setBounds (xB + 72, yB, 20, 20);
        solo.setToggleState (estSolo (r), juce::dontSendNotification);
    }
    const bool manque = estChef && ! vide && posees != toutesLesPortees;
    ajout.setVisible (manque);
    if (manque)
        ajout.setBounds (juce::roundToInt (g.zone.getX()) + 2,
                         g.n > 0 ? juce::roundToInt (g.rangees[static_cast<size_t> (g.n - 1)].zone.getBottom()) + 4 : juce::roundToInt (g.chiffrages.getBottom()) + 4,
                         150, 22);
}

juce::Rectangle<int> Cycle::ligneSansTable() const
{
    return { 0, juce::roundToInt (hauteurChiffrages), getWidth(), 54 };
}

juce::String Cycle::aideDeCase (int k)
{
    const auto& table = processor.tableAffichee();
    if (k < 0 || k >= table.cases || k >= compost_plugin::casesMax)
        return utf8 ("La partition : une portée par voix, ce que chacune joue sur le cycle (figures de notes). À gauche "
                     "le nom de chaque voix, à droite son preset et son motif (à tirer) ; clic sur son nom : tous ses "
                     "réglages. Sa spore, à droite, se tire vers Live : son clip. Sur un chef, double-clic sur le nom : elle seule, en grand. Le rôle joué se choisit en haut "
                     "(« Joue »). Clic sur une case : l'entendre et choisir son "
                     "accord ; clic sur une note : l'entendre seule.");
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
            if (e.position.x >= g.xCasesFixe - 2.0f && e.position.x <= g.zone.getRight() && boite (i, g).contains (e.position)) // etape CB : sous les cles, aucune
                k = i;
        for (int i = 0; i < g.n; ++i)
            if (g.rangees[static_cast<size_t> (i)].zone.contains (e.position) && g.portees.contains (e.position))
                role = g.rangees[static_cast<size_t> (i)].role;
        surNom = role >= 0 && e.position.x < g.zone.getX() + largeurDuNom;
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
            setTooltip (utf8 ("Portée ") + utf8 (nomDePortee (role)) + utf8 (" repliée : clic pour l'ouvrir, avec ses réglages "
                                                                             "(ce qu'on y change va au chef). Le rôle joué ne change pas."));
        else if (surNom)
            setTooltip (utf8 ("Portée ") + utf8 (nomDePortee (role)) + utf8 (" : clic, la choisir et montrer ses réglages. ")
                        + (chef() ? utf8 ("Double-clic : elle seule, en grand (de nouveau : toutes). ") : juce::String()) + utf8 ("Le rôle "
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
    if (rangee == nullptr || ! rangee->zone.contains (e.position) || ! g.portees.contains (e.position) || e.position.x < g.xCasesFixe)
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
    if (! g.portees.contains (e.position) || ! chef())
        return;
    if (e.position.x < g.xPortees) // etape DG : le nom d'une voix : elle seule, en grand ; de nouveau : toutes
    {
        // Pas entre les reglages de sa ligne ; et le premier clic sur une voix repliee vient deja de l'ouvrir.
        const int role = roleSous (e.position);
        if (e.position.x < g.zone.getX() + largeurDuNom && role >= 0 && role != vientDOuvrir)
            montrerSeule (role);
        vientDOuvrir = -1;
        return;
    }
    if (e.position.x < g.xCasesFixe)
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
        if (e.position.x >= g.xCasesFixe - 2.0f && boite (i, g).contains (e.position)) // etape CB : rien sous les cles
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
    // Sur une portee ou son nom : la voix est choisie, ses autres reglages dans le bandeau (etape DG), chef comme pupitre
    // (etape AB2, question 1 du 05/12, reponse a). Le role JOUE ne change jamais ici : seul le menu "joue" de l'en-tete le
    // change. Sur un pupitre, la portee choisie s'ouvre et les autres se replient (question 2). Repliee : rien d'autre.
    if (isEnabled())
        processor.afficherRole (rangee->role);
    // Voix seule (double-clic sur un nom) : un clic sur une voix repliee y passe.
    if (e.getNumberOfClicks() <= 1)
        vientDOuvrir = -1;
    if (chef() && isEnabled() && rangee->repliee)
    {
        vientDOuvrir = rangee->role;
        montrerSeule (rangee->role);
        return;
    }
    if (rangee->repliee)
    {
        actualiser();
        repaint();
        return;
    }
    if (e.position.x < g.xCasesFixe)
        return;
    // Sur une tete de note : on entend cette note seule (rien d'autre).
    if (! rythmique (rangee->role))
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
    // Portee de batterie en notation standard (etape BA4) : chaque instrument a sa place (EditeurCommun.h,
    // pasDePercussion), les mains hampes en haut, les pieds hampes en bas ; une tete par frappe a sa date : en croix
    // pour les cymbales et le charley (un rond pour le charley ouvert), pleine pour les peaux ; une note fantome plus
    // petite et grise.
    // Etape CF : les FX se dessinent sur la meme portee rythmique, chaque effet a la place d'un instrument
    // (percussionDuFx) ; leurs compteurs a part.
    const bool fx = rangee.role == compost_plugin::partieFx;
    int& dessinees = fx ? fxDessinees : batterieDessinee;
    int& chevauchements = fx ? chevauchementsFx : chevauchementsBatterie;
    dessinees = 0;
    chevauchements = 0;
    const float ecart = rangee.ecart;
    if ((! fx && (table.alerteBatterie[0] != 0 || table.nbBatterie <= 0)) || (fx && table.nbFx <= 0))
    {
        const bool papier = processor.partitionPapier.load();
        g.setColour ((papier ? encre (true).texte.withAlpha (0.7f) : c::dim).withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (13.0f));
        const auto texte = fx ? utf8 ("Aucun FX dans cette partie : rien ne change avant ou après elle (ou le jeu Discret).")
                              : table.alerteBatterie[0] != 0 ? utf8 (table.alerteBatterie) : utf8 ("La batterie n'a aucune frappe dans ce cycle.");
        g.drawFittedText (texte, juce::Rectangle<float> (geo.xCases, rangee.zone.getY(), geo.zone.getRight() - geo.xCases, rangee.zone.getHeight()).toNearestInt(),
                          juce::Justification::centred, 2);
        return;
    }
    const auto ink = encre (processor.partitionPapier.load()); // etape BA2 : fond Noir ou Papier
    const auto matiere = ink.trait.withMultipliedAlpha (alpha);
    // Etape BA4 (notation standard, comme la maquette) : y d'un pas (0 = ligne du bas, 8 = ligne du haut).
    const float yHautLigne = rangee.yDoCentral;
    const auto yDuPas = [&] (int pas) { return yHautLigne + static_cast<float> (8 - pas) * ecart * 0.5f; };
    g.setColour (matiere);
    for (int l = 0; l < 5; ++l)
        g.fillRect (juce::Rectangle<float> (geo.xCasesFixe - 6.0f, yHautLigne + static_cast<float> (l) * ecart - 0.5f, geo.zone.getRight() - geo.xCasesFixe + 6.0f, 1.0f));
    // La cle de batterie (deux barres epaisses) au debut de la portee, sur les deux interlignes du milieu.
    g.setColour (ink.faible.withMultipliedAlpha (alpha));
    g.fillRect (juce::Rectangle<float> (geo.xCasesFixe - 16.0f, yHautLigne + ecart, 3.0f, 2.0f * ecart));
    g.fillRect (juce::Rectangle<float> (geo.xCasesFixe - 11.0f, yHautLigne + ecart, 3.0f, 2.0f * ecart));
    // Etape AL (regle batterie-mesures) : le patron choisi est d'une autre mesure que celle de l'hote ; celui qui joue a sa
    // place, en petit, au-dessus de la portee a droite.
    if (! fx && table.infoBatterie[0] != 0)
    {
        g.setColour (ink.faible.withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (12.0f));
        // Etape BA4 : sous le nom de la voix (la rangee porte en haut les cymbales et les ligatures).
        g.drawFittedText (utf8 (table.infoBatterie), juce::Rectangle<float> (rangee.zone.getX() + 28.0f, rangee.zone.getCentreY() + 12.0f,
                                                                              largeurNoms - 40.0f, rangee.zone.getBottom() - rangee.zone.getCentreY() - 14.0f).toNearestInt(),
                          juce::Justification::topLeft, 2, 0.85f);
    }
    // Barres de mesure : a chaque fin de mesure du cycle. Etape CB : les mesures defilent sous la cle (zoom).
    g.reduceClipRegion (rangee.zone.withLeft (geo.xCasesFixe - 1.0f).toNearestInt());
    const int parMesure = juce::jmax (1, table.accordsParMesure);
    g.setColour (matiere);
    for (int k = 0; k < table.cases; ++k)
        if ((k + 1) % parMesure == 0 || k + 1 == table.cases)
        {
            const float x = geo.xCases + geo.largeurCase * static_cast<float> (k + 1) - (k + 1 == table.cases ? 1.0f : 0.0f);
            g.fillRect (juce::Rectangle<float> (x - 0.5f, yHautLigne, 1.0f, 4.0f * ecart));
        }

    // Les frappes, groupees par date et par voix (mains en haut, pieds en bas).
    const auto& toutes = lignes[static_cast<size_t> (fx ? compost_plugin::partieFx : compost_plugin::partieBatterie)].notes;
    const double noiresCase = compost_plugin::noiresParCase (table, processor.vuMesureNoires.load());
    struct Frappe { float debut; int pas; int note; bool fantome; int k; };
    struct Accord { float x; bool pied; int temps; int pasMin, pasMax; std::vector<Frappe> f; };
    std::vector<Accord> accords;
    for (const auto& joue : toutes)
    {
        auto note = joue;
        if (fx)
            note.hauteur = percussionDuFx (note.hauteur);
        const int pas = pasDePercussion (note.hauteur);
        if (pas == pasInconnu)
            continue;
        const bool pied = auPied (note.hauteur);
        const Frappe f { note.debut, pas, note.hauteur, note.force < compost::forceAttaque - 20,
                         juce::jlimit (0, table.cases - 1, static_cast<int> (note.debut)) };
        auto it = std::find_if (accords.begin(), accords.end(), [&] (const Accord& a)
                                { return a.pied == pied && std::abs (a.f.front().debut - note.debut) < 1.0e-4f; });
        if (it == accords.end())
        {
            accords.push_back ({ 0.0f, pied, static_cast<int> (std::floor (note.debut * noiresCase + 1.0e-3)), pas, pas, { f } });
        }
        else
        {
            it->f.push_back (f);
            it->pasMin = juce::jmin (it->pasMin, pas);
            it->pasMax = juce::jmax (it->pasMax, pas);
        }
    }
    std::sort (accords.begin(), accords.end(), [] (const Accord& a, const Accord& b)
               { return a.f.front().debut != b.f.front().debut ? a.f.front().debut < b.f.front().debut : a.pied < b.pied; });

    // La taille des tetes suit la place : jamais plus large que l'ecart entre deux frappes voisines d'une meme voix
    // (des doubles croches serrees ne se touchent pas), ni que l'interligne.
    float pasMin = 1.0e9f;
    for (bool pied : { false, true })
    {
        float avant = -1.0e9f;
        for (const auto& a : accords)
            if (a.pied == pied)
            {
                const float x = geo.xCases + a.f.front().debut * geo.largeurCase;
                if (avant > -1.0e8f && x - avant > 0.5f)
                    pasMin = juce::jmin (pasMin, x - avant);
                avant = x;
            }
    }
    const float r = juce::jlimit (2.2f, 0.55f * ecart, juce::jmin (0.55f * ecart, pasMin * 0.4f));
    const float longueurHampe = 2.0f * ecart; // etape CB (R9) : 2,5 avant
    for (auto& a : accords)
        a.x = geo.xCases + a.f.front().debut * geo.largeurCase + r + 3.0f;

    // Hampes et ligatures : mains en haut (hampe a droite des tetes), pieds en bas (a gauche) ; les frappes d'une voix
    // dans un meme temps se lient par une ligature au bout des hampes.
    g.setColour (clair.withMultipliedAlpha (alpha));
    const auto bout = [&] (const Accord& a)
    {
        // Pieds : jusqu'a un interligne et demi sous la ligne du bas ; mains : deux interlignes au-dessus de la tete la
        // plus haute (ou de la ligne du haut) : la place reservee par la geometrie (etape CB : 3 au-dessus, 1,5 dessous).
        // Etape CB (R9) : 1,5 interligne sous la ligne du bas (2 avant), 3 au-dessus du haut au plus (3,5 avant).
        return a.pied ? juce::jmax (yDuPas (-3), yDuPas (a.pasMin) + 0.5f * ecart) : yDuPas (juce::jmax (a.pasMax, 8)) - longueurHampe;
    };
    // Le bout commun d'un groupe (un temps, une voix) : le plus haut (mains) ou le plus bas (pieds).
    std::vector<float> bouts (accords.size());
    for (size_t i = 0; i < accords.size(); ++i)
    {
        float b = bout (accords[i]);
        for (size_t j = 0; j < accords.size(); ++j)
            if (accords[j].pied == accords[i].pied && accords[j].temps == accords[i].temps)
                b = accords[i].pied ? juce::jmax (b, bout (accords[j])) : juce::jmin (b, bout (accords[j]));
        bouts[i] = b;
    }
    const float epaisseurLigature = juce::jmax (2.0f, 0.4f * ecart);
    for (size_t i = 0; i < accords.size(); ++i)
    {
        const auto& a = accords[i];
        const float xh = a.pied ? a.x - r + 0.6f : a.x + r - 0.6f;
        const float yTete = a.pied ? yDuPas (a.pasMax) : yDuPas (a.pasMin);
        g.fillRect (juce::Rectangle<float> (xh - 0.6f, juce::jmin (yTete, bouts[i]), 1.2f, std::abs (bouts[i] - yTete)));
        ++hampesDessinees;
        // Le suivant de la meme voix dans le meme temps : une ligature jusqu'a sa hampe.
        for (size_t j = i + 1; j < accords.size(); ++j)
            if (accords[j].pied == a.pied)
            {
                if (accords[j].temps == a.temps)
                {
                    const float xj = a.pied ? accords[j].x - r + 0.6f : accords[j].x + r - 0.6f;
                    const float yb = a.pied ? bouts[i] - epaisseurLigature : bouts[i];
                    g.fillRect (juce::Rectangle<float> (xh - 0.6f, yb, xj - xh + 1.2f, epaisseurLigature));
                    ++ligaturesDessinees;
                }
                break;
            }
    }

    // Les tetes : en croix (cymbales, charley), un rond (charley ouvert), pleines (peaux). Deux tetes a un pas l'une de
    // l'autre sur la meme hampe : la seconde passe de l'autre cote de la hampe, en alternant (mains : celle du haut a
    // droite ; pieds : celle du bas a gauche). Lignes supplementaires au besoin. Les boites des tetes servent au compte
    // des chevauchements (tests).
    std::vector<juce::Rectangle<float>> boites;
    for (const auto& a : accords)
    {
        std::vector<int> pas;
        for (const auto& f : a.f)
            pas.push_back (f.pas);
        std::sort (pas.begin(), pas.end());
        if (a.pied)
            std::reverse (pas.begin(), pas.end());
        std::vector<int> decales; // les pas passes de l'autre cote
        for (size_t i = 1; i < pas.size(); ++i)
            if (std::abs (pas[i] - pas[i - 1]) == 1 && std::find (decales.begin(), decales.end(), pas[i - 1]) == decales.end())
                decales.push_back (pas[i]);
        for (const auto& f : a.f)
        {
            float x = a.x;
            if (std::find (decales.begin(), decales.end(), f.pas) != decales.end())
                x += a.pied ? -2.0f * r + 1.2f : 2.0f * r - 1.2f;
            const float rr = f.fantome ? r * 0.7f : r;
            if (f.fantome) // la petite tete reste collee a la hampe
                x += a.pied ? -(r - rr) : (r - rr);
            const float y = yDuPas (f.pas);
            g.setColour (matiere);
            for (int l = 10; l <= f.pas; l += 2) // au-dessus de la ligne du haut
                g.fillRect (juce::Rectangle<float> (x - 1.6f * r, yDuPas (l) - 0.5f, 3.2f * r, 1.0f));
            for (int l = -2; l >= f.pas; l -= 2) // sous la ligne du bas
                g.fillRect (juce::Rectangle<float> (x - 1.6f * r, yDuPas (l) - 0.5f, 3.2f * r, 1.0f));
            g.setColour ((f.k == caseJouee && alpha > 0.9f ? c::accent : (f.fantome ? clair.withMultipliedAlpha (0.55f) : clair)).withMultipliedAlpha (alpha));
            if (f.note == 46) // charley ouvert : un rond
                g.drawEllipse (x - rr, y - rr, 2.0f * rr, 2.0f * rr, 1.5f);
            else if (teteEnCroix (f.note))
            {
                g.drawLine (x - rr, y - rr, x + rr, y + rr, 1.6f);
                g.drawLine (x - rr, y + rr, x + rr, y - rr, 1.6f);
            }
            else
                g.fillEllipse (x - rr, y - rr * 0.8f, 2.0f * rr, 1.6f * rr);
            const auto boite = juce::Rectangle<float> (x - rr, y - rr * 0.8f, 2.0f * rr, 1.6f * rr).reduced (0.4f);
            for (const auto& autre : boites)
                if (autre.intersects (boite))
                    ++chevauchements;
            boites.push_back (boite);
            ++dessinees;
        }
    }
}

void Cycle::dessinerFigures (juce::Graphics& g, const compost_plugin::Table& table, const Geometrie& geo,
                             const std::vector<compost_plugin::portee::NoteJouee>& notes, const compost_plugin::portee::Mise& mise,
                             bool cleDeFa, juce::Colour clair, float alpha, double positionCases)
{
    // Etape BA2 (PALIER-5.md 8, partition classique) : chaque attaque (les notes de meme date) prend la figure de sa
    // duree (Portee.h, valeurDe), une hampe commune (en haut si ses notes sont sous la ligne du milieu) ; les croches et
    // doubles croches qui se suivent dans un meme temps se lient par une ligature, une seule garde son crochet.
    namespace pt = compost_plugin::portee;
    if (notes.empty())
        return;
    const float s = geo.interligne;
    const double noiresCase = compost_plugin::noiresParCase (table, processor.vuMesureNoires.load());
    const int milieu = (pt::pasLigneBasse (cleDeFa) + pt::pasLigneHaute (cleDeFa)) / 2;
    struct Attaque
    {
        size_t i0 = 0, i1 = 0;
        float debut = 0.0f, duree = 0.0f;
        pt::Valeur v;
        int pasMin = 0, pasMax = 0;
        float x = 0.0f;
        bool haut = true;
    };
    std::vector<Attaque> attaques;
    for (size_t i = 0; i < notes.size();)
    {
        Attaque a;
        a.i0 = i;
        a.debut = notes[i].debut;
        a.pasMin = a.pasMax = notes[i].pas;
        while (i < notes.size() && std::abs (notes[i].debut - a.debut) < 1.0e-4f)
        {
            a.duree = juce::jmax (a.duree, notes[i].fin - notes[i].debut);
            a.pasMin = juce::jmin (a.pasMin, static_cast<int> (notes[i].pas));
            a.pasMax = juce::jmax (a.pasMax, static_cast<int> (notes[i].pas));
            ++i;
        }
        a.i1 = i;
        a.x = xNote (geo, a.debut);
        a.haut = (a.pasMin + a.pasMax) < 2 * milieu;
        attaques.push_back (a);
    }
    // La valeur ecrite : jusqu'a une noire d'une attaque a la suivante, l'ecart entre les deux (un arpege a gate court reste
    // en noires ou en croches, la grille se lit) ; au-dela, la duree qui sonne (une note longue suivie d'un silence).
    for (size_t k = 0; k < attaques.size(); ++k)
    {
        auto& a = attaques[k];
        if (k + 1 < attaques.size())
            if (const float ecart = attaques[k + 1].debut - a.debut; ecart > 1.0e-4f && ecart * noiresCase <= 1.0 + 1.0e-3)
                a.duree = ecart;
        a.v = pt::valeurDe (static_cast<float> (a.duree * noiresCase));
    }
    // Les tetes (la note qui sonne en orange).
    for (const auto& a : attaques)
        for (size_t i = a.i0; i < a.i1; ++i)
        {
            const auto& n = notes[i];
            const bool sonne = positionCases >= 0.0 && positionCases >= n.debut - 1.0e-4 && positionCases < n.fin && alpha > 0.9f;
            pt::dessinerTete (g, a.x, mise, n, cleDeFa, (sonne ? c::accent : clair).withMultipliedAlpha (alpha), a.v);
            if (a.v.pointee)
                ++pointsDessines;
        }
    const auto couleur = clair.withMultipliedAlpha (alpha);
    g.setColour (couleur);
    // Les hampes et ligatures restent dans la rangee (la decoupe de la portee) : une hampe trop longue se raccourcit.
    const auto rangeeVisible = g.getClipBounds().toFloat();
    const auto borner = [&] (float y) { return juce::jlimit (rangeeVisible.getY() + 2.0f, rangeeVisible.getBottom() - 2.0f, y); };
    const float longueur = 3.5f * s, epaisseurHampe = juce::jmax (1.0f, 0.12f * s), epaisseurLigature = juce::jmax (2.0f, 0.5f * s);
    const auto temps = [&] (float debut) { return static_cast<int> (std::floor (debut * noiresCase + 1.0e-3)); };
    for (size_t k = 0; k < attaques.size();)
    {
        // Le groupe : des croches ou doubles qui se suivent sans trou dans le meme temps.
        size_t fin = k + 1;
        if (pt::crochets (attaques[k].v.figure) > 0)
            while (fin < attaques.size() && pt::crochets (attaques[fin].v.figure) > 0 && temps (attaques[fin].debut) == temps (attaques[k].debut)
                   && attaques[fin].debut <= attaques[fin - 1].debut + attaques[fin - 1].duree + 1.0e-3f)
                ++fin;
        if (! pt::aHampe (attaques[k].v.figure))
        {
            k = fin;
            continue;
        }
        if (fin - k == 1)
        {
            const auto& a = attaques[k];
            const float xh = pt::xHampe (a.x, false, a.haut, s);
            const float yLoin = mise.y (a.haut ? a.pasMin : a.pasMax, false);
            const float yPres = mise.y (a.haut ? a.pasMax : a.pasMin, false);
            const float yBout = borner (a.haut ? yPres - longueur : yPres + longueur);
            g.fillRect (juce::Rectangle<float> (xh - epaisseurHampe * 0.5f, juce::jmin (yLoin, yBout), epaisseurHampe, std::abs (yBout - yLoin)));
            ++hampesDessinees;
            if (const int c = pt::crochets (a.v.figure); c > 0)
                pt::dessinerCrochet (g, xh, yBout, a.haut, c == 2, s, couleur);
            k = fin;
            continue;
        }
        // Une ligature droite, a la hauteur de la note la plus extreme du groupe.
        int somme = 0;
        for (size_t j = k; j < fin; ++j)
            somme += attaques[j].pasMin + attaques[j].pasMax;
        const bool haut = somme < 2 * milieu * static_cast<int> (fin - k);
        float yLigature = haut ? 1.0e9f : -1.0e9f;
        for (size_t j = k; j < fin; ++j)
        {
            const float yPres = mise.y (haut ? attaques[j].pasMax : attaques[j].pasMin, false);
            yLigature = haut ? juce::jmin (yLigature, yPres - longueur) : juce::jmax (yLigature, yPres + longueur);
        }
        yLigature = haut ? juce::jmax (yLigature, rangeeVisible.getY() + 2.0f) : juce::jmin (yLigature, rangeeVisible.getBottom() - 2.0f - epaisseurLigature);
        std::vector<float> xs;
        for (size_t j = k; j < fin; ++j)
        {
            const auto& a = attaques[j];
            const float xh = pt::xHampe (a.x, false, haut, s);
            xs.push_back (xh);
            const float yLoin = mise.y (haut ? a.pasMin : a.pasMax, false);
            g.fillRect (juce::Rectangle<float> (xh - epaisseurHampe * 0.5f, juce::jmin (yLoin, yLigature), epaisseurHampe, std::abs (yLigature - yLoin)));
            ++hampesDessinees;
        }
        const float y0 = haut ? yLigature : yLigature - epaisseurLigature;
        g.fillRect (juce::Rectangle<float> (xs.front() - epaisseurHampe * 0.5f, y0, xs.back() - xs.front() + epaisseurHampe, epaisseurLigature));
        ++ligaturesDessinees;
        // Les doubles croches : une seconde ligature entre deux doubles voisines, un bout de ligature pour une double seule.
        const float decalage = (haut ? 1.0f : -1.0f) * 0.75f * s;
        for (size_t j = k; j < fin; ++j)
        {
            if (pt::crochets (attaques[j].v.figure) < 2)
                continue;
            const size_t i = j - k;
            const bool suivante = j + 1 < fin && pt::crochets (attaques[j + 1].v.figure) == 2;
            const bool precedente = j > k && pt::crochets (attaques[j - 1].v.figure) == 2;
            float xa = xs[i], xb = xs[i];
            if (suivante)
                xb = xs[i + 1];
            else if (! precedente)
            {
                if (j + 1 < fin)
                    xb = xs[i] + juce::jmin (1.2f * s, (xs[i + 1] - xs[i]) * 0.5f);
                else
                    xa = xs[i] - juce::jmin (1.2f * s, (xs[i] - xs[i - 1]) * 0.5f);
            }
            if (xb > xa)
                g.fillRect (juce::Rectangle<float> (xa - epaisseurHampe * 0.5f, y0 + decalage, xb - xa + epaisseurHampe, epaisseurLigature));
        }
        k = fin;
    }
}

void Cycle::dessinerRole (juce::Graphics& g, const compost_plugin::Table& table, const Geometrie& geo, const Rangee& rangee, juce::Colour clair,
                          float alpha, double positionCases)
{
    namespace pt = compost_plugin::portee;
    const auto& l = lignes[static_cast<size_t> (rangee.role)];
    const auto mise = pt::miseSeule (geo.interligne, rangee.yDoCentral);
    const int quintes = table.orthographiee ? table.quintes : 0;
    const bool papier = processor.partitionPapier.load();
    const auto ink = encre (papier);
    const auto matiere = ink.trait.withMultipliedAlpha (alpha);
    pt::dessinerPorteeSeule (g, geo.xPortees, geo.zone.getRight(), mise, rangee.cleDeFa, matiere);
    {
        // Etape BA2 : cle, armure du mode, puis le chiffre de mesure (temps de la mesure de l'hote sur 4 ; SUPPOSE).
        const float x = pt::dessinerCleSeule (g, geo.xPortees, mise, rangee.cleDeFa, quintes, ink.faible.withMultipliedAlpha (alpha));
        // La signature de l'hote (6/8, 7/8 compris) ; sans hote : 4/4.
        const int sig = processor.vuSignature.load();
        const int num = sig >> 8, den = sig & 0xff;
        pt::dessinerMesure (g, juce::jmax (x, geo.xCasesFixe - pt::largeurMesure (geo.interligne)), mise, rangee.cleDeFa,
                            num >= 1 && den >= 1 ? num : 4, num >= 1 && den >= 1 ? den : 4, ink.faible.withMultipliedAlpha (alpha));
    }
    // Etape CB (zoom) : les mesures defilent sous la cle, l'armure et le chiffre de mesure (qui restent).
    g.reduceClipRegion (rangee.zone.withLeft (geo.xCasesFixe - 1.0f).toNearestInt());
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
        g.setColour (ink.faible.withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (13.0f));
        g.drawText (texte, juce::Rectangle<float> (geo.xCases, rangee.zone.getCentreY() - 8.0f, geo.zone.getRight() - geo.xCases, 16.0f), // dans la rangee (BA2)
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
    dessinerFigures (g, table, geo, l.notes, mise, rangee.cleDeFa, clair, alpha, positionCases);
    for (const auto& n : l.notes)
    {
        const float x = xNote (geo, n.debut);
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
        g.setColour (c::valeur.withMultipliedAlpha (alpha));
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
            pt::dessinerNoteJouee (g, x, x, mise, fantome, rangee.cleDeFa, c::valeur);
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
    if (! critiqueVisible() || position.x < g.xCasesFixe || ! g.portees.contains (position)) // etape CB : hors de la vue, rien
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

double Cycle::positionEnCases() const
{
    const auto& table = processor.tableAffichee();
    if (! processor.vuLecture.load() || processor.vuCase.load() < 0 || table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return -1.0;
    const double noiresCase = compost_plugin::noiresParCase (table, processor.vuMesureNoires.load());
    const double cycle = noiresCase * table.cases;
    if (cycle <= 1.0e-6)
        return -1.0;
    double dans = std::fmod (processor.vuPpq.load(), cycle);
    if (dans < 0.0)
        dans += cycle;
    return dans / noiresCase;
}

float Cycle::eclat (int role)
{
    const auto& table = processor.tableAffichee();
    const double position = positionEnCases();
    if (position < 0.0 || processor.muet (role) || (processor.porteesAffichees() & (1 << role)) == 0)
        return 0.0f;
    const double noires = compost_plugin::noiresParCase (table, processor.vuMesureNoires.load()); // d'une case
    float fort = 0.0f;
    for (const auto& n : ligne (role, table).notes)
    {
        const double depuis = (position - static_cast<double> (n.debut)) * noires;
        const double duree = juce::jmax (0.25, static_cast<double> (n.fin - n.debut) * noires);
        if (depuis < 0.0 || depuis > duree + 0.5)
            continue;
        fort = juce::jmax (fort, static_cast<float> (depuis <= duree ? 1.0 - 0.4 * depuis / duree : 0.6 * (1.0 - (depuis - duree) / 0.5)));
    }
    return fort;
}

std::array<double, 6> Cycle::etatDePortee() const
{
    const int vu = processor.roleAfficheVu();
    return { static_cast<double> (processor.tableAffichee().numero), positionEnCases(), static_cast<double> (vu + (processor.muet (vu) ? 100 : 0) + (processor.partitionPapier.load() ? 200 : 0)),
             static_cast<double> (processor.zoomH.load()), static_cast<double> (defilH), static_cast<double> (processor.porteesAffichees()) };
}

void Cycle::dessinerPortee (juce::Graphics& g, juce::Rectangle<int> zone)
{
    const auto& table = processor.tableAffichee();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return;
    const auto geo = geometrie (table, true); // relecture : la taille d'une portee parmi huit, elle tient toujours dans la zone
    const int vu = processor.roleAfficheVu();
    const auto* rangee = geo.rangeeDe (vu);
    if (rangee == nullptr || rangee->repliee || (processor.porteesAffichees() & (1 << vu)) == 0)
        return;
    const bool papier = processor.partitionPapier.load();
    if (papier) // relecture : l'encre du papier ne se lit que sur lui
    {
        g.setColour (encre (true).fond);
        g.fillRoundedRectangle (zone.toFloat().withLeft (geo.xPortees - 4.0f).withRight (geo.zone.getRight() + 2.0f), m::corner);
    }
    g.addTransform (juce::AffineTransform::translation (0.0f, static_cast<float> (juce::roundToInt (static_cast<float> (zone.getCentreY()) - rangee->zone.getCentreY()))));
    g.reduceClipRegion (rangee->zone.withLeft (geo.xPortees).withRight (geo.zone.getRight() + 1.0f).toNearestInt());
    const float alpha = processor.muet (vu) ? 0.35f : 1.0f;
    if (rythmique (vu))
        dessinerBatterie (g, table, geo, *rangee, processor.vuCase.load(), couleurVoix (vu, papier), alpha);
    else
        dessinerRole (g, table, geo, *rangee, couleurVoix (vu, papier), alpha, positionEnCases());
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
    hampesDessinees = ligaturesDessinees = pointsDessines = 0;
    actualiser(); // ne fait rien si rien n'a bouge (une nouvelle table peut deplacer les portees, donc leurs boutons)
    // Etape BA2 (PALIER-5.md 8) : fond Noir (defaut) ou Papier (Preferences) ; l'encre suit.
    const bool papier = processor.partitionPapier.load();
    const auto ink = encre (papier);
    const auto nommer = [&] (int r, float yNom, juce::Colour couleur, bool petit, float alpha)
    {
        // Etape EA : la graine de la voix (elle s'eclaire avec ses notes), puis son nom.
        const auto rang = static_cast<size_t> (std::find (std::begin (ordre), std::end (ordre), r) - std::begin (ordre));
        g.setOpacity (alpha * (0.6f + 0.4f * eclat (r)));
        g.drawImage (teintes->graine[juce::jmin (rang, teintes->graine.size() - 1)], juce::Rectangle<float> (static_cast<float> (margeBloc), yNom - 7.5f, 19.0f, 15.0f),
                     juce::RectanglePlacement::centred);
        g.setColour (couleur);
        g.setFont (droz::ui::body (petit ? 14.0f : 15.0f));
        g.drawFittedText (utf8 (nomDePortee (r)), juce::Rectangle<float> (static_cast<float> (margeBloc) + 23.0f, yNom - 11.0f, largeurNoms - 33.0f, 22.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.75f);
    };

    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (estChef ? utf8 ("Le chef compose...") : utf8 ("Aucun chef dans ce processus : le pupitre se tait."),
                    area.reduced (static_cast<float> (m::gap)).withTrimmedLeft (estChef ? 0.0f : largeurNoms), juce::Justification::centred);
        if (! estChef) // etape DG : un pupitre sans chef garde les reglages de sa voix
        {
            nommer (vu, static_cast<float> (ligneSansTable().getCentreY()) - 12.0f, couleurVoix (vu), false, 1.0f);
        }
        return;
    }

    // Etape EA : la rangee de la voix choisie, une bande sur toute la largeur ; les portees sont posees dessus. En Papier, elles
    // et leurs chiffrages ont leur propre fond.
    if (const auto avant = geometrie (table); const auto* choisie = avant.rangeeDe (vu))
        if (! choisie->repliee)
        {
            g.setColour (c::panel);
            g.fillRoundedRectangle (choisie->zone.withWidth (static_cast<float> (getWidth())), 6.0f);
        }
    if (papier)
    {
        const auto fond = geometrie (table);
        g.setColour (ink.fond);
        g.fillRoundedRectangle (juce::Rectangle<float> (fond.xPortees - 4.0f, fond.chiffrages.getY(), fond.zone.getRight() - fond.xPortees + 6.0f,
                                                        fond.zone.getBottom() - fond.chiffrages.getY()), m::corner);
    }

    // Cases imposees : celles du chef (sur un pupitre, on ne les connait pas : rien n'est marque).
    const auto saisies = processor.casesSaisies();
    const int accords = accordsDuCycle (table);
    const auto geo = geometrie (table);

    const double position = positionEnCases();

    // Les cases : une colonne sur toutes les portees, le chiffrage en haut, la jouee en orange.
    // Etape CB (zoom) : les cases defilent sous les cles ; coupees a gauche du debut des mesures.
    const auto parCase = processor.parCasesCourantes();
    juce::Graphics::ScopedSaveState gardeCases (g);
    g.reduceClipRegion (juce::Rectangle<float> (geo.xCasesFixe - 2.0f, 0.0f, geo.zone.getRight() + 2.0f - geo.xCasesFixe + 2.0f,
                                                sansPortees ? hauteurChiffrages : juce::jmin (static_cast<float> (getHeight()), geo.portees.getBottom() + 2.0f)).toNearestInt());
    for (int k = 0; k < table.cases; ++k)
    {
        if (compost_plugin::suiteDe (table, k) > 0)
            continue; // etape Y : la suite d'un accord, dessinee avec lui
        const auto b = boite (k, geo);
        const int indice = compost_plugin::caseDuCycle (table, k);
        juce::ignoreUnused (accords);
        const bool jouee = caseJouee >= k && caseJouee < k + compost_plugin::longueurDe (table, k);
        const bool imposee = estChef && saisies[static_cast<size_t> (indice)][0] != 0;

        if (papier)
        {
            g.setColour (ink.fond);
            g.fillRoundedRectangle (b, m::corner);
        }
        if (indice == visee && estChef) // un accord glisse au-dessus : c'est ici qu'il se posera
        {
            g.setColour (ink.texte);
            g.drawRoundedRectangle (b.reduced (1.0f), m::corner, m::stroke);
        }
        else if (jouee)
        {
            g.setColour (c::accent);
            g.drawRoundedRectangle (b.reduced (1.0f), m::corner, m::stroke);
        }
        else if (indice == ouverte && estChef)
        {
            g.setColour (ink.texte);
            g.drawRoundedRectangle (b.reduced (0.5f), m::corner, 1.0f);
        }
        else if (k == survolee && estChef)
        {
            g.setColour (ink.faible);
            g.drawRoundedRectangle (b.reduced (0.5f), m::corner, 1.0f);
        }

        auto titre = b.withHeight (hauteurChiffrages);
        g.setColour (jouee ? c::accent : ink.texte);
        g.setFont (droz::ui::body (21.0f).boldened()); // etape CB (R6 de Fx) : 17 avant, plus gros et gras
        g.drawFittedText (affiche (table, k), titre.toNearestInt().reduced (12, 0).withTrimmedTop (4), juce::Justification::centred, 1, 0.8f);
        if (imposee) // accord garde : un carre plein ("c'est regle ici")
        {
            g.setColour (c::valeur);
            g.fillRect (juce::Rectangle<float> (titre.getX() + 6.0f, titre.getCentreY() - 1.0f, 6.0f, 6.0f));
        }
        // Etape Y (PALIER-4.md 4.6) : une case qui a sa propre duree ou son propre motif porte une marque discrete, un
        // coin creux en haut a droite (sur un chef : un pupitre ne connait pas les cases du chef).
        if (estChef && parCase.differe (indice))
        {
            const float x = titre.getRight() - 12.0f, y = titre.getY() + 5.0f;
            juce::Path coin;
            coin.addTriangle (x, y, x + 7.0f, y, x + 7.0f, y + 7.0f);
            g.setColour (ink.faible);
            g.strokePath (coin, juce::PathStrokeType (1.2f));
        }
    }

    g.restoreState(); // fin des cases ; gardeCases restaurera l'etat pose juste dessous
    g.saveState();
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
        // Etape BA2 : les notes dans la couleur de leur voix (la meme partout) ; l'orange reste a la note qui sonne.
        const auto clair = couleurVoix (rangee.role, papier);

        if (choisie) // le role de la piste : "c'est regle ici"
        {
            g.setColour (couleurVoix (rangee.role));
            const float h = juce::jmin (24.0f, rangee.zone.getHeight() - 4.0f);
            g.fillRect (juce::Rectangle<float> (rangee.zone.getX(), rangee.zone.getCentreY() - h * 0.5f, 3.0f, h));
        }
        nommer (rangee.role, yDuNom (rangee), rangee.role == roleSurvole ? c::text : couleurVoix (rangee.role), rangee.repliee, muette ? 0.6f : 1.0f);
        if (rangee.repliee)
        {
            // Etape AB2 : une portee repliee : son nom et un filet de sa couleur, un clic l'ouvre.
            g.setColour (couleurVoix (rangee.role, papier).withMultipliedAlpha ((rangee.role == roleSurvole ? 0.9f : 0.5f) * (muette ? 0.6f : 1.0f)));
            g.fillRect (juce::Rectangle<float> (geo.xPortees, rangee.zone.getCentreY() - 0.5f, geo.zone.getRight() - geo.xPortees, 1.0f));
            ++porteesRepliees;
            continue;
        }

        if (sansPortees)
            continue;
        // Etape BA2 (PALIER-5.md 8) : les notes de chaque voix restent dans sa portee (la batterie debordait).
        juce::Graphics::ScopedSaveState garde (g);
        g.reduceClipRegion (rangee.zone.withLeft (geo.xPortees).withRight (geo.zone.getRight() + 1.0f).toNearestInt());
        if (rythmique (rangee.role)) // etape CF : les FX sur une portee rythmique
            dessinerBatterie (g, table, geo, rangee, caseJouee, clair, alpha);
        else
            dessinerRole (g, table, geo, rangee, clair, alpha, position);
        ++porteesDessinees;
    }

    // Etape Z : le dernier message des notes imposees (refus, ou ce qui vient de se faire), quelques secondes, dans la
    // rangee des chiffrages a gauche (au-dessus des noms des portees). Etape EB : dans la vue Reglages, dans la rangee des chiffrages.
    const auto dessinerMessage = [&]
    {
        if (messageNote.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() < messageJusqua)
        {
            const bool refus = messageNote.startsWith (utf8 ("Impossible"));
            const auto zone = juce::Rectangle<float> (geo.xCasesFixe, sansPortees ? hauteurChiffrages - 20.0f : juce::jmax (geo.rangees[0].zone.getY(), geo.portees.getY()) - 2.0f, geo.zone.getRight() - geo.xCasesFixe, 18.0f);
            g.setColour (c::background.withAlpha (0.92f));
            g.fillRect (zone);
            g.setColour (refus ? c::enregistre : c::text);
            g.setFont (droz::ui::body (13.0f));
            g.drawFittedText (messageNote, zone.toNearestInt().reduced (4, 0), juce::Justification::centredLeft, 1);
        }
        else if (messageNote.isNotEmpty())
            messageNote.clear();
    };
    if (sansPortees)
        return dessinerMessage();
    // Etape CB : ce qui suit (voyants, lecture, message, notes entrantes) dans les mesures visibles seulement.
    g.reduceClipRegion (geo.portees.withLeft (geo.xCasesFixe - 2.0f).withRight (geo.zone.getRight() + 2.0f).toNearestInt());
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
            g.setColour (c::valeur.withMultipliedAlpha (survole ? 1.0f : 0.85f));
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

    dessinerMessage();

    // Les notes MIDI qui entrent dans le plugin (etape R, retour 11 volet 2), le temps qu'elles sonnent : en gris, au
    // bout de la case jouee (la premiere a l'arret), sur la portee du role de la piste (la premiere a hauteurs sinon). Etape
    // AB2 : jamais sur une portee repliee (pupitre : la portee ouverte, si elle a des hauteurs ; batterie ouverte : rien).
    {
        const Rangee* cible = nullptr;
        for (int i = 0; i < geo.n; ++i)
        {
            const auto& r = geo.rangees[static_cast<size_t> (i)];
            if (rythmique (r.role) || r.repliee)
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
