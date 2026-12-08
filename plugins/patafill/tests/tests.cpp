// Tests du moteur de Patafill (lances par ctest) : generation (meme seed = meme fill), decoupe des boucles,
// rendu hors ligne, tags du kit d'usine, etat du pool. Usage : Patafill_tests [dossier-de-rendus]
#include "Fichiers.h"
#include "FillEtat.h"
#include "PluginProcessor.h"
#include "Pool.h"
#include "moteur/Analyse.h"
#include "moteur/Generateur.h"
#include "moteur/KitUsine.h"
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
        if (src == nullptr || src->audio == nullptr || src->audio->getNumSamples() < 1000)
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
    verifie (premier >= 0 && premier < 48, "le premier coup tombe au debut du rendu", juce::String (premier) + " echantillons");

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
        std::printf ("  rendus d'ecoute dans %s\n", dossier.getFullPathName().toRawUTF8());
    }
}

//==============================================================================
void testEtat()
{
    std::printf ("Etat du projet\n");
    // Un son ajoute (pas d'usine) revient apres sauvegarde / rechargement, audio compris (FLAC 24 bits).
    PluginProcessor a;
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

    PluginProcessor b;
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
    PluginProcessor c;
    const int nbAvant = c.pool().nb();
    verifie (c.chargerPreset (preset) && c.pool().nb() == nbAvant, "preset sans pool : le pool reste");
    preset.deleteFile();
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Patafill : tests du moteur\n");
    testGeneration();
    testDecoupe();
    testTags();
    testRendu (argc > 1 ? juce::File (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])) : juce::File());
    testEtat();
    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
