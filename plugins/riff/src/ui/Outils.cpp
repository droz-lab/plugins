#include "Outils.h"

#include <droz/bibliotheque.h>

namespace ui = droz::ui;
using namespace riff;
using textes::u;

juce::Colour couleurCourbe (int i) { return ui::colours::track (i); }

juce::String nomReglage (int p)
{
    if (estCourbe (p))
    {
        static constexpr const char* n[] = { "Amount", "Vitesse" };
        const int k = reglageDe (p);
        return "Courbe " + juce::String (courbeDe (p) + 1) + ", " + (k < cFamille ? juce::String (n[k]) : u ("réglage ") + juce::String (k - cFamille + 1));
    }
    const auto& d = table()[(size_t) p];
    return placeSon (p).seq >= 0 ? d.nom.substring (2) + " " + d.nom.substring (0, 1) : d.nom;
}

//======================================================================================================================
Pot::Pot (Partage& c, int p, const char* n, bool enLigne)
    : param (p), ctx (c), nom (ui::libelle (u (n))), lien (c.proc.apvts, table()[(size_t) p].id, slider), courbable (table()[(size_t) p].courbable()), ligne (enLigne)
{
    const auto& d = table()[(size_t) p];
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, l, 16);
    const auto label = ctx.proc.parametre (p).getLabel();
    slider.setTextValueSuffix (label.isEmpty() || d.entier ? juce::String() : " " + label);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setTooltip (d.bulle + (courbable ? u (" Clic droit : le relier à une courbe.") : juce::String()));
    slider.setPopupMenuEnabled (false);
    slider.onDragStart = [this] { ctx.proc.retenirGeste (param); };
    if (d.min < 0 && std::abs (d.max + d.min) < 0.01f)
        slider.getProperties().set ("drozMilieu", true);
    if (d.groupe == Groupe::courbes && param >= mValeur1 && param < aValeur1 + nbAxes)
        slider.getProperties().set ("drozMilieu", true);
    slider.addMouseListener (this, true);
    if (ligne) // il garde ses gestes de potard, la ligne le dessine
    {
        nom = u (n);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        slider.setAlpha (0);
        slider.onValueChange = [this] { repaint(); };
    }
    addAndMakeVisible (slider);
}

void Pot::nommer (const juce::String& n)
{
    if (const auto x = ligne ? n : ui::libelle (n); std::exchange (nom, x) != x)
        repaint();
}

juce::Rectangle<float> Pot::rond() const
{
    const auto r = getLocalBounds().toFloat().withTrimmedTop (13).withTrimmedBottom (16);
    const float d = juce::jmin (r.getWidth(), r.getHeight());
    return r.withSizeKeepingCentre (d, d);
}
juce::Rectangle<float> Pot::pastille() const { return ligne ? juce::Rectangle<float> (1, 5, 7, 7) : juce::Rectangle<float> (9, 9).withCentre (rond().getTopRight().translated (-5, 6)); }
void Pot::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (ligne ? 0 : 13)); }

void Pot::suivre()
{
    const auto& m = ctx.vue.mouv;
    const int k = courbable ? m.lienDe (param) : -1;
    const int c = k >= 0 ? m.liens[k].courbe : -1;
    const float ici = k >= 0 ? ctx.proc.partCible (param) : 0, am = c >= 0 ? m.c[(size_t) c].amount : 0;
    const float b = k >= 0 ? juce::jlimit (0.0f, 1.0f, ici + am * m.liens[k].moins) : 0, a = k >= 0 ? juce::jlimit (0.0f, 1.0f, ici + am * m.liens[k].plus) : 0;
    const float v = ctx.proc.entendu[(size_t) param].load (std::memory_order_relaxed);
    const float x = ! courbable || std::abs (v - ctx.proc.valeur (param)) < 1.0e-4f * (table()[(size_t) param].max - table()[(size_t) param].min)
                        ? -1.0f : table()[(size_t) param].versPart (v);
    if (const bool ar = ctx.assigne && courbable; ar != armee)
    {
        armee = ar;
        slider.setInterceptsMouseClicks (! ar, ! ar);
        repaint();
    }
    if (c != courbe || std::abs (b - bas) > 1.0e-4f || std::abs (a - haut) > 1.0e-4f || std::abs (x - vu) > 0.003f)
    {
        courbe = c;
        bas = b;
        haut = a;
        vu = x;
        repaint();
    }
}

void Pot::peindreLigne (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float a = isEnabled() ? 1.0f : 0.4f;
    if (vise || armee || isMouseOverOrDragging (true))
    {
        g.setColour (vise || armee ? ui::colours::hauteur.withAlpha (vise ? 0.3f : 0.1f) : ui::colours::line.withAlpha (0.35f));
        g.fillRoundedRectangle (r, 3);
    }
    const auto& d = table()[(size_t) param];
    auto z = getLocalBounds().withTrimmedLeft (11).withTrimmedRight (3).withTrimmedBottom (4);
    const auto valeur = slider.getTextFromValue (slider.getValue());
    const auto f = ui::body (12.0f);
    g.setFont (f);
    g.setColour (ui::colours::text.withAlpha (a));
    g.drawText (valeur, z.removeFromRight (juce::GlyphArrangement::getStringWidthInt (f, valeur) + 2), juce::Justification::centredRight, false);
    g.setColour (ui::colours::dim.withAlpha (a));
    g.drawText (nom, z, juce::Justification::centredLeft, true);
    const auto t = juce::Rectangle<float> (11, r.getBottom() - 4, r.getWidth() - 14, 2);
    const auto x = [&t] (float p) { return t.getX() + juce::jlimit (0.0f, 1.0f, p) * t.getWidth(); };
    g.setColour (ui::colours::line);
    g.fillRect (t);
    const float p = d.versPart ((float) slider.getValue()), zero = slider.getProperties().contains ("drozMilieu") ? 0.5f : 0.0f;
    g.setColour (teinte.withMultipliedAlpha (a));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (x (juce::jmin (p, zero)), t.getY(), x (juce::jmax (p, zero)), t.getBottom()));
    if (courbe >= 0)
    {
        g.setColour (couleurCourbe (courbe));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (x (juce::jmin (bas, haut)), t.getY() - 1.5f, x (juce::jmax (bas, haut)), t.getY()));
        g.fillEllipse (pastille());
    }
    if (vu >= 0)
    {
        g.setColour (ui::colours::variation);
        g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ x (vu), t.getCentreY() }));
    }
}

void Pot::paint (juce::Graphics& g)
{
    if (ligne)
        return peindreLigne (g);
    if (vise || armee)
    {
        g.setColour (ui::colours::hauteur.withAlpha (vise ? 0.3f : 0.1f));
        g.fillEllipse (rond().expanded (2));
    }
    g.setColour (isEnabled() ? ui::colours::dim : ui::colours::dim.withAlpha (0.4f));
    g.setFont (ui::policeLibelle (8.0f));
    g.drawText (nom, getLocalBounds().removeFromTop (12), juce::Justification::centred, true);
}

void Pot::paintOverChildren (juce::Graphics& g)
{
    if (ligne)
        return;
    const auto r = rond();
    const float R = r.getWidth() * 0.5f - 3.5f;
    const auto p = slider.getRotaryParameters();
    const auto angle = [&p] (float x) { return p.startAngleRadians + juce::jlimit (0.0f, 1.0f, x) * (p.endAngleRadians - p.startAngleRadians); };
    if (courbe >= 0)
    {
        juce::Path a;
        a.addCentredArc (r.getCentreX(), r.getCentreY(), R, R, 0, angle (juce::jmin (bas, haut)), angle (juce::jmax (bas, haut)), true);
        g.setColour (couleurCourbe (courbe));
        g.strokePath (a, juce::PathStrokeType (2.0f));
        g.fillEllipse (pastille());
    }
    if (vu >= 0) // ce qu'on entend vraiment
    {
        const float a = angle (vu), q = R - 4.5f;
        g.setColour (ui::colours::variation);
        g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ r.getCentreX() + q * std::sin (a), r.getCentreY() - q * std::cos (a) }));
    }
    if (armee)
    {
        g.setColour (ui::colours::hauteur.withAlpha (0.8f));
        g.drawEllipse (r.expanded (1), 1.2f);
    }
}

void Pot::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        menu();
    else if (! courbable)
        return;
    else if (armee)
    {
        if (const int c = ctx.proc.relier (param, ctx.courbe); c >= 0)
            ctx.courbe = c;
        ctx.changer();
    }
    else if (courbe >= 0 && pastille().expanded (5).contains (e.getEventRelativeTo (this).position))
        ctx.detail (param, *this);
}

void Pot::itemDropped (const SourceDetails& d)
{
    vise = false;
    if (const int c = ctx.proc.relier (param, (int) d.description); c >= 0)
        ctx.courbe = c;
    ctx.changer();
}

void Pot::menu()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<Pot> moi (this);
    const auto& x = ctx.vue.mouv;
    const auto relier = [moi] (int c) {
        if (moi == nullptr)
            return;
        if (const int k = moi->ctx.proc.relier (moi->param, c); k >= 0)
            moi->ctx.courbe = k;
        moi->ctx.changer();
    };
    if (ligne)
    {
        m.addItem (u ("Écrire la valeur..."), [moi] {
            if (moi != nullptr)
                demanderNom (*moi, moi->nom, moi->slider.getTextFromValue (moi->slider.getValue()), [moi] (const juce::String& t) {
                    if (moi == nullptr || ! t.containsAnyOf ("0123456789"))
                        return;
                    juce::Slider::ScopedDragNotification geste (moi->slider); // annulable, et un vrai geste pour l'hote
                    moi->slider.setValue (moi->slider.getValueFromText (t), juce::sendNotificationSync);
                });
        });
        courbable ? m.addSeparator() : void();
    }
    if (! courbable)
    {
        if (ligne)
        {
            m.setLookAndFeel (&getLookAndFeel());
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (slider));
        }
        return;
    }
    if (courbe >= 0)
    {
        m.addItem (u ("Régler la courbe ") + juce::String (courbe + 1), [moi] { if (moi != nullptr) moi->ctx.detail (moi->param, *moi); });
        m.addItem (u ("Retirer la courbe"), [moi] { if (moi != nullptr) moi->ctx.proc.delier (moi->param); });
        m.addSeparator();
    }
    m.addItem ("Nouvelle courbe", x.libre() >= 0, false, [relier] { relier (-1); });
    for (int i = 0; i < nbCourbes; ++i)
        if (x.c[(size_t) i].on && i != courbe)
        {
            juce::String n ("Courbe " + juce::String (i + 1));
            for (const auto& q : x.liens)
                if (q.courbe == i)
                {
                    n << " (" << nomReglage (q.param) << ")";
                    break;
                }
            m.addColouredItem (i + 100, n, couleurCourbe (i));
        }
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (slider), [relier] (int q) { if (q >= 100) relier (q - 100); });
}

//======================================================================================================================
JaugeCpu::JaugeCpu() { setTooltip (u ("La part d'un cœur du processeur que le plugin prend en ce moment. Vers 70 %, le son risque de craquer.")); }
void JaugeCpu::montrer (int p)
{
    if (std::exchange (cpu, p) != p)
        repaint();
}
void JaugeCpu::paint (juce::Graphics& g)
{
    auto z = getLocalBounds();
    g.setColour (cpu >= 70 ? ui::colours::accent : ui::colours::text);
    g.setFont (ui::body (12.0f));
    g.drawText (juce::String (cpu) + " %", z.removeFromRight (42), juce::Justification::centredRight, false);
    g.setColour (ui::colours::dim);
    g.setFont (ui::caps (9.0f));
    g.drawText ("CPU", z, juce::Justification::centredRight, false);
}

//======================================================================================================================
GrilleChoix::GrilleChoix (PluginProcessor& p, int i, std::initializer_list<int> parLigne, const juce::StringArray& noms, const juce::StringArray& bulles)
    : lignes (parLigne), lien (p.parametre (i), [this] (float v) {
          for (int k = 0; k < boutons.size(); ++k)
              boutons[k]->setToggleState (k == juce::roundToInt (v), juce::dontSendNotification);
      })
{
    const auto& d = table()[(size_t) i];
    for (int k = 0; k < d.choix.size(); ++k)
    {
        auto* b = boutons.add (new juce::TextButton (noms.isEmpty() ? d.choix[k] : noms[k]));
        b->setTooltip (bulles.isEmpty() ? d.bulle : bulles[k]);
        b->setWantsKeyboardFocus (false);
        b->onClick = [this, &p, i, k] { p.retenirGeste (i); lien.setValueAsCompleteGesture ((float) k); };
        addAndMakeVisible (b);
    }
    lien.sendInitialUpdate();
}
void GrilleChoix::resized()
{
    const int n = (int) lignes.size(), h = (getHeight() - 4 * (n - 1)) / n;
    int k = 0;
    for (int i = 0; i < n; ++i)
    {
        juce::Array<juce::TextButton*> r;
        for (int q = 0; q < lignes[(size_t) i] && k < boutons.size(); ++q)
            r.add (boutons[k++]);
        ui::placerBoutons (r, { 0, i * (h + 4), getWidth(), h });
    }
}

DeuxSons::DeuxSons (PluginProcessor& p, int i)
    : lien (p.parametre (i), [this] (float v) {
          voulu = juce::roundToInt (v);
          for (int k = 0; k < 2; ++k)
              b[(size_t) k].setToggleState (voulu == 2 || voulu == k, juce::dontSendNotification);
      })
{
    for (int k = 0; k < 2; ++k)
    {
        auto& x = b[(size_t) k];
        x.setButtonText ("Son " + juce::String (k + 1));
        x.setTooltip (u ("L'effet passe sur ce son, ou pas. Il en reste toujours un : pour aucun, éteins l'effet."));
        x.setWantsKeyboardFocus (false);
        x.onClick = [this, &p, i, k] {
            const int neuf = voulu == 2 ? 1 - k : voulu == k ? voulu : 2;
            if (neuf == voulu)
                return;
            p.retenirGeste (i);
            lien.setValueAsCompleteGesture ((float) neuf);
        };
        addAndMakeVisible (x);
    }
    lien.sendInitialUpdate();
}
void DeuxSons::resized()
{
    const int w = (getWidth() - 4) / 2;
    b[0].setBounds (0, 0, w, getHeight());
    b[1].setBounds (w + 4, 0, getWidth() - w - 4, getHeight());
}

Choix::Choix (PluginProcessor& p, int i, const char* n)
    : nom (u (n)), lien ([&] () -> juce::AudioProcessorValueTreeState& { boite.addItemList (table()[(size_t) i].choix, 1); return p.apvts; }(), table()[(size_t) i].id, boite)
{
    boite.avant = [&p, i] { p.retenirGeste (i); };
    boite.setTooltip (table()[(size_t) i].bulle);
    addAndMakeVisible (boite);
}
void Choix::paint (juce::Graphics& g)
{
    g.setColour (ui::colours::dim);
    g.setFont (ui::policeLibelle (8.5f));
    g.drawText (ui::libelle (nom), getLocalBounds().removeFromTop (12), juce::Justification::centredLeft, true);
}

void Interrupteur::paintButton (juce::Graphics& g, bool survol, bool)
{
    const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (28, 14);
    const bool on = getToggleState();
    g.setColour (on ? couleur.withAlpha (0.35f) : ui::colours::background);
    g.fillRoundedRectangle (r, 7);
    g.setColour (on ? couleur : survol ? ui::colours::dim : ui::colours::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.5f, 1.2f);
    g.setColour (on ? couleur : ui::colours::dim);
    g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre ({ on ? r.getRight() - 7 : r.getX() + 7, r.getCentreY() }));
}

Tenu::Tenu (PluginProcessor& p, int i, const juce::String& n, const juce::String& d) : juce::TextButton (n), proc (p), param (i), dessous (d)
{
    setTooltip (table()[(size_t) i].bulle + u (" Clic droit : il reste enfoncé, puis un clic le relâche."));
    setWantsKeyboardFocus (false);
}
Tenu::~Tenu()
{
    if (tenu)
        proc.poser (param, 0);
}
void Tenu::mouseDown (const juce::MouseEvent& e)
{
    const bool colle = proc.valeur (param) > 0.5f;
    tenu = ! e.mods.isPopupMenu() && ! colle;
    proc.poser (param, colle ? 0.0f : 1.0f);
    suivre();
}
void Tenu::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (tenu, false))
        proc.poser (param, 0);
    suivre();
}
void Tenu::suivre()
{
    if (const bool on = proc.valeur (param) > 0.5f; on != getToggleState())
        setToggleState (on, juce::dontSendNotification);
}
void Tenu::paintButton (juce::Graphics& g, bool survol, bool)
{
    const bool on = getToggleState();
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (on ? ui::colours::fill : ui::colours::fill.withAlpha (survol ? 0.2f : 0.1f));
    g.fillRoundedRectangle (r, ui::metrics::corner);
    g.setColour (ui::colours::fill.withAlpha (0.7f));
    g.drawRoundedRectangle (r, ui::metrics::corner, 1);
    auto z = getLocalBounds().reduced (8, 7);
    g.setColour (on ? ui::colours::surAccent : ui::colours::text);
    g.setFont (ui::policeLibelle (10.0f));
    g.drawText (ui::libelle (getButtonText()), z.removeFromTop (z.getHeight() / 2), juce::Justification::centred);
    g.setColour (on ? ui::colours::surAccent : ui::colours::dim);
    g.setFont (ui::body (11.5f));
    g.drawText (dessous, z, juce::Justification::centred);
}

Cadenas::Cadenas() : juce::Button ("cadenas")
{
    setClickingTogglesState (true);
    setWantsKeyboardFocus (false);
    setTooltip (u ("Fermé : les dés n'y touchent pas."));
}
void Cadenas::paintButton (juce::Graphics& g, bool survol, bool)
{
    const bool on = getToggleState();
    const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (10, 13);
    g.setColour (on ? ui::colours::accent : survol ? ui::colours::text : ui::colours::dim);
    const auto corps = r.withTrimmedTop (6);
    on ? g.fillRoundedRectangle (corps, 1.5f) : g.drawRoundedRectangle (corps.reduced (0.5f), 1.5f, 1.2f);
    juce::Path anse;
    anse.startNewSubPath (r.getX() + 2, r.getY() + 6);
    anse.lineTo (r.getX() + 2, r.getY() + 4);
    anse.quadraticTo (r.getX() + 2, r.getY() + 1, r.getCentreX(), r.getY() + 1);
    anse.quadraticTo (r.getRight() - 2, r.getY() + 1, r.getRight() - 2, r.getY() + 4);
    if (on)
        anse.lineTo (r.getRight() - 2, r.getY() + 6);
    g.strokePath (anse, juce::PathStrokeType (1.2f));
}

//======================================================================================================================
void dessinerMini (juce::Graphics& g, juce::Rectangle<float> r, const Voie& v, int pas, float alpha, bool gris)
{
    if (v.len < 1 || v.notes.n == 0 || pas < 1)
        return;
    int lo = 127, hi = 0;
    for (const auto& n : v.notes)
    {
        lo = juce::jmin (lo, n.bas());
        hi = juce::jmax (hi, n.haut());
    }
    const float w = r.getWidth() / (float) pas, e = juce::jlimit (2.0f, 5.0f, r.getHeight() / 9), course = r.getHeight() - e - 4;
    for (int o = 0; o < pas; o += v.len)
        for (const auto& n : v.notes)
            for (int q = 0; q < n.nbm; ++q)
            {
                const float x = r.getX() + (float) (o + n.p) * w;
                if (x >= r.getRight())
                    continue;
                const float y = r.getBottom() - 2 - e - course * (hi > lo ? (float) (n.m[(size_t) q] - lo) / (float) (hi - lo) : 0.5f);
                g.setColour ((gris ? ui::colours::dim : n.n ? ui::colours::accent : ui::colours::variation).withAlpha (alpha * (n.a ? 1.0f : 0.75f)));
                g.fillRoundedRectangle (x + 0.5f, y, juce::jmin (juce::jmax (1.5f, (float) n.l * w - 1), r.getRight() - x), e, 1);
            }
}

void demanderNom (juce::Component& parent, const juce::String& titre, const juce::String& depart, std::function<void (const juce::String&)> f)
{
    auto* w = new juce::AlertWindow (titre, {}, juce::MessageBoxIconType::NoIcon, &parent);
    w->setLookAndFeel (&parent.getLookAndFeel());
    w->addTextEditor ("nom", depart);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<juce::AlertWindow> garde (w);
    juce::Component::SafePointer<juce::Component> pere (&parent); // la fenetre du plugin a pu se fermer entre-temps
    w->enterModalState (true, juce::ModalCallbackFunction::create ([garde, pere, f = std::move (f)] (int ok) {
                            if (garde == nullptr)
                                return;
                            const auto n = garde->getTextEditorContents ("nom").trim();
                            garde->setLookAndFeel (nullptr);
                            if (ok == 1 && pere != nullptr && n.isNotEmpty())
                                f (n.substring (0, 40));
                        }),
                        true);
}

void montrerPresets (juce::Component& cible, juce::Component& parent, const MenuPresets& q, const juce::String& actuel)
{
    namespace bib = droz::biblio;
    const auto d = std::make_shared<MenuPresets> (q);
    juce::PopupMenu m;
    // D'usine, par genre s'il y en a
    juce::StringArray genres;
    for (const auto& g : q.genres)
        genres.addIfNotAlreadyThere (g);
    const auto remplir = [&] (juce::PopupMenu& s, const juce::String& genre) {
        for (int i = 0; i < q.usine.size(); ++i)
            if (genre.isEmpty() || q.genres[i] == genre)
                s.addItem (q.usine[i], true, q.usine[i] == actuel, [d, i] { d->choisirUsine (i); });
    };
    if (genres.isEmpty())
        remplir (m, {});
    for (const auto& g : genres)
    {
        juce::PopupMenu s;
        remplir (s, g);
        m.addSubMenu (g, s);
    }
    m.addSeparator();
    bib::Filtre f;
    f.format = q.format.toStdString();
    f.inclureATrier = true;
    const auto miens = bib::chercher (f);
    juce::PopupMenu a, sup;
    for (const auto& p : miens)
    {
        const auto n = juce::String::fromUTF8 (p.nom.c_str());
        a.addItem (n, true, n == actuel, [d, p, n] { bib::noterRecent (p.id); d->lire (juce::String::fromUTF8 (p.contenu.c_str()), n); });
        sup.addItem (n, [id = p.id] { bib::supprimer (id); });
    }
    m.addSubMenu (q.titre, a, ! miens.empty());
    juce::Component::SafePointer<juce::Component> pere (&parent);
    m.addItem (u ("Enregistrer..."), [d, pere, actuel] {
        if (pere == nullptr)
            return;
        demanderNom (*pere, u ("Nom du preset"), actuel, [d] (const juce::String& n) {
            bib::Preset p;
            p.type = d->type;
            p.sousCat = d->sousCat;
            p.nom = n.toStdString();
            p.plugin = "riff";
            p.format = d->format.toStdString();
            p.version = JucePlugin_VersionString;
            p.contenu = d->ecrire().toStdString();
            if (! bib::enregistrer (p))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Droz Riff", u ("Le preset n'a pas pu être écrit dans Documents/Droz/Bibliotheque."));
        });
    });
    m.addSubMenu ("Supprimer", sup, ! miens.empty());
    m.setLookAndFeel (&parent.getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (cible));
}
