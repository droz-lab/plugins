#include "PluginProcessor.h"
#include "moteur/Styles.h"
#include "PluginEditor.h"

#include "Base.h"

#include <cmath>

namespace
{
constexpr int stateVersion = 3; // 2 (0.16) : quantif a 5 choix, freeze_longueur ; 3 : listes communes (droz/gestes.h)

/** Le style du live (rang dans les styles du Drum Sequencer, publie par Cosmogony) traduit dans les styles d'Orbiter.
    Ordre des 43 styles du DS : voir plugins/cosmogony/src/StylesDS.h. */
gen::Style styleDuLive (int rangDS) noexcept
{
    using S = gen::Style;
    static constexpr S table[43] = {
        S::dubstep, S::dubstep, S::dubstep,                         // Trap, Drill UK, Phonk
        S::lofi, S::lofi, S::lofi,                                  // Boom bap, Lo-fi, Hip-hop (0.19)
        S::downtempo, S::folktronica,                               // Downtempo (0.19), Folktronica
        S::tech, S::tech, S::organicHouse, S::futureGarage, S::ukBass, S::tech, // House, Deep, Organic, UK garage, UK bass, Dance
        S::tech, S::dubTechno, S::tech, S::tech, S::tech,           // Techno, Dub techno, Minimal, Hard techno, Industrial
        S::tech, S::tech, S::psytrance, S::dubTechno,               // Trance, Progressive, Psytrance, Psydub
        S::dubstep, S::riddim, S::drumBass, S::ukBass,              // Dubstep, Riddim, Halftime, Mid-tempo
        S::drumBass, S::drumBass, S::drumBass, S::idm,              // Drum & bass, Liquid, Jungle, Breakbeat
        S::tech, S::tech, S::folktronica,                           // Rock, Metal, Funk
        S::afroHouse, S::afroHouse, S::dubstep, S::folktronica, S::dubTechno, // Afro house, Amapiano, Dembow, Afrobeat, Reggae
        S::deepDubstep, S::tripHop, S::electro, S::idm               // 0.20 (DS 0.34) : Deep dubstep, Trip-hop, Électro, IDM / Glitch
    };
    return rangDS >= 0 && rangDS < 43 ? table[rangDS] : S::suit;
}

/** 0.19 : les noms des styles (menu « Style »), dans l'ordre de gen::Style. */
juce::StringArray nomsStyles()
{
    juce::StringArray n;
    for (int i = 0; i < gen::nbStyles; ++i)
        n.add (juce::String::fromUTF8 (gen::profilStyle ((gen::Style) i).nom));
    return n;
}

uint64_t fnv (uint64_t h, const void* p, size_t n) noexcept
{
    const auto* c = static_cast<const unsigned char*> (p);
    for (size_t i = 0; i < n; ++i)
        h = (h ^ c[i]) * 0x100000001B3ull;
    return h;
}
template <typename T>
uint64_t mel (uint64_t h, T v) noexcept { return fnv (h, &v, sizeof (T)); }

// Cle des reglages du role, champ par champ : hacher la structure entiere lirait ses octets de bourrage (apres les
// bool), indetermines sous MSVC. La cle changeait alors d'un appel a l'autre : l'idee se recomposait et la partie
// imposee (bibliotheque, edition a la main) se perdait. (21/12, vu sous Windows seulement.)
uint64_t cleReglages (uint64_t k, const gen::ReglagesRole& r) noexcept
{
    k = mel (k, r.subdivision);
    k = mel (k, r.approche);
    k = mel (k, r.voix);
    k = mel (k, r.ouverture);
    k = mel (k, r.rejeu);
    k = mel (k, r.place);
    k = mel (k, r.quatreSons);
    k = mel (k, r.avecBasse);
    k = mel (k, r.arpVitesse);
    k = mel (k, r.arpOctaves);
    k = mel (k, r.arpGate);
    k = mel (k, r.arpRedemarrage);
    k = mel (k, r.melForme);
    k = mel (k, r.melPhrase);
    k = mel (k, r.melAmbitus);
    k = mel (k, r.melOrnements);
    k = mel (k, r.melPassage);
    k = mel (k, r.melLiees);
    k = mel (k, r.contrePlace);
    k = mel (k, r.contreContraire);
    k = mel (k, r.reponseMax);
    k = mel (k, r.acidSilences);
    k = mel (k, r.acidSlides);
    k = mel (k, r.acidAccents);
    k = mel (k, r.acidLongueur);
    k = mel (k, r.percCouleur);
    k = mel (k, r.percEvite);
    k = mel (k, r.rarete);
    k = mel (k, r.transFins);
    k = mel (k, r.planPhrase);
    k = mel (k, r.liaisons);
    return k;
}

uint64_t cleHarmonie (const gen::Harmonie& h) noexcept
{
    uint64_t k = 0xCBF29CE484222325ull;
    k = mel (k, h.tonique);
    k = mel (k, h.transposition);
    k = mel (k, h.rangGamme);
    k = mel (k, h.nbCases);
    k = mel (k, h.cycle);
    for (int i = 0; i < h.nbCases; ++i)
    {
        const auto& c = h.cases[(size_t) i];
        k = mel (k, c.accord.degre);
        k = mel (k, c.accord.alteration);
        k = mel (k, c.accord.qualite);
        k = mel (k, c.accord.ajouts);
        k = mel (k, c.debut);
        k = mel (k, c.duree);
    }
    return k;
}

struct DefautCourbe { int cc, famille, mesures; };
DefautCourbe courbeDefaut (int c) noexcept
{
    // filtre (Ondes, 4 mesures), resonance (Organique), pompe (1 mesure), modulation (Hasard lisse), puis Derive, Rebonds,
    // Gates nuances, Echantillonne
    static constexpr DefautCourbe d[8] = { { 74, 1, 2 }, { 71, 16, 3 }, { 1, 3, 0 }, { 76, 12, 1 },
                                           { 77, 15, 4 }, { 78, 6, 1 }, { 79, 11, 0 }, { 80, 18, 1 } };
    return d[juce::jlimit (0, 7, c)];
}

// Meme horloge que Cosmogony pour le pouls du meneur (millisecondes depuis le demarrage, +1 pour ne jamais valoir 0).
// Avec currentTimeMillis (date), meneurVivant etait toujours faux : Orbiter ne voyait jamais Cosmogony.
uint64_t maintenantMs() noexcept { return (uint64_t) juce::Time::getMillisecondCounter() + 1; }
} // namespace

//==============================================================================
struct PluginProcessor::Atelier final : public juce::Thread
{
    explicit Atelier (PluginProcessor& p) : juce::Thread ("Droz Orbiter atelier"), owner (p) {}
    void run() override
    {
        while (! threadShouldExit())
        {
            owner.travailler();
            owner.entretenirLien();
            owner.publierScenes();
            owner.inscrireLive();
            wait (20);
        }
    }
    PluginProcessor& owner;
};

void PluginProcessor::demanderTravail()
{
    if (atelier != nullptr)
        atelier->notify();
}

PluginProcessor::Apercu PluginProcessor::apercuDe (const gen::Idee& idee)
{
    Apercu a;
    if (idee.notes.empty() || idee.cycle <= 0.0)
        return a;
    int bas = 127, haut = 0;
    for (const auto& n : idee.notes)
    {
        if (n.fixe == 255)
            continue; // CC seuls
        const int h = n.hauteurOrigine >= 0 ? n.hauteurOrigine : 60;
        bas = juce::jmin (bas, h);
        haut = juce::jmax (haut, h);
    }
    const float etendue = (float) juce::jmax (6, haut - bas);
    for (const auto& n : idee.notes)
    {
        if (a.nb >= (int) a.x.size())
            break;
        if (n.fixe == 255)
            continue;
        const int h = n.hauteurOrigine >= 0 ? n.hauteurOrigine : 60;
        a.x[(size_t) a.nb] = (float) (n.debut / idee.cycle);
        a.l[(size_t) a.nb] = (float) juce::jmax (0.004, (n.fin - n.debut) / idee.cycle);
        a.y[(size_t) a.nb] = (float) (h - bas) / etendue * 0.8f + 0.1f;
        ++a.nb;
    }
    return a;
}

PluginProcessor::Apercu PluginProcessor::apercuCarte (const gen::Idee& idee, const gen::Harmonie& h, const Carte& c)
{
    // 0.20 : la vignette d'une carte montre l'idee jouee a son intensite et dans son style (sans la Vie)
    if (! idee || idee.notes.empty())
        return apercuDe (idee);
    gen::Jeu j;
    j.role = (gen::Role) c.role;
    j.style = (gen::Style) c.style;
    j.energie = energieIntensite (c.intensite) / 100.0f;
    j.vie = 0.0f;
    j.graine = c.graine;
    static thread_local gen::Table t; // grosse table : pas sur la pile
    gen::interpreter (idee, h, j, 0u, t);
    if (t.nb <= 0 || t.cycle <= 0.0)
        return apercuDe (idee);
    Apercu a;
    int bas = 127, haut = 0;
    for (int k = 0; k < t.nb; ++k)
    {
        if (t.notes[(size_t) k].hauteur < 0)
            continue;
        bas = juce::jmin (bas, (int) t.notes[(size_t) k].hauteur);
        haut = juce::jmax (haut, (int) t.notes[(size_t) k].hauteur);
    }
    const float etendue = (float) juce::jmax (6, haut - bas);
    for (int k = 0; k < t.nb && a.nb < (int) a.x.size(); ++k)
    {
        const auto& n = t.notes[(size_t) k];
        if (n.hauteur < 0)
            continue;
        a.x[(size_t) a.nb] = (float) juce::jlimit (0.0, 1.0, n.debut / t.cycle);
        a.l[(size_t) a.nb] = (float) juce::jmax (0.004, (n.fin - n.debut) / t.cycle);
        a.y[(size_t) a.nb] = (float) (n.hauteur - bas) / etendue * 0.8f + 0.1f;
        ++a.nb;
    }
    return a;
}

void PluginProcessor::pousserHistorique()
{
    historique.push_back ({ graine.load(), mutation.load() });
    Apercu a;
    {
        const juce::ScopedLock li (verrouIdee);
        a = apercuDe (ideeVue);
    }
    const juce::SpinLock::ScopedLockType l (verrouApercus);
    apercusHistorique.push_back (a);
}

gen::Style PluginProcessor::styleDuLiveDe (int rangDS) noexcept { return styleDuLive (rangDS); }

uint64_t PluginProcessor::graineCarte (int jeu, int index) noexcept
{
    return gen::hacher (0xC4A7ull + 7919ull * (uint64_t) index + 131ull * (uint64_t) jeu);
}

int PluginProcessor::ideeDroz() const noexcept
{
    const auto g = carteChoisie.load() ? carteGraine.load() : graine.load(); // choisie, pas encore composee
    const int j = (int) pJeu->load();
    for (int i = 0; i < nbIdeesDroz; ++i)
        if (graineCarte (j, i) == g)
            return i;
    return -1;
}

void PluginProcessor::demanderCartes (int jeu, int page, int role, int style, int intensite)
{
    cartesJeu = jeu;
    cartesPage = juce::jmax (0, page);
    cartesRole = role;
    cartesStyle = style;
    cartesIntensite = juce::jlimit (0, 5, intensite);
    ++cartesDemande;
    demanderTravail();
}

bool PluginProcessor::lireCarte (int k, Carte& c) const
{
    const juce::SpinLock::ScopedLockType l (verrouApercus);
    if (k < 0 || k >= nbCartes || ! (*cartes)[(size_t) k].prete || (*cartes)[(size_t) k].version != cartesDemande.load())
        return false;
    c = (*cartes)[(size_t) k];
    return true;
}

void PluginProcessor::choisirCarte (int jeu, uint64_t g, uint32_t mut)
{
    // graine et mutation d'abord : l'atelier ne compose pas le nouveau jeu avec l'ancienne graine
    carteMutation = mut;
    carteGraine = g;
    carteChoisie = true;
    if (auto* p = apvts.getParameter ("jeu"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) jeu));
        p->endChangeGesture();
    }
    demanderTravail();
}

void PluginProcessor::choisirCarte (const Carte& c)
{
    // graine et mutation d'abord : l'atelier ne compose pas un tour avec le nouveau role et l'ancienne graine
    carteMutation = c.mutation;
    carteGraine = c.graine;
    carteChoisie = true;
    const auto regler = [this] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    };
    if (c.role != (int) pRole->load())
        regler ("role", (float) c.role); // seulement si on choisit la carte d'un autre role (Zomban 25/12)
    if (c.style > 0)
        regler ("style", (float) c.style);
    if (c.intensite > 0)
        regler ("energie_fixe", energieIntensite (c.intensite));
    regler ("jeu", (float) c.jeu);
    demanderTravail();
}

void PluginProcessor::calculerCartes (gen::Role roleDeLaPiste, const gen::Harmonie& harmonie)
{
    const int roleDemande = cartesRole.load();
    const auto role = roleDemande >= 0 && roleDemande < gen::nbRoles ? (gen::Role) roleDemande : roleDeLaPiste;
    // 0.14 : les 12 cartes du selecteur d'idees (comme le Drum Sequencer), quatre par tour d'atelier
    const int nbJeux = juce::jmax (1, (int) gen::jeux (role).size());
    const uint32_t v = cartesDemande.load();
    if (v != cartesVue || (int) role != roleCartes)
    {
        cartesVue = v;
        roleCartes = (int) role;
        carteSuivante = 0;
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        for (auto& c : *cartes)
            c.prete = false;
    }
    if (v == 0)
        return; // le selecteur n'a jamais ete ouvert
    const int filtre = cartesJeu.load(), page = cartesPage.load(), filtreStyle = cartesStyle.load(), filtreIntensite = cartesIntensite.load();
    for (int n = 0; n < 4 && carteSuivante < nbCartes; ++n, ++carteSuivante)
    {
        const int i = page * nbCartes + carteSuivante;
        Carte c;
        c.role = (int) role;
        c.jeu = filtre >= 0 && filtre < nbJeux ? filtre : i % nbJeux;
        c.graine = graineCarte (c.jeu, filtre >= 0 ? i : i / nbJeux);
        // 0.20 : chaque carte porte un style et une intensite (filtres, ou tires de son numero : deterministe)
        c.style = filtreStyle > 0 && filtreStyle < gen::nbStyles ? filtreStyle
                                                                 : 1 + (int) (gen::hacher (0x57ull + 977ull * (uint64_t) i) % (uint64_t) (gen::nbStyles - 1));
        c.intensite = filtreIntensite > 0 ? filtreIntensite : 1 + (int) (gen::hacher (0x1Dull + 613ull * (uint64_t) i) % 5ull);
        if (filtreStyle > 0 || filtreIntensite > 0)
            c.graine = gen::hacher (c.graine + 131ull * (uint64_t) c.style + 17ull * (uint64_t) c.intensite);
        gen::Demande d;
        d.role = role;
        d.jeu = c.jeu;
        d.style = (gen::Style) c.style;
        d.graine = c.graine;
        d.harmonie = harmonie;
        d.reglages = reglagesRole();
        if (role != roleDeLaPiste)
            d.reglages = gen::ReglagesRole {}; // les reglages de la piste sont ceux de son role
        if (role == gen::Role::basse && d.reglages.subdivision == 0)
            d.reglages.subdivision = gen::profilStyle (d.style).subdivisionBasse;
        // la premiere carte est l'idee du jeu telle quelle, les autres sont mutees (comme Muter), sauf en polyphonie
        const bool poly = ! gen::monophonique (role);
        c.mutation = poly || i == 0 ? 0u : 1u + (uint32_t) (i % 3);
        gen::Idee idee;
        {
            const gen::LocaleC localeC;
            idee = gen::composer (gen::base(), d);
        }
        if (idee && ! poly && ((gen::Moteur) (int) pMoteur->load() == gen::Moteur::markov || c.mutation > 0))
            gen::markov (idee, gen::hacher (c.graine + 31ull * c.mutation));
        c.apercu = apercuCarte (idee, harmonie, c);
        c.prete = true;
        c.version = v; // une carte d'une demande passee n'est plus lue
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        (*cartes)[(size_t) carteSuivante] = c;
    }
}

void PluginProcessor::calculerApercus (gen::Role role, const gen::Harmonie& harmonie)
{
    calculerCartes (role, harmonie);
    // 0.10 : les vignettes des jeux du role, quelques-unes par tour d'atelier (le role reste reactif)
    const int nbJeux = juce::jmin (maxApercusJeux, (int) gen::jeux (role).size());
    {
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        if (roleApercus != (int) role)
        {
            roleApercus = (int) role;
            for (auto& x : *apercusJeux)
                x.first = false;
            apercuSuivant = 0;
        }
    }
    for (int k = 0; k < 3 && apercuSuivant < nbJeux; ++k, ++apercuSuivant)
    {
        gen::Demande d;
        d.role = role;
        d.jeu = apercuSuivant;
        d.graine = 0x5EEDull + 7919ull * (uint64_t) apercuSuivant;
        d.harmonie = harmonie;
        d.reglages = reglagesRole();
        gen::Idee i;
        {
            const gen::LocaleC localeC;
            i = gen::composer (gen::base(), d);
        }
        const auto a = apercuDe (i);
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        (*apercusJeux)[(size_t) apercuSuivant] = { true, a };
    }
}

//==============================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    // 0.15 (Zomban 24/12) : les grands reglages lus et changes par Cosmogony (zone Facade, droz/facade.h)
    {
        using G = droz::boson::Grand;
        mappeur.declarerGrands ({ { "style", G::style }, { "role", G::role }, { "jeu", G::jeu }, { "vie", G::vie }, { "clave", G::clave } });
    }
    // 25/12 : TouchOSC, par Cosmogony (droz/telecommande.h). Notes propres : 100 / 101 = jeu precedent / suivant du role,
    // 102 / 103 = idee precedente / suivante de ce jeu (les cartes de la bibliotheque).
    // Etiquette 0 : le nom du jeu (son parametre n'est qu'un numero) ; 1 : le numero de l'idee.
    instance = (uint64_t) juce::Random::getSystemRandom().nextInt64() & 0xffffffffffffull;
    if (instance == 0)
        instance = 1; // 0 = personne, dans les zones de Boson
    mappeur.telecommander (instance, [this] (int note)
    {
        if (note == 102 || note == 103)
        {
            const int k = ideeDroz(), i = k < 0 ? 0 : (k + (note == 103 ? 1 : nbIdeesDroz - 1)) % nbIdeesDroz, j = (int) pJeu->load();
            const bool poly = ! gen::monophonique ((gen::Role) (int) pRole->load());
            return choisirCarte (j, graineCarte (j, i), poly || i == 0 ? 0u : 1u + (uint32_t) (i % 3));
        }
        if (note != 100 && note != 101)
            return appliquerNote (note);
        const int n = juce::jmax (1, (int) gen::jeux ((gen::Role) (int) pRole->load()).size());
        if (auto* p = apvts.getParameter ("jeu"))
        {
            const int j = juce::jlimit (0, n - 1, (int) pJeu->load());
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 ((float) ((j + (note == 101 ? 1 : n - 1)) % n)));
            p->endChangeGesture();
        }
    }, [this]
    {
        const int k = ideeDroz();
        mappeur.etiqueter (1, k < 0 ? juce::String::fromUTF8 ("Idée libre") : juce::String::fromUTF8 ("Idée ") + juce::String (k + 1));
        const auto& noms = gen::jeux ((gen::Role) (int) pRole->load());
        if (! noms.empty())
            mappeur.etiqueter (0, juce::String::fromUTF8 (noms[(size_t) juce::jlimit (0, (int) noms.size() - 1, (int) pJeu->load())]));
    });
    pRole = apvts.getRawParameterValue ("role");
    pMoteur = apvts.getRawParameterValue ("moteur");
    pJeu = apvts.getRawParameterValue ("jeu");
    pVie = apvts.getRawParameterValue ("vie");
    pOctave = apvts.getRawParameterValue ("octave");
    pEnergieSource = apvts.getRawParameterValue ("energie_source");
    pEnergieFixe = apvts.getRawParameterValue ("energie_fixe");
    pEnergieDecalage = apvts.getRawParameterValue ("energie_decalage");
    pStyle = apvts.getRawParameterValue ("style");
    pQuantif = apvts.getRawParameterValue ("quantif");
    pFreeze = apvts.getRawParameterValue ("freeze");
    pFreezeMesures = apvts.getRawParameterValue ("freeze_longueur");
    pBus = apvts.getRawParameterValue ("bus");
    pCanal = apvts.getRawParameterValue ("canal");
    pCanalCmd = apvts.getRawParameterValue ("canal_cmd");
    pEcoute = apvts.getRawParameterValue ("ecoute");
    pPc = apvts.getRawParameterValue ("pc");
    pKick = apvts.getRawParameterValue ("kick");
    pPcMsb = apvts.getRawParameterValue ("pc_msb");
    pPcLsb = apvts.getRawParameterValue ("pc_lsb");
    pPcProg = apvts.getRawParameterValue ("pc_prog");
    pSel = apvts.getRawParameterValue ("sel");
    pSelCc = apvts.getRawParameterValue ("sel_cc");
    pSelVal = apvts.getRawParameterValue ("sel_val");
    const auto lien = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pGrilleSource = lien ("grille_source");
    pGrilleMacros = lien ("grille_macros");
    pGrilleStyle = lien ("grille_style");
    pGrilleTonique = lien ("grille_tonique");
    pGrilleGamme = lien ("grille_gamme");
    pGrilleMesures = lien ("grille_mesures");
    pGrille7e = lien ("grille_7e");
    pGrilleSurprise = lien ("grille_surprise");
    pSubdivision = lien ("subdivision");
    pApproche = lien ("approche");
    pGlide = lien ("glide");
    pNappeVoix = lien ("nappe_voix");
    pNappeOuverture = lien ("nappe_ouverture");
    pNappeRejeu = lien ("nappe_rejeu");
    pNappePlace = lien ("nappe_place");
    pNappeEvite = lien ("nappe_evite");
    pAccSons = lien ("acc_sons");
    pAccBasse = lien ("acc_basse");
    pArpVitesse = lien ("arp_vitesse");
    pArpOctaves = lien ("arp_octaves");
    pArpGate = lien ("arp_gate");
    pArpRedemarrage = lien ("arp_redemarrage");
    pMelForme = lien ("mel_forme");
    pMelPhrase = lien ("mel_phrase");
    pMelAmbitus = lien ("mel_ambitus");
    pMelOrnements = lien ("mel_ornements");
    pMelPassage = lien ("mel_passage");
    pMelLiees = lien ("mel_liees");
    pContrePlace = lien ("contre_place");
    pContreContraire = lien ("contre_contraire");
    pAcidSilences = lien ("acid_silences");
    pPlanPhrase = lien ("phrase_plan");
    pLiaisons = lien ("liaisons");
    pPhraseMesures = lien ("phrase_mesures");
    pAcidSlides = lien ("acid_slides");
    pAcidAccents = lien ("acid_accents");
    pAcidLongueur = lien ("acid_longueur");
    pPercCouleur = lien ("perc_couleur");
    pPercEvite = lien ("perc_evite");
    pRarete = lien ("rarete");
    pClave = lien ("clave");
    pKickDose = lien ("kick_dose");
    pClaveRel = lien ("clave_rel");
    pRelation = { lien ("kick"), lien ("snare"), lien ("hats"), lien ("orb1"), lien ("orb2") };
    pDose = { lien ("kick_dose"), lien ("snare_dose"), lien ("hats_dose"), lien ("orb1_dose"), lien ("orb2_dose") };
    pTransFins = lien ("trans_fins");
    pCcA = lien ("cc_a");
    pPhraseCc = lien ("phrase_cc");
    pPhraseDose = lien ("phrase_dose");
    pPhraseMuette = lien ("phrase_muette");
    pCourbesMuettes = lien ("courbes_muettes");
    pPhraseBase = lien ("phrase_base");
    pForce = lien ("force_globale");
    pCcB = lien ("cc_b");
    pVieSilences = lien ("vie_silences");
    pVieOrnements = lien ("vie_ornements");
    pVieTonales = lien ("vie_tonales");
    pVieRythme = lien ("vie_rythme");
    pVieVelocite = lien ("vie_velocite");
    pVieHumain = lien ("vie_humain");
    pVieLongueur = lien ("vie_longueur");
    pVieEvolution = lien ("vie_evolution");
    pVieMemoire = lien ("vie_memoire");
    for (int c = 0; c < nbCourbes; ++c)
    {
        const auto n = "c" + juce::String (c + 1) + "_";
        auto& pc = pCourbes[(size_t) c];
        pc.cc = apvts.getRawParameterValue (n + "cc");
        pc.famille = apvts.getRawParameterValue (n + "famille");
        pc.forme = apvts.getRawParameterValue (n + "forme");
        pc.mesures = apvts.getRawParameterValue (n + "mesures");
        pc.base = apvts.getRawParameterValue (n + "base");
        pc.dose = apvts.getRawParameterValue (n + "dose");
        pc.muette = apvts.getRawParameterValue (n + "muette");
        courbeCle[(size_t) c] = -1;
        derniereCc[(size_t) c] = -1;
    }

    graine = (uint64_t) instance ^ 0x5EEDull;
    curseurEvenements = boson.teteActuelle();
    // la premiere partie s ecrit dans l atelier (charger la base de Compost ici bloquerait l ouverture chez l hote)
    atelier = std::make_unique<Atelier> (*this);
    atelier->startThread (juce::Thread::Priority::low);
    synchroCourbes = std::make_unique<droz::boson::SynchroCourbes> (droz::boson::SynchroCourbes::Cote::orbiter, instance, maintenantMs());
    startTimerHz (5);
}

PluginProcessor::~PluginProcessor()
{
    stopTimer();
    atelier->stopThread (-1); // avant de quitter les zones : l'atelier y publie. Jamais de force : un fil tue garderait ses verrous dans l'hote
    zoneCourbes.quitter (instance);
    scenesBoson->quitter (instance);
    liens.quitter (instance);
    pistes.quitter (instance);
    live2->quitter (instance);
}

namespace
{
juce::StringArray listeQuand()
{
    juce::StringArray l;
    for (int i = 0; i < (int) droz::gestes::Quand::nb; ++i)
        l.add (juce::String::fromUTF8 (droz::gestes::nomQuand ((droz::gestes::Quand) i)));
    return l;
}

juce::StringArray listeFreeze()
{
    juce::StringArray l;
    for (int i = 0; i < droz::gestes::nbLongueursFreeze; ++i)
        l.add (juce::String::fromUTF8 (droz::gestes::nomLongueurFreeze (i)));
    return l;
}
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    const auto fr = [] (const char* s) { return juce::String::fromUTF8 (s); };
    // Identifiants stables a vie apres la premiere sortie (CLAUDE.md).
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "role", 1 }, fr ("Rôle"),
                                                         juce::StringArray { "Sub", "Basse", "Drone", "Pad", "Accords", fr ("Arpège"), "Lead", "Contrechant",
                                                                            "Acid", fr ("Percs synthé"), "Ear candy FX", "Transitions" }, 1));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "moteur", 1 }, "Moteur", juce::StringArray { "Compost", "Markov" }, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "jeu", 1 }, "Jeu", 0, 27, 4)); // 0.4 : 3 jeux de basse en doubles croches
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "vie", 1 }, "Vie", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 40.0f,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "octave", 1 }, "Octave", -3, 3, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "energie_source", 1 }, fr ("Énergie"),
                                                         juce::StringArray { "Bus", fr ("Générale"), "Fixe" }, 0));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "energie_fixe", 1 }, fr ("Énergie fixe"),
                                                        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 60.0f,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "Style",
                                                         nomsStyles(), 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "quantif", 1 }, "Quantif",
                                                         listeQuand(), 0)); // la liste commune (droz::gestes::Quand)
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "freeze", 1 }, "Freeze", false));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "freeze_mesures", 1 }, "Freeze mesures", 1, 4, 1)); // avant 0.16, relu a l'ouverture
    // 0.16 (comme le DS) : la longueur de la boucle figee, de 1/2 temps a 4 mesures, a cote du flocon
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "freeze_longueur", 1 }, "Freeze longueur",
                                                         listeFreeze(), droz::gestes::longueurFreezeParDefaut));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "bus", 1 }, "Bus suivi", 0, 8, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "canal", 1 }, "Canal MIDI", 1, 16, 1));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "canal_cmd", 1 }, "Canal des commandes", 1, 16, 16));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "ecoute", 1 }, fr ("Écoute"), false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "kick", 1 }, "Kick", juce::StringArray { "Ignore", "Suit", fr ("Évite") }, 0));
    // Program Change (Analog Lab : Bank MSB = playlist, Bank LSB = song, Program = preset) et CC d'un selecteur
    // d'instruments de Bitwig (pour Vital, qui ignore les Program Change). Gardes dans chaque memoire.
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "pc", 1 }, "Program Change", false));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "pc_msb", 1 }, "Banque MSB", 0, 127, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "pc_lsb", 1 }, "Banque LSB", 0, 127, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "pc_prog", 1 }, "Programme", 1, 128, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "sel", 1 }, fr ("CC sélecteur"), false));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "sel_cc", 1 }, fr ("N° de CC"), 0, 127, 20));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "sel_val", 1 }, fr ("Valeur du CC"), 0, 127, 0));
    // 0.4 : grille autonome (Orbiter maitre de sa grille), avec ou sans les macros de Cosmogony
    const auto pourcent = [&] (const char* id, const juce::String& nom, float defaut) {
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, nom, juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), defaut,
                                                            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choix = [&] (const char* id, const juce::String& nom, const juce::StringArray& c, int defaut) {
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, nom, c, defaut));
    };
    const auto bascule = [&] (const char* id, const juce::String& nom, bool defaut) {
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, nom, defaut));
    };
    choix ("grille_source", "Grille", { "Suit Cosmogony", "Autonome" }, 0);
    bascule ("grille_macros", fr ("Reçoit les macros"), true);
    {
        juce::StringArray styles, toniques, gammes;
        for (int i = 0; i < gen::nbStylesGrille; ++i)
            styles.add (fr (gen::nomsStylesGrille[i]));
        for (auto* t : { "Do", "Do#", "R\xC3\xA9", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si" })
            toniques.add (fr (t));
        for (const auto& gm : droz::boson::gammes())
            gammes.add (fr (gm.nom));
        choix ("grille_style", "Grille style", styles, 7);
        choix ("grille_tonique", "Fondamentale", toniques, 9);
        choix ("grille_gamme", "Mode", gammes, 1);
    }
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "grille_mesures", 1 }, "Grille mesures", 1, 16, 4));
    bascule ("grille_7e", "Grille 7e", false);
    pourcent ("grille_surprise", "Grille surprises", 50.0f);
    // 0.4 : reglages propres a chaque role (ceux de Compost). "Selon le jeu" garde ce que le jeu choisi pose.
    const auto selon = fr ("Selon le jeu");
    choix ("subdivision", "Subdivision", { selon, "Noires", "Croches", "Doubles croches", "Triolets" }, 0);
    choix ("approche", "Approche", { selon, "Aucune", "Diatonique", "Chromatique" }, 0);
    bascule ("glide", "Glide", false);
    choix ("nappe_voix", "Voix", { selon, "3", "4", "5", "6" }, 0);
    choix ("nappe_ouverture", "Ouverture", { selon, fr ("Serrée"), "Ouverte", "Large" }, 0);
    choix ("nappe_rejeu", "Rejeu", { selon, "Tenue", "Par accord", "Par mesure" }, 0);
    choix ("nappe_place", "Place", { "Autour", "Dessus" }, 0);
    bascule ("nappe_evite", fr ("Évite le lead"), true); // 0.13
    choix ("acc_sons", "Sons", { "3 sons", "4 sons (7e)" }, 0);
    bascule ("acc_basse", "Avec la basse", false);
    choix ("arp_vitesse", "Vitesse", { "1/4", "1/8", "1/8 triolet", "1/16", "1/16 triolet", "1/32" }, 3);
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "arp_octaves", 1 }, "Octaves", 1, 4, 2));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "arp_gate", 1 }, "Gate", juce::NormalisableRange<float> (10.0f, 150.0f, 1.0f), 80.0f,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")));
    choix ("arp_redemarrage", fr ("Redémarrage"), { "Accord", "Mesure", "Continu", "Proche" }, 3);
    choix ("mel_forme", "Forme", { selon, fr ("Égale"), "AB", "AABA", "ABAC", fr ("Période"), "Sentence", fr ("Mélangée") }, 0);
    choix ("mel_phrase", "Phrase", { "La grille", "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 0);
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "mel_ambitus", 1 }, "Ambitus", 11, 24, 12));
    pourcent ("mel_ornements", "Ornements", 20.0f);
    pourcent ("mel_passage", "Notes de passage", 30.0f);
    bascule ("mel_liees", fr ("Liées"), false);
    choix ("contre_place", "Place du contrechant", { "Dessous", "Dessus" }, 0);
    pourcent ("contre_contraire", "Mouvement contraire", 60.0f);
    // 0.5 : reglages des nouveaux roles (moteurs de libs/droz_gen, FX de Compost)
    pourcent ("acid_silences", "Acid silences", 50.0f);
    pourcent ("acid_slides", "Acid slides", 50.0f);
    pourcent ("acid_accents", "Acid accents", 50.0f);
    choix ("acid_longueur", "Acid longueur", { "1 mesure", "2 mesures" }, 0);
    choix ("perc_couleur", "Couleur", { "Pluck", "Bois et peau", "Noise" }, 0);
    bascule ("perc_evite", fr ("Évite les temps"), true);
    pourcent ("rarete", fr ("Rareté"), 60.0f);
    pourcent ("clave", "Clave", 50.0f); // 0.9 : suit les accents de la clave du morceau (0 : l'ignore)
    // 0.10 Interactions : chaque source a sa relation (Ignore, Suit, Evite) et sa dose. Le kick garde son identifiant.
    pourcent ("kick_dose", "Kick dose", 100.0f);
    {
        const juce::StringArray rel { "Ignore", "Suit", fr ("Évite") };
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "snare", 1 }, "Snare", rel, 0));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "hats", 1 }, "Hats", rel, 0));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "orb1", 1 }, "Orbiter A", rel, 0));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "orb2", 1 }, "Orbiter B", rel, 0));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "clave_rel", 1 }, "Clave relation", rel, 1));
    }
    pourcent ("snare_dose", "Snare dose", 60.0f);
    pourcent ("hats_dose", "Hats dose", 60.0f);
    pourcent ("orb1_dose", "Orbiter A dose", 60.0f);
    pourcent ("orb2_dose", "Orbiter B dose", 60.0f);
    bascule ("trans_fins", "Fins de grille", true);
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "cc_a", 1 }, "CC timbre", 0, 127, 70));
    // 0.12 : courbe de phrase (CC 74 par defaut, 0 = eteinte)
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "phrase_cc", 1 }, "CC phrase", 0, 127, 74));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "phrase_dose", 1 }, "Dose phrase",
                                                         juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 60.0f,
                                                         juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "phrase_base", 1 }, "Base phrase", 0, 127, 64));
    // 0.14 (Zomban : « changer la velocite de toutes les notes facilement ») : force de toutes les notes, 100 % = telle quelle
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "force_globale", 1 }, juce::String::fromUTF8 ("Vélocité"),
                                                         juce::NormalisableRange<float> (25.0f, 200.0f, 1.0f), 100.0f,
                                                         juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "cc_b", 1 }, "CC longueur", 0, 127, 72));
    // 0.16 (Zomban 24/12 : « tous les modes comme dans Cosmogony ») : Developper / Depouiller poussent l'energie suivie
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "energie_decalage", 1 }, juce::String::fromUTF8 ("Énergie décalée"),
                                                         juce::NormalisableRange<float> (-50.0f, 50.0f, 1.0f), 0.0f,
                                                         juce::AudioParameterFloatAttributes().withLabel ("%")));
    // 0.4 : detail de Vie (chaque dose est multipliee par le potard Vie)
    pourcent ("vie_silences", "Vie silences", 50.0f);
    pourcent ("vie_ornements", "Vie ornements", 30.0f);
    pourcent ("vie_tonales", "Vie tonales", 50.0f);
    pourcent ("vie_rythme", "Vie rythmiques", 20.0f);
    pourcent ("vie_velocite", fr ("Vie vélocité"), 30.0f);
    pourcent ("vie_humain", "Vie humain", 0.0f);
    pourcent ("vie_longueur", "Vie longueur", 0.0f);
    choix ("vie_evolution", fr ("Vie évolution"), { "Aucune", "2 cycles", "4 cycles", "8 cycles" }, 2);
    pourcent ("vie_memoire", fr ("Vie mémoire"), 0.0f);
    // Courbes CC (moteur de Biocycles, droz::courbes) : 4 en facade comme macros, jusqu'a 8.
    juce::StringArray familles;
    for (int f = 0; f < droz::courbes::nombreFamilles; ++f)
        familles.add (fr (droz::courbes::nomFamille (f)));
    for (int c = 0; c < nbCourbes; ++c)
    {
        const auto n = juce::String (c + 1);
        const auto id = [&] (const char* x) { return juce::ParameterID { "c" + n + "_" + x, 1 }; };
        l.add (std::make_unique<juce::AudioParameterInt> (id ("cc"), "Courbe " + n + " CC", 0, 127, courbeDefaut (c).cc));
        l.add (std::make_unique<juce::AudioParameterChoice> (id ("famille"), "Courbe " + n + fr (" famille"), familles, courbeDefaut (c).famille));
        l.add (std::make_unique<juce::AudioParameterInt> (id ("forme"), "Courbe " + n + " forme", 1, droz::courbes::membresParFamille, 1));
        l.add (std::make_unique<juce::AudioParameterChoice> (id ("mesures"), "Courbe " + n + " longueur",
                                                             juce::StringArray { "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, courbeDefaut (c).mesures));
        l.add (std::make_unique<juce::AudioParameterInt> (id ("base"), "Courbe " + n + " base", 0, 127, 64));
        l.add (std::make_unique<juce::AudioParameterFloat> (id ("dose"), "Courbe " + n + " dose", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),
                                                            0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    }
    // 25/12 (Zomban) : muter toutes les courbes en un clic (la courbe de phrase comprise)
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "courbes_muettes", 1 }, "Courbes muettes", false));
    // 0.20 (Zomban 25/12) : muter chaque courbe facilement (bouton M de sa ligne), et la courbe de phrase seule
    for (int c = 0; c < nbCourbes; ++c)
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "c" + juce::String (c + 1) + "_muette", 1 },
                                                           "Courbe " + juce::String (c + 1) + " muette", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "phrase_muette", 1 }, fr ("Courbe de phrase muette"), false));
    // 0.21 : le plan de phrase (sub, basse, pad, accords, arpege) et les liaisons au passage de barre
    choix ("phrase_plan", "Phrase", { fr ("Aucune (la mesure se répète)"), "AAAB", "AAAB AAAC", "ABAC" }, 1);
    pourcent ("liaisons", "Liaisons", 30.0f);
    // 0.22 : la longueur de la phrase en « Suit Cosmogony » (0 = celle de la grille ; Mes- / Mes+)
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "phrase_mesures", 1 }, fr ("Phrase (mesures)"), 0, 16, 0));
    return l;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    sortie.ensureSize (65536);
    reserve.ensureSize (65536);
    for (auto& a : actives)
        a = {};
    for (auto& v : voix)
        v = {};
    jouait = false;
    dernierPpq = -1.0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::demander (Geste g) noexcept
{
    gestes.fetch_or (1u << (int) g);
}

void PluginProcessor::appliquerNote (int note) noexcept
{
    // La carte commune (droz::gestes::lireNote, docs/HABILLAGE.md) : 36-51 memoires, 52 Varier, 54 Freeze, 55-57 varier
    // une partie (rythme, hauteurs, timbre), 58 Garder, 59-61 Developper / Contraster / Depouiller, 62 Avant,
    // 64 / 65 octave, 66 Muter. Pas de drop local : 53 et 63 sont ignorees. Gestes propres : 67 de Vie, 68 de Tout.
    using droz::gestes::Commande;
    if (note == 67) { lancerDe (Groupe::vie, false); return; }
    if (note == 68) { lancerDe (Groupe::tout, true); return; }
    const auto lue = droz::gestes::lireNote (note);
    switch (lue.commande)
    {
        case Commande::memoire:
        {
            const int idx = galaxie.load() * nbCasesMemoire + lue.numero;
            caseChoisie = lue.numero;
            if (estPleine (idx))
                rappeler (idx);
            break;
        }
        case Commande::varier: demander (Geste::regenerer); break;
        case Commande::freeze:
            if (auto* p = apvts.getParameter ("freeze"))
                p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
            break;
        case Commande::varierPartie:
            lancerDe (lue.numero == 0 ? Groupe::rythme : (lue.numero == 1 ? Groupe::hauteurs : Groupe::timbre), false);
            break;
        case Commande::garder: demander (Geste::garder); break;
        case Commande::developper: gestesNotes.fetch_or (1u << 1); break; // faits hors du fil audio
        case Commande::contraster: gestesNotes.fetch_or (1u << 2); break;
        case Commande::depouiller: gestesNotes.fetch_or (1u << 3); break;
        case Commande::revenir: demander (Geste::revenir); break;
        case Commande::octaveBas:
        case Commande::octaveHaut:
            if (auto* p = apvts.getParameter ("octave"))
            {
                const int o = juce::jlimit (-3, 3, (int) pOctave->load() + (lue.commande == Commande::octaveHaut ? 1 : -1));
                p->setValueNotifyingHost (p->convertTo0to1 ((float) o));
            }
            break;
        case Commande::muter: demander (Geste::muter); break;
        default: break; // drop, annulerDrop : Orbiter n'a pas de drop local
    }
}

//==============================================================================
// Memoires
PluginProcessor::Memoire PluginProcessor::capturer() const
{
    Memoire m;
    m.pleine = true;
    m.role = (int) pRole->load();
    m.jeu = (int) pJeu->load();
    m.moteur = (int) pMoteur->load();
    m.style = (int) pStyle->load();
    m.octave = (int) pOctave->load();
    m.vie = pVie->load();
    m.graine = graine.load();
    m.mutation = mutation.load();
    m.pc = pPc->load() > 0.5f;
    m.pcMsb = (int) pPcMsb->load();
    m.pcLsb = (int) pPcLsb->load();
    m.pcProg = (int) pPcProg->load();
    m.sel = pSel->load() > 0.5f;
    m.selCc = (int) pSelCc->load();
    m.selVal = (int) pSelVal->load();
    bool fixe = false;
    {
        const juce::ScopedLock li (verrouIdee);
        fixe = ideeFixeActive;
    }
    if (fixe)
        m.phrase = presetPhrase();
    return m;
}

void PluginProcessor::appliquerMemoire (const Memoire& m)
{
    const auto regler = [this] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    // Cadenas de la bibliotheque : M garde l'idee (role, moteur, graine), R garde le jeu, S garde le son du synthe
    if (! cadenas.motifs)
    {
        regler ("role", (float) m.role);
        regler ("moteur", (float) m.moteur);
        graine = m.graine;
        mutation = m.mutation;
        if (! m.phrase.empty())
            chargerPresetPhrase (m.phrase); // la phrase de la bibliotheque revient telle quelle
    }
    if (! cadenas.reglages)
    {
        regler ("jeu", (float) m.jeu);
        regler ("style", (float) m.style);
        regler ("octave", (float) m.octave);
        regler ("vie", m.vie);
    }
    if (! cadenas.sons)
    {
        regler ("pc", m.pc ? 1.0f : 0.0f);
        regler ("pc_msb", (float) m.pcMsb);
        regler ("pc_lsb", (float) m.pcLsb);
        regler ("pc_prog", (float) m.pcProg);
        regler ("sel", m.sel ? 1.0f : 0.0f);
        regler ("sel_cc", (float) m.selCc);
        regler ("sel_val", (float) m.selVal);
    }
}

void PluginProcessor::ecrireMemoire (int index, const Memoire& m)
{
    if (index < 0 || index >= nbMemoires)
        return;
    {
        const juce::ScopedLock sl (verrouMemoires);
        memoires[(size_t) index] = m;
    }
    const uint64_t bit = 1ull << (index % 64);
    if (m.pleine)
        pleines[(size_t) (index / 64)].fetch_or (bit);
    else
        pleines[(size_t) (index / 64)].fetch_and (~bit);
}

void PluginProcessor::garderDans (int index) { ecrireMemoire (index, capturer()); }
void PluginProcessor::effacer (int index) { ecrireMemoire (index, Memoire {}); }

void PluginProcessor::rappeler (int index) noexcept
{
    if (! estPleine (index))
        return;
    rappelPosition = -1.0;
    rappelDemande = index;
}

bool PluginProcessor::lireMemoire (int index, Memoire& m) const
{
    if (index < 0 || index >= nbMemoires)
        return false;
    const juce::ScopedLock sl (verrouMemoires);
    m = memoires[(size_t) index];
    return m.pleine;
}

bool PluginProcessor::estPleine (int index) const noexcept
{
    return index >= 0 && index < nbMemoires && (pleines[(size_t) (index / 64)].load() >> (index % 64)) & 1ull;
}

void PluginProcessor::envoyerPc (juce::MidiBuffer& midi, int position, int canal, bool force)
{
    const std::array<int, 6> v { pPc->load() > 0.5f ? (int) pPcMsb->load() : -2, (int) pPcLsb->load(), (int) pPcProg->load(),
                                 pSel->load() > 0.5f ? (int) pSelCc->load() : -2, (int) pSelVal->load(), canal };
    if (! force && v == pcEnvoye)
        return;
    if (v[0] >= 0 && (force || v[0] != pcEnvoye[0] || v[1] != pcEnvoye[1] || v[2] != pcEnvoye[2] || v[5] != pcEnvoye[5]))
    {
        midi.addEvent (juce::MidiMessage::controllerEvent (canal, 0, v[0]), position);
        midi.addEvent (juce::MidiMessage::controllerEvent (canal, 32, v[1]), position);
        midi.addEvent (juce::MidiMessage::programChange (canal, juce::jlimit (0, 127, v[2] - 1)), position);
    }
    if (v[3] >= 0 && (force || v[3] != pcEnvoye[3] || v[4] != pcEnvoye[4] || v[5] != pcEnvoye[5]))
        midi.addEvent (juce::MidiMessage::controllerEvent (canal, v[3], v[4]), position);
    pcEnvoye = v;
}

//==============================================================================
// 0.5 : lien avec le Biocycles de la meme piste (atelier). Orbiter tient sa case de la zone Liens : son energie, sa
// grille, ses drops ; Biocycles l'y retrouve par le nom de piste et y signe. Signe de Biocycles recent = lie.
void PluginProcessor::entretenirLien() noexcept
{
    namespace bo = droz::boson;
    const uint64_t ms = maintenantMs();
    if (caseLien == nullptr || caseLien->meneur.load() != (instance & 0xffffffffffffull))
        caseLien = liens.prendre (instance, ms);
    if (caseLien == nullptr)
    {
        biocyclesLie = false;
        return;
    }
    auto& c = *caseLien;
    c.energie.store (juce::jlimit (0.0f, 1.0f, energieLien.load()));
    c.cycleNoires.store (cycleLien.load());
    const double impact = impactLien.load();
    if (impact >= 0.0 && impact != impactSigne)
    {
        c.impactNoires.store (impact);
        c.numeroImpact.fetch_add (1);
    }
    impactSigne = impact;
    c.phaseDrop.store ((uint32_t) dropLien.load());
    c.vuMeneurMs.store (ms, std::memory_order_release);
    biocyclesLie = c.suiveur.load() != 0 && bo::vivant (c.vuSuiveurMs.load(), ms);
}

//==============================================================================
// Courbes CC
void PluginProcessor::jouerCourbes (int position, double positionNoires, bool lecture) noexcept
{
    const int canal = (int) pCanal->load();
    // 0.5 : un Biocycles lie sur la piste fait les courbes ; celles d'Orbiter se taisent (sauf si on les garde)
    const int visibles = (courbesCoupees() || pCourbesMuettes->load() > 0.5f) ? 0 : juce::jlimit (0, nbCourbes, courbesVisibles.load());
    for (int c = 0; c < nbCourbes; ++c)
    {
        const auto& p = pCourbes[(size_t) c];
        const float dose = p.dose->load() / 100.0f;
        if (c == 0)
            decalagePhrase = 0.0f;
        if (c >= visibles || dose <= 0.0f || p.muette->load() > 0.5f)
        {
            derniereCc[(size_t) c] = -1;
            continue;
        }
        // 0.12 : une courbe sur le CC de la phrase ne l'envoie pas en double : elle s'ajoute a la phrase
        const bool surPhrase = lecture && (int) p.cc->load() == (int) pPhraseCc->load() && pPhraseCc->load() > 0.5f && pPhraseDose->load() > 0.0f
                               && pPhraseMuette->load() < 0.5f; // phrase muette : la courbe libre sort seule
        const int famille = (int) p.famille->load(), forme = juce::jlimit (1, droz::courbes::membresParFamille, (int) p.forme->load());
        const int cle = famille * 16 + forme;
        auto& courbe = courbes[(size_t) c];
        const int vRecue = versionRecue[(size_t) c].load (std::memory_order_acquire);
        if (cle != courbeCle[(size_t) c] || vRecue != versionRecueJouee[(size_t) c])
        {
            // 0.22 : la courbe reprise de Biocycles pour cette famille/forme, sinon la forme de la famille
            const juce::SpinLock::ScopedTryLockType sl (verrouReprises);
            if (sl.isLocked())
            {
                if (cleRecue[(size_t) c] == cle)
                    courbe = courbesRecues[(size_t) c];
                else
                    droz::courbes::generer (famille, droz::courbes::membre (famille, forme - 1), courbe);
                courbeCle[(size_t) c] = cle;
                versionRecueJouee[(size_t) c] = vRecue;
            }
            else if (courbeCle[(size_t) c] < 0)
                droz::courbes::generer (famille, droz::courbes::membre (famille, forme - 1), courbe); // premiere fois : sans attendre
        }
        static constexpr double longueurs[5] = { 4.0, 8.0, 16.0, 32.0, 64.0 };
        const double longueur = longueurs[juce::jlimit (0, 4, (int) p.mesures->load())];
        const double ph = lecture ? std::fmod (std::max (0.0, positionNoires), longueur) / longueur : (double) phaseCc[(size_t) c].load();
        phaseCc[(size_t) c] = (float) ph;
        const float y = courbe.valeur ((float) ph);
        if (surPhrase)
        {
            decalagePhrase += dose * (y - 0.5f);
            derniereCc[(size_t) c] = -1;
            continue;
        }
        const int v = juce::jlimit (0, 127, (int) std::lround (p.base->load() + dose * 127.0f * (y - 0.5f)));
        if (v != derniereCc[(size_t) c].load())
        {
            sortie.addEvent (juce::MidiMessage::controllerEvent (canal, juce::jlimit (0, 127, (int) p.cc->load()), v), position);
            derniereCc[(size_t) c] = v;
        }
    }
}

//==============================================================================
// 0.22 Courbes partagees avec le Biocycles de la piste (droz/courbes_partagees.h)
namespace
{
constexpr double longueursCourbe[5] = { 4.0, 8.0, 16.0, 32.0, 64.0 };
}

void PluginProcessor::courbeAffichee (int c, droz::courbes::Courbe& out) const
{
    c = juce::jlimit (0, nbCourbes - 1, c);
    const auto n = "c" + juce::String (c + 1) + "_";
    const int f = (int) apvts.getRawParameterValue (n + "famille")->load();
    const int m = juce::jlimit (1, droz::courbes::membresParFamille, (int) apvts.getRawParameterValue (n + "forme")->load());
    {
        const juce::SpinLock::ScopedLockType sl (verrouReprises);
        if (cleRecue[(size_t) c] == f * 16 + m)
        {
            out = courbesRecues[(size_t) c];
            return;
        }
    }
    droz::courbes::generer (f, droz::courbes::membre (f, m - 1), out);
}

void PluginProcessor::timerCallback()
{
    synchroniserCourbes();
}

void PluginProcessor::synchroniserCourbes()
{
    static_assert (nbCourbes <= droz::boson::courbesPartagees);
    namespace bo = droz::boson;
    const uint64_t ms = maintenantMs();
    if (! biocyclesLie.load())
    {
        // Biocycles parti : on efface la publication (le prochain repart de « le premier ouvert gagne »)
        if (synchroActive && (ensembleCourbes == nullptr || bo::CourbesPartagees::effacer (*ensembleCourbes, ms)))
        {
            synchroCourbes->oublier();
            synchroActive = false;
        }
        return;
    }
    if (ensembleCourbes == nullptr)
        ensembleCourbes = zoneCourbes.ensemble (instance, true, ms);
    if (ensembleCourbes == nullptr || synchroCourbes == nullptr)
        return;
    synchroActive = true;
    const auto regler = [this] (const juce::String& id, float v) {
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        {
            const float n = p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (v));
            if (std::abs (p->getValue() - n) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (n);
                p->endChangeGesture();
            }
        }
    };
    const auto remplir = [this] (bo::JeuCourbes& j) {
        j.nb = juce::jlimit (1, nbCourbes, courbesVisibles.load());
        for (int c = 0; c < nbCourbes; ++c)
        {
            const auto& p = pCourbes[(size_t) c];
            auto& o = j.c[(size_t) c];
            o.cc = juce::jlimit (0, 127, (int) p.cc->load());
            o.famille = (int) p.famille->load();
            o.membre = juce::jlimit (1, droz::courbes::membresParFamille, (int) p.forme->load()) - 1;
            {
                const juce::SpinLock::ScopedLockType sl (verrouReprises);
                if (cleRecue[(size_t) c] == o.famille * 16 + o.membre + 1)
                    o.membre = -1; // une courbe dessinee ou evoluee reprise de Biocycles le reste
            }
            o.longueurNoires = (float) longueursCourbe[juce::jlimit (0, 4, (int) p.mesures->load())];
            const float base = p.base->load() / 127.0f, demi = 0.5f * p.dose->load() / 100.0f;
            o.bas = juce::jlimit (0.0f, 1.0f, base - demi);
            o.haut = juce::jlimit (0.0f, 1.0f, base + demi);
            o.muette = p.muette->load() > 0.5f ? 1 : 0;
            droz::courbes::Courbe k;
            courbeAffichee (c, k);
            bo::ecrirePoints (k, o);
            std::memset (o.nom, 0, sizeof (o.nom));
            const auto nom = apvts.state.getProperty (juce::Identifier ("c" + juce::String (c + 1) + "_nom"), {}).toString();
            nom.copyToUTF8 (o.nom, (size_t) bo::tailleNomCourbe - 1); // copie bornee (le dernier octet reste nul)
        }
    };
    const auto appliquer = [this, &regler] (const bo::JeuCourbes& j) {
        const int nb = juce::jlimit (1, nbCourbes, (int) j.nb);
        courbesVisibles = nb;
        for (int c = 0; c < nb; ++c) // les courbes cachees gardent leurs reglages
        {
            const auto& o = j.c[(size_t) c];
            const auto n = "c" + juce::String (c + 1) + "_";
            const int f = juce::jlimit (0, droz::courbes::nombreFamilles - 1, (int) o.famille);
            const int m = o.membre >= 0 ? juce::jlimit (1, droz::courbes::membresParFamille, (int) o.membre + 1)
                                        : juce::jlimit (1, droz::courbes::membresParFamille, (int) pCourbes[(size_t) c].forme->load());
            regler (n + "cc", (float) juce::jlimit (0, 127, (int) o.cc));
            regler (n + "famille", (float) f);
            regler (n + "forme", (float) m);
            int mes = 0;
            for (int k = 1; k < 5; ++k)
                if (std::abs (std::log2 (longueursCourbe[k] / std::max (0.125, (double) o.longueurNoires)))
                    < std::abs (std::log2 (longueursCourbe[mes] / std::max (0.125, (double) o.longueurNoires))))
                    mes = k;
            regler (n + "mesures", (float) mes);
            const float bas = juce::jlimit (0.0f, 1.0f, o.bas), haut = juce::jlimit (0.0f, 1.0f, o.haut);
            regler (n + "base", (float) juce::roundToInt (127.0f * 0.5f * (bas + haut)));
            regler (n + "dose", juce::jlimit (0.0f, 100.0f, 100.0f * std::abs (haut - bas)));
            regler (n + "muette", o.muette != 0 ? 1.0f : 0.0f);
            if (o.nom[0] != 0)
                apvts.state.setProperty (juce::Identifier (n + "nom"), juce::String::fromUTF8 (o.nom, (int) strnlen (o.nom, bo::tailleNomCourbe)), nullptr);
            // les points : gardes seulement s'ils different de la forme de la famille (courbe dessinee ou evoluee)
            droz::courbes::Courbe recue, forme;
            bo::lirePoints (o, recue);
            droz::courbes::generer (f, droz::courbes::membre (f, m - 1), forme);
            {
                const juce::SpinLock::ScopedLockType sl (verrouReprises);
                if (recue.taille() > 0 && ! recue.memeForme (forme))
                {
                    courbesRecues[(size_t) c] = recue;
                    cleRecue[(size_t) c] = f * 16 + m;
                }
                else
                    cleRecue[(size_t) c] = -1;
            }
            versionRecue[(size_t) c].fetch_add (1, std::memory_order_release);
        }
        courbesReprises.fetch_add (1);
    };
    synchroCourbes->pas (*ensembleCourbes, ms, remplir, appliquer);
}

//==============================================================================
// 0.12 Courbe de phrase : ecrite avec les notes, une forme par role (droz/courbe_phrase.h)
droz::phrase::Reglages PluginProcessor::reglagesPhrase (int role) noexcept
{
    namespace ph = droz::phrase;
    ph::Reglages r;
    switch ((gen::Role) juce::jlimit (0, gen::nbRoles - 1, role))
    {
        case gen::Role::sub:         r.forme = ph::Forme::ouverture; r.profondeur = 0.4f; break;
        case gen::Role::basse:       r.forme = ph::Forme::accents; r.profondeur = 0.8f; break;
        case gen::Role::acid:        r.forme = ph::Forme::accents; r.profondeur = 1.0f; r.developpement = 0.7f; break;
        case gen::Role::drone:
        case gen::Role::pad:
        case gen::Role::accords:     r.forme = ph::Forme::ouverture; r.profondeur = 0.8f; break;
        case gen::Role::arpege:
        case gen::Role::lead:
        case gen::Role::contrechant: r.forme = ph::Forme::contour; r.profondeur = 0.8f; break;
        case gen::Role::percs:       r.forme = ph::Forme::paliers; r.profondeur = 0.9f; break;
        case gen::Role::earcandy:    r.forme = ph::Forme::accents; r.profondeur = 1.0f; break;
        case gen::Role::transitions: r.forme = ph::Forme::plate; break;
    }
    return r;
}

int PluginProcessor::evenementsPhrase (const gen::Table& t, int role, droz::phrase::Evenement* out, int max) noexcept
{
    int bas = 127, haut = 0;
    for (int i = 0; i < t.nb; ++i)
        if (t.notes[(size_t) i].hauteur >= 0)
        {
            bas = std::min (bas, (int) t.notes[(size_t) i].hauteur);
            haut = std::max (haut, (int) t.notes[(size_t) i].hauteur);
        }
    const float ecart = (float) std::max (1, haut - bas);
    const bool percs = role == (int) gen::Role::percs;
    // les forces de la partie, ramenees a leur etendue : les accents ressortent meme quand tout joue a 85-95
    int fBas = 127, fHaut = 0;
    for (int i = 0; i < t.nb; ++i)
        if (t.notes[(size_t) i].hauteur >= 0)
        {
            fBas = std::min (fBas, (int) t.notes[(size_t) i].force);
            fHaut = std::max (fHaut, (int) t.notes[(size_t) i].force);
        }
    const auto poidsForce = [&] (int f) {
        return fHaut - fBas >= 4 ? 0.25f + 0.75f * (float) (f - fBas) / (float) (fHaut - fBas) : 0.7f;
    };
    int n = 0;
    for (int i = 0; i < t.nb && n < max; ++i)
    {
        const auto& no = t.notes[(size_t) i];
        if (no.hauteur < 0)
            continue;
        auto& e = out[n++];
        e.debut = no.debut;
        e.fin = no.fin;
        // percs : la longueur du coup (court = haut, comme le CC longueur)
        e.poids = percs ? 1.0f - juce::jlimit (0.0f, 1.0f, (float) (no.fin - no.debut)) : poidsForce (no.force);
        e.hauteur = ((float) no.hauteur - (float) bas) / ecart;
    }
    std::sort (out, out + n, [] (const droz::phrase::Evenement& a, const droz::phrase::Evenement& b) { return a.debut < b.debut; });
    return n;
}

void PluginProcessor::jouerPhrase (int position, double positionNoires) noexcept
{
    namespace ph = droz::phrase;
    const int cc = (int) pPhraseCc->load();
    const float dose = pPhraseDose->load() / 100.0f;
    if (cc <= 0 || dose <= 0.0f || pCourbesMuettes->load() > 0.5f || pPhraseMuette->load() > 0.5f)
    {
        derniereCcPhrase = -1;
        return;
    }
    const int role = (int) pRole->load();
    if (tableJouee.version != versionEvPhrase || role != roleEvPhrase)
    {
        nbEvPhrase = evenementsPhrase (tableJouee, role, evPhrase->data(), gen::maxNotes);
        versionEvPhrase = tableJouee.version;
        roleEvPhrase = role;
    }
    const auto r = reglagesPhrase (role);
    ph::Contexte c;
    c.position = positionNoires;
    c.periode = tableJouee.cycle > 0.0 ? tableJouee.cycle : 16.0;
    c.tour = (int) std::max (0.0, std::floor (positionNoires / c.periode));
    static constexpr int evolutions[4] = { 0, 2, 4, 8 };
    c.tailleGroupe = evolutions[juce::jlimit (0, 3, (int) pVieEvolution->load())];
    c.energie = juce::jlimit (0.0f, 1.0f, energieLien.load());
    c.respirationDebut = respirationDebut.load();
    c.respirationFin = respirationFin.load();
    c.impact = c.respirationFin >= 0.0 ? c.respirationFin : (impactJoue > -1.0e299 ? impactJoue : -1.0);
    float v;
    if (phraseDessinee.load())
    {
        const double x = std::fmod (std::max (0.0, positionNoires), c.periode) / c.periode * pointsPhrase;
        const int i0 = juce::jlimit (0, pointsPhrase - 1, (int) x), i1 = (i0 + 1) % pointsPhrase;
        const float f = (float) (x - std::floor (x));
        v = ph::moduler (phraseMain[(size_t) i0].load() * (1.0f - f) + phraseMain[(size_t) i1].load() * f, r, c);
    }
    else
        v = ph::valeur (r, c, evPhrase->data(), nbEvPhrase);
    // Interactions : la courbe se creuse sur le kick quand la partie l'evite (sidechain)
    if ((int) pRelation[0]->load() == 2)
    {
        const uint16_t m = frappesSource (0);
        ph::Evenement ev[16];
        int nb = 0;
        for (int k = 0; k < 16; ++k)
            if ((m >> k) & 1u)
                ev[nb++] = { k * 0.25, k * 0.25 + 0.5, 1.0f, 0.5f };
        ph::Reglages rc;
        rc.forme = ph::Forme::creux;
        rc.profondeur = 0.6f;
        ph::Contexte cb;
        cb.position = positionNoires;
        cb.periode = 4.0;
        v *= ph::forme (rc, cb, ev, nb);
    }
    const int val = ph::versCc (juce::jlimit (0.0f, 1.0f, v + decalagePhrase), (int) pPhraseBase->load(), dose);
    if (val != derniereCcPhrase)
    {
        sortie.addEvent (juce::MidiMessage::controllerEvent ((int) pCanal->load(), juce::jlimit (1, 127, cc), val), position);
        derniereCcPhrase = val;
    }
}

//==============================================================================
// Des : chaque groupe a ses plages sures ; petite dose = on bouge autour de la valeur actuelle, grande = on tire dans
// toute la plage. Deterministe (graine + compteur) : meme suite de des, meme resultat.
void PluginProcessor::lancerDe (Groupe g, bool grand) noexcept
{
    desDemandes.fetch_or ((1u << (int) g) | (grand ? 0x100u : 0u));
}

void PluginProcessor::gesteDeveloppement (int geste)
{
    const auto valeur = [this] (const char* id) {
        auto* p = apvts.getParameter (id);
        return p != nullptr ? p->convertFrom0to1 (p->getValue()) : 0.0f;
    };
    const auto regler = [this] (const char* id, float v) {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (v)));
            p->endChangeGesture();
        }
    };
    const auto decaler = [&] (const char* id, float d) { regler (id, valeur (id) + d); };
    droz::courbes::Hasard h ((uint32_t) (graine.load() ^ (graine.load() >> 32)) + 104729u * ++compteurGestes); // le sien : compteurDes est au fil de travail
    const auto role = (gen::Role) juce::jlimit (0, gen::nbRoles - 1, (int) pRole->load());
    switch (geste)
    {
        case 1: // Developper : un cran plus haut, et l'idee evolue
            decaler ("energie_decalage", 15.0f);
            decaler ("vie", 10.0f);
            decaler ("mel_ornements", 10.0f);
            demander (Geste::muter);
            break;
        case 2: // Contraster : un autre jeu du role, l'autre registre, l'energie de l'autre cote
        {
            const int n = (int) gen::jeux (role).size();
            const int actuel = juce::roundToInt (valeur ("jeu"));
            if (n > 1)
                regler ("jeu", (float) ((actuel + 1 + (int) (h.suivant() * (float) (n - 1))) % n));
            const float oct = valeur ("octave");
            regler ("octave", std::abs (oct) > 0.5f ? 0.0f : (h.suivant() < 0.5f ? -1.0f : 1.0f));
            const float d = valeur ("energie_decalage");
            regler ("energie_decalage", std::abs (d) < 5.0f ? (h.suivant() < 0.5f ? -20.0f : 20.0f) : -d);
            break;
        }
        case 3: // Depouiller : l'essentiel seulement (moins d'energie, plus de silences, moins de vie)
            decaler ("energie_decalage", -25.0f);
            decaler ("vie", -15.0f);
            decaler ("vie_silences", 25.0f);
            demander (Geste::muter);
            break;
        default: break;
    }
}

void PluginProcessor::appliquerDes (uint32_t demandes)
{
    if ((demandes & 0xffu) == 0u)
        return;
    const bool grand = (demandes & 0x100u) != 0u;
    const bool tout = (demandes & (1u << (int) Groupe::tout)) != 0u;
    const auto veut = [&] (Groupe g) { return tout || (demandes & (1u << (int) g)) != 0u; };
    droz::courbes::Hasard h ((uint32_t) (graine.load() ^ (graine.load() >> 32)) + 7919u * ++compteurDes);
    const auto tirer = [&] (const juce::String& id, float lo, float hi, float pasPetit)
    {
        auto* p = apvts.getParameter (id);
        if (p == nullptr)
            return;
        const float actuel = p->convertFrom0to1 (p->getValue());
        float v = grand ? lo + h.suivant() * (hi - lo) : actuel + (h.suivant() * 2.0f - 1.0f) * pasPetit;
        v = juce::jlimit (lo, hi, v);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    const auto role = (gen::Role) juce::jlimit (0, gen::nbRoles - 1, (int) pRole->load());
    if (veut (Groupe::rythme))
        tirer ("jeu", 0.0f, (float) (gen::jeux (role).size() - 1), 2.0f);
    if (veut (Groupe::hauteurs))
    {
        pousserHistorique();
        if (grand)
        {
            graine = gen::hacher (graine.load() + 0x9E37ull + compteurDes);
            mutation = 0;
        }
        else
            mutation = mutation.load() + 1;
        if (grand)
            tirer ("octave", -1.0f, 1.0f, 0.0f);
    }
    if (veut (Groupe::timbre))
        for (int c = 0; c < courbesVisibles.load(); ++c)
        {
            const auto n = "c" + juce::String (c + 1) + "_";
            if (grand)
                tirer (n + "famille", 0.0f, (float) (droz::courbes::nombreFamilles - 1), 0.0f);
            tirer (n + "forme", 1.0f, (float) droz::courbes::membresParFamille, grand ? 0.0f : 1.5f);
            tirer (n + "base", 24.0f, 104.0f, 10.0f);
            tirer (n + "dose", 10.0f, 70.0f, 10.0f);
        }
    if (veut (Groupe::vie))
        tirer ("vie", 5.0f, 80.0f, 12.0f);
}

//==============================================================================
uint64_t PluginProcessor::cleIdeeFixe() const noexcept
{
    uint64_t k = 0x84222325CBF29CE4ull;
    k = mel (k, (int) pRole->load());
    k = mel (k, graine.load());
    k = mel (k, mutation.load());
    const auto rg = reglagesRole();
    return cleReglages (k, rg);
}

gen::ReglagesRole PluginProcessor::reglagesRole() const noexcept
{
    gen::ReglagesRole r;
    const auto i = [] (std::atomic<float>* p) { return (int) p->load(); };
    r.subdivision = i (pSubdivision);
    r.approche = i (pApproche);
    r.voix = i (pNappeVoix) > 0 ? i (pNappeVoix) + 2 : 0;
    r.ouverture = i (pNappeOuverture);
    r.rejeu = i (pNappeRejeu);
    r.place = i (pNappePlace);
    r.reponseMax = reponseAvant.load() ? 8 : 4;
    r.quatreSons = i (pAccSons) == 1;
    r.avecBasse = pAccBasse->load() > 0.5f;
    r.arpVitesse = i (pArpVitesse);
    r.arpOctaves = i (pArpOctaves);
    r.arpGate = pArpGate->load() / 100.0f;
    r.arpRedemarrage = i (pArpRedemarrage);
    r.melForme = i (pMelForme);
    static constexpr int phrases[5] = { 0, 1, 2, 4, 8 };
    r.melPhrase = phrases[juce::jlimit (0, 4, i (pMelPhrase))];
    r.melAmbitus = i (pMelAmbitus);
    r.melOrnements = pMelOrnements->load() / 100.0f;
    r.melPassage = pMelPassage->load() / 100.0f;
    r.melLiees = pMelLiees->load() > 0.5f;
    r.contrePlace = i (pContrePlace);
    r.contreContraire = pContreContraire->load() / 100.0f;
    r.acidSilences = pAcidSilences->load() / 100.0f;
    r.acidSlides = pAcidSlides->load() / 100.0f;
    r.acidAccents = pAcidAccents->load() / 100.0f;
    r.acidLongueur = i (pAcidLongueur);
    r.percCouleur = i (pPercCouleur);
    r.percEvite = pPercEvite->load() > 0.5f;
    r.rarete = pRarete->load() / 100.0f;
    r.transFins = pTransFins->load() > 0.5f;
    r.planPhrase = i (pPlanPhrase);
    r.liaisons = pLiaisons->load() / 100.0f;
    return r;
}

gen::ReglagesVie PluginProcessor::reglagesVie() const noexcept
{
    gen::ReglagesVie v;
    v.silences = pVieSilences->load() / 100.0f;
    v.ornements = pVieOrnements->load() / 100.0f;
    v.tonales = pVieTonales->load() / 100.0f;
    v.rythme = pVieRythme->load() / 100.0f;
    v.velocite = pVieVelocite->load() / 100.0f;
    v.humain = pVieHumain->load() / 100.0f;
    v.longueur = pVieLongueur->load() / 100.0f;
    static constexpr int evolutions[4] = { 0, 2, 4, 8 };
    v.evolution = evolutions[juce::jlimit (0, 3, (int) pVieEvolution->load())];
    v.memoire = pVieMemoire->load() / 100.0f;
    return v;
}

//==============================================================================
void PluginProcessor::composerMaintenant()
{
    travailler();
}

// 0.9 (21/12, Zomban) : la clave du morceau. Le Drum Sequencer (ou Cosmogony) publie ses accents forts ; la basse, le
// sub, l'arpege, l'acid et les percs synthe s'y appuient. Dose 0 a 1 : jusqu'a 50 % on dose la velocite (notes sur un
// accent plus fortes, les autres un peu plus douces) ; au-dela, les notes de basse et de sub voisines d'un accent libre
// viennent s'y poser. Deterministe : meme table, meme clave, meme resultat.
namespace
{
bool roleSuitClave (gen::Role r) noexcept
{
    // 0.10 : tous les roles (Interactions), sauf l'ear candy et les transitions qui ont leur propre placement
    return r != gen::Role::earcandy && r != gen::Role::transitions;
}

void appliquerClave (gen::Table& t, uint32_t cycle, const droz::boson::Clave& k, float dose, gen::Role role) noexcept
{
    if (k.vide() || k.pas == 0 || dose <= 0.0f || t.nb <= 0 || t.cycle <= 0.0)
        return;
    const double pasNoires = k.noiresParMesure / (double) k.pas;
    if (! (pasNoires > 1.0e-4))
        return;
    const double debutCycle = (double) cycle * t.cycle;
    const auto pasDe = [&] (double noires) { return (noires + debutCycle - k.origineNoires) / pasNoires; };
    const float velo = juce::jmin (1.0f, dose * 2.0f);
    const float attire = juce::jlimit (0.0f, 1.0f, dose * 2.0f - 1.0f);
    const bool grave = role == gen::Role::sub || role == gen::Role::basse || role == gen::Role::acid;
    bool deplace = false;
    for (int i = 0; i < t.nb; ++i)
    {
        auto& n = t.notes[(size_t) i];
        if (n.hauteur < 0)
            continue;
        double s = pasDe (n.debut);
        int64_t r = (int64_t) std::llround (s);
        bool surPas = std::abs (s - (double) r) < 0.12;
        // Attraction : une note de basse a un pas d'un accent libre s'y pose (selon la dose, note par note)
        if (grave && attire > 0.0f && ! (surPas && k.accent (r)))
        {
            const uint32_t h = (uint32_t) (gen::hacher ((uint64_t) i * 0x9E3779B97F4A7C15ull + (uint64_t) cycle) >> 40);
            if ((float) (h & 0xffff) / 65535.0f < attire)
                for (const int64_t c : { r, r - 1, r + 1 })
                {
                    if (! k.accent (c) || std::abs (s - (double) c) > 1.05)
                        continue;
                    const double cible = (double) c * pasNoires + k.origineNoires - debutCycle;
                    if (cible < 0.0 || cible >= t.cycle)
                        continue;
                    bool libre = true;
                    for (int j = 0; j < t.nb && libre; ++j)
                        libre = j == i || std::abs (t.notes[(size_t) j].debut - cible) > 1.0e-3;
                    if (! libre)
                        continue;
                    const double duree = n.fin - n.debut;
                    n.debut = cible;
                    n.fin = cible + duree;
                    s = (double) c;
                    r = c;
                    surPas = true;
                    deplace = true;
                    break;
                }
        }
        if (! surPas)
            continue;
        const int f = (int) n.force;
        const int nf = k.accent (r) ? f + (int) std::lround (28.0f * velo) : f - (int) std::lround (14.0f * velo);
        n.force = (uint8_t) juce::jlimit (12, 127, nf);
    }
    if (deplace)
        std::stable_sort (t.notes.begin(), t.notes.begin() + t.nb, [] (const gen::Note& a, const gen::Note& b) { return a.debut < b.debut; });
}

// 0.10 Interactions (Zomban 22/12) : face a une source (kick, snare, hats, un autre Orbiter), le role Suit (joue avec ses
// frappes : plus fort dessus, plus doux et plus rare ailleurs) ou Evite (laisse la place : les notes qui tombent sur une
// frappe partent, une note longue part juste apres). frappes = la derniere mesure de la source, bit = double-croche,
// rejouee a chaque mesure. Dose 0 a 1. Deterministe (hachage de la note, du tour et de la source).
void appliquerSource (gen::Table& t, uint32_t cycle, uint16_t frappes, int relation, float dose, int source) noexcept
{
    if (frappes == 0 || relation == 0 || dose <= 0.0f || t.nb <= 0)
        return;
    const auto hasard = [&] (int i) {
        const uint64_t h = gen::hacher ((uint64_t) i * 0x9E3779B97F4A7C15ull + (uint64_t) cycle * 0x632BE59BD9B4E019ull + (uint64_t) source * 0x94D049BB133111EBull);
        return (float) ((h >> 40) & 0xffff) / 65535.0f;
    };
    int ecrit = 0;
    for (int i = 0; i < t.nb; ++i)
    {
        auto n = t.notes[(size_t) i];
        bool garder = true;
        if (n.hauteur >= 0)
        {
            const double m = std::fmod (std::max (0.0, n.debut), 4.0) * 4.0;
            const auto pas = (int) std::lround (m) % 16;
            const bool surPas = std::abs (m - std::round (m)) < 0.25;
            const bool frappe = surPas && ((frappes >> pas) & 1u) != 0;
            if (relation == 1)
            {
                if (frappe)
                    n.force = (uint8_t) juce::jlimit (1, 127, (int) n.force + (int) std::lround (24.0f * dose));
                else
                {
                    n.force = (uint8_t) juce::jlimit (12, 127, (int) n.force - (int) std::lround (12.0f * dose));
                    garder = hasard (i) >= 0.5f * dose; // la moitie des notes hors frappe partent a 100 %
                }
            }
            else if (frappe && hasard (i) < dose)
            {
                // Evite : une note longue part une double-croche apres la frappe, une courte laisse la place
                if (n.fin - n.debut > 0.5 + 1.0e-9)
                    n.debut += 0.25;
                else
                    garder = false;
            }
        }
        if (garder)
            t.notes[(size_t) ecrit++] = n;
    }
    t.nb = ecrit;
}
} // namespace

void PluginProcessor::travailler()
{
    static juce::CriticalSection verrouAtelier;
    const juce::ScopedLock sl (verrouAtelier);


    // 0.16 : Developper, Contraster, Depouiller demandes par note (59-61)
    if (const uint32_t gn = gestesNotes.exchange (0); gn != 0u)
        for (int k = 1; k <= 3; ++k)
            if ((gn & (1u << k)) != 0u)
                gesteDeveloppement (k);

    // Gestes
    const uint32_t g = gestes.exchange (0);
    if (g & (1u << (int) Geste::regenerer))
    {
        pousserHistorique();
        graine = gen::hacher (graine.load() + 0x9E37ull);
        mutation = 0;
    }
    if (carteChoisie.exchange (false)) // 0.14 : une carte du selecteur d'idees
    {
        pousserHistorique();
        graine = carteGraine.load();
        mutation = carteMutation.load();
    }
    if (g & (1u << (int) Geste::muter))
    {
        pousserHistorique();
        mutation = mutation.load() + 1;
    }
    if (g & (1u << (int) Geste::grille))
        graineGrille = gen::hacher (graineGrille.load() + 0x51ull);
    if ((g & (1u << (int) Geste::revenir)) && ! historique.empty())
    {
        graine = historique.back().first;
        mutation = historique.back().second;
        historique.pop_back();
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        if (! apercusHistorique.empty())
            apercusHistorique.pop_back();
    }
    // 0.10 : clic sur une vignette de la bande « Avant » : on revient a cette idee (les plus recentes partent)
    if (const int k = revenirIndex.exchange (-1); k >= 0 && k < (int) historique.size())
    {
        graine = historique[(size_t) k].first;
        mutation = historique[(size_t) k].second;
        historique.resize ((size_t) k);
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        apercusHistorique.resize (juce::jmin (apercusHistorique.size(), (size_t) k));
    }
    while (historique.size() > 8)
    {
        historique.erase (historique.begin());
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        if (! apercusHistorique.empty())
            apercusHistorique.erase (apercusHistorique.begin());
    }
    if (g & (1u << (int) Geste::garder))
    {
        const int c = galaxie.load() * nbCasesMemoire + juce::jlimit (0, nbCasesMemoire - 1, caseChoisie.load());
        garderDans (c);
        caseJouee = c;
        const juce::SpinLock::ScopedLockType lm (verrouVue);
        message = juce::String::fromUTF8 ("Gardé dans la case ") + juce::String (c % nbCasesMemoire + 1);
    }
    if (const int c = gardeDemande.exchange (-1); c >= 0)
        garderDans (c);
    appliquerDes (desDemandes.exchange (0));
    bool rappel = false;
    double bordRappel = -1.0;
    int caseRappel = -1;
    if (const int c = rappelDemande.exchange (-1); c >= 0)
    {
        Memoire m;
        if (lireMemoire (c, m))
        {
            rappelEnCours = true;
            appliquerMemoire (m);
            rappel = true;
            bordRappel = rappelPosition.load();
            caseRappel = c;
        }
    }

    const auto role = (gen::Role) juce::jlimit (0, gen::nbRoles - 1, (int) pRole->load());
    const int jeu = (int) pJeu->load() % std::max<int> (1, (int) gen::jeux (role).size());
    const auto moteur = (gen::Moteur) (int) pMoteur->load();
    const auto style = (gen::Style) juce::jlimit (0, gen::nbStyles - 1, (int) pStyle->load());

    // Boson
    droz::boson::Etat etat {};
    droz::boson::Jeu jeuBoson {};
    const bool vivant = boson.meneurVivant (maintenantMs()) && boson.lire (etat);
    quantifCosmogony.store (vivant && etat.quantif < (uint8_t) droz::gestes::Quand::nb ? etat.quantif : (uint8_t) 0);
    // Grille autonome : Orbiter ecrit sa grille (generateur de progressions de Compost) ; les macros de Cosmogony
    // (energie, drops, arc, style, snapshots) restent suivies si la case est cochee.
    const bool autonome = pGrilleSource->load() > 0.5f;
    const bool macros = ! autonome || pGrilleMacros->load() > 0.5f;
    ignorerMacros = ! macros;
    autonomeVue = autonome;
    if (autonome)
    {
        gen::DemandeGrille dg;
        dg.style = (int) pGrilleStyle->load();
        dg.tonique = (int) pGrilleTonique->load();
        dg.rangGamme = (int) pGrilleGamme->load();
        dg.mesures = (int) pGrilleMesures->load();
        dg.septiemes = pGrille7e->load() > 0.5f;
        dg.surprise = pGrilleSurprise->load() / 100.0f;
        dg.graine = graineGrille.load();
        uint64_t kg = 0xCBF29CE484222325ull;
        kg = mel (kg, dg.style);
        kg = mel (kg, dg.tonique);
        kg = mel (kg, dg.rangGamme);
        kg = mel (kg, dg.mesures);
        kg = mel (kg, dg.septiemes);
        kg = mel (kg, dg.surprise);
        kg = mel (kg, dg.graine);
        // Grille de la bibliotheque (Presets.cpp) : elle joue tant que Generer n'a pas tire une nouvelle grille ;
        // la tonique et la gamme d'Orbiter s'y appliquent (elle est en degres).
        bool imposee = false;
        std::vector<droz::boson::Accord> copie;
        {
            const juce::ScopedLock li (verrouIdee);
            if (grilleImposeeNeuve)
            {
                grilleImposeeNeuve = false;
                grilleImposeeActive = true;
                graineImposee = dg.graine;
                cleGrille = 0;
            }
            if (grilleImposeeActive && dg.graine != graineImposee)
                grilleImposeeActive = false;
            imposee = grilleImposeeActive;
            if (imposee)
                copie = grilleImposee;
        }
        if (imposee)
        {
            uint64_t ki = 0x9E3779B97F4A7C15ull;
            ki = mel (ki, dg.tonique);
            ki = mel (ki, dg.rangGamme);
            ki = fnv (ki, copie.data(), copie.size() * sizeof (droz::boson::Accord));
            if (ki != cleGrille)
            {
                auto e = std::make_unique<droz::boson::Etat>();
                auto jg = std::make_unique<droz::boson::Jeu>();
                e->tonique = (int8_t) dg.tonique;
                e->nbPas = (uint8_t) std::min<size_t> (copie.size(), (size_t) droz::boson::maxPas);
                for (size_t i = 0; i < e->nbPas; ++i)
                    e->grille[i] = copie[i];
                jg->numero = 1;
                jg->gamme = (uint8_t) juce::jlimit (0, droz::boson::nbGammes - 1, dg.rangGamme);
                grilleAutonome = gen::harmonieDe (*e, jg.get());
                grilleAutonome.deCosmogony = false;
                cleGrille = ki;
            }
        }
        else if (kg != cleGrille)
        {
            gen::Harmonie hg;
            std::string erreur;
            bool ok = false;
            {
                const gen::LocaleC localeC;
                ok = gen::genererGrille (gen::base(), dg, hg, erreur);
            }
            if (ok)
                grilleAutonome = hg;
            else
            {
                grilleAutonome = gen::harmonieLocale (dg.tonique, dg.rangGamme);
                const juce::SpinLock::ScopedLockType lm (verrouVue);
                message = juce::String::fromUTF8 (erreur.c_str());
            }
            cleGrille = kg;
        }
    }
    const bool relie = vivant && macros;
    const bool jeuOk = relie && bosonJeu.lire (jeuBoson);
    const gen::Harmonie harmonieGrille = autonome ? grilleAutonome
                                                  : (relie ? gen::harmonieDe (etat, jeuOk ? &jeuBoson : nullptr) : gen::harmonieLocale());
    // 0.22 : en « Suit Cosmogony », Mes- / Mes+ donnent a la phrase sa propre longueur (la grille ne bouge pas)
    gen::Harmonie harmonie = harmonieGrille, harmonieCompo = harmonieGrille;
    {
        const int voulue = autonome ? 0 : (int) pPhraseMesures->load();
        phraseMesuresJouee = gen::etendrePhrase (harmonieGrille, voulue, harmonieCompo, harmonie) ? voulue : 0;
        grilleMesuresVue = std::max (1, (int) std::lround (harmonieGrille.cycle / 4.0));
    }
    int bus = (int) pBus->load();
    bus = bus <= 0 ? gen::busDefaut (role) : bus - 1;
    const int source = (int) pEnergieSource->load();
    float energie = pEnergieFixe->load() / 100.0f;
    if (relie && source == 0)
        energie = etat.energieBus[(size_t) juce::jlimit (0, droz::boson::nbBus - 1, bus)];
    else if (relie && source == 1)
        energie = etat.energie;
    energie = juce::jlimit (0.0f, 1.0f, energie + pEnergieDecalage->load() / 100.0f); // 0.16 : Developper, Depouiller
    const auto drop = relie ? etat.drop : droz::boson::PhaseDrop::aucun;
    // 0.5 : ce que le Biocycles de la piste suit
    energieLien = energie;
    dropLien = (int) drop;
    impactLien = drop != droz::boson::PhaseDrop::aucun ? etat.mesureImpact : -1.0;
    // 0.9.1 (Zomban 22/12) : avant, la respiration vidait la table, qui basculait a la mesure suivante (= la mesure de
    // l'impact) : Orbiter se taisait une mesure APRES le drop. Maintenant : le silence est une fenetre jouee a la note pres,
    // et la table de l'impact est preparee pendant la derniere mesure de la montee pour basculer pile sur l'impact.
    double bordImpact = -1.0;
    auto dropTable = drop;
    if ((drop == droz::boson::PhaseDrop::montee || drop == droz::boson::PhaseDrop::respiration) && etat.mesureImpact > 0.0)
    {
        static constexpr double durees[] = { 0.0, 0.5, 1.0, 2.0, 4.0 };
        const double d = durees[std::min<int> (4, etat.respiration)];
        respirationDebut = d > 0.0 ? etat.mesureImpact - d : -1.0;
        respirationFin = d > 0.0 ? etat.mesureImpact : -1.0;
        if (drop == droz::boson::PhaseDrop::respiration || etat.positionNoires >= etat.mesureImpact - 4.0)
        {
            dropTable = droz::boson::PhaseDrop::impact;
            bordImpact = etat.mesureImpact;
        }
    }
    else if (drop != droz::boson::PhaseDrop::impact)
    {
        respirationDebut = -1.0;
        respirationFin = -1.0;
    }
    const int styleCompost = jeuOk && jeuBoson.styleCompost != droz::boson::aucunRang ? (int) jeuBoson.styleCompost : -1;
    // Style : celui choisi ici ; sinon (Suit Cosmogony) le style du live publie par Cosmogony, traduit
    gen::Style styleJoue = style;
    if (styleJoue == gen::Style::suit && jeuOk)
        styleJoue = styleDuLive (droz::boson::styleGeneral (jeuBoson));
    arcVue = jeuOk ? jeuBoson.arcMesures : 0.0f;
    arcPhaseVue = jeuOk ? jeuBoson.arcPhase : 0.0f;
    styleVue = (int) styleJoue;

    // Idee : recomposee seulement si ce qui l'ecrit change (une nouvelle grille la re-realise, sans la recomposer)
    cycleLien = (float) harmonieGrille.cycle;
    const int mesures = std::max (1, (int) std::ceil (harmonieCompo.cycle / 4.0 - 1.0e-9));
    uint64_t k = 0xCBF29CE484222325ull;
    k = mel (k, (int) role);
    k = mel (k, jeu);
    k = mel (k, (int) moteur);
    k = mel (k, (int) styleJoue);
    k = mel (k, styleCompost);
    k = mel (k, graine.load());
    k = mel (k, mutation.load());
    k = mel (k, mesures);
    const auto rg = reglagesRole();
    k = cleReglages (k, rg);
    if (autonome)
        k = mel (k, cleGrille); // une nouvelle grille autonome reecrit l'idee (son mode et ses accords ont change)
    bool ideeNeuve = false;
    // Phrase chargee depuis la bibliotheque (Presets.cpp) : elle remplace l'idee composee, tant que le role, la graine
    // et les reglages du role restent ceux du chargement (Regenerer, Muter ou un autre role reviennent au moteur)
    {
        const juce::ScopedLock li (verrouIdee);
        const uint64_t kf = cleIdeeFixe();
        if (ideeFixeNeuve)
        {
            idee = ideeFixe;
            ideeFixeNeuve = false;
            ideeFixeActive = true;
            cleFixe = kf;
            cleIdee = k;
            ideeNeuve = true;
        }
        else if (ideeFixeActive && kf != cleFixe)
            ideeFixeActive = false;
    }
    if (! ideeFixeActive && k != cleIdee)
    {
        cleIdee = k;
        gen::Demande d;
        d.role = role;
        d.jeu = jeu;
        d.style = styleJoue;
        d.styleCosmogony = styleCompost;
        const bool poly = ! gen::monophonique (role);
        d.graine = (poly && mutation.load() > 0) ? gen::hacher (graine.load() ^ mutation.load()) : graine.load();
        d.harmonie = harmonieCompo;
        d.reglages = rg;
        // 0.19 : la basse prend la sous-division du style quand son reglage est « selon le jeu » (psytrance : roulante)
        if (role == gen::Role::basse && d.reglages.subdivision == 0)
            d.reglages.subdivision = gen::profilStyle (styleJoue).subdivisionBasse;
        gen::Idee nouvelle;
        {
            const gen::LocaleC localeC;
            nouvelle = gen::composer (gen::base(), d);
        }
        if (nouvelle)
        {
            if (! poly && (moteur == gen::Moteur::markov || mutation.load() > 0))
                gen::markov (nouvelle, gen::hacher (graine.load() + 31ull * mutation.load()));
            idee = std::move (nouvelle);
            { const juce::SpinLock::ScopedLockType lm (verrouVue); message = {}; }
            ideeNeuve = true;
        }
        else
            { const juce::SpinLock::ScopedLockType lm (verrouVue); message = juce::String::fromUTF8 (nouvelle.erreur.c_str()); }
    }

    if (ideeNeuve)
    {
        const juce::ScopedLock li (verrouIdee);
        ideeVue = idee;
    }
    calculerApercus (role, harmonieCompo);

    gen::Jeu j;
    j.role = role;
    j.vie = pVie->load() / 100.0f;
    j.octave = (int) pOctave->load();
    j.energie = energie;
    j.drop = dropTable;
    j.graine = graine.load();
    j.style = styleJoue;
    // 0.10 : le kick a dose pleine sur sub, basse et percs garde son jeu d'origine (Interprete.h) ; sinon Interactions
    const bool kickModeRole = (role == gen::Role::sub || role == gen::Role::basse || role == gen::Role::percs) && pKickDose->load() >= 99.5f;
    j.kick = kickModeRole ? (int) pKick->load() : 0;
    j.kicks = kicksDerniere.load();
    j.detail = reglagesVie();
    j.glide = pGlide->load() > 0.5f && (role == gen::Role::sub || role == gen::Role::basse || role == gen::Role::lead || role == gen::Role::contrechant);
    j.rarete = rg.rarete;
    j.autres = role == gen::Role::earcandy ? placesPrises() : (uint16_t) 0; // seulement l'ear candy en depend

    uint64_t contenu = cleHarmonie (harmonie);
    contenu = mel (contenu, cleIdee);
    contenu = mel (contenu, j.vie);
    contenu = mel (contenu, j.octave);
    contenu = mel (contenu, gen::palier (energie));
    contenu = mel (contenu, (int) dropTable);
    contenu = mel (contenu, j.kick);
    contenu = mel (contenu, (int) j.style);
    contenu = mel (contenu, j.kicks);
    contenu = fnv (contenu, &j.detail, sizeof (j.detail));
    contenu = mel (contenu, j.glide);
    contenu = mel (contenu, j.autres);
    contenu = mel (contenu, j.rarete);
    const bool seulementGamme = pianoGamme.load() && harmonie.masque != 0; // 21/12 : mode Gamme = notes de la gamme
    contenu = mel (contenu, seulementGamme);
    // 0.9 : la clave du morceau (son numero change a chaque nouvelle clave ; la dose aussi refait la table)
    droz::boson::Clave clave;
    const float doseClave = pClave->load() / 100.0f;
    const bool avecClave = roleSuitClave (role) && doseClave > 0.0f && (int) pClaveRel->load() != 0
                           && claves.claveDuMorceau (clave, maintenantMs());
    claveSuivie = avecClave;
    contenu = mel (contenu, avecClave ? clave.numero + 1u : 0u);
    contenu = mel (contenu, avecClave ? doseClave : 0.0f);
    // 0.10 Interactions : la derniere mesure de chaque source (vieille de plus d'une mesure : la source s'est tue)
    {
        static char nom[droz::boson::tailleNomPiste];
        for (int o = 0; o < 2; ++o)
        {
            const auto p = pisteSuivie (o);
            uint32_t qui = 0;
            if (p.isNotEmpty())
            {
                uint64_t trouves[4] {};
                juce::zeromem (nom, sizeof (nom));
                p.copyToUTF8 (nom, sizeof (nom) - 1);
                const int nb = pistes.chercher (droz::boson::Source::orbiter, nom, trouves, 4);
                for (int x = 0; x < nb && qui == 0; ++x)
                    if ((trouves[x] & 0xffffffffffffull) != (instance & 0xffffffffffffull))
                        qui = (uint32_t) (trouves[x] & 0xffffffull);
            }
            orbiterSuivi[(size_t) o] = qui;
        }
    }
    const auto mesureHote = (int64_t) std::floor (positionVue.load() / 4.0);
    std::array<uint16_t, nbSources> frappes {};
    std::array<int, nbSources> relations {};
    std::array<float, nbSources> doses {};
    for (int k = 0; k < nbSources; ++k)
    {
        const auto mk = mesureSources[(size_t) k].load();
        frappes[(size_t) k] = (mk >= 0 && mesureHote - mk <= 1) ? sourcesDerniere[(size_t) k].load() : (uint16_t) 0;
        relations[(size_t) k] = (int) pRelation[(size_t) k]->load();
        // 0.11 (Zomban : « les dosages d'interaction sont inutiles ») : la relation suffit. Évite laisse toute la place,
        // Suit joue avec la source sans la recopier. Les parametres *_dose restent (projets), sans effet ici.
        doses[(size_t) k] = relations[(size_t) k] == 2 ? 1.0f : 0.6f;
        if (k == 0 && kickModeRole)
            relations[0] = 0; // deja joue par l'interpretation
        contenu = mel (contenu, frappes[(size_t) k]);
        contenu = mel (contenu, relations[(size_t) k]);
        contenu = mel (contenu, relations[(size_t) k] != 0 ? doses[(size_t) k] : 0.0f);
    }
    const int relationClave = (int) pClaveRel->load();
    contenu = mel (contenu, relationClave);
    const uint32_t cycleAudio = cycleCourant.load();
    // 0.13 : la nappe evite le lead. Hors de la cle : les notes du lead changent a chaque tour, elles ne doivent pas
    // faire basculer la nappe en cours, seulement servir au tour suivant (relu pendant sa derniere mesure).
    const bool eviteLead = role == gen::Role::pad && pNappeEvite->load() > 0.5f && ! ideeFixeActive;
    contenu = mel (contenu, eviteLead);
    if (eviteLead)
        chercherMelodiques();
    const bool change = contenu != cleTable || ideeNeuve || rappel;
    static thread_local gen::Table calcul; // grosse table : pas sur la pile
    const bool relire = eviteLead && ! change && ! (tableChange && versionJouee.load() != tablePubliee.version) && rafraichiPour != (int64_t) cycleAudio + 1
                        && positionVue.load() >= tablePubliee.cycle - 4.0 && tablePubliee.cycle > 4.0;
    if (relire)
        rafraichiPour = (int64_t) cycleAudio + 1;
    if (change || relire || cycleTablePubliee != cycleAudio + 1u)
    {
        const uint32_t pour = change ? cycleAudio : cycleAudio + 1u;
        gen::interpreter (idee, harmonie, j, pour, calcul);
        if (avecClave && relationClave == 1)
            appliquerClave (calcul, pour, clave, doseClave, role);
        if (avecClave && relationClave == 2)
        {
            // Evite la clave : on joue dans ses trous
            uint16_t m = 0;
            const double pasN = clave.noiresParMesure / (double) juce::jmax (1, (int) clave.pas);
            for (int s16 = 0; s16 < 16; ++s16)
            {
                const double tN = (double) pour * calcul.cycle + s16 * 0.25;
                const auto r = (int64_t) std::llround ((tN - clave.origineNoires) / pasN);
                if (std::abs ((tN - clave.origineNoires) / pasN - (double) r) < 0.2 && clave.accent (r))
                    m = (uint16_t) (m | (1u << s16));
            }
            appliquerSource (calcul, pour, m, 2, doseClave, 9);
        }
        for (int k = 0; k < nbSources; ++k)
            appliquerSource (calcul, pour, frappes[(size_t) k], relations[(size_t) k], doses[(size_t) k], k);
        if (seulementGamme)
            gen::rangerDansLaGamme (calcul, harmonie);
        if (eviteLead)
            eviterMelodie (calcul, pour);
        calcul.version = ++versionTable;
        {
            const juce::SpinLock::ScopedLockType l (verrouTable);
            tablePubliee = calcul;
            tableRecente = (tableRecente + 1) % (int) tablesRecentes->size();
            (*tablesRecentes)[(size_t) tableRecente] = calcul;
            tableChange = change;
            tableBord = rappel ? bordRappel : (change && bordImpact > 0.0 ? bordImpact : -1.0);
            tablePc = rappel;
            tableCase = caseRappel;
            cycleTablePubliee = change ? cycleAudio + 1u : pour; // une fois le changement pris, on prepare le suivant
        }
        cleTable = contenu;
    }
    if (rappel)
        rappelEnCours = false; // la table de la memoire est publiee : le Program Change part avec sa bascule

    // Transitions : la montee et l'impact du drop annonce par Cosmogony, ecrits une fois par drop, joues a sa date
    {
        const bool dropAnnonce = role == gen::Role::transitions && relie
                                 && (drop == droz::boson::PhaseDrop::montee || drop == droz::boson::PhaseDrop::respiration);
        uint64_t kd = 0x9E37ull;
        if (dropAnnonce)
        {
            kd = mel (kd, etat.mesureImpact);
            kd = mel (kd, (int) etat.monteeMesures);
            kd = mel (kd, (int) etat.intensite);
            kd = mel (kd, jeu);
        }
        // un drop annule avant son impact : la table se vide ; apres l'impact, elle finit de jouer (bruit descendant)
        const bool annule = ! dropAnnonce && role == gen::Role::transitions && relie && drop == droz::boson::PhaseDrop::aucun
                            && etat.positionNoires < impactPublie - 0.5;
        if ((dropAnnonce && kd != cleDrop) || annule || (role != gen::Role::transitions && impactPublie > -1.0e299))
        {
            static thread_local gen::Table calculDrop;
            calculDrop.nb = 0;
            calculDrop.cycle = 0.0;
            double impact = -1.0e300;
            if (dropAnnonce)
            {
                const auto notes = gen::composerDrop (jeu, etat.monteeMesures, etat.intensite);
                for (const auto& x : notes)
                    if (calculDrop.nb < gen::maxNotes)
                        calculDrop.notes[(size_t) calculDrop.nb++] = x;
                impact = etat.mesureImpact;
            }
            calculDrop.version = ++versionTable;
            {
                const juce::SpinLock::ScopedLockType l (verrouTable);
                tableDropPubliee = calculDrop;
                impactPublie = impact;
            }
            cleDrop = dropAnnonce ? kd : 0;
        }
    }

    {
        const juce::SpinLock::ScopedLockType l (verrouVue);
        harmonieVue = harmonie;
    }
    relieVue = relie;
    palierVue = gen::palier (energie);
}

void PluginProcessor::lireVue (Vue& v) const
{
    {
        const juce::SpinLock::ScopedLockType l (verrouTable);
        const uint32_t vj = versionJouee.load();
        const gen::Table* t = &tablePubliee;
        for (const auto& r : *tablesRecentes)
            if (r.version != 0 && r.version == vj)
                t = &r;
        v.table = *t;
    }
    {
        const juce::SpinLock::ScopedLockType l (verrouVue);
        v.harmonie = harmonieVue;
        v.message = message;
    }
    v.position = positionVue.load();
    v.relie = relieVue.load();
    v.lecture = lectureVue.load();
    v.gele = geleVue.load();
    v.autonome = autonomeVue.load();
    v.palier = palierVue.load();
    v.style = styleVue.load();
    v.arcMesures = arcVue.load();
    v.arcPhase = arcPhaseVue.load();
}

//==============================================================================
void PluginProcessor::publierNote (int note, int force, double positionNoires) noexcept
{
    // Cosmogony montre les notes de chaque Orbiter dans sa grille vivante (evenement Boson note, 18/12)
    boson.envoyer (droz::boson::noteJouee (droz::boson::Source::orbiter, instance, note, force, positionNoires));
}

void PluginProcessor::updateTrackProperties (const TrackProperties& p)
{
    // Nom de la piste de l'hote : Qui ecoute de Cosmogony (zone Pistes). Hors fil audio.
    {
        const juce::SpinLock::ScopedLockType l (verrouNomPiste);
        nomPiste = p.name.value_or (juce::String());
    }
    poserNomPiste();
    mappeur.nommer (p.name.value_or (juce::String())); // le nom que Cosmogony montre dans son menu Generateurs
}

void PluginProcessor::publierScenes (bool forcer)
{
    // Grille des scenes de Cosmogony : les memoires (16 Galaxies x 16 cases), une fois par seconde.
    const auto ms = (uint64_t) juce::Time::getMillisecondCounter();
    if (! forcer && ms < scenesMs + 1000 && ms >= scenesMs)
        return;
    scenesMs = ms;
    auto m = std::make_unique<droz::boson::MemoiresPubliees>();
    const auto roles = apvts.getParameter ("role")->getAllValueStrings();
    Memoire x;
    for (int g = 0; g < nbGalaxies; ++g)
        for (int c = 0; c < nbCasesMemoire; ++c)
        {
            const int i = g * nbCasesMemoire + c;
            if (! estPleine (i) || ! lireMemoire (i, x))
                continue;
            auto nom = juce::isPositiveAndBelow (x.role, roles.size()) ? roles[x.role] : juce::String ("Orbiter");
            if (! x.phrase.empty())
                nom << " *";
            m->poser (g, c, true, nom.toRawUTF8());
        }
    m->galaxie = (int8_t) juce::jlimit (0, nbGalaxies - 1, galaxie.load());
    const int j = caseJouee.load();
    m->caseActive = (int8_t) (j >= 0 && j / nbCasesMemoire == m->galaxie ? j % nbCasesMemoire : -1);
    scenesBoson->publier (instance, droz::boson::Source::orbiter, *m, ms);
}

void PluginProcessor::inscrireLive()
{
    const auto ms = maintenantMs();
    if (ms < inscritMs + 1000 && ms >= inscritMs)
        return;
    inscritMs = ms;
    droz::boson::v2::Identite id;
    id.source = droz::boson::Source::orbiter;
    const int role = juce::jlimit (0, gen::nbRoles - 1, (int) pRole->load());
    id.role = (droz::boson::v2::Role) (role + 1); // meme ordre, « autre » en tete
    const int bus = (int) pBus->load();
    id.bus = (uint8_t) (bus <= 0 ? gen::busDefaut ((gen::Role) role) : bus - 1);
    juce::String n;
    {
        const juce::SpinLock::ScopedLockType l (verrouNomPiste);
        n = nomPiste;
    }
    if (n.isEmpty())
        n = apvts.getParameter ("role")->getCurrentValueAsText();
    droz::boson::v2::detail::copierNom (id.nom, n.toRawUTF8());
    live2->inscrire (instance, id, ms);
}

uint16_t PluginProcessor::placesPrises() const noexcept
{
    const uint16_t tout = autresDerniere.load();
    int prises = 0;
    for (int s = 0; s < 16; ++s)
        prises += (tout >> s) & 1;
    if (prises < 12)
        return tout;
    const auto fraiche = [&] (size_t k) { // un kick qui s'est tu ne garde pas sa place
        return mesureAutres.load() - mesureSources[k].load() <= 1 ? (int) sourcesDerniere[k].load() : 0;
    };
    // Un shaker ou un arpege en doubles croches occupe tout : l'ear candy se tairait tout le temps. On ne laisse alors
    // la place qu'au kick et a la snare.
    const uint16_t frappes = (uint16_t) (fraiche (0) | fraiche (1));
    return frappes == 0xffffu ? (uint16_t) 0 : frappes;
}

void PluginProcessor::noterMelodie (int hauteur, double positionNoires) noexcept
{
    if (hauteur <= 0 || hauteur > 127 || ! (positionNoires >= 0.0))
        return;
    const auto pas = (uint64_t) std::floor (positionNoires * 4.0 + 0.25) & 0xfffffull;
    auto& c = (*melodie)[(size_t) (pas % nbCasesMelodie)];
    uint64_t v = c.load (std::memory_order_relaxed);
    const uint64_t entete = (pas << 43) | ((uint64_t) passageMelodie << 35);
    if ((v >> 35) != (entete >> 35) || v == 0)
        v = entete;
    for (int k = 0; k < 5; ++k)
    {
        const auto h = (int) ((v >> (7 * k)) & 0x7f);
        if (h == hauteur)
            return;
        if (h == 0)
        {
            c.store (v | ((uint64_t) hauteur << (7 * k)), std::memory_order_relaxed);
            return;
        }
    }
}

void PluginProcessor::chercherMelodiques() noexcept
{
    using R = droz::boson::v2::Role;
    std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
    const int nb = live2->lister (vues, maintenantMs());
    size_t n = 0;
    for (int k = 0; k < nb && n < melodiques.size(); ++k)
    {
        const auto& v = vues[(size_t) k];
        const bool chante = v.id.role == R::lead || v.id.role == R::contrechant || v.id.role == R::arpege || v.id.role == R::acid;
        if (chante && v.instance != (instance & 0xffffffffffffull))
            melodiques[n++] = (uint32_t) (v.instance & 0xffffffull);
    }
    for (; n < melodiques.size(); ++n)
        melodiques[n] = 0;
}

void PluginProcessor::eviterMelodie (gen::Table& t, uint32_t cycle) const noexcept
{
    // Une note tenue a un demi-ton d'une note du lead (a la meme place, au tour d'avant) monte ou descend d'une octave.
    if (t.cycle <= 0.0)
        return;
    const auto parTour = (int64_t) std::llround (t.cycle * 4.0);
    const auto frotte = [&] (int h, double debut, double fin) {
        const auto a = (int64_t) std::floor (debut * 4.0 + 0.25);
        const auto b = std::max (a + 1, (int64_t) std::ceil (fin * 4.0 - 0.25));
        for (int64_t s = a; s < b; ++s)
            for (int tour = 0; tour < 3; ++tour)
            {
                const int64_t pas = (int64_t) cycle * parTour + s - tour * parTour;
                if (pas < 0)
                    break;
                const uint64_t v = (*melodie)[(size_t) (pas % nbCasesMelodie)].load (std::memory_order_relaxed);
                if (v == 0 || (v >> 43) != ((uint64_t) pas & 0xfffffull))
                    continue; // rien a cette place a ce tour : on regarde le tour d'avant
                for (int k = 0; k < 5; ++k)
                    if (const int m = (int) ((v >> (7 * k)) & 0x7f); m != 0 && std::abs (m - h) == 1)
                        return true;
                break;
            }
        return false;
    };
    for (int i = 0; i < t.nb; ++i)
    {
        auto& n = t.notes[(size_t) i];
        if (n.fixe != 0 || n.hauteur < 0 || ! frotte (n.hauteur, n.debut, n.fin))
            continue;
        for (const int d : { -12, 12 })
        {
            const int h = n.hauteur + d;
            bool libre = h >= 36 && h <= 96 && ! frotte (h, n.debut, n.fin);
            for (int k = 0; libre && k < t.nb; ++k)
                libre = k == i || t.notes[(size_t) k].hauteur != h || t.notes[(size_t) k].fin <= n.debut || t.notes[(size_t) k].debut >= n.fin;
            if (libre)
            {
                n.hauteur = (int16_t) h;
                break;
            }
        }
    }
}

void PluginProcessor::poserNomPiste()
{
    juce::String n;
    {
        const juce::SpinLock::ScopedLockType l (verrouNomPiste);
        n = nomPiste;
    }
    if (n.isNotEmpty())
        pistes.poser (instance, droz::boson::Source::orbiter, n.toRawUTF8(), (uint64_t) juce::Time::getMillisecondCounter());
}

void PluginProcessor::ecouteNote (int note, int force, bool on) noexcept
{
    if (on)
    {
        auto* v = &voix[0];
        for (auto& x : voix)
            if (x.relache && x.env < v->env)
                v = &x;
        v->note = note;
        v->phase = 0.0;
        v->inc = 440.0 * std::pow (2.0, (note - 69) / 12.0) / sr;
        v->relache = false;
        v->force = (float) force / 127.0f;
    }
    else
        for (auto& x : voix)
            if (x.note == note && ! x.relache)
                x.relache = true;
}

void PluginProcessor::noterFrappe (int source, double positionNoires) noexcept
{
    const auto k = (size_t) source;
    const auto mesure = (int64_t) std::floor (positionNoires / 4.0);
    if (mesure != mesureSources[k].load (std::memory_order_relaxed))
    {
        const int64_t avant = mesureSources[k].load (std::memory_order_relaxed);
        if (avant >= 0 && mesure == avant + 1)
            sourcesDerniere[k] = sourcesMesure[k].load();
        else
            sourcesDerniere[k] = 0;
        sourcesMesure[k] = 0;
        mesureSources[k] = mesure;
    }
    sourcesMesure[k] = (uint16_t) (sourcesMesure[k].load() | (1u << gen::seizieme (positionNoires)));
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    // Commandes en notes MIDI (canal des commandes), puis le tampon ne garde que ce qu'on joue
    const int canalCmd = (int) pCanalCmd->load();
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn() && msg.getChannel() == canalCmd)
            appliquerNote (msg.getNoteNumber());
    }
    sortie.clear();

    // Presence (Qui ecoute) environ chaque seconde
    compteurPresence += n;
    if (compteurPresence >= (int) sr)
    {
        compteurPresence = 0;
        boson.envoyer (droz::boson::presence (droz::boson::Source::orbiter, instance, JucePlugin_VersionCode));
    }
    // Snapshots de Cosmogony : arme = l'atelier prepare la memoire de la meme case ; tombe = elle bascule a la date dite.
    // Garder partout = on range le jeu actuel dans cette case. Case vide : rien ne change.
    {
        namespace bo = droz::boson;
        bo::Evenement ev;
        for (int k = 0; k < 256 && boson.recevoir (curseurEvenements, ev); ++k)
        {
            // 0.10 Interactions : frappes du DS par famille, notes des Orbiter suivis, Orbiter presents
            if (ev.type == bo::TypeEvenement::frappe && ev.valeur > 0)
            {
                if (ev.note == 36 || ev.note == 35)
                    noterFrappe (0, ev.positionNoires);
                else if (ev.note >= 37 && ev.note <= 40)
                    noterFrappe (1, ev.positionNoires);
                else if (ev.note == 42 || ev.note == 44 || ev.note == 46)
                    noterFrappe (2, ev.positionNoires);
            }
            else if (ev.type == bo::TypeEvenement::note && ev.valeur > 0)
            {
                const uint32_t qui = bo::instanceNote (ev);
                for (int o = 0; o < 2; ++o)
                    if (qui != 0 && qui == orbiterSuivi[(size_t) o].load (std::memory_order_relaxed))
                        noterFrappe (3 + o, ev.positionNoires);
                for (const auto& m : melodiques) // 0.13 : ce que la nappe evite
                    if (qui != 0 && qui == m.load (std::memory_order_relaxed))
                    {
                        noterMelodie (ev.note, ev.positionNoires);
                        break;
                    }
            }
            else if (ev.type == bo::TypeEvenement::presence && ev.source == bo::Source::orbiter)
            {
                const auto qui = (uint64_t) ev.positionNoires & 0xffffffffffffull;
                if (qui != 0 && qui != (instance & 0xffffffffffffull))
                {
                    int libre = -1;
                    bool deja = false;
                    for (int v = 0; v < nbAutresVus && ! deja; ++v)
                    {
                        const auto x = autresVus[(size_t) v].load (std::memory_order_relaxed);
                        deja = x == qui;
                        if (x == 0 && libre < 0)
                            libre = v;
                    }
                    if (! deja && libre >= 0)
                        autresVus[(size_t) libre].store (qui, std::memory_order_relaxed);
                }
            }
            // Ear candy : ou les autres pistes attaquent (notes des autres Orbiter, frappes du Drum Sequencer)
            if ((ev.type == bo::TypeEvenement::note && ev.valeur > 0 && bo::instanceNote (ev) != (uint32_t) (instance & 0xffffffull))
                || ev.type == bo::TypeEvenement::frappe)
            {
                const auto mesure = (int64_t) std::floor (ev.positionNoires / 4.0);
                if (mesure != mesureAutres)
                {
                    if (mesureAutres >= 0 && mesure == mesureAutres + 1)
                        autresDerniere = autresMesure.load();
                    autresMesure = 0;
                    mesureAutres = mesure;
                }
                autresMesure = (uint16_t) (autresMesure.load() | (1u << gen::seizieme (ev.positionNoires)));
                if (ev.type == bo::TypeEvenement::note)
                    continue;
            }
            if (ev.type == bo::TypeEvenement::frappe && ev.note == 36)
            {
                const auto mesure = (int64_t) std::floor (ev.positionNoires / 4.0);
                if (mesure != mesureKicks)
                {
                    if (mesureKicks >= 0 && mesure == mesureKicks + 1)
                        kicksDerniere = kicksMesure.load();
                    kicksMesure = 0;
                    mesureKicks = mesure;
                }
                kicksMesure = (uint16_t) (kicksMesure.load() | (1u << gen::seizieme (ev.positionNoires)));
                continue;
            }
            if (ev.type != bo::TypeEvenement::commande || ev.source != bo::Source::cosmogony || ignorerMacros.load())
                continue;
            const int gx = ev.valeur, c = (int) ev.extra;
            if (gx < 0 || gx >= nbGalaxies || c < 0 || c >= nbCasesMemoire)
                continue;
            const int idx = gx * nbCasesMemoire + c;
            if (ev.note == (uint8_t) bo::Commande::snapshotGarde)
                gardeDemande = idx;
            else if (ev.note == (uint8_t) bo::Commande::snapshotArme)
            {
                galaxie = gx;
                if (estPleine (idx))
                {
                    armeAttendu = idx;
                    chuteForcee = -1.0;
                    rappelPosition = 1.0e300; // attendre la chute
                    rappelDemande = idx;
                }
            }
            else if (ev.note == (uint8_t) bo::Commande::snapshotTombe && estPleine (idx))
            {
                const double pos = std::isfinite (ev.positionNoires) ? ev.positionNoires : 0.0;
                if (armeAttendu == idx)
                    chuteForcee = pos;
                else
                {
                    rappelPosition = pos;
                    rappelDemande = idx;
                }
                armeAttendu = -1;
            }
        }
    }

    // Table publiee par l'atelier -> en attente
    {
        const juce::SpinLock::ScopedTryLockType l (verrouTable);
        if (l.isLocked() && tablePubliee.version != versionVue)
        {
            // une memoire en attente de sa bascule le reste, meme si l'atelier republie entre-temps (evolution, energie)
            const bool garderMemoire = attente && attentePc && ! tablePc;
            tableAttente = tablePubliee;
            attente = true;
            attenteChange = garderMemoire || tableChange;
            attenteCycle = attenteChange ? 0u : cycleTablePubliee;
            if (! garderMemoire)
            {
                attenteBord = tableBord;
                attentePc = tablePc;
                attenteCase = tableCase;
                caseEnAttente = attentePc ? attenteCase : -1;
            }
            versionVue = tablePubliee.version;
        }
    }
    {
        const juce::SpinLock::ScopedTryLockType l (verrouTable);
        if (l.isLocked() && tableDropPubliee.version != versionDropVue)
        {
            tableDropJouee = tableDropPubliee;
            impactJoue = impactPublie;
            versionDropVue = tableDropPubliee.version;
        }
    }

    const int canal = (int) pCanal->load();
    const auto toutCouper = [&] (int pos) {
        for (int k = 0; k < 128; ++k)
            if (actives[(size_t) k].note >= 0)
            {
                sortie.addEvent (juce::MidiMessage::noteOff (dernierCanal, k), pos);
                ecouteNote (k, 0, false);
                publierNote (k, 0, noiresBloc);
                actives[(size_t) k] = {};
            }
    };
    if (canal != dernierCanal)
    {
        toutCouper (0);
        dernierCanal = canal;
    }

    // 0.13 : panneau Pistes de Cosmogony (couper, solo, figer, regenerer)
    pilotage.lire (*live2, instance, ! ignorerMacros.load() && boson.meneurVivant (maintenantMs()), maintenantMs());
    if (pilotage.regenerer)
        gestes.fetch_or (1u << (int) Geste::regenerer);
    if (pilotage.muette && ! etaitMuette)
        toutCouper (0);
    etaitMuette = pilotage.muette;

    if (! (attente && attentePc) && ! rappelEnCours.load())
        envoyerPc (sortie, 0, canal, false);

    bool lecture = false;
    double ppq = 0.0, bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            lecture = pos->getIsPlaying();
            ppq = pos->getPpqPosition().orFallback (0.0);
            noiresBloc = ppq;
            bpm = pos->getBpm().orFallback (120.0);
        }
    lectureVue = lecture;
    if (! lecture)
    {
        if (jouait)
        {
            toutCouper (0);
            ++passageMelodie;
        }
        jouait = false;
        dernierPpq = -1.0;
        jouerCourbes (0, 0.0, false);
        if (attente && (tableJouee.nb == 0 || attenteChange))
        {
            tableJouee = tableAttente;
            versionJouee = tableJouee.version;
            attente = false;
            if (attentePc)
            {
                envoyerPc (sortie, 0, canal, false);
                caseJouee = attenteCase;
                caseEnAttente = -1;
            }
        }
    }
    else
    {
        const double noiresParEch = bpm / 60.0 / sr;
        const double fin = ppq + n * noiresParEch;
        if (dernierPpq >= 0.0 && std::abs (ppq - dernierPpq) > 1.0e-3)
        {
            toutCouper (0); // saut, boucle
            ++passageMelodie;
        }
        const auto echantillon = [&] (double t) { return juce::jlimit (0, n - 1, (int) std::floor ((t - ppq) / noiresParEch)); };

        // Freeze : la lecture boucle sur 1 a 4 mesures, la timeline continue derriere
        const bool gel = pFreeze->load() > 0.5f || pilotage.p.figee != 0;
        if (gel && freezeDebut < 0.0)
            freezeDebut = std::floor (ppq / 4.0) * 4.0;
        if (! gel && freezeDebut >= 0.0)
        {
            freezeDebut = -1.0;
            toutCouper (0);
        }
        geleVue = gel;
        const double longueurGel = droz::gestes::noiresFreeze ((int) pFreezeMesures->load(), 4.0); // en noires (mesure de 4 noires, comme la quantif)
        const auto vers = [&] (double t) { return gel ? freezeDebut + std::fmod (t - freezeDebut, longueurGel) : t; };

        // Une attaque : ses CC d'abord (cc_a, cc_b ; 0 = aucun), puis la note (hauteur -1 : seulement les CC)
        const int numA = (int) pCcA->load(), numB = (int) pCcB->load();
        const auto attaquer = [&] (const gen::Note& no, double tr) {
            const int s = echantillon (tr);
            if (no.ccA >= 0 && numA > 0)
                sortie.addEvent (juce::MidiMessage::controllerEvent (canal, numA, no.ccA), s);
            if (no.ccB >= 0 && numB > 0)
                sortie.addEvent (juce::MidiMessage::controllerEvent (canal, numB, no.ccB), s);
            const int h = no.hauteur;
            if (h < 0 || h > 127 || pilotage.muette)
                return;
            auto& x = actives[(size_t) h];
            if (x.note >= 0)
            {
                sortie.addEvent (juce::MidiMessage::noteOff (canal, h), s);
                ecouteNote (h, 0, false);
                publierNote (h, 0, tr);
            }
            const int force = forceSortie (no.force);
            sortie.addEvent (juce::MidiMessage::noteOn (canal, h, (juce::uint8) force), s);
            ecouteNote (h, force, true);
            publierNote (h, force, tr);
            x.note = (int8_t) h;
            x.fin = tr + (no.fin - no.debut);
        };

        // 0.9.1 : la respiration avant l'impact (drone et ear candy continuent)
        const double respA = respirationDebut.load(), respB = respirationFin.load();
        const auto roleJoue = (gen::Role) juce::jlimit (0, gen::nbRoles - 1, (int) pRole->load());
        const bool respire = respA >= 0.0 && respB > respA && roleJoue != gen::Role::drone && roleJoue != gen::Role::earcandy;
        const auto enRespiration = [&] (double t) { return respire && t >= respA - 1.0e-9 && t < respB - 1.0e-9; };

        // Joue [a, b) du temps reel ; aM = position lue dans la table (decalee par le freeze)
        const auto jouer = [&] (double a, double b) {
            if (b <= a)
                return;
            if (respire && respA < b && respB > a) // le vide commence ici : on coupe ce qui sonne
                for (int k = 0; k < 128; ++k)
                {
                    auto& x = actives[(size_t) k];
                    if (x.note >= 0 && x.fin > respA)
                    {
                        sortie.addEvent (juce::MidiMessage::noteOff (canal, k), echantillon (std::max (a, respA)));
                        ecouteNote (k, 0, false);
                        publierNote (k, 0, std::max (a, respA));
                        x = {};
                    }
                }
            const auto& t = tableJouee;
            const double c = t.cycle > 0.0 ? t.cycle : 16.0;
            // fins
            for (int k = 0; k < 128; ++k)
            {
                auto& x = actives[(size_t) k];
                if (x.note >= 0 && x.fin < b)
                {
                    sortie.addEvent (juce::MidiMessage::noteOff (canal, k), echantillon (std::max (a, x.fin)));
                    ecouteNote (k, 0, false);
                    publierNote (k, 0, std::max (a, x.fin));
                    x = {};
                }
            }
            // debuts (le segment lu peut boucler a cause du freeze : on le coupe)
            double r = a;
            while (r < b - 1.0e-12)
            {
                const double rm = vers (r);
                double pas = b - r;
                if (gel)
                    pas = std::min (pas, freezeDebut + longueurGel - rm);
                const double bm = rm + pas;
                const double kDebut = std::floor (rm / c), kFin = std::floor ((bm - 1.0e-12) / c);
                for (double kc = kDebut; kc <= kFin; kc += 1.0)
                    for (int i = 0; i < t.nb; ++i)
                    {
                        const auto& no = t.notes[(size_t) i];
                        const double tm = kc * c + no.debut;
                        if (tm < rm - 1.0e-12 || tm >= bm - 1.0e-12 || enRespiration (r + (tm - rm)))
                            continue;
                        attaquer (no, r + (tm - rm));
                    }
                r += std::max (pas, 1.0e-9);
            }
            // Transitions : la montee et l'impact du drop, a leur date reelle (le freeze ne les decale pas)
            if (impactJoue > -1.0e299)
                for (int i = 0; i < tableDropJouee.nb; ++i)
                {
                    const auto& no = tableDropJouee.notes[(size_t) i];
                    const double tr = impactJoue + no.debut;
                    if (tr >= a - 1.0e-12 && tr < b - 1.0e-12)
                        attaquer (no, tr);
                }
            for (int k = 0; k < 128; ++k)
            {
                auto& x = actives[(size_t) k];
                if (x.note >= 0 && x.fin < b)
                {
                    sortie.addEvent (juce::MidiMessage::noteOff (canal, k), echantillon (std::max (a, x.fin)));
                    ecouteNote (k, 0, false);
                    publierNote (k, 0, std::max (a, x.fin));
                    x = {};
                }
            }
        };

        // Bascule de la table en attente : changement de contenu a la quantif ; evolution au debut de son cycle
        double coupe = fin;
        if (attente)
        {
            const double cJ = tableJouee.cycle > 0.0 ? tableJouee.cycle : 16.0;
            if (tableJouee.nb == 0 && ! jouait)
                coupe = ppq;
            else if (attenteChange && attenteBord >= 0.0)
            {
                double bord = attenteBord;
                if (bord > 1.0e299 && chuteForcee >= 0.0)
                    bord = chuteForcee;
                coupe = bord <= ppq ? ppq : (bord < fin ? bord : fin + 1.0);
            }
            else if (attenteChange)
            {
                // Liste commune : Suit Cosmogony, Immediat, Temps, Mesure, Fin de grille, Cycle (4 tours, le A A B A)
                using droz::gestes::Quand;
                const auto q = droz::gestes::quandEffectif ((Quand) juce::jlimit (0, (int) Quand::nb - 1, (int) pQuantif->load()),
                                                            quantifCosmogony.load() != 0, (Quand) quantifCosmogony.load());
                if (q == Quand::immediat)
                    coupe = ppq;
                else
                {
                    const double pasQ = q == Quand::temps ? 1.0 : (q == Quand::mesure ? 4.0 : (q == Quand::finDeGrille ? cJ : 4.0 * cJ));
                    const double bord = std::ceil (ppq / pasQ - 1.0e-9) * pasQ;
                    coupe = bord < fin ? bord : fin + 1.0;
                }
            }
            else
            {
                const double bord = attenteCycle * cJ;
                coupe = bord <= ppq ? ppq : (bord < fin ? bord : fin + 1.0);
            }
        }
        if (coupe <= fin)
        {
            jouer (ppq, coupe);
            tableJouee = tableAttente;
            versionJouee = tableJouee.version;
            attente = false;
            if (attentePc)
            {
                envoyerPc (sortie, echantillon (coupe), canal, false);
                caseJouee = attenteCase;
                caseEnAttente = -1;
                chuteForcee = -1.0;
            }
            jouer (coupe, fin);
        }
        else
            jouer (ppq, fin);

        const double c = tableJouee.cycle > 0.0 ? tableJouee.cycle : 16.0;
        cycleCourant = (uint32_t) std::max (0.0, std::floor (vers (ppq) / c));
        positionVue = std::fmod (std::max (0.0, vers (ppq)), c);
        jouerCourbes (0, vers (ppq), true);
        jouerPhrase (0, vers (ppq)); // 0.12 : joue aussi quand Biocycles est lie (Zomban : les deux ensemble)
        jouait = true;
        dernierPpq = fin;
    }

    // Ecoute : esquisse (triangle doux), muette par defaut
    if (pEcoute->load() > 0.5f)
    {
        auto* g = buffer.getWritePointer (0);
        for (auto& v : voix)
        {
            if (v.note < 0)
                continue;
            for (int s = 0; s < n; ++s)
            {
                v.env = v.relache ? v.env * 0.9993f : v.env + (1.0f - v.env) * 0.01f;
                const double ph = v.phase - std::floor (v.phase);
                const float tri = (float) (4.0 * std::abs (ph - 0.5) - 1.0);
                g[s] += tri * v.env * v.force * 0.12f;
                v.phase += v.inc;
            }
            if (v.relache && v.env < 1.0e-4f)
                v = {};
        }
        for (int s = 0; s < n; ++s)
            g[s] = std::tanh (g[s]);
        for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
            buffer.copyFrom (ch, 0, buffer, 0, 0, n);
    }
    // Livraison sans allocation : on echange avec le tampon prepare (comme le Drum Sequencer)
    midi.swapWith (sortie);
    if (! reserveEchangee)
    {
        sortie.swapWith (reserve);
        reserveEchangee = true;
    }
}

//==============================================================================
juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("graine", juce::String::toHexString ((juce::int64) graine.load()), nullptr);
    state.setProperty ("mutation", (int) mutation.load(), nullptr);
    state.setProperty ("galaxie", galaxie.load(), nullptr);
    state.setProperty ("page", pageAffichee.load(), nullptr);
    state.setProperty ("disposition", disposition.load(), nullptr);
    state.setProperty ("biblio_preecoute", biblioPreecoute.load(), nullptr);
    state.setProperty ("instance_mappage", juce::String::toHexString ((juce::int64) mappeur.instance()), nullptr);
    state.setProperty ("courbes_visibles", courbesVisibles.load(), nullptr);
    state.setProperty ("garder_courbes", garderCourbes.load(), nullptr);
    if (phraseDessinee.load()) // 0.12 : la courbe de phrase redessinee au crayon (64 valeurs 0-127)
    {
        juce::String pts;
        for (int k = 0; k < pointsPhrase; ++k)
            pts << juce::String (juce::roundToInt (phraseMain[(size_t) k].load() * 127.0f)) << (k + 1 < pointsPhrase ? " " : "");
        state.setProperty ("phrase_main", pts, nullptr);
    }
    else
        state.removeProperty ("phrase_main", nullptr);
    state.setProperty ("case_choisie", caseChoisie.load(), nullptr);
    state.setProperty ("orb1_piste", pisteSuivie (0), nullptr);
    state.setProperty ("orb2_piste", pisteSuivie (1), nullptr);
    state.setProperty ("graine_grille", juce::String::toHexString ((juce::int64) graineGrille.load()), nullptr);
    state.setProperty ("piano_gamme", pianoGamme.load(), nullptr);
    state.setProperty ("reponse_8", reponseAvant.load(), nullptr);
    {
        // 21/12 : la grille imposee (bibliotheque ou retouchee a la main) revient avec le projet
        const juce::ScopedLock li (verrouIdee);
        if ((grilleImposeeActive || grilleImposeeNeuve) && ! grilleImposee.empty())
        {
            juce::MemoryBlock mb (grilleImposee.data(), grilleImposee.size() * sizeof (droz::boson::Accord));
            state.setProperty ("grille_main", mb.toBase64Encoding(), nullptr);
        }
        else
            state.removeProperty ("grille_main", nullptr);
    }
    {
        // 0.8 : la phrase qui joue, si elle vient de la bibliotheque ou de la grille editee a la main, revient avec le projet
        bool fixe = false;
        {
            const juce::ScopedLock li (verrouIdee);
            fixe = ideeFixeActive;
        }
        const auto ph = fixe ? presetPhrase() : std::string();
        if (! ph.empty())
            state.setProperty ("phrase_jouee", juce::String::fromUTF8 (ph.c_str()), nullptr);
        else
            state.removeProperty ("phrase_jouee", nullptr);
    }
    state.removeChild (state.getChildWithName ("MEMOIRES"), nullptr);
    juce::ValueTree mems ("MEMOIRES");
    for (int i = 0; i < nbMemoires; ++i)
    {
        Memoire m;
        if (! lireMemoire (i, m))
            continue;
        juce::ValueTree t ("M");
        t.setProperty ("i", i, nullptr);
        t.setProperty ("role", m.role, nullptr);
        t.setProperty ("jeu", m.jeu, nullptr);
        t.setProperty ("moteur", m.moteur, nullptr);
        t.setProperty ("style", m.style, nullptr);
        t.setProperty ("octave", m.octave, nullptr);
        t.setProperty ("vie", m.vie, nullptr);
        t.setProperty ("graine", juce::String::toHexString ((juce::int64) m.graine), nullptr);
        t.setProperty ("mutation", (int) m.mutation, nullptr);
        t.setProperty ("pc", m.pc, nullptr);
        t.setProperty ("pc_msb", m.pcMsb, nullptr);
        t.setProperty ("pc_lsb", m.pcLsb, nullptr);
        t.setProperty ("pc_prog", m.pcProg, nullptr);
        t.setProperty ("sel", m.sel, nullptr);
        t.setProperty ("sel_cc", m.selCc, nullptr);
        t.setProperty ("sel_val", m.selVal, nullptr);
        if (! m.phrase.empty())
            t.setProperty ("phrase", juce::String::fromUTF8 (m.phrase.c_str()), nullptr);
        mems.appendChild (t, nullptr);
    }
    state.appendChild (mems, nullptr);
    state.setProperty ("cadenas_bibliotheque", juce::String (cadenas.texte()), nullptr);
    state.removeChild (state.getChildWithName ("PATTERNS"), nullptr);
    juce::ValueTree pats ("PATTERNS");
    {
        const juce::ScopedLock sl (verrouMemoires);
        for (int i = 0; i < nbPatterns; ++i)
            if (! patterns[(size_t) i].empty())
            {
                juce::ValueTree t ("P");
                t.setProperty ("i", i, nullptr);
                t.setProperty ("nom", nomsPatterns[(size_t) i], nullptr);
                t.setProperty ("contenu", juce::String::fromUTF8 (patterns[(size_t) i].c_str()), nullptr);
                pats.appendChild (t, nullptr);
            }
    }
    state.appendChild (pats, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto state = juce::ValueTree::fromXml (*xml);
    editorWidth = juce::jlimit (640, 2000, static_cast<int> (state.getProperty ("largeur", 1000)));
    editorHeight = juce::jlimit (560, 1400, static_cast<int> (state.getProperty ("hauteur", 760)));
    editorWidth = juce::jmax (760, editorWidth.load());
    const auto g = state.getProperty ("graine", juce::String()).toString();
    if (g.isNotEmpty())
        graine = (uint64_t) g.getHexValue64();
    mutation = (uint32_t) juce::jmax (0, static_cast<int> (state.getProperty ("mutation", 0)));
    galaxie = juce::jlimit (0, nbGalaxies - 1, static_cast<int> (state.getProperty ("galaxie", 0)));
    pageAffichee = juce::jlimit (0, 4, static_cast<int> (state.getProperty ("page", 0)));
    disposition = juce::jlimit (-1, 1023, static_cast<int> (state.getProperty ("disposition", -1)));
    biblioPreecoute = static_cast<bool> (state.getProperty ("biblio_preecoute", false));
    const auto im = state.getProperty ("instance_mappage", juce::String()).toString();
    if (im.isNotEmpty())
        mappeur.poserInstance ((uint64_t) im.getHexValue64());
    courbesVisibles = juce::jlimit (1, nbCourbes, static_cast<int> (state.getProperty ("courbes_visibles", 4)));
    garderCourbes = static_cast<bool> (state.getProperty ("garder_courbes", false));
    {
        juce::StringArray pts;
        pts.addTokens (state.getProperty ("phrase_main", juce::String()).toString(), " ", "");
        const bool ok = pts.size() == pointsPhrase;
        for (int k = 0; ok && k < pointsPhrase; ++k)
            phraseMain[(size_t) k] = juce::jlimit (0.0f, 1.0f, (float) pts[k].getIntValue() / 127.0f);
        phraseDessinee = ok;
    }
    caseChoisie = juce::jlimit (0, nbCasesMemoire - 1, static_cast<int> (state.getProperty ("case_choisie", 0)));
    const auto gg = state.getProperty ("graine_grille", juce::String()).toString();
    if (gg.isNotEmpty())
        graineGrille = (uint64_t) gg.getHexValue64();
    pianoGamme = static_cast<bool> (state.getProperty ("piano_gamme", true));
    reponseAvant = static_cast<bool> (state.getProperty ("reponse_8", true)); // 0.13 : absent = projet d'avant
    suivrePiste (0, state.getProperty ("orb1_piste", "").toString());
    suivrePiste (1, state.getProperty ("orb2_piste", "").toString());
    {
        const auto gm = state.getProperty ("grille_main", juce::String()).toString();
        juce::MemoryBlock mb;
        const juce::ScopedLock li (verrouIdee);
        if (gm.isNotEmpty() && mb.fromBase64Encoding (gm) && mb.getSize() > 0 && mb.getSize() % sizeof (droz::boson::Accord) == 0)
        {
            grilleImposee.resize (juce::jmin ((size_t) droz::boson::maxPas, mb.getSize() / sizeof (droz::boson::Accord)));
            std::memcpy (grilleImposee.data(), mb.getData(), grilleImposee.size() * sizeof (droz::boson::Accord));
            grilleImposeeNeuve = true;
        }
        else
        {
            grilleImposeeNeuve = false;
            grilleImposeeActive = false;
        }
    }
    for (int i = 0; i < nbMemoires; ++i)
        ecrireMemoire (i, Memoire {});
    const auto mems = state.getChildWithName ("MEMOIRES");
    for (const auto& t : mems)
    {
        const int i = t.getProperty ("i", -1);
        if (i < 0 || i >= nbMemoires)
            continue;
        Memoire m;
        m.pleine = true;
        m.role = juce::jlimit (0, gen::nbRoles - 1, (int) t.getProperty ("role", 1));
        m.jeu = juce::jlimit (0, 27, (int) t.getProperty ("jeu", 0));
        m.moteur = juce::jlimit (0, 1, (int) t.getProperty ("moteur", 0));
        m.style = juce::jlimit (0, gen::nbStyles - 1, (int) t.getProperty ("style", 0));
        m.octave = juce::jlimit (-3, 3, (int) t.getProperty ("octave", 0));
        m.vie = juce::jlimit (0.0f, 100.0f, (float) t.getProperty ("vie", 40.0f));
        m.graine = (uint64_t) t.getProperty ("graine", "5EED").toString().getHexValue64();
        m.mutation = (uint32_t) juce::jmax (0, (int) t.getProperty ("mutation", 0));
        m.pc = (bool) t.getProperty ("pc", false);
        m.pcMsb = juce::jlimit (0, 127, (int) t.getProperty ("pc_msb", 0));
        m.pcLsb = juce::jlimit (0, 127, (int) t.getProperty ("pc_lsb", 0));
        m.pcProg = juce::jlimit (1, 128, (int) t.getProperty ("pc_prog", 1));
        m.sel = (bool) t.getProperty ("sel", false);
        m.selCc = juce::jlimit (0, 127, (int) t.getProperty ("sel_cc", 20));
        m.selVal = juce::jlimit (0, 127, (int) t.getProperty ("sel_val", 0));
        m.phrase = t.getProperty ("phrase", "").toString().toStdString();
        ecrireMemoire (i, m);
    }
    state.removeChild (state.getChildWithName ("MEMOIRES"), nullptr);
    cadenas = droz::biblio::Cadenas::depuisTexte (state.getProperty ("cadenas_bibliotheque", "").toString().toStdString());
    {
        const juce::ScopedLock sl (verrouMemoires);
        for (int i = 0; i < nbPatterns; ++i)
        {
            patterns[(size_t) i].clear();
            nomsPatterns[(size_t) i] = {};
        }
        for (const auto& t : state.getChildWithName ("PATTERNS"))
        {
            const int i = t.getProperty ("i", -1);
            if (i < 0 || i >= nbPatterns)
                continue;
            patterns[(size_t) i] = t.getProperty ("contenu", "").toString().toStdString();
            nomsPatterns[(size_t) i] = t.getProperty ("nom", "").toString();
        }
    }
    state.removeChild (state.getChildWithName ("PATTERNS"), nullptr);
    const auto phraseJouee = state.getProperty ("phrase_jouee", juce::String()).toString();
    // 0.13 : un projet d'avant garde sa nappe telle quelle (le reglage est allume seulement sur les nouvelles pistes)
    const bool avantEvite = ! state.getChildWithProperty ("id", "nappe_evite").isValid();
    // 0.16 (version_etat 2) : la quantification gagne Immediat devant et Cycle derriere ; la longueur du freeze
    // passe de 1-4 mesures a une liste (1/2 temps a 4 mesures)
    const int versionLue = (int) state.getProperty ("version_etat", 1);
    if (versionLue < 2)
    {
        auto q = state.getChildWithProperty ("id", "quantif");
        if (q.isValid())
            q.setProperty ("value", juce::jlimit (0, 2, (int) std::lround ((double) q.getProperty ("value", 1))) + 2, nullptr);
        auto fm = state.getChildWithProperty ("id", "freeze_mesures");
        const int m = fm.isValid() ? (int) std::lround ((double) fm.getProperty ("value", 1)) : 1;
        auto fl = state.getChildWithProperty ("id", "freeze_longueur");
        if (! fl.isValid())
        {
            fl = juce::ValueTree ("PARAM");
            fl.setProperty ("id", "freeze_longueur", nullptr);
            state.appendChild (fl, nullptr);
        }
        fl.setProperty ("value", m <= 1 ? 4 : (m == 2 ? 5 : 6), nullptr);
    }
    else if (versionLue == 2)
    {
        // 0.16 en chantier : Suit Cosmogony devant la quantification, ½ mesure dans la liste du freeze
        auto q = state.getChildWithProperty ("id", "quantif");
        if (q.isValid())
            q.setProperty ("value", juce::jlimit (0, 4, (int) std::lround ((double) q.getProperty ("value", 2))) + 1, nullptr);
        auto fl = state.getChildWithProperty ("id", "freeze_longueur");
        if (fl.isValid())
        {
            const int v = juce::jlimit (0, 5, (int) std::lround ((double) fl.getProperty ("value", 3)));
            fl.setProperty ("value", v >= 3 ? v + 1 : v, nullptr);
        }
    }
    apvts.replaceState (state);
    if (avantEvite)
        if (auto* evite = apvts.getParameter ("nappe_evite"))
            evite->setValueNotifyingHost (0.0f);
    // La partie editee se pose APRES les reglages : l'atelier (autre fil) la prend avec la cle des reglages du projet.
    // Posee avant, il pouvait la prendre avec les anciens reglages, puis la lacher au changement de cle (vu sous Windows).
    if (phraseJouee.isNotEmpty())
        chargerPresetPhrase (phraseJouee.toStdString());
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
