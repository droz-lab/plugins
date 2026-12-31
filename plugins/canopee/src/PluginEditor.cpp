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

// Quatre colonnes, une par arbre, dans l'ordre du signal.
constexpr int largeurColonne = 280, pasColonne = 296;
constexpr int colonne (int i) { return m::margin + i * pasColonne; }
constexpr int bas = 632; // le haut des cadres du bas : la pompe, l'espace, la sortie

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
    droz::ui::drawFooter (g, area, texte ("Le son traverse les arbres de gauche à droite. Chaque branche s'éclaire de ce que son effet ajoute. Double-clic sur un potard : valeur par défaut."));
    g.setColour (couleurs::line.withAlpha (0.7f));
    for (const auto& f : filets)
        g.fillRect (f);
    for (const auto& l : libelles)
    {
        g.setColour (l.titre ? couleurs::text : couleurs::dim);
        g.setFont (droz::ui::body (l.titre ? 15.0f : 12.0f));
        g.drawText (l.texte, l.zone, juce::Justification::centredLeft, true);
    }
    // La couleur de chaque role, la meme que dans Compost et Humus : un trait sous son bouton, epais sous le role choisi.
    for (int i = 0; roles != nullptr && i < roles->getNumChildComponents(); ++i)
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

void PluginEditor::titre (int x, int y, const char* nom, const char* metier)
{
    const auto t = texte (nom);
    const int l = juce::GlyphArrangement::getStringWidthInt (droz::ui::body (15.0f), t) + 10;
    contenu.libelles.add ({ { x, y, l, 22 }, t, true });
    contenu.libelles.add ({ { x + l, y + 1, largeurColonne - l, 22 }, texte (metier), false });
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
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

    for (int i = 0; i < canopee::Prises::nombre; ++i)
    {
        auto* a = arbres.add (new Arbre (p, i));
        contenu.addAndMakeVisible (a);
        a->setBounds (colonne (i), 96, largeurColonne, 340);
        if (i < 3)
            contenu.filets.add ({ colonne (i) + largeurColonne + 8, 448, 1, 164 });
    }
    contenu.filets.add ({ m::margin, bas - 10, largeurBase - 2 * m::margin, 1 });

    // --- Les quatre arbres
    constexpr int y = 446, yChoix = y + 28, yPotards = y + 62;
    const auto zoneChoix = [] (int i) { return juce::Rectangle<int> (colonne (i), yChoix, largeurColonne, m::row); };
    const auto zonePotards = [] (int i) { return juce::Rectangle<int> (colonne (i), yPotards, largeurColonne, 98); };

    titre (colonne (0), y, "Chêne", "la saturation");
    boutons (zoneChoix (0), "chene_type", { "Chaude", "Dure", texte ("Repliée") },
             { texte ("Écorce chaude : arrondit et épaissit, comme une lampe."), texte ("Écorce dure : écrase les crêtes, le grain de la tekno."),
               texte ("Écorce repliée : l'onde se replie sur elle-même, métallique et instable.") });
    rangee (zonePotards (0), { { "chene_dose", "Chêne", "La dose de saturation. À zéro, le son passe sans être touché. Le niveau reste à peu près égal.", " %" },
                               { "chene_couleur", "Couleur", "Ce que la saturation met en avant : le grave à gauche, l'aigu à droite.", " %" } });

    titre (colonne (1), y, "Tremble", "le mouvement");
    auto* sorte = boutons (zoneChoix (1), "tremble_type", { texte ("Chœur"), texte ("Trémolo"), "Phaser" },
                           { texte ("Chœur : des copies qui flottent autour du son, plus large et plus doux."), texte ("Trémolo : le volume bat, calé sur le tempo."),
                             texte ("Phaser : des creux qui se promènent dans le son.") });
    rangee (zonePotards (1), { { "tremble_dose", "Tremble", "La profondeur du mouvement. À zéro, rien ne bouge.", " %" },
                               { "tremble_vitesse", "Vitesse", "Le nombre d'allers-retours par seconde.", " Hz" } });
    auto* vitesse = potards.getLast();
    auto* duree = potard (vitesse->getBounds(), { "tremble_pas", "Vitesse", "La durée d'un battement, calée sur le tempo du morceau.", "" });
    const auto montrerVitesse = [vitesse, duree] (int rang) {
        vitesse->setVisible (rang != canopee::Tremble::tremolo);
        duree->setVisible (rang == canopee::Tremble::tremolo);
    };
    sorte->quandChange = montrerVitesse;
    montrerVitesse (sorte->valeur());

    titre (colonne (2), y, "Saule", "le délai");
    boutons (zoneChoix (2), "saule_type", { "Ping-pong", texte ("Stéréo"), "Bande" },
             { texte ("Ping-pong : les répétitions vont de gauche à droite."), texte ("Stéréo : chaque répétition reste à la place du son."),
               texte ("Bande : l'écho du dub, qui s'use, sature un peu et glisse en hauteur quand le temps change.") });
    rangee (zonePotards (2), { { "saule_dose", "Saule", "Le délai : combien de son y entre. Le baisser laisse finir les répétitions. Espace le règle aussi.", " %" },
                               { "saule_pas", "Temps", "La durée entre deux répétitions, calée sur le tempo du morceau.", "" },
                               { "saule_retours", "Retours", "Le nombre de répétitions : une seule à gauche, presque sans fin à droite.", " %" },
                               { "saule_couleur", "Couleur", "Des répétitions sombres à gauche, claires à droite.", " %" } });

    titre (colonne (3), y, "Séquoia", "la réverbe");
    contenu.libelles.add ({ zoneChoix (3), texte ("De la petite pièce à l'espace immense."), false });
    rangee (zonePotards (3), { { "sequoia_dose", "Séquoia", "La réverbe : combien de son y entre. Le baisser laisse finir la queue. Espace le règle aussi.", " %" },
                               { "sequoia_taille", "Taille", "De la petite pièce à l'espace immense.", " %" },
                               { "sequoia_couleur", "Couleur", "Une queue sombre à gauche, claire à droite.", " %" },
                               { "sequoia_recul", "Recul", "Le silence avant la réverbe : le son reste devant, l'espace arrive derrière.", " ms" } });

    // --- Le bas : la pompe sous le chene et le tremble, l'espace sous le saule, la sortie sous le sequoia
    titre (colonne (0), bas, "Pompe", "le son s'écarte du kick");
    kick.setBounds (colonne (0) + 190, bas, largeurColonne - 190, 22);
    contenu.addAndMakeVisible (kick);
    boutons ({ colonne (0), bas + 34, largeurColonne, m::row }, "pompe_sur", { "Kick", "Chaque temps" },
             { texte ("À chaque kick du live : celui d'un Humus Batterie, ou celui du Droz Drum Sequencer si Compost ne joue pas. Pas de kick, pas de pompe."),
               texte ("À chaque temps de la mesure, même sans kick.") });
    boutons ({ colonne (0), bas + 68, largeurColonne, m::row }, "pompe_cible", { "Queues", "Tout" },
             { texte ("Seuls le saule et le séquoia baissent : le son direct reste entier."),
               texte ("Tout le son baisse, l'effet de pompe de la techno et de la house. Avec le rôle Batterie, les coups restent entiers.") });
    rangee ({ colonne (1), bas + 22, largeurColonne, 98 }, { { "pompe_dose", "Pompe", "De combien le son baisse quand le kick frappe. À zéro, pas de pompe.", " %" },
                                                             { "pompe_retour", "Retour", "Le temps que met le son à revenir, en temps de la mesure.", " t" } });

    titre (colonne (2), bas, "Espace", "les queues ensemble");
    montee.setBounds (colonne (2) + 170, bas, largeurColonne - 170, 22);
    contenu.addAndMakeVisible (montee);
    potard ({ colonne (2) + largeurColonne / 2 - 42, bas + 22, 84, 104 },
            { "m_espace", "Espace", "Le saule et le séquoia d'un seul geste : rien à gauche, leurs doses telles quelles au milieu, le double à droite. Une montée de Cosmogony les ouvre aussi.", " %" });

    titre (colonne (3), bas, "Sortie", "");
    boutons ({ colonne (3), bas + 50, 176, m::row }, "sortie", { "Son et queues", "Queues seules" },
             { texte ("Sur la piste du son : le son direct et ses queues."), texte ("Sur une piste de retour : le délai et la réverbe seuls, sans le son direct.") });
    potard ({ colonne (3) + 190, bas + 22, 84, 104 }, { "volume", "Volume", "Le niveau de sortie.", " dB" });

    // --- Dans l'en-tete : le preset a gauche du nom, « Avant » a droite. En dernier : la grille se pose par-dessus tout.
    const auto placer = [this] (juce::TextButton& b, int x, int largeur, const char* bulle, std::function<void()> clic) {
        b.setTooltip (texte (bulle));
        b.onClick = std::move (clic);
        b.setBounds (x, (m::header - 1 - m::row) / 2, largeur, m::row);
        contenu.addAndMakeVisible (b);
    };
    placer (presetAvant, 140, 28, "Le style précédent (plus lent).", [this] { voisin (-1); });
    placer (presetNom, 172, 260, "Le style des effets. Un clic ouvre la grille.", [this] {
        grille.setVisible (! grille.isVisible());
        grille.toFront (false);
    });
    placer (presetApres, 436, 28, "Le style suivant (plus rapide).", [this] { voisin (1); });
    placer (revenir, 736, 80, "Avant : rend les réglages d'avant le dernier style, avec tes retouches. Un second clic revient.", [this] { processor.revenir(); });
    contenu.addChildComponent (grille);
    grille.setBounds (m::margin, m::header + 4, largeurBase - 2 * m::margin, Grille::hauteur());

    // Les potards ont le double-clic = valeur par defaut par leur lien au parametre.
    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    if (width <= 0 || height <= 0)
    {
        // Premiere ouverture : la taille de base, ou moins si l'ecran est petit.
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
