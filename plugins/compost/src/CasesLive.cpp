// Les cases du device Max (« Configurer » dans Live) : voir CasesLive.h.
#include "CasesLive.h"

#include <algorithm>

namespace compost_plugin
{
namespace
{
// Les reglages que le device tient deja (ses menus Mode et Role, ses potards Macro) : une case les doublerait.
bool tenuParLeDevice (const juce::String& id)
{
    for (const auto* x : { "mode", "role", "partie", "batterie", "nappe", "contrechant", "fx" })
        if (id == x)
            return true;
    return id.startsWith ("macro_");
}

// Nom court et sans le separateur : le texte d'un reglage VST3 tient en 127 caracteres.
juce::String propre (const juce::String& t, int longueur)
{
    return t.replaceCharacter ('|', '/').trim().substring (0, longueur);
}

struct Gamme
{
    const char* mode;
    const char* live;
};
// Noms du menu des gammes de Live 12. Une gamme que Live n'a pas n'est pas dans la liste (Live garde la sienne), sauf
// "fx-mineur-plus" (le mineur naturel avec les deux septiemes) : Minor, la plus proche.
constexpr Gamme gammes[] = {
    { "ionien", "Major" }, { "eolien", "Minor" }, { "dorien", "Dorian" }, { "mixolydien", "Mixolydian" },
    { "lydien", "Lydian" }, { "phrygien", "Phrygian" }, { "locrien", "Locrian" }, { "fx-mineur-plus", "Minor" },
    { "mineur-harmonique", "Harmonic Minor" }, { "mineur-melodique", "Melodic Minor" }, { "dorien-diese-4", "Dorian #4" },
    { "phrygien-dominant", "Phrygian Dominant" }, { "lydien-augmente", "Lydian Augmented" }, { "lydien-dominant", "Lydian Dominant" },
    { "altere", "Super Locrian" }, { "pentatonique-majeure", "Major Pentatonic" }, { "pentatonique-mineure", "Minor Pentatonic" },
};
constexpr int nbGammes = static_cast<int> (std::size (gammes));
} // namespace

CasesLive::CasesLive (juce::AudioProcessor& p) : processor (p)
{
    nbReglages = processor.getParameters().size();
    for (auto& r : rangs)
        r = -1;
    touches.reserve (static_cast<size_t> (nbReglages));
    for (auto* x : processor.getParameters())
        x->addListener (this);

    auto conf = std::make_unique<ReglageService> ("live_configurer", "Live : configurer");
    conf->ecrire = [this] (float v)
    {
        if (v > 0.0f)
            marche = v > 0.5f;
    };
    conf->texte = [this] { return juce::String (marche.load() ? 1 : 0) + "|" + juce::String (revision.load()); };
    processor.addParameter (conf.release());
    for (int k = 0; k < nb; ++k)
    {
        auto c = std::make_unique<ReglageService> ("live_case_" + juce::String (k + 1), "Live : case " + juce::String (k + 1));
        c->ecrire = [this, k] (float v)
        {
            if (v > 0.5f)
                vider (k);
        };
        c->texte = [this, k] { return texteCase (k); };
        processor.addParameter (c.release());
    }
    auto pr = std::make_unique<ReglageService> ("live_preset", "Live : preset");
    pr->texte = [this]
    {
        const auto v = pose.load();
        const int g = static_cast<int> ((v >> 16) & 0xff) - 1;
        return juce::String (static_cast<int> (v >> 40)) + "|" + juce::String (static_cast<int> ((v >> 24) & 0xffff)) + "|"
               + juce::String (static_cast<int> (v & 0xff)) + "|" + (juce::isPositiveAndBelow (g, nbGammes) ? juce::String (gammes[g].live) : juce::String());
    };
    processor.addParameter (pr.release());
}

CasesLive::~CasesLive()
{
    const auto& parametres = processor.getParameters();
    for (int i = 0; i < nbReglages; ++i)
        parametres[i]->removeListener (this);
    // Les reglages de service restent au processeur un instant de plus : ils ne parlent plus a cet objet.
    for (int i = nbReglages; i < parametres.size(); ++i)
        if (auto* s = dynamic_cast<ReglageService*> (parametres[i]))
        {
            s->ecrire = nullptr;
            s->texte = nullptr;
        }
}

int CasesLive::rangDe (const juce::String& id) const
{
    const auto& parametres = processor.getParameters();
    for (int i = 0; i < nbReglages; ++i)
        if (auto* r = dynamic_cast<juce::AudioProcessorParameterWithID*> (parametres[i]); r != nullptr && r->getParameterID() == id)
            return i;
    return -1;
}

bool CasesLive::proposable (int i) const
{
    if (! juce::isPositiveAndBelow (i, nbReglages))
        return false;
    const auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (processor.getParameters()[i]);
    return p != nullptr && p->isAutomatable() && ! tenuParLeDevice (p->getParameterID());
}

juce::String CasesLive::idDe (int k) const
{
    const int i = rang (k);
    const auto* p = i >= 0 ? dynamic_cast<juce::AudioProcessorParameterWithID*> (processor.getParameters()[i]) : nullptr;
    return p != nullptr ? p->getParameterID() : juce::String();
}

juce::String CasesLive::nomDe (int k) const
{
    const int i = rang (k);
    return i >= 0 ? processor.getParameters()[i]->getName (64) : juce::String();
}

int CasesLive::ajouter (const juce::String& id)
{
    const int i = rangDe (id);
    if (! proposable (i))
        return -1;
    int libre = -1;
    for (int k = 0; k < nb; ++k)
    {
        const int r = rang (k);
        if (r == i)
            return k;
        if (r < 0 && libre < 0)
            libre = k;
    }
    if (libre >= 0)
    {
        rangs[static_cast<size_t> (libre)] = i;
        revision.fetch_add (1);
    }
    return libre;
}

void CasesLive::vider (int k) noexcept
{
    if (juce::isPositiveAndBelow (k, nb) && rangs[static_cast<size_t> (k)].exchange (-1) >= 0)
        revision.fetch_add (1);
}

bool CasesLive::pleine() const noexcept
{
    return std::all_of (rangs.begin(), rangs.end(), [] (const std::atomic<int>& r) { return r.load() >= 0; });
}

juce::String CasesLive::texteCase (int k) const
{
    const int i = rang (k);
    if (i < 0)
        return "0";
    const auto* p = processor.getParameters()[i];
    const float v = p->getValue();
    return juce::String (i + 1) + "|" + juce::String (v, 4) + "|" + propre (p->getName (64), 40) + "|" + propre (p->getText (v, 64), 40);
}

void CasesLive::parameterGestureChanged (int index, bool debut)
{
    // Un geste de la personne dans la fenetre (fil de message), pas une ecriture du plugin ni l'automation de l'hote.
    if (! debut || ! marche.load() || ! juce::MessageManager::existsAndIsCurrentThread() || pauses > 0 || (ecritureDuPlugin && ecritureDuPlugin()))
        return;
    if (proposable (index) && std::find (touches.begin(), touches.end(), index) == touches.end())
        touches.push_back (index);
}

void CasesLive::suivre()
{
    const bool m = marche.load();
    if (m != marcheVue)
    {
        marcheVue = m;
        derniereCase = -1;
    }
    if (touches.empty())
        return;
    // Un de ou une partie ecrivent beaucoup de reglages d'un coup, en gestes eux aussi : rien n'est pris.
    if (static_cast<int> (touches.size()) <= rafale)
        for (const int i : touches)
            if (const auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (processor.getParameters()[i]))
                if (const int k = ajouter (p->getParameterID()); k >= 0)
                    derniereCase = k;
    touches.clear();
}

void CasesLive::presetPose (int tempo, int tonique, const juce::String& gamme)
{
    std::uint64_t g = 0;
    for (int k = 0; k < nbGammes && g == 0; ++k)
        if (gamme.isNotEmpty() && gamme == gammes[k].live)
            g = static_cast<std::uint64_t> (k + 1);
    const auto compteur = ((pose.load() >> 40) + 1) & 0xffffu;
    pose = (compteur << 40) | (static_cast<std::uint64_t> (juce::jlimit (0, 999, tempo)) << 24) | (g << 16)
           | static_cast<std::uint64_t> (juce::jlimit (0, 11, tonique));
}

juce::String CasesLive::gammeDeLive (const juce::String& mode)
{
    for (const auto& g : gammes)
        if (mode == g.mode)
            return g.live;
    return {};
}

juce::ValueTree CasesLive::ecrire() const
{
    juce::ValueTree arbre ("CASES_LIVE");
    for (int k = 0; k < nb; ++k)
        if (const auto id = idDe (k); id.isNotEmpty())
        {
            juce::ValueTree c ("CASE");
            c.setProperty ("n", k + 1, nullptr);
            c.setProperty ("id", id, nullptr);
            arbre.appendChild (c, nullptr);
        }
    return arbre;
}

void CasesLive::lire (const juce::ValueTree& arbre)
{
    std::array<int, nb> lus;
    lus.fill (-1);
    for (int j = 0; j < arbre.getNumChildren(); ++j)
    {
        const auto c = arbre.getChild (j);
        const int k = static_cast<int> (c.getProperty ("n", 0)) - 1;
        const int i = rangDe (c.getProperty ("id", {}).toString());
        if (c.hasType ("CASE") && juce::isPositiveAndBelow (k, nb) && proposable (i) && std::find (lus.begin(), lus.end(), i) == lus.end())
            lus[static_cast<size_t> (k)] = i;
    }
    for (int k = 0; k < nb; ++k)
        rangs[static_cast<size_t> (k)] = lus[static_cast<size_t> (k)];
    marche = false;
    revision.fetch_add (1);
}
} // namespace compost_plugin
