// OSC 1.0 minimal (UDP) pour Boson : ecrire et lire un message dans un tampon de taille fixe, sans allocation.
// Types : i (int32), f (float32), s (texte). L'envoi sur le reseau est fait par le plugin, hors processBlock.
#pragma once

#include <cstdint>
#include <cstring>

namespace droz::osc
{
constexpr int tailleMax = 512;

inline int arrondi4 (int n) noexcept { return (n + 3) & ~3; }

class Message
{
public:
    explicit Message (const char* adresse) noexcept
    {
        ecrireTexte (adresse);
        typesDebut = taille;
        // la virgule des types ; les types et leur rembourrage sont recrits a chaque ajout
        types[0] = ',';
        nbTypes = 1;
        recopierTypes();
    }

    Message& i (int32_t v) noexcept { return ajouter ('i', (uint32_t) v); }
    Message& f (float v) noexcept { uint32_t u; std::memcpy (&u, &v, 4); return ajouter ('f', u); }
    Message& s (const char* texte) noexcept
    {
        if (! ajouterType ('s'))
            return *this;
        const int n = (int) std::strlen (texte) + 1;
        if (debutArgs + nbArgs + arrondi4 (n) > tailleMax)
        {
            plein = true;
            return *this;
        }
        std::memcpy (args + nbArgs, texte, (size_t) n);
        std::memset (args + nbArgs + n, 0, (size_t) (arrondi4 (n) - n));
        nbArgs += arrondi4 (n);
        return *this;
    }

    /** Le paquet pret a envoyer. */
    const char* donnees() noexcept { assembler(); return paquet; }
    int tailleOctets() noexcept { assembler(); return plein ? 0 : debutArgs + nbArgs; }
    bool valide() const noexcept { return ! plein; }

private:
    char tete[tailleMax] {};
    char types[64] {};
    char args[tailleMax] {};
    char paquet[tailleMax] {};
    int taille = 0, typesDebut = 0, nbTypes = 0, debutArgs = 0, nbArgs = 0;
    bool plein = false;

    void ecrireTexte (const char* t) noexcept
    {
        const int n = (int) std::strlen (t) + 1;
        if (arrondi4 (n) > tailleMax / 2)
        {
            plein = true;
            return;
        }
        std::memcpy (tete, t, (size_t) n);
        taille = arrondi4 (n);
    }
    bool ajouterType (char t) noexcept
    {
        if (nbTypes >= 63)
        {
            plein = true;
            return false;
        }
        types[nbTypes++] = t;
        recopierTypes();
        return true;
    }
    void recopierTypes() noexcept { debutArgs = typesDebut + arrondi4 (nbTypes + 1); }
    Message& ajouter (char t, uint32_t u) noexcept
    {
        if (! ajouterType (t) || debutArgs + nbArgs + 4 > tailleMax)
        {
            plein = true;
            return *this;
        }
        args[nbArgs++] = (char) (u >> 24);
        args[nbArgs++] = (char) (u >> 16);
        args[nbArgs++] = (char) (u >> 8);
        args[nbArgs++] = (char) u;
        return *this;
    }
    void assembler() noexcept
    {
        if (plein)
            return;
        std::memcpy (paquet, tete, (size_t) taille);
        std::memset (paquet + typesDebut, 0, (size_t) (debutArgs - typesDebut));
        std::memcpy (paquet + typesDebut, types, (size_t) nbTypes);
        std::memcpy (paquet + debutArgs, args, (size_t) nbArgs);
    }
};

/** Lit un message recu. Tout accesseur hors limites rend une valeur neutre et marque le message invalide. */
class Lecteur
{
public:
    Lecteur (const char* d, int n) noexcept : data (d), taille (n)
    {
        adresse_ = texteA (0, pos);
        if (adresse_ == nullptr || adresse_[0] != '/')
        {
            ok = false;
            return;
        }
        const char* t = texteA (pos, pos);
        if (t == nullptr || t[0] != ',')
        {
            ok = false;
            return;
        }
        types_ = t + 1;
    }

    bool valide() const noexcept { return ok; }
    const char* adresse() const noexcept { return ok ? adresse_ : ""; }
    const char* types() const noexcept { return ok ? types_ : ""; }
    bool estAdresse (const char* a) const noexcept { return ok && std::strcmp (adresse_, a) == 0; }

    /** Argument suivant, converti au besoin (i <-> f). */
    float flottant() noexcept
    {
        const char t = prochainType();
        if (t == 'f') { const uint32_t u = mot(); float v; std::memcpy (&v, &u, 4); return v; }
        if (t == 'i') return (float) (int32_t) mot();
        ok = false;
        return 0.0f;
    }
    int32_t entier() noexcept
    {
        const char t = prochainType();
        if (t == 'i') return (int32_t) mot();
        if (t == 'f') { const uint32_t u = mot(); float v; std::memcpy (&v, &u, 4); return (int32_t) v; }
        ok = false;
        return 0;
    }
    const char* texte() noexcept
    {
        if (prochainType() != 's') { ok = false; return ""; }
        const char* t = texteA (pos, pos);
        if (t == nullptr) { ok = false; return ""; }
        return t;
    }
    int nbArguments() const noexcept { return ok ? (int) std::strlen (types_) : 0; }

private:
    const char* data;
    int taille;
    int pos = 0;
    int indiceType = 0;
    const char* adresse_ = nullptr;
    const char* types_ = "";
    bool ok = true;

    const char* texteA (int debut, int& fin) const noexcept
    {
        for (int k = debut; k < taille; ++k)
            if (data[k] == 0)
            {
                fin = arrondi4 (k + 1);
                return fin <= taille ? data + debut : nullptr;
            }
        return nullptr;
    }
    char prochainType() noexcept { return (ok && types_[indiceType] != 0) ? types_[indiceType++] : 0; }
    uint32_t mot() noexcept
    {
        if (pos + 4 > taille) { ok = false; return 0; }
        const auto* u = reinterpret_cast<const unsigned char*> (data + pos);
        pos += 4;
        return ((uint32_t) u[0] << 24) | ((uint32_t) u[1] << 16) | ((uint32_t) u[2] << 8) | (uint32_t) u[3];
    }
};
} // namespace droz::osc
