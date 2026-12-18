// Drum Sequencer et la bibliotheque de presets commune (docs/BIBLIOTHEQUE.md) : ce que le navigateur sait faire.
//   Motifs  > Rythme      : le pattern complet (pas ecrits, style et styles par groupe, forme, courbes CC), avec les
//                           pas de la partie A a plat (format neutre droz-rythme-1, lisible par les autres plugins)
//   Reglages > Jeu        : energie, variation, swing, humain, fills et variations (types et dosage), evolution, freeze
//   Reglages > Trajectoire : arc, drop (montee, respiration, intensite)
//   Reglages > Regles     : Mes regles
//   Sons    > Fiche son   : les notes et la sortie de hauteur des pistes
//   Kits    : tout a la fois (les presets ci-dessus, cites)
// Fil de l'interface seulement.
#pragma once

#include "PluginProcessor.h"

#include <droz/bibliotheque_ui.h>

namespace ds_presets
{
namespace bi = droz::biblio;

inline constexpr const char* plugin = "drum-sequencer";
inline constexpr const char* formatJeu = "drum-sequencer-jeu-1";
inline constexpr const char* formatTrajectoire = "drum-sequencer-trajectoire-1";
inline constexpr const char* formatRegles = "drum-sequencer-regles-1";
inline constexpr const char* formatSons = "drum-sequencer-sons-1";
inline constexpr const char* formatKit = "drum-sequencer-kit-1";

/** Valeurs du pattern qui sont des reglages (jeu et trajectoire) : les cadenas les separent du motif. */
inline const std::vector<int>& valeursReglages()
{
    static const std::vector<int> v = [] {
        std::vector<int> r = { dds::vEnergie, dds::vVariation, dds::vSwing, dds::vHumain, dds::vFills, dds::vLongueurFill,
                               dds::vDialogue, dds::vTypeFill, dds::vVarChangent, dds::vEvolution, dds::vArc, dds::vArcForme,
                               dds::vArcProfondeur };
        for (int i = 0; i < 4; ++i)
        {
            r.push_back (dds::vVar1 + i);
            r.push_back (dds::vFill1 + i);
        }
        return r;
    }();
    return v;
}

inline std::vector<const char*> idsJeu()
{
    std::vector<const char*> r = { "energie", "variation", "swing", "humain", "fills", "longueur_fill", "dialogue", "type_fill",
                                   "variations_changent", "evolution", "evolution_retour", "freeze_longueur", "dose", "intensite_visee",
                                   "var_1", "var_2", "var_3", "var_4", "fill_1", "fill_2", "fill_3", "fill_4" };
    return r;
}

inline std::vector<const char*> idsTrajectoire()
{
    return { "arc", "arc_forme", "arc_profondeur", "arc_drop", "drop_montee", "drop_respiration", "drop_intensite" };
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
    const auto style = texteParam (proc, "style");
    if (sc == bi::sc::rythme)
    {
        p.type = bi::Type::motifs;
        p.format = bi::format::rythme;
        p.contenu = bi::avecExtension (bi::ecrireRythme (proc.rythmeNeutre()), plugin, proc.presetPattern());
        p.etiquettes = { style.toLowerCase().toStdString(), texteParam (proc, "mesure").toStdString() };
        p.nom = style.toStdString();
        return p;
    }
    if (sc == bi::sc::jeu)
    {
        p.type = bi::Type::reglages;
        p.format = formatJeu;
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, existants (proc, idsJeu()));
        p.nom = ("Jeu " + style).toStdString();
        p.etiquettes = { style.toLowerCase().toStdString() };
        return p;
    }
    if (sc == bi::sc::trajectoire)
    {
        p.type = bi::Type::reglages;
        p.format = formatTrajectoire;
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, existants (proc, idsTrajectoire()));
        p.nom = ("Arc " + texteParam (proc, "arc") + ", drop " + texteParam (proc, "drop_intensite")).toStdString();
        return p;
    }
    if (sc == bi::sc::regles)
    {
        p.type = bi::Type::reglages;
        p.format = formatRegles;
        p.contenu = "regles=" + std::to_string (proc.mesRegles()) + "\n";
        p.nom = "Mes r\xc3\xa8gles";
        return p;
    }
    if (sc == bi::sc::fiche)
    {
        p.type = bi::Type::sons;
        p.format = formatSons;
        p.contenu = proc.presetSons();
        p.nom = "Notes des pistes";
        p.etiquettes = { "notes" };
        return p;
    }
    if (sc == bi::sc::kit)
    {
        // Un kit enregistre les quatre briques, puis les cite.
        bi::Kit k;
        for (const auto* s : { bi::sc::rythme, bi::sc::jeu, bi::sc::trajectoire, bi::sc::fiche })
            if (auto b = fabriquer (proc, s))
            {
                b->nom = style.toStdString() + " \xc2\xb7 " + (bi::sousCategorie (s) != nullptr ? bi::sousCategorie (s)->nom : "");
                if (bi::enregistrer (*b))
                    k.ids.push_back (b->id);
            }
        p.type = bi::Type::kit;
        p.format = formatKit;
        p.contenu = bi::ecrireKit (k);
        p.nom = style.toStdString();
        p.etiquettes = { style.toLowerCase().toStdString() };
        return p;
    }
    return std::nullopt;
}

inline juce::String charger (PluginProcessor& proc, const bi::Preset& p)
{
    const auto nom = juce::String::fromUTF8 (p.nom.c_str());
    if (p.format == bi::format::rythme)
    {
        const auto blob = bi::lireExtension (p.contenu, plugin);
        if (blob.empty() || ! proc.chargerPresetPattern (blob))
            return juce::String::fromUTF8 ("Ce rythme n'a pas de pattern du Drum Sequencer : rien n'a changé.");
        proc.noterRef (p);
        return juce::String::fromUTF8 ("Pattern : ") + nom;
    }
    if (p.format == formatJeu || p.format == formatTrajectoire)
    {
        droz::ui::presets::appliquerParams (proc.apvts, p.contenu);
        proc.noterRef (p);
        return (p.format == formatJeu ? juce::String ("Jeu : ") : juce::String ("Trajectoire : ")) + nom;
    }
    if (p.format == formatRegles)
    {
        proc.reglerRegles ((uint32_t) droz::ui::presets::valeur (p.contenu, "regles").getLargeIntValue());
        return juce::String::fromUTF8 ("Règles : ") + nom;
    }
    if (p.format == formatSons)
    {
        if (! proc.chargerPresetSons (p.contenu))
            return juce::String::fromUTF8 ("Notes illisibles : rien n'a changé.");
        proc.noterRef (p);
        return juce::String::fromUTF8 ("Notes des pistes : ") + nom;
    }
    if (p.format == formatKit)
    {
        int n = 0;
        for (const auto& id : bi::lireKit (p.contenu).ids)
            if (auto b = bi::trouver (id); b && ! proc.cadenas.bloque (b->type) && b->format != formatKit)
            {
                charger (proc, *b);
                ++n;
            }
        proc.noterRef (p);
        return juce::String::fromUTF8 ("Kit : ") + nom + " (" + juce::String (n) + juce::String::fromUTF8 (" briques)");
    }
    return juce::String::fromUTF8 ("Le Drum Sequencer ne sait pas lire ce preset.");
}

/** Capture du jam : le pattern qui joue part dans "A trier", avec ses etiquettes. */
inline juce::String capturer (PluginProcessor& proc)
{
    auto p = fabriquer (proc, bi::sc::rythme);
    if (! p)
        return {};
    p->etiquettes.push_back ("jam");
    auto c = bi::capturer (p->type, p->sousCat, plugin, p->format, p->contenu, p->etiquettes, p->nom);
    return c ? juce::String::fromUTF8 ("Capturé dans « À trier » : ") + juce::String::fromUTF8 (c->nom.c_str())
             : juce::String::fromUTF8 ("Impossible d'écrire dans la bibliothèque.");
}

inline droz::ui::Bibliotheque::Client client (PluginProcessor& proc, std::function<void (const juce::String&)> message)
{
    droz::ui::Bibliotheque::Client c;
    c.plugin = plugin;
    c.formatsLus = { bi::format::rythme, formatJeu, formatTrajectoire, formatRegles, formatSons, formatKit };
    c.sousCatsEcrites = { bi::sc::rythme, bi::sc::jeu, bi::sc::trajectoire, bi::sc::regles, bi::sc::fiche, bi::sc::kit };
    c.fabriquer = [&proc] (const std::string& sc) { return fabriquer (proc, sc); };
    c.charger = [&proc, message] (const bi::Preset& p) {
        const auto m = charger (proc, p);
        if (message)
            message (m);
    };
    c.cadenasChange = [&proc] (const bi::Cadenas& k) { proc.cadenas = k; };
    return c;
}
} // namespace ds_presets
