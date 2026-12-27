#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "LienCompost.h"
#include "StylesDS.h"

#include <droz/univers.h>

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;

/** Snapshots <-> ValueTree (etat du plugin, Galaxies, dossier de live). */
juce::ValueTree ecrireSnapshots (const std::array<cosmo::Snapshot, cosmo::nbSnapshots>& snaps)
{
    juce::ValueTree liste ("SNAPSHOTS");
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        const auto& s = snaps[(size_t) i];
        if (! s.plein)
            continue;
        juce::ValueTree v ("SNAPSHOT");
        v.setProperty ("case", i, nullptr);
        v.setProperty ("energie", s.energie, nullptr);
        juce::String bus, verrous;
        for (int b = 0; b < droz::boson::nbBus; ++b)
        {
            bus << juce::String (s.energieBus[(size_t) b], 4) << (b < droz::boson::nbBus - 1 ? " " : "");
            verrous << (s.verrous[(size_t) b] ? "1" : "0");
        }
        v.setProperty ("bus", bus, nullptr);
        v.setProperty ("verrous", verrous, nullptr);
        v.setProperty ("avec_tonalite", s.avecTonalite, nullptr);
        v.setProperty ("tonique", s.tonique, nullptr);
        v.setProperty ("mode", s.mode, nullptr);
        v.setProperty ("transposition", s.transposition, nullptr);
        v.setProperty ("fondu", s.fondu, nullptr);
        v.setProperty ("avec_partie", s.avecPartie, nullptr);
        v.setProperty ("partie_type", s.partie.type, nullptr);
        v.setProperty ("partie_nom", juce::String::fromUTF8 (s.partie.nom, (int) strnlen (s.partie.nom, sizeof (s.partie.nom))), nullptr);
        if (s.jeu.plein)
        {
            v.setProperty ("jeu", juce::String (s.jeu.densite, 4) + " " + juce::String (s.jeu.complexite, 4) + " "
                                      + juce::String (s.jeu.symetrie, 4) + " " + juce::String (s.jeu.swing, 4) + " "
                                      + juce::String (s.jeu.humain, 4) + " " + juce::String ((int) s.jeu.effets) + " "
                                      + juce::String ((int) s.jeu.clave), nullptr);
        }
        // 0.8 : la carte Idee (grille, pads de la Main, rangs des pistes)
        if (s.grille >= 0)
            v.setProperty ("grille", (int) s.grille, nullptr);
        if (s.conduitePleine)
        {
            juce::String c;
            for (int k = 0; k < cosmo::nbConduite; ++k)
                c << juce::String (s.conduite[(size_t) k], 4) << (k < cosmo::nbConduite - 1 ? " " : "");
            v.setProperty ("conduite", c, nullptr);
        }
        if (s.nbRangs > 0)
        {
            juce::String r;
            for (int k = 0; k < juce::jmin ((int) s.nbRangs, cosmo::maxRangsIdee); ++k)
            {
                const auto& x = s.rangs[(size_t) k];
                r << juce::String::toHexString ((juce::int64) x.instance) << ":" << (int) x.rang << ":" << (int) x.facon << ":" << (int) x.fin << " ";
            }
            v.setProperty ("rangs", r.trim(), nullptr);
        }
        liste.appendChild (v, nullptr);
    }
    return liste;
}

std::array<cosmo::Snapshot, cosmo::nbSnapshots> lireSnapshots (const juce::ValueTree& liste)
{
    std::array<cosmo::Snapshot, cosmo::nbSnapshots> snaps {};
    for (const auto& v : liste)
    {
        const int i = (int) v.getProperty ("case", -1);
        if (i < 0 || i >= cosmo::nbSnapshots)
            continue; // case illisible : ignoree
        auto& s = snaps[(size_t) i];
        s.plein = true;
        s.energie = juce::jlimit (0.0f, 1.0f, (float) v.getProperty ("energie", 0.5f));
        const auto bus = juce::StringArray::fromTokens (v.getProperty ("bus").toString(), " ", "");
        const auto verrous = v.getProperty ("verrous").toString();
        for (int b = 0; b < droz::boson::nbBus; ++b)
        {
            s.energieBus[(size_t) b] = b < bus.size() ? juce::jlimit (0.0f, 1.0f, bus[b].getFloatValue()) : 0.5f;
            s.verrous[(size_t) b] = verrous[b] == '1' ? 1 : 0;
        }
        s.avecTonalite = (bool) v.getProperty ("avec_tonalite", false);
        s.tonique = (int8_t) juce::jlimit (0, 11, (int) v.getProperty ("tonique", 9));
        s.mode = (uint8_t) juce::jlimit (0, droz::boson::nbGammes - 1, (int) v.getProperty ("mode", 1));
        s.transposition = (int8_t) juce::jlimit (-12, 12, (int) v.getProperty ("transposition", 0));
        s.fondu = (uint8_t) juce::jlimit (0, 32, (int) v.getProperty ("fondu", 0));
        s.avecPartie = (bool) v.getProperty ("avec_partie", false);
        s.partie.type = (uint8_t) juce::jlimit (0, 7, (int) v.getProperty ("partie_type", 0));
        s.partie.nommer (v.getProperty ("partie_nom").toString().toRawUTF8());
        const auto j = juce::StringArray::fromTokens (v.getProperty ("jeu").toString(), " ", "");
        if (j.size() >= 6)
        {
            s.jeu.plein = true;
            s.jeu.densite = juce::jlimit (0.0f, 1.0f, j[0].getFloatValue());
            s.jeu.complexite = juce::jlimit (0.0f, 1.0f, j[1].getFloatValue());
            s.jeu.symetrie = juce::jlimit (0.0f, 1.0f, j[2].getFloatValue());
            s.jeu.swing = juce::jlimit (0.0f, 1.0f, j[3].getFloatValue());
            s.jeu.humain = juce::jlimit (0.0f, 1.0f, j[4].getFloatValue());
            s.jeu.effets = (uint8_t) juce::jlimit (0, 255, j[5].getIntValue());
            s.jeu.clave = (int8_t) (j.size() >= 7 ? juce::jlimit (-1, cosmo::clave::nbModeles - 1, j[6].getIntValue()) : -1);
        }
        s.grille = (int8_t) juce::jlimit (-1, cosmo::nbGrilles - 1, (int) v.getProperty ("grille", -1));
        const auto c = juce::StringArray::fromTokens (v.getProperty ("conduite").toString(), " ", "");
        s.conduitePleine = c.size() == cosmo::nbConduite;
        for (int k = 0; k < cosmo::nbConduite; ++k)
            s.conduite[(size_t) k] = s.conduitePleine ? juce::jlimit (0.0f, 1.0f, c[k].getFloatValue()) : 0.5f;
        const auto rs = juce::StringArray::fromTokens (v.getProperty ("rangs").toString(), " ", "");
        s.nbRangs = 0;
        for (const auto& r : rs)
        {
            const auto t = juce::StringArray::fromTokens (r, ":", "");
            if (t.size() != 4 || s.nbRangs >= cosmo::maxRangsIdee)
                continue;
            auto& x = s.rangs[(size_t) s.nbRangs++];
            x.instance = (uint64_t) t[0].getHexValue64() & 0xffffffffffffull;
            x.rang = (uint8_t) juce::jlimit (0, 5, t[1].getIntValue());
            x.facon = (uint8_t) juce::jlimit (0, (int) droz::boson::v2::Facon::nb - 1, t[2].getIntValue());
            x.fin = (uint8_t) juce::jlimit (0, (int) droz::boson::v2::FinPhrase::nb - 1, t[3].getIntValue());
        }
    }
    return snaps;
}

/** Grilles <-> ValueTree : une grille neuve (4 mesures vides) n'est pas ecrite. */
void ecrireGrilles (juce::ValueTree& vg, const std::array<cosmo::Grille, cosmo::nbGrilles>& gs)
{
    for (int i = 0; i < cosmo::nbGrilles; ++i)
    {
        const auto& gr = gs[(size_t) i];
        if (gr.nb == 0)
            continue;
        bool neuve = gr.nb == 4;
        for (int k = 0; neuve && k < 4; ++k)
            neuve = gr.pas[(size_t) k].degre == 0 && gr.pas[(size_t) k].duree == cosmo::ticksMesure;
        if (neuve)
            continue; // une grille neuve n'a pas besoin d'etre gardee
        juce::String pas;
        for (int k = 0; k < gr.nb; ++k)
        {
            const auto& a = gr.pas[(size_t) k];
            pas << (int) a.degre << "," << (int) a.alteration << "," << (int) a.qualite << "," << (int) a.ajouts << ","
                << (int) a.duree << "," << (int) a.tenu;
            if (a.octave != 0)
                pas << "," << (int) a.octave; // 25/12 : octave de l'accord (absente = 0)
            if (k + 1 < gr.nb)
                pas << ";";
        }
        juce::ValueTree v ("G");
        v.setProperty ("i", i, nullptr);
        v.setProperty ("pas", pas, nullptr);
        vg.appendChild (v, nullptr);
    }
}

void lireGrilles (const juce::ValueTree& vgr, int facteur, std::array<cosmo::Grille, cosmo::nbGrilles>& gs)
{
    for (const auto& v : vgr)
    {
        const int i = (int) v.getProperty ("i", -1);
        if (i < 0 || i >= cosmo::nbGrilles)
            continue;
        auto& g = gs[(size_t) i];
        g = cosmo::Grille {};
        for (const auto& t : juce::StringArray::fromTokens (v.getProperty ("pas").toString(), ";", ""))
        {
            const auto c = juce::StringArray::fromTokens (t, ",", "");
            if (c.size() < 6 || g.nb >= cosmo::maxPasGrille)
                continue;
            auto& a = g.pas[(size_t) g.nb++];
            a.degre = (int8_t) juce::jlimit (0, 7, c[0].getIntValue());
            a.alteration = (int8_t) juce::jlimit (-1, 1, c[1].getIntValue());
            a.qualite = (uint8_t) juce::jlimit (0, 6, c[2].getIntValue());
            a.ajouts = (uint8_t) juce::jlimit (0, 15, c[3].getIntValue());
            a.duree = (uint16_t) juce::jlimit (1, 64 * cosmo::ticksMesure, c[4].getIntValue() * facteur);
            a.tenu = (uint8_t) (c[5].getIntValue() != 0 ? 1 : 0);
            a.octave = (int8_t) (c.size() > 6 ? juce::jlimit (-2, 2, c[6].getIntValue()) : 0);
        }
    }
}
}

PluginProcessor::PluginProcessor()
    // Instrument sans entree audio : Cosmogony ne fait pas de son, il dirige les autres plugins.
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    zoneEcoute = std::make_unique<droz::boson::ecoute::Zone>();
    for (auto& pv : propositionVue)
        pv = cosmo::Musiciens::aucune;
    startTimer (50); // Galaxy demandee par Program Change, Oreilles
    // 0.8 : le moteur lit les reglages preparables par Preparer (figes pendant qu'on prepare la suite)
    const auto lier = [this] (const juce::String& id, bool continu)
    {
        const int k = idsPrepa.size();
        idsPrepa.add (id);
        return prepa.lier (k, apvts.getRawParameterValue (id), continu);
    };
    energie = lier ("energie", true);
    pMixMusiciens = apvts.getRawParameterValue ("mix_musiciens");
    const char* ids[7] = { "tonique", "mode", "transposition", "quantification", "montee", "respiration", "intensite" };
    for (int i = 0; i < 7; ++i)
        p[i] = i < 3 ? lier (ids[i], false) : apvts.getRawParameterValue (ids[i]);

    const char* idsJeu[8] = { "densite", "complexite", "symetrie", "swing", "humain", "groove", "style_ds", "style_compost" };
    for (int i = 0; i < 8; ++i)
        pj[i] = lier (idsJeu[i], i < 5);
    for (int i = 0; i < droz::boson::nbEffets; ++i)
        pEffets[(size_t) i] = lier ("effet" + juce::String (i + 1), false);
    pTempoPilote = apvts.getRawParameterValue ("tempo_pilote");
    pStyleGeneral = lier ("style_general", false);
    pClave = lier ("clave_morceau", false);
    for (int i = 0; i < cosmo::nbConduite; ++i)
        pConduite[(size_t) i] = lier (idsConduite[i], true);
    pPreparer = apvts.getRawParameterValue ("preparer");
    pQuantif = apvts.getRawParameterValue ("quantification");
    pQuand = apvts.getRawParameterValue ("prepa_quand");
    pGarderPrepa = apvts.getRawParameterValue ("prepa_garder");
    pArc = lier ("arc", false);
    pArcForme = lier ("arc_forme", false);
    pArcProfondeur = lier ("arc_profondeur", false);
    pArcDrop = apvts.getRawParameterValue ("arc_drop");
    pArcCible = apvts.getRawParameterValue ("arc_cible");
    pTempo = apvts.getRawParameterValue ("tempo");
    pTempoRampe = apvts.getRawParameterValue ("tempo_rampe");

    for (auto& v : busValeur)
        v = 0.5f;
    for (int b = 0; b < droz::boson::nbBus; ++b)
        densiteBus[(size_t) b] = complexiteBus[(size_t) b] = symetrieBus[(size_t) b] = 0.5f;

    // Identifiant de cette instance, pour l'election du meneur Boson (un seul Cosmogony publie).
    instance = (uint64_t) juce::Random::getSystemRandom().nextInt64() | 1u;

    curseurGestes = lien.teteActuelle();

    // OSC : un seul Cosmogony peut ecouter le port ; les autres restent pilotables par MIDI et a l'ecran.
    brancherTablette();
    recepteur.ecouter (portOscDefaut);
}

// --- 0.8 : idees et Preparer la suite ---

void PluginProcessor::completerIdee (int i) noexcept
{
    auto* s = moteur.snapshotModifiable (i);
    if (s == nullptr)
        return;
    s->grille = (int8_t) moteur.grilleQuiJoue();
    s->conduitePleine = true;
    for (int k = 0; k < cosmo::nbConduite; ++k)
        s->conduite[(size_t) k] = conduiteEntendue[k].load (std::memory_order_relaxed);
    if (! s->avecPartie)
    {
        char nom[droz::boson::tailleNom] {};
        std::snprintf (nom, sizeof (nom), "%s %d", "Id\xc3\xa9" "e", i + 1);
        s->partie.nommer (nom);
    }
    // Les rangs des pistes du live (Boson v2) au moment ou l'idee est gardee
    std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
    const int nb = live2.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    s->nbRangs = 0;
    for (int k = 0; k < nb && s->nbRangs < cosmo::maxRangsIdee; ++k)
    {
        const auto& pl = vues[(size_t) k].pilote;
        if (pl.rang == 0 && pl.facon == 0 && pl.finPhrase == 0)
            continue;
        s->rangs[(size_t) s->nbRangs++] = { vues[(size_t) k].instance, pl.rang, pl.facon, pl.finPhrase };
    }
}

void PluginProcessor::appliquerRangs (const cosmo::Snapshot& s) noexcept
{
    std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
    const int nb = live2.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    for (int k = 0; k < nb; ++k)
    {
        auto pl = vues[(size_t) k].pilote;
        uint8_t r = 0, f = 0, e = 0; // une piste absente de l'idee redevient libre
        for (int x = 0; x < juce::jmin ((int) s.nbRangs, cosmo::maxRangsIdee); ++x)
            if (s.rangs[(size_t) x].instance == vues[(size_t) k].instance)
            {
                r = s.rangs[(size_t) x].rang;
                f = s.rangs[(size_t) x].facon;
                e = s.rangs[(size_t) x].fin;
            }
        if (pl.rang == r && pl.facon == f && pl.finPhrase == e)
            continue;
        pl.rang = r;
        pl.facon = f;
        pl.finPhrase = e;
        live2.piloter (vues[(size_t) k].instance, pl);
    }
}

void PluginProcessor::reglerValeur (const juce::String& id, float valeurReelle)
{
    if (auto* param = apvts.getParameter (id))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (valeurReelle));
        param->endChangeGesture();
    }
}

void PluginProcessor::commencerPreparation()
{
    if (pPreparer->load() < 0.5f)
        reglerValeur ("preparer", 1.0f);
}

void PluginProcessor::armerPreparation()
{
    if (pPreparer->load() > 0.5f)
        reglerValeur ("preparer", 0.0f);
}

void PluginProcessor::retirerPastille (int k)
{
    if (k >= 0 && k < idsPrepa.size())
        reglerValeur (idsPrepa[k], prepa.valeurJouee (k));
}

void PluginProcessor::gesteDeveloppement (int geste)
{
    const bool dejaEnCours = pPreparer->load() > 0.5f; // on prepare deja a la main : le geste s'ajoute, sans armer
    if (! dejaEnCours)
        prepa.figerUI();
    // les valeurs qui jouent (pas celles deja preparees) servent de depart
    const auto jouee = [this] (const char* id) { return prepa.valeurJouee (idsPrepa.indexOf (id)); };
    const auto decaler = [&] (const char* id, float d) { reglerValeur (id, juce::jlimit (0.0f, 100.0f, jouee (id) + d)); };
    auto& r = juce::Random::getSystemRandom();
    const auto avant = textesPrepa();
    const int grilleAvant = prepa.grillePreparee.load();
    switch (geste)
    {
        case 0: // Varier : la meme idee, autrement (chaque piste refait sa phrase, la forme bouge un peu)
            prepa.regenerer = true;
            decaler ("complexite", (r.nextFloat() - 0.5f) * 20.0f);
            decaler ("symetrie", (r.nextFloat() - 0.5f) * 20.0f);
            break;
        case 1: // Developper : un cran plus haut
            decaler ("energie", 15.0f);
            decaler ("densite", 15.0f);
            decaler ("complexite", 10.0f);
            decaler ("registre", 8.0f);
            break;
        case 2: // Contraster : l'idee B (autre grille si on en a une, energie et forme opposees, autre clave)
        {
            const auto gs = grilles();
            const int gj = moteur.grilleQuiJoue();
            for (int k = 1; k < cosmo::nbGrilles; ++k)
            {
                const int g = (gj + k) % cosmo::nbGrilles;
                if (gs[(size_t) g].nb > 0 && gs[(size_t) g].longueurMesures() > 0 && ! (gs[(size_t) g].nb == 1 && gs[(size_t) g].pas[0].degre == 0))
                {
                    prepa.grillePreparee = g;
                    break;
                }
            }
            reglerValeur ("energie", 100.0f - jouee ("energie"));
            reglerValeur ("symetrie", 100.0f - jouee ("symetrie"));
            decaler ("densite", jouee ("densite") > 50.0f ? -25.0f : 25.0f);
            const int cl = juce::roundToInt (jouee ("clave_morceau"));
            if (cl > 0)
                reglerValeur ("clave_morceau", (float) (1 + cl % (cosmo::clave::nbModeles - 1)));
            break;
        }
        case 3: // Depouiller : l'essentiel seulement (breakdown)
            decaler ("densite", -35.0f);
            decaler ("energie", -25.0f);
            decaler ("complexite", -20.0f);
            decaler ("groupe", -30.0f);
            break;
        default: break;
    }
    if (! dejaEnCours)
        prepa.armerUI();
    static const char* noms[] = { "Varier", "Développer", "Contraster", "Dépouiller" };
    juce::String t = juce::String::fromUTF8 (noms[juce::jlimit (0, 3, geste)]) + " · ";
    juce::StringArray quoi;
    if (geste == 0)
        quoi.add (juce::String::fromUTF8 ("chaque piste refait sa phrase"));
    const int gp = prepa.grillePreparee.load();
    if (gp >= 0 && gp != grilleAvant)
        quoi.add ("grille " + juce::String (gp + 1));
    const auto d = differencesPrepa (avant);
    if (d.isNotEmpty())
        quoi.add (d);
    t << (quoi.isEmpty() ? juce::String::fromUTF8 ("rien ne change") : quoi.joinIntoString (", "));
    if (auto* q = apvts.getParameter ("prepa_quand"))
        t << juce::String::fromUTF8 (" · tombe : ") << q->getCurrentValueAsText().toLowerCase();
    noterAction (t);
}

juce::StringArray PluginProcessor::textesPrepa() const
{
    juce::StringArray t;
    for (const auto& id : idsPrepa)
        if (auto* p = apvts.getParameter (id))
            t.add (p->getCurrentValueAsText());
        else
            t.add ({});
    return t;
}

juce::String PluginProcessor::differencesPrepa (const juce::StringArray& avant) const
{
    const auto apres = textesPrepa();
    juce::StringArray d;
    for (int k = 0; k < idsPrepa.size() && k < avant.size(); ++k)
        if (avant[k] != apres[k])
            if (auto* p = apvts.getParameter (idsPrepa[k]))
                d.add (p->getName (40).toLowerCase() + " " + avant[k] + juce::String::fromUTF8 (" → ") + apres[k]);
    return d.joinIntoString (", ");
}

void PluginProcessor::raccourciPrepa (int r)
{
    commencerPreparation();
    const auto avant = textesPrepa();
    const auto jouee = [this] (const char* id) { return prepa.valeurJouee (idsPrepa.indexOf (id)); };
    const auto decaler = [&] (const char* id, float d) { reglerValeur (id, juce::jlimit (0.0f, 100.0f, jouee (id) + d)); };
    struct Fin
    {
        std::function<void()> f;
        ~Fin() { f(); }
    } fin { [this, r, avant]
    {
        static const char* noms[] = { "Après le drop", "Breakdown", "Nouveau style" };
        const auto d = differencesPrepa (avant);
        noterAction (juce::String::fromUTF8 ("Raccourci ") + juce::String::fromUTF8 (noms[juce::jlimit (0, 2, r)]) + " · "
                     + (d.isEmpty() ? juce::String::fromUTF8 ("rien ne change") : d));
    } };
    switch (r)
    {
        case 0: // Apres le drop : plus de tout, hats en avant, tombe a l'impact
            decaler ("energie", 20.0f);
            decaler ("densite", 15.0f);
            decaler ("batt_hats", 20.0f);
            decaler ("brillance", 10.0f);
            reglerValeur ("prepa_quand", 2.0f);
            break;
        case 1: // Breakdown : on retire le kick et la snare, tout respire
            decaler ("energie", -35.0f);
            decaler ("densite", -40.0f);
            reglerValeur ("effet4", 1.0f); // -KS
            decaler ("groupe", -30.0f);
            break;
        case 2: // Nouveau style : le suivant de la liste
        {
            const int sg = juce::roundToInt (jouee ("style_general"));
            reglerValeur ("style_general", (float) (sg % cosmo::nbStylesDS + 1));
            break;
        }
        default: break;
    }
}

void PluginProcessor::reprendreAvant (int i)
{
    if (i < 0 || i >= avantsPleins.load())
        return;
    const int a = ((teteAvants.load() - 1 - i) % nbAvants + nbAvants) % nbAvants; // 0 = la plus recente
    const bool dejaEnCours = pPreparer->load() > 0.5f;
    if (! dejaEnCours)
        prepa.figerUI();
    for (int k = 0; k < idsPrepa.size(); ++k)
        if (std::abs (avants[(size_t) a].v[(size_t) k].load() - prepa.valeurJouee (k)) > 1.0e-4f)
            reglerValeur (idsPrepa[k], avants[(size_t) a].v[(size_t) k].load());
    const int g = avants[(size_t) a].grille.load();
    if (g >= 0 && g != moteur.grilleQuiJoue())
        prepa.grillePreparee = g;
    if (! dejaEnCours)
        prepa.armerUI();
}

void PluginProcessor::garderPreparation (const juce::String& nom)
{
    juce::ValueTree v ("PREPARATION");
    v.setProperty ("nom", nom, nullptr);
    for (int k = 0; k < idsPrepa.size(); ++k)
        if (prepa.differe (k))
            v.setProperty (idsPrepa[k], prepa.valeurVoulue (k) - prepa.valeurJouee (k), nullptr); // un ecart, pas une valeur
    preparationsGardees.appendChild (v, nullptr);
}

juce::StringArray PluginProcessor::mesPreparations() const
{
    juce::StringArray n;
    for (const auto& v : preparationsGardees)
        n.add (v.getProperty ("nom").toString());
    return n;
}

void PluginProcessor::reprendrePreparation (int i)
{
    const auto v = preparationsGardees.getChild (i);
    if (! v.isValid())
        return;
    commencerPreparation();
    for (int k = 0; k < idsPrepa.size(); ++k)
        if (v.hasProperty (idsPrepa[k]))
        {
            const auto* param = apvts.getParameter (idsPrepa[k]);
            const auto r = param != nullptr ? param->getNormalisableRange() : juce::NormalisableRange<float> (0.0f, 100.0f);
            reglerValeur (idsPrepa[k], juce::jlimit (r.start, r.end, prepa.valeurJouee (k) + (float) v.getProperty (idsPrepa[k])));
        }
}

void PluginProcessor::reglerDepuisOsc (const char* id, float valeurReelle)
{
    if (auto* param = apvts.getParameter (id))
    {
        const float v = param->convertTo0to1 (valeurReelle);
        // Les reglages passent par le fil de l'interface, comme un geste de souris (l'hote voit l'automation).
        juce::MessageManager::callAsync ([param, v, vie = vivant] { if (vie->load()) param->setValueNotifyingHost (v); });
    }
}

/** Retours vers la tablette (voyants, valeurs) : /cosmo/etat/energie f, /cosmo/etat/drop i (0 rien, 1 montee,
    2 respiration, 3 impact), /cosmo/etat/snapshot i (1-16, 0 aucun), /cosmo/etat/arme i, /cosmo/etat/geste i
    (0 vide, 1 attente, 2 enregistre, 3 boucle), /cosmo/etat/tonique i, /cosmo/etat/mode i, /cosmo/etat/bus/N f,
    /cosmo/etat/verrou/N i, /cosmo/etat/pleins i (un bit par case). Fil du recepteur, jamais le fil audio. */
void PluginProcessor::envoyerTempo (juce::DatagramSocket& s)
{
    // Vers le script Bitwig (meme machine) : a chaque changement, et une fois par seconde (script relance).
    if (pTempoPilote->load() <= 0.5f)
    {
        tempoEnvoye = 0.0f;
        return;
    }
    const float t = pTempo->load(), r = rampeEnMesures (juce::roundToInt (pTempoRampe->load()));
    const uint32_t ms = juce::Time::getMillisecondCounter();
    if (t == tempoEnvoye && r == rampeEnvoyee && ms - tempoEnvoyeMs < 1000)
        return;
    tempoEnvoye = t;
    rampeEnvoyee = r;
    tempoEnvoyeMs = ms;
    droz::osc::Message m ("/cosmo/tempo");
    m.f (t);
    m.f (r);
    m.f ((float) noiresParMesureVue.load());
    s.write ("127.0.0.1", portTempo, m.donnees(), m.tailleOctets());
}

void PluginProcessor::retoursLive (const cosmo::Tablette::Emettre& emettre)
{
    using M = droz::osc::Message;
    const auto envoyerF = [&] (const char* a, float v) { M m (a); m.f (v); emettre (m); };
    const auto envoyerI = [&] (const char* a, int v) { M m (a); m.i (v); emettre (m); };
    char adresse[48];
    const auto numero = [&] (const char* format, int n) { std::snprintf (adresse, sizeof (adresse), format, n); return adresse; };
    envoyerF ("/cosmo/etat/energie", energieEntendue.load());
    envoyerI ("/cosmo/etat/drop", phaseDrop.load());
    envoyerI ("/cosmo/etat/snapshot", snapshotCourant.load() + 1);
    envoyerI ("/cosmo/etat/arme", snapshotArme.load() + 1);
    envoyerI ("/cosmo/etat/geste", phaseGeste.load());
    envoyerI ("/cosmo/etat/tonique", toniqueEntendue.load());
    envoyerI ("/cosmo/etat/mode", modeEntendu.load());
    envoyerI ("/cosmo/etat/pleins", (int) snapshotsPleins.load());
    {
        const auto vp = vuePartie();
        envoyerI ("/cosmo/etat/partie", vp.courante.type);
        M m ("/cosmo/etat/partie/nom");
        m.s (vp.courante.nom);
        emettre (m);
        envoyerI ("/droz/live/partie/armee", vp.enAttente ? vp.armee.type : -1);
    }
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        envoyerF (numero ("/cosmo/etat/bus/%d", b + 1), busValeur[(size_t) b].load());
        envoyerI (numero ("/cosmo/etat/verrou/%d", b + 1), busVerrou[(size_t) b].load() ? 1 : 0);
    }
    // 0.11 : la suite n'interesse que le fichier TouchOSC « Droz Live »
    envoyerI ("/droz/live/mesure", lectureVue.load() ? mesureVue.load() : 0);
    envoyerI ("/droz/live/drop/arme", dropArmeVue.load() ? 1 : 0);
    envoyerI ("/droz/live/preparer", pPreparer->load() > 0.5f ? 1 : 0);
    {
        M m ("/droz/live/grilles");
        m.i (grilleVue.load() + 1).i (grilleArmeeVue.load() + 1);
        emettre (m);
        M t ("/droz/live/galaxie");
        const auto noms = nomsGalaxies();
        const int g = galaxieCourante();
        t.i (g + 1).i (noms.size()).s (noms[g].toRawUTF8());
        emettre (t);
    }
    const auto snaps = snapshots();
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        M m (numero ("/droz/live/scene/%d", i + 1));
        m.s (snaps[(size_t) i].plein ? snaps[(size_t) i].partie.nom : "");
        emettre (m);
    }
    {
        // une ligne par generateur, dans l'ordre du panneau Pistes (celui de /droz/piste/N/coupe)
        std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
        const int nb = live2.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
        for (int i = 0; i < 16; ++i)
        {
            const bool la = i < nb;
            const auto& v = vues[(size_t) i];
            M m (numero ("/droz/piste/%d", i + 1));
            m.i (la ? 1 : 0).s (la ? v.id.nom : "").s (la ? droz::boson::v2::nomRole (v.id.role) : "")
                .i (la && v.pilote.coupee).i (la && v.pilote.solo).i (la && v.pilote.figee);
            emettre (m);
        }
    }
    {
        std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens> mus;
        const int nb = musiciensVus (mus);
        const auto ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
        for (int i = 0; i < 6; ++i) // le musicien N est celui de la place oreN : la ligne et ses reglages vont ensemble
        {
            const auto presence = tablette.presenceA (cosmo::Tablette::ore, i + 1, ms);
            int k = 0;
            while (k < nb && (presence == 0 || mus[(size_t) k].instance != presence))
                ++k;
            const bool la = k < nb;
            const auto& v = mus[(size_t) (la ? k : 0)];
            M m (numero ("/droz/musicien/%d", i + 1));
            m.i (la ? 1 : 0).s (la ? v.nom : "").f (la ? std::round (v.m.energie * 50.0f) / 50.0f : 0.0f).i (la && v.m.silence != 0)
                .i (la && v.m.note != droz::boson::ecoute::pasDeNote ? (int) v.m.note : -1);
            emettre (m);
        }
    }
    for (int t = 0; t < cosmo::Musiciens::nbTypes; ++t)
    {
        M m (numero ("/droz/proposition/%d", t + 1));
        m.i (propositionVue[(size_t) t].load()).i (propositionArmee[(size_t) t].load() ? 1 : 0);
        emettre (m);
    }
    retoursLooper (emettre);
}

void PluginProcessor::retoursLooper (const cosmo::Tablette::Emettre& emettre)
{
    using M = droz::osc::Message;
    namespace lp = cosmo::looper;
    const auto la = [this] (const PlacePrise& q)
    {
        return q.prise >= 0 && prisesVues[(size_t) q.prise].utilisee.load() && prisesVues[(size_t) q.prise].heureMs.load() == q.heureMs;
    };
    const auto memeCible = [this] (int a, int b)
    {
        const auto &x = prisesVues[(size_t) a], &y = prisesVues[(size_t) b];
        return x.cible.load() == y.cible.load() && x.instance.load() == y.instance.load() && x.numero.load() == y.numero.load();
    };
    for (auto& q : placesPrises)
        if (! la (q))
            q = {};
    // Les six plus recentes. Une nouvelle prise du meme reglage prend la place de l'ancienne ; sinon une place vide, puis la plus vieille.
    std::array<int, 6> recentes;
    recentes.fill (-1);
    int nb = 0;
    for (int i = 0; i < lp::nbPrises; ++i)
    {
        if (! prisesVues[(size_t) i].utilisee.load())
            continue;
        ++nb;
        int k = i;
        for (auto& r : recentes)
        {
            if (r >= 0 && prisesVues[(size_t) r].cible.load() != (int) lp::Cible::midi && memeCible (r, k))
            {
                if (prisesVues[(size_t) k].heureMs.load() > prisesVues[(size_t) r].heureMs.load())
                    r = k;
                k = -1;
                break;
            }
        }
        for (auto& r : recentes)
            if (k >= 0 && (r < 0 || prisesVues[(size_t) k].heureMs.load() > prisesVues[(size_t) r].heureMs.load()))
                std::swap (r, k);
    }
    for (auto& q : placesPrises)
        if (q.prise >= 0 && std::find (recentes.begin(), recentes.end(), q.prise) == recentes.end())
            for (int r : recentes) // remplacee : le meme reglage garde sa place
                if (r >= 0 && memeCible (r, q.prise) && std::none_of (placesPrises.begin(), placesPrises.end(), [r] (const auto& x) { return x.prise == r; }))
                    q = { r, prisesVues[(size_t) r].heureMs.load() };
    for (auto& q : placesPrises)
        if (q.prise >= 0 && std::find (recentes.begin(), recentes.end(), q.prise) == recentes.end())
            q = {};
    for (int r : recentes)
        if (r >= 0 && std::none_of (placesPrises.begin(), placesPrises.end(), [r] (const auto& x) { return x.prise == r; }))
            if (auto libre = std::find_if (placesPrises.begin(), placesPrises.end(), [] (const auto& x) { return x.prise < 0; }); libre != placesPrises.end())
                *libre = { r, prisesVues[(size_t) r].heureMs.load() };
    {
        M m ("/droz/live/looper");
        m.i (recLooper.load() ? 1 : 0).i (longueurPriseVue.load()).i (nb);
        emettre (m);
    }
    for (int n = 0; n < (int) placesPrises.size(); ++n)
    {
        juce::String plugin, reglage;
        int etat = 0;
        float avance = 0.0f;
        if (const int i = placesPrises[(size_t) n].prise; i >= 0)
        {
            const auto& v = prisesVues[(size_t) i];
            const int c = v.cible.load();
            if (c != (int) lp::Cible::externe)
            {
                plugin = c == (int) lp::Cible::midi ? "MIDI" : "Cosmogony";
                reglage = juce::String::fromUTF8 (lp::nomCible ((lp::Cible) juce::jlimit (0, lp::nbCibles - 1, c)));
            }
            else
            {
                droz::boson::Fiche f;
                char nom[droz::boson::tailleNomParam] {};
                const bool ouvert = annuaire->lire (v.instance.load(), f, v.numero.load(), nom);
                plugin = juce::String::fromUTF8 (ouvert ? f.nom : droz::boson::nomSource ((droz::boson::Source) v.source.load()));
                reglage = ouvert ? juce::String::fromUTF8 (nom) : juce::String::fromUTF8 ("absent");
            }
            etat = v.muette.load() ? 4 : juce::jlimit (1, 3, v.phase.load());
            avance = etat == 1 ? 0.0f : (float) juce::roundToInt (juce::jlimit (0.0f, 1.0f, v.progression.load()) * 32.0f) / 32.0f;
        }
        const auto a = "/droz/live/prise/" + juce::String (n + 1);
        M m (a.toRawUTF8());
        m.s (plugin.toRawUTF8()).s (reglage.toRawUTF8()).i (etat);
        emettre (m);
        M p ((a + "/avance").toRawUTF8());
        p.f (avance);
        emettre (p);
    }
}

bool PluginProcessor::priseRefusee (uint64_t instanceVisee, int numero) const noexcept
{
    const auto ms = juce::Time::getMillisecondCounter();
    for (const auto& x : sansPrises)
        if (const auto t = x.ms.load(); t != 0 && (int32_t) (ms - t) < 600 && (x.instance.load() == 0 || (x.instance.load() == instanceVisee && x.numero.load() == numero)))
            return true;
    return false;
}

void PluginProcessor::commanderLooper (const juce::String& quoi, float v, bool sansValeur)
{
    if (quoi == "rec")
        envoyer ({ Ordre::recLooper, (int8_t) ((sansValeur ? ! recLooper.load() : v > 0.5f) ? 1 : 0) });
    else if (quoi == "longueur")
    {
        int k = 0;
        while (k < 4 && (1 << k) < longueurPriseVue.load())
            ++k;
        envoyer ({ Ordre::longueurGeste, (int8_t) (1 << juce::jlimit (0, 4, k + (v < 0.0f ? -1 : 1))) });
    }
    else if (quoi == "vider")
        envoyer ({ Ordre::toutSupprimerPrises });
    else if (quoi == "annuler")
    {
        int d = -1;
        for (int i = 0; i < cosmo::looper::nbPrises; ++i)
            if (const auto& x = prisesVues[(size_t) i]; x.utilisee.load() && (d < 0 || x.heureMs.load() > prisesVues[(size_t) d].heureMs.load()))
                d = i;
        if (d < 0)
            return;
        const auto derniere = prisesVues[(size_t) d].heureMs.load(); // un pad en fait deux d'un coup : elles partent ensemble
        for (int i = 0; i < cosmo::looper::nbPrises; ++i)
            if (const auto& x = prisesVues[(size_t) i]; x.utilisee.load() && derniere - x.heureMs.load() < 150)
                envoyer ({ Ordre::supprimerPrise, (int8_t) i });
    }
    else if (quoi.startsWith ("prise/"))
    {
        const int n = quoi.substring (6).getIntValue() - 1;
        if (n < 0 || n >= (int) placesPrises.size())
            return;
        const auto q = placesPrises[(size_t) n];
        if (q.prise < 0 || prisesVues[(size_t) q.prise].heureMs.load() != q.heureMs)
            return;
        const auto action = quoi.fromLastOccurrenceOf ("/", false, false);
        if (action == "effacer")
            envoyer ({ Ordre::supprimerPrise, (int8_t) q.prise });
        else if (action == "muet")
            envoyer ({ Ordre::muterPrise, (int8_t) q.prise, (int8_t) (prisesVues[(size_t) q.prise].muette.load() ? 0 : 1) });
    }
}

void PluginProcessor::brancherTablette()
{
    for (auto* q : getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (q))
            tablette.parametresCosmo.push_back (w);
    // Le recepteur a son propre fil : tout ce qui touche au plugin passe par le fil de l'interface
    const auto plusTard = [this] (std::function<void()> f)
    {
        juce::MessageManager::callAsync ([vie = vivant, f = std::move (f)] { if (vie->load()) f(); });
    };
    tablette.reglerCosmo = [this, plusTard] (int i, float v)
    {
        plusTard ([q = tablette.parametresCosmo[(size_t) i], v]
        {
            q->beginChangeGesture();
            q->setValueNotifyingHost (v);
            q->endChangeGesture();
        });
    };
    tablette.commanderCosmo = [this, plusTard] (int note) { plusTard ([this, note] { commandeTablette (note); }); };
    tablette.piloter = [this, plusTard] (int ligne, const juce::String& action, bool oui, bool bascule)
    {
        plusTard ([this, ligne, action, oui, bascule]
        {
            bool neuf = oui;
            std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
            if (bascule && ligne < live2.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1))
            {
                const auto& p = vues[(size_t) ligne].pilote;
                neuf = action == "regenerer" || (action == "coupe" ? p.coupee : (action == "solo" ? p.solo : p.figee)) == 0;
            }
            piloterPiste (ligne, {}, action, neuf);
        });
    };
    tablette.looper = [this] (const juce::String& quoi, float v, bool sansValeur) { commanderLooper (quoi, v, sansValeur); };
    tablette.pasDePrise = [this] (uint64_t inst, int numero)
    {
        auto& x = sansPrises[(size_t) (prochaineSansPrise++ % (int) sansPrises.size())];
        x.ms = 0;
        x.instance = inst;
        x.numero = numero;
        x.ms = juce::Time::getMillisecondCounter() | 1u;
    };
    tablette.remplirLive = [this] (const cosmo::Tablette::Emettre& e) { retoursLive (e); };
}

void PluginProcessor::commandeTablette (int note)
{
    using C = droz::gestes::Commande;
    const auto lue = droz::gestes::lireNote (note);
    switch (lue.commande)
    {
        case C::memoire: envoyer ({ Ordre::armerSnapshot, (int8_t) lue.numero }); break;
        case C::varier: gesteDeveloppement (0); break;
        case C::developper: gesteDeveloppement (1); break;
        case C::contraster: gesteDeveloppement (2); break;
        case C::depouiller: gesteDeveloppement (3); break;
        case C::drop: envoyer ({ dropArmeVue.load() || phaseDrop.load() == 1 ? Ordre::annulerDrop : Ordre::drop }); break;
        case C::annulerDrop: envoyer ({ Ordre::annulerDrop }); break;
        case C::garder: if (const int c = snapshotCourant.load(); c >= 0) envoyer ({ Ordre::sauverSnapshot, (int8_t) c }); break;
        default:
            if (note >= 200 && note < 200 + maxGalaxies) changerGalaxie (note - 200);
            else if (note >= 220 && note < 220 + cosmo::Musiciens::nbTypes) validerProposition (note - 220);
            else if (note >= 230 && note < 230 + cosmo::Musiciens::nbTypes) ignorerProposition (note - 230);
            else if (note == 240) annuler();
            else if (note == 241) refaire();
            break;
    }
}

/** Adresses OSC (TouchOSC) :
    /cosmo/drop, /cosmo/annuler, /cosmo/snapshot i (1-16 : rappel), /cosmo/garder i (1-16), /cosmo/rec, /cosmo/effacer,
    /cosmo/bus/N f (0-1, verrouille le bus N 1-8), /cosmo/verrou/N i (0/1),
    /cosmo/energie f (0-1), /cosmo/tonique i (0-11), /cosmo/mode i (0-7), /cosmo/transposition i, /cosmo/montee i,
    /cosmo/respiration i (0-4), /cosmo/intensite i (1-5), /cosmo/quantification i (0-4),
    /cosmo/densite f, /cosmo/complexite f, /cosmo/symetrie f, /cosmo/swing f, /cosmo/humain f (0-1), /cosmo/groove i (0-4),
    /cosmo/gamme i (0-24, les gammes de Compost), /cosmo/effet/N i (1-8, 0/1),
    /cosmo/partie i (0-7, armee), /cosmo/partie/nom s (renomme tout de suite), /cosmo/partie/suivante s [i] (nom et type, armee),
    /cosmo/grille i (1-8, prend la suite de celle qui joue),
    /cosmo/piste/coupe s i, /cosmo/piste/solo s i, /cosmo/piste/fige s i, /cosmo/piste/regenerer s (s = nom de la piste), ou
    /cosmo/piste/N/coupe i... (N = ligne du panneau Pistes),
    /cosmo/tempo f (BPM), /cosmo/tempo/pilote i (0/1), /cosmo/tempo/rampe i (0-5).
    Un bouton TouchOSC envoie 1 a l'appui et 0 au relache : seul l'appui compte. */
void PluginProcessor::recevoirOsc (droz::osc::Lecteur& l)
{
    const juce::String a (l.adresse());
    if (! a.startsWith ("/cosmo/"))
        return;
    const juce::String nom = a.substring (7);
    const juce::String types (l.types());
    if (nom == "partie/nom" && types.startsWith ("s"))
    {
        poserNomPartie (juce::String::fromUTF8 (l.texte()));
        envoyer ({ Ordre::renommerPartie });
        return;
    }
    if (nom == "partie/suivante" && types.startsWith ("s"))
    {
        // 0.9 : la partie prend ce nom quand elle tombe (quantification, ou impact pendant un drop), pas tout de suite
        const auto texte = juce::String::fromUTF8 (l.texte());
        float type = -1.0f; // le type de la partie en cours
        if (types.startsWith ("si")) type = (float) l.entier();
        else if (types.startsWith ("sf")) type = l.flottant();
        if (! std::isfinite (type) || type < -1.0f || type > 7.0f)
            return;
        poserNomPartie (texte);
        envoyer ({ Ordre::armerPartie, (int8_t) juce::roundToInt (type) });
        return;
    }
    if (nom.startsWith ("piste/"))
    {
        // 0.9 : /cosmo/piste/coupe s i (par nom de piste) ou /cosmo/piste/N/coupe i (N = ligne du panneau Pistes)
        juce::String qui, action = nom.substring (6);
        int ligne = -1;
        juce::String reste = types;
        if (action.containsChar ('/'))
        {
            ligne = action.upToFirstOccurrenceOf ("/", false, false).getIntValue() - 1;
            action = action.fromFirstOccurrenceOf ("/", false, false);
            if (ligne < 0)
                return;
        }
        else
        {
            if (! types.startsWith ("s"))
                return;
            qui = juce::String::fromUTF8 (l.texte());
            if (qui.trim().isEmpty())
                return;
            reste = types.substring (1);
        }
        const float v = reste.startsWith ("f") ? l.flottant() : (reste.startsWith ("i") ? (float) l.entier() : 1.0f);
        if (std::isfinite (v))
            juce::MessageManager::callAsync ([this, vie = vivant, ligne, qui, action, oui = v > 0.5f] { if (vie->load()) piloterPiste (ligne, qui, action, oui); });
        return;
    }
    float valeur = 1.0f;
    if (types.startsWith ("f")) valeur = l.flottant();
    else if (types.startsWith ("i")) valeur = (float) l.entier();
    if (! std::isfinite (valeur))
        return;
    const bool appui = valeur > 0.5f;
    const int entier = juce::roundToInt (valeur);

    if (nom == "galaxie")
    {
        // les Galaxies vivent sur le fil de l'interface
        juce::MessageManager::callAsync ([this, v = vivant, i = entier - 1] { if (v->load()) changerGalaxie (i); });
        return;
    }
    if (nom == "drop") { if (appui) envoyer ({ Ordre::drop }); }
    else if (nom == "annuler") { if (appui) envoyer ({ Ordre::annulerDrop }); }
    else if (nom == "rec") { if (appui) envoyer ({ Ordre::recGeste }); }
    else if (nom == "effacer") { if (appui) envoyer ({ Ordre::effacerGeste }); }
    else if (nom == "snapshot") { if (entier >= 1 && entier <= cosmo::nbSnapshots) envoyer ({ Ordre::armerSnapshot, (int8_t) (entier - 1) }); }
    else if (nom == "garder") { if (entier >= 1 && entier <= cosmo::nbSnapshots) envoyer ({ Ordre::sauverSnapshot, (int8_t) (entier - 1) }); }
    else if (nom.startsWith ("bus/") || nom.startsWith ("verrou/"))
    {
        const int b = nom.fromFirstOccurrenceOf ("/", false, false).getIntValue() - 1;
        if (b < 0 || b >= droz::boson::nbBus)
            return;
        if (nom.startsWith ("bus/"))
            envoyer ({ Ordre::verrouBus, (int8_t) b, 1, 0, juce::jlimit (0.0f, 1.0f, valeur) });
        else
            envoyer ({ Ordre::verrouBus, (int8_t) b, (int8_t) (appui ? 1 : 0), 0, -1.0f });
    }
    else if (nom == "partie") { if (entier >= 0 && entier <= 7) envoyer ({ Ordre::armerPartie, (int8_t) entier }); }
    else if (nom == "grille") { if (entier >= 1 && entier <= cosmo::nbGrilles) envoyer ({ Ordre::armerGrille, (int8_t) (entier - 1) }); }
    else if (nom == "energie") reglerDepuisOsc ("energie", juce::jlimit (0.0f, 1.0f, valeur) * 100.0f);
    else if (nom == "densite" || nom == "complexite" || nom == "symetrie" || nom == "swing" || nom == "humain")
        reglerDepuisOsc (nom.toRawUTF8(), juce::jlimit (0.0f, 1.0f, valeur) * 100.0f);
    else if (nom == "groove") reglerDepuisOsc ("groove", (float) entier);
    else if (nom == "gamme") reglerDepuisOsc ("mode", (float) entier);
    else if (nom == "tempo") reglerDepuisOsc ("tempo", juce::jlimit (40.0f, 240.0f, valeur));
    else if (nom == "tempo/pilote") reglerDepuisOsc ("tempo_pilote", entier != 0 ? 1.0f : 0.0f);
    else if (nom == "tempo/rampe") reglerDepuisOsc ("tempo_rampe", (float) entier);
    else if (nom.startsWith ("effet/"))
    {
        const int k = nom.fromFirstOccurrenceOf ("/", false, false).getIntValue();
        if (k >= 1 && k <= droz::boson::nbEffets)
            reglerDepuisOsc (("effet" + juce::String (k)).toRawUTF8(), appui ? 1.0f : 0.0f);
    }
    else if (nom == "tonique" || nom == "mode" || nom == "transposition" || nom == "montee"
             || nom == "respiration" || nom == "intensite" || nom == "quantification")
        reglerDepuisOsc (nom.toRawUTF8(), (float) entier);
}

void PluginProcessor::timerCallback()
{
    if (const int g = gesteMidi.exchange (-1); g >= 0)
        gesteDeveloppement (g); // demande par une note MIDI (fil audio)
    if (++ticksClave >= 10) // 500 ms
    {
        ticksClave = 0;
        publierClave();
    }
    if (++ticksGenerateurs >= 5) // 250 ms
    {
        ticksGenerateurs = 0;
        suivreGenerateurs();
    }
    if (++ticksMusiciens >= 4) // 200 ms
    {
        ticksMusiciens = 0;
        suivreMusiciens();
    }
    const int g = galaxieDemandee.exchange (-1);
    if (g < 0)
        return;
    const int c = caseDemandee.exchange (-1);
    if (g < (int) galaxies.size() && g != galaxieActive.load())
        changerGalaxie (g);
    if (c >= 0)
        envoyer ({ Ordre::armerSnapshot, (int8_t) c });
}

/** 0.7.1 : la clave imposee, publiee dans Boson (le DS, Orbiter et les autres la suivent). « Suivre le DS » : rien n'est
    ecrit, la case expire d'elle-meme. Fil de l'interface. */
void PluginProcessor::publierClave() noexcept
{
    const int m = claveEffective.load (std::memory_order_relaxed);
    if (m <= 0)
        return;
    const uint64_t maintenant = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    if (maCaseClave == nullptr)
        maCaseClave = claves.prendre (instance, maintenant);
    if (maCaseClave == nullptr)
        return;
    droz::boson::Clave k;
    k.source = droz::boson::Source::cosmogony;
    k.pas = 16;
    k.mesures = 1;
    k.impose = 1;
    k.accents[0] = cosmo::clave::masque (m);
    k.noiresParMesure = juce::jmax (0.5, noiresParMesureVue.load());
    k.origineNoires = 0.0;
    droz::boson::Claves::ecrire (*maCaseClave, k, maintenant);
}

int PluginProcessor::musiciensVus (std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens>& vues) const noexcept
{
    return zoneEcoute != nullptr ? zoneEcoute->lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1) : 0;
}

bool PluginProcessor::musicienExclu (uint64_t instance) const
{
    return std::find (musiciensExclus.begin(), musiciensExclus.end(), instance) != musiciensExclus.end();
}

void PluginProcessor::exclureMusicien (uint64_t instance, bool exclu)
{
    musiciensExclus.erase (std::remove (musiciensExclus.begin(), musiciensExclus.end(), instance), musiciensExclus.end());
    if (exclu)
        musiciensExclus.push_back (instance);
}

void PluginProcessor::suivreMusiciens()
{
    const int n = musiciensVus (vuesMusiciens);
    for (int i = 0; i < n; ++i)
        if (musicienExclu (vuesMusiciens[(size_t) i].instance))
            vuesMusiciens[(size_t) i].m.silence = 1; // ne compte plus (ni propositions, ni mix)
    cosmo::Musiciens::Courant c;
    c.tonique = ((toniqueEntendue.load() + transpoEntendue.load()) % 12 + 12) % 12;
    c.mineur = cosmo::Musiciens::gammeMineure (modeEntendu.load());
    c.densite = pj[0]->load() * 0.01f;
    c.energie = energie->load() * 0.01f;
    musiciens.analyser (vuesMusiciens, n, c, 0.2);
    musiciensActifs = musiciens.actifs();
    decalageMusiciens = musiciens.decalageEnergie();
    decalageMusiciensVu = pMixMusiciens->load() > 0.5f ? musiciens.decalageEnergie() : 0.0f;
    for (int t = 0; t < cosmo::Musiciens::nbTypes; ++t)
        if (! propositionArmee[(size_t) t])
            propositionVue[(size_t) t] = musiciens.proposition (t);

    // Validations quantifiees : elles partent a la mesure suivante (tout de suite si l'hote ne joue pas)
    const double pos = positionVue.load();
    for (int t = 0; t < cosmo::Musiciens::nbTypes; ++t)
    {
        if (! propositionArmee[(size_t) t] || (lectureVue.load() && pos < mesureArmee[(size_t) t]))
            continue;
        const int v = valeurArmee[(size_t) t];
        if (t == cosmo::Musiciens::tonalite)
        {
            const bool mineur = v >= 12;
            const int tonique = ((v % 12) - transpoEntendue.load() + 24) % 12;
            reglerParametre ("tonique", tonique);
            // garder la gamme si elle a deja la bonne couleur, sinon majeur (ionien) / mineur (eolien)
            if (cosmo::Musiciens::gammeMineure (juce::roundToInt (p[1]->load())) != mineur)
                reglerParametre ("mode", mineur ? 1 : 0);
        }
        else
            reglerParametre (t == cosmo::Musiciens::densite ? "densite" : "energie", v);
        propositionArmee[(size_t) t] = false;
        propositionVue[(size_t) t] = cosmo::Musiciens::aucune;
    }
}

void PluginProcessor::validerProposition (int type)
{
    if (type < 0 || type >= cosmo::Musiciens::nbTypes || propositionArmee[(size_t) type])
        return;
    const int v = musiciens.proposition (type);
    if (v == cosmo::Musiciens::aucune)
        return;
    const double npm = juce::jmax (0.5, noiresParMesureVue.load());
    valeurArmee[(size_t) type] = v;
    mesureArmee[(size_t) type] = (std::floor (positionVue.load() / npm + 1e-9) + 1.0) * npm;
    musiciens.validee (type);
    propositionArmee[(size_t) type] = true;
}

void PluginProcessor::ignorerProposition (int type)
{
    if (type < 0 || type >= cosmo::Musiciens::nbTypes)
        return;
    musiciens.ignorer (type);
    propositionArmee[(size_t) type] = false;
    propositionVue[(size_t) type] = cosmo::Musiciens::aucune;
}

PluginProcessor::~PluginProcessor()
{
    stopTimer();
    claves.quitter (instance);
    recepteur.arreter();
    *vivant = false;
    lien.quitterMeneur (instance);
}

bool PluginProcessor::envoyer (const Commande& c) noexcept
{
    const juce::SpinLock::ScopedLockType ecrivain (verrouEcrivains);
    const auto scope = fileCommandes.write (1);
    if (scope.blockSize1 + scope.blockSize2 == 0)
        return false;
    commandes[(size_t) (scope.blockSize1 > 0 ? scope.startIndex1 : scope.startIndex2)] = c;
    return true;
}

int PluginProcessor::piloterPiste (int ligne, const juce::String& nom, const juce::String& action, bool oui)
{
    std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
    const int nb = live2.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    int touchees = 0;
    for (int k = 0; k < nb; ++k)
    {
        const auto& v = vues[(size_t) k];
        if (ligne >= 0 ? k != ligne : ! juce::String::fromUTF8 (v.id.nom).trim().equalsIgnoreCase (nom.trim()))
            continue;
        auto p = v.pilote;
        if (action == "regenerer")
        {
            if (oui)
            {
                live2.ordonner (v.instance, droz::boson::v2::Ordre::regenerer);
                noterAction (juce::String::fromUTF8 ("Régénérer · ") + juce::String::fromUTF8 (v.id.nom) + juce::String::fromUTF8 (" refait sa phrase"));
            }
        }
        else if (action == "coupe" || action == "solo" || action == "fige")
        {
            (action == "coupe" ? p.coupee : (action == "solo" ? p.solo : p.figee)) = oui ? 1 : 0;
            live2.piloter (v.instance, p);
        }
        else
            return 0;
        ++touchees;
    }
    return touchees;
}

void PluginProcessor::poserNomPartie (const juce::String& nom)
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    std::memset (nomEntrant, 0, sizeof (nomEntrant));
    nom.copyToUTF8 (nomEntrant, sizeof (nomEntrant) - 1);
}

PluginProcessor::VuePartie PluginProcessor::vuePartie()
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    return { copiePartie, copiePartieArmee, copiePartieEnAttente };
}

std::vector<cosmo::Entree> PluginProcessor::journal()
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    if (journalArrive.load())
        return { journalEntrant.begin(), journalEntrant.begin() + nbJournalEntrant };
    return { copieJournal.begin(), copieJournal.begin() + nbCopieJournal };
}

std::array<cosmo::Snapshot, cosmo::nbSnapshots> PluginProcessor::snapshots()
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    return snapshotsArrives.load() ? snapshotsEntrants : copieSnapshots;
}

std::array<cosmo::Grille, cosmo::nbGrilles> PluginProcessor::grilles()
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    return grillesArrivees.load() ? grillesEntrantes : copieGrilles;
}

void PluginProcessor::poserGrilles (const std::array<cosmo::Grille, cosmo::nbGrilles>& g)
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    grillesEntrantes = g;
    grillesArrivees = true;
}

void PluginProcessor::couperAccord (juce::MidiBuffer& midi, int offset)
{
    for (int i = 0; i < nbNotesJouees; ++i)
        midi.addEvent (juce::MidiMessage::noteOff (canalAccords, notesJouees[(size_t) i]), offset);
    nbNotesJouees = 0;
}

juce::String PluginProcessor::texteEntree (const cosmo::Entree& e)
{
    static const char* types[] = { "Libre", "Intro", "Couplet", "Montée", "Drop", "Respiration", "Pont", "Outro" };
    static const char* notes[] = { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" };
    const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };
    juce::String s = "mes. " + juce::String ((int) e.mesure) + "  ";
    using Q = cosmo::Entree::Quoi;
    switch (e.quoi)
    {
        case Q::partie:
            s << "Partie : " << u8 (types[juce::jlimit (0, 7, (int) e.valeur)]);
            if (e.nom[0] != 0)
                s << u8 (" « ") << juce::String::fromUTF8 (e.nom, (int) strnlen (e.nom, sizeof (e.nom))) << u8 (" »");
            break;
        case Q::tonalite:
            s << u8 ("Tonalité : ") << u8 (notes[juce::jlimit (0, 11, e.valeur % 12)]) << " " << u8 (droz::boson::gamme (e.valeur / 12).nom).toLowerCase();
            if (e.transposition != 0)
                s << (e.transposition > 0 ? " +" : " ") << (int) e.transposition;
            break;
        case Q::montee: s << u8 ("Montée de ") << (int) e.valeur << " mes."; break;
        case Q::impact: s << "Impact (" << u8 ("intensité ") << (int) e.valeur << ")"; break;
        case Q::annule: s << u8 ("Drop annulé"); break;
        case Q::snapshot: s << "Snapshot " << ((int) e.valeur + 1); break;
        case Q::grille: s << "Grille " << ((int) e.valeur + 1); break;
    }
    return s;
}

cosmo::Reglages PluginProcessor::lireReglages() const noexcept
{
    cosmo::Reglages r;
    r.energie = energie->load() * 0.01f;
    r.tonique = juce::roundToInt (p[0]->load());
    r.mode = juce::roundToInt (p[1]->load());
    r.transposition = juce::roundToInt (p[2]->load());
    r.quantif = juce::roundToInt (p[3]->load());
    r.montee = juce::roundToInt (p[4]->load());
    r.respiration = juce::roundToInt (p[5]->load());
    r.intensite = juce::roundToInt (p[6]->load());
    return r;
}

void PluginProcessor::executer (const Commande& c) noexcept
{
    switch (c.ordre)
    {
        case Ordre::drop: // 24/12 : comme dans le DS, un second appui pendant l'attente ou la montee annule
            if (moteur.dropEnAttente() || moteur.phaseDrop() == droz::boson::PhaseDrop::montee) moteur.annulerDrop();
            else moteur.declencherDrop();
            break;
        case Ordre::annulerDrop: moteur.annulerDrop(); break;
        case Ordre::sauverSnapshot:
            moteur.sauverSnapshot (c.index, (c.option & 1) != 0, c.fondu, (c.option & 2) != 0);
            completerIdee (c.index);
            snapshotsAPublier = true;
            // une case est une scene : chaque plugin qui ecoute range aussi son etat dans cette case (garder partout)
            lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotGarde, galaxieActive.load(), c.index, 0.0));
            break;
        case Ordre::optionsSnapshot:
            moteur.reglerSnapshot (c.index, (c.option & 1) != 0, c.fondu, (c.option & 2) != 0);
            snapshotsAPublier = true;
            break;
        case Ordre::armerSnapshot:
            moteur.armerSnapshot (c.index);
            // les ecouteurs (Drum Sequencer, Biocycles) preparent leur memoire tout de suite
            lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotArme, galaxieActive.load(), c.index, 0.0));
            break;
        case Ordre::verrouBus:
        {
            // valeur < 0 : verrouiller le bus tel qu'il joue maintenant (energie, densite, complexite, symetrie
            // entendues), plutot que de le ramener a 50 % (retour Zomban 21/12)
            float v = c.valeur;
            if (c.option != 0 && v < 0.0f && c.index >= 0 && c.index < droz::boson::nbBus)
            {
                const auto b = (size_t) c.index;
                if (! moteur.verrou (c.index))
                {
                    v = energieEntendue.load();
                    densiteBus[b] = densiteEntendue.load();
                    complexiteBus[b] = complexiteEntendue.load();
                    symetrieBus[b] = symetrieEntendue.load();
                }
                else
                    v = moteur.energieBus (c.index);
            }
            moteur.verrouillerBus (c.index, c.option != 0, juce::jmax (0.0f, v));
            break;
        }
        case Ordre::recGeste: recSur (cosmo::looper::Cible::energie, longueurPrise); break;
        case Ordre::effacerGeste: supprimerCible (cosmo::looper::Cible::energie); break;
        case Ordre::longueurGeste: longueurPrise = juce::jlimit (1, droz::pulsar::maxMesures, (int) c.index); longueurPriseVue = longueurPrise; break;
        case Ordre::nouvellePrise:
            recSur ((cosmo::looper::Cible) juce::jlimit (0, cosmo::looper::nbCibles - 1, (int) c.index),
                    c.option > 0 ? (int) c.option : longueurPrise);
            break;
        case Ordre::finirPrise: looper.finir (c.index); break;
        case Ordre::supprimerPrise: looper.supprimer (c.index); break;
        case Ordre::muterPrise: looper.muter (c.index, c.option != 0); break;
        case Ordre::toutSupprimerPrises: looper.toutSupprimer(); break;
        case Ordre::recLooper:
            recLooper = c.index != 0;
            if (c.index == 0)
                looper.finirTout(); // Rec eteint : ce qui enregistre boucle, ce qui attendait disparait
            break;
        case Ordre::armerPartie: moteur.armerPartie (c.index < 0 ? (int) moteur.partieCourante().type : c.index, nomAudio); break;
        case Ordre::renommerPartie: moteur.renommerPartie (nomAudio); break;
        case Ordre::viderJournal: moteur.viderJournal(); break;
        case Ordre::armerGrille: moteur.armerGrille (c.index); break;
        case Ordre::choisirGrille: moteur.choisirGrilleSansAttendre (c.index); break;
    }
}

void PluginProcessor::recSur (cosmo::looper::Cible c, int mesures) noexcept
{
    const auto& ps = looper.toutes();
    for (int i = 0; i < cosmo::looper::nbPrises; ++i)
    {
        const auto& pr = ps[(size_t) i];
        if (! pr.utilisee || pr.cible != c)
            continue;
        if (looper.phase (i) == droz::pulsar::Phase::enregistre)
        {
            looper.finir (i);
            return;
        }
        if (looper.phase (i) == droz::pulsar::Phase::attente)
            return; // deja armee
    }
    looper.couperAutres (looper.nouvelle (c, mesures, heureMs(), mesureCourante));
}

void PluginProcessor::supprimerCible (cosmo::looper::Cible c) noexcept
{
    for (int i = 0; i < cosmo::looper::nbPrises; ++i)
        if (looper.toutes()[(size_t) i].utilisee && looper.toutes()[(size_t) i].cible == c)
            looper.supprimer (i);
}

void PluginProcessor::echangerSnapshots() noexcept
{
    // Seulement un essai de verrou : si l'interface le tient, on reessaie au bloc suivant.
    const juce::SpinLock::ScopedTryLockType essai (verrouSnapshots);
    if (! essai.isLocked())
        return;
    if (snapshotsArrives.exchange (false))
        moteur.chargerSnapshots (snapshotsEntrants);
    std::memcpy (nomAudio, nomEntrant, sizeof (nomAudio));
    if (partieArrivee.exchange (false))
        moteur.chargerPartie (partieEntrante);
    if (journalArrive.exchange (false))
        moteur.chargerJournal (journalEntrant.data(), nbJournalEntrant);
    if (grillesArrivees.exchange (false))
        moteur.chargerGrilles (grillesEntrantes);
    if (moteur.versionGrilles() != versionGrillesCopiee)
    {
        copieGrilles = moteur.toutesGrilles();
        versionGrillesCopiee = moteur.versionGrilles();
        versionGrillesVue.fetch_add (1);
    }
    copiePartie = moteur.partieCourante();
    copiePartieArmee = moteur.prochainePartie();
    copiePartieEnAttente = moteur.partieArmeeEnAttente();
    if (moteur.versionJournal() != versionJournalCopiee)
    {
        nbCopieJournal = moteur.nbJournal();
        for (int i = 0; i < nbCopieJournal; ++i)
            copieJournal[(size_t) i] = moteur.entreeJournal (i);
        versionJournalCopiee = moteur.versionJournal();
        versionJournalVue.fetch_add (1);
    }
    if (looperArrive.exchange (false))
    {
        looper.toutEteindre (0.0, [] (double, bool, int, int) {}); // rien n'a encore joue
        looper = looperEntrant;
        copieLooper = looperEntrant;
        versionLooperCopiee = looper.version();
    }
    else if (looper.version() != versionLooperCopiee)
    {
        copieLooper = looper;
        versionLooperCopiee = looper.version();
        versionLooperVue.fetch_add (1);
    }
    if (snapshotsAPublier)
    {
        copieSnapshots = moteur.tousSnapshots();
        snapshotsAPublier = false;
    }
    uint32_t bits = 0;
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
        if (moteur.tousSnapshots()[(size_t) i].plein)
            bits |= 1u << i;
    snapshotsPleins = bits;
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur version (1) ne changent JAMAIS apres une sortie :
    // les projets et les automations des DAW en dependent. Les libelles, eux, peuvent changer.
    using Choix = juce::AudioParameterChoice;
    using Entier = juce::AudioParameterInt;
    const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "energie", 1 }, u8 ("Énergie"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "tonique", 1 }, "Tonique",
        juce::StringArray { "Do", u8 ("Do♯"), u8 ("Ré"), u8 ("Mi♭"), "Mi", "Fa", u8 ("Fa♯"), "Sol", u8 ("La♭"), "La", u8 ("Si♭"), "Si" }, 9));
    // "mode" : les 25 gammes de Compost ; les 8 premieres sont les anciens modes, dans le meme ordre.
    layout.add (std::make_unique<Choix> (juce::ParameterID { "mode", 1 }, "Gamme", nomsGammes(), 1));
    layout.add (std::make_unique<Entier> (juce::ParameterID { "transposition", 1 }, "Transposition", -12, 12, 0,
        juce::AudioParameterIntAttributes().withLabel ("dt")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "quantification", 1 }, "Quantification",
        juce::StringArray { u8 ("Immédiat"), "Temps", "Mesure", "Fin de grille", "Cycle" }, 2));
    layout.add (std::make_unique<Entier> (juce::ParameterID { "montee", 1 }, u8 ("Montée"), 1, 32, 2,
        juce::AudioParameterIntAttributes().withLabel ("mes")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "respiration", 1 }, "Respiration",
        juce::StringArray { "Aucune", "Croche", "Temps", "2 temps", "Mesure" }, 2));
    layout.add (std::make_unique<Entier> (juce::ParameterID { "intensite", 1 }, u8 ("Intensité"), 1, 5, 3));

    // Jeu a la main et en-tete de partition (12/12, Cosmogony V2), publies par Boson (zone de jeu)
    const auto pourcent = [&] (const char* id, const char* nom, float defaut)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, u8 (nom),
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaut, juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    pourcent ("densite", "Densité", 50.0f);
    pourcent ("complexite", "Complexité", 50.0f);
    pourcent ("symetrie", "Symétrie", 50.0f);
    pourcent ("swing", "Swing", 0.0f);
    pourcent ("humain", "Humanisation", 0.0f);
    layout.add (std::make_unique<Choix> (juce::ParameterID { "groove", 1 }, "Groove", nomsGrooves(), 0));
    {
        auto l = nomsStylesDS();
        l.insert (0, u8 ("Chacun le sien"));
        layout.add (std::make_unique<Choix> (juce::ParameterID { "style_ds", 1 }, "Style Drum Sequencer", l, 0));
    }
    {
        juce::StringArray l { u8 ("Chacun le sien") };
        for (int k = 0; k < cosmo::compostlien::nbStyles; ++k)
            l.add (u8 (cosmo::compostlien::nomsStyles[k]));
        layout.add (std::make_unique<Choix> (juce::ParameterID { "style_compost", 1 }, "Style Compost", l, 0));
    }
    for (int i = 1; i <= droz::boson::nbEffets; ++i)
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "effet" + juce::String (i), 1 },
                                                               "Effet " + juce::String (i), false));
    // Style general du live (12/12, Zomban) : un style pour tous les generateurs (rang dans les styles du DS)
    {
        auto l = nomsStylesDS();
        l.insert (0, u8 ("Aucun"));
        layout.add (std::make_unique<Choix> (juce::ParameterID { "style_general", 1 }, u8 ("Style du live"), l, 0));
    }
    // Clave du morceau (0.7.1, Zomban 21/12) : suivre le DS, ou imposer un modele a tout le live
    {
        juce::StringArray l;
        for (const auto& m : cosmo::clave::modeles)
            l.add (juce::String::fromUTF8 (m.nom));
        layout.add (std::make_unique<Choix> (juce::ParameterID { "clave_morceau", 1 }, "Clave du morceau", l, 0));
    }
    // Arc (12/12, repris du Drum Sequencer) : energie et densite montent et descendent mesure par mesure, pour tous
    layout.add (std::make_unique<Choix> (juce::ParameterID { "arc", 1 }, "Arc", juce::StringArray { "Off", "8 mesures", "16 mesures", "32 mesures" }, 0));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "arc_forme", 1 }, "Forme de l'arc",
        juce::StringArray { u8 ("Montée"), u8 ("Montée 2e moitié"), "Vague", u8 ("Montée puis chute") }, 0));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "arc_profondeur", 1 }, "Profondeur de l'arc",
        juce::StringArray { u8 ("± 10 %"), u8 ("± 20 %"), u8 ("± 35 %"), u8 ("± 50 %") }, 1));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "arc_drop", 1 }, "Arc qui finit en drop", false));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "arc_cible", 1 }, u8 ("Ce que l'arc bouge"),
        juce::StringArray { u8 ("Énergie et densité"), u8 ("Énergie, densité et forme") }, 0));
    // Tempo (12/12) : demande a l'hote par le script Bitwig « Droz Cosmogony » (OSC local, port 9102)
    // 0.6 : mix subtil des Oreilles (l'energie des musiciens pousse celle du live de +/- 10 %), coupe par defaut
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mix_musiciens", 1 }, u8 ("Mix subtil des musiciens"), false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "tempo_pilote", 1 }, u8 ("Cosmogony mène le tempo"), false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "tempo", 1 }, "Tempo",
        juce::NormalisableRange<float> (40.0f, 240.0f, 0.1f), 120.0f, juce::AudioParameterFloatAttributes().withLabel ("BPM")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "tempo_rampe", 1 }, u8 ("Rampe de tempo"),
        juce::StringArray { u8 ("D'un coup"), "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 0));

    // 0.8 (22/12) : Preparer la suite. Le bouton se mappe a un controleur dans l'hote (maintenu ou bascule).
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "preparer", 1 }, u8 ("Préparer la suite"), false));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "prepa_quand", 1 }, u8 ("Quand la suite tombe"),
        juce::StringArray { "Cycle", "Mesure", "Drop", "Fondu" }, 1));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "prepa_garder", 1 }, u8 ("Garder la suite en idée"), false));
    // 0.8 : pads de la Main au-dela du jeu (droz/conduite.h), 50 = neutre
    pourcent ("registre", "Registre", 50.0f);
    pourcent ("brillance", "Brillance", 50.0f);
    pourcent ("groupe", "Lead seul / groupe", 50.0f);
    pourcent ("dialogue", "Unisson / dialogue", 50.0f);
    pourcent ("dissonance", "Dissonance", 50.0f);
    pourcent ("mouvement", "Mouvement harmonique", 50.0f);
    pourcent ("batt_hats", "Hats et percs", 50.0f);
    pourcent ("batt_ks", "Kick et snare", 50.0f);

    return layout;
}

juce::StringArray PluginProcessor::nomsGammes()
{
    juce::StringArray n;
    for (const auto& g : droz::boson::gammes())
        n.add (juce::String::fromUTF8 (g.nom));
    return n;
}

juce::StringArray PluginProcessor::nomsGrooves()
{
    juce::StringArray n;
    for (const auto& g : droz::boson::grooves())
        n.add (juce::String::fromUTF8 (g.nom));
    return n;
}

juce::StringArray PluginProcessor::nomsStylesDS()
{
    juce::StringArray n;
    for (const auto& st : cosmo::stylesDS)
        n.add (juce::String::fromUTF8 (st.nom));
    return n;
}

juce::String PluginProcessor::nomPriseGarde (const cosmo::looper::Prise& pr, int i)
{
    const bool dansCopie = i >= 0 && i < cosmo::looper::nbPrises;
    droz::boson::Fiche f;
    char nom[droz::boson::tailleNomParam] {};
    if (annuaire->lire (pr.instance, f, pr.numero, nom))
        return juce::String::fromUTF8 (f.nom) + juce::String::fromUTF8 (" · ") + juce::String::fromUTF8 (nom);
    return dansCopie ? nomsGardes[(size_t) i] : juce::String();
}

juce::String PluginProcessor::pluginDePrise (int i)
{
    if (i < 0 || i >= cosmo::looper::nbPrises)
        return {};
    const auto& v = prisesVues[(size_t) i];
    if (v.cible.load() == (int) cosmo::looper::Cible::midi)
        return "MIDI";
    if (v.cible.load() != (int) cosmo::looper::Cible::externe)
        return "Cosmogony";
    droz::boson::Fiche f;
    if (annuaire->lire (v.instance.load(), f))
        return juce::String::fromUTF8 (f.nom);
    const auto g = nomsGardes[(size_t) i];
    if (g.contains (juce::String::fromUTF8 (" · ")))
        return g.upToFirstOccurrenceOf (juce::String::fromUTF8 (" · "), false, false);
    return juce::String::fromUTF8 (droz::boson::nomSource ((droz::boson::Source) v.source.load()));
}

juce::String PluginProcessor::nomPrise (int i)
{
    if (i < 0 || i >= cosmo::looper::nbPrises)
        return {};
    const auto& v = prisesVues[(size_t) i];
    const int c = v.cible.load();
    if (c == (int) cosmo::looper::Cible::midi)
        return "MIDI · canal " + juce::String (canalLooper.load());
    if (c != (int) cosmo::looper::Cible::externe)
        return juce::String::fromUTF8 ("Cosmogony · ") + juce::String::fromUTF8 (cosmo::looper::nomCible ((cosmo::looper::Cible) c));
    droz::boson::Fiche f;
    char nom[droz::boson::tailleNomParam] {};
    if (annuaire->lire (v.instance.load(), f, v.numero.load(), nom))
    {
        const auto n = juce::String::fromUTF8 (f.nom) + juce::String::fromUTF8 (" · ") + juce::String::fromUTF8 (nom);
        nomsGardes[(size_t) i] = n;
        return n;
    }
    if (nomsGardes[(size_t) i].isNotEmpty())
        return nomsGardes[(size_t) i] + juce::String::fromUTF8 (" (absent)");
    return juce::String::fromUTF8 (droz::boson::nomSource ((droz::boson::Source) v.source.load())) + juce::String::fromUTF8 (" · réglage ")
           + juce::String (v.numero.load() + 1);
}

juce::StringArray PluginProcessor::tagsPrise (int i)
{
    juce::StringArray t;
    if (i < 0 || i >= cosmo::looper::nbPrises)
        return t;
    const int c = prisesVues[(size_t) i].cible.load();
    t.add (pluginDePrise (i));
    if (c == (int) cosmo::looper::Cible::midi)
        t.addIfNotAlreadyThere ("MIDI");
    else
    {
        const auto n = nomPrise (i).fromLastOccurrenceOf (juce::String::fromUTF8 (" · "), false, false);
        t.add (juce::String::fromUTF8 (droz::boson::familleReglage (n.toRawUTF8())));
    }
    return t;
}

std::array<float, 64> PluginProcessor::formePrise (int i)
{
    std::array<float, 64> f {};
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    const auto& l = looperArrive.load() ? looperEntrant : copieLooper;
    if (i < 0 || i >= cosmo::looper::nbPrises)
        return f;
    const auto& pr = l.toutes()[(size_t) i];
    if (! pr.utilisee)
        return f;
    if (const auto* bm = l.boucleDe (i))
    {
        // MIDI : la hauteur des notes jouees le long de la boucle (0 = rien)
        const double longueur = bm->mesures * 4.0;
        for (int k = 0; k < bm->nb; ++k)
        {
            const auto& n = bm->notes[(size_t) k];
            if (n.statut != 0x90 || longueur <= 0.0)
                continue;
            const int x = juce::jlimit (0, 63, (int) (n.t / longueur * 64.0));
            f[(size_t) x] = juce::jmax (f[(size_t) x], 0.1f + 0.9f * (float) n.note / 127.0f);
        }
        return f;
    }
    const int total = pr.automation.nbPoints();
    if (total <= 0)
        return f;
    for (int k = 0; k < 64; ++k)
        f[(size_t) k] = pr.automation.points()[(size_t) juce::jlimit (0, total - 1, k * total / 64)];
    return f;
}

void PluginProcessor::prepareToPlay (double rate, int)
{
    sampleRate = rate > 0.0 ? rate : 48000.0;
    energieLissee.reset (sampleRate, 50.0f);
    launchpadPret = false;
    energieLissee.snap (energie->load() * 0.01f);
    mixLisse.reset (sampleRate, 2.0);
    mixLisse.setCurrentAndTargetValue (decalageMusiciens.load());
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // Cosmogony ne produit pas de son : la sortie audio reste muette.
    buffer.clear();

    // 1. Commandes : notes MIDI. Launchpad : page master (Launchpad.h). Sinon : 36 drop, 37 annuler, 48 a 63 snapshots.
    const bool lp = launchpad.load();
    const int canalL = juce::jlimit (1, 16, canalLooper.load());
    nbNotesRecues = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        // Canal du looper : les notes vont aux prises MIDI (et ressortent telles quelles), jamais aux commandes.
        if (msg.getChannel() == canalL && (msg.isNoteOn() || msg.isNoteOff()))
        {
            if (nbNotesRecues < (int) notesRecues.size())
                notesRecues[(size_t) nbNotesRecues++] = { m.samplePosition, msg.isNoteOn(), msg.getNoteNumber(), (int) msg.getVelocity() };
            continue;
        }
        if (lp && msg.isController() && msg.getControllerNumber() == cosmo::launchpad::ccGarder)
        {
            garderTenu = msg.getControllerValue() > 0;
            continue;
        }
        if (! lp && saisieClavier.load())
        {
            // Saisie : on joue un accord (ou une note), au relache il devient un pas de la grille qui joue.
            if (msg.isNoteOn())
            {
                ++notesTenues;
                classesSaisie |= (uint16_t) (1u << (msg.getNoteNumber() % 12));
                basseSaisie = juce::jmin (basseSaisie, msg.getNoteNumber());
            }
            else if (msg.isNoteOff() && notesTenues > 0 && --notesTenues == 0 && classesSaisie != 0)
            {
                droz::boson::Accord a;
                if (cosmo::harmonie::reconnaitre (classesSaisie, basseSaisie % 12, moteur.toniqueCourante(), moteur.modeCourant(),
                                                  moteur.transpositionCourante(), a))
                {
                    a.duree = (uint16_t) juce::jlimit (1, 4 * cosmo::ticksMesure, dureeSaisie.load());
                    moteur.ajouterPas (a);
                }
                classesSaisie = 0;
                basseSaisie = 127;
            }
            continue;
        }
        // Scenes par Program Change : Bank Select (CC 0) = Galaxy, programme = case.
        if (msg.isController() && msg.getControllerNumber() == 0)
        {
            galaxiePC.store (juce::jlimit (0, maxGalaxies - 1, msg.getControllerValue()));
            continue;
        }
        if (msg.isProgramChange())
        {
            const int c = msg.getProgramChangeNumber() % cosmo::nbSnapshots;
            const int g = galaxiePC.load();
            if (g >= 0 && g != galaxieActive.load())
            {
                caseDemandee.store (c);
                galaxieDemandee.store (g); // le fil de l'interface change de Galaxy, puis arme la case
            }
            else
            {
                moteur.armerSnapshot (c);
                lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotArme, galaxieActive.load(), c, 0.0));
            }
            continue;
        }
        if (! msg.isNoteOn())
            continue;
        const int note = msg.getNoteNumber();
        if (lp)
        {
            using A = cosmo::launchpad::Action;
            const auto a = cosmo::launchpad::lire (note, garderTenu);
            switch (a.action)
            {
                case A::snapshot: moteur.armerSnapshot (a.index); break;
                case A::garder: moteur.sauverSnapshot (a.index, false, 0); completerIdee (a.index); snapshotsAPublier = true; break;
                case A::verrou: moteur.verrouillerBus (a.index, ! moteur.verrou (a.index), moteur.energieBus (a.index)); break;
                case A::drop: moteur.declencherDrop(); break;
                case A::annuler: moteur.annulerDrop(); break;
                case A::rec: recSur (cosmo::looper::Cible::energie, longueurPrise); break;
                case A::effacer: supprimerCible (cosmo::looper::Cible::energie); break;
                case A::rien: break;
            }
            continue;
        }
        // Carte commune DS / Orbiter / Cosmogony, sur le canal des commandes seulement (un clavier mal route ne lance rien)
        if (msg.getChannel() != juce::jlimit (1, 16, canalCommandes.load()))
            continue;
        if (note >= 36 && note < 36 + cosmo::nbSnapshots)
        {
            moteur.armerSnapshot (note - 36);
            lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotArme, galaxieActive.load(), note - 36, 0.0));
        }
        else if (note == 52) gesteMidi.store (0); // Varier
        else if (note == 53)
        {
            // Drop ; un second appui pendant l'attente ou la montee l'annule
            if (moteur.dropEnAttente() || moteur.phaseDrop() == droz::boson::PhaseDrop::montee) moteur.annulerDrop();
            else moteur.declencherDrop();
        }
        else if (note == 58)
        {
            const int c = moteur.snapshotActuel();
            if (c >= 0)
            {
                moteur.sauverSnapshot (c, false, 0);
                completerIdee (c);
                snapshotsAPublier = true;
            }
        }
        else if (note >= 59 && note <= 61) gesteMidi.store (note - 58); // Developper, Contraster, Depouiller
        else if (note == 62) moteur.annulerDrop();
    }
    midi.clear();
    echangerSnapshots(); // avant les commandes : le nom de partie tape arrive avec son ordre
    {
        const auto scope = fileCommandes.read (fileCommandes.getNumReady());
        for (int i = 0; i < scope.blockSize1; ++i) executer (commandes[(size_t) (scope.startIndex1 + i)]);
        for (int i = 0; i < scope.blockSize2; ++i) executer (commandes[(size_t) (scope.startIndex2 + i)]);
    }

    // 2. Position : celle de l'hote s'il joue, sinon notre horloge au dernier tempo connu.
    bool lecture = false;
    double debut = horloge, noiresParMesure = 4.0;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            if (const auto bpm = pos->getBpm()) dernierTempo = juce::jlimit (20.0, 999.0, *bpm);
            if (const auto sig = pos->getTimeSignature())
                if (sig->numerator > 0 && sig->denominator > 0)
                    noiresParMesure = 4.0 * sig->numerator / sig->denominator;
            if (pos->getIsPlaying())
                if (const auto ppq = pos->getPpqPosition())
                {
                    lecture = true;
                    debut = *ppq;
                }
        }
    const double fin = debut + n * dernierTempo / (60.0 * sampleRate);
    horloge = fin;
    mesureCourante = (int) std::floor (debut / juce::jmax (0.25, noiresParMesure) + 1.0e-9) + 1;
    mesureVue.store (mesureCourante, std::memory_order_relaxed);

    // 2 bis. Preparer la suite (0.8) : les reglages preparables restent figes tant qu'on prepare, puis tout bascule au
    // moment choisi (cycle = fin de grille, mesure, impact du drop, ou mesure + fondu de 2 mesures).
    const int blocsCalme = juce::jmax (1, juce::roundToInt (0.4 * sampleRate / juce::jmax (1, n)));
    {
        const double npm = juce::jmax (0.25, noiresParMesure);
        prepa.quand.store (juce::jlimit (0, 3, juce::roundToInt (pQuand->load())), std::memory_order_relaxed);
        prepa.reglerLongueurFondu (npm * cosmo::prepa::mesuresFondu);
        const auto ecrireLigne = [this, n] (int ligne, uint64_t inst, int num, float v)
        {
            reglagesBoson->ecrire (ligne, inst, num, v);
            blocsLignePrepa[(size_t) (ligne - cosmo::prepa::premiereLigne)] = juce::roundToInt (2.0 * sampleRate / juce::jmax (1, n)) + 1;
        };
        prepa.appliquerRetraits (ecrireLigne);
        const auto bascule = prepa.debutBloc (pPreparer->load() > 0.5f, debut, fin, [&] (double d, double f, double& t)
        {
            using Q = cosmo::prepa::Quand;
            switch ((Q) prepa.quand.load (std::memory_order_relaxed))
            {
                case Q::cycle: return moteur.tombeA (d, f, droz::boson::Quantif::finGrille, t);
                case Q::drop:
                {
                    const double imp = moteur.mesureImpactNoires();
                    if (imp > 0.0 && imp < f)
                    {
                        t = juce::jmax (d, imp);
                        return true;
                    }
                    return false;
                }
                case Q::mesure: case Q::fondu: break;
            }
            return moteur.tombeA (d, f, droz::boson::Quantif::mesure, t);
        });
        if (bascule.tombe)
        {
            prepa.imposerDistants (ecrireLigne);
            const int g = prepa.grillePreparee.exchange (-1);
            if (g >= 0)
                moteur.lancerGrille (g, bascule.position);
            const int idee = prepa.ideePreparee.exchange (-1);
            if (idee >= 0)
                moteur.armerSnapshot (idee, true);
            if (prepa.regenerer.exchange (false))
            {
                // Varier : chaque piste du live refait sa phrase (Boson v2)
                std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues;
                const int nb = live2.lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
                for (int i = 0; i < nb; ++i)
                    live2.ordonner (vues[(size_t) i].instance, droz::boson::v2::Ordre::regenerer);
            }
            // Avant : l'etat juste apres la bascule
            const int a = teteAvants.load();
            for (int k = 0; k < prepa.nombre(); ++k)
                avants[(size_t) a].v[(size_t) k].store (prepa.valeurVoulue (k), std::memory_order_relaxed);
            avants[(size_t) a].grille.store (g >= 0 ? g : moteur.grilleQuiJoue());
            teteAvants.store ((a + 1) % nbAvants);
            avantsPleins.store (juce::jmin (nbAvants, avantsPleins.load() + 1));
            garderALaBascule = pGarderPrepa->load() > 0.5f;
            basculesVues.fetch_add (1);
        }
        prepa.rendreDistants (blocsCalme, ecrireLigne);
        for (int i = 0; i < cosmo::prepa::maxDistants; ++i)
            if (blocsLignePrepa[(size_t) i] > 0 && --blocsLignePrepa[(size_t) i] == 0 && prepa.distants[(size_t) i].instance.load() == 0)
                reglagesBoson->ecrire (cosmo::prepa::premiereLigne + i, 0, 0, 0.0f); // ligne liberee 2 s apres
    }

    // 3. Moteur
    auto reglages = lireReglages();
    // Jeu a la main : valeurs des curseurs, puis la scene rappelee (tant que la main n'y touche pas), puis le looper.
    namespace lp_ = cosmo::looper;
    const double dureeBloc = juce::jmax (1e-9, fin - debut);
    const int blocsTenue = juce::jmax (1, juce::roundToInt (0.3 * sampleRate / juce::jmax (1, n)));
    std::array<float, lp_::nbCiblesAutomation> main {
        reglages.energie, pj[0]->load() * 0.01f, pj[1]->load() * 0.01f, pj[2]->load() * 0.01f, pj[3]->load() * 0.01f, pj[4]->load() * 0.01f
    };
    std::array<float, lp_::nbCiblesAutomation> effectif {};
    for (int k = 0; k < lp_::nbCiblesAutomation; ++k)
    {
        auto& pre = precedentes[(size_t) k];
        const bool bouge = pre >= 0.0f && std::abs (main[(size_t) k] - pre) > 1.0e-5f;
        if (bouge)
        {
            // Mode mapping : avec Rec, toucher un geste cree sa prise (une seule a la fois par cible)
            if (recLooper.load() && looper.enCours ((lp_::Cible) k) < 0)
                looper.couperAutres (looper.nouvelle ((lp_::Cible) k, longueurPrise, heureMs(), mesureCourante));
            blocsDepuisMain[(size_t) k] = 0;
            if (k >= 1)
                sceneTient[(size_t) (k - 1)] = false; // la main reprend la valeur de la scene
        }
        else if (blocsDepuisMain[(size_t) k] < 1000)
            ++blocsDepuisMain[(size_t) k];
        pre = main[(size_t) k];
        float v = main[(size_t) k];
        if (k >= 1 && sceneTient[(size_t) (k - 1)])
        {
            const float sc[5] = { jeuScene.densite, jeuScene.complexite, jeuScene.symetrie, jeuScene.swing, jeuScene.humain };
            v = sc[k - 1];
        }
        effectif[(size_t) k] = looper.automation ((lp_::Cible) k, debut, fin, noiresParMesure, v, blocsDepuisMain[(size_t) k] < blocsTenue);
    }
    reglages.energie = effectif[0];
    // Arc : le point Energie / Densite bouge mesure par mesure (meme formule que le Drum Sequencer, meme origine :
    // la mesure 1 du morceau), applique a ce qui est publie. Arc qui finit en drop : la montee part pour tomber a la fin.
    {
        static constexpr int L[] = { 0, 8, 16, 32 };
        const int arcL = L[juce::jlimit (0, 3, juce::roundToInt (pArc->load()))];
        const int mesure = (int) std::floor (debut / juce::jmax (0.25, noiresParMesure) + 1.0e-9);
        arcMesuresCourant = arcL;
        if (arcL > 1)
        {
            const int dans = ((mesure % arcL) + arcL) % arcL;
            const float q = arcA (juce::roundToInt (pArcForme->load()), juce::roundToInt (pArcProfondeur->load()), arcL, dans);
            arcValeurCourante = q;
            arcPhaseCourante = (float) (dans / (double) arcL);
            // « Fin en drop » retire de l'interface (Zomban, 18/12) : le parametre arc_drop reste (identifiant stable)
            // mais n'agit plus, pour qu'un ancien projet qui l'avait allume ne lance pas de drops tout seul.
            if (constexpr bool arcFinitEnDrop = false; arcFinitEnDrop && pArcDrop->load() > 0.5f && lecture)
            {
                const int montee = juce::jlimit (1, arcL - 1, reglages.montee);
                const int arcNumero = (int) std::floor (mesure / (double) arcL);
                // declencherDrop part a la prochaine mesure : on le demande pendant la mesure qui precede la montee
                if (dans == arcL - montee - 1 && arcNumero != arcDropFait)
                {
                    arcDropFait = arcNumero;
                    moteur.declencherDrop();
                }
            }
        }
        else
        {
            arcValeurCourante = 0.0f;
            arcPhaseCourante = 0.0f;
        }
        arcValeurVue = arcValeurCourante;
        arcPhaseVue = arcPhaseCourante;
        arcMesuresVue = arcMesuresCourant;
        effectif[1] = juce::jlimit (0.0f, 1.0f, effectif[1] + arcValeurCourante);
        if (pArcCible->load() > 0.5f) // l'arc pousse aussi la Forme : plus complexe et moins carre en montant
        {
            effectif[2] = juce::jlimit (0.0f, 1.0f, effectif[2] + arcValeurCourante);
            effectif[3] = juce::jlimit (0.0f, 1.0f, effectif[3] - arcValeurCourante);
        }
    }
    // Looper MIDI : ce qu'on joue sur son canal entre dans les prises qui enregistrent et ressort tel quel.
    // Avec Rec, la premiere note cree la prise MIDI.
    for (int i = 0; i < nbNotesRecues; ++i)
        if (notesRecues[(size_t) i].on && recLooper.load() && looper.enCours (lp_::Cible::midi) < 0)
        {
            looper.nouvelle (lp_::Cible::midi, longueurPrise, heureMs(), mesureCourante);
            break;
        }
    // Gestes des autres plugins Droz (mappage) : la main sur leurs reglages ; avec Rec, un reglage touche cree sa prise
    {
        droz::boson::Evenement ev;
        for (int k = 0; k < 256 && lien.recevoir (curseurGestes, ev); ++k)
        {
            if (ev.type != droz::boson::TypeEvenement::geste)
                continue;
            const auto inst = droz::boson::instanceGeste (ev);
            const int num = droz::boson::numeroGeste (ev);
            const bool finG = droz::boson::finGeste (ev);
            if (prepa.geste (inst, num, (int) ev.source, ev.extra, finG))
                continue; // on prepare : noté, il ne joue pas (et le looper ne l'enregistre pas)
            looper.geste (inst, num, ev.extra, finG);
            if (! finG && ! looper.dejaPris (inst, num) && recLooper.load() && looper.enCours (lp_::Cible::externe, inst, num) < 0 && ! priseRefusee (inst, num))
                looper.couperAutres (looper.nouvelleExterne (inst, num, (uint8_t) ev.source, ev.extra, longueurPrise, heureMs(), mesureCourante));
        }
    }
    looper.avancerExternes (debut, fin, noiresParMesure, blocsTenue, [&] (int i, uint64_t inst, int num, float v, bool actif)
    {
        auto& l = lignesEcrites[(size_t) i];
        if (! actif)
        {
            if (l.actif)
            {
                reglagesBoson->ecrire (i, 0, 0, 0.0f);
                l.actif = false;
            }
            return;
        }
        if (! l.actif || l.instance != inst || l.numero != num || std::abs (l.valeur - v) > 1.0f / 512.0f)
        {
            reglagesBoson->ecrire (i, inst, num, v);
            l = { true, inst, num, v };
        }
    });
    for (int i = 0; i < nbNotesRecues; ++i)
    {
        const auto& r = notesRecues[(size_t) i];
        looper.entree (debut + dureeBloc * r.offset / juce::jmax (1, n), r.on, r.note, r.force);
    }
    moteur.regler (reglages);
    const auto sortie = moteur.avancer (debut, fin, noiresParMesure, lecture, dernierTempo);
    if (sortie.snapshotRappele >= 0)
        lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotTombe, galaxieActive.load(), sortie.snapshotRappele,
                                                     sortie.positionSnapshot));

    for (int i = 0; i < nbNotesRecues; ++i)
    {
        const auto& r = notesRecues[(size_t) i];
        midi.addEvent (r.on ? juce::MidiMessage::noteOn (canalL, r.note, (juce::uint8) juce::jlimit (1, 127, r.force))
                            : juce::MidiMessage::noteOff (canalL, r.note), juce::jlimit (0, juce::jmax (0, n - 1), r.offset));
    }
    looper.avancerMidi (debut, fin, noiresParMesure, [&] (double pos, bool on, int note, int force)
    {
        const int offset = juce::jlimit (0, juce::jmax (0, n - 1), (int) ((pos - debut) / dureeBloc * n));
        midi.addEvent (on ? juce::MidiMessage::noteOn (canalL, note, (juce::uint8) juce::jlimit (1, 127, force))
                          : juce::MidiMessage::noteOff (canalL, note), offset);
    });

    // Scene rappelee : son jeu a la main (densite, complexite, symetrie, swing, humain, effets) prend la place des curseurs.
    if (sortie.snapshotRappele >= 0)
    {
        const auto& sc = moteur.tousSnapshots()[(size_t) sortie.snapshotRappele];
        if (sc.jeu.plein)
        {
            jeuScene = sc.jeu;
            sceneTient = { true, true, true, true, true };
            effetsScene = sc.jeu.effets;
            effetsSceneTiennent = true;
            if (sc.jeu.clave >= 0)
            {
                claveScene = sc.jeu.clave;
                claveSceneTient = true;
            }
        }
        // 0.8 : la carte Idee ramene aussi sa grille, ses pads de la Main et les rangs des pistes
        if (sc.grille >= 0 && sc.grille != moteur.grilleQuiJoue())
            moteur.lancerGrille (sc.grille, sortie.positionSnapshot);
        if (sc.conduitePleine)
        {
            conduiteScene = sc.conduite;
            conduiteTient = true;
        }
        appliquerRangs (sc);
    }
    // Pads de la Main (0.8) : la valeur de l'idee rappelee tient jusqu'a ce que la main touche un de ces pads.
    std::array<float, cosmo::nbConduite> conduite {};
    {
        bool bouge = false;
        for (int k = 0; k < cosmo::nbConduite; ++k)
        {
            const float v = pConduite[(size_t) k]->load() * 0.01f;
            bouge = bouge || std::abs (v - conduitePrecedente[(size_t) k]) > 1.0e-5f;
            conduitePrecedente[(size_t) k] = v;
            conduite[(size_t) k] = v;
        }
        if (bouge)
            conduiteTient = false;
        if (conduiteTient)
            conduite = conduiteScene;
        for (int k = 0; k < cosmo::nbConduite; ++k)
            conduiteEntendue[k].store (conduite[(size_t) k], std::memory_order_relaxed);
    }
    {
        const int claveMain = juce::jlimit (0, cosmo::clave::nbModeles - 1, juce::roundToInt (pClave->load()));
        if (clavePrecedente >= 0 && claveMain != clavePrecedente)
            claveSceneTient = false;
        clavePrecedente = claveMain;
        claveEffective.store (claveSceneTient ? claveScene : claveMain, std::memory_order_relaxed);
    }
    uint8_t effetsMain = 0;
    for (int i = 0; i < droz::boson::nbEffets; ++i)
        if (pEffets[(size_t) i]->load() > 0.5f)
            effetsMain = (uint8_t) (effetsMain | (1u << i));
    if (effetsMain != effetsPrecedents)
        effetsSceneTiennent = false;
    effetsPrecedents = effetsMain;
    const uint8_t effets = effetsSceneTiennent ? effetsScene : effetsMain;
    {
        cosmo::JeuSnap j;
        j.densite = effectif[1];
        j.complexite = effectif[2];
        j.symetrie = effectif[3];
        j.swing = effectif[4];
        j.humain = effectif[5];
        j.effets = effets;
        j.clave = (int8_t) claveEffective.load (std::memory_order_relaxed);
        moteur.poserJeu (j);
    }
    // 0.8 : « Garder » dans Preparer : la suite qui vient de tomber devient une carte Idee (premiere case vide)
    if (garderALaBascule)
    {
        garderALaBascule = false;
        const int i = moteur.premiereCaseVide();
        if (i >= 0)
        {
            moteur.sauverSnapshot (i, false, 0);
            completerIdee (i);
            snapshotsAPublier = true;
            lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotGarde, galaxieActive.load(), i, 0.0));
        }
    }

    // Grille jouee en notes MIDI (canal 16), pour l'entendre avec n'importe quel synthe.
    {
        const bool sortir = sortieAccords.load();
        if (! sortir && sortieEtait)
            couperAccord (midi, 0);
        if (sortir && (sortie.pasChange || ! sortieEtait))
        {
            const double duree = juce::jmax (1e-9, fin - debut);
            const int offset = juce::jlimit (0, juce::jmax (0, n - 1), (int) ((sortie.positionPas - debut) / duree * n));
            const int pas = moteur.pasQuiJoue();
            const auto& g = moteur.toutesGrilles()[(size_t) moteur.grilleQuiJoue()];
            const bool tenu = pas >= 0 && pas < g.nb && g.pas[(size_t) pas].tenu;
            if (! tenu)
            {
                couperAccord (midi, offset);
                if (pas >= 0 && pas < g.nb)
                {
                    int notes[5] {};
                    const int nb = cosmo::harmonie::notes (g.pas[(size_t) pas], moteur.toniqueCourante(), moteur.modeCourant(),
                                                           moteur.transpositionCourante(), 48, notes);
                    for (int i = 0; i < nb; ++i)
                    {
                        notesJouees[(size_t) nbNotesJouees++] = juce::jlimit (0, 127, notes[i]);
                        midi.addEvent (juce::MidiMessage::noteOn (canalAccords, notesJouees[(size_t) (nbNotesJouees - 1)], (juce::uint8) 90), offset);
                    }
                }
            }
        }
        sortieEtait = sortir;
    }
    grilleVue = moteur.grilleQuiJoue();
    grilleArmeeVue = moteur.grilleEnAttente();
    pasVue = moteur.pasQuiJoue();

    energieLissee.setTarget (moteur.energieEffective());
    for (int i = 0; i < n; ++i)
        energieLissee.next();
    mixLisse.setTargetValue (pMixMusiciens->load() > 0.5f ? decalageMusiciens.load() : 0.0f);
    mixLisse.skip (n);
    const float mix = mixLisse.getCurrentValue();

    // 4. Boson : seul le meneur publie.
    const bool estMeneur = lien.devenirMeneur (instance, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    if (estMeneur)
    {
        droz::boson::Etat e;
        moteur.remplir (e);
        e.energie = juce::jlimit (0.0f, 1.0f, energieLissee.current() + arcValeurCourante + mix);
        for (int b = 0; b < droz::boson::nbBus; ++b)
            if (! moteur.verrou (b))
                e.energieBus[(size_t) b] = juce::jlimit (0.0f, 1.0f, e.energieBus[(size_t) b] + arcValeurCourante + mix);
        // Pad Batterie (0.8) : hats et percs (bus 3 et 4), kick et snare (bus 1), +-30 % autour de l'energie
        {
            const float hats = (conduite[6] - 0.5f) * 0.6f, ks = (conduite[7] - 0.5f) * 0.6f;
            const std::pair<int, float> decal[] = { { 0, ks }, { 2, hats }, { 3, hats } };
            for (const auto& [b, d] : decal)
                if (! moteur.verrou (b))
                    e.energieBus[(size_t) b] = juce::jlimit (0.0f, 1.0f, e.energieBus[(size_t) b] + d);
        }
        // 24/12 (homogeneisation) : la quantification, pour les plugins reglés sur « Suit Cosmogony » (droz::gestes::Quand :
        // 0 = suit, donc Immediat..Cycle = parametre 0..4 + 1)
        e.quantif = (uint8_t) (juce::jlimit (0, 4, juce::roundToInt (pQuantif->load())) + 1);
        lien.publier (e);
        {
            droz::boson::Conduite c;
            c.registre = conduite[0];
            c.brillance = conduite[1];
            c.groupe = conduite[2];
            c.dialogue = conduite[3];
            c.dissonance = conduite[4];
            c.mouvement = conduite[5];
            c.hats = conduite[6];
            c.kickSnare = conduite[7];
            lienConduite.publier (c);
        }
        droz::boson::Jeu j;
        j.preparer = (float) (int) prepa.etat();
        j.densite = effectif[1];
        j.complexite = effectif[2];
        j.symetrie = effectif[3];
        j.swing = effectif[4];
        j.humain = effectif[5];
        for (int b = 0; b < droz::boson::nbBus; ++b)
        {
            j.densiteBus[(size_t) b] = densiteBus[(size_t) b].load();
            j.complexiteBus[(size_t) b] = complexiteBus[(size_t) b].load();
            j.symetrieBus[(size_t) b] = symetrieBus[(size_t) b].load();
            if (moteur.verrou (b))
                j.verrousBus = (uint8_t) (j.verrousBus | (1u << b));
        }
        j.effets = effets;
        const int be = busEntre.load();
        j.busEntre = be >= 0 && be < droz::boson::nbBus ? (uint8_t) be : droz::boson::aucunRang;
        j.gamme = (uint8_t) juce::jlimit (0, droz::boson::nbGammes - 1, moteur.modeCourant());
        j.groove = (uint8_t) juce::jlimit (0, droz::boson::nbGrooves - 1, juce::roundToInt (pj[5]->load()));
        const int sds = juce::roundToInt (pj[6]->load()), sco = juce::roundToInt (pj[7]->load());
        j.styleDS = sds > 0 ? (uint8_t) (sds - 1) : droz::boson::aucunRang;
        j.styleCompost = sco > 0 ? (uint8_t) (sco - 1) : droz::boson::aucunRang;
        // Style du live : le DS le prend s'il n'a pas de style impose ; Compost prend le style le plus proche
        const int sg = juce::jlimit (0, cosmo::nbStylesDS, juce::roundToInt (pStyleGeneral->load()));
        j.styleGeneral1 = (uint8_t) sg;
        if (sg > 0 && sco == 0)
            j.styleCompost = (uint8_t) cosmo::compostDuStyleDS[sg - 1];
        j.arcMesures = (float) arcMesuresCourant;
        j.arcPhase = arcPhaseCourante;
        j.arcValeur = arcValeurCourante;
        j.looperRec = recLooper.load() ? 1.0f : 0.0f;
        if (pTempoPilote->load() > 0.5f)
        {
            j.tempoCible = pTempo->load();
            j.rampeMesures = rampeEnMesures (juce::roundToInt (pTempoRampe->load()));
        }
        lienJeu.publier (j);
        publierParties();
        if (sortie.impact)
        {
            droz::boson::Evenement ev;
            ev.type = droz::boson::TypeEvenement::impact;
            ev.source = droz::boson::Source::cosmogony;
            ev.valeur = (uint8_t) juce::jlimit (1, 5, juce::roundToInt (p[6]->load()));
            ev.positionNoires = sortie.positionImpact;
            lien.envoyer (ev);
        }
    }

    // 5. Pour l'interface
    // 6. Voyants du Launchpad : seulement ce qui change (et tout au premier bloc).
    if (lp)
    {
        if (! launchpadPret)
        {
            midi.addEvent (cosmo::launchpad::sysexProgrammer, (int) sizeof (cosmo::launchpad::sysexProgrammer), 0);
            for (auto& v : voyantsEnvoyes)
                v = { 255, 0 }; // force l'envoi de tout
            launchpadPret = true;
        }
        cosmo::launchpad::Etat el;
        el.pleins = snapshotsPleins.load();
        el.courant = moteur.snapshotActuel();
        el.arme = moteur.snapshotEnAttente();
        for (int b = 0; b < 8; ++b)
            el.verrous[(size_t) b] = moteur.verrou (b);
        el.phaseDrop = (int) moteur.phaseDrop();
        el.phaseGeste = phaseGeste.load();
        el.garderTenu = garderTenu;
        const auto v = cosmo::launchpad::voyants (el);
        int envoyes = 0;
        for (int note = 11; note <= 88 && envoyes < 64; ++note)
        {
            if (note % 10 == 0 || note % 10 == 9 || v[(size_t) note] == voyantsEnvoyes[(size_t) note])
                continue;
            const auto& x = v[(size_t) note];
            // Un voyant qui clignote ou pulse : d'abord sa couleur fixe sur le canal 1, puis l'effet.
            const uint8_t fixe[3] = { 0x90, (uint8_t) note, x.canal == 1 ? x.couleur : (uint8_t) 0 };
            midi.addEvent (fixe, 3, juce::jmax (0, n - 1));
            if (x.canal > 1)
            {
                const uint8_t effet[3] = { (uint8_t) (0x90 + x.canal - 1), (uint8_t) note, x.couleur };
                midi.addEvent (effet, 3, juce::jmax (0, n - 1));
            }
            voyantsEnvoyes[(size_t) note] = x;
            ++envoyes;
        }
    }
    else
        launchpadPret = false;

    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        busVerrou[(size_t) b] = moteur.verrou (b);
        busValeur[(size_t) b] = moteur.energieBus (b);
    }
    actif = true;
    meneur = estMeneur;
    phaseDrop = (int) moteur.phaseDrop();
    dropArmeVue = moteur.dropEnAttente();
    debutMonteeVue = moteur.debutMonteeNoires();
    snapshotArme = moteur.snapshotEnAttente();
    snapshotCourant = moteur.snapshotActuel();
    toniqueEntendue = moteur.toniqueCourante();
    modeEntendu = moteur.modeCourant();
    transpoEntendue = moteur.transpositionCourante();
    tonaliteEnAttente = moteur.tonaliteEnAttente();
    energieEntendue = juce::jlimit (0.0f, 1.0f, energieLissee.current() + arcValeurCourante + mix);
    densiteEntendue = effectif[1];
    complexiteEntendue = effectif[2];
    symetrieEntendue = effectif[3];
    swingEntendu = effectif[4];
    humainEntendu = effectif[5];
    positionVue = fin;
    lectureVue = lecture;
    noiresParMesureVue = noiresParMesure;
    if (sortie.pasChange)
        debutPasVue = sortie.positionPas;
    mesureImpactVue = moteur.mesureImpactNoires();
    int phaseEnergie = 0;
    float progEnergie = 0.0f;
    for (int i = 0; i < cosmo::looper::nbPrises; ++i)
    {
        const auto& pr = looper.toutes()[(size_t) i];
        auto& v = prisesVues[(size_t) i];
        v.utilisee = pr.utilisee;
        v.muette = pr.muette;
        v.cible = (int) pr.cible;
        const auto rs = looper.resume (i);
        v.phase = (int) rs.phase;
        v.mesures = rs.mesures;
        v.progression = looper.progression (i, fin, noiresParMesure);
        v.instance = pr.instance;
        v.numero = pr.numero;
        v.source = pr.source;
        v.heureMs = pr.heureMs;
        v.mesure = pr.mesure;
        if (pr.utilisee && pr.cible == cosmo::looper::Cible::energie && phaseEnergie == 0)
        {
            phaseEnergie = (int) rs.phase;
            progEnergie = v.progression.load();
        }
    }
    phaseGeste = phaseEnergie;
    progressionGeste = progEnergie;
}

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
    state.setProperty ("generaux_ouverts", generauxOuverts.load(), nullptr);
    state.setProperty ("disposition", disposition(), nullptr);
    state.setProperty ("grille_seule", grilleSeule.load(), nullptr);
    state.setProperty ("lignes_repliees", (int) lignesRepliees.load(), nullptr);
    state.setProperty ("lignes_vue", 7, nullptr); // 0.7.2 : 7 lignes (Batterie en 4e)
    state.setProperty ("noms_effets", nomsEffets.joinIntoString ("|"), nullptr);
    state.setProperty ("pads_main", juce::String (paireA.load()) + " " + juce::String (paireB.load()), nullptr);
    state.appendChild (preparationsGardees.createCopy(), nullptr);
    state.setProperty ("launchpad", launchpad.load(), nullptr);
    state.setProperty ("places_tablette", tablette.places(), nullptr);

    std::array<cosmo::Snapshot, cosmo::nbSnapshots> snaps;
    auto lp = std::make_unique<cosmo::looper::Looper>();
    {
        const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
        snaps = snapshotsArrives.load() ? snapshotsEntrants : copieSnapshots;
        *lp = looperArrive.load() ? looperEntrant : copieLooper;
    }
    {
        juce::String d, c, sy;
        for (int b = 0; b < droz::boson::nbBus; ++b)
        {
            d << juce::String (densiteBus[(size_t) b].load(), 4) << " ";
            c << juce::String (complexiteBus[(size_t) b].load(), 4) << " ";
            sy << juce::String (symetrieBus[(size_t) b].load(), 4) << " ";
        }
        state.setProperty ("densite_bus", d.trimEnd(), nullptr);
        state.setProperty ("complexite_bus", c.trimEnd(), nullptr);
        state.setProperty ("symetrie_bus", sy.trimEnd(), nullptr);
        state.setProperty ("canal_looper", canalLooper.load(), nullptr);
        state.setProperty ("canal_commandes", canalCommandes.load(), nullptr);
    }
    {
        juce::String bus, verrous;
        for (int b = 0; b < droz::boson::nbBus; ++b)
        {
            bus << juce::String (busValeur[(size_t) b].load(), 4) << (b < droz::boson::nbBus - 1 ? " " : "");
            verrous << (busVerrou[(size_t) b].load() ? "1" : "0");
        }
        state.setProperty ("bus", bus, nullptr);
        state.setProperty ("bus_verrous", verrous, nullptr);
    }
    state.removeChild (state.getChildWithName ("GESTE"), nullptr);
    state.removeChild (state.getChildWithName ("LOOPER"), nullptr);
    {
        juce::ValueTree vl ("LOOPER");
        for (int i = 0; i < cosmo::looper::nbPrises; ++i)
        {
            const auto& pr = lp->toutes()[(size_t) i];
            // seules les prises qui bouclent se gardent (un enregistrement en cours est perdu)
            const auto rs = lp->resume (i);
            if (! pr.utilisee || rs.phase != droz::pulsar::Phase::boucle)
                continue;
            juce::ValueTree v ("PRISE");
            v.setProperty ("i", i, nullptr);
            v.setProperty ("cible", (int) pr.cible, nullptr);
            v.setProperty ("muette", pr.muette, nullptr);
            v.setProperty ("mesures", rs.mesures, nullptr);
            v.setProperty ("origine", rs.origine, nullptr);
            v.setProperty ("heure", (juce::int64) pr.heureMs, nullptr);
            v.setProperty ("mesure", pr.mesure, nullptr);
            if (pr.cible == cosmo::looper::Cible::externe)
            {
                v.setProperty ("instance", juce::String::toHexString ((juce::int64) pr.instance), nullptr);
                v.setProperty ("numero", pr.numero, nullptr);
                v.setProperty ("source", (int) pr.source, nullptr);
                v.setProperty ("nom", nomPriseGarde (pr, i), nullptr);
            }
            juce::String pts;
            if (const auto* bm = lp->boucleDe (i))
                for (int k = 0; k < bm->nb; ++k)
                {
                    const auto& nm = bm->notes[(size_t) k];
                    pts << juce::String (nm.t, 5) << "," << (int) nm.statut << "," << (int) nm.note << "," << (int) nm.force << ";";
                }
            else
                for (int k = 0; k < pr.automation.nbPoints(); ++k)
                    pts << juce::String (pr.automation.points()[(size_t) k], 4) << " ";
            v.setProperty ("donnees", pts.trimEnd(), nullptr);
            vl.appendChild (v, nullptr);
        }
        state.appendChild (vl, nullptr);
    }
    state.removeChild (state.getChildWithName ("SNAPSHOTS"), nullptr);
    state.appendChild (ecrireSnapshots (snaps), nullptr);

    {
        const auto vp = vuePartie();
        state.setProperty ("partie_type", vp.courante.type, nullptr);
        state.setProperty ("partie_nom", juce::String::fromUTF8 (vp.courante.nom, (int) strnlen (vp.courante.nom, sizeof (vp.courante.nom))), nullptr);
    }
    state.removeChild (state.getChildWithName ("GRILLES"), nullptr);
    {
        juce::ValueTree vg ("GRILLES");
        vg.setProperty ("active", grilleVue.load(), nullptr);
        vg.setProperty ("saisie_duree", dureeSaisie.load(), nullptr);
        vg.setProperty ("unite", cosmo::ticksMesure, nullptr); // durees en ticks (avant : double-croches)
        vg.setProperty ("sortie", sortieAccords.load(), nullptr);
        ecrireGrilles (vg, grilles());
        state.appendChild (vg, nullptr);
    }
    state.removeChild (state.getChildWithName ("GALAXIES"), nullptr);
    state.appendChild (ecrireGalaxies(), nullptr);
    state.removeChild (state.getChildWithName ("JOURNAL"), nullptr);
    {
        juce::ValueTree j ("JOURNAL");
        for (const auto& e : journal())
        {
            juce::ValueTree v ("E");
            v.setProperty ("pos", e.position, nullptr);
            v.setProperty ("mes", e.mesure, nullptr);
            v.setProperty ("quoi", (int) e.quoi, nullptr);
            v.setProperty ("val", (int) e.valeur, nullptr);
            v.setProperty ("tr", (int) e.transposition, nullptr);
            if (e.nom[0] != 0)
                v.setProperty ("nom", juce::String::fromUTF8 (e.nom, (int) strnlen (e.nom, sizeof (e.nom))), nullptr);
            j.appendChild (v, nullptr);
        }
        state.appendChild (j, nullptr);
    }

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

juce::ValueTree PluginProcessor::etatComplet()
{
    juce::MemoryBlock m;
    getStateInformation (m);
    if (const auto xml = getXmlFromBinary (m.getData(), (int) m.getSize()))
        return juce::ValueTree::fromXml (*xml);
    return {};
}

juce::ValueTree PluginProcessor::partieAnnulable (juce::ValueTree t)
{
    if (! t.isValid())
        return t;
    for (const char* id : { "largeur", "hauteur", "generaux_ouverts", "partie_type", "partie_nom", "grille_seule", "lignes_repliees", "lignes_vue", "pads_main", "disposition", "places_tablette" })
        t.removeProperty (id, nullptr);
    for (const char* enfant : { "JOURNAL", "GALAXIES", "PREPARATIONS" })
        t.removeChild (t.getChildWithName (enfant), nullptr);
    auto g = t.getChildWithName ("GRILLES");
    if (g.isValid())
        g.removeProperty ("active", nullptr);
    return t;
}

void PluginProcessor::suivreHistorique()
{
    const auto t = partieAnnulable (etatComplet());
    if (! t.isValid())
        return;
    const auto s = t.toXmlString();
    const auto maintenant = juce::Time::getMillisecondCounter();
    if (etatStable.isEmpty())
    {
        etatStable = etatCandidat = s;
        return;
    }
    if (s == etatStable)
    {
        etatCandidat = s;
        return;
    }
    if (s != etatCandidat)
    {
        etatCandidat = s;
        candidatDepuis = maintenant;
        return;
    }
    if (maintenant - candidatDepuis < 400)
        return;
    pileAnnuler.push_back (etatStable);
    descAnnuler.push_back (juce::Time::getCurrentTime().toString (false, true, false, true) + "  " + decrire (etatStable, s));
    if (pileAnnuler.size() > 64)
    {
        pileAnnuler.erase (pileAnnuler.begin());
        descAnnuler.erase (descAnnuler.begin());
    }
    pileRefaire.clear();
    descRefaire.clear();
    etatStable = s;
}

void PluginProcessor::restaurer (const juce::String& annulable)
{
    auto cible = juce::ValueTree::fromXml (annulable);
    auto courant = etatComplet();
    if (! cible.isValid() || ! courant.isValid())
        return;
    // ce qu'annuler ne touche pas : repris de l'etat courant
    for (const char* id : { "largeur", "hauteur", "generaux_ouverts", "partie_type", "partie_nom", "grille_seule", "lignes_repliees", "lignes_vue", "pads_main", "disposition", "places_tablette" })
        if (courant.hasProperty (id))
            cible.setProperty (id, courant.getProperty (id), nullptr);
    for (const char* enfant : { "JOURNAL", "GALAXIES", "PREPARATIONS" })
    {
        cible.removeChild (cible.getChildWithName (enfant), nullptr);
        const auto c = courant.getChildWithName (enfant);
        if (c.isValid())
            cible.appendChild (c.createCopy(), nullptr);
    }
    auto g = cible.getChildWithName ("GRILLES");
    const auto gc = courant.getChildWithName ("GRILLES");
    if (g.isValid() && gc.hasProperty ("active"))
        g.setProperty ("active", gc.getProperty ("active"), nullptr);
    if (const auto xml = cible.createXml())
    {
        juce::MemoryBlock m;
        copyXmlToBinary (*xml, m);
        setStateInformation (m.getData(), (int) m.getSize());
    }
    etatStable = etatCandidat = annulable;
}

juce::StringArray PluginProcessor::historique() const
{
    juce::StringArray l;
    for (auto it = descAnnuler.rbegin(); it != descAnnuler.rend(); ++it)
        l.add (*it);
    return l;
}

juce::String PluginProcessor::decrire (const juce::String& avant, const juce::String& apres) const
{
    // le premier reglage (parametre) qui a change, avec son nom et ses deux valeurs ; sinon la partie de l'etat qui a bouge
    const auto a = juce::ValueTree::fromXml (avant), b = juce::ValueTree::fromXml (apres);
    if (! a.isValid() || ! b.isValid())
        return juce::String::fromUTF8 ("changement");
    for (int i = 0; i < b.getNumChildren(); ++i)
    {
        const auto pb = b.getChild (i);
        if (! pb.hasProperty ("id") || ! pb.hasProperty ("value"))
            continue;
        const auto pa = a.getChildWithProperty ("id", pb["id"]);
        if (pa.isValid() && pa["value"] != pb["value"])
            if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (pb["id"].toString())))
                return prm->getName (40) + " : " + prm->getText (prm->convertTo0to1 ((float) pa["value"]), 20) + juce::String::fromUTF8 (" → ")
                       + prm->getText (prm->convertTo0to1 ((float) pb["value"]), 20);
    }
    for (int i = 0; i < b.getNumChildren(); ++i)
    {
        const auto cb = b.getChild (i);
        const auto ca = a.getChildWithName (cb.getType());
        if (! ca.isValid() || ! ca.isEquivalentTo (cb))
        {
            const auto t = cb.getType().toString();
            if (t == "GRILLES") return juce::String::fromUTF8 ("grilles");
            if (t == "SNAPSHOTS") return juce::String::fromUTF8 ("scènes");
            if (t == "LOOPER") return juce::String::fromUTF8 ("prises du looper");
            return t.toLowerCase();
        }
    }
    return juce::String::fromUTF8 ("réglages");
}

bool PluginProcessor::annuler()
{
    if (pileAnnuler.empty())
        return false;
    // un changement pas encore stabilise compte comme le dernier pas
    if (etatCandidat.isNotEmpty() && etatCandidat != etatStable)
    {
        pileRefaire.push_back (etatCandidat);
        descRefaire.push_back (decrire (etatStable, etatCandidat));
        restaurer (etatStable);
        return true;
    }
    pileRefaire.push_back (etatStable);
    descRefaire.push_back (descAnnuler.empty() ? juce::String() : descAnnuler.back());
    const auto e = pileAnnuler.back();
    pileAnnuler.pop_back();
    if (! descAnnuler.empty())
        descAnnuler.pop_back();
    restaurer (e);
    return true;
}

bool PluginProcessor::refaire()
{
    if (pileRefaire.empty())
        return false;
    pileAnnuler.push_back (etatStable);
    descAnnuler.push_back (descRefaire.empty() ? juce::String() : descRefaire.back());
    const auto e = pileRefaire.back();
    pileRefaire.pop_back();
    if (! descRefaire.empty())
        descRefaire.pop_back();
    restaurer (e);
    return true;
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // Ici : convertir les anciens formats si state["version_etat"] < stateVersion.
    launchpad = false; // Launchpad mis de cote (Zomban, 12/12) : plus de bouton, l ancien etat est ignore
    editorWidth = juce::jlimit (320, 2000, static_cast<int> (state.getProperty ("largeur", baseWidth)));
    editorHeight = juce::jlimit (200, 1400, static_cast<int> (state.getProperty ("hauteur", baseHeight)));
    generauxOuverts = (bool) state.getProperty ("generaux_ouverts", true);
    poserDisposition (state.getProperty ("disposition", "").toString());
    grilleSeule = (bool) state.getProperty ("grille_seule", false);
    {
        auto l = (uint32_t) (int) state.getProperty ("lignes_repliees", 0);
        if ((int) state.getProperty ("lignes_vue", 6) < 7) // etat 0.7 : 6 lignes, Batterie inseree en 4e
            l = (l & 0x7u) | ((l & ~0x7u) << 1);
        lignesRepliees = l;
    }
    if (state.hasProperty ("places_tablette")) // absente d'une annulation : les places ne bougent pas
        tablette.poserPlaces (state.getProperty ("places_tablette").toString());
    nomsEffets = juce::StringArray::fromTokens (state.getProperty ("noms_effets", "").toString(), "|", "");
    {
        const auto pm = juce::StringArray::fromTokens (state.getProperty ("pads_main", "0 1").toString(), " ", "");
        paireA = juce::jlimit (0, 6, pm[0].getIntValue());
        paireB = juce::jlimit (0, 6, pm.size() > 1 ? pm[1].getIntValue() : 1);
        const auto pg = state.getChildWithName ("PREPARATIONS");
        preparationsGardees = pg.isValid() ? pg.createCopy() : juce::ValueTree ("PREPARATIONS");
        if (pg.isValid())
            state.removeChild (pg, nullptr);
    }

    const auto liste = state.getChildWithName ("SNAPSHOTS");
    const auto snaps = lireSnapshots (liste);
    cosmo::Partie partie;
    partie.type = (uint8_t) juce::jlimit (0, 7, (int) state.getProperty ("partie_type", 0));
    partie.nommer (state.getProperty ("partie_nom").toString().toRawUTF8());
    std::array<cosmo::Entree, cosmo::tailleJournal> entrees {};
    int nbEntrees = 0;
    const auto vj = state.getChildWithName ("JOURNAL");
    for (const auto& v : vj)
    {
        if (nbEntrees >= cosmo::tailleJournal)
            break;
        const int quoi = (int) v.getProperty ("quoi", -1);
        if (quoi < 0 || quoi > (int) cosmo::Entree::Quoi::grille)
            continue;
        auto& e = entrees[(size_t) nbEntrees++];
        e.position = (double) v.getProperty ("pos", 0.0);
        e.mesure = (double) v.getProperty ("mes", 1.0);
        e.quoi = (cosmo::Entree::Quoi) quoi;
        e.valeur = (int16_t) juce::jlimit (-1000, 1000, (int) v.getProperty ("val", 0));
        e.transposition = (int8_t) juce::jlimit (-12, 12, (int) v.getProperty ("tr", 0));
        v.getProperty ("nom").toString().copyToUTF8 (e.nom, sizeof (e.nom) - 1);
    }
    state.removeChild (vj, nullptr);
    auto gs = neuves();
    const auto vgr = state.getChildWithName ("GRILLES");
    grilleChargee = juce::jlimit (0, cosmo::nbGrilles - 1, (int) vgr.getProperty ("active", 0));
    // Avant l'unite en ticks, les durees etaient en double-croches (16 par mesure) : x3.
    const int facteur = (int) vgr.getProperty ("unite", 16) == cosmo::ticksMesure ? 1 : cosmo::ticksMesure / 16;
    dureeSaisie = juce::jlimit (1, 4 * cosmo::ticksMesure, (int) vgr.getProperty ("saisie_duree", 16) * (facteur == 1 ? 1 : facteur));
    sortieAccords = (bool) vgr.getProperty ("sortie", false);
    lireGrilles (vgr, facteur, gs);
    state.removeChild (vgr, nullptr);
    auto lp = std::make_unique<cosmo::looper::Looper>();
    {
        // Ancien etat (avant le looper) : le geste sur l'energie devient la premiere prise.
        const auto vg = state.getChildWithName ("GESTE");
        if (vg.isValid())
        {
            const auto pts = juce::StringArray::fromTokens (vg.getProperty ("points").toString(), " ", "");
            const int mesures = juce::jlimit (0, droz::pulsar::maxMesures, (int) vg.getProperty ("mesures", 0));
            if (mesures > 0 && pts.size() >= mesures * droz::pulsar::pointsParMesure)
            {
                std::vector<float> v ((size_t) (mesures * droz::pulsar::pointsParMesure));
                for (size_t k = 0; k < v.size(); ++k)
                    v[k] = juce::jlimit (0.0f, 1.0f, pts[(int) k].getFloatValue());
                lp->chargerAutomation (0, cosmo::looper::Cible::energie, false, v.data(), mesures, (double) vg.getProperty ("origine", 0.0));
            }
        }
        state.removeChild (vg, nullptr);
        const auto vl = state.getChildWithName ("LOOPER");
        for (const auto& v : vl)
        {
            const int i = (int) v.getProperty ("i", -1);
            const int cible = (int) v.getProperty ("cible", -1);
            const int mesures = juce::jlimit (1, droz::pulsar::maxMesures, (int) v.getProperty ("mesures", 2));
            const double origine = (double) v.getProperty ("origine", 0.0);
            const bool muette = (bool) v.getProperty ("muette", false);
            if (i < 0 || i >= cosmo::looper::nbPrises || cible < 0 || cible >= cosmo::looper::nbCibles)
                continue;
            const auto donnees = v.getProperty ("donnees").toString();
            if (cible == (int) cosmo::looper::Cible::midi)
            {
                std::vector<cosmo::looper::NoteMidi> notes;
                for (const auto& t : juce::StringArray::fromTokens (donnees, ";", ""))
                {
                    const auto c = juce::StringArray::fromTokens (t, ",", "");
                    if (c.size() < 4 || (int) notes.size() >= cosmo::looper::maxNotes)
                        continue;
                    const double tt = c[0].getDoubleValue();
                    if (! std::isfinite (tt) || tt < 0.0)
                        continue;
                    notes.push_back ({ tt, (uint8_t) (c[1].getIntValue() == 0x90 ? 0x90 : 0x80), (uint8_t) juce::jlimit (0, 127, c[2].getIntValue()),
                                       (uint8_t) juce::jlimit (0, 127, c[3].getIntValue()), 0 });
                }
                lp->chargerMidi (i, muette, notes.data(), (int) notes.size(), mesures, origine);
            }
            else
            {
                const auto pts = juce::StringArray::fromTokens (donnees, " ", "");
                if (pts.size() < mesures * droz::pulsar::pointsParMesure)
                    continue;
                std::vector<float> f ((size_t) (mesures * droz::pulsar::pointsParMesure));
                for (size_t k = 0; k < f.size(); ++k)
                    f[k] = juce::jlimit (0.0f, 1.0f, pts[(int) k].getFloatValue());
                lp->chargerAutomation (i, (cosmo::looper::Cible) cible, muette, f.data(), mesures, origine);
            }
            lp->poserInfos (i, (uint64_t) v.getProperty ("instance").toString().getHexValue64(), (int) v.getProperty ("numero", 0),
                            (uint8_t) juce::jlimit (0, 255, (int) v.getProperty ("source", 0)), (int64_t) (juce::int64) v.getProperty ("heure", 0),
                            (int) v.getProperty ("mesure", 0));
            if (cible == (int) cosmo::looper::Cible::externe)
                nomsGardes[(size_t) i] = v.getProperty ("nom").toString();
        }
        state.removeChild (vl, nullptr);
    }
    {
        const auto lireBus = [&] (const char* id, std::array<std::atomic<float>, droz::boson::nbBus>& dest)
        {
            const auto t = juce::StringArray::fromTokens (state.getProperty (id).toString(), " ", "");
            for (int b = 0; b < droz::boson::nbBus; ++b)
                dest[(size_t) b] = b < t.size() ? juce::jlimit (0.0f, 1.0f, t[b].getFloatValue()) : 0.5f;
        };
        lireBus ("densite_bus", densiteBus);
        lireBus ("complexite_bus", complexiteBus);
        lireBus ("symetrie_bus", symetrieBus);
        canalLooper = juce::jlimit (1, 16, (int) state.getProperty ("canal_looper", 2));
        canalCommandes = juce::jlimit (1, 16, (int) state.getProperty ("canal_commandes", 16));
    }

    // Energie et verrous par bus : renvoyes au fil audio par la file de commandes.
    {
        const auto bus = juce::StringArray::fromTokens (state.getProperty ("bus").toString(), " ", "");
        const auto verrous = state.getProperty ("bus_verrous").toString();
        for (int b = 0; b < droz::boson::nbBus; ++b)
        {
            const float v = b < bus.size() ? juce::jlimit (0.0f, 1.0f, bus[b].getFloatValue()) : 0.5f;
            const bool on = verrous[b] == '1';
            busValeur[(size_t) b] = v;
            busVerrou[(size_t) b] = on;
            envoyer ({ Ordre::verrouBus, (int8_t) b, (int8_t) (on ? 1 : 0), 0, v });
        }
    }
    {
        const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
        looperEntrant = *lp;
        copieLooper = *lp;
        looperArrive = true;
        snapshotsEntrants = snaps;
        copieSnapshots = snaps;
        snapshotsArrives = true;
        partieEntrante = partie;
        copiePartie = partie;
        partieArrivee = true;
        journalEntrant = entrees;
        nbJournalEntrant = nbEntrees;
        journalArrive = true;
        grillesEntrantes = gs;
        copieGrilles = gs;
        grillesArrivees = true;
    }
    envoyer ({ Ordre::choisirGrille, (int8_t) grilleChargee });
    state.removeChild (liste, nullptr);
    {
        // Galaxies : sans elles (ancien etat), une seule Galaxy faite de l'etat courant
        const auto vgal = state.getChildWithName ("GALAXIES");
        if (vgal.isValid())
        {
            auto copie = vgal.createCopy();
            state.removeChild (vgal, nullptr);
            lireGalaxies (copie, false); // l'etat courant (snapshots, grilles, tonalite) est deja celui de la Galaxy active
        }
        else
        {
            const juce::ScopedLock l (verrouGalaxies);
            galaxies = { Galaxie { "Galaxy 1", snaps, gs } };
            galaxieActive = 0;
        }
        ++versionGalaxies;
    }
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}

//==== Galaxies et dossier de live ==============================================================================

void PluginProcessor::poserSnapshots (const std::array<cosmo::Snapshot, cosmo::nbSnapshots>& sn)
{
    const juce::SpinLock::ScopedLockType verrou (verrouSnapshots);
    snapshotsEntrants = sn;
    copieSnapshots = sn;
    snapshotsArrives = true;
}

void PluginProcessor::renommerIdee (int i, const juce::String& nom)
{
    if (i < 0 || i >= cosmo::nbSnapshots)
        return;
    auto sn = snapshots();
    sn[(size_t) i].partie.nommer (nom.toRawUTF8());
    poserSnapshots (sn);
}

void PluginProcessor::reglerParametre (const char* id, int valeur)
{
    if (auto* prm = apvts.getParameter (id))
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            r->setValueNotifyingHost (r->convertTo0to1 ((float) valeur));
}

static int lireParam (juce::AudioProcessorValueTreeState& a, const char* id)
{
    return juce::roundToInt (a.getRawParameterValue (id)->load());
}

void PluginProcessor::figerGalaxie()
{
    const int i = galaxieActive.load();
    if (i < 0 || i >= (int) galaxies.size())
        return;
    auto& g = galaxies[(size_t) i];
    g.snaps = snapshots();
    g.grilles = grilles();
    g.tonique = lireParam (apvts, "tonique");
    g.mode = lireParam (apvts, "mode");
    g.transposition = lireParam (apvts, "transposition");
}

juce::StringArray PluginProcessor::nomsGalaxies()
{
    const juce::ScopedLock l (verrouGalaxies);
    juce::StringArray n;
    for (const auto& g : galaxies)
        n.add (g.nom);
    return n;
}

void PluginProcessor::changerGalaxie (int i)
{
    Galaxie cible;
    {
        const juce::ScopedLock l (verrouGalaxies);
        if (i < 0 || i >= (int) galaxies.size() || i == galaxieActive.load())
            return;
        figerGalaxie();
        galaxieActive = i;
        cible = galaxies[(size_t) i];
    }
    poserSnapshots (cible.snaps);
    poserGrilles (cible.grilles);
    reglerParametre ("tonique", cible.tonique);
    reglerParametre ("mode", cible.mode);
    reglerParametre ("transposition", cible.transposition);
    ++versionGalaxies;
}

int PluginProcessor::nouvelleGalaxie (const juce::String& nom, bool copier)
{
    int i;
    {
        const juce::ScopedLock l (verrouGalaxies);
        if ((int) galaxies.size() >= maxGalaxies)
            return -1;
        figerGalaxie();
        Galaxie g = copier ? galaxies[(size_t) galaxieActive.load()] : Galaxie {};
        if (! copier)
        {
            g.tonique = lireParam (apvts, "tonique");
            g.mode = lireParam (apvts, "mode");
        }
        g.nom = nom.isNotEmpty() ? nom : "Galaxy " + juce::String ((int) galaxies.size() + 1);
        galaxies.push_back (g);
        i = (int) galaxies.size() - 1;
    }
    changerGalaxie (i);
    ++versionGalaxies;
    return i;
}

void PluginProcessor::renommerGalaxie (int i, const juce::String& nom)
{
    const juce::ScopedLock l (verrouGalaxies);
    if (i >= 0 && i < (int) galaxies.size() && nom.trim().isNotEmpty())
        galaxies[(size_t) i].nom = nom.trim().substring (0, 40);
    ++versionGalaxies;
}

bool PluginProcessor::supprimerGalaxie (int i)
{
    int aller = -1;
    {
        const juce::ScopedLock l (verrouGalaxies);
        if (galaxies.size() <= 1 || i < 0 || i >= (int) galaxies.size())
            return false;
        if (i == galaxieActive.load())
        {
            // on quitte d'abord la Galaxy supprimee : la voisine prend la place
            aller = i > 0 ? i - 1 : 1;
        }
    }
    if (aller >= 0)
        changerGalaxie (aller);
    {
        const juce::ScopedLock l (verrouGalaxies);
        galaxies.erase (galaxies.begin() + i);
        if (galaxieActive.load() > i)
            galaxieActive = galaxieActive.load() - 1;
    }
    ++versionGalaxies;
    return true;
}

juce::ValueTree PluginProcessor::ecrireGalaxies()
{
    const juce::ScopedLock l (verrouGalaxies);
    figerGalaxie();
    juce::ValueTree v ("GALAXIES");
    v.setProperty ("active", galaxieActive.load(), nullptr);
    for (const auto& g : galaxies)
    {
        juce::ValueTree x ("GALAXY");
        x.setProperty ("nom", g.nom, nullptr);
        x.setProperty ("tonique", g.tonique, nullptr);
        x.setProperty ("mode", g.mode, nullptr);
        x.setProperty ("transposition", g.transposition, nullptr);
        x.appendChild (ecrireSnapshots (g.snaps), nullptr);
        juce::ValueTree vg ("GRILLES");
        vg.setProperty ("unite", cosmo::ticksMesure, nullptr);
        ecrireGrilles (vg, g.grilles);
        x.appendChild (vg, nullptr);
        v.appendChild (x, nullptr);
    }
    return v;
}

void PluginProcessor::lireGalaxies (const juce::ValueTree& v, bool poser)
{
    std::vector<Galaxie> lues;
    for (const auto& x : v)
    {
        if (! x.hasType ("GALAXY") || (int) lues.size() >= maxGalaxies)
            continue;
        Galaxie g;
        g.nom = x.getProperty ("nom", "Galaxy " + juce::String ((int) lues.size() + 1)).toString().substring (0, 40);
        g.tonique = juce::jlimit (0, 11, (int) x.getProperty ("tonique", 9));
        g.mode = juce::jlimit (0, droz::boson::nbGammes - 1, (int) x.getProperty ("mode", 1));
        g.transposition = juce::jlimit (-12, 12, (int) x.getProperty ("transposition", 0));
        g.snaps = lireSnapshots (x.getChildWithName ("SNAPSHOTS"));
        const auto vg = x.getChildWithName ("GRILLES");
        const int facteur = (int) vg.getProperty ("unite", cosmo::ticksMesure) == cosmo::ticksMesure ? 1 : cosmo::ticksMesure / 16;
        lireGrilles (vg, facteur, g.grilles);
        lues.push_back (g);
    }
    if (lues.empty())
        return; // rien de lisible : on garde ce qu'on a
    const int active = juce::jlimit (0, (int) lues.size() - 1, (int) v.getProperty ("active", 0));
    Galaxie cible;
    {
        const juce::ScopedLock l (verrouGalaxies);
        galaxies = lues;
        galaxieActive = active;
        cible = galaxies[(size_t) active];
    }
    ++versionGalaxies;
    if (! poser)
        return;
    poserSnapshots (cible.snaps);
    poserGrilles (cible.grilles);
    reglerParametre ("tonique", cible.tonique);
    reglerParametre ("mode", cible.mode);
    reglerParametre ("transposition", cible.transposition);
    ++versionGalaxies;
}

namespace
{
juce::File versJuce (const std::filesystem::path& p)
{
    const auto u = p.u8string();
    return juce::File (juce::String::fromUTF8 (reinterpret_cast<const char*> (u.data()), (int) u.size()));
}
std::string versStd (const juce::String& s) { return s.toStdString(); }
} // namespace

juce::String PluginProcessor::liveCourant() { return juce::String::fromUTF8 (droz::univers::liveCourant().c_str()); }

juce::StringArray PluginProcessor::lives()
{
    juce::StringArray n;
    for (const auto& x : droz::univers::lives())
        n.add (juce::String::fromUTF8 (x.c_str()));
    return n;
}

juce::File PluginProcessor::dossierLiveCosmogony() { return versJuce (droz::univers::dossierPlugin ("cosmogony")); }

bool PluginProcessor::enregistrerLive (juce::String& erreur)
{
    const auto f = dossierLiveCosmogony().getChildFile ("galaxies.xml");
    const auto xml = ecrireGalaxies().createXml();
    if (xml == nullptr || ! xml->writeTo (f))
    {
        erreur = juce::String::fromUTF8 ("Écriture impossible : ") + f.getFullPathName();
        return false;
    }
    // le journal du live, lisible tel quel
    juce::String texte;
    for (const auto& e : journal())
        texte << texteEntree (e) << "\n";
    dossierLiveCosmogony().getChildFile ("journal.txt").replaceWithText (texte);
    return true;
}

bool PluginProcessor::ouvrirLive (const juce::String& nom, juce::String& erreur)
{
    if (! droz::univers::nomValide (versStd (nom)) || ! droz::univers::choisirLive (versStd (nom)))
    {
        erreur = juce::String::fromUTF8 ("Nom de live impossible : ") + nom;
        return false;
    }
    const auto f = dossierLiveCosmogony().getChildFile ("galaxies.xml");
    if (f.existsAsFile())
    {
        if (const auto xml = juce::XmlDocument::parse (f))
            lireGalaxies (juce::ValueTree::fromXml (*xml));
        else
            erreur = juce::String::fromUTF8 ("Fichier illisible, Galaxies gardées : ") + f.getFullPathName();
    }
    else
        enregistrerLive (erreur); // live neuf : il part des Galaxies en cours
    ++versionGalaxies;
    return erreur.isEmpty();
}

bool PluginProcessor::enregistrerLiveSous (const juce::String& nom, juce::String& erreur)
{
    if (! enregistrerLive (erreur))
        return false;
    if (! droz::univers::nomValide (versStd (nom)) || ! droz::univers::enregistrerSous (versStd (nom)))
    {
        erreur = juce::String::fromUTF8 ("Impossible d'enregistrer sous « ") + nom + juce::String::fromUTF8 (" » (nom pris ou invalide).");
        return false;
    }
    ++versionGalaxies;
    return enregistrerLive (erreur);
}

void PluginProcessor::publierParties() noexcept
{
    // Boson v2 : les parties preparees (snapshots de la Galaxy avec « avec partie ») et la partie en cours.
    // Fil audio : copie de taille fixe, publiee seulement quand elle change.
    namespace v2 = droz::boson::v2;
    v2::TableauParties t {};
    const auto ecrireNom = [] (char* dst, const char* src) {
        std::memset (dst, 0, sizeof (v2::Partie::nom));
        int k = 0;
        while (k < (int) sizeof (v2::Partie::nom) - 1 && src[k] != 0)
            ++k;
        if (src[k] != 0)
            while (k > 0 && (((unsigned char) src[k]) & 0xC0) == 0x80)
                --k;
        std::memcpy (dst, src, (size_t) k);
    };
    const auto& sn = moteur.tousSnapshots();
    const auto& pc = moteur.partieCourante();
    const auto g = (uint8_t) juce::jlimit (0, 255, galaxieActive.load());
    for (int k = 0; k < cosmo::nbSnapshots && t.nb < v2::maxParties; ++k)
    {
        if (! sn[(size_t) k].plein || ! sn[(size_t) k].avecPartie)
            continue;
        auto& p = t.liste[(size_t) t.nb];
        p.type = sn[(size_t) k].partie.type;
        p.galaxie = g;
        p.snapshot = (int8_t) k;
        ecrireNom (p.nom, sn[(size_t) k].partie.nom);
        if (t.courante < 0 && sn[(size_t) k].partie == pc)
            t.courante = (int16_t) t.nb;
        ++t.nb;
    }
    if (t.courante < 0 && (pc.type != 0 || pc.nom[0] != 0) && t.nb < v2::maxParties)
    {
        auto& p = t.liste[(size_t) t.nb];
        p.type = pc.type;
        p.galaxie = g;
        ecrireNom (p.nom, pc.nom);
        t.courante = (int16_t) t.nb++;
    }
    if (std::memcmp (&t, &partiesPubliees, sizeof (t)) != 0)
    {
        partiesPubliees = t;
        live2.publierParties (t);
    }
}

//==============================================================================
// 0.10 : les generateurs et leurs grands reglages (zone Facade), journal des actions

std::vector<PluginProcessor::GenerateurVu> PluginProcessor::generateurs() const
{
    const juce::ScopedLock l (verrouGenerateurs);
    return vusGenerateurs;
}

juce::String PluginProcessor::nomStyleCosmo (int index) const
{
    const auto noms = nomsStylesDS();
    return index >= 1 && index <= noms.size() ? noms[index - 1] : juce::String();
}

void PluginProcessor::ecrireGenerateur (uint64_t inst, int numero, float valeur)
{
    // une ligne par (instance, reglage) : la meme est reprise, sinon la plus ancienne ; liberee 3 s plus tard
    const uint32_t ms = juce::Time::getMillisecondCounter() + 1;
    int choisie = -1;
    for (int i = 0; i < nbLignesGen && choisie < 0; ++i)
        if (lignesGen[(size_t) i].instance == inst && lignesGen[(size_t) i].numero == numero)
            choisie = i;
    for (int i = 0; i < nbLignesGen && choisie < 0; ++i)
        if (lignesGen[(size_t) i].instance == 0)
            choisie = i;
    if (choisie < 0)
    {
        choisie = 0;
        for (int i = 1; i < nbLignesGen; ++i)
            if (lignesGen[(size_t) i].ms < lignesGen[(size_t) choisie].ms)
                choisie = i;
    }
    lignesGen[(size_t) choisie] = { inst, numero, ms };
    reglagesBoson->ecrire (premiereLigneGen + choisie, inst, numero, juce::jlimit (0.0f, 1.0f, valeur));
}

void PluginProcessor::reglerGenerateur (uint64_t inst, int numero, float valeur, const juce::String& quoi)
{
    ecrireGenerateur (inst, numero, valeur);
    if (quoi.isNotEmpty())
        noterAction (quoi);
}

namespace
{
juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
bool estSuivre (const char* nom) noexcept
{
    return std::strncmp (nom, "Suit", 4) == 0 || std::strncmp (nom, "Suivre", 6) == 0 || std::strncmp (nom, "Aucun", 5) == 0;
}
/** Styles d'Orbiter (6, comme Compost live) et styles du DS : les noms qui ne sont pas les memes. */
const char* aliasStyle (const juce::String& nom)
{
    static const char* paires[][2] = { { "Ambient", "Downtempo" }, { "Tech", "Techno" }, { "IDM", "Breakbeat" } };
    for (const auto& p : paires)
    {
        if (nom.equalsIgnoreCase (p[0])) return p[1];
        if (nom.equalsIgnoreCase (p[1])) return p[0];
    }
    return nullptr;
}
} // namespace

void PluginProcessor::relier (droz::boson::Grand role, const char* idCosmo, std::vector<GenerateurVu>& vus)
{
    namespace b = droz::boson;
    auto* prm = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (idCosmo));
    if (prm == nullptr)
        return;
    const bool style = role == b::Grand::style;
    int cur = prm->getIndex();
    int& vu = style ? styleSuivi : claveSuivie;
    const bool cosmoChange = vu >= 0 && cur != vu;
    vu = cur;
    // nom du choix c de Cosmogony -> choix du generateur (-1 : on ne touche pas)
    const auto versGen = [&] (const b::GrandReglage& g, int c) -> int
    {
        if (c <= 0 || g.nbChoix == 0)
            return -1;
        const int actuel = b::choixDeValeur (g.valeur, g.nbChoix);
        if (estSuivre (g.choix[actuel]))
            return -1; // le generateur suit deja Cosmogony : il traduit lui-meme
        int k = b::choixDuNom (g, prm->choices[c].toRawUTF8());
        if (k < 0 && style)
            if (const char* a = aliasStyle (prm->choices[c]))
                k = b::choixDuNom (g, a);
        return k;
    };
    // choix k du generateur -> choix de Cosmogony (-1 : rien)
    const auto versCosmo = [&] (const b::GrandReglage& g, int k) -> int
    {
        if (k < 0 || k >= g.nbChoix || estSuivre (g.choix[k]))
            return -1;
        const auto nom = juce::String::fromUTF8 (g.choix[k]);
        int c = prm->choices.indexOf (nom, true);
        if (c < 0 && style)
            if (const char* a = aliasStyle (nom))
                c = prm->choices.indexOf (juce::String::fromUTF8 (a), true);
        return c > 0 ? c : -1;
    };
    const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    // ce qu'on vient d'envoyer a un generateur : sa facade peut montrer l'ancienne valeur pendant un moment
    const auto attendre = [&] (uint64_t inst, int t)
    {
        auto it = std::find_if (suivis.begin(), suivis.end(), [&] (const Suivi& s) { return s.instance == inst; });
        if (it == suivis.end())
            it = suivis.insert (suivis.end(), Suivi { inst });
        (style ? it->style : it->clave) = t;
        (style ? it->attenteStyle : it->attenteClave) = ms + 1500;
    };
    const auto pousser = [&] (uint64_t sauf)
    {
        for (auto& v : vus)
        {
            if (v.instance == sauf)
                continue;
            for (auto& g : v.grands)
                if (g.role == role)
                {
                    const int t = versGen (g, cur);
                    if (t >= 0 && t != b::choixDeValeur (g.valeur, g.nbChoix))
                    {
                        ecrireGenerateur (v.instance, g.numero, b::valeurDuChoix (t, g.nbChoix));
                        attendre (v.instance, t);
                    }
                }
        }
    };
    if (cosmoChange)
        pousser (0);
    for (auto& v : vus)
        for (const auto& g : v.grands)
        {
            if (g.role != role || g.nbChoix == 0)
                continue;
            auto it = std::find_if (suivis.begin(), suivis.end(), [&] (const Suivi& s) { return s.instance == v.instance; });
            if (it == suivis.end())
                it = suivis.insert (suivis.end(), Suivi { v.instance });
            int& s = style ? it->style : it->clave;
            uint64_t& attente = style ? it->attenteStyle : it->attenteClave;
            const int k = b::choixDeValeur (g.valeur, g.nbChoix);
            if (cosmoChange)
                continue; // pousser() a deja note ce qui est attendu
            if (k == s)
                attente = 0; // la valeur envoyee est arrivee
            else if (s >= 0 && ms < attente)
                continue; // la valeur envoyee n'est pas encore revenue : pas de ping-pong
            if (s < 0)
            {
                // nouveau venu : il prend le choix de Cosmogony s'il en a un
                s = k;
                if (cur > 0)
                {
                    const int t = versGen (g, cur);
                    if (t >= 0 && t != k)
                    {
                        ecrireGenerateur (v.instance, g.numero, b::valeurDuChoix (t, g.nbChoix));
                        s = t;
                        (style ? it->attenteStyle : it->attenteClave) = ms + 1500;
                    }
                }
                continue;
            }
            if (k == s)
                continue;
            s = k; // change dans le generateur : Cosmogony suit, puis les autres
            const int c = versCosmo (g, k);
            if (c <= 0 || c == cur || (! style && cur == 0))
                continue; // clave : « Suivre le DS » reste tel quel (le DS mene deja)
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) c));
            prm->endChangeGesture();
            cur = c;
            vu = c;
            noterAction ((style ? fr ("Style : ") : fr ("Clave : ")) + prm->choices[c] + fr (" (changé dans ") + v.nom + ")");
            pousser (v.instance);
        }
}

void PluginProcessor::suivreGenerateurs()
{
    namespace b = droz::boson;
    const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    std::vector<GenerateurVu> vus;
    for (int i = 0; i < b::maxFacades; ++i)
    {
        if (! facades->lire (i, *facadeLue, ms) || facadeLue->source == b::Source::cosmogony)
            continue;
        GenerateurVu v;
        v.instance = facadeLue->instance;
        v.source = facadeLue->source;
        v.nom = juce::String::fromUTF8 (facadeLue->nom);
        for (int k = 0; k < facadeLue->nbGrands; ++k)
            v.grands.push_back (facadeLue->grands[(size_t) k]);
        vus.push_back (std::move (v));
    }
    suivis.erase (std::remove_if (suivis.begin(), suivis.end(), [&] (const Suivi& s)
    {
        return std::none_of (vus.begin(), vus.end(), [&] (const GenerateurVu& v) { return v.instance == s.instance; });
    }), suivis.end());
    if (meneur.load()) // deux Cosmogony : seul le meneur relie (et ecrit les lignes 192-223)
    {
        relier (b::Grand::style, "style_general", vus);
        relier (b::Grand::clave, "clave_morceau", vus);
    }
    // lignes ecrites il y a plus de 3 s : liberees (un generateur rouvert ne les rejoue pas)
    const uint32_t m = (uint32_t) ms;
    for (int i = 0; i < nbLignesGen; ++i)
        if (lignesGen[(size_t) i].instance != 0 && m - lignesGen[(size_t) i].ms > 3000)
        {
            reglagesBoson->ecrire (premiereLigneGen + i, 0, 0, 0.0f);
            lignesGen[(size_t) i] = {};
        }
    // la suite preparee vient de tomber : une ligne au journal
    const int bv = basculesVues.load();
    if (bv != basculesNotees)
    {
        if (basculesNotees >= 0 && bv > basculesNotees)
            noterAction (fr ("La suite préparée tombe"));
        basculesNotees = bv;
    }
    const juce::ScopedLock l (verrouGenerateurs);
    vusGenerateurs = std::move (vus);
}

std::vector<PluginProcessor::Action> PluginProcessor::actions() const
{
    const juce::ScopedLock l (verrouActions);
    return journalActions;
}

void PluginProcessor::noterAction (const juce::String& texte)
{
    {
        const juce::ScopedLock l (verrouActions);
        journalActions.push_back ({ mesureVue.load(), texte });
        if (journalActions.size() > 300)
            journalActions.erase (journalActions.begin(), journalActions.begin() + 50);
    }
    versionActions.fetch_add (1);
}
