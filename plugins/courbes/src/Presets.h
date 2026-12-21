// Biocycles et la bibliotheque de presets commune (docs/BIBLIOTHEQUE.md).
//   Motifs  > Courbe   : la courbe de l'onglet affiche (format neutre, lisible par les autres plugins Droz)
//   Motifs  > Faisceau : toutes les courbes ouvertes
//   Reglages > Evolution : modes d'evolution, chances, poids des familles, ecosysteme
//   Sons    > Fiche son : la chaine de plugins hebergee
//   Kits    : les ensembles (presets de tout Biocycles) ; les 40 ensembles Droz sont les kits d'usine
// Fil de l'interface seulement.
#pragma once

#include "PluginProcessor.h"

#include <droz/bibliotheque_ui.h>

namespace biocycles_presets
{
namespace bi = droz::biblio;

inline constexpr const char* plugin = "courbes";
inline constexpr const char* formatEnsemble = "courbes-ensemble-1";
inline constexpr const char* formatUsine = "courbes-usine-1";
inline constexpr const char* formatEvolution = "courbes-evolution-1";
inline constexpr const char* formatChaine = "courbes-chaine-1";

inline std::string idUsine (int i)
{
    char t[17];
    std::snprintf (t, sizeof t, "b10c0000000000%02x", i & 0xff);
    return t;
}

/** Les 40 ensembles Droz, en kits d'usine (lecture seule). */
inline void inscrireUsine()
{
    const auto noms = PluginProcessor::nomsEnsemblesUsine();
    for (int i = 0; i < noms.size(); ++i)
    {
        bi::Preset p;
        p.id = idUsine (i);
        p.type = bi::Type::kit;
        p.sousCat = bi::sc::kit;
        p.nom = (juce::String (i + 1) + juce::String::fromUTF8 (" \xc2\xb7 ") + noms[i]).toStdString();
        p.plugin = plugin;
        p.format = formatUsine;
        p.etiquettes = { PluginProcessor::groupeEnsembleUsine (i).toLowerCase().toStdString(), "ensemble" };
        p.contenu = "usine=" + std::to_string (i) + "\n";
        bi::ajouterUsine (std::move (p));
    }
}

/** Mes kits Biocycles (Program Change 41 a 128), par nom. */
inline std::vector<bi::Preset> mesKits()
{
    bi::Filtre f;
    f.type = bi::Type::kit;
    f.plugin = plugin;
    f.format = formatEnsemble;
    f.origine = bi::Origine::mes;
    auto r = bi::chercher (f);
    std::stable_sort (r.begin(), r.end(), [] (const bi::Preset& a, const bi::Preset& b) {
        return juce::String::fromUTF8 (a.nom.c_str()).compareNatural (juce::String::fromUTF8 (b.nom.c_str())) < 0;
    });
    return r;
}

inline bool estEvolution (const juce::String& id)
{
    for (const char* debut : { "p_", "intensite", "evol_", "poids_", "eco_" })
        if (id.startsWith (debut))
            return true;
    return false;
}

inline int familleDepuisNom (const std::string& nom, int defaut)
{
    for (int f = 0; f < droz::courbes::nombreFamilles; ++f)
        if (nom == droz::courbes::nomFamille (f))
            return f;
    return defaut;
}

inline std::optional<bi::Preset> fabriquer (PluginProcessor& proc, const std::string& sc)
{
    bi::Preset p;
    p.plugin = plugin;
    p.version = JucePlugin_VersionString;
    p.sousCat = sc;
    const int t = juce::jlimit (0, nombreOnglets - 1, proc.ongletAffiche.load());
    const double npm = proc.noiresParMesure.load();
    if (sc == bi::sc::courbe)
    {
        p.type = bi::Type::motifs;
        p.format = bi::format::courbe;
        const int f = proc.getFamille (t);
        p.contenu = bi::ecrireCourbe (proc.getCourbe (t), proc.cycleNoires (t, npm), droz::courbes::nomFamille (f));
        p.etiquettes = { juce::String::fromUTF8 (droz::courbes::nomFamille (f)).toLowerCase().toStdString() };
        p.nom = proc.getSeed (t).nom.isNotEmpty() ? proc.getSeed (t).nom.toStdString() : droz::courbes::nomFamille (f);
        return p;
    }
    if (sc == bi::sc::faisceau)
    {
        p.type = bi::Type::motifs;
        p.format = bi::format::faisceau;
        std::vector<std::string> cs;
        for (int k = 0; k < proc.getNbCourbes(); ++k)
            cs.push_back (bi::ecrireCourbe (proc.getCourbe (k), proc.cycleNoires (k, npm), droz::courbes::nomFamille (proc.getFamille (k))));
        p.contenu = bi::ecrireFaisceau (cs);
        p.etiquettes = { std::to_string (cs.size()) + " courbes" };
        p.nom = proc.getNomEnsemble().isNotEmpty() ? proc.getNomEnsemble().toStdString() : std::string ("Faisceau");
        return p;
    }
    if (sc == bi::sc::evolution)
    {
        p.type = bi::Type::reglages;
        p.format = formatEvolution;
        std::vector<juce::String> ids;
        for (auto* q : proc.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q); r != nullptr && estEvolution (r->getParameterID()))
                ids.push_back (r->getParameterID());
        std::vector<const char*> c;
        std::vector<std::string> gardes;
        for (auto& i : ids)
            gardes.push_back (i.toStdString());
        for (auto& g : gardes)
            c.push_back (g.c_str());
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, c);
        p.nom = "\xc3\x89volution";
        return p;
    }
    if (sc == bi::sc::fiche)
    {
        p.type = bi::Type::sons;
        p.format = formatChaine;
        const auto arbre = proc.hote.versArbre();
        p.contenu = arbre.toXmlString().toStdString();
        juce::StringArray noms;
        for (const auto& e : arbre)
            if (auto xml = juce::parseXML (e.getProperty ("description").toString()))
                if (auto n = xml->getStringAttribute ("name"); n.isNotEmpty())
                    noms.add (n);
        p.nom = noms.isEmpty() ? std::string ("Cha\xc3\xaene") : noms.joinIntoString (" + ").toStdString();
        p.etiquettes = { "chaine" };
        return p;
    }
    if (sc == bi::sc::kit)
    {
        p.type = bi::Type::kit;
        p.format = formatEnsemble;
        auto etat = proc.ecrireEtat (true);
        bi::Kit k;
        k.plugin = etat.toXmlString().toStdString();
        p.contenu = bi::ecrireKit (k);
        p.nom = proc.getNomEnsemble().isNotEmpty() ? proc.getNomEnsemble().toStdString() : std::string ("Ensemble");
        p.etiquettes = { "ensemble" };
        return p;
    }
    return std::nullopt;
}

/** Charge un preset ; rend un message pour l'editeur. */
inline juce::String charger (PluginProcessor& proc, const bi::Preset& p)
{
    const auto nom = juce::String::fromUTF8 (p.nom.c_str());
    const int t = juce::jlimit (0, nombreOnglets - 1, proc.ongletAffiche.load());
    if (p.format == bi::format::courbe)
    {
        droz::courbes::Courbe c;
        double longueur = 0;
        std::string famille;
        if (! bi::lireCourbe (p.contenu, c, longueur, &famille))
            return juce::String::fromUTF8 ("Courbe illisible : rien n'a changé.");
        proc.noterPourAnnuler();
        const int f = familleDepuisNom (famille, proc.getFamille (t));
        proc.setCourbe (t, c, f, proc.getMembre (t), proc.getReglage (t));
        PluginProcessor::Seed s;
        s.courbe = c;
        s.famille = f;
        s.reglage = proc.getReglage (t);
        s.nom = nom;
        proc.setSeed (t, s);
        return juce::String::fromUTF8 ("Courbe chargée dans la courbe ") + juce::String (t + 1) + " : " + nom;
    }
    if (p.format == bi::format::faisceau)
    {
        const auto cs = bi::lireFaisceau (p.contenu);
        if (cs.empty())
            return juce::String::fromUTF8 ("Faisceau vide : rien n'a changé.");
        proc.noterPourAnnuler();
        int n = 0;
        for (size_t k = 0; k < cs.size() && (int) k < nombreOnglets; ++k)
        {
            droz::courbes::Courbe c;
            double longueur = 0;
            std::string famille;
            if (! bi::lireCourbe (cs[k], c, longueur, &famille))
                continue;
            const int o = (int) k;
            while (proc.getNbCourbes() <= o && proc.ajouterCourbe() >= 0) {}
            if (proc.getNbCourbes() <= o)
                break;
            const int f = familleDepuisNom (famille, proc.getFamille (o));
            proc.setCourbe (o, c, f, proc.getMembre (o), proc.getReglage (o));
            PluginProcessor::Seed s;
            s.courbe = c;
            s.famille = f;
            s.reglage = proc.getReglage (o);
            s.nom = nom;
            proc.setSeed (o, s);
            ++n;
        }
        return juce::String (n) + juce::String::fromUTF8 (" courbes chargées : ") + nom;
    }
    if (p.format == formatEvolution)
    {
        proc.noterPourAnnuler();
        droz::ui::presets::appliquerParams (proc.apvts, p.contenu);
        return juce::String::fromUTF8 ("Réglages d'évolution : ") + nom;
    }
    if (p.format == formatChaine)
    {
        const auto arbre = juce::ValueTree::fromXml (juce::String::fromUTF8 (p.contenu.c_str()));
        if (! arbre.isValid())
            return juce::String::fromUTF8 ("Chaîne illisible : rien n'a changé.");
        proc.hote.depuisArbre (arbre);
        return juce::String::fromUTF8 ("Chaîne chargée : ") + nom;
    }
    if (p.format == formatUsine)
    {
        const int i = droz::ui::presets::valeur (p.contenu, "usine").getIntValue();
        proc.chargerEnsembleUsine (i);
        proc.programmeCourant = i;
        return juce::String::fromUTF8 ("Ensemble : ") + proc.getNomEnsemble() + juce::String::fromUTF8 (". Ctrl+Z pour revenir en arrière.");
    }
    if (p.format == formatEnsemble)
    {
        const auto k = bi::lireKit (p.contenu);
        const auto xml = juce::XmlDocument::parse (juce::String::fromUTF8 (k.plugin.c_str()));
        if (xml == nullptr || ! xml->hasTagName (proc.apvts.state.getType()))
            return juce::String::fromUTF8 ("Ensemble illisible : rien n'a changé.");
        proc.chargerEnsemble (juce::ValueTree::fromXml (*xml), nom);
        const auto kits = mesKits();
        for (size_t i = 0; i < kits.size(); ++i)
            if (kits[i].id == p.id)
                proc.programmeCourant = juce::jmin (PluginProcessor::nombreProgrammes - 1,
                                                    PluginProcessor::nomsEnsemblesUsine().size() + (int) i);
        return juce::String::fromUTF8 ("Ensemble : ") + nom + juce::String::fromUTF8 (". Ctrl+Z pour revenir en arrière.");
    }
    return juce::String::fromUTF8 ("Biocycles ne sait pas lire ce preset.");
}

inline droz::ui::Bibliotheque::Client client (PluginProcessor& proc, std::function<void (const juce::String&)> message)
{
    droz::ui::Bibliotheque::Client c;
    c.plugin = plugin;
    c.formatsLus = { bi::format::courbe, bi::format::faisceau, formatEvolution, formatChaine, formatUsine, formatEnsemble };
    c.sousCatsEcrites = { bi::sc::courbe, bi::sc::faisceau, bi::sc::evolution, bi::sc::fiche, bi::sc::kit };
    c.fabriquer = [&proc] (const std::string& sc) { return fabriquer (proc, sc); };
    c.charger = [&proc, message] (const bi::Preset& p) {
        const auto m = charger (proc, p);
        if (message)
            message (m);
    };
    // Pre-ecoute : formes, evolution et kits ; une chaine hebergee (Sons) ne se pre-ecoute pas (trop lourde a recharger)
    c.preecouter = droz::ui::presets::preecoute (proc, [&proc] (const bi::Preset& p) {
        if (p.type != bi::Type::sons)
            charger (proc, p);
    });
    return c;
}
} // namespace biocycles_presets
