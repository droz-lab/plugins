// Etape BF (CHAINE-7.md, palier 6, question 4 a) : les presets. Un preset est un fichier XML (.compost) dans le dossier de
// l'utilisateur : la racine COMPOST_PRESET (version_preset, nom, portee, version du plugin) et, dessous, soit l'etat du
// chef (portee "tous", meme format que l'etat sauve par l'hote, sans ce qui tient a l'instance), soit les reglages d'un
// role (PARAM id value). Rappeler "tous" passe par setStateInformation : la lecture tolerante et les conversions de
// l'etat valent pour un preset d'une version d'avant. Rappeler un role pose ses reglages comme des gestes. Fil de
// message seulement ; rien dans processBlock, aucun acces reseau.
#include "ProcesseurCommun.h"
#include "Savoir.h"

#include <compost/formes.h>

#include <algorithm>

#include <cmath>

namespace
{
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }
constexpr const char* racinePreset = "COMPOST_PRESET";
constexpr const char* extensionPreset = ".compost";

// Presets d'usine (un par etiquette de style de la banque, dans l'ordre de stylesPeses). Identifiant stable a vie
// ("usine-" + id du poids sans "poids_"). Les valeurs : "motif" et "batterie_patron" par identifiant de la base, "gamme"
// par identifiant de mode, les autres choix par leur texte, le reste en nombre. Le poids du style est pose a 100 %, les
// autres a 0 ; tout reglage non nomme garde la valeur d'une instance neuve. Duree d'un accord : 1 mesure (2 pour les
// styles a boucles : electro, hip-hop, reggae, metal), au lieu des 4 mesures d'une instance neuve. SUPPOSE (FICHE.md, question 16) : le choix
// des tonalites, motifs, jeux de basse et patrons de chaque style, a reprendre a l'oreille.
struct ReglageUsine
{
    const char* id;
    const char* valeur;
};
struct Usine
{
    const char* id;  // stable
    const char* nom; // montre
    int style;       // rang dans stylesPeses
    std::vector<ReglageUsine> reglages;
};
const std::vector<Usine>& usines()
{
    static const std::vector<Usine> u = {
        { "usine-pop-rock", "Pop rock", 0,
          { { "duree_accord", "1 mesure" }, { "tonique", "Do" }, { "gamme", "ionien" }, { "motif", "motif-croches-rock" }, { "basse_jeu", "Croches" },
            { "batterie_patron", "batterie-rock-simple" }, { "melodie_densite", "Noires" } } },
        { "usine-jazz", "Jazz", 1,
          { { "duree_accord", "1 mesure" }, { "tonique", "Fa" }, { "gamme", "ionien" }, { "sons", "Quatre sons" }, { "motif", "motif-charleston" },
            { "basse_jeu", "Marchante" }, { "basse_approche", "Corpus jazz" }, { "batterie_patron", "batterie-jazz" },
            { "ternaire", "Ternaires" }, { "melodie_densite", "Croches" } } },
        { "usine-blues", "Blues", 2,
          { { "duree_accord", "1 mesure" }, { "tonique", "La" }, { "gamme", "mixolydien" }, { "sons", "Quatre sons" }, { "motif", "motif-shuffle" },
            { "basse_jeu", "Shuffle" }, { "batterie_patron", "batterie-shuffle" }, { "ternaire", "Ternaires" },
            { "melodie_densite", "Noires" } } },
        { "usine-latin", "Latin et Brésil", 3,
          { { "duree_accord", "1 mesure" }, { "tonique", "Ré" }, { "gamme", "eolien" }, { "sons", "Quatre sons" }, { "motif", "motif-montuno" },
            { "basse_jeu", "Tumbao" }, { "batterie_patron", "batterie-bossa" }, { "melodie_densite", "Croches" } } },
        { "usine-folk", "Folk et country", 4,
          { { "duree_accord", "1 mesure" }, { "tonique", "Sol" }, { "gamme", "ionien" }, { "motif", "motif-folk" }, { "basse_jeu", "Fondamentale-quinte" },
            { "batterie_patron", "batterie-rock-simple" }, { "melodie_densite", "Noires" } } },
        { "usine-soul-funk", "Soul et funk", 5,
          { { "duree_accord", "1 mesure" }, { "tonique", "Mi" }, { "gamme", "dorien" }, { "sons", "Quatre sons" }, { "motif", "motif-funk" },
            { "basse_jeu", "Funk" }, { "batterie_patron", "batterie-funk" }, { "groove", "MPC 58 %" },
            { "melodie_densite", "Croches" } } },
        { "usine-classique", "Classique", 6,
          { { "duree_accord", "1 mesure" }, { "tonique", "Ré" }, { "gamme", "mineur-harmonique" }, { "motif", "motif-alberti" }, { "basse_jeu", "Tenue" },
            { "muet_batterie", "1" }, { "melodie_densite", "Noires" } } },
        { "usine-electro", "Electro", 7,
          { { "duree_accord", "2 mesures" }, { "tonique", "La" }, { "gamme", "eolien" }, { "motif", "motif-house" }, { "basse_jeu", "Contretemps" },
            { "batterie_patron", "batterie-house-simple" }, { "melodie_densite", "Croches" } } },
        { "usine-hip-hop", "Hip-hop", 8,
          { { "duree_accord", "2 mesures" }, { "tonique", "Fa" }, { "gamme", "eolien" }, { "sons", "Quatre sons" }, { "motif", "motif-blanches" },
            { "basse_jeu", "Hip-hop" }, { "batterie_patron", "batterie-boom-bap-simple" }, { "groove", "MPC 62 %" },
            { "melodie_densite", "Noires" } } },
        { "usine-reggae", "Reggae", 9,
          { { "duree_accord", "2 mesures" }, { "tonique", "Sol" }, { "gamme", "eolien" }, { "motif", "motif-skank-reggae" }, { "basse_jeu", "Reggae" },
            { "batterie_patron", "batterie-one-drop" }, { "melodie_densite", "Noires" } } },
        { "usine-metal", "Metal", 10,
          { { "duree_accord", "2 mesures" }, { "tonique", "Mi" }, { "gamme", "phrygien" }, { "motif", "motif-gallop" }, { "basse_jeu", "Galop" },
            { "batterie_patron", "batterie-rock" }, { "melodie_densite", "Croches" } } },
        { "usine-punk", "Punk", 11,
          { { "duree_accord", "1 mesure" }, { "tonique", "Mi" }, { "gamme", "ionien" }, { "motif", "motif-croches-rock" }, { "basse_jeu", "Croches" },
            { "batterie_patron", "batterie-rock-simple" }, { "melodie_densite", "Croches" } } },
    };
    return u;
}

// La valeur (pas normalisee) d'un reglage d'usine ; faux si elle ne se lit pas (le test le verifie pour chacun).
bool valeurUsine (juce::RangedAudioParameter& p, const char* id, const char* texte, float& v)
{
    const std::string i (id), t (texte);
    if (i == "motif")
    {
        for (int k = 0; k < compost_plugin::nbMotifs; ++k)
            if (t == compost_plugin::motifsDuPlugin[k])
                return (v = static_cast<float> (k)), true;
        return false;
    }
    if (i == "batterie_patron")
    {
        for (int k = 0; k < compost_plugin::nbPatrons; ++k)
            if (t == compost_plugin::patronsDuPlugin[k])
                return (v = static_cast<float> (k)), true;
        return false;
    }
    if (i == "gamme")
    {
        const int r = compost_plugin::rangDuMode (t);
        return r >= 0 && (v = static_cast<float> (r), true);
    }
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (&p))
    {
        const int k = c->choices.indexOf (juce::String::fromUTF8 (texte));
        return k >= 0 && (v = static_cast<float> (k), true);
    }
    const auto s = juce::String (texte).trim();
    if (! s.containsOnly ("0123456789.-") || s.isEmpty())
        return false;
    v = s.getFloatValue();
    return std::isfinite (v);
}

juce::String nomDeFichier (const juce::String& nom)
{
    // Relecture : un point en tete cacherait le fichier (jamais liste) ; CON, NUL, COM1... sont des peripheriques sous
    // Windows : un "_" devant.
    auto f = juce::File::createLegalFileName (nom.trim()).trim().substring (0, 80);
    while (f.startsWithChar ('.'))
        f = f.substring (1).trim();
    const auto base = f.upToFirstOccurrenceOf (".", false, false).toUpperCase();
    static const juce::StringArray reserves { "CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7",
                                              "COM8", "COM9", "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9" };
    if (reserves.contains (base))
        f = "_" + f;
    return f;
}

int porteeDe (const juce::String& t)
{
    if (t == "tous")
        return PluginProcessor::presetTous;
    if (t == "forme")
        return PluginProcessor::presetForme; // etape CD : un sous-preset de parties (hors du menu du titre)
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
        if (t == PluginProcessor::idsPortees[r])
            return r;
    return -2;
}
} // namespace

// Etape CE2 : la meme lecture d'une valeur en texte pour la banque principale (src/Banque.cpp).
// La vitesse de l'arpege s'y ecrit comme dans la base ("1/16t"), le menu dit "1/16 triolet".
bool valeurReglageTexte (juce::RangedAudioParameter& p, const char* id, const char* texte, float& v)
{
    if (std::string (id) == "arpege_vitesse")
        for (int k = 0; k < compost_plugin::nbVitessesArpege; ++k)
            if (std::string (texte) == compost_plugin::vitessesArpege[k])
                return (v = static_cast<float> (k)), true;
    return valeurUsine (p, id, texte, v);
}

const char* const PluginProcessor::idsPortees[compost_plugin::nbRoles] = { "basse", "accords", "arpege", "melodie",
                                                                           "batterie", "nappe", "contrechant", "fx" };

// Ce qui tient a l'instance (la piste, la fenetre, l'hote), pas au morceau : gardes tels quels au rappel d'un preset
// "tous", jamais ecrits dedans.
const char* const PluginProcessor::proprietesInstance[] = { "largeur", "hauteur", "port_nom", "plus_ouverts", "partition_papier",
                                                            "morceau_replie", "filtre_style", "filtre_famille", "preset_nom",
                                                            "osc_actif", "osc_adresse", "zoom_partition_h", "zoom_partition_v",
                                                            "cadenas", // etape CD : les cadenas des roles
                                                            "role_fenetre", // 0.10.0 : le role de la piste, comme "partie" et les autres
                                                            nullptr }; // etape BG : + l'OSC ; etape CB : + le zoom
const char* const PluginProcessor::reglagesInstance[] = { "mode", "role", "partie", "batterie", "nappe", "contrechant", "fx",
                                                          "micro_sortie", // etape BH : la sortie suit le synthe de la piste
                                                          "sortie", "temoin", "port_virtuel", nullptr };

juce::String PluginProcessor::nomDeLaPortee (int portee)
{
    if (portee == presetTous)
        return utf8 ("Tous les rôles");
    const auto noms = nomsDesRolesPiste();
    if (portee >= 0 && portee < noms.size())
        return noms[portee];
    if (portee == compost_plugin::partieNappe)
        return "Nappe";
    if (portee == compost_plugin::partieContrechant)
        return "Contrechant";
    return {};
}

juce::String PluginProcessor::presetCourant() const
{
    const juce::ScopedLock v (verrouEmplacements);
    return nomPresetCourant;
}

void PluginProcessor::nommerPresetCourant (const juce::String& nom)
{
    const juce::ScopedLock v (verrouEmplacements);
    nomPresetCourant = nom.substring (0, 120);
    idPresetCourant.clear(); // l'appelant le pose s'il le connait (rappel, sauvegarde)
}

void PluginProcessor::identifierPresetCourant (const juce::String& id)
{
    const juce::ScopedLock v (verrouEmplacements);
    idPresetCourant = id;
}

juce::String PluginProcessor::identitePresetCourant() const
{
    const juce::ScopedLock v (verrouEmplacements);
    return idPresetCourant;
}

juce::File PluginProcessor::dossierPresets() const
{
    if (dossierPresetsChoisi != juce::File())
        return dossierPresetsChoisi;
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Droz").getChildFile ("Compost").getChildFile ("Presets");
}

std::vector<PluginProcessor::Preset> PluginProcessor::presetsUsine()
{
    std::vector<Preset> v;
    for (const auto& u : usines())
        v.push_back ({ u.id, utf8 (u.nom), presetTous, true, {} });
    return v;
}

std::vector<PluginProcessor::Preset> PluginProcessor::presetsUtilisateur() const
{
    std::vector<Preset> v;
    const auto dossier = dossierPresets();
    if (! dossier.isDirectory())
        return v;
    for (const auto& f : dossier.findChildFiles (juce::File::findFiles, false, juce::String ("*") + extensionPreset))
    {
        if (f.getSize() > 4 * 1024 * 1024)
            continue; // pas un preset
        juce::XmlDocument doc (f);
        const auto xml = doc.getDocumentElement (true); // la racine seule (nom, portee) : le menu s'ouvre vite
        if (xml == nullptr || ! xml->hasTagName (racinePreset))
            continue; // illisible : pas dans la liste (le fichier reste)
        const int portee = porteeDe (xml->getStringAttribute ("portee"));
        if (portee < presetTous)
            continue;
        auto nom = xml->getStringAttribute ("nom").trim();
        if (nom.isEmpty())
            nom = f.getFileNameWithoutExtension();
        v.push_back ({ f.getFileNameWithoutExtension(), nom, portee, false, f });
    }
    std::sort (v.begin(), v.end(), [] (const Preset& a, const Preset& b) { return a.nom.compareNatural (b.nom) < 0; });
    return v;
}

juce::String PluginProcessor::textePreset (const juce::String& nom, int portee, juce::String& erreur) const
{
    juce::XmlElement racine (racinePreset);
    racine.setAttribute ("version_preset", versionPreset);
    racine.setAttribute ("nom", nom.trim().substring (0, 120));
    racine.setAttribute ("plugin", JucePlugin_VersionString);
    if (portee == presetTous)
    {
        if (choix (pMode, 1) != 0)
        {
            erreur = utf8 ("un preset de tous les rôles se sauve depuis le chef");
            return {};
        }
        racine.setAttribute ("portee", "tous");
        juce::MemoryBlock bloc;
        const_cast<PluginProcessor*> (this)->getStateInformation (bloc); // ne change rien (releve de l'emplacement courant)
        auto etat = getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        if (etat == nullptr)
        {
            erreur = utf8 ("l'état ne s'écrit pas");
            return {};
        }
        for (int k = 0; proprietesInstance[k] != nullptr; ++k)
            etat->removeAttribute (proprietesInstance[k]);
        for (int k = 0; reglagesInstance[k] != nullptr; ++k)
            if (auto* e = etat->getChildByAttribute ("id", reglagesInstance[k]))
                etat->removeChildElement (e, true);
        if (auto* e = etat->getChildByName ("CASES_LIVE")) // les cases du device Max tiennent a la piste
            etat->removeChildElement (e, true);
        etat->removeAttribute ("jeux_sons"); // lien avec Humus : il suit le preset principal
        etat->removeAttribute ("principal"); // etape CE2 : un preset sauve est le sien, pas un preset principal
        racine.addChildElement (etat.release());
    }
    else if (portee >= 0 && portee < compost_plugin::nbRoles)
    {
        racine.setAttribute ("portee", idsPortees[portee]);
        int rangs[reglagesParRoleMax];
        const int n = reglagesDuRole (portee, rangs);
        for (int k = 0; k < n; ++k)
            if (auto* p = apvts.getParameter (idsRoles[rangs[k]]))
            {
                auto* e = racine.createNewChildElement ("PARAM");
                e->setAttribute ("id", idsRoles[rangs[k]]);
                e->setAttribute ("value", static_cast<double> (p->convertFrom0to1 (p->getValue())));
                // Relecture : un choix ecrit aussi par son texte ; une liste reordonnee plus tard le retrouve.
                if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
                    e->setAttribute ("texte", c->getCurrentChoiceName());
            }
    }
    else
    {
        erreur = utf8 ("portée inconnue");
        return {};
    }
    erreur.clear();
    return racine.toString();
}

bool PluginProcessor::poserEtatPreset (juce::ValueTree etat, juce::String& erreur)
{
    // L'etat du preset, avec ce qui tient a l'instance repris de l'etat courant, passe par la lecture de l'etat.
    juce::MemoryBlock bloc;
    getStateInformation (bloc);
    const auto courant = getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
    if (courant == nullptr)
    {
        erreur = utf8 ("l'état courant ne se lit pas");
        return false;
    }
    for (int k = 0; proprietesInstance[k] != nullptr; ++k)
    {
        const juce::Identifier id (proprietesInstance[k]);
        if (courant->hasAttribute (id.toString()))
            etat.setProperty (id, courant->getStringAttribute (id.toString()), nullptr);
        else
            etat.removeProperty (id, nullptr);
    }
    {
        // Lien avec Humus : un preset ne porte pas de jeu de sons ; un role a cadenas garde le sien.
        juce::StringArray jeux;
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            jeux.add (juce::String (roleVerrouille (r) ? jeuxSons[static_cast<size_t> (r)].load() : 0));
        etat.setProperty ("jeux_sons", jeux.joinIntoString (","), nullptr);
    }
    for (int k = 0; reglagesInstance[k] != nullptr; ++k)
    {
        etat.removeChild (etat.getChildWithProperty ("id", reglagesInstance[k]), nullptr);
        if (auto* e = courant->getChildByAttribute ("id", reglagesInstance[k]))
            etat.appendChild (juce::ValueTree::fromXml (*e), nullptr);
    }
    etat.removeChild (etat.getChildWithName ("CASES_LIVE"), nullptr); // 0.16.0 : un preset ne touche pas aux cases de Live
    if (auto* e = courant->getChildByName ("CASES_LIVE"))
        etat.appendChild (juce::ValueTree::fromXml (*e), nullptr);
    const bool configure = cases->actif(); // la lecture de l'etat ferme le mode Configurer
    const auto xml = etat.createXml();
    if (xml == nullptr)
    {
        erreur = utf8 ("preset illisible");
        return false;
    }
    juce::MemoryBlock nouveau;
    copyXmlToBinary (*xml, nouveau);
    setStateInformation (nouveau.getData(), static_cast<int> (nouveau.getSize()));
    cases->activer (configure);
    annoncerPreset (0); // ces presets ne gardent pas de tempo
    return true;
}

void PluginProcessor::annoncerPreset (int tempo)
{
    // Un preset relu comme un etat : le ton principal s'il est connu (la partie en cours peut en dependre, ses propres reglages
    // ne sonnent alors pas). Un preset principal vient d'ecrire son ton dans les reglages, la minuterie ne l'a pas encore releve.
    const int principale = tempo > 0 ? -1 : tonPrincipal();
    const int tonique = principale >= 0 ? principale / 100 : juce::roundToInt (pTonique->load());
    const int gamme = juce::jlimit (0, compost_plugin::nbModes - 1, principale >= 0 ? principale % 100 : juce::roundToInt (pGamme->load()));
    cases->presetPose (tempo, tonique, compost_plugin::CasesLive::gammeDeLive (compost_plugin::modesDuPlugin[gamme]));
}

bool PluginProcessor::appliquerPreset (const juce::String& texte, juce::String& erreur, int* porteeLue)
{
    const compost_plugin::CasesLive::Pause pause (*cases);
    const auto xml = juce::XmlDocument::parse (texte);
    if (xml == nullptr || ! xml->hasTagName (racinePreset))
    {
        erreur = utf8 ("ce n'est pas un preset de Compost");
        return false;
    }
    const int portee = porteeDe (xml->getStringAttribute ("portee"));
    if (porteeLue != nullptr)
        *porteeLue = portee;
    if (portee == presetTous)
    {
        if (choix (pMode, 1) != 0)
        {
            erreur = utf8 ("un preset de tous les rôles se rappelle sur le chef");
            return false;
        }
        const auto* etat = xml->getChildByName (apvts.state.getType());
        if (etat == nullptr)
        {
            erreur = utf8 ("preset sans réglages");
            return false;
        }
        if (! poserEtatPreset (juce::ValueTree::fromXml (*etat), erreur))
            return false;
    }
    else if (portee >= 0 && portee < compost_plugin::nbRoles)
    {
        // Les reglages du role : ceux du preset, un reglage absent (preset d'avant son arrivee) reprend son defaut ; un
        // reglage inconnu (preset d'une version d'apres) est ignore.
        int rangs[reglagesParRoleMax];
        const int n = reglagesDuRole (portee, rangs);
        for (int k = 0; k < n; ++k)
        {
            auto* p = apvts.getParameter (idsRoles[rangs[k]]);
            if (p == nullptr)
                continue;
            float v = p->convertFrom0to1 (p->getDefaultValue());
            if (const auto* e = xml->getChildByAttribute ("id", idsRoles[rangs[k]]))
            {
                if (const auto lu = static_cast<float> (e->getDoubleAttribute ("value", v)); std::isfinite (lu))
                    v = lu;
                auto* c = dynamic_cast<juce::AudioParameterChoice*> (p);
                if (const int t = c != nullptr && e->hasAttribute ("texte") ? c->choices.indexOf (e->getStringAttribute ("texte")) : -1; t >= 0)
                    v = static_cast<float> (t); // le texte fait foi sur le rang
            }
            const float norme = p->convertTo0to1 (v);
            if (std::abs (norme - p->getValue()) < 1.0e-6f)
                continue;
            p->beginChangeGesture();
            p->setValueNotifyingHost (norme);
            p->endChangeGesture();
        }
    }
    else if (portee == presetForme) // etape CD : un sous-preset de parties
    {
        if (! appliquerPresetForme (*xml, erreur))
            return false;
    }
    else
    {
        erreur = utf8 ("portée inconnue : ") + xml->getStringAttribute ("portee").substring (0, 40);
        return false;
    }
    nommerPresetCourant (xml->getStringAttribute ("nom").trim());
    erreur.clear();
    return true;
}

bool PluginProcessor::sauverPreset (const juce::String& nom, int portee, bool remplacer, juce::String& erreur, juce::File* ecrit)
{
    const auto fichier = nomDeFichier (nom);
    if (fichier.isEmpty())
    {
        erreur = utf8 ("donne un nom au preset");
        return false;
    }
    const auto texte = textePreset (nom, portee, erreur);
    if (texte.isEmpty())
        return false;
    const auto dossier = dossierPresets();
    if (! dossier.createDirectory())
    {
        erreur = utf8 ("le dossier des presets ne se crée pas : ") + dossier.getFullPathName();
        return false;
    }
    const auto cible = dossier.getChildFile (fichier + extensionPreset);
    if (cible.exists() && ! remplacer)
    {
        erreur = utf8 ("« ") + fichier + utf8 (" » existe déjà");
        return false;
    }
    // replaceWithText ecrit a cote puis remplace d'un coup : un preset ne reste jamais a moitie ecrit.
    if (! cible.replaceWithText (texte, false, false, "\n"))
    {
        erreur = utf8 ("le preset ne s'écrit pas : ") + cible.getFullPathName();
        return false;
    }
    if (ecrit != nullptr)
        *ecrit = cible;
    nommerPresetCourant (nom.trim());
    identifierPresetCourant (cible.getFullPathName());
    erreur.clear();
    return true;
}

bool PluginProcessor::rappelerPreset (const Preset& p, juce::String& erreur)
{
    bool ok = false;
    if (p.usine)
    {
        const auto t = texteUsine (p.id);
        if (t.isEmpty())
        {
            erreur = utf8 ("preset d'usine inconnu : ") + p.id;
            return false;
        }
        ok = appliquerPreset (t, erreur);
    }
    else
    {
        if (! p.fichier.existsAsFile() || p.fichier.getSize() > 4 * 1024 * 1024)
        {
            erreur = utf8 ("preset introuvable : ") + p.fichier.getFileName();
            return false;
        }
        ok = appliquerPreset (p.fichier.loadFileAsString(), erreur);
    }
    if (ok)
        identifierPresetCourant (p.usine ? p.id : p.fichier.getFullPathName());
    return ok;
}

bool PluginProcessor::renommerPreset (const Preset& p, const juce::String& nouveau, juce::String& erreur)
{
    if (p.usine || ! p.fichier.existsAsFile())
    {
        erreur = utf8 ("seul un preset de l'utilisateur se renomme");
        return false;
    }
    const auto fichier = nomDeFichier (nouveau);
    if (fichier.isEmpty())
    {
        erreur = utf8 ("donne un nom au preset");
        return false;
    }
    auto xml = juce::XmlDocument::parse (p.fichier);
    if (xml == nullptr || ! xml->hasTagName (racinePreset))
    {
        erreur = utf8 ("ce n'est pas un preset de Compost");
        return false;
    }
    const auto cible = p.fichier.getSiblingFile (fichier + extensionPreset);
    if (cible != p.fichier && cible.exists())
    {
        erreur = utf8 ("« ") + fichier + utf8 (" » existe déjà");
        return false;
    }
    xml->setAttribute ("nom", nouveau.trim().substring (0, 120));
    if (! cible.replaceWithText (xml->toString(), false, false, "\n"))
    {
        erreur = utf8 ("le preset ne s'écrit pas : ") + cible.getFullPathName();
        return false;
    }
    if (cible != p.fichier)
        p.fichier.deleteFile();
    if (identitePresetCourant() == p.fichier.getFullPathName() || (identitePresetCourant().isEmpty() && presetCourant() == p.nom))
    {
        nommerPresetCourant (nouveau.trim());
        identifierPresetCourant (cible.getFullPathName());
    }
    erreur.clear();
    return true;
}

juce::String PluginProcessor::texteUsine (const juce::String& id) const
{
    const auto it = std::find_if (usines().begin(), usines().end(), [&id] (const Usine& u) { return id == u.id; });
    if (it == usines().end())
        return {};
    // Les reglages d'une instance neuve : chaque reglage du morceau a son defaut (ceux de l'instance ne sont pas ecrits) ;
    // toutes les portees posees, rien de muet (sauf ce que le style dit), comme une instance neuve ; les macros (pages,
    // assignations) de l'etat courant sont gardees ; les cases, notes imposees, retouches et parties videes.
    juce::ValueTree etat (apvts.state.getType());
    etat.setProperty ("version_etat", stateVersion, nullptr);
    for (auto* parametre : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parametre))
        {
            const auto id_ = p->getParameterID();
            bool instance = false;
            for (int k = 0; reglagesInstance[k] != nullptr; ++k)
                instance = instance || id_ == reglagesInstance[k];
            if (instance)
                continue;
            float v = p->convertFrom0to1 (p->getDefaultValue());
            for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
                if (id_ == compost_plugin::idsPoids[k])
                    v = k == it->style ? 1.0f : 0.0f;
            for (const auto& r : it->reglages)
                if (id_ == r.id)
                {
                    float lu = v;
                    if (valeurUsine (*p, r.id, r.valeur, lu))
                        v = lu;
                }
            juce::ValueTree e ("PARAM");
            e.setProperty ("id", id_, nullptr);
            e.setProperty ("value", v, nullptr);
            etat.appendChild (e, nullptr);
        }
    etat.setProperty ("portees", (1 << compost_plugin::nbRoles) - 1, nullptr);
    // Les macros de l'instance (ses assignations) : reprises de l'etat courant.
    {
        juce::MemoryBlock bloc;
        const_cast<PluginProcessor*> (this)->getStateInformation (bloc);
        if (const auto courant = getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize())))
            if (const auto* m = courant->getChildByName ("MACROS"))
                etat.appendChild (juce::ValueTree::fromXml (*m), nullptr);
    }
    juce::XmlElement racine (racinePreset);
    racine.setAttribute ("version_preset", versionPreset);
    racine.setAttribute ("nom", utf8 (it->nom));
    racine.setAttribute ("plugin", JucePlugin_VersionString);
    racine.setAttribute ("portee", "tous");
    racine.setAttribute ("usine", it->id);
    if (auto x = etat.createXml())
        racine.addChildElement (x.release());
    return racine.toString();
}

// Pour le test : chaque reglage d'usine se lit (identifiant connu, valeur dans la liste).
bool presetsUsineValides (PluginProcessor& p, juce::String& faute)
{
    for (const auto& u : usines())
        for (const auto& r : u.reglages)
        {
            auto* x = p.apvts.getParameter (r.id);
            float v = 0.0f;
            if (x == nullptr || ! valeurUsine (*x, r.id, r.valeur, v))
            {
                faute = juce::String (u.id) + " : " + r.id + " = " + utf8 (r.valeur);
                return false;
            }
        }
    return true;
}

// Etape CD (CHAINE-8.md, R5) : les sous-presets utilisateur. Memes fichiers que les presets (.compost du dossier des
// presets) : portee "forme" (la forme de la base par son identifiant stable, et la suite de ses parties) ou un role (ses
// reglages, comme un preset de role de l'etape BF). Le menu de chaque voix liste ceux de son role, le menu de la forme
// ceux de portee "forme" ; le menu du titre ne liste pas ceux de portee "forme".
juce::String PluginProcessor::textePresetForme (const juce::String& nom) const
{
    const int numero = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
    const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), numero);
    juce::XmlElement racine (racinePreset);
    racine.setAttribute ("version_preset", versionPreset);
    racine.setAttribute ("nom", nom.trim().substring (0, 120));
    racine.setAttribute ("plugin", JucePlugin_VersionString);
    racine.setAttribute ("portee", "forme");
    auto* e = racine.createNewChildElement ("FORME");
    e->setAttribute ("id", f != nullptr ? juce::String (f->id) : juce::String());
    e->setAttribute ("numero", numero);
    juce::StringArray t;
    for (const int x : planDeForme().suite)
        t.add (juce::String (x));
    e->setAttribute ("suite", t.joinIntoString (","));
    return racine.toString();
}

bool PluginProcessor::appliquerPresetForme (const juce::XmlElement& xml, juce::String& erreur)
{
    if (choix (pMode, 1) != 0)
    {
        erreur = utf8 ("une forme se pose sur le chef");
        return false;
    }
    const auto* e = xml.getChildByName ("FORME");
    if (e == nullptr)
    {
        erreur = utf8 ("sous-preset sans forme");
        return false;
    }
    // La forme par son identifiant (stable) ; inconnu : par son numero ; sinon refus.
    const auto& base = compost_plugin::baseEmbarquee();
    int numero = -1;
    for (int n = 0; n <= formeMax && numero < 0; ++n)
        if (const auto* f = compost::formeDeNumero (base, n); f != nullptr && juce::String (f->id) == e->getStringAttribute ("id"))
            numero = n;
    if (numero < 0)
        if (const int n = e->getIntAttribute ("numero", -1); n >= 0 && n <= formeMax && compost::formeDeNumero (base, n) != nullptr)
            numero = n;
    const auto* f = numero >= 0 ? compost::formeDeNumero (base, numero) : nullptr;
    if (f == nullptr)
    {
        erreur = utf8 ("forme inconnue : ") + e->getStringAttribute ("id").substring (0, 40);
        return false;
    }
    const auto plan = compost::planForme (*f);
    std::vector<int> suite;
    for (const auto& x : juce::StringArray::fromTokens (e->getStringAttribute ("suite"), ",", {}))
    {
        const int k = x.trim().getIntValue();
        if (! x.trim().containsOnly ("0123456789") || x.trim().isEmpty() || k >= static_cast<int> (plan.emplacements.size())
            || suite.size() >= 32)
        {
            erreur = utf8 ("suite des parties illisible");
            return false;
        }
        suite.push_back (k);
    }
    if (suite.empty() || (! plan.parties.empty() && plan.parties.front() == "boucle"))
    {
        erreur = utf8 ("suite des parties illisible");
        return false;
    }
    choisirForme (numero); // oublie la suite d'avant
    {
        const juce::ScopedLock v (verrouEmplacements);
        suitePerso = suite;
        formeDeLaSuite = numero;
        suiteReference = suite;
        formeDeReference = numero;
        nomFormeReference = xml.getStringAttribute ("nom").trim().substring (0, 120);
        ++versionSuite;
    }
    positionSuite = -1;
    choisirPartie (0);
    erreur.clear();
    return true;
}

std::vector<PluginProcessor::Preset> PluginProcessor::sousPresets (int portee) const
{
    std::vector<Preset> v;
    const auto dossier = dossierPresets();
    if (! dossier.isDirectory() || (portee != presetForme && (portee < 0 || portee >= compost_plugin::nbRoles)))
        return v;
    for (const auto& f : dossier.findChildFiles (juce::File::findFiles, false, juce::String ("*") + extensionPreset))
    {
        if (f.getSize() > 4 * 1024 * 1024)
            continue;
        juce::XmlDocument doc (f);
        const auto xml = doc.getDocumentElement (true);
        if (xml == nullptr || ! xml->hasTagName (racinePreset) || porteeDe (xml->getStringAttribute ("portee")) != portee)
            continue;
        auto nom = xml->getStringAttribute ("nom").trim();
        if (nom.isEmpty())
            nom = f.getFileNameWithoutExtension();
        v.push_back ({ f.getFileNameWithoutExtension(), nom, portee, false, f });
    }
    std::sort (v.begin(), v.end(), [] (const Preset& a, const Preset& b) { return a.nom.compareNatural (b.nom) < 0; });
    return v;
}

bool PluginProcessor::sauverSousPreset (int portee, juce::String& nom, juce::String& erreur)
{
    const bool forme = portee == presetForme;
    if (! forme && (portee < 0 || portee >= compost_plugin::nbRoles))
    {
        erreur = utf8 ("portée inconnue");
        return false;
    }
    if (forme && (choix (pMode, 1) != 0 || formeEnBoucle()))
    {
        erreur = utf8 ("une forme se sauve depuis le chef, hors Boucle");
        return false;
    }
    // "<nom> (modifié)", numerote s'il existe deja (jamais de fichier remplace d'un clic).
    const juce::String suffixe = utf8 (" (modifié)");
    auto base = forme ? nomFormeCourante() : nomSousPreset (portee);
    if (const int i = base.indexOf (suffixe); i > 0)
        base = base.substring (0, i);
    base = base.trim().substring (0, 60); // le nom du fichier tient (80 au plus) avec " (modifié) 99"
    if (base.isEmpty())
        base = forme ? utf8 ("Forme") : nomDeLaPortee (portee);
    const auto dossier = dossierPresets();
    if (! dossier.createDirectory())
    {
        erreur = utf8 ("le dossier des presets ne se crée pas : ") + dossier.getFullPathName();
        return false;
    }
    juce::File cible;
    for (int k = 1; k < 100; ++k)
    {
        const auto essai = base + suffixe + (k > 1 ? " " + juce::String (k) : juce::String());
        const auto fichier = nomDeFichier (essai);
        if (fichier.isEmpty())
            break;
        if (! dossier.getChildFile (fichier + extensionPreset).exists())
        {
            nom = essai;
            cible = dossier.getChildFile (fichier + extensionPreset);
            break;
        }
    }
    if (cible == juce::File())
    {
        erreur = utf8 ("trop de sous-presets « ") + base + utf8 (" »");
        return false;
    }
    const auto texte = forme ? textePresetForme (nom) : textePreset (nom, portee, erreur);
    if (texte.isEmpty())
        return false;
    if (! cible.replaceWithText (texte, false, false, "\n"))
    {
        erreur = utf8 ("le sous-preset ne s'écrit pas : ") + cible.getFullPathName();
        return false;
    }
    if (forme)
    {
        const juce::ScopedLock v (verrouEmplacements);
        suiteReference = planDeForme().suite;
        formeDeReference = juce::jlimit (0, formeMax, juce::roundToInt (pForme->load()));
        nomFormeReference = nom;
    }
    else
        prendreReference (portee, nom);
    erreur.clear();
    return true;
}

bool PluginProcessor::rappelerSousPreset (const Preset& p, juce::String& erreur)
{
    if (! p.fichier.existsAsFile() || p.fichier.getSize() > 4 * 1024 * 1024)
    {
        erreur = utf8 ("sous-preset introuvable : ") + p.fichier.getFileName();
        return false;
    }
    // Le menu du titre garde son nom : un sous-preset n'est pas un preset du morceau.
    const auto nomAvant = presetCourant();
    const auto idAvant = identitePresetCourant();
    int portee = -2;
    const bool ok = appliquerPreset (p.fichier.loadFileAsString(), erreur, &portee);
    nommerPresetCourant (nomAvant);
    identifierPresetCourant (idAvant);
    if (! ok)
        return false;
    if (portee >= 0 && portee < compost_plugin::nbRoles)
        prendreReference (portee, p.nom);
    return true;
}
