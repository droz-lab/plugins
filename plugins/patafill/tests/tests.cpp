// Tests du moteur de Patafill (lances par ctest) : generation (meme seed = meme fill), decoupe des boucles,
// rendu hors ligne, tags du kit d'usine, etat du pool. Usage : Patafill_tests [dossier-de-rendus]
#include "Parametres.h"
#include "Fichiers.h"
#include "FillEtat.h"
#include "PluginProcessor.h"
#include "Pool.h"
#include "moteur/Analyse.h"
#include "moteur/Dynamique.h"
#include "moteur/Generateur.h"
#include "moteur/Master.h"
#include "moteur/KitUsine.h"
#include "moteur/Lecteur.h"
#include "moteur/Rendu.h"
#include "moteur/Rendu.h"

#include <cstdio>
#include <cstring>

namespace
{
int echecs = 0;

void verifie (bool ok, const char* nom, const juce::String& detail = {})
{
    std::printf ("  %s %-40s %s\n", ok ? "OK    " : "ECHEC ", nom, detail.toRawUTF8());
    if (! ok)
        ++echecs;
}

bool egal (float x, float y) { return std::memcmp (&x, &y, sizeof (float)) == 0; } // egalite au bit pres

bool memesCoups (const pf::Fill& a, const pf::Fill& b)
{
    if (a.nbCoups != b.nbCoups || a.tics != b.tics || a.nbAccents != b.nbAccents)
        return false;
    for (int i = 0; i < a.nbCoups; ++i)
    {
        const auto& x = a.coups[i];
        const auto& y = b.coups[i];
        if (x.tic != y.tic || x.son != y.son || x.ratchet != y.ratchet || ! egal (x.velocite, y.velocite) || ! egal (x.pitch, y.pitch)
            || ! egal (x.coupeHaut, y.coupeHaut) || ! egal (x.coupeBas, y.coupeBas) || ! egal (x.volumeDb, y.volumeDb) || ! egal (x.envD, y.envD))
            return false;
    }
    return std::memcmp (a.accents, b.accents, sizeof (float) * static_cast<size_t> (a.nbAccents)) == 0;
}

std::shared_ptr<pf::DonneesPool> poolUsine (pf::Pool& p)
{
    p.ajouterUsine();
    return p.photo();
}

//==============================================================================
void testGeneration()
{
    std::printf ("Generation\n");
    pf::Pool pool;
    const auto photo = poolUsine (pool);
    pf::ParamsGen pg;

    auto a = std::make_unique<pf::Fill>(), b = std::make_unique<pf::Fill>(), c = std::make_unique<pf::Fill>();
    bool identiques = true, differents = false;
    for (std::uint32_t seed : { 1u, 42u, 123456u, 999999u })
        for (int grille = 0; grille < pf::nbGrilles; ++grille)
            for (int longueur = 0; longueur < 4; ++longueur)
            {
                pg.grille = grille;
                pg.longueur = longueur;
                pf::generer (*a, pg, photo->info, seed);
                pf::generer (*b, pg, photo->info, seed);
                pf::generer (*c, pg, photo->info, seed + 1);
                identiques = identiques && memesCoups (*a, *b);
                differents = differents || ! memesCoups (*a, *c);
            }
    verifie (identiques, "meme seed = meme fill", "4 seeds x 6 grilles x 4 longueurs");
    verifie (differents, "seeds differentes = fills differents");

    // Le fill rejoue apres sauvegarde de l'etat est identique.
    pg = {};
    pf::generer (*a, pg, photo->info, 777u);
    pf::fillDepuis (pf::fillEnArbre (*a), *b, photo->info.nb);
    verifie (a->nbCoups == b->nbCoups && a->coups[0].tic == b->coups[0].tic && a->coups[0].son == b->coups[0].son,
             "fill retrouve apres etat");

    // Densite : plus de coups a densite haute, fill lisible a densite basse.
    int bas = 0, haut = 0;
    for (std::uint32_t seed = 1; seed <= 50; ++seed)
    {
        pg.densite = 0.1f;
        pf::generer (*a, pg, photo->info, seed);
        bas += a->nbCoups;
        pg.densite = 0.9f;
        pf::generer (*a, pg, photo->info, seed);
        haut += a->nbCoups;
    }
    verifie (haut > 2 * bas, "densite : plus de coups quand elle monte", juce::String (bas / 50.0, 1) + " -> " + juce::String (haut / 50.0, 1) + " coups");
    verifie (bas / 50 <= 5, "densite basse : fill aere (1 mesure, 1/16)", juce::String (bas / 50.0, 1) + " coups en moyenne");

    // Glitch : jamais a complexite nulle, present dans une partie des fills quand elle est au maximum.
    {
        auto glitchs = [&] (float cx) {
            int n = 0;
            pf::ParamsGen q;
            q.complexite = cx;
            q.densite = 0.8f;
            for (std::uint32_t seed = 1; seed <= 100; ++seed)
            {
                pf::generer (*a, q, photo->info, seed);
                for (int i = 0; i < a->nbCoups; ++i)
                    if (photo->info.sons[a->coups[i].son].tag == pf::Tag::glitch)
                    {
                        ++n;
                        break;
                    }
            }
            return n;
        };
        const int zero = glitchs (0.0f), plein = glitchs (1.0f);
        verifie (zero == 0 && plein >= 20 && plein <= 95, "glitch : absent sans complexite, frequent au maximum",
                 juce::String (zero) + " / 100 puis " + juce::String (plein) + " / 100 fills");
    }

    // Kit du fill : au plus 8 sons differents (une lane par son), meme apres mutation.
    int maxDistincts = 0;
    pg.densite = 1.0f;
    pg.complexite = 1.0f;
    pg.longueur = 3;
    for (std::uint32_t seed = 1; seed <= 100; ++seed)
    {
        pf::generer (*a, pg, photo->info, seed);
        pf::muter (*b, *a, 1.0f, pg, photo->info, seed * 7u);
        for (const auto* f : { a.get(), b.get() })
        {
            bool vu[pf::maxSons] {};
            int n = 0;
            for (int i = 0; i < f->nbCoups; ++i)
                if (! vu[f->coups[i].son])
                {
                    vu[f->coups[i].son] = true;
                    ++n;
                }
            maxDistincts = std::max (maxDistincts, n);
        }
    }
    verifie (maxDistincts <= pf::maxSonsFill && maxDistincts >= 5, "au plus 8 sons par fill", juce::String (maxDistincts) + " sons au plus");
    pg = {};

    // Logique de batteur : la grosse caisse tombe surtout sur les temps.
    int kicks = 0, kicksTemps = 0, ratchets = 0, fantomes = 0;
    pg.densite = 0.6f;
    pg.complexite = 0.8f;
    pg.ratchetProb = 0.6f;
    for (std::uint32_t seed = 1; seed <= 200; ++seed)
    {
        pf::generer (*a, pg, photo->info, seed);
        for (int i = 0; i < a->nbCoups; ++i)
        {
            const auto& coup = a->coups[i];
            if (photo->info.sons[coup.son].tag == pf::Tag::kick)
            {
                ++kicks;
                kicksTemps += coup.tic % pf::ticsParNoire == 0 ? 1 : 0;
            }
            ratchets += coup.ratchet > 1 ? 1 : 0;
            fantomes += coup.fantome;
        }
    }
    verifie (kicks > 0 && kicksTemps * 10 >= kicks * 6, "grosse caisse surtout sur les temps", juce::String (kicksTemps) + " / " + juce::String (kicks));
    verifie (ratchets > 0 && fantomes > 0, "complexite haute : ratchets et ghost notes", juce::String (ratchets) + " ratchets, " + juce::String (fantomes) + " ghosts");

    // Complexite basse : ni ghost ni changement incessant de son.
    pg.complexite = 0.0f;
    pg.ratchetProb = 0.0f;
    fantomes = 0;
    for (std::uint32_t seed = 1; seed <= 100; ++seed)
    {
        pf::generer (*a, pg, photo->info, seed);
        for (int i = 0; i < a->nbCoups; ++i)
            fantomes += a->coups[i].fantome + (a->coups[i].ratchet > 1 ? 1 : 0);
    }
    verifie (fantomes == 0, "complexite nulle : ni ghost ni ratchet");

    // Mutation : deterministe, et differente du fill d'origine.
    pg = {};
    pf::generer (*a, pg, photo->info, 31u);
    pf::muter (*b, *a, 0.8f, pg, photo->info, 5u);
    pf::muter (*c, *a, 0.8f, pg, photo->info, 5u);
    verifie (memesCoups (*b, *c) && ! memesCoups (*a, *b), "mutation deterministe et differente");

    // Sons exclus : jamais tires.
    pf::InfoPool info = photo->info;
    for (int i = 0; i < info.nb; ++i)
        info.sons[i].tirable = info.sons[i].tag != pf::Tag::snare;
    bool sansCaisse = true;
    for (std::uint32_t seed = 1; seed <= 50; ++seed)
    {
        pf::generer (*a, pg, info, seed);
        for (int i = 0; i < a->nbCoups; ++i)
            sansCaisse = sansCaisse && info.sons[a->coups[i].son].tag != pf::Tag::snare;
    }
    verifie (sansCaisse, "sons exclus jamais tires");

    // Tout exclu : fill vide, sans plantage.
    for (int i = 0; i < info.nb; ++i)
        info.sons[i].tirable = false;
    pf::generer (*a, pg, info, 3u);
    verifie (a->nbCoups == 0, "pool tout exclu : fill vide");

    // Pitch gaussien : le plus souvent pres de la base.
    pf::ReglagesSon r;
    r.pitch = { 3.0f, 4.0f };
    int pres = 0;
    pf::Coup coup;
    for (std::uint32_t k = 1; k <= 2000; ++k)
    {
        pf::tirerReglages (coup, r, k * 2654435761u);
        pres += std::abs (coup.pitch - 3.0f) < 2.0f ? 1 : 0;
    }
    verifie (pres > 1200 && pres < 1500, "pitch : gaussienne centree sur la base", juce::String (pres / 20.0, 1) + " % a moins de 2 demi-tons (attendu ~68 %)");
}

//==============================================================================
void testDecoupe()
{
    std::printf ("Decoupe\n");
    // Boucle synthetique : 8 coups du kit d'usine a des places connues, 2 s a 48 kHz.
    const double sr = 48000.0;
    const int positions[8] = { 0, 12000, 24000, 30000, 36000, 54000, 66000, 84000 };
    const int sons[8] = { 0, 4, 1, 4, 0, 2, 1, 3 };
    juce::AudioBuffer<float> boucle (1, 96000);
    boucle.clear();
    for (int k = 0; k < 8; ++k)
    {
        const auto v = pf::synthetiserSon (sons[k], sr);
        for (size_t i = 0; i < v.size() && positions[k] + static_cast<int> (i) < 96000; ++i)
            boucle.addSample (0, positions[k] + static_cast<int> (i), v[i] * 0.8f);
    }
    // Un leger bruit de fond, pour ne pas tester sur du silence numerique.
    juce::Random alea (12);
    for (int i = 0; i < 96000; ++i)
        boucle.addSample (0, i, (alea.nextFloat() - 0.5f) * 0.0005f);

    const auto coupes = pf::detecterTransitoires (boucle.getReadPointer (0), 96000, sr, 0.5f);
    int trouves = 0;
    float ecartMax = 0.0f;
    for (int k = 1; k < 8; ++k)
    {
        int meilleur = 1 << 30;
        for (int c : coupes)
            meilleur = std::min (meilleur, std::abs (c - positions[k]));
        if (meilleur < static_cast<int> (0.005 * sr))
        {
            ++trouves;
            ecartMax = std::max (ecartMax, static_cast<float> (meilleur) * 1000.0f / static_cast<float> (sr));
        }
    }
    juce::String liste;
    for (int c : coupes)
        liste << " " << c;
    verifie (trouves == 7, "coupes sur les transitoires (a 5 ms pres)", juce::String (trouves) + " / 7, ecart max " + juce::String (ecartMax, 2) + " ms" + (trouves == 7 ? juce::String() : " :" + liste));
    verifie (static_cast<int> (coupes.size()) <= 10, "pas de coupes en trop (sensibilite moyenne)", juce::String (static_cast<int> (coupes.size())) + " coupes");

    const auto peu = pf::detecterTransitoires (boucle.getReadPointer (0), 96000, sr, 0.0f);
    const auto beaucoup = pf::detecterTransitoires (boucle.getReadPointer (0), 96000, sr, 1.0f);
    verifie (peu.size() <= coupes.size() && beaucoup.size() >= coupes.size(), "la sensibilite regle le nombre de coupes",
             juce::String (static_cast<int> (peu.size())) + " / " + juce::String (static_cast<int> (coupes.size())) + " / "
                 + juce::String (static_cast<int> (beaucoup.size())));

    // Dans le pool : reconnue comme boucle, decoupee en tranches tirables, coupes editables.
    pf::Pool pool;
    pf::Pool::Remap r;
    const auto err = pool.ajouterAudio ("boucle", boucle, sr, r);
    verifie (err.isEmpty() && pool.nb() > 1 && pool.son (0).genre == pf::Genre::boucle, "boucle detectee a l'import", juce::String (pool.nb() - 1) + " tranches");
    const int avant = pool.nb();
    auto c = pool.son (0).coupes;
    c.push_back (90000);
    pool.appliquerCoupes (0, c, r);
    verifie (pool.nb() == avant + 1, "ajout d'une coupe a la main = une tranche de plus");
    c.pop_back();
    c.pop_back();
    pool.appliquerCoupes (0, c, r);
    verifie (pool.nb() == avant - 1, "suppression d'une coupe = une tranche de moins");
    const auto photo = pool.photo();
    verifie (! photo->info.sons[0].tirable && photo->info.sons[1].tirable, "la boucle entiere n'est pas tiree, ses tranches oui");

    // Un one-shot n'est pas pris pour une boucle.
    const auto kick = pf::synthetiserSon (0, sr);
    juce::AudioBuffer<float> k (1, static_cast<int> (kick.size()));
    k.copyFrom (0, 0, kick.data(), static_cast<int> (kick.size()));
    pf::Pool p2;
    p2.ajouterAudio ("kick", k, sr, r);
    verifie (p2.nb() == 1 && p2.son (0).genre == pf::Genre::oneShot, "un one-shot reste un one-shot");
}

//==============================================================================
void testTags()
{
    std::printf ("Tags automatiques\n");
    int bons = 0;
    juce::String detail;
    for (int i = 0; i < pf::nbSonsSynth; ++i)
    {
        const auto v = pf::synthetiserSon (i, 48000.0);
        const auto c = pf::analyser (v.data(), static_cast<int> (v.size()), 48000.0);
        const auto t = pf::classer (c);
        bons += t == pf::tagSynth (i) ? 1 : 0;
        detail << pf::nomTag (t) << (t == pf::tagSynth (i) ? "" : "(!)") << " ";
    }
    verifie (bons >= 6, "tags des sons synthetises", detail);

    // Kit d'usine (sons enregistres, tires des boucles de yoy) : tous lus, et le classement automatique
    // retrouve la plupart des tags choisis a l'oreille.
    pf::Pool pool;
    pool.ajouterUsine();
    int lus = 0, classables = 0;
    bons = 0;
    detail.clear();
    for (int i = 0; i < pool.nb(); ++i)
    {
        const auto& s = pool.son (i);
        const auto* src = pool.source (s.source);
        if (src == nullptr || src->audio == nullptr || src->audio->getNumSamples() < 500)
            continue;
        ++lus;
        if (s.tag == pf::Tag::glitch)
            continue; // categorie choisie a la main : l'analyse ne la propose jamais
        ++classables;
        const auto& a = *src->audio;
        std::vector<float> m (static_cast<size_t> (a.getNumSamples()), 0.0f);
        for (int ch = 0; ch < a.getNumChannels(); ++ch)
            for (int j = 0; j < a.getNumSamples(); ++j)
                m[static_cast<size_t> (j)] += a.getSample (ch, j) / static_cast<float> (a.getNumChannels());
        const auto t = pf::classer (pf::analyser (m.data(), static_cast<int> (m.size()), src->sr));
        bons += t == s.tag ? 1 : 0;
        if (t != s.tag)
            detail << s.nom << "=" << pf::nomTag (t) << " ";
    }
    verifie (pool.nb() == pf::nbSonsUsine && lus == pf::nbSonsUsine, "kit d'usine lu en entier", juce::String (lus) + " / " + juce::String (pf::nbSonsUsine) + " sons");
    verifie (bons * 10 >= classables * 7, "tags du kit d'usine retrouves (70 % au moins)",
             juce::String (bons) + " / " + juce::String (classables) + (detail.isEmpty() ? juce::String() : " ; ecarts : " + detail));
}

//==============================================================================
void testRendu (const juce::File& dossier)
{
    std::printf ("Rendu hors ligne\n");
    pf::Pool pool;
    const auto photo = poolUsine (pool);
    pf::ParamsGen pg;
    pg.densite = 0.7f;
    pg.complexite = 0.6f;
    auto f = std::make_unique<pf::Fill>();
    pf::generer (*f, pg, photo->info, 2024u);

    pf::ReglagesMaster m;
    m.compOn = m.ottOn = m.satOn = m.revOn = true;
    m.satDrive = 18.0f;
    m.sortieDb = 12.0f; // pousse tout dans le limiteur
    pf::OptionsRendu o;
    o.bpm = 120.0;
    const auto a = pf::rendreFill (*f, *photo, m, o);
    const auto b = pf::rendreFill (*f, *photo, m, o);

    bool fini = true, pareil = a.getNumSamples() == b.getNumSamples();
    float crete = 0.0f;
    double energie = 0.0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
        {
            const float x = a.getSample (c, i);
            fini = fini && std::isfinite (x);
            crete = std::max (crete, std::abs (x));
            energie += static_cast<double> (x) * x;
            if (pareil)
                pareil = egal (x, b.getSample (c, i));
        }
    verifie (fini, "rendu fini (aucun NaN)");
    verifie (energie > 1.0, "rendu non vide");
    verifie (crete <= 1.0f && crete <= juce::Decibels::decibelsToGain (-0.3f) + 1.0e-4f, "rendu sous le plafond du limiteur",
             juce::String (juce::Decibels::gainToDecibels (crete), 2) + " dBFS");
    verifie (pareil, "deux rendus identiques au bit pres");

    // Haas par coup : un seul coup, 10 ms -> la droite part 480 echantillons apres la gauche.
    {
        auto un = std::make_unique<pf::Fill>();
        *un = *f;
        un->nbCoups = 1;
        un->coups[0].tic = 0;
        un->coups[0].ratchet = 1;
        un->coups[0].haas = 10.0f;
        un->coups[0].envS = 1.0f;
        pf::ReglagesMaster neutre;
        neutre.tsOn = neutre.eqOn = neutre.compOn = neutre.ottOn = neutre.satOn = neutre.revOn = neutre.haasOn = neutre.clipOn = false;
        neutre.limOn = false;
        const auto h = pf::rendreFill (*un, *photo, neutre, o);
        auto debut = [&] (int c) {
            float crete = 0.0f;
            for (int i = 0; i < h.getNumSamples(); ++i)
                crete = std::max (crete, std::abs (h.getSample (c, i)));
            for (int i = 0; i < h.getNumSamples(); ++i)
                if (std::abs (h.getSample (c, i)) > 0.1f * crete)
                    return i;
            return -1;
        };
        const int ecart = debut (1) - debut (0);
        verifie (std::abs (ecart - 480) <= 10, "Haas par coup : un canal en retard", juce::String (ecart) + " echantillons");
        // Maintien a 0 : le son s'eteint plus tot qu'avec maintien a 1.
        un->coups[0].haas = 0.0f;
        const auto plein = pf::rendreFill (*un, *photo, neutre, o);
        un->coups[0].envS = 0.0f;
        const auto pointu = pf::rendreFill (*un, *photo, neutre, o);
        double ep = 0.0, eq = 0.0;
        for (int i = 0; i < std::min (plein.getNumSamples(), pointu.getNumSamples()); ++i)
        {
            ep += plein.getSample (0, i) * plein.getSample (0, i);
            eq += pointu.getSample (0, i) * pointu.getSample (0, i);
        }
        verifie (eq < ep && eq > 0.0, "enveloppe : maintien 0 = forme pointue, plus courte");
    }

    o.queue = false;
    const auto sec = pf::rendreFill (*f, *photo, m, o);
    const int attendu = static_cast<int> (std::ceil (f->tics * 48000.0 * 60.0 / 120.0 / pf::ticsParNoire));
    verifie (sec.getNumSamples() == attendu, "sans queue : coupe pile a la fin du fill",
             juce::String (sec.getNumSamples()) + " / " + juce::String (attendu) + " echantillons");
    verifie (a.getNumSamples() > sec.getNumSamples(), "avec queue : plus long (reverb, fin des sons)");

    // Premier coup sur le premier echantillon (latence du limiteur retiree).
    pf::ReglagesMaster neutre;
    neutre.clipOn = false;
    const auto n = pf::rendreFill (*f, *photo, neutre, o);
    int premier = -1;
    for (int i = 0; i < n.getNumSamples() && premier < 0; ++i)
        if (std::abs (n.getSample (0, i)) > 1.0e-4f)
            premier = i;
    // Le son lui-meme peut commencer par quelques echantillons tres faibles : on compare a son propre depart.
    const auto& au = photo->audio[f->coups[0].son];
    int propre = 0;
    while (au.debut + propre < au.fin && std::abs (au.g[au.debut + propre]) * 0.05f <= 1.0e-4f)
        ++propre;
    verifie (premier >= 0 && premier < propre + 48, "le premier coup tombe au debut du rendu",
             juce::String (premier) + " echantillons (son : " + juce::String (propre) + ")");

    if (dossier.getFullPathName().isNotEmpty())
    {
        // Rendus d'ecoute : sec (master eteint) et traite, a plusieurs reglages.
        dossier.createDirectory();
        auto ecrire = [&dossier] (const juce::String& nom, const juce::AudioBuffer<float>& x) {
            juce::WavAudioFormat wav;
            auto fichier = dossier.getChildFile (nom);
            fichier.deleteFile();
            pf::ecrireAudio (wav, fichier.createOutputStream(), x, 48000.0, 24);
        };
        pf::ReglagesMaster traite;
        traite.tsOn = true;
        traite.tsAttaque = 0.4f;
        traite.compOn = true;
        traite.ottOn = true;
        traite.ottMix = 0.35f;
        traite.satOn = true;
        traite.satDrive = 8.0f;
        traite.revOn = true;
        traite.revMix = 0.18f;
        traite.eqOn = true;
        traite.eqB2Gain = 3.0f;
        pf::OptionsRendu ro;
        ro.bpm = 120.0;
        for (auto [dens, comp] : { std::pair<float, float> { 0.3f, 0.2f }, { 0.8f, 0.8f } })
        {
            pg = {};
            pg.densite = dens;
            pg.complexite = comp;
            pg.longueur = 3;
            pg.ratchetProb = 0.3f;
            pf::generer (*f, pg, photo->info, 4242u);
            const auto nom = "densite" + juce::String (juce::roundToInt (dens * 100)) + "_complexite" + juce::String (juce::roundToInt (comp * 100));
            ecrire (nom + "_sec.wav", pf::rendreFill (*f, *photo, neutre, ro));
            ecrire (nom + "_traite.wav", pf::rendreFill (*f, *photo, traite, ro));
        }
        // Meme fill, courbes pitch et tightness tirees aux des ; Haas et clipper en plus sur le traite.
        pf::aleaPitchs (*f, 7u);
        pf::aleaSerres (*f, 7u);
        traite.haasRetard = 12.0f;
        traite.clipEntree = 6.0f;
        traite.clipSeuil = -3.0f;
        traite.clipGenou = 0.4f;
        ecrire ("courbes_pitch_tightness_sec.wav", pf::rendreFill (*f, *photo, neutre, ro));
        ecrire ("courbes_pitch_tightness_traite.wav", pf::rendreFill (*f, *photo, traite, ro));
        // Vague 2 : courbe Haas par pas (sec).
        pf::aleaHaas (*f, 7u);
        ecrire ("vague2_haas_par_pas_sec.wav", pf::rendreFill (*f, *photo, neutre, ro));
        // Vague 3 : tilt +5 dB (plus brillant) et -5 dB (plus sombre), puis un fill en Mix T (ternaire).
        auto tilt = neutre;
        tilt.tiltPente = 5.0f;
        ecrire ("vague3_tilt_plus5.wav", pf::rendreFill (*f, *photo, tilt, ro));
        tilt.tiltPente = -5.0f;
        ecrire ("vague3_tilt_moins5.wav", pf::rendreFill (*f, *photo, tilt, ro));
        {
            pf::ParamsGen pt;
            pt.densite = 0.7f;
            pt.complexite = 0.7f;
            pt.grille = static_cast<int> (pf::Grille::mixteT);
            pf::generer (*f, pt, photo->info, 4242u);
            ecrire ("vague3_mix_ternaire_sec.wav", pf::rendreFill (*f, *photo, neutre, ro));
            ecrire ("vague3_mix_ternaire_traite.wav", pf::rendreFill (*f, *photo, traite, ro));
        }
        // Vague 5 : chaque preset d'usine, tel que le plugin le joue (chaine master du preset), et un fill a
        // ratchets dont les repetitions ont leurs accents (decrescendo) contre le meme fill sans.
        {
            auto ppTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
            auto& pp = *ppTas;
            const auto noms = PluginProcessor::presetsUsine();
            for (int i = 1; i < noms.size(); ++i)
                if (pp.chargerPresetUsine (i))
                {
                    double srp = 48000.0;
                    const auto x = pp.rendreFillCourant (true, srp);
                    juce::WavAudioFormat wav;
                    auto fichier = dossier.getChildFile ("vague5_preset_" + noms[i].replaceCharacter (' ', '_') + ".wav");
                    fichier.deleteFile();
                    pf::ecrireAudio (wav, fichier.createOutputStream(), x, srp, 24);
                }
            pf::ParamsGen p5;
            p5.densite = 0.5f;
            p5.complexite = 0.7f;
            p5.ratchetProb = 1.0f;
            pf::generer (*f, p5, photo->info, 55u);
            ecrire ("vague5_ratchets_accent_du_pas.wav", pf::rendreFill (*f, *photo, neutre, ro));
            for (int i = 0; i < f->nbCoups; ++i)
                for (int k = 1; k < 4; ++k)
                    f->coups[i].accentRatchet[k] = std::max (0.05f, f->accentA (f->coups[i].tic) * (1.0f - 0.3f * static_cast<float> (k)));
            ecrire ("vague5_ratchets_decrescendo.wav", pf::rendreFill (*f, *photo, neutre, ro));
        }

        // Vague 4 : un fill de 4 mesures (sec, traite), le pitch du kit (-5 et +7 demi-tons), mono contre poly.
        {
            pf::ParamsGen p4;
            p4.densite = 0.55f;
            p4.complexite = 0.6f;
            p4.longueur = 4;
            pf::generer (*f, p4, photo->info, 2026u);
            ecrire ("vague4_4mesures_sec.wav", pf::rendreFill (*f, *photo, neutre, ro));
            ecrire ("vague4_4mesures_traite.wav", pf::rendreFill (*f, *photo, traite, ro));
            p4.longueur = 3;
            pf::generer (*f, p4, photo->info, 2026u);
            auto rp = ro;
            rp.pitchKit = -5.0f;
            ecrire ("vague4_pitch_kit_moins5.wav", pf::rendreFill (*f, *photo, neutre, rp));
            rp.pitchKit = 7.0f;
            ecrire ("vague4_pitch_kit_plus7.wav", pf::rendreFill (*f, *photo, neutre, rp));
            // Mono : kicks et toms serres, les queues ne s'empilent plus.
            auto info = photo->info;
            for (int i = 0; i < info.nb; ++i)
                info.sons[i].tirable = info.sons[i].tirable && (info.sons[i].tag == pf::Tag::kick || info.sons[i].tag == pf::Tag::tom);
            pf::ParamsGen pm;
            pm.densite = 0.9f;
            pm.complexite = 0.5f;
            pm.longueur = 3;
            pf::generer (*f, pm, info, 77u);
            ecrire ("vague4_poly.wav", pf::rendreFill (*f, *photo, neutre, ro));
            auto rm = ro;
            rm.mono = true;
            ecrire ("vague4_mono.wav", pf::rendreFill (*f, *photo, neutre, rm));
        }
        std::printf ("  rendus d'ecoute dans %s\n", dossier.getFullPathName().toRawUTF8());
    }
}

//==============================================================================
void testEtat()
{
    std::printf ("Etat du projet\n");
    // Un son ajoute (pas d'usine) revient apres sauvegarde / rechargement, audio compris (FLAC 24 bits).
    auto aTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
    auto& a = *aTas;
    juce::AudioBuffer<float> son (2, 4800);
    for (int i = 0; i < 4800; ++i)
    {
        son.setSample (0, i, 0.5f * std::sin (static_cast<float> (i) * 0.05f) * std::exp (-static_cast<float> (i) / 900.0f));
        son.setSample (1, i, 0.4f * std::sin (static_cast<float> (i) * 0.07f) * std::exp (-static_cast<float> (i) / 900.0f));
    }
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("patafill_test.wav");
    {
        tmp.deleteFile();
        juce::WavAudioFormat wav;
        pf::ecrireAudio (wav, tmp.createOutputStream(), son, 48000.0, 24);
    }
    const auto err = a.ajouterFichiers ({ tmp.getFullPathName() });
    const int nb = a.pool().nb();
    a.modifierSon (nb - 1, [] (pf::Son& s) { s.poids = 0.3f; s.reglages.pitch = { 2.0f, 1.0f }; }, true);
    a.generer (4321u, false);
    juce::MemoryBlock etat;
    a.getStateInformation (etat);

    auto bTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
    auto& b = *bTas;
    b.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
    bool memeAudio = false;
    if (b.pool().nb() == nb)
    {
        const auto* src = b.pool().source (b.pool().son (nb - 1).source);
        memeAudio = src != nullptr && src->audio->getNumSamples() == 4800 && std::abs (src->audio->getSample (1, 100) - son.getSample (1, 100)) < 1.0e-5f;
    }
    verifie (err.isEmpty() && memeAudio, "pool retrouve avec son audio", juce::String (nb) + " sons, " + juce::String (etat.getSize() / 1024) + " Ko");
    verifie (b.pool().nb() == nb && std::abs (b.pool().son (nb - 1).poids - 0.3f) < 1.0e-6f && egal (b.pool().son (nb - 1).reglages.pitch.alea, 1.0f),
             "poids et reglages par son retrouves");
    verifie (b.fillCourant().seed == 4321u && memesCoups (a.fillCourant(), b.fillCourant()), "fill courant retrouve");
    tmp.deleteFile();

    // Preset sans pool : les reglages vont aux sons de meme nom, le pool ne change pas.
    const auto preset = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("patafill_test.patafill");
    a.sauverPreset (preset, false);
    auto cTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
    auto& c = *cTas;
    const int nbAvant = c.pool().nb();
    verifie (c.chargerPreset (preset) && c.pool().nb() == nbAvant, "preset sans pool : le pool reste");
    preset.deleteFile();
}
} // namespace

//==============================================================================
void testCourbes()
{
    std::printf ("Courbes, pad en direct, des\n");
    pf::Pool pool;
    const auto photo = poolUsine (pool);
    auto a = std::make_unique<pf::Fill>();
    auto b = std::make_unique<pf::Fill>();
    pf::ParamsGen pg;

    // Densite en direct : les coups d'une densite basse restent a densite haute (meme graine).
    int gardes = 0, total = 0;
    for (std::uint32_t seed = 1; seed <= 40; ++seed)
    {
        pg.densite = 0.35f;
        pf::generer (*a, pg, photo->info, seed);
        pg.densite = 0.75f;
        pf::generer (*b, pg, photo->info, seed);
        for (int i = 0; i < a->nbCoups; ++i)
        {
            ++total;
            for (int j = 0; j < b->nbCoups; ++j)
                if (b->coups[j].tic == a->coups[i].tic)
                {
                    ++gardes;
                    break;
                }
        }
    }
    const float part = total > 0 ? static_cast<float> (gardes) / static_cast<float> (total) : 0.0f;
    verifie (part > 0.8f, "pad : les coups restent quand la densite monte", juce::String (part * 100.0f, 1) + " %");

    // Des : deterministes, dans les bornes, et les courbes survivent a l'etat.
    pg = {};
    pf::generer (*a, pg, photo->info, 99u);
    verifie (a->pitchs[0] == 0.0f && a->serres[0] == 0.0f, "courbes pitch et tightness plates par defaut");
    pf::aleaPitchs (*a, 5u);
    pf::aleaSerres (*a, 5u);
    pf::aleaAccents (*a, 4, 5u);
    *b = *a;
    pf::generer (*b, pg, photo->info, 99u);
    pf::aleaPitchs (*b, 5u);
    pf::aleaSerres (*b, 5u);
    pf::aleaAccents (*b, 4, 5u);
    bool bornes = true, entiers = true, varie = false;
    for (int i = 0; i < a->nbAccents; ++i)
    {
        bornes = bornes && std::abs (a->pitchs[i]) <= 12.0f && std::abs (a->serres[i]) <= 1.0f && a->accents[i] > 0.0f && a->accents[i] <= 1.0f;
        entiers = entiers && a->pitchs[i] == std::round (a->pitchs[i]);
        varie = varie || a->pitchs[i] != 0.0f;
    }
    verifie (bornes && entiers && varie, "des : courbes dans les bornes, pitch en demi-tons");
    verifie (std::memcmp (a->pitchs, b->pitchs, sizeof (a->pitchs)) == 0 && std::memcmp (a->serres, b->serres, sizeof (a->serres)) == 0
                 && memesCoups (*a, *b),
             "des : meme graine = memes courbes");

    a->coups[0].pitchRatchet[2] = 7.0f;
    a->coups[0].serreRatchet[1] = -0.5f;
    pf::fillDepuis (pf::fillEnArbre (*a), *b, photo->info.nb);
    bool memes = a->nbAccents == b->nbAccents && b->coups[0].pitchRatchet[2] == 7.0f && b->coups[0].serreRatchet[1] == -0.5f;
    for (int i = 0; i < a->nbAccents; ++i)
        memes = memes && a->pitchs[i] == b->pitchs[i] && std::abs (a->serres[i] - b->serres[i]) < 1.0e-5f;
    verifie (memes, "courbes et ratchets retrouves apres etat");

    // Pad en direct : meme grille = courbes gardees.
    pg.densite = 0.9f;
    pf::generer (*b, pg, photo->info, a->seed);
    pf::garderCourbes (*b, *a);
    verifie (b->nbAccents == a->nbAccents && std::memcmp (a->pitchs, b->pitchs, sizeof (a->pitchs)) == 0
                 && std::memcmp (a->accents, b->accents, sizeof (float) * static_cast<size_t> (a->nbAccents)) == 0,
             "pad : courbes gardees");

    // Remplacer un son : tous ses coups changent, les autres non.
    const int ancien = a->coups[0].son;
    int nouveau = (ancien + 1) % photo->info.nb;
    *b = *a;
    pf::remplacerSon (*b, ancien, nouveau, photo->info);
    bool ok = true;
    for (int i = 0; i < a->nbCoups; ++i)
        ok = ok && b->coups[i].son == (a->coups[i].son == ancien ? nouveau : a->coups[i].son);
    verifie (ok, "lanes : remplacer un son");

    // Sons max.
    pg = {};
    pg.complexite = 1.0f;
    pg.sonsMax = 3;
    int pire = 0;
    for (std::uint32_t seed = 1; seed <= 30; ++seed)
    {
        pf::generer (*a, pg, photo->info, seed);
        bool vu[pf::maxSons] {};
        int n = 0;
        for (int i = 0; i < a->nbCoups; ++i)
            if (! vu[a->coups[i].son])
            {
                vu[a->coups[i].son] = true;
                ++n;
            }
        pire = std::max (pire, n);
    }
    verifie (pire <= 3, "sons max respecte", juce::String (pire) + " sons au plus");

    // Un seul coup par pas, pasLibre et coupA.
    bool unParPas = true;
    for (std::uint32_t seed = 1; seed <= 30; ++seed)
    {
        pg = {};
        pg.densite = 1.0f;
        pg.complexite = 1.0f;
        pf::generer (*a, pg, photo->info, seed);
        for (int i = 0; i < a->nbCoups; ++i)
            unParPas = unParPas && pf::coupA (*a, a->coups[i].tic, i) < 0;
        pf::muter (*b, *a, 1.0f, pg, photo->info, seed + 7u);
        for (int i = 0; i < b->nbCoups; ++i)
            unParPas = unParPas && pf::coupA (*b, b->coups[i].tic, i) < 0;
    }
    verifie (unParPas, "un seul coup par pas (generation et mutation)");
    pf::generer (*a, {}, photo->info, 3u);
    const int libre = pf::pasLibre (*a, 0);
    verifie (libre < 0 || pf::coupA (*a, libre) < 0, "pas libre vraiment libre");

    // Options de generation : courbes tirees seulement si demandees, deterministes.
    pg = {};
    pf::generer (*a, pg, photo->info, 11u);
    bool plates = true;
    for (int i = 0; i < a->nbAccents; ++i)
        plates = plates && a->pitchs[i] == 0.0f && a->serres[i] == 0.0f && a->haass[i] == 0.0f;
    pg.genPitch = pg.genSerre = pg.genHaas = true;
    pf::generer (*a, pg, photo->info, 11u);
    pf::generer (*b, pg, photo->info, 11u);
    bool tirees = false, haasBornes = true;
    for (int i = 0; i < a->nbAccents; ++i)
    {
        tirees = tirees || a->haass[i] != 0.0f;
        haasBornes = haasBornes && std::abs (a->haass[i]) <= pf::bornes::haasMax;
    }
    verifie (plates && tirees && haasBornes && std::memcmp (a->haass, b->haass, sizeof (a->haass)) == 0
                 && std::memcmp (a->pitchs, b->pitchs, sizeof (a->pitchs)) == 0,
             "options : courbes pitch, serre, Haas tirees a la generation");
    a->haass[0] = -7.5f;
    pf::fillDepuis (pf::fillEnArbre (*a), *b, photo->info.nb);
    verifie (b->haass[0] == -7.5f, "courbe Haas retrouvee apres etat");
}

void testMaster()
{
    std::printf ("Chaine master\n");
    // Clipper : courbe continue, plafonnee, genou neutre a 0.
    float saut = 0.0f, crete = 0.0f;
    for (float k : { 0.0f, 0.3f, 1.0f })
    {
        float avant = 0.0f;
        for (int i = 0; i <= 4000; ++i)
        {
            const float x = static_cast<float> (i) / 1000.0f;
            const float y = pf::Clipper::statique (x, k);
            if (i > 0)
                saut = std::max (saut, std::abs (y - avant));
            avant = y;
            crete = std::max (crete, y);
        }
    }
    verifie (saut < 0.0011f && crete <= 1.0f, "clipper : courbe continue et plafonnee");
    verifie (pf::Clipper::statique (0.5f, 0.0f) == 0.5f && pf::Clipper::statique (2.0f, 0.0f) == 1.0f, "clipper : genou 0 = dur");

    // Haas : +10 ms retarde la droite de 480 echantillons a 48 kHz.
    pf::Haas h;
    h.prepare (48000.0);
    const int n = 48000;
    int picG = -1, picD = -1;
    float mg = 0.0f, md = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float g = i == 24000 ? 1.0f : 0.0f, d = g;
        h.traite (g, d, 10.0f);
        if (g > mg) { mg = g; picG = i; }
        if (d > md) { md = d; picD = i; }
    }
    verifie (picG == 24000 && std::abs (picD - 24480) <= 1, "Haas : retard d'un cote", juce::String (picD - picG) + " echantillons");

    // Ordre des modules.
    verifie (pf::ordreValide (pf::ordreDefaut) && ! pf::ordreValide (0x0ull) && pf::ordreValide (0x9801234567ull)
                 && ! pf::ordreValide (0x801234567ull) && pf::moduleA (pf::ordreDefaut, 0) == static_cast<int> (pf::Module::hauteur)
                 && pf::moduleA (pf::ordreDefaut, 7) == static_cast<int> (pf::Module::tilt),
             "ordre des effets valide (10 modules, hauteur en tete, tilt apres la reverb)");
    verifie (pf::ordreDepuisEtat (0x01234567) == 0x0123495678ull && pf::ordreDepuisEtat (0x76543210) == pf::ordreDefaut
                 && pf::ordreDepuisEtat (0x765432108) == pf::ordreDefaut && pf::ordreDepuisEtat (0x11111111) == pf::ordreDefaut,
             "anciens ordres (8 et 9 modules) convertis");

    // Random des effets : regles respectees, chaos 0 = rien ne bouge (hors valeurs fixes), deterministe.
    {
        bool regles = true;
        for (std::uint32_t gr = 1; gr <= 200; ++gr)
            for (const auto& t : pf::tirerEffets (1.0f, gr))
            {
                const juce::String id (t.id);
                regles = regles && std::isfinite (t.valeur) && ! id.startsWith ("lim") && ! id.startsWith ("clip") && ! id.startsWith ("eq")
                         && ! id.startsWith ("tilt") && ! id.startsWith ("pitch"); // tilt et pitch hors de Random (vague 4)
                if (id == pf::ids::compSeuil) regles = regles && t.valeur >= -15.0f;
                if (id == pf::ids::compRatio) regles = regles && t.valeur >= 1.0f && t.valeur <= 3.0f;
                if (id == pf::ids::revMix) regles = regles && t.valeur <= 20.0f;
                if (id == pf::ids::revTaille) regles = regles && t.valeur <= 50.0f;
                if (id == pf::ids::revDuree) regles = regles && t.valeur <= 0.5f;
                if (id == pf::ids::satMix) regles = regles && t.valeur == 50.0f;
            }
        const auto a1 = pf::tirerEffets (0.4f, 9u), a2 = pf::tirerEffets (0.4f, 9u);
        bool memes = a1.size() == a2.size();
        for (size_t i = 0; memes && i < a1.size(); ++i)
            memes = a1[i].valeur == a2[i].valeur;
        float pitch0 = 1.0f;
        for (const auto& t : pf::tirerEffets (0.0f, 5u))
            if (juce::String (t.id) == pf::ids::tsAttaque)
                pitch0 = t.valeur;
        verifie (regles && memes && pitch0 == 0.0f, "Random effets : regles, chaos 0 neutre, deterministe");
    }
    {
        auto ppTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
        auto& pp = *ppTas;
        pp.definirOrdreEffets (0x801234567ull);
        pp.effetsAuHasard();
        pp.effetsAuDepart();
        bool depart = pp.ordreEffets() == pf::ordreDefaut;
        for (const auto* id : pf::idsEffets())
            if (auto* prm = pp.apvts.getParameter (id))
                depart = depart && std::abs (prm->getValue() - prm->getDefaultValue()) < 1.0e-6f;
        verifie (depart, "Reset effets : tout au depart, ordre compris");
    }

    // Hauteur : neutre a 0, decale la frequence sinon.
    {
        pf::Master ma;
        ma.prepare (48000.0, 512);
        pf::ReglagesMaster r;
        r.tsOn = r.eqOn = r.compOn = r.ottOn = r.satOn = r.revOn = r.haasOn = r.clipOn = false;
        r.limOn = false;
        std::vector<float> g (48000), d (48000), g0;
        for (int i = 0; i < 48000; ++i)
            g[i] = d[i] = 0.3f * std::sin (6.2831853f * 1000.0f * static_cast<float> (i) / 48000.0f);
        g0 = g;
        auto passe = [&] (const pf::ReglagesMaster& rr) {
            auto neuf = std::make_unique<pf::Master>(); // une chaine neuve par passe (etat identique)
            neuf->prepare (48000.0, 512);
            neuf->process (g.data(), d.data(), 48000, rr);
        };
        r.pitchOn = false;
        passe (r);
        const auto eteint = g;
        g = g0; d = g0;
        r.pitchOn = true;
        passe (r);
        float ecart = 0.0f;
        for (int i = 0; i < 48000; ++i)
            ecart = std::max (ecart, std::abs (g[(size_t) i] - eteint[(size_t) i]));
        verifie (ecart < 1.0e-4f, "hauteur a 0 : signal inchange", juce::String (ecart, 6));
        // Frequency shifter +200 Hz : passages par zero d'un sinus a 1200 Hz.
        auto frequence = [&] {
            int z = 0;
            for (int i = 24000; i < 47999; ++i)
                if ((g[(size_t) i] <= 0.0f) != (g[(size_t) i + 1] <= 0.0f))
                    ++z;
            return static_cast<float> (z) * 0.5f / (23999.0f / 48000.0f);
        };
        g = g0; d = g0;
        r.pitchFreq = 200.0f;
        passe (r);
        const float f1 = frequence();
        g = g0; d = g0;
        r.pitchFreq = 0.0f;
        r.pitchMode = 1;
        r.pitchDemi = 12.0f;
        ma.prepare (48000.0, 512);
        ma.process (g.data(), d.data(), 48000, r); // premier passage : le mode change en douceur
        g = g0; d = g0;
        ma.process (g.data(), d.data(), 48000, r);
        const float f2 = frequence();
        verifie (std::abs (f1 - 1200.0f) < 15.0f && std::abs (f2 - 2000.0f) < 60.0f, "hauteur : frequency et pitch shifter",
                 juce::String (f1, 0) + " Hz / " + juce::String (f2, 0) + " Hz");
    }

    // Tilt : neutre a 0 (somme exacte), +6 dB monte les aigus et baisse les graves autour de 800 Hz.
    {
        auto niveau = [] (float freq, float pente, bool on = true) {
            auto ma = std::make_unique<pf::Master>();
            ma->prepare (48000.0, 512);
            pf::ReglagesMaster r;
            r.tsOn = r.eqOn = r.compOn = r.ottOn = r.satOn = r.revOn = r.haasOn = r.clipOn = r.limOn = r.pitchOn = false;
            r.tiltPente = pente;
            r.tiltOn = on;
            std::vector<float> g (48000), d (48000);
            for (int i = 0; i < 48000; ++i)
                g[(size_t) i] = d[(size_t) i] = 0.1f * std::sin (6.2831853f * freq * static_cast<float> (i) / 48000.0f);
            ma->process (g.data(), d.data(), 48000, r);
            float c = 0.0f;
            for (int i = 24000; i < 48000; ++i)
                c = std::max (c, std::abs (g[(size_t) i]));
            return std::make_pair (20.0f * std::log10 (c / 0.1f), g);
        };
        const auto sec = niveau (1000.0f, 0.0f, false), neutre0 = niveau (1000.0f, 0.0f);
        float ecart = 0.0f;
        for (size_t i = 0; i < sec.second.size(); ++i)
            ecart = std::max (ecart, std::abs (sec.second[i] - neutre0.second[i]));
        const auto neutre = std::make_pair (0.0f, ecart);
        const auto aigu = niveau (8000.0f, 6.0f), grave = niveau (60.0f, 6.0f);
        verifie (neutre.second < 1.0e-5f && aigu.first > 1.5f && grave.first < -2.0f, "tilt : neutre a 0, bascule a +6 dB",
                 juce::String (neutre.second, 7) + " / aigus " + juce::String (aigu.first, 1) + " dB / graves " + juce::String (grave.first, 1) + " dB");
    }
}

void testVague3()
{
    std::printf ("Vague 3\n");
    pf::InfoPool pool;
    pool.nb = 7;
    for (int i = 0; i < 7; ++i)
    {
        pool.sons[i].tag = pf::tagSynth (i);
        pool.sons[i].tirable = true;
    }
    // Mix T : seulement des cases de triolet ; Mix : seulement binaire.
    {
        pf::ParamsGen p;
        p.densite = 1.0f;
        p.complexite = 0.8f;
        bool ternaire = true, binaire = true;
        for (std::uint32_t seed = 1; seed <= 40; ++seed)
        {
            pf::Fill f;
            p.grille = static_cast<int> (pf::Grille::mixteT);
            pf::generer (f, p, pool, seed);
            for (int i = 0; i < f.nbCoups; ++i)
                ternaire = ternaire && f.coups[i].tic % 2 == 0 && 24 % f.coups[i].duree != 0 ? ternaire : ternaire && (f.coups[i].duree == 8 || f.coups[i].duree == 4 || f.coups[i].duree == 2);
            p.grille = static_cast<int> (pf::Grille::mixte);
            pf::generer (f, p, pool, seed);
            for (int i = 0; i < f.nbCoups; ++i)
                binaire = binaire && (f.coups[i].duree == 12 || f.coups[i].duree == 6 || f.coups[i].duree == 3);
        }
        verifie (ternaire && binaire, "grilles Mix (binaire) et Mix T (ternaire)");
    }
    // Types decoches : la generation ne les tire plus.
    {
        auto pl = pool;
        for (int i = 0; i < pl.nb; ++i)
            pl.sons[i].tirable = pl.sons[i].tag == pf::Tag::tom;
        bool queToms = true;
        int n = 0;
        for (std::uint32_t seed = 1; seed <= 30; ++seed)
        {
            pf::Fill f;
            pf::generer (f, pf::ParamsGen(), pl, seed);
            n += f.nbCoups;
            for (int i = 0; i < f.nbCoups; ++i)
                queToms = queToms && pl.sons[f.coups[i].son].tag == pf::Tag::tom;
        }
        verifie (queToms && n > 0, "seulement Tom coche : que des toms", juce::String (n) + " coups");
    }
    // Generation locale : hors de la plage, rien ne bouge ; dans la plage, les coups viennent du nouveau fill.
    {
        pf::Fill a, b, out;
        pf::ParamsGen p;
        p.densite = 0.8f;
        pf::generer (a, p, pool, 11);
        pf::generer (b, p, pool, 977);
        pf::fusionnerPlage (out, a, b, 24, 72);
        bool dehors = true, dedans = true;
        int na = 0, nOut = 0;
        for (int i = 0; i < a.nbCoups; ++i)
            if (a.coups[i].tic < 24 || a.coups[i].tic >= 72)
                ++na;
        for (int i = 0; i < out.nbCoups; ++i)
        {
            const auto& c = out.coups[i];
            if (c.tic < 24 || c.tic >= 72)
            {
                ++nOut;
                dehors = dehors && pf::coupA (a, c.tic) >= 0 && a.coups[pf::coupA (a, c.tic)].son == c.son;
            }
            else
                dedans = dedans && pf::coupA (b, c.tic) >= 0 && b.coups[pf::coupA (b, c.tic)].son == c.son && c.tic + c.duree <= 72;
        }
        verifie (dehors && dedans && na == nOut, "generation locale : seule la selection change");
    }
    // Decoupe : les tranches identiques a plus de 95 % ne sont gardees qu'une fois.
    {
        const double sr = 48000.0;
        juce::AudioBuffer<float> boucle (1, 96000);
        boucle.clear();
        const int positions[8] = { 0, 12000, 24000, 36000, 48000, 60000, 72000, 84000 };
        const int sons[8] = { 0, 1, 0, 1, 0, 1, 0, 2 };
        for (int k = 0; k < 8; ++k)
        {
            const auto v = pf::synthetiserSon (sons[k], sr);
            for (size_t i = 0; i < v.size() && i < 12000; ++i)
                boucle.addSample (0, positions[k] + static_cast<int> (i), v[i] * 0.8f);
        }
        pf::Pool pp;
        pf::Pool::Remap r;
        pp.ajouterAudio ("boucle", boucle, sr, r);
        if (pp.nb() > 0 && pp.son (0).genre != pf::Genre::boucle)
            pp.changerGenre (0, pf::Genre::boucle, r);
        int tranches = 0;
        for (int i = 0; i < pp.nb(); ++i)
            tranches += pp.son (i).genre == pf::Genre::tranche ? 1 : 0;
        verifie (tranches == 3, "decoupe : doublons retires (3 coups differents sur 8)", juce::String (tranches) + " tranches");
    }
}

//==============================================================================
// Vague 4 : 4 mesures, Gate, Mono, edition pendant la lecture, pitch du kit.
void testVague4()
{
    std::printf ("Vague 4\n");
    pf::Pool pool;
    const auto photo = poolUsine (pool);
    const double sr = 48000.0;
    {
        pf::ParamsGen pg;
        pg.longueur = 4;
        pg.densite = 0.7f;
        auto f = std::make_unique<pf::Fill>();
        pf::generer (*f, pg, photo->info, 7u);
        int fin = 0;
        for (int i = 0; i < f->nbCoups; ++i)
            fin = std::max (fin, static_cast<int> (f->coups[i].tic));
        verifie (f->tics == 384 && fin >= 288 && f->nbAccents == 64, "longueur 4 mesures (4/4)", juce::String (f->tics) + " tics, dernier coup " + juce::String (fin));
    }
    // Le son le plus long du kit (decay ouvert) : sert de note tenue.
    int long_ = 0;
    for (int i = 0; i < photo->info.nb; ++i)
        if (photo->audio[i].fin - photo->audio[i].debut > photo->audio[long_].fin - photo->audio[long_].debut)
            long_ = i;
    auto fillDe = [long_] (std::initializer_list<int> tics) {
        auto f = std::make_unique<pf::Fill>();
        f->tics = 96;
        f->caseTics = 6;
        f->nbAccents = 16;
        for (int i = 0; i < 16; ++i)
            f->accents[i] = 1.0f;
        for (int t : tics)
        {
            auto& c = f->coups[f->nbCoups++];
            c.tic = static_cast<std::int16_t> (t);
            c.duree = 6;
            c.son = static_cast<std::uint8_t> (long_);
        }
        return f;
    };
    std::vector<float> g (48000), d (48000);
    auto joue = [&] (pf::Lecteur& l, int n) {
        std::fill (g.begin(), g.end(), 0.0f);
        std::fill (d.begin(), d.end(), 0.0f);
        float crete = 0.0f;
        for (int pos = 0; pos < n; pos += 256)
        {
            const int k = std::min (256, n - pos);
            l.process (g.data(), d.data(), k, *photo);
            for (int i = 0; i < k; ++i)
                crete = std::max (crete, std::abs (g[static_cast<size_t> (i)]));
            std::fill (g.begin(), g.begin() + k, 0.0f);
            std::fill (d.begin(), d.begin() + k, 0.0f);
        }
        return crete;
    };
    {
        auto l = std::make_unique<pf::Lecteur>();
        l->prepare (sr);
        auto f = fillDe ({ 0, 24, 48 });
        l->lancer (*f, *photo, 120.0, 1.0f, 0.0f, 0);
        const float avant = joue (*l, 4800);
        l->arreter (0);
        joue (*l, 480);
        const float apres = joue (*l, 4800);
        verifie (avant > 0.01f && apres == 0.0f && ! l->joue(), "Gate : la note relachee arrete le fill (5 ms)",
                 juce::String (avant, 3) + " puis " + juce::String (apres, 6));
    }
    {
        auto f = fillDe ({ 0, 3 }); // tic 3 = 62,5 ms a 120 BPM
        int voix[2] {};
        for (int m = 0; m < 2; ++m)
        {
            auto l = std::make_unique<pf::Lecteur>();
            l->prepare (sr);
            l->definirMono (m == 1);
            l->lancer (*f, *photo, 120.0, 1.0f, 0.0f, 0);
            joue (*l, 4800); // 100 ms : le deuxieme coup (62,5 ms) est parti depuis plus de 12 ms
            voix[m] = l->voixActives();
        }
        verifie (voix[0] == 2 && voix[1] == 1, "Mono : un coup eteint le precedent", juce::String (voix[0]) + " voix / mono " + juce::String (voix[1]));
    }
    {
        // Pendant la lecture, un coup ajoute plus loin est joue ; le fill inchange ne rejoue rien.
        int voix[3] {};
        for (int cas = 0; cas < 3; ++cas)
        {
            auto l = std::make_unique<pf::Lecteur>();
            l->prepare (sr);
            auto f = fillDe ({ 0 });
            l->lancer (*f, *photo, 120.0, 1.0f, 0.0f, 0);
            joue (*l, 12000); // 0,25 s
            if (cas == 1)
                l->mettreAJour (*fillDe ({ 0, 15 })); // tic 15 = 0,3125 s
            if (cas == 2)
                l->mettreAJour (*f);
            joue (*l, 7200); // jusqu'a 0,4 s : le coup du tic 15 est parti
            voix[cas] = l->voixActives();
        }
        verifie (voix[1] == voix[0] + 1 && voix[2] == voix[0], "edition pendant la lecture : entendue tout de suite",
                 juce::String (voix[0]) + " / " + juce::String (voix[1]) + " / " + juce::String (voix[2]));
    }
    {
        // Pitch du kit : +12 demi-tons, le son dure deux fois moins.
        auto f = fillDe ({ 0 });
        pf::ReglagesMaster neutre;
        int durees[2] {};
        for (int k = 0; k < 2; ++k)
        {
            pf::OptionsRendu o;
            o.sr = sr;
            o.pitchKit = k == 0 ? 0.0f : 12.0f;
            const auto a = pf::rendreFill (*f, *photo, neutre, o);
            for (int i = a.getNumSamples() - 1; i >= 0; --i)
                if (std::abs (a.getSample (0, i)) > 1.0e-4f)
                {
                    durees[k] = i;
                    break;
                }
        }
        const double r = static_cast<double> (durees[1]) / std::max (1, durees[0]);
        verifie (r > 0.4 && r < 0.65, "Pitch du kit : +12 demi-tons = son deux fois plus court", juce::String (r, 2));
    }
}

//==============================================================================
void testVague5()
{
    std::printf ("Vague 5\n");
    const double sr = 48000.0;
    pf::Pool pool;
    const auto photo = poolUsine (pool);

    // Accents des ratchets : la deuxieme repetition a son propre accent ; absent (-1), elle suit le pas.
    {
        int court = 0;
        for (int i = 0; i < photo->info.nb; ++i)
            if (photo->audio[i].fin - photo->audio[i].debut < photo->audio[court].fin - photo->audio[court].debut)
                court = i;
        float crete[2] {};
        for (int cas = 0; cas < 2; ++cas)
        {
            auto f = std::make_unique<pf::Fill>();
            f->tics = 96;
            f->caseTics = 24;
            f->nbAccents = 4;
            for (int i = 0; i < 4; ++i)
                f->accents[i] = 1.0f;
            auto& c = f->coups[f->nbCoups++];
            c.tic = 0;
            c.duree = 24; // repetition au tic 12 = 250 ms a 120 BPM
            c.ratchet = 2;
            c.son = static_cast<std::uint8_t> (court);
            c.accentRatchet[1] = cas == 0 ? -1.0f : 0.25f;
            auto l = std::make_unique<pf::Lecteur>();
            l->prepare (sr);
            l->definirMono (true); // la repetition coupe la premiere : on mesure la seconde seule
            l->lancer (*f, *photo, 120.0, 1.0f, 0.0f, 0);
            std::vector<float> g (256), d (256);
            for (int pos = 0; pos < 24000; pos += 256)
            {
                std::fill (g.begin(), g.end(), 0.0f);
                std::fill (d.begin(), d.end(), 0.0f);
                l->process (g.data(), d.data(), 256, *photo);
                if (pos >= 12000 + 960) // 20 ms apres la repetition : le fondu Mono du premier coup est fini
                    for (float x : g)
                        crete[cas] = std::max (crete[cas], std::abs (x));
            }
        }
        const float rapport = crete[0] > 0.0f ? crete[1] / crete[0] : 0.0f;
        auto f = std::make_unique<pf::Fill>();
        f->nbAccents = 1;
        f->accents[0] = 0.7f;
        f->coups[0].ratchet = 3;
        f->coups[0].accentRatchet[2] = 0.3f;
        f->nbCoups = 1;
        auto g = std::make_unique<pf::Fill>();
        pf::fillDepuis (pf::fillEnArbre (*f), *g, 128);
        verifie (rapport > 0.2f && rapport < 0.3f && std::abs (g->accentDe (g->coups[0], 1) - 0.7f) < 1.0e-5f
                     && std::abs (g->accentDe (g->coups[0], 2) - 0.3f) < 1.0e-5f,
                 "accents des ratchets : une valeur par repetition, gardee dans l'etat", juce::String (rapport, 2));
    }

    // Misc : une note tenue n'est pas une batterie ; elle joue le role d'une percussion.
    {
        const int n = static_cast<int> (1.5 * sr);
        juce::AudioBuffer<float> note (1, n);
        for (int i = 0; i < n; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (sr);
            note.setSample (0, i, 0.5f * std::exp (-1.2f * t) * std::sin (6.2831853f * 440.0f * t) * std::min (1.0f, t * 200.0f));
        }
        const auto tag = pf::classer (pf::analyser (note.getReadPointer (0), n, sr));
        pf::Pool p;
        pf::Pool::Remap r;
        p.ajouterAudio ("note", note, sr, r);
        const bool misc = p.nb() >= 1 && p.son (0).tag == pf::Tag::misc;
        p.typesGen = static_cast<std::uint8_t> (1 << static_cast<int> (pf::Tag::misc));
        auto ph = p.photo();
        pf::ParamsGen pg;
        pg.densite = 0.8f;
        auto f = std::make_unique<pf::Fill>();
        pf::generer (*f, pg, ph->info, 3u);
        bool queMisc = f->nbCoups > 0;
        for (int i = 0; i < f->nbCoups; ++i)
            queMisc = queMisc && p.son (f->coups[i].son).tag == pf::Tag::misc;
        // Etat d'avant Misc : la case Misc part cochee.
        auto v = p.enregistrer (false);
        v.removeProperty ("types_misc", nullptr);
        v.setProperty ("types_gen", 0x7F, nullptr);
        pf::Pool q;
        q.charger (v, r);
        verifie (tag == pf::Tag::misc && misc && queMisc && (q.typesGen >> static_cast<int> (pf::Tag::misc) & 1) != 0,
                 "Misc : note tenue reconnue, jouee comme une percussion, case cochee pour les anciens etats",
                 juce::String (pf::nomTag (tag)) + ", " + juce::String (f->nbCoups) + " coups");
    }

    // Sons max 1 : un seul son dans le fill.
    {
        pf::ParamsGen pg;
        pg.sonsMax = 1;
        pg.densite = 0.8f;
        pg.complexite = 1.0f;
        bool un = true;
        for (std::uint32_t seed = 1; seed < 20; ++seed)
        {
            auto f = std::make_unique<pf::Fill>();
            pf::generer (*f, pg, photo->info, seed);
            for (int i = 0; i < f->nbCoups; ++i)
                un = un && f->coups[i].son == f->coups[0].son;
        }
        verifie (un, "Sons max 1 : un seul son par fill (19 graines)");
    }

    // De d'une courbe avec une selection : seuls les pas selectionnes changent.
    {
        auto ppTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
        auto& pp = *ppTas;
        auto f = std::make_unique<pf::Fill> (pp.fillCourant());
        for (int i = 0; i < f->nbAccents; ++i)
            f->accents[i] = 0.5f;
        pp.definirFill (*f, false);
        const int pas = std::max (1, f->caseTics), debut = 4 * pas, fin = 8 * pas;
        pp.aleaCourbe (0, debut, fin);
        const auto& a = pp.fillCourant();
        bool horsIntact = a.nbAccents > 8, dedansChange = false;
        for (int i = 0; i < a.nbAccents; ++i)
        {
            const bool dedans = i * pas >= debut && i * pas < fin;
            if (dedans)
                dedansChange = dedansChange || std::abs (a.accents[i] - 0.5f) > 1.0e-4f;
            else
                horsIntact = horsIntact && std::abs (a.accents[i] - 0.5f) < 1.0e-6f;
        }
        verifie (horsIntact && dedansChange, "de d'une courbe : seulement la selection");
    }

    // Presets d'usine : ranges par dossier, tous lisibles.
    {
        const auto noms = PluginProcessor::presetsUsine();
        juce::StringArray categories;
        bool lus = noms.size() > 1;
        auto ppTas = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows (1 Mo) est trop petite
        auto& pp = *ppTas;
        for (int i = 1; i < noms.size(); ++i)
        {
            categories.addIfNotAlreadyThere (PluginProcessor::categorieUsine (i));
            lus = lus && pp.chargerPresetUsine (i) && pp.nomPreset == noms[i] && pp.fichierPreset == juce::File();
        }
        verifie (lus && categories.contains ("Drum Fill") && categories.contains ("Top Drum") && categories.contains ("Perc Loop"),
                 "presets d'usine : lisibles, ranges en dossiers", juce::String (noms.size() - 1) + " presets, " + categories.joinIntoString (" / "));
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Patafill : tests du moteur\n");
    testGeneration();
    testDecoupe();
    testTags();
    testRendu (argc > 1 ? juce::File (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])) : juce::File());
    testEtat();
    testCourbes();
    testMaster();
    testVague3();
    testVague4();
    testVague5();
    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
