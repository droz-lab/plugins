// Etape BE (CHAINE-7.md ; regles retouche-clip, retouche-ligne, retouche-accords) : les retouches faites dans Live. Un
// clip MIDI glisse sur la fenetre du chef est relu par le moteur (compost::lireClip), ses notes rangees par role, puis :
// une ligne prend les notes du clip (Retouches, dans les reglages : le chef recompose et les roles d'apres se refont
// autour) ; les accords sont reconnus case par case (cases imposees) et leurs notes imposees (etape Z) si la conduite les
// tient. Fil de message seulement, rien dans processBlock ni pendant la lecture d'un etat.

#include "ProcesseurCommun.h"
#include "Savoir.h"

#include "compost/retouche.h"

#include <algorithm>
#include <cmath>

namespace
{
juce::String utf8 (const std::string& t) { return juce::String::fromUTF8 (t.c_str()); }
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }

const char* nomDuRole (int partie)
{
    switch (partie)
    {
        case compost_plugin::partieBasse: return "basse";
        case compost_plugin::partieAccords: return "accords";
        case compost_plugin::partieArpege: return "arpege";
        case compost_plugin::partieMelodie: return "melodie";
        case compost_plugin::partieBatterie: return "batterie";
        case compost_plugin::partieNappe: return "nappe";
        case compost_plugin::partieContrechant: return "contrechant";
        case compost_plugin::partieFx: return "fx"; // etape CF : jamais retouche (separerRoles l'ecarte)
        default: return "accords";
    }
}

int partieDuRole (const std::string& role)
{
    for (int p = 0; p < compost_plugin::nbRoles; ++p)
        if (role == nomDuRole (p))
            return p;
    return -1;
}

const char* nomAffiche (int partie)
{
    switch (partie)
    {
        case compost_plugin::partieBasse: return "Basse";
        case compost_plugin::partieArpege: return "Arpège";
        case compost_plugin::partieMelodie: return "Mélodie";
        case compost_plugin::partieBatterie: return "Batterie";
        case compost_plugin::partieNappe: return "Nappe";
        case compost_plugin::partieContrechant: return "Contrechant";
        case compost_plugin::partieFx: return "FX";
        default: return "Accords";
    }
}
} // namespace

juce::File PluginProcessor::dernierClipEcrit() const
{
    const juce::ScopedLock v (verrouClip);
    return clipEcrit;
}

compost_plugin::Retouches PluginProcessor::retouchesCourantes() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return retouches;
}

bool PluginProcessor::retoucherClip (const juce::File& fichier, int roleParDefaut, juce::String& message)
{
    if (fichier == dernierClipEcrit())
    {
        message = utf8 ("C'est le clip que Compost vient d'exporter : rien à relire.");
        return false;
    }
    if (! fichier.existsAsFile() || fichier.getSize() > 4 * 1024 * 1024)
    {
        message = utf8 ("Clip introuvable ou de plus de 4 Mo.");
        return false;
    }
    juce::MemoryBlock bloc;
    if (! fichier.loadFileAsData (bloc))
    {
        message = utf8 ("Clip illisible.");
        return false;
    }
    const auto* o = static_cast<const std::uint8_t*> (bloc.getData());
    return retoucherClip (std::vector<std::uint8_t> (o, o + bloc.getSize()), roleParDefaut, message);
}

bool PluginProcessor::retoucherClip (const std::vector<std::uint8_t>& octets, int roleParDefaut, juce::String& message)
{
    using namespace compost_plugin;
    Reglages r;
    if (! reglagesDuChef (r))
    {
        message = utf8 ("Pupitre : glisse le clip sur la fenêtre du chef (c'est lui qui compose).");
        return false;
    }
    const auto clip = compost::lireClip (octets);
    if (! clip)
    {
        message = utf8 (clip.erreur);
        return false;
    }
    const auto table = tableVue();
    const double mesure = vuMesureNoires.load();
    const double npc = noiresParCase (table, mesure);
    if (table.cases <= 0 || table.cases > casesMax || ! (npc > 0.0))
    {
        message = utf8 ("Le chef n'a pas encore composé : relancer quand le cycle joue.");
        return false;
    }
    const auto roles = compost::separerRoles (clip, nomDuRole (juce::jlimit (0, nbRoles - 1, roleParDefaut)));
    if (roles.empty())
    {
        message = utf8 ("Le clip n'a aucune note.");
        return false;
    }
    const double longueur = table.cases * npc; // le cycle, en noires
    auto nouvelles = r.retouches;
    juce::StringArray fait, refus;
    std::vector<compost::NoteClip> basse;
    for (const auto& x : roles)
        if (x.role == "basse")
            basse = x.notes;

    // Les lignes : les notes du premier tour du cycle, en cases de la table.
    for (const auto& x : roles)
    {
        const int partie = partieDuRole (x.role);
        const int k = rangDeRetouche (partie);
        if (k < 0)
            continue;
        LigneRetouche l;
        l.cases = static_cast<std::int16_t> (table.cases);
        int dehors = 0;
        for (const auto& n : x.notes)
        {
            if (n.debut >= longueur - 1.0e-6)
            {
                ++dehors;
                continue;
            }
            if (l.n >= notesRetoucheMax)
                break;
            auto& d = l.notes[static_cast<size_t> (l.n++)];
            d.debut = static_cast<float> (n.debut / npc);
            d.fin = static_cast<float> (std::min (n.fin, longueur) / npc);
            d.hauteur = static_cast<std::uint8_t> (juce::jlimit (0, 127, n.hauteur));
            // La force de la table : la lecture et Clip jouent velocite du role x force / 85 (la batterie : la force) ; on
            // prend la plus petite force qui redonne la velocite du clip (sinon elle monterait a chaque aller-retour).
            const int ref = juce::jlimit (1, 127, velociteDe (partie));
            const int v = juce::jlimit (1, 127, n.force);
            d.force = static_cast<std::uint8_t> (partie == partieBatterie ? v : juce::jlimit (1, 127, (v * compost::forceAttaque + ref - 1) / ref));
        }
        const int dedans = static_cast<int> (x.notes.size()) - dehors;
        if (dedans > notesRetoucheMax)
        {
            refus.add (utf8 (nomAffiche (partie)) + utf8 (" : ") + juce::String (dedans) + utf8 (" notes, ")
                       + juce::String (notesRetoucheMax) + utf8 (" au plus"));
            continue;
        }
        if (l.n == 0)
        {
            refus.add (utf8 (nomAffiche (partie)) + utf8 (" : aucune note dans le cycle"));
            continue;
        }
        nouvelles.lignes[static_cast<size_t> (k)] = l;
        fait.add (utf8 (nomAffiche (partie)) + utf8 (" : ") + juce::String (l.n) + utf8 (" notes du clip")
                  + (dehors > 0 ? utf8 (" (") + juce::String (dehors) + utf8 (" après le cycle laissées)") : juce::String()));
    }

    // Les accords : un accord par case du cycle (le premier passage), dans le mode et la tonique que la table joue.
    std::vector<std::string> chiffrages;
    std::vector<std::vector<int>> notesDeCase;
    const auto* accords = [&]() -> const std::vector<compost::NoteClip>* {
        for (const auto& x : roles)
            if (x.role == "accords")
                return &x.notes;
        return nullptr;
    }();
    if (accords != nullptr)
    {
        const auto& base = baseEmbarquee();
        const auto* mode = table.gamme >= 0 && table.gamme < nbModes ? base.mode (modesDuPlugin[table.gamme]) : nullptr;
        const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
        const int n = juce::jlimit (0, accordsMax, r.accords);
        if (systeme == nullptr || n <= 0)
            refus.add (utf8 ("Accords : mode inconnu"));
        else
        {
            chiffrages.assign (static_cast<size_t> (n), {});
            notesDeCase.assign (static_cast<size_t> (n), {});
            for (int i = 0; i < n; ++i)
            {
                // La premiere suite de cases de la table qui joue la case i du cycle.
                int k0 = -1, k1 = -1;
                for (int k = 0; k < table.cases; ++k)
                    if (caseDuCycle (table, k) == i)
                    {
                        if (k0 < 0)
                            k0 = k1 = k;
                        else if (k == k1 + 1)
                            k1 = k;
                        else
                            break;
                    }
                if (k0 < 0)
                    continue;
                const double a = k0 * npc, b = (k1 + 1) * npc;
                std::vector<std::pair<int, double>> sons;
                for (const auto& x : *accords)
                    if (const double d = std::min (b, x.fin) - std::max (a, x.debut); d > 1.0e-6)
                        sons.push_back ({ x.hauteur, d });
                int grave = -2; // la basse est un role a part : sans sa ligne dans le clip, etat fondamental
                for (const auto& x : basse)
                    if (x.debut <= a + (b - a) / 8.0 + 1.0e-6 && x.fin > a + 1.0e-6)
                        grave = grave < 0 ? x.hauteur : std::min (grave, x.hauteur);
                if (grave >= 0)
                    sons.push_back ({ grave, (b - a) / 2.0 });
                const auto reconnu = compost::reconnaitreAccord (*systeme, mode->degres, table.tonique, sons, grave);
                if (reconnu.chiffrage.empty())
                    continue;
                chiffrages[static_cast<size_t> (i)] = reconnu.chiffrage;
                // Les notes de l'accord qui sonnent au debut de la case (ou y attaquent dans son premier huitieme).
                std::vector<bool> son (12, false);
                for (int c : compost::classesAccord (*systeme, reconnu.accord))
                    son[static_cast<size_t> (((c + table.tonique) % 12 + 12) % 12)] = true;
                auto& h = notesDeCase[static_cast<size_t> (i)];
                for (const auto& x : *accords)
                    if (x.debut <= a + (b - a) / 8.0 + 1.0e-6 && x.fin > a + 1.0e-6 && son[static_cast<size_t> (x.hauteur % 12)]
                        && std::find (h.begin(), h.end(), x.hauteur) == h.end())
                        h.push_back (x.hauteur);
                std::sort (h.begin(), h.end());
                if (static_cast<int> (h.size()) > voixTable - 1) // trois voix d'accord : les plus hautes
                    h.erase (h.begin(), h.end() - (voixTable - 1));
            }
        }
    }
    int casesReconnues = 0;
    for (const auto& c : chiffrages)
        casesReconnues += c.empty() ? 0 : 1;
    if (fait.isEmpty() && casesReconnues == 0)
    {
        message = refus.isEmpty() ? utf8 ("Rien à reprendre dans ce clip.") : refus.joinIntoString (" ; ") + ".";
        return false;
    }

    // Avant de toucher a quoi que ce soit : la conduite tient-elle les notes ? (la case est imposee, les notes aussi)
    auto essai = r;
    essai.retouches = nouvelles;
    juce::String accordsDit;
    int imposees = 0;
    if (casesReconnues > 0)
    {
        for (size_t i = 0; i < chiffrages.size(); ++i)
            if (! chiffrages[i].empty())
                saisir (essai.cases[i], chiffrages[i]);
        essai.choix = {}; // les cases imposees font la progression
        const auto& base = baseEmbarquee();
        const auto poser = [&] (bool toutes) {
            auto e = essai;
            for (size_t i = 0; i < chiffrages.size(); ++i)
            {
                if (chiffrages[i].empty())
                    continue;
                e.parCase.note[i] = {};
                e.parCase.noteSur[i] = {};
                const auto& h = notesDeCase[i];
                if (h.empty())
                    continue;
                const auto cle = cleDeNote (e, static_cast<int> (i));
                if (cle.empty() || cle.size() >= static_cast<size_t> (chiffrageMax))
                    continue;
                saisir (e.parCase.noteSur[i], cle);
                for (size_t v = 0; v < h.size(); ++v)
                    if (toutes || v + 1 == h.size())
                        e.parCase.note[i][static_cast<size_t> (voixTable - static_cast<int> (h.size()) + static_cast<int> (v))]
                            = static_cast<std::uint8_t> (h[v]);
            }
            return e;
        };
        std::string erreur;
        auto avec = poser (true);
        if (conduitePossible (base, avec, erreur))
            essai = avec;
        else if (avec = poser (false); conduitePossible (base, avec, erreur))
        {
            essai = avec;
            accordsDit = utf8 (" (la conduite ne tient pas toutes les notes : la note haute seule)");
        }
        else
        {
            auto sans = poser (false);
            for (size_t i = 0; i < chiffrages.size(); ++i)
                if (! chiffrages[i].empty())
                {
                    sans.parCase.note[i] = {};
                    sans.parCase.noteSur[i] = {};
                }
            if (! conduitePossible (base, sans, erreur))
            {
                message = utf8 ("Accords reconnus mais la piece ne se compose pas : ") + utf8 (erreur);
                return false;
            }
            essai = sans;
            accordsDit = utf8 (" (la conduite ne tient pas les notes : les accords seuls)");
        }
        for (size_t i = 0; i < chiffrages.size(); ++i)
            for (auto h : essai.parCase.note[i])
                imposees += ! chiffrages[i].empty() && h != 0 ? 1 : 0;
        juce::StringArray liste;
        for (const auto& c : chiffrages)
            liste.add (c.empty() ? juce::String ("?") : utf8 (c));
        fait.insert (0, utf8 ("Accords : ") + liste.joinIntoString (" ") + utf8 (", ") + juce::String (imposees)
                            + utf8 (" notes imposées") + accordsDit);
    }

    auto avant = std::make_unique<AvantRetouche>(); // hors du verrou : pas d'allocation sous un SpinLock
    {
        const juce::SpinLock::ScopedLockType v (verrouCases);
        avant->rempli = true;
        avant->retouches = retouches;
        avant->saisies = saisies;
        avant->parCases = parCases;
        avant->choisie = choisie;
        std::swap (avantRetouche, avant); // l'ancien part avec "avant", detruit hors du verrou
        retouches = essai.retouches;
        if (casesReconnues > 0)
        {
            for (size_t i = 0; i < chiffrages.size(); ++i)
                if (! chiffrages[i].empty())
                {
                    saisies[i] = essai.cases[i];
                    parCases.note[i] = essai.parCase.note[i];
                    parCases.noteSur[i] = essai.parCase.noteSur[i];
                }
            choisie = {};
        }
        historiqueNotes.clear(); // l'annulation des notes ne remonte pas au-dela d'une retouche
    }
    message = utf8 ("Retouche : ") + fait.joinIntoString (" ; ")
              + (refus.isEmpty() ? juce::String() : utf8 (" ; pas repris : ") + refus.joinIntoString (" ; ")) + ".";
    return true;
}

bool PluginProcessor::peutAnnulerRetouche() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return avantRetouche != nullptr && avantRetouche->rempli;
}

bool PluginProcessor::annulerRetouche()
{
    std::unique_ptr<AvantRetouche> fait; // detruit hors du verrou
    const juce::SpinLock::ScopedLockType v (verrouCases);
    if (avantRetouche == nullptr || ! avantRetouche->rempli)
        return false;
    retouches = avantRetouche->retouches;
    saisies = avantRetouche->saisies;
    parCases = avantRetouche->parCases;
    choisie = avantRetouche->choisie;
    std::swap (fait, avantRetouche);
    return true;
}

void PluginProcessor::oublierAnnulationRetouche()
{
    std::unique_ptr<AvantRetouche> vieux; // detruit hors du verrou
    const juce::SpinLock::ScopedLockType v (verrouCases);
    std::swap (vieux, avantRetouche);
}

void PluginProcessor::oublierRetouches (int role)
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    if (role < 0)
    {
        retouches = {};
        return;
    }
    if (const int k = compost_plugin::rangDeRetouche (role); k >= 0)
        retouches.lignes[static_cast<size_t> (k)] = {};
}
