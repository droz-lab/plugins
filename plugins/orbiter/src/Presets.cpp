// Orbiter et la bibliotheque de presets commune (docs/BIBLIOTHEQUE.md) : le cote processeur.
//   Motifs > Phrase : l'idee en fonctions (elle se rejoue juste sur n'importe quelle grille), son role, les reglages
//   du role et la graine, plus les notes realisees sur la grille du moment (format neutre droz-phrase-1).
#include "PluginProcessor.h"

#include <droz/bibliotheque_ui.h>

#include <cmath>
#include <cstdio>

namespace
{
constexpr const char* cleOrbiter = "orbiter";

const std::vector<const char*>& idsIdee()
{
    static const std::vector<const char*> v = { "role", "moteur", "subdivision", "approche", "glide", "nappe_voix", "nappe_ouverture",
                                                "nappe_rejeu", "nappe_place", "nappe_evite", "acc_sons", "acc_basse", "arp_vitesse", "arp_octaves",
                                                "arp_gate", "arp_redemarrage", "mel_forme", "mel_phrase", "mel_ambitus", "mel_ornements",
                                                "mel_passage", "mel_liees", "contre_place", "contre_contraire" };
    return v;
}

std::string ecrireIdee (const gen::Idee& idee)
{
    std::string s;
    char b[160];
    std::snprintf (b, sizeof (b), "%.6g", idee.cycle);
    s += b;
    for (const auto& n : idee.notes)
    {
        std::snprintf (b, sizeof (b), ";%.6g,%.6g,%d,%d,%d,%d,%d", n.debut, n.fin, (int) n.pas, (int) n.reste, (int) n.force,
                       (int) n.hauteurOrigine, (int) n.poids);
        s += b;
        // 0.5 : CC des attaques, hauteur fixe, objet (ear candy) ; seulement s'il y en a (les anciennes phrases restent pareilles)
        if (n.ccA < 0 && n.ccB < 0 && ! n.fixe && n.groupe == 0)
            continue;
        std::snprintf (b, sizeof (b), ",%d,%d,%d,%d", (int) n.ccA, (int) n.ccB, (int) n.fixe, (int) n.groupe);
        s += b;
    }
    return s;
}

bool lireIdee (const std::string& texte, gen::Idee& idee)
{
    const auto morceaux = juce::StringArray::fromTokens (juce::String::fromUTF8 (texte.c_str()), ";", "");
    if (morceaux.isEmpty())
        return false;
    gen::Idee r;
    r.cycle = morceaux[0].getDoubleValue();
    if (! std::isfinite (r.cycle) || r.cycle < 1.0 || r.cycle > 1024.0)
        return false;
    for (int i = 1; i < morceaux.size() && (int) r.notes.size() < gen::maxNotes; ++i)
    {
        const auto v = juce::StringArray::fromTokens (morceaux[i], ",", "");
        if (v.size() < 7)
            continue;
        gen::NoteFonction n;
        n.debut = v[0].getDoubleValue();
        n.fin = v[1].getDoubleValue();
        if (! std::isfinite (n.debut) || ! std::isfinite (n.fin) || n.fin <= n.debut || n.debut < 0.0 || n.debut >= r.cycle)
            continue;
        n.pas = (int16_t) juce::jlimit (-64, 64, v[2].getIntValue());
        n.reste = (int8_t) juce::jlimit (-11, 11, v[3].getIntValue());
        n.force = (uint8_t) juce::jlimit (1, 127, v[4].getIntValue());
        n.hauteurOrigine = (int16_t) juce::jlimit (-1, 127, v[5].getIntValue());
        n.poids = (uint8_t) juce::jlimit (0, 255, v[6].getIntValue());
        if (v.size() >= 11)
        {
            n.ccA = (int8_t) juce::jlimit (-1, 127, v[7].getIntValue());
            n.ccB = (int8_t) juce::jlimit (-1, 127, v[8].getIntValue());
            n.fixe = (uint8_t) (v[9].getIntValue() != 0 ? 1 : 0);
            n.groupe = (uint16_t) juce::jlimit (0, 63, v[10].getIntValue());
        }
        if (n.hauteurOrigine < 0 && ! n.fixe)
            continue;
        r.notes.push_back (n);
    }
    if (r.notes.empty())
        return false;
    idee = std::move (r);
    return true;
}
} // namespace

namespace
{
std::vector<droz::boson::Accord> grilleDe (const gen::Harmonie& h)
{
    std::vector<droz::boson::Accord> g;
    for (int i = 0; i < h.nbCases; ++i)
    {
        const auto& c = h.cases[(size_t) i];
        auto a = c.accord;
        a.duree = (uint16_t) juce::jlimit (1, 4096, (int) std::lround (c.duree * 4.0));
        a.tenu = 0;
        g.push_back (a);
    }
    return g;
}
} // namespace

droz::biblio::Phrase PluginProcessor::phraseNeutre() const
{
    droz::biblio::Phrase p;
    auto v = std::make_unique<Vue>();
    lireVue (*v);
    p.longueur = juce::jlimit (1, 1024, (int) std::lround (v->table.cycle * 4.0));
    const int tonique = ((v->harmonie.tonique + v->harmonie.transposition) % 12 + 12) % 12;
    const int base = 60 + tonique;
    p.aContexte = true;
    p.contexte.tonique = tonique;
    p.contexte.masque = v->harmonie.masque != 0 ? v->harmonie.masque : (uint16_t) 0x0AB5;
    p.contexte.grille = grilleDe (v->harmonie);
    for (int i = 0; i < v->table.nb; ++i)
    {
        const auto& n = v->table.notes[(size_t) i];
        if (n.hauteur < 0)
            continue; // CC seuls (rafale) : pas une note de la phrase
        droz::biblio::NotePhrase np;
        np.debut = juce::jmax (0, (int) std::lround (n.debut * 4.0));
        np.duree = juce::jmax (1, (int) std::lround ((n.fin - n.debut) * 4.0));
        np.hauteur = juce::jlimit (-96, 96, (int) n.hauteur - base);
        np.velocite = juce::jlimit (1, 127, (int) n.force);
        if (np.debut < p.longueur)
            p.notes.push_back (np);
    }
    return p;
}

std::string PluginProcessor::presetPhrase() const
{
    auto p = phraseNeutre();
    {
        const juce::ScopedLock li (verrouIdee);
        if (ideeVue.notes.empty())
            return {};
        p.fonctions = ecrireIdee (ideeVue);
    }
    auto& etat = const_cast<juce::AudioProcessorValueTreeState&> (apvts);
    std::string ext = droz::ui::presets::ecrireParams (etat, idsIdee());
    ext += "graine=" + juce::String::toHexString ((juce::int64) graine.load()).toStdString() + "\n";
    ext += "mutation=" + std::to_string (mutation.load()) + "\n";
    return droz::biblio::avecExtension (droz::biblio::ecrirePhrase (p), cleOrbiter, ext);
}

bool PluginProcessor::chargerPresetPhrase (const std::string& contenu)
{
    droz::biblio::Phrase p;
    gen::Idee idee;
    if (! droz::biblio::lirePhrase (contenu, p))
        return false;
    // La forme en fonctions d'Orbiter suit deja l'accord. Une phrase venue d'ailleurs (un .mid, un autre plugin), ou lue
    // « suit la gamme » / « fixe » : on la rend dans l'harmonie qui joue, puis on la remet en fonctions sur cette grille.
    if (p.fonctions.empty() || p.lecture != droz::biblio::Lecture::accord || ! lireIdee (p.fonctions, idee))
    {
        if (p.notes.empty())
            return false;
        auto v = std::make_unique<Vue>();
        lireVue (*v);
        const auto ctx = contexteActuel();
        std::vector<gen::Note> notes;
        for (const auto& n : droz::biblio::rendre (p, ctx, p.lecture))
        {
            gen::Note x;
            x.debut = n.debut / 4.0;
            x.fin = (n.debut + n.duree) / 4.0;
            x.hauteur = (int16_t) juce::jlimit (0, 127, 60 + ctx.tonique + n.hauteur);
            x.force = (uint8_t) juce::jlimit (1, 127, n.velocite);
            notes.push_back (x);
        }
        idee = gen::Idee {};
        idee.notes = gen::enFonctions (v->harmonie, notes);
        idee.cycle = juce::jmax (1.0, p.longueur / 4.0);
        if (p.fonctions.empty())
        {
            const juce::ScopedLock li (verrouIdee);
            ideeFixe = std::move (idee);
            ideeFixeNeuve = true;
            return true;
        }
    }
    // Le role et ses reglages ecrivent l'idee : ils viennent avec elle. La graine aussi (Muter repart de la phrase).
    const auto ext = droz::biblio::lireExtension (contenu, cleOrbiter);
    droz::ui::presets::appliquerParams (apvts, ext);
    const auto g = droz::ui::presets::valeur (ext, "graine");
    if (g.isNotEmpty())
        graine = (uint64_t) g.getHexValue64();
    mutation = (uint32_t) juce::jmax (0, droz::ui::presets::valeur (ext, "mutation").getIntValue());
    {
        const juce::ScopedLock li (verrouIdee);
        ideeFixe = std::move (idee);
        ideeFixeNeuve = true;
    }
    return true;
}

void PluginProcessor::imposerNotes (std::vector<gen::Note> notes, const gen::Harmonie& h, double cycle)
{
    // 0.8 : la grille editee a la main. Les notes affichees ont deja l'octave du reglage Octave : on la retire, elle
    // sera remise a l'interpretation. Puis en fonctions sur la grille qui jouait, comme une phrase de la bibliotheque.
    const int oct = 12 * (int) pOctave->load();
    for (auto& n : notes)
        if (n.hauteur >= 0 && n.fixe == 0)
            n.hauteur = (int16_t) juce::jlimit (0, 127, n.hauteur - oct);
    gen::Idee idee;
    idee.notes = gen::enFonctions (h, notes);
    idee.cycle = juce::jmax (1.0, cycle);
    const juce::ScopedLock li (verrouIdee);
    ideeFixe = std::move (idee);
    ideeFixeNeuve = true;
}

//==============================================================================
// Banque de 16 patterns
void PluginProcessor::rangerPattern (int i, const juce::String& nom)
{
    if (i < 0 || i >= nbPatterns)
        return;
    auto c = presetPhrase();
    if (c.empty())
        return;
    const juce::ScopedLock sl (verrouMemoires);
    patterns[(size_t) i] = std::move (c);
    nomsPatterns[(size_t) i] = nom;
}

bool PluginProcessor::rappelerPattern (int i)
{
    if (i < 0 || i >= nbPatterns)
        return false;
    std::string c;
    {
        const juce::ScopedLock sl (verrouMemoires);
        c = patterns[(size_t) i];
    }
    if (c.empty() || ! chargerPresetPhrase (c))
        return false;
    patternJoue = i;
    return true;
}

void PluginProcessor::viderPattern (int i)
{
    if (i < 0 || i >= nbPatterns)
        return;
    const juce::ScopedLock sl (verrouMemoires);
    patterns[(size_t) i].clear();
    nomsPatterns[(size_t) i] = {};
    if (patternJoue.load() == i)
        patternJoue = -1;
}

juce::String PluginProcessor::nomPattern (int i) const
{
    if (i < 0 || i >= nbPatterns)
        return {};
    const juce::ScopedLock sl (verrouMemoires);
    return nomsPatterns[(size_t) i];
}

bool PluginProcessor::patternPlein (int i) const
{
    if (i < 0 || i >= nbPatterns)
        return false;
    const juce::ScopedLock sl (verrouMemoires);
    return ! patterns[(size_t) i].empty();
}

//==============================================================================
// Motifs > Harmonie
void PluginProcessor::oublierGrille()
{
    const juce::ScopedLock li (verrouIdee);
    grilleImposeeNeuve = false;
    grilleImposeeActive = false;
    grilleImposee.clear();
}

bool PluginProcessor::grilleALaMain() const
{
    const juce::ScopedLock li (verrouIdee);
    return grilleImposeeActive || grilleImposeeNeuve;
}

bool PluginProcessor::chargerGrille (const std::vector<droz::boson::Accord>& grille)
{
    if (grille.empty())
        return false;
    {
        const juce::ScopedLock li (verrouIdee);
        grilleImposee = grille;
        if (grilleImposee.size() > (size_t) droz::boson::maxPas)
            grilleImposee.resize ((size_t) droz::boson::maxPas);
        grilleImposeeNeuve = true;
    }
    if (auto* p = apvts.getParameter ("grille_source"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (1.0f); // la grille d'Orbiter (autonome)
        p->endChangeGesture();
    }
    return true;
}

std::vector<droz::boson::Accord> PluginProcessor::grilleActuelle() const
{
    auto v = std::make_unique<Vue>();
    lireVue (*v);
    return grilleDe (v->harmonie);
}

droz::biblio::Contexte PluginProcessor::contexteActuel() const
{
    auto v = std::make_unique<Vue>();
    lireVue (*v);
    droz::biblio::Contexte c;
    c.tonique = ((v->harmonie.tonique + v->harmonie.transposition) % 12 + 12) % 12;
    c.masque = v->harmonie.masque != 0 ? v->harmonie.masque : (uint16_t) 0x0AB5;
    c.grille = grilleDe (v->harmonie);
    return c;
}
