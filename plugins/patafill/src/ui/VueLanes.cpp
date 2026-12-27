#include "VueLanes.h"

namespace pf::ui
{
namespace c = pf::look::colours;

namespace
{
constexpr int hLane = 34;
const juce::String legende = juce::String::fromUTF8 ("glisser : valeur  ·  clic droit glissé (ou Alt) : hasard  ·  double-clic : défaut");
} // namespace

//==============================================================================
/** Une lane : couleur, ecoute, nom et tag, forme d'onde, poids, enveloppe, filtre, pitch, volume, nombre de coups. */
class LaneSon final : public juce::Component, public juce::SettableTooltipClient
{
public:
    const int index, lane;

    LaneSon (PluginProcessor& p, Selection& s, int son, int l) : index (son), lane (l), proc (p), selection (s)
    {
        auto relier = [this] (const MiniPotard::Def& d, Plage& (*acces) (ReglagesSon&)) {
            auto k = std::make_unique<MiniPotard> (d);
            const float e = d.echelle;
            k->change = [this, acces, e] (float b, float h) {
                proc.modifierSon (index, [acces, e, b, h] (Son& x) {
                    acces (x.reglages).base = b * e;
                    acces (x.reglages).alea = h * e;
                }, true);
            };
            addAndMakeVisible (*k);
            potards.push_back ({ std::move (k), acces, e });
        };
        poids = std::make_unique<MiniPotard> (defs::poids);
        poids->change = [this] (float b, float) { proc.modifierSon (index, [b] (Son& x) { x.poids = b * 0.01f; }, false); };
        addAndMakeVisible (*poids);
        relier (defs::pitch, [] (ReglagesSon& r) -> Plage& { return r.pitch; });
        relier (defs::haas, [] (ReglagesSon& r) -> Plage& { return r.haas; });
        relier (defs::volume, [] (ReglagesSon& r) -> Plage& { return r.volume; });
        enveloppe.change = [this] (int pt, float b, float h) {
            proc.modifierSon (index, [pt, b, h] (Son& x) {
                Plage& pl = pt == 0 ? x.reglages.envA : (pt == 1 ? x.reglages.envD : (pt == 2 ? x.reglages.envR : x.reglages.envS));
                pl.base = b;
                pl.alea = h;
            }, true);
        };
        filtre.change = [this] (int n, float b, float h) {
            proc.modifierSon (index, [n, b, h] (Son& x) {
                Plage& pl = n == 0 ? x.reglages.coupeBas : x.reglages.coupeHaut;
                pl.base = b;
                pl.alea = h;
            }, true);
        };
        addAndMakeVisible (enveloppe);
        addAndMakeVisible (filtre);
        setTooltip (u8 ("Clic : choisir ce son (double-clic sur le break pour en ajouter un coup). Clic sur le triangle : l'écouter.\n"
                        "Glisser la pastille (ou le nom) sur le break : y ajouter un coup de ce son.\n"
                        "Glisser la forme d'onde : le son en WAV, à déposer dans l'arrangement.\n"
                        "◀ ▶ : son précédent / suivant du même tag · dé : un autre son du pool au hasard (jamais un son déjà dans le fill).\n"
                        "Suppr : retirer ce son du fill (tous ses coups ; il reste dans le pool)."));
        setWantsKeyboardFocus (true);
        mettreAJour();
    }

    void mettreAJour()
    {
        if (index >= proc.pool().nb())
            return;
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        tag = s.tag;
        const auto teinte = couleurLane (lane);
        poids->definir (s.poids * 100.0f, 0.0f);
        poids->couleur (teinte);
        auto r = s.reglages;
        for (auto& p : potards)
        {
            p.potard->definir (p.acces (r).base / p.echelle, p.acces (r).alea / p.echelle);
            p.potard->couleur (teinte);
        }
        enveloppe.definir (s.reglages);
        enveloppe.couleur (teinte);
        filtre.definir (s.reglages.coupeBas, s.reglages.coupeHaut);
        filtre.couleur (teinte);
        nbCoups = 0;
        const auto& f = proc.fillCourant();
        for (int i = 0; i < f.nbCoups; ++i)
            nbCoups += f.coups[i].son == index ? 1 : 0;
        calculerOnde();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const bool choisi = selection.son == index;
        const auto teinte = couleurLane (lane);
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (choisi ? c::line.withAlpha (0.9f) : teinte.withAlpha (0.06f));
        g.fillRoundedRectangle (r, pf::look::metrics::corner);
        g.setColour (teinte);
        g.fillRoundedRectangle (r.withWidth (4.0f), 2.0f);
        const auto col = VueLanes::colonnes (getWidth());
        auto zone = [&] (int i) { return juce::Rectangle<int> (col.c[i].getStart(), 0, col.c[i].getLength(), getHeight()); };

        auto jeu = zone (0).toFloat().withSizeKeepingCentre (9.0f, 11.0f);
        juce::Path tri;
        tri.addTriangle (jeu.getX(), jeu.getY(), jeu.getX(), jeu.getBottom(), jeu.getRight(), jeu.getCentreY());
        g.setColour (teinte);
        g.fillPath (tri);
        // Fleches et de, a droite du nom.
        for (int b = 0; b < 3; ++b)
        {
            const auto rb = boutonLane (b).toFloat();
            const bool dessus = b == survolBouton;
            g.setColour (dessus ? teinte.withAlpha (0.3f) : c::background.withAlpha (0.5f));
            g.fillRoundedRectangle (rb, 3.0f);
            g.setColour (dessus ? c::text : teinte.withAlpha (0.9f));
            if (b < 2)
            {
                auto t = rb.withSizeKeepingCentre (6.0f, 8.0f);
                juce::Path fl;
                if (b == 0)
                    fl.addTriangle (t.getRight(), t.getY(), t.getRight(), t.getBottom(), t.getX(), t.getCentreY());
                else
                    fl.addTriangle (t.getX(), t.getY(), t.getX(), t.getBottom(), t.getRight(), t.getCentreY());
                g.fillPath (fl);
            }
            else
                dessinerDe (g, rb.reduced (3.0f), dessus ? c::text : teinte);
        }
        auto zn = zone (1).reduced (0, 7).withTrimmedRight (3 * 22 + 6);
        g.setColour (c::text);
        g.setFont (pf::look::body (13.5f));
        g.drawText (nom, zn.removeFromTop (zn.getHeight() / 2 + 2), juce::Justification::centredLeft, true);
        g.setColour (c::dim);
        g.setFont (pf::look::caps (8.5f));
        g.drawText (pf::look::upper (u8 (nomTag (tag))) + u8 ("  ·  ") + juce::String (nbCoups) + (nbCoups > 1 ? " COUPS" : " COUP"), zn,
                    juce::Justification::centredLeft, true);

        const auto zo = zone (2).toFloat().reduced (0.0f, 6.0f);
        g.setColour (c::background.withAlpha (0.5f));
        g.fillRoundedRectangle (zo, 3.0f);
        const float milieu = zo.getCentreY();
        g.setColour (teinte.withAlpha (0.85f));
        for (size_t x = 0; x < onde.size(); ++x)
        {
            const float h = std::max (0.5f, onde[x] * zo.getHeight() * 0.45f);
            g.fillRect (juce::Rectangle<float> (zo.getX() + static_cast<float> (x), milieu - h, 1.0f, 2.0f * h));
        }
    }

    void resized() override
    {
        const auto col = VueLanes::colonnes (getWidth());
        auto place = [&] (juce::Component& comp, int i, int h) {
            comp.setBounds (juce::Rectangle<int> (col.c[i].getStart(), 0, col.c[i].getLength(), getHeight()).withSizeKeepingCentre (col.c[i].getLength(), h));
        };
        place (*poids, 3, getHeight() - 2);
        place (enveloppe, 4, getHeight() - 4);
        place (filtre, 5, getHeight() - 8);
        place (*potards[0].potard, 6, getHeight() - 2);
        place (*potards[1].potard, 7, getHeight() - 2);
        place (*potards[2].potard, 8, getHeight() - 2);
        calculerOnde();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        glisse = false;
        for (int b = 0; b < 3; ++b)
            if (boutonLane (b).contains (e.getPosition()))
            {
                changerSon (b);
                return;
            }
        selection.choisirSon (index);
        selection.prevenir();
        grabKeyboardFocus();
        const auto col = VueLanes::colonnes (getWidth());
        if (col.c[0].contains (e.x) || col.c[2].contains (e.x))
            proc.ecouterSon (index);
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k.getKeyCode() != juce::KeyPress::deleteKey && k.getKeyCode() != juce::KeyPress::backspaceKey)
            return false;
        if (proc.params.verrou())
            return true;
        // Retire le son du fill (tous ses coups), pas du pool.
        auto f = std::make_unique<Fill> (proc.fillCourant());
        int n = 0;
        for (int i = 0; i < f->nbCoups; ++i)
            if (f->coups[i].son != index)
                f->coups[n++] = f->coups[i];
        f->nbCoups = n;
        selection.coup = -1;
        proc.definirFill (*f, true);
        selection.prevenir();
        return true;
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto col = VueLanes::colonnes (getWidth());
        if (! glisse && col.c[2].contains (e.getMouseDownX()) && e.getDistanceFromDragStart() >= 6)
        {
            // Depuis la forme d'onde : le son en WAV, glisse vers l'arrangement.
            glisse = true;
            const auto fichier = proc.exporterSon (index);
            if (fichier.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, this);
            return;
        }
        const bool depuisPastille = e.getMouseDownX() < col.c[1].getEnd();
        if (glisse || ! depuisPastille || e.getDistanceFromDragStart() < 6)
            return;
        if (auto* dd = juce::DragAndDropContainer::findParentDragContainerFor (this))
        {
            glisse = true;
            juce::Image img (juce::Image::ARGB, 36, 18, true);
            {
                juce::Graphics gi (img);
                gi.setColour (couleurLane (lane));
                gi.fillRoundedRectangle (1.0f, 2.0f, 34.0f, 14.0f, 3.0f);
            }
            dd->startDragging ("lane:" + juce::String (index), this, juce::ScaledImage (img), true);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        int b = -1;
        for (int k = 0; k < 3; ++k)
            if (boutonLane (k).contains (e.getPosition()))
                b = k;
        if (b != survolBouton)
        {
            survolBouton = b;
            repaint();
        }
        const auto col = VueLanes::colonnes (getWidth());
        setMouseCursor (b < 0 && (e.x < col.c[1].getEnd() || col.c[2].contains (e.x)) ? juce::MouseCursor::DraggingHandCursor
                                                                                     : juce::MouseCursor::NormalCursor);
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        survolBouton = -1;
        repaint();
    }

private:
    juce::Rectangle<int> boutonLane (int b) const
    {
        const auto col = VueLanes::colonnes (getWidth());
        return { col.c[1].getEnd() - (3 - b) * 22, (getHeight() - 20) / 2, 20, 20 };
    }

    /** 0 : son precedent du meme tag ; 1 : suivant ; 2 : un autre son du pool au hasard. */
    void changerSon (int b)
    {
        const int n = proc.pool().nb();
        if (index >= n || proc.params.verrou())
            return;
        // Fleches et de ne tombent jamais sur un son deja dans le fill, et seulement sur ce que Generate peut
        // tirer (types coches dans le pool, sons non exclus).
        std::vector<bool> dansFill (static_cast<size_t> (n), false);
        const auto& f = proc.fillCourant();
        for (int i = 0; i < f.nbCoups; ++i)
            if (f.coups[i].son < n)
                dansFill[f.coups[i].son] = true;
        std::vector<int> candidats;
        for (int k = 0; k < n; ++k)
            if ((k == index || (proc.sonTirable (k) && ! dansFill[static_cast<size_t> (k)])) && (b == 2 || proc.pool().son (k).tag == tag))
                candidats.push_back (k);
        if (candidats.size() < 2)
            return;
        int nouveau = index;
        if (b == 2)
        {
            while (nouveau == index)
                nouveau = candidats[static_cast<size_t> (juce::Random::getSystemRandom().nextInt (static_cast<int> (candidats.size())))];
        }
        else
        {
            const auto it = std::find (candidats.begin(), candidats.end(), index);
            const int pos = it == candidats.end() ? 0 : static_cast<int> (it - candidats.begin());
            const int m = static_cast<int> (candidats.size());
            nouveau = candidats[static_cast<size_t> ((pos + (b == 0 ? m - 1 : 1)) % m)];
        }
        selection.choisirSon (nouveau);
        proc.remplacerSon (index, nouveau);
        proc.ecouterSon (nouveau);
    }

    void calculerOnde()
    {
        const auto col = VueLanes::colonnes (getWidth());
        const int n = std::max (1, col.c[2].getLength());
        onde.assign (static_cast<size_t> (n), 0.0f);
        if (index >= proc.pool().nb())
            return;
        const auto& s = proc.pool().son (index);
        const auto* src = proc.pool().source (s.source);
        if (src == nullptr || src->audio == nullptr || s.fin <= s.debut)
            return;
        const auto& a = *src->audio;
        float crete = 1.0e-6f;
        for (int x = 0; x < n; ++x)
        {
            const int d = s.debut + static_cast<int> (static_cast<juce::int64> (s.fin - s.debut) * x / n);
            const int f = std::min (a.getNumSamples(), s.debut + static_cast<int> (static_cast<juce::int64> (s.fin - s.debut) * (x + 1) / n));
            float m = 0.0f;
            for (int i = d; i < f; ++i)
                for (int ch = 0; ch < a.getNumChannels(); ++ch)
                    m = std::max (m, std::abs (a.getSample (ch, i)));
            onde[static_cast<size_t> (x)] = m;
            crete = std::max (crete, m);
        }
        for (auto& v : onde)
            v /= crete;
    }

    PluginProcessor& proc;
    Selection& selection;
    juce::String nom;
    Tag tag = Tag::perc;
    int nbCoups = 0, survolBouton = -1;
    bool glisse = false;
    std::vector<float> onde;
    std::unique_ptr<MiniPotard> poids;
    struct Relie
    {
        std::unique_ptr<MiniPotard> potard;
        Plage& (*acces) (ReglagesSon&);
        float echelle;
    };
    std::vector<Relie> potards;
    VueEnveloppe enveloppe;
    FiltreMini filtre;
};

//==============================================================================
VueLanes::Colonnes VueLanes::colonnes (int largeur)
{
    // 0 ecoute, 1 nom, 2 onde, 3 poids, 4 enveloppe, 5 filtre, 6 pitch, 7 Haas, 8 volume.
    static constexpr int fixes[9] = { 24, 0, 170, 50, 320, 210, 50, 50, 50 };
    constexpr int ecart = 18;
    int somme = 12;
    for (int i = 0; i < 9; ++i)
        somme += fixes[i] + (i > 0 ? ecart : 0);
    const int nomLarge = std::max (120, largeur - somme - 8);
    Colonnes col;
    int x = 12;
    for (int i = 0; i < 9; ++i)
    {
        if (i > 0)
            x += ecart;
        const int w = i == 1 ? nomLarge : fixes[i];
        col.c[i] = { x, x + w };
        x += w;
    }
    return col;
}

VueLanes::VueLanes (PluginProcessor& p, Selection& s) : proc (p), selection (s)
{
    plus.setTooltip (u8 ("Ajouter un son au fill : choisis une catégorie (un son au hasard, selon les poids, pris hors du fill) "
                         "ou un son précis. Son coup va sur le premier pas libre."));
    plus.onClick = [this] { menuPlus(); };
    addAndMakeVisible (plus);
    selection.ecouteurs.push_back ([this] {
        for (auto& l : lanes)
            l->repaint();
    });
}

VueLanes::~VueLanes() = default;

void VueLanes::definirLanes (const std::vector<int>& s)
{
    if (s == sons)
    {
        rafraichir();
        return;
    }
    sons = s;
    lanes.clear();
    for (size_t k = 0; k < sons.size() && k < static_cast<size_t> (maxLanes); ++k)
    {
        lanes.push_back (std::make_unique<LaneSon> (proc, selection, sons[k], static_cast<int> (k)));
        addAndMakeVisible (*lanes.back());
    }
    resized();
    repaint();
}

void VueLanes::menuPlus()
{
    const auto& f = proc.fillCourant();
    juce::PopupMenu menu;
    for (auto tg : types)
    {
        const int t = static_cast<int> (tg);
        juce::PopupMenu sous;
        sous.addItem (1000 + t, u8 ("Au hasard"));
        sous.addSeparator();
        int n = 0;
        for (int k = 0; k < proc.pool().nb(); ++k)
        {
            const auto& son = proc.pool().son (k);
            if (son.genre == Genre::boucle || static_cast<int> (son.tag) != t)
                continue;
            bool dans = false;
            for (int i = 0; i < f.nbCoups && ! dans; ++i)
                dans = f.coups[i].son == k;
            if (! dans)
            {
                sous.addItem (1 + k, son.nom);
                ++n;
            }
        }
        menu.addSubMenu (u8 (nomTag (tg)), sous, n > 0);
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (plus), [this] (int choix) {
        if (choix <= 0)
            return;
        const int son = choix >= 1000 ? proc.sonAuHasard (choix - 1000) : choix - 1;
        const auto erreur = proc.ajouterSonAuFill (son);
        if (erreur.isNotEmpty() && message)
            message (erreur);
        else if (son >= 0)
        {
            selection.choisirSon (son);
            selection.prevenir();
        }
    });
}

void VueLanes::rafraichir()
{
    for (auto& l : lanes)
        l->mettreAJour();
}

void VueLanes::paint (juce::Graphics& g)
{
    pf::look::drawPanel (g, getLocalBounds(), "Sons du fill");
    g.setColour (c::dim);
    g.setFont (pf::look::body (11.0f));
    g.drawText (juce::String (static_cast<int> (lanes.size())) + u8 (" / 8 sons  ·  ") + legende,
                getLocalBounds().reduced (pf::look::metrics::gap).removeFromTop (14).withTrimmedLeft (130), juce::Justification::centredLeft);
    const auto col = colonnes (getWidth() - 2 * pf::look::metrics::gap);
    const int x0 = pf::look::metrics::gap, y = pf::look::metrics::gap + 18;
    g.setColour (c::accent.withAlpha (0.75f));
    g.setFont (pf::look::caps (8.5f));
    const std::pair<int, const char*> titres[] = { { 1, "Son" }, { 2, "Forme" }, { 3, "Poids" }, { 4, "Enveloppe  (A · D/S · R)" }, { 5, "Filtre  (bas · haut)" }, { 6, "Pitch" }, { 7, "Haas" }, { 8, "Volume" } };
    for (const auto& [k, t] : titres)
        g.drawText (pf::look::upper (u8 (t)), juce::Rectangle<int> (x0 + col.c[k].getStart() - (k >= 6 || k == 3 ? 10 : 0), y, col.c[k].getLength() + (k >= 6 || k == 3 ? 20 : 0), 12),
                    k >= 3 && k != 4 && k != 5 ? juce::Justification::centred : juce::Justification::centredLeft, false);
    if (lanes.empty())
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Pas encore de fill : Generate. Les sons du pool sont sur la page Pool."), getLocalBounds().withTrimmedTop (40), juce::Justification::centred);
    }
}

void VueLanes::resized()
{
    auto inner = getLocalBounds().reduced (pf::look::metrics::gap);
    inner.removeFromTop (36);
    for (auto& l : lanes)
    {
        l->setBounds (inner.removeFromTop (hLane - 3));
        inner.removeFromTop (3);
    }
    plus.setBounds (inner.removeFromTop (26).removeFromLeft (44).translated (12, 2));
}
} // namespace pf::ui
