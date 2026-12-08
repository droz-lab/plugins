#include "VuePool.h"

namespace pf::ui
{
namespace c = droz::ui::colours;

//==============================================================================
/** Une ligne du pool : ecoute, pastille et nom, tag, genre, poids, exclusion, suppression. */
class LigneSon final : public juce::Component, public juce::SettableTooltipClient
{
public:
    LigneSon (PluginProcessor& p, Selection& s, int i) : proc (p), selection (s), index (i)
    {
        for (int t = 0; t < nbTags; ++t)
            tag.addItem (u8 (nomTag (static_cast<Tag> (t))), t + 1);
        tag.setTooltip (u8 ("Tag du son : son rôle dans le fill (détecté à l'import, modifiable)."));
        tag.onChange = [this] {
            const int t = tag.getSelectedId() - 1;
            if (t >= 0)
                proc.modifierSon (index, [t] (Son& x) { x.tag = static_cast<Tag> (t); }, false);
        };
        genre.addItem ("One-shot", 1);
        genre.addItem ("Boucle", 2);
        genre.addItem ("Tranche", 3);
        genre.setItemEnabled (3, false);
        genre.setTooltip (u8 ("One-shot ou boucle (détecté à l'import). Une boucle est découpée en tranches sur ses transitoires."));
        genre.onChange = [this] {
            const int g = genre.getSelectedId();
            if (g == 1 || g == 2)
                proc.changerGenre (index, g == 2 ? Genre::boucle : Genre::oneShot);
        };
        poids.setRange (0.0, 100.0, 1.0);
        poids.setTextValueSuffix (" %");
        poids.setTextBoxStyle (juce::Slider::TextBoxRight, false, 46, 18);
        poids.setDoubleClickReturnValue (true, 100.0);
        poids.setTooltip (u8 ("Poids : probabilité d'être tiré à la génération (0 % = jamais). Double-clic : 100 %."));
        poids.onValueChange = [this] {
            const float v = static_cast<float> (poids.getValue() * 0.01);
            proc.modifierSon (index, [v] (Son& x) { x.poids = v; }, false);
        };
        exclu.setButtonText ("Exclu");
        exclu.setTooltip (u8 ("Exclu : reste dans le pool mais n'est jamais tiré."));
        exclu.onClick = [this] {
            const bool e = exclu.getToggleState();
            proc.modifierSon (index, [e] (Son& x) { x.exclu = e; }, false);
        };
        suppr.setButtonText ("X");
        suppr.setTooltip (u8 ("Retirer ce son du pool (une boucle part avec ses tranches)."));
        suppr.onClick = [this] {
            proc.supprimerSon (index);
            selection.son = -1;
            selection.prevenir();
        };
        for (auto* comp : std::initializer_list<juce::Component*> { &tag, &genre, &poids, &exclu, &suppr })
            addAndMakeVisible (comp);
        setTooltip (u8 ("Clic : choisir ce son (réglages à droite). Clic sur le triangle : pré-écoute."));
        mettreAJour();
    }

    void mettreAJour()
    {
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        genreSon = static_cast<int> (s.genre);
        tagSon = s.tag;
        tag.setSelectedId (static_cast<int> (s.tag) + 1, juce::dontSendNotification);
        genre.setSelectedId (static_cast<int> (s.genre) + 1, juce::dontSendNotification);
        genre.setEnabled (s.genre != Genre::tranche);
        if (! poids.isMouseButtonDown())
            poids.setValue (s.poids * 100.0, juce::dontSendNotification);
        exclu.setToggleState (s.exclu, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const bool choisi = selection.son == index;
        auto r = getLocalBounds();
        g.setColour (choisi ? c::line : c::panel);
        g.fillRoundedRectangle (r.toFloat().reduced (0.5f), droz::ui::metrics::corner);
        auto jeu = r.removeFromLeft (22).toFloat().withSizeKeepingCentre (9.0f, 10.0f);
        juce::Path tri;
        tri.addTriangle (jeu.getX(), jeu.getY(), jeu.getX(), jeu.getBottom(), jeu.getRight(), jeu.getCentreY());
        g.setColour (c::dim);
        g.fillPath (tri);
        const auto pastille = r.removeFromLeft (12).toFloat().withSizeKeepingCentre (8.0f, 8.0f);
        g.setColour (couleurTag (tagSon));
        g.fillEllipse (pastille);
        g.setColour (genreSon == static_cast<int> (Genre::boucle) ? c::dim : c::text);
        g.setFont (droz::ui::body (13.0f));
        const juce::String prefixe = genreSon == static_cast<int> (Genre::tranche) ? u8 ("  · ") : juce::String();
        g.drawText (prefixe + nom, r.removeFromLeft (largeurNom).reduced (4, 0), juce::Justification::centredLeft, true);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (2, 2);
        r.removeFromLeft (22 + 12 + largeurNom);
        suppr.setBounds (r.removeFromRight (24));
        r.removeFromRight (6);
        exclu.setBounds (r.removeFromRight (64));
        r.removeFromRight (6);
        tag.setBounds (r.removeFromLeft (96));
        r.removeFromLeft (6);
        genre.setBounds (r.removeFromLeft (96));
        r.removeFromLeft (8);
        poids.setBounds (r);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        selection.choisirSon (index);
        repaint();
        if (e.x < 22)
            proc.ecouterSon (index);
    }

    PluginProcessor& proc;
    Selection& selection;
    const int index;

private:
    static constexpr int largeurNom = 170;
    juce::String nom;
    int genreSon = 0;
    Tag tagSon = Tag::perc;
    juce::ComboBox tag, genre;
    juce::Slider poids { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::ToggleButton exclu;
    juce::TextButton suppr;
};

//==============================================================================
VueOnde::VueOnde (PluginProcessor& p, Selection& s) : proc (p), selection (s)
{
    sensibilite.setRange (0.0, 100.0, 1.0);
    sensibilite.setValue (50.0, juce::dontSendNotification);
    sensibilite.setDoubleClickReturnValue (true, 50.0);
    sensibilite.setTooltip (u8 ("Sensibilité de la découpe : à droite, le moindre coup devient une tranche. Double-clic : 50 %."));
    redecouper.setTooltip (u8 ("Redécoupe la boucle sur ses transitoires avec cette sensibilité (remplace les coupes à la main)."));
    redecouper.onClick = [this] {
        if (index >= 0)
            proc.redecouper (index, static_cast<float> (sensibilite.getValue() * 0.01));
    };
    addAndMakeVisible (sensibilite);
    addAndMakeVisible (redecouper);
    setTooltip (u8 ("Boucle : glisser une coupe pour la déplacer, double-clic pour en ajouter une, clic droit pour la supprimer."));
}

juce::Rectangle<int> VueOnde::zoneOnde() const
{
    auto r = getLocalBounds().reduced (droz::ui::metrics::gap);
    r.removeFromTop (18);
    r.removeFromBottom (32);
    return r;
}

void VueOnde::calculerOnde()
{
    mini.clear();
    maxi.clear();
    if (index < 0 || index >= proc.pool().nb())
        return;
    const auto& s = proc.pool().son (index);
    const auto* src = proc.pool().source (s.source);
    if (src == nullptr || src->audio == nullptr)
        return;
    const int largeur = std::max (1, zoneOnde().getWidth());
    mini.assign (static_cast<size_t> (largeur), 0.0f);
    maxi.assign (static_cast<size_t> (largeur), 0.0f);
    const auto& a = *src->audio;
    for (int x = 0; x < largeur; ++x)
    {
        const int d = s.debut + static_cast<int> (static_cast<juce::int64> (longueur) * x / largeur);
        const int f = std::max (d + 1, s.debut + static_cast<int> (static_cast<juce::int64> (longueur) * (x + 1) / largeur));
        float lo = 0.0f, hi = 0.0f;
        for (int i = d; i < std::min (f, a.getNumSamples()); ++i)
            for (int ch = 0; ch < a.getNumChannels(); ++ch)
            {
                lo = std::min (lo, a.getSample (ch, i));
                hi = std::max (hi, a.getSample (ch, i));
            }
        mini[static_cast<size_t> (x)] = lo;
        maxi[static_cast<size_t> (x)] = hi;
    }
}

void VueOnde::rafraichir()
{
    index = selection.son;
    if (index >= proc.pool().nb())
        index = -1;
    if (index >= 0)
    {
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        longueur = std::max (1, s.fin - s.debut);
        genre = static_cast<int> (s.genre);
        if (glisse < 0)
            coupes = s.coupes;
        sensibilite.setValue (s.sensibilite * 100.0, juce::dontSendNotification);
    }
    const bool boucle = index >= 0 && genre == static_cast<int> (Genre::boucle);
    sensibilite.setVisible (boucle);
    redecouper.setVisible (boucle);
    calculerOnde();
    repaint();
}

float VueOnde::xDe (int echantillon) const
{
    const auto z = zoneOnde().toFloat();
    return z.getX() + z.getWidth() * static_cast<float> (echantillon) / static_cast<float> (std::max (1, longueur));
}

int VueOnde::echantillonDe (float x) const
{
    const auto z = zoneOnde().toFloat();
    return juce::jlimit (0, longueur, static_cast<int> ((x - z.getX()) / std::max (1.0f, z.getWidth()) * static_cast<float> (longueur)));
}

int VueOnde::coupeProche (float x) const
{
    for (size_t k = 1; k < coupes.size(); ++k) // la coupe 0 (debut) ne bouge pas
        if (std::abs (xDe (coupes[k]) - x) < 5.0f)
            return static_cast<int> (k);
    return -1;
}

void VueOnde::paint (juce::Graphics& g)
{
    auto inner = droz::ui::drawPanel (g, getLocalBounds(), index >= 0 ? u8 ("Forme d'onde · ") + nom : u8 ("Forme d'onde"));
    juce::ignoreUnused (inner);
    const auto z = zoneOnde();
    if (index < 0 || mini.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (u8 ("Choisis un son du pool pour voir sa forme d'onde."), z, juce::Justification::centred);
        return;
    }
    const float milieu = z.toFloat().getCentreY(), demi = z.toFloat().getHeight() * 0.48f;
    g.setColour (c::text.withAlpha (0.75f));
    for (size_t x = 0; x < mini.size(); ++x)
    {
        const float px = static_cast<float> (z.getX()) + static_cast<float> (x);
        g.drawVerticalLine (static_cast<int> (px), milieu - maxi[x] * demi, milieu - mini[x] * demi + 1.0f);
    }
    if (genre == static_cast<int> (Genre::boucle))
    {
        for (size_t k = 0; k < coupes.size(); ++k)
        {
            const float x = xDe (coupes[k]);
            g.setColour (static_cast<int> (k) == glisse ? c::accent : c::dim);
            g.fillRect (juce::Rectangle<float> (x - 1.0f, static_cast<float> (z.getY()), 2.0f, static_cast<float> (z.getHeight())));
            g.setFont (droz::ui::body (11.0f));
            g.drawText (juce::String (static_cast<int> (k) + 1), juce::Rectangle<float> (x + 3.0f, static_cast<float> (z.getY()), 24.0f, 12.0f),
                        juce::Justification::centredLeft);
        }
        g.setColour (c::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (u8 ("Sensibilité"), getLocalBounds().reduced (droz::ui::metrics::gap).removeFromBottom (24).removeFromLeft (70),
                    juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (11.0f));
        const juce::String t = genre == static_cast<int> (Genre::tranche) ? u8 ("Tranche d'une boucle : ses coupes se règlent sur la boucle.")
                                                                          : u8 ("One-shot : joué en entier. Passe-le en boucle pour le découper.");
        g.drawText (t, getLocalBounds().reduced (droz::ui::metrics::gap).removeFromBottom (24), juce::Justification::centredLeft);
    }
}

void VueOnde::resized()
{
    auto bas = getLocalBounds().reduced (droz::ui::metrics::gap).removeFromBottom (24);
    bas.removeFromLeft (74);
    redecouper.setBounds (bas.removeFromRight (110));
    bas.removeFromRight (10);
    sensibilite.setBounds (bas);
    calculerOnde();
}

void VueOnde::mouseDown (const juce::MouseEvent& e)
{
    if (genre != static_cast<int> (Genre::boucle) || index < 0 || ! zoneOnde().expanded (0, 4).contains (e.getPosition()))
        return;
    const int k = coupeProche (static_cast<float> (e.x));
    if (e.mods.isPopupMenu() || e.mods.isAltDown())
    {
        if (k > 0)
        {
            coupes.erase (coupes.begin() + k);
            proc.appliquerCoupes (index, coupes);
        }
        return;
    }
    glisse = k;
    modifie = false;
    repaint();
}

void VueOnde::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse <= 0 || glisse >= static_cast<int> (coupes.size()))
        return;
    const int bas = coupes[static_cast<size_t> (glisse - 1)] + 64;
    const int haut = glisse + 1 < static_cast<int> (coupes.size()) ? coupes[static_cast<size_t> (glisse + 1)] - 64 : longueur - 64;
    coupes[static_cast<size_t> (glisse)] = juce::jlimit (bas, std::max (bas, haut), echantillonDe (static_cast<float> (e.x)));
    modifie = true;
    repaint();
}

void VueOnde::mouseUp (const juce::MouseEvent&)
{
    if (glisse > 0 && modifie)
        proc.appliquerCoupes (index, coupes);
    glisse = -1;
    repaint();
}

void VueOnde::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (genre != static_cast<int> (Genre::boucle) || index < 0 || ! zoneOnde().contains (e.getPosition()))
        return;
    if (coupeProche (static_cast<float> (e.x)) >= 0)
        return;
    coupes.push_back (echantillonDe (static_cast<float> (e.x)));
    proc.appliquerCoupes (index, coupes);
}

//==============================================================================
VuePool::VuePool (PluginProcessor& p, Selection& s) : proc (p), selection (s), onde (p, s)
{
    defilement.setViewedComponent (&liste, false);
    defilement.setScrollBarsShown (true, false);
    defilement.setScrollBarThickness (6);
    addAndMakeVisible (defilement);
    addAndMakeVisible (onde);
    ajouter.setTooltip (u8 ("Ajouter des fichiers WAV, AIFF, FLAC ou MP3 au pool (ou les glisser ici)."));
    ajouter.onClick = [this] {
        choix = std::make_unique<juce::FileChooser> (u8 ("Ajouter des sons"), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::canSelectMultipleItems,
                            [this] (const juce::FileChooser& fc) {
                                juce::StringArray chemins;
                                for (const auto& f : fc.getResults())
                                    chemins.add (f.getFullPathName());
                                if (! chemins.isEmpty())
                                    filesDropped (chemins, 0, 0);
                            });
    };
    vider.setTooltip (u8 ("Retirer tous les sons du pool."));
    vider.onClick = [this] {
        proc.viderPool();
        selection.son = -1;
        selection.prevenir();
    };
    usine.setTooltip (u8 ("Remettre le kit d'usine (sons synthétisés) dans le pool."));
    usine.onClick = [this] { proc.ajouterKitUsine(); };
    addAndMakeVisible (ajouter);
    addAndMakeVisible (vider);
    addAndMakeVisible (usine);
    selection.ecouteurs.push_back ([this] {
        for (auto& l : lignes)
            l->repaint();
        onde.rafraichir();
    });
    reconstruire();
}

VuePool::~VuePool() = default;

void VuePool::reconstruire()
{
    lignes.clear();
    for (int i = 0; i < proc.pool().nb(); ++i)
    {
        lignes.push_back (std::make_unique<LigneSon> (proc, selection, i));
        liste.addAndMakeVisible (*lignes.back());
    }
    liste.sendLookAndFeelChange(); // les zones de texte des nouvelles lignes reprennent l'habillage (docs/PIEGES.md)
    resized();
}

void VuePool::rafraichir()
{
    bool memeForme = static_cast<int> (lignes.size()) == proc.pool().nb();
    if (memeForme)
        for (auto& l : lignes)
            l->mettreAJour();
    else
        reconstruire();
    onde.rafraichir();
    repaint();
}

void VuePool::paint (juce::Graphics& g)
{
    auto gauche = getLocalBounds().withWidth (getWidth() * 55 / 100);
    droz::ui::drawPanel (g, gauche, "Pool");
    const auto& pool = proc.pool();
    g.setColour (c::dim);
    g.setFont (droz::ui::body (11.0f));
    const auto info = juce::String (pool.nb()) + " / 64 sons  ·  " + juce::String (pool.secondesTotal(), 1).replace (".", ",")
                      + " / 60 s  " + u8 ("·  glisse des WAV, AIFF, FLAC, MP3 ici");
    g.drawText (info, gauche.reduced (droz::ui::metrics::gap).removeFromTop (14).withTrimmedLeft (44), juce::Justification::centredLeft);
    if (pool.nb() == 0)
    {
        g.setFont (droz::ui::body (13.0f));
        g.drawText (u8 ("Pool vide : glisse des sons ici, ou remets le kit d'usine."), defilement.getBounds(), juce::Justification::centred);
    }
    if (survol)
    {
        g.setColour (c::accent);
        g.drawRoundedRectangle (gauche.toFloat().reduced (1.0f), droz::ui::metrics::corner, droz::ui::metrics::stroke);
    }
}

void VuePool::resized()
{
    auto r = getLocalBounds();
    auto gauche = r.removeFromLeft (getWidth() * 55 / 100);
    r.removeFromLeft (droz::ui::metrics::gap);
    onde.setBounds (r);
    auto inner = gauche.reduced (droz::ui::metrics::gap);
    auto haut = inner.removeFromTop (18);
    usine.setBounds (haut.removeFromRight (84).withHeight (18));
    haut.removeFromRight (6);
    vider.setBounds (haut.removeFromRight (60).withHeight (18));
    haut.removeFromRight (6);
    ajouter.setBounds (haut.removeFromRight (70).withHeight (18));
    inner.removeFromTop (6);
    defilement.setBounds (inner);
    const int hLigne = 26;
    const int largeur = inner.getWidth() - 8;
    liste.setSize (largeur, std::max (inner.getHeight(), hLigne * static_cast<int> (lignes.size())));
    for (size_t i = 0; i < lignes.size(); ++i)
        lignes[i]->setBounds (0, static_cast<int> (i) * hLigne, largeur, hLigne - 2);
}

bool VuePool::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3"))
            return true;
    return false;
}

void VuePool::filesDropped (const juce::StringArray& files, int, int)
{
    survol = false;
    juce::StringArray sons;
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3"))
            sons.add (f);
    const auto erreur = proc.ajouterFichiers (sons);
    if (message)
        message (erreur.isEmpty() ? juce::String (sons.size()) + u8 (" fichier(s) ajouté(s) au pool, analysés et tagués.") : erreur);
    rafraichir();
}
} // namespace pf::ui
