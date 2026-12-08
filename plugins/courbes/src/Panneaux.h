#pragma once

// v1.0 : panneaux par-dessus l'interface : Reglages (cle a molette) et tuto de premier lancement.
// Petits boutons dessines : cle a molette, aide, emplacement de la chaine (double-clic = ouvrir le plugin).

#include "Preferences.h"
#include <droz/ui.h>
#include <functional>

namespace panneaux
{
inline juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

/** Bouton icone de l'en-tete : cle a molette (Reglages) ou point d'interrogation (tuto). */
class BoutonIcone final : public juce::Button
{
public:
    enum Icone { cle, aide };
    explicit BoutonIcone (Icone i) : juce::Button (i == cle ? "Reglages" : "Aide"), icone (i) {}

    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (appui ? droz::ui::colours::panel.darker (0.2f) : droz::ui::colours::panel);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (survol || getToggleState() ? droz::ui::colours::accent : droz::ui::colours::line);
        g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
        const auto c = survol || getToggleState() ? droz::ui::colours::accent : droz::ui::colours::text;
        g.setColour (c);
        if (icone == aide)
        {
            g.setFont (droz::ui::caps (12.0f));
            g.drawText ("?", getLocalBounds(), juce::Justification::centred);
            return;
        }
        // Cle a molette (24 x 24), traits fins.
        const auto p = juce::Drawable::parseSVGPath ("M14.7 6.3a4 4 0 0 0-5.4 5.2L3 17.8V21h3.2l6.3-6.3a4 4 0 0 0 5.2-5.4l-2.5 2.5-2.6-.6-.6-2.6z");
        const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.7f / 24.0f;
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (-12.0f, -12.0f).scaled (s).translated (r.getCentreX(), r.getCentreY()));
    }

private:
    Icone icone;
};

/** Bouton Map : cadre et texte orange quand il est eteint, plein orange quand il attend un reglage. */
class BoutonMap final : public juce::TextButton
{
public:
    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.75f);
        const bool on = getToggleState() || appui;
        g.setColour (on ? droz::ui::colours::accent : droz::ui::colours::panel);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent.withAlpha (survol || on ? 1.0f : 0.8f));
        g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.5f);
        g.setColour (on ? droz::ui::colours::background : droz::ui::colours::accent);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (getButtonText().toUpperCase(), getLocalBounds(), juce::Justification::centred, false);
    }
};

/** Emplacement de la chaine : clic = menu ; double-clic sur un plugin charge = sa fenetre (comme dans le DAW). */
class BoutonEmplacement final : public juce::TextButton, private juce::Timer
{
public:
    std::function<bool()> occupe;
    std::function<void()> onMenu, onOuvrir;

    void mouseUp (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseUp (e);
        if (! getLocalBounds().contains (e.getPosition()) || e.mods.isPopupMenu())
            return;
        const bool plein = occupe != nullptr && occupe();
        if (plein && e.getNumberOfClicks() >= 2)
        {
            stopTimer();
            if (onOuvrir)
                onOuvrir();
        }
        else if (plein)
            startTimer (juce::MouseEvent::getDoubleClickTimeout() + 20);
        else if (onMenu)
            onMenu();
    }

private:
    void timerCallback() override
    {
        stopTimer();
        if (onMenu)
            onMenu();
    }
};

//==============================================================================
/** Reglages de Biocycles : 9 reglages gardes sur ce poste. */
class Reglages final : public juce::Component
{
public:
    std::function<void()> onFermer, onChange, onTuto, onDossiersVst3;

    Reglages()
    {
        setWantsKeyboardFocus (true);
        const auto titre = [this] (juce::Label& l, const juce::String& t)
        {
            l.setText (t, juce::dontSendNotification);
            l.setFont (droz::ui::caps (11.0f));
            l.setColour (juce::Label::textColourId, droz::ui::colours::text);
            addAndMakeVisible (l);
        };
        const auto nom = [this] (juce::Label& l, const juce::String& t)
        {
            l.setText (t, juce::dontSendNotification);
            l.setFont (droz::ui::body (13.0f));
            l.setColour (juce::Label::textColourId, droz::ui::colours::dim);
            addAndMakeVisible (l);
        };
        titre (titres[0], T ("Affichage"));
        titre (titres[1], T ("Fichiers"));
        titre (titres[2], T ("Export"));
        titre (titres[3], T ("Sortie MIDI"));
        titre (titreGeneral, T ("Réglages"));
        nom (noms[0], T ("Spécimens"));
        nom (noms[1], T ("Taille"));
        nom (noms[2], T ("Info-bulles"));
        nom (noms[3], T ("Dossier Biocycles"));
        nom (noms[4], T ("Dossiers VST3"));
        nom (noms[5], T ("Format"));
        nom (noms[6], T ("Durée"));
        nom (noms[7], T ("Canal par défaut"));
        nom (noms[8], T ("Premier CC"));

        const auto bascule = [this] (juce::TextButton& b, const char* cle, bool defaut, const juce::String& aide)
        {
            b.setClickingTogglesState (true);
            b.setToggleState (preferences::lireBool (cle, defaut), juce::dontSendNotification);
            b.setButtonText (b.getToggleState() ? "ON" : "OFF");
            b.setTooltip (aide);
            b.onClick = [this, &b, cle]
            {
                b.setButtonText (b.getToggleState() ? "ON" : "OFF");
                preferences::ecrire (cle, b.getToggleState());
                if (onChange)
                    onChange();
            };
            addAndMakeVisible (b);
        };
        bascule (specimens, "specimens", true, T ("Les insectes marchent sur la tête de lecture de leur courbe. Éteint : de simples points."));
        bascule (infobulles, "infobulles", true, T ("Aide au survol de chaque réglage."));

        for (int p = 60; p <= 200; p += 20)
            taille.addItem (juce::String (p) + " %", p);
        taille.setSelectedId (juce::jlimit (60, 200, (preferences::taille() + 10) / 20 * 20), juce::dontSendNotification);
        taille.setTooltip (T ("Taille de la fenêtre (100 % = 1400 x 1000). On peut aussi tirer le coin en bas à droite."));
        taille.onChange = [this]
        {
            preferences::ecrire ("taille", taille.getSelectedId());
            if (onChange)
                onChange();
        };
        addAndMakeVisible (taille);

        dossier.setTooltip (T ("Où Biocycles range tes courbes, tes ensembles et tes exports MIDI."));
        dossier.onClick = [this]
        {
            choix = std::make_unique<juce::FileChooser> (T ("Dossier de Biocycles"), preferences::dossier());
            choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
                                {
                                    if (fc.getResult().isDirectory())
                                    {
                                        preferences::ecrire ("dossier", fc.getResult().getFullPathName());
                                        majTextes();
                                        if (onChange)
                                            onChange();
                                    }
                                });
        };
        addAndMakeVisible (dossier);
        vst3.setTooltip (T ("Ajouter un dossier où chercher les VST3, ou relancer la recherche."));
        vst3.setButtonText (T ("Dossiers…"));
        vst3.onClick = [this] { if (onDossiersVst3) onDossiersVst3(); };
        addAndMakeVisible (vst3);

        format.addItem (T ("Un clip, tous les CC"), 1);
        format.addItem (T ("Un clip par courbe"), 2);
        format.setSelectedId (preferences::exportFormat() + 1, juce::dontSendNotification);
        format.setTooltip (T ("Ce que dépose « Export MIDI » : un seul clip avec les CC de toutes les courbes, ou un clip par courbe."));
        format.onChange = [this] { preferences::ecrire ("export_format", format.getSelectedId() - 1); };
        addAndMakeVisible (format);
        for (const int n : { 1, 2, 4, 8, 16, 32 })
            duree.addItem (juce::String (n) + (n > 1 ? T (" générations") : T (" génération")), n);
        duree.setSelectedId (preferences::exportGenerations(), juce::dontSendNotification);
        if (duree.getSelectedId() == 0)
            duree.setSelectedId (8, juce::dontSendNotification);
        duree.setTooltip (T ("Longueur exportée, en générations de la courbe 1, depuis le début du morceau."));
        duree.onChange = [this] { preferences::ecrire ("export_generations", duree.getSelectedId()); };
        addAndMakeVisible (duree);

        const auto nombre = [this] (juce::Slider& s, int lo, int hi, int v, const char* cle, const juce::String& aide)
        {
            s.setSliderStyle (juce::Slider::IncDecButtons);
            s.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 24);
            s.setRange (lo, hi, 1);
            s.setValue (v, juce::dontSendNotification);
            s.setTooltip (aide);
            s.onValueChange = [&s, cle] { preferences::ecrire (cle, juce::roundToInt (s.getValue())); };
            addAndMakeVisible (s);
        };
        nombre (canal, 1, 16, preferences::canalDefaut(), "canal_defaut", T ("Canal MIDI des nouvelles courbes."));
        nombre (premierCc, 0, 120, preferences::premierCc(), "premier_cc", T ("CC de la courbe 1 ; la courbe 2 prend le suivant, et ainsi de suite."));

        tuto.setButtonText (T ("Relancer le tuto"));
        tuto.onClick = [this] { if (onTuto) onTuto(); };
        addAndMakeVisible (tuto);
        usine.setButtonText (T ("Valeurs d'usine"));
        usine.setTooltip (T ("Remet ces réglages comme au premier jour. Tes courbes, ensembles et projets ne bougent pas."));
        usine.onClick = [this]
        {
            preferences::valeursUsine();
            specimens.setToggleState (true, juce::dontSendNotification);
            infobulles.setToggleState (true, juce::dontSendNotification);
            specimens.setButtonText ("ON");
            infobulles.setButtonText ("ON");
            taille.setSelectedId (100, juce::dontSendNotification);
            format.setSelectedId (1, juce::dontSendNotification);
            duree.setSelectedId (8, juce::dontSendNotification);
            canal.setValue (1, juce::dontSendNotification);
            premierCc.setValue (20, juce::dontSendNotification);
            majTextes();
            if (onChange)
                onChange();
        };
        addAndMakeVisible (usine);
        fermer.setButtonText (T ("Fermer"));
        fermer.onClick = [this] { if (onFermer) onFermer(); };
        addAndMakeVisible (fermer);
        majTextes();
    }

    void majTextes()
    {
        auto chemin = preferences::dossier().getFullPathName();
        if (chemin.length() > 28)
            chemin = juce::String::fromUTF8 ("…") + chemin.getLastCharacters (27);
        dossier.setButtonText (chemin);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (droz::ui::colours::background.withAlpha (0.82f));
        g.setColour (droz::ui::colours::background);
        g.fillRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent);
        g.drawRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner, 1.0f);
        for (const auto& c : colonnes)
            droz::ui::drawPanel (g, c);
    }

    void resized() override
    {
        carte = getLocalBounds().withSizeKeepingCentre (juce::jmin (1120, getWidth() - 40), 330);
        auto r = carte.reduced (20, 16);
        auto haut = r.removeFromTop (28);
        fermer.setBounds (haut.removeFromRight (96));
        titreGeneral.setBounds (haut);
        r.removeFromTop (12);
        auto bas = r.removeFromBottom (28);
        tuto.setBounds (bas.removeFromLeft (150));
        bas.removeFromLeft (8);
        usine.setBounds (bas.removeFromLeft (150));
        r.removeFromBottom (12);
        const int w = (r.getWidth() - 3 * 12) / 4;
        juce::Component* controles[] = { &specimens, &taille, &infobulles, &dossier, &vst3, &format, &duree, &canal, &premierCc };
        const int parColonne[] = { 3, 2, 2, 2 };
        int k = 0;
        for (int c = 0; c < 4; ++c)
        {
            colonnes[static_cast<size_t> (c)] = r.removeFromLeft (w);
            r.removeFromLeft (12);
            auto col = colonnes[static_cast<size_t> (c)].reduced (12, 10);
            titres[static_cast<size_t> (c)].setBounds (col.removeFromTop (22));
            col.removeFromTop (6);
            for (int i = 0; i < parColonne[c]; ++i, ++k)
            {
                noms[static_cast<size_t> (k)].setBounds (col.removeFromTop (20));
                controles[k]->setBounds (col.removeFromTop (28).reduced (0, 1));
                col.removeFromTop (8);
            }
        }
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey && onFermer)
        {
            onFermer();
            return true;
        }
        return false;
    }

private:
    juce::Rectangle<int> carte;
    std::array<juce::Rectangle<int>, 4> colonnes;
    std::array<juce::Label, 4> titres;
    juce::Label titreGeneral;
    std::array<juce::Label, 9> noms;
    juce::TextButton specimens, infobulles, dossier, vst3, tuto, usine, fermer;
    juce::ComboBox taille, format, duree;
    juce::Slider canal, premierCc;
    std::unique_ptr<juce::FileChooser> choix;
};

//==============================================================================
/** Tuto de premier lancement : 5 etapes, chacune eclaire une zone et passe a la suivante quand le geste est fait. */
class Tuto final : public juce::Component
{
public:
    static constexpr int nombreEtapes = 5;
    std::function<void()> onFin;                          // fini ou passe : ne plus le montrer
    std::function<juce::Rectangle<int> (int etape)> zone; // zone a eclairer (coordonnees de ce composant)

    Tuto()
    {
        setInterceptsMouseClicks (false, true); // on peut faire les gestes a travers le voile
        passer.setButtonText (T ("Passer le tuto"));
        passer.onClick = [this] { finir(); };
        addAndMakeVisible (passer);
        suivante.setButtonText (T ("Étape suivante"));
        suivante.onClick = [this] { avancer(); };
        addAndMakeVisible (suivante);
    }

    int etape() const noexcept { return numero; }

    /** L'editeur dit qu'un geste a ete fait : on avance si c'est celui de l'etape en cours. */
    void gesteFait (int etapeDuGeste)
    {
        if (etapeDuGeste == numero)
            avancer();
    }

    void avancer()
    {
        if (++numero >= nombreEtapes)
            finir();
        else
        {
            resized();
            repaint();
        }
    }

    void finir()
    {
        preferences::ecrire ("tuto_vu", true);
        if (onFin)
            onFin();
    }

    bool hitTest (int x, int y) override
    {
        // Seule la carte arrete la souris ; le reste laisse passer les gestes vers l'interface.
        return carte.contains (x, y);
    }

    void paint (juce::Graphics& g) override
    {
        const auto cible = zone ? zone (numero) : juce::Rectangle<int>();
        {
            juce::Graphics::ScopedSaveState s (g);
            if (! cible.isEmpty())
                g.excludeClipRegion (cible.expanded (6));
            g.fillAll (droz::ui::colours::background.withAlpha (0.66f));
        }
        if (! cible.isEmpty())
        {
            g.setColour (droz::ui::colours::accent);
            g.drawRoundedRectangle (cible.expanded (6).toFloat(), droz::ui::metrics::corner, 2.0f);
        }
        g.setColour (droz::ui::colours::panel);
        g.fillRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent);
        g.drawRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner, 1.0f);
        auto r = carte.reduced (20, 16);
        const auto& e = etapes()[static_cast<size_t> (numero)];
        g.setFont (droz::ui::caps (10.0f));
        g.drawText ("0" + juce::String (numero + 1) + " / 0" + juce::String (nombreEtapes) + "  ·  " + T (e.zone), r.removeFromTop (16), juce::Justification::centredLeft);
        r.removeFromTop (8);
        g.setColour (droz::ui::colours::text);
        g.setFont (droz::ui::body (20.0f).boldened());
        g.drawText (T (e.titre), r.removeFromTop (28), juce::Justification::centredLeft);
        r.removeFromTop (6);
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (T (e.texte), r.removeFromTop (60), juce::Justification::topLeft, 3, 1.0f);
        // Progression.
        auto barres = r.removeFromBottom (36).removeFromTop (4);
        for (int i = 0; i < nombreEtapes; ++i)
        {
            g.setColour (i <= numero ? droz::ui::colours::accent : droz::ui::colours::line);
            g.fillRoundedRectangle (barres.removeFromLeft (22).toFloat(), 2.0f);
            barres.removeFromLeft (6);
        }
    }

    void resized() override
    {
        const auto cible = zone ? zone (numero) : juce::Rectangle<int>();
        carte = juce::Rectangle<int> (420, 210);
        // La carte se pose sous la zone eclairee, ou au-dessus si elle n'a pas la place.
        int y = cible.getBottom() + 24;
        if (y + carte.getHeight() > getHeight() - 20)
            y = juce::jmax (20, cible.getY() - carte.getHeight() - 24);
        const int x = juce::jlimit (20, getWidth() - carte.getWidth() - 20, cible.getCentreX() - carte.getWidth() / 2);
        carte.setPosition (x, cible.isEmpty() ? (getHeight() - carte.getHeight()) / 2 : y);
        auto b = carte.reduced (20, 16).removeFromBottom (26);
        passer.setBounds (b.removeFromRight (130));
        b.removeFromRight (8);
        suivante.setBounds (b.removeFromRight (130));
    }

private:
    struct Etape
    {
        const char* zone;
        const char* titre;
        const char* texte;
    };
    static const std::array<Etape, nombreEtapes>& etapes()
    {
        static const std::array<Etape, nombreEtapes> e { {
            { "Chaîne", "Charge un son", "Clic sur « 1 + Instrument » et choisis un synthé, ou glisse un fichier .vst3 sur Biocycles." },
            { "Map", "Branche une courbe", "Allume MAP, puis tourne n'importe quel bouton dans la fenêtre du synthé. Une courbe naît, câblée dessus." },
            { "Éditeur", "Dessine", "Double-clic : ajoute un point. Glisse : déplace. Clic droit : formes toutes faites." },
            { "Lecture", "Lance le DAW", "Play dans ton DAW. Le spécimen court sur la courbe, le paramètre suit." },
            { "Écosystème", "Laisse vivre", "Allume E sur ta courbe, ajoute-en une 2e avec +, puis choisis un écosystème. Bonne observation." },
        } };
        return e;
    }

    int numero = 0;
    juce::Rectangle<int> carte;
    juce::TextButton passer, suivante;
};
} // namespace panneaux
