#include "Miroir.h"
#include "Fusion.h"

namespace ddm
{
using namespace droz::boson;

namespace
{
/** Les roles du sequenceur (0 pouls, 1 backbeat, 2 cadence, 3 reponse, 4 accompagnement) dans le vocabulaire commun. */
constexpr Partie partieDuRole[] = { Partie::kick, Partie::snare, Partie::hats, Partie::percs, Partie::percs };
bool accord (Partie a, Partie b) noexcept { return a == b || a == Partie::tout || b == Partie::tout; }
} // namespace

void Miroir::entendre (const Evenement& e, uint32_t moi) noexcept
{
    LienMiroir l;
    if (! lireLien (e, l) || l.dest != (moi & 0xffffffu) || l.source == l.dest || l.source == 0)
        return;
    const auto k = ecrit.load (std::memory_order_relaxed);
    if (k - lu.load (std::memory_order_acquire) >= recus.size())
        return;
    recus[k % recus.size()] = l;
    ecrit.store (k + 1, std::memory_order_release);
}

bool Miroir::ensemble (int a, int b) const noexcept
{
    const auto &x = liens[(size_t) a], &y = liens[(size_t) b];
    return a == b || (x.part == Partie::tout && y.part == Partie::tout && x.partenaire != 0 && x.partenaire == y.partenaire && x.voix == y.voix);
}

void Miroir::dire (int role, uint32_t moi, bool retire, Sortie& s)
{
    auto& l = liens[(size_t) role];
    if (l.partenaire == 0 || s.nb >= (int) s.l.size())
        return;
    LienMiroir m;
    m.source = moi & 0xffffffu;
    m.dest = l.partenaire;
    m.partSource = l.part;
    m.partDest = l.voix;
    m.relation = retire ? Relation::ignore : (Relation) l.relation;
    m.destAdapte = l.autre;
    m.numero = (uint8_t) (l.numero + 1);
    for (int i = 0; i < nbRoles; ++i)
        if (i != role && ensemble (i, role))
            liens[(size_t) i].numero = m.numero;
    l.numero = m.numero;
    s.l[(size_t) s.nb++] = m;
}

void Miroir::recevoir (SeqProcessor& seq, uint32_t moi, const LienMiroir& r, Sortie& s)
{
    std::array<bool, nbRoles> vise {};
    if (r.partDest == Partie::tout)
        vise = { true, true, true, true, false };
    else
    {
        int la = -1;
        for (int i = 0; i < nbRoles; ++i)
            if (partieDuRole[i] == r.partDest && (la < 0 || (liens[(size_t) i].partenaire == r.source && accord (liens[(size_t) i].voix, r.partSource))))
                la = i; // les percussions ont deux roles : celui qui est deja lie a lui, sinon le premier
        if (la < 0)
            return;
        vise[(size_t) la] = true;
    }
    const auto st = seq.structure();
    juce::String nom;
    if (r.relation != Relation::ignore && ! seq.nomDuVoisin (r.source, nom))
        nom = "Riff";
    const auto hash = dds::inter::hashNom (nom.toRawUTF8());
    bool change = false;
    for (int i = 0; i < nbRoles; ++i)
    {
        if (! vise[(size_t) i])
            continue;
        auto& l = liens[(size_t) i];
        const bool meme = l.partenaire == r.source && accord (l.voix, r.partSource) && l.part == r.partDest;
        if (meme && l.connu && ! plusRecent (r.numero, l.numero) && ! (r.numero == l.numero && r.source > (moi & 0xffffffu)))
            continue;
        if (r.relation == Relation::ignore)
        {
            if (! meme)
                continue;
            l.piste = 0;
            l.relation = 0;
            l.autre = false;
        }
        else
        {
            if (! meme && l.piste != 0 && l.partenaire != 0)
            {
                bool seul = true; // un role retire d'un lien avec toute la batterie ne defait pas les autres
                for (int k = 0; k < nbRoles; ++k)
                    seul = seul && (k == i || ! ensemble (k, i));
                if (seul)
                    dire (i, moi, true, s);
            }
            l.piste = hash;
            l.relation = (uint8_t) r.relation;
            l.autre = ! r.destAdapte;
        }
        l.partenaire = r.source;
        l.voix = r.partSource;
        l.part = r.partDest;
        l.numero = r.numero;
        l.connu = true;
        l.aEnvoyer = false;
        change = true;
    }
    if (! change)
        return;
    seq.modifierStructure ([&] (dds::Structure& x) {
        for (int i = 0; i < nbRoles; ++i)
        {
            const auto& l = liens[(size_t) i];
            if (! vise[(size_t) i] || l.partenaire != r.source)
                continue;
            x.lien[i] = l.piste;
            x.relation[i] = l.relation;
            x.autreAdapte = (uint8_t) (l.autre ? x.autreAdapte | (1 << i) : x.autreAdapte & ~(1 << i));
            std::memset (x.lienNom[i], 0, sizeof (x.lienNom[i]));
            if (l.piste != 0)
                nom.copyToUTF8 (x.lienNom[i], sizeof (x.lienNom[i]) - 1);
        }
    });
    seq.resoudreLiens();
}

void Miroir::accorder (SeqProcessor& seq, uint32_t moi, Sortie& s)
{
    if (aRelire.exchange (false))
    {
        const auto& st = seq.structure();
        for (int i = 0; i < nbRoles; ++i)
        {
            auto& l = liens[(size_t) i];
            const auto numero = l.numero; // la suite continue : en face, on est toujours la meme instance
            l = {};
            l.numero = numero;
            l.piste = st.lien[i];
            l.relation = st.relation[i];
            l.autre = (st.autreAdapte >> i & 1) != 0;
            l.part = partieDuRole[i];
        }
    }
    for (auto k = lu.load (std::memory_order_relaxed); k != ecrit.load (std::memory_order_acquire); lu.store (++k, std::memory_order_release))
        recevoir (seq, moi, recus[k % recus.size()], s);

    // Ce que la personne a change ici. Un lien avec toute la batterie change d'un bloc.
    for (int i = 0; i < nbRoles; ++i)
    {
        auto& l = liens[(size_t) i];
        const auto st = seq.structure();
        const bool autre = (st.autreAdapte >> i & 1) != 0;
        if (st.lien[i] != l.piste)
        {
            if (l.piste != 0 && l.partenaire != 0)
            {
                bool seul = true;
                for (int k = 0; k < nbRoles; ++k)
                    seul = seul && (k == i || ! ensemble (k, i));
                if (seul)
                    dire (i, moi, true, s);
            }
            const auto numero = l.numero;
            l = {};
            l.numero = numero;
            l.part = partieDuRole[i];
            l.piste = st.lien[i];
            l.relation = st.relation[i];
            l.autre = autre;
            l.aEnvoyer = l.piste != 0;
        }
        else if (st.relation[i] != l.relation || autre != l.autre)
        {
            std::array<bool, nbRoles> eux {};
            for (int k = 0; k < nbRoles; ++k)
                eux[(size_t) k] = ensemble (k, i);
            for (int k = 0; k < nbRoles; ++k)
                if (eux[(size_t) k])
                {
                    liens[(size_t) k].relation = st.relation[i];
                    liens[(size_t) k].autre = autre;
                }
            l.aEnvoyer = l.piste != 0;
            seq.modifierStructure ([&] (dds::Structure& x) {
                for (int k = 0; k < nbRoles; ++k)
                    if (eux[(size_t) k] && k != i)
                    {
                        x.relation[k] = st.relation[i];
                        x.autreAdapte = (uint8_t) (autre ? x.autreAdapte | (1 << k) : x.autreAdapte & ~(1 << k));
                    }
            });
        }
        if (l.piste == 0)
            continue;
        if (juce::String nom; l.partenaire != 0 && seq.nomDuVoisin (l.partenaire, nom) && nom.isNotEmpty() && dds::inter::hashNom (nom.toRawUTF8()) != l.piste)
        {
            l.piste = dds::inter::hashNom (nom.toRawUTF8()); // sa piste a change de nom : le lien reste
            seq.modifierStructure ([&] (dds::Structure& x) {
                x.lien[i] = l.piste;
                std::memset (x.lienNom[i], 0, sizeof (x.lienNom[i]));
                nom.copyToUTF8 (x.lienNom[i], sizeof (x.lienNom[i]) - 1);
            });
            seq.resoudreLiens();
        }
        if (const auto la = seq.instanceLiee (i); la != 0 && l.partenaire != la && (l.partenaire == 0 || ! seq.voisinPresent (l.partenaire)))
        {
            l.connu = false;
            l.partenaire = la; // trouve, ou revenu sous une autre instance
            l.voix = Partie::tout;
            l.part = partieDuRole[i];
        }
        if (l.aEnvoyer && l.partenaire != 0)
        {
            l.aEnvoyer = false;
            dire (i, moi, l.relation == 0, s);
        }
    }
}
} // namespace ddm
