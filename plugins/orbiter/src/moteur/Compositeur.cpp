#include "Compositeur.h"

#include "compost/lignes.h"
#include "compost/motifs.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>

namespace gen
{
namespace
{
using compost::JeuBasse;

const std::vector<JeuBasse>& jeuxBasse()
{
    static const std::vector<JeuBasse> j { JeuBasse::tenue, JeuBasse::pulsee, JeuBasse::fondamentaleQuinte, JeuBasse::octaves,
                                           JeuBasse::croches, JeuBasse::contretemps, JeuBasse::roulante, JeuBasse::psytrance,
                                           JeuBasse::pointee, JeuBasse::dub, JeuBasse::drumAndBass, JeuBasse::hipHop,
                                           JeuBasse::poussee, JeuBasse::reggae, JeuBasse::funk, JeuBasse::slap,
                                           JeuBasse::galop, JeuBasse::tumbao, JeuBasse::bossa, JeuBasse::afrobeat,
                                           JeuBasse::marchante, JeuBasse::fondamentaleQuinteOctave, JeuBasse::arpege135,
                                           JeuBasse::shuffle, JeuBasse::pedale };
    return j;
}

const std::vector<JeuBasse>& jeuxSub()
{
    static const std::vector<JeuBasse> j { JeuBasse::tenue, JeuBasse::pulsee, JeuBasse::dub, JeuBasse::contretemps, JeuBasse::pedale };
    return j;
}

const std::vector<const char*>& motifsAccords()
{
    static const std::vector<const char*> m { "motif-plaque", "motif-blanches", "motif-noires", "motif-croches", "motif-house",
                                              "motif-skank-reggae", "motif-bubble", "motif-funk", "motif-tresillo",
                                              "motif-clave-son-3-2", "motif-folk", "motif-arpege-montant", "motif-ghost" };
    return m;
}

const char* profilDe (const Demande& d)
{
    switch (d.style)
    {
        case Style::folktronica: return "style-folk";
        case Style::dubTechno: return "style-reggae";
        case Style::suit:
        {
            static const char* const ids[12] = { "rock-pop-folk", "style-jazz", "style-blues", "style-latin", "style-folk", "style-soul-funk",
                                                 "style-classique", "style-electro", "style-hip-hop", "style-reggae", "style-metal", "style-punk" };
            if (d.styleCosmogony >= 0 && d.styleCosmogony < 12)
                return ids[d.styleCosmogony];
            return "style-electro";
        }
        case Style::ambient: case Style::tech: case Style::dubstep: case Style::idm: return "style-electro";
    }
    return "style-electro";
}

/** La grille de Boson en cases de Compost : une ou deux cases par mesure (Compost ne coupe pas plus fin) ; la vraie
    grille sert ensuite a la re-realisation, donc rien n'est perdu a l'ecoute. */
std::vector<std::string> progression (const Harmonie& h, int& accordsParMesure, int& mesures)
{
    mesures = std::max (1, (int) std::ceil (h.cycle / 4.0 - 1.0e-9));
    accordsParMesure = 1;
    for (int i = 0; i < h.nbCases; ++i)
        if (std::fmod (h.cases[(size_t) i].debut, 4.0) > 1.0e-6)
            accordsParMesure = 2;
    const double pas = 4.0 / accordsParMesure;
    std::vector<std::string> p;
    for (int k = 0; k < mesures * accordsParMesure; ++k)
    {
        const int c = h.caseA (k * pas + 1.0e-6);
        p.push_back (chiffrage (h, h.cases[(size_t) std::max (0, c)].accord));
    }
    return p;
}

void filtrerDeuxVoix (std::vector<Note>& notes)
{
    // Garde, a chaque attaque, la note la plus grave et la plus aigue (fondamentale et quinte d'un drone)
    std::vector<Note> garde;
    size_t i = 0;
    while (i < notes.size())
    {
        size_t j = i;
        while (j < notes.size() && std::abs (notes[j].debut - notes[i].debut) < 1.0e-6)
            ++j;
        auto bas = notes[i], haut = notes[i];
        for (size_t k = i; k < j; ++k)
        {
            if (notes[k].hauteur < bas.hauteur) bas = notes[k];
            if (notes[k].hauteur > haut.hauteur) haut = notes[k];
        }
        garde.push_back (bas);
        if (haut.hauteur != bas.hauteur)
            garde.push_back (haut);
        i = j;
    }
    notes = garde;
}
} // namespace

const std::vector<const char*>& jeux (Role r)
{
    static const std::vector<const char*> sub { "Tenue", "Puls\xC3\xA9" "e", "Dub", "Contretemps", "P\xC3\xA9" "dale" };
    static const std::vector<const char*> basse { "Tenue", "Puls\xC3\xA9" "e", "Fondamentale-quinte", "Octaves", "Croches", "Contretemps",
                                                  "Roulante", "Psytrance", "Point\xC3\xA9" "e", "Dub", "Drum and bass", "Hip-hop 808",
                                                  "Pouss\xC3\xA9" "e", "Reggae", "Funk", "Slap", "Galop", "Tumbao", "Bossa", "Afrobeat",
                                                  "Marchante", "1-5-8-5", "1-3-5-3", "Shuffle", "P\xC3\xA9" "dale" };
    static const std::vector<const char*> drone { "3 voix", "Fondamentale et quinte", "Large, 4 voix" };
    static const std::vector<const char*> pad { "Ouverte", "Large", "Par accord", "Par mesure", "Serr\xC3\xA9" "e" };
    static const std::vector<const char*> accords { "Plaqu\xC3\xA9", "Blanches", "Noires", "Croches", "House", "Skank", "Bubble",
                                                    "Funk", "Tresillo", "Clave", "Folk", "Arp\xC3\xA8" "ge", "Ghost" };
    static const std::vector<const char*> arpege { "Montant", "Descendant", "Montant-descendant", "Aller-retour r\xC3\xA9" "p\xC3\xA9" "t\xC3\xA9",
                                                   "Convergent", "Divergent", "Pivot grave", "Pivot aigu", "Alberti", "M\xC3\xA9" "lang\xC3\xA9" };
    static const std::vector<const char*> lead { "Rondes", "Blanches", "Noires", "Croches", "P\xC3\xA9" "riode", "Sentence" };
    static const std::vector<const char*> contre { "Notes longues", "Compl\xC3\xA9" "mentaire", "R\xC3\xA9" "ponse" };
    switch (r)
    {
        case Role::sub: return sub;
        case Role::basse: return basse;
        case Role::drone: return drone;
        case Role::pad: return pad;
        case Role::accords: return accords;
        case Role::arpege: return arpege;
        case Role::lead: return lead;
        case Role::contrechant: return contre;
    }
    return basse;
}

int jeuDefaut (Role r)
{
    switch (r)
    {
        case Role::sub: return 0;
        case Role::basse: return 4;     // croches
        case Role::drone: return 0;
        case Role::pad: return 0;
        case Role::accords: return 0;
        case Role::arpege: return 0;
        case Role::lead: return 3;
        case Role::contrechant: return 1;
    }
    return 0;
}

std::vector<NoteFonction> enFonctions (const Harmonie& h, const std::vector<Note>& notes)
{
    std::vector<NoteFonction> f;
    f.reserve (notes.size());
    for (const auto& n : notes)
    {
        const int c = h.caseA (n.debut + 1.0e-6);
        const int racine = h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
        NoteFonction x;
        x.debut = n.debut;
        x.fin = n.fin;
        x.force = n.force;
        x.hauteurOrigine = n.hauteur;
        int pas = 0, reste = 0;
        h.distance (racine, n.hauteur, pas, reste);
        x.pas = (int16_t) pas;
        x.reste = (int8_t) reste;
        // structure : sur un temps, ou l'attaque d'un accord ; ornement sinon
        const double dansTemps = std::fmod (n.debut, 1.0);
        x.poids = (uint8_t) (dansTemps < 1.0e-6 ? (std::fmod (n.debut, 2.0) < 1.0e-6 ? 0 : 1) : (std::fmod (n.debut, 0.5) < 1.0e-6 ? 2 : 3));
        f.push_back (x);
    }
    return f;
}

Idee composer (const compost::Base& base, const Demande& d)
{
    Idee idee;
    const auto& h = d.harmonie;
    compost::Recette r;
    r.tonique = nomTonique (h.tonique + h.transposition);
    r.mode = droz::boson::gamme (h.rangGamme).id;
    r.style = profilDe (d);
    r.graine = d.graine;
    r.temps = 4;
    r.sons = 3;
    r.departTonique = false;
    r.boucle = true;
    int aps = 1, mesures = 4;
    compost::SectionRecette s;
    s.nom = "A";
    s.progression = progression (h, aps, mesures);
    s.mesures = mesures;
    s.accords = (int) s.progression.size();
    s.surprise = 0.0;
    r.accordsParMesure = aps;
    r.sections.push_back (s);

    const int jeu = std::max (0, d.jeu);
    auto& roles = r.roles;
    switch (d.role)
    {
        case Role::sub:
            roles.basse = true;
            roles.reglagesBasse.jeu = jeuxSub()[(size_t) std::min (jeu, (int) jeuxSub().size() - 1)];
            roles.reglagesBasse.jeuDonne = true;
            roles.reglagesBasse.registre = { 28, 43 };
            break;
        case Role::basse:
            roles.basse = true;
            roles.reglagesBasse.jeu = jeuxBasse()[(size_t) std::min (jeu, (int) jeuxBasse().size() - 1)];
            roles.reglagesBasse.jeuDonne = true;
            roles.reglagesBasse.registre = { 33, 57 };
            if (roles.reglagesBasse.jeu == JeuBasse::marchante)
            {
                roles.reglagesBasse.approche = compost::Approche::diatonique;
                roles.reglagesBasse.approcheDonnee = true;
            }
            break;
        case Role::drone:
        case Role::pad:
        {
            roles.nappe = true;
            auto& n = roles.reglagesNappe;
            if (d.role == Role::drone)
            {
                n.voix = jeu == 2 ? 4 : 3;
                n.ouverture = compost::OuvertureNappe::large;
                n.motif = compost::MotifNappe::tenue;
            }
            else
            {
                static const compost::OuvertureNappe ouv[5] = { compost::OuvertureNappe::ouverte, compost::OuvertureNappe::large, compost::OuvertureNappe::ouverte,
                                                                compost::OuvertureNappe::ouverte, compost::OuvertureNappe::serree };
                static const compost::MotifNappe mot[5] = { compost::MotifNappe::tenue, compost::MotifNappe::tenue, compost::MotifNappe::accord,
                                                            compost::MotifNappe::mesure, compost::MotifNappe::tenue };
                const int k = std::min (jeu, 4);
                n.voix = 4;
                n.ouverture = ouv[k];
                n.motif = mot[k];
            }
            break;
        }
        case Role::accords:
            r.motif = motifsAccords()[(size_t) std::min (jeu, (int) motifsAccords().size() - 1)];
            break;
        case Role::arpege:
            roles.arpege = true;
            roles.reglagesArpege.ordre = (compost::OrdreArpege) std::min (jeu, 9);
            roles.reglagesArpege.pas = 0.25;
            roles.reglagesArpege.vitesse = "1/16";
            roles.reglagesArpege.voix = 1; // sans la basse : le role Basse la joue deja
            roles.reglagesArpege.octaves = 2;
            roles.reglagesArpege.redemarrage = compost::Redemarrage::proche;
            break;
        case Role::lead:
        case Role::contrechant:
        {
            roles.melodie = true;
            auto& m = roles.reglagesMelodie;
            static const compost::DensiteMelodie dens[6] = { compost::DensiteMelodie::rondes, compost::DensiteMelodie::blanches,
                                                             compost::DensiteMelodie::noires, compost::DensiteMelodie::croches,
                                                             compost::DensiteMelodie::croches, compost::DensiteMelodie::croches };
            static const compost::FormePhrase formes[6] = { compost::FormePhrase::egale, compost::FormePhrase::egale, compost::FormePhrase::aaba,
                                                            compost::FormePhrase::aaba, compost::FormePhrase::periode, compost::FormePhrase::sentence };
            const int k = d.role == Role::lead ? std::min (jeu, 5) : 3;
            m.densite = dens[k];
            m.forme = formes[k];
            m.phrase = std::clamp (mesures, 1, 8);
            m.passage = 0.3;
            m.silences = 0.15;
            if (d.role == Role::contrechant)
            {
                roles.contrechant = true;
                roles.reglagesContrechant.jeu = (compost::JeuContrechant) std::min (jeu, 2);
            }
            break;
        }
    }

    const auto comp = compost::composer (base, r);
    if (! comp)
    {
        idee.erreur = comp.erreur;
        return idee;
    }
    std::vector<Note> notes;
    const auto prendre = [&] (const compost::LigneRole& l) {
        for (const auto& n : l.notes)
            notes.push_back ({ n.debut, n.fin, (int16_t) n.hauteur, (uint8_t) std::clamp (n.force, 1, 127) });
    };
    switch (d.role)
    {
        case Role::sub:
        case Role::basse: prendre (comp.basse); break;
        case Role::drone:
        case Role::pad: prendre (comp.nappe); break;
        case Role::arpege: prendre (comp.arpege); break;
        case Role::lead: prendre (comp.melodie); break;
        case Role::contrechant: prendre (comp.contrechant); break;
        case Role::accords:
        {
            auto hauteurs = comp.realisation.hauteurs;
            for (auto& v : hauteurs)
                if (v.size() > 3)
                    v.erase (v.begin()); // la voix grave est a la basse
            const auto motif = compost::motifDesAccords (base, comp);
            const double parCase = 4.0 / aps;
            for (const auto& n : compost::rythmer (motif, hauteurs, parCase, true))
                notes.push_back ({ n.debut, n.fin, (int16_t) n.hauteur, (uint8_t) std::clamp (n.force, 1, 127) });
            break;
        }
    }
    if (notes.empty())
    {
        idee.erreur = "le moteur n'a rien \xC3\xA9" "crit pour ce r\xC3\xB4le";
        return idee;
    }
    std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.debut < b.debut || (! (a.debut < b.debut) && ! (b.debut < a.debut) && a.hauteur < b.hauteur); });
    if (d.role == Role::drone)
    {
        for (auto& n : notes)
            n.hauteur = (int16_t) (n.hauteur - 12);
        if (d.jeu == 1)
            filtrerDeuxVoix (notes);
    }
    // Ce que le moteur a ecrit au-dela du cycle (il compose sur des mesures entieres) est replie dans le cycle
    const double cycle = mesures * 4.0;
    for (auto& n : notes)
        n.fin = std::min (n.fin, cycle);
    idee.cycle = cycle;
    idee.notes = enFonctions (h, notes);
    return idee;
}
} // namespace gen
