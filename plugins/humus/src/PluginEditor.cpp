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

/** Les sources se distinguent par leur numero, pas par une couleur : les couleurs vives disent le role (droz::ui, role). */
void dessinerPastille (juce::Graphics& g, juce::Point<float> centre, int source, float rayon)
{
    g.setColour (couleurs::text);
    g.fillEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f).withCentre (centre));
    g.setColour (couleurs::background);
    g.setFont (droz::ui::body (rayon * 2.0f));
    g.drawText (source == humus::sPression ? juce::String ("P") : juce::String (source), juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f).withCentre (centre),
                juce::Justification::centred, false);
}

/** La couleur d'un role : celle de sa voix dans Compost. Libre n'est pas une voix : blanc casse. */
juce::Colour couleurDuRole (humus::Role role)
{
    using R = droz::ui::colours::Role;
    switch (role)
    {
        case humus::Role::basse: return couleurs::role (R::basse);
        case humus::Role::accords: return couleurs::role (R::accords);
        case humus::Role::arpege: return couleurs::role (R::arpege);
        case humus::Role::melodie: return couleurs::role (R::melodie);
        case humus::Role::nappe: return couleurs::role (R::nappe);
        case humus::Role::contrechant: return couleurs::role (R::contrechant);
        case humus::Role::batterie: return couleurs::role (R::batterie);
        case humus::Role::fx: return couleurs::role (R::fx);
        case humus::Role::libre: break;
    }
    return couleurs::text;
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

void CourbeOnde::paint (juce::Graphics& g)
{
    auto r = processor.lireReglages();
    bouger (r, processor);
    const auto& c = couche == 0 ? r.a : r.b;
    const auto zone = getLocalBounds().toFloat().reduced (1.0f, 2.0f);
    constexpr int points = 240;
    float periode[points / 2];
    humus::Moteur::dessinerOnde (c.moteur, c.forme + r.timbre - 0.5f, periode, points / 2);
    juce::Path onde;
    for (int i = 0; i <= points; ++i)
    {
        const float x = zone.getX() + zone.getWidth() * (float) i / (float) points;
        const float y = zone.getCentreY() - juce::jlimit (-1.0f, 1.0f, periode[i % (points / 2)] * 0.8f) * zone.getHeight() * 0.5f;
        if (i == 0)
            onde.startNewSubPath (x, y);
        else
            onde.lineTo (x, y);
    }
    g.setColour (couleurs::text.withAlpha (c.niveau <= 0.0f ? 0.25f : 0.45f + 0.55f * std::sqrt (c.niveau)));
    g.strokePath (onde, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));
}

void CourbeFiltre::paint (juce::Graphics& g)
{
    auto r = processor.lireReglages();
    bouger (r, processor);
    const auto& f = filtre == 0 ? r.f1 : r.f2;
    const auto area = getLocalBounds().toFloat().reduced (1.0f, 2.0f);
    const auto xDe = [&] (float frequence) { return area.getX() + area.getWidth() * std::log (frequence / 20.0f) / std::log (1000.0f); };
    const auto yDe = [&] (float gain) {
        const float db = juce::jlimit (-24.0f, 18.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return area.getBottom() - area.getHeight() * (db + 24.0f) / 42.0f;
    };
    // La place du role : au-dessus de la basse, ce qui est sous 100 Hz est laisse a la basse.
    if (humus::laisseLeBas (r.role))
    {
        g.setColour (couleurs::panel);
        g.fillRect (area.withRight (xDe (100.0f)));
    }
    const auto courbe = [&] (float coupure) {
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
    const bool sert = filtre == 0 || r.routage != humus::Routage::seul;
    const float coupure = juce::jlimit (20.0f, 20000.0f, f.coupure * std::exp2 ((r.eclat - 0.5f) * 8.0f));
    if (filtre == 0)
    {
        g.setColour (couleurs::line);
        g.strokePath (courbe (juce::jlimit (20.0f, 20000.0f, coupure * std::exp2 (7.0f * f.balayage * (0.4f + 0.6f * r.energie)))), juce::PathStrokeType (1.6f));
    }
    g.setColour (couleurs::text.withAlpha (sert ? 1.0f : 0.25f));
    g.strokePath (courbe (coupure), juce::PathStrokeType (1.6f));
    if (! sert)
        return;
    const float cible = juce::jlimit (0.0f, 1.0f, processor.niveauSortie.load (std::memory_order_relaxed) * 2.0f);
    niveau = cible > niveau ? cible : niveau * 0.8f;
    const float rayon = 3.0f + 3.5f * niveau;
    g.setColour (couleurs::accent);
    g.fillEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f).withCentre ({ xDe (coupure), yDe (gainDuFiltre (f.type, coupure, coupure, f.resonance)) }));
}

void ToucheDePiece::rafraichir()
{
    const auto n = processor.frappees[(size_t) piece].load (std::memory_order_relaxed);
    const float suite = n != vues ? 1.0f : (lueur < 0.02f ? 0.0f : lueur * 0.86f);
    vues = n;
    if (! juce::exactlyEqual (suite, lueur))
        repaint();
    lueur = suite;
}

void ToucheDePiece::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, survol, appui);
    auto zone = getLocalBounds().toFloat();
    g.setColour (couleurs::line.interpolatedWith (couleurs::accent, lueur));
    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ zone.getX() + 11.0f, zone.getCentreY() }));
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (13.5f));
    g.drawText (getButtonText(), zone.withTrimmedLeft (21.0f), juce::Justification::centredLeft, true);
}

void TemoinPompe::rafraichir()
{
    const float o = processor.ouverturePompe.load (std::memory_order_relaxed);
    const bool pompe = processor.lireCanopee (processor.lireReglages()).pompe.dose > 0.0f, temps = processor.apvts.getRawParameterValue ("pompe_sur")->load() > 0.5f;
    const int source = ! pompe ? 0 : temps ? 3 : 4 + processor.sourceDuKick.load (std::memory_order_relaxed);
    if (source == montre && std::abs (o - ouverture) < 0.005f)
        return;
    montre = source;
    ouverture = o;
    repaint();
}

void TemoinPompe::paint (juce::Graphics& g)
{
    static const char* const noms[] = { "", "", "", "la mesure", "pas de kick", "Compost", "Drum Seq.", "Humus" };
    if (montre <= 0)
        return;
    auto zone = getLocalBounds().toFloat();
    g.setColour (couleurs::line.interpolatedWith (couleurs::accent, juce::jlimit (0.0f, 1.0f, (1.0f - ouverture) * 1.5f)));
    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ zone.getRight() - 5.0f, zone.getCentreY() }));
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (11.5f));
    g.drawText (noms[juce::jlimit (0, 7, montre)], zone.withTrimmedRight (14.0f), juce::Justification::centredRight, false);
}

//==============================================================================
namespace
{
constexpr int premierDeFamille[3] = { 0, 1, 5 }, nombreDansFamille[3] = { 1, 4, 3 };
int rangDe (float valeur, int nombre) { return juce::jlimit (0, nombre - 1, juce::roundToInt (valeur)); }
int familleDe (int rang) { return rang <= 0 ? 0 : (rang <= 4 ? 1 : 2); }
}

ChoixKick::ChoixKick (juce::RangedAudioParameter& p)
    : lien (p, [this] (float v) { montrer (juce::roundToInt (v)); })
{
    const auto aller = [this] (int pas) { lien.setValueAsCompleteGesture ((float) ((courante + pas + humus::nombreDeSaveurs) % humus::nombreDeSaveurs)); };
    avant.onClick = [aller] { aller (-1); };
    apres.onClick = [aller] { aller (1); };
    nom.onClick = [this] { lien.setValueAsCompleteGesture (0.0f); };
    avant.setTooltip (texte ("Le kick d'avant."));
    apres.setTooltip (texte ("Le kick suivant : douze saveurs de tekno, kick et basse d'un seul bloc, puis une par style psy, techno et house, courtes."));
    for (auto* b : { &avant, &nom, &apres })
        addAndMakeVisible (b);
    lien.sendInitialUpdate();
}

void ChoixKick::montrer (int rang)
{
    courante = juce::jlimit (0, humus::nombreDeSaveurs - 1, rang);
    const auto& s = humus::saveursKick[(size_t) courante];
    nom.setButtonText (texte (s.nom));
    nom.setToggleState (courante > 0, juce::dontSendNotification);
    nom.setTooltip (texte (s.bulle) + (courante > 0 ? texte (" Un clic revient au kick du kit.") : juce::String()));
}

void ChoixKick::resized()
{
    auto zone = getLocalBounds();
    avant.setBounds (zone.removeFromLeft (24));
    apres.setBounds (zone.removeFromRight (24));
    nom.setBounds (zone.reduced (4, 0));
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
    g.drawText (texte ("Scie, carré, impulsion : Forme passe de l'un à l'autre."),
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
    auto zone = getLocalBounds().toFloat();
    g.setColour (isMouseOverOrDragging() ? couleurs::line : couleurs::panel);
    g.fillRoundedRectangle (zone, m::corner);
    dessinerPastille (g, { zone.getX() + 13.0f, source == humus::sPression ? zone.getBottom() - 13.0f : zone.getCentreY() }, source, 6.5f);
    const float valeur = processor.sources[(size_t) source].load (std::memory_order_relaxed);
    if (source == humus::sPression)
    {
        // Une jauge : la pression du moment, en brins de plus en plus hauts.
        constexpr int brins = 22;
        const auto place = zone.reduced (10.0f, 10.0f).withTrimmedLeft (18.0f);
        for (int i = 0; i < brins; ++i)
        {
            const float part = (float) i / (float) (brins - 1);
            const float h = place.getHeight() * (0.08f + 0.92f * std::pow (part, 1.4f));
            g.setColour (valeur > 0.001f && part <= valeur ? couleurs::text : couleurs::line);
            g.fillRect (place.getX() + place.getWidth() * (float) i / (float) brins, place.getBottom() - h, 3.0f, h);
        }
        return;
    }
    // La forme sur quelques tours, et le niveau du moment sur le bord droit.
    zone = zone.withTrimmedLeft (26.0f).reduced (4.0f, 8.0f);
    const auto forme = processor.lireReglages().ondes[(size_t) (source - 1)].forme;
    g.setColour (couleurs::dim);
    g.strokePath (traceDOnde (forme, zone.withTrimmedRight (12.0f), forme == humus::FormeOnde::hasard || forme == humus::FormeOnde::derive ? 6 : 2, source - 1), juce::PathStrokeType (1.6f));
    g.setColour (couleurs::text);
    g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ zone.getRight() - 4.0f, zone.getCentreY() - juce::jlimit (-1.0f, 1.0f, valeur) * zone.getHeight() * 0.5f }));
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
            g.setColour (couleurs::text);
            g.fillRoundedRectangle (0.0f, 0.0f, 88.0f, 24.0f, m::corner);
            g.setColour (couleurs::background);
            g.setFont (droz::ui::policeLibelle (10.0f));
            g.drawText (droz::ui::libelle (nomDe (source)), 0, 0, 88, 24, juce::Justification::centred, false);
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
        g.setColour (couleurs::text.withAlpha (0.75f));
        g.strokePath (p, juce::PathStrokeType (m::stroke));
        // La pastille au bout de l'anneau dit quelle source fait bouger le reglage.
        const float bout = angleDe (position + a.haut);
        dessinerPastille (g, { centre.x + r * std::sin (bout), centre.y - r * std::cos (bout) }, a.source, 4.5f);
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
    dessinerPastille (g, zone.removeFromLeft (14).toFloat().getCentre(), source, 5.0f);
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
    g.setColour (getToggleState() || appui ? couleurs::surChoix : couleurs::dim);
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
        // Un clic pose le son du preset ; encore un clic sur le preset deja la : sa variante suivante.
        c->onClick = [this, numero]
        {
            const int voulu = processor.sonVoulu(), depart = rangPourLeRole (processor, numero);
            const auto& tous = humus::sonsDUsine();
            const auto role = tous[(size_t) depart].role;
            const bool deja = voulu >= 0 && tous[(size_t) voulu].preset == numero && tous[(size_t) voulu].role == role;
            const int n = humus::nombreDeVariantes (numero, role);
            processor.demanderSon (deja && n > 1 ? humus::rangDuSon (numero, role, tous[(size_t) voulu].variante % n + 1) : depart);
        };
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
        int rang = rangPourLeRole (processor, i + 1);
        const auto& tous = humus::sonsDUsine();
        const auto leRole = tous[(size_t) rang].role;
        const bool ici = courant >= 0 && tous[(size_t) courant].preset == i + 1 && tous[(size_t) courant].role == leRole;
        if (ici)
            rang = courant;
        const auto nom = texte (tous[(size_t) rang].nom);
        const int variantes = humus::nombreDeVariantes (i + 1, leRole);
        cases[i]->son = variantes > 1 ? nom + "  " + juce::String (tous[(size_t) rang].variante) + "/" + juce::String (variantes) : nom;
        cases[i]->setTooltip (cases[i]->preset + " : " + nom + texte (". Un clic le pose ; « Avant » rend le son précédent.")
                              + (variantes > 1 ? " " + juce::String (variantes) + texte (" sons pour cette voix : clique encore pour le suivant.") : juce::String()));
        cases[i]->setToggleState (ici, juce::dontSendNotification);
    }
    repaint();
}

void GrilleSons::Case::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, survol, appui);
    const bool allume = getToggleState() || appui;
    auto zone = getLocalBounds().reduced (10, 4);
    auto haut = zone.removeFromTop (17);
    g.setColour (allume ? couleurs::surChoix : couleurs::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (juce::String (tempo), haut.removeFromRight (26), juce::Justification::centredRight, false);
    g.drawText (son, zone, juce::Justification::centredLeft, true);
    g.setColour (allume ? couleurs::surChoix : couleurs::text);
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
    g.setFont (droz::ui::body (15.0f));
    g.drawText (droz::ui::libelle (texte (roles[juce::jlimit (0, humus::nombreDeRoles - 1, roleMontre)])), titre, juce::Justification::centredLeft, false);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (texte ("Les presets de Compost, avec leur tempo. Compost choisit ici quand il change de preset ; cadenas fermé, ton son reste."), titre.withTrimmedLeft (290).withTrimmedRight (90),
                juce::Justification::centredLeft, true);
    g.setFont (droz::ui::policeLibelle (9.0f));
    for (int c = 0; c < colonnesDeGrille; ++c)
    {
        auto nom = texte (humus::nomDeFamille (std::min (c, derniereFamille)));
        if (c >= derniereFamille)
            nom << (c == derniereFamille ? texte (", jusqu'à ") : texte (", au-dessus de ")) << tempoDeCoupure;
        g.drawText (droz::ui::libelle (nom), colonneDeGrille (getLocalBounds(), c).removeFromTop (hautFamille - 4),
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
namespace
{
/** Les roles dans l'ordre de Compost, tel que les boutons les montrent. */
constexpr std::array<humus::Role, humus::nombreDeRoles> rolesMontres = { humus::Role::basse, humus::Role::accords, humus::Role::arpege, humus::Role::melodie, humus::Role::nappe,
                                                                         humus::Role::contrechant, humus::Role::batterie, humus::Role::fx, humus::Role::libre };
}

void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte ("Humus"), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, aide);
    g.setColour (couleurs::line.withAlpha (0.7f));
    for (const auto& f : filets)
        if (f.groupe == tous || f.groupe == montre)
            g.fillRect (f.x, f.y, f.largeur, 1);
    for (const auto& l : libelles)
    {
        if ((l.groupe == voix || l.groupe == frappes) && l.groupe != montre)
            continue;
        g.setColour ((l.titre ? couleurs::text : couleurs::dim).withMultipliedAlpha (l.groupe == estompe && montre == frappes ? 0.35f : 1.0f));
        g.setFont (droz::ui::body (l.titre ? 13.5f : 11.5f));
        g.drawText (l.texte, l.zone, juce::Justification::centredLeft, true);
    }
    g.setFont (droz::ui::body (11.5f));
    for (const auto& place : placesLibres)
    {
        g.setColour (couleurs::line);
        g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ (float) place.getX() + 7.0f, (float) place.getCentreY() }), 1.4f);
        g.setColour (couleurs::dim.withAlpha (0.55f));
        g.drawText ("libre", place.withTrimmedLeft (18), juce::Justification::centredLeft, false);
    }
    // La couleur de chaque role, la meme que sa voix dans Compost : un trait sous son bouton, epais sous le role choisi.
    if (roles == nullptr)
        return;
    for (int i = 0; i < juce::jmin (humus::nombreDeRoles, roles->getNumChildComponents()); ++i)
        if (auto* b = dynamic_cast<juce::Button*> (roles->getChildComponent (i)))
        {
            const auto zone = b->getBounds() + roles->getPosition();
            const bool choisi = rolesMontres[(size_t) i] == role;
            g.setColour (couleurDuRole (rolesMontres[(size_t) i]).withAlpha (choisi ? 1.0f : 0.6f));
            g.fillRect (zone.withTop (zone.getBottom() + 2).withHeight (choisi ? 4 : 2));
        }
}

void PluginEditor::ajouter (juce::Component& c)
{
    contenu.addAndMakeVisible (c);
    if (groupe == Contenu::voix)
        groupeVoix.add (&c);
    else if (groupe == Contenu::frappes)
        groupeFrappes.add (&c);
    else if (groupe == Contenu::estompe)
        groupeEstompe.add (&c);
}

/** Les roles Batterie et FX n'ont ni couches ni filtres : les huit pieces prennent leur place, sur le meme ecran. */
void PluginEditor::montrerLeRole()
{
    const auto role = processor.role();
    if (role == roleMontre)
        return;
    const bool frappes = PluginProcessor::joueDesFrappes (role);
    roleMontre = role;
    contenu.role = role;
    contenu.montre = frappes ? Contenu::frappes : Contenu::voix;
    for (auto* c : groupeVoix)
        c->setVisible (! frappes);
    for (auto* c : groupeFrappes)
        c->setVisible (frappes);
    for (auto* c : groupeEstompe)
        c->setAlpha (frappes ? 0.35f : 1.0f);
    for (int i = 0; i < essais.size(); ++i)
        essais[i]->setButtonText (texte (nomDePiece (role, i)));
    const bool batterie = role == humus::Role::batterie;
    choixKick->setVisible (batterie);
    essais[0]->setSize (batterie ? choixKick->getX() - 8 - essais[0]->getX() : choixKick->getRight() - essais[0]->getX(), essais[0]->getHeight());
    contenu.repaint();
}

PluginEditor::Potard* PluginEditor::potard (juce::Rectangle<int> zone, const char* id, const char* nom, const char* bulle, const char* suffixe)
{
    auto* p = potards.add (new Potard (texte (nom), texte (bulle), texte (suffixe), cibleDe (id)));
    p->quandLache = [this] (int source, int cible) { lier (source, cible); };
    ajouter (*p);
    p->setBounds (zone);
    liensPotards.add (new LienPotard (processor.apvts, id, p->slider));
    // « 50 % » plutot que « 50.0 % », « 2000 Hz » plutot que « 2.00 k Hz ». La saisie passe toujours par le parametre.
    if (auto lire = p->slider.textFromValueFunction)
        p->slider.textFromValueFunction = [lire, hertz = texte (suffixe) == " Hz"] (double v) {
            if (hertz && v >= 1000.0)
                return juce::String (juce::roundToInt (v));
            const auto t = lire (v);
            return t.containsOnly ("-0123456789.") && t.containsChar ('.') ? t.trimCharactersAtEnd ("0").trimCharactersAtEnd (".") : t;
        };
    p->slider.updateText();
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

void PluginEditor::libelle (juce::Rectangle<int> zone, const char* nom, bool titre)
{
    contenu.libelles.add ({ zone, texte (nom), titre, groupe });
}

void PluginEditor::rangee (juce::Rectangle<int> zone, int largeur, bool envers, std::initializer_list<Reglage> reglages, juce::Array<juce::Component*>* liste)
{
    const int nombre = (int) reglages.size();
    const float pas = (float) zone.getWidth() / (float) nombre;
    int i = 0;
    for (const auto& r : reglages)
    {
        const int rang = envers ? nombre - 1 - i : i;
        auto* p = potard ({ zone.getX() + juce::roundToInt (pas * ((float) rang + 0.5f)) - largeur / 2, zone.getY(), largeur, zone.getHeight() }, r.id, r.nom, r.bulle, r.suffixe);
        if (liste != nullptr)
            liste->add (p);
        ++i;
    }
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      plante (p),
      grille (p)
{
    addAndMakeVisible (contenu);
    contenu.addAndMakeVisible (plante);
    contenu.setSize (largeurBase, hauteurBase);

    // Un seul ecran, sans onglet ni liste, en miroir autour de la plante : tout se lit de haut en bas, dans le sens du
    // signal. A gauche la couche A, le grave et le filtre 1 ; a droite la couche B, le bruit et le filtre 2. Autour des
    // feuilles, les huit macros que Compost pilote ; autour de la tige, le jeu et les liens. Chaque choix est une rangee
    // de boutons, dans le meme ordre des deux cotes ; seuls les potards sont en miroir. Aux deux bords, les effets.
    aideDeBase = texte ("Pour faire bouger un réglage : attrape une Onde ou la Pression et lâche-la sur un potard. Double-clic sur un potard : valeur par défaut.");
    contenu.aide = aideDeBase;

    constexpr int ligne = m::row;     // une rangee de boutons
    constexpr int colonne = 364;      // largeur d'une colonne
    constexpr int largeurLibelle = 64;
    const auto bord = [] (int cote) { return cote == 0 ? largeurEffets + m::margin : largeurBase - largeurEffets - m::margin - colonne; };
    plante.setBounds (largeurEffets + 440, 86, 320, 768);

    // --- En haut : le role, d'un bord a l'autre.
    {
        auto* roles = boutons ({ m::margin, 52, largeurBase - 2 * m::margin, ligne }, "role",
                 { "Basse", "Accords", texte ("Arpège"), texte ("Mélodie"), "Nappe", "Contrechant", "Batterie", "FX", "Libre" }, { 0, 4, 5, 2, 3, 6, 7, 8, 1 },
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
        contenu.roles = roles;
    }

    // --- Autour des feuilles : les macros. A gauche le geste, a droite l'ampleur.
    {
        static constexpr Reglage macros[2][4] = {
            {
        { "m_energie", "Énergie", "De joué doucement à joué fort : plus fort, plus saturé, le filtre s'ouvre plus à chaque note. Suit CC 1.", " %" },
        { "m_souffle", "Souffle", "Comme le souffle dans un instrument à vent : à zéro, silence ; en montant, le son arrive et s'éclaircit. Suit CC 11.", " %" },
        { "m_eclat", "Éclat", "Du sourd au brillant : les filtres se ferment à gauche, s'ouvrent à droite. Au milieu, le son tel qu'il est réglé. Suit CC 74.", " %" },
        { "m_timbre", "Timbre", "Déplace la Forme des deux couches : autre onde, autre couleur. Au milieu, le son tel qu'il est réglé. Suit CC 71.", " %" } },
            {
        { "m_epaisseur", "Épaisseur", "Ajoute de l'épaisseur aux deux couches : le son s'élargit et bat.", " %" },
        { "m_mouvement", "Mouvement", "La dose générale du mouvement : à zéro le son est immobile, à 100 % chaque lien bouge de toute sa dose. Sans lien, rien ne change.", " %" },
        { "m_espace", "Espace", "La largeur : à zéro tout est au centre, à 100 % les côtés sont deux fois plus présents. Dose aussi le saule et le séquoia : aucune queue à zéro, le double à fond.", " %" },
        { "volume", "Volume", "Niveau de sortie. Suit CC 7.", " dB" } },
        };
        for (int cote = 0; cote < 2; ++cote)
            for (int i = 0; i < 4; ++i)
            {
                const auto& r = macros[cote][i];
                potard ({ largeurEffets + (cote == 0 ? 392 : 724), 88 + 112 * i, 84, 100 }, r.id, r.nom, r.bulle, r.suffixe);
            }
    }

    // --- Les colonnes : une couche de chaque cote, puis ce qui s'ajoute (grave a gauche, bruit a droite).
    groupe = Contenu::voix;
    for (int couche = 0; couche < 2; ++couche)
    {
        const int x = bord (couche);
        const auto id = [couche] (const char* suffixe) { return juce::String (couche == 0 ? "a_" : "b_") + suffixe; };
        libelle ({ x, 90, 80, 20 }, couche == 0 ? "Couche A" : "Couche B", true);
        auto* onde = courbesOndes.add (new CourbeOnde (processor, couche));
        ajouter (*onde);
        onde->setBounds (x + 84, 86, colonne - 84, 28);

        auto* moteur = moteurs.add (new ChoixMoteur (*processor.apvts.getParameter (id ("moteur"))));
        moteur->retraitFamilles = largeurLibelle;
        ajouter (*moteur);
        moteur->setBounds (x, 118, colonne, 2 * ChoixMoteur::hauteurLigne + ChoixMoteur::ecart);
        libelle ({ x, 118, largeurLibelle, ligne }, "Moteur");

        const auto forme = id ("forme"), epaisseur = id ("epaisseur"), niveau = id ("niveau"), accord = id ("accord"), fin = id ("fin");
        rangee ({ x, 176, colonne, 88 }, 72, couche == 1, {
            { fin.toRawUTF8(), "Fin", "Décale très légèrement la hauteur : deux couches un peu fausses entre elles battent.", " ct" },
            { accord.toRawUTF8(), "Accord", "Décale la couche par demi-tons : 7 pour une quinte, 12 pour une octave.", " dt" },
            { epaisseur.toRawUTF8(), "Épaisseur", "À zéro, un seul oscillateur. En montant, sept oscillateurs se désaccordent : le son s'élargit et bat.", " %" },
            { forme.toRawUTF8(), "Forme", "Analogique : de la scie au carré à 50 %, puis à l'impulsion. Table : d'une onde à l'autre. FM : du son pur au son très riche.", " %" },
            { niveau.toRawUTF8(), "Niveau", couche == 0 ? "Le niveau de la couche. À zéro elle est éteinte et ne coûte rien."
                                                         : "Le niveau de la couche B, à zéro au départ. Monte-le, puis décale-la (Octave, Accord, Fin) pour épaissir ou faire un accord.", " %" } });
        libelle ({ x, 270, largeurLibelle, ligne }, "Octave");
        boutons ({ x + largeurLibelle, 270, colonne - largeurLibelle, ligne }, id ("octave").toRawUTF8(), { "-2", "-1", "0", "+1", "+2" }, { 0, 1, 2, 3, 4 },
                 { texte ("La couche jouée une ou deux octaves plus bas ou plus haut.") });
        filet (x, 302, colonne);
        filet (x, 402, colonne);
    }
    {
        // Des deux cotes : deux rangees de boutons vers le bord, deux potards vers la plante.
        const int g = bord (0), d = bord (1);
        libelle ({ g, 324, largeurLibelle, ligne }, "Grave");
        boutons ({ g + largeurLibelle, 324, 140, ligne }, "grave_octave", { "-1 oct.", "-2 oct." }, { 0, 1 },
                 { texte ("Le grave sonne une octave sous la note."), texte ("Le grave sonne deux octaves sous la note.") });
        libelle ({ g, 354, largeurLibelle, ligne }, "Son");
        boutons ({ g + largeurLibelle, 354, 140, ligne }, "grave_forme", { "Pur", texte ("Carré") }, { 0, 1 },
                 { texte ("Son pur : rond, discret."), texte ("Carré : plus présent, s'entend sur de petites enceintes.") });
        rangee ({ g + 212, 308, 152, 88 }, 72, false, {
            { "hauteur", "Hauteur", "Décale tout le son. Glisse une Onde dessus : rapide et à petite dose, c'est un vibrato ; une Rampe, une chute ou une montée.", " dt" },
            { "grave", "Grave", "Le niveau du son grave ajouté sous la note. Il reste au centre.", " %" } });
        rangee ({ d, 308, 152, 88 }, 72, false, {
            { "bruit", "Bruit", "Le niveau du souffle ajouté au son.", " %" },
            { "bruit_couleur", "Couleur", "La couleur du bruit : sombre à gauche (un grondement), clair à droite (un chuintement).", " %" } });
        libelle ({ d + 160, 324, largeurLibelle, ligne }, "Glisser");
        boutons ({ d + 160 + largeurLibelle, 324, 140, ligne }, "glisse_mode", { texte ("Liées"), "Toujours" }, { 0, 1 },
                 { texte ("Notes liées : seulement quand deux notes se chevauchent (le slide d'une 303)."),
                   texte ("Toujours : chaque note glisse depuis la précédente.") });
        libelle ({ d + 160, 354, largeurLibelle, ligne }, "Départ");
        boutons ({ d + 160 + largeurLibelle, 354, 140, ligne }, "a_phase", { texte ("Zéro"), "Libre" }, { 0, 1 },
                 { texte ("Remis à zéro : chaque note a la même attaque (pour une basse)."),
                   texte ("Libre : chaque note part ailleurs dans l'onde.") });
    }

    // --- Un filtre de chaque cote.
    for (int filtre = 0; filtre < 2; ++filtre)
    {
        const int x = bord (filtre);
        const auto id = [filtre] (const char* suffixe) { return juce::String (filtre == 0 ? "f1_" : "f2_") + suffixe; };
        libelle ({ x, 414, 80, 20 }, filtre == 0 ? "Filtre 1" : "Filtre 2", true);
        auto* courbe = courbesFiltres.add (new CourbeFiltre (processor, filtre));
        ajouter (*courbe);
        courbe->setBounds (x + 84, 408, colonne - 84, 36);
        auto* type = boutons ({ x, 450, colonne, ligne }, id ("type").toRawUTF8(), { texte ("Échelle"), "Passe-bas", "Bande", "Passe-haut" }, { 0, 1, 2, 3 },
                              { texte ("Échelle 24 dB : sature et grogne, le filtre de l'acid."),
                                texte ("Passe-bas 12 dB : propre, garde le grave et retire l'aigu."),
                                texte ("Passe-bande : ne garde que le milieu, autour de la coupure."),
                                texte ("Passe-haut : retire le grave, garde l'aigu.") });
        const auto coupure = id ("coupure"), resonance = id ("resonance"), env = id ("env"), suivi = id ("suivi");
        juce::Array<juce::Component*>* liste = filtre == 1 ? &filtre2 : nullptr;
        rangee ({ x, 480, colonne, 88 }, 80, filtre == 1, {
            { suivi.toRawUTF8(), "Suivi", "Le filtre s'ouvre avec la hauteur de la note. À 100 %, chaque note a la même couleur.", " %" },
            { env.toRawUTF8(), "Balayage", "De combien le filtre s'ouvre à chaque note avant de retomber.", " %" },
            { resonance.toRawUTF8(), "Résonance", "Le filtre chante à sa coupure. Tout en haut, le filtre en échelle siffle seul.", " %" },
            { coupure.toRawUTF8(), "Coupure", "Le son s'ouvre (clair) ou se ferme (sourd).", " Hz" } }, liste);
        if (filtre == 1)
            filtre2.add (type);
    }

    // --- Batterie et FX, a la place des couches et des filtres : huit pieces, quatre de chaque cote.
    groupe = Contenu::frappes;
    for (int i = 0; i < humus::nombreDePieces; ++i)
    {
        const int x = bord (i / 4), y = 90 + (i % 4) * 122;
        auto* touche = essais.add (new ToucheDePiece (processor, i));
        touche->setTooltip (texte ("Un clic fait sonner cette pièce, sans clavier. Elle s'allume à chaque frappe."));
        touche->onClick = [this, i] { processor.essai = i; };
        ajouter (*touche);
        touche->setBounds (x, y, colonne, 22);
        const auto id = [i] (const char* suffixe) { return "p" + juce::String (i + 1) + "_" + suffixe; };
        const auto hauteur = id ("hauteur"), longueur = id ("longueur"), couleur = id ("couleur"), niveau = id ("niveau");
        rangee ({ x, y + 26, colonne, 86 }, 80, i >= 4, {
            { niveau.toRawUTF8(), "Niveau", "Le niveau de la pièce. Tout en bas, elle se tait.", " dB" },
            { hauteur.toRawUTF8(), "Hauteur", "Accorde la pièce, plus grave ou plus aiguë.", " dt" },
            { longueur.toRawUTF8(), "Longueur", "Plus sèche à gauche, plus longue à droite. Au milieu, comme dans le kit.", " %" },
            { couleur.toRawUTF8(), "Couleur", "Plus sombre à gauche, plus claire à droite. Au milieu, comme dans le kit.", " %" } });
    }

    choixKick = std::make_unique<ChoixKick> (*processor.apvts.getParameter ("kick"));
    ajouter (*choixKick);
    choixKick->setBounds (essais[0]->getBounds().withTrimmedLeft (colonne - 200));

    // --- Dessous : le geste a gauche, le routage a droite. Sans effet en Batterie et en FX : estompes.
    groupe = Contenu::estompe;
    libelle ({ bord (0), 582, colonne, 20 }, "Geste", true);
    boutons ({ bord (0), 606, colonne, ligne }, "geste", { texte ("Frappé"), texte ("Pincé"), texte ("Soufflé"), texte ("Frotté"), "Tenu" }, { 0, 1, 2, 3, 4 },
                 { texte ("Frappé : part d'un coup, s'éteint seul."),
                   texte ("Pincé : part d'un coup, résonne longtemps."),
                   texte ("Soufflé : monte en douceur, tient."),
                   texte ("Frotté : monte lentement, tient plein."),
                   texte ("Tenu : plein tant que la note est tenue, seul le filtre retombe. Le geste de l'acid.") });
    libelle ({ bord (1), 582, colonne, 20 }, "Routage", true);
    auto* routage = boutons ({ bord (1), 606, colonne, ligne }, "routage", { "Filtre 1", texte ("En série"), texte ("En parallèle"), texte ("Séparés") }, { 0, 1, 2, 3 },
                           { texte ("Tout le son passe dans le filtre 1. Le filtre 2 est éteint."),
                             texte ("Tout le son passe dans le filtre 1, puis dans le filtre 2."),
                             texte ("Tout le son passe dans les deux filtres, on additionne."),
                             texte ("Couche A et grave dans le filtre 1, couche B et bruit dans le filtre 2.") });
    groupe = Contenu::tous;
    for (int cote = 0; cote < 2; ++cote)
        for (const int y : { 576, 642 })
            filet (bord (cote), y, colonne);

    // --- Autour de la tige : le jeu.
    {
        const auto place = [] (int i) { return juce::Rectangle<int> (largeurEffets + (i < 3 ? 399 : 429) + i * 62, 598, 62, 88); };
        potard (place (0), "duree", "Durée", "Étire le geste : court et sec à gauche, long à droite.", " %");
        potard (place (1), "accent", "Accent", "La force des notes accentuées (vélocité 100 et plus) : plus fort, filtre plus ouvert et plus vif. En Batterie et en FX : l'écart entre un coup doux et un coup fort.", " %");
        potard (place (3), "saturation", "Saturation", "Du propre au tordu : le son grossit et gagne des aigus, à niveau à peu près égal.", " %");
        potard (place (5), "niveau_son", "Niveau", "Le niveau du son, après la saturation : il ne la change pas. Chaque preset a le sien, pour que tous sonnent aussi fort.", " dB");
        groupe = Contenu::estompe;
        potard (place (4), "baffle", "Baffle", "Le haut-parleur d'un ampli, après la saturation : retire le sifflant et l'extrême grave. Avec Saturation, une scie devient une guitare. Sans effet en Batterie et en FX.", " %");
        groupe = Contenu::voix;
        potard (place (2), "glisse", "Glissé", "Le temps pour passer d'une note à la suivante. À zéro : chaque note repart.", " ms");
        groupe = Contenu::frappes;
        potard (place (2), "hauteur", "Hauteur", "Accorde tout le kit ou tous les effets, plus grave ou plus aigu.", " dt");
        groupe = Contenu::tous;
    }

    lesEffets();

    // --- Tout en bas des colonnes : le mouvement. Trois Ondes et la Pression.
    const auto poignee = [this] (juce::Rectangle<int> zone, int source, const char* bulle) {
        auto* pastille = poignees.add (new Poignee (processor, source));
        pastille->setTooltip (texte (bulle));
        contenu.addAndMakeVisible (pastille);
        pastille->setBounds (zone);
    };
    constexpr int largeurOnde = 172;
    const int places[4] = { bord (0), bord (0) + colonne - largeurOnde, bord (1), bord (1) + colonne - largeurOnde };
    for (int onde = 0; onde < humus::nombreDOndes; ++onde)
    {
        const auto numero = juce::String (onde + 1);
        const auto id = [&numero] (const char* suffixe) { return "o" + numero + "_" + suffixe; };
        const int x = places[onde];
        libelle ({ x, 648, largeurOnde, 18 }, ("Onde " + numero).toRawUTF8(), true);
        auto* forme = formes.add (new ChoixForme (*processor.apvts.getParameter (id ("forme"))));
        contenu.addAndMakeVisible (forme);
        forme->setBounds (x, 670, largeurOnde, ligne);
        const juce::Rectangle<int> zoneVitesse (x - 2, 700, 72, 88);
        const auto pas = id ("pas"), hertz = id ("hz");
        auto* auTempo = potard (zoneVitesse, pas.toRawUTF8(), "Vitesse", "La durée d'un tour, calée sur le tempo du morceau.", "");
        auto* libre = potard (zoneVitesse, hertz.toRawUTF8(), "Vitesse", "Le nombre de tours par seconde, sans lien avec le tempo.", " Hz");
        auto* calage = boutons ({ x + 74, 714, largeurOnde - 74, ligne }, id ("calage").toRawUTF8(), { "Tempo", "Libre" }, { 0, 1 },
                                { texte ("Tempo : un tour dure une valeur de note, et suit la position du morceau."), texte ("Libre : une vitesse en tours par seconde.") });
        const auto montrerVitesse = [auTempo, libre] (int rang) {
            auTempo->setVisible (rang == 0);
            libre->setVisible (rang != 0);
        };
        calage->quandChange = montrerVitesse;
        montrerVitesse (calage->valeur());
        boutons ({ x + 74, 742, largeurOnde - 74, ligne }, id ("depart").toRawUTF8(), { "Continu", "Note" }, { 0, 1 },
                 { texte ("Continu : l'Onde tourne sans s'occuper des notes."), texte ("À la note : l'Onde repart de zéro à chaque note.") });
        poignee ({ x, 794, largeurOnde, 48 }, onde + 1, "Attrape cette Onde et lâche-la sur un potard : il se met à bouger.");
    }
    libelle ({ places[3], 648, largeurOnde, 18 }, "Pression", true);
    poignee ({ places[3], 670, largeurOnde, 172 }, humus::sPression,
             "La pression du clavier après l'attaque (aftertouch). Attrape-la et lâche-la sur un potard : appuyer le fait bouger.");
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

    // --- Dans l'en-tete : le son a gauche du nom, ce qui le protege a droite. En dernier : la grille se pose par-dessus tout.
    {
        const auto placer = [this] (juce::TextButton& b, int x, int largeur, const char* bulle, std::function<void()> clic) {
            b.setTooltip (texte (bulle));
            b.onClick = std::move (clic);
            b.setBounds (x, (m::header - 1 - m::row) / 2, largeur, m::row);
            contenu.addAndMakeVisible (b);
        };
        placer (sonAvant, largeurEffets + 188, 28, "Le preset précédent (plus lent), pour le même rôle.", [this] { voisin (-1); });
        placer (sonNom, largeurEffets + 220, 260, "Le preset et son son pour ce rôle. Un clic ouvre la grille.", [this] {
            grille.setVisible (! grille.isVisible());
            grille.toFront (false);
        });
        placer (sonApres, largeurEffets + 484, 28, "Le preset suivant (plus rapide), pour le même rôle.", [this] { voisin (1); });
        placer (revenir, largeurEffets + 720, 80, "Avant : rend le son précédent, avec tes retouches. Un second clic revient.", [this] { processor.demanderRetour(); });
        placer (cadenas, largeurEffets + 804, 92, "Cadenas fermé (bouton allumé) : ton son reste quand Compost change de preset ou quand tu changes de rôle.",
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
        courbesFiltres[1]->repaint();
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

/** Canopee : un arbre par effet, aux deux bords, a la hauteur des rangees d'a cote. A gauche ce qui touche le son lui-meme
    et la pompe, a droite ce qui sonne apres lui. */
void PluginEditor::lesEffets()
{
    constexpr int l = largeurEffets - m::margin, ligne = m::row, gauche = m::margin, droite = largeurBase - m::margin - l;
    const auto deux = [this] (int x, int y, std::initializer_list<Reglage> reglages) { rangee ({ x, y, l, 88 }, 72, false, reglages); };

    libelle ({ gauche, 90, l, 20 }, "Chêne", true);
    boutons ({ gauche, 118, l, ligne }, "chene_type", { "Chaude", "Dure", texte ("Repliée") }, { 0, 1, 2 },
             { texte ("Écorce chaude : arrondit et épaissit, comme une lampe."),
               texte ("Écorce dure : écrase les crêtes, le grain de la tekno."),
               texte ("Écorce repliée : l'onde se replie sur elle-même, métallique et instable.") });
    deux (gauche, 176, { { "chene_dose", "Chêne", "La saturation, après tout le son du synthé. À zéro, le son passe sans être touché. Le niveau reste à peu près égal.", " %" },
                         { "chene_couleur", "Couleur", "Ce que la saturation met en avant : le grave à gauche, l'aigu à droite.", " %" } });
    filet (gauche, 302, l);

    libelle ({ gauche, 314, l, 20 }, "Tremble", true);
    auto* sorte = boutons ({ gauche, 342, l, ligne }, "tremble_type", { texte ("Chœur"), texte ("Trémolo"), "Phaser" }, { 0, 1, 2 },
                           { texte ("Chœur : des copies qui flottent autour du son, plus large et plus doux."),
                             texte ("Trémolo : le volume bat, calé sur le tempo."),
                             texte ("Phaser : des creux qui se promènent dans le son.") });
    deux (gauche, 390, { { "tremble_dose", "Tremble", "La profondeur du mouvement. À zéro, rien ne bouge.", " %" } , { "tremble_vitesse", "Vitesse", "Le nombre d'allers-retours par seconde.", " Hz" } });
    auto* vitesse = potards.getLast();
    auto* duree = potard (vitesse->getBounds(), "tremble_pas", "Vitesse", "La durée d'un battement, calée sur le tempo du morceau.", "");
    const auto montrerVitesse = [vitesse, duree] (int rang) {
        vitesse->setVisible (rang != canopee::Tremble::tremolo);
        duree->setVisible (rang == canopee::Tremble::tremolo);
    };
    sorte->quandChange = montrerVitesse;
    montrerVitesse (sorte->valeur());
    filet (gauche, 576, l);

    libelle ({ gauche, 582, 60, 20 }, "Pompe", true);
    temoin.setBounds (gauche + 60, 582, l - 60, 20);
    contenu.addAndMakeVisible (temoin);
    boutons ({ gauche, 606, l, ligne }, "pompe_sur", { "Kick", "Temps" }, { 0, 1 },
             { texte ("À chaque kick du live : celui de Compost (un Humus Batterie), ou celui du Droz Drum Sequencer s'il n'y a pas Compost. Pas de kick, pas de pompe."),
               texte ("À chaque temps de la mesure, même sans kick.") });
    boutons ({ gauche, 640, l, ligne }, "pompe_cible", { "Queues", "Tout" }, { 0, 1 },
             { texte ("Seuls le saule et le séquoia baissent : le son direct reste entier."),
               texte ("Tout le son baisse, l'effet de pompe de la techno et de la house. Une batterie, elle, garde toujours ses coups entiers.") });
    deux (gauche, 700, { { "pompe_dose", "Pompe", "De combien le son baisse quand le kick frappe. À zéro, pas de pompe.", " %" },
                         { "pompe_retour", "Retour", "Le temps que met le son à revenir, en temps de la mesure.", " t" } });

    libelle ({ droite, 90, l, 20 }, "Saule", true);
    boutons ({ droite, 118, l, ligne }, "saule_type", { "Pong", texte ("Stéréo"), "Bande" }, { 0, 1, 2 },
             { texte ("Ping-pong : les répétitions vont de gauche à droite."),
               texte ("Stéréo : chaque répétition reste à la place du son."),
               texte ("Bande : l'écho du dub, qui s'use, sature un peu et glisse en hauteur quand le temps change.") });
    deux (droite, 176, { { "saule_dose", "Saule", "Le délai : combien de son y entre. Le baisser laisse finir les répétitions. La macro Espace le règle aussi.", " %" },
                         { "saule_pas", "Temps", "La durée entre deux répétitions, calée sur le tempo du morceau.", "" } });
    deux (droite, 308, { { "saule_retours", "Retours", "Le nombre de répétitions : une seule à gauche, presque sans fin à droite.", " %" },
                         { "saule_couleur", "Couleur", "Des répétitions sombres à gauche, claires à droite.", " %" } });
    filet (droite, 402, l);

    libelle ({ droite, 414, l, 20 }, "Séquoia", true);
    deux (droite, 480, { { "sequoia_dose", "Séquoia", "La réverbe : combien de son y entre. Le baisser laisse finir la queue. La macro Espace le règle aussi.", " %" },
                         { "sequoia_taille", "Taille", "De la petite pièce à l'espace immense.", " %" } });
    deux (droite, 598, { { "sequoia_couleur", "Couleur", "Une queue sombre à gauche, claire à droite.", " %" },
                         { "sequoia_recul", "Recul", "Le silence avant la réverbe : le son reste devant, l'espace arrive derrière.", " ms" } });
    filet (droite, 692, l);
    rangee ({ droite, 700, l, 88 }, 72, false, { { "equilibre", "Équilibre", "La place de cette voix parmi les huit du preset, tout au bout, après les effets. Chaque preset a la sienne : elle ne change pas le timbre.", " dB" } });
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
            dire (nomDe (source) + texte (" fait déjà bouger ") + texte (infoCible (cible).nom) + texte (" : sa dose se règle autour de la tige."));
            return;
        }
        if (l.source == humus::sAucune && libre < 0)
            libre = i;
    }
    if (libre < 0)
    {
        dire (texte ("Huit liens au plus : retires-en un avec sa croix, autour de la tige."));
        return;
    }
    const auto id = "l" + juce::String (libre + 1) + "_";
    poser (id + "cible", (float) cible);
    poser (id + "dose", 25.0f);
    poser (id + "source", (float) source);
    dire (r.mouvement <= 0.0f ? texte ("Lien créé, mais la macro Mouvement est à zéro : monte-la pour l'entendre.")
                              : nomDe (source) + " fait bouger " + texte (infoCible (cible).nom) + texte (" : règle sa dose autour de la tige."));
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
    {
        const auto& son = humus::sonsDUsine()[(size_t) courant];
        nom = texte (humus::preset (son.preset).nom); // le nom du son se lit dans la grille
        if (son.variante > 1)
            nom << " " << son.variante << "/" << humus::nombreDeVariantes (son.preset, son.role);
    }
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

    // Les liens, serres dans l'ordre : quatre de chaque cote de la tige.
    const auto placeDuLien = [] (int rang) { return juce::Rectangle<int> (largeurEffets + (rang < 4 ? 402 : 618), 690 + (rang % 4) * 20, 180, 20); };
    int montres = 0;
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto& l = r.liens[(size_t) i];
        // Un lien d'une version plus recente se montre aussi (« Inconnu ») : il tient une place, on doit pouvoir le retirer.
        const bool pris = l.source != humus::sAucune;
        lignes[i]->setVisible (pris);
        if (! pris)
            continue;
        lignes[i]->montrer (l.source, l.cible);
        lignes[i]->setBounds (placeDuLien (montres));
        ++montres;
    }
    if (montres != liensMontres)
    {
        liensMontres = montres;
        contenu.placesLibres.clearQuick();
        for (int i = montres; i < humus::nombreDeLiens; ++i)
            contenu.placesLibres.add (placeDuLien (i));
        for (int i = 0; i < humus::nombreDeLiens; ++i)
            contenu.repaint (placeDuLien (i));
    }
    plante.rafraichir();
    temoin.rafraichir();
    for (auto* e : essais)
        e->rafraichir();
    // Les courbes suivent les reglages et le mouvement : quinze fois par seconde suffisent.
    if (++ticsCourbes % 2 == 0 && contenu.montre == Contenu::voix)
    {
        for (auto* c : courbesOndes)
            c->repaint();
        for (auto* c : courbesFiltres)
            c->repaint();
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
