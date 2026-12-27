// Orbiter et la bibliotheque de presets commune (docs/BIBLIOTHEQUE.md) : ce que le navigateur sait faire.
//   Motifs  > Phrase   : l'idee qui joue (en fonctions), son role, les reglages du role et la graine
//   Motifs  > Harmonie : la grille qui joue ; une grille chargee devient la grille d'Orbiter (autonome) jusqu'a Generer
//   Reglages > Role    : les reglages propres au role (ceux qui s'affichent quand on choisit le role)
//   Reglages > Jeu     : jeu, style, vie et son detail, octave, energie, quantification, freeze
//   Sons    > Fiche son : Program Change et CC de selecteur (format neutre droz-fiche-son-1)
//   Kits    : les quatre a la fois (les presets ci-dessus, cites)
// Fil de l'interface seulement.
#pragma once

#include "PluginProcessor.h"

#include <droz/bibliotheque_ui.h>

namespace orbiter_presets
{
namespace bi = droz::biblio;

inline constexpr const char* plugin = "orbiter";
inline constexpr const char* formatRole = "orbiter-role-1";
inline constexpr const char* formatJeu = "orbiter-jeu-1";
inline constexpr const char* formatKit = "orbiter-kit-1";

inline std::vector<const char*> idsRole()
{
    return { "role", "subdivision", "approche", "glide", "nappe_voix", "nappe_ouverture", "nappe_rejeu", "nappe_place", "nappe_evite", "acc_sons",
             "acc_basse", "arp_vitesse", "arp_octaves", "arp_gate", "arp_redemarrage", "mel_forme", "mel_phrase", "mel_ambitus",
             "mel_ornements", "mel_passage", "mel_liees", "contre_place", "contre_contraire", "phrase_plan", "liaisons" };
}

inline std::vector<const char*> idsJeu()
{
    return { "jeu", "moteur", "style", "vie", "octave", "energie_source", "energie_fixe", "quantif", "freeze_mesures", "vie_silences",
             "vie_ornements", "vie_tonales", "vie_rythme", "vie_velocite", "vie_humain", "vie_longueur", "vie_evolution", "vie_memoire" };
}

inline juce::String texteParam (PluginProcessor& proc, const char* id)
{
    if (auto* p = proc.apvts.getParameter (id))
        return p->getCurrentValueAsText();
    return {};
}

inline int valeurParam (PluginProcessor& proc, const char* id)
{
    if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id)))
        return juce::roundToInt (p->convertFrom0to1 (p->getValue()));
    return 0;
}

inline void reglerParam (PluginProcessor& proc, const char* id, float v)
{
    if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

inline bi::FicheSon ficheSon (PluginProcessor& proc)
{
    bi::FicheSon f;
    f.canal = valeurParam (proc, "canal");
    if (valeurParam (proc, "pc") != 0)
    {
        f.msb = valeurParam (proc, "pc_msb");
        f.lsb = valeurParam (proc, "pc_lsb");
        f.programme = valeurParam (proc, "pc_prog") - 1;
    }
    if (valeurParam (proc, "sel") != 0)
    {
        f.ccSelecteur = valeurParam (proc, "sel_cc");
        f.valeurSelecteur = valeurParam (proc, "sel_val");
    }
    return f;
}

inline void chargerFiche (PluginProcessor& proc, const bi::FicheSon& f)
{
    reglerParam (proc, "pc", f.programme >= 0 ? 1.0f : 0.0f);
    if (f.programme >= 0)
    {
        reglerParam (proc, "pc_msb", (float) juce::jmax (0, f.msb));
        reglerParam (proc, "pc_lsb", (float) juce::jmax (0, f.lsb));
        reglerParam (proc, "pc_prog", (float) (f.programme + 1));
    }
    reglerParam (proc, "sel", f.ccSelecteur >= 0 ? 1.0f : 0.0f);
    if (f.ccSelecteur >= 0)
    {
        reglerParam (proc, "sel_cc", (float) f.ccSelecteur);
        reglerParam (proc, "sel_val", (float) f.valeurSelecteur);
    }
}

/** Etiquettes communes (style, role, energie, longueur, ton) d'un preset de la sous-categorie sc. */
inline bi::Auto autoDe (PluginProcessor& proc, const std::string& sc)
{
    bi::Auto a;
    a.role = texteParam (proc, "role").toStdString();
    if (valeurParam (proc, "style") != 0)
        a.style = texteParam (proc, "style").toStdString();
    if (valeurParam (proc, "energie_source") == 2)
        a.energie = (float) proc.apvts.getParameter ("energie_fixe")->getValue();
    const auto ctx = proc.contexteActuel();
    if (sc == bi::sc::phrase || sc == bi::sc::harmonie || sc == bi::sc::kit)
    {
        a.tonique = ctx.tonique;
        a.masque = ctx.masque;
        int seiziemes = 0;
        if (sc == bi::sc::harmonie)
            for (const auto& x : ctx.grille)
                seiziemes += x.duree;
        else
            seiziemes = proc.phraseNeutre().longueur;
        a.mesures = juce::jmax (1, juce::roundToInt (seiziemes / 16.0));
    }
    if (sc == bi::sc::harmonie)
        a.role.clear();
    return a;
}

inline std::optional<bi::Preset> fabriquer (PluginProcessor& proc, const std::string& sc)
{
    bi::Preset p;
    p.plugin = plugin;
    p.version = JucePlugin_VersionString;
    p.sousCat = sc;
    const auto role = texteParam (proc, "role");
    const auto style = valeurParam (proc, "style") == 0 ? juce::String() : texteParam (proc, "style"); // 0 : suit le live
    if (sc == bi::sc::phrase)
    {
        p.type = bi::Type::motifs;
        p.format = bi::format::phrase;
        p.contenu = proc.presetPhrase();
        if (p.contenu.empty())
            return std::nullopt;
        p.nom = (role + " " + style).trim().toStdString();
        bi::etiqueterAuto (p, autoDe (proc, sc));
        return p;
    }
    if (sc == bi::sc::harmonie)
    {
        const auto g = proc.grilleActuelle();
        if (g.empty())
            return std::nullopt;
        int seiziemes = 0;
        for (const auto& a : g)
            seiziemes += a.duree;
        p.type = bi::Type::motifs;
        p.format = bi::format::harmonie;
        p.contenu = bi::ecrireHarmonie (g);
        const int mesures = juce::jmax (1, juce::roundToInt (seiziemes / 16.0));
        p.nom = ("Grille Orbiter " + juce::String (mesures) + " mesures").toStdString();
        bi::etiqueterAuto (p, autoDe (proc, sc));
        return p;
    }
    if (sc == bi::sc::harmonie)
    {
        const auto g = proc.grilleActuelle();
        if (g.empty())
            return std::nullopt;
        int seiziemes = 0;
        for (const auto& a : g)
            seiziemes += a.duree;
        p.type = bi::Type::motifs;
        p.format = bi::format::harmonie;
        p.contenu = bi::ecrireHarmonie (g);
        const int mesures = juce::jmax (1, juce::roundToInt (seiziemes / 16.0));
        p.nom = ("Grille Orbiter " + juce::String (mesures) + " mesures").toStdString();
        p.etiquettes = { std::to_string (mesures) + " mesures", texteParam (proc, "grille_gamme").toLowerCase().toStdString() };
        return p;
    }
    if (sc == bi::sc::role)
    {
        p.type = bi::Type::reglages;
        p.format = formatRole;
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, idsRole());
        p.nom = role.toStdString();
        bi::etiqueterAuto (p, autoDe (proc, sc));
        return p;
    }
    if (sc == bi::sc::jeu)
    {
        p.type = bi::Type::reglages;
        p.format = formatJeu;
        p.contenu = droz::ui::presets::ecrireParams (proc.apvts, idsJeu());
        p.nom = ("Jeu " + texteParam (proc, "jeu")).toStdString();
        bi::etiqueterAuto (p, autoDe (proc, sc));
        return p;
    }
    if (sc == bi::sc::fiche)
    {
        p.type = bi::Type::sons;
        p.format = bi::format::fiche;
        p.contenu = bi::ecrireFiche (ficheSon (proc));
        p.nom = ("Son " + role).toStdString();
        bi::etiqueterAuto (p, autoDe (proc, sc));
        return p;
    }
    if (sc == bi::sc::kit)
    {
        bi::Kit k;
        for (const auto* s : { bi::sc::phrase, bi::sc::role, bi::sc::jeu, bi::sc::fiche })
            if (auto b = fabriquer (proc, s))
            {
                b->nom = (role + " " + style).trim().toStdString() + " \xc2\xb7 " + (bi::sousCategorie (s) != nullptr ? bi::sousCategorie (s)->nom : "");
                if (bi::enregistrer (*b))
                    k.ids.push_back (b->id);
            }
        p.type = bi::Type::kit;
        p.format = formatKit;
        p.contenu = bi::ecrireKit (k);
        p.nom = (role + " " + style).trim().toStdString();
        bi::etiqueterAuto (p, autoDe (proc, sc));
        return p;
    }
    return std::nullopt;
}

inline juce::String charger (PluginProcessor& proc, const bi::Preset& p)
{
    const auto nom = juce::String::fromUTF8 (p.nom.c_str());
    if (p.format == bi::format::phrase)
    {
        if (! proc.chargerPresetPhrase (p.contenu))
            return juce::String::fromUTF8 ("Cette phrase n'a pas d'idée d'Orbiter : rien n'a changé.");
        return juce::String::fromUTF8 ("Phrase : ") + nom;
    }
    if (p.format == bi::format::harmonie)
    {
        std::vector<droz::boson::Accord> g;
        if (! bi::lireHarmoniePreset (p, g) || ! proc.chargerGrille (g))
            return juce::String::fromUTF8 ("Grille illisible : rien n'a changé.");
        return juce::String::fromUTF8 ("Grille d'Orbiter : ") + nom + juce::String::fromUTF8 (" (Générer revient au générateur)");
    }
    if (p.format == formatRole || p.format == formatJeu)
    {
        droz::ui::presets::appliquerParams (proc.apvts, p.contenu);
        return (p.format == formatRole ? juce::String::fromUTF8 ("Rôle : ") : juce::String ("Jeu : ")) + nom;
    }
    if (p.format == bi::format::fiche)
    {
        bi::FicheSon f;
        if (! bi::lireFiche (p.contenu, f))
            return juce::String::fromUTF8 ("Fiche son illisible : rien n'a changé.");
        chargerFiche (proc, f);
        return juce::String::fromUTF8 ("Son : ") + nom;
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
        return juce::String::fromUTF8 ("Kit : ") + nom + " (" + juce::String (n) + juce::String::fromUTF8 (" briques)");
    }
    return juce::String::fromUTF8 ("Orbiter ne sait pas lire ce preset.");
}

/** Capture du jam : la phrase qui joue part dans "A trier", avec ses etiquettes. */
inline juce::String capturer (PluginProcessor& proc)
{
    auto p = fabriquer (proc, bi::sc::phrase);
    if (! p)
        return juce::String::fromUTF8 ("Rien à capturer : l'idée n'est pas encore écrite.");
    p->etiquettes.push_back ("jam");
    auto c = bi::capturer (p->type, p->sousCat, plugin, p->format, p->contenu, p->etiquettes, p->nom);
    return c ? juce::String::fromUTF8 ("Capturé dans « À trier » : ") + juce::String::fromUTF8 (c->nom.c_str())
             : juce::String::fromUTF8 ("Impossible d'écrire dans la bibliothèque.");
}

/** Range la phrase qui joue dans la case i de la banque, et aussi dans la bibliotheque (Mes presets > Phrase). */
inline juce::String rangerPattern (PluginProcessor& proc, int i)
{
    auto p = fabriquer (proc, bi::sc::phrase);
    if (! p)
        return juce::String::fromUTF8 ("Rien à ranger : l'idée n'est pas encore écrite.");
    p->nom += " " + std::to_string (i + 1);
    proc.rangerPattern (i, juce::String::fromUTF8 (p->nom.c_str()));
    bi::enregistrer (*p);
    return juce::String::fromUTF8 ("Pattern ") + juce::String (i + 1) + juce::String::fromUTF8 (" rangé (aussi dans la bibliothèque).");
}

inline droz::ui::Bibliotheque::Client client (PluginProcessor& proc, std::function<void (const juce::String&)> message)
{
    droz::ui::Bibliotheque::Client c;
    c.plugin = plugin;
    c.formatsLus = { bi::format::phrase, bi::format::harmonie, formatRole, formatJeu, bi::format::fiche, formatKit };
    c.sousCatsEcrites = { bi::sc::phrase, bi::sc::harmonie, bi::sc::role, bi::sc::jeu, bi::sc::fiche, bi::sc::kit };
    c.fabriquer = [&proc] (const std::string& sc) { return fabriquer (proc, sc); };
    c.charger = [&proc, message] (const bi::Preset& p) {
        const auto m = charger (proc, p);
        if (message)
            message (m);
    };
    c.preecouter = droz::ui::presets::preecoute (proc, [&proc] (const bi::Preset& p) { charger (proc, p); });
    c.cadenasChange = [&proc] (const bi::Cadenas& k) { proc.cadenas = k; };
    c.contexte = [&proc] { return proc.contexteActuel(); };
    return c;
}
} // namespace orbiter_presets
