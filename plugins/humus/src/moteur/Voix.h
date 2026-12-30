// Moteur de son de Humus, palier 0 : huit voix, une dent de scie, une enveloppe courte.
// C++ pur, sans JUCE, sans allocation : ce dossier est fait pour sortir un jour dans libs/ (Compost l'embarquera).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace humus
{
constexpr int nombreDeVoix = 8;
constexpr float niveauParVoix = 0.11f; // huit voix a fond restent sous 0 dBFS, depassement du PolyBLEP compris

/** Frequence d'une note MIDI, la 440 Hz au numero 69. */
inline double frequenceDeNote (int note) noexcept
{
    return 440.0 * std::pow (2.0, (note - 69) / 12.0);
}

/** Correction PolyBLEP d'une discontinuite : `t` = phase (0..1), `dt` = pas de phase par echantillon. */
inline double polyBlep (double t, double dt) noexcept
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0;
    }
    if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

/** Une voix : dent de scie a bande limitee, enveloppe attaque / relachement en rampes droites. */
class Voix
{
public:
    void preparer (double frequenceEchantillonnage) noexcept
    {
        fe = frequenceEchantillonnage;
        pasAttaque = static_cast<float> (1.0 / (0.002 * fe));     // 2 ms : net, sans clic
        pasRelachement = static_cast<float> (1.0 / (0.060 * fe)); // 60 ms
        couper();
    }

    /** Coupe net, sans relachement (preparation, etat remis a neuf). */
    void couper() noexcept
    {
        note = -1;
        tenue = false;
        enveloppe = 0.0f;
        phase = 0.0;
    }

    void jouer (int numero, float velocite, std::uint64_t instant) noexcept
    {
        // Une voix qui sonne encore (vol de voix, note rejouee) garde sa phase et son enveloppe : la remettre a
        // zero ferait un clic. Une voix au repos repart de la phase 0 : chaque note d'une basse a la meme attaque.
        if (enveloppe <= 0.0f)
            phase = 0.0;
        note = numero;
        tenue = true;
        niveau = velocite;
        age = instant;
        pas = std::min (0.45, frequenceDeNote (numero) / fe);
    }

    void relacher() noexcept { tenue = false; }

    bool libre() const noexcept { return ! tenue && enveloppe <= 0.0f; }
    bool tient (int numero) const noexcept { return tenue && note == numero; }
    bool sonne (int numero) const noexcept { return note == numero && ! libre(); }
    bool estTenue() const noexcept { return tenue; }
    std::uint64_t depuis() const noexcept { return age; }

    float suivant() noexcept
    {
        if (tenue)
            enveloppe = std::min (1.0f, enveloppe + pasAttaque);
        else if (enveloppe > 0.0f)
            enveloppe = std::max (0.0f, enveloppe - pasRelachement); // retombe a zero exact : silence vrai
        else
            return 0.0f;

        const double scie = 2.0 * phase - 1.0 - polyBlep (phase, pas);
        phase += pas;
        if (phase >= 1.0)
            phase -= 1.0;
        return static_cast<float> (scie) * enveloppe * niveau * niveauParVoix;
    }

private:
    double fe = 48000.0, phase = 0.0, pas = 0.0;
    float enveloppe = 0.0f, niveau = 0.0f, pasAttaque = 0.0f, pasRelachement = 0.0f;
    int note = -1;
    bool tenue = false;
    std::uint64_t age = 0;
};

/** Les huit voix et leur attribution. Mono en sortie : la stereo viendra avec les couches (palier 2). */
class Moteur
{
public:
    void preparer (double frequenceEchantillonnage) noexcept
    {
        for (auto& v : voix)
            v.preparer (frequenceEchantillonnage);
        compteur = 0;
    }

    void noteOn (int numero, float velocite) noexcept
    {
        ++compteur;
        // La meme note rejouee reprend sa voix, meme en plein relachement : pas deux voix sur la meme hauteur.
        for (auto& v : voix)
            if (v.sonne (numero))
                return v.jouer (numero, velocite, compteur);
        for (auto& v : voix)
            if (v.libre())
                return v.jouer (numero, velocite, compteur);
        // Plus de voix libre : on prend d'abord la plus ancienne en relachement, sinon la plus ancienne tout court.
        Voix* choisie = nullptr;
        for (auto& v : voix)
            if (! v.estTenue() && (choisie == nullptr || v.depuis() < choisie->depuis()))
                choisie = &v;
        if (choisie == nullptr)
            for (auto& v : voix)
                if (choisie == nullptr || v.depuis() < choisie->depuis())
                    choisie = &v;
        choisie->jouer (numero, velocite, compteur);
    }

    void noteOff (int numero) noexcept
    {
        for (auto& v : voix)
            if (v.tient (numero))
                v.relacher();
    }

    /** Toutes les notes relachees (CC 123, CC 120, arret). */
    void toutRelacher() noexcept
    {
        for (auto& v : voix)
            v.relacher();
    }

    float suivant() noexcept
    {
        float somme = 0.0f;
        for (auto& v : voix)
            somme += v.suivant();
        return somme;
    }

private:
    std::array<Voix, nombreDeVoix> voix;
    std::uint64_t compteur = 0;
};
} // namespace humus
