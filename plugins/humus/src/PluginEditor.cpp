#include "PluginEditor.h"

#include <complex>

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

/** La couleur d'une source : celles des pistes de la charte, sans l'orange (qui dit « c'est regle ici »). */
juce::Colour couleurDe (int source)
{
    static constexpr int rangs[humus::nombreDeSources] = { 7, 1, 2, 4, 3 };
    return couleurs::track (rangs[juce::jlimit (0, humus::nombreDeSources - 1, source)]);
}

juce::String nomDe (int source)
{
    return source == humus::sPression ? juce::String ("Pression") : "Onde " + juce::String (source);
}

/** Une source glissee se decrit par un texte : « humus-source:2 ». Zero si ce n'en est pas une. */
constexpr const char* prefixeSource = "humus-source:";
int sourceDe (const juce::DragAndDropTarget::SourceDetails& d)
{
    const auto s = d.description.toString();
    const int source = s.startsWith (prefixeSource) ? s.fromFirstOccurrenceOf (":", false, false).getIntValue() : 0;
    return source > 0 && source < humus::nombreDeSources ? source : 0;
}

/** Le trace d'une forme d'Onde sur `tours` tours. */
juce::Path traceDOnde (humus::FormeOnde forme, juce::Rectangle<float> zone, int tours, int onde)
{
    juce::Path p;
    const int points = 32 * tours;
    for (int i = 0; i <= points; ++i)
    {
        const double x = (double) i / 32.0;
        const int tour = juce::jmin (tours - 1, (int) x);
        const float v = humus::Moteur::formeDOnde (forme, juce::jmin (0.9999, x - tour), tour, onde);
        const juce::Point<float> ici (zone.getX() + zone.getWidth() * (float) i / (float) points, zone.getCentreY() - v * zone.getHeight() * 0.5f);
        if (i == 0)
            p.startNewSubPath (ici);
        else
            p.lineTo (ici);
    }
    return p;
}

/** Les reglages tels que le mouvement les a deplaces en ce moment : ce que l'ecran dessine. */
void bouger (humus::Reglages& r, const PluginProcessor& processor)
{
    const auto m = [&processor] (int cible) {
        const float v = processor.mouvements[(size_t) cible].load (std::memory_order_relaxed);
        return std::isfinite (v) ? v : 0.0f;
    };
    const auto ajouter = [&m] (float& v, int cible) { v = juce::jlimit (0.0f, 1.0f, v + m (cible)); };
    ajouter (r.a.forme, humus::cFormeA);
    ajouter (r.b.forme, humus::cFormeB);
    ajouter (r.a.niveau, humus::cNiveauA);
    ajouter (r.b.niveau, humus::cNiveauB);
    ajouter (r.f1.resonance, humus::cResonance1);
    ajouter (r.f2.resonance, humus::cResonance2);
    ajouter (r.f1.balayage, humus::cBalayage1);
    ajouter (r.energie, humus::cEnergie);
    ajouter (r.timbre, humus::cTimbre);
    ajouter (r.eclat, humus::cEclat);
    r.f1.coupure = juce::jlimit (20.0f, 20000.0f, r.f1.coupure * std::exp2 (9.9658f * m (humus::cCoupure1)));
    r.f2.coupure = juce::jlimit (20.0f, 20000.0f, r.f2.coupure * std::exp2 (9.9658f * m (humus::cCoupure2)));
}
}

//==============================================================================
const char* nomDePiece (humus::Role role, int piece)
{
    static const char* const batterie[humus::nombreDePieces] = { "Kick", "Caisse", "Clap", "Rim", "Charleys", "Toms", "Ride", "Crash" };
    static const char* const fx[humus::nombreDePieces] = { "Impact", "Inversé", "Roulement", "Montée", "Souffles", "Écho", "Descente", "Balayage" };
    return (role == humus::Role::fx ? fx : batterie)[juce::jlimit (0, humus::nombreDePieces - 1, piece)];
}

/** Batterie et FX : une barre par piece. Pleine quand elle vient de frapper, elle redescend. */
void EcranHumus::dessinerFrappes (juce::Graphics& g, juce::Rectangle<float> area, humus::Role role)
{
    const float pas = area.getWidth() / (float) humus::nombreDePieces;
    g.setFont (droz::ui::caps (9.0f));
    for (int i = 0; i < humus::nombreDePieces; ++i)
    {
        const auto n = processor.frappees[(size_t) i].load (std::memory_order_relaxed);
        lueur[i] = n != vues[i] ? 1.0f : lueur[i] * 0.88f;
        vues[i] = n;
        auto colonne = area.withX (area.getX() + pas * (float) i).withWidth (pas).reduced (3.0f, 0.0f);
        g.setColour (couleurs::dim);
        g.drawFittedText (droz::ui::upper (texte (nomDePiece (role, i))), colonne.removeFromBottom (14.0f).expanded (3.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
        colonne.removeFromBottom (4.0f);
        g.setColour (couleurs::line);
        g.drawRect (colonne, 1.0f);
        g.setColour (couleurs::accent);
        g.fillRect (colonne.withTop (colonne.getBottom() - colonne.getHeight() * lueur[i]));
    }
}

void EcranHumus::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    auto r = processor.lireReglages();
    bouger (r, processor);
    area = area.reduced (12.0f, 10.0f);
    if (PluginProcessor::joueDesFrappes (r.role))
    {
        dessinerFrappes (g, area, r.role);
        return;
    }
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
    // La place du role : au-dessus de la basse, ce qui est sous 100 Hz est laisse a la basse.
    if (humus::laisseLeBas (r.role))
    {
        const auto laisse = area.withRight (xDe (100.0f));
        g.setColour (couleurs::background.withAlpha (0.55f));
        g.fillRect (laisse);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper ("Basse"), laisse.reduced (4.0f).removeFromTop (12.0f), juce::Justification::centredLeft, false);
    }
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
constexpr int premierDeFamille[3] = { 0, 1, 5 }, nombreDansFamille[3] = { 1, 4, 3 };
int rangDe (float valeur, int nombre) { return juce::jlimit (0, nombre - 1, juce::roundToInt (valeur)); }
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
    droz::ui::placerBoutons (liste, zone.removeFromTop (hauteurLigne).withTrimmedLeft (retraitFamilles));
    zone.removeFromTop (ecart);
    liste.clearQuick();
    for (auto* b : variantes)
        if (b->isVisible())
            liste.add (b);
    droz::ui::placerBoutons (liste, zone.removeFromTop (hauteurLigne));
}

//==============================================================================
void Poignee::paint (juce::Graphics& g)
{
    const auto couleur = couleurDe (source);
    auto zone = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (couleur.withAlpha (isMouseOverOrDragging() ? 0.35f : 0.18f));
    g.fillRoundedRectangle (zone, m::corner);
    g.setColour (couleur);
    g.drawRoundedRectangle (zone, m::corner, 1.0f);
    zone = zone.reduced (8.0f, 6.0f);
    const float valeur = processor.sources[(size_t) source].load (std::memory_order_relaxed);
    if (source == humus::sPression)
    {
        // Une jauge : la pression du moment.
        const auto barre = zone.withSizeKeepingCentre (m::stroke * 2.0f, zone.getHeight());
        g.setColour (couleurs::line);
        g.fillRect (barre);
        g.setColour (couleur);
        g.fillRect (barre.withTop (barre.getBottom() - barre.getHeight() * juce::jlimit (0.0f, 1.0f, valeur)));
        return;
    }
    // La forme sur quelques tours, et le niveau du moment sur le bord droit.
    const auto forme = processor.lireReglages().ondes[(size_t) (source - 1)].forme;
    const auto trace = zone.withTrimmedRight (12.0f);
    g.strokePath (traceDOnde (forme, trace, forme == humus::FormeOnde::hasard || forme == humus::FormeOnde::derive ? 6 : 2, source - 1), juce::PathStrokeType (m::stroke));
    g.setColour (couleurs::text);
    g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ zone.getRight() - 3.0f, zone.getCentreY() - juce::jlimit (-1.0f, 1.0f, valeur) * zone.getHeight() * 0.5f }));
}

void Poignee::mouseDrag (const juce::MouseEvent& e)
{
    if (partie || e.getDistanceFromDragStart() < 4)
        return;
    if (auto* conteneur = juce::DragAndDropContainer::findParentDragContainerFor (this))
        if (! conteneur->isDragAndDropActive())
        {
            // Sous la souris : une pastille au nom de la source.
            juce::Image image (juce::Image::ARGB, 88, 24, true);
            juce::Graphics g (image);
            g.setColour (couleurDe (source));
            g.fillRoundedRectangle (0.0f, 0.0f, 88.0f, 24.0f, m::corner);
            g.setColour (couleurs::surAccent);
            g.setFont (droz::ui::caps (10.0f));
            g.drawText (droz::ui::upper (nomDe (source)), 0, 0, 88, 24, juce::Justification::centred, false);
            partie = true;
            conteneur->startDragging (prefixeSource + juce::String (source), this, juce::ScaledImage (image));
        }
}

//==============================================================================
void PotardMobile::montrer (const juce::Array<Anneau>& nouveaux, float decalage)
{
    if (nouveaux == anneaux && std::abs (decalage - bouge) < 0.001f)
        return;
    anneaux = nouveaux;
    bouge = decalage;
    repaint();
}

void PotardMobile::attendre (bool enAttente)
{
    attend = enAttente && cible != humus::cAucune;
    survole = false;
    repaint();
}

bool PotardMobile::isInterestedInDragSource (const SourceDetails& d)
{
    return cible != humus::cAucune && sourceDe (d) != 0;
}

void PotardMobile::itemDropped (const SourceDetails& d)
{
    survole = false;
    if (quandLache)
        quandLache (sourceDe (d), cible);
}

void PotardMobile::paintOverChildren (juce::Graphics& g)
{
    if (survole || attend)
    {
        g.setColour (couleurs::text.withAlpha (survole ? 0.9f : 0.25f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), m::corner, survole ? 2.0f : 1.0f);
    }
    if (anneaux.isEmpty())
        return;

    // Meme geometrie que le potard de la charte (droz::ui::LookAndFeel::drawRotarySlider), l'anneau autour.
    const auto zone = getLookAndFeel().getSliderLayout (slider).sliderBounds.translated (slider.getX(), slider.getY()).toFloat().reduced (8.0f);
    const float rayon = juce::jmin (zone.getWidth(), zone.getHeight()) * 0.5f;
    const auto centre = zone.getCentre();
    const auto arcs = slider.getRotaryParameters();
    const auto angleDe = [&arcs] (float position) {
        position = std::isfinite (position) ? juce::jlimit (0.0f, 1.0f, position) : 0.0f;
        return arcs.startAngleRadians + position * (arcs.endAngleRadians - arcs.startAngleRadians);
    };
    const float position = (float) slider.valueToProportionOfLength (slider.getValue());
    for (int i = 0; i < anneaux.size(); ++i)
    {
        // Deux anneaux au plus se voient cote a cote ; les suivants se posent sur le second.
        const auto& a = anneaux.getReference (i);
        const float r = rayon + (i == 0 ? 4.0f : 7.0f);
        juce::Path p;
        p.addCentredArc (centre.x, centre.y, r, r, 0.0f, angleDe (position + a.bas), angleDe (position + a.haut), true);
        g.setColour (couleurDe (a.source));
        g.strokePath (p, juce::PathStrokeType (m::stroke));
    }
    const float angle = angleDe (position + bouge);
    g.setColour (couleurs::text);
    g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ centre.x + rayon * std::sin (angle), centre.y - rayon * std::cos (angle) }));
}

//==============================================================================
LigneLien::LigneLien (PluginProcessor& p, int rang)
    : lien (p.apvts, "l" + juce::String (rang + 1) + "_dose", dose)
{
    dose.setTooltip (texte ("La dose : de combien le réglage bouge. À gauche du milieu, à l'envers. Double-clic : zéro."));
    dose.setTextValueSuffix (" %");
    dose.setPopupDisplayEnabled (true, true, nullptr);
    croix.setTooltip (texte ("Retirer ce lien."));
    croix.onClick = [this, rang] { if (quandRetire) quandRetire (rang); };
    addAndMakeVisible (dose);
    addAndMakeVisible (croix);
}

void LigneLien::montrer (int laSource, int laCible)
{
    if (laSource == source && laCible == cible)
        return;
    source = laSource;
    cible = laCible;
    repaint();
}

void LigneLien::paint (juce::Graphics& g)
{
    auto zone = getLocalBounds();
    const auto pastille = zone.removeFromLeft (14).toFloat();
    g.setColour (couleurDe (source));
    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (pastille.getCentre()));
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (12.0f));
    const bool connu = source > humus::sAucune && source < humus::nombreDeSources && cible > humus::cAucune && cible < humus::nombreDeCibles;
    g.drawText (connu ? texte (infoCible (cible).nom) : juce::String ("Inconnu"), zone.withTrimmedLeft (4).withWidth (72), juce::Justification::centredLeft, true);
}

void LigneLien::resized()
{
    auto zone = getLocalBounds();
    croix.setBounds (zone.removeFromRight (20).withSizeKeepingCentre (20, 20));
    dose.setBounds (zone.withTrimmedLeft (78));
}

//==============================================================================
ChoixForme::ChoixForme (juce::RangedAudioParameter& p)
    : lien (p, [this] (float v) {
          for (int i = 0; i < boutons.size(); ++i)
              boutons[i]->setToggleState (i == rangDe (v, 5), juce::dontSendNotification);
      })
{
    static const char* const bulles[5] = { "Sinus : un aller-retour doux.",
                                           "Rampe : monte, puis retombe d'un coup. Avec une dose à l'envers : descend.",
                                           "Carré : haut, bas, haut, bas.",
                                           "Hasard : une valeur au hasard à chaque tour. Toujours les mêmes au même endroit du morceau.",
                                           "Dérive : glisse d'une valeur au hasard à la suivante." };
    for (int i = 0; i < 5; ++i)
    {
        auto* b = boutons.add (new Dessin (i));
        b->setTooltip (texte (bulles[i]));
        b->onClick = [this, i] { lien.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    lien.sendInitialUpdate();
}

void ChoixForme::resized()
{
    constexpr int ecart = 4;
    const int l = (getWidth() - 4 * ecart) / 5;
    for (int i = 0; i < boutons.size(); ++i)
        boutons[i]->setBounds (i * (l + ecart), 0, i == 4 ? getWidth() - 4 * (l + ecart) : l, getHeight());
}

void ChoixForme::Dessin::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, survol, appui);
    g.setColour (getToggleState() || appui ? couleurs::surAccent : couleurs::text);
    const auto f = (humus::FormeOnde) forme;
    const int tours = f == humus::FormeOnde::hasard || f == humus::FormeOnde::derive ? 4 : 1;
    g.strokePath (traceDOnde (f, getLocalBounds().toFloat().reduced (7.0f, 7.0f), tours, 0), juce::PathStrokeType (1.5f));
}

//==============================================================================
int rangPourLeRole (const PluginProcessor& processor, int numero)
{
    const auto role = processor.role();
    return humus::rangDuSon (numero, role == humus::Role::libre ? humus::Role::nappe : role);
}

GrilleSons::GrilleSons (PluginProcessor& p)
    : processor (p)
{
    for (int numero = 1; numero <= humus::nombreDePresets; ++numero)
    {
        auto* c = cases.add (new Case());
        c->preset = texte (humus::preset (numero).nom);
        c->tempo = humus::preset (numero).tempo;
        c->setButtonText (c->preset);
        c->onClick = [this, numero] { processor.demanderSon (rangPourLeRole (processor, numero)); };
        addAndMakeVisible (c);
    }
    fermer.setTooltip ("Fermer la grille des sons.");
    fermer.onClick = [this] { setVisible (false); };
    addAndMakeVisible (fermer);
}

void GrilleSons::rafraichir()
{
    const int role = (int) processor.role(), courant = processor.sonCourant();
    if (role == roleMontre && courant == montre)
        return;
    roleMontre = role;
    montre = courant;
    for (int i = 0; i < cases.size(); ++i)
    {
        const int rang = rangPourLeRole (processor, i + 1);
        const auto nom = texte (humus::sonsDUsine()[(size_t) rang].nom);
        cases[i]->son = nom;
        cases[i]->setTooltip (cases[i]->preset + " : " + nom + texte (". Un clic le pose ; « Avant » rend le son précédent."));
        cases[i]->setToggleState (rang == courant, juce::dontSendNotification);
    }
    repaint();
}

void GrilleSons::Case::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, survol, appui);
    const bool allume = getToggleState() || appui;
    auto zone = getLocalBounds().reduced (10, 4);
    auto haut = zone.removeFromTop (17);
    g.setColour (allume ? couleurs::surAccent : couleurs::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (juce::String (tempo), haut.removeFromRight (26), juce::Justification::centredRight, false);
    g.drawText (son, zone, juce::Justification::centredLeft, true);
    g.setColour (allume ? couleurs::surAccent : couleurs::text);
    g.setFont (droz::ui::body (14.0f));
    g.drawText (preset, haut, juce::Justification::centredLeft, true);
}

namespace
{
constexpr int hautTitreGrille = 34, hautFamille = 18, hautCase = 42, ecartGrille = 6;
// Une colonne par famille, deux pour l'electronique (le double des autres). Dans une colonne, du plus lent au plus rapide.
constexpr int colonnesDeGrille = humus::nombreDeFamilles + 1, derniereFamille = humus::nombreDeFamilles - 1, tempoDeCoupure = 135;
struct PlaceDeGrille { int colonne, rangee; };
PlaceDeGrille placeDeGrille (int numero)
{
    const auto colonneDe = [] (int n) { const auto& p = humus::preset (n); return p.famille + (p.famille == derniereFamille && p.tempo > tempoDeCoupure ? 1 : 0); };
    PlaceDeGrille place { colonneDe (numero), 0 };
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        if (colonneDe (n) == place.colonne && std::pair (humus::preset (n).tempo, n) < std::pair (humus::preset (numero).tempo, numero))
            ++place.rangee;
    return place;
}
int hauteurDeGrille()
{
    int rangees = 0;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        rangees = std::max (rangees, placeDeGrille (n).rangee + 1);
    return 2 * m::gap + hautTitreGrille + hautFamille + rangees * (hautCase + ecartGrille) - ecartGrille;
}
juce::Rectangle<int> colonneDeGrille (juce::Rectangle<int> zone, int colonne)
{
    zone = zone.reduced (m::gap).withTrimmedTop (hautTitreGrille);
    const int l = (zone.getWidth() - (colonnesDeGrille - 1) * ecartGrille) / colonnesDeGrille;
    return { zone.getX() + colonne * (l + ecartGrille), zone.getY(), l, zone.getHeight() };
}
}

void GrilleSons::paint (juce::Graphics& g)
{
    // Un fond plein : la grille couvre les reglages, elle ne se melange pas avec eux.
    g.setColour (couleurs::background);
    g.fillRect (getLocalBounds());
    g.setColour (couleurs::dim);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), m::corner, 1.0f);
    const auto titre = getLocalBounds().reduced (m::gap).removeFromTop (m::row);
    static const char* const roles[] = { "Sons de basse", "Sons de nappe (rôle Libre)", "Sons de mélodie", "Sons de nappe",
                                        "Sons d'accords", "Sons d'arpège", "Sons de contrechant", "Kits de batterie", "Jeux de FX" };
    g.setColour (couleurs::text);
    g.setFont (droz::ui::caps (12.0f));
    g.drawText (droz::ui::upper (texte (roles[juce::jlimit (0, humus::nombreDeRoles - 1, roleMontre)])), titre, juce::Justification::centredLeft, false);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (texte ("Les presets de Compost, avec leur tempo. Compost choisit ici quand il change de preset ; cadenas fermé, ton son reste."), titre.withTrimmedLeft (290).withTrimmedRight (90),
                juce::Justification::centredLeft, true);
    g.setFont (droz::ui::caps (9.0f));
    for (int c = 0; c < colonnesDeGrille; ++c)
    {
        auto nom = texte (humus::nomDeFamille (std::min (c, derniereFamille)));
        if (c >= derniereFamille)
            nom << (c == derniereFamille ? texte (", jusqu'à ") : texte (", au-dessus de ")) << tempoDeCoupure;
        g.drawText (droz::ui::upper (nom), colonneDeGrille (getLocalBounds(), c).removeFromTop (hautFamille - 4),
                    juce::Justification::centredLeft, true);
    }
}

void GrilleSons::resized()
{
    fermer.setBounds (getLocalBounds().reduced (m::gap).removeFromTop (m::row).removeFromRight (80));
    for (int i = 0; i < cases.size(); ++i)
    {
        const auto place = placeDeGrille (i + 1);
        const auto colonne = colonneDeGrille (getLocalBounds(), place.colonne).withTrimmedTop (hautFamille);
        cases[i]->setBounds (colonne.getX(), colonne.getY() + place.rangee * (hautCase + ecartGrille), colonne.getWidth(), hautCase);
    }
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte ("Humus"), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, aide);
    for (const auto& cadre : cadres)
        if (cadre.groupe == tous || cadre.groupe == montre)
            droz::ui::drawPanel (g, cadre.zone, cadre.titre);
    if (! aucunLien.isEmpty())
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawFittedText (texte ("Rien ne bouge encore.\nAttrape la pastille d'une Onde ou de la Pression, à gauche,\net lâche-la sur un potard."),
                          aucunLien.withTrimmedBottom (24), juce::Justification::centred, 3);
    }
    g.setFont (droz::ui::caps (9.0f));
    for (const auto& l : libelles)
    {
        if (l.groupe != tous && l.groupe != montre)
            continue;
        g.setColour (couleurs::dim.withMultipliedAlpha (l.alpha));
        g.drawText (droz::ui::upper (l.texte), l.zone, juce::Justification::centredLeft, true);
    }
}

void PluginEditor::ajouter (juce::Component& c)
{
    contenu.addAndMakeVisible (c);
    if (groupe != Contenu::tous)
        (groupe == Contenu::voix ? groupeVoix : groupeFrappes).add (&c);
}

/** Les roles Batterie et FX n'ont ni couches ni filtres : les huit pieces prennent leur place, sur le meme ecran. */
void PluginEditor::montrerLeRole()
{
    const auto role = processor.role();
    if (role == roleMontre)
        return;
    const bool frappes = PluginProcessor::joueDesFrappes (role);
    roleMontre = role;
    contenu.montre = frappes ? Contenu::frappes : Contenu::voix;
    for (auto* c : groupeVoix)
        c->setVisible (! frappes);
    for (auto* c : groupeFrappes)
        c->setVisible (frappes);
    for (auto& cadre : contenu.cadres)
        if (cadre.piece >= 0)
            cadre.titre = texte (nomDePiece (role, cadre.piece));
    for (int i = 0; i < essais.size(); ++i)
        essais[i]->setButtonText (texte (nomDePiece (role, i)));
    contenu.repaint();
}

PluginEditor::Potard* PluginEditor::potard (juce::Rectangle<int> zone, const char* id, const char* nom, const char* bulle, const char* suffixe)
{
    auto* p = potards.add (new Potard (texte (nom), texte (bulle), texte (suffixe), cibleDe (id)));
    p->quandLache = [this] (int source, int cible) { lier (source, cible); };
    ajouter (*p);
    p->setBounds (zone);
    liensPotards.add (new LienPotard (processor.apvts, id, p->slider));
    return p;
}

Boutons* PluginEditor::boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms,
                                const juce::Array<int>& valeurs, const juce::StringArray& bulles)
{
    auto* b = choix.add (new Boutons (*processor.apvts.getParameter (id), noms, valeurs, bulles));
    ajouter (*b);
    b->setBounds (zone);
    return b;
}

void PluginEditor::libelle (juce::Rectangle<int> zone, const char* nom)
{
    contenu.libelles.add ({ zone, texte (nom), 1.0f, groupe });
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
      ecran (p),
      grille (p)
{
    addAndMakeVisible (contenu);
    contenu.addAndMakeVisible (ecran);
    contenu.setSize (largeurBase, hauteurBase);

    // Un seul ecran, sans onglet ni liste : tout le son se voit d'un coup, dans le sens du signal. En haut ce qu'on
    // joue (l'ecran, les huit macros que Compost pilote), au milieu les sources, en bas les filtres et le jeu.
    // Chaque choix est une rangee de boutons. Les mots restent sobres jusqu'au theme (palier 5).
    aideDeBase = texte ("Pour faire bouger un réglage : attrape la pastille d'une Onde ou de la Pression et lâche-la sur un potard. Double-clic sur un potard : valeur par défaut.");
    contenu.aide = aideDeBase;

    constexpr int titre = 18;          // titre d'un cadre et son espace
    constexpr int ligne = m::row;      // une rangee de boutons
    constexpr int hautPotard = 96;     // un potard resserre, libelle et valeur compris
    const auto cadre = [this] (juce::Rectangle<int> zone, const char* nom) {
        contenu.cadres.add ({ zone, texte (nom), groupe });
        return zone.reduced (m::gap).withTrimmedTop (titre);
    };

    // --- En haut : les macros, quatre de chaque cote de l'ecran.
    int y = m::header + m::gap;
    ecran.setBounds (368, y, 464, 150);
    rangee (cadre ({ m::margin, y, 340, 150 }, "Macros : le geste"), {
        { "m_energie", "Énergie", "De joué doucement à joué fort : plus fort, plus saturé, le filtre s'ouvre plus à chaque note. Suit CC 1.", " %" },
        { "m_souffle", "Souffle", "Comme le souffle dans un instrument à vent : à zéro, silence ; en montant, le son arrive et s'éclaircit. Suit CC 11.", " %" },
        { "m_eclat", "Éclat", "Du sourd au brillant : les filtres se ferment à gauche, s'ouvrent à droite. Au milieu, le son tel qu'il est réglé. Suit CC 74.", " %" },
        { "m_timbre", "Timbre", "Déplace la Forme des deux couches : autre onde, autre couleur. Au milieu, le son tel qu'il est réglé. Suit CC 71.", " %" } });
    rangee (cadre ({ 844, y, 340, 150 }, "Macros : l'ampleur"), {
        { "m_epaisseur", "Épaisseur", "Ajoute de l'épaisseur aux deux couches : le son s'élargit et bat.", " %" },
        { "m_mouvement", "Mouvement", "La dose générale du mouvement : à zéro le son est immobile, à 100 % chaque lien bouge de toute sa dose. Sans lien, rien ne change.", " %" },
        { "m_espace", "Espace", "La largeur : à zéro tout est au centre, à 100 % les côtés sont deux fois plus présents.", " %" },
        { "volume", "Volume", "Niveau de sortie. Suit CC 7.", " dB" } });
    y += 150 + m::gap;

    // --- Au milieu : les sources. Deux couches identiques, puis le grave et le bruit.
    const int hautSources = y;
    groupe = Contenu::voix;
    constexpr int largeurLibelle = 64;
    for (int couche = 0; couche < 2; ++couche)
    {
        auto zone = cadre ({ m::margin + couche * 416, y, 404, 230 }, couche == 0 ? "Couche A" : "Couche B");
        const auto id = [couche] (const char* suffixe) { return juce::String (couche == 0 ? "a_" : "b_") + suffixe; };

        auto* moteur = moteurs.add (new ChoixMoteur (*processor.apvts.getParameter (id ("moteur"))));
        moteur->retraitFamilles = largeurLibelle;
        ajouter (*moteur);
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
        auto zone = cadre ({ 848, y, 336, 230 }, "Grave, bruit, sortie");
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
        groupe = Contenu::voix;
        rangee (zone.removeFromBottom (88).withWidth (156), {
            { "hauteur", "Hauteur", "Décale tout le son. Glisse une Onde dessus : rapide et à petite dose, c'est un vibrato ; une Rampe, une chute ou une montée.", " dt" },
            { "niveau_son", "Niveau", "Le niveau du son, tout au bout : il ne change pas la saturation. Chaque preset a le sien, pour que tous sonnent aussi fort.", " dB" } });
    }
    y += 230 + m::gap;

    // --- En bas, a gauche : le routage, puis les deux filtres sous lui.
    Boutons* routage = nullptr;
    {
        juce::Rectangle<int> zone (m::margin, y, 436, ligne);
        libelle (zone.removeFromLeft (76).withTrimmedLeft (m::gap), "Routage");
        routage = boutons (zone, "routage", { "Filtre 1 seul", texte ("En série"), texte ("En parallèle"), texte ("Séparés") }, { 0, 1, 2, 3 },
                           { texte ("Tout le son passe dans le filtre 1. Le filtre 2 est éteint."),
                             texte ("Tout le son passe dans le filtre 1, puis dans le filtre 2."),
                             texte ("Tout le son passe dans les deux filtres, on additionne."),
                             texte ("Couche A et grave dans le filtre 1, couche B et bruit dans le filtre 2.") });
    }
    for (int filtre = 0; filtre < 2; ++filtre)
    {
        auto zone = cadre ({ m::margin + filtre * 332, y + ligne + 8, 320, 204 - ligne - 8 }, filtre == 0 ? "Filtre 1" : "Filtre 2");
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

    // --- A cote du routage : le role, toujours la. Puis, sous lui, le jeu.
    groupe = Contenu::tous;
    {
        juce::Rectangle<int> zoneRole (468, y, largeurBase - m::margin - 468, ligne);
        libelle (zoneRole.removeFromLeft (40), "Rôle");
        auto* roles = boutons (zoneRole, "role", { "Basse", "Accords", texte ("Arpège"), texte ("Mélodie"), "Nappe", "Contrechant", "Batterie", "FX", "Libre" }, { 0, 4, 5, 2, 3, 6, 7, 8, 1 },
                 { texte ("Basse : une note à la fois, le grave reste au centre."),
                   texte ("Accords : huit notes, le bas est laissé à la basse."),
                   texte ("Arpège : les notes se suivent et se recouvrent, le bas est laissé à la basse."),
                   texte ("Mélodie : une note à la fois, le bas est laissé à la basse."),
                   texte ("Nappe : huit notes en accord, le bas est laissé à la basse."),
                   texte ("Contrechant : une note à la fois, une seconde voix derrière la mélodie."),
                   texte ("Batterie : un son par note, avec les kits de la Droz Drum Machine."),
                   texte ("FX : un effet de transition par note, montées, impacts, souffles."),
                   texte ("Libre : huit notes, rien de coupé. Pour essayer un son.") });
        // Un clic change le role, puis un son non retouche le suit. Une automation du role, elle, ne change pas le son.
        for (auto* enfant : roles->getChildren())
            if (auto* b = dynamic_cast<juce::TextButton*> (enfant))
                b->onClick = [this, choisir = b->onClick] {
                    const auto avant = processor.role();
                    choisir();
                    if (processor.role() != avant)
                        processor.roleChoisi();
                };
    }
    {
        auto zone = cadre ({ 680, y + ligne + 8, 504, 204 - ligne - 8 }, "Jeu");
        constexpr int libelleJeu = 56;
        groupe = Contenu::voix;
        auto zoneGeste = zone.removeFromTop (ligne);
        libelle (zoneGeste.removeFromLeft (libelleJeu), "Geste");
        boutons (zoneGeste, "geste", { texte ("Frappé"), texte ("Pincé"), texte ("Soufflé"), texte ("Frotté"), "Tenu" }, { 0, 1, 2, 3, 4 },
                 { texte ("Frappé : part d'un coup, s'éteint seul."),
                   texte ("Pincé : part d'un coup, résonne longtemps."),
                   texte ("Soufflé : monte en douceur, tient."),
                   texte ("Frotté : monte lentement, tient plein."),
                   texte ("Tenu : plein tant que la note est tenue, seul le filtre retombe. Le geste de l'acid.") });
        zone.removeFromTop (8);
        auto colonne = zone.removeFromRight (124);
        zone.removeFromRight (m::gap);
        // Durée, Saturation et Accent servent à tous les rôles ; Baffle et Glissé aux voix seulement.
        const auto place = [zone, hautPotard] (int i) {
            const int largeur = 68;
            return juce::Rectangle<int> (zone.getX() + i * (zone.getWidth() - largeur) / 4, zone.getY(), largeur, hautPotard);
        };
        groupe = Contenu::tous;
        potard (place (0), "duree", "Durée", "Étire le geste : court et sec à gauche, long à droite.", " %");
        potard (place (1), "saturation", "Saturation", "Du propre au tordu : le son grossit et gagne des aigus, à niveau à peu près égal.", " %");
        potard (place (4), "accent", "Accent", "La force des notes accentuées (vélocité 100 et plus) : plus fort, filtre plus ouvert et plus vif. En Batterie et en FX : l'écart entre un coup doux et un coup fort.", " %");
        groupe = Contenu::frappes; // chez les voix, ces deux-la sont avec le grave et le bruit
        potard (place (2), "hauteur", "Hauteur", "Accorde tout le kit ou tous les effets, plus grave ou plus aigu.", " dt");
        potard (place (3), "niveau_son", "Niveau", "Le niveau du son, tout au bout. Chaque preset a le sien, pour que tous sonnent aussi fort.", " dB");
        groupe = Contenu::voix;
        potard (place (2), "baffle", "Baffle", "Le haut-parleur d'un ampli, après la saturation : retire le sifflant et l'extrême grave. Avec Saturation, une scie devient une guitare.", " %");
        potard (place (3), "glisse", "Glissé", "Le temps pour passer d'une note à la suivante. À zéro : chaque note repart.", " ms");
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

    // --- Batterie et FX, a la place des sources et des filtres : huit pieces, puis de quoi les essayer.
    groupe = Contenu::frappes;
    {
        const int largeur = (largeurBase - 2 * m::margin - 7 * m::gap) / humus::nombreDePieces;
        for (int i = 0; i < humus::nombreDePieces; ++i)
        {
            auto zone = cadre ({ m::margin + i * (largeur + m::gap), hautSources, largeur, 230 }, "");
            contenu.cadres.getReference (contenu.cadres.size() - 1).piece = i;
            const auto id = [i] (const char* suffixe) { return "p" + juce::String (i + 1) + "_" + suffixe; };
            const auto hauteur = id ("hauteur"), longueur = id ("longueur"), couleur = id ("couleur"), niveau = id ("niveau");
            zone = zone.expanded (6, 0);
            rangee (zone.removeFromTop (hautPotard), {
                { hauteur.toRawUTF8(), "Hauteur", "Accorde la pièce, plus grave ou plus aiguë.", " dt" },
                { longueur.toRawUTF8(), "Longueur", "Plus sèche à gauche, plus longue à droite. Au milieu, comme dans le kit.", " %" } });
            rangee (zone.removeFromTop (hautPotard), {
                { couleur.toRawUTF8(), "Couleur", "Plus sombre à gauche, plus claire à droite. Au milieu, comme dans le kit.", " %" },
                { niveau.toRawUTF8(), "Niveau", "Le niveau de la pièce. Tout en bas, elle se tait.", " dB" } });
        }
        auto zone = cadre ({ m::margin, y + ligne + 8, 652, 204 - ligne - 8 }, "Essayer");
        for (int i = 0; i < humus::nombreDePieces; ++i)
        {
            auto* b = essais.add (new juce::TextButton());
            b->setTooltip (texte ("Fait sonner cette pièce, sans clavier."));
            b->onClick = [this, i] { processor.essai = i; };
            ajouter (*b);
            const int l = (zone.getWidth() - 3 * m::gap) / 4, h = (zone.getHeight() - m::gap) / 2;
            b->setBounds (zone.getX() + (i % 4) * (l + m::gap), zone.getY() + (i / 4) * (h + m::gap), l, h);
        }
    }
    groupe = Contenu::tous;

    y += 204 + m::gap;

    // --- Tout en bas : le mouvement. Trois Ondes, la Pression, et la liste des liens.
    constexpr int hautMouvement = 168, largeurOnde = 222;
    const auto poignee = [this] (juce::Rectangle<int> zone, int source, const char* bulle) {
        auto* pastille = poignees.add (new Poignee (processor, source));
        pastille->setTooltip (texte (bulle));
        contenu.addAndMakeVisible (pastille);
        pastille->setBounds (zone);
    };
    for (int onde = 0; onde < humus::nombreDOndes; ++onde)
    {
        const auto numero = juce::String (onde + 1);
        const auto id = [&numero] (const char* suffixe) { return "o" + numero + "_" + suffixe; };
        auto zone = cadre ({ m::margin + onde * (largeurOnde + m::gap), y, largeurOnde, hautMouvement }, ("Onde " + numero).toRawUTF8());
        auto* forme = formes.add (new ChoixForme (*processor.apvts.getParameter (id ("forme"))));
        contenu.addAndMakeVisible (forme);
        forme->setBounds (zone.removeFromTop (ligne));
        zone.removeFromTop (6);
        const auto zoneVitesse = zone.removeFromLeft (68);
        zone.removeFromLeft (2);
        const auto pas = id ("pas"), hertz = id ("hz");
        auto* auTempo = potard (zoneVitesse, pas.toRawUTF8(), "Vitesse", "La durée d'un tour, calée sur le tempo du morceau.", "");
        auto* libre = potard (zoneVitesse, hertz.toRawUTF8(), "Vitesse", "Le nombre de tours par seconde, sans lien avec le tempo.", " Hz");
        auto* calage = boutons (zone.removeFromTop (ligne), id ("calage").toRawUTF8(), { "Tempo", "Libre" }, { 0, 1 },
                                { texte ("Tempo : un tour dure une valeur de note, et suit la position du morceau."), texte ("Libre : une vitesse en tours par seconde.") });
        const auto montrerVitesse = [auTempo, libre] (int rang) {
            auTempo->setVisible (rang == 0);
            libre->setVisible (rang != 0);
        };
        calage->quandChange = montrerVitesse;
        montrerVitesse (calage->valeur());
        zone.removeFromTop (4);
        boutons (zone.removeFromTop (ligne), id ("depart").toRawUTF8(), { "Continu", "Note" }, { 0, 1 },
                 { texte ("Continu : l'Onde tourne sans s'occuper des notes."), texte ("À la note : l'Onde repart de zéro à chaque note.") });
        zone.removeFromTop (6);
        poignee (zone, onde + 1, "Attrape cette Onde et lâche-la sur un potard : il se met à bouger.");
    }
    {
        const int x = m::margin + humus::nombreDOndes * (largeurOnde + m::gap);
        poignee (cadre ({ x, y, 84, hautMouvement }, "Pression"), humus::sPression,
                 "La pression du clavier après l'attaque (aftertouch). Attrape-la et lâche-la sur un potard : appuyer le fait bouger.");
        zoneLiens = cadre ({ x + 84 + m::gap, y, largeurBase - m::margin - (x + 84 + m::gap), hautMouvement }, "Liens");
        for (int i = 0; i < humus::nombreDeLiens; ++i)
        {
            auto* l = lignes.add (new LigneLien (processor, i));
            l->quandRetire = [this] (int rang) {
                const auto id = "l" + juce::String (rang + 1) + "_";
                poser (id + "source", 0.0f);
                poser (id + "cible", 0.0f);
                poser (id + "dose", 0.0f);
                rafraichir();
            };
            contenu.addChildComponent (l);
        }
    }

    // --- Dans l'en-tete, a droite du nom : le son. En dernier : la grille se pose par-dessus tout le reste.
    {
        auto zone = juce::Rectangle<int> (664, 0, 468, m::header - 1).withSizeKeepingCentre (468, m::row);
        const auto placer = [this, &zone] (juce::TextButton& b, int largeur, const char* bulle, std::function<void()> clic) {
            b.setTooltip (texte (bulle));
            b.onClick = std::move (clic);
            b.setBounds (zone.removeFromLeft (largeur));
            zone.removeFromLeft (4);
            contenu.addAndMakeVisible (b);
        };
        placer (sonAvant, 26, "Le preset précédent (plus lent), pour le même rôle.", [this] { voisin (-1); });
        placer (sonNom, 252, "Le preset et son son pour ce rôle. Un clic ouvre la grille.", [this] {
            grille.setVisible (! grille.isVisible());
            grille.toFront (false);
        });
        placer (sonApres, 26, "Le preset suivant (plus rapide), pour le même rôle.", [this] { voisin (1); });
        placer (revenir, 62, "Avant : rend le son précédent, avec tes retouches. Un second clic revient.", [this] { processor.demanderRetour(); });
        placer (cadenas, 82, "Cadenas fermé (orange) : ton son reste quand Compost change de preset ou quand tu changes de rôle.",
                [this] { lienCadenas->setValueAsCompleteGesture (processor.cadenasFerme() ? 0.0f : 1.0f); });
        lienCadenas = std::make_unique<juce::ParameterAttachment> (*processor.apvts.getParameter ("cadenas"),
                                                                   [this] (float v) { cadenas.setToggleState (v > 0.5f, juce::dontSendNotification); });
        lienCadenas->sendInitialUpdate();
        contenu.addChildComponent (grille);
        grille.setBounds (m::margin, m::header + 4, largeurBase - 2 * m::margin, hauteurDeGrille());
        annonceMontree = processor.numeroAnnonce; // ce qui s'est dit fenetre fermee n'est plus une nouvelle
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
    rafraichir();
    startTimerHz (30);
}

void PluginEditor::poser (const juce::String& id, float valeur)
{
    if (auto* parametre = processor.apvts.getParameter (id))
    {
        parametre->beginChangeGesture();
        parametre->setValueNotifyingHost (parametre->convertTo0to1 (valeur));
        parametre->endChangeGesture();
    }
}

void PluginEditor::dire (const juce::String& message)
{
    contenu.aide = message;
    resteMessage = 180; // six secondes
    contenu.repaint (contenu.getLocalBounds().removeFromBottom (m::footer));
}

/** Une source lachee sur un potard : un lien nait dans la premiere place libre, a 25 %. */
void PluginEditor::lier (int source, int cible)
{
    const auto r = processor.lireReglages();
    int libre = -1;
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto& l = r.liens[(size_t) i];
        if (l.source == source && l.cible == cible)
        {
            dire (nomDe (source) + texte (" fait déjà bouger ") + texte (infoCible (cible).nom) + texte (" : sa dose se règle dans Liens."));
            return;
        }
        if (l.source == humus::sAucune && libre < 0)
            libre = i;
    }
    if (libre < 0)
    {
        dire (texte ("Huit liens au plus : retires-en un avec sa croix, dans Liens."));
        return;
    }
    const auto id = "l" + juce::String (libre + 1) + "_";
    poser (id + "cible", (float) cible);
    poser (id + "dose", 25.0f);
    poser (id + "source", (float) source);
    dire (r.mouvement <= 0.0f ? texte ("Lien créé, mais la macro Mouvement est à zéro : monte-la pour l'entendre.")
                              : nomDe (source) + " fait bouger " + texte (infoCible (cible).nom) + texte (" : règle sa dose dans Liens."));
    rafraichir();
}

void PluginEditor::voisin (int sens)
{
    // Du plus lent au plus rapide, comme dans la grille ; au bout, on repart de l'autre cote.
    const auto cle = [] (int n) { return std::pair (humus::preset (n).tempo, n); };
    const int courant = processor.sonVoulu();
    const int depart = courant >= 0 ? humus::sonsDUsine()[(size_t) courant].preset : 0;
    int voulu = 0, bout = 0;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
    {
        const auto avant = [&] (int a, int b) { return b == 0 || (sens > 0 ? cle (a) < cle (b) : cle (a) > cle (b)); };
        if (avant (n, bout))
            bout = n; // sans son pose : « suivant » commence au plus lent, « precedent » au plus rapide
        if (depart != 0 && (sens > 0 ? cle (n) > cle (depart) : cle (n) < cle (depart)) && avant (n, voulu))
            voulu = n;
    }
    processor.demanderSon (rangPourLeRole (processor, voulu != 0 ? voulu : bout));
}

void PluginEditor::rafraichirSon()
{
    if (processor.numeroAnnonce != annonceMontree)
    {
        annonceMontree = processor.numeroAnnonce;
        dire (processor.annonce);
    }
    if (--ticsSon > 0)
        return;
    ticsSon = 4; // sept fois par seconde suffisent
    const int courant = processor.sonCourant();
    juce::String nom ("Choisir un preset");
    if (courant >= 0)
        nom = texte (humus::preset (humus::sonsDUsine()[(size_t) courant].preset).nom); // le nom du son se lit dans la grille
    if (processor.sonModifie())
        nom << texte (" (modifié)");
    sonNom.setButtonText (nom);
    sonNom.setToggleState (grille.isVisible(), juce::dontSendNotification);
    revenir.setEnabled (processor.peutRevenir());
    grille.rafraichir();
}

void PluginEditor::rafraichir()
{
    montrerLeRole();
    rafraichirSon();
    if (resteMessage > 0 && --resteMessage == 0)
    {
        contenu.aide = aideDeBase;
        contenu.repaint (contenu.getLocalBounds().removeFromBottom (m::footer));
    }

    const auto r = processor.lireReglages();
    const float mouvement = juce::jlimit (0.0f, 1.0f, r.mouvement);
    for (auto* p : potards)
    {
        if (p->cible == humus::cAucune)
            continue;
        juce::Array<PotardMobile::Anneau> anneaux;
        for (const auto& l : r.liens)
            if (l.cible == p->cible && l.source > humus::sAucune && l.source < humus::nombreDeSources)
            {
                const float d = l.dose * mouvement;
                // Une Onde va des deux cotes, la Pression d'un seul.
                anneaux.add (l.source == humus::sPression ? PotardMobile::Anneau { l.source, juce::jmin (0.0f, d), juce::jmax (0.0f, d) }
                                                          : PotardMobile::Anneau { l.source, -std::abs (d), std::abs (d) });
            }
        p->montrer (anneaux, processor.mouvements[(size_t) p->cible].load (std::memory_order_relaxed));
    }

    // Les liens, serres dans l'ordre : quatre par colonne.
    int montres = 0;
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto& l = r.liens[(size_t) i];
        // Un lien d'une version plus recente se montre aussi (« Inconnu ») : il tient une place, on doit pouvoir le retirer.
        const bool pris = l.source != humus::sAucune;
        lignes[i]->setVisible (pris);
        if (! pris)
            continue;
        const int colonne = (zoneLiens.getWidth() - m::gap) / 2;
        lignes[i]->montrer (l.source, l.cible);
        lignes[i]->setBounds (zoneLiens.getX() + (montres / 4) * (colonne + m::gap), zoneLiens.getY() + (montres % 4) * 30, colonne, 28);
        ++montres;
    }
    if (montres != liensMontres)
    {
        liensMontres = montres;
        contenu.aucunLien = montres == 0 ? zoneLiens : juce::Rectangle<int>();
        contenu.repaint (zoneLiens);
    }
    for (auto* p : poignees)
        p->repaint();
}

void PluginEditor::dragOperationStarted (const juce::DragAndDropTarget::SourceDetails& d)
{
    if (sourceDe (d) != 0)
        for (auto* p : potards)
            p->attendre (true);
}

void PluginEditor::dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&)
{
    for (auto* p : potards)
        p->attendre (false);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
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
