#include "vue/PageFx.h"

namespace snare::vue
{
using namespace droz::ui;

//==============================================================================
void PageFx::Poignee::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (12.0f, 10.0f);
    g.setColour (isMouseOverOrDragging() ? colours::text : colours::dim);
    for (int i = 0; i < 3; ++i)
        g.fillRect (r.getX(), r.getY() + 4.0f * static_cast<float> (i), r.getWidth(), 1.5f);
}

void PageFx::Poignee::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse)
        glisse (e.getEventRelativeTo (getParentComponent()).getPosition());
}

void PageFx::Poignee::mouseUp (const juce::MouseEvent& e)
{
    if (lache && e.mouseWasDraggedSinceMouseDown())
        lache (e.getEventRelativeTo (getParentComponent()).getPosition());
}

//==============================================================================
PageFx::PageFx (Contexte& c)
    : ctx (c), mesures (c.m.hote().mesuresFx() != nullptr ? *c.m.hote().mesuresFx() : mesuresLocales)
{
    auto& s = ctx.m.apvts;
    auto& h = ctx.m.hote();
    {
        auto& m = module (fx::Module::transient, "Transient", ids::tsOn, 220, std::make_unique<EcranTransient> (s));
        potard (m, ids::tsAttaque, "Attaque", "Renforce (+) ou adoucit (-) l'attaque du coup.", " %");
        potard (m, ids::tsMaintien, "Maintien", "Allonge (+) ou raccourcit (-) le corps du coup.", " %");
    }
    {
        auto& m = module (fx::Module::eq, "EQ", ids::eqOn, 380,
                          std::make_unique<EcranEq> (s, mesures, [&h] { return h.frequence(); }));
        potard (m, ids::eqB1Q, "Q 1", "Largeur de la cloche 1 (aussi : molette sur son point).");
        potard (m, ids::eqB2Q, "Q 2", "Largeur de la cloche 2 (aussi : molette sur son point).");
    }
    {
        auto& m = module (fx::Module::comp, "Comp", ids::compOn, 300, std::make_unique<EcranComp> (s, mesures));
        potard (m, ids::compAttaque, "Attaque", "Temps d'attaque : lent = le claquant passe avant que ça compresse.", " ms");
        potard (m, ids::compRelache, "Relâche", "Temps de relâchement.", " ms");
        potard (m, ids::compGenou, "Knee", "Douceur du coude : 0 = net, 24 dB = très progressif.", " dB");
        potard (m, ids::compGain, "Gain", "Gain de compensation.", " dB");
    }
    {
        auto& m = module (fx::Module::ott, "OTT", ids::ottOn, 360, std::make_unique<EcranOtt> (s, mesures));
        potard (m, ids::ottMix, "Dose", "Dosage de la compression multibande (en parallèle, en phase). 0 = rien.", " %");
        potard (m, ids::ottProfondeur, "Style", "0 = multibande classique, doux. 100 % = façon OTT : tout est écrasé et les détails remontent.", " %");
        potard (m, ids::ottTemps, "Temps", "Vitesse : à gauche très rapide, à droite lent.", " %");
        potard (m, ids::ottEntree, "In", "Gain d'entrée : pousse le compresseur.", " dB");
        potard (m, ids::ottSortie, "Out", "Gain de sortie.", " dB");
    }
    {
        auto& m = module (fx::Module::sat, "Saturation", ids::satOn, 250, std::make_unique<EcranSat> (s, mesures));
        potard (m, ids::satDrive, "Drive", "Quantité de saturation (0 dB = transparent).", " dB");
        potard (m, ids::satMix, "Mix", "Dosage de la saturation.", " %");
    }
    {
        auto& m = module (fx::Module::reverb, "Reverb", ids::revOn, 330, std::make_unique<EcranReverb> (s));
        potard (m, ids::revMix, "Mix", "Dosage de la reverb (celle de CCB Rack). 0 = rien.", " %");
        potard (m, ids::revPredelai, "Prédélai", "Temps avant que la reverb démarre : garde l'attaque nette.", " ms");
        potard (m, ids::revLargeur, "Largeur", "Largeur stéréo de la reverb : 0 = mono, 100 % = normale, 150 % = élargie.", " %");
        potard (m, ids::revAmorti, "Amorti", "Amortissement des aigus de la queue : bas = sombre, haut = brillant.");
        // EQ de la queue : meme ecran que le module EQ, sans spectre ; il ne touche pas le son sec
        m.ecran2 = std::make_unique<EcranEq> (s, mesures, [&h] { return h.frequence(); }, EcranEq::idsReverb, false);
        addChildComponent (*m.ecran2);
        m.bascule = std::make_unique<juce::TextButton> ("EQ");
        m.bascule->setTooltip (fr ("EQ de la reverb : affiche son écran à la place de celui de la reverb (et inversement). "
                                   "Orange : l'EQ agit sur la queue."));
        m.bascule->onClick = [this, &m] { montrerVue2 (m, ! m.vue2); };
        addAndMakeVisible (*m.bascule);
        m.marche2 = std::make_unique<Inter> ("On", fr ("Allume ou éteint l'EQ de la reverb (éteint : la queue n'est pas égalisée)."));
        m.marche2->relier (s, ids::revEqOn);
        addChildComponent (m.marche2->bouton);
    }
    {
        auto& m = module (fx::Module::haas, "Haas", ids::haasOn, 190, std::make_unique<EcranHaas> (s));
        potard (m, ids::haasRetard, "Retard", "Retarde la gauche (-) ou la droite (+) de quelques millisecondes : la stéréo s'ouvre.", " ms");
    }
    {
        auto& m = module (fx::Module::clipper, "Clipper", ids::clipOn, 300, std::make_unique<EcranClip> (s, mesures));
        potard (m, ids::clipEntree, "Entrée", "Niveau qui entre dans le clipper : le pousser fait rogner plus.", " dB");
        potard (m, ids::clipSeuil, "Seuil", "Niveau où le clipper rogne (aussi : la ligne de l'écran).", " dB");
        potard (m, ids::clipGenou, "Knee", "0 % : écrêtage net. 100 % : arrondi très doux.", " %");
    }
    {
        auto& m = module (fx::Module::tilt, "Tilt", ids::tiltOn, 170, std::make_unique<EcranTilt> (s));
        potard (m, ids::tiltPente, "Tilt", "Bascule du spectre autour de 800 Hz : + = plus brillant, - = plus sombre.", " dB");
    }
    {
        auto& m = module (static_cast<fx::Module> (fx::nbModules), "Limiteur", ids::limOn, 200, std::make_unique<EcranLimiteur> (s, mesures));
        potard (m, ids::limPlafond, "Plafond", "Plafond du limiteur : rien ne le dépasse. Éteint : il reste une sécurité à 0 dBFS.", " dB");
        m.poignee.setVisible (false); // le limiteur reste en bout de chaine
    }
    fader = std::make_unique<FaderSortie> (s, mesures);
    addAndMakeVisible (*fader);
    pitchMaster.relier (s, ids::pitchMaster);
    addAndMakeVisible (pitchMaster.knob);
    pitchMaster.knob.sendLookAndFeelChange();
    entree.relier (s, ids::entree);
    addAndMakeVisible (entree.knob);
    entree.knob.sendLookAndFeelChange();
    reset.setTooltip (fr ("Reset : toute la chaîne FX revient à son état de départ (neutre), ordre des modules compris."));
    reset.onClick = [this] {
        const juce::ScopedValueSetter<bool> sv (enReset, true);
        ctx.m.toucher();
        for (auto* p : ctx.m.apvts.processor.getParameters())
            if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (p); q != nullptr && q->getParameterID().startsWith ("fx_"))
                q->setValueNotifyingHost (q->getDefaultValue());
        ctx.m.setOrdreFx (fx::ordreDefaut);
        ctx.m.valider();
    };
    addAndMakeVisible (reset);
    for (auto* p : ctx.m.apvts.processor.getParameters())
        if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (p); q != nullptr && q->getParameterID().startsWith ("fx_"))
            ctx.m.apvts.addParameterListener (q->getParameterID(), this);
}

PageFx::~PageFx()
{
    stopTimer();
    for (auto* p : ctx.m.apvts.processor.getParameters())
        if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (p); q != nullptr && q->getParameterID().startsWith ("fx_"))
            ctx.m.apvts.removeParameterListener (q->getParameterID(), this);
}

void PageFx::parameterChanged (const juce::String& id, float)
{
    // seulement un geste de l'utilisateur dans cette page (pas l'automation, un preset ou Annuler)
    if (enReset || id.endsWith ("_on") || ! juce::MessageManager::existsAndIsCurrentThread() || ! isShowing()
        || ! isMouseOverOrDragging (true))
        return;
    static const std::pair<const char*, const char*> modulesOn[] {
        { "fx_ts_", ids::tsOn }, { "fx_eq_", ids::eqOn }, { "fx_cmp_", ids::compOn }, { "fx_ott_", ids::ottOn },
        { "fx_sat_", ids::satOn }, { "fx_rev_", ids::revOn }, { "fx_reveq_", ids::revEqOn }, { "fx_reveq_", ids::revOn }, { "fx_haas_", ids::haasOn }, { "fx_clp_", ids::clipOn },
        { "fx_tilt", ids::tiltOn }, { "fx_lim_", ids::limOn } };
    for (auto [prefixe, on] : modulesOn)
        if (id.startsWith (prefixe))
            if (auto* p = ctx.m.apvts.getParameter (on); p != nullptr && p->getValue() < 0.5f)
                p->setValueNotifyingHost (1.0f);
}

PageFx::Module& PageFx::module (fx::Module id, const char* nom, const char* idMarche, int largeur, std::unique_ptr<Ecran> ecran)
{
    auto mo = std::make_unique<Module> (fr (nom), fr ("Allume (orange) ou éteint ce module, sans clic. Allumé et neutre "
                                                      "au départ : attrape un point de l'écran pour l'entendre."));
    mo->id = static_cast<int> (id);
    mo->largeur = largeur;
    mo->marche.relier (ctx.m.apvts, idMarche);
    addAndMakeVisible (mo->marche.bouton);
    const int i = mo->id;
    mo->poignee.setTooltip (fr ("Glisser pour changer la place du module dans la chaîne."));
    mo->poignee.setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    mo->poignee.glisse = [this] (juce::Point<int> p) {
        const int c = moduleSous (p);
        if (c != cible)
        {
            cible = c;
            repaint();
        }
    };
    mo->poignee.lache = [this, i] (juce::Point<int> p) {
        cible = -1;
        deplacer (i, moduleSous (p));
        repaint();
    };
    addAndMakeVisible (mo->poignee);
    mo->ecran = std::move (ecran);
    addAndMakeVisible (*mo->ecran);
    modules.push_back (std::move (mo));
    return *modules.back();
}

void PageFx::potard (Module& m, const char* id, const char* nom, const char* aide, const char* suffixe)
{
    m.potards.push_back (std::make_unique<Potard> (fr (nom), fr (aide), fr (suffixe)));
    auto& p = *m.potards.back();
    p.relier (ctx.m.apvts, id);
    addAndMakeVisible (p.knob);
    p.knob.sendLookAndFeelChange();
}

int PageFx::moduleSous (juce::Point<int> p) const
{
    for (const auto& mo : modules)
        if (mo->id < fx::nbModules && mo->zone.contains (p))
            return mo->id;
    return -1;
}

void PageFx::deplacer (int id, int cibleId)
{
    if (cibleId < 0 || cibleId >= fx::nbModules || cibleId == id)
        return;
    // Le module prend la place de la cible ; ceux d'entre les deux glissent d'un cran.
    const auto o = ctx.m.ordreFx();
    std::vector<int> ordre;
    int placeCible = 0;
    for (int i = 0; i < fx::nbModules; ++i)
        if (fx::moduleA (o, i) == cibleId)
            placeCible = i;
    for (int i = 0; i < fx::nbModules; ++i)
        if (fx::moduleA (o, i) != id)
            ordre.push_back (fx::moduleA (o, i));
    ordre.insert (ordre.begin() + placeCible, id);
    fx::Ordre nouvel = 0;
    for (int i = 0; i < fx::nbModules; ++i)
        nouvel |= static_cast<fx::Ordre> (ordre[static_cast<size_t> (i)]) << (4 * i);
    ctx.m.toucher();
    ctx.m.setOrdreFx (nouvel);
}

void PageFx::montrerVue2 (Module& m, bool v)
{
    m.vue2 = v && m.ecran2 != nullptr;
    m.ecran->setVisible (! m.vue2);
    if (m.ecran2 != nullptr)
        m.ecran2->setVisible (m.vue2);
    if (m.marche2 != nullptr)
        m.marche2->bouton.setVisible (m.vue2);
    if (m.bascule != nullptr)
        m.bascule->setButtonText (m.vue2 ? fr ("Reverb") : "EQ");
    placerModules();
    repaint();
}

void PageFx::majEtat()
{
    if (ctx.m.ordreFx() != ordreAffiche)
        resized();
    repaint();
}

void PageFx::visibilityChanged()
{
    if (isShowing())
        startTimerHz (30);
    else
        stopTimer();
}

void PageFx::timerCallback()
{
    if (! isShowing())
        return;
    for (auto& mo : modules)
    {
        (mo->vue2 ? mo->ecran2 : mo->ecran)->rafraichir();
        if (mo->bascule != nullptr)
        {
            // orange : l'EQ de la queue agit (allume et pas a plat)
            const bool agit = ctx.m.apvts.getRawParameterValue (ids::revEqOn)->load() > 0.5f
                              && EcranEq::agit (ctx.m.apvts, EcranEq::idsReverb);
            if (mo->bascule->getToggleState() != agit)
                mo->bascule->setToggleState (agit, juce::dontSendNotification);
        }
    }
    fader->rafraichir();
}

void PageFx::paint (juce::Graphics& g)
{
    for (const auto& mo : modules)
    {
        if (mo->zone.isEmpty())
            continue;
        const auto r = mo->zone.toFloat();
        g.setColour (colours::panel);
        g.fillRoundedRectangle (r, metrics::corner);
        const bool on = mo->marche.bouton.getToggleState();
        g.setColour (on ? colours::accent.withAlpha (0.6f) : colours::line);
        g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
        if (mo->id == cible)
        {
            g.setColour (colours::accent);
            g.drawRoundedRectangle (r.reduced (1.5f), metrics::corner, metrics::stroke);
        }
        // fleche vers le module suivant (meme rangee)
        const bool suivant = std::any_of (modules.begin(), modules.end(), [&mo] (const auto& x) {
            return x->zone.getY() == mo->zone.getY() && x->zone.getX() == mo->zone.getRight() + 12;
        });
        if (suivant)
        {
            const float x = r.getRight() + 1.0f, y = r.getY() + 17.0f;
            juce::Path f;
            f.addArrow ({ x, y, x + 10.0f, y }, 1.2f, 6.0f, 5.0f);
            g.setColour (colours::dim);
            g.fillPath (f);
        }
    }
    for (auto [z, titre] : { std::pair { zoneSortie, "SORTIE" }, std::pair { zoneDepart, "LAYERS" } })
    {
        const auto r = z.toFloat();
        g.setColour (colours::panel);
        g.fillRoundedRectangle (r, metrics::corner);
        g.setColour (colours::line);
        g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
        g.setColour (colours::dim);
        g.setFont (caps (10.0f));
        g.drawText (titre, z.withHeight (28), juce::Justification::centred);
    }
    // le pitch master agit avant la chaine (sur les layers) : une fleche vers le premier module
    {
        juce::Path f;
        const float y = (float) zoneDepart.getCentreY(), x = (float) zoneDepart.getRight() + 1.0f;
        f.addArrow ({ x, y, x + 10.0f, y }, 1.2f, 6.0f, 5.0f);
        g.setColour (colours::dim);
        g.fillPath (f);
    }
}

void PageFx::resized()
{
    placerModules();
}

void PageFx::placerModules()
{
    auto page = getLocalBounds();
    zoneSortie = page.removeFromRight (120);
    page.removeFromRight (12);
    // au tout debut : le pitch master (sur les layers, avant les effets)
    zoneDepart = page.removeFromLeft (100);
    page.removeFromLeft (12);
    pitchMaster.knob.setBounds (zoneDepart.reduced (8).withTrimmedTop (22).removeFromTop (metrics::knobHeight)
                                    .withSizeKeepingCentre (metrics::knobWidth, metrics::knobHeight));
    {
        auto col = zoneSortie.reduced (10).withTrimmedTop (22);
        entree.knob.setBounds (col.removeFromTop (metrics::knobHeight - 16).withSizeKeepingCentre (metrics::knobWidth, metrics::knobHeight - 16));
        reset.setBounds (col.removeFromBottom (metrics::row));
        col.removeFromBottom (8);
        fader->setBounds (col);
    }

    // Ordre du signal : les modules dans l'ordre choisi, puis le limiteur. Deux rangees equilibrees, etirees.
    ordreAffiche = ctx.m.ordreFx();
    const auto o = fx::ordreValide (ordreAffiche) ? ordreAffiche : fx::ordreDefaut;
    std::vector<Module*> suite;
    for (int i = 0; i < fx::nbModules; ++i)
        suite.push_back (modules[static_cast<size_t> (fx::moduleA (o, i))].get());
    suite.push_back (modules.back().get());

    constexpr int fleche = 12;
    int total = 0;
    for (auto* mo : suite)
        total += mo->largeur;
    std::vector<std::vector<Module*>> rangees (1);
    int somme = 0;
    for (auto* mo : suite)
    {
        if (rangees.size() == 1 && ! rangees.back().empty() && somme + mo->largeur / 2 > total / 2)
        {
            rangees.emplace_back();
            somme = 0;
        }
        somme += mo->largeur;
        rangees.back().push_back (mo);
    }
    const int hRangee = (page.getHeight() - fleche) / 2;
    for (size_t r = 0; r < rangees.size(); ++r)
    {
        const auto& rangee = rangees[r];
        int voulu = 0;
        for (auto* mo : rangee)
            voulu += mo->largeur;
        const int libre = page.getWidth() - fleche * static_cast<int> (rangee.size() - 1);
        int x = page.getX();
        const int y = page.getY() + static_cast<int> (r) * (hRangee + fleche);
        for (size_t k = 0; k < rangee.size(); ++k)
        {
            auto& mo = *rangee[k];
            const int l = k + 1 == rangee.size() ? page.getRight() - x : mo.largeur * libre / std::max (1, voulu);
            mo.zone = { x, y, l, hRangee };
            auto in = mo.zone.reduced (8);
            auto tete = in.removeFromTop (metrics::row - 2);
            mo.poignee.setBounds (tete.removeFromRight (20));
            tete.removeFromRight (4);
            mo.marche.bouton.setBounds (tete.removeFromLeft (std::min (tete.getWidth(), 110)));
            if (mo.bascule != nullptr)
            {
                tete.removeFromLeft (4);
                mo.bascule->setBounds (tete.removeFromLeft (std::min (tete.getWidth(), mo.vue2 ? 64 : 40)));
                tete.removeFromLeft (4);
                mo.marche2->bouton.setBounds (tete.removeFromLeft (std::min (tete.getWidth(), 40)));
            }
            in.removeFromTop (6);
            const int np = static_cast<int> (mo.potards.size());
            const int hp = in.getHeight() > 230 ? metrics::knobHeight - 16 : 76;
            auto bas = in.removeFromBottom (hp);
            in.removeFromBottom (4);
            mo.ecran->setBounds (in);
            if (mo.ecran2 != nullptr)
                mo.ecran2->setBounds (in);
            const int lp = std::min (metrics::knobWidth - 10, bas.getWidth() / std::max (1, np));
            auto rang = bas.withSizeKeepingCentre (lp * np, bas.getHeight());
            for (auto& p : mo.potards)
                p->knob.setBounds (rang.removeFromLeft (lp));
            x += l + fleche;
        }
    }
}
} // namespace snare::vue
