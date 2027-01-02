// Tests des sons d'usine de Humus : la table (sans JUCE), puis le plugin (pose, retouche, role, cadenas, message de
// Compost, etat, projet d'avant). Lances par ctest : humus_sons.
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <cstdio>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <thread>

namespace
{
// Les presets dont l'essai se sert, par leur nom : leur numero est celui du repertoire de Compost.
const int techno = humus::numeroDuPreset ("techno"), psy = humus::numeroDuPreset ("psytrance"), chillout = humus::numeroDuPreset ("chillout"),
          house = humus::numeroDuPreset ("house"), blues = humus::numeroDuPreset ("blues");
int codeDe (int preset) { return humus::premierCode + preset; } // ce que Compost envoie

int echecs = 0;
void verifier (bool condition, const std::string& quoi, const std::string& detail = {})
{
    std::printf ("%s  %s%s%s\n", condition ? "ok   " : "ECHEC", quoi.c_str(), detail.empty() ? "" : " : ", detail.c_str());
    if (! condition)
        ++echecs;
}

float valeur (PluginProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
void regler (PluginProcessor& p, const char* id, float v)
{
    auto* parametre = p.apvts.getParameter (id);
    parametre->setValueNotifyingHost (parametre->convertTo0to1 (v));
}

/** Un bloc de son, avec un message au debut s'il y en a un. Rend la crete. */
float bloc (PluginProcessor& p, const juce::MidiMessage* message = nullptr)
{
    juce::AudioBuffer<float> b (2, 512);
    b.clear();
    juce::MidiBuffer midi;
    if (message != nullptr)
        midi.addEvent (*message, 0);
    p.processBlock (b, midi);
    return b.getMagnitude (0, 512);
}
/** L'essai tourne sur son propre fil et tient le fil de l'interface. Il ne le rend que pour laisser passer la minuterie
    du plugin (JUCE n'offre pas de boucle de messages bornee sans option de compilation). */
std::unique_ptr<juce::MessageManagerLock> prise;
template <typename Travail>
void laisserPasser (int ms, Travail&& travail)
{
    prise.reset();
    const auto fin = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
    while (juce::Time::getMillisecondCounter() < fin)
    {
        travail();
        juce::Thread::sleep (3);
    }
    prise = std::make_unique<juce::MessageManagerLock>();
}
/** Laisse passer le temps : la minuterie du plugin et des blocs de son. */
void attendre (PluginProcessor& p, int ms)
{
    laisserPasser (ms, [&p] { bloc (p); });
}
/** Attend un son precis, avec un plafond large pour une machine chargee. */
void attendreLeSon (PluginProcessor& p, int rang)
{
    for (int essais = 0; essais < 100 && p.sonCourant() != rang; ++essais)
        attendre (p, 50);
    attendre (p, 60);
}
void envoyer (PluginProcessor& p, int valeurDuControleur)
{
    const auto m = juce::MidiMessage::controllerEvent (4, humus::controleurDuPreset, valeurDuControleur);
    bloc (p, &m);
}
void envoyerCode (PluginProcessor& p, int code)
{
    envoyer (p, code);
    attendre (p, 250);
}

void testerLaTable()
{
    const auto& sons = humus::sonsDUsine();
    verifier (std::count_if (sons.begin(), sons.end(), [] (const auto& x) { return x.variante == 1; }) == humus::nombreDePresets * 8, "un son par preset et par voix de Compost");
    bool complet = true;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        for (int role = 0; role < humus::nombreDeRoles; ++role)
            complet = complet && (humus::rangDuSon (n, (humus::Role) role) >= 0) == (role != (int) humus::Role::libre);
    verifier (complet, "chaque preset a son son dans les huit roles");
    bool accordsConnus = true;
    const auto connu = [&sons] (const std::string& preset, humus::Role role) {
        return std::any_of (sons.begin(), sons.end(), [&] (const auto& x) { return x.role == role && preset == humus::preset (x.preset).id; });
    };
    for (const auto& a : humus::detail::accordsBasse) accordsConnus = accordsConnus && connu (a.preset, humus::Role::basse);
    for (const auto& a : humus::detail::accordsBatterie) accordsConnus = accordsConnus && connu (a.preset, humus::Role::batterie);
    verifier (accordsConnus, "chaque preset d'Accordage.h existe");
    std::set<std::string> ids;
    bool hauteurs = true, places = true, bornes = true, liens = true, sonnent = true, bas = true, seTaisent = true;
    std::string lesquels;
    for (size_t i = 0; i < sons.size(); ++i)
    {
        const auto& s = sons[i];
        ids.insert (s.id);
        places = places && humus::rangDuSon (s.preset, s.role, s.variante) == (int) i && s.reglages.role == s.role && humus::rangDuSon (s.id.c_str()) == (int) i;
        const auto& r = s.reglages;
        // Meme hauteur par voix dans tous les presets : basse et melodie une octave sous la note ecrite, les autres a la note.
        if (s.role != humus::Role::libre && ! PluginProcessor::joueDesFrappes (s.role))
            hauteurs = hauteurs && r.a.octave == (s.role == humus::Role::basse || s.role == humus::Role::melodie ? -1 : 0) && std::abs (r.b.octave) <= 2;
        for (const float v : { r.a.forme, r.a.epaisseur, r.a.niveau, r.b.forme, r.b.epaisseur, r.b.niveau, r.grave, r.bruit, r.bruitCouleur, r.f1.resonance,
                               r.f1.balayage, r.f1.suivi, r.f2.resonance, r.f2.balayage, r.f2.suivi, r.duree, r.saturation, r.baffle, r.accent, r.espace, r.mouvement, r.glisse })
            bornes = bornes && v >= 0.0f && v <= 1.0f;
        for (const auto& l : r.liens)
            liens = liens && (l.source == humus::sAucune || (l.source < humus::nombreDeSources && l.cible > 0 && l.cible < humus::nombreDeCibles && std::abs (l.dose) <= 1.0f));

        if (PluginProcessor::joueDesFrappes (s.role))
        {
            // Leurs sons se verifient dans humus_frappes : ici, le kit existe et les pieces sont dans leur course.
            bornes = bornes && (s.role == humus::Role::fx) == (s.kit == nullptr) && (s.kit == nullptr || humus::Batterie::rangDuKit (s.kit) >= 0);
            for (const auto& piece : s.pieces)
                bornes = bornes && std::abs (piece.hauteur) <= 12.0f && piece.longueur >= 0.0f && piece.longueur <= 1.0f && piece.couleur >= 0.0f
                         && piece.couleur <= 1.0f && piece.niveau >= humus::niveauMuet && piece.niveau <= 12.0f;
            continue;
        }

        // Une seconde de note, puis le relachement : le son sort, reste loin du maximum, et finit par se taire.
        humus::Moteur m;
        m.preparer (48000.0);
        m.regler (r);
        std::vector<float> g (48000 * 9), d (g.size());
        const int note = s.role == humus::Role::basse ? 40 : (s.role == humus::Role::melodie ? 74 : 62);
        m.noteOn (note, 0.63f);
        m.rendre (g.data(), d.data(), 48000);
        m.noteOff (note);
        m.rendre (g.data() + 48000, d.data() + 48000, 48000 * 8);
        float crete = 0.0f, fin = 0.0f;
        for (size_t k = 0; k < g.size(); ++k)
        {
            crete = std::max ({ crete, std::abs (g[k]), std::abs (d[k]) });
            if (k >= g.size() - 4800)
                fin = std::max ({ fin, std::abs (g[k]), std::abs (d[k]) });
        }
        if (crete < 0.03f || crete > 0.9f || fin > 0.0f)
            lesquels += std::string (s.id) + " " + std::to_string (crete) + " " + std::to_string (fin) + "  ";
        sonnent = sonnent && crete >= 0.03f;
        bas = bas && crete <= 0.9f;
        seTaisent = seTaisent && fin <= 0.0f;
    }
    verifier (ids.size() == sons.size(), "identifiants tous differents");
    verifier (places, "chaque son est a sa place (preset, role, identifiant)");
    verifier (hauteurs, "chaque voix sonne a la meme octave dans tous les presets");
    verifier (bornes, "reglages dans leur course");
    verifier (liens, "liens valables");
    verifier (sonnent && bas, "chaque son sort, sans toucher le maximum", lesquels);
    verifier (seTaisent, "chaque son se tait apres la note", lesquels);
}

/** Les variantes de Compost (recettes/banque/variantes.json) et leurs sons, un pour un : meme preset, meme role, meme numero, meme nom. */
void testerLesVariantesDeCompost()
{
    const auto fichier = juce::JSON::parse (juce::File (HUMUS_VARIANTES).loadFileAsString());
    static const char* const roles[] = { "basse", "melodie", "nappe", "accords", "arpege", "contrechant", "batterie", "fx" };
    static const humus::Role les[] = { humus::Role::basse, humus::Role::melodie, humus::Role::nappe, humus::Role::accords, humus::Role::arpege,
                                       humus::Role::contrechant, humus::Role::batterie, humus::Role::fx };
    const auto& sons = humus::sonsDUsine();
    int nombre = 0;
    std::string ecarts;
    if (const auto* liste = fichier.getProperty ("variantes", {}).getArray())
        for (const auto& v : *liste)
        {
            ++nombre;
            const auto id = v.getProperty ("preset", {}).toString().fromFirstOccurrenceOf ("banque-", false, false);
            const auto role = std::find (std::begin (roles), std::end (roles), v.getProperty ("role", {}).toString().toStdString()) - std::begin (roles);
            const int numero = (int) v.getProperty ("numero", 0);
            const int rang = role < 8 ? humus::rangDuSon (humus::numeroDuPreset (id.toRawUTF8()), les[role], numero) : -1;
            if (rang < 0 || sons[(size_t) rang].variante != numero || juce::String::fromUTF8 (std::string (sons[(size_t) rang].nom).c_str()) != v.getProperty ("son", {}).toString())
                ecarts += id.toStdString() + "/" + v.getProperty ("role", {}).toString().toStdString() + "/" + std::to_string (numero) + " ";
        }
    verifier (nombre > 0 && nombre == std::count_if (sons.begin(), sons.end(), [] (const auto& x) { return x.variante > 1; }) && ecarts.empty(),
              "chaque variante de Compost a son son, et l'inverse", std::to_string (nombre) + " " + ecarts);
}

/** Le CC 118 (la variante) et le CC 119 (le preset), dans les deux ordres. */
void testerLeCodeDesVariantes()
{
    PluginProcessor p;
    p.enableAllBuses();
    p.setRateAndBufferSizeDetails (48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    const int groovy = humus::numeroDuPreset ("psy-groovy"), code = humus::premierCode + groovy;
    const auto rang = [groovy] (int variante) { return humus::rangDuSon (groovy, humus::Role::basse, variante); };
    const auto demander = [&p, code] (int variante, bool variantePremiere)
    {
        const auto v = juce::MidiMessage::controllerEvent (4, humus::controleurDeVariante, variante), c = juce::MidiMessage::controllerEvent (4, humus::controleurDuPreset, code);
        bloc (p, variantePremiere ? &v : &c);
        bloc (p, variantePremiere ? &c : &v);
        attendre (p, 250);
    };
    demander (2, true);
    attendreLeSon (p, rang (2));
    const bool avant = p.sonCourant() == rang (2);
    demander (3, false);
    attendreLeSon (p, rang (3));
    const bool apres = p.sonCourant() == rang (3);
    regler (p, "f1_coupure", 1234.0f);
    demander (3, true);
    const bool memeChose = p.sonModifie();
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    PluginProcessor q;
    q.setStateInformation (etat.getData(), (int) etat.getSize());
    const bool relu = q.sonCourant() == rang (3);
    demander (99, true); // une variante d'un Compost plus recent : le son d'origine
    attendreLeSon (p, rang (1));
    const bool inconnue = p.sonCourant() == rang (1);
    demander (4, true);
    attendreLeSon (p, rang (4));
    demander (1, true);
    attendreLeSon (p, rang (1));
    verifier (rang (2) >= 0 && rang (2) != rang (1) && avant && apres && memeChose && relu && inconnue && p.sonCourant() == rang (1),
              "CC 118 et 119 : la variante suit, quel que soit l'ordre ; redite, les retouches restent ; l'etat la garde ; 1 rend l'origine",
              std::to_string (avant) + std::to_string (apres) + std::to_string (memeChose) + std::to_string (relu) + std::to_string (inconnue));
}

/** Les presets principaux de Compost sont tous la, meme nom, meme tempo, meme famille, et leur numero est leur place dans
    le repertoire. Un preset ajoute, retire ou deplace la-bas fait rougir ce test : le numero est ce que Compost envoie. */
void testerLaBanqueDeCompost()
{
    const auto banque = juce::JSON::parse (juce::File (HUMUS_REPERTOIRE).loadFileAsString());
    static const char* const familles[] = { "savant", "guitares", "afro-americain", "caraibes-latin", "electronique" };
    int nombre = 0;
    std::string ecarts;
    std::map<std::string, int> esthetiques;
    if (const auto* presets = banque.getProperty ("presets", {}).getArray())
        for (const auto& p : *presets)
        {
            const auto id = p.getProperty ("id", {}).toString().fromFirstOccurrenceOf ("banque-", false, false);
            const int numero = humus::numeroDuPreset (id.toRawUTF8());
            ++nombre;
            // `numero` : fige dans le repertoire a partir de Compost 0.1.54 ; avant, la place dans la liste.
            const int leur = (int) p.getProperty ("numero", nombre);
            const auto& ici = humus::preset (leur);
            if (numero != leur || juce::String::fromUTF8 (ici.nom) != p.getProperty ("nom", {}).toString() || ici.tempo != (int) p.getProperty ("tempo", 0)
                || p.getProperty ("famille", {}).toString() != familles[ici.famille])
                ecarts += id.toStdString() + " ";
            const auto esthetique = p.getProperty ("esthetique", {}).toString().toStdString();
            if (const auto place = esthetiques.emplace (esthetique, ici.esthetique).first; place->second != ici.esthetique)
                ecarts += "(esthetique) " + id.toStdString() + " ";
        }
    verifier (nombre == humus::nombreDePresetsCompost && ecarts.empty(), "les presets de Compost, memes noms, memes numeros", ecarts);

    // Les deux codes du CC 119 : le numero du preset, et l'esthetique qu'envoie Compost 0.1.52.
    bool codes = humus::presetDuCode (0) == 0 && humus::presetDuCode (17) == 0 && humus::presetDuCode (20) == 0
                 && humus::presetDuCode (humus::premierCode + humus::nombreDePresetsCompost + 1) == 0 && humus::presetDuCode (127) == 0;
    for (int n = 1; n <= humus::nombreDePresetsCompost; ++n)
        codes = codes && humus::presetDuCode (codeDe (n)) == n;
    codes = codes && humus::presetDuCode (14) == techno && humus::presetDuCode (15) == psy && humus::presetDuCode (16) == humus::nombreDePresets;
    for (int n = 1; n <= humus::nombreDeJeuxAnciens; ++n)
        codes = codes && humus::preset (humus::jeuxAnciens[n - 1].preset).esthetique == n;
    verifier (codes, "le CC 119 dit un preset, ou une esthetique de l'ancien Compost");
    verifier (humus::rangDuSon ("humus-hiphop-nappe") == humus::rangDuSon (humus::numeroDuPreset ("hip-hop"), humus::Role::nappe)
                  && humus::rangDuSon ("humus-hiphop-flute") == -1 && humus::rangDuSon ("humus-techno-basse") == humus::rangDuSon (techno, humus::Role::basse),
              "un son nomme par la 0.5.0 se retrouve");
}

void testerLePlugin()
{
    PluginProcessor p;
    p.enableAllBuses();
    p.setRateAndBufferSizeDetails (48000.0, 512);
    p.prepareToPlay (48000.0, 512);

    // Chaque son pose se relit tel quel : ce qu'on entend dans le plugin est ce que dit la table.
    bool fidele = true;
    std::string ou;
    regler (p, "volume", -12.0f);
    regler (p, "m_eclat", 30.0f);
    for (size_t i = 0; i < humus::sonsDUsine().size(); ++i)
    {
        p.poserSon ((int) i);
        if (const auto& son = humus::sonsDUsine()[i]; PluginProcessor::joueDesFrappes (son.role))
        {
            const auto f = p.lireFrappes (p.lireReglages());
            bool ok = ! p.sonModifie() && std::abs (f.duree - son.reglages.duree) < 0.001f && std::abs (f.saturation - son.reglages.saturation) < 0.001f
                      && (son.kit == nullptr || juce::roundToInt (valeur (p, "kit")) == humus::Batterie::rangDuKit (son.kit))
                      && (son.role != humus::Role::batterie || juce::roundToInt (valeur (p, "kick")) == son.saveur);
            for (size_t k = 0; k < f.pieces.size(); ++k)
                ok = ok && std::abs (f.pieces[k].niveau - son.pieces[k].niveau) < 0.06f && std::abs (f.pieces[k].couleur - son.pieces[k].couleur) < 0.001f;
            if (! ok)
                ou += son.id + " ";
            fidele = fidele && ok;
            continue;
        }
        const auto lu = p.lireReglages();
        const auto& r = humus::sonsDUsine()[i].reglages;
        const auto pres = [] (float a, float b, float t) { return std::abs (a - b) <= t; };
        const bool ok = lu.a.moteur == r.a.moteur && lu.b.octave == r.b.octave && pres (lu.a.niveau, r.a.niveau, 0.001f) && pres (lu.b.fin, r.b.fin, 0.06f)
                        && pres (lu.f1.coupure, r.f1.coupure, 1.0f) && lu.f1.type == r.f1.type && lu.routage == r.routage && lu.geste == r.geste
                        && pres (lu.saturation, r.saturation, 0.001f) && pres (lu.baffle, r.baffle, 0.001f) && pres (lu.niveau, r.niveau, 0.012f * r.niveau) && pres (lu.glisse, r.glisse, 0.001f) && lu.phaseZero == r.phaseZero
                        && lu.ondes[0].pas == r.ondes[0].pas && lu.ondes[2].auTempo == r.ondes[2].auTempo && pres (lu.ondes[2].hertz, r.ondes[2].hertz, 0.01f)
                        && lu.liens[0].cible == r.liens[0].cible && lu.liens[7].source == r.liens[7].source && pres (lu.liens[7].dose, r.liens[7].dose, 0.0002f)
                        && ! p.sonModifie();
        if (! ok)
            ou += humus::sonsDUsine()[i].id + " ";
        fidele = fidele && ok;
    }
    verifier (fidele, "un son pose se relit tel quel", ou);
    verifier (p.role() == humus::Role::basse && std::abs (valeur (p, "volume") + 12.0f) < 0.02f && std::abs (valeur (p, "m_eclat") - 30.0f) < 0.2f,
              "le role, le volume et les macros jouees ne bougent pas");

    // Retouche et retour.
    const int basseTechno = humus::rangDuSon (techno, humus::Role::basse), bassePsy = humus::rangDuSon (psy, humus::Role::basse);
    p.poserSon (basseTechno);
    regler (p, "f1_coupure", 1234.0f);
    verifier (p.sonModifie(), "une retouche se voit");
    p.poserSon (bassePsy);
    p.revenir();
    verifier (p.sonCourant() == basseTechno && p.sonModifie() && std::abs (valeur (p, "f1_coupure") - 1234.0f) < 2.0f, "« Avant » rend le son et ses retouches");
    p.revenir();
    verifier (p.sonCourant() == bassePsy && ! p.sonModifie(), "un second « Avant » revient");

    // Compost.
    envoyerCode (p, codeDe (techno));
    attendreLeSon (p, basseTechno);
    verifier (p.sonCourant() == basseTechno, "le numero de Compost pose le son de ce preset");
    regler (p, "f1_coupure", 900.0f);
    envoyerCode (p, codeDe (techno));
    verifier (p.sonModifie(), "le meme numero, renvoye, laisse les retouches");
    regler (p, "cadenas", 1.0f);
    envoyerCode (p, codeDe (psy));
    verifier (p.sonCourant() == basseTechno && p.sonModifie(), "cadenas ferme : le son reste");
    regler (p, "cadenas", 0.0f);
    envoyerCode (p, codeDe (psy));
    verifier (p.sonCourant() == basseTechno, "cadenas rouvert : seul un nouveau numero change le son");
    envoyerCode (p, 15);
    verifier (p.sonCourant() == basseTechno, "l'esthetique d'un ancien Compost designe le meme preset : rien ne bouge");
    envoyerCode (p, 99);
    envoyerCode (p, 0);
    verifier (p.sonCourant() == basseTechno, "numero inconnu : rien");
    envoyerCode (p, codeDe (chillout));
    attendreLeSon (p, humus::rangDuSon (chillout, humus::Role::basse));
    verifier (p.sonCourant() == humus::rangDuSon (chillout, humus::Role::basse), "un nouveau numero change le son");
    regler (p, "role", 1.0f);
    envoyerCode (p, codeDe (house));
    verifier (p.sonCourant() == humus::rangDuSon (chillout, humus::Role::basse), "role Libre : Compost ne touche pas au son");

    // Le role choisi a la main.
    regler (p, "role", 3.0f);
    p.roleChoisi();
    attendreLeSon (p, humus::rangDuSon (chillout, humus::Role::nappe));
    verifier (p.sonCourant() == humus::rangDuSon (chillout, humus::Role::nappe), "un son non retouche suit le role, dans son preset");
    regler (p, "a_forme", 77.0f);
    regler (p, "role", 2.0f);
    p.roleChoisi();
    attendre (p, 250);
    verifier (p.sonCourant() == humus::rangDuSon (chillout, humus::Role::nappe), "un son retouche reste quand on change de role");

    // Un changement pendant une note tenue : la sortie s'efface puis revient, sans saut.
    {
        regler (p, "role", 3.0f);
        p.poserSon (humus::rangDuSon (psy, humus::Role::nappe));
        const auto note = juce::MidiMessage::noteOn (1, 60, 0.7f);
        bloc (p, &note);
        attendre (p, 400);
        const auto creux = [&] (int voulu) {
            float mini = 1.0f;
            for (int essais = 0; essais < 100 && p.sonCourant() != voulu; ++essais)
                laisserPasser (50, [&] { mini = std::min (mini, bloc (p)); });
            attendre (p, 100);
            return mini;
        };
        p.demanderSon (humus::rangDuSon (blues, humus::Role::nappe));
        verifier (creux (humus::rangDuSon (blues, humus::Role::nappe)) < 0.001f, "la sortie s'efface pendant le changement");
        verifier (bloc (p) > 0.005f, "la note tenue continue avec le nouveau son");
        p.demanderRetour();
        // La nappe de Psytrance respire (ondes, pompe) et joue bas dans le melange : sa crete sur une demi-seconde, pas un bloc au hasard.
        const float bas = creux (humus::rangDuSon (psy, humus::Role::nappe));
        float haut = 0.0f;
        for (int i = 0; i < 48; ++i)
            haut = std::max (haut, bloc (p));
        verifier (bas < 0.001f && haut > 0.003f, "« Avant » s'efface pareil", std::to_string (bas) + " " + std::to_string (haut));

        // Interface figee : le voile se leve tout seul. A l'export : pas de voile du tout.
        float repos = 1.0f; // le creux de cette nappe quand rien ne l'efface
        for (int i = 0; i < 40; ++i)
            repos = std::min (repos, bloc (p));
        p.demanderSon (humus::rangDuSon (blues, humus::Role::nappe));
        float fige = 0.0f, export_ = 1.0f;
        for (int i = 0; i < 40; ++i)
            fige = i < 24 ? (bloc (p), 0.0f) : std::max (fige, bloc (p)); // la nappe de Psytrance respire : sa crete, pas un bloc au hasard
        p.setNonRealtime (true);
        for (int i = 0; i < 40; ++i)
            export_ = std::min (export_, bloc (p));
        p.setNonRealtime (false);
        verifier (fige > 0.003f && export_ > 0.3f * repos && repos > 0.0f, "jamais de long silence : interface figee, export", std::to_string (fige) + " " + std::to_string (export_) + " " + std::to_string (repos));
        attendreLeSon (p, humus::rangDuSon (blues, humus::Role::nappe));

        // Compost change d'avis avant que le son soit pose.
        const int nappe15 = humus::rangDuSon (psy, humus::Role::nappe);
        envoyerCode (p, codeDe (psy));
        attendreLeSon (p, nappe15);
        p.suivreCompost (codeDe (techno));
        p.suivreCompost (codeDe (psy));
        attendre (p, 250);
        verifier (p.sonCourant() == nappe15, "aller-retour rapide de Compost : le dernier numero gagne");
        envoyer (p, codeDe (house));
        envoyer (p, 0);
        envoyer (p, 99);
        attendreLeSon (p, humus::rangDuSon (house, humus::Role::nappe));
        verifier (p.sonCourant() == humus::rangDuSon (house, humus::Role::nappe), "un numero inconnu ne chasse pas le bon");

        // Enregistre pendant l'attente : le numero sera redonne par Compost.
        p.suivreCompost (codeDe (chillout));
        juce::MemoryBlock milieu;
        p.getStateInformation (milieu);
        PluginProcessor q;
        q.prepareToPlay (48000.0, 512);
        q.poserSon (0);
        q.setStateInformation (milieu.getData(), (int) milieu.getSize());
        envoyerCode (q, codeDe (chillout));
        attendreLeSon (q, humus::rangDuSon (chillout, humus::Role::nappe));
        verifier (q.sonCourant() == humus::rangDuSon (chillout, humus::Role::nappe), "enregistre pendant l'attente : le son arrive a la reouverture");
        q.setStateInformation (milieu.getData(), (int) milieu.getSize());
        attendre (q, 150);
        verifier (! q.peutRevenir(), "« Avant » ne remonte pas a un autre projet");
    }

    // L'etat.
    p.poserSon (humus::rangDuSon (blues, humus::Role::nappe));
    p.suivreCompost (codeDe (blues));
    regler (p, "f1_coupure", 3000.0f);
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    PluginProcessor q;
    q.prepareToPlay (48000.0, 512);
    q.setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (q.sonCourant() == p.sonCourant() && q.sonModifie() && ! q.cadenasFerme(), "le projet garde le son, ses retouches et le cadenas");
    envoyerCode (q, codeDe (blues));
    verifier (q.sonModifie(), "projet rouvert : le numero deja recu ne recharge rien");

    // Un projet de la 0.5.0 : l'ancien numero vaut le preset qui l'a remplace, Baffle et Niveau sont neutres.
    if (auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize()))
    {
        xml->setAttribute ("version_etat", 6);
        xml->setAttribute ("son", "humus-blues-nappe");
        xml->setAttribute ("jeu_recu", 6);
        for (const auto* id : { "baffle", "niveau_son" })
            if (auto* e = xml->getChildByAttribute ("id", id))
                xml->removeChildElement (e, true);
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        PluginProcessor v;
        v.prepareToPlay (48000.0, 512);
        v.poserSon (0);
        v.setStateInformation (ancien.getData(), (int) ancien.getSize());
        envoyerCode (v, 6);
        envoyerCode (v, codeDe (humus::numeroDuPreset ("blues-lent"))); // le morceau jouait peut-etre un autre preset de cette esthetique
        verifier (v.sonCourant() == humus::rangDuSon (blues, humus::Role::nappe) && std::abs (valeur (v, "f1_coupure") - 3000.0f) < 5.0f
                      && valeur (v, "baffle") <= 0.0f && std::abs (valeur (v, "niveau_son")) < 0.01f,
                  "un projet de la 0.5.0 garde son son, avec l'ancien Compost comme avec le nouveau");
        envoyerCode (v, codeDe (techno));
        attendreLeSon (v, humus::rangDuSon (techno, humus::Role::nappe));
        verifier (v.sonCourant() == humus::rangDuSon (techno, humus::Role::nappe), "... et suit un nouveau preset");
    }

    // Un projet de la 0.4.0 : ni son, ni cadenas. Il se rouvre cadenas ferme.
    if (auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize()))
    {
        xml->setAttribute ("version_etat", 5);
        xml->removeAttribute ("son");
        xml->removeAttribute ("jeu_recu");
        for (auto* e = xml->getFirstChildElement(); e != nullptr; e = e->getNextElement())
            if (e->getStringAttribute ("id") == "cadenas")
            {
                xml->removeChildElement (e, true);
                break;
            }
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        PluginProcessor v;
        v.prepareToPlay (48000.0, 512);
        v.setStateInformation (ancien.getData(), (int) ancien.getSize());
        envoyerCode (v, codeDe (techno));
        verifier (v.cadenasFerme() && v.sonCourant() == -1 && std::abs (valeur (v, "f1_coupure") - 3000.0f) < 5.0f,
                  "un projet de la 0.4.0 garde son son, meme si Compost envoie un numero");
    }

    // Un Humus tout neuf : choisir un role donne un son.
    {
        PluginProcessor neuf;
        neuf.prepareToPlay (48000.0, 512);
        regler (neuf, "role", 3.0f);
        neuf.roleChoisi();
        attendreLeSon (neuf, humus::rangDuSon (humus::presetDeDepart, humus::Role::nappe));
        verifier (neuf.sonCourant() == humus::rangDuSon (humus::presetDeDepart, humus::Role::nappe), "Humus tout neuf : le role choisi apporte son son");

        PluginProcessor libre;
        libre.prepareToPlay (48000.0, 512);
        regler (libre, "role", 1.0f);
        envoyerCode (libre, codeDe (techno));
        regler (libre, "role", 3.0f);
        libre.roleChoisi();
        attendreLeSon (libre, humus::rangDuSon (techno, humus::Role::nappe));
        verifier (libre.sonCourant() == humus::rangDuSon (techno, humus::Role::nappe), "... dans le preset que Compost a deja annonce");
    }
}

/** Les roles a frappes dans le plugin : le kit, les notes, la courbe des FX, les reglages des voix laisses en place. */
void testerLesFrappes()
{
    const auto note = [] (int numero, bool debut) { return debut ? juce::MidiMessage::noteOn (10, numero, 0.8f) : juce::MidiMessage::noteOff (10, numero); };
    const auto crete = [] (PluginProcessor& p, int blocs) {
        float c = 0.0f;
        for (int i = 0; i < blocs; ++i)
            c = std::max (c, bloc (p));
        return c;
    };
    PluginProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.poserSon (humus::rangDuSon (techno, humus::Role::nappe));
    const float coupure = valeur (p, "f1_coupure");
    regler (p, "role", 7.0f);
    p.roleChoisi();
    attendreLeSon (p, humus::rangDuSon (techno, humus::Role::batterie));
    verifier (p.sonCourant() == humus::rangDuSon (techno, humus::Role::batterie) && juce::roundToInt (valeur (p, "kit")) == humus::Batterie::rangDuKit ("hangar"),
              "role Batterie : le kit du preset arrive");
    verifier (std::abs (valeur (p, "f1_coupure") - coupure) < 0.5f, "... et les reglages des voix restent");
    std::string muettes;
    for (const int n : { 36, 37, 38, 39, 42, 44, 45, 46, 49, 50, 51 })
    {
        const auto m = note (n, true);
        if (std::max (bloc (p, &m), crete (p, 20)) < 0.01f)
            muettes += std::to_string (n) + " ";
    }
    verifier (muettes.empty(), "chaque note de batterie de Compost sonne", muettes);
    std::uint32_t coups = 0;
    for (const auto& n : p.frappees)
        coups += n.load();
    p.essai = 0;
    bloc (p);
    verifier (coups == 11 && p.frappees[0].load() == 2, "chaque frappe se voit, un clic en fait une");
    regler (p, "p1_niveau", humus::niveauMuet);
    crete (p, 48000 * 13 / 512);
    const auto kick = note (36, true);
    bloc (p, &kick);
    verifier (crete (p, 40) < 1.0e-4f, "une piece tout en bas se tait");
    verifier (p.sonModifie(), "une piece retouchee se voit");

    // L'etat : le kit par son nom, les pieces.
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    if (auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize()))
    {
        if (auto* e = xml->getChildByAttribute ("id", "kit"))
            e->setAttribute ("value", 0.0); // comme si la Drum Machine avait range ses kits autrement
        juce::MemoryBlock autre;
        juce::AudioProcessor::copyXmlToBinary (*xml, autre);
        PluginProcessor q;
        q.setStateInformation (autre.getData(), (int) autre.getSize());
        q.prepareToPlay (48000.0, 512);
        const auto caisse = note (38, true);
        verifier (juce::roundToInt (valeur (q, "kit")) == humus::Batterie::rangDuKit ("hangar") && valeur (q, "p1_niveau") <= humus::niveauMuet + 0.01f
                      && std::max (bloc (q, &caisse), crete (q, 10)) > 0.01f,
                  "projet rouvert : le meme kit, et il sonne tout de suite");
    }

    // La saveur du kick : un preset de tekno l'apporte, le projet la garde, un projet d'avant garde le kick de son kit.
    {
        PluginProcessor q, r;
        q.prepareToPlay (48000.0, 512);
        regler (q, "role", 7.0f);
        q.poserSon (humus::rangDuSon (54, humus::Role::batterie));
        const int saveur = juce::roundToInt (valeur (q, "kick"));
        juce::MemoryBlock neuf;
        q.getStateInformation (neuf);
        r.setStateInformation (neuf.getData(), (int) neuf.getSize());
        verifier (saveur > 0 && juce::roundToInt (valeur (r, "kick")) == saveur && ! r.sonModifie(), "mentalcore apporte son kick, le projet le garde");
        if (auto xml = juce::AudioProcessor::getXmlFromBinary (neuf.getData(), (int) neuf.getSize()))
        {
            xml->setAttribute ("version_etat", 9);
            if (auto* e = xml->getChildByAttribute ("id", "kick"))
                xml->removeChildElement (e, true);
            juce::AudioProcessor::copyXmlToBinary (*xml, neuf);
            r.setStateInformation (neuf.getData(), (int) neuf.getSize());
        }
        verifier (juce::roundToInt (valeur (r, "kick")) == 0, "un projet d'avant garde le kick du kit");
        q.poserSon (humus::rangDuSon (humus::numeroDuPreset ("drum-and-bass"), humus::Role::batterie));
        verifier (juce::roundToInt (valeur (q, "kick")) == 0, "un preset sans saveur rend le kick du kit");
    }

    // FX : une montee suit la courbe, et la courbe ne deregle pas Eclat quand on revient a une voix.
    regler (p, "role", 8.0f);
    p.roleChoisi();
    attendreLeSon (p, humus::rangDuSon (techno, humus::Role::fx));
    const auto montee = note (39, true);
    bloc (p, &montee);
    float bas = 0.0f, haut = 0.0f;
    for (int i = 0; i < 120; ++i)
    {
        const auto c = juce::MidiMessage::controllerEvent (8, 74, i);
        (i < 40 ? bas : haut) = std::max (i < 40 ? bas : haut, bloc (p, &c));
    }
    verifier (haut > 2.0f * bas && haut > 0.02f, "role FX : la montee suit la courbe de Compost", std::to_string (bas) + " " + std::to_string (haut));
    const auto zero = juce::MidiMessage::controllerEvent (8, 74, 0);
    bloc (p, &zero);
    const auto fin = note (39, false);
    bloc (p, &fin);

    // Une montee tenue survit a un Souffle ferme cinq secondes, et ne survit pas a un changement de role.
    {
        PluginProcessor r;
        r.prepareToPlay (48000.0, 512);
        regler (r, "role", 8.0f);
        r.poserSon (humus::rangDuSon (techno, humus::Role::fx));
        bloc (r, &montee);
        const auto ferme = juce::MidiMessage::controllerEvent (8, 11, 0), ouvert = juce::MidiMessage::controllerEvent (8, 11, 127);
        bloc (r, &ferme);
        crete (r, 480);
        bloc (r, &ouvert);
        const float retour = crete (r, 50);
        verifier (retour > 0.02f, "FX : la montee est encore la quand le Souffle se rouvre", std::to_string (retour));
        regler (r, "role", 0.0f);
        crete (r, 48000 * 20 / 512);
        verifier (crete (r, 20) <= 0.0f, "FX : changer de role relache la montee");
        // Un kit que la Drum Machine n'a plus : le premier.
        juce::MemoryBlock avant;
        regler (r, "kit", 15.0f);
        r.getStateInformation (avant);
        if (auto xml = juce::AudioProcessor::getXmlFromBinary (avant.getData(), (int) avant.getSize()))
        {
            xml->setAttribute ("kit_nom", "disparu");
            juce::AudioProcessor::copyXmlToBinary (*xml, avant);
            r.setStateInformation (avant.getData(), (int) avant.getSize());
        }
        verifier (juce::roundToInt (valeur (r, "kit")) == 0, "un kit disparu laisse la place au premier");
    }
    const auto jouerNappe = [&] (PluginProcessor& r) {
        regler (r, "role", 3.0f);
        r.poserSon (humus::rangDuSon (techno, humus::Role::nappe));
        crete (r, 48000 * 13 / 512);
        const auto la = juce::MidiMessage::noteOn (5, 57, 0.7f);
        bloc (r, &la);
        return crete (r, 100);
    };
    PluginProcessor neuf;
    neuf.prepareToPlay (48000.0, 512);
    const float avecCourbe = jouerNappe (p), sansCourbe = jouerNappe (neuf);
    verifier (avecCourbe > 0.8f * sansCourbe, "retour a une voix : la courbe des FX n'a pas ferme le son",
              std::to_string (avecCourbe) + " " + std::to_string (sansCourbe));
}

/** Un hote qui joue. */
struct Hote final : public juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (120.0);
        i.setPpqPosition (noires);
        i.setIsPlaying (true);
        return i;
    }
    void avancer() { noires += 512.0 * 120.0 / (60.0 * 48000.0); }
    double noires = 0.0;
};

/** L'equilibre des huit voix : pose par le preset, apres les effets, absent d'un projet d'avant. */
void testerLEquilibre()
{
    bool bornes = true, utile = false;
    for (const auto& son : humus::sonsDUsine())
    {
        const float e = humus::equilibreDuSon (son);
        bornes = bornes && e >= -12.0f && e <= 6.0f;
        utile = utile || std::abs (e) > 0.05f;
    }
    verifier (bornes && utile && std::abs (humus::equilibreDuSon ({})) <= 0.0f, "equilibre : la table tient dans la course du reglage");
    const auto deLaTable = [] (int preset, humus::Role role) { return humus::equilibreDuSon (humus::sonsDUsine()[(size_t) humus::rangDuSon (preset, role)]); };
    // Chaque colonne va a sa voix : dans ces presets la premiere voix est nettement au-dessus de sa voisine de colonne.
    // Un ecart entre deux voix, pas un signe : depuis la 0.11.1 les huit voix jouent partout, plus aucune colonne n'est a zero.
    struct Attendu { const char* preset; humus::Role forte, faible; };
    bool range = true;
    for (const auto& a : { Attendu { "dub", humus::Role::basse, humus::Role::accords }, { "hitech", humus::Role::accords, humus::Role::arpege },
                           { "dub", humus::Role::arpege, humus::Role::melodie }, { "afrobeat", humus::Role::melodie, humus::Role::nappe },
                           { "dub", humus::Role::nappe, humus::Role::contrechant }, { "ska", humus::Role::batterie, humus::Role::contrechant },
                           { "country", humus::Role::fx, humus::Role::batterie } })
    {
        const int preset = humus::numeroDuPreset (a.preset);
        range = range && deLaTable (preset, a.forte) >= deLaTable (preset, a.faible) + 0.9f;
    }
    verifier (range, "equilibre : chaque colonne va a sa voix");

    const auto rendu = [] (humus::Role role, int note, float decibels, float volume = -6.0f) {
        const auto tas = std::make_unique<PluginProcessor>();
        auto& p = *tas;
        regler (p, "role", (float) (int) role);
        p.poserSon (humus::rangDuSon (psy, role));
        regler (p, "chene_dose", 60.0f); // une saturation : seul un gain place apres elle garde le timbre
        regler (p, "equilibre", decibels);
        regler (p, "volume", volume);
        p.prepareToPlay (48000.0, 512);
        const auto debut = juce::MidiMessage::noteOn (1, note, 0.9f);
        std::vector<float> s;
        for (int i = 0; i < 20; ++i)
        {
            juce::AudioBuffer<float> b (2, 512);
            juce::MidiBuffer midi;
            if (i == 0)
                midi.addEvent (debut, 0);
            p.processBlock (b, midi);
            s.insert (s.end(), b.getReadPointer (0), b.getReadPointer (0) + 512);
        }
        return s;
    };
    for (const auto& [role, note] : { std::pair { humus::Role::basse, 40 }, std::pair { humus::Role::batterie, 36 } })
    {
        const auto plein = rendu (role, note, 0.0f), baisse = rendu (role, note, -6.0f);
        const float gain = juce::Decibels::decibelsToGain (-6.0f);
        float ecart = 0.0f, crete = 0.0f;
        for (size_t i = 0; i < plein.size(); ++i)
        {
            ecart = juce::jmax (ecart, std::abs (baisse[i] - gain * plein[i]));
            crete = juce::jmax (crete, std::abs (plein[i]));
        }
        verifier (crete > 0.01f && ecart < 1.0e-4f * crete, role == humus::Role::basse ? "equilibre : apres les effets, le timbre ne bouge pas (basse)" : "... ni celui de la batterie",
                  std::to_string (ecart / crete));
    }

    {
        const auto plein = [&rendu] (float decibels) { return rendu (humus::Role::basse, 40, decibels, 0.0f); };
        const auto sans = plein (0.0f), avec = plein (6.0f);
        float ecart = 0.0f;
        for (size_t i = 0; i < sans.size(); ++i)
            ecart = juce::jmax (ecart, std::abs (avec[i] - sans[i]));
        // Pas au bit pres : 0 dB relu d'un parametre donne 1 a un arrondi pres, selon le compilateur.
        verifier (ecart < 1.0e-4f, "equilibre : Volume a 0 dB, il ne pousse pas la sortie plus haut", std::to_string (ecart));
    }

    // Un projet de la 0.10.1 ne porte pas ce reglage : 0 dB, meme ouvert par-dessus un son qui en a un.
    PluginProcessor p;
    p.prepareToPlay (48000.0, 512);
    regler (p, "role", 0.0f);
    p.poserSon (humus::rangDuSon (humus::numeroDuPreset ("dub"), humus::Role::basse));
    verifier (valeur (p, "equilibre") > 0.0f && ! p.sonModifie(), "un preset apporte son equilibre");
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    if (auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize()))
    {
        auto* e = xml->getChildByAttribute ("id", "equilibre");
        verifier (e != nullptr, "le projet garde l'equilibre");
        xml->removeChildElement (e, true);
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        p.setStateInformation (ancien.getData(), (int) ancien.getSize());
        verifier (std::abs (valeur (p, "equilibre")) < 0.01f, "un projet de la 0.10.1 se rouvre au meme niveau");
        envoyerCode (p, codeDe (humus::numeroDuPreset ("dub")));
        verifier (std::abs (valeur (p, "equilibre")) < 0.01f, "... meme si Compost redit son preset");
    }
}

/** Les effets de Canopee dans le plugin : anciens projets, presets, et le kick qui voyage par Boson. */
void testerLesEffets()
{
    static constexpr const char* doses[] = { "chene_dose", "tremble_dose", "saule_dose", "sequoia_dose", "pompe_dose" };
    const auto total = [] (PluginProcessor& p) {
        float t = 0.0f;
        for (const auto* id : doses)
            t += valeur (p, id);
        return t;
    };

    // La table : toutes les valeurs dans leur course, la basse sans queue, et chaque preset au moins un effet.
    bool bornes = true, basseSeche = true, chacun = true;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
    {
        float somme = 0.0f;
        for (int role = 0; role < humus::nombreDeRoles; ++role)
        {
            const auto e = humus::effetsDuPreset (humus::preset (n).id, (humus::Role) role);
            for (const float v : { e.chene.dose, e.chene.couleur, e.tremble.dose, e.saule.dose, e.saule.retours, e.saule.couleur, e.sequoia.dose, e.sequoia.taille, e.sequoia.couleur, e.pompe.dose })
                bornes = bornes && v >= 0.0f && v <= 1.0f;
            bornes = bornes && e.saule.retours <= 0.65f && e.sequoia.recul <= 0.2f && e.saule.pas < canopee::nombreDePas;
            if (role == (int) humus::Role::basse)
                basseSeche = basseSeche && e.saule.dose <= 0.0f && e.sequoia.dose <= 0.0f;
            somme += e.saule.dose + e.sequoia.dose;
        }
        chacun = chacun && somme > 0.0f;
    }
    verifier (bornes && basseSeche && chacun, "effets des presets : dans leur course, la basse sans queue, chaque preset a son espace");

    // Un projet de la 0.8.0, pose sur un preset : ses effets restent a zero et son son ne change pas d'un bit.
    const auto tasP = std::make_unique<PluginProcessor>(); // un Humus pese 240 Ko : la pile de Windows (1 Mo) n'en tient pas six
    auto& p = *tasP;
    p.prepareToPlay (48000.0, 512);
    regler (p, "role", 3.0f);
    p.poserSon (humus::rangDuSon (psy, humus::Role::nappe));
    verifier (total (p) > 0.0f && ! p.sonModifie(), "un preset apporte ses effets");
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    {
        const auto tasQ = std::make_unique<PluginProcessor>();
        auto& q = *tasQ;
        q.prepareToPlay (48000.0, 512);
        q.setStateInformation (etat.getData(), (int) etat.getSize());
        verifier (std::abs (total (q) - total (p)) < 0.01f && ! q.sonModifie(), "le projet garde ses effets");
    }
    if (auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize()))
    {
        xml->setAttribute ("version_etat", 8);
        juce::Array<juce::XmlElement*> aRetirer;
        for (auto* e : xml->getChildIterator())
            for (const auto* arbre : { "chene_", "tremble_", "saule_", "sequoia_", "pompe_" })
                if (e->getStringAttribute ("id").startsWith (arbre))
                    aRetirer.add (e);
        verifier (aRetirer.size() == 20, "vingt reglages d'effets dans l'etat");
        for (auto* e : aRetirer)
            xml->removeChildElement (e, true);
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        const auto tasV = std::make_unique<PluginProcessor>();
        auto& v = *tasV;
        v.prepareToPlay (48000.0, 512);
        v.poserSon (humus::rangDuSon (techno, humus::Role::melodie)); // un autre son, avec d'autres effets, etait la
        v.setStateInformation (ancien.getData(), (int) ancien.getSize());
        envoyerCode (v, codeDe (psy));
        verifier (total (v) <= 0.0f && v.sonCourant() == p.sonCourant(), "un projet d'avant les effets se rouvre sans effet, meme si Compost redit son preset");
    }

    // La pompe : un kick de Compost (un autre Humus, en Batterie), puis ceux des autres.
    droz::boson::Lien lien;
    const auto coup = [&lien] (droz::boson::Source source, double noires) {
        droz::boson::Evenement e;
        e.type = droz::boson::TypeEvenement::frappe;
        e.source = source;
        e.note = 36;
        e.valeur = 100;
        e.positionNoires = noires;
        lien.envoyer (e);
    };
    Hote hote;
    const auto tasNappe = std::make_unique<PluginProcessor>();
    auto& nappe = *tasNappe;
    const auto tasBatterie = std::make_unique<PluginProcessor>();
    auto& batterie = *tasBatterie;
    for (auto* q : { &nappe, &batterie })
    {
        q->setPlayHead (&hote);
        q->prepareToPlay (48000.0, 512);
    }
    regler (nappe, "role", 3.0f);
    regler (nappe, "pompe_dose", 100.0f);
    regler (nappe, "pompe_cible", 1.0f);
    regler (batterie, "role", 7.0f);
    regler (batterie, "cadenas", 1.0f);
    envoyer (batterie, codeDe (psy)); // Compost est la : le kick part en son nom
    const auto accord = juce::MidiMessage::noteOn (1, 60, 0.8f); // sans son a baisser, les effets dorment
    regler (nappe, "geste", 3.0f);
    bloc (nappe, &accord);
    // Rend la plus petite ouverture de la pompe sur `blocs` blocs.
    const auto jouer = [&] (int blocs, bool frapper) {
        float mini = 1.0f;
        for (int i = 0; i < blocs; ++i)
        {
            const auto kick = juce::MidiMessage::noteOn (1, 36, 0.9f);
            bloc (nappe);
            bloc (batterie, frapper && i == 0 ? &kick : nullptr);
            mini = juce::jmin (mini, nappe.ouverturePompe.load());
            hote.avancer();
        }
        return mini;
    };
    verifier (jouer (50, false) > 0.999f, "pompe : sans kick, le son reste entier");
    const float parCompost = jouer (60, true);
    verifier (parCompost < 0.4f && nappe.sourceDuKick.load() == 1, "pompe : le kick d'un Humus Batterie baisse le son d'un autre Humus", std::to_string (parCompost) + " " + std::to_string (nappe.sourceDuKick.load()) + " " + std::to_string (batterie.frappees[0].load()));
    coup (droz::boson::Source::drumSequencer, hote.noires);
    verifier (jouer (40, false) > 0.999f && nappe.sourceDuKick.load() == 1, "pompe : Compost joue, le Drum Sequencer ne compte pas");
    jouer (800, false); // plus de huit secondes sans Compost
    coup (droz::boson::Source::drumSequencer, hote.noires);
    verifier (jouer (40, false) < 0.4f && nappe.sourceDuKick.load() == 2, "pompe : sans Compost, le kick du Drum Sequencer compte");
    const auto tasSeule = std::make_unique<PluginProcessor>();
    auto& seule = *tasSeule;
    seule.setPlayHead (&hote);
    seule.prepareToPlay (48000.0, 512);
    regler (seule, "role", 7.0f);
    const auto kick = juce::MidiMessage::noteOn (1, 36, 0.9f);
    bloc (seule, &kick);
    seule.setPlayHead (nullptr);
    verifier (jouer (40, false) < 0.4f && nappe.sourceDuKick.load() == 3, "pompe : un Humus Batterie sans Compost compte aussi, sans se dire Compost");
    for (auto* q : { &nappe, &batterie })
        q->setPlayHead (nullptr);

    // Cosmogony prepare un drop : les queues s'ouvrent, sauf si Compost est la.
    const auto queue = [&lien] (bool montee, bool compost) {
        constexpr std::uint64_t instance = 77;
        Hote h;
        h.noires = 14.0;
        const auto tasQ = std::make_unique<PluginProcessor>();
        auto& q = *tasQ;
        q.setPlayHead (&h);
        q.prepareToPlay (48000.0, 512);
        regler (q, "role", 3.0f);
        regler (q, "cadenas", 1.0f);
        regler (q, "sequoia_dose", 50.0f);
        regler (q, "volume", 0.0f);
        if (compost)
            envoyer (q, codeDe (psy));
        droz::boson::Etat e;
        e.drop = montee ? droz::boson::PhaseDrop::montee : droz::boson::PhaseDrop::aucun;
        e.monteeMesures = 4;
        e.mesureImpact = 16.0;
        float crete = 0.0f;
        const auto debut = juce::MidiMessage::noteOn (1, 60, 0.8f), fin = juce::MidiMessage::noteOff (1, 60);
        for (int i = 0; i < 80; ++i)
        {
            lien.devenirMeneur (instance, juce::Time::getMillisecondCounter() + 1);
            lien.publier (e);
            const float ici = bloc (q, i == 0 ? &debut : i == 20 ? &fin : nullptr);
            if (i >= 70) // la note est finie depuis une demi-seconde
                crete = juce::jmax (crete, ici);
            h.avancer();
        }
        lien.quitterMeneur (instance);
        q.setPlayHead (nullptr);
        return crete;
    };
    const float calme = queue (false, false), monte = queue (true, false), devant = queue (true, true);
    verifier (monte > 1.2f * calme, "Cosmogony : la montee ouvre les queues", std::to_string (calme) + " " + std::to_string (monte));
    verifier (std::abs (devant - calme) < 0.2f * calme, "... mais Compost passe devant", std::to_string (devant));
}

/** L'interface : la grille s'ouvre d'un clic sur le nom, une case pose son son. `image` garde une capture grille ouverte. */
void testerLaGrille (const juce::String& image)
{
    PluginProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.poserSon (humus::rangDuSon (psy, humus::Role::basse));
    std::unique_ptr<juce::AudioProcessorEditor> fenetre (p.createEditor());
    fenetre->setSize (PluginEditor::largeurBase, PluginEditor::hauteurBase);
    std::function<juce::TextButton*(juce::Component&, const juce::String&)> trouver = [&] (juce::Component& c, const juce::String& nom) -> juce::TextButton* {
        for (auto* enfant : c.getChildren())
        {
            if (auto* b = dynamic_cast<juce::TextButton*> (enfant); b != nullptr && b->getButtonText().startsWith (nom))
                return b;
            if (auto* b = trouver (*enfant, nom))
                return b;
        }
        return nullptr;
    };
    attendre (p, 300);
    const auto nomDe = [] (int numero) { return juce::String::fromUTF8 (humus::preset (numero).nom); };
    auto* nom = trouver (*fenetre, nomDe (psy));
    verifier (nom != nullptr, "l'en-tete montre le nom du preset");
    if (nom == nullptr)
        return;
    nom->onClick();
    auto* boite = trouver (*fenetre, nomDe (techno));
    verifier (boite != nullptr && boite->getParentComponent()->isVisible(), "un clic sur le nom ouvre la grille");
    if (boite != nullptr)
        boite->onClick();
    attendreLeSon (p, humus::rangDuSon (techno, humus::Role::basse));
    attendre (p, 300);
    verifier (p.sonCourant() == humus::rangDuSon (techno, humus::Role::basse) && nom->getButtonText().startsWith (nomDe (techno)), "une case pose son son et l'en-tete suit");
    // Les fleches suivent le tempo, comme la grille, et pas le numero : les presets recents ont les plus grands.
    if (auto* fleche = trouver (*fenetre, ">"))
    {
        std::set<int> passes { techno };
        int tempo = humus::preset (techno).tempo;
        bool monte = true;
        for (int i = 0; i < 6; ++i)
        {
            fleche->onClick();
            const int voulu = humus::sonsDUsine()[(size_t) p.sonVoulu()].preset;
            monte = monte && humus::preset (voulu).tempo >= tempo && passes.insert (voulu).second;
            tempo = humus::preset (voulu).tempo;
        }
        verifier (monte, "la fleche va vers le plus rapide, sans repasser au meme preset");
        boite->onClick();
        attendreLeSon (p, humus::rangDuSon (techno, humus::Role::basse));
        attendre (p, 300);
    }
    const auto photo = [&] (const juce::String& suite) {
        if (image.isEmpty())
            return;
        const juce::File f (image);
        juce::FileOutputStream sortie { f.getSiblingFile (f.getFileNameWithoutExtension() + suite + ".png") };
        sortie.setPosition (0);
        sortie.truncate();
        juce::PNGImageFormat().writeImageToStream (fenetre->createComponentSnapshot (fenetre->getLocalBounds(), true, 2.0f), sortie);
    };
    photo ({});
    // Les variantes : recliquer sur le preset choisi passe au son suivant, et revient au premier.
    if (auto* groovy = trouver (*fenetre, nomDe (humus::numeroDuPreset ("psy-groovy"))))
    {
        const int numero = humus::numeroDuPreset ("psy-groovy"), combien = humus::nombreDeVariantes (numero, humus::Role::basse);
        bool tour = combien > 1;
        for (int i = 0; i <= combien; ++i)
        {
            const int rang = humus::rangDuSon (numero, humus::Role::basse, i % combien + 1);
            groovy->onClick();
            attendreLeSon (p, rang);
            attendre (p, 200);
            tour = tour && p.sonCourant() == rang;
            if (i == 1)
                photo ("-variantes");
        }
        verifier (tour, "recliquer sur un preset passe d'une variante a l'autre");
        boite->onClick();
        attendreLeSon (p, humus::rangDuSon (techno, humus::Role::basse));
    }
    else
        verifier (false, "Psy groovy est dans la grille");
    if (auto* fermer = trouver (*fenetre, "Fermer"))
        fermer->onClick();

    // Les huit roles sont a un clic, et chacun montre ses reglages.
    for (const auto& [libelle, role] : { std::pair { "Accords", humus::Role::accords }, { "Arpège", humus::Role::arpege }, { "Mélodie", humus::Role::melodie },
                                         { "Nappe", humus::Role::nappe }, { "Contrechant", humus::Role::contrechant }, { "Batterie", humus::Role::batterie },
                                         { "FX", humus::Role::fx }, { "Basse", humus::Role::basse } })
    {
        auto* b = trouver (*fenetre, juce::String::fromUTF8 (libelle));
        verifier (b != nullptr && b->isShowing() == fenetre->isShowing(), std::string ("bouton de role ") + libelle);
        if (b == nullptr)
            continue;
        b->onClick();
        attendreLeSon (p, humus::rangDuSon (techno, role));
        attendre (p, 300);
        verifier (p.sonCourant() == humus::rangDuSon (techno, role), std::string ("... pose le son du preset : ") + libelle);
        // La plante ecoute la sortie : une note remplit l'anneau et compte pour la graine.
        const auto notes = p.notesJouees.load();
        const bool frappes = PluginProcessor::joueDesFrappes (role);
        for (const int note : { 36, 43, 48, 51, 55, 60 })
        {
            const auto m = juce::MidiMessage::noteOn (1, frappes || role == humus::Role::accords ? note : 36 + note / 12, 0.9f);
            bloc (p, &m);
            attendre (p, 35);
        }
        float crete = 0.0f;
        for (const auto& v : p.ecoute[0])
            crete = juce::jmax (crete, std::abs (v.load()));
        verifier (p.notesJouees.load() >= notes + (frappes ? 1u : 6u) && crete > 0.001f, std::string ("... la plante entend ses notes : ") + libelle);
        photo ("-" + juce::String ((int) role));
        const auto fin = juce::MidiMessage::allNotesOff (1);
        bloc (p, &fin);
        for (int note = 0; note < 128; ++note)
        {
            const auto m = juce::MidiMessage::noteOff (1, note);
            bloc (p, &m);
        }
    }
    if (auto* b = trouver (*fenetre, "Libre"); b != nullptr && image.isNotEmpty())
    {
        b->onClick();
        attendre (p, 100);
        photo ("-libre");
    }
    fenetre.reset();
    const auto tete = p.teteEcoute.load();
    attendre (p, 30);
    verifier (p.ecoutes.load() == 0 && p.teteEcoute.load() == tete, "fenetre fermee : le son n'est plus copie pour l'ecran");
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String image (argc > 1 ? argv[1] : "");
    testerLaTable();
    testerLaBanqueDeCompost();
    testerLesVariantesDeCompost();
    std::thread essai ([image] {
        prise = std::make_unique<juce::MessageManagerLock>();
        testerLePlugin();
        testerLeCodeDesVariantes();
        testerLesFrappes();
        testerLEquilibre();
        testerLesEffets();
        testerLaGrille (image);
        prise.reset();
        juce::MessageManager::getInstance()->stopDispatchLoop();
    });
    juce::MessageManager::getInstance()->runDispatchLoop();
    essai.join();
    std::printf (echecs == 0 ? "\nTous les tests passent.\n" : "\n%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
