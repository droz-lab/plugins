// 0.24 (Zomban) : bibliotheque visuelle a cote des des. Une phrase = les pas A et B de quelques pistes.
#include "PluginProcessor.h"

#include <bit>

namespace
{
void regler (juce::AudioProcessorValueTreeState& apvts, const char* id, float valeur)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
        p->endChangeGesture();
    }
}
} // namespace

uint32_t PluginProcessor::pistesDuRole (int role) const
{
    uint32_t m = 0;
    for (int v = 0; v < nbPistesActives() && v < dds::maxPistes; ++v)
        if (roleEffectif (v) == role)
            m |= 1u << v;
    return m;
}

PluginProcessor::PhraseKit PluginProcessor::phraseActuelle (uint32_t pistes) const
{
    PhraseKit p;
    auto a = std::make_unique<dds::Motif>(), b = std::make_unique<dds::Motif>();
    const auto r = reglages();
    dds::generer (r, *a, *b, &editionsUI);
    p.pas = r.pas;
    for (int v = 0; v < dds::maxPistes && v < nbPistesActives(); ++v)
        if (((pistes >> v) & 1u) != 0)
        {
            p.pistes |= 1u << v;
            p.role[v] = static_cast<uint8_t> (roleEffectif (v));
            for (int s = 0; s < dds::maxPas; ++s)
            {
                p.a[v][s] = a->pistes[v].pas[s];
                p.b[v][s] = b->pistes[v].pas[s];
            }
        }
    return p;
}

PluginProcessor::PhraseKit PluginProcessor::phraseDe (const dds::Instantane& x) const
{
    PhraseKit p;
    auto a = std::make_unique<dds::Motif>(), b = std::make_unique<dds::Motif>();
    auto r = dds::reglagesDe (x.val, x.decalage, &x.ed);
    std::copy (std::begin (kitPerso.son), std::end (kitPerso.son), std::begin (r.son));
    r.regles = reglesActives.load();
    r.leger = integration != nullptr;
    dds::generer (r, *a, *b, &x.ed);
    p.pas = r.pas;
    const auto kit = dds::kitDe (r);
    dds::roles::Role ro[dds::maxPistes] {};
    dds::rolesDuKit (dds::styleDuRang (r.style), kit, r.role, ro);
    for (int v = 0; v < dds::maxPistes && v < nbPistesActives(); ++v)
    {
        p.pistes |= 1u << v;
        p.role[v] = static_cast<uint8_t> (v < dds::nbPistes ? (int) ro[v] : roleEffectif (v));
        for (int s = 0; s < dds::maxPas; ++s)
        {
            p.a[v][s] = a->pistes[v].pas[s];
            p.b[v][s] = b->pistes[v].pas[s];
        }
    }
    return p;
}

droz::reperes::Miniature PluginProcessor::miniature (const PhraseKit& p) const
{
    droz::reperes::Miniature m;
    m.pas = juce::jlimit (1, dds::maxPas, p.pas);
    m.parTemps = dds::pasParTemps (m.pas);
    for (int v = 0; v < dds::maxPistes; ++v)
        if ((p.pistes >> v & 1u) != 0)
        {
            const int g = juce::jlimit (0, droz::kit::maxGroupes - 1, groupeDe (v));
            const int l = g == droz::kit::gKick ? 0 : g == droz::kit::gSnare ? 1 : g == droz::kit::gHats || g == droz::kit::gCymbales ? 2 : 3;
            for (int s = 0; s < m.pas; ++s)
                if (p.a[v][s].on && p.a[v][s].vel > m.force[l][s])
                {
                    m.force[l][s] = static_cast<uint8_t> (p.a[v][s].vel);
                    m.couleur[l][s] = static_cast<uint8_t> (kitPerso.groupes[g].couleur);
                }
        }
    return m;
}

PluginProcessor::PhraseKit PluginProcessor::phraseDroz (int style, uint32_t graine, int intensite) const
{
    PhraseKit p;
    auto a = std::make_unique<dds::Motif>(), b = std::make_unique<dds::Motif>();
    auto r = reglages();
    r.style = juce::jlimit (0, dds::catalogue().nb - 1, style);
    r.graine = juce::jlimit (1u, 9999u, graine);
    r.intensite = juce::jlimit (1, 5, intensite);
    for (auto& g : r.styleGroupe)
        g = -1;
    for (auto& d : r.decalage)
        d = 0;
    for (auto& ro : r.role)
        ro = 0;
    dds::generer (r, *a, *b, nullptr);
    p.pas = r.pas;
    const auto kit = dds::kitDe (r);
    dds::roles::Role ro[dds::maxPistes];
    dds::rolesDuKit (dds::styleDuRang (r.style), kit, r.role, ro);
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        p.pistes |= 1u << v;
        p.role[v] = static_cast<uint8_t> (ro[v]);
        for (int s = 0; s < dds::maxPas; ++s)
        {
            p.a[v][s] = a->pistes[v].pas[s];
            p.b[v][s] = b->pistes[v].pas[s];
        }
    }
    return p;
}

void PluginProcessor::poserPattern (int style, uint32_t graine, int intensite, const PhraseKit& p)
{
    choisirGroove (style, graine, intensite);
    appliquerPhrase (p.pistes, p, false);
}

void PluginProcessor::appliquerPhrase (uint32_t cibles, const PhraseKit& p, bool annulable)
{
    if (p.pistes == 0 || cibles == 0)
        return;
    if (annulable)
    {
        noterIdee();
        pousserAnnulation();
    }
    bool pris[dds::maxPistes] {};
    const int nb = std::min (nbPistesActives(), (int) dds::maxPistes);
    std::vector<std::pair<int, int>> paires; // cible, source
    // 1) meme piste
    for (int v = 0; v < nb; ++v)
        if (((cibles >> v) & 1u) != 0 && ((p.pistes >> v) & 1u) != 0 && ! pris[v])
        {
            paires.push_back ({ v, v });
            pris[v] = true;
        }
    const auto dejaCible = [&] (int v) {
        for (const auto& [c, s] : paires)
            if (c == v)
                return true;
        return false;
    };
    // 2) meme role, 3) dans l'ordre
    for (int passe = 0; passe < 2; ++passe)
        for (int v = 0; v < nb; ++v)
        {
            if (((cibles >> v) & 1u) == 0 || dejaCible (v))
                continue;
            const int ro = roleEffectif (v);
            for (int w = 0; w < dds::maxPistes; ++w)
                if (((p.pistes >> w) & 1u) != 0 && ! pris[w] && (passe == 1 || p.role[w] == ro))
                {
                    paires.push_back ({ v, w });
                    pris[w] = true;
                    break;
                }
        }
    // une phrase d'une seule piste se pose sur chaque cible restante
    if (std::popcount (p.pistes) == 1)
    {
        int w = 0;
        while (((p.pistes >> w) & 1u) == 0)
            ++w;
        for (int v = 0; v < nb; ++v)
            if (((cibles >> v) & 1u) != 0 && ! dejaCible (v))
                paires.push_back ({ v, w });
    }
    for (const auto& [v, w] : paires)
    {
        if (v < dds::nbPistes && editionsUI.verrou[v])
            continue;
        for (int s = 0; s < dds::maxPas; ++s)
        {
            editionsUI.def[0][v][s] = 1;
            editionsUI.pas[0][v][s] = p.a[w][s];
            editionsUI.def[1][v][s] = 1;
            editionsUI.pas[1][v][s] = p.b[w][s];
        }
    }
    publierEditions();
    memoireActive = -1;
}

void PluginProcessor::choisirGroove (int style, uint32_t graine, int intensite)
{
    if (static_cast<int> (pVal[(size_t) dds::vStyle]->load()) != style)
        choisirStyle (style); // efface les pas ecrits, note l'idee
    else
    {
        noterIdee();
        pousserAnnulation();
        for (int v = 0; v < dds::nbPistes; ++v)
            if (! editionsUI.verrou[v])
                for (int ab = 0; ab < 2; ++ab)
                    for (int s = 0; s < dds::maxPas; ++s)
                        editionsUI.def[ab][v][s] = 0;
        for (auto& d : decalage)
            d = 0;
        publierEditions();
    }
    regler (apvts, "graine", static_cast<float> (juce::jlimit (1u, 9999u, graine)));
    regler (apvts, "intensite_visee", static_cast<float> (juce::jlimit (1, 5, intensite)));
    if (auto* prm = paramVal[(size_t) dds::vIntensite])
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (static_cast<float> (juce::jlimit (1, 5, intensite))));
        prm->endChangeGesture();
    }
    memoireActive = -1;
}

bool PluginProcessor::retouche() const
{
    for (const int d : decalage)
        if (d != 0)
            return true;
    for (const auto& ab : editionsUI.def)
        for (const auto& piste : ab)
            for (const auto pas : piste)
                if (pas != 0)
                    return true;
    return false;
}
