// Droz Riff : tout ce qui s'ecrit a l'ecran sur les motifs. Fil de l'interface seulement.
#pragma once

#include "moteur/Algos.h"

#include <juce_core/juce_core.h>

namespace riff::textes
{
inline juce::String u (const char* s) { return juce::String::fromUTF8 (s); }

struct TexteFamille
{
    const char* nom;
    const char* dit;
};
/** Dans l'ordre de Famille. */
inline const TexteFamille& famille (Famille f)
{
    static const TexteFamille l[] = {
        { "Imbriqué", "Deux boucles de longueurs différentes, peu de notes. L'intérêt vient de leur décalage." },
        { "Ligne acid", "Une mesure presque pleine de doubles croches, tirée par les accents et les glissés." },
        { "Accords liés", "Deux ou trois accords, jamais réguliers, beaucoup de silence. Une note seule les relie quand il y a une raison." },
        { "Mélodie", "Une phrase sur deux mesures : elle monte, elle descend, avec un sommet." },
        { "Frappes lourdes", "Très peu de notes, longues et graves. Les silences font le poids." },
        { "Polyrythmie", "Des frappes réparties sur peu de hauteurs, avec un trois contre deux. On retient un rythme." },
        { "Ostinato", "Une cellule têtue qui ne change pas, et une basse lente dessous qui renouvelle la couleur." },
        { "Riff rock", "Une note grave étouffée sert d'ancre, des quintes accentuées la coupent. Trois fois, puis une réponse." },
        { "Afrobeat", "Une guitare pose une question et y répond, l'autre joue dans ses trous." },
    };
    return l[juce::jlimit (0, (int) Famille::nb - 1, (int) f)];
}

inline juce::String nomNote (int pc)
{
    static const char* n[] = { "do", "do♯", "ré", "mi♭", "mi", "fa", "fa♯", "sol", "la♭", "la", "si♭", "si" };
    return u (n[((pc % 12) + 12) % 12]);
}

/** Ce qui vient d'etre fait, en toutes lettres. */
inline juce::String fait (const Compte& c)
{
    const juce::String n (c.nombre);
    juce::String t;
    switch (c.fait)
    {
        case Fait::rien: return u ("Rien à changer");
        case Fait::depart: return u ("Départ");
        case Fait::liaisonAjoutee: t = u ("Une liaison ajoutée"); break;
        case Fait::noteAjoutee: t = u ("Une note ajoutée"); break;
        case Fait::noteRetiree: t = u ("Une note retirée"); break;
        case Fait::hauteur: t = u ("Une hauteur changée"); break;
        case Fait::octave: t = u ("Une note à l'octave"); break;
        case Fait::decalee: t = u ("Une note décalée"); break;
        case Fait::glisse: t = u ("Un glissé"); break;
        case Fait::developpe: t = u ("Développé, +") + n + (c.nombre > 1 ? " notes" : " note"); break;
        case Fait::contraste: t = u ("Même rythme, autres notes"); break;
        case Fait::depouille: t = c.nombre > 0 ? u ("Dépouillé, −") + n + (c.nombre > 1 ? " notes" : " note") : u ("Déjà au plus simple"); break;
        case Fait::seulNoyau: t = u ("Le noyau seul"); break;
        case Fait::ornements: t = c.nombre > 0 ? u ("Même noyau, ") + n + (c.nombre > 1 ? " nouveaux ornements" : " nouvel ornement") : u ("Noyau sans ornement"); break;
        case Fait::noyauNeuf: t = u ("Nouveau noyau, mêmes ornements"); break;
        case Fait::retour: t = u ("Retour au départ"); break;
        case Fait::main: t = u ("Écrit à la main"); break;
        case Fait::memoire: t = u ("Mémoire ") + n; break;
        case Fait::seconde: t = u ("Séquence 2 écrite contre la 1"); break;
        case Fait::longueur: t = u ("La boucle passe à ") + n + " pas"; break;
        case Fait::noyauBouge: t = u ("Une note du noyau bouge"); break;
        case Fait::accent: t = u ("Un appui déplacé"); break;
        case Fait::premiere: t = u ("Séquence 1 réécrite"); break;
        case Fait::courbes: t = u ("La courbe ") + n + " change"; break;
    }
    if (c.autres > 0)
        return t + u (", et ") + juce::String (c.autres) + (c.autres > 1 ? " autres changements" : " autre changement");
    return c.sequence > 0 && c.fait != Fait::seconde && c.fait != Fait::premiere ? t + u (" (séq. ") + juce::String (c.sequence) + ")" : t;
}

/** La raison d'une liaison, ou du silence. nom : hauteur MIDI du motif vers nom de note entendu. */
template <typename F>
juce::String dit (const Dit& d, F&& nom)
{
    switch (d.tu)
    {
        case Raison::tropProches: return u ("rien, les accords sont trop proches");
        case Raison::voixProches: return u ("rien, les voix s'enchaînent déjà d'elles-mêmes");
        case Raison::silence: return u ("rien, le silence tient la place");
        case Raison::tropFaible: return u ("rien, la raison est trop faible, on laisse respirer");
        case Raison::dejaUne: return u ("rien, une liaison ailleurs suffit déjà");
        case Raison::pasDemandee: return u ("aucune liaison demandée");
        default: break;
    }
    const juce::String a = nom (d.h0), b = nom (d.h1);
    switch (d.quoi)
    {
        case Raison::passage: return u ("passage : le haut saute de ") + a + u (" à ") + b + (d.nb > 1 ? u (", des notes comblent l'écart") : u (", une note comble l'écart"));
        case Raison::approche: return u ("approche : un demi-ton sous ") + b + u (", pour tomber dans l'accord accentué");
        case Raison::anticipation: return u ("anticipation : ") + b + u (" arrive avant son accord");
        case Raison::broderie: return u ("broderie : le haut ne bouge pas, une note voisine le réveille");
        case Raison::reponseGrave: return u ("réponse grave : le trou est long, le bas répond seul");
        default: break;
    }
    return {};
}

} // namespace riff::textes
