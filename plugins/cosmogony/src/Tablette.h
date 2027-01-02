// Tablette (TouchOSC) : tous les VST de la serie du live sur une ou plusieurs tablettes, par le seul port OSC de
// Cosmogony. Les plugins publient leurs parametres dans droz/telecommande.h ; ici, on les traduit en adresses nommees et
// on renvoie les valeurs. Tout se passe sur le fil du Recepteur, jamais sur le fil audio.
//
// Une place stable par plugin ouvert : ds1..4, dm1..2, orb1..12, bio1..8, ore1..6 (et cosmo). La place d'un plugin est gardee
// dans le projet : l'Orbiter de la basse reste orb2 d'une ouverture a l'autre, quel que soit l'ordre de chargement.
// Limite : deux pistes dupliquees dans l'hote ont la meme identite ; elles peuvent echanger leurs places a la reouverture.
//
// La tablette envoie :
//   /droz/bonjour s        les places qu'elle montre, separees par des virgules (toutes les 2 s, et a chaque page)
//   /droz/<place>/<id> f   regle un parametre (0-1) ; <id>/pas f (+1, -1), <id>/bascule, <id>/choix i (a partir de 0)
//   /droz/<place>/cmd/<nom> [i]   une commande de la carte commune (droz/gestes.h) ; cmd/note i pour les notes propres
//   /droz/piste/N/coupe|solo|fige|regenerer   ligne N du panneau Pistes
//   /droz/looper/rec [i], /longueur i (+1, -1), /annuler (la derniere prise), /vider, /prise/N/muet, /prise/N/effacer
// Elle recoit :
//   /droz/<place>/<id> f s        valeur et texte affiche
//   /droz/<place>/nom s s i       nom, role (Orbiter), 1 = ouvert
//   /droz/<place>/memoires i i    cases pleines (un bit par case), case active (1-16, 0 = aucune) ; /memoire/N s : nom
//   /droz/<place>/etiquette/N s   textes du plugin (droz/telecommande.h)
//   /droz/dmN/seq i               le sequenceur de cette Drum Machine est a la place ds<i> (0 = eteint)
//   /droz/live/looper i i i       Rec, longueur des prochaines prises (mesures), nombre de prises
//   /droz/live/prise/N s s i      N de 1 a 6 : plugin, reglage, etat (0 vide, 1 attend, 2 enregistre, 3 boucle, 4 coupee)
//   /droz/live/prise/N/avance f   ou en est la prise (0-1)
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <droz/telecommande.h>
#include <droz/gestes.h>
#include <droz/osc.h>
#include <droz/scenes.h>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace cosmo
{
namespace bt = droz::boson::tele;

class Tablette
{
public:
    enum Famille { ds = 0, dm, orb, bio, ore, nbFamilles };
    static constexpr const char* prefixes[nbFamilles] = { "ds", "dm", "orb", "bio", "ore" };
    static constexpr int placesParFamille[nbFamilles] = { 4, 2, 12, 8, 6 };
    static constexpr int nbPlaces = 32, maxTablettes = 4, maxVues = 8;
    static constexpr int parTour = 80;       // messages de valeurs par tablette et par tour (30 tours par seconde)

    /** Un message de retour, envoye seulement s'il a change (et de temps en temps, le reseau peut en perdre). */
    using Emettre = std::function<void (droz::osc::Message&)>;

    std::vector<juce::AudioProcessorParameterWithID*> parametresCosmo;   // ceux de Cosmogony lui-meme (place « cosmo »)
    std::function<void (int, float)> reglerCosmo;                        // indice dans parametresCosmo, valeur 0-1
    std::function<void (int)> commanderCosmo;                            // note de la carte commune
    std::function<void (int, const juce::String&, bool, bool)> piloter;  // ligne, action, oui, bascule
    std::function<void (const juce::String&, float, bool)> looper;       // ce qui suit /droz/looper/, valeur, sans valeur
    std::function<void (uint64_t, int)> pasDePrise;                      // un menu ou un preset (Mappeur, numero ; 0, -1 = tous) : pas un mouvement a boucler
    std::function<void (const Emettre&)> remplirLive;                    // l'etat du live, pour toutes les pages

    static bool pourNous (const char* adresse) noexcept { return std::strncmp (adresse, "/droz/", 6) == 0; }

    //==== Reception ==================================================================================================
    /** Une machine a parle (n'importe quel message) : elle recoit les retours. Au plus 4 ; la plus muette cede sa place. */
    void voir (const juce::String& ip, uint64_t ms)
    {
        for (auto& c : clients)
            if (c.ip == ip)
            {
                if (ms > c.vuMs + 5000) // elle revient d'une coupure : tout lui renvoyer
                    c.envoyes.clear(), c.gardes.clear();
                c.vuMs = ms;
                return;
            }
        if ((int) clients.size() >= maxTablettes)
            clients.erase (std::min_element (clients.begin(), clients.end(), [] (const auto& a, const auto& b) { return a.vuMs < b.vuMs; }));
        clients.push_back ({});
        clients.back().ip = ip;
        clients.back().vuMs = ms;
    }

    void recevoir (droz::osc::Lecteur& l, const juce::String& ip, uint64_t ms)
    {
        const juce::String chemin (l.adresse() + 6);
        const juce::String types (l.types());
        if (chemin == "bonjour")
        {
            if (types.startsWith ("s"))
                saluer (ip, juce::String::fromUTF8 (l.texte()));
            return;
        }
        float v = 1.0f;
        if (types.startsWith ("f")) v = l.flottant();
        else if (types.startsWith ("i")) v = (float) l.entier();
        if (! std::isfinite (v))
            return;
        const auto place = chemin.upToFirstOccurrenceOf ("/", false, false);
        const auto reste = chemin.fromFirstOccurrenceOf ("/", false, false);
        if (place == "piste")
        {
            const int ligne = reste.upToFirstOccurrenceOf ("/", false, false).getIntValue() - 1;
            const auto action = reste.fromFirstOccurrenceOf ("/", false, false);
            if (ligne >= 0 && piloter)
                piloter (ligne, action, v > 0.5f, types.isEmpty());
            return;
        }
        if (place == "looper")
        {
            if (looper)
                looper (reste, v, types.isEmpty());
            return;
        }
        if (reste.startsWith ("cmd/"))
        {
            const int note = noteDe (reste.substring (4), juce::roundToInt (juce::jlimit (-10000.0f, 10000.0f, v)));
            if (note < 0)
                return;
            if (pasDePrise && (note < 230 || note > 233) && (note < 300 || note > 404)) // fill, roll et pad Rolls tenus, repetes : un reglage peut bouger en meme temps
                pasDePrise (0, -1);
            if (place == "cosmo") { if (commanderCosmo) commanderCosmo (note); }
            else if (auto* c = caseDe (indicePlace (place), ms)) bt::Zone::commander (*c, note);
            return;
        }
        const auto id = reste.upToFirstOccurrenceOf ("/", false, false);
        const auto geste = reste.fromFirstOccurrenceOf ("/", false, false);
        const int p = place == "cosmo" ? placeCosmo : indicePlace (place);
        regler (p, id, geste, v, ms);
    }

    //==== Retours (environ 30 fois par seconde) ======================================================================
    void tour (juce::DatagramSocket& s, int port, uint64_t ms)
    {
        if (ms > rangeMs + 250 || ms < rangeMs)
        {
            rangeMs = ms;
            ranger (ms);
        }
        // une tablette muette depuis 15 s est partie (10 min pour un ancien fichier, qui ne dit pas bonjour) ; la derniere reste
        for (size_t i = clients.size(); i-- > 0 && clients.size() > 1;)
            if (ms > clients[i].vuMs + (clients[i].salue ? 15000u : 600000u))
                clients.erase (clients.begin() + (std::ptrdiff_t) i);
        if (clients.empty())
            return;
        suivreCosmo();
        // apres un reglage de la tablette, la valeur lui revient toujours : le plugin a pu l'arrondir a son pas
        for (auto it = attentes.begin(); it != attentes.end();)
            if (ms > it->second.ms + 400 || ms < it->second.ms)
            {
                for (auto& c : clients)
                    if (auto e = c.envoyes.find (it->first.first); e != c.envoyes.end() && it->first.second < (int) e->second.seq.size())
                        e->second.seq[(size_t) it->first.second] = 0;
                it = attentes.erase (it);
            }
            else ++it;
        for (auto& c : clients)
        {
            const Emettre emettre = [&] (droz::osc::Message& m) { envoyerSiNeuf (s, port, c, m, ms); };
            if (remplirLive)
                remplirLive (emettre);
            if (! c.salue)
                continue; // un ancien fichier : seulement les retours /cosmo/etat
            envoyerPlaces (emettre, ms);
            for (int p : c.vues)
                envoyerValeurs (s, port, c, p, emettre, ms);
        }
    }

    /** L'instance de « Qui ecoute » du plugin a cette place (0 = personne) : la cle des autres zones de Boson. */
    uint64_t presenceA (Famille f, int numero, uint64_t ms) const
    {
        auto* c = caseDe (indicePlace (prefixes[f] + juce::String (numero)), ms);
        return c != nullptr ? c->presence.load (std::memory_order_acquire) : 0;
    }

    int nbTablettes() const noexcept { return (int) clients.size(); }

    //==== Places gardees dans le projet (tout fil) ===================================================================
    juce::String places() const
    {
        const juce::ScopedLock l (verrou);
        juce::StringArray t;
        for (int p = 0; p < nbPlaces; ++p)
            if (tenues[(size_t) p].identite != 0)
                t.add (nomPlace (p) + "=" + juce::String::toHexString ((juce::int64) tenues[(size_t) p].identite));
        return t.joinIntoString (" ");
    }
    void poserPlaces (const juce::String& texte)
    {
        const juce::ScopedLock l (verrou);
        tenues = {};
        for (const auto& mot : juce::StringArray::fromTokens (texte, " ", ""))
            if (const int p = indicePlace (mot.upToFirstOccurrenceOf ("=", false, false)); p >= 0)
                tenues[(size_t) p].identite = (uint64_t) mot.fromFirstOccurrenceOf ("=", false, false).getHexValue64();
    }

    static juce::String nomPlace (int p)
    {
        for (int f = 0; f < nbFamilles; ++f)
        {
            if (p < placesParFamille[f])
                return prefixes[f] + juce::String (p + 1);
            p -= placesParFamille[f];
        }
        return "cosmo";
    }
    static int indicePlace (const juce::String& nom)
    {
        int base = 0;
        for (int f = 0; f < nbFamilles; ++f)
        {
            if (nom.startsWith (prefixes[f]))
            {
                const auto n = nom.substring ((int) std::strlen (prefixes[f]));
                const int k = n.getIntValue();
                if (n.isNotEmpty() && n.containsOnly ("0123456789") && k >= 1 && k <= placesParFamille[f])
                    return base + k - 1;
            }
            base += placesParFamille[f];
        }
        return -1;
    }

private:
    static constexpr int placeCosmo = nbPlaces;
    static constexpr size_t etiquetteSequenceur = 129;

    struct Tenue { uint64_t identite = 0, instance = 0; int laCase = -1; }; // instance 0 = personne en ce moment
    struct Envoyes { uint64_t instance = 0; std::vector<uint32_t> seq; int rafraichi = 0; };
    struct Garde { uint64_t empreinte = 0, ms = 0; };
    struct Client
    {
        juce::String ip;
        uint64_t vuMs = 0;
        bool salue = false;
        std::vector<int> vues;
        std::map<int, Envoyes> envoyes;       // par place
        std::map<std::string, Garde> gardes;  // par adresse
    };
    struct Attente { float valeur = 0.0f; uint64_t ms = 0; };

    static int familleDe (droz::boson::Source s) noexcept
    {
        using S = droz::boson::Source;
        switch (s)
        {
            case S::drumSequencer: return ds;
            case S::drumMachine: return dm;
            case S::orbiter: return orb;
            case S::biocycles: return bio;
            case S::oreille: return ore;
            case S::inconnue: case S::cosmogony: case S::compost: case S::touchosc: break;
        }
        return -1;
    }

    static int noteDe (const juce::String& nom, int i)
    {
        namespace g = droz::gestes;
        if (nom == "memoire") return i >= 1 && i <= 16 ? g::notePremiereMemoire + i - 1 : -1;
        if (nom == "partie") return i >= 1 && i <= 3 ? g::notePremierePartie + i - 1 : -1;
        if (nom == "note") return i >= 0 && i < 1024 ? i : -1;
        static constexpr std::pair<const char*, int> noms[] = {
            { "varier", g::noteVarier }, { "drop", g::noteDrop }, { "freeze", g::noteFreeze }, { "garder", g::noteGarder },
            { "developper", g::noteDevelopper }, { "contraster", g::noteContraster }, { "depouiller", g::noteDepouiller },
            { "revenir", g::noteRevenir }, { "annuler", g::noteAnnulerDrop }, { "octave_bas", g::noteOctaveBas },
            { "octave_haut", g::noteOctaveHaut }, { "muter", g::noteMuter } };
        for (const auto& [n, note] : noms)
            if (nom == n)
                return note;
        return -1;
    }

    /** Donne une place a chaque plugin vivant : la sienne s'il en avait une, sinon une neuve, sinon celle d'un absent. */
    void ranger (uint64_t ms)
    {
        const juce::ScopedLock l (verrou);
        for (int p = 0; p < nbPlaces; ++p)
            if (auto& t = tenues[(size_t) p]; t.instance != 0)
                if (auto* c = zone.vivante (t.laCase, ms); c == nullptr || c->instance.load() != t.instance || familleDe ((droz::boson::Source) c->source.load()) != familleDePlace (p))
                    t.instance = 0;
        std::set<uint64_t> vivants;
        for (int i = 0; i < bt::maxInstances; ++i)
        {
            auto* c = zone.vivante (i, ms);
            if (c == nullptr)
                continue;
            const uint64_t cle = c->instance.load();
            vivants.insert (cle);
            const auto vu = arrivees.emplace (cle, ms).first->second;
            const int f = familleDe ((droz::boson::Source) c->source.load());
            const uint64_t inst = c->instance.load(), id = c->identite.load();
            if (f < 0 || id == 0)
                continue;
            int debut = 0;
            for (int k = 0; k < f; ++k)
                debut += placesParFamille[k];
            const int fin = debut + placesParFamille[f];
            const auto chercher = [&] (auto&& test) { for (int p = debut; p < fin; ++p) if (test (tenues[(size_t) p])) return p; return -1; };
            const int actuelle = chercher ([&] (const Tenue& t) { return t.instance == inst; });
            if (actuelle >= 0 && tenues[(size_t) actuelle].identite == id)
                continue;
            // le projet vient de rendre au plugin son identite : il retrouve sa place d'avant
            int p = chercher ([&] (const Tenue& t) { return t.instance == 0 && t.identite == id; });
            if (p < 0 && actuelle >= 0)
            {
                tenues[(size_t) actuelle].identite = id;
                continue;
            }
            if (actuelle >= 0)
                tenues[(size_t) actuelle] = {};
            if (p < 0) p = chercher ([] (const Tenue& t) { return t.identite == 0; });
            if (p < 0 && ms >= vu + 3000) // l'hote rend peut-etre encore leur identite aux plugins du projet : pas trop vite
                p = chercher ([] (const Tenue& t) { return t.instance == 0; });
            if (p >= 0)
                tenues[(size_t) p] = { id, inst, i };
        }
        std::erase_if (arrivees, [&] (const auto& a) { return vivants.count (a.first) == 0; });
    }

    static int familleDePlace (int p) noexcept
    {
        for (int f = 0; f < nbFamilles; ++f)
        {
            if (p < placesParFamille[f])
                return f;
            p -= placesParFamille[f];
        }
        return -1;
    }

    Tenue tenue (int p) const { const juce::ScopedLock l (verrou); return tenues[(size_t) p]; }

    bt::Case* caseDe (int p, uint64_t ms) const
    {
        if (p < 0 || p >= nbPlaces)
            return nullptr;
        const auto t = tenue (p);
        auto* c = t.instance != 0 ? zone.vivante (t.laCase, ms) : nullptr;
        return c != nullptr && c->instance.load() == t.instance ? c : nullptr;
    }

    void saluer (const juce::String& ip, const juce::String& liste)
    {
        std::vector<int> vues;
        for (const auto& n : juce::StringArray::fromTokens (liste, ",", ""))
        {
            const int p = n.trim() == "cosmo" ? placeCosmo : indicePlace (n.trim());
            if (p >= 0 && (int) vues.size() < maxVues && std::find (vues.begin(), vues.end(), p) == vues.end())
                vues.push_back (p);
        }
        for (auto& c : clients)
            if (c.ip == ip)
            {
                for (auto it = c.envoyes.begin(); it != c.envoyes.end();) // une page rouverte recoit tout a nouveau
                    it = std::find (vues.begin(), vues.end(), it->first) == vues.end() ? c.envoyes.erase (it) : std::next (it);
                if (! c.salue)
                    c.gardes.clear();
                c.salue = true;
                c.vues = std::move (vues);
                return;
            }
    }

    //---- Parametres ------------------------------------------------------------------------------------------------
    void suivreCosmo()
    {
        vuesCosmo.resize (parametresCosmo.size());
        for (size_t i = 0; i < parametresCosmo.size(); ++i)
        {
            const float v = parametresCosmo[i]->getValue();
            auto& x = vuesCosmo[i];
            if (x.seq != 0 && x.valeur == v)
                continue;
            x.seq += 2;
            x.valeur = v;
            const int n = parametresCosmo[i]->getNumSteps();
            x.nbValeurs = parametresCosmo[i]->isDiscrete() || parametresCosmo[i]->isBoolean() ? n : 0;
            droz::boson::copierUtf8 (x.id, parametresCosmo[i]->paramID.toRawUTF8(), bt::tailleId);
            auto t = parametresCosmo[i]->getCurrentValueAsText();
            if (const auto u = parametresCosmo[i]->getLabel(); u.isNotEmpty() && ! t.endsWith (u))
                t << " " << u;
            droz::boson::copierUtf8 (x.texte, t.toRawUTF8(), bt::tailleTexte);
        }
    }

    static int nbDe (const bt::Case* c) noexcept { return (int) juce::jmin (c->nbParams.load (std::memory_order_acquire), (uint32_t) bt::maxParams); }

    void regler (int p, const juce::String& id, const juce::String& geste, float v, uint64_t ms)
    {
        auto* c = p == placeCosmo ? nullptr : caseDe (p, ms);
        if (p < 0 || (p != placeCosmo && c == nullptr) || id.isEmpty())
            return;
        if (p == placeCosmo)
            suivreCosmo();
        const int nb = p == placeCosmo ? (int) vuesCosmo.size() : nbDe (c);
        bt::VueParam x;
        int i = 0;
        for (; i < nb; ++i)
        {
            if (p == placeCosmo) x = vuesCosmo[(size_t) i];
            else if (! bt::Zone::lire (c->params[(size_t) i], x)) continue;
            if (id == x.id)
                break;
        }
        if (i >= nb)
            return;
        // deux appuis rapides sur + : le second part de ce que le premier a demande, pas de la valeur encore affichee
        const auto cle = std::make_pair (p, i);
        const auto a = attentes.find (cle);
        const float actuelle = a != attentes.end() ? a->second.valeur : x.valeur;
        const int dernier = juce::jmax (1, x.nbValeurs - 1);
        float neuve = v;
        if (geste == "pas")
            neuve = x.nbValeurs > 1 ? (float) (juce::roundToInt (actuelle * (float) dernier) + juce::roundToInt (juce::jlimit (-100.0f, 100.0f, v))) / (float) dernier
                                    : actuelle + v * (id == "tempo" ? 0.005f : 0.05f); // tempo : 1 BPM (40 a 240)
        else if (geste == "bascule")
            neuve = actuelle > 0.5f ? 0.0f : 1.0f;
        else if (geste == "choix")
            neuve = v / (float) dernier;
        else if (geste.isNotEmpty())
            return;
        neuve = juce::jlimit (0.0f, 1.0f, neuve);
        attentes[cle] = { neuve, ms };
        if (c != nullptr && pasDePrise && (geste == "pas" || geste == "choix"))
            pasDePrise (c->identite.load (std::memory_order_acquire), i);
        if (p == placeCosmo) { if (reglerCosmo) reglerCosmo (i, neuve); }
        else bt::Zone::demander (*c, i, neuve);
    }

    //---- Envois ----------------------------------------------------------------------------------------------------
    static void ecrire (juce::DatagramSocket& s, const Client& c, int port, droz::osc::Message& m)
    {
        if (m.valide())
            s.write (c.ip, port, m.donnees(), m.tailleOctets());
    }

    static void envoyerSiNeuf (juce::DatagramSocket& s, int port, Client& c, droz::osc::Message& m, uint64_t ms)
    {
        if (! m.valide())
            return;
        const auto* d = m.donnees();
        const int n = m.tailleOctets();
        uint64_t h = 1469598103934665603ull;
        for (int i = 0; i < n; ++i)
            h = (h ^ (uint8_t) d[i]) * 1099511628211ull;
        auto& g = c.gardes[d]; // les donnees commencent par l'adresse, terminee par un zero
        if (g.ms != 0 && g.empreinte == h && ms >= g.ms && ms < g.ms + (c.salue ? 2000u : 300u))
            return;
        g = { h, ms };
        s.write (c.ip, port, d, n);
    }

    void envoyerPlaces (const Emettre& emettre, uint64_t ms)
    {
        for (int p = 0; p < nbPlaces; ++p)
        {
            auto* c = caseDe (p, ms);
            char nom[bt::tailleTexte] {};
            juce::String role;
            uint32_t seq = 0;
            if (c != nullptr)
            {
                bt::Zone::lire (c->nom, nom, seq);
                bt::VueParam x;
                if (nbDe (c) > 0 && (droz::boson::Source) c->source.load() == droz::boson::Source::orbiter && bt::Zone::lire (c->params[0], x)
                    && std::strcmp (x.id, "role") == 0)
                    role = juce::String::fromUTF8 (x.texte);
            }
            droz::osc::Message m (("/droz/" + nomPlace (p) + "/nom").toRawUTF8());
            m.s (nom).s (role.toRawUTF8()).i (c != nullptr ? 1 : 0);
            emettre (m);
            if (familleDePlace (p) != dm)
                continue;
            // la Drum Machine et son sequenceur sont deux plugins pour Boson : etiquette 129 = la presence du sien
            char t[bt::tailleTexte] {};
            int sien = 0;
            if (c != nullptr && c->etiquettes[etiquetteSequenceur].seq.load (std::memory_order_acquire) != 0 && bt::Zone::lire (c->etiquettes[etiquetteSequenceur], t, seq))
                if (const auto cle = (uint64_t) juce::String (t).getHexValue64(); cle != 0)
                    for (int q = 0; q < placesParFamille[ds]; ++q)
                        if (auto* d = caseDe (q, ms); d != nullptr && d->presence.load (std::memory_order_acquire) == cle)
                            sien = q + 1;
            droz::osc::Message l (("/droz/" + nomPlace (p) + "/seq").toRawUTF8());
            l.i (sien);
            emettre (l);
        }
    }

    void envoyerValeurs (juce::DatagramSocket& s, int port, Client& cl, int p, const Emettre& emettre, uint64_t ms)
    {
        auto* c = p == placeCosmo ? nullptr : caseDe (p, ms);
        if (p != placeCosmo && c == nullptr)
            return;
        auto& e = cl.envoyes[p];
        const uint64_t inst = p == placeCosmo ? 1 : c->instance.load();
        const int nb = p == placeCosmo ? (int) vuesCosmo.size() : nbDe (c);
        if (e.instance != inst || (int) e.seq.size() != nb)
            e = { inst, std::vector<uint32_t> ((size_t) nb, 0u), 0 };
        if (nb > 0) // un parametre par tour repart meme s'il n'a pas change : un paquet perdu se rattrape en quelques secondes
            e.seq[(size_t) (e.rafraichi++ % nb)] = 0;
        const auto racine = "/droz/" + nomPlace (p) + "/";
        int partis = 0;
        for (int i = 0; i < nb && partis < parTour; ++i)
        {
            bt::VueParam x;
            if (p == placeCosmo) x = vuesCosmo[(size_t) i];
            else if (c->params[(size_t) i].seq.load (std::memory_order_acquire) == e.seq[(size_t) i] || ! bt::Zone::lire (c->params[(size_t) i], x)) continue;
            if (x.seq == e.seq[(size_t) i])
                continue;
            e.seq[(size_t) i] = x.seq;
            if (attentes.count ({ p, i }) != 0)
                continue; // le doigt est dessus : la valeur repart une fois posee
            droz::osc::Message m ((racine + juce::String (x.id)).toRawUTF8());
            m.f (x.valeur).s (x.texte);
            ecrire (s, cl, port, m);
            ++partis;
        }
        if (c == nullptr)
            return;
        for (int i = 0; i < bt::maxEtiquettes; ++i)
        {
            char t[bt::tailleTexte];
            uint32_t seq = 0;
            if (c->etiquettes[(size_t) i].seq.load (std::memory_order_acquire) == 0 || ! bt::Zone::lire (c->etiquettes[(size_t) i], t, seq))
                continue;
            droz::osc::Message m ((racine + "etiquette/" + juce::String (i)).toRawUTF8());
            m.s (t);
            emettre (m);
        }
        const auto presence = c->presence.load();
        if (presence != 0 && scenes != nullptr && scenes->lire (presence, *lues))
        {
            const int g = juce::jlimit (0, droz::boson::nbGalaxiesScenes - 1, (int) lues->galaxie);
            droz::osc::Message m ((racine + "memoires").toRawUTF8());
            m.i (lues->pleines[(size_t) g]).i (lues->caseActive + 1);
            emettre (m);
            for (int k = 0; k < droz::boson::nbCasesScenes; ++k)
            {
                droz::osc::Message n ((racine + "memoire/" + juce::String (k + 1)).toRawUTF8());
                n.s (lues->noms[(size_t) g][(size_t) k].data());
                emettre (n);
            }
        }
    }

    bt::Zone zone;
    std::unique_ptr<droz::boson::Scenes> scenes = std::make_unique<droz::boson::Scenes>();
    std::unique_ptr<droz::boson::MemoiresPubliees> lues = std::make_unique<droz::boson::MemoiresPubliees>();
    juce::CriticalSection verrou; // les places seulement : l'etat du projet les lit et les pose
    std::array<Tenue, nbPlaces> tenues {};
    // Le reste n'appartient qu'au fil du recepteur
    uint64_t rangeMs = 0;
    std::map<uint64_t, uint64_t> arrivees; // plugin -> quand il est apparu
    std::vector<Client> clients;
    std::map<std::pair<int, int>, Attente> attentes;
    std::vector<bt::VueParam> vuesCosmo;
};
} // namespace cosmo
