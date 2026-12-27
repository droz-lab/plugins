// Telecommande (25/12, Zomban : piloter tous les VST depuis TouchOSC). Chaque plugin de la serie du live publie TOUS ses
// parametres (identifiant, valeur, texte affiche) dans la zone partagee "DrozBosonTele1" et y lit ce que la tablette
// demande. Cosmogony est le seul a parler au reseau : il traduit l'OSC en demandes, et les valeurs en retours.
// Pourquoi pas les zones Annuaire, Facade et Reglages (mappage.h, facade.h) : elles ne donnent ni l'identifiant stable
// d'un parametre, ni sa valeur s'il n'est pas « grand », et leurs 256 lignes sont deja prises par le looper.
//
//   Parametres : ecrits par le plugin (un seqlock chacun : seul ce qui bouge est relu).
//   Demandes   : un mot atomique par parametre (numero + valeur), la derniere demande gagne ; aucune file a deborder.
//   Commandes  : une file de notes de la carte commune (droz/gestes.h) : memoires, Varier, Freeze, Garder...
//   Etiquettes : textes libres du plugin (noms des pistes d'un kit, de ses macros).
//
// Le Mappeur (droz_ui/mappeur.h) fait tout le cote plugin. Sans verrou ni allocation apres l'ouverture. L'ouverture :
// jamais dans processBlock. Formes figees une fois publiees : ajouter en fin de structure, sous un nouveau nom de zone.
#pragma once

#include <droz/mappage.h> // avant facade.h : il apporte jeu.h (ouvrirPartage)

#include <droz/facade.h>

#include <array>
#include <atomic>
#include <bit>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

namespace droz::boson::tele
{
constexpr int maxParams = maxParamsAnnonces; // memes numeros que l'annuaire
constexpr int maxInstances = 32;
constexpr int maxEtiquettes = 160;
constexpr int maxCommandes = 32;             // puissance de 2
constexpr int tailleId = 24, tailleTexte = 24;

struct Param
{
    std::atomic<uint32_t> seq { 0 };      // impair = ecriture en cours ; avance a chaque changement
    float valeur = 0.0f;                  // 0-1, comme l'hote
    uint16_t nbValeurs = 0;               // 0 = continu, sinon le nombre de valeurs (menu, entier, oui / non)
    uint16_t reserve = 0;
    char id[tailleId] {};
    char texte[tailleTexte] {};           // « Techno », « 62 % »
};

struct Etiquette
{
    std::atomic<uint32_t> seq { 0 };
    char texte[tailleTexte] {};
};

struct Case
{
    std::atomic<uint64_t> instance { 0 }; // 0 = libre ; tiree a chaque ouverture du plugin, donc unique
    std::atomic<uint64_t> vuMs { 0 };
    std::atomic<uint64_t> identite { 0 }; // celle du Mappeur, gardee dans le projet (deux pistes dupliquees ont la meme)
    std::atomic<uint64_t> presence { 0 }; // l'instance de « Qui ecoute » : la cle de pistes.h, scenes.h et boson2.h
    std::atomic<uint32_t> source { 0 }, nbParams { 0 };
    Etiquette nom;                        // nom de la piste de l'hote, sinon du plugin
    std::array<Param, maxParams> params {};
    std::array<Etiquette, maxEtiquettes> etiquettes {};
    std::array<std::atomic<uint64_t>, maxParams> demandes {}; // numero << 32 | bits du flottant
    std::array<std::atomic<uint32_t>, maxCommandes> commandes {};
    std::atomic<uint32_t> teteCommandes { 0 };
};

struct Segment
{
    std::atomic<uint32_t> magique { 0 };
    std::array<Case, maxInstances> cases {};
};

/** Copie lue d'un parametre. */
struct VueParam
{
    uint32_t seq = 0;
    float valeur = 0.0f;
    int nbValeurs = 0;
    char id[tailleId] {};
    char texte[tailleTexte] {};
};

class Zone
{
public:
    Zone() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (Segment), poignee);
        if (p != nullptr) { seg = static_cast<Segment*> (p); partage_ = true; }
        else { locale = std::unique_ptr<Segment> (new (std::nothrow) Segment); seg = locale.get(); }
    }
    ~Zone() { if (partage_) fermerPartage (seg, sizeof (Segment), poignee); }
    Zone (const Zone&) = delete;
    Zone& operator= (const Zone&) = delete;

    static constexpr const char* nomSegment = "DrozBosonTele1";
    bool partage() const noexcept { return partage_; }

    //==== Cote plugin ================================================================================================
    /** Prend la case de cette instance (la sienne, une libre, ou une muette depuis 10 s). nullptr si tout est pris. */
    Case* prendre (uint64_t instance, Source source, uint64_t ms) noexcept
    {
        if (seg == nullptr || instance == 0)
            return nullptr;
        for (auto& c : seg->cases)
            if (c.instance.load (std::memory_order_acquire) == instance)
            {
                c.vuMs.store (ms, std::memory_order_release);
                return &c;
            }
        for (auto& c : seg->cases)
        {
            uint64_t avant = c.instance.load (std::memory_order_acquire);
            uint64_t vu = c.vuMs.load (std::memory_order_acquire);
            if (avant != 0 && ms < vu + 10000)
                continue;
            if (avant != 0 && ! c.vuMs.compare_exchange_strong (vu, ms, std::memory_order_acq_rel))
                continue; // un autre la reprend en meme temps
            // vuMs d'abord : une case prise mais encore datee de son ancien occupant serait reprise par un troisieme
            if (avant == 0)
                c.vuMs.store (ms, std::memory_order_release);
            if (! c.instance.compare_exchange_strong (avant, instance, std::memory_order_acq_rel))
                continue;
            c.nbParams.store (0, std::memory_order_release); // pas de valeurs de l'ancien occupant
            c.presence.store (0, std::memory_order_release);
            c.identite.store (0, std::memory_order_release);
            c.source.store ((uint32_t) source, std::memory_order_release);
            ecrire (c.nom, "");
            for (auto& e : c.etiquettes)
                ecrire (e, "");
            return &c;
        }
        return nullptr;
    }

    static void quitter (Case* c, uint64_t instance) noexcept
    {
        if (c != nullptr)
            c->instance.compare_exchange_strong (instance, 0, std::memory_order_acq_rel);
    }

    static void ecrire (Param& p, const char* id, float valeur, int nbValeurs, const char* texte) noexcept
    {
        const uint32_t s = ouvrirSeq (p.seq);
        p.valeur = valeur;
        p.nbValeurs = (uint16_t) nbValeurs;
        copierUtf8 (p.id, id, tailleId);
        copierUtf8 (p.texte, texte, tailleTexte);
        fermerSeq (p.seq, s);
    }

    /** N'ecrit que si le texte change (les lecteurs ne renvoient que ce qui bouge). */
    static void ecrire (Etiquette& e, const char* texte) noexcept
    {
        char neuf[tailleTexte];
        copierUtf8 (neuf, texte, tailleTexte);
        if (std::memcmp (neuf, e.texte, tailleTexte) == 0)
            return;
        const uint32_t s = ouvrirSeq (e.seq);
        std::memcpy (e.texte, neuf, tailleTexte);
        fermerSeq (e.seq, s);
    }

    /** La derniere demande sur ce parametre, si elle n'a pas deja ete vue. */
    static bool demande (const Case& c, int i, uint32_t& vue, float& valeur) noexcept
    {
        const uint64_t d = c.demandes[(size_t) i].load (std::memory_order_acquire);
        const uint32_t n = (uint32_t) (d >> 32);
        if (n == vue)
            return false;
        vue = n;
        valeur = std::bit_cast<float> ((uint32_t) d);
        return true;
    }

    /** La commande suivante (note de droz/gestes.h). lues : ce que ce plugin a deja execute. */
    static bool commande (const Case& c, uint32_t& lues, int& note) noexcept
    {
        const uint32_t tete = c.teteCommandes.load (std::memory_order_acquire);
        if (lues == tete)
            return false;
        if (tete - lues > (uint32_t) maxCommandes)
            lues = tete - (uint32_t) maxCommandes; // plugin fige longtemps : les plus vieilles sont perdues
        note = (int) c.commandes[lues % (uint32_t) maxCommandes].load (std::memory_order_acquire);
        ++lues;
        return true;
    }

    //==== Cote Cosmogony (un seul ecrivain : le fil OSC) =============================================================
    /** La case i si son plugin est vivant (vu depuis moins de 3 s), sinon nullptr. */
    Case* vivante (int i, uint64_t ms) const noexcept
    {
        if (seg == nullptr || i < 0 || i >= maxInstances)
            return nullptr;
        auto& c = seg->cases[(size_t) i];
        return c.instance.load (std::memory_order_acquire) != 0 && ms <= c.vuMs.load (std::memory_order_acquire) + 3000 ? &c : nullptr;
    }

    static bool lire (const Param& p, VueParam& v) noexcept
    {
        for (int essai = 0; essai < 4; ++essai)
        {
            const uint32_t a = p.seq.load (std::memory_order_acquire);
            if (a & 1u)
                continue;
            v.seq = a;
            v.valeur = p.valeur;
            v.nbValeurs = p.nbValeurs;
            std::memcpy (v.id, p.id, tailleId);
            std::memcpy (v.texte, p.texte, tailleTexte);
            std::atomic_thread_fence (std::memory_order_acquire);
            if (p.seq.load (std::memory_order_relaxed) == a)
            {
                v.id[tailleId - 1] = 0;
                v.texte[tailleTexte - 1] = 0;
                return true;
            }
        }
        return false;
    }

    static bool lire (const Etiquette& e, char* texte, uint32_t& seq) noexcept
    {
        for (int essai = 0; essai < 4; ++essai)
        {
            const uint32_t a = e.seq.load (std::memory_order_acquire);
            if (a & 1u)
                continue;
            std::memcpy (texte, e.texte, tailleTexte);
            std::atomic_thread_fence (std::memory_order_acquire);
            if (e.seq.load (std::memory_order_relaxed) == a)
            {
                texte[tailleTexte - 1] = 0;
                seq = a;
                return true;
            }
        }
        return false;
    }

    static void demander (Case& c, int i, float valeur) noexcept
    {
        if (i < 0 || i >= maxParams || ! (valeur >= 0.0f && valeur <= 1.0f)) // refuse aussi NaN
            return;
        auto& d = c.demandes[(size_t) i];
        const uint32_t n = (uint32_t) (d.load (std::memory_order_relaxed) >> 32) + 1u;
        d.store (((uint64_t) n << 32) | std::bit_cast<uint32_t> (valeur), std::memory_order_release);
    }

    static void commander (Case& c, int note) noexcept
    {
        const uint32_t t = c.teteCommandes.load (std::memory_order_relaxed);
        c.commandes[t % (uint32_t) maxCommandes].store ((uint32_t) note, std::memory_order_release);
        c.teteCommandes.store (t + 1u, std::memory_order_release);
    }

private:
    static uint32_t ouvrirSeq (std::atomic<uint32_t>& seq) noexcept
    {
        const uint32_t s = seq.load (std::memory_order_relaxed) | 1u;
        seq.store (s, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        return s;
    }
    static void fermerSeq (std::atomic<uint32_t>& seq, uint32_t s) noexcept
    {
        std::atomic_thread_fence (std::memory_order_release);
        seq.store (s + 1u, std::memory_order_release);
    }

    std::unique_ptr<Segment> locale; // sans memoire partagee : le plugin marche, seul
    Segment* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::boson::tele
