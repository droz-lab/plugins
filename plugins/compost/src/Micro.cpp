#include "Micro.h"

#include "compost/bend.h"

#include <cmath>

namespace
{
void ecrire (juce::MidiBuffer& b, int echantillon, std::uint8_t s, std::uint8_t d1, std::uint8_t d2) noexcept
{
    const std::uint8_t o[3] { s, d1, d2 };
    b.addEvent (o, 3, echantillon);
}

void rpn (juce::MidiBuffer& b, int echantillon, int canal, int numero, int valeur) noexcept
{
    const auto s = static_cast<std::uint8_t> (0xB0 | ((canal - 1) & 0x0F));
    ecrire (b, echantillon, s, 101, 0);
    ecrire (b, echantillon, s, 100, static_cast<std::uint8_t> (numero));
    ecrire (b, echantillon, s, 6, static_cast<std::uint8_t> (valeur));
    ecrire (b, echantillon, s, 38, 0);
    ecrire (b, echantillon, s, 101, 127); // RPN nul : une donnee suivante ne touche plus ce reglage
    ecrire (b, echantillon, s, 100, 127);
}
}

void SortieMicro::oublier() noexcept
{
    for (auto& n : notes)
        n = {};
    for (auto& b : bend)
        b = -1;
    for (auto& u : usage)
        u = 0;
    horloge = 0;
    annonce = false;
}

void SortieMicro::tourner (juce::MidiBuffer& sortie, int canal, int valeur, int echantillon) noexcept
{
    if (canal < 1 || canal > 16 || bend[canal] == valeur)
        return;
    ecrire (sortie, echantillon, static_cast<std::uint8_t> (0xE0 | (canal - 1)), static_cast<std::uint8_t> (valeur & 0x7F),
            static_cast<std::uint8_t> ((valeur >> 7) & 0x7F));
    bend[canal] = valeur;
}

void SortieMicro::annoncer (juce::MidiBuffer& sortie, int echantillon) noexcept
{
    if (modeCourant == mpe)
    {
        rpn (sortie, echantillon, canalMaitre, 6, 15); // MCM : zone basse, 15 canaux membres
        for (int c = 2; c <= 16; ++c)
            if (c != canalBatterie) // la batterie garde le canal 10 et ne prend jamais de note accordee
                rpn (sortie, echantillon, c, 0, etendueMpe);
    }
    else
        for (int c = 1; c <= 16; ++c)
            if (c != canalBatterie)
                rpn (sortie, echantillon, c, 0, etendueMolette);
    for (auto& b : bend)
        b = -1;
    annonce = true;
}

int SortieMicro::notesSur (int canal) const noexcept
{
    int n = 0;
    for (const auto& x : notes)
        if (x.sonne && x.sortie == canal)
            ++n;
    return n;
}

int SortieMicro::canalMembre (juce::MidiBuffer& sortie, int echantillon) noexcept
{
    // Le canal membre libre utilise le moins recemment (RP-053 : un canal libre par note) ; aucun libre : on coupe la plus
    // ancienne note et on prend son canal (une note volee plutot qu'une molette partagee qui fausserait les deux).
    int choisi = 0;
    for (int c = 2; c <= 16; ++c)
        if (c != canalBatterie && notesSur (c) == 0 && (choisi == 0 || usage[c] < usage[choisi]))
            choisi = c;
    if (choisi != 0)
        return choisi;
    Note* vieille = nullptr;
    for (auto& n : notes)
        if (n.sonne && n.sortie != canalBatterie && (vieille == nullptr || n.age < vieille->age))
            vieille = &n;
    if (vieille == nullptr)
        return 2;
    ecrire (sortie, echantillon, static_cast<std::uint8_t> (0x80 | (vieille->sortie - 1)), static_cast<std::uint8_t> (vieille->hauteur), 0);
    vieille->sonne = false;
    vieille->coupee = true;
    usage[vieille->sortie] = ++horloge;
    return vieille->sortie;
}

void SortieMicro::lacher (juce::MidiBuffer& sortie, int echantillon) noexcept
{
    for (auto& n : notes)
        if (n.sonne)
        {
            ecrire (sortie, echantillon, static_cast<std::uint8_t> (0x80 | (n.sortie - 1)), static_cast<std::uint8_t> (n.hauteur), 0);
            n.sonne = false;
            n.coupee = true;
        }
    for (int c = 1; c <= 16; ++c)
        if (bend[c] >= 0 && bend[c] != compost::centreBend)
            tourner (sortie, c, compost::centreBend, echantillon);
}

void SortieMicro::traiter (const juce::MidiBuffer& entree, juce::MidiBuffer& sortie, const float* ecarts, bool actif, int mode) noexcept
{
    sortie.clear();
    mode = mode == molette ? static_cast<int> (molette) : static_cast<int> (mpe);
    if (! actif || ecarts == nullptr)
    {
        if (annonce)
        {
            lacher (sortie, 0);
            annonce = false;
        }
        sortie.addEvents (entree, 0, -1, 0);
        for (auto& n : notes) // de retour sur le canal de son role : un note-off en trop y est sans effet
            n.coupee = false;
        return;
    }
    if (annonce && mode != modeCourant)
    {
        lacher (sortie, 0);
        annonce = false;
    }
    modeCourant = mode;
    if (! annonce)
        annoncer (sortie, 0);

    const int etendueModee = etendue();
    for (const auto meta : entree)
    {
        const int e = meta.samplePosition;
        if (meta.numBytes < 1 || meta.numBytes > 3 || (meta.data[0] & 0xF0) == 0xF0)
        {
            sortie.addEvent (meta.data, meta.numBytes, e); // systeme (sysex, horloge...) : tel quel
            continue;
        }
        const int statut = meta.data[0] & 0xF0;
        const int canal = (meta.data[0] & 0x0F) + 1;
        const int d1 = meta.numBytes > 1 ? meta.data[1] & 0x7F : 0;
        const int d2 = meta.numBytes > 2 ? meta.data[2] & 0x7F : 0;
        if (canal == canalBatterie)
        {
            sortie.addEvent (meta.data, meta.numBytes, e);
            continue;
        }
        const bool debut = statut == 0x90 && d2 > 0;
        const bool fin = statut == 0x80 || (statut == 0x90 && d2 == 0);
        if (fin)
        {
            Note* trouvee = nullptr;
            for (auto& n : notes)
                if (n.sonne && n.source == canal && n.hauteur == d1 && (trouvee == nullptr || n.age < trouvee->age))
                    trouvee = &n;
            if (trouvee == nullptr)
            {
                // Deja coupee par ici (volee, ou lachee a un changement de sortie) : le note-off est avale (sur un canal
                // membre, il couperait une autre note). Sinon une note d'avant la mise en marche : sur son canal.
                Note* coupee = nullptr;
                for (auto& n : notes)
                    if (n.coupee && n.source == canal && n.hauteur == d1 && (coupee == nullptr || n.age < coupee->age))
                        coupee = &n;
                if (coupee != nullptr)
                    coupee->coupee = false;
                else
                    sortie.addEvent (meta.data, meta.numBytes, e);
                continue;
            }
            ecrire (sortie, e, static_cast<std::uint8_t> (0x80 | (trouvee->sortie - 1)), static_cast<std::uint8_t> (d1), static_cast<std::uint8_t> (d2));
            trouvee->sonne = false;
            usage[trouvee->sortie] = ++horloge;
            continue;
        }
        if (debut)
        {
            const float cents = ecarts[d1 % 12];
            const int valeur = compost::valeurBend (std::isfinite (cents) ? cents / 100.0 : 0.0, etendueModee);
            int sortieCanal = canal;
            if (modeCourant == mpe)
            {
                sortieCanal = canalMembre (sortie, e);
                tourner (sortie, sortieCanal, valeur, e);
            }
            else if (notesSur (canal) == 0)
                tourner (sortie, canal, valeur, e);
            else if (bend[canal] != valeur)
                approchees.fetch_add (1, std::memory_order_relaxed);
            Note* place = nullptr;
            for (auto& n : notes)
                if (! n.sonne && ! n.coupee)
                {
                    place = &n;
                    break;
                }
            for (auto& n : notes) // toutes prises : la plus vieille coupee dont le note-off n'est pas venu
                if (place == nullptr && ! n.sonne)
                    place = &n;
            if (place == nullptr)
                continue; // table pleine (64 notes) : la note n'est pas jouee plutot que sans note-off
            *place = { true, false, canal, d1, sortieCanal, ++horloge };
            ecrire (sortie, e, static_cast<std::uint8_t> (0x90 | (sortieCanal - 1)), static_cast<std::uint8_t> (d1), static_cast<std::uint8_t> (d2));
            continue;
        }
        if (modeCourant == mpe)
        {
            // Donnees de zone (CC, programme, pression, molette d'un role) : sur le canal maitre.
            std::uint8_t o[3] { static_cast<std::uint8_t> (statut | (canalMaitre - 1)), static_cast<std::uint8_t> (d1),
                                static_cast<std::uint8_t> (d2) };
            sortie.addEvent (o, meta.numBytes, e);
        }
        else if (statut == 0xE0)
            continue; // en molette par canal, la molette est a l'accordage : celle d'un role ne passe pas
        else
            sortie.addEvent (meta.data, meta.numBytes, e);
    }
}
