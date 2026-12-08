#include "PanneauSon.h"

namespace pf::ui
{
namespace c = droz::ui::colours;

PanneauSon::PanneauSon (PluginProcessor& p, Selection& s) : proc (p), selection (s)
{
    // Par paire : la base, puis la plage de random tiree a chaque generation.
    champs = {
        { "Pitch", "Hauteur de base du son, en demi-tons (-12 à +12).", -12, 12, 0.01, 0, 0, " st", 1.0f, [] (ReglagesSon& r) -> float& { return r.pitch.base; } },
        { "Largeur", "Étalement du pitch : tirage en gaussienne centrée sur la base. Le plus souvent près du centre ; plus c'est large, plus il s'en écarte.", 0, 12, 0.01, 0, 0, " st", 1.0f, [] (ReglagesSon& r) -> float& { return r.pitch.alea; } },
        { "Coupure", "Fréquence de coupure du filtre.", 20, 20000, 1, 20000, 1000, " Hz", 1.0f, [] (ReglagesSon& r) -> float& { return r.coupure.base; } },
        { "± Coupure", "Random de la coupure, en octaves autour de la base.", 0, 4, 0.01, 0, 0, " oct", 1.0f, [] (ReglagesSon& r) -> float& { return r.coupure.alea; } },
        { "Réso", "Résonance du filtre (Q).", 0.5, 10, 0.01, 0.7, 2, "", 1.0f, [] (ReglagesSon& r) -> float& { return r.reso.base; } },
        { "± Réso", "Random de la résonance.", 0, 10, 0.01, 0, 0, "", 1.0f, [] (ReglagesSon& r) -> float& { return r.reso.alea; } },
        { "Attaque", "Transient shaper : renforce (+) ou adoucit (-) l'attaque du son.", -100, 100, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.tsAttaque.base; } },
        { "± Attaque", "Random de l'attaque du transient shaper.", 0, 200, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.tsAttaque.alea; } },
        { "Maintien", "Transient shaper : allonge (+) ou raccourcit (-) le corps du son.", -100, 100, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.tsMaintien.base; } },
        { "± Maintien", "Random du maintien du transient shaper.", 0, 200, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.tsMaintien.alea; } },
        { "Env A", "Enveloppe de volume : temps d'attaque.", 0, 200, 0.1, 0, 20, " ms", 1.0f, [] (ReglagesSon& r) -> float& { return r.envA.base; } },
        { "± Env A", "Random de l'attaque de l'enveloppe.", 0, 100, 0.1, 0, 0, " ms", 0.01f, [] (ReglagesSon& r) -> float& { return r.envA.alea; } },
        { "Decay", "Enveloppe : durée pendant laquelle le son tient avant de retomber (4 s = le son entier).", 5, 4000, 1, 4000, 300, " ms", 1.0f, [] (ReglagesSon& r) -> float& { return r.envD.base; } },
        { "± Decay", "Random du decay, en pourcentage de la base.", 0, 100, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.envD.alea; } },
        { "Release", "Enveloppe : temps de chute après le decay.", 2, 2000, 1, 60, 150, " ms", 1.0f, [] (ReglagesSon& r) -> float& { return r.envR.base; } },
        { "± Release", "Random du release, en pourcentage de la base.", 0, 100, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.envR.alea; } },
        { "P. env", "Enveloppe de pitch : de combien le son part au-dessus (+) ou en dessous (-) avant de revenir. Ex. tom qui chute : +7 st.", -24, 24, 0.1, 0, 0, " st", 1.0f, [] (ReglagesSon& r) -> float& { return r.pitchEnv.base; } },
        { "± P. env", "Random de l'enveloppe de pitch.", 0, 24, 0.1, 0, 0, " st", 1.0f, [] (ReglagesSon& r) -> float& { return r.pitchEnv.alea; } },
        { "P. durée", "Durée de l'enveloppe de pitch.", 5, 1000, 1, 80, 100, " ms", 1.0f, [] (ReglagesSon& r) -> float& { return r.pitchEnvDuree.base; } },
        { "± P. durée", "Random de la durée de l'enveloppe de pitch, en pourcentage.", 0, 100, 1, 0, 0, " %", 0.01f, [] (ReglagesSon& r) -> float& { return r.pitchEnvDuree.alea; } },
        { "Volume", "Volume du son.", -48, 12, 0.1, 0, 0, " dB", 1.0f, [] (ReglagesSon& r) -> float& { return r.volume.base; } },
        { "± Volume", "Random du volume, en dB autour de la base.", 0, 24, 0.1, 0, 0, " dB", 1.0f, [] (ReglagesSon& r) -> float& { return r.volume.alea; } },
    };
    for (size_t k = 0; k < champs.size(); ++k)
    {
        const auto& ch = champs[k];
        auto kn = std::make_unique<droz::ui::Knob> (u8 (ch.nom), u8 (ch.aide) + u8 (" Double-clic : valeur par défaut."));
        reglerPotard (*kn, ch.mini, ch.maxi, ch.pas, ch.defaut, u8 (ch.suffixe), ch.centre);
        kn->slider.onValueChange = [this, k] { ecrire (k); };
        addAndMakeVisible (*kn);
        potards.push_back (std::move (kn));
    }
    filtre.addItem ("Passe-bas", 1);
    filtre.addItem ("Passe-haut", 2);
    filtre.addItem ("Passe-bande", 3);
    filtre.setTooltip (u8 ("Mode du filtre multimode du son."));
    filtre.onChange = [this] {
        if (miseAJour || selection.son < 0)
            return;
        const int m = filtre.getSelectedId() - 1;
        proc.modifierSon (selection.son, [m] (Son& x) {
            x.reglages.filtreMode = m;
            // Passer en passe-haut avec une coupure tout en haut couperait tout : on la ramene en bas.
            if (m == 1 && x.reglages.coupure.base > 10000.0f)
                x.reglages.coupure.base = 20.0f;
            if (m != 1 && x.reglages.coupure.base < 25.0f)
                x.reglages.coupure.base = m == 2 ? 1000.0f : 20000.0f;
        }, true);
        rafraichir();
    };
    addAndMakeVisible (filtre);
    ecouter.setTooltip (u8 ("Pré-écoute du son avec ses réglages de base."));
    ecouter.onClick = [this] {
        if (selection.son >= 0)
            proc.ecouterSon (selection.son);
    };
    addAndMakeVisible (ecouter);
    selection.ecouteurs.push_back ([this] { rafraichir(); });
    rafraichir();
}

void PanneauSon::ecrire (size_t k)
{
    if (miseAJour || selection.son < 0 || selection.son >= proc.pool().nb())
        return;
    const auto& ch = champs[k];
    const float v = static_cast<float> (potards[k]->slider.getValue()) * ch.echelle;
    auto acces = ch.acces;
    proc.modifierSon (selection.son, [acces, v] (Son& x) { acces (x.reglages) = v; }, true);
}

void PanneauSon::rafraichir()
{
    const bool actif = selection.son >= 0 && selection.son < proc.pool().nb();
    miseAJour = true;
    if (actif)
    {
        auto r = proc.pool().son (selection.son).reglages;
        for (size_t k = 0; k < champs.size(); ++k)
            if (! potards[k]->slider.isMouseButtonDown())
                potards[k]->slider.setValue (champs[k].acces (r) / champs[k].echelle, juce::dontSendNotification);
        filtre.setSelectedId (r.filtreMode + 1, juce::dontSendNotification);
    }
    for (auto& k : potards)
        k->setEnabled (actif);
    filtre.setEnabled (actif);
    ecouter.setEnabled (actif);
    miseAJour = false;
    repaint();
}

void PanneauSon::paint (juce::Graphics& g)
{
    juce::String titre = u8 ("Son choisi");
    if (selection.son >= 0 && selection.son < proc.pool().nb())
        titre = proc.pool().son (selection.son).nom + u8 ("  ·  ") + u8 (nomTag (proc.pool().son (selection.son).tag));
    droz::ui::drawPanel (g, getLocalBounds(), titre);
    if (selection.son < 0)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (u8 ("Clique un son du pool ou un coup de la grille."), getLocalBounds().reduced (12).removeFromTop (14).withTrimmedLeft (120),
                    juce::Justification::centredRight);
    }
}

void PanneauSon::resized()
{
    auto r = getLocalBounds().reduced (droz::ui::metrics::gap);
    r.removeFromTop (18);
    const int colonnes = 6;
    const int l = r.getWidth() / colonnes;
    const int h = std::min (petitHaut, r.getHeight() / 4);
    for (size_t k = 0; k < potards.size(); ++k)
    {
        const int col = static_cast<int> (k) % colonnes, lig = static_cast<int> (k) / colonnes;
        potards[k]->setBounds (r.getX() + col * l, r.getY() + lig * h, l, h);
    }
    // Derniere ligne : deux cases libres pour le mode du filtre et l'ecoute.
    auto fin = juce::Rectangle<int> (r.getX() + 4 * l, r.getY() + 3 * h, 2 * l, h).reduced (4, 8);
    filtre.setBounds (fin.removeFromTop (droz::ui::metrics::row));
    fin.removeFromTop (8);
    ecouter.setBounds (fin.removeFromTop (droz::ui::metrics::row));
}
} // namespace pf::ui
