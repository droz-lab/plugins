#include "EcranSnare.h"

namespace ddm::ui
{
EcranSnare::EcranSnare (Contexte& contexte) : c (contexte)
{
    retour.setTooltip (fr ("Revenir à la Drum Machine (Échap). Le son reste sur la piste."));
    retour.onClick = [this] { fermer(); };
    addAndMakeVisible (retour);
    setWantsKeyboardFocus (true);
    setVisible (false);
}

void EcranSnare::ouvrir (int laPiste)
{
    fermer();
    const auto m = c.p.modele();
    if (laPiste < 0 || laPiste >= nbPistes || m.r.pistes[(size_t) laPiste].active == 0)
        return;
    piste = laPiste;
    s = yoy::Snare::creer();
    s->onEcouter = [this] {
        if (s->version() != posee)
            poser(); // on entend ce qu'on vient de regler
        c.p.ecouter (piste);
    };
    s->onEssayer = [this] (std::shared_ptr<const juce::AudioBuffer<float>> a, double f) { c.p.essayer (std::move (a), f); };
    etat = m.extra[(size_t) piste].yoy;
    const bool connue = etat.isNotEmpty() && s->poser (etat);
    if (! connue)
        s->presetUsine (0);
    ecran = s->ecran();
    addAndMakeVisible (*ecran);
    ecran->sendLookAndFeelChange(); // ses zones de texte prennent nos couleurs
    vue = posee = s->version();
    nom = connue ? s->nom() : juce::String();
    revision = c.p.revision.load();
    if (! connue)
        poser();
    resized();
    setVisible (true);
    toFront (false);
    if (isShowing())
        ecran->grabKeyboardFocus();
}

void EcranSnare::fermer()
{
    if (s == nullptr)
        return;
    if (s->version() != posee && c.p.modele().extra[(size_t) piste].yoy == etat)
        poser();
    c.p.ecrireSnareYoy (piste);
    c.p.essayer (nullptr, 0.0);
    setVisible (false);
    ecran = nullptr;
    s = nullptr;
    piste = -1;
}

void EcranSnare::poser()
{
    posee = vue = s->version();
    if (! c.p.poserSnareYoy (piste, *s, nom))
        return; // tout est coupe : la piste garde le dernier son entendu
    nom = s->nom();
    etat = c.p.modele().extra[(size_t) piste].yoy;
    revision = c.p.revision.load();
}

/** La piste a change ailleurs (annuler, memoire, tablette) : l'ecran la suit, il ne l'ecrase pas. Faux : il s'est ferme. */
bool EcranSnare::suivre()
{
    const auto r = c.p.revision.load();
    if (r == revision)
        return true;
    revision = r;
    const auto ici = c.p.modele().extra[(size_t) piste].yoy;
    if (ici == etat)
        return true;
    posee = s->version();
    if (ici.isEmpty() || ! s->poser (ici))
    {
        fermer();
        return false;
    }
    etat = ici;
    nom = s->nom();
    vue = posee = s->version();
    return true;
}

void EcranSnare::tic()
{
    if (s == nullptr || ! suivre())
        return;
    const auto t = juce::Time::getMillisecondCounter();
    if (s->version() != vue)
    {
        vue = s->version();
        change = t;
    }
    if (vue != posee && t - change > 150)
        poser();
}

void EcranSnare::paint (juce::Graphics& g)
{
    g.fillAll (couleurs::background);
    g.setColour (couleurs::text);
    g.setFont (droz::ui::caps (11.0f));
    g.drawText ("DROZ SNARE", 12, 0, 120, 30, juce::Justification::centredLeft);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (12.0f));
    if (piste >= 0)
        g.drawText (fr ("Piste ") + juce::String (piste + 1) + fr (" · par YoY · le coup rendu joue sur la piste, à son volume dans le kit"), 130, 0, 700, 30, juce::Justification::centredLeft);
}

void EcranSnare::resized()
{
    retour.setBounds (getWidth() - 102, 2, 90, 26);
    if (ecran != nullptr)
        ecran->setBounds (getLocalBounds().withTrimmedTop (30));
}

bool EcranSnare::keyPressed (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey)
        return false;
    fermer();
    return true;
}
} // namespace ddm::ui
