#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p)
{
    struct Reglage { const char* id; const char* nom; const char* aide; const char* suffixe; };
    static const Reglage reglages[nombre] = {
        { "energie", "Énergie", "Densité, ouverture et niveau de tous les générateurs qui écoutent (sauf pistes verrouillées).", " %" },
        { "tonique", "Tonique", "La tonalité de tout le live, appliquée à la quantification choisie.", "" },
        { "mode", "Mode", "La couleur de la gamme suivie par les générateurs.", "" },
        { "transposition", "Transposition", "Tout le live monte ou descend d'un geste, en demi-tons.", " dt" },
        { "quantification", "Quantif.", "Quand un ordre armé tombe : tout de suite, au temps, à la mesure, en fin de grille ou de cycle.", "" },
        { "montee", "Montée", "Longueur de la montée avant l'impact d'un drop, en mesures.", " mes" },
        { "respiration", "Respiration", "Le vide juste avant l'impact.", "" },
        { "intensite", "Intensité", "Force du drop : 1 très léger, 3 naturel, 5 abusé.", "" },
    };
    for (int i = 0; i < nombre; ++i)
    {
        const auto& r = reglages[i];
        knobs[(size_t) i] = std::make_unique<droz::ui::Knob> (juce::String::fromUTF8 (r.nom),
            juce::String::fromUTF8 (r.aide) + juce::String::fromUTF8 (" Double-clic : valeur par défaut."), r.suffixe);
        attachments[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, r.id, knobs[(size_t) i]->slider);
        addAndMakeVisible (*knobs[(size_t) i]);
    }

    const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
    boutonDrop.setButtonText ("Drop");
    boutonDrop.setTooltip (u8 ("Lance un drop : la montée part à la prochaine mesure, puis la respiration et l'impact. Note MIDI 36 (do 1)."));
    boutonDrop.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::drop }); };
    boutonAnnuler.setButtonText ("Annuler");
    boutonAnnuler.setTooltip (u8 ("Annule le drop avant l'impact. Note MIDI 37."));
    boutonAnnuler.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::annulerDrop }); };
    addAndMakeVisible (boutonDrop);
    addAndMakeVisible (boutonAnnuler);

    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        auto& b = cases[(size_t) i];
        b.setButtonText (juce::String (i + 1));
        b.setTooltip (u8 ("Snapshot ") + juce::String (i + 1)
                      + u8 (". Clic : rappel à la quantification (ou à l'impact pendant un drop). Case vide ou Maj+clic : garder l'état actuel ici. Note MIDI ")
                      + juce::String (48 + i) + ".");
        b.onClick = [this, i] { clicCase (i); };
        addAndMakeVisible (b);
    }
    avecTonalite.setButtonText (u8 ("Avec tonalité"));
    avecTonalite.setTooltip (u8 ("Les snapshots gardés à partir de maintenant changent aussi la tonalité quand on les rappelle."));
    addAndMakeVisible (avecTonalite);
    fondu.addItemList ({ "Bascule nette", "Glisse 1 mesure", "Glisse 2 mesures", "Glisse 4 mesures", "Glisse 8 mesures" }, 1);
    fondu.setSelectedId (1, juce::dontSendNotification);
    fondu.setTooltip (u8 ("Comment les prochains snapshots gardés arrivent : d'un coup, ou en glissant sur quelques mesures."));
    addAndMakeVisible (fondu);

    boutonRec.setButtonText ("Rec geste");
    boutonRec.setTooltip (u8 ("Enregistre un geste sur l'énergie : appuie, bouge le potard Énergie, il boucle. L'enregistrement part à la prochaine mesure. Rappuyer pendant l'enregistrement = boucler tout de suite."));
    boutonRec.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::recGeste }); };
    boutonEffacer.setButtonText ("Effacer");
    boutonEffacer.setTooltip (u8 ("Efface le geste : l'énergie revient au potard."));
    boutonEffacer.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::effacerGeste }); };
    longueurGeste.addItemList ({ "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 1);
    longueurGeste.setSelectedId (2, juce::dontSendNotification);
    longueurGeste.setTooltip (u8 ("Longueur de la boucle du prochain geste. 2 mesures par défaut."));
    longueurGeste.onChange = [this]
    {
        static const int8_t l[] = { 1, 2, 4, 8, 16 };
        processor.envoyer ({ PluginProcessor::Ordre::longueurGeste, l[juce::jlimit (0, 4, longueurGeste.getSelectedItemIndex())] });
    };
    addAndMakeVisible (boutonRec);
    addAndMakeVisible (boutonEffacer);
    addAndMakeVisible (longueurGeste);
    boutonLaunchpad.setButtonText ("Launchpad Mini");
    boutonLaunchpad.setTooltip (u8 ("Allumé : les notes reçues sont celles d'un Launchpad Mini (page master) et ses voyants s'allument. "
                                    "Rangées 1-2 : snapshots, rangée 3 : verrous des bus, rangée du haut : Drop, Annuler, Rec, Effacer ; "
                                    "bouton de côté du bas tenu = garder. Éteint : note 36 drop, 37 annuler, 48 à 63 snapshots."));
    boutonLaunchpad.setToggleState (processor.launchpad.load(), juce::dontSendNotification);
    boutonLaunchpad.onClick = [this] { processor.launchpad = boutonLaunchpad.getToggleState(); };
    addAndMakeVisible (boutonLaunchpad);

    static const char* nomsBus[] = { "Kick/Snare", "Basse", "Hats", "Percs", "Pads", "Accords", "Leads", "FX" };
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        auto& v = verrous[(size_t) b];
        v.setButtonText (nomsBus[b]);
        v.setTooltip (u8 ("Verrou du bus ") + juce::String (b + 1) + " (" + nomsBus[b]
                      + u8 (") : allumé, ce bus garde l'énergie de son curseur et ne suit plus l'énergie générale ni les drops."));
        v.setToggleState (processor.busVerrou[(size_t) b].load(), juce::dontSendNotification);
        v.onClick = [this, b] { envoyerBus (b); };
        addAndMakeVisible (v);
        auto& s = curseursBus[(size_t) b];
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRange (0.0, 100.0, 1.0);
        s.setDoubleClickReturnValue (true, 50.0);
        s.setValue (processor.busValeur[(size_t) b].load() * 100.0, juce::dontSendNotification);
        s.setTooltip (u8 ("Énergie du bus ") + juce::String (b + 1) + u8 (" quand il est verrouillé. Double-clic : 50 %."));
        s.onValueChange = [this, b] { envoyerBus (b); };
        addAndMakeVisible (s);
    }

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (720, 520, 1600, 1200);
    setSize (width, height);
    ready = true;
    timerCallback();
    startTimerHz (15);
}

void PluginEditor::clicCase (int i)
{
    const bool pleine = (processor.snapshotsPleins.load() >> i) & 1u;
    if (! pleine || juce::ModifierKeys::getCurrentModifiers().isShiftDown())
    {
        static const uint8_t mesures[] = { 0, 1, 2, 4, 8 };
        PluginProcessor::Commande c { PluginProcessor::Ordre::sauverSnapshot, (int8_t) i, (int8_t) (avecTonalite.getToggleState() ? 1 : 0),
                                      mesures[juce::jlimit (0, 4, fondu.getSelectedItemIndex())] };
        processor.envoyer (c);
    }
    else
        processor.envoyer ({ PluginProcessor::Ordre::armerSnapshot, (int8_t) i });
}

void PluginEditor::envoyerBus (int b)
{
    processor.envoyer ({ PluginProcessor::Ordre::verrouBus, (int8_t) b, (int8_t) (verrous[(size_t) b].getToggleState() ? 1 : 0), 0,
                         (float) curseursBus[(size_t) b].getValue() * 0.01f });
}

void PluginEditor::timerCallback()
{
    // Un snapshot rappele peut changer les verrous : l'ecran suit (sauf le curseur qu'on tient).
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        verrous[(size_t) b].setToggleState (processor.busVerrou[(size_t) b].load(), juce::dontSendNotification);
        auto& s = curseursBus[(size_t) b];
        if (! s.isMouseButtonDown())
            s.setValue (processor.busValeur[(size_t) b].load() * 100.0, juce::dontSendNotification);
        s.setAlpha (verrous[(size_t) b].getToggleState() ? 1.0f : 0.45f);
    }
    const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
    const uint32_t pleins = processor.snapshotsPleins.load();
    const int arme = processor.snapshotArme.load(), courant = processor.snapshotCourant.load();
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        auto& b = cases[(size_t) i];
        b.setToggleState (i == courant || (i == arme && (juce::Time::getMillisecondCounter() / 250) % 2 == 0), juce::dontSendNotification);
        b.setAlpha (((pleins >> i) & 1u) ? 1.0f : 0.45f);
    }
    const int pg = processor.phaseGeste.load(); // 0 vide, 1 attente, 2 enregistre, 3 boucle
    boutonRec.setToggleState (pg == 3 || ((pg == 1 || pg == 2) && (juce::Time::getMillisecondCounter() / 250) % 2 == 0), juce::dontSendNotification);
    boutonRec.setButtonText (pg == 2 ? "Rec " + juce::String (juce::roundToInt (processor.progressionGeste.load() * 100.0f)) + " %"
                                     : (pg == 3 ? juce::String::fromUTF8 ("Geste en boucle") : juce::String ("Rec geste")));
    const int phase = processor.phaseDrop.load();
    boutonDrop.setToggleState (phase != 0, juce::dontSendNotification);

    static const char* notes[] = { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" };
    static const char* modes[] = { "majeur", "mineur", "dorien", "phrygien", "lydien", "mixolydien", "locrien", "mineur harmonique" };
    static const char* phases[] = { "", "montée", "respiration", "impact" };
    juce::String s = u8 (notes[juce::jlimit (0, 11, processor.toniqueEntendue.load())]) + " " + modes[juce::jlimit (0, 7, processor.modeEntendu.load())];
    if (const int t = processor.transpoEntendue.load(); t != 0)
        s << (t > 0 ? " +" : " ") << t;
    if (processor.tonaliteEnAttente.load())
        s << u8 (" (changement armé)");
    s << u8 ("  ·  énergie ") << juce::roundToInt (processor.energieEntendue.load() * 100.0f) << " %";
    if (phase > 0 && phase < 4)
        s << "  ·  drop : " << u8 (phases[phase]);
    s << "  ·  Boson : " << (! processor.actif.load() ? u8 ("attend que l'hôte lance l'audio")
                             : processor.meneur.load() ? u8 ("publie") : u8 ("un autre Cosmogony mène"))
      << (processor.bosonPartage() ? "" : u8 (" (local)"));
    if (const int port = processor.portOsc(); port > 0)
        s << "  ·  OSC " << port << " (" << (int) processor.messagesOsc() << ")";
    if (s != etat)
    {
        etat = s;
        repaint (getLocalBounds().removeFromBottom (droz::ui::metrics::footer));
    }
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);

    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto name = juce::String::fromUTF8 ("Droz Cosmogony");
    if (name.startsWithIgnoreCase ("droz "))
        name = name.substring (5);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);
    // Pied : ce que les autres plugins entendent (tonalite, energie, drop, Boson).
    droz::ui::drawFooter (g, area, etat);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    namespace m = droz::ui::metrics;
    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    // Rangee 1 : les 8 reglages.
    auto haut = area.removeFromTop (m::knobHeight);
    const int largeur = haut.getWidth() / nombre;
    for (int i = 0; i < nombre; ++i)
        knobs[(size_t) i]->setBounds (haut.removeFromLeft (largeur).withSizeKeepingCentre (juce::jmin (largeur, m::knobWidth), m::knobHeight));

    // Rangee 2 : drop.
    area.removeFromTop (m::gap);
    auto ligne = area.removeFromTop (m::row);
    boutonDrop.setBounds (ligne.removeFromLeft (120));
    ligne.removeFromLeft (m::gap);
    boutonAnnuler.setBounds (ligne.removeFromLeft (96));
    fondu.setBounds (ligne.removeFromRight (160));
    ligne.removeFromRight (m::gap);
    avecTonalite.setBounds (ligne.removeFromRight (140));

    // Rangee 3 : geste.
    area.removeFromTop (m::gap);
    auto ligneGeste = area.removeFromTop (m::row);
    boutonRec.setBounds (ligneGeste.removeFromLeft (120));
    ligneGeste.removeFromLeft (m::gap);
    boutonEffacer.setBounds (ligneGeste.removeFromLeft (96));
    ligneGeste.removeFromLeft (m::gap);
    longueurGeste.setBounds (ligneGeste.removeFromLeft (140));
    boutonLaunchpad.setBounds (ligneGeste.removeFromRight (160));

    // Rangees 4 et 5 : les 16 snapshots, deux fois huit.
    area.removeFromTop (m::gap);
    const int l = (area.getWidth() - 7 * m::gap / 2) / 8;
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        const int x = area.getX() + (i % 8) * (l + m::gap / 2);
        const int y = area.getY() + (i / 8) * (m::row * 2 + m::gap / 2);
        cases[(size_t) i].setBounds (x, y, l, m::row * 2);
    }

    // Rangee 6 : energie par bus, alignee sur les colonnes des snapshots.
    const int yBus = area.getY() + 2 * (m::row * 2 + m::gap / 2) + m::gap;
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const int x = area.getX() + b * (l + m::gap / 2);
        verrous[(size_t) b].setBounds (x, yBus, l, m::row);
        curseursBus[(size_t) b].setBounds (x, yBus + m::row + 4, l, m::row);
    }

}
