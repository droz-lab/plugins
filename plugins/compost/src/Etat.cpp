// Etat de Compost : ecriture et lecture tolerante, conversion des anciens formats (version_etat, voir
// ProcesseurCommun.h). Sorti de PluginProcessor.cpp a l'etape AA, sans changement de comportement.
#include "ProcesseurCommun.h"
#include "Macros.h"
#include "Savoir.h"

#include <cmath>
#include <cstring>
#include <string>

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Le verrou des emplacements d'abord : une sauvegarde depuis un autre fil voit les emplacements et les parametres
    // du meme instant. Pendant qu'un emplacement est remis, celui-ci fait foi (au rechargement, il est rappele).
    const juce::ScopedLock verrou (verrouEmplacements);
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    for (const char* type : { "CASES", "CHOIX", "EMPLACEMENTS", "MACROS" })
        state.removeChild (state.getChildWithName (type), nullptr);
    state.appendChild (macros->ecrire(), nullptr); // etape XM : pages, assignations, tirages du de

    const auto ecrireCases = [] (juce::ValueTree& arbre, const compost_plugin::CasesSaisies& c)
    {
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            const auto& texte = c[static_cast<size_t> (i)];
            arbre.setProperty ("c" + juce::String (i),
                               juce::String::fromUTF8 (texte.data(), static_cast<int> (::strnlen (texte.data(), texte.size()))), nullptr);
        }
    };
    // La progression choisie (etape G) : ses accords, si elle vaut pour les reglages qu'on sauve ; au rechargement, son
    // contexte est celui des reglages relus. Sinon rien : le chef choisira au rang.
    const auto ecrireChoix = [] (juce::ValueTree& arbre, const compost_plugin::Choix& c, const compost_plugin::Reglages& r)
    {
        const bool vaut = (c.rempli || c.heritage) && c.contexte == compost_plugin::contexteDe (r);
        arbre.setProperty ("choix", ! vaut ? 0 : (c.heritage ? 2 : 1), nullptr);
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
            arbre.setProperty ("x" + juce::String (i),
                               vaut && c.rempli && ! c.heritage ? juce::String::fromUTF8 (compost_plugin::accordDuChoix (c, i).c_str())
                                                                : juce::String(),
                               nullptr);
    };
    // Etape Y : duree et motif de chaque case ("d" et "m", 0 = comme la progression, comme le role).
    const auto ecrireParCase = [] (juce::ValueTree& arbre, const compost_plugin::ParCase& c)
    {
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            arbre.setProperty ("d" + juce::String (i), static_cast<int> (c.duree[static_cast<size_t> (i)]), nullptr);
            arbre.setProperty ("m" + juce::String (i), static_cast<int> (c.motif[static_cast<size_t> (i)]), nullptr);
            // Etape Z : notes imposees ("n" : hauteurs MIDI des quatre voix, 0 = libre ; "ns" : l'accord sur lequel).
            if (c.notesImposees (i))
            {
                juce::String n;
                for (int v = 0; v < compost_plugin::voixTable; ++v)
                    n << (v > 0 ? "," : "") << static_cast<int> (c.note[static_cast<size_t> (i)][static_cast<size_t> (v)]);
                arbre.setProperty ("n" + juce::String (i), n, nullptr);
                arbre.setProperty ("ns" + juce::String (i), juce::String::fromUTF8 (c.noteSur[static_cast<size_t> (i)].data()), nullptr);
            }
        }
    };
    // Etape BE : les lignes retouchees, "rt0" a "rt5" (rang de retouche) : "cases|debut fin hauteur force;..." (dates en
    // cases de la table). Absentes : aucune.
    const auto ecrireRetouches = [] (juce::ValueTree& arbre, const compost_plugin::Retouches& rt)
    {
        for (int k = 0; k < compost_plugin::rolesRetouche; ++k)
        {
            const auto& l = rt.lignes[static_cast<size_t> (k)];
            const auto nom = "rt" + juce::String (k);
            if (l.n <= 0)
            {
                arbre.removeProperty (nom, nullptr);
                continue;
            }
            juce::String t;
            t << static_cast<int> (l.cases) << "|";
            for (int i = 0; i < juce::jlimit (0, compost_plugin::notesRetoucheMax, static_cast<int> (l.n)); ++i)
            {
                const auto& n = l.notes[static_cast<size_t> (i)];
                t << (i > 0 ? ";" : "") << juce::String (n.debut, 5) << " " << juce::String (n.fin, 5) << " "
                  << static_cast<int> (n.hauteur) << " " << static_cast<int> (n.force);
            }
            arbre.setProperty (nom, t, nullptr);
        }
    };
    juce::ValueTree casesArbre ("CASES");
    ecrireCases (casesArbre, casesSaisies());
    ecrireParCase (casesArbre, parCasesCourantes());
    ecrireRetouches (casesArbre, retouchesCourantes());
    state.appendChild (casesArbre, nullptr);
    {
        juce::ValueTree choixArbre ("CHOIX");
        auto r = reglagesParametres();
        r.cases = casesSaisies();
        ecrireChoix (choixArbre, choixCourant(), r);
        state.appendChild (choixArbre, nullptr);
    }
    {
        if (courant >= 0 && ! enApplication.load() && ! rappeler)
            emplacements[courant] = releve();
        juce::ValueTree tous ("EMPLACEMENTS");
        tous.setProperty ("courant", courant, nullptr);
        for (int k = 0; k < nbEmplacements; ++k)
        {
            juce::ValueTree e ("EMPLACEMENT");
            e.setProperty ("rempli", emplacements[k].rempli, nullptr);
            if (emplacements[k].rempli)
            {
                for (int r = 0; r < nbReglagesEmplacement; ++r)
                    e.setProperty (idsEmplacement[r], emplacements[k].valeurs[r], nullptr);
                ecrireCases (e, emplacements[k].cases);
                ecrireParCase (e, emplacements[k].parCase);
                ecrireRetouches (e, emplacements[k].retouches);
                int tp = -1, gp = -1, kp = 0; // etape AI : le ton principal des emplacements
                if (! principalRange (juce::roundToInt (pForme->load()), tp, gp, &kp))
                    tp = gp = -1;
                ecrireChoix (e, emplacements[k].choix,
                             reglagesDe (emplacements[k], partieDeLEmplacement (juce::roundToInt (pForme->load()), k), tp, gp, k == kp));
            }
            tous.appendChild (e, nullptr);
        }
        state.appendChild (tous, nullptr);
    }
    state.setProperty ("role_fenetre", roleFenetre.load(), nullptr); // 0.10.0 : absent ou -1 = le role vient de l'hote
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("filtre_style", filtreStyle.load(), nullptr);
    state.setProperty ("portees", portees.load(), nullptr); // etape W : les portees posees (bit r = role r)
    state.setProperty ("partition_papier", partitionPapier.load(), nullptr); // etape BA2 : fond de la partition
    state.setProperty ("morceau_replie", morceauReplie.load(), nullptr); // etape BA3 : ligne Morceau repliee
    state.setProperty ("zoom_partition_h", zoomH.load(), nullptr); // etape CB : zoom de la partition
    state.setProperty ("port_nom", portVirtuel.nomChoisi(), nullptr); // etape J : le port choisi, par son nom
    state.setProperty ("osc_actif", oscActif.load(), nullptr);      // etape BG : la sortie OSC (coupee par defaut)
    state.setProperty ("osc_adresse", osc.adresse(), nullptr);      // et son adresse "hote:port"
    if (nomPresetCourant.isNotEmpty()) // etape BF : le dernier preset rappele ou sauve (une vue ; sous verrouEmplacements)
        state.setProperty ("preset_nom", nomPresetCourant, nullptr);
    else
        state.removeProperty ("preset_nom", nullptr);
    ecrireSousPresets (state); // etape CD : cadenas, suite des parties changee, references des voix
    if (idPrincipal.isNotEmpty()) // etape CE2 : le preset principal pose (son identifiant stable)
        state.setProperty ("principal", idPrincipal, nullptr);
    else
        state.removeProperty ("principal", nullptr);
    juce::StringArray jeux; // lien avec Humus : le jeu de sons de chaque role (un role a cadenas garde le sien)
    for (const auto& j : jeuxSons)
        jeux.add (juce::String (j.load()));
    state.setProperty ("jeux_sons", jeux.joinIntoString (","), nullptr);
    juce::StringArray sons; // variantes par genre : celle de chaque role
    for (const auto& v : variantesSons)
        sons.add (juce::String (v.load()));
    state.setProperty ("variantes_sons", sons.joinIntoString (","), nullptr);
    // Par son identifiant de regle (stable), pas par son rang dans le menu (qui peut grandir).
    if (const int f = filtreFamille.load(); f >= 0 && f < compost::nbFamilles)
        state.setProperty ("filtre_famille", juce::String (compost::familles()[static_cast<size_t> (f)].id), nullptr);
    else
        state.removeProperty ("filtre_famille", nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    const compost_plugin::Macros::Interne interne (*macros); // ce que l'etat ecrit n'est pas un geste de l'hote
    const auto macrosLues = state.getChildWithName ("MACROS");
    state.removeChild (macrosLues, nullptr);
    chargement = true; // la minuterie ne touche plus aux emplacements ni aux parametres jusqu'a la fin
    // Etat d'avant la version 2 : quatre roles (Basse, Accords, Arpege, Melodie). Arpege et Melodie deviennent Accords.
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 2)
        for (auto enfant : state)
            if (enfant.getProperty ("id").toString() == "role" && static_cast<double> (enfant.getProperty ("value", 0.0)) >= 1.5)
                enfant.setProperty ("value", 1.0, nullptr);
    // Etat d'avant la version 4 (0.0.7) : "rythme" devient "duree_accord" (Deux par mesure : 1/2 mesure, ce qu'il
    // jouait), dans les parametres et dans chaque emplacement ; le motif reste au plaque (valeur par defaut).
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 4)
    {
        const auto duree = [] (const juce::var& rythme)
        {
            const double r = rythme.isVoid() ? 0.0 : static_cast<double> (rythme);
            return std::isfinite (r) && r >= 0.5 ? 2 : 1; // numerotation d'avant l'etat 10 (1/2 mesure : 2), convertie plus bas
        };
        if (! state.getChildWithProperty ("id", "duree_accord").isValid())
        {
            const auto ancien = state.getChildWithProperty ("id", "rythme");
            juce::ValueTree enfant ("PARAM");
            enfant.setProperty ("id", "duree_accord", nullptr);
            enfant.setProperty ("value", duree (ancien.isValid() ? ancien.getProperty ("value") : juce::var()), nullptr);
            state.appendChild (enfant, nullptr);
        }
        auto anciens = state.getChildWithName ("EMPLACEMENTS");
        for (int k = 0; k < anciens.getNumChildren(); ++k)
        {
            auto e = anciens.getChild (k);
            if (! e.hasProperty ("duree_accord"))
                e.setProperty ("duree_accord", duree (e.getProperty ("rythme")), nullptr);
        }
    }
    // Etat d'avant la version 6 (0.0.11) : le reglage "style" devient les poids des styles, dans les parametres et dans
    // chaque emplacement (compost_plugin::poidsDuStyleAncien). Un poids deja la (etat retouche a la main) est garde.
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 6)
    {
        const auto styleDe = [] (const juce::var& v)
        {
            const double x = v.isVoid() ? 1.0 : static_cast<double> (v);
            return std::isfinite (x) ? juce::jlimit (0, compost_plugin::nbStyles - 1, juce::roundToInt (x)) : 1;
        };
        const auto ancien = state.getChildWithProperty ("id", "style");
        const auto poids = compost_plugin::poidsDuStyleAncien (styleDe (ancien.isValid() ? ancien.getProperty ("value") : juce::var()));
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            if (! state.getChildWithProperty ("id", compost_plugin::idsPoids[k]).isValid())
            {
                juce::ValueTree enfant ("PARAM");
                enfant.setProperty ("id", compost_plugin::idsPoids[k], nullptr);
                enfant.setProperty ("value", static_cast<double> (poids[static_cast<size_t> (k)]) / 100.0, nullptr);
                state.appendChild (enfant, nullptr);
            }
        auto anciens = state.getChildWithName ("EMPLACEMENTS");
        for (int k = 0; k < anciens.getNumChildren(); ++k)
        {
            auto e = anciens.getChild (k);
            const auto p = compost_plugin::poidsDuStyleAncien (styleDe (e.getProperty ("style")));
            for (int j = 0; j < compost_plugin::nbStylesPeses; ++j)
                if (! e.hasProperty (compost_plugin::idsPoids[j]))
                    e.setProperty (compost_plugin::idsPoids[j], static_cast<double> (p[static_cast<size_t> (j)]) / 100.0, nullptr);
        }
    }
    // Etat d'avant la version 7 (etape N) : "partie" n'existe pas ; elle prend la valeur de "role" (Basse ou Accords),
    // le role que la piste jouait.
    if (! state.getChildWithProperty ("id", "partie").isValid())
    {
        const auto ancien = state.getChildWithProperty ("id", "role");
        const double v = ancien.isValid() ? static_cast<double> (ancien.getProperty ("value", 1.0)) : 1.0;
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "partie", nullptr);
        enfant.setProperty ("value", std::isfinite (v) && v < 0.5 ? 0.0 : 1.0, nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etat d'avant l'etape W (0.1.x) : pas de "redemarrage". Il prend Mesure, ce que jouaient ces versions (le defaut
    // Instantane ne vaut que pour une instance neuve) : un Set 0.1.x rouvert sonne pareil.
    if (! state.getChildWithProperty ("id", "redemarrage").isValid())
    {
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "redemarrage", nullptr);
        enfant.setProperty ("value", static_cast<double> (redemarrageMesure), nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etat d'avant l'etape WB : pas de "communes_basse". La basse suivait "communes" : elle garde sa valeur (Tenues si
    // l'etat est d'avant 0.0.3), le defaut Rejouees ne vaut que pour une instance neuve.
    if (! state.getChildWithProperty ("id", "communes_basse").isValid())
    {
        const auto ancien = state.getChildWithProperty ("id", "communes");
        const double v = ancien.isValid() ? static_cast<double> (ancien.getProperty ("value", 0.0)) : 0.0;
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "communes_basse", nullptr);
        enfant.setProperty ("value", std::isfinite (v) && v >= 0.5 ? 1.0 : 0.0, nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etat d'avant la version 9 (etape ZM) : "melodie_densite" valait Blanches, Noires, Croches ; Rondes est venue en
    // tete. La valeur monte d'un cran : la meme densite.
    const bool avantRondes = static_cast<int> (state.getProperty ("version_etat", 1)) < 9;
    if (avantRondes)
        if (auto densite = state.getChildWithProperty ("id", "melodie_densite"); densite.isValid())
            if (const auto v = static_cast<double> (densite.getProperty ("value", 2.0)); std::isfinite (v))
                densite.setProperty ("value", juce::jlimit (0.0, 3.0, std::round (v) + 1.0), nullptr);
    // Etat d'avant la version 10 (etape AA) : "duree_accord" reordonne ; 2 mesures et 1/2 mesure echangees.
    const bool avantDureesOrdonnees = static_cast<int> (state.getProperty ("version_etat", 1)) < 10;
    if (avantDureesOrdonnees)
        if (auto duree = state.getChildWithProperty ("id", "duree_accord"); duree.isValid())
            duree.setProperty ("value", dureeVersEtat10 (static_cast<float> (static_cast<double> (duree.getProperty ("value", 3.0)))), nullptr);
    // Absent avant l'etape W : toutes les portees posees.
    portees = static_cast<int> (state.getProperty ("portees", (1 << compost_plugin::nbRoles) - 1)) & ((1 << compost_plugin::nbRoles) - 1);
    partitionPapier = static_cast<bool> (state.getProperty ("partition_papier", false)); // etape BA2 : absent ou illisible = Noir
    morceauReplie = static_cast<bool> (state.getProperty ("morceau_replie", false)); // etape BA3 : absent = depliee
    // Etape CB : absent, illisible ou hors bornes = 1 (la partition ajustee a la fenetre).
    const auto zoomLu = [&] (const char* nom)
    {
        const auto v = static_cast<double> (state.getProperty (nom, 1.0));
        return std::isfinite (v) ? static_cast<float> (juce::jlimit (1.0, static_cast<double> (PluginProcessor::zoomMax), v)) : 1.0f;
    };
    zoomH = zoomLu ("zoom_partition_h");
    if (portees.load() == 0) // illisible ou retouche : jamais aucune portee (on ne pourrait plus en remettre)
        portees = (1 << compost_plugin::nbRoles) - 1;
    // Etape AN : un etat d'avant la nappe (sans "muet_nappe") n'a pas sa portee (muette plus bas, avant replaceState).
    if (! state.getChildWithProperty ("id", "muet_nappe").isValid())
        portees = portees.load() & ~(1 << compost_plugin::partieNappe);
    // Etape AO : de meme pour le contrechant (sans "muet_contrechant").
    if (! state.getChildWithProperty ("id", "muet_contrechant").isValid())
        portees = portees.load() & ~(1 << compost_plugin::partieContrechant);
    // Etape CF : de meme pour les FX (sans "muet_fx").
    if (! state.getChildWithProperty ("id", "muet_fx").isValid())
        portees = portees.load() & ~(1 << compost_plugin::partieFx);
    filtreStyle = juce::jlimit (-1, compost_plugin::nbStylesPeses - 1, static_cast<int> (state.getProperty ("filtre_style", -1)));
    // Absent avant 0.0.12 : toutes les familles (lecture tolerante, pas de changement de version d'etat).
    filtreFamille = compost::familleDe (state.getProperty ("filtre_famille", {}).toString().toStdString()); // inconnue : -1, toutes
    // Absent avant 0.0.13 : aucun port (l'option reste coupee par son parametre, absent aussi).
    portVirtuel.choisir (state.getProperty ("port_nom", {}).toString().substring (0, 200));
    // Etape BG : absents avant 0.1.42 : OSC coupe, adresse par defaut. Une adresse illisible garde celle par defaut.
    oscActif = static_cast<bool> (state.getProperty ("osc_actif", false));
    if (! osc.choisir (state.getProperty ("osc_adresse", SortieOsc::adresseDefaut).toString().substring (0, 300)))
        osc.choisir (SortieOsc::adresseDefaut);
    nommerPresetCourant (state.getProperty ("preset_nom", {}).toString()); // etape BF : absent = aucun
    nommerPrincipal (state.getProperty ("principal", {}).toString()); // etape CE2 : absent ou inconnu = aucun
    // Lien avec Humus : absent (avant 0.1.52) ou illisible = celui du preset principal pour tous les roles
    // (aucun preset : aucun numero).
    if (const auto lus = juce::StringArray::fromTokens (state.getProperty ("jeux_sons", {}).toString(), ",", {});
        lus.size() == compost_plugin::nbRoles)
    {
        for (int k = 0; k < lus.size(); ++k)
            jeuxSons[static_cast<size_t> (k)] = juce::jlimit (0, 127, lus[k].getIntValue());
    }
    else if (principalCourant().isEmpty())
        for (auto& j : jeuxSons)
            j = 0;
    const auto sons = juce::StringArray::fromTokens (state.getProperty ("variantes_sons", {}).toString(), ",", {}); // absent : d'origine
    for (int k = 0; k < compost_plugin::nbRoles; ++k)
        variantesSons[static_cast<size_t> (k)] = sons.size() == compost_plugin::nbRoles ? juce::jlimit (0, 127, sons[k].getIntValue()) : 0;
    // Etape R : la page se met a l'echelle ; l'editeur ramene une taille d'avant 0.1.6 (autre rapport) a 100 %
    // (PluginEditor::tailleDepart). Ici, seulement des bornes de bon sens.
    editorWidth = juce::jlimit (400, 3200, static_cast<int> (state.getProperty ("largeur", 1360)));
    editorHeight = juce::jlimit (300, 1800, static_cast<int> (state.getProperty ("hauteur", 765)));
    // Etape AE : un etat d'avant l'energie des parties garde le calcul d'avant (Sans), lui et ses emplacements (un
    // emplacement sans la valeur prend celle de l'etat).
    if (! state.getChildWithProperty ("id", "energie_partie").isValid())
    {
        juce::ValueTree enfant ("PARAM");
        enfant.setProperty ("id", "energie_partie", nullptr);
        enfant.setProperty ("value", compost_plugin::energieSans, nullptr);
        state.appendChild (enfant, nullptr);
    }
    // Etape AN : un etat d'avant la nappe (sans "muet_nappe") la garde muette et sans portee (son "portees" n'a pas son
    // bit) : un Set ouvert ne se met pas a jouer une nappe au canal 5 en "Tous les roles". "+ Ajouter un role" la pose.
    if (! state.getChildWithProperty ("id", "muet_nappe").isValid())
    {
        juce::ValueTree v ("PARAM");
        v.setProperty ("id", "muet_nappe", nullptr);
        v.setProperty ("value", 1.0, nullptr);
        state.appendChild (v, nullptr);
    }
    // Etape AO : un etat d'avant le contrechant le garde muet et sans portee, comme la nappe.
    if (! state.getChildWithProperty ("id", "muet_contrechant").isValid())
    {
        juce::ValueTree v ("PARAM");
        v.setProperty ("id", "muet_contrechant", nullptr);
        v.setProperty ("value", 1.0, nullptr);
        state.appendChild (v, nullptr);
    }
    // Etape CF : un etat d'avant les FX les garde muets et sans portee (un Set ouvert ne se met pas a jouer au canal 8).
    if (! state.getChildWithProperty ("id", "muet_fx").isValid())
    {
        juce::ValueTree v ("PARAM");
        v.setProperty ("id", "muet_fx", nullptr);
        v.setProperty ("value", 1.0, nullptr);
        state.appendChild (v, nullptr);
    }
    // Tolerance : un parametre absent de l'etat (etat d'avant son arrivee) reprend sa valeur par defaut, pas la valeur
    // courante de l'instance.
    for (auto* parametre : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parametre))
            if (! state.getChildWithProperty ("id", p->getParameterID()).isValid())
            {
                juce::ValueTree enfant ("PARAM");
                enfant.setProperty ("id", p->getParameterID(), nullptr);
                enfant.setProperty ("value", p->convertFrom0to1 (p->getDefaultValue()), nullptr);
                state.appendChild (enfant, nullptr);
            }

    // Etat d'avant la version 5 (0.0.10) : le rang n'existe pas, la progression venait de surprise et graine. Le choix
    // est marque a recalculer a l'ancienne (Choix::heritage), pour l'etat et chaque emplacement.
    const bool avantRang = static_cast<int> (state.getProperty ("version_etat", 1)) < 5;
    const auto lireChoix = [avantRang] (const juce::ValueTree& arbre, const compost_plugin::Reglages& r)
    {
        compost_plugin::Choix c;
        c.contexte = compost_plugin::contexteDe (r);
        const int type = avantRang ? 2 : static_cast<int> (arbre.getProperty ("choix", 0));
        if (type == 2)
            c.heritage = true;
        else if (type == 1)
        {
            std::vector<std::string> accords;
            for (int i = 0; i < r.accords; ++i)
                accords.push_back (arbre.getProperty ("x" + juce::String (i)).toString().toStdString());
            if (! compost_plugin::remplirChoix (r, accords, c)) // illisible : le chef choisira au rang
                c = {};
        }
        return c;
    };

    // Cases saisies et emplacements (version 3) : lus avec tolerance, retires de l'arbre des parametres.
    const auto lireCases = [] (const juce::ValueTree& arbre)
    {
        compost_plugin::CasesSaisies c {};
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
            compost_plugin::saisir (c[static_cast<size_t> (i)], arbre.getProperty ("c" + juce::String (i)).toString().toStdString());
        return c;
    };
    // Etape Y : absents (etat 7 et avant) ou hors bornes : 0, comme la progression et comme le role.
    const auto lireParCase = [] (const juce::ValueTree& arbre)
    {
        compost_plugin::ParCase c;
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            const auto d = static_cast<double> (arbre.getProperty ("d" + juce::String (i), 0));
            const auto m = static_cast<double> (arbre.getProperty ("m" + juce::String (i), 0));
            const int di = std::isfinite (d) ? juce::roundToInt (d) : 0;
            const int mi = std::isfinite (m) ? juce::roundToInt (m) : 0;
            c.duree[static_cast<size_t> (i)] = static_cast<std::int8_t> (di >= 0 && di < compost_plugin::nbDureesCase ? di : 0);
            c.motif[static_cast<size_t> (i)] = static_cast<std::int16_t> (mi >= 0 && mi <= compost_plugin::nbMotifs ? mi : 0);
            // Etape Z : absentes (etat d'avant) ou illisibles : libres.
            const auto n = juce::StringArray::fromTokens (arbre.getProperty ("n" + juce::String (i)).toString(), ",", "");
            const auto sur = arbre.getProperty ("ns" + juce::String (i)).toString().toStdString();
            if (n.size() == compost_plugin::voixTable && ! sur.empty())
            {
                for (int v = 0; v < compost_plugin::voixTable; ++v)
                {
                    const int h = n[v].trim().getIntValue();
                    c.note[static_cast<size_t> (i)][static_cast<size_t> (v)] = static_cast<std::uint8_t> (h >= 1 && h <= 127 && v > 0 ? h : 0);
                }
                if (c.notesImposees (i))
                    compost_plugin::saisir (c.noteSur[static_cast<size_t> (i)], sur);
            }
        }
        return c;
    };
    const auto casesArbre = state.getChildWithName ("CASES");
    const auto choixArbre = state.getChildWithName ("CHOIX");
    const auto tous = state.getChildWithName ("EMPLACEMENTS");
    // Etape AE : la forme de l'etat (les parametres ne sont pas encore en place) : la partie de chaque emplacement.
    int formeLue = 0;
    if (const auto f = state.getChildWithProperty ("id", "forme"); f.isValid())
        if (const auto v = static_cast<double> (f.getProperty ("value", 0)); std::isfinite (v))
            formeLue = juce::roundToInt (v);
    // Etape BE : les lignes retouchees ; une ligne illisible (format, bornes) est oubliee, les autres restent.
    const auto lireRetouches = [] (const juce::ValueTree& arbre)
    {
        compost_plugin::Retouches rt;
        for (int k = 0; k < compost_plugin::rolesRetouche; ++k)
        {
            const auto texte = arbre.getProperty ("rt" + juce::String (k)).toString();
            const int barre = texte.indexOfChar ('|');
            if (barre <= 0)
                continue;
            auto& l = rt.lignes[static_cast<size_t> (k)];
            const int cases = texte.substring (0, barre).getIntValue();
            const auto notes = juce::StringArray::fromTokens (texte.substring (barre + 1), ";", "");
            bool ok = cases > 0 && cases <= compost_plugin::casesMax && notes.size() > 0 && notes.size() <= compost_plugin::notesRetoucheMax;
            for (int i = 0; ok && i < notes.size(); ++i)
            {
                const auto v = juce::StringArray::fromTokens (notes[i], " ", "");
                if (v.size() != 4)
                {
                    ok = false;
                    break;
                }
                const double d = v[0].getDoubleValue(), f = v[1].getDoubleValue();
                const int h = v[2].getIntValue(), fo = v[3].getIntValue();
                ok = std::isfinite (d) && std::isfinite (f) && d >= 0.0 && f > d && f <= cases + 1.0e-3 && h >= 0 && h <= 127 && fo >= 1 && fo <= 127;
                auto& n = l.notes[static_cast<size_t> (i)];
                n.debut = static_cast<float> (d);
                n.fin = static_cast<float> (f);
                n.hauteur = static_cast<std::uint8_t> (juce::jlimit (0, 127, h));
                n.force = static_cast<std::uint8_t> (juce::jlimit (1, 127, fo));
            }
            if (ok)
            {
                l.n = static_cast<std::int16_t> (notes.size());
                l.cases = static_cast<std::int16_t> (cases);
            }
            else
                l = {};
        }
        return rt;
    };
    const auto lues = lireCases (casesArbre); // arbre absent : toutes libres
    const auto parCasesLues = lireParCase (casesArbre);
    const auto retouchesLues = lireRetouches (casesArbre);
    state.removeChild (casesArbre, nullptr);
    state.removeChild (choixArbre, nullptr);
    state.removeChild (tous, nullptr);
    {
        const juce::ScopedLock v (verrouEmplacements);
        for (auto& e : emplacements)
            e = {};
        courant = -1;
        if (tous.isValid())
        {
            for (int k = 0; k < nbEmplacements && k < tous.getNumChildren(); ++k)
            {
                const auto e = tous.getChild (k);
                if (! static_cast<bool> (e.getProperty ("rempli", false)))
                    continue;
                emplacements[k].rempli = true;
                for (int r = 0; r < nbReglagesEmplacement; ++r)
                {
                    const auto* p = apvts.getParameter (idsEmplacement[r]);
                    // Absent de l'emplacement : la valeur de l'etat (un reglage qui n'etait pas encore range par
                    // emplacement valait pour tous : la batterie avant l'etape W), sinon son defaut.
                    float defaut = p != nullptr ? p->convertFrom0to1 (p->getDefaultValue()) : 0.0f;
                    if (const auto global = state.getChildWithProperty ("id", idsEmplacement[r]); global.isValid() && ! e.hasProperty (idsEmplacement[r]))
                        if (const auto v = static_cast<double> (global.getProperty ("value", defaut)); std::isfinite (v))
                            defaut = static_cast<float> (v);
                    auto lu = static_cast<float> (static_cast<double> (e.getProperty (idsEmplacement[r], defaut)));
                    // Etape ZM : la densite de melodie d'un emplacement d'avant la version 9 monte d'un cran (Rondes en
                    // tete) ; absente, elle a pris celle de l'etat, deja convertie.
                    if (avantRondes && e.hasProperty (idsEmplacement[r]) && std::string (idsEmplacement[r]) == "melodie_densite" && std::isfinite (lu))
                        lu = juce::jlimit (0.0f, 3.0f, std::round (lu) + 1.0f);
                    // Etape AA : la duree d'un emplacement d'avant la version 10 (absente : celle de l'etat, convertie).
                    if (avantDureesOrdonnees && e.hasProperty (idsEmplacement[r]) && std::string (idsEmplacement[r]) == "duree_accord")
                        lu = dureeVersEtat10 (lu);
                    emplacements[k].valeurs[r] = std::isfinite (lu) && p != nullptr
                                                     ? p->convertFrom0to1 (p->convertTo0to1 (lu)) // borne et arrondi au pas
                                                     : defaut;
                }
                emplacements[k].cases = lireCases (e);
                emplacements[k].parCase = lireParCase (e);
                emplacements[k].retouches = lireRetouches (e);
            }
            // Etape AI : les choix se lisent une fois tous les emplacements en place (le ton principal en vient).
            int tp = -1, gp = -1, kp = 0;
            if (! principalRange (formeLue, tp, gp, &kp))
                tp = gp = -1;
            for (int k = 0; k < nbEmplacements; ++k)
                if (emplacements[k].rempli)
                    if (const auto e = tous.getChild (k); e.isValid())
                        emplacements[k].choix = lireChoix (e, reglagesDe (emplacements[k], partieDeLEmplacement (formeLue, k), tp, gp, k == kp));
            emplacementPrincipal = kp;
            toniquePrincipale = tp; // avant la lecture du choix de l'etat (contexte dans le ton de la partie)
            gammePrincipale = gp;
            const int c = static_cast<int> (tous.getProperty ("courant", -1));
            courant = c >= 0 && c < nbEmplacements && emplacements[c].rempli ? c : -1;
        }
        // L'emplacement courant fait foi : la prochaine synchronisation le remet (parametres et cases), ce qui repare un
        // etat sauve pendant qu'un emplacement etait remis.
        rappeler = courant >= 0;
        rolesARecaler = true; // etape R : un pupitre reprend les reglages des roles du chef, il ne lui envoie pas les siens
        const juce::SpinLock::ScopedLockType vc (verrouCases);
        saisies = lues;
        parCases = parCasesLues;
        retouches = retouchesLues;
        historiqueNotes.clear();
        choisie = {};
    }
    oublierAnnulationRetouche(); // etape BE : pas d'annulation vers un etat d'avant le chargement
    apvts.replaceState (state);
    // Etape XM : les pages et assignations relues ; les macros relues ne s'appliquent pas (le Set sonne pareil), un
    // etat d'avant XM pose ses macros sur les reglages de la page Jeu.
    macros->lire (macrosLues);
    macros->apresChargement (macrosLues.isValid());
    lireSousPresets (state); // etape CD : apres les reglages relus (les references en partent)
    // "role" et "partie" relus ensemble : synchroniserPartie repart de la (pas de recopie de l'un dans l'autre).
    roleVu = choix (pRole, 1);
    partieVue = choix (pPartie, compost_plugin::nbParties - 1);
    batterieVue = choix (pBatterie, 1);
    nappeVue = choix (pNappe, 1); // etape AN
    contrechantVu = choix (pContrechant, 1); // etape AO
    fxVu = choix (pFx, 1); // etape CF
    // 0.10.0 : un role choisi dans la fenetre vaut s'il est encore celui de l'etat.
    {
        const auto lu = static_cast<double> (state.getProperty ("role_fenetre", -1));
        roleFenetre = std::isfinite (lu) && juce::roundToInt (lu) == roleDeLaPiste() ? roleDeLaPiste() : -1;
        rappelEcarte = 0;
        rappelAttendu = true;
        dernierChargement = juce::Time::getMillisecondCounter();
    }
    etatRelu = true;
    // Le choix de l'etat, pour les reglages relus (son contexte), une fois les parametres en place.
    {
        auto r = reglagesParametres();
        r.cases = lues;
        const auto c = lireChoix (choixArbre, r);
        const juce::SpinLock::ScopedLockType vc (verrouCases);
        choisie = c;
    }
    chargement = false;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
