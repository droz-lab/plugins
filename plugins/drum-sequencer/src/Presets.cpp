// Drum Sequencer et la bibliotheque de presets commune (docs/BIBLIOTHEQUE.md) : le cote processeur.
#include "PluginProcessor.h"
#include "Presets.h"

#include <bit>

#include <droz/bibliotheque_ui.h>

#include <map>

std::string PluginProcessor::presetPattern() const
{
    const auto x = instantane();
    return droz::ui::presets::base64 (&x, sizeof (x));
}

bool PluginProcessor::chargerPresetPattern (const std::string& base64)
{
    const auto mb = droz::ui::presets::debase64 (base64);
    auto p = std::make_unique<dds::Instantane>();
    if (mb.getSize() == 0 || ! dds::lireInstantane (mb.getData(), mb.getSize(), *p))
        return false;
    // un pattern ne touche pas aux sons : notes, sortie de la hauteur, solo restent ceux de la piste
    for (int v = 0; v < dds::maxPistes; ++v)
    {
        p->ed.note[v] = editionsUI.note[v];
        p->ed.sortiePitch[v] = editionsUI.sortiePitch[v];
        p->ed.ccPitch[v] = editionsUI.ccPitch[v];
        p->ed.ampPitch[v] = editionsUI.ampPitch[v];
        p->ed.solo[v] = editionsUI.solo[v];
    }
    // les reglages verrouilles (cadenas R) restent ceux d'avant
    auto x = aTraversCadenas (*p);
    pousserAnnulation();
    appliquer (x);
    memoireActive = -1;
    return true;
}

std::string PluginProcessor::presetSons() const
{
    std::string s;
    for (int v = 0; v < dds::maxPistes; ++v)
        s += "piste" + std::to_string (v) + "=" + std::to_string ((int) editionsUI.note[v]) + "," + std::to_string ((int) editionsUI.sortiePitch[v])
           + "," + std::to_string ((int) editionsUI.ccPitch[v]) + "," + std::to_string ((int) editionsUI.ampPitch[v]) + "\n";
    return s;
}

bool PluginProcessor::chargerPresetSons (const std::string& texte)
{
    bool lu = false;
    auto ed = editionsUI;
    for (int v = 0; v < dds::maxPistes; ++v)
    {
        const auto l = droz::ui::presets::valeur (texte, "piste" + juce::String (v));
        if (l.isEmpty())
            continue;
        const auto t = juce::StringArray::fromTokens (l, ",", "");
        if (t.size() < 4)
            continue;
        ed.note[v] = (uint8_t) juce::jlimit (0, 127, t[0].getIntValue());
        ed.sortiePitch[v] = (uint8_t) juce::jlimit (0, 1, t[1].getIntValue());
        ed.ccPitch[v] = (uint8_t) juce::jlimit (0, 127, t[2].getIntValue());
        ed.ampPitch[v] = (uint8_t) juce::jlimit (0, 48, t[3].getIntValue());
        lu = true;
    }
    if (! lu)
        return false;
    pousserAnnulation();
    editionsUI = ed;
    publierEditions();
    return true;
}

droz::biblio::Rythme PluginProcessor::rythmeNeutre() const
{
    droz::biblio::Rythme r;
    OptionsExport o;
    o.partie = 0;
    o.courbes = false;
    o.variations = false;
    o.fills = false;
    const auto mb = midiExport (o);
    juce::MemoryInputStream in (mb, false);
    juce::MidiFile f;
    if (! f.readFrom (in))
        return r;
    const int N = dds::pasDeMesure (pVal[(size_t) dds::vMesure]->load());
    const bool tern = dds::ternaire (N);
    r.pasParTemps = tern ? 3 : 4;
    r.tempsParMesure = juce::jmax (1, N / r.pasParTemps);
    const double tpq = juce::jmax (1, (int) f.getTimeFormat());
    const double ticksPas = tpq * dds::dureePas (N);
    std::map<int, droz::biblio::PisteRythme> parNote;
    for (int t = 0; t < f.getNumTracks(); ++t)
        if (const auto* seq = f.getTrack (t))
            for (const auto* e : *seq)
            {
                const auto& m = e->message;
                if (! m.isNoteOn())
                    continue;
                const int s = juce::roundToInt (m.getTimeStamp() / ticksPas);
                if (s < 0 || s >= N)
                    continue;
                auto& p = parNote[m.getNoteNumber()];
                if (p.velocites.empty())
                {
                    p.note = m.getNoteNumber();
                    p.velocites.assign ((size_t) N, 0);
                    p.role = "note " + std::to_string (p.note);
                }
                p.velocites[(size_t) s] = (uint8_t) juce::jmax ((int) p.velocites[(size_t) s], (int) m.getVelocity());
            }
    for (auto& [n, p] : parNote)
        r.pistes.push_back (std::move (p));
    return r;
}

std::vector<float> PluginProcessor::echantillonCourbe (int i)
{
    if (i < 0 || i >= editionsUI.courbes.nb)
        return {};
    auto J = std::make_unique<Jeu>();
    J->x = instantane();
    reglerVie (*J);
    J->calculer();
    auto c = editionsUI.courbes.c[i];
    dds::courbes::echantillonner (c, J->r, J->kit, J->cq, J->a, J->b);
    return std::vector<float> (c.pts, c.pts + c.nbPts);
}

bool PluginProcessor::poserCourbe (int i, const dds::Courbe& c)
{
    auto& cs = editionsUI.courbes;
    if (i >= 0 && i < cs.nb)
    {
        modifierCourbe (i, c);
        return true;
    }
    if (cs.nb >= dds::Courbes::max)
        return false;
    pousserAnnulation();
    cs.c[cs.nb++] = c;
    cs.pretes = 1;
    dds::courbes::assainir (cs);
    publierEditions();
    return true;
}

void PluginProcessor::noterRef (const droz::biblio::Preset& p)
{
    droz::biblio::Ref r;
    r.id = p.id;
    refsCourantes[(size_t) p.type] = droz::biblio::ecrireRef (r);
}

dds::Instantane PluginProcessor::aTraversCadenas (const dds::Instantane& cible) const
{
    // Les sons des pistes ne changent jamais par une memoire (0.16, bug Zomban) : notes et sortie de la hauteur.
    const auto maintenant = instantane();
    auto x = cadenas.motifs ? maintenant : cible;
    if (cadenas.motifs)
        for (int i : ds_presets::valeursReglages())
            x.val[i] = cible.val[i];
    if (cadenas.reglages)
        for (int i : ds_presets::valeursReglages())
            x.val[i] = maintenant.val[i];
    for (int v = 0; v < dds::maxPistes; ++v)
    {
        x.ed.note[v] = editionsUI.note[v];
        x.ed.sortiePitch[v] = editionsUI.sortiePitch[v];
        x.ed.ccPitch[v] = editionsUI.ccPitch[v];
        x.ed.ampPitch[v] = editionsUI.ampPitch[v];
    }
    return x;
}

namespace ds_presets
{
std::string ecrirePhraseKit (const PluginProcessor::PhraseKit& k)
{
    return droz::ui::presets::base64 (&k, sizeof (k));
}

bool lirePhraseKit (const std::string& b64, PluginProcessor::PhraseKit& k)
{
    const auto mb = droz::ui::presets::debase64 (b64);
    if (mb.getSize() != sizeof (k))
        return false;
    std::memcpy (&k, mb.getData(), sizeof (k));
    k.pas = juce::jlimit (2, dds::maxPas, k.pas);
    return true;
}

bi::Preset presetPhrase (const PluginProcessor& proc, const PluginProcessor::PhraseKit& k, const juce::String& nom)
{
    static const char* const nomsRoles[] = { "", "pouls", "backbeat", "clave", "réponse", "accomp.", "libre" };
    bi::Preset p;
    p.plugin = plugin;
    p.version = JucePlugin_VersionString;
    p.type = bi::Type::motifs;
    p.sousCat = bi::sc::rythme;
    p.format = formatPhrase;
    bi::Rythme r;
    const int N = juce::jlimit (2, dds::maxPas, k.pas);
    r.pasParTemps = dds::pasParTemps (N);
    r.tempsParMesure = juce::jmax (1, N / juce::jmax (1, r.pasParTemps));
    std::vector<std::string> roles;
    for (int v = 0; v < dds::maxPistes; ++v)
        if (((k.pistes >> v) & 1u) != 0)
        {
            bi::PisteRythme t;
            t.role = proc.nomPiste (v).toLowerCase().toStdString();
            const int n = proc.reglagePiste (v, PluginProcessor::ChampPiste::note);
            t.note = n > 0 ? n : -1;
            for (int s = 0; s < N; ++s)
            {
                t.velocites.push_back (k.a[v][s].on ? k.a[v][s].vel : 0);
                t.probabilites.push_back (k.a[v][s].prob);
            }
            r.pistes.push_back (std::move (t));
            const std::string nr = nomsRoles[juce::jlimit (0, 6, (int) k.role[v])];
            if (std::find (roles.begin(), roles.end(), nr) == roles.end())
                roles.push_back (nr);
        }
    p.contenu = bi::avecExtension (bi::ecrireRythme (r), plugin, ecrirePhraseKit (k));
    p.nom = nom.toStdString();
    p.etiquettes.push_back (ddsui::nomsStyles()[static_cast<int> (proc.apvts.getRawParameterValue ("style")->load())].toLowerCase().toStdString());
    p.etiquettes.insert (p.etiquettes.end(), roles.begin(), roles.end());
    p.etiquettes.push_back (std::popcount (k.pistes) == 1 ? "piste" : "phrase");
    return p;
}
} // namespace ds_presets
