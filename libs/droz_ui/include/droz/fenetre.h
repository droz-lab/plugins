#pragma once

// La fenetre d'un plugin chez son hote (Fx, 02/01/2027) : elle tient dans l'ecran, barre des taches et barre de titre comprises,
// et la barre d'espace lance ou arrete la lecture de Live sans en sortir. Mode d'emploi : docs/HABILLAGE.md, "La fenetre chez l'hote".

#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

namespace droz::ui
{
/** Ce que l'hote met autour de l'interface : bords a gauche et a droite, barre de titre et bord du bas. Sous Windows a 100 % :
    16 et 39 points ; un peu de marge en plus. */
inline constexpr int cadreHoteLargeur = 20, cadreHoteHauteur = 44;

/** La plus grande echelle d'une page largeur x hauteur dont la fenetre entiere tient dans "ecran" (barre des taches deja otee). */
inline float echelleQuiTient (juce::Rectangle<int> ecran, int largeur, int hauteur) noexcept
{
    return juce::jmax (0.1f, juce::jmin (static_cast<float> (ecran.getWidth() - cadreHoteLargeur) / static_cast<float> (largeur),
                                         static_cast<float> (ecran.getHeight() - cadreHoteHauteur) / static_cast<float> (hauteur)));
}

/** L'ecran ou se trouve le composant, sans la barre des taches ; vide s'il n'est pas a l'ecran (test, capture). */
inline juce::Rectangle<int> ecranDe (const juce::Component& c)
{
    if (c.getPeer() == nullptr)
        return {};
    const auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (c.getScreenBounds());
    return d != nullptr ? d->userBounds.toNearestInt() : juce::Rectangle<int>();
}

#if JUCE_WINDOWS
/** Envoie une frappe d'espace a la fenetre principale de Live, s'il est l'hote (directement, ou par un device Max). Faux sinon.
    Les fonctions de Windows sont prises a l'execution : pas de windows.h dans un en-tete commun. */
inline bool espaceVersLive()
{
    using Fenetre = void*;
    juce::DynamicLibrary user ("user32.dll"), noyau ("kernel32.dll");
    const auto chercher = reinterpret_cast<Fenetre (__stdcall*) (Fenetre, Fenetre, const wchar_t*, const wchar_t*)> (user.getFunction ("FindWindowExW"));
    const auto proprietaire = reinterpret_cast<unsigned long (__stdcall*) (Fenetre, unsigned long*)> (user.getFunction ("GetWindowThreadProcessId"));
    const auto poster = reinterpret_cast<int (__stdcall*) (Fenetre, unsigned int, std::uintptr_t, std::intptr_t)> (user.getFunction ("PostMessageW"));
    const auto ici = reinterpret_cast<unsigned long (__stdcall*)()> (noyau.getFunction ("GetCurrentProcessId"));
    if (chercher == nullptr || proprietaire == nullptr || poster == nullptr || ici == nullptr)
        return false;
    for (Fenetre f = chercher (nullptr, nullptr, L"Ableton Live Window Class", nullptr); f != nullptr; f = chercher (nullptr, f, L"Ableton Live Window Class", nullptr))
    {
        unsigned long processus = 0;
        proprietaire (f, &processus);
        if (processus != ici())
            continue; // un autre Live ouvert
        constexpr unsigned int appui = 0x0100, relache = 0x0101; // WM_KEYDOWN, WM_KEYUP
        constexpr std::uintptr_t espace = 0x20;
        constexpr std::intptr_t touche = 1 | (0x39 << 16);
        return poster (f, appui, espace, touche) != 0 && poster (f, relache, espace, touche | (std::intptr_t { 3 } << 30)) != 0;
    }
    return false;
}
#else
inline bool espaceVersLive() { return false; } // ailleurs : la touche repart a l'hote, comme avant
#endif

/** A garder en membre de l'editeur, apres tout le reste. A l'ouverture, une fenetre plus grande que l'ecran (Set venu d'une autre
    machine) est ramenee a sa taille ; et la barre d'espace va a Live. Un champ de texte garde ses espaces. */
class FenetreHote final : private juce::ComponentListener, private juce::KeyListener, private juce::AsyncUpdater
{
public:
    explicit FenetreHote (juce::Component& e) : editeur (e)
    {
        editeur.setWantsKeyboardFocus (true); // un clic dans la page lui donne le clavier ; sinon l'espace n'arrive pas ici
        editeur.addKeyListener (this);
        editeur.addComponentListener (this);
    }
    ~FenetreHote() override
    {
        cancelPendingUpdate();
        editeur.removeComponentListener (this);
        editeur.removeKeyListener (this);
    }

    /** Ramene la fenetre a l'ecran, une fois par ouverture. Appele tout seul ; public pour les tests. */
    void poser()
    {
        const auto ecran = ecranDe (editeur);
        if (vue || ecran.isEmpty() || editeur.getWidth() <= 0 || editeur.getHeight() <= 0)
            return;
        vue = true;
        if (const float e = echelleQuiTient (ecran, editeur.getWidth(), juce::roundToInt (static_cast<float> (editeur.getHeight()) * (1.0f + enPlus))); e < 1.0f)
        {
            const juce::ScopedValueSetter<bool> garde (enCours, true);
            const float l = static_cast<float> (editeur.getWidth()), h = static_cast<float> (editeur.getHeight());
            const int largeur = static_cast<int> (l * e);
            editeur.setSize (largeur, juce::roundToInt (static_cast<float> (largeur) * h / l)); // arrondi comme le rapport fixe de JUCE : l'hote ne le reprend pas
        }
    }

    /** Vrai pendant cette reduction : l'editeur ne garde pas la taille, le Set la retrouve sur un ecran plus grand. */
    bool ajuste() const noexcept { return enCours; }

    float enPlus = 0.0f; // ce qu'une application autonome ajoute sous l'editeur (barre de transport), en part de sa hauteur
    std::function<bool()> espace = espaceVersLive; // remplace par les tests

private:
    void componentParentHierarchyChanged (juce::Component&) override { suivre(); }
    void componentVisibilityChanged (juce::Component&) override { suivre(); }
    void suivre()
    {
        if (editeur.getPeer() == nullptr)
            vue = false;
        else if (! vue)
            triggerAsyncUpdate(); // l'hote finit d'abord de poser la fenetre
    }
    void handleAsyncUpdate() override { poser(); }
    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        if (k != juce::KeyPress (juce::KeyPress::spaceKey))
            return false;
        // La repetition du clavier ne relance pas la lecture. Apres une seconde sans rien, c'est une nouvelle frappe : le
        // relachement a pu se perdre ailleurs (changement de fenetre).
        const auto avant = std::exchange (derniere, juce::Time::getMillisecondCounter());
        if (tenue && derniere - avant < 1100)
            return true;
        if (! espace())
            return false; // pas dans Live : l'hote recoit la touche comme avant
        tenue = true;
        return true;
    }
    bool keyStateChanged (bool appui, juce::Component*) override
    {
        if (! appui && tenue && ! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey))
            tenue = false;
        return false;
    }

    juce::Component& editeur;
    bool vue = false, enCours = false, tenue = false;
    juce::uint32 derniere = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FenetreHote)
};
} // namespace droz::ui
