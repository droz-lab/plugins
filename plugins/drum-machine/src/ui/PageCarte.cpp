// La carte des sons de la bibliotheque ("la galaxie"). Le fond est une image opaque, refaite seulement quand la vue ou les
// filtres changent ; le survol ne repeint que l'etiquette ; les samples se lisent dans le Chargeur.
#include "PageBiblio.h"

namespace ddm::ui
{
namespace
{
constexpr float zoomMax = 24.0f;
constexpr juce::uint32 arretMs = 180; // rester ce temps sur un son, c'est s'y arreter
constexpr float marge = 6.0f; // sortir d'autant de la carte, c'est emporter le son
}

PageBiblio::Carte::Carte (PageBiblio& page) : b (page)
{
    plus.setTooltip (fr ("Zoomer (molette)"));
    moins.setTooltip (fr ("Reculer (molette)"));
    tout.setTooltip (fr ("Revoir toute la carte"));
    plus.onClick = [this] { zoomer (1.6f, { 0.5f, 0.5f }); };
    moins.onClick = [this] { zoomer (1.0f / 1.6f, { 0.5f, 0.5f }); };
    tout.onClick = [this] { zoomer (0.0f, { 0.5f, 0.5f }); };
    for (auto* q : { &plus, &moins, &tout })
        addAndMakeVisible (*q);
}

void PageBiblio::Carte::resized()
{
    fond = {};
    tout.setBounds (getWidth() - 62, 8, 54, 24);
    plus.setBounds (getWidth() - 96, 8, 30, 24);
    moins.setBounds (getWidth() - 130, 8, 30, 24);
}

void PageBiblio::Carte::refaire()
{
    points.clear();
    if (b.sons)
    {
        const auto aimes = b.c.p.dossiers->favoris();
        const auto aime = [&aimes] (auto&& cle) { return ! aimes.empty() && aimes.count (cle()) != 0; };
        if (b.c.p.dossiers->visible (Dossiers::usine))
            for (const auto& p : timbre::carte())
                points.push_back ({ p.son, nullptr, p.x, p.y, b.gardes.count (p.son) != 0, aime ([&p] { return Passage::cleDe (*p.son); }) });
        const auto filtre = b.c.p.dossiers->filtre();
        for (const auto& v : b.echantillons->v)
            if (filtre.voit (*v.s))
                points.push_back ({ nullptr, v.s.get(), v.x, v.y, b.gardesEch.count (v.s.get()) != 0, aime ([&v] { return Passage::cleDe (*v.s); }) });
    }
    survol = nullptr;
    voisinsDe = nullptr;
    cinq.clear();
    fond = {};
    repaint();
}

juce::Point<float> PageBiblio::Carte::place (const Point& p) const
{
    const auto z = zone();
    return { z.getCentreX() + (p.x - centre.x) * zoom * z.getWidth(), z.getCentreY() - (p.y - centre.y) * zoom * z.getHeight() };
}

const PageBiblio::Carte::Point* PageBiblio::Carte::sous (juce::Point<float> q) const
{
    const Point* s = nullptr;
    float mieux = 20.0f;
    for (const auto& p : points)
        if (p.garde)
            if (const float d = place (p).getDistanceFrom (q); d < mieux)
            {
                mieux = d;
                s = &p;
            }
    return s;
}

const PageBiblio::Carte::Point* PageBiblio::Carte::trouver (const void* qui) const
{
    const auto i = std::find_if (points.begin(), points.end(), [qui] (const Point& p) { return p.qui() == qui; });
    return qui != nullptr && i != points.end() ? &*i : nullptr;
}

const PageBiblio::Carte::Point* PageBiblio::Carte::trouver (const Passage& p) const
{
    if (p.son != nullptr)
        return trouver ((const void*) p.son);
    const auto* v = p.ech != nullptr ? b.echantillons->trouver (p.ech->chemin) : nullptr; // relu depuis, le sample a pu changer d'adresse
    return v != nullptr ? trouver ((const void*) v->s.get()) : nullptr;
}

const PageBiblio::Carte::Point* PageBiblio::Carte::duMoment() const
{
    const auto& extra = b.c.m.extra[(size_t) b.c.piste];
    if (b.c.m.sampleSeul (b.c.piste))
    {
        const auto* v = b.echantillons->trouver (extra.sample);
        return v != nullptr ? trouver ((const void*) v->s.get()) : nullptr;
    }
    const auto* u = extra.son.isNotEmpty() ? timbre::trouver (extra.son.toRawUTF8()) : nullptr;
    return u != nullptr ? trouver ((const void*) u->son) : nullptr;
}

//==============================================================================
void PageBiblio::Carte::voir (float unZoom, juce::Point<float> unCentre)
{
    unZoom = juce::jlimit (1.0f, zoomMax, unZoom);
    const float demi = 0.5f / unZoom;
    unCentre = { juce::jlimit (demi, 1.0f - demi, unCentre.x), juce::jlimit (demi, 1.0f - demi, unCentre.y) };
    if (juce::exactlyEqual (unZoom, zoom) && unCentre == centre)
        return;
    zoom = unZoom;
    centre = unCentre;
    fond = {};
    repaint();
}

void PageBiblio::Carte::zoomerSur (float facteur, juce::Point<float> ou)
{
    const auto z = zone();
    const juce::Point<float> d ((ou.x - z.getCentreX()) / z.getWidth(), (z.getCentreY() - ou.y) / z.getHeight());
    const auto fixe = centre + d / zoom; // ce qui est sous la souris y reste
    const float z2 = juce::jlimit (1.0f, zoomMax, zoom * facteur);
    voir (z2, fixe - d / z2);
}

void PageBiblio::Carte::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    zoomerSur (std::pow (2.0f, juce::jlimit (-1.0f, 1.0f, w.deltaY * 2.0f)), e.position);
}

void PageBiblio::Carte::survoler (const Point* p)
{
    const auto* q = p != nullptr ? p->qui() : nullptr;
    if (q == survol)
        return;
    const auto salir = [this] (const Point* s) { if (s != nullptr) repaint (cadreNom (*s).expanded (3.0f).toNearestInt()); };
    salir (trouver (survol));
    survol = q;
    salir (p);
    if (p != nullptr && p->ech != nullptr && geste == Geste::aucun)
        survolDepuis = juce::Time::getMillisecondCounter();
    else
        survolDepuis = 0;
}

void PageBiblio::Carte::tic()
{
    // On s'attarde sur un sample : il se lit d'avance, le clic repond tout de suite. Pas ceux qu'on ne fait que traverser.
    if (survolDepuis == 0 || juce::Time::getMillisecondCounter() - survolDepuis < 100)
        return;
    survolDepuis = 0;
    if (const auto* p = trouver (survol); p != nullptr && p->ech != nullptr)
        b.chargeur.prevoir (p->ech->shared_from_this());
}

void PageBiblio::Carte::mouseDown (const juce::MouseEvent& e)
{
    pose = {};
    arret = {};
    survolDepuis = 0;
    dehors = false;
    geste = e.mods.isLeftButtonDown() && ! e.mods.isPopupMenu() && sous (e.position) != nullptr ? Geste::promenade : Geste::deplacement;
    centreDepart = centre;
    if (geste == Geste::promenade)
    {
        avant = b.c.p.garder (b.c.piste);
        poser (e.position);
    }
}

void PageBiblio::Carte::mouseDrag (const juce::MouseEvent& e)
{
    if (geste == Geste::deplacement)
    {
        if (zoom <= 1.0f)
            return;
        const auto z = zone();
        return voir (zoom, { centreDepart.x - (float) e.getDistanceFromDragStartX() / (zoom * z.getWidth()), centreDepart.y + (float) e.getDistanceFromDragStartY() / (zoom * z.getHeight()) });
    }
    if (geste != Geste::promenade)
        return;
    if (getLocalBounds().toFloat().expanded (marge).contains (e.position))
    {
        if (std::exchange (dehors, false))
            b.porter ({}, e, true); // revenue sans rien poser
        return poser (e.position);
    }
    if (! dehors)
    {
        // Le chemin vers la sortie passe sur d'autres points : on emporte celui sur lequel la main s'etait arretee
        if (! pose.vide() && juce::Time::getMillisecondCounter() - poseDepuis >= arretMs)
            arret = pose;
        dehors = ! arret.vide();
        survoler (nullptr);
    }
    if (dehors)
        b.porter (arret, e, false);
}

void PageBiblio::Carte::mouseUp (const juce::MouseEvent& e)
{
    if (std::exchange (geste, Geste::aucun) == Geste::promenade && std::exchange (dehors, false))
    {
        if (! b.porter (arret, e, true, &avant)) // lache a cote : la piste garde le son qu'on tenait, pas ceux traverses en sortant
            b.poserSur (avant.piste, arret);
    }
    avant = {};
}

void PageBiblio::Carte::poser (juce::Point<float> q)
{
    const auto* s = sous (q);
    survoler (s);
    if (s == nullptr)
        return;
    auto neuf = s->passage();
    if (neuf.cle == pose.cle)
        return;
    const auto t = juce::Time::getMillisecondCounter();
    if (pose.vide())
        arret = neuf;
    else if (t - poseDepuis >= arretMs)
        arret = pose;
    pose = neuf;
    poseDepuis = t;
    b.poserSur (b.c.piste, neuf);
}

//==============================================================================
void PageBiblio::Carte::dessinerFond (float echelle)
{
    echelleFond = echelle;
    const int w = juce::jmax (1, juce::roundToInt ((float) getWidth() * echelle)), h = juce::jmax (1, juce::roundToInt ((float) getHeight() * echelle));
    // En memoire, point par point, puis donnee une seule fois a la carte graphique : rien d'autre a envoyer pendant qu'on se promene
    juce::Image im (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    {
        juce::Graphics g (im);
        g.fillAll (couleurs::background);
        g.addTransform (juce::AffineTransform::scale (echelle));
        g.setColour (couleurs::panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), droz::ui::metrics::corner);
    }
    // Plus il y en a, plus ils sont petits ; de pres, ils regrossissent
    const float t = juce::jlimit (3.5f, 11.0f, 11.0f * std::sqrt (300.0f / (float) std::max<size_t> (1, points.size())) * std::sqrt (zoom));
    const auto tampon = [&] (juce::Colour c, bool dessus, bool aime) {
        const int cote = (int) std::ceil (2.0f * t * echelle) + 2;
        juce::Image i (juce::Image::ARGB, cote, cote, true, juce::SoftwareImageType());
        juce::Graphics g (i);
        const juce::Point<float> m ((float) cote * 0.5f, (float) cote * 0.5f);
        const auto disque = [&m] (float d) { return juce::Rectangle<float> (d, d).withCentre (m); };
        if (dessus)
        {
            g.setColour (c.withAlpha (0.18f));
            g.fillEllipse (disque (2.0f * t * echelle));
        }
        g.setColour (c.withAlpha (dessus ? 1.0f : 0.3f));
        g.fillEllipse (disque ((dessus ? t : t * 0.36f) * echelle));
        if (aime)
        {
            g.setColour (couleurs::text);
            g.drawEllipse (disque (1.5f * t * echelle), 1.2f * echelle);
        }
        return i;
    };
    std::map<int, juce::Image> tampons;
    std::vector<const Point*> visibles;
    const auto cadre = getLocalBounds().toFloat();
    {
        juce::Image::BitmapData vers (im, juce::Image::BitmapData::readWrite);
        for (const bool dessus : { false, true }) // les sons filtres dessous, petits et eteints
            for (const auto& p : points)
            {
                if (p.garde != dessus)
                    continue;
                const auto q = place (p);
                if (! cadre.contains (q))
                    continue;
                if (dessus)
                    visibles.push_back (&p);
                auto& i = tampons[(int) p.machine() * 4 + (dessus ? 2 : 0) + (p.aime ? 1 : 0)];
                if (i.isNull())
                    i = tampon (teinteMachine (p.machine()), dessus, p.aime);
                const juce::Image::BitmapData de (i, juce::Image::BitmapData::readOnly);
                const int x0 = juce::roundToInt (q.x * echelle - (float) de.width * 0.5f), y0 = juce::roundToInt (q.y * echelle - (float) de.height * 0.5f);
                for (int y = std::max (0, -y0); y < std::min (de.height, h - y0); ++y)
                {
                    const auto* a = reinterpret_cast<const juce::PixelARGB*> (de.getLinePointer (y));
                    auto* v = reinterpret_cast<juce::PixelARGB*> (vers.getLinePointer (y0 + y));
                    for (int x = std::max (0, -x0); x < std::min (de.width, w - x0); ++x)
                        if (a[x].getAlpha() != 0)
                            v[x0 + x].blend (a[x]);
                }
            }
    }
    juce::Graphics g (im);
    g.addTransform (juce::AffineTransform::scale (echelle));
    if (visibles.size() <= 45 && zoom > 1.0f) // assez de place : les noms
    {
        g.setFont (droz::ui::body (11.0f));
        g.setColour (couleurs::dim);
        for (const auto* p : visibles)
            g.drawText (p->nom(), juce::Rectangle<float> (130.0f, 14.0f).withCentre (place (*p).translated (0.0f, t + 5.0f)), juce::Justification::centred, true);
    }
    if (points.empty() || visibles.empty())
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (points.empty() ? fr ("Tout est caché : clique sur un dossier à gauche pour le revoir.") : zoom > 1.0f ? fr ("Rien par ici : recule avec la molette, ou « Tout ».") : fr ("Rien ne correspond : retire un filtre."),
                    getLocalBounds(), juce::Justification::centred);
    }
    // Reperes et legende
    auto bas = getLocalBounds().reduced (8, 6).removeFromBottom (20);
    g.setColour (couleurs::panel.withAlpha (0.85f));
    g.fillRect (bas);
    bas.reduce (6, 1);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (couleurs::dim);
    g.drawText ("GRAVE", bas, juce::Justification::centredLeft);
    g.drawText ("AIGU", bas, juce::Justification::centredRight);
    g.drawText ("LONG", getLocalBounds().reduced (14, 8).removeFromTop (14), juce::Justification::centredLeft);
    g.drawText ("COURT", bas.translated (0, -20), juce::Justification::centredLeft);
    static constexpr const char* noms[] = { "Kick", "Snare et clap", "Hats", "Cymbales", "Peaux et lames", "Cloches et tôles" };
    g.setFont (droz::ui::body (11.0f));
    float x = 90.0f;
    for (int i = 0; i < 6; ++i)
    {
        g.setColour (droz::reperes::son (i));
        g.fillEllipse (x, (float) bas.getCentreY() - 3.5f, 7.0f, 7.0f);
        g.setColour (couleurs::dim);
        const float l = juce::GlyphArrangement::getStringWidth (droz::ui::body (11.0f), fr (noms[i]));
        g.drawText (fr (noms[i]), juce::Rectangle<float> (x + 12.0f, (float) bas.getY(), l + 4.0f, 18.0f), juce::Justification::centredLeft);
        x += l + 34.0f;
    }
    // Une image de carte graphique relue par le processeur a chaque dessin couterait cher, et l'inverse aussi
    const auto* fenetre = getPeer();
    fond = fenetre != nullptr && fenetre->getCurrentRenderingEngine() == 0 ? im : juce::NativeImageType().convert (im);
}

juce::Rectangle<float> PageBiblio::Carte::cadreNom (const Point& p) const
{
    const float l = std::min (320.0f, juce::GlyphArrangement::getStringWidth (droz::ui::body (13.0f), p.nom()) + 16.0f);
    return juce::Rectangle<float> (l, 22.0f).withCentre (place (p).translated (0.0f, -26.0f)).constrainedWithin (getLocalBounds().toFloat().reduced (4.0f));
}

void PageBiblio::Carte::paint (juce::Graphics& g)
{
    const float echelle = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (fond.isNull() || std::abs (echelle - echelleFond) > 0.01f)
        dessinerFond (echelle);
    g.drawImage (fond, getLocalBounds().toFloat());

    // Le trajet des derniers sons, de plus en plus pale
    const auto& fil = b.c.p.fil.tous();
    const Point* avantLui = nullptr;
    int n = 0;
    for (const auto& q : fil)
    {
        const auto* p = trouver (q);
        if (p == nullptr)
            continue;
        const auto ou = place (*p);
        if (avantLui != nullptr && n < 10)
        {
            g.setColour (couleurs::variation.withAlpha (0.55f * (1.0f - (float) n / 10.0f)));
            g.drawLine ({ place (*avantLui), ou }, 1.2f);
        }
        if (q.epingle)
        {
            g.setColour (couleurs::variation);
            g.drawEllipse (juce::Rectangle<float> (15.0f, 15.0f).withCentre (ou), 1.5f);
        }
        avantLui = p;
        ++n;
    }

    const Point* ici = duMoment();
    const Point* vise = trouver (survol);
    if (ici != nullptr) // ses cinq plus proches a l'oreille, meme s'ils sont un peu plus loin sur la carte
    {
        auto empreinte = [] (const Point& p) -> const timbre::Empreinte* {
            if (p.ech != nullptr)
                return &p.ech->e;
            const auto* q = timbre::trouver (p.son->id);
            return q != nullptr ? &q->e : nullptr;
        };
        if (voisinsDe != ici->qui())
        {
            voisinsDe = ici->qui();
            cinq.clear();
            std::vector<std::pair<float, const Point*>> v;
            if (const auto* e = empreinte (*ici))
                for (const auto& p : points)
                    if (const auto* f = &p != ici ? empreinte (p) : nullptr)
                        v.push_back ({ timbre::distance (*e, *f), &p });
            const auto m = std::min<size_t> (5, v.size());
            std::partial_sort (v.begin(), v.begin() + (std::ptrdiff_t) m, v.end(), [] (const auto& p, const auto& q) { return p.first < q.first; });
            for (size_t i = 0; i < m; ++i)
                cinq.push_back (v[i].second);
        }
        g.setColour (couleurs::text.withAlpha (0.35f));
        for (const auto* p : cinq)
            g.drawLine ({ place (*ici), place (*p) }, 1.0f);
        g.setColour (couleurs::accent);
        g.drawEllipse (juce::Rectangle<float> (21.0f, 21.0f).withCentre (place (*ici)), 2.0f);
    }
    auto etiquette = [&] (const Point& p) {
        const auto r = cadreNom (p);
        if (! g.clipRegionIntersects (r.toNearestInt()))
            return;
        g.setColour (couleurs::background);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (p.nom(), r.reduced (6.0f, 0.0f), juce::Justification::centred, true);
    };
    if (ici != nullptr && ici != vise && getLocalBounds().toFloat().contains (place (*ici)))
        etiquette (*ici);
    if (vise != nullptr)
        etiquette (*vise);
}
} // namespace ddm::ui
