#include "Macros.h"

#include <cmath>

namespace compost_plugin
{
const char* const Macros::ids[nb] = { "macro_1", "macro_2", "macro_3", "macro_4", "macro_5", "macro_6", "macro_7", "macro_8" };

namespace
{
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }

Macro une (const char* nom, std::initializer_list<CibleMacro> cibles)
{
    Macro m;
    m.nom = nom != nullptr ? utf8 (nom) : juce::String();
    m.cibles.assign (cibles.begin(), cibles.end());
    return m;
}
} // namespace

ReglageMacro::ReglageMacro (int k)
    : juce::AudioParameterFloat (juce::ParameterID { Macros::ids[k], 1 }, "Macro " + juce::String (k + 1),
                                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f)
{
}

void ReglageMacro::nommer (const juce::String& n)
{
    const juce::ScopedLock garde (verrouNom);
    if (nom != n)
        nom = n;
}

juce::String ReglageMacro::getText (float v, int longueurMax) const
{
    juce::String texte = juce::String (juce::roundToInt (v * 100.0f)) + " %";
    {
        const juce::ScopedLock garde (verrouNom);
        if (nom.isNotEmpty())
            texte = nom + " : " + texte;
    }
    return longueurMax > 0 ? texte.substring (0, longueurMax) : texte;
}

float ReglageMacro::getValueForText (const juce::String& t) const
{
    // "45", "45 %" ou "Nom : 45 %" : ce qui suit le dernier deux-points.
    return juce::jlimit (0.0f, 1.0f, t.fromLastOccurrenceOf (":", false, false).trim().getFloatValue() * 0.01f);
}

PageMacros Macros::pageParDefaut (int page)
{
    // Trois pages proposees (CHAINE-5.md, etape XM : "Jeu", "Rythme", "Melodie") et une page libre. Chaque macro prend un
    // reglage sur toute sa plage, sauf "Mouvement" (deux reglages : la melodie se resserre pendant que l'arpege
    // accelere). Le nom vide : celui du reglage.
    PageMacros p;
    switch (page)
    {
        case 0:
            p.nom = "Jeu";
            p.macros = { une (nullptr, { { "rang" } }), une (nullptr, { { "accords" } }), une (nullptr, { { "sons" } }),
                         une (nullptr, { { "texture" } }), une (nullptr, { { "motif" } }), une (nullptr, { { "duree_accord" } }),
                         une (nullptr, { { "communes" } }), une (nullptr, { { "tonique" } }) };
            break;
        case 1:
            p.nom = "Rythme";
            p.macros = { une (nullptr, { { "batterie_patron" } }), une (nullptr, { { "batterie_remplissage" } }),
                         une (nullptr, { { "batterie_basse_kick" } }), une (nullptr, { { "basse_jeu" } }),
                         une (nullptr, { { "basse_approche" } }), une (nullptr, { { "arpege_vitesse" } }),
                         une (nullptr, { { "arpege_gate" } }), une (nullptr, { { "redemarrage" } }) };
            break;
        case 2:
            p.nom = utf8 ("Mélodie");
            p.macros = { une (nullptr, { { "melodie_densite" } }), une (nullptr, { { "melodie_ambitus" } }),
                         une (nullptr, { { "melodie_phrase" } }), une (nullptr, { { "melodie_ornements" } }),
                         // Etape ZM : la forme de la phrase, les notes de passage, les silences.
                         une (nullptr, { { "melodie_forme" } }), une (nullptr, { { "melodie_passage" } }),
                         une (nullptr, { { "melodie_silences" } }),
                         une ("Mouvement", { { "melodie_densite" }, { "arpege_vitesse" } }) };
            break;
        case pageMotifs:
            // Etape CD (R3 de Fx) : le curseur de motif de chaque voix, dans l'ordre de la partition, chacun dans l'ordre
            // de son curseur (du plus simple au plus dense). Etape CF : la 8e, les FX.
            p.nom = "Motifs";
            p.macros = { une ("Mélodie", { { "melodie_densite" } }), une ("Contrechant", { { "contrechant_jeu" } }),
                         une ("Arpège", { { "arpege_ordre" } }), une ("Accords", { { "motif", 0.0f, 1.0f, true } }),
                         une ("Nappe", { { "nappe_motif" } }), une ("Basse", { { "basse_jeu", 0.0f, 1.0f, true } }),
                         une ("Batterie", { { "batterie_patron", 0.0f, 1.0f, true } }), une ("FX", { { "fx_jeu" } }) }; // etape CF : la 8e
            break;
        default:
            p.nom = "Libre";
            break;
    }
    return p;
}

Macros::Macros (juce::AudioProcessor& p) : processor (p)
{
    const auto& parametres = processor.getParameters();
    nbParametres = parametres.size();
    hote = std::make_unique<std::atomic<juce::uint32>[]> (static_cast<size_t> (nbParametres));
    gestes = std::make_unique<std::atomic<int>[]> (static_cast<size_t> (nbParametres));
    for (int i = 0; i < nbParametres; ++i)
    {
        hote[static_cast<size_t> (i)] = 0;
        gestes[static_cast<size_t> (i)] = 0;
    }
    rangsMacros.fill (-1);
    for (int i = 0; i < nbParametres; ++i)
    {
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (parametres[i]))
            for (int k = 0; k < nb; ++k)
                if (r->getParameterID() == ids[k])
                    rangsMacros[static_cast<size_t> (k)] = i;
        parametres[i]->addListener (this);
    }
    for (int k = 0; k < nbPages; ++k)
        pages[static_cast<size_t> (k)] = pageParDefaut (k);
    // Etape BA1 (PALIER-5.md 8, "Macros") : une instance neuve ouvre la page Libre (Macro 1 a 8, a assigner). Un etat
    // relu garde sa page ; un etat d'avant XM (sans macros) reste sur Jeu (lire).
    pageCourante = pageLibre;
    for (int k = 0; k < nb; ++k)
        recaler (k);
    publierPlan();
}

Macros::~Macros()
{
    for (auto* p : processor.getParameters())
        p->removeListener (this);
}

void Macros::definirEchelle (const juce::String& id, const std::vector<float>& normalisees)
{
    if (nbEchelles >= static_cast<int> (echelles.size()) || normalisees.empty() || echelleDe (id) >= 0)
        return;
    auto& e = echelles[static_cast<size_t> (nbEchelles)];
    e.id = id;
    e.n = juce::jmin (static_cast<int> (normalisees.size()), static_cast<int> (e.valeurs.size()));
    for (int k = 0; k < e.n; ++k)
        e.valeurs[static_cast<size_t> (k)] = juce::jlimit (0.0f, 1.0f, normalisees[static_cast<size_t> (k)]);
    ++nbEchelles;
    publierPlan();
    for (int k = 0; k < nb; ++k)
        recaler (k);
}

int Macros::echelleDe (const juce::String& id) const noexcept
{
    for (int k = 0; k < nbEchelles; ++k)
        if (echelles[static_cast<size_t> (k)].id == id)
            return k;
    return -1;
}

float Macros::parEchelle (const Echelle& e, float x) noexcept
{
    if (e.n <= 0)
        return x;
    const int i = juce::jlimit (0, e.n - 1, juce::roundToInt (juce::jlimit (0.0f, 1.0f, x) * static_cast<float> (e.n - 1)));
    return e.valeurs[static_cast<size_t> (i)];
}

float Macros::versReglage (const CibleMacro& c, float x) const noexcept
{
    const int e = c.echelle ? echelleDe (c.id) : -1;
    return e >= 0 ? parEchelle (echelles[static_cast<size_t> (e)], x) : x;
}

float Macros::depuisReglage (const CibleMacro& c, float v) const noexcept
{
    const int k = c.echelle ? echelleDe (c.id) : -1;
    if (k < 0)
        return v;
    const auto& e = echelles[static_cast<size_t> (k)];
    if (e.n <= 1)
        return 0.0f;
    int meilleur = 0;
    for (int i = 1; i < e.n; ++i)
        if (std::abs (e.valeurs[static_cast<size_t> (i)] - v) < std::abs (e.valeurs[static_cast<size_t> (meilleur)] - v))
            meilleur = i;
    return static_cast<float> (meilleur) / static_cast<float> (e.n - 1);
}

bool Macros::estMacro (int index) const noexcept
{
    for (const int r : rangsMacros)
        if (r == index)
            return true;
    return false;
}

void Macros::parameterValueChanged (int index, float)
{
    // Peut venir du fil audio (automation de l'hote) : des atomiques seulement. Les macros aussi sont suivies (une macro
    // que l'hote automatise ne se recale pas a un changement de page).
    if (index < 0 || index >= nbParametres)
        return;
    if (ecriture.load() || ecritureAudio.load() || interne.load() > 0 || gestes[static_cast<size_t> (index)].load() > 0)
        return;
    const auto maintenant = juce::Time::getMillisecondCounter();
    hote[static_cast<size_t> (index)].store (maintenant != 0 ? maintenant : 1u); // 0 : jamais
}

void Macros::parameterGestureChanged (int index, bool debut)
{
    // Appele sous le verrou des rappels du reglage : rien de lourd ici (l'assignation se fait dans suivre()).
    if (index < 0 || index >= nbParametres)
        return;
    auto& g = gestes[static_cast<size_t> (index)];
    if (debut)
        g.fetch_add (1);
    else if (g.fetch_sub (1) <= 0)
        g.store (0);
    // Apprentissage : un geste de l'interface (fil de message) sur un reglage qui n'est pas une macro, ni une ecriture
    // du plugin lui-meme (emplacement, pupitres, macro).
    if (debut && enApprentissage >= 0 && ! ecriture.load() && interne.load() == 0 && ! estMacro (index)
        && juce::MessageManager::existsAndIsCurrentThread())
        appris.store (index);
}

int Macros::rangDe (const juce::String& id) const noexcept
{
    const auto& parametres = processor.getParameters();
    for (int i = 0; i < nbParametres; ++i)
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (parametres[i]); r != nullptr && r->getParameterID() == id)
            return i;
    return -1;
}

juce::RangedAudioParameter* Macros::parametre (const juce::String& id) const
{
    for (auto* p : processor.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p); r != nullptr && r->getParameterID() == id)
            return r;
    return nullptr;
}

float Macros::valeurMacro (int k) const noexcept
{
    const int r = rangsMacros[static_cast<size_t> (k)];
    return r >= 0 ? processor.getParameters()[r]->getValue() : 0.0f;
}

void Macros::poserMacro (int k, float v)
{
    const int r = rangsMacros[static_cast<size_t> (k)];
    if (r < 0)
        return;
    auto* p = processor.getParameters()[r];
    v = juce::jlimit (0.0f, 1.0f, v);
    if (std::abs (p->getValue() - v) > 1.0e-6f)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (v);
        p->endChangeGesture();
    }
    vues[static_cast<size_t> (k)] = p->getValue();
}

void Macros::recaler (int k)
{
    // La macro se pose la ou est son premier reglage dans sa plage : la toucher ne fait rien sauter.
    const auto& m = macro (k);
    const int r = rangsMacros[static_cast<size_t> (k)];
    const bool tenue = r >= 0 && recent (hote[static_cast<size_t> (r)].load());
    if (m.cibles.empty() || tenue) // une macro que l'hote automatise reste ou il la met
    {
        vues[static_cast<size_t> (k)] = valeurMacro (k);
        return;
    }
    const auto& c = m.cibles.front();
    if (auto* p = parametre (c.id))
    {
        const float ecart = c.max - c.min;
        const float v = std::abs (ecart) < 1.0e-6f ? valeurMacro (k) : (depuisReglage (c, p->getValue()) - c.min) / ecart;
        poserMacro (k, v);
    }
}

void Macros::ecrireCible (juce::RangedAudioParameter& p, float normalisee)
{
    // Un reglage qu'on est en train de tirer (souris, autre geste) n'est pas ecrit : le geste gagne.
    if (const int i = p.getParameterIndex(); i >= 0 && i < nbParametres && gestes[static_cast<size_t> (i)].load() > 0)
        return;
    // Le pas du reglage (un menu, un entier) : la valeur qu'il prendra vraiment.
    const float voulue = p.convertTo0to1 (p.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, normalisee)));
    if (std::abs (p.getValue() - voulue) < 1.0e-6f)
        return;
    ecriture = true;
    p.beginChangeGesture();
    p.setValueNotifyingHost (voulue);
    p.endChangeGesture();
    ecriture = false;
}

bool Macros::recent (juce::uint32 t) noexcept
{
    // Ecart signe : une date posee dans la milliseconde courante (ou un compteur qui repasse par 0) compte comme recente.
    if (t == 0)
        return false;
    const auto ecart = static_cast<std::int32_t> (juce::Time::getMillisecondCounter() - t);
    return ecart < static_cast<std::int32_t> (tenueHote);
}

bool Macros::tenuParHote (const juce::String& id) const noexcept
{
    const int i = rangDe (id);
    if (i < 0)
        return false;
    return recent (hote[static_cast<size_t> (i)].load());
}

void Macros::appliquer (int k, float v)
{
    for (const auto& c : macro (k).cibles)
        if (auto* p = parametre (c.id); p != nullptr && ! tenuParHote (c.id))
            ecrireCible (*p, versReglage (c, c.min + v * (c.max - c.min)));
}

void Macros::publierPlan()
{
    for (int k = 0; k < nb; ++k)
    {
        const auto& cibles = macro (k).cibles;
        for (int c = 0; c < ciblesMax; ++c)
        {
            auto& pc = plan[static_cast<size_t> (k)][static_cast<size_t> (c)];
            const int rang = c < static_cast<int> (cibles.size()) ? rangDe (cibles[static_cast<size_t> (c)].id) : -1;
            const int ech = rang >= 0 && cibles[static_cast<size_t> (c)].echelle ? echelleDe (cibles[static_cast<size_t> (c)].id) : -1;
            // Le rang d'abord invalide, puis la plage, puis le rang : le fil audio ne lit jamais un rang avec la plage
            // d'une autre cible (il saute une cible en cours d'ecriture).
            if (pc.rang.load() == rang && rang >= 0 && pc.min.load() == cibles[static_cast<size_t> (c)].min
                && pc.max.load() == cibles[static_cast<size_t> (c)].max && pc.echelle.load() == ech)
                continue;
            pc.rang.store (-1);
            if (rang >= 0)
            {
                pc.min.store (cibles[static_cast<size_t> (c)].min);
                pc.max.store (cibles[static_cast<size_t> (c)].max);
                pc.echelle.store (ech);
            }
            pc.rang.store (rang);
        }
    }
}

void Macros::publierNoms()
{
    for (int k = 0; k < nb; ++k)
        if (const int r = rangsMacros[static_cast<size_t> (k)]; r >= 0)
            if (auto* p = dynamic_cast<ReglageMacro*> (processor.getParameters()[r]))
                p->nommer (macro (k).cibles.empty() ? juce::String() : nomDe (k));
}

void Macros::suivreHorsTempsReel() noexcept
{
    const auto& parametres = processor.getParameters();
    for (int k = 0; k < nb; ++k)
    {
        const float v = valeurMacro (k);
        if (v == vues[static_cast<size_t> (k)].load())
            continue;
        vues[static_cast<size_t> (k)].store (v);
        for (const auto& pc : plan[static_cast<size_t> (k)])
        {
            const int rang = pc.rang.load();
            if (rang < 0 || rang >= nbParametres)
                continue;
            if (recent (hote[static_cast<size_t> (rang)].load()) || gestes[static_cast<size_t> (rang)].load() > 0)
                continue;
            auto* p = dynamic_cast<juce::RangedAudioParameter*> (parametres[rang]);
            if (p == nullptr)
                continue;
            const float mini = pc.min.load(), maxi = pc.max.load();
            float normalisee = juce::jlimit (0.0f, 1.0f, mini + v * (maxi - mini));
            if (const int e = pc.echelle.load(); e >= 0 && e < static_cast<int> (echelles.size()))
                normalisee = parEchelle (echelles[static_cast<size_t> (e)], normalisee); // etape CD
            const float voulue = p->convertTo0to1 (p->convertFrom0to1 (normalisee)); // le pas du reglage, comme ecrireCible
            if (std::abs (p->getValue() - voulue) < 1.0e-6f)
                continue;
            ecritureAudio = true; // son propre drapeau : le fil de message a le sien (ecriture)
            p->setValueNotifyingHost (voulue);
            ecritureAudio = false;
        }
    }
}

void Macros::suivre()
{
    publierPlan();
    publierNoms();
    // Rendu hors temps reel : processBlock applique les macros (suivreHorsTempsReel) ; la minuterie ne s'en mele pas
    // (deux fils qui ecrivent les memes reglages rendraient l'export non deterministe).
    if (processor.isNonRealtime())
        return;
    if (const int i = appris.exchange (-1); i >= 0 && enApprentissage >= 0)
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (processor.getParameters()[i]))
        {
            // Etape BA1 (relecture) : un reglage deja pilote par une autre macro de la page n'est pas repris (le mode
            // Assigner fait apprendre les macros l'une apres l'autre : retoucher un reglage ne le double pas).
            bool ailleurs = false;
            for (int j = 0; j < nb; ++j)
                if (j != enApprentissage)
                    for (const auto& c : pages[static_cast<size_t> (pageCourante)].macros[static_cast<size_t> (j)].cibles)
                        ailleurs = ailleurs || c.id == r->getParameterID();
            if (! ailleurs)
            {
                const int k = enApprentissage;
                enApprentissage = -1;
                assigner (k, r->getParameterID(), 0.0f, 1.0f, true); // deja la : sa plage est gardee
            }
        }
    for (int k = 0; k < nb; ++k)
    {
        const float v = valeurMacro (k);
        if (v == vues[static_cast<size_t> (k)].load())
            continue;
        vues[static_cast<size_t> (k)] = v;
        appliquer (k, v);
    }
}

void Macros::choisirPage (int page)
{
    page = juce::jlimit (0, nbPages - 1, page);
    suivre(); // ce qui a bouge sur l'ancienne page s'applique a ses reglages, pas a ceux de la nouvelle
    {
        const juce::ScopedLock garde (verrou);
        pageCourante = page;
        historique.clear(); // un tirage d'une autre page ne s'annule pas ici
    }
    enApprentissage = -1;
    for (int k = 0; k < nb; ++k)
        recaler (k);
}

void Macros::retablirPage()
{
    suivre();
    {
        const juce::ScopedLock garde (verrou);
        pages[static_cast<size_t> (pageCourante)] = pageParDefaut (pageCourante);
    }
    enApprentissage = -1;
    for (int k = 0; k < nb; ++k)
        recaler (k);
}

bool Macros::assigner (int k, const juce::String& id, float min, float max, bool garderPlage)
{
    if (k < 0 || k >= nb)
        return false;
    auto* p = parametre (id);
    if (p == nullptr)
        return false;
    for (const auto* m : ids)
        if (id == m)
            return false;
    suivre();
    auto& m = pages[static_cast<size_t> (pageCourante)].macros[static_cast<size_t> (k)];
    min = juce::jlimit (0.0f, 1.0f, min);
    max = juce::jlimit (0.0f, 1.0f, max);
    {
        const juce::ScopedLock garde (verrou);
        for (auto& c : m.cibles)
            if (c.id == id)
            {
                if (! garderPlage)
                {
                    c.min = min;
                    c.max = max;
                }
                return true;
            }
        if (static_cast<int> (m.cibles.size()) >= ciblesMax)
            return false;
        m.cibles.push_back ({ id, min, max });
    }
    if (m.cibles.size() == 1)
        recaler (k);
    return true;
}

void Macros::retirer (int k, int cible)
{
    if (k < 0 || k >= nb)
        return;
    suivre();
    auto& m = pages[static_cast<size_t> (pageCourante)].macros[static_cast<size_t> (k)];
    if (cible < 0 || cible >= static_cast<int> (m.cibles.size()))
        return;
    {
        const juce::ScopedLock garde (verrou);
        m.cibles.erase (m.cibles.begin() + cible);
        if (m.cibles.empty())
            m.nom = {};
    }
    recaler (k);
}

void Macros::reglerPlage (int k, int cible, float min, float max)
{
    if (k < 0 || k >= nb)
        return;
    suivre();
    auto& m = pages[static_cast<size_t> (pageCourante)].macros[static_cast<size_t> (k)];
    if (cible < 0 || cible >= static_cast<int> (m.cibles.size()))
        return;
    {
        const juce::ScopedLock garde (verrou);
        m.cibles[static_cast<size_t> (cible)].min = juce::jlimit (0.0f, 1.0f, min);
        m.cibles[static_cast<size_t> (cible)].max = juce::jlimit (0.0f, 1.0f, max);
    }
    // La plage change ce que vaut la macro : ses reglages suivent tout de suite (on entend la plage qu'on regle).
    appliquer (k, valeurMacro (k));
}

float Macros::valeurTiree (std::uint32_t n, int k) noexcept
{
    // SplitMix64 du numero du tirage et de la macro : meme tirage, memes valeurs, sur toutes les machines.
    std::uint64_t z = (static_cast<std::uint64_t> (n) << 8) + static_cast<std::uint64_t> (k) + 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<float> (z % 101u) / 100.0f;
}

void Macros::tirer()
{
    suivre();
    Instantane avant;
    for (int k = 0; k < nb; ++k)
    {
        avant.macros[static_cast<size_t> (k)] = valeurMacro (k);
        for (const auto& c : macro (k).cibles)
            if (auto* p = parametre (c.id))
                avant.reglages.emplace_back (c.id, p->getValue());
    }
    historique.push_back (std::move (avant));
    if (static_cast<int> (historique.size()) > historiqueMax)
        historique.erase (historique.begin());
    ++tirage;
    for (int k = 0; k < nb; ++k)
        if (! macro (k).cibles.empty())
        {
            const int r = rangsMacros[static_cast<size_t> (k)];
            if (r < 0)
                continue;
            auto* p = processor.getParameters()[r];
            p->beginChangeGesture();
            p->setValueNotifyingHost (valeurTiree (tirage, k));
            p->endChangeGesture();
        }
    suivre();
}

bool Macros::annuler()
{
    if (historique.empty())
        return false;
    suivre();
    const auto avant = historique.back();
    historique.pop_back();
    // Les reglages d'abord, tels qu'ils etaient (une plage ne les retrouve pas toujours), puis les macros sans effet.
    for (auto it = avant.reglages.rbegin(); it != avant.reglages.rend(); ++it)
        if (auto* p = parametre (it->first); p != nullptr && ! tenuParHote (it->first))
            ecrireCible (*p, it->second);
    for (int k = 0; k < nb; ++k)
        poserMacro (k, avant.macros[static_cast<size_t> (k)]);
    if (tirage > 0)
        --tirage;
    return true;
}

juce::String Macros::nomReglage (const juce::String& id) const
{
    if (auto* p = parametre (id))
        return p->getName (64);
    return id;
}

juce::String Macros::nomDe (int k) const
{
    const auto& m = macro (k);
    if (m.nom.isNotEmpty())
        return m.nom;
    if (m.cibles.size() == 1)
        return nomReglage (m.cibles.front().id);
    // Etape BA1 (PALIER-5.md 8) : la macro prend le nom de ce qu'on lui assigne, meme a plusieurs reglages.
    if (m.cibles.size() > 1)
        return nomReglage (m.cibles.front().id) + " +" + juce::String (static_cast<int> (m.cibles.size()) - 1);
    return "Macro " + juce::String (k + 1);
}

juce::String Macros::texteValeur (int k) const
{
    const auto& m = macro (k);
    if (m.cibles.size() == 1)
        if (auto* p = parametre (m.cibles.front().id))
            return p->getCurrentValueAsText();
    return juce::String (juce::roundToInt (valeurMacro (k) * 100.0f)) + " %";
}

juce::ValueTree Macros::ecrire() const
{
    const juce::ScopedLock garde (verrou);
    juce::ValueTree arbre ("MACROS");
    arbre.setProperty ("page", pageCourante, nullptr);
    arbre.setProperty ("tirage", static_cast<juce::int64> (tirage), nullptr);
    for (const auto& p : pages)
    {
        juce::ValueTree pa ("PAGE");
        pa.setProperty ("nom", p.nom, nullptr);
        for (const auto& m : p.macros)
        {
            juce::ValueTree ma ("MACRO");
            ma.setProperty ("nom", m.nom, nullptr);
            for (const auto& c : m.cibles)
            {
                juce::ValueTree ci ("CIBLE");
                ci.setProperty ("id", c.id, nullptr);
                ci.setProperty ("min", c.min, nullptr);
                ci.setProperty ("max", c.max, nullptr);
                if (c.echelle)
                    ci.setProperty ("echelle", true, nullptr); // etape CD (absent : faux)
                ma.appendChild (ci, nullptr);
            }
            pa.appendChild (ma, nullptr);
        }
        arbre.appendChild (pa, nullptr);
    }
    return arbre;
}

void Macros::lire (const juce::ValueTree& arbre)
{
    const juce::ScopedLock garde (verrou); // aucun reglage n'est ecrit ici : l'hote n'est pas prevenu sous le verrou
    enApprentissage = -1;
    historique.clear();
    for (int k = 0; k < nbPages; ++k)
        pages[static_cast<size_t> (k)] = pageParDefaut (k);
    pageCourante = 0;
    tirage = 0;
    if (! arbre.isValid())
        return;
    const auto lu = [] (const juce::var& v, float defaut)
    {
        const auto x = static_cast<double> (v);
        return std::isfinite (x) ? juce::jlimit (0.0f, 1.0f, static_cast<float> (x)) : defaut;
    };
    // Etape CD : une page inconnue (au-dela des pages, version plus recente) : la page Libre, comme avant la page Motifs.
    if (const int lue = static_cast<int> (arbre.getProperty ("page", 0)); lue >= nbPages)
        pageCourante = pageLibre;
    else
        pageCourante = juce::jmax (0, lue);
    tirage = static_cast<std::uint32_t> (juce::jlimit<juce::int64> (0, 1000000000, static_cast<juce::int64> (arbre.getProperty ("tirage", 0))));
    for (int k = 0; k < nbPages && k < arbre.getNumChildren(); ++k)
    {
        const auto pa = arbre.getChild (k);
        if (! pa.hasType ("PAGE"))
            continue;
        auto& page = pages[static_cast<size_t> (k)];
        page.nom = pa.getProperty ("nom", page.nom).toString().substring (0, 40);
        for (int j = 0; j < nb; ++j)
        {
            auto& m = page.macros[static_cast<size_t> (j)];
            m = {};
            if (j >= pa.getNumChildren())
                continue;
            const auto ma = pa.getChild (j);
            m.nom = ma.getProperty ("nom", {}).toString().substring (0, 40);
            for (int c = 0; c < ma.getNumChildren() && static_cast<int> (m.cibles.size()) < ciblesMax; ++c)
            {
                const auto ci = ma.getChild (c);
                const auto id = ci.getProperty ("id", {}).toString();
                bool estUneMacro = false;
                for (const auto* x : ids)
                    estUneMacro = estUneMacro || id == x;
                if (parametre (id) == nullptr || estUneMacro) // reglage inconnu (version plus recente) : ignore
                    continue;
                m.cibles.push_back ({ id, lu (ci.getProperty ("min", 0.0), 0.0f), lu (ci.getProperty ("max", 1.0), 1.0f),
                                      static_cast<bool> (ci.getProperty ("echelle", false)) });
            }
        }
    }
}

void Macros::apresChargement (bool macrosDansLEtat)
{
    publierPlan();
    // Les valeurs relues ne s'appliquent pas : le Set sonne comme il a ete sauve. Un etat d'avant XM (pas de macros) :
    // les macros se posent sur leurs reglages.
    for (int k = 0; k < nb; ++k)
    {
        if (macrosDansLEtat)
            vues[static_cast<size_t> (k)] = valeurMacro (k);
        else
            recaler (k);
    }
}
} // namespace compost_plugin
