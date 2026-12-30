// Etape CE2 (CHAINE-8.md, R4 ; paliers/CADRAGE-BANQUE.md) : la banque principale. Le repertoire de l'etape CE1, complete
// en CE2 (recettes/banque/repertoire.json, embarque a part : reponse 5 a de Fx), lu une fois ; un preset principal pose
// les reglages de chaque role, les poids du style, les roles coupes, la forme et la grille, comme des gestes. Fil de
// message seulement ; rien dans processBlock, aucun acces fichier ni reseau (le repertoire est dans le binaire).
#include "ProcesseurCommun.h"
#include "Savoir.h"
#include "CompostBanque.h" // fabrique par juce_add_binary_data (plugin.cmake)

#include <compost/formes.h>

#include <cmath>

bool valeurReglageTexte (juce::RangedAudioParameter& p, const char* id, const char* texte, float& v); // src/Presets.cpp

namespace
{
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }

struct Repertoire
{
    std::vector<PluginProcessor::Principal> presets;
    std::vector<PluginProcessor::FamillePrincipale> familles;
};

// Lecture tolerante : un preset sans identifiant ou sans nom est saute ; un champ absent prend une valeur neutre. Le
// test compost_repertoire (outils/donnees/repertoire.py) verifie le fichier ; le test du plugin, que chaque preset se pose.
Repertoire lire()
{
    Repertoire r;
    const auto json = juce::JSON::parse (juce::String::fromUTF8 (CompostBanque::repertoire_json, CompostBanque::repertoire_jsonSize));
    if (const auto* familles = json.getProperty ("familles", {}).getArray())
        for (const auto& f : *familles)
            r.familles.push_back ({ f.getProperty ("id", {}).toString(), f.getProperty ("nom", {}).toString() });
    const auto* presets = json.getProperty ("presets", {}).getArray();
    if (presets == nullptr)
        return r;
    for (const auto& x : *presets)
    {
        PluginProcessor::Principal p;
        p.id = x.getProperty ("id", {}).toString();
        p.nom = x.getProperty ("nom", {}).toString();
        if (p.id.isEmpty() || p.nom.isEmpty())
            continue;
        p.famille = x.getProperty ("famille", {}).toString();
        p.esthetique = x.getProperty ("esthetique", {}).toString();
        p.mesure = x.getProperty ("mesure", "4/4").toString();
        p.forme = x.getProperty ("forme", {}).toString();
        p.grille = x.getProperty ("grille", {}).toString();
        p.note = x.getProperty ("note", {}).toString();
        p.cran = static_cast<int> (x.getProperty ("cran", 0));
        p.tempo = juce::jlimit (20, 400, static_cast<int> (x.getProperty ("tempo", 120)));
        if (const auto* o = x.getProperty ("reglages", {}).getDynamicObject())
            for (const auto& e : o->getProperties())
            {
                if (e.name.toString() == "poids")
                {
                    if (const auto* w = e.value.getDynamicObject())
                        for (const auto& q : w->getProperties())
                            p.poids.push_back ({ q.name.toString(), juce::jlimit (0, 100, static_cast<int> (q.value)) });
                }
                else
                    p.reglages.push_back ({ e.name.toString(), e.value.toString() });
            }
        if (const auto* m = x.getProperty ("muets", {}).getArray())
            for (const auto& role : *m)
                for (int k = 0; k < compost_plugin::nbRoles; ++k)
                    if (role.toString() == PluginProcessor::idsPortees[k])
                        p.muets |= 1 << k;
        r.presets.push_back (std::move (p));
    }
    std::stable_sort (r.presets.begin(), r.presets.end(),
                      [] (const PluginProcessor::Principal& a, const PluginProcessor::Principal& b) { return a.cran < b.cran; });
    return r;
}

const Repertoire& repertoire()
{
    static const Repertoire r = lire();
    return r;
}

void geste (juce::RangedAudioParameter& p, float valeur)
{
    p.beginChangeGesture();
    p.setValueNotifyingHost (p.convertTo0to1 (valeur));
    p.endChangeGesture();
}
} // namespace

// Les reglages que gouverne un preset principal : ceux qu'il nomme prennent sa valeur, les autres leur defaut (un
// ternaire ou un groove d'un cran ne reste pas sur le suivant).
const char* const PluginProcessor::reglagesPrincipaux[] = { "tonique", "gamme", "sons", "duree_accord", "motif", "basse_jeu",
                                                            "basse_approche", "arpege_ordre", "arpege_vitesse",
                                                            "melodie_densite", "contrechant_jeu", "nappe_motif",
                                                            "batterie_patron", "ternaire", "groove", "fx_jeu",
                                                            "fx_echo", "fx_coupure", "fx_descente", "fx_balayage", // etape DB
                                                            nullptr }; // etape CF : + fx_jeu

const std::vector<PluginProcessor::Principal>& PluginProcessor::banquePrincipale() { return repertoire().presets; }

const std::vector<PluginProcessor::FamillePrincipale>& PluginProcessor::famillesPrincipales() { return repertoire().familles; }

int PluginProcessor::indicePrincipal (const juce::String& id)
{
    const auto& b = banquePrincipale();
    for (size_t k = 0; k < b.size(); ++k)
        if (b[k].id == id)
            return static_cast<int> (k);
    return -1;
}

int PluginProcessor::numeroEsthetique (const juce::String& esthetique)
{
    // Ordre fige : les jeux de sons de Humus portent ces numeros. Une esthetique nouvelle s'ajoute a la fin.
    static const char* const noms[] = { "Classique", "Pop rock", "Folk et country", "Metal", "Punk", "Blues", "Jazz", "Soul et funk",
                                        "Hip-hop", "Reggae", "Latin et Bresil", "Chillout et Downtempo", "Electro", "Techno",
                                        "Psytrance et Goa" };
    for (int k = 0; k < static_cast<int> (std::size (noms)); ++k)
        if (esthetique == noms[k])
            return k + 1;
    return 0;
}

juce::String PluginProcessor::principalCourant() const
{
    const juce::ScopedLock v (verrouEmplacements);
    return idPrincipal;
}

void PluginProcessor::nommerPrincipal (const juce::String& id)
{
    const int k = indicePrincipal (id);
    const juce::ScopedLock v (verrouEmplacements);
    idPrincipal = k >= 0 ? id : juce::String();
    const int jeu = k >= 0 ? numeroEsthetique (banquePrincipale()[static_cast<size_t> (k)].esthetique) : 0;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (k >= 0 || ! roleVerrouille (r)) // plus de preset nomme : un role a cadenas garde son jeu de sons
            jeuxSons[static_cast<size_t> (r)] = jeu;
}

bool PluginProcessor::poserPrincipal (int indice, juce::String& erreur)
{
    const auto& b = banquePrincipale();
    if (indice < 0 || indice >= static_cast<int> (b.size()))
    {
        erreur = utf8 ("preset principal inconnu");
        return false;
    }
    if (choix (pMode, 1) != 0)
    {
        erreur = utf8 ("la banque principale se pose sur le chef");
        return false;
    }
    const auto& x = b[static_cast<size_t> (indice)];
    // Etape CD (R4, cadenas) : un role verrouille garde ses reglages (motif, reglages propres, muet). Releves avant tout
    // (la forme peut rappeler une autre partie), remis a la fin.
    std::vector<std::pair<juce::String, float>> gardes;
    juce::StringArray verrouilles;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (roleVerrouille (r))
        {
            int rangs[reglagesParRoleMax];
            const int n = reglagesDuRole (r, rangs);
            juce::StringArray ids;
            for (int k = 0; k < n; ++k)
                ids.add (idsRoles[rangs[k]]);
            ids.add (idsMuets[r]);
            for (const auto& id : ids)
                if (auto* p = apvts.getParameter (id))
                {
                    gardes.emplace_back (id, p->getValue());
                    verrouilles.add (id);
                }
        }
    // La forme (numero stable de la base) d'abord : elle choisit la premiere partie (son emplacement). Puis les autres
    // parties sont videes : chacune reprendra, a sa premiere visite, les reglages et la grille du preset (un preset
    // principal vaut pour tout le morceau).
    for (int n = 0; n <= formeMax; ++n)
        if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), n); f != nullptr && x.forme == juce::String (f->id))
        {
            choisirForme (n);
            break;
        }
    {
        const juce::ScopedLock v (verrouEmplacements);
        for (int k = 0; k < nbEmplacements; ++k)
            if (k != courant)
                emplacements[k].rempli = false;
    }
    // Les cases, notes imposees, retouches et la progression choisie d'avant : oubliees (relecture CE2 : sans cela, le
    // meme preset sonnait autrement selon ce qui etait pose avant).
    {
        const juce::SpinLock::ScopedLockType v (verrouCases);
        saisies = {};
        parCases = {};
        retouches = {};
        historiqueNotes.clear();
        choisie = {};
    }
    oublierAnnulationRetouche();
    // Les reglages du morceau (ceux que range un emplacement) : la valeur du preset s'il la nomme, sinon le defaut.
    const auto valeurDe = [&x] (juce::RangedAudioParameter& p, const juce::String& id)
    {
        float v = p.convertFrom0to1 (p.getDefaultValue());
        for (const auto& w : x.poids)
            if (w.first == id)
                return static_cast<float> (w.second) / 100.0f;
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            if (id == compost_plugin::idsPoids[k])
                return 0.0f; // un style que le preset ne nomme pas : eteint
        for (const auto& r : x.reglages)
            if (r.first == id)
            {
                float lu = v;
                if (valeurReglageTexte (p, r.first.toRawUTF8(), r.second.toRawUTF8(), lu))
                    v = lu;
            }
        return v;
    };
    juce::StringArray poses;
    for (int k = 0; k < nbReglagesEmplacement; ++k)
        poses.addIfNotAlreadyThere (idsEmplacement[k]);
    for (int k = 0; reglagesPrincipaux[k] != nullptr; ++k)
        poses.addIfNotAlreadyThere (reglagesPrincipaux[k]);
    poses.removeString ("accords"); // la grille le pose
    for (const auto& id : poses)
        if (auto* p = apvts.getParameter (id); p != nullptr && ! verrouilles.contains (id))
            geste (*p, valeurDe (*p, id));
    // Les roles coupes, les autres rendus (sauf un role verrouille).
    for (int k = 0; k < compost_plugin::nbRoles; ++k)
        if (auto* p = apvts.getParameter (juce::String ("muet_") + idsPortees[k]); p != nullptr && ! roleVerrouille (k))
            geste (*p, (x.muets >> k) & 1 ? 1.0f : 0.0f);
    for (const auto& g : gardes) // etape CD : les roles verrouilles, tels qu'avant
        if (auto* p = apvts.getParameter (g.first); p != nullptr && std::abs (p->getValue() - g.second) > 1.0e-6f)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (g.second);
            p->endChangeGesture();
        }
    if (x.grille.isNotEmpty())
    {
        int position = 0;
        juce::String e;
        if (! appliquerGrilleEcrite (x.grille, e, position, false))
        {
            erreur = x.nom + " : " + e;
            synchroniserEmplacement();
            return false;
        }
    }
    synchroniserEmplacement(); // l'emplacement de la partie jouee garde le preset
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (! roleVerrouille (r))
            prendreReference (r); // etape CD : la voix posee n'est pas "modifiee" (un role verrouille garde la sienne)
    {
        const juce::ScopedLock v (verrouEmplacements);
        idPrincipal = x.id;
        const int jeu = numeroEsthetique (x.esthetique);
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            if (! roleVerrouille (r))
                jeuxSons[static_cast<size_t> (r)] = jeu;
    }
    nommerPresetCourant ({}); // le menu Preset ne nomme plus un preset d'avant
    erreur.clear();
    return true;
}
