// Planche de l'habillage : tous les controles de droz::ui sur une image, sans DAW.
//   droz_ui_planche docs/habillage.png [--echelle 2]
//   droz_ui_planche docs/habillage-serie.png --serie      (les controles communs de la serie du live)
//   droz_ui_planche docs/habillage-fond.png --fond --echelle 1.5  (fond tire des tableaux, sable, papier)
//   droz_ui_planche_vegetal docs/habillage-vegetal.png  (la meme planche dans l'habillage vegetal, Humus)
//   droz_ui_planche_terre docs/habillage-terre.png  (et dans l'habillage terre, Compost)
// Sert a regler l'habillage et a le montrer. Aucun plugin n'en depend.

#include <droz/boutons.h>
#include <droz/controles.h>
#include <droz/fond.h>
#include <droz/icones.h>
#include <droz/ui.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <utility>
#include <vector>

namespace
{
using namespace droz::ui;

// Exemple de visuel : une onde (la matiere, en blanc) et une tete de lecture (ce qui joue, en orange).
struct Onde final : Visual
{
    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override
    {
        const int pas = 16;
        g.setColour (colours::line);
        for (int i = 1; i < pas; ++i)
            g.fillRect (area.getX() + area.getWidth() * (float) i / (float) pas, area.getY(), 1.0f, area.getHeight());

        juce::Path onde;
        for (int x = 0; x <= (int) area.getWidth(); x += 2)
        {
            const float t = (float) x / area.getWidth();
            const float y = area.getCentreY() - area.getHeight() * 0.36f * std::sin (t * 12.566f) * (0.25f + 0.75f * t);
            if (x == 0)
                onde.startNewSubPath (area.getX(), y);
            else
                onde.lineTo (area.getX() + (float) x, y);
        }
        g.setColour (colours::text);
        g.strokePath (onde, juce::PathStrokeType (metrics::stroke));

        const float tete = area.getX() + area.getWidth() * (float) std::fmod (0.3125 + seconds * 0.5, 1.0);
        g.setColour (colours::accent);
        g.fillRect (tete - 1.0f, area.getY(), metrics::stroke, area.getHeight());
    }
};

struct Planche final : juce::Component
{
    Planche()
    {
        for (auto* k : { &taux, &profondeur, &forme, &melange })
            addAndMakeVisible (*k);
        taux.slider.setRange (0.0, 1.0, 0.01);
        taux.slider.setValue (0.25);
        profondeur.slider.setRange (0.0, 100.0, 1.0);
        profondeur.slider.setValue (70.0);
        forme.slider.setRange (-1.0, 1.0, 0.01);
        forme.slider.setValue (-0.4);
        melange.slider.setRange (0.0, 100.0, 1.0);
        melange.slider.setValue (100.0);
        melange.slider.setEnabled (false);

        horizontal.setRange (0.0, 1.0);
        horizontal.setValue (0.62);
        vertical.setRange (0.0, 1.0);
        vertical.setValue (0.4);
        division.addItemList ({ "1/4", "1/8", "1/16", "1/16T", "1/32" }, 1);
        division.setSelectedId (3);
        synchro.setToggleState (true, juce::dontSendNotification);
        b.setToggleState (true, juce::dontSendNotification);
        for (auto* c : std::initializer_list<juce::Component*> { &horizontal, &vertical, &division, &synchro, &libre, &a, &b, &visuel, &gestes })
            addAndMakeVisible (*c);

        setLookAndFeel (&look);
        setSize (640, 548);
    }

    ~Planche() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (colours::background);
        auto area = drawHeader (g, getLocalBounds(), "Planche", "0.1.0");
        area = drawFooter (g, area, juce::String::fromUTF8 ("140 BPM  -  synchro hôte  -  pied : état, aide, tempo"));
        area.reduce (metrics::margin, metrics::margin);
        area.removeFromTop (120 + metrics::gap);
        area.removeFromTop (metrics::knobHeight + metrics::gap);
        drawPanel (g, area.removeFromLeft (300), juce::String::fromUTF8 ("Réglages"));
        area.removeFromLeft (metrics::gap);
        drawPanel (g, area, "Couleurs");
        std::vector<std::pair<const char*, juce::Colour>> nuancier { { "background", colours::background }, { "panel", colours::panel },
            { "line", colours::line }, { "dim", colours::dim }, { "text", colours::text }, { "accent", colours::accent } };
        if constexpr (vegetal)
        {
            nuancier.push_back ({ "valeur", colours::valeur });
            nuancier.push_back ({ "choix", colours::choix });
        }
        auto zone = area.reduced (metrics::gap).withTrimmedTop (18);
        for (const auto& [nom, teinte] : nuancier)
        {
            auto ligne = zone.removeFromTop (vegetal ? 17 : 20);
            const auto pastille = ligne.removeFromLeft (28).reduced (0, 3).toFloat();
            g.setColour (teinte);
            g.fillRoundedRectangle (pastille, 2.0f);
            g.setColour (colours::line);
            g.drawRoundedRectangle (pastille, 2.0f, 1.0f);
            g.setColour (colours::text);
            g.setFont (body (12.0f));
            g.drawText (juce::String (nom) + "  #" + teinte.toDisplayString (false), ligne.withTrimmedLeft (8), juce::Justification::centredLeft);
        }
        // Couleurs de pistes (plusieurs courbes dans un meme visuel).
        zone.removeFromTop (4);
        auto pistes = zone.removeFromTop (20);
        g.setColour (colours::dim);
        g.setFont (body (12.0f));
        g.drawText (vegetal ? "role (r)" : "track (i)", pistes.removeFromRight (64), juce::Justification::centredRight);
        for (int i = 0; i < colours::trackCount; ++i)
        {
            const auto pastille = pistes.removeFromLeft (24).reduced (2, 3).toFloat();
            g.setColour (vegetal ? colours::role ((colours::Role) i) : colours::track (i));
            g.fillRoundedRectangle (pastille, 2.0f);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        area.removeFromTop (metrics::header);
        area.removeFromBottom (metrics::footer);
        area.reduce (metrics::margin, metrics::margin);
        visuel.setBounds (area.removeFromTop (120));
        area.removeFromTop (metrics::gap);

        auto potards = area.removeFromTop (metrics::knobHeight);
        for (auto* k : { &taux, &profondeur, &forme, &melange })
        {
            k->setBounds (potards.removeFromLeft (metrics::knobWidth));
            potards.removeFromLeft (metrics::gap);
        }
        vertical.setBounds (potards.removeFromLeft (metrics::row));
        area.removeFromTop (metrics::gap);

        auto reglages = area.removeFromLeft (300).reduced (metrics::gap).withTrimmedTop (18);
        auto ligne = reglages.removeFromTop (metrics::row);
        division.setBounds (ligne.removeFromLeft (110));
        ligne.removeFromLeft (metrics::gap);
        a.setBounds (ligne.removeFromLeft (48));
        ligne.removeFromLeft (4);
        b.setBounds (ligne.removeFromLeft (48));
        reglages.removeFromTop (metrics::gap);
        ligne = reglages.removeFromTop (metrics::row);
        synchro.setBounds (ligne.removeFromLeft (130));
        libre.setBounds (ligne);
        reglages.removeFromTop (metrics::gap);
        horizontal.setBounds (reglages.removeFromTop (metrics::row));
        reglages.removeFromTop (metrics::gap);
        gestes.setBounds (reglages.removeFromTop (metrics::row));
    }

    LookAndFeel look;
    Onde visuel;
    Knob taux { "Taux", "", "" }, profondeur { "Profondeur", "", " %" }, forme { "Forme", "", "" }, melange { juce::String::fromUTF8 ("Mélange"), "", " %" };
    juce::Slider horizontal { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::Slider vertical { juce::Slider::LinearVertical, juce::Slider::NoTextBox };
    juce::ComboBox division;
    juce::ToggleButton synchro { "Synchro" }, libre { "Libre" };
    juce::TextButton a { "A" }, b { "B" };
    // Un choix sans liste (droz/boutons.h) : la rangee de boutons reliee a un parametre a choix.
    juce::AudioParameterChoice geste { juce::ParameterID { "geste", 1 }, "Geste",
                                       { juce::String::fromUTF8 ("Frappé"), juce::String::fromUTF8 ("Pincé"), juce::String::fromUTF8 ("Soufflé"), "Tenu" }, 1 };
    Boutons gestes { geste, geste.choices, { 0, 1, 2, 3 }, {} };
};

// Les controles de la serie du live (droz/controles.h) : Cosmogony, Drum Sequencer, Orbiter, Biocycles, Oreille.
struct PlancheSerie final : juce::Component
{
    static juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    PlancheSerie()
    {
        look.curseursPoint = true;
        const std::pair<Reglage, juce::Colour> tous[] = {
            { Reglage::energie, colours::accent }, { Reglage::vie, colours::evolution }, { Reglage::densite, colours::accent },
            { Reglage::complexite, colours::accent }, { Reglage::symetrie, colours::accent }, { Reglage::swing, colours::accent },
            { Reglage::humain, colours::accent }, { Reglage::cycle, colours::evolution }, { Reglage::registre, colours::hauteur },
            { Reglage::clave, colours::accent }, { Reglage::surprise, colours::variation }, { Reglage::intensite, colours::fill },
            { Reglage::tempo, colours::accent }, { Reglage::volume, colours::accent } };
        const float valeurs[] = { 0.7f, 0.6f, 0.5f, 0.4f, 0.35f, 0.55f, 0.3f, 0.5f, 0.65f, 0.8f, 0.45f, 0.75f, 0.5f, 0.6f };
        for (int i = 0; i < 14; ++i)
        {
            auto* c = curseurs.add (new Curseur (tous[i].second, tous[i].first));
            c->setRange (0.0, 1.0);
            c->setValue (valeurs[i], juce::dontSendNotification);
            addAndMakeVisible (c);
        }
        curseurs[13]->setEnabled (false);
        allume.setToggleState (true, juce::dontSendNotification);
        pad.setAxes (&x, fr ("ÉNERGIE"), &y, "VIE");
        for (auto* c : std::initializer_list<juce::Component*> { &eteint, &allume, &pad, &grandes, &reduites, &info, &annuler, &retablir, &engrenage, &de, &biblio, &flocon, &samples })
            addAndMakeVisible (*c);
        const auto lire = [] (int i) {
            static const char* noms[] = { "Intro sombre", "Groove", "Montée", "Drop A" };
            CaseMemoire m;
            m.pleine = i < 4;
            m.active = i == 1;
            m.attente = i == 3;
            if (m.pleine)
            {
                m.nom = fr (noms[i]);
                m.couleur = colours::memoire (i * 2 + 1);
            }
            return m;
        };
        grandes.lire = lire;
        reduites.lire = lire;
        setLookAndFeel (&look);
        setSize (900, 560);
        grandes.suivre();
        reduites.suivre();
    }
    ~PlancheSerie() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (colours::background);
        drawHeader (g, getLocalBounds(), fr ("Série du live"), "");
        static const char* noms[] = { "Énergie", "Vie", "Densité", "Complexité", "Symétrie", "Swing", "Humain", "Cycle", "Registre", "Clave", "Surprise", "Intensité", "Tempo", "Volume" };
        g.setFont (body (12.0f));
        g.setColour (colours::text);
        for (int i = 0; i < curseurs.size(); ++i)
            g.drawText (fr (noms[i]), curseurs[i]->getBounds().translated (-80, 0).withWidth (74), juce::Justification::centredLeft);
        g.setFont (caps (9.0f));
        g.setColour (colours::dim);
        for (const auto& t : { std::pair<int, const char*> { 60, "CHOIX, GESTES" }, { 124, "PAD XY" }, { 326, "MÉMOIRES" }, { 474, "MÉMOIRES, VERSION RÉDUITE" } })
            g.drawText (fr (t.second), 330, t.first, 300, 14, juce::Justification::centredLeft);
        const std::pair<juce::Colour, const char*> sens[] = { { colours::accent, "joue / réglé ici" }, { colours::variation, "varie / vient d'ailleurs" },
            { colours::evolution, "change avec le temps" }, { colours::fill, "fill, rupture" }, { colours::hauteur, "hauteur, courbe" }, { colours::enregistre, "enregistre, erreur" } };
        for (int i = 0; i < 6; ++i)
        {
            const float yy = 146.0f + 27.0f * (float) i;
            dessinerPoint (g, { 672.0f, yy + 8.0f }, sens[i].first);
            g.setFont (body (12.0f));
            g.setColour (colours::text);
            g.drawText (fr (sens[i].second), 690, (int) yy, 200, 16, juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        for (int i = 0; i < curseurs.size(); ++i)
            curseurs[i]->setBounds (96, 60 + 34 * i, 210, 24);
        auto l = juce::Rectangle<int> (330, 80, 540, 24);
        eteint.setBounds (l.removeFromLeft (64));
        l.removeFromLeft (4);
        allume.setBounds (l.removeFromLeft (64));
        l.removeFromLeft (16);
        for (auto* b : { &de, &biblio, &flocon, &samples })
        {
            b->setBounds (l.removeFromLeft (b == &flocon || b == &samples ? 28 : 92));
            l.removeFromLeft (6);
        }
        l.removeFromLeft (8);
        info.setBounds (l.removeFromLeft (16).withSizeKeepingCentre (16, 16));
        for (auto* b : { &engrenage, &retablir, &annuler })
        {
            b->setBounds (l.removeFromRight (28));
            l.removeFromRight (4);
        }
        pad.setBounds (330, 144, 320, 170);
        grandes.setBounds (330, 346, 540, 116);
        reduites.setBounds (330, 494, 540, 48);
    }

    LookAndFeel look;
    juce::AudioParameterFloat x { juce::ParameterID { "x", 1 }, "x", { 0.0f, 100.0f, 1.0f }, 70.0f, juce::AudioParameterFloatAttributes().withLabel ("%") };
    juce::AudioParameterFloat y { juce::ParameterID { "y", 1 }, "y", { 0.0f, 100.0f, 1.0f }, 60.0f, juce::AudioParameterFloatAttributes().withLabel ("%") };
    juce::OwnedArray<Curseur> curseurs;
    juce::TextButton eteint { "Mesure" }, allume { "Cycle" };
    PadXY pad;
    GrilleMemoires grandes, reduites;
    PointInfo info;
    BoutonIcone annuler { BoutonIcone::Icone::annuler }, retablir { BoutonIcone::Icone::retablir }, engrenage { BoutonIcone::Icone::engrenage };
    BoutonIcone de { BoutonIcone::Icone::de, "Varier" }, biblio { BoutonIcone::Icone::bibliotheque, "Choisir" }, flocon { BoutonIcone::Icone::flocon }, samples { BoutonIcone::Icone::samples };
};

// Le fond tire des tableaux, avec de vrais controles dessus, le sable parmi les couleurs de pistes et la paire papier / encre.
struct PlancheFond final : juce::Component
{
    PlancheFond()
    {
        for (auto* k : { &a, &b, &c })
        {
            k->slider.setRange (0.0, 1.0, 0.01);
            addAndMakeVisible (*k);
        }
        a.slider.setValue (0.7);
        b.slider.setValue (0.35);
        c.slider.setValue (0.5);
        addAndMakeVisible (visuel);
        setLookAndFeel (&look);
        setSize (960, 600);
    }
    ~PlancheFond() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        fond.dessiner (g, getLocalBounds());
        drawHeader (g, getLocalBounds(), "Fond", "");
        drawFooter (g, getLocalBounds(), juce::String::fromUTF8 ("Fond tiré d'un tableau de Clara  -  texte et libellés lisibles partout"));
        const auto voix = [&g] (juce::Rectangle<int> zone, bool papier)
        {
            g.setColour (papier ? colours::papier : colours::panel);
            g.fillRoundedRectangle (zone.toFloat(), metrics::corner);
            g.setFont (caps (9.0f));
            g.setColour (papier ? colours::encre : colours::dim);
            g.drawText (papier ? "PAPIER, ENCRE" : "PISTES + SABLE", zone.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft);
            auto rangs = zone.reduced (12).withTrimmedTop (22);
            for (int i = 0; i <= colours::trackCount; ++i)
            {
                const auto teinte = i < colours::trackCount ? colours::track (i) : colours::sable;
                auto r = rangs.removeFromTop (16);
                g.setColour (papier ? colours::surPapier (teinte) : teinte);
                g.fillRect (r.removeFromLeft (150).withSizeKeepingCentre (150, 3));
                g.setFont (body (12.0f));
                g.setColour (papier ? colours::encre : colours::text);
                g.drawText (i < colours::trackCount ? "track (" + juce::String (i) + ")" : juce::String ("sable"), r.withTrimmedLeft (10), juce::Justification::centredLeft);
            }
        };
        voix ({ 16, 380, 260, 190 }, false);
        voix ({ 292, 380, 260, 190 }, true);
    }

    void resized() override
    {
        visuel.setBounds (16, 60, 536, 150);
        int x = 16;
        for (auto* k : { &a, &b, &c })
        {
            k->setBounds (x, 236, metrics::knobWidth, metrics::knobHeight);
            x += metrics::knobWidth + metrics::gap;
        }
    }

    LookAndFeel look;
    Fond fond;
    Onde visuel;
    Knob a { "Taux", "", "" }, b { "Forme", "", "" }, c { juce::String::fromUTF8 ("Mélange"), "", "" };
};
} // namespace

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf ("usage : droz_ui_planche <image.png> [--echelle 2]\n");
        return 2;
    }
    float echelle = 2.0f;
    for (int i = 2; i + 1 < argc; ++i)
        if (juce::String (argv[i]) == "--echelle")
            echelle = juce::String (argv[i + 1]).getFloatValue();

    bool serie = false, fond = false;
    for (int i = 2; i < argc; ++i)
    {
        serie = serie || juce::String (argv[i]) == "--serie";
        fond = fond || juce::String (argv[i]) == "--fond";
    }

    juce::ScopedJuceInitialiser_GUI gui;
    int code = 0;
    {
        const auto pointeur = fond ? std::unique_ptr<juce::Component> (new PlancheFond()) : serie ? std::unique_ptr<juce::Component> (new PlancheSerie()) : std::unique_ptr<juce::Component> (new Planche());
        auto& planche = *pointeur;
        const auto image = planche.createComponentSnapshot (planche.getLocalBounds(), true, echelle);
        juce::File fichier (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[1])));
        fichier.deleteFile();
        juce::FileOutputStream flux (fichier);
        if (! flux.openedOk() || ! juce::PNGImageFormat().writeImageToStream (image, flux))
        {
            std::printf ("ecriture impossible : %s\n", argv[1]);
            code = 1;
        }
    }
    return code;
}
