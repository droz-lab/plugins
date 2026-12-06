#include "compost/critique.h"

#include "compost/lignes.h"

#include <algorithm>
#include <tuple>

namespace compost
{
namespace
{
int rangRole (const std::string& role)
{
    return role == "accords" ? 0 : role == "basse" ? 1 : role == "melodie" ? 2 : 3; // etape AO : contrechant en dernier
}

void ajouter (std::vector<Remarque>& r, const char* role, const Verdict& v)
{
    if (v.gravite == Gravite::licence || v.regle.empty())
        return;
    r.push_back ({ role, v.regle, v.gravite, v.accord, -1.0, v.voix, v.texte });
}
} // namespace

std::vector<Remarque> critiquerPiece (const Base& base, const Composition& c)
{
    std::vector<Remarque> r;
    if (! c)
        return r;
    for (const auto& v : c.realisation.verdicts)
        ajouter (r, "accords", v);
    for (const auto& v : c.basse.verdicts)
        ajouter (r, "basse", v);
    if (! c.melodie.notes.empty())
    {
        // Les verdicts de la melodie contre la basse sont dans la ligne (composerMelodie les y range) ; refaits ici s'ils
        // manquent (une ligne venue d'ailleurs).
        const auto verdicts = c.melodie.verdicts.empty() ? critiquerMelodie (base, c, c.melodie) : c.melodie.verdicts;
        for (const auto& v : verdicts)
            ajouter (r, "melodie", v);
        const auto avis = c.avis.empty() ? critiquerMelodieAccords (base, c) : c.avis;
        for (const auto& a : avis)
            if (a.gravite != Gravite::licence)
                r.push_back ({ "melodie", a.regle, a.gravite, a.case_, a.date, a.voix, a.texte });
    }
    for (const auto& v : c.contrechant.verdicts) // etape AO (regle contrechant-critique)
        ajouter (r, "contrechant", v);
    std::stable_sort (r.begin(), r.end(), [] (const Remarque& a, const Remarque& b)
    {
        return std::make_tuple (rangRole (a.role), a.case_, a.date) < std::make_tuple (rangRole (b.role), b.case_, b.date);
    });
    return r;
}

Bilan bilanDe (const std::vector<Remarque>& r)
{
    Bilan b;
    for (const auto& x : r)
        (x.gravite == Gravite::erreur ? b.erreurs : b.avertissements)++;
    return b;
}

Notice noticeDe (const Base& base, const std::string& regle)
{
    Notice n;
    n.titre = regle;
    const auto* x = base.trouver (regle);
    if (x == nullptr)
        return n;
    n.lettre = lettre (x->niveau);
    n.niveau = x->niveau == Niveau::prouve ? "prouve" : x->niveau == Niveau::convention ? "convention" : "imaginaire perso";
    n.titre = x->titre;
    n.source = x->source.ref;
    if (! x->source.url.empty())
        n.source += " (" + x->source.url + ")";
    if (x->niveau == Niveau::imaginaire && ! x->signe.empty())
        n.source += ", choix de " + x->signe;
    return n;
}

std::vector<Reparation> reparer (const Base& base, const Composition& c, int& conseillee, int graines)
{
    std::vector<Reparation> p;
    conseillee = -1;
    if (! c)
        return p;
    const Bilan avant = bilanDe (critiquerPiece (base, c));
    const auto garder = [&] (Reparation x)
    {
        // Une reparation retire au moins une remarque et n'ajoute aucune erreur.
        if (x.apres.total() < avant.total() && x.apres.erreurs <= avant.erreurs)
            p.push_back (std::move (x));
    };
    const auto refaire = [&] (const Recette& r, Bilan& b) -> bool
    {
        const auto d = composer (base, r);
        if (! d)
            return false;
        b = bilanDe (critiquerPiece (base, d));
        return true;
    };

    if (avant.total() > 0)
    {
        // 1. Les accords une octave plus bas, la melodie et la basse inchangees (regle critique-propositions) : un geste
        //    dans le DAW, pas un champ de la recette. Seulement s'il y a une melodie (les avis la concernent).
        if (c.recette.roles.melodie && ! c.melodie.notes.empty())
        {
            Composition d = c;
            const int premiere = premiereVoixAccords (c);
            const int plancher = c.recette.roles.basse ? 48 : 36;
            bool possible = true;
            for (auto& h : d.realisation.hauteurs)
                for (size_t v = static_cast<size_t> (premiere); v < h.size(); ++v)
                {
                    h[v] -= 12;
                    possible = possible && h[v] >= plancher;
                }
            // Aucune voix d'accord ne passe sous la basse (la voix grave posee, ou la ligne de basse dans la case) : seuls les
            // avis melodie contre accords sont refaits, les verdicts de la conduite et de la basse restent valables.
            const double npc = c.recette.temps > 0 && c.recette.accordsParMesure > 0
                                   ? static_cast<double> (c.recette.temps) / c.recette.accordsParMesure : 4.0;
            for (size_t k = 0; possible && k < d.realisation.hauteurs.size(); ++k)
            {
                const auto& h = d.realisation.hauteurs[k];
                int basse = premiere > 0 && ! h.empty() ? h[0] : -1;
                for (const auto& n : c.basse.notes)
                    if (n.debut < static_cast<double> (k + 1) * npc - 1e-9 && n.fin > static_cast<double> (k) * npc + 1e-9)
                        basse = std::max (basse, n.hauteur);
                for (size_t v = static_cast<size_t> (premiere); v < h.size(); ++v)
                    possible = possible && h[v] > basse;
            }
            if (possible)
            {
                d.avis = critiquerMelodieAccords (base, d);
                Reparation x { "accords-octave-bas", "baisser les accords d'une octave (melodie et basse inchangees, aucune voix "
                                                     "sous la basse) : un geste dans le DAW",
                               avant, bilanDe (critiquerPiece (base, d)), {} };
                garder (std::move (x));
            }
        }
        // 2. Voix elastiques : les accords passent sous la melodie (la piece est refaite).
        if (c.recette.roles.melodie && ! c.recette.voixElastiques)
        {
            Recette r = c.lue;
            r.voixElastiques = true;
            r.voix = 0;
            r.tessitures.clear();
            if (Bilan b; refaire (r, b))
                garder ({ "voix-elastiques", "voix elastiques : les accords sous la melodie, leur nombre de voix suit les roles "
                                             "(la piece est refaite, la melodie peut changer)",
                          avant, b, { { "voix.elastiques", "true" }, { "voix.nombre", "\"auto\"" }, { "voix.tessitures", "null" } } });
        }
        // 3. Une autre graine : la meilleure des "graines" suivantes (la progression des cases libres et la melodie
        //    changent ; les cases ecrites restent).
        if (graines > 0)
        {
            std::uint64_t meilleure = 0;
            Bilan bm;
            bool trouvee = false;
            for (int k = 1; k <= graines; ++k)
            {
                Recette r = c.lue;
                r.graine = c.lue.graine + static_cast<std::uint64_t> (k);
                if (r.graine > (std::uint64_t { 1 } << 53) - 1)
                    r.graine = static_cast<std::uint64_t> (k);
                Bilan b;
                if (! refaire (r, b))
                    continue;
                if (! trouvee || b < bm)
                {
                    bm = b;
                    meilleure = r.graine;
                    trouvee = true;
                }
            }
            if (trouvee)
                garder ({ "autre-graine", "graine " + std::to_string (meilleure) + " (la meilleure de " + std::to_string (graines)
                                              + " essayees) : un autre tirage des cases libres et de la melodie, les cases ecrites restent",
                          avant, bm, { { "graine", std::to_string (meilleure) } } });
        }
        // 4. Conduite en bloc : les paralleles deviennent voulues (fusion des voix : pads, power chords). Un choix
        //    d'ecriture, pas une correction : propose seulement s'il reste des erreurs de conduite.
        if (c.recette.ecriture.texture == Texture::independantes && avant.erreurs > 0)
        {
            Recette r = c.lue;
            r.ecriture.texture = Texture::fusion;
            if (Bilan b; refaire (r, b))
                garder ({ "texture-en-bloc", "conduite en bloc : les voix se soudent, les paralleles deviennent des licences (un "
                                             "choix de son, pas une correction : pads, power chords ; jamais conseillee)",
                          avant, b, { { "voix.texture", "\"fusion\"" } } });
        }
    }
    p.push_back ({ "laisser", avant.total() == 0 ? "rien a reparer" : "laisser tel quel : un choix d'ecriture peut vouloir ces remarques",
                   avant, avant, {} });
    // La conseillee : le moins de remarques (erreurs d'abord), a egalite la plus douce (la premiere). La conduite en bloc
    // n'est jamais conseillee : elle ne corrige rien, elle change la regle (les paralleles deviennent des licences).
    conseillee = static_cast<int> (p.size()) - 1;
    for (int i = 0; i + 1 < static_cast<int> (p.size()); ++i)
        if (p[static_cast<size_t> (i)].id != "texture-en-bloc" && p[static_cast<size_t> (i)].apres < p[static_cast<size_t> (conseillee)].apres)
            conseillee = i;
    return p;
}
} // namespace compost
