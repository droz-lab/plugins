// Etape BD (CHAINE-7.md) : la recette JSON du chef, ecrite et relue. Ecrire : recetteDe (la recette que le chef
// compose), avec le tempo et la mesure donnes (l'application autonome y met ceux de son transport). Relire : la recette
// est lue par le moteur (lireRecette : un champ faux est refuse avec son nom), puis posee sur les reglages du chef ; ce
// que le plugin ne porte pas (autres sections, modulation, notes imposees, roles de la recette...) est nomme, rien
// n'est perdu en silence. Fil de message seulement, rien dans processBlock.

#include "ProcesseurCommun.h"
#include "Savoir.h"

#include <cmath>
#include <cstring>

namespace
{
juce::String utf8 (const std::string& t) { return juce::String::fromUTF8 (t.c_str()); }
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }

// Les deux lignes de recetteDe que l'application remplace par son transport (le plugin compose sur la grille de
// l'hote : sa recette garde 120 et 4/4).
constexpr const char* ligneTempo = "  \"tempo\": 120,\n";
constexpr const char* ligneMesure = "  \"mesure\": \"4/4\",\n";
} // namespace

juce::String PluginProcessor::recetteTexte (double tempo, int num, int den, juce::String& erreur) const
{
    compost_plugin::Reglages r;
    if (! reglagesDuChef (r))
    {
        erreur = utf8 ("la recette s'écrit depuis le chef");
        return {};
    }
    std::string e;
    auto texte = compost_plugin::recetteDe (compost_plugin::baseEmbarquee(), r, e);
    if (texte.empty())
    {
        erreur = utf8 (e);
        return {};
    }
    if (compost::tempsDeGrille (num, den) <= 0)
    {
        num = 4;
        den = 4;
    }
    const int bpm = juce::jlimit (20, 400, juce::roundToInt (tempo > 0.0 ? tempo : 120.0));
    if (const auto t = texte.find (ligneTempo); t != std::string::npos)
        texte.replace (t, std::strlen (ligneTempo), "  \"tempo\": " + std::to_string (bpm) + ",\n");
    if (const auto m = texte.find (ligneMesure); m != std::string::npos)
        texte.replace (m, std::strlen (ligneMesure), "  \"mesure\": \"" + std::to_string (num) + "/" + std::to_string (den) + "\",\n");
    // Ce qu'on ecrit doit se relire (Compost, ligne de commande) : 2 accords par mesure en 3/4, ternaire en 6/8... refuses.
    if (const auto relue = compost::lireRecette (compost_plugin::baseEmbarquee(), texte); ! relue)
    {
        erreur = utf8 ("cette recette en ") + juce::String (num) + "/" + juce::String (den) + utf8 (" ne se relirait pas : ") + utf8 (relue.erreur);
        return {};
    }
    erreur.clear();
    return utf8 (texte);
}

bool PluginProcessor::ouvrirRecette (const juce::String& json, juce::String& erreur, RecetteOuverte& infos)
{
    using namespace compost_plugin;
    infos = {};
    Reglages courants;
    if (! reglagesDuChef (courants))
    {
        erreur = utf8 ("une recette s'ouvre sur le chef");
        return false;
    }
    const auto& base = baseEmbarquee();
    const auto lu = compost::lireRecette (base, json.toStdString());
    if (! lu)
    {
        erreur = utf8 ("recette illisible : ") + utf8 (lu.erreur);
        return false;
    }
    const auto& rec = *lu.valeur;

    // Ce que le plugin doit pouvoir porter, sinon rien ne change : un mode de sa liste, une tonique de douze sons.
    int gamme = -1;
    for (int k = 0; k < nbModes; ++k)
        if (rec.mode == modesDuPlugin[k])
            gamme = k;
    const auto* mode = base.mode (rec.mode);
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    const auto tonique = systeme != nullptr ? systeme->lireNote (rec.tonique) : std::nullopt;
    if (gamme < 0 || systeme == nullptr || ! tonique)
    {
        erreur = utf8 ("le mode « ") + utf8 (rec.mode) + utf8 (" » n'est pas dans la liste du plugin : rien n'est changé");
        return false;
    }
    const int classe = ((systeme->classeNote (*tonique) % 12) + 12) % 12;

    // Le cycle de la premiere section : ses accords (lus dans le nouveau mode) ou "auto" et sa longueur.
    Reglages cible = courants;
    cible.tonique = classe;
    cible.gamme = gamme;
    cible.tonalite = tonaliteReglee; // la partie prend le ton de la recette (posee plus bas, et nommee)
    CasesSaisies cases {};
    int accords = courants.accords;
    bool cyclePose = false;
    const auto* section = rec.sections.empty() ? nullptr : &rec.sections.front();
    if (section != nullptr)
    {
        if (! section->progression.empty())
        {
            const int n = static_cast<int> (section->progression.size());
            if (n >= 2 && n <= accordsMax)
            {
                for (int i = 0; i < n; ++i)
                {
                    const auto& ch = section->progression[static_cast<size_t> (i)];
                    if (ch == "?")
                        continue;
                    std::string e;
                    if (ch.size() >= static_cast<size_t> (chiffrageMax))
                        e = "chiffrage trop long";
                    if (! e.empty() || ! chiffrageLisible (base, cible, ch, e))
                    {
                        erreur = utf8 ("accord ") + juce::String (i + 1) + utf8 (" (« ") + utf8 (ch) + utf8 (" ») : ") + utf8 (e);
                        return false;
                    }
                    saisir (cases[static_cast<size_t> (i)], ch);
                }
                accords = n;
                cyclePose = true;
            }
            else
            {
                erreur = utf8 ("la progression a ") + juce::String (n) + utf8 (" accords, le cycle en a de 2 à 8 : rien n'est changé");
                return false;
            }
        }
        else
        {
            const int n = section->accords > 0 ? section->accords : section->mesures * rec.accordsParMesure;
            if (n >= 2 && n <= accordsMax)
            {
                accords = n;
                cyclePose = true;
            }
            else
            {
                erreur = utf8 ("cycle libre de ") + juce::String (n) + utf8 (" accords, le cycle en a de 2 à 8 : rien n'est changé");
                return false;
            }
        }
    }

    // Les reglages, chacun comme un geste (l'hote et l'annulation les voient).
    const auto poser = [this] (const char* id, float valeur)
    {
        if (auto* p = apvts.getParameter (id))
        {
            const float v = p->convertTo0to1 (valeur);
            if (std::abs (p->getValue() - v) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (v);
                p->endChangeGesture();
            }
        }
    };
    enApplication = true; // le chef ne retient aucun choix sur un etat a moitie pose
    if (courants.tonalite != tonaliteReglee && ! partiePrincipale())
    {
        poser ("tonalite_partie", static_cast<float> (tonaliteReglee));
        infos.nonRepris.add (utf8 ("la tonalité de la partie (elle revient à Réglée : la recette donne son ton)"));
    }
    poser ("tonique", static_cast<float> (classe));
    poser ("gamme", static_cast<float> (gamme));
    poser ("sons", rec.sons == 4 ? 1.0f : 0.0f);
    if (rec.sons != 3 && rec.sons != 4)
        infos.nonRepris.add (utf8 ("accords de ") + juce::String (rec.sons) + utf8 (" sons (triades gardées)"));

    // Styles : les poids (l'etiquette seule : 100 %). Un style hors de la liste du plugin est nomme.
    {
        std::array<float, nbStylesPeses> poids {};
        bool un = false;
        const auto peser = [&] (const std::string& id, double w)
        {
            for (int k = 0; k < nbStylesPeses; ++k)
                if (id == stylesPeses[k])
                {
                    poids[static_cast<size_t> (k)] = static_cast<float> (juce::jlimit (0.0, 1.0, w));
                    un = un || w > 0.0;
                    return;
                }
            infos.nonRepris.add (utf8 ("le style « ") + utf8 (id) + utf8 (" »"));
        };
        if (! rec.styles.empty())
            for (const auto& [id, w] : rec.styles)
                peser (id, w);
        else
            peser (rec.style, 1.0);
        if (un)
            for (int k = 0; k < nbStylesPeses; ++k)
                poser (idsEmplacement[11 + k], poids[static_cast<size_t> (k)]);
    }

    if (rec.graine <= 9999)
        poser ("graine", static_cast<float> (rec.graine));
    else
        infos.nonRepris.add (utf8 ("la graine ") + juce::String (static_cast<juce::int64> (rec.graine)) + utf8 (" (0 à 9999)"));

    // Duree des accords : deux par mesure, ou un (la duree d'avant si elle n'etait pas d'une demi-mesure).
    {
        const int duree = choix (pDuree, 3);
        if (rec.accordsParMesure == 2)
            poser ("duree_accord", static_cast<float> (dureeDemiMesure));
        else if (duree == dureeDemiMesure)
            poser ("duree_accord", static_cast<float> (dureeUneMesure));
    }
    // Rythme harmonique (etape AD) : comme le style, un accord par case, ou accelere.
    if (rec.acceleration > 0.0)
        poser ("rythme_harmonique", 2.0f);
    else if (std::abs (rec.repetition) < 1.0e-12)
        poser ("rythme_harmonique", 1.0f);
    else
    {
        poser ("rythme_harmonique", 0.0f);
        if (rec.repetition > 0.0)
            infos.nonRepris.add (utf8 ("la répétition ") + juce::String (rec.repetition, 2) + utf8 (" (comme le style)"));
    }
    if (std::abs (rec.cadence - 1.0) > 1.0e-9 && std::abs (rec.repetition) > 1.0e-12)
        infos.nonRepris.add (utf8 ("la cadence ") + juce::String (rec.cadence, 2));
    if (rec.phrase > 0)
        infos.nonRepris.add (utf8 ("la phrase de ") + juce::String (rec.phrase) + utf8 (" cases"));

    {
        int motif = rec.motif.empty() ? 0 : -1;
        for (int k = 0; k < nbMotifs && motif < 0; ++k)
            if (rec.motif == motifsDuPlugin[k])
                motif = k;
        if (motif >= 0)
            poser ("motif", static_cast<float> (motif));
        else
            infos.nonRepris.add (utf8 ("le motif « ") + utf8 (rec.motif) + utf8 (" »"));
    }
    if (rec.ornements.quantite > 0.0)
        poser ("accords_ornement", static_cast<float> (juce::jlimit (0, nbTypesOrnement - 1, static_cast<int> (rec.ornements.type))));
    poser ("accords_ornements", static_cast<float> (juce::jlimit (0.0, 1.0, rec.ornements.quantite)));
    poser ("ternaire", rec.ternaire ? 1.0f : 0.0f);
    {
        // Etape BH : l'accordage de la recette ("export.accordage") ; inconnu du plugin : Tempere, et il le dit.
        int a = 0;
        for (int k = 1; k < nbAccordages; ++k)
            if (rec.accordage == accordagesDuPlugin[k])
                a = k;
        if (a == 0 && ! rec.accordage.empty())
            infos.nonRepris.add (utf8 ("l'accordage « ") + utf8 (rec.accordage) + utf8 (" »"));
        poser ("accordage", static_cast<float> (a));
    }
    poser ("groove", static_cast<float> (juce::jlimit (0, nbGrooves - 1, static_cast<int> (rec.groove))));
    if (rec.roles.batterie) // les accents de la batterie n'existent qu'avec elle ; sinon le reglage du plugin reste
        poser ("accords_accents", rec.accentsAccords ? 1.0f : 0.0f);
    poser ("texture", rec.ecriture.texture == compost::Texture::fusion ? 1.0f : 0.0f);

    // Tension (etape AE) : l'energie de la section (Auto : celle du profil) ; sans tension : Sans.
    if (! rec.tension)
        poser ("energie_partie", static_cast<float> (energieSans));
    else
    {
        int rang = energieAuto;
        if (section != nullptr && section->energie >= 0.0)
        {
            double ecart = 2.0;
            for (int k = 2; k < nbEnergies; ++k)
                if (const double d = std::abs (energieDuReglage (k) - section->energie); d < ecart)
                {
                    ecart = d;
                    rang = k;
                }
        }
        poser ("energie_partie", static_cast<float> (rang));
        const auto& connues = compost::partiesConnues();
        const auto ici = connues[static_cast<size_t> (juce::jlimit (0, static_cast<int> (connues.size()) - 1, courants.partie))].first;
        if (section != nullptr && section->partie != ici)
            infos.nonRepris.add (utf8 ("la partie « ") + utf8 (section->partie) + utf8 (" » (la forme du plugin la choisit)"));
    }
    if (section != nullptr)
        poser ("surprise", static_cast<float> (juce::jlimit (0.0, 1.0, section->surprise)));

    if (cyclePose)
    {
        // Les notes imposees de la recette (etape Z) : sur les cases dont l'accord est ecrit ; une note repetee aux
        // passages suivants du cycle est la meme. Une conduite doit exister, sinon elles sont nommees et laissees.
        poser ("accords", static_cast<float> (accords)); // avant les cases : le chef ne voit jamais un cycle a moitie
        compost_plugin::ParCase par {};
        int gardees = 0, laissees = 0;
        {
            // Les reglages tels qu'ils viennent d'etre poses (sons, styles, ton de la partie...), avec le nouveau cycle.
            Reglages avec = reglagesParametres();
            avec.accords = accords;
            avec.cases = cases;
            avec.choix = {};
            avec.parCase = {};
            const int casesSection = section->mesures * rec.accordsParMesure; // les notes des sections suivantes : laissees
            for (const auto& n : rec.imposees)
            {
                const int i = n.accord % std::max (1, accords);
                const bool connue = n.accord < casesSection && n.voix >= 1 && n.voix < voixTable && n.hauteur > 0 && n.hauteur < 128 && avec.imposee (i);
                const auto cle = connue ? cleDeNote (avec, i) : std::string();
                if (cle.empty() || cle.size() >= static_cast<size_t> (chiffrageMax))
                {
                    ++laissees;
                    continue;
                }
                auto& h = par.note[static_cast<size_t> (i)][static_cast<size_t> (n.voix)];
                if (n.accord >= accords && h == n.hauteur)
                    continue; // la meme note au passage suivant du cycle
                if (h != 0 && h != n.hauteur)
                {
                    ++laissees;
                    continue;
                }
                h = static_cast<std::uint8_t> (n.hauteur);
                saisir (par.noteSur[static_cast<size_t> (i)], cle);
                ++gardees;
            }
            avec.parCase = par;
            std::string e;
            if (gardees > 0 && ! conduitePossible (base, avec, e))
            {
                laissees += gardees;
                par = {};
            }
        }
        if (laissees > 0)
            infos.nonRepris.add (juce::String (laissees) + utf8 (" note(s) imposée(s) (case libre ou sans conduite possible)"));
        {
            const juce::SpinLock::ScopedLockType v (verrouCases);
            saisies = cases;
            parCases = par; // durees comme la progression, motif du role, notes de la recette
            choisie = {};
        }
    }
    else if (! rec.imposees.empty())
        infos.nonRepris.add (utf8 ("les notes imposées (") + juce::String (static_cast<int> (rec.imposees.size())) + ")");

    // Ce que le plugin ne porte pas : nomme.
    if (rec.sections.size() > 1)
        infos.nonRepris.add ((rec.sections.size() == 2 ? utf8 ("la section 2")
                                                        : utf8 ("les sections 2 à ") + juce::String (static_cast<int> (rec.sections.size())))
                             + utf8 (" (le chef joue un cycle : la forme se règle sur la ligne Parties)"));
    if (section != nullptr && section->module)
        infos.nonRepris.add (utf8 ("la modulation de la section (réglage Tonalité de la partie)"));
    if (section != nullptr && ! section->emprunts.empty())
        infos.nonRepris.add (utf8 ("les emprunts"));
    if (! rec.roles.aucun())
        infos.nonRepris.add (utf8 ("les réglages des rôles de la recette (ceux du plugin restent)"));
    if (rec.voix != 0 && rec.voix != voixTable)
        infos.nonRepris.add (utf8 ("les ") + juce::String (rec.voix) + utf8 (" voix (le plugin en écrit 4)"));
    if (rec.voixElastiques)
        infos.nonRepris.add (utf8 ("les voix élastiques"));

    enApplication = false;
    infos.tempo = rec.tempo;
    infos.num = compost::numerateurMesure (rec);
    infos.den = compost::denominateurMesure (rec);
    erreur.clear();
    return true;
}
