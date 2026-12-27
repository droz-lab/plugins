#include "PageMix.h"

namespace ddm::ui
{
Tranche::Tranche (Contexte& contexte, int numero) : piste (numero), c (contexte)
{
    auto& e = c.p.apvts;
    auto relie = [&] (juce::Slider& s, const char* id) { liens.push_back (std::make_unique<AttacheSlider> (e, PluginProcessor::id (piste, id), s)); };
    addAndMakeVisible (niveau);
    niveau.setTooltip (fr ("Niveau. Double-clic : 0 dB."));
    relie (niveau, "niveau");
    niveau.setSkewFactorFromMidPoint (-12.0);
    niveau.setDoubleClickReturnValue (true, 0.0);
    for (auto [k, nom, aide, id] : { std::tuple { &pan, "Pan", "Gauche ou droite", "pan" }, { &delai, "Délai", "Envoi vers le délai", "delai" }, { &reverb, "Reverb", "Envoi vers la reverb", "reverb" } })
    {
        addAndMakeVisible (*k);
        k->decrire (fr (nom), fr (aide));
        relie (k->slider, id);
    }
    addAndMakeVisible (muet);
    addAndMakeVisible (solo);
    lienMuet = std::make_unique<AttacheBouton> (e, PluginProcessor::id (piste, "coupe"), muet);
    lienSolo = std::make_unique<AttacheBouton> (e, PluginProcessor::id (piste, "solo"), solo);
    addAndMakeVisible (sortie);
    sortie.addItem ("P", 1);
    for (int i = 1; i <= nbSortiesSeparees; ++i)
        sortie.addItem (juce::String (i), i + 1);
    sortie.setTooltip (fr ("Sortie de la piste : P = principale, 1 à 8 = sorties séparées, à activer dans l'hôte. Une sortie éteinte rend la piste à la principale."));
    sortie.onChange = [this] {
        const int s = sortie.getSelectedId() - 1;
        if (s >= 0 && s != c.m.r.pistes[(size_t) piste].sortie)
            c.p.modifier ([this, s] (Modele& m) { m.r.pistes[(size_t) piste].sortie = (uint8_t) s; });
    };
}

void Tranche::rafraichir()
{
    sortie.setSelectedId (c.m.r.pistes[(size_t) piste].sortie + 1, juce::dontSendNotification);
    droz::ui::colorerCurseur (niveau, couleurGroupe (c.m.r, c.m.r.pistes[(size_t) piste].groupe));
    repaint();
}

void Tranche::tic()
{
    const float x = c.p.moteur.vues.cretes[(size_t) piste].load();
    if (std::abs (x - crete) > 0.002f)
    {
        crete = x;
        repaint (zoneCrete());
    }
}

void Tranche::paint (juce::Graphics& g)
{
    const auto& p = c.m.r.pistes[(size_t) piste];
    const auto teinte = couleurGroupe (c.m.r, p.groupe);
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    g.setColour (teinte);
    g.fillRect (0, 0, getWidth(), 2);
    if (c.piste == piste)
    {
        g.setColour (couleurs::accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.75f), droz::ui::metrics::corner, 1.5f);
    }
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (11.0f));
    g.drawText (fr (droz::kit::info (p.son).nom), 5, 6, getWidth() - 8, 18, juce::Justification::centredLeft, true);
    const auto z = zoneCrete().toFloat();
    g.setColour (couleurs::line);
    g.fillRect (z);
    const float h = z.getHeight() * std::clamp (1.0f + droz::gainToDb (crete, -54.0f) / 54.0f, 0.0f, 1.0f);
    g.setColour (teinte);
    g.fillRect (z.withTop (z.getBottom() - h));
}

void Tranche::resized()
{
    const int w = getWidth();
    niveau.setBounds (4, 26, w - 20, 158);
    pan.setBounds (4, 190, w - 8, 52);
    delai.setBounds (4, 244, w - 8, 52);
    reverb.setBounds (4, 298, w - 8, 52);
    muet.setBounds (w / 2 - 22, 354, 20, 20);
    solo.setBounds (w / 2 + 2, 354, 20, 20);
    sortie.setBounds (5, 378, w - 10, 22);
}

void Tranche::mouseDown (const juce::MouseEvent& e)
{
    c.choisir (piste);
    if (e.mods.isPopupMenu())
        menuPiste (c, piste, this);
    else
        c.p.ecouter (piste);
}

//==============================================================================
void VueMesure::paint (juce::Graphics& g)
{
    auto z = droz::ui::drawPanel (g, getLocalBounds(), "Mesure").toFloat();
    std::vector<int> groupes;
    for (int i : c.ordre())
        if (const int q = c.m.r.pistes[(size_t) i].groupe; groupes.empty() || groupes.back() != q)
            groupes.push_back (q);
    if (groupes.empty())
        return;
    const auto& v = c.p.moteur.vues;
    const float h = z.getHeight() / (float) groupes.size();
    const auto dessin = z.withTrimmedLeft (74.0f);
    const float w = dessin.getWidth() / (float) Vues::nbCases;
    for (int b = 0; b <= 4; ++b)
    {
        g.setColour (couleurs::line.withAlpha (0.6f));
        g.fillRect (dessin.getX() + dessin.getWidth() * (float) b * 0.25f, z.getY(), 1.0f, z.getHeight());
    }
    for (size_t k = 0; k < groupes.size(); ++k)
    {
        const auto couloir = juce::Rectangle<float> (z.getX(), z.getY() + (float) k * h, z.getWidth(), h).reduced (0.0f, 2.0f);
        const auto teinte = couleurGroupe (c.m.r, groupes[k]);
        g.setColour (teinte);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (c.m.nomGroupe (groupes[k]), couloir.withWidth (70.0f), juce::Justification::centredLeft, true);
        juce::RectangleList<float> r;
        for (int i = 0; i < Vues::nbCases; ++i)
        {
            const float x = std::min (1.0f, v.mesure[(size_t) groupes[k]][(size_t) i].load (std::memory_order_relaxed) * 1.4f);
            const float t = std::max (0.8f, x * couloir.getHeight());
            r.addWithoutMerging ({ dessin.getX() + (float) i * w, couloir.getCentreY() - t * 0.5f, w, t });
        }
        g.fillRectList (r);
    }
    if (const int t = v.caseCourante.load(); t >= 0)
    {
        g.setColour (couleurs::accent);
        g.fillRect (dessin.getX() + (float) t * w, z.getY(), 2.0f, z.getHeight());
    }
}

//==============================================================================
PageMix::PageMix (Contexte& contexte) : Page (contexte), mesure (contexte)
{
    for (int i = 0; i < nbPistes; ++i)
    {
        tranches[(size_t) i] = std::make_unique<Tranche> (c, i);
        addChildComponent (*tranches[(size_t) i]);
    }
    addAndMakeVisible (mesure);
    auto relie = [this] (droz::ui::Knob& k, const char* id, int dec) {
        addAndMakeVisible (k);
        liens.push_back (std::make_unique<AttacheSlider> (c.p.apvts, id, k.slider));
        k.slider.setNumDecimalPlacesToDisplay (dec);
    };
    relie (retour, "delai_retour", 0);
    relie (taille, "reverb_taille", 0);
    relie (ton, "reverb_ton", 0);
    relie (volume, "volume", 1);
    addAndMakeVisible (temps);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (c.p.apvts.getParameter ("delai_temps")))
        temps.addItemList (p->choices, 1);
    temps.setTooltip (fr ("Écart entre deux répétitions du délai, au tempo de l'hôte"));
    lienTemps = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (c.p.apvts, "delai_temps", temps);
    addAndMakeVisible (tout);
    addAndMakeVisible (troisBus);
    tout.setTooltip ("Toutes les pistes dans la sortie principale");
    troisBus.setTooltip (fr ("Sortie 1 : kick et snare. Sortie 2 : hats et cymbales. Sortie 3 : le reste. Active ces sorties dans l'hôte pour les entendre à part."));
    tout.onClick = [this] { c.p.repartirSorties (false); };
    troisBus.onClick = [this] { c.p.repartirSorties (true); };
}

void PageMix::rafraichir()
{
    for (auto& t : tranches)
        t->rafraichir();
    resized();
    repaint();
}

void PageMix::tic()
{
    for (auto& t : tranches)
        if (t->isVisible())
            t->tic();
    mesure.repaint();
}

void PageMix::resized()
{
    for (auto& t : tranches)
        t->setVisible (false);
    const int l = (getWidth() + 4) / nbPistes;
    int n = 0;
    for (int i : c.ordre())
    {
        tranches[(size_t) i]->setBounds (n++ * l, 0, l - 4, 406);
        tranches[(size_t) i]->setVisible (true);
    }
    mesure.setBounds (0, 416, 610, getHeight() - 416);
    const int x = 618, y = 416;
    temps.setBounds (x + 14, y + 40, 100, 24);
    retour.setBounds (x + 22, y + 72, 84, 108);
    taille.setBounds (x + 136, y + 40, 84, 108);
    ton.setBounds (x + 222, y + 40, 84, 108);
    volume.setBounds (x + 340, y + 40, 84, 108);
    tout.setBounds (x + 14, y + 222, 110, 26);
    troisBus.setBounds (x + 132, y + 222, 80, 26);
}

void PageMix::paint (juce::Graphics& g)
{
    const juce::Rectangle<int> r (618, 416, getWidth() - 618, getHeight() - 416);
    droz::ui::drawPanel (g, r);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (fr ("Délai")), r.getX() + 14, r.getY() + 12, 90, 14, juce::Justification::centredLeft);
    g.drawText ("REVERB", r.getX() + 140, r.getY() + 12, 90, 14, juce::Justification::centredLeft);
    g.drawText (droz::ui::upper ("Sortie"), r.getX() + 344, r.getY() + 12, 90, 14, juce::Justification::centredLeft);
    g.drawText (droz::ui::upper (fr ("Répartir les pistes")), r.getX() + 14, r.getY() + 200, 250, 14, juce::Justification::centredLeft);
}
} // namespace ddm::ui
