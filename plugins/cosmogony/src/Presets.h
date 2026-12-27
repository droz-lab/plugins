// Cosmogony et la bibliotheque de presets commune (docs/BIBLIOTHEQUE.md).
//   Motifs  > Harmonie    : la grille qui joue (degres : lisible par Orbiter et les autres plugins Droz)
//   Reglages > Trajectoire : montee, respiration, intensite, arc, quantification
//   Reglages > Jeu         : energie, groove, styles, effet
// Et "Emporter" : copie dans le dossier de live tous les presets que les plugins Droz y citent.
// Fil de l'interface seulement.
#pragma once

#include "PluginProcessor.h"

#include <droz/bibliotheque_ui.h>
#include <droz/univers.h>

#include <fstream>
#include <sstream>

namespace cosmo_presets
{
namespace bi = droz::biblio;

inline constexpr const char* plugin = "cosmogony";
inline constexpr const char* formatTrajectoire = "cosmogony-trajectoire-1";
inline constexpr const char* formatJeu = "cosmogony-jeu-1";

inline const std::vector<const char*>& idsTrajectoire()
{
    static const std::vector<const char*> ids = { "montee", "respiration", "intensite", "quantification", "arc", "arc_forme",
                                                  "arc_profondeur", "arc_drop", "arc_cible" };
    return ids;
}

inline const std::vector<const char*>& idsJeu()
{
    static const std::vector<const char*> ids = { "energie", "groove", "style_general", "style_ds", "style_compost", "effet" };
    return ids;
}

inline std::vector<const char*> existants (PluginProcessor& proc, const std::vector<const char*>& ids)
{
    std::vector<const char*> r;
    for (auto* id : ids)
        if (proc.apvts.getParameter (id) != nullptr)
            r.push_back (id);
    return r;
}

inline juce::String texteParam (PluginProcessor& proc, const char* id)
{
    if (auto* p = proc.apvts.getParameter (id))
        return p->getCurrentValueAsText();
    return {};
}

inline std::optional<bi::Preset> fabriquer (PluginProcessor& proc, const std::string& sc)
{
    bi::Preset p;
    p.plugin = plugin;
    p.version = JucePlugin_VersionString;
    p.sousCat = sc;
    if (sc == bi::sc::harmonie)
    {
        const int i = juce::jlimit (0, cosmo::nbGrilles - 1, proc.grilleVue.load());
        const auto g = proc.grilles()[(size_t) i];
        std::vector<droz::boson::Accord> v (g.pas.begin(), g.pas.begin() + g.nb);
        p.type = bi::Type::motifs;
        p.format = bi::format::harmonie;
        p.contenu = bi::ecrireHarmonie (v, cosmo::ticksMesure);
        const int mesures = juce::roundToInt (g.longueurMesures());
        p.etiquettes = { std::to_string (mesures) + " mesures", texteParam (proc, "mode").toLowerCase().toStdString() };
        if (auto s = texteParam (proc, "style_general"); s.isNotEmpty() && s != "Aucun")
            p.etiquettes.push_back (s.toLowerCase().toStdString());
        p.nom = ("Grille " + juce::String (i + 1) + " (" + texteParam (proc, "tonique") + " " + texteParam (proc, "mode") + ")").toStdString();
        return p;
    }
    if (sc == bi::sc::trajectoire)
    {
        p.type = bi::Type::reglages;
        p.format = formatTrajectoire;
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, existants (proc, idsTrajectoire()));
        p.nom = ("Arc " + texteParam (proc, "arc") + ", drop " + texteParam (proc, "intensite")).toStdString();
        return p;
    }
    if (sc == bi::sc::jeu)
    {
        p.type = bi::Type::reglages;
        p.format = formatJeu;
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, existants (proc, idsJeu()));
        p.nom = ("Jeu " + texteParam (proc, "style_general")).toStdString();
        return p;
    }
    return std::nullopt;
}

inline juce::String charger (PluginProcessor& proc, const bi::Preset& p)
{
    const auto nom = juce::String::fromUTF8 (p.nom.c_str());
    if (p.format == bi::format::harmonie)
    {
        std::vector<droz::boson::Accord> v;
        if (! bi::lireHarmoniePreset (p, v, cosmo::ticksMesure))
            return juce::String::fromUTF8 ("Grille illisible : rien n'a changé.");
        auto gs = proc.grilles();
        const int i = juce::jlimit (0, cosmo::nbGrilles - 1, proc.grilleVue.load());
        auto& g = gs[(size_t) i];
        g = cosmo::grilleNeuve();
        g.nb = (uint16_t) juce::jmin ((int) v.size(), cosmo::maxPasGrille);
        for (int k = 0; k < g.nb; ++k)
            g.pas[(size_t) k] = v[(size_t) k];
        proc.poserGrilles (gs);
        return juce::String::fromUTF8 ("Grille ") + juce::String (i + 1) + " : " + nom;
    }
    if (p.format == formatTrajectoire || p.format == formatJeu)
    {
        droz::ui::presets::appliquerParams (proc.apvts, p.contenu);
        return (p.format == formatJeu ? juce::String ("Jeu : ") : juce::String ("Trajectoire : ")) + nom;
    }
    return juce::String::fromUTF8 ("Cosmogony ne sait pas lire ce preset.");
}

/** Emporter : lit tous les fichiers du dossier de live (Galaxies, memoires des plugins...), y cherche les presets
    cites (@id) et les copie dans <live>/Bibliotheque. Rend un message. */
inline juce::String emporterLeLive()
{
    std::vector<std::string> ids;
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto live = droz::univers::dossierLive();
    const auto copies = bi::dossierEmporte();
    for (auto it = fs::recursive_directory_iterator (live, fs::directory_options::skip_permission_denied, ec);
         ! ec && it != fs::recursive_directory_iterator(); it.increment (ec))
    {
        if (! it->is_regular_file (ec) || it->path().string().rfind (copies.string(), 0) == 0)
            continue;
        if (it->file_size (ec) > 16 * 1024 * 1024)
            continue;
        std::ifstream f (it->path(), std::ios::binary);
        std::ostringstream s;
        s << f.rdbuf();
        for (auto& id : bi::idsCites (s.str()))
            ids.push_back (id);
    }
    const auto b = bi::emporter (ids);
    juce::String m = juce::String (b.copies) + juce::String::fromUTF8 (" preset(s) emporté(s) dans le live");
    if (! b.manquants.empty())
        m << " (" << (int) b.manquants.size() << juce::String::fromUTF8 (" introuvable(s))");
    return m;
}

inline droz::ui::Bibliotheque::Client client (PluginProcessor& proc, std::function<void (const juce::String&)> message)
{
    droz::ui::Bibliotheque::Client c;
    c.plugin = plugin;
    c.formatsLus = { bi::format::harmonie, formatTrajectoire, formatJeu };
    c.sousCatsEcrites = { bi::sc::harmonie, bi::sc::trajectoire, bi::sc::jeu };
    c.fabriquer = [&proc] (const std::string& sc) { return fabriquer (proc, sc); };
    c.charger = [&proc, message] (const bi::Preset& p) {
        const auto m = charger (proc, p);
        if (message)
            message (m);
    };
    c.preecouter = droz::ui::presets::preecoute (proc, [&proc] (const bi::Preset& p) { charger (proc, p); });
    return c;
}
} // namespace cosmo_presets
