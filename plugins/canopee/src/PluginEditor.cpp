#include "PluginEditor.h"

namespace
{
namespace couleurs = droz::ui::colours;
namespace m = droz::ui::metrics;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }

juce::Colour couleurDuRole (int rang)
{
    using R = couleurs::Role;
    static constexpr R roles[] = { R::basse, R::accords, R::arpege, R::melodie, R::nappe, R::contrechant, R::batterie, R::fx };
    return juce::isPositiveAndBelow (rang, 8) ? couleurs::role (roles[rang]) : couleurs::text;
}

// Huit colonnes, une par arbre, dans l'ordre du signal. Les branches debordent sur leurs voisines : un seul feuillage.
constexpr int pasColonne = 146, largeurArbre = 204, hautArbre = 88, hauteurArbre = 246;
constexpr int milieu (int i) { return PluginEditor::largeurBase / 2 + (2 * i - 7) * pasColonne / 2; }
constexpr int yNom = hautArbre + hauteurArbre + 4, yDose = yNom + 42, yTenir = yDose + 104;
constexpr int bas = 532;     // l'arbre choisi a gauche, ce qui touche tout a droite
constexpr int xDroite = 736; // le bord de la partie droite

struct Dit { const char *nom, *metier, *dose, *mix; };
constexpr Dit dits[canopee::nombreDArbres] = {
    { "Chêne", "saturation", "La saturation, à niveau à peu près égal. À zéro, le son passe tel quel.", "Épaissit puis sature le morceau." },
    { "Érable", "bitcrush", "Le son découpé en marches, comme le bord de la feuille.", "Broie le morceau, pour une montée ou une coupure." },
    { "Hêtre", "filtre", "À gauche les aigus partent, à droite le grave part. Au milieu, rien.", "Un seul geste : à gauche les aigus partent, à droite le grave part." },
    { "Tremble", "mouvement", "La profondeur du mouvement. À zéro, rien ne bouge.", "Un phaser lent sur tout le morceau, un tour en deux mesures." },
    { "Bouleau", "découpe", "La profondeur des creux. À fond, les pas éteints sont muets.", "Hache le morceau en doubles croches." },
    { "Ginkgo", "répétition", "Combien de ce qu'il répète remplace le son.", "Attrape le dernier temps et le répète. Plus tu tournes, plus la boucle est courte." },
    { "Saule", "délai", "Combien de son y entre. Le baisser laisse finir les répétitions.", "L'écho du dub. Quand tu relâches, les répétitions finissent seules." },
    { "Séquoia", "réverbe", "Combien de son y entre. Le baisser laisse finir la queue.", "Noie le morceau dans l'espace. La queue reste quand tu relâches." }
};

// La grille : une colonne par famille, deux pour l'electronique (le double des autres).
constexpr int hautTitre = 34, hautFamille = 18, hautCase = 34, ecart = 6;
constexpr int colonnes = humus::nombreDeFamilles + 1, derniere = humus::nombreDeFamilles - 1, coupure = 135;
struct Place { int colonne, rangee; };
Place placeDe (int numero)
{
    const auto colonneDe = [] (int n) { const auto& p = humus::preset (n); return p.famille + (p.famille == derniere && p.tempo > coupure ? 1 : 0); };
    Place place { colonneDe (numero), 0 };
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        if (colonneDe (n) == place.colonne && std::pair (humus::preset (n).tempo, n) < std::pair (humus::preset (numero).tempo, numero))
            ++place.rangee;
    return place;
}
juce::Rectangle<int> colonneDe (juce::Rectangle<int> zone, int c)
{
    zone = zone.reduced (m::gap).withTrimmedTop (hautTitre);
    const int l = (zone.getWidth() - (colonnes - 1) * ecart) / colonnes;
    return { zone.getX() + c * (l + ecart), zone.getY(), l, zone.getHeight() };
}
}

//==============================================================================
void Temoin::montrer (const juce::String& nouveau, float force)
{
    if (nouveau == mot && std::abs (force - lueur) < 0.01f)
        return;
    mot = nouveau;
    lueur = force;
    repaint();
}

void Temoin::paint (juce::Graphics& g)
{
    if (mot.isEmpty())
        return;
    auto zone = getLocalBounds().toFloat();
    g.setColour (couleurs::line.interpolatedWith (couleurs::accent, juce::jlimit (0.0f, 1.0f, lueur)));
    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ zone.getRight() - 5.0f, zone.getCentreY() }));
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (11.5f));
    g.drawText (mot, zone.withTrimmedRight (14.0f), juce::Justification::centredRight, false);
}

//==============================================================================
SeizePas::SeizePas (PluginProcessor& p) : processor (p) {}

int SeizePas::motif() const
{
    const auto lire = [this] (const char* id) { return juce::roundToInt (processor.apvts.getRawParameterValue (id)->load()); };
    return canopee::Bouleau::motifDe (lire ("bouleau_type"), lire ("bouleau_motif"));
}

int SeizePas::pasSous (juce::Point<int> ou) const { return juce::jlimit (0, 15, ou.x * 16 / juce::jmax (1, getWidth())); }

void SeizePas::ecrire (int pas)
{
    const int neuf = allumer ? motif() | (1 << pas) : motif() & ~(1 << pas);
    for (const auto& [id, valeur] : { std::pair<const char*, int> { "bouleau_motif", neuf }, { "bouleau_type", (int) canopee::Bouleau::libre } })
        if (auto* p = processor.apvts.getParameter (id); juce::roundToInt (p->convertFrom0to1 (p->getValue())) != valeur)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 ((float) valeur));
            p->endChangeGesture();
        }
    rafraichir();
}

void SeizePas::mouseDown (const juce::MouseEvent& e)
{
    const int pas = pasSous (e.getPosition());
    allumer = ((motif() >> pas) & 1) == 0;
    ecrire (pas);
}
void SeizePas::mouseDrag (const juce::MouseEvent& e) { ecrire (pasSous (e.getPosition())); }

void SeizePas::rafraichir()
{
    if (! isVisible())
        return;
    const double pas = processor.lieu.load() / canopee::noires (juce::roundToInt (processor.apvts.getRawParameterValue ("bouleau_pas")->load()));
    const int m0 = motif(), n = (int) (std::floor (pas) - 16.0 * std::floor (std::floor (pas) / 16.0)) & 15;
    if (m0 == montre && n == ici)
        return;
    montre = m0;
    ici = n;
    repaint();
}

void SeizePas::paint (juce::Graphics& g)
{
    const float l = (float) getWidth() / 16.0f;
    for (int i = 0; i < 16; ++i)
    {
        auto zone = juce::Rectangle<float> (l * (float) i, 0.0f, l, (float) getHeight()).withTrimmedRight (i % 4 == 3 && i < 15 ? 8.0f : 3.0f);
        g.setColour ((montre >> i) & 1 ? couleurs::valeur : couleurs::panel.interpolatedWith (couleurs::line, 0.35f));
        g.fillRoundedRectangle (zone, m::corner);
        if (i == ici)
        {
            g.setColour (couleurs::accent);
            g.fillRect (zone.removeFromBottom (4.0f));
        }
    }
}

//==============================================================================
Tenir::Tenir (juce::RangedAudioParameter& p)
    : parametre (p),
      lien (p, [this] (float v) {
          allume = v > 0.5f;
          repaint();
      })
{
    lien.sendInitialUpdate();
}

void Tenir::mouseDown (const juce::MouseEvent&)
{
    if (tenu)
        return;
    tenu = true;
    lien.beginGesture();
    lien.setValueAsPartOfGesture (1.0f);
}

void Tenir::lacher()
{
    if (! tenu)
        return;
    tenu = false;
    lien.setValueAsPartOfGesture (0.0f);
    lien.endGesture();
}

void Tenir::paint (juce::Graphics& g)
{
    // L'orange veut dire « ca joue » : ici, l'effet est tenu.
    g.setColour (allume ? couleurs::accent : isMouseOver() ? couleurs::line : couleurs::panel.interpolatedWith (couleurs::line, 0.35f));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), m::corner);
    g.setColour (allume ? couleurs::surAccent : couleurs::dim);
    g.setFont (droz::ui::policeLibelle (10.0f));
    g.drawText ("Tenir", getLocalBounds(), juce::Justification::centred, false);
}

//==============================================================================
Grille::Grille (PluginProcessor& p)
    : processor (p)
{
    for (int numero = 1; numero <= humus::nombreDePresets; ++numero)
    {
        auto* c = cases.add (new Case());
        c->tempo = humus::preset (numero).tempo;
        c->setButtonText (texte (humus::preset (numero).nom));
        c->setTooltip (texte ("Un clic pose les effets de ce style, dosés pour le rôle choisi. « Avant » rend les précédents."));
        c->onClick = [this, numero] { processor.poserPreset (numero); };
        addAndMakeVisible (c);
    }
    fermer.setTooltip ("Fermer la grille.");
    fermer.onClick = [this] { setVisible (false); };
    addAndMakeVisible (fermer);
}

void Grille::rafraichir()
{
    const int courant = processor.presetCourant();
    if (courant == montre)
        return;
    montre = courant;
    for (int i = 0; i < cases.size(); ++i)
        cases[i]->setToggleState (i + 1 == courant, juce::dontSendNotification);
}

int Grille::hauteur()
{
    int rangees = 0;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        rangees = juce::jmax (rangees, placeDe (n).rangee + 1);
    return 2 * m::gap + hautTitre + hautFamille + rangees * (hautCase + ecart) - ecart;
}

void Grille::Case::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, survol, appui);
    const bool allume = getToggleState() || appui;
    auto zone = getLocalBounds().reduced (10, 0);
    g.setColour (allume ? couleurs::surChoix : couleurs::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (juce::String (tempo), zone.removeFromRight (26), juce::Justification::centredRight, false);
    g.setColour (allume ? couleurs::surChoix : couleurs::text);
    g.setFont (droz::ui::body (13.5f));
    g.drawText (getButtonText(), zone, juce::Justification::centredLeft, true);
}

void Grille::paint (juce::Graphics& g)
{
    // Un fond plein : la grille couvre les reglages, elle ne se melange pas avec eux.
    g.setColour (couleurs::background);
    g.fillRect (getLocalBounds());
    g.setColour (couleurs::dim);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), m::corner, 1.0f);
    const auto haut = getLocalBounds().reduced (m::gap).removeFromTop (m::row);
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (15.0f));
    g.drawText ("Les styles", haut, juce::Justification::centredLeft, false);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (texte ("Les mêmes presets que Compost et Humus. Chacun dose les arbres pour le rôle choisi."), haut.withTrimmedLeft (100).withTrimmedRight (90),
                juce::Justification::centredLeft, true);
    g.setFont (droz::ui::policeLibelle (9.0f));
    for (int c = 0; c < colonnes; ++c)
    {
        auto nom = texte (humus::nomDeFamille (juce::jmin (c, derniere)));
        if (c >= derniere)
            nom << (c == derniere ? texte (", jusqu'à ") : texte (", au-dessus de ")) << coupure;
        g.drawText (droz::ui::libelle (nom), colonneDe (getLocalBounds(), c).removeFromTop (hautFamille - 4), juce::Justification::centredLeft, true);
    }
}

void Grille::resized()
{
    fermer.setBounds (getLocalBounds().reduced (m::gap).removeFromTop (m::row).removeFromRight (80));
    for (int i = 0; i < cases.size(); ++i)
    {
        const auto place = placeDe (i + 1);
        const auto c = colonneDe (getLocalBounds(), place.colonne).withTrimmedTop (hautFamille);
        cases[i]->setBounds (c.getX(), c.getY() + place.rangee * (hautCase + ecart), c.getWidth(), hautCase);
    }
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte ("Canopée"), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, texte ("Le son traverse les arbres de gauche à droite. Chaque branche s'éclaire de ce que son effet en fait. Un clic sur une branche : ses réglages. Double-clic sur un potard : valeur par défaut."));
    g.setColour (couleurs::line.withAlpha (0.7f));
    for (const auto& f : filets)
        g.fillRect (f);
    // L'arbre choisi : ses reglages fins sont dessous.
    g.setColour (couleurs::valeur);
    g.fillRect (milieu (arbre) - 30, bas - 13, 60, 3);
    for (const auto& l : libelles)
    {
        if (! voit (l.mode, l.arbre))
            continue;
        g.setColour (l.titre ? couleurs::text : couleurs::dim);
        g.setFont (droz::ui::body (l.titre ? 15.0f : 12.0f));
        g.drawFittedText (l.texte, l.zone, l.centre ? juce::Justification::centred : juce::Justification::centredLeft, 2, 1.0f);
    }
    // La couleur de chaque role, la meme que dans Compost et Humus : un trait sous son bouton, epais sous le role choisi.
    for (int i = 0; roles != nullptr && voit (piste, -1) && i < roles->getNumChildComponents(); ++i)
    {
        const auto zone = roles->getChildComponent (i)->getBounds() + roles->getPosition();
        g.setColour (couleurDuRole (i).withAlpha (i == role ? 1.0f : 0.6f));
        g.fillRect (zone.withTop (zone.getBottom() + 2).withHeight (i == role ? 4 : 2));
    }
}

droz::ui::Knob* PluginEditor::potard (juce::Rectangle<int> zone, const Reglage& r)
{
    auto* p = potards.add (new droz::ui::Knob (texte (r.nom), texte (r.bulle), texte (r.suffixe)));
    contenu.addAndMakeVisible (p);
    p->setBounds (zone);
    liens.add (new juce::AudioProcessorValueTreeState::SliderAttachment (processor.apvts, r.id, p->slider));
    // « 50 % » plutot que « 50.0 % ». La saisie passe toujours par le parametre.
    if (auto lire = p->slider.textFromValueFunction)
        p->slider.textFromValueFunction = [lire] (double v) {
            const auto t = lire (v);
            return t.containsOnly ("-0123456789.") && t.containsChar ('.') ? t.trimCharactersAtEnd ("0").trimCharactersAtEnd (".") : t;
        };
    p->slider.updateText();
    return p;
}

void PluginEditor::rangee (juce::Rectangle<int> zone, std::initializer_list<Reglage> reglages)
{
    const float pas = (float) zone.getWidth() / (float) reglages.size();
    int i = 0;
    for (const auto& r : reglages)
        potard ({ zone.getX() + juce::roundToInt (pas * ((float) i++ + 0.5f)) - 35, zone.getY(), 70, zone.getHeight() }, r);
}

droz::ui::Boutons* PluginEditor::boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::StringArray& bulles)
{
    juce::Array<int> rangs;
    for (int i = 0; i < noms.size(); ++i)
        rangs.add (i);
    auto* b = choix.add (new droz::ui::Boutons (*processor.apvts.getParameter (id), noms, rangs, bulles));
    contenu.addAndMakeVisible (b);
    b->setBounds (zone);
    return b;
}

void PluginEditor::titre (int x, int y, const char* nom, const char* metier, int largeur)
{
    const auto t = texte (nom);
    const int l = juce::GlyphArrangement::getStringWidthInt (droz::ui::body (15.0f), t) + 10;
    contenu.libelles.add ({ { x, y, l, 22 }, t, true });
    contenu.libelles.add ({ { x + l, y + 1, largeur - l, 22 }, texte (metier), false });
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      seizePas (p),
      grille (p)
{
    addAndMakeVisible (contenu);
    contenu.setSize (largeurBase, hauteurBase);

    auto* roles = boutons ({ m::margin, 52, largeurBase - 2 * m::margin, 28 }, "role",
                           { "Basse", "Accords", texte ("Arpège"), texte ("Mélodie"), "Nappe", "Contrechant", "Batterie", "FX", "Libre" },
                           { texte ("La voix que joue cette piste. Elle règle ce qui entre dans les queues (une basse garde son grave sec) et le dosage des presets. Le nom de la piste la choisit au départ.") });
    contenu.roles = roles;
    contenu.role = roles->valeur();
    roles->quandChange = [this] (int rang) {
        contenu.role = rang;
        contenu.repaint (0, 44, largeurBase, 48);
    };
    // Un clic, pas une automation ni un projet qui s'ouvre : un preset non retouche suit, et le nom de la piste ne compte plus.
    for (auto* enfant : roles->getChildren())
        if (auto* b = dynamic_cast<juce::Button*> (enfant))
            b->onClick = [this, choisir = b->onClick] {
                const auto ancien = processor.role();
                choisir();
                processor.roleChoisi (ancien);
            };

    montrerSi (roles, piste);

    // --- Les huit arbres : la branche, le nom, la dose. En Mix, un gros potard et « Tenir ».
    contenu.filets.add ({ m::margin, bas - 10, largeurBase - 2 * m::margin, 1 });
    const auto lireFiltre = [] (droz::ui::Knob* k) {
        k->slider.getProperties().set ("drozMilieu", true);
        k->slider.textFromValueFunction = [] (double v) {
            const int n = juce::roundToInt (std::abs (v));
            return std::abs (v) <= 0.5 ? juce::String ("ouvert") : texte (v < 0.0 ? "aigus -" : "grave -") + juce::String (n) + " %";
        };
        k->slider.valueFromTextFunction = [] (const juce::String& t) {
            const double v = t.retainCharacters ("-0123456789.,").replaceCharacter (',', '.').getDoubleValue();
            return t.containsIgnoreCase ("aigu") ? -std::abs (v) : t.containsIgnoreCase ("grave") ? std::abs (v) : v;
        };
        k->slider.setTextValueSuffix ({});
        k->slider.updateText();
    };
    for (int i = 0; i < canopee::nombreDArbres; ++i)
    {
        const auto& dit = dits[i];
        const juce::String id = canopee::nomDArbre (i);
        auto* a = arbres.add (new Arbre (p, i));
        contenu.addAndMakeVisible (a);
        a->setBounds (juce::jlimit (0, largeurBase - largeurArbre, milieu (i) - largeurArbre / 2), hautArbre, largeurArbre, hauteurArbre);
        a->quandClic = [this, i] { choisir (i); };
        contenu.libelles.add ({ { milieu (i) - 70, yNom, 140, 20 }, texte (dit.nom), true, partout, -1, true });
        contenu.libelles.add ({ { milieu (i) - 70, yNom + 19, 140, 17 }, texte (dit.metier), false, partout, -1, true });
        auto* dose = montrerSi (potard ({ milieu (i) - 45, yDose, 90, 108 }, { (id + "_dose").toRawUTF8(), "", dit.dose, " %" }), piste);
        auto* geste = montrerSi (potard ({ milieu (i) - 54, yDose - 12, 108, 114 }, { ("mix_" + id).toRawUTF8(), "", dit.mix, " %" }), mix);
        for (auto* k : { dose, geste })
        {
            k->slider.onDragStart = [this, i] { choisir (i); };
            k->slider.setTitle (texte (dit.nom));
            if (i == canopee::Prises::hetre)
                lireFiltre (k);
        }
        auto* t = tenirs.add (new Tenir (*p.apvts.getParameter ("tenir_" + id)));
        t->setTooltip (texte (dit.nom) + texte (" à fond tant que tu appuies. Sur un contrôleur : un pad qui envoie un CC momentané. Dans Live, un pad en mode note tient au premier appui et relâche au suivant."));
        t->setBounds (milieu (i) - 54, yTenir, 108, m::row);
        contenu.addAndMakeVisible (t);
        montrerSi (t, mix);
        contenu.libelles.add ({ { m::margin, bas + 94, 200, 22 }, texte (dit.nom), true, mix, i });
        contenu.libelles.add ({ { m::margin, bas + 116, xDroite - 60, 20 }, texte (dit.mix), false, mix, i });
        contenu.libelles.add ({ { m::margin + 444, bas + 30, 236, 36 }, texte (dit.dose), false, piste, i });
    }

    // --- L'arbre choisi, en mode Piste
    constexpr int largeurDetail = xDroite - 48, yChoix = bas + 36, yPotards = bas + 70;
    const auto detail = [&] (int arbre, const char* id, const juce::StringArray& noms, const juce::StringArray& bulles, std::initializer_list<Reglage> reglages) {
        const int avantTitre = contenu.libelles.size(), avantPotards = potards.size();
        titre (m::margin, bas + 4, dits[arbre].nom, dits[arbre].metier, largeurDetail);
        for (int k = avantTitre; k < contenu.libelles.size(); ++k)
        {
            contenu.libelles.getReference (k).mode = piste;
            contenu.libelles.getReference (k).arbre = arbre;
        }
        droz::ui::Boutons* b = nullptr;
        if (id != nullptr)
            b = montrerSi (boutons ({ m::margin, yChoix, 420, m::row }, id, noms, bulles), piste, arbre);
        rangee ({ m::margin, id != nullptr ? yPotards : yPotards - 24, 105 * (int) reglages.size(), 98 }, reglages);
        for (int k = avantPotards; k < potards.size(); ++k)
            montrerSi (potards[k], piste, arbre);
        return b;
    };
    using P = canopee::Prises;
    detail (P::chene, "chene_type", { "Chaude", "Dure", texte ("Repliée") },
            { texte ("Écorce chaude : arrondit et épaissit, comme une lampe."), texte ("Écorce dure : écrase les crêtes, le grain de la tekno."),
              texte ("Écorce repliée : l'onde se replie sur elle-même, métallique et instable.") },
            { { "chene_couleur", "Couleur", "Ce que la saturation met en avant : le grave à gauche, l'aigu à droite.", " %" } });
    detail (P::erable, "erable_type", { "Bits", "Cadence", "Radio" },
            { texte ("Bits : le volume avance par marches, le grain des premiers samplers."), texte ("Cadence : le temps avance par marches, métallique et sifflant."),
              texte ("Radio : une petite enceinte lointaine, sans grave ni aigu.") },
            { { "erable_finesse", "Finesse", "La taille des marches : grosses à gauche, fines à droite.", " %" },
              { "erable_couleur", "Couleur", "Sombre à gauche, clair à droite.", " %" } });
    detail (P::hetre, "hetre_type", { "Doux", texte ("Résonant"), "Voyelle" },
            { texte ("Doux : une pente légère, pour placer un son."), texte ("Résonant : deux fois plus raide, il siffle à l'endroit de la coupure."),
              texte ("Voyelle : le son parle, de « ou » à gauche à « i » à droite.") },
            { { "hetre_resonance", "Résonance", "Ce qui ressort à l'endroit de la coupure.", " %" },
              { "hetre_balayage", "Balayage", "Le filtre va et vient tout seul autour de sa place.", " %" },
              { "hetre_pas", "Vitesse", "La durée d'un aller-retour du balayage, calée sur le tempo.", "" } });
    auto* sorte = detail (P::tremble, "tremble_type", { texte ("Chœur"), texte ("Trémolo"), "Phaser" },
                          { texte ("Chœur : des copies qui flottent autour du son, plus large et plus doux."), texte ("Trémolo : le volume bat, calé sur le tempo."),
                            texte ("Phaser : des creux qui se promènent dans le son.") },
                          { { "tremble_vitesse", "Vitesse", "Le nombre d'allers-retours par seconde.", " Hz" } });
    const auto tremolo = [sorte] { return sorte->valeur() == canopee::Tremble::tremolo; };
    places.back().si = [tremolo] { return ! tremolo(); };
    montrerSi (potard (potards.getLast()->getBounds(), { "tremble_pas", "Vitesse", "La durée d'un battement, calée sur le tempo du morceau.", "" }), piste, P::tremble, tremolo);
    sorte->quandChange = [this] (int) { placer(); };
    detail (P::bouleau, "bouleau_type", { "Droit", "Galop", "Libre" },
            { texte ("Droit : un pas sur deux."), texte ("Galop : le gate de la trance, un creux sur quatre."), texte ("Libre : tes seize pas. Un clic sur un pas y passe tout seul.") },
            { { "bouleau_longueur", "Longueur", "La part ouverte de chaque pas : du coup bref au pas entier.", " %" },
              { "bouleau_pente", "Pente", "Des bords nets à gauche, arrondis à droite.", " %" },
              { "bouleau_pas", "Pas", "La durée d'un pas, calée sur le tempo.", "" } });
    seizePas.setTooltip (texte ("Les seize pas : clair, le son passe. Clique ou glisse pour changer."));
    seizePas.setBounds (m::margin, bas + 178, largeurDetail, 34);
    contenu.addAndMakeVisible (seizePas);
    montrerSi (&seizePas, piste, P::bouleau);
    detail (P::ginkgo, "ginkgo_type", { "Boucle", "Grains", "Gel" },
            { texte ("Boucle : le dernier temps de chaque mesure répète ce qui vient de sonner."), texte ("Grains : des éclats de ce qui vient de sonner, dispersés à gauche et à droite."),
              texte ("Gel : un instant figé en nappe, renouvelé à chaque durée.") },
            { { "ginkgo_pas", "Durée", "La longueur de ce qui se répète, calée sur le tempo.", "" },
              { "ginkgo_chute", "Chute", "Les répétitions s'éteignent plus ou moins vite.", " %" } });
    detail (P::saule, "saule_type", { "Ping-pong", texte ("Stéréo"), "Bande" },
            { texte ("Ping-pong : les répétitions vont de gauche à droite."), texte ("Stéréo : chaque répétition reste à la place du son."),
              texte ("Bande : l'écho du dub, qui s'use, sature un peu et glisse en hauteur quand le temps change.") },
            { { "saule_pas", "Temps", "La durée entre deux répétitions, calée sur le tempo du morceau.", "" },
              { "saule_retours", "Retours", "Le nombre de répétitions : une seule à gauche, presque sans fin à droite.", " %" },
              { "saule_couleur", "Couleur", "Des répétitions sombres à gauche, claires à droite.", " %" } });
    detail (P::sequoia, nullptr, {}, {},
            { { "sequoia_taille", "Taille", "De la petite pièce à l'espace immense.", " %" },
              { "sequoia_couleur", "Couleur", "Une queue sombre à gauche, claire à droite.", " %" },
              { "sequoia_recul", "Recul", "Le silence avant la réverbe : le son reste devant, l'espace arrive derrière.", " ms" } });

    // --- Le mode Mix : tout rendre d'un coup
    const auto interrupteur = [this, &p] (juce::TextButton& b, const char* id, int x, int largeur, const char* bulle) {
        b.setClickingTogglesState (true);
        b.setTooltip (texte (bulle));
        b.setBounds (x, 52, largeur, 28);
        contenu.addAndMakeVisible (b);
        interrupteurs.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, id, b));
        montrerSi (&b, mix);
    };
    contenu.libelles.add ({ { m::margin, 52, 600, 28 }, texte ("Pour un morceau entier. Au repos, il passe tel quel. Tout se cale sur le tempo."), false, mix });
    interrupteur (grave, "grave_protege", largeurBase - m::margin - 300, 148, "Le kick et la basse (sous 160 Hz) traversent les arbres sans être touchés. Seul le hêtre peut encore les retirer.");
    interrupteur (compense, "volume_compense", largeurBase - m::margin - 148, 148, "Le morceau garde sa force, quel que soit l'effet : ni bond ni trou de volume.");
    relacher.setTooltip (texte ("Tous les effets reviennent à zéro d'un coup. L'écho et la réverbe finissent seuls. S'assigne à un pad de ton contrôleur."));
    relacher.setBounds (m::margin, bas + 14, 480, 64);
    relacher.onClick = [this] { processor.toutRelacher(); };
    contenu.addAndMakeVisible (relacher);
    montrerSi (&relacher, mix);

    // --- A droite : la pompe, puis ce qui touche tout
    constexpr int largeurDroite = largeurBase - m::margin - xDroite, bas2 = bas + 114;
    contenu.filets.add ({ xDroite - 24, bas + 4, 1, 228 });
    titre (xDroite, bas + 4, "Pompe", "le son s'écarte du kick", largeurDroite);
    contenu.libelles.getReference (contenu.libelles.size() - 1).mode = piste;
    contenu.libelles.add ({ { xDroite + 58, bas + 5, 380, 22 }, texte ("le morceau baisse à chaque temps"), false, mix });
    kick.setBounds (xDroite + 220, bas + 4, largeurDroite - 220, 22);
    contenu.addAndMakeVisible (kick);
    montrerSi (&kick, piste);
    montrerSi (boutons ({ xDroite, bas + 36, 220, m::row }, "pompe_sur", { "Kick", "Chaque temps" },
                        { texte ("À chaque kick du live : celui d'un Humus Batterie, ou celui du Droz Drum Sequencer si Compost ne joue pas. Pas de kick, pas de pompe."),
                          texte ("À chaque temps de la mesure, même sans kick.") }), piste);
    montrerSi (boutons ({ xDroite, bas + 68, 220, m::row }, "pompe_cible", { "Queues", "Tout" },
                        { texte ("Seuls le saule et le séquoia baissent : le son direct reste entier."),
                          texte ("Tout le son baisse, l'effet de pompe de la techno et de la house. Avec le rôle Batterie, les coups restent entiers.") }), piste);
    montrerSi (potard ({ xDroite + 252, bas + 22, 84, 98 }, { "pompe_dose", "Pompe", "De combien le son baisse quand le kick frappe. À zéro, pas de pompe.", " %" }), piste);
    montrerSi (potard ({ xDroite + 352, bas + 22, 84, 98 }, { "pompe_retour", "Retour", "Le temps que met le son à revenir, en temps de la mesure.", " t" }), piste);
    montrerSi (potard ({ xDroite + 240, bas + 14, 108, 108 }, { "mix_pompe", "", "De combien le morceau baisse à chaque temps, quand le logiciel est en lecture.", " %" }), mix);

    titre (xDroite, bas2 + 14, "Espace", "", 100);
    montee.setBounds (xDroite + 60, bas2 + 14, 160, 22);
    contenu.addAndMakeVisible (montee);
    contenu.libelles.add ({ { xDroite, bas2 + 36, 150, 34 }, texte ("le saule et le séquoia d'un seul geste"), false });
    potard ({ xDroite + 252, bas2 + 14, 84, 104 },
            { "m_espace", "Espace", "Le saule et le séquoia d'un seul geste : rien à gauche, leurs doses telles quelles au milieu, le double à droite. Une montée de Cosmogony les ouvre aussi.", " %" });
    montrerSi (boutons ({ xDroite, bas2 + 84, 220, m::row }, "sortie", { "Son et queues", "Queues seules" },
                        { texte ("Sur la piste du son : le son direct et ses queues."), texte ("Sur une piste de retour : le délai et la réverbe seuls, sans le son direct.") }), piste);
    potard ({ xDroite + 352, bas2 + 14, 84, 104 }, { "volume", "Volume", "Le niveau de sortie.", " dB" });

    // --- Dans l'en-tete : le preset a gauche du nom, « Avant » a droite. En dernier : la grille se pose par-dessus tout.
    const auto dansLEntete = [this] (juce::TextButton& b, int x, int largeur, const char* bulle, std::function<void()> clic) {
        b.setTooltip (texte (bulle));
        b.onClick = std::move (clic);
        b.setBounds (x, (m::header - 1 - m::row) / 2, largeur, m::row);
        contenu.addAndMakeVisible (b);
        montrerSi (&b, piste);
    };
    dansLEntete (presetAvant, 140, 28, "Le style précédent (plus lent).", [this] { voisin (-1); });
    dansLEntete (presetNom, 172, 260, "Le style des effets. Un clic ouvre la grille.", [this] {
        grille.setVisible (! grille.isVisible());
        grille.toFront (false);
    });
    dansLEntete (presetApres, 436, 28, "Le style suivant (plus rapide).", [this] { voisin (1); });
    dansLEntete (revenir, 736, 80, "Avant : rend les réglages d'avant le dernier style, avec tes retouches. Un second clic revient.", [this] { processor.revenir(); });
    auto* mode = boutons ({ 880, (m::header - 1 - m::row) / 2, 180, m::row }, "mode", { "Piste", "Mix" },
                          { texte ("Piste : pour un son, dosé par style et par rôle. Un clic sur une branche ouvre ses réglages."),
                            texte ("Mix : pour un morceau entier, en DJ. Un gros potard par effet, « Tenir » pour un coup bref, « Tout relâcher » pour tout rendre.") });
    mode->quandChange = [this] (int) { placer(); };
    contenu.addChildComponent (grille);
    grille.setBounds (m::margin, m::header + 4, largeurBase - 2 * m::margin, Grille::hauteur());

    // Les potards ont le double-clic = valeur par defaut par leur lien au parametre.
    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    placer();

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    if (width <= 0 || height <= 0)
    {
        // Premiere ouverture : la taille de base, ou moins si l'ecran est petit.
        float echelle = 1.0f;
        if (const auto* affichage = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            echelle = juce::jlimit (0.5f, 1.0f, juce::jmin ((float) affichage->userBounds.getWidth() * 0.9f / (float) largeurBase,
                                                              (float) affichage->userBounds.getHeight() * 0.85f / (float) hauteurBase));
        width = juce::roundToInt ((float) largeurBase * echelle);
        height = juce::roundToInt ((float) hauteurBase * echelle);
    }
    setResizable (true, true);
    setResizeLimits (largeurBase / 2, hauteurBase / 2, largeurBase * 2, hauteurBase * 2);
    if (auto* contrainte = getConstrainer())
        contrainte->setFixedAspectRatio ((double) largeurBase / (double) hauteurBase);
    setSize (width, height);
    ready = true;
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();
    ++processor.ecoutes;
    rafraichir();
    startTimerHz (30);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    --processor.ecoutes;
    setLookAndFeel (nullptr);
}

void PluginEditor::rafraichir()
{
    for (auto* a : arbres)
        a->rafraichir();
    seizePas.rafraichir();

    const bool pompe = processor.apvts.getRawParameterValue ("pompe_dose")->load() > 0.0f, temps = processor.apvts.getRawParameterValue ("pompe_sur")->load() > 0.5f;
    static const char* const sources[] = { "pas de kick", "Compost", "Drum Seq.", "Humus" };
    kick.montrer (! pompe ? juce::String() : temps ? juce::String ("la mesure") : juce::String (sources[juce::jlimit (0, 3, processor.sourceDuKick.load())]),
                  pompe ? 1.5f * (1.0f - processor.ouverturePompe.load()) : 0.0f);
    const float ouverture = processor.ouvertureDuLive.load();
    montee.montrer (ouverture > 0.0f ? juce::String ("Cosmogony monte") : juce::String(), ouverture);

    if (tics++ % 6 != 0)
        return;
    grille.rafraichir();
    const int n = processor.presetCourant();
    const auto nom = n == 0 ? juce::String ("Choisir un style") : texte (humus::preset (n).nom) + (processor.presetModifie() ? texte (" (modifié)") : juce::String());
    if (nom != presetNom.getButtonText())
        presetNom.setButtonText (nom);
    revenir.setEnabled (processor.peutRevenir());
}

void PluginEditor::placer()
{
    contenu.mode = processor.enMix() ? mix : piste;
    contenu.arbre = arbreChoisi;
    for (const auto& c : places)
        c.controle->setVisible (contenu.voit (c.mode, c.arbre) && (! c.si || c.si()));
    if (contenu.mode == mix)
        grille.setVisible (false);
    seizePas.rafraichir();
    contenu.repaint();
}

void PluginEditor::choisir (int arbre)
{
    if (arbre == arbreChoisi)
        return;
    arbreChoisi = arbre;
    placer();
}

void PluginEditor::voisin (int sens)
{
    // Du plus lent au plus rapide, comme dans la grille ; au bout, on repart de l'autre cote.
    std::array<int, (size_t) humus::nombreDePresets> ordre {};
    for (int i = 0; i < humus::nombreDePresets; ++i)
        ordre[(size_t) i] = i + 1;
    std::sort (ordre.begin(), ordre.end(), [] (int a, int b) { return std::pair (humus::preset (a).tempo, a) < std::pair (humus::preset (b).tempo, b); });
    const auto ici = std::find (ordre.begin(), ordre.end(), processor.presetCourant());
    const int nombre = humus::nombreDePresets, place = ici == ordre.end() ? (sens > 0 ? -1 : nombre) : (int) (ici - ordre.begin());
    processor.poserPreset (ordre[(size_t) ((place + sens + nombre) % nombre)]);
}

void PluginEditor::paint (juce::Graphics& g) { g.fillAll (couleurs::background); }

void PluginEditor::resized()
{
    if (ready && ! hote.ajuste())
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Ratio fixe : le contenu est dessine a sa taille de base puis mis a l'echelle (docs/PIEGES.md, « ratio fixe »).
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f,
                                                                       ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
