// Etape CD (CHAINE-8.md : R5, R3 et les cadenas de R4) : cadenas par role, voix "(modifié)" et parties ajoutees ou
// supprimees dans la forme. Fil de message seulement (minuterie de l'instance, interface) ; rien dans processBlock. Les
// fichiers des sous-presets (lecture, ecriture) sont dans src/Presets.cpp, a cote des presets.
#include "ProcesseurCommun.h"
#include "Savoir.h"

#include <compost/formes.h>

#include <cmath>

namespace
{
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }
const juce::String suffixeModifie = juce::String::fromUTF8 (" (modifié)");

juce::String enTexte (const std::vector<int>& v)
{
    juce::StringArray t;
    for (const int x : v)
        t.add (juce::String (x));
    return t.joinIntoString (",");
}

std::vector<int> depuisTexte (const juce::String& t, int max)
{
    std::vector<int> v;
    for (const auto& x : juce::StringArray::fromTokens (t, ",", {}))
        if (x.trim().containsOnly ("0123456789") && x.trim().isNotEmpty() && static_cast<int> (v.size()) < max)
            v.push_back (x.trim().getIntValue());
    return v;
}
} // namespace

// Le reglage du menu de motifs de chaque role (ordre des roles : basse, accords, arpege, melodie, batterie, nappe,
// contrechant, fx). Chacun est dans reglagesDuRole de son role.
const char* const PluginProcessor::idsMotifs[compost_plugin::nbRoles] = { "basse_jeu", "motif", "arpege_ordre", "melodie_densite",
                                                                          "batterie_patron", "nappe_motif", "contrechant_jeu", "fx_jeu" };

void PluginProcessor::verrouillerRole (int role, bool verrouille) noexcept
{
    if (role < 0 || role >= compost_plugin::nbRoles)
        return;
    const int bit = 1 << role;
    if (verrouille)
        cadenas.fetch_or (bit);
    else
        cadenas.fetch_and (~bit);
}

std::vector<float> PluginProcessor::valeursDuRole (int role) const
{
    std::vector<float> v;
    int rangs[reglagesParRoleMax];
    const int n = reglagesDuRole (role, rangs);
    for (int k = 0; k < n; ++k)
        if (auto* p = apvts.getParameter (idsRoles[rangs[k]]))
            v.push_back (p->getValue());
    return v;
}

void PluginProcessor::prendreReference (int role, const juce::String& nom)
{
    if (role < 0 || role >= compost_plugin::nbRoles)
        return;
    Reference r;
    r.valeurs = valeursDuRole (role);
    r.nom = nom.trim().substring (0, 120);
    if (auto* p = apvts.getParameter (idsMotifs[role]))
        r.motif = p->getValue();
    const juce::ScopedLock v (verrouEmplacements);
    referenceDe (role) = std::move (r);
}

bool PluginProcessor::voixModifiee (int role) const
{
    // Un pupitre recopie les reglages des roles du chef : ce n'est jamais "modifie" chez lui (on sauve depuis le chef).
    if (role < 0 || role >= compost_plugin::nbRoles || choix (pMode, 1) != 0)
        return false;
    const auto maintenant = valeursDuRole (role);
    const juce::ScopedLock v (verrouEmplacements);
    const auto& ref = referenceDe (role).valeurs;
    if (ref.size() != maintenant.size())
        return false;
    for (size_t k = 0; k < ref.size(); ++k)
        if (std::abs (ref[k] - maintenant[k]) > 1.0e-4f)
            return true;
    return false;
}

juce::String PluginProcessor::nomSousPreset (int role) const
{
    if (role < 0 || role >= compost_plugin::nbRoles)
        return {};
    {
        const juce::ScopedLock v (verrouEmplacements);
        if (const auto& n = referenceDe (role).nom; n.isNotEmpty())
            return n;
    }
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (idsMotifs[role])))
        return c->getCurrentChoiceName();
    return {};
}

juce::String PluginProcessor::texteMenuVoix (int role) const
{
    const auto nom = nomSousPreset (role);
    return voixModifiee (role) ? nom + suffixeModifie : nom;
}

void PluginProcessor::quitterPhrase (int role)
{
    auto* phrase = role >= 0 && role < compost_plugin::nbRoles ? apvts.getParameter (juce::String ("phrase_") + idsPortees[role]) : nullptr;
    if (phrase == nullptr || choix (pMode, 1) != 0 || phrase->getValue() <= 0.0f)
        return;
    phrase->beginChangeGesture();
    phrase->setValueNotifyingHost (0.0f);
    phrase->endChangeGesture();
    prendreReference (role);
}

void PluginProcessor::suivreReferences()
{
    if (chargement.load())
        return;
    // Une autre partie jouee : elle a ses propres references (prises a sa premiere visite).
    if (const int e = emplacementCourant(); e != emplacementReference)
    {
        emplacementReference = e;
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
        {
            bool vide;
            {
                const juce::ScopedLock v (verrouEmplacements);
                vide = referenceDe (r).valeurs.empty();
            }
            if (vide)
                prendreReference (r);
        }
    }
    // Un motif change (menu, curseur, macro, automation) : c'est un autre sous-preset, il devient la reference.
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (auto* p = apvts.getParameter (idsMotifs[r]))
        {
            float vu, phraseVue = -1.0f;
            auto* phrase = apvts.getParameter (juce::String ("phrase_") + idsPortees[r]); // nul : une voix sans phrases ecrites
            {
                const juce::ScopedLock v (verrouEmplacements);
                vu = referenceDe (r).motif;
                if (phrase != nullptr && ! referenceDe (r).valeurs.empty())
                    phraseVue = referenceDe (r).valeurs.back(); // la phrase est le dernier reglage de sa voix (reglagesDuRole)
            }
            if (std::abs (p->getValue() - vu) > 1.0e-6f)
            {
                // Une phrase ecrite jouait : choisir un autre jeu la quitte, sinon le choix ne s'entendrait pas. Sur le chef
                // seulement (un pupitre recopie les deux), et pas si la phrase vient de changer avec le jeu (un preset).
                if (phrase != nullptr && std::abs (phrase->getValue() - phraseVue) < 1.0e-6f)
                    quitterPhrase (r);
                prendreReference (r);
            }
        }
    // Une autre forme (menu, automation) : la suite changee et la reference de l'ancienne ne valent plus.
    const int numero = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
    const juce::ScopedLock v (verrouEmplacements);
    if (formeDeLaSuite >= 0 && formeDeLaSuite != numero)
    {
        suitePerso.clear();
        formeDeLaSuite = -1;
        ++versionSuite;
    }
    if (formeDeReference >= 0 && formeDeReference != numero)
    {
        suiteReference.clear();
        formeDeReference = -1;
        nomFormeReference.clear();
    }
}

std::vector<int> PluginProcessor::suiteDeBase (int numero) const
{
    const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), juce::jlimit (0, formeMax, numero));
    return f != nullptr ? compost::planForme (*f).suite : std::vector<int> { 0 };
}

bool PluginProcessor::ajouterPartie (int apresRang, int emplacement)
{
    if (formeEnBoucle())
        return false;
    const auto plan = planDeForme();
    const int n = static_cast<int> (plan.suite.size());
    if (emplacement < 0 || emplacement >= static_cast<int> (plan.emplacements.size()) || apresRang < -1 || apresRang >= n || n >= 32)
        return false;
    auto suite = plan.suite;
    suite.insert (suite.begin() + (apresRang + 1), emplacement);
    {
        const juce::ScopedLock v (verrouEmplacements);
        suitePerso = suite;
        formeDeLaSuite = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
        ++versionSuite;
    }
    if (const int pos = positionSuite.load(); pos > apresRang)
        positionSuite = pos + 1; // la partie jouee reste la meme
    return true;
}

bool PluginProcessor::supprimerPartie (int rang)
{
    if (formeEnBoucle())
        return false;
    const auto plan = planDeForme();
    const int n = static_cast<int> (plan.suite.size());
    if (rang < 0 || rang >= n || n <= 1)
        return false;
    auto suite = plan.suite;
    suite.erase (suite.begin() + rang);
    {
        const juce::ScopedLock v (verrouEmplacements);
        suitePerso = suite;
        formeDeLaSuite = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
        ++versionSuite;
    }
    const int pos = positionSuite.load();
    if (pos == rang)
        choisirPartie (juce::jmin (rang, n - 2)); // la suivante (ou la derniere) devient la partie jouee
    else if (pos > rang)
        positionSuite = pos - 1;
    return true;
}

bool PluginProcessor::formeModifiee() const
{
    if (formeEnBoucle())
        return false;
    const int numero = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
    std::vector<int> ref;
    {
        const juce::ScopedLock v (verrouEmplacements);
        if (formeDeReference == numero && ! suiteReference.empty())
            ref = suiteReference;
    }
    if (ref.empty())
        ref = suiteDeBase (numero);
    return planDeForme().suite != ref;
}

bool PluginProcessor::formeHorsBase() const
{
    return ! formeEnBoucle() && planDeForme().suite != suiteDeBase (juce::roundToInt (pForme->load()));
}

juce::String PluginProcessor::nomFormeCourante() const
{
    const int numero = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
    {
        const juce::ScopedLock v (verrouEmplacements);
        if (formeDeReference == numero && nomFormeReference.isNotEmpty())
            return nomFormeReference;
    }
    return nomDeForme (numero);
}

juce::String PluginProcessor::texteMenuForme() const
{
    const auto nom = nomFormeCourante();
    return formeModifiee() ? nom + suffixeModifie : nom;
}

void PluginProcessor::ecrireSousPresets (juce::ValueTree& state) const
{
    // Sous verrouEmplacements (getStateInformation le tient).
    state.setProperty ("cadenas", cadenas.load(), nullptr);
    for (const char* id : { "suite_perso", "suite_forme", "suite_ref", "suite_ref_forme", "suite_ref_nom" })
        state.removeProperty (id, nullptr);
    if (! suitePerso.empty() && formeDeLaSuite >= 0)
    {
        state.setProperty ("suite_perso", enTexte (suitePerso), nullptr);
        state.setProperty ("suite_forme", formeDeLaSuite, nullptr);
    }
    if (formeDeReference >= 0)
    {
        state.setProperty ("suite_ref", enTexte (suiteReference), nullptr);
        state.setProperty ("suite_ref_forme", formeDeReference, nullptr);
        state.setProperty ("suite_ref_nom", nomFormeReference, nullptr);
    }
    state.removeChild (state.getChildWithName ("REFERENCES"), nullptr);
    juce::ValueTree refs ("REFERENCES");
    refs.setProperty ("patrons", compost_plugin::nbPatrons, nullptr); // la course des valeurs normalisees du menu Patron
    for (int e = 0; e < 8; ++e)
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        const auto& x = references[static_cast<size_t> (e)][static_cast<size_t> (r)];
        if (x.valeurs.empty())
            continue;
        juce::ValueTree voix ("VOIX");
        voix.setProperty ("partie", e, nullptr);
        voix.setProperty ("role", idsPortees[r], nullptr);
        voix.setProperty ("nom", x.nom, nullptr);
        voix.setProperty ("motif", x.motif, nullptr);
        juce::StringArray t;
        for (const float f : x.valeurs)
            t.add (juce::String (f, 6));
        voix.setProperty ("valeurs", t.joinIntoString (","), nullptr);
        refs.appendChild (voix, nullptr);
    }
    state.appendChild (refs, nullptr);
}

void PluginProcessor::lireSousPresets (const juce::ValueTree& state)
{
    // Lecture tolerante : absent (etat d'avant CD) ou illisible = rien de verrouille, suite de la base, references prises
    // sur les reglages relus (rien de "modifie").
    {
        const int lu = static_cast<int> (state.getProperty ("cadenas", 0));
        cadenas = lu >= 0 && lu < (1 << compost_plugin::nbRoles) ? lu : 0; // hors plage (abime) : rien de verrouille
    }
    {
        const juce::ScopedLock v (verrouEmplacements);
        suitePerso = depuisTexte (state.getProperty ("suite_perso", {}).toString(), 32);
        formeDeLaSuite = suitePerso.empty() ? -1 : juce::jlimit (-1, formeMax, static_cast<int> (state.getProperty ("suite_forme", -1)));
        if (formeDeLaSuite < 0)
            suitePerso.clear();
        suiteReference = depuisTexte (state.getProperty ("suite_ref", {}).toString(), 32);
        formeDeReference = juce::jlimit (-1, formeMax, static_cast<int> (state.getProperty ("suite_ref_forme", -1)));
        nomFormeReference = formeDeReference >= 0 ? state.getProperty ("suite_ref_nom", {}).toString().substring (0, 120) : juce::String();
        if (formeDeReference < 0)
            suiteReference.clear();
        ++versionSuite;
    }
    const auto refs = state.getChildWithName ("REFERENCES");
    {
        const juce::ScopedLock v (verrouEmplacements);
        for (auto& partie : references)
            for (auto& x : partie)
                x = {};
    }
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        prendreReference (r); // la partie relue : ses reglages (une reference lue plus bas la remplace)
    for (const auto& voix : refs)
    {
        int r = -1;
        for (int k = 0; k < compost_plugin::nbRoles; ++k)
            if (voix.getProperty ("role", {}).toString() == idsPortees[k])
                r = k;
        const int e = static_cast<int> (voix.getProperty ("partie", juce::jlimit (0, 7, emplacementCourant())));
        if (r < 0 || e < 0 || e >= 8 || ! voix.hasType ("VOIX"))
            continue;
        std::vector<float> lues;
        bool ok = true;
        for (const auto& t : juce::StringArray::fromTokens (voix.getProperty ("valeurs", {}).toString(), ",", {}))
        {
            const double x = t.getDoubleValue();
            ok = ok && std::isfinite (x) && x >= 0.0 && x <= 1.0;
            lues.push_back (static_cast<float> (x));
        }
        // Etape DB : la voix FX d'avant a trois valeurs (jeu, montee, courbe) ; ses quatre options, rangees apres, sont coupees.
        if (ok && r == roleFx && lues.size() == 3)
            lues.resize (valeursDuRole (r).size(), 0.0f);
        // Variantes par genre (0.17.0) : basse, arpege, melodie et contrechant finissent par leur phrase ; avant, aucune.
        const bool avecPhrase = apvts.getParameter (juce::String ("phrase_") + idsPortees[r]) != nullptr;
        if (ok && avecPhrase && lues.size() + 1 == valeursDuRole (r).size())
            lues.push_back (0.0f);
        // Le menu Patron s'est allonge (34 avant la 0.17.0) : la valeur normalisee se remet a la course du moment.
        const int anciens = static_cast<int> (refs.getProperty ("patrons", 34));
        const auto remettre = [anciens] (float x)
        {
            return anciens > 1 && anciens < compost_plugin::nbPatrons ? std::round (x * static_cast<float> (anciens - 1)) / static_cast<float> (compost_plugin::nbPatrons - 1) : x;
        };
        const bool patron = idsMotifs[r] == std::string_view ("batterie_patron");
        if (int rangs[reglagesParRoleMax]; patron)
            for (int k = 0, n = reglagesDuRole (r, rangs); k < n && k < static_cast<int> (lues.size()); ++k)
                if (idsRoles[rangs[k]] == std::string_view ("batterie_patron"))
                    lues[static_cast<size_t> (k)] = remettre (lues[static_cast<size_t> (k)]);
        if (! ok || lues.size() != valeursDuRole (r).size()) // un reglage ajoute depuis : la reference du moment reste
            continue;
        const juce::ScopedLock v (verrouEmplacements);
        auto& ref = references[static_cast<size_t> (e)][static_cast<size_t> (r)];
        ref.valeurs = lues;
        ref.nom = voix.getProperty ("nom", {}).toString().substring (0, 120);
        const auto m = voix.getProperty ("motif", -1.0);
        ref.motif = static_cast<double> (m) >= 0.0 && static_cast<double> (m) <= 1.0 ? (patron ? remettre (static_cast<float> (static_cast<double> (m))) : static_cast<float> (static_cast<double> (m))) : ref.motif;
    }
    emplacementReference = -1; // la partie relue sera notee a la premiere minuterie, sans reprise
}
