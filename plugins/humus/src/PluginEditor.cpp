#include "PluginEditor.h"

#include <complex>
#include <numeric>

namespace
{
namespace m = droz::ui::metrics;
namespace couleurs = droz::ui::colours;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }

/** Gain du filtre a une frequence, pour le dessin : memes formules que le moteur, en lineaire. */
float gainDuFiltre (humus::TypeFiltre type, float frequence, float coupure, float resonance)
{
    const std::complex<float> s (0.0f, frequence / coupure);
    if (type == humus::TypeFiltre::echelle)
    {
        const float k = humus::Moteur::retourDe (resonance);
        const auto etage = 1.0f / (1.0f + s);
        const auto quatre = etage * etage * etage * etage;
        return std::abs ((1.0f + humus::rattrapageEchelle * k) * quatre / (1.0f + k * quatre));
    }
    const float amortissement = humus::Moteur::amortissementDe (resonance);
    const auto bas = humus::Moteur::entreeDe (amortissement) / (s * s + amortissement * s + 1.0f);
    if (type == humus::TypeFiltre::passeBas)
        return std::abs (bas);
    return std::abs (type == humus::TypeFiltre::passeBande ? bas * s : bas * s * s);
}
}

//==============================================================================
void EcranHumus::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    const auto r = processor.lireReglages();
    area = area.reduced (12.0f, 10.0f);
    auto zoneOnde = area.removeFromLeft (area.getWidth() * 0.28f);
    area.removeFromLeft (16.0f);

    // L'onde de chaque couche, deux periodes, telle que la Forme et le Timbre la reglent (sans epaisseur).
    // La couche B dessous, en gris ; une couche a zero ne se dessine pas.
    {
        constexpr int points = 240;
        float periode[points / 2];
        const auto dessiner = [&] (const humus::ReglagesCouche& couche, juce::Colour couleur)
        {
            if (couche.niveau <= 0.0f)
                return;
            humus::Moteur::dessinerOnde (couche.moteur, couche.forme + r.timbre - 0.5f, periode, points / 2);
            juce::Path onde;
            for (int i = 0; i <= points; ++i)
            {
                const float x = zoneOnde.getX() + zoneOnde.getWidth() * (float) i / (float) points;
                const float y = zoneOnde.getCentreY() - periode[i % (points / 2)] * zoneOnde.getHeight() * 0.3f * std::sqrt (couche.niveau);
                if (i == 0)
                    onde.startNewSubPath (x, y);
                else
                    onde.lineTo (x, y);
            }
            g.setColour (couleur);
            g.strokePath (onde, juce::PathStrokeType (m::stroke, juce::PathStrokeType::mitered));
        };
        dessiner (r.b, couleurs::dim);
        dessiner (r.a, couleurs::text);
    }

    // La courbe des filtres de 20 Hz a 20 kHz, sur 54 dB, la ou l'Eclat les place.
    const auto xDe = [&] (float frequence) { return area.getX() + area.getWidth() * std::log (frequence / 20.0f) / std::log (1000.0f); };
    const auto yDe = [&] (float gain) {
        const float db = juce::jlimit (-36.0f, 18.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return area.getBottom() - area.getHeight() * (db + 36.0f) / 54.0f;
    };
    const auto courbe = [&] (const humus::ReglagesFiltre& f, float coupure) {
        juce::Path p;
        for (int i = 0; i <= 160; ++i)
        {
            const float frequence = 20.0f * std::pow (1000.0f, (float) i / 160.0f);
            const float y = yDe (gainDuFiltre (f.type, frequence, coupure, f.resonance));
            if (i == 0)
                p.startNewSubPath (xDe (frequence), y);
            else
                p.lineTo (xDe (frequence), y);
        }
        return p;
    };
    const float eclat = std::exp2 ((r.eclat - 0.5f) * 8.0f);
    const float coupure = juce::jlimit (20.0f, 20000.0f, r.f1.coupure * eclat);
    const float ouverte = juce::jlimit (20.0f, 20000.0f, coupure * std::exp2 (7.0f * r.f1.balayage * (0.4f + 0.6f * r.energie)));
    g.setColour (couleurs::line);
    g.strokePath (courbe (r.f1, ouverte), juce::PathStrokeType (m::stroke));
    if (r.routage != humus::Routage::seul)
    {
        g.setColour (couleurs::dim);
        g.strokePath (courbe (r.f2, juce::jlimit (20.0f, 20000.0f, r.f2.coupure * eclat)), juce::PathStrokeType (m::stroke));
    }
    g.setColour (couleurs::text);
    g.strokePath (courbe (r.f1, coupure), juce::PathStrokeType (m::stroke));

    // Le point orange : la coupure du filtre 1. Il grossit avec le niveau de sortie.
    const float cible = juce::jlimit (0.0f, 1.0f, processor.niveauSortie.load (std::memory_order_relaxed) * 2.0f);
    niveau = cible > niveau ? cible : niveau * 0.85f;
    const float rayon = 4.0f + 6.0f * niveau;
    g.setColour (couleurs::accent);
    g.fillEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f)
                       .withCentre ({ xDe (coupure), yDe (gainDuFiltre (r.f1.type, coupure, coupure, r.f1.resonance)) }));
}

//==============================================================================
namespace
{
/** Place des boutons cote a cote : chacun large comme son nom, le reste de la place partage entre eux. */
void placerBoutons (const juce::Array<juce::TextButton*>& boutons, juce::Rectangle<int> zone)
{
    if (boutons.isEmpty())
        return;
    constexpr int ecart = 4;
    const auto police = droz::ui::caps (10.0f);
    juce::Array<int> largeurs;
    for (auto* b : boutons)
        largeurs.add (juce::GlyphArrangement::getStringWidthInt (police, droz::ui::upper (b->getButtonText())));
    const int total = std::accumulate (largeurs.begin(), largeurs.end(), 0);
    const int libre = zone.getWidth() - ecart * (boutons.size() - 1) - total;
    int x = zone.getX();
    for (int i = 0; i < boutons.size(); ++i)
    {
        const int l = i == boutons.size() - 1 ? zone.getRight() - x : largeurs[i] + libre / boutons.size();
        boutons[i]->setBounds (x, zone.getY(), l, zone.getHeight());
        x += l + ecart;
    }
}

int rangDe (float valeur, int nombre) { return juce::jlimit (0, nombre - 1, juce::roundToInt (valeur)); }
}

Boutons::Boutons (juce::RangedAudioParameter& p, const juce::StringArray& noms, const juce::Array<int>& rangs,
                  const juce::StringArray& bulles)
    : parametre (p),
      valeurs (rangs),
      lien (p, [this] (float v) { montrer (rangDe (v, parametre.getNumSteps())); })
{
    for (int i = 0; i < noms.size(); ++i)
    {
        auto* bouton = boutons.add (new juce::TextButton (noms[i]));
        bouton->setTooltip (bulles[juce::jmin (i, bulles.size() - 1)]);
        bouton->onClick = [this, i] { lien.setValueAsCompleteGesture ((float) valeurs[i]); };
        addAndMakeVisible (bouton);
    }
    lien.sendInitialUpdate();
}

void Boutons::montrer (int rang)
{
    for (int i = 0; i < boutons.size(); ++i)
        boutons[i]->setToggleState (valeurs[i] == rang, juce::dontSendNotification);
    if (rang != courante)
    {
        courante = rang;
        if (quandChange)
            quandChange (rang);
    }
}

void Boutons::resized()
{
    juce::Array<juce::TextButton*> liste;
    for (auto* b : boutons)
        liste.add (b);
    placerBoutons (liste, getLocalBounds());
}

//==============================================================================
namespace
{
constexpr int premierDeFamille[3] = { 0, 1, 5 }, nombreDansFamille[3] = { 1, 4, 3 };
int familleDe (int rang) { return rang <= 0 ? 0 : (rang <= 4 ? 1 : 2); }
}

ChoixMoteur::ChoixMoteur (juce::RangedAudioParameter& p)
    : parametre (p),
      lien (p, [this] (float v) { montrer (rangDe (v, parametre.getNumSteps())); })
{
    static const char* const nomsFamilles[3] = { "Analogique", "Table", "FM" };
    static const char* const bullesFamilles[3] = {
        "Analogique : la dent de scie, le carré et l'impulsion des synthés classiques. Forme passe de l'un à l'autre.",
        "Table d'ondes : huit ondes qui se fondent l'une dans l'autre quand on tourne Forme. Quatre tables, à choisir dessous.",
        "FM : un son pur secoué par un autre. Forme va du son pur au son très riche. Trois couleurs, à choisir dessous." };
    for (int i = 0; i < 3; ++i)
    {
        auto* bouton = familles.add (new juce::TextButton (texte (nomsFamilles[i])));
        bouton->setTooltip (texte (bullesFamilles[i]));
        bouton->onClick = [this, i] { choisir (dernier[i]); };
        addAndMakeVisible (bouton);
    }
    for (int i = 0; i < 4; ++i)
    {
        auto* bouton = variantes.add (new juce::TextButton());
        bouton->onClick = [this, i] { choisir (premierDeFamille[familleDe (courante)] + i); };
        addChildComponent (bouton);
    }
    lien.sendInitialUpdate();
}

void ChoixMoteur::choisir (int rang)
{
    lien.setValueAsCompleteGesture ((float) rang);
}

void ChoixMoteur::montrer (int rang)
{
    static const char* const noms[8] = { "", "Harmoniques", "Voyelles", "Résonance", "Creuse", "Douce", "Creuse", "Cloche" };
    static const char* const bulles[8] = {
        "",
        "Du son pur à la dent de scie pleine : de plus en plus d'harmoniques.",
        "Des voyelles : ou, o, a, è, é, i, u, eu.",
        "Un pic qui monte dans les harmoniques, comme un filtre qui siffle.",
        "Une harmonique sur deux, sur trois, sur quatre : boisé, puis orgue, puis verre.",
        "FM douce : rond et chaud, puis de plus en plus cuivré.",
        "FM creuse : boisé, comme une clarinette, puis nasal.",
        "FM cloche : métallique, pour les cloches et les sons de verre." };
    const int famille = familleDe (rang);
    dernier[famille] = rang;
    const bool autreFamille = courante < 0 || familleDe (courante) != famille;
    courante = rang;
    for (int i = 0; i < familles.size(); ++i)
        familles[i]->setToggleState (i == famille, juce::dontSendNotification);
    for (int i = 0; i < variantes.size(); ++i)
    {
        const bool montre = famille != 0 && i < nombreDansFamille[famille];
        const int leRang = premierDeFamille[famille] + i;
        variantes[i]->setVisible (montre);
        if (montre)
        {
            variantes[i]->setButtonText (texte (noms[leRang]));
            variantes[i]->setTooltip (texte (bulles[leRang]));
        }
        variantes[i]->setToggleState (montre && leRang == rang, juce::dontSendNotification);
    }
    if (autreFamille)
        resized();
    repaint();
}

void ChoixMoteur::paint (juce::Graphics& g)
{
    // L'analogique n'a pas de variante : la seconde ligne dit ce que Forme parcourt.
    if (familleDe (courante) != 0)
        return;
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (texte ("Scie, carré, impulsion : c'est Forme qui passe de l'un à l'autre."),
                getLocalBounds().removeFromBottom (hauteurLigne), juce::Justification::centredLeft, true);
}

void ChoixMoteur::resized()
{
    auto zone = getLocalBounds();
    juce::Array<juce::TextButton*> liste;
    for (auto* b : familles)
        liste.add (b);
    placerBoutons (liste, zone.removeFromTop (hauteurLigne).withTrimmedLeft (retraitFamilles));
    zone.removeFromTop (ecart);
    liste.clearQuick();
    for (auto* b : variantes)
        if (b->isVisible())
            liste.add (b);
    placerBoutons (liste, zone.removeFromTop (hauteurLigne));
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte ("Humus"), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, aide);
    for (const auto& cadre : cadres)
        droz::ui::drawPanel (g, cadre.zone, cadre.titre);
    g.setFont (droz::ui::caps (9.0f));
    for (const auto& l : libelles)
    {
        g.setColour (couleurs::dim.withMultipliedAlpha (l.alpha));
        g.drawText (droz::ui::upper (l.texte), l.zone, juce::Justification::centredLeft, true);
    }
}

PluginEditor::Potard* PluginEditor::potard (juce::Rectangle<int> zone, const char* id, const char* nom, const char* bulle, const char* suffixe)
{
    auto* p = potards.add (new Potard (texte (nom), texte (bulle), texte (suffixe)));
    contenu.addAndMakeVisible (p);
    p->setBounds (zone);
    liensPotards.add (new LienPotard (processor.apvts, id, p->slider));
    return p;
}

Boutons* PluginEditor::boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms,
                                const juce::Array<int>& valeurs, const juce::StringArray& bulles)
{
    auto* b = choix.add (new Boutons (*processor.apvts.getParameter (id), noms, valeurs, bulles));
    contenu.addAndMakeVisible (b);
    b->setBounds (zone);
    return b;
}

void PluginEditor::libelle (juce::Rectangle<int> zone, const char* nom)
{
    contenu.libelles.add ({ zone, texte (nom), 1.0f });
}

void PluginEditor::rangee (juce::Rectangle<int> zone, std::initializer_list<Reglage> reglages, juce::Array<juce::Component*>* liste)
{
    const int nombre = (int) reglages.size();
    const int largeur = juce::jmin (m::knobWidth, (zone.getWidth() - 6 * (nombre - 1)) / nombre);
    const float pas = nombre > 1 ? (float) (zone.getWidth() - largeur) / (float) (nombre - 1) : 0.0f;
    int i = 0;
    for (const auto& r : reglages)
    {
        auto* p = potard ({ zone.getX() + juce::roundToInt (pas * (float) i), zone.getY(), largeur, zone.getHeight() }, r.id, r.nom, r.bulle, r.suffixe);
        if (liste != nullptr)
            liste->add (p);
        ++i;
    }
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      ecran (p)
{
    addAndMakeVisible (contenu);
    contenu.addAndMakeVisible (ecran);
    contenu.setSize (largeurBase, hauteurBase);

    // Un seul ecran, sans onglet ni liste : tout le son se voit d'un coup, dans le sens du signal. En haut ce qu'on
    // joue (l'ecran, les huit macros que Compost pilote), au milieu les sources, en bas les filtres et le jeu.
    // Chaque choix est une rangee de boutons. Les mots restent sobres jusqu'au theme (palier 5).
    contenu.aide = texte ("Tout le son sur un écran : les macros en haut (Compost les pilote), les sources au milieu, les filtres et le jeu en bas. Double-clic sur un potard : valeur par défaut.");

    constexpr int titre = 18;          // titre d'un cadre et son espace
    constexpr int ligne = m::row;      // une rangee de boutons
    constexpr int hautPotard = 96;     // un potard resserre, libelle et valeur compris
    const auto cadre = [this] (juce::Rectangle<int> zone, const char* nom) {
        contenu.cadres.add ({ zone, texte (nom) });
        return zone.reduced (m::gap).withTrimmedTop (titre);
    };

    // --- En haut : l'ecran et les macros.
    int y = m::header + m::gap;
    ecran.setBounds (m::margin, y, 388, 150);
    {
        auto zone = cadre ({ 416, y, 768, 150 }, "Macros");
        rangee (zone, {
            { "m_energie", "Énergie", "De joué doucement à joué fort : plus fort, plus saturé, le filtre s'ouvre plus à chaque note. Suit CC 1.", " %" },
            { "m_souffle", "Souffle", "Comme le souffle dans un instrument à vent : à zéro, silence ; en montant, le son arrive et s'éclaircit. Suit CC 11.", " %" },
            { "m_eclat", "Éclat", "Du sourd au brillant : les filtres se ferment à gauche, s'ouvrent à droite. Au milieu, le son tel qu'il est réglé. Suit CC 74.", " %" },
            { "m_timbre", "Timbre", "Déplace la Forme des deux couches : autre onde, autre couleur. Au milieu, le son tel qu'il est réglé. Suit CC 71.", " %" },
            { "m_epaisseur", "Épaisseur", "Ajoute de l'épaisseur aux deux couches : le son s'élargit et bat.", " %" },
            { "m_mouvement", "Mouvement", "À zéro, le son est immobile. En montant, le timbre et le filtre ondulent lentement, la hauteur vibre un peu.", " %" },
            { "m_espace", "Espace", "La largeur : à zéro tout est au centre, à 100 % les côtés sont deux fois plus présents.", " %" },
            { "volume", "Volume", "Niveau de sortie. Suit CC 7.", " dB" } });
    }
    y += 150 + m::gap;

    // --- Au milieu : les sources. Deux couches identiques, puis le grave et le bruit.
    constexpr int largeurLibelle = 64;
    for (int couche = 0; couche < 2; ++couche)
    {
        auto zone = cadre ({ m::margin + couche * 416, y, 404, 230 }, couche == 0 ? "Couche A" : "Couche B");
        const auto id = [couche] (const char* suffixe) { return juce::String (couche == 0 ? "a_" : "b_") + suffixe; };

        auto* moteur = moteurs.add (new ChoixMoteur (*processor.apvts.getParameter (id ("moteur"))));
        moteur->retraitFamilles = largeurLibelle;
        contenu.addAndMakeVisible (moteur);
        const auto zoneMoteur = zone.removeFromTop (2 * ChoixMoteur::hauteurLigne + ChoixMoteur::ecart);
        moteur->setBounds (zoneMoteur);
        libelle (zoneMoteur.withSize (largeurLibelle, ligne), "Moteur");
        zone.removeFromTop (8);

        const auto forme = id ("forme"), epaisseur = id ("epaisseur"), niveau = id ("niveau"), accord = id ("accord"), fin = id ("fin");
        rangee (zone.removeFromTop (hautPotard), {
            { forme.toRawUTF8(), "Forme", "Analogique : de la scie au carré à 50 %, puis à l'impulsion. Table : d'une onde à l'autre. FM : du son pur au son très riche.", " %" },
            { epaisseur.toRawUTF8(), "Épaisseur", "À zéro, un seul oscillateur. En montant, sept oscillateurs se désaccordent : le son s'élargit et bat.", " %" },
            { niveau.toRawUTF8(), "Niveau", couche == 0 ? "Le niveau de la couche. À zéro elle est éteinte et ne coûte rien."
                                                         : "Le niveau de la couche B, à zéro au départ. Monte-le, puis décale-la (Octave, Accord, Fin) pour épaissir ou faire un accord.", " %" },
            { accord.toRawUTF8(), "Accord", "Décale la couche par demi-tons : 7 pour une quinte, 12 pour une octave.", " dt" },
            { fin.toRawUTF8(), "Fin", "Décale très légèrement la hauteur : deux couches un peu fausses entre elles battent.", " ct" } });
        zone.removeFromTop (6);

        auto zoneOctave = zone.removeFromTop (ligne);
        libelle (zoneOctave.removeFromLeft (largeurLibelle), "Octave");
        boutons (zoneOctave, id ("octave").toRawUTF8(), { "-2", "-1", "0", "+1", "+2" }, { 0, 1, 2, 3, 4 },
                 { texte ("La couche jouée une ou deux octaves plus bas ou plus haut.") });
    }
    {
        auto zone = cadre ({ 848, y, 336, 230 }, "Grave et bruit");
        auto colonneGrave = zone.removeFromLeft (132);
        zone.removeFromLeft (24);
        rangee (colonneGrave.removeFromTop (hautPotard).withSizeKeepingCentre (72, hautPotard), {
            { "grave", "Grave", "Le niveau du son grave ajouté sous la note. Il reste au centre.", " %" } });
        colonneGrave.removeFromTop (8);
        boutons (colonneGrave.removeFromTop (ligne), "grave_octave", { "-1 oct.", "-2 oct." }, { 0, 1 },
                 { texte ("Le grave sonne une octave sous la note."), texte ("Le grave sonne deux octaves sous la note.") });
        colonneGrave.removeFromTop (6);
        boutons (colonneGrave.removeFromTop (ligne), "grave_forme", { "Pur", texte ("Carré") }, { 0, 1 },
                 { texte ("Son pur : rond, discret."), texte ("Carré : plus présent, s'entend sur de petites enceintes.") });
        rangee (zone.removeFromTop (hautPotard).withWidth (156), {
            { "bruit", "Bruit", "Le niveau du souffle ajouté au son.", " %" },
            { "bruit_couleur", "Couleur", "La couleur du bruit : sombre à gauche (un grondement), clair à droite (un chuintement).", " %" } });
    }
    y += 230 + m::gap;

    // --- En bas, a gauche : le routage, puis les deux filtres sous lui.
    Boutons* routage = nullptr;
    {
        juce::Rectangle<int> zone (m::margin, y, 692, ligne);
        libelle (zone.removeFromLeft (84).withTrimmedLeft (m::gap), "Routage");
        routage = boutons (zone, "routage", { "Filtre 1 seul", texte ("En série"), texte ("En parallèle"), texte ("Séparés") }, { 0, 1, 2, 3 },
                           { texte ("Tout le son passe dans le filtre 1. Le filtre 2 est éteint."),
                             texte ("Tout le son passe dans le filtre 1, puis dans le filtre 2."),
                             texte ("Tout le son passe dans les deux filtres, on additionne."),
                             texte ("Couche A et grave dans le filtre 1, couche B et bruit dans le filtre 2.") });
    }
    for (int filtre = 0; filtre < 2; ++filtre)
    {
        auto zone = cadre ({ m::margin + filtre * 352, y + ligne + 8, 340, 204 - ligne - 8 }, filtre == 0 ? "Filtre 1" : "Filtre 2");
        const auto id = [filtre] (const char* suffixe) { return juce::String (filtre == 0 ? "f1_" : "f2_") + suffixe; };
        auto* type = boutons (zone.removeFromTop (ligne), id ("type").toRawUTF8(), { texte ("Échelle"), "Passe-bas", "Bande", "Passe-haut" }, { 0, 1, 2, 3 },
                              { texte ("Échelle 24 dB : sature et grogne, le filtre de l'acid."),
                                texte ("Passe-bas 12 dB : propre, garde le grave et retire l'aigu."),
                                texte ("Passe-bande : ne garde que le milieu, autour de la coupure."),
                                texte ("Passe-haut : retire le grave, garde l'aigu.") });
        zone.removeFromTop (8);
        const auto coupure = id ("coupure"), resonance = id ("resonance"), env = id ("env"), suivi = id ("suivi");
        juce::Array<juce::Component*>* liste = filtre == 1 ? &filtre2 : nullptr;
        rangee (zone.removeFromTop (hautPotard), {
            { coupure.toRawUTF8(), "Coupure", "Le son s'ouvre (clair) ou se ferme (sourd).", " Hz" },
            { resonance.toRawUTF8(), "Résonance", "Le filtre chante à sa coupure. Tout en haut, le filtre en échelle siffle seul.", " %" },
            { env.toRawUTF8(), "Balayage", "De combien le filtre s'ouvre à chaque note avant de retomber.", " %" },
            { suivi.toRawUTF8(), "Suivi", "Le filtre s'ouvre avec la hauteur de la note. À 100 %, chaque note a la même couleur.", " %" } }, liste);
        if (filtre == 1)
            filtre2.add (type);
    }

    // --- En bas, a droite : le jeu.
    {
        auto zone = cadre ({ 720, y, 464, 204 }, "Jeu");
        constexpr int libelleJeu = 56;
        auto zoneRole = zone.removeFromTop (ligne);
        libelle (zoneRole.removeFromLeft (libelleJeu), "Rôle");
        boutons (zoneRole, "role", { "Basse", texte ("Mélodie"), "Nappe", "Libre" }, { 0, 2, 3, 1 },
                 { texte ("Basse : une note à la fois, le grave reste au centre."),
                   texte ("Mélodie : une note à la fois, le bas est laissé à la basse."),
                   texte ("Nappe : huit notes en accord, le bas est laissé à la basse."),
                   texte ("Libre : huit notes, rien de coupé. Pour essayer un son.") });
        zone.removeFromTop (6);
        auto zoneGeste = zone.removeFromTop (ligne);
        libelle (zoneGeste.removeFromLeft (libelleJeu), "Geste");
        boutons (zoneGeste, "geste", { texte ("Frappé"), texte ("Pincé"), texte ("Soufflé"), texte ("Frotté"), "Tenu" }, { 0, 1, 2, 3, 4 },
                 { texte ("Frappé : part d'un coup, s'éteint seul."),
                   texte ("Pincé : part d'un coup, résonne longtemps."),
                   texte ("Soufflé : monte en douceur, tient."),
                   texte ("Frotté : monte lentement, tient plein."),
                   texte ("Tenu : plein tant que la note est tenue, seul le filtre retombe. Le geste de l'acid.") });
        zone.removeFromTop (8);
        auto colonne = zone.removeFromRight (132);
        zone.removeFromRight (m::gap);
        rangee (zone.removeFromTop (hautPotard), {
            { "duree", "Durée", "Étire le geste : court et sec à gauche, long à droite.", " %" },
            { "saturation", "Saturation", "Du propre au tordu : le son grossit et gagne des aigus, à niveau à peu près égal.", " %" },
            { "glisse", "Glissé", "Le temps pour passer d'une note à la suivante. À zéro : chaque note repart.", " ms" },
            { "accent", "Accent", "La force des notes accentuées (vélocité 100 et plus) : plus fort, filtre plus ouvert et plus vif.", " %" } });
        libelle (colonne.removeFromTop (14), "Quand glisser");
        boutons (colonne.removeFromTop (ligne), "glisse_mode", { texte ("Liées"), "Toujours" }, { 0, 1 },
                 { texte ("Notes liées : seulement quand deux notes se chevauchent (le slide d'une 303)."),
                   texte ("Toujours : chaque note glisse depuis la précédente.") });
        colonne.removeFromTop (6);
        libelle (colonne.removeFromTop (14), "Départ d'onde");
        boutons (colonne.removeFromTop (ligne), "a_phase", { texte ("Zéro"), "Libre" }, { 0, 1 },
                 { texte ("Remis à zéro : chaque note a la même attaque (pour une basse)."),
                   texte ("Libre : chaque note part ailleurs dans l'onde.") });
    }

    // Le filtre 2 ne sert a rien tant que le routage est « Filtre 1 seul » : ses controles s'estompent (ils restent
    // reglables, pour le preparer avant de l'allumer).
    const auto estomper = [this] (int rang) {
        for (auto* c : filtre2)
            c->setAlpha (rang == 0 ? 0.35f : 1.0f);
    };
    routage->quandChange = estomper;
    estomper (routage->valeur());

    // Les potards ont le double-clic = valeur par defaut par leur lien au parametre.
    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    if (width <= 0 || height <= 0)
    {
        // Premiere ouverture : la taille de base, ou moins si l'ecran est petit (la fenetre tient dans l'ecran).
        float echelle = 1.0f;
        if (const auto* affichage = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            echelle = juce::jlimit (0.75f, 1.0f, juce::jmin ((float) affichage->userBounds.getWidth() * 0.9f / (float) largeurBase,
                                                              (float) affichage->userBounds.getHeight() * 0.85f / (float) hauteurBase));
        width = juce::roundToInt ((float) largeurBase * echelle);
        height = juce::roundToInt ((float) hauteurBase * echelle);
    }
    setResizable (true, true);
    setResizeLimits (largeurBase * 3 / 4, hauteurBase * 3 / 4, largeurBase * 2, hauteurBase * 2);
    if (auto* contrainte = getConstrainer())
        contrainte->setFixedAspectRatio ((double) largeurBase / (double) hauteurBase);
    setSize (width, height);
    ready = true;
    // La taille de premiere ouverture se garde aussi : sans cela un projet enregistre sans toucher a la fenetre
    // n'aurait pas de taille, et un autre ecran en choisirait une autre.
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Ratio fixe : le contenu est dessine a sa taille de base puis mis a l'echelle (docs/PIEGES.md, « ratio fixe »).
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f,
                                                                       ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
